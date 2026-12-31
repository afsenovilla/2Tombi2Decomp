/* BIN/A02.BIN: Coal Mining Town. An area overlay: its actors, its terrain and drawing rules, and its scenes.
 * Only one area is in memory at a time, so the same address holds other code in another area. */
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

/* Moves actor X/Z by its yaw and field +0x44 speed. Returns zero when collision probing is disabled;
 * otherwise returns the forward scene-collision probe result. Called by the bounded-wander state machine and
 * another A02 actor. */
s32 f_AdvanceA02ActorForwardAndProbeCollision(Actor *actor, s32 b) {
    s32 s = (rcos(actor->rotY) * actor->speed) >> 4;
    s32 c = rsin(actor->rotY) * actor->speed;

    POS_X(actor) += s;
    POS_Z(actor) -= c >> 4;
    if (b != 0) {
        return f_ProbeA02ActorForwardSceneCollision(actor);
    }
    return 0;
}

extern s16 g_ScratchVectorA_s16Array[];
/* Builds an X/Z probe offset from yaw and field +0x80, supplies the vertical extent from +0x84/+0x86, and
 * tests the current A02 scene geometry. Returns whether the geometry query reports contact. */
s32 f_ProbeA02ActorForwardSceneCollision(Actor *actor) {
    s16 z = (-rsin(S16_AT(actor, 0x56)) * actor->radius) >> 12;
    s16 *v;

    v = g_ScratchVectorA_s16Array;
    v[0] = (rcos(S16_AT(actor, 0x56)) * actor->radius) >> 12;
    v[1] = actor->height - S16_AT(actor, 0x84);
    v[2] = z;
    return f_ResolveMeshWallCollisions(POS(actor), v) != 0;
}

typedef struct { s16 x, y, z, pad; } AreaSVec;
extern AreaSVec g_ScratchVectorA;
extern s32 D_8012C580[];
/* Tests the actor's position against the current interior/exterior floor geometry using the +0x2C coordinate
 * vector and the +0x84/+0x86 vertical extent. Caches a positive contact at +0x29; callers include Gran,
 * Charles, Tabby residents, and other A02 actors. */
s32 f_TestActorGroundContactAtCurrentPosition(Actor *actor) {
    s16 y;

    if (actor->onGround == 0) {
        g_ScratchVectorA.x = 0;
        y = actor->height - actor->heightOffset;
        g_ScratchVectorA.z = 0;
        g_ScratchVectorA.y = y;
        if (f_FindMeshGroundHeight(POS(actor), &g_ScratchVectorA, 0) > 0) {
            actor->onGround = 1;
        }
    }
    return actor->onGround;
}

typedef struct { s16 a, b, c, d; } SpeedRow8010A8D0;
extern SpeedRow8010A8D0 D_800A455C_SpeedRowArray[];
extern SpeedRow8010A8D0 D_800A4574_SpeedRow;
extern u8 g_SceneState_u8Array[];
extern u16 g_CameraYaw_u16;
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
    if (g_SceneState_u8Array[0xE] != 0 && g_SceneState_u8Array[0x45] != 0) {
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
    ang = (((f & 0x7F) << 5) - g_CameraYaw_u16 + 0x1000) & 0xFFF;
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
extern u8 g_TombaCutsceneControl;
extern u16 g_TombaTargetYaw;
extern u8 D_1F80027A;
extern u8 g_ItemUseState;
static inline void fall_step(Tomba *tomba)
{
    f_ResolveFreeRoamTombaGround(tomba);
    if (tomba->onGround != 0) {
        if (tomba->unk50 > 0x1E00) {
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
    ang = (((c & 0x7F) << 5) - g_CameraYaw_u16 + 0x1000) & 0xFFF;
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
extern u8 g_Tomba[];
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

extern s16 D_1F80018E;
extern u8 *D_1F800184;
extern u8 **g_ActorListAPrevious;
extern u8 g_ActorListAPreviousCount;
extern u8 g_ActorLoopCount_u8;
extern u8 **g_ActorListBPrevious;
extern u8 g_ActorListBPreviousCount;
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

typedef struct { u8 pad0[7]; u8 unk7; u8 pad8[0x29]; u8 unk31; s16 unk32; } AreaState808_7;
extern AreaState808_7 g_SceneState;
extern s16 g_WaterHeight;
extern s16 g_GroundHeight;
extern s16 g_GroundFlags_s16;
/* Finds the ground under Tomba in areas with free movement: below the body first, then ahead and behind. */
s32 f_ResolveFreeRoamTombaGround(Tomba *tomba) {
    u16 r;
    u8 *p;
    u8 *g;
    s16 s;
    s16 c;

    tomba->groundFlags = 0;
    if (tomba->onGround == 0) {
    AS_U16(tomba->y) += 0x20;
    if (AS_S16(tomba->appearanceFlags) >= 0) {
        r = AS_U16(tomba->radius);
    } else {
        r = tomba->radius / 2;
    }
    p = POS(tomba);
    g_ScratchVectorA.x = 0;
    g_ScratchVectorA.y = tomba->bodyHeight;
    g_ScratchVectorA.z = 0;
    tomba->onGround = f_FindMeshGroundHeight(p, &g_ScratchVectorA, 1);
    if (tomba->onGround == 0) {
        s = (-rsin(tomba->rotY) * (s16)r) >> 12;
        c = (rcos(tomba->rotY) * (s16)r) >> 12;
        g_ScratchVectorA.x = c;
        g_ScratchVectorA.y = tomba->bodyHeight;
        g_ScratchVectorA.z = s;
        tomba->onGround = f_FindMeshGroundHeight(p, &g_ScratchVectorA, 1);
        if (tomba->onGround == 0) {
            g_ScratchVectorA.x = -c;
            g_ScratchVectorA.y = tomba->bodyHeight;
            g_ScratchVectorA.z = -s;
            tomba->onGround = f_FindMeshGroundHeight(p, &g_ScratchVectorA, 1);
            if (tomba->onGround == 0) {
                g_WaterHeight = g_GroundHeight;
                goto end;
            }
        }
    }
    if (tomba->onGround == 0xFF) {
        tomba->y = -0x80C;
        g_WaterHeight = -0x780;
    } else {
        g_WaterHeight = g_GroundHeight;
    }
    if (g_ScriptedInteractionMode == 0 && tomba->state != 4 && tomba->subState < 2 && g_GroundFlags_s16 == 0x2009) {
        g = (u8 *)&g_SceneState;
        if (g[0xE] != 0 && g[0xF] == 7) {
            tomba->subState = 6;
            tomba->step = 0;
            tomba->subStep = 1;
        }
        g_GroundFlags_s16 = 0;
    }
    tomba->groundFlags = g_GroundFlags_s16;
    tomba->onGround &= 1;
    if (tomba->onGround != 0) {
        tomba->unk50 = 0;
        tomba->onGround |= 0x80;
    }
    } else if (tomba->z >= 0x2AF9) {
        tomba->groundFlags = 0x800;
    }
end:
    return tomba->onGround;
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

s32 f_ResolveMeshWallCollisions(s32 *pos, s16 *off);
void f_UpdateTinyTombaPanicRun(u8 *a) {
    s16 *v;
    s32 c;
    s32 sn;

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
        c = (rcos(S16_AT(a, 0x56)) * S16_AT(a, 0x44)) >> 4;
        sn = (rsin(S16_AT(a, 0x56)) * S16_AT(a, 0x44)) >> 4;
        S32_AT(a, 0x2C) += c;
        S32_AT(a, 0x34) -= sn;
        v = g_ScratchVectorA_s16Array;
        v[0] = 0;
        v[1] = S16_AT(a, 0x62);
        v[2] = 0;
        f_ResolveMeshWallCollisions((s32 *)(a + 0x2C), v);
        f_AdvanceActorSkeletalAnimation(a);
        U16_AT(a, 0x32) += 10;
        f_ResolveFreeRoamTombaGround(a);
        if (a[0x29] != 0 && (f_UpdateTombaFootstepEffects(a), a[0x29] != 0)) {
            if (S16_AT(a, 0x50) > 0x1E00) {
                f_PlaySoundEffect(3, 0, 0);
            }
            S16_AT(a, 0x50) = 0;
        } else {
            U16_AT(a, 0x50) += 0x800;
            if (S16_AT(a, 0x50) > 0x3000) {
                S16_AT(a, 0x50) = 0x3000;
            }
            S32_AT(a, 0x30) += S16_AT(a, 0x50) << 8;
        }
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
        if (tomba->unk50 > 0x1E00) {
            f_PlaySoundEffect(3, 0, 0);
        }
        tomba->unk50 = 0;
        return;
    }
    tomba->unk50 += 0x800;
    if (tomba->unk50 > 0x3000) {
        tomba->unk50 = 0x3000;
    }
    S32_AT(tomba, 0x30) += tomba->unk50 << 8;
}

extern s16 D_1F80026C;
extern s16 D_1F800270;
extern s16 D_1F800272;
extern s16 D_1F800276;
/* f_CalculateYawFromPositionToPoint, inlined (int parameters) */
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
    case 0:
        f_ResetTombaControlState(a);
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
            /* an opaque copy: the stores below go through the call's a0 */
            __asm__("" : "=r"(p2) : "0"(a));
            p2->unk4E = dx;
            p2->unk52 = dz;
            p2->timer = 0x10;
            p2->step++;
            f_SetTombaAnimationIfChanged(p2, 4, 6);
        }
        break;
    case 1:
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
    case 2:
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
    case 3:
        if (f_AdvanceActorSkeletalAnimation(a) == 1) {
            a[6]++;
        }
        break;
    case 4:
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
    case 5:
        f_AdvanceActorSkeletalAnimation(a);
        S16_AT(a, 0x56) = f_StepWrappedAngleToward(S16_AT(a, 0x7C), S16_AT(a, 0x56), 0x100);
        if (S16_AT(a, 0x56) == S16_AT(a, 0x7C)) {
            a[5] = 4;
            a[6] = 0;
        }
        break;
    case 6:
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
    case 8:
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
    case 9:
        f_AdvanceActorSkeletalAnimation(a);
        if (--S16_AT(a, 0x40) == 0) {
            f_RestorePreviousCameraMode();
            f_ResetTombaControlState(a);
            a[5] = 0;
            a[6] = 0;
            a[7] = 0;
        }
        break;
    case 10:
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

extern u8 g_GoldenPowder;
extern u16 g_FrameCounter;
extern u16 D_1F800210;
extern u16 D_800BF812;
extern s32 g_ContactAngle_s32;
extern u16 D_1F80008C;
void f_UpdateTinyTombaVillagePlayerState4_36(u8 *a)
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

void f_UpdateTinyTombaVillagePlayerState4_37(u8 *a)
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
        if (*(s16 *)(a + 0x50) > 0x1E00) {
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
extern u8 g_MaxHp;
extern u8 g_StoredEquippedClothes;
extern u16 D_801FE0E0;
extern u8 g_DiscReadPending_s8Array;
extern s32 D_800ED014;
extern u32 g_CurrentAreaResourceOffsets[];
/* Scene in which Tomba is cured: he walks to the place, gets all his health and AP state back, and loses his
 * bad statuses one after another; clothes that must be changed are read again from the disc. */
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
        g_TombaCutsceneControl = 1;
    case 11:
        f_AdvanceActorSkeletalAnimation(a);
        break;
    }
}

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
extern u16 g_AttackButton;
extern u16 g_ScriptedButtonsPressed;
extern u16 g_ScriptedButtonsHeld;
extern s16 D_1F8001C6;
extern u8 D_800BF81E;
static inline s32 d288_grab(Tomba *tomba) {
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
        return 0;
    }
    return 0;
}
/* Tomba standing still where he walks in every direction: read the pad, start to walk, fall, slide on a
 * slope, or go down the hatch. */
void f_UpdateTinyTombaStandAndWalk(Tomba *tomba) {
    s16 *v;
    s32 c;
    s32 sn;
    s32 x;
    s32 t;
    s32 s;
    u8 *e;
    PosV w;

    switch (tomba->step) {
    case 0: /* stop */
        tomba->speed = 0;
        if (tomba->dashing != 0) {
            f_SetTombaAnimationIfChanged(tomba, 0x11, 4);
        } else {
            f_SetTombaAnimationIfChanged(tomba, 2, 4);
        }
        tomba->supportY = 0;
        tomba->subStep = 0;
        tomba->step++;
    case 1: /* the direction, the speed, and the walls */
    case 2:
    case 3:
        f_ReadFreeRoamDirectionInput(tomba);
        f_UpdateFreeRoamDashSpeed(tomba);
        c = (rcos(tomba->rotY) * tomba->speed) >> 4;
        sn = (rsin(tomba->rotY) * tomba->speed) >> 4;
        POS_X(tomba) += c;
        POS_Z(tomba) -= sn;
        v = g_ScratchVectorA_s16Array;
        v[0] = 0;
        v[1] = S16_AT(tomba, 0x62);
        v[2] = 0;
        f_ResolveMeshWallCollisions((s32 *)(POS(tomba)), v);
        if (d288_grab(tomba) == 0) {
            /* nothing pressed: the idle animations */
            if (tomba->facing & 0x80) {
                if (g_ScriptedInteractionMode == 0) {
                    s = f_AdvanceActorSkeletalAnimation(tomba);
                    if (tomba->dashing != 0) {
                        f_SetTombaAnimationIfChanged(tomba, 0x11, 2);
                    } else {
                        if (tomba->animation == 0x11) {
                            f_SetTombaAnimationIfChanged(tomba, 2, 2);
                        }
                        f_UpdateTombaIdleAnimationSequence(tomba, s);
                    }
                } else {
                    f_SetTombaAnimationIfChanged(tomba, 2, 4);
                    f_AdvanceActorSkeletalAnimation(tomba);
                }
            } else {
                /* he starts to walk, with a puff of dust */
                tomba->subState = 1;
                tomba->step = 0;
                f_UpdateTombaGroundMovementAnimation(tomba, 1);
                {
                    u8 *q = POS(tomba);

                    w.x = *(s16 *)(q + 2);
                    w.y = *(s16 *)(q + 6) + tomba->heightOffset;
                    w.z = *(s16 *)(q + 0xA);
                }
                e = f_SpawnTransientEffectAtFixedPosition(0x35, &w, -0x5A);
                if (e != NULL) {
                    e[0x28] |= 0x80;
                }
            }
        }
        break;
    }
    f_ResolveFreeRoamTombaGround(tomba);
    /* on the ground or falling */
    if (tomba->onGround != 0) {
        if (tomba->unk50 > 0x1E00) {
            f_PlaySoundEffect(3, 0, 0);
        }
        tomba->unk50 = 0;
    } else {
        AS_U16(tomba->unk50) += 0x800;
        if (tomba->unk50 > 0x3000) {
            tomba->unk50 = 0x3000;
        }
        POS_Y(tomba) += tomba->unk50 << 8;
    }
    /* a steep slope that he faces: slide */
    if (tomba->subState < 2 && (tomba->groundFlags & 0xF000) == 0x1000 && abs((s16)(-0x8000 - (AS_U16(tomba->rotY) << 4))) < 0x2001) {
        tomba->subState = 5;
        tomba->step = 0;
        tomba->subStep = 0;
    }
    if (tomba->subState == 0) {
        if (tomba->state != 4) {
            t = 0x6C;
            if (AS_S16(tomba->appearanceFlags) & 0x8000) {
                t = 0x82;
            }
            x = AS_U16(tomba->x) - 0x2300;
            /* on the hatch of the ladder */
            if ((u16)(t + x) <= t * 2 && (u32)(AS_U16(tomba->z) - 0x2937) < 0x9F &&
                (u16)(AS_U16(tomba->y) + 0xDAC) < 0x141) {
                D_1F8001C6 = 1;
                tomba->subState = 6;
                tomba->step = 0;
                tomba->subStep = 0;
            }
        }
        D_800BF81E = 1;
    }
}

void f_UpdateTinyTombaWalk(Tomba *tomba) {
    s16 *v;
    s32 c;
    s32 sn;
    s32 x;
    s32 t;
    u8 *e;
    PosV w;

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
        c = (rcos(tomba->rotY) * tomba->speed) >> 4;
        sn = (rsin(tomba->rotY) * tomba->speed) >> 4;
        POS_X(tomba) += c;
        POS_Z(tomba) -= sn;
        v = g_ScratchVectorA_s16Array;
        v[0] = 0;
        v[1] = S16_AT(tomba, 0x62);
        v[2] = 0;
        f_ResolveMeshWallCollisions((s32 *)(POS(tomba)), v);
        f_AdvanceActorSkeletalAnimation(tomba);
        if (d288_grab(tomba) == 0 && tomba->moveSide == 2) {
            tomba->subState = 0;
            tomba->step = 0;
            if (tomba->dashing != 0) {
                f_SetTombaAnimationIfChanged(tomba, 0x11, 4);
            } else {
                f_SetTombaAnimationIfChanged(tomba, 2, 8);
            }
        }
        if (tomba->moveSide == 4 && !(g_FrameCounter & 3)) {
            {
                u8 *q = POS(tomba);

                w.x = *(s16 *)(q + 2);
                w.y = *(s16 *)(q + 6) + tomba->heightOffset;
                w.z = *(s16 *)(q + 0xA);
            }
            e = f_SpawnTransientEffectAtFixedPosition(0x35, &w, -0x5A);
            if (e != NULL) {
                e[0x28] |= 0x80;
            }
        }
        f_UpdateTombaFootstepEffects(tomba);
        f_ResolveFreeRoamTombaGround(tomba);
        if (tomba->onGround != 0) {
            if (tomba->unk50 > 0x1E00) {
                f_PlaySoundEffect(3, 0, 0);
            }
            tomba->unk50 = 0;
        } else {
            AS_U16(tomba->unk50) += 0x800;
            if (tomba->unk50 > 0x3000) {
                tomba->unk50 = 0x3000;
            }
            POS_Y(tomba) += tomba->unk50 << 8;
        }
        if (tomba->subState < 2 && (tomba->groundFlags & 0xF000) == 0x1000 && abs((s16)(-0x8000 - (AS_U16(tomba->rotY) << 4))) < 0x2001) {
            tomba->subState = 5;
            tomba->step = 0;
            tomba->subStep = 0;
        }
        if (tomba->subState == 1) {
            if (tomba->state != 4) {
                t = 0x6C;
                if (AS_S16(tomba->appearanceFlags) & 0x8000) {
                    t = 0x82;
                }
                x = AS_U16(tomba->x) - 0x2300;
                if ((u16)(t + x) <= t * 2 && (u32)(AS_U16(tomba->z) - 0x2937) < 0x9F &&
                    (u16)(AS_U16(tomba->y) + 0xDAC) < 0x141) {
                    D_1F8001C6 = 1;
                    tomba->subState = 6;
                    tomba->step = 0;
                    tomba->subStep = 0;
                }
            }
            D_800BF81E = 1;
        }
        break;
    }
}

u8 *f_AllocateWorldActor();
void f_UpdateFreeRoamWeaponActor(Actor *);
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
            a[0x146] = 0;
            a[5] = 0;
            a[6] = 0;
            a[7] = 0;
            f_SetTombaAnimationIfChanged(a, 2, 6);
        }
        break;
    }
}

extern u8 g_CameraState_u8Array[];
/* f_ClampPushedObjectToFloorEdge, inlined */
static inline void inl_8010F84C(u8 *a)
{
    u16 x = U16_AT(a, 0x2E);

    if ((u16)(x - 0x1BF0) < 0x1A8) {
        if (S16_AT(a, 0x36) < 0x28E1) {
            S16_AT(a, 0x36) = 0x28E1;
        }
    } else if ((u16)(x - 0x1D98) < 0xD80) {
        if (S16_AT(a, 0x36) < 0x29E0) {
            S16_AT(a, 0x36) = 0x29E0;
        }
    } else if ((s16)x >= 0x2B18 && S16_AT(a, 0x36) < 0x297B) {
        S16_AT(a, 0x36) = 0x297B;
    }
}
void f_UpdateTinyTombaPushObject(u8 *a)
{
    u8 *t = *(u8 **)(a + 0x10);
    s32 x, z;
    s32 n;

    switch (a[6]) {
    case 0:
        f_ReadFreeRoamDirectionInput(a);
        f_UpdateFreeRoamMovementSpeed(a);
        if (S16_AT(a, 0x44) != 0) {
            f_AdvanceActorSkeletalAnimation(a);
            if (!(g_FrameCounter & 0x1F)) {
                f_PlaySoundEffect(0x17, 0xA, 0);
            }
            if (!(g_FrameCounter & 7)) {
                if (g_FrameCounter & 8) {
                    f_PlaySoundEffect(0, -3, 0);
                } else {
                    f_PlaySoundEffect(0, 5, 0);
                }
            }
        }
        S16_AT(t, 0x56) = S16_AT(a, 0x56) - 0xC00;
        x = (rcos(S16_AT(a, 0x56)) * S16_AT(a, 0x44)) >> 4;
        z = (rsin(S16_AT(a, 0x56)) * S16_AT(a, 0x44)) >> 4;
        S32_AT(t, 0x2C) += x;
        S32_AT(t, 0x34) -= z;
        inl_8010F84C(t);
        g_ScratchVectorA.x = 0;
        g_ScratchVectorA.y = S16_AT(t, 0x86) - S16_AT(t, 0x84);
        g_ScratchVectorA.z = 0;
        f_ResolveMeshWallCollisions(t + 0x2C, &g_ScratchVectorA);
        x = (rcos(S16_AT(t, 0x56) + 0x400) * (S16_AT(a, 0x80) + S16_AT(t, 0x80) + 0x1E)) >> 12;
        z = (rsin(S16_AT(t, 0x56) + 0x400) * (S16_AT(a, 0x80) + S16_AT(t, 0x80) + 0x1E)) >> 12;
        S16_AT(a, 0x2E) = S16_AT(t, 0x2E) + x;
        S16_AT(a, 0x36) = S16_AT(t, 0x36) - z;
        g_ScratchVectorA.x = 0;
        g_ScratchVectorA.y = S16_AT(a, 0x62);
        g_ScratchVectorA.z = 0;
        f_ResolveMeshWallCollisions(a + 0x2C, &g_ScratchVectorA);
        {
            u32 m, n;
            s16 h = S16_AT(a, 0x2E);

            m = g_ButtonsPressedThisFrame;
            n = g_AttackButton;
            S16_AT(t, 0x2E) = h - x;
            S16_AT(t, 0x36) = S16_AT(a, 0x36) + z;
            if (m & n) {
            t[0xBF] = 0;
            t[0] = 1;
            a[5] = 0;
            a[6] = 0;
            a[7] = 0;
            f_SetTombaAnimationIfChanged(a, 2, 6);
        }
        }
        break;
    case 1:
        x = S16_AT(a, 0x7A) - S16_AT(t, 0x2E);
        z = S16_AT(a, 0x7E) - S16_AT(t, 0x36);
        do {
            x = (x << 8) / 16;
            z = (z << 8) / 16;
        } while (0);
        /* an opaque 1: it is loaded first and both the state increment and the call use it */
        __asm__("" : "=r"(n) : "0"(1));
        S16_AT(a, 0x4E) = x;
        S16_AT(a, 0x52) = z;
        S16_AT(a, 0x40) = 0x10;
        a[6] += n;
        {
            u8 *cam = g_CameraState_u8Array;

            *(s16 *)(cam + 0x6C) = 0x44C;
            *(s16 *)(cam + 0x6E) = 0x280;
        }
        f_SetCameraMode(n);
        break;
    case 2:
        f_AdvanceActorSkeletalAnimation(a);
        if (!(g_FrameCounter & 0x1F)) {
            f_PlaySoundEffect(0x17, 0xA, 0);
        }
        if (!(g_FrameCounter & 7)) {
            if (g_FrameCounter & 8) {
                f_PlaySoundEffect(0, -3, 0);
            } else {
                f_PlaySoundEffect(0, 5, 0);
            }
        }
        S32_AT(t, 0x2C) += S16_AT(a, 0x4E) << 8;
        S32_AT(t, 0x34) += S16_AT(a, 0x52) << 8;
        x = (rcos(S16_AT(t, 0x56) + 0x400) * (S16_AT(a, 0x80) + S16_AT(t, 0x80) + 0x1E)) >> 12;
        z = (rsin(S16_AT(t, 0x56) + 0x400) * (S16_AT(a, 0x80) + S16_AT(t, 0x80) + 0x1E)) >> 12;
        S16_AT(a, 0x2E) = S16_AT(t, 0x2E) + x;
        S16_AT(a, 0x36) = S16_AT(t, 0x36) - z;
        if (--S16_AT(a, 0x40) == 0) {
            a[6]++;
        }
        break;
    case 3:
        f_AdvanceActorSkeletalAnimation(a);
        {
            s16 r = f_StepWrappedAngleToward(0x400, S16_AT(a, 0x56), 0x80);
            s16 d = r - 0xC00;

            S16_AT(a, 0x56) = r;
            S16_AT(t, 0x56) = d;
            x = (rcos(d + 0x400) * (S16_AT(a, 0x80) + S16_AT(t, 0x80) + 0x1E)) >> 12;
        }
        z = (rsin(S16_AT(t, 0x56) + 0x400) * (S16_AT(a, 0x80) + S16_AT(t, 0x80) + 0x1E)) >> 12;
        S16_AT(a, 0x2E) = S16_AT(t, 0x2E) + x;
        S16_AT(a, 0x36) = S16_AT(t, 0x36) - z;
        if (S16_AT(a, 0x56) == 0x400) {
            a[6]++;
            t[0xBF] = 0;
            f_SetTombaAnimationIfChanged(a, 2, 6);
            S16_AT(a, 0x40) = 0x5A;
        }
        break;
    case 4:
        f_AdvanceActorSkeletalAnimation(a);
        if (--S16_AT(a, 0x40) == 0) {
            a[6]++;
            f_SetTombaAnimationIfChanged(a, 0xCD, 6);
            t[0xBF] = 1;
            S16_AT(a, 0x40) = 0x1E;
        }
        break;
    case 5:
        f_AdvanceActorSkeletalAnimation(a);
        if (--S16_AT(a, 0x40) == 0) {
            f_SetTombaAnimationIfChanged(a, 0xCE, 3);
            a[6] = 0;
            g_ScriptedInteractionMode = 0;
            f_ResetCameraDistanceAndPitch();
            f_RestorePreviousCameraMode();
        }
        break;
    }
}

void f_UpdateTinyTombaJumpAcross(Tomba *tomba) {
    switch (tomba->step) {
    case 0:
        f_SetTombaAnimationIfChanged(tomba, 0x63, 6);
        tomba->speed = -0x1400;
        tomba->step = 2;
        tomba->velY = -0x2E00;
        tomba->unk7C = 0x800;
        tomba->airState = 1;
        break;
    case 1:
        f_SetTombaAnimationIfChanged(tomba, 0x63, 6);
        tomba->speed = 0x1400;
        tomba->velY = -0x2E00;
        tomba->unk7C = 0;
        tomba->airState = 1;
        tomba->step++;
        break;
    case 2:
        f_AdvanceActorSkeletalAnimation(tomba);
        tomba->rotY = f_StepWrappedAngleToward(tomba->unk7C, tomba->rotY, 0x80);
        tomba->velY += 0x360;
        if (tomba->velY > 0) {
            tomba->airState = 2;
            tomba->step++;
        }
        POS_X(tomba) += tomba->speed << 8;
        POS_Y(tomba) += tomba->velY << 8;
        break;
    case 3:
        f_AdvanceActorSkeletalAnimation(tomba);
        tomba->rotY = f_StepWrappedAngleToward(tomba->unk7C, tomba->rotY, 0x80);
        tomba->velY += 0x360;
        if (tomba->velY > 0x2E00) {
            tomba->velY = 0x2E00;
        }
        POS_X(tomba) += tomba->speed << 8;
        POS_Y(tomba) += tomba->velY << 8;
        if (f_ResolveFreeRoamTombaGround(tomba) != 0) {
            f_PlaySoundEffect(3, 0, 0);
            tomba->airState = 0;
            tomba->speed = 0;
            tomba->subState = 0;
            tomba->step = 0;
        }
        break;
    }
}

static inline s32 e3d8_probe(s32 *pos, Tomba *tomba) {
    s16 *v = g_ScratchVectorA_s16Array;

    v[0] = 0;
    v[1] = S16_AT(tomba, 0x62);
    v[2] = 0;
    return f_FindMeshGroundHeight(pos, v, 0);
}
/* Tomba goes down (a[7] = 0) or up (1) a hatch with a ladder: walk to it, turn round, climb, and get off at
 * the other end; on the way up he jumps out of it. */
void f_UpdateTinyTombaHatchLadder(u8 *a) {
    s16 *v;
    s32 c;
    s32 sn;
    s16 dx;
    s16 dz;

    switch (a[6]) {
    case 0: /* where the ladder is */
        {
            if (a[7] == 0) {
                dx = 0x2300 - U16_AT(a, 0x2E);
                dz = 0x2968 - U16_AT(a, 0x36);
            } else {
                dx = 0x26E8 - U16_AT(a, 0x2E);
                dz = 0x2A40 - U16_AT(a, 0x36);
            }
            S16_AT(a, 0x7C) = ratan2(-dz, dx) & 0xFFF;
            a[6]++;
            S16_AT(a, 0x40) = 10;
            S16_AT(a, 0x4E) = (dx << 8) / 10;
            S16_AT(a, 0x52) = (dz << 8) / 10;
            f_SetTombaAnimationIfChanged(a, 4, 6);
        }
        break;
    case 1:
        S16_AT(a, 0x56) = f_StepWrappedAngleToward(S16_AT(a, 0x7C), S16_AT(a, 0x56), 0x100);
        f_AdvanceActorSkeletalAnimation(a);
        S32_AT(a, 0x2C) += S16_AT(a, 0x4E) << 8;
        S32_AT(a, 0x34) += S16_AT(a, 0x52) << 8;
        if (--S16_AT(a, 0x40) == 0) {
            a[6]++;
            f_SetTombaAnimationIfChanged(a, 2, 6);
        }
        break;
    case 2: /* He turns his back to it. */
        f_AdvanceActorSkeletalAnimation(a);
        S16_AT(a, 0x56) = f_StepWrappedAngleToward(0xC00, S16_AT(a, 0x56), 0x100);
        if (S16_AT(a, 0x56) == 0xC00) {
            if (a[7] == 0) {
                a[0x29] = 0;
                g_WaterHeight = 0;
                S16_AT(a, 0x32) += 0x40;
                S16_AT(a, 0x36) -= 0x6E;
                f_SetTombaAnimationIfChanged(a, 0x42, 4);
            } else {
                f_SetTombaAnimationIfChanged(a, 0x41, 4);
            }
            a[6]++;
        }
        break;
    case 3: /* climbing, until the darkness covers him */
        f_AdvanceActorSkeletalAnimation(a);
        if (a[7] == 0) {
            S16_AT(a, 0x32) += 0x14;
            if (S16_AT(a, 0x32) > -0x848) {
                S16_AT(a, 0x32) = -0x848;
            }
            if (S16_AT(a, 0x32) >= -0xADB) {
                S16_AT(a, 0x6A) = 0x2009;
            }
        } else {
            S16_AT(a, 0x32) -= 0x14;
            if (S16_AT(a, 0x32) < -0xCE4) {
                S16_AT(a, 0x32) = -0xCE4;
            }
            if (S16_AT(a, 0x32) < -0xA78) {
                S16_AT(a, 0x6A) = 0x2009;
            }
        }
        goto snd;
    case 4: /* the rest of the way */
        f_AdvanceActorSkeletalAnimation(a);
        if (a[7] == 0) {
            S16_AT(a, 0x32) += 0x14;
            a[0x29] = e3d8_probe((s32 *)(a + 0x2C), a);
            /* the ground below */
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
            S16_AT(a, 0x32) -= 0x14;
            /* the top */
            if (S16_AT(a, 0x32) < -0xC7C) {
                S16_AT(a, 0x32) = -0xC7C;
                a[6] = 6;
                f_SetTombaAnimationIfChanged(a, 0x19, 2);
            }
        }
    snd:
        if (!(g_FrameCounter & 3)) {
            f_PlaySoundEffect(5, 3, -0x3C);
        }
        break;
    case 5: /* below: turn and give the controls back */
        f_AdvanceActorSkeletalAnimation(a);
        S16_AT(a, 0x56) = f_StepWrappedAngleToward(0x400, S16_AT(a, 0x56), 0x100);
        if (S16_AT(a, 0x56) == 0x400) {
            a[4] = 4;
            a[5] = 0x24;
            a[6] = 0;
        }
        break;
    case 6: /* above: he jumps out */
        if (S16_AT(a, 0x17E) >= 0) {
            S16_AT(a, 0x32) -= 0x30;
        } else {
            S16_AT(a, 0x32) -= 0x18;
        }
        f_AdvanceActorSkeletalAnimation(a);
        if (U16_AT(*(u8 **)(a + 0x38), 2) >= 2) {
            S16_AT(a, 0x44) = 0x1800;
            a[0x145] = 1;
            S16_AT(a, 0x4A) = 0;
            a[6]++;
        }
        break;
    case 7: /* up */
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
    case 8: /* and down */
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
        /* on the ground */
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

void f_UpdateTinyTombaKnockback(Tomba *tomba)
{
    s32 d;
    s32 e;

    switch (tomba->step) {
    case 0:
        f_PlaySoundEffect(0x23, 0, 0);
        f_SetTombaAnimationIfChanged(tomba, 0x57, 0);
        tomba->speed = 0x1000;
        tomba->unk7C = tomba->hitAngle << 4;
        tomba->step++;
        break;
    case 1:
        f_AdvanceActorSkeletalAnimation(tomba);
        tomba->rotY = f_StepWrappedAngleToward((s16)(tomba->unk7C + 0x800), tomba->rotY, 0x80);
        d = (rcos(tomba->unk7C) * tomba->speed) >> 4;
        e = (rsin(tomba->unk7C) * tomba->speed) >> 4;
        POS_X(tomba) += d;
        POS_Z(tomba) -= e;
        tomba->speed -= 0x100;
        if (tomba->speed < 0) {
            tomba->speed = 0;
            tomba->step++;
            f_SetTombaAnimationIfChanged(tomba, 2, 7);
        }
        break;
    case 2:
        f_AdvanceActorSkeletalAnimation(tomba);
        tomba->subState = 0;
        tomba->step = 0;
        tomba->subStep = 0;
        tomba->flags &= 3;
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
        g_SceneState_u8Array[6] = 0;
        f_QueueItemMessage(g_SceneState_u8Array[3], 1);
        if (g_SceneState_u8Array[2] == 2) {
            tomba->flags |= 2;
        } else if (g_SceneState_u8Array[2] == 3) {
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
            g_SceneState_u8Array[2] = 0;
            g_SceneState_u8Array[6] = 1;
        }
        break;
    case 3:
        f_AdvanceActorSkeletalAnimation(tomba);
        break;
    }
}

extern u16 g_DashButton;
/* f_UpdateTombaWaitForPause, inlined */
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
void f_UpdateTinyTombaVillagePlayerState1(Tomba *tomba) {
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
            g_ScriptedButtonsPressed = 0;
            g_ScriptedButtonsHeld = 0;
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
            g_ScriptedButtonsPressed = 0;
            g_ScriptedButtonsHeld = 0;
        }
        break;
    case 0x3:
        f_SpawnFreeRoamWeaponActor(tomba);
        break;
    case 0x4:
        inl_8010F948(tomba);
        break;
    case 0x5:
        f_UpdateTinyTombaJumpAcross(tomba);
        break;
    case 0x6:
        f_UpdateTinyTombaHatchLadder(tomba);
        break;
    case 0x7:
        f_UpdateTinyTombaKnockback(tomba);
        break;
    case 0x11:
        f_UpdateTombaEquipmentChangeAction(tomba);
        break;
    case 0x12:
        f_UpdateFreeRoamItemUseAction(tomba);
        if (g_ScriptedInteractionMode != 0) {
            if (g_ItemUseState < 4) {
                tomba->flags = 3;
            }
            tomba->state = 4;
            g_ScriptedButtonsPressed = 0;
            g_ScriptedButtonsHeld = 0;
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
        if (g_ScriptedInteractionMode != 0) {
            tomba->flags = 3;
            g_TombaCutsceneControl = 1;
            tomba->state = 4;
            g_ScriptedButtonsPressed = 0;
            g_ScriptedButtonsHeld = 0;
        }
        break;
    }
}

extern u8 g_GameplayPhase;
extern u8 g_UsingItem;
extern s16 D_800E7EFE;
void f_UpdateTinyTombaVillagePlayerState4(Tomba *tomba) {
    s32 k;

    switch (tomba->subState) {
    case 0x0:
        f_UpdateTinyTombaStandAndWalk(tomba);
        break;
    case 0x1:
        f_UpdateTinyTombaWalk(tomba);
        return;
    case 0x2:
        f_UpdateTinyTombaPushObject(tomba);
        if (g_ScriptedInteractionMode == 0) {
            g_TombaCutsceneControl = 0;
            tomba->state = 1;
        }
        return;
    case 0x3:
        f_SpawnFreeRoamWeaponActor(tomba);
        return;
    case 0x4:
        inl_8010F948(tomba);
        return;
    case 0x5:
        f_UpdateTinyTombaJumpAcross(tomba);
        return;
    case 0x6:
        f_UpdateTinyTombaHatchLadder(tomba);
        return;
    case 0x7:
        f_UpdateTinyTombaKnockback(tomba);
        return;
    case 0x11:
        f_UpdateTombaEquipmentChangeAction(tomba);
        return;
    case 0x12:
        f_UpdateFreeRoamItemUseAction(tomba);
        break;
    case 0x38:
        f_UpdateTinyTombaStunned(tomba);
        return;
    case 0x39:
        f_UpdateTinyTombaPanicRun(tomba);
        return;
    case 0x3A:
        f_UpdateTombaClothesTransformationAction(tomba);
        return;
    case 0x1B:
        f_UpdateTombaEvilPigRobePower(tomba);
        if (g_UsingItem != 0) {
            return;
        }
        g_ScriptedInteractionMode = 0;
        goto set20;
    case 0x1E:
        f_UpdateFreeRoamTurnToTargetYaw(tomba);
        break;
    case 0x1F:
        f_UpdateTinyTombaWalkToInteraction(tomba);
        break;
    case 0x20:
        switch (tomba->step) {
        case 0:
            f_SetTombaAnimationIfChanged(tomba, 2, 6);
            tomba->step++;
        case 1:
            g_TombaCutsceneControl = 0;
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
    case 0x21:
        switch (tomba->step) {
        case 0:
            tomba->step++;
        case 1:
            f_AdvanceActorSkeletalAnimation(tomba);
            g_TombaCutsceneControl = 1;
            break;
        }
        break;
    case 0x22:
        switch (tomba->step) {
        case 0:
            g_TombaCutsceneControl = 0;
            tomba->step++;
        case 1:
            if (f_AdvanceActorSkeletalAnimation(tomba) == 1) {
                g_TombaCutsceneControl = 1;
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
                if (tomba->unk50 > 0x1E00) {
                    f_PlaySoundEffect(3, 0, 0);
                }
                tomba->unk50 = 0;
            }
            break;
        }
        break;
    case 0x23:
        S16_AT(tomba, 0x58) = 0;
        g_TombaCutsceneControl = 0;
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
    case 0x26:
        switch (tomba->step) {
        case 0:
            g_TombaCutsceneControl = 0;
            tomba->step++;
        case 1:
            if (f_AdvanceActorSkeletalAnimation(tomba) == 1) {
                f_SetTombaAnimationIfChanged(tomba, 2, 4);
                g_TombaCutsceneControl = 1;
            }
            if ((s32)D_1F800184 == 1) {
                goto zero;
            }
            f_ResolveFreeRoamTombaGround(tomba);
            if (tomba->onGround == 0) {
                goto add;
            }
            __asm__ volatile(""); /* keeps this copy of the call apart from the one above */
            goto land;
        }
        break;
    case 0x27:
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
    add:
        tomba->unk50 += 0x800;
        if (tomba->unk50 > 0x3000) {
            tomba->unk50 = 0x3000;
        }
        S32_AT(tomba, 0x30) += tomba->unk50 << 8;
        break;
    case 0x28:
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
    default:
        return;
    }
    if (g_ScriptedInteractionMode == 0) {
    set20:
        tomba->subState = 0x20;
        tomba->step = 0;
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

s32 f_StartVillagePlayerState6(u8 *a) {
    s32 r;
    s32 d;

    if (a[4] == 4) {
        return 0;
    }
    r = 0x6C;
    if (*(s16 *)(a + 0x17E) & 0x8000) {
        r = 0x82;
    }
    d = *(u16 *)(a + 0x2E) - 0x2300;
    if ((u16)(r + d) <= r * 2 && (u32)(*(u16 *)(a + 0x36) - 0x2937) < 0x9F) {
        if ((u16)(*(u16 *)(a + 0x32) + 0xDAC) < 0x141) {
            D_1F8001C6 = 1;
            a[5] = 6;
            a[6] = 0;
            a[7] = 0;
            return 1;
        }
    } else {
        return 0;
    }
    return 0;
}

void f_ClampPushedObjectToFloorEdge(u8 *a) {
    u16 x = U16_AT(a, 0x2E);

    if ((u16)(x - 0x1BF0) < 0x1A8) {
        if (S16_AT(a, 0x36) < 0x28E1) {
            S16_AT(a, 0x36) = 0x28E1;
        }
    } else if ((u16)(x - 0x1D98) < 0xD80) {
        if (S16_AT(a, 0x36) < 0x29E0) {
            S16_AT(a, 0x36) = 0x29E0;
        }
    } else if ((s16)x >= 0x2B18 && S16_AT(a, 0x36) < 0x297B) {
        S16_AT(a, 0x36) = 0x297B;
    }
}

extern s32 D_8012B5BC[];
void f_StartVillagePlayerState5(u8 *a) {
    s32 d;

    if (a[5] < 2 && (S16_AT(a, 0x6A) & 0xF000) == 0x1000) {
        d = (s16)(-0x8000 - (S16_AT(a, 0x56) << 4));
        if (d < 0) {
            d = -d;
        }
        if (d <= 0x2000) {
            a[5] = 5;
            a[6] = 0;
            a[7] = 0;
        }
    }
}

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

extern u8 g_AreaSection;
void f_UpdateTinyTombaShadowActor(Actor *a);
void f_InitializeTinyTomba(Tomba *tomba) {
    u8 *e;
    s32 m;

    f_SpawnFreeRoamMovementHintController();
    tomba->active = 1;
    m = g_GameplayPhase;
    tomba->groundFlags = 0;
    if (m == 5) {
        if (g_AreaSection == 1) {
            goto c00;
        }
        tomba->rotY = 0x400;
    } else if (g_AreaSection == 8) {
        g_ScriptedInteractionMode = 2;
        tomba->state = 4;
        tomba->rotY = 0x800;
    } else {
    c00:
        tomba->rotY = 0xC00;
    }
    tomba->rotZ = 0;
    tomba->recoveryTimer = 0;
    f_SetTombaAnimationIfChanged(tomba, 2, 0);
    e = f_SpawnLinkedActorShadow(tomba);
    if (e != NULL) {
        VOIDP_AT(e, 0x1C) = f_UpdateTinyTombaShadowActor;
    }
    D_1F8001C6 = 0;
}

s32 f_PushTombaOutOfBox(Tomba *tomba, u16 *e)
{
    s16 m, m2;
    s16 dx, wx, dz, wz, adx, adz, px, pz;

    if (AS_S16(tomba->appearanceFlags) < 0) {
        m = 0x14;
        m2 = 0x28;
    } else {
        m = 0;
        m2 = 0;
    }
    dx = AS_U16(tomba->x) - e[0];
    adx = dx;
    wx = m + (e[1] + AS_U16(tomba->radius));
    px = wx;
    if ((u16)(dx + wx) > (s16)e[1] * 2 + tomba->width + m2) {
        return 0;
    }
    dz = AS_U16(tomba->z) - e[2];
    adz = dz;
    wz = m + (e[3] + AS_U16(tomba->radius));
    pz = wz;
    if ((u16)(dz + wz) > (s16)e[3] * 2 + tomba->width + m2) {
        return 0;
    }
    if (dx < 0) {
        adx = -dx;
        px = -wx;
    }
    if (dz < 0) {
        adz = -dz;
        pz = -wz;
    }
    if (wx - adx < wz - adz) {
        tomba->x = e[0] + px;
        if (px < 0) {
            return 3;
        }
        return 1;
    }
    tomba->z = e[2] + pz;
    if (pz < 0) {
        return 2;
    }
    return 4;
}

s32 f_PushTombaOutOfActorBox(Tomba *tomba, Actor *actor)
{
    s16 m;
    s16 dx, w, dz, adx, adz, px, pz;
    s32 k;

    m = 0;
    if (AS_S16(tomba->appearanceFlags) < 0) {
        m = 0x32;
    }
    dx = AS_U16(tomba->x) - AS_U16(actor->x);
    adx = dx;
    w = m + (AS_U16(actor->radius) + AS_U16(tomba->radius));
    px = w;
    if ((u16)(dx + w) > (k = actor->width + tomba->width + m * 2)) {
        return 0;
    }
    dz = AS_U16(tomba->z) - AS_U16(actor->z);
    adz = dz;
    if ((u16)(dz + w) > k) {
        return 0;
    }
    if ((u16)(AS_U16(tomba->y) - AS_U16(actor->y) + (AS_U16(actor->heightOffset) + AS_U16(tomba->heightOffset))) > tomba->height + actor->height) {
        return 0;
    }
    if (dx < 0) {
        adx = -dx;
        px = -w;
    }
    pz = w;
    if (dz < 0) {
        adz = -dz;
        pz = -w;
    }
    if (w - adx < w - adz) {
        tomba->x = AS_U16(actor->x) + px;
        return 2;
    } else {
        tomba->z = AS_U16(actor->z) + pz;
        return 1;
    }
}

s32 f_TipWheelbarrowSand(u8 *a, s32 r, s32 h) {
    u8 **l;
    u8 *e;
    s16 dx;
    s16 dz;
    s32 k;
    u16 d;

    l = g_ActorListBPrevious;
    g_ActorLoopCount_u8 = g_ActorListBPreviousCount;
    while (g_ActorLoopCount_u8 != 0) {
        e = *l;
        g_ActorLoopCount_u8--;
        l++;
        k = e[0];
        if (k == 1 && e[2] == 0x22) {
            dx = *(u16 *)(a + 0x2C) - *(u16 *)(e + 0x2E);
            dz = *(u16 *)(a + 0x34) - *(u16 *)(e + 0x36);
            d = SquareRoot0(dx * dx + dz * dz);
            if (r + *(s16 *)(e + 0x80) < d) {
                return 0;
            }
            if ((u16)((*(u16 *)(a + 0x30) - *(u16 *)(e + 0x32)) + (*(u16 *)(e + 0x84) + h)) > h * 2 + *(s16 *)(e + 0x86)) {
                return 0;
            }
            e[0x2B] = k;
            return 1;
        }
    }
    return 0;
}

extern s16 D_1F80018C;
extern u8 g_TimeStopped;
void f_HandleTombaMineCartContact(Tomba *tomba, Actor *actor)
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

extern u16 g_ContactAngle;
extern u8 D_800BFABA;
void f_HandleTombaPushableMachineContact(Tomba *tomba, Actor *actor)
{
    s32 ang;
    s16 d;
    s32 s;
    s32 c;

    if (actor->subtype == 0) {
        f_PushTombaOutOfActorBox(tomba, actor);
        return;
    }
    if (f_TestActorCylinderOverlapWithRadius(tomba, actor, actor->radius + 0x64) == 0) {
        return;
    }
    ang = g_ContactAngle & 0xFFF;
    if (!(tomba->statusFlags & 7) && D_1F80018E == 0 && g_ScriptedInteractionMode == 0 && !(actor->flags & 2) && D_800BFABA != 0) {
        if (actor->subtype < 0x64) {
            d = -0x400;
            if (actor->z > tomba->z) {
                d = 0x400;
            }
        } else {
            d = 0x400;
        }
        s = (rcos(actor->rotY + d) * (actor->radius + tomba->radius + 0x78)) >> 12;
        c = (rsin(actor->rotY + d) * (actor->radius + tomba->radius + 0x78)) >> 12;
        if (abs((s16)((ang - tomba->rotY) << 4)) < 0x2001 && (tomba->subState != 0x1F || actor == tomba->linked)) {
            D_1F80018E = 0x1100;
            D_1F800184 = actor;
            D_1F80026C = s;
            D_1F800270 = c;
            D_800BF840 = 0x4E;
        }
    }
    f_PushTombaOutOfActorBox(tomba, actor);
}

void f_HandleTombaTalkingNpcContactScaled(Tomba *tomba, Actor *actor, s32 k)
{
    s16 ang;

    if (f_TestActorCylinderOverlapWithRadius(tomba, actor, actor->radius * k) == 0) {
        return;
    }
    ang = g_ContactAngle & 0xFFF;
    if ((actor->variant == 0x25 || !(AS_S16(tomba->appearanceFlags) & 0x8200)) && D_1F80018E == 0 && g_ScriptedInteractionMode == 0 && !(actor->flags & 2)) {
        if (abs((s16)((ang - AS_U16(tomba->rotY)) << 4)) < 0x2001 && (tomba->subState != 0x1F || actor == tomba->linked)) {
            do {
                D_1F80018E = 0x1200;
            } while (0);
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

extern u8 D_800BF9C7;
extern u8 g_EventBuryItInTheSand;
void f_HandleTombaCutsceneTriggerContact(Tomba *tomba, Actor *actor)
{
    s16 ang;
    u8 k;

    if (actor->flags & 2) {
        return;
    }
    if (f_TestActorCylinderOverlapWithRadius(tomba, actor, actor->radius * 3) == 0) {
        return;
    }
    if (g_ScriptedInteractionMode == 0 && (u16)(AS_U16(tomba->x) - AS_U16(actor->x) + 0x96) < 0x12D) {
        if (tomba->subState < 2) {
            if (!(D_800BF9C7 & 0x80)) {
                g_ScriptedInteractionMode = 2;
                actor->onGround = 1;
            }
        } else if (g_EventBuryItInTheSand != 0xFF && tomba->subState == 2) {
            k = (PTR_AT(tomba, 0x10))[8];
            if (k == tomba->subState) {
                tomba->step = 1;
                S16_AT(tomba, 0x7A) = 0x230C;
                g_ScriptedInteractionMode = k;
                tomba->unk7E = 0x2B4E;
            }
        }
    }
    if (tomba->radius + actor->radius >= D_1F80008C) {
        s32 s;
        s32 c;

        ang = (g_ContactAngle + 0x800) & 0xFFF;
        s = (rcos(ang) * (tomba->radius + actor->radius)) >> 12;
        c = rsin(ang) * (tomba->radius + actor->radius);
        tomba->x = AS_U16(actor->x) + s;
        tomba->z = AS_U16(actor->z) - (c >> 12);
    }
}

void f_HandleTombaTalkingNpcContact(Tomba *tomba, Actor *actor)
{
    s16 ang;

    if (AS_S16(tomba->appearanceFlags) & 0x8200) {
        if (f_TestActorCylinderOverlapWithRadius(tomba, actor, actor->radius) == 0) {
            return;
        }
        ang = g_ContactAngle & 0xFFF;
    } else {
        if (f_TestActorCylinderOverlapWithRadius(tomba, actor, actor->radius * 2) == 0) {
            return;
        }
        actor->hitAngle = 1;
        if (D_1F80008C > tomba->radius + actor->radius + 0x5A) {
            return;
        }
        actor->hitAngle = 2;
        ang = g_ContactAngle & 0xFFF;
        if (g_ScriptedInteractionMode == 0 && !(actor->flags & 2) && abs((s16)((ang - AS_U16(tomba->rotY)) << 4)) < 0x2001) {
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

s32 f_LandTombaOnPlatformPartX(Tomba *tomba, Actor *actor, u8 *c)
{
    s32 r;
    u8 k;
    u16 d;

    s32 w;

    r = 0x32;
    if (tomba->renderMode & 0x10) {
        r = 0x5A;
    }
    if ((u16)(AS_U16(tomba->y) - U16_AT(c, 0x30) + (AS_U16(tomba->heightOffset) + AS_U16(actor->heightOffset))) > tomba->height + actor->height) {
        return 0;
    }
    w = AS_U16(actor->radius);
    if ((u16)(AS_U16(tomba->x) - U16_AT(c, 0x2C) + (r + w)) > r * 2 + actor->width) {
        return 0;
    }
    if (c[0x3E] == 1) {
        d = r + (AS_U16(tomba->z) - U16_AT(c, 0x34) + 0x118);
        if (d > r * 2 + 0x230) {
            return 0;
        }
    } else {
        d = r + (AS_U16(tomba->z) - U16_AT(c, 0x34) + 0x8C);
        if (d > r * 2 + 0x118) {
            return 0;
        }
    }
    if (tomba->z > S16_AT(c, 0x34) + 0x8C) {
        tomba->z = U16_AT(c, 0x34) + 0x8C;
    } else if (tomba->z < S16_AT(c, 0x34) - 0x8C) {
        tomba->z = U16_AT(c, 0x34) - 0x8C;
    }
    k = c[0x3E];
    if (k == 1 && tomba->x >= S16_AT(c, 0x2C) + actor->radius - 0xC8) {
        if (abs((s16)-(AS_U16(tomba->rotY) << 4)) < 0x2001 && tomba->subState < 2) {
            tomba->subState = 5;
            tomba->step = k;
            tomba->subStep = 0;
        }
    }
    if (tomba->airState & 1) {
        return 0;
    }
    AS_U16(tomba->x) -= 10;
    if (tomba->y >= S16_AT(c, 0x30) - actor->heightOffset - tomba->heightOffset) {
        tomba->y = U16_AT(c, 0x30) - AS_U16(actor->heightOffset) - AS_U16(tomba->heightOffset);
        f_ApplyTombaSupportedContactState(tomba);
    }
}

s32 f_LandTombaOnPlatformPartNearEnd(Tomba *tomba, Actor *actor, u8 *c)
{
    s32 r;
    s32 w;
    u16 d;

    r = 0x32;
    if (tomba->renderMode & 0x10) {
        r = 0x5A;
    }
    if ((u16)(AS_U16(tomba->y) - U16_AT(c, 0x30) + (AS_U16(tomba->heightOffset) + AS_U16(actor->heightOffset))) > tomba->height + actor->height) {
        return 0;
    }
    w = AS_U16(actor->radius);
    d = AS_U16(tomba->x) - U16_AT(c, 0x2C) + (r + w);
    if (d > r * 2 + actor->width) {
        return 0;
    }
    if ((u16)(r + (AS_U16(tomba->z) - U16_AT(c, 0x34) + 0x8C)) > r * 2 + 0x118) {
        return 0;
    }
    if (tomba->x > S32_AT(c, 0x2C) + actor->radius) {
        tomba->x = U16_AT(c, 0x2C) + AS_U16(actor->radius);
    }
    d = AS_U16(tomba->x) - U16_AT(actor->parts[10], 0x2C) + 0x8C;
    if (d < 0x119) {
        if (tomba->z < S16_AT(c, 0x34) - 0x8C) {
            tomba->z = U16_AT(c, 0x34) - 0x8C;
        }
    } else if (tomba->z > S16_AT(c, 0x34) + 0x8C) {
        tomba->z = U16_AT(c, 0x34) + 0x8C;
    } else if (tomba->z < S16_AT(c, 0x34) - 0x8C) {
        tomba->z = U16_AT(c, 0x34) - 0x8C;
    }
    AS_U16(tomba->x) -= 10;
    if (tomba->y >= S16_AT(c, 0x30) - actor->heightOffset - tomba->heightOffset) {
        tomba->y = U16_AT(c, 0x30) - AS_U16(actor->heightOffset) - AS_U16(tomba->heightOffset);
        f_ApplyTombaSupportedContactState(tomba);
    }
}

s32 f_LandTombaOnPlatformPartZ(Tomba *tomba, Actor *actor, u8 *c)
{
    s32 r;
    s16 x;
    s32 w;

    r = 0x32;
    if (tomba->renderMode & 0x10) {
        r = 0x5A;
    }
    if ((u16)(AS_U16(tomba->y) - (u16)S32_AT(c, 0x30) + (AS_U16(tomba->heightOffset) + AS_U16(actor->heightOffset))) > tomba->height + actor->height) {
        return 0;
    }
    w = AS_U16(actor->radius);
    if ((u16)(AS_U16(tomba->z) - (u16)S32_AT(c, 0x34) + (r + w)) > r * 2 + actor->width) {
        return 0;
    }
    if ((u16)(r + (AS_U16(tomba->x) - (u16)S32_AT(c, 0x2C) + 0x8C)) > r * 2 + 0x118) {
        return 0;
    }
    x = AS_U16(tomba->x);
    if (x < S32_AT(c, 0x2C) - 0x8C) {
        tomba->x = (u16)S32_AT(c, 0x2C) - 0x8C;
    } else if (tomba->z < S32_AT(c, 0x34) + (s16)w - 0x118 && S32_AT(c, 0x2C) + 0x8C < x) {
        tomba->x = (u16)S32_AT(c, 0x2C) + 0x8C;
    }
    if (S32_AT(c, 0x34) + actor->radius < tomba->z) {
        tomba->z = (u16)S32_AT(c, 0x34) + AS_U16(actor->radius);
    }
    AS_U16(tomba->z) -= 10;
    if (tomba->y >= S32_AT(c, 0x30) - actor->heightOffset - tomba->heightOffset) {
        tomba->y = (u16)S32_AT(c, 0x30) - AS_U16(actor->heightOffset) - AS_U16(tomba->heightOffset);
        f_ApplyTombaSupportedContactState(tomba);
    }
}

extern s32 D_1F800094;
/* Collision of Tomba with a block that has a sloping top. D_1F800094 set = push him out by the nearest side. */
s32 f_ResolveTombaCornerPlatformPart(Tomba *tomba, Actor *actor, u8 *c)
{
    s32 m;
    s32 hw, hd;
    s32 rx, rz, t;
    u16 us;
    s16 dx, dz;
    s16 px, pz;
    s16 ox, oz;
    s32 z, cz;
    s16 q;
    s32 ah;
    s32 lim;
    s32 k;
    s16 sa;
    s32 top;

    m = 0x32;
    /* his width */
    if (tomba->renderMode & 0x10) {
        m = 0x5A;
    }
    if (D_1F800094 != 0) {
        hw = m + 0x118;
        rx = AS_U16(tomba->x) - U16_AT(c, 0x2C);
        dx = rx;
        if ((u16)(rx + hw) > m * 2 + 0x230) {
            goto ret0;
        }
        hd = m + 0x8C;
        rz = AS_U16(tomba->z) - U16_AT(c, 0x34);
        dz = rz;
        us = rz + hd;
        oz = hd;
        if (us > m * 2 + 0x118) {
            goto ret0;
        }
        px = hw;
        if ((s16)rx < 0) {
            dx = -rx;
            ox = -hw;
        } else {
            px = m;
            ox = m;
        }
        pz = oz;
        if (dz < 0) {
            dz = -dz;
            oz = -oz;
        } else {
            t = m + 0x8C;
            pz = t;
            oz = t;
        }
        /* the shorter way out */
        if (px - dx < pz - dz) {
            tomba->x = U16_AT(c, 0x2C) + ox;
        } else {
            tomba->z = U16_AT(c, 0x34) + oz;
        }
        return 1;
    }
    /* on the top: too far away? */
    if ((u16)(AS_U16(tomba->y) - U16_AT(c, 0x30) + 0x12C + (AS_U16(tomba->heightOffset) + AS_U16(actor->heightOffset))) > tomba->height + actor->height + 0x258) {
        return 0;
    }
    t = AS_U16(tomba->x) - U16_AT(c, 0x2C) + 0xFA;
    if ((u16)(m + t) > m * 2 + 0x334) {
        return 0;
    }
    z = AS_U16(tomba->z);
    cz = U16_AT(c, 0x34);
    t = z - cz + 0x8C;
    us = m + t;
    if (us > m * 2 + 0x118) {
ret0:
        return 0;
    }
    /* He cannot walk off its sides. */
    if ((s16)z > (s16)cz + 0x8C) {
        tomba->z = cz + 0x8C;
    } else if ((s16)z < (s16)cz - 0x8C) {
        tomba->z = cz - 0x8C;
    }
    /* The top slopes by 0x155 (30 degrees) up to part 4. */
    if ((s16)(AS_U16(tomba->x) - (U16_AT(c, 0x2C) - AS_U16(actor->radius))) < 0x104) {
        return;
    }
    tomba->x = AS_U16(tomba->x) - 10;
    tomba->y = ((rsin(0x155) * 10) >> 12) + (AS_U16(tomba->y) + 4);
    q = AS_U16(tomba->x) - (U16_AT(c, 0x2C) - AS_U16(actor->radius));
    q = (rsin(0x155) * q) >> 12;
    ah = AS_U16(tomba->heightOffset);
    top = (s16)(U16_AT(AS_S32(actor->parts[4]), 0x30) - AS_U16(actor->heightOffset) - ah);
    sa = ah;
    k = q - 0xA4;
    lim = S16_AT(c, 0x30) - k - sa;
    /* the flat part */
    if (top >= lim) {
        f_ApplyTombaSupportedContactState(tomba);
        tomba->y = U16_AT(AS_S32(actor->parts[4]), 0x30) - AS_U16(actor->heightOffset) - AS_U16(tomba->heightOffset);
    } else {
        /* the slope */
        if (tomba->y < lim) {
            return;
        }
        f_ApplyTombaSupportedContactState(tomba);
        tomba->y = U16_AT(c, 0x30) - (q - 0xA4) - AS_U16(tomba->heightOffset);
    }
}

static inline s32 Sub250(s32 m)
{
    return m - 0xFA;
}
s32 f_ResolveTombaSidePlatformPart(Tomba *tomba, Actor *actor, u8 *c)
{
    s16 r;
    s16 dz;
    s16 dx;
    s16 rx;
    s16 ox;
    s16 ax;
    s16 az;
    s16 oz;
    s16 lz;
    s16 lx;
    s16 m;
    s32 k;
    u16 px;
    u16 cx;
    u16 w;

    r = 0x32;
    if (tomba->renderMode & 0x10) {
        r = 0x5A;
    }
    if (AS_S16(tomba->y) > S16_AT(c, 0x30) && D_1F800094 != 0) {
        dz = AS_U16(tomba->z) - U16_AT(c, 0x34);
        if (abs(dz) < 0x141) {
            rx = r + 0x8C;
            ox = rx;
            dx = AS_U16(tomba->x) - U16_AT(c, 0x2C);
            ax = dx;
            if ((u16)(dx + rx) <= r * 2 + 0x118) {
                az = dz;
                oz = 0x140;
                if ((u16)(dz + 0x140) <= r * 2 + 0x140) {
                    lx = rx;
                    if (dx < 0) {
                        ax = -dx;
                        ox = -rx;
                    } else {
                        lx = ox;
                    }
                    lz = oz;
                    if (az < 0) {
                        az = -az;
                        oz = -oz;
                    } else {
                        lz = r;
                        oz = lz;
                    }
                    if (lx - ax < lz - az) {
                        AS_U16(tomba->x) = U16_AT(c, 0x2C) + ox;
                    } else {
                        AS_U16(tomba->z) = U16_AT(c, 0x34) + oz;
                    }
                    return 1;
                }
            }
        }
        return 0;
    }
    if ((u16)(AS_U16(tomba->y) - U16_AT(c, 0x30) + 0x12C + (AS_U16(tomba->heightOffset) + AS_U16(actor->heightOffset))) > AS_S16(tomba->height) + AS_S16(actor->height) + 0x258) {
        return 0;
    }
    px = AS_U16(tomba->x);
    cx = U16_AT(c, 0x2C);
    w = (u16)(r + (px - cx + 0x8C));
    if (w > r * 2 + 0x118) {
        return 0;
    }
    dz = AS_U16(tomba->z) - U16_AT(c, 0x34);
    w = (u16)(dz + (r + AS_U16(actor->radius)));
    if (w > r * 2 + AS_S16(actor->width)) {
        return 0;
    }
    if (abs(dz) >= 0x141) {
        return 0;
    }
    if ((s16)px > (s16)cx + 0x8C) {
        AS_U16(tomba->x) = cx + 0x8C;
    } else if ((s16)px < (s16)cx - 0x8C) {
        AS_U16(tomba->x) = cx - 0x8C;
    }
    AS_U16(tomba->z) -= 10;
    AS_U16(tomba->y) = ((rsin(0x199) * 10) >> 12) + (u16)(AS_U16(tomba->y) + 4);
    m = AS_U16(tomba->z) - (U16_AT(c, 0x34) - AS_U16(actor->radius));
    k = (rsin(0x199) * m) >> 12;
    if (AS_S16(tomba->y) >= S16_AT(c, 0x30) - Sub250((s16)k) - AS_S16(tomba->heightOffset)) {
        f_ApplyTombaSupportedContactState(tomba);
        AS_U16(tomba->y) = U16_AT(c, 0x30) - Sub250(k) - AS_U16(tomba->heightOffset);
    }
}

void f_ResolveObjectContact(Tomba *tomba, Actor *actor)
{
    s16 dx, dz;
    u8 *q;
    s32 ang;
    s32 s;
    s32 c;

    if (actor->subtype == 2) {
        f_ResolveTombaSolidCylinderContact(tomba, actor);
        return;
    }
    f_ResolveTombaSolidCylinderContact(tomba, actor);
    if (actor->unk47 == 0) {
        return;
    }
    q = AS_PTR(actor->parts[1]);
    dx = AS_U16(tomba->x) - U16_AT(q, 0x2C);
    dz = AS_U16(tomba->z) + 0x50 - U16_AT(q, 0x34);
    if ((u16)SquareRoot0(dx * dx + dz * dz) > AS_S16(tomba->radius) + 0x78) {
        return;
    }
    if ((u16)(AS_U16(tomba->y) - U16_AT(AS_PTR(actor->parts[1]), 0x30) + (AS_U16(tomba->heightOffset) + AS_U16(actor->heightOffset))) > AS_S16(tomba->height) + AS_S16(actor->height)) {
        return;
    }
    ang = ratan2(-dz, dx);
    s = (rcos(ang) * (AS_S16(tomba->radius) + 0x78)) >> 12;
    c = rsin(ang) * (AS_S16(tomba->radius) + 0x78);
    AS_U16(tomba->x) = U16_AT(AS_PTR(actor->parts[1]), 0x2C) + s;
    AS_U16(tomba->z) = U16_AT(AS_PTR(actor->parts[1]), 0x34) - ((c >> 12) + 0x50);
}

extern u8 *D_1F800080;
void f_TestObjectCylinderContact(Tomba *tomba, u8 *b)
{
    s16 dx, dz;
    u8 *q;
    s32 t;
    s32 u;

    if (b[3] == 2) {
        dx = 0x2741 - AS_U16(tomba->x);
        dz = 0x209E - AS_U16(tomba->z);
        if ((u16)SquareRoot0(dx * dx + dz * dz) > 0xF0) {
            return;
        }
        u = AS_U16(tomba->y) + 0x898;
        t = AS_U16(tomba->heightOffset) + u;
        if ((u16)t > tomba->height + 0x12C) {
            return;
        }
    } else {
        if (b[0x47] == 0) {
            return;
        }
        q = *(u8 **)(b + 0xC4);
        dx = AS_U16(tomba->x) - U16_AT(q, 0x2C);
        dz = AS_U16(tomba->z) + 0x64 - U16_AT(q, 0x34);
        if ((u16)SquareRoot0(dx * dx + dz * dz) > tomba->radius + 0xB4) {
            return;
        }
        t = AS_U16(tomba->y) - U16_AT(*(u8 **)(b + 0xC4), 0x30) + (AS_U16(tomba->heightOffset) + U16_AT(b, 0x84));
        if ((u16)t > tomba->height + S16_AT(b, 0x86)) {
            return;
        }
    }
    g_ActorLoopCount_u8 = 0;
    D_1F800080 = b;
    b[0x2B] = 1;
}

u8 *f_FindConfiguredItemUseTargetInArea(void)
{
    u8 **l;
    Actor *e;
    u8 **m;
    u8 *f;
    Tomba *tomba = g_Tomba;
    s32 r;

    l = g_ActorListAPrevious;
    D_1F800080 = NULL;
    g_ActorLoopCount_u8 = g_ActorListAPreviousCount;
    while (g_ActorLoopCount_u8 != 0) {
        e = *l;
        g_ActorLoopCount_u8--;
        l++;
        if ((e->flags & 1) && e->allocClass == 9) {
            switch (e->variant) {
            case 0x18:
                if (f_TestActorCylinderOverlapWithRadius(tomba, e, e->radius * 4) != 0) {
                    e->hitAngle = 2;
                    return e;
                }
                break;
            case 0x1:
                if (f_TestActorCylinderOverlapWithRadius(tomba, e, e->radius * 2) != 0) {
                    e->hitAngle = 2;
                    return e;
                }
                break;
            case 0x15:
                if (f_TestActorCylinderOverlapWithRadius(tomba, e, e->radius * 2) != 0) {
                    e->hitAngle = 2;
                    return e;
                }
                break;
            case 0x35:
                if (f_TestActorCylinderOverlapWithRadius(tomba, e, e->radius * 2) != 0) {
                    e->hitAngle = 2;
                    return e;
                }
                break;
            }
        }
    }
    m = g_ActorListBPrevious;
    D_1F800080 = NULL;
    g_ActorLoopCount_u8 = g_ActorListBPreviousCount;
    while (g_ActorLoopCount_u8 != 0) {
        f = *m;
        g_ActorLoopCount_u8--;
        m++;
        if ((f[0] & 1) && f[2] == 0x23) {
            f_TestObjectCylinderContact(tomba, f);
        }
    }
    return D_1F800080;
}

extern u8 g_ActorListBCount;
extern u8 **g_ActorListB;
/* f_ArmTombaTalkWhenFacing, inlined */
static inline void inl_80112864(Tomba *tomba, Actor *actor) {
    s16 d;
    s32 ang;

    if (f_TestActorCylinderOverlapWithRadius(tomba, actor, actor->radius) == 0) {
        return;
    }
    if (AS_S16(tomba->appearanceFlags) & 0x8200) {
        return;
    }
    ang = g_ContactAngle & 0xFFF;
    if (D_1F80018E == 0 && g_ScriptedInteractionMode == 0 && !(actor->flags & 2)) {
        d = (ang - AS_U16(tomba->rotY)) << 4;
        if (abs(d) <= 0x2000 && (tomba->subState != 0x1F || actor == tomba->linked)) {
            D_1F80018E = 0x1200;
            D_1F800184 = actor;
            D_800BF840 = 0x4B;
        }
    }
}
/* f_RetireObjectTouchedByTomba, inlined */
static inline void inl_8011281C(Tomba *tomba, Actor *actor) {
    if (!(tomba->appearanceFlags & 0x200) && (f_TestActorCylinderOverlap(tomba, actor) != 0)) {
        actor->flags = 2;
        actor->state = 2;
    }
}
void f_DispatchTombaObjectContacts(Tomba *tomba) {
    u8 **l = g_ActorListB;
    Actor *e;
    u8 *c;
    s32 i;

    g_ActorLoopCount_u8 = g_ActorListBCount;
    while (g_ActorLoopCount_u8 != 0) {
        e = *l;
        g_ActorLoopCount_u8--;
        l++;
        if (e->flags & 1) {
            switch (e->variant) {
            case 14:
            case 15:
                f_HandleTombaMineCartContact(tomba, e);
                break;
            case 12:
                f_ResolveTombaPlaneTransitionActorContact(tomba, e);
                break;
            case 18:
            case 25:
            case 29:
            case 32:
            case 40:
                f_ResolveTombaType12ActorContact(tomba, e);
                break;
            case 34:
                f_HandleTombaCutsceneTriggerContact(tomba, e);
                break;
            case 31:
                f_MarkActorOnTombaRadialContact(tomba, e);
                break;
            case 26:
                f_HandleTombaPushableMachineContact(tomba, e);
                break;
            case 36:
                inl_80112864(tomba, e);
                break;
            case 35:
                f_ResolveObjectContact(tomba, e);
                break;
            case 30:
                if (D_1F80027A == 0 && tomba->flags != 7) {
                    for (i = 0; i < e->partFrame; i++) {
                        c = (e->parts)[i];
                        switch (c[0x3E]) {
                        case 0:
                            break;
                        case 1:
                        case 5:
                        case 6:
                        case 7:
                            if (f_LandTombaOnPlatformPartX(tomba, e, c) != 0) {
                                goto next;
                            }
                            break;
                        case 2:
                            if (f_LandTombaOnPlatformPartNearEnd(tomba, e, c) != 0) {
                                goto next;
                            }
                            break;
                        case 3:
                            if (f_LandTombaOnPlatformPartZ(tomba, e, c) != 0) {
                                goto next;
                            }
                            break;
                        case 4:
                            if (f_ResolveTombaCornerPlatformPart(tomba, e, c) != 0) {
                                goto next;
                            }
                            break;
                        case 8:
                            f_ResolveTombaSidePlatformPart(tomba, e, c);
                            break;
                        }
                    }
                }
                break;
            case 37:
                f_HandleTombaTalkingNpcContactScaled(tomba, e, 2);
                break;
            case 39:
                f_HandleTombaTalkingNpcContactScaled(tomba, e, 3);
                break;
            case 41:
                inl_8011281C(tomba, e);
                break;
            }
        }
    next:;
    }
}

void f_HandleTombaShopkeeperContact(Tomba *tomba, Actor *actor)
{
    s32 s;
    s32 c;
    s16 dx;
    s16 dz;
    s32 ang;

    if (!(AS_S16(tomba->appearanceFlags) & 0x8000)) {
        s = (rcos(actor->rotY + 0x400) * (actor->radius + tomba->radius + 0x1E)) >> 12;
        c = (rsin(actor->rotY + 0x400) * (actor->radius + tomba->radius + 0x1E)) >> 12;
        dx = AS_U16(tomba->x) - (AS_U16(actor->x) + s);
        dz = AS_U16(tomba->z) - (AS_U16(actor->z) - c);
        if ((u16)SquareRoot0(dx * dx + dz * dz) < 0xE1) {
            if ((u16)(AS_U16(tomba->y) - AS_U16(actor->y) + (AS_U16(tomba->heightOffset) + AS_U16(actor->heightOffset))) <= tomba->height + actor->height) {
                ang = ratan2(-(s16)(AS_U16(actor->z) - AS_U16(tomba->z)), (s16)(AS_U16(actor->x) - AS_U16(tomba->x))) & 0xFFF;
                if (D_1F80018E == 0 && g_ScriptedInteractionMode == 0 && abs((s16)((ang - AS_U16(tomba->rotY)) << 4)) < 0x4001
                    && (tomba->subState != 0x1F || actor == tomba->linked)) {
                    D_1F80018E = 0x1000;
                    D_1F800184 = actor;
                    D_1F800272 = s;
                    D_1F800276 = c;
                    D_800BF840 = 0x49;
                }
            }
        }
    }
    if (f_TestActorCylinderOverlapWithRadius(tomba, actor, actor->radius) != 0) {
        s32 s2 = (rcos(g_ContactAngle_s32 + 0x800) * (tomba->radius + actor->radius)) >> 12;
        s32 c2 = rsin(g_ContactAngle_s32 + 0x800) * (tomba->radius + actor->radius);
        tomba->x = AS_U16(actor->x) + s2;
        tomba->z = AS_U16(actor->z) - (c2 >> 12);
    }
}

extern u8 **g_ActorListCPrevious;
extern u8 g_ActorListCPreviousCount;
void f_UpdateFallingSandState1_1(Actor *actor)
{
    u8 **l = g_ActorListCPrevious;
    Actor *p;
    s16 dx, dz;
    s32 d;

    g_ActorLoopCount_u8 = g_ActorListCPreviousCount;
    while (g_ActorLoopCount_u8 != 0) {
        p = *l;
        g_ActorLoopCount_u8--;
        l++;
        if ((p->flags & 1) && p->variant == 5) {
            dx = actor->x - p->x;
            dz = actor->z - p->z;
            d = SquareRoot0(dx * dx + dz * dz);
            if ((u16)d > actor->radius + p->radius) {
                return;
            }
            if ((u16)((actor->y - p->y) + (p->heightOffset + (actor->height - actor->heightOffset))) > actor->height + p->height) {
                return;
            }
            actor->onGround = 1;
            if (p->hitAngle == 0) {
                p->hitAngle = 1;
                p->partFrame = 2;
                f_UpdateActorUnscaledModelTransforms(p);
                f_QueueResourceMessage(0x2F, 0x41);
            }
        }
    }
}

extern u8 **g_ActorListA;
extern u8 g_ActorListACount;
void f_DispatchPairedActorContacts(Actor *actor)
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
            case 0xE: case 0xF: case 0x19: case 0x22: case 0x25: case 0x27:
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

extern s8 g_SceneState_s8Array[];
extern u16 g_PurifiedAreas;
typedef struct {
    s16 v[4];
} Box8;
extern Box8 D_801287E8[];
extern s8 D_800BF80D;
extern u8 **g_ActorListC;
extern u8 g_ActorListCCount;
extern u8 g_ActorLoopCount2;
/* f_TryStartCoalMiningTownExitWarp, inlined */
static inline void inl_80112654(Tomba *tomba) {
    s8 *g;

    if (tomba->forceUpdate == 0) {
        g = g_SceneState_s8Array;
        if (g[5] == 0 && ((u8 *)g)[0x31] == 0 && tomba->x > 0x2710 && tomba->z < 0xAF0) {
            g_GameplayPhase = 1;
            g_ScriptedInteractionMode = 2;
            g[7] = 2;
            g[0x31] = 1;
            S16_AT(g, 0x32) = 0x102;
        }
    }
}
/* f_HurtTombaByMachineBoxes, inlined */
static inline void inl_80112738(Tomba *tomba) {
    u8 *g = g_SceneState_u8Array;
    s32 i;
    s32 r;
    Box8 *p;

    if (g[0xE] != 0 && g[0xF] == 7 && !(g_PurifiedAreas & 4)) {
        p = D_801287E8;
        for (i = 0; i < 2; i++, p++) {
            r = f_PushTombaOutOfBox(tomba, p);
            if (r != 0 && !(tomba->flags & 4) && tomba->subState < 2) {
                tomba->flags = 7;
                tomba->hitAngle = (r - 1) << 6;
                tomba->subState = 7;
                tomba->step = 0;
                tomba->subStep = 0;
            }
        }
    }
}
/* f_ResolveTombaListAContacts, inlined */
static inline void inl_80112A98(Tomba *tomba)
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
                f_HandleTombaTalkingNpcContact(tomba, e);
            } else if (e->variant == 8) {
                f_ArmTombaFacingInteraction1400(tomba, e);
            }
        }
    }
}
/* f_DispatchTombaPickupContacts, inlined */
static inline void inl_80112B5C(Tomba *tomba) {
    u8 **l;
    Actor *e;

    if (tomba->health != 0 && D_800BF80D == 0 && !(tomba->appearanceFlags & 0x200)) {
        l = g_ActorListC;
        g_ActorLoopCount_u8 = *(u8 *)0x1F80015C;
        while (g_ActorLoopCount_u8 != 0) {
            e = *l;
            g_ActorLoopCount_u8--;
            l++;
            if (e->flags == 1) {
                switch (e->variant) {
                case 0:
                case 1:
                case 2:
                case 3:
                case 4:
                    f_RetireActorOnTombaContact(tomba, e);
                    break;
                case 5:
                    f_HandleTombaShopkeeperContact(tomba, e);
                    break;
                }
            }
        }
    }
}
/* f_DispatchContactsForNpcActors, inlined */
static inline void inl_80112C58(void) {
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
                f_DispatchPairedActorContacts(a);
                break;
            }
        }
    }
}
/* The contact tests of this area: Tomba and the actor lists against each other. */
void f_RunAreaActorContacts(void) {
    Tomba *tomba = g_Tomba;

    f_PrepareTombaCollisionFrame(tomba);
    switch (tomba->flags) {
    case 1:
    case 3:
    case 4:
    case 5:
    case 7:
        inl_80112B5C(tomba);
        inl_80112A98(tomba);
        f_DispatchTombaObjectContacts(tomba);
        inl_80112738(tomba);
        break;
    case 0:
    case 2:
    case 6:
        break;
    }
    inl_80112C58();
    inl_80112654(tomba);
}

/* Starts warp destination 0x0102 after the actor crosses the reviewed Coal-Mining Town boundary, provided no
 * warp, letterbox, or actor-local transition is already active. */
void f_TryStartCoalMiningTownExitWarp(u8 *a) {
    s8 *g;

    if (a[0x17B] == 0) {
        g = g_SceneState_s8Array;
        if (g[5] == 0 && ((u8 *)g)[0x31] == 0 && S16_AT(a, 0x2E) > 0x2710 && S16_AT(a, 0x36) < 0xAF0) {
            g_GameplayPhase = 1;
            g_ScriptedInteractionMode = 2;
            g[7] = 2;
            g[0x31] = 1;
            S16_AT(g, 0x32) = 0x102;
        }
    }
}

/* Unconditionally starts warp destination 0x0102 when the actor crosses the same Coal-Mining Town position
 * boundary. */
void f_StartCoalMiningTownExitWarpAtBoundary(u8 *a) {
    if (S16_AT(a, 0x2E) > 0x2710 && S16_AT(a, 0x36) < 0xAF0) {
        g_GameplayPhase = 1;
        g_ScriptedInteractionMode = 2;
        g_SceneState.unk7 = 2;
        g_SceneState.unk31 = 1;
        g_SceneState.unk32 = 0x102;
    }
}

void f_HurtTombaByMachineBoxes(Tomba *tomba) {
    u8 *g = g_SceneState_u8Array;
    s32 i;
    s32 r;
    Box8 *p;

    if (g[0xE] != 0 && g[0xF] == 7 && !(g_PurifiedAreas & 4)) {
        p = D_801287E8;
        for (i = 0; i < 2; i++, p++) {
            r = f_PushTombaOutOfBox(tomba, p);
            if (r != 0 && !(tomba->flags & 4) && tomba->subState < 2) {
                tomba->flags = 7;
                tomba->hitAngle = (r - 1) << 6;
                tomba->subState = 7;
                tomba->step = 0;
                tomba->subStep = 0;
            }
        }
    }
}

void f_RetireObjectTouchedByTomba(void *arg0, void *arg1) {
    if (!(U16_AT(arg0, 0x17E) & 0x200) && (f_TestActorCylinderOverlap() != 0)) {
        S8_AT(arg1, 0) = 2;
        S8_AT(arg1, 4) = 2;
    }
}

void f_ArmTombaTalkWhenFacing(Tomba *tomba, Actor *actor) {
    s16 d;
    s32 ang;

    if (f_TestActorCylinderOverlapWithRadius(tomba, actor, actor->radius) == 0) {
        return;
    }
    if (AS_S16(tomba->appearanceFlags) & 0x8200) {
        return;
    }
    ang = g_ContactAngle & 0xFFF;
    if (D_1F80018E == 0 && g_ScriptedInteractionMode == 0 && !(actor->flags & 2)) {
        d = (ang - AS_U16(tomba->rotY)) << 4;
        if (abs(d) <= 0x2000 && (tomba->subState != 0x1F || actor == tomba->linked)) {
            D_1F80018E = 0x1200;
            D_1F800184 = actor;
            D_800BF840 = 0x4B;
        }
    }
}

void f_ResolveTombaPlatformParts(Tomba *tomba, Actor *actor) {
    u8 *c;
    s32 i;

    if (D_1F80027A == 0 && tomba->flags != 7) {
        for (i = 0; i < actor->partFrame; i++) {
            c = (actor->parts)[i];
            switch (c[0x3E]) {
            case 0:
                break;
            case 1:
            case 5:
            case 6:
            case 7:
                if (f_LandTombaOnPlatformPartX(tomba, actor, c) != 0) {
                    return;
                }
                break;
            case 2:
                if (f_LandTombaOnPlatformPartNearEnd(tomba, actor, c) != 0) {
                    return;
                }
                break;
            case 3:
                if (f_LandTombaOnPlatformPartZ(tomba, actor, c) != 0) {
                    return;
                }
                break;
            case 4:
                if (f_ResolveTombaCornerPlatformPart(tomba, actor, c) != 0) {
                    return;
                }
                break;
            case 8:
                f_ResolveTombaSidePlatformPart(tomba, actor, c);
                break;
            }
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
                f_HandleTombaTalkingNpcContact(tomba, e);
            } else if (e->variant == 8) {
                f_ArmTombaFacingInteraction1400(tomba, e);
            }
        }
    }
}

void f_DispatchTombaPickupContacts(Tomba *tomba) {
    u8 **l;
    Actor *e;

    if (tomba->health != 0 && D_800BF80D == 0 && !(tomba->appearanceFlags & 0x200)) {
        l = g_ActorListC;
        g_ActorLoopCount_u8 = *(u8 *)0x1F80015C;
        while (g_ActorLoopCount_u8 != 0) {
            e = *l;
            g_ActorLoopCount_u8--;
            l++;
            if (e->flags == 1) {
                switch (e->variant) {
                case 0:
                case 1:
                case 2:
                case 3:
                case 4:
                    f_RetireActorOnTombaContact(tomba, e);
                    break;
                case 5:
                    f_HandleTombaShopkeeperContact(tomba, e);
                    break;
                }
            }
        }
    }
}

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
                f_DispatchPairedActorContacts(a);
                break;
            }
        }
    }
}

extern u8 g_InteriorTransition;
extern u8 *g_CurrentCooperativeWorker_s8Array;
s32 f_UpdateCoalMiningTownSceneControllerState1(Actor *actor) {
    switch (actor->subState) {
    case 0: {
        u8 *g = g_SceneState_u8Array;
        if (g[0x10] != 1) {
            return 0;
        }
        actor->subtype = g[0xF] + 1;
        f_RequestInteriorTransitionGateMode2(actor);
        actor->subState++;
        break;
    }
    case 1: {
        u8 *g = g_SceneState_u8Array;
        if (g[7] != 0) {
            return 0;
        }
        f_RequestInteriorTransitionGateMode1(actor);
        *(s16 *)(g_CurrentCooperativeWorker_s8Array + 0x4E) = 2;
        actor->subState++;
        g[0x10] = 2;
        return 1;
    }
    case 2:
        if (g_InteriorTransitionGate != 0) {
            return 0;
        }
        f_ReleaseInteriorTransitionControl(actor);
        actor->subState++;
        break;
    case 3:
        if (g_InteriorTransition != 3) {
            return 0;
        }
        f_RequestInteriorTransitionGateMode2(actor);
        actor->subState++;
        break;
    case 4: {
        u8 *g = g_SceneState_u8Array;
        if (g[7] != 0) {
            return 0;
        }
        f_RetireInteriorSceneChildren(actor);
        f_RequestInteriorTransitionGateMode1(actor);
        *(s16 *)(g_CurrentCooperativeWorker_s8Array + 0x4E) = 4;
        g[0x10] = 4;
        actor->subState++;
        break;
    }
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

extern u8 *g_CoalMiningTownPlacementTablesByScene[];
/* Walks a sentinel-terminated 16-byte A02 placement table, evaluates Coal-Mining Town progression conditions,
 * allocates matching actors, and copies position, mode, and lifecycle callback fields. */
void f_SpawnCoalMiningTownSceneActorsFromPlacementTable(Actor *actor, s32 mode)
{
    u8 *e;
    u8 *g;
    u8 *h;
    Actor *p;

    S16_AT(actor, 0x8) = 0;
    e = g_CoalMiningTownPlacementTablesByScene[mode];
    if (e[0] == 0xFF) {
        return;
    }
    g = g_SceneState_u8Array;
    h = (u8 *)&g_GameState;
    do {
        if (mode != 0 && S16_AT(actor, 0x8) >= 0xF) {
            goto next;
        }
        /* e[0xA] = the condition; e[3] = the subtype. h[0x189..] = steps of the story, h[0x54..0xAC] =
         * events (0xFF = finished). */
        switch (e[0xA]) {
        case 0:
            break;
        case 1: /* not an actor: the place Tomba comes back to */
            *(s16 *)(g + 8) = *(s16 *)(e + 4);
            *(s16 *)(g + 0xA) = *(s16 *)(e + 6);
            *(s16 *)(g + 0xC) = *(s16 *)(e + 8);
            break;
        case 2:
            switch (e[3]) {
            case 0:
                if (h[0x189] != 1) {
                    goto next;
                }
                if (h[0x191] & 2) {
                    break;
                }
                goto next;
            case 1:
                if (h[0x189] == 0) {
                    goto next;
                }
                if (h[0x18A] < 2) {
                    break;
                }
                goto next;
            case 2:
                if (h[0x18A] != 3) {
                    goto next;
                }
                break;
            case 3:
                if ((s8)h[0x56] > 0) {
                    break;
                }
                goto next;
            case 4:
                if (h[0x189] >= 5) {
                    break;
                }
                goto next;
            }
            break;
        case 3:
            switch (e[3]) {
            case 1:
                if (h[0x18A] != 0x14) {
                    goto next;
                }
                break;
            case 2:
                if (h[0x56] != 0xFF) {
                    goto next;
                }
                break;
            }
            break;
        case 4:
            if (h[0x189] != 0) {
                break;
            }
            goto next;
        case 5:
            if (h[0x194] == 0) {
                goto next;
            }
            if (h[0x8D] == 0) {
                break;
            }
            goto next;
        case 6:
            if (h[0x56] == 0xFF) {
                goto next;
            }
            break;
        case 7:
            if (h[0x56] != 0xFF) {
                goto next;
            }
            break;
        case 8:
            if (h[0x8D] != 0xFF) {
                goto next;
            }
            break;
        case 9:
            if (h[0x56] != 0xFF) {
                goto next;
            }
            if (h[0xAC] == 0xFF) {
                goto next;
            }
            break;
        case 10:
            if (h[0x98] == 0xFF) {
                goto next;
            }
            break;
        case 11:
            if (h[0x9F] != 0xFF) {
                goto next;
            }
            break;
        case 12:
            if (h[0x54] == 0xFF) {
                goto next;
            }
            break;
        }
        p = f_AllocateActor(actor, e[0], e[1], e[2]);
        if (p != NULL) {
            POS_X(p) = *(s16 *)(e + 4) << 16;
            POS_Y(p) = *(s16 *)(e + 6) << 16;
            POS_Z(p) = *(s16 *)(e + 8) << 16;
            p->subtype = e[3];
            p->rotX = 0;
            p->rotY = 0;
            p->rotZ = 0;
            AS_S32(p->callback) = *(s32 *)(e + 0xC);
            /* The scene keeps a list of what it created. */
            if (mode != 0) {
                *(u8 **)((u8 *)actor + (S16_AT(actor, 0x8) << 2) + 0xC) = p;
                (S16_AT(actor, 0x8))++;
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
extern ClutCycle D_80129074[];
extern s8 D_801390CC[];
/* Updates the nine-entry Coal-Mining Town ambient/VRAM animation set, including purified-area and Remove All
 * Cappers presentation gates. */
void f_UpdateCoalMiningTownAmbientAnimation(s32 arg0)
{
    ClutRect r;
    ClutCycle *e;
    s32 i;
    s32 k;
    u8 *g;
    u8 *h;
    u8 *data;

    if (arg0 == 0) {
        s8 *p;
        s32 j = 8;
        p = &D_801390CC[j];
        do {
            *p-- = 0;
        } while (--j >= 0);
        return;
    }
    g = (u8 *)&g_GameState;
    if (*(u16 *)(g + 0x5E6) & 4) {
        return;
    }
    e = D_80129074;
    for (i = 0; i < 9; i++, e++) {
        if (--D_801390CC[i] <= 0) {
            if (e->ptr[0] == 0xFF) {
                e->ptr -= e->ptr[1];
            }
            h = (u8 *)&g_GameState;
            if (h[0x4E] == 0xFF) {
                k = e->ptr[0] << 4;
            } else {
                k = 0;
            }
            data = e->clut + k * 2;
            D_801390CC[i] = e->ptr[1];
            r.x = e->x;
            r.y = e->y;
            r.w = 16;
            r.h = 1;
            LoadImage(&r, data);
            e->ptr += 2;
        }
    }
}

extern u8 g_InsideWeaponlessInterior;
extern u8 g_EventRemoveAllTheCappers;
extern s32 D_801390D8;
extern s32 D_801390DC;
extern s16 g_TombaX_s8Array;
extern s16 g_TombaY;
extern s16 g_TombaZ_s8Array;
void f_UpdateWaterfallSoundWorker(Actor *actor) {
    s32 vol = 0x7FFC;
    s32 v;
    u32 w;
    u8 *g;
    s16 dx;
    s16 dy;
    s16 dz;
    s32 d;
    s32 n;

    switch (actor->state) {
    case 0:
        f_ConfigureSoundEffectVoicePartitions(2);
        D_801390D8 = -1;
        D_801390DC = -1;
        actor->state = 1;
    case 1:
if (g_EventRemoveAllTheCappers != 0xFF || g_InsideWeaponlessInterior != 0) {
            v = 0;
        } else {
            v = ((-g_TombaY - 0xA8C) * 15) >> 9;
            if (v < 0) {
                v = 0;
            }
            if (g_ScriptedInteractionMode == 1) {
                v >>= 1;
            }
        }
        if (f_SetSoundEffectHandleVolume(D_801390D8, v, v) == 0) {
            D_801390D8 = f_PlaySoundEffect(0x83, 0, -0x7F);
        } else {
            f_RefreshSoundEffectHandleLifetime(D_801390D8);
        }
        g = (u8 *)&g_SceneState;
        if (g[0xE] == 0 || g[0xF] != 7) {
            w = 0;
        } else {
            dx = 0x22DE - g_TombaX_s8Array;
            dy = -0x684 - g_TombaY;
            dz = 0x26C5 - g_TombaZ_s8Array;
            d = f_ApproximateVectorLength3D(dx, dy, dz) - 0x2BC;
            if (d < 0) {
                d = 0;
            }
            n = 0x60 - (d >> 5);
            if (n < 0xF) {
                n = 0xF;
            }
            w = f_ComputeDirectionalStereoVolume(n, ratan2(dz, dx));
            if (g_ScriptedInteractionMode == 1) {
                w >>= 1;
                w &= 0x7FFF7FFF;
            }
        }
        if (f_SetSoundEffectHandleVolume(D_801390DC, w >> 16, w & 0xFFFF) == 0) {
            D_801390DC = f_PlaySoundEffect(0x81, 0, -0x7F);
        } else {
            f_RefreshSoundEffectHandleLifetime(D_801390DC);
        }
        if (g_ScriptedInteractionMode == 1) {
            vol = 0x7FFF;
        } else {
            vol >>= 2;
        }
        if (vol < 0) {
            vol = 0;
        }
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
extern void SetDrawMode(void *, s32, s32, s32, s32);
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
    x = (g_TombaX_s8Array - 0x840) / 182;
    y = 0xD0 - (g_TombaZ_s8Array - 0xA7F) / 182;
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
    *(s16 *)(p + 0xA) = y - 4;
    *(u16 *)(p + 0xE) = 0x3D3F;
    p[0xC] = 0x40;
    p[0xD] = 0x68;
    p[6] = b;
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
    *(s16 *)(p + 0xA) = 0x90;
    *(u16 *)(p + 0xE) = 0x3D7F;
    p[0xD] = 0xB0;
    p[0xC] = 0;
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
    SetDrawMode(p3, 0, 0, 0xF, 0);
    ot3 = g_RenderOrderingTables_u8Ptr;
    *(u32 *)(q2 + 0x14) = (*(u32 *)(ot3 + 0x10)) | 0x02000000;
    do {
        (*(u32 *)(ot3 + 0x10)) = (u32)p3;
    } while (0);
    g_UiPrimitiveCursor_u8Ptr += 0xC;
}

/* Spawns the active Coal-Mining Town placement table and persistent pickups, manages exterior/interior scene
 * handoff, prunes old children, and respawns the selected scene table. */
void f_UpdateCoalMiningTownSceneController(Actor *actor) {
    u8 temp_v1;

    temp_v1 = actor->state;
    switch (temp_v1) {                              /* irregular */
    case 0:
        actor->state = 1U;
        f_SpawnCoalMiningTownSceneActorsFromPlacementTable(actor, 0U);
        f_SpawnPersistentPickupPlacementTable(5, 0);
        f_UpdateCoalMiningTownAmbientAnimation(0);
        return;
    case 1:
        if (f_UpdateCoalMiningTownSceneControllerState1(actor) != 0) {
            f_SpawnCoalMiningTownSceneActorsFromPlacementTable(actor, actor->subtype);
        }
        f_PruneRetiredInteriorSceneChildren(actor);
        f_UpdateCoalMiningTownAmbientAnimation(1);
        return;
    case 3:
        f_RetireSceneController(actor);
        /* fallthrough */
    case 2:
        return;
    }
}

/* Moves one linked Coal-Mining Town interior door/scenery part through its open, wait, and close transition
 * states. */
void f_UpdateCoalMiningTownInteriorDoorPartTransition(Actor *actor, u8 *p) {
    s32 done;

    switch (actor->subState) {
    case 0: /* Tomba comes in: it closes behind him. */
        actor->subState++;
        *(u16 *)(p + 0xE) = *(u16 *)(p + 0xA);
        f_InitializeInteriorDoorPartOpenYaw(actor, p);
        break;
    case 1:
        if (g_InteriorTransition == 2) {
            actor->subState++;
        }
        break;
    case 2:
        if (f_CloseMirroredInteriorDoorPart(actor, p) != 0) {
            actor->subState++;
        }
        break;
    case 3: {
        /* closed; g_InteriorTransition says when he leaves (3) or somebody uses it (7, 9) */
        u8 *g = g_SceneState_u8Array;
        if (g[0x10] == 3) {
            actor->subState++;
        } else if (g[0x10] == 7) {
            g[0x10] = 0;
            actor->subState = 6;
            f_PlaySoundEffect(0x17, 0, 0);
        } else if (g[0x10] == 9) {
            g[0x10] = 0;
            actor->subState = 9;
            f_PlaySoundEffect(0x17, 0, 0);
        }
        break;
    }
    case 4: /* he leaves */
        if (f_OpenInteriorDoorPart(actor, p) != 0) {
            actor->subState++;
        }
        break;
    case 6: /* opened and closed by somebody */
        if (f_OpenInteriorDoorPart(actor, p) != 0) {
            actor->subState++;
        }
        break;
    case 7:
        if (g_InteriorTransition == 8) {
            actor->subState++;
        }
        break;
    case 8:
        if (f_CloseInteriorDoorPart(actor, p) != 0) {
            actor->subState = 3;
            f_PlaySoundEffect(0x18, 0, 0);
            g_InteriorTransition = 0;
        }
        break;
    case 9: /* opened the other way */
        done = 0;
        switch (actor->animation) {
        case 0:
            actor->unk50 += 0x40;
            if (actor->unk50 > actor->unk5A + 0x400) {
                actor->unk50 = 0x400;
                done = 1;
            }
            break;
        case 1:
            actor->unk50 -= 0x40;
            if (actor->unk50 < actor->unk5A - 0x400) {
                actor->unk50 = -0x400;
                done = 1;
            }
            break;
        }
        *(u16 *)(p + 0xA) = actor->unk5A - actor->unk50;
        if (done) {
            actor->timer = 0xC;
            actor->subState++;
        }
        break;
    case 10:
        if (g_InteriorTransition == 10) {
            actor->subState++;
        }
        break;
    case 11: /* and closed */
        done = 0;
        switch (actor->animation) {
        case 0:
            actor->unk50 -= 0x40;
            if (actor->unk50 < 0) {
                actor->unk50 = 0;
                done = 1;
            }
            break;
        case 1:
            actor->unk50 += 0x40;
            if (actor->unk50 > 0) {
                actor->unk50 = 0;
                done = 1;
            }
            break;
        }
        *(u16 *)(p + 0xA) = actor->unk5A - actor->unk50;
        if (done) {
            actor->subState = 3;
            f_PlaySoundEffect(0x18, 0, 0);
            g_InteriorTransition = 0;
        }
        break;
    }
}

void f_UpdateRoomDoorPairVisibility(Actor *actor) {
    u8 *g;

    f_UpdateCoalMiningTownInteriorDoorPartTransition(actor, actor->parts[1]);
    S16_AT(actor->parts[2], 0xA) = U16_AT(actor->parts[1], 0xA);
    switch (actor->step) {
    case 0:
        g = g_SceneState_u8Array;
        if (g[0xE] != 0 && g[7] == 0) {
            actor->step = 1;
            S32_AT(actor->parts[1], 0x40) = 0;
        }
        break;
    case 1:
        if (g_InteriorTransitionGate != 0) {
            f_SetActorPartModel(actor->parts[1], 0xC, U16_AT(actor->parts[1], 0x38));
            actor->step += 2;
        } else if (actor->subState >= 6) {
            actor->step = 2;
            f_SetActorPartModel(actor->parts[1], 0xC, U16_AT(actor->parts[1], 0x38));
        }
        break;
    case 2:
        if (actor->subState < 6) {
            S32_AT(actor->parts[1], 0x40) = 0;
            actor->step--;
        }
        break;
    }
}

void f_UpdateRoomDoorPairVisibility_80113D08(Actor *actor) {
    u8 *g;

    f_UpdateCoalMiningTownInteriorDoorPartTransition(actor, actor->parts[1]);
    S16_AT(actor->parts[2], 0xA) = U16_AT(actor->parts[1], 0xA);
    switch (actor->step) {
    case 0:
        g = g_SceneState_u8Array;
        if (g[0xE] != 0 && g[7] == 0) {
            actor->step = 1;
            S32_AT(actor->parts[1], 0x40) = 0;
        }
        break;
    case 1:
        if (g_InteriorTransitionGate != 0) {
            f_SetActorPartModel(actor->parts[1], 0xC, U16_AT(actor->parts[1], 0x38));
            actor->step += 2;
        } else if (actor->subState >= 6) {
            actor->step = 2;
            f_SetActorPartModel(actor->parts[1], 0xC, U16_AT(actor->parts[1], 0x38));
        }
        break;
    case 2:
        if (actor->subState < 6) {
            S32_AT(actor->parts[1], 0x40) = 0;
            actor->step--;
        }
        break;
    }
}

extern u8 g_CurrentInterior;
extern u16 D_800E7EEA;
s32 f_GetRoomNumberFromTerrain(s32 a, s32 b);
void f_UpdateRoomDoorsByRoomNumber(Actor *actor) {
    u8 *g;

    switch (f_GetRoomNumberFromTerrain(D_800E7EEA & 0xF0, g_CurrentInterior)) {
    case 3:
        f_UpdateCoalMiningTownInteriorDoorPartTransition(actor, actor->parts[1]);
        S16_AT(actor->parts[2], 0xA) = U16_AT(actor->parts[1], 0xA);
        break;
    case 4:
        f_UpdateCoalMiningTownInteriorDoorPartTransition(actor, actor->parts[3]);
        S16_AT(actor->parts[4], 0xA) = U16_AT(actor->parts[3], 0xA);
        break;
    case 5:
        f_UpdateCoalMiningTownInteriorDoorPartTransition(actor, actor->parts[5]);
        S16_AT(actor->parts[6], 0xA) = U16_AT(actor->parts[5], 0xA);
        break;
    case 6:
        f_UpdateCoalMiningTownInteriorDoorPartTransition(actor, actor->parts[7]);
        S16_AT(actor->parts[8], 0xA) = U16_AT(actor->parts[7], 0xA);
        break;
    }
    switch (actor->step) {
    case 0:
        g = g_SceneState_u8Array;
        if (g[0xE] != 0 && g[7] == 0) {
            actor->step = 1;
            S32_AT(actor->parts[1], 0x40) = 0;
            S32_AT(actor->parts[3], 0x40) = 0;
            S32_AT(actor->parts[5], 0x40) = 0;
            S32_AT(actor->parts[7], 0x40) = 0;
        }
        break;
    case 1:
        if (g_InteriorTransitionGate != 0) {
            f_SetActorPartModel(actor->parts[1], 0xC, U16_AT(actor->parts[1], 0x38));
            f_SetActorPartModel(actor->parts[3], 0xC, U16_AT(actor->parts[3], 0x38));
            f_SetActorPartModel(actor->parts[5], 0xC, U16_AT(actor->parts[5], 0x38));
            f_SetActorPartModel(actor->parts[7], 0xC, U16_AT(actor->parts[7], 0x38));
            actor->step++;
        }
        break;
    case 2:
        break;
    }
}

void f_UpdateRoomFourDoorParts(Actor *actor) {
    u8 *g;
    u16 v;
    u8 *p0;
    u8 *p1;
    u8 *p2;
    u8 *p3;

    f_UpdateCoalMiningTownInteriorDoorPartTransition(actor, actor->parts[1]);
    p0 = actor->parts[1];
    p1 = actor->parts[2];
    p3 = actor->parts[4];
    p2 = actor->parts[3];
    v = U16_AT(p0, 0xA);
    S16_AT(p1, 0xA) = v;
    S16_AT(p2, 0xA) = v;
    S16_AT(p3, 0xA) = v;
    switch (actor->step) {
    case 0:
        g = g_SceneState_u8Array;
        if (g[0xE] != 0 && g[7] == 0) {
            actor->step = 1;
            S32_AT(actor->parts[1], 0x40) = 0;
            S32_AT(actor->parts[3], 0x40) = 0;
        }
        break;
    case 1:
        if (g_InteriorTransitionGate != 0) {
            f_SetActorPartModel(actor->parts[1], 0xC, U16_AT(actor->parts[1], 0x38));
            f_SetActorPartModel(actor->parts[3], 0xC, U16_AT(actor->parts[3], 0x38));
            actor->step += 2;
        } else if (actor->subState >= 6) {
            actor->step = 2;
            f_SetActorPartModel(actor->parts[1], 0xC, U16_AT(actor->parts[1], 0x38));
            f_SetActorPartModel(actor->parts[3], 0xC, U16_AT(actor->parts[3], 0x38));
        }
        break;
    case 2:
        if (actor->subState < 6) {
            S32_AT(actor->parts[1], 0x40) = 0;
            S32_AT(actor->parts[3], 0x40) = 0;
            actor->step--;
        }
        break;
    }
}

typedef struct { u8 n; u8 pad; } Coal9A34;
void *f_AllocateActorModelPart();
extern s16 g_FreeModelPartCount;
extern u8 *g_FileTableEntry12;
extern u8 *g_FileTableEntry28;
extern void *g_FileTableEntry29_voidPtr;
extern u8 D_80139F38[];
extern Coal9A34 D_80129A34[];
extern s16 D_80129A58[];
extern s16 *D_801299F0[];
/* door part (cases 0 / 5) */
static inline void coal_door_part_inl(Actor *actor)
{
    u8 *g;

    f_UpdateCoalMiningTownInteriorDoorPartTransition(actor, actor->parts[1]);
    S16_AT(actor->parts[2], 0xA) = U16_AT(actor->parts[1], 0xA);
    switch (actor->step) {
    case 0:
        g = g_SceneState_u8Array;
        if (g[0xE] != 0 && g[7] == 0) {
            actor->step = 1;
            S32_AT(actor->parts[1], 0x40) = 0;
        }
        break;
    case 1:
        if (g_InteriorTransitionGate != 0) {
            f_SetActorPartModel(actor->parts[1], 0xC, U16_AT(actor->parts[1], 0x38));
            actor->step++;
        }
        break;
    case 2:
        break;
    }
}
/* Builds and updates the multipart interior scenery assemblies selected by scene placement modes 0-0x10,
 * forwarding door-part modes to the shared transition helper. */
void f_UpdateCoalMiningTownInteriorSceneryAssemblyActor(Actor *actor)
{
    s32 i;
    u8 *base;
    s32 *offs;
    s16 *src;
    u8 *q;
    s32 k;

    switch (actor->state) {
    case 0: /* number of parts, then a list with the model and the place of each one */
        actor->partFrame = D_80129A34[actor->subtype].n;
        if (g_FreeModelPartCount < actor->partFrame) {
            actor->state = 3;
            break;
        }
        actor->partCount = actor->partFrame;
        actor->state++;
        if (actor->subtype == 7) {
            base = g_FileTableEntry28;
        } else {
            base = g_FileTableEntry12;
        }
        actor->renderMode = 0;
        actor->renderKind = 0;
        actor->rotX = 0;
        actor->rotY = (D_80129A58[actor->subtype] << 12) / 360;
        i = 0;
        actor->rotZ = 0;
        src = D_801299F0[actor->subtype];
        offs = (s32 *)(base + 4);
        for (; i < actor->partFrame; i++) {
            q = f_AllocateActorModelPart();
            PTR_AT(actor, 0xC0 + i * 4) = q;
            *(s16 *)(q + 6) = *src++;
            *(s16 *)(PTR_AT(actor, 0xC0 + i * 4) + 0) = *src++;
            *(s16 *)(PTR_AT(actor, 0xC0 + i * 4) + 2) = *src++;
            *(s16 *)(PTR_AT(actor, 0xC0 + i * 4) + 4) = *src++;
            *(s16 *)(PTR_AT(actor, 0xC0 + i * 4) + 8) = *src++;
            *(s16 *)(PTR_AT(actor, 0xC0 + i * 4) + 0xA) = *src++;
            *(s16 *)(PTR_AT(actor, 0xC0 + i * 4) + 0xC) = *src++;
            k = *src;
            *(u8 **)(PTR_AT(actor, 0xC0 + i * 4) + 0x40) = base + offs[k];
            *(s16 *)(PTR_AT(actor, 0xC0 + i * 4) + 0x38) = k;
            src++;
        }
        switch (actor->subtype) {
        case 3:
            actor->animation = 1;
            actor->unkBF = 0;
            break;
        case 0:
        case 1:
        case 2:
        case 4:
        case 5:
        case 6:
            actor->animation = 1;
            actor->unkBF = 1;
            break;
        case 7:
            if (g_PurifiedAreas & 4) {
                actor->partFrame = 1;
                break;
            }
            S16_AT(actor, 0xB8) = 0x1000;
            S16_AT(actor, 0xBA) = 0x1000;
            S16_AT(actor, 0xBC) = 0x1000;
            S16_AT(actor, 0x88) = 0;
            S16_AT(actor, 0x8A) = 0;
            S16_AT(actor, 0x8C) = 0;
            actor->resource = g_FileTableEntry29_voidPtr;
            f_StartActorSkeletalAnimation(actor, D_80139F38, 4);
            break;
        }
        break;
    case 1: /* the ones that move */
        switch (actor->subtype) {
        case 0:
            coal_door_part_inl(actor);
            break;
        case 1:
            f_UpdateRoomDoorPairVisibility(actor);
            break;
        case 2:
            f_UpdateRoomDoorPairVisibility_80113D08(actor);
            break;
        case 3:
            break;
        case 4:
            f_UpdateRoomDoorsByRoomNumber(actor);
            break;
        case 5:
            coal_door_part_inl(actor);
            break;
        case 6:
            f_UpdateRoomFourDoorParts(actor);
            break;
        case 7:
            break;
        }
        /* Subtype 7 is animated until the area is purified. */
        if (actor->subtype == 7 && !(g_PurifiedAreas & 4)) {
            actor->active = 1;
            f_AdvanceActorSkeletalAnimation(actor);
            f_UpdateActorScaledOffsetModelTransforms(actor);
        } else {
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

s32 f_StepInteriorDoorPartAngle(u8 *a, u8 *b) {
    s32 r = 0;

    switch (a[0x46]) {
    case 0:
        S16_AT(a, 0x50) -= 0x40;
        if (S16_AT(a, 0x50) < 0) {
            S16_AT(a, 0x50) = 0;
            r = 1;
        }
        break;
    case 1:
        S16_AT(a, 0x50) += 0x40;
        if (S16_AT(a, 0x50) > 0) {
            S16_AT(a, 0x50) = 0;
            r = 1;
        }
        break;
    }
    S16_AT(b, 0xA) = S16_AT(a, 0x5A) - S16_AT(a, 0x50);
    return r;
}

extern u8 D_800BFA03;
void f_UpdatePropTossedFromHand(Actor *actor) {
    u8 *s = actor->linked;
    u8 *q;
    u8 v;

    switch (actor->subState) {
    case 0:
        actor->x = *(u16 *)(*(u8 **)(s + 0xD0) + 0x2C) + ((rcos(actor->rotY) * 16) >> 12);
        actor->y = *(u16 *)(*(u8 **)(s + 0xD0) + 0x30) + 0x80;
        actor->z = *(u16 *)(*(u8 **)(s + 0xD0) + 0x34) - ((rsin(actor->rotY) * 32) >> 12);
        break;
    case 1:
        actor->velY = -0x3000;
        actor->unk50 = 0x380;
        actor->unk14 = *(u8 **)(s + 0x10);
        q = actor->unk14;
        actor->x = *(u16 *)(q + 0x2C);
        actor->y = *(u16 *)(q + 0x2E);
        actor->z = *(u16 *)(q + 0x30);
        actor->subState++;
        break;
    case 2:
        q = actor->unk14;
        actor->velY += actor->unk50;
        if (actor->velY >= 0x2000) {
            actor->velY = 0x2000;
        }
        POS_Y(actor) += actor->velY << 8;
        if (actor->velY >= 0 && actor->y >= *(s16 *)(q + 0x2E) - 0x40) {
            actor->tintR = actor->tintG = actor->tintB = 0x7F;
            actor->y = *(u16 *)(q + 0x2E) - 0x20;
            actor->subState++;
        }
        break;
    case 3:
        if (D_800BFA03 == 0xF) {
            actor->renderMode = 3;
            actor->subState++;
        }
        {
            s16 d = (actor->tintR >> 1) - 0x20;
            actor->y = *(u16 *)(actor->unk14 + 0x2E) - d;
        }
        break;
    case 4:
        actor->tintR = actor->tintG = actor->tintB = v = actor->tintR - 4;
        if ((s8)v <= 0) {
            D_800BFA03 = 0x10;
            actor->tintR = actor->tintG = actor->tintB = 0;
            actor->state = 3;
        }
        {
            s16 d = (actor->tintR >> 1) - 0x20;
            actor->y = *(u16 *)(actor->unk14 + 0x2E) - d;
        }
        break;
    }
    if (f_TestAndQueueActorForRender(actor) != 0) {
        f_UpdateActorUnscaledModelTransforms(actor);
    }
}

void f_UpdateCoalMiningTownScenePropActor();
extern void *g_FileTableEntry10;
extern u8 D_80139100[];
extern u8 g_Camera[];
extern u8 g_ScratchMatrix0[];
extern u8 D_80129A7C[];
/* f_SpawnCoalMiningTownScenePropActorType1, inlined */
static inline void inl_80114CC8(Actor *actor) {
    Actor *p;

    if (f_InitializeSinglePartActorModel(actor, 0xC, 0x26) == 0) {
        actor->rotX = 0;
        actor->rotY = 0;
        actor->rotZ = 0;
        p = f_AllocateActor(actor, 0x81, 3, 0x10);
        p->callback = f_UpdateCoalMiningTownScenePropActor;
        p->subtype = 1;
        p->x = actor->x;
        p->y = actor->y + 0x136;
        p->z = actor->z;
    }
}
/* f_InitializeTimedSpriteActor, inlined */
static inline void inl_80114D80(Actor *actor) {
    actor->resource = g_FileTableEntry10;
    f_StartActorTimedFrameSequence(actor, D_80139100, 0x16);
    actor->renderMode = 1;
    actor->spriteClut = 0;
    actor->renderKind = 0x13;
    actor->rotX = 0;
    actor->rotY = 0;
    actor->rotZ = 0;
    actor->unk47 = 0;
    actor->partFrame = 0;
}
/* f_InitializeTimedSpriteActor2, inlined */
static inline void inl_80114E9C(Actor *actor) {
    actor->resource = g_FileTableEntry10;
    f_StartActorTimedFrameSequence(actor, D_80139100, 0x14);
    actor->renderMode = 1;
    actor->spriteClut = 0;
    actor->renderKind = 0x10;
    actor->rotX = 0;
    actor->rotY = 0;
    actor->rotZ = 0;
    actor->unk47 = 0;
    actor->partFrame = 0;
}
/* f_InitializeTownPropModel38Or39, inlined */
static inline void inl_8011501C(Actor *actor) {
    M2C_UNK var_a2;

    var_a2 = 0x38;
    if ((u8) D_800BFA03 >= 4U) {
        var_a2 = 0x39;
    }
    if (f_InitializeSinglePartActorModel(actor, 0xC, var_a2) == 0) {
        actor->renderMode = (u8) (actor->renderMode | 4);
        S8_AT(actor->parts[0], 0x3F) = 0x50;
        actor->rotX = 0;
        actor->rotY = 0;
        actor->rotZ = 0;
        f_UpdateActorUnscaledModelTransforms(actor);
    }
}
/* f_InitializeStaticModelActor, inlined */
static inline void inl_80115148(Actor *actor) {
    if (f_InitializeSinglePartActorModel(actor, 0xC, 0x3E) == 0) {
        actor->renderMode = 0;
        actor->rotX = 0;
        actor->rotY = 0x898;
        actor->rotZ = 0;
    }
}
/* f_BillboardPropWithOwner, inlined */
static inline void inl_80114DE4(Actor *actor) {
    u8 *s;
    u8 *m;

    if (g_InsideWeaponlessInterior == 0) {
        actor->state = 3;
        return;
    }
    actor->active = actor->linked->active;
    f_AdvanceActorTimedFrameSequence(actor);
    s = g_Camera;
    m = g_ScratchMatrix0;
    actor->rotY = -S16_AT(s, 0x22);
    f_SetIdentityMatrix(m);
    RotMatrix((u8 *)&actor->rotX, m);
    MulMatrix0(s + 0x28, m, (u8 *)actor->matrix);
    actor->matrixT[0] = actor->x;
    actor->matrixT[1] = actor->y;
    actor->matrixT[2] = actor->z;
}
/* f_RunTownPropScriptThenRemove, inlined */
static inline void inl_80114F98(Actor *actor) {
    switch (actor->step) {
    case 0:
        actor->step++;
        f_InitializeActorScript(actor, NULL, D_80129A7C);
        actor->scriptStatus = 1;
        break;
    case 1:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            actor->state = 3;
            f_EndScriptedInteractionAudio();
        }
        break;
    }
}
/* f_SwitchTownPropToBrokenModel, inlined */
static inline void inl_80115090(Actor *actor) {
    if (g_GameState.pad1[0x192] == 3) {
        f_SetActorPartModel(AS_S32(actor->parts[0]), 0xC, 0x39);
        g_GameState.pad1[0x192] = 4;
    }
    f_TestAndQueueActorForRender(actor);
}
/* Shared lifecycle for several Coal-Mining Town props. Proven branches include linked exterior/interior
 * scenery and the trolley-rail-repair prop; some mode identities remain unresolved. */
void f_UpdateCoalMiningTownScenePropActor(Actor *actor)
{
    switch (actor->state) {
    case 0:
        actor->state = 1;
        switch (actor->subtype) {
        case 0:
            inl_80114CC8(actor);
            break;
        case 1:
            inl_80114D80(actor);
            break;
        case 2:
            inl_80114E9C(actor);
            break;
        case 9:
            inl_8011501C(actor);
            break;
        case 12:
            inl_80115148(actor);
            break;
        }
        break;
    case 1:
        switch (actor->subtype) {
        case 0:
            f_TestAndQueueActorForRender(actor);
            f_UpdateActorUnscaledModelTransforms(actor);
            break;
        case 1:
            inl_80114DE4(actor);
            break;
        case 2:
            actor->active = 1;
            f_AdvanceActorTimedFrameSequence(actor);
            break;
        case 3:
            inl_80114F98(actor);
            break;
        case 9:
            inl_80115090(actor);
            break;
        case 12:
            f_UpdatePropTossedFromHand(actor);
            break;
        }
        break;
    case 2:
        break;
    default:
        f_DestroyActor(actor);
        break;
    }
}

void f_UpdateCoalMiningTownScenePropActor();
void f_SpawnCoalMiningTownScenePropActorType1(Actor *actor) {
    Actor *p;

    if (f_InitializeSinglePartActorModel(actor, 0xC, 0x26) == 0) {
        actor->rotX = 0;
        actor->rotY = 0;
        actor->rotZ = 0;
        p = f_AllocateActor(actor, 0x81, 3, 0x10);
        p->callback = f_UpdateCoalMiningTownScenePropActor;
        p->subtype = 1;
        p->x = actor->x;
        p->y = actor->y + 0x136;
        p->z = actor->z;
    }
}

void f_RenderScenePropModel(Actor *actor) {
    f_TestAndQueueActorForRender();
    f_UpdateActorUnscaledModelTransforms(actor);
}

/* Sets the actor up as a sprite with a timed frame sequence. */
void f_InitializeTimedSpriteActor(Actor *actor) {
    actor->resource = g_FileTableEntry10;
    f_StartActorTimedFrameSequence(actor, D_80139100, 0x16);
    actor->renderMode = 1;
    actor->spriteClut = 0;
    actor->renderKind = 0x13;
    actor->rotX = 0;
    actor->rotY = 0;
    actor->rotZ = 0;
    actor->unk47 = 0;
    actor->partFrame = 0;
}

void f_BillboardPropWithOwner(u8 *a) {
    u8 *s;
    u8 *m;

    if (g_InsideWeaponlessInterior == 0) {
        a[4] = 3;
        return;
    }
    a[1] = PTR_AT(a, 0x10)[1];
    f_AdvanceActorTimedFrameSequence(a);
    s = g_Camera;
    m = g_ScratchMatrix0;
    S16_AT(a, 0x56) = -S16_AT(s, 0x22);
    f_SetIdentityMatrix(m);
    RotMatrix(a + 0x54, m);
    MulMatrix0(s + 0x28, m, a + 0x98);
    S32_AT(a, 0xAC) = S16_AT(a, 0x2E);
    S32_AT(a, 0xB0) = S16_AT(a, 0x32);
    S32_AT(a, 0xB4) = S16_AT(a, 0x36);
}

/* Sets the actor up as a sprite with a timed frame sequence. */
void f_InitializeTimedSpriteActor2(Actor *actor) {
    actor->resource = g_FileTableEntry10;
    f_StartActorTimedFrameSequence(actor, D_80139100, 0x14);
    actor->renderMode = 1;
    actor->spriteClut = 0;
    actor->renderKind = 0x10;
    actor->rotX = 0;
    actor->rotY = 0;
    actor->rotZ = 0;
    actor->unk47 = 0;
    actor->partFrame = 0;
}

void f_ShowTimedFrameSprite(void *arg0) {
    S8_AT(arg0, 1) = 1;
    f_AdvanceActorTimedFrameSequence();
}

void f_UpdateCoalMiningTownScenePropActor();
void f_SpawnCoalMiningTownScenePropActorType3(Actor *actor) {
    Actor *p = f_AllocateActor(actor, 1, 3, 0x10);

    p->callback = f_UpdateCoalMiningTownScenePropActor;
    p->subtype = 3;
    p->x = actor->x;
    p->y = actor->y;
    p->z = actor->z;
    f_BeginScriptedInteractionAudio(1, 1);
}

void f_DoNothing(void) {
}

void f_RunTownPropScriptThenRemove(Actor *actor) {
    switch (actor->step) {
    case 0:
        actor->step++;
        f_InitializeActorScript(actor, NULL, D_80129A7C);
        actor->scriptStatus = 1;
        break;
    case 1:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            actor->state = 3;
            f_EndScriptedInteractionAudio();
        }
        break;
    }
}

void f_InitializeTownPropModel38Or39(Actor *actor) {
    M2C_UNK var_a2;

    var_a2 = 0x38;
    if ((u8) D_800BFA03 >= 4U) {
        var_a2 = 0x39;
    }
    if (f_InitializeSinglePartActorModel(actor, 0xC, var_a2) == 0) {
        actor->renderMode = (u8) (actor->renderMode | 4);
        S8_AT(actor->parts[0], 0x3F) = 0x50;
        actor->rotX = 0;
        actor->rotY = 0;
        actor->rotZ = 0;
        f_UpdateActorUnscaledModelTransforms(actor);
    }
}

void f_SwitchTownPropToBrokenModel(Actor *actor) {
    if (g_GameState.pad1[0x192] == 3) {
        f_SetActorPartModel(AS_S32(actor->parts[0]), 0xC, 0x39);
        g_GameState.pad1[0x192] = 4;
    }
    f_TestAndQueueActorForRender(actor);
}

void f_UpdateCoalMiningTownScenePropActor();
u8 *f_SpawnCoalMiningTownScenePropActorTypeC(s32 a) {
    u8 *p = f_AllocateActorRecordByType(1, 3, 1);

    if (p == NULL) {
        return NULL;
    }
    p[0x2] = 16;
    p[0x3] = 12;
    VOIDP_AT(p, 0x1C) = f_UpdateCoalMiningTownScenePropActor;
    S32_AT(p, 0x10) = a;
    return p;
}

extern s32 g_SpawnedPickup;
#define PLAYER (*(u8 **)&g_SpawnedPickup)
/* Gives the actor its one-part model, turned by a fixed angle. */
void f_InitializeStaticModelActor(Actor *actor) {
    if (f_InitializeSinglePartActorModel(actor, 0xC, 0x3E) == 0) {
        actor->renderMode = 0;
        actor->rotX = 0;
        actor->rotY = 0x898;
        actor->rotZ = 0;
    }
}

typedef struct { u16 x, w, z, d; } Box518C;
extern Box518C D_80129BDC[];
s32 f_PushCameraOutOfWallBoxes(u8 *a, s32 r)
{
    s32 i;
    Box518C *e;
    s16 dx, wx, dz, wz, adx, adz, px, pz;
    s32 r_p = r;

    for (i = 0; i < 3; i++) {
        dx = *(u16 *)(a + 2) - D_80129BDC[i].x;
        adx = dx;
        wx = D_80129BDC[i].w + r_p;
        px = wx;
        if ((u16)(dx + wx) > wx * 2) {
            continue;
        }
        dz = *(u16 *)(a + 0xA) - D_80129BDC[i].z;
        adz = dz;
        wz = D_80129BDC[i].d + r_p;
        pz = wz;
        if ((u16)(dz + wz) > wz * 2) {
            continue;
        }
        if (dx < 0) {
            adx = -dx;
            px = -wx;
        }
        if (dz < 0) {
            adz = -dz;
            pz = -wz;
        }
        if (wx - adx < wz - adz) {
            *(u16 *)(a + 2) = D_80129BDC[i].x + px;
            return 1;
        }
        *(u16 *)(a + 0xA) = D_80129BDC[i].z + pz;
        return 2;
    }
    return 0;
}

typedef struct { u16 v[3]; } V3u;
typedef struct { u16 x, y, z, w; } V4u;
typedef struct { s16 p0; u16 x; s16 p1; u16 y; s16 p2; u16 z; } P1F;
extern u8 *D_80129B6C[];
extern V3u D_80129B8C[];
extern V3u D_80129BA4[];
extern s16 g_CameraDistance;
void f_SetCameraPositionAroundTomba(u8 *a, s32 ang);
/* Runs when Tomba goes into an interior of this area. */
void f_EnterWeaponlessInterior(void) {
    Tomba *tomba = g_Tomba;
    u8 *c;
    u8 *g;
    V4u *e;
    u16 w;
    u32 j;

    e = (V4u *)D_80129B6C[g_CurrentInterior];
    j = AS_U16(tomba->groundFlags) & 0xF0;
    e = (V4u *)((u8 *)e + (j >> 1));
    tomba->x = e->x;
    c = g_CameraState_u8Array;
    if (AS_S16(tomba->appearanceFlags) < 0) {
        tomba->y = e->y + 0x46;
    } else {
        tomba->y = e->y;
    }
    D_1F800184 = 0;
    D_1F8001C6 = 0;
    g = g_SceneState_u8Array;
    w = e->z;
    tomba->z = w;
    w = e->w;
    g[0xE] = 1;
    c[2] = 2;
    c[3] = 0;
    tomba->rotY = w;
    if (g[0xF] != 7) {
        if (g[0xF] == 4) {
            P1F *s = (P1F *)g_Camera;
            V3u *tb = D_80129B8C;
            s->x = tb[U8_AT(tomba, 0x6A) >> 5].v[0];
            s->y = tb[U8_AT(tomba, 0x6A) >> 5].v[1];
            s->z = tb[U8_AT(tomba, 0x6A) >> 5].v[2];
        } else {
            P1F *s = (P1F *)g_Camera;
            V3u *tb = D_80129BA4;
            s->x = tb[g[0xF]].v[0];
            s->y = tb[g[0xF]].v[1];
            s->z = tb[g[0xF]].v[2];
        }
        f_ResetTombaControlState(tomba);
        tomba->subState = 0x24;
        tomba->step = 0;
    } else {
        S16_AT(c, 0xA) = 0x118;
        g[7] = 1;
        tomba->subState = 6;
        tomba->step = 4;
        tomba->subStep = 0;
        tomba->groundFlags = 0;
        S16_AT(c, 0x52) = 0x1C00;
        S32_AT(c, 0x58) = 0x160;
        S16_AT(c, 0xE) = AS_U16(tomba->y) + ((rsin(S16_AT(c, 0xA)) * (g_CameraDistance + S32_AT(c, 0x58))) >> 12);
        f_SetCameraPositionAroundTomba(c, (U16_AT(c, 0x52) + 0x800) & 0xFFF);
    }
    f_SnapCameraPositionAndRebuildView(c, POS(tomba));
}

void f_SetCameraPositionAroundTomba(u8 *a, s32 ang);
extern u16 *D_80129B6C_u16PtrArray[];
/* Runs when Tomba comes out of an interior of this area. */
void f_LeaveWeaponlessInterior(void)
{
    Tomba *tomba = g_Tomba;
    u8 *cam;
    u16 *p;
    u8 *g;
    u16 k;
    s32 i;
    u16 rs_l6;

    g = g_SceneState_u8Array;
    tomba->forcedOrientation = 0;
    g[0xE] = 0;
    D_1F800184 = NULL;
    {u16 *q; u32 j;
    p = D_80129B6C_u16PtrArray[g[0xF]];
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
    if (g_CurrentInterior == 7) {
        tomba->subState = 6;
        tomba->step = 4;
        tomba->subStep = 1;
        tomba->groundFlags = 0;
        U16_AT(cam, 0x52) = AS_U16(tomba->rotY);
    } else {
        f_ResetTombaControlState(tomba);
        tomba->subState = 0x24;
        tomba->step = 0;
        U16_AT(cam, 0x52) = AS_U16(tomba->rotY) + 0x800;
    }
    *(s32 *)(cam + 0x58) = 0;
    S16_AT(cam, 0xA) = 0x178;
    f_SetCameraPositionAroundTomba(cam, (U16_AT(cam, 0x52) + 0x800) & 0xFFF);
    f_SnapCameraPositionAndRebuildView(cam, POS(tomba));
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

typedef struct { s16 lo; s16 hi; } HalfPair;
void f_PlaceCameraAroundTomba(u8 *a, Tomba *tomba, s32 ang0) {
    s32 ang = ang0 & 0xFFF;
    u8 *g;
    u8 *sc;
    s16 r;
    s16 dx;
    s16 dz;
    s16 ang2;
    s16 d;
    s16 x;
    s16 z;
    HalfPair p[3];

    if (a[0x64] == 1) {
        g = (u8 *)&g_SceneState;
        if (g[0xE] != 0 && g[0xF] != 7) {
            r = (u32)(-(rcos(S16_AT(a, 0x6E)) * -S16_AT(a, 0x6C))) >> 12;
        } else {
            r = (u32)(-(rcos(S16_AT(a, 0xA)) * -S16_AT(a, 0x6C))) >> 12;
        }
    } else {
        r = (u32)(-(rcos(S16_AT(a, 0xA)) * (g_CameraDistance + S32_AT(a, 0x58)))) >> 12;
    }
    x = tomba->x + ((rcos(ang) * r) >> 12);
    z = tomba->z - ((rsin(ang) * r) >> 12);
    p[0].hi = x;
    p[2].hi = z;
    if (g_InsideWeaponlessInterior == 0) {
        f_PushCameraOutOfWallBoxes(p, 0x258);
    }
    sc = g_Camera;
    dz = p[2].hi - U16_AT(sc, 0xA);
    dx = p[0].hi - U16_AT(sc, 2);
    ang2 = ratan2(-dz, dx);
    d = SquareRoot0(dx * dx + dz * dz);
    S32_AT(g_Camera, 0) += rcos(ang2) * d;
    S32_AT(sc, 8) -= rsin(ang2) * d;
    if (d < 0x191) {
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
        u8 *g = g_SceneState_u8Array;
        if (g[0xE] != 0 && g[0xF] != 7) {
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

extern P1F g_Camera_P1F;
s32 f_ProbeCameraWallTriangles(s32 *pos, s16 *off);
static inline s32 probe(Tomba *tomba, s32 ang0) {
    u16 ang = ang0;
    s32 c = (rcos(ang) * 1200) >> 12;
    s32 s = -(rsin(ang) * 1200) >> 12;
    s16 *v = g_ScratchVectorA_s16Array;
    v[0] = c;
    v[2] = s;
    v[1] = S16_AT(tomba, 0x62);
    return f_ProbeCameraWallTriangles((s32 *)(POS(tomba)), v);
}
s32 f_AvoidWallsWithCameraYaw(u8 *a) {
    Tomba *tomba = g_Tomba;
    s32 ang;
    s32 w;
    s32 c;
    s32 s;
    s16 *v;
    P1F q;
    s32 a0v;

    if (g_InsideWeaponlessInterior != 0) {
        return 0;
    }
    a0v = (AS_U16(tomba->rotY) + 0x800) & 0xFFF;
    c = (rcos(a0v) * 1200) >> 12;
    s = -(rsin(a0v) * 1200) >> 12;
    v = g_ScratchVectorA_s16Array;
    v[0] = c;
    v[2] = s;
    v[1] = S16_AT(tomba, 0x62);
    a[0x65] = f_ProbeCameraWallTriangles((s32 *)(POS(tomba)), v);
    v[0] = (s16)c / 2;
    v[2] = (s16)s / 2;
    v[1] = S16_AT(tomba, 0x62);
    a[0x65] |= f_ProbeCameraWallTriangles((s32 *)(POS(tomba)), v);
    if (a[0x65] != 0) {
        v[0] = 0;
        v[2] = 0;
        v[1] = S16_AT(tomba, 0x62);
        q.x = g_Camera_P1F.x;
        q.y = U16_AT(tomba, 0x32);
        q.z = g_Camera_P1F.z;
        if (f_ProbeCameraWallTriangles((s32 *)&q, v) == 0) {
            if (f_TestWrappedAngleSide(tomba->rotY, S16_AT(a, 0x52), 0) == 0) {
                goto end;
            }
        }
        if (f_TestWrappedAngleSide((s16)(AS_U16(tomba->rotY) + 0x400), S16_AT(a, 0x52), 0) == 0) {
            w = AS_U16(tomba->rotY) - 0x400;
        } else {
            w = AS_U16(tomba->rotY) + 0x400;
        }
        ang = w & 0xFFF;
        if (probe(tomba, ang) != 0) {
            s32 ang2 = ang + 0x800;
            if (probe(tomba, ang2) != 0) {
                goto end;
            }
            ang = ang2;
        }
        do {
            S16_AT(a, 0x6A) = ang - 0x800;
            a[0x65] = 2;
        } while (0);
    }
end:
    return a[0x65];
}

void f_UpdateTownCameraYaw(u8 *a, Tomba *tomba) {
    if (D_1F8001C6 != 0) {
        S16_AT(a, 0x52) = f_StepAngleTowardEased(tomba->rotY, S16_AT(a, 0x52), 2);
        return;
    }
    if (g_InteriorTransitionGate != 0 || tomba->itemLock != 0) {
        return;
    }
    switch (a[3]) {
    case 0:
        if (tomba->speed < 0xE00) {
            a[3] = 1;
            S16_AT(a, 0x68) = 0x14;
            return;
        }
        if (f_AvoidWallsWithCameraYaw(a) == 0) {
            S16_AT(a, 0x52) = f_StepAngleTowardEased(tomba->rotY, S16_AT(a, 0x52), 1);
        }
        return;
    case 1:
        if (tomba->speed >= 0xD01) {
            break;
        }
        if (--S16_AT(a, 0x68) == 0) {
            a[3]++;
        }
        return;
    case 2:
        if (tomba->speed >= 0xB00) {
            break;
        }
        if (f_AvoidWallsWithCameraYaw(a) == 0) {
            S16_AT(a, 0x52) = f_StepAngleTowardEased(tomba->rotY, S16_AT(a, 0x52), 0);
        } else if (a[0x65] == 2) {
            a[3]++;
            S16_AT(a, 0x52) = f_StepAngleTowardEased(S16_AT(a, 0x6A), S16_AT(a, 0x52), 0);
        }
        return;
    case 3:
        if (tomba->speed != 0) {
            break;
        }
        if (f_AvoidWallsWithCameraYaw(a) == 0) {
            S16_AT(a, 0x52) = f_StepAngleTowardEased(S16_AT(a, 0x6A), S16_AT(a, 0x52), 0);
        }
        return;
    default:
        return;
    }
    a[3] = 0;
}

typedef struct { s16 xl, x, yl, y, zl, z; } Pos;
#define G8(o) (((u8 *)&g_SceneState)[o])
extern u8 g_Tomba_x[];
extern V3u D_80129BD0[];
static inline s32 Idx5(u8 *g)
{
    return g[0xF] - 5;
}
/* f_SetCameraPositionAroundTomba, inlined */
static inline void inl_801167C4(u8 *a, s32 ang) {
    Tomba *tomba = g_Tomba;
    s16 *c;
    s16 r;
    s16 x, z;

    r = -(rcos(S16_AT(a, 0xA)) * ((c = (s16 *)g_Camera)[0xF] + S32_AT(a, 0x58))) >> 12;
    x = tomba->x + ((rcos((s16)ang) * r) >> 12);
    z = tomba->z - ((rsin((s16)ang) * r) >> 12);
    c[1] = x;
    c[5] = z;
    a[0x66] |= 1;
}
/* The camera of an area where Tomba walks in every direction. */
void f_UpdateFreeRoamCamera(u8 *a) {
    Tomba *tomba = g_Tomba;
    Pos pos;
    s32 k;
    s32 x;
    V3u *e;
    V3u *tb;
    u8 *p;
    u8 *sc;
    u8 *g;
    u8 *g2;
    u8 *g1;

    /* a[2]: 0 set it up, 1 follow Tomba, 2 inside a building, 3 / 4 / 5 going from one to another */
    switch (a[2]) {
    case 0:
        p = g_CameraState_u8Array;
        S16_AT(p, 0x6C) = 0x500;
        S16_AT(p, 0x6E) = 0xA0;
        a[0x65] = 0;
        S32_AT(a, 0x58) = 0;
        g_CameraDistance = -0xA0A;
        U16_AT(a, 0x68) = 0;
        a[3] = 0;
        a[2]++;
        if (g_AreaSection == 8) {
            S16_AT(a, 0xA) = 0x40;
        } else {
            S16_AT(a, 0xA) = 0x178;
        }
        S16_AT(a, 0x52) = tomba->rotY + 0x800;
        k = rsin(S16_AT(a, 0xA));
        sc = g_Camera;
        S16_AT(a, 0xE) = tomba->y + ((k * S16_AT(sc, 0x1E)) >> 12);
        inl_801167C4(a, (U16_AT(a, 0x52) + 0x800) & 0xFFF);
        /* after a boss: further away */
        if ((u32)(g_GameplayPhase - 5) < 2) {
            S16_AT(a, 0xA) = 0x160;
            S32_AT(a, 0x58) = 0x320;
            a[2] = 5;
            inl_801167C4(a, (U16_AT(a, 0x52) + 0x800) & 0xFFF);
            f_SetCameraHeight(a, S16_AT(a, 0x3E));
            f_SnapCameraPositionAndRebuildView(a, POS(tomba));
            break;
        }
    case 1: /* a.s1_A = the angle it looks down from; +0x58 = more distance */
        f_ApproachCameraPositionAndRebuildView(a, POS(tomba));
        f_PlaceCameraAroundTomba(a, tomba, (s16)(U16_AT(a, 0x52) + 0x800));
        f_SetCameraHeight(a, tomba->y);
        f_UpdateTownCameraYaw(a, tomba);
        g1 = (u8 *)&g_SceneState;
        if (g1[0xE] != 0 && g1[0xF] != 7) {
            S16_AT(a, 0xA) = 0x10;
            goto set360;
        }
        if (g_AreaSection == 8) {
            S16_AT(a, 0xA) = 0x40;
        } else if (!(tomba->groundFlags & 0xC800)) {
            S16_AT(a, 0xA) = 0x178;
        } else {
            S16_AT(a, 0xA) = 0x280;
        }
        /* He carries something: a little further. */
        if (tomba->itemLock != 0) {
        set360:
            S32_AT(a, 0x58) = 0x360;
        } else {
            S32_AT(a, 0x58) = 0;
        }
        break;
    case 2: /* one place for each building; it only turns to look at him */
        g = (u8 *)&g_SceneState;
        switch (g[0xF]) {
        case 7:
            inl_801167C4(a, (U16_AT(a, 0x52) + 0x800) & 0xFFF);
            f_SetCameraHeight(a, tomba->y);
            f_SnapCameraPositionAndRebuildView(a, POS(tomba));
            break;
        case 3: /* the ones with more than one room choose by where he is */
            f_ApproachCameraPositionAndRebuildView(a, POS(tomba));
            if (tomba->z >= 0x1EDC) {
                pos.x = 0x2687;
                pos.y = -0xC30;
                pos.z = 0x1AAD;
            } else {
                V3u *tb = D_80129BA4;
                u8 *g2 = (u8 *)&g_SceneState;
                pos.x = tb[g2[0xF]].v[0];
                pos.y = tb[g2[0xF]].v[1];
                pos.z = tb[g2[0xF]].v[2];
            }
            f_ApproachFixedPosition3D(g_Camera, &pos, 0);
            break;
        case 4: {
            s32 k;
            s16 x;
            f_ApproachCameraPositionAndRebuildView(a, POS(tomba));
            x = tomba->x;
            if (x >= 0x1DB1) {
                k = 3;
            } else if (x >= 0x189D) {
                k = 2;
            } else {
                k = x >= 0x12C1;
            }
            pos.x = D_80129B8C[k].v[0];
            pos.y = D_80129B8C[k].v[1];
            pos.z = D_80129B8C[k].v[2];
            f_ApproachFixedPosition3D(g_Camera, &pos, 0);
            break;
        }
        case 5: /* with two floors */
        case 6:
            f_ApproachCameraPositionAndRebuildView(a, POS(tomba));
            if (tomba->y < -0x1004) {
                s16 *c = (s16 *)g_Camera;
                V3u *tb = D_80129BD0;
                u8 *g2 = (u8 *)&g_SceneState;
                c[1] = tb[Idx5(g2)].v[0];
                c[3] = tb[Idx5(g2)].v[1];
                c[5] = tb[Idx5(g2)].v[2];
                a[3] = 1;
            } else if (a[3] != 0) {
                s16 *c = (s16 *)g_Camera;
                V3u *tb = D_80129BA4;
                u8 *g2 = (u8 *)&g_SceneState;
                c[1] = tb[g2[0xF]].v[0];
                c[3] = tb[g2[0xF]].v[1];
                c[5] = tb[g2[0xF]].v[2];
                a[3] = 0;
            } else {
                V3u *tb = D_80129BA4;
                u8 *g2 = (u8 *)&g_SceneState;
                pos.x = tb[g2[0xF]].v[0];
                pos.y = tb[g2[0xF]].v[1];
                pos.z = tb[g2[0xF]].v[2];
                f_ApproachFixedPosition3D(g_Camera, &pos, 0);
            }
            break;
        default:
            f_ApproachCameraPositionAndRebuildView(a, g_Tomba_x);
            pos.x = D_80129BA4[g[0xF]].v[0];
            pos.y = D_80129BA4[g[0xF]].v[1];
            pos.z = D_80129BA4[g[0xF]].v[2];
            f_ApproachFixedPosition3D(g_Camera, &pos, 0);
            break;
        }
        a[0x66] = 3;
        break;
    case 3: /* 90 frames after going out */
        if (a[3] == 0) {
            U16_AT(a, 0x68) = 0x5A;
            a[3]++;
        } else if (--S16_AT(a, 0x68) == 0 || g_InteriorTransitionGate == 0) {
            a[2] = 1;
            a[3] = 0;
        }
        f_ApproachCameraPositionAndRebuildView(a, POS(tomba));
        f_SetCameraHeight(a, tomba->y);
        break;
    case 4:
        a[2]++;
        f_SetCameraFocusPosition(POS(tomba));
        S32_AT(a, 0x58) = 0x320;
        S16_AT(a, 0xA) = 0x160;
    case 5:
        f_ApproachCameraPositionAndRebuildView(a, POS(tomba));
        f_PlaceCameraAroundTomba(a, tomba, (s16)(U16_AT(a, 0x52) + 0x800));
        f_SetCameraHeight(a, S16_AT(a, 0x3E));
        if (g_ScriptedInteractionMode == 0) {
            a[2] = 1;
            a[3] = 0;
        }
        break;
    }
}

void f_ResetCameraDistanceAndPitch(void)
{
    CameraState *c = &g_CameraState;

    c->unk6C = 0x500;
    c->unk6E = 0xA0;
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

/* Loads X/Y/Z and yaw from the interior-indexed A02 transform table for one placement variant, adding the
 * mirrored-side Y offset when the actor orientation flag is set. */
void f_ApplyCoalMiningTownInteriorPlacementTransform(u8 *t, s32 i)
{
    u8 *p;
    u32 o;

    o = U16_AT(t, 0x6A) & 0xF0;
    p = D_80129B6C[g_CurrentInterior];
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

/* Follows Tomba from a fixed direction (areas with free movement). */
void f_UpdateFreeRoamFixedYawCamera(u8 *a) {
    Tomba *tomba = g_Tomba;
    s16 v[6];

    switch (a[4]) {
    case 0:
        S16_AT(a, 0x70) = 0x1400 - g_CameraYaw_u16;
        a[4]++;
        break;
    case 1:
        v[1] = tomba->x;
        v[3] = tomba->y - 0x20;
        v[5] = tomba->z;
        f_ApproachCameraPositionAndRebuildView(a, v);
        f_PlaceCameraAroundTomba(a, tomba, S16_AT(a, 0x70));
        f_SetCameraHeight(a, (s16)(tomba->y - 0x20));
        break;
    }
}

extern s16 D_80129C04[];
/* f_MapCoalMiningTownInteriorIdToVariant, inlined */
static inline s32 inl_80117658(s32 k) {
    s32 r = 0;

    if (k == 5) {
        r = 0;
    } else if (k == 6) {
        r = 1;
    } else if (k == 7) {
        r = 2;
    } else if (k == 8) {
        r = 3;
    } else if (k == 10) {
        r = 4;
    } else if (k == 12) {
        r = 5;
    } else if (k == 13) {
        r = 6;
    } else if (k == 9) {
        r = 7;
    } else if (k == 14) {
        r = 8;
    }
    return r;
}
/* f_GetRoomNumberFromTerrain, inlined */
static inline s32 inl_801176EC(s32 a, s32 b) {
    s32 r;

    switch (b) {
    case 1:
        r = 1;
        break;
    case 2:
        r = 2;
        break;
    case 3:
        r = 11;
        break;
    case 4:
        if (a == 0) {
            r = 6;
        } else if (a == 0x20) {
            r = 5;
        } else if (a == 0x40) {
            r = 4;
        } else {
            r = 3;
        }
        break;
    case 5:
        if (a == 0) {
            r = 9;
        } else {
            r = 10;
        }
        break;
    case 6:
        if (a == 0) {
            r = 7;
        } else {
            r = 8;
        }
        break;
    case 7:
        r = 12;
        break;
    case 0:
    default:
        r = 0;
        break;
    }
    return r;
}
void f_UpdateDoorEnterHint(actor)
Actor *actor;
{
    Tomba *tomba = g_Tomba;
    s16 k;

    switch (actor->step) {
    case 0:
        if ((tomba->groundFlags & 0xF000) == 0x2000) {
            s32 t;
            u8 c;
            t = inl_80117658(tomba->groundFlags & 0x1F);
            t = inl_801176EC(tomba->groundFlags & 0xF0, t);
            c = actor->subtype;
            if (c == t) {
                actor->timer = 0x3C;
                actor->step++;
                k = D_80129C04[c];
                if (k != -1) {
                    actor->unk14 = f_SpawnMovementHintActor(k, 2);
                } else {
                    actor->unk14 = NULL;
                }
            }
        }
        break;
    case 1:
        if (actor->timer != 0) {
            actor->timer--;
        }
        if ((tomba->groundFlags & 0xF000) != 0x2000 && actor->timer == 0) {
            if (actor->unk14 != NULL) {
                actor->unk14[4] = 2;
                actor->unk14 = NULL;
            }
            actor->step = 0;
        }
        break;
    }
}

typedef struct { u8 pad0[7]; u8 unk7; u8 pad8[7]; u8 unkF; u8 unk10; } AreaState808_10;
extern AreaState808_10 g_SceneState_AreaState808_10;
void f_UpdateDoorOpening(actor)
Actor *actor;
{
    Tomba *tomba = g_Tomba;
    s32 c;
    s32 t;
    s16 k;
    s32 r;
    u8 *p;

    switch (actor->step) {
    case 0:
        if (((tomba->groundFlags & 0xF000) == 0x2000 && tomba->forceUpdate == 0) || g_InteriorTransition == 5) {
            c = inl_80117658(tomba->groundFlags & 0x1F);
            t = inl_801176EC(tomba->groundFlags & 0xF0, c);
            if (c == actor->mirrored) {
                if (actor->subtype == t) {
                    g_SceneState_AreaState808_10.unk10 = 1;
                    g_SceneState_AreaState808_10.unkF = c;
                    D_1F8001C6 = 1;
                    actor->behaviour = 0;
                    k = D_80129C04[t];
                    if (k != -1) {
                        actor->unk14 = f_SpawnMovementHintActor(k, 2);
                    } else {
                        actor->unk14 = NULL;
                    }
                    if (actor->unkBF != 0) {
                        f_PlaySoundEffect(0x17, 0, 0xF);
                    }
                    if (tomba->groundFlags != 0x2009) {
                        tomba->airState = 0;
                        f_ResetTombaControlState(tomba);
                        tomba->subState = 0;
                        tomba->step = 0;
                        tomba->subStep = 0;
                    }
                } else {
                    actor->behaviour = 1;
                }
                actor->step++;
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
        r = g_SceneState_AreaState808_10.unk10;
        if (r == 2 && g_SceneState_AreaState808_10.unk7 == 0) {
            p = actor->unk14;
            actor->step++;
            if (p != NULL) {
                p[4] = r;
                actor->unk14 = NULL;
            }
        }
        break;
    case 3:
        if (((tomba->groundFlags & 0xF000) == 0x2000 && tomba->forceUpdate == 0) || g_InteriorTransition == 6) {
            t = inl_801176EC(tomba->groundFlags & 0xF0, g_CurrentInterior);
            if (actor->subtype == t) {
                g_InteriorTransition = 3;
                actor->behaviour = 0;
                if (actor->unkBF != 0) {
                    f_PlaySoundEffect(0x17, 0, 0xF);
                }
                if (tomba->groundFlags != 0x2009) {
                    tomba->airState = 0;
                    f_ResetTombaControlState(tomba);
                    tomba->subState = 0;
                    tomba->step = 0;
                    tomba->subStep = 0;
                }
            } else {
                if (actor->behaviour == 0) {
                    actor->rotY = actor->unk5A;
                    f_UpdateActorUnscaledModelTransforms(actor);
                }
                actor->behaviour = 1;
            }
            actor->step++;
        }
        break;
    case 4:
        if (g_SceneState_AreaState808_10.unk10 == 4 && g_SceneState_AreaState808_10.unk7 == 0) {
            actor->step++;
        }
        break;
    case 5:
        r = 0;
        switch (actor->animation) {
        case 0:
            actor->unk50 += 0x40;
            if (actor->unk50 > 0) {
                actor->unk50 = 0;
                r = 1;
            }
            break;
        case 1:
            actor->unk50 -= 0x40;
            if (actor->unk50 < 0) {
                actor->unk50 = 0;
                r = 1;
            }
            break;
        }
        actor->rotY = actor->unk5A - actor->unk50;
        if (r != 0) {
            if (actor->behaviour == 0 && actor->unkBF != 0) {
                f_PlaySoundEffect(0x18, 0, 0xF);
            }
            actor->step = 0;
            actor->behaviour = 2;
        }
        break;
    }
}

extern u8 D_80129BF4[];
/* f_UpdateDoorState1, inlined */
static inline void f_UpdateDoorState1_inl(Actor *actor)
{
    switch (actor->subState) {
    case 0:
        if (g_EventRemoveAllTheCappers == 0xFF) {
            actor->subState = 1;
            return;
        }
        f_UpdateDoorEnterHint(actor);
        return;
    case 1:
        f_UpdateDoorOpening(actor);
        return;
    }
}
/* The doors of the area (mirrored = the building each one opens; 11 to 13 have no model of their own). */
void f_UpdateDoorActor(Actor *actor)
{
    switch (actor->state) {
    case 0:
        if (f_InitializeSinglePartActorModel(actor, 0xC, D_80129BF4[actor->subtype]) != 0) {
            break;
        }
        actor->behaviour = 2;
        actor->unk50 = 0;
        AS_S32(actor->unk14) = 0;
        actor->unkBF = 1;
        actor->poolFlags |= 0x80;
        actor->state++;
        actor->unk5A = actor->rotY;
        switch (actor->subtype) {
        case 0:
            actor->animation = 1;
            actor->mirrored = 0;
            break;
        case 1:
            actor->animation = 1;
            actor->mirrored = 1;
            break;
        case 2:
            actor->animation = 1;
            actor->mirrored = 2;
            break;
        case 3:
            actor->animation = 1;
            actor->mirrored = 4;
            break;
        case 4:
            actor->animation = 1;
            actor->mirrored = 4;
            break;
        case 5:
            actor->animation = 1;
            actor->mirrored = 4;
            break;
        case 6:
            actor->animation = 1;
            actor->mirrored = 4;
            break;
        case 7:
            actor->animation = 1;
            actor->mirrored = 6;
            break;
        case 8:
            actor->animation = 1;
            actor->mirrored = 6;
            break;
        case 9:
            actor->animation = 1;
            actor->mirrored = 5;
            break;
        case 10:
            break;
        case 11:
            actor->unkBF = 0;
            *(s32 *)(actor->parts[0] + 0x40) = 0;
            actor->mirrored = 3;
            break;
        case 12:
            actor->unkBF = 0;
            *(s32 *)(actor->parts[0] + 0x40) = 0;
            actor->mirrored = 7;
            break;
        case 13:
            actor->unkBF = 0;
            *(s32 *)(actor->parts[0] + 0x40) = 0;
            actor->mirrored = 8;
            break;
        }
        f_UpdateActorUnscaledModelTransforms(actor);
        break;
    case 1:
        /* the doors, the gates, and the one that only opens once */
        switch (actor->subtype) {
        case 0:
            f_UpdateDoorState1_inl(actor);
            break;
        case 1:
            f_UpdateDoorState1_inl(actor);
            break;
        case 2:
            f_UpdateDoorState1_inl(actor);
            break;
        case 3:
            f_UpdateDoorState1_inl(actor);
            break;
        case 4:
            f_UpdateDoorState1_inl(actor);
            break;
        case 5:
            f_UpdateDoorState1_inl(actor);
            break;
        case 6:
            f_UpdateDoorState1_inl(actor);
            break;
        case 7:
            f_UpdateDoorState1_inl(actor);
            break;
        case 8:
            f_UpdateDoorState1_inl(actor);
            break;
        case 9:
            f_UpdateDoorState1_inl(actor);
            break;
        case 10:
            break;
        case 11:
            f_UpdateDoorOpening(actor);
            break;
        case 12:
            f_UpdateDoorOpening(actor);
            break;
        case 13:
            if (actor->subState == 0) {
                f_UpdateDoorEnterHint(actor);
            }
            break;
        }
        if (f_TestAndQueueActorForRender(actor) != 0 && actor->behaviour == 0) {
            f_UpdateActorUnscaledModelTransforms(actor);
        }
        /* Not drawn from inside a building. */
        if (g_InsideWeaponlessInterior != 0) {
            actor->active = 0;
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

s32 f_StepDoorAngle(u8 *a) {
    s32 r = 0;

    switch (a[0x46]) {
    case 0:
        S16_AT(a, 0x50) += 0x40;
        if (S16_AT(a, 0x50) > 0) {
            S16_AT(a, 0x50) = 0;
            r = 1;
        }
        break;
    case 1:
        S16_AT(a, 0x50) -= 0x40;
        if (S16_AT(a, 0x50) < 0) {
            S16_AT(a, 0x50) = 0;
            r = 1;
        }
        break;
    }
    S16_AT(a, 0x56) = S16_AT(a, 0x5A) - S16_AT(a, 0x50);
    return r;
}

/* Maps Coal-Mining Town interior IDs 5-14 onto compact variant indices 0-8, returning zero for interior 5 and
 * unsupported values. */
s32 f_MapCoalMiningTownInteriorIdToVariant(s32 k) {
    s32 r = 0;

    if (k == 5) {
        r = 0;
    } else if (k == 6) {
        r = 1;
    } else if (k == 7) {
        r = 2;
    } else if (k == 8) {
        r = 3;
    } else if (k == 10) {
        r = 4;
    } else if (k == 12) {
        r = 5;
    } else if (k == 13) {
        r = 6;
    } else if (k == 9) {
        r = 7;
    } else if (k == 14) {
        r = 8;
    }
    return r;
}

s32 f_GetRoomNumberFromTerrain(s32 a, s32 b) {
    s32 r;

    switch (b) {
    case 1:
        r = 1;
        break;
    case 2:
        r = 2;
        break;
    case 3:
        r = 11;
        break;
    case 4:
        if (a == 0) {
            r = 6;
        } else if (a == 0x20) {
            r = 5;
        } else if (a == 0x40) {
            r = 4;
        } else {
            r = 3;
        }
        break;
    case 5:
        if (a == 0) {
            r = 9;
        } else {
            r = 10;
        }
        break;
    case 6:
        if (a == 0) {
            r = 7;
        } else {
            r = 8;
        }
        break;
    case 7:
        r = 12;
        break;
    case 0:
    default:
        r = 0;
        break;
    }
    return r;
}

void f_UpdateDoorState1(void *arg0) {
    u8 temp_v1;

    temp_v1 = U8_AT(arg0, 5);
    switch (temp_v1) {                              /* irregular */
    case 0:
        if (g_EventRemoveAllTheCappers == 0xFF) {
            U8_AT(arg0, 5) = 1U;
            return;
        }
        f_UpdateDoorEnterHint();
        return;
    case 1:
        f_UpdateDoorOpening();
        return;
    }
}

void f_UpdateDoorAfterQuest_801177F8(void *arg0) {
    u8 temp_v1;

    temp_v1 = U8_AT(arg0, 5);
    switch (temp_v1) {                              /* irregular */
    case 0:
        if (g_EventRemoveAllTheCappers == 0xFF) {
            U8_AT(arg0, 5) = 1U;
            return;
        }
        f_UpdateDoorEnterHint();
        return;
    case 1:
        f_UpdateDoorOpening();
        return;
    }
}

void f_UpdateDoorAfterQuest_80117864(void *arg0) {
    u8 temp_v1;

    temp_v1 = U8_AT(arg0, 5);
    switch (temp_v1) {                              /* irregular */
    case 0:
        if (g_EventRemoveAllTheCappers == 0xFF) {
            U8_AT(arg0, 5) = 1U;
            return;
        }
        f_UpdateDoorEnterHint();
        return;
    case 1:
        f_UpdateDoorOpening();
        return;
    }
}

void f_UpdateDoorAfterQuest_801178D0(void *arg0) {
    u8 temp_v1;

    temp_v1 = U8_AT(arg0, 5);
    switch (temp_v1) {                              /* irregular */
    case 0:
        if (g_EventRemoveAllTheCappers == 0xFF) {
            U8_AT(arg0, 5) = 1U;
            return;
        }
        f_UpdateDoorEnterHint();
        return;
    case 1:
        f_UpdateDoorOpening();
        return;
    }
}

void f_UpdateDoorAfterQuest_8011793C(void *arg0) {
    u8 temp_v1;

    temp_v1 = U8_AT(arg0, 5);
    switch (temp_v1) {                              /* irregular */
    case 0:
        if (g_EventRemoveAllTheCappers == 0xFF) {
            U8_AT(arg0, 5) = 1U;
            return;
        }
        f_UpdateDoorEnterHint();
        return;
    case 1:
        f_UpdateDoorOpening();
        return;
    }
}

void f_UpdateDoorAfterQuest_801179A8(void *arg0) {
    u8 temp_v1;

    temp_v1 = U8_AT(arg0, 5);
    switch (temp_v1) {                              /* irregular */
    case 0:
        if (g_EventRemoveAllTheCappers == 0xFF) {
            U8_AT(arg0, 5) = 1U;
            return;
        }
        f_UpdateDoorEnterHint();
        return;
    case 1:
        f_UpdateDoorOpening();
        return;
    }
}

void f_UpdateDoorAfterQuest_80117A14(void *arg0) {
    u8 temp_v1;

    temp_v1 = U8_AT(arg0, 5);
    switch (temp_v1) {                              /* irregular */
    case 0:
        if (g_EventRemoveAllTheCappers == 0xFF) {
            U8_AT(arg0, 5) = 1U;
            return;
        }
        f_UpdateDoorEnterHint();
        return;
    case 1:
        f_UpdateDoorOpening();
        return;
    }
}

void f_UpdateDoorAfterQuest_80117A80(void *arg0) {
    u8 temp_v1;

    temp_v1 = U8_AT(arg0, 5);
    switch (temp_v1) {                              /* irregular */
    case 0:
        if (g_EventRemoveAllTheCappers == 0xFF) {
            U8_AT(arg0, 5) = 1U;
            return;
        }
        f_UpdateDoorEnterHint();
        return;
    case 1:
        f_UpdateDoorOpening();
        return;
    }
}

void f_UpdateDoorAfterQuest_80117AEC(void *arg0) {
    u8 temp_v1;

    temp_v1 = U8_AT(arg0, 5);
    switch (temp_v1) {                              /* irregular */
    case 0:
        if (g_EventRemoveAllTheCappers == 0xFF) {
            U8_AT(arg0, 5) = 1U;
            return;
        }
        f_UpdateDoorEnterHint();
        return;
    case 1:
        f_UpdateDoorOpening();
        return;
    }
}

void f_UpdateDoorAfterQuest_80117B58(void *arg0) {
    u8 temp_v1;

    temp_v1 = U8_AT(arg0, 5);
    switch (temp_v1) {                              /* irregular */
    case 0:
        if (g_EventRemoveAllTheCappers == 0xFF) {
            U8_AT(arg0, 5) = 1U;
            return;
        }
        f_UpdateDoorEnterHint();
        return;
    case 1:
        f_UpdateDoorOpening();
        return;
    }
}

void f_DoNothing_80117BC4(void) {
}

void f_UpdateDoorOpeningWrapper_80117BCC(void) {
    f_UpdateDoorOpening();
}

void f_UpdateDoorOpeningWrapper_80117BEC(void) {
    f_UpdateDoorOpening();
}

void f_UpdateDoorHintInState0(void *arg0) {
    if (U8_AT(arg0, 5) == 0) {
        f_UpdateDoorEnterHint();
    }
}

typedef struct { s16 w, h; } BoxWH;
extern s16 D_80129C20[];
extern BoxWH D_80129C40[];
void f_UpdateOreRockActor(Actor *actor)
{
    s16 *t;
    BoxWH *b;
    s16 w;

    switch (actor->state) {
    case 0:
        t = D_80129C20;
        if (f_InitializeSinglePartActorModel(actor, 0xC, t[actor->subtype]) != 0) {
            break;
        }
        actor->flags = 1;
        actor->onGround = 0;
        actor->state++;
        b = (BoxWH *)(((t[actor->subtype] - 0xB) << 2) + (s32)D_80129C40);
        w = b->w;
        actor->radius = w;
        actor->width = w * 2;
        w = b->h;
        actor->heightOffset = w;
        actor->height = w;
        break;
    case 1:
        if (f_TestAndQueueActorForRender(actor) != 0) {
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

typedef struct { u8 pad[0xC0]; u8 *parts[1]; } PartsOwner80117D64;
#define D64_I16(o) (*(s16 *)(a->pad + (o)))
#define D64_W16(o) (*(u16 *)(a->pad + (o)))
void f_UpdateHammerStakeActor(PartsOwner80117D64 *a) {
    switch (a->pad[4]) {
    case 0:
        a->pad[8] = 1;
        if (g_FreeModelPartCount <= 0) {
            a->pad[4] = 3;
            break;
        }
        D64_I16(0x80) = 0x50;
        D64_I16(0x82) = 0xA0;
        a->pad[9] = 1;
        a->pad[0] = 1;
        a->pad[0xD] = 0;
        a->pad[0xB] = 0;
        a->pad[0x29] = 0;
        D64_I16(0x84) = 0xC4;
        D64_I16(0x86) = 0xC4;
        a->pad[4]++;
        a->parts[0] = f_AllocateActorModelPart();
        *(s16 *)(a->parts[0] + 6) = -1;
        *(s16 *)(a->parts[0] + 0) = 0;
        *(s16 *)(a->parts[0] + 2) = 0;
        *(s16 *)(a->parts[0] + 4) = 0;
        *(s16 *)(a->parts[0] + 8) = 0;
        *(s16 *)(a->parts[0] + 0xA) = 0;
        *(s16 *)(a->parts[0] + 0xC) = 0;
        D64_I16(0xB8) = 0x1000;
        D64_I16(0xBA) = 0x1000;
        D64_I16(0xBC) = 0x1000;
        *(s16 *)(a->parts[0] + 0x38) = 0x1000;
        *(s16 *)(a->parts[0] + 0x3A) = 0x1000;
        *(s16 *)(a->parts[0] + 0x3C) = 0x1000;
        D64_W16(0x60) = D64_W16(0x32);
        a->pad[0x2B] = 0;
        if (a->pad[3] == 0) {
            a->pad[5] = 2;
            f_SetActorPartModel(a->parts[0], 0xC, 0xE);
        } else {
            f_SetActorPartModel(a->parts[0], 0xC, 0x27);
        }
        break;
    case 1:
        if (f_TestAndQueueActorForRender(a) == 0) {
            break;
        }
        switch (a->pad[5]) {
        case 0:
            if (a->pad[0x2B] != 0) {
                a->pad[0] = 3;
                D64_I16(0x40) = 8;
                a->pad[5]++;
                f_PlaySoundEffect(0x88, 0, 0);
            }
            break;
        case 1:
            if (--D64_I16(0x40) == 0) {
                a->pad[0x2B] = 2;
                a->pad[0] = 2;
                a->pad[5]++;
            }
            D64_W16(0xBA) -= 0x1D0;
            break;
        case 2:
            break;
        }
        f_UpdateActorScaledModelTransforms(a);
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

typedef struct { u8 pad[0xC0]; u8 *parts[1]; } PartsOwner80117FC0;
extern u8 D_800BFA0B;
#define FC0_I16(o) (*(s16 *)(a->pad + (o)))
#define FC0_W16(o) (*(u16 *)(a->pad + (o)))
void f_UpdateMachineFloorButtonActor(PartsOwner80117FC0 *a) {
    u8 *base;

    switch (a->pad[4]) {
    case 0:
        a->pad[8] = 1;
        if (g_FreeModelPartCount <= 0) {
            a->pad[4] = 3;
            break;
        }
        a->pad[9] = 1;
        a->pad[0] = 1;
        a->pad[4]++;
        base = g_FileTableEntry28;
        a->pad[0xD] = 4;
        FC0_I16(0x80) = 0x3C;
        FC0_I16(0x82) = 0x78;
        a->pad[0xB] = 0;
        a->pad[0x29] = 0;
        FC0_I16(0x84) = 0xC4;
        FC0_I16(0x86) = 0xC4;
        a->parts[0] = f_AllocateActorModelPart();
        *(s16 *)(a->parts[0] + 6) = -1;
        *(s16 *)(a->parts[0] + 0) = 0;
        *(s16 *)(a->parts[0] + 2) = 0;
        *(s16 *)(a->parts[0] + 4) = 0;
        *(s16 *)(a->parts[0] + 8) = 0;
        *(s16 *)(a->parts[0] + 0xA) = 0;
        *(s16 *)(a->parts[0] + 0xC) = 0;
        {
            s32 *offs = (s32 *)(base + 4);
            *(u8 **)(a->parts[0] + 0x40) = base + *(volatile s32 *)&(offs[0x12]);
        }
        a->parts[0][0x3F] = 8;
        FC0_W16(0x60) = FC0_W16(0x32);
        a->pad[0x2B] = 0;
        if (a->pad[3] == 0x65 && (D_800BFA0B & 1)) {
            a->pad[0] = 3;
            a->pad[0x2B] = 2;
            a->pad[5] = 2;
            FC0_W16(0x32) += 0x78;
        }
        break;
    case 1:
        if (g_InsideWeaponlessInterior == 0) {
            a->pad[4] = 3;
            break;
        }
        if (f_TestAndQueueActorForRender(a) == 0) {
            break;
        }
        switch (a->pad[5]) {
        case 0:
            if (a->pad[0x2B] != 0) {
                a->pad[0] = 3;
                FC0_I16(0x40) = 8;
                a->pad[5]++;
            }
            break;
        case 1:
            if (--FC0_I16(0x40) == 0) {
                a->pad[0x2B] = 2;
                a->pad[5]++;
            }
            FC0_W16(0x32) += 0xF;
            break;
        case 2:
            if (a->pad[0x2B] == 0) {
                FC0_I16(0x40) = 8;
                a->pad[5]++;
            }
            break;
        case 3:
            if (--FC0_I16(0x40) == 0) {
                a->pad[5] = 0;
                a->pad[0x2B] = 0;
                a->pad[0] = 1;
            }
            FC0_W16(0x32) -= 0xF;
            break;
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
    u8 b0, b1, b2, b3;
    s16 x, y, z, pad;
    void *fn;
} Placement16;
extern Placement16 D_80129C4C[];
void f_SpawnMachineFloorButton(u8 *a, s32 i) {
    Placement16 *p = &D_80129C4C[i];
    u8 *e;

    e = f_AllocateActorOfClass(a, p->b1 | ((p->b0 & 0x7F) << 8), 0, 0);
    if (e != NULL) {
        PTR_AT(e, 0x10) = a;
        e[2] = p->b2;
        e[0x28] = p->b0;
        PTR_AT(a, 0x14) = e;
        S32_AT(e, 0x2C) = p->x << 16;
        S32_AT(e, 0x30) = p->y << 16;
        S32_AT(e, 0x34) = p->z << 16;
        e[3] = p->b3;
        S16_AT(e, 0x54) = 0;
        S16_AT(e, 0x56) = 0;
        S16_AT(e, 0x58) = 0;
        VOIDP_AT(e, 0x1C) = p->fn;
    }
}

typedef struct { u8 pad[0xC0]; u8 *parts[1]; } PartsOwner80118354;
typedef struct { u8 b0; u8 b1; s16 v[6]; s16 idx; } PartInit80118354;
extern u8 *g_FileTableEntry30;
extern PartInit80118354 D_80129C6C[];
void f_ScrollConveyorTexture(s32 arg0);
void f_UpdateConveyorBeltActor(PartsOwner80118354 *a) {
    s32 i;
    u8 *base;
    s32 *offs;
    PartInit80118354 *e;
    u8 *q;

    switch (a->pad[4]) {
    case 0:
        a->pad[8] = 0xE;
        if (g_FreeModelPartCount < a->pad[8]) {
            a->pad[4] = 3;
            break;
        }
        a->pad[9] = a->pad[8];
        a->pad[0] = 1;
        a->pad[4]++;
        base = g_FileTableEntry30;
        a->pad[0xD] = 4;
        i = 0;
        a->pad[0xB] = 0;
        offs = (s32 *)(base + 4);
        for (; i < a->pad[8]; i++) {
            q = f_AllocateActorModelPart();
            a->parts[i] = q;
            *(s16 *)(q + 6) = -1;
            q[0x3E] = D_80129C6C[i].b0;
            q[0x3F] = 0x1E;
            *(s16 *)(q + 0) = D_80129C6C[i].v[0];
            *(s16 *)(q + 2) = D_80129C6C[i].v[1];
            *(s16 *)(q + 4) = D_80129C6C[i].v[2];
            *(s16 *)(q + 8) = D_80129C6C[i].v[3];
            *(s16 *)(q + 0xA) = D_80129C6C[i].v[4];
            *(s16 *)(q + 0xC) = D_80129C6C[i].v[5];
            *(u8 **)(q + 0x40) = base + offs[D_80129C6C[i].idx];
            *(s16 *)(q + 0x38) = D_80129C6C[i].idx;
        }
        *(s16 *)(a->pad + 0x80) = 0x23A;
        *(s16 *)(a->pad + 0x82) = 0x474;
        *(s16 *)(a->pad + 0x84) = 0x80;
        *(s16 *)(a->pad + 0x86) = 0xD2;
        f_UpdateActorSequentialAxisModelTransforms(a);
        break;
    case 1:
        a->pad[1] = 1;
        f_QueueClass4ActorForRender(a);
        switch (a->pad[5]) {
        case 0:
            if (g_EventRemoveAllTheCappers == 0xFF) {
                a->pad[5] = 1;
                *(s16 *)(a->pad + 0x40) = 0;
            }
            break;
        case 1:
            f_ScrollConveyorTexture(0xC);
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

extern u8 D_800A3CC0[];
extern s16 D_80129D4C[];
extern s16 D_80129D54[];
extern u8 D_80129D5C[];
/* Runs the Bury It in the Sand pit lifecycle. Each accepted interaction advances SandPitProgress and its
 * message/model entry; the third step completes event API ID 0x0C and retires the actor.\n\nEvent ownership
 * atlas: completes 0x0C Bury it in the Sand!. */
void f_UpdateBuryItInTheSandPitActor(Actor *actor)
{
    u8 *g;
    u8 *h;
    s32 k;

    switch (actor->state) {
    case 0:
        if (f_InitializeSinglePartActorModel(actor, 0xC, 0x3B) != 0) {
            break;
        }
        actor->radius = 0xBB;
        actor->width = 0x180;
        actor->flags = 1;
        actor->heightOffset = 0x190;
        actor->height = 0x190;
        actor->onGround = 0;
        actor->hitAngle = 0;
        actor->state++;
        f_InitializeActorScript(actor, 0, D_800A3CC0);
        h = (u8 *)&g_GameState;
        actor->y = D_80129D4C[h[0x157] & 0x7F];
        if (h[0x50] == 0xFF) {
            actor->state = 2;
            actor->flags = 3;
        }
        f_UpdateActorUnscaledModelTransforms(actor);
        break;
    case 1:
        if (f_TestAndQueueActorForRender(actor) != 0) {
            if (actor->hitAngle == 1) {
                g = (u8 *)&g_GameState;
                k = g[0x157];
                k &= 0x7F;
                f_QueueResourceMessage(D_80129D54[k], 0x41);
                {
                    s16 *t = D_80129D4C;
                    do { k++; } while (0);
                    actor->y = t[k];
                }
                g[0x157]++;
                f_UpdateActorUnscaledModelTransforms(actor);
                actor->hitAngle = 0;
                if (k == 3) {
                    f_UpdateEvent(0xC);
                    g[0x157] |= 0x80;
                    actor->state = 2;
                    actor->flags = k;
                    actor->subState = 0x80;
                }
            }
            if (actor->subState == 0) {
                switch (actor->step) {
                case 0:
                    if (actor->onGround != 0) {
                        actor->scriptStatus = 1;
                        actor->step++;
                    }
                    break;
                case 1:
                    if (actor->scriptStatus == 0xFF) {
                        f_LoadActorScript(actor, D_80129D5C);
                        actor->scriptStatus = 1;
                        actor->step++;
                    }
                    break;
                case 2:
                    if (actor->scriptStatus == 0xFF) {
                        g_GameState.pad1[0x156] |= 0x80;
                        actor->subState++;
                    }
                    break;
                }
                f_RunActorScriptInterpreter(actor);
            }
        }
        actor->onGround = 0;
        actor->hitAngle = 0;
        break;
    case 2:
        if (f_TestAndQueueActorForRender(actor) != 0) {
            f_UpdateActorUnscaledModelTransforms(actor);
        }
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

/* Possible DSSYS_3.OBJ/DsMix */
s32 f_ResetCameraScriptStep(void) {
    f_ResetCameraDistanceAndPitch();
    return 1;
}

typedef struct { u8 pad[0xC0]; u8 *parts[1]; } PartsOwner80118880;
extern s32 g_FileTableEntry29;
extern u8 D_8012A114[];
extern s16 *D_8012A100[];
void f_InitializeMachineRoomActor(PartsOwner80118880 *a) {
    s32 i;
    s16 *t;
    u8 *base;
    s32 *offs;
    u8 *q;
    s16 v;

    a->pad[8] = D_8012A114[a->pad[3] * 2];
    if (g_FreeModelPartCount < a->pad[8]) {
        a->pad[4] = 3;
        return;
    }
    a->pad[9] = a->pad[8];
    i = 0;
    base = g_FileTableEntry28;
    a->pad[0xD] = 0;
    a->pad[0xB] = 0;
    *(s16 *)(a->pad + 0x54) = 0;
    *(s16 *)(a->pad + 0x56) = 0;
    *(s16 *)(a->pad + 0x58) = 0;
    t = D_8012A100[a->pad[3]];
    offs = (s32 *)(base + 4);
    for (; i < a->pad[8]; i++) {
        q = f_AllocateActorModelPart();
        a->parts[i] = q;
        *(s16 *)(q + 6) = *t++;
        *(s16 *)(a->parts[i] + 0) = *t++;
        *(s16 *)(a->parts[i] + 2) = *t++;
        *(s16 *)(a->parts[i] + 4) = *t++;
        *(s16 *)(a->parts[i] + 8) = *t++;
        *(s16 *)(a->parts[i] + 0xA) = *t++;
        *(s16 *)(a->parts[i] + 0xC) = *t++;
        *(u8 **)(a->parts[i] + 0x40) = base + offs[*t];
        *(s16 *)(a->parts[i] + 0x38) = 0x1000;
        *(s16 *)(a->parts[i] + 0x3A) = 0x1000;
        *(s16 *)(a->parts[i] + 0x3C) = 0x1000;
        t++;
    }
    *(s16 *)(a->pad + 0xB8) = 0x1000;
    *(s16 *)(a->pad + 0xBA) = 0x1000;
    *(s16 *)(a->pad + 0xBC) = 0x1000;
    *(s16 *)(a->pad + 0x88) = 0;
    *(s16 *)(a->pad + 0x8A) = 0;
    *(s16 *)(a->pad + 0x8C) = 0;
    *(s32 *)(a->pad + 0x3C) = g_FileTableEntry29;
    a->pad[0x5E] = 0;
    switch (a->pad[3]) {
    case 0:
        f_StartActorSkeletalAnimation(a, D_80139F38, 0);
        *(s16 *)(a->pad + 0x80) = 0x190;
        *(s16 *)(a->pad + 0x82) = 0x320;
        *(s16 *)(a->pad + 0x84) = 0x5A7;
        *(s16 *)(a->pad + 0x86) = 0x5A7;
        break;
    case 1:
        *(s16 *)(a->pad + 0x80) = 10;
        *(s16 *)(a->pad + 0x82) = 10;
        *(s16 *)(a->pad + 0x84) = 10;
        *(s16 *)(a->pad + 0x86) = 10;
        break;
    case 2:
        f_StartActorSkeletalAnimation(a, D_80139F38, 2);
        *(s16 *)(a->pad + 0x80) = 0xDC;
        *(s16 *)(a->pad + 0x82) = 0x1B8;
        *(s16 *)(a->pad + 0x84) = 0x1B3;
        *(s16 *)(a->pad + 0x86) = 0x1B3;
        break;
    case 3:
    case 4:
        f_SpawnMachineFloorButton(a->pad, a->pad[3] - 3);
        f_StartActorSkeletalAnimation(a, D_80139F38, 3);
        *(s16 *)(a->pad + 0x80) = 0xDC;
        *(s16 *)(a->pad + 0x82) = 0x1B8;
        *(s16 *)(a->pad + 0x84) = 0x1B3;
        *(s16 *)(a->pad + 0x86) = 0x1B3;
        a->pad[0x47] = 0;
        break;
    }
    a->pad[0] = 1;
    a->pad[4]++;
}

s32 f_UpdateWashingMachineState2(Actor *actor) {
    if (actor->timer != 0) {
        if ((f_MovePickupToPoint(actor, (s32) actor->x, (s32) actor->z) << 0x10) != 0) {
            actor->subState = 3;
        }
    } else if (g_GameState.pad1[0x18D] & 0x80) {
        if ((f_MovePickupToPoint(actor, (s32) (s16) ((u16) actor->x - 0x14A), (s32) (s16) ((u16) actor->z - 0x10E)) << 0x10) != 0) {
            actor->subState = 1;
            actor->step = 0;
            actor->behaviour = 4;
        }
    } else if ((f_MovePickupToPoint(actor, (s32) (s16) ((u16) actor->x - 0x118), (s32) (s16) ((u16) actor->z - 0x10E)) << 0x10) != 0) {
        g_GameState.pad1[0x18D] = 3;
        actor->subState = 0;
    }
    return f_ScrollWashingMachineWater((s32) (AS_U16(actor->speed) << 0x10) >> 0x18);
}

extern u8 D_800BF9FE;
extern u16 D_800BF9D0;
extern s16 D_8012A120[];
extern s16 D_8012A140[];
extern u8 D_80129DD0[];
extern u8 D_80129DDC[];
s32 f_SpawnRewardInPlaceOfPickup();
/* A prize comes out: choose which one, move the camera to it, shake for six turns, go back. */
void f_WashingMachineWash(u8 *a) {
    u8 *e = g_CameraState_u8Array;
    u8 *g;
    u8 *g2;
    u8 *o;
    s16 k;
    s32 m;
    s32 s;
    s16 x;
    u16 mm;
    s32 jj;
    HalfPair v[3];

    switch (a[6]) {
    case 0: /* The first time it is always the same one. */
        g = (u8 *)&g_GameState;
        if (!(g[0x18E] & 0x80)) {
            f_SpawnRewardInPlaceOfPickup(a, 0);
            S16_AT(a, 0x60) = -1;
            g[0x18E] = 2;
            S16_AT(a, 0x42) = 6;
            e[0x76] = 1;
            a[6] = 2;
            break;
        }
        /* the ones already decided */
        if (S16_AT(a, 0x60) == 0x80) {
            if (g[0x19F] & 1) {
                g[0x19F] &= 0xFE;
                S16_AT(a, 0x60) = 0x81;
            } else {
                g[0x19F] &= 0xFD;
                S16_AT(a, 0x60) = 0x82;
            }
            f_SpawnRewardInPlaceOfPickup(a, 2);
        } else if (S16_AT(a, 0x60) == 0x92) {
            S16_AT(a, 0x60) = 0x93;
            f_SpawnRewardInPlaceOfPickup(a, 2);
        } else {
            /* the second important prize, once in a game: by chance at first, sure the next time */
            if (g[0x1A6] == 0) {
                k = rand() & 1;
                g[0x1A6]++;
            } else {
                k = g[0x1A6] == 1;
            }
            if (k != 0) {
                g2 = (u8 *)&g_GameState;
                g2[0x1A6] |= 2;
                S16_AT(a, 0x60) = 0x4A;
                f_SpawnRewardInPlaceOfPickup(a, 2);
            } else {
                /* the ordinary ones, by a table of 16 */
                k = rand() & 0xF;
                x = D_8012A120[k];
                /* Not one he has never had. */
                if ((x == 0x60 || x == 0x5C) && g_GameState.itemCounts[x] == 0) {
                    do {
                        do {
                            S16_AT(a, 0x60) = x;
                        } while (0);
                    } while (0);
                } else {
                    mm = D_800BF9D0;
                    jj = k;
                    /* The rare ones are limited: two bits each in D_800BF9D0. */
                    if (jj >= 4) {
                        s = D_8012A140[jj - 4];
                        if (((mm >> s) & 3) > 0) {
                            D_800BF9D0 = mm - (1 << s);
                        } else {
                            k = 0;
                        }
                    }
                    S16_AT(a, 0x60) = D_8012A120[k];
                }
                if (k < 0xC) {
                    m = 1;
                    S16_AT(a, 0x62) = m;
                    S16_AT(a, 0x60) |= 0x80;
                    f_SpawnRewardInPlaceOfPickup(a, m);
                } else {
                    f_SpawnRewardInPlaceOfPickup(a, 2);
                }
            }
        }
        S16_AT(a, 0x42) = 6;
        f_StartCameraTransformInterpolation(e, D_80129DD0, 0x1E);
        a[6]++;
        break;
    case 1:
        if (f_UpdateCameraTransformInterpolation(e) != 0) {
            e[0x76] = 1;
            a[6]++;
        }
        break;
    case 2: /* dust on one side or the other */
        if (!(g_FrameCounter & 7)) {
            f_PlaySoundEffect(0x85, 0, 0);
            if (rand() & 1) {
                v[0].hi = U16_AT(a, 0x2E) + 0xB4;
            } else {
                v[0].hi = U16_AT(a, 0x2E) - 0xB4;
            }
            v[2].hi = U16_AT(a, 0x36);
            v[1].hi = U16_AT(a, 0x32) - 0x32;
            o = f_SpawnTransientEffectAtFixedPosition(8, v, 0);
            if (o != NULL) {
                o[0x28] |= 0x80;
            }
        }
        /* the end */
        if (f_AdvanceActorSkeletalAnimation(a) == 1 && --S16_AT(a, 0x42) == 0) {
            e[0x76] = 0;
            if (!(D_800BF9FE & 0x80)) {
                a[5] = 2;
                a[6] = 0;
            } else {
                f_StartCameraTransformInterpolation(e, D_80129DDC, 0x1E);
                a[6]++;
            }
        }
        break;
    case 3:
        if (f_UpdateCameraTransformInterpolation(e) != 0) {
            a[5] = 2;
            a[6] = 0;
        }
        break;
    }
}

s32 f_ChooseCookedItem(Actor *a);
s32 f_TurnMachineCover(Actor *a, s32 b);
s32 f_PutItemInMachine(Actor *a);
void f_CookingMachineTakeItem(Actor *actor) {
    s32 s = actor->step;
    s32 one = 1;

    switch (s) {
    case 0:
        if ((actor->unk14)[0x2B] == 2) {
            actor->timer = one;
            actor->step++;
        }
        break;
    case 1:
        if ((s16)f_TurnMachineCover(actor, 0) != 0) {
            if (actor->timer != 0) {
                actor->step++;
            } else {
                actor->subState = 2;
                actor->step = 0;
            }
        }
        break;
    case 2:
        if (actor->hitAngle == one && g_ItemUseState == one && f_ChooseCookedItem(actor) != 0 && (s16)f_PutItemInMachine(actor) != 0) {
            actor->flags = 2;
            actor->subState = one;
            actor->step = 0;
            actor->behaviour = one;
        }
        break;
    case 3:
        if ((s16)f_TurnMachineCover(actor, 1) != 0) {
            if (actor->timer != 0) {
                actor->subState = 3;
            } else {
                (actor->unk14)[0x2B] = 0;
                actor->flags = one;
            }
            actor->step = 0;
        }
        break;
    }
}

typedef struct { s16 pad0; s16 x; s16 pad4; s16 y; s16 pad8; s16 z; } V91B0;
extern u8 D_80129DE8[];
extern u8 D_80129DF4[];
extern u8 g_EventTheFuelThatBurnsWell;
s32 f_SpawnRewardInPlaceOfPickup();
void f_CookingMachineCook(u8 *a)
{
    u8 *cam = g_CameraState_u8Array;
    u8 *e;
    s32 s;
    V91B0 v;

    switch (s = a[6]) {
    case 0:
        f_SpawnRewardInPlaceOfPickup(a, 2);
        S16_AT(a, 0x42) = 6;
        f_StartCameraTransformInterpolation(cam, D_80129DF4, 0x1E);
        a[6]++;
        break;
    case 1:
        if (f_UpdateCameraTransformInterpolation(cam) != 0) {
            cam[0x76] = 1;
            v.x = S16_AT(a, 0x2E);
            v.y = S16_AT(a, 0x32) - 0xB4;
            v.z = S16_AT(a, 0x36) - 0xC8;
            e = f_SpawnTransientEffectAtFixedPosition(0x301, &v, -0x28);
            if (e != NULL) {
                *(u8 **)(a + 0x10) = e;
                e[0x28] |= 0x80;
                e[0x2B] = g_EventTheFuelThatBurnsWell >> 7;
            }
            a[6]++;
        }
        break;
    case 2:
        if (!(g_FrameCounter & 7)) {
            f_PlaySoundEffect(0x86, 0, 0);
        }
        if (f_AdvanceActorSkeletalAnimation(a) == 1) {
            if (--S16_AT(a, 0x42) == 0) {
                f_PlaySoundEffect(0x2A, 0x11, 0);
                cam[0x76] = 0;
                f_StartCameraTransformInterpolation(cam, D_80129DE8, 0x1E);
                {
                    u8 *f = *(u8 **)(a + 0x10);
                    if (f != NULL) {
                        f[4] = s;
                    }
                }
                a[6]++;
            }
        }
        break;
    case 3:
        if (f_UpdateCameraTransformInterpolation(cam) != 0) {
            a[5] = 0;
            a[6] = 1;
        }
        break;
    }
}

s32 f_TurnMachineCover(Actor *a, s32 b);
s32 f_PutItemInMachine(Actor *a);
void f_AlloyMachineTakeItem(Actor *actor) {
    s32 s = actor->step;
    s32 one = 1;

    switch (s) {
    case 0:
        if ((actor->unk14)[0x2B] == 2) {
            actor->timer = one;
            actor->step++;
        }
        break;
    case 1:
        if ((s16)f_TurnMachineCover(actor, 0) != 0) {
            if (actor->timer != 0) {
                actor->step++;
            } else {
                actor->subState = 2;
                actor->step = 0;
            }
        }
        break;
    case 2:
        if (actor->hitAngle == one && g_SceneState_u8Array[2] == one && (g_SceneState_u8Array[3] == 0x83 || g_SceneState_u8Array[3] == 0x84) && (s16)f_PutItemInMachine(actor) != 0) {
            actor->flags = 2;
            actor->subState = one;
            actor->step = 0;
            actor->behaviour = 2;
        }
        break;
    case 3:
        if ((s16)f_TurnMachineCover(actor, 1) != 0) {
            if (actor->timer != 0) {
                actor->subState = 3;
            } else {
                actor->flags = one;
                (actor->unk14)[0x2B] = 0;
            }
            actor->step = 0;
        }
        break;
    }
}

extern u8 D_80129E00[];
extern u8 D_80129E0C[];
s32 f_SpawnRewardInPlaceOfPickup();
void f_AlloyMachineMix(u8 *a)
{
    u8 *cam = g_CameraState_u8Array;
    u8 *e;

    switch (a[6]) {
    case 0:
        S16_AT(a, 0x60) = 0x48;
        f_SpawnRewardInPlaceOfPickup(a, 2);
        S16_AT(a, 0x42) = 6;
        f_StartCameraTransformInterpolation(cam, D_80129E0C, 0x1E);
        a[6]++;
        break;
    case 1:
        if (f_UpdateCameraTransformInterpolation(cam) != 0) {
            cam[0x76] = 1;
            a[6]++;
        }
        break;
    case 2:
        if (!(g_FrameCounter & 7)) {
            f_PlaySoundEffect(0x87, 0, 0);
            e = f_SpawnTransientEffectAtFixedPosition(0x302, a + 0x2C, -0x28);
            if (e != NULL) {
                e[0x28] |= 0x80;
            }
        }
        if (f_AdvanceActorSkeletalAnimation(a) == 1) {
            if (--S16_AT(a, 0x42) == 0) {
                cam[0x76] = 0;
                f_StartCameraTransformInterpolation(cam, D_80129E00, 0x1E);
                a[6]++;
            }
        }
        break;
    case 3:
        if (f_UpdateCameraTransformInterpolation(cam) != 0) {
            a[5] = 0;
            a[6] = 1;
        }
        break;
    }
}

extern u8 *g_SpawnedPickup_u8Ptr;
/* Carries the spawned pickup to (x, z). Returns 1 on arrival. */
s32 f_MovePickupToPoint(Actor *actor, s16 x, s16 z)
{
    u8 *p = g_SpawnedPickup_u8Ptr;
    s16 dx;
    s16 dz;
    s32 ang;

    switch (actor->step) {
    case 0:
        actor->speed = 0;
        dx = x - U16_AT(p, 0x2E);
        dz = z - U16_AT(p, 0x36);
        actor->timer2 = SquareRoot0(dx * dx + dz * dz);
        ang = -ratan2(dz, dx) & 0xFFF;
        actor->velX = rcos(ang) >> 4;
        actor->velZ = -rsin(ang) >> 4;
        actor->step++;
        break;
    case 1:
        actor->speed += 0x80;
        if (actor->speed >= 0x800) {
            actor->speed = 0x800;
            actor->step++;
        }
    case 2:
        if (!(g_FrameCounter & 7)) {
            f_PlaySoundEffect(0x84, 0, 0);
        }
        S32_AT(p, 0x2C) += actor->speed * actor->velX;
        S32_AT(p, 0x34) += actor->speed * actor->velZ;
        actor->timer2 -= actor->speed >> 8;
        if (actor->timer2 <= 0) {
            S16_AT(p, 0x2E) = x;
            S16_AT(p, 0x36) = z;
            actor->speed = 0;
            actor->step = 0;
            return 1;
        }
        return 0;
    }
    return 0;
}

void f_UpdateMainMachine(Actor *arg0);
void f_UpdateMainMachineEffects(u8 *a);
void f_UpdateWashingMachine(Actor *a);
void f_UpdateCookingMachine(Actor *a);
void f_UpdateAlloyMachine(Actor *a);
void f_UpdateMachineRoomActor(Actor *actor) {
    switch (actor->state) {
    case 0:
        f_InitializeMachineRoomActor(actor);
        break;
    case 1:
        actor->active = 1;
        f_QueueClass4ActorForRender(actor);
        switch (actor->subtype) {
        case 0:
            f_UpdateMainMachine(actor);
            break;
        case 1:
            f_UpdateMainMachineEffects(actor);
            break;
        case 2:
            f_UpdateWashingMachine(actor);
            break;
        case 3:
            f_UpdateCookingMachine(actor);
            break;
        case 4:
            f_UpdateAlloyMachine(actor);
            break;
        }
        f_UpdateActorScaledOffsetModelTransforms(actor);
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

void f_UpdateMainMachine(Actor *actor) {
    u8 temp_v1;

    temp_v1 = actor->subState;
    switch (temp_v1) {                              /* irregular */
    case 0:
        if (g_EventRemoveAllTheCappers == 0xFF) {
            actor->subState = 1U;
            return;
        }
        return;
    case 1:
        f_AdvanceActorSkeletalAnimation();
        break;
    }
}

void f_UpdateMachineMaterialActor();
void f_UpdateMainMachineEffects(u8 *a) {
    Actor *e;

    switch (a[5]) {
    case 0:
        if (g_EventRemoveAllTheCappers == 0xFF) {
            a[5] = 1;
            S16_AT(a, 0x40) = 0;
            S16_AT(a, 0x42) = 0x1E;
        }
        break;
    case 1:
        S16_AT(a, 0x40) = (U16_AT(a, 0x40) + 1) & 7;
        f_ScrollConveyorTexture(0x20);
        if (--S16_AT(a, 0x42) == 0) {
            e = f_AllocateActor(a, 0, 2, 0x20);
            if (e != NULL) {
                e->subtype = 2;
                e->flags = 1;
                e->callback = f_UpdateMachineMaterialActor;
                e->poolFlags |= 0x80;
            }
            S16_AT(a, 0x42) = (u8)rand() + 0x1E;
        }
        break;
    }
}

void f_UpdateWashingMachine(Actor *actor) {
    switch (actor->subState) {
    case 0:
        f_WashingMachineTakeItem(actor);
        break;
    case 1:
        if ((s16)f_WaitForMachineMessage(actor)) {
            if (actor->timer != 0) {
                actor->subState = 2;
                actor->step = 0;
            } else {
                actor->subState = 0;
                D_800BF9FE = 0;
            }
        }
        break;
    case 2:
        f_UpdateWashingMachineState2((s32)actor);
        break;
    case 3:
        f_WashingMachineWash(actor);
        break;
    }
    actor->hitAngle = 0;
}

void f_UpdateCookingMachine(Actor *actor) {
    switch (actor->subState) {
    case 0:
        f_CookingMachineTakeItem(actor);
        break;
    case 1:
        if ((s16)f_WaitForMachineMessage(actor)) {
            if (actor->timer != 0) {
                actor->subState = 2;
                actor->step = 0;
            } else {
                actor->subState = 0;
                actor->step = 3;
            }
        }
        break;
    case 2:
        f_UpdateCookingMachineState2(actor);
        break;
    case 3:
        f_CookingMachineCook(actor);
        break;
    }
    actor->hitAngle = 0;
}

void f_UpdateAlloyMachine(Actor *actor) {
    switch (actor->subState) {
    case 0:
        f_AlloyMachineTakeItem(actor);
        break;
    case 1:
        if ((s16)f_WaitForMachineMessage(actor)) {
            if (actor->timer != 0) {
                actor->subState = 2;
                actor->step = 0;
            } else {
                actor->flags = 1;
                actor->subState = 0;
                actor->step = 2;
                actor->timer = 1;
            }
        }
        break;
    case 2:
        f_UpdateAlloyMachineState2(actor);
        break;
    case 3:
        f_AlloyMachineMix(actor);
        break;
    }
    actor->hitAngle = 0;
}

s32 f_TurnMachineCover(Actor *actor, s32 b) {
    if (b == 0) {
        S16_AT(actor->parts[1], 8) += 0x80;
        if (S16_AT(actor->parts[1], 8) >= 0x400) {
            S16_AT(actor->parts[1], 8) = 0x400;
            actor->unk47 = 1;
            return 1;
        }
    } else {
        S16_AT(actor->parts[1], 8) -= 0x80;
        if (S16_AT(actor->parts[1], 8) <= 0) {
            S16_AT(actor->parts[1], 8) = 0;
            actor->unk47 = 0;
            return 1;
        }
    }
    return 0;
}

extern u8 D_80129E18[];
s32 f_PutItemInMachine(Actor *actor) {
    u8 *g = g_SceneState_u8Array;
    Actor *p;

    p = f_SpawnAreaLinkedItemPickupActor(actor, g[3]);
    PTR_AT(g, 0x3C) = p;
    if (p != NULL) {
        p->behaviour = 0;
        f_InitializeActorScript(actor, D_80139F38, D_80129E18);
        actor->scriptStatus = 1;
        f_BeginScriptedInteractionAudio(1, 1);
        return 1;
    }
    return 0;
}

u8 *f_SpawnCharlesActor(Actor *arg0, s8 arg1);
/* Puts a new reward actor of kind k where the spawned pickup is. */
s32 f_SpawnRewardInPlaceOfPickup(Actor *actor, s32 k, Actor *other) {
    u8 *t = g_SpawnedPickup_u8Ptr;
    u8 *g;

    switch (k) {
    case 0:
        other = f_SpawnCharlesActor(actor, 0);
        break;
    case 1:
        other = f_SpawnLinkedRewardPickupActor(actor, actor->unk60);
        break;
    case 2:
        other = f_SpawnAreaLinkedItemPickupActor(actor, actor->unk60);
        break;
    }
    if (other != NULL) {
        g = g_SceneState_u8Array;
        actor->timer = 0;
        PTR_AT(g, 0x3C)[4] = 2;
        PTR_AT(g, 0x3C) = other;
        other->x = U16_AT(t, 0x2E);
        other->y = U16_AT(t, 0x32);
        other->z = U16_AT(t, 0x36);
        if (k != 0) {
            other->subState = 1;
            other->unk60 = 0;
            other->contactSide |= 1;
        }
        return 1;
    }
    return 0;
}

extern void *D_80129FB8[];
s32 f_WaitForMachineMessage(Actor *actor) {
    f_RunActorScriptInterpreter(actor);
    if (actor->scriptFlags != 0xFF) {
        return 0;
    }
    switch (actor->step) {
    case 0:
        f_LoadActorScript(actor, D_80129FB8[actor->behaviour]);
        actor->scriptStatus = 1;
        actor->step++;
        break;
    case 1:
        return 1;
    }
    return 0;
}

/* Script-table predicate returning the accepted response code for class-2 items 0x81 or 0x82: Low-Purity
 * Lightmite and Low-Purity Hardonium. */
s32 f_ClassifyLowPurityOreInteractionItem(u8 *a) {
    if (a[3] == 2 && S16_AT(a, 0x62) == 0) {
        if ((u16)(U16_AT(a, 0x60) - 0x81) < 2) {
            return 3;
        }
        return 2;
    }
    return 2;
}

extern u8 D_800BF9EB;
/* Script-table predicate returning the accepted response code for class-2 item 0x4A, Clay. */
s32 f_ClassifyClayInteractionItem(u8 *a) {
    if (a[3] == 2 && S16_AT(a, 0x62) == 0) {
        if (S16_AT(a, 0x60) == 0x4A) {
            return 3;
        }
        return 2;
    }
    return 2;
}

/* Script-table predicate returning the accepted response code for class-2 item 0x93, Miner's Ring. */
s32 f_ClassifyMinersRingInteractionItem(u8 *a) {
    if (a[3] == 2 && S16_AT(a, 0x62) == 0) {
        if (S16_AT(a, 0x60) == 0x93) {
            return 3;
        }
        return 2;
    }
    return 2;
}

/* Script-table predicate returning the accepted response code for class-3 item 0x7B, Big Steak. */
s32 f_ClassifyBigSteakInteractionItem(u8 *a) {
    if (a[3] != 3) {
        return 2;
    }
    if (S16_AT(a, 0x60) == 0x7B) {
        return 3;
    }
    return 2;
}

void f_WashingMachineTakeItem(Actor *actor) {
    u8 *g = (u8 *)&g_GameState;
    u8 *t;

    if (g[0x18E] == 1) {
        actor->subState = 2;
        actor->step = 0;
        actor->timer = 1;
        return;
    }
    if (actor->hitAngle == 1) {
        t = g_SceneState_u8Array;
        if (t[2] == 1 && (t[3] == 0x7F || t[3] == 0x80 || t[3] == 0x92) && (s16)f_PutItemInMachine(actor) != 0) {
            s32 k = t[3];
            actor->unk62 = 0;
            actor->timer = 1;
            actor->unk60 = k;
            g[0x18E] = 0x81;
            actor->subState = 1;
            actor->step = 0;
            actor->behaviour = 0;
        }
    }
}

void f_UpdateCookingMachineState2(Actor *actor) {
    if (actor->timer != 0) {
        if ((s16)f_MovePickupToPoint(actor, actor->x, actor->z) != 0) {
            actor->subState = 0;
            actor->step = 3;
        }
    } else if ((s16)f_MovePickupToPoint(actor, actor->x, (s16)(actor->z - 0x1C2)) != 0) {
        actor->subState = 1;
        actor->step = 0;
        actor->behaviour = 5;
    }
}

extern u8 g_ItemInUse_u8;
s32 f_ChooseCookedItem(Actor *actor) {
    switch (g_ItemInUse_u8) {
    case 0x85:
        actor->unk60 = 0x49;
        break;
    case 0x79:
    case 0x7A:
        if (g_EventTheFuelThatBurnsWell == 0xFF) {
            actor->unk60 = 0x7B;
        } else {
            actor->unk60 = 0x7A;
        }
        break;
    case 0x81:
        if (g_EventTheFuelThatBurnsWell == 0xFF) {
            actor->unk60 = 0x83;
        } else {
            actor->unk60 = g_ItemInUse_u8;
        }
        break;
    case 0x82:
        if (g_EventTheFuelThatBurnsWell == 0xFF) {
            actor->unk60 = 0x84;
        } else {
            actor->unk60 = g_ItemInUse_u8;
        }
        break;
    default:
        return 0;
    }
    return 1;
}

void f_UpdateAlloyMachineState2(Actor *actor) {
    GameState *g;

    if (actor->timer != 0) {
        if ((s16)f_MovePickupToPoint(actor, actor->x, actor->z) != 0) {
            g = &g_GameState;
            if (g->pad1[0x19A] == 0) {
                g->pad1[0x19A]++;
                actor->subState = 1;
                actor->timer = 0;
                actor->step = 0;
                actor->behaviour = 5;
            } else {
                actor->subState = 0;
                actor->step = 3;
            }
        }
    } else if ((s16)f_MovePickupToPoint(actor, actor->x, (s16)(actor->z - 0x1C2)) != 0) {
        g_GameState.pad1[0x19A]++;
        actor->subState = 0;
        actor->step = 3;
    }
}

extern u16 D_8012A158[];
extern u8 D_800BFA04;
static inline void cam_inl(Actor *actor) {
    HalfPair v[3];

    f_SetCameraFocusPosition(POS(actor));
    v[0].hi = D_8012A158[0];
    v[1].hi = D_8012A158[1];
    v[2].hi = D_8012A158[2];
    f_ApproachFixedPosition3D(g_Camera, v, 0);
}
/* Runs the Clay Pot and Spatula prop motion, camera, vibration, effects, and progress transitions. Its final
 * phase starts event API ID 0x49, Let's Make a Pot!.\n\nEvent ownership atlas: starts 0x49 Let's Make a Pot!. */
void f_UpdateLetsMakeAPotSequence(u8 *a) {
    u8 *g;
    s16 x;

    if (f_TestAndQueueActorForRender(a) != 0) {
        switch (a[5]) {
        case 0:
            /* Touched: the pot starts to shake. */
            if (a[0x2B] != 0) {
                /* the first time it only shakes */
                if (D_800BFA04 == 1) {
                    S16_AT(a, 0x60) = -0xE0;
                    S16_AT(a, 0x62) = 0xC0;
                    S16_AT(a, 0x40) = 0x32;
                } else {
                    f_SetCameraMode(8);
                    cam_inl(a);
                    S16_AT(a, 0x60) = -0x118;
                    S16_AT(a, 0x62) = 0xE0;
                    S16_AT(a, 0x40) = 0x28;
                }
                a[0] = 2;
                a[0x2B] = 0;
                a[5]++;
                f_PlaySoundEffect(0x89, 0, 0);
            }
            break;
        case 1: /* it swings on both axes, more and more */
            U16_AT(a, 0x58) += U16_AT(a, 0x4C);
            x = U16_AT(a, 0x54) + U16_AT(a, 0x48);
            U16_AT(a, 0x54) = x;
            if (__builtin_abs(x) >= 0x60) {
                S16_AT(a, 0x48) *= -1;
            }
            if (S16_AT(a, 0x58) <= S16_AT(a, 0x60) || S16_AT(a, 0x58) >= S16_AT(a, 0x62)) {
                S16_AT(a, 0x4C) *= -1;
            }
            U16_AT(a, 0x40)--;
            g = (u8 *)&g_GameState;
            if (g[0x194] == 2) {
                cam_inl(a);
            }
            /* The first time it stops here. */
            if (S16_AT(a, 0x40) <= 0) {
                if (g[0x194] == 1) {
                    a[0] = g[0x194];
                    U16_AT(a, 0x54) = 0;
                    U16_AT(a, 0x58) = 0;
                    f_EndScriptedInteractionAudio();
                    a[5] = 0;
                } else {
                    S16_AT(a, 0x4C) = S16_AT(a, 0x4C) * 2;
                    a[5]++;
                }
                g_GameState.pad1[0x193]++;
            }
            break;
        case 2: /* a wider swing */
            U16_AT(a, 0x58) += U16_AT(a, 0x4C);
            x = U16_AT(a, 0x54) + U16_AT(a, 0x48);
            U16_AT(a, 0x54) = x;
            if (__builtin_abs(x) >= 0x60) {
                S16_AT(a, 0x48) *= -1;
            }
            if (S16_AT(a, 0x58) >= 0xE0) {
                S16_AT(a, 0x4C) *= -1;
            }
            if (S16_AT(a, 0x58) < -0x117) {
                a[5]++;
            }
            cam_inl(a);
            break;
        case 3: /* it falls off */
            U16_AT(a, 0x58) += U16_AT(a, 0x4C);
            *(s32 *)(a + 0x30) += 0xFFFDA000;
            if (__builtin_abs(S16_AT(a, 0x54)) >= 0x80) {
                S16_AT(a, 0x48) *= -1;
            }
            if (S16_AT(a, 0x58) < -0x3FF) {
                a[5]++;
            }
            cam_inl(a);
            break;
        case 4: /* through the air */
            U16_AT(a, 0x58) += U16_AT(a, 0x4C);
            *(s32 *)(a + 0x2C) += 0xFFF60000;
            if (S16_AT(a, 0x58) < -0x7FF) {
                a[5]++;
            }
            cam_inl(a);
            break;
        case 5: /* It breaks on the ground. */
            U16_AT(a, 0x32) += 0x10;
            if (f_TestActorGroundContactAtCurrentPosition(a) != 0) {
                f_SpawnEffectTemplateInstances(*(s32 *)(*(u8 **)(a + 0xC0) + 0x40), a + 0x2C, 0x980, 0x15);
                f_PlaySoundEffect(0xC, 0, 0);
                f_StartControllerVibration(0, 0x81, 0, 4);
                f_PlaySoundEffect(0x8B, 0, 0);
                f_PlaySoundEffect(0x74, 0, 0);
                g_GameState.pad1[0x193]++;
                a[8] = 0;
                U16_AT(a, 0x40) = 5;
                a[5]++;
            }
            cam_inl(a);
            break;
        case 6: /* then the event starts */
            if (--S16_AT(a, 0x40) <= 0) {
                a[4] = 3;
                f_StartEvent(0x49);
            }
            cam_inl(a);
            break;
        }
        f_UpdateActorUnscaledModelTransforms(a);
    }
}

/* f_InitializeClayPotAndSpatulaPropActor, inlined */
static inline void inl_8011AB34(Actor *actor) {
    if (f_InitializeSinglePartActorModel(actor, 0xC, 0x34) == 0) {
        actor->renderMode |= 4;
        actor->parts[0][0x3F] = 0xEC;
        actor->flags = 1;
        actor->radius = 0x64;
        actor->width = 0xC8;
        actor->heightOffset = 0x3C;
        actor->height = 0x78;
        actor->velX = 0x18;
        actor->rotX = 0;
        actor->rotY = 0;
        actor->rotZ = 0;
        actor->hitAngle = 0;
        actor->velZ = 0x20;
    }
}
/* Initializes and updates the Coal-Mining Town clay-pot/spatula quest props, dispatching active modes into
 * the Let's Make a Pot sequence and rendering the passive variants. */
void f_UpdateClayPotAndSpatulaPropActor(Actor *actor) {
    switch (actor->state) {
    case 0:
        actor->state = 1;
        switch (actor->subtype) {
        case 0:
        case 3:
            inl_8011AB34(actor);
            break;
        case 1:
        case 2:
            if (f_InitializeSinglePartActorModel(actor, 0xC, 0x33) == 0) {
                actor->flags = 2;
                actor->rotX = 0;
                actor->rotY = 0;
                actor->rotZ = 0;
            }
            break;
        }
        break;
    case 1:
        switch (actor->subtype) {
        case 3:
            if (g_InsideWeaponlessInterior == 0) {
                actor->state = 3;
                break;
            }
        case 0:
            f_UpdateLetsMakeAPotSequence(actor);
            break;
        case 1:
            if (g_InsideWeaponlessInterior == 0) {
                actor->state = 3;
                break;
            }
        case 2:
            actor->active = 1;
            f_QueueClass4ActorForRender(actor);
            f_UpdateActorUnscaledModelTransforms(actor);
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

void f_UpdateClayPotAndSpatulaPropActor();
s32 f_SpawnClayPotAndSpatulaPropActor(u8 *a) {
    u8 t;
    Actor *p = f_AllocateActor(0, 129, 4, 36);

    if (p == NULL) {
        return 0;
    }
    p->x = 3540;
    p->y = -2090;
    p->z = 6050;
    t = a[0x5E];
    p->callback = f_UpdateClayPotAndSpatulaPropActor;
    p->subtype = t;
    return 1;
}

void f_InitializeClayPotAndSpatulaPropActor(Actor *actor) {
    if (f_InitializeSinglePartActorModel(actor, 0xC, 0x34) == 0) {
        actor->renderMode |= 4;
        actor->parts[0][0x3F] = 0xEC;
        actor->flags = 1;
        actor->radius = 0x64;
        actor->width = 0xC8;
        actor->heightOffset = 0x3C;
        actor->height = 0x78;
        actor->velX = 0x18;
        actor->rotX = 0;
        actor->rotY = 0;
        actor->rotZ = 0;
        actor->hitAngle = 0;
        actor->velZ = 0x20;
    }
}

/* Gives the actor its one-part model, turned by a fixed angle. */
void f_InitializeStaticModelActor2(Actor *actor) {
    if (f_InitializeSinglePartActorModel(actor, 0xC, 0x33) == 0) {
        actor->flags = 2;
        actor->rotX = 0;
        actor->rotY = 0;
        actor->rotZ = 0;
    }
}

void f_RenderClayPotSpatula(Actor *actor) {
    actor->active = 1;
    f_QueueClass4ActorForRender();
    f_UpdateActorUnscaledModelTransforms(actor);
}

typedef struct { u8 pad[0xC0]; u8 *parts[1]; } PartsOwner8011AC40;
#define AC40_I16(o) (*(s16 *)(a->pad + (o)))
#define AC40_W16(o) (*(u16 *)(a->pad + (o)))
#define AC40_S32(o) (*(s32 *)(a->pad + (o)))
void f_UpdateBlueMineCartState1(PartsOwner8011AC40 *a) {
    u8 *g = g_CameraState_u8Array;
    s32 one = 1;
    s32 i;

    switch (a->pad[5]) {
    case 0:
        if (D_800BFA03 == 5) {
            g[0x64] = 8;
            f_SetCameraFocusPosition(a->pad + 0x2C);
            AC40_I16(0x40) = 0x3C;
            AC40_I16(0x48) = 0x5000;
            a->pad[6] = 0;
            a->pad[5]++;
        }
        break;
    case 1:
        if (--AC40_I16(0x40) <= 0) {
            a->pad[5]++;
        }
        break;
    case 2:
        a->pad[1] = one;
        f_QueueClass4ActorForRender(a);
        switch (a->pad[6]) {
        case 0:
            AC40_S32(0x2C) -= AC40_I16(0x48) << 8;
            if (AC40_S32(0x2C) <= 0x2C000000) {
                D_800BFA03 = 7;
                AC40_I16(0x4A) = -0x2800;
                AC40_S32(0x2C) = 0x2C000000;
                AC40_I16(0x50) = 0x380;
                a->pad[6]++;
            }
            break;
        case 1:
            AC40_W16(0x58) = (AC40_W16(0x32) + 0xD3E) * 2;
        case 2:
        case 3:
            AC40_W16(0x4A) += AC40_W16(0x50);
            AC40_S32(0x30) += AC40_I16(0x4A) << 8;
            if (AC40_S32(0x30) >= (s32)0xF2C20000) {
                AC40_S32(0x30) = 0xF2C20000;
                AC40_I16(0x58) = 0;
                AC40_I16(0x4A) = -0x2800;
                AC40_I16(0x50) = (-(a->pad[6] << 2) + (a->pad[6] << 5)) << 7;
                if (++a->pad[6] >= 4) {
                    g[0x64] = 7;
                    D_800BFA03 = 6;
                    a->pad[6] = 0;
                    a->pad[5]++;
                }
            }
            break;
        }
        *(u16 *)(g + 0x3A) = AC40_W16(0x2E);
        for (i = 1; i < a->pad[8]; i++) {
            *(u16 *)(a->parts[i] + 0xC) -= AC40_I16(0x48) >> 3;
        }
        break;
    case 3:
        if (g_ScriptedInteractionMode == 0) {
            a->pad[3] = one;
            a->pad[5] = 0;
            a->pad[6] = 0;
        }
        a->pad[1] = one;
        f_QueueClass4ActorForRender(a);
        break;
    }
}

typedef struct { u8 pad[0xC0]; u8 *parts[2]; } PartsOwner8011AEF0;
typedef struct { s32 v[4]; } Tbl8011AEF0;
extern Tbl8011AEF0 D_801096DC;
#define EF0_I16(o) (*(s16 *)(a->pad + (o)))
#define EF0_W16(o) (*(u16 *)(a->pad + (o)))
#define EF0_S32(o) (*(s32 *)(a->pad + (o)))
void f_UpdateBlueMineCartState1_1(PartsOwner8011AEF0 *a) {
    Tomba *tomba = g_Tomba;
    Tbl8011AEF0 tbl;
    s32 d;
    s32 i;

    switch (a->pad[6]) {
    case 0:
        if (a->pad[0x70] == 0xFF) {
            f_SetTombaAnimation(tomba, 0x19, 4);
            tomba->subState = 0x21;
            tomba->step = 0;
            EF0_I16(0x4A) = -0x3200;
            EF0_I16(0x50) = 0x380;
            a->pad[6]++;
        }
        f_RunActorScriptInterpreter(a);
        break;
    case 1: {
        s32 k;
        tomba->x += 0xC;
        if (tomba->x >= 0x2BF2) {
            tomba->x = 0x2BF2;
        }
        EF0_W16(0x4A) += EF0_W16(0x50);
        POS_Y(tomba) += EF0_I16(0x4A) << 8;
        do {
            k = -0xD52;
        } while (0);
        if (EF0_I16(0x4A) >= 0 && tomba->y >= k - tomba->heightOffset) {
            tbl = D_801096DC;
            f_PlaySoundEffect(3, 0, 0);
            tomba->x = 0x2BF2;
            tomba->y = k - tomba->heightOffset;
            f_SetTombaAnimation(tomba, tbl.v[rand() & 3], 8);
            EF0_I16(0x48) = 0;
            EF0_I16(0x4E) = 0xC0;
            *(u16 *)(a->parts[1] + 0xC) &= 0xFFF;
            a->pad[6]++;
        }
        break;
    }
    case 2:
        if (EF0_I16(0x2E) >= 0x32C8) {
            g_GameplayPhase = 2;
            g_ScriptedInteractionMode = 2;
            g_SceneState_u8Array[7] = 2;
            g_SceneState_u8Array[0x31] = 1;
            *(s16 *)(g_SceneState_u8Array + 0x32) = 0x400;
            a->pad[6]++;
        }
    case 3:
        EF0_W16(0x48) += EF0_W16(0x4E);
        if (EF0_I16(0x48) >= 0x4000) {
            EF0_I16(0x48) = 0x4000;
        }
        EF0_S32(0x2C) += EF0_I16(0x48) << 8;
        d = (s16)EF0_W16(0x48) >> 6;
        if (d < 0x100) {
            d = 0x100;
        }
        for (i = 1; i < a->pad[8]; i++) {
            *(u16 *)(a->parts[i] + 0xC) += d;
        }
        if (*(s16 *)(a->parts[1] + 0xC) >= 0x1000) {
            *(u16 *)(a->parts[1] + 0xC) &= 0xFFF;
            f_PlaySoundEffect(0x89, 0, 0);
        }
        tomba->x = EF0_W16(0x2E);
        break;
    }
}

void f_UpdateBlueMineCartState1_2(Actor *actor)
{
    Tomba *tomba = g_Tomba;
    s32 i;
    s32 d;
    u8 *q;

    switch (actor->step) {
    case 0:
        tomba->flags = 2;
        tomba->x = 0x38A4;
        tomba->z = 0x2D82;
        tomba->rotY = 0x800;
        tomba->subState = 0x21;
        tomba->step = 0;
        tomba->y = -0xD52 - tomba->heightOffset;
        actor->timer = 0;
        actor->velX = 0;
        actor->unk4E = 0xC0;
        actor->step++;
        break;
    case 1:
        AS_U16(actor->velX) += AS_U16(actor->unk4E);
        if (actor->velX >= 0x4000) {
            actor->velX = 0x4000;
        }
        d = actor->velX >> 6;
        if (d < 0x100) {
            d = 0x100;
        }
        for (i = 1; i < actor->partFrame; i++) {
            *(u16 *)(*(u8 **)((u8 *)actor + i * 4 + 0xC0) + 0xC) -= d;
        }
        q = actor->parts[1];
        if (*(s16 *)(q + 0xC) < -0xFFF) {
            *(s16 *)(q + 0xC) = *(u16 *)(q + 0xC) & 0xFFF;
            f_PlaySoundEffect(0x89, 0, 0);
        }
        POS_X(actor) -= actor->velX << 8;
        if (actor->x <= 0x2C00) {
            f_SetTombaAnimation(tomba, 0x19, 4);
            actor->velX = -0x3800;
            actor->unk4E = 0x380;
            f_PlaySoundEffect(0x32, -6, 0x37);
            POS_X(actor) = 0x2C000000;
            actor->velY = -0x2800;
            actor->unk50 = 0x380;
            actor->step++;
        }
        tomba->x = actor->x;
        break;
    case 2:
        actor->rotZ = (AS_U16(actor->y) + 0xD3E) * 2;
    case 3:
        for (i = 1; i < actor->partFrame; i++) {
            *(u16 *)(*(u8 **)((u8 *)actor + i * 4 + 0xC0) + 0xC) += actor->velX >> 2;
        }
    case 4:
        AS_U16(actor->velY) += AS_U16(actor->unk50);
        POS_Y(actor) += actor->velY << 8;
        if (POS_Y(actor) >= (s32)0xF2C20000) {
            f_PlaySoundEffect(0x2F, -0xE, 0);
            actor->rotZ = 0;
            POS_Y(actor) = 0xF2C20000;
            actor->velY = -0x2800;
            actor->unk50 = (-(actor->step << 2) + (actor->step << 5)) << 7;
            actor->step++;
        }
    case 5:
        i = 0;
        AS_U16(tomba->x) -= 0x10;
        if (tomba->x < 0x29FF) {
            tomba->x = 0x29FE;
            i = 1;
        }
        AS_U16(actor->velX) += AS_U16(actor->unk4E);
        if (actor->velX >= 0x3000) {
            actor->velX = 0x3000;
        }
        POS_Y(tomba) += actor->velX << 8;
        if (tomba->y >= -0xC80 - tomba->heightOffset) {
            i++;
        }
        if (actor->step == 5 && i == 2) {
            f_PlaySoundEffect(3, 0, 0);
            f_SetTombaAnimation(tomba, 2, 4);
            tomba->x = 0x29FE;
            tomba->y = -0xC80 - tomba->heightOffset;
            actor->hitAngle = 0;
            tomba->flags = 3;
            g_AreaSection = 0;
            g_ScriptedInteractionMode = 0;
            actor->subState = 0;
        }
        break;
    }
}

typedef struct { s16 a, b, c, d, e; } PartInit10;
extern PartInit10 D_8012A160[];
extern u8 D_8012A194[];
void f_UpdateBlueMineCartActor(Actor *actor)
{
    s32 i;
    PartInit10 *t;
    s16 *p;
    s32 rs_k16 = 5;

    switch (actor->state) {
    case 0:
        actor->partFrame = rs_k16;
        if (g_FreeModelPartCount < 5) {
            actor->state = 3;
            break;
        }
        actor->partCount = 5;
        actor->renderMode = 0;
        actor->renderKind = 0;
        actor->state++;
        for (i = 0; i < actor->partFrame; i++) {
            p = f_AllocateActorModelPart();
            *(s16 **)((u8 *)actor + i * 4 + 0xC0) = p;
            p[3] = D_8012A160[i].a;
            p[0] = D_8012A160[i].b;
            p[1] = D_8012A160[i].c;
            p[2] = D_8012A160[i].d;
            p[4] = 0;
            p[5] = 0;
            p[6] = 0;
            f_SetActorPartModel(p, 0xC, D_8012A160[i].e);
        }
        actor->flags = 1;
        actor->radius = 0x12C;
        actor->width = 0x258;
        actor->heightOffset = 0xB4;
        actor->height = 0x168;
        actor->rotZ = 0;
        actor->rotY = 0;
        actor->rotX = 0;
        switch (actor->subtype) {
        case 0:
            actor->x = 0x38A4;
            actor->y = -0xD3E;
            actor->z = 0x2D82;
            break;
        case 1:
            if (g_AreaSection == 8) {
                actor->x = 0x38A4;
                actor->subState = 2;
            } else {
                actor->x = 0x2C00;
            }
            actor->y = -0xD3E;
            actor->z = 0x2D82;
            break;
        }
        break;
    case 1:
        switch (actor->subtype) {
        case 0:
            f_UpdateBlueMineCartState1(actor);
            break;
        case 1:
            switch (actor->subState) {
            case 0:
                if (f_TestAndQueueActorForRender(actor) != 0 && actor->hitAngle != 0) {
                    actor->hitAngle = 0;
                    g_Tomba[0] = 2;
                    f_InitializeActorScript(actor, 0, D_8012A194);
                    actor->scriptStatus = 2;
                    actor->step = 0;
                    actor->subState++;
                }
                break;
            case 1:
                actor->active = 1;
                f_QueueClass4ActorForRender(actor);
                f_UpdateBlueMineCartState1_1(actor);
                break;
            case 2:
                actor->active = 1;
                f_QueueClass4ActorForRender(actor);
                f_UpdateBlueMineCartState1_2(actor);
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

void f_UpdateBlueMineCartActor();
void f_SpawnBlueMineCartActor(Actor *actor, s8 arg1) {
    void *temp_v0;

    temp_v0 = f_AllocateActorRecordByType(3, 4, 0);
    S8_AT(temp_v0, 2) = 0x25;
    S8_AT(temp_v0, 3) = arg1;
    M2C_FIELD(temp_v0, M2C_UNK **, 0x1C) = (M2C_UNK *)f_UpdateBlueMineCartActor;
    S32_AT(temp_v0, 0x10) = actor;
}

extern u8 D_800A3CD0[];
extern u8 D_8012A1C8[];
static inline void inl_init(Actor *actor)
{
    if (f_InitializeSinglePartActorModel(actor, 0xC, 0x3A) == 0) {
        actor->radius = 0x3C;
        actor->width = 0x78;
        actor->heightOffset = 0x64;
        actor->flags = 1;
        actor->height = 0xC8;
        actor->hitAngle = 0;
        actor->rotZ = 0;
        actor->rotY = 0;
        actor->rotX = 0;
        actor->state++;
        f_UpdateActorUnscaledModelTransforms(actor);
    }
}
static inline void inl_talk(Actor *actor)
{
    Actor *b = actor;
    actor->active = 1;
    f_QueueClass4ActorForRender(actor);
    if (actor->scriptStatus == 0xFF) {
        if (actor->step == 0) {
            f_LoadActorScript(actor, D_8012A1C8);
            actor->scriptStatus = 2;
            actor->step++;
        } else {
            actor->hitAngle = 0;
            actor->subState = 0;
        }
    }
    f_RunActorScriptInterpreter(b);
}
void f_UpdateTalkSpotUntilQuestStep3(Actor *actor)
{
    switch (actor->state) {
    case 0:
        inl_init(actor);
        break;
    case 1:
        if (D_800BFA03 >= 3) {
            actor->state = 3;
            break;
        }
        switch (actor->subState) {
        case 0:
            if (f_TestAndQueueActorForRender(actor) != 0 && actor->hitAngle != 0) {
                f_InitializeActorScript(actor, 0, D_800A3CD0);
                actor->scriptStatus = 2;
                actor->step = 0;
                actor->subState++;
            }
            break;
        case 1:
            inl_talk(actor);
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

extern u8 D_800BFA02;
extern s16 D_8012A208_s16Array[];
/* Waits for the Tabby House cutscene gate and a timer, then animates the linked actor's Y position and
 * rotation until it returns to its variant-specific baseline; randomizes the next wait and plays sound 0x0E.
 * Only called by the linked actor's progress handler. */
void f_UpdateGranLinkedActorBounceMotion(u8 *a) {
    s16 *t;
    s32 lim;

    switch (a[5]) {
    case 0:
        if (D_800BFA02 & 1) {
            break;
        }
        if (--S16_AT(a, 0x40) > 0) {
            break;
        }
        S16_AT(a, 0x4A) = -0x1200;
        S16_AT(a, 0x52) = 0x100 - (rand() & 0x1FF);
        S16_AT(a, 0x58) = rand() & 0xFF;
        a[5]++;
        break;
    case 1:
        S16_AT(a, 0x4A) += 0x380;
        S16_AT(a, 0x56) += S16_AT(a, 0x52);
        t = &D_8012A208_s16Array[a[3] * 3];
        lim = t[1];
        S32_AT(a, 0x30) += S16_AT(a, 0x4A) << 8;
        if (S32_AT(a, 0x30) >= lim << 16) {
            S16_AT(a, 0x32) = t[1];
            S16_AT(a, 0x58) = 0;
            S16_AT(a, 0x40) = rand() & 0x7F;
            f_PlaySoundEffect(0xE, -5, -0x19);
            a[5]--;
        }
        break;
    }
}

extern u8 D_800BF9FA;
/* Selects motion by linked-actor variant and GranProgress2. At progress 2 or 4 it follows model parts of the
 * linked Gran actor; variant 1 at progress 5 moves to a fixed position, then sets GranProgress2 to 6 and
 * Washed Mud Clumps and Freeing Charles to 1. Other applicable stages invoke the bounce helper. */
void f_UpdateGranLinkedActorByQuestProgress(Actor *actor)
{
    u8 *p;
    u8 *h;

    switch (actor->subtype) {
    case 0:
        switch (D_800BF9FA) {
        case 1:
            f_UpdateGranLinkedActorBounceMotion(actor);
            break;
        case 2:
            p = actor->linked;
            actor->rotZ = 0;
            goto pos;
        case 3:
            actor->state = D_800BF9FA;
            break;
        }
        break;
    case 1:
        h = (u8 *)&g_GameState;
        switch (h[0x18A]) {
        case 3:
            f_UpdateGranLinkedActorBounceMotion(actor);
            break;
        case 4:
            p = actor->linked;
            actor->rotY = 0xA00;
            actor->rotZ = 0;
        pos:
            actor->x = (S32_AT(*(u8 **)(p + 0xD0), 0x2C) + S32_AT(*(u8 **)(p + 0xDC), 0x2C)) / 2;
            actor->x += (rcos(S16_AT(p, 0x56)) << 6) >> 12;
            actor->z = (S32_AT(*(u8 **)(p + 0xD0), 0x34) + S32_AT(*(u8 **)(p + 0xDC), 0x34)) / 2;
            actor->z -= (rsin(S16_AT(p, 0x56)) << 6) >> 12;
            actor->y = (S32_AT(*(u8 **)(p + 0xD0), 0x30) + S32_AT(*(u8 **)(p + 0xDC), 0x30)) / 2 + 0x60;
            break;
        case 5:
            switch (actor->subState) {
            case 0:
                actor->x = 0x2788;
                actor->y = -0x729;
                actor->z = 0x216D;
                actor->subState++;
                break;
            case 1:
                actor->rotZ += 0xA0;
                if (actor->rotZ >= 0x400) {
                    actor->rotZ = 0x400;
                    g_SpawnedPickup_u8Ptr = actor;
                    h[0x18E] = 1;
                    h[0x18A] = 6;
                }
                break;
            }
            break;
        }
        break;
    }
}

extern u16 D_8012A208[];
/* Initializes a single-part actor model, takes a variant-dependent position from the A02 table at 8012A208,
 * updates it through the Gran-progress handler while the interior is active, and destroys it after
 * retirement. */
void f_UpdateGranLinkedActorLifecycle(Actor *actor) {
    s32 one = 1;
    u16 *p;
    u16 k;

    switch (actor->state) {
    case 0:
        if (f_InitializeSinglePartActorModel(actor, 0xC, 0x37) == 0) {
            actor->flags = one;
            actor->radius = 0x64;
            actor->width = 0xC8;
            actor->height = 0xC8;
            actor->heightOffset = 0x64;
            actor->hitAngle = 0;
            p = &D_8012A208[actor->subtype * 3];
            actor->x = *p++;
            actor->y = *p++;
            k = *p;
            actor->rotZ = 0;
            actor->rotY = 0;
            actor->rotX = 0;
            actor->timer = 0;
            actor->state++;
            actor->z = k;
        }
        break;
    case 1:
        if (g_InsideWeaponlessInterior == 0) {
            actor->state = 3;
            break;
        }
        f_UpdateGranLinkedActorByQuestProgress(actor);
        if (f_TestAndQueueActorForRender(actor)) {
            f_UpdateActorUnscaledModelTransforms(actor);
        }
        break;
    case 2:
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

void f_UpdateGranLinkedActorLifecycle();
/* Allocates a class 1/subclass 4 actor, sets callback 8011BE48, links it to Gran, and stores the requested
 * variant. Gran mode 1 spawns variant 0 and mode 2 spawns variant 1. */
u8 *f_SpawnGranLinkedActor(Actor *actor, s32 b) {
    u8 *p = f_AllocateActorRecordByType(1, 4, 0);

    if (p != NULL) {
        VOIDP_AT(p, 0x1C) = f_UpdateGranLinkedActorLifecycle;
        p[2] = 0x28;
        p[3] = b;
        PTR_AT(p, 0x10) = actor;
        p[0x28] |= 0x80;
        return p;
    }
    return NULL;
}

void f_PlaceActorBetweenGranHands(void *arg0, void *arg1, s16 arg2, s32 arg3) {
    S16_AT(arg0, 0x58) = 0;
    U16_AT(arg0, 0x2E) = (u16) ((s32) (S32_AT(VOIDP_AT(arg1, 0xD0), 0x2C) + S32_AT(VOIDP_AT(arg1, 0xDC), 0x2C)) / 2);
    U16_AT(arg0, 0x2E) = (u16) (U16_AT(arg0, 0x2E) + ((s32) (rcos(S16_AT(arg1, 0x56)) * arg2) >> 0xC));
    U16_AT(arg0, 0x36) = (u16) ((s32) (S32_AT(VOIDP_AT(arg1, 0xD0), 0x34) + S32_AT(VOIDP_AT(arg1, 0xDC), 0x34)) / 2);
    U16_AT(arg0, 0x36) = (u16) (U16_AT(arg0, 0x36) - ((s32) (rsin(S16_AT(arg1, 0x56)) * arg2) >> 0xC));
    S16_AT(arg0, 0x32) = (s16) (arg3 + ((s32) (S32_AT(VOIDP_AT(arg1, 0xD0), 0x30) + S32_AT(VOIDP_AT(arg1, 0xDC), 0x30)) / 2));
}

/* Lifecycle for item 0x79, Big Piece of Meat, in interior 3. Collection starts event API ID 0x4F, Cooking
 * with Tomba!, then grants the normal non-gem reward.\n\nEvent ownership atlas: starts 0x4F Cooking with
 * Tomba!. */
void f_UpdateBigPieceOfMeatPickup(Actor *actor)
{
    u8 *g;

    switch (actor->state) {
    case 0:
        S16_AT(actor, 0x5C) = 0;
        actor->resource = g_FileTableEntry10;
        f_StartActorTimedFrameSequence(actor, D_80139100, 5);
        actor->renderKind = 0x10;
        actor->unk68 = 0x79;
        actor->flags = 2;
        actor->renderMode = 0;
        actor->unk47 = 0;
        actor->partFrame = 0;
        actor->unk5A = 0;
        actor->radius = 0x32;
        actor->width = 0x64;
        actor->heightOffset = 0x32;
        actor->height = 0x64;
        f_SetPickupWhiteTintEnabled(actor, 0);
        actor->state++;
        break;
    case 1:
        switch (actor->subState) {
        case 0:
            g = g_SceneState_u8Array;
            if (g[0xE] != 0 && g[0xF] == 3) {
                actor->flags = 1;
                actor->subState++;
            }
            break;
        case 1:
            if (g_InsideWeaponlessInterior == 0) {
                actor->flags = 2;
                actor->subState = 0;
                break;
            }
            f_UpdatePickupBlinkRenderFlag(actor, 0);
            actor->active = 1;
            f_QueueClass4ActorForRender(actor);
            break;
        }
        break;
    case 2:
        f_StartEvent(0x4F);
        f_GrantNonGemPickupReward(actor);
        actor->state++;
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

/* Runs Charles's movement and script sequence after Washed Mud Clumps and Freeing Charles reaches stage 3,
 * then advances GranProgress2 and retires the actor after its final script. */
void f_UpdateFreedCharlesSequence(Actor *actor) {
    s32 dx;
    s32 dz;

    switch (actor->subState) {
    case 0:
        switch (actor->step) {
        case 0:
            if (D_800BF9FE != 3) {
                break;
            }
            actor->renderKind &= 0x3F;
            f_SetActorAnimationIfChanged(actor, 0x14, 4);
            dx = 0x24B8 - actor->x;
            dz = 0x2134 - actor->z;
            actor->velY = -0x2800;
            actor->unk50 = 0x380;
            actor->step++;
            actor->velX = ((dx / 24) << 8) + dx % 24;
            actor->velZ = ((dz / 24) << 8) + dz % 24;
            break;
        case 1:
            if ((POS_X(actor) += actor->velX << 8) < 0x24B9) {
                actor->x = 0x24B8;
            }
            if ((POS_Z(actor) += actor->velZ << 8) < 0x2135) {
                actor->z = 0x2134;
            }
        case 2:
            actor->velY += actor->unk50;
            POS_Y(actor) += actor->velY << 8;
            if (actor->y >= -0x744) {
                actor->renderKind = (actor->renderKind & 0xC0) | 0x40;
                f_SetActorAnimationIfChanged(actor, 0x58, 4);
                actor->y = -0x744;
                actor->velY = -0x2800;
                actor->unk50 = actor->unk50 * 3;
                actor->step++;
            }
            break;
        case 3:
            D_800BF9FA = 7;
            actor->step = 0;
            actor->subState++;
            break;
        }
        break;
    case 1:
        if (D_800BF9FA == 10) {
            actor->scriptStatus = 2;
            actor->subState++;
        }
        break;
    case 2:
        if (actor->scriptStatus == 0xFF) {
            actor->state = 3;
        }
        break;
    }
    f_RunActorScriptInterpreter(actor);
    f_AdvanceActorAnimationAndStoreCompletion(actor);
}

extern s32 g_FileTable[];
extern u8 D_801290E0[];
extern u8 D_80139240_u8Array[];
extern u8 D_8012A214[];
void f_InitializeStarvingCharlesState(Actor *a);
void f_UpdateStarvingCharlesInteraction(Actor *arg0);
/* Main Charles lifecycle shared by his freeing sequence and Starving Charles interaction modes, including
 * model setup, scripts, rendering, and cleanup. */
void f_UpdateCharlesActor(Actor *actor)
{
    s32 v;
    s32 k;

    switch (actor->state) {
    case 0:
        if (actor->subState == 0) {
            actor->subState++;
            break;
        }
        actor->subState = 0;
        if (f_InitializeMultiPartActorModel(actor, 0xF, g_FileTable[0x4C / 4], D_801290E0) != 0) {
            break;
        }
        v = g_FileTable[0x38 / 4];
        k = actor->subtype;
        actor->renderKind = 0x40;
        actor->flags = 9;
        actor->radius = 0xAA;
        actor->width = 0x154;
        actor->heightOffset = 0x80;
        actor->height = 0xF0;
        actor->hitAngle = 0;
        actor->onGround = 0;
        AS_S32(actor->resource) = v;
        switch (k) {
        case 0:
            actor->y = -0x7A8;
            actor->rotY = 0x600;
            f_InitializeActorScript(actor, D_80139240_u8Array, D_8012A214);
            f_SetActorModelResources(actor, -1, 0);
            f_SetActorAnimation(actor, 0x58, 0);
            break;
        case 1:
            f_InitializeStarvingCharlesState(actor);
            break;
        }
        actor->restAnimation = 0x29;
        actor->rotZ = 0;
        actor->rotX = 0;
        actor->state++;
        break;
    case 1:
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        switch (actor->subtype) {
        case 0:
            f_UpdateFreedCharlesSequence(actor);
            break;
        case 1:
            f_UpdateStarvingCharlesInteraction(actor);
            break;
        }
        f_UpdateActorScaledOffsetModelTransforms(actor);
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

extern u8 D_800A3E58[];
extern u8 D_800BFAFD;
extern s16 g_Tomba_yaw;
extern u8 *D_8012A570;
/* Runs phase 2 of the Starving Charles interaction, selecting the missing or owned Baked Banana response,
 * facing Tomba toward Charles during the accepted branch, and retiring Charles after that script completes. */
void f_RunStarvingCharlesBakedBananaResponse(Actor *actor) {
    if (actor->scriptFlags == 0xFF) {
        switch (actor->behaviour) {
        case 0:
            if (D_800BFAFD != 0) {
                actor->flags = 2;
                actor->behaviour = 2;
                f_LoadActorScript(actor, D_8012A570);
            } else {
                actor->behaviour = 1;
                f_LoadActorScript(actor, D_800A3E58);
            }
            actor->scriptStatus = 1;
            break;
        case 1:
            actor->subState = 0;
            break;
        case 2:
            actor->state = 3;
            break;
        }
    }
    if (actor->behaviour == 2) {
        s32 r = ratan2(g_TombaZ_s8Array - actor->z, actor->x - g_TombaX_s8Array);
        g_Tomba_yaw = r & 0xFFF;
    }
}

s32 f_CharlesEatsItemsScriptStep(u8 *a) {
    u8 *g;
    Actor *p;

    switch (a[6]) {
    case 0:
        *(s16 *)(a + 0x40) = 8;
        a[6]++;
    case 1:
        if (*(u16 *)(*(u8 **)(a + 0x38) + 4) != 0) {
            g = g_SceneState_u8Array;
            (*(u8 **)(g + 0x3C))[4] = 2;
            f_PlaySoundEffect(8, 6, -0x1E);
            if (--*(s16 *)(a + 0x40) == 0) {
                a[6] = 0;
                return 1;
            }
            a[6]++;
            p = f_SpawnAreaLinkedWeaponPickupActor(a, 0);
            *(u8 **)(g + 0x3C) = p;
            if (p != NULL) {
                if (*(u16 *)(*(u8 **)(a + 0x38) + 4) == 1) {
                    p->behaviour = 1;
                } else {
                    p->behaviour = 4;
                }
            }
        }
        break;
    case 2:
        if (*(u16 *)(*(u8 **)(a + 0x38) + 4) == 0) {
            a[6] = 1;
        }
        break;
    }
    return 0;
}

void f_UpdateCharlesActor();
u8 *f_SpawnCharlesActor(Actor *actor, s8 arg1) {
    void *temp_v0;

    temp_v0 = f_AllocateActorRecordByType(3, 9, 0);
    S8_AT(temp_v0, 2) = 1;
    S8_AT(temp_v0, 3) = arg1;
    M2C_FIELD(temp_v0, M2C_UNK **, 0x1C) = (M2C_UNK *)f_UpdateCharlesActor;
    U8_AT(temp_v0, 0x28) = (u8) (U8_AT(temp_v0, 0x28) | 0x80);
    return temp_v0;
}

s32 f_SpawnMoleScriptStep(u8 *a) {
    f_SpawnMoleActor(a, 0);
    D_800BF9EB = 0;
    return 1;
}

extern u8 D_8012A3C0[];
/* Initializes Charles's feeding interaction and selects its starting behavior from Starving Charles and Baked
 * Banana ownership state. */
void f_InitializeStarvingCharlesState(Actor *actor) {
    GameState *g;

    f_SetActorPartModel(actor->parts[4], 0x13, 0x10);
    f_SetActorPartModel(actor->parts[7], 0x13, 0x11);
    f_InitializeActorScript(actor, D_80139240_u8Array, D_8012A3C0);
    f_SetActorAnimation(actor, 0x2D, 0);
    actor->rotY = 0xA00;
    f_SnapActorToFloorByVerticalSweep(actor);
    g = &g_GameState;
    if (g->pad1[0xAB] == 0) {
        actor->behaviour = 0;
    } else if (g->pad1[0x28C] == 0) {
        actor->behaviour = 1;
    } else {
        actor->behaviour = 2;
    }
}

/* Dispatches the four-phase Starving Charles item-use and response sequence while advancing Charles's script
 * and skeletal animation. */
void f_UpdateStarvingCharlesInteraction(Actor *actor) {
    u8 temp_v1;

    f_RunActorScriptInterpreter();
    f_AdvanceActorAnimationAndStoreCompletion(actor);
    temp_v1 = actor->subState;
    switch (temp_v1) {                              /* irregular */
    case 0:
        f_BeginStarvingCharlesItemUse(actor);
        return;
    case 1:
        f_AdvanceStarvingCharlesDialogue(actor);
        return;
    case 2:
        f_RunStarvingCharlesBakedBananaResponse(actor);
        return;
    case 3:
        f_GrantBananaAfterFeedingCharles(actor);
        return;
    }
}

/* Starts Charles's item-use branch, spawns the last-used item as a linked pickup actor when requested, and
 * begins scripted interaction audio. */
void f_BeginStarvingCharlesItemUse(Actor *actor) {
    s32 k = actor->hitAngle;
    u8 *g;
    Actor *p;

    switch (k) {
    case 2:
        g = g_SceneState_u8Array;
        if ((*(u32 *)g_SceneState_u8Array & 0xFFFF0000) != 0x85010000) {
            return;
        }
        p = f_SpawnAreaLinkedItemPickupActor(actor, g[3]);
        PTR_AT(g, 0x3C) = p;
        if (p != NULL) {
            p->behaviour = 0;
        }
        actor->step = k;
    case 3:
        f_BeginScriptedInteractionAudio(1, 3);
        f_LoadActorScript(actor, D_800A3CD0);
        actor->scriptStatus = 1;
        actor->subState = 1;
        break;
    }
}

extern u8 D_8012A508[];
extern u8 D_8012A538[];
extern u8 *D_8012A568[];
/* Selects Charles's next feeding-response script from Baked Banana ownership and the current interaction
 * behavior, then advances the feeding phase. */
void f_AdvanceStarvingCharlesDialogue(Actor *actor) {
    s32 k;

    if (actor->scriptFlags == 0xFF) {
        switch (k = actor->step) {
        case 0:
            if (D_800BFAFD != 0) {
                f_LoadActorScript(actor, D_8012A508);
                actor->step++;
                break;
            }
        case 1:
            f_LoadActorScript(actor, D_8012A568[actor->behaviour]);
            actor->subState = 2;
            actor->step = 0;
            break;
        case 2:
            f_LoadActorScript(actor, D_8012A538);
            actor->subState = 3;
            actor->step = 0;
            actor->behaviour = k;
            break;
        }
        actor->scriptStatus = 1;
    }
}

/* When Charles's response script completes, silently grants item 0x85, Banana, and returns the actor to its
 * idle interaction state. */
void f_GrantBananaAfterFeedingCharles(Actor *actor) {
    if (actor->scriptFlags == 0xFF) {
        f_AddItemWithoutMessage(0x85, 1);
        actor->behaviour = 1;
        actor->subState = 0;
    }
}

extern u8 D_800A3D18_u8Array[];
/* Runs the shared Tabby House resident conversation sequence, including script selection, facing restoration,
 * camera/audio restoration, and the post-dialogue delay. */
s32 f_RunTabbyHouseResidentConversation(u8 *a) {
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
            t = *(u8 **)(a + 0x14);
            f_LoadActorScript(a, *(void **)(t + 0xC));
            a[0x7A] = t[0x10];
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

/* Shared four-phase NPC idle movement. It chooses a random delay/direction within the bounds referenced at
 * actor +0x14, turns and changes animation, advances with forward and floor collision probes, then waits
 * before choosing again. It pauses while letterbox or interaction flags are active; Tabby residents and
 * several other A02 actors call it. */
void f_UpdateA02BoundedNpcWander(u8 *a) {
    u8 *t = *(u8 **)(a + 0x14);
    s32 r;
    s32 s;
    s16 k;
    s16 spd;
    s32 d;
    s32 v;
    u8 q;

    if (a[0x2B] & 2) {
        return;
    }
    if (g_ScriptedInteractionMode != 0) {
        return;
    }
    switch (a[6]) {
    case 0: /* Choose: stay (a[6] = 3), or a direction and for how long. */
        r = rand() & 0x7F;
        S16_AT(a, 0x40) = (rand() & 0x1F) + 0x10;
        if (r & 0x60) {
            a[6] = 3;
            break;
        }
        s = 0;
        spd = S16_AT(t, 0x12);
        k = (spd * 9) / 10;
        /* a[0x5F]: bit 0 it moves along X, bit 1 along Z. s = it is at the edge of its area. */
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
        /* Inside: any direction, or one of the two of its axis. */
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
            /* At the edge: back to the middle. */
            d = (ratan2(S16_AT(a, 0x36) - S16_AT(t, 8), S16_AT(t, 4) - S16_AT(a, 0x2E)) & 0xFFF) / 128;
            a[0x47] = d;
            if ((a[0x5F] & 0xF) != 3) {
                S16_AT(a, 0x42) = ((u32)d >> 4) & 1;
            }
        }
        a[6]++;
        break;
    case 1: /* turn that way, then walk */
        if (f_StepActorYawTowardAngle(a, a[0x47] << 7, 0x100) != 0) {
            {
                s32 x = a[0x7B];
                s32 n = 6;
                if (x < 4 && x != 0) {
                    n = 7;
                }
                f_SetActorAnimationIfChanged(a, n, 8);
            }
            S16_AT(a, 0x44) = 0xE00;
            a[6]++;
        }
        break;
    case 2: /* a step sound when the foot touches the ground */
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
        s = f_AdvanceA02ActorForwardAndProbeCollision(a, 1);
        /* It never leaves its area. */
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
        f_TestActorGroundContactAtCurrentPosition(a);
        /* It hit something: stop and think again. */
        if (s != 0) {
            f_SetActorAnimationIfChanged(a, a[0x7B], 8);
            S16_AT(a, 0x40) = rand() & 0x3F;
            a[6] = 3;
        }
        break;
    case 3: /* wait */
        if (--S16_AT(a, 0x40) <= 0) {
            a[6] = 0;
        }
        break;
    }
}

/* Handles contact, scripted conversation, animation, and return-to-idle behavior for an interactive Tabby
 * House resident. */
void f_UpdateTabbyHouseResidentInteraction(Actor *actor) {
    switch (actor->subState) {
    case 0:
        if (f_TestAndQueueActorForRender(actor) != 0) {
            f_AdvanceActorSkeletalAnimation(actor);
            if (g_ScriptedInteractionMode == 0) {
                if (!(actor->hitAngle & 2)) {
                    actor->flags = 3;
                    actor->step = 0;
                    actor->subState = 2;
                }
                if (actor->hitAngle == 3) {
                    f_BeginScriptedInteractionAudio(1, 1);
                    actor->step = 0;
                    actor->subState++;
                }
            }
        }
        break;
    case 1:
        if (f_RunTabbyHouseResidentConversation(actor) != 0) {
            actor->subState = 0;
        }
        break;
    case 2:
        if (f_TestAndQueueActorForRender(actor) != 0) {
            f_AdvanceActorSkeletalAnimation(actor);
            if ((actor->hitAngle & 2) || g_ScriptedInteractionMode != 0) {
                actor->flags = 9;
                f_SetActorAnimationIfChanged(actor, actor->restAnimation, 8);
                actor->subState = 0;
            } else {
                f_UpdateA02BoundedNpcWander(actor);
            }
        }
        break;
    }
}

extern u8 D_80129158[];
extern s32 D_8012AD0C[];
extern u8 D_800BFA05;
s32 f_SnapActorToFloorByVerticalSweep(Actor *a);
/* Shared lifecycle for Tabby House residents assembled from 20-byte progression records, including model choice,
 * scripts, interaction, rendering, and cutscene-driven retirement. */
void f_UpdateTabbyHouseResidentActor(Actor *actor)
{
    s32 *t;
    s32 v;
    u8 *p;
    u8 k;
    s32 i;

    switch (actor->state) {
    case 0:
        t = g_FileTable;
        AS_S32(actor->resource) = t[0x38 / 4];
        if (f_InitializeMultiPartActorModel(actor, (actor->subtype & 0x20) ? 0x10 : 0xF, (actor->subtype & 0x40) ? t[0x54 / 4] : t[0x50 / 4], D_80129158) == 0) {
            actor->renderKind = 0x40;
            actor->flags = 9;
            actor->radius = 0xAA;
            actor->width = 0x154;
            actor->heightOffset = 0xC8;
            actor->rotZ = 0;
            actor->rotX = 0;
            actor->height = 0x168;
            actor->hitAngle = 0;
            actor->onGround = 0;
        }
        if (!(actor->subtype & 0x80)) {
            v = D_8012AD0C[actor->subtype & 0x1F];
            AS_S32(actor->callback) = v;
            if (v == 0) {
                f_DestroyActor(actor);
                break;
            }
            actor->rotY = 0;
            break;
        }
        if (actor->unk14[3] != 0xFF) {
            i = actor->partCount - 1;
            f_SetActorPartModel(*(u8 **)((u8 *)actor + (i << 2) + 0xC0), 0x1B, actor->unk14[3]);
        }
        f_InitializeActorScript(actor, D_80139240_u8Array, PTR_AT(actor->unk14, 0xC));
        f_SetActorAnimation(actor, actor->restAnimation, 0);
        f_SnapActorToFloorByVerticalSweep(actor);
        actor->state++;
        break;
    case 1:
        if (D_800BFA05 == 2) {
            actor->state = 3;
        }
        if (!(actor->contactSide & 0xF)) {
            switch (actor->subState) {
            case 0:
                if (f_TestAndQueueActorForRender(actor) != 0) {
                    f_AdvanceActorSkeletalAnimation(actor);
                    if (g_ScriptedInteractionMode == 0 && actor->hitAngle == 3) {
                        f_BeginScriptedInteractionAudio(1, 1);
                        actor->step = 0;
                        actor->subState++;
                    }
                }
                break;
            case 1:
                if (f_RunTabbyHouseResidentConversation(actor) != 0) {
                    actor->subState = 0;
                }
                break;
            }
        } else {
            f_UpdateTabbyHouseResidentInteraction(actor);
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

extern u8 D_800BF9F9;
extern u8 *g_TabbyHouseExteriorResidentLayoutsByGranProgress[];
extern u8 *g_TabbyHouseInteriorResidentLayoutsByGranProgress[];
static inline s32 tabby_spawn_inl(Actor *owner, u8 *e)
{
    s32 i;
    u8 *p;
    u8 k;

    for (i = 0; e[0] != 0xFF; e += 0x14) {
        p = f_AllocateActorRecordByType(3, 9, 0);
        if (p == NULL) {
            return 0;
        }
        if (owner != NULL) {
            p[0x28] |= 0x80;
            *(u8 **)((u8 *)owner + i * 4 + 0xC) = p;
        }
        *(void **)(p + 0x1C) = f_UpdateTabbyHouseResidentActor;
        p[3] = e[1] + (i - 0x80);
        p[2] = 0x15;
        *(s16 *)(p + 0x56) = *(s16 *)(e + 0xA);
        p[0x5F] = e[0];
        *(u8 **)(p + 0x14) = e;
        p[0x7B] = e[2];
        *(s16 *)(p + 0x2E) = *(s16 *)(e + 4);
        *(s16 *)(p + 0x32) = *(s16 *)(e + 6);
        *(s16 *)(p + 0x36) = *(s16 *)(e + 8);
        i++;
    }
    return 1;
}
/* Spawns and retires up to 16 Tabby House resident actors from GranProgress1-indexed 20-byte tables, and
 * rebuilds the residents after TabbyHouseCutscene2 transitions. */
void f_UpdateTabbyHouseSceneController(Actor *actor)
{
    s16 i;
    s32 j;
    u8 *g;
    u8 *h;
    u8 *p;

    switch (actor->state) {
    case 0:
        for (i = 0; i < 0x10; i++) {
            *(u8 **)((u8 *)actor + (i << 2) + 0xC) = NULL;
        }
        if (tabby_spawn_inl(NULL, g_TabbyHouseExteriorResidentLayoutsByGranProgress[D_800BF9F9]) != 0) {
            actor->state++;
        }
        break;
    case 1:
        switch (actor->subState) {
        case 0:
            g = g_SceneState_u8Array;
            if (g[0xE] != 0 && g[0xF] == 7) {
                if (tabby_spawn_inl(actor, g_TabbyHouseInteriorResidentLayoutsByGranProgress[D_800BF9F9]) == 0) {
                    break;
                }
                actor->subState++;
            }
            h = (u8 *)&g_GameState;
            switch (h[0x195]) {
            case 1:
                if (g_InsideWeaponlessInterior == 0) {
                    h[0x195] = 2;
                }
                break;
            case 2:
                h[0x195] = 0;
                tabby_spawn_inl(NULL, g_TabbyHouseExteriorResidentLayoutsByGranProgress[h[0x189]]);
                break;
            }
            break;
        case 1:
            if (g_InsideWeaponlessInterior == 0) {
                for (j = 0; j < 0x10; j++) {
                    p = *(u8 **)((u8 *)actor + j * 4 + 0xC);
                    if (p != NULL) {
                        p[4] = 3;
                        *(u8 **)((u8 *)actor + j * 4 + 0xC) = NULL;
                    }
                }
                actor->subState = 0;
            }
            break;
        }
        break;
    case 2:
    case 3:
        f_RetireSceneController(actor);
        break;
    }
}

void f_UpdatePasserbyConversation(Actor *actor) {
    u8 temp_v1;

    temp_v1 = actor->subState;
    switch (temp_v1) {                              /* irregular */
    case 0:
        if (f_TestAndQueueActorForRender(actor) != 0) {
            f_AdvanceActorSkeletalAnimation(actor);
            if ((*(u8 *)0x1F800137 == 0) && (actor->hitAngle == 3)) {
                f_BeginScriptedInteractionAudio(1, 1);
                actor->step = 0;
                actor->subState = (u8) (actor->subState + 1);
                return;
            }
        }
        return;
    case 1:
        if (f_RunTabbyHouseResidentConversation(actor) != 0) {
            actor->subState = 0U;
        }
        break;
    }
}

void f_UpdateMinerKilnConversation(Actor *a);
void f_ReturnMinerToWork(Actor *arg0);
void f_UpdateMinerAtKilnActor(Actor *actor)
{
    switch (actor->state) {
    case 0:
        { s32 i = actor->partCount - 1; f_SetActorPartModel(*(u8 **)((u8 *)actor + (i << 2) + 0xC0), 0x1B, 3); }
        f_InitializeActorScript(actor, D_80139240_u8Array, D_800A3CC0);
        if (g_EventRemoveAllTheCappers != 0xFF) {
            actor->behaviour = 0xFF;
            f_SetActorAnimation(actor, 1, 0);
        } else {
            actor->behaviour = 0;
            f_SetActorAnimation(actor, 0x21, 0);
        }
        actor->rotY = 0x300;
        actor->timer = 0x78;
        actor->state++;
        break;
    case 1:
        f_TestAndQueueActorForRender(actor);
        f_RunActorScriptInterpreter(actor);
        f_AdvanceActorAnimationAndStoreCompletion(actor);
        switch (actor->subState) {
        case 0:
            f_UpdateMinerFeedsKiln(actor);
            break;
        case 1:
            f_UpdateMinerKilnConversation(actor);
            break;
        case 2:
            f_ReturnMinerToWork(actor);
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

extern u8 D_800A3CC0_u8;
u8 *f_AllocateActor();
void f_UpdateMachineMaterialActor();
void f_UpdateMinerFeedsKiln(u8 *a) {
    Actor *p;

    if (a[0x5E] == 0xFF) {
        return;
    }
    if (a[0x2B] == 3) {
        f_SetActorAnimationIfChanged(a, 0x22, 8);
        f_LoadActorScript(a, &D_800A3CC0_u8);
        a[0x70] = 1;
        *(u16 *)(a + 0x40) = 1;
        a[5] = 1;
        a[6] = 0;
        return;
    }
    switch (a[6]) {
    case 0:
        if (*(u16 *)(*(u8 **)(a + 0x38) + 4) != 0) {
            p = f_AllocateActor(a, 0, 2, 0x20);
            if (p != NULL) {
                p->flags = 1;
                p->subtype = 0;
                p->callback = f_UpdateMachineMaterialActor;
            }
            a[6]++;
        }
        break;
    case 1:
        if (a[0x79] == 1) {
            f_SetActorAnimationIfChanged(a, 0x22, 8);
            *(u16 *)(a + 0x40) = (rand() & 0xFF) + 0x1E;
            a[6]++;
        }
        break;
    case 2:
        if (--*(s16 *)(a + 0x40) < 0) {
            f_SetActorAnimationIfChanged(a, 0x21, 8);
            a[6] = 0;
        }
        break;
    }
}

extern u16 D_8012AD40[];
s32 f_MinerFeedsKilnScriptStep(u8 *a)
{
    u8 *g = g_SceneState_u8Array;
    u8 *cam = g_CameraState_u8Array;
    Actor *e = *(u8 **)(g + 0x3C);
    Tomba *tomba;

    switch (a[6]) {
    case 0:
        if (U16_AT(*(u8 **)(a + 0x38), 4) != 0) {
            e = f_AllocateActor(a, 0, 2, 0x20);
            if (e != NULL) {
                e->flags = 1;
                e->subtype = 1;
                e->callback = f_UpdateMachineMaterialActor;
                *(u8 **)(g + 0x3C) = e;
            }
            tomba = g_Tomba;
            f_StartTombaScriptedAnimation(tomba, 0xC4, 0);
            tomba->rotY = ratan2(g_TombaZ_s8Array - e->z, e->x - g_TombaX_s8Array) & 0xFFF;
            f_SetActorAnimationIfChanged(a, 1, 8);
            S16_AT(a, 0x40) = 0x28;
            S16_AT(a, 0x42) = 0;
            a[6]++;
        }
        break;
    case 1:
        if (--S16_AT(a, 0x40) < 0) {
            cam[0x64] = 8;
            if (e != NULL) {
                f_SetCameraFocusPosition(POS(e));
            }
            S16_AT(a, 0x40) = 0x64;
            {
            u8 *d = g_Camera;
            u16 *tb = D_8012AD40;
            U16_AT(d, 2) = tb[S16_AT(a, 0x42) * 3];
            U16_AT(d, 6) = tb[S16_AT(a, 0x42) * 3 + 1];
            U16_AT(d, 0xA) = tb[S16_AT(a, 0x42) * 3 + 2];
            }
            S16_AT(a, 0x42)++;
            a[6]++;
        }
        g_Tomba_yaw = ratan2(g_TombaZ_s8Array - e->z, e->x - g_TombaX_s8Array) & 0xFFF;
        break;
    case 2:
        if (e != NULL) {
            f_SetCameraFocusPosition(POS(e));
        }
        if (--S16_AT(a, 0x40) < 0) {
            S16_AT(a, 0x40) = 0x8C;
            {
            u8 *d = g_Camera;
            u16 *tb = D_8012AD40;
            U16_AT(d, 2) = tb[S16_AT(a, 0x42) * 3];
            U16_AT(d, 6) = tb[S16_AT(a, 0x42) * 3 + 1];
            U16_AT(d, 0xA) = tb[S16_AT(a, 0x42) * 3 + 2];
            }
            if (S16_AT(a, 0x42) < 2) {
                S16_AT(a, 0x42)++;
            } else {
                a[6]++;
            }
        }
        g_Tomba_yaw = ratan2(g_TombaZ_s8Array - e->z, e->x - g_TombaX_s8Array) & 0xFFF;
        break;
    case 3:
        if (e == NULL) {
            a[6] = 0;
            return 1;
        }
        if (e->behaviour == 0) {
            f_SetCameraFocusPosition(POS(e));
        }
        break;
    }
    return 0;
}

extern u8 D_8012AD54[];
extern u8 D_8012AD64[];
extern u8 *D_8012AE64[];
void f_UpdateMinerKilnConversation(Actor *actor) {
    u8 *g;

    if (actor->scriptFlags != 0xFF) {
        return;
    }
    if (actor->timer != 0) {
        g = (u8 *)&g_GameState;
        if (g[0x91] == 0xFF) {
            actor->behaviour = 2;
            f_LoadActorScript(actor, D_8012AD54);
        } else if (g[0x28B] != 0) {
            actor->behaviour = 1;
            f_LoadActorScript(actor, D_8012AD64);
        } else {
            actor->behaviour = 0;
            f_LoadActorScript(actor, D_8012AD54);
        }
        actor->timer = 0;
    } else {
        f_LoadActorScript(actor, D_8012AE64[actor->behaviour]);
        actor->subState = 2;
    }
    actor->scriptStatus = 1;
}

void f_ReturnMinerToWork(Actor *actor) {
    if (actor->scriptFlags == 0xFF) {
        actor->subState = 0;
        actor->step = 0;
    }
}

s32 f_KilnShakeCameraScriptStep(u8 *a) {
    u8 *e = g_CameraState_u8Array;

    switch (a[0x78]) {
    case 0:
        e[0x76] = 1;
        S16_AT(a, 0x40) = 0x5A;
        a[0x78]++;
    case 1:
        if (!(g_FrameCounter & 7)) {
            f_PlaySoundEffect(0x86, 0, 0);
        }
        if (--S16_AT(a, 0x40) < 0) {
            e[0x76] = 0;
            return 1;
        }
        break;
    }
    return 0;
}

extern u8 D_8012AE70[];
void f_UpdateTrolleyOperatorState1_0(Actor *a);
void f_UpdateTrolleyOperatorConversation(Actor *a);
void f_UpdateTrolleyOperatorState1_2(Actor *arg0);
void f_UpdateTrolleyOperatorActor(Actor *actor)
{
    u8 *g;
    u8 *t;
    u8 k;

    switch (actor->state) {
    case 0:
        f_SetActorPartModel(actor->parts[3], 0x14, 0xF);
        S32_AT(actor->parts[4], 0x40) = 0;
        f_InitializeActorScript(actor, D_80139240_u8Array, D_800A3CD0);
        f_SetActorAnimation(actor, 0, 0);
        g = (u8 *)&g_GameState;
        if (g[0x53] == 0) {
            actor->behaviour = 3;
        } else if (g[0x97] == 0xFF) {
            if (g[0x98] == 0xFF) {
                actor->behaviour = 5;
            } else {
                actor->behaviour = 4;
            }
        } else if (g[0x96] == 0) {
            actor->behaviour = 0;
        } else if (g[0x96] == 0xFF) {
            actor->behaviour = 2;
        } else {
            actor->behaviour = 1;
        }
        t = D_8012AE70;
        actor->unk14 = t;
        actor->contactSide = D_8012AE70[0];
        k = t[2];
        actor->state++;
        actor->restAnimation = k;
        break;
    case 1:
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        f_RunActorScriptInterpreter(actor);
        f_AdvanceActorAnimationAndStoreCompletion(actor);
        switch (actor->subState) {
        case 0:
            f_UpdateTrolleyOperatorState1_0(actor);
            break;
        case 1:
            f_UpdateTrolleyOperatorConversation(actor);
            break;
        case 2:
            f_UpdateTrolleyOperatorState1_2(actor);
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

extern M2C_UNK D_800A3D18;
void f_UpdateTrolleyOperatorState1_0(Actor *actor) {
    if (actor->hitAngle == 3) {
        f_LoadActorScript(actor, &D_800A3D18);
        actor->scriptStatus = 1;
        f_BeginScriptedInteractionAudio(1, 1);
        actor->subState = 1;
    } else if (g_ScriptedInteractionMode == 0) {
        f_UpdateA02BoundedNpcWander(actor);
    }
}

extern void *D_8012AEFC[];
void f_UpdateTrolleyOperatorConversation(Actor *actor) {
    if (actor->scriptFlags == 0xFF) {
        f_LoadActorScript(actor, D_8012AEFC[actor->behaviour]);
        if (actor->behaviour == 3) {
            f_SetActorAnimationIfChanged(actor, 0x13, 4);
        } else {
            f_SetActorAnimationIfChanged(actor, 0xA, 4);
        }
        actor->scriptStatus = 1;
        actor->subState = 2;
    }
}

void f_UpdateTrolleyOperatorState1_2(Actor *actor) {
    if (actor->scriptFlags == 0xFF) {
        if (actor->behaviour == 0) {
            actor->behaviour = 1U;
        }
        f_SetActorAnimationIfChanged(actor, 0, 4);
        actor->subState = 0;
        actor->step = 0;
    }
}

extern u8 D_8012AF40[];
extern u8 D_8012B0C8[];
extern u8 D_8012B130[];
extern u8 D_8012B100[];
extern u8 D_8012AF14[];
void f_UpdateMinerPotState1_0(Actor *arg0);
void f_AdvanceActorResponseScript(Actor *a);
void f_UpdateMinerPotActor(Actor *actor)
{
    u8 *g;
    Actor *p;
    u8 *t;

    switch (actor->state) {
    case 0:
        g = (u8 *)&g_GameState;
        switch (g[0x8D]) {
        case 0:
            if (g[0x194] != 0) {
                f_InitializeActorScript(actor, D_80139240_u8Array, D_8012AF40);
                f_SetActorAnimation(actor, 0, 0);
                actor->x = 0xCBA;
                actor->z = 0x1388;
                actor->rotY = 0xC00;
                actor->behaviour = 0xFF;
                actor->subState = 3;
            } else {
                f_InitializeActorScript(actor, D_80139240_u8Array, D_8012B0C8);
                f_SetActorAnimation(actor, 0x11, 0);
                actor->rotY = 0x800;
                p = f_SpawnAreaLinkedWeaponPickupActor(actor, 1);
                g_SpawnedPickup_u8Ptr = p;
                if (p != NULL) {
                    p->behaviour = 2;
                    p->unk60 = 0x40;
                    p->unk62 = 0x20;
                    p->rotY = actor->rotY;
                }
                actor->behaviour = 3;
            }
            break;
        case 1:
            if (g[0x290] != 0) {
                f_InitializeActorScript(actor, D_80139240_u8Array, D_8012B0C8);
                actor->behaviour = 1;
            } else {
                f_InitializeActorScript(actor, D_80139240_u8Array, D_8012B130);
                actor->behaviour = 0;
            }
            f_SetActorAnimation(actor, 0x13, 0);
            break;
        case 0xFF:
            f_InitializeActorScript(actor, D_80139240_u8Array, D_8012B100);
            f_SetActorAnimation(actor, 0, 0);
            actor->behaviour = 2;
            t = D_8012AF14;
            actor->unk14 = t;
            actor->contactSide = D_8012AF14[0];
            actor->restAnimation = t[2];
            break;
        }
        actor->state++;
        break;
    case 1:
        if (actor->behaviour != 0xFF) {
            actor->active = 1;
            f_QueueClass2Or9ActorForRender(actor);
        }
        f_RunActorScriptInterpreter(actor);
        f_AdvanceActorAnimationAndStoreCompletion(actor);
        switch (actor->subState) {
        case 0:
            f_UpdateMinerPotState1_0(actor);
            break;
        case 1:
            f_AdvanceActorResponseScript(actor);
            break;
        case 2:
            f_UpdateMinerPotState1_2(actor);
            break;
        case 3:
            f_UpdateMinerPotState1_3(actor);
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

extern u8 D_8012B130_u8;
extern u8 D_8012B100_u8;
extern u8 D_80139240_u8;
extern u8 D_8012AF40_u8;
void f_UpdateMinerPotState1_2(Actor *actor) {
    u8 *e = g_CameraState_u8Array;
    s32 s;

    if (actor->scriptFlags == 0xFF) {
        s = actor->behaviour;
        actor->flags = 1;
        switch (s) {
        case 0:
            f_LoadActorScript(actor, &D_8012B130_u8);
            break;
        case 1:
            actor->behaviour = 2;
        case 2:
            f_SetActorAnimationIfChanged(actor, 0, 8);
            f_LoadActorScript(actor, &D_8012B100_u8);
            actor->unk14 = D_8012AF14;
            actor->contactSide = D_8012AF14[0];
            actor->restAnimation = D_8012AF14[2];
            break;
        case 3:
            actor->behaviour = 0xFF;
            g_GameState.pad1[0x193]++;
            f_InitializeActorScript(actor, &D_80139240_u8, &D_8012AF40_u8);
            f_SetActorAnimation(actor, 0, 0);
            actor->subState = 3;
            actor->step = 0;
            return;
        }
        actor->subState = 0;
        actor->step = 0;
    } else if (actor->scriptFlags == 0) {
        actor->scriptStatus = 1;
        actor->step++;
    }
    if (actor->behaviour == 3) {
        switch (actor->step) {
        case 1:
            *(u16 *)(g_SpawnedPickup_u8Ptr + 0x56) = actor->rotY;
            break;
        case 3:
            e[0x64] = 8;
        case 4:
            f_SetCameraFocusPosition(POS(actor));
            {
                s32 r = ratan2(g_TombaZ_s8Array - actor->z, actor->x - g_TombaX_s8Array);
                g_Tomba_yaw = r & 0xFFF;
            }
            break;
        }
    }
}

extern u8 *g_CurrentScriptActor_s8Array;
s32 f_UpdateMinerPotState1_3_2(Actor *a);
void f_UpdateMinerPotState1_3(u8 *a)
{
    u8 *p;

    if (a[6] >= 4) {
        f_SetCameraFocusPosition(a + 0x2C);
    }
    switch (a[6]) {
    case 0:
        if (D_800BFA04 >= 3) {
            a[0x70] = 1;
            a[6]++;
        }
        break;
    case 1:
        if (D_800BFA04 < 4) {
            break;
        }
        a[0] = 2;
        a[0x70] = 1;
        a[0x5E] = 0;
        S16_AT(a, 0x40) = 0x11;
        a[6]++;
        break;
    case 2:
        if (--S16_AT(a, 0x40) <= 0 && f_UpdateMinerPotState1_3_2(a) != 0) {
            a[6]++;
        }
        break;
    case 3:
        if (a[0x71] == 0) {
            a[0x70] = 1;
            a[6]++;
        }
        break;
    case 5:
        p = g_CurrentScriptActor_s8Array;
        S16_AT(p, 0x56) = ratan2(S16_AT(p, 0x36) - S16_AT(a, 0x36), S16_AT(a, 0x2E) - S16_AT(p, 0x2E)) & 0xFFF;
        g_Tomba_yaw = ratan2(g_TombaZ_s8Array - S16_AT(a, 0x36), S16_AT(a, 0x2E) - g_TombaX_s8Array) & 0xFFF;
    case 4:
        if (a[0x71] == 0) {
            a[0x70] = 1;
            a[6]++;
        }
        break;
    case 6:
        if (a[0x71] == 0) {
            Tomba *tomba = g_Tomba;
            S16_AT(a, 0x40) = 0x14;
            S16_AT(a, 0x48) = rcos(tomba->rotY);
            S16_AT(a, 0x4C) = -rsin(tomba->rotY);
            a[6]++;
        }
        break;
    case 7:
        p = g_CurrentScriptActor_s8Array;
        {
            Tomba *t = g_Tomba;
            U16_AT(p, 0x52) -= S16_AT(a, 0x4C) >> 9;
            t->z -= S16_AT(a, 0x4C) >> 9;
            U16_AT(p, 0x4E) -= S16_AT(a, 0x48) >> 9;
            t->x -= S16_AT(a, 0x48) >> 9;
        }
        if (--S16_AT(a, 0x40) == 0) {
            a[0x70] = 1;
            a[6]++;
        }
        break;
    case 8:
        if (a[0x71] == 0xFF) {
            a[0] = 1;
            f_RestorePreviousCameraMode();
            {
                u8 *h = (u8 *)&g_GameState;
                h[0x194]++;
            }
            a[5] = 2;
            a[6] = 0;
        }
        break;
    }
}

void f_UpdateMinerPotState1_0(Actor *actor) {
    if (actor->hitAngle == 3) {
        actor->flags = 2;
        actor->scriptStatus = 1;
        actor->subState = 1;
        return;
    }
    if (actor->behaviour == 2) {
        ((void (*)())f_UpdateA02BoundedNpcWander)();
    }
}

extern void *D_8012B370[];
void f_AdvanceActorResponseScript(Actor *actor)
{
    if (actor->scriptFlags == 0xFF) {
        f_LoadActorScript(actor, D_8012B370[actor->behaviour]);
        actor->subState = 2;
        actor->step = 0;
        actor->scriptStatus = 1;
    }
}

u8 *f_SpawnAreaLinkedWeaponPickupActor();
s32 f_UpdateMinerPotState1_3_2(Actor *actor) {
    Actor *e;
    Actor *p;
    u8 one;
    s32 x;
    s32 y;
    s32 z;

    e = f_SpawnAreaLinkedWeaponPickupActor(actor, 2);
    if (e == NULL) {
        return 0;
    }
    one = 1;
    x = 0xD34;
    y = -0x7A1;
    z = 0x17A2;
    actor->unk14 = e;
    e->subState = one;
    e->x = x;
    e->y = y;
    e->z = z;
    e->unk60 = 0;
    p = f_SpawnAreaLinkedItemPickupActor(actor, 0x4B);
    if (p == NULL) {
        e->state = 3;
        actor->unk14 = NULL;
        return 0;
    }
    g_SpawnedPickup_u8Ptr = p;
    p->subState = one;
    p->x = x;
    p->y = y;
    p->z = z;
    p->rotX = 0x400;
    p->unk60 = 0;
    p->contactSide |= 1;
    return 1;
}

s32 f_StoreMinerItemScriptStep(void *arg0) {
    g_SpawnedPickup = S32_AT(arg0, 0x14);
    return 1;
}

extern u8 g_PresentationBusyFlags;
s32 f_GiveMinerRingScriptStep(Actor *actor) {
    s32 one;

    switch (actor->interaction) {
    case 0:
        f_QueueItemMessage(0x93, 4);
        f_RemoveItemWithoutMessage(0x93, 1);
        actor->interaction++;
        break;
    case 1:
        if (g_TombaCutsceneControl != 0) {
            f_SetActorAnimationIfChanged(actor, 0x20, 4);
            actor->interaction++;
        }
        break;
    case 2:
        if ((actor->sequence)[4] != 0) {
            g_SpawnedPickup_u8Ptr[4] = 2;
            f_StartTombaScriptedAnimation(g_Tomba, 2, 4);
            actor->interaction++;
        }
        break;
    case 3:
        if (actor->animationDone != 1) {
            return 0;
        }
        f_SetActorAnimationIfChanged(actor, 0, 4);
        actor->interaction++;
        break;
    case 4:
        one = 1;
        if (!(g_PresentationBusyFlags & one)) {
            return one;
        }
        break;
    }
    return 0;
}

extern u8 D_800BFB47;
extern u8 D_8012B3D4[];
extern u8 D_800A3D18_u8;
extern u8 D_8012B400;
extern u8 D_8012B3E4;
extern u8 D_8012B3DC;
extern u8 D_800A3E58_u8;
extern u8 D_8012B394;
void f_UpdateMinerRingState1(Actor *actor) {
    s32 s = actor->subState;
    s32 one = 1;

    switch (s) {
    case 0:
        if (!f_TestAndQueueActorForRender(actor)) {
            return;
        }
        f_AdvanceActorAnimationAndStoreCompletion(actor);
        if (g_ScriptedInteractionMode != 0) {
            return;
        }
        if (!(actor->hitAngle & 2) && actor->behaviour != one) {
            actor->flags = 3;
            actor->step = 0;
            actor->subState = one;
            return;
        }
        if (actor->hitAngle == 3) {
            f_BeginScriptedInteractionAudio(1, 1);
            if (actor->behaviour != 1) {
                f_LoadActorScript(actor, &D_800A3D18_u8);
            } else {
                f_LoadActorScript(actor, &D_8012B400);
            }
            actor->scriptStatus = 2;
            actor->step = 0;
            actor->subState = 2;
        }
        break;
    case 1:
        if (!f_TestAndQueueActorForRender(actor)) {
            return;
        }
        f_AdvanceActorSkeletalAnimation(actor);
        if ((actor->hitAngle & 2) || g_ScriptedInteractionMode != 0) {
            actor->flags = 9;
            f_SetActorAnimationIfChanged(actor, actor->restAnimation, 8);
            actor->subState = 0;
        } else {
            f_UpdateA02BoundedNpcWander(actor);
        }
        break;
    case 2:
        actor->active = one;
        f_QueueClass2Or9ActorForRender(actor);
        f_AdvanceActorAnimationAndStoreCompletion(actor);
        if (actor->scriptStatus == 0xFF) {
            switch (actor->step) {
            case 0:
                actor->dialogue = D_8012B3D4[actor->behaviour * 2];
                if (actor->behaviour != 0) {
                    f_LoadActorScript(actor, &D_8012B3E4);
                } else {
                    f_LoadActorScript(actor, &D_8012B3DC);
                }
                actor->scriptStatus = 2;
                actor->step++;
                break;
            case 1:
                switch (actor->behaviour) {
                case 2:
                    f_LoadActorScript(actor, &D_800A3E58_u8);
                    break;
                case 0:
                    f_LoadActorScript(actor, &D_800A3E58_u8);
                    break;
                case 1:
                    if (D_800BFB47 == 0) {
                        f_LoadActorScript(actor, &D_800A3E58_u8);
                    } else {
                        f_LoadActorScript(actor, &D_8012B394);
                        actor->behaviour = 2;
                    }
                    break;
                }
                actor->scriptStatus = 2;
                actor->step++;
                break;
            case 2:
                actor->subState = 0;
                break;
            }
        }
        f_RunActorScriptInterpreter(actor);
        break;
    }
}

extern u8 D_8012B380[];
void f_UpdateMinerRingActor(Actor *actor) {
    s32 one = 1;
    u8 *g;
    u8 k;

    switch (actor->state) {
    case 0:
        f_InitializeActorScript(actor, D_80139240_u8Array, D_800A3D18_u8Array);
        g = (u8 *)&g_GameState;
        if (!(*(u16 *)(g + 0x5E6) & 4)) {
            actor->behaviour = 0;
        } else if (g[0xCB] != 0xFF) {
            actor->behaviour = one;
        } else {
            actor->behaviour = 2;
        }
        actor->restAnimation = 0;
        f_SetActorAnimation(actor, 0, 0);
        actor->rotY = 0xC02;
        actor->unk14 = D_8012B380;
        actor->contactSide = D_8012B380[0];
        k = D_8012B380[2];
        actor->state++;
        actor->restAnimation = k;
        break;
    case 1:
        f_UpdateMinerRingState1(actor);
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

s32 f_HoldUpMinerRingScriptStep(Actor *actor) {
    Actor *p;

    switch (actor->interaction) {
    case 0:
        p = f_SpawnAreaLinkedItemPickupActor(actor, 0x93);
        if (p != NULL) {
            f_StartTombaScriptedAnimation(g_Tomba, 0xCF, 2);
            g_SpawnedPickup_u8Ptr = p;
            p->unk60 = -0x10;
            p->behaviour = 0;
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

extern u8 D_8012B430[];
extern u8 D_8012B450[];
extern u8 D_8012B460[];
extern u8 D_8012B470[];
void f_UpdateMinerToolsState1(u8 *a) {
    u8 *g;

    switch (a[5]) {
    case 0:
        if (f_TestAndQueueActorForRender(a) == 0 || g_ScriptedInteractionMode != 0) {
            return;
        }
        if (a[0x2B] == 3) {
            a[0] = a[0x2B];
            f_BeginScriptedInteractionAudio(1, 1);
            f_LoadActorScript(a, D_800A3D18_u8Array);
            a[0x70] = 2;
            a[6] = 0;
            a[5]++;
        }
        break;
    case 1:
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        if (a[0x70] == 0xFF) {
            switch (a[6]) {
            case 0:
                switch (D_800BF9F9) {
                case 1:
                case 2:
                case 3:
                    g = (u8 *)&g_GameState;
                    if (!(g[0x191] & 1)) {
                        g[0x191] |= 1;
                        f_LoadActorScript(a, D_8012B430);
                    } else {
                        f_LoadActorScript(a, D_8012B450);
                    }
                    break;
                case 4:
                case 5:
                    f_LoadActorScript(a, D_8012B460);
                    break;
                case 6:
                default:
                    f_LoadActorScript(a, D_8012B470);
                    break;
                }
                a[0x70] = 2;
                a[6]++;
                break;
            case 1:
                *(u16 *)(a + 0x40) = 0x10;
                a[6]++;
                break;
            case 2:
                if (--*(s16 *)(a + 0x40) == 0) {
                    a[0] = 9;
                    a[5] = 0;
                }
                break;
            }
        }
        break;
    }
    f_RunActorScriptInterpreter(a);
    f_AdvanceActorAnimationAndStoreCompletion(a);
}

extern M2C_UNK D_80139240;
void f_UpdateMinerToolsActor(Actor *actor) {
    u8 temp_v1;

    temp_v1 = actor->state;
    switch (temp_v1) {                              /* irregular */
    case 0:
        f_InitializeActorScript(actor, &D_80139240, &D_800A3D18);
        f_SetActorAnimation(actor, 0, 0);
        actor->restAnimation = 0;
        actor->rotY = 0xC00;
        actor->state = (u8) (actor->state + 1);
        return;
    case 1:
        f_UpdateMinerToolsState1(actor);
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

extern u8 D_800E807E;
extern u8 D_8012B4C0[];
u8 *f_SpawnScriptedPresentationActor();
static inline u8 *spawn_inl(Actor *actor, HalfPair *w) {
    u8 *r;

    w[0].hi = 0x375D;
    w[1].hi = -0xDAC;
    w[2].hi = 0x2D82;
    r = f_SpawnTransientEffectAtFixedPosition(0x300, w, 0);
    if (r != NULL) {
        *(u8 **)(r + 0x10) = actor;
        actor->rotY = 0x800;
        actor->velX = 0;
        actor->unk4E = 2;
        actor->unk50 = w[1].hi;
        return r;
    }
    return NULL;
}
/* Scene of an actor that Tomba watches with others (progress in D_800BFA03, camera at +0x64): a[5] 0 waits
 * for step 8, 1 the actor arrives and falls on it, 2 it floats up and out of sight. */
void f_UpdateMinerMachineRepairScene(u8 *a) {
    u8 *e = g_CameraState_u8Array;
    u8 *p;
    u8 *q;
    u8 *r;
    u8 *s;
    u8 *e2;
    Actor *r1;
    u16 m;
    s32 k;
    u16 d;
    HalfPair v[3];
    HalfPair w[3];

    switch (a[5]) {
    case 0:
        if (D_800BFA03 == 8) {
            e[0x64] = 8;
            a[0x70] = 2;
            a[6] = 0;
            a[5]++;
        }
        break;
    case 1:
        /* each step waits for the script or for the progress byte */
        switch (a[6]) {
        case 0:
            f_SetCameraFocusPosition(a + 0x2C);
            if (a[0x70] == 0xFF) {
                e[0x64] = 7;
                D_800BFA03 = 9;
                *(u8 **)(a + 0x10) = NULL;
                a[6]++;
            }
            break;
        case 1:
            if (D_800BFA03 == 0xA) {
                r1 = f_SpawnScriptedPresentationActor(5, 0xA, 0);
                *(u8 **)(a + 0x10) = r1;
                if (r1 != NULL) {
                    a[6]++;
                }
            }
        case 2:
            if (a[0x70] == 0xFF) {
                q = *(u8 **)(a + 0x10);
                if (q != NULL && q[4] == 2) {
                    q[4] = 3;
                    D_800BFA03 = 0xB;
                    a[6]++;
                    break;
                }
                f_LoadActorScript(a, D_8012B4C0);
                a[0x70] = 2;
            }
            break;
        case 3:
            /* the thing that comes flying */
            if (D_800BFA03 == 0xC) {
                *(u8 **)(a + 0x10) = r = spawn_inl(a, w);
                if (r != NULL) {
                    a[6]++;
                }
            }
            break;
        case 4:
            if (S16_AT(*(u8 **)(a + 0x10), 0x2C) < 0x2CED) {
                D_800BFA03 = 0xD;
                a[6]++;
            }
        case 5: /* It comes nearer, faster and faster. */
            p = *(u8 **)(a + 0x10);
            U16_AT(a, 0x48) += U16_AT(a, 0x4E);
            if (S16_AT(a, 0x48) >= 0x30) {
                S16_AT(a, 0x48) = 0x30;
            }
            U16_AT(p, 0x2C) -= U16_AT(a, 0x48);
            d = U16_AT(p, 0x2C) - U16_AT(a, 0x2E);
            /* It hits: everybody looks at it. */
            if ((s16)d < 0x3D) {
                s = g_CurrentScriptActor_s8Array;
                S16_AT(s, 0x56) = ratan2(S16_AT(s, 0x36) - S16_AT(a, 0x36), S16_AT(a, 0x2E) - S16_AT(s, 0x2E)) & 0xFFF;
                g_Tomba_yaw = ratan2(g_TombaZ_s8Array - S16_AT(a, 0x36), S16_AT(a, 0x2E) - g_TombaX_s8Array) & 0xFFF;
                D_800E807E = 1;
                S16_AT(a, 0x40) = 0xF;
                f_SpawnMovingTransientEffectAtFixedPosition(2, a + 0x2C, -0x50, a + 0x54);
                f_PlaySoundEffectWithPitchOffset(0x8D, 0);
                (*(u8 **)(a + 0x14))[5]++;
                a[6]++;
                d = 0x3C;
            }
            U16_AT(p, 0x2E) = U16_AT(a, 0x50) + (rsin((s16)(d * 2)) >> 5);
            break;
        case 6: /* both go on, going up */
            e2 = g_CameraState_u8Array;
            if (e2[0x76] != 0) {
                if (S16_AT(a, 0x40) != 0) {
                    U16_AT(a, 0x40)--;
                } else {
                    e2[0x76] = 0;
                }
            }
            U16_AT(a, 0x32) -= 8;
            U16_AT(a, 0x58) += 0x40;
            U16_AT(a, 0x2E) -= U16_AT(a, 0x48);
            /* far enough */
            if (S16_AT(a, 0x2E) < 0x251D) {
                D_800BFA03 = 0xE;
                U16_AT(a, 0x50) = U16_AT(*(u8 **)(a + 0x10), 0x2E);
                S16_AT(a, 0x4A) = 0;
                S16_AT(a, 0x44) = 0;
                a[6] = 0;
                a[5]++;
            }
            break;
        }
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        break;
    case 2: /* it floats up and down */
        k = a[6];
        p = *(u8 **)(a + 0x10);
        switch (k) {
        case 0:
            m = g_FrameCounter;
            U16_AT(a, 0x44) += 0x40;
            if (!(m & 0x3F)) {
                f_PlaySoundEffectWithPitchOffset(0x8E, 0);
            }
            U16_AT(p, 0x2E) = U16_AT(a, 0x50) + (rsin(S16_AT(a, 0x44)) >> 7);
            /* and leaves upwards */
            if (D_800BFA03 == 0x11) {
                S16_AT(a, 0x4A) = 0;
                S16_AT(a, 0x50) = 2;
                e[0x64] = 8;
                v[0].hi = U16_AT(p, 0x2C);
                v[1].hi = U16_AT(p, 0x2E);
                v[2].hi = U16_AT(p, 0x30);
                f_SetCameraFocusPosition(v);
                f_PlaySoundEffectWithPitchOffset(0x8F, 0);
                a[6]++;
            }
            break;
        case 1:
            U16_AT(a, 0x4A) += U16_AT(a, 0x50);
            U16_AT(p, 0x2E) -= U16_AT(a, 0x4A);
            if (S16_AT(p, 0x2E) < -0x1067) {
                S16_AT(p, 0x2E) = -0x1068;
                S16_AT(a, 0x40) = 0x14;
                a[6]++;
            }
            v[0].hi = U16_AT(p, 0x2C);
            v[1].hi = U16_AT(p, 0x2E) + 0xC8;
            v[2].hi = U16_AT(p, 0x30);
            f_SetCameraFocusPosition(v);
            break;
        case 2:
            /* an effect where it was */
            if (--S16_AT(a, 0x40) == 0) {
                f_PlaySoundEffectWithPitchOffset(0x90, 0);
                S16_AT(a, 0x40) = 0x28;
                p[4] = 2;
                p[5] = 0;
                a[6]++;
            }
            break;
        case 3:
            if (--S16_AT(a, 0x40) == 0) {
                D_800BFA03 = 0x12;
                a[6] = 0;
                a[5]++;
            }
            break;
        }
        break;
    }
    f_RunActorScriptInterpreter(a);
    f_AdvanceActorAnimationAndStoreCompletion(a);
}

void f_UpdateTabbyHouseResidentActor();
void *f_SpawnTabbyHouseResidentActor(void) {
    void *temp_v0;

    temp_v0 = f_AllocateActorRecordByType(3, 9, 0);
    S8_AT(temp_v0, 2) = 0x15;
    S8_AT(temp_v0, 3) = 7;
    M2C_FIELD(temp_v0, M2C_UNK **, 0x1C) = (M2C_UNK *)f_UpdateTabbyHouseResidentActor;
    S16_AT(temp_v0, 0x2E) = 0x38A4;
    S16_AT(temp_v0, 0x32) = -0xD0C;
    S16_AT(temp_v0, 0x36) = 0x2D8A;
    S32_AT(temp_v0, 0x14) = f_SpawnCoalMiningTownScenePropActorTypeC(temp_v0);
    return temp_v0;
}

extern M2C_UNK D_8012B490;
void f_UpdateMinerMachineRepairActor(Actor *actor) {
    u8 temp_v1;

    temp_v1 = actor->state;
    switch (temp_v1) {                              /* irregular */
    case 0:
        f_InitializeActorScript(actor, &D_80139240, &D_8012B490);
        f_SetActorAnimation(actor, 0x10, 0);
        actor->restAnimation = 0;
        actor->rotY = 0x800;
        actor->state = (u8) (actor->state + 1);
        return;
    case 1:
        f_UpdateMinerMachineRepairScene(actor);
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

extern u8 g_EventLetsGoToTabbysHouse;
#define ANIM_START(a, anim) ({ s32 _r; if (f_TestAndQueueActorForRender(a) && (a)[0x2B] == 3) { f_LoadActorScript(a, anim); (a)[0x70] = 2; _r = 1; } else { _r = 0; } _r; })
extern u8 D_8012B4E0;
void f_UpdateMinerTalk(u8 *a) {
    switch (a[5]) {
    case 0:
        if (!f_TestAndQueueActorForRender(a)) {
            return;
        }
        f_AdvanceActorAnimationAndStoreCompletion(a);
        if (g_ScriptedInteractionMode != 0) {
            return;
        }
        if (a[0x2B] == 3) {
            a[0] = 3;
            f_BeginScriptedInteractionAudio(1, 1);
            f_LoadActorScript(a, &D_800A3D18_u8);
            a[0x70] = 2;
            a[6] = 0;
            a[5]++;
        }
        break;
    case 1:
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        f_AdvanceActorAnimationAndStoreCompletion(a);
        if (a[0x70] == 0xFF) {
            switch (a[6]) {
            case 0:
                if (g_EventTheFuelThatBurnsWell != 0) {
                    if (g_EventTheFuelThatBurnsWell == 0xFF) {
                        a[0x7A] = 0xC;
                    } else {
                        a[0x7A] = 0xB;
                    }
                }
                f_LoadActorScript(a, &D_8012B4E0);
                a[0x70] = 2;
                a[6]++;
                break;
            case 1:
                *(u16 *)(a + 0x40) = 0x10;
                a[6]++;
                break;
            case 2:
                if (--*(s16 *)(a + 0x40) == 0) {
                    a[0] = 9;
                    a[5] = 0;
                }
                break;
            }
        }
        break;
    }
    f_RunActorScriptInterpreter(a);
}

void f_UpdateMinerTalkActor(Actor *actor)
{
    s32 i;

    switch (actor->state) {
    case 0:
        f_InitializeActorScript(actor, D_80139240_u8Array, D_800A3D18_u8Array);
        i = actor->partCount - 1;
        f_SetActorPartModel(*(u8 **)((u8 *)actor + (i << 2) + 0xC0), 0x1B, 4);
        f_SetActorAnimation(actor, 1, 0);
        if (g_EventRemoveAllTheCappers == 0xFF) {
            actor->dialogue = 10;
        } else {
            actor->dialogue = 9;
        }
        actor->restAnimation = 1;
        actor->rotY = 0x400;
        actor->state++;
        break;
    case 1:
        f_UpdateMinerTalk(actor);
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

extern u8 D_8012B504[];
void f_UpdateMinerKilnState1_0(Actor *a);
void f_UpdateMinerKilnState1_1(Actor *a);
void f_UpdateMinerKilnState1_2(Actor *a);
void f_UpdateMinerKilnActor(Actor *actor)
{
    switch (actor->state) {
    case 0:
        f_InitializeActorScript(actor, D_80139240_u8Array, D_8012B504);
        f_SetActorAnimation(actor, 0, 0);
        if (g_EventTheFuelThatBurnsWell < 2) {
            actor->behaviour = 0;
        } else if (g_EventTheFuelThatBurnsWell == 0xFF) {
            actor->behaviour = 2;
        } else {
            actor->behaviour = 1;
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
            f_UpdateMinerKilnState1_0(actor);
            break;
        case 1:
            f_UpdateMinerKilnState1_1(actor);
            break;
        case 2:
            f_UpdateMinerKilnState1_2(actor);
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

extern u8 D_8012B5C8[];
void f_UpdateMinerKilnState1_0(Actor *actor) {
    GameState *g;
    u8 s;

    if (actor->hitAngle == 3) {
        f_LoadActorScript(actor, D_8012B504);
        actor->scriptStatus = 1;
        f_SetActorAnimationIfChanged(actor, 0, 8);
        f_BeginScriptedInteractionAudio(1, 1);
        actor->subState = 1;
    } else {
        g = &g_GameState;
        s = g->pad1[0x19A];
        if (s == 2) {
            g->pad1[0x19A] = 0;
            f_LoadActorScript(actor, D_8012B5C8);
            actor->scriptStatus = 1;
            actor->behaviour = 3;
            actor->subState = s;
        }
    }
}

void f_UpdateMinerKilnState1_1(Actor *actor) {
    if (actor->scriptFlags == 0xFF) {
        f_LoadActorScript(actor, D_8012B5BC[actor->behaviour]);
        f_SetActorAnimationIfChanged(actor, 10, 4);
        actor->scriptStatus = 1;
        actor->subState = 2;
    }
}

void f_UpdateMinerKilnState1_2(Actor *actor) {
    if (actor->scriptFlags == 0xFF) {
        switch (actor->behaviour) {
        case 0:
            g_GameState.pad1[0x90]++;
            actor->behaviour++;
            break;
        case 3:
            actor->state = 3;
            return;
        }
        f_SetActorAnimationIfChanged(actor, 0, 4);
        actor->subState = 0;
        actor->step = 0;
    }
}

extern u8 D_800A3D08;
extern u8 D_8012B670;
/* Runs Gran placement mode 0. It retires the actor while Let's Go to Tabby's House is unstarted and otherwise
 * handles the ordinary contact dialogue and follow-up script. */
void f_RunGranTabbyHouseDialogue(Actor *actor) {
    switch (actor->subState) {
    case 0:
        if (g_EventLetsGoToTabbysHouse == 0xFF) {
            actor->state = 3;
            return;
        }
        if (ANIM_START((u8 *)actor, &D_800A3D08)) {
            actor->step = 0;
            actor->subState++;
        }
        break;
    case 1:
        if (actor->scriptStatus == 0xFF) {
            if (actor->step == 0) {
                f_LoadActorScript(actor, &D_8012B670);
                actor->scriptStatus = 2;
                actor->step++;
            } else {
                actor->subState = 0;
            }
        }
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        break;
    }
    if (actor->active != 0) {
        f_RunActorScriptInterpreter(actor);
        f_AdvanceActorAnimationAndStoreCompletion(actor);
    }
}

extern u8 D_800A3CF0;
extern u8 D_8012B688;
extern u8 D_8012B7E0;
extern u8 D_8012B8A8;
extern u8 D_8012B918;
s32 f_SnapActorToFloorByVerticalSweep(Actor *a);
/* Runs the initial mode-1 Gran sequence at the end-of-pipe area: marks the local cutscene state, relocates
 * Gran, completes Let's Go to Tabby's House through script, and selects the Bury It in the Sand continuation. */
void f_RunGranEndOfPipeArrivalSequence(Actor *actor) {
    switch (actor->subState) {
    case 0:
        if (g_ScriptedInteractionMode == 0) {
            g_GameState.pad1[0x190] |= 2;
            f_BeginScriptedInteractionAudio(1, 1);
            f_LoadActorScript(actor, &D_800A3CF0);
            actor->scriptStatus = 2;
            actor->step = 0;
            actor->subState++;
        }
        break;
    case 1:
        if (actor->step >= 2) {
            actor->active = 1;
            f_QueueClass2Or9ActorForRender(actor);
        }
        if (actor->scriptStatus == 0xFF) {
            switch (actor->step) {
            case 0:
                f_LoadActorScript(actor, &D_8012B688);
                break;
            case 1:
                actor->x = 0x2C24;
                actor->y = -0x1011;
                actor->z = 0x2648;
                actor->rotY = 0;
                f_SnapActorToFloorByVerticalSweep(actor);
                f_LoadActorScript(actor, &D_8012B7E0);
                break;
            case 2:
                if (g_EventBuryItInTheSand == 0xFF) {
                    actor->radius = 0x5A;
                    actor->width = 0xB4;
                    f_LoadActorScript(actor, &D_8012B8A8);
                } else {
                    f_LoadActorScript(actor, &D_8012B918);
                }
                break;
            case 3:
                if (g_EventBuryItInTheSand == 0xFF) {
                    actor->state = 2;
                } else {
                    actor->unkBF = 1;
                    actor->subState = 0;
                }
                break;
            }
            actor->scriptStatus = 2;
            actor->step++;
        }
        break;
    }
    f_RunActorScriptInterpreter(actor);
    f_AdvanceActorAnimationAndStoreCompletion(actor);
}

extern u8 D_8012B650;
extern u8 D_8012B944;
extern u8 D_8012B994;
static inline s32 func_80120A3C_start(Actor *actor) {
    if (f_TestAndQueueActorForRender(actor) && actor->hitAngle == 3) {
        f_LoadActorScript(actor, &D_8012B650);
        actor->scriptStatus = 2;
        return 1;
    }
    return 0;
}
/* Runs Gran's mode-1 interaction after the arrival sequence, selecting its dialogue and continuation from
 * Bury It in the Sand event state. */
void f_RunGranBuryItInTheSandFollowup(Actor *actor) {
    switch (actor->subState) {
    case 0:
        if (func_80120A3C_start(actor)) {
            f_BeginScriptedInteractionAudio(1, 3);
            actor->step = 0;
            actor->subState++;
        }
        break;
    case 1:
        if (actor->scriptStatus == 0xFF) {
            switch (actor->step) {
            case 0:
                if (g_EventBuryItInTheSand == 0xFF) {
                    f_LoadActorScript(actor, &D_8012B944);
                } else {
                    f_LoadActorScript(actor, &D_8012B994);
                }
                actor->scriptStatus = 2;
                actor->step++;
                break;
            case 1:
                if (g_EventBuryItInTheSand == 0xFF) {
                    actor->radius = 0x5A;
                    actor->unkBF = 0;
                    actor->width = 0xB4;
                    f_LoadActorScript(actor, &D_8012B8A8);
                    actor->scriptStatus = 2;
                    actor->step = 3;
                    actor->subState = 1;
                } else {
                    actor->subState = 0;
                }
                break;
            }
        }
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        break;
    }
    if (actor->active != 0) {
        f_RunActorScriptInterpreter(actor);
        f_AdvanceActorAnimationAndStoreCompletion(actor);
    }
}

extern u8 D_8012B9F8;
/* Runs Gran placement mode 2 as a one-shot contact conversation and retires the actor after its second
 * script. The exact story transition represented by this placement remains unconfirmed. */
void f_RunGranMode2DepartureSequence(Actor *actor) {
    switch (actor->subState) {
    case 0:
        if (ANIM_START((u8 *)actor, &D_8012B650)) {
            f_BeginScriptedInteractionAudio(1, 3);
            actor->subState++;
        }
        break;
    case 1:
        if (actor->scriptStatus == 0xFF) {
            f_LoadActorScript(actor, &D_8012B9F8);
            actor->scriptStatus = 2;
            actor->subState++;
        }
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        break;
    case 2:
        if (actor->scriptStatus == 0xFF) {
            actor->state = 2;
        }
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        break;
    }
    if (actor->active != 0) {
        f_RunActorScriptInterpreter(actor);
        f_AdvanceActorAnimationAndStoreCompletion(actor);
    }
}

s32 f_RailRepairDustScriptStep(u8 *a) {
    s16 v[6];
    s32 i;
    s32 r;
    s32 k;

    switch (a[0x78]) {
    case 0:
        if (*(u16 *)(*(u8 **)(a + 0x38) + 4) == 0) {
            break;
        }
        D_800E807E = 1;
        f_PlaySoundEffect(0x80, -8, 0x1E);
        D_800BFA03 = 3;
        *(s16 *)(a + 0x72) = 0;
        a[0x78]++;
        break;
    case 1:
        if ((*(u16 *)(a + 0x72))++ & 1) {
            break;
        }
        v[1] = 0x2E6E;
        v[3] = -0xC80;
        v[5] = 0x2D7E;
        i = (rand() + 2) & 3;
        k = 0x100;
        while (--i != -1) {
            r = rand() & 0xFF;
            r = r * r / k;
            if (rand() & 1) {
                r = -r;
            }
            v[1] += r;
            r = rand() & 0xFF;
            r = r * r / k;
            if (rand() & 1) {
                r = -r;
            }
            v[5] += r;
            v[3] -= rand() & 0x1F;
            f_SpawnTransientEffectAtFixedPosition(0, v, -0x1E);
        }
        if (*(s16 *)(a + 0x72) < 0x18) {
            break;
        }
        D_800E807E = 0;
        a[0x78]++;
        break;
    case 2:
        if (D_800BFA03 == 4) {
            return 1;
        }
        break;
    }
    return 0;
}

extern u8 D_8012BBFC;
extern u8 D_8012BCD4;
extern u8 D_8012BD54;
extern u8 D_8012BD74;
extern u8 D_8012BDC4;
extern u8 D_8012BE74;
void f_SpawnBlueMineCartActor(Actor *arg0, s8 arg1);
void *f_SpawnTabbyHouseResidentActor(void);
static inline void func_80120F70_aim(Actor *actor, Tomba *tomba, s32 z, s32 x) {
    Actor *o = g_CurrentScriptActor_s8Array;

    f_StepActorYawTowardAngle(actor, (s16)ratan2(actor->z - z, x - actor->x), 0x120);
    f_StepActorYawTowardAngle(o, (s16)ratan2(o->z - z, x - o->x), 0x120);
    f_StepActorYawTowardAngle(tomba, (s16)ratan2(tomba->z - z, x - tomba->x), 0x120);
}
/* Runs Gran placement mode 3 through a seven-stage scripted scene. It positions Tomba and linked actors,
 * rotates the participants toward one another, consults TrolleyRailRepairCutscene, then retires Gran; the
 * rail-repair label is supported by that state but still needs script-text confirmation. */
void f_RunGranTrolleyRailRepairCutscene(Actor *actor) {
    Tomba *tomba = g_Tomba;
    u8 *q;

    switch (actor->subState) {
    case 0:
        if (ANIM_START((u8 *)actor, &D_800A3CC0_u8)) {
            actor->step = 0;
            actor->subState++;
        }
        break;
    case 1:
        if (actor->scriptStatus == 0xFF) {
            switch (actor->step) {
            case 0:
                f_LoadActorScript(actor, &D_8012BBFC);
                actor->scriptStatus = 2;
                break;
            case 1:
                tomba->x = 0x2C24;
                tomba->y = -0xD0C;
                tomba->z = 0x2EE0;
                actor->unk14 = ((u8 *(*)(u8 *, s32))f_SpawnBlueMineCartActor)(actor, 0);
                f_LoadActorScript(actor, &D_8012BCD4);
                actor->scriptStatus = 2;
                break;
            case 2:
                actor->unk14 = ((u8 *(*)(u8 *))f_SpawnTabbyHouseResidentActor)(actor);
                f_LoadActorScript(actor, &D_8012BD54);
                actor->scriptStatus = 2;
                break;
            case 3:
                f_LoadActorScript(actor, &D_8012BD74);
                actor->scriptStatus = 2;
                break;
            case 4:
                f_LoadActorScript(actor, &D_8012BDC4);
                actor->scriptStatus = 2;
                break;
            case 5:
                actor->radius = 0x1E;
                actor->width = 0x3C;
                f_LoadActorScript(actor, &D_8012BE74);
                actor->scriptStatus = 2;
                break;
            case 6:
                actor->state = 3;
                break;
            }
            actor->step++;
        } else {
            switch (actor->step) {
            case 2:
            case 3:
                q = actor->unk14;
                func_80120F70_aim(actor, tomba, *(s16 *)(q + 0x36), *(s16 *)(q + 0x2E));
                break;
            case 5:
                if (D_800BFA03 < 0xD) {
                    q = *(u8 **)(actor->unk14 + 0x10);
                    func_80120F70_aim(actor, tomba, *(s16 *)(q + 0x30), *(s16 *)(q + 0x2C));
                }
                break;
            }
        }
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        break;
    }
    if (actor->active != 0) {
        f_RunActorScriptInterpreter(actor);
        f_AdvanceActorAnimationAndStoreCompletion(actor);
    }
}

extern u8 D_8012BFA4;
/* Runs Gran placement mode 4 and selects the response portrait/script variant from Bring the Big Sack and
 * Capture Evil Flame Pig event state. */
void f_RunGranLateProgressDialogue(Actor *actor) {
    switch (actor->subState) {
    case 0:
        if (ANIM_START((u8 *)actor, &D_800A3D08)) {
            actor->step = 0;
            actor->subState++;
        }
        break;
    case 1:
        if (actor->scriptStatus == 0xFF) {
            if (actor->step == 0) {
                if (g_GameState.pad1[0x57] == 0) {
                    actor->dialogue = 0x1C;
                } else if (g_GameState.pad1[0x56] != 0xFF) {
                    actor->dialogue = 0x1D;
                } else {
                    actor->dialogue = 0x20;
                }
                f_LoadActorScript(actor, &D_8012BFA4);
                actor->scriptStatus = 2;
                actor->step++;
            } else {
                actor->subState = 0;
            }
        }
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        break;
    }
    if (actor->active != 0) {
        f_RunActorScriptInterpreter(actor);
        f_AdvanceActorAnimationAndStoreCompletion(actor);
    }
}

extern u8 D_80129258[];
s32 f_SnapActorToFloorByVerticalSweep(Actor *a);
/* Main Gran lifecycle in Coal-Mining Town. Placement modes and GranProgress2 select the normal, Deliver to
 * Gran, and late-progression script/animation branches. */
void f_UpdateGranActor(Actor *actor)
{
    switch (actor->state) {
    case 0:
        if (actor->subState == 0) {
            actor->subState++;
            break;
        }
        actor->subState = 0;
        if (f_InitializeMultiPartActorModel(actor, 0xF, g_FileTable[0x5C / 4], D_80129258) != 0) {
            break;
        }
        AS_S32(actor->resource) = g_FileTable[0x38 / 4];
        f_InitializeActorScript(actor, D_80139240_u8Array, D_800A3D18_u8Array);
        actor->restAnimation = 4;
        f_SetActorAnimation(actor, 4, 0);
        actor->renderKind = 0x40;
        actor->flags = 9;
        actor->radius = 0xAA;
        actor->width = 0x154;
        actor->heightOffset = 0xE0;
        actor->rotZ = 0;
        actor->rotX = 0;
        actor->height = 0x180;
        actor->hitAngle = 0;
        actor->onGround = 0;
        switch (actor->subtype) {
        case 0:
            S16_AT(actor, 0x56) = 0x400;
            break;
        case 1:
            S16_AT(actor, 0x56) = 0;
            switch (D_800BF9FA) {
            case 0:
                actor->unkBF = 0;
                break;
            case 1:
                actor->unkBF = 1;
                break;
            }
            f_SpawnGranLinkedActor(actor, 0);
            break;
        case 2:
            S16_AT(actor, 0x56) = 0;
            f_SpawnGranLinkedActor(actor, 1);
            break;
        case 3:
            S16_AT(actor, 0x56) = 0x400;
            f_SetActorAnimation(actor, 0xF, 0);
            actor->restAnimation = 0;
            break;
        case 4:
            S16_AT(actor, 0x56) = 0xC00;
            break;
        }
        f_SnapActorToFloorByVerticalSweep(actor);
        actor->subState = 0;
        actor->state++;
        break;
    case 1:
        switch (actor->subtype) {
        case 0:
            f_RunGranTabbyHouseDialogue(actor);
            break;
        case 1:
            switch (actor->unkBF) {
            case 0:
                f_RunGranEndOfPipeArrivalSequence(actor);
                break;
            case 1:
                f_RunGranBuryItInTheSandFollowup(actor);
                break;
            }
            break;
        case 2:
            f_RunGranMode2DepartureSequence(actor);
            break;
        case 3:
            f_RunGranTrolleyRailRepairCutscene(actor);
            break;
        case 4:
            f_RunGranLateProgressDialogue(actor);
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

s32 f_TiltItemUprightScriptStep(void) {
    u8 *p = PLAYER;

    S16_AT(p, 0x58) += 0x190;
    if (S16_AT(p, 0x58) >= 0xC00) {
        S16_AT(p, 0x58) = 0xC00;
        return 1;
    }
    return 0;
}

s32 f_MoveItemUpScriptStep(void *arg0) {
    void *temp_v1;

    temp_v1 = VOIDP_AT(arg0, 0x14);
    U16_AT(temp_v1, 0x50) = (u16) (U16_AT(temp_v1, 0x50) - 0x96);
    return 1;
}

extern s8 g_CameraYaw[];
extern void *g_SpawnedPickup_voidPtr;
s32 f_HoldUpTrolleyRailScriptStep(Actor *actor) {
    u8 temp_v1;
    void *temp_a0;
    Actor *temp_v0;

    temp_v1 = actor->interaction;
    switch (temp_v1) {                              /* irregular */
    case 0:
        temp_v0 = f_SpawnAreaLinkedItemPickupActor(actor, 0x17);
        AS_VOIDP(actor->unk14) = temp_v0;
        g_SpawnedPickup_voidPtr = temp_v0;
        temp_a0 = AS_VOIDP(actor->unk14);
        if (temp_a0 != NULL) {
            S16_AT(temp_a0, 0x60) = 0x60;
            S16_AT(temp_a0, 0x62) = 0x78;
            S8_AT(temp_a0, 0x5E) = 1;
            U8_AT(temp_a0, 0x5F) = (u8) (U8_AT(temp_a0, 0x5F) | 1);
            actor->interaction = (u8) (actor->interaction + 1);
        }
        return 0;
    case 1:
        S16_AT(AS_VOIDP(actor->unk14), 0x56) = (s16) (-(s32) *((u16 *)g_CameraYaw) & 0xFFF);
        return 1;
    default:
        return 0;
    }
}

extern s32 g_FileTableEntry14;
extern s32 g_FileTableEntry24;
extern s32 g_FileTableEntry25;
extern s32 g_FileTableEntry26;
extern u8 g_EventWheresMySon;
extern u8 D_801292D0[];
extern u8 D_801293C8[];
/* Initializes the shared family/NPC actor and selects model, script, and behavior from Where's My Son and
 * Getwell Plant Heals Wounds event state. */
void f_InitializeWheresMySonAndGetwellPlantActor(Actor *actor) {
    s32 r;

    AS_S32(actor->resource) = g_FileTableEntry14;
    if (actor->subtype == 1) {
        if (g_EventWheresMySon != 0xFF) {
            actor->behaviour = 3;
        } else {
            actor->behaviour = 5;
        }
        if (f_InitializeMultiPartActorModel(actor, 0xF, g_FileTableEntry24, D_801292D0) != 0) {
            return;
        }
        f_InitializeActorScript(actor, D_80139240_u8Array, D_800A3CD0);
        f_SetActorAnimation(actor, 0, 0);
        actor->rotY = 0x600;
    } else {
        if (g_GameState.pad1[0x9D] == 0xFF) {
            actor->behaviour = 4;
        } else if (g_GameState.pad1[0x9E] == 0xFF) {
            actor->behaviour = 2;
        } else if (g_GameState.pad1[0x9D] != 0) {
            actor->behaviour = 1;
        } else {
            actor->behaviour = 0;
        }
        if (actor->behaviour < 2) {
            r = f_InitializeMultiPartActorModel(actor, 0xF, g_FileTableEntry26, D_801293C8);
        } else {
            r = f_InitializeMultiPartActorModel(actor, 0xF, g_FileTableEntry25, D_801293C8);
        }
        if (r != 0) {
            return;
        }
        f_InitializeActorScript(actor, D_80139240_u8Array, D_800A3CD0);
        f_SetActorAnimation(actor, 0x23, 0);
        actor->rotY = 0;
    }
    actor->renderKind = 0x40;
    actor->flags = 9;
    actor->rotX = 0;
    actor->rotZ = 0;
    actor->radius = 0x78;
    actor->width = 0xF0;
    actor->heightOffset = 0x78;
    actor->height = 0xF0;
    actor->hitAngle = 0;
    actor->onGround = 0;
    actor->state++;
}

extern void *D_8012C248[];
extern u8 D_800BF9DA;
extern u8 D_8012BFC8[];
/* Selects and starts the shared NPC dialogue branch, coordinating the Getwell Plant progress handoff and
 * behavior-specific scripts. */
void f_BeginWheresMySonOrGetwellPlantDialogue(Actor *actor) {
    u8 *g;

    if (actor->hitAngle == 3) {
        switch (actor->behaviour) {
        case 2:
            D_800BF9DA = 1;
        case 0:
            f_LoadActorScript(actor, D_8012BFC8);
            actor->scriptStatus = 1;
            actor->subState = 1;
            break;
        case 1:
        case 4:
        case 5:
            f_LoadActorScript(actor, D_800A3CC0);
            actor->scriptStatus = 1;
            actor->subState = 1;
            break;
        case 3:
            f_LoadActorScript(actor, D_8012C248[actor->behaviour]);
            actor->scriptStatus = 1;
            actor->subState = 2;
            D_800BF9DA = 2;
            break;
        default:
            actor->scriptStatus = 1;
            actor->subState = 1;
            break;
        }
    } else {
        g = (u8 *)&g_GameState;
        if (g[0x16A] == 1) {
            f_LoadActorScript(actor, D_8012C248[actor->behaviour]);
            actor->scriptStatus = 1;
            actor->subState = 2;
            g[0x16A] = 2;
        } else if (g[0x16A] == 2) {
            f_LoadActorScript(actor, D_8012BFC8);
            actor->scriptStatus = 1;
            actor->subState = 1;
        }
    }
}

void f_LoadWheresMySonOrGetwellPlantResponseScript(Actor *a);
void f_CompleteWheresMySonOrGetwellPlantResponse(Actor *a);
/* Main lifecycle for the shared Coal-Mining Town actor used by Where's My Son and Getwell Plant Heals Wounds
 * placement modes. */
void f_UpdateWheresMySonAndGetwellPlantActor(Actor *actor) {
    switch (actor->state) {
    case 0:
        f_InitializeWheresMySonAndGetwellPlantActor(actor);
        break;
    case 1:
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        f_RunActorScriptInterpreter(actor);
        f_AdvanceActorAnimationAndStoreCompletion(actor);
        switch (actor->subState) {
        case 0:
            f_BeginWheresMySonOrGetwellPlantDialogue(actor);
            break;
        case 1:
            f_LoadWheresMySonOrGetwellPlantResponseScript(actor);
            break;
        case 2:
            f_CompleteWheresMySonOrGetwellPlantResponse(actor);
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

/* Loads the response script indexed by pickup behavior for the shared Where's My Son / Getwell Plant actor,
 * then advances the interaction to its completion phase. */
void f_LoadWheresMySonOrGetwellPlantResponseScript(Actor *actor)
{
    if (actor->scriptFlags == 0xFF) {
        f_LoadActorScript(actor, D_8012C248[actor->behaviour]);
        actor->scriptStatus = 1;
        actor->subState = 2;
    }
}

/* Completes the shared Where's My Son / Getwell Plant response state, advances or clears its behavior phase,
 * resets GetwellPlantProgressUnknown for behavior 3, and returns the interaction to idle. */
void f_CompleteWheresMySonOrGetwellPlantResponse(Actor *actor) {
    if (actor->scriptFlags == 0xFF) {
        switch (actor->behaviour) {
        case 3:
            D_800BF9DA = 0;
        case 2:
            actor->behaviour += 2;
            break;
        case 0:
            actor->behaviour = 1;
            break;
        }
        actor->subState = 0;
    }
}

extern u8 D_801291D8[];
extern u8 D_8012C278;
void f_InitializeChefActor(Actor *actor) {
    if (f_InitializeMultiPartActorModel(actor, 0x10, g_FileTable[0x58 / 4], D_801291D8) == 0) {
        { s32 i = actor->partCount - 1; f_SetActorPartModel(*(u8 **)((u8 *)actor + (i << 2) + 0xC0), 0x1B, 5); }
        AS_S32(actor->resource) = g_FileTable[0x38 / 4];
        f_InitializeActorScript(actor, D_80139240_u8Array, &D_8012C278);
        f_SetActorAnimation(actor, 3, 0);
        actor->rotY = 0x800;
        actor->flags = 9;
        actor->radius = 0xAA;
        actor->width = 0x154;
        actor->heightOffset = 0x78;
        actor->height = 0xF0;
        actor->rotX = 0;
        actor->rotZ = 0;
        actor->renderKind = 0;
        actor->hitAngle = 0;
        actor->onGround = 0;
        actor->timer = 0x1E;
        actor->state++;
        if (g_GameState.pad1[0x94] == 0xFF) {
            actor->behaviour = 3;
        } else if (g_GameState.pad1[0x1AD] != 0) {
            actor->behaviour = 1;
        } else {
            actor->behaviour = 0;
        }
    }
}

extern u8 D_8012C298;
s32 f_SelectDishByIngredient(Actor *a);
u8 *f_SpawnAreaLinkedItemPickupActor();
void f_UpdateChefState1_0(u8 *a) {
    u8 *g;
    Actor *p;

    switch (a[0x2B]) {
    case 2:
        g = g_SceneState_u8Array;
        if (g[2] == 1 && f_SelectDishByIngredient(a)) {
            p = f_SpawnAreaLinkedItemPickupActor(a, g[3]);
            *(u8 **)(g + 0x3C) = p;
            if (p != NULL) {
                p->behaviour = 0;
            }
            f_LoadActorScript(a, &D_8012C298);
    case 3:
            *(s16 *)(a + 0x80) = 0;
            *(s16 *)(a + 0x82) = 0;
            a[0x70] = 1;
            a[5] = 1;
            return;
        }
    default:
        if (--*(s16 *)(a + 0x40) == 0) {
            switch (a[6]) {
            case 0:
                f_SetActorAnimationIfChanged(a, 0x17, 0xC);
                a[6]++;
                break;
            case 1:
                f_SetActorAnimationIfChanged(a, 3, 0xC);
                a[6] = 0;
                break;
            }
            *(s16 *)(a + 0x40) = (rand() & 0xFF) + 0x1E;
        }
    }
}

extern u8 D_800BFA1E;
void f_PlaySequenceCueSound(Actor *arg0);
void f_PlaySequenceCueSound2(Actor *arg0);
void f_UpdateChefState1_2(Actor *actor) {
    if (actor->scriptFlags == 0xFF) {
        switch (actor->behaviour) {
        case 0:
            D_800BFA1E = 1;
        case 2:
            actor->behaviour++;
            break;
        case 1:
        case 3:
            break;
        default:
            f_AddItemWithoutMessage(actor->unk60, 1);
            if (g_GameState.pad1[0x94] == 0xFF) {
                actor->behaviour = 3;
            } else {
                g_GameState.pad1[0x1AD] = 1;
                actor->behaviour = 1;
            }
            break;
        }
        f_LoadActorScript(actor, &D_8012C278);
        actor->radius = 0xAA;
        actor->width = 0x154;
        actor->subState = 0;
        actor->step = 0;
    } else if (actor->scriptFlags == 0) {
        actor->scriptStatus = 1;
        actor->step++;
    }
    switch (actor->behaviour) {
    case 0:
        if (actor->step == 0) {
            f_PlaySequenceCueSound(actor);
        }
        break;
    case 2:
        if (actor->step == 1) {
            f_PlaySequenceCueSound2(actor);
        }
        break;
    }
}

void f_UpdateChefMainActor(Actor *actor) {
    switch (actor->state) {
    case 0:
        f_InitializeChefActor(actor);
        break;
    case 1:
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        f_RunActorScriptInterpreter(actor);
        f_AdvanceActorAnimationAndStoreCompletion(actor);
        switch (actor->subState) {
        case 0:
            f_UpdateChefState1_0(actor);
            break;
        case 1:
            f_UpdateChefState1_1(actor);
            break;
        case 2:
            f_UpdateChefState1_2(actor);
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

void f_UpdateChefState1_1(Actor *actor) {
    if (actor->scriptFlags == 0xFF) {
        f_LoadActorScript(actor, D_8012C580[actor->behaviour]);
        actor->scriptStatus = 1;
        actor->timer = 1;
        actor->subState = 2;
        actor->step = 0;
    }
}

s32 f_PlaceServedDishScriptStep(void) {
    u8 *p = PLAYER;

    if (p != NULL) {
        p[5] = 1;
        S16_AT(p, 0x2E) = 0x22C4;
        S16_AT(p, 0x32) = -0xAF0;
        S16_AT(p, 0x60) = 0;
        S16_AT(p, 0x36) = 0x1EBE;
        return 1;
    }
    return 0;
}

/* Plays a sound each time the animation raises its cue. */
void f_PlaySequenceCueSound(Actor *actor) {
    if (actor->timer != 0) {
        if (U16_AT(actor->sequence, 4) != 0) {
            f_PlaySoundEffect(0xA, -3, 0);
            actor->timer = 0;
        }
    } else if (U16_AT(actor->sequence, 4) == 0) {
        actor->timer = 1;
    }
}

/* Plays a sound each time the animation raises its cue. */
void f_PlaySequenceCueSound2(Actor *actor) {
    if (actor->timer != 0) {
        if (U16_AT(actor->sequence, 2) != 0) {
            f_PlaySoundEffect(0x33, 0xC, 0);
            actor->timer = 0;
        }
    } else if (U16_AT(actor->sequence, 2) == 0) {
        actor->timer = 1;
    }
}

s32 f_SelectDishByIngredient(Actor *actor) {
    u8 *g = g_SceneState_u8Array;

    actor->unk60 = g[3];
    switch (g[3]) {
    case 0x7B:
        actor->behaviour = 2;
        actor->unk60 = 0x66;
        break;
    case 0x78:
        actor->behaviour = 2;
        actor->unk60 = 0x67;
        break;
    case 0x7E:
        actor->behaviour = 2;
        actor->unk60 = 0x68;
        break;
    case 0x79:
        actor->behaviour = 4;
        break;
    case 0x7A:
        actor->behaviour = 5;
        break;
    case 0x77:
        actor->behaviour = 6;
        break;
    case 0x7C:
        actor->behaviour = 7;
        break;
    case 0x7D:
        actor->behaviour = 8;
        break;
    default:
        actor->unk60 = -1;
        return 0;
    }
    return 1;
}

s32 f_HoldUpDishScriptStep(Actor *actor) {
    Actor *p = f_SpawnAreaLinkedItemPickupActor(actor, actor->unk60);

    PLAYER = p;
    if (p != NULL) {
        p->behaviour = 2;
        p->contactSide |= 1;
        return 1;
    }
    return 0;
}

extern u8 D_8012C67C[];
void f_UpdateWanderingMole(Actor *actor) {
    s32 s;
    s32 one;
    u8 k;

    if (g_InsideWeaponlessInterior == 0) {
        actor->state = 3;
        return;
    }
    s = actor->subState;
    one = 1;
    switch (s) {
    case 0:
        k = D_8012C67C[0];
        actor->unk14 = D_8012C67C;
        actor->restAnimation = 0xF;
        actor->contactSide = k;
        actor->subState++;
    case 1:
        if (!f_TestAndQueueActorForRender(actor)) {
            break;
        }
        f_AdvanceActorSkeletalAnimation(actor);
        if (g_ScriptedInteractionMode != 0) {
            break;
        }
        if (!(actor->hitAngle & 2)) {
            actor->step = 0;
            actor->subState = 3;
        }
        if (actor->hitAngle == 3) {
            f_BeginScriptedInteractionAudio(1, 1);
            actor->step = 0;
            actor->subState++;
        }
        break;
    case 2:
        if (f_RunTabbyHouseResidentConversation(actor)) {
            actor->subState = one;
        }
        break;
    case 3:
        if (!f_TestAndQueueActorForRender(actor)) {
            break;
        }
        f_AdvanceActorSkeletalAnimation(actor);
        if ((actor->hitAngle & 2) || g_ScriptedInteractionMode != 0) {
            if (actor->animation != 0x14) {
                f_SetActorAnimationIfChanged(actor, actor->restAnimation, 4);
            }
            actor->subState = one;
            break;
        }
        f_UpdateA02BoundedNpcWander(actor);
        if (actor->step == 3 && !(g_FrameCounter & 0x1F) && !(rand() & 3)) {
            f_SetActorAnimationIfChanged(actor, 0x14, 4);
        }
        break;
    }
}

extern u8 D_8012C690;
void f_UpdateTalkingMole(Actor *actor) {
    switch (actor->subState) {
    case 0:
        if (f_TestAndQueueActorForRender(actor) && actor->hitAngle == 3) {
            f_BeginScriptedInteractionAudio(1, 1);
            f_LoadActorScript(actor, &D_800A3D18_u8);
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
                if (g_GameState.pad1[0xB4] != 0xFF) {
                    actor->dialogue = 0x1E;
                } else if (g_GameState.pad1[0x56] != g_GameState.pad1[0xB4]) {
                    actor->dialogue = 0x1F;
                } else {
                    actor->dialogue = 0x21;
                }
                f_LoadActorScript(actor, &D_8012C690);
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
}

extern u8 D_80129348[];
extern u8 D_8012C5A4[];
s32 f_SnapActorToFloorByVerticalSweep(Actor *a);
void f_UpdateMoleActor(Actor *actor)
{
    switch (actor->state) {
    case 0:
        if (actor->subState == 0) {
            actor->subState++;
            break;
        }
        actor->subState = 0;
        if (f_InitializeMultiPartActorModel(actor, 0xF, g_FileTable[0x48 / 4], D_80129348) != 0) {
            break;
        }
        AS_S32(actor->resource) = g_FileTable[0x38 / 4];
        f_InitializeActorScript(actor, D_80139240_u8Array, D_800A3D18_u8Array);
        actor->renderKind = 0x40;
        actor->flags = 9;
        actor->radius = 0xAA;
        actor->width = 0x154;
        actor->heightOffset = 0x90;
        actor->height = 0xF0;
        actor->hitAngle = 0;
        actor->onGround = 0;
        actor->rotZ = 0;
        actor->rotY = 0;
        actor->rotX = 0;
        switch (actor->subtype) {
        case 0:
            POS_X(actor) = 0x266A0000;
            POS_Y(actor) = 0xF8F80000;
            POS_Z(actor) = 0x28DE0000;
            actor->restAnimation = 0;
            actor->rotY = 0x400;
            break;
        case 1:
            actor->restAnimation = 0xF;
            actor->rotY = 0x400;
            break;
        case 2:
            actor->restAnimation = 0;
            actor->rotY = 0xC00;
            break;
        }
        f_SnapActorToFloorByVerticalSweep(actor);
        f_SetActorAnimation(actor, actor->restAnimation, 0);
        actor->state++;
        break;
    case 1:
        switch (actor->subtype) {
        case 0:
            switch (actor->subState) {
            case 0:
                f_LoadActorScript(actor, D_8012C5A4);
                actor->scriptStatus = 2;
                actor->subState++;
                break;
            case 1:
                if (actor->scriptStatus == 0xFF) {
                    actor->subtype = 1;
                    actor->subState = 0;
                }
                break;
            }
            actor->active = 1;
            f_QueueClass2Or9ActorForRender(actor);
            f_RunActorScriptInterpreter(actor);
            f_AdvanceActorAnimationAndStoreCompletion(actor);
            break;
        case 1:
            f_UpdateWanderingMole(actor);
            break;
        case 2:
            f_UpdateTalkingMole(actor);
            break;
        }
        if (actor->active != 0) {
            f_UpdateActorScaledOffsetModelTransforms(actor);
        }
        actor->hitAngle = 0;
        actor->onGround = 0;
        break;
    case 2:
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

void f_UpdateMoleActor();
void f_SpawnMoleActor(s32 arg0, s8 arg1) {
    void *temp_v0;

    temp_v0 = f_AllocateActorRecordByType(3, 9, 0);
    S8_AT(temp_v0, 2) = 0x1D;
    S8_AT(temp_v0, 3) = arg1;
    M2C_FIELD(temp_v0, M2C_UNK **, 0x1C) = (M2C_UNK *)f_UpdateMoleActor;
    U8_AT(temp_v0, 0x28) = (u8) (U8_AT(temp_v0, 0x28) | 0x80);
}

s32 f_WalkMoleToTombaScriptStep(Actor *actor) {
    u8 *t = g_CurrentScriptActor_s8Array;
    s16 v[6];

    switch (actor->interaction) {
    case 0:
        v[1] = 0x24A4;
        v[3] = S16_AT(t, 0x32);
        v[5] = S16_AT(t, 0x36);
        f_SetScriptActorInteractionOffset(actor, 1, v);
        f_SetCurrentScriptActorMode(3);
        actor->interaction++;
        break;
    case 1:
        if (t[3] == 0) {
            return 1;
        }
        break;
    }
    return 0;
}

typedef struct { s16 pad0; s16 x; s16 pad4; s16 y; s16 pad8; s16 z; } V2AC4;
extern u16 D_8012C6A8[];
/* Sand that falls from the conveyor now and then, for the wheelbarrow: subtype 0 creates one every so often, subtype 1 is one of them,
 * which flies, falls, breaks on the ground and disappears. */
void f_UpdateFallingSandActor(u8 *a) {
    s32 s = a[4];
    Actor *p;
    s32 i;
    s32 d;
    s32 e;
    V2AC4 v;
    s32 k;

    switch (s) {
    case 0:
        /* only while the Cappers are there */
        if (g_EventRemoveAllTheCappers != 0xFF) {
            a[4] = 3;
            break;
        }
        a[0xB] = 0x11;
        S16_AT(a, 0x7A) = 0x1000;
        S16_AT(a, 0x7C) = 0xFFF;
        S16_AT(a, 0x7E) = 0x1000;
        a[8] = 0xD0;
        a[4] = 1;
        a[0xD] = 0;
        S16_AT(a, 0x5C) = 0;
        S16_AT(a, 0x54) = 0;
        S16_AT(a, 0x56) = 0;
        S16_AT(a, 0x58) = 0;
        a[0x47] = 0;
        S16_AT(a, 0x80) = 0x50;
        S16_AT(a, 0x82) = 0xA0;
        S16_AT(a, 0x84) = 0x50;
        S16_AT(a, 0x86) = 0x50;
        VOIDP_AT(a, 0x3C) = g_FileTableEntry10;
        f_StartActorTimedFrameSequence(a, D_80139100, 0x15);
        S16_AT(a, 0x42) = 0xA;
        break;
    case 1:
        /* the one that throws */
        if (a[3] == 0) {
            if (a[5] == 0) {
                U16_AT(a, 0x40) = D_8012C6A8[rand() & 3];
                a[5]++;
                break;
            }
            if (--S16_AT(a, 0x40) == 0) {
                a[5] = 0;
                p = f_AllocateActor(a, 0, 2, 0x1F);
                if (p != NULL) {
                    p->flags = s;
                    p->x = U16_AT(a, 0x2E);
                    p->y = U16_AT(a, 0x32);
                    p->z = U16_AT(a, 0x36);
                    p->subtype = s;
                    p->callback = f_UpdateFallingSandActor;
                }
            }
            break;
        }
        /* the thing thrown */
        switch (a[5]) {
        case 0: /* flying */
            S16_AT(a, 0x36) -= S16_AT(a, 0x42);
            if (S16_AT(a, 0x36) < 0x3622) {
                a[0x29] = 0;
                S16_AT(a, 0x44) = 0;
                a[5]++;
            }
            break;
        case 1: /* falling */
            f_AdvanceActorTimedFrameSequence(a);
            if (S16_AT(a, 0x42) != 0) {
                S16_AT(a, 0x36) -= S16_AT(a, 0x42);
                S16_AT(a, 0x42)--;
            }
            S16_AT(a, 0x44) += 0x300;
            if (S16_AT(a, 0x44) > 0x3000) {
                S16_AT(a, 0x44) = 0x3000;
            }
            S32_AT(a, 0x30) += S16_AT(a, 0x44) << 8;
            if (S16_AT(a, 0x7C) < 0x1800) {
                S16_AT(a, 0x7C) += 0x66;
            }
            f_UpdateFallingSandState1_1(a);
            /* It hits the ground: four puffs around. */
            if (f_TestActorGroundContactAtCurrentPosition(a) != 0) {
                i = 0;
                S16_AT(a, 0x56) = 0;
                do {
                    i++;
                    d = (rcos(S16_AT(a, 0x56)) * 0x46) >> 12;
                    e = rsin(S16_AT(a, 0x56));
                    S16_AT(a, 0x56) += 0x400;
                    v.x = S16_AT(a, 0x2E) + d;
                    v.y = S16_AT(a, 0x32);
                    v.z = S16_AT(a, 0x36) - ((e * 0x46) >> 12);
                    f_SpawnTransientEffectAtFixedPosition(0, &v, -0x5A);
                } while (i < 4);
                S16_AT(a, 0x40) = 8;
                a[5]++;
            }
            break;
        case 2: /* squashed for eight frames */
            f_AdvanceActorTimedFrameSequence(a);
            if (--S16_AT(a, 0x40) == 0) {
                a[4] = 3;
            }
            S16_AT(a, 0x7A) -= 0x100;
            S16_AT(a, 0x7C) -= 0xCC;
            S16_AT(a, 0x7E) -= 0xCC;
            break;
        }
        f_TestAndQueueActorForRender(a);
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void f_SpawnSandLandingDust(u8 *a) {
    s16 v[6];
    s32 i;
    s32 s, c;

    i = 0;
    S16_AT(a, 0x56) = 0;
    do {
        i++;
        s = (rcos(S16_AT(a, 0x56)) * 70) >> 12;
        c = rsin(S16_AT(a, 0x56));
        S16_AT(a, 0x56) += 0x400;
        v[1] = S16_AT(a, 0x2E) + s;
        v[3] = S16_AT(a, 0x32);
        v[5] = S16_AT(a, 0x36) - ((c * 70) >> 12);
        f_SpawnTransientEffectAtFixedPosition(0, v, -0x5A);
    } while (i < 4);
}

void f_UpdateMachineMaterialPathA(u8 *a) {
    switch (a[5]) {
    case 0:
        U16_AT(a, 0x44) += 0x180;
        if (S16_AT(a, 0x44) > 0x1800) {
            U16_AT(a, 0x44) = 0x1800;
        }
        S32_AT(a, 0x30) += S16_AT(a, 0x44) << 8;
        U16_AT(a, 0x2E) += U16_AT(a, 0x4E);
        U16_AT(a, 0x32) += U16_AT(a, 0x50);
        if (--S16_AT(a, 0x40) == 0) {
            U16_AT(a, 0x2E) = 0x13F6;
            S16_AT(a, 0x32) = -0xD42;
            f_SpawnTransientEffectAtFixedPosition(0, a + 0x2C, 0);
            a[8] = 0xD0;
            a[5]++;
        }
        break;
    case 1:
        U16_AT(a, 0x36) -= U16_AT(a, 0x42);
        if (S16_AT(a, 0x36) < 0x24FD) {
            a[0x29] = 0;
            U16_AT(a, 0x42) = 10;
            U16_AT(a, 0x44) = 0;
            a[5]++;
        }
        break;
    case 2:
        f_AdvanceActorTimedFrameSequence(a);
        U16_AT(a, 0x36) -= U16_AT(a, 0x42);
        U16_AT(a, 0x44) += 0x300;
        if (S16_AT(a, 0x44) > 0x3000) {
            U16_AT(a, 0x44) = 0x3000;
        }
        S32_AT(a, 0x30) += S16_AT(a, 0x44) << 8;
        if (S16_AT(a, 0x32) >= -0xC39) {
            S16_AT(a, 0x32) = -0xC3A;
            U16_AT(a, 0x42) = 0xF;
            a[5]++;
        }
        break;
    case 3:
        U16_AT(a, 0x32) += (rsin(0x133) * S16_AT(a, 0x42)) >> 12;
        U16_AT(a, 0x2E) -= (rcos(0x133) * S16_AT(a, 0x42)) >> 12;
        if (S16_AT(a, 0x2E) < 0x10E0) {
            U16_AT(a, 0x42) = 5;
            U16_AT(a, 0x44) = 0;
            a[8] = 0;
            a[0x5E] = 1;
            a[5]++;
        }
        break;
    case 4:
        if (S16_AT(a, 0x42) != 0) {
            U16_AT(a, 0x2E) -= U16_AT(a, 0x42);
            U16_AT(a, 0x42)--;
        }
        U16_AT(a, 0x44) += 0x300;
        if (S16_AT(a, 0x44) > 0x3000) {
            U16_AT(a, 0x44) = 0x3000;
        }
        S32_AT(a, 0x30) += S16_AT(a, 0x44) << 8;
        if (S16_AT(a, 0x32) >= -0x64B) {
            U16_AT(a, 0x44) = 0;
            U16_AT(a, 0x40) = 8;
            a[5]++;
        }
        break;
    case 5:
        f_AdvanceActorTimedFrameSequence(a);
        if (--S16_AT(a, 0x40) == 0) {
            if (a[3] == 1) {
                g_SpawnedPickup = 0;
            }
            a[4] = 3;
        }
        U16_AT(a, 0x7A) -= 0x100;
        U16_AT(a, 0x7C) -= 0xCC;
        U16_AT(a, 0x7E) -= 0xCC;
        break;
    }
}

void f_UpdateMachineMaterialPathB(Actor *actor)
{
    u8 *p;

    switch (actor->subState) {
    case 0:
        actor->speed += 0x300;
        if (actor->speed > 0x3000) {
            actor->speed = 0x3000;
        }
        POS_Y(actor) += actor->speed << 8;
        if (actor->y >= -0x98C) {
            actor->y = -0x98D;
            p = f_SpawnTransientEffectAtFixedPosition(0, POS(actor), 0);
            p[0x28] |= 0x80;
            actor->subState++;
        }
        break;
    case 1:
        actor->x += actor->timer2;
        if (actor->x >= 0x2309) {
            actor->onGround = 0;
            actor->speed = 0;
            actor->subState++;
        }
        break;
    case 2:
        actor->z -= actor->timer2;
        if (actor->z < 0x2968) {
            actor->onGround = 0;
            actor->speed = 0;
            actor->subState++;
        }
        break;
    case 3:
        actor->z -= actor->timer2;
        if (actor->timer2 != 0) {
            actor->timer2--;
        }
        actor->speed += 0x300;
        if (actor->speed > 0x3000) {
            actor->speed = 0x3000;
        }
        POS_Y(actor) += actor->speed << 8;
        if (actor->y >= -0x8B0) {
            actor->onGround = 0;
            actor->speed = 0;
            actor->state = 3;
            actor->subState++;
        }
        break;
    }
}

void f_UpdateMachineMaterialActor(Actor *actor) {
    switch (actor->state) {
    case 0:
        actor->renderKind = 0x11;
        S16_AT(actor, 0x7A) = 0x1000;
        S16_AT(actor, 0x7C) = 0x1000;
        S16_AT(actor, 0x7E) = 0x1000;
        S16_AT(actor, 0x80) = 0x32;
        S16_AT(actor, 0x82) = 0x64;
        S16_AT(actor, 0x84) = 0x50;
        S16_AT(actor, 0x86) = 0x50;
        actor->state = 1;
        actor->renderMode = 0;
        S16_AT(actor, 0x5C) = 0;
        S16_AT(actor, 0x54) = 0;
        S16_AT(actor, 0x56) = 0;
        S16_AT(actor, 0x58) = 0;
        actor->unk47 = 0;
        actor->partFrame = 0;
        actor->behaviour = 0;
        actor->resource = g_FileTableEntry10;
        switch (actor->subtype) {
        case 0:
            actor->x = 0x1270;
            actor->y = -0xC80;
            actor->z = 0x33B8;
            f_StartActorTimedFrameSequence(actor, D_80139100, 0x17);
            break;
        case 1:
            actor->x = 0x1270;
            actor->y = -0xC80;
            actor->z = 0x33B8;
            f_StartActorTimedFrameSequence(actor, D_80139100, 4);
            break;
        case 2:
            actor->x = 0x1F57;
            actor->y = -0xD98;
            actor->z = 0x2B3F;
            f_StartActorTimedFrameSequence(actor, D_80139100, 0x17);
            break;
        }
        actor->timer2 = 0xE;
        actor->timer = 0x20;
        actor->speed = -0x1800;
        actor->unk4E = (0x13F6 - actor->x) / 30;
        actor->unk50 = (-0xD52 - actor->y) / 30;
        break;
    case 1:
        switch (actor->subtype) {
        case 0:
        case 1:
            f_UpdateMachineMaterialPathA(actor);
            break;
        case 2:
            if (g_InsideWeaponlessInterior == 0) {
                actor->state = 3;
                return;
            }
            f_UpdateMachineMaterialPathB(actor);
            break;
        }
        f_TestAndQueueActorForRender(actor);
        break;
    case 2:
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

void f_InitializePotterActor(Actor *actor) {
    AS_S32(actor->resource) = g_FileTable[0x38 / 4];
    if (f_InitializeMultiPartActorModel(actor, 0x10, g_FileTable[0x50 / 4], D_80129158) == 0) {
        f_SetActorPartModel(actor->parts[1], 0x14, 0x10);
        { s32 i = actor->partCount - 1; *(s32 *)(*(u8 **)((u8 *)actor + (i << 2) + 0xC0) + 0x40) = 0; }
        f_InitializeActorScript(actor, D_80139240_u8Array, D_800A3CD0);
        f_SetActorAnimation(actor, 0x13, 0);
        if (g_GameState.pad1[0x8E] == 0xFF) {
            f_SetActorAnimation(actor, 2, 0);
            actor->behaviour = 4;
        } else if (g_GameState.pad1[0x8D] == 0xFF) {
            actor->subtype = 1;
            if (g_GameState.itemCounts[0x4A] != 0) {
                actor->behaviour = 3;
            } else {
                actor->behaviour = 2;
            }
        } else if ((g_GameState.pad1[0x8D] & 2) && g_GameState.itemCounts[0x4B] != 0) {
            actor->behaviour = 1;
        } else {
            actor->behaviour = 0;
        }
        actor->flags = 9;
        actor->radius = 0xAA;
        actor->width = 0x154;
        actor->heightOffset = 0xC8;
        actor->rotX = 0;
        actor->rotY = 0;
        actor->rotZ = 0;
        actor->renderKind = 0;
        actor->height = 0x168;
        actor->hitAngle = 0;
        actor->onGround = 0;
        actor->state++;
    }
}

extern u8 D_8012C8BC;
extern u8 D_8012C6BC;
void f_UpdatePotterState1_0(Actor *actor) {
    Actor *p;

    switch (actor->hitAngle) {
    case 2:
        if (g_SceneState_u8Array[2] == 1 && (g_SceneState_u8Array[3] == 0x80 || g_SceneState_u8Array[3] == 0x92 || g_SceneState_u8Array[3] == 0x7F)) {
            actor->unk60 = g_SceneState_u8Array[3];
            p = f_SpawnAreaLinkedItemPickupActor(actor, g_SceneState_u8Array[3]);
            *(u8 **)(g_SceneState_u8Array + 0x3C) = p;
            if (p != NULL) {
                p->behaviour = 0;
            }
            f_LoadActorScript(actor, &D_8012C8BC);
            actor->scriptStatus = 1;
            actor->subState = 4;
        }
        break;
    case 3:
        f_SetActorAnimationIfChanged(actor, 2, 8);
        if (actor->behaviour == 4) {
            f_LoadActorScript(actor, &D_800A3D08);
        } else {
            if (actor->behaviour == 3) {
                f_BeginScriptedInteractionAudio(1, 3);
            } else {
                f_BeginScriptedInteractionAudio(1, 1);
            }
            f_LoadActorScript(actor, &D_8012C6BC);
        }
        actor->scriptStatus = 1;
        actor->subState = 1;
        break;
    }
}

extern u8 D_800BFAFE;
extern void *D_8012C914_voidPtrArray[];
void f_UpdatePotterState1_2_1(Actor *arg0);
void f_UpdatePotterState1_2(Actor *actor) {
    s32 n = 0;

    if (actor->scriptFlags == 0xFF) {
        switch (actor->behaviour) {
        case 0: {
            u8 *g = (u8 *)&g_GameState;
            g[0x8E] |= 2;
            if (g[0x28F] != 0) {
                n = 1;
            }
            break;
        }
        case 1:
            if (D_800BFAFE != 0) {
                f_BeginScriptedInteractionAudio(1, 3);
                n = 2;
            } else {
                actor->behaviour = 2;
                actor->subtype = 1;
            }
            break;
        case 3:
            actor->behaviour = 4;
            actor->subtype = 0;
            break;
        }
        if (n != 0) {
            actor->behaviour += n;
            f_LoadActorScript(actor, D_8012C914_voidPtrArray[actor->behaviour]);
        } else {
            f_LoadActorScript(actor, D_800A3E58);
            actor->subState = 3;
        }
        actor->step = 0;
        actor->scriptStatus = 1;
    } else if (actor->scriptFlags == 0) {
        actor->scriptStatus = 1;
        actor->step++;
    }
    switch (actor->behaviour) {
    case 1:
        if (actor->step == 1 && g_SpawnedPickup_u8Ptr != 0) {
            *(s16 *)(g_SpawnedPickup_u8Ptr + 0x56) = 0xC00;
            actor->step++;
        }
        break;
    case 3:
        switch (actor->step) {
        case 1:
            f_AdvanceActorAnimationAndStoreCompletion(actor);
            if (actor->animation == 0x17) {
                f_UpdatePotterState1_2_1(actor);
            }
            break;
        case 3: {
            u8 *g = g_SceneState_u8Array;
            (*(u8 **)(g + 0x3C))[0x5F] |= 1;
            *(s16 *)(*(u8 **)(g + 0x3C) + 0x62) = 0x20;
        }
            actor->step++;
        case 4:
            *(u16 *)(g_SpawnedPickup_u8Ptr + 0x56) = actor->rotY;
            break;
        }
        break;
    }
}

void f_UpdatePotterState1_1(Actor *a);
void f_UpdatePotterState1_3(Actor *arg0);
void f_UpdatePotterState1_4(Actor *arg0);
void f_UpdatePotterActor(Actor *actor) {
    switch (actor->state) {
    case 0:
        f_InitializePotterActor(actor);
        break;
    case 1:
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        f_RunActorScriptInterpreter(actor);
        f_AdvanceActorAnimationAndStoreCompletion(actor);
        switch (actor->subState) {
        case 0:
            f_UpdatePotterState1_0(actor);
            break;
        case 1:
            f_UpdatePotterState1_1(actor);
            break;
        case 2:
            f_UpdatePotterState1_2(actor);
            break;
        case 3:
            f_UpdatePotterState1_3(actor);
            break;
        case 4:
            f_UpdatePotterState1_4(actor);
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

extern s32 D_8012C914[];
void f_UpdatePotterState1_1(Actor *actor) {
    if (actor->scriptFlags == 0xFF) {
        f_LoadActorScript(actor, D_8012C914[actor->behaviour]);
        actor->scriptStatus = 1;
        actor->subState = 2;
        actor->step = 0;
    }
}

void f_UpdatePotterState1_3(Actor *actor) {
    if (actor->scriptFlags == 0xFF) {
        actor->subState = 0;
    }
}

void f_UpdatePotterState1_4(Actor *actor) {
    if (actor->scriptFlags == 0xFF) {
        f_AddItemWithoutMessage(actor->unk60, 1);
        actor->subState = 0;
    }
}

s32 f_ClearLinkedActorScriptStep(void) {
    g_SpawnedPickup = 0;
    return 1;
}

void f_UpdatePotterState1_2_1(Actor *actor) {
    if (actor->timer != 0) {
        if (U16_AT(actor->sequence, 2) != 0) {
            f_PlaySoundEffect(0x2E, -0xC, -0x28);
            actor->timer = 0;
        }
    } else if (U16_AT(actor->sequence, 2) == 0) {
        actor->timer = 1;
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
void f_CollectMeshCellsInTriangle(u8 *a, s32 *p0, s32 *p1, s32 *p2);
/* Builds the camera's view triangle on the ground and lists the mesh cells inside it. */
void f_CollectVisibleMeshCells(u8 *a) {
    s32 p[6];
    s32 ang;
    s32 s;
    s32 dx;
    s32 dz;
    s16 y;

    D_800A3F90 = 0x3E80;
    y = g_Camera_Cam_2.yaw;
    D_800A3F94 = 0x16C;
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

extern s8 *g_FileTable_s8PtrArray[];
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

typedef struct {
    u32 tag;
    u32 rgb0;
    u16 x0, y0;
    u8 u0, v0;
    u16 clut;
    u32 rgb1;
    u16 x1, y1;
    u8 u1, v1;
    u16 tpage;
    u32 rgb2;
    u16 x2, y2;
    u8 u2, v2;
    u16 pad;
} T2PolyGT3U;
extern s32 D_1F800084;
extern u16 D_8012C928;
extern u16 D_8012C92A;
extern u16 D_8012C92C;
u32 *f_DrawOverlayGt3Batch_80124DB8(u32 *f, u32 *ot, s32 n)
{
    s32 sz[3];
    T2PolyGT3 *p = g_UiPrimitiveCursor;
    u32 m = 0xFFF0F0F0;
    s32 *flg = (s32 *)&D_1F800080;
    s32 *otz = &D_1F800084;
    u32 c;
    u32 mode;
    s32 b, e;
    u32 k;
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
                    c >>= 24;
                    mode = c & 3;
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
                        b = e;
                        do {
                        *otz = b >> 2;
} while (0);
                    } else {
                        T2_avsz3();
                        T2_stotz(otz);
                    }
                        do {
                    e = *otz >> 10;
                    *otz = (*otz >> e) + (e << 9);
} while (0);
                        do {
                    if ((u32)(*otz - 4) >= 0x7FC) {
                        *otz = -1;
                    }
} while (0);
                    if (*otz >= 0) {
                        p->uv2 = ((u16 *)f)[0x11];
                        if (c & 0x10) {
                            ((T2PolyGT3U *)p)->u0 += D_8012C92C >> 4;
                            ((T2PolyGT3U *)p)->u1 += D_8012C92C >> 4;
                            ((T2PolyGT3U *)p)->u2 += D_8012C92C >> 4;
                        } else if (c & 8) {
                            k = D_8012C92A;
                            ((T2PolyGT3U *)p)->u0 += k >> 4;
                            ((T2PolyGT3U *)p)->u1 += k >> 4;
                            ((T2PolyGT3U *)p)->u2 += k >> 4;
                        } else if (c & 4) {
                            k = D_8012C928;
                            ((T2PolyGT3U *)p)->u0 += k >> 4;
                            ((T2PolyGT3U *)p)->u1 += k >> 4;
                            ((T2PolyGT3U *)p)->u2 += k >> 4;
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
    u8 u0, v0;
    u16 clut;
    u32 rgb1;
    u16 x1, y1;
    u8 u1, v1;
    u16 tpage;
    u32 rgb2;
    u16 x2, y2;
    u8 u2, v2;
    u16 pad2;
    u32 rgb3;
    u16 x3, y3;
    u8 u3, v3;
    u16 pad3;
} T2PolyGT4U;
#define UV(p) ((T2PolyGT4U *)(p))
/* Draw a batch of textured quads without depth cue. Mode (top byte of the second colour): bits 0-1 depth by
 * the furthest (1) or the nearest (2) corner; 0x10 / 8 / 4 scroll the texture at one of three speeds. */
u32 *f_DrawOverlayGt4Batch_80125100(u32 *f, u32 *ot, s32 n)
{
    s32 sz[4];
    T2PolyGT4 *p = g_UiPrimitiveCursor;
    u32 m = 0xFFF0F0F0;
    s32 *flg = (s32 *)&D_1F800080;
    s32 *otz = &D_1F800084;
    u32 c;
    u32 w;
    u32 mode;
    s32 b, v, e;
    u32 *o;

    while (n-- != 0) {
        T2_ldv1p(f);
        c = f[1];
        p->rgb2 = c & m;
        T2_rtps();
        p->uv1 = f[3];
        p->rgb3 = (c << 4) & m;
        T2_stflg(flg);
        if (*flg >= 0) {
            T2_stsxy(&p->x3);
            T2_ldv3p(f);
            w = f[0];
            p->rgb0 = w & m;
            T2_rtpt();
            p->rgb1 = (w << 4) & m;
            T2_stflg(flg);
            if (*flg >= 0) {
                T2_nclip();
                p->uv0 = f[2];
                T2_stopz(flg);
                if (*flg > 0) {
                    T2_stsxy3_gt4(p);
                    /* only if a corner is inside the screen */
                    if ((p->x0 < 320 || p->x1 < 320 || p->x2 < 320 || p->x3 < 320) &&
                        (p->y0 < 240 || p->y1 < 240 || p->y2 < 240 || p->y3 < 240)) {
                        c >>= 24;
                        mode = c & 3;
                        /* the depth to sort by */
                        if (mode != 0) {
                            T2_stsz0(&sz[0]);
                            T2_stsz1(&sz[1]);
                            T2_stsz2(&sz[2]);
                            T2_stsz3(&sz[3]);
if (mode == 1) {
                                s32 x;

                                x = sz[1];
                                if (x < sz[0]) {
                                    x = sz[0];
                                }
                                b = sz[3];
                                if (b < sz[2]) {
                                    b = sz[2];
                                }
                                if (b < x) {
                                    b = x;
                                }
                            } else {
                                s32 y;

                                y = sz[1];
                                if (sz[0] < y) {
                                    y = sz[0];
                                }
                                b = sz[3];
                                if (sz[2] < b) {
                                    b = sz[2];
                                }
                                if (y < b) {
                                    b = y;
                                }
                            }
                            do {
                                *otz = b >> 2;
                            } while (0);
                        } else {
                            T2_avsz4();
                            T2_stotz(otz);
                        }
                        /* The ordering table gets coarser with the distance. */
                        do {
                            e = *otz >> 10;
                            *otz = (*otz >> e) + (e << 9);
                        } while (0);
                        do {
                            if ((u32)(*otz - 4) >= 0x7FC) {
                                *otz = -1;
                            }
                        } while (0);
                        if (*otz >= 0) {
                            v = f[4];
                            p->uv2 = v;
                            p->uv3 = (u32)v >> 16;
                            /* the scroll */
                            if (c & 0x10) {
                                UV(p)->u0 += D_8012C92C >> 4;
                                UV(p)->u1 += D_8012C92C >> 4;
                                UV(p)->u2 += D_8012C92C >> 4;
                                UV(p)->u3 += D_8012C92C >> 4;
                            } else if (c & 8) {
                                UV(p)->u0 += D_8012C92A >> 4;
                                UV(p)->u1 += D_8012C92A >> 4;
                                UV(p)->u2 += D_8012C92A >> 4;
                                UV(p)->u3 += D_8012C92A >> 4;
                            } else if (c & 4) {
                                UV(p)->u0 += D_8012C928 >> 4;
                                UV(p)->u1 += D_8012C928 >> 4;
                                UV(p)->u2 += D_8012C928 >> 4;
                                UV(p)->u3 += D_8012C928 >> 4;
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

/* Draws an alternate packed model batch whose header stores GT3 count in the low halfword and GT4 count in the
 * high halfword. */
void f_DrawOverlayModelPrimitiveBatches(u32 *p, void *b)
{
    u32 lo = *p;
    u32 packed;

    packed = lo;
    lo = packed & 0xFFFF;
    p += 4;
    f_DrawOverlayGt4Batch_80125100(f_DrawOverlayGt3Batch_80124DB8(p, b, lo), b, packed >> 16);
}

void f_ScrollWashingMachineWater(s32 arg0) {
    D_8012C928 = (D_8012C928 + arg0) & 0xFF;
}

void f_ScrollConveyorTexture(s32 arg0) {
    u16 temp_a0;
    u16 temp_v0;
    u16 temp_v1;

    temp_v1 = D_8012C92A + arg0;
    D_8012C92A = temp_v1;
    if ((u32) (temp_v1 & 0xFFFF) >= 0x180U) {
        D_8012C92A = temp_v1 - 0x180;
    }
    temp_a0 = D_8012C92C;
    temp_v0 = temp_a0 + 0x100;
    D_8012C92C = temp_v0;
    if ((u32) (temp_v0 & 0xFFFF) >= 0x800U) {
        D_8012C92C = temp_a0 - 0x700;
    }
}

extern s32 D_801390E0[];
/* Pushes the point across the triangle edge that it crossed least. */
void f_PushPointAcrossTriangleEdge(u8 *a, s32 *b) {
    s32 i;
    s32 j;
    s32 m;
    s32 d;
    s32 *v;
    u8 *p;

    /* +4, bits 0-3 = the sides that can push; D_801390E0 = the distance to each side, negative inside. i =
     * the nearest one of those. */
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
    case 3:
        i = D_801390E0[1] > D_801390E0[0];
        break;
    case 5:
        i = (D_801390E0[2] > D_801390E0[0]) * 2;
        break;
    case 9:
        i = 0;
        if (D_801390E0[3] > D_801390E0[0]) {
            i = 3;
        }
        break;
    case 6:
        i = 1;
        if (D_801390E0[2] > D_801390E0[1]) {
            i = 2;
        }
        break;
    case 10:
        i = 1;
        if (D_801390E0[3] > D_801390E0[1]) {
            i = 3;
        }
        break;
    case 12:
        i = 2;
        if (D_801390E0[3] > D_801390E0[2]) {
            i = 3;
        }
        break;
    case 11:
        if (D_801390E0[3] > D_801390E0[0]) {
            i = 1;
            if (D_801390E0[3] > D_801390E0[1]) {
                i = 3;
            }
        } else {
            i = D_801390E0[1] > D_801390E0[0];
        }
        break;
    case 13:
        if (D_801390E0[3] > D_801390E0[0]) {
            i = 2;
            if (D_801390E0[3] > D_801390E0[2]) {
                i = 3;
            }
        } else {
            i = (D_801390E0[2] > D_801390E0[0]) * 2;
        }
        break;
    case 14:
        if (D_801390E0[3] > D_801390E0[1]) {
            i = 2;
            if (D_801390E0[3] > D_801390E0[2]) {
                i = 3;
            }
        } else {
            i = 1;
            if (D_801390E0[2] > D_801390E0[1]) {
                i = 2;
            }
        }
        break;
    case 7:
        if (D_801390E0[2] > D_801390E0[0]) {
            i = 1;
            if (D_801390E0[2] > D_801390E0[1]) {
                i = 2;
            }
        } else {
            i = D_801390E0[1] > D_801390E0[0];
        }
        break;
    case 15:
    default: /* any of the four */
        m = D_801390E0[0];
        i = 0;
        for (j = 1; j < 4; j++) {
            v = &D_801390E0[j];
            if (m < *v) {
                i = j;
                m = *v;
            }
        }
        break;
    }
    m = D_801390E0[i];
    p = a + i * 4;
    d = *(s16 *)(p + 0x20) * m;
    j = *(s16 *)(p + 0x22) * m;
    b[0] -= d;
    b[2] -= j;
}

typedef struct {
    s32 w[4];
} V4;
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
} V3;
typedef struct {
    u16 *list;
    u16 *grid;
    ColTri *tris;
} ColTable;
extern ColTable D_801385B8;
extern ColTable D_801385C4;
extern ColTable D_801385D0;
extern s32 D_1F8001C8[];
extern s32 D_801390F0[];
/* Pushes a position out of the wall triangles around it. Returns 1 if it touched any. */
s32 f_ResolveMeshWallCollisions(s32 *pos, s16 *off)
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

    /* the mesh of the town, or of a building */
    if (g_SceneState_u8Array[0xE] == 0) {
        t = &D_801385B8;
    } else if (g_SceneState_u8Array[0xF] == 7) {
        t = &D_801385D0;
    } else {
        t = &D_801385C4;
    }
    list = t->list;
    grid = t->grid;
    tris = t->tris;
    ((V3 *)v)->x = pos[0] + (off[0] << 16);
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
                            D_801390F0[j] = d;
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
                                D_801390E0[0] = D_801390F0[0];
                                D_801390E0[1] = D_801390F0[1];
                                D_801390E0[2] = D_801390F0[2];
                                D_801390E0[3] = D_801390F0[3];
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

extern u16 g_GroundFlags;
/* Finds the mesh triangle under a point: g_GroundHeight, g_GroundFlags. */
s32 f_FindMeshGroundHeight(s32 *pos, s16 *off, s16 mode)
{
    s32 *v = D_1F8001C8;
    ColTable *t;
    u16 *list;
    u16 *grid;
    ColTri *tris;
    ColTri *hit;
    ColTri *tri;
    u16 *q;
    u16 cell;
    s32 j, inside, d, y, x, z;
    s32 c1, c2, c3;
    s32 fl, hfl, wall;
    s32 best;
    s32 *o;
    s16 *pl;
    s32 w;
    s32 m;

    hfl = 0;
    wall = hfl;
    if (g_SceneState_u8Array[0xE] == 0) {
        t = &D_801385B8;
    } else if (g_SceneState_u8Array[0xF] == 7) {
        t = &D_801385D0;
    } else {
        t = &D_801385C4;
    }
    list = t->list;
    grid = t->grid;
    tris = t->tris;
    ((V3 *)v)->x = pos[0] + (off[0] << 16);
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
        m = cell;
        do {
            tri = &tris[list[m]];
            for (j = 0; j < 4; j++) {
                d = (((s16 *)v)[1] - tri->e[j][0]) * tri->n[j][0] + (((s16 *)v)[5] - tri->e[j][1]) * tri->n[j][1];
                D_801390F0[j] = d;
                if (d > 0) {
                    inside = 0;
                    goto out;
                }
            }
            inside = 1;
        out:
            if (inside) {
                pl = &tri->a;
                w = pl[3] << 12;
                y = (tri->a * ((s16 *)v)[1] + pl[2] * ((s16 *)v)[5] + w) / -pl[1];
                fl = tri->flags;
                c1 = y <= best;
                c2 = y <= ((s16 *)v)[3];
                c3 = y > ((s16 *)v)[3] - 0x100;
                if (fl & 0x8000) {
                    do {
                        if (c2 && c3) {
                            wall = 1;
                        }
                    } while (0);
                } else if (c1 && c2 && c3) {
                    if (fl & 0x800) {
                        wall = 1;
                    } else if (!(hfl & 0x2000)) {
                        hit = tri;
                        hfl = fl;
                        best = y;
                    }
                }
            }
        } while (list[++m] != 0xFFFF);
    }
    if (hit != NULL) {
        if (mode != 0) {
            g_GroundFlags = hit->flags;
            if (wall) {
                g_GroundFlags |= 0x800;
            }
        }
        g_GroundHeight = best;
        ((s16 *)pos)[3] = best - off[1];
        return 1;
    }
    g_GroundHeight = 0;
    return 0;
}

extern s16 D_1F800240;
extern u16 D_1F800242;
s32 f_ProbeCameraWallTriangles(s32 *pos, s16 *off)
{
    s32 *v = D_1F8001C8;
    ColTable *t;
    u16 *list;
    u16 *grid;
    ColTri *tris;
    ColTri *h1;
    ColTri *h2;
    ColTri *tri;
    u16 *q;
    u16 *p;
    u32 k;
    u16 cell;
    s32 i;
    s32 j, inside, d, y, x, z, b1, b2;
    s16 *pl;
    s32 w;

    if (g_SceneState_u8Array[0xE] == 0) {
        t = &D_801385B8;
    } else if (g_SceneState_u8Array[0xF] == 7) {
        t = &D_801385D0;
    } else {
        t = &D_801385C4;
    }
    list = t->list;
    grid = t->grid;
    tris = t->tris;
    ((V3 *)v)->x = pos[0] + (off[0] << 16);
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
    b1 = 0;
    b2 = b1;
    h1 = (ColTri *)b1;
    h2 = (ColTri *)b1;
    if (list[cell] != 0xFFFF) {
        i = cell;
        do {
            k = list[i];
            tri = &tris[k];
            for (j = 0; j < 4; j++) {
                d = (((s16 *)v)[1] - tri->e[j][0]) * tri->n[j][0] + (((s16 *)v)[5] - tri->e[j][1]) * tri->n[j][1];
                D_801390F0[j] = d;
                if (d > 0) {
                    inside = 0;
                    goto out;
                }
            }
            inside = 1;
        out:
            if (inside) {
                pl = &tri->a;
                w = pl[3] << 12;
                y = (tri->a * ((s16 *)v)[1] + pl[2] * ((s16 *)v)[5] + w) / -pl[1];
                D_1F800242 = tri->flags;
                D_1F800240 = y;
                if (tri->flags & 0x8000) {
                    if (y <= b2) {
                        h2 = tri;
                        b2 = y;
                    }
                } else {
                    if (y <= b1) {
                        h1 = tri;
                        b1 = y;
                    }
                }
            }
        } while (list[++i] != 0xFFFF);
    }
    if (h1 == NULL) {
        if (h2 == NULL) {
            g_GroundHeight = 0;
            return -1;
        }
    } else if (h2 == NULL) {
        return 0;
    }
    if (h1 == NULL || b2 - 0x80 < b1) {
        g_GroundHeight = 0;
        return 1;
    }
    return 0;
}

s32 f_RunScriptStep(Actor *actor) {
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
        f_AdvanceA02ActorForwardAndProbeCollision(actor, 1);
        if (f_TestActorGroundContactAtCurrentPosition(actor) != 0) {
            if (actor->unk50 > 0x2800) {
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
            if (actor->restAnimation != 0xFF) {
                f_SetActorAnimationIfChanged(actor, actor->restAnimation, 4);
            }
            return 1;
        }
        f_PlayActorMotionSoundAtFrame(actor, (u8 *)&actor->unk68, actor->unk6A);
        return 0;
    }
    return 0;
}

extern u16 g_TombaX_u16;
extern u16 g_TombaZ_u16;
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

/* Starts 0x80 below the actor's Y coordinate and probes floor contact in +0x20 steps for at most 200
 * attempts. On failure it restores the original Y; on success it returns 1 with the probed position retained.
 * Used by Gran, Charles, Tabby residents, and others. */
s32 f_SnapActorToFloorByVerticalSweep(Actor *actor) {
    s16 y = actor->y;
    s32 i;

    actor->onGround = 0;
    actor->y = y - 0x80;
    for (i = 0; i < 200; i++) {
        if (f_TestActorGroundContactAtCurrentPosition(actor) != 0) {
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
        g_InteriorTransition = a[0x74];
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

typedef struct { u8 b[6]; } Tbl6D24;
extern Tbl6D24 D_8010A4A4;
s32 f_UpdateAreaEffect02(Actor *actor)
{
    Tbl6D24 t = D_8010A4A4;
    u8 *s = (u8 *)&actor->unk50;
    s32 d;
    s16 k;

    switch (actor->state) {
    case 0:
        S32_AT(actor, 0x48) = 0;
        S32_AT(actor, 0x4C) = 0;
        actor->unk50 = 0;
        S16_AT(s, 2) = 0;
        k = actor->x;
        S16_AT(s, 8) = -2;
        S16_AT(s, 4) = k;
        actor->state = 1;
    case 1:
        d = actor->x;
        d = S16_AT(s, 4) - d;
        d -= 0xC8;
        d *= d;
        d = 0x112 - (d >> 8);
        d /= 16;
        S16_AT(s, 6) = d;
        if ((s16)d <= 0) {

            actor->state = 2;
            break;
        }
        actor->x += U16_AT(s, 8);
        U16_AT(s, 8) += (-0x19 - S16_AT(s, 8)) >> 1;
        U16_AT(s, 2)++;
        if (S16_AT(s, 2) >= 0xC) {
            S16_AT(s, 2) = 0;
        }
        U16_AT(s, 0) = t.b[S16_AT(s, 2) >> 1];
        actor->active = 1;
        actor->velY += 0x44;
        break;
    case 2:
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

extern u8 D_80138990[];
typedef struct { u8 pad[0x48]; s16 r[3]; } RotAct;
void f_UpdateAreaEffect00(u8 *a)
{
    u8 *p;
    s32 k;
    switch (a[4]) {
    case 0:
        *(s32 *)(a + 0x50) = 0x100;
        *(s32 *)(a + 0x54) = 0x100;
        a[1] = 1;
        a[4] = 1;
        *(s16 *)(a + 0x48) = 0;
        *(s16 *)(a + 0x4A) = 0;
        *(s16 *)(a + 0x4C) = 0;
        *(s16 *)(a + 0x4E) = 0x78;
    case 1:
        p = *(u8 **)(a + 0x38);
        *(u8 **)(a + 0x34) = p;
        if (p == NULL) {
            *(u8 **)(a + 0x34) = D_80138990;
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
extern u32 *g_RenderOrderingTables;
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

#define gte_ldfcdir(r0, r1, r2) __asm__ volatile("ctc2	%0, $21;" "ctc2	%1, $22;" "ctc2	%2, $23" : : "r"(r0), "r"(r1), "r"(r2))
extern s32 D_1F800090[];
#define gte_ldv0m(p) __asm__ volatile("lwc2	$0, %0;" "lwc2	$1, %1" : : "m"(((s32 *)(p))[0]), "m"(((s32 *)(p))[1]))
extern s32 D_1F800084_s32Array[];
extern s32 D_1F800088;
extern u8 *D_801389C4[];
#define gte_ldv0(r0) __asm__ volatile("lwc2	$0, 0( %0 );" "lwc2	$1, 4( %0 )" : : "r"(r0))
extern s32 rsin();
/* Draw an evil pig's magic light: crosses of light along the line to the middle of the screen, the sprite,
 * and a ball of dots that turns and changes its size. */
void f_DrawAreaEffect00(Actor *actor)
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
    x = sxy.x;
    /* acc = how far it is off the screen, as a negative number: the light goes out with it. */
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
    /* three crosses, at 1/8, 5/8 and 3/2 of the way */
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
    /* the sprite itself, with its own scale */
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
    t = POS_Z(actor);
    *d = 0;
    *p88 = (u32)xx >> 8;
    *p84 = (u32)yy >> 8;
    }
    AS_S32(actor->sequence) = f_DrawActorSpriteStream(actor, t);
    c = actor;
    q84 = p84;
    q88 = p88;
    gte_ldfcdir(0, 0, 0x3FC);
    f_SetEffectProjectionTransform(6);
    kb = g_FrameCounter << 7;
    /* the ball of dots: rings of latitude (j), dots along each one (i) */
    for (j = 0; j < 0x800; j += 0x100) {
        sn = rcos(j);
        cs = rsin(j);
        if ((cs >> 9) <= 0) {
            step = 0x1000;
        } else {
            step = 0x1000 / (cs >> 9);
        }
        for (i = 0; i + step < 0x1000; i += step) {
            k = i + kb;
            s2 = rcos(k);
            c2 = rsin(k);
            r = rcos(kb + (i + j) * 7);
            {
            s32 rr = c->unk4E;
            s32 tt = (rr * r) >> 12;
            s32 uu = (cs * tt) >> 12;
            w[1] = (sn * tt) >> 12;
            w[0] = (s2 * uu) >> 12;
            w[2] = (c2 * uu) >> 12;
            }
            w[0] += c->xFrac;
            w[1] += c->x;
            w[2] += c->yFrac;
            z = 0x1000 - (S32_AT(c, 0x50) << 4);
            gte_ldv0(w);
            if (f_ProjectEffectPointToScreenAndDepth(0) == 0) {
                *q88 = *q84 = *q84 >> 2;
                *d = z + (rand() & 0x7FF);
                f_DrawProjectedSpriteDefinitionStream(D_801389C4, D_801389C4[-1]);
            }
        }
    }
}

void f_UpdateAreaEffect01(Actor *actor) {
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
        if ((U32_AT(actor, 0x5C) += 0x20) >= 0xC0) {
            U32_AT(actor, 0x5C) = 0;
        }
        break;
    case 2:
        v = U32_AT(actor, 0x58);
        actor->active = 1;
        if (v <= 0x1000) {
            U32_AT(actor, 0x58) = v + 0x111;
        } else {
            actor->state = 3;
        }
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

extern u8 D_801386BC[];
extern u8 D_80138794[];
void f_DrawAreaEffect01(u8 *a) {
    s32 *d;
    s32 t;

    d = D_1F800090;
    gte_ldfcdir(0, 0, 0);
    t = U16_AT(a, 0x4A) + 0x400;
    *d = S32_AT(a, 0x58);
    S16_AT(a, 0x4A) = t;
    f_SetEffectRenderTransform(a + 0x2C, a + 0x50, a + 0x48);
    S16_AT(a, 0x4A) -= 0x400;
    f_DrawPackedGouraudQuadStream(D_801386BC, 0, -0x14, S32_AT(a, 0x5C));
    if (a[0x2B] != 0) {
        f_SetEffectRenderTransform(a + 0x2C, a + 0x50, a + 0x48);
        f_DrawPackedGouraudQuadStream(D_80138794, 0, -0x14, S32_AT(a, 0x5C));
    }
}

extern u8 D_8013886C[];
void f_DrawAreaEffect02(u8 *p) {
    u8 c[4];
    s32 *d;

    c[0] = c[1] = c[2] = p[0x56];
    d = D_1F800090;
    gte_ldfcdir(0, 0, 0);
    *d = 0;
    f_SetEffectRenderTransform(p + 0x2C, c, p + 0x48);
    f_DrawPackedGouraudQuadStream(D_8013886C, 0, -0x32, S16_AT(p, 0x50));
}

typedef struct { u8 pad[0xC0]; u8 *parts[1]; } PartsOwner;
typedef struct { s16 v[4]; } PartInit;
extern PartInit D_80138A08[];
/* Allocates and configures the two-part Blast the Rock model assembly and initializes its actor state.
 * Returns true when required resources are unavailable. */
s32 f_InitializeBlastTheRockActor(PartsOwner *a)
{
    s32 i;
    u8 *q;

    a->pad[8] = 2;
    if (g_FreeModelPartCount < a->pad[8]) {
        a->pad[4] = 3;
        return 1;
    }
    a->pad[9] = 2;
    a->pad[0xD] = 0;
    a->pad[0x18] = 0xFF;
    a->pad[0x19] = 0xFF;
    a->pad[0x1A] = 0xFF;
    a->pad[0xB] = 0;
    *(s16 *)(a->pad + 0x54) = 0;
    *(s16 *)(a->pad + 0x56) = 0;
    *(s16 *)(a->pad + 0x58) = 0;
    for (i = 0; i < a->pad[9]; i++) {
        q = f_AllocateActorModelPart();
        a->parts[i] = q;
        *(s16 *)(q + 6) = D_80138A08[i].v[0];
        *(s16 *)(a->parts[i] + 0) = D_80138A08[i].v[1];
        *(s16 *)(a->parts[i] + 2) = D_80138A08[i].v[2];
        *(s16 *)(a->parts[i] + 4) = D_80138A08[i].v[3];
        *(s16 *)(a->parts[i] + 8) = 0;
        *(s16 *)(a->parts[i] + 0xA) = 0;
        *(s16 *)(a->parts[i] + 0xC) = 0;
        f_SetActorPartModel(a->parts[i], 0xC, i + 0x35);
    }
    a->pad[6] = 0;
    a->pad[8] = 1;
    a->pad[0x2B] = 0;
    return 0;
}

s16 f_StepWrappedAngleToward();
#define C0 (*(u8 **)(a + 0xC0))
#define C4 (*(u8 **)(a + 0xC4))
/* Runs the Blast the Rock state machine: reveal, contact wait, rotating part motion, debris, sound, and the
 * timed reset of its two-part assembly. */
void f_UpdateBlastTheRockSequence(u8 *a)
{
    s16 v[6];
    s32 i;
    u8 *p;

    switch (a[5]) {
    case 0:
        U16_AT(a, 0x32) += 8;
        if (f_TestActorGroundContactAtCurrentPosition(a) != 0) {
            a[5]++;
        }
        break;
    case 1:
        if (g_ScriptedInteractionMode != 0 || (g_FrameCounter & 0x1F)) {
            a[0xD] = 0;
        } else {
            a[0xD] |= 2;
        }
        if (a[0xBF] != 0) {
            a[0xD] = 0;
            a[5]++;
        }
        break;
    case 2:
        i = 0;
        if (a[9] != 0) {
            do {
                *(s16 *)(*(u8 **)(a + i * 4 + 0xC0) + 8) = f_StepWrappedAngleToward(0, *(s16 *)(*(u8 **)(a + i * 4 + 0xC0) + 8), 0x18);
                i++;
            } while (i < a[9]);
        }
        if (*(s16 *)(C0 + 8) == 0) {
            a[5]++;
        }
        break;
    case 3:
        if (a[0xBF] == 0) {
            a[5]++;
            a[0x2B] |= 2;
            if (a[8] == 2) {
                f_PlaySoundEffect(0x1C, -0xA, 0x2A);
            }
        }
        break;
    case 4:
        *(s16 *)(C0 + 8) = f_StepWrappedAngleToward(0xF00, *(s16 *)(C0 + 8), 0x18);
        if (*(s16 *)(C0 + 8) < 0xF39) {
            *(s16 *)(C4 + 8) = f_StepWrappedAngleToward(0x100, *(s16 *)(C4 + 8), 0x4C);
            *(u16 *)(C4 + 2) += 2;
        }
        *(u16 *)(C4 + 4) += 0x12;
        if (a[8] == 2 && !(g_FrameCounter & 3)) {
            v[1] = *(s16 *)(C4 + 0x2C) + ((rsin(S16_AT(a, 0x56)) * 0x60) / 0x1000);
            v[3] = *(s16 *)(C4 + 0x30) + 0x20;
            v[5] = *(s16 *)(C4 + 0x34) + ((rcos(S16_AT(a, 0x56)) * 0x60) / 0x1000);
            f_SpawnTransientEffectAtFixedPosition(0, v, -0x5A);
        }
        if (*(s16 *)(C0 + 8) == 0xF00) {
            S16_AT(a, 0x40) = 0x12;
            a[5]++;
            if (a[8] == 2) {
                f_TipWheelbarrowSand(C4, 0, 0x32);
            }
        }
        break;
    case 5:
        if (a[8] == 2 && !(g_FrameCounter & 3)) {
            f_SpawnTransientEffectAtFixedPosition(0, v, -0x5A);
            v[1] = *(s16 *)(C4 + 0x2C) + ((rsin(S16_AT(a, 0x56)) * 0x30) / 0x1000);
            v[3] = *(s16 *)(C4 + 0x30) + 0x20;
            v[5] = *(s16 *)(C4 + 0x34) + ((rcos(S16_AT(a, 0x56)) * 0x30) / 0x1000);
        }
        if (S16_AT(a, 0x40) == 0xF) {
            a[8] = 1;
        }
        if (--S16_AT(a, 0x40) == 0) {
            a[0x2B] = 0;
            *(s16 *)(C4 + 2) = D_80138A08[1].v[2];
            *(s16 *)(C4 + 4) = D_80138A08[1].v[3];
            *(s16 *)(C4 + 8) = 0;
            a[5] = 1;
        }
        break;
    }
    switch (a[6]) {
    case 0:
        if (a[0x2B] & 1) {
            f_PlaySoundEffect(0x1C, -0x10, 0x2A);
            a[6]++;
        }
        break;
    case 1:
        if (a[0x2B] == 0) {
            a[6] = 0;
        }
        break;
    }
}

extern u16 D_80138A18[];
/* Main Blast the Rock lifecycle placed under the Blast the Rock event gate, including initialization,
 * exterior sequence updates, interior repositioning, rendering, and cleanup. */
void f_UpdateBlastTheRockActor(Actor *actor) {
    s32 one = 1;
    s32 i;

    switch (actor->state) {
    case 0:
        if (f_InitializeBlastTheRockActor(actor) == 0) {
            actor->radius = 0x50;
            actor->width = 0xA0;
            actor->heightOffset = 0x96;
            actor->height = 0x96;
            actor->flags = one;
            actor->onGround = 0;
            actor->unkBF = 0;
            actor->state++;
            for (i = 0; i < actor->partCount; i++) {
                *(s16 *)(*(u8 **)((u8 *)actor + i * 4 + 0xC0) + 8) = 0xF00;
            }
        }
        break;
    case 1:
        if (g_InsideWeaponlessInterior == 0) {
            if (f_TestAndQueueActorForRender(actor)) {
                f_UpdateBlastTheRockSequence(actor);
                f_UpdateActorUnscaledModelTransforms(actor);
            }
        } else {
            actor->x = D_80138A18[0];
            actor->y = D_80138A18[1];
            actor->z = D_80138A18[2];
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
        if (actor->onGround == 0 && f_TestActorGroundContactAtCurrentPosition(actor) == 0) {
            break;
        }
        actor->velY = 0;
        actor->subState++;
        break;
    }
    f_UpdatePickupBlinkRenderFlag(actor, b);
}

typedef struct { u16 a, b; } Range;
extern Range D_80138B18[];
extern Range D_80138B30[];
extern Range D_80138B5C[];
extern Range D_80138BDC[];
extern Range D_80138C20[];
extern Range D_80138C2C[];
extern Range D_80138CE0[];
extern Range D_80138CE8[];
extern Range D_80138D2C[];
extern Range D_80138D98[];
extern Range D_80138DC0[];
extern Range D_80138DD4[];
extern Range D_80138E18[];
extern Range D_80138E44[];
extern Range D_80138E50[];
extern Range D_80138EA8[];
extern Range D_80138EB8[];
extern Range D_80138EF4[];
extern Range D_80138F10[];
extern Range D_80138F24[];
extern Range D_80138F64[];
extern Range D_80138FA0[];
extern Range D_80138FDC[];
extern Range D_80139028[];
extern Range D_80139078[];
extern u8 *g_AreaVoiceDiscBaseSector;
/* Starts line idx of streamed-audio table kind: turns its table entry into a disc sector range. */
void f_PlayTabbyVillageStreamedAudioSegment(s16 kind, s16 idx)
{
    Range *t;
    s32 n, base;
    u8 *p;
    /* t = the lines of this conversation (sector and length), n = the channel, base = where its file starts */
    switch (kind) {
    case 0:
        t = D_80138B18;
        n = 0x3;
        base = 0;
        break;
    case 1:
        t = D_80138B30;
        n = 0x1A;
        base = 0;
        break;
    case 2:
        t = D_80138B5C;
        n = 0x13;
        base = 0x128;
        break;
    case 3:
        t = D_80138BDC;
        n = 0x14;
        base = 0x65;
        break;
    case 4:
        t = D_80138C20;
        n = 0x7;
        base = 0;
        break;
    case 5:
        t = D_80138C2C;
        n = 0x6;
        base = 0;
        break;
    case 6:
        t = D_80138CE0;
        n = 0x6;
        base = 0x2FF;
        break;
    case 7:
        t = D_80138CE8;
        n = 0x10;
        base = 0x22C;
        break;
    case 8:
        t = D_80138D2C;
        n = 0x17;
        base = 0;
        break;
    case 9:
        t = D_80138D98;
        n = 0x4;
        base = 0x2B;
        break;
    case 10:
        t = D_80138DC0;
        n = 0xB;
        base = 0;
        break;
    case 11:
        t = D_80138DD4;
        n = 0xF;
        base = 0x23C;
        break;
    case 12:
        t = D_80138E18;
        n = 0x5;
        base = 0x342;
        break;
    case 13:
        t = D_80138E44;
        n = 0x1;
        base = 0;
        break;
    case 14:
        t = D_80138E50;
        n = 0x19;
        base = 0;
        break;
    case 15:
        t = D_80138EA8;
        n = 0x13;
        base = 0x332;
        break;
    case 16:
        t = D_80138EB8;
        n = 0x8;
        base = 0;
        break;
    case 17:
        t = D_80138EF4;
        n = 0x11;
        base = 0x16E;
        break;
    case 18:
        t = D_80138F10;
        n = 0x17;
        base = 0x1F8;
        break;
    case 19:
        t = D_80138F24;
        n = 0x4;
        base = 0xE1;
        break;
    case 20:
        t = D_80138F64;
        n = 0x16;
        base = 0x1FA;
        break;
    case 21:
        t = D_80138FA0;
        n = 0x5;
        base = 0x3FA;
        break;
    case 22:
        t = D_80138FDC;
        n = 0x16;
        base = 0x324;
        break;
    case 23:
        t = D_80139028;
        n = 0x1A;
        base = 0x112;
        break;
    case 24:
        t = D_80139078;
        n = 0x1E;
        base = 0;
        break;
    default:
        return;
    }
    p = g_AreaVoiceDiscBaseSector + t[idx].a * 32 + base * 32;
    f_StartStreamedAudioRange(n, p, p + (t[idx].b + 1) * 32, 0);
}
