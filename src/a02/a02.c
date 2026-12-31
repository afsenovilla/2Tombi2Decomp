#include "common.h"
#include "game.h"
#include "m2c.h"
#include "gte.h"
#include "psyq/gtemac.h"

extern u8 g_ScriptedInteractionMode;
extern u8 D_800BF840;
extern u8 g_Tomba_active;

void func_8010A528(u8 *a) {
    u8 *p;
    s32 s;
    s32 k;
    s32 rs_k50;

    switch (a[4]) {
    case 0:
        a[1] = 0;
        *(u8 **)(a + 0x10) = NULL;
        a[0x46] = 0xFF;
        a[4]++;
        break;
    case 1:
        if (g_ScriptedInteractionMode != 0) {
            if (*(u8 **)(a + 0x10) != NULL) {
                p = *(u8 **)(a + 0x10);
                if (p[4] < 2) {
                    p[4] = 3;
                }
                *(u8 **)(a + 0x10) = NULL;
            }
            f_ConsumeMovementHintCompletionRequest();
        } else {
            f_ConsumeMovementHintCompletionRequest();
            if (g_Tomba_active == 0) {
                return;
            }
            k = D_800BF840;
            if ((k & 0x40) && f_IsMovementHintSeen(s = k & 0xF) == 0) {
                if (*(u8 **)(a + 0x10) == NULL) {
                    *(u8 **)(a + 0x10) = f_SpawnMovementHintActor(s, 0);
                    f_UnlockMovementHint(s);
                    a[0x46] = s;
                } else if ((p = *(u8 **)(a + 0x10))[4] >= 2) {
                    *(u8 **)(a + 0x10) = NULL;
                } else if (a[0x46] != s) {
                    p[4] = 3;
                    *(u8 **)(a + 0x10) = NULL;
                }
            } else {
                if (*(u8 **)(a + 0x10) != NULL) {
                    p = *(u8 **)(a + 0x10);
                    if (p[4] < 2) {
                        p[4] = 3;
                    }
                    *(u8 **)(a + 0x10) = NULL;
                }
            }
        }
        break;
    case 2:
        rs_k50 = 3;
        a[4] = rs_k50;
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
    D_800BF840 = 0;
}

void func_8010A528();
u8 *func_8010A6E8(void)
{
    u8 *a = f_AllocateActorRecordByType(0, 3, 1);

    if (a == NULL) {
        return NULL;
    }
    *(void **)(a + 0x1C) = func_8010A528;
    a[2] = 1;
    a[0x28] |= 0x80;
    return a;
}

/* Moves actor X/Z by its yaw and field +0x44 speed. Returns zero when collision probing is disabled;
 * otherwise returns the forward scene-collision probe result. Called by the bounded-wander state machine and
 * another A02 actor. */
s32 f_AdvanceA02ActorForwardAndProbeCollision(u8 *a, s32 b) {
    s32 s = (rcos(M2C_FIELD(a, s16 *, 0x56)) * M2C_FIELD(a, s16 *, 0x44)) >> 4;
    s32 c = rsin(M2C_FIELD(a, s16 *, 0x56)) * M2C_FIELD(a, s16 *, 0x44);

    M2C_FIELD(a, s32 *, 0x2C) += s;
    M2C_FIELD(a, s32 *, 0x34) -= c >> 4;
    if (b != 0) {
        return f_ProbeA02ActorForwardSceneCollision(a);
    }
    return 0;
}

extern s16 g_ScratchVectorA_s16Array[];
/* Builds an X/Z probe offset from yaw and field +0x80, supplies the vertical extent from +0x84/+0x86, and
 * tests the current A02 scene geometry. Returns whether the geometry query reports contact. */
s32 f_ProbeA02ActorForwardSceneCollision(u8 *a) {
    s16 z = (-rsin(M2C_FIELD(a, s16 *, 0x56)) * M2C_FIELD(a, s16 *, 0x80)) >> 12;
    s16 *v;

    v = g_ScratchVectorA_s16Array;
    v[0] = (rcos(M2C_FIELD(a, s16 *, 0x56)) * M2C_FIELD(a, s16 *, 0x80)) >> 12;
    v[1] = M2C_FIELD(a, s16 *, 0x86) - M2C_FIELD(a, s16 *, 0x84);
    v[2] = z;
    return func_801258A4(a + 0x2C, v) != 0;
}

typedef struct { s16 x, y, z, pad; } AreaSVec;
extern AreaSVec g_ScratchVectorA;
extern s32 D_8012C580[];
/* Tests the actor's position against the current interior/exterior floor geometry using the +0x2C coordinate
 * vector and the +0x84/+0x86 vertical extent. Caches a positive contact at +0x29; callers include Gran,
 * Charles, Tabby residents, and other A02 actors. */
s32 f_TestActorGroundContactAtCurrentPosition(u8 *a) {
    s16 y;

    if (a[0x29] == 0) {
        g_ScratchVectorA.x = 0;
        y = M2C_FIELD(a, s16 *, 0x86) - M2C_FIELD(a, s16 *, 0x84);
        g_ScratchVectorA.z = 0;
        g_ScratchVectorA.y = y;
        if (func_80125C5C(a + 0x2C, &g_ScratchVectorA, 0) > 0) {
            a[0x29] = 1;
        }
    }
    return a[0x29];
}

typedef struct { s16 a, b, c, d; } SpeedRow8010A8D0;
extern SpeedRow8010A8D0 D_800A455C_SpeedRowArray[];
extern SpeedRow8010A8D0 D_800A4574_SpeedRow;
extern u8 g_SceneState_u8Array[];
extern u16 g_CameraYaw_u16;
#define B8(o) (*(u8 *)(a + (o)))
#define I16(o) (*(s16 *)(a + (o)))
#define W16(o) (*(u16 *)(a + (o)))
void func_8010A8D0(u8 *a) {
    SpeedRow8010A8D0 *p;
    u32 acc;
    s32 four = 4;
    u16 dec, max;
    s32 t, step, dec2, v, ang;
    u16 ang2;
    u8 f;

    if (B8(0x174) & 0x30) {
        p = &D_800A4574_SpeedRow;
    } else {
        p = &D_800A455C_SpeedRowArray[B8(0x6D)];
    }
    acc = (u32)(p->a * 5) >> 2;
    dec = (u32)(p->b * 5) >> 2;
    max = (u32)(p->c * 5) >> 2;
    t = (p->d * 5) >> 2;
    dec2 = t - 0x240;
    step = t;
    if (g_SceneState_u8Array[0xE] != 0 && g_SceneState_u8Array[0x45] != 0) {
        v = 0xC0F;
        I16(0x15E) = v;
        max = v;
    } else if (B8(0x165) != 0) {
        acc = (u32)((s16)acc * 19) >> 4;
        dec = (s16)dec * 3;
        v = ((s16)max * 19) >> 4;
        I16(0x15E) = v;
        max = v;
    } else {
        switch ((s8)B8(0x14B)) {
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
        I16(0x15E) = v;
    }
    f = B8(0x147);
    if (f & 0x80) {
        W16(0x44) -= step;
        if (I16(0x44) <= 0) {
            W16(0x44) = 0;
            if (B8(0x149) == 4) {
                W16(0x56) = W16(0x172);
            }
            B8(0x149) = 2;
        }
        return;
    }
    ang = (((f & 0x7F) << 5) - g_CameraYaw_u16 + 0x1000) & 0xFFF;
    ang2 = ang;
    if ((u32)(((ang - W16(0x56)) & 0xFFF) - 0x601) < 0x3FF) {
        acc = four;
        if (B8(0x149) == acc) {
            W16(0x44) -= step;
            if (I16(0x44) <= 0) {
                W16(0x44) = max;
                B8(0x149) = 0;
                W16(0x56) = ang;
            }
            return;
        }
        if (I16(0x44) >= (s16)max * 3 / 4) {
            W16(0x172) = ang;
            B8(0x149) = acc;
            I16(0x96) = abs(I16(0x44)) / (s16)step - 7;
            if (I16(0x96) <= 0) {
                I16(0x96) = 1;
            }
            W16(0x44) -= step;
            return;
        }
        W16(0x44) -= dec;
        if (I16(0x44) < 0) {
            W16(0x44) = 0;
        }
        I16(0x56) = f_StepWrappedAngleToward(ang, I16(0x56), 0x80, acc);
    } else {
        if (B8(0x149) == 2) {
            B8(0x149) = 0;
            W16(0x44) += acc;
        } else if (B8(0x149) == 4) {
            W16(0x44) -= step;
            if (I16(0x44) <= 0) {
                W16(0x44) = max;
                B8(0x149) = 0;
                W16(0x56) = ang;
            }
        } else {
            if (I16(0x44) < (s16)acc) {
                W16(0x44) = acc;
            } else if (I16(0x15E) < I16(0x44)) {
                W16(0x44) -= dec2;
                if (I16(0x44) < I16(0x15E)) {
                    W16(0x44) = I16(0x15E);
                }
            } else {
                W16(0x44) += dec;
                if (I16(0x15E) < I16(0x44)) {
                    W16(0x44) = I16(0x15E);
                }
            }
            B8(0x149) = 0;
        }
        I16(0x56) = f_StepWrappedAngleToward(ang2, I16(0x56), 0x80, acc);
    }
}

typedef struct { u16 acc, inc, max, dec; } SpeedTbl;
extern SpeedTbl D_800A455C[];
extern SpeedTbl D_800A4574;
#define S16(o) (*(s16 *)(a + (o)))
#define U16(o) (*(u16 *)(a + (o)))
extern u8 g_TombaCutsceneControl;
extern u16 g_TombaTargetYaw;
extern u8 D_1F80027A;
extern u8 g_ItemUseState;
static inline void fall_step(u8 *a)
{
    func_8010B634(a);
    if (a[0x29] != 0) {
        if (*(s16 *)(a + 0x50) > 0x1E00) {
            f_PlaySoundEffect(3, 0, 0);
        }
        *(s16 *)(a + 0x50) = 0;
    } else {
        *(s16 *)(a + 0x50) += 0x800;
        if (*(s16 *)(a + 0x50) > 0x3000) {
            *(s16 *)(a + 0x50) = 0x3000;
        }
        *(s32 *)(a + 0x30) += *(s16 *)(a + 0x50) << 8;
    }
}
void func_8010ACB8(u8 *a)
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
        S16(0x15E) = ((s16)t->max * 19) >> 4;
    } else {
        switch ((s8)a[0x14B]) {
        case 1:
            S16(0x15E) = 0xC0F;
            break;
        case 2:
            S16(0x15E) = 0x110F;
            break;
        case 0:
        default:
            S16(0x15E) = t->max;
            break;
        }
    }
    c = a[0x147];
    if (c & 0x80) {
        U16(0x44) -= dec;
        if (S16(0x44) <= 0) {
            S16(0x44) = 0;
            a[0x149] = 2;
        }
    } else {
    ang = (((c & 0x7F) << 5) - g_CameraYaw_u16 + 0x1000) & 0xFFF;
    if (a[0x149] == 2) {
        a[0x149] = 0;
        U16(0x44) += acc;
    } else {
        if (S16(0x44) < (s16)acc) {
            S16(0x44) = acc;
        } else if (S16(0x15E) < S16(0x44)) {
            U16(0x44) -= dec2;
            if (S16(0x44) < S16(0x15E)) {
                S16(0x44) = S16(0x15E);
            }
        } else {
            U16(0x44) += inc;
            if (S16(0x15E) < S16(0x44)) {
                S16(0x44) = S16(0x15E);
            }
        }
        a[0x149] = 0;
    }
    S16(0x56) = f_StepWrappedAngleToward(ang, S16(0x56), 0x40, inc);
    }
}

typedef struct { s16 pad; s16 x; s16 pad2; s16 y; s16 pad3; s16 z; } PosV;
extern u8 g_Tomba[];
void func_8010AEC4(u8 *a)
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
s32 func_8010B068(u8 *a)
{
    u8 **pp;
    u8 *o;
    u8 *t;
    u8 *t2;
    s16 f;
    u16 x;

    if (a[0x180] != 0) {
        return 0;
    }
    if (D_1F80018E & 0x1000) {
        t = D_1F800184;
        a[5] = 0x1F;
        a[6] = 0;
        f = D_1F80018E;
        *(s16 *)(a + 0x152) = f;
        *(u8 **)(a + 0x10) = t;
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
                *(u8 **)(a + 0x10) = D_1F800184;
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
                a[0x61] = 0x80;
                a[5] = 0x1F;
                a[6] = 6;
                x = D_1F80018E;
                *(u8 **)(a + 0x10) = t2;
                *(s16 *)(a + 0x152) = x;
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
void func_8010B2D0(u8 *a) {
    AreaPadAnalog *p = &g_ControllerTypeId;
    u8 m;

    if (p->y + p->x != 0 && p->type == 7) {
        m = p->mag1;
        if (m < p->mag0) {
            m = p->mag0;
        }
        a[0x14B] = m;
        a[0x147] = ((u32)ratan2((s8)p->y, (s8)p->x) & 0xFFF) >> 5;
        return;
    }
    switch (g_ButtonsHeld & 0xF0) {
    case 0x20:
        a[0x147] = 0;
        break;
    case 0x80:
        a[0x147] = 0x40;
        break;
    case 0x10:
        a[0x147] = 0x60;
        break;
    case 0x40:
        a[0x147] = 0x20;
        break;
    case 0x30:
        a[0x147] = 0x70;
        break;
    case 0x60:
        a[0x147] = 0x10;
        break;
    case 0x90:
        a[0x147] = 0x50;
        break;
    case 0xC0:
        a[0x147] = 0x30;
        break;
    default:
        a[0x147] |= 0x80;
        a[0x14B] = 0;
        return;
    }
    a[0x14B] = 3;
}

void func_8010B458(u8 *a)
{
    u8 *t = a + 0x60;
    u8 *p = g_Tomba;
    PosV v;
    u8 *e;

    switch (a[4]) {
    case 0:
        a[0] = 2;
        f_InitializeTombaWeaponAttackActor(a);
        **(s16 **)(a + 0xC0) = -0x96;
        *(s16 *)(a + 0x54) = 0;
        *(s16 *)(a + 0x56) = 0;
        *(s16 *)(a + 0x58) = 0;
        a[4]++;
        f_SpawnLinkedActorTrailEffect(a, a[2] - 1);
        {
            s16 r = *(s16 *)(p + 0x56);

            *(s16 *)(t + 0xA) = 0x400;
            *(s16 *)(t + 8) = r;
        }
    case 1:
        switch (a[5]) {
        case 0:
            f_PlaySoundEffect(0xB, -2, 0);
            f_PlaySoundEffect(0x22, 0, 0);
            a[5]++;
            break;
        case 1:
            if (p[0x146] == 2) {
                v.x = *(s16 *)(a + 0x2E);
                v.y = *(s16 *)(a + 0x32) + 0x5A;
                v.z = *(s16 *)(a + 0x36);
                f_PlaySoundEffect(0x32, 0, 0);
                e = f_SpawnTransientEffectAtFixedPosition(0x13, &v, -0x50);
                if (e != NULL) {
                    e[0x28] |= 0x80;
                }
                f_SpawnImpactTransientEffect(2, &v, 0, t + 8);
                a[5]++;
            }
            break;
        }
        if (p[0x146] == 0) {
            a[4] = 2;
        }
        f_AttachWeaponActorToTombaHand(a, 1);
        a[1] = 1;
        break;
    case 2:
        a[4]++;
        break;
    case 3:
        func_8007AB44(a);
        break;
    }
}

typedef struct { u8 pad0[7]; u8 unk7; u8 pad8[0x29]; u8 unk31; s16 unk32; } AreaState808_7;
#define H(p, o) (*(s16 *)((u8 *)(p) + (o)))
#define U_d0c0(p, o) (*(u16 *)((u8 *)(p) + (o)))
extern AreaState808_7 g_SceneState;
extern s16 g_WaterHeight;
extern s16 g_GroundHeight;
extern s16 g_GroundFlags_s16;
s32 func_8010B634(u8 *a) {
    u16 r;
    u8 *p;
    u8 *g;
    s16 s;
    s16 c;

    H(a, 0x6A) = 0;
    if (a[0x29] == 0) {
    U_d0c0(a, 0x32) += 0x20;
    if (H(a, 0x17E) >= 0) {
        r = U_d0c0(a, 0x80);
    } else {
        r = H(a, 0x80) / 2;
    }
    p = a + 0x2C;
    g_ScratchVectorA.x = 0;
    g_ScratchVectorA.y = H(a, 0x62);
    g_ScratchVectorA.z = 0;
    a[0x29] = func_80125C5C(p, &g_ScratchVectorA, 1);
    if (a[0x29] == 0) {
        s = (-rsin(H(a, 0x56)) * (s16)r) >> 12;
        c = (rcos(H(a, 0x56)) * (s16)r) >> 12;
        g_ScratchVectorA.x = c;
        g_ScratchVectorA.y = H(a, 0x62);
        g_ScratchVectorA.z = s;
        a[0x29] = func_80125C5C(p, &g_ScratchVectorA, 1);
        if (a[0x29] == 0) {
            g_ScratchVectorA.x = -c;
            g_ScratchVectorA.y = H(a, 0x62);
            g_ScratchVectorA.z = -s;
            a[0x29] = func_80125C5C(p, &g_ScratchVectorA, 1);
            if (a[0x29] == 0) {
                g_WaterHeight = g_GroundHeight;
                goto end;
            }
        }
    }
    if (a[0x29] == 0xFF) {
        H(a, 0x32) = -0x80C;
        g_WaterHeight = -0x780;
    } else {
        g_WaterHeight = g_GroundHeight;
    }
    if (g_ScriptedInteractionMode == 0 && a[4] != 4 && a[5] < 2 && g_GroundFlags_s16 == 0x2009) {
        g = (u8 *)&g_SceneState;
        if (g[0xE] != 0 && g[0xF] == 7) {
            a[5] = 6;
            a[6] = 0;
            a[7] = 1;
        }
        g_GroundFlags_s16 = 0;
    }
    H(a, 0x6A) = g_GroundFlags_s16;
    a[0x29] &= 1;
    if (a[0x29] != 0) {
        H(a, 0x50) = 0;
        a[0x29] |= 0x80;
    }
    } else if (H(a, 0x36) >= 0x2AF9) {
        H(a, 0x6A) = 0x800;
    }
end:
    return a[0x29];
}

void func_8010B8B8(u8 *a)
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

#define H16(p, o) (*(s16 *)((u8 *)(p) + (o)))
#define U16_5dc5(p, o) (*(u16 *)((u8 *)(p) + (o)))
#define W32(p, o) (*(s32 *)((u8 *)(p) + (o)))
s32 func_801258A4(s32 *pos, s16 *off);
void func_8010BABC(u8 *a) {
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
        H16(a, 0x40) = 7;
        H16(a, 0x42) = 0;
        a[6]++;
    case 1:
        a[0x14B] = 3;
        a[0x147] &= 0x7F;
        func_8010A8D0(a);
        f_UpdateTombaGroundMovementAnimation(a, 0);
        c = (rcos(H16(a, 0x56)) * H16(a, 0x44)) >> 4;
        sn = (rsin(H16(a, 0x56)) * H16(a, 0x44)) >> 4;
        W32(a, 0x2C) += c;
        W32(a, 0x34) -= sn;
        v = g_ScratchVectorA_s16Array;
        v[0] = 0;
        v[1] = H16(a, 0x62);
        v[2] = 0;
        func_801258A4((s32 *)(a + 0x2C), v);
        f_AdvanceActorSkeletalAnimation(a);
        U16_5dc5(a, 0x32) += 10;
        func_8010B634(a);
        if (a[0x29] != 0 && (func_8010AEC4(a), a[0x29] != 0)) {
            if (H16(a, 0x50) > 0x1E00) {
                f_PlaySoundEffect(3, 0, 0);
            }
            H16(a, 0x50) = 0;
        } else {
            U16_5dc5(a, 0x50) += 0x800;
            if (H16(a, 0x50) > 0x3000) {
                H16(a, 0x50) = 0x3000;
            }
            W32(a, 0x30) += H16(a, 0x50) << 8;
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
        H16(a, 0x40) = 0x1E;
        a[6]++;
        break;
    case 3:
        f_AdvanceActorSkeletalAnimation(a);
        f_UpdateTombaModelOrientationFromFacing(a);
        if (--H16(a, 0x40) == 0) {
            g_TombaCutsceneControl = 1;
            a[4] = 4;
            a[5] = 0x20;
            a[6] = 0;
            a[7] = 0;
        }
        break;
    }
}

void func_8010BD80(u8 *a)
{
    u16 ang;

    switch (a[6]) {
    case 0:
        *(s16 *)(a + 0x58) = 0;
        g_TombaCutsceneControl = 0;
        a[6]++;
        f_SetTombaAnimationIfChanged(a, 2, 0);
    case 1:
        ang = g_TombaTargetYaw & 0xFFF;
        if ((*(s16 *)(a + 0x56) = f_StepWrappedAngleToward(ang, *(s16 *)(a + 0x56), 0x100)) == ang) {
            a[6]++;
            g_TombaCutsceneControl = 1;
        }
        break;
    case 2:
        break;
    }
    f_AdvanceActorSkeletalAnimation(a);
    func_8010B634(a);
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

extern s16 D_1F80026C;
extern s16 D_1F800270;
extern s16 D_1F800272;
extern s16 D_1F800276;
#define W(p, o) (*(s32 *)((u8 *)(p) + (o)))
/* f_CalculateYawFromPositionToPoint, inlined (int parameters) */
static inline s32 bebc_yaw(u8 *a, s32 x, s32 z) {
    return ratan2(H(a, 0x36) - z, x - H(a, 0x2E));
}
void func_8010BEBC(u8 *a) {
    u8 *b = *(u8 **)(a + 0x10);
    s32 dx;
    s32 dz;
    register s32 t asm("$2");
    u8 *p2;

    switch (a[6]) {
    case 0:
        f_ResetTombaControlState(a);
        if (H(a, 0x152) == 0x1200) {
            f_BeginScriptedInteractionAudio(1, 1);
            f_SetTombaAnimationIfChanged(a, 2, 6);
            H(a, 0x7C) = bebc_yaw(a, H(b, 0x2E), H(b, 0x36)) & 0xFFF;
            a[6] = 5;
        } else if (H(a, 0x152) == 0x1400) {
            f_SetTombaAnimationIfChanged(a, 2, 6);
            H(a, 0x7C) = bebc_yaw(a, H(b, 0x2E), H(b, 0x36)) & 0xFFF;
            a[6] = 8;
            f_SetCameraMode(1);
        } else if (H(a, 0x152) == 0x1800) {
            f_SetTombaAnimationIfChanged(a, 2, 6);
            H(a, 0x7C) = bebc_yaw(a, H(b, 0x2E), H(b, 0x36)) & 0xFFF;
            a[6] = 0xA;
        } else if (g_GameState.area == 7 && H(a, 0x152) == 0x1000) {
            a[6] = 2;
        } else {
            if (H(a, 0x152) == 0x1500) {
                g_ScriptedInteractionMode = 2;
            }
            if (H(a, 0x152) == 0x1000) {
                s32 p = *(u16 *)&D_1F800272;
                s32 q = *(u16 *)&D_1F800276;
                H(a, 0x7A) = p;
                H(a, 0x7E) = q;
            } else {
                s32 p = *(u16 *)&D_1F80026C;
                s32 q = *(u16 *)&D_1F800270;
                H(a, 0x7A) = p;
                H(a, 0x7E) = q;
            }
            do {
                dx = H(b, 0x2E) + H(a, 0x7A) - H(a, 0x2E);
                dz = H(b, 0x36) - H(a, 0x7E) - H(a, 0x36);
                H(a, 0x7C) = ratan2(-dz, dx) & 0xFFF;
                dx = (dx << 8) / 16;
                dz = (dz << 8) / 16;
            } while (0);
            /* an opaque copy: the stores below go through the call's a0 */
            __asm__("" : "=r"(p2) : "0"(a));
            H(p2, 0x4E) = dx;
            H(p2, 0x52) = dz;
            H(p2, 0x40) = 0x10;
            p2[6]++;
            f_SetTombaAnimationIfChanged(p2, 4, 6);
        }
        break;
    case 1:
        f_AdvanceActorSkeletalAnimation(a);
        W(a, 0x2C) += H(a, 0x4E) << 8;
        W(a, 0x34) += H(a, 0x52) << 8;
        if ((s16)(H(a, 0x40) % 7) == 0) {
            f_PlaySoundEffect(0, 5, 0);
        }
        if (--H(a, 0x40) == 0) {
            goto inc;
        }
        break;
    case 2:
        f_AdvanceActorSkeletalAnimation(a);
        if (H(a, 0x152) == 0x1100) {
            if (b[3] < 0x64 && H(a, 0x36) > H(b, 0x36)) {
                t = (U_d0c0(b, 0x56) + 0x400) & 0xFFF;
            } else {
                t = (U_d0c0(b, 0x56) - 0x400) & 0xFFF;
            }
        } else if (H(a, 0x152) == 0x1500) {
            t = 0x400;
        } else if (g_GameState.area == 7 && H(a, 0x152) == 0x1000) {
            t = f_CalculateYawFromPositionToPoint(a + 0x2C, H(b, 0x2E), H(b, 0x36)) & 0xFFF;
        } else {
            t = (U_d0c0(b, 0x56) - 0x400) & 0xFFF;
        }
        b = (u8 *)t;
        H(a, 0x56) = f_StepWrappedAngleToward((s32)b, H(a, 0x56), 0x100);
        if (H(a, 0x56) == (s32)b) {
            if (H(a, 0x152) == 0x1000) {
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
        if (H(a, 0x152) == 0x1000) {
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
        H(a, 0x2E) = U_d0c0(b, 0x2E) + U_d0c0(a, 0x7A);
        H(a, 0x36) = U_d0c0(b, 0x36) - U_d0c0(a, 0x7E);
        break;
    case 5:
        f_AdvanceActorSkeletalAnimation(a);
        H(a, 0x56) = f_StepWrappedAngleToward(H(a, 0x7C), H(a, 0x56), 0x100);
        if (H(a, 0x56) == H(a, 0x7C)) {
            a[5] = 4;
            a[6] = 0;
        }
        break;
    case 6:
        f_SetTombaAnimationIfChanged(a, 2, 6);
        a[6]++;
        H(a, 0x7C) = bebc_yaw(a, H(b, 0x2E), H(b, 0x36)) & 0xFFF;
    case 7:
        H(a, 0x56) = f_StepWrappedAngleToward(H(a, 0x7C), H(a, 0x56), 0x100);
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
        H(a, 0x56) = f_StepWrappedAngleToward(H(a, 0x7C), H(a, 0x56), 0x100);
        if (H(a, 0x56) == H(a, 0x7C)) {
            H(a, 0x40) = 0x3C;
            a[6]++;
            b[0] = 3;
            b[4] = 2;
            b[5] = 2;
            b[6] = 0;
        }
        break;
    case 9:
        f_AdvanceActorSkeletalAnimation(a);
        if (--H(a, 0x40) == 0) {
            f_RestorePreviousCameraMode();
            f_ResetTombaControlState(a);
            a[5] = 0;
            a[6] = 0;
            a[7] = 0;
        }
        break;
    case 10:
        f_AdvanceActorSkeletalAnimation(a);
        H(a, 0x56) = f_StepWrappedAngleToward(H(a, 0x7C), H(a, 0x56), 0x100);
        if (H(a, 0x56) == H(a, 0x7C)) {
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
#define S16(p, o) (*(s16 *)((u8 *)(p) + (o)))
extern s32 g_ContactAngle_s32;
extern u16 D_1F80008C;
void func_8010C510(u8 *a)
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

void func_8010C6E4(u8 *a)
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
    func_8010B634(a);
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
#define W_d1fb(p, o) (*(s32 *)((u8 *)(p) + (o)))
extern u8 g_MaxHp;
extern u8 g_StoredEquippedClothes;
extern u16 D_801FE0E0;
extern u8 g_DiscReadPending_s8Array;
extern s32 D_800ED014;
extern u32 g_CurrentAreaResourceOffsets[];
#define H(p,o) (*(s16 *)((u8 *)(p) + (o)))
#define H(p,o) (*(s16 *)((u8 *)(p) + (o)))
#define H(p,o) (*(s16 *)((u8 *)(p) + (o)))
void func_8010C8E4(u8 *a) {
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
            dz = 0x278B - U_d0c0(a, 0x36);
            dx = 0x2215 - U_d0c0(a, 0x2E);
            H(a, 0x7C) = ratan2(-dz, dx) & 0xFFF;
            q = dx << 8;
            if (q < 0) {
                q += 15;
            }
            q >>= 4;
            H(a, 0x52) = (dz << 8) / 16;
            H(a, 0x4E) = q;
            H(a, 0x40) = 0x10;
            f_SetTombaAnimationIfChanged(a, 4, 6);
            a[6]++;
        }
        break;
    case 1:
        f_AdvanceActorSkeletalAnimation(a);
        H(a, 0x56) = f_StepWrappedAngleToward(H(a, 0x7C), H(a, 0x56), 0x40);
        W_d1fb(a, 0x2C) += H(a, 0x4E) << 8;
        W_d1fb(a, 0x34) += H(a, 0x52) << 8;
        if (!(U_d0c0(a, 0x40) & 3) && H(a, 0x2E) < 0x22C4) {
            H(v, 2) = H(a, 0x2E);
            H(v, 6) = U_d0c0(a, 0x32) + U_d0c0(a, 0x84);
            H(v, 10) = U_d0c0(a, 0x36);
            f_SpawnTransientEffectAtFixedPosition(8, v, -0x50);
        }
        if (--H(a, 0x40) == 0) {
            a[6]++;
            f_SetTombaAnimationIfChanged(a, 2, 6);
        }
        break;
    case 2:
        f_AdvanceActorSkeletalAnimation(a);
        H(a, 0x56) = f_StepWrappedAngleToward(0, H(a, 0x56), 0x80);
        if (H(a, 0x56) == 0) {
            a[7] = 0;
            a[6]++;
            if (a[0x174] & 8) {
                a[0x18] = 0x20;
                a[0x1A] = 0x20;
                a[0x19] = 0x20;
                a[0xD] |= 0x20;
            }
        }
        break;
    case 3:
        f_AdvanceActorSkeletalAnimation(a);
        f = 0;
        if (g_MaxHp == H(a, 0x16E)) {
            f = 1;
        } else {
            f_GrantPickupHealth(a, 0x10);
            if (!(U_d0c0(a, 0x40) & 0xF)) {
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
            H(a, 0x40) = 0x14;
            a[6]++;
        }
        break;
    case 4:
        f_AdvanceActorSkeletalAnimation(a);
        if (--H(a, 0x40) == 0) {
            if (a[0x174] & 3) {
                f_ApplyTombaStatusCommand(a, 0xA);
                H(a, 0x40) = 0x1E;
            }
            a[6]++;
        }
        break;
    case 5:
        f_AdvanceActorSkeletalAnimation(a);
        if (H(a, 0x40) == 0) {
            if (a[0x174] & 4) {
                f_ApplyTombaStatusCommand(a, 7);
                H(a, 0x40) = 0x1E;
            }
            a[6]++;
        } else {
            H(a, 0x40)--;
        }
        break;
    case 6:
        f_AdvanceActorSkeletalAnimation(a);
        if (H(a, 0x40) == 0) {
            if (a[0x174] & 0x30) {
                f_ApplyTombaStatusCommand(a, 5);
                H(a, 0x40) = 0x1E;
            }
            a[6]++;
        } else {
            H(a, 0x40)--;
        }
        break;
    case 7:
        switch (a[7]) {
        case 0:
            if (H(a, 0x40) == 0) {
                if (U_d0c0(a, 0x17E) & 0x200) {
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
                    H(a, 0x40) = 5;
                } else {
                    a[6]++;
                }
            } else {
                H(a, 0x40)--;
            }
            break;
        case 1:
            f_AdvanceActorSkeletalAnimation(a);
            if (H(a, 0x40) == 0) {
                a[1] = 0;
                a[7]++;
            } else {
                H(a, 0x40)--;
            }
            break;
        case 2:
            if (D_801FE0E0 == 0) {
                a[7]++;
            } else {
                f_StopVoicePlayback();
            }
            break;
        case 3:
            {
            s32 i = U_d0c0(a, 0x17E) & 0xF;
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
    case 8:
        f_SetTombaAnimationIfChanged(a, 2, 6);
        if (g_ScriptedInteractionMode == 1) {
            a[6]++;
        } else {
            a[6] = 0xA;
        }
        break;
    case 9:
        f_AdvanceActorSkeletalAnimation(a);
        H(a, 0x56) = f_StepWrappedAngleToward(0x800, H(a, 0x56), 0x80);
        if (H(a, 0x56) == 0x800) {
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

void func_8010CFAC(u8 *a)
{
    u8 *t = *(u8 **)(a + 0x10);

    switch (a[4]) {
    case 0:
        g_WaterHeight = 0;
        S16(a, 0x54) = 0;
        a[4]++;
        if (S16(t, 0x17E) >= 0) {
            S16(a, 0x40) = 0x50;
            S16(a, 0x42) = 0x6E;
        } else {
            S16(a, 0x40) = 0x28;
            S16(a, 0x42) = 0x37;
        }
        S16(a, 0xE) = 0;
        break;
    case 1:
        if ((a[1] = t[1]) == 0) {
            break;
        }
        if (g_GoldenPowder != 0 && abs(S16(t, 0x44)) > 0xC00 && !(g_FrameCounter & 7)) {
            f_SpawnFlaggedTransientEffectAtFixedPosition(0x2C, t + 0x2C, -0x14);
        }
        if (S16(t, 0x17E) >= 0) {
            S16(a, 0x40) = 0x50;
            S16(a, 0x42) = 0x6E;
        } else {
            S16(a, 0x40) = 0x28;
            S16(a, 0x42) = 0x37;
        }
        *(s32 *)(a + 0x2C) = *(s32 *)(t + 0x2C);
        *(s32 *)(a + 0x30) = *(s32 *)(t + 0x30);
        *(s32 *)(a + 0x34) = *(s32 *)(t + 0x34);
        if (t[0x29] != 0) {
            S16(a, 0x48) = S16(t, 0x2E);
            S16(a, 0x4A) = S16(t, 0x32) + S16(t, 0x84);
            S16(a, 0x4C) = S16(t, 0x36);
            S16(a, 0x56) = S16(t, 0x140);
            S16(a, 0x58) = S16(t, 0x142);
        } else if (t[0x16B] == 8) {
            u16 x = S16(a, 0x2E);
            u16 z = S16(a, 0x36);
            u16 h;
            u16 g;

            S16(a, 0x48) = x;
            h = D_800BF812;
            g = D_1F800210;
            S16(a, 0x4C) = z;
            S16(a, 0x58) = 0;
            S16(a, 0x56) = g;
            S16(a, 0x4A) = h;
        } else if (g_WaterHeight != 0) {
            S16(a, 0x4A) = g_WaterHeight;
            S16(a, 0x48) = S16(a, 0x2E);
            S16(a, 0x4C) = S16(a, 0x36);
        } else {
            a[1] = 0;
        }
        if (a[1] != 0) {
            S16(a, 0x4E) = 0x80 - ((S16(a, 0x4A) - S16(t, 0x32) - 0x78) >> 2);
            if (S16(a, 0x4E) < 0) {
                S16(a, 0x4E) = 0;
                a[1] = 0;
            } else if (S16(a, 0x4E) > 0x80) {
                S16(a, 0x4E) = 0x80;
            }
            S16(a, 0x50) = 0x100 - ((S16(a, 0x4A) - S16(t, 0x32) - 0x78) >> 2);
            if (S16(a, 0x50) < 0) {
                S16(a, 0x50) = 0;
                a[1] = 0;
            } else if (S16(a, 0x50) > 0x100) {
                S16(a, 0x50) = 0x100;
            }
        }
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

extern u16 g_ButtonsPressedThisFrame;
extern u16 g_AttackButton;
extern u16 g_ScriptedButtonsPressed;
extern u16 g_ScriptedButtonsHeld;
extern s16 D_1F8001C6;
extern u8 D_800BF81E;
static inline s32 d288_grab(u8 *a) {
    s32 r;

    if (g_ButtonsPressedThisFrame & g_AttackButton) {
        r = func_8010B068(a);
        if (r != 0) {
            if (r == 1) {
                a[0] = 3;
                a[4] = 4;
                a[5] = 0x25;
                a[6] = 0;
                g_ScriptedButtonsPressed = 0;
                g_ScriptedButtonsHeld = 0;
            }
            return 1;
        }
        return 0;
    }
    return 0;
}
void func_8010D288(u8 *a) {
    s16 *v;
    s32 c;
    s32 sn;
    s32 x;
    s32 t;
    s32 s;
    u8 *e;
    PosV w;

    switch (a[6]) {
    case 0:
        H16(a, 0x44) = 0;
        if (a[0x165] != 0) {
            f_SetTombaAnimationIfChanged(a, 0x11, 4);
        } else {
            f_SetTombaAnimationIfChanged(a, 2, 4);
        }
        H16(a, 0x14E) = 0;
        a[7] = 0;
        a[6]++;
    case 1:
    case 2:
    case 3:
        func_8010B2D0(a);
        func_8010A8D0(a);
        c = (rcos(H16(a, 0x56)) * H16(a, 0x44)) >> 4;
        sn = (rsin(H16(a, 0x56)) * H16(a, 0x44)) >> 4;
        W32(a, 0x2C) += c;
        W32(a, 0x34) -= sn;
        v = g_ScratchVectorA_s16Array;
        v[0] = 0;
        v[1] = H16(a, 0x62);
        v[2] = 0;
        func_801258A4((s32 *)(a + 0x2C), v);
        if (d288_grab(a) == 0) {
            if (a[0x147] & 0x80) {
                if (g_ScriptedInteractionMode == 0) {
                    s = f_AdvanceActorSkeletalAnimation(a);
                    if (a[0x165] != 0) {
                        f_SetTombaAnimationIfChanged(a, 0x11, 2);
                    } else {
                        if (a[0x46] == 0x11) {
                            f_SetTombaAnimationIfChanged(a, 2, 2);
                        }
                        f_UpdateTombaIdleAnimationSequence(a, s);
                    }
                } else {
                    f_SetTombaAnimationIfChanged(a, 2, 4);
                    f_AdvanceActorSkeletalAnimation(a);
                }
            } else {
                a[5] = 1;
                a[6] = 0;
                f_UpdateTombaGroundMovementAnimation(a, 1);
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
            }
        }
        break;
    }
    func_8010B634(a);
    if (a[0x29] != 0) {
        if (H16(a, 0x50) > 0x1E00) {
            f_PlaySoundEffect(3, 0, 0);
        }
        H16(a, 0x50) = 0;
    } else {
        U16_5dc5(a, 0x50) += 0x800;
        if (H16(a, 0x50) > 0x3000) {
            H16(a, 0x50) = 0x3000;
        }
        W32(a, 0x30) += H16(a, 0x50) << 8;
    }
    if (a[5] < 2 && (H16(a, 0x6A) & 0xF000) == 0x1000 && abs((s16)(-0x8000 - (U16_5dc5(a, 0x56) << 4))) < 0x2001) {
        a[5] = 5;
        a[6] = 0;
        a[7] = 0;
    }
    if (a[5] == 0) {
        if (a[4] != 4) {
            t = 0x6C;
            if (H16(a, 0x17E) & 0x8000) {
                t = 0x82;
            }
            x = U16_5dc5(a, 0x2E) - 0x2300;
            if ((u16)(t + x) <= t * 2 && (u32)(U16_5dc5(a, 0x36) - 0x2937) < 0x9F &&
                (u16)(U16_5dc5(a, 0x32) + 0xDAC) < 0x141) {
                D_1F8001C6 = 1;
                a[5] = 6;
                a[6] = 0;
                a[7] = 0;
            }
        }
        D_800BF81E = 1;
    }
}

void func_8010D6B4(u8 *a) {
    s16 *v;
    s32 c;
    s32 sn;
    s32 x;
    s32 t;
    u8 *e;
    PosV w;

    switch (a[6]) {
    case 0:
        H16(a, 0x40) = 7;
        H16(a, 0x42) = 0;
        a[7] = 0;
        a[6]++;
    case 1:
        func_8010B2D0(a);
        func_8010A8D0(a);
        f_UpdateTombaGroundMovementAnimation(a, 0);
        c = (rcos(H16(a, 0x56)) * H16(a, 0x44)) >> 4;
        sn = (rsin(H16(a, 0x56)) * H16(a, 0x44)) >> 4;
        W32(a, 0x2C) += c;
        W32(a, 0x34) -= sn;
        v = g_ScratchVectorA_s16Array;
        v[0] = 0;
        v[1] = H16(a, 0x62);
        v[2] = 0;
        func_801258A4((s32 *)(a + 0x2C), v);
        f_AdvanceActorSkeletalAnimation(a);
        if (d288_grab(a) == 0 && a[0x149] == 2) {
            a[5] = 0;
            a[6] = 0;
            if (a[0x165] != 0) {
                f_SetTombaAnimationIfChanged(a, 0x11, 4);
            } else {
                f_SetTombaAnimationIfChanged(a, 2, 8);
            }
        }
        if (a[0x149] == 4 && !(g_FrameCounter & 3)) {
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
        }
        func_8010AEC4(a);
        func_8010B634(a);
        if (a[0x29] != 0) {
            if (H16(a, 0x50) > 0x1E00) {
                f_PlaySoundEffect(3, 0, 0);
            }
            H16(a, 0x50) = 0;
        } else {
            U16_5dc5(a, 0x50) += 0x800;
            if (H16(a, 0x50) > 0x3000) {
                H16(a, 0x50) = 0x3000;
            }
            W32(a, 0x30) += H16(a, 0x50) << 8;
        }
        if (a[5] < 2 && (H16(a, 0x6A) & 0xF000) == 0x1000 && abs((s16)(-0x8000 - (U16_5dc5(a, 0x56) << 4))) < 0x2001) {
            a[5] = 5;
            a[6] = 0;
            a[7] = 0;
        }
        if (a[5] == 1) {
            if (a[4] != 4) {
                t = 0x6C;
                if (H16(a, 0x17E) & 0x8000) {
                    t = 0x82;
                }
                x = U16_5dc5(a, 0x2E) - 0x2300;
                if ((u16)(t + x) <= t * 2 && (u32)(U16_5dc5(a, 0x36) - 0x2937) < 0x9F &&
                    (u16)(U16_5dc5(a, 0x32) + 0xDAC) < 0x141) {
                    D_1F8001C6 = 1;
                    a[5] = 6;
                    a[6] = 0;
                    a[7] = 0;
                }
            }
            D_800BF81E = 1;
        }
        break;
    }
}

u8 *func_8007AB20();
void func_8010B458(u8 *);
void func_8010DA78(u8 *a)
{
    u8 *p;
    s32 k;

    k = a[6];
    switch (k) {
    case 0:
        p = func_8007AB20();
        if (p != NULL) {
            *(s16 *)(p + 0x2E) = I16(0x2E);
            *(s16 *)(p + 0x32) = I16(0x32);
            *(s16 *)(p + 0x36) = I16(0x36);
            *(s16 *)(p + 0x56) = I16(0x56);
            *(void **)(p + 0x1C) = func_8010B458;
            p[2] = 7;
        }
        a[0x146] = 1;
        a[6]++;
        f_SetTombaAnimationIfChanged(a, 0x99, 5);
        I16(0x40) = 0xD;
        break;
    case 1:
        f_AdvanceActorSkeletalAnimation(a);
        if (--I16(0x40) == 0) {
            a[0x146] = 2;
            I16(0x40) = 3;
            a[6]++;
            (*(u8 **)(a + 0x10))[0x2B] = k;
        }
        break;
    case 2:
        if (--I16(0x40) == 0) {
            a[0x146] = 0;
            a[5] = 0;
            a[6] = 0;
            a[7] = 0;
            f_SetTombaAnimationIfChanged(a, 2, 6);
        }
        break;
    }
}

#define UH(p, o) (*(u16 *)((u8 *)(p) + (o)))
extern u8 g_CameraState_u8Array[];
/* func_8010F84C, inlined */
static inline void inl_8010F84C(u8 *a)
{
    u16 x = UH(a, 0x2E);

    if ((u16)(x - 0x1BF0) < 0x1A8) {
        if (H(a, 0x36) < 0x28E1) {
            H(a, 0x36) = 0x28E1;
        }
    } else if ((u16)(x - 0x1D98) < 0xD80) {
        if (H(a, 0x36) < 0x29E0) {
            H(a, 0x36) = 0x29E0;
        }
    } else if ((s16)x >= 0x2B18 && H(a, 0x36) < 0x297B) {
        H(a, 0x36) = 0x297B;
    }
}
void func_8010DBE4(u8 *a)
{
    u8 *t = *(u8 **)(a + 0x10);
    s32 x, z;
    s32 n;

    switch (a[6]) {
    case 0:
        func_8010B2D0(a);
        func_8010ACB8(a);
        if (H(a, 0x44) != 0) {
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
        H(t, 0x56) = H(a, 0x56) - 0xC00;
        x = (rcos(H(a, 0x56)) * H(a, 0x44)) >> 4;
        z = (rsin(H(a, 0x56)) * H(a, 0x44)) >> 4;
        W(t, 0x2C) += x;
        W(t, 0x34) -= z;
        inl_8010F84C(t);
        g_ScratchVectorA.x = 0;
        g_ScratchVectorA.y = H(t, 0x86) - H(t, 0x84);
        g_ScratchVectorA.z = 0;
        func_801258A4(t + 0x2C, &g_ScratchVectorA);
        x = (rcos(H(t, 0x56) + 0x400) * (H(a, 0x80) + H(t, 0x80) + 0x1E)) >> 12;
        z = (rsin(H(t, 0x56) + 0x400) * (H(a, 0x80) + H(t, 0x80) + 0x1E)) >> 12;
        H(a, 0x2E) = H(t, 0x2E) + x;
        H(a, 0x36) = H(t, 0x36) - z;
        g_ScratchVectorA.x = 0;
        g_ScratchVectorA.y = H(a, 0x62);
        g_ScratchVectorA.z = 0;
        func_801258A4(a + 0x2C, &g_ScratchVectorA);
        {
            u32 m, n;
            s16 h = H(a, 0x2E);

            m = g_ButtonsPressedThisFrame;
            n = g_AttackButton;
            H(t, 0x2E) = h - x;
            H(t, 0x36) = H(a, 0x36) + z;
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
        x = H(a, 0x7A) - H(t, 0x2E);
        z = H(a, 0x7E) - H(t, 0x36);
        do {
            x = (x << 8) / 16;
            z = (z << 8) / 16;
        } while (0);
        /* an opaque 1: it is loaded first and both the state increment and the call use it */
        __asm__("" : "=r"(n) : "0"(1));
        H(a, 0x4E) = x;
        H(a, 0x52) = z;
        H(a, 0x40) = 0x10;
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
        W(t, 0x2C) += H(a, 0x4E) << 8;
        W(t, 0x34) += H(a, 0x52) << 8;
        x = (rcos(H(t, 0x56) + 0x400) * (H(a, 0x80) + H(t, 0x80) + 0x1E)) >> 12;
        z = (rsin(H(t, 0x56) + 0x400) * (H(a, 0x80) + H(t, 0x80) + 0x1E)) >> 12;
        H(a, 0x2E) = H(t, 0x2E) + x;
        H(a, 0x36) = H(t, 0x36) - z;
        if (--H(a, 0x40) == 0) {
            a[6]++;
        }
        break;
    case 3:
        f_AdvanceActorSkeletalAnimation(a);
        {
            s16 r = f_StepWrappedAngleToward(0x400, H(a, 0x56), 0x80);
            s16 d = r - 0xC00;

            H(a, 0x56) = r;
            H(t, 0x56) = d;
            x = (rcos(d + 0x400) * (H(a, 0x80) + H(t, 0x80) + 0x1E)) >> 12;
        }
        z = (rsin(H(t, 0x56) + 0x400) * (H(a, 0x80) + H(t, 0x80) + 0x1E)) >> 12;
        H(a, 0x2E) = H(t, 0x2E) + x;
        H(a, 0x36) = H(t, 0x36) - z;
        if (H(a, 0x56) == 0x400) {
            a[6]++;
            t[0xBF] = 0;
            f_SetTombaAnimationIfChanged(a, 2, 6);
            H(a, 0x40) = 0x5A;
        }
        break;
    case 4:
        f_AdvanceActorSkeletalAnimation(a);
        if (--H(a, 0x40) == 0) {
            a[6]++;
            f_SetTombaAnimationIfChanged(a, 0xCD, 6);
            t[0xBF] = 1;
            H(a, 0x40) = 0x1E;
        }
        break;
    case 5:
        f_AdvanceActorSkeletalAnimation(a);
        if (--H(a, 0x40) == 0) {
            f_SetTombaAnimationIfChanged(a, 0xCE, 3);
            a[6] = 0;
            g_ScriptedInteractionMode = 0;
            func_801167A8();
            f_RestorePreviousCameraMode();
        }
        break;
    }
}

#define H16(p, o) (*(s16 *)((u8 *)(p) + (o)))
#define U16_5dc5(p, o) (*(u16 *)((u8 *)(p) + (o)))
#define W32(p, o) (*(s32 *)((u8 *)(p) + (o)))
void func_8010E1F4(u8 *a) {
    switch (a[6]) {
    case 0:
        f_SetTombaAnimationIfChanged(a, 0x63, 6);
        H16(a, 0x44) = -0x1400;
        a[6] = 2;
        H16(a, 0x4A) = -0x2E00;
        H16(a, 0x7C) = 0x800;
        a[0x145] = 1;
        break;
    case 1:
        f_SetTombaAnimationIfChanged(a, 0x63, 6);
        H16(a, 0x44) = 0x1400;
        H16(a, 0x4A) = -0x2E00;
        H16(a, 0x7C) = 0;
        a[0x145] = 1;
        a[6]++;
        break;
    case 2:
        f_AdvanceActorSkeletalAnimation(a);
        H16(a, 0x56) = f_StepWrappedAngleToward(H16(a, 0x7C), H16(a, 0x56), 0x80);
        U16_5dc5(a, 0x4A) += 0x360;
        if (H16(a, 0x4A) > 0) {
            a[0x145] = 2;
            a[6]++;
        }
        W32(a, 0x2C) += H16(a, 0x44) << 8;
        W32(a, 0x30) += H16(a, 0x4A) << 8;
        break;
    case 3:
        f_AdvanceActorSkeletalAnimation(a);
        H16(a, 0x56) = f_StepWrappedAngleToward(H16(a, 0x7C), H16(a, 0x56), 0x80);
        U16_5dc5(a, 0x4A) += 0x360;
        if (H16(a, 0x4A) > 0x2E00) {
            H16(a, 0x4A) = 0x2E00;
        }
        W32(a, 0x2C) += H16(a, 0x44) << 8;
        W32(a, 0x30) += H16(a, 0x4A) << 8;
        if (func_8010B634(a) != 0) {
            f_PlaySoundEffect(3, 0, 0);
            a[0x145] = 0;
            H16(a, 0x44) = 0;
            a[5] = 0;
            a[6] = 0;
        }
        break;
    }
}

static inline s32 e3d8_probe(s32 *pos, u8 *a) {
    s16 *v = g_ScratchVectorA_s16Array;

    v[0] = 0;
    v[1] = H(a, 0x62);
    v[2] = 0;
    return func_80125C5C(pos, v, 0);
}
void func_8010E3D8(u8 *a) {
    s16 *v;
    s32 c;
    s32 sn;
    s16 dx;
    s16 dz;

    switch (a[6]) {
    case 0:
        {
            if (a[7] == 0) {
                dx = 0x2300 - U_d0c0(a, 0x2E);
                dz = 0x2968 - U_d0c0(a, 0x36);
            } else {
                dx = 0x26E8 - U_d0c0(a, 0x2E);
                dz = 0x2A40 - U_d0c0(a, 0x36);
            }
            H(a, 0x7C) = ratan2(-dz, dx) & 0xFFF;
            a[6]++;
            H(a, 0x40) = 10;
            H(a, 0x4E) = (dx << 8) / 10;
            H(a, 0x52) = (dz << 8) / 10;
            f_SetTombaAnimationIfChanged(a, 4, 6);
        }
        break;
    case 1:
        H(a, 0x56) = f_StepWrappedAngleToward(H(a, 0x7C), H(a, 0x56), 0x100);
        f_AdvanceActorSkeletalAnimation(a);
        W(a, 0x2C) += H(a, 0x4E) << 8;
        W(a, 0x34) += H(a, 0x52) << 8;
        if (--H(a, 0x40) == 0) {
            a[6]++;
            f_SetTombaAnimationIfChanged(a, 2, 6);
        }
        break;
    case 2:
        f_AdvanceActorSkeletalAnimation(a);
        H(a, 0x56) = f_StepWrappedAngleToward(0xC00, H(a, 0x56), 0x100);
        if (H(a, 0x56) == 0xC00) {
            if (a[7] == 0) {
                a[0x29] = 0;
                g_WaterHeight = 0;
                H(a, 0x32) += 0x40;
                H(a, 0x36) -= 0x6E;
                f_SetTombaAnimationIfChanged(a, 0x42, 4);
            } else {
                f_SetTombaAnimationIfChanged(a, 0x41, 4);
            }
            a[6]++;
        }
        break;
    case 3:
        f_AdvanceActorSkeletalAnimation(a);
        if (a[7] == 0) {
            H(a, 0x32) += 0x14;
            if (H(a, 0x32) > -0x848) {
                H(a, 0x32) = -0x848;
            }
            if (H(a, 0x32) >= -0xADB) {
                H(a, 0x6A) = 0x2009;
            }
        } else {
            H(a, 0x32) -= 0x14;
            if (H(a, 0x32) < -0xCE4) {
                H(a, 0x32) = -0xCE4;
            }
            if (H(a, 0x32) < -0xA78) {
                H(a, 0x6A) = 0x2009;
            }
        }
        goto snd;
    case 4:
        f_AdvanceActorSkeletalAnimation(a);
        if (a[7] == 0) {
            H(a, 0x32) += 0x14;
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
            H(a, 0x32) -= 0x14;
            if (H(a, 0x32) < -0xC7C) {
                H(a, 0x32) = -0xC7C;
                a[6] = 6;
                f_SetTombaAnimationIfChanged(a, 0x19, 2);
            }
        }
    snd:
        if (!(g_FrameCounter & 3)) {
            f_PlaySoundEffect(5, 3, -0x3C);
        }
        break;
    case 5:
        f_AdvanceActorSkeletalAnimation(a);
        H(a, 0x56) = f_StepWrappedAngleToward(0x400, H(a, 0x56), 0x100);
        if (H(a, 0x56) == 0x400) {
            a[4] = 4;
            a[5] = 0x24;
            a[6] = 0;
        }
        break;
    case 6:
        if (H(a, 0x17E) >= 0) {
            H(a, 0x32) -= 0x30;
        } else {
            H(a, 0x32) -= 0x18;
        }
        f_AdvanceActorSkeletalAnimation(a);
        if (U_d0c0(*(u8 **)(a + 0x38), 2) >= 2) {
            H(a, 0x44) = 0x1800;
            a[0x145] = 1;
            H(a, 0x4A) = 0;
            a[6]++;
        }
        break;
    case 7:
        c = (rcos(H(a, 0x56)) * H(a, 0x44)) >> 4;
        sn = (rsin(H(a, 0x56)) * H(a, 0x44)) >> 4;
        W(a, 0x2C) += c;
        W(a, 0x34) -= sn;
        H(a, 0x4A) += 0x580;
        if (H(a, 0x4A) > 0) {
            a[0x145] = 2;
            a[6]++;
        }
        W(a, 0x30) += H(a, 0x4A) << 8;
        f_AdvanceActorSkeletalAnimation(a);
        break;
    case 8:
        c = (rcos(H(a, 0x56)) * H(a, 0x44)) >> 4;
        sn = (rsin(H(a, 0x56)) * H(a, 0x44)) >> 4;
        W(a, 0x2C) += c;
        W(a, 0x34) -= sn;
        H(a, 0x4A) += 0x360;
        if (H(a, 0x4A) > 0x3000) {
            H(a, 0x4A) = 0x3000;
        }
        W(a, 0x30) += H(a, 0x4A) << 8;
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

void func_8010EA30(u8 *a)
{
    s32 d;
    s32 e;

    switch (a[6]) {
    case 0:
        f_PlaySoundEffect(0x23, 0, 0);
        f_SetTombaAnimationIfChanged(a, 0x57, 0);
        I16(0x44) = 0x1000;
        I16(0x7C) = a[0x2B] << 4;
        a[6]++;
        break;
    case 1:
        f_AdvanceActorSkeletalAnimation(a);
        I16(0x56) = f_StepWrappedAngleToward((s16)(W16(0x7C) + 0x800), I16(0x56), 0x80);
        d = (rcos(I16(0x7C)) * I16(0x44)) >> 4;
        e = (rsin(I16(0x7C)) * I16(0x44)) >> 4;
        *(s32 *)(a + 0x2C) += d;
        *(s32 *)(a + 0x34) -= e;
        W16(0x44) -= 0x100;
        if (I16(0x44) < 0) {
            I16(0x44) = 0;
            a[6]++;
            f_SetTombaAnimationIfChanged(a, 2, 7);
        }
        break;
    case 2:
        f_AdvanceActorSkeletalAnimation(a);
        a[5] = 0;
        a[6] = 0;
        a[7] = 0;
        a[0] &= 3;
        break;
    }
}

void func_8010EBA8(u8 *a)
{
    u8 s;

    D_1F80027A = 1;
    a[0x17B] = 1;
    if (g_ItemUseState >= 3 && a[6] != 0) {
        f_UpdateTombaItemUseAndWarpAction();
        return;
    }
    s = a[6];
    switch (s) {
    case 0:
        g_SceneState_u8Array[6] = 0;
        f_QueueItemMessage(g_SceneState_u8Array[3], 1);
        if (g_SceneState_u8Array[2] == 2) {
            a[0] |= 2;
        } else if (g_SceneState_u8Array[2] == 3) {
            f_ResetTombaControlState(a);
            f_ConfigureTombaItemUsePresentation(a);
            return;
        }
        f_SetTombaAnimationIfChanged(a, 0x72, 0);
        a[6]++;
    case 1:
        if (f_AdvanceActorSkeletalAnimation(a) == 1) {
            a[6]++;
            f_SetTombaAnimationIfChanged(a, 0x73, 2);
        }
        break;
    case 2:
        if (f_AdvanceActorSkeletalAnimation(a) == 1) {
            if (g_ItemUseState == s) {
                a[5] = 0;
                a[6] = 0;
                a[7] = 0;
                a[0] &= 1;
                f_SetTombaAnimationIfChanged(a, 2, 5);
            } else {
                a[6]++;
            }
            g_SceneState_u8Array[2] = 0;
            g_SceneState_u8Array[6] = 1;
        }
        break;
    case 3:
        f_AdvanceActorSkeletalAnimation(a);
        break;
    }
}

extern u16 g_DashButton;
/* func_8010F948, inlined */
static inline void inl_8010F948(u8 *a)
{
    u8 *o = *(u8 **)(a + 0x10);

    switch (a[6]) {
    case 0:
        o[0x2B] = 1;
        a[6]++;
    case 1:
        f_AdvanceActorSkeletalAnimation(a);
        if (g_ScriptedInteractionMode == 0) {
            a[0x180] = 0x14;
            a[4] = 1;
            a[5] = 0;
            a[6] = 0;
            a[7] = 0;
            f_SetTombaAnimationIfChanged(a, 2, 6);
        }
        break;
    }
}
void func_8010ED88(u8 *a) {
    if ((g_ButtonsHeld & g_DashButton) || (a[0x174] & 0x30)) {
        a[0x165] = 1;
    } else {
        a[0x165] = 0;
    }
    switch (a[5]) {
    case 0x0:
        func_8010D288(a);
        if (g_ScriptedInteractionMode != 0 && a[5] == 0) {
            a[0] = 3;
            g_TombaCutsceneControl = 1;
            a[4] = 4;
            g_ScriptedButtonsPressed = 0;
            g_ScriptedButtonsHeld = 0;
        }
        break;
    case 0x1:
        func_8010D6B4(a);
        break;
    case 0x2:
        func_8010DBE4(a);
        if (g_ScriptedInteractionMode != 0 && a[5] == 2) {
            a[0] = 3;
            g_TombaCutsceneControl = 1;
            a[4] = 4;
            g_ScriptedButtonsPressed = 0;
            g_ScriptedButtonsHeld = 0;
        }
        break;
    case 0x3:
        func_8010DA78(a);
        break;
    case 0x4:
        inl_8010F948(a);
        break;
    case 0x5:
        func_8010E1F4(a);
        break;
    case 0x6:
        func_8010E3D8(a);
        break;
    case 0x7:
        func_8010EA30(a);
        break;
    case 0x11:
        f_UpdateTombaEquipmentChangeAction(a);
        break;
    case 0x12:
        func_8010EBA8(a);
        if (g_ScriptedInteractionMode != 0) {
            if (g_ItemUseState < 4) {
                a[0] = 3;
            }
            a[4] = 4;
            g_ScriptedButtonsPressed = 0;
            g_ScriptedButtonsHeld = 0;
        }
        break;
    case 0x38:
        func_8010B8B8(a);
        break;
    case 0x39:
        func_8010BABC(a);
        break;
    case 0x3A:
        f_UpdateTombaClothesTransformationAction(a);
        break;
    case 0x1B:
        f_UpdateTombaEvilPigRobePower(a);
        break;
    case 0x1F:
        func_8010BEBC(a);
        if (g_ScriptedInteractionMode != 0) {
            a[0] = 3;
            g_TombaCutsceneControl = 1;
            a[4] = 4;
            g_ScriptedButtonsPressed = 0;
            g_ScriptedButtonsHeld = 0;
        }
        break;
    }
}

extern u8 g_GameplayPhase;
extern u8 g_UsingItem;
extern s16 D_800E7EFE;
void func_8010F01C(u8 *a) {
    s32 k;

    switch (a[5]) {
    case 0x0:
        func_8010D288(a);
        break;
    case 0x1:
        func_8010D6B4(a);
        return;
    case 0x2:
        func_8010DBE4(a);
        if (g_ScriptedInteractionMode == 0) {
            g_TombaCutsceneControl = 0;
            a[4] = 1;
        }
        return;
    case 0x3:
        func_8010DA78(a);
        return;
    case 0x4:
        inl_8010F948(a);
        return;
    case 0x5:
        func_8010E1F4(a);
        return;
    case 0x6:
        func_8010E3D8(a);
        return;
    case 0x7:
        func_8010EA30(a);
        return;
    case 0x11:
        f_UpdateTombaEquipmentChangeAction(a);
        return;
    case 0x12:
        func_8010EBA8(a);
        break;
    case 0x38:
        func_8010B8B8(a);
        return;
    case 0x39:
        func_8010BABC(a);
        return;
    case 0x3A:
        f_UpdateTombaClothesTransformationAction(a);
        return;
    case 0x1B:
        f_UpdateTombaEvilPigRobePower(a);
        if (g_UsingItem != 0) {
            return;
        }
        g_ScriptedInteractionMode = 0;
        goto set20;
    case 0x1E:
        func_8010BD80(a);
        break;
    case 0x1F:
        func_8010BEBC(a);
        break;
    case 0x20:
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
    case 0x21:
        switch (a[6]) {
        case 0:
            a[6]++;
        case 1:
            f_AdvanceActorSkeletalAnimation(a);
            g_TombaCutsceneControl = 1;
            break;
        }
        break;
    case 0x22:
        switch (a[6]) {
        case 0:
            g_TombaCutsceneControl = 0;
            a[6]++;
        case 1:
            if (f_AdvanceActorSkeletalAnimation(a) == 1) {
                g_TombaCutsceneControl = 1;
            }
            if ((s32)D_1F800184 == 1) {
            zero:
                H(a, 0x50) = 0;
                H(a, 0x4A) = 0;
            } else {
            fall:
                func_8010B634(a);
                if (a[0x29] == 0) {
                    goto add;
                }
            land:
                if (H(a, 0x50) > 0x1E00) {
                    f_PlaySoundEffect(3, 0, 0);
                }
                H(a, 0x50) = 0;
            }
            break;
        }
        break;
    case 0x23:
        H(a, 0x58) = 0;
        g_TombaCutsceneControl = 0;
        a[5] = 0x1E;
        a[6]++;
        func_8010BD80(a);
        return;
    case 0x24:
        func_8010C510(a);
        return;
    case 0x25:
        func_8010C6E4(a);
        return;
    case 0x26:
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
                goto zero;
            }
            func_8010B634(a);
            if (a[0x29] == 0) {
                goto add;
            }
            __asm__ volatile(""); /* keeps this copy of the call apart from the one above */
            goto land;
        }
        break;
    case 0x27:
        f_AdvanceActorSkeletalAnimation(a);
        if (H(a, 0x44) == 0) {
            k = 2;
        } else {
            k = 4;
            if ((u16)(g_FrameCounter % 7) == 0) {
                f_PlaySoundEffect(0, 5, 0);
            }
        }
        f_SetTombaAnimationIfChanged(a, k, 2);
        goto fall;
    add:
        H(a, 0x50) += 0x800;
        if (H(a, 0x50) > 0x3000) {
            H(a, 0x50) = 0x3000;
        }
        W(a, 0x30) += H(a, 0x50) << 8;
        break;
    case 0x28:
        f_AdvanceActorSkeletalAnimation(a);
        if (g_GameplayPhase == 5 && a[6] == 0) {
            if (g_GameState.area == 7) {
                H(a, 0x32) += 0xA;
            }
            if (func_8010B634(a) != 0) {
                a[6]++;
                D_800E7EFE = 1;
            }
        }
        break;
    default:
        return;
    }
    if (g_ScriptedInteractionMode == 0) {
    set20:
        a[5] = 0x20;
        a[6] = 0;
    }
}

extern u8 g_InteriorTransitionGate;
void func_8010F63C(u8 *a) {
    u16 held;
    u16 pad;

    switch (a[4]) {
    case 0:
        f_InitializeTombaPlayerActor(a, 0);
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
        func_8010ED88(a);
        func_800597AC(a);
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
        func_8010F01C(a);
        func_800597AC(a);
        g_ButtonsPressedThisFrame = held;
        g_ButtonsHeld = pad;
        break;
    }
}

s32 func_8010F798(u8 *a) {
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

void func_8010F84C(u8 *a) {
    u16 x = M2C_FIELD(a, u16 *, 0x2E);

    if ((u16)(x - 0x1BF0) < 0x1A8) {
        if (M2C_FIELD(a, s16 *, 0x36) < 0x28E1) {
            M2C_FIELD(a, s16 *, 0x36) = 0x28E1;
        }
    } else if ((u16)(x - 0x1D98) < 0xD80) {
        if (M2C_FIELD(a, s16 *, 0x36) < 0x29E0) {
            M2C_FIELD(a, s16 *, 0x36) = 0x29E0;
        }
    } else if ((s16)x >= 0x2B18 && M2C_FIELD(a, s16 *, 0x36) < 0x297B) {
        M2C_FIELD(a, s16 *, 0x36) = 0x297B;
    }
}

extern s32 D_8012B5BC[];
void func_8010F8DC(u8 *a) {
    s32 d;

    if (a[5] < 2 && (M2C_FIELD(a, s16 *, 0x6A) & 0xF000) == 0x1000) {
        d = (s16)(-0x8000 - (M2C_FIELD(a, s16 *, 0x56) << 4));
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
extern u8 g_ScriptedInteractionMode;
typedef struct {
    s16 pad0;
    s16 x;
    s16 pad4;
    s16 y;
    s16 pad8;
    s16 z;
} HiPos;
void func_8010F948(u8 *a)
{
    u8 *o = *(u8 **)(a + 0x10);

    switch (a[6]) {
    case 0:
        o[0x2B] = 1;
        a[6]++;
    case 1:
        f_AdvanceActorSkeletalAnimation(a);
        if (g_ScriptedInteractionMode == 0) {
            a[0x180] = 0x14;
            a[4] = 1;
            a[5] = 0;
            a[6] = 0;
            a[7] = 0;
            f_SetTombaAnimationIfChanged(a, 2, 6);
        }
        break;
    }
}

extern u8 g_AreaSection;
void func_8010CFAC(u8 *a);
void func_8010F9E4(u8 *a) {
    u8 *e;
    s32 m;

    func_8010A6E8();
    a[1] = 1;
    m = g_GameplayPhase;
    M2C_FIELD(a, s16 *, 0x6A) = 0;
    if (m == 5) {
        if (g_AreaSection == 1) {
            goto c00;
        }
        M2C_FIELD(a, s16 *, 0x56) = 0x400;
    } else if (g_AreaSection == 8) {
        g_ScriptedInteractionMode = 2;
        a[4] = 4;
        M2C_FIELD(a, s16 *, 0x56) = 0x800;
    } else {
    c00:
        M2C_FIELD(a, s16 *, 0x56) = 0xC00;
    }
    M2C_FIELD(a, s16 *, 0x58) = 0;
    M2C_FIELD(a, s16 *, 0x172) = 0;
    f_SetTombaAnimationIfChanged(a, 2, 0);
    e = f_SpawnLinkedActorShadow(a);
    if (e != NULL) {
        M2C_FIELD(e, void **, 0x1C) = func_8010CFAC;
    }
    D_1F8001C6 = 0;
}

#define U(p, o) (*(u16 *)((p) + (o)))
#define S(p, o) (*(s16 *)((p) + (o)))
s32 func_8010FAB0(u8 *a, u16 *e)
{
    s16 m, m2;
    s16 dx, wx, dz, wz, adx, adz, px, pz;

    if (S(a, 0x17E) < 0) {
        m = 0x14;
        m2 = 0x28;
    } else {
        m = 0;
        m2 = 0;
    }
    dx = U(a, 0x2E) - e[0];
    adx = dx;
    wx = m + (e[1] + U(a, 0x80));
    px = wx;
    if ((u16)(dx + wx) > (s16)e[1] * 2 + S(a, 0x82) + m2) {
        return 0;
    }
    dz = U(a, 0x36) - e[2];
    adz = dz;
    wz = m + (e[3] + U(a, 0x80));
    pz = wz;
    if ((u16)(dz + wz) > (s16)e[3] * 2 + S(a, 0x82) + m2) {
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
        U(a, 0x2E) = e[0] + px;
        if (px < 0) {
            return 3;
        }
        return 1;
    }
    U(a, 0x36) = e[2] + pz;
    if (pz < 0) {
        return 2;
    }
    return 4;
}

s32 func_8010FBFC(u8 *a, u8 *b)
{
    s16 m;
    s16 dx, w, dz, adx, adz, px, pz;
    s32 k;

    m = 0;
    if (S(a, 0x17E) < 0) {
        m = 0x32;
    }
    dx = U(a, 0x2E) - U(b, 0x2E);
    adx = dx;
    w = m + (U(b, 0x80) + U(a, 0x80));
    px = w;
    if ((u16)(dx + w) > (k = S(b, 0x82) + S(a, 0x82) + m * 2)) {
        return 0;
    }
    dz = U(a, 0x36) - U(b, 0x36);
    adz = dz;
    if ((u16)(dz + w) > k) {
        return 0;
    }
    if ((u16)(U(a, 0x32) - U(b, 0x32) + (U(b, 0x84) + U(a, 0x84))) > S(a, 0x86) + S(b, 0x86)) {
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
        U(a, 0x2E) = U(b, 0x2E) + px;
        return 2;
    } else {
        U(a, 0x36) = U(b, 0x36) + pz;
        return 1;
    }
}

s32 func_8010FD30(u8 *a, s32 r, s32 h) {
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
void func_8010FE90(u8 *a, u8 *b)
{
    s32 *ang;
    s32 d;
    s32 m;

    if (f_TestActorCylinderOverlapWithRadius(a, b, *(s16 *)(b + 0x80)) == 0) {
        return;
    }
    ang = &g_ContactAngle_s32;
    {
        s32 temp_s0 = (s32) (rcos(*ang + 0x800) * (M2C_FIELD(a, s16 *, 0x80) + M2C_FIELD(b, s16 *, 0x80))) >> 0xC;
        s32 temp_lo = rsin(*ang + 0x800) * (M2C_FIELD(a, s16 *, 0x80) + M2C_FIELD(b, s16 *, 0x80));
        m = g_ScriptedInteractionMode;
        MEMBER_AT(s16, a, 0x2E) = (s16) (M2C_FIELD(b, u16 *, 0x2E) + temp_s0);
        M2C_FIELD(a, s16 *, 0x36) = (s16) (M2C_FIELD(b, u16 *, 0x36) - (temp_lo >> 0xC));
    }
    if (m != 0) {
        return;
    }
    {
        u16 w = *(u16 *)(a + 0x56);
        s32 v = *(u16 *)ang & 0xFFF;

        D_1F80018C = v;
        d = abs((s16)((v - w) << 4));
    }
    if (d < 0x4001 && (a[5] != 0x1F || b == *(u8 **)(a + 0x10))) {
        if (b[2] == 0xE) {
            D_1F80018E = 0x4400;
        } else {
            D_1F80018E = 0x4800;
        }
        D_1F800184 = b;
        b[0x2B] = 1;
        if (a[0x61] != 0x80) {
            D_800BF840 = 0x4D;
        }
    }
}

extern u16 g_ContactAngle;
extern u8 D_800BFABA;
void func_8010FFF4(u8 *a, u8 *b)
{
    s32 ang;
    s16 d;
    s32 s;
    s32 c;

    if (b[3] == 0) {
        func_8010FBFC(a, b);
        return;
    }
    if (f_TestActorCylinderOverlapWithRadius(a, b, S(b, 0x80) + 0x64) == 0) {
        return;
    }
    ang = g_ContactAngle & 0xFFF;
    if (!(a[0x174] & 7) && D_1F80018E == 0 && g_ScriptedInteractionMode == 0 && !(b[0] & 2) && D_800BFABA != 0) {
        if (b[3] < 0x64) {
            d = -0x400;
            if (S(b, 0x36) > S(a, 0x36)) {
                d = 0x400;
            }
        } else {
            d = 0x400;
        }
        s = (rcos(S(b, 0x56) + d) * (S(b, 0x80) + S(a, 0x80) + 0x78)) >> 12;
        c = (rsin(S(b, 0x56) + d) * (S(b, 0x80) + S(a, 0x80) + 0x78)) >> 12;
        if (abs((s16)((ang - U(a, 0x56)) << 4)) < 0x2001 && (a[5] != 0x1F || b == *(u8 **)(a + 0x10))) {
            D_1F80018E = 0x1100;
            D_1F800184 = b;
            D_1F80026C = s;
            D_1F800270 = c;
            D_800BF840 = 0x4E;
        }
    }
    func_8010FBFC(a, b);
}

void func_801101D4(u8 *a, u8 *b, s32 k)
{
    s16 ang;

    if (f_TestActorCylinderOverlapWithRadius(a, b, *(s16 *)(b + 0x80) * k) == 0) {
        return;
    }
    ang = g_ContactAngle & 0xFFF;
    if ((b[2] == 0x25 || !(*(s16 *)(a + 0x17E) & 0x8200)) && D_1F80018E == 0 && g_ScriptedInteractionMode == 0 && !(b[0] & 2)) {
        if (abs((s16)((ang - *(u16 *)(a + 0x56)) << 4)) < 0x2001 && (a[5] != 0x1F || b == *(u8 **)(a + 0x10))) {
            do {
                D_1F80018E = 0x1200;
            } while (0);
            D_1F800184 = b;
            D_800BF840 = 0x4B;
        }
    }
    if (*(s16 *)(a + 0x80) + *(s16 *)(b + 0x80) >= D_1F80008C) {
        s32 s;
        s32 c;

        ang += 0x800;
        s = (rcos(ang) * (*(s16 *)(a + 0x80) + *(s16 *)(b + 0x80))) >> 12;
        c = rsin(ang) * (*(s16 *)(a + 0x80) + *(s16 *)(b + 0x80));
        *(s16 *)(a + 0x2E) = *(u16 *)(b + 0x2E) + s;
        *(s16 *)(a + 0x36) = *(u16 *)(b + 0x36) - (c >> 12);
    }
}

void func_80110370(u8 *a, u8 *b)
{
    s16 ang;

    if (*(u16 *)(a + 0x17E) & 0x200) {
        return;
    }
    if (f_TestActorCylinderOverlapWithRadius(a, b, *(s16 *)(b + 0x80) + 0x96) == 0) {
        return;
    }
    ang = *(u16 *)&g_ContactAngle_s32 & 0xFFF;
    if (!(*(s16 *)(a + 0x17E) & 0x8000) && D_1F80018E == 0 && g_ScriptedInteractionMode == 0 && !(b[0] & 2)) {
        if (abs((s16)((ang - *(u16 *)(a + 0x56)) << 4)) < 0x2001 && (a[5] != 0x1F || b == *(u8 **)(a + 0x10))) {
            D_1F80018E = 0x1400;
            D_1F800184 = b;
            D_800BF840 = 0x4B;
        }
    }
    if (b[0] & 2) {
        if (D_1F80008C <= *(s16 *)(b + 0x80)) {
            b[0x29] = 1;
        }
    } else if (*(s16 *)(a + 0x80) + *(s16 *)(b + 0x80) >= D_1F80008C) {
        s32 temp_s0;
        s32 temp_lo;

        ang += 0x800;
        temp_s0 = (s32) (rcos(ang) * (M2C_FIELD(a, s16 *, 0x80) + M2C_FIELD(b, s16 *, 0x80))) >> 0xC;
        temp_lo = rsin(ang) * (M2C_FIELD(a, s16 *, 0x80) + M2C_FIELD(b, s16 *, 0x80));
        M2C_FIELD(a, s16 *, 0x2E) = (s16) (M2C_FIELD(b, u16 *, 0x2E) + temp_s0);
        M2C_FIELD(a, s16 *, 0x36) = (s16) (M2C_FIELD(b, u16 *, 0x36) - (temp_lo >> 0xC));
    }
}

extern u8 D_800BF9C7;
extern u8 g_EventBuryItInTheSand;
void func_8011053C(u8 *a, u8 *b)
{
    s16 ang;
    u8 k;

    if (b[0] & 2) {
        return;
    }
    if (f_TestActorCylinderOverlapWithRadius(a, b, *(s16 *)(b + 0x80) * 3) == 0) {
        return;
    }
    if (g_ScriptedInteractionMode == 0 && (u16)(*(u16 *)(a + 0x2E) - *(u16 *)(b + 0x2E) + 0x96) < 0x12D) {
        if (a[5] < 2) {
            if (!(D_800BF9C7 & 0x80)) {
                g_ScriptedInteractionMode = 2;
                b[0x29] = 1;
            }
        } else if (g_EventBuryItInTheSand != 0xFF && a[5] == 2) {
            k = (*(u8 **)(a + 0x10))[8];
            if (k == a[5]) {
                a[6] = 1;
                *(s16 *)(a + 0x7A) = 0x230C;
                g_ScriptedInteractionMode = k;
                *(s16 *)(a + 0x7E) = 0x2B4E;
            }
        }
    }
    if (*(s16 *)(a + 0x80) + *(s16 *)(b + 0x80) >= D_1F80008C) {
        s32 s;
        s32 c;

        ang = (g_ContactAngle + 0x800) & 0xFFF;
        s = (rcos(ang) * (*(s16 *)(a + 0x80) + *(s16 *)(b + 0x80))) >> 12;
        c = rsin(ang) * (*(s16 *)(a + 0x80) + *(s16 *)(b + 0x80));
        *(s16 *)(a + 0x2E) = *(u16 *)(b + 0x2E) + s;
        *(s16 *)(a + 0x36) = *(u16 *)(b + 0x36) - (c >> 12);
    }
}

void func_801106F0(u8 *a, u8 *b)
{
    s16 ang;

    if (*(s16 *)(a + 0x17E) & 0x8200) {
        if (f_TestActorCylinderOverlapWithRadius(a, b, *(s16 *)(b + 0x80)) == 0) {
            return;
        }
        ang = g_ContactAngle & 0xFFF;
    } else {
        if (f_TestActorCylinderOverlapWithRadius(a, b, *(s16 *)(b + 0x80) * 2) == 0) {
            return;
        }
        b[0x2B] = 1;
        if (D_1F80008C > *(s16 *)(a + 0x80) + *(s16 *)(b + 0x80) + 0x5A) {
            return;
        }
        b[0x2B] = 2;
        ang = g_ContactAngle & 0xFFF;
        if (g_ScriptedInteractionMode == 0 && !(b[0] & 2) && abs((s16)((ang - *(u16 *)(a + 0x56)) << 4)) < 0x2001) {
            D_1F80018E = 0x4000;
            D_1F800184 = b;
            D_800BF840 = 0x4C;
        }
    }
    if (*(s16 *)(a + 0x80) + *(s16 *)(b + 0x80) >= D_1F80008C) {
        s32 s;
        s32 c;

        ang += 0x800;
        s = (rcos(ang) * (*(s16 *)(a + 0x80) + *(s16 *)(b + 0x80))) >> 12;
        c = rsin(ang) * (*(s16 *)(a + 0x80) + *(s16 *)(b + 0x80));
        *(s16 *)(a + 0x2E) = *(u16 *)(b + 0x2E) + s;
        *(s16 *)(a + 0x36) = *(u16 *)(b + 0x36) - (c >> 12);
    }
}

s32 func_801108A0(u8 *a, u8 *b, u8 *c)
{
    s32 r;
    u8 k;
    u16 d;

    s32 w;

    r = 0x32;
    if (a[0xD] & 0x10) {
        r = 0x5A;
    }
    if ((u16)(U(a, 0x32) - U(c, 0x30) + (U(a, 0x84) + U(b, 0x84))) > S(a, 0x86) + S(b, 0x86)) {
        return 0;
    }
    w = U(b, 0x80);
    if ((u16)(U(a, 0x2E) - U(c, 0x2C) + (r + w)) > r * 2 + S(b, 0x82)) {
        return 0;
    }
    if (c[0x3E] == 1) {
        d = r + (U(a, 0x36) - U(c, 0x34) + 0x118);
        if (d > r * 2 + 0x230) {
            return 0;
        }
    } else {
        d = r + (U(a, 0x36) - U(c, 0x34) + 0x8C);
        if (d > r * 2 + 0x118) {
            return 0;
        }
    }
    if (S(a, 0x36) > S(c, 0x34) + 0x8C) {
        U(a, 0x36) = U(c, 0x34) + 0x8C;
    } else if (S(a, 0x36) < S(c, 0x34) - 0x8C) {
        U(a, 0x36) = U(c, 0x34) - 0x8C;
    }
    k = c[0x3E];
    if (k == 1 && S(a, 0x2E) >= S(c, 0x2C) + S(b, 0x80) - 0xC8) {
        if (abs((s16)-(U(a, 0x56) << 4)) < 0x2001 && a[5] < 2) {
            a[5] = 5;
            a[6] = k;
            a[7] = 0;
        }
    }
    if (a[0x145] & 1) {
        return 0;
    }
    U(a, 0x2E) -= 10;
    if (S(a, 0x32) >= S(c, 0x30) - S(b, 0x84) - S(a, 0x84)) {
        U(a, 0x32) = U(c, 0x30) - U(b, 0x84) - U(a, 0x84);
        f_ApplyTombaSupportedContactState(a);
    }
}

#define L(p, o) (*(s32 *)((p) + (o)))
s32 func_80110AB8(u8 *a, u8 *b, u8 *c)
{
    s32 r;
    s32 w;
    u16 d;

    r = 0x32;
    if (a[0xD] & 0x10) {
        r = 0x5A;
    }
    if ((u16)(U(a, 0x32) - U(c, 0x30) + (U(a, 0x84) + U(b, 0x84))) > S(a, 0x86) + S(b, 0x86)) {
        return 0;
    }
    w = U(b, 0x80);
    d = U(a, 0x2E) - U(c, 0x2C) + (r + w);
    if (d > r * 2 + S(b, 0x82)) {
        return 0;
    }
    if ((u16)(r + (U(a, 0x36) - U(c, 0x34) + 0x8C)) > r * 2 + 0x118) {
        return 0;
    }
    if (S(a, 0x2E) > L(c, 0x2C) + S(b, 0x80)) {
        U(a, 0x2E) = U(c, 0x2C) + U(b, 0x80);
    }
    d = U(a, 0x2E) - U(*(u8 **)(b + 0xE8), 0x2C) + 0x8C;
    if (d < 0x119) {
        if (S(a, 0x36) < S(c, 0x34) - 0x8C) {
            U(a, 0x36) = U(c, 0x34) - 0x8C;
        }
    } else if (S(a, 0x36) > S(c, 0x34) + 0x8C) {
        U(a, 0x36) = U(c, 0x34) + 0x8C;
    } else if (S(a, 0x36) < S(c, 0x34) - 0x8C) {
        U(a, 0x36) = U(c, 0x34) - 0x8C;
    }
    U(a, 0x2E) -= 10;
    if (S(a, 0x32) >= S(c, 0x30) - S(b, 0x84) - S(a, 0x84)) {
        U(a, 0x32) = U(c, 0x30) - U(b, 0x84) - U(a, 0x84);
        f_ApplyTombaSupportedContactState(a);
    }
}

#define U(p, o) (*(u16 *)((p) + (o)))
#define S(p, o) (*(s16 *)((p) + (o)))
#define L(p, o) (*(s32 *)((p) + (o)))
s32 func_80110C7C(u8 *a, u8 *b, u8 *c)
{
    s32 r;
    s16 x;
    s32 w;

    r = 0x32;
    if (a[0xD] & 0x10) {
        r = 0x5A;
    }
    if ((u16)(U(a, 0x32) - (u16)L(c, 0x30) + (U(a, 0x84) + U(b, 0x84))) > S(a, 0x86) + S(b, 0x86)) {
        return 0;
    }
    w = U(b, 0x80);
    if ((u16)(U(a, 0x36) - (u16)L(c, 0x34) + (r + w)) > r * 2 + S(b, 0x82)) {
        return 0;
    }
    if ((u16)(r + (U(a, 0x2E) - (u16)L(c, 0x2C) + 0x8C)) > r * 2 + 0x118) {
        return 0;
    }
    x = U(a, 0x2E);
    if (x < L(c, 0x2C) - 0x8C) {
        U(a, 0x2E) = (u16)L(c, 0x2C) - 0x8C;
    } else if (S(a, 0x36) < L(c, 0x34) + (s16)w - 0x118 && L(c, 0x2C) + 0x8C < x) {
        U(a, 0x2E) = (u16)L(c, 0x2C) + 0x8C;
    }
    if (L(c, 0x34) + S(b, 0x80) < S(a, 0x36)) {
        U(a, 0x36) = (u16)L(c, 0x34) + U(b, 0x80);
    }
    U(a, 0x36) -= 10;
    if (S(a, 0x32) >= L(c, 0x30) - S(b, 0x84) - S(a, 0x84)) {
        U(a, 0x32) = (u16)L(c, 0x30) - U(b, 0x84) - U(a, 0x84);
        f_ApplyTombaSupportedContactState(a);
    }
}

extern s32 D_1F800094;
s32 func_80110E20(u8 *a, u8 *e, u8 *c)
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
    if (a[0xD] & 0x10) {
        m = 0x5A;
    }
    if (D_1F800094 != 0) {
        hw = m + 0x118;
        rx = U_d0c0(a, 0x2E) - U_d0c0(c, 0x2C);
        dx = rx;
        if ((u16)(rx + hw) > m * 2 + 0x230) {
            goto ret0;
        }
        hd = m + 0x8C;
        rz = U_d0c0(a, 0x36) - U_d0c0(c, 0x34);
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
        if (px - dx < pz - dz) {
            H(a, 0x2E) = U_d0c0(c, 0x2C) + ox;
        } else {
            H(a, 0x36) = U_d0c0(c, 0x34) + oz;
        }
        return 1;
    }
    if ((u16)(U_d0c0(a, 0x32) - U_d0c0(c, 0x30) + 0x12C + (U_d0c0(a, 0x84) + U_d0c0(e, 0x84))) > H(a, 0x86) + H(e, 0x86) + 0x258) {
        return 0;
    }
    t = U_d0c0(a, 0x2E) - U_d0c0(c, 0x2C) + 0xFA;
    if ((u16)(m + t) > m * 2 + 0x334) {
        return 0;
    }
    z = U_d0c0(a, 0x36);
    cz = U_d0c0(c, 0x34);
    t = z - cz + 0x8C;
    us = m + t;
    if (us > m * 2 + 0x118) {
ret0:
        return 0;
    }
    if ((s16)z > (s16)cz + 0x8C) {
        H(a, 0x36) = cz + 0x8C;
    } else if ((s16)z < (s16)cz - 0x8C) {
        H(a, 0x36) = cz - 0x8C;
    }
    if ((s16)(U_d0c0(a, 0x2E) - (U_d0c0(c, 0x2C) - U_d0c0(e, 0x80))) < 0x104) {
        return;
    }
    H(a, 0x2E) = U_d0c0(a, 0x2E) - 10;
    H(a, 0x32) = ((rsin(0x155) * 10) >> 12) + (U_d0c0(a, 0x32) + 4);
    q = U_d0c0(a, 0x2E) - (U_d0c0(c, 0x2C) - U_d0c0(e, 0x80));
    q = (rsin(0x155) * q) >> 12;
    ah = U_d0c0(a, 0x84);
    top = (s16)(U_d0c0(W(e, 0xD0), 0x30) - U_d0c0(e, 0x84) - ah);
    sa = ah;
    k = q - 0xA4;
    lim = H(c, 0x30) - k - sa;
    if (top >= lim) {
        f_ApplyTombaSupportedContactState(a);
        H(a, 0x32) = U_d0c0(W(e, 0xD0), 0x30) - U_d0c0(e, 0x84) - U_d0c0(a, 0x84);
    } else {
        if (H(a, 0x32) < lim) {
            return;
        }
        f_ApplyTombaSupportedContactState(a);
        H(a, 0x32) = U_d0c0(c, 0x30) - (q - 0xA4) - U_d0c0(a, 0x84);
    }
}

static inline s32 Sub250(s32 m)
{
    return m - 0xFA;
}
s32 func_80111184(u8 *a, u8 *b, u8 *c)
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
    if (a[0xD] & 0x10) {
        r = 0x5A;
    }
    if (S(a, 0x32) > S(c, 0x30) && D_1F800094 != 0) {
        dz = U(a, 0x36) - U(c, 0x34);
        if (abs(dz) < 0x141) {
            rx = r + 0x8C;
            ox = rx;
            dx = U(a, 0x2E) - U(c, 0x2C);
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
                        U(a, 0x2E) = U(c, 0x2C) + ox;
                    } else {
                        U(a, 0x36) = U(c, 0x34) + oz;
                    }
                    return 1;
                }
            }
        }
        return 0;
    }
    if ((u16)(U(a, 0x32) - U(c, 0x30) + 0x12C + (U(a, 0x84) + U(b, 0x84))) > S(a, 0x86) + S(b, 0x86) + 0x258) {
        return 0;
    }
    px = U(a, 0x2E);
    cx = U(c, 0x2C);
    w = (u16)(r + (px - cx + 0x8C));
    if (w > r * 2 + 0x118) {
        return 0;
    }
    dz = U(a, 0x36) - U(c, 0x34);
    w = (u16)(dz + (r + U(b, 0x80)));
    if (w > r * 2 + S(b, 0x82)) {
        return 0;
    }
    if (abs(dz) >= 0x141) {
        return 0;
    }
    if ((s16)px > (s16)cx + 0x8C) {
        U(a, 0x2E) = cx + 0x8C;
    } else if ((s16)px < (s16)cx - 0x8C) {
        U(a, 0x2E) = cx - 0x8C;
    }
    U(a, 0x36) -= 10;
    U(a, 0x32) = ((rsin(0x199) * 10) >> 12) + (u16)(U(a, 0x32) + 4);
    m = U(a, 0x36) - (U(c, 0x34) - U(b, 0x80));
    k = (rsin(0x199) * m) >> 12;
    if (S(a, 0x32) >= S(c, 0x30) - Sub250((s16)k) - S(a, 0x84)) {
        f_ApplyTombaSupportedContactState(a);
        U(a, 0x32) = U(c, 0x30) - Sub250(k) - U(a, 0x84);
    }
}

void func_801114B0(u8 *a, u8 *b)
{
    s16 dx, dz;
    u8 *q;
    s32 ang;
    s32 s;
    s32 c;

    if (b[3] == 2) {
        func_8001EC3C(a, b);
        return;
    }
    func_8001EC3C(a, b);
    if (b[0x47] == 0) {
        return;
    }
    q = *(u8 **)(b + 0xC4);
    dx = U(a, 0x2E) - U(q, 0x2C);
    dz = U(a, 0x36) + 0x50 - U(q, 0x34);
    if ((u16)SquareRoot0(dx * dx + dz * dz) > S(a, 0x80) + 0x78) {
        return;
    }
    if ((u16)(U(a, 0x32) - U(*(u8 **)(b + 0xC4), 0x30) + (U(a, 0x84) + U(b, 0x84))) > S(a, 0x86) + S(b, 0x86)) {
        return;
    }
    ang = ratan2(-dz, dx);
    s = (rcos(ang) * (S(a, 0x80) + 0x78)) >> 12;
    c = rsin(ang) * (S(a, 0x80) + 0x78);
    U(a, 0x2E) = U(*(u8 **)(b + 0xC4), 0x2C) + s;
    U(a, 0x36) = U(*(u8 **)(b + 0xC4), 0x34) - ((c >> 12) + 0x50);
}

extern u8 *D_1F800080;
void func_80111640(u8 *a, u8 *b)
{
    s16 dx, dz;
    u8 *q;
    s32 t;
    s32 u;

    if (b[3] == 2) {
        dx = 0x2741 - U(a, 0x2E);
        dz = 0x209E - U(a, 0x36);
        if ((u16)SquareRoot0(dx * dx + dz * dz) > 0xF0) {
            return;
        }
        u = U(a, 0x32) + 0x898;
        t = U(a, 0x84) + u;
        if ((u16)t > S(a, 0x86) + 0x12C) {
            return;
        }
    } else {
        if (b[0x47] == 0) {
            return;
        }
        q = *(u8 **)(b + 0xC4);
        dx = U(a, 0x2E) - U(q, 0x2C);
        dz = U(a, 0x36) + 0x64 - U(q, 0x34);
        if ((u16)SquareRoot0(dx * dx + dz * dz) > S(a, 0x80) + 0xB4) {
            return;
        }
        t = U(a, 0x32) - U(*(u8 **)(b + 0xC4), 0x30) + (U(a, 0x84) + U(b, 0x84));
        if ((u16)t > S(a, 0x86) + S(b, 0x86)) {
            return;
        }
    }
    g_ActorLoopCount_u8 = 0;
    D_1F800080 = b;
    b[0x2B] = 1;
}

u8 *func_801117B0(void)
{
    u8 **l;
    u8 *e;
    u8 **m;
    u8 *f;
    u8 *t = g_Tomba;
    s32 r;

    l = g_ActorListAPrevious;
    D_1F800080 = NULL;
    g_ActorLoopCount_u8 = g_ActorListAPreviousCount;
    while (g_ActorLoopCount_u8 != 0) {
        e = *l;
        g_ActorLoopCount_u8--;
        l++;
        if ((e[0] & 1) && e[0xC] == 9) {
            switch (e[2]) {
            case 0x18:
                if (f_TestActorCylinderOverlapWithRadius(t, e, *(s16 *)(e + 0x80) * 4) != 0) {
                    e[0x2B] = 2;
                    return e;
                }
                break;
            case 0x1:
                if (f_TestActorCylinderOverlapWithRadius(t, e, *(s16 *)(e + 0x80) * 2) != 0) {
                    e[0x2B] = 2;
                    return e;
                }
                break;
            case 0x15:
                if (f_TestActorCylinderOverlapWithRadius(t, e, *(s16 *)(e + 0x80) * 2) != 0) {
                    e[0x2B] = 2;
                    return e;
                }
                break;
            case 0x35:
                if (f_TestActorCylinderOverlapWithRadius(t, e, *(s16 *)(e + 0x80) * 2) != 0) {
                    e[0x2B] = 2;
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
            func_80111640(t, f);
        }
    }
    return D_1F800080;
}

extern u8 g_ActorListBCount;
extern u8 **g_ActorListB;
/* func_80112864, inlined */
static inline void inl_80112864(u8 *a, u8 *b) {
    s16 d;
    s32 ang;

    if (f_TestActorCylinderOverlapWithRadius(a, b, M2C_FIELD(b, s16 *, 0x80)) == 0) {
        return;
    }
    if (M2C_FIELD(a, s16 *, 0x17E) & 0x8200) {
        return;
    }
    ang = g_ContactAngle & 0xFFF;
    if (D_1F80018E == 0 && g_ScriptedInteractionMode == 0 && !(b[0] & 2)) {
        d = (ang - M2C_FIELD(a, u16 *, 0x56)) << 4;
        if (abs(d) <= 0x2000 && (a[5] != 0x1F || b == M2C_FIELD(a, u8 **, 0x10))) {
            D_1F80018E = 0x1200;
            D_1F800184 = b;
            D_800BF840 = 0x4B;
        }
    }
}
/* func_8011281C, inlined */
static inline void inl_8011281C(void *arg0, void *arg1) {
    if (!(M2C_FIELD(arg0, u16 *, 0x17E) & 0x200) && (f_TestActorCylinderOverlap(arg0, arg1) != 0)) {
        M2C_FIELD(arg1, s8 *, 0) = 2;
        M2C_FIELD(arg1, s8 *, 4) = 2;
    }
}
void func_80111974(u8 *a) {
    u8 **l = g_ActorListB;
    u8 *e;
    u8 *c;
    s32 i;

    g_ActorLoopCount_u8 = g_ActorListBCount;
    while (g_ActorLoopCount_u8 != 0) {
        e = *l;
        g_ActorLoopCount_u8--;
        l++;
        if (e[0] & 1) {
            switch (e[2]) {
            case 14:
            case 15:
                func_8010FE90(a, e);
                break;
            case 12:
                f_ResolveTombaPlaneTransitionActorContact(a, e);
                break;
            case 18:
            case 25:
            case 29:
            case 32:
            case 40:
                f_ResolveTombaType12ActorContact(a, e);
                break;
            case 34:
                func_8011053C(a, e);
                break;
            case 31:
                func_80023764(a, e);
                break;
            case 26:
                func_8010FFF4(a, e);
                break;
            case 36:
                inl_80112864(a, e);
                break;
            case 35:
                func_801114B0(a, e);
                break;
            case 30:
                if (D_1F80027A == 0 && a[0] != 7) {
                    for (i = 0; i < e[8]; i++) {
                        c = ((u8 **)(e + 0xC0))[i];
                        switch (c[0x3E]) {
                        case 0:
                            break;
                        case 1:
                        case 5:
                        case 6:
                        case 7:
                            if (func_801108A0(a, e, c) != 0) {
                                goto next;
                            }
                            break;
                        case 2:
                            if (func_80110AB8(a, e, c) != 0) {
                                goto next;
                            }
                            break;
                        case 3:
                            if (func_80110C7C(a, e, c) != 0) {
                                goto next;
                            }
                            break;
                        case 4:
                            if (func_80110E20(a, e, c) != 0) {
                                goto next;
                            }
                            break;
                        case 8:
                            func_80111184(a, e, c);
                            break;
                        }
                    }
                }
                break;
            case 37:
                func_801101D4(a, e, 2);
                break;
            case 39:
                func_801101D4(a, e, 3);
                break;
            case 41:
                inl_8011281C(a, e);
                break;
            }
        }
    next:;
    }
}

void func_80111D24(u8 *a, u8 *b)
{
    s32 s;
    s32 c;
    s16 dx;
    s16 dz;
    s32 ang;

    if (!(S(a, 0x17E) & 0x8000)) {
        s = (rcos(S(b, 0x56) + 0x400) * (S(b, 0x80) + S(a, 0x80) + 0x1E)) >> 12;
        c = (rsin(S(b, 0x56) + 0x400) * (S(b, 0x80) + S(a, 0x80) + 0x1E)) >> 12;
        dx = U(a, 0x2E) - (U(b, 0x2E) + s);
        dz = U(a, 0x36) - (U(b, 0x36) - c);
        if ((u16)SquareRoot0(dx * dx + dz * dz) < 0xE1) {
            if ((u16)(U(a, 0x32) - U(b, 0x32) + (U(a, 0x84) + U(b, 0x84))) <= S(a, 0x86) + S(b, 0x86)) {
                ang = ratan2(-(s16)(U(b, 0x36) - U(a, 0x36)), (s16)(U(b, 0x2E) - U(a, 0x2E))) & 0xFFF;
                if (D_1F80018E == 0 && g_ScriptedInteractionMode == 0 && abs((s16)((ang - U(a, 0x56)) << 4)) < 0x4001
                    && (a[5] != 0x1F || b == *(u8 **)(a + 0x10))) {
                    D_1F80018E = 0x1000;
                    D_1F800184 = b;
                    D_1F800272 = s;
                    D_1F800276 = c;
                    D_800BF840 = 0x49;
                }
            }
        }
    }
    if (f_TestActorCylinderOverlapWithRadius(a, b, S(b, 0x80)) != 0) {
        s32 s2 = (rcos(g_ContactAngle_s32 + 0x800) * (S(a, 0x80) + S(b, 0x80))) >> 12;
        s32 c2 = rsin(g_ContactAngle_s32 + 0x800) * (S(a, 0x80) + S(b, 0x80));
        U(a, 0x2E) = U(b, 0x2E) + s2;
        U(a, 0x36) = U(b, 0x36) - (c2 >> 12);
    }
}

extern u8 **g_ActorListCPrevious;
extern u8 g_ActorListCPreviousCount;
void func_80111FB4(u8 *a)
{
    u8 **l = g_ActorListCPrevious;
    u8 *p;
    s16 dx, dz;
    s32 d;

    g_ActorLoopCount_u8 = g_ActorListCPreviousCount;
    while (g_ActorLoopCount_u8 != 0) {
        p = *l;
        g_ActorLoopCount_u8--;
        l++;
        if ((p[0] & 1) && p[2] == 5) {
            dx = *(u16 *)(a + 0x2E) - *(u16 *)(p + 0x2E);
            dz = *(u16 *)(a + 0x36) - *(u16 *)(p + 0x36);
            d = SquareRoot0(dx * dx + dz * dz);
            if ((u16)d > *(s16 *)(a + 0x80) + *(s16 *)(p + 0x80)) {
                return;
            }
            if ((u16)((*(u16 *)(a + 0x32) - *(u16 *)(p + 0x32)) + (*(u16 *)(p + 0x84) + (*(u16 *)(a + 0x86) - *(u16 *)(a + 0x84)))) > *(s16 *)(a + 0x86) + *(s16 *)(p + 0x86)) {
                return;
            }
            a[0x29] = 1;
            if (p[0x2B] == 0) {
                p[0x2B] = 1;
                p[8] = 2;
                f_UpdateActorUnscaledModelTransforms(p);
                f_QueueResourceMessage(0x2F, 0x41);
            }
        }
    }
}

extern u8 **g_ActorListA;
extern u8 g_ActorListACount;
void func_80112140(void *a)
{
    u8 **l = g_ActorListB;
    u8 *e;

    g_ActorLoopCount_u8 = g_ActorListBCount;
    while (g_ActorLoopCount_u8 != 0) {
        e = *l;
        g_ActorLoopCount_u8--;
        l++;
        if (e[0] & 1) {
            switch (e[2]) {
            case 0xE: case 0xF: case 0x19: case 0x22: case 0x25: case 0x27:
                func_800241FC(a, e);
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
        if (e[0] & 1) {
            if (e[0xC] == 9) {
                func_800241FC(a, e);
            } else if (e[2] == 8) {
                f_SnapActorOntoCylinderTop(a, e);
            }
        }
    }
}

#define F16(p, o) M2C_FIELD(p, s16 *, o)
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
static inline void inl_80112654(u8 *a) {
    s8 *g;

    if (a[0x17B] == 0) {
        g = g_SceneState_s8Array;
        if (g[5] == 0 && ((u8 *)g)[0x31] == 0 && M2C_FIELD(a, s16 *, 0x2E) > 0x2710 && M2C_FIELD(a, s16 *, 0x36) < 0xAF0) {
            g_GameplayPhase = 1;
            g_ScriptedInteractionMode = 2;
            g[7] = 2;
            g[0x31] = 1;
            M2C_FIELD(g, s16 *, 0x32) = 0x102;
        }
    }
}
/* func_80112738, inlined */
static inline void inl_80112738(u8 *a) {
    u8 *g = g_SceneState_u8Array;
    s32 i;
    s32 r;
    Box8 *p;

    if (g[0xE] != 0 && g[0xF] == 7 && !(g_PurifiedAreas & 4)) {
        p = D_801287E8;
        for (i = 0; i < 2; i++, p++) {
            r = func_8010FAB0(a, p);
            if (r != 0 && !(a[0] & 4) && a[5] < 2) {
                a[0] = 7;
                a[0x2B] = (r - 1) << 6;
                a[5] = 7;
                a[6] = 0;
                a[7] = 0;
            }
        }
    }
}
/* func_80112A98, inlined */
static inline void inl_80112A98(void *a)
{
    u8 **l = g_ActorListA;
    u8 *e;

    g_ActorLoopCount_u8 = g_ActorListACount;
    while (g_ActorLoopCount_u8 != 0) {
        e = *l;
        g_ActorLoopCount_u8--;
        l++;
        if (e[0] & 1) {
            if (e[0xC] == 9) {
                func_801106F0(a, e);
            } else if (e[2] == 8) {
                func_80110370(a, e);
            }
        }
    }
}
/* func_80112B5C, inlined */
static inline void inl_80112B5C(u8 *a) {
    u8 **l;
    u8 *e;

    if (F16(a, 0x16E) != 0 && D_800BF80D == 0 && !(M2C_FIELD(a, u16 *, 0x17E) & 0x200)) {
        l = g_ActorListC;
        g_ActorLoopCount_u8 = *(u8 *)0x1F80015C;
        while (g_ActorLoopCount_u8 != 0) {
            e = *l;
            g_ActorLoopCount_u8--;
            l++;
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
                    func_80111D24(a, e);
                    break;
                }
            }
        }
    }
}
/* func_80112C58, inlined */
static inline void inl_80112C58(void) {
    u8 **list = g_ActorListC;
    u8 *a;

    for (g_ActorLoopCount2 = g_ActorListCCount; g_ActorLoopCount2 != 0;) {
        a = *list++;
        g_ActorLoopCount2--;
        if (!(a[0] & 2)) {
            switch (a[2]) {
            case 0:
            case 4:
            case 5:
                func_80112140(a);
                break;
            }
        }
    }
}
void func_801122A4(void) {
    u8 *g = g_Tomba;

    f_PrepareTombaCollisionFrame(g);
    switch (g[0]) {
    case 1:
    case 3:
    case 4:
    case 5:
    case 7:
        inl_80112B5C(g);
        inl_80112A98(g);
        func_80111974(g);
        inl_80112738(g);
        break;
    case 0:
    case 2:
    case 6:
        break;
    }
    inl_80112C58();
    inl_80112654(g);
}

/* Starts warp destination 0x0102 after the actor crosses the reviewed Coal-Mining Town boundary, provided no
 * warp, letterbox, or actor-local transition is already active. */
void f_TryStartCoalMiningTownExitWarp(u8 *a) {
    s8 *g;

    if (a[0x17B] == 0) {
        g = g_SceneState_s8Array;
        if (g[5] == 0 && ((u8 *)g)[0x31] == 0 && M2C_FIELD(a, s16 *, 0x2E) > 0x2710 && M2C_FIELD(a, s16 *, 0x36) < 0xAF0) {
            g_GameplayPhase = 1;
            g_ScriptedInteractionMode = 2;
            g[7] = 2;
            g[0x31] = 1;
            M2C_FIELD(g, s16 *, 0x32) = 0x102;
        }
    }
}

/* Unconditionally starts warp destination 0x0102 when the actor crosses the same Coal-Mining Town position
 * boundary. */
void f_StartCoalMiningTownExitWarpAtBoundary(u8 *a) {
    if (M2C_FIELD(a, s16 *, 0x2E) > 0x2710 && M2C_FIELD(a, s16 *, 0x36) < 0xAF0) {
        g_GameplayPhase = 1;
        g_ScriptedInteractionMode = 2;
        g_SceneState.unk7 = 2;
        g_SceneState.unk31 = 1;
        g_SceneState.unk32 = 0x102;
    }
}

void func_80112738(u8 *a) {
    u8 *g = g_SceneState_u8Array;
    s32 i;
    s32 r;
    Box8 *p;

    if (g[0xE] != 0 && g[0xF] == 7 && !(g_PurifiedAreas & 4)) {
        p = D_801287E8;
        for (i = 0; i < 2; i++, p++) {
            r = func_8010FAB0(a, p);
            if (r != 0 && !(a[0] & 4) && a[5] < 2) {
                a[0] = 7;
                a[0x2B] = (r - 1) << 6;
                a[5] = 7;
                a[6] = 0;
                a[7] = 0;
            }
        }
    }
}

void func_8011281C(void *arg0, void *arg1) {
    if (!(M2C_FIELD(arg0, u16 *, 0x17E) & 0x200) && (f_TestActorCylinderOverlap() != 0)) {
        M2C_FIELD(arg1, s8 *, 0) = 2;
        M2C_FIELD(arg1, s8 *, 4) = 2;
    }
}

void func_80112864(u8 *a, u8 *b) {
    s16 d;
    s32 ang;

    if (f_TestActorCylinderOverlapWithRadius(a, b, M2C_FIELD(b, s16 *, 0x80)) == 0) {
        return;
    }
    if (M2C_FIELD(a, s16 *, 0x17E) & 0x8200) {
        return;
    }
    ang = g_ContactAngle & 0xFFF;
    if (D_1F80018E == 0 && g_ScriptedInteractionMode == 0 && !(b[0] & 2)) {
        d = (ang - M2C_FIELD(a, u16 *, 0x56)) << 4;
        if (abs(d) <= 0x2000 && (a[5] != 0x1F || b == M2C_FIELD(a, u8 **, 0x10))) {
            D_1F80018E = 0x1200;
            D_1F800184 = b;
            D_800BF840 = 0x4B;
        }
    }
}

void func_80112958(u8 *a, u8 *e) {
    u8 *c;
    s32 i;

    if (D_1F80027A == 0 && a[0] != 7) {
        for (i = 0; i < e[8]; i++) {
            c = ((u8 **)(e + 0xC0))[i];
            switch (c[0x3E]) {
            case 0:
                break;
            case 1:
            case 5:
            case 6:
            case 7:
                if (func_801108A0(a, e, c) != 0) {
                    return;
                }
                break;
            case 2:
                if (func_80110AB8(a, e, c) != 0) {
                    return;
                }
                break;
            case 3:
                if (func_80110C7C(a, e, c) != 0) {
                    return;
                }
                break;
            case 4:
                if (func_80110E20(a, e, c) != 0) {
                    return;
                }
                break;
            case 8:
                func_80111184(a, e, c);
                break;
            }
        }
    }
}

void func_80112A98(void *a)
{
    u8 **l = g_ActorListA;
    u8 *e;

    g_ActorLoopCount_u8 = g_ActorListACount;
    while (g_ActorLoopCount_u8 != 0) {
        e = *l;
        g_ActorLoopCount_u8--;
        l++;
        if (e[0] & 1) {
            if (e[0xC] == 9) {
                func_801106F0(a, e);
            } else if (e[2] == 8) {
                func_80110370(a, e);
            }
        }
    }
}

#define F16(p, o) M2C_FIELD(p, s16 *, o)
void func_80112B5C(u8 *a) {
    u8 **l;
    u8 *e;

    if (F16(a, 0x16E) != 0 && D_800BF80D == 0 && !(M2C_FIELD(a, u16 *, 0x17E) & 0x200)) {
        l = g_ActorListC;
        g_ActorLoopCount_u8 = *(u8 *)0x1F80015C;
        while (g_ActorLoopCount_u8 != 0) {
            e = *l;
            g_ActorLoopCount_u8--;
            l++;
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
                    func_80111D24(a, e);
                    break;
                }
            }
        }
    }
}

void func_80112C58(void) {
    u8 **list = g_ActorListC;
    u8 *a;

    for (g_ActorLoopCount2 = g_ActorListCCount; g_ActorLoopCount2 != 0;) {
        a = *list++;
        g_ActorLoopCount2--;
        if (!(a[0] & 2)) {
            switch (a[2]) {
            case 0:
            case 4:
            case 5:
                func_80112140(a);
                break;
            }
        }
    }
}

extern u8 g_InteriorTransition;
extern u8 *g_CurrentCooperativeWorker_s8Array;
s32 func_80112D08(u8 *a) {
    switch (a[5]) {
    case 0: {
        u8 *g = g_SceneState_u8Array;
        if (g[0x10] != 1) {
            return 0;
        }
        a[3] = g[0xF] + 1;
        f_RequestInteriorTransitionGateMode2(a);
        a[5]++;
        break;
    }
    case 1: {
        u8 *g = g_SceneState_u8Array;
        if (g[7] != 0) {
            return 0;
        }
        f_RequestInteriorTransitionGateMode1(a);
        *(s16 *)(g_CurrentCooperativeWorker_s8Array + 0x4E) = 2;
        a[5]++;
        g[0x10] = 2;
        return 1;
    }
    case 2:
        if (g_InteriorTransitionGate != 0) {
            return 0;
        }
        f_ReleaseInteriorTransitionControl(a);
        a[5]++;
        break;
    case 3:
        if (g_InteriorTransition != 3) {
            return 0;
        }
        f_RequestInteriorTransitionGateMode2(a);
        a[5]++;
        break;
    case 4: {
        u8 *g = g_SceneState_u8Array;
        if (g[7] != 0) {
            return 0;
        }
        f_RetireInteriorSceneChildren(a);
        f_RequestInteriorTransitionGateMode1(a);
        *(s16 *)(g_CurrentCooperativeWorker_s8Array + 0x4E) = 4;
        g[0x10] = 4;
        a[5]++;
        break;
    }
    case 5:
        if (g_InteriorTransitionGate != 0) {
            return 0;
        }
        a[5] = 0;
        f_ReleaseInteriorTransitionControl(a);
        break;
    }
    return 0;
}

extern u8 *g_CoalMiningTownPlacementTablesByScene[];
/* Walks a sentinel-terminated 16-byte A02 placement table, evaluates Coal-Mining Town progression conditions,
 * allocates matching actors, and copies position, mode, and lifecycle callback fields. */
void f_SpawnCoalMiningTownSceneActorsFromPlacementTable(u8 *a, s32 mode)
{
    u8 *e;
    u8 *g;
    u8 *h;
    u8 *p;

    *(s16 *)(a + 8) = 0;
    e = g_CoalMiningTownPlacementTablesByScene[mode];
    if (e[0] == 0xFF) {
        return;
    }
    g = g_SceneState_u8Array;
    h = (u8 *)&g_GameState;
    do {
        if (mode != 0 && *(s16 *)(a + 8) >= 0xF) {
            goto next;
        }
        switch (e[0xA]) {
        case 0:
            break;
        case 1:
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
        p = f_AllocateActor(a, e[0], e[1], e[2]);
        if (p != NULL) {
            *(s32 *)(p + 0x2C) = *(s16 *)(e + 4) << 16;
            *(s32 *)(p + 0x30) = *(s16 *)(e + 6) << 16;
            *(s32 *)(p + 0x34) = *(s16 *)(e + 8) << 16;
            p[3] = e[3];
            *(s16 *)(p + 0x54) = 0;
            *(s16 *)(p + 0x56) = 0;
            *(s16 *)(p + 0x58) = 0;
            *(s32 *)(p + 0x1C) = *(s32 *)(e + 0xC);
            if (mode != 0) {
                *(u8 **)(a + (*(s16 *)(a + 8) << 2) + 0xC) = p;
                (*(s16 *)(a + 8))++;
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
void func_80113394(u8 *a) {
    s32 vol = 0x7FFC;
    s32 v;
    u32 w;
    u8 *g;
    s16 dx;
    s16 dy;
    s16 dz;
    s32 d;
    s32 n;

    switch (a[4]) {
    case 0:
        f_ConfigureSoundEffectVoicePartitions(2);
        D_801390D8 = -1;
        D_801390DC = -1;
        a[4] = 1;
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
        f_RetireSceneController(a);
        break;
    }
}

extern u8 *g_UiPrimitiveCursor_u8Ptr;
extern u8 *g_RenderOrderingTables_u8Ptr;
#define OT4 (*(u32 *)(ot + 0x10))
extern void SetDrawMode(void *, s32, s32, s32, s32);
void func_80113628(void) {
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
void f_UpdateCoalMiningTownSceneController(void *arg0) {
    u8 temp_v1;

    temp_v1 = M2C_FIELD(arg0, u8 *, 4);
    switch (temp_v1) {                              /* irregular */
    case 0:
        M2C_FIELD(arg0, u8 *, 4) = 1U;
        f_SpawnCoalMiningTownSceneActorsFromPlacementTable(arg0, 0U);
        f_SpawnPersistentPickupPlacementTable(5, 0);
        f_UpdateCoalMiningTownAmbientAnimation(0);
        return;
    case 1:
        if (func_80112D08(arg0) != 0) {
            f_SpawnCoalMiningTownSceneActorsFromPlacementTable(arg0, M2C_FIELD(arg0, u8 *, 3));
        }
        f_PruneRetiredInteriorSceneChildren(arg0);
        f_UpdateCoalMiningTownAmbientAnimation(1);
        return;
    case 3:
        f_RetireSceneController(arg0);
        /* fallthrough */
    case 2:
        return;
    }
}

/* Moves one linked Coal-Mining Town interior door/scenery part through its open, wait, and close transition
 * states. */
void f_UpdateCoalMiningTownInteriorDoorPartTransition(u8 *a, u8 *p) {
    s32 done;

    switch (a[5]) {
    case 0:
        a[5]++;
        *(u16 *)(p + 0xE) = *(u16 *)(p + 0xA);
        f_InitializeInteriorDoorPartOpenYaw(a, p);
        break;
    case 1:
        if (g_InteriorTransition == 2) {
            a[5]++;
        }
        break;
    case 2:
        if (f_CloseMirroredInteriorDoorPart(a, p) != 0) {
            a[5]++;
        }
        break;
    case 3: {
        u8 *g = g_SceneState_u8Array;
        if (g[0x10] == 3) {
            a[5]++;
        } else if (g[0x10] == 7) {
            g[0x10] = 0;
            a[5] = 6;
            f_PlaySoundEffect(0x17, 0, 0);
        } else if (g[0x10] == 9) {
            g[0x10] = 0;
            a[5] = 9;
            f_PlaySoundEffect(0x17, 0, 0);
        }
        break;
    }
    case 4:
        if (f_OpenInteriorDoorPart(a, p) != 0) {
            a[5]++;
        }
        break;
    case 6:
        if (f_OpenInteriorDoorPart(a, p) != 0) {
            a[5]++;
        }
        break;
    case 7:
        if (g_InteriorTransition == 8) {
            a[5]++;
        }
        break;
    case 8:
        if (f_CloseInteriorDoorPart(a, p) != 0) {
            a[5] = 3;
            f_PlaySoundEffect(0x18, 0, 0);
            g_InteriorTransition = 0;
        }
        break;
    case 9:
        done = 0;
        switch (a[0x46]) {
        case 0:
            W16(0x50) += 0x40;
            if (I16(0x50) > I16(0x5A) + 0x400) {
                W16(0x50) = 0x400;
                done = 1;
            }
            break;
        case 1:
            W16(0x50) -= 0x40;
            if (I16(0x50) < I16(0x5A) - 0x400) {
                I16(0x50) = -0x400;
                done = 1;
            }
            break;
        }
        *(u16 *)(p + 0xA) = W16(0x5A) - W16(0x50);
        if (done) {
            W16(0x40) = 0xC;
            a[5]++;
        }
        break;
    case 10:
        if (g_InteriorTransition == 10) {
            a[5]++;
        }
        break;
    case 11:
        done = 0;
        switch (a[0x46]) {
        case 0:
            W16(0x50) -= 0x40;
            if (I16(0x50) < 0) {
                W16(0x50) = 0;
                done = 1;
            }
            break;
        case 1:
            W16(0x50) += 0x40;
            if (I16(0x50) > 0) {
                W16(0x50) = 0;
                done = 1;
            }
            break;
        }
        *(u16 *)(p + 0xA) = W16(0x5A) - W16(0x50);
        if (done) {
            a[5] = 3;
            f_PlaySoundEffect(0x18, 0, 0);
            g_InteriorTransition = 0;
        }
        break;
    }
}

#define FP(p, o) M2C_FIELD(p, u8 **, o)
void func_80113BC4(u8 *a) {
    u8 *g;

    f_UpdateCoalMiningTownInteriorDoorPartTransition(a, FP(a, 0xC4));
    M2C_FIELD(FP(a, 0xC8), s16 *, 0xA) = M2C_FIELD(FP(a, 0xC4), u16 *, 0xA);
    switch (a[6]) {
    case 0:
        g = g_SceneState_u8Array;
        if (g[0xE] != 0 && g[7] == 0) {
            a[6] = 1;
            M2C_FIELD(FP(a, 0xC4), s32 *, 0x40) = 0;
        }
        break;
    case 1:
        if (g_InteriorTransitionGate != 0) {
            f_SetActorPartModel(FP(a, 0xC4), 0xC, M2C_FIELD(FP(a, 0xC4), u16 *, 0x38));
            a[6] += 2;
        } else if (a[5] >= 6) {
            a[6] = 2;
            f_SetActorPartModel(FP(a, 0xC4), 0xC, M2C_FIELD(FP(a, 0xC4), u16 *, 0x38));
        }
        break;
    case 2:
        if (a[5] < 6) {
            M2C_FIELD(FP(a, 0xC4), s32 *, 0x40) = 0;
            a[6]--;
        }
        break;
    }
}

void func_80113D08(u8 *a) {
    u8 *g;

    f_UpdateCoalMiningTownInteriorDoorPartTransition(a, FP(a, 0xC4));
    M2C_FIELD(FP(a, 0xC8), s16 *, 0xA) = M2C_FIELD(FP(a, 0xC4), u16 *, 0xA);
    switch (a[6]) {
    case 0:
        g = g_SceneState_u8Array;
        if (g[0xE] != 0 && g[7] == 0) {
            a[6] = 1;
            M2C_FIELD(FP(a, 0xC4), s32 *, 0x40) = 0;
        }
        break;
    case 1:
        if (g_InteriorTransitionGate != 0) {
            f_SetActorPartModel(FP(a, 0xC4), 0xC, M2C_FIELD(FP(a, 0xC4), u16 *, 0x38));
            a[6] += 2;
        } else if (a[5] >= 6) {
            a[6] = 2;
            f_SetActorPartModel(FP(a, 0xC4), 0xC, M2C_FIELD(FP(a, 0xC4), u16 *, 0x38));
        }
        break;
    case 2:
        if (a[5] < 6) {
            M2C_FIELD(FP(a, 0xC4), s32 *, 0x40) = 0;
            a[6]--;
        }
        break;
    }
}

extern u8 g_CurrentInterior;
extern u16 D_800E7EEA;
s32 func_801176EC(s32 a, s32 b);
void func_80113E4C(u8 *a) {
    u8 *g;

    switch (func_801176EC(D_800E7EEA & 0xF0, g_CurrentInterior)) {
    case 3:
        f_UpdateCoalMiningTownInteriorDoorPartTransition(a, FP(a, 0xC4));
        M2C_FIELD(FP(a, 0xC8), s16 *, 0xA) = M2C_FIELD(FP(a, 0xC4), u16 *, 0xA);
        break;
    case 4:
        f_UpdateCoalMiningTownInteriorDoorPartTransition(a, FP(a, 0xCC));
        M2C_FIELD(FP(a, 0xD0), s16 *, 0xA) = M2C_FIELD(FP(a, 0xCC), u16 *, 0xA);
        break;
    case 5:
        f_UpdateCoalMiningTownInteriorDoorPartTransition(a, FP(a, 0xD4));
        M2C_FIELD(FP(a, 0xD8), s16 *, 0xA) = M2C_FIELD(FP(a, 0xD4), u16 *, 0xA);
        break;
    case 6:
        f_UpdateCoalMiningTownInteriorDoorPartTransition(a, FP(a, 0xDC));
        M2C_FIELD(FP(a, 0xE0), s16 *, 0xA) = M2C_FIELD(FP(a, 0xDC), u16 *, 0xA);
        break;
    }
    switch (a[6]) {
    case 0:
        g = g_SceneState_u8Array;
        if (g[0xE] != 0 && g[7] == 0) {
            a[6] = 1;
            M2C_FIELD(FP(a, 0xC4), s32 *, 0x40) = 0;
            M2C_FIELD(FP(a, 0xCC), s32 *, 0x40) = 0;
            M2C_FIELD(FP(a, 0xD4), s32 *, 0x40) = 0;
            M2C_FIELD(FP(a, 0xDC), s32 *, 0x40) = 0;
        }
        break;
    case 1:
        if (g_InteriorTransitionGate != 0) {
            f_SetActorPartModel(FP(a, 0xC4), 0xC, M2C_FIELD(FP(a, 0xC4), u16 *, 0x38));
            f_SetActorPartModel(FP(a, 0xCC), 0xC, M2C_FIELD(FP(a, 0xCC), u16 *, 0x38));
            f_SetActorPartModel(FP(a, 0xD4), 0xC, M2C_FIELD(FP(a, 0xD4), u16 *, 0x38));
            f_SetActorPartModel(FP(a, 0xDC), 0xC, M2C_FIELD(FP(a, 0xDC), u16 *, 0x38));
            a[6]++;
        }
        break;
    case 2:
        break;
    }
}

void func_80114024(u8 *a) {
    u8 *g;
    u16 v;
    u8 *p0;
    u8 *p1;
    u8 *p2;
    u8 *p3;

    f_UpdateCoalMiningTownInteriorDoorPartTransition(a, FP(a, 0xC4));
    p0 = FP(a, 0xC4);
    p1 = FP(a, 0xC8);
    p3 = FP(a, 0xD0);
    p2 = FP(a, 0xCC);
    v = M2C_FIELD(p0, u16 *, 0xA);
    M2C_FIELD(p1, s16 *, 0xA) = v;
    M2C_FIELD(p2, s16 *, 0xA) = v;
    M2C_FIELD(p3, s16 *, 0xA) = v;
    switch (a[6]) {
    case 0:
        g = g_SceneState_u8Array;
        if (g[0xE] != 0 && g[7] == 0) {
            a[6] = 1;
            M2C_FIELD(FP(a, 0xC4), s32 *, 0x40) = 0;
            M2C_FIELD(FP(a, 0xCC), s32 *, 0x40) = 0;
        }
        break;
    case 1:
        if (g_InteriorTransitionGate != 0) {
            f_SetActorPartModel(FP(a, 0xC4), 0xC, M2C_FIELD(FP(a, 0xC4), u16 *, 0x38));
            f_SetActorPartModel(FP(a, 0xCC), 0xC, M2C_FIELD(FP(a, 0xCC), u16 *, 0x38));
            a[6] += 2;
        } else if (a[5] >= 6) {
            a[6] = 2;
            f_SetActorPartModel(FP(a, 0xC4), 0xC, M2C_FIELD(FP(a, 0xC4), u16 *, 0x38));
            f_SetActorPartModel(FP(a, 0xCC), 0xC, M2C_FIELD(FP(a, 0xCC), u16 *, 0x38));
        }
        break;
    case 2:
        if (a[5] < 6) {
            M2C_FIELD(FP(a, 0xC4), s32 *, 0x40) = 0;
            M2C_FIELD(FP(a, 0xCC), s32 *, 0x40) = 0;
            a[6]--;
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
static inline void coal_door_part_inl(u8 *a)
{
    u8 *g;

    f_UpdateCoalMiningTownInteriorDoorPartTransition(a, FP(a, 0xC4));
    M2C_FIELD(FP(a, 0xC8), s16 *, 0xA) = M2C_FIELD(FP(a, 0xC4), u16 *, 0xA);
    switch (a[6]) {
    case 0:
        g = g_SceneState_u8Array;
        if (g[0xE] != 0 && g[7] == 0) {
            a[6] = 1;
            M2C_FIELD(FP(a, 0xC4), s32 *, 0x40) = 0;
        }
        break;
    case 1:
        if (g_InteriorTransitionGate != 0) {
            f_SetActorPartModel(FP(a, 0xC4), 0xC, M2C_FIELD(FP(a, 0xC4), u16 *, 0x38));
            a[6]++;
        }
        break;
    case 2:
        break;
    }
}
/* Builds and updates the multipart interior scenery assemblies selected by scene placement modes 0-0x10,
 * forwarding door-part modes to the shared transition helper. */
void f_UpdateCoalMiningTownInteriorSceneryAssemblyActor(u8 *a)
{
    s32 i;
    u8 *base;
    s32 *offs;
    s16 *src;
    u8 *q;
    s32 k;

    switch (a[4]) {
    case 0:
        a[8] = D_80129A34[a[3]].n;
        if (g_FreeModelPartCount < a[8]) {
            a[4] = 3;
            break;
        }
        a[9] = a[8];
        a[4]++;
        if (a[3] == 7) {
            base = g_FileTableEntry28;
        } else {
            base = g_FileTableEntry12;
        }
        a[0xD] = 0;
        a[0xB] = 0;
        *(s16 *)(a + 0x54) = 0;
        *(s16 *)(a + 0x56) = (D_80129A58[a[3]] << 12) / 360;
        i = 0;
        *(s16 *)(a + 0x58) = 0;
        src = D_801299F0[a[3]];
        offs = (s32 *)(base + 4);
        for (; i < a[8]; i++) {
            q = f_AllocateActorModelPart();
            FP(a, 0xC0 + i * 4) = q;
            *(s16 *)(q + 6) = *src++;
            *(s16 *)(FP(a, 0xC0 + i * 4) + 0) = *src++;
            *(s16 *)(FP(a, 0xC0 + i * 4) + 2) = *src++;
            *(s16 *)(FP(a, 0xC0 + i * 4) + 4) = *src++;
            *(s16 *)(FP(a, 0xC0 + i * 4) + 8) = *src++;
            *(s16 *)(FP(a, 0xC0 + i * 4) + 0xA) = *src++;
            *(s16 *)(FP(a, 0xC0 + i * 4) + 0xC) = *src++;
            k = *src;
            *(u8 **)(FP(a, 0xC0 + i * 4) + 0x40) = base + offs[k];
            *(s16 *)(FP(a, 0xC0 + i * 4) + 0x38) = k;
            src++;
        }
        switch (a[3]) {
        case 3:
            a[0x46] = 1;
            a[0xBF] = 0;
            break;
        case 0:
        case 1:
        case 2:
        case 4:
        case 5:
        case 6:
            a[0x46] = 1;
            a[0xBF] = 1;
            break;
        case 7:
            if (g_PurifiedAreas & 4) {
                a[8] = 1;
                break;
            }
            *(s16 *)(a + 0xB8) = 0x1000;
            *(s16 *)(a + 0xBA) = 0x1000;
            *(s16 *)(a + 0xBC) = 0x1000;
            *(s16 *)(a + 0x88) = 0;
            *(s16 *)(a + 0x8A) = 0;
            *(s16 *)(a + 0x8C) = 0;
            *(void **)(a + 0x3C) = g_FileTableEntry29_voidPtr;
            f_StartActorSkeletalAnimation(a, D_80139F38, 4);
            break;
        }
        break;
    case 1:
        switch (a[3]) {
        case 0:
            coal_door_part_inl(a);
            break;
        case 1:
            func_80113BC4(a);
            break;
        case 2:
            func_80113D08(a);
            break;
        case 3:
            break;
        case 4:
            func_80113E4C(a);
            break;
        case 5:
            coal_door_part_inl(a);
            break;
        case 6:
            func_80114024(a);
            break;
        case 7:
            break;
        }
        if (a[3] == 7 && !(g_PurifiedAreas & 4)) {
            a[1] = 1;
            f_AdvanceActorSkeletalAnimation(a);
            f_UpdateActorScaledOffsetModelTransforms(a);
        } else {
            a[1] = 1;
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

s32 func_80114650(u8 *a, u8 *b) {
    s32 r = 0;

    switch (a[0x46]) {
    case 0:
        M2C_FIELD(a, s16 *, 0x50) -= 0x40;
        if (M2C_FIELD(a, s16 *, 0x50) < 0) {
            M2C_FIELD(a, s16 *, 0x50) = 0;
            r = 1;
        }
        break;
    case 1:
        M2C_FIELD(a, s16 *, 0x50) += 0x40;
        if (M2C_FIELD(a, s16 *, 0x50) > 0) {
            M2C_FIELD(a, s16 *, 0x50) = 0;
            r = 1;
        }
        break;
    }
    M2C_FIELD(b, s16 *, 0xA) = M2C_FIELD(a, s16 *, 0x5A) - M2C_FIELD(a, s16 *, 0x50);
    return r;
}

extern u8 D_800BFA03;
void func_801146D8(u8 *a) {
    u8 *s = *(u8 **)(a + 0x10);
    u8 *q;
    u8 v;

    switch (a[5]) {
    case 0:
        *(u16 *)(a + 0x2E) = *(u16 *)(*(u8 **)(s + 0xD0) + 0x2C) + ((rcos(*(s16 *)(a + 0x56)) * 16) >> 12);
        *(u16 *)(a + 0x32) = *(u16 *)(*(u8 **)(s + 0xD0) + 0x30) + 0x80;
        *(u16 *)(a + 0x36) = *(u16 *)(*(u8 **)(s + 0xD0) + 0x34) - ((rsin(*(s16 *)(a + 0x56)) * 32) >> 12);
        break;
    case 1:
        *(s16 *)(a + 0x4A) = -0x3000;
        *(s16 *)(a + 0x50) = 0x380;
        *(u8 **)(a + 0x14) = *(u8 **)(s + 0x10);
        q = *(u8 **)(a + 0x14);
        *(u16 *)(a + 0x2E) = *(u16 *)(q + 0x2C);
        *(u16 *)(a + 0x32) = *(u16 *)(q + 0x2E);
        *(u16 *)(a + 0x36) = *(u16 *)(q + 0x30);
        a[5]++;
        break;
    case 2:
        q = *(u8 **)(a + 0x14);
        *(u16 *)(a + 0x4A) += *(u16 *)(a + 0x50);
        if (*(s16 *)(a + 0x4A) >= 0x2000) {
            *(s16 *)(a + 0x4A) = 0x2000;
        }
        *(s32 *)(a + 0x30) += *(s16 *)(a + 0x4A) << 8;
        if (*(s16 *)(a + 0x4A) >= 0 && *(s16 *)(a + 0x32) >= *(s16 *)(q + 0x2E) - 0x40) {
            a[0x18] = a[0x19] = a[0x1A] = 0x7F;
            *(u16 *)(a + 0x32) = *(u16 *)(q + 0x2E) - 0x20;
            a[5]++;
        }
        break;
    case 3:
        if (D_800BFA03 == 0xF) {
            a[0xD] = 3;
            a[5]++;
        }
        {
            s16 d = (a[0x18] >> 1) - 0x20;
            *(u16 *)(a + 0x32) = *(u16 *)(*(u8 **)(a + 0x14) + 0x2E) - d;
        }
        break;
    case 4:
        a[0x18] = a[0x19] = a[0x1A] = v = a[0x18] - 4;
        if ((s8)v <= 0) {
            D_800BFA03 = 0x10;
            a[0x18] = a[0x19] = a[0x1A] = 0;
            a[4] = 3;
        }
        {
            s16 d = (a[0x18] >> 1) - 0x20;
            *(u16 *)(a + 0x32) = *(u16 *)(*(u8 **)(a + 0x14) + 0x2E) - d;
        }
        break;
    }
    if (f_TestAndQueueActorForRender(a) != 0) {
        f_UpdateActorUnscaledModelTransforms(a);
    }
}

void f_UpdateCoalMiningTownScenePropActor();
extern void *g_FileTableEntry10;
extern u8 D_80139100[];
extern u8 g_Camera[];
extern u8 g_ScratchMatrix0[];
extern u8 D_80129A7C[];
/* func_80114CC8, inlined */
static inline void inl_80114CC8(u8 *a) {
    u8 *p;

    if (f_InitializeSinglePartActorModel(a, 0xC, 0x26) == 0) {
        M2C_FIELD(a, s16 *, 0x54) = 0;
        M2C_FIELD(a, s16 *, 0x56) = 0;
        M2C_FIELD(a, s16 *, 0x58) = 0;
        p = f_AllocateActor(a, 0x81, 3, 0x10);
        M2C_FIELD(p, void **, 0x1C) = f_UpdateCoalMiningTownScenePropActor;
        p[3] = 1;
        M2C_FIELD(p, s16 *, 0x2E) = M2C_FIELD(a, s16 *, 0x2E);
        M2C_FIELD(p, s16 *, 0x32) = M2C_FIELD(a, s16 *, 0x32) + 0x136;
        M2C_FIELD(p, s16 *, 0x36) = M2C_FIELD(a, s16 *, 0x36);
    }
}
/* func_80114D80, inlined */
static inline void inl_80114D80(u8 *a) {
    M2C_FIELD(a, void **, 0x3C) = g_FileTableEntry10;
    f_StartActorTimedFrameSequence(a, D_80139100, 0x16);
    a[0xD] = 1;
    M2C_FIELD(a, s16 *, 0x5C) = 0;
    a[0xB] = 0x13;
    M2C_FIELD(a, s16 *, 0x54) = 0;
    M2C_FIELD(a, s16 *, 0x56) = 0;
    M2C_FIELD(a, s16 *, 0x58) = 0;
    a[0x47] = 0;
    a[8] = 0;
}
/* func_80114E9C, inlined */
static inline void inl_80114E9C(u8 *a) {
    M2C_FIELD(a, void **, 0x3C) = g_FileTableEntry10;
    f_StartActorTimedFrameSequence(a, D_80139100, 0x14);
    a[0xD] = 1;
    M2C_FIELD(a, s16 *, 0x5C) = 0;
    a[0xB] = 0x10;
    M2C_FIELD(a, s16 *, 0x54) = 0;
    M2C_FIELD(a, s16 *, 0x56) = 0;
    M2C_FIELD(a, s16 *, 0x58) = 0;
    a[0x47] = 0;
    a[8] = 0;
}
/* func_8011501C, inlined */
static inline void inl_8011501C(void *arg0) {
    M2C_UNK var_a2;

    var_a2 = 0x38;
    if ((u8) D_800BFA03 >= 4U) {
        var_a2 = 0x39;
    }
    if (f_InitializeSinglePartActorModel(arg0, 0xC, var_a2) == 0) {
        M2C_FIELD(arg0, u8 *, 0xD) = (u8) (M2C_FIELD(arg0, u8 *, 0xD) | 4);
        M2C_FIELD(M2C_FIELD(arg0, void **, 0xC0), s8 *, 0x3F) = 0x50;
        M2C_FIELD(arg0, s16 *, 0x54) = 0;
        M2C_FIELD(arg0, s16 *, 0x56) = 0;
        M2C_FIELD(arg0, s16 *, 0x58) = 0;
        f_UpdateActorUnscaledModelTransforms(arg0);
    }
}
/* func_80115148, inlined */
static inline void inl_80115148(u8 *a) {
    if (f_InitializeSinglePartActorModel(a, 0xC, 0x3E) == 0) {
        a[0xD] = 0;
        M2C_FIELD(a, s16 *, 0x54) = 0;
        M2C_FIELD(a, s16 *, 0x56) = 0x898;
        M2C_FIELD(a, s16 *, 0x58) = 0;
    }
}
/* func_80114DE4, inlined */
static inline void inl_80114DE4(u8 *a) {
    u8 *s;
    u8 *m;

    if (g_InsideWeaponlessInterior == 0) {
        a[4] = 3;
        return;
    }
    a[1] = M2C_FIELD(a, u8 **, 0x10)[1];
    f_AdvanceActorTimedFrameSequence(a);
    s = g_Camera;
    m = g_ScratchMatrix0;
    M2C_FIELD(a, s16 *, 0x56) = -M2C_FIELD(s, s16 *, 0x22);
    f_SetIdentityMatrix(m);
    RotMatrix(a + 0x54, m);
    MulMatrix0(s + 0x28, m, a + 0x98);
    M2C_FIELD(a, s32 *, 0xAC) = M2C_FIELD(a, s16 *, 0x2E);
    M2C_FIELD(a, s32 *, 0xB0) = M2C_FIELD(a, s16 *, 0x32);
    M2C_FIELD(a, s32 *, 0xB4) = M2C_FIELD(a, s16 *, 0x36);
}
/* func_80114F98, inlined */
static inline void inl_80114F98(u8 *a) {
    switch (a[6]) {
    case 0:
        a[6]++;
        f_InitializeActorScript(a, NULL, D_80129A7C);
        a[0x70] = 1;
        break;
    case 1:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            a[4] = 3;
            f_EndScriptedInteractionAudio();
        }
        break;
    }
}
/* func_80115090, inlined */
static inline void inl_80115090(void *arg0) {
    if (g_GameState.pad1[0x192] == 3) {
        f_SetActorPartModel(M2C_FIELD(arg0, s32 *, 0xC0), 0xC, 0x39);
        g_GameState.pad1[0x192] = 4;
    }
    f_TestAndQueueActorForRender(arg0);
}
/* Shared lifecycle for several Coal-Mining Town props. Proven branches include linked exterior/interior
 * scenery and the trolley-rail-repair prop; some mode identities remain unresolved. */
void f_UpdateCoalMiningTownScenePropActor(u8 *a)
{
    switch (a[4]) {
    case 0:
        a[4] = 1;
        switch (a[3]) {
        case 0:
            inl_80114CC8(a);
            break;
        case 1:
            inl_80114D80(a);
            break;
        case 2:
            inl_80114E9C(a);
            break;
        case 9:
            inl_8011501C(a);
            break;
        case 12:
            inl_80115148(a);
            break;
        }
        break;
    case 1:
        switch (a[3]) {
        case 0:
            f_TestAndQueueActorForRender(a);
            f_UpdateActorUnscaledModelTransforms(a);
            break;
        case 1:
            inl_80114DE4(a);
            break;
        case 2:
            a[1] = 1;
            f_AdvanceActorTimedFrameSequence(a);
            break;
        case 3:
            inl_80114F98(a);
            break;
        case 9:
            inl_80115090(a);
            break;
        case 12:
            func_801146D8(a);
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

void f_UpdateCoalMiningTownScenePropActor();
void func_80114CC8(u8 *a) {
    u8 *p;

    if (f_InitializeSinglePartActorModel(a, 0xC, 0x26) == 0) {
        M2C_FIELD(a, s16 *, 0x54) = 0;
        M2C_FIELD(a, s16 *, 0x56) = 0;
        M2C_FIELD(a, s16 *, 0x58) = 0;
        p = f_AllocateActor(a, 0x81, 3, 0x10);
        M2C_FIELD(p, void **, 0x1C) = f_UpdateCoalMiningTownScenePropActor;
        p[3] = 1;
        M2C_FIELD(p, s16 *, 0x2E) = M2C_FIELD(a, s16 *, 0x2E);
        M2C_FIELD(p, s16 *, 0x32) = M2C_FIELD(a, s16 *, 0x32) + 0x136;
        M2C_FIELD(p, s16 *, 0x36) = M2C_FIELD(a, s16 *, 0x36);
    }
}

void func_80114D54(s32 arg0) {
    f_TestAndQueueActorForRender();
    f_UpdateActorUnscaledModelTransforms(arg0);
}

void func_80114D80(u8 *a) {
    M2C_FIELD(a, void **, 0x3C) = g_FileTableEntry10;
    f_StartActorTimedFrameSequence(a, D_80139100, 0x16);
    a[0xD] = 1;
    M2C_FIELD(a, s16 *, 0x5C) = 0;
    a[0xB] = 0x13;
    M2C_FIELD(a, s16 *, 0x54) = 0;
    M2C_FIELD(a, s16 *, 0x56) = 0;
    M2C_FIELD(a, s16 *, 0x58) = 0;
    a[0x47] = 0;
    a[8] = 0;
}

void func_80114DE4(u8 *a) {
    u8 *s;
    u8 *m;

    if (g_InsideWeaponlessInterior == 0) {
        a[4] = 3;
        return;
    }
    a[1] = M2C_FIELD(a, u8 **, 0x10)[1];
    f_AdvanceActorTimedFrameSequence(a);
    s = g_Camera;
    m = g_ScratchMatrix0;
    M2C_FIELD(a, s16 *, 0x56) = -M2C_FIELD(s, s16 *, 0x22);
    f_SetIdentityMatrix(m);
    RotMatrix(a + 0x54, m);
    MulMatrix0(s + 0x28, m, a + 0x98);
    M2C_FIELD(a, s32 *, 0xAC) = M2C_FIELD(a, s16 *, 0x2E);
    M2C_FIELD(a, s32 *, 0xB0) = M2C_FIELD(a, s16 *, 0x32);
    M2C_FIELD(a, s32 *, 0xB4) = M2C_FIELD(a, s16 *, 0x36);
}

void func_80114E9C(u8 *a) {
    M2C_FIELD(a, void **, 0x3C) = g_FileTableEntry10;
    f_StartActorTimedFrameSequence(a, D_80139100, 0x14);
    a[0xD] = 1;
    M2C_FIELD(a, s16 *, 0x5C) = 0;
    a[0xB] = 0x10;
    M2C_FIELD(a, s16 *, 0x54) = 0;
    M2C_FIELD(a, s16 *, 0x56) = 0;
    M2C_FIELD(a, s16 *, 0x58) = 0;
    a[0x47] = 0;
    a[8] = 0;
}

void func_80114F00(void *arg0) {
    M2C_FIELD(arg0, s8 *, 1) = 1;
    f_AdvanceActorTimedFrameSequence();
}

void f_UpdateCoalMiningTownScenePropActor();
void func_80114F24(u8 *a) {
    u8 *p = f_AllocateActor(a, 1, 3, 0x10);

    M2C_FIELD(p, void **, 0x1C) = f_UpdateCoalMiningTownScenePropActor;
    p[3] = 3;
    M2C_FIELD(p, s16 *, 0x2E) = M2C_FIELD(a, s16 *, 0x2E);
    M2C_FIELD(p, s16 *, 0x32) = M2C_FIELD(a, s16 *, 0x32);
    M2C_FIELD(p, s16 *, 0x36) = M2C_FIELD(a, s16 *, 0x36);
    f_BeginScriptedInteractionAudio(1, 1);
}

void func_80114F90(void) {
}

void func_80114F98(u8 *a) {
    switch (a[6]) {
    case 0:
        a[6]++;
        f_InitializeActorScript(a, NULL, D_80129A7C);
        a[0x70] = 1;
        break;
    case 1:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            a[4] = 3;
            f_EndScriptedInteractionAudio();
        }
        break;
    }
}

void func_8011501C(void *arg0) {
    M2C_UNK var_a2;

    var_a2 = 0x38;
    if ((u8) D_800BFA03 >= 4U) {
        var_a2 = 0x39;
    }
    if (f_InitializeSinglePartActorModel(arg0, 0xC, var_a2) == 0) {
        M2C_FIELD(arg0, u8 *, 0xD) = (u8) (M2C_FIELD(arg0, u8 *, 0xD) | 4);
        M2C_FIELD(M2C_FIELD(arg0, void **, 0xC0), s8 *, 0x3F) = 0x50;
        M2C_FIELD(arg0, s16 *, 0x54) = 0;
        M2C_FIELD(arg0, s16 *, 0x56) = 0;
        M2C_FIELD(arg0, s16 *, 0x58) = 0;
        f_UpdateActorUnscaledModelTransforms(arg0);
    }
}

void func_80115090(void *arg0) {
    if (g_GameState.pad1[0x192] == 3) {
        f_SetActorPartModel(M2C_FIELD(arg0, s32 *, 0xC0), 0xC, 0x39);
        g_GameState.pad1[0x192] = 4;
    }
    f_TestAndQueueActorForRender(arg0);
}

void f_UpdateCoalMiningTownScenePropActor();
u8 *func_801150EC(s32 a) {
    u8 *p = f_AllocateActorRecordByType(1, 3, 1);

    if (p == NULL) {
        return NULL;
    }
    p[0x2] = 16;
    p[0x3] = 12;
    M2C_FIELD(p, void **, 0x1C) = f_UpdateCoalMiningTownScenePropActor;
    M2C_FIELD(p, s32 *, 0x10) = a;
    return p;
}

extern s32 g_SpawnedPickup;
#define PLAYER (*(u8 **)&g_SpawnedPickup)
void func_80115148(u8 *a) {
    if (f_InitializeSinglePartActorModel(a, 0xC, 0x3E) == 0) {
        a[0xD] = 0;
        M2C_FIELD(a, s16 *, 0x54) = 0;
        M2C_FIELD(a, s16 *, 0x56) = 0x898;
        M2C_FIELD(a, s16 *, 0x58) = 0;
    }
}

typedef struct { u16 x, w, z, d; } Box518C;
extern Box518C D_80129BDC[];
s32 func_8011518C(u8 *a, s32 r)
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
void func_801167C4(u8 *a, s32 ang);
void func_801152A8(void) {
    u8 *t = g_Tomba;
    u8 *c;
    u8 *g;
    V4u *e;
    u16 w;
    u32 j;

    e = (V4u *)D_80129B6C[g_CurrentInterior];
    j = U16_5dc5(t, 0x6A) & 0xF0;
    e = (V4u *)((u8 *)e + (j >> 1));
    U16_5dc5(t, 0x2E) = e->x;
    c = g_CameraState_u8Array;
    if (H16(t, 0x17E) < 0) {
        U16_5dc5(t, 0x32) = e->y + 0x46;
    } else {
        U16_5dc5(t, 0x32) = e->y;
    }
    D_1F800184 = 0;
    D_1F8001C6 = 0;
    g = g_SceneState_u8Array;
    w = e->z;
    U16_5dc5(t, 0x36) = w;
    w = e->w;
    g[0xE] = 1;
    c[2] = 2;
    c[3] = 0;
    U16_5dc5(t, 0x56) = w;
    if (g[0xF] != 7) {
        if (g[0xF] == 4) {
            P1F *s = (P1F *)g_Camera;
            V3u *tb = D_80129B8C;
            s->x = tb[t[0x6A] >> 5].v[0];
            s->y = tb[t[0x6A] >> 5].v[1];
            s->z = tb[t[0x6A] >> 5].v[2];
        } else {
            P1F *s = (P1F *)g_Camera;
            V3u *tb = D_80129BA4;
            s->x = tb[g[0xF]].v[0];
            s->y = tb[g[0xF]].v[1];
            s->z = tb[g[0xF]].v[2];
        }
        f_ResetTombaControlState(t);
        t[5] = 0x24;
        t[6] = 0;
    } else {
        H16(c, 0xA) = 0x118;
        g[7] = 1;
        t[5] = 6;
        t[6] = 4;
        t[7] = 0;
        H16(t, 0x6A) = 0;
        H16(c, 0x52) = 0x1C00;
        W32(c, 0x58) = 0x160;
        H16(c, 0xE) = U16_5dc5(t, 0x32) + ((rsin(H16(c, 0xA)) * (g_CameraDistance + W32(c, 0x58))) >> 12);
        func_801167C4(c, (U16_5dc5(c, 0x52) + 0x800) & 0xFFF);
    }
    f_SnapCameraPositionAndRebuildView(c, t + 0x2C);
}

void func_801167C4(u8 *a, s32 ang);
extern u16 *D_80129B6C_u16PtrArray[];
void func_801154DC(void)
{
    u8 *t = g_Tomba;
    u8 *cam;
    u16 *p;
    u8 *g;
    u16 k;
    s32 i;
    u16 rs_l6;

    g = g_SceneState_u8Array;
    t[0x16B] = 0;
    g[0xE] = 0;
    D_1F800184 = NULL;
    {u16 *q; u32 j;
    p = D_80129B6C_u16PtrArray[g[0xF]];
    j = U(t, 0x6A) & 0xF0;
    q = p + 4;
    p = (u16 *)((u8 *)q + (j >> 1));}
    U(t, 0x2E) = p[0];
    cam = g_CameraState_u8Array;
    if (S(t, 0x17E) < 0) {
        U(t, 0x32) = p[1] + 0x46;
    } else {
        U(t, 0x32) = p[1];
    }
    k = p[2];
    D_1F8001C6 = 0;
    U(t, 0x36) = k;
    __asm__ volatile("");
    rs_l6 = p[3];
    cam[2] = 3;
    cam[3] = 0;
    U(t, 0x56) = rs_l6;
    if (g_CurrentInterior == 7) {
        t[5] = 6;
        t[6] = 4;
        t[7] = 1;
        U(t, 0x6A) = 0;
        U(cam, 0x52) = U(t, 0x56);
    } else {
        f_ResetTombaControlState(t);
        t[5] = 0x24;
        t[6] = 0;
        U(cam, 0x52) = U(t, 0x56) + 0x800;
    }
    *(s32 *)(cam + 0x58) = 0;
    S(cam, 0xA) = 0x178;
    func_801167C4(cam, (U(cam, 0x52) + 0x800) & 0xFFF);
    f_SnapCameraPositionAndRebuildView(cam, t + 0x2C);
}

s32 func_80115620(s32 arg0, s32 arg1, s32 arg2) {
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
#define H(p, o) (*(s16 *)((u8 *)(p) + (o)))
#define U_d0c0(p, o) (*(u16 *)((u8 *)(p) + (o)))
#define W(p, o) (*(s32 *)((u8 *)(p) + (o)))
void func_80115794(u8 *a, u8 *t, s32 ang0) {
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
            r = (u32)(-(rcos(H(a, 0x6E)) * -H(a, 0x6C))) >> 12;
        } else {
            r = (u32)(-(rcos(H(a, 0xA)) * -H(a, 0x6C))) >> 12;
        }
    } else {
        r = (u32)(-(rcos(H(a, 0xA)) * (g_CameraDistance + W(a, 0x58)))) >> 12;
    }
    x = U_d0c0(t, 0x2E) + ((rcos(ang) * r) >> 12);
    z = U_d0c0(t, 0x36) - ((rsin(ang) * r) >> 12);
    p[0].hi = x;
    p[2].hi = z;
    if (g_InsideWeaponlessInterior == 0) {
        func_8011518C(p, 0x258);
    }
    sc = g_Camera;
    dz = p[2].hi - U_d0c0(sc, 0xA);
    dx = p[0].hi - U_d0c0(sc, 2);
    ang2 = ratan2(-dz, dx);
    d = SquareRoot0(dx * dx + dz * dz);
    W(g_Camera, 0) += rcos(ang2) * d;
    W(sc, 8) -= rsin(ang2) * d;
    if (d < 0x191) {
        a[0x66] |= 1;
    }
}

void func_80115994(u8 *a, s16 b)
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
s32 func_80125F7C(s32 *pos, s16 *off);
static inline s32 probe(u8 *t, s32 ang0) {
    u16 ang = ang0;
    s32 c = (rcos(ang) * 1200) >> 12;
    s32 s = -(rsin(ang) * 1200) >> 12;
    s16 *v = g_ScratchVectorA_s16Array;
    v[0] = c;
    v[2] = s;
    v[1] = H16(t, 0x62);
    return func_80125F7C((s32 *)(t + 0x2C), v);
}
s32 func_80115AAC(u8 *a) {
    u8 *t = g_Tomba;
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
    a0v = (U16_5dc5(t, 0x56) + 0x800) & 0xFFF;
    c = (rcos(a0v) * 1200) >> 12;
    s = -(rsin(a0v) * 1200) >> 12;
    v = g_ScratchVectorA_s16Array;
    v[0] = c;
    v[2] = s;
    v[1] = H16(t, 0x62);
    a[0x65] = func_80125F7C((s32 *)(t + 0x2C), v);
    v[0] = (s16)c / 2;
    v[2] = (s16)s / 2;
    v[1] = H16(t, 0x62);
    a[0x65] |= func_80125F7C((s32 *)(t + 0x2C), v);
    if (a[0x65] != 0) {
        v[0] = 0;
        v[2] = 0;
        v[1] = H16(t, 0x62);
        q.x = g_Camera_P1F.x;
        q.y = U16_5dc5(t, 0x32);
        q.z = g_Camera_P1F.z;
        if (func_80125F7C((s32 *)&q, v) == 0) {
            if (f_TestWrappedAngleSide(H16(t, 0x56), H16(a, 0x52), 0) == 0) {
                goto end;
            }
        }
        if (f_TestWrappedAngleSide((s16)(U16_5dc5(t, 0x56) + 0x400), H16(a, 0x52), 0) == 0) {
            w = U16_5dc5(t, 0x56) - 0x400;
        } else {
            w = U16_5dc5(t, 0x56) + 0x400;
        }
        ang = w & 0xFFF;
        if (probe(t, ang) != 0) {
            s32 ang2 = ang + 0x800;
            if (probe(t, ang2) != 0) {
                goto end;
            }
            ang = ang2;
        }
        do {
            H16(a, 0x6A) = ang - 0x800;
            a[0x65] = 2;
        } while (0);
    }
end:
    return a[0x65];
}

void func_80115D84(u8 *a, u8 *t) {
    if (D_1F8001C6 != 0) {
        H(a, 0x52) = func_80115620(H(t, 0x56), H(a, 0x52), 2);
        return;
    }
    if (g_InteriorTransitionGate != 0 || t[0x17A] != 0) {
        return;
    }
    switch (a[3]) {
    case 0:
        if (H(t, 0x44) < 0xE00) {
            a[3] = 1;
            H(a, 0x68) = 0x14;
            return;
        }
        if (func_80115AAC(a) == 0) {
            H(a, 0x52) = func_80115620(H(t, 0x56), H(a, 0x52), 1);
        }
        return;
    case 1:
        if (H(t, 0x44) >= 0xD01) {
            break;
        }
        if (--H(a, 0x68) == 0) {
            a[3]++;
        }
        return;
    case 2:
        if (H(t, 0x44) >= 0xB00) {
            break;
        }
        if (func_80115AAC(a) == 0) {
            H(a, 0x52) = func_80115620(H(t, 0x56), H(a, 0x52), 0);
        } else if (a[0x65] == 2) {
            a[3]++;
            H(a, 0x52) = func_80115620(H(a, 0x6A), H(a, 0x52), 0);
        }
        return;
    case 3:
        if (H(t, 0x44) != 0) {
            break;
        }
        if (func_80115AAC(a) == 0) {
            H(a, 0x52) = func_80115620(H(a, 0x6A), H(a, 0x52), 0);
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
/* func_801167C4, inlined */
static inline void inl_801167C4(u8 *a, s32 ang) {
    u8 *t = g_Tomba;
    s16 *c;
    s16 r;
    s16 x, z;

    r = -(rcos(H(a, 0xA)) * ((c = (s16 *)g_Camera)[0xF] + W(a, 0x58))) >> 12;
    x = H(t, 0x2E) + ((rcos((s16)ang) * r) >> 12);
    z = H(t, 0x36) - ((rsin((s16)ang) * r) >> 12);
    c[1] = x;
    c[5] = z;
    a[0x66] |= 1;
}
void func_80115F58(u8 *a) {
    u8 *t = g_Tomba;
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

    switch (a[2]) {
    case 0:
        p = g_CameraState_u8Array;
        H(p, 0x6C) = 0x500;
        H(p, 0x6E) = 0xA0;
        a[0x65] = 0;
        W(a, 0x58) = 0;
        g_CameraDistance = -0xA0A;
        U_d0c0(a, 0x68) = 0;
        a[3] = 0;
        a[2]++;
        if (g_AreaSection == 8) {
            H(a, 0xA) = 0x40;
        } else {
            H(a, 0xA) = 0x178;
        }
        H(a, 0x52) = U_d0c0(t, 0x56) + 0x800;
        k = rsin(H(a, 0xA));
        sc = g_Camera;
        H(a, 0xE) = U_d0c0(t, 0x32) + ((k * H(sc, 0x1E)) >> 12);
        inl_801167C4(a, (U_d0c0(a, 0x52) + 0x800) & 0xFFF);
        if ((u32)(g_GameplayPhase - 5) < 2) {
            H(a, 0xA) = 0x160;
            W(a, 0x58) = 0x320;
            a[2] = 5;
            inl_801167C4(a, (U_d0c0(a, 0x52) + 0x800) & 0xFFF);
            func_80115994(a, H(a, 0x3E));
            f_SnapCameraPositionAndRebuildView(a, t + 0x2C);
            break;
        }
    case 1:
        f_ApproachCameraPositionAndRebuildView(a, t + 0x2C);
        func_80115794(a, t, (s16)(U_d0c0(a, 0x52) + 0x800));
        func_80115994(a, H(t, 0x32));
        func_80115D84(a, t);
        g1 = (u8 *)&g_SceneState;
        if (g1[0xE] != 0 && g1[0xF] != 7) {
            H(a, 0xA) = 0x10;
            goto set360;
        }
        if (g_AreaSection == 8) {
            H(a, 0xA) = 0x40;
        } else if (!(H(t, 0x6A) & 0xC800)) {
            H(a, 0xA) = 0x178;
        } else {
            H(a, 0xA) = 0x280;
        }
        if (t[0x17A] != 0) {
        set360:
            W(a, 0x58) = 0x360;
        } else {
            W(a, 0x58) = 0;
        }
        break;
    case 2:
        g = (u8 *)&g_SceneState;
        switch (g[0xF]) {
        case 7:
            inl_801167C4(a, (U_d0c0(a, 0x52) + 0x800) & 0xFFF);
            func_80115994(a, H(t, 0x32));
            f_SnapCameraPositionAndRebuildView(a, t + 0x2C);
            break;
        case 3:
            f_ApproachCameraPositionAndRebuildView(a, t + 0x2C);
            if (H(t, 0x36) >= 0x1EDC) {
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
            f_ApproachCameraPositionAndRebuildView(a, t + 0x2C);
            x = H(t, 0x2E);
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
        case 5:
        case 6:
            f_ApproachCameraPositionAndRebuildView(a, t + 0x2C);
            if (H(t, 0x32) < -0x1004) {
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
    case 3:
        if (a[3] == 0) {
            U_d0c0(a, 0x68) = 0x5A;
            a[3]++;
        } else if (--H(a, 0x68) == 0 || g_InteriorTransitionGate == 0) {
            a[2] = 1;
            a[3] = 0;
        }
        f_ApproachCameraPositionAndRebuildView(a, t + 0x2C);
        func_80115994(a, H(t, 0x32));
        break;
    case 4:
        a[2]++;
        f_SetCameraFocusPosition(t + 0x2C);
        W(a, 0x58) = 0x320;
        H(a, 0xA) = 0x160;
    case 5:
        f_ApproachCameraPositionAndRebuildView(a, t + 0x2C);
        func_80115794(a, t, (s16)(U_d0c0(a, 0x52) + 0x800));
        func_80115994(a, H(a, 0x3E));
        if (g_ScriptedInteractionMode == 0) {
            a[2] = 1;
            a[3] = 0;
        }
        break;
    }
}

void func_801167A8(void)
{
    CameraState *c = &g_CameraState;

    c->unk6C = 0x500;
    c->unk6E = 0xA0;
}

void func_801167C4(u8 *a, s32 ang) {
    u8 *t = g_Tomba;
    u8 *sc;
    s16 r;
    s16 x, z;

    r = -(rcos(M2C_FIELD(a, s16 *, 0xA)) * (M2C_FIELD((sc = g_Camera), s16 *, 0x1E) + M2C_FIELD(a, s32 *, 0x58))) >> 12;
    x = M2C_FIELD(t, s16 *, 0x2E) + ((rcos((s16)ang) * r) >> 12);
    z = M2C_FIELD(t, s16 *, 0x36) - ((rsin((s16)ang) * r) >> 12);
    M2C_FIELD(sc, s16 *, 0x2) = x;
    M2C_FIELD(sc, s16 *, 0xA) = z;
    a[0x66] |= 1;
}

/* Loads X/Y/Z and yaw from the interior-indexed A02 transform table for one placement variant, adding the
 * mirrored-side Y offset when the actor orientation flag is set. */
void f_ApplyCoalMiningTownInteriorPlacementTransform(u8 *t, s32 i)
{
    u8 *p;
    u32 o;

    o = U(t, 0x6A) & 0xF0;
    p = D_80129B6C[g_CurrentInterior];
    p = p + i * 8 + (o >> 1);
    U(t, 0x2E) = U(p, 0);
    if (S(t, 0x17E) < 0) {
        U(t, 0x32) = U(p, 2) + 0x46;
    } else {
        U(t, 0x32) = U(p, 2);
    }
    U(t, 0x36) = U(p, 4);
    U(t, 0x56) = U(p, 6);
}

void func_80116918(u8 *a) {
    u8 *t = g_Tomba;
    s16 v[6];

    switch (a[4]) {
    case 0:
        M2C_FIELD(a, s16 *, 0x70) = 0x1400 - g_CameraYaw_u16;
        a[4]++;
        break;
    case 1:
        v[1] = M2C_FIELD(t, s16 *, 0x2E);
        v[3] = M2C_FIELD(t, s16 *, 0x32) - 0x20;
        v[5] = M2C_FIELD(t, s16 *, 0x36);
        f_ApproachCameraPositionAndRebuildView(a, v);
        func_80115794(a, t, M2C_FIELD(a, s16 *, 0x70));
        func_80115994(a, (s16)(M2C_FIELD(t, s16 *, 0x32) - 0x20));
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
/* func_801176EC, inlined */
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
void func_801169D8(a)
u8 *a;
{
    u8 *e = g_Tomba;
    s16 k;

    switch (a[6]) {
    case 0:
        if ((M2C_FIELD(e, s16 *, 0x6A) & 0xF000) == 0x2000) {
            s32 t;
            u8 c;
            t = inl_80117658(M2C_FIELD(e, u16 *, 0x6A) & 0x1F);
            t = inl_801176EC(M2C_FIELD(e, u16 *, 0x6A) & 0xF0, t);
            c = a[3];
            if (c == t) {
                M2C_FIELD(a, s16 *, 0x40) = 0x3C;
                a[6]++;
                k = D_80129C04[c];
                if (k != -1) {
                    M2C_FIELD(a, u8 **, 0x14) = f_SpawnMovementHintActor(k, 2);
                } else {
                    M2C_FIELD(a, u8 **, 0x14) = NULL;
                }
            }
        }
        break;
    case 1:
        if (M2C_FIELD(a, s16 *, 0x40) != 0) {
            M2C_FIELD(a, s16 *, 0x40)--;
        }
        if ((M2C_FIELD(e, s16 *, 0x6A) & 0xF000) != 0x2000 && M2C_FIELD(a, s16 *, 0x40) == 0) {
            if (M2C_FIELD(a, u8 **, 0x14) != NULL) {
                M2C_FIELD(a, u8 **, 0x14)[4] = 2;
                M2C_FIELD(a, u8 **, 0x14) = NULL;
            }
            a[6] = 0;
        }
        break;
    }
}

typedef struct { u8 pad0[7]; u8 unk7; u8 pad8[7]; u8 unkF; u8 unk10; } AreaState808_10;
extern AreaState808_10 g_SceneState_AreaState808_10;
void func_80116C14(a)
u8 *a;
{
    u8 *e = g_Tomba;
    s32 c;
    s32 t;
    s16 k;
    s32 r;
    u8 *p;

    switch (a[6]) {
    case 0:
        if (((M2C_FIELD(e, s16 *, 0x6A) & 0xF000) == 0x2000 && e[0x17B] == 0) || g_InteriorTransition == 5) {
            c = inl_80117658(M2C_FIELD(e, u16 *, 0x6A) & 0x1F);
            t = inl_801176EC(M2C_FIELD(e, u16 *, 0x6A) & 0xF0, c);
            if (c == a[0xBE]) {
                if (a[3] == t) {
                    g_SceneState_AreaState808_10.unk10 = 1;
                    g_SceneState_AreaState808_10.unkF = c;
                    D_1F8001C6 = 1;
                    a[0x5E] = 0;
                    k = D_80129C04[t];
                    if (k != -1) {
                        M2C_FIELD(a, u8 **, 0x14) = f_SpawnMovementHintActor(k, 2);
                    } else {
                        M2C_FIELD(a, u8 **, 0x14) = NULL;
                    }
                    if (a[0xBF] != 0) {
                        f_PlaySoundEffect(0x17, 0, 0xF);
                    }
                    if (M2C_FIELD(e, s16 *, 0x6A) != 0x2009) {
                        e[0x145] = 0;
                        f_ResetTombaControlState(e);
                        e[5] = 0;
                        e[6] = 0;
                        e[7] = 0;
                    }
                } else {
                    a[0x5E] = 1;
                }
                a[6]++;
            }
        }
        break;
    case 1:
        if (f_OpenInteriorEntranceDoor(a) != 0 && g_InsideWeaponlessInterior != 0) {
            a[6]++;
            f_ApplyInteriorEntranceDoorMirroredYaw(a);
        }
        break;
    case 2:
        r = g_SceneState_AreaState808_10.unk10;
        if (r == 2 && g_SceneState_AreaState808_10.unk7 == 0) {
            p = M2C_FIELD(a, u8 **, 0x14);
            a[6]++;
            if (p != NULL) {
                p[4] = r;
                M2C_FIELD(a, u8 **, 0x14) = NULL;
            }
        }
        break;
    case 3:
        if (((M2C_FIELD(e, s16 *, 0x6A) & 0xF000) == 0x2000 && e[0x17B] == 0) || g_InteriorTransition == 6) {
            t = inl_801176EC(M2C_FIELD(e, u16 *, 0x6A) & 0xF0, g_CurrentInterior);
            if (a[3] == t) {
                g_InteriorTransition = 3;
                a[0x5E] = 0;
                if (a[0xBF] != 0) {
                    f_PlaySoundEffect(0x17, 0, 0xF);
                }
                if (M2C_FIELD(e, s16 *, 0x6A) != 0x2009) {
                    e[0x145] = 0;
                    f_ResetTombaControlState(e);
                    e[5] = 0;
                    e[6] = 0;
                    e[7] = 0;
                }
            } else {
                if (a[0x5E] == 0) {
                    M2C_FIELD(a, u16 *, 0x56) = M2C_FIELD(a, u16 *, 0x5A);
                    f_UpdateActorUnscaledModelTransforms(a);
                }
                a[0x5E] = 1;
            }
            a[6]++;
        }
        break;
    case 4:
        if (g_SceneState_AreaState808_10.unk10 == 4 && g_SceneState_AreaState808_10.unk7 == 0) {
            a[6]++;
        }
        break;
    case 5:
        r = 0;
        switch (a[0x46]) {
        case 0:
            *(s16 *)(a + 0x50) += 0x40;
            if (*(s16 *)(a + 0x50) > 0) {
                *(s16 *)(a + 0x50) = 0;
                r = 1;
            }
            break;
        case 1:
            *(s16 *)(a + 0x50) -= 0x40;
            if (*(s16 *)(a + 0x50) < 0) {
                *(s16 *)(a + 0x50) = 0;
                r = 1;
            }
            break;
        }
        *(u16 *)(a + 0x56) = *(u16 *)(a + 0x5A) - *(u16 *)(a + 0x50);
        if (r != 0) {
            if (a[0x5E] == 0 && a[0xBF] != 0) {
                f_PlaySoundEffect(0x18, 0, 0xF);
            }
            a[6] = 0;
            a[0x5E] = 2;
        }
        break;
    }
}

extern u8 D_80129BF4[];
/* func_8011778C, inlined */
static inline void func_8011778C_inl(u8 *a)
{
    switch (a[5]) {
    case 0:
        if (g_EventRemoveAllTheCappers == 0xFF) {
            a[5] = 1;
            return;
        }
        func_801169D8(a);
        return;
    case 1:
        func_80116C14(a);
        return;
    }
}
void func_8011718C(u8 *a)
{
    switch (a[4]) {
    case 0:
        if (f_InitializeSinglePartActorModel(a, 0xC, D_80129BF4[a[3]]) != 0) {
            break;
        }
        a[0x5E] = 2;
        *(s16 *)(a + 0x50) = 0;
        *(s32 *)(a + 0x14) = 0;
        a[0xBF] = 1;
        a[0x28] |= 0x80;
        a[4]++;
        *(s16 *)(a + 0x5A) = *(s16 *)(a + 0x56);
        switch (a[3]) {
        case 0:
            a[0x46] = 1;
            a[0xBE] = 0;
            break;
        case 1:
            a[0x46] = 1;
            a[0xBE] = 1;
            break;
        case 2:
            a[0x46] = 1;
            a[0xBE] = 2;
            break;
        case 3:
            a[0x46] = 1;
            a[0xBE] = 4;
            break;
        case 4:
            a[0x46] = 1;
            a[0xBE] = 4;
            break;
        case 5:
            a[0x46] = 1;
            a[0xBE] = 4;
            break;
        case 6:
            a[0x46] = 1;
            a[0xBE] = 4;
            break;
        case 7:
            a[0x46] = 1;
            a[0xBE] = 6;
            break;
        case 8:
            a[0x46] = 1;
            a[0xBE] = 6;
            break;
        case 9:
            a[0x46] = 1;
            a[0xBE] = 5;
            break;
        case 10:
            break;
        case 11:
            a[0xBF] = 0;
            *(s32 *)(*(u8 **)(a + 0xC0) + 0x40) = 0;
            a[0xBE] = 3;
            break;
        case 12:
            a[0xBF] = 0;
            *(s32 *)(*(u8 **)(a + 0xC0) + 0x40) = 0;
            a[0xBE] = 7;
            break;
        case 13:
            a[0xBF] = 0;
            *(s32 *)(*(u8 **)(a + 0xC0) + 0x40) = 0;
            a[0xBE] = 8;
            break;
        }
        f_UpdateActorUnscaledModelTransforms(a);
        break;
    case 1:
        switch (a[3]) {
        case 0:
            func_8011778C_inl(a);
            break;
        case 1:
            func_8011778C_inl(a);
            break;
        case 2:
            func_8011778C_inl(a);
            break;
        case 3:
            func_8011778C_inl(a);
            break;
        case 4:
            func_8011778C_inl(a);
            break;
        case 5:
            func_8011778C_inl(a);
            break;
        case 6:
            func_8011778C_inl(a);
            break;
        case 7:
            func_8011778C_inl(a);
            break;
        case 8:
            func_8011778C_inl(a);
            break;
        case 9:
            func_8011778C_inl(a);
            break;
        case 10:
            break;
        case 11:
            func_80116C14(a);
            break;
        case 12:
            func_80116C14(a);
            break;
        case 13:
            if (a[5] == 0) {
                func_801169D8(a);
            }
            break;
        }
        if (f_TestAndQueueActorForRender(a) != 0 && a[0x5E] == 0) {
            f_UpdateActorUnscaledModelTransforms(a);
        }
        if (g_InsideWeaponlessInterior != 0) {
            a[1] = 0;
        }
        a[0x29] = 0;
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

s32 func_801175D0(u8 *a) {
    s32 r = 0;

    switch (a[0x46]) {
    case 0:
        M2C_FIELD(a, s16 *, 0x50) += 0x40;
        if (M2C_FIELD(a, s16 *, 0x50) > 0) {
            M2C_FIELD(a, s16 *, 0x50) = 0;
            r = 1;
        }
        break;
    case 1:
        M2C_FIELD(a, s16 *, 0x50) -= 0x40;
        if (M2C_FIELD(a, s16 *, 0x50) < 0) {
            M2C_FIELD(a, s16 *, 0x50) = 0;
            r = 1;
        }
        break;
    }
    M2C_FIELD(a, s16 *, 0x56) = M2C_FIELD(a, s16 *, 0x5A) - M2C_FIELD(a, s16 *, 0x50);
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

s32 func_801176EC(s32 a, s32 b) {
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

void func_8011778C(void *arg0) {
    u8 temp_v1;

    temp_v1 = M2C_FIELD(arg0, u8 *, 5);
    switch (temp_v1) {                              /* irregular */
    case 0:
        if (g_EventRemoveAllTheCappers == 0xFF) {
            M2C_FIELD(arg0, u8 *, 5) = 1U;
            return;
        }
        func_801169D8();
        return;
    case 1:
        func_80116C14();
        return;
    }
}

extern u8 g_EventRemoveAllTheCappers;
void func_801177F8(void *arg0) {
    u8 temp_v1;

    temp_v1 = M2C_FIELD(arg0, u8 *, 5);
    switch (temp_v1) {                              /* irregular */
    case 0:
        if (g_EventRemoveAllTheCappers == 0xFF) {
            M2C_FIELD(arg0, u8 *, 5) = 1U;
            return;
        }
        func_801169D8();
        return;
    case 1:
        func_80116C14();
        return;
    }
}

extern u8 g_EventRemoveAllTheCappers;
void func_80117864(void *arg0) {
    u8 temp_v1;

    temp_v1 = M2C_FIELD(arg0, u8 *, 5);
    switch (temp_v1) {                              /* irregular */
    case 0:
        if (g_EventRemoveAllTheCappers == 0xFF) {
            M2C_FIELD(arg0, u8 *, 5) = 1U;
            return;
        }
        func_801169D8();
        return;
    case 1:
        func_80116C14();
        return;
    }
}

extern u8 g_EventRemoveAllTheCappers;
void func_801178D0(void *arg0) {
    u8 temp_v1;

    temp_v1 = M2C_FIELD(arg0, u8 *, 5);
    switch (temp_v1) {                              /* irregular */
    case 0:
        if (g_EventRemoveAllTheCappers == 0xFF) {
            M2C_FIELD(arg0, u8 *, 5) = 1U;
            return;
        }
        func_801169D8();
        return;
    case 1:
        func_80116C14();
        return;
    }
}

extern u8 g_EventRemoveAllTheCappers;
void func_8011793C(void *arg0) {
    u8 temp_v1;

    temp_v1 = M2C_FIELD(arg0, u8 *, 5);
    switch (temp_v1) {                              /* irregular */
    case 0:
        if (g_EventRemoveAllTheCappers == 0xFF) {
            M2C_FIELD(arg0, u8 *, 5) = 1U;
            return;
        }
        func_801169D8();
        return;
    case 1:
        func_80116C14();
        return;
    }
}

extern u8 g_EventRemoveAllTheCappers;
void func_801179A8(void *arg0) {
    u8 temp_v1;

    temp_v1 = M2C_FIELD(arg0, u8 *, 5);
    switch (temp_v1) {                              /* irregular */
    case 0:
        if (g_EventRemoveAllTheCappers == 0xFF) {
            M2C_FIELD(arg0, u8 *, 5) = 1U;
            return;
        }
        func_801169D8();
        return;
    case 1:
        func_80116C14();
        return;
    }
}

extern u8 g_EventRemoveAllTheCappers;
void func_80117A14(void *arg0) {
    u8 temp_v1;

    temp_v1 = M2C_FIELD(arg0, u8 *, 5);
    switch (temp_v1) {                              /* irregular */
    case 0:
        if (g_EventRemoveAllTheCappers == 0xFF) {
            M2C_FIELD(arg0, u8 *, 5) = 1U;
            return;
        }
        func_801169D8();
        return;
    case 1:
        func_80116C14();
        return;
    }
}

extern u8 g_EventRemoveAllTheCappers;
void func_80117A80(void *arg0) {
    u8 temp_v1;

    temp_v1 = M2C_FIELD(arg0, u8 *, 5);
    switch (temp_v1) {                              /* irregular */
    case 0:
        if (g_EventRemoveAllTheCappers == 0xFF) {
            M2C_FIELD(arg0, u8 *, 5) = 1U;
            return;
        }
        func_801169D8();
        return;
    case 1:
        func_80116C14();
        return;
    }
}

extern u8 g_EventRemoveAllTheCappers;
void func_80117AEC(void *arg0) {
    u8 temp_v1;

    temp_v1 = M2C_FIELD(arg0, u8 *, 5);
    switch (temp_v1) {                              /* irregular */
    case 0:
        if (g_EventRemoveAllTheCappers == 0xFF) {
            M2C_FIELD(arg0, u8 *, 5) = 1U;
            return;
        }
        func_801169D8();
        return;
    case 1:
        func_80116C14();
        return;
    }
}

extern u8 g_EventRemoveAllTheCappers;
void func_80117B58(void *arg0) {
    u8 temp_v1;

    temp_v1 = M2C_FIELD(arg0, u8 *, 5);
    switch (temp_v1) {                              /* irregular */
    case 0:
        if (g_EventRemoveAllTheCappers == 0xFF) {
            M2C_FIELD(arg0, u8 *, 5) = 1U;
            return;
        }
        func_801169D8();
        return;
    case 1:
        func_80116C14();
        return;
    }
}

void func_80117BC4(void) {
}

void func_80117BCC(void) {
    func_80116C14();
}

void func_80117BEC(void) {
    func_80116C14();
}

void func_80117C0C(void *arg0) {
    if (M2C_FIELD(arg0, u8 *, 5) == 0) {
        func_801169D8();
    }
}

typedef struct { s16 w, h; } BoxWH;
extern s16 D_80129C20[];
extern BoxWH D_80129C40[];
void func_80117C3C(u8 *a)
{
    s16 *t;
    BoxWH *b;
    s16 w;

    switch (a[4]) {
    case 0:
        t = D_80129C20;
        if (f_InitializeSinglePartActorModel(a, 0xC, t[a[3]]) != 0) {
            break;
        }
        a[0] = 1;
        a[0x29] = 0;
        a[4]++;
        b = (BoxWH *)(((t[a[3]] - 0xB) << 2) + (s32)D_80129C40);
        w = b->w;
        M2C_FIELD(a, s16 *, 0x80) = w;
        M2C_FIELD(a, s16 *, 0x82) = w * 2;
        w = b->h;
        M2C_FIELD(a, s16 *, 0x84) = w;
        M2C_FIELD(a, s16 *, 0x86) = w;
        break;
    case 1:
        if (f_TestAndQueueActorForRender(a) != 0) {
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

typedef struct { u8 pad[0xC0]; u8 *parts[1]; } PartsOwner80117D64;
#define D64_I16(o) (*(s16 *)(a->pad + (o)))
#define D64_W16(o) (*(u16 *)(a->pad + (o)))
void func_80117D64(PartsOwner80117D64 *a) {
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
void func_80117FC0(PartsOwner80117FC0 *a) {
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
void func_80118280(u8 *a, s32 i) {
    Placement16 *p = &D_80129C4C[i];
    u8 *e;

    e = func_8007AA38(a, p->b1 | ((p->b0 & 0x7F) << 8), 0, 0);
    if (e != NULL) {
        M2C_FIELD(e, u8 **, 0x10) = a;
        e[2] = p->b2;
        e[0x28] = p->b0;
        M2C_FIELD(a, u8 **, 0x14) = e;
        M2C_FIELD(e, s32 *, 0x2C) = p->x << 16;
        M2C_FIELD(e, s32 *, 0x30) = p->y << 16;
        M2C_FIELD(e, s32 *, 0x34) = p->z << 16;
        e[3] = p->b3;
        M2C_FIELD(e, s16 *, 0x54) = 0;
        M2C_FIELD(e, s16 *, 0x56) = 0;
        M2C_FIELD(e, s16 *, 0x58) = 0;
        M2C_FIELD(e, void **, 0x1C) = p->fn;
    }
}

typedef struct { u8 pad[0xC0]; u8 *parts[1]; } PartsOwner80118354;
typedef struct { u8 b0; u8 b1; s16 v[6]; s16 idx; } PartInit80118354;
extern u8 *g_FileTableEntry30;
extern PartInit80118354 D_80129C6C[];
void func_801255C0(s32 arg0);
void func_80118354(PartsOwner80118354 *a) {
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
            func_801255C0(0xC);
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
void f_UpdateBuryItInTheSandPitActor(u8 *a)
{
    u8 *g;
    u8 *h;
    s32 k;

    switch (a[4]) {
    case 0:
        if (f_InitializeSinglePartActorModel(a, 0xC, 0x3B) != 0) {
            break;
        }
        M2C_FIELD(a, s16 *, 0x80) = 0xBB;
        M2C_FIELD(a, s16 *, 0x82) = 0x180;
        a[0] = 1;
        M2C_FIELD(a, s16 *, 0x84) = 0x190;
        M2C_FIELD(a, s16 *, 0x86) = 0x190;
        a[0x29] = 0;
        a[0x2B] = 0;
        a[4]++;
        f_InitializeActorScript(a, 0, D_800A3CC0);
        h = (u8 *)&g_GameState;
        M2C_FIELD(a, s16 *, 0x32) = D_80129D4C[h[0x157] & 0x7F];
        if (h[0x50] == 0xFF) {
            a[4] = 2;
            a[0] = 3;
        }
        f_UpdateActorUnscaledModelTransforms(a);
        break;
    case 1:
        if (f_TestAndQueueActorForRender(a) != 0) {
            if (a[0x2B] == 1) {
                g = (u8 *)&g_GameState;
                k = g[0x157];
                k &= 0x7F;
                f_QueueResourceMessage(D_80129D54[k], 0x41);
                {
                    s16 *t = D_80129D4C;
                    do { k++; } while (0);
                    M2C_FIELD(a, s16 *, 0x32) = t[k];
                }
                g[0x157]++;
                f_UpdateActorUnscaledModelTransforms(a);
                a[0x2B] = 0;
                if (k == 3) {
                    f_UpdateEvent(0xC);
                    g[0x157] |= 0x80;
                    a[4] = 2;
                    a[0] = k;
                    a[5] = 0x80;
                }
            }
            if (a[5] == 0) {
                switch (a[6]) {
                case 0:
                    if (a[0x29] != 0) {
                        a[0x70] = 1;
                        a[6]++;
                    }
                    break;
                case 1:
                    if (a[0x70] == 0xFF) {
                        f_LoadActorScript(a, D_80129D5C);
                        a[0x70] = 1;
                        a[6]++;
                    }
                    break;
                case 2:
                    if (a[0x70] == 0xFF) {
                        g_GameState.pad1[0x156] |= 0x80;
                        a[5]++;
                    }
                    break;
                }
                f_RunActorScriptInterpreter(a);
            }
        }
        a[0x29] = 0;
        a[0x2B] = 0;
        break;
    case 2:
        if (f_TestAndQueueActorForRender(a) != 0) {
            f_UpdateActorUnscaledModelTransforms(a);
        }
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

/* Possible DSSYS_3.OBJ/DsMix */
s32 func_80118860(void) {
    func_801167A8();
    return 1;
}

typedef struct { u8 pad[0xC0]; u8 *parts[1]; } PartsOwner80118880;
extern s32 g_FileTableEntry29;
extern u8 D_8012A114[];
extern s16 *D_8012A100[];
void func_80118880(PartsOwner80118880 *a) {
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
        func_80118280(a->pad, a->pad[3] - 3);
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

s32 func_80118B50(s32 arg0) {
    if (M2C_FIELD(arg0, s16 *, 0x40) != 0) {
        if ((func_80119694(arg0, (s32) M2C_FIELD(arg0, s16 *, 0x2E), (s32) M2C_FIELD(arg0, s16 *, 0x36)) << 0x10) != 0) {
            M2C_FIELD(arg0, s8 *, 5) = 3;
        }
    } else if (g_GameState.pad1[0x18D] & 0x80) {
        if ((func_80119694(arg0, (s32) (s16) ((u16) M2C_FIELD(arg0, s16 *, 0x2E) - 0x14A), (s32) (s16) ((u16) M2C_FIELD(arg0, s16 *, 0x36) - 0x10E)) << 0x10) != 0) {
            M2C_FIELD(arg0, s8 *, 5) = 1;
            M2C_FIELD(arg0, s8 *, 6) = 0;
            M2C_FIELD(arg0, s8 *, 0x5E) = 4;
        }
    } else if ((func_80119694(arg0, (s32) (s16) ((u16) M2C_FIELD(arg0, s16 *, 0x2E) - 0x118), (s32) (s16) ((u16) M2C_FIELD(arg0, s16 *, 0x36) - 0x10E)) << 0x10) != 0) {
        g_GameState.pad1[0x18D] = 3;
        M2C_FIELD(arg0, s8 *, 5) = 0;
    }
    return func_801255A4((s32) (M2C_FIELD(arg0, u16 *, 0x44) << 0x10) >> 0x18);
}

extern u8 D_800BF9FE;
extern u16 D_800BF9D0;
extern s16 D_8012A120[];
extern s16 D_8012A140[];
extern u8 D_80129DD0[];
extern u8 D_80129DDC[];
s32 func_80119E68();
void func_80118C54(u8 *a) {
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
    case 0:
        g = (u8 *)&g_GameState;
        if (!(g[0x18E] & 0x80)) {
            func_80119E68(a, 0);
            H(a, 0x60) = -1;
            g[0x18E] = 2;
            H(a, 0x42) = 6;
            e[0x76] = 1;
            a[6] = 2;
            break;
        }
        if (H(a, 0x60) == 0x80) {
            if (g[0x19F] & 1) {
                g[0x19F] &= 0xFE;
                H(a, 0x60) = 0x81;
            } else {
                g[0x19F] &= 0xFD;
                H(a, 0x60) = 0x82;
            }
            func_80119E68(a, 2);
        } else if (H(a, 0x60) == 0x92) {
            H(a, 0x60) = 0x93;
            func_80119E68(a, 2);
        } else {
            if (g[0x1A6] == 0) {
                k = rand() & 1;
                g[0x1A6]++;
            } else {
                k = g[0x1A6] == 1;
            }
            if (k != 0) {
                g2 = (u8 *)&g_GameState;
                g2[0x1A6] |= 2;
                H(a, 0x60) = 0x4A;
                func_80119E68(a, 2);
            } else {
                k = rand() & 0xF;
                x = D_8012A120[k];
                if ((x == 0x60 || x == 0x5C) && g_GameState.itemCounts[x] == 0) {
                    do {
                        do {
                            H(a, 0x60) = x;
                        } while (0);
                    } while (0);
                } else {
                    mm = D_800BF9D0;
                    jj = k;
                    if (jj >= 4) {
                        s = D_8012A140[jj - 4];
                        if (((mm >> s) & 3) > 0) {
                            D_800BF9D0 = mm - (1 << s);
                        } else {
                            k = 0;
                        }
                    }
                    H(a, 0x60) = D_8012A120[k];
                }
                if (k < 0xC) {
                    m = 1;
                    H(a, 0x62) = m;
                    H(a, 0x60) |= 0x80;
                    func_80119E68(a, m);
                } else {
                    func_80119E68(a, 2);
                }
            }
        }
        H(a, 0x42) = 6;
        f_StartCameraTransformInterpolation(e, D_80129DD0, 0x1E);
        a[6]++;
        break;
    case 1:
        if (f_UpdateCameraTransformInterpolation(e) != 0) {
            e[0x76] = 1;
            a[6]++;
        }
        break;
    case 2:
        if (!(g_FrameCounter & 7)) {
            f_PlaySoundEffect(0x85, 0, 0);
            if (rand() & 1) {
                v[0].hi = U_d0c0(a, 0x2E) + 0xB4;
            } else {
                v[0].hi = U_d0c0(a, 0x2E) - 0xB4;
            }
            v[2].hi = U_d0c0(a, 0x36);
            v[1].hi = U_d0c0(a, 0x32) - 0x32;
            o = f_SpawnTransientEffectAtFixedPosition(8, v, 0);
            if (o != NULL) {
                o[0x28] |= 0x80;
            }
        }
        if (f_AdvanceActorSkeletalAnimation(a) == 1 && --H(a, 0x42) == 0) {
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

s32 func_8011A280(u8 *a);
s32 func_80119D58(u8 *a, s32 b);
s32 func_80119DEC(u8 *a);
void func_8011903C(u8 *a) {
    s32 s = a[6];
    s32 one = 1;

    switch (s) {
    case 0:
        if ((*(u8 **)(a + 0x14))[0x2B] == 2) {
            *(s16 *)(a + 0x40) = one;
            a[6]++;
        }
        break;
    case 1:
        if ((s16)func_80119D58(a, 0) != 0) {
            if (*(s16 *)(a + 0x40) != 0) {
                a[6]++;
            } else {
                a[5] = 2;
                a[6] = 0;
            }
        }
        break;
    case 2:
        if (a[0x2B] == one && g_ItemUseState == one && func_8011A280(a) != 0 && (s16)func_80119DEC(a) != 0) {
            a[0] = 2;
            a[5] = one;
            a[6] = 0;
            a[0x5E] = one;
        }
        break;
    case 3:
        if ((s16)func_80119D58(a, 1) != 0) {
            if (*(s16 *)(a + 0x40) != 0) {
                a[5] = 3;
            } else {
                (*(u8 **)(a + 0x14))[0x2B] = 0;
                a[0] = one;
            }
            a[6] = 0;
        }
        break;
    }
}

typedef struct { s16 pad0; s16 x; s16 pad4; s16 y; s16 pad8; s16 z; } V91B0;
extern u8 D_80129DE8[];
extern u8 D_80129DF4[];
extern u8 g_EventTheFuelThatBurnsWell;
s32 func_80119E68();
void func_801191B0(u8 *a)
{
    u8 *cam = g_CameraState_u8Array;
    u8 *e;
    s32 s;
    V91B0 v;

    switch (s = a[6]) {
    case 0:
        func_80119E68(a, 2);
        S(a, 0x42) = 6;
        f_StartCameraTransformInterpolation(cam, D_80129DF4, 0x1E);
        a[6]++;
        break;
    case 1:
        if (f_UpdateCameraTransformInterpolation(cam) != 0) {
            cam[0x76] = 1;
            v.x = S(a, 0x2E);
            v.y = S(a, 0x32) - 0xB4;
            v.z = S(a, 0x36) - 0xC8;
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
            if (--S(a, 0x42) == 0) {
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

s32 func_80119D58(u8 *a, s32 b);
s32 func_80119DEC(u8 *a);
void func_80119390(u8 *a) {
    s32 s = a[6];
    s32 one = 1;

    switch (s) {
    case 0:
        if ((*(u8 **)(a + 0x14))[0x2B] == 2) {
            *(s16 *)(a + 0x40) = one;
            a[6]++;
        }
        break;
    case 1:
        if ((s16)func_80119D58(a, 0) != 0) {
            if (*(s16 *)(a + 0x40) != 0) {
                a[6]++;
            } else {
                a[5] = 2;
                a[6] = 0;
            }
        }
        break;
    case 2:
        if (a[0x2B] == one && g_SceneState_u8Array[2] == one && (g_SceneState_u8Array[3] == 0x83 || g_SceneState_u8Array[3] == 0x84) && (s16)func_80119DEC(a) != 0) {
            a[0] = 2;
            a[5] = one;
            a[6] = 0;
            a[0x5E] = 2;
        }
        break;
    case 3:
        if ((s16)func_80119D58(a, 1) != 0) {
            if (*(s16 *)(a + 0x40) != 0) {
                a[5] = 3;
            } else {
                a[0] = one;
                (*(u8 **)(a + 0x14))[0x2B] = 0;
            }
            a[6] = 0;
        }
        break;
    }
}

extern u8 D_80129E00[];
extern u8 D_80129E0C[];
s32 func_80119E68();
void func_80119510(u8 *a)
{
    u8 *cam = g_CameraState_u8Array;
    u8 *e;

    switch (a[6]) {
    case 0:
        S(a, 0x60) = 0x48;
        func_80119E68(a, 2);
        S(a, 0x42) = 6;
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
            if (--S(a, 0x42) == 0) {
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
s32 func_80119694(u8 *a, s16 x, s16 z)
{
    u8 *p = g_SpawnedPickup_u8Ptr;
    s16 dx;
    s16 dz;
    s32 ang;

    switch (a[6]) {
    case 0:
        S(a, 0x44) = 0;
        dx = x - U(p, 0x2E);
        dz = z - U(p, 0x36);
        S(a, 0x42) = SquareRoot0(dx * dx + dz * dz);
        ang = -ratan2(dz, dx) & 0xFFF;
        S(a, 0x48) = rcos(ang) >> 4;
        S(a, 0x4C) = -rsin(ang) >> 4;
        a[6]++;
        break;
    case 1:
        S(a, 0x44) += 0x80;
        if (S(a, 0x44) >= 0x800) {
            S(a, 0x44) = 0x800;
            a[6]++;
        }
    case 2:
        if (!(g_FrameCounter & 7)) {
            f_PlaySoundEffect(0x84, 0, 0);
        }
        L(p, 0x2C) += S(a, 0x44) * S(a, 0x48);
        L(p, 0x34) += S(a, 0x44) * S(a, 0x4C);
        S(a, 0x42) -= S(a, 0x44) >> 8;
        if (S(a, 0x42) <= 0) {
            S(p, 0x2E) = x;
            S(p, 0x36) = z;
            S(a, 0x44) = 0;
            a[6] = 0;
            return 1;
        }
        return 0;
    }
    return 0;
}

void func_80119990(void *arg0);
void func_801199EC(u8 *a);
void func_80119ADC(u8 *a);
void func_80119BAC(u8 *a);
void func_80119C7C(u8 *a);
void func_80119880(u8 *a) {
    switch (a[4]) {
    case 0:
        func_80118880(a);
        break;
    case 1:
        a[1] = 1;
        f_QueueClass4ActorForRender(a);
        switch (a[3]) {
        case 0:
            func_80119990(a);
            break;
        case 1:
            func_801199EC(a);
            break;
        case 2:
            func_80119ADC(a);
            break;
        case 3:
            func_80119BAC(a);
            break;
        case 4:
            func_80119C7C(a);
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

extern u8 g_EventRemoveAllTheCappers;
void func_80119990(void *arg0) {
    u8 temp_v1;

    temp_v1 = M2C_FIELD(arg0, u8 *, 5);
    switch (temp_v1) {                              /* irregular */
    case 0:
        if (g_EventRemoveAllTheCappers == 0xFF) {
            M2C_FIELD(arg0, u8 *, 5) = 1U;
            return;
        }
        return;
    case 1:
        f_AdvanceActorSkeletalAnimation();
        break;
    }
}

void func_80123470();
void func_801199EC(u8 *a) {
    u8 *e;

    switch (a[5]) {
    case 0:
        if (g_EventRemoveAllTheCappers == 0xFF) {
            a[5] = 1;
            M2C_FIELD(a, s16 *, 0x40) = 0;
            M2C_FIELD(a, s16 *, 0x42) = 0x1E;
        }
        break;
    case 1:
        M2C_FIELD(a, s16 *, 0x40) = (M2C_FIELD(a, u16 *, 0x40) + 1) & 7;
        func_801255C0(0x20);
        if (--M2C_FIELD(a, s16 *, 0x42) == 0) {
            e = f_AllocateActor(a, 0, 2, 0x20);
            if (e != NULL) {
                e[3] = 2;
                e[0] = 1;
                M2C_FIELD(e, void **, 0x1C) = func_80123470;
                e[0x28] |= 0x80;
            }
            M2C_FIELD(a, s16 *, 0x42) = (u8)rand() + 0x1E;
        }
        break;
    }
}

void func_80119ADC(u8 *a) {
    switch (a[5]) {
    case 0:
        func_8011A10C(a);
        break;
    case 1:
        if ((s16)func_80119F78(a)) {
            if (M2C_FIELD(a, s16 *, 0x40) != 0) {
                a[5] = 2;
                a[6] = 0;
            } else {
                a[5] = 0;
                D_800BF9FE = 0;
            }
        }
        break;
    case 2:
        func_80118B50((s32)a);
        break;
    case 3:
        func_80118C54(a);
        break;
    }
    a[0x2B] = 0;
}

void func_80119BAC(u8 *a) {
    switch (a[5]) {
    case 0:
        func_8011903C(a);
        break;
    case 1:
        if ((s16)func_80119F78(a)) {
            if (M2C_FIELD(a, s16 *, 0x40) != 0) {
                a[5] = 2;
                a[6] = 0;
            } else {
                a[5] = 0;
                a[6] = 3;
            }
        }
        break;
    case 2:
        func_8011A1F0(a);
        break;
    case 3:
        func_801191B0(a);
        break;
    }
    a[0x2B] = 0;
}

void func_80119C7C(u8 *a) {
    switch (a[5]) {
    case 0:
        func_80119390(a);
        break;
    case 1:
        if ((s16)func_80119F78(a)) {
            if (M2C_FIELD(a, s16 *, 0x40) != 0) {
                a[5] = 2;
                a[6] = 0;
            } else {
                a[0] = 1;
                a[5] = 0;
                a[6] = 2;
                M2C_FIELD(a, s16 *, 0x40) = 1;
            }
        }
        break;
    case 2:
        func_8011A348(a);
        break;
    case 3:
        func_80119510(a);
        break;
    }
    a[0x2B] = 0;
}

#define P(a, o) M2C_FIELD(a, u8 **, o)
s32 func_80119D58(u8 *a, s32 b) {
    if (b == 0) {
        M2C_FIELD(P(a, 0xC4), s16 *, 8) += 0x80;
        if (M2C_FIELD(P(a, 0xC4), s16 *, 8) >= 0x400) {
            M2C_FIELD(P(a, 0xC4), s16 *, 8) = 0x400;
            a[0x47] = 1;
            return 1;
        }
    } else {
        M2C_FIELD(P(a, 0xC4), s16 *, 8) -= 0x80;
        if (M2C_FIELD(P(a, 0xC4), s16 *, 8) <= 0) {
            M2C_FIELD(P(a, 0xC4), s16 *, 8) = 0;
            a[0x47] = 0;
            return 1;
        }
    }
    return 0;
}

extern u8 D_80129E18[];
s32 func_80119DEC(u8 *a) {
    u8 *g = g_SceneState_u8Array;
    u8 *p;

    p = f_SpawnAreaLinkedItemPickupActor(a, g[3]);
    M2C_FIELD(g, u8 **, 0x3C) = p;
    if (p != NULL) {
        p[0x5E] = 0;
        f_InitializeActorScript(a, D_80139F38, D_80129E18);
        a[0x70] = 1;
        f_BeginScriptedInteractionAudio(1, 1);
        return 1;
    }
    return 0;
}

#define FU16(p, o) M2C_FIELD(p, u16 *, o)
#define FP(p, o) M2C_FIELD(p, u8 **, o)
u8 *func_8011C94C(s32 arg0, s8 arg1);
s32 func_80119E68(u8 *a, s32 k, u8 *e) {
    u8 *t = g_SpawnedPickup_u8Ptr;
    u8 *g;

    switch (k) {
    case 0:
        e = func_8011C94C(a, 0);
        break;
    case 1:
        e = f_SpawnLinkedRewardPickupActor(a, F16(a, 0x60));
        break;
    case 2:
        e = f_SpawnAreaLinkedItemPickupActor(a, F16(a, 0x60));
        break;
    }
    if (e != NULL) {
        g = g_SceneState_u8Array;
        F16(a, 0x40) = 0;
        FP(g, 0x3C)[4] = 2;
        FP(g, 0x3C) = e;
        F16(e, 0x2E) = FU16(t, 0x2E);
        F16(e, 0x32) = FU16(t, 0x32);
        F16(e, 0x36) = FU16(t, 0x36);
        if (k != 0) {
            e[5] = 1;
            F16(e, 0x60) = 0;
            e[0x5F] |= 1;
        }
        return 1;
    }
    return 0;
}

extern void *D_80129FB8[];
s32 func_80119F78(u8 *a) {
    f_RunActorScriptInterpreter(a);
    if (a[0x71] != 0xFF) {
        return 0;
    }
    switch (a[6]) {
    case 0:
        f_LoadActorScript(a, D_80129FB8[a[0x5E]]);
        a[0x70] = 1;
        a[6]++;
        break;
    case 1:
        return 1;
    }
    return 0;
}

/* Script-table predicate returning the accepted response code for class-2 items 0x81 or 0x82: Low-Purity
 * Lightmite and Low-Purity Hardonium. */
s32 f_ClassifyLowPurityOreInteractionItem(u8 *a) {
    if (a[3] == 2 && M2C_FIELD(a, s16 *, 0x62) == 0) {
        if ((u16)(M2C_FIELD(a, u16 *, 0x60) - 0x81) < 2) {
            return 3;
        }
        return 2;
    }
    return 2;
}

extern u8 D_800BF9EB;
/* Script-table predicate returning the accepted response code for class-2 item 0x4A, Clay. */
s32 f_ClassifyClayInteractionItem(u8 *a) {
    if (a[3] == 2 && M2C_FIELD(a, s16 *, 0x62) == 0) {
        if (M2C_FIELD(a, s16 *, 0x60) == 0x4A) {
            return 3;
        }
        return 2;
    }
    return 2;
}

/* Script-table predicate returning the accepted response code for class-2 item 0x93, Miner's Ring. */
s32 f_ClassifyMinersRingInteractionItem(u8 *a) {
    if (a[3] == 2 && M2C_FIELD(a, s16 *, 0x62) == 0) {
        if (M2C_FIELD(a, s16 *, 0x60) == 0x93) {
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
    if (M2C_FIELD(a, s16 *, 0x60) == 0x7B) {
        return 3;
    }
    return 2;
}

void func_8011A10C(u8 *a) {
    u8 *g = (u8 *)&g_GameState;
    u8 *t;

    if (g[0x18E] == 1) {
        a[5] = 2;
        a[6] = 0;
        *(s16 *)(a + 0x40) = 1;
        return;
    }
    if (a[0x2B] == 1) {
        t = g_SceneState_u8Array;
        if (t[2] == 1 && (t[3] == 0x7F || t[3] == 0x80 || t[3] == 0x92) && (s16)func_80119DEC(a) != 0) {
            s32 k = t[3];
            *(s16 *)(a + 0x62) = 0;
            *(s16 *)(a + 0x40) = 1;
            *(s16 *)(a + 0x60) = k;
            g[0x18E] = 0x81;
            a[5] = 1;
            a[6] = 0;
            a[0x5E] = 0;
        }
    }
}

void func_8011A1F0(u8 *a) {
    if (M2C_FIELD(a, s16 *, 0x40) != 0) {
        if ((s16)func_80119694(a, M2C_FIELD(a, s16 *, 0x2E), M2C_FIELD(a, s16 *, 0x36)) != 0) {
            a[5] = 0;
            a[6] = 3;
        }
    } else if ((s16)func_80119694(a, M2C_FIELD(a, s16 *, 0x2E), (s16)(M2C_FIELD(a, s16 *, 0x36) - 0x1C2)) != 0) {
        a[5] = 1;
        a[6] = 0;
        a[0x5E] = 5;
    }
}

extern u8 g_ItemInUse_u8;
s32 func_8011A280(u8 *a) {
    switch (g_ItemInUse_u8) {
    case 0x85:
        M2C_FIELD(a, s16 *, 0x60) = 0x49;
        break;
    case 0x79:
    case 0x7A:
        if (g_EventTheFuelThatBurnsWell == 0xFF) {
            M2C_FIELD(a, s16 *, 0x60) = 0x7B;
        } else {
            M2C_FIELD(a, s16 *, 0x60) = 0x7A;
        }
        break;
    case 0x81:
        if (g_EventTheFuelThatBurnsWell == 0xFF) {
            M2C_FIELD(a, s16 *, 0x60) = 0x83;
        } else {
            M2C_FIELD(a, s16 *, 0x60) = g_ItemInUse_u8;
        }
        break;
    case 0x82:
        if (g_EventTheFuelThatBurnsWell == 0xFF) {
            M2C_FIELD(a, s16 *, 0x60) = 0x84;
        } else {
            M2C_FIELD(a, s16 *, 0x60) = g_ItemInUse_u8;
        }
        break;
    default:
        return 0;
    }
    return 1;
}

void func_8011A348(u8 *a) {
    GameState *g;

    if (M2C_FIELD(a, s16 *, 0x40) != 0) {
        if ((s16)func_80119694(a, M2C_FIELD(a, s16 *, 0x2E), M2C_FIELD(a, s16 *, 0x36)) != 0) {
            g = &g_GameState;
            if (g->pad1[0x19A] == 0) {
                g->pad1[0x19A]++;
                a[5] = 1;
                M2C_FIELD(a, s16 *, 0x40) = 0;
                a[6] = 0;
                a[0x5E] = 5;
            } else {
                a[5] = 0;
                a[6] = 3;
            }
        }
    } else if ((s16)func_80119694(a, M2C_FIELD(a, s16 *, 0x2E), (s16)(M2C_FIELD(a, s16 *, 0x36) - 0x1C2)) != 0) {
        g_GameState.pad1[0x19A]++;
        a[5] = 0;
        a[6] = 3;
    }
}

#define H(p, o) (*(s16 *)((u8 *)(p) + (o)))
#define U_d0c0(p, o) (*(u16 *)((u8 *)(p) + (o)))
extern u16 D_8012A158[];
extern u8 D_800BFA04;
static inline void cam_inl(u8 *a) {
    HalfPair v[3];

    f_SetCameraFocusPosition(a + 0x2C);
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
            if (a[0x2B] != 0) {
                if (D_800BFA04 == 1) {
                    H(a, 0x60) = -0xE0;
                    H(a, 0x62) = 0xC0;
                    H(a, 0x40) = 0x32;
                } else {
                    f_SetCameraMode(8);
                    cam_inl(a);
                    H(a, 0x60) = -0x118;
                    H(a, 0x62) = 0xE0;
                    H(a, 0x40) = 0x28;
                }
                a[0] = 2;
                a[0x2B] = 0;
                a[5]++;
                f_PlaySoundEffect(0x89, 0, 0);
            }
            break;
        case 1:
            U_d0c0(a, 0x58) += U_d0c0(a, 0x4C);
            x = U_d0c0(a, 0x54) + U_d0c0(a, 0x48);
            U_d0c0(a, 0x54) = x;
            if (__builtin_abs(x) >= 0x60) {
                H(a, 0x48) *= -1;
            }
            if (H(a, 0x58) <= H(a, 0x60) || H(a, 0x58) >= H(a, 0x62)) {
                H(a, 0x4C) *= -1;
            }
            U_d0c0(a, 0x40)--;
            g = (u8 *)&g_GameState;
            if (g[0x194] == 2) {
                cam_inl(a);
            }
            if (H(a, 0x40) <= 0) {
                if (g[0x194] == 1) {
                    a[0] = g[0x194];
                    U_d0c0(a, 0x54) = 0;
                    U_d0c0(a, 0x58) = 0;
                    f_EndScriptedInteractionAudio();
                    a[5] = 0;
                } else {
                    H(a, 0x4C) = H(a, 0x4C) * 2;
                    a[5]++;
                }
                g_GameState.pad1[0x193]++;
            }
            break;
        case 2:
            U_d0c0(a, 0x58) += U_d0c0(a, 0x4C);
            x = U_d0c0(a, 0x54) + U_d0c0(a, 0x48);
            U_d0c0(a, 0x54) = x;
            if (__builtin_abs(x) >= 0x60) {
                H(a, 0x48) *= -1;
            }
            if (H(a, 0x58) >= 0xE0) {
                H(a, 0x4C) *= -1;
            }
            if (H(a, 0x58) < -0x117) {
                a[5]++;
            }
            cam_inl(a);
            break;
        case 3:
            U_d0c0(a, 0x58) += U_d0c0(a, 0x4C);
            *(s32 *)(a + 0x30) += 0xFFFDA000;
            if (__builtin_abs(H(a, 0x54)) >= 0x80) {
                H(a, 0x48) *= -1;
            }
            if (H(a, 0x58) < -0x3FF) {
                a[5]++;
            }
            cam_inl(a);
            break;
        case 4:
            U_d0c0(a, 0x58) += U_d0c0(a, 0x4C);
            *(s32 *)(a + 0x2C) += 0xFFF60000;
            if (H(a, 0x58) < -0x7FF) {
                a[5]++;
            }
            cam_inl(a);
            break;
        case 5:
            U_d0c0(a, 0x32) += 0x10;
            if (f_TestActorGroundContactAtCurrentPosition(a) != 0) {
                f_SpawnEffectTemplateInstances(*(s32 *)(*(u8 **)(a + 0xC0) + 0x40), a + 0x2C, 0x980, 0x15);
                f_PlaySoundEffect(0xC, 0, 0);
                f_StartControllerVibration(0, 0x81, 0, 4);
                f_PlaySoundEffect(0x8B, 0, 0);
                f_PlaySoundEffect(0x74, 0, 0);
                g_GameState.pad1[0x193]++;
                a[8] = 0;
                U_d0c0(a, 0x40) = 5;
                a[5]++;
            }
            cam_inl(a);
            break;
        case 6:
            if (--H(a, 0x40) <= 0) {
                a[4] = 3;
                f_StartEvent(0x49);
            }
            cam_inl(a);
            break;
        }
        f_UpdateActorUnscaledModelTransforms(a);
    }
}

/* func_8011AB34, inlined */
static inline void inl_8011AB34(u8 *a) {
    if (f_InitializeSinglePartActorModel(a, 0xC, 0x34) == 0) {
        a[0xD] |= 4;
        M2C_FIELD(a, u8 **, 0xC0)[0x3F] = 0xEC;
        a[0] = 1;
        M2C_FIELD(a, s16 *, 0x80) = 0x64;
        M2C_FIELD(a, s16 *, 0x82) = 0xC8;
        M2C_FIELD(a, s16 *, 0x84) = 0x3C;
        M2C_FIELD(a, s16 *, 0x86) = 0x78;
        M2C_FIELD(a, s16 *, 0x48) = 0x18;
        M2C_FIELD(a, s16 *, 0x54) = 0;
        M2C_FIELD(a, s16 *, 0x56) = 0;
        M2C_FIELD(a, s16 *, 0x58) = 0;
        a[0x2B] = 0;
        M2C_FIELD(a, s16 *, 0x4C) = 0x20;
    }
}
/* Initializes and updates the Coal-Mining Town clay-pot/spatula quest props, dispatching active modes into
 * the Let's Make a Pot sequence and rendering the passive variants. */
void f_UpdateClayPotAndSpatulaPropActor(u8 *a) {
    switch (a[4]) {
    case 0:
        a[4] = 1;
        switch (a[3]) {
        case 0:
        case 3:
            inl_8011AB34(a);
            break;
        case 1:
        case 2:
            if (f_InitializeSinglePartActorModel(a, 0xC, 0x33) == 0) {
                a[0] = 2;
                M2C_FIELD(a, s16 *, 0x54) = 0;
                M2C_FIELD(a, s16 *, 0x56) = 0;
                M2C_FIELD(a, s16 *, 0x58) = 0;
            }
            break;
        }
        break;
    case 1:
        switch (a[3]) {
        case 3:
            if (g_InsideWeaponlessInterior == 0) {
                a[4] = 3;
                break;
            }
        case 0:
            f_UpdateLetsMakeAPotSequence(a);
            break;
        case 1:
            if (g_InsideWeaponlessInterior == 0) {
                a[4] = 3;
                break;
            }
        case 2:
            a[1] = 1;
            f_QueueClass4ActorForRender(a);
            f_UpdateActorUnscaledModelTransforms(a);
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

void f_UpdateClayPotAndSpatulaPropActor();
s32 func_8011AAC0(u8 *a) {
    u8 t;
    u8 *p = f_AllocateActor(0, 129, 4, 36);

    if (p == NULL) {
        return 0;
    }
    M2C_FIELD(p, s16 *, 0x2E) = 3540;
    M2C_FIELD(p, s16 *, 0x32) = -2090;
    M2C_FIELD(p, s16 *, 0x36) = 6050;
    t = a[0x5E];
    M2C_FIELD(p, void **, 0x1C) = f_UpdateClayPotAndSpatulaPropActor;
    p[0x3] = t;
    return 1;
}

void func_8011AB34(u8 *a) {
    if (f_InitializeSinglePartActorModel(a, 0xC, 0x34) == 0) {
        a[0xD] |= 4;
        M2C_FIELD(a, u8 **, 0xC0)[0x3F] = 0xEC;
        a[0] = 1;
        M2C_FIELD(a, s16 *, 0x80) = 0x64;
        M2C_FIELD(a, s16 *, 0x82) = 0xC8;
        M2C_FIELD(a, s16 *, 0x84) = 0x3C;
        M2C_FIELD(a, s16 *, 0x86) = 0x78;
        M2C_FIELD(a, s16 *, 0x48) = 0x18;
        M2C_FIELD(a, s16 *, 0x54) = 0;
        M2C_FIELD(a, s16 *, 0x56) = 0;
        M2C_FIELD(a, s16 *, 0x58) = 0;
        a[0x2B] = 0;
        M2C_FIELD(a, s16 *, 0x4C) = 0x20;
    }
}

void func_8011ABC8(u8 *a) {
    if (f_InitializeSinglePartActorModel(a, 0xC, 0x33) == 0) {
        a[0] = 2;
        M2C_FIELD(a, s16 *, 0x54) = 0;
        M2C_FIELD(a, s16 *, 0x56) = 0;
        M2C_FIELD(a, s16 *, 0x58) = 0;
    }
}

void func_8011AC0C(void *arg0) {
    M2C_FIELD(arg0, s8 *, 1) = 1;
    f_QueueClass4ActorForRender();
    f_UpdateActorUnscaledModelTransforms(arg0);
}

typedef struct { u8 pad[0xC0]; u8 *parts[1]; } PartsOwner8011AC40;
#define AC40_I16(o) (*(s16 *)(a->pad + (o)))
#define AC40_W16(o) (*(u16 *)(a->pad + (o)))
#define AC40_S32(o) (*(s32 *)(a->pad + (o)))
void func_8011AC40(PartsOwner8011AC40 *a) {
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
void func_8011AEF0(PartsOwner8011AEF0 *a) {
    u8 *g = g_Tomba;
    Tbl8011AEF0 tbl;
    s32 d;
    s32 i;

    switch (a->pad[6]) {
    case 0:
        if (a->pad[0x70] == 0xFF) {
            f_SetTombaAnimation(g, 0x19, 4);
            g[5] = 0x21;
            g[6] = 0;
            EF0_I16(0x4A) = -0x3200;
            EF0_I16(0x50) = 0x380;
            a->pad[6]++;
        }
        f_RunActorScriptInterpreter(a);
        break;
    case 1: {
        s32 k;
        *(u16 *)(g + 0x2E) += 0xC;
        if (*(s16 *)(g + 0x2E) >= 0x2BF2) {
            *(s16 *)(g + 0x2E) = 0x2BF2;
        }
        EF0_W16(0x4A) += EF0_W16(0x50);
        *(s32 *)(g + 0x30) += EF0_I16(0x4A) << 8;
        do {
            k = -0xD52;
        } while (0);
        if (EF0_I16(0x4A) >= 0 && *(s16 *)(g + 0x32) >= k - *(s16 *)(g + 0x84)) {
            tbl = D_801096DC;
            f_PlaySoundEffect(3, 0, 0);
            *(s16 *)(g + 0x2E) = 0x2BF2;
            *(u16 *)(g + 0x32) = k - *(u16 *)(g + 0x84);
            f_SetTombaAnimation(g, tbl.v[rand() & 3], 8);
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
        *(u16 *)(g + 0x2E) = EF0_W16(0x2E);
        break;
    }
}

void func_8011B1FC(u8 *a)
{
    u8 *t = g_Tomba;
    s32 i;
    s32 d;
    u8 *q;

    switch (a[6]) {
    case 0:
        t[0] = 2;
        *(s16 *)(t + 0x2E) = 0x38A4;
        *(s16 *)(t + 0x36) = 0x2D82;
        *(s16 *)(t + 0x56) = 0x800;
        t[5] = 0x21;
        t[6] = 0;
        *(s16 *)(t + 0x32) = -0xD52 - *(s16 *)(t + 0x84);
        I16(0x40) = 0;
        I16(0x48) = 0;
        I16(0x4E) = 0xC0;
        a[6]++;
        break;
    case 1:
        W16(0x48) += W16(0x4E);
        if (I16(0x48) >= 0x4000) {
            I16(0x48) = 0x4000;
        }
        d = I16(0x48) >> 6;
        if (d < 0x100) {
            d = 0x100;
        }
        for (i = 1; i < a[8]; i++) {
            *(u16 *)(*(u8 **)(a + i * 4 + 0xC0) + 0xC) -= d;
        }
        q = *(u8 **)(a + 0xC4);
        if (*(s16 *)(q + 0xC) < -0xFFF) {
            *(s16 *)(q + 0xC) = *(u16 *)(q + 0xC) & 0xFFF;
            f_PlaySoundEffect(0x89, 0, 0);
        }
        *(s32 *)(a + 0x2C) -= I16(0x48) << 8;
        if (I16(0x2E) <= 0x2C00) {
            f_SetTombaAnimation(t, 0x19, 4);
            I16(0x48) = -0x3800;
            I16(0x4E) = 0x380;
            f_PlaySoundEffect(0x32, -6, 0x37);
            *(s32 *)(a + 0x2C) = 0x2C000000;
            I16(0x4A) = -0x2800;
            I16(0x50) = 0x380;
            a[6]++;
        }
        *(s16 *)(t + 0x2E) = I16(0x2E);
        break;
    case 2:
        I16(0x58) = (W16(0x32) + 0xD3E) * 2;
    case 3:
        for (i = 1; i < a[8]; i++) {
            *(u16 *)(*(u8 **)(a + i * 4 + 0xC0) + 0xC) += I16(0x48) >> 2;
        }
    case 4:
        W16(0x4A) += W16(0x50);
        *(s32 *)(a + 0x30) += I16(0x4A) << 8;
        if (*(s32 *)(a + 0x30) >= (s32)0xF2C20000) {
            f_PlaySoundEffect(0x2F, -0xE, 0);
            I16(0x58) = 0;
            *(s32 *)(a + 0x30) = 0xF2C20000;
            I16(0x4A) = -0x2800;
            I16(0x50) = (-(a[6] << 2) + (a[6] << 5)) << 7;
            a[6]++;
        }
    case 5:
        i = 0;
        *(u16 *)(t + 0x2E) -= 0x10;
        if (*(s16 *)(t + 0x2E) < 0x29FF) {
            *(s16 *)(t + 0x2E) = 0x29FE;
            i = 1;
        }
        W16(0x48) += W16(0x4E);
        if (I16(0x48) >= 0x3000) {
            I16(0x48) = 0x3000;
        }
        *(s32 *)(t + 0x30) += I16(0x48) << 8;
        if (*(s16 *)(t + 0x32) >= -0xC80 - *(s16 *)(t + 0x84)) {
            i++;
        }
        if (a[6] == 5 && i == 2) {
            f_PlaySoundEffect(3, 0, 0);
            f_SetTombaAnimation(t, 2, 4);
            *(s16 *)(t + 0x2E) = 0x29FE;
            *(s16 *)(t + 0x32) = -0xC80 - *(s16 *)(t + 0x84);
            a[0x2B] = 0;
            t[0] = 3;
            g_AreaSection = 0;
            g_ScriptedInteractionMode = 0;
            a[5] = 0;
        }
        break;
    }
}

typedef struct { s16 a, b, c, d, e; } PartInit10;
extern PartInit10 D_8012A160[];
extern u8 D_8012A194[];
void func_8011B5C4(u8 *a)
{
    s32 i;
    PartInit10 *t;
    s16 *p;
    s32 rs_k16 = 5;

    switch (a[4]) {
    case 0:
        a[8] = rs_k16;
        if (g_FreeModelPartCount < 5) {
            a[4] = 3;
            break;
        }
        a[9] = 5;
        a[0xD] = 0;
        a[0xB] = 0;
        a[4]++;
        for (i = 0; i < a[8]; i++) {
            p = f_AllocateActorModelPart();
            *(s16 **)(a + i * 4 + 0xC0) = p;
            p[3] = D_8012A160[i].a;
            p[0] = D_8012A160[i].b;
            p[1] = D_8012A160[i].c;
            p[2] = D_8012A160[i].d;
            p[4] = 0;
            p[5] = 0;
            p[6] = 0;
            f_SetActorPartModel(p, 0xC, D_8012A160[i].e);
        }
        a[0] = 1;
        M2C_FIELD(a, s16 *, 0x80) = 0x12C;
        M2C_FIELD(a, s16 *, 0x82) = 0x258;
        M2C_FIELD(a, s16 *, 0x84) = 0xB4;
        M2C_FIELD(a, s16 *, 0x86) = 0x168;
        M2C_FIELD(a, s16 *, 0x58) = 0;
        M2C_FIELD(a, s16 *, 0x56) = 0;
        M2C_FIELD(a, s16 *, 0x54) = 0;
        switch (a[3]) {
        case 0:
            M2C_FIELD(a, s16 *, 0x2E) = 0x38A4;
            M2C_FIELD(a, s16 *, 0x32) = -0xD3E;
            M2C_FIELD(a, s16 *, 0x36) = 0x2D82;
            break;
        case 1:
            if (g_AreaSection == 8) {
                M2C_FIELD(a, s16 *, 0x2E) = 0x38A4;
                a[5] = 2;
            } else {
                M2C_FIELD(a, s16 *, 0x2E) = 0x2C00;
            }
            M2C_FIELD(a, s16 *, 0x32) = -0xD3E;
            M2C_FIELD(a, s16 *, 0x36) = 0x2D82;
            break;
        }
        break;
    case 1:
        switch (a[3]) {
        case 0:
            func_8011AC40(a);
            break;
        case 1:
            switch (a[5]) {
            case 0:
                if (f_TestAndQueueActorForRender(a) != 0 && a[0x2B] != 0) {
                    a[0x2B] = 0;
                    g_Tomba[0] = 2;
                    f_InitializeActorScript(a, 0, D_8012A194);
                    a[0x70] = 2;
                    a[6] = 0;
                    a[5]++;
                }
                break;
            case 1:
                a[1] = 1;
                f_QueueClass4ActorForRender(a);
                func_8011AEF0(a);
                break;
            case 2:
                a[1] = 1;
                f_QueueClass4ActorForRender(a);
                func_8011B1FC(a);
                break;
            }
            break;
        }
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

void func_8011B5C4();
void func_8011B8AC(s32 arg0, s8 arg1) {
    void *temp_v0;

    temp_v0 = f_AllocateActorRecordByType(3, 4, 0);
    M2C_FIELD(temp_v0, s8 *, 2) = 0x25;
    M2C_FIELD(temp_v0, s8 *, 3) = arg1;
    M2C_FIELD(temp_v0, M2C_UNK **, 0x1C) = (M2C_UNK *)func_8011B5C4;
    M2C_FIELD(temp_v0, s32 *, 0x10) = arg0;
}

extern u8 D_800A3CD0[];
extern u8 D_8012A1C8[];
static inline void inl_init(u8 *a)
{
    if (f_InitializeSinglePartActorModel(a, 0xC, 0x3A) == 0) {
        M2C_FIELD(a, s16 *, 0x80) = 0x3C;
        M2C_FIELD(a, s16 *, 0x82) = 0x78;
        M2C_FIELD(a, s16 *, 0x84) = 0x64;
        a[0] = 1;
        M2C_FIELD(a, s16 *, 0x86) = 0xC8;
        a[0x2B] = 0;
        M2C_FIELD(a, s16 *, 0x58) = 0;
        M2C_FIELD(a, s16 *, 0x56) = 0;
        M2C_FIELD(a, s16 *, 0x54) = 0;
        a[4]++;
        f_UpdateActorUnscaledModelTransforms(a);
    }
}
static inline void inl_talk(u8 *a)
{
    u8 *b = a;
    a[1] = 1;
    f_QueueClass4ActorForRender(a);
    if (a[0x70] == 0xFF) {
        if (a[6] == 0) {
            f_LoadActorScript(a, D_8012A1C8);
            a[0x70] = 2;
            a[6]++;
        } else {
            a[0x2B] = 0;
            a[5] = 0;
        }
    }
    f_RunActorScriptInterpreter(b);
}
void func_8011B904(u8 *a)
{
    switch (a[4]) {
    case 0:
        inl_init(a);
        break;
    case 1:
        if (D_800BFA03 >= 3) {
            a[4] = 3;
            break;
        }
        switch (a[5]) {
        case 0:
            if (f_TestAndQueueActorForRender(a) != 0 && a[0x2B] != 0) {
                f_InitializeActorScript(a, 0, D_800A3CD0);
                a[0x70] = 2;
                a[6] = 0;
                a[5]++;
            }
            break;
        case 1:
            inl_talk(a);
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
        if (--M2C_FIELD(a, s16 *, 0x40) > 0) {
            break;
        }
        M2C_FIELD(a, s16 *, 0x4A) = -0x1200;
        M2C_FIELD(a, s16 *, 0x52) = 0x100 - (rand() & 0x1FF);
        M2C_FIELD(a, s16 *, 0x58) = rand() & 0xFF;
        a[5]++;
        break;
    case 1:
        M2C_FIELD(a, s16 *, 0x4A) += 0x380;
        M2C_FIELD(a, s16 *, 0x56) += M2C_FIELD(a, s16 *, 0x52);
        t = &D_8012A208_s16Array[a[3] * 3];
        lim = t[1];
        M2C_FIELD(a, s32 *, 0x30) += M2C_FIELD(a, s16 *, 0x4A) << 8;
        if (M2C_FIELD(a, s32 *, 0x30) >= lim << 16) {
            M2C_FIELD(a, s16 *, 0x32) = t[1];
            M2C_FIELD(a, s16 *, 0x58) = 0;
            M2C_FIELD(a, s16 *, 0x40) = rand() & 0x7F;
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
void f_UpdateGranLinkedActorByQuestProgress(u8 *a)
{
    u8 *p;
    u8 *h;

    switch (a[3]) {
    case 0:
        switch (D_800BF9FA) {
        case 1:
            f_UpdateGranLinkedActorBounceMotion(a);
            break;
        case 2:
            p = *(u8 **)(a + 0x10);
            S(a, 0x58) = 0;
            goto pos;
        case 3:
            a[4] = D_800BF9FA;
            break;
        }
        break;
    case 1:
        h = (u8 *)&g_GameState;
        switch (h[0x18A]) {
        case 3:
            f_UpdateGranLinkedActorBounceMotion(a);
            break;
        case 4:
            p = *(u8 **)(a + 0x10);
            S(a, 0x56) = 0xA00;
            S(a, 0x58) = 0;
        pos:
            S(a, 0x2E) = (L(*(u8 **)(p + 0xD0), 0x2C) + L(*(u8 **)(p + 0xDC), 0x2C)) / 2;
            S(a, 0x2E) += (rcos(S(p, 0x56)) << 6) >> 12;
            S(a, 0x36) = (L(*(u8 **)(p + 0xD0), 0x34) + L(*(u8 **)(p + 0xDC), 0x34)) / 2;
            S(a, 0x36) -= (rsin(S(p, 0x56)) << 6) >> 12;
            S(a, 0x32) = (L(*(u8 **)(p + 0xD0), 0x30) + L(*(u8 **)(p + 0xDC), 0x30)) / 2 + 0x60;
            break;
        case 5:
            switch (a[5]) {
            case 0:
                S(a, 0x2E) = 0x2788;
                S(a, 0x32) = -0x729;
                S(a, 0x36) = 0x216D;
                a[5]++;
                break;
            case 1:
                S(a, 0x58) += 0xA0;
                if (S(a, 0x58) >= 0x400) {
                    S(a, 0x58) = 0x400;
                    g_SpawnedPickup_u8Ptr = a;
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
void f_UpdateGranLinkedActorLifecycle(u8 *a) {
    s32 one = 1;
    u16 *p;
    u16 k;

    switch (a[4]) {
    case 0:
        if (f_InitializeSinglePartActorModel(a, 0xC, 0x37) == 0) {
            a[0] = one;
            *(s16 *)(a + 0x80) = 0x64;
            *(s16 *)(a + 0x82) = 0xC8;
            *(s16 *)(a + 0x86) = 0xC8;
            *(s16 *)(a + 0x84) = 0x64;
            a[0x2B] = 0;
            p = &D_8012A208[a[3] * 3];
            *(u16 *)(a + 0x2E) = *p++;
            *(u16 *)(a + 0x32) = *p++;
            k = *p;
            *(s16 *)(a + 0x58) = 0;
            *(s16 *)(a + 0x56) = 0;
            *(s16 *)(a + 0x54) = 0;
            *(s16 *)(a + 0x40) = 0;
            a[4]++;
            *(u16 *)(a + 0x36) = k;
        }
        break;
    case 1:
        if (g_InsideWeaponlessInterior == 0) {
            a[4] = 3;
            break;
        }
        f_UpdateGranLinkedActorByQuestProgress(a);
        if (f_TestAndQueueActorForRender(a)) {
            f_UpdateActorUnscaledModelTransforms(a);
        }
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void f_UpdateGranLinkedActorLifecycle();
/* Allocates a class 1/subclass 4 actor, sets callback 8011BE48, links it to Gran, and stores the requested
 * variant. Gran mode 1 spawns variant 0 and mode 2 spawns variant 1. */
u8 *f_SpawnGranLinkedActor(u8 *a, s32 b) {
    u8 *p = f_AllocateActorRecordByType(1, 4, 0);

    if (p != NULL) {
        M2C_FIELD(p, void **, 0x1C) = f_UpdateGranLinkedActorLifecycle;
        p[2] = 0x28;
        p[3] = b;
        M2C_FIELD(p, u8 **, 0x10) = a;
        p[0x28] |= 0x80;
        return p;
    }
    return NULL;
}

void func_8011BFF4(void *arg0, void *arg1, s16 arg2, s32 arg3) {
    M2C_FIELD(arg0, s16 *, 0x58) = 0;
    M2C_FIELD(arg0, u16 *, 0x2E) = (u16) ((s32) (M2C_FIELD(M2C_FIELD(arg1, void **, 0xD0), s32 *, 0x2C) + M2C_FIELD(M2C_FIELD(arg1, void **, 0xDC), s32 *, 0x2C)) / 2);
    M2C_FIELD(arg0, u16 *, 0x2E) = (u16) (M2C_FIELD(arg0, u16 *, 0x2E) + ((s32) (rcos(M2C_FIELD(arg1, s16 *, 0x56)) * arg2) >> 0xC));
    M2C_FIELD(arg0, u16 *, 0x36) = (u16) ((s32) (M2C_FIELD(M2C_FIELD(arg1, void **, 0xD0), s32 *, 0x34) + M2C_FIELD(M2C_FIELD(arg1, void **, 0xDC), s32 *, 0x34)) / 2);
    M2C_FIELD(arg0, u16 *, 0x36) = (u16) (M2C_FIELD(arg0, u16 *, 0x36) - ((s32) (rsin(M2C_FIELD(arg1, s16 *, 0x56)) * arg2) >> 0xC));
    M2C_FIELD(arg0, s16 *, 0x32) = (s16) (arg3 + ((s32) (M2C_FIELD(M2C_FIELD(arg1, void **, 0xD0), s32 *, 0x30) + M2C_FIELD(M2C_FIELD(arg1, void **, 0xDC), s32 *, 0x30)) / 2));
}

/* Lifecycle for item 0x79, Big Piece of Meat, in interior 3. Collection starts event API ID 0x4F, Cooking
 * with Tomba!, then grants the normal non-gem reward.\n\nEvent ownership atlas: starts 0x4F Cooking with
 * Tomba!. */
void f_UpdateBigPieceOfMeatPickup(u8 *a)
{
    u8 *g;

    switch (a[4]) {
    case 0:
        M2C_FIELD(a, s16 *, 0x5C) = 0;
        M2C_FIELD(a, void **, 0x3C) = g_FileTableEntry10;
        f_StartActorTimedFrameSequence(a, D_80139100, 5);
        a[0xB] = 0x10;
        M2C_FIELD(a, s16 *, 0x68) = 0x79;
        a[0] = 2;
        a[0xD] = 0;
        a[0x47] = 0;
        a[8] = 0;
        M2C_FIELD(a, s16 *, 0x5A) = 0;
        M2C_FIELD(a, s16 *, 0x80) = 0x32;
        M2C_FIELD(a, s16 *, 0x82) = 0x64;
        M2C_FIELD(a, s16 *, 0x84) = 0x32;
        M2C_FIELD(a, s16 *, 0x86) = 0x64;
        f_SetPickupWhiteTintEnabled(a, 0);
        a[4]++;
        break;
    case 1:
        switch (a[5]) {
        case 0:
            g = g_SceneState_u8Array;
            if (g[0xE] != 0 && g[0xF] == 3) {
                a[0] = 1;
                a[5]++;
            }
            break;
        case 1:
            if (g_InsideWeaponlessInterior == 0) {
                a[0] = 2;
                a[5] = 0;
                break;
            }
            f_UpdatePickupBlinkRenderFlag(a, 0);
            a[1] = 1;
            f_QueueClass4ActorForRender(a);
            break;
        }
        break;
    case 2:
        f_StartEvent(0x4F);
        f_GrantNonGemPickupReward(a);
        a[4]++;
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

#define S32(o) (*(s32 *)(a + (o)))
/* Runs Charles's movement and script sequence after Washed Mud Clumps and Freeing Charles reaches stage 3,
 * then advances GranProgress2 and retires the actor after its final script. */
void f_UpdateFreedCharlesSequence(u8 *a) {
    s32 dx;
    s32 dz;

    switch (a[5]) {
    case 0:
        switch (a[6]) {
        case 0:
            if (D_800BF9FE != 3) {
                break;
            }
            a[0xB] &= 0x3F;
            f_SetActorAnimationIfChanged(a, 0x14, 4);
            dx = 0x24B8 - I16(0x2E);
            dz = 0x2134 - I16(0x36);
            I16(0x4A) = -0x2800;
            I16(0x50) = 0x380;
            a[6]++;
            I16(0x48) = ((dx / 24) << 8) + dx % 24;
            I16(0x4C) = ((dz / 24) << 8) + dz % 24;
            break;
        case 1:
            if ((S32(0x2C) += I16(0x48) << 8) < 0x24B9) {
                I16(0x2E) = 0x24B8;
            }
            if ((S32(0x34) += I16(0x4C) << 8) < 0x2135) {
                I16(0x36) = 0x2134;
            }
        case 2:
            W16(0x4A) += W16(0x50);
            S32(0x30) += I16(0x4A) << 8;
            if (I16(0x32) >= -0x744) {
                a[0xB] = (a[0xB] & 0xC0) | 0x40;
                f_SetActorAnimationIfChanged(a, 0x58, 4);
                I16(0x32) = -0x744;
                I16(0x4A) = -0x2800;
                I16(0x50) = I16(0x50) * 3;
                a[6]++;
            }
            break;
        case 3:
            D_800BF9FA = 7;
            a[6] = 0;
            a[5]++;
            break;
        }
        break;
    case 1:
        if (D_800BF9FA == 10) {
            a[0x70] = 2;
            a[5]++;
        }
        break;
    case 2:
        if (a[0x70] == 0xFF) {
            a[4] = 3;
        }
        break;
    }
    f_RunActorScriptInterpreter(a);
    f_AdvanceActorAnimationAndStoreCompletion(a);
}

extern s32 g_FileTable[];
extern u8 D_801290E0[];
extern u8 D_80139240_u8Array[];
extern u8 D_8012A214[];
void f_InitializeStarvingCharlesState(u8 *a);
void f_UpdateStarvingCharlesInteraction(void *arg0);
/* Main Charles lifecycle shared by his freeing sequence and Starving Charles interaction modes, including
 * model setup, scripts, rendering, and cleanup. */
void f_UpdateCharlesActor(u8 *a)
{
    s32 v;
    s32 k;

    switch (a[4]) {
    case 0:
        if (a[5] == 0) {
            a[5]++;
            break;
        }
        a[5] = 0;
        if (f_InitializeMultiPartActorModel(a, 0xF, g_FileTable[0x4C / 4], D_801290E0) != 0) {
            break;
        }
        v = g_FileTable[0x38 / 4];
        k = a[3];
        a[0xB] = 0x40;
        a[0] = 9;
        M2C_FIELD(a, s16 *, 0x80) = 0xAA;
        M2C_FIELD(a, s16 *, 0x82) = 0x154;
        M2C_FIELD(a, s16 *, 0x84) = 0x80;
        M2C_FIELD(a, s16 *, 0x86) = 0xF0;
        a[0x2B] = 0;
        a[0x29] = 0;
        M2C_FIELD(a, s32 *, 0x3C) = v;
        switch (k) {
        case 0:
            M2C_FIELD(a, s16 *, 0x32) = -0x7A8;
            M2C_FIELD(a, s16 *, 0x56) = 0x600;
            f_InitializeActorScript(a, D_80139240_u8Array, D_8012A214);
            f_SetActorModelResources(a, -1, 0);
            f_SetActorAnimation(a, 0x58, 0);
            break;
        case 1:
            f_InitializeStarvingCharlesState(a);
            break;
        }
        a[0x7B] = 0x29;
        M2C_FIELD(a, s16 *, 0x58) = 0;
        M2C_FIELD(a, s16 *, 0x54) = 0;
        a[4]++;
        break;
    case 1:
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        switch (a[3]) {
        case 0:
            f_UpdateFreedCharlesSequence(a);
            break;
        case 1:
            f_UpdateStarvingCharlesInteraction(a);
            break;
        }
        f_UpdateActorScaledOffsetModelTransforms(a);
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

extern u8 D_800A3E58[];
extern u8 D_800BFAFD;
extern s16 g_Tomba_yaw;
extern u8 *D_8012A570;
/* Runs phase 2 of the Starving Charles interaction, selecting the missing or owned Baked Banana response,
 * facing Tomba toward Charles during the accepted branch, and retiring Charles after that script completes. */
void f_RunStarvingCharlesBakedBananaResponse(u8 *a) {
    if (a[0x71] == 0xFF) {
        switch (a[0x5E]) {
        case 0:
            if (D_800BFAFD != 0) {
                a[0] = 2;
                a[0x5E] = 2;
                f_LoadActorScript(a, D_8012A570);
            } else {
                a[0x5E] = 1;
                f_LoadActorScript(a, D_800A3E58);
            }
            a[0x70] = 1;
            break;
        case 1:
            a[5] = 0;
            break;
        case 2:
            a[4] = 3;
            break;
        }
    }
    if (a[0x5E] == 2) {
        s32 r = ratan2(g_TombaZ_s8Array - F16(a, 0x36), F16(a, 0x2E) - g_TombaX_s8Array);
        g_Tomba_yaw = r & 0xFFF;
    }
}

s32 func_8011C810(u8 *a) {
    u8 *g;
    u8 *p;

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
                    p[0x5E] = 1;
                } else {
                    p[0x5E] = 4;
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
u8 *func_8011C94C(s32 arg0, s8 arg1) {
    void *temp_v0;

    temp_v0 = f_AllocateActorRecordByType(3, 9, 0);
    M2C_FIELD(temp_v0, s8 *, 2) = 1;
    M2C_FIELD(temp_v0, s8 *, 3) = arg1;
    M2C_FIELD(temp_v0, M2C_UNK **, 0x1C) = (M2C_UNK *)f_UpdateCharlesActor;
    M2C_FIELD(temp_v0, u8 *, 0x28) = (u8) (M2C_FIELD(temp_v0, u8 *, 0x28) | 0x80);
    return temp_v0;
}

s32 func_8011C9A0(u8 *a) {
    func_801229D4(a, 0);
    D_800BF9EB = 0;
    return 1;
}

extern u8 D_8012A3C0[];
/* Initializes Charles's feeding interaction and selects its starting behavior from Starving Charles and Baked
 * Banana ownership state. */
void f_InitializeStarvingCharlesState(u8 *a) {
    GameState *g;

    f_SetActorPartModel(M2C_FIELD(a, u8 **, 0xD0), 0x13, 0x10);
    f_SetActorPartModel(M2C_FIELD(a, u8 **, 0xDC), 0x13, 0x11);
    f_InitializeActorScript(a, D_80139240_u8Array, D_8012A3C0);
    f_SetActorAnimation(a, 0x2D, 0);
    M2C_FIELD(a, s16 *, 0x56) = 0xA00;
    f_SnapActorToFloorByVerticalSweep(a);
    g = &g_GameState;
    if (g->pad1[0xAB] == 0) {
        a[0x5E] = 0;
    } else if (g->pad1[0x28C] == 0) {
        a[0x5E] = 1;
    } else {
        a[0x5E] = 2;
    }
}

/* Dispatches the four-phase Starving Charles item-use and response sequence while advancing Charles's script
 * and skeletal animation. */
void f_UpdateStarvingCharlesInteraction(void *arg0) {
    u8 temp_v1;

    f_RunActorScriptInterpreter();
    f_AdvanceActorAnimationAndStoreCompletion(arg0);
    temp_v1 = M2C_FIELD(arg0, u8 *, 5);
    switch (temp_v1) {                              /* irregular */
    case 0:
        f_BeginStarvingCharlesItemUse(arg0);
        return;
    case 1:
        f_AdvanceStarvingCharlesDialogue(arg0);
        return;
    case 2:
        f_RunStarvingCharlesBakedBananaResponse(arg0);
        return;
    case 3:
        f_GrantBananaAfterFeedingCharles(arg0);
        return;
    }
}

/* Starts Charles's item-use branch, spawns the last-used item as a linked pickup actor when requested, and
 * begins scripted interaction audio. */
void f_BeginStarvingCharlesItemUse(u8 *a) {
    s32 k = a[0x2B];
    u8 *g;
    u8 *p;

    switch (k) {
    case 2:
        g = g_SceneState_u8Array;
        if ((*(u32 *)g_SceneState_u8Array & 0xFFFF0000) != 0x85010000) {
            return;
        }
        p = f_SpawnAreaLinkedItemPickupActor(a, g[3]);
        M2C_FIELD(g, u8 **, 0x3C) = p;
        if (p != NULL) {
            p[0x5E] = 0;
        }
        a[6] = k;
    case 3:
        f_BeginScriptedInteractionAudio(1, 3);
        f_LoadActorScript(a, D_800A3CD0);
        a[0x70] = 1;
        a[5] = 1;
        break;
    }
}

extern u8 D_8012A508[];
extern u8 D_8012A538[];
extern u8 *D_8012A568[];
/* Selects Charles's next feeding-response script from Baked Banana ownership and the current interaction
 * behavior, then advances the feeding phase. */
void f_AdvanceStarvingCharlesDialogue(u8 *a) {
    s32 k;

    if (a[0x71] == 0xFF) {
        switch (k = a[6]) {
        case 0:
            if (D_800BFAFD != 0) {
                f_LoadActorScript(a, D_8012A508);
                a[6]++;
                break;
            }
        case 1:
            f_LoadActorScript(a, D_8012A568[a[0x5E]]);
            a[5] = 2;
            a[6] = 0;
            break;
        case 2:
            f_LoadActorScript(a, D_8012A538);
            a[5] = 3;
            a[6] = 0;
            a[0x5E] = k;
            break;
        }
        a[0x70] = 1;
    }
}

/* When Charles's response script completes, silently grants item 0x85, Banana, and returns the actor to its
 * idle interaction state. */
void f_GrantBananaAfterFeedingCharles(void *arg0) {
    if (M2C_FIELD(arg0, u8 *, 0x71) == 0xFF) {
        f_AddItemWithoutMessage(0x85, 1);
        M2C_FIELD(arg0, s8 *, 0x5E) = 1;
        M2C_FIELD(arg0, s8 *, 5) = 0;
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
    case 0:
        r = rand() & 0x7F;
        H(a, 0x40) = (rand() & 0x1F) + 0x10;
        if (r & 0x60) {
            a[6] = 3;
            break;
        }
        s = 0;
        spd = H(t, 0x12);
        k = (spd * 9) / 10;
        if (a[0x5F] & 1) {
            u16 tx = U_d0c0(t, 4);
            s16 lim = k;
            s16 ax;

            if (k == 0) {
                lim = spd;
            }
            ax = H(a, 0x2E);
            if (lim < abs((s16)tx - ax)) {
                if (k == 0) {
                    if ((s16)tx < ax) {
                        H(a, 0x2E) = tx + spd;
                    } else {
                        H(a, 0x2E) = tx - spd;
                    }
                }
                v = 1;
            } else {
                v = 0;
            }
            s |= v;
        }
        if (a[0x5F] & 2) {
            u16 tz = U_d0c0(t, 8);
            s16 lim = k;
            s16 az;

            if (k == 0) {
                lim = H(t, 0x12);
            }
            az = H(a, 0x36);
            if (lim < abs((s16)tz - az)) {
                if (k == 0) {
                    if ((s16)tz < az) {
                        H(a, 0x36) = tz + U_d0c0(t, 0x12);
                    } else {
                        H(a, 0x36) = tz - U_d0c0(t, 0x12);
                    }
                }
                v = 1;
            } else {
                v = 0;
            }
            s |= v;
        }
        if (s == 0) {
            if ((a[0x5F] & 0xF) == 3) {
                a[0x47] = r;
            } else {
                H(a, 0x40) = H(a, 0x40) * 2;
                {
                    s32 x = (U_d0c0(a, 0x42) & 1) << 4;
                    a[0x47] = x;
                    if (a[0x5F] & 2) {
                        a[0x47] = x + 8;
                    }
                }
            }
        } else {
            d = (ratan2(H(a, 0x36) - H(t, 8), H(t, 4) - H(a, 0x2E)) & 0xFFF) / 128;
            a[0x47] = d;
            if ((a[0x5F] & 0xF) != 3) {
                H(a, 0x42) = ((u32)d >> 4) & 1;
            }
        }
        a[6]++;
        break;
    case 1:
        if (f_StepActorYawTowardAngle(a, a[0x47] << 7, 0x100) != 0) {
            {
                s32 x = a[0x7B];
                s32 n = 6;
                if (x < 4 && x != 0) {
                    n = 7;
                }
                f_SetActorAnimationIfChanged(a, n, 8);
            }
            H(a, 0x44) = 0xE00;
            a[6]++;
        }
        break;
    case 2:
        if (U_d0c0(*(u8 **)(a + 0x38), 4) == 0) {
            a[0x5F] &= 0x7F;
        } else if (!(a[0x5F] & 0x80)) {
            f_PlaySoundEffect(0, 0, 0);
            a[0x5F] |= 0x80;
        }
        if (--H(a, 0x40) <= 0) {
            f_SetActorAnimationIfChanged(a, a[0x7B], 8);
            H(a, 0x40) = rand() & 0x1F;
            a[6] = 3;
        }
        s = f_AdvanceA02ActorForwardAndProbeCollision(a, 1);
        if (a[0x5F] & 1) {
            if (H(t, 0x12) < __builtin_abs(H(t, 4) - H(a, 0x2E))) {
                if (H(t, 4) < H(a, 0x2E)) {
                    H(a, 0x2E) = U_d0c0(t, 4) + U_d0c0(t, 0x12);
                } else {
                    H(a, 0x2E) = U_d0c0(t, 4) - U_d0c0(t, 0x12);
                }
                v = 1;
            } else {
                v = 0;
            }
            s |= v << 1;
        }
        if (a[0x5F] & 2) {
            if (H(t, 0x12) < __builtin_abs(H(t, 8) - H(a, 0x36))) {
                if (H(t, 8) < H(a, 0x36)) {
                    H(a, 0x36) = U_d0c0(t, 8) + U_d0c0(t, 0x12);
                } else {
                    H(a, 0x36) = U_d0c0(t, 8) - U_d0c0(t, 0x12);
                }
                v = 1;
            } else {
                v = 0;
            }
            s |= v << 2;
        }
        f_TestActorGroundContactAtCurrentPosition(a);
        if (s != 0) {
            f_SetActorAnimationIfChanged(a, a[0x7B], 8);
            H(a, 0x40) = rand() & 0x3F;
            a[6] = 3;
        }
        break;
    case 3:
        if (--H(a, 0x40) <= 0) {
            a[6] = 0;
        }
        break;
    }
}

/* Handles contact, scripted conversation, animation, and return-to-idle behavior for an interactive Tabby
 * House resident. */
void f_UpdateTabbyHouseResidentInteraction(u8 *a) {
    switch (a[5]) {
    case 0:
        if (f_TestAndQueueActorForRender(a) != 0) {
            f_AdvanceActorSkeletalAnimation(a);
            if (g_ScriptedInteractionMode == 0) {
                if (!(a[0x2B] & 2)) {
                    a[0] = 3;
                    a[6] = 0;
                    a[5] = 2;
                }
                if (a[0x2B] == 3) {
                    f_BeginScriptedInteractionAudio(1, 1);
                    a[6] = 0;
                    a[5]++;
                }
            }
        }
        break;
    case 1:
        if (f_RunTabbyHouseResidentConversation(a) != 0) {
            a[5] = 0;
        }
        break;
    case 2:
        if (f_TestAndQueueActorForRender(a) != 0) {
            f_AdvanceActorSkeletalAnimation(a);
            if ((a[0x2B] & 2) || g_ScriptedInteractionMode != 0) {
                a[0] = 9;
                f_SetActorAnimationIfChanged(a, a[0x7B], 8);
                a[5] = 0;
            } else {
                f_UpdateA02BoundedNpcWander(a);
            }
        }
        break;
    }
}

extern u8 D_80129158[];
extern s32 D_8012AD0C[];
extern u8 D_800BFA05;
s32 f_SnapActorToFloorByVerticalSweep(u8 *a);
/* Shared lifecycle for Tabby House residents assembled from 20-byte progression records, including model
 * choice, scripts, interaction, rendering, and cutscene-driven retirement. */
void func_8011D4E8(u8 *a)
{
    s32 *t;
    s32 v;
    u8 *p;
    u8 k;
    s32 i;

    switch (a[4]) {
    case 0:
        t = g_FileTable;
        M2C_FIELD(a, s32 *, 0x3C) = t[0x38 / 4];
        if (f_InitializeMultiPartActorModel(a, (a[3] & 0x20) ? 0x10 : 0xF, (a[3] & 0x40) ? t[0x54 / 4] : t[0x50 / 4], D_80129158) == 0) {
            a[0xB] = 0x40;
            a[0] = 9;
            M2C_FIELD(a, s16 *, 0x80) = 0xAA;
            M2C_FIELD(a, s16 *, 0x82) = 0x154;
            M2C_FIELD(a, s16 *, 0x84) = 0xC8;
            M2C_FIELD(a, s16 *, 0x58) = 0;
            M2C_FIELD(a, s16 *, 0x54) = 0;
            M2C_FIELD(a, s16 *, 0x86) = 0x168;
            a[0x2B] = 0;
            a[0x29] = 0;
        }
        if (!(a[3] & 0x80)) {
            v = D_8012AD0C[a[3] & 0x1F];
            M2C_FIELD(a, s32 *, 0x1C) = v;
            if (v == 0) {
                f_DestroyActor(a);
                break;
            }
            M2C_FIELD(a, s16 *, 0x56) = 0;
            break;
        }
        if (M2C_FIELD(a, u8 **, 0x14)[3] != 0xFF) {
            i = a[9] - 1;
            f_SetActorPartModel(*(u8 **)(a + (i << 2) + 0xC0), 0x1B, M2C_FIELD(a, u8 **, 0x14)[3]);
        }
        f_InitializeActorScript(a, D_80139240_u8Array, M2C_FIELD(M2C_FIELD(a, u8 **, 0x14), u8 **, 0xC));
        f_SetActorAnimation(a, a[0x7B], 0);
        f_SnapActorToFloorByVerticalSweep(a);
        a[4]++;
        break;
    case 1:
        if (D_800BFA05 == 2) {
            a[4] = 3;
        }
        if (!(a[0x5F] & 0xF)) {
            switch (a[5]) {
            case 0:
                if (f_TestAndQueueActorForRender(a) != 0) {
                    f_AdvanceActorSkeletalAnimation(a);
                    if (g_ScriptedInteractionMode == 0 && a[0x2B] == 3) {
                        f_BeginScriptedInteractionAudio(1, 1);
                        a[6] = 0;
                        a[5]++;
                    }
                }
                break;
            case 1:
                if (f_RunTabbyHouseResidentConversation(a) != 0) {
                    a[5] = 0;
                }
                break;
            }
        } else {
            f_UpdateTabbyHouseResidentInteraction(a);
        }
        if (a[1] != 0) {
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

extern u8 D_800BF9F9;
extern u8 *g_TabbyHouseExteriorResidentLayoutsByGranProgress[];
extern u8 *g_TabbyHouseInteriorResidentLayoutsByGranProgress[];
static inline s32 tabby_spawn_inl(u8 *owner, u8 *e)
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
            *(u8 **)(owner + i * 4 + 0xC) = p;
        }
        *(void **)(p + 0x1C) = func_8011D4E8;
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
void f_UpdateTabbyHouseSceneController(u8 *a)
{
    s16 i;
    s32 j;
    u8 *g;
    u8 *h;
    u8 *p;

    switch (a[4]) {
    case 0:
        for (i = 0; i < 0x10; i++) {
            *(u8 **)(a + (i << 2) + 0xC) = NULL;
        }
        if (tabby_spawn_inl(NULL, g_TabbyHouseExteriorResidentLayoutsByGranProgress[D_800BF9F9]) != 0) {
            a[4]++;
        }
        break;
    case 1:
        switch (a[5]) {
        case 0:
            g = g_SceneState_u8Array;
            if (g[0xE] != 0 && g[0xF] == 7) {
                if (tabby_spawn_inl(a, g_TabbyHouseInteriorResidentLayoutsByGranProgress[D_800BF9F9]) == 0) {
                    break;
                }
                a[5]++;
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
                    p = *(u8 **)(a + j * 4 + 0xC);
                    if (p != NULL) {
                        p[4] = 3;
                        *(u8 **)(a + j * 4 + 0xC) = NULL;
                    }
                }
                a[5] = 0;
            }
            break;
        }
        break;
    case 2:
    case 3:
        f_RetireSceneController(a);
        break;
    }
}

void func_8011DBD8(void *arg0) {
    u8 temp_v1;

    temp_v1 = M2C_FIELD(arg0, u8 *, 5);
    switch (temp_v1) {                              /* irregular */
    case 0:
        if (f_TestAndQueueActorForRender(arg0) != 0) {
            f_AdvanceActorSkeletalAnimation(arg0);
            if ((*(u8 *)0x1F800137 == 0) && (M2C_FIELD(arg0, u8 *, 0x2B) == 3)) {
                f_BeginScriptedInteractionAudio(1, 1);
                M2C_FIELD(arg0, s8 *, 6) = 0;
                M2C_FIELD(arg0, u8 *, 5) = (u8) (M2C_FIELD(arg0, u8 *, 5) + 1);
                return;
            }
        }
        return;
    case 1:
        if (f_RunTabbyHouseResidentConversation(arg0) != 0) {
            M2C_FIELD(arg0, u8 *, 5) = 0U;
        }
        break;
    }
}

void func_8011E2D8(u8 *a);
void func_8011E3A8(void *arg0);
void func_8011DC88(u8 *a)
{
    switch (a[4]) {
    case 0:
        { s32 i = a[9] - 1; f_SetActorPartModel(*(u8 **)(a + (i << 2) + 0xC0), 0x1B, 3); }
        f_InitializeActorScript(a, D_80139240_u8Array, D_800A3CC0);
        if (g_EventRemoveAllTheCappers != 0xFF) {
            a[0x5E] = 0xFF;
            f_SetActorAnimation(a, 1, 0);
        } else {
            a[0x5E] = 0;
            f_SetActorAnimation(a, 0x21, 0);
        }
        M2C_FIELD(a, s16 *, 0x56) = 0x300;
        M2C_FIELD(a, s16 *, 0x40) = 0x78;
        a[4]++;
        break;
    case 1:
        f_TestAndQueueActorForRender(a);
        f_RunActorScriptInterpreter(a);
        f_AdvanceActorAnimationAndStoreCompletion(a);
        switch (a[5]) {
        case 0:
            func_8011DE1C(a);
            break;
        case 1:
            func_8011E2D8(a);
            break;
        case 2:
            func_8011E3A8(a);
            break;
        }
        if (a[1] != 0) {
            f_UpdateActorScaledOffsetModelTransforms(a);
        }
        a[0x2B] = 0;
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

extern u8 D_800A3CC0_u8;
u8 *f_AllocateActor();
void func_80123470();
void func_8011DE1C(u8 *a) {
    u8 *p;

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
                p[0] = 1;
                p[3] = 0;
                *(void **)(p + 0x1C) = func_80123470;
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
s32 func_8011DF98(u8 *a)
{
    u8 *g = g_SceneState_u8Array;
    u8 *cam = g_CameraState_u8Array;
    u8 *e = *(u8 **)(g + 0x3C);
    u8 *t;

    switch (a[6]) {
    case 0:
        if (U(*(u8 **)(a + 0x38), 4) != 0) {
            e = f_AllocateActor(a, 0, 2, 0x20);
            if (e != NULL) {
                e[0] = 1;
                e[3] = 1;
                *(void **)(e + 0x1C) = func_80123470;
                *(u8 **)(g + 0x3C) = e;
            }
            t = g_Tomba;
            f_StartTombaScriptedAnimation(t, 0xC4, 0);
            S(t, 0x56) = ratan2(g_TombaZ_s8Array - S(e, 0x36), S(e, 0x2E) - g_TombaX_s8Array) & 0xFFF;
            f_SetActorAnimationIfChanged(a, 1, 8);
            S(a, 0x40) = 0x28;
            S(a, 0x42) = 0;
            a[6]++;
        }
        break;
    case 1:
        if (--S(a, 0x40) < 0) {
            cam[0x64] = 8;
            if (e != NULL) {
                f_SetCameraFocusPosition(e + 0x2C);
            }
            S(a, 0x40) = 0x64;
            {
            u8 *d = g_Camera;
            u16 *tb = D_8012AD40;
            U(d, 2) = tb[S(a, 0x42) * 3];
            U(d, 6) = tb[S(a, 0x42) * 3 + 1];
            U(d, 0xA) = tb[S(a, 0x42) * 3 + 2];
            }
            S(a, 0x42)++;
            a[6]++;
        }
        g_Tomba_yaw = ratan2(g_TombaZ_s8Array - S(e, 0x36), S(e, 0x2E) - g_TombaX_s8Array) & 0xFFF;
        break;
    case 2:
        if (e != NULL) {
            f_SetCameraFocusPosition(e + 0x2C);
        }
        if (--S(a, 0x40) < 0) {
            S(a, 0x40) = 0x8C;
            {
            u8 *d = g_Camera;
            u16 *tb = D_8012AD40;
            U(d, 2) = tb[S(a, 0x42) * 3];
            U(d, 6) = tb[S(a, 0x42) * 3 + 1];
            U(d, 0xA) = tb[S(a, 0x42) * 3 + 2];
            }
            if (S(a, 0x42) < 2) {
                S(a, 0x42)++;
            } else {
                a[6]++;
            }
        }
        g_Tomba_yaw = ratan2(g_TombaZ_s8Array - S(e, 0x36), S(e, 0x2E) - g_TombaX_s8Array) & 0xFFF;
        break;
    case 3:
        if (e == NULL) {
            a[6] = 0;
            return 1;
        }
        if (e[0x5E] == 0) {
            f_SetCameraFocusPosition(e + 0x2C);
        }
        break;
    }
    return 0;
}

extern u8 D_8012AD54[];
extern u8 D_8012AD64[];
extern u8 *D_8012AE64[];
void func_8011E2D8(u8 *a) {
    u8 *g;

    if (a[0x71] != 0xFF) {
        return;
    }
    if (M2C_FIELD(a, s16 *, 0x40) != 0) {
        g = (u8 *)&g_GameState;
        if (g[0x91] == 0xFF) {
            a[0x5E] = 2;
            f_LoadActorScript(a, D_8012AD54);
        } else if (g[0x28B] != 0) {
            a[0x5E] = 1;
            f_LoadActorScript(a, D_8012AD64);
        } else {
            a[0x5E] = 0;
            f_LoadActorScript(a, D_8012AD54);
        }
        M2C_FIELD(a, s16 *, 0x40) = 0;
    } else {
        f_LoadActorScript(a, D_8012AE64[a[0x5E]]);
        a[5] = 2;
    }
    a[0x70] = 1;
}

void func_8011E3A8(void *arg0) {
    if (M2C_FIELD(arg0, u8 *, 0x71) == 0xFF) {
        M2C_FIELD(arg0, s8 *, 5) = 0;
        M2C_FIELD(arg0, s8 *, 6) = 0;
    }
}

s32 func_8011E3C8(u8 *a) {
    u8 *e = g_CameraState_u8Array;

    switch (a[0x78]) {
    case 0:
        e[0x76] = 1;
        M2C_FIELD(a, s16 *, 0x40) = 0x5A;
        a[0x78]++;
    case 1:
        if (!(g_FrameCounter & 7)) {
            f_PlaySoundEffect(0x86, 0, 0);
        }
        if (--M2C_FIELD(a, s16 *, 0x40) < 0) {
            e[0x76] = 0;
            return 1;
        }
        break;
    }
    return 0;
}

extern u8 D_8012AE70[];
void func_8011E674(u8 *a);
void func_8011E6EC(u8 *a);
void func_8011E76C(void *arg0);
void func_8011E47C(u8 *a)
{
    u8 *g;
    u8 *t;
    u8 k;

    switch (a[4]) {
    case 0:
        f_SetActorPartModel(M2C_FIELD(a, u8 **, 0xCC), 0x14, 0xF);
        M2C_FIELD(M2C_FIELD(a, u8 **, 0xD0), s32 *, 0x40) = 0;
        f_InitializeActorScript(a, D_80139240_u8Array, D_800A3CD0);
        f_SetActorAnimation(a, 0, 0);
        g = (u8 *)&g_GameState;
        if (g[0x53] == 0) {
            a[0x5E] = 3;
        } else if (g[0x97] == 0xFF) {
            if (g[0x98] == 0xFF) {
                a[0x5E] = 5;
            } else {
                a[0x5E] = 4;
            }
        } else if (g[0x96] == 0) {
            a[0x5E] = 0;
        } else if (g[0x96] == 0xFF) {
            a[0x5E] = 2;
        } else {
            a[0x5E] = 1;
        }
        t = D_8012AE70;
        M2C_FIELD(a, u8 **, 0x14) = t;
        a[0x5F] = D_8012AE70[0];
        k = t[2];
        a[4]++;
        a[0x7B] = k;
        break;
    case 1:
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        f_RunActorScriptInterpreter(a);
        f_AdvanceActorAnimationAndStoreCompletion(a);
        switch (a[5]) {
        case 0:
            func_8011E674(a);
            break;
        case 1:
            func_8011E6EC(a);
            break;
        case 2:
            func_8011E76C(a);
            break;
        }
        f_UpdateActorScaledOffsetModelTransforms(a);
        a[0x2B] = 0;
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

extern M2C_UNK D_800A3D18;
void func_8011E674(u8 *a) {
    if (a[0x2B] == 3) {
        f_LoadActorScript(a, &D_800A3D18);
        a[0x70] = 1;
        f_BeginScriptedInteractionAudio(1, 1);
        a[5] = 1;
    } else if (g_ScriptedInteractionMode == 0) {
        f_UpdateA02BoundedNpcWander(a);
    }
}

extern void *D_8012AEFC[];
void func_8011E6EC(u8 *a) {
    if (a[0x71] == 0xFF) {
        f_LoadActorScript(a, D_8012AEFC[a[0x5E]]);
        if (a[0x5E] == 3) {
            f_SetActorAnimationIfChanged(a, 0x13, 4);
        } else {
            f_SetActorAnimationIfChanged(a, 0xA, 4);
        }
        a[0x70] = 1;
        a[5] = 2;
    }
}

void func_8011E76C(void *arg0) {
    if (M2C_FIELD(arg0, u8 *, 0x71) == 0xFF) {
        if (M2C_FIELD(arg0, u8 *, 0x5E) == 0) {
            M2C_FIELD(arg0, u8 *, 0x5E) = 1U;
        }
        f_SetActorAnimationIfChanged(arg0, 0, 4);
        M2C_FIELD(arg0, s8 *, 5) = 0;
        M2C_FIELD(arg0, s8 *, 6) = 0;
    }
}

extern u8 D_8012AF40[];
extern u8 D_8012B0C8[];
extern u8 D_8012B130[];
extern u8 D_8012B100[];
extern u8 D_8012AF14[];
void func_8011EF70(void *arg0);
void func_8011EFC8(u8 *a);
void func_8011E7C8(u8 *a)
{
    u8 *g;
    u8 *p;
    u8 *t;

    switch (a[4]) {
    case 0:
        g = (u8 *)&g_GameState;
        switch (g[0x8D]) {
        case 0:
            if (g[0x194] != 0) {
                f_InitializeActorScript(a, D_80139240_u8Array, D_8012AF40);
                f_SetActorAnimation(a, 0, 0);
                M2C_FIELD(a, s16 *, 0x2E) = 0xCBA;
                M2C_FIELD(a, s16 *, 0x36) = 0x1388;
                M2C_FIELD(a, s16 *, 0x56) = 0xC00;
                a[0x5E] = 0xFF;
                a[5] = 3;
            } else {
                f_InitializeActorScript(a, D_80139240_u8Array, D_8012B0C8);
                f_SetActorAnimation(a, 0x11, 0);
                M2C_FIELD(a, s16 *, 0x56) = 0x800;
                p = f_SpawnAreaLinkedWeaponPickupActor(a, 1);
                g_SpawnedPickup_u8Ptr = p;
                if (p != NULL) {
                    p[0x5E] = 2;
                    M2C_FIELD(p, s16 *, 0x60) = 0x40;
                    M2C_FIELD(p, s16 *, 0x62) = 0x20;
                    M2C_FIELD(p, s16 *, 0x56) = M2C_FIELD(a, s16 *, 0x56);
                }
                a[0x5E] = 3;
            }
            break;
        case 1:
            if (g[0x290] != 0) {
                f_InitializeActorScript(a, D_80139240_u8Array, D_8012B0C8);
                a[0x5E] = 1;
            } else {
                f_InitializeActorScript(a, D_80139240_u8Array, D_8012B130);
                a[0x5E] = 0;
            }
            f_SetActorAnimation(a, 0x13, 0);
            break;
        case 0xFF:
            f_InitializeActorScript(a, D_80139240_u8Array, D_8012B100);
            f_SetActorAnimation(a, 0, 0);
            a[0x5E] = 2;
            t = D_8012AF14;
            M2C_FIELD(a, u8 **, 0x14) = t;
            a[0x5F] = D_8012AF14[0];
            a[0x7B] = t[2];
            break;
        }
        a[4]++;
        break;
    case 1:
        if (a[0x5E] != 0xFF) {
            a[1] = 1;
            f_QueueClass2Or9ActorForRender(a);
        }
        f_RunActorScriptInterpreter(a);
        f_AdvanceActorAnimationAndStoreCompletion(a);
        switch (a[5]) {
        case 0:
            func_8011EF70(a);
            break;
        case 1:
            func_8011EFC8(a);
            break;
        case 2:
            func_8011EAD4(a);
            break;
        case 3:
            func_8011ECC8(a);
            break;
        }
        if (a[1] != 0) {
            f_UpdateActorScaledOffsetModelTransforms(a);
        }
        a[0x2B] = 0;
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

extern u8 D_8012B130_u8;
extern u8 D_8012B100_u8;
extern u8 D_80139240_u8;
extern u8 D_8012AF40_u8;
void func_8011EAD4(u8 *a) {
    u8 *e = g_CameraState_u8Array;
    s32 s;

    if (a[0x71] == 0xFF) {
        s = a[0x5E];
        a[0] = 1;
        switch (s) {
        case 0:
            f_LoadActorScript(a, &D_8012B130_u8);
            break;
        case 1:
            a[0x5E] = 2;
        case 2:
            f_SetActorAnimationIfChanged(a, 0, 8);
            f_LoadActorScript(a, &D_8012B100_u8);
            *(u8 **)(a + 0x14) = D_8012AF14;
            a[0x5F] = D_8012AF14[0];
            a[0x7B] = D_8012AF14[2];
            break;
        case 3:
            a[0x5E] = 0xFF;
            g_GameState.pad1[0x193]++;
            f_InitializeActorScript(a, &D_80139240_u8, &D_8012AF40_u8);
            f_SetActorAnimation(a, 0, 0);
            a[5] = 3;
            a[6] = 0;
            return;
        }
        a[5] = 0;
        a[6] = 0;
    } else if (a[0x71] == 0) {
        a[0x70] = 1;
        a[6]++;
    }
    if (a[0x5E] == 3) {
        switch (a[6]) {
        case 1:
            *(u16 *)(g_SpawnedPickup_u8Ptr + 0x56) = *(u16 *)(a + 0x56);
            break;
        case 3:
            e[0x64] = 8;
        case 4:
            f_SetCameraFocusPosition(a + 0x2C);
            {
                s32 r = ratan2(g_TombaZ_s8Array - *(s16 *)(a + 0x36), *(s16 *)(a + 0x2E) - g_TombaX_s8Array);
                g_Tomba_yaw = r & 0xFFF;
            }
            break;
        }
    }
}

extern u8 *g_CurrentScriptActor_s8Array;
s32 func_8011F028(u8 *a);
void func_8011ECC8(u8 *a)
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
        S(a, 0x40) = 0x11;
        a[6]++;
        break;
    case 2:
        if (--S(a, 0x40) <= 0 && func_8011F028(a) != 0) {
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
        S(p, 0x56) = ratan2(S(p, 0x36) - S(a, 0x36), S(a, 0x2E) - S(p, 0x2E)) & 0xFFF;
        g_Tomba_yaw = ratan2(g_TombaZ_s8Array - S(a, 0x36), S(a, 0x2E) - g_TombaX_s8Array) & 0xFFF;
    case 4:
        if (a[0x71] == 0) {
            a[0x70] = 1;
            a[6]++;
        }
        break;
    case 6:
        if (a[0x71] == 0) {
            u8 *q = g_Tomba;
            S(a, 0x40) = 0x14;
            S(a, 0x48) = rcos(S(q, 0x56));
            S(a, 0x4C) = -rsin(S(q, 0x56));
            a[6]++;
        }
        break;
    case 7:
        p = g_CurrentScriptActor_s8Array;
        {
            u8 *t = g_Tomba;
            U(p, 0x52) -= S(a, 0x4C) >> 9;
            U(t, 0x36) -= S(a, 0x4C) >> 9;
            U(p, 0x4E) -= S(a, 0x48) >> 9;
            U(t, 0x2E) -= S(a, 0x48) >> 9;
        }
        if (--S(a, 0x40) == 0) {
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

void func_8011EF70(void *arg0) {
    if (M2C_FIELD(arg0, u8 *, 0x2B) == 3) {
        M2C_FIELD(arg0, s8 *, 0) = 2;
        M2C_FIELD(arg0, s8 *, 0x70) = 1;
        M2C_FIELD(arg0, s8 *, 5) = 1;
        return;
    }
    if (M2C_FIELD(arg0, u8 *, 0x5E) == 2) {
        ((void (*)())f_UpdateA02BoundedNpcWander)();
    }
}

extern void *D_8012B370[];
void func_8011EFC8(u8 *a)
{
    if (a[0x71] == 0xFF) {
        f_LoadActorScript(a, D_8012B370[a[0x5E]]);
        a[5] = 2;
        a[6] = 0;
        a[0x70] = 1;
    }
}

u8 *f_SpawnAreaLinkedWeaponPickupActor();
s32 func_8011F028(u8 *a) {
    u8 *e;
    u8 *p;
    u8 one;
    s32 x;
    s32 y;
    s32 z;

    e = f_SpawnAreaLinkedWeaponPickupActor(a, 2);
    if (e == NULL) {
        return 0;
    }
    one = 1;
    x = 0xD34;
    y = -0x7A1;
    z = 0x17A2;
    *(u8 **)(a + 0x14) = e;
    e[5] = one;
    *(s16 *)(e + 0x2E) = x;
    *(s16 *)(e + 0x32) = y;
    *(s16 *)(e + 0x36) = z;
    *(s16 *)(e + 0x60) = 0;
    p = f_SpawnAreaLinkedItemPickupActor(a, 0x4B);
    if (p == NULL) {
        e[4] = 3;
        *(u8 **)(a + 0x14) = NULL;
        return 0;
    }
    g_SpawnedPickup_u8Ptr = p;
    p[5] = one;
    *(s16 *)(p + 0x2E) = x;
    *(s16 *)(p + 0x32) = y;
    *(s16 *)(p + 0x36) = z;
    *(s16 *)(p + 0x54) = 0x400;
    *(s16 *)(p + 0x60) = 0;
    p[0x5F] |= 1;
    return 1;
}

s32 func_8011F10C(void *arg0) {
    g_SpawnedPickup = M2C_FIELD(arg0, s32 *, 0x14);
    return 1;
}

extern u8 g_PresentationBusyFlags;
s32 func_8011F120(u8 *a) {
    s32 one;

    switch (a[0x78]) {
    case 0:
        f_QueueItemMessage(0x93, 4);
        f_RemoveItemWithoutMessage(0x93, 1);
        a[0x78]++;
        break;
    case 1:
        if (g_TombaCutsceneControl != 0) {
            f_SetActorAnimationIfChanged(a, 0x20, 4);
            a[0x78]++;
        }
        break;
    case 2:
        if ((*(u8 **)(a + 0x38))[4] != 0) {
            g_SpawnedPickup_u8Ptr[4] = 2;
            f_StartTombaScriptedAnimation(g_Tomba, 2, 4);
            a[0x78]++;
        }
        break;
    case 3:
        if (a[0x79] != 1) {
            return 0;
        }
        f_SetActorAnimationIfChanged(a, 0, 4);
        a[0x78]++;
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
void func_8011F23C(u8 *a) {
    s32 s = a[5];
    s32 one = 1;

    switch (s) {
    case 0:
        if (!f_TestAndQueueActorForRender(a)) {
            return;
        }
        f_AdvanceActorAnimationAndStoreCompletion(a);
        if (g_ScriptedInteractionMode != 0) {
            return;
        }
        if (!(a[0x2B] & 2) && a[0x5E] != one) {
            a[0] = 3;
            a[6] = 0;
            a[5] = one;
            return;
        }
        if (a[0x2B] == 3) {
            f_BeginScriptedInteractionAudio(1, 1);
            if (a[0x5E] != 1) {
                f_LoadActorScript(a, &D_800A3D18_u8);
            } else {
                f_LoadActorScript(a, &D_8012B400);
            }
            a[0x70] = 2;
            a[6] = 0;
            a[5] = 2;
        }
        break;
    case 1:
        if (!f_TestAndQueueActorForRender(a)) {
            return;
        }
        f_AdvanceActorSkeletalAnimation(a);
        if ((a[0x2B] & 2) || g_ScriptedInteractionMode != 0) {
            a[0] = 9;
            f_SetActorAnimationIfChanged(a, a[0x7B], 8);
            a[5] = 0;
        } else {
            f_UpdateA02BoundedNpcWander(a);
        }
        break;
    case 2:
        a[1] = one;
        f_QueueClass2Or9ActorForRender(a);
        f_AdvanceActorAnimationAndStoreCompletion(a);
        if (a[0x70] == 0xFF) {
            switch (a[6]) {
            case 0:
                a[0x7A] = D_8012B3D4[a[0x5E] * 2];
                if (a[0x5E] != 0) {
                    f_LoadActorScript(a, &D_8012B3E4);
                } else {
                    f_LoadActorScript(a, &D_8012B3DC);
                }
                a[0x70] = 2;
                a[6]++;
                break;
            case 1:
                switch (a[0x5E]) {
                case 2:
                    f_LoadActorScript(a, &D_800A3E58_u8);
                    break;
                case 0:
                    f_LoadActorScript(a, &D_800A3E58_u8);
                    break;
                case 1:
                    if (D_800BFB47 == 0) {
                        f_LoadActorScript(a, &D_800A3E58_u8);
                    } else {
                        f_LoadActorScript(a, &D_8012B394);
                        a[0x5E] = 2;
                    }
                    break;
                }
                a[0x70] = 2;
                a[6]++;
                break;
            case 2:
                a[5] = 0;
                break;
            }
        }
        f_RunActorScriptInterpreter(a);
        break;
    }
}

extern u8 D_8012B380[];
void func_8011F504(u8 *a) {
    s32 one = 1;
    u8 *g;
    u8 k;

    switch (a[4]) {
    case 0:
        f_InitializeActorScript(a, D_80139240_u8Array, D_800A3D18_u8Array);
        g = (u8 *)&g_GameState;
        if (!(*(u16 *)(g + 0x5E6) & 4)) {
            a[0x5E] = 0;
        } else if (g[0xCB] != 0xFF) {
            a[0x5E] = one;
        } else {
            a[0x5E] = 2;
        }
        a[0x7B] = 0;
        f_SetActorAnimation(a, 0, 0);
        *(s16 *)(a + 0x56) = 0xC02;
        *(u8 **)(a + 0x14) = D_8012B380;
        a[0x5F] = D_8012B380[0];
        k = D_8012B380[2];
        a[4]++;
        a[0x7B] = k;
        break;
    case 1:
        func_8011F23C(a);
        if (a[1] != 0) {
            f_UpdateActorScaledOffsetModelTransforms(a);
        }
        a[0x2B] = 0;
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

s32 func_8011F640(u8 *a) {
    u8 *p;

    switch (a[0x78]) {
    case 0:
        p = f_SpawnAreaLinkedItemPickupActor(a, 0x93);
        if (p != NULL) {
            f_StartTombaScriptedAnimation(g_Tomba, 0xCF, 2);
            g_SpawnedPickup_u8Ptr = p;
            M2C_FIELD(p, s16 *, 0x60) = -0x10;
            p[0x5E] = 0;
            a[0x78]++;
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
void func_8011F6EC(u8 *a) {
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
void func_8011F8E0(void *arg0) {
    u8 temp_v1;

    temp_v1 = M2C_FIELD(arg0, u8 *, 4);
    switch (temp_v1) {                              /* irregular */
    case 0:
        f_InitializeActorScript(arg0, &D_80139240, &D_800A3D18);
        f_SetActorAnimation(arg0, 0, 0);
        M2C_FIELD(arg0, s8 *, 0x7B) = 0;
        M2C_FIELD(arg0, s16 *, 0x56) = 0xC00;
        M2C_FIELD(arg0, u8 *, 4) = (u8) (M2C_FIELD(arg0, u8 *, 4) + 1);
        return;
    case 1:
        func_8011F6EC(arg0);
        if (M2C_FIELD(arg0, u8 *, 1) != 0) {
            f_UpdateActorScaledOffsetModelTransforms(arg0);
        }
        M2C_FIELD(arg0, s8 *, 0x2B) = 0;
        return;
    case 3:
        f_DestroyActor(arg0);
        /* fallthrough */
    case 2:
        return;
    }
}

extern u8 D_800E807E;
extern u8 D_8012B4C0[];
u8 *f_SpawnScriptedPresentationActor();
static inline u8 *spawn_inl(u8 *a, HalfPair *w) {
    u8 *r;

    w[0].hi = 0x375D;
    w[1].hi = -0xDAC;
    w[2].hi = 0x2D82;
    r = f_SpawnTransientEffectAtFixedPosition(0x300, w, 0);
    if (r != NULL) {
        *(u8 **)(r + 0x10) = a;
        H(a, 0x56) = 0x800;
        H(a, 0x48) = 0;
        H(a, 0x4E) = 2;
        U_d0c0(a, 0x50) = w[1].hi;
        return r;
    }
    return NULL;
}
void func_8011F9B4(u8 *a) {
    u8 *e = g_CameraState_u8Array;
    u8 *p;
    u8 *q;
    u8 *r;
    u8 *s;
    u8 *e2;
    u8 *r1;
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
            if (D_800BFA03 == 0xC) {
                *(u8 **)(a + 0x10) = r = spawn_inl(a, w);
                if (r != NULL) {
                    a[6]++;
                }
            }
            break;
        case 4:
            if (H(*(u8 **)(a + 0x10), 0x2C) < 0x2CED) {
                D_800BFA03 = 0xD;
                a[6]++;
            }
        case 5:
            p = *(u8 **)(a + 0x10);
            U_d0c0(a, 0x48) += U_d0c0(a, 0x4E);
            if (H(a, 0x48) >= 0x30) {
                H(a, 0x48) = 0x30;
            }
            U_d0c0(p, 0x2C) -= U_d0c0(a, 0x48);
            d = U_d0c0(p, 0x2C) - U_d0c0(a, 0x2E);
            if ((s16)d < 0x3D) {
                s = g_CurrentScriptActor_s8Array;
                H(s, 0x56) = ratan2(H(s, 0x36) - H(a, 0x36), H(a, 0x2E) - H(s, 0x2E)) & 0xFFF;
                g_Tomba_yaw = ratan2(g_TombaZ_s8Array - H(a, 0x36), H(a, 0x2E) - g_TombaX_s8Array) & 0xFFF;
                D_800E807E = 1;
                H(a, 0x40) = 0xF;
                f_SpawnMovingTransientEffectAtFixedPosition(2, a + 0x2C, -0x50, a + 0x54);
                f_PlaySoundEffectWithPitchOffset(0x8D, 0);
                (*(u8 **)(a + 0x14))[5]++;
                a[6]++;
                d = 0x3C;
            }
            U_d0c0(p, 0x2E) = U_d0c0(a, 0x50) + (rsin((s16)(d * 2)) >> 5);
            break;
        case 6:
            e2 = g_CameraState_u8Array;
            if (e2[0x76] != 0) {
                if (H(a, 0x40) != 0) {
                    U_d0c0(a, 0x40)--;
                } else {
                    e2[0x76] = 0;
                }
            }
            U_d0c0(a, 0x32) -= 8;
            U_d0c0(a, 0x58) += 0x40;
            U_d0c0(a, 0x2E) -= U_d0c0(a, 0x48);
            if (H(a, 0x2E) < 0x251D) {
                D_800BFA03 = 0xE;
                U_d0c0(a, 0x50) = U_d0c0(*(u8 **)(a + 0x10), 0x2E);
                H(a, 0x4A) = 0;
                H(a, 0x44) = 0;
                a[6] = 0;
                a[5]++;
            }
            break;
        }
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        break;
    case 2:
        k = a[6];
        p = *(u8 **)(a + 0x10);
        switch (k) {
        case 0:
            m = g_FrameCounter;
            U_d0c0(a, 0x44) += 0x40;
            if (!(m & 0x3F)) {
                f_PlaySoundEffectWithPitchOffset(0x8E, 0);
            }
            U_d0c0(p, 0x2E) = U_d0c0(a, 0x50) + (rsin(H(a, 0x44)) >> 7);
            if (D_800BFA03 == 0x11) {
                H(a, 0x4A) = 0;
                H(a, 0x50) = 2;
                e[0x64] = 8;
                v[0].hi = U_d0c0(p, 0x2C);
                v[1].hi = U_d0c0(p, 0x2E);
                v[2].hi = U_d0c0(p, 0x30);
                f_SetCameraFocusPosition(v);
                f_PlaySoundEffectWithPitchOffset(0x8F, 0);
                a[6]++;
            }
            break;
        case 1:
            U_d0c0(a, 0x4A) += U_d0c0(a, 0x50);
            U_d0c0(p, 0x2E) -= U_d0c0(a, 0x4A);
            if (H(p, 0x2E) < -0x1067) {
                H(p, 0x2E) = -0x1068;
                H(a, 0x40) = 0x14;
                a[6]++;
            }
            v[0].hi = U_d0c0(p, 0x2C);
            v[1].hi = U_d0c0(p, 0x2E) + 0xC8;
            v[2].hi = U_d0c0(p, 0x30);
            f_SetCameraFocusPosition(v);
            break;
        case 2:
            if (--H(a, 0x40) == 0) {
                f_PlaySoundEffectWithPitchOffset(0x90, 0);
                H(a, 0x40) = 0x28;
                p[4] = 2;
                p[5] = 0;
                a[6]++;
            }
            break;
        case 3:
            if (--H(a, 0x40) == 0) {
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

void func_8011D4E8();
void *func_8011FFFC(void) {
    void *temp_v0;

    temp_v0 = f_AllocateActorRecordByType(3, 9, 0);
    M2C_FIELD(temp_v0, s8 *, 2) = 0x15;
    M2C_FIELD(temp_v0, s8 *, 3) = 7;
    M2C_FIELD(temp_v0, M2C_UNK **, 0x1C) = (M2C_UNK *)func_8011D4E8;
    M2C_FIELD(temp_v0, s16 *, 0x2E) = 0x38A4;
    M2C_FIELD(temp_v0, s16 *, 0x32) = -0xD0C;
    M2C_FIELD(temp_v0, s16 *, 0x36) = 0x2D8A;
    M2C_FIELD(temp_v0, s32 *, 0x14) = func_801150EC(temp_v0);
    return temp_v0;
}

extern M2C_UNK D_8012B490;
extern M2C_UNK D_80139240;
void func_80120070(void *arg0) {
    u8 temp_v1;

    temp_v1 = M2C_FIELD(arg0, u8 *, 4);
    switch (temp_v1) {                              /* irregular */
    case 0:
        f_InitializeActorScript(arg0, &D_80139240, &D_8012B490);
        f_SetActorAnimation(arg0, 0x10, 0);
        M2C_FIELD(arg0, s8 *, 0x7B) = 0;
        M2C_FIELD(arg0, s16 *, 0x56) = 0x800;
        M2C_FIELD(arg0, u8 *, 4) = (u8) (M2C_FIELD(arg0, u8 *, 4) + 1);
        return;
    case 1:
        func_8011F9B4(arg0);
        if (M2C_FIELD(arg0, u8 *, 1) != 0) {
            f_UpdateActorScaledOffsetModelTransforms(arg0);
        }
        M2C_FIELD(arg0, s8 *, 0x2B) = 0;
        return;
    case 3:
        f_DestroyActor(arg0);
        /* fallthrough */
    case 2:
        return;
    }
}

extern u8 g_EventLetsGoToTabbysHouse;
#define ANIM_START(a, anim) ({ s32 _r; if (f_TestAndQueueActorForRender(a) && (a)[0x2B] == 3) { f_LoadActorScript(a, anim); (a)[0x70] = 2; _r = 1; } else { _r = 0; } _r; })
extern u8 D_8012B4E0;
void func_80120144(u8 *a) {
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

void func_801202DC(u8 *a)
{
    s32 i;

    switch (a[4]) {
    case 0:
        f_InitializeActorScript(a, D_80139240_u8Array, D_800A3D18_u8Array);
        i = a[9] - 1;
        f_SetActorPartModel(*(u8 **)(a + (i << 2) + 0xC0), 0x1B, 4);
        f_SetActorAnimation(a, 1, 0);
        if (g_EventRemoveAllTheCappers == 0xFF) {
            a[0x7A] = 10;
        } else {
            a[0x7A] = 9;
        }
        a[0x7B] = 1;
        M2C_FIELD(a, s16 *, 0x56) = 0x400;
        a[4]++;
        break;
    case 1:
        func_80120144(a);
        if (a[1] != 0) {
            f_UpdateActorScaledOffsetModelTransforms(a);
        }
        a[0x2B] = 0;
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

extern u8 D_8012B504[];
void func_80120564(u8 *a);
void func_80120610(u8 *a);
void func_8012067C(u8 *a);
void func_801203F0(u8 *a)
{
    switch (a[4]) {
    case 0:
        f_InitializeActorScript(a, D_80139240_u8Array, D_8012B504);
        f_SetActorAnimation(a, 0, 0);
        if (g_EventTheFuelThatBurnsWell < 2) {
            a[0x5E] = 0;
        } else if (g_EventTheFuelThatBurnsWell == 0xFF) {
            a[0x5E] = 2;
        } else {
            a[0x5E] = 1;
        }
        a[4]++;
        break;
    case 1:
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        f_RunActorScriptInterpreter(a);
        f_AdvanceActorAnimationAndStoreCompletion(a);
        switch (a[5]) {
        case 0:
            func_80120564(a);
            break;
        case 1:
            func_80120610(a);
            break;
        case 2:
            func_8012067C(a);
            break;
        }
        f_UpdateActorScaledOffsetModelTransforms(a);
        a[0x2B] = 0;
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

extern u8 D_8012B5C8[];
void func_80120564(u8 *a) {
    GameState *g;
    u8 s;

    if (a[0x2B] == 3) {
        f_LoadActorScript(a, D_8012B504);
        a[0x70] = 1;
        f_SetActorAnimationIfChanged(a, 0, 8);
        f_BeginScriptedInteractionAudio(1, 1);
        a[5] = 1;
    } else {
        g = &g_GameState;
        s = g->pad1[0x19A];
        if (s == 2) {
            g->pad1[0x19A] = 0;
            f_LoadActorScript(a, D_8012B5C8);
            a[0x70] = 1;
            a[0x5E] = 3;
            a[5] = s;
        }
    }
}

void func_80120610(u8 *a) {
    if (a[0x71] == 0xFF) {
        f_LoadActorScript(a, D_8012B5BC[a[0x5E]]);
        f_SetActorAnimationIfChanged(a, 10, 4);
        a[0x70] = 1;
        a[5] = 2;
    }
}

void func_8012067C(u8 *a) {
    if (a[0x71] == 0xFF) {
        switch (a[0x5E]) {
        case 0:
            g_GameState.pad1[0x90]++;
            a[0x5E]++;
            break;
        case 3:
            a[4] = 3;
            return;
        }
        f_SetActorAnimationIfChanged(a, 0, 4);
        a[5] = 0;
        a[6] = 0;
    }
}

#define ANIM_START(a, anim) ({ s32 _r; if (f_TestAndQueueActorForRender(a) && (a)[0x2B] == 3) { f_LoadActorScript(a, anim); (a)[0x70] = 2; _r = 1; } else { _r = 0; } _r; })
extern u8 D_800A3D08;
extern u8 D_8012B670;
/* Runs Gran placement mode 0. It retires the actor while Let's Go to Tabby's House is unstarted and otherwise
 * handles the ordinary contact dialogue and follow-up script. */
void f_RunGranTabbyHouseDialogue(u8 *a) {
    switch (a[5]) {
    case 0:
        if (g_EventLetsGoToTabbysHouse == 0xFF) {
            a[4] = 3;
            return;
        }
        if (ANIM_START(a, &D_800A3D08)) {
            a[6] = 0;
            a[5]++;
        }
        break;
    case 1:
        if (a[0x70] == 0xFF) {
            if (a[6] == 0) {
                f_LoadActorScript(a, &D_8012B670);
                a[0x70] = 2;
                a[6]++;
            } else {
                a[5] = 0;
            }
        }
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        break;
    }
    if (a[1] != 0) {
        f_RunActorScriptInterpreter(a);
        f_AdvanceActorAnimationAndStoreCompletion(a);
    }
}

extern u8 D_800A3CF0;
extern u8 D_8012B688;
extern u8 D_8012B7E0;
extern u8 D_8012B8A8;
extern u8 D_8012B918;
s32 f_SnapActorToFloorByVerticalSweep(u8 *a);
/* Runs the initial mode-1 Gran sequence at the end-of-pipe area: marks the local cutscene state, relocates
 * Gran, completes Let's Go to Tabby's House through script, and selects the Bury It in the Sand continuation. */
void f_RunGranEndOfPipeArrivalSequence(u8 *a) {
    switch (a[5]) {
    case 0:
        if (g_ScriptedInteractionMode == 0) {
            g_GameState.pad1[0x190] |= 2;
            f_BeginScriptedInteractionAudio(1, 1);
            f_LoadActorScript(a, &D_800A3CF0);
            a[0x70] = 2;
            a[6] = 0;
            a[5]++;
        }
        break;
    case 1:
        if (a[6] >= 2) {
            a[1] = 1;
            f_QueueClass2Or9ActorForRender(a);
        }
        if (a[0x70] == 0xFF) {
            switch (a[6]) {
            case 0:
                f_LoadActorScript(a, &D_8012B688);
                break;
            case 1:
                *(s16 *)(a + 0x2E) = 0x2C24;
                *(s16 *)(a + 0x32) = -0x1011;
                *(s16 *)(a + 0x36) = 0x2648;
                *(s16 *)(a + 0x56) = 0;
                f_SnapActorToFloorByVerticalSweep(a);
                f_LoadActorScript(a, &D_8012B7E0);
                break;
            case 2:
                if (g_EventBuryItInTheSand == 0xFF) {
                    *(s16 *)(a + 0x80) = 0x5A;
                    *(s16 *)(a + 0x82) = 0xB4;
                    f_LoadActorScript(a, &D_8012B8A8);
                } else {
                    f_LoadActorScript(a, &D_8012B918);
                }
                break;
            case 3:
                if (g_EventBuryItInTheSand == 0xFF) {
                    a[4] = 2;
                } else {
                    a[0xBF] = 1;
                    a[5] = 0;
                }
                break;
            }
            a[0x70] = 2;
            a[6]++;
        }
        break;
    }
    f_RunActorScriptInterpreter(a);
    f_AdvanceActorAnimationAndStoreCompletion(a);
}

extern u8 D_8012B650;
extern u8 D_8012B944;
extern u8 D_8012B994;
static inline s32 func_80120A3C_start(u8 *a) {
    if (f_TestAndQueueActorForRender(a) && a[0x2B] == 3) {
        f_LoadActorScript(a, &D_8012B650);
        a[0x70] = 2;
        return 1;
    }
    return 0;
}
/* Runs Gran's mode-1 interaction after the arrival sequence, selecting its dialogue and continuation from
 * Bury It in the Sand event state. */
void f_RunGranBuryItInTheSandFollowup(u8 *a) {
    switch (a[5]) {
    case 0:
        if (func_80120A3C_start(a)) {
            f_BeginScriptedInteractionAudio(1, 3);
            a[6] = 0;
            a[5]++;
        }
        break;
    case 1:
        if (a[0x70] == 0xFF) {
            switch (a[6]) {
            case 0:
                if (g_EventBuryItInTheSand == 0xFF) {
                    f_LoadActorScript(a, &D_8012B944);
                } else {
                    f_LoadActorScript(a, &D_8012B994);
                }
                a[0x70] = 2;
                a[6]++;
                break;
            case 1:
                if (g_EventBuryItInTheSand == 0xFF) {
                    *(s16 *)(a + 0x80) = 0x5A;
                    a[0xBF] = 0;
                    *(s16 *)(a + 0x82) = 0xB4;
                    f_LoadActorScript(a, &D_8012B8A8);
                    a[0x70] = 2;
                    a[6] = 3;
                    a[5] = 1;
                } else {
                    a[5] = 0;
                }
                break;
            }
        }
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        break;
    }
    if (a[1] != 0) {
        f_RunActorScriptInterpreter(a);
        f_AdvanceActorAnimationAndStoreCompletion(a);
    }
}

extern u8 D_8012B9F8;
/* Runs Gran placement mode 2 as a one-shot contact conversation and retires the actor after its second
 * script. The exact story transition represented by this placement remains unconfirmed. */
void f_RunGranMode2DepartureSequence(u8 *a) {
    switch (a[5]) {
    case 0:
        if (ANIM_START(a, &D_8012B650)) {
            f_BeginScriptedInteractionAudio(1, 3);
            a[5]++;
        }
        break;
    case 1:
        if (a[0x70] == 0xFF) {
            f_LoadActorScript(a, &D_8012B9F8);
            a[0x70] = 2;
            a[5]++;
        }
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        break;
    case 2:
        if (a[0x70] == 0xFF) {
            a[4] = 2;
        }
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        break;
    }
    if (a[1] != 0) {
        f_RunActorScriptInterpreter(a);
        f_AdvanceActorAnimationAndStoreCompletion(a);
    }
}

s32 func_80120D1C(u8 *a) {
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
void func_8011B8AC(s32 arg0, s8 arg1);
void *func_8011FFFC(void);
static inline void func_80120F70_aim(u8 *a, u8 *e, s32 z, s32 x) {
    u8 *o = g_CurrentScriptActor_s8Array;

    f_StepActorYawTowardAngle(a, (s16)ratan2(*(s16 *)(a + 0x36) - z, x - *(s16 *)(a + 0x2E)), 0x120);
    f_StepActorYawTowardAngle(o, (s16)ratan2(*(s16 *)(o + 0x36) - z, x - *(s16 *)(o + 0x2E)), 0x120);
    f_StepActorYawTowardAngle(e, (s16)ratan2(*(s16 *)(e + 0x36) - z, x - *(s16 *)(e + 0x2E)), 0x120);
}
/* Runs Gran placement mode 3 through a seven-stage scripted scene. It positions Tomba and linked actors,
 * rotates the participants toward one another, consults TrolleyRailRepairCutscene, then retires Gran; the
 * rail-repair label is supported by that state but still needs script-text confirmation. */
void f_RunGranTrolleyRailRepairCutscene(u8 *a) {
    u8 *e = g_Tomba;
    u8 *q;

    switch (a[5]) {
    case 0:
        if (ANIM_START(a, &D_800A3CC0_u8)) {
            a[6] = 0;
            a[5]++;
        }
        break;
    case 1:
        if (a[0x70] == 0xFF) {
            switch (a[6]) {
            case 0:
                f_LoadActorScript(a, &D_8012BBFC);
                a[0x70] = 2;
                break;
            case 1:
                *(s16 *)(e + 0x2E) = 0x2C24;
                *(s16 *)(e + 0x32) = -0xD0C;
                *(s16 *)(e + 0x36) = 0x2EE0;
                *(u8 **)(a + 0x14) = ((u8 *(*)(u8 *, s32))func_8011B8AC)(a, 0);
                f_LoadActorScript(a, &D_8012BCD4);
                a[0x70] = 2;
                break;
            case 2:
                *(u8 **)(a + 0x14) = ((u8 *(*)(u8 *))func_8011FFFC)(a);
                f_LoadActorScript(a, &D_8012BD54);
                a[0x70] = 2;
                break;
            case 3:
                f_LoadActorScript(a, &D_8012BD74);
                a[0x70] = 2;
                break;
            case 4:
                f_LoadActorScript(a, &D_8012BDC4);
                a[0x70] = 2;
                break;
            case 5:
                *(s16 *)(a + 0x80) = 0x1E;
                *(s16 *)(a + 0x82) = 0x3C;
                f_LoadActorScript(a, &D_8012BE74);
                a[0x70] = 2;
                break;
            case 6:
                a[4] = 3;
                break;
            }
            a[6]++;
        } else {
            switch (a[6]) {
            case 2:
            case 3:
                q = *(u8 **)(a + 0x14);
                func_80120F70_aim(a, e, *(s16 *)(q + 0x36), *(s16 *)(q + 0x2E));
                break;
            case 5:
                if (D_800BFA03 < 0xD) {
                    q = *(u8 **)(*(u8 **)(a + 0x14) + 0x10);
                    func_80120F70_aim(a, e, *(s16 *)(q + 0x30), *(s16 *)(q + 0x2C));
                }
                break;
            }
        }
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        break;
    }
    if (a[1] != 0) {
        f_RunActorScriptInterpreter(a);
        f_AdvanceActorAnimationAndStoreCompletion(a);
    }
}

extern u8 D_8012BFA4;
/* Runs Gran placement mode 4 and selects the response portrait/script variant from Bring the Big Sack and
 * Capture Evil Flame Pig event state. */
void f_RunGranLateProgressDialogue(u8 *a) {
    switch (a[5]) {
    case 0:
        if (ANIM_START(a, &D_800A3D08)) {
            a[6] = 0;
            a[5]++;
        }
        break;
    case 1:
        if (a[0x70] == 0xFF) {
            if (a[6] == 0) {
                if (g_GameState.pad1[0x57] == 0) {
                    a[0x7A] = 0x1C;
                } else if (g_GameState.pad1[0x56] != 0xFF) {
                    a[0x7A] = 0x1D;
                } else {
                    a[0x7A] = 0x20;
                }
                f_LoadActorScript(a, &D_8012BFA4);
                a[0x70] = 2;
                a[6]++;
            } else {
                a[5] = 0;
            }
        }
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        break;
    }
    if (a[1] != 0) {
        f_RunActorScriptInterpreter(a);
        f_AdvanceActorAnimationAndStoreCompletion(a);
    }
}

extern u8 D_80129258[];
s32 f_SnapActorToFloorByVerticalSweep(u8 *a);
/* Main Gran lifecycle in Coal-Mining Town. Placement modes and GranProgress2 select the normal, Deliver to
 * Gran, and late-progression script/animation branches. */
void f_UpdateGranActor(u8 *a)
{
    switch (a[4]) {
    case 0:
        if (a[5] == 0) {
            a[5]++;
            break;
        }
        a[5] = 0;
        if (f_InitializeMultiPartActorModel(a, 0xF, g_FileTable[0x5C / 4], D_80129258) != 0) {
            break;
        }
        M2C_FIELD(a, s32 *, 0x3C) = g_FileTable[0x38 / 4];
        f_InitializeActorScript(a, D_80139240_u8Array, D_800A3D18_u8Array);
        a[0x7B] = 4;
        f_SetActorAnimation(a, 4, 0);
        a[0xB] = 0x40;
        a[0] = 9;
        M2C_FIELD(a, s16 *, 0x80) = 0xAA;
        M2C_FIELD(a, s16 *, 0x82) = 0x154;
        M2C_FIELD(a, s16 *, 0x84) = 0xE0;
        M2C_FIELD(a, s16 *, 0x58) = 0;
        M2C_FIELD(a, s16 *, 0x54) = 0;
        M2C_FIELD(a, s16 *, 0x86) = 0x180;
        a[0x2B] = 0;
        a[0x29] = 0;
        switch (a[3]) {
        case 0:
            M2C_FIELD(a, s16 *, 0x56) = 0x400;
            break;
        case 1:
            M2C_FIELD(a, s16 *, 0x56) = 0;
            switch (D_800BF9FA) {
            case 0:
                a[0xBF] = 0;
                break;
            case 1:
                a[0xBF] = 1;
                break;
            }
            f_SpawnGranLinkedActor(a, 0);
            break;
        case 2:
            M2C_FIELD(a, s16 *, 0x56) = 0;
            f_SpawnGranLinkedActor(a, 1);
            break;
        case 3:
            M2C_FIELD(a, s16 *, 0x56) = 0x400;
            f_SetActorAnimation(a, 0xF, 0);
            a[0x7B] = 0;
            break;
        case 4:
            M2C_FIELD(a, s16 *, 0x56) = 0xC00;
            break;
        }
        f_SnapActorToFloorByVerticalSweep(a);
        a[5] = 0;
        a[4]++;
        break;
    case 1:
        switch (a[3]) {
        case 0:
            f_RunGranTabbyHouseDialogue(a);
            break;
        case 1:
            switch (a[0xBF]) {
            case 0:
                f_RunGranEndOfPipeArrivalSequence(a);
                break;
            case 1:
                f_RunGranBuryItInTheSandFollowup(a);
                break;
            }
            break;
        case 2:
            f_RunGranMode2DepartureSequence(a);
            break;
        case 3:
            f_RunGranTrolleyRailRepairCutscene(a);
            break;
        case 4:
            f_RunGranLateProgressDialogue(a);
            break;
        }
        if (a[1] != 0) {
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

s32 func_8012167C(void) {
    u8 *p = PLAYER;

    M2C_FIELD(p, s16 *, 0x58) += 0x190;
    if (M2C_FIELD(p, s16 *, 0x58) >= 0xC00) {
        M2C_FIELD(p, s16 *, 0x58) = 0xC00;
        return 1;
    }
    return 0;
}

s32 func_801216C0(void *arg0) {
    void *temp_v1;

    temp_v1 = M2C_FIELD(arg0, void **, 0x14);
    M2C_FIELD(temp_v1, u16 *, 0x50) = (u16) (M2C_FIELD(temp_v1, u16 *, 0x50) - 0x96);
    return 1;
}

extern s8 g_CameraYaw[];
extern void *g_SpawnedPickup_voidPtr;
s32 func_801216E0(s32 arg0) {
    u8 temp_v1;
    void *temp_a0;
    void *temp_v0;

    temp_v1 = M2C_FIELD(arg0, u8 *, 0x78);
    switch (temp_v1) {                              /* irregular */
    case 0:
        temp_v0 = f_SpawnAreaLinkedItemPickupActor(arg0, 0x17);
        M2C_FIELD(arg0, void **, 0x14) = temp_v0;
        g_SpawnedPickup_voidPtr = temp_v0;
        temp_a0 = M2C_FIELD(arg0, void **, 0x14);
        if (temp_a0 != NULL) {
            M2C_FIELD(temp_a0, s16 *, 0x60) = 0x60;
            M2C_FIELD(temp_a0, s16 *, 0x62) = 0x78;
            M2C_FIELD(temp_a0, s8 *, 0x5E) = 1;
            M2C_FIELD(temp_a0, u8 *, 0x5F) = (u8) (M2C_FIELD(temp_a0, u8 *, 0x5F) | 1);
            M2C_FIELD(arg0, u8 *, 0x78) = (u8) (M2C_FIELD(arg0, u8 *, 0x78) + 1);
        }
        return 0;
    case 1:
        M2C_FIELD(M2C_FIELD(arg0, void **, 0x14), s16 *, 0x56) = (s16) (-(s32) *((u16 *)g_CameraYaw) & 0xFFF);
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
void f_InitializeWheresMySonAndGetwellPlantActor(u8 *a) {
    s32 r;

    *(s32 *)(a + 0x3C) = g_FileTableEntry14;
    if (a[3] == 1) {
        if (g_EventWheresMySon != 0xFF) {
            a[0x5E] = 3;
        } else {
            a[0x5E] = 5;
        }
        if (f_InitializeMultiPartActorModel(a, 0xF, g_FileTableEntry24, D_801292D0) != 0) {
            return;
        }
        f_InitializeActorScript(a, D_80139240_u8Array, D_800A3CD0);
        f_SetActorAnimation(a, 0, 0);
        *(s16 *)(a + 0x56) = 0x600;
    } else {
        if (g_GameState.pad1[0x9D] == 0xFF) {
            a[0x5E] = 4;
        } else if (g_GameState.pad1[0x9E] == 0xFF) {
            a[0x5E] = 2;
        } else if (g_GameState.pad1[0x9D] != 0) {
            a[0x5E] = 1;
        } else {
            a[0x5E] = 0;
        }
        if (a[0x5E] < 2) {
            r = f_InitializeMultiPartActorModel(a, 0xF, g_FileTableEntry26, D_801293C8);
        } else {
            r = f_InitializeMultiPartActorModel(a, 0xF, g_FileTableEntry25, D_801293C8);
        }
        if (r != 0) {
            return;
        }
        f_InitializeActorScript(a, D_80139240_u8Array, D_800A3CD0);
        f_SetActorAnimation(a, 0x23, 0);
        *(s16 *)(a + 0x56) = 0;
    }
    a[0xB] = 0x40;
    a[0] = 9;
    *(s16 *)(a + 0x54) = 0;
    *(s16 *)(a + 0x58) = 0;
    *(s16 *)(a + 0x80) = 0x78;
    *(s16 *)(a + 0x82) = 0xF0;
    *(s16 *)(a + 0x84) = 0x78;
    *(s16 *)(a + 0x86) = 0xF0;
    a[0x2B] = 0;
    a[0x29] = 0;
    a[4]++;
}

extern void *D_8012C248[];
extern u8 D_800BF9DA;
extern u8 D_8012BFC8[];
/* Selects and starts the shared NPC dialogue branch, coordinating the Getwell Plant progress handoff and
 * behavior-specific scripts. */
void f_BeginWheresMySonOrGetwellPlantDialogue(u8 *a) {
    u8 *g;

    if (a[0x2B] == 3) {
        switch (a[0x5E]) {
        case 2:
            D_800BF9DA = 1;
        case 0:
            f_LoadActorScript(a, D_8012BFC8);
            a[0x70] = 1;
            a[5] = 1;
            break;
        case 1:
        case 4:
        case 5:
            f_LoadActorScript(a, D_800A3CC0);
            a[0x70] = 1;
            a[5] = 1;
            break;
        case 3:
            f_LoadActorScript(a, D_8012C248[a[0x5E]]);
            a[0x70] = 1;
            a[5] = 2;
            D_800BF9DA = 2;
            break;
        default:
            a[0x70] = 1;
            a[5] = 1;
            break;
        }
    } else {
        g = (u8 *)&g_GameState;
        if (g[0x16A] == 1) {
            f_LoadActorScript(a, D_8012C248[a[0x5E]]);
            a[0x70] = 1;
            a[5] = 2;
            g[0x16A] = 2;
        } else if (g[0x16A] == 2) {
            f_LoadActorScript(a, D_8012BFC8);
            a[0x70] = 1;
            a[5] = 1;
        }
    }
}

void f_LoadWheresMySonOrGetwellPlantResponseScript(u8 *a);
void f_CompleteWheresMySonOrGetwellPlantResponse(u8 *a);
/* Main lifecycle for the shared Coal-Mining Town actor used by Where's My Son and Getwell Plant Heals Wounds
 * placement modes. */
void f_UpdateWheresMySonAndGetwellPlantActor(u8 *a) {
    switch (a[4]) {
    case 0:
        f_InitializeWheresMySonAndGetwellPlantActor(a);
        break;
    case 1:
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        f_RunActorScriptInterpreter(a);
        f_AdvanceActorAnimationAndStoreCompletion(a);
        switch (a[5]) {
        case 0:
            f_BeginWheresMySonOrGetwellPlantDialogue(a);
            break;
        case 1:
            f_LoadWheresMySonOrGetwellPlantResponseScript(a);
            break;
        case 2:
            f_CompleteWheresMySonOrGetwellPlantResponse(a);
            break;
        }
        f_UpdateActorScaledOffsetModelTransforms(a);
        a[0x2B] = 0;
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

/* Loads the response script indexed by pickup behavior for the shared Where's My Son / Getwell Plant actor,
 * then advances the interaction to its completion phase. */
void f_LoadWheresMySonOrGetwellPlantResponseScript(u8 *a)
{
    if (a[0x71] == 0xFF) {
        f_LoadActorScript(a, D_8012C248[a[0x5E]]);
        a[0x70] = 1;
        a[5] = 2;
    }
}

/* Completes the shared Where's My Son / Getwell Plant response state, advances or clears its behavior phase,
 * resets GetwellPlantProgressUnknown for behavior 3, and returns the interaction to idle. */
void f_CompleteWheresMySonOrGetwellPlantResponse(u8 *a) {
    if (a[0x71] == 0xFF) {
        switch (a[0x5E]) {
        case 3:
            D_800BF9DA = 0;
        case 2:
            a[0x5E] += 2;
            break;
        case 0:
            a[0x5E] = 1;
            break;
        }
        a[5] = 0;
    }
}

extern u8 D_801291D8[];
extern u8 D_8012C278;
void func_80121C74(u8 *a) {
    if (f_InitializeMultiPartActorModel(a, 0x10, g_FileTable[0x58 / 4], D_801291D8) == 0) {
        { s32 i = a[9] - 1; f_SetActorPartModel(*(u8 **)(a + (i << 2) + 0xC0), 0x1B, 5); }
        *(s32 *)(a + 0x3C) = g_FileTable[0x38 / 4];
        f_InitializeActorScript(a, D_80139240_u8Array, &D_8012C278);
        f_SetActorAnimation(a, 3, 0);
        *(s16 *)(a + 0x56) = 0x800;
        a[0] = 9;
        *(s16 *)(a + 0x80) = 0xAA;
        *(s16 *)(a + 0x82) = 0x154;
        *(s16 *)(a + 0x84) = 0x78;
        *(s16 *)(a + 0x86) = 0xF0;
        *(s16 *)(a + 0x54) = 0;
        *(s16 *)(a + 0x58) = 0;
        a[0xB] = 0;
        a[0x2B] = 0;
        a[0x29] = 0;
        *(s16 *)(a + 0x40) = 0x1E;
        a[4]++;
        if (g_GameState.pad1[0x94] == 0xFF) {
            a[0x5E] = 3;
        } else if (g_GameState.pad1[0x1AD] != 0) {
            a[0x5E] = 1;
        } else {
            a[0x5E] = 0;
        }
    }
}

extern u8 D_8012C298;
s32 func_801222DC(u8 *a);
u8 *f_SpawnAreaLinkedItemPickupActor();
void func_80121DA4(u8 *a) {
    u8 *g;
    u8 *p;

    switch (a[0x2B]) {
    case 2:
        g = g_SceneState_u8Array;
        if (g[2] == 1 && func_801222DC(a)) {
            p = f_SpawnAreaLinkedItemPickupActor(a, g[3]);
            *(u8 **)(g + 0x3C) = p;
            if (p != NULL) {
                p[0x5E] = 0;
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
void func_801221EC(void *arg0);
void func_80122264(void *arg0);
void func_80121ED8(u8 *a) {
    if (a[0x71] == 0xFF) {
        switch (a[0x5E]) {
        case 0:
            D_800BFA1E = 1;
        case 2:
            a[0x5E]++;
            break;
        case 1:
        case 3:
            break;
        default:
            f_AddItemWithoutMessage(*(s16 *)(a + 0x60), 1);
            if (g_GameState.pad1[0x94] == 0xFF) {
                a[0x5E] = 3;
            } else {
                g_GameState.pad1[0x1AD] = 1;
                a[0x5E] = 1;
            }
            break;
        }
        f_LoadActorScript(a, &D_8012C278);
        *(s16 *)(a + 0x80) = 0xAA;
        *(s16 *)(a + 0x82) = 0x154;
        a[5] = 0;
        a[6] = 0;
    } else if (a[0x71] == 0) {
        a[0x70] = 1;
        a[6]++;
    }
    switch (a[0x5E]) {
    case 0:
        if (a[6] == 0) {
            func_801221EC(a);
        }
        break;
    case 2:
        if (a[6] == 1) {
            func_80122264(a);
        }
        break;
    }
}

void func_80122030(u8 *a) {
    switch (a[4]) {
    case 0:
        func_80121C74(a);
        break;
    case 1:
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        f_RunActorScriptInterpreter(a);
        f_AdvanceActorAnimationAndStoreCompletion(a);
        switch (a[5]) {
        case 0:
            func_80121DA4(a);
            break;
        case 1:
            func_80122140(a);
            break;
        case 2:
            func_80121ED8(a);
            break;
        }
        f_UpdateActorScaledOffsetModelTransforms(a);
        a[0x2B] = 0;
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void func_80122140(u8 *a) {
    if (a[0x71] == 0xFF) {
        f_LoadActorScript(a, D_8012C580[a[0x5E]]);
        a[0x70] = 1;
        M2C_FIELD(a, s16 *, 0x40) = 1;
        a[5] = 2;
        a[6] = 0;
    }
}

s32 func_801221A8(void) {
    u8 *p = PLAYER;

    if (p != NULL) {
        p[5] = 1;
        M2C_FIELD(p, s16 *, 0x2E) = 0x22C4;
        M2C_FIELD(p, s16 *, 0x32) = -0xAF0;
        M2C_FIELD(p, s16 *, 0x60) = 0;
        M2C_FIELD(p, s16 *, 0x36) = 0x1EBE;
        return 1;
    }
    return 0;
}

void func_801221EC(void *arg0) {
    if (M2C_FIELD(arg0, s16 *, 0x40) != 0) {
        if (M2C_FIELD(M2C_FIELD(arg0, void **, 0x38), u16 *, 4) != 0) {
            f_PlaySoundEffect(0xA, -3, 0);
            M2C_FIELD(arg0, s16 *, 0x40) = 0;
        }
    } else if (M2C_FIELD(M2C_FIELD(arg0, void **, 0x38), u16 *, 4) == 0) {
        M2C_FIELD(arg0, s16 *, 0x40) = 1;
    }
}

void func_80122264(void *arg0) {
    if (M2C_FIELD(arg0, s16 *, 0x40) != 0) {
        if (M2C_FIELD(M2C_FIELD(arg0, void **, 0x38), u16 *, 2) != 0) {
            f_PlaySoundEffect(0x33, 0xC, 0);
            M2C_FIELD(arg0, s16 *, 0x40) = 0;
        }
    } else if (M2C_FIELD(M2C_FIELD(arg0, void **, 0x38), u16 *, 2) == 0) {
        M2C_FIELD(arg0, s16 *, 0x40) = 1;
    }
}

s32 func_801222DC(u8 *a) {
    u8 *g = g_SceneState_u8Array;

    M2C_FIELD(a, s16 *, 0x60) = g[3];
    switch (g[3]) {
    case 0x7B:
        a[0x5E] = 2;
        M2C_FIELD(a, s16 *, 0x60) = 0x66;
        break;
    case 0x78:
        a[0x5E] = 2;
        M2C_FIELD(a, s16 *, 0x60) = 0x67;
        break;
    case 0x7E:
        a[0x5E] = 2;
        M2C_FIELD(a, s16 *, 0x60) = 0x68;
        break;
    case 0x79:
        a[0x5E] = 4;
        break;
    case 0x7A:
        a[0x5E] = 5;
        break;
    case 0x77:
        a[0x5E] = 6;
        break;
    case 0x7C:
        a[0x5E] = 7;
        break;
    case 0x7D:
        a[0x5E] = 8;
        break;
    default:
        M2C_FIELD(a, s16 *, 0x60) = -1;
        return 0;
    }
    return 1;
}

s32 func_801223B4(u8 *a) {
    u8 *p = f_SpawnAreaLinkedItemPickupActor(a, M2C_FIELD(a, s16 *, 0x60));

    PLAYER = p;
    if (p != NULL) {
        p[0x5E] = 2;
        p[0x5F] |= 1;
        return 1;
    }
    return 0;
}

extern u8 D_8012C67C[];
void func_80122404(u8 *a) {
    s32 s;
    s32 one;
    u8 k;

    if (g_InsideWeaponlessInterior == 0) {
        a[4] = 3;
        return;
    }
    s = a[5];
    one = 1;
    switch (s) {
    case 0:
        k = D_8012C67C[0];
        *(u8 **)(a + 0x14) = D_8012C67C;
        a[0x7B] = 0xF;
        a[0x5F] = k;
        a[5]++;
    case 1:
        if (!f_TestAndQueueActorForRender(a)) {
            break;
        }
        f_AdvanceActorSkeletalAnimation(a);
        if (g_ScriptedInteractionMode != 0) {
            break;
        }
        if (!(a[0x2B] & 2)) {
            a[6] = 0;
            a[5] = 3;
        }
        if (a[0x2B] == 3) {
            f_BeginScriptedInteractionAudio(1, 1);
            a[6] = 0;
            a[5]++;
        }
        break;
    case 2:
        if (f_RunTabbyHouseResidentConversation(a)) {
            a[5] = one;
        }
        break;
    case 3:
        if (!f_TestAndQueueActorForRender(a)) {
            break;
        }
        f_AdvanceActorSkeletalAnimation(a);
        if ((a[0x2B] & 2) || g_ScriptedInteractionMode != 0) {
            if (a[0x46] != 0x14) {
                f_SetActorAnimationIfChanged(a, a[0x7B], 4);
            }
            a[5] = one;
            break;
        }
        f_UpdateA02BoundedNpcWander(a);
        if (a[6] == 3 && !(g_FrameCounter & 0x1F) && !(rand() & 3)) {
            f_SetActorAnimationIfChanged(a, 0x14, 4);
        }
        break;
    }
}

extern u8 D_8012C690;
void func_801225EC(u8 *a) {
    switch (a[5]) {
    case 0:
        if (f_TestAndQueueActorForRender(a) && a[0x2B] == 3) {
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
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            if (a[6] == 0) {
                if (g_GameState.pad1[0xB4] != 0xFF) {
                    a[0x7A] = 0x1E;
                } else if (g_GameState.pad1[0x56] != g_GameState.pad1[0xB4]) {
                    a[0x7A] = 0x1F;
                } else {
                    a[0x7A] = 0x21;
                }
                f_LoadActorScript(a, &D_8012C690);
                a[0x70] = 2;
                a[6]++;
            } else {
                a[5] = 0;
            }
        }
        break;
    }
    if (a[1] != 0) {
        f_AdvanceActorAnimationAndStoreCompletion(a);
    }
}

extern u8 D_80129348[];
extern u8 D_8012C5A4[];
s32 f_SnapActorToFloorByVerticalSweep(u8 *a);
void func_80122728(u8 *a)
{
    switch (a[4]) {
    case 0:
        if (a[5] == 0) {
            a[5]++;
            break;
        }
        a[5] = 0;
        if (f_InitializeMultiPartActorModel(a, 0xF, g_FileTable[0x48 / 4], D_80129348) != 0) {
            break;
        }
        M2C_FIELD(a, s32 *, 0x3C) = g_FileTable[0x38 / 4];
        f_InitializeActorScript(a, D_80139240_u8Array, D_800A3D18_u8Array);
        a[0xB] = 0x40;
        a[0] = 9;
        M2C_FIELD(a, s16 *, 0x80) = 0xAA;
        M2C_FIELD(a, s16 *, 0x82) = 0x154;
        M2C_FIELD(a, s16 *, 0x84) = 0x90;
        M2C_FIELD(a, s16 *, 0x86) = 0xF0;
        a[0x2B] = 0;
        a[0x29] = 0;
        M2C_FIELD(a, s16 *, 0x58) = 0;
        M2C_FIELD(a, s16 *, 0x56) = 0;
        M2C_FIELD(a, s16 *, 0x54) = 0;
        switch (a[3]) {
        case 0:
            M2C_FIELD(a, s32 *, 0x2C) = 0x266A0000;
            M2C_FIELD(a, s32 *, 0x30) = 0xF8F80000;
            M2C_FIELD(a, s32 *, 0x34) = 0x28DE0000;
            a[0x7B] = 0;
            M2C_FIELD(a, s16 *, 0x56) = 0x400;
            break;
        case 1:
            a[0x7B] = 0xF;
            M2C_FIELD(a, s16 *, 0x56) = 0x400;
            break;
        case 2:
            a[0x7B] = 0;
            M2C_FIELD(a, s16 *, 0x56) = 0xC00;
            break;
        }
        f_SnapActorToFloorByVerticalSweep(a);
        f_SetActorAnimation(a, a[0x7B], 0);
        a[4]++;
        break;
    case 1:
        switch (a[3]) {
        case 0:
            switch (a[5]) {
            case 0:
                f_LoadActorScript(a, D_8012C5A4);
                a[0x70] = 2;
                a[5]++;
                break;
            case 1:
                if (a[0x70] == 0xFF) {
                    a[3] = 1;
                    a[5] = 0;
                }
                break;
            }
            a[1] = 1;
            f_QueueClass2Or9ActorForRender(a);
            f_RunActorScriptInterpreter(a);
            f_AdvanceActorAnimationAndStoreCompletion(a);
            break;
        case 1:
            func_80122404(a);
            break;
        case 2:
            func_801225EC(a);
            break;
        }
        if (a[1] != 0) {
            f_UpdateActorScaledOffsetModelTransforms(a);
        }
        a[0x2B] = 0;
        a[0x29] = 0;
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void func_80122728();
void func_801229D4(s32 arg0, s8 arg1) {
    void *temp_v0;

    temp_v0 = f_AllocateActorRecordByType(3, 9, 0);
    M2C_FIELD(temp_v0, s8 *, 2) = 0x1D;
    M2C_FIELD(temp_v0, s8 *, 3) = arg1;
    M2C_FIELD(temp_v0, M2C_UNK **, 0x1C) = (M2C_UNK *)func_80122728;
    M2C_FIELD(temp_v0, u8 *, 0x28) = (u8) (M2C_FIELD(temp_v0, u8 *, 0x28) | 0x80);
}

s32 func_80122A28(u8 *a) {
    u8 *t = g_CurrentScriptActor_s8Array;
    s16 v[6];

    switch (a[0x78]) {
    case 0:
        v[1] = 0x24A4;
        v[3] = M2C_FIELD(t, s16 *, 0x32);
        v[5] = M2C_FIELD(t, s16 *, 0x36);
        f_SetScriptActorInteractionOffset(a, 1, v);
        f_SetCurrentScriptActorMode(3);
        a[0x78]++;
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
void func_80122AC4(u8 *a) {
    s32 s = a[4];
    u8 *p;
    s32 i;
    s32 d;
    s32 e;
    V2AC4 v;
    s32 k;

    switch (s) {
    case 0:
        if (g_EventRemoveAllTheCappers != 0xFF) {
            a[4] = 3;
            break;
        }
        a[0xB] = 0x11;
        M2C_FIELD(a, s16 *, 0x7A) = 0x1000;
        M2C_FIELD(a, s16 *, 0x7C) = 0xFFF;
        M2C_FIELD(a, s16 *, 0x7E) = 0x1000;
        a[8] = 0xD0;
        a[4] = 1;
        a[0xD] = 0;
        M2C_FIELD(a, s16 *, 0x5C) = 0;
        M2C_FIELD(a, s16 *, 0x54) = 0;
        M2C_FIELD(a, s16 *, 0x56) = 0;
        M2C_FIELD(a, s16 *, 0x58) = 0;
        a[0x47] = 0;
        M2C_FIELD(a, s16 *, 0x80) = 0x50;
        M2C_FIELD(a, s16 *, 0x82) = 0xA0;
        M2C_FIELD(a, s16 *, 0x84) = 0x50;
        M2C_FIELD(a, s16 *, 0x86) = 0x50;
        M2C_FIELD(a, void **, 0x3C) = g_FileTableEntry10;
        f_StartActorTimedFrameSequence(a, D_80139100, 0x15);
        M2C_FIELD(a, s16 *, 0x42) = 0xA;
        break;
    case 1:
        if (a[3] == 0) {
            if (a[5] == 0) {
                M2C_FIELD(a, u16 *, 0x40) = D_8012C6A8[rand() & 3];
                a[5]++;
                break;
            }
            if (--M2C_FIELD(a, s16 *, 0x40) == 0) {
                a[5] = 0;
                p = f_AllocateActor(a, 0, 2, 0x1F);
                if (p != NULL) {
                    p[0] = s;
                    M2C_FIELD(p, u16 *, 0x2E) = M2C_FIELD(a, u16 *, 0x2E);
                    M2C_FIELD(p, u16 *, 0x32) = M2C_FIELD(a, u16 *, 0x32);
                    M2C_FIELD(p, u16 *, 0x36) = M2C_FIELD(a, u16 *, 0x36);
                    p[3] = s;
                    M2C_FIELD(p, void **, 0x1C) = func_80122AC4;
                }
            }
            break;
        }
        switch (a[5]) {
        case 0:
            M2C_FIELD(a, s16 *, 0x36) -= M2C_FIELD(a, s16 *, 0x42);
            if (M2C_FIELD(a, s16 *, 0x36) < 0x3622) {
                a[0x29] = 0;
                M2C_FIELD(a, s16 *, 0x44) = 0;
                a[5]++;
            }
            break;
        case 1:
            f_AdvanceActorTimedFrameSequence(a);
            if (M2C_FIELD(a, s16 *, 0x42) != 0) {
                M2C_FIELD(a, s16 *, 0x36) -= M2C_FIELD(a, s16 *, 0x42);
                M2C_FIELD(a, s16 *, 0x42)--;
            }
            M2C_FIELD(a, s16 *, 0x44) += 0x300;
            if (M2C_FIELD(a, s16 *, 0x44) > 0x3000) {
                M2C_FIELD(a, s16 *, 0x44) = 0x3000;
            }
            M2C_FIELD(a, s32 *, 0x30) += M2C_FIELD(a, s16 *, 0x44) << 8;
            if (M2C_FIELD(a, s16 *, 0x7C) < 0x1800) {
                M2C_FIELD(a, s16 *, 0x7C) += 0x66;
            }
            func_80111FB4(a);
            if (f_TestActorGroundContactAtCurrentPosition(a) != 0) {
                i = 0;
                M2C_FIELD(a, s16 *, 0x56) = 0;
                do {
                    i++;
                    d = (rcos(M2C_FIELD(a, s16 *, 0x56)) * 0x46) >> 12;
                    e = rsin(M2C_FIELD(a, s16 *, 0x56));
                    M2C_FIELD(a, s16 *, 0x56) += 0x400;
                    v.x = M2C_FIELD(a, s16 *, 0x2E) + d;
                    v.y = M2C_FIELD(a, s16 *, 0x32);
                    v.z = M2C_FIELD(a, s16 *, 0x36) - ((e * 0x46) >> 12);
                    f_SpawnTransientEffectAtFixedPosition(0, &v, -0x5A);
                } while (i < 4);
                M2C_FIELD(a, s16 *, 0x40) = 8;
                a[5]++;
            }
            break;
        case 2:
            f_AdvanceActorTimedFrameSequence(a);
            if (--M2C_FIELD(a, s16 *, 0x40) == 0) {
                a[4] = 3;
            }
            M2C_FIELD(a, s16 *, 0x7A) -= 0x100;
            M2C_FIELD(a, s16 *, 0x7C) -= 0xCC;
            M2C_FIELD(a, s16 *, 0x7E) -= 0xCC;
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

void func_80122EA8(u8 *a) {
    s16 v[6];
    s32 i;
    s32 s, c;

    i = 0;
    M2C_FIELD(a, s16 *, 0x56) = 0;
    do {
        i++;
        s = (rcos(M2C_FIELD(a, s16 *, 0x56)) * 70) >> 12;
        c = rsin(M2C_FIELD(a, s16 *, 0x56));
        M2C_FIELD(a, s16 *, 0x56) += 0x400;
        v[1] = M2C_FIELD(a, s16 *, 0x2E) + s;
        v[3] = M2C_FIELD(a, s16 *, 0x32);
        v[5] = M2C_FIELD(a, s16 *, 0x36) - ((c * 70) >> 12);
        f_SpawnTransientEffectAtFixedPosition(0, v, -0x5A);
    } while (i < 4);
}

#define S32(o) (*(s32 *)(a + (o)))
void func_80122F6C(u8 *a) {
    switch (a[5]) {
    case 0:
        W16(0x44) += 0x180;
        if (I16(0x44) > 0x1800) {
            W16(0x44) = 0x1800;
        }
        S32(0x30) += I16(0x44) << 8;
        W16(0x2E) += W16(0x4E);
        W16(0x32) += W16(0x50);
        if (--I16(0x40) == 0) {
            W16(0x2E) = 0x13F6;
            I16(0x32) = -0xD42;
            f_SpawnTransientEffectAtFixedPosition(0, a + 0x2C, 0);
            a[8] = 0xD0;
            a[5]++;
        }
        break;
    case 1:
        W16(0x36) -= W16(0x42);
        if (I16(0x36) < 0x24FD) {
            a[0x29] = 0;
            W16(0x42) = 10;
            W16(0x44) = 0;
            a[5]++;
        }
        break;
    case 2:
        f_AdvanceActorTimedFrameSequence(a);
        W16(0x36) -= W16(0x42);
        W16(0x44) += 0x300;
        if (I16(0x44) > 0x3000) {
            W16(0x44) = 0x3000;
        }
        S32(0x30) += I16(0x44) << 8;
        if (I16(0x32) >= -0xC39) {
            I16(0x32) = -0xC3A;
            W16(0x42) = 0xF;
            a[5]++;
        }
        break;
    case 3:
        W16(0x32) += (rsin(0x133) * I16(0x42)) >> 12;
        W16(0x2E) -= (rcos(0x133) * I16(0x42)) >> 12;
        if (I16(0x2E) < 0x10E0) {
            W16(0x42) = 5;
            W16(0x44) = 0;
            a[8] = 0;
            a[0x5E] = 1;
            a[5]++;
        }
        break;
    case 4:
        if (I16(0x42) != 0) {
            W16(0x2E) -= W16(0x42);
            W16(0x42)--;
        }
        W16(0x44) += 0x300;
        if (I16(0x44) > 0x3000) {
            W16(0x44) = 0x3000;
        }
        S32(0x30) += I16(0x44) << 8;
        if (I16(0x32) >= -0x64B) {
            W16(0x44) = 0;
            W16(0x40) = 8;
            a[5]++;
        }
        break;
    case 5:
        f_AdvanceActorTimedFrameSequence(a);
        if (--I16(0x40) == 0) {
            if (a[3] == 1) {
                g_SpawnedPickup = 0;
            }
            a[4] = 3;
        }
        W16(0x7A) -= 0x100;
        W16(0x7C) -= 0xCC;
        W16(0x7E) -= 0xCC;
        break;
    }
}

void func_8012328C(u8 *a)
{
    u8 *p;

    switch (a[5]) {
    case 0:
        W16(0x44) += 0x300;
        if (I16(0x44) > 0x3000) {
            I16(0x44) = 0x3000;
        }
        *(s32 *)(a + 0x30) += I16(0x44) << 8;
        if (I16(0x32) >= -0x98C) {
            I16(0x32) = -0x98D;
            p = f_SpawnTransientEffectAtFixedPosition(0, a + 0x2C, 0);
            p[0x28] |= 0x80;
            a[5]++;
        }
        break;
    case 1:
        W16(0x2E) += W16(0x42);
        if (I16(0x2E) >= 0x2309) {
            a[0x29] = 0;
            I16(0x44) = 0;
            a[5]++;
        }
        break;
    case 2:
        W16(0x36) -= W16(0x42);
        if (I16(0x36) < 0x2968) {
            a[0x29] = 0;
            I16(0x44) = 0;
            a[5]++;
        }
        break;
    case 3:
        W16(0x36) -= W16(0x42);
        if (I16(0x42) != 0) {
            W16(0x42)--;
        }
        W16(0x44) += 0x300;
        if (I16(0x44) > 0x3000) {
            I16(0x44) = 0x3000;
        }
        *(s32 *)(a + 0x30) += I16(0x44) << 8;
        if (I16(0x32) >= -0x8B0) {
            a[0x29] = 0;
            I16(0x44) = 0;
            a[4] = 3;
            a[5]++;
        }
        break;
    }
}

void func_80123470(u8 *a) {
    switch (a[4]) {
    case 0:
        a[0xB] = 0x11;
        M2C_FIELD(a, s16 *, 0x7A) = 0x1000;
        M2C_FIELD(a, s16 *, 0x7C) = 0x1000;
        M2C_FIELD(a, s16 *, 0x7E) = 0x1000;
        M2C_FIELD(a, s16 *, 0x80) = 0x32;
        M2C_FIELD(a, s16 *, 0x82) = 0x64;
        M2C_FIELD(a, s16 *, 0x84) = 0x50;
        M2C_FIELD(a, s16 *, 0x86) = 0x50;
        a[4] = 1;
        a[0xD] = 0;
        M2C_FIELD(a, s16 *, 0x5C) = 0;
        M2C_FIELD(a, s16 *, 0x54) = 0;
        M2C_FIELD(a, s16 *, 0x56) = 0;
        M2C_FIELD(a, s16 *, 0x58) = 0;
        a[0x47] = 0;
        a[8] = 0;
        a[0x5E] = 0;
        M2C_FIELD(a, void **, 0x3C) = g_FileTableEntry10;
        switch (a[3]) {
        case 0:
            M2C_FIELD(a, s16 *, 0x2E) = 0x1270;
            M2C_FIELD(a, s16 *, 0x32) = -0xC80;
            M2C_FIELD(a, s16 *, 0x36) = 0x33B8;
            f_StartActorTimedFrameSequence(a, D_80139100, 0x17);
            break;
        case 1:
            M2C_FIELD(a, s16 *, 0x2E) = 0x1270;
            M2C_FIELD(a, s16 *, 0x32) = -0xC80;
            M2C_FIELD(a, s16 *, 0x36) = 0x33B8;
            f_StartActorTimedFrameSequence(a, D_80139100, 4);
            break;
        case 2:
            M2C_FIELD(a, s16 *, 0x2E) = 0x1F57;
            M2C_FIELD(a, s16 *, 0x32) = -0xD98;
            M2C_FIELD(a, s16 *, 0x36) = 0x2B3F;
            f_StartActorTimedFrameSequence(a, D_80139100, 0x17);
            break;
        }
        M2C_FIELD(a, s16 *, 0x42) = 0xE;
        M2C_FIELD(a, s16 *, 0x40) = 0x20;
        M2C_FIELD(a, s16 *, 0x44) = -0x1800;
        M2C_FIELD(a, s16 *, 0x4E) = (0x13F6 - M2C_FIELD(a, s16 *, 0x2E)) / 30;
        M2C_FIELD(a, s16 *, 0x50) = (-0xD52 - M2C_FIELD(a, s16 *, 0x32)) / 30;
        break;
    case 1:
        switch (a[3]) {
        case 0:
        case 1:
            func_80122F6C(a);
            break;
        case 2:
            if (g_InsideWeaponlessInterior == 0) {
                a[4] = 3;
                return;
            }
            func_8012328C(a);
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

void func_801236C8(u8 *a) {
    *(s32 *)(a + 0x3C) = g_FileTable[0x38 / 4];
    if (f_InitializeMultiPartActorModel(a, 0x10, g_FileTable[0x50 / 4], D_80129158) == 0) {
        f_SetActorPartModel(*(u8 **)(a + 0xC4), 0x14, 0x10);
        { s32 i = a[9] - 1; *(s32 *)(*(u8 **)(a + (i << 2) + 0xC0) + 0x40) = 0; }
        f_InitializeActorScript(a, D_80139240_u8Array, D_800A3CD0);
        f_SetActorAnimation(a, 0x13, 0);
        if (g_GameState.pad1[0x8E] == 0xFF) {
            f_SetActorAnimation(a, 2, 0);
            a[0x5E] = 4;
        } else if (g_GameState.pad1[0x8D] == 0xFF) {
            a[3] = 1;
            if (g_GameState.itemCounts[0x4A] != 0) {
                a[0x5E] = 3;
            } else {
                a[0x5E] = 2;
            }
        } else if ((g_GameState.pad1[0x8D] & 2) && g_GameState.itemCounts[0x4B] != 0) {
            a[0x5E] = 1;
        } else {
            a[0x5E] = 0;
        }
        a[0] = 9;
        *(s16 *)(a + 0x80) = 0xAA;
        *(s16 *)(a + 0x82) = 0x154;
        *(s16 *)(a + 0x84) = 0xC8;
        *(s16 *)(a + 0x54) = 0;
        *(s16 *)(a + 0x56) = 0;
        *(s16 *)(a + 0x58) = 0;
        a[0xB] = 0;
        *(s16 *)(a + 0x86) = 0x168;
        a[0x2B] = 0;
        a[0x29] = 0;
        a[4]++;
    }
}

extern u8 D_8012C8BC;
extern u8 D_8012C6BC;
void func_8012383C(u8 *a) {
    u8 *p;

    switch (a[0x2B]) {
    case 2:
        if (g_SceneState_u8Array[2] == 1 && (g_SceneState_u8Array[3] == 0x80 || g_SceneState_u8Array[3] == 0x92 || g_SceneState_u8Array[3] == 0x7F)) {
            *(s16 *)(a + 0x60) = g_SceneState_u8Array[3];
            p = f_SpawnAreaLinkedItemPickupActor(a, g_SceneState_u8Array[3]);
            *(u8 **)(g_SceneState_u8Array + 0x3C) = p;
            if (p != NULL) {
                p[0x5E] = 0;
            }
            f_LoadActorScript(a, &D_8012C8BC);
            a[0x70] = 1;
            a[5] = 4;
        }
        break;
    case 3:
        f_SetActorAnimationIfChanged(a, 2, 8);
        if (a[0x5E] == 4) {
            f_LoadActorScript(a, &D_800A3D08);
        } else {
            if (a[0x5E] == 3) {
                f_BeginScriptedInteractionAudio(1, 3);
            } else {
                f_BeginScriptedInteractionAudio(1, 1);
            }
            f_LoadActorScript(a, &D_8012C6BC);
        }
        a[0x70] = 1;
        a[5] = 1;
        break;
    }
}

extern u8 D_800BFAFE;
extern void *D_8012C914_voidPtrArray[];
void func_80123DA4(void *arg0);
void func_8012396C(u8 *a) {
    s32 n = 0;

    if (a[0x71] == 0xFF) {
        switch (a[0x5E]) {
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
                a[0x5E] = 2;
                a[3] = 1;
            }
            break;
        case 3:
            a[0x5E] = 4;
            a[3] = 0;
            break;
        }
        if (n != 0) {
            a[0x5E] += n;
            f_LoadActorScript(a, D_8012C914_voidPtrArray[a[0x5E]]);
        } else {
            f_LoadActorScript(a, D_800A3E58);
            a[5] = 3;
        }
        a[6] = 0;
        a[0x70] = 1;
    } else if (a[0x71] == 0) {
        a[0x70] = 1;
        a[6]++;
    }
    switch (a[0x5E]) {
    case 1:
        if (a[6] == 1 && g_SpawnedPickup_u8Ptr != 0) {
            *(s16 *)(g_SpawnedPickup_u8Ptr + 0x56) = 0xC00;
            a[6]++;
        }
        break;
    case 3:
        switch (a[6]) {
        case 1:
            f_AdvanceActorAnimationAndStoreCompletion(a);
            if (a[0x46] == 0x17) {
                func_80123DA4(a);
            }
            break;
        case 3: {
            u8 *g = g_SceneState_u8Array;
            (*(u8 **)(g + 0x3C))[0x5F] |= 1;
            *(s16 *)(*(u8 **)(g + 0x3C) + 0x62) = 0x20;
        }
            a[6]++;
        case 4:
            *(u16 *)(g_SpawnedPickup_u8Ptr + 0x56) = *(u16 *)(a + 0x56);
            break;
        }
        break;
    }
}

void func_80123CD8(u8 *a);
void func_80123D38(void *arg0);
void func_80123D54(void *arg0);
void func_80123BB8(u8 *a) {
    switch (a[4]) {
    case 0:
        func_801236C8(a);
        break;
    case 1:
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        f_RunActorScriptInterpreter(a);
        f_AdvanceActorAnimationAndStoreCompletion(a);
        switch (a[5]) {
        case 0:
            func_8012383C(a);
            break;
        case 1:
            func_80123CD8(a);
            break;
        case 2:
            func_8012396C(a);
            break;
        case 3:
            func_80123D38(a);
            break;
        case 4:
            func_80123D54(a);
            break;
        }
        f_UpdateActorScaledOffsetModelTransforms(a);
        a[0x2B] = 0;
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

extern s32 D_8012C914[];
void func_80123CD8(u8 *a) {
    if (a[0x71] == 0xFF) {
        f_LoadActorScript(a, D_8012C914[a[0x5E]]);
        a[0x70] = 1;
        a[5] = 2;
        a[6] = 0;
    }
}

void func_80123D38(void *arg0) {
    if (M2C_FIELD(arg0, u8 *, 0x71) == 0xFF) {
        M2C_FIELD(arg0, s8 *, 5) = 0;
    }
}

void func_80123D54(void *arg0) {
    if (M2C_FIELD(arg0, u8 *, 0x71) == 0xFF) {
        f_AddItemWithoutMessage(M2C_FIELD(arg0, s16 *, 0x60), 1);
        M2C_FIELD(arg0, s8 *, 5) = 0;
    }
}

extern s32 g_SpawnedPickup;
s32 func_80123D94(void) {
    g_SpawnedPickup = 0;
    return 1;
}

void func_80123DA4(void *arg0) {
    if (M2C_FIELD(arg0, s16 *, 0x40) != 0) {
        if (M2C_FIELD(M2C_FIELD(arg0, void **, 0x38), u16 *, 2) != 0) {
            f_PlaySoundEffect(0x2E, -0xC, -0x28);
            M2C_FIELD(arg0, s16 *, 0x40) = 0;
        }
    } else if (M2C_FIELD(M2C_FIELD(arg0, void **, 0x38), u16 *, 2) == 0) {
        M2C_FIELD(arg0, s16 *, 0x40) = 1;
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
void func_80124138(u8 *a, s32 *p0, s32 *p1, s32 *p2);
void func_80123E1C(u8 *a) {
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
    func_80124138(a, &p[0], &p[2], &p[4]);
}

extern s8 *g_FileTable_s8PtrArray[];
#define GH(p, o) (*(s16 *)((u8 *)(p) + (o)))
typedef struct { u8 pad[0x10]; u16 cells[1]; } GridCellList;
static inline void tri_span_e610(u8 *a, s32 y, s32 l, s32 r) {
    s32 x;
    s16 *p;
    s32 off;

    if (y >= 0 && y < GH(a, 0xA)) {
        if (r >= GH(a, 8)) r = GH(a, 8) - 1;
        x = l;
        if (x < 0) x = 0;
        p = (s16 *)g_FileTable[8];
        p += 2;
        off = x * GH(a, 0xA) + y;
        while (p += off, x <= r) {
            if (*p != -1) {
                u8 n = a[6];
                if (n < 0xFE) {
                    a[6] = n + 1;
                    ((GridCellList *)a)->cells[n] = *p;
                }
            }
            off = GH(a, 0xA);
            x++;
        }
    }
}
void func_80124138(u8 *a, s32 *p0, s32 *p1, s32 *p2) {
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
void func_80124678(u8 *a)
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
#define T2_ldv3t(r0)                                                                                                   \
    __asm__ volatile("lwc2 $0, 0x10(%0);"                                                                              \
                     "lw $12, 0x14(%0);"                                                                               \
                     "lwc2 $2, 0x18(%0);"                                                                              \
                     "mtc2 $12, $1;"                                                                                   \
                     "lwc2 $4, 0x1C(%0);"                                                                              \
                     "srl $12, $12, 16;"                                                                               \
                     "mtc2 $12, $3;"                                                                                   \
                     "lwc2 $5, 0x20(%0)"                                                                               \
                     :                                                                                                 \
                     : "r"(r0)                                                                                         \
                     : "$12")
#define T2_rtpt() __asm__ volatile(".word 0x4A280030")
#define T2_nclip() __asm__ volatile(".word 0x4B400006")
#define T2_avsz3() __asm__ volatile(".word 0x4B58002D")
#define T2_stflg(r0) __asm__ volatile("cfc2 $12, $31;" "nop;" "sw $12, 0( %0 )" : : "r"(r0) : "$12", "memory")
#define T2_stopz(r0) __asm__ volatile("swc2 $24, 0( %0 )" : : "r"(r0) : "memory")
#define T2_stotz(r0) __asm__ volatile("swc2 $7, 0( %0 )" : : "r"(r0) : "memory")
#define T2_stsxy3_gt3(r0)                                                                                              \
    __asm__ volatile("swc2 $12, 8( %0 );" "swc2 $13, 20( %0 );" "swc2 $14, 32( %0 )" : : "r"(r0) : "memory")
#define T2_stsz1(r0) __asm__ volatile("swc2 $17, 0( %0 )" : : "r"(r0) : "memory")
#define T2_stsz2(r0) __asm__ volatile("swc2 $18, 0( %0 )" : : "r"(r0) : "memory")
#define T2_stsz3(r0) __asm__ volatile("swc2 $19, 0( %0 )" : : "r"(r0) : "memory")
extern void *g_UiPrimitiveCursor;
#define T2_ldv3t(r0)                                                                                                   \
    __asm__ volatile("lwc2 $0, 0x10(%0);"                                                                              \
                     "lw $12, 0x14(%0);"                                                                               \
                     "lwc2 $2, 0x18(%0);"                                                                              \
                     "mtc2 $12, $1;"                                                                                   \
                     "lwc2 $4, 0x1C(%0);"                                                                              \
                     "srl $12, $12, 16;"                                                                               \
                     "mtc2 $12, $3;"                                                                                   \
                     "lwc2 $5, 0x20(%0)"                                                                               \
                     :                                                                                                 \
                     : "r"(r0)                                                                                         \
                     : "$12")
#define T2_rtpt() __asm__ volatile(".word 0x4A280030")
#define T2_nclip() __asm__ volatile(".word 0x4B400006")
#define T2_avsz3() __asm__ volatile(".word 0x4B58002D")
#define T2_stflg(r0) __asm__ volatile("cfc2 $12, $31;" "nop;" "sw $12, 0( %0 )" : : "r"(r0) : "$12", "memory")
#define T2_stopz(r0) __asm__ volatile("swc2 $24, 0( %0 )" : : "r"(r0) : "memory")
#define T2_stotz(r0) __asm__ volatile("swc2 $7, 0( %0 )" : : "r"(r0) : "memory")
#define T2_stsxy3_gt3(r0)                                                                                              \
    __asm__ volatile("swc2 $12, 8( %0 );" "swc2 $13, 20( %0 );" "swc2 $14, 32( %0 )" : : "r"(r0) : "memory")
#define T2_stsz1(r0) __asm__ volatile("swc2 $17, 0( %0 )" : : "r"(r0) : "memory")
#define T2_stsz2(r0) __asm__ volatile("swc2 $18, 0( %0 )" : : "r"(r0) : "memory")
#define T2_stsz3(r0) __asm__ volatile("swc2 $19, 0( %0 )" : : "r"(r0) : "memory")
u32 *func_801246A4(u32 *f, u32 *ot, s32 n)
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
#define T2_ldv3p(r0)                                                                                                   \
    __asm__ volatile("lw $12, 0x18(%0);"                                                                               \
                     "lwc2 $0, 0x14(%0);"                                                                              \
                     "mtc2 $12, $1;"                                                                                   \
                     "srl $12, $12, 16;"                                                                               \
                     "mtc2 $12, $3;"                                                                                   \
                     "lwc2 $2, 0x1C(%0);"                                                                              \
                     "lw $12, 0x24(%0);"                                                                               \
                     "lwc2 $4, 0x20(%0);"                                                                              \
                     "mtc2 $12, $5"                                                                                    \
                     :                                                                                                 \
                     : "r"(r0)                                                                                         \
                     : "$12")
#define T2_ldv1p(r0)                                                                                                   \
    __asm__ volatile("lw $12, 0x24(%0);"                                                                               \
                     "lwc2 $0, 0x28(%0);"                                                                              \
                     "srl $12, $12, 16;"                                                                               \
                     "mtc2 $12, $1"                                                                                    \
                     :                                                                                                 \
                     : "r"(r0)                                                                                         \
                     : "$12")
#define T2_rtps() __asm__ volatile(".word 0x4A180001")
#define T2_avsz4() __asm__ volatile(".word 0x4B68002E")
#define T2_stsxy(r0) __asm__ volatile("swc2 $14, 0( %0 )" : : "r"(r0) : "memory")
#define T2_stsxy3_gt4(r0)                                                                                              \
    __asm__ volatile("swc2 $12, 8( %0 );" "swc2 $13, 20( %0 );" "swc2 $14, 32( %0 )" : : "r"(r0) : "memory")
#define T2_stsz0(r0) __asm__ volatile("swc2 $16, 0( %0 )" : : "r"(r0) : "memory")
#define T2_ldv3p(r0)                                                                                                   \
    __asm__ volatile("lw $12, 0x18(%0);"                                                                               \
                     "lwc2 $0, 0x14(%0);"                                                                              \
                     "mtc2 $12, $1;"                                                                                   \
                     "srl $12, $12, 16;"                                                                               \
                     "mtc2 $12, $3;"                                                                                   \
                     "lwc2 $2, 0x1C(%0);"                                                                              \
                     "lw $12, 0x24(%0);"                                                                               \
                     "lwc2 $4, 0x20(%0);"                                                                              \
                     "mtc2 $12, $5"                                                                                    \
                     :                                                                                                 \
                     : "r"(r0)                                                                                         \
                     : "$12")
#define T2_ldv1p(r0)                                                                                                   \
    __asm__ volatile("lw $12, 0x24(%0);"                                                                               \
                     "lwc2 $0, 0x28(%0);"                                                                              \
                     "srl $12, $12, 16;"                                                                               \
                     "mtc2 $12, $1"                                                                                    \
                     :                                                                                                 \
                     : "r"(r0)                                                                                         \
                     : "$12")
#define T2_rtps() __asm__ volatile(".word 0x4A180001")
#define T2_avsz4() __asm__ volatile(".word 0x4B68002E")
#define T2_stsxy(r0) __asm__ volatile("swc2 $14, 0( %0 )" : : "r"(r0) : "memory")
#define T2_stsxy3_gt4(r0)                                                                                              \
    __asm__ volatile("swc2 $12, 8( %0 );" "swc2 $13, 20( %0 );" "swc2 $14, 32( %0 )" : : "r"(r0) : "memory")
#define T2_stsz0(r0) __asm__ volatile("swc2 $16, 0( %0 )" : : "r"(r0) : "memory")
u32 *func_8012496C(u32 *f, u32 *ot, s32 n)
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
void func_80124CB8(PartList *a)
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
        r = func_801246A4(e + 1, ot, v & 0xFF);
        v >>= 16;
        func_8012496C(r, ot, v & 0xFF);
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
u32 *func_80124DB8(u32 *f, u32 *ot, s32 n)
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
u32 *func_80125100(u32 *f, u32 *ot, s32 n)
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
                    if ((p->x0 < 320 || p->x1 < 320 || p->x2 < 320 || p->x3 < 320) &&
                        (p->y0 < 240 || p->y1 < 240 || p->y2 < 240 || p->y3 < 240)) {
                        c >>= 24;
                        mode = c & 3;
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

void func_8012555C(u32 *p, void *b)
{
    u32 lo = *p;
    u32 packed;

    packed = lo;
    lo = packed & 0xFFFF;
    p += 4;
    func_80125100(func_80124DB8(p, b, lo), b, packed >> 16);
}

void func_801255A4(s32 arg0) {
    D_8012C928 = (D_8012C928 + arg0) & 0xFF;
}

void func_801255C0(s32 arg0) {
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
void func_80125618(u8 *a, s32 *b) {
    s32 i;
    s32 j;
    s32 m;
    s32 d;
    s32 *v;
    u8 *p;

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
    default:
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
s32 func_801258A4(s32 *pos, s16 *off)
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
    while (iter-- > 0) {
        hit = NULL;
        x = ((s16 *)v)[1];
        z = ((s16 *)v)[5];
        x /= 512;
        z /= 512;
        cell = grid[(z << 6) + x];
        if (cell == 0xFFFF) {
            return 0;
        }
        if (list[cell] != 0xFFFF) {
            m = cell;
            do {
                k = list[m];
                tri = &tris[k];
                if (tri->flags & 0x8000) {
                    for (i = 0; i < n; i++) {
                        if (tri == found[i]) {
                            break;
                        }
                    }
                    if (i == n) {
                        j = 0;
                        inside = 0;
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
        if (hit == NULL) {
            break;
        }
        func_80125618(hit, v);
        ret = 1;
        found[n++] = hit;
    }
    pos[0] = v[0] - (off[0] << 16);
    pos[2] = v[2] - (off[2] << 16);
    return ret;
}

extern u16 g_GroundFlags;
s32 func_80125C5C(s32 *pos, s16 *off, s16 mode)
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
s32 func_80125F7C(s32 *pos, s16 *off)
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

#define H16(p, o) (*(s16 *)((u8 *)(p) + (o)))
#define U16_5dc5(p, o) (*(u16 *)((u8 *)(p) + (o)))
#define W32(p, o) (*(s32 *)((u8 *)(p) + (o)))
s32 func_80126240(u8 *a) {
    u8 *w = *(u8 **)(a + 0x6C);
    s16 m = U16_5dc5(w, 0xA);
    s16 sp;
    s32 dz;

    switch (a[0x78]) {
    case 0:
        sp = (s16)U16_5dc5(a, 0x64) >> 8;
        if (sp == 0) {
            sp = 10;
        }
        dz = U16_5dc5(a, 0x76) - U16_5dc5(a, 0x36);
        U16_5dc5(a, 0x48) = U16_5dc5(a, 0x74) - U16_5dc5(a, 0x2E);
        U16_5dc5(a, 0x4C) = dz;
        H16(a, 0x64) = (s16)SquareRoot0((s16)dz * (s16)dz + H16(a, 0x48) * H16(a, 0x48)) / (s16)sp;
        if (H16(a, 0x64) == 0) {
            H16(a, 0x64) = 1;
        }
        H16(a, 0x64) = 0x1000 / H16(a, 0x64);
        H16(a, 0x44) = 0x1000;
        if ((s16)m == -1) {
            H16(a, 0x56) = ratan2(-H16(a, 0x4C), H16(a, 0x48)) & 0xFFF;
        } else if ((s16)m == 0) {
            a[0x78] = 2;
            return 0;
        }
        H16(a, 0x66) = ratan2(-H16(a, 0x4C), H16(a, 0x48)) & 0xFFF;
        a[0x78]++;
    case 1:
        if (f_StepActorYawTowardAngle(a, H16(a, 0x66), 0x100) != 0) {
            a[0x78]++;
        }
        if ((s16)m == 1) {
            return 0;
        }
    case 2:
        f_SetActorAnimationIfChanged(a, U16_5dc5(a, 0x72) & 0xFFF, 4);
        U16_5dc5(a, 0x44) -= U16_5dc5(a, 0x64);
        if (H16(a, 0x44) <= 0) {
            H16(a, 0x44) = 0;
        }
        U16_5dc5(a, 0x2E) = U16_5dc5(w, 4) - H16(a, 0x44) * H16(a, 0x48) / 4096;
        U16_5dc5(a, 0x36) = U16_5dc5(w, 6) - H16(a, 0x44) * H16(a, 0x4C) / 4096;
        f_AdvanceA02ActorForwardAndProbeCollision(a, 1);
        if (f_TestActorGroundContactAtCurrentPosition(a) != 0) {
            if (H16(a, 0x50) > 0x2800) {
                f_PlaySoundEffect(3, 0, 0);
            }
            H16(a, 0x50) = 0;
        } else {
            U16_5dc5(a, 0x50) += 0x800;
            if (H16(a, 0x50) > 0x3000) {
                H16(a, 0x50) = 0x3000;
            }
        }
        W32(a, 0x30) += H16(a, 0x50) << 8;
        a[0x29] = 0;
        if (H16(a, 0x44) == 0) {
            if (a[0x7B] != 0xFF) {
                f_SetActorAnimationIfChanged(a, a[0x7B], 4);
            }
            return 1;
        }
        f_PlayActorMotionSoundAtFrame(a, a + 0x68, H16(a, 0x6A));
        return 0;
    }
    return 0;
}

#define H(p, o) (*(s16 *)((u8 *)(p) + (o)))
#define U_d0c0(p, o) (*(u16 *)((u8 *)(p) + (o)))
extern u16 g_TombaX_u16;
extern u16 g_TombaZ_u16;
s32 func_801265AC(u8 *a)
{
    u8 *t = g_Tomba;
    u8 *p;
    s32 ang;
    u16 b;

    switch (a[0x78]) {
    case 0: {
        u16 az = U_d0c0(a, 0x76);
        u16 tz = U_d0c0(t, 0x36);
        u16 ax = U_d0c0(a, 0x74);
        u16 tx = U_d0c0(t, 0x2E);
        s16 dz = az - tz;
        s16 dx = ax - tx;

        if (dz * dz + dx * dx < H(a, 0x68) * H(a, 0x68)) {
            U_d0c0(t, 0x2E) = ax;
            U_d0c0(t, 0x36) = U_d0c0(a, 0x76);
            return 1;
        }
        ang = ratan2((s16)tz - (s16)az, (s16)ax - (s16)tx) & 0xFFF;
        b = ang;
        switch (H(a, 0x66)) {
        case -1:
            H(t, 0x56) = ang;
        case 0:
            a[0x78] = 2;
            break;
        case 2:
            b = (ang + 0x800) & 0xFFF;
        default:
            H(a, 0x66) = b;
            a[0x78]++;
            break;
        }
        if (H(a, 0x72) == 0) {
            t[5] = 0x27;
            t[6] = 0;
        }
        break;
    }
    case 1:
        if (f_StepActorYawTowardAngle(t, H(a, 0x66), 0x100) != 0) {
            a[0x78]++;
        }
        break;
    case 2:
        if (H(a, 0x72) == 1) {
            f_SetTombaAnimationIfChanged(t, 0xCE, 4);
        }
        a[0x78]++;
    case 3:
        if ((H(t, 0x44) = H(a, 0x64) >> 8) == 0) {
            H(t, 0x44) = 10;
        }
        H(a, 0x64) = SquareRoot0((s16)(U_d0c0(a, 0x76) - U_d0c0(t, 0x36)) * (s16)(U_d0c0(a, 0x76) - U_d0c0(t, 0x36)) +
                                   (s16)(U_d0c0(a, 0x74) - U_d0c0(t, 0x2E)) * (s16)(U_d0c0(a, 0x74) - U_d0c0(t, 0x2E)));
        if ((H(a, 0x64) = H(a, 0x64) / H(t, 0x44)) == 0) {
            H(a, 0x64) = 1;
        }
        H(a, 0x64) = 0x1000 / H(a, 0x64);
        H(a, 0x66) = 0x1000;
        H(a, 0x74) -= U_d0c0(t, 0x2E);
        H(a, 0x76) -= U_d0c0(t, 0x36);
        a[0x78]++;
        break;
    case 4:
        p = *(u8 **)(a + 0x6C);
        if ((H(a, 0x66) -= H(a, 0x64)) <= 0) {
            H(a, 0x66) = 0;
        }
        H(t, 0x2E) = U_d0c0(p, 4) - H(a, 0x66) * H(a, 0x74) / 4096;
        H(t, 0x36) = U_d0c0(p, 6) - H(a, 0x66) * H(a, 0x76) / 4096;
        if (H(a, 0x66) == 0) {
            H(t, 0x44) = 0;
            if (H(a, 0x72) == 1) {
                f_SetTombaAnimationIfChanged(t, 0xCD, 4);
            }
            return 1;
        }
        break;
    }
    return 0;
}

s32 func_80126968(u8 *a)
{
    u8 *t = g_Tomba;
    u16 dx = g_TombaX_u16 - U_d0c0(a, 0x2E);
    u16 dz = g_TombaZ_u16 - U_d0c0(a, 0x36);
    s16 ang;

    switch (a[0x78]) {
    case 0: {
        s16 sz = dz;
        s16 sx = dx;
        s16 e;

        ang = ratan2(-sz, sx) & 0xFFF;
        H(a, 0x64) = ang;
        if (ang == H(a, 0x72)) {
            return 1;
        }
        H(a, 0x66) = SquareRoot0(sx * sx + sz * sz);
        e = U_d0c0(a, 0x72) + U_d0c0(a, 0x74);
        if (e > 0x1000 && e - 0x1000 >= H(a, 0x64)) {
            H(a, 0x64) += 0x1000;
        }
        if (H(a, 0x72) < H(a, 0x64) && H(a, 0x64) <= e) {
            H(a, 0x76) *= -1;
        } else if (e < H(a, 0x64)) {
            H(a, 0x64) -= 0x1000;
        }
        t[5] = 0x27;
        t[6] = 0;
        H(t, 0x44) = 10;
        a[0x78]++;
        break;
    }
    case 1:
        H(a, 0x64) += U_d0c0(a, 0x76);
        if (H(a, 0x76) >= 0) {
            if (H(a, 0x64) >= H(a, 0x72)) {
                H(a, 0x64) = H(a, 0x72);
                H(t, 0x44) = 0;
            }
            ang = ratan2(-(s16)dz, (s16)dx) + 0x400;
        } else {
            if (H(a, 0x72) >= H(a, 0x64)) {
                H(a, 0x64) = H(a, 0x72);
                H(t, 0x44) = 0;
            }
            ang = ratan2(-(s16)dz, (s16)dx) - 0x400;
        }
        H(t, 0x56) = ang;
        H(t, 0x2E) = U_d0c0(a, 0x2E) + rcos(-H(a, 0x64)) * H(a, 0x66) / 4096;
        H(t, 0x36) = U_d0c0(a, 0x36) + rsin(-H(a, 0x64)) * H(a, 0x66) / 4096;
        if (H(t, 0x44) == 0) {
            return 1;
        }
        break;
    }
    return 0;
}

/* Starts 0x80 below the actor's Y coordinate and probes floor contact in +0x20 steps for at most 200
 * attempts. On failure it restores the original Y; on success it returns 1 with the probed position retained.
 * Used by Gran, Charles, Tabby residents, and others. */
s32 f_SnapActorToFloorByVerticalSweep(u8 *a) {
    s16 y = M2C_FIELD(a, s16 *, 0x32);
    s32 i;

    a[0x29] = 0;
    M2C_FIELD(a, s16 *, 0x32) = y - 0x80;
    for (i = 0; i < 200; i++) {
        if (f_TestActorGroundContactAtCurrentPosition(a) != 0) {
            a[0x29] = 0;
            return 1;
        }
        M2C_FIELD(a, s16 *, 0x32) += 0x20;
    }
    M2C_FIELD(a, s16 *, 0x32) = y;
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
        g = M2C_FIELD(a, s16 *, 0x76);
        f = M2C_FIELD(a, u16 *, 0x74);
        D_1F8001C6 = g;
        if (!(f & 1)) {
            return 1;
        }
        M2C_FIELD(a, s16 *, 0x72) = 0x10;
        a[0x78]++;
        break;
    case 1:
        if (--M2C_FIELD(a, s16 *, 0x72) == 0) {
            return 1;
        }
        break;
    }
    return 0;
}

typedef struct { u8 b[6]; } Tbl6D24;
extern Tbl6D24 D_8010A4A4;
#define U(p, o) (*(u16 *)((p) + (o)))
#define S(p, o) (*(s16 *)((p) + (o)))
s32 func_80126D24(u8 *a)
{
    Tbl6D24 t = D_8010A4A4;
    u8 *s = a + 0x50;
    s32 d;
    s16 k;

    switch (a[4]) {
    case 0:
        *(s32 *)(a + 0x48) = 0;
        *(s32 *)(a + 0x4C) = 0;
        S(a, 0x50) = 0;
        S(s, 2) = 0;
        k = S(a, 0x2E);
        S(s, 8) = -2;
        S(s, 4) = k;
        a[4] = 1;
    case 1:
        d = S(a, 0x2E);
        d = S(s, 4) - d;
        d -= 0xC8;
        d *= d;
        d = 0x112 - (d >> 8);
        d /= 16;
        S(s, 6) = d;
        if ((s16)d <= 0) {

            a[4] = 2;
            break;
        }
        U(a, 0x2E) += U(s, 8);
        U(s, 8) += (-0x19 - S(s, 8)) >> 1;
        U(s, 2)++;
        if (S(s, 2) >= 0xC) {
            S(s, 2) = 0;
        }
        U(s, 0) = t.b[S(s, 2) >> 1];
        a[1] = 1;
        U(a, 0x4A) += 0x44;
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

extern u8 D_80138990[];
typedef struct { u8 pad[0x48]; s16 r[3]; } RotAct;
void func_80126EA8(u8 *a)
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
AreaPolyFT4 *func_80127034(AreaPolyFT4 *p, s32 x, s32 y, s32 w, s32 h, s16 c, s16 cy) {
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
#define gte_ldv0m(p) __asm__ volatile("lwc2	$0, %0;" "lwc2	$1, %1" : : "m"(((s32 *)(p))[0]), "m"(((s32 *)(p))[1]))
extern s32 D_1F800084_s32Array[];
extern s32 D_1F800088;
#define gte_ldfcdir(r0, r1, r2) __asm__ volatile("ctc2	%0, $21;" "ctc2	%1, $22;" "ctc2	%2, $23" : : "r"(r0), "r"(r1), "r"(r2))
#define gte_ldv0m(p) __asm__ volatile("lwc2	$0, %0;" "lwc2	$1, %1" : : "m"(((s32 *)(p))[0]), "m"(((s32 *)(p))[1]))
extern u8 *D_801389C4[];
#define gte_ldv0(r0) __asm__ volatile("lwc2	$0, 0( %0 );" "lwc2	$1, 4( %0 )" : : "r"(r0))
extern s32 rsin();
void func_80127170(u8 *a)
{
    s16 v[4];
    struct { s16 x, y; } sxy;
    s16 w[4];
    s32 flg;
    s32 acc;
    s32 x, y, dx, dy;
    u8 *b;
    s32 *p84, *p88, *q84, *q88;
    s32 *d;
    s32 kb;
    s32 j, i, k, step, ang, sn, cs, s2, c2, r, t, z;
    u8 *c;

    acc = 0;
    d = D_1F800090;
    v[0] = UH(a, 0x2C);
    v[1] = UH(a, 0x2E);
    v[2] = UH(a, 0x30);
    f_SetEffectProjectionTransform(6);
    gte_ldv0(v);
    gte_rtps();
    gte_stflg(&flg);
    if (flg < 0) {
        return;
    }
    gte_stsxy(&sxy);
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
    if (a[4] == 1) {
        void *pp = g_UiPrimitiveCursor;
        s32 ax, ay;
        acc += rand() & 0x1F;
        ax = ((dx * 7) >> 3) + sxy.x;
        ay = ((dy * 7) >> 3) + sxy.y;
        pp = func_80127034(pp, (s16)ax, (s16)ay, 12, 12, (s16)(acc + 0x30), 6);
        ax = ((dx * 3) >> 3) + sxy.x;
        ay = ((dy * 3) >> 3) + sxy.y;
        pp = func_80127034(pp, (s16)ax, (s16)ay, 0x20, 0x20, (s16)(acc + 0x30), 6);
        ax = ((dx * 3) >> 1) + sxy.x;
        ay = ((dy * 3) >> 1) + sxy.y;
        pp = func_80127034(pp, (s16)ax, (s16)ay, 0x30, 0x30, (s16)(acc + 0x28), 7);
        g_UiPrimitiveCursor = pp;
    }
    b = a;
    p84 = D_1F800084_s32Array;
    p88 = &D_1F800088;
    if (W(a, 0x34) == 0) {
        return;
    }
    f_SetEffectProjectionTransform(6);
    gte_ldfcdir(0, 0, 0);
    gte_ldv0m(b + 0x2C);
    if (f_ProjectEffectPointToScreenAndDepth(H(a, 0x32)) != 0) {
        f_ResolveEffectEightByteStreamPayload(a);
        return;
    }
    {
    s32 kk = *p84;
    s32 xx = kk * W(a, 0x54);
    s32 yy = kk * W(a, 0x50);
    t = W(a, 0x34);
    *d = 0;
    *p88 = (u32)xx >> 8;
    *p84 = (u32)yy >> 8;
    }
    W(a, 0x38) = func_800328BC(a, t);
    c = a;
    q84 = p84;
    q88 = p88;
    gte_ldfcdir(0, 0, 0x3FC);
    f_SetEffectProjectionTransform(6);
    kb = g_FrameCounter << 7;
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
            s32 rr = H(c, 0x4E);
            s32 tt = (rr * r) >> 12;
            s32 uu = (cs * tt) >> 12;
            w[1] = (sn * tt) >> 12;
            w[0] = (s2 * uu) >> 12;
            w[2] = (c2 * uu) >> 12;
            }
            w[0] += UH(c, 0x2C);
            w[1] += UH(c, 0x2E);
            w[2] += UH(c, 0x30);
            z = 0x1000 - (W(c, 0x50) << 4);
            gte_ldv0(w);
            if (f_ProjectEffectPointToScreenAndDepth(0) == 0) {
                *q88 = *q84 = *q84 >> 2;
                *d = z + (rand() & 0x7FF);
                f_DrawProjectedSpriteDefinitionStream(D_801389C4, D_801389C4[-1]);
            }
        }
    }
}

#define U32(p, o) M2C_FIELD(p, u32 *, o)
void func_80127678(u8 *a) {
    u32 v;

    switch (a[4]) {
    case 0:
        U32(a, 0x50) = 0x303030;
        a[1] = 1;
        U32(a, 0x58) = 0x1000;
        U32(a, 0x5C) = 0;
        U32(a, 0x48) = 0;
        U32(a, 0x4C) = 0;
        a[4] = 1;
        a[5] = 0;
    case 1:
        a[1] = 1;
        {s32 c = a[5]; if (c == 0) {
            if (U32(a, 0x58) != 0) {
                U32(a, 0x58) -= 0x100;
            } else {
                a[5] = c + 1;
            }
        }}
        if ((U32(a, 0x5C) += 0x20) >= 0xC0) {
            U32(a, 0x5C) = 0;
        }
        break;
    case 2:
        v = U32(a, 0x58);
        a[1] = 1;
        if (v <= 0x1000) {
            U32(a, 0x58) = v + 0x111;
        } else {
            a[4] = 3;
        }
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

#define gte_ldfcdir(r0, r1, r2) __asm__ volatile("ctc2	%0, $21;" "ctc2	%1, $22;" "ctc2	%2, $23" : : "r"(r0), "r"(r1), "r"(r2))
extern u8 D_801386BC[];
extern u8 D_80138794[];
void func_80127784(u8 *a) {
    s32 *d;
    s32 t;

    d = D_1F800090;
    gte_ldfcdir(0, 0, 0);
    t = M2C_FIELD(a, u16 *, 0x4A) + 0x400;
    *d = M2C_FIELD(a, s32 *, 0x58);
    M2C_FIELD(a, s16 *, 0x4A) = t;
    f_SetEffectRenderTransform(a + 0x2C, a + 0x50, a + 0x48);
    M2C_FIELD(a, s16 *, 0x4A) -= 0x400;
    f_DrawPackedGouraudQuadStream(D_801386BC, 0, -0x14, M2C_FIELD(a, s32 *, 0x5C));
    if (a[0x2B] != 0) {
        f_SetEffectRenderTransform(a + 0x2C, a + 0x50, a + 0x48);
        f_DrawPackedGouraudQuadStream(D_80138794, 0, -0x14, M2C_FIELD(a, s32 *, 0x5C));
    }
}

extern u8 D_8013886C[];
void func_80127860(u8 *p) {
    u8 c[4];
    s32 *d;

    c[0] = c[1] = c[2] = p[0x56];
    d = D_1F800090;
    gte_ldfcdir(0, 0, 0);
    *d = 0;
    f_SetEffectRenderTransform(p + 0x2C, c, p + 0x48);
    f_DrawPackedGouraudQuadStream(D_8013886C, 0, -0x32, M2C_FIELD(p, s16 *, 0x50));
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
        W16(0x32) += 8;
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
            v[1] = *(s16 *)(C4 + 0x2C) + ((rsin(I16(0x56)) * 0x60) / 0x1000);
            v[3] = *(s16 *)(C4 + 0x30) + 0x20;
            v[5] = *(s16 *)(C4 + 0x34) + ((rcos(I16(0x56)) * 0x60) / 0x1000);
            f_SpawnTransientEffectAtFixedPosition(0, v, -0x5A);
        }
        if (*(s16 *)(C0 + 8) == 0xF00) {
            I16(0x40) = 0x12;
            a[5]++;
            if (a[8] == 2) {
                func_8010FD30(C4, 0, 0x32);
            }
        }
        break;
    case 5:
        if (a[8] == 2 && !(g_FrameCounter & 3)) {
            f_SpawnTransientEffectAtFixedPosition(0, v, -0x5A);
            v[1] = *(s16 *)(C4 + 0x2C) + ((rsin(I16(0x56)) * 0x30) / 0x1000);
            v[3] = *(s16 *)(C4 + 0x30) + 0x20;
            v[5] = *(s16 *)(C4 + 0x34) + ((rcos(I16(0x56)) * 0x30) / 0x1000);
        }
        if (I16(0x40) == 0xF) {
            a[8] = 1;
        }
        if (--I16(0x40) == 0) {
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
void f_UpdateBlastTheRockActor(u8 *a) {
    s32 one = 1;
    s32 i;

    switch (a[4]) {
    case 0:
        if (f_InitializeBlastTheRockActor(a) == 0) {
            *(s16 *)(a + 0x80) = 0x50;
            *(s16 *)(a + 0x82) = 0xA0;
            *(s16 *)(a + 0x84) = 0x96;
            *(s16 *)(a + 0x86) = 0x96;
            a[0] = one;
            a[0x29] = 0;
            a[0xBF] = 0;
            a[4]++;
            for (i = 0; i < a[9]; i++) {
                *(s16 *)(*(u8 **)(a + i * 4 + 0xC0) + 8) = 0xF00;
            }
        }
        break;
    case 1:
        if (g_InsideWeaponlessInterior == 0) {
            if (f_TestAndQueueActorForRender(a)) {
                f_UpdateBlastTheRockSequence(a);
                f_UpdateActorUnscaledModelTransforms(a);
            }
        } else {
            *(u16 *)(a + 0x2E) = D_80138A18[0];
            *(u16 *)(a + 0x32) = D_80138A18[1];
            *(u16 *)(a + 0x36) = D_80138A18[2];
        }
        a[0x29] = 0;
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void func_80128034(u8 *a, void *b) {
    switch (a[5]) {
    case 0:
        I16(0x4A) = -0x2800;
        a[5] = 1;
        I16(0x50) = 0x200;
        f_SetPickupWhiteTintEnabled(a, b);
        a[0xB] = 0x10;
        break;
    case 1:
        S32(0x30) += I16(0x4A) << 8;
        W16(0x4A) += W16(0x50);
        if (I16(0x4A) > 0) {
            a[0] = 1;
            a[5]++;
        }
        break;
    case 2:
        S32(0x30) += I16(0x4A) << 8;
        if (I16(0x4A) < 0x3000) {
            W16(0x4A) += W16(0x50);
        }
        if (a[0x29] == 0 && f_TestActorGroundContactAtCurrentPosition(a) == 0) {
            break;
        }
        I16(0x4A) = 0;
        a[5]++;
        break;
    }
    f_UpdatePickupBlinkRenderFlag(a, b);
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
void f_UpdateTabbyHouseResidentActor(s16 kind, s16 idx)
{
    Range *t;
    s32 n, base;
    u8 *p;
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
