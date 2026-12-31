/* BIN/A07.BIN: Circus Village. An area overlay: its actors, its terrain and drawing rules, and its scenes. Only
 * one area is in memory at a time, so the same address holds other code in another area. */
#include "common.h"
#include "game.h"
#include "actor.h"
#include "m2c.h"
#include "gte.h"
#include "psyq/gtemac.h"

extern u8 g_ScriptedInteractionMode;
extern u16 g_ContactAngle_u16;
extern s16 D_1F80018E;
extern u8 *D_1F800184;
extern u16 D_1F80008C;
extern u8 D_800BF840;

void f_HandleTombaTalkingNpcContact(Tomba *tomba, Actor *actor)
{
    s16 ang;

    if (tomba->appearanceFlags & 0x200) {
        return;
    }
    if (f_TestActorCylinderOverlapWithRadius(tomba, actor, actor->radius * 2) == 0) {
        return;
    }
    actor->hitAngle = 1;
    if (D_1F80008C <= tomba->radius + actor->radius + 0x5A) {
        actor->hitAngle = 2;
        ang = g_ContactAngle_u16 & 0xFFF;
        if ((AS_S16(tomba->appearanceFlags) & 0x8000) && g_ScriptedInteractionMode == 0 && !(actor->flags & 2)) {
            if (abs((s16)((ang - AS_U16(tomba->rotY)) << 4)) < 0x2001) {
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
            tomba->x = AS_U16(actor->x) + s;
            tomba->z = AS_U16(actor->z) - (c >> 12);
        }
    }
}

extern u8 g_SceneState[];
extern u8 g_TimeStopped;
extern u8 g_GameplayPhase;
extern void f_ResetTombaControlState();
void f_CheckCircusAreaExits(Tomba *tomba)
{
    u8 *g = g_SceneState;

    if (g[0xE] != 0) {
        if (g[0xF] == 0xC) {
            if (tomba->z >= 0x4269) {
                tomba->z = 0x4268;
            }
            if (tomba->groundFlags == 0x200D) {
                f_ResetTombaControlState();
                g_GameplayPhase = 1;
                g_ScriptedInteractionMode = 2;
                g[7] = 2;
                g[0x31] = 1;
                *(s16 *)(g + 0x32) = 0x800;
            }
        }
    } else if (g_TimeStopped == 0 && tomba->groundFlags == 0x2000 && tomba->x < 0x10FB) {
        g_GameplayPhase = 1;
        g_ScriptedInteractionMode = 2;
        g[7] = 2;
        g[0x31] = 1;
        *(s16 *)(g + 0x32) = 0x610;
    }
}

void f_KeepTombaBeforeCircusWallA(Tomba *tomba, Actor *actor) {
    s32 t;
    if (actor->behaviour == 0) {
        if ((u16)(AS_U16(tomba->heightOffset) + (AS_U16(tomba->y) - AS_U16(actor->y) + 200)) > tomba->height + 400) {
            return;
        }
        t = (AS_U16(tomba->x) - AS_U16(actor->x)) + (AS_U16(actor->radius) + AS_U16(tomba->radius));
        if ((u16)t > actor->width + tomba->width) {
            return;
        }
        { s16 k = 50;
        if (actor->z + k + tomba->radius < tomba->z) {
            return;
        }
        tomba->z = tomba->radius + (actor->z + k); }
    } else {
        s16 k = 50;
        s16 m = 20;
        s16 z = 0;
        s32 u;
        u16 w;
        u16 y;
        s32 q;
        u = AS_U16(tomba->x) - AS_U16(actor->x) + k;
        t = AS_U16(actor->radius) + u;
        if ((u16)t > actor->width + 100) {
            return;
        }
        q = AS_U16(actor->heightOffset) + (AS_U16(tomba->z) - AS_U16(actor->z) + k);
        if ((u16)q > actor->height + 100) {
            return;
        }
        w = AS_U16(tomba->heightOffset);
        q = w + (AS_U16(tomba->y) - AS_U16(actor->y));
        if ((u16)q > tomba->height + 0x80) {
            return;
        }
        if (tomba->x > actor->x - m + actor->radius) {
            tomba->x = actor->radius + (actor->x - m);
        } else if (tomba->x < actor->x + m - actor->radius) {
            tomba->x = actor->x + m - actor->radius;
        }
        tomba->y = actor->y - tomba->heightOffset;
        f_ApplyTombaSupportedContactState(tomba);
    }
}

extern u8 D_800BF81E;
void f_TestObjectCylinderContact(Actor *actor, Actor *other) {
    s16 dx;
    s16 dz;
    u8 k;

    if (actor->subtype != 0 && actor->flags == 5) {
        k = actor->unkBF;
        if (k == 1 && !(other->unkBF & 1)) {
            dx = AS_U16(actor->x) - AS_U16(other->x);
            dz = AS_U16(actor->z) - AS_U16(other->z);
            if ((SquareRoot0(dx * dx + dz * dz) & 0xFFFF) <= actor->radius + 0x50) {
                if ((u16)(AS_U16(actor->y) - AS_U16(other->y) + (AS_U16(other->height) - (AS_U16(other->heightOffset) - 0x32))) <= other->height + 0x64) {
                    other->y = AS_U16(actor->y) - (AS_U16(other->height) - AS_U16(other->heightOffset)) - 0x32;
                    other->contactSide = k;
                    actor->unkBF = 2;
                    f_BeginScriptedInteractionAudio(1, 3);
                    D_800BF81E = 0;
                }
            }
        }
    }
}

extern s16 g_ScriptedButtonsPressed_s16;
extern s16 g_ScriptedButtonsHeld_s16;
extern u8 g_EventUnmovingBlessedPriest;
static inline s32 chk(Tomba *tomba) {
    u16 t;
    if (tomba->statusFlags != 0) {
        return 1;
    }
    t = tomba->appearanceFlags & 0x200;
    return t != 0;
}
void f_ArmCircusObjectClimbDown(Tomba *tomba, Actor *actor) {
    s16 k; s32 k2;
    s32 v;
    if (*(u8 *)0x1F800137 != 0) {
        return;
    }
    k = 50;
    if (tomba->renderMode & 0x10) {
        k = 90;
    }
    k2 = k * 2;
    if ((u16)((AS_U16(tomba->x) - AS_U16(actor->x)) + (k + AS_U16(actor->radius))) > actor->width + k2) {
        return;
    }
    if ((u16)((AS_U16(tomba->z) - AS_U16(actor->z)) + (AS_U16(actor->heightOffset) + k)) > actor->height + k2) {
        return;
    }
    if ((u16)(AS_U16(tomba->heightOffset) + (AS_U16(tomba->y) - AS_U16(actor->y) + 200)) > tomba->height + 400) {
        return;
    }
    if (tomba->x < actor->x + 100) {
        f_ApplyTombaSupportedContactState(tomba);
        if (g_EventUnmovingBlessedPriest == 0xFF) {
            if (tomba->state != 4) {
                if (chk(tomba)) {
                    g_ScriptedInteractionMode = 2;
                    tomba->state = 4;
                    tomba->subState = 0x29;
                    tomba->step = 0;
                    tomba->subStep = 0;
                    g_ScriptedButtonsPressed_s16 = 0;
                    g_ScriptedButtonsHeld_s16 = 0;
                }
            }
            if (tomba->x < 0x22C4) {
                tomba->onGround = 3;
            } else {
                tomba->onGround = 2;
            }
        } else {
            tomba->onGround = 2;
        }
        if (tomba->z > actor->z + actor->heightOffset) {
            tomba->z = actor->z + actor->heightOffset;
        } else if (tomba->z < actor->z - actor->heightOffset) {
            tomba->z = actor->z - actor->heightOffset;
        }
        if (tomba->x < actor->x - actor->radius) {
            tomba->x = actor->x - actor->radius;
        }
    } else {
        f_ApplyTombaSupportedContactState(tomba);
        tomba->onGround = 2;
    }
    if (AS_S16(tomba->appearanceFlags) & 0x8000) {
        tomba->y = -0xA46;
    } else {
        tomba->y = -0xA8C;
    }
}

extern s32 g_ContactAngle_s32;
s32 f_PushTombaOutOfActorBox(Tomba *tomba, Actor *actor) {
    s16 dx;
    s16 dz;
    s16 rx;
    s16 sx;
    s16 sz;
    s16 rz;
    s16 z;
    s16 x;
    u16 k;
    s16 j;
    k = tomba->radius;
    j = tomba->width;
    dx = tomba->x - actor->x;
    sx = actor->radius + k;
    rx = sx;
    if ((u16)(dx + sx) > actor->width + j) {
        return 0;
    }
    dz = tomba->z - actor->z;
    sz = actor->heightOffset + k;
    rz = sz;
    if ((u16)(dz + sz) > actor->height + j) {
        return 0;
    }
    if ((u16)(tomba->heightOffset + (tomba->y - actor->y + 200)) > tomba->height + 400) {
        return 0;
    }
    z = dz;
    x = dx;
    g_ContactAngle_s32 = ratan2(-z, x) & 0xFFF;
    if (x < 0) {
        dx = -dx;
        rx = -sx;
    }
    if (z < 0) {
        dz = -dz;
        rz = -sz;
    }
    if (sx - dx < sz - dz) {
        tomba->x = actor->x + rx;
        if (rx < 0) {
            return 3;
        }
        return 1;
    }
    tomba->z = actor->z + rz;
    if (rz < 0) {
        return 2;
    }
    return 4;
}

extern s16 D_1F80026C;
extern s16 D_1F800270;
void f_HandleTombaWellContact(Tomba *tomba, Actor *actor) {
    u8 *g;
    s16 dx;
    s16 dz;
    s16 ang;
    f_PushTombaOutOfActorBox(tomba, actor);
    g = (u8 *)&g_GameState;
    if (g[3] != 0) {
        return;
    }
    if (tomba->statusFlags & 7) {
        return;
    }
    dx = AS_U16(actor->x) - AS_U16(tomba->x);
    dz = AS_U16(actor->z) - (AS_U16(tomba->z) - 300);
    if ((SquareRoot0(dx * dx + dz * dz) & 0xFFFF) > tomba->radius + 200) {
        return;
    }
    if ((u16)(AS_U16(tomba->y) - AS_U16(actor->y) + (AS_U16(tomba->heightOffset) + AS_U16(actor->heightOffset))) > tomba->height + actor->height) {
        return;
    }
    g_ContactAngle_s32 = ratan2(-dz, dx);
    ang = *(u16 *)&g_ContactAngle_s32 & 0xFFF;
    if (D_1F80018E == 0 && g_ScriptedInteractionMode == 0 && !(actor->flags & 2) && g[0x24A] != 0) {
        if (abs((s16)((ang - AS_U16(tomba->rotY)) << 4)) < 0x4001) {
            if (tomba->subState == 0x1F && actor != tomba->linked) {
                return;
            }
            D_1F80018E = 0x1500;
            D_1F800184 = actor;
            D_1F80026C = 0;
            D_1F800270 = -400;
            D_800BF840 = 0x4E;
        }
    }
}

typedef struct { u8 p[6]; u8 f6; u8 q[0x73]; s16 f7A; s16 f7C; s16 f7E; } TS1e0;
extern TS1e0 g_Tomba_TS1e0;
void f_HandleTombaClimbableBoxContact(Actor *actor, Actor *other) {
    s16 ex;
    s16 ez;
    s16 dx;
    s16 dz;
    s16 sx;
    s16 sz;
    s16 rx;
    s16 rz;
    s16 ox;
    s16 oz;
    u16 k;
    s16 j;
    if (g_ScriptedInteractionMode != 0) {
        return;
    }
    if ((u16)(AS_U16(actor->heightOffset) + (AS_U16(actor->y) - AS_U16(other->y) + 200)) > actor->height + 400) {
        return;
    }
    k = AS_U16(actor->radius);
    j = actor->width;
    ex = AS_U16(actor->x) - AS_U16(other->x);
    dx = ex;
    sx = AS_U16(other->radius) + k;
    rx = sx;
    if ((u16)(ex + sx) > other->width + j) {
        return;
    }
    ez = AS_U16(actor->z) - AS_U16(other->z);
    dz = ez;
    sz = AS_U16(other->heightOffset) + k;
    rz = sz;
    if ((u16)(ez + sz) > other->height + j) {
        return;
    }
    ox = sx;
    if (ex < 0) {
        dx = -ex;
        rx = -sx;
    }
    oz = sz;
    if (ez < 0) {
        dz = -ez;
        rz = -sz;
    }
    if (actor->subtype == 0 && sz >= 250 && rz < 0) {
        u8 *g;
        if (actor->unkBF == 0) {
            return;
        }
        AS_PTR(actor->linked) = other;
        g_ScriptedInteractionMode = 2;
        g = (u8 *)&g_Tomba_TS1e0;
        S16_AT(g, 0x7A) = AS_U16(other->x);
        S16_AT(g, 0x7E) = AS_U16(other->z) - 250;
        g[6] = 1;
        return;
    }
    g_ContactAngle_s32 = ratan2(-dz, dx) & 0xFFF;
    if (ox - dx < oz - dz) {
        actor->x = AS_U16(other->x) + rx;
    } else {
        actor->z = AS_U16(other->z) + rz;
    }
}

void f_KeepTombaBeforeCircusWallB(Actor *actor, Actor *other) {
    s32 t;
    s32 r;
    s16 n = 200;
    if (other->behaviour == 0) {
        t = AS_U16(actor->y) - AS_U16(other->y) + n;
        if ((u16)(t + (AS_U16(actor->height) - AS_U16(actor->heightOffset))) > actor->height + 400) {
            return;
        }
        t = (AS_U16(actor->x) - AS_U16(other->x)) + (AS_U16(other->radius) + AS_U16(actor->radius));
        if ((u16)t > other->width + actor->width) {
            return;
        }
        { s16 k = 50;
        if (other->z + k + actor->radius < actor->z) {
            return;
        }
        actor->z = actor->radius + (other->z + k); }
    } else {
        s16 m = 20;
        s32 u;
        s32 q;
        u16 k;
        s16 j;
        k = AS_U16(actor->radius);
        j = actor->width;
        u = AS_U16(actor->x) - AS_U16(other->x);
        t = u + (AS_U16(other->radius) + k);
        if ((u16)t > other->width + j) {
            return;
        }
        q = (AS_U16(actor->z) - AS_U16(other->z)) + (AS_U16(other->heightOffset) + k);
        if ((u16)q > other->height + j) {
            return;
        }
        q = (AS_U16(actor->y) - AS_U16(other->y)) + (AS_U16(actor->height) - AS_U16(actor->heightOffset));
        if ((u16)q > actor->height + 0x80) {
            return;
        }
        if (actor->x > other->x - m + other->radius) {
            actor->x = other->radius + (other->x - m);
        } else if (actor->x < other->x + m - other->radius) {
            actor->x = other->x + m - other->radius;
        }
        actor->y = other->y - (actor->height - actor->heightOffset);
    }
}

extern u8 **g_ActorListAPrevious;
extern u8 g_ActorListAPreviousCount;
extern u8 g_ActorLoopCount_u8;
s32 f_PushPaonOutOfPushableObjects(Actor *actor)
{
    u8 **list = g_ActorListAPrevious;
    Actor *b;

    for (g_ActorLoopCount_u8 = g_ActorListAPreviousCount; g_ActorLoopCount_u8 != 0;) {
        b = *list++;
        g_ActorLoopCount_u8--;
        if (b->allocClass == 9 && (b->flags & 1) && f_TestActorCylinderOverlap(actor, b) != 0) {
            s32 temp_s0 = (s32) (rcos(g_ContactAngle_s32) * (actor->radius + b->radius)) >> 0xC;
            s32 temp_lo = rsin(g_ContactAngle_s32) * (actor->radius + b->radius);
            actor->x = (s16) (b->x + temp_s0);
            actor->z = (s16) (b->z - (temp_lo >> 0xC));
            return 1;
        }
    }
    return 0;
}

extern s16 D_1F800272;
extern s16 D_1F800276;
void f_HandleTombaCarriedObjectContact(Tomba *tomba, Actor *actor) {
    s16 dx;
    s16 dz;
    s16 ang;
    if (tomba->appearanceFlags & 0x200) {
        return;
    }
    if (actor->unkBF == 0) {
        dx = AS_U16(tomba->x) - AS_U16(actor->x);
        dz = AS_U16(tomba->z) - AS_U16(actor->z);
        if ((SquareRoot0(dx * dx + dz * dz) & 0xFFFF) <= tomba->radius + actor->radius
            && (u16)(AS_U16(tomba->y) - AS_U16(actor->y) + (AS_U16(tomba->heightOffset) + AS_U16(actor->heightOffset))) <= tomba->height + actor->height
            && !(AS_S16(tomba->appearanceFlags) & 0x8000)) {
            ang = (ratan2(-dz, dx) + 0x800) & 0xFFF;
            if (D_1F80018E == 0 && g_ScriptedInteractionMode == 0 && actor->flags == 1) {
                if (abs((s16)((ang - AS_U16(tomba->rotY)) << 4)) < 0x3001) {
                    if (!(tomba->subState == 0x1F && actor != tomba->linked)) {
                        D_1F80018E = 0x1000;
                        D_1F800184 = actor;
                        D_1F800272 = 0;
                        D_1F800276 = 0;
                        D_800BF840 = 0x49;
                    }
                }
            }
        }
    }
    if (f_TestActorCylinderOverlapWithRadius(tomba, actor, actor->radius) != 0) {
        s32 s;
        s32 c;
        s = (rcos(g_ContactAngle_s32 + 0x800) * (tomba->radius + actor->radius)) >> 12;
        c = rsin(g_ContactAngle_s32 + 0x800) * (tomba->radius + actor->radius);
        tomba->x = AS_U16(actor->x) + s;
        tomba->z = AS_U16(actor->z) - (c >> 12);
    }
}

extern s16 D_1F80018C;
void f_HandleTombaPushableContactSolid(Tomba *tomba, Actor *actor)
{
    s32 *ang;
    s32 d;

    if (f_TestActorCylinderOverlapWithRadius(tomba, actor, actor->radius) == 0) {
        return;
    }
    ang = &g_ContactAngle_s32;
    {
        s32 temp_s0 = (s32) (rcos(*ang + 0x800) * (tomba->radius + actor->radius)) >> 0xC;
        s32 temp_lo = rsin(*ang + 0x800) * (tomba->radius + actor->radius);
        tomba->x = (s16) (actor->x + temp_s0);
        tomba->z = (s16) (actor->z - (temp_lo >> 0xC));
    }
    if (actor->variant == 0xF && g_TimeStopped != 0) {
        return;
    }
    if (g_ScriptedInteractionMode != 0) {
        return;
    }
    {
        u16 w = tomba->rotY;
        s32 v = *(u16 *)ang & 0xFFF;

        D_1F80018C = v;
        d = abs((s16)((v - w) << 4));
    }
    if (d < 0x4001 && (tomba->subState != 0x1F || actor == tomba->linked)) {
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

/* Asks for interaction 0x1400 when Tomba is near the actor and faces it. */
void f_ArmTombaFacingInteraction1400(Tomba *tomba, Actor *actor)
{
    s16 ang;

    if (tomba->appearanceFlags & 0x200) {
        return;
    }
    if (f_TestActorCylinderOverlapWithRadius(tomba, actor, actor->radius + 0x96) == 0) {
        return;
    }
    ang = *(u16 *)&g_ContactAngle_s32 & 0xFFF;
    if (!(AS_S16(tomba->appearanceFlags) & 0x8000) && D_1F80018E == 0 && g_ScriptedInteractionMode == 0 && !(actor->flags & 2)) {
        if (abs((s16)((ang - AS_U16(tomba->rotY)) << 4)) < 0x2001 && (tomba->subState != 0x1F || actor == tomba->linked)) {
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

void f_HandleTombaWalkingClownContact(Tomba *tomba, Actor *actor)
{
    s16 ang;

    if (f_TestActorCylinderOverlapWithRadius(tomba, actor, actor->radius + 0xC8) == 0) {
        return;
    }
    ang = *(u16 *)&g_ContactAngle_s32 & 0xFFF;
    if ((tomba->appearanceFlags & 0x7C00) && g_SceneState[1] == 0 && g_ScriptedInteractionMode == 0 && !(actor->flags & 2)) {
        if (abs((s16)((ang - tomba->rotY) << 4)) < 0x4001) {
            D_1F80018E = 0x1800;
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

void f_ArmTombaTalkWhenFacing(Tomba *tomba, Actor *actor) {
    s16 d;
    s32 ang;

    if (g_TimeStopped != 0) {
        return;
    }
    if (AS_S16(tomba->appearanceFlags) & 0x8200) {
        return;
    }
    if (f_TestActorCylinderOverlapWithRadius(tomba, actor, actor->radius + 0xC8) == 0) {
        return;
    }
    ang = g_ContactAngle_u16 & 0xFFF;
    if (D_1F80018E == 0 && g_ScriptedInteractionMode == 0 && !(actor->flags & 2) && tomba->subState != 2) {
        d = (ang - AS_U16(tomba->rotY)) << 4;
        if (abs(d) <= 0x2000 && (tomba->subState != 0x1F || actor == tomba->linked)) {
            D_1F80018E = 0x1200;
            D_1F800184 = actor;
            D_800BF840 = 0x4B;
        }
    }
}

void f_HandleTombaTalkingObjectContact_8010BF14(Tomba *tomba, Actor *actor)
{
    s16 ang;

    if (f_TestActorCylinderOverlapWithRadius(tomba, actor, actor->radius + 0xC8) == 0) {
        return;
    }
    ang = g_ContactAngle_u16 & 0xFFF;
    if (!(AS_S16(tomba->appearanceFlags) & 0x8200) && D_1F80018E == 0 && g_ScriptedInteractionMode == 0 && !(actor->flags & 2) && g_TimeStopped == 0 && tomba->subState != 2) {
        if (abs((s16)((ang - AS_U16(tomba->rotY)) << 4)) < 0x2001 && (tomba->subState != 0x1F || actor == tomba->linked)) {
            D_1F80018E = 0x1200;
            D_1F800184 = actor;
            D_800BF840 = 0x4B;
        }
    }
    if (tomba->radius + actor->radius >= D_1F80008C) {
        s32 s;
        s32 c;

        ang += 0x800;
        s = (rcos(ang) * (tomba->radius + actor->radius)) >> 12;
        c = rsin(ang) * (tomba->radius + actor->radius);
        tomba->x = AS_U16(actor->x) + s;
        tomba->z = AS_U16(actor->z) - (c >> 12);
    }
}

void f_KeepTombaAtObjectRadius(Tomba *tomba, Actor *actor)
{
    s16 dx = tomba->x - actor->x;
    s16 dz = tomba->z - actor->z;

    if ((u16)SquareRoot0(dx * dx + dz * dz) <= tomba->radius + actor->radius) {
        s32 ang = ratan2(-dz, dx) & 0xFFF;
        s32 temp_s0 = (s32) (rcos(ang) * (tomba->radius + actor->radius)) >> 0xC;
        s32 temp_lo = rsin(ang) * (tomba->radius + actor->radius);
        tomba->x = (s16) (actor->x + temp_s0);
        tomba->z = (s16) (actor->z - (temp_lo >> 0xC));
    }
}

void f_HandleTombaMovingNpcContact(Tomba *tomba, Actor *actor)
{
    s16 ang;
    s32 d;
    s32 t;
    s32 k;

    if (actor->variant == 0xB) {
        f_HandleTombaTalkingNpcContact(tomba, actor);
        return;
    }
    if (AS_S16(tomba->appearanceFlags) & 0x8200) {
        if (f_TestActorCylinderOverlapWithRadius(tomba, actor, actor->radius) == 0) {
            return;
        }
        ang = g_ContactAngle_u16 & 0xFFF;
        goto push;
    }
    if (f_TestActorCylinderOverlapWithRadius(tomba, actor, actor->radius * 2) == 0) {
        return;
    }
    actor->hitAngle = 1;
    if (D_1F80008C <= tomba->radius + actor->radius + 0x5A) {
        actor->hitAngle = 2;
        ang = g_ContactAngle_u16 & 0xFFF;
                if (g_ScriptedInteractionMode == 0 && !(actor->flags & 2)) {
            k = 0x4C;
            if (actor->variant == k) {
                t = AS_U16(tomba->rotY) & 0xFFF;
                tomba->rotY = t;
                if ((u32)(t - 0x600) > 0x400) {
                    goto push;
                }
                d = ang - t;
            } else {
                d = ang - AS_U16(tomba->rotY);
            }
            if (abs((s16)(d << 4)) < 0x2001) {
                D_1F80018E = 0x4000;
                D_1F800184 = actor;
                D_800BF840 = k;
            }
        }
    push:
        if (tomba->radius + actor->radius >= D_1F80008C) {
            s32 s;
            s32 c;

            ang += 0x800;
            s = (rcos(ang) * (tomba->radius + actor->radius)) >> 12;
            c = rsin(ang) * (tomba->radius + actor->radius);
            tomba->x = AS_U16(actor->x) + s;
            tomba->z = AS_U16(actor->z) - (c >> 12);
        }
    }
}

extern u8 g_Tomba[];
extern u8 *D_1F800080_u8Ptr;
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
        if ((p->flags & 1) && p->allocClass == 9) {
            if (p->variant == 0x17) {
                if (f_TestActorCylinderOverlapWithRadius(tomba, p, p->radius * 2) != 0) {
                    g_ActorLoopCount_u8 = 0;
                    D_1F800080_u8Ptr = p;
                    p->hitAngle = 2;
                }
            } else if (p->variant == 0xCD) {
                if (f_TestActorCylinderOverlapWithRadius(tomba, p, p->radius * 2) != 0) {
                    g_ActorLoopCount_u8 = 0;
                    D_1F800080_u8Ptr = p;
                    p->hitAngle = 2;
                }
            }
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
            if ((p->flags & 1) && p->variant == 0x32 &&
                f_TestActorCylinderOverlapWithRadius(tomba, p, p->radius * 2) != 0) {
                D_1F800080_u8Ptr = p;
                g_ActorLoopCount_u8 = 0;
                p->hitAngle = 2;
            }
        }
    }
    return D_1F800080_u8Ptr;
}

extern u8 **g_ActorListA;
extern u8 g_ActorListACount;
/* Walks Circus dynamic/support actor lists and dispatches contact handling for the supplied actor. */
void f_DispatchCircusMovingActorContacts(Tomba *tomba)
{
    u8 **l = g_ActorListA;
    Actor *b;

    g_ActorLoopCount_u8 = g_ActorListACount;
    while (g_ActorLoopCount_u8 != 0) {
        b = *l;
        g_ActorLoopCount_u8--;
        l++;
        if (b->flags & 1) {
            if (b->allocClass == 9) {
                f_HandleTombaMovingNpcContact(tomba, b);
            } else if (b->variant != 8) {
                if (b->variant == 0x54 && f_TestActorCylinderOverlap(tomba, b) != 0) {
                s32 temp_s0 = (s32) (rcos(g_ContactAngle_s32) * (tomba->radius + b->radius)) >> 0xC;
                s32 temp_lo = rsin(g_ContactAngle_s32) * (tomba->radius + b->radius);
                tomba->x = (s16) (b->x + temp_s0);
                tomba->z = (s16) (b->z - (temp_lo >> 0xC));
                }
            } else {
                f_ArmTombaFacingInteraction1400(tomba, b);
            }
        }
    }
}

extern u8 **g_ActorListB;
extern u8 g_ActorListBCount;
/* Dispatches Circus contact behavior according to the active actor class/type. */
void f_DispatchCircusActorContacts(Tomba *tomba)
{
    u8 **l = g_ActorListB;
    Actor *b;

    g_ActorLoopCount_u8 = g_ActorListBCount;
    while (g_ActorLoopCount_u8 != 0) {
        b = *l;
        g_ActorLoopCount_u8--;
        l++;
        if (b->flags & 1) {
            switch (b->variant) {
            case 14:
            case 15:
                f_HandleTombaPushableContactSolid(tomba, b);
                break;
            case 12:
                f_ResolveTombaPlaneTransitionActorContact(tomba, b);
                break;
            case 23:
                f_KeepTombaAtObjectRadius(tomba, b);
                break;
            case 18:
                f_ResolveTombaType12ActorContact(tomba, b);
                break;
            case 24:
                f_TestAndMarkTombaActorCylinderOverlap(tomba, b);
                break;
            case 31:
                f_MarkActorOnTombaRadialContact(tomba, b);
                break;
            case 74:
                f_HandleTombaWellContact(tomba, b);
                break;
            case 54:
                f_ArmTombaTalkWhenFacing(tomba, b);
                break;
            case 9:
            case 36:
            case 50:
                f_HandleTombaTalkingObjectContact_8010BF14(tomba, b);
                break;
            case 76:
                f_KeepTombaBeforeCircusWallA(tomba, b);
                break;
            case 103:
                {
                    s16 dx = tomba->x - b->x;
                    s16 dz = tomba->z - b->z;
                    s32 d = SquareRoot0(dx * dx + dz * dz);

                    if ((u16)d <= tomba->radius + 0xC8
                        && (u16)(tomba->heightOffset + (tomba->y - b->y + 0x140)) <= tomba->height + 0x140) {
                        b->onGround = 1;
                        f_ResolveTombaRadialContactAndSide(tomba, b);
                    }
                    f_HandleTombaWalkingClownContact(tomba, b);
                }
                break;
            case 81:
                f_ArmCircusObjectClimbDown(tomba, b);
                break;
            }
        }
    }
}

extern s8 g_ActorLoopCount_s8Array[];
extern int rcos(int a);
extern int rsin(int a);
extern s8 D_800BF80D;
extern s8 g_ActorListC_s8Array[];
extern s8 g_ActorListCCount_s8Array[];
extern void (*D_8009D1D4[])(void);
extern void (*D_8009D22C[])(void);
extern void (*D_8009D314[])(u8 *);
extern void (*D_8009D52C[])(u8 *);
extern void (*D_800A4AF8[])(void);
extern void (*D_800A4B50[])(void);
extern void (*D_800A4AA0[])(u8 *);
extern s32 (*g_ScriptCommandCallbacks[])(u8 *);
/* Dispatches Circus contact cleanup or retirement according to actor class/type. */
void f_DispatchCircusActorContactCleanup(u8 *a)
{
    u8 **list;
    u8 *e;

    if (*(s16 *)(a + 0x16E) == 0 || D_800BF80D != 0 || (*(u16 *)(a + 0x17E) & 0x200)) {
        return;
    }
    list = *(u8 ***)g_ActorListC_s8Array;
    *(u8 *)g_ActorLoopCount_s8Array = *(u8 *)g_ActorListCCount_s8Array;
    while (*(u8 *)g_ActorLoopCount_s8Array != 0) {
        e = *list;
        *(u8 *)g_ActorLoopCount_s8Array = *(u8 *)g_ActorLoopCount_s8Array - 1;
        list++;
        if (e[0] == 1) {
            switch (e[2]) {
            case 0:
            case 1:
            case 2:
            case 3:
            case 4:
                f_RetireActorOnTombaContact(a, e);
                break;
            case 5:
                f_HandleTombaCarriedObjectContact(a, e);
                break;
            }
        } else if (e[0] == 5 && e[2] == 5) {
            f_HandleTombaCarriedObjectContact(a, e);
        }
    }
}

void f_PushTombaOutOfObject(Actor *actor, Actor *other)
{
    s16 dx = actor->x - other->x;
    s16 dz = actor->z - other->z;
    s32 d = SquareRoot0(dx * dx + dz * dz);
    s32 ang;

    if ((u16)d > actor->radius + other->radius) {
        return;
    }
    if ((u16)((actor->y - other->y) + ((other->heightOffset + actor->height) - actor->heightOffset)) > actor->height + other->height) {
        return;
    }
    ang = ratan2(-dz, dx);
    g_ContactAngle_s32 = ang;
    {
        s32 temp_s0 = (s32) (rcos(ang) * (actor->radius + other->radius)) >> 0xC;
        s32 temp_lo = rsin(g_ContactAngle_s32) * (actor->radius + other->radius);
        actor->x = (s16) (other->x + temp_s0);
        actor->z = (s16) (other->z - (temp_lo >> 0xC));
    }
}

/* Checks Circus support and dynamic actor lists for support-contact behavior. */
void f_DispatchCircusSupportContacts(Actor *actor)
{
    u8 **l = g_ActorListB;
    Actor *p;
    u8 **l2;

    g_ActorLoopCount_u8 = g_ActorListBCount;
    while (g_ActorLoopCount_u8 != 0) {
        p = *l;
        g_ActorLoopCount_u8--;
        l++;
        if (p->flags & 1) {
            switch (p->variant) {
            case 0xE ... 0xF:
            case 0x32:
                f_ResolveActorPairContactMode0(actor, p);
                break;
            case 0x4A:
                f_HandleTombaClimbableBoxContact(actor, p);
                break;
            case 0x4C:
                f_KeepTombaBeforeCircusWallB(actor, p);
                break;
            }
        }
    }
    l2 = g_ActorListA;
    g_ActorLoopCount_u8 = g_ActorListACount;
    while (g_ActorLoopCount_u8 != 0) {
        p = *l2;
        g_ActorLoopCount_u8--;
        l2++;
        if (p->flags & 1) {
            if (p->allocClass == 9) {
                f_PushTombaOutOfObject(actor, p);
            } else if (p->allocClass == 2) {
                if (p->variant == 0x53) {
                    f_TestObjectCylinderContact(actor, p);
                } else if (p->variant == 8) {
                    if (actor->variant != 5) {
                        f_SnapActorOntoCylinderTop(actor, p);
                    } else {
                        f_ResolveActorPairContactMode0(actor, p);
                    }
                } else if (p->variant == 0x54) {
                    f_ResolveActorPairContactMode0(actor, p);
                }
            }
        }
    }
}

extern u8 **g_ActorListC;
extern u8 g_ActorListCCount;
extern u8 g_ActorLoopCount2;
/* f_DispatchContactsForNpcActors, inlined */
static inline void f_DispatchContactsForNpcActors_inl(void) {
    u8 **list = g_ActorListC;
    Actor *a;

    for (g_ActorLoopCount2 = g_ActorListCCount; g_ActorLoopCount2 != 0;) {
        a = *list++;
        g_ActorLoopCount2--;
        if (!(a->flags & 2)) {
            switch (a->variant) {
            case 0:
            case 4:
            case 5:
                f_DispatchCircusSupportContacts(a);
                break;
            }
        }
    }
}
/* f_CheckCircusExitsWhenFree, inlined */
static inline void f_CheckCircusExitsWhenFree_inl(Tomba *tomba)
{
    if (tomba->forceUpdate == 0 && (s8)g_SceneState[5] == 0 && g_SceneState[0x31] == 0) {
        f_CheckCircusAreaExits(tomba);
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
        f_DispatchCircusActorContactCleanup(tomba);
        f_DispatchCircusMovingActorContacts(tomba);
        f_DispatchCircusActorContacts(tomba);
        break;
    case 0:
    case 2:
    case 6:
        break;
    }
    f_DispatchContactsForNpcActors_inl();
    f_CheckCircusExitsWhenFree_inl(tomba);
}

void f_UpdateTightropeActor();
void f_CheckCircusExitsWhenFree(u8 *p)
{
    if (p[0x17B] == 0 && (s8)g_SceneState[5] == 0 && g_SceneState[0x31] == 0) {
        ((void (*)())f_CheckCircusAreaExits)();
    }
}

extern u8 *g_SpawnedPickup;
s32 f_IsTombaCarryingOrStunned(Tomba *tomba)
{
    if (tomba->statusFlags) {
        return 1;
    }
    {
        u32 r = tomba->appearanceFlags & 0x200;
        return r != 0;
    }
}

extern s8 g_ContactAngle[];
void f_PushTombaOutsideCylinder(void *arg0, void *arg1) {
    s32 temp_lo;
    s32 temp_s0;

    if (f_TestActorCylinderOverlap() != 0) {
        temp_s0 = (s32) (rcos(*((s32 *)g_ContactAngle)) * (S16_AT(arg0, 0x80) + S16_AT(arg1, 0x80))) >> 0xC;
        temp_lo = rsin(*((s32 *)g_ContactAngle)) * (S16_AT(arg0, 0x80) + S16_AT(arg1, 0x80));
        S16_AT(arg0, 0x2E) = (s16) (U16_AT(arg1, 0x2E) + temp_s0);
        S16_AT(arg0, 0x36) = (s16) (U16_AT(arg1, 0x36) - (temp_lo >> 0xC));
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
typedef struct { u8 pad0[7]; u8 unk7; u8 pad8[0x29]; u8 unk31; s16 unk32; } AreaState808_7;
void f_DispatchContactsForNpcActors(void) {
    u8 **list = g_ActorListC;
    Actor *a;

    for (g_ActorLoopCount2 = g_ActorListCCount; g_ActorLoopCount2 != 0;) {
        a = *list++;
        g_ActorLoopCount2--;
        if (!(a->flags & 2)) {
            switch (a->variant) {
            case 0:
            case 4:
            case 5:
                f_DispatchCircusSupportContacts(a);
                break;
            }
        }
    }
}

typedef struct { s16 a, b, c, d; } SpeedRow8010A8D0;
extern SpeedRow8010A8D0 D_800A455C_SpeedRowArray[];
extern SpeedRow8010A8D0 D_800A4574_SpeedRow;
extern u16 g_CameraYaw;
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

typedef struct { u16 acc, inc, max, dec; } SpeedTbl;
extern SpeedTbl D_800A455C[];
extern SpeedTbl D_800A4574;
/* Speeds Tomba up or down by the pants worn and turns Tomba towards the direction pressed. */
void f_UpdateFreeRoamMovementSpeed(Tomba *tomba)
{
    SpeedTbl *t;
    u32 acc;
    u32 inc;
    u16 dec;
    u16 dec2;
    u8 c;
    u16 ang;

    if (tomba->statusFlags & 0x30) {
        t = &D_800A4574;
    } else {
        t = &D_800A455C[tomba->pants];
    }
    acc = t->acc;
    inc = t->inc;
    dec = t->dec;
    dec2 = dec - 0x240;
    if (tomba->dashing != 0) {
        do {
            acc = (u32)((s16)acc * 19) >> 4;
        } while (0);
        inc = (u32)((s16)inc * 19) >> 4;
        tomba->targetSpeed = ((s16)t->max * 19) >> 4;
    } else {
        switch ((s8)tomba->unk14B) {
        case 1:
            tomba->targetSpeed = 0xC0F;
            break;
        case 2:
            tomba->targetSpeed = 0x110F;
            break;
        case 0:
        default:
            tomba->targetSpeed = t->max;
            break;
        }
    }
    c = tomba->facing;
    if (c & 0x80) {
        tomba->speed -= dec;
        if (tomba->speed <= 0) {
            tomba->speed = 0;
            tomba->moveSide = 2;
        }
    } else {
    ang = (((c & 0x7F) << 5) - g_CameraYaw + 0x1000) & 0xFFF;
    if (tomba->moveSide == 2) {
        tomba->moveSide = 0;
        tomba->speed += acc;
    } else {
        if (tomba->speed < (s16)acc) {
            tomba->speed = acc;
        } else if (tomba->targetSpeed < tomba->speed) {
            tomba->speed -= dec2;
            if (tomba->speed < tomba->targetSpeed) {
                tomba->speed = tomba->targetSpeed;
            }
        } else {
            tomba->speed += inc;
            if (tomba->targetSpeed < tomba->speed) {
                tomba->speed = tomba->targetSpeed;
            }
        }
        tomba->moveSide = 0;
    }
    tomba->rotY = f_StepWrappedAngleToward(ang, tomba->rotY, 0x40, inc);
    }
}

typedef struct { s16 pad; s16 x; s16 pad2; s16 y; s16 pad3; s16 z; } PosV;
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

extern AreaPadAnalog g_ControllerTypeId;
extern u16 g_ButtonsHeld;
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

extern u8 g_EventAPigTribeClownStatue;
extern s16 D_80131C88[];
extern s16 D_80131C90[];
s32 f_IsTombaAtWellRim(Tomba *tomba) {
    s16 *t;
    s16 dx;
    s16 dz;
    s32 d;
    s32 w;
    s32 e;
    u8 *g;
    if (g_EventAPigTribeClownStatue != 0xFF) {
        return 0;
    }
    g = g_SceneState;
    if (g[0xE] == 0) {
        t = D_80131C88;
    } else {
        if (g[0xF] != 0xC) {
            return 0;
        }
        t = D_80131C90;
    }
    dx = AS_U16(tomba->x) - (u16)t[0];
    dz = AS_U16(tomba->z) - (u16)t[2];
    if ((u16)SquareRoot0(dx * dx + dz * dz) > tomba->radius + 0x96) {
        return 0;
    }
    if ((u16)(tomba->heightOffset + (tomba->y - t[1] + 0x32)) > tomba->height + 0x64) {
        return 0;
    }
    w = (u16)t[3];
    if (t[3] == 0) {
        e = ratan2(-dz, dx) + 0x800;
        e -= AS_U16(tomba->rotY);
        d = (s16)(e << 4);
        if (d < 0) {
            d = -d;
        }
        return (d < 0x2001) << 1;
    }
    return ((w - AS_U16(tomba->rotY) + 0x100) & 0xFFF) < 0x201;
}

typedef struct { s16 a, b; u16 c; } T8010DF90;
extern s16 g_WaterHeight;
extern s16 g_GroundHeight;
extern u16 g_GroundFlags;
extern s16 g_ScratchVectorA[];
extern T8010DF90 D_80131C70[];
extern T8010DF90 D_80131C58[];
/* Finds the ground under Tomba in areas with free movement: below the body first, then ahead and behind. */
u8 f_ResolveFreeRoamTombaGround(Tomba *tomba) {
    s16 *v;
    u8 *pos;
    s16 r;
    s32 x, z;
    s32 w;
    s32 ang;
    s32 t;
    tomba->groundFlags = 0;
    if (tomba->onGround == 0) {
        pos = POS(tomba);
        if (AS_S16(tomba->appearanceFlags) >= 0) {
            r = AS_U16(tomba->radius);
        } else {
            r = tomba->radius / 2;
        }
        v = g_ScratchVectorA;
        v[0] = 0;
        v[1] = S16_AT(tomba, 0x62);
        v[2] = 0;
        tomba->onGround = f_FindMeshGroundHeight(pos, v, 1);
        if (tomba->onGround == 0) {
            z = (-rsin(tomba->rotY) * r) >> 12;
            x = (rcos(tomba->rotY) * r) >> 12;
            v[0] = x;
            v[1] = S16_AT(tomba, 0x62);
            v[2] = z;
            tomba->onGround = f_FindMeshGroundHeight(pos, v, 1);
            if (tomba->onGround == 0) {
                v[0] = -x;
                v[1] = S16_AT(tomba, 0x62);
                v[2] = -z;
                tomba->onGround = f_FindMeshGroundHeight(pos, v, 1);
                if (tomba->onGround == 0) {
                    g_WaterHeight = g_GroundHeight;
                    goto end;
                }
            }
        }
        g_WaterHeight = g_GroundHeight;
        if (g_ScriptedInteractionMode != 1) {
            if (tomba->subState < 2) {
                w = g_GroundFlags;
                if (w & 0x200) {
                    if (w & 0x10) {
                        ang = D_80131C70[w & 0xF].c + 0x800;
                    } else {
                        ang = D_80131C58[w & 0xF].c;
                    }
                    if (((ang - AS_U16(tomba->rotY) + 0x100) & 0xFFF) <= 0x200) {
                        tomba->subState = 6;
                        tomba->step = 0;
                        tomba->subStep = g_GroundFlags;
                        g_GroundFlags = 0;
                    }
                } else {
                    t = f_IsTombaAtWellRim(tomba);
                    if (t != 0) {
                        tomba->subState = 7;
                        if (t == 1) {
                            tomba->step = 0;
                        } else {
                            tomba->step = 9;
                        }
                        tomba->subStep = 0;
                        g_GroundFlags = 0;
                    }
                }
            }
            tomba->groundFlags = g_GroundFlags;
        }
        tomba->onGround &= 1;
        if (tomba->onGround != 0) {
            tomba->unk50 = 0;
            tomba->onGround |= 0x80;
        }
    }
end:
    return tomba->onGround;
}

extern u8 g_TombaCutsceneControl;
static inline void fall_step(Tomba *tomba)
{
    f_ResolveFreeRoamTombaGround(tomba);
    if (tomba->onGround != 0) {
        if (tomba->unk50 > 0x1400) {
            f_PlaySoundEffect(3, 0, 0);
        }
        tomba->unk50 = 0;
    } else {
        tomba->unk50 += 0x800;
        if (tomba->unk50 > 0x3000) {
            tomba->unk50 = 0x3000;
        }
        POS_Y(tomba) += tomba->unk50 << 8;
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
        g_TombaCutsceneControl = 0;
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
            g_TombaCutsceneControl = 1;
            a[4] = 4;
            a[5] = 0x20;
            a[6] = 0;
            a[7] = 0;
        }
        break;
    }
}

extern AreaSVec g_ScratchVectorA_AreaSVec;
void f_UpdateTinyTombaPanicRun(u8 *a) {
    s32 s;
    s32 c;

    switch (a[6]) {
    case 0:
        a[0x146] = 0;
        f_ClearTombaInteractionState(a);
        f_ResetTombaControlState(a);
        f_SetTombaAnimationIfChanged(a, 0xE0, 4);
        f_PlaySoundEffect(0x3A, 0, 0);
        a[0x167] = 0x1E;
        a[7] = 0;
        S16_AT(a, 0x40) = 7;
        S16_AT(a, 0x42) = 0;
        a[6]++;
    case 1:
        a[0x14B] = 3;
        a[0x147] &= 0x7F;
        f_UpdateFreeRoamDashSpeed(a);
        f_UpdateTombaGroundMovementAnimation(a, 0);
        s = (rcos(S16_AT(a, 0x56)) * S16_AT(a, 0x44)) >> 4;
        c = rsin(S16_AT(a, 0x56)) * S16_AT(a, 0x44);
        S32_AT(a, 0x2C) += s;
        S32_AT(a, 0x34) -= c >> 4;
        g_ScratchVectorA_AreaSVec.x = 0;
        if ((u32)(a[0x29] - 2) >= 2) {
            g_ScratchVectorA_AreaSVec.y = U16_AT(a, 0x62);
            g_ScratchVectorA_AreaSVec.z = 0;
            f_ResolveMeshWallCollisions(a + 0x2C, &g_ScratchVectorA_AreaSVec, 0);
        }
        f_AdvanceActorSkeletalAnimation(a);
        S16_AT(a, 0x32) += 0xA;
        f_ResolveFreeRoamTombaGround(a);
        if (a[0x29] != 0) {
            f_UpdateTombaFootstepEffects(a);
            if (a[0x29] != 0) {
                if (S16_AT(a, 0x50) > 0x1400) {
                    f_PlaySoundEffect(3, 0, 0);
                }
                S16_AT(a, 0x50) = 0;
                goto next;
            }
        }
        if ((s16)(S16_AT(a, 0x50) += 0x800) > 0x3000) {
            S16_AT(a, 0x50) = 0x3000;
        }
        S32_AT(a, 0x30) += S16_AT(a, 0x50) << 8;
    next:
        if (a[0x167] == 0) {
            a[5] = 0;
            a[6] = 0;
        } else {
            a[0x167]--;
        }
        break;
    case 2:
        g_TombaCutsceneControl = 0;
        a[0x146] = 0;
        f_ClearTombaInteractionState(a);
        f_ResetTombaControlState(a);
        f_SetTombaAnimationIfChanged(a, 0xDF, 4);
        f_PlaySoundEffect(0x3A, 0, 0);
        S16_AT(a, 0x40) = 0x1E;
        a[6]++;
        break;
    case 3:
        f_AdvanceActorSkeletalAnimation(a);
        f_UpdateTombaModelOrientationFromFacing(a);
        if (--S16_AT(a, 0x40) == 0) {
            g_TombaCutsceneControl = 1;
            a[4] = 4;
            a[5] = 0x20;
            a[6] = 0;
            a[7] = 0;
        }
        break;
    }
}

extern u16 g_TombaTargetYaw;
/* Turns Tomba to g_TombaTargetYaw and then waits (areas with free movement). */
void f_UpdateFreeRoamTurnToTargetYaw(Tomba *tomba)
{
    u16 ang;

    switch (tomba->step) {
    case 0:
        S16_AT(tomba, 0x58) = 0;
        g_TombaCutsceneControl = 0;
        tomba->step++;
        f_SetTombaAnimationIfChanged(tomba, 2, 0);
    case 1:
        ang = g_TombaTargetYaw & 0xFFF;
        if ((tomba->rotY = f_StepWrappedAngleToward(ang, tomba->rotY, 0x100)) == ang) {
            tomba->step++;
            g_TombaCutsceneControl = 1;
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
    tomba->unk50 += 0x800;
    if (tomba->unk50 > 0x3000) {
        tomba->unk50 = 0x3000;
    }
    POS_Y(tomba) += tomba->unk50 << 8;
}

extern void SetDrawMode(void *, s32, s32, s32, s32);
static inline s32 bebc_yaw(Tomba *tomba, s32 x, s32 z) {
    return ratan2(tomba->z - z, x - tomba->x);
}
/* Tomba goes to a door or to somebody by himself; a.s1_152 = what for (0x1000 a door, 0x1100 a passage,
 * 0x1200 a talk, 0x1400 and 0x1800 others), b = the actor. */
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
                s32 p = *(u16 *)&D_1F80026C;
                s32 q = *(u16 *)&D_1F800270;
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

void f_UpdateCircusTombaActionState36(u8 *a)
{
    switch (a[6]) {
    case 0:
        *(s16 *)(a + 0x40) = 0x11;
        *(s16 *)(a + 0x44) = 0x1000;
        a[6]++;
        f_SetTombaAnimationIfChanged(a, 4, 0);
    case 1: {
        s32 x = (rcos(*(s16 *)(a + 0x56)) * *(s16 *)(a + 0x44)) >> 4;
        s32 z = rsin(*(s16 *)(a + 0x56)) * *(s16 *)(a + 0x44);

        *(s32 *)(a + 0x2C) += x;
        *(s32 *)(a + 0x34) -= z >> 4;
        f_AdvanceActorSkeletalAnimation(a);
        if (*(s16 *)(a + 0x40) % 7 == 0) {
            f_PlaySoundEffect(0, 5, 0);
        }
        if (--*(s16 *)(a + 0x40) == 0) {
            a[6]++;
        }
        break;
    }
    case 2:
        a[5] = 0;
        a[6] = 0;
        a[7] = 0;
        f_SetTombaAnimationIfChanged(a, 2, 6);
        if (g_ScriptedInteractionMode == 1) {
            g_TombaCutsceneControl = 1;
        }
        break;
    case 5:
        *(s16 *)(a + 0x40) = 0x11;
        *(s16 *)(a + 0x44) = 0x800;
        a[6] = 1;
        f_SetTombaAnimationIfChanged(a, 4, 0);
        break;
    default:
        return;
    }
    a[0x29] = 0x81;
}

void f_UpdateCircusTombaActionState37(u8 *a)
{
    s32 r = f_AdvanceActorSkeletalAnimation(a);

    switch (a[6]) {
    case 0: {
        u8 *t;

        g_TombaCutsceneControl = 0;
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
                g_TombaCutsceneControl = g_ScriptedInteractionMode;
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
    *(s16 *)(a + 0x50) += 0x800;
    if (*(s16 *)(a + 0x50) > 0x3000) {
        *(s16 *)(a + 0x50) = 0x3000;
    }
    *(s32 *)(a + 0x30) += *(s16 *)(a + 0x50) << 8;
}

extern u8 g_MaxHp;
extern u8 g_StoredEquippedClothes;
extern u16 D_801FE0E0;
extern u8 g_DiscReadPending_s8Array;
extern s32 D_800ED014;
extern u32 g_CurrentAreaResourceOffsets[];
u8 *f_SpawnTransientEffect();
void f_UpdateTombaCureScene(u8 *a) {
    s32 v[3];
    s16 dx; s16 dz;
    s32 f;
    u8 *e;
    s32 q;

    switch (a[6]) {
    case 0:
        f_AdvanceActorSkeletalAnimation(a);
        g_TombaCutsceneControl = 0;
        if (g_ScriptedInteractionMode == 1) {
            if (f_IsTombaCarryingOrStunned(a) != 0) {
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
        g_TombaCutsceneControl = 1;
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

extern u16 g_ButtonsPressedThisFrame;
extern u16 g_ScriptedButtonsPressed;
extern u16 g_ScriptedButtonsHeld;
extern u16 g_AttackButton;
static inline s32 inl_8010FC30(Tomba *tomba) {
    s32 t;
    if (!(g_ButtonsPressedThisFrame & g_AttackButton)) {
        return 0;
    }
    t = f_TryStartFreeRoamInteraction(tomba);
    if (t != 0) {
        if (t == 1) {
            tomba->flags = 3;
            tomba->state = 4;
            tomba->subState = 0x25;
            tomba->step = 0;
            g_ScriptedButtonsPressed = 0;
            g_ScriptedButtonsHeld = 0;
        }
        return 1;
    }
    return 0;
}
void f_UpdateTinyTombaStandAndWalk(Tomba *tomba) {
    s16 v[6];
    s32 s, c;
    s32 t;
    u8 *p;
    u8 *n;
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
        s = (rcos(tomba->rotY) * tomba->speed) >> 4;
        c = rsin(tomba->rotY) * tomba->speed;
        POS_X(tomba) += s;
        POS_Z(tomba) -= c >> 4;
        g_ScratchVectorA_AreaSVec.x = 0;
        if ((u32)(tomba->onGround - 2) >= 2) {
            g_ScratchVectorA_AreaSVec.y = tomba->bodyHeight;
            g_ScratchVectorA_AreaSVec.z = 0;
            f_ResolveMeshWallCollisions(POS(tomba), &g_ScratchVectorA_AreaSVec, 0);
        }
        if (!inl_8010FC30(tomba)) {
            if (tomba->facing & 0x80) {
                if (g_ScriptedInteractionMode == 0) {
                    t = f_AdvanceActorSkeletalAnimation(tomba);
                    if (tomba->dashing != 0) {
                        f_SetTombaAnimationIfChanged(tomba, 0x11, 2);
                    } else {
                        if (tomba->animation == 0x11) {
                            f_SetTombaAnimationIfChanged(tomba, 2, 2);
                        }
                        f_UpdateTombaIdleAnimationSequence(tomba, t);
                    }
                } else {
                    f_SetTombaAnimationIfChanged(tomba, 2, 4);
                    f_AdvanceActorSkeletalAnimation(tomba);
                }
            } else {
                tomba->subState = 1;
                tomba->step = 0;
                f_UpdateTombaGroundMovementAnimation(tomba, 1);
                p = POS(tomba);
                v[1] = S16_AT(p, 2);
                v[3] = S16_AT(p, 6) + tomba->heightOffset;
                v[5] = S16_AT(p, 0xA);
                n = (u8 *)f_SpawnTransientEffectAtFixedPosition(0x35, v, -0x5A);
                if (n != 0) {
                    n[0x28] |= 0x80;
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
        tomba->unk50 += 0x800;
        if (tomba->unk50 > 0x3000) {
            tomba->unk50 = 0x3000;
        }
        POS_Y(tomba) += tomba->unk50 << 8;
    }
    if (tomba->subState == 0) {
        D_800BF81E = 1;
    }
}

static inline s32 inl_8010FF78(Tomba *tomba) {
    s32 t;
    if (!(g_ButtonsPressedThisFrame & g_AttackButton)) {
        return 0;
    }
    t = f_TryStartFreeRoamInteraction(tomba);
    if (t != 0) {
        if (t == 1) {
            tomba->flags = 3;
            tomba->state = 4;
            tomba->subState = 0x25;
            tomba->step = 0;
            g_ScriptedButtonsPressed = 0;
            g_ScriptedButtonsHeld = 0;
        }
        return 1;
    }
    return 0;
}
void f_UpdateTinyTombaWalk(Tomba *tomba) {
    s16 v[6];
    s32 s, c;
    u8 *p;
    u8 *n;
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
        s = (rcos(tomba->rotY) * tomba->speed) >> 4;
        c = rsin(tomba->rotY) * tomba->speed;
        POS_X(tomba) += s;
        POS_Z(tomba) -= c >> 4;
        g_ScratchVectorA_AreaSVec.x = 0;
        if ((u32)(tomba->onGround - 2) >= 2) {
            g_ScratchVectorA_AreaSVec.y = tomba->bodyHeight;
            g_ScratchVectorA_AreaSVec.z = 0;
            f_ResolveMeshWallCollisions(POS(tomba), &g_ScratchVectorA_AreaSVec, 0);
        }
        f_AdvanceActorSkeletalAnimation(tomba);
        if (!inl_8010FF78(tomba)) {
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
        if (tomba->moveSide == 4 && !(g_FrameCounter & 3)) {
            p = POS(tomba);
            v[1] = S16_AT(p, 2);
            v[3] = S16_AT(p, 6) + tomba->heightOffset;
            v[5] = S16_AT(p, 0xA);
            n = (u8 *)f_SpawnTransientEffectAtFixedPosition(0x35, v, -0x5A);
            if (n != 0) {
                n[0x28] |= 0x80;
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
            tomba->unk50 += 0x800;
            if (tomba->unk50 > 0x3000) {
                tomba->unk50 = 0x3000;
            }
            POS_Y(tomba) += tomba->unk50 << 8;
        }
        if (tomba->subState == 1) {
            D_800BF81E = 1;
        }
        break;
    }
}

void f_UpdateFreeRoamWeaponActor();
void f_SpawnFreeRoamWeaponActor(u8 *a)
{
    u8 *p;
    s32 k;

    k = a[6];
    switch (k) {
    case 0:
        p = f_AllocateWorldActor();
        if (p != NULL) {
            *(s16 *)(p + 0x2E) = S16_AT(a, 0x2E);
            *(s16 *)(p + 0x32) = S16_AT(a, 0x32);
            *(s16 *)(p + 0x36) = S16_AT(a, 0x36);
            *(s16 *)(p + 0x56) = S16_AT(a, 0x56);
            *(void **)(p + 0x1C) = f_UpdateFreeRoamWeaponActor;
            p[2] = 7;
        }
        a[0x146] = 1;
        a[6]++;
        f_SetTombaAnimationIfChanged(a, 0x99, 5);
        S16_AT(a, 0x40) = 0xD;
        break;
    case 1:
        f_AdvanceActorSkeletalAnimation(a);
        if (--S16_AT(a, 0x40) == 0) {
            a[0x146] = 2;
            S16_AT(a, 0x40) = 3;
            a[6]++;
            (*(u8 **)(a + 0x10))[0x2B] = k;
        }
        break;
    case 2:
        if (--S16_AT(a, 0x40) == 0) {
            if (g_ScriptedInteractionMode == 2) {
                g_ScriptedInteractionMode = 0;
            }
            a[0x146] = 0;
            a[5] = 0;
            a[6] = 0;
            a[7] = 0;
            f_SetTombaAnimationIfChanged(a, 2, 6);
        }
        break;
    }
}

static inline void inl_801103D8_fx(Tomba *tomba) {
    s32 m;
    f_AdvanceActorSkeletalAnimation(tomba);
    m = g_FrameCounter;
    if (!(m & 7)) {
        if (m & 8) {
            f_PlaySoundEffect(0, -3, 0);
        } else {
            f_PlaySoundEffect(0, 5, 0);
        }
    }
}
static inline void inl_801103D8_go(Tomba *tomba, s32 x, s32 y) {
    tomba->subState = 0;
    tomba->step = 0;
    tomba->subStep = 0;
    f_SetTombaAnimationIfChanged(tomba, x, y);
}
void f_UpdateTinyTombaPushObject(u8 *a) {
    u8 *b = PTR_AT(a, 0x10);
    s32 dx, dz;
    AreaSVec *v;
    switch (a[6]) {
    case 0:
        f_ReadFreeRoamDirectionInput(a);
        f_UpdateFreeRoamMovementSpeed(a);
        if (S16_AT(a, 0x44) != 0) {
            if (b[3] == 0) {
                S16_AT(PTR_AT(b, 0xC0), 0xC) += S16_AT(a, 0x44) >> 5;
            }
            inl_801103D8_fx(a);
        }
        S16_AT(b, 0x56) = S16_AT(a, 0x56);
        dx = (rcos(S16_AT(a, 0x56)) * S16_AT(a, 0x44)) >> 4;
        dz = (rsin(S16_AT(a, 0x56)) * S16_AT(a, 0x44)) >> 4;
        v = &g_ScratchVectorA_AreaSVec;
        S32_AT(b, 0x2C) += dx;
        S32_AT(b, 0x34) -= dz;
        v->x = 0;
        v->y = S16_AT(b, 0x86) - S16_AT(b, 0x84);
        v->z = 0;
        f_ResolveMeshWallCollisions(b + 0x2C, v, 1);
        dx = (rcos(S16_AT(b, 0x56) + 0x800) * (S16_AT(a, 0x80) + S16_AT(b, 0x80) - 0x1E)) >> 12;
        dz = (rsin(S16_AT(b, 0x56) + 0x800) * (S16_AT(a, 0x80) + S16_AT(b, 0x80) - 0x1E)) >> 12;
        S16_AT(a, 0x2E) = S16_AT(b, 0x2E) + dx;
        S16_AT(a, 0x36) = S16_AT(b, 0x36) - dz;
        v->x = 0;
        if ((u32)(a[0x29] - 2) >= 2) {
            v->y = U16_AT(a, 0x62);
            v->z = 0;
            f_ResolveMeshWallCollisions(a + 0x2C, v, 0);
        }
        S16_AT(b, 0x2E) = S16_AT(a, 0x2E) - dx;
        S16_AT(b, 0x36) = S16_AT(a, 0x36) + dz;
        if (b[0xBF] == 2) {
            b[0] = 2;
            inl_801103D8_go(a, 2, 6);
        } else if (g_ButtonsPressedThisFrame & g_AttackButton) {
            b[0xBF] = 0;
            b[0] = 1;
            inl_801103D8_go(a, 2, 6);
        }
        break;
    case 1:
        dx = S16_AT(a, 0x7A) - S16_AT(b, 0x2E);
        dz = S16_AT(a, 0x7E) - S16_AT(b, 0x36);
        dx = (dx << 8) / 16;
        dz = (dz << 8) / 16;
        S16_AT(a, 0x4E) = dx;
        S16_AT(a, 0x52) = dz;
        S16_AT(a, 0x40) = 0x10;
        a[6]++;
        break;
    case 2:
        inl_801103D8_fx(a);
        if (b[3] == 0) {
            S16_AT(PTR_AT(b, 0xC0), 0xC) += 0x70;
        }
        S16_AT(b, 0x56) = S16_AT(a, 0x56);
        S32_AT(b, 0x2C) += S16_AT(a, 0x4E) << 8;
        S32_AT(b, 0x34) += S16_AT(a, 0x52) << 8;
        dx = (rcos(S16_AT(b, 0x56) + 0x800) * (S16_AT(a, 0x80) + S16_AT(b, 0x80) - 0x1E)) >> 12;
        dz = (rsin(S16_AT(b, 0x56) + 0x800) * (S16_AT(a, 0x80) + S16_AT(b, 0x80) - 0x1E)) >> 12;
        S16_AT(a, 0x2E) = S16_AT(b, 0x2E) + dx;
        S16_AT(a, 0x36) = S16_AT(b, 0x36) - dz;
        if (--S16_AT(a, 0x40) == 0) {
            b[0] = 5;
            b[0x5E] = 2;
            b[0xBF] = 0;
            b[6] = 0;
            g_ScriptedInteractionMode = 0;
            inl_801103D8_go(a, 2, 6);
        }
        break;
    }
}

extern u8 D_1F80027A;
extern u8 g_ItemUseState;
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

typedef struct { s16 a, b, c; } T6;
extern s16 g_ScratchVectorA_s16Array[];
extern s32 rsin();
extern T6 D_80131C70_T6Array[];
extern T6 D_80131C58_T6Array[];
static inline s32 e3d8_probe(s32 *pos, u8 *a) {
    s16 *v = g_ScratchVectorA_s16Array;

    v[0] = 0;
    v[1] = S16_AT(a, 0x62);
    v[2] = 0;
    return f_FindMeshGroundHeight(pos, v, 0);
}
/* Tomba on a ladder: a[7] low half = which one, 0x10 = down. */
void f_UpdateTinyTombaClimbLadder(u8 *a) {
    s16 *v;
    s32 c;
    s32 sn;
    s16 dx;
    s16 dz;
    T6 *t;
    u8 w;
    s32 ang = 0;

    switch (a[6]) {
    case 0: /* go to its foot or to its top */
        {
            s32 i;
            w = a[7];
            i = w & 0xF;
            if (w & 0x10) {
                t = &D_80131C70_T6Array[i];
            } else {
                t = &D_80131C58_T6Array[i];
            }
        }
        dz = t->b - U16_AT(a, 0x36);
        dx = t->a - U16_AT(a, 0x2E);
        S16_AT(a, 0x7A) = t->c;
        S16_AT(a, 0x7C) = ratan2(-dz, dx) & 0xFFF;
        a[6]++;
        S16_AT(a, 0x40) = 12;
        S16_AT(a, 0x4E) = (dx << 8) / 12;
        S16_AT(a, 0x52) = (dz << 8) / 12;
        f_SetTombaAnimationIfChanged(a, 8, 3);
        break;
    case 1: /* walking there */
        f_AdvanceActorSkeletalAnimation(a);
        S16_AT(a, 0x56) = f_StepWrappedAngleToward(S16_AT(a, 0x7C), S16_AT(a, 0x56), 0x100);
        S32_AT(a, 0x2C) += S16_AT(a, 0x4E) << 8;
        S32_AT(a, 0x34) += S16_AT(a, 0x52) << 8;
        if (--S16_AT(a, 0x40) == 0) {
            a[6]++;
            f_SetTombaAnimationIfChanged(a, 2, 6);
        }
        break;
    case 2: /* turn and take hold */
        f_AdvanceActorSkeletalAnimation(a);
        {
        s16 r;
        r = f_StepWrappedAngleToward(S16_AT(a, 0x7A), S16_AT(a, 0x56), 0x100);
        S16_AT(a, 0x56) = r;
        ang = S16_AT(a, 0x7A);
        if (r == ang) {
            /* down: step off the edge */
            if (a[7] & 0x10) {
                s32 q = ang;
                __asm__("" : "+r"(q));
                a[0x29] = 0;
                g_WaterHeight = 0;
                S16_AT(a, 0x32) += 0x40;
                {
                    s32 cc = (rcos(q + 0x800) * 110) >> 12;
                    s32 ss = rsin(S16_AT(a, 0x7A) + 0x800);
                    S16_AT(a, 0x2E) += cc;
                    S16_AT(a, 0x36) -= (ss * 110) >> 12;
                }
                f_SetTombaAnimationIfChanged(a, 0x42, 4);
            } else {
                f_SetTombaAnimationIfChanged(a, 0x41, 4);
                S16_AT(a, 0x40) = 0x10;
            }
            a[6]++;
        }
        }
        break;
    case 3: /* climbing */
        f_AdvanceActorSkeletalAnimation(a);
        /* until the ground */
        if (a[7] & 0x10) {
            S16_AT(a, 0x32) += 0x14;
            a[0x29] = e3d8_probe((s32 *)(a + 0x2C), a);
            if (a[0x29] != 0) {
                a[6]++;
                f_SetTombaAnimationIfChanged(a, 2, 2);
                g_WaterHeight = g_GroundHeight;
                a[0x29] &= 1;
                if (a[0x29] != 0) {
                    a[0x29] |= 0x80;
                }
            }
        } else {
            /* up: until there is no wall in front */
            S16_AT(a, 0x32) -= 0x14;
            if (S16_AT(a, 0x40) == 0) {
                { s32 q; s32 sn;
                q = (rcos(S16_AT(a, 0x7A)) * 300) >> 12;
                sn = rsin(S16_AT(a, 0x7A));
                v = g_ScratchVectorA_s16Array;
                v[0] = q; 
                v[1] = 0;
                v[2] = -(sn * 300) >> 12;
                if (f_ProbeSceneTriangleGrid((s32 *)(a + 0x2C), v) == 0) {
                    a[6] = 6;
                    f_SetTombaAnimationIfChanged(a, 0x19, 2);
                }
                }
            } else {
                S16_AT(a, 0x40)--;
            }
        }
        if (!(g_FrameCounter & 3)) {
            f_PlaySoundEffect(5, 3, -0x3C);
        }
        break;
    case 4: /* turn round and give the control back */
        f_AdvanceActorSkeletalAnimation(a);
        S16_AT(a, 0x56) = f_StepWrappedAngleToward((s16)(U16_AT(a, 0x7A) + 0x800), S16_AT(a, 0x56), 0x100);
        if (S16_AT(a, 0x56) == ((S16_AT(a, 0x7A) + 0x800) & 0xFFF)) {
            a[4] = 4;
            a[5] = 0x24;
            a[6] = 0;
        }
        break;
    case 6: /* the top: a jump */
        if (S16_AT(a, 0x17E) >= 0) {
            S16_AT(a, 0x32) -= 0x30;
        } else {
            S16_AT(a, 0x32) -= 0x18;
        }
        f_AdvanceActorSkeletalAnimation(a);
        if (U16_AT(*(u8 **)(a + 0x38), 2) >= 2) {
            S16_AT(a, 0x44) = 0x1000;
            a[0x145] = 1;
            S16_AT(a, 0x4A) = 0;
            a[6]++;
        }
        break;
    case 7: /* over the edge */
        c = (rcos(S16_AT(a, 0x56)) * S16_AT(a, 0x44)) >> 4;
        sn = (rsin(S16_AT(a, 0x56)) * S16_AT(a, 0x44)) >> 4;
        S32_AT(a, 0x2C) += c;
        S32_AT(a, 0x34) -= sn;
        S16_AT(a, 0x4A) += 0x580;
        if (S16_AT(a, 0x4A) > 0) {
            a[0x145] = 2;
            a[6]++;
        }
        S32_AT(a, 0x30) += S16_AT(a, 0x4A) << 8;
        f_AdvanceActorSkeletalAnimation(a);
        break;
    case 8: /* landing */
        c = (rcos(S16_AT(a, 0x56)) * S16_AT(a, 0x44)) >> 4;
        sn = (rsin(S16_AT(a, 0x56)) * S16_AT(a, 0x44)) >> 4;
        S32_AT(a, 0x2C) += c;
        S32_AT(a, 0x34) -= sn;
        S16_AT(a, 0x4A) += 0x360;
        if (S16_AT(a, 0x4A) > 0x3000) {
            S16_AT(a, 0x4A) = 0x3000;
        }
        S32_AT(a, 0x30) += S16_AT(a, 0x4A) << 8;
        f_AdvanceActorSkeletalAnimation(a);
        a[0x29] = e3d8_probe((s32 *)(a + 0x2C), a);
        if (a[0x29] != 0) {
            f_PlaySoundEffect(3, 0, 0);
            a[4] = 4;
            a[5] = 0x24;
            a[6] = 0;
            g_WaterHeight = g_GroundHeight;
            a[0x29] &= 1;
            if (a[0x29] != 0) {
                a[0x29] |= 0x80;
            }
        }
        break;
    }
}

static inline s32 probe_10f8(s32 *pos, u8 *a) {
    s16 *v = g_ScratchVectorA;

    v[0] = 0;
    v[1] = S16_AT(a, 0x62);
    v[2] = 0;
    return f_FindMeshGroundHeight(pos, v, 0);
}
/* Tomba goes into the water of the well and comes out: 0-8 in, 9-16 out. */
void f_UpdateTinyTombaJumpIntoWell(u8 *a) {
    s16 dx, dz;
    s32 q;
    s16 *t;

    f_AdvanceActorSkeletalAnimation(a);
    switch (a[6]) {
    case 0: /* walk to the edge */
        t = D_80131C88;
        dz = t[2] - U16_AT(a, 0x36);
        dx = t[0] - U16_AT(a, 0x2E);
        S16_AT(a, 0x7A) = t[3];
        S16_AT(a, 0x7C) = ratan2(-dz, dx) & 0xFFF;
        q = dx << 8;
        if (q < 0) {
            q += 7;
        }
        q >>= 3;
        S16_AT(a, 0x52) = (dz << 8) / 8;
        S16_AT(a, 0x4E) = q;
        S16_AT(a, 0x40) = 8;
        a[6]++;
        f_SetTombaAnimationIfChanged(a, 8, 3);
        break;
    case 1:
        S16_AT(a, 0x56) = f_StepWrappedAngleToward(S16_AT(a, 0x7C), S16_AT(a, 0x56), 0x100);
        S32_AT(a, 0x2C) += S16_AT(a, 0x4E) << 8;
        S32_AT(a, 0x34) += S16_AT(a, 0x52) << 8;
        if (--S16_AT(a, 0x40) == 0) {
            a[6]++;
            f_SetTombaAnimationIfChanged(a, 2, 6);
        }
        break;
    case 2: /* turn */
    case 10:
        S16_AT(a, 0x56) = f_StepWrappedAngleToward(S16_AT(a, 0x7A), S16_AT(a, 0x56), 0x100);
        if (S16_AT(a, 0x56) == S16_AT(a, 0x7A)) {
            a[6]++;
        }
        break;
    case 3: /* jump in */
        f_SetTombaAnimationIfChanged(a, 0x14, 3);
        S16_AT(a, 0x44) = 0x2000;
        S16_AT(a, 0x4A) = -0x3000;
        a[0x29] = 0;
        a[6]++;
        g_WaterHeight = 0;
        break;
    case 4: /* in the air */
        {
            s32 c = (rcos(S16_AT(a, 0x56)) * S16_AT(a, 0x44)) >> 4;
            s32 sn = (rsin(S16_AT(a, 0x56)) * S16_AT(a, 0x44)) >> 4;
            S32_AT(a, 0x2C) += c;
            S32_AT(a, 0x34) -= sn;
        }
        S16_AT(a, 0x4A) += 0x360;
        if (S16_AT(a, 0x4A) > 0x3000) {
            S16_AT(a, 0x4A) = 0x3000;
        }
        S32_AT(a, 0x30) += S16_AT(a, 0x4A) << 8;
        if (S16_AT(a, 0x36) >= 0x3447) {
            f_SetTombaAnimationIfChanged(a, 0x29, 4);
            f_PlaySoundEffect(5, 0, 0);
            S16_AT(a, 0x40) = 6;
            a[6]++;
        }
        break;
    case 5: /* under the water */
    case 12:
        if (--S16_AT(a, 0x40) == 0) {
            a[6]++;
        }
        break;
    case 6: /* sink; from a certain depth the other section is asked for (a.s1_6A) */
        if (!(g_FrameCounter & 3)) {
            f_PlaySoundEffect(0x27, -3, -0x46);
        }
        f_SetTombaAnimationIfChanged(a, 0x3D, 0);
        S16_AT(a, 0x32) += 0x14;
        if (S16_AT(a, 0x32) >= -0xA8B) {
            S16_AT(a, 0x6A) = 0x200C;
            if (S16_AT(a, 0x32) >= -0x7CF) {
                S16_AT(a, 0x32) = -0x7D0;
            }
        }
        break;
    case 7: /* sinking in the other section, until the bottom */
        if (!(g_FrameCounter & 3)) {
            f_PlaySoundEffect(0x27, -3, -0x46);
        }
        f_SetTombaAnimationIfChanged(a, 0x3D, 0);
        S16_AT(a, 0x32) += 0x14;
        if (S16_AT(a, 0x32) >= -0x707) {
            a[0x29] = probe_10f8((s32 *)(a + 0x2C), a);
            if (a[0x29] != 0) {
                a[6]++;
                f_SetTombaAnimationIfChanged(a, 2, 2);
                f_PlaySoundEffect(3, 0, 0);
                g_WaterHeight = g_GroundHeight;
                a[0x29] &= 1;
                if (a[0x29] != 0) {
                    a[0x29] |= 0x80;
                }
            }
        }
        break;
    case 8: /* turn round and give the control back */
        S16_AT(a, 0x56) = f_StepWrappedAngleToward((s16)(U16_AT(a, 0x7A) + 0x800), S16_AT(a, 0x56), 0x100);
        if (S16_AT(a, 0x56) == ((S16_AT(a, 0x7A) + 0x800) & 0xFFF)) {
            a[4] = 4;
            a[5] = 0x24;
            a[6] = 0;
        }
        break;
    case 9: /* the way out: go to the place */
        t = D_80131C90;
        dz = t[2] - U16_AT(a, 0x36);
        dx = t[0] - U16_AT(a, 0x2E);
        S16_AT(a, 0x7A) = ratan2(-dz, dx) & 0xFFF;
        a[6]++;
        break;
    case 11: /* start to swim up */
        {
            s32 c = (rcos(S16_AT(a, 0x56)) * 100) >> 12;
            s32 sn = rsin(S16_AT(a, 0x56));
            t = D_80131C90;
            S16_AT(a, 0x2E) = t[0] - c;
            S16_AT(a, 0x36) = t[2] + ((sn * 100) >> 12);
        }
        f_SetTombaAnimationIfChanged(a, 0x29, 4);
        f_PlaySoundEffect(5, 0, 0);
        S16_AT(a, 0x40) = 4;
        a[6]++;
        break;
    case 13: /* swim up, asking for the other section */
        if (!(g_FrameCounter & 3)) {
            f_PlaySoundEffect(0x27, -3, -0x46);
        }
        f_SetTombaAnimationIfChanged(a, 0x34, 0);
        S16_AT(a, 0x32) -= 0x14;
        if (S16_AT(a, 0x32) < -0x8FC) {
            S16_AT(a, 0x6A) = 0x200C;
            if (S16_AT(a, 0x32) < -0xB54) {
                S16_AT(a, 0x32) = -0xB54;
            }
        }
        break;
    case 14: /* the last part, then jump out */
        if (!(g_FrameCounter & 3)) {
            f_PlaySoundEffect(0x27, -3, -0x46);
        }
        f_SetTombaAnimationIfChanged(a, 0x34, 0);
        S16_AT(a, 0x32) -= 0x14;
        if (S16_AT(a, 0x32) < -0x10C7) {
            f_SetTombaAnimationIfChanged(a, 0x14, 3);
            S16_AT(a, 0x44) = 0x2000;
            S16_AT(a, 0x4A) = -0x2000;
            S16_AT(a, 0x56) = 0x400;
            a[6]++;
        }
        break;
    case 15: /* in the air */
        {
            s32 c = (rcos(S16_AT(a, 0x56)) * S16_AT(a, 0x44)) >> 4;
            s32 sn = (rsin(S16_AT(a, 0x56)) * S16_AT(a, 0x44)) >> 4;
            S32_AT(a, 0x2C) += c;
            S32_AT(a, 0x34) -= sn;
        }
        S16_AT(a, 0x4A) += 0x360;
        if (S16_AT(a, 0x4A) > 0x3000) {
            S16_AT(a, 0x4A) = 0x3000;
        }
        S32_AT(a, 0x30) += S16_AT(a, 0x4A) << 8;
        if (S16_AT(a, 0x32) >= -0x1053) {
            a[0x29] = probe_10f8((s32 *)(a + 0x2C), a);
            if (a[0x29] != 0) {
                S16_AT(a, 0x40) = 0xA;
                a[6]++;
                f_SetTombaAnimationIfChanged(a, 0x16, 6);
                f_PlaySoundEffect(3, 0, 0);
                g_WaterHeight = g_GroundHeight;
                a[0x29] &= 1;
                if (a[0x29] != 0) {
                    a[0x29] |= 0x80;
                }
            }
        }
        break;
    case 16: /* landing */
        if (--S16_AT(a, 0x40) == 0) {
            a[5] = 0;
            a[6] = 0;
            a[7] = 0;
            f_SetTombaAnimationIfChanged(a, 2, 4);
        }
        break;
    }
}

extern u16 g_DashButton;
/* Circus-specific Tomba action router used by restricted/scripted movement states. */
void f_UpdateCircusRestrictedTombaActionState(Tomba *tomba) {
    u8 *o;
    /* dashing: the button, or a status that makes him run */
    if ((g_ButtonsHeld & g_DashButton) || (tomba->statusFlags & 0x30)) {
        tomba->dashing = 1;
    } else {
        tomba->dashing = 0;
    }
    switch (tomba->subState) {
    case 0x0: /* If a scene starts, the scripted state takes him from the ground, the air or an item. */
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
        f_UpdateTinyTombaPushObject(tomba);
        if (g_ScriptedInteractionMode != 0 && tomba->subState == 2) {
            tomba->flags = 3;
            g_TombaCutsceneControl = 1;
            tomba->state = 4;
            g_ScriptedButtonsPressed_s16 = 0;
            g_ScriptedButtonsHeld_s16 = 0;
        }
        break;
    case 0x3:
        f_SpawnFreeRoamWeaponActor(tomba);
        break;
    case 0x4: /* in the middle of a scene */
        o = tomba->linked;
        switch (tomba->step) {
        case 0:
            o[0x2B] = 1;
            tomba->step++;
            g_TombaCutsceneControl = 1;
        case 1: /* until it ends */
            f_AdvanceActorSkeletalAnimation(tomba);
            if (g_ScriptedInteractionMode == 0) {
                g_TombaCutsceneControl = 0;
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
    case 0x6: /* a ladder, the water of the well */
        f_UpdateTinyTombaClimbLadder(tomba);
        break;
    case 0x7:
        f_UpdateTinyTombaJumpIntoWell(tomba);
        break;
    case 0x11: /* clothes, items */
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
    case 0x38: /* fits of laughter and crying */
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
    case 0x1F: /* to a door or to somebody */
        f_UpdateTinyTombaWalkToInteraction(tomba);
        break;
    case 0x29:
        f_UpdateTombaCureScene(tomba);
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
#define TAIL if (g_ScriptedInteractionMode == 0) { a[5] = 0x20; a[6] = 0; } return
static inline void inl_8010F948(Tomba *tomba)
{
    u8 *o = tomba->linked;

    switch (tomba->step) {
    case 0:
        o[0x2B] = 1;
        tomba->step++;
        g_TombaCutsceneControl = 1;
    case 1:
        f_AdvanceActorSkeletalAnimation(tomba);
        if (g_ScriptedInteractionMode == 0) {
            g_TombaCutsceneControl = 0;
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
/* Main Circus Village Tomba action-state router, including overlay action states 0x20 through 0x28. */
void f_UpdateCircusTombaActionState(u8 *a) {
    s32 k;

    switch (a[5]) {
    case 0x0: /* 0 to 2: standing, running, in the air */
        f_UpdateTinyTombaStandAndWalk(a);
        TAIL;
    case 0x1: /* 0x20 on: scripted ones */
        f_UpdateTinyTombaWalk(a);
        return;
    case 0x2:
        f_UpdateTinyTombaPushObject(a);
        if (g_ScriptedInteractionMode == 0) {
            g_TombaCutsceneControl = 0;
            a[4] = 1;
        }
        return;
    case 0x3: /* weapon */
        f_SpawnFreeRoamWeaponActor(a);
        return;
    case 0x4: /* in the middle of a scene */
        inl_8010F948(a);
        return;
    case 0x6: /* a ladder, the water of the well */
        f_UpdateTinyTombaClimbLadder(a);
        return;
    case 0x7:
        f_UpdateTinyTombaJumpIntoWell(a);
        return;
    case 0x11: /* clothes, items */
        f_UpdateTombaEquipmentChangeAction(a);
        return;
    case 0x12:
        f_UpdateFreeRoamItemUseAction(a);
        TAIL;
    case 0x38: /* fits of laughter and crying */
        f_UpdateTinyTombaStunned(a);
        return;
    case 0x39:
        f_UpdateTinyTombaPanicRun(a);
        return;
    case 0x3A:
        f_UpdateTombaClothesTransformationAction(a);
        return;
    case 0x1B: /* the evil pig robe */
        f_UpdateTombaEvilPigRobePower(a);
        if (g_UsingItem != 0) {
            return;
        }
        g_ScriptedInteractionMode = 0;
        a[5] = 0x20; a[6] = 0; return;
    case 0x1E:
        f_UpdateFreeRoamTurnToTargetYaw(a);
        TAIL;
    case 0x1F: /* to a door or to somebody */
        f_UpdateTinyTombaWalkToInteraction(a);
        TAIL;
    case 0x20: /* the player has control again */
        switch (a[6]) {
        case 0:
            f_SetTombaAnimationIfChanged(a, 2, 6);
            a[6]++;
        case 1:
            g_TombaCutsceneControl = 0;
            a[0x180] = 0x14;
            a[0] = 3;
            a[4] = 1;
            a[5] = 0;
            a[6] = 0;
            a[7] = 0;
            break;
        }
        f_AdvanceActorSkeletalAnimation(a);
        fall_step(a);
        return;
    case 0x21: /* waits, with any animation */
        switch (a[6]) {
        case 0:
            a[6]++;
        case 1:
            f_AdvanceActorSkeletalAnimation(a);
            g_TombaCutsceneControl = 1;
            break;
        }
        TAIL;
    case 0x22: /* waits until the animation ends */
        switch (a[6]) {
        case 0:
            g_TombaCutsceneControl = 0;
            a[6]++;
        case 1:
            if (f_AdvanceActorSkeletalAnimation(a) == 1) {
                g_TombaCutsceneControl = 1;
            }
            if ((s32)D_1F800184 == 1) {
                S16_AT(a, 0x50) = 0;
                S16_AT(a, 0x4A) = 0;
            } else {
                fall_step(a);
            }
            break;
        }
        TAIL;
    case 0x23: /* turns */
        S16_AT(a, 0x58) = 0;
        g_TombaCutsceneControl = 0;
        a[5] = 0x1E;
        a[6]++;
        f_UpdateFreeRoamTurnToTargetYaw(a);
        return;
    case 0x24:
        f_UpdateCircusTombaActionState36(a);
        return;
    case 0x25:
        f_UpdateCircusTombaActionState37(a);
        return;
    case 0x26: /* the same, then stands still */
        switch (a[6]) {
        case 0:
            g_TombaCutsceneControl = 0;
            a[6]++;
        case 1:
            if (f_AdvanceActorSkeletalAnimation(a) == 1) {
                f_SetTombaAnimationIfChanged(a, 2, 4);
                g_TombaCutsceneControl = 1;
            }
            if ((s32)D_1F800184 == 1) {
                S16_AT(a, 0x50) = 0;
                S16_AT(a, 0x4A) = 0;
            } else {
                fall_step(a);
            }
        }
        TAIL;
    case 0x27: /* walks or stands with the script */
        f_AdvanceActorSkeletalAnimation(a);
        if (S16_AT(a, 0x44) == 0) {
            k = 2;
        } else {
            k = 4;
            if ((u16)(g_FrameCounter % 7) == 0) {
                f_PlaySoundEffect(0, 5, 0);
            }
        }
        f_SetTombaAnimationIfChanged(a, k, 2);
        fall_step(a);
        TAIL;
    case 0x28: /* falls when he comes into the area, until the ground */
        f_AdvanceActorSkeletalAnimation(a);
        if (g_GameplayPhase == 5 && a[6] == 0) {
            if (g_GameState.area == 7) {
                S16_AT(a, 0x32) += 0xA;
            }
            if (((s32 (*)())f_ResolveFreeRoamTombaGround)(a) != 0) {
                a[6]++;
                D_800E7EFE = 1;
            }
        }
        TAIL;
    case 0x29:
        f_UpdateTombaCureScene(a);
        TAIL;
    default:
        return;
    }
}

extern u8 g_InteriorTransitionGate;
/* Tomba's update in areas with free movement; the pad is swapped for the script's during scenes. */
void f_UpdateFreeRoamTombaPlayer(Tomba *tomba) {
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
        f_UpdateCircusRestrictedTombaActionState(tomba);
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
        f_UpdateCircusTombaActionState(tomba);
        f_UpdateTombaModelTransforms(tomba);
        g_ButtonsPressedThisFrame = held;
        g_ButtonsHeld = pad;
        break;
    }
}

void f_UpdateTombaWaitForPause(Tomba *tomba)
{
    u8 *o = tomba->linked;

    switch (tomba->step) {
    case 0:
        o[0x2B] = 1;
        tomba->step++;
        g_TombaCutsceneControl = 1;
    case 1:
        f_AdvanceActorSkeletalAnimation(tomba);
        if (g_ScriptedInteractionMode == 0) {
            g_TombaCutsceneControl = 0;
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

extern u8 g_AreaSection;
extern s16 D_1F8001C6;
extern s32 D_1F800184_s32_2;
extern u8 *g_CurrentCooperativeWorker_s8Array;
u8 *f_SpawnFreeRoamMovementHintController(void);
u8 *f_SpawnLinkedActorShadow();
void f_UpdateTinyTombaShadowActor();
void f_InitializeCircusTomba(Tomba *tomba) {
    s32 n;
    u8 *t;
    f_SpawnFreeRoamMovementHintController();
    tomba->active = 1;
    S16_AT(tomba, 0x6A) = 0;
    n = g_AreaSection;
    D_1F8001C6 = 0;
    if (n == 3) {
        g_SceneState[0xE] = 1;
        D_1F800184_s32_2 = 0;
        D_1F8001C6 = 0;
        f_ResetTombaControlState(tomba);
        tomba->state = 4;
        S16_AT(tomba, 0x56) = 0x400;
        t = g_CurrentCooperativeWorker_s8Array;
        *(s16 *)(t + 0x4C) = 4;
        *(s16 *)(t + 0x4E) = n;
        g_SceneState[0x10] = 2;
    } else {
        S16_AT(tomba, 0x56) = 0;
    }
    tomba->rotZ = 0;
    tomba->recoveryTimer = 0;
    f_SetTombaAnimationIfChanged(tomba, 2, 0);
    t = f_SpawnLinkedActorShadow(tomba);
    if (t != 0) {
        *(void **)(t + 0x1C) = f_UpdateTinyTombaShadowActor;
    }
}

typedef struct { s16 a, x, b, y, c, z; } Sc2508;
extern u8 *D_80131D88[];
extern u8 g_CurrentInterior;
extern u8 g_CameraState_u8Array[];
extern Sc2508 g_Camera_Sc2508;
extern u16 D_80131E0C[][3];
extern u16 D_80131E18[];
extern s16 D_80131DBC[][3];
/* Runs when Tomba goes into an interior of this area. */
void f_EnterWeaponlessInterior(void)
{
    Tomba *tomba = g_Tomba;
    u8 *e;
    u8 *g;
    u8 *p;
    u32 o;
    u16 v;
    u16 x, y, z, w;

    o = AS_U16(tomba->groundFlags) & 0xF0;
    p = D_80131D88[g_CurrentInterior];
    p = p + (o >> 1);
    tomba->x = U16_AT(p, 0);
    e = g_CameraState_u8Array;
    if (AS_S16(tomba->appearanceFlags) < 0) {
        tomba->y = U16_AT(p, 2) + 0x46;
    } else {
        tomba->y = U16_AT(p, 2);
    }
    D_1F800184_s32_2 = 0;
    D_1F8001C6 = 0;
    g = g_SceneState;
    v = U16_AT(p, 4);
    tomba->z = v;
    v = U16_AT(p, 6);
    MEMBER_AT(u8, g, 0xE) = 1;
    MEMBER_AT(u8, e, 2) = 2;
    MEMBER_AT(u8, e, 3) = 0;
    tomba->rotY = v;
    if (MEMBER_AT(u8, g, 0xF) == 0xA) {
        g_Camera_Sc2508.x = D_80131E0C[U8_AT(tomba, 0x6A) >> 5][0];
        g_Camera_Sc2508.y = D_80131E0C[U8_AT(tomba, 0x6A) >> 5][1];
        g_Camera_Sc2508.z = D_80131E0C[U8_AT(tomba, 0x6A) >> 5][2];
        f_ResetTombaControlState(tomba);
        tomba->subState = 0x24;
        tomba->step = 0;
    } else if (MEMBER_AT(u8, g, 0xF) == 0xC) {
        tomba->subState = 7;
        tomba->step = 7;
        tomba->subStep = 0;
        tomba->onGround = 0;
        g_WaterHeight = 0;
        tomba->groundFlags = 0;
        g_Camera_Sc2508.x = D_80131E18[0];
        g_Camera_Sc2508.y = D_80131E18[1];
        g_Camera_Sc2508.z = D_80131E18[2];
        U16_AT(tomba, 0x7A) = AS_U16(tomba->rotY);
    } else {
        if (D_80131DBC[MEMBER_AT(u8, g, 0xF)][0] != 0) {
                g_Camera_Sc2508.x = D_80131DBC[MEMBER_AT(u8, g, 0xF)][0];
            g_Camera_Sc2508.y = D_80131DBC[MEMBER_AT(u8, g, 0xF)][1];
            g_Camera_Sc2508.z = D_80131DBC[MEMBER_AT(u8, g, 0xF)][2];
        }
        f_ResetTombaControlState(tomba);
        tomba->subState = 0x24;
        if (MEMBER_AT(u8, g, 0xF) != 9) {
            tomba->step = 0;
        } else {
            tomba->step = 5;
        }
    }
    f_SnapCameraPositionAndRebuildView(e, POS(tomba));
}

extern u8 g_SceneState_u8Array[];
extern u16 *D_80131D88_u16PtrArray[];
extern void f_SetCameraPositionAroundTomba();
/* Runs when Tomba comes out of an interior of this area. */
void f_LeaveWeaponlessInterior(void)
{
    Tomba *tomba = g_Tomba;
    u8 *cam;
    u16 *p;
    u8 *g;
    u16 k;
    s32 r;
    s32 i;
    u16 rs_l6;

    g = g_SceneState_u8Array;
    tomba->forcedOrientation = 0;
    g[0xE] = 0;
    D_1F800184 = NULL;
    {u16 *q; u32 j;
    p = D_80131D88_u16PtrArray[g[0xF]];
    j = AS_U16(tomba->groundFlags) & 0xF0;
    q = p + 4;
    p = (u16 *)((u8 *)q + (j >> 1));}
    tomba->x = p[0];
    cam = g_CameraState_u8Array;
    if (AS_S16(tomba->appearanceFlags) < 0) {
        tomba->y = p[1] + 0x46;
    } else {
        tomba->y = p[1];
    }
    k = p[2];
    D_1F8001C6 = 0;
    tomba->z = k;
    __asm__ volatile("");
    rs_l6 = p[3];
    cam[2] = 3;
    cam[3] = 0;
    tomba->rotY = rs_l6;
    if (g_CurrentInterior == 0xC) {
        tomba->subState = 7;
        tomba->step = 0xE;
        tomba->subStep = 0;
        tomba->groundFlags = 0;
        tomba->onGround = 0;
        g_WaterHeight = 0;
        U16_AT(tomba, 0x7A) = AS_U16(tomba->rotY);
    } else {
        f_ResetTombaControlState(tomba);
        tomba->subState = 0x24;
        tomba->step = 0;
    }
    U16_AT(cam, 0xA) = 0x178;
    *(s32 *)(cam + 0x58) = 0;
    r = AS_U16(tomba->rotY);
    U16_AT(cam, 0x52) = r + 0x800;
    f_SetCameraPositionAroundTomba(cam, (r + 0x1000) & 0xFFF);
    f_SnapCameraPositionAndRebuildView(cam, POS(tomba));
}

void f_PlaceTombaAtInteriorExit(void)
{
    Tomba *tomba = g_Tomba;
    u8 *cam;
    u16 *p;
    u8 *g;
    u16 k;
    s32 r;
    u16 rs_l6;

    g = g_SceneState_u8Array;
    tomba->forcedOrientation = 0;
    g[0xE] = 0;
    D_1F800184 = NULL;
    {u16 *q; u32 j;
    p = D_80131D88_u16PtrArray[g[0xF]];
    j = AS_U16(tomba->groundFlags) & 0xF0;
    q = p + 4;
    p = (u16 *)((u8 *)q + (j >> 1));}
    tomba->x = p[0];
    cam = g_CameraState_u8Array;
    if (AS_S16(tomba->appearanceFlags) < 0) {
        tomba->y = p[1] + 0x46;
    } else {
        tomba->y = p[1];
    }
    tomba->z = p[2];
    __asm__ volatile("");
    D_1F8001C6 = 0;
    tomba->rotY = p[3];
    tomba->active = 0;
    cam[2] = 1;
    cam[3] = 0;
    f_ResetTombaControlState(tomba);
    U16_AT(cam, 0xA) = 0x178;
    *(s32 *)(cam + 0x58) = 0;
    r = AS_U16(tomba->rotY);
    U16_AT(cam, 0x52) = r + 0x800;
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

extern u8 g_Camera[];
extern s16 g_CameraDistance;
extern u8 g_InsideWeaponlessInterior;
void f_PlaceCameraAroundTomba(u8 *a, Tomba *tomba, s32 ang) {
    s32 an = ang & 0xFFF;
    s16 r;
    s16 x, z;
    s32 v, w;
    u8 *c;
    s32 a2;
    s16 len;

    if (a[0x64] == 1) {
        if (g_InsideWeaponlessInterior != 0) {
            r = (u32)-(rcos(S16_AT(a, 0x6E)) * -S16_AT(a, 0x6C)) >> 12;
        } else {
            r = (u32)-(rcos(S16_AT(a, 0xA)) * -S16_AT(a, 0x6C)) >> 12;
        }
    } else {
        r = (u32)-(rcos(S16_AT(a, 0xA)) * (g_CameraDistance + S32_AT(a, 0x58))) >> 12;
    }
    x = tomba->x + ((rcos(an) * r) >> 12);
    z = tomba->z - ((rsin(an) * r) >> 12);
    c = g_Camera;
    z -= U16_AT(c, 0xA);
    x -= U16_AT(c, 2);
    a2 = ratan2(-z, x);
    len = SquareRoot0(x * x + z * z);
    S32_AT(g_Camera, 0) += rcos((s16)a2) * len;
    S32_AT(c, 8) -= rsin((s16)a2) * len;
    if (len < 0x191) {
        a[0x66] |= 1;
    }
}

void f_SetCameraHeight(u8 *a, s16 b)
{
    s16 v;
    s16 y;
    s16 d;
    u8 *c;

    if (a[0x64] == 1) {
        s32 ang;
        if (g_InsideWeaponlessInterior != 0) {
            ang = *(s16 *)(a + 0x6E);
        } else {
            ang = *(s16 *)(a + 0xA);
        }
        v = -(rsin(ang) * *(s16 *)(a + 0x6C)) >> 12;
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

typedef struct {
    s16 a, x, b, y, c, z;
} Sv2dec;
extern u16 D_80131E18_u16Array[][3];
static inline void snap_2dec(u8 *a, u8 *c)
{
    Tomba *tomba = g_Tomba;
    s32 an = (U16_AT(a, 0x52) + 0x800) & 0xFFF;
    s16 r = -(rcos(S16_AT(a, 0xA)) * (S16_AT(c, 0x1E) + S32_AT(a, 0x58))) >> 12;
    s16 x, z;
    x = tomba->x + ((rcos(an) * r) >> 12);
    z = tomba->z - ((rsin(an) * r) >> 12);
    S16_AT(c, 2) = x;
    S16_AT(c, 0xA) = z;
    a[0x66] |= 1;
}
static inline s16 ang_2dec(Tomba *tomba)
{
    s32 neg = 0;
    s16 d = tomba->z - 0x2968;
    s16 v = d;
    s32 q;
    if (d < 0) {
        neg = 1;
        v = -d;
    }
    q = v / 4;
    v = q;
    if (q > 0x300) {
        v = 0x300;
    }
    if (!neg) {
        v = 0x800 - v;
    } else {
        v += 0x800;
    }
    return v;
}
/* The camera of an area where Tomba walks in every direction. */
void f_UpdateFreeRoamCamera(u8 *a) {
    Tomba *tomba = g_Tomba;
    Sv2dec sp;

    /* a[2]: 0 start, 1 follows Tomba, 2 fixed points, 3 wait, 4 and 5 scripted */
    switch (a[2]) {
    case 0: {
        u8 *e = g_CameraState_u8Array;
        u8 *c;
        S16_AT(e, 0x6C) = 0x500;
        S16_AT(e, 0x6E) = 0x100;
        c = g_Camera;
        a[0x65] = 0;
        S32_AT(a, 0x58) = 0;
        S16_AT(c, 0x1E) = -0xA0A;
        S16_AT(a, 0x68) = 0;
        a[3] = 0;
        S16_AT(a, 0xA) = 0x178;
        /* behind him */
        S16_AT(a, 0x52) = tomba->rotY + 0x800;
        MEMBER_AT(s16, a, 0xE) = tomba->y + ((rsin(S16_AT(a, 0xA)) * S16_AT(c, 0x1E)) >> 12);
        if ((u32)(g_GameplayPhase - 5) < 2) {
            S16_AT(a, 0xA) = 0x160;
            S32_AT(a, 0x58) = 0x320;
            a[2] = 5;
            snap_2dec(a, c);
            f_SetCameraHeight(a, S16_AT(a, 0x3E));
            f_SnapCameraPositionAndRebuildView(a, POS(tomba));
            break;
        }
        /* section 3 starts at a fixed point */
        if (g_AreaSection == 3) {
            S16_AT(c, 2) = D_80131E18_u16Array[1][0];
            S16_AT(c, 6) = D_80131E18_u16Array[1][1];
            S16_AT(c, 0xA) = D_80131E18_u16Array[1][2];
            a[2] = 2;
            a[3] = 0;
        } else {
            snap_2dec(a, c);
            a[2] = 3;
        }
        break;
    }
    case 1: /* behind him, following his yaw; further with something held */
        f_ApproachCameraPositionAndRebuildView(a, POS(tomba));
        f_PlaceCameraAroundTomba(a, tomba, (s16)(U16_AT(a, 0x52) + 0x800));
        f_SetCameraHeight(a, tomba->y);
        S16_AT(a, 0x52) = ang_2dec(tomba);
        S16_AT(a, 0xA) = 0x178;
        if (tomba->itemLock != 0) {
            S32_AT(a, 0x58) = 0x360;
        } else {
            S32_AT(a, 0x58) = 0;
        }
        break;
    case 2: {
        /* the point of this interior; two of them have one for each half */
        u8 *g;
        s16 (*tab)[3];
        s32 i;
        f_ApproachCameraPositionAndRebuildView(a, POS(tomba));
        tab = D_80131DBC;
        g = g_SceneState;
        if (tab[g[0xF]][0] == 0) {
            i = tomba->z > 0x36B0;
            sp.x = D_80131E18_u16Array[i][0];
            sp.y = D_80131E18_u16Array[i][1];
            sp.z = D_80131E18_u16Array[i][2];
            f_ApproachFixedPosition3D(g_Camera, &sp, 0xE0);
        } else if (g[0xF] == 0xA) {
            i = tomba->z > 0x2710;
            sp.x = D_80131E0C[i][0];
            sp.y = D_80131E0C[i][1];
            sp.z = D_80131E0C[i][2];
            f_ApproachFixedPosition3D(g_Camera, &sp, 0);
        } else {
            sp.x = tab[g[0xF]][0];
            sp.y = tab[g[0xF]][1];
            sp.z = tab[g[0xF]][2];
            f_ApproachFixedPosition3D(g_Camera, &sp, 0);
        }
        break;
    }
    case 3: /* until the scene ends */
        if (g_ScriptedInteractionMode == 0) {
            a[2] = 1;
            a[3] = 0;
        }
        f_ApproachCameraPositionAndRebuildView(a, POS(tomba));
        f_SetCameraHeight(a, tomba->y);
        break;
    case 4: /* further away, for a scene */
        a[2]++;
        f_SetCameraFocusPosition(POS(tomba));
        S32_AT(a, 0x58) = 0x320;
        S16_AT(a, 0xA) = 0x160;
    case 5:
        f_ApproachCameraPositionAndRebuildView(a, POS(tomba));
        f_PlaceCameraAroundTomba(a, tomba, (s16)(U16_AT(a, 0x52) + 0x800));
        f_SetCameraHeight(a, S16_AT(a, 0x3E));
        MEMBER_AT(s16, a, 0x52) = ang_2dec(tomba);
        if (g_ScriptedInteractionMode == 0) {
            a[2] = 1;
            a[3] = 0;
        }
        break;
    }
}

/* Puts the camera on a circle around Tomba at angle ang. */
void f_SetCameraPositionAroundTomba(u8 *a, s32 ang) {
    Tomba *tomba = g_Tomba;
    u8 *sc;
    s16 r;
    s16 x, z;

    r = -(rcos(S16_AT(a, 0xA)) * (S16_AT((sc = g_Camera), 0x1E) + S32_AT(a, 0x58))) >> 12;
    x = tomba->x + ((rcos((s16)ang) * r) >> 12);
    z = tomba->z - ((rsin((s16)ang) * r) >> 12);
    S16_AT(sc, 0x2) = x;
    S16_AT(sc, 0xA) = z;
    a[0x66] |= 1;
}

void f_ApplyInteriorPlacementTransform(u8 *t, s32 i)
{
    u8 *p;
    u32 o;

    o = U16_AT(t, 0x6A) & 0xF0;
    p = D_80131D88[g_CurrentInterior];
    p = p + i * 8 + (o >> 1);
    U16_AT(t, 0x2E) = U16_AT(p, 0);
    if (S16_AT(t, 0x17E) < 0) {
        U16_AT(t, 0x32) = U16_AT(p, 2) + 0x46;
    } else {
        U16_AT(t, 0x32) = U16_AT(p, 2);
    }
    U16_AT(t, 0x36) = U16_AT(p, 4);
    U16_AT(t, 0x56) = U16_AT(p, 6);
}

typedef struct {
    s16 a;
    s16 b;
    s16 c;
    s16 d;
} SV;
extern u8 D_800BFA2D;
extern u8 *D_800BF860_u8Ptr;
extern u8 D_800BFA2C;
void f_UpdateCircusClosetKeyActor();
void f_SetCameraYawByTentPosition(u8 *a0, u8 *a1)
{
    s32 neg = 0;
    s16 d = *(u16 *)(a1 + 0x36) - 0x2968;
    s16 m = d;

    if (d < 0) {
        neg = 1;
        m = -d;
    }
    m = m / 4;
    if (m > 0x300) {
        m = 0x300;
    }
    if (!neg) {
        m = 0x800 - m;
    } else {
        m = m + 0x800;
    }
    *(s16 *)(a0 + 0x52) = m;
}

extern s16 g_Camera_s16Array_5[];
void f_PlaceCameraBehindTarget(u8 *a, u8 *b, s32 ang)
{
    s32 v;
    s16 r;
    s16 *o; s32 x, z;

    ang &= 0xFFF;
    if (a[0x64] == 1) {
        r = (u32)-(rcos(*(s16 *)(a + 0xA)) * -*(s16 *)(a + 0x6C)) >> 12;
    } else {
        r = (u32)-(rcos(*(s16 *)(a + 0xA)) * (g_CameraDistance + *(s32 *)(a + 0x58))) >> 12;
    }
    x = *(u16 *)(b + 0x2E) + ((rcos(ang) * r) >> 12);
    z = *(u16 *)(b + 0x36) - ((rsin(ang) * r) >> 12);
    o = g_Camera_s16Array_5;
    o[1] = x;
    o[5] = z;
    a[0x66] |= 1;
}

void f_SetCircusCameraDistance(void)
{
    CameraState *c = &g_CameraState;

    c->unk6C = 0x500;
    c->unk6E = 0x100;
}

/* Follows Tomba from a fixed direction (areas with free movement). */
void f_UpdateFreeRoamFixedYawCamera(u8 *a) {
    Tomba *tomba = g_Tomba;
    s16 v[6];

    switch (a[4]) {
    case 0:
        S16_AT(a, 0x52) = 0x1400 - g_CameraYaw;
        a[4]++;
        break;
    case 1:
        v[1] = tomba->x;
        v[3] = tomba->y - 0x80;
        v[5] = tomba->z;
        f_ApproachCameraPositionAndRebuildView(a, v);
        f_PlaceCameraAroundTomba(a, tomba, S16_AT(a, 0x52));
        f_SetCameraHeight(a, (s16)(tomba->y - 0x80));
        break;
    }
}

extern u8 g_InteriorTransition_u8;
/* Coordinates interior child retirement/spawn gates with the shared interior-transition state and reports
 * when a new Circus placement table should be spawned. */
s32 f_UpdateCircusInteriorSceneTransition(Actor *actor)
{
    u8 *g;
    u8 *h;

    switch (actor->subState) {
    case 0:
        if (g_SceneState[0x10] != 1) {
            return 0;
        }
        actor->subtype = g_SceneState[0xF] + 1;
        f_RequestInteriorTransitionGateMode2(actor);
        actor->subState++;
        break;
    case 1:
        g = g_SceneState;
        if (g[7] != 0) {
            return 0;
        }
        f_RequestInteriorTransitionGateMode1(actor);
        *(s16 *)(g_CurrentCooperativeWorker_s8Array + 0x4E) = 2;
        actor->subState++;
        g[0x10] = 2;
        return 1;
    case 2:
        if (g_InteriorTransitionGate != 0) {
            return 0;
        }
        f_ReleaseInteriorTransitionControl(actor);
        actor->subState++;
        break;
    case 3:
        if (g_InteriorTransition_u8 != 3) {
            return 0;
        }
        f_RequestInteriorTransitionGateMode2(actor);
        actor->subState++;
        break;
    case 4:
        h = g_SceneState;
        if (h[7] != 0) {
            return 0;
        }
        f_RetireInteriorSceneChildren(actor);
        f_RequestInteriorTransitionGateMode1(actor);
        if (*(s32 *)(h + 0x48) != 0) {
            *(s16 *)(g_CurrentCooperativeWorker_s8Array + 0x4E) = 5;
        } else {
            *(s16 *)(g_CurrentCooperativeWorker_s8Array + 0x4E) = 4;
        }
        g_InteriorTransition_u8 = 4;
        actor->subState++;
        break;
    case 5:
        if (g_InteriorTransitionGate != 0) {
            return 0;
        }
        actor->subState = 0;
        f_ReleaseInteriorTransitionControl(actor);
        break;
    }
    return 0;
}

extern u8 g_SceneState_u8Array_17[];
extern u8 g_AreaSection_u8_11;
extern u8 *D_801321D4[];
u8 *f_AllocateActor();
static inline u8 *GS07(void)
{
    return (u8 *)&g_GameState;
}
static inline u8 *GB07(void)
{
    return g_SceneState_u8Array_17;
}
/* Walks a 16-byte sentinel-terminated A07 placement table, evaluates progression gates, allocates actors,
 * assigns position/reward fields, and installs each lifecycle callback. */
void f_SpawnCircusSceneActorsFromPlacementTable(Actor *actor, s32 mode)
{
    u8 *e;
    Actor *p;

    S16_AT(actor, 0x8) = 0;
    e = D_801321D4[mode];
    if (e[0] == 0xFF) {
        return;
    }
    /* One entry: 0-2 type, 3 subtype, 4-9 position, 0xA condition, 0xB gate, 0xC update function. */
    do {
        /* gate 1: only before the area is purified; gate 2: not while time is stopped */
        if (e[0xB] == 1 && ((U16_AT(GS07(), 0x5E6) >> g_GameState.area) & 1)) {
            goto next;
        }
        if (e[0xB] == 2 && GS07()[3] != 0) {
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
        case 1: /* not an actor: a position to keep */
            if (mode == 10) {
                GB07()[0x45] = 1;
            } else {
                GB07()[0x45] = 0;
            }
            U16_AT(GB07(), 8) = U16_AT(e, 4);
            U16_AT(GB07(), 0xA) = U16_AT(e, 6);
            U16_AT(GB07(), 0xC) = U16_AT(e, 8);
            break;
        case 5: /* by events and state bytes */
            if (GS07()[0x166] < 8) {
                break;
            }
            goto next;
        case 6:
            if (GS07()[0x166] == 9) {
                break;
            }
            goto next;
        case 8:
            if (GS07()[0x68] == 0) {
                goto next;
            }
            if (GS07()[0x1D5] & 1) {
                goto next;
            }
            break;
        case 10:
            if (GS07()[0x1D5] & 2) {
                goto next;
            }
            break;
        case 16:
            if (GS07()[0x9F] != 0xFF) {
                break;
            }
            goto next;
        case 17:
            if (GS07()[0x1B9] == 10) {
                break;
            }
            goto next;
        case 18:
            if (GS07()[0xA3] != 0xFF) {
                break;
            }
            if (GS07()[0x7F] != 0xFF) {
                break;
            }
            goto next;
        case 20:
            if (GS07()[3] == 0) {
                goto next;
            }
            if ((GS07()[0x1CD] >> e[3]) & 1) {
                goto next;
            }
            break;
        case 22:
            if (GS07()[0x1DE] < 3) {
                break;
            }
            if (GS07()[0x1D8] != 2) {
                break;
            }
            goto next;
        case 23:
            if (GS07()[0x3E] == 0) {
                goto next;
            }
            if (GS07()[0xCC] != 0xFF) {
                break;
            }
            goto next;
        case 24:
            if (GS07()[0x164] != 0) {
                goto next;
            }
            break;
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

typedef struct { s16 x, y, w, h; } ClutRect;
typedef struct {
    u8 *ptr;
    u8 *clut;
    s16 x;
    s16 y;
} ClutCycle;
extern ClutCycle D_80132B14[];
extern s8 D_8013FF40[];
/* Resets or advances five compact frame streams and uploads their next 16-pixel-high Circus texture strips to
 * VRAM. */
void f_StreamCircusAnimatedVramTiles(s32 arg0) {
    ClutRect r;
    s32 i;
    ClutCycle *e;
    u8 *data;

    if (arg0 == 0) {
        s8 *p;
        i = 4;
        p = &D_8013FF40[i];
        do {
            *p-- = 0;
        } while (--i >= 0);
        return;
    }
    if (g_TimeStopped) {
        return;
    }
    e = D_80132B14;
    for (i = 0; i < 5; i++, e++) {
        if (--D_8013FF40[i] <= 0) {
            if (e->ptr[0] == 0xFF) {
                e->ptr -= e->ptr[1];
            }
            data = e->clut + e->ptr[0] * 32;
            D_8013FF40[i] = e->ptr[1];
            r.x = e->x;
            r.y = e->y;
            r.w = 16;
            r.h = 1;
            LoadImage(&r, data);
            e->ptr += 2;
        }
    }
}

typedef struct { u16 x, y, z; s16 range, shift, base, mul; u8 state; u8 b1; s32 h; u8 lo; u8 hi; } AmbZone7;
extern AmbZone7 D_80132B50[];
extern u16 g_TombaX_u16;
extern u16 g_TombaY_u16;
extern u16 g_TombaZ_u16;
void f_UpdateCircusAmbientSoundsWorker(Actor *actor) {
    s32 vol = 0x7FFC;
    s16 i;
    AmbZone7 *s;
    u32 w;
    u32 d;
    s32 v;
    s16 dx, dy, dz;
    u8 *g;
    u8 *f;

    switch (actor->state) {
    case 0:
        f_ConfigureSoundEffectVoicePartitions(2);
        for (i = 0; (u16)i < 2; i++) {
            D_80132B50[i].state = 0;
            D_80132B50[i].b1 = 0;
        }
        actor->state = 1;
    case 1:
        for (i = 0, f = (u8 *)&g_GameState, g = g_SceneState; (u16)i < 2; i++) {
            s = &D_80132B50[i];
            if (f[3] == 0) {
                dx = s->x - g_TombaX_u16;
                dy = s->y - g_TombaY_u16;
                dz = s->z - g_TombaZ_u16;
                d = f_ApproximateVectorLength3D(dx, dy, dz);
                if (d < s->range) {
                    v = s->base - (d >> s->shift);
                    if (v < 0) {
                        w = 0;
                    } else {
                        if (v >= 0x80) v = 0x7F;
                        w = f_ComputeDirectionalStereoVolume(v, ratan2(dz, dx));
                    }
                    vol -= (s->mul * v) >> 7;
                } else {
                    w = 0;
                }
                if (i == 0) {
                    if (g[0xE] == 0) {
                        w = 0;
                    } else if ((u32)(g[0xF] - 0xB) >= 2) {
                        w = 0;
                    }
                } else if (i == 1) {
                    if (f[0x1CC] == 0) w = 0;
                }
            } else {
                w = 0;
            }
            if (g_ScriptedInteractionMode == 1) { w >>= 1; w &= 0x3FFF3FFF; }
            switch (s->state) {
            case 0:
                s->state = 1;
                if (s->h != 0) f_StopSoundEffectHandle(s->h);
                switch (i) {
                case 0: s->h = f_PlaySoundEffect(0x81, 0, -0x7F); break;
                case 1: s->h = f_PlaySoundEffect(0x80, 0, -0x7F); break;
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

extern u8 *g_UiPrimitiveCursor_u8Ptr;
extern u8 *g_RenderOrderingTables_u8Ptr;
#define OT4 (*(u32 *)(ot + 0x10))
extern s16 g_TombaX_s8Array;
extern s16 g_TombaZ_s8Array;
void f_DrawTombaMarkerOnMap(void) {
    u8 *p;
    u8 *q;
    u8 *q2;
    u8 *p3;
    u8 *ot;
    u8 *ot1;
    u8 *ot3;
    s32 x;
    s32 y;
    u8 c;
    u8 g;
    u8 b;

    c = 0xFF;
    x = (g_TombaZ_s8Array - 0x1680) / 182;
    y = (g_TombaX_s8Array - 0xA00) / 182;
    p = g_UiPrimitiveCursor_u8Ptr;
    p[7] = 0x64;
    if (g_FrameCounter & 2) {
        c = 0x80;
    }
    p[4] = c;
    g = 0x20;
    if (g_FrameCounter & 2) {
        g = 0x40;
    }
    p[5] = g;
    b = 0x20;
    if (g_FrameCounter & 2) {
        b = 0x40;
    }
    *(s16 *)(p + 8) = x + 0xEC;
    *(s16 *)(p + 0xA) = y + 0xA0;
    *(u16 *)(p + 0xE) = 0x74E7;
    p[6] = b;
    p[0xC] = 0x50;
    p[0xD] = 0x58;
    *(s16 *)(p + 0x10) = 8;
    do {
        *(s16 *)(p + 0x12) = 8;
    } while (0);
    ot1 = g_RenderOrderingTables_u8Ptr;
    do {
        *(u32 *)p = (*(u32 *)(ot1 + 0x10)) | 0x04000000;
    } while (0);
    (*(u32 *)(ot1 + 0x10)) = (u32)p;
    q = g_UiPrimitiveCursor_u8Ptr;
    g_UiPrimitiveCursor_u8Ptr += 0x14;
    p = g_UiPrimitiveCursor_u8Ptr;
    p[7] = 0x65;
    *(s16 *)(p + 8) = 0xF0;
    *(s16 *)(p + 0xA) = 0xA4;
    *(u16 *)(p + 0xE) = 0x7527;
    p[0xC] = 0xC0;
    p[0xD] = 0x50;
    *(s16 *)(p + 0x10) = 0x40;
    *(s16 *)(p + 0x12) = 0x40;
    do {
        ot = g_RenderOrderingTables_u8Ptr;
        *(u32 *)(q + 0x14) = OT4 | 0x04000000;
        OT4 = (u32)p;
    } while (0);
    q2 = g_UiPrimitiveCursor_u8Ptr;
    p3 = q2 + 0x14;
    g_UiPrimitiveCursor_u8Ptr = p3;
    SetDrawMode(p3, 0, 0, 0x19, 0);
    ot3 = g_RenderOrderingTables_u8Ptr;
    *(u32 *)(q2 + 0x14) = (*(u32 *)(ot3 + 0x10)) | 0x02000000;
    do {
        (*(u32 *)(ot3 + 0x10)) = (u32)p3;
    } while (0);
    g_UiPrimitiveCursor_u8Ptr += 0xC;
}

void f_GrayOutAreaPalettesWhileTimeStopped(void);
/* Top-level Circus Village scene controller: spawns outdoor/interior placement tables, prunes retired
 * children, updates animated VRAM tiles, initializes persistent pickups, and configures area audio. */
void f_UpdateCircusSceneController(Actor *actor)
{
    u8 *g;

    switch (actor->state) {
    case 0:
        actor->state = 1;
        f_SpawnCircusSceneActorsFromPlacementTable(actor, 0);
        f_StreamCircusAnimatedVramTiles(0);
        f_GrayOutAreaPalettesWhileTimeStopped();
        f_SpawnPersistentPickupPlacementTable(0x16, 0);
        g = g_SceneState;
        if (g[0xE] != 0 && g[0xF] == 0xC) {
            actor->subtype = g[0xF] + 1;
            f_SpawnCircusSceneActorsFromPlacementTable(actor, actor->subtype);
            actor->subState = 3;
            actor->subStep = 2;
        }
        f_ConfigureSoundEffectVoicePartitions(2);
        f_SetCommonAudioMixTarget(0x11FFC);
        break;
    case 1:
        if (f_UpdateCircusInteriorSceneTransition(actor) != 0) {
            f_SpawnCircusSceneActorsFromPlacementTable(actor, actor->subtype);
        }
        f_StreamCircusAnimatedVramTiles(1);
        f_PruneRetiredInteriorSceneChildren(actor);
        break;
    case 2:
        break;
    case 3:
        f_RetireSceneController(actor);
        break;
    }
}

typedef struct {
    u8 b[6][4];
} FlickerTbl;
extern FlickerTbl D_801094E8;
/* Short effect that flickers and then removes itself. */
void f_UpdateFlickeringEffectActor(u8 *a) {
    FlickerTbl t = D_801094E8;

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

void f_UpdateAreaEffect01(Actor *actor) {
    s8 *q = (s8 *)((u8 *)&actor->unk50);
    s32 i;
    s8 *e;
    s32 m;

    switch (actor->state) {
    case 0:
        m = -1;
        S32_AT(actor, 0x4) = 1;
        q[0] = 0;
        q[1] = 0x3C;
        {
            s8 *p;
            for (i = 29, p = q + 29; i >= 0; i--, p--) {
                p[2] = m;
            }
        }
    case 1:
    case 2:
        for (i = 0; i < 30; i++) {
            e = q + i;
            if (e[2] >= 0) {
                e[2] = e[2] + (e[2] >> 3) + 1;
                if (e[2] >= 0x40) {
                    e[2] = -1;
                }
            } else if (actor->state == 1) {
                if (--q[0] < 0) {
                    q[0] = (rand() & 0xF) + 9;
                    e[2] = 0;
                }
            }
        }
        if (--q[1] <= 0) {
            if (actor->state == 1) {
                q[1] = 0x1E;
                actor->state = 2;
            } else {
                actor->state = 3;
            }
        }
        actor->active = 1;
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

typedef struct { u8 b[4]; } B4;
typedef struct { s16 x, y, z, pad; } SVecL;
extern B4 D_80109500;
extern s32 D_1F800084;
extern s32 D_1F800088;
extern s32 D_1F800090_s32;
extern s32 D_80132DA0[];
#define LDV0(r0) __asm__ volatile("lwc2	$0, 0( %0 );" "lwc2	$1, 4( %0 )" : : "r"(r0))
void f_DrawAreaEffect01(u8 *a)
{
    u8 *b = a + 0x50;
    B4 col = D_80109500;
    SVecL v;
    s32 *p84 = &D_1F800084;
    s32 *p88 = &D_1F800088;
    s32 *p90 = &D_1F800090_s32;
    s32 i;
    s32 ang;
    s32 h;
    s32 *t;

    gte_ldfcdir(0, 0, 0);
    f_SetEffectProjectionTransform(6);
    i = 0;
    t = D_80132DA0;
    ang = *(s16 *)(a + 0x4A);
    do {
        h = (s8)(b + i)[2];
        if (h >= 0) {
            v.x = *(u16 *)(a + 0x2C) + ((rcos(ang) * 200) >> 12);
            v.z = *(u16 *)(a + 0x30) + ((rsin(ang) * 200) >> 12);
            h <<= 4;
            v.y = *(u16 *)(a + 0x2E) - h;
            LDV0(&v);
            if (f_ProjectEffectPointToScreenAndDepth(-0x32) == 0) {
                *p88 = *p84 << 1;
                *p90 = h + (rand() & 0x1FF);
                f_DrawProjectedSpriteDefinitionStream(t, t[-1]);
            }
        }
        i++;
        ang += 0x88;
    } while (i < 0x1E);
}

extern u8 D_80132DB0[];
static inline s16 inl_get(Actor *actor) {
    return (rsin((u32)S32_AT(actor, 0x54) >> 2) >> 8) + 1;
}
void f_UpdateAreaEffect02(Actor *actor) {
    u8 *q = (u8 *)&actor->unk50;
    s32 k;
    s32 ang;
    u8 old;
    s32 w;
    u16 dz;
    u16 m;
    s16 t;
    s32 t2;
    switch (actor->state) {
    case 0:
        AS_S32(actor->resource) = (s32)D_80132DB0;
        actor->y = -4;
        actor->xFrac = 0x222E;
        actor->x = -0xA00;
        S32_AT(actor, 0x48) = 0;
        S32_AT(actor, 0x4C) = 0;
        actor->speed = 0;
        S32_AT(actor, 0x54) = 0;
        actor->onGround = 0;
        actor->yFrac = 0x277E;
        k = rand();
        ang = k;
        k = (rand() & 3) + 1;
        S16_AT(q, 0xA) = (rcos((s16)ang) * k) >> 12;
        S16_AT(q, 0xC) = (rsin((s16)ang) * k) >> 12;
        actor->state = 1;
        actor->subState = 0x30;
    case 1:
        old = actor->subState;
        actor->subState = old + 0xFF;
        if (old == 0) {
            actor->state = 2;
            break;
        }
        actor->xFrac += U16_AT(q, 0xA);
        w = S32_AT(actor, 0x54);
        dz = U16_AT(q, 0xC);
        m = g_FrameCounter;
        S32_AT(actor, 0x54) = w + 0x40;
        __asm__ volatile("");
        actor->yFrac += dz;
        if ((m & 3) == 0) {
            actor->speed = (actor->speed + 1) & 0xF;
        }
        t = inl_get(actor);
        S32_AT(actor, 0x50) = (t << 16) | (t | 0x1000);
        f_TestEffectVisibility(actor);
        break;
    case 2:
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

typedef struct { s16 x, y, z, p; } SV_ee19;
#define gte_ldv0(r0) __asm__ volatile("lwc2	$0, 0( %0 );" "lwc2	$1, 4( %0 )" : : "r"(r0))
#define gte_dq() __asm__ volatile("addiu	$10, $0, 6;" "ctc2	$10, $27;" "addiu	$10, $0, 0;" "ctc2	$10, $28" : : : "$10")
extern u8 D_800A1CD4[];
extern u8 D_80132DD8[];
extern s32 D_80132DD4;
#define STEP seed = seed * 5 + 1
void f_DrawAreaEffect04(u8 *a)
{
    SV_ee19 pad;
    SV_ee19 o;
    SV_ee19 v;
    s32 seed;
    s32 i;
    s32 rad, ang, dy, c1, c2, fog, k, sc, t1, t2, rr;
    SV_ee19 *po;
    s32 *p84, *p88, *p90;
    u8 *a_p = a;
    u8 *pt;
    seed = S32_AT(a_p, 0x54);
    gte_dq();
    p84 = &D_1F800084;
    p90 = &D_1F800090_s32;
    p88 = &D_1F800088;
    i = 0;
    pt = D_80132DD8;
    po = &o;
    for (; i < 0x16; i++) {
        rad = seed & 0x1F;
        STEP;
        dy = -(seed & 0x3F);
        STEP;
        ang = seed;
        STEP;
        t1 = seed & 0xFF;
        STEP;
        t2 = seed & 0xFF;
        STEP;
        sc = S32_AT(a_p, 0x50);
        v.x = U16_AT(a_p, 0x2C);
        v.y = U16_AT(a_p, 0x2E);
        v.z = U16_AT(a_p, 0x30);
        rr = (rad + 8) * sc;
        fog = seed & 0x7FF;
        STEP;
        c1 = t1 + 0x80;
        c2 = t2 + 0x80;
        o.x = v.x + ((rcos(ang) * rr) >> 12);
        o.z = v.z + ((rsin(ang) * rr) >> 12);
        o.y = v.y + (dy + sc * 2) * sc;
        f_SetEffectRenderTransform(po, D_800A1CD4, a_p + 0x48);
        gte_ldv0(po);
        if (f_ProjectEffectPointToScreenAndDepth(S16_AT(a_p, 0x32)) == 0) {
            k = *p84;
            *p90 = fog;
            *p88 = (k * c2) >> 8;
            *p84 = (k * c1) >> 8;
            f_DrawProjectedSpriteDefinitionStream(pt, D_80132DD4);
        }
    }
}

typedef struct { u8 v[6][4]; } Tab64;
extern Tab64 D_801094E8_Tab64;
void f_UpdateAreaEffect05(u8 *a)
{
    Tab64 t = D_801094E8_Tab64;
    u32 r, h;

    switch (a[4]) {
    case 0:
        a[4] = 1;
        a[6] = 0xA;
        a[7] = 0;
        *(s16 *)(a + 0x32) = -0xC8;
    case 1:
    case 2:
        if (a[4] == 1) {
            r = rand() & 0x3F;
            h = r >> 1;
            if (--a[6] == 0xFF) {
                a[4] = 2;
            }
            U32_AT(a, 0x60) = h + 0x100;
            U32_AT(a, 0x64) = r + 0x200;
            U32_AT(a, 0x68) = r + 0x200;
            U32_AT(a, 0x6C) = h + 0x100;
            U32_AT(a, 0x60) >>= 1;
            U32_AT(a, 0x64) >>= 1;
            U32_AT(a, 0x68) >>= 1;
            U32_AT(a, 0x6C) >>= 1;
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

#define gte_ldfcdir(r0, r1, r2) __asm__ volatile("ctc2	%0, $21;" "ctc2	%1, $22;" "ctc2	%2, $23" : : "r"(r0), "r"(r1), "r"(r2))
extern s32 D_1F800090[];
extern u8 D_80133F20[];
extern u8 D_80133F90[];
/* Draws the effect's current quads at its place, rotation and scale. */
void f_DrawEffectGouraudQuadStream(u8 *p)
{
    s32 *d = D_1F800090;

    gte_ldfcdir(0, 0, 0);
    *d = *(s32 *)(p + 0x54);
    f_SetEffectRenderTransform(p + 0x2C, p + 0x50, p + 0x48);
    f_DrawPackedGouraudQuadStream(*(s32 *)(p + 0x3C), *(u16 *)(p + 0x44), *(s16 *)(p + 0x32), p[0x29]);
}

void f_UpdateAreaEffect04(Actor *actor)
{
    switch (actor->state) {
    case 0:
        actor->y = -0x5A;
        actor->state = 1;
        actor->subState = 0x1E;
        S32_AT(actor, 0x50) = 0;
        {
            s32 h = rand();
            S32_AT(actor, 0x54) = (h << 16) | rand() | 1;
        }
    case 1:
        { u8 c = actor->subState; actor->subState = c + 0xFF; if (c == 0) {
            actor->state = 2;
        } }
        actor->active = 1;
        S32_AT(actor, 0x50) += 2;
        break;
    case 2:
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

extern u8 D_1F800094[];
extern u8 D_8009FAE8[];
void f_DrawFlyingPaonShadow(Actor *actor)
{
    s16 v[4];
    u8 *d = D_1F800094;
    u8 *q = (u8 *)&actor->rotX;
    s16 k = actor->radius;
    u8 t;
    u16 z;

    v[0] = actor->x;
    v[1] = actor->y + actor->height - actor->heightOffset;
    z = actor->z;
    t = (k - (k >> 2)) >> 3;
    D_1F800094[0] = t;
    d[2] = t;
    d[1] = 0x10;
    v[2] = z;
    f_SetEffectRenderTransform(v, d, q);
    f_DrawPackedGouraudQuadStream(D_8009FAE8, 0, -0x14, 0);
}

extern u8 g_Tomba_active;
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

extern u8 D_800BF9D5;
extern u8 D_80132E34[];
extern s32 f_UpdateScriptedInteractionApproach();
void f_RunCircusPropApproachScript(Actor *actor) {
    s32 r;
    switch (actor->step) {
    case 0:
        if (D_800BF9D5 == 1) {
            f_SetScriptActorInteractionOffset(actor, 0, 0);
            f_LoadActorScript(actor, D_80132E34);
            actor->scriptStatus = 2;
            actor->step++;
        }
        break;
    case 1:
        r = f_UpdateScriptedInteractionApproach(actor, 0);
        f_RunActorScriptInterpreter(actor);
        if (r != 0 && actor->scriptStatus == 0xFF) {
            actor->step++;
        }
        break;
    case 2:
        break;
    }
    f_UpdateActorOrbitAroundAnchor(actor);
    f_AdvanceActorAnimationAndStoreCompletion(actor);
}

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
        t = g_SceneState;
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

typedef struct { u8 pad[0xC0]; u8 *parts[16]; } A5618;
#define PT(a, i) (((A5618 *)(a))->parts[i])
extern u8 D_80133018[][2];
extern s16 *D_80132FEC[];
extern s16 g_FreeModelPartCount;
u8 *f_SpawnRoomPropKind9(Actor *a);
/* The interiors of this area, by kind (subtype): their pieces, and the doors that move. */
void f_UpdateInteriorRoomActor(Actor *actor)
{
    s16 *d;
    s32 i;
    u8 *p;

    switch (actor->state) {
    case 0:
        actor->partFrame = D_80133018[actor->subtype][0];
        /* no room for its pieces */
        if (g_FreeModelPartCount < actor->partFrame) {
            actor->state = 3;
            break;
        }
        actor->partCount = actor->partFrame;
        actor->state++;
        actor->renderMode = 0;
        actor->renderKind = 0;
        actor->rotX = 0;
        actor->rotZ = 0;
        /* the pieces, from the table of the room */
        d = D_80132FEC[actor->subtype];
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
        actor->unkBF = 0;
        /* which way they face; kind 6 has a sound that goes on, kind 9 finishes the event of the Laughing
         * Door */
        switch (actor->subtype) {
        case 1:
        case 2:
        case 3:
        case 4:
            actor->rotY = -0x400;
            break;
        case 5:
            actor->rotY = -0x1A4;
            break;
        case 6:
            actor->rotY = -0x400;
            S32_AT(actor, 0x60) = f_PlaySoundEffect(0x81, 0, 0);
            break;
        case 7:
            actor->rotY = 0;
            break;
        case 8:
            actor->rotY = -0x29F;
            break;
        case 9:
            actor->rotY = 0x105;
            f_UpdateEvent(0x56);
            actor->unkBF = 1;
            actor->animation = 1;
            break;
        case 10:
            actor->rotY = -0x400;
            actor->unkBF = 1;
            actor->animation = 0;
            break;
        }
        break;
    case 1:
        switch (actor->subtype) {
        case 1: /* six lights over three of its pieces */
            if (actor->subState == 0) {
                __asm__ volatile("");
                actor->subState = 1;
                f_UpdateActorUnscaledModelTransforms(actor);
                for (i = 1; i < 4; i++) {
                    p = f_SpawnRoomPropKind9(actor);
                    if (p != NULL) {
                        p[0x28] |= 0x80;
                        S16_AT(p, 0x2E) = S16_AT(PT((u8 *)actor, i), 0x2C) + 0x8C;
                        S16_AT(p, 0x32) = S16_AT(PT((u8 *)actor, i), 0x30) - 0xC8;
                        S16_AT(p, 0x36) = S16_AT(PT((u8 *)actor, i), 0x34) + 0x40;
                    }
                    p = f_SpawnRoomPropKind9(actor);
                    if (p != NULL) {
                        p[0x28] |= 0x80;
                        S16_AT(p, 0x2E) = S16_AT(PT((u8 *)actor, i), 0x2C) + 0x8C;
                        S16_AT(p, 0x32) = S16_AT(PT((u8 *)actor, i), 0x30) - 0xC8;
                        S16_AT(p, 0x36) = S16_AT(PT((u8 *)actor, i), 0x34) - 0x40;
                    }
                }
            }
            break;
        case 9: /* one double door, one door */
            f_RunInteriorDoorPartSequence(actor, PT((u8 *)actor, 1));
            S16_AT(PT((u8 *)actor, 2), 0xA) = S16_AT(PT((u8 *)actor, 1), 0xA);
            break;
        case 10:
            f_RunInteriorDoorPartSequence(actor, PT((u8 *)actor, 1));
            break;
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
        case 8:
            break;
        }
        actor->active = 1;
        f_UpdateActorUnscaledModelTransforms(actor);
        break;
    case 2:
        break;
    case 3:
        /* stop the sound */
        if (actor->subtype == 6) {
            f_StopSoundEffectHandle(S32_AT(actor, 0x60));
        }
        f_DestroyActor(actor);
        break;
    }
}

typedef struct { u8 pad[0xC0]; u8 *parts[1]; } PartsOwner;
typedef struct { s16 v[4]; } PartInit;
extern PartInit D_80133030[];
/* Allocates and initializes the three-part Pig Tribe clown statue, or retires it after the clown-statue event
 * is complete. */
void f_InitializeClownStatueActor(PartsOwner *a)
{
    s32 i;
    u8 *q;
    s32 k;

    a->pad[8] = 3;
    k = 3;
    if (g_FreeModelPartCount < k) {
        a->pad[4] = k;
        return;
    }
    a->pad[9] = k;
    a->pad[0xD] = 0;
    a->pad[0xB] = 0;
    *(s16 *)(a->pad + 0x54) = 0;
    *(s16 *)(a->pad + 0x56) = 0;
    *(s16 *)(a->pad + 0x58) = 0;
    for (i = 0; i < a->pad[8]; i++) {
        q = f_AllocateActorModelPart();
        a->parts[i] = q;
        *(s16 *)(q + 6) = D_80133030[i].v[0];
        *(s16 *)(a->parts[i] + 0) = D_80133030[i].v[1];
        *(s16 *)(a->parts[i] + 2) = D_80133030[i].v[2];
        *(s16 *)(a->parts[i] + 4) = D_80133030[i].v[3];
        *(s16 *)(a->parts[i] + 8) = 0;
        *(s16 *)(a->parts[i] + 0xA) = 0;
        *(s16 *)(a->parts[i] + 0xC) = 0;
        f_SetActorPartModel(a->parts[i], 0xC, i + 0x20);
    }
    a->pad[0x2B] = 0;
    if (g_EventAPigTribeClownStatue == 0xFF) {
        a->pad[4] = 3;
        return;
    }
    *(s16 *)(a->pad + 0x4E) = *(s16 *)(a->pad + 0x2E);
    *(s16 *)(a->pad + 0x50) = *(s16 *)(a->pad + 0x32);
    *(s16 *)(a->pad + 0x52) = *(s16 *)(a->pad + 0x36);
}

typedef struct {
    s16 p0, x, p1, y, p2, z;
} SPos;
#define PARTS(a) (((struct { u8 pad[0xC0]; u8 *parts[16]; } *)(a))->parts)
extern u8 D_800BFA29;
static inline void StatueBurst(Actor *actor)
{
    SPos p;

    p.x = U16_AT(PARTS((u8 *)actor)[0], 0x2C);
    p.y = U16_AT(PARTS((u8 *)actor)[0], 0x30);
    p.z = U16_AT(PARTS((u8 *)actor)[0], 0x34);
    f_SpawnEffectTemplateInstances(*(s32 *)(PARTS((u8 *)actor)[0] + 0x40), &p, 0x800, 8);
    p.x = U16_AT(PARTS((u8 *)actor)[1], 0x2C);
    p.y = U16_AT(PARTS((u8 *)actor)[1], 0x30);
    p.z = U16_AT(PARTS((u8 *)actor)[1], 0x34);
    f_SpawnEffectTemplateInstances(*(s32 *)(PARTS((u8 *)actor)[1] + 0x40), &p, 0xC00, 8);
    p.x = U16_AT(PARTS((u8 *)actor)[2], 0x2C);
    p.y = U16_AT(PARTS((u8 *)actor)[2], 0x30);
    p.z = U16_AT(PARTS((u8 *)actor)[2], 0x34);
    f_SpawnEffectTemplateInstances(*(s32 *)(PARTS((u8 *)actor)[2] + 0x40), &p, 0x800, 8);
}
/* Synchronizes staged statue damage, debris effects, part motion, and persistent clown-statue/Earth Pig Bag
 * progress to the linked presentation actor. */
void f_UpdateClownStatueDestructionSequence(Actor *actor) {
    SPos p1, p2, p3, p4;
    u8 *o;
    u8 *g;
    u32 m;
    s32 h;

    switch (actor->subState) {
    case 0: /* waits for the scene to start */
        f_TestAndQueueActorForRender(actor);
        if (D_800BFA29 != 0) {
            AS_PTR(actor->linked) = D_800BF860_u8Ptr;
            actor->unk60 = 0;
            actor->step = 0;
            actor->subState++;
        }
        break;
    case 1: /* o.s1_40 = the frame of the scene: the state goes on and the pieces fly at fixed frames */
        o = actor->linked;
        actor->active = 1;
        switch (S16_AT(o, 0x40)) {
        case 0x14:
            break;
        case 0x50:
            D_800BFA29 = 2;
        case 0x98:
        case 0xE0:
        case 0x114:
            actor->y += 0xFA;
            f_SpawnTransientEffectAtFixedPosition(0x801, POS(actor), -0x14);
            actor->y -= 0xFA;
            break;
        case 0x96:
            D_800BFA29 = 3;
            break;
        case 0x9B:
        case 0xAA:
        case 0xB9:
            p1.x = 0x154A;
            p1.y = -0xF3C;
            p1.z = 0x348C;
            f_SpawnTransientEffectAtFixedPosition(0x804, &p1, -0x14);
            break;
        case 0xCD:
            D_800BFA29 = 4;
            break;
        case 0xC8:
        case 0xDC:
            p2.x = 0x14C8;
            p2.y = -0x10EA;
            p2.z = 0x34A8;
            f_SpawnTransientEffectAtFixedPosition(0x804, &p2, -0x14);
            break;
        case 0xE1:
            D_800BFA29 = 5;
            break;
        case 0xEB:
        case 0xF5:
            p3.x = 0x14C8;
            p3.y = -0x10EA;
            p3.z = 0x34A8;
            f_SpawnTransientEffectAtFixedPosition(0x804, &p3, -0x14);
            do {
            p4.x = 0x14CD;
            p4.y = -0xD1C;
            p4.z = 0x345C;
            f_SpawnTransientEffectAtFixedPosition(0x804, &p4, -0x14);
            } while (0);
            break;
        case 0x121:
            D_800BFA29 = 6;
            break;
        case 0xFA:
        case 0x10E:
        case 0x13B:
        case 0x145:
            StatueBurst(actor);
            break;
        case 0x158:
            D_800BFA29 = 7;
            actor->step = 1;
            break;
        }
        /* the camera shakes with it, more and more */
        if ((u16)(U16_AT(o, 0x40) - 0x14) < 0x182) {
            g = g_CameraState_u8Array;
            S16_AT(g, 0x3A) = U16_AT(o, 0x4E);
            S16_AT(g, 0x3E) = U16_AT(o, 0x50);
            S16_AT(g, 0x42) = U16_AT(o, 0x52);
            if (S16_AT(o, 0x40) != 0x195) {
                if (S16_AT(o, 0x40) < 0xBF) {
                    m = 7;
                } else {
                    m = 0xF;
                }
                do {
                h = m;
                h >>= 1;
                S16_AT(g, 0x3A) += h - (m & rand());
                S16_AT(g, 0x3E) += h - (m & rand());
                S16_AT(g, 0x42) += h - (m & rand());
                /* and the statue too */
                switch (actor->step) {
                case 0:
                    actor->x = actor->unk4E;
                    actor->y = actor->unk50;
                    actor->z = actor->unk52;
                    actor->x += h - (m & rand());
                    actor->y += h - (m & rand());
                    actor->z += h - (m & rand());
                    break;
                case 1: /* it jumps */
                    StatueBurst(actor);
                    {
                        u8 c6;
                        s32 k4;
                        c6 = actor->step;
                        __asm__ volatile("");
                        k4 = -0x1400;
                        __asm__ volatile("");
                        actor->velY = k4;
                        c6++;
                        actor->step = c6;
                    }
                case 2: /* up */
                    actor->velY += 0x180;
                    if (actor->velY >= 0) {
                        StatueBurst(actor);
                        actor->step++;
                    }
                    POS_Y(actor) += actor->velY << 8;
                    break;
                case 3: /* down */
                    actor->velY += 0xA0;
                    POS_Y(actor) += actor->velY << 8;
                    /* on the ground: broken, and the reward is left */
                    if (actor->y >= -0xEA6) {
                        StatueBurst(actor);
                        StatueBurst(actor);
                        actor->step++;
                    }
                    break;
                case 4:
                    actor->partFrame = 0;
                    if (f_SpawnCircusQuestRewardActorType1()) {
                        actor->state = 3;
                    }
                    break;
                }
                } while (0);
            }
        }
        break;
    }
    if (actor->active != 0) {
        f_UpdateActorUnscaledModelTransforms(actor);
    }
}

void f_InitializeThreePartPropModel33(PartsOwner *a)
{
    s32 i;
    u8 *q;

    s32 k;
    a->pad[8] = 3;
    k = 3;
    if (g_FreeModelPartCount < k) {
        a->pad[4] = k;
        return;
    }
    a->pad[9] = 3;
    a->pad[0xD] = 4;
    a->pad[0xBF] = 0;
    for (i = 0; i < a->pad[8]; i++) {
        q = f_AllocateActorModelPart();
        a->parts[i] = q;
        *(s16 *)(q + 6) = -1;
        *(s16 *)(a->parts[i] + 0) = 0;
        *(s16 *)(a->parts[i] + 2) = 0;
        *(s16 *)(a->parts[i] + 4) = 0;
        *(s16 *)(a->parts[i] + 8) = 0;
        *(s16 *)(a->parts[i] + 0xA) = 0;
        *(s16 *)(a->parts[i] + 0xC) = 0;
        f_SetActorPartModel(a->parts[i], 0xC, i + 0x33);
        a->parts[i][0x3F] = 0;
    }
}

extern PartInit D_80133048[];
void f_InitializeTwoPartPropModel25(PartsOwner *a)
{
    s32 i;
    u8 *q;
    PartInit *t;

    a->pad[8] = 2;
    if (g_FreeModelPartCount < a->pad[8]) {
        a->pad[4] = 3;
        return;
    }
    a->pad[9] = 2;
    a->pad[0xD] = 0;
    a->pad[0xB] = 0;
    *(s16 *)(a->pad + 0x54) = 0;
    *(s16 *)(a->pad + 0x56) = 0;
    *(s16 *)(a->pad + 0x58) = 0;
    for (i = 0; i < a->pad[8]; i++) {
        q = f_AllocateActorModelPart();
        a->parts[i] = q;
        *(s16 *)(q + 6) = D_80133048[i].v[0];
        *(s16 *)(a->parts[i] + 0) = D_80133048[i].v[1];
        *(s16 *)(a->parts[i] + 2) = D_80133048[i].v[2];
        *(s16 *)(a->parts[i] + 4) = D_80133048[i].v[3];
        *(s16 *)(a->parts[i] + 8) = 0;
        *(s16 *)(a->parts[i] + 0xA) = 0;
        *(s16 *)(a->parts[i] + 0xC) = 0;
        f_SetActorPartModel(a->parts[i], 0xC, i + 0x25);
    }
    *(s16 *)(a->parts[1] + 0xC) = 0x1000;
    a->pad[0x2B] = 0;
}

typedef struct {
    u8 pad[0xD0];
    u8 *d0;
    u8 pad2[8];
    u8 *dc;
} T_6764;
void f_UpdatePropPassedBetweenHands(Actor *actor) {
    u8 *p;
    Tomba *tomba;
    u8 *q;

    switch (actor->behaviour) {
    case 0:
        p = actor->linked;
        actor->x = S16_AT(PTR_AT(p, 0xC0), 0x2C) + ((rcos(S16_AT(p, 0x56)) * 50) >> 12);
        actor->y = S16_AT(PTR_AT(p, 0xC0), 0x30);
        actor->z = S16_AT(PTR_AT(p, 0xC0), 0x34) - ((rsin(S16_AT(p, 0x56)) * 50) >> 12);
        actor->rotY = S16_AT(p, 0x56);
        break;
    case 1:
        tomba = g_Tomba;
        actor->x = (S32_AT(((T_6764 *)tomba)->d0, 0x2C) + S32_AT(((T_6764 *)tomba)->dc, 0x2C)) / 2;
        actor->y = (S32_AT(((T_6764 *)tomba)->d0, 0x30) + S32_AT(((T_6764 *)tomba)->dc, 0x30)) / 2 + 0x20;
        actor->z = (S32_AT(((T_6764 *)tomba)->d0, 0x34) + S32_AT(((T_6764 *)tomba)->dc, 0x34)) / 2;
        actor->rotY = tomba->rotY;
        break;
    case 2:
        switch (actor->subState) {
        case 1:
            q = actor->parts[1];
            if (S16_AT(q, 0xC) > 0x800) {
                S16_AT(q, 0xC) -= 0x40;
                if (S16_AT(q, 0xC) <= 0x800) {
                    S16_AT(actor->parts[1], 0xC) = 0x800;
                    actor->subState = 2;
                }
            }
        case 0:
        case 2:
            p = actor->linked;
            actor->x = S16_AT(PTR_AT(p, 0xC0), 0x2C) + ((rcos(S16_AT(p, 0x56)) * 120) >> 12);
            actor->y = S16_AT(PTR_AT(p, 0xD0), 0x30) + 0x14;
            actor->z = S16_AT(PTR_AT(p, 0xC0), 0x34) - ((rsin(S16_AT(p, 0x56)) * 120) >> 12);
            actor->rotY = (S16_AT(p, 0x56) + 0xC00) & 0xFFF;
            break;
        }
        break;
    }
    f_TestAndQueueActorForRender(actor);
    if (actor->active != 0) {
        f_UpdateActorUnscaledModelTransforms(actor);
    }
}

void f_UpdateItemThrownIntoFountain(u8 *a) {
    s16 v[6];
    Tomba *tomba = g_Tomba;
    switch (a[5]) {
    case 0:
        S16_AT(a, 0x40) = 0xC;
        a[5]++;
    case 1:
        if (--S16_AT(a, 0x40) != -1) {
            return;
        }
        a[5]++;
        break;
    case 2:
        f_PositionActorFromModelParts(a, 0, AS_S32(tomba->parts[7]), AS_S32(tomba->parts[4]), 0);
        U16_AT(a, 0x32) -= 0x20;
        if (PTR_AT(a, 0x10)[0xBF] != 0) {
            S16_AT(a, 0x40) = 0x10;
            a[5]++;
        }
        break;
    case 3:
        if (--S16_AT(a, 0x40) == -1) {
            a[5]++;
            f_PlaySoundEffect(2, 0xE, 0);
        }
        U16_AT(a, 0x32) += 0xA;
        break;
    case 4:
        a[4] = 3;
        PTR_AT(a, 0x10)[0xBF] = 0;
        v[1] = 0x222E;
        v[3] = -0xA00;
        v[5] = 0x277E;
        f_SpawnTransientEffectAtFixedPosition(0x802, v, -0x32);
        f_PlaySoundEffect(0x38, 5, 0);
        break;
    }
    a[1] = 1;
}

extern u8 D_800BFA3C;
extern s32 g_FileTableEntry10_s32;
extern void *g_FileTableEntry10;
extern u8 D_8013FF68[];
/* f_InitializeCircusPropModel14, inlined */
static inline void f_InitializeCircusPropModel14_inl(Actor *actor) {
    if (D_800BFA2C != 0) {
        actor->step = 0xA;
    } else {
        actor->step = 0;
    }
    f_InitializeSinglePartActorModel(actor, 0xC, 0x14);
    actor->rotY = -0x400;
}
/* f_InitializeCircusPropSpriteC, inlined */
static inline void f_InitializeCircusPropSpriteC_inl(Actor *actor)
{
    AS_S32(actor->resource) = g_FileTableEntry10_s32;
    f_StartActorTimedFrameSequence(actor, D_8013FF68, 0xC);
    actor->renderKind = 0x10;
    actor->x = 0x67E;
    actor->y = -0xAF0;
    actor->renderMode = 0;
    actor->spriteClut = 0;
    actor->unk5A = 0;
    actor->unk47 = 0;
    actor->partFrame = 0;
    actor->z = 0x1AC2;
}
/* f_InitializeTimedSpriteActor3, inlined */
static inline void func_801173EC_inl(Actor *actor)
{
    AS_S32(actor->resource) = g_FileTableEntry10_s32;
    f_StartActorTimedFrameSequence(actor, D_8013FF68, 0xD);
    actor->renderKind = 0x10;
    actor->spriteClut = 0;
    actor->unk5A = 0;
    actor->unk47 = 0;
    actor->partFrame = 0xF0;
}
/* f_InitializeTimedSpriteActor2, inlined */
static inline void func_801174A4_inl(Actor *actor)
{
    actor->resource = g_FileTableEntry10;
    f_StartActorTimedFrameSequence(actor, D_8013FF68, 0x7);
    actor->renderMode = 0;
    actor->spriteClut = 0;
    actor->renderKind = 0x10;
    actor->unk5A = 0;
    actor->unk47 = 0;
    actor->partFrame = 0;
}
/* f_InitializeTimedSpriteActor, inlined */
static inline void func_801175FC_inl(Actor *actor)
{
    AS_S32(actor->resource) = g_FileTableEntry10_s32;
    f_StartActorTimedFrameSequence(actor, D_8013FF68, 0x10);
    actor->renderKind = 0x10;
    actor->renderMode = 1;
    actor->spriteClut = 0;
    actor->unk5A = 0;
    actor->unk47 = 0;
    actor->partFrame = 0xF0;
}
/* f_ShowPropWhenQuestFlagSet, inlined */
static inline void f_ShowPropWhenQuestFlagSet_inl(Actor *actor)
{
    switch (actor->subState) {
    case 0:
        if (D_800BFA3C) {
            actor->subState = 1;
        }
        break;
    case 1:
        actor->active = 1;
        f_UpdateActorUnscaledModelTransforms(actor);
        break;
    }
}
/* f_HoldPropInFrontOfOwner, inlined */
static inline void f_HoldPropInFrontOfOwner_inl(Actor *actor) {
    void *temp_s0;

    temp_s0 = actor->linked;
    actor->x = (s16) (U16_AT(VOIDP_AT(temp_s0, 0xC0), 0x2C) + ((s32) (rcos(S16_AT(temp_s0, 0x56)) * 0x32) >> 0xC));
    actor->y = (u16) U16_AT(VOIDP_AT(temp_s0, 0xC0), 0x30);
    actor->z = (s16) (U16_AT(VOIDP_AT(temp_s0, 0xC0), 0x34) - ((s32) (rsin(S16_AT(temp_s0, 0x56)) * 0x32) >> 0xC));
    actor->rotY = (u16) S16_AT(temp_s0, 0x56);
    f_TestAndQueueActorForRender(actor);
}
/* Scenery of the circus, by kind (subtype). */
void f_UpdateCircusPropActor(Actor *actor)
{
    switch (actor->state) {
    case 0:
        actor->state = 1;
        /* set up */
        switch (actor->subtype) {
        case 1:
            f_InitializeCircusPropModel14_inl(actor);
            break;
        case 2:
            f_InitializeClownStatueActor(actor);
            break;
        case 3:
            f_InitializeCircusPropSpriteC_inl(actor);
            break;
        case 4:
            f_InitializeThreePartPropModel33(actor);
            break;
        case 5:
            f_InitializeSinglePartActorModel(actor, 0xC, 0x37);
            f_UpdateActorUnscaledModelTransforms(actor);
            break;
        case 6:
            f_InitializeTwoPartPropModel25(actor);
            break;
        case 7:
            func_801173EC_inl(actor);
            break;
        case 8:
            func_801174A4_inl(actor);
            break;
        case 9:
            func_801175FC_inl(actor);
            break;
        }
        break;
    case 1:
        switch (actor->subtype) {
        case 1: /* the one of interior 6: turns when step 1 of the well comes */
            if (g_SceneState[0xE] == 0 || g_SceneState[0xF] != 6) {
                break;
            }
            f_MarkAndQueueActorForRenderByClass(actor);
            switch (actor->step) {
            case 0:
                if (D_800BFA2C == 1) {
                    f_PlaySoundEffect(0x85, 0, 0);
                    actor->step++;
                }
                break;
            case 1:
                actor->rotY -= 0x40;
                if (actor->rotY < -0xA40) {
                    D_800BFA2C = 2;
                    actor->rotY = -0xA00;
                    actor->step++;
                }
                break;
            }
            if (actor->active != 0) {
                f_UpdateActorUnscaledModelTransforms(actor);
            }
            break;
        case 2: /* the statue of the clown */
            f_UpdateClownStatueDestructionSequence(actor);
            break;
        case 3: /* only inside an interior */
            if (g_InsideWeaponlessInterior == 0) {
                actor->state = 3;
                break;
            }
            f_TestAndQueueActorForRender(actor);
            break;
        case 4:
            f_ShowPropWhenQuestFlagSet_inl(actor);
            break;
        case 5:
            f_TestAndQueueActorForRender(actor);
            break;
        case 6:
            f_UpdatePropPassedBetweenHands(actor);
            break;
        case 7:
            f_UpdateItemThrownIntoFountain(actor);
            break;
        case 8:
            f_HoldPropInFrontOfOwner_inl(actor);
            break;
        case 9:
            if (g_InsideWeaponlessInterior == 0) {
                actor->state = 3;
                break;
            }
            actor->active = 1;
            f_AdvanceActorTimedFrameSequence(actor);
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

void f_InitializeCircusPropModel14(Actor *actor) {
    if (D_800BFA2C != 0) {
        actor->step = 0xA;
    } else {
        actor->step = 0;
    }
    f_InitializeSinglePartActorModel(actor, 0xC, 0x14);
    actor->rotY = -0x400;
}

void f_UpdateInteriorLidOpening(Actor *actor) {
    u8 *s = g_SceneState;
    if (s[0xE] == 0) {
        return;
    }
    if (s[0xF] != 6) {
        return;
    }
    f_MarkAndQueueActorForRenderByClass(actor);
    switch (actor->step) {
    case 0:
        if (D_800BFA2C == 1) {
            f_PlaySoundEffect(0x85, 0, 0);
            actor->step++;
        }
        break;
    case 1:
        actor->rotY -= 0x40;
        if (actor->rotY < -0xA40) {
            D_800BFA2C = 2;
            actor->rotY = -0xA00;
            actor->step++;
        }
        break;
    }
    if (actor->active != 0) {
        f_UpdateActorUnscaledModelTransforms(actor);
    }
}

void f_UpdateCircusPropActor();
u8 *f_SpawnCircusPropActor(Actor *a0)
{
    Actor *r = f_AllocateActor(a0, 0, 3, 0x10);

    if (r == 0) {
        return 0;
    }
    r->subtype = 3;
    r->callback = f_UpdateCircusPropActor;
    AS_VOIDP(r->linked) = a0;
    r->poolFlags |= 0x80;
    return r;
}

void f_InitializeCircusPropSpriteC(Actor *actor)
{
    AS_S32(actor->resource) = g_FileTableEntry10_s32;
    f_StartActorTimedFrameSequence(actor, D_8013FF68, 0xC);
    actor->renderKind = 0x10;
    actor->x = 0x67E;
    actor->y = -0xAF0;
    actor->renderMode = 0;
    actor->spriteClut = 0;
    actor->unk5A = 0;
    actor->unk47 = 0;
    actor->partFrame = 0;
    actor->z = 0x1AC2;
}

void f_RenderPropInsideInterior(void *arg0) {
    if (g_InsideWeaponlessInterior == 0) {
        S8_AT(arg0, 4) = 3;
        return;
    }
    f_TestAndQueueActorForRender();
}

void f_ShowPropWhenQuestFlagSet(Actor *actor)
{
    switch (actor->subState) {
    case 0:
        if (D_800BFA3C) {
            actor->subState = 1;
        }
        break;
    case 1:
        actor->active = 1;
        f_UpdateActorUnscaledModelTransforms(actor);
        break;
    }
}

/* Gives the actor its one-part model, turned by a fixed angle. */
void f_InitializeStaticModelActor(Actor *actor)
{
    f_InitializeSinglePartActorModel(actor, 0xC, 0x37);
    f_UpdateActorUnscaledModelTransforms(actor);
}

void f_QueueRenderOnly(void) {
    f_TestAndQueueActorForRender();
}

extern u8 D_80017FE8[];
extern s32 g_FileTableEntry4;
extern u8 D_8014005C_u8Array[];
extern s32 g_FileTableEntry14;
u8 *f_SpawnHandedOverProp(Actor *a0, u8 a1)
{
    Actor *r = f_AllocateActor(a0, 2, 3, 0x10);

    if (r == 0) {
        return 0;
    }
    r->subtype = 6;
    r->callback = f_UpdateCircusPropActor;
    AS_VOIDP(r->linked) = a0;
    r->behaviour = a1;
    return r;
}

void f_UpdateCircusPropActor();
u8 *f_SpawnFountainItemProp(Actor *owner)
{
    Actor *e = f_AllocateActor(owner, 0, 3, 0x10);

    if (e != 0) {
        e->callback = f_UpdateCircusPropActor;
        e->subtype = 7;
    }
    return e;
}

extern u16 g_Tomba_appearanceFlags;
extern u16 g_PurifiedAreas;
/* Sets the actor up as a sprite with a timed frame sequence. */
void f_InitializeTimedSpriteActor3(Actor *actor)
{
    AS_S32(actor->resource) = g_FileTableEntry10_s32;
    f_StartActorTimedFrameSequence(actor, D_8013FF68, 0xD);
    actor->renderKind = 0x10;
    actor->spriteClut = 0;
    actor->unk5A = 0;
    actor->unk47 = 0;
    actor->partFrame = 0xF0;
}

u8 *f_SpawnLockerPropKind8(Actor *a0)
{
    Actor *r = f_AllocateActor(a0, 0, 3, 0x10);

    if (r == 0) {
        return 0;
    }
    r->subtype = 8;
    r->callback = f_UpdateCircusPropActor;
    AS_VOIDP(r->linked) = a0;
    r->poolFlags |= 0x80;
    return r;
}

/* Sets the actor up as a sprite with a timed frame sequence. */
void f_InitializeTimedSpriteActor2(Actor *actor)
{
    actor->resource = g_FileTableEntry10;
    f_StartActorTimedFrameSequence(actor, D_8013FF68, 0x7);
    actor->renderMode = 0;
    actor->spriteClut = 0;
    actor->renderKind = 0x10;
    actor->unk5A = 0;
    actor->unk47 = 0;
    actor->partFrame = 0;
}

void f_HoldPropInFrontOfOwner(Actor *actor) {
    void *temp_s0;

    temp_s0 = actor->linked;
    actor->x = (s16) (U16_AT(VOIDP_AT(temp_s0, 0xC0), 0x2C) + ((s32) (rcos(S16_AT(temp_s0, 0x56)) * 0x32) >> 0xC));
    actor->y = (u16) U16_AT(VOIDP_AT(temp_s0, 0xC0), 0x30);
    actor->z = (s16) (U16_AT(VOIDP_AT(temp_s0, 0xC0), 0x34) - ((s32) (rsin(S16_AT(temp_s0, 0x56)) * 0x32) >> 0xC));
    actor->rotY = (u16) S16_AT(temp_s0, 0x56);
    f_TestAndQueueActorForRender(actor);
}

void f_UpdateCircusPropActor();
u8 *f_SpawnRoomPropKind9(Actor *actor)
{
    Actor *r = f_AllocateActor(actor, 0, 3, 0x10);

    if (r != NULL) {
        r->callback = f_UpdateCircusPropActor;
        r->subtype = 0x9;
    }
    return r;
}

/* Sets the actor up as a sprite with a timed frame sequence. */
void f_InitializeTimedSpriteActor(Actor *actor)
{
    AS_S32(actor->resource) = g_FileTableEntry10_s32;
    f_StartActorTimedFrameSequence(actor, D_8013FF68, 0x10);
    actor->renderKind = 0x10;
    actor->renderMode = 1;
    actor->spriteClut = 0;
    actor->unk5A = 0;
    actor->unk47 = 0;
    actor->partFrame = 0xF0;
}

void f_ShowTimedFrameSprite(void *arg0) {
    S8_AT(arg0, 1) = 1;
    f_AdvanceActorTimedFrameSequence();
}

extern u8 g_Tomba_back;
void f_UpdateHayBundleActor(Actor *actor)
{
    Tomba *tomba;
    u8 *p;

    switch (actor->state) {
    case 0:
        if (g_Tomba_back != 0) {
            f_ClearBackItem();
        }
        if (f_InitializeSinglePartActorModel(actor, 0xC, 0xB) != 0) {
            break;
        }
        actor->unk88 = -0x5A;
        actor->unk8A = 0;
        actor->unk8C = 0;
        actor->rotZ = 0;
        actor->rotX = 0;
        actor->rotY = 0x400;
        f_UpdateActorUnscaledModelTransforms(actor);
        D_800BF860_u8Ptr = actor;
        actor->state++;
        break;
    case 1:
        switch (actor->subState) {
        case 0:
            tomba = g_Tomba;
            if (AS_S16(tomba->appearanceFlags) & 0x8200) {
                break;
            }
            actor->active = tomba->active;
            f_AttachActorToTombaModelPart(actor, (u8 *)&actor->unk88, 0, 0);
            if (D_800BFA2C == 0xC) {
                actor->x = 0x21FC;
                actor->y = -0x9C4;
                actor->z = 0x34D2;
                actor->state = 0;
                actor->subState = 2;
                f_UpdateActorUnscaledModelTransforms(actor);
            }
            break;
        case 3:
            if (D_800BFA2C == 0x10) {
                actor->state = 3;
                break;
            }
        case 1:
            p = actor->linked;
            actor->active = p[1];
            switch (actor->step) {
            case 0:
                actor->unk8C = 0;
                actor->unk8A = 0;
                actor->unk88 = 0;
                actor->rotZ = 0;
                actor->step++;
                break;
            case 1:
                actor->x = *(s16 *)(*(u8 **)(p + 0xDC) + 0x2C);
                actor->y = *(s16 *)(*(u8 **)(p + 0xDC) + 0x30) + 0x32;
                actor->z = *(s16 *)(*(u8 **)(p + 0xDC) + 0x34);
                break;
            }
            f_UpdateActorUnscaledModelTransforms(actor);
            break;
        case 2:
            if (D_800BFA2C == 0xD) {
                actor->subState = 3;
            }
            actor->active = 1;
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

void f_UpdateHayBundleActor();
u8 *f_SpawnHayBundleActor(s32 unused)
{
    u8 *r = f_AllocateActorRecordByType(1, 3, 1);

    if (r == 0) {
        return 0;
    }
    r[2] = 0x12;
    r[3] = 0;
    *(void **)(r + 0x1C) = f_UpdateHayBundleActor;
    r[0x28] |= 0x80;
    return r;
}

void f_UpdateTightropeSag(Actor *actor) {
    s16 *p = (s16 *)((u8 *)&actor->unk60);

    switch (actor->subState) {
    case 0:
        if (p[0] == 1) {
            actor->subState = 1;
        }
        break;
    case 1:
        if (p[0] == 0) {
            actor->step = 0;
            actor->subState = 2;
        }
        break;
    case 2:
        if (p[0] == 0) {
            switch (actor->step) {
            case 0:
                p[4] = 0x400;
                p[3] = -0xC80 - p[2];
                actor->step++;
                break;
            case 1:
                p[4] += 0xF0;
                if (p[4] >= 0x1000) {
                    p[3] >>= 1;
                    if (p[3] == 0) {
                        p[3] = 0;
                        p[4] = 0;
                        actor->subState = 0;
                    } else {
                        p[4] &= 0xFFF;
                    }
                }
                p[2] = ((rsin(p[4]) * p[3]) >> 12) - 0xC80;
                break;
            }
} else {
            p[0] = 1;
        }
        break;
    }
    p[0] = 0;
}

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
    u16 pad2;
    s16 x3, y3;
    u8 u3, v3;
    u16 pad3;
} FT4b;
typedef struct { s16 x, y, w, h; } RectB;
typedef struct { s16 x, y; } XY;
extern void SetTexWindow();
extern u32 *g_RenderOrderingTables;
extern u32 *g_UiPrimitiveCursor_u32Ptr_2;
void f_DrawRopeSegments(s32 n, XY *pt, s32 *z, u8 *uv)
{
    RectB r;
    RectB r2;
    u32 *p;
    FT4b *q;
    s32 ot = z[8];
    s32 i;
    u32 *e1, *e2, *e3;

    if (ot >= 0) {
        p = g_UiPrimitiveCursor_u32Ptr_2;
        r.x = 0;
        r.y = 0;
        r.w = 0;
        r.h = 0;
        SetTexWindow(p, &r);
        e1 = g_RenderOrderingTables + ot;
        do {
            *p = *e1 | 0x02000000;
        } while (0);
        *e1 = (u32)p;
        p += 3;
        g_UiPrimitiveCursor_u32Ptr_2 = p;
        q = (FT4b *)p;
        for (i = 0; i < n - 1; i++) {
            if (z[i] >= 0 && z[i + 1] >= 0 && (pt[i].x < 0x140 || pt[i + 1].x < 0x140) &&
                (pt[i].y < 0xF0 || pt[i + 1].y < 0xF0)) {
                q->rgbc = 0x2D808080;
                q->clut = 0x3B3F;
                q->tpage = 0xE;
                q->x0 = q->x2 = pt[i].x;
                q->x1 = q->x3 = pt[i + 1].x;
                q->y0 = pt[i].y;
                q->y1 = pt[i + 1].y;
                q->y2 = pt[i].y + 4;
                q->y3 = pt[i + 1].y + 4;
                q->u0 = q->u2 = uv[i];
                q->u1 = q->u3 = uv[i + 1];
                q->v0 = q->v1 = 0x40;
                q->v2 = q->v3 = 0x48;
                do {
                    e2 = g_RenderOrderingTables + ot;
                    q->tag = *e2 | 0x09000000;
                } while (0);
                *e2 = (u32)q;
                q++;
            }
        }
        g_UiPrimitiveCursor_u32Ptr_2 = (u32 *)q;
        r2.y = 0x40;
        r2.w = 0x18;
        r2.x = 0;
        r2.h = 8;
        SetTexWindow(q, &r2);
        e3 = g_RenderOrderingTables + ot;
        do {
            q->tag = *e3 | 0x02000000;
        } while (0);
        *e3 = (u32)q;
        g_UiPrimitiveCursor_u32Ptr_2 = (u32 *)q + 3;
    }
}

extern u8 g_ViewMatrix_u8Array[];
void f_DrawTightropePair(Actor *actor) {
    s32 xy[16];
    s32 otz[16];
    u8 col[16];
    s16 v[4];
    s16 *q = (s16 *)((u8 *)&actor->unk60);
    s32 *o;
    s32 i, ang, z1, z2, sh, k;
    s32 h, d1, d2;
    s16 t;
    u8 c;
    SetRotMatrix(g_ViewMatrix_u8Array);
    SetTransMatrix(g_ViewMatrix_u8Array);
    ang = 0;
    i = 0;
    h = q[2] + 0xC80;
    d1 = q[1] - 0x24A0;
    d2 = q[1] - 0x2E9E;
    v[0] = 0x26A0;
    for (; i < 8; i++) {
        v[1] = ((rsin(ang) * h) >> 12) - 0xC80;
        t = i * d1 / 8 + 0x24A0;
        v[2] = t;
        c = (t - 0x24A0) * 216 / 2558;
        col[i] = c;
        otz[i] = f_ProjectPointToScreen(v, &xy[i]);
        t = i * d2 / 8 + 0x2E9E;
        v[2] = t;
        k = 15 - i;
        c = (t - 0x24A0) * 216 / 2558;
        col[k] = c;
        otz[k] = f_ProjectPointToScreen(v, &xy[k]);
        o = &otz[i];
        sh = *o >> 10;
        *o = (*o >> sh) + (sh << 9);
        if ((u32)(*o - 4) >= 0x7FC) {
            *o = -1;
        }
        o = &otz[k];
        sh = *o >> 10;
        *o = (*o >> sh) + (sh << 9);
        if ((u32)(*o - 4) >= 0x7FC) {
            *o = -1;
        }
        ang += 0x80;
    }
    f_DrawRopeSegments(0x10, (XY *)xy, otz, col);
}

void f_DrawTightropeUnderLoad(Actor *actor) {
    s32 xy[16];
    s32 otz[16];
    u8 col[16];
    s16 v[4];
    s16 *q = (s16 *)((u8 *)&actor->unk60);
    s32 *o;
    s32 i, x, y, z, dx, dy, dz, r, sh, tx, ty, tz;
    if (q[0] == 0) {
        return;
    }
    SetRotMatrix(g_ViewMatrix_u8Array);
    SetTransMatrix(g_ViewMatrix_u8Array);
    i = 0;
    z = 0;
    y = 0;
    dx = q[6] - q[2];
    x = 0;
    dy = q[7] - q[3];
    dz = q[8] - q[4];
    for (; i < 16; i++) {
        tx = x / 16;
        ty = y / 16;
        tz = z / 16;
        v[0] = q[2] + tx;
        v[1] = q[3] + ty;
        v[2] = q[4] + tz;
        col[i] = (u32)f_ApproximateVectorLength3D(tx, ty, tz) >> 4;
        r = f_ProjectPointToScreen(v, &xy[i]);
        o = &otz[i];
        sh = r >> 10;
        *o = (r >> sh) + (sh << 9);
        if ((u32)(*o - 4) >= 0x7FC) {
            *o = -1;
        }
        z += dz;
        y += dy;
        x += dx;
    }
    f_DrawRopeSegments(0x10, xy, otz, col);
}

extern u8 *D_800BF864_u8Ptr;
void f_UpdateTightropeActor(Actor *actor)
{
    switch (actor->state) {
    case 0:
        if (actor->subtype == 0) {
            s16 *p = (s16 *)((u8 *)&actor->unk60);
            p[0] = 0;
            p[1] = 0x299F;
            p[2] = -0xC80;
            D_800BF864_u8Ptr = actor;
        }
        actor->state++;
        break;
    case 1:
        switch (actor->subtype) {
        case 0:
            f_UpdateTightropeSag(actor);
            f_DrawTightropePair(actor);
            break;
        case 1:
            f_DrawTightropeUnderLoad(actor);
            break;
        }
        break;
    case 2:
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

extern void *D_800BF864;
void f_InitializeTightrope(void *arg0) {
    void *temp_v1;

    temp_v1 = arg0 + 0x60;
    S16_AT(arg0, 0x60) = 0;
    S16_AT(temp_v1, 2) = 0x299F;
    S16_AT(temp_v1, 4) = -0xC80;
    D_800BF864 = arg0;
}

/* Allocates a linked actor with class parameters 0, 3, and 0x18, sets its callback to 80118184, stores the
 * well-lid actor as its linked object, and returns the new actor or null. The well-lid controller retains it
 * at field +0x14. */
u8 *f_SpawnWellLidLinkedActor(Actor *a0)
{
    Actor *r = f_AllocateActor(a0, 0, 3, 0x18);

    if (r == 0) {
        return 0;
    }
    r->subtype = 1;
    r->callback = f_UpdateTightropeActor;
    AS_VOIDP(r->linked) = a0;
    return r;
}

extern u8 D_800BF9D6;
extern const u16 D_80133058[];
extern const u16 D_8013305E[];
extern const u16 D_80133064[];
extern u8 g_CameraState_mode;
#define SND() \
    if ((g_FrameCounter & 7) == 0) { \
        f_PlaySoundEffect(0x2D, 0x14, -0x50); \
    }
/* Runs the pre-gear Circus bridge/seesaw launch sequence and advances bridge/gear progress through states
 * two, four, and seven. */
void f_UpdateCircusSeesawLaunchedActorSequence(Actor *actor)
{
    s16 dx;
    s16 dz;
    s16 d;
    s32 t;
    const u16 *q;
    u8 *m;
    s16 ang;

    if (actor->subState != 0) {
        actor->active = 1;
    }
    switch (actor->subState) {
    case 0:
        if (D_800BF9D6 != 2) {
            break;
        }
        f_SetCameraMode(8);
        f_SetCameraFocusPosition(POS(actor));
        f_SetActorAnimation(actor, 1, 4);
        {
            const u16 *p = D_80133058;
            dz = p[2] - AS_U16(actor->z);
            dx = D_80133058[0] - AS_U16(actor->x);
            AS_S16(actor->rotY) = -ratan2(dz, dx);
            AS_S16(actor->velX) = rcos(AS_S16(actor->rotY)) >> 4;
            AS_S16(actor->velZ) = -rsin(AS_S16(actor->rotY)) >> 4;
            d = SquareRoot0(dx * dx + dz * dz);
            t = p[1] - AS_U16(actor->y);
            AS_S16(actor->velY) = -rsin(-ratan2((s16)t, d)) >> 4;
        }
        AS_S16(actor->speed) = 0x1400;
        actor->subState++;
        break;
    case 1: {
        f_SetCameraFocusPosition(POS(actor));
        POS_X(actor) += AS_S16(actor->velX) * AS_S16(actor->speed);
        POS_Y(actor) += AS_S16(actor->velY) * AS_S16(actor->speed);
        POS_Z(actor) += AS_S16(actor->velZ) * AS_S16(actor->speed);
        q = D_80133058;
        if ((s16)D_80133058[0] > AS_S16(actor->x)) {
            SND();
            break;
        }
        AS_S16(actor->unk50) = 0xA00;
        AS_U16(actor->x) = D_80133058[0];
        AS_U16(actor->y) = q[1];
        {
            u16 z;
            s32 n;
            n = actor->subState;
            z = q[2];
            actor->subState = n + 1;
            AS_U16(actor->z) = z;
        }
        break;
    }
    case 2: {
        q = D_80133058;
        f_StepActorYawTowardAngle(actor, 0x400, 0x50);
        AS_S16(actor->unk50) -= 0x80;
        if (AS_S16(actor->unk50) < 0x400) {
            AS_S16(actor->unk50) = 0x400;
        }
        POS_Y(actor) += AS_S16(actor->unk50) << 8;
        if (AS_S16(actor->y) < (s16)q[1] + 0xC8) {
            SND();
            break;
        }
        f_SetActorAnimation(actor, 0, 8);
        AS_S16(actor->rotY) = 0x400;
        AS_U16(actor->y) = q[1] + 0xC8;
        actor->subState++;
        break;
    }
    case 3:
        if (D_800BF9D6 != 3) {
            break;
        }
        f_SetActorAnimation(actor, 1, 4);
        {
            const u16 *p = D_8013305E;
            dz = p[2] - AS_U16(actor->z);
            dx = D_8013305E[0] - AS_U16(actor->x);
            AS_S16(actor->rotY) = -ratan2(dz, dx);
            AS_S16(actor->velX) = rcos(AS_S16(actor->rotY)) >> 4;
            AS_S16(actor->velZ) = -rsin(AS_S16(actor->rotY)) >> 4;
            d = SquareRoot0(dx * dx + dz * dz);
            t = p[1] - AS_U16(actor->y);
            AS_S16(actor->velY) = -rsin(-ratan2((s16)t, d)) >> 4;
        }
        AS_S16(actor->speed) = 0x2000;
        actor->subState++;
        break;
    case 4: {
        POS_X(actor) += AS_S16(actor->velX) * AS_S16(actor->speed);
        POS_Y(actor) += AS_S16(actor->velY) * AS_S16(actor->speed);
        POS_Z(actor) += AS_S16(actor->velZ) * AS_S16(actor->speed);
        q = D_8013305E;
        if (AS_S16(actor->z) < (s16)q[2]) {
            f_SetActorAnimation(actor, 2, 4);
            AS_U16(actor->x) = D_8013305E[0];
            AS_U16(actor->y) = q[1];
            AS_U16(actor->z) = q[2];
            D_800BF9D6 = 4;
            D_800BF860_u8Ptr = 0;
            actor->subState++;
            break;
        }
        SND();
        break;
    }
    case 5:
        m = D_800BF860_u8Ptr;
        if (m == 0) {
            break;
        }
        f_SetActorAnimation(actor, 0, 4);
        AS_PTR(actor->linked) = m;
        AS_S16(actor->unk64) = U16_AT(m, 0x36) - AS_U16(actor->z);
        actor->subState++;
        break;
    case 6:
        m = AS_PTR(actor->linked);
        if (m[5] == 0) {
            break;
        }
        ang = S16_AT(*(u8 **)(m + 0xC4), 0xC);
        AS_U16(actor->y) = U16_AT(m, 0x32) - ((rsin(ang) * AS_S16(actor->unk64) >> 12) + 0x96);
        AS_U16(actor->z) = U16_AT(m, 0x36) - (rcos(ang) * AS_S16(actor->unk64) >> 12);
        if (m[5] < 2) {
            break;
        }
        {
            const u16 *p = D_80133064;
            dz = p[2] - AS_U16(actor->z);
            dx = D_80133064[0] - AS_U16(actor->x);
            AS_S16(actor->rotY) = -ratan2(dz, dx);
            AS_S16(actor->velX) = rcos(AS_S16(actor->rotY)) >> 4;
            AS_S16(actor->velZ) = -rsin(AS_S16(actor->rotY)) >> 4;
            d = SquareRoot0(dx * dx + dz * dz);
            t = p[1] - AS_U16(actor->y);
            AS_S16(actor->velY) = -rsin(-ratan2((s16)t, d)) >> 4;
        }
        AS_S16(actor->unk60) = -0x3200;
        AS_S16(actor->unk62) = 0x1A0;
        AS_S16(actor->speed) = 0x1000;
        g_CameraState_mode = 8;
        f_SetCameraFocusPosition(POS(actor));
        actor->subState++;
        break;
    case 7:
        if (AS_S16(actor->unk60) >= 0) {
            actor->subState = 8;
            AS_S16(actor->unk62) = (s16)AS_U16(actor->unk62) >> 2;
        }
    case 8: {
        s32 c;
        f_SetCameraFocusPosition(POS(actor));
        POS_X(actor) += AS_S16(actor->velX) * AS_S16(actor->speed);
        POS_Z(actor) += AS_S16(actor->velZ) * AS_S16(actor->speed);
        POS_Y(actor) += AS_S16(actor->velY) * AS_S16(actor->speed);
        q = D_80133064;
        AS_S16(actor->unk60) += AS_U16(actor->unk62);
        if (AS_S16(actor->unk60) > 0x1800) {
            AS_S16(actor->unk60) = 0x1800;
        }
        POS_Y(actor) += AS_S16(actor->unk60) << 8;
        if (AS_S16(actor->x) > (s16)D_80133064[0]) {
            SND();
            break;
        }
        f_SetActorAnimation(actor, 1, 4);
        /* volatile: stops cse keeping the pre-call const read in a saved register */
        AS_U16(actor->x) = *(volatile u16 *)D_80133064;
        {
            u16 z = q[2];
            actor->subState = 9;
            AS_U16(actor->z) = z;
        }
        break;
    }
    case 9: {
        f_SetCameraFocusPosition(POS(actor));
        q = D_80133064;
        f_StepActorYawTowardAngle(actor, 0, 0x80);
        AS_S16(actor->unk60) += AS_U16(actor->unk62);
        if (AS_S16(actor->unk60) > 0x1800) {
            AS_S16(actor->unk60) = 0x1800;
        }
        POS_Y(actor) += AS_S16(actor->unk60) << 8;
        if ((s16)q[1] > AS_S16(actor->y)) {
            SND();
            break;
        }
        f_SetActorAnimation(actor, 2, 4);
        AS_S16(actor->unk60) = -0x1800;
        AS_S16(actor->timer) = 0;
        AS_S16(actor->rotY) = 0;
        AS_U16(actor->y) = q[1];
        actor->subState++;
        break;
    }
    case 10: {
        u16 t;
        q = D_80133064;
        AS_S16(actor->unk60) += AS_U16(actor->unk62);
        if (AS_S16(actor->unk60) > 0x1800) {
            AS_S16(actor->unk60) = 0x1400;
        }
        POS_Y(actor) += AS_S16(actor->unk60) << 8;
        if (AS_S16(actor->unk60) < 0) {
            goto snd;
        }
        if ((s16)q[1] <= AS_S16(actor->y)) {
            AS_U16(actor->y) = q[1];
            AS_S16(actor->timer)++;
            if (AS_S16(actor->timer) >= 3) {
                D_800BF9D6 = 7;
                f_SetActorAnimation(actor, 0, 4);
                actor->behaviour = 1;
                actor->subState = 0;
                break;
            }
            AS_S16(actor->unk60) = -0x1800;
            break;
        }
    snd:
        SND();
        break;
        }
    }
}

extern u16 D_8013306A[];
/* Runs the later launch/fall sequence after Circus bridge/gear progress reaches eleven. */
void f_UpdateCircusSeesawLaunchedActorAfterGear(u8 *a) {
    s16 dx;
    s16 dz;
    s16 d;
    s32 t;
    f_TestAndQueueActorForRender(a);
    switch (a[5]) {
    case 0:
        if (D_800BF9D6 == 8) {
            f_PlaySoundEffect(0x82, 0xF, 0);
            f_SpawnTransientEffectAtFixedPosition(1, a + 0x2C, -0x14);
            S16_AT(a, 0x36) = 0x2EB8;
            S16_AT(a, 0x58) = 0x400;
            S16_AT(a, 0x50) = -0x1800;
            a[5]++;
        }
        break;
    case 1:
        S16_AT(a, 0x50) += 0x380;
        if (S16_AT(a, 0x50) > 0x1800) {
            S16_AT(a, 0x50) = 0x1800;
        }
        if (S16_AT(a, 0x2E) < 0x1741) {
            U16_AT(a, 0x2E) += 2;
        }
        S32_AT(a, 0x30) += S16_AT(a, 0x50) << 8;
        U16_AT(a, 0x56) += 0x80;
        if (S16_AT(a, 0x32) >= -0xCD0) {
            PTR_AT(a, 0x14)[5] = 1;
            S16_AT(a, 0x2E) = 0x1740;
            S16_AT(a, 0x32) = -0xCD0;
            S16_AT(a, 0x56) = 0x4B0;
            S16_AT(a, 0x58) = 0;
            S16_AT(a, 0x40) = 0;
            a[5]++;
        }
        f_SetCameraFocusPosition(a + 0x2C);
        break;
    case 2:
        S16_AT(a, 0x40)++;
        if (S16_AT(a, 0x40) >= 0x1E) {
            S16_AT(a, 0x40) = 0x3C;
            dz = D_8013306A[2] - U16_AT(a, 0x36);
            dx = D_8013306A[0] - U16_AT(a, 0x2E);
            S16_AT(a, 0x56) = -ratan2(dz, dx);
            S16_AT(a, 0x48) = rcos(S16_AT(a, 0x56)) >> 4;
            S16_AT(a, 0x4C) = -rsin(S16_AT(a, 0x56)) >> 4;
            d = SquareRoot0(dx * dx + dz * dz);
            t = D_8013306A[1] - U16_AT(a, 0x32);
            S16_AT(a, 0x4A) = -rsin(-ratan2((s16)t, d)) >> 4;
            S16_AT(a, 0x44) = 0x1800;
            f_SetActorAnimation(a, 1, 4);
            a[5]++;
        }
        break;
    case 3:
        S32_AT(a, 0x2C) += S16_AT(a, 0x48) * S16_AT(a, 0x44);
        S32_AT(a, 0x34) += S16_AT(a, 0x4C) * S16_AT(a, 0x44);
        S32_AT(a, 0x30) += S16_AT(a, 0x4A) * S16_AT(a, 0x44);
        if (--S16_AT(a, 0x40) == 0) {
            a[4] = 3;
        } else if ((g_FrameCounter & 7) == 0) {
            f_PlaySoundEffect(0x2D, 0x14, -0x50);
        }
        break;
    }
}

extern u8 g_FileTable[];
extern u8 D_80131C10[];
extern u8 D_8014106C[];
extern u8 D_800A3D18_u8Array[];
u8 *f_SpawnCircusQuestRewardActorType0(Actor *a0);
/* Lifecycle wrapper for the actor moved by the Circus seesaw/bridge sequence; exact character or prop
 * identity still needs runtime confirmation. */
void f_UpdateCircusSeesawLaunchedActor(Actor *actor)
{
    u8 *g;

    switch (actor->state) {
    case 0:
        g = g_FileTable;
        if (f_InitializeMultiPartActorModel(actor, 9, *(s32 *)(g + 0x7C), D_80131C10) != 0) {
            break;
        }
        AS_S32(actor->resource) = *(s32 *)(g + 0x80);
        f_InitializeActorScript(actor, D_8014106C, D_800A3D18_u8Array);
        f_SetActorAnimation(actor, 0, 0);
        if (D_800BF9D6 == 0) {
            actor->x = 0x170C;
            actor->y = -0xDAC;
            actor->z = 0x2D26;
            actor->behaviour = 0;
        } else {
            actor->x = 0x16EE;
            actor->y = -0xF8C;
            actor->z = 0x2F3A;
            actor->behaviour = 1;
        }
        AS_VOIDP(actor->unk14) = f_SpawnCircusQuestRewardActorType0(actor);
        actor->state++;
        break;
    case 1:
        switch (actor->behaviour) {
        case 0:
            f_UpdateCircusSeesawLaunchedActorSequence(actor);
            break;
        case 1:
            f_UpdateCircusSeesawLaunchedActorAfterGear(actor);
            break;
        }
        if (actor->active != 0) {
            f_AdvanceActorAnimationAndStoreCompletion(actor);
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

void f_UpdateWomanHeldItemActor(Actor *actor) {
    s32 t;
    switch (actor->state) {
    case 0:
        t = g_FileTableEntry10_s32;
        actor->renderMode = 0;
        actor->renderKind = 0x10;
        actor->unk5A = 0;
        actor->partFrame = 0;
        AS_S32(actor->resource) = t;
        f_StartActorTimedFrameSequence(actor, D_8013FF68, 9);
        actor->x = 0x1589;
        actor->y = -0xCC9;
        actor->spriteClut = 0;
        actor->unk47 = 0;
        actor->rotX = 0;
        actor->rotY = 0;
        actor->rotZ = 0;
        actor->z = 0x275B;
        actor->state++;
    case 1:
        actor->active = 1;
        f_AdvanceActorTimedFrameSequence(actor);
        switch (actor->subState) {
        case 0:
            switch (actor->step) {
            case 1:
                f_StartActorTimedFrameSequence(actor, D_8013FF68, 8);
                actor->step++;
                break;
            case 3:
                f_StartActorTimedFrameSequence(actor, D_8013FF68, 9);
                actor->step++;
                break;
            case 5:
                actor->timer = 0xF;
                actor->timer2 = 0;
                actor->step = 0;
                actor->subState++;
                break;
            }
            break;
        case 2:
            f_PlaceItemInWomansHands(actor);
            if (actor->step == 0) {
                f_SpawnWomanItemBase(actor);
                actor->step++;
            }
        case 1:
            f_BlinkWomanHeldItem(actor);
            break;
        }
        break;
    case 2:
        actor->state = 3;
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

void f_BlinkWomanHeldItem(u8 *a)
{
    if (--*(s16 *)(a + 0x40) == 0) {
        *(s16 *)(a + 0x40) = 15;
        if (*(s16 *)(a + 0x42) == 0) {
            f_StartActorTimedFrameSequence(a, D_8013FF68, 8);
        } else {
            f_StartActorTimedFrameSequence(a, D_8013FF68, 9);
        }
        *(s16 *)(a + 0x42) ^= 1;
    }
}

extern s32 rcos();
void f_PlaceItemInWomansHands(Actor *actor) {
    u8 *b = actor->linked;
    u8 *p = PTR_AT(b, 0xDC);
    u8 *q = PTR_AT(b, 0xD0);
    s16 ang = U16_AT(b, 0x56);
    s32 k;
    actor->x = (S32_AT(p, 0x2C) + S32_AT(q, 0x2C)) / 2;
    actor->y = (S32_AT(p, 0x30) + S32_AT(q, 0x30)) / 2 - 0x78;
    actor->z = (S32_AT(p, 0x34) + S32_AT(q, 0x34)) / 2;
    k = -0x3C;
    actor->x -= (rcos(ang) * k) >> 12;
    actor->z -= (-rsin(ang) * k) >> 12;
}

void f_UpdateWomanItemBaseActor();
u8 *f_SpawnWomanItemBase(Actor *actor)
{
    Actor *r = f_AllocateActor(actor, 1, 3, 0x28);

    if (r != NULL) {
        r->callback = f_UpdateWomanItemBaseActor;
    }
    return r;
}

void f_UpdateWomanHeldItemActor();
u8 *f_SpawnWomanHeldItemActor(Actor *a0)
{
    Actor *r = f_AllocateActor(a0, 0, 3, 0x27);

    if (r) {
        r->callback = f_UpdateWomanHeldItemActor;
    }
    return r;
}

void f_UpdateWomanItemBaseActor(Actor *actor)
{
    u8 *p = actor->linked;

    switch (actor->state) {
    case 0:
        if (f_InitializeSinglePartActorModel(actor, 0xC, 0x29) != 0) {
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
        if (p[4] == 3) {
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

typedef struct { s16 v[5]; } PartInit5;
extern PartInit5 D_80133070[];
extern u8 D_80133098[];
/* Updates the four-part Circus gear mechanism, animates linked gears during bridge progress, and handles
 * Triangle Gear insertion/removal state. */
void f_UpdateCircusGearMechanismActor(Actor *actor)
{
    s32 i;
    s32 n;
    u8 *q;
    u8 *st;
    u8 *g;
    u8 *st2;

    switch (actor->state) {
    case 0:
        n = 4;
        actor->partFrame = n;
        /* no room for its four pieces */
        if (g_FreeModelPartCount < n) {
            actor->state = 3;
            break;
        }
        actor->partCount = 4;
        actor->state++;
        actor->renderMode = 0;
        actor->renderKind = 0;
        /* the pieces, from a table */
        for (i = 0; i < actor->partFrame; i++) {
            q = f_AllocateActorModelPart();
            (actor->parts)[i] = q;
            *(s16 *)(q + 6) = D_80133070[i].v[0];
            *(s16 *)((actor->parts)[i] + 0) = D_80133070[i].v[1];
            *(s16 *)((actor->parts)[i] + 2) = D_80133070[i].v[2];
            *(s16 *)((actor->parts)[i] + 4) = D_80133070[i].v[3];
            *(s16 *)((actor->parts)[i] + 8) = 0;
            *(s16 *)((actor->parts)[i] + 0xA) = 0;
            *(s16 *)((actor->parts)[i] + 0xC) = 0;
            f_SetActorPartModel((actor->parts)[i], 0xC, D_80133070[i].v[4]);
        }
        actor->rotZ = 0;
        actor->rotX = 0;
        actor->rotY = 0x800;
        break;
    case 1:
        if (f_TestAndQueueActorForRender(actor) != 0) {
            f_UpdateActorUnscaledModelTransforms(actor);
        }
        switch (actor->subState) {
        case 0: /* how it is, by the step of the bridge and whether the gear has been taken */
            st = (u8 *)&g_GameState;
            if (st[0x166] >= 0xD) {
                if (st[0xC7] == 0) {
                    f_SetActorPartModel(actor->parts[0], 0xC, 0x1A);
                    actor->subState = 10;
                } else if (!(st[0x1DB] & 4)) {
                    actor->flags = 1;
                    actor->radius = 0x96;
                    actor->width = 0x12C;
                    actor->heightOffset = 0xC8;
                    actor->height = 0x190;
                    f_SetActorPartModel(actor->parts[0], 0xC, 0x1A);
                    actor->subState = 4;
                } else {
                    actor->subState = 10;
                }
            } else {
                actor->subState++;
            }
            break;
        case 1: /* waiting for the gear to be put in (step 0xB) */
            if (D_800BF9D6 == 0xB) {
                D_800BF860_u8Ptr = 0;
                f_PlaySoundEffect(0x1A, 0x1B, 0);
                f_SetActorPartModel(actor->parts[0], 0xC, 0x1A);
                actor->subState++;
            }
            break;
        case 2: /* the wheels turn with the bridge until step 0xD */
            g = g_SceneState;
            if (*(u8 **)(g + 0x58) != 0) {
                if (!(g_FrameCounter & 0xF)) {
                    f_PlaySoundEffect(0x85, 0, 0);
                }
                *(s16 *)(actor->parts[1] + 8) = (0xA00 - (*(u16 *)(*(u8 **)(*(u8 **)(g + 0x58) + 0x38) + 2) << 9)) & 0xFFF;
                *(s16 *)(actor->parts[2] + 8) += 0x80;
            }
            if (D_800BF9D6 == 0xD) {
                *(s16 *)(actor->parts[1] + 8) = *(s16 *)(actor->parts[2] + 8) = 0;
                D_800BF860_u8Ptr = 0;
                actor->subState = 10;
            }
            break;
        case 4: /* the gear can be taken */
            switch (actor->step) {
            case 0:
                if (actor->hitAngle == 1) {
                    f_InitializeActorScript(actor, 0, D_80133098);
                    actor->scriptStatus = 2;
                    actor->flags = 2;
                    actor->step++;
                }
                actor->hitAngle = 0;
                break;
            case 1: /* taken */
                st2 = (u8 *)&g_GameState;
                if (st2[0x26A] != 0) {
                    f_SetActorPartModel(actor->parts[0], 0xC, 0x1E);
                    st2[0x1DB] |= 4;
                    actor->step++;
                }
            case 2:
                f_RunActorScriptInterpreter(actor);
                if (actor->scriptStatus == 0xFF) {
                    f_EndScriptedInteractionAudio();
                    actor->subState = 10;
                    actor->step = 0;
                }
                break;
            }
            break;
        case 10:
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

extern s16 D_801330E0[];
extern void f_PlaySoundEffect();
extern s32 f_SpawnMovementHintActor();
extern s32 f_OpenInteriorEntranceDoor();
extern void f_ApplyInteriorEntranceDoorMirroredYaw();
extern s32 f_CloseInteriorEntranceDoor();
/* Runs the six-phase Circus interior entrance/exit sequence: validates the selected interior, controls Tomba,
 * opens or closes the door, and coordinates transition state. */
s32 f_UpdateCircusInteriorEntranceTransition(Actor *actor)
{
    Tomba *tomba = g_Tomba;
    u8 *p;
    s16 idx;

    switch (actor->step) {
    case 0:
        if ((tomba->groundFlags & 0xF000) != 0x2000) {
            return 0;
        }
        if ((tomba->groundFlags & 0x1F) != actor->subtype) {
            return 0;
        }
        if (tomba->forceUpdate != 0) {
            return 0;
        }
        actor->step++;
        D_1F8001C6 = 1;
        if (g_SceneState[0x10] != 5) {
            tomba->airState = 0;
            f_ResetTombaControlState(tomba);
            tomba->subState = 0;
            tomba->step = 0;
            tomba->subStep = 0;
        }
        g_SceneState[0x10] = 1;
        g_SceneState[0xF] = actor->subtype;
        if (actor->unkBF != 0) {
            f_PlaySoundEffect(0x17, 0, 0xF);
        }
        idx = D_801330E0[actor->subtype];
        if (idx != -1) {
            AS_S32(actor->unk14) = f_SpawnMovementHintActor(idx, 2);
        } else {
            AS_S32(actor->unk14) = 0;
        }
        break;
    case 1:
        if (f_OpenInteriorEntranceDoor(actor) && g_InsideWeaponlessInterior) {
            actor->step++;
            f_ApplyInteriorEntranceDoorMirroredYaw(actor);
            return 0;
        }
        break;
    case 2:
        if (g_SceneState[0x10] != 2) {
            return 0;
        }
        if (g_SceneState[7] != 0) {
            return 0;
        }
        actor->step++;
        p = actor->unk14;
        if (p != NULL) {
            p[4] = 2;
            actor->unk14 = NULL;
        }
        break;
    case 3:
        if ((tomba->groundFlags & 0xF000) != 0x2000) {
            return 0;
        }
        if ((tomba->groundFlags & 0x1F) != actor->subtype) {
            return 0;
        }
        if (tomba->forceUpdate != 0) {
            return 0;
        }
        actor->step++;
        if (g_SceneState[0x10] != 6) {
            tomba->airState = 0;
            f_ResetTombaControlState(tomba);
            tomba->subState = 0;
            tomba->step = 0;
            tomba->subStep = 0;
        }
        g_SceneState[0x10] = 3;
        if (actor->unkBF != 0) {
            f_PlaySoundEffect(0x17, 0, 0xF);
            return 0;
        }
        break;
    case 4:
        if (g_SceneState[0x10] != 4) {
            return 0;
        }
        if (g_SceneState[7] != 0) {
            return 0;
        }
        actor->step++;
        break;
    case 5:
        if (f_CloseInteriorEntranceDoor(actor)) {
            actor->step = 0;
            return 1;
        }
        break;
    }
    return 0;
}

void f_UpdateDoorEnterHint(Actor *actor) {
    Tomba *tomba = g_Tomba;
    s32 k;
    u8 *e;
    switch (actor->step) {
    case 0:
        if ((tomba->groundFlags & 0xF000) == 0x2000 && (tomba->groundFlags & 0x1F) == actor->subtype && tomba->forceUpdate == 0) {
            actor->step = 1;
            actor->timer = 0x3C;
            k = D_801330E0[actor->subtype];
            if (k != -1) {
                actor->unk14 = (u8 *)f_SpawnMovementHintActor(k, 2);
            } else {
                actor->unk14 = 0;
            }
        }
        break;
    case 1:
        if (actor->timer != 0) {
            actor->timer--;
        }
        if ((tomba->groundFlags & 0xF000) != 0x2000 && actor->timer == 0) {
            e = actor->unk14;
            if (e != NULL) {
                e[4] = 2;
                actor->unk14 = 0;
            }
            actor->step = 0;
        }
        break;
    }
}

void f_UpdateDoorEnterAndLeave(u8 *a)
{
    Tomba *tomba = g_Tomba;
    u8 *g;

    switch (a[6]) {
    case 0:
        if (g_AreaSection == 2) {
            *(s16 *)(a + 0x50) = 0x400;
            a[6]++;
            f_ApplyInteriorEntranceDoorMirroredYaw(a);
            *(s16 *)(a + 0x42) = 0xF;
        } else {
            a[6] = 3;
        }
        break;
    case 1:
        if (--*(s16 *)(a + 0x42) == -1) {
            a[6]++;
        }
        break;
    case 2:
        if (f_CloseInteriorEntranceDoor(a) != 0) {
            a[6]++;
            g_AreaSection = 1;
        }
        break;
    case 3:
        if ((tomba->groundFlags & 0xF000) == 0x2000 && (tomba->groundFlags & 0x1F) == a[3] && tomba->forceUpdate == 0) {
            a[6]++;
            D_1F8001C6 = 1;
            g_ScriptedInteractionMode = 2;
            tomba->airState = 0;
            f_ResetTombaControlState(tomba);
            tomba->subState = 0;
            tomba->step = 0;
            tomba->subStep = 0;
            if (a[0xBF] != 0) {
                f_PlaySoundEffect(0x17, 0, 0xF);
            }
        }
        break;
    case 4:
        if (f_OpenInteriorEntranceDoor(a) != 0) {
            a[6]++;
            g_GameplayPhase = 1;
            g = g_SceneState;
            g[7] = 2;
            g[0x31] = 1;
            *(s16 *)(g + 0x32) = 0x11D;
        }
        break;
    }
}

void f_UpdateTinyDoorTooBigForTomba(Actor *actor)
{
    Tomba *tomba = g_Tomba;
    u8 *g;
    s32 v;

    if (g_TimeStopped != 0) {
        return;
    }
    switch (actor->subState) {
    case 0:
        if ((tomba->groundFlags & 0xF000) == 0x2000 && (tomba->groundFlags & 0x1F) == actor->subtype && tomba->forceUpdate == 0) {
            f_StartEvent(0x56);
            v = tomba->statusFlags;
            if (v & 1) {
                actor->subState = 1;
                g_ScriptedInteractionMode = 2;
                tomba->subState = 0x38;
                tomba->step = 2;
            } else if (v & 2) {
                actor->subState = 3;
                g_ScriptedInteractionMode = 2;
                tomba->subState = 0x39;
                tomba->step = 2;
            } else {
                actor->subState = 4;
                f_PlaySoundEffect(0x19, 0, 0xF);
                f_QueueResourceMessage(0x51, 0x41);
            }
        }
        break;
    case 1:
        if (g_TombaCutsceneControl != 0) {
            actor->subState++;
            f_PlaySoundEffect(0x8D, 0, 0);
            f_QueueResourceMessage(0x4F, 0x41);
        }
        break;
    case 2:
        if (f_UpdateCircusInteriorEntranceTransition(actor) != 0) {
            actor->subState = 0;
        }
        break;
    case 3:
        if (g_TombaCutsceneControl != 0) {
            actor->subState++;
            g_ScriptedInteractionMode = 0;
            f_PlaySoundEffect(0x19, 0, 0xF);
            f_QueueResourceMessage(0x51, 0x41);
        }
        break;
    case 4:
        if ((tomba->groundFlags & 0xF000) != 0x2000) {
            actor->subState = 0;
        } else if (tomba->statusFlags & 1) {
            g_ScriptedInteractionMode = 2;
            g = g_SceneState;
            g[0x16] = 0;
            if (g[6] != 0) {
                actor->subState = 1;
            }
        }
        break;
    }
}

void f_UpdateTinyDoorEntry(Actor *actor) {
    Tomba *tomba = g_Tomba;
    switch (actor->step) {
    case 0:
        if ((tomba->groundFlags & 0xF000) != 0x2000) break;
        if ((tomba->groundFlags & 0x1F) != actor->subtype) break;
        if (tomba->forceUpdate != 0) break;
        actor->step++;
        D_1F8001C6 = 1;
        {
        u8 *g = g_SceneState;
        g[0x10] = 1;
        g[0xF] = actor->subtype;
        }
        if (actor->unkBF != 0) {
            f_PlaySoundEffect(0x17, 0, 0xF);
        }
        if (D_801330E0[actor->subtype] != -1) {
            AS_S32(actor->unk14) = f_SpawnMovementHintActor(D_801330E0[actor->subtype], 2);
        } else {
            AS_S32(actor->unk14) = 0;
        }
        break;
    case 1:
        if (g_SceneState[0xE] == 0) break;
        actor->step++;
        break;
    case 2:
        {
        u8 *g = g_SceneState;
        if (g[0x10] != 2) break;
        if (g[7] != 0) break;
        actor->step++;
        if (AS_S32(actor->unk14) != 0) {
            (actor->unk14)[4] = 2;
            AS_S32(actor->unk14) = 0;
        }
        }
        break;
    case 3:
        if ((tomba->groundFlags & 0xF000) != 0x2000) break;
        if ((tomba->groundFlags & 0x1F) != actor->subtype) break;
        if (tomba->forceUpdate != 0) break;
        actor->step++;
        g_SceneState[0x10] = 3;
        if (actor->unkBF != 0) {
            f_PlaySoundEffect(0x17, 0, 0xF);
        }
        break;
    case 4:
        {
        u8 *g = g_SceneState;
        if (g[0x10] != 4) break;
        if (g[7] != 0) break;
        }
        actor->step++;
        break;
    case 5:
        actor->step = 0;
        break;
    }
}

extern u8 g_Tomba_statusFlags;
/* The doors of the circus, by their kind (subtype): each one with its own model and rules. */
void f_UpdateDoorActor(Actor *actor) {
    switch (actor->state) {
    case 0:
        if (f_InitializeSinglePartActorModel(actor, 0xC, 0) != 0) {
            break;
        }
        {
            actor->state++;
            AS_S32(actor->unk14) = 0;
            actor->unkBF = 0;
            actor->poolFlags |= 0x80;
            actor->unk5A = actor->rotY;
            S32_AT(actor->parts[0], 0x40) = 0;
        }
        /* models; other ones with time stopped */
        switch (actor->subtype) {
        case 4:
            if (g_TimeStopped != 0) {
                f_SetActorPartModel(actor->parts[0], 0xC, 0x3A);
            } else {
                f_SetActorPartModel(actor->parts[0], 0xC, 0xF);
            }
            actor->animation = 1;
            actor->unkBF = 1;
            if (g_PurifiedAreas & 2) {
                actor->subState = 1;
            } else {
                actor->subState = 0;
            }
            break;
        case 5:
            actor->animation = 1;
            actor->unkBF = 1;
            f_SetActorPartModel(actor->parts[0], 0xC, 0xD);
            break;
        case 9:
            if (g_TimeStopped != 0) {
                f_SetActorPartModel(actor->parts[0], 0xC, 0x39);
            } else {
                f_SetActorPartModel(actor->parts[0], 0xC, 0xE);
            }
            actor->renderMode |= 4;
            actor->parts[0][0x3F] = 0x14;
            actor->animation = 0;
            actor->unkBF = 1;
            break;
        case 12: /* Tomba has just come out of this one. */
            {
                u8 *g = g_SceneState;
                if (g[0xE] != 0 && g[0xF] == 0xC) {
                    actor->state = 1;
                    actor->subState = 0;
                    actor->step = 2;
                }
            }
            break;
        case 1: case 2: case 3: case 6: case 7: case 8: case 10: case 11:
            break;
        }
        f_UpdateActorUnscaledModelTransforms(actor);
        break;
    case 1:
        switch (actor->subtype) {
        case 4: /* closed until the area is purified: a message when he touches it */
            switch (actor->subState) {
            case 0:
                {
                    Tomba *tomba = g_Tomba;
                    switch (actor->step) {
                    case 0:
                        if ((tomba->groundFlags & 0xF000) == 0x2000 && (tomba->groundFlags & 0x1F) == actor->subtype && tomba->forceUpdate == 0) {
                            actor->step = 1;
                            f_QueueResourceMessage(0x2B, 0x41);
                            f_PlaySoundEffect(0x19, 0, 0xF);
                        }
                        break;
                    case 1:
                        if ((tomba->groundFlags & 0xF000) != 0x2000) {
                            actor->step = 0;
                        }
                        break;
                    }
                }
                break;
            case 1:
                f_UpdateDoorEnterAndLeave(actor);
                break;
            }
            if (f_TestAndQueueActorForRender(actor) != 0) {
                f_UpdateActorUnscaledModelTransforms(actor);
            }
            break;
        case 5: /* a door with its own rules */
            f_UpdateTinyDoorTooBigForTomba(actor);
            if (f_TestAndQueueActorForRender(actor) != 0) {
                f_UpdateActorUnscaledModelTransforms(actor);
            }
            break;
        case 7: /* only when event 0x68 has started */
            f_TestAndQueueActorForRender(actor);
            {
                u8 *g = (u8 *)&g_GameState;
                if (g[0x68] != 0 || (U16_AT(g, 0x2E) & 0x200)) {
                    f_UpdateCircusInteriorEntranceTransition(actor);
                }
            }
            break;
        case 9: /* only for the small Tomba */
            if (g_TimeStopped == 0) {
                switch (actor->subState) {
                case 0:
                    if (g_Tomba_statusFlags & 4) {
                        actor->subState = 2;
                    } else {
                        f_UpdateDoorEnterHint(actor);
                    }
                    break;
                case 1:
                    if (!(g_Tomba_statusFlags & 4)) {
                        actor->subState = 0;
                    } else {
                        f_UpdateCircusInteriorEntranceTransition(actor);
                    }
                    break;
                case 2: /* he is small now: the message goes */
                    if (g_ScriptedInteractionMode == 0) {
                        u8 *o = actor->unk14;
                        if (o != NULL) {
                            o[4] = 2;
                            AS_S32(actor->unk14) = 0;
                        }
                        actor->subState = 1;
                        actor->step = 0;
                        actor->timer = 0;
                    }
                    break;
                }
            }
            if (f_TestAndQueueActorForRender(actor) != 0) {
                f_UpdateActorUnscaledModelTransforms(actor);
            }
            break;
        case 1: case 2: case 3: case 6: case 8: case 10: case 11: /* ordinary ones */
            f_TestAndQueueActorForRender(actor);
            f_UpdateCircusInteriorEntranceTransition(actor);
            break;
        case 12:
            f_TestAndQueueActorForRender(actor);
            f_UpdateTinyDoorEntry(actor);
            break;
        }
        actor->onGround = 0;
        if (g_InsideWeaponlessInterior != 0) {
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

void f_UpdateCircusInteriorEntranceTransitionWrapper_8011A83C(void) {
    ((s32 (*)())f_UpdateCircusInteriorEntranceTransition)();
}

void f_UpdateCircusInteriorEntranceTransitionWrapper_8011A85C(void) {
    ((s32 (*)())f_UpdateCircusInteriorEntranceTransition)();
}

void f_UpdateCircusInteriorEntranceTransitionWrapper_8011A87C(void) {
    ((s32 (*)())f_UpdateCircusInteriorEntranceTransition)();
}

void f_UpdateLockedDoorMessage(Actor *actor)
{
    Tomba *tomba;

    switch (actor->subState) {
    case 0:
        tomba = g_Tomba;
        switch (actor->step) {
        case 0:
            if ((tomba->groundFlags & 0xF000) == 0x2000 && (tomba->groundFlags & 0x1F) == actor->subtype && tomba->forceUpdate == 0) {
                actor->step = 1;
                f_QueueResourceMessage(0x2B, 0x41);
                f_PlaySoundEffect(0x19, 0, 0xF);
            }
            break;
        case 1:
            if ((tomba->groundFlags & 0xF000) != 0x2000) {
                actor->step = 0;
            }
            break;
        }
        break;
    case 1:
        f_UpdateDoorEnterAndLeave(actor);
        break;
    }
}

void f_UpdateCircusInteriorEntranceTransitionWrapper_8011A980(void) {
    ((s32 (*)())f_UpdateCircusInteriorEntranceTransition)();
}

void f_UpdateDoorAfterQuest(void) {
    if ((g_GameState.pad1[0x67] != 0) || (U16_AT(&g_GameState, 0x2E) & 0x200)) {
        ((s32 (*)())f_UpdateCircusInteriorEntranceTransition)();
    }
}

void f_UpdateCircusInteriorEntranceTransitionWrapper_8011A9EC(void) {
    ((s32 (*)())f_UpdateCircusInteriorEntranceTransition)();
}

void f_UpdateDoorBySwitchFlag(Actor *actor)
{
    u8 *q;

    if (g_TimeStopped != 0) {
        return;
    }
    switch (actor->subState) {
    case 0:
        if (g_Tomba_statusFlags & 4) {
            actor->subState = 2;
        } else {
            f_UpdateDoorEnterHint(actor);
        }
        break;
    case 1:
        if (!(g_Tomba_statusFlags & 4)) {
            actor->subState = 0;
        } else {
            f_UpdateCircusInteriorEntranceTransition(actor);
        }
        break;
    case 2:
        if (g_ScriptedInteractionMode != 0) {
            break;
        }
        q = actor->unk14;
        if (q != 0) {
            q[4] = 2;
            actor->unk14 = 0;
        }
        actor->subState = 1;
        actor->step = 0;
        actor->timer = 0;
        break;
    }
}

void f_UpdateCircusInteriorEntranceTransitionWrapper_8011AAFC(void) {
    ((s32 (*)())f_UpdateCircusInteriorEntranceTransition)();
}

void f_UpdateCircusInteriorEntranceTransitionWrapper_8011AB1C(void) {
    ((s32 (*)())f_UpdateCircusInteriorEntranceTransition)();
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
    u8 *o = *(u8 **)(a + 0xC0);
    s32 h;
    s32 i;
    u16 n;
    u16 u0, u1, u2, u3;
    u16 t0, t1;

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
    f_ProjectAndQueueFourVertexPrimitive(PP, (void *)0x1F800028, 0);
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
    n = *(u16 *)(o + 0x3A) / 80;
    PP->uv0 = u0;
    PP->uv1 = u1;
    PP->uv2 = u2;
    PP->uv3 = u3;
    for (i = 0; i <= n + 2; i++) {
        f_ProjectAndQueueFourVertexPrimitive(PP, VV, 0);
        VV[0].vy -= 0x50;
        VV[1].vy -= 0x50;
        VV[2].vy -= 0x50;
        VV[3].vy -= 0x50;
    }
    f_ProjectAndQueueFourVertexPrimitive(PP, VV, 0);
}

typedef struct { s16 m[3][3]; s16 pad; s32 t[3]; } AreaMatrix;
typedef struct { u8 pad[0x28]; AreaMatrix m; } AreaScratchD0;
extern AreaScratchD0 g_Camera_AreaScratchD0;
extern AreaMatrix g_ScratchMatrix0;
/* Draws the actor with the matrix of its first model part times the camera's. */
void f_DrawActorWithPart0Transform(u8 *a) {
    g_ScratchVectorA_AreaSVec.x = S16_AT(PTR_AT(a, 0xC0), 0x2C);
    g_ScratchVectorA_AreaSVec.y = S16_AT(PTR_AT(a, 0xC0), 0x30);
    g_ScratchVectorA_AreaSVec.z = S16_AT(PTR_AT(a, 0xC0), 0x34);
    MulMatrix0(&g_Camera_AreaScratchD0.m, PTR_AT(a, 0xC0) + 0x18, &g_ScratchMatrix0);
    ApplyRotMatrix(&g_ScratchVectorA_AreaSVec, g_ScratchMatrix0.t);
    g_ScratchMatrix0.t[0] += g_Camera_AreaScratchD0.m.t[0];
    g_ScratchMatrix0.t[1] += g_Camera_AreaScratchD0.m.t[1];
    g_ScratchMatrix0.t[2] += g_Camera_AreaScratchD0.m.t[2];
    SetRotMatrix(&g_ScratchMatrix0);
    SetTransMatrix(&g_ScratchMatrix0);
    f_DrawActorTexturedCard(a);
}

extern s16 D_801330FC;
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
    actor->unk60 = 0xF;
    actor->unk62 = 0x343F;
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
    actor->unk88 = D_801330FC;
    actor->unk8A = (&D_801330FC)[1];
    actor->unk8C = (&D_801330FC)[2];
    actor->rotX = (&D_801330FC)[3];
    actor->rotY = (&D_801330FC)[4];
    actor->rotZ = (&D_801330FC)[5];
    (*(Sub **)((u8 *)&actor->parts[0]))->f3A = (&D_801330FC)[6];
    actor->radius = (&D_801330FC)[7];
    actor->width = (&D_801330FC)[8];
    actor->heightOffset = (&D_801330FC)[9];
    actor->height = (&D_801330FC)[10];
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
    s32 s = actor->state;
    switch (s) {
    case 0:
        f_InitializeHangingChainActor(actor);
        break;
    case 1:
        actor->rotY = -g_CameraYaw;
        f_UpdateActorUnscaledModelTransforms(actor);
        actor->active = s;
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

extern u16 g_StoredAppearanceAndPhysics;
extern s16 D_801003F8;
extern u8 D_800BFA2B;
void f_UpdateGhostStickerState1(Actor *actor) {
    Tomba *tomba = g_Tomba;
    u8 *q = g_CameraState_u8Array;
    u8 *g;
    s32 d;
    s32 e;
    switch (actor->subState) {
    case 0:
        if (actor->onGround != 0 && tomba->onGround != 0 && tomba->forceUpdate == 0) {
            d = (ratan2(-(s16)(AS_U16(actor->z) - AS_U16(tomba->z)), (s16)(AS_U16(actor->x) - AS_U16(tomba->x))) & 0xFFF) - AS_U16(tomba->rotY);
            d *= 16;
            if ((g_StoredAppearanceAndPhysics & 0x200) && abs((s16)d) < 0x2001) {
                S16_AT(actor, 0x60) = 0xFC0;
                actor->subState++;
                g_ScriptedInteractionMode = 2;
                f_ResetTombaControlState(tomba);
                tomba->state = 4;
                tomba->subState = 0x21;
                tomba->step = 0;
                f_SetTombaAnimationIfChanged(tomba, 2, 0);
                tomba->rotY = 0xC00;
            }
            f_StartEvent(0x7C);
        }
        break;
    case 1:
        actor->subState++;
        q[0x64] = 1;
        S16_AT(q, 0x6E) = 0x80;
        S16_AT(q, 0x70) = -0x200;
        S16_AT(q, 0x6C) = D_801003F8 * 5;
        f_SetCameraFocusPosition(POS(actor));
        break;
    case 2:
        if (q[0x66] == 3) {
            actor->timer = 0x18;
            S16_AT(actor, 0x44) = 0;
            actor->subState++;
        }
        break;
    case 3:
        if (actor->timer == 0) {
            if (f_IsEventPresentationComplete() != 0) {
                actor->subState++;
                f_SetDoubleBufferedClearColor(0, 0, 0);
                g_GameplayPhase = 0;
                g = g_SceneState;
                g[0x31] = 1;
                g[7] = 2;
                S16_AT(g, 0x32) = 0x602;
                D_800BFA2B = 1;
            }
        } else {
            AS_U16(actor->timer)--;
            POS_X(tomba) += rsin(S16_AT(actor, 0x60)) * S16_AT(actor, 0x44);
            POS_Z(tomba) += rcos(S16_AT(actor, 0x60)) * S16_AT(actor, 0x44);
            if (S16_AT(actor, 0x44) < 0x200) {
                U16_AT(actor, 0x44) += 0x20;
            }
        }
        break;
    case 4:
        break;
    }
}

void f_UpdateGhostStickerActor(Actor *actor) {
    switch (actor->state) {
    case 0:
        actor->state = 1;
        actor->flags = 1;
        if (actor->subtype == 0) {
            actor->radius = 0x9C;
            actor->width = 0x138;
            actor->heightOffset = 0xC8;
            actor->height = 0x12C;
        }
        actor->onGround = 0;
        break;
    case 1:
        if (actor->subtype == 0) {
            f_UpdateGhostStickerState1(actor);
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

extern u8 D_80133114[];
void f_UpdateClosetKeyActor(Actor *actor)
{
    u8 *g;

    switch (actor->state) {
    case 0:
        AS_S32(actor->resource) = g_FileTableEntry10_s32;
        f_StartActorTimedFrameSequence(actor, D_8013FF68, 4);
        actor->renderKind = 0x10;
        actor->radius = 0xAA;
        actor->width = 0x154;
        actor->heightOffset = 0x64;
        actor->renderMode = 0;
        actor->spriteClut = 0;
        actor->unk5A = 0;
        actor->unk47 = 0;
        actor->partFrame = 0;
        actor->flags = 1;
        actor->height = 0xC8;
        actor->hitAngle = 0;
        f_SetPickupWhiteTintEnabled(actor, 0);
        actor->state++;
        break;
    case 1:
        f_TestAndQueueActorForRender(actor);
        switch (actor->subState) {
        case 0:
            if (actor->hitAngle == 1) {
                f_InitializeActorScript(actor, 0, D_80133114);
                actor->scriptStatus = 2;
                actor->flags = 2;
                actor->hitAngle = 0;
                actor->subState++;
            }
            break;
        case 1:
            if (actor->scriptStatus == 0xFF) {
                g = (u8 *)&g_GameState;
                g[0x1D5] |= 2;
                actor->state = 2;
            }
            f_RunActorScriptInterpreter(actor);
            break;
        }
        f_UpdatePickupBlinkRenderFlag(actor, 0);
        break;
    case 2:
        f_EndScriptedInteractionAudio();
        actor->unk68 = 0x33;
        f_GrantNonGemPickupReward(actor);
        actor->state = 3;
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

extern PartInit D_8013313C[];
u8 *f_AllocateActorModelPart();
/* Initializes the three-part Circus clothes locker and chooses its closed/open state from persistent locker
 * progress. */
void f_InitializeCircusClothesLockerActor(PartsOwner *a)
{
    s32 i;
    u8 *q;
    s32 k;

    a->pad[8] = 3;
    k = 3;
    if (g_FreeModelPartCount < k) {
        a->pad[4] = k;
        return;
    }
    a->pad[9] = k;
    a->pad[0xD] = 0;
    a->pad[0xB] = 0;
    *(s16 *)(a->pad + 0x54) = 0;
    *(s16 *)(a->pad + 0x56) = 0;
    *(s16 *)(a->pad + 0x58) = 0;
    if (D_800BF9D5 < 3) {
        *(void **)(a->pad + 0x14) = f_SpawnCircusPropActor(a);
        a->pad[0] = 1;
    } else {
        a->pad[5] = k;
        a->pad[0] = 2;
    }
    *(s16 *)(a->pad + 0x80) = 0x12C;
    *(s16 *)(a->pad + 0x82) = 0x258;
    *(s16 *)(a->pad + 0x84) = 0x1C2;
    *(s16 *)(a->pad + 0x86) = 0x258;
    for (i = 0; i < a->pad[8]; i++) {
        q = f_AllocateActorModelPart();
        a->parts[i] = q;
        *(s16 *)(q + 6) = D_8013313C[i].v[0];
        *(s16 *)(a->parts[i] + 0) = D_8013313C[i].v[1];
        *(s16 *)(a->parts[i] + 2) = D_8013313C[i].v[2];
        *(s16 *)(a->parts[i] + 4) = D_8013313C[i].v[3];
        *(s16 *)(a->parts[i] + 8) = 0;
        *(s16 *)(a->parts[i] + 0xA) = 0;
        *(s16 *)(a->parts[i] + 0xC) = 0;
        f_SetActorPartModel(a->parts[i], 0xC, i + 0x17);
    }
    a->pad[0x2B] = 0;
    a->pad[4]++;
}

extern u8 D_80133154[];
extern u8 D_80133198[];
extern u8 D_800A3E58[];
extern u8 D_800BFAE7;
extern u8 g_PresentationBusyFlags;
extern void f_RunActorScriptInterpreter(Actor *);
/* Handles locker interaction, Closet Key validation/removal, door animation, and persistent opened state. */
void f_UpdateCircusClothesLockerActor(u8 *a)
{
    s32 t;

    if (f_TestAndQueueActorForRender(a) != 0) {
        f_UpdateActorUnscaledModelTransforms(a);
    }
    switch (a[5]) {
    case 0:
        if (a[0x2B] != 0) {
            a[0] = 2;
            a[0x2B] = 0;
            S16_AT(a, 0x40) = 0;
            a[6] = 0;
            if (D_800BFAE7 == 0) {
                f_QueueResourceMessage(0x2B, 0x41);
                a[5] = 1;
            } else {
                f_InitializeActorScript(a, 0, D_80133154);
                a[0x70] = 2;
                a[5] = 2;
            }
        }
        break;
    case 1:
        if (!(g_PresentationBusyFlags & 1) || ++S16_AT(a, 0x40) >= 0x78) {
            if (D_800BFAE7 != 0) {
                S16_AT(a, 0x60) = 0;
                a[5]++;
            } else {
                a[0] = 1;
                a[5] = 0;
                f_EndScriptedInteractionAudio();
            }
        }
        break;
    case 2:
        switch (a[6]) {
        case 0:
            f_RunActorScriptInterpreter(a);
            if (a[0x70] == 0xFF) {
                f_RemoveItemWithMessage(0x33, 1);
                f_PlaySoundEffect(0x1A, -5, 0);
                (*(u8 **)(a + 0x14))[4] = 3;
                a[6]++;
            }
            break;
        case 1:
            S16_AT(a, 0x60) += 0x10;
            if (S16_AT(a, 0x60) >= 0x400) {
                S16_AT(a, 0x60) = 0x400;
                f_InitializeActorScript(a, 0, D_80133198);
                a[0x70] = 2;
                a[6]++;
            }
            t = rsin(S16_AT(a, 0x60)) >> 2;
            S16_AT(*(u8 **)(a + 0xC4), 0xA) = t;
            S16_AT(*(u8 **)(a + 0xC8), 0xA) = -t;
            break;
        case 2:
            f_RunActorScriptInterpreter(a);
            if (a[0x70] == 0xFF) {
                D_800BF9D5 = 3;
                a[6]++;
            }
            break;
        case 3:
            S16_AT(a, 0x60) -= 0x10;
            if (S16_AT(a, 0x60) <= 0) {
                f_PlaySoundEffect(0x1A, -5, 0);
                f_InitializeActorScript(a, 0, D_800A3E58);
                a[0x70] = 2;
                S16_AT(a, 0x60) = 0;
                a[6]++;
            }
            t = rsin(S16_AT(a, 0x60)) >> 2;
            S16_AT(*(u8 **)(a + 0xC4), 0xA) = t;
            S16_AT(*(u8 **)(a + 0xC8), 0xA) = -t;
            break;
        case 4:
            f_RunActorScriptInterpreter(a);
            if (a[0x70] == 0xFF) {
                a[5] = 3;
            }
            break;
        }
        break;
    }
}

void f_RunCircusClothesLockerActor(void *arg0) {
    u8 temp_v1;

    temp_v1 = U8_AT(arg0, 4);
    switch (temp_v1) {                              /* irregular */
    case 0:
        ((void (*)())f_InitializeCircusClothesLockerActor)();
        return;
    case 1:
        ((void (*)())f_UpdateCircusClothesLockerActor)();
        return;
    case 3:
        f_DestroyActor();
        /* fallthrough */
    case 2:
        return;
    }
}

typedef struct { s16 p0, x, p4, y, p8, z; } HV;
extern u8 *g_CurrentScriptActor;
s32 f_WalkTombaToLockerScriptStep(u8 *a)
{
    HV v;
    Actor *g = g_CurrentScriptActor;

    switch (a[0x78]) {
    default:
        return 0;
    case 0:
        v.x = 0x63A;
        v.y = -0xAF0;
        v.z = 0x1B5C;
        f_SetScriptActorInteractionOffset(g, 1, &v);
        f_SetCurrentScriptActorMode(3);
        a[0x78]++;
        break;
    case 1:
        if (g->subtype == 0) {
            f_SetCurrentScriptActorMode(1);
            *(s16 *)(a + 0x4A) = 0;
            return 1;
        }
        return 0;
    }
    return 0;
}

extern s8 g_CurrentScriptActor_s8Array[];
s32 f_SpawnLockerPropScriptStep(void *arg0) {
    S32_AT(arg0, 0x14) = f_SpawnLockerPropKind8(*((s32 *)g_CurrentScriptActor_s8Array));
    return 1;
}

s32 f_RemoveLockerPropScriptStep(void *arg0) {
    f_SetActorAnimation(*((s32 *)g_CurrentScriptActor_s8Array), 0, 4);
    S8_AT(VOIDP_AT(arg0, 0x14), 4) = 3;
    return 1;
}

typedef struct { u8 pad[0x60]; s32 unk60; s32 unk64; } AreaStateF58;
typedef struct { u8 pad0[7]; u8 unk7; u8 pad8[6]; u8 unkE; u8 unkF; u8 pad10[0x21]; u8 unk31; s16 unk32; } AreaState808_E;
typedef struct { u8 pad[0xC0]; u8 *parts[1]; } AreaPartsOwner;
typedef struct { s16 unk0; s16 x, y, z; } PartPose;
extern PartPose D_80133210[3];
extern PartPose D_80133228[3];
typedef struct { u8 pad[0x5E]; u8 pose; u8 pad2[0xC0 - 0x5F]; s16 *parts[3]; } PosedActor;
typedef struct { s16 x, y, z, pad; } RingVec;
typedef struct { s16 pos; s16 vel; } RiseMotion;
/* Configures the Magic Flower's three model parts from one of two coordinate/model-index tables and records
 * whether the watered model state is active. */
void f_SetMagicFlowerModelState(PosedActor *a, s32 b, s32 c) {
    s32 i;

    for (i = 0; i < 3; i++) {
        if (b == 0) {
            f_SetActorPartModel(a->parts[i], c, i);
            a->parts[i][0] = D_80133210[i].x;
            a->parts[i][1] = D_80133210[i].y;
            a->parts[i][2] = D_80133210[i].z;
        } else {
            f_SetActorPartModel(a->parts[i], c, i + 3);
            a->parts[i][0] = D_80133228[i].x;
            a->parts[i][1] = D_80133228[i].y;
            a->parts[i][2] = D_80133228[i].z;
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

extern u8 g_FileTable_u8Array[];
extern u8 D_80133210_u8Array[];
void f_UpdateFlowerActor(u8 *a)
{
    s32 s = a[4];
    u8 *g;
    Actor *e;

    switch (s) {
    case 0:
        g = g_FileTable_u8Array;
        if (f_InitializeMultiPartActorModel(a, 3, *(s32 *)(g + 0x48), D_80133210_u8Array) == 0) {
            *(s32 *)(a + 0x3C) = *(s32 *)(g + 0x4C);
            {
                u8 *st = (u8 *)&g_GameState;
                if (st[3] != 0) {
                    a[4] = 3;
                    goto spawn;
                }
                if ((st[0x1A3] >> a[3]) & 1) {
                    a[0x5E] = 0;
                    f_StartActorSkeletalAnimation(a, D_8001B7B0, 0);
                } else {
                    f_SetMagicFlowerModelState(a, 1, 0x12);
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
        spawn:
            *(s16 *)(a + 0x80) = 0xF0;
            *(s16 *)(a + 0x82) = 0x1E0;
            e = (u8 *)f_AllocateActor(a, 1, 3, 0x10);
            if (e != NULL) {
                e->callback = f_UpdateCircusPropActor;
                e->subtype = 5;
                e->x = *(s16 *)(a + 0x2E);
                e->y = *(s16 *)(a + 0x32);
                e->z = *(s16 *)(a + 0x36);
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
            case 0:
                if (a[0x2B] == 1) {
                    *(s16 *)(a + 0x40) = 0x1E;
                    a[6]++;
                    if (a[0x5E] == 0) {
                        f_QueueResourceMessage(0x62, 0x41);
                    } else {
                        f_QueueResourceMessage(0x61, 0x41);
                    }
                }
                break;
            case 1:
                if (--*(s16 *)(a + 0x40) == 0) {
                    a[0] = 2;
                    a[6]++;
                    f_EndScriptedInteractionAudio();
                }
                break;
            }
            f_UpdateMagicFlowerWateringSequence(a, 0x12);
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

void f_SpawnCircusPropKind5(Actor *a0)
{
    Actor *r = f_AllocateActor(a0, 1, 3, 0x10);

    if (r) {
        r->callback = f_UpdateCircusPropActor;
        r->subtype = 5;
        r->x = a0->x;
        r->y = a0->y;
        r->z = a0->z;
    }
}

/* Places the linked actor's first endpoint at an offset from the well-lid model part, copies it to the second
 * endpoint, then computes per-axis deltas toward the Paon-linked model part over 0x14 ticks. The parent
 * applies the deltas in special phase 1 before advancing PaonCutscene from 0x0F to 0x10. */
void f_InitializeWellLidActorHandoffTrajectory(Actor *actor)
{
    u8 *d = (u8 *)AS_S32(actor->unk14) + 0x60;
    u8 *o = (u8 *)AS_S32(actor->linked);
    u8 *q;
    s32 x0, x1, x2;

    U16_AT(d, 4) = U16_AT(actor->parts[0], 0x2C) + ((S16_AT(actor->parts[0], 0x1A) * -0xA0) >> 12);
    U16_AT(d, 6) = U16_AT(actor->parts[0], 0x30) + ((S16_AT(actor->parts[0], 0x20) * -0xA0) >> 12);
    U16_AT(d, 8) = U16_AT(actor->parts[0], 0x34) + ((S16_AT(actor->parts[0], 0x26) * -0xA0) >> 12);
    U16_AT(d, 0xC) = U16_AT(d, 4);
    U16_AT(d, 0xE) = U16_AT(d, 6);
    U16_AT(d, 0x10) = U16_AT(d, 8);
    q = *(u8 **)(o + 0xC0);
    x0 = (((S16_AT(q, 0x18) * -0xA0) >> 12) + S32_AT(q, 0x2C) - S16_AT(d, 0xC)) / 20;
    x1 = (((S16_AT(q, 0x1E) * -0xA0) >> 12) + S32_AT(q, 0x30) - (S16_AT(d, 0xE) + 0xC8)) / 20;
    x2 = (((S16_AT(q, 0x24) * -0xA0) >> 12) + S32_AT(q, 0x34) - S16_AT(d, 0x10)) / 20;
    actor->timer = 0x14;
    actor->unk4E = x0;
    actor->unk50 = x1;
    actor->unk52 = x2;
}

/* Recomputes the linked actor's two endpoint positions from the current well-lid and Paon-linked model parts.
 * The parent calls this each tick in special phases 2 through 4. */
void f_SyncWellLidActorHandoffEndpoints(Actor *actor) {
    void *temp_a0;
    void *temp_a0_2;
    void *temp_a0_3;
    void *temp_a0_4;
    void *temp_a1;
    void *temp_a1_2;
    void *temp_a2;
    void *temp_a3;

    temp_a1 = actor->parts[0];
    temp_a3 = actor->linked;
    temp_a2 = AS_S32(actor->unk14) + 0x60;
    S16_AT(temp_a2, 4) = (s16) (U16_AT(temp_a1, 0x2C) + ((s32) -(S16_AT(temp_a1, 0x1A) * 0xA0) >> 0xC));
    temp_a1_2 = actor->parts[0];
    S16_AT(temp_a2, 6) = (s16) (U16_AT(temp_a1_2, 0x30) + ((s32) -(S16_AT(temp_a1_2, 0x20) * 0xA0) >> 0xC));
    temp_a0 = actor->parts[0];
    S16_AT(temp_a2, 8) = (s16) (U16_AT(temp_a0, 0x34) + ((s32) -(S16_AT(temp_a0, 0x26) * 0xA0) >> 0xC));
    temp_a0_2 = VOIDP_AT(temp_a3, 0xC0);
    S16_AT(temp_a2, 0xC) = (s16) (U16_AT(temp_a0_2, 0x2C) + ((s32) -(S16_AT(temp_a0_2, 0x18) * 0xA0) >> 0xC));
    temp_a0_3 = VOIDP_AT(temp_a3, 0xC0);
    S16_AT(temp_a2, 0xE) = (s16) ((U16_AT(temp_a0_3, 0x30) + ((s32) -(S16_AT(temp_a0_3, 0x1E) * 0xA0) >> 0xC)) - 0xC8);
    temp_a0_4 = VOIDP_AT(temp_a3, 0xC0);
    S16_AT(temp_a2, 0x10) = (s16) (U16_AT(temp_a0_4, 0x34) + ((s32) -(S16_AT(temp_a0_4, 0x24) * 0xA0) >> 0xC));
}

extern u8 g_EventLiftTheLidOnTheWell;
static inline s32 StepC5FC(Actor *actor, u8 *v)
{
    actor->timer--;
    if (actor->timer == 0) {
        return 1;
    }
    S16_AT(v, 0xC) += actor->unk4E;
    S16_AT(v, 0xE) += actor->unk50;
    S16_AT(v, 0x10) += actor->unk52;
    return 0;
}
/* Lifecycle and presentation controller for the Circus well lid, including the lift interaction and its later
 * Paon-linked scripted motion.\n\nEvent ownership atlas: starts 0x27 Lift the Lid on the Well!. */
void f_UpdateCircusWellLidActor(Actor *actor)
{
    Actor *b;

    switch (actor->state) {
    case 0:
        if (f_InitializeSinglePartActorModel(actor, 0xC, 0x36) != 0) {
            break;
        }
        /* by the event: not started, started, or done (no lid) */
        if (g_EventLiftTheLidOnTheWell != 0) {
            if (g_EventLiftTheLidOnTheWell != 0xFF) {
                actor->step = 0;
                actor->subState = 0xA;
            } else {
                actor->state = 3;
                break;
            }
        } else {
            actor->radius = 0xF0;
            actor->width = 0x1E0;
            actor->heightOffset = 0x64;
            actor->flags = 1;
            actor->height = 0xC8;
            actor->hitAngle = 0;
        }
        actor->state++;
        break;
    case 1:
        f_TestAndQueueActorForRender(actor);
        switch (actor->subState) {
        case 0: /* Tomba touches it: the event starts */
            if (actor->hitAngle != 0) {
                actor->hitAngle = 0;
                actor->flags = 2;
                f_StartTombaScriptedAnimation(g_Tomba, 0xC1, 4);
                actor->timer = 0;
                f_StartEvent(0x27);
                actor->subState++;
            } else if (g_EventLiftTheLidOnTheWell != 0) {
                actor->flags = 2;
                actor->step = 0;
                actor->subState = 0xA;
            }
            break;
        case 1: /* wait for its message */
            if (f_IsEventPresentationComplete() == 0) {
                actor->timer++;
                if (actor->timer < 0xC8) {
                    break;
                }
            }
            f_EndScriptedInteractionAudio();
            actor->step = 0;
            actor->subState = 0xA;
            break;
        case 10: /* the scene: step 0xF calls the paon */
            switch (actor->step) {
            case 0:
                if (D_800BFA2C == 0xF) {
                    AS_PTR(actor->linked) = D_800BF860_u8Ptr;
                    b = f_SpawnWellLidLinkedActor(actor);
                    actor->unk14 = b;
                    if (actor->linked != NULL && b != NULL) {
                        b->unk60 = 1;
                        ((void (*)())f_InitializeWellLidActorHandoffTrajectory)(actor, b);
                        actor->step++;
                    }
                }
                break;
            case 1: /* it goes to its beak */
                if (StepC5FC(actor, actor->unk14 + 0x60)) {
                    D_800BFA2C = 0x10;
                    actor->step++;
                }
                break;
            case 2: /* It is held until step 0x12, then it is thrown. */
                f_SyncWellLidActorHandoffEndpoints(actor);
                if (D_800BFA2C == 0x12) {
                    f_PlaySoundEffect(0x8C, 3, 0);
                    f_PlaySoundEffect(0x84, 8, 0);
                    actor->rotY = 0xC00;
                    actor->rotZ = 0x1000;
                    actor->velY = -0x2800;
                    actor->unk50 = 0x280;
                    actor->step++;
                }
                break;
            case 3: /* up and down, turning */
                f_SyncWellLidActorHandoffEndpoints(actor);
                actor->z -= 0x10;
                if (actor->z < 0x37DC) {
                    actor->z = 0x37DC;
                }
                actor->rotZ -= 0x20;
                if (actor->rotZ < 0xC00) {
                    actor->rotZ = 0xC00;
                }
                actor->velY += actor->unk50;
                if (actor->velY >= 0x3800) {
                    actor->velY = 0x3800;
                }
                POS_Y(actor) += actor->velY << 8;
                /* bounces on the edge */
                if (actor->y >= -0xAEF && actor->velY > 0) {
                    actor->timer = 0;
                    f_PlaySoundEffect(0x84, 8, 0);
                    actor->velY = -0x1800;
                    actor->rotZ = 0xC00;
                    actor->y = -0xAF0;
                    actor->z = 0x37DC;
                    actor->step++;
                }
                break;
            case 4: /* and falls into the well */
                f_SyncWellLidActorHandoffEndpoints(actor);
                actor->rotY += 8;
                S16_AT(actor->parts[0], 0xA) += 0x40;
                actor->x += 0x10;
                actor->velY += actor->unk50;
                if (actor->velY >= 0x3800) {
                    actor->velY = 0x3800;
                }
                POS_Y(actor) += actor->velY << 8;
                if (actor->timer < 0xF) {
                    actor->timer++;
                    if (actor->timer == 0xF) {
                        f_PlaySoundEffect(0x84, 8, 0);
                    }
                }
                if (actor->y >= -0x7CF) {
                    b = actor->unk14;
                    b->state = 3;
                    actor->state = 3;
                }
                break;
            }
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

typedef struct { u16 v[4]; s16 e; } T5;
extern T5 D_80133240[];
/* Updates the two-part Circus seesaw, including impact wobble and the bridge/gear progress handoff from state
 * five to six. */
void f_UpdateCircusSeesawActor(u8 *a)
{
    s32 i;
    u16 *t;
    u8 *q;
    u8 *g;
    u8 *o;
    u8 k;
    u8 st;
    s32 one;
    u16 v;
    u8 *o_f;

    switch (a[4]) {
    case 0:
        a[8] = a[4] + 2;
        /* no room for its two pieces */
        if (g_FreeModelPartCount < 2) {
            a[4] = 3;
            break;
        }
        a[9] = 2;
        S16_AT(a, 0x80) = 0x50;
        S16_AT(a, 0x82) = 0xA0;
        S16_AT(a, 0x84) = 0x12C;
        a[0] = 1;
        S16_AT(a, 0x86) = 0x258;
        a[0xD] = 0;
        a[0xB] = 0;
        /* the pieces; the board starts down on one side */
        for (i = 0; i < a[8]; i++) {
            PTR_AT(a, 0xC0 + i * 4) = f_AllocateActorModelPart();
            U16_AT(PTR_AT(a, 0xC0 + i * 4), 6) = D_80133240[i].v[0];
            U16_AT(PTR_AT(a, 0xC0 + i * 4), 0) = D_80133240[i].v[1];
            U16_AT(PTR_AT(a, 0xC0 + i * 4), 2) = D_80133240[i].v[2];
            U16_AT(PTR_AT(a, 0xC0 + i * 4), 4) = D_80133240[i].v[3];
            S16_AT(PTR_AT(a, 0xC0 + i * 4), 8) = 0;
            S16_AT(PTR_AT(a, 0xC0 + i * 4), 0xA) = 0;
            S16_AT(PTR_AT(a, 0xC0 + i * 4), 0xC) = 0;
            f_SetActorPartModel(PTR_AT(a, 0xC0 + i * 4), 0xC, D_80133240[i].e);
        }
        S16_AT(PTR_AT(a, 0xC4), 0xC) = -0x100;
        a[0x2B] = 0;
        a[4]++;
        break;
    case 1:
        /* not while the scene of the well goes on */
        if ((s8)g_EventLiftTheLidOnTheWell > 0 && (g_EventLiftTheLidOnTheWell & 2)) {
            a[0] = 3;
            a[0x2B] = 0;
        } else {
            a[0] = 1;
        }
        if (f_TestAndQueueActorForRender(a) != 0) {
            switch (a[5]) {
            case 0: /* at step 5 the second one moves by itself; else it waits for somebody */
                k = a[3];
                do {
                    one = 1;
                } while (0);
                if (k != one || (g = (u8 *)&g_GameState, g[0x166] >= 6)) {
                    a[5] = one;
                } else if (g[0x166] == 5) {
                    g[0x166] = 6;
                    D_800BF860_u8Ptr = a;
                    a[0x2B] = k;
                    a[5] = k;
                }
            case 1: /* Tomba falls on it. */
                if (a[0x2B] != 0) {
                    f_PlaySoundEffect(0x31, 0, 0);
                    a[0] = 3;
                    S16_AT(a, 0x52) = 0x80;
                    a[5] = 2;
                }
                break;
            case 2: /* the board goes over */
                U16_AT(a, 0x52) += 8;
                o = PTR_AT(a, 0xC4);
                U16_AT(o, 0xC) += U16_AT(a, 0x52);
                if (S16_AT(o, 0xC) > 0x100) {
                    S16_AT(a, 0x40) = 8;
                    a[5]++;
                }
                break;
            case 3: /* shakes */
                if (--S16_AT(a, 0x40) == 0) {
                    S16_AT(PTR_AT(a, 0xC4), 0xC) = 0x100;
                    S16_AT(a, 0x52) = 0;
                    a[5]++;
                } else {
                    S16_AT(PTR_AT(a, 0xC4), 0xC) = (rand() & 0x3F) + 0xE0;
                }
                break;
            case 4: /* back */
                U16_AT(a, 0x52) += 8;
                o_f = PTR_AT(a, 0xC4);
                U16_AT(o_f, 0xC) -= U16_AT(a, 0x52);
                if (S16_AT(o_f, 0xC) < -0xFF) {
                    f_PlaySoundEffect(0x18, 0xA, 0);
                    S16_AT(a, 0x40) = 4;
                    a[5]++;
                }
                break;
            case 5: /* shakes, and it is ready again */
                if (--S16_AT(a, 0x40) == 0) {
                    a[0] = 1;
                    S16_AT(PTR_AT(a, 0xC4), 0xC) = -0x100;
                    a[5] = 0;
                } else {
                    S16_AT(PTR_AT(a, 0xC4), 0xC) = (rand() & 0x3F) - 0x120;
                }
                break;
            }
        }
        a[0x2B] = 0;
        if (a[1] != 0) {
            f_UpdateActorUnscaledModelTransforms(a);
        }
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

typedef struct { u8 pad[0xC0]; u8 *parts[4]; } A196;
extern s16 D_80133254[][4];
extern u8 *f_AllocateActorModelPart();
#define PT_de39(a,i) (((A196 *)(a))->parts[i])
/* Allocates the four-part Circus bridge/gear mechanism using models 0x2C-0x2F. Before BridgeAndGearProgress
 * 13 it initializes opposing part rotations and phase 0; at or after 13 all rotations are neutral and the
 * mechanism begins in settled phase 10. */
void f_InitializeCircusBridgeGearMechanism(Actor *actor) {
    s16 i;
    u8 **p;
    u8 **q;
    s32 k;
    actor->partFrame = 4;
    k = 4;
    if (g_FreeModelPartCount < k) {
        actor->state = 3;
        return;
    }
    actor->partCount = k;
    actor->renderMode = k;
    actor->renderKind = 0;
    for (i = 0; i < actor->partFrame; i++) {
        PT_de39((u8 *)actor,i) = f_AllocateActorModelPart();
        S16_AT(PT_de39((u8 *)actor,i), 6) = D_80133254[i][0];
        S16_AT(PT_de39((u8 *)actor,i), 0) = D_80133254[i][1];
        S16_AT(PT_de39((u8 *)actor,i), 2) = D_80133254[i][2];
        S16_AT(PT_de39((u8 *)actor,i), 4) = D_80133254[i][3];
        S16_AT(PT_de39((u8 *)actor,i), 8) = 0;
        S16_AT(PT_de39((u8 *)actor,i), 0xA) = 0;
        S16_AT(PT_de39((u8 *)actor,i), 0xC) = 0;
        PT_de39((u8 *)actor,i)[0x3F] = 0x28;
        f_SetActorPartModel(PT_de39((u8 *)actor,i), 0xC, i + 0x2C);
    }
    if (D_800BF9D6 >= 0xD) {
        actor->behaviour = 1;
        p = actor->parts;
        S16_AT(p[0], 0xC) = 0;
        S16_AT(p[1], 0xC) = 0;
        S16_AT(p[2], 0xC) = 0;
        S16_AT(p[3], 0xC) = 0;
        actor->subState = 0xA;
    } else {
        actor->behaviour = 0;
        q = actor->parts;
        S16_AT(q[0], 0xC) = 0x400;
        S16_AT(q[1], 0xC) = -0x800;
        S16_AT(q[2], 0xC) = 0x800;
        S16_AT(q[3], 0xC) = -0x800;
        actor->subState = 0;
    }
    actor->flags = 1;
    actor->radius = 0xC0;
    actor->width = 0x180;
    actor->heightOffset = 0x4C0;
    actor->height = 0x4C0;
    actor->state++;
}

/* Waits for BridgeAndGearProgress 12, rotates the four mechanism parts through a cosine-driven assembly with
 * repeated sound 0x17, plays completion sound 0x86, jitters for six ticks, then writes progress 13 and
 * settles the actor in phase 10. */
void f_UpdateCircusBridgeGearMechanismHandoff(Actor *actor) {
    s32 v;
    s32 n;
    s32 w;
    s32 **p;
    switch (actor->subState) {
    case 0:
        if (D_800BF9D6 == 0xC) {
            actor->unk60 = 0;
            actor->subState++;
        }
        break;
    case 1:
        actor->unk60 += 8;
        if (actor->unk60 >= 0x400) {
            f_PlaySoundEffect(0x86, 0, 0);
            actor->unk60 = 0x400;
            actor->timer = 0;
            actor->subState++;
        } else if ((g_FrameCounter & 7) == 0) {
            f_PlaySoundEffect(0x17, -0xA, 0);
        }
        v = rcos(actor->unk60) >> 2;
        p = (s32 **)((u8 *)&actor->parts[0]);
        *(s16 *)((u8 *)p[0] + 0xC) = v;
        v <<= 1;
        n = -v;
        *(s16 *)((u8 *)p[1] + 0xC) = n;
        *(s16 *)((u8 *)p[2] + 0xC) = v;
        *(s16 *)((u8 *)p[3] + 0xC) = n;
        break;
    case 2:
        (actor->timer)++;
        if (actor->timer >= 6) {
            actor->behaviour = 1;
            D_800BF9D6 = 0xD;
            actor->unk60 = 0;
            actor->subState = 0xA;
        } else {
            actor->unk60 = rand() & 0x3F;
        }
        w = AS_U16(actor->unk60);
        p = (s32 **)((u8 *)&actor->parts[0]);
        *(s16 *)((u8 *)p[0] + 0xC) = w;
        w <<= 1;
        n = -w;
        *(s16 *)((u8 *)p[1] + 0xC) = n;
        *(s16 *)((u8 *)p[2] + 0xC) = w;
        *(s16 *)((u8 *)p[3] + 0xC) = n;
        break;
    }
    f_TestAndQueueActorForRenderWithXYZOffset(actor, 0, 0, -0x260);
    f_UpdateActorUnscaledModelTransforms(actor);
}

/* Lifecycle wrapper for the four-part Circus bridge/gear mechanism. It initializes the mechanism, runs the
 * stage-12-to-13 handoff, applies a 1000-unit distance visibility class to every part, and destroys the actor
 * in lifecycle state 3. */
void f_UpdateCircusBridgeGearMechanismActor(Actor *actor) {
    s32 i;
    s32 v;
    switch (actor->state) {
    case 0:
        f_InitializeCircusBridgeGearMechanism(actor);
        break;
    case 1:
        f_UpdateCircusBridgeGearMechanismHandoff(actor);
        if (actor->active != 0) {
            if ((u32)f_ApproximateVectorLength2D(g_TombaX_s8Array - actor->x, g_TombaZ_s8Array - actor->z) < 0x3E8) {
                for (i = 0; i < actor->partFrame; i++) {
                    (*(u8 **)((u8 *)actor + 0xC0 + i * 4))[0x3F] = 0x28;
                }
            } else {
                for (v = i = 0; i < actor->partFrame; i++) {
                    (*(u8 **)((u8 *)actor + 0xC0 + i * 4))[0x3F] = v;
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

void f_UpdateContactBoxActor(Actor *actor)
{
    switch (actor->state) {
    case 0:
        actor->radius = 0x10E;
        actor->width = 0x1F4;
        actor->heightOffset = 0x64;
        actor->state = 1;
        actor->flags = 1;
        actor->height = 0xC8;
        break;
    case 1:
        f_TestAndQueueActorForRender(actor);
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

extern u8 g_EventTheEvilEarthPigPlate;
extern u8 g_Tomba_clothes;
void f_UpdateEvilEarthPigPlateActor(Actor *actor)
{
    s16 sp[8];

    switch (actor->state) {
    case 0:
        if (f_InitializeSinglePartActorModel(actor, 0xC, 0x38) == 0) {
            actor->radius = 0x50;
            actor->width = 0xA0;
            actor->heightOffset = 0x140;
            actor->height = 0x140;
            actor->flags = 1;
            actor->hitAngle = 0;
            actor->onGround = 0;
            actor->rotX = 0;
            actor->rotY = 0x638;
            actor->rotZ = 0;
            actor->state++;
        }
        break;
    case 1:
        if (actor->onGround != 0 && g_EventTheEvilEarthPigPlate == 0) {
            f_StartEvent(0x35);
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
            if (g_Tomba_clothes != 0x15) {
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
                f_UpdateEvent(0x35);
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

extern u8 D_80133274[];
extern u8 D_8001B4DC[];
extern u8 D_801332EC[];
extern u8 D_8013339C[];
void f_UpdateTinyMouseActor(Actor *actor)
{
    u8 *g;
    u8 *st;

    switch (actor->state) {
    case 0:
        g = g_FileTable;
        if (f_InitializeMultiPartActorModel(actor, 0xF, *(s32 *)(g + 0x90), D_80133274) != 0) {
            break;
        }
        AS_S32(actor->resource) = *(s32 *)(g + 0x8C);
        f_StartActorSkeletalAnimation(actor, D_8001B4DC, 0);
        actor->scaleX = 0x800;
        actor->scaleY = 0x800;
        actor->scaleZ = 0x800;
        actor->rotY = 0x800;
        actor->flags = 9;
        actor->radius = 0x64;
        actor->width = 0xC8;
        actor->heightOffset = 0x50;
        actor->rotX = 0;
        actor->rotZ = 0;
        actor->height = 0x90;
        actor->hitAngle = 0;
        actor->state++;
        f_SetActorPartModel(actor->parts[11], 0x24, 0x11);
        f_SetActorPartModel(actor->parts[12], 0x24, 0x12);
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
            if (st[0x1DE] == 2 && st[0x1D8] == 2) {
                f_InitializeActorScript(actor, D_8001B4DC, D_801332EC);
                st[0x1DE] = 3;
                actor->step += 2;
            } else {
                f_InitializeActorScript(actor, D_8001B4DC, D_8013339C);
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

extern u8 D_801318E8[];
extern u8 D_801333F0[];
void f_AdvanceActorResponseScript(Actor *a);
void f_UpdateInvisibleTravellerState1_2(Actor *a);
void f_UpdateInvisibleTravellerActor(Actor *actor)
{
    u8 *g;
    u8 *st;

    switch (actor->state) {
    case 0:
        g = g_FileTable;
        AS_S32(actor->resource) = *(s32 *)(g + 0x38);
        st = (u8 *)&g_GameState;
        if (st[0xA3] == 0xFF) {
            if (f_InitializeMultiPartActorModel(actor, 0xF, *(s32 *)(g + 0x64), D_801318E8) != 0) {
                break;
            }
            f_InitializeActorScript(actor, D_8014005C_u8Array, D_801333F0);
            f_SetActorAnimation(actor, 0, 0);
            actor->behaviour = 4;
            actor->renderKind = 0x40;
        } else {
            if (f_InitializeMultiPartActorModel(actor, 0xF, *(s32 *)(g + 0x68), D_801318E8) != 0) {
                break;
            }
            *(s32 *)(actor->parts[2] + 0x40) = 0;
            *(s32 *)(actor->parts[3] + 0x40) = 0;
            *(s32 *)(actor->parts[5] + 0x40) = 0;
            *(s32 *)(actor->parts[6] + 0x40) = 0;
            *(s32 *)(actor->parts[8] + 0x40) = 0;
            *(s32 *)(actor->parts[9] + 0x40) = 0;
            *(s32 *)(actor->parts[12] + 0x40) = 0;
            f_InitializeActorScript(actor, D_8014005C_u8Array, D_801333F0);
            if (st[0xA3] == 0) {
                f_SetActorAnimation(actor, 0, 0);
                actor->behaviour = 0;
            } else {
                f_SetActorAnimation(actor, 0xB, 0);
                actor->behaviour = 1;
            }
        }
        actor->flags = 9;
        actor->radius = 0x8C;
        actor->width = 0x118;
        actor->heightOffset = 0x8C;
        actor->height = 0x118;
        actor->state++;
        break;
    case 1:
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        f_RunActorScriptInterpreter(actor);
        f_AdvanceActorAnimationAndStoreCompletion(actor);
        f_UpdateActorScaledOffsetModelTransforms(actor);
        switch (actor->subState) {
        case 0:
            f_UpdateInvisibleTravellerState1_0(actor);
            break;
        case 1:
            f_AdvanceActorResponseScript(actor);
            break;
        case 2:
            f_UpdateInvisibleTravellerState1_2(actor);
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

extern s16 g_Tomba_appearanceFlags_s16;
extern u8 D_80133418[];
s32 f_CheckItemShownToTraveller(Actor *a);
void f_UpdateInvisibleTravellerState1_0(Actor *actor)
{
    s16 flag = 0;
    u8 *g;
    Actor *p;

    switch (actor->hitAngle) {
    case 2:
        if (g_Tomba_appearanceFlags_s16 & 0x8200) {
            return;
        }
        g = g_SceneState;
        if (g[2] != 1) {
            return;
        }
        if (f_CheckItemShownToTraveller(actor) == 0) {
            return;
        }
        p = f_SpawnAreaLinkedItemPickupActor(actor, g[3]);
        PTR_AT(g, 0x3C) = p;
        if (p != NULL) {
            p->behaviour = 0;
        }
        flag = 1;
    case 3:
        if (flag) {
            f_LoadActorScript(actor, D_80133418);
        } else {
            f_LoadActorScript(actor, D_801333F0);
        }
        actor->scriptStatus = 1;
        actor->subState = 1;
        break;
    }
}

extern void *D_80133610[];
void f_AdvanceActorResponseScript(Actor *actor)
{
    if (actor->scriptFlags == 0xFF) {
        f_LoadActorScript(actor, D_80133610[actor->behaviour]);
        actor->subState = 2;
        actor->scriptStatus = 1;
    }
}

void f_UpdateInvisibleTravellerState1_2(Actor *actor)
{
    if (actor->scriptFlags == 0xFF) {
        switch (actor->behaviour) {
        case 0:
        case 3:
            actor->behaviour++;
            break;
        case 2:
            f_AddItemWithoutMessage(actor->unk60, 1);
            actor->behaviour = 1;
            break;
        }
        actor->subState = 0;
    }
}

extern s32 g_FileTableEntry25;
extern s32 f_InitializeMultiPartActorModel();
s32 f_TravellerBecomesVisibleScriptStep(u8 *a) {
    switch (a[0x78]) {
    case 0:
        S16_AT(a, 0x40) = 0xA;
        f_SpawnFlaggedTransientEffectAtFixedPosition(0x805, a + 0x2C, -0x14);
        a[0x78]++;
    case 1:
        if (--S16_AT(a, 0x40) > 0) {
            break;
        }
        f_ReleaseActorModelParts(a);
        a[0x78]++;
    case 2:
        if (f_InitializeMultiPartActorModel(a, 0xF, g_FileTableEntry25, D_801318E8) == 0) {
            a[0xB] = 0x40;
            return 1;
        }
        break;
    default:
        return 0;
    }
    return 0;
}

extern u8 g_EventInvisibleTraveler;
s32 f_CheckItemShownToTraveller(Actor *actor)
{
    u8 *g;
    if (g_EventInvisibleTraveler == 0xFF) {
        return 0;
    }
    g = g_SceneState;
    actor->unk60 = g[3];
    switch (g[3]) {
    case 0x67:
        actor->behaviour = 3;
        break;
    case 0x59 ... 0x5C:
    case 0x66:
    case 0x68:
        actor->behaviour = 2;
        break;
    default:
        actor->unk60 = -1;
        return 0;
    }
    return 1;
}

s32 f_TravellerItemSoundsScriptStep(u8 *a)
{
    switch (a[0x78]) {
    default:
        return 0;
    case 0:
        *(s16 *)(a + 0x40) = 0x3C;
        *(s16 *)(a + 0x42) = 6;
        a[0x78]++;
        break;
    case 1:
        if (--*(s16 *)(a + 0x42) <= 0) {
            *(s16 *)(a + 0x42) = 6;
            f_PlaySoundEffect(8, 6, -0x1E);
        }
        if (--*(s16 *)(a + 0x40) <= 0) {
            return 1;
        }
        break;
    }
    return 0;
}

extern u8 D_800BFB05;
extern u8 D_80133630[];
extern u8 D_800A3CC0[];
void f_UpdateWheresMySonMotherState1_0(u8 *a) {
    if (a[0x2B] == 3) {
        if (D_800BFB05 != 0) {
            f_LoadActorScript(a, D_80133630);
            if (a[0x5E] != 0) {
                a[0x5E] = 2;
            }
        } else {
            f_LoadActorScript(a, D_800A3CC0);
        }
        D_800BFA2D = 1;
        a[0x70] = 1;
        a[5] = 1;
        return;
    }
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

void f_UpdateWheresMySonMotherActor(Actor *actor) {
    switch (actor->state) {
    case 0:
        f_InitializeWheresMySonMotherActor(actor);
        break;
    case 1:
        f_TestAndQueueActorForRender(actor);
        f_RunActorScriptInterpreter(actor);
        f_AdvanceActorAnimationAndStoreCompletion(actor);
        switch (actor->subState) {
        case 0:
            f_UpdateWheresMySonMotherState1_0(actor);
            break;
        case 1:
            f_AdvanceActorResponseScript3(actor);
            break;
        case 2:
            f_UpdateWheresMySonMotherState1_2(actor);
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

extern u8 D_80131960[];
extern u8 D_800A3CD0[];
void f_InitializeWheresMySonMotherActor(Actor *actor)
{
    u8 *s = g_FileTable;

    AS_S32(actor->resource) = *(s32 *)(s + 0x38);
    if (f_InitializeMultiPartActorModel(actor, 0xF, *(s32 *)(s + 0x6C), D_80131960) == 0) {
        f_InitializeActorScript(actor, D_8014005C_u8Array, D_800A3CD0);
        f_SetActorAnimation(actor, 9, 0);
        actor->behaviour = D_800BFA2D;
        actor->radius = 0x78;
        actor->renderKind = 0x40;
        actor->heightOffset = 0x78;
        actor->flags = 9;
        actor->width = 0xF0;
        actor->rotX = 0;
        actor->rotY = 0;
        actor->rotZ = 0;
        actor->height = 0xD2;
        actor->hitAngle = 0;
        actor->onGround = 0;
        actor->state++;
    }
}

extern void *D_801337B0[];
void f_AdvanceActorResponseScript3(Actor *actor)
{
    if (actor->scriptFlags == 0xFF) {
        f_LoadActorScript(actor, D_801337B0[actor->behaviour]);
        actor->scriptStatus = 1;
        actor->subState = 2;
    }
}

void f_UpdateWheresMySonMotherState1_2(Actor *actor)
{
    if (actor->scriptFlags == 0xFF) {
        switch (actor->behaviour) {
        case 0:
            actor->behaviour++;
            D_800BFA2D = 1;
            break;
        case 2:
            actor->state = 3;
            return;
        }
        actor->subState = 0;
        actor->step = 0;
        actor->timer = 0x1E;
    }
}

s32 f_CheckMotherQuestScriptStep(u8 *a)
{
    if (D_800BFB05 != 0) {
        a[0x5E] = 2;
        return 3;
    }
    return 2;
}

extern u8 D_801337C8[];
extern u8 D_801337F0[];
extern u8 D_801337E0[];
extern u8 D_800BFAEA;
s32 f_UpdateFountainStatueState1_1(Actor *actor)
{
    switch (actor->step) {
    case 0:
        if (actor->hitAngle == 3) {
            actor->step = 1;
            f_BeginScriptedInteractionAudio(1, 3);
            f_InitializeActorScript(actor, D_8014005C_u8Array, D_801337C8);
            actor->scriptStatus = 1;
        }
        break;
    case 1:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            actor->step++;
            f_InitializeActorScript(actor, D_8014005C_u8Array, D_801337F0);
            actor->scriptStatus = 1;
        }
        break;
    case 2:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            if (D_800BFAEA != 0) {
                return 2;
            }
            actor->step++;
            f_InitializeActorScript(actor, D_8014005C_u8Array, D_801337E0);
            actor->scriptStatus = 1;
        }
        break;
    case 3:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            f_EndScriptedInteractionAudio();
            return 1;
        }
        break;
    }
    return 0;
}

extern u8 D_80133850[];
s32 f_UpdateFountainStatueState1_2(Actor *actor)
{
    switch (actor->step) {
    case 0:
        if (actor->hitAngle == 3) {
            actor->step = 1;
            f_BeginScriptedInteractionAudio(1, 3);
            f_InitializeActorScript(actor, D_8014005C_u8Array, D_801337C8);
            actor->scriptStatus = 1;
        }
        break;
    case 1:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            actor->step++;
            f_InitializeActorScript(actor, D_8014005C_u8Array, D_80133850);
            actor->scriptStatus = 1;
        }
        break;
    case 2:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            actor->step++;
            f_InitializeActorScript(actor, D_8014005C_u8Array, D_801337E0);
            actor->scriptStatus = 1;
        }
        break;
    case 3:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            actor->step = 0;
            f_EndScriptedInteractionAudio();
        }
        break;
    }
    return 0;
}

extern u8 D_800BFA37;
extern u8 D_80133860[];
extern u8 D_80133868[];
extern u8 D_801338A8[];
extern u8 D_801338B0[];
extern u8 D_801338B8[];
extern u8 D_801338C0[];
extern u8 D_801338C8[];
extern u8 D_801338D0[];
s32 f_UpdateFountainStatueState1_3(Actor *actor)
{
    u8 *g;

    switch (actor->step) {
    case 0:
        if (actor->hitAngle == 3) {
            actor->step++;
            f_BeginScriptedInteractionAudio(1, 3);
            f_InitializeActorScript(actor, D_8014005C_u8Array, D_801337C8);
            actor->scriptStatus = 1;
        }
        break;
    case 1:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            actor->step++;
            f_InitializeActorScript(actor, D_8014005C_u8Array, D_80133860);
            actor->scriptStatus = 1;
        }
        break;
    case 2:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            g = (u8 *)&g_GameState;
            if (g[0x27A] != 0) {
                actor->step++;
                f_InitializeActorScript(actor, D_8014005C_u8Array, D_80133868);
            } else {
                actor->step += 2;
                if (g[0x1C7] == 5) {
                    f_InitializeActorScript(actor, D_8014005C_u8Array, D_801337E0);
                } else {
                    f_InitializeActorScript(actor, D_8014005C_u8Array, D_801338D0);
                }
            }
            actor->scriptStatus = 1;
        }
        break;
    case 3:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            if (D_800BFA37 == 1) {
                f_InitializeActorScript(actor, D_8014005C_u8Array, D_801338A8);
            } else if (D_800BFA37 == 2) {
                f_InitializeActorScript(actor, D_8014005C_u8Array, D_801338B0);
            } else if (D_800BFA37 == 3) {
                f_InitializeActorScript(actor, D_8014005C_u8Array, D_801338B8);
            } else if (D_800BFA37 == 4) {
                f_InitializeActorScript(actor, D_8014005C_u8Array, D_801338C0);
            } else if (D_800BFA37 == 5) {
                f_InitializeActorScript(actor, D_8014005C_u8Array, D_801338C8);
            }
            actor->scriptStatus = 1;
            actor->step--;
        }
        break;
    case 4:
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

s32 f_UpdateFountainStatueState1_4(Actor *actor) {
    s32 s = actor->step;
    switch (s) {
    case 0:
        if (actor->hitAngle == 3) {
            actor->step = 1;
            f_BeginScriptedInteractionAudio(1, 3);
            f_InitializeActorScript(actor, D_8014005C_u8Array, D_801337C8);
            actor->scriptStatus = 1;
            actor->timer = 0;
        }
        break;
    case 1:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            u8 *g = (u8 *)&g_GameState;
            s32 n;
            actor->timer++;
            n = actor->timer;
            if (g[0x1C7] < n) {
                actor->step++;
                if (g[0x1C7] == 5) {
                    f_InitializeActorScript(actor, D_8014005C_u8Array, D_801337E0);
                } else {
                    f_InitializeActorScript(actor, D_8014005C_u8Array, D_801338D0);
                }
            } else if (n == 1) {
                f_InitializeActorScript(actor, D_8014005C_u8Array, D_801338A8);
            } else if (n == 2) {
                f_InitializeActorScript(actor, D_8014005C_u8Array, D_801338B0);
            } else if (n == 3) {
                f_InitializeActorScript(actor, D_8014005C_u8Array, D_801338B8);
            } else if (n == 4) {
                f_InitializeActorScript(actor, D_8014005C_u8Array, D_801338C0);
            } else if (n == 5) {
                f_InitializeActorScript(actor, D_8014005C_u8Array, D_801338C8);
            }
            actor->scriptStatus = 1;
        }
        break;
    case 2:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            actor->step = 0;
            f_EndScriptedInteractionAudio();
        }
        break;
    }
    return 0;
}

extern u8 D_801315A0[];
extern u8 D_800BFA13;
void f_UpdateFountainStatueActor(Actor *actor)
{
    u8 *g;
    u8 *st;
    s32 r;
    s32 k;

    switch (actor->state) {
    case 0:
        g = g_FileTable;
        if (f_InitializeMultiPartActorModel(actor, 0xF, *(s32 *)(g + 0x50), D_801315A0) != 0) {
            break;
        }
        AS_S32(actor->resource) = *(s32 *)(g + 0x38);
        actor->flags = 9;
        actor->radius = 0x8C;
        actor->width = 0x118;
        actor->heightOffset = 0x88;
        actor->height = 0x220;
        actor->unkBF = 0;
        actor->state++;
        actor->renderKind = (actor->renderKind & 0xC0) | 0x40;
        st = (u8 *)&g_GameState;
        if ((st[0x1A3] & 0x1F) != 0x1F) {
            actor->subState = 0;
            f_SetActorPartModel(actor->parts[0], 0x14, 0xF);
            actor->partFrame = 1;
            actor->flags = 2;
            break;
        }
        if (st[0xC4] != 0xFF) {
            actor->subState = 1;
        } else {
            if (st[0x27A] != 0) {
                actor->subState = 3;
            } else if (st[0x1C7] != 0) {
                actor->subState = 4;
            } else {
                actor->subState = 2;
            }
        }
        f_StartActorSkeletalAnimation(actor, D_8014005C_u8Array, 0x38);
        break;
    case 1:
        switch (actor->subState) {
        case 0:
            if ((D_800BFA13 & 0x1F) == 0x1F) {
                actor->subState++;
                f_SetActorPartModel(actor->parts[0], 0x14, 0);
                f_StartActorSkeletalAnimation(actor, D_8014005C_u8Array, 0x38);
                actor->flags = 9;
            }
            break;
        case 1:
            r = f_UpdateFountainStatueState1_1(actor);
            if (r == 1) {
                actor->subState = 2;
                actor->step = 0;
            } else if (r == 2) {
                actor->subState = 3;
                actor->step = 1;
            }
            break;
        case 2:
            f_UpdateFountainStatueState1_2(actor);
            break;
        case 3:
            if (f_UpdateFountainStatueState1_3(actor) != 0) {
                actor->subState++;
            }
            break;
        case 4:
            f_UpdateFountainStatueState1_4(actor);
            break;
        }
        if (f_TestAndQueueActorForRender(actor) != 0) {
            if (actor->subState != 0) {
                f_AdvanceActorAnimationAndStoreCompletion(actor);
            }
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

extern s32 f_SpawnTransientEffectAtFixedPosition();
s32 f_FountainDustScriptStep(u8 *a)
{
    s16 v[6];

    f_PlaySoundEffect(7, 0, 0);
    v[1] = *(u16 *)(a + 0x2E) + 0x32;
    v[3] = *(u16 *)(a + 0x32) + 0x96;
    v[5] = *(u16 *)(a + 0x36);
    f_SpawnTransientEffectAtFixedPosition(8, v, -0x20);
    v[3] = *(u16 *)(a + 0x32) + 0xFA;
    f_SpawnTransientEffectAtFixedPosition(8, v, -0x20);
    v[5] = *(u16 *)(a + 0x36) - 0x64;
    f_SpawnTransientEffectAtFixedPosition(8, v, -0x20);
    v[5] = *(u16 *)(a + 0x36) + 0x64;
    f_SpawnTransientEffectAtFixedPosition(8, v, -0x20);
    return 1;
}

s32 f_TombaThrowsIntoFountainScriptStep(u8 *p)
{
    Tomba *tomba = g_Tomba;

    switch (p[0x78]) {
    case 0:
        p[0x78] = 1;
        g_TombaCutsceneControl = 0;
        tomba->subState = 0x29;
        tomba->step = 0;
        goto end;
    case 1:
        if (g_TombaCutsceneControl) {
            return 1;
        }
    end:
    default:
        return 0;
    }
}

s32 f_TakeFountainItemScriptStep(Actor *actor) {
    f_SpawnFountainItemProp(actor);
    f_RemoveItemWithMessage(0x36, 1);
    g_GameState.pad1[0x1C6] += 1;
    return 1;
}

s32 f_SetFountainBusyScriptStep(void *arg0) {
    S8_AT(arg0, 0xBF) = 1;
    return 1;
}

s32 f_IsFountainIdleScriptStep(void *arg0) {
    return U8_AT(arg0, 0xBF) == 0;
}

extern s32 g_FileTableEntry22;
extern s32 g_FileTableEntry23;
extern u8 D_80131618[];
extern u8 D_80131708[];
extern u8 D_80131690[];
extern u8 D_80131780[];
s32 f_LoadCircusNpcModel(Actor *actor)
{
    s32 k;


    k = 0xF;
    if (actor->subtype & 0x20) {
        k = 0x10;
    }
    if (!(g_PurifiedAreas & 0x80)) {
        if (!(actor->subtype & 0x40)) {
            if (f_InitializeMultiPartActorModel(actor, k, g_FileTableEntry22, D_80131618) == 0) {
                goto ret1;
            }
            return 0;
        } else {
            if (f_InitializeMultiPartActorModel(actor, k, g_FileTableEntry23, D_80131708) == 0) {
                goto ret1;
            }
            return 0;
        }
    } else if (!(actor->subtype & 0x40)) {
        if (f_InitializeMultiPartActorModel(actor, k, g_FileTableEntry22, D_80131690) == 0) {
            goto ret1;
        }
        return 0;
    }
    if (f_InitializeMultiPartActorModel(actor, k, g_FileTableEntry23, D_80131780) != 0) {
        return 0;
    }
ret1:
    return 1;
}

extern u8 D_80133900[];
s32 f_CompleteUseTheSeesawEventIfResolved(void);
s32 f_UpdateCircusNpcTalk(u8 *a) {
    u8 *t;

    a[1] = 1;
    f_QueueClass2Or9ActorForRender(a);
    switch (a[6]) {
    case 0:
        a[0] = 3;
        a[0x47] = *(u16 *)(a + 0x56) >> 4;
        f_LoadActorScript(a, D_800A3D18_u8Array);
        a[0x70] = 2;
        a[6]++;
        break;
    case 1:
        if (a[0x70] == 0xFF) {
            if (f_CompleteUseTheSeesawEventIfResolved() == 0) {
                f_LoadActorScript(a, &D_80133900);
            } else {
                t = *(u8 **)(a + 0x14);
                f_LoadActorScript(a, *(void **)(t + 0xC));
                a[0x7A] = t[0x10];
            }
            a[0x70] = 2;
            a[6]++;
        }
        break;
    case 2:
        if (a[0x70] == 0xFF) {
            a[6]++;
        }
        break;
    case 3:
        if (f_StepActorYawTowardAngle(a, a[0x47] << 4, 0x100) != 0) {
            f_RestorePreviousCameraMode();
            f_EndScriptedInteractionAudio();
            *(s16 *)(a + 0x40) = 0x14;
            a[6]++;
        }
        break;
    case 4:
        if (--*(s16 *)(a + 0x40) <= 0) {
            a[0] = 9;
            return 1;
        }
        break;
    }
    f_RunActorScriptInterpreter(a);
    f_AdvanceActorAnimationAndStoreCompletion(a);
    return 0;
}

/* Runs randomized movement within the X/Z bounds referenced by actor field +0x14. It chooses a facing
 * direction, advances until a collision or boundary, and alternates moving and waiting animation phases.
 * Called by multiple Circus actors, including the clown's later mode. */
void f_UpdateCircusNpcBoundedWander(u8 *a) {
    /* t = its limits: the middle at t + 4 and t + 8, the size at t + 0x12; a[0x5F] bits 0-1 = it can move in
     * X, in Z */
    u8 *t = *(u8 **)(a + 0x14);
    s32 r;
    s32 s;
    s16 k;
    s16 spd;
    s32 d;
    s32 v;
    u8 q;

    switch (a[6]) {
    case 0: /* one time in four it moves, for some frames */
        r = rand() & 0x7F;
        S16_AT(a, 0x40) = (rand() & 0x1F) + 0x10;
        if (r & 0x60) {
            a[6] = 3;
            break;
        }
        s = 0;
        spd = S16_AT(t, 0x12);
        k = (spd * 9) / 10;
        /* near the edge in X? */
        if (a[0x5F] & 1) {
            u16 tx = U16_AT(t, 4);
            s16 lim = k;
            s16 ax;

            if (k == 0) {
                lim = spd;
            }
            ax = S16_AT(a, 0x2E);
            if (lim < abs((s16)tx - ax)) {
                if (k == 0) {
                    if ((s16)tx < ax) {
                        S16_AT(a, 0x2E) = tx + spd;
                    } else {
                        S16_AT(a, 0x2E) = tx - spd;
                    }
                }
                v = 1;
            } else {
                v = 0;
            }
            s |= v;
        }
        /* and in Z? */
        if (a[0x5F] & 2) {
            u16 tz = U16_AT(t, 8);
            s16 lim = k;
            s16 az;

            if (k == 0) {
                lim = S16_AT(t, 0x12);
            }
            az = S16_AT(a, 0x36);
            if (lim < abs((s16)tz - az)) {
                if (k == 0) {
                    if ((s16)tz < az) {
                        S16_AT(a, 0x36) = tz + U16_AT(t, 0x12);
                    } else {
                        S16_AT(a, 0x36) = tz - U16_AT(t, 0x12);
                    }
                }
                v = 1;
            } else {
                v = 0;
            }
            s |= v;
        }
        /* no: any direction, or along the only one it has */
        if (s == 0) {
            if ((a[0x5F] & 0xF) == 3) {
                a[0x47] = r;
            } else {
                S16_AT(a, 0x40) = S16_AT(a, 0x40) * 2;
                {
                    s32 x = (U16_AT(a, 0x42) & 1) << 4;
                    a[0x47] = x;
                    if (a[0x5F] & 2) {
                        a[0x47] = x + 8;
                    }
                }
            }
        } else {
            /* yes: to the middle */
            d = (ratan2(S16_AT(a, 0x36) - S16_AT(t, 8), S16_AT(t, 4) - S16_AT(a, 0x2E)) & 0xFFF) / 128;
            a[0x47] = d;
            if ((a[0x5F] & 0xF) != 3) {
                S16_AT(a, 0x42) = ((u32)d >> 4) & 1;
            }
        }
        a[6]++;
        break;
    case 1: /* turn, then walk */
        if (f_StepActorYawTowardAngle(a, a[0x47] << 7, 0x100) != 0) {
            {
                s32 n;
                /* the animation of walking, by the one it rests with */
                switch (a[0x7B]) {
                case 23:
                    n = 0x18;
                    break;
                case 50:
                    n = 0x33;
                    break;
                case 34:
                    n = 0x23;
                    break;
                case 1: case 10: case 20: case 30: case 40:
                default:
                    n = 4;
                    break;
                }
                f_SetActorAnimationIfChanged(a, n, 8);
            }
            S16_AT(a, 0x44) = 0xC00;
            a[6]++;
        }
        break;
    case 2: /* walking, with steps */
        if (U16_AT(*(u8 **)(a + 0x38), 4) == 0) {
            a[0x5F] &= 0x7F;
        } else if (!(a[0x5F] & 0x80)) {
            f_PlaySoundEffect(0, 0, 0);
            a[0x5F] |= 0x80;
        }
        if (--S16_AT(a, 0x40) <= 0) {
            f_SetActorAnimationIfChanged(a, a[0x7B], 8);
            S16_AT(a, 0x40) = rand() & 0x1F;
            a[6] = 3;
        }
        s = f_MoveCircusActorForwardAndTestCollision(a, 1);
        /* keep it inside */
        if (a[0x5F] & 1) {
            if (S16_AT(t, 0x12) < __builtin_abs(S16_AT(t, 4) - S16_AT(a, 0x2E))) {
                if (S16_AT(t, 4) < S16_AT(a, 0x2E)) {
                    S16_AT(a, 0x2E) = U16_AT(t, 4) + U16_AT(t, 0x12);
                } else {
                    S16_AT(a, 0x2E) = U16_AT(t, 4) - U16_AT(t, 0x12);
                }
                v = 1;
            } else {
                v = 0;
            }
            s |= v << 1;
        }
        if (a[0x5F] & 2) {
            if (S16_AT(t, 0x12) < __builtin_abs(S16_AT(t, 8) - S16_AT(a, 0x36))) {
                if (S16_AT(t, 8) < S16_AT(a, 0x36)) {
                    S16_AT(a, 0x36) = U16_AT(t, 8) + U16_AT(t, 0x12);
                } else {
                    S16_AT(a, 0x36) = U16_AT(t, 8) - U16_AT(t, 0x12);
                }
                v = 1;
            } else {
                v = 0;
            }
            s |= v << 2;
        }
        f_TestCircusActorGroundContact(a);
        /* wait after any stop */
        if (s != 0) {
            f_SetActorAnimationIfChanged(a, a[0x7B], 8);
            S16_AT(a, 0x40) = rand() & 0x3F;
            a[6] = 3;
        }
        break;
    case 3:
        if (--S16_AT(a, 0x40) <= 0) {
            a[6] = 0;
        }
        break;
    }
}

void f_UpdateStandingCircusNpc(Actor *actor) {
    u8 *g;

    switch (actor->subState) {
    case 0:
        if (actor->unkBF == 0xFF) {
            actor->subState = 1;
        }
        g = g_SceneState;
        if (g[0xE] != 0 && g[0xF] == actor->unkBF) {
            f_SnapCircusActorToGround(actor);
            actor->subState++;
        }
        break;
    case 1:
        if (actor->unkBF != 0xFF) {
            g = g_SceneState;
            if (g[0xE] == 0 || g[0xF] != actor->unkBF) {
                break;
            }
        }
        if (f_TestAndQueueActorForRender(actor) != 0) {
            f_AdvanceActorSkeletalAnimation(actor);
            if (g_ScriptedInteractionMode == 0 && actor->hitAngle == 3) {
                f_BeginCircusInteractionForResolvedState(1);
                actor->step = 0;
                actor->subState++;
            }
        }
        break;
    case 2:
        if (f_UpdateCircusNpcTalk(actor) != 0) {
            actor->subState = 1;
        }
        break;
    }
}

void f_UpdateWanderingCircusNpc(Actor *actor) {
    s32 one = 1;
    u8 *g;
    switch (actor->subState) {
    case 0:
        if (actor->unkBF == 0xFF) {
            actor->subState = one;
        }
        g = g_SceneState;
        if (g[0xE] != 0 && g[0xF] == actor->unkBF) {
            f_SnapCircusActorToGround(actor);
            actor->subState++;
        }
        break;
    case 1:
        if (actor->unkBF != 0xFF) {
            g = g_SceneState;
            if (g[0xE] == 0) {
                break;
            }
            if (g[0xF] != actor->unkBF) {
                break;
            }
        }
        if (f_TestAndQueueActorForRender(actor) != 0) {
            f_AdvanceActorSkeletalAnimation(actor);
            if (g_ScriptedInteractionMode == 0) {
                if (!(actor->hitAngle & 2)) {
                    actor->flags = 3;
                    actor->step = 0;
                    actor->subState = 3;
                }
                if (actor->hitAngle == 3) {
                    f_BeginCircusInteractionForResolvedState(1);
                    actor->step = 0;
                    actor->subState = 2;
                }
            }
        }
        break;
    case 2:
        if (f_UpdateCircusNpcTalk(actor) != 0) {
            actor->subState = one;
        }
        break;
    case 3:
        if (actor->unkBF != 0xFF) {
            g = g_SceneState;
            if (g[0xE] == 0) {
                break;
            }
            if (g[0xF] != actor->unkBF) {
                break;
            }
        }
        if (f_TestAndQueueActorForRender(actor) != 0) {
            f_AdvanceActorSkeletalAnimation(actor);
            if ((actor->hitAngle & 2) || g_ScriptedInteractionMode != 0) {
                actor->flags = 9;
                f_SetActorAnimationIfChanged(actor, actor->restAnimation, 8);
                actor->subState = one;
            } else {
                f_UpdateCircusNpcBoundedWander(actor);
            }
        }
        break;
    }
}

/* tools/dispatch.py draft of f_UpdateCircusNpcActor (a07, 0x244 bytes): 2 inlined bodies
 * register maps (body -> here): 
 *   f_InitializeCircusNpcBounds_inl (a07:f_InitializeCircusNpcBounds, cover 1.00, regs 0.98): a0->s0, a1->a0
 *   f_ShowOrFreeCircusNpcModel_inl (a07:f_ShowOrFreeCircusNpcModel, cover 1.00, regs 1.00): same registers
 * notes:
 *   f_InitializeCircusNpcBounds_inl: the copy at 8011FA38 branches out to .L8011FC38 .L8011FB30: a value-returning helper used in a condition (beqz on its result stands in for each exit; check which result goes where)
 *   f_InitializeCircusNpcBounds_inl: code inside the copy is also reached from outside (.L8011FA44 8011FA44, .L8011FA5C 8011FA5C: a tail gcc cross-jumped, or a case entering it): that path is missing from the draft; write it out in full (gcc merges the identical tails again), from tools/decomp.py's draft
 *   f_InitializeCircusNpcBounds_inl: replaces 8011FA3C-8011FAF4
 *   f_ShowOrFreeCircusNpcModel_inl: the copy at 8011FB98 branches out to .L8011FC18 .L8011FC0C: a value-returning helper used in a condition (beqz on its result stands in for each exit; check which result goes where)
 *   f_ShowOrFreeCircusNpcModel_inl: replaces 8011FB98-8011FBF8
 * next: fix the draft's types and the helper calls' arguments, then
 *   python3 -I tools/ccheck.py THIS.c --prog a07 --func f_UpdateCircusNpcActor --sbs
 *   python3 -I tools/install_c.py THIS.c --prog a07 */

extern void *g_CircusNpcUpdateByType[];
extern u8 D_800BF9D9;
/* f_InitializeCircusNpcBounds, inlined */
static inline void f_InitializeCircusNpcBounds_inl(u8 *a)
{
    s32 k = 0x80;
    s32 t = g_FileTableEntry14;

    *(s16 *)(a + 0x58) = 0;
    *(s16 *)(a + 0x54) = 0;
    a[0xB] = k;
    a[0] = 9;
    *(s32 *)(a + 0x3C) = t;
    if (!(g_PurifiedAreas & k)) {
        *(s16 *)(a + 0x80) = 0xC0;
        *(s16 *)(a + 0x82) = 0x180;
        *(s16 *)(a + 0x84) = 0xE0;
        *(s16 *)(a + 0x86) = 0x16C;
    } else {
        *(s16 *)(a + 0x82) = 0x100;
        *(s16 *)(a + 0x84) = 0xA0;
        *(s16 *)(a + 0x80) = k;
        *(s16 *)(a + 0x86) = 0x145;
        if (a[3] & 0x40) {
            *(s16 *)(a + 0x86) = 0x140;
        }
    }
    a[0x2B] = 0;
    a[0x29] = 0;
    a[0x5E] = 0;
}
/* f_ShowOrFreeCircusNpcModel, inlined */
static inline void f_ShowOrFreeCircusNpcModel_inl(void *arg0) {
    u8 temp_v1;

    temp_v1 = U8_AT(arg0, 0x5E);
    switch (temp_v1) {                               
    case 0:
        if ((U8_AT(arg0, 1) != 0) && (f_LoadCircusNpcModel(arg0) != 0)) {
            U8_AT(arg0, 0x5E) = 1U;
            return;
        }
        return;
    case 1:
        if (U8_AT(arg0, 1) == 0) {
            f_ReleaseActorModelParts(arg0);
            U8_AT(arg0, 0x5E) = 0U;
        }
        break;
    }
}
/* Generic Circus NPC lifecycle and model-part dispatcher. Actors with reward_type bit 0x80 initialize
 * directly from their linked script data; other actors use reward_type bits 0-4 to select one of eight
 * callbacks from g_CircusNpcUpdateByType. It also streams model parts by visibility and destroys actors when
 * CircusUnknown reaches state 2. */
void f_UpdateCircusNpcActor(u8 *a)
{
    void *f;

    switch (a[4]) {
    case 0:
        f_InitializeCircusNpcBounds_inl(a);
        if (!(a[3] & 0x80)) {
            f_LoadCircusNpcModel(a);
            f = g_CircusNpcUpdateByType[a[3] & 0x1F];
            *(void **)(a + 0x1C) = f;
            if (f == NULL) {
                f_DestroyActor(a);
                break;
            }
            *(s16 *)(a + 0x56) = 0;
        } else {
            f_InitializeActorScript(a, D_8014005C_u8Array, *(s32 *)(*(u8 **)(a + 0x14) + 0xC));
            f_SetActorAnimation(a, a[0x7B], 0);
            a[4]++;
        }
        break;
    case 1:
        if (!(a[0x5F] & 0xF)) {
            f_UpdateStandingCircusNpc(a);
        } else {
            f_UpdateWanderingCircusNpc(a);
        }
        f_ShowOrFreeCircusNpcModel_inl(a);
        if (a[1] != 0) {
            f_UpdateActorScaledOffsetModelTransforms(a);
        }
        a[0x29] = 0;
        a[0x2B] = 0;
        if (D_800BF9D9 == 2) {
            a[4] = 3;
        }
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

typedef struct {
    u8 b0, b1, b2, b3;
    s16 x, y, z;
    s16 w;
    u8 pad[8];
} Npc8011FC50;
typedef struct { u8 pad[0xC]; s32 v[16]; } Arr8011FC50;
extern Npc8011FC50 *D_80133B08[];
static inline u8 *GS8011FC50(void)
{
    return (u8 *)&g_GameState;
}
static inline s32 Spawn8011FC50(void)
{
    Npc8011FC50 *t = D_80133B08[GS8011FC50()[0x167]];
    s32 i;
    u8 *e;

    for (i = 0; t->b0 != 0xFF; i++, t++) {
        e = f_AllocateActorRecordByType(3, 9, 0);
        if (e == 0) {
            return 0;
        }
        S32_AT(e, 0x1C) = (s32)f_UpdateCircusNpcActor;
        e[3] = t->b1 + (i - 0x80);
        e[2] = 0x52;
        S16_AT(e, 0x56) = t->w;
        e[0x5F] = t->b0;
        if ((e[0xBF] = t->b2) != 0xFF) {
            e[0x28] |= 0x80;
        }
        S32_AT(e, 0x14) = (s32)t;
        if ((U16_AT(GS8011FC50(), 0x5E6) & 0x80) && t->b1 != 0) {
            e[0x7B] = 1;
        } else {
            e[0x7B] = 0x17;
        }
        S16_AT(e, 0x2E) = t->x;
        S16_AT(e, 0x32) = t->y;
        S16_AT(e, 0x36) = t->z;
    }
    return 1;
}
void f_UpdateCircusNpcSpawnerWorker(Actor *actor)
{
    s16 i;
    u8 *g;

    switch (actor->state) {
    case 0:
        if (g_TimeStopped != 0) {
            actor->state = 3;
            break;
        }
        for (i = 0; i < 16; i++) {
            ((Arr8011FC50 *)actor)->v[i] = 0;
        }
        if (Spawn8011FC50() != 0) {
            actor->state++;
        }
        break;
    case 1:
        g = (u8 *)&g_GameState;
        switch (g[0x169]) {
        case 1:
            if (g_InsideWeaponlessInterior == 0) {
                g[0x169] = 2;
            }
            break;
        case 2:
            g[0x169] = 3;
            break;
        case 3:
            g[0x169] = 0;
            Spawn8011FC50();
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

void f_InitializeCircusNpcBounds(Actor *actor)
{
    s32 k = 0x80;
    s32 t = g_FileTableEntry14;

    S16_AT(actor, 0x58) = 0;
    S16_AT(actor, 0x54) = 0;
    actor->renderKind = k;
    actor->flags = 9;
    AS_S32(actor->resource) = t;
    if (!(g_PurifiedAreas & k)) {
        actor->radius = 0xC0;
        actor->width = 0x180;
        actor->heightOffset = 0xE0;
        actor->height = 0x16C;
    } else {
        actor->width = 0x100;
        actor->heightOffset = 0xA0;
        actor->radius = k;
        actor->height = 0x145;
        if (actor->subtype & 0x40) {
            actor->height = 0x140;
        }
    }
    actor->hitAngle = 0;
    actor->onGround = 0;
    actor->behaviour = 0;
}

void f_ShowOrFreeCircusNpcModel(Actor *actor) {
    u8 temp_v1;

    temp_v1 = actor->behaviour;
    switch (temp_v1) {                              /* irregular */
    case 0:
        if ((actor->active != 0) && (f_LoadCircusNpcModel(actor) != 0)) {
            actor->behaviour = 1U;
            return;
        }
        return;
    case 1:
        if (actor->active == 0) {
            f_ReleaseActorModelParts(actor);
            actor->behaviour = 0U;
        }
        break;
    }
}

extern s32 *D_800E7E74;
extern u8 D_80133B70[];
extern u8 D_80133C00[];
extern u8 D_80133CF0[];
/* Runs actor-table mode 0's pre-Use-the-Seesaw dialogue chain. Three scripts advance on completed
 * interaction; the final script releases one model-part slot and changes the NPC to the bridge/gear handoff
 * behavior. The NPC's player-facing identity is not encoded by this function. */
void f_UpdateCircusBridgeGearNpcPreSeesawDialogue(Actor *actor)
{
    switch (actor->subState) {
    case 0:
        actor->rotY = 0x800;
        actor->x = 0x170C;
        actor->y = -0xD0C;
        actor->z = 0x2D17;
        actor->restAnimation = 0x17;
        actor->poolFlags &= 0x7F;
        f_SetActorAnimation(actor, 0x17, 0);
        actor->subState++;
    case 1:
        f_TestAndQueueActorForRender(actor);
        if (actor->hitAngle == 3) {
            actor->unk47 = 1;
            f_BeginScriptedInteractionAudio(1, 3);
            f_LoadActorScript(actor, D_80133B70);
            actor->scriptStatus = 2;
            actor->subState++;
        }
        break;
    case 2:
        if (actor->active = actor->unk47) {
            f_QueueClass2Or9ActorForRender(actor);
        }
        if (actor->scriptStatus == 0xFF) {
            f_LoadActorScript(actor, D_80133C00);
            actor->scriptStatus = 2;
            actor->subState++;
        }
        break;
    case 3:
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        if (actor->scriptStatus == 0xFF) {
            f_LoadActorScript(actor, D_80133CF0);
            actor->scriptStatus = 2;
            actor->subState++;
        }
        break;
    case 4:
        if (actor->scriptStatus == 0xFF) {
            g_FreeModelPartCount++;
            actor->partCount--;
            *--D_800E7E74 = *(s32 *)((u8 *)actor + (actor->partCount << 2) + 0xC0);
            actor->behaviour = 1;
            actor->step = 0;
            actor->subState = 0;
            actor->partFrame = actor->partCount;
            actor->poolFlags |= 0x80;
        }
        break;
    }
    f_RunActorScriptInterpreter(actor);
    f_AdvanceActorAnimationAndStoreCompletion(actor);
    actor->partFrame = actor->partCount; if (actor->partCount == 0x10) {
        *(s16 *)(actor->parts[15] + 0xA) = 0x40;
        *(s16 *)(actor->parts[15] + 0xC) = 0xE10;
    }
}

extern s16 D_800E7EEA;
extern void *D_800BF860;
extern s32 g_Area0SpawnedIndexedPickupMask;
extern u8 D_1F8000DC[];
extern u8 D_80133D7C[];
extern u8 D_8013F730[];
extern u8 D_80133D64[];
extern u8 D_80133D70[];
extern u8 D_80133E94[];
/* Runs the NPC cutscene that coordinates late Circus bridge/gear progress. On the completed Use-the-Seesaw
 * branch it records ClosetKeyCollected bit 0, hides/repositions Tomba, temporarily writes
 * Area0SpawnedIndexedPickupMask = 1, requests mechanism progress 12, waits for progress 13, finishes the
 * camera/script sequence, writes progress 14, clears that mask back to 0, and switches to post-handoff
 * dialogue. */
void f_RunCircusBridgeGearNpcStage12Handoff(u8 *a) {
    s32 one = 1;
    s32 s;

    switch (a[5]) {
    case 0: /* his place */
        S16_AT(a, 0x2E) = 0x157C;
        S16_AT(a, 0x32) = -0xD0C;
        S16_AT(a, 0x36) = 0x2EE0;
        S16_AT(a, 0x56) = 0x400;
        a[0x7B] = 0x31;
        f_SetActorAnimation(a, 0x31, 0);
        a[5]++;
    case 1: /* Waits in interior 7. */
        {
            u8 *g = g_SceneState;
            if (g[0xE] == 0) return;
            if (g[0xF] != 7) return;
        }
        if (f_TestAndQueueActorForRender(a) == 0) return;
        s = a[0x2B];
        /* a talk: with the event done, the handoff */
        if (s == 3) {
            f_BeginCircusInteractionForResolvedState(s);
            {
            u8 *g = (u8 *)&g_GameState;
            if (g[0x68] == 0xFF) {
                g[0x1D5] |= 1;
                f_LoadActorScript(a, D_80133D7C);
                a[5] = s;
            } else {
                f_LoadActorScript(a, D_8013F730);
                a[5] = 2;
            }
            }
            a[6] = 0;
            a[0x70] = 2;
        }
        break;
    case 2: /* the other talk */
        a[1] = one;
        f_QueueClass2Or9ActorForRender(a);
        switch (a[6]) {
        case 0:
            if (a[0x70] == 0xFF) {
                a[6] = one;
            }
            break;
        case 1:
            if (f_StepActorYawTowardAngle(a, 0x400, 0x100) != 0) {
                a[5] = 0;
            }
            break;
        }
        break;
    case 3: /* the handoff */
        switch (a[6]) {
        case 0:
            a[1] = 1;
            f_QueueClass2Or9ActorForRender(a);
            /* Tomba waits; a second and a half later the picture goes dark */
            if (a[0x70] == 0xFF) {
                S16_AT(a, 0x40) = 0;
                f_SetActorAnimation(a, 0x30, 4);
                D_800BF860 = a;
                {
                    u8 *g = g_Tomba;
                    g[5] = 0x21;
                    g[6] = 0;
                }
                a[6]++;
            }
            break;
        case 1:
            a[1] = 1;
            f_QueueClass2Or9ActorForRender(a);
            if (++S16_AT(a, 0x40) >= 0x2D) {
                g_Area0SpawnedIndexedPickupMask = 1;
                D_800E7EEA = 0x2007;
                a[7] = 0;
                a[6]++;
            }
            break;
        case 2: /* another section: the bridge */
            a[1] = 1;
            f_QueueClass2Or9ActorForRender(a);
            switch (a[7]) {
            case 0:
                if (g_InteriorTransitionGate == 2) {
                    D_800E7EEA = 0;
                    a[7]++;
                }
                break;
            case 1:
                if (g_InteriorTransitionGate == 1) {
                    g_CameraState_u8Array[0x64] = 7;
                    f_SetCameraTransform(g_CameraState_u8Array, D_80133D64);
                    a[6]++;
                }
                break;
            }
            break;
        case 3: /* step 0xC: it moves */
            if (g_InteriorTransitionGate == 0) {
                D_800BF9D6 = 0xC;
                a[6]++;
            }
            break;
        case 4: /* step 0xD: done */
            if (D_800BF9D6 == 0xD) {
                S16_AT(a, 0x40) = 0;
                a[6]++;
            }
            break;
        case 5: /* the camera goes back to Tomba */
            if (++S16_AT(a, 0x40) >= 0x1F) {
                u8 *e = g_CameraState_u8Array;
                e[0x64] = 7;
                f_SetCameraFocusPosition(D_1F8000DC);
                f_StartCameraTransformInterpolation(e, D_80133D70, 0x18);
                a[6]++;
            }
            break;
        case 6: /* a last talk; step 0xE */
            if (f_UpdateCameraTransformInterpolation(g_CameraState_u8Array) == 1) {
                {
                    u8 *g = g_Tomba;
                    S16_AT(g, 0x2E) = 0x15E0;
                    S16_AT(g, 0x36) = 0x2D26;
                }
                f_LoadActorScript(a, D_80133E94);
                a[0x70] = 2;
                a[6]++;
            }
            break;
        case 7:
            g_Tomba_active = 1;
            if (a[0x70] == 0xFF) {
                D_800BF9D6 = 0xE;
                g_Area0SpawnedIndexedPickupMask = 0;
                a[0x5E] = 2;
                a[6] = 0;
                a[5] = 0;
            }
            break;
        }
        break;
    }
    f_RunActorScriptInterpreter(a);
    f_AdvanceActorAnimationAndStoreCompletion(a);
}

extern s8 g_SceneState_s8Array[];
extern u8 D_80133EBC[];
extern u8 D_80133ED4[];
/* Runs actor-table mode 0's post-handoff interactions. It can complete Use the Seesaw through the shared
 * resolver, then selects later scripts and dialogue parameters from Tiny Tomba/Mina Tomba and A Pig Tribe
 * Clown Statue event state. The NPC's player-facing identity remains unresolved. */
void f_UpdateCircusBridgeGearNpcPostHandoffDialogue(Actor *actor) {
    u8 *e;
    s32 s = actor->subState;
    switch (s) {
    case 0:
        S16_AT(actor, 0x2E) = 0x157C;
        S16_AT(actor, 0x36) = 0x2EE0;
        if (!(g_PurifiedAreas & 0x80)) {
            actor->y = -0xD0C;
        } else {
            actor->y = -0xD2C;
        }
        actor->rotY = 0x400;
        actor->restAnimation = 0x17;
        f_SetActorAnimation(actor, 0x17, 0);
        actor->subState++;
        break;
    case 1:
        e = (u8 *)g_SceneState_s8Array;
        if (e[0xE] == 0) return;
        if (e[0xF] != 7) return;
        if (f_TestAndQueueActorForRender(actor) == 0) return;
        if (actor->hitAngle == 3) {
            f_BeginCircusInteractionForResolvedState(1);
            if (f_CompleteUseTheSeesawEventIfResolved() == 0) {
                f_LoadActorScript(actor, D_8013F730);
                actor->subState = 2;
            } else {
                f_LoadActorScript(actor, D_800A3D18_u8Array);
                actor->subState = 3;
            }
            actor->step = 0;
            actor->scriptStatus = 2;
        }
        break;
    case 2:
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        if (actor->scriptStatus == 0xFF) {
            actor->subState = 1;
        }
        break;
    case 3:
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        if (actor->scriptStatus == 0xFF) {
            switch (actor->step) {
            case 0: {
                u8 *g = (u8 *)&g_GameState;
                if ((s8)g[0xC7] <= 0) {
                    if (g[0x6C] != 0xFF) {
                        actor->dialogue = 2;
                    } else {
                        actor->dialogue = s;
                    }
                    f_LoadActorScript(actor, D_80133EBC);
                } else {
                    actor->dialogue = 6;
                    f_LoadActorScript(actor, D_80133ED4);
                }
                actor->scriptStatus = 2;
                actor->step++;
                break;
            }
            case 1:
                actor->subState = 1;
                break;
            }
        }
        break;
    }
    f_RunActorScriptInterpreter(actor);
    f_AdvanceActorAnimationAndStoreCompletion(actor);
}

/* Lifecycle wrapper for Circus NPC callback-table mode 0. Before Use the Seesaw it uses the pre-event
 * dialogue behavior; afterward it selects the bridge/gear handoff while progress is below 11 and post-handoff
 * dialogue at progress 11 or later. It also initializes script/model state and releases an unused model-part
 * slot for later modes. */
void f_UpdateCircusBridgeGearNpcActor(Actor *actor)
{
    u8 *st;
    u8 *p;

    switch (actor->state) {
    case 0:
        f_InitializeActorScript(actor, D_8014005C_u8Array, D_800A3D18_u8Array);
        st = (u8 *)&g_GameState;
        actor->rotZ = 0;
        actor->rotY = 0;
        actor->rotX = 0;
        if (st[0x68] == 0) {
            f_SetActorPartModel(*(u8 **)((u8 *)actor + ((actor->partCount - 1) << 2) + 0xC0), 0x21, 0);
            p = *(u8 **)((u8 *)actor + ((actor->partCount - 1) << 2) + 0xC0);
            *(s16 *)(p + 6) = 7;
            *(s16 *)(p + 0xA) = 0x40;
            *(s16 *)(p + 0xC) = 0xE10;
            *(s16 *)(p + 0) = 0;
            *(s16 *)(p + 2) = 0;
            *(s16 *)(p + 4) = 0;
            *(s16 *)(p + 8) = 0;
            *(s16 *)(p + 0x38) = 0x1000;
            *(s16 *)(p + 0x3A) = 0x1000;
            *(s16 *)(p + 0x3C) = 0x1000;
            actor->behaviour = 0;
        } else {
            g_FreeModelPartCount++;
            actor->partCount--;
            *--D_800E7E74 = *(s32 *)((u8 *)actor + (actor->partCount << 2) + 0xC0);
            actor->partFrame = actor->partCount;
            if (st[0x166] < 0xB) {
                actor->behaviour = 1;
            } else {
                actor->behaviour = 2;
            }
        }
        actor->state++;
        break;
    case 1:
        switch (actor->behaviour) {
        case 0:
            f_UpdateCircusBridgeGearNpcPreSeesawDialogue(actor);
            break;
        case 1:
            f_RunCircusBridgeGearNpcStage12Handoff(actor);
            break;
        case 2:
            f_UpdateCircusBridgeGearNpcPostHandoffDialogue(actor);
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

s32 f_StoreNpcFieldScriptStep(u8 *p)
{
    switch (p[0x78]) {
    case 0:
        p[0x47] = p[0x72];
        p[0x78]++;
        break;
    case 1:
        return 1;
    }
    return 0;
}

s32 f_GearNpcWorksGearScriptStep(Actor *actor)
{
    switch (actor->interaction) {
    case 0:
        f_SetActorAnimation(actor, 0x2D, 4);
        actor->interaction++;
        break;
    case 1:
        if ((actor->sequence)[4] == 2) {
            D_800BF9D6 = 5;
            f_PlaySoundEffect(0x32, 0, 0);
            actor->interaction++;
        }
    case 2:
        if (actor->animationDone == 1) {
            f_SetActorAnimation(actor, actor->restAnimation, 4);
            return 1;
        }
        break;
    }
    return 0;
}

void f_UpdateCircusVillagerTrainingState1_0(Actor *arg0);
void f_UpdateCircusVillagerTrainingConversation(Actor *p);
void f_UpdateCircusVillagerTrainingState1_2(Actor *arg0);
void f_UpdateCircusVillagerTrainingActor(Actor *actor)
{
    u8 *g;

    switch (actor->state) {
    case 0:
        f_InitializeActorScript(actor, D_8014005C_u8Array, D_800A3CD0);
        g = (u8 *)&g_GameState;
        if (*(u16 *)(g + 0x5E6) & 0x80) {
            actor->y -= 0x19;
        }
        f_SetActorAnimation(actor, 0x17, 0);
        actor->behaviour = g[0x9F];
        actor->state++;
        break;
    case 1:
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        f_RunActorScriptInterpreter(actor);
        f_AdvanceActorAnimationAndStoreCompletion(actor);
        switch (actor->subState) {
        case 0:
            f_UpdateCircusVillagerTrainingState1_0(actor);
            break;
        case 1:
            f_UpdateCircusVillagerTrainingConversation(actor);
            break;
        case 2:
            f_UpdateCircusVillagerTrainingState1_2(actor);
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

extern M2C_UNK D_80133EF8;
extern M2C_UNK D_80133FB8;
void f_UpdateCircusVillagerTrainingState1_0(Actor *actor) {
    if (actor->hitAngle == 3) {
        if (f_CompleteUseTheSeesawEventIfResolved() == 0) {
            f_LoadActorScript(actor, &D_80133FB8);
            actor->scriptStatus = 1;
            return;
        }
        f_LoadActorScript(actor, &D_80133EF8);
        actor->scriptStatus = 1;
        actor->subState = 1;
    }
}

void f_UpdateCircusVillagerTrainingConversation(Actor *actor)
{
    if (actor->scriptFlags == 0xFF) {
        if (actor->behaviour == 0) {
            f_LoadActorScript(actor, D_80133F20);
        } else {
            f_LoadActorScript(actor, D_80133F90);
        }
        actor->scriptStatus = 1;
        actor->subState = 2;
    }
}

void f_UpdateCircusVillagerTrainingState1_2(Actor *actor) {
    u8 temp_v0;

    if (actor->scriptFlags == 0xFF) {
        temp_v0 = actor->behaviour;
        if (temp_v0 == 0) {
            actor->behaviour = (u8) (temp_v0 + 1);
        }
        actor->subState = 0;
    }
}

extern u8 D_800BF9D7;
extern u8 D_80134020[];
void f_UpdateVillagerBesideWell(Actor *actor) {
    if (D_800BF9D7 >= 2) {
        actor->behaviour = 1;
        actor->subState = 0;
        return;
    }
    switch (actor->subState) {
    case 0:
        actor->rotY = 0xC00;
        actor->poolFlags &= 0x7F;
        actor->subState++;
    case 1:
        if (f_TestAndQueueActorForRender(actor) == 0) return;
        if (actor->hitAngle == 3) {
            f_BeginCircusInteractionForResolvedState(1);
            if (f_CompleteUseTheSeesawEventIfResolved() == 0) {
                f_LoadActorScript(actor, D_8013F730);
                actor->subState = 2;
            } else {
                f_LoadActorScript(actor, D_800A3D18_u8Array);
                actor->subState = 3;
            }
            actor->step = 0;
            actor->scriptStatus = 2;
        }
        break;
    case 2:
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        if (actor->scriptStatus == 0xFF && f_StepActorYawTowardAngle(actor, 0xC00, 0x100) != 0) {
            actor->subState = 1;
        }
        f_RunActorScriptInterpreter(actor);
        break;
    case 3:
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        if (actor->scriptStatus == 0xFF) {
            switch (actor->step) {
            case 0:
                actor->dialogue = 0;
                f_LoadActorScript(actor, D_80134020);
                actor->scriptStatus = 2;
                actor->step++;
                break;
            case 1:
                if (f_StepActorYawTowardAngle(actor, 0xC00, 0x100) != 0) {
                    actor->subState = 1;
                }
                break;
            }
        }
        f_RunActorScriptInterpreter(actor);
        break;
    }
    f_AdvanceActorAnimationAndStoreCompletion(actor);
}

extern u8 D_80134030[];
extern u8 D_801340D4[];
void f_UpdateVillagerInRoom6BeforeQuest(Actor *actor)
{
    Tomba *tomba;

    switch (actor->subState) {
    case 0:
        actor->x = 0x718;
        actor->y = -0xA80;
        actor->z = 0x1868;
        actor->rotY = 0x400;
        actor->poolFlags |= 0x80;
        actor->subState++;
    case 1:
        if (g_SceneState[0xE] == 0 || g_SceneState[0xF] != 6 || f_TestAndQueueActorForRender(actor) == 0) {
            return;
        }
        if (actor->hitAngle == 3) {
            f_BeginCircusInteractionForResolvedState(1);
            if (f_CompleteUseTheSeesawEventIfResolved() == 0) {
                f_LoadActorScript(actor, D_8013F730);
                actor->subState = 2;
            } else {
                f_LoadActorScript(actor, D_800A3CD0);
                actor->subState = 3;
            }
            actor->step = 0;
            actor->scriptStatus = 2;
        }
        break;
    case 2:
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF && f_StepActorYawTowardAngle(actor, 0x400, 0x100) != 0) {
            actor->subState = 1;
        }
        break;
    case 3:
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            switch (actor->step) {
            case 0:
                f_LoadActorScript(actor, D_80134030);
                actor->scriptStatus = 2;
                actor->step++;
                break;
            case 1:
                g_Tomba[5] = 0x21;
                g_Tomba[6] = 0;
                actor->step++;
                break;
            case 2:
                g_InteriorTransition = 6;
                D_800E7EEA = 0x2006;
                actor->step++;
                break;
            case 3:
                if (g_InteriorTransitionGate == 1) {
                    g_GameState.pad1[0x166] = 3;
                    g_GameState.pad1[0x168] = 1;
                    actor->step = 0;
                    actor->subState++;
                }
                break;
            }
        }
        break;
    case 4:
        switch (actor->step) {
        case 0:
            tomba = g_Tomba;
            {
                s32 f = g_InteriorTransitionGate;
                tomba->active = 1;
                if (f != 0) {
                    break;
                }
            }
            if (D_800BF9D9 == 0) {
                tomba->groundFlags = 0;
                f_LoadActorScript(actor, D_801340D4);
                actor->scriptStatus = 2;
                actor->step++;
            }
            break;
        case 1:
            g_Tomba_active = 1;
            f_RunActorScriptInterpreter(actor);
            if (actor->scriptStatus == 0xFF) {
                actor->behaviour = 2;
                actor->subState = 0;
            }
            break;
        }
        break;
    }
    f_AdvanceActorAnimationAndStoreCompletion(actor);
}

typedef struct { s16 p0, x, p1, y, p2, z; } Pos_14ac;
extern u8 *D_800E7EB8;
s32 f_FallAndLandScriptStep(u8 *a)
{
    Actor *o = g_CurrentScriptActor;
    Pos_14ac v;

    switch (a[0x78]) {
    case 0:
        *(s16 *)(a + 0x4A) += 0x180;
        POS_Y(o) += *(s16 *)(a + 0x4A) << 8;
        if (o->y < -0x7D0) {
            return 0;
        }
        *(s32 *)(a + 0x14) = f_SpawnHandedOverProp(o, 0);
        *(s16 *)(a + 0x40) = 0;
        *(s16 *)(a + 0x4A) = -0x880;
        f_StartTombaScriptedAnimation(g_Tomba, 2, 4);
        f_SetActorAnimationIfChanged(o, 0xA, 4);
        a[0x78]++;
        break;
    case 1:
        if (++*(s16 *)(a + 0x40) < 0x3C) {
            return 0;
        }
        a[0x78]++;
        break;
    case 2:
        POS_Y(o) += *(s16 *)(a + 0x4A) << 8;
        if (o->y < -0xB21) {
            o->y = -0xB22;
            f_StartTombaScriptedAnimation(g_Tomba, 0x80BE, 4);
            a[0x78]++;
        }
        break;
    case 3:
        if (*(u16 *)(D_800E7EB8 + 4) != 2) {
            return 0;
        }
        f_PlaySoundEffectWithPitchOffset(3, 0);
        v.x = 0x21AC;
        v.y = -0xAF0;
        v.z = 0x3912;
        f_SetScriptActorInteractionOffset(g_CurrentScriptActor, 1, &v);
        f_SetCurrentScriptActorMode(1);
        a[0x78]++;
        break;
    case 4:
        if (f_UpdateScriptedInteractionApproach(o, 2) != 0) {
            o->subtype = 0;
            return 1;
        }
        break;
    }
    return 0;
}

extern u8 D_8013413C[];
extern u8 D_8013F780[];
void f_UpdateVillagerAtWellWithLid(Actor *actor) {
    s32 s = actor->subState;
    switch (s) {
    case 0:
        actor->rotY = 0x400;
        actor->x = 0x2244;
        actor->y = -0xA80;
        actor->z = 0x3802;
        actor->poolFlags &= 0x7F;
        actor->subState++;
    case 1:
        if (f_TestAndQueueActorForRender(actor) == 0) return;
        if (D_800BFA2C == 0xA) {
            f_LoadActorScript(actor, D_8013413C);
            actor->scriptStatus = 2;
            actor->step = 0;
            actor->subState = 3;
            break;
        }
        if (actor->hitAngle == 3) {
            f_BeginCircusInteractionForResolvedState(1);
            f_LoadActorScript(actor, D_800A3D18_u8Array);
            actor->flags = 3;
            actor->scriptStatus = 2;
            actor->step = 0;
            actor->subState++;
        }
        break;
    case 2:
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            switch (actor->step) {
            case 0:
                if (f_CompleteUseTheSeesawEventIfResolved() == 0) {
                    f_LoadActorScript(actor, D_8013F780);
                } else {
                    actor->dialogue = 3;
                    f_LoadActorScript(actor, D_80134020);
                }
                actor->scriptStatus = 2;
                actor->step++;
                break;
            case 1:
                if (f_StepActorYawTowardAngle(actor, 0x400, 0x100) != 0) {
                    actor->flags = 9;
                    actor->subState = 1;
                }
                break;
            }
        }
        break;
    case 3:
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            actor->behaviour = s;
            actor->subState = 0;
            actor->poolFlags |= 0x80;
        }
        break;
    }
    f_AdvanceActorAnimationAndStoreCompletion(actor);
}

extern u8 g_EventWitchsConcoction;
void f_UpdateVillagerInRoom6AfterQuest(Actor *actor) {
    u8 *g;
    switch (actor->subState) {
    case 0:
        S16_AT(actor, 0x2E) = 0x718;
        S16_AT(actor, 0x36) = 0x1868;
        if (g_PurifiedAreas & 0x80) {
            actor->y = -0xAA0;
        } else {
            actor->y = -0xA80;
        }
        actor->rotY = 0x400;
        actor->poolFlags |= 0x80;
        actor->subState++;
    case 1:
        g = g_SceneState;
        if (g[0xE] == 0) return;
        if (g[0xF] != 6) return;
        if (f_TestAndQueueActorForRender(actor) == 0) return;
        if (actor->hitAngle == 3) {
            f_BeginCircusInteractionForResolvedState(1);
            f_LoadActorScript(actor, D_800A3D18_u8Array);
            actor->flags = 3;
            actor->scriptStatus = 2;
            actor->step = 0;
            actor->subState++;
        }
        break;
    case 2:
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            switch (actor->step) {
            case 0:
                if (f_CompleteUseTheSeesawEventIfResolved() == 0) {
                    f_LoadActorScript(actor, D_8013F780);
                } else {
                    if (g_EventWitchsConcoction == 0xFF) {
                        actor->dialogue = 0xA;
                    } else {
                        actor->dialogue = 9;
                    }
                    f_LoadActorScript(actor, D_80134020);
                }
                actor->scriptStatus = 2;
                actor->step++;
                break;
            case 1:
                if (f_StepActorYawTowardAngle(actor, 0x400, 0x100) != 0) {
                    actor->flags = 9;
                    actor->subState = 1;
                }
                break;
            }
        }
        break;
    }
    f_AdvanceActorAnimationAndStoreCompletion(actor);
}

void f_UpdateCircusVillagerWellActor(Actor *actor)
{
    switch (actor->state) {
    case 0:
        f_InitializeActorScript(actor, D_8014005C_u8Array, D_800A3D18_u8Array);
        actor->restAnimation = 0x17;
        f_SetActorAnimation(actor, 0x17, 0);
        S16_AT(actor, 0x58) = 0;
        S16_AT(actor, 0x56) = 0;
        S16_AT(actor, 0x54) = 0;
        switch (D_800BF9D7) {
        case 0:
        case 1:
            actor->behaviour = 0;
            break;
        case 3:
            actor->behaviour = 2;
            break;
        case 2:
        default:
            if (g_EventLiftTheLidOnTheWell != 0xFF) {
                actor->behaviour = 1;
            } else {
                actor->behaviour = 3;
            }
            break;
        }
        actor->state++;
        break;
    case 1:
        switch (actor->behaviour) {
        case 0:
            f_UpdateVillagerBesideWell(actor);
            break;
        case 1:
            f_UpdateVillagerInRoom6BeforeQuest(actor);
            break;
        case 2:
            f_UpdateVillagerAtWellWithLid(actor);
            break;
        case 3:
            f_UpdateVillagerInRoom6AfterQuest(actor);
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

extern s32 D_1F80023C;
s32 f_TombaChangesOutfitScriptStep(u8 *a)
{
    Tomba *tomba = g_Tomba;

    switch (a[0x78]) {
    case 0:
        if (tomba->appearanceFlags & 0x180) {
            return 1;
        }
        D_800BF81E = 0;
        tomba->state = 4;
        tomba->subState = 0x21;
        tomba->step = 0;
        tomba->subStep = 0;
        D_1F80023C = S32_AT(tomba, 0x4);
        if (tomba->clothes == 0) {
            f_QueueItemMessage(0x10, 0);
        } else {
            f_QueueTwoPartPopupMessage(tomba->clothes, 0x10);
        }
        tomba->clothes = 0x10;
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

s32 f_WalkTombaToFixedPointScriptStep(u8 *a)
{
    HV v;
    Actor *g = g_CurrentScriptActor;

    switch (a[0x78]) {
    default:
        return 0;
    case 0:
        v.x = 0x2288;
        v.y = -0xB22;
        v.z = 0x39BC;
        f_SetScriptActorInteractionOffset(g, 1, &v);
        f_SetCurrentScriptActorMode(3);
        a[0x78]++;
        break;
    case 1:
        if (g->subtype == 0) {
            f_SetCurrentScriptActorMode(1);
            *(s16 *)(a + 0x4A) = 0;
            return 1;
        }
        return 0;
    }
    return 0;
}

s32 f_RemoveLinkedActorScriptStep(void *arg0) {
    S8_AT(VOIDP_AT(arg0, 0x14), 4) = 3;
    return 1;
}

s32 f_RemovePaonGrassScriptStep(void) {
    f_RemoveItemWithoutMessage(0x32, 1);
    return 1;
}

extern u8 D_80134364[];
extern u8 D_80134354[];
void f_UpdateTalkingVillager(Actor *actor) {
    s32 st;
    switch (actor->subState) {
    case 0:
        if (f_TestAndQueueActorForRender(actor) == 0) {
            return;
        }
        if (actor->hitAngle != 3) {
            goto end;
        }
        f_BeginCircusInteractionForResolvedState(1);
        if (f_CompleteUseTheSeesawEventIfResolved() == 0) {
            f_LoadActorScript(actor, D_8013F730);
            actor->subState = 1;
        } else {
            f_LoadActorScript(actor, D_800A3D18_u8Array);
            actor->subState = 2;
        }
        actor->step = 0;
        actor->scriptStatus = 2;
        goto end;
    case 1:
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        if (actor->scriptStatus == 0xFF) {
            if (f_StepActorYawTowardAngle(actor, 0xC00, 0x100) != 0) {
                actor->subState = 0;
            }
        }
        break;
    case 2:
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        if (actor->scriptStatus == 0xFF) {
            st = actor->step;
            switch (st) {
            case 0:
                if (g_EventUnmovingBlessedPriest != 0xFF) {
                    f_LoadActorScript(actor, D_80134364);
                } else {
                    actor->dialogue = 0xD;
                    f_LoadActorScript(actor, D_80134354);
                }
                actor->scriptStatus = 2;
                actor->step++;
                break;
            case 1:
                if (f_StepActorYawTowardAngle(actor, 0xC00, 0x100) != 0) {
                    actor->subState = st;
                }
                break;
            }
        }
        break;
    default:
        goto end;
    }
    f_RunActorScriptInterpreter(actor);
end:
    f_AdvanceActorAnimationAndStoreCompletion(actor);
}

extern M2C_UNK D_800A3D18;
extern M2C_UNK D_8014005C;
void f_UpdateTalkingVillagerActor(Actor *actor) {
    u8 temp_v1;

    temp_v1 = actor->state;
    switch (temp_v1) {                              /* irregular */
    case 0:
        f_InitializeActorScript(actor, &D_8014005C, &D_800A3D18);
        actor->restAnimation = 0x17;
        f_SetActorAnimation(actor, 0x17, 0);
        S16_AT(actor, 0x56) = 0xC00;
        S16_AT(actor, 0x58) = 0;
        S16_AT(actor, 0x54) = 0;
        if (g_PurifiedAreas & 0x80) {
            actor->y = -0xAA0;
        }
        actor->state = (u8) (actor->state + 1);
        return;
    case 1:
        f_UpdateTalkingVillager(actor);
        if (actor->active != 0) {
            f_UpdateActorScaledOffsetModelTransforms(actor);
        }
        actor->hitAngle = 0;
        return;
    case 3:
        f_DestroyActor(actor);
        /* fallthrough */
    case 2:
        return;
    }
}

void f_UpdateCircusVillagerWomanState1_0(Actor *arg0);
void f_AdvanceActorResponseScript2(Actor *a);
void f_UpdateCircusVillagerWomanState1_2(u8 *a);
void f_UpdateCircusVillagerWomanActor(Actor *actor)
{
    u8 *g;

    switch (actor->state) {
    case 0:
        f_InitializeActorScript(actor, D_8014005C_u8Array, D_800A3CD0);
        g = (u8 *)&g_GameState;
        if (*(u16 *)(g + 0x5E6) & 0x80) {
            actor->y -= 0x14;
        }
        f_SetActorAnimation(actor, 0x17, 0);
        if (g[0xC9] & 0x20) {
            actor->behaviour = 2;
        } else if (g[0x2D8] != 0) {
            actor->behaviour = 1;
        } else {
            actor->behaviour = 0;
        }
        actor->state++;
        break;
    case 1:
        f_TestAndQueueActorForRender(actor);
        f_RunActorScriptInterpreter(actor);
        f_AdvanceActorAnimationAndStoreCompletion(actor);
        switch (actor->subState) {
        case 0:
            f_UpdateCircusVillagerWomanState1_0(actor);
            break;
        case 1:
            f_AdvanceActorResponseScript2(actor);
            break;
        case 2:
            f_UpdateCircusVillagerWomanState1_2(actor);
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

void f_UpdateCircusVillagerWomanState1_2(u8 *a)
{
    Actor *p;
    u8 *q;
    u8 *r;

    if (a[0x71] == 0xFF) {
        if (a[0x5E] == 1) {
            a[0x5E]++;
            g_GameState.pad1[0xC8] |= 0x20;
        }
        a[5] = 0;
        return;
    }
    if (a[0x5E] != 1) {
        return;
    }
    switch (a[6]) {
    case 1:
        *(u8 **)(a + 0x14) = g_SpawnedPickup;
        a[6]++;
        break;
    case 3:
        q = *(u8 **)(a + 0x14);
        S16_AT(a, 0x48) = (0x1589 - S16_AT(q, 0x2E)) >> 5;
        S16_AT(a, 0x4A) = (-0xCC9 - S16_AT(q, 0x32)) >> 5;
        S16_AT(a, 0x4C) = (0x275B - S16_AT(q, 0x36)) >> 5;
        S16_AT(a, 0x50) = -0x10;
        S16_AT(a, 0x40) = 0x22;
        a[6]++;
    case 4:
        q = *(u8 **)(a + 0x14);
        S16_AT(q, 0x2E) += S16_AT(a, 0x48);
        S16_AT(q, 0x36) += S16_AT(a, 0x4C);
        S16_AT(q, 0x32) += S16_AT(a, 0x4A);
        S16_AT(a, 0x50)++;
        S16_AT(q, 0x32) += S16_AT(a, 0x50);
        if (--S16_AT(a, 0x40) <= 0) {
            a[6]++;
        }
        break;
    case 6:
        q = *(u8 **)(a + 0x14);
        f_SpawnTransientEffectAtFixedPosition(0x806, q + 0x2C, -0x14);
        a[6]++;
        break;
    case 7:
        r = f_SpawnWomanHeldItemActor(a);
        *(u8 **)(a + 0x14) = r;
        if (r != NULL) {
            a[6]++;
        }
        break;
    case 9:
    case 11:
    case 13:
        p = *(u8 **)(a + 0x14);
        p->step++;
        a[6]++;
        break;
    case 15:
        p = *(u8 **)(a + 0x14);
        p->subState = 2;
        p->step = 0;
        a[6]++;
        break;
    case 17:
        p = *(u8 **)(a + 0x14);
        f_DespawnGrabbedItem(p);
        f_AddItemWithMessage(0x95, 1);
        p->state = 2;
        a[6]++;
        break;
    case 2:
    case 5:
    case 8:
    case 10:
    case 12:
    case 14:
    case 16:
        break;
    }
}

extern M2C_UNK D_8013439C;
extern M2C_UNK D_80134664;
void f_UpdateCircusVillagerWomanState1_0(Actor *actor) {
    if (actor->hitAngle == 3) {
        if (f_CompleteUseTheSeesawEventIfResolved() == 0) {
            f_LoadActorScript(actor, &D_80134664);
            actor->scriptStatus = 1;
            return;
        }
        f_LoadActorScript(actor, &D_8013439C);
        actor->scriptStatus = 1;
        actor->subState = 1;
    }
}

extern void *D_801346CC[];
void f_AdvanceActorResponseScript2(Actor *actor)
{
    if (actor->scriptFlags == 0xFF) {
        f_LoadActorScript(actor, D_801346CC[actor->behaviour]);
        actor->scriptStatus = 1;
        actor->subState = 2;
    }
}

extern u8 D_800BFB48;
s32 f_CheckVillagerWomanQuestScriptStep(void)
{
    if (D_800BFB48 != 0) {
        return 2;
    }
    return 3;
}

s32 f_AdvanceScriptStageScriptStep(void *arg0) {
    U8_AT(arg0, 6) = (u8) (U8_AT(arg0, 6) + 1);
    return 1;
}

extern u8 g_EventUseTheSeesaw;
void f_UpdateVillagerWanderingWithKey(u8 *a)
{
    s16 sp[4];
    u8 n;

    if (g_EventUseTheSeesaw != 0) {
        a[0] = 9;
        a[0x28] |= 0x80;
        f_SetActorAnimation(a, 0x17, 0);
        a[0x5E] = 1;
        a[6] = 0;
        a[5] = 0;
        return;
    }
    if (a[5] != 0 && f_TestAndQueueActorForRender(a) == 0) {
        return;
    }
    switch (a[5]) {
    case 0:
        *(s16 *)(a + 0x2E) = 0x2040;
        *(s16 *)(a + 0x32) = -0xB30;
        *(s16 *)(a + 0x36) = 0x1C69;
        a[0x28] &= 0x7F;
        *(u16 *)(a + 0x86) *= 2;
        *(s32 *)(a + 0x10) = (s32)f_SpawnCircusClosetKeyActor(a, 1);
        a[0xB] &= 0x3F;
        a[5]++;
    case 1:
        f_SetActorAnimationIfChanged(a, 0x1D, 4);
        *(s16 *)(a + 0x60) = rand() & 0xFFF;
        a[5]++;
    case 2:
        if (f_StepActorYawTowardAngle(a, *(s16 *)(a + 0x60), 0x30) != 0) {
            if ((rand() & 3) == 0) {
                n = 1;
            } else {
                f_SetActorAnimationIfChanged(a, 0x1E, 4);
                *(s16 *)(a + 0x48) = rcos(*(s16 *)(a + 0x56)) >> 4;
                *(s16 *)(a + 0x4C) = -rsin(*(s16 *)(a + 0x56)) >> 4;
                *(s16 *)(a + 0x42) = *(s16 *)(a + 0x40) = (rand() & 0xF) + 0xA;
                if (rand() & 1) {
                    *(s16 *)(a + 0x44) = 0x600;
                } else {
                    *(s16 *)(a + 0x44) = -0x600;
                }
                n = a[5] + 1;
            }
            a[5] = n;
        }
        break;
    case 3:
        f_AdvanceActorAlongVelocity(a, 1);
        if (--*(s16 *)(a + 0x40) == 0) {
            *(s16 *)(a + 0x44) = -*(s16 *)(a + 0x44);
            *(s16 *)(a + 0x40) = *(s16 *)(a + 0x42);
            a[5]++;
        }
        break;
    case 4:
        f_AdvanceActorAlongVelocity(a, 1);
        if (--*(s16 *)(a + 0x40) == 0) {
            *(s16 *)(a + 0x44) = 0;
            a[5] = 1;
        }
        break;
    }
    {
        s16 x = *(s16 *)(a + 0x2E);
        sp[1] = -0xA00;
        sp[0] = x;
    }
    sp[2] = *(s16 *)(a + 0x36);
    f_DrawActorRoundShadow(sp, *(s16 *)(a + 0x80), 1);
    f_AdvanceActorAnimationAndStoreCompletion(a);
}

extern u8 D_801346D8[];
void f_UpdateVillagerInRoom6(Actor *actor) {
    u8 *e;
    switch (actor->subState) {
    case 0:
        S16_AT(actor, 0x56) = 0xC00;
        S16_AT(actor, 0x2E) = 0xCAC;
        S16_AT(actor, 0x36) = 0x14C6;
        if (g_PurifiedAreas & 0x80) {
            actor->y = -0xAA0;
        } else {
            actor->y = -0xA80;
        }
        actor->subState++;
    case 1:
        e = g_SceneState;
        if (e[0xE] == 0) return;
        if (e[0xF] != 6) return;
        if (f_TestAndQueueActorForRender(actor) == 0) return;
        if (actor->hitAngle == 3) {
            f_BeginCircusInteractionForResolvedState(1);
            if (f_CompleteUseTheSeesawEventIfResolved() == 0) {
                f_LoadActorScript(actor, D_8013F730);
                actor->subState = 2;
            } else {
                f_LoadActorScript(actor, D_800A3D18_u8Array);
                actor->subState = 3;
            }
            actor->step = 0;
            actor->scriptStatus = 2;
        }
        break;
    case 2:
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        switch (actor->step) {
        case 0:
            if (actor->scriptStatus == 0xFF) {
                actor->step = 1;
            }
            break;
        case 1:
            if (f_StepActorYawTowardAngle(actor, 0xC00, 0x100) != 0) {
                actor->subState = 1;
            }
            break;
        }
        f_RunActorScriptInterpreter(actor);
        break;
    case 3:
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        if (actor->scriptStatus == 0xFF) {
            switch (actor->step) {
            case 0:
                switch (D_800BF9D7) {
                case 0:
                    actor->dialogue = 7;
                    break;
                case 1:
                case 2:
                case 3:
                case 4:
                    actor->dialogue = 8;
                    break;
                }
                f_LoadActorScript(actor, D_801346D8);
                actor->scriptStatus = 2;
                actor->step++;
                break;
            case 1:
                actor->subState = 1;
                break;
            }
        }
        f_RunActorScriptInterpreter(actor);
        break;
    }
    f_AdvanceActorAnimationAndStoreCompletion(actor);
}

void f_UpdateVillagerWanderingAfterPurify(u8 *a)
{
    s16 sp[4];
    u8 n;

    if (a[5] != 0 && f_TestAndQueueActorForRender() == 0) {
        return;
    }
    switch (a[5]) {
    case 0:
        *(s16 *)(a + 0x2E) = 0x2040;
        *(s16 *)(a + 0x32) = -0xB59;
        *(s16 *)(a + 0x36) = 0x1C69;
        a[0x28] &= 0x7F;
        *(u16 *)(a + 0x86) *= 2;
        *(s32 *)(a + 0x10) = (s32)f_SpawnCircusClosetKeyActor(a, 3);
        a[0xB] &= 0x3F;
        a[5]++;
    case 1:
        f_SetActorAnimationIfChanged(a, 0x1D, 4);
        *(s16 *)(a + 0x60) = rand() & 0xFFF;
        a[5]++;
    case 2:
        if (f_StepActorYawTowardAngle(a, *(s16 *)(a + 0x60), 0x30) != 0) {
            if ((rand() & 3) == 0) {
                n = 1;
            } else {
                f_SetActorAnimationIfChanged(a, 0x1E, 4);
                *(s16 *)(a + 0x48) = rcos(*(s16 *)(a + 0x56)) >> 4;
                *(s16 *)(a + 0x4C) = -rsin(*(s16 *)(a + 0x56)) >> 4;
                *(s16 *)(a + 0x42) = *(s16 *)(a + 0x40) = (rand() & 0xF) + 0xA;
                if (rand() & 1) {
                    *(s16 *)(a + 0x44) = 0x600;
                } else {
                    *(s16 *)(a + 0x44) = -0x600;
                }
                n = a[5] + 1;
            }
            a[5] = n;
        }
        break;
    case 3:
        f_AdvanceActorAlongVelocity(a, 1);
        if (--*(s16 *)(a + 0x40) == 0) {
            *(s16 *)(a + 0x44) = -*(s16 *)(a + 0x44);
            *(s16 *)(a + 0x40) = *(s16 *)(a + 0x42);
            a[5]++;
        }
        break;
    case 4:
        f_AdvanceActorAlongVelocity(a, 1);
        if (--*(s16 *)(a + 0x40) == 0) {
            *(s16 *)(a + 0x44) = 0;
            a[5] = 1;
        }
        break;
    }
    {
        s16 x = *(s16 *)(a + 0x2E);
        sp[1] = -0xA00;
        sp[0] = x;
    }
    sp[2] = *(s16 *)(a + 0x36);
    f_DrawActorRoundShadow(sp, *(s16 *)(a + 0x80), 1);
    f_AdvanceActorAnimationAndStoreCompletion(a);
}

void f_UpdateClosetKeyVillagerActor(Actor *actor)
{
    u8 *g;

    switch (actor->state) {
    case 0:
        f_InitializeActorScript(actor, D_8014005C_u8Array, D_800A3D18_u8Array);
        actor->restAnimation = 0x17;
        f_SetActorAnimation(actor, 0x17, 0);
        g = (u8 *)&g_GameState;
        S16_AT(actor, 0x58) = 0;
        S16_AT(actor, 0x56) = 0;
        S16_AT(actor, 0x54) = 0;
        if (!(*(u16 *)(g + 0x5E6) & 0x80)) {
            if (g[0x68] == 0) {
                actor->flags = 3;
                actor->behaviour = 0;
            } else {
                actor->behaviour = 1;
            }
        } else {
            actor->flags = 3;
            actor->behaviour = 2;
        }
        actor->state++;
        break;
    case 1:
        switch (actor->behaviour) {
        case 0:
            f_UpdateVillagerWanderingWithKey(actor);
            break;
        case 1:
            f_UpdateVillagerInRoom6(actor);
            break;
        case 2:
            f_UpdateVillagerWanderingAfterPurify(actor);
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

extern u8 g_GameState_u8Array_3[];
u8 f_GetMissingRareItemIndex(void)
{
    u8 r = 0xFF;
    u8 n = 0;

    if (g_GameState_u8Array_3[0xB5] == 0xFF) {
        return 0xFF;
    }
    {
        if (!(g_GameState_u8Array_3[0x150] & 8) && g_GameState_u8Array_3[0x280] == 0) {
            n = 1;
            r = 3;
        }
        if (!(g_GameState_u8Array_3[0x150] & 2) && g_GameState_u8Array_3[0x281] == 0) {
            n++;
            r = 2;
        }
        if (!(g_GameState_u8Array_3[0x150] & 4) && g_GameState_u8Array_3[0x27F] == 0) {
            n++;
            r = 1;
        }
        if (!(g_GameState_u8Array_3[0x150] & 1) && g_GameState_u8Array_3[0x27E] == 0) {
            n++;
            r = 0;
        }
        if (n >= 2) {
            r |= 0x80;
        }
    }
    return r;
}

extern u8 D_801346F0[];
extern u8 D_801346F8[];
extern u8 D_80134700[];
extern u8 D_80134710[];
extern u8 D_80134720[];
extern u8 D_80134738[];
extern u8 D_80134750[];
void f_UpdateCircusVillagerEntranceState1(Actor *actor) {
    s32 one;
    s32 st;
    s32 r;
    st = actor->subState;
    one = 1;
    switch (st) {
    case 0:
        if (f_TestAndQueueActorForRender(actor) == 0) {
            return;
        }
        if (actor->hitAngle == 3) {
            f_BeginCircusInteractionForResolvedState(1);
            if (f_CompleteUseTheSeesawEventIfResolved() == 0) {
                f_LoadActorScript(actor, D_8013F730);
                actor->subState = one;
            } else {
                f_LoadActorScript(actor, D_800A3D18_u8Array);
                actor->subState = 2;
            }
            actor->step = 0;
            actor->scriptStatus = 2;
        }
        break;
    case 1:
        actor->active = st;
        f_QueueClass2Or9ActorForRender(actor);
        if (actor->scriptStatus == 0xFF) {
            if (f_StepActorYawTowardAngle(actor, 0x578, 0x100) != 0) {
                actor->subState = 0;
            }
        }
        f_RunActorScriptInterpreter(actor);
        break;
    case 2:
        actor->active = one;
        f_QueueClass2Or9ActorForRender(actor);
        if (actor->scriptStatus == 0xFF) {
            switch (actor->step) {
            case 0:
                actor->dialogue = 0;
                if (!(g_PurifiedAreas & 0x80)) {
                    f_LoadActorScript(actor, D_801346F0);
                } else {
                    f_LoadActorScript(actor, D_801346F8);
                }
                actor->scriptStatus = 2;
                actor->step++;
                break;
            case 1:
                r = ((s32 (*)())f_GetMissingRareItemIndex)(actor);
                if ((r & 0xFF) != 0xFF) {
                    actor->dialogue = D_80134750[(r & 3) * 2];
                    if (!(r & 0x80)) {
                        if (!(g_PurifiedAreas & 0x80)) {
                            f_LoadActorScript(actor, D_801346F0);
                        } else {
                            f_LoadActorScript(actor, D_801346F8);
                        }
                    } else {
                        if (!(g_PurifiedAreas & 0x80)) {
                            f_LoadActorScript(actor, D_80134700);
                        } else {
                            f_LoadActorScript(actor, D_80134710);
                        }
                    }
                    actor->step = 2;
                } else {
                    if (!(g_PurifiedAreas & 0x80)) {
                        f_LoadActorScript(actor, D_80134720);
                    } else {
                        f_LoadActorScript(actor, D_80134738);
                    }
                    actor->step = 3;
                }
                actor->scriptStatus = 2;
                break;
            case 2:
                if (!(g_PurifiedAreas & 0x80)) {
                    f_LoadActorScript(actor, D_80134720);
                } else {
                    f_LoadActorScript(actor, D_80134738);
                }
                actor->scriptStatus = 2;
                actor->step = 3;
                break;
            case 3:
                actor->subState = 0;
                break;
            }
        }
        f_RunActorScriptInterpreter(actor);
        break;
    }
    f_AdvanceActorAnimationAndStoreCompletion(actor);
}

void f_UpdateCircusVillagerEntranceActor(Actor *actor) {
    u8 temp_v1;

    temp_v1 = actor->state;
    switch (temp_v1) {                              /* irregular */
    case 0:
        f_InitializeActorScript(actor, &D_8014005C, &D_800A3D18);
        if (!(g_PurifiedAreas & 0x80)) {
            actor->restAnimation = 0x17U;
        } else {
            actor->restAnimation = 1U;
            actor->y = (u16) (actor->y - 0x20);
        }
        f_SetActorAnimation(actor, actor->restAnimation, 0);
        actor->rotZ = 0;
        actor->rotX = 0;
        actor->rotY = 0x578;
        actor->state = (u8) (actor->state + 1);
        return;
    case 1:
        f_UpdateCircusVillagerEntranceState1(actor);
        if (actor->active != 0) {
            f_UpdateActorScaledOffsetModelTransforms(actor);
        }
        actor->hitAngle = 0;
        return;
    case 3:
        f_DestroyActor(actor);
        /* fallthrough */
    case 2:
        return;
    }
}

extern u8 D_801347A8[];
extern u8 D_801347B8[];
extern u8 D_801347C0[];
extern s32 f_TestAndQueueActorForRender(u8 *);
void f_BeginCircusInteractionForResolvedState(u8 a0);
extern void f_LoadActorScript(Actor *, u8 *);
extern void f_QueueClass2Or9ActorForRender(Actor *);
extern s32 f_StepActorYawTowardAngle(Actor *, s32, s32);
extern void f_AdvanceActorAnimationAndStoreCompletion(Actor *);
/* Selects Circus Charles hint dialogue from Starving, Itchy, and Wormy Charles event states, then returns the
 * actor to idle. */
void f_UpdateCircusCharlesHintDialogue(Actor *actor)
{
    u8 *g;
    s16 v;

    switch (actor->subState) {
    case 0:
        S16_AT(actor, 0x2E) = 0x1A9A;
        actor->renderKind = (actor->renderKind & 0xC0) | 0x80;
        if (g_PurifiedAreas & 0x80) {
            actor->y = -0xAA0;
        } else {
            actor->y = -0xA80;
        }
        actor->z = 0x243A;
        actor->rotY = 0;
        actor->subState++;
    case 1:
        if (f_TestAndQueueActorForRender(actor) == 0) {
            return;
        }
        if (actor->hitAngle == 3) {
            f_BeginCircusInteractionForResolvedState(1);
            if (f_CompleteUseTheSeesawEventIfResolved() == 0) {
                f_LoadActorScript(actor, D_8013F730);
                actor->subState = 2;
            } else {
                f_LoadActorScript(actor, D_800A3D18_u8Array);
                actor->subState = 3;
            }
            actor->step = 0;
            actor->scriptStatus = 2;
        }
        break;
    case 2:
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        if (actor->scriptStatus == 0xFF && f_StepActorYawTowardAngle(actor, 0, 0x100) != 0) {
            actor->subState = 0;
        }
        f_RunActorScriptInterpreter(actor);
        break;
    case 3:
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        if (actor->scriptStatus == 0xFF) {
            switch (actor->step) {
            case 0:
                actor->dialogue = 1;
                actor->step = 1;
                f_LoadActorScript(actor, D_801347B8);
                actor->scriptStatus = 2;
                break;
            case 1:
                g = (u8 *)&g_GameState;
                actor->unkBF = 0;
                if (g[0x1C9] & 1) {
                    actor->dialogue = 8;
                } else if (g[0xAC] == 0) {
                    actor->dialogue = 2;
                } else if (g[0xAC] != 0xFF) {
                    actor->dialogue = 3;
                } else if (g[0xAD] == 0) {
                    actor->dialogue = 4;
                } else if (g[0xAD] != 0xFF) {
                    actor->dialogue = 5;
                } else if (g[0xAE] == 0) {
                    actor->dialogue = 6;
                } else if (g[0xAE] != 0xFF) {
                    actor->dialogue = 7;
                } else {
                    g[0x1C9] |= 1;
                    actor->unkBF = 1;
                }
                if (actor->unkBF == 0) {
                    f_LoadActorScript(actor, D_801347A8);
                } else {
                    f_LoadActorScript(actor, D_801347C0);
                }
                actor->step = 2;
                actor->scriptStatus = 2;
                break;
            case 2:
                if (f_StepActorYawTowardAngle(actor, 0, 0x100) != 0) {
                    actor->subState = 1;
                }
                break;
            }
        }
        f_RunActorScriptInterpreter(actor);
        break;
    }
    f_AdvanceActorAnimationAndStoreCompletion(actor);
}

/* Lifecycle wrapper for the Circus NPC that gives Charles quest hints. */
void f_UpdateCircusCharlesHintGiverActor(Actor *actor) {
    u8 temp_v1;

    temp_v1 = actor->state;
    switch (temp_v1) {                              /* irregular */
    case 0:
        f_InitializeActorScript(actor, &D_8014005C, &D_800A3D18);
        actor->restAnimation = 0x17;
        f_SetActorAnimation(actor, 0x17, 0);
        actor->rotZ = 0;
        actor->rotX = 0;
        actor->rotY = 0;
        actor->state = (u8) (actor->state + 1);
        return;
    case 1:
        f_UpdateCircusCharlesHintDialogue(actor);
        if (actor->active != 0) {
            f_UpdateActorScaledOffsetModelTransforms(actor);
        }
        actor->hitAngle = 0;
        return;
    case 3:
        f_DestroyActor(actor);
        /* fallthrough */
    case 2:
        return;
    }
}

extern u8 g_EventLetsSeeTheClownCircus;
extern u8 D_800BFA2E;
extern u8 D_80134838[];
extern u8 D_80134808[];
/* Handles the clown's pre-show interaction and transition into the performance state. */
void f_UpdateCircusClownIntroduction(Actor *actor) {
    switch (actor->subState) {
    case 0:
        actor->rotY = 0;
        actor->restAnimation = 0x17;
        f_SetActorAnimation(actor, 0x17, 0);
        f_SnapCircusActorToGround(actor);
        actor->subState++;
    case 1:
        if (g_EventLetsSeeTheClownCircus != 0) {
            f_LoadActorScript(actor, D_80134838);
            actor->scriptStatus = 2;
            actor->step = 0;
            actor->subState = 3;
            break;
        }
        if (f_UpdateCircusNpcIdleAndCanInteract(actor) == 0) break;
        if (actor->hitAngle == 3) {
            actor->flags = 3;
            f_BeginCircusInteractionForResolvedState(3);
            f_LoadActorScript(actor, D_800A3D18_u8Array);
            actor->scriptStatus = 2;
            actor->step = 0;
            actor->subState = 2;
        }
        break;
    case 2:
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        f_AdvanceActorAnimationAndStoreCompletion(actor);
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            switch (actor->step) {
            case 0:
                if (f_CompleteUseTheSeesawEventIfResolved() == 0) {
                    f_LoadActorScript(actor, D_8013F780);
                } else {
                    actor->dialogue = 0;
                    f_LoadActorScript(actor, D_80134808);
                }
                actor->scriptStatus = 2;
                actor->step++;
                break;
            case 1:
                if (f_StepActorYawTowardAngle(actor, 0, 0x100) != 0) {
                    actor->flags = 9;
                    actor->subState = 1;
                }
                break;
            }
        }
        break;
    case 3:
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        f_AdvanceActorAnimationAndStoreCompletion(actor);
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            D_800BFA2E = 1;
            actor->step = 0;
            actor->subState = 0;
            actor->behaviour = 1;
        }
        break;
    }
}

typedef struct {
    s16 a;
    s16 b;
    s16 c;
    s16 d;
} ClownSV;
extern u8 g_EventLetsHelpTheClown;
extern u8 D_800BF9EB;
extern u8 D_80134884[];
extern u8 D_8013490C[];
extern u8 D_80134924[];
extern u8 D_80134944[];
extern u8 D_8013499C[];
extern u8 D_801349B4[];
extern u8 D_80134A8C[];
extern u8 D_80134A94[];
static inline void ClownBox(Actor *actor, s32 a1)
{
    ClownSV v;

    if ((u16)(actor->z - 0x2560) < 0x87F) {
        if (a1) {
            v.a = actor->x;
        } else {
            v.a = 0x25B2;
        }
        v.b = -0xA00;
        v.c = actor->z;
        f_DrawActorRoundShadow(&v, 0x60, 1);
    }
}
static inline s32 ClownNear(void)
{
    Tomba *tomba = g_Tomba;
    s16 d, e;

    if (tomba->subState != 2) {
        return 0;
    }
    d = tomba->x - 0x231C;
    if ((u16)(tomba->radius + d) > tomba->width + 0x708) {
        return 0;
    }
    e = tomba->z - 0x22FB;
    return tomba->width + 0xD48 >= (u16)(tomba->radius + e);
}
static inline void ClownArc(Actor *actor)
{
    u8 *g = D_800BF864_u8Ptr;
    u8 *q;

    f_AdvanceActorAlongVelocity(actor, 1);
    q = g + 0x60;
    if ((u16)(actor->z - 0x24A0) < 0x9FF) {
        actor->y = ((rsin(((actor->z - 0x24A0) << 11) / 0x9FE) << 7) >> 12) - 0xD0C;
        S16_AT(g, 0x60) = 1;
        U16_AT(q, 2) = actor->z;
        U16_AT(q, 4) = actor->y + 0x8C;
    } else {
        S16_AT(g, 0x60) = 0;
    }
}
static inline void ClownArcG(Actor *actor, u8 *g)
{
    u8 *q;

    f_AdvanceActorAlongVelocity(actor, 1);
    q = g + 0x60;
    if ((u16)(actor->z - 0x24A0) < 0x9FF) {
        actor->y = ((rsin(((actor->z - 0x24A0) << 11) / 0x9FE) << 7) >> 12) - 0xD0C;
        S16_AT(g, 0x60) = 1;
        U16_AT(q, 2) = actor->z;
        U16_AT(q, 4) = actor->y + 0x8C;
    } else {
        S16_AT(g, 0x60) = 0;
    }
}
static inline s32 ClownChance(u8 *tbl)
{
    return tbl[rand() & 7];
}
/* Large state machine for the clown performance/help sequence, including scripted dialogue, movement along
 * the circus arc, camera control, falls, rebounds, and presentation actors. */
void f_UpdateCircusClownPerformanceAndHelpSequence(Actor *actor) {
    u8 *g;
    u8 *q;
    u8 *p;
    s32 n;

    /* 0-3 the talk, 4-8 his number on the rope (D_800BF864 = the rope: + 0x60 on, + 0x64 height), 9 the fall, 10
     * after it */
    switch (actor->subState) {
    case 0: /* waiting on the ground */
        actor->flags = 9;
        actor->rotY = 0xC00;
        actor->unk47 = 0;
        actor->restAnimation = 0x17;
        f_SetActorAnimation(actor, 0x31, 0);
        if (g_EventLetsHelpTheClown == 1) {
            AS_S32(actor->unk14) = (s32)f_SpawnClownBall(actor, 0);
        }
        f_SnapCircusActorToGround(actor);
        actor->step = 0;
        actor->subState = 1;
    case 1:
        f_TestAndQueueActorForRender(actor);
        if (actor->hitAngle == 3) {
            actor->flags = 3;
            f_BeginCircusInteractionForResolvedState(3);
            f_LoadActorScript(actor, D_800A3CD0);
            actor->scriptStatus = 2;
            actor->step = 0;
            actor->subState = 2;
        }
        break;
    case 2: /* the talk: what he says depends on the events */
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            switch (actor->step) {
            case 0:
                if (f_CompleteUseTheSeesawEventIfResolved() == 0) {
                    actor->flags = 3;
                    f_LoadActorScript(actor, D_8013F730);
                    actor->step = 1;
                } else {
                    /* the first time, or trying again (unk47 = he fell without help) */
                    if (g_EventLetsHelpTheClown == 0) {
                        f_LoadActorScript(actor, D_80134884);
                    } else {
                        if (actor->unk47 == 0) {
                            actor->dialogue = 0xB;
                        } else {
                            actor->dialogue = 0xA;
                            actor->unk47 = 0;
                        }
                        f_LoadActorScript(actor, D_8013490C);
                    }
                    actor->step = 2;
                }
                actor->scriptStatus = 2;
                break;
            case 1:
                if (f_StepActorYawTowardAngle(actor, 0xC00, 0x100)) {
                    actor->flags = 9;
                    actor->subState = 1;
                }
                break;
            case 2: /* He climbs up. */
                actor->step = 0;
                actor->subState = 3;
                break;
            }
        }
        break;
    case 3: /* jump */
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        switch (actor->step) {
        case 0:
            actor->flags = 2;
            actor->contactSide = 0;
            f_LoadActorScript(actor, D_80134924);
            actor->scriptStatus = 2;
            actor->step++;
        case 1:
            f_RunActorScriptInterpreter(actor);
            if (actor->scriptStatus == 0xFF) {
                actor->flags = 9;
                actor->unkBF = 1;
                actor->velY = -0x3800;
                actor->unk50 = 0x280;
                actor->renderKind &= 0x3F;
                actor->step++;
            }
            break;
        case 2:
            actor->velY += actor->unk50;
            if (actor->velY >= -0x1DFF) {
                actor->velY = -0x1E00;
            }
            POS_Y(actor) += actor->velY << 8;
            if (S16_AT(actor, 0x32) < -0xDAC) {
                f_SetActorModelResources(actor, -1, 0);
                f_SetActorAnimation(actor, 0x19, 0);
                actor->step++;
            }
            break;
        case 3: /* lands on the rope */
            actor->velY += actor->unk50;
            POS_Y(actor) += actor->velY << 8;
            S16_AT(actor, 0x2E) += 0x18;
            if (S16_AT(actor, 0x2E) >= 0x26CA) {
                S16_AT(actor, 0x2E) = 0x26CA;
            }
            if (S16_AT(actor, 0x32) >= -0xCF8) {
                actor->renderKind = (actor->renderKind & 0xC0) | 0x80;
                f_SetActorModelResources(actor, 0xE, D_8014005C_u8Array);
                f_SetActorAnimation(actor, 0x17, 0);
                S16_AT(actor, 0x32) = -0xCF8;
                S16_AT(actor, 0x2E) = 0x26CA;
                /* the first time he says something more */
                if (g_EventLetsHelpTheClown != 0) {
                    actor->step++;
                } else {
                    f_LoadActorScript(actor, D_80134944);
                    actor->scriptStatus = 2;
                    actor->step = 5;
                }
            }
            break;
        case 4:
            if (f_StepActorYawTowardAngle(actor, 0, 0x100)) {
                f_RestorePreviousCameraMode();
                f_EndScriptedInteractionAudio();
                actor->step = 0;
                actor->subState = 4;
            }
            break;
        case 5:
            f_RunActorScriptInterpreter(actor);
            if (actor->scriptStatus == 0xFF) {
                f_RestorePreviousCameraMode();
                f_EndScriptedInteractionAudio();
                actor->step = 0;
                actor->subState = 4;
            }
            break;
        }
        break;
    case 4: /* up there */
        f_TestAndQueueActorForRender(actor);
        /* Tomba is near: his number starts. */
        if ((u16)(AS_U16(actor->z) - 0x2560) < 0x87F && ClownNear()) {
            ClownBox(actor, 0);
            actor->subState = 5;
            actor->step = 0;
            S16_AT(actor, 0x60) = 0;
            g = D_800BF864_u8Ptr;
            S16_AT(g, 0x60) = 1;
            break;
        }
        /* else he goes to the end and waits */
        switch (actor->step) {
        case 0:
            actor->flags = 1;
            actor->allocClass = 2;
            if (actor->z >= 0x2DDF) {
                actor->speed = -0xF00;
            } else {
                actor->speed = 0xF00;
            }
            actor->velX = 0;
            actor->velY = 0;
            actor->velZ = 0x100;
            actor->unkBF = 0;
            f_SetActorAnimationIfChanged(actor, 0x1D, 4);
            actor->step++;
        case 1:
            ClownArc(actor);
            if (actor->speed >= 0) {
                ClownBox(actor, 0);
                if (actor->z >= 0x2DDE) {
                    actor->z = 0x2DDE;
                    actor->step++;
                }
            } else {
                if (actor->z < 0x2DDF) {
                    actor->z = 0x2DDE;
                    actor->renderKind &= 0x3F;
                    actor->step++;
                }
            }
            break;
        case 2:
            ClownBox(actor, 0);
            g = D_800BF864_u8Ptr;
            S16_AT(g, 0x64) = U16_AT(actor, 0x32) + 0x8C;
            S16_AT(g, 0x60) = 1;
            break;
        }
        break;
    case 5: /* choose: walk to one side, or sway; never far from the middle */
        ClownBox(actor, 0);
        f_TestAndQueueActorForRender(actor);
        if (actor->z >= 0x2D16) {
            actor->speed = -0xF00;
            actor->subState = 6;
        } else if (actor->z < 0x2629) {
            actor->speed = 0xF00;
            actor->subState = 6;
        } else {
            if (ClownChance(D_80134A8C) == 0 || S16_AT(actor, 0x60) > 0) {
                if (ClownChance(D_80134A94) == 0) {
                    actor->speed = -0xF00;
                } else {
                    actor->speed = 0xF00;
                }
                n = 6;
                actor->subState = n;
            } else {
                actor->subState = 7;
            }
        }
        actor->step = 0;
        if (actor->subState == 7) {
            S16_AT(actor, 0x60)++;
        } else {
            S16_AT(actor, 0x60) = 0;
        }
        g = D_800BF864_u8Ptr;
        S16_AT(g, 0x60) = 1;
        break;
    case 6: /* walk along the rope for a while */
        ClownBox(actor, 0);
        f_TestAndQueueActorForRender(actor);
        if (!ClownNear()) {
            actor->subState = 4;
            actor->step = 0;
            g = D_800BF864_u8Ptr;
            S16_AT(g, 0x60) = 1;
            break;
        }
        if (actor->step == 0) {
            actor->timer = (rand() & 0x200) / 15 + 0x14;
            f_SetActorAnimationIfChanged(actor, 0x1D, 4);
            actor->step++;
        }
        ClownArc(actor);
        if ((u16)(AS_U16(actor->z) - 0x2561) >= 0x87D) {
            if (actor->z < 0x2561) {
                actor->z = 0x2560;
            } else {
                actor->z = 0x2DDE;
            }
            actor->subState = 5;
        } else {
            actor->timer--;
            if (actor->timer <= 0) {
                actor->step = 0;
                actor->subState = 5;
            }
        }
        break;
    case 7: /* sway, then maybe jump */
        ClownBox(actor, 0);
        f_TestAndQueueActorForRender(actor);
        if (!ClownNear()) {
            actor->subState = 4;
            actor->step = 0;
            g = D_800BF864_u8Ptr;
            S16_AT(g, 0x60) = 1;
            break;
        }
        switch (actor->step) {
        case 0:
            actor->timer = (rand() & 0xF) + 0x1E;
            actor->unk4E = 0;
            S16_AT(actor, 0x60) = U16_AT(actor, 0x32);
            actor->unk62 = 0x3000 / actor->timer;
            f_SetActorAnimationIfChanged(actor, 0x1E, 4);
            actor->step++;
            break;
        case 1:
            actor->unk4E += actor->unk62;
            S16_AT(actor, 0x32) = U16_AT(actor, 0x60) + (rsin(actor->unk4E) >> 6);
            break;
        }
        actor->timer--;
        if (actor->timer <= 0) {
            S16_AT(actor, 0x32) = U16_AT(actor, 0x60);
            if (ClownChance(D_80134A94) == 0) {
                n = 5;
            } else {
                f_PlaySoundEffect(0x87, 0, 0);
                n = 8;
            }
            actor->subState = n;
            actor->step = 0;
        }
        g = D_800BF864_u8Ptr;
        S16_AT(g, 0x64) = U16_AT(actor, 0x32) + 0x8C;
        S16_AT(g, 0x60) = 1;
        break;
    case 8: /* the jump */
        ClownBox(actor, 0);
        f_TestAndQueueActorForRender(actor);
        /* Tomba has touched him in the air: up he goes. */
        if (actor->contactSide != 0) {
            f_PlaySoundEffect(0x89, 0, 0);
            actor->flags = 2;
            actor->unkBF = 0;
            actor->allocClass = 9;
            actor->step = 0;
            actor->subState = 9;
            AS_S32(actor->linked) = f_SpawnScriptedPresentationActor(5, 0xC, 3);
            break;
        }
        /* without help he falls to the ground: start again */
        switch (actor->step) {
        case 0:
            actor->velY = -0x1800;
            actor->unkBF = 1;
            actor->unk50 = 0x280;
            f_SetActorAnimationIfChanged(actor, 0x1F, 4);
            actor->step++;
            break;
        case 1:
            if (actor->velY > 0) {
                actor->unkBF = 2;
                actor->step++;
            }
        case 2:
            S16_AT(actor, 0x2E) -= 0x10;
            if (S16_AT(actor, 0x2E) < 0x25B2) {
                S16_AT(actor, 0x2E) = 0x25B2;
            }
            actor->velY += actor->unk50;
            if (actor->velY >= 0x2001) {
                actor->velY = 0x2000;
            }
            POS_Y(actor) += actor->velY << 8;
            /* on the ground */
            if (S16_AT(actor, 0x32) >= -0xA90) {
                f_PlaySoundEffect(0x88, 0, 0);
                S16_AT(actor, 0x32) = -0xA90;
                S16_AT(actor, 0x2E) = 0x25B2;
                actor->flags = 9;
                actor->allocClass = 9;
                actor->velY = -0x1C00;
                actor->unkBF = 0;
                actor->unk47 = 1;
                actor->step = 0;
                actor->subState = 1;
                actor->renderKind = (actor->renderKind & 0xC0) | 0x80;
            }
            break;
        }
        break;
    case 9: /* thrown up */
        ClownBox(actor, 1);
        f_TestAndQueueActorForRender(actor);
        p = actor->linked;
        if (p != 0) {
            if (p[4] == 2) {
                p[4] = 3;
                AS_S32(actor->linked) = 0;
            }
        }
        g = D_800BF864_u8Ptr;
        q = g + 0x60;
        /* the camera follows him */
        switch (actor->step) {
        case 0:
            f_SetCameraMode(8);
            f_SetCameraFocusPosition(POS(actor));
            actor->unkBF = 1;
            actor->velY = -0x3800;
            actor->unk50 = 0x1C0;
            actor->step++;
            break;
        case 1:
            if (actor->velY >= 0) {
                f_SetActorModelResources(actor, -1, 0);
                f_SetActorAnimation(actor, 0x61, 0);
                actor->unkBF = 2;
                actor->step++;
            }
        case 2: /* falling on his back; he takes hold of the rope */
            actor->rotZ += 0x18;
            if (actor->rotZ >= 0x400) {
                actor->rotZ = 0x400;
            }
            actor->velY += actor->unk50;
            if (actor->velY >= 0x2001) {
                actor->velY = 0x2000;
            }
            POS_Y(actor) += actor->velY << 8;
            if (actor->unkBF == 2 && S16_AT(actor, 0x32) >= -0xC7F) {
                f_PlaySoundEffect(0xF, 0, 0);
                S16_AT(actor, 0x32) = -0xC80;
                actor->rotZ = 0x400;
                S16_AT(actor, 0x60) = 0x26A0 - U16_AT(actor, 0x2E);
                U16_AT(q, 2) = AS_U16(actor->z);
                actor->step++;
            }
            f_SetCameraFocusPosition(POS(actor));
            break;
        case 3: /* turns round it twice */
            actor->rotZ -= 0x80;
            if (actor->rotZ < -0x27FF) {
                actor->velY = -0x3800;
                actor->unk50 = 0x280;
                actor->rotZ = 0x800;
                actor->step++;
            } else if ((*(u16 *)0x1F80017C & 0x1F) == 0) {
                f_PlaySoundEffect(6, -2, -0x14);
            }
            S16_AT(q, 4) = (rcos(actor->rotZ) >> 6) - 0xC80;
            S16_AT(q, 0) = 1;
            S16_AT(actor, 0x2E) = 0x26A0 - ((rsin(actor->rotZ) * S16_AT(actor, 0x60)) >> 12);
            S16_AT(actor, 0x32) = U16_AT(q, 4) + ((rcos(actor->rotZ) * S16_AT(actor, 0x60)) >> 12);
            break;
        case 4: /* the last turn, faster */
            actor->rotZ -= 0x118;
            if (actor->rotZ < -0x2FFF) {
                actor->rotZ = 0x800;
                actor->step++;
            } else if ((*(u16 *)0x1F80017C & 7) == 0) {
                f_PlaySoundEffect(6, -2, -0x14);
            }
        case 5: /* lets go, and lands on it standing up */
            actor->velY += actor->unk50;
            if (actor->velY >= 0x2001) {
                actor->velY = 0x2000;
            }
            POS_Y(actor) += actor->velY << 8;
            if (actor->velY >= 0 && S16_AT(actor, 0x32) >= -0xD0C) {
                f_PlaySoundEffect(0xF, 0, 0);
                S16_AT(actor, 0x60) = 0;
                S16_AT(actor, 0x32) = -0xD0C;
                actor->unk62 = ((rsin(((actor->z - 0x24A0) << 11) / 0x9FE) << 7) >> 12) - 0xD0C;
                AS_S32(actor->resource) = g_FileTableEntry14;
                S32_AT(actor, 0x7C) = (s32)D_8014005C_u8Array;
                actor->rotZ = 0;
                f_SetActorAnimation(actor, 0x20, 0);
                actor->step = 6;
            }
            f_SetCameraFocusPosition(POS(actor));
            break;
        case 6: /* the rope sways */
            S16_AT(actor, 0x60) += 0x100;
            if (S16_AT(actor, 0x60) >= 0x3000) {
                S16_AT(actor, 0x60) = 0;
                actor->step++;
            }
            S16_AT(actor, 0x32) = AS_U16(actor->unk62) + (rsin(S16_AT(actor, 0x60)) >> 6);
            S16_AT(q, 4) = S16_AT(actor, 0x32) + 0x8C;
            S16_AT(q, 0) = 1;
            break;
        case 7: /* the sign has gone: he speaks */
            S16_AT(q, 0) = 1;
            if (AS_S32(actor->linked) == 0) {
                f_PlaySoundEffect(0x8A, 0, 0x3C);
                f_PlaySoundEffect(0x8A, 0, 0x3C);
                f_LoadActorScript(actor, D_8013499C);
                actor->scriptStatus = 2;
                actor->step = 0;
                actor->subState = 10;
            }
            break;
        }
        break;
    case 10: /* The way down, with a script; then his quest is done. */
        f_TestAndQueueActorForRender(actor);
        {
            u8 *gs = g_SceneState;
            s32 st;

            g = *(u8 **)(gs + 0x5C);
            st = actor->step;
            switch (st) {
            case 0:
                ClownBox(actor, 0);
                S16_AT(g, 0x60) = 1;
                f_RunActorScriptInterpreter(actor);
                if (actor->scriptStatus == 0xFF) {
                    D_800BF9EB = 0;
                    f_LoadActorScript(actor, D_801349B4);
                    actor->scriptStatus = 2;
                    actor->speed = 0xF00;
                    actor->velX = 0;
                    actor->velY = 0;
                    actor->velZ = 0x100;
                    f_SetActorAnimationIfChanged(actor, 0x1D, 4);
                    actor->step++;
                }
                break;
            case 1:
                ClownBox(actor, 0);
                f_RunActorScriptInterpreter(actor);
                ClownArcG(actor, *(u8 **)(gs + 0x5C));
                if (actor->z >= 0x2F9F) {
                    actor->renderKind = (actor->renderKind & 0xC0) | 0x80;
                    D_800BF9EB = 1;
                    actor->step++;
                }
                break;
            case 2:
                f_RunActorScriptInterpreter(actor);
                if (actor->scriptStatus == 0xFF) {
                    D_800BFA2E = 2;
                    actor->behaviour = 2;
                    actor->step = 0;
                    actor->subState = 0;
                }
                break;
            }
        }
        break;
    }
    actor->contactSide = 0;
    f_AdvanceActorAnimationAndStoreCompletion(actor);
}

extern u8 D_80134ACC[];
/* Handles clown mode 2 after the performance. It checks PigSuitKidProgress and the Use the Seesaw resolution,
 * runs the matching scripts, advances MysteryProgress where applicable, and commits ClownStuff mode 3 after
 * the final response. */
void f_UpdateCircusClownPostShowResponse(Actor *actor) {
    s32 s = actor->subState;
    switch (s) {
    case 0:
        actor->flags = 9;
        actor->restAnimation = 0x17;
        f_SetActorAnimation(actor, 0x17, 0);
        actor->x = 0x16A8;
        actor->y = -0xCDE;
        actor->z = 0x1EAA;
        actor->rotY = 0x800;
        f_SnapCircusActorToGround(actor);
        actor->step = 0;
        actor->subState++;
    case 1: {
        u8 *g;
        f_TestAndQueueActorForRender(actor);
        g = (u8 *)&g_GameState;
        if (g[0x168] == 0xA) {
            f_LoadActorScript(actor, D_800A3CD0);
            g[0x17B]++;
            actor->scriptStatus = 2;
            actor->step = 1;
            actor->subState++;
        } else if (actor->hitAngle == 3) {
            f_BeginCircusInteractionForResolvedState(3);
            if (f_CompleteUseTheSeesawEventIfResolved() == 0) {
                actor->flags = 3;
                f_LoadActorScript(actor, D_8013F730);
                actor->step = 0;
            } else {
                f_LoadActorScript(actor, D_800A3CD0);
                g[0x17B] = 0;
                g[0x168] = 0xA;
                actor->step = 1;
            }
            actor->scriptStatus = 2;
            actor->subState++;
        }
        break;
    }
    case 2:
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            switch (actor->step) {
            case 0:
                if (f_StepActorYawTowardAngle(actor, 0x800, 0x100) != 0) {
                    actor->flags = 9;
                    actor->subState = 1;
                }
                break;
            case 1:
                f_LoadActorScript(actor, D_80134ACC);
                actor->scriptStatus = s;
                actor->step = s;
                break;
            case 2:
                D_800BFA2E = 3;
                actor->behaviour = 3;
                actor->step = 0;
                actor->subState = 0;
                break;
            }
        }
        break;
    }
    f_AdvanceActorAnimationAndStoreCompletion(actor);
}

extern u8 D_80134CBC[];
extern u8 D_801347D8[];
/* Handles clown mode 3. It responds to interaction in interior 6, chooses follow-up dialogue from Use the
 * Seesaw and Clown Statue state, and advances to ClownStuff mode 4 after the Paon cutscene response finishes. */
void f_UpdateCircusClownInteriorSixDialogue(Actor *actor) {
    u8 *e;
    switch (actor->subState) {
    case 0:
        actor->flags = 9;
        actor->restAnimation = 0x17;
        actor->poolFlags |= 0x80;
        f_SetActorAnimation(actor, 0x17, 0);
        actor->x = 0x8A8;
        actor->y = -0xA88;
        actor->z = 0x1480;
        actor->rotY = 0x800;
        actor->step = 0;
        actor->subState++;
    case 1:
        if (D_800BFA2C != 0) {
            Actor *b;
            f_LoadActorScript(actor, D_80134CBC);
            b = actor;
            b->scriptStatus = 2;
            b->step = 0;
            b->subState = 3;
            f_TestAndQueueActorForRender(b);
            return;
        }
        e = (u8 *)g_SceneState_s8Array;
        if (e[0xE] == 0) return;
        if (e[0xF] != 6) return;
        f_TestAndQueueActorForRender(actor);
        if (actor->hitAngle == 3) {
            f_BeginCircusInteractionForResolvedState(1);
            f_LoadActorScript(actor, D_800A3D18_u8Array);
            actor->flags = 3;
            actor->scriptStatus = 2;
            actor->step = 0;
            actor->subState++;
        }
        break;
    case 2:
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            switch (actor->step) {
            case 0:
                if (f_CompleteUseTheSeesawEventIfResolved() == 0) {
                    f_LoadActorScript(actor, D_8013F780);
                } else {
                    if (g_EventAPigTribeClownStatue != 0) {
                        actor->dialogue = 0x1A;
                    } else {
                        actor->dialogue = 0x18;
                    }
                    f_LoadActorScript(actor, D_801347D8);
                }
                actor->scriptStatus = 2;
                actor->step++;
                break;
            case 1:
                if (f_StepActorYawTowardAngle(actor, 0x800, 0x100) != 0) {
                    actor->flags = 9;
                    actor->subState = 1;
                }
                break;
            }
        }
        break;
    case 3:
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            D_800BFA2E = 4;
            actor->behaviour = 4;
            actor->subState = 0;
        }
        break;
    }
    f_AdvanceActorAnimationAndStoreCompletion(actor);
}

extern u8 D_80134820[];
/* Handles clown mode 4 dialogue and idle presentation. Once Lift the Lid on the Well is complete, it
 * immediately changes ClownStuff and the actor to mode 5; otherwise dialogue depends on Use the Seesaw
 * resolution. */
void f_UpdateCircusClownBeforeWellLidCompletion(Actor *actor) {
    u8 *g = (u8 *)&g_GameState;
    if (g[0x6B] == 0xFF) {
        g[0x1BE] = 5;
        actor->radius = 0xC0;
        actor->width = 0x180;
        actor->subState = 0;
        actor->behaviour = 5;
        return;
    }
    switch (actor->subState) {
    case 0:
        actor->renderKind = 0x40;
        actor->radius = 0x180;
        actor->width = 0x300;
        actor->rotY = 0;
        actor->restAnimation = 0x17;
        actor->poolFlags &= 0x7F;
        f_SetActorAnimation(actor, 0x17, 0);
        actor->x = 0x1194;
        actor->y = -0xA88;
        actor->z = 0x1A2E;
        actor->rotY = 0;
        actor->subState++;
        break;
    case 1:
        f_TestAndQueueActorForRender(actor);
        if (actor->hitAngle == 3) {
            f_BeginCircusInteractionForResolvedState(1);
            f_LoadActorScript(actor, D_800A3D18_u8Array);
            actor->flags = 3;
            actor->scriptStatus = 2;
            actor->step = 0;
            actor->subState++;
        }
        break;
    case 2:
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            switch (actor->step) {
            case 0:
                if (f_CompleteUseTheSeesawEventIfResolved() == 0) {
                    f_LoadActorScript(actor, D_8013F780);
                } else {
                    actor->dialogue = 4;
                    f_LoadActorScript(actor, D_80134820);
                }
                actor->scriptStatus = 2;
                actor->step++;
                break;
            case 1:
                if (f_StepActorYawTowardAngle(actor, 0, 0x100) != 0) {
                    actor->flags = 9;
                    actor->subState = 1;
                }
                break;
            }
        }
        break;
    }
    f_AdvanceActorAnimationAndStoreCompletion(actor);
}

extern u8 D_80134CEC[];
extern u8 D_801347F0[];
/* Handles clown mode 5 after the well-lid milestone. It alternates idle interaction and bounded wandering,
 * selects dialogue based on Circus purification and Use the Seesaw resolution, and restores facing after a
 * scripted response. */
void f_UpdateCircusClownAfterWellLidCompletion(Actor *actor) {
    s32 one = 1;
    s32 t;
    switch (actor->subState) {
    case 0:
        actor->renderKind = 0x80;
        actor->unk14 = D_80134CEC;
        actor->contactSide = D_80134CEC[0];
        if (g_PurifiedAreas & 0x80) {
            actor->restAnimation = 0x32;
        } else {
            actor->restAnimation = 0x17;
        }
        f_SetActorAnimation(actor, 0x17, 0);
        actor->x = 0x264F;
        actor->y = -0xA88;
        actor->rotY = 0;
        actor->z = 0x2E37;
        f_SnapCircusActorToGround(actor);
        actor->step = 0;
        actor->subState++;
    case 1:
        if (f_TestAndQueueActorForRender(actor) != 0) {
            f_AdvanceActorAnimationAndStoreCompletion(actor);
            if (g_ScriptedInteractionMode == 0) {
                s32 r = actor->hitAngle;
                if (!(r & 2)) {
                    actor->flags = 3;
                    actor->step = 0;
                    actor->subState = 2;
                } else if ((t = r & 0xFF) == 3) {
                    f_BeginScriptedInteractionAudio(1, 1);
                    f_LoadActorScript(actor, D_800A3D18_u8Array);
                    actor->flags = t;
                    actor->scriptStatus = 2;
                    actor->step = 0;
                    actor->subState = t;
                }
            }
        }
        break;
    case 2:
        if (f_TestAndQueueActorForRender(actor) != 0) {
            f_AdvanceActorAnimationAndStoreCompletion(actor);
            if ((actor->hitAngle & 2) || g_ScriptedInteractionMode != 0) {
                actor->flags = 9;
                f_SetActorAnimationIfChanged(actor, actor->restAnimation, 8);
                actor->subState = one;
            } else {
                f_UpdateCircusNpcBoundedWander(actor);
            }
        }
        break;
    case 3:
        actor->active = one;
        f_QueueClass2Or9ActorForRender(actor);
        f_RunActorScriptInterpreter(actor);
        f_AdvanceActorAnimationAndStoreCompletion(actor);
        if (actor->scriptStatus == 0xFF) {
            t = actor->step;
            switch (t) {
            case 0:
                actor->unk47 = actor->rotY >> 4;
                if (!(g_PurifiedAreas & 0x80)) {
                    if (f_CompleteUseTheSeesawEventIfResolved() == 0) {
                        f_LoadActorScript(actor, D_8013F780);
                    } else {
                        actor->dialogue = 0x1C;
                        f_LoadActorScript(actor, D_801347D8);
                    }
                } else {
                    actor->dialogue = 0x1D;
                    f_LoadActorScript(actor, D_801347F0);
                }
                actor->scriptStatus = 2;
                actor->step++;
                break;
            case 1:
                if (f_StepActorYawTowardAngle(actor, actor->unk47 << 4, 0x100) != 0) {
                    actor->flags = 9;
                    actor->subState = t;
                }
                break;
            }
        }
        break;
    }
}

extern s32 g_FileTableEntry24;
extern u8 D_801317F8[];
extern u8 D_80131870[];
/* Lifecycle wrapper for the Circus clown; dispatches six persistent clown-state modes and updates model
 * transforms. */
void f_UpdateCircusClownActor(Actor *actor)
{
    switch (actor->state) {
    case 0:
        if (!(g_PurifiedAreas & 0x80)) {
            if (f_InitializeMultiPartActorModel(actor, 0xF, g_FileTableEntry24, D_801317F8) != 0) {
                break;
            }
            actor->radius = 0xC0;
            actor->width = 0x180;
            actor->heightOffset = 0x100;
            actor->height = 0x18C;
        } else {
            if (f_InitializeMultiPartActorModel(actor, 0xF, g_FileTableEntry24, D_80131870) != 0) {
                break;
            }
            actor->radius = 0x80;
            actor->width = 0x100;
            actor->heightOffset = 0xC0;
            actor->height = 0x140;
        }
        AS_S32(actor->resource) = g_FileTableEntry14;
        f_InitializeActorScript(actor, D_8014005C_u8Array, D_800A3D18_u8Array);
        actor->renderKind = 0x80;
        actor->flags = 9;
        S16_AT(actor, 0x58) = 0;
        S16_AT(actor, 0x54) = 0;
        actor->behaviour = D_800BFA2E;
        actor->state++;
        break;
    case 1:
        switch (actor->behaviour) {
        case 0:
            f_UpdateCircusClownIntroduction(actor);
            break;
        case 1:
            f_UpdateCircusClownPerformanceAndHelpSequence(actor);
            break;
        case 2:
            f_UpdateCircusClownPostShowResponse(actor);
            break;
        case 3:
            f_UpdateCircusClownInteriorSixDialogue(actor);
            break;
        case 4:
            f_UpdateCircusClownBeforeWellLidCompletion(actor);
            break;
        case 5:
            f_UpdateCircusClownAfterWellLidCompletion(actor);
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

s32 f_ClownPicksUpBallScriptStep(Actor *actor)
{
    f_SetActorAnimation(actor, 0x28, 8);
    AS_S32(actor->unk14) = f_SpawnClownBall(actor, 1);
    return 1;
}

s32 f_ClownThrowsBallScriptStep(Actor *actor)
{
    switch (actor->interaction) {
    case 0:
        (actor->unk14)[5] = 1;
        f_SetActorAnimation(actor, 0x19, 4);
        actor->interaction++;
        break;
    case 1:
        if ((actor->unk14)[0x5E] == 0) {
            return 1;
        }
        break;
    }
    return 0;
}

s32 f_TombaChangesOutfitScriptStep_80125BAC(u8 *a)
{
    Tomba *tomba = g_Tomba;

    switch (a[0x78]) {
    case 0:
        if (tomba->appearanceFlags & 0x180) {
            return 1;
        }
        D_800BF81E = 0;
        tomba->state = 4;
        tomba->subState = 0x21;
        tomba->step = 0;
        tomba->subStep = 0;
        D_1F80023C = S32_AT(tomba, 0x4);
        if (tomba->clothes == 0) {
            f_QueueItemMessage(0x10, 0);
        } else {
            f_QueueTwoPartPopupMessage(tomba->clothes, 0x10);
        }
        tomba->clothes = 0x10;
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

void f_MoveClownAlongTightrope(Actor *actor) {
    u8 *g = D_800BF864_u8Ptr;
    u8 *q;
    f_AdvanceActorAlongVelocity(actor, 1);
    q = g + 0x60;
    if ((u16)(actor->z - 0x24A0) < 0x9FF) {
        actor->y = ((rsin(((actor->z - 0x24A0) << 11) / 0x9FE) << 7) >> 12) - 0xD0C;
        S16_AT(g, 0x60) = 1;
        U16_AT(q, 2) = actor->z;
        U16_AT(q, 4) = actor->y + 0x8C;
    } else {
        S16_AT(g, 0x60) = 0;
    }
}

s32 f_IsTombaBelowTightrope(void)
{
    Tomba *tomba = g_Tomba;
    s16 d, e;

    if (tomba->subState != 2) {
        return 0;
    }
    d = tomba->x - 0x231C;
    if ((u16)(tomba->radius + d) > tomba->width + 0x708) {
        return 0;
    }
    e = tomba->z - 0x22FB;
    return tomba->width + 0xD48 >= (u16)(tomba->radius + e);
}

void f_DrawClownShadowOnGround(u8 *p, s32 a1)
{
    SV v;

    if ((u16)(*(u16 *)(p + 0x36) - 0x2560) < 0x87F) {
        if (a1) {
            v.a = *(s16 *)(p + 0x2E);
        } else {
            v.a = 0x25B2;
        }
        v.b = -0xA00;
        v.c = *(s16 *)(p + 0x36);
        f_DrawActorRoundShadow(&v, 0x60, 1);
    }
}

/* f_TestPaonForwardWall, inlined */
static inline s32 f_TestPaonForwardWall_inl(Actor *actor)
{
    s32 z = (-rsin(actor->rotY) * actor->radius) >> 12;
    s32 x = rcos(actor->rotY) * actor->radius;
    AreaSVec *v = &g_ScratchVectorA_AreaSVec;
    g_ScratchVectorA_AreaSVec.x = x >> 12;
    v->y = actor->height - actor->heightOffset;
    v->z = z;
    return f_ResolveMeshWallCollisions(POS(actor), v, 0) != 0;
}
s32 f_MovePaonForwardAndTestWall(Actor *actor, s32 f)
{
    s32 x = (rcos(actor->rotY) * actor->speed) >> 4;
    s32 z = rsin(actor->rotY) * actor->speed;
    POS_X(actor) += x;
    POS_Z(actor) -= z >> 4;
    if (f == 0) {
        return 0;
    }
    return f_TestPaonForwardWall_inl(actor);
}

/* Turns and moves the Circus Paon toward Tomba, returning near/mid/far status codes when distance reporting
 * is enabled. */
s32 f_UpdateCircusPaonApproach(Actor *actor, s32 b) {
    s16 dx;
    s16 dz;
    s32 ang;
    s32 d;
    s32 c;
    c = (u16)(g_TombaY_u16 + 0xCA8) >= 0x439;
    if (c) {
        return 3;
    }
    dx = g_TombaX_u16 - actor->x;
    dz = g_TombaZ_u16 - actor->z;
    ang = ratan2(-dz, dx) & 0xFFF;
    f_StepActorYawTowardAngle(actor, ang, 0x40);
    if (abs(actor->rotY - ang) < 0x80) {
        f_SetActorAnimationIfChanged(actor, 1, 4);
        if (U16_AT(actor->sequence, 2) == 0) {
            actor->velX = rcos(actor->rotY) >> 4;
            actor->velZ = rsin(-actor->rotY) >> 4;
            actor->speed = 0xC00;
            f_PushPaonOutOfPushableObjects(actor);
            f_MovePaonForwardAndTestWall(actor, 1);
        }
        if (f_PlayActorMotionSoundAtFrame(actor, (u8 *)&actor->unk68, 0x82) != 0) {
            f_StartControllerVibration(0, 0, 0xF1, 2);
        }
        if (b != 0) {
            d = SquareRoot0(dx * dx + dz * dz);
            if (d < 0x1F5) {
                if (U16_AT(actor->sequence, 2) == 0) {
                    f_PlaySoundEffect(0x82, 0, 0);
                    f_StartControllerVibration(0, 0, 0xF1, 2);
                    actor->unk68 = 0x80;
                }
                return 1;
            }
            if (d >= 0x384) {
                if (U16_AT(actor->sequence, 2) == 0) {
                    f_PlaySoundEffect(0x82, 0, 0);
                    f_StartControllerVibration(0, 0, 0xF1, 2);
                    actor->unk68 = 0x80;
                }
                return 2;
            }
        }
    } else {
        f_SetActorAnimationIfChanged(actor, 0, 4);
    }
    return 0;
}

extern u8 g_Tomba_action;
/* Returns true when the Circus Paon is facing and within roughly 0x1F5 units of Tomba. */
s32 f_IsCircusPaonNearTomba(Actor *actor)
{
    s16 dz;
    s16 dx;
    s32 d;

    if (g_ScriptedInteractionMode == 0 && g_Tomba_action != 6) {
        {
            s16 *rs_p0 = &g_TombaZ_s8Array;
            s16 *rs_p1 = &g_TombaX_s8Array;
            dz = (*rs_p0) - actor->z;
            dx = (*rs_p1) - actor->x;
        }
        d = actor->rotY - (ratan2(-dz, dx) & 0xFFF);
        d = abs(d);
        if (d < 0x80) {
            f_SetActorAnimationIfChanged(actor, 1, 4);
            if (SquareRoot0(dx * dx + dz * dz) < 0x1F5) {
                return 1;
            }
        }
    }
    return 0;
}

extern u8 D_80134D00[];
extern u8 D_80134D28[];
void f_UpdatePaonInWellCutscene(Actor *actor) {
    u8 *g;
    s32 t;
    f_AdvanceActorAnimationAndStoreCompletion(actor);
    switch (actor->subState) {
    case 0:
        g = g_SceneState;
        if (g[0xE] != 0 && g[0xF] == 6) {
            f_MarkAndQueueActorForRenderByClass(actor);
            if ((g_FrameCounter & 0x7F) == 0) {
                if (rand() & 1) {
                    f_PlaySoundEffect(0x83, 0, 0);
                }
            }
            t = D_800BFA2C;
            if (t == 2) {
                f_LoadActorScript(actor, D_80134D00);
                actor->scriptStatus = t;
                actor->subState++;
            }
        }
        break;
    case 1:
        f_MarkAndQueueActorForRenderByClass(actor);
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            actor->subStep = 0;
            actor->subState++;
        }
        break;
    case 2:
        f_MarkAndQueueActorForRenderByClass(actor);
        f_UpdateCircusPaonApproach(actor, 0);
        if (actor->x >= 0xCE5) {
            D_800BFA2C = 4;
            actor->subState++;
        }
        break;
    case 3:
        f_MarkAndQueueActorForRenderByClass(actor);
        f_UpdateCircusPaonApproach(actor, 0);
        if (g_InteriorTransitionGate == 1) {
            actor->subState++;
        }
        break;
    case 4:
        if (D_800BFA2C == 5) {
            actor->x = 0xFA0;
            actor->z = 0x1A2C;
            f_LoadActorScript(actor, D_80134D28);
            actor->scriptStatus = 2;
            actor->subState++;
        } else if ((g_FrameCounter & 0x1F) == 0 && U16_AT(actor->sequence, 2) == 0) {
            f_PlaySoundEffect(0x82, 0, 0);
            f_StartControllerVibration(0, 0, 0xF1, 2);
            actor->unk68 = 0x80;
        }
        break;
    case 5:
        f_MarkAndQueueActorForRenderByClass(actor);
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            actor->behaviour = 1;
            actor->subState = 0;
        }
        break;
    }
}

extern s16 g_TombaY;
extern u8 D_800BFAE6;
extern u8 D_800E7EE1;
extern u8 D_800A3CF0[];
extern u8 D_80134D58[];
extern u8 D_80134D64[];
static inline s32 PaonLure(Actor *actor)
{
    s16 dx;
    s16 dz;

    if (!(g_Tomba_appearanceFlags_s16 & 0x8200) && g_TombaY >= -0xABD) {
        dx = g_TombaX_u16 - actor->x;
        dz = g_TombaZ_u16 - actor->z;
        if (SquareRoot0(dx * dx + dz * dz) < 0x384) {
            return 1;
        }
    }
    return 0;
}
/* Controls the Paon Grass lure, Paon movement, camera sequence, item removal, and Lift the Lid on the Well
 * event-state bits. */
void f_UpdateCircusPaonAtWellActor(Actor *actor)
{
    s32 n;
    u8 *m;
    u8 *q;
    s32 r;

    /* inside an interior it starts again */
    if (g_InsideWeaponlessInterior != 0) {
        actor->subState = 0;
        return;
    }
    f_TestAndQueueActorForRender(actor);
    switch (actor->subState) {
    case 0: /* at its place by the well */
        S16_AT(actor, 0x2E) = 0x143C;
        S16_AT(actor, 0x32) = -0xA10;
        S16_AT(actor, 0x36) = 0x1AE0;
        S16_AT(actor, 0x56) = 0;
        actor->subState++;
    case 1: /* waits for Tomba with the Paon Grass */
        if (D_800BFAE6 == 0) {
            break;
        }
        if (!PaonLure(actor)) {
            break;
        }
        if (S16_AT(actor, 0x2E) == 0x143C && S16_AT(actor, 0x36) == 0x1AE0) {
            f_PlaySoundEffect(0x83, 0, 0);
        }
        { u8 *g = (u8 *)&g_GameState; g[0x6B] |= 2; }
        actor->step = 0;
        actor->subState++;
        break;
    case 2: /* follows the grass */
        if (g_ScriptedInteractionMode != 0 || D_800E7EE1 != 0 || D_1F80027A != 0) {
            f_SetActorAnimationIfChanged(actor, 0, 4);
            break;
        }
        r = f_UpdateCircusPaonApproach(actor, 1);
        /* far enough: the scene of the well */
        if (S16_AT(actor, 0x36) >= 0x33F4) {
            *(u8 **)(D_800BF860_u8Ptr + 0x10) = actor;
            f_BeginScriptedInteractionAudio(1, 1);
            f_LoadActorScript(actor, D_800A3CF0);
            actor->scriptStatus = 2;
            actor->step = 0;
            actor->subState = 4;
            break;
        }
        /* r: 1 it has reached him, 2 he has gone, 3 it has gone out of its limits */
        switch (r) {
        case 1:
            f_PlaySoundEffect(0x83, 0, 0);
            f_SetActorAnimationIfChanged(actor, 4, 4);
            actor->step = 0;
            actor->subState = 3;
            break;
        case 2:
            { u8 *g = (u8 *)&g_GameState; g[0x6B] &= 0xFD; }
            f_SetActorAnimationIfChanged(actor, 0, 4);
            actor->subState = 1;
            break;
        case 3:
            if (g_ScriptedInteractionMode != 0) {
                break;
            }
            { u8 *g = (u8 *)&g_GameState; g[0x6B] &= 0xFD; }
            f_BeginScriptedInteractionAudio(1, 2);
            f_SetActorAnimationIfChanged(actor, 0, 4);
            f_SetCameraMode(8);
            f_SetCameraFocusPosition(POS(actor));
            actor->step = 0;
            actor->subState = 5;
            break;
        }
        break;
    case 3: /* it eats the grass */
        m = D_800BF860_u8Ptr;
        r = actor->step;
        switch (r) {
        case 0:
            n = actor->animationDone;
            if (n != 1) {
                break;
            }
            if (!f_IsCircusPaonNearTomba(actor)) {
                f_SetActorAnimationIfChanged(actor, 0, 4);
                actor->subState = n;
                break;
            }
            { u8 *g = (u8 *)&g_GameState; g[0x6B] &= 0xFD; }
            f_BeginScriptedInteractionAudio(1, 2);
            f_SetActorAnimationIfChanged(actor, 3, 4);
            *(u8 **)(m + 0x10) = actor;
            m[6] = 0;
            m[5] = n;
            actor->step++;
            break;
        case 1: /* The item is gone; it goes back. */
            if (actor->animationDone != 1) {
                break;
            }
            if (g_TombaCutsceneControl == 0) {
                break;
            }
            f_RemoveItemWithoutMessage(0x32, 1);
            m[4] = 3;
            f_SetActorAnimationIfChanged(actor, 0, 4);
            actor->step++;
            break;
        case 2:
            if (f_StepActorYawTowardAngle(actor, ratan2(S16_AT(actor, 0x36) - 0x1888, 0x1194 - S16_AT(actor, 0x2E)) & 0xFFF, 0x10) == 0) {
                break;
            }
            g_InteriorTransitionGate = 2;
            actor->step++;
            break;
        case 3: /* in the dark: Tomba out of the way, and the paon in its place */
            if (g_InteriorTransitionGate != 0) {
                break;
            }
            if (g_TombaX_s8Array < 0x1770 && g_TombaZ_s8Array < 0x1D4C) {
                Tomba *tomba = g_Tomba;
                S16_AT(tomba, 0x2E) = 0x1770;
                S16_AT(tomba, 0x36) = 0x1A2C;
            }
            f_SetCameraMode(7);
            f_SetCameraTransform(g_CameraState_u8Array, D_80134D58);
            S16_AT(actor, 0x2E) = 0x143C;
            S16_AT(actor, 0x32) = -0xA10;
            S16_AT(actor, 0x36) = 0x1AE0;
            S16_AT(actor, 0x56) = 0;
            g_InteriorTransitionGate = 1;
            actor->timer = 0;
            actor->step++;
            break;
        case 4: /* the camera shows it for a second */
            if (g_InteriorTransitionGate != 0) {
                break;
            }
            actor->timer++;
            if (actor->timer < 0x1F) {
                break;
            }
            f_RestorePreviousCameraMode();
            f_EndScriptedInteractionAudio();
            actor->step = 0;
            actor->subState = 1;
            break;
        }
        break;
    case 4: /* at the end of the way: it helps with the lid */
        f_RunActorScriptInterpreter(actor);
        switch (actor->step) {
        case 0:
            if (actor->scriptStatus != 0xFF) {
                break;
            }
            actor->flags = 2;
            f_LoadActorScript(actor, D_80134D64);
            actor->scriptStatus = 2;
            actor->step++;
            break;
        case 1:
            if (actor->scriptStatus != 0xFF) {
                break;
            }
            S16_AT(actor, 0x2E) = 0x65A;
            S16_AT(actor, 0x32) = -0xA00;
            S16_AT(actor, 0x36) = 0x14D4;
            S16_AT(actor, 0x56) = 0;
            actor->subState = 0;
            actor->behaviour = 0;
            actor->poolFlags |= 0x80;
            break;
        }
        break;
    case 5: /* out of its limits: back to its place, the same way */
        switch (actor->step) {
        case 0:
            if (f_StepActorYawTowardAngle(actor, ratan2(S16_AT(actor, 0x36) - 0x1888, 0x1194 - S16_AT(actor, 0x2E)) & 0xFFF, 0x10) == 0) {
                break;
            }
            g_InteriorTransitionGate = 2;
            actor->step++;
            break;
        case 1:
            q = g_SceneState;
            if (q[7] != 0) {
                break;
            }
            g_CameraState_u8Array[0x64] = 7;
            f_SetCameraTransform(g_CameraState_u8Array, D_80134D58);
            S16_AT(actor, 0x2E) = 0x143C;
            S16_AT(actor, 0x32) = -0xA10;
            S16_AT(actor, 0x36) = 0x1AE0;
            S16_AT(actor, 0x56) = 0;
            actor->timer = 0;
            q[7] = 1;
            actor->step++;
            break;
        case 2:
            if (g_InteriorTransitionGate != 0) {
                break;
            }
            actor->timer++;
            if (actor->timer < 0x1F) {
                break;
            }
            f_RestorePreviousCameraMode();
            f_EndScriptedInteractionAudio();
            actor->step = 0;
            actor->subState = 1;
            break;
        }
        break;
    }
    f_AdvanceActorAnimationAndStoreCompletion(actor);
}

extern u8 D_80131BC0[];
extern u8 D_80140DC8[];
void f_UpdateFlyingPaonActor(Actor *actor)
{
    u8 *g;

    switch (actor->state) {
    case 0:
        g = g_FileTable;
        if (f_InitializeMultiPartActorModel(actor, 0xA, *(s32 *)(g + 0x74), D_80131BC0) != 0) {
            break;
        }
        AS_S32(actor->resource) = *(s32 *)(g + 0x78);
        f_InitializeActorScript(actor, D_80140DC8, D_800A3D18_u8Array);
        actor->restAnimation = 0;
        f_SetActorAnimationIfChanged(actor, 0, 0);
        actor->flags = 3;
        actor->radius = 0x120;
        actor->width = 0x240;
        actor->heightOffset = 0x180;
        actor->height = 0x190;
        actor->renderKind = 0;
        if (D_800BF9D7 != 3) {
            actor->behaviour = 0;
        } else {
            actor->behaviour = 1;
        }
        actor->unk68 = 0x80;
        actor->state++;
        break;
    case 1:
        switch (actor->behaviour) {
        case 0:
            f_UpdatePaonInWellCutscene(actor);
            break;
        case 1:
            f_UpdateCircusPaonAtWellActor(actor);
            break;
        }
        if (actor->active != 0) {
            f_UpdateActorScaledOffsetModelTransforms(actor);
            f_DrawFlyingPaonShadow(actor);
        }
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

void f_StartPaonWingFlapEffects(void *arg0) {
    if (U16_AT(VOIDP_AT(arg0, 0x38), 2) == 0) {
        f_PlaySoundEffect(0x82, 0, 0);
        f_StartControllerVibration(0, 0, 0xF1, 2);
        S16_AT(arg0, 0x68) = 0x80;
    }
}

s32 f_IsTombaOutsidePaonHeight(void) {
    return (u32) ((*(u16 *)0x1F800162 + 0xCA8) & 0xFFFF) >= 0x439U;
}

s32 f_TestPaonForwardWall(u8 *a)
{
    s32 z = (-rsin(*(s16 *)(a + 0x56)) * *(s16 *)(a + 0x80)) >> 12;
    s32 x = rcos(*(s16 *)(a + 0x56)) * *(s16 *)(a + 0x80);
    AreaSVec *v = &g_ScratchVectorA_AreaSVec;
    g_ScratchVectorA_AreaSVec.x = x >> 12;
    v->y = *(s16 *)(a + 0x86) - *(s16 *)(a + 0x84);
    v->z = z;
    return f_ResolveMeshWallCollisions(a + 0x2C, v, 0) != 0;
}

s32 f_IsTombaNearPaonAtWell(u8 *a)
{
    if (!(g_Tomba_appearanceFlags_s16 & 0x8200)) {
        if (g_TombaY >= -0xABD) {
            s16 dx = g_TombaX_s8Array - *(s16 *)(a + 0x2E);
            s16 dz = g_TombaZ_s8Array - *(s16 *)(a + 0x36);
            if (SquareRoot0(dx * dx + dz * dz) < 0x384) {
                return 1;
            }
        }
    }
    return 0;
}

s32 f_WaitPaonAtWellScriptStep(u8 *p)
{
    switch (p[0x78]) {
    case 0:
        D_800BF860_u8Ptr = p;
        D_800BFA2C = 0xF;
        p[0x78]++;
        goto end;
    case 1:
        if (D_800BFA2C == 0x11) {
            return 1;
        }
    end:
    default:
        return 0;
    }
}

extern u8 D_80134DCC[];
void f_UpdateThrownItemBetweenHandsActor(Actor *actor) {
    u8 *b;
    s32 st;
    s32 t;
    st = actor->state;
    switch (st) {
    case 0:
        actor->state = 1;
        AS_S32(actor->resource) = g_FileTableEntry10_s32;
        actor->renderMode = 0;
        actor->renderKind = 0x10;
        actor->unk5A = 0;
        actor->partFrame = 0;
        actor->spriteClut = 0;
        f_StartActorTimedFrameSequence(actor, D_8013FF68, D_80134DCC[actor->subtype - 1]);
        actor->unk47 = 0;
        actor->flags = 2;
        actor->behaviour = actor->subtype & 1;
        break;
    case 1:
        if (g_InsideWeaponlessInterior == 0) {
            actor->state = 3;
            break;
        }
        f_AdvanceActorTimedFrameSequence(actor);
        actor->active = st;
        f_QueueClass2Or9ActorForRender(actor);
        b = actor->linked;
        switch (actor->subState) {
        case 0:
            f_SetThrownItemArc(actor, 0);
            actor->subState++;
        case 1:
            if (f_StepThrownItemArc(actor, 0) != 0) {
                if (b[0xBF] == 3) {
                    actor->state = 2;
                } else {
                    actor->subState++;
                }
            }
            break;
        case 2:
            f_SetThrownItemArc(actor, 1);
            if (actor->behaviour != 0) {
                f_PlaySoundEffect(0xF, 0x18, -0x1E);
            } else {
                f_PlaySoundEffect(0xF, 0x11, -0x1E);
            }
            actor->behaviour ^= 1;
            actor->subState++;
        case 3:
            if (f_StepThrownItemArc(actor, 1) != 0) {
                if (b[0xBF] == 3) {
                    actor->state = 2;
                } else {
                    actor->subState = 0;
                }
            }
            break;
        }
        break;
    case 2:
        b = actor->linked;
        U16_AT(b, 0x40)--;
        actor->state = 3;
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

s32 f_StepThrownItemArc(Actor *actor, s32 mode) {
    actor->x = actor->unk60;
    actor->y = actor->unk62;
    actor->z = actor->unk64;
    actor->velY += actor->unk50;
    actor->timer--;
    if (mode == 0) {
        actor->x += actor->timer * actor->unk66 / 16;
        actor->y += actor->timer * actor->unk68 / 16;
        actor->z += actor->timer * actor->unk6A / 16;
        actor->y -= rsin(actor->velY) >> 7;
    } else {
        actor->x += actor->timer * actor->unk66 / 64;
        actor->y += actor->timer * actor->unk68 / 64;
        actor->z += actor->timer * actor->unk6A / 64;
        actor->y -= rsin(actor->velY) >> 4;
    }
    return actor->timer == 0;
}

void f_UpdateThrownItemBetweenHandsActor();
s32 f_SpawnThrownItemBetweenHands(Actor *actor, s32 b)
{
    Actor *p = f_AllocateActor(actor, 0, 2, 0x56);

    if (p != NULL) {
        p->callback = f_UpdateThrownItemBetweenHandsActor;
        p->poolFlags |= 0x80;
        p->x = *(s16 *)(actor->parts[4] + 0x2C);
        p->y = *(s16 *)(actor->parts[4] + 0x30);
        p->z = *(s16 *)(actor->parts[4] + 0x34);
        p->subtype = b;
        return 1;
    }
    return 0;
}

void f_SetThrownItemArc(Actor *actor, s32 n) {
    u8 *b = actor->linked;
    s32 i, j;
    u8 *p;
    u8 *q;
    if (n == 0) {
        j = 4;
        i = 7;
        actor->timer = 0x10;
        actor->unk50 = 0x80;
    } else {
        j = 7;
        i = 4;
        actor->timer = 0x40;
        actor->unk50 = 0x20;
    }
    p = b + i * 4;
    actor->velY = 0;
    actor->unk60 = U16_AT(PTR_AT(p, 0xC0), 0x2C);
    actor->unk62 = U16_AT(PTR_AT(p, 0xC0), 0x30);
    actor->unk64 = U16_AT(PTR_AT(p, 0xC0), 0x34);
    q = b + j * 4;
    actor->unk66 = U16_AT(PTR_AT(q, 0xC0), 0x2C) - actor->unk60;
    actor->unk68 = U16_AT(PTR_AT(q, 0xC0), 0x30) - actor->unk62;
    actor->unk6A = U16_AT(PTR_AT(q, 0xC0), 0x34) - actor->unk64;
}

extern u8 D_800A3D08[];
extern u8 D_80134FDC[];
/* Updates the NPC associated with the Circus clothes locker and selects progression-sensitive
 * dialogue.\n\nEvent ownership atlas: script starts 0x88 Yan of the Hidden Village. */
void f_UpdateCircusLockerNpcDialogue(Actor *actor) {
    if (actor->subtype == 1 && D_800BF9D5 == 3) {
        do { actor->x = 0x1D5B; } while (0);
        actor->y = -0xABA;
        actor->z = 0x39EC;
        actor->subtype = 0;
    }
    switch (actor->subState) {
    case 0:
        if (f_UpdateCircusNpcIdleAndCanInteract(actor) == 0) break;
        if (actor->hitAngle != 3) break;
        actor->flags = 3;
        f_BeginScriptedInteractionAudio(1, 1);
        f_LoadActorScript(actor, D_800A3D08);
        actor->scriptStatus = 2;
        actor->step = 0;
        actor->subState++;
        break;
    case 1:
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        f_AdvanceActorAnimationAndStoreCompletion(actor);
        if (actor->scriptStatus == 0xFF) {
            switch (actor->step) {
            case 0:
                { u8 *g = (u8 *)&g_GameState;
                if (g[0x68] == 0) actor->dialogue = 0xB;
                else if (g[0x68] != 0xFF) actor->dialogue = 0xC;
                else if ((g[0x254] | g[0x255]) == 0) actor->dialogue = 0xD;
                else if (g[0xC4] != 0xFF) actor->dialogue = 0xF;
                else if (g[0x6D] != 0xFF) actor->dialogue = 0x10;
                else actor->dialogue = 0x11; }
                f_LoadActorScript(actor, D_80134FDC);
                actor->scriptStatus = 2;
                actor->step++;
                break;
            case 1:
                if (f_StepActorYawTowardAngle(actor, 0, 0x100) != 0) {
                    actor->flags = 9;
                    actor->subState = 0;
                }
                break;
            }
        }
        f_RunActorScriptInterpreter(actor);
        break;
    }
}

extern u8 D_80131A50[];
extern u8 D_80134E04[];
s32 f_SnapCircusActorToGround(Actor *a);
s32 f_UpdateCircusNpcIdleAndCanInteract(Actor *a0);
/* Lifecycle wrapper for the NPC associated with the Circus clothes locker. */
void f_UpdateCircusLockerNpcActor(Actor *actor)
{
    u8 *g;

    switch (actor->state) {
    case 0:
        g = g_FileTable;
        if (f_InitializeMultiPartActorModel(actor, 0xF, *(s32 *)(g + 0x70), D_80131A50) != 0) {
            break;
        }
        AS_S32(actor->resource) = *(s32 *)(g + 0x38);
        f_InitializeActorScript(actor, D_8014005C_u8Array, D_800A3D18_u8Array);
        actor->renderKind = 0x40;
        actor->flags = 9;
        S16_AT(actor, 0x80) = 0x80;
        S16_AT(actor, 0x82) = 0x100;
        S16_AT(actor, 0x84) = 0xC0;
        S16_AT(actor, 0x86) = 0x17A;
        actor->subtype = 1;
        if (D_800BF9D5 == 0) {
            actor->behaviour = 0;
        } else {
            actor->behaviour = 1;
        }
        f_SnapCircusActorToGround(actor);
        actor->rotZ = 0;
        actor->rotY = 0;
        actor->rotX = 0;
        actor->restAnimation = 0x35;
        f_SetActorAnimation(actor, 0x35, 0);
        actor->hitAngle = 0;
        actor->state++;
        break;
    case 1:
        switch (actor->behaviour) {
        case 0:
            if (D_800BF9D5 == 3) {
                actor->subState = 0;
                actor->behaviour = 1;
                break;
            }
            switch (actor->subState) {
            case 0:
                if (f_UpdateCircusNpcIdleAndCanInteract(actor) != 0 && actor->hitAngle == 3) {
                    f_BeginScriptedInteractionAudio(1, 1);
                    f_LoadActorScript(actor, D_80134E04);
                    actor->scriptStatus = 2;
                    actor->subState++;
                }
                break;
            case 1:
                actor->active = 1;
                f_QueueClass2Or9ActorForRender(actor);
                f_AdvanceActorAnimationAndStoreCompletion(actor);
                if (actor->scriptStatus == 0xFF) {
                    actor->subState = 0;
                    actor->behaviour = 1;
                    actor->subtype = 1;
                }
                f_RunActorScriptInterpreter(actor);
                break;
            }
            break;
        case 1:
            f_UpdateCircusLockerNpcDialogue(actor);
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

extern u8 D_800BFA45;
s32 f_CheckBasketWomanQuestScriptStep(void)
{
    if (D_800BFA45 & 2) {
        return 3;
    }
    return 2;
}

extern u8 D_800BF9D8;
extern u8 D_8013501C[];
extern u8 D_8013503C[];
void f_UpdatePigSuitKidStage0(Actor *actor) {
    s32 s = actor->subState;
    switch (s) {
    case 0:
        actor->flags = 3;
        actor->radius = 0xA0;
        actor->width = 0x140;
        actor->rotY = 0;
        actor->restAnimation = 0x2A;
        f_SetActorAnimation(actor, 0x2A, 0);
        f_SnapCircusActorToGround(actor);
        actor->step = 0;
        if (D_800BF9D8 == 0) {
            actor->subState = 1;
        } else {
            actor->subState = 2;
        }
        break;
    case 1:
        switch (actor->step) {
        case 0:
            f_TestAndQueueActorForRender(actor);
            if (D_800BF9D8 == s) {
                f_LoadActorScript(actor, D_8013501C);
                actor->scriptStatus = 2;
                actor->step++;
            }
            break;
        case 1:
            actor->active = s;
            f_QueueClass2Or9ActorForRender(actor);
            f_RunActorScriptInterpreter(actor);
            if (actor->scriptStatus == 0xFF) {
                actor->step = 0;
                actor->subState = 2;
            }
            break;
        }
        break;
    case 2: {
        u8 *g = (u8 *)&g_GameState;
        if (g[0x6A] == 0xFF) {
            actor->behaviour = 1;
            actor->step = 0;
            actor->subState = 0;
            return;
        }
        switch (actor->step) {
        case 0:
            f_TestAndQueueActorForRender(actor);
            if (g[0x168] == 8) {
                f_LoadActorScript(actor, D_8013503C);
                actor->scriptStatus = s;
                actor->step++;
            }
            break;
        case 1:
            actor->active = 1;
            f_QueueClass2Or9ActorForRender(actor);
            f_RunActorScriptInterpreter(actor);
            if (actor->scriptStatus == 0xFF) {
                actor->step = 0;
            }
            break;
        }
        break;
    }
    }
    f_AdvanceActorAnimationAndStoreCompletion(actor);
}

extern u8 D_8013504C[];
void f_UpdatePigSuitKidStage1(Actor *actor) {
    u8 *g;
    switch (actor->subState) {
    case 0:
        f_SetActorPartModel(AS_S32(actor->parts[1]), 0x22, 0xF);
        actor->flags = 3;
        actor->radius = 0x80;
        actor->width = 0x100;
        actor->restAnimation = 0x15;
        f_SetActorAnimation(actor, 0x15, 0);
        f_SnapCircusActorToGround(actor);
        actor->subState++;
    case 1:
        f_TestAndQueueActorForRender(actor);
        g = (u8 *)&g_GameState;
        if (g[0x168] == 0xA) {
            g[0x17B]++;
            f_LoadActorScript(actor, D_8013504C);
            actor->scriptStatus = 2;
            actor->unk47 = 0;
            actor->step = 0;
            actor->subState++;
        }
        break;
    case 2:
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            actor->behaviour = 2;
            actor->step = 0;
            actor->subState = 0;
        } else if (actor->animation == 0xA) {
            if (*(u16 *)(actor->sequence + 4) == 2) {
                if (actor->unk47 == 0) {
                    actor->unk47 = 1;
                    f_PlaySoundEffect(0, 0, 0);
                }
            } else {
                actor->unk47 = 0;
            }
        }
        break;
    }
    f_AdvanceActorAnimationAndStoreCompletion(actor);
}

extern u8 D_8013500C[];
void f_UpdatePigSuitKidInRoom6(Actor *actor) {
    u8 *g;
    if (D_800BF9D7 >= 2) {
        actor->behaviour = 3;
        actor->subState = 0;
        return;
    }
    switch (actor->subState) {
    case 0:
        f_SetActorPartModel(AS_S32(actor->parts[1]), 0x22, 0xF);
        actor->flags = 9;
        actor->restAnimation = 0x15;
        actor->poolFlags |= 0x80;
        f_SetActorAnimation(actor, 0x15, 0);
        actor->x = 0x8B3;
        actor->y = -0xA70;
        actor->z = 0x165D;
        actor->rotY = 0x800;
        actor->step = 0;
        actor->subState++;
    case 1:
        g = g_SceneState;
        if (g[0xE] == 0 || g[0xF] != 6) return;
        f_TestAndQueueActorForRender(actor);
        if (actor->hitAngle == 3) {
            f_BeginScriptedInteractionAudio(1, 1);
            f_LoadActorScript(actor, D_800A3D18_u8Array);
            actor->flags = 3;
            actor->scriptStatus = 2;
            actor->step = 0;
            actor->subState++;
        }
        break;
    case 2:
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            switch (actor->step) {
            case 0:
                actor->dialogue = 0x19;
                f_LoadActorScript(actor, D_8013500C);
                actor->scriptStatus = 2;
                actor->step++;
                break;
            case 1:
                if (f_StepActorYawTowardAngle(actor, 0x800, 0x100) != 0) {
                    actor->flags = 9;
                    actor->subState = 1;
                }
                break;
            }
        }
        break;
    }
    f_AdvanceActorAnimationAndStoreCompletion(actor);
}

extern u8 D_801350EC[];
extern u8 D_80134FF4[];
void f_UpdatePigSuitKidWandering(Actor *actor) {
    s32 one = 1;
    s32 t;
    u8 *g;
    switch (actor->subState) {
    case 0:
        f_SetActorPartModel(AS_S32(actor->parts[1]), 0x22, 0xF);
        actor->flags = 9;
        actor->unk14 = D_801350EC;
        actor->poolFlags &= 0x7F;
        actor->contactSide = D_801350EC[0];
        actor->restAnimation = 0x15;
        f_SetActorAnimation(actor, 0x15, 0);
        actor->x = 0x25A5;
        actor->y = -0xA70;
        actor->rotY = 0;
        actor->z = 0x2A8F;
        f_SnapCircusActorToGround(actor);
        actor->step = 0;
        actor->subState++;
    case 1:
        if (D_800BF9D7 == 3) {
            actor->x = 0x2762;
            actor->z = 0x2ED7;
            actor->subState = 0;
            actor->behaviour = 4;
            break;
        }
        if (f_TestAndQueueActorForRender(actor) != 0) {
            f_AdvanceActorAnimationAndStoreCompletion(actor);
            if (g_ScriptedInteractionMode == 0) {
                s32 r = actor->hitAngle;
                if (!(r & 2)) {
                    actor->flags = 3;
                    actor->step = 0;
                    actor->subState = 2;
                } else if ((t = r & 0xFF) == 3) {
                    actor->unk47 = actor->rotY >> 4;
                    f_BeginScriptedInteractionAudio(1, 1);
                    f_LoadActorScript(actor, D_800A3D18_u8Array);
                    actor->flags = t;
                    actor->scriptStatus = 2;
                    actor->step = 0;
                    actor->subState = t;
                }
            }
        }
        break;
    case 2:
        if (D_800BF9D7 == 3) {
            actor->x = 0x2762;
            actor->z = 0x2ED7;
            actor->subState = 0;
            actor->behaviour = 4;
            break;
        }
        if (f_TestAndQueueActorForRender(actor) != 0) {
            f_AdvanceActorAnimationAndStoreCompletion(actor);
            if ((actor->hitAngle & 2) || g_ScriptedInteractionMode != 0) {
                actor->flags = 9;
                f_SetActorAnimationIfChanged(actor, actor->restAnimation, 8);
                actor->subState = one;
            } else {
                f_UpdateCircusNpcBoundedWander(actor);
            }
        }
        break;
    case 3:
        actor->active = one;
        f_QueueClass2Or9ActorForRender(actor);
        f_RunActorScriptInterpreter(actor);
        f_AdvanceActorAnimationAndStoreCompletion(actor);
        if (actor->scriptStatus == 0xFF) {
            t = actor->step;
            switch (t) {
            case 0:
                g = (u8 *)&g_GameState;
                if (g[0x3E] == 0 || g[0xCC] == 0xFF) {
                    actor->dialogue = 0x1B;
                    f_LoadActorScript(actor, D_8013500C);
                } else {
                    actor->dialogue = 0;
                    f_LoadActorScript(actor, D_80134FF4);
                }
                actor->scriptStatus = 2;
                actor->step++;
                break;
            case 1:
                if (f_StepActorYawTowardAngle(actor, actor->unk47 << 4, 0x100) != 0) {
                    actor->flags = 9;
                    actor->subState = t;
                }
                break;
            }
        }
        break;
    }
}

void f_UpdatePigSuitKidStage4(Actor *actor) {
    switch (actor->subState) {
    case 0:
        f_SetActorPartModel(AS_S32(actor->parts[1]), 0x22, 0xF);
        actor->flags = 9;
        actor->restAnimation = 0x15;
        actor->poolFlags &= 0x7F;
        f_SetActorAnimation(actor, 0x15, 0);
        actor->step = 0;
        actor->rotY = 0;
        actor->subState++;
        f_SnapCircusActorToGround(actor);
    case 1:
        if (D_800BF9D7 != 3) {
            actor->x = 0x25A5;
            actor->z = 0x2A8F;
            actor->behaviour = 3;
            actor->subState = 0;
            break;
        }
        if (f_TestAndQueueActorForRender(actor) == 0) break;
        f_AdvanceActorAnimationAndStoreCompletion(actor);
        if (g_ScriptedInteractionMode != 0) break;
        if (actor->hitAngle == 3) {
            actor->flags = 3;
            actor->unk47 = actor->rotY >> 4;
            f_BeginScriptedInteractionAudio(1, 1);
            f_LoadActorScript(actor, D_800A3D18_u8Array);
            actor->scriptStatus = 2;
            actor->step = 0;
            actor->subState = 2;
        }
        break;
    case 2:
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        f_RunActorScriptInterpreter(actor);
        f_AdvanceActorAnimationAndStoreCompletion(actor);
        if (actor->scriptStatus == 0xFF) {
            switch (actor->step) {
            case 0:
                actor->dialogue = 0x1B;
                f_LoadActorScript(actor, D_8013500C);
                actor->scriptStatus = 2;
                actor->step++;
                break;
            case 1:
                if (f_StepActorYawTowardAngle(actor, actor->unk47 << 4, 0x100) != 0) {
                    actor->flags = 9;
                    actor->subState = 1;
                }
                break;
            }
        }
        break;
    }
}

extern u8 D_801319D8[];
void f_UpdatePigSuitKidActor(Actor *actor)
{
    u8 *g;
    u8 *st;

    switch (actor->state) {
    case 0:
        g = g_FileTable;
        if (f_InitializeMultiPartActorModel(actor, 0xF, *(s32 *)(g + 0x88), D_801319D8) != 0) {
            break;
        }
        AS_S32(actor->resource) = *(s32 *)(g + 0x38);
        f_InitializeActorScript(actor, D_8014005C_u8Array, D_800A3D18_u8Array);
        actor->renderKind = 0x40;
        actor->radius = 0x80;
        actor->width = 0x100;
        actor->heightOffset = 0xA0;
        actor->height = 0x111;
        st = (u8 *)&g_GameState;
        actor->rotZ = 0;
        actor->rotX = 0;
        if (st[0x6A] != 0xFF) {
            actor->behaviour = 0;
        } else if (st[0x69] != 0xFF) {
            actor->behaviour = 1;
        } else {
            actor->behaviour = 2;
        }
        actor->hitAngle = 0;
        actor->state++;
        break;
    case 1:
        switch (actor->behaviour) {
        case 0:
            f_UpdatePigSuitKidStage0(actor);
            break;
        case 1:
            f_UpdatePigSuitKidStage1(actor);
            break;
        case 2:
            f_UpdatePigSuitKidInRoom6(actor);
            break;
        case 3:
            f_UpdatePigSuitKidWandering(actor);
            break;
        case 4:
            f_UpdatePigSuitKidStage4(actor);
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

extern u8 D_80135118[];
extern u8 D_80135198[];
extern u8 D_80135328[];
void f_UpdatePigElderBeforeQuest(Actor *actor) {
    s32 s;
    if (g_EventLetsHelpTheClown == 0xFF) {
        actor->step = 0;
        actor->subState = 0;
        actor->behaviour = 1;
        return;
    }
    s = actor->subState;
    switch (s) {
    case 0:
        actor->flags = 9;
        actor->rotY = 0x800;
        f_SnapCircusActorToGround(actor);
        actor->step = 0;
        actor->subState++;
    case 1:
        if (f_UpdateCircusNpcIdleAndCanInteract(actor) == 0) break;
        if (actor->hitAngle == 3) {
            f_BeginCircusInteractionForPigSuitState(3);
            if (f_CompleteUseTheSeesawEventIfWearingPigSuit() == 0) {
                f_LoadActorScript(actor, D_80135118);
                actor->step = 0;
            } else {
                f_LoadActorScript(actor, D_800A3CD0);
                if (D_800BF9D8 == 0) {
                    actor->step = 1;
                } else {
                    actor->step = 3;
                }
            }
            actor->scriptStatus = 2;
            actor->subState++;
        }
        break;
    case 2:
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        f_AdvanceActorAnimationAndStoreCompletion(actor);
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            switch (actor->step) {
            case 0:
                if (f_StepActorYawTowardAngle(actor, 0x800, 0x100) != 0) {
                    actor->subState = 1;
                }
                break;
            case 1:
                f_LoadActorScript(actor, D_80135198);
                actor->scriptStatus = s;
                actor->step = s;
                break;
            case 2:
                actor->step = 0;
                actor->subState = 1;
                break;
            case 3:
                f_LoadActorScript(actor, D_80135328);
                actor->scriptStatus = s;
                actor->step = s;
                break;
            }
        }
        break;
    }
}

extern u8 D_8013535C[];
void f_UpdatePigElderAtWell(Actor *actor) {
    u8 *g;
    switch (actor->subState) {
    case 0:
        actor->flags = 9;
        actor->x = 0x1675;
        actor->y = -0xD0C;
        actor->z = 0x1D78;
        actor->rotY = 0x8FC;
        f_SnapCircusActorToGround(actor);
        actor->step = 0;
        actor->subState++;
    case 1:
        f_TestAndQueueActorForRender(actor);
        g = (u8 *)&g_GameState;
        if (g[0x168] == 0xA) {
            g[0x17B]++;
            f_LoadActorScript(actor, D_8013535C);
            actor->scriptStatus = 2;
            actor->step = 1;
            actor->subState++;
        } else if (actor->hitAngle == 3) {
            f_BeginCircusInteractionForPigSuitState(3);
            if (f_CompleteUseTheSeesawEventIfWearingPigSuit() == 0) {
                actor->flags = 3;
                f_LoadActorScript(actor, D_80135118);
                actor->step = 0;
            } else {
                f_LoadActorScript(actor, D_8013535C);
                g[0x17B] = 0;
                g[0x168] = 0xA;
                actor->step = 1;
            }
            actor->scriptStatus = 2;
            actor->subState++;
        }
        break;
    case 2:
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            switch (actor->step) {
            case 0:
                if (f_StepActorYawTowardAngle(actor, 0x8FC, 0x100) != 0) {
                    actor->flags = 9;
                    actor->subState = 1;
                }
                break;
            case 1:
                actor->behaviour = 2;
                actor->step = 0;
                actor->subState = 0;
                break;
            }
        }
        break;
    }
    f_AdvanceActorAnimationAndStoreCompletion(actor);
}

extern u8 D_80135168[];
extern u8 D_801353F4[];
void f_UpdatePigElderInRoomA(Actor *actor) {
    u8 *e;
    s32 v;
    switch (actor->subState) {
    case 0:
        actor->flags = 9;
        actor->x = 0xF90;
        actor->y = -0xF54;
        actor->z = 0x2544;
        actor->rotY = 0;
        actor->step = 0;
        actor->poolFlags |= 0x80;
        actor->subState++;
    case 1:
        e = (u8 *)g_SceneState_s8Array;
        if (e[0xE] == 0) break;
        if (e[0xF] != 0xA) break;
        if (f_UpdateCircusNpcIdleAndCanInteract(actor) == 0) break;
        if (actor->hitAngle == 3) {
            actor->flags = 3;
            f_BeginCircusInteractionForPigSuitState(1);
            f_LoadActorScript(actor, D_800A3D18_u8Array);
            actor->scriptStatus = 2;
            actor->step = 0;
            actor->subState++;
        }
        break;
    case 2:
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        f_AdvanceActorAnimationAndStoreCompletion(actor);
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            switch (actor->step) {
            case 0:
                if (f_CompleteUseTheSeesawEventIfWearingPigSuit() == 0) {
                    f_LoadActorScript(actor, D_80135168);
                } else {
                    u8 *g = (u8 *)&g_GameState;
                    if (g[0x6C] != 0xFF) {
                        actor->dialogue = 0;
                    } else {
                        f_GetTravelRegionPlaces(5, &v);
                        if (f_TestWarpDestinationUnlocked(v) == 0) {
                            actor->dialogue = 0x1D;
                        } else if (g[0xC1] == 0xFF) {
                            actor->dialogue = 0x20;
                        } else {
                            actor->dialogue = 0x1E;
                        }
                    }
                    f_LoadActorScript(actor, D_801353F4);
                }
                actor->scriptStatus = 2;
                actor->step++;
                break;
            case 1:
                if (f_StepActorYawTowardAngle(actor, 0, 0x100) != 0) {
                    actor->flags = 9;
                    actor->subState = 1;
                }
                break;
            }
        }
        break;
    }
}

extern u8 D_80131AC8[];
void f_UpdatePigElderActor(Actor *actor)
{
    u8 *g;
    u8 *st;

    switch (actor->state) {
    case 0:
        g = g_FileTable;
        if (f_InitializeMultiPartActorModel(actor, 0x10, *(s32 *)(g + 0x54), D_80131AC8) != 0) {
            break;
        }
        f_SetActorPartModel(*(u8 **)((u8 *)actor + ((actor->partCount - 1) << 2) + 0xC0), 0x15, 0xF);
        AS_S32(actor->resource) = *(s32 *)(g + 0x38);
        f_InitializeActorScript(actor, D_8014005C_u8Array, D_800A3D18_u8Array);
        actor->renderKind = 0x40;
        actor->radius = 0x90;
        actor->width = 0x120;
        actor->heightOffset = 0xC0;
        actor->height = 0x120;
        actor->rotZ = 0;
        actor->rotX = 0;
        actor->restAnimation = 0x22;
        f_SetActorAnimation(actor, 0x22, 0);
        st = (u8 *)&g_GameState;
        if (st[0x6A] != 0xFF) {
            actor->behaviour = 0;
        } else if (st[0x69] != 0xFF) {
            actor->behaviour = 1;
        } else {
            actor->behaviour = 2;
        }
        actor->hitAngle = 0;
        actor->state++;
        break;
    case 1:
        switch (actor->behaviour) {
        case 0:
            f_UpdatePigElderBeforeQuest(actor);
            break;
        case 1:
            f_UpdatePigElderAtWell(actor);
            break;
        case 2:
            f_UpdatePigElderInRoomA(actor);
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

s32 f_SetPigElderAnimationSet(Actor *actor)
{
    if (actor->scriptCommand & 0x8000) {
        AS_S32(actor->resource) = g_FileTableEntry4;
        VOIDP_AT(actor, 0x7C) = D_80017FE8;
    } else {
        AS_S32(actor->resource) = g_FileTableEntry14;
        VOIDP_AT(actor, 0x7C) = D_8014005C_u8Array;
    }
    f_SetActorAnimation(actor, actor->scriptCommand & 0x7FFF, 0);
    return 1;
}

/* Gets the first item/index associated with pause-menu equipment group 5 (0x0D) and tail-calls
 * f_TestWarpDestinationUnlocked. Returns unlocked-warp mask bit 13; this helper does not test inventory
 * quantity. */
void f_IsWarpDestination13Unlocked(void) {
    s32 sp10;

    f_GetTravelRegionPlaces(5, &sp10);
    f_TestWarpDestinationUnlocked(sp10);
}

extern u8 D_8013543C[];
extern u8 D_801355D4[];
/* Runs the Pig Tribe resident's mode before A Pig Tribe Clown Statue advances. Interaction is available in
 * interior 10, begins Pig Suit state 1, can complete Use the Seesaw only through the wearing-Pig-Suit
 * resolver, and drives a scripted hide/reveal plus interior-transition-6 sequence before advancing the
 * resident to the next mode. */
void f_UpdatePigTribeResidentBeforeClownStatue(Actor *actor)
{
    u8 *e;

    switch (actor->subState) {
    case 0: /* his place */
        actor->rotY = 0x400;
        actor->x = 0x1004;
        actor->y = -0xF54;
        actor->z = 0x2B60;
        actor->step = 0;
        actor->poolFlags |= 0x80;
        actor->subState++;
    case 1: /* a talk in interior 10; the other one only with the Pig Suit on */
        e = g_SceneState;
        if (e[0xE] != 0 && e[0xF] == 0xA && f_UpdateCircusNpcIdleAndCanInteract(actor) != 0 && actor->hitAngle == 3) {
            f_BeginCircusInteractionForPigSuitState(1);
            if (f_CompleteUseTheSeesawEventIfWearingPigSuit() == 0) {
                f_LoadActorScript(actor, D_80135118);
                actor->step = 0;
            } else {
                f_LoadActorScript(actor, D_800A3CF0);
                actor->subStep = 0;
                actor->step = 1;
            }
            actor->scriptStatus = 2;
            actor->subState++;
        }
        break;
    case 2: /* the talk */
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        f_AdvanceActorAnimationAndStoreCompletion(actor);
        f_RunActorScriptInterpreter(actor);
        switch (actor->step) {
        case 0:
            if (actor->scriptStatus == 0xFF) {
                if (f_StepActorYawTowardAngle(actor, 0x400, 0x100) != 0) {
                    actor->subState = 1;
                }
            }
            break;
        case 1:
            /* with the suit: Tomba hides */
            if (actor->scriptStatus == 0xFF) {
                switch (actor->subStep) {
                case 0:
                    f_LoadActorScript(actor, D_8013543C);
                    actor->scriptStatus = 2;
                    actor->subStep++;
                    break;
                case 1: {
                    u8 *g = g_Tomba;
                    g[5] = 0x21;
                    g[6] = 0;
                    actor->subStep++;
                    break;
                }
                case 2: /* The other section: he comes out dressed. */
                    g_InteriorTransition_u8 = 6;
                    D_800E7EEA = 0x202A;
                    actor->subStep = 0;
                    actor->step++;
                    break;
                }
            }
            break;
        case 2:
            /* the picture is dark, then clear again */
            switch (actor->subStep) {
            case 0:
                if (g_InteriorTransitionGate == 1) {
                    actor->subStep = 1;
                }
                break;
            case 1: {
                u8 *g = g_Tomba;
                g[1] = 1;
                if (g_InteriorTransitionGate == 0) {
                    S16_AT(g, 0x6A) = 0;
                    f_LoadActorScript(actor, D_801355D4);
                    actor->scriptStatus = 2;
                    actor->subStep = 0;
                    actor->step++;
                } else {
                    u8 *q = g_CurrentScriptActor;
                    u16 x = g_TombaX_u16;
                    u16 z = g_TombaZ_u16;
                    S16_AT(q, 0x4E) = x - 0xC8;
                    S16_AT(q, 0x52) = z;
                }
                break;
            }
            }
            break;
        case 3: /* the last lines, and his next mode */
            g_Tomba_active = 1;
            if (actor->scriptStatus == 0xFF) {
                actor->subState = 0;
                actor->behaviour = 1;
            }
            break;
        }
        break;
    }
}

extern u8 D_8013577C[];
extern u8 D_80135764[];
/* Runs the resident while the Clown Statue event has advanced but Lift the Lid on the Well is not complete.
 * It immediately switches to the after-well mode once that event reaches -1; otherwise dialogue branches on
 * the Pig-Suit seesaw resolver and Paon Grass ownership. */
void f_UpdatePigTribeResidentBeforeWellLid(Actor *actor) {
    u8 *g = (u8 *)&g_GameState;
    if (g[0x6B] == 0xFF) {
        actor->behaviour = 2;
        actor->subState = 0;
        return;
    }
    switch (actor->subState) {
    case 0:
        actor->x = 0x13BA;
        actor->y = -0xF54;
        actor->z = 0x3034;
        actor->rotY = 0;
        actor->step = 0;
        actor->poolFlags &= 0x7F;
        actor->subState++;
    case 1:
        if (f_UpdateCircusNpcIdleAndCanInteract(actor) == 0) break;
        if (actor->hitAngle == 3) {
            actor->flags = 3;
            f_BeginCircusInteractionForPigSuitState(1);
            f_LoadActorScript(actor, D_800A3D18_u8Array);
            actor->scriptStatus = 2;
            actor->step = 0;
            actor->subState++;
        }
        break;
    case 2:
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        f_AdvanceActorAnimationAndStoreCompletion(actor);
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            switch (actor->step) {
            case 0:
                if (f_CompleteUseTheSeesawEventIfWearingPigSuit() == 0) {
                    f_LoadActorScript(actor, D_80135168);
                } else if (g[0x276] == 0) {
                    f_LoadActorScript(actor, D_8013577C);
                } else {
                    actor->dialogue = 0x17;
                    f_LoadActorScript(actor, D_80135764);
                }
                actor->scriptStatus = 2;
                actor->step++;
                break;
            case 1:
                if (f_StepActorYawTowardAngle(actor, 0, 0x100) != 0) {
                    actor->flags = 9;
                    actor->subState = 1;
                }
                break;
            }
        }
        break;
    }
}

s32 f_GiveItem34ToResidentScriptStep(Actor *actor)
{
    switch (actor->interaction) {
    case 0:
        f_StartTombaScriptedAnimation(g_Tomba, 0xCF, 2);
        actor->unk14 = f_SpawnHandedOverProp(actor, 1);
        actor->interaction++;
        break;
    case 1:
        if (g_TombaCutsceneControl != 0) {
            f_SetActorAnimation(actor, 0x12, 4);
            actor->interaction++;
        }
        break;
    case 2:
        if ((actor->sequence)[4] != 0) {
            f_RemoveItemWithoutMessage(0x34, 1);
            f_QueueItemMessage(0x34, 4);
            (actor->unk14)[0x5E] = 2;
            f_StartTombaScriptedAnimation(g_Tomba, 2, 4);
            actor->interaction++;
        }
        break;
    case 3:
        if (actor->animationDone != 1) {
            return 0;
        }
        f_SetActorAnimation(actor, 0x24, 4);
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

extern u8 D_80135810[];
/* Runs the Pig Tribe resident after Lift the Lid on the Well but before A Pig Tribe Clown Statue completes.
 * It begins Pig Suit state 4, selects scripts through the wearing-Pig-Suit seesaw resolver, and changes the
 * resident to the completed-statue mode after the two-script sequence. */
void f_UpdatePigTribeResidentAfterWellLid(u8 *a) {
    switch (a[5]) {
    case 0:
        S16_AT(a, 0x56) = 0x400;
        S16_AT(a, 0x2E) = 0x1528;
        S16_AT(a, 0x32) = -0xF54;
        S16_AT(a, 0x40) = 0;
        S16_AT(a, 0x36) = 0x3280;
        a[6] = 0;
        a[5]++;
    case 1:
        if (f_UpdateCircusNpcIdleAndCanInteract(a) == 0) break;
        if (a[0x2B] == 3) {
            S16_AT(a, 0x40) = 0;
            f_BeginCircusInteractionForPigSuitState(4);
            if (f_CompleteUseTheSeesawEventIfWearingPigSuit() == 0) {
                f_LoadActorScript(a, D_80135118);
                a[6] = 0;
            } else {
                f_LoadActorScript(a, D_800A3CF0);
                a[7] = 0;
                a[6] = 1;
            }
            a[0x70] = 2;
            a[5]++;
        }
        break;
    case 2:
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        f_AdvanceActorAnimationAndStoreCompletion(a);
        f_RunActorScriptInterpreter(a);
        switch (a[6]) {
        case 0:
            if (a[0x70] == 0xFF && f_StepActorYawTowardAngle(a, 0x400, 0x100) != 0) {
                a[5] = 1;
            }
            break;
        case 1:
            if (a[0x70] == 0xFF) {
                f_LoadActorScript(a, D_80135810);
                a[0x70] = 2;
                a[6]++;
            }
            break;
        case 2:
            if (a[0x70] == 0xFF) {
                a[0x5E] = 3;
                a[5] = 0;
            }
            break;
        }
        if (S16_AT(a, 0x40) != 0) {
            if (++S16_AT(a, 0x40) >= 0x1F4) {
                S16_AT(a, 0x40) = 0;
            }
        }
        break;
    }
}

void f_IsWarpDestination13Unlocked(void);
/* state of the clown statue quest, inlined */
static inline u8 f_GetClownStatueQuestStage(void) {
    u8 *g = (u8 *)&g_GameState;
    u8 x;
    if (g[0x6D] == 0xFF) {
        return 2;
    }
    x = g[0x57];
    x |= g[0x5F];
    x |= g[0x66];
    x |= g[0x74];
    if (x == 0xFF) {
        return 1;
    }
    return 0;
}
/* Runs completed-statue dialogue in interior 10. After resolving Use the Seesaw through Pig Suit state 1, it
 * selects dialogue parameter 0x1C when warp destination 13 is locked; otherwise parameters 0x1F, 0x21, or
 * 0x22 are selected from Evil Earth/Water/Flame/Ice/Ghost Pig event bytes. Exact script meanings remain
 * unresolved. */
void f_UpdatePigTribeResidentAfterClownStatue(Actor *actor) {
    u8 *e;
    switch (actor->subState) {
    case 0:
        actor->rotY = 0x400;
        actor->x = 0x1004;
        actor->y = -0xF54;
        actor->z = 0x2B60;
        actor->step = 0;
        actor->poolFlags |= 0x80;
        actor->subState++;
    case 1:
        e = (u8 *)g_SceneState_s8Array;
        if (e[0xE] == 0) break;
        if (e[0xF] != 0xA) break;
        if (f_UpdateCircusNpcIdleAndCanInteract(actor) == 0) break;
        if (actor->hitAngle == 3) {
            actor->flags = 3;
            f_BeginCircusInteractionForPigSuitState(1);
            f_LoadActorScript(actor, D_800A3D18_u8Array);
            actor->scriptStatus = 2;
            actor->step = 0;
            actor->subState++;
        }
        break;
    case 2:
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        f_AdvanceActorAnimationAndStoreCompletion(actor);
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            switch (actor->step) {
            case 0:
                if (f_CompleteUseTheSeesawEventIfWearingPigSuit() == 0) {
                    f_LoadActorScript(actor, D_80135168);
                } else {
                    if (((s32 (*)())f_IsWarpDestination13Unlocked)() == 0) {
                        actor->dialogue = 0x1C;
                    } else {
                        switch (f_GetClownStatueQuestStage()) {
                        case 0:
                            actor->dialogue = 0x1F;
                            break;
                        case 1:
                            actor->dialogue = 0x21;
                            break;
                        default:
                            actor->dialogue = 0x22;
                            break;
                        }
                    }
                    f_LoadActorScript(actor, D_80135764);
                }
                actor->scriptStatus = 2;
                actor->step++;
                break;
            case 1:
                if (f_StepActorYawTowardAngle(actor, 0x400, 0x100) != 0) {
                    actor->flags = 9;
                    actor->subState = 1;
                }
                break;
            }
        }
        break;
    }
}

/* Lifecycle wrapper for the Circus Pig Tribe resident. It exists after Let's See the Clown Circus is
 * complete, initializes the multipart model/script, then selects behavior from A Pig Tribe Clown Statue and
 * Lift the Lid on the Well: pre-statue, pre-well, after-well, or completed-statue dialogue. */
void f_UpdateCircusPigTribeResidentActor(Actor *actor)
{
    u8 *g;
    u8 *st;
    u8 v;
    s32 k;

    switch (actor->state) {
    case 0:
        st = (u8 *)&g_GameState;
        v = st[0x69];
        if (v != 0xFF) {
            break;
        }
        g = g_FileTable;
        if (f_InitializeMultiPartActorModel(actor, 0x10, *(s32 *)(g + 0x54), D_80131AC8) != 0) {
            break;
        }
        f_SetActorPartModel(*(u8 **)((u8 *)actor + ((actor->partCount - 1) << 2) + 0xC0), 0x15, 0xF);
        AS_S32(actor->resource) = *(s32 *)(g + 0x38);
        f_InitializeActorScript(actor, D_8014005C_u8Array, D_800A3D18_u8Array);
        actor->renderKind = 0x40;
        actor->flags = 9;
        actor->radius = 0x90;
        actor->width = 0x120;
        actor->heightOffset = 0xC0;
        actor->height = 0x120;
        actor->rotZ = 0;
        actor->rotX = 0;
        actor->restAnimation = 0x22;
        f_SetActorAnimation(actor, 0x22, 0);
        if (st[0x6C] == 0) {
            actor->behaviour = 0;
        } else {
            if (st[0x6C] == v) {
                k = 3;
            } else if (st[0x6B] == v) {
                k = 2;
            } else {
                actor->behaviour = 1;
                goto done;
            }
            actor->behaviour = k;
        }
    done:
        actor->hitAngle = 0;
        actor->state++;
        break;
    case 1:
        switch (actor->behaviour) {
        case 0:
            f_UpdatePigTribeResidentBeforeClownStatue(actor);
            break;
        case 1:
            f_UpdatePigTribeResidentBeforeWellLid(actor);
            break;
        case 2:
            f_UpdatePigTribeResidentAfterWellLid(actor);
            break;
        case 3:
            f_UpdatePigTribeResidentAfterClownStatue(actor);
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

s32 f_SpawnHayBundleScriptStep(void) {
    f_ClearBackItem();
    f_SpawnHayBundleActor(*((s32 *)g_CurrentScriptActor_s8Array));
    return 1;
}

s32 f_ResidentThrowsItemScriptStep(Actor *actor) {
    switch (actor->interaction) {
    case 0:
        f_SetActorAnimation(actor, 0x2E, 4);
        actor->unk14[5] = 1;
        actor->interaction++;
        break;
    case 1:
        if (actor->unk14[5] == 2) {
            return 1;
        }
        break;
    }
    return 0;
}

s32 f_StoreResidentScriptStep(void *arg0) {
    S16_AT(arg0, 0x40) = 1;
    D_800BF860 = arg0;
    return 1;
}

s32 f_RemoveResidentItemScriptStep(void *arg0) {
    S8_AT(VOIDP_AT(arg0, 0x14), 4) = 3;
    return 1;
}

extern u8 D_80131B48[];
extern u8 D_801359FC[];
extern u8 D_80135A24[];
extern s16 g_Tomba_yaw;
void f_UpdateYanActor(Actor *actor)
{
    u8 *g;
    u8 *e = g_CameraState_u8Array;

    switch (actor->state) {
    case 0:
        g = g_FileTable;
        if (f_InitializeMultiPartActorModel(actor, 0xF, *(s32 *)(g + 0x94), D_80131B48) != 0) {
            break;
        }
        AS_S32(actor->resource) = *(s32 *)(g + 0x38);
        f_InitializeActorScript(actor, D_8014005C_u8Array, D_801359FC);
        f_SetActorAnimation(actor, 0x15, 0);
        actor->rotY = 0x140;
        actor->renderKind = 0x40;
        actor->flags = 9;
        actor->radius = 0xBE;
        actor->width = 0x17C;
        actor->heightOffset = 0x8C;
        actor->height = 0x104;
        actor->scriptStatus = 1;
        actor->hitAngle = 0;
        actor->behaviour = 0;
        actor->rotX = 0;
        actor->rotY = 0x800;
        actor->rotZ = 0;
        actor->state++;
        break;
    case 1:
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        f_RunActorScriptInterpreter(actor);
        switch (actor->subState) {
        case 0:
            if (actor->hitAngle == 3) {
                actor->flags = 2;
                f_LoadActorScript(actor, D_80135A24);
                actor->subState = 1;
                actor->step = 0;
                actor->scriptStatus = 1;
            }
            break;
        case 1:
            if (actor->scriptFlags == 0xFF) {
                actor->state = 2;
            }
            if (actor->behaviour != 0) {
                f_AdvanceActorAnimationAndStoreCompletion(actor);
            }
            switch (actor->step) {
            case 1:
                e[0x64] = 8;
                actor->step++;
                break;
            case 2:
                f_SetCameraFocusPosition(POS(actor));
                g_Tomba_yaw = ratan2(g_TombaZ_s8Array - actor->z, actor->x - g_TombaX_s8Array) & 0xFFF;
                break;
            }
            break;
        }
        actor->hitAngle = 0;
        f_UpdateActorScaledOffsetModelTransforms(actor);
        break;
    case 2:
        actor->state = 3;
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

s32 f_SettleYanPoseScriptStep(Actor *actor) {
    s32 var_s0;

    var_s0 = 0;
    do {
        f_AdvanceActorAnimationAndStoreCompletion(actor);
        var_s0 += 1;
    } while (var_s0 < 4);
    f_UpdateActorScaledOffsetModelTransforms(actor);
    return 1;
}

s32 f_SetNpcDialogue1ScriptStep(void *arg0) {
    S8_AT(arg0, 0x5E) = 1;
    return 1;
}

s32 f_MakeYanItemTransparentScriptStep(void)
{
    u8 *a = g_SpawnedPickup;
    u8 *b = *(u8 **)(a + 0xC0);

    a[0xD] |= 4;
    b[0x3F] = 0xED;
    *(s16 *)(a + 0x62) = 0x10;
    return 1;
}

s32 f_AdvanceScriptStageScriptStep_80129F1C(void *arg0) {
    U8_AT(arg0, 6) = (u8) (U8_AT(arg0, 6) + 1);
    return 1;
}

s32 f_YanFallsToFloorScriptStep(u8 *a) {
    switch (a[0x78]) {
    case 0:
        S16_AT(a, 0x4A) = 0;
        S16_AT(a, 0x50) = 2;
        a[0x78]++;
    case 1:
        S16_AT(a, 0x4A) += S16_AT(a, 0x50);
        if (S16_AT(a, 0x4A) >= 0x10) {
            S16_AT(a, 0x4A) = 0x10;
            a[0x78] = 2;
        }
    case 2:
        S16_AT(a, 0x32) += S16_AT(a, 0x4A);
        if (S16_AT(a, 0x32) >= -0xA74) {
            S16_AT(a, 0x32) = -0xA74;
            f_PlaySoundEffect(3, 0, 0);
            return 1;
        }
        break;
    default:
        return 0;
    }
    return 0;
}

void f_LoadIceCandyOrTinyPigResponseScript(Actor *a);
void f_FinishIceCandyOrTinyPigResponse(Actor *arg0);
/* Lifecycle and mode dispatcher for the Circus interaction that accepts Ice Candy and tiny-pig/Pig Ball
 * items. */
void f_UpdateCircusIceCandyAndTinyPigActor(Actor *actor)
{
    u8 *st;
    u8 c;
    s32 r;

    switch (actor->state) {
    case 0:
        f_InitializeCircusNpcBounds(actor);
        if (!(g_PurifiedAreas & 0x80)) {
            r = f_InitializeMultiPartActorModel(actor, 0xF, g_FileTableEntry22, D_80131618);
        } else {
            actor->renderKind = 0x40;
            S16_AT(actor, 0x80) = 0xC0;
            S16_AT(actor, 0x82) = 0x180;
            S16_AT(actor, 0x32) -= 0x19;
            r = f_InitializeMultiPartActorModel(actor, 0xF, g_FileTableEntry22, D_80131690);
        }
        if (r != 0) {
            break;
        }
        actor->rotY = 0xC80;
        f_InitializeActorScript(actor, D_8014005C_u8Array, D_800A3CD0);
        f_SetActorAnimation(actor, 0x17, 0);
        actor->unk60 = -1;
        actor->unk62 = 0;
        st = (u8 *)&g_GameState;
        c = st[0xC5];
        if (c == 0xFF) {
            if (st[0x2BA] != 0) {
                actor->behaviour = 4;
                if (st[0x2BA] >= 10) {
                    actor->unk62 = 1;
                }
            } else if (st[0xC6] == 0xFF) {
                actor->behaviour = 7;
                actor->timer = 0;
            } else if (st[0x1BF] == 0) {
                actor->behaviour = 5;
            } else {
                actor->behaviour = 6;
            }
        } else if (c & 2) {
            if (st[0x2BA] != 0) {
                actor->behaviour = 2;
                actor->unk62 = 1;
            } else if (st[0x1BA] == 0) {
                actor->behaviour = 1;
            } else {
                actor->behaviour = 3;
            }
        } else {
            actor->behaviour = 0;
            if (st[0x2BA] != 0) {
                actor->unk62 = 1;
            }
        }
        actor->state++;
        break;
    case 1:
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        f_RunActorScriptInterpreter(actor);
        f_AdvanceActorAnimationAndStoreCompletion(actor);
        switch (actor->subState) {
        case 0:
            if (actor->behaviour == 7) {
                f_UpdatePigBallItemInteraction(actor);
            } else {
                f_HandlePigBallUsedItem(actor);
            }
            break;
        case 1:
            f_LoadIceCandyOrTinyPigResponseScript(actor);
            break;
        case 2:
            f_UpdateIceCandyAndTinyPigRewardSequence(actor);
            break;
        case 3:
            f_FinishIceCandyOrTinyPigResponse(actor);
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

extern u8 D_801360C4[];
extern u8 D_80135C34[];
/* Handles scripted interaction with the Pig Ball item target and selects resolved or unresolved dialogue. */
void f_UpdatePigBallItemInteraction(u8 *a) {
    switch (a[6]) {
    case 0xFF:
        a[0x2B] = 3;
    case 0:
        if (a[0x2B] == 3) {
            if (g_ScriptedInteractionMode == 0) {
                f_BeginScriptedInteractionAudio(1, 1);
            } else {
                f_SetActorAnimationIfChanged(a, 0x17, 4);
            }
            if (f_CompleteUseTheSeesawEventIfResolved() == 0) {
                f_LoadActorScript(a, D_801360C4);
                a[0x70] = 1;
                a[5] = 3;
            } else {
                f_LoadActorScript(a, D_80135C34);
                a[0x70] = 1;
                a[5] = 1;
            }
        } else if (--S16_AT(a, 0x40) <= 0) {
            f_SetActorAnimationIfChanged(a, 0x29, 4);
            S16_AT(a, 0x40) = 5;
            a[7] = 0;
            S16_AT(a, 0x42) = 0;
            a[0xBF] = 1;
            a[6]++;
        }
        break;
    case 1:
        if (a[7] == 0 && --S16_AT(a, 0x42) <= 0) {
            if ((s16)f_SpawnThrownItemBetweenHands(a, a[0x40]) != 0) {
                if (--S16_AT(a, 0x40) == 0) {
                    a[0xBF] = 2;
                    a[7]++;
                } else {
                    S16_AT(a, 0x42) = 0x10;
                }
            } else {
                S16_AT(a, 0x42) = 0;
            }
        }
        if (a[0x2B] == 3) {
            f_BeginScriptedInteractionAudio(1, 1);
            a[0xBF] = 3;
            a[6]++;
            S16_AT(a, 0x40) = 5 - S16_AT(a, 0x40);
        }
        break;
    case 2:
        if (S16_AT(a, 0x40) == 0) {
            a[0xBF] = 0;
            a[6] = 0xFF;
        }
        break;
    }
}

extern u8 D_800BFB2A;
extern u8 g_PigBallMinifiedPig;
/* Advances response states for Ice Candy collection/delivery, tiny-pig delivery, and the final minified-pig
 * result. */
void f_UpdateIceCandyAndTinyPigRewardSequence(u8 *a) {
    u8 *g;
    u8 *q;
    if (a[0x71] == 0xFF) {
        switch (a[0x5E]) {
        case 0:
            { u8 *h = (u8 *)&g_GameState;
            h[0xC5] |= 2; }
        case 2:
            a[0x5E]++;
            break;
        case 8:
            if (D_800BFB2A != 0) {
                a[0x5E] = 4;
                break;
            }
        case 4:
        case 7:
            g = (u8 *)&g_GameState;
            if (g[0xC6] == 0xFF) {
                a[0x5E] = 7;
                S16_AT(a, 0x40) = 0x3C;
                a[6] = 0;
            } else if (g[0x1BF] == 0) {
                a[0x5E] = 5;
            } else {
                a[0x5E] = 6;
            }
            break;
        case 9:
            g_PigBallMinifiedPig = 1;
            a[4] = 3;
            break;
        }
        a[5] = 0;
    }
    if (a[0x5E] == 9) {
        q = g_CameraState_u8Array;
        switch (a[6]) {
        case 1:
            a[0x5F] = 1;
            a[6]++;
            q[0x64] = 8;
            break;
        case 3:
            S16_AT(a, 0x40) = 5;
            S16_AT(a, 0x42) = 0;
            a[0xBF] = 1;
            a[6]++;
        case 4:
            if (--S16_AT(a, 0x42) <= 0) {
                if ((s16)f_SpawnThrownItemBetweenHands(a, a[0x40]) != 0) {
                    if (--S16_AT(a, 0x40) == 0) {
                        a[0xBF] = 2;
                        a[6]++;
                    } else {
                        S16_AT(a, 0x42) = 0x10;
                    }
                } else {
                    S16_AT(a, 0x42) = 0;
                }
            }
            break;
        case 6:
            S16_AT(a, 0x40) = 5;
            a[0xBF] = 3;
            a[6]++;
        case 7:
            if (S16_AT(a, 0x40) == 0) {
                a[0xBF] = 4;
                a[6]++;
            }
            break;
        }
        if (a[0x5F] != 0) {
            f_SetCameraFocusPosition(a + 0x2C);
            g_Tomba_yaw = ratan2(g_TombaZ_s8Array - S16_AT(a, 0x36), S16_AT(a, 0x2E) - g_TombaX_s8Array) & 0xFFF;
        }
    }
}

extern u8 D_801360BC[];
extern u8 D_80135BCC[];
extern u8 D_80135C2C[];
s32 f_AcceptPigBallUsedItem(Actor *p);
u8 *f_SpawnAreaLinkedItemPickupActor();
s32 f_CompleteUseTheSeesawEventIfResolved(void);
/* Validates the currently used Pig Ball item, spawns its linked pickup actor, and selects the next response
 * script. */
void f_HandlePigBallUsedItem(Actor *actor)
{
    s8 flag = 0;
    u8 *g;
    Actor *r;

    switch (actor->hitAngle) {
    case 2:
        g = g_SceneState;
        if (g[2] != 1) {
            break;
        }
        if (f_AcceptPigBallUsedItem(actor) == 0) {
            break;
        }
        r = f_SpawnAreaLinkedItemPickupActor(actor, g[3]);
        *(u8 **)(g + 0x3C) = r;
        if (r != 0) {
            r->behaviour = 0;
        }
        flag = 1;
    case 3:
        if (f_CompleteUseTheSeesawEventIfResolved() == 0) {
            f_LoadActorScript(actor, D_801360BC);
            actor->scriptStatus = 1;
            actor->subState = 3;
        } else {
            if (flag) {
                f_LoadActorScript(actor, D_80135BCC);
            } else {
                f_LoadActorScript(actor, D_80135C2C);
            }
            actor->scriptStatus = 1;
            actor->subState = 1;
        }
        break;
    }
}

extern void *D_80136154[];
/* Loads the response script indexed by the current Ice Candy/tiny-pig behavior mode. */
void f_LoadIceCandyOrTinyPigResponseScript(Actor *actor)
{
    if (actor->scriptFlags == 0xFF) {
        f_LoadActorScript(actor, D_80136154[actor->behaviour]);
        actor->scriptStatus = 1;
        actor->subState = 2;
    }
}

/* Returns the Ice Candy/tiny-pig interaction actor to its idle phase after a response script. */
void f_FinishIceCandyOrTinyPigResponse(Actor *actor) {
    if (actor->scriptFlags == 0xFF) {
        actor->subState = 0;
    }
}

s32 f_TakePigBallFlagScriptStep(void *arg0) {
    if (S16_AT(arg0, 0x62) != 0) {
        S16_AT(arg0, 0x62) = 0;
        return 3;
    }
    return 2;
}

/* Marks Collect Ice Candy active when candy is owned and returns the next scripted phase code. */
s32 f_AdvanceIceCandyCollectionState(u8 *p)
{
    u8 *g = (u8 *)&g_GameState;

    if (g[0x2BA] != 0) {
        g[0xC5] |= 2;
        p[0x5E] = 3;
        return 3;
    }
    return 2;
}

/* Adds the held Ice Candy quantity to delivered progress, removes item 0x76 silently, and selects the
 * completion phase at 30 delivered units. */
s32 f_DeliverIceCandyInventory(u8 *a)
{
    u8 *g = (u8 *)&g_GameState;

    g[0x1BA] += 1 + g[0x2BA];
    f_RemoveItemWithoutMessage(0x76, g[0x2BA]);
    if (g[0x1BA] >= 0x1E) {
        a[0x5E] = 4;
        return 3;
    }
    return 2;
}

s32 f_TakeTenPigBallsScriptStep(void)
{
    if (D_800BFB2A < 10) {
        return 3;
    }
    f_RemoveItemWithoutMessage(0x76, 10);
    f_QueueResourceMessage(0x5D, 0x41);
    return 2;
}

/* Increments the tiny-pig delivery count and switches to the final sequence when the fifth pig is delivered. */
s32 f_RecordTinyPigDelivery(u8 *p)
{
    u8 *g = (u8 *)&g_GameState;

    if (++g[0x1BF] == 5) {
        p[0] = 2;
        p[0x5F] = 0;
        p[0x5E] = 9;
        p[6] = 0;
        return 3;
    }
    return 2;
}

void f_UpdateClownBallActor();
/* Accepts LastUsedItem IDs 0x40 through 0x44 as Pig Ball items and stores the accepted item ID for later
 * restoration. */
s32 f_AcceptPigBallUsedItem(Actor *actor)
{
    u8 *s = g_SceneState;
    s32 v = s[3];

    if (v < 0x45) {
        if (v >= 0x40) {
            actor->unk60 = s[3];
            if (f_CompleteUseTheSeesawEventIfResolved()) {
                actor->behaviour = 8;
            }
            return 1;
        }
    }
    actor->unk60 = -1;
    return 0;
}

/* Returns a previously stored Pig Ball item without a message and clears the stored item ID. */
s32 f_ReturnStoredPigBallItem(void *arg0) {
    s16 temp_a0;
    s32 var_v0;

    temp_a0 = S16_AT(arg0, 0x60);
    var_v0 = 2;
    if (temp_a0 != -1) {
        f_AddItemWithoutMessage(temp_a0, 1);
        S16_AT(arg0, 0x60) = -1;
        var_v0 = 3;
    }
    return var_v0;
}

s32 f_AdvanceScriptStageScriptStep_8012AB2C(void *arg0) {
    U8_AT(arg0, 6) = (u8) (U8_AT(arg0, 6) + 1);
    return 1;
}

s32 f_IsPigBallStateScriptStep(void *arg0) {
    return U8_AT(arg0, 0xBF) == S16_AT(arg0, 0x72);
}

/* Advances the all-five-tiny-pigs state from five to six and returns the scripted phase code. */
s32 f_CompleteTinyPigDeliverySequence(void)
{
    u8 *g = (u8 *)&g_GameState;

    if (g[0x1BF] == 5) {
        g[0x1BF]++;
        return 3;
    }
    return 2;
}

void f_UpdateTossedPickupLanding(Actor *actor, void *b) {
    switch (actor->subState) {
    case 0:
        actor->velY = -0x2800;
        actor->subState = 1;
        actor->unk50 = 0x200;
        f_SetPickupWhiteTintEnabled(actor, b);
        actor->renderKind = 0x10;
        break;
    case 1:
        POS_Y(actor) += actor->velY << 8;
        actor->velY += actor->unk50;
        if (actor->velY > 0) {
            actor->flags = 1;
            actor->subState++;
        }
        break;
    case 2:
        POS_Y(actor) += actor->velY << 8;
        if (actor->velY < 0x3000) {
            actor->velY += actor->unk50;
        }
        if (actor->onGround == 0 && f_TestCircusActorGroundContact(actor) == 0) {
            break;
        }
        actor->velY = 0;
        actor->subState++;
        break;
    }
    f_UpdatePickupBlinkRenderFlag(actor, b);
}

/* Initializes item 0x26 as the Circus bridge Triangle Gear reward, attached to its linked mechanism until
 * released. */
void f_InitializeTriangleGearRewardActor(Actor *actor)
{
    u8 *o;

    AS_S32(actor->resource) = g_FileTableEntry10_s32;
    f_StartActorTimedFrameSequence(actor, D_8013FF68, 5);
    actor->renderMode = 0;
    S16_AT(actor, 0x5C) = 0;
    S16_AT(actor, 0x5A) = 0;
    actor->unk47 = 0;
    actor->partFrame = 0;
    actor->renderKind = 0x10;
    S16_AT(actor, 0x80) = 0x28;
    S16_AT(actor, 0x82) = 0x50;
    S16_AT(actor, 0x86) = 0x50;
    S16_AT(actor, 0x84) = 0x28;
    if (D_800BF9D6 >= 8) {
        actor->flags = 1;
        actor->x = 0x1740;
        actor->y = -0xCA8;
        actor->z = 0x2EB8;
        actor->subState = 10;
    } else {
        o = actor->linked;
        actor->flags = 2;
        actor->x = U16_AT(o, 0xAC) + ((S16_AT(o, 0x98) * 5) >> 8);
        actor->y = U16_AT(o, 0xB0) + ((S16_AT(o, 0x9E) * 5) >> 8);
        actor->z = U16_AT(o, 0xB4) + ((S16_AT(o, 0xA4) * 5) >> 8);
        actor->subState = 0;
    }
    actor->unk68 = 0x26;
    f_SetPickupWhiteTintEnabled(actor, 0);
}

extern u8 D_801361D8[];
/* Moves the Triangle Gear reward into place, controls its camera presentation, and advances Circus
 * bridge/gear progress to nine. */
void f_UpdateTriangleGearRewardPresentation(u8 *a)
{
    u8 *p;

    switch (a[5]) {
    case 0:
        p = *(u8 **)(a + 0x10);
        a[1] = p[1];
        if (a[1] != 0) {
            f_QueueClass5ActorForRender(a);
            *(s16 *)(a + 0x2E) = *(u16 *)(p + 0xAC) + ((*(s16 *)(p + 0x98) * 5) >> 8);
            *(s16 *)(a + 0x32) = *(u16 *)(p + 0xB0) + ((*(s16 *)(p + 0x9E) * 5) >> 8);
            *(s16 *)(a + 0x36) = *(u16 *)(p + 0xB4) + ((*(s16 *)(p + 0xA4) * 5) >> 8);
        }
        break;
    case 1:
        {
        u8 *q = g_CameraState_u8Array;
        q[0x64] = 7;
        f_SetCameraFocusPosition(D_1F8000DC);
        f_StartCameraTransformInterpolation(q, D_801361D8, 0x40);
        }
        *(s16 *)(a + 0x2E) = 0x1740;
        *(s16 *)(a + 0x32) = -0xCA8;
        *(s16 *)(a + 0x36) = 0x2EB8;
        a[5]++;
        break;
    case 2:
        f_TestAndQueueActorForRender(a);
        if (f_UpdateCameraTransformInterpolation(g_CameraState_u8Array) == 1) {
            *(s16 *)(a + 0x40) = 0x2D;
            a[5]++;
        }
        break;
    case 3:
        f_TestAndQueueActorForRender(a);
        if (--*(s16 *)(a + 0x40) == 0) {
            a[0] = 1;
            f_RestorePreviousCameraMode(a);
            f_EndScriptedInteractionAudio();
            D_800BF9D6 = 9;
            a[5] = 10;
        }
        break;
    case 10:
        f_TestAndQueueActorForRender(a);
        break;
    }
    f_UpdatePickupBlinkRenderFlag(a, 0);
}

/* Animates the Earth Pig Bag reward after clown-statue destruction and advances its persistent progress to
 * ten. */
void f_UpdateEarthPigBagRewardPresentation(u8 *a) {
    u8 *e = g_CameraState_u8Array;
    u8 *g;
    s16 y;
    switch (a[5]) {
    case 0:
        e[0x64] = 8;
        S16_AT(a, 0x50) = 0x140;
        S16_AT(a, 0x4A) = 0;
        a[5]++;
    case 1:
        a[1] = 1;
        f_QueueClass5ActorForRender(a);
        S16_AT(a, 0x4A) += S16_AT(a, 0x50);
        if (S16_AT(a, 0x4A) >= 0x1800) {
            S16_AT(a, 0x4A) = 0x1800;
        }
        S32_AT(a, 0x30) += S16_AT(a, 0x4A) << 8;
        if (S16_AT(a, 0x32) >= -0x9C4) {
            S16_AT(a, 0x40) = 0;
            a[5]++;
        }
        y = S16_AT(a, 0x32);
        if (y < -0xABE) {
            if ((g_FrameCounter & 1) == 0) {
                S16_AT(a, 0x32) = y + 0x64;
                f_SpawnTransientEffectAtFixedPosition(0x2C, a + 0x2C, -0x14);
                S16_AT(a, 0x32) -= 0x64;
            }
            f_SetCameraFocusPosition(a + 0x2C);
        }
        break;
    case 2:
        if (++S16_AT(a, 0x40) >= 0x1E) {
            S16_AT(a, 0x2E) = 0x179F;
            S16_AT(a, 0x32) = -0x5BE;
            S16_AT(a, 0x36) = 0x315B;
            a[0] = 1;
            a[5] = 0xA;
            a[0x28] |= 0x80;
            D_800BFA29 = 0xA;
        }
        break;
    case 0xA:
        g = g_SceneState;
        if (g[0xE] == 0 || g[0xF] != 0xC) return;
        f_TestAndQueueActorForRender(a);
        break;
    }
    if (a[1] != 0) {
        f_UpdateActorUnscaledModelTransforms(a);
    }
}

/* Lifecycle wrapper for the Triangle Gear (reward type 0) and Earth Pig Bag (reward type 1), including grant
 * and event completion.\n\nEvent ownership atlas: starts 0x29 Capture Evil Earth Pig!; completes 0x24 Use the
 * Seesaw!. */
void f_UpdateCircusQuestRewardActor(Actor *actor)
{
    switch (actor->state) {
    case 0:
        switch (actor->subtype) {
        case 0:
            f_InitializeTriangleGearRewardActor(actor);
            break;
        case 1:
            if (f_InitializeSinglePartActorModel(actor, 0xC, 0x1F) != 0) {
                break;
            }
            S16_AT(actor, 0x80) = 0x64;
            S16_AT(actor, 0x82) = 0xC8;
            S16_AT(actor, 0x86) = 0xC8;
            S16_AT(actor, 0x84) = 0x64;
            S16_AT(actor, 0x58) = 0;
            S16_AT(actor, 0x56) = 0;
            S16_AT(actor, 0x54) = 0;
            if (D_800BFA29 >= 0xA) {
                actor->subState = 0xA;
                actor->flags = 1;
                S16_AT(actor, 0x56) = 0x800;
                actor->poolFlags |= 0x80;
            } else {
                S16_AT(actor, 0x56) = 0x9C4;
                actor->flags = 2;
                actor->x = 0x1568;
                actor->y = -0x101A;
                actor->z = 0x34B2;
                actor->subState = 0;
            }
            actor->unk68 = 0x1A;
            break;
        }
        actor->state++;
        break;
    case 1:
        switch (actor->subtype) {
        case 0:
            f_UpdateTriangleGearRewardPresentation(actor);
            break;
        case 1:
            f_UpdateEarthPigBagRewardPresentation(actor);
            break;
        }
        break;
    case 2:
        switch (actor->subtype) {
        case 0:
            D_800BF9D6 = 0xA;
            f_UpdateEvent(0x24);
            f_GrantNonGemPickupReward(actor);
            actor->state = 3;
            break;
        case 1:
            switch (actor->step) {
            case 0:
                actor->step = 1;
                f_StartEvent(0x29);
                D_800BFA29 = 0xB;
                f_GrantNonGemPickupReward(actor);
                g_ScriptedInteractionMode = 2;
                break;
            case 1:
                if (f_IsEventPresentationComplete()) {
                    g_ScriptedInteractionMode = 0;
                    actor->state = 3;
                }
                break;
            }
            break;
        }
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

void f_UpdateCircusQuestRewardActor();
u8 *f_SpawnCircusQuestRewardActorType0(Actor *a0)
{
    Actor *r = f_AllocateActor(a0, 0, 5, 3);

    if (r == 0) {
        return 0;
    }
    r->subtype = 0;
    r->callback = f_UpdateCircusQuestRewardActor;
    AS_VOIDP(r->linked) = a0;
    return r;
}

u8 *f_SpawnCircusQuestRewardActorType1(void)
{
    Actor *r = f_AllocateActor(0, 1, 5, 3);

    if (r == 0) {
        return 0;
    }
    r->subtype = 1;
    r->callback = f_UpdateCircusQuestRewardActor;
    AS_VOIDP(r->linked) = 0;
    return r;
}

extern const s16 D_801361E4[];
extern const s16 D_801361EA[];
extern const s16 D_801361F0[];
/* Updates a linked Circus quest object as it is released, thrown toward a reward-type target, bounced, and
 * camera-tracked. */
void f_UpdateCircusThrownQuestObject(Actor *actor)
{
    s16 dx;
    s16 dz;
    s16 d;
    s32 t;
    s32 i;
    s32 tx, tz;
    s32 ex, ez;
    /* m = the seesaw that throws it, p = the place where it has to land */
    const s16 *p;
    u8 *m;
    s16 ang;

    m = actor->linked;
    switch (actor->subState) {
    case 0: /* on the seesaw */
        f_TestAndQueueActorForRender(actor);
        switch (actor->step) {
        case 0:
            actor->unk64 = U16_AT(m, 0x36) - AS_U16(actor->z);
            actor->step++;
            break;
        case 1: /* It moves with the board until the board throws it. */
            if (m[5] == 0) {
                break;
            }
            ang = S16_AT(PTR_AT(m, 0xC4), 0xC);
            actor->y = U16_AT(m, 0x32) - AS_U16(actor->height) - (rsin(ang) * actor->unk64 >> 12);
            actor->z = U16_AT(m, 0x36) - (rcos(ang) * actor->unk64 >> 12);
            /* thrown: the direction of its place */
            if (m[5] < 2) {
                break;
            }
            f_PlaySoundEffect(0xF, 0, 0);
            {
                const s16 *q = &D_801361E4[m[3] * 3];
                dz = q[2] - AS_U16(actor->z);
                dx = q[0] - AS_U16(actor->x);
                actor->rotY = -ratan2(dz, dx);
                actor->velX = rcos(actor->rotY) >> 4;
                actor->velZ = -rsin(actor->rotY) >> 4;
                d = SquareRoot0(dx * dx + dz * dz);
                t = (u16)q[1] - AS_U16(actor->y);
                actor->velY = -rsin(-ratan2((s16)t, d)) >> 4;
            }
            /* the first one flies low and rolls; the other one hits something on the way */
            if (m[3] == 0) {
                actor->unk60 = -0x3A00;
                actor->unk62 = 0x1E0;
                actor->unk52 = 0x60;
                actor->speed = 0x740;
                actor->subState = 1;
            } else {
                actor->unk60 = -0x2800;
                actor->unk62 = 0x1E0;
                actor->unk52 = 0x60;
                actor->speed = 0x1000;
                actor->subState = 2;
            }
            f_BeginScriptedInteractionAudio(1, 1);
            f_SetCameraMode(8);
            f_SetCameraFocusPosition(POS(actor));
            actor->step = 0;
            break;
        }
        return;
    case 1: /* the first one */
        actor->active = 1;
        f_QueueClass5ActorForRender(actor);
        p = D_801361E4;
        switch (actor->step) {
        case 0: /* along X, then down */
            POS_X(actor) += actor->velX * actor->speed;
            POS_Z(actor) += actor->velZ * actor->speed;
            if (D_801361E4[0] >= actor->x) {
                actor->x = D_801361E4[0];
                actor->z = p[2];
                actor->step++;
            }
        case 1:
            U16_AT(actor->parts[0], 0xC) += AS_U16(actor->unk52);
            POS_Y(actor) += actor->velY * actor->speed;
            actor->unk60 += AS_U16(actor->unk62);
            if (actor->unk60 > 0x2800) {
                actor->unk60 = 0x2800;
            }
            POS_Y(actor) += actor->unk60 << 8;
            /* bounces */
            if (actor->unk60 >= 0 && p[1] <= actor->y) {
                actor->y = p[1];
                actor->unk60 = -0x1400;
                actor->speed = 0x200;
                actor->step = 2;
            }
            break;
        case 2: /* two more, smaller */
        case 3:
            U16_AT(actor->parts[0], 0xC) += AS_U16(actor->unk52);
            POS_X(actor) += actor->velX * actor->speed;
            POS_Z(actor) += actor->velZ * actor->speed;
            actor->unk60 += AS_U16(actor->unk62);
            POS_Y(actor) += actor->unk60 << 8;
            if (actor->unk60 >= 0 && p[1] <= actor->y) {
                actor->y = p[1];
                actor->unk60 = -0xE00;
                actor->unk52 = actor->unk52 >> 1;
                actor->step++;
                if (actor->step == 4) {
                    f_RestorePreviousCameraMode();
                    f_EndScriptedInteractionAudio();
                    actor->flags = 1;
                    actor->subState = 0;
                    actor->behaviour = 1;
                }
            }
            break;
        }
        break;
    case 2: /* the other one */
        actor->active = 1;
        f_QueueClass5ActorForRender(actor);
        U16_AT(actor->parts[0], 0xC) += AS_U16(actor->unk52);
        POS_X(actor) += actor->velX * actor->speed;
        POS_Z(actor) += actor->velZ * actor->speed;
        p = D_801361EA;
        POS_Y(actor) += actor->velY * actor->speed;
        actor->unk60 += AS_U16(actor->unk62);
        POS_Y(actor) += actor->unk60 << 8;
        {
            const s16 *q = p - 3;
            /* The first hit: step 8 if all was ready; then to the next place. */
            if (actor->x <= q[m[3] * 3]) {
                u8 *g = (u8 *)&g_GameState;
                if (g[0x166] == 7) {
                    g[0x166] = 8;
                }
                actor->x = q[m[3] * 3];
                i = m[3] * 3 + 2;
                { s32 ex2, ez2; register u16 z __asm__("$3") = q[i];
                actor->z = z;
                ex2 = (s16)((u16)q[6] - AS_U16(actor->x)); __asm__("" : "+r"(ex2));
                p += 3;
                ez2 = (s16)((u16)p[2] - z);
                { register s32 a1r __asm__("$5") = ex2; actor->rotY = -ratan2(ez2, a1r); }
                actor->velX = rcos(actor->rotY) >> 4;
                actor->velZ = -rsin(actor->rotY) >> 4;
                d = SquareRoot0(ex2 * ex2 + ez2 * ez2);
                t = (u16)p[1] - AS_U16(actor->y);
                actor->velY = -rsin(-ratan2((s16)t, d)) >> 4;
                }
                actor->unk60 = -0x1400;
                actor->unk62 = 0x1E0;
                actor->speed = 0x1800;
                actor->subState++;
            }
        }
        /* At step 8 the camera is moved by another one. */
        if (D_800BF9D6 == 8) {
            return;
        }
        break;
    case 3: /* the second flight, and its bounces */
        actor->active = 1;
        f_QueueClass5ActorForRender(actor);
        p = D_801361F0;
        switch (actor->step) {
        case 0:
            U16_AT(actor->parts[0], 0xC) += AS_U16(actor->unk52);
            POS_X(actor) += actor->velX * actor->speed;
            POS_Z(actor) += actor->velZ * actor->speed;
            POS_Y(actor) += actor->velY * actor->speed;
            actor->unk60 += AS_U16(actor->unk62);
            if (actor->unk60 > 0x2800) {
                actor->unk60 = 0x2800;
            }
            POS_Y(actor) += actor->unk60 << 8;
            if (p[1] <= actor->y) {
                actor->y = p[1];
                actor->unk60 = -0x1400;
                actor->speed = 0x200;
                actor->step = 1;
            }
            break;
        case 1:
        case 2:
            U16_AT(actor->parts[0], 0xC) += AS_U16(actor->unk52);
            POS_X(actor) += actor->velX * actor->speed;
            POS_Z(actor) += actor->velZ * actor->speed;
            actor->unk60 += AS_U16(actor->unk62);
            POS_Y(actor) += actor->unk60 << 8;
            if (p[1] <= actor->y) {
                actor->y = p[1];
                actor->unk60 = -0xE00;
                actor->unk52 = actor->unk52 >> 1;
                actor->step++;
                if (actor->step == 3) {
                if (D_800BF9D6 != 8) {
                    f_RestorePreviousCameraMode();
                    f_EndScriptedInteractionAudio();
                }
                    actor->flags = 1;
                    actor->subState = 0;
                    actor->behaviour = 1;
                }
            }
            break;
        }
        if (D_800BF9D6 == 8) {
            return;
        }
        break;
    default:
        return;
    }
    f_SetCameraFocusPosition(POS(actor));
}

typedef struct { s32 x, y, z; } V3w;
s32 f_TestCircusActorForwardCollision(Actor *a);
/* Lifecycle controller for the Circus Closet Key prop/pickup across linked, thrown, grounded, and collected
 * states. */
void f_UpdateCircusClosetKeyActor(Actor *actor)
{
    u8 *p;
    u8 *p_f;

    switch (actor->state) {
    case 0:
        f_InitializeSinglePartActorModel(actor, 0xC, 0x27);
        actor->renderMode = 0;
        actor->renderKind = 0;
        actor->radius = 0x64;
        actor->width = 0xC8;
        actor->heightOffset = 0x64;
        actor->height = 0xC8;
        actor->rotZ = 0;
        actor->rotY = 0;
        actor->rotX = 0;
        switch (actor->subtype) {
        case 0:
            actor->flags = 1;
            actor->behaviour = 1;
            break;
        case 1:
            actor->flags = 2;
            actor->behaviour = 0;
            break;
        case 3:
            actor->flags = 2;
            actor->behaviour = 3;
            break;
        }
        actor->subtype = 0;
        actor->state++;
        break;
    case 1:
        if (g_InsideWeaponlessInterior != 0) {
            if (actor->behaviour == 3) {
                break;
            }
            if (D_800BFA45 & 1) {
                actor->state = 3;
                break;
            }
            if (actor->behaviour == 1) {
                actor->x = 0x2040;
                actor->y = -0xA64;
                actor->z = 0x1C69;
                actor->step = 0;
                actor->subState = 0;
            }
            break;
        }
        switch (actor->behaviour) {
        case 0:
            if (g_EventUseTheSeesaw != 0) {
                actor->flags = 1;
                actor->rotY = 0;
                *(s16 *)(actor->parts[0] + 0xC) = 0;
                actor->behaviour = 1;
                actor->step = 0;
                actor->subState = 0;
                break;
            }
            p = actor->linked;
            if ((actor->active = p[1]) != 0) {
                f_QueueClass5ActorForRender(actor);
            }
            *(V3w *)(POS(actor)) = *(V3w *)(p + 0x2C);
            actor->y += 0xCC;
            actor->rotY = *(s16 *)(p + 0x56);
            *(s16 *)(actor->parts[0] + 0xC) += *(s16 *)(p + 0x44) >> 5;
            break;
        case 1:
            f_TestAndQueueActorForRender(actor);
            f_TestCircusActorForwardCollision(actor);
            break;
        case 2:
            f_UpdateCircusThrownQuestObject(actor);
            break;
        case 3:
            p_f = actor->linked;
            if ((actor->active = p_f[1]) != 0) {
                f_QueueClass5ActorForRender(actor);
            }
            *(V3w *)(POS(actor)) = *(V3w *)(p_f + 0x2C);
            actor->y += 0xF5;
            actor->rotY = *(s16 *)(p_f + 0x56);
            *(s16 *)(actor->parts[0] + 0xC) += *(s16 *)(p_f + 0x44) >> 5;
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

u8 *f_SpawnCircusClosetKeyActor(Actor *a0, u8 a1)
{
    Actor *r = f_AllocateActor(a0, 1, 5, 5);

    if (r == 0) {
        return 0;
    }
    r->subtype = a1;
    r->callback = f_UpdateCircusClosetKeyActor;
    AS_VOIDP(r->linked) = a0;
    r->poolFlags |= 0x80;
    return r;
}

typedef struct { s16 x, y, z; } Vec_c16c;
extern Vec_c16c D_801361F8[];
void f_UpdateClownBallOnGround(u8 *a)
{
    s32 v;

    switch (a[5]) {
    case 0:
        *(s16 *)(a + 0x2E) = 0x23BE;
        *(s16 *)(a + 0x32) = -0x9F6;
        *(s16 *)(a + 0x36) = 0x2C94;
        a[5]++;
    case 1:
        v = a[0xBF];
        if (v == 0) {
            f_TestCircusActorForwardCollision(a);
        } else if (v == 2) {
            a[5]++;
        }
        break;
    case 2:
        f_PlaySoundEffect(0x89, 0, 0);
        a[5]++;
    case 3:
        if (!(g_FrameCounter & 3)) {
            if (++*(s16 *)(a + 0xE) >= 0xD) {
                *(s16 *)(a + 0xE) = 0;
                a[5] = 4;
            }
            *(s16 *)(*(u8 **)(a + 0xC0) + 0x38) = D_801361F8[*(s16 *)(a + 0xE)].x;
            *(s16 *)(*(u8 **)(a + 0xC0) + 0x3A) = D_801361F8[*(s16 *)(a + 0xE)].y;
            *(s16 *)(*(u8 **)(a + 0xC0) + 0x3C) = D_801361F8[*(s16 *)(a + 0xE)].z;
        }
        break;
    case 4:
        if (g_ScriptedInteractionMode == 0) {
            a[0] = 1;
            a[0xBF] = 0;
            a[5]++;
        }
        break;
    case 5:
        if (g_InsideWeaponlessInterior != 0) {
            a[4] = 3;
        }
        break;
    }
}

void f_UpdateClownBallThrown(Actor *actor) {
    u8 *b = actor->linked;
    s16 dx;
    s16 dz;
    s16 d;
    s32 t;
    switch (actor->subState) {
    case 0:
        actor->x = (S32_AT(PTR_AT(b, 0xD0), 0x2C) + S32_AT(PTR_AT(b, 0xDC), 0x2C)) / 2;
        actor->y = (S32_AT(PTR_AT(b, 0xD0), 0x30) + S32_AT(PTR_AT(b, 0xDC), 0x30)) / 2;
        actor->z = (S32_AT(PTR_AT(b, 0xD0), 0x34) + S32_AT(PTR_AT(b, 0xDC), 0x34)) / 2;
        break;
    case 1:
        f_PlaySoundEffect(0xF, 0xA, 0);
        dz = 0x2C94 - AS_U16(actor->z);
        dx = 0x23BE - AS_U16(actor->x);
        actor->rotY = -ratan2(dz, dx);
        actor->velX = rcos(actor->rotY) >> 4;
        actor->velZ = -rsin(actor->rotY) >> 4;
        d = SquareRoot0(dx * dx + dz * dz);
        t = -0x9F6 - AS_U16(actor->y);
        actor->velY = -rsin(-ratan2((s16)t, d)) >> 4;
        actor->unk60 = -0x2400;
        actor->unk62 = 0x1E0;
        actor->unk52 = 0x60;
        actor->speed = 0x1680;
        actor->subState++;
        break;
    case 2:
        POS_Z(actor) += actor->velZ * actor->speed;
        POS_X(actor) += actor->velX * actor->speed;
        if (actor->z < 0x2C95) {
            actor->x = 0x23BE;
            actor->z = 0x2C94;
        }
        POS_Y(actor) += actor->velY * actor->speed;
        actor->unk60 += AS_U16(actor->unk62);
        if (actor->unk60 > 0x2800) {
            actor->unk60 = 0x2800;
        }
        POS_Y(actor) += actor->unk60 << 8;
        if (actor->y >= -0x9F6) {
            f_PlaySoundEffect(0x31, -0x14, 0);
            actor->y = -0x9F6;
            actor->behaviour = 0;
            actor->subState = 0;
        }
        break;
    }
}

void f_UpdateClownBallActor(Actor *actor)
{
    switch (actor->state) {
    case 0:
        if (f_InitializeSinglePartActorModel(actor, 0xC, 0x28) != 0) {
            break;
        }
        actor->radius = 0x64;
        actor->width = 0xC8;
        actor->unk0E = 0;
        actor->flags = 1;
        actor->heightOffset = 0x8C;
        actor->height = 0x8C;
        actor->rotZ = 0;
        actor->rotY = 0;
        actor->rotX = 0;
        actor->unk0E = 0;
        actor->state++;
        break;
    case 1:
        if (g_InsideWeaponlessInterior != 0) {
            if (actor->behaviour != 0) {
                break;
            }
            if (g_EventLetsSeeTheClownCircus == 0xFF) {
                actor->state = 3;
            } else {
                actor->subState = 0;
            }
            break;
        }
        switch (actor->behaviour) {
        case 0:
            f_UpdateClownBallOnGround(actor);
            break;
        case 1:
            f_UpdateClownBallThrown(actor);
            break;
        }
        if (f_TestAndQueueActorForRender(actor)) {
            f_UpdateActorScaledModelTransforms(actor);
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

u8 *f_SpawnClownBall(Actor *a0, u8 a1)
{
    Actor *r = f_AllocateActor(a0, 1, 5, 5);

    if (r == 0) {
        return 0;
    }
    r->subtype = 1;
    r->behaviour = a1;
    r->callback = f_UpdateClownBallActor;
    AS_VOIDP(r->linked) = a0;
    r->poolFlags |= 0x80;
    return r;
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
u32 *f_DrawOverlayGt3Batch_8012C7E0(u32 *f, u32 *ot, s32 n)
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
                    p->rgb2 = (c << 4) & 0xF0F0F0;
                    mode = (c >> 24) & 3;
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
                        if (sz[3] > sz[4]) {
                            b = sz[5];
                            if (b < sz[3]) {
                                b = sz[3];
                            }
                            e = b;
                        } else {
                            b = sz[5];
                            if (b < sz[4]) {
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

u32 *f_DrawOverlayGt4Batch_8012CAA8(u32 *f, u32 *ot, s32 n)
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

    while (n-- != 0) {
        T2_ldv3p(f);
        w = f[0];
        p->rgb0 = w & 0xFFF0F0F0;
        T2_rtpt();
        p->rgb1 = (w << 4) & 0xF0F0F0;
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
                        mode = (c >> 24) & 3;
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
                            if (a < sz[4]) {
                                a = sz[4];
                            }
                            b = sz[7];
                            if (b < sz[6]) {
                                b = sz[6];
                            }
                            if (b < a) {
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
do {
                        e = *otz >> 10;
                        *otz = (*otz >> e) + (e << 9);
} while (0);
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
        f += 11;
    }
    g_UiPrimitiveCursor = p;
    return f;
}

extern s32 D_1F80008C_s32;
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
                            d0 = f_ApproximateVectorLength3D(((s16 *)f)[8] - g_TombaX_s8Array, ((s16 *)f)[9] - g_TombaY, ((s16 *)f)[10] - g_TombaZ_s8Array) * 2;
                            d1 = f_ApproximateVectorLength3D(((s16 *)f)[12] - g_TombaX_s8Array, ((s16 *)f)[13] - g_TombaY, ((s16 *)f)[11] - g_TombaZ_s8Array) * 2;
                            d2 = f_ApproximateVectorLength3D(((s16 *)f)[14] - g_TombaX_s8Array, ((s16 *)f)[15] - g_TombaY, ((s16 *)f)[16] - g_TombaZ_s8Array) * 2;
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

/* GT4 batch with every vertex colour faded towards the far colour by dp. */
u32 *f_DrawDepthCuedGt4Batch(u32 *f, u32 *ot, s32 n, s32 dp)
{
    s32 rgb;
    T2PolyGT4 *p = g_UiPrimitiveCursor;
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
                                d0 = f_ApproximateVectorLength3D(((s16 *)f)[10] - g_TombaX_s8Array, ((s16 *)f)[11] - g_TombaY, ((s16 *)f)[12] - g_TombaZ_s8Array) * 2;
                                d1 = f_ApproximateVectorLength3D(((s16 *)f)[14] - g_TombaX_s8Array, ((s16 *)f)[15] - g_TombaY, ((s16 *)f)[13] - g_TombaZ_s8Array) * 2;
                                d2 = f_ApproximateVectorLength3D(((s16 *)f)[16] - g_TombaX_s8Array, ((s16 *)f)[17] - g_TombaY, ((s16 *)f)[18] - g_TombaZ_s8Array) * 2;
                                d3 = f_ApproximateVectorLength3D(((s16 *)f)[20] - g_TombaX_s8Array, ((s16 *)f)[21] - g_TombaY, ((s16 *)f)[19] - g_TombaZ_s8Array) * 2;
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
    g_UiPrimitiveCursor = p;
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
extern u8 g_EventMythicalTowerOfWisdom;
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
            m_f = f_DrawOverlayGt3Batch_8012C7E0(m_f + 1, ot_f, w_f & 0xFF);
            w_f >>= 16;
            f_DrawOverlayGt4Batch_8012CAA8(m_f, ot_f, w_f & 0xFF);
        }
    }
}

extern s32 D_1F800080;
u32 *f_DrawOverlayGt3Batch_8012DBB4(u32 *f, u32 *ot, s32 n)
{
    s32 sz[3];
    T2PolyGT3 *p = g_UiPrimitiveCursor;
    u32 m = 0xFFF0F0F0;
    s32 *flg = &D_1F800080;
    s32 *otz = &D_1F800084;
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

extern s32 D_80143D2C;
u32 *f_DrawOverlayGt4Batch_8012DE60(u32 *f, u32 *ot, s32 n)
{
    s32 sz[4];
    T2PolyGT4 *p = g_UiPrimitiveCursor;
    u32 m = 0xFFF0F0F0;
    s32 *flg = &D_1F800080;
    s32 *otz = &D_1F800084;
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
        { s32 x = o[0x17]; s32 y = o[0x19]; s32 z = o[0x1B]; s0 = f_ApproximateVectorLength3D(x - g_TombaX_s8Array, y - g_TombaY, z - g_TombaZ_s8Array) << 1; }
        gte_ldfcdir(0, 0, 0);
        w = *s1;
        f_DrawDepthCuedGt4Batch(f_DrawDepthCuedGt3Batch(a0, a1, w & 0xFFFF, s0), a1, w >> 16, s0);
    } else {
        w = *s1;
        f_DrawOverlayGt4Batch(f_DrawOverlayGt3Batch(a0, a1, w & 0xFFFF), a1, w >> 16);
    }
}

typedef struct {
    u8 x[8];
} S8;
extern S8 D_80136248[];
/* Turns the area's palettes grey while time is stopped. */
void f_GrayOutAreaPalettesWhileTimeStopped(void)
{
    u32 i;

    if (g_TimeStopped) {
        for (i = 0; i < 5; i++) {
            f_ConvertVramRectToGrayscale(&D_80136248[i]);
        }
    }
}

typedef struct {
    s16 pad0;
    s16 x;
    s16 pad4[3];
    s16 z;
    s16 padC[10];
    s16 pitch;
    u16 yaw;
} Cam80123E1C;
extern Cam80123E1C g_Camera_Cam_2;
extern s32 D_800A3F90;
extern s32 D_800A3F94;
/* Builds the camera's view triangle on the ground and lists the mesh cells inside it. */
void f_CollectVisibleMeshCells(u8 *a) {
    s32 p[6];
    s32 ang;
    s32 s;
    s32 dx;
    s32 dz;
    s16 y;

    D_800A3F90 = 0x4B00;
    y = g_Camera_Cam_2.yaw;
    D_800A3F94 = 0x1C7;
    ang = (-y - D_800A3F94) & 0xFFF;

    p[0] = g_Camera_Cam_2.x;
    p[1] = g_Camera_Cam_2.z;
    p[2] = p[0] + ((rsin(ang) * D_800A3F90) >> 12);
    p[3] = p[1] + ((rcos(ang) * D_800A3F90) >> 12);
    ang = (D_800A3F94 - (s16)g_Camera_Cam_2.yaw) & 0xFFF;
    p[4] = p[0] + ((rsin(ang) * D_800A3F90) >> 12);
    p[5] = p[1] + ((rcos(ang) * D_800A3F90) >> 12);
    p[0] -= (rsin(-(s16)g_Camera_Cam_2.yaw) * 1600) >> 12;
    p[1] -= (rcos(-(s16)g_Camera_Cam_2.yaw) * 1600) >> 12;
    s = abs(rsin(g_Camera_Cam_2.pitch));
    dx = (rsin(-(s16)g_Camera_Cam_2.yaw) * s) >> 12;
    dz = (rcos(-(s16)g_Camera_Cam_2.yaw) * s) >> 12;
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
    f_CollectMeshCellsInTriangle(a, &p[0], &p[2], &p[4]);
}

extern s8 *g_FileTable_s8PtrArray_2[];
typedef struct { u8 pad[0x10]; u16 cells[1]; } GridCellList;
static inline void tri_span_e610(u8 *a, s32 y, s32 l, s32 r) {
    s32 x;
    s16 *p;
    s32 off;

    if (y >= 0 && y < S16_AT(a, 0xA)) {
        if (r >= S16_AT(a, 8)) r = S16_AT(a, 8) - 1;
        x = l;
        if (x < 0) x = 0;
        p = (s16 *)g_FileTable_s8PtrArray_2[8];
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

extern s32 D_8013FF48[];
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
        i = D_8013FF48[1] > D_8013FF48[0];
        break;
    case 5:
        i = (D_8013FF48[2] > D_8013FF48[0]) * 2;
        break;
    case 9:
        i = 0;
        if (D_8013FF48[3] > D_8013FF48[0]) {
            i = 3;
        }
        break;
    case 6:
        i = 1;
        if (D_8013FF48[2] > D_8013FF48[1]) {
            i = 2;
        }
        break;
    case 10:
        i = 1;
        if (D_8013FF48[3] > D_8013FF48[1]) {
            i = 3;
        }
        break;
    case 12:
        i = 2;
        if (D_8013FF48[3] > D_8013FF48[2]) {
            i = 3;
        }
        break;
    case 11: /* three */
        if (D_8013FF48[3] > D_8013FF48[0]) {
            i = 1;
            if (D_8013FF48[3] > D_8013FF48[1]) {
                i = 3;
            }
        } else {
            i = D_8013FF48[1] > D_8013FF48[0];
        }
        break;
    case 13:
        if (D_8013FF48[3] > D_8013FF48[0]) {
            i = 2;
            if (D_8013FF48[3] > D_8013FF48[2]) {
                i = 3;
            }
        } else {
            i = (D_8013FF48[2] > D_8013FF48[0]) * 2;
        }
        break;
    case 14:
        if (D_8013FF48[3] > D_8013FF48[1]) {
            i = 2;
            if (D_8013FF48[3] > D_8013FF48[2]) {
                i = 3;
            }
        } else {
            i = 1;
            if (D_8013FF48[2] > D_8013FF48[1]) {
                i = 2;
            }
        }
        break;
    case 7:
        if (D_8013FF48[2] > D_8013FF48[0]) {
            i = 1;
            if (D_8013FF48[2] > D_8013FF48[1]) {
                i = 2;
            }
        } else {
            i = D_8013FF48[1] > D_8013FF48[0];
        }
        break;
    case 15: /* all four */
    default:
        m = D_8013FF48[0];
        i = 0;
        for (j = 1; j < 4; j++) {
            v = &D_8013FF48[j];
            /* Push it out by that much along the normal of the edge. */
            if (m < *v) {
                i = j;
                m = *v;
            }
        }
        break;
    }
    m = D_8013FF48[i];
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
extern ColTable D_8013F718;
extern ColTable D_8013F724;
extern s32 D_8013FF58[];
extern s32 D_1F8001C8[];
/* Pushes a position out of the wall triangles around it. Returns 1 if it touched any. */
s32 f_ResolveMeshWallCollisions(s32 *pos, s16 *off, s32 flag)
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
        t = &D_8013F718;
    } else {
        t = &D_8013F724;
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
                    if (!(tri->flags & 0x100) || flag != 0) {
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
                                D_8013FF58[j] = d;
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
                                    D_8013FF48[0] = D_8013FF58[0];
                                    D_8013FF48[1] = D_8013FF58[1];
                                    D_8013FF48[2] = D_8013FF58[2];
                                    D_8013FF48[3] = D_8013FF58[3];
                                }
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
        t = &D_8013F718;
    } else {
        t = &D_8013F724;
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
                    D_8013FF58[j] = d;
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
        t = &D_8013F718;
    } else {
        t = &D_8013F724;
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
                D_8013FF58[j] = d;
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

extern u8 *g_FileTableEntry11;
extern s16 D_1F8000F0;
extern s16 g_CameraYaw_s16;
/* Reads the backdrop layer header, then scrolls the layer with the camera. */
void f_UpdateTilemapLayerScroll(u8 *a)
{
    s32 pad;
    u8 *p = g_FileTableEntry11;
    s32 x, y;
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
        y = ((D_1F8000F0 * *(u16 *)(a + 0x2E)) >> 12) + a[0x11] * 8 - 0x20;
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
extern T2Sprt16b *g_UiPrimitiveCursor_T2Sprt16bPtr;
/* Draws the scrolling backdrop: a screen of 16x16 tiles from a map that wraps round. */
void f_DrawWrappedTilemapLayer(u8 *a)
{
    s32 w2 = a[0x10] * 2;
    s32 size = w2 * a[0x11];
    u16 sx = U16_AT(a, 0x28);
    u16 sy = U16_AT(a, 0x2A);
    s16 x0 = sx - 0xB0;
    s16 y0 = sy - 0x88;
    s16 row, col, x, y, c;
    T2Sprt16b *p, *start;
    s16 t;
    s16 yy;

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
    *(T2Sprt16b **)&g_RenderOrderingTables[0x7FF] = p;
    { u32 *q = (u32 *)p + 3; g_UiPrimitiveCursor_T2Sprt16bPtr = (T2Sprt16b *)q; }
}

s32 f_WalkNpcToPointScriptStep(Actor *actor) {
    u8 *w = PTR_AT(actor, 0x6C);
    s16 m = U16_AT(w, 0xA);
    s16 sp;
    s32 dz;

    switch (actor->interaction) {
    case 0:
        sp = (s16)AS_U16(actor->unk64) >> 8;
        if (sp == 0) {
            sp = 10;
        }
        dz = AS_U16(actor->scriptArg2) - AS_U16(actor->z);
        actor->velX = AS_U16(actor->scriptArg1) - AS_U16(actor->x);
        actor->velZ = dz;
        actor->unk64 = (s16)SquareRoot0((s16)dz * (s16)dz + actor->velX * actor->velX) / (s16)sp;
        if (actor->unk64 == 0) {
            actor->unk64 = 1;
        }
        actor->unk64 = 0x1000 / actor->unk64;
        actor->speed = 0x1000;
        if ((s16)m == -1) {
            actor->rotY = ratan2(-actor->velZ, actor->velX) & 0xFFF;
        } else if ((s16)m == 0) {
            actor->interaction = 2;
            return 0;
        }
        actor->unk66 = ratan2(-actor->velZ, actor->velX) & 0xFFF;
        actor->interaction++;
    case 1:
        if (f_StepActorYawTowardAngle(actor, actor->unk66, 0x100) != 0) {
            actor->interaction++;
        }
        if ((s16)m == 1) {
            return 0;
        }
    case 2:
        f_SetActorAnimationIfChanged(actor, AS_U16(actor->scriptCommand) & 0xFFF, 4);
        AS_U16(actor->speed) -= AS_U16(actor->unk64);
        if (actor->speed <= 0) {
            actor->speed = 0;
        }
        actor->x = U16_AT(w, 4) - actor->speed * actor->velX / 4096;
        actor->z = U16_AT(w, 6) - actor->speed * actor->velZ / 4096;
        f_MoveCircusActorForwardAndTestCollision(actor, 0);
        if (f_TestCircusActorGroundContact(actor) != 0) {
            if (actor->unk50 > 0x1400) {
                f_PlaySoundEffect(3, 0, 0);
            }
            actor->unk50 = 0;
        } else {
            AS_U16(actor->unk50) += 0x800;
            if (actor->unk50 > 0x3000) {
                actor->unk50 = 0x3000;
            }
        }
        POS_Y(actor) += actor->unk50 << 8;
        actor->onGround = 0;
        if (actor->speed == 0) {
            if (actor->restAnimation != 0xFF && !(actor->scriptCommand & 0x8000)) {
                f_SetActorAnimationIfChanged(actor, actor->restAnimation, 4);
            }
            return 1;
        }
        f_PlayActorMotionSoundAtFrame(actor, (u8 *)&actor->unk68, actor->unk6A);
        return 0;
    }
    return 0;
}

s32 f_WalkNpcToPointWithRumbleScriptStep(Actor *actor) {
    u8 *w = PTR_AT(actor, 0x6C);
    s16 m = U16_AT(w, 0xA);
    s16 sp;
    s32 dz;

    switch (actor->interaction) {
    case 0:
        sp = (s16)AS_U16(actor->unk64) >> 8;
        if (sp == 0) {
            sp = 10;
        }
        dz = AS_U16(actor->scriptArg2) - AS_U16(actor->z);
        actor->velX = AS_U16(actor->scriptArg1) - AS_U16(actor->x);
        actor->velZ = dz;
        actor->unk64 = (s16)SquareRoot0((s16)dz * (s16)dz + actor->velX * actor->velX) / (s16)sp;
        if (actor->unk64 == 0) {
            actor->unk64 = 1;
        }
        actor->unk64 = 0x1000 / actor->unk64;
        actor->speed = 0x1000;
        if ((s16)m == -1) {
            actor->rotY = ratan2(-actor->velZ, actor->velX) & 0xFFF;
        } else if ((s16)m == 0) {
            actor->interaction = 2;
            return 0;
        }
        actor->unk66 = ratan2(-actor->velZ, actor->velX) & 0xFFF;
        actor->interaction++;
    case 1:
        if (f_StepActorYawTowardAngle(actor, actor->unk66, 0x100) != 0) {
            actor->interaction++;
        }
        if ((s16)m == 1) {
            return 0;
        }
    case 2:
        f_SetActorAnimationIfChanged(actor, AS_U16(actor->scriptCommand) & 0xFFF, 4);
        if (*(u16 *)(actor->sequence + 2) == 0) {
            AS_U16(actor->speed) -= AS_U16(actor->unk64);
            if (actor->speed <= 0) {
                actor->speed = 0;
            }
            actor->x = U16_AT(w, 4) - actor->speed * actor->velX / 4096;
            actor->z = U16_AT(w, 6) - actor->speed * actor->velZ / 4096;
            f_MoveCircusActorForwardAndTestCollision(actor, 0);
            if (f_TestCircusActorGroundContact(actor) != 0) {
                if (actor->unk50 > 0x1400) {
                    f_PlaySoundEffect(3, 0, 0);
                }
                actor->unk50 = 0;
            } else {
                AS_U16(actor->unk50) += 0x800;
                if (actor->unk50 > 0x3000) {
                    actor->unk50 = 0x3000;
                }
            }
            POS_Y(actor) += actor->unk50 << 8;
        }
        actor->onGround = 0;
        if (actor->speed == 0) {
            if (actor->restAnimation != 0xFF) {
                f_SetActorAnimationIfChanged(actor, actor->restAnimation, 4);
            }
            return 1;
        }
        if (f_PlayActorMotionSoundAtFrame(actor, (u8 *)&actor->unk68, actor->unk6A) != 0) {
            f_StartControllerVibration(0, 0, 0xF1, 2);
        }
        return 0;
    }
    return 0;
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

/* Moves Tomba along a circle around the actor to angle +0x72, step +0x76. Returns 1 on arrival. */
s32 f_MoveTombaAlongArcToAngle(u8 *a)
{
    Tomba *tomba = g_Tomba;
    u16 dx = g_TombaX_u16 - U16_AT(a, 0x2E);
    u16 dz = g_TombaZ_u16 - U16_AT(a, 0x36);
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

/* Searches downward in 0x20-unit steps from actor Y-0x80 and keeps the first valid Circus ground contact. */
s32 f_SnapCircusActorToGround(Actor *actor) {
    s16 y = actor->y;
    s32 i;

    actor->onGround = 0;
    actor->y = y - 0x80;
    for (i = 0; i < 200; i++) {
        if (f_TestCircusActorGroundContact(actor) != 0) {
            actor->onGround = 0;
            return 1;
        }
        actor->y += 0x20;
    }
    actor->y = y;
    return 0;
}

/* Copies an actor's requested interior transition and scratch transition value into global state, optionally
 * waiting 16 ticks before reporting completion. */
s32 f_ApplyActorInteriorTransitionRequest(u8 *a) {
    u16 f;
    s16 g;

    switch (a[0x78]) {
    case 0:
        g_InteriorTransition_u8 = a[0x74];
        g = S16_AT(a, 0x76);
        f = U16_AT(a, 0x74);
        D_1F8001C6 = g;
        if (!(f & 1)) {
            return 1;
        }
        S16_AT(a, 0x72) = 0x10;
        a[0x78]++;
        break;
    case 1:
        if (--S16_AT(a, 0x72) == 0) {
            return 1;
        }
        break;
    }
    return 0;
}

/* Queues a visible Circus NPC, advances animation, and returns true only while no letterbox interaction is
 * active. */
s32 f_UpdateCircusNpcIdleAndCanInteract(Actor *a0)
{
    if (f_TestAndQueueActorForRender(a0) == 0) {
        return 0;
    }
    f_AdvanceActorAnimationAndStoreCompletion(a0);
    return g_ScriptedInteractionMode == 0;
}

/* Completes event 0x23 (Use the Seesaw!) when Pig Suit clothes-effect bits 0x180 are active or Circus Village
 * is purified.\n\nEvent ownership atlas: completes 0x23 Use Pig Suit to Talk!. */
s32 f_CompleteUseTheSeesawEventIfResolved(void)
{
    s32 a = g_Tomba_appearanceFlags & 0x180;
    s32 b = g_PurifiedAreas & 0x80;

    if (a | b) {
        f_UpdateEvent(0x23);
        return 1;
    }
    return 0;
}

/* Completes event 0x23 (Use the Seesaw!) when clothes-effect bits 0x180 are active; unlike the sibling
 * helper, purification alone is insufficient.\n\nEvent ownership atlas: completes 0x23 Use Pig Suit to Talk!. */
s32 f_CompleteUseTheSeesawEventIfWearingPigSuit(void)
{
    if (g_Tomba_appearanceFlags & 0x180) {
        f_UpdateEvent(0x23);
        return 1;
    }
    return 0;
}

/* Begins scripted interaction audio; forces selector 2 unless Pig Suit effects are active or Circus Village
 * is purified. */
void f_BeginCircusInteractionForResolvedState(u8 a0)
{
    s32 a = g_Tomba_appearanceFlags & 0x180;
    s32 b = g_PurifiedAreas & 0x80;

    if (a | b) {
        f_BeginScriptedInteractionAudio(1, a0);
    } else {
        f_BeginScriptedInteractionAudio(1, 2);
    }
}

/* Begins scripted interaction audio; forces selector 2 unless Pig Suit clothes-effect bits 0x180 are active. */
void f_BeginCircusInteractionForPigSuitState(u8 a0)
{
    if (g_Tomba_appearanceFlags & 0x180) {
        f_BeginScriptedInteractionAudio(1, a0);
    } else {
        f_BeginScriptedInteractionAudio(1, 2);
    }
}

/* Moves an actor in its yaw direction using field 0x44 speed and optionally tests forward collision. */
s32 f_MoveCircusActorForwardAndTestCollision(Actor *actor, s32 b) {
    s32 s = (rcos(actor->rotY) * actor->speed) >> 4;
    s32 c = rsin(actor->rotY) * actor->speed;

    POS_X(actor) += s;
    POS_Z(actor) -= c >> 4;
    if (b != 0) {
        return f_TestCircusActorForwardCollision(actor);
    }
    return 0;
}

/* Builds a yaw-relative probe from actor collision extents and tests Circus geometry in front of the actor. */
s32 f_TestCircusActorForwardCollision(Actor *actor)
{
    s32 z = (-rsin(actor->rotY) * actor->radius) >> 12;
    s32 x = rcos(actor->rotY) * actor->radius;
    AreaSVec *v = &g_ScratchVectorA_AreaSVec;
    g_ScratchVectorA_AreaSVec.x = x >> 12;
    v->y = actor->height - actor->heightOffset;
    v->z = z;
    return f_ResolveMeshWallCollisions(POS(actor), v, 1) != 0;
}

/* Performs the Circus vertical ground probe and caches successful contact in actor field 0x29. */
s32 f_TestCircusActorGroundContact(Actor *actor)
{
    if (actor->onGround == 0) {
        g_ScratchVectorA[0] = 0;
        g_ScratchVectorA[1] = actor->height - actor->heightOffset;
        g_ScratchVectorA[2] = 0;
        if (f_FindMeshGroundHeight(POS(actor), g_ScratchVectorA, 0) > 0) {
            actor->onGround = 1;
        }
    }
    return actor->onGround;
}

typedef struct { u16 a, b; } Range;
extern Range D_8013F8AC[];
extern Range D_8013F8C4[];
extern Range D_8013F924[];
extern Range D_8013F994[];
extern Range D_8013F9AC[];
extern Range D_8013FA3C[];
extern Range D_8013FAA4[];
extern Range D_8013FAEC[];
extern Range D_8013FBBC[];
extern Range D_8013FC38[];
extern Range D_8013FC70[];
extern Range D_8013FCAC[];
extern Range D_8013FCE4[];
extern Range D_8013FD28[];
extern Range D_8013FD40[];
extern Range D_8013FD78[];
extern Range D_8013FDD4[];
extern Range D_8013FDF0[];
extern Range D_8013FE1C[];
extern Range D_8013FE98[];
extern u8 *g_AreaVoiceDiscBaseSector;
/* Starts line idx of streamed-audio table kind: turns its table entry into a disc sector range. */
void f_PlayAreaStreamedAudioSegment(s16 kind, s16 idx)
{
    Range *t;
    s32 n, base;
    u8 *p;
    /* t = the lines, n = the channel, base = the first sector / 32 */
    switch (kind) {
    case 0:
        t = D_8013F8AC;
        n = 0x3;
        base = 0;
        break;
    case 1:
        t = D_8013F8C4;
        n = 0x1B;
        base = 0x396;
        break;
    case 2:
        t = D_8013F924;
        n = 0xB;
        base = 0x83;
        break;
    case 3:
        t = D_8013F994;
        n = 0x2;
        base = 0;
        break;
    case 4:
        t = D_8013F9AC;
        n = 0x8;
        base = 0x26E;
        break;
    case 5:
        t = D_8013FA3C;
        n = 0x1C;
        base = 0x21C;
        break;
    case 6:
        t = D_8013FAA4;
        n = 0x18;
        base = 0x94;
        break;
    case 7:
        t = D_8013FAEC;
        n = 0x1;
        base = 0x114;
        break;
    case 8:
        t = D_8013FBBC;
        n = 0x7;
        base = 0x106;
        break;
    case 9:
        t = D_8013FC38;
        n = 0x15;
        base = 0x268;
        break;
    case 10:
        t = D_8013FC70;
        n = 0x1E;
        base = 0x267;
        break;
    case 11:
        t = D_8013FCAC;
        n = 0xF;
        base = 0x438;
        break;
    case 12:
        t = D_8013FCE4;
        n = 0xC;
        base = 0x15D;
        break;
    case 13:
        t = D_8013FD28;
        n = 0xC;
        base = 0x24D;
        break;
    case 14:
        t = D_8013FD40;
        n = 0x1F;
        base = 0x1C8;
        break;
    case 15:
        t = D_8013FD78;
        n = 0xE;
        base = 0x1F8;
        break;
    case 16:
        t = D_8013FDD4;
        n = 0x1F;
        base = 0x2E2;
        break;
    case 17:
        t = D_8013FDF0;
        n = 0x11;
        base = 0x218;
        break;
    case 18:
        t = D_8013FE1C;
        n = 0xA;
        base = 0x143;
        break;
    case 19:
        t = D_8013FE98;
        n = 0x2;
        base = 0x61;
        break;
    default:
        return;
    }
    p = g_AreaVoiceDiscBaseSector + t[idx].a * 32 + base * 32;
    f_StartStreamedAudioRange(n, p, p + (t[idx].b + 1) * 32, 0);
}

// ASM by design: hand-written GTE routine (no stack frame, trapping add / addi / sub, `or rd, $zero, rs` moves: never emitted by gcc 2.8.1).
INCLUDE_ASM("asm/a07/nonmatchings/a07", f_DrawOverlayGt3Batch);

// ASM by design: hand-written GTE routine (no stack frame, trapping add / addi / sub, `or rd, $zero, rs` moves: never emitted by gcc 2.8.1).
INCLUDE_ASM("asm/a07/nonmatchings/a07", f_DrawOverlayGt4Batch);
