#include "common.h"
#include "game.h"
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

void func_8010A51C(u8 *a, u8 *b) {
    s32 t, u;

    if (g_ScriptedInteractionMode != 0 || g_SceneState_s8Array[5] != 0) {
        return;
    }
    if (S16_AT(a, 0x17E) & 0x8200) {
        if (f_TestActorCylinderOverlapWithRadius(a, b, 0x20) != 0) {
            if (!(a[0] & 4)) {
                t = (rcos(g_ContactAngle + 0x800) * (S16_AT(a, 0x80) + 0x20)) >> 12;
                u = rsin(g_ContactAngle + 0x800) * (S16_AT(a, 0x80) + 0x20);
                S16_AT(a, 0x2E) = S16_AT(b, 0x2E) + t;
                S16_AT(a, 0x36) = S16_AT(b, 0x36) - (u >> 12);
            }
            S8_AT(a, 0x5F) = f_TestWrappedAngleSide((s16)(*(u16 *)&g_ContactAngle + 0x800), S16_AT(a, 0x140), 1) + 2;
        }
    } else if (f_TestActorCylinderOverlap(a, b) != 0) {
        b[0x29] = 1;
        g_ScriptedInteractionMode = 2;
        g_SceneState_s8Array[0x39] = 1;
    }
}

extern s8 D_800BF80D;
extern u8 g_ActorLoopCount_u8;
void func_8010A670(u8 *a, u8 *b) {
    u8 *q = a + 0x60;
    u32 k;
    s32 s;
    s32 c;

    if (g_ScriptedInteractionMode != 0) {
        return;
    }
    if (D_800BF80D != 0) {
        return;
    }
    if (f_TestActorCylinderOverlapWithRadius(a, b, 0x50) == 0) {
        return;
    }
    if (a[0x5F] == 0x10) {
        if ((u16)(U16_AT(a, 0x84) + (U16_AT(a, 0x32) - (U16_AT(b, 0x32) + (U16_AT(b, 0x86) - U16_AT(b, 0x84))) + 20)) <= S16_AT(a, 0x86) + 40) {
            k = a[0x46] >> 1;
            if ((s32)k >= 0) {
                if ((s32)k < 2) {
                    s = (rcos(S16_AT(q, 8) + 0x800) * (S16_AT(a, 0x80) + 0x20)) >> 12;
                    c = rsin(S16_AT(q, 8) + 0x800) * (S16_AT(a, 0x80) + 0x20);
                    S16_AT(a, 0x2E) = U16_AT(b, 0x2E) + s;
                    S16_AT(a, 0x36) = U16_AT(b, 0x36) - (c >> 12);
                    S16_AT(a, 0x32) = U16_AT(b, 0x32) + (U16_AT(b, 0x86) - U16_AT(b, 0x84));
                } else if ((s32)k < 4) {
                    S16_AT(a, 0x32) = U16_AT(b, 0x32) + (U16_AT(b, 0x86) - U16_AT(b, 0x84));
                    S16_AT(a, 0x2E) = U16_AT(b, 0x2E);
                    S16_AT(a, 0x36) = U16_AT(b, 0x36);
                }
            }
            f_ApplyActiveColliderImpactResponse(a, b, 0, 0x100);
        } else {
            f_ApplyActiveColliderImpactResponse(a, b, 0, 0);
        }
        g_ActorLoopCount_u8 = 0;
    } else if (!(f_ApplyActiveColliderImpactResponse(a, b, 0, 0) & 0x80)) {
        g_ActorLoopCount_u8 = 0;
    }
}

extern u8 **g_ActorListCPrevious;
extern u8 g_ActorListCPreviousCount;
static inline s32 cyl_test(u8 *a, u8 *b)
{
    s16 dx = *(u16 *)(a + 0x2E) - *(u16 *)(b + 0x2E);
    s16 dz = *(u16 *)(a + 0x36) - *(u16 *)(b + 0x36);
    s32 d = SquareRoot0(dx * dx + dz * dz);

    if ((u16)d > *(s16 *)(a + 0x80) + *(s16 *)(b + 0x80)) {
        return 0;
    }
    return (u16)((*(u16 *)(a + 0x32) - *(u16 *)(b + 0x32)) + ((*(u16 *)(b + 0x84) + *(u16 *)(a + 0x86)) - *(u16 *)(a + 0x84))) <= *(s16 *)(a + 0x86) + *(s16 *)(b + 0x86);
}
/* Scans the active actor pointer list for the first object whose header bytes 2/3 are 1/0 and whose
 * horizontal radius and vertical extent overlap the probe actor. Returns that actor or null. The only current
 * caller is the Holy Pedestal activation-effect actor; the exact engine-level meaning of header class 1/0
 * remains unresolved. */
u8 *f_FindOverlappingActiveType1Class0Actor(u8 *a)
{
    u8 **l = g_ActorListCPrevious;
    u8 *p;

    g_ActorLoopCount_u8 = g_ActorListCPreviousCount;
    while (g_ActorLoopCount_u8 != 0) {
        p = *l;
        g_ActorLoopCount_u8--;
        l++;
        if ((p[0] & 1) && p[2] == 1 && p[3] == 0 && cyl_test(a, p)) {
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
void func_8010A9A8(u8 *a, u8 *b)
{
    s16 ang;
    s32 d;
    s32 k;
    s16 t;

    if (!(*(u16 *)(a + 0x17E) & 0x200) && f_TestActorCylinderOverlapWithRadius(a, b, *(s16 *)(b + 0x80) * 4) != 0) {
        ang = g_ContactAngle_u16 + 0x800;
        b[0x2B] = 1;
        if (g_ScriptedInteractionMode == 0) {
            k = *(u16 *)(a + 0x140) - 0x400;
            d = ratan2(-(s16)(*(u16 *)(b + 0x36) - *(u16 *)(a + 0x36)), (s16)(*(u16 *)(b + 0x2E) - *(u16 *)(a + 0x2E))) << 4;
            t = d - k * 16;
            if (abs(t) < 0x1000) {
                D_1F80018E = 0x4101;
                D_1F80018C = *(u16 *)(a + 0x140) - 0x400;
                D_800BF840 = 0x42;
            } else {
                s32 m = *(u16 *)(a + 0x140) + 0x400;
                t = d - m * 16;
                if (abs(t) < 0x1000) {
                    D_1F80018C = m;
                    D_1F80018E = 0x4201;
                    D_800BF840 = 0x43;
                }
            }
        }
        if (*(s16 *)(a + 0x80) + *(s16 *)(b + 0x80) + 0x50 >= D_1F80008C_u16) {
            b[0x2B] = 2;
            if (*(s16 *)(a + 0x80) + *(s16 *)(b + 0x80) >= D_1F80008C_u16) {
                s32 x = (rcos(ang) * (*(s16 *)(a + 0x80) + *(s16 *)(b + 0x80))) >> 12;
                s32 z = rsin(ang) * (*(s16 *)(a + 0x80) + *(s16 *)(b + 0x80));
                *(s16 *)(a + 0x2E) = *(s16 *)(b + 0x2E) + x;
                *(s16 *)(a + 0x36) = *(s16 *)(b + 0x36) - (z >> 12);
            }
        }
    }
}

extern u8 g_SceneState[];
extern u8 g_WarpRequested;
extern u8 g_GameplayPhase;
static inline void Snap_abb0(u8 *p, s32 x, s32 z)
{
    S16_AT(p, 0x2E) = x;
    S16_AT(p, 0x36) = z;
    f_ResetTombaControlState(p);
}
s32 func_8010ABB0(u8 *a)
{
    u8 *e = g_SceneState;
    s32 f1;
    s32 f;
    s32 k;
    s32 x;

    f = (s8)e[5];
    f1 = f | e[0x31];
    f = f1 | a[0x17B];
    k = a[0x2A];
    switch (k) {
    case 1:
        x = S16_AT(a, 0x2E);
        if (x < 0x1A67) {
            if (S16_AT(a, 0x32) < -0x1450 && f == 0) {
                e[0x31] = 7;
                S16_AT(e, 0x32) = 0x815;
            }
            if (S16_AT(a, 0x32) < -0x1388) {
                Snap_abb0(a, 0x1A66, 0x293B);
            }
        } else if (x < 0x1B35) {
            if (S16_AT(a, 0x32) >= -0xF13 && f == 0) {
                f_ResetTombaControlState(a);
                S16_AT(e, 0x32) = 0x703;
                e[0x31] = k;
                g_GameplayPhase = k;
            }
            if (S16_AT(a, 0x32) >= -0x10FF) {
                Snap_abb0(a, 0x1B34, 0x279B);
            }
        }
        break;
    case 5:
        if (S16_AT(a, 0x2E) >= 0x3480) {
            if (S16_AT(a, 0x32) >= -0xF13 && f == 0) {
                e[0x31] = 7;
                S16_AT(e, 0x32) = 0x809;
            }
            if (S16_AT(a, 0x32) < -0x4000) {
                S16_AT(a, 0x32) = -0x4000;
            }
            Snap_abb0(a, 0x3480, 0x1040);
        }
        break;
    case 0x25:
        if (S16_AT(a, 0x2E) < 0x1DBC) {
            if (S16_AT(a, 0x32) < -0x1450 && f == 0) {
                e[0x31] = 7;
                S16_AT(e, 0x32) = 0x816;
            }
            Snap_abb0(a, 0x1DBB, 0x2ACA);
        }
        break;
    case 0x23:
        if (S16_AT(a, 0x2E) >= 0x332D) {
            if (f1 == 0) {
                g_GameplayPhase = 9;
                e[0x31] = 7;
                S16_AT(e, 0x32) = 0x811;
            }
            S16_AT(a, 0x182) = 0;
            S16_AT(a, 0x44) = 0;
        }
        break;
    }
    return g_WarpRequested;
}

u8 func_8010AE10(u8 *a)
{
    u8 *g = g_SceneState;
    s32 f = a[0x17B];

    f |= (s8)g[5];
    f |= g[0x31];
    switch (a[0x2A]) {
    case 4:
    case 5:
        if (S16_AT(a, 0x2E) < 0x3472) {
            if (S16_AT(a, 0x32) >= -0xF13 && f == 0) {
                g[0x31] = 7;
                S16_AT(g, 0x32) = 0x802;
            }
            if (S16_AT(a, 0x32) < -0x4000) {
                S16_AT(a, 0x32) = -0x4000;
            }
            S16_AT(a, 0x2E) = 0x3471;
            S16_AT(a, 0x36) = 0x1043;
            f_ResetTombaControlState(a);
        }
        break;
    case 0x14:
        if (S16_AT(a, 0x36) >= 0x1153 && S16_AT(a, 0x32) >= -0x22CD) {
            if (f == 0) {
                g[0x31] = 7;
                S16_AT(g, 0x32) = 0x812;
            }
            S16_AT(a, 0x2E) = 0x3680;
            S16_AT(a, 0x36) = 0x1167;
            f_ResetTombaControlState(a);
        }
        break;
    }
    return g_WarpRequested;
}

s32 func_8010AF38(u8 *a) {
    s8 *g = (s8 *)g_SceneState;
    s32 b;
    s32 c;
    s32 x;
    c = g[5];
    c |= (u8)g[0x31];
    b = c;
    x = a[0x17B];
    c |= x;
    switch (a[0x2A]) {
    case 1:
        if (S16_AT(a, 0x2E) >= 0x1A4A) {
            if (S16_AT(a, 0x32) >= -0x1553 && c == 0) {
                g[0x31] = 7;
                S16_AT(g, 0x32) = 0x804;
            }
            S16_AT(a, 0x2E) = 0x1A4A;
            S16_AT(a, 0x36) = 0x2962;
            f_ResetTombaControlState(a);
        }
        break;
    case 0x14:
        if (S16_AT(a, 0x36) < 0x11DE) {
            if (S16_AT(a, 0x32) >= -0x22CD) {
                if (c == 0) {
                    g[0x31] = 7;
                    S16_AT(g, 0x32) = 0x80D;
                }
                S16_AT(a, 0x2E) = 0x3680;
                S16_AT(a, 0x36) = 0x11DD;
                f_ResetTombaControlState(a);
            }
        }
        break;
    case 0x23:
        if (S16_AT(a, 0x2E) < 0x320E && S16_AT(a, 0x32) >= -0x1643) {
            if (b == 0) {
                g_GameplayPhase = 9;
                g[0x31] = 7;
                S16_AT(g, 0x32) = 0x803;
            }
            S16_AT(a, 0x182) = 0;
            S16_AT(a, 0x44) = 0;
        }
        break;
    case 0x25:
        if (S16_AT(a, 0x2E) >= 0x1D9B) {
            if (S16_AT(a, 0x32) >= -0x1553 && c == 0) {
                g[0x31] = 7;
                S16_AT(g, 0x32) = 0x805;
            }
            S16_AT(a, 0x2E) = 0x1D9B;
            S16_AT(a, 0x36) = 0x2B08;
            f_ResetTombaControlState(a);
        }
        break;
    }
    return g_WarpRequested;
}

extern u8 g_AreaSection;
u8 func_8010AE10(u8 *a);
void func_8010B104(u8 *a)
{
    u8 *g = g_SceneState;

    if (g[0xE] != 0 || a[0] == 2) {
        return;
    }
    if (g_AreaSection < 9) {
        if (func_8010ABB0(a) != 0) {
            g_ScriptedInteractionMode = 2;
            if (g_GameplayPhase == 9) {
                g[7] = 4;
            } else {
                g[7] = 2;
            }
        }
    } else if (g_AreaSection < 0x10) {
        if (((s32 (*)(u8 *))func_8010AE10)(a) != 0) {
            g_ScriptedInteractionMode = 2;
            g[7] = 2;
        }
    } else {
        if (func_8010AF38(a) != 0) {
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
void func_8010B1E8(u8 *a) {
    s32 i;
    PoolPt *p;
    s16 dx;
    s16 dz;

    if (a[0x2A] >= 3) {
        return;
    }
    for (i = 0; i < 3; i++) {
        dx = U16_AT(a, 0x2E) - D_801418BC[i].x;
        dz = U16_AT(a, 0x36) - D_801418BC[i].z;
        if ((u16)SquareRoot0(dx * dx + dz * dz) <= S16_AT(a, 0x80) + 0x28 &&
            (u16)(U16_AT(a, 0x84) + (U16_AT(a, 0x32) - D_801418BC[i].y + 0x50)) <= S16_AT(a, 0x86) + 0x50) {
            if (S16_AT(a, 0x4A) < 0 && f_CanTombaTakeDamage(a) != 0) {
                a[0x2B] = ratan2(-dz, dx) >> 4;
                f_ApplyTombaEnvironmentalDamage(a, 1);
            }
            return;
        }
    }
}

extern s16 g_WaterHeight_s16;
extern s16 g_GroundHeight_s16;
extern u8 g_TimeStopped;
extern u8 g_TombaSupportTransitionClass_s8Array;
/* func_8010F110, inlined */
static inline void func_8010F110_inl(u8 *a) {
    if (func_8012DE84(a, S16_AT(a, 0x32)) != 0) {
        g_WaterHeight_s16 = g_GroundHeight_s16;
    }
    if (g_ScriptedInteractionMode == 0) {
        a[4] = 1;
    }
    if (a[5] == 0x2A) {
        a[0x181] = 1;
        return;
    }
    if (a[0x78] != 0 && a[5] == 3) {
        a[0x29] = 1;
        a[0x181] = 1;
    } else {
        if (a[0x144] == 1) {
            a[0x144] = 0;
        }
        if (a[5] == 6) {
            a[5] = 0x32;
            a[0x149] = (a[0x149] & 1) | 2;
        } else {
            a[5] = 0x1D;
            a[6] = 0;
        }
    }
    a[7] = 0;
    if (a[0x146] != 0 || a[0x145] == 0) {
        S16_AT(a, 0x4A) = 0;
    }
    a[0x145] = 0;
}
void func_8010B328(u8 *a) {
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
    if (a[0] == 2) {
        return;
    }
    if (a[0x181] != 0 && (a[4] != 1 || a[5] >= 2)) {
        return;
    }
    func_8010B1E8(a);
    k = U16_AT(a, 0x6A) & 0xF00;
    if (!(U16_AT(a, 0x6A) & 0x8000)) {
        return;
    }
    g[0x16] = 0;
    if (k == 0x100 || k == 0x200) {
        if (a[4] == 2) {
            return;
        }
        if (a[0x145] & 1) {
            return;
        }
        if (U16_AT(a, 0x17E) & 0x100) {
            if (a[0x146] == 4 && g_TombaSupportTransitionClass_s8Array != 0) {
                return;
            }
            if (a[5] == 0x2C) {
                return;
            }
            func_8010F110_inl(a);
            return;
        }
        if (g_ScriptedInteractionMode != 0) {
            return;
        }
        a[0] = 3;
        S16_AT(a, 0x6A) = 0;
        a[4] = 2;
        a[5] = 4;
        a[6] = 0;
        a[7] = 0;
    } else if (k == 0x700) {
        if (g_ScriptedInteractionMode != 0) {
            return;
        }
        a[0] = 3;
        a[4] = 2;
        a[5] = 5;
        a[6] = 0;
        a[7] = 0;
    }
}

extern s32 g_ContactAngle_s32;
extern s32 D_1F800098;
/* Resolves Tomba's contact with an interactive cylindrical actor part, including radial bounds, vertical
 * support, side classification, and actor interaction state. */
s32 f_ResolveTombaInteractiveCylinderContact(u8 *a, u8 *b, u8 *c) {
    s16 dx, dz, dy, e, f, v;
    u16 h, bh, ah;
    u16 r;
    s32 ang, s, t, m;
    s32 o;

    o = 0;
    if (b[3] == 5) {
        o = -70;
    }
    dx = U16_AT(a, 0x2E) - (U16_AT(c, 0x2C) + o);
    dz = U16_AT(a, 0x36) - U16_AT(c, 0x34);
    r = SquareRoot0(dx * dx + dz * dz);
    if (r > S16_AT(a, 0x80) + S16_AT(b, 0x80)) {
        return 0;
    }
    dy = U16_AT(a, 0x32) - U16_AT(c, 0x30);
    ah = U16_AT(a, 0x84); bh = U16_AT(b, 0x84); h = ah + bh;
    if ((u16)(dy + h) > S16_AT(a, 0x86) + S16_AT(b, 0x86)) {
        return 0;
    }
    if (dy < 0) {
        dy = -dy;
        e = h;
        f = -h;
    } else {
        f = e = (U16_AT(b, 0x86) - bh) + (U16_AT(a, 0x86) - ah);
    }
    ang = ratan2(-dz, dx);
    s = S16_AT(a, 0x80) + S16_AT(b, 0x80) - (s16)r;
    g_ContactAngle_s32 = ang;
    if (s < e - dy || s < 3) {
        m = (rcos(ang) * (S16_AT(a, 0x80) + S16_AT(b, 0x80))) >> 12;
        t = rsin(g_ContactAngle_s32) * (S16_AT(a, 0x80) + S16_AT(b, 0x80));
        S16_AT(a, 0x2E) = m + (U16_AT(c, 0x2C) + o);
        MEMBER_AT(s16, a, 0x36) = U16_AT(c, 0x34) - (t >> 12);
        a[0x60] = 1;
        a[0x5F] = f_TestWrappedAngleSide((s16)g_ContactAngle_s32, S16_AT(a, 0x140), 1) + 2;
        if (f_TestWrappedAngleSide(S16_AT(a, 0x56), (s16)g_ContactAngle_s32, 0) != 0) {
            if (b[0x5F] == 1) {
                if (a[4] == 1 && a[5] != 0x13) {
                    s32 d = g_ContactAngle_s32;
                    a[5] = 0x13;
                    a[6] = 0;
                    a[7] = 0;
                    a[0x2B] = d >> 4;
                }
            } else if (a[0x165] != 0) {
                if (D_1F800098 != 1) {
                    goto ret1;
                }
                if (S16_AT(a, 0x44) < 0) {
                    dx = -S16_AT(a, 0x44);
                } else {
                    dx = S16_AT(a, 0x44);
                }
                if (dx <= 0x1A00) {
                    goto ret1;
                }
                if (a[4] != 1) {
                    goto ret1;
                }
                if (a[5] != 0x13) {
                    s32 d2 = g_ContactAngle_s32;
                    a[5] = 0x13;
                    a[6] = 0;
                    a[7] = 0;
                    a[0x2B] = d2 >> 4;
                    g_ContactAngle_s32 = (g_ContactAngle_s32 - 0x400) & 0xFFF;
                    if (g_ContactAngle_s32 < 0x800) {
                        b[0x2B] = 2;
                    } else {
                        b[0x2B] = 3;
                    }
                }
            }
        }
    ret1:
        return 1;
    }
    if (a[0x145] & 1) {
        return 0;
    }
    a[0x29] = 1;
    S32_AT(a, 0x30) = (S32_AT(c, 0x30) + f) << 16;
    S16_AT(b, 0x44) = S16_AT(a, 0x44);
    b[0x29] = 1;
    if (S16_AT(b, 0x62) != 0 && !(a[0] & 4) && a[0x145] == 2 && a[4] < 2) {
        if (f_IsJumpButtonHeld() != 0) {
            a[0x145] = 0;
            b[0x5E] = 2;
            a[0x148] = 0;
            S16_AT(a, 0x50) = 0;
            a[5] = 0x17;
            a[6] = 0;
            a[7] = 0;
            goto done;
        }
        if (a[5] != 0x17 || S16_AT(a, 0x4A) > 0x2C00) {
            a[0x145] = 0;
            b[0x5E] = 1;
            a[0x148] = 0;
            S16_AT(a, 0x50) = 0;
            a[5] = 0x17;
            a[6] = 0;
            a[7] = 0;
            goto done;
        }
    }
    f_ApplyTombaSupportedContactState(a);
    b[0x5E] = 0;
done:
    return 2;
}

s32 func_8010B9FC(u8 *a, u8 *b)
{
    s16 dx, dz, dy, e, f;
    u16 h, bh, ah;
    u16 r;
    s16 lim;
    s32 k;

    dx = U16_AT(a, 0x2E) - U16_AT(b, 0x2E);
    dz = U16_AT(a, 0x36) - U16_AT(b, 0x36);
    r = SquareRoot0(dx * dx + dz * dz);
    if (r > S16_AT(a, 0x80) + S16_AT(b, 0x80)) {
        return -1;
    }
    dy = U16_AT(a, 0x32) - U16_AT(b, 0x32);
    bh = U16_AT(b, 0x84); ah = U16_AT(a, 0x84); h = bh + ah;
    if ((u16)(dy + h) > S16_AT(a, 0x86) + S16_AT(b, 0x86)) {
        return -1;
    }
    if (dy < 0) {
        dy = -dy;
        e = h;
        f = -h;
    } else {
        f = e = U16_AT(b, 0x86) - bh + (U16_AT(a, 0x86) - ah);
    }
    g_ContactAngle = ratan2(-dz, dx);
    if (f < 0 && e - dy < 0x1A) {
        if (a[0x145] & 1) {
            return -1;
        }
        S32_AT(a, 0x30) = (S16_AT(b, 0x32) + f) << 16;
        f_ApplyTombaSupportedContactState(a);
        return 2;
    }
    if (S16_AT(a, 0x2E) > S16_AT(b, 0x2E)) {
        dx = 0x50;
    } else {
        dx = 0xA0;
    }
    if (dy < dx) {
        if (S16_AT(a, 0x4A) < 0) {
            S16_AT(a, 0x4A) = 0;
        }
        if ((s16)r < S16_AT(a, 0x80) + S16_AT(b, 0x80) - 0x32 && b[0x29] == 0) {
            S16_AT(a, 0x32) = U16_AT(b, 0x32) - U16_AT(a, 0x84);
            f_ApplyTombaSupportedContactState(a);
            if (S16_AT(a, 0x16E) == 0) {
                return 2;
            }
            if (g_ScriptedInteractionMode == 0) {
                g_ScriptedInteractionMode = 2;
                b[0x46] = 2;
            }
            f_ClearTombaInteractionState(a);
            a[4] = 4;
            a[0x146] = 0;
            a[5] = 0x21;
            a[6] = 0;
            a[7] = 0;
            f_SetTombaAnimationIfChanged(a, 4, 3);
            if (S16_AT(a, 0x2E) > S16_AT(b, 0x2E)) {
                b[0x29] = 3;
            } else {
                b[0x29] = 2;
            }
        }
        return 2;
    }
    if (S16_AT(a, 0x80) + S16_AT(b, 0x80) - (s16)r < (k = e - dy)) {
        if (!(a[0] & 4)) {
            s32 m = (rcos(g_ContactAngle) * (S16_AT(a, 0x80) + S16_AT(b, 0x80))) >> 12;
            s32 t = rsin(g_ContactAngle) * (S16_AT(a, 0x80) + S16_AT(b, 0x80));
            S16_AT(a, 0x2E) = U16_AT(b, 0x2E) + m;
            S16_AT(a, 0x36) = U16_AT(b, 0x36) - (t >> 12);
        }
        if (k >= 0x92) {
            a[0x60] = 1;
        }
        a[0x5F] = f_TestWrappedAngleSide((s16)g_ContactAngle, S16_AT(a, 0x140), 1) + 2;
        return 1;
    }
    if (a[0x145] & 1) {
        return -1;
    }
    S32_AT(a, 0x30) = (S16_AT(b, 0x32) + f) << 16;
    f_ApplyTombaSupportedContactState(a);
    return 2;
}

s32 func_8010BDE4(u8 *a, u8 *b)
{
    s16 dx, dz;
    u16 d;
    s16 dy;
    u16 hh;
    s16 oy;

    if (a[0x145] & 1) {
        return -1;
    }
    dx = *(u16 *)(a + 0x2E) - *(u16 *)(b + 0x2E);
    dz = *(u16 *)(a + 0x36) - *(u16 *)(b + 0x36);
    d = SquareRoot0(dx * dx + dz * dz);
    if (*(s16 *)(a + 0x80) + *(s16 *)(b + 0x80) < d) {
        return -1;
    }
    dy = *(u16 *)(a + 0x32) - *(u16 *)(b + 0x32);
    hh = *(u16 *)(b + 0x84) + *(u16 *)(a + 0x84);
    if ((u16)(dy + hh) > *(s16 *)(a + 0x86) + *(s16 *)(b + 0x86)) {
        return -1;
    }
    if (dy < 0) {
        oy = -hh;
    } else {
        oy = (*(u16 *)(b + 0x86) - *(u16 *)(b + 0x84)) + (*(u16 *)(a + 0x86) - *(u16 *)(a + 0x84));
    }
    g_ContactAngle = ratan2(-dz, dx);
    b[0x29] = 1;
    *(s32 *)(a + 0x30) = (*(s16 *)(b + 0x32) + oy) << 16;
    f_ApplyTombaSupportedContactState(a);
    return 2;
}

void func_8010BF50(u8 *a, u8 *b, u8 *c)
{
    s16 dx;
    s16 dz;
    s16 dy;
    s16 h;
    s16 k;

    if (a[0x145] & 1) {
        return;
    }
    dx = *(u16 *)(a + 0x2E) - *(u16 *)(c + 0x2C);
    dz = *(u16 *)(a + 0x36) - *(u16 *)(c + 0x34);
    if ((u16)SquareRoot0(dx * dx + dz * dz) > *(s16 *)(a + 0x80) + *(s16 *)(b + 0x80)) {
        return;
    }
    dy = *(u16 *)(a + 0x32) - *(u16 *)(c + 0x30);
    h = *(u16 *)(b + 0x84) + *(u16 *)(a + 0x84);
    if ((u16)(dy + h) > *(s16 *)(a + 0x86) + *(s16 *)(b + 0x86)) {
        return;
    }
    if (dy < 0) {
        k = -h;
    } else {
        k = (*(u16 *)(b + 0x86) - *(u16 *)(b + 0x84)) + (*(u16 *)(a + 0x86) - *(u16 *)(a + 0x84));
    }
    g_ContactAngle = ratan2(-dz, dx);
    b[0x29] = 1;
    *(s32 *)(a + 0x30) = (*(s16 *)(c + 0x30) + k) << 16;
    f_ApplyTombaSupportedContactState(a);
}

void func_8010C0BC(u8 *a, u8 *b)
{
    s16 dx = *(s16 *)(a + 0x2E) - *(s16 *)(b + 0x2E);
    s16 dz = *(s16 *)(a + 0x36) - 0x1040;

    if ((u16)SquareRoot0(dx * dx + dz * dz) <= *(s16 *)(a + 0x80) + *(s16 *)(b + 0x80)
        && (u16)(*(s16 *)(a + 0x32) - *(s16 *)(b + 0x32) + (*(s16 *)(a + 0x84) + *(s16 *)(b + 0x84))) <= *(s16 *)(a + 0x86) + *(s16 *)(b + 0x86)) {
        g_ContactAngle = ratan2(-dz, dx);
        a[0x5F] = f_TestWrappedAngleSide((s16)g_ContactAngle, *(s16 *)(a + 0x140), 1) + 2;
        if (!(a[0] & 4)) {
            s32 temp_s0 = (s32) (rcos(g_ContactAngle) * (S16_AT(a, 0x80) + S16_AT(b, 0x80))) >> 0xC;
            s32 temp_lo = rsin(g_ContactAngle) * (S16_AT(a, 0x80) + S16_AT(b, 0x80));
            S16_AT(a, 0x2E) = (s16) (U16_AT(b, 0x2E) + temp_s0);
            S16_AT(a, 0x36) = (s16) (0x1040 - (temp_lo >> 0xC));
        }
    }
}

extern u8 g_Tomba[];
void func_8010C22C(u8 *a, u8 *b)
{
    u8 *g = g_Tomba;
    s16 dx = *(s16 *)(a + 0x2E) - *(s16 *)(b + 0x2E);
    s16 dz = *(s16 *)(a + 0x36) - 0x1040;
    u16 d = SquareRoot0(dx * dx + dz * dz);
    u16 y;

    if (*(s16 *)(a + 0x80) + *(s16 *)(b + 0x80) < d) {
        return;
    }
    y = *(s16 *)(a + 0x32) - *(s16 *)(b + 0x32) + (*(s16 *)(a + 0x84) + *(s16 *)(b + 0x84));
    if (y > *(s16 *)(a + 0x86) + *(s16 *)(b + 0x86)) {
        return;
    }
    if (g[4] != 1) {
        return;
    }
    if (b[0] == 1 && !(a[0x46] & 1)) {
        b[0x2B] = 1;
        f_ApplyActiveColliderBlockingResponse(a, b, 0, 0);
        g_ScriptedInteractionMode = 2;
        g_Tomba[0] |= 4;
        return;
    }
    f_ApplyActiveColliderImpactResponse(a, b, 0, 0);
}

extern s32 SquareRoot0();
extern s32 ratan2();
s32 func_8010C378(u8 *a, u8 *b, u8 *c)
{
    s16 dx = U16_AT(a, 0x2E) - U16_AT(c, 0x2C);
    s16 dz = U16_AT(a, 0x36) - U16_AT(c, 0x34);
    s32 d = SquareRoot0(dx * dx + dz * dz);
    s16 dy;
    s16 h;
    s16 e;
    s16 y0;
    s16 t;
    s32 ang;

    if ((u16)d > S16_AT(a, 0x80) + S16_AT(b, 0x80)) {
        return -1;
    }
    dy = U16_AT(a, 0x32) - U16_AT(c, 0x30);
    h = U16_AT(b, 0x84) + U16_AT(a, 0x84);
    if ((u16)(dy + h) > S16_AT(a, 0x86) + S16_AT(b, 0x86)) {
        return -1;
    }
    ang = ratan2(-dz, dx);
    e = U16_AT(a, 0x80) + U16_AT(b, 0x80) - d;
    y0 = dy;
    g_ContactAngle = ang;
    if (dy < 0) {
        dy = -dy;
    } else {
        h = (U16_AT(b, 0x86) - U16_AT(b, 0x84)) + (U16_AT(a, 0x86) - U16_AT(a, 0x84));
    }
    t = h - dy;
    if (y0 < -(S16_AT(a, 0x84) / 2)) {
        return e >= t;
    }
    if (e < t) {
        return 2;
    }
    return 3;
}

static inline void push_inl(u8 *a, u8 *b) {
    s32 s = (rcos(g_ContactAngle) * (S16_AT(a, 0x80) + S16_AT(b, 0x80))) >> 12;
    s32 c = rsin(g_ContactAngle) * (S16_AT(a, 0x80) + S16_AT(b, 0x80));
    S16_AT(a, 0x2E) = U16_AT(b, 0x2E) + s;
    S16_AT(a, 0x36) = U16_AT(b, 0x36) - (c >> 12);
}
static inline s32 near_inl(u8 *a, u8 *p) {
    s16 dx = U16_AT(a, 0x2E) - U16_AT(p, 0x2C);
    s16 dz = U16_AT(a, 0x36) - U16_AT(p, 0x34);

    if ((u16)SquareRoot0(dx * dx + dz * dz) > S16_AT(a, 0x80) + 0x64) {
        return 0;
    }
    if ((u16)((U16_AT(a, 0x32) - U16_AT(p, 0x30)) + (u16)(U16_AT(a, 0x84) + 0x32)) > S16_AT(a, 0x86) + 0x64) {
        return 0;
    }
    g_ContactAngle = ratan2(-dz, dx);
    return 1;
}
void func_8010C538(u8 *a, u8 *b) {
    s32 r;

    if (S16_AT(a, 0x16E) == 0) {
        return;
    }
    if (b[0xBF] != 0) {
        return;
    }
    if (b[3] & 0x80) {
        r = f_ClassifyTombaActorCylinderContact(a, b, 1);
        if (r < 0) {
            return;
        }
    } else {
        r = func_8010C378(a, b, *(s32 *)(b + 0xC0));
        if (r < 0) {
            if (U16_AT(a, 0x17E) & 0x200) {
                return;
            }
            if (g_ScriptedInteractionMode != 0) {
                return;
            }
            if (a[0] & 6) {
                return;
            }
            if ((u32)(b[0x46] - 1) >= 2) {
                return;
            }
            if (near_inl(a, *(u8 **)(b + 0xD4)) == 0) {
                return;
            }
            if (b[0x46] == 1 || S16_AT(a, 0x16E) == 1) {
                goto tail;
            }
            if (b[0x46] == 2) {
                b[0x46] = 3;
                a[0] = 2;
                b[0] = 2;
                a[5] = 0x18;
                a[6] = 0;
                a[7] = 0;
            }
            return;
        }
    }
    switch (a[0x144]) {
    case 1:
        if (!(b[0] & 0x18) && r < 2) {
            if (b[3] & 0x80) {
                f_StartActorImpactOrTombaRebound(b, -0x7FFF, 3, 0x1C);
            } else if (b[0x5E] != 0) {
                f_StartActorImpactOrTombaRebound(b, -0x7FF7, 3, 0x1C);
            }
            return;
        }
        goto def;
    case 2:
        if (!(b[0] & 0xA)) {
            return;
        }
        if (U16_AT(a, 0x17E) & 0x200) {
            return;
        }
        if (a[0] & 4) {
            return;
        }
        push_inl(a, b);
        return;
    default:
    def:
        if (U16_AT(a, 0x17E) & 0x200) {
            return;
        }
        if (!(a[0] & 4)) {
            push_inl(a, b);
        }
    tail:
        a[0x2B] = g_ContactAngle >> 4;
        f_TryApplyTombaActorDamage(a, b, 1, 0);
        break;
    }
}

extern u8 D_1F800253;
static inline s32 c90c_chk(u8 *a, u8 *c)
{
    s16 dx, dz;
    u16 r;

    dx = U16_AT(a, 0x2E) - U16_AT(c, 0x2C);
    dz = U16_AT(a, 0x36) - U16_AT(c, 0x34);
    r = SquareRoot0(dx * dx + dz * dz);
    if (r > S16_AT(a, 0x80) + 40) {
        return 0;
    }
    {
        s32 dy = U16_AT(a, 0x32) - U16_AT(c, 0x30);
        s32 hh = U16_AT(a, 0x84) + 25;
        if ((u16)(dy + hh) > S16_AT(a, 0x86) + 50) {
            return 0;
        }
    }
    g_ContactAngle = ratan2(-dz, dx);
    return 1;
}
s32 func_8010C90C(u8 *a, u8 *b)
{
    s16 dx, dz, dy, e, f;
    u16 h, bh, ah;
    u16 r;

    if (c90c_chk(a, *(u8 **)(b + 0xCC))) {
        a[0x2B] = g_ContactAngle >> 4;
        f_TryApplyTombaActorDamage(a, b, 1, 1);
        return 1;
    }
    dx = U16_AT(a, 0x2E) - U16_AT(b, 0x2E);
    dz = U16_AT(a, 0x36) - U16_AT(b, 0x36);
    r = SquareRoot0(dx * dx + dz * dz);
    if (r > S16_AT(a, 0x80) + S16_AT(b, 0x80)) {
        return 0;
    }
    dy = U16_AT(a, 0x32) - U16_AT(b, 0x32);
    ah = U16_AT(a, 0x84); bh = U16_AT(b, 0x84); h = ah + bh;
    if ((u16)(dy + h) > S16_AT(a, 0x86) + S16_AT(b, 0x86)) {
        return 0;
    }
    if (dy < 0) {
        dy = -dy;
        e = h;
        f = -h;
    } else {
        f = e = U16_AT(b, 0x86) - bh + (U16_AT(a, 0x86) - ah);
    }
    g_ContactAngle = ratan2(-dz, dx);
    if (f < 0 && e - dy < 0x1A) {
        if (a[0x145] & 1) {
            return 0;
        }
    } else if (S16_AT(a, 0x80) + S16_AT(b, 0x80) - (s16)r < e - dy) {
        if (!(a[0] & 4)) {
            s32 m = (rcos(g_ContactAngle) * (S16_AT(a, 0x80) + S16_AT(b, 0x80))) >> 12;
            s32 t = rsin(g_ContactAngle) * (S16_AT(a, 0x80) + S16_AT(b, 0x80));
            S16_AT(a, 0x2E) = U16_AT(b, 0x2E) + m;
            S16_AT(a, 0x36) = U16_AT(b, 0x36) - (t >> 12);
        }
        a[0x5F] = f_TestWrappedAngleSide((s16)g_ContactAngle, S16_AT(a, 0x140), 1) + 2;
        a[0x2B] = g_ContactAngle >> 4;
        f_TryApplyTombaActorDamage(a, 0, 1, 1);
        return 1;
    }
    if (f <= 0) {
        if (a[0x145] & 1) {
            return 0;
        }
        a[0x29] = 1;
        {
            s32 by = S16_AT(b, 0x32);
            S16_AT(a, 0x4A) = 0;
            S32_AT(a, 0x30) = (by + f) << 16;
        }
        b[0x29] = 1;
        if (a[4] < 2) {
            if (a[5] != 0x18) {
                a[0x29] = 1;
                a[0x145] = 0;
                S16_AT(a, 0x50) = 0;
                a[0x148] = 0;
                a[5] = 0x18;
                a[6] = 0xE;
                a[7] = 0;
            }
        } else {
            f_ApplyTombaSupportedContactState(a);
        }
        return 2;
    }
    if (D_1F800098 == 0) {
        {
            s32 by = S16_AT(b, 0x32);
            D_1F800253 = 4;
            S32_AT(a, 0x30) = (by + f) << 16;
        }
        if (a[0x145] == 1) {
            if (S16_AT(a, 0x4A) < 0) {
                S16_AT(a, 0x4A) = 0;
            }
        }
    }
    a[0x2B] = g_ContactAngle >> 4;
    f_TryApplyTombaActorDamage(a, 0, 1, 1);
    return 3;
}

void func_8010CD84(u8 *a, u8 *b)
{
    s32 r;

    if (*(u16 *)(a + 0x17E) & 0x200) {
        return;
    }
    r = f_ClassifyTombaActorCylinderContact(a, b, 0);
    if (r < 0) {
        return;
    }
    if (a[0x144] == 1 && r < 2) {
        if (*(s16 *)(a + 0x17E) & 0x8000) {
            f_ResolveTombaRadialContactAndSide(a, b);
            return;
        }
        f_StartActorImpactOrTombaRebound(b, -0x7FFC, 0x10, 0x1E);
        return;
    }
    if (!(a[0] & 4)) {
        s32 temp_s0 = (s32) (rcos(g_ContactAngle) * (S16_AT(a, 0x80) + S16_AT(b, 0x80))) >> 0xC;
        s32 temp_lo = rsin(g_ContactAngle) * (S16_AT(a, 0x80) + S16_AT(b, 0x80));
        S16_AT(a, 0x2E) = (s16) (U16_AT(b, 0x2E) + temp_s0);
        S16_AT(a, 0x36) = (s16) (U16_AT(b, 0x36) - (temp_lo >> 0xC));
    }
    a[0x60] = 1;
    a[0x5F] = f_TestWrappedAngleSide((s16)g_ContactAngle, *(s16 *)(a + 0x140), 1) + 2;
}

extern s32 rsin();
extern s32 rcos();
extern void f_ApplyTombaSupportedContactState();
extern s32 f_TestWrappedAngleSide();
extern s32 f_PlaySoundEffect();
extern s32 f_SpawnTombaTerrainContactEffect();
void func_8010CED8(u8 *a, u8 *b)
{
    s16 dx, dz, dy, oy, hh, pen, ady;
    u16 r;
    s32 t;
    s32 v;
    s32 an;
    s32 sa;

    dx = U16_AT(a, 0x2E) - U16_AT(b, 0x2E);
    dz = U16_AT(a, 0x36) - U16_AT(b, 0x36);
    r = SquareRoot0(dx * dx + dz * dz);
    if (r > S16_AT(a, 0x80) + S16_AT(b, 0x80)) {
        return;
    }
    dy = U16_AT(a, 0x32) - U16_AT(b, 0x32);
    {
    u16 bh = U16_AT(b, 0x84);
    u16 ah = U16_AT(a, 0x84);
    do {
        hh = bh + ah;
    } while (0);
    ady = dy;
    { register s32 s __asm__("$4"); s = (u16)(dy + hh);
    if (s > (s16)(U16_AT(a, 0x86)) + S16_AT(b, 0x86)) { return; } }
    if (0) {
        return;
    }
    if (dy < 0) {
        ady = -dy;
        pen = hh;
        oy = -hh;
    } else {
        pen = (U16_AT(b, 0x86) - bh) + (U16_AT(a, 0x86) - ah);
        oy = pen;
    }
    }
    g_ContactAngle = ratan2(-dz, dx);
    if (oy < 0 && pen - ady < 0x28) {
        goto vertical;
    }
    if (S16_AT(a, 0x80) + S16_AT(b, 0x80) - (s16)r < pen - ady) {
        if (pen - ady >= 0x92) {
            a[0x60] = 1;
        }
        v = f_TestWrappedAngleSide(*(s16 *)&g_ContactAngle, S16_AT(a, 0x140), 1) + 2;
        a[0x5F] = v;
        if (a[0] & 4) {
            return;
        }
        if (v & 1) {
            an = U16_AT(a, 0x140);
        } else {
            an = U16_AT(a, 0x140) + 0x800;
        }
        if (b[3] == 5) {
            sa = an << 16;
            sa >>= 16;
            dx = (u32)(rcos(sa) * (S16_AT(a, 0x80) + S16_AT(b, 0x80) - 6)) >> 12;
            dz = (u32)(rsin(sa) * (S16_AT(a, 0x80) + S16_AT(b, 0x80) - 6)) >> 12;
        } else {
            sa = an << 16;
            sa >>= 16;
            dx = (u32)(rcos(sa) * (S16_AT(a, 0x80) + S16_AT(b, 0x80))) >> 12;
            dz = (u32)(rsin(sa) * (S16_AT(a, 0x80) + S16_AT(b, 0x80))) >> 12;
        }
        U16_AT(a, 0x2E) = U16_AT(b, 0x2E) + dx;
        U16_AT(a, 0x36) = U16_AT(b, 0x36) - dz;
        return;
    }
vertical:
    *(s32 *)(a + 0x30) = (S16_AT(b, 0x32) + oy) << 16;
    if (a[0x145] & 1) {
        return;
    }
    S16_AT(a, 0x44) = (s16)U16_AT(a, 0x44) >> 1;
    if (a[0x46] == 0xE5) {
        if (S8_AT(b, 0x29) < 2) {
            b[0x29] = 2;
            return;
        }
        if (b[0x29] < 2) {
            return;
        }
        if (++S8_AT(b, 0x29) < 4) {
            return;
        }
        f_ApplyTombaSupportedContactState(a);
        a[5] = 2;
        a[6] = 1;
        a[7] = 0;
        a[0x145] = 1;
        a[0x144] = 0;
        a[0x29] = 0;
        f_PlaySoundEffect(0x1D, 0, 0);
        S16_AT(a, 0x58) = 0;
        f_SetTombaAnimationIfChanged(a, 0x13, 2);
        if (a[0x181] == 0) {
            f_SpawnTombaTerrainContactEffect(a, a + 0x2C, 0);
        } else {
            a[0x181] = 0;
        }
        f_PlaySoundEffect(0xD, -6, 0);
        return;
    }
    b[0x29] = 1;
    a[0x29] = 1;
    if (a[4] < 2) {
        if (a[5] == 0x18) {
            return;
        }
        if (a[5] == 0x17 && S16_AT(a, 0x4A) < 0) {
            return;
        }
        S16_AT(a, 0x4A) = -0x4000;
        a[0x145] = 0;
        S16_AT(a, 0x50) = 0;
        a[0x148] = 0;
        a[5] = 0x18;
        a[6] = 0xF;
        a[7] = 0;
        return;
    }
    f_ApplyTombaSupportedContactState(a);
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
void func_8010D334(u8 *a, u8 *b)
{
    s16 dx, dz;
    s32 dy;
    s32 va, vb;
    s32 k;

    switch (b[3]) {
    case 0:
    case 5:
        if (g_TimeStopped != 0) {
            func_8001EC3C(a, b);
        }
        break;
    case 1:
        if (g_TimeStopped != 0) {
            break;
        }
        dx = U16_AT(a, 0x2E) - U16_AT(b, 0x2E);
        dz = U16_AT(a, 0x36) - U16_AT(b, 0x36);
        if ((SquareRoot0(dx * dx + dz * dz) & 0xFFFF) > S16_AT(a, 0x80) + S16_AT(b, 0x80)) {
            break;
        }
        dy = U16_AT(a, 0x32) - U16_AT(b, 0x32);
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
            if (a[0x164] != 0) {
                break;
            }
            S16_AT(a, 0x44) = S16_AT(a, 0x44) >> 1;
            LIFTTAIL(U16_AT(b, 0x32) + (U16_AT(a, 0x86) - U16_AT(a, 0x84)), 6, S16_AT(a, 0x4A) += 0x200);
        }
        break;
    case 2:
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
    case 3:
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
    case 4:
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
void func_8010D9AC(u8 *a, u8 *b) {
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

void func_8010DAF0(u8 *a, u8 *b)
{
    u8 *t = a + 0x60;
    u16 h = *(u16 *)(b + 0x86);

    *(u16 *)(b + 0x86) = *(s16 *)(b + 0x84) * 2 + 0x46;
    if (f_TestActorCylinderOverlap(a, b) == 0) {
        *(u16 *)(b + 0x86) = h;
        return;
    }
    *(u16 *)(b + 0x86) = h;
    if (a[0x5F] == 0x10) {
        switch (a[0x46] >> 1) {
        case 0:
        case 1: {
            s32 temp_s0 = (s32) (rcos(*(s16 *)(t + 8) + 0x800) * (S16_AT(a, 0x80) + S16_AT(b, 0x80))) >> 0xC;
            s32 temp_lo = rsin(*(s16 *)(t + 8) + 0x800) * (S16_AT(a, 0x80) + S16_AT(b, 0x80));
            S16_AT(a, 0x2E) = (s16) (U16_AT(b, 0x2E) + temp_s0);
            S16_AT(a, 0x36) = (s16) (U16_AT(b, 0x36) - (temp_lo >> 0xC));
            *(s16 *)(a + 0x32) = *(s16 *)(b + 0x32) + *(s16 *)(a + 0x84);
            break;
        }
        case 2:
        case 3:
            *(s16 *)(a + 0x2E) = *(s16 *)(b + 0x2E);
            *(s16 *)(a + 0x36) = *(s16 *)(b + 0x36);
            *(s16 *)(a + 0x32) = *(s16 *)(a + 0x84) + (*(s16 *)(b + 0x32) + (*(s16 *)(b + 0x86) - *(s16 *)(b + 0x84)));
            break;
        }
    }
    {
        s32 r = f_ApplyActiveColliderImpactResponse(a, b, 0, 0x200);

        b[0x2B] = 1;
        if (!(r & 0x80)) {
            g_ActorLoopCount_u8 = 0;
        }
    }
}

extern u16 D_1F80008C;
extern u16 D_1F80018E_u16;
extern u16 D_1F80018C_u16;
void func_8010DC80(u8 *a, u8 *b)
{
    s32 k;
    s32 g;
    s32 m;
    s32 c;
    s32 x, y;
    if (S16_AT(a, 0x17E) & 0x8200) {
        if (f_TestActorCylinderOverlapWithRadius(a, b, S16_AT(b, 0x80)) == 0) {
            return;
        }
        k = g_ContactAngle_u16 + 0x800;
        goto near;
    }
    if (f_TestActorCylinderOverlapWithRadius(a, b, S16_AT(b, 0x80) * 4) == 0) {
        return;
    }
    k = g_ContactAngle_u16 + 0x800;
    b[0x2B] = 1;
    if (g_ScriptedInteractionMode == 0) {
        m = U16_AT(a, 0x140) - 0x400;
        g = ratan2(-(s16)(U16_AT(b, 0x36) - U16_AT(a, 0x36)), (s16)(U16_AT(b, 0x2E) - U16_AT(a, 0x2E))) << 4;
        if (abs((s16)(g - m * 16)) < 0x1000) {
            D_1F80018E_u16 = 0x4100;
            D_1F80018C_u16 = U16_AT(a, 0x140) - 0x400;
            D_800BF840 = 0x42;
        } else {
            c = U16_AT(a, 0x140) + 0x400;
            if (abs((s16)(g - c * 16)) < 0x1000) {
                D_1F80018C_u16 = c;
                D_1F80018E_u16 = 0x4200;
                D_800BF840 = 0x43;
            }
        }
    }
    if (D_1F80008C > S16_AT(a, 0x80) + S16_AT(b, 0x80) + 0x50) {
        return;
    }
    b[0x2B] = 2;
near:
    if (S16_AT(a, 0x80) + S16_AT(b, 0x80) < D_1F80008C) {
        return;
    }
    x = (rcos((s16)k) * (S16_AT(a, 0x80) + S16_AT(b, 0x80))) >> 12;
    y = (rsin((s16)k) * (S16_AT(a, 0x80) + S16_AT(b, 0x80))) >> 12;
    U16_AT(a, 0x2E) = U16_AT(b, 0x2E) + x;
    U16_AT(a, 0x36) = U16_AT(b, 0x36) - y;
}

extern u8 **g_ActorListAPrevious;
extern u8 g_ActorListAPreviousCount;
extern u8 **g_ActorListBPrevious;
extern u8 g_ActorListBPreviousCount;
u8 *func_8010DEB4(void) {
    u8 **pp;
    u8 **qq;
    u8 *p;
    u8 *e = g_Tomba;
    pp = g_ActorListAPrevious;
    D_1F800080_u8Ptr = 0;
    for (g_ActorLoopCount_u8 = g_ActorListAPreviousCount; g_ActorLoopCount_u8 != 0;) {
        p = *pp++;
        g_ActorLoopCount_u8--;
        if ((p[0] & 1) && p[0xC] == 9 && p[2] == 0x17 &&
            f_TestActorCylinderOverlapWithRadius(e, p, *(s16 *)(p + 0x80) * 2) != 0) {
            D_1F800080_u8Ptr = p;
            g_ActorLoopCount_u8 = 0;
            p[0x2B] = 2;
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
            if (p[0] & 1) {
                if (p[2] == 0x32) {
                    if (f_TestActorCylinderOverlapWithRadius(e, p, *(s16 *)(p + 0x80)) != 0) {
                        g_ActorLoopCount_u8 = 0;
                        D_1F800080_u8Ptr = p;
                        p[0x2B] = 2;
                    }
                } else if (p[2] == 0x4E) {
                    if (p[0x5E] == 1) {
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
void func_8010E080(void)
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
void func_8010E2A4(void)
{
    u8 **q;
    u8 **p;
    u8 *a;
    u8 *b;
    q = g_ActorListA;
    g_ActorLoopCount2 = *(u8 *)&g_ActorListACount_s16;
    if (g_ActorListBCount_s16 == 0) {
        return;
    }
    while (g_ActorLoopCount2 != 0) {
        a = *q;
        g_ActorLoopCount2--;
        q++;
        if (a[0] != 2 && !(a[0] & 8)) {
            p = g_ActorListB;
            g_ActorLoopCount_u8 = *(u8 *)&g_ActorListBCount_s16;
            while (g_ActorLoopCount_u8 != 0) {
                b = *p;
                g_ActorLoopCount_u8--;
                p++;
                if (b[0] & 1) {
                    switch (b[2]) {
                    case 12:
                    case 31:
                        func_8002421C(a, b);
                        break;
                    case 0x54:
                        if (f_ResolveActorPairCylinderContactClass(a, b, 4) == 2) {
                            a[0x29] = 1;
                        }
                        break;
                    }
                }
            }
        }
    }
}

void func_8010E420(void)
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
void func_8010E4CC(u8 *a) {
    u8 *b;
    u8 **p;
    s32 r;
    s32 q;

    p = g_ActorListA;
    for (g_ActorLoopCount_u8 = *(u8 *)&g_ActorListACount_s16; g_ActorLoopCount_u8 != 0;) {
        b = *p;
        g_ActorLoopCount_u8--;
        p++;
        if (!(b[0] & 1)) continue;
        if (b[0xC] == 9) {
            func_8010DC80(a, b);
            continue;
        }
        switch (b[2]) {
        case 11:
            func_8010A9A8(a, b);
            break;
        case 8:
            f_ResolveTombaType8ActorContact(a, b);
            break;
        case 42:
            func_8010CD84(a, b);
            break;
        case 95:
            func_8010C538(a, b);
            break;
        case 96:
            func_8010C90C(a, b);
            break;
        case 91:
            if (f_TestActorCylinderOverlap(a, b) == 0) break;
            if (b[3] == 0 || g_MermaidScaleItem == 0) {
                a[0x2B] = g_ContactAngle >> 4;
                f_TryApplyTombaActorDamage(a, b, 1, 0);
                b[0] = 2;
                b[4] = 2;
                b[5] = 2;
                b[6] = 0;
            } else {
                b[0] = 2;
                b[4] = 2;
                b[5] = 2;
                b[6] = 0;
            }
            break;
        case 94:
            r = f_ClassifyTombaActorCylinderContact(a, b, 1);
            if (r < 0) break;
            if (b[0x5E] != 0) {
                if (U16_AT(a, 0x17E) & 0x200) break;
                b[0x5F] = f_TestWrappedAngleSide((s16)(*(u16 *)&g_ContactAngle + 0x800), S16_AT(b, 0x60), 1) + 2;
                a[0x2B] = g_ContactAngle >> 4;
                f_TryApplyTombaActorDamage(a, b, 1, 0);
            } else {
                b[0x5F] = f_TestWrappedAngleSide((s16)(*(u16 *)&g_ContactAngle + 0x800), S16_AT(b, 0x60), 1) + 2;
                f_ResolveTombaActorImpactResponse(a, b, r, 1);
            }
            break;
        case 92:
            q = f_ClassifyTombaActorCylinderContact(a, b, 1);
            if (q < 0) break;
            b[0x2B] = (g_ContactAngle + 0x800) >> 4;
            if (f_ResolveTombaActorImpactResponse(a, b, q, 1) == 1) break;
            b[0] = 2;
            b[4] = 2;
            b[5] = 2;
            b[6] = 0;
            break;
        case 38:
            f_ResolveTombaConfiguredActorContact(a, b, 0);
            break;
        case 80:
        case 86:
            f_ResolveTombaConfiguredActorContact(a, b, 0);
            break;
        }
    }
}

void func_8010E7C0(u8 *a) {
    u8 *b;
    u8 **p;
    s16 dx;
    s16 dz;

    p = g_ActorListB;
    for (g_ActorLoopCount_u8 = *(u8 *)&g_ActorListBCount_s16; g_ActorLoopCount_u8 != 0;) {
        b = *p;
        g_ActorLoopCount_u8--;
        p++;
        if (!(b[0] & 1)) continue;
        switch (b[2]) {
        case 3:
            f_ResolveTombaInteractiveCylinderContact(a, b, *(s32 *)(b + 0xC0));
            break;
        case 14:
        case 15:
        case 57:
            f_ArmTombaFacingInteraction44(a, b);
            break;
        case 12:
            f_ResolveTombaPlaneTransitionActorContact(a, b);
            break;
        case 80:
            if (f_ResolveTombaType12ActorContact(a, b) == 1) {
                b[0x5F] = 3 - (a[0x5F] & 1);
            }
            break;
        case 33:
            func_8010CED8(a, b);
            break;
        case 77:
            func_8010B9FC(a, b);
            break;
        case 31:
            func_80023764(a, b);
            break;
        case 101:
            func_8010A51C(a, b);
            break;
        case 79:
            if (b[3] == 2) goto c24;
        case 50:
        case 89:
            f_ArmTombaFacingInteraction45(a, b);
            break;
        case 24:
        c24:
            f_TestAndMarkTombaActorCylinderOverlap(a, b);
            break;
        case 18:
        case 78:
        case 84:
        case 88:
            f_ResolveTombaType12ActorContact(a, b);
            break;
        case 82:
            func_8010BDE4(a, b);
            break;
        case 103:
            dx = U16_AT(a, 0x2E) - U16_AT(b, 0x2E);
            dz = U16_AT(a, 0x36) - U16_AT(b, 0x36);
            if ((SquareRoot0(dx * dx + dz * dz) & 0xFFFF) > S16_AT(a, 0x80) + 0xC8) break;
            if ((u16)(U16_AT(a, 0x84) + (U16_AT(a, 0x32) - U16_AT(b, 0x32) + 0x140)) > S16_AT(a, 0x86) + 0x140) break;
            b[0x29] = 1;
            f_ResolveTombaRadialContactAndSide(a, b);
            break;
        case 86:
            func_8010BF50(a, b, *(s32 *)(b + 0xC8));
            break;
        case 87:
            func_8010C0BC(a, b);
            break;
        case 90:
            func_8010D334(a, b);
            break;
        }
    }
}

extern u8 *g_ActiveWorldActors;
void func_8010EA88(void) {
    u8 *a;
    u8 *b;
    u8 **p;
    s32 r;
    s32 q;

    if (g_ActorListACount_s16 == 0) return;
    for (a = g_ActiveWorldActors; a != 0; a = *(u8 **)(a + 0x24)) {
        if (!(a[0] & 1)) continue;
        if (a[0x2B] != 0) continue;
        p = g_ActorListA;
        for (g_ActorLoopCount_u8 = *(u8 *)&g_ActorListACount_s16; g_ActorLoopCount_u8 != 0;) {
            b = *p;
            g_ActorLoopCount_u8--;
            p++;
            if (!(b[0] & 1)) continue;
            switch (b[2]) {
            case 8:
                f_ResolveActiveColliderConfiguredActorContact(a, b, 0x100);
                break;
            case 0x5F:
                if (b[0xBF] != 0) break;
                if (b[3] & 0x80) {
                    if (f_TestActorCylinderOverlap(a, b) == 0) break;
                    r = f_ApplyActiveColliderImpactResponse(a, b, 0, 0);
                    b[0x47] = 1;
                    if (r & 0x80) break;
                    goto zero;
                } else {
                    if (f_TestActorAgainstPartCylinderOverlap(a, b, *(s32 *)(b + 0xD4)) != 0) {
                        if (!(f_ApplyActiveColliderImpactResponse(a, b, *(s32 *)(b + 0xD4), 0) & 0x80)) {
                            g_ActorLoopCount_u8 = 0;
                        }
                    }
                    if (b[0x5E] == 0) break;
                    if (f_TestActorAgainstPartCylinderOverlap(a, b, *(s32 *)(b + 0xC0)) == 0) break;
                    if (f_ApplyActiveColliderBlockingResponse(a, b, *(s32 *)(b + 0xC0), 0) & 0x80) break;
                }
            zero:
                g_ActorLoopCount_u8 = 0;
                break;
            case 0x60:
                if (f_TestActorCylinderOverlap(a, b) == 0) break;
                q = f_ApplyActiveColliderImpactResponse(a, b, 0, 0x400);
                if (q & 0x10) goto zero;
                if (!(q & 0x80)) g_ActorLoopCount_u8 = 0;
                b[0x2B] = (a[0x46] & 1) + 2;
                break;
            case 0x5B:
                func_80021F34(a, b);
                break;
            case 0x5E:
                if (b[0x5E] == 0) f_ResolveActiveColliderStaticActorContact(a, b, 0);
                break;
            case 0x5C:
                f_ResolveActiveColliderStaticActorContact(a, b, 1);
                break;
            case 0x50:
                func_80021DF4(a, b);
                break;
            }
        }
    }
}

#define SP_CNT g_ActorLoopCount_u8
void func_8010ED98(void) {
    u8 *a;
    u8 *b;
    u8 **p;

    if (g_ActorListBCount_s16 == 0) return;
    for (a = g_ActiveWorldActors; a != 0; a = *(u8 **)(a + 0x24)) {
        if (!(a[0] & 1)) continue;
        if (a[0x2B] != 0) continue;
        p = g_ActorListB;
        for (SP_CNT = *(u8 *)&g_ActorListBCount_s16; SP_CNT != 0;) {
            b = *p;
            SP_CNT--;
            p++;
            if (!(b[0] & 1)) continue;
            switch (b[2]) {
            case 3:
                if (f_TestActorAgainstPartCylinderBounds(a, b, *(s32 *)(b + 0xC0)) != 0) {
                    f_ApplyActiveColliderImpactResponse(a, b, *(s32 *)(b + 0xC0), 0x400);
                    { s32 t = g_ContactAngle; b[0x2B] = 1; b[0x46] = t >> 4; }
                    if (a[0x5E] != 0) b[0x2B] = 0x81;
                    SP_CNT = 0;
                }
                break;
            case 12:
                f_ResolveActiveColliderOffsetActorContact(a, b);
                break;
            case 87:
                func_8010C22C(a, b);
                break;
            case 90:
                { s32 t = b[3]; if (t < 6) { if (t != 0) f_ResolveActiveColliderActorContact(a, b, 0); } }
                break;
            case 101:
                func_8010A670(a, b);
                break;
            case 18:
            case 77:
            case 80:
            case 103:
                f_ResolveActiveColliderActorContact(a, b, 0);
                break;
            case 88:
                func_8010DAF0(a, b);
                break;
            }
        }
    }
}

extern u8 g_InteriorTransitionGate;
/* func_8010F288, inlined */
static inline void func_8010F288_inl(u8 *p)
{
    if (g_SceneState[0xE] != 0 && p[0x16B] == 8) {
        u16 h = *(u16 *)(g_SceneState + 0xA);

        if (!(p[0x145] & 1) && !(*(s16 *)(p + 0x32) < (s16)h - *(s16 *)(p + 0x62))) {
            *(s16 *)(p + 0x32) = h - *(s16 *)(p + 0x62);
            f_ApplyTombaSupportedContactState(p);
            p[0x29] |= 0x80;
        }
    } else {
        func_8010B328(p);
    }
    if (g_ScriptedInteractionMode == 0 && g_InteriorTransitionGate == 0) {
        func_8010B104(p);
    }
}
void func_8010EF9C(void)
{
    u8 *p = g_Tomba;

    f_PrepareTombaCollisionFrame(p);
    switch (p[0]) {
    case 0:
    case 6:
        break;
    case 1:
    case 3:
    case 4:
    case 5:
    case 7:
    default:
        f_ResolveTombaClass5ActorContacts(p);
        func_8010E4CC(p);
    case 2:
        if (*(u32 *)(p + 0x158) < 2) {
            func_8010E7C0(p);
        }
        break;
    }
    f_ResolveFlag40ActorClass5Contacts();
    func_8010EA88();
    func_8010ED98();
    func_8010E080();
    func_8010E2A4();
    func_8010E420();
    func_8010F288_inl(p);
}

void func_8010F110(u8 *a) {
    if (func_8012DE84(a, S16_AT(a, 0x32)) != 0) {
        g_WaterHeight_s16 = g_GroundHeight_s16;
    }
    if (g_ScriptedInteractionMode == 0) {
        a[4] = 1;
    }
    if (a[5] == 0x2A) {
        a[0x181] = 1;
        return;
    }
    if (a[0x78] != 0 && a[5] == 3) {
        a[0x29] = 1;
        a[0x181] = 1;
    } else {
        if (a[0x144] == 1) {
            a[0x144] = 0;
        }
        if (a[5] == 6) {
            a[5] = 0x32;
            a[0x149] = (a[0x149] & 1) | 2;
        } else {
            a[5] = 0x1D;
            a[6] = 0;
        }
    }
    a[7] = 0;
    if (a[0x146] != 0 || a[0x145] == 0) {
        S16_AT(a, 0x4A) = 0;
    }
    a[0x145] = 0;
}

extern u16 D_800BF812;
void func_8010F214(u8 *p)
{
    u16 h = D_800BF812;

    if (!(p[0x145] & 1) && !(*(s16 *)(p + 0x32) < (s16)h - *(s16 *)(p + 0x62))) {
        *(s16 *)(p + 0x32) = h - *(s16 *)(p + 0x62);
        f_ApplyTombaSupportedContactState(p);
        p[0x29] |= 0x80;
    }
}

void func_8010F288(u8 *p)
{
    if (g_SceneState[0xE] != 0 && p[0x16B] == 8) {
        u16 h = *(u16 *)(g_SceneState + 0xA);

        if (!(p[0x145] & 1) && !(*(s16 *)(p + 0x32) < (s16)h - *(s16 *)(p + 0x62))) {
            *(s16 *)(p + 0x32) = h - *(s16 *)(p + 0x62);
            f_ApplyTombaSupportedContactState(p);
            p[0x29] |= 0x80;
        }
    } else {
        func_8010B328(p);
    }
    if (g_ScriptedInteractionMode == 0 && g_InteriorTransitionGate == 0) {
        func_8010B104(p);
    }
}

void func_8010F35C(u8 *a, u8 *b)
{
    s32 r = f_ClassifyTombaActorCylinderContact(a, b, 1);

    if (r >= 0) {
        b[0x2B] = (*(s32 *)0x1F80009C + 0x800) >> 4;
        if (f_ResolveTombaActorImpactResponse(a, b, r, 1) != 1) {
            b[0] = 2;
            b[4] = 2;
            b[5] = 2;
            b[6] = 0;
        }
    }
}

s32 func_8010F3D8(s32 arg0, s32 arg1) {
    return f_ResolveTombaInteractiveCylinderContact(arg0, arg1, S32_AT(arg1, 0xC0));
}

/* Tests the target actor's primary part with the resident impact solver. On contact it applies impact,
 * records facing and front/back contact class, and stops the candidate scan. */
void f_ResolveActorPairImpactContact(u8 *a, u8 *b)
{
    s32 v;

    if (f_TestActorAgainstPartCylinderBounds(a, b, *(void **)(b + 0xC0)) != 0) {
        f_ApplyActiveColliderImpactResponse(a, b, *(void **)(b + 0xC0), 0x400);
        v = g_ContactAngle;
        b[0x2B] = 1;
        b[0x46] = v >> 4;
        if (a[0x5E] != 0) {
            b[0x2B] = 0x81;
        }
        g_ActorLoopCount_u8 = 0;
    }
}

void func_8010F47C(void) {
    ((s32 (*)())func_8010BDE4)();
}

void func_8010F49C(u8 *a, u8 *b)
{
    s32 r;

    if (b[0xBF] != 0) {
        return;
    }
    if (b[3] & 0x80) {
        if (f_TestActorCylinderOverlap(a) == 0) {
            return;
        }
        r = f_ApplyActiveColliderImpactResponse(a, b, 0, 0);
        b[0x47] = 1;
        if (!(r & 0x80)) {
            g_ActorLoopCount_u8 = 0;
        }
    } else {
        if (f_TestActorAgainstPartCylinderOverlap(a, b, *(s32 *)(b + 0xD4)) != 0) {
            if (!(f_ApplyActiveColliderImpactResponse(a, b, *(s32 *)(b + 0xD4), 0) & 0x80)) {
                g_ActorLoopCount_u8 = 0;
            }
        }
        if (b[0x5E] == 0) {
            return;
        }
        if (f_TestActorAgainstPartCylinderOverlap(a, b, *(s32 *)(b + 0xC0)) == 0) {
            return;
        }
        if (!(f_ApplyActiveColliderBlockingResponse(a, b, *(s32 *)(b + 0xC0), 0) & 0x80)) {
            g_ActorLoopCount_u8 = 0;
        }
    }
}

void func_8010F590(u8 *a, u8 *b)
{
    if (f_TestActorCylinderOverlap(a, b) != 0) {
        s32 r = f_ApplyActiveColliderImpactResponse(a, b, 0, 0x400);
        if (r & 0x10) {
            g_ActorLoopCount_u8 = 0;
            return;
        }
        if (!(r & 0x80)) {
            g_ActorLoopCount_u8 = 0;
        }
        b[0x2B] = (a[0x46] & 1) + 2;
    }
}

void func_8010F614(u8 *a, u8 *b)
{
    if (f_TestActorCylinderOverlap(a, b) != 0) {
        if (b[3] == 0 || g_MermaidScaleItem == 0) {
            a[0x2B] = *(s32 *)0x1F80009C >> 4;
            f_TryApplyTombaActorDamage(a, b, 1, 0);
        }
        b[0] = 2;
        b[4] = 2;
        b[5] = 2;
        b[6] = 0;
    }
}

extern s32 f_ClassifyTombaActorCylinderContact();
void func_8010F6A4(u8 *a, u8 *b) {
    s32 r = f_ClassifyTombaActorCylinderContact(a, b, 1);
    if (r < 0) {
        return;
    }
    if (b[0x5E] != 0) {
        s32 *p;
        if (U16_AT(a, 0x17E) & 0x200) {
            return;
        }
        p = &g_ContactAngle;
        b[0x5F] = f_TestWrappedAngleSide((s16)(*(u16 *)p + 0x800), S16_AT(b, 0x60), 1) + 2;
        a[0x2B] = *p >> 4;
        f_TryApplyTombaActorDamage(a, b, 1, 0);
    } else {
        b[0x5F] = f_TestWrappedAngleSide((s16)(*(u16 *)&g_ContactAngle + 0x800), S16_AT(b, 0x60), 1) + 2;
        f_ResolveTombaActorImpactResponse(a, b, r, 1);
    }
}

void func_8010F790(void *a0, u8 *a1)
{
    if (a1[0x5E] == 0) {
        f_ResolveActiveColliderStaticActorContact(a0, a1, 0);
    }
}

void func_8010F7C0(void *a0, u8 *a1)
{
    s32 v = a1[3];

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
void func_8010F7FC(void *a0)
{
    u8 **list;
    u8 *e;

    for (g_ActorLoopCount_u8 = g_ActorListBCount; g_ActorLoopCount_u8 != 0; g_ActorLoopCount_u8--) {
    }
    list = g_ActorListA;
    g_ActorLoopCount_u8 = g_ActorListACount;
    while (g_ActorLoopCount_u8 != 0) {
        e = *list++;
        g_ActorLoopCount_u8--;
        if ((e[0] & 1) && e[2] == 8) {
            f_SnapActorOntoCylinderTop(a0, e);
        }
    }
}

extern s32 D_1F800080;
s32 func_8010F8D4(u8 *a)
{
    u8 **l = g_ActorListBPrevious;
    u8 *p;
    g_ActorLoopCount_u8 = g_ActorListBPreviousCount;
    while (g_ActorLoopCount_u8 != 0) {
        p = *l;
        g_ActorLoopCount_u8--;
        l++;
        if ((p[0] & 1) && p[2] == 0x58) {
            func_8010D9AC(a, p);
        }
    }
    return D_1F800080;
}

/* Classifies Water Temple terrain-guided swimming transitions. It records source and destination yaw, writes
 * transition mode 0x1000, 0x1100, or 0x2000, and directly enters overlay action 0x2A or 0x2B. */
s32 f_TryStartWaterTempleSwimPlaneChange(u8 *a) {
    u16 k;

    if (g_ScriptedInteractionMode != 0) {
        return 0;
    }
    if ((S16_AT(a, 0x16C) & 0xC000) != 0xC000) {
        return 0;
    }
    f_ResolveActorAreaPlanePosition(a);
    if ((*(s32 *)(a + 0x148) & 0xA0000) == 0xA0000) {
        func_80047B5C(a, 1);
        if (D_1F8001A8 & 2) {
            a[0x61] = 0x20;
            D_1F80018E = 0x1100;
            D_1F800194 = g_GroundPitch_u16 & 0xFFF;
            D_1F800196 = g_GroundYaw_u16_2 & 0xFFF;
            if (a[5] != 0x2A) {
                a[5] = 0x2A;
                a[6] = 0;
            }
            return 3;
        }
    }
    func_80047B5C(a, 0);
    k = D_1F8001A8;
    if (k & 8) {
        D_1F80018E = 0x2000;
        D_1F800194 = g_GroundPitch_u16 & 0xFFF;
        D_1F800196 = g_GroundYaw_u16_2 & 0xFFF;
        if (a[5] != 0x2B) {
            a[5] = 0x2B;
            a[6] = 0;
        }
        return 2;
    }
    if ((*(s32 *)(a + 0x148) & 0x60000) == 0x60000 && (k & 4)) {
        a[0x61] = 0x10;
        D_1F80018E = 0x1000;
        D_1F800194 = g_GroundPitch_u16 & 0xFFF;
        D_1F800196 = g_GroundYaw_u16_2 & 0xFFF;
        if (a[5] != 0x2A) {
            a[5] = 0x2A;
            a[6] = 0;
        }
        return 1;
    }
    return 0;
}

extern u16 g_FrameCounter_u16;
/* Updates Water Temple swimming buoyancy around the active waterline, applies water status, emits splash and
 * bubble effects, and records whether Tomba's center is above the surface threshold. */
void f_UpdateWaterTempleTombaWaterSurfaceMotion(u8 *a, s32 b) {
    s32 d;
    s16 t;
    s16 v[6];

    if (a[0x145] & 1) {
        return;
    }
    if (a[0x78] != 0) {
        d = 0x64 - U16_AT(a, 0x84);
    } else if (S16_AT(a, 0x17E) < 0) {
        d = -0xA;
    } else {
        d = -0x14;
    }
    switch (a[7]) {
    case 0:
        f_ApplyTombaStatusCommand(a, 2);
        S16_AT(a, 0x182) = 0;
        if (func_8012DE84(a, S16_AT(a, 0x32)) != 0) {
            g_WaterHeight_s16 = g_GroundHeight_s16;
        }
        if ((U16_AT(a, 0x6A) & 0xF00) == 0x200) {
            {
                s32 k = 0x1400;
                S16_AT(a, 0x50) = k;
                a[7] = 2;
                S32_AT(a, 0x30) -= k << 8;
            }
            break;
        }
        t = U16_AT(a, 0x4A) - 0x3200;
        if (t < 0) {
            S16_AT(a, 0x50) = 0x1400;
        } else {
            if (t > 0xC00) {
                t = 0xC00;
            }
            S16_AT(a, 0x50) = t / 2 + 0x1400;
        }
        a[7]++;
    case 1:
        S32_AT(a, 0x30) += S16_AT(a, 0x50) << 8;
        if ((s16)(S16_AT(a, 0x50) -= 0x180) <= 0) {
            a[7]++;
        }
        break;
    case 2:
        if (a[0x78] == 0) {
            f_SpawnFlaggedTransientEffectAtFixedPosition(0x903, a + 0x2C, -0xA);
        }
        a[7]++;
    case 3:
    case 4:
        S32_AT(a, 0x30) -= S16_AT(a, 0x50) << 8;
        if (a[7] == 3) {
            S16_AT(a, 0x50) = U16_AT(a, 0x50) + 0x180;
        } else {
            S16_AT(a, 0x50) = U16_AT(a, 0x50) + 0x80;
        }
        if (S16_AT(a, 0x50) >= 0x1000) {
            S16_AT(a, 0x50) = 0x1000;
        }
        if (g_WaterHeight_s16 + (s16)d >= S16_AT(a, 0x32)) {
            S16_AT(a, 0x32) = g_WaterHeight_s16;
            f_SpawnFlaggedTransientEffectAtFixedPosition(0x909, a + 0x2C, -0xA);
            S16_AT(a, 0x32) += d;
            if (a[0x146] == 0 && a[0x78] == 0 && !(a[0x14A] & 2)) {
                a[7] = 6;
            } else {
                a[7] = 5;
            }
            S16_AT(a, 0x50) = 0;
        }
        break;
    case 5:
        S32_AT(a, 0x30) += S16_AT(a, 0x50) << 8;
        if ((s16)(S16_AT(a, 0x50) += 0x80) >= 0x600) {
            S16_AT(a, 0x50) = 0;
            a[7]--;
        }
        break;
    case 6:
        if (b != 0) {
            b = 3;
        } else {
            b = 7;
        }
        if (g_WaterHeight_s16 + (s16)d < S16_AT(a, 0x32)) {
            S32_AT(a, 0x30) -= S16_AT(a, 0x50) << 8;
            if ((s16)(S16_AT(a, 0x50) += 0x100) >= 0x1000) {
                S16_AT(a, 0x50) = 0x1000;
            }
        } else if (a[0x146] != 0 || (a[0x14A] & 2)) {
            a[7] = 5;
        }
        if (!(g_FrameCounter_u16 & b)) {
            v[1] = U16_AT(a, 0x2E) + ((rcos(S16_AT(a, 0x56) + 0x800) * 200) >> 12);
            v[3] = g_WaterHeight_s16 + 0x1E;
            v[5] = U16_AT(a, 0x36) - ((rsin(S16_AT(a, 0x56) + 0x800) * 200) >> 12);
            f_SpawnFlaggedTransientEffectAtFixedPosition(8, v, -0x50);
        }
        break;
    }
    if (g_WaterHeight_s16 + S16_AT(a, 0x62) / 2 < S16_AT(a, 0x32)) {
        a[0x148] = 1;
    } else {
        a[0x148] = 0;
    }
}

extern u16 g_PurifiedAreas;
/* Updates signed swim depth velocity from Water Temple terrain-contact class and player vertical input. Area
 * purification bit 0x100 selects the acceleration and terminal-speed limits. */
void f_UpdateWaterTempleTombaSwimDepthVelocity(u8 *a) {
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
    k = (U16_AT(a, 0x6A) >> 12) & 7;
    if (k >= 6) {
        if (S16_AT(a, 0x142) == 0) {
            if (S16_AT(a, 0x182) == 0) {
                if (k == 6) {
                    S16_AT(a, 0x182) = 0x200;
                } else {
                    S16_AT(a, 0x182) = -0x200;
                }
            } else if (k == 6) {
                S16_AT(a, 0x182) = U16_AT(a, 0x182) + 0x40;
            } else {
                S16_AT(a, 0x182) = U16_AT(a, 0x182) - 0x40;
            }
            {
                s16 t = m;
                if (S16_AT(a, 0x182) > t) {
                    S16_AT(a, 0x182) = m;
                } else if (S16_AT(a, 0x182) < -t) {
                    S16_AT(a, 0x182) = -m;
                }
            }
        } else {
            if (k == 6) {
                S16_AT(a, 0x182) = U16_AT(a, 0x182) + (S16_AT(a, 0x142) >> 1);
            } else {
                S16_AT(a, 0x182) = U16_AT(a, 0x182) - (S16_AT(a, 0x142) >> 1);
            }
            {
                s16 t = n;
                if (S16_AT(a, 0x182) > t) {
                    S16_AT(a, 0x182) = n;
                } else if (S16_AT(a, 0x182) < -t) {
                    S16_AT(a, 0x182) = -n;
                }
            }
        }
    } else {
        v = abs(S16_AT(a, 0x182)) - 0x100;
        if (v <= 0) {
            S16_AT(a, 0x182) = 0;
        } else if (S16_AT(a, 0x182) < 0) {
            S16_AT(a, 0x182) = -v;
        } else {
            S16_AT(a, 0x182) = v;
        }
    }
}

extern u16 g_GroundFlags;
extern u16 g_ButtonsPressedThisFrame;
extern u16 g_DashButton;
static inline s32 snap_inl(u8 *a) {
    s32 r;
    u16 t, p, q;

    S16_AT(a, 0x16C) = 0;
    S16_AT(a, 0x6A) = 0;
    if (func_8012DE84(a, S16_AT(a, 0x32)) != 0) {
        if (g_WaterHeight_s16 < g_GroundHeight_s16 - 0x1F4) {
            r = 0;
        } else {
            t = g_GroundHeight_s16;
            p = g_GroundFlags;
            q = D_1F8001A8;
            g_WaterHeight_s16 = t;
            S16_AT(a, 0x6A) = p;
            S16_AT(a, 0x16C) = q;
            f_ApplyTerrainProfileOrientationToActor(a);
            r = 1;
            S16_AT(a, 0x142) = g_GroundPitch_u16;
        }
    } else {
        r = 0;
    }
    return r;
}
static inline void swim_inl(u8 *a, s32 b) {
    s32 k;
    s16 v;

    f_AdvanceTombaAlongMovementVector(a, 0);
    f_UpdateWaterTempleTombaSwimDepthVelocity(a);
    S32_AT(a, 0x2C) += S16_AT(a, 0x48) * S16_AT(a, 0x182);
    S32_AT(a, 0x34) += S16_AT(a, 0x4C) * S16_AT(a, 0x182);
    S32_AT(a, 0x30) += S16_AT(a, 0x4A) * S16_AT(a, 0x182);
    if (a[0x16B] == 0 && a[0x61] == 0) {
        f_UpdateTombaForwardTerrainContact(a, 0);
    } else {
        a[0x5F] &= 0xFB;
    }
    f_UpdateWaterTempleTombaWaterSurfaceMotion(a, b);
    f_UpdateTombaMovementOrientation(a);
    f_ApplyTombaFacingYaw(a);
    if (snap_inl(a) == 0) {
        f_DetachTombaFromSupport(a, 0);
    } else if (f_ProcessTombaActionAndJumpInput(a) == 0) {
        k = 1;
        if (U16_AT(a, 0x6A) & 0x10) {
            a[5] = 0x2B;
            a[6] = 0;
        } else {
            k = 0;
        }
        if (k == 0) {
            f_TryStartWaterTempleSwimPlaneChange(a);
        }
    } else if (a[5] == 6 || a[5] == 2) {
        v = U16_AT(a, 0x44) + U16_AT(a, 0x182);
        if (v < 0) {
            if (v < -S16_AT(a, 0x15E)) {
                v = -U16_AT(a, 0x15E);
            }
        } else if (S16_AT(a, 0x15E) < v) {
            v = U16_AT(a, 0x15E);
        }
        S16_AT(a, 0x44) = v;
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
s32 func_8012DE84(u8 *a, s16 y);
/* Runs overlay action 0x2A, the swimming form of a plane switch. It aligns to terrain yaw, resolves the
 * destination plane, performs airborne or surface-guided movement, and hands off to the generic plane-switch
 * state, action 0x2B, or ordinary swimming. */
void f_UpdateWaterTempleTombaSwimPlaneSwitcherAction(u8 *arg)
{
    u8 *a = arg;
    s32 s;
    s32 k;

    switch (a[6]) {
    case 0:
        S16_AT(a, 0x58) = 0;
        f_ResetTombaControlState(a);
        a[6]++;
        f_SetTombaAnimationIfChanged(a, 0xDD, 6);
    case 1:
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
    case 2:
        f_ReadTombaDirectionalInput(a, 0);
        s = f_TryStartWaterTempleSwimPlaneChange(a);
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
            if (D_1F800196 == (s16)D_1F800194) {
                a[0x147] = 0;
            } else {
                a[0x147] = 1;
            }
            f_ResetTombaControlState(a);
            f_ResolveActorAreaPlanePosition(a);
            k = D_1F80018E_u16 & 0x100;
            func_8004960C(a, k != 0);
            if (s == 1) {
                a[0x61] = 0x11;
                s = a[0x16C] >> 4;
                D_800BF840 = 0x80;
            } else {
                a[0x61] = 0x21;
                s = (U16_AT(a, 0x16C) & 0xF00) >> 8;
                D_800BF840 = 0x81;
            }
            if (s & 8) {
                a[6] = 9;
                S16_AT(a, 0x40) = 0xA;
            } else {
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
    case 4:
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
    case 6:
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
    case 7:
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
        if (S16_AT(a, 0x4A) >= -0x13FF) {
            S32_AT(a, 0x158) = f_FindTombaSupportInteractionTarget(a, 1);
        }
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
        if (a[0x29] != 0) {
            a[0x144] = 0;
            f_SetTombaAnimationIfChanged(a, 0x65, 2);
            S16_AT(a, 0x44) = 0;
            a[5] = 0xA;
            a[6]++;
            break;
        }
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
    case 8:
        f_AdvanceActorSkeletalAnimation(a);
        if (--S16_AT(a, 0x40) == 0) {
            S16_AT(a, 0x40) = 3;
            a[6]++;
        }
        f_UpdateWaterTempleTombaWaterSurfaceMotion(a, 0);
        snap_inl(a);
        break;
    case 9:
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
        if (!(U16_AT(a, 0x6A) & 0x10)) {
            a[6] = 4;
            f_SetTombaAnimationIfChanged(a, 0xDC, 8);
        }
        break;
    case 11:
        f_AdvanceActorSkeletalAnimation(a);
        if (--S16_AT(a, 0x40) != 0) {
            break;
        }
        f_ResetTombaControlState(a);
        S16_AT(a, 0x6A) = 0;
        f_SetTombaAnimationIfChanged(a, 0x41, 0);
        a[6]++;
        break;
    case 12:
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
        s = func_80046A44(a, k, (s16)-U16_AT(a, 0x68), k);
        if (s == 0) {
            break;
        }
        func_80048654(a);
        {
            s32 p = g_GroundYaw_u16_2;
            s32 q = g_GroundPitch_u16;
            S16_AT(a, 0x140) = p;
            S16_AT(a, 0x58) = q + 0x400;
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
    case 13:
        func_8006483C(a, 1);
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
    case 14:
        if ((g_ButtonsHeld & 0xA0) || f_AdvanceActorSkeletalAnimation(a) != 2) {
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
        if (U16_AT(a, 0x6A) & 0x20) {
            a[0x147] = 0;
        } else {
            a[0x147] = 1;
        }
        S16_AT(a, 0x58) = 0;
        f_ResetTombaControlState(a);
        a[0x61] = 0x21;
        a[0] |= 4;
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
    case 1:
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
                func_80047B5C(a, 0);
                if (D_1F8001A8 & 8) {
                    D_1F80018E = 0x2000;
                    D_1F800194 = g_GroundPitch_u16 & 0xFFF;
                    D_1F800196 = g_GroundYaw_u16_2 & 0xFFF;
                    a[6]++;
                }
            }
        }
        break;
    case 2:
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
    case 3:
        f_AdvanceActorSkeletalAnimation(a);
        s = D_1F800194;
        s &= 0xFFF;
        if ((S16_AT(a, 0x56) = f_StepWrappedAngleToward(s, S16_AT(a, 0x56), 0x100)) == s) {
            a[6]++;
        }
        f_UpdateWaterTempleTombaWaterSurfaceMotion(a, 0);
        snap_inl(a);
        break;
    case 4:
        f_ResolveActorAreaPlanePosition(a);
        func_8004960C(a, 0);
        S16_AT(a, 0x140) = D_1F800196;
        snap_inl(a);
        f_AdvanceActorSkeletalAnimation(a);
        a[0x61] = 0x20;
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
    case 11:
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
    case 12:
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
        if (!(U16_AT(a, 0x6A) & 0x10)) {
            f_ResetTombaControlState(a);
            a[6] = 0xB;
        }
        break;
    case 6:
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
    case 7:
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
        if (a[0x29] != 0) {
            a[0x144] = 0;
            a[5] = 0xB;
            f_SetTombaAnimationIfChanged(a, 0x17, 2);
            S16_AT(a, 0x44) = 0;
            a[6]++;
            if ((S16_AT(a, 0x16C) & 0xC000) == 0xC000) {
                func_80047B5C(a, 0);
                if (D_1F8001A8 & 8) {
                    D_1F80018E = 0x2000;
                    D_1F800194 = g_GroundPitch_u16 & 0xFFF;
                    D_1F800196 = g_GroundYaw_u16_2 & 0xFFF;
                    func_8004960C(a, 0);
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
                f_SetTombaAnimationIfChanged(a, 4, 4);
            }
        } else if (a[0x181] != 0) {
            f_SetTombaAnimationIfChanged(a, 0xDC, 6);
            S16_AT(a, 0x44) = 0;
            a[7] = 0;
            if ((S16_AT(a, 0x16C) & 0xC000) == 0xC000) {
                a[6]++;
                func_80047B5C(a, 0);
                if (D_1F8001A8 & 8) {
                    D_1F80018E = 0x2000;
                    D_1F800194 = g_GroundPitch_u16 & 0xFFF;
                    D_1F800196 = g_GroundYaw_u16_2 & 0xFFF;
                    func_8004960C(a, 0);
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
    case 8:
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
    case 9:
        f_AdvanceActorSkeletalAnimation(a);
        s = D_1F800194;
        s &= 0xFFF;
        if ((S16_AT(a, 0x56) = f_StepWrappedAngleToward(s, S16_AT(a, 0x56), 0x100)) == s) {
            a[6]++;
        }
        f_UpdateWaterTempleTombaWaterSurfaceMotion(a, 0);
        snap_inl(a);
        break;
    case 10:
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
void f_UpdateWaterTempleTombaAirborneWaterMotion(u8 *a, s32 b) {
    s32 r;
    u16 t, p, q;

    f_ApplyTombaFacingYaw();
    f_AdvanceTombaAlongMovementVector(a, 1);
    f_UpdateWaterTempleTombaSwimDepthVelocity(a);
    S32_AT(a, 0x2C) += S16_AT(a, 0x48) * S16_AT(a, 0x182);
    S32_AT(a, 0x34) += S16_AT(a, 0x4C) * S16_AT(a, 0x182);
    S32_AT(a, 0x30) += S16_AT(a, 0x4A) * S16_AT(a, 0x182);

    if (a[0x16B] == 0 && a[0x61] == 0) {
        f_UpdateTombaForwardTerrainContact(a, 0);
    } else {
        a[0x5F] &= 0xFB;
    }
    f_UpdateWaterTempleTombaWaterSurfaceMotion(a, b);
    f_UpdateTombaMovementOrientation(a);
    S16_AT(a, 0x16C) = 0;
    S16_AT(a, 0x6A) = 0;
    if (func_8012DE84(a, S16_AT(a, 0x32)) != 0) {
        if (g_WaterHeight_s16 < g_GroundHeight_s16 - 0x1F4) {
            r = 0;
        } else {
            t = g_GroundHeight_s16;
            p = g_GroundFlags;
            q = D_1F8001A8;
            g_WaterHeight_s16 = t;
            S16_AT(a, 0x6A) = p;
            S16_AT(a, 0x16C) = q;
            f_ApplyTerrainProfileOrientationToActor(a);
            r = 1;
            S16_AT(a, 0x142) = g_GroundPitch_u16;
        }
    } else {
        r = 0;
    }
    if (r == 0) {
        f_DetachTombaFromSupport(a, 0);
    }
}

extern s32 D_1F800248;
extern u8 *g_CurrentCooperativeWorker_u8Ptr;
/* Initializes Tomba after a Water Temple scene load. Underwater sections enter swimming and snap to the
 * active waterline; interior sections prepare transition state, spawn helpers, and apply interior-specific
 * entry configuration. */
void f_InitializeWaterTempleTombaAfterSceneLoad(u8 *a) {
    u8 *g;
    s32 k;

    D_1F800248 = 0;
    f_SpawnTombaMovementHintController();
    a[1] = 1;
    S16_AT(a, 0x142) = 0;
    S16_AT(a, 0x58) = 0;
    f_ResetTombaControlState(a);
    f_ApplyTombaFacingYaw(a);
    f_UpdateTombaMovementOrientation(a);
    f_SpawnLinkedActorShadow(a);
    g = (u8 *)&g_GameState;
    k = g[1];
    if (k == 3 || k == 0x11) {
        if (k == 0x11 && g[3] != 0) {
            S16_AT(a, 0x32) = -0x140C;
            return;
        }
        a[0x181] = 1;
        a[5] = 0x1D;
        a[6] = 1;
        a[7] = 2;
        S16_AT(a, 0x50) = 0;
        S16_AT(a, 0x4A) = 0;
        if (snap_inl(a) != 0) {
            S16_AT(a, 0x32) = g_WaterHeight_s16;
        }
        f_SetTombaAnimationIfChanged(a, 0xDC, 0);
    } else {
        if (k == 0xC || k == 0x10 || k == 0x13) {
            g_SceneState[0x17] = a[0x147] << 4;
            S16_AT(g_CurrentCooperativeWorker_u8Ptr, 0x4C) = 3;
            S16_AT(g_CurrentCooperativeWorker_u8Ptr, 0x4E) = 1;
            f_SetTombaAnimationIfChanged(a, 2, 0);
            f_StopVoicePlayback();
            f_ApplyWaterTempleInteriorEntryState();
            g_SceneState[0x10] = 2;
        }
        f_SetTombaAnimationIfChanged(a, 2, 0);
    }
}

extern u16 g_TombaTargetYaw_u16_2;
extern u8 g_TombaCutsceneControl;
/* Runs overlay action 0x2D after a scripted or letterboxed swimming interval. It turns Tomba toward the
 * movement-plane yaw, restores ordinary swimming state, and refreshes waterline terrain contact. */
void f_UpdateWaterTempleTombaPostScriptSwimResumeAction(u8 *a) {
    s32 s;

    switch (a[6]) {
    case 0:
        a[0x181] = 1;
        f_SetTombaAnimationIfChanged(a, 0xDD, 6);
        S16_AT(a, 0x50) = 0;
        S16_AT(a, 0x4A) = 0;
        a[6]++;
        a[0x147] = f_ReadTombaDirectionalInput(a, 0) & 1;
        f_ResetTombaControlState(a);
        if (a[0x147] != 0) {
            g_TombaTargetYaw_u16_2 = (U16_AT(a, 0x140) - 0x800) & 0xFFF;
        } else {
            g_TombaTargetYaw_u16_2 = U16_AT(a, 0x140);
        }
    case 1:
        s = g_TombaTargetYaw_u16_2;
        s &= 0xFFF;
        if ((S16_AT(a, 0x56) = f_StepWrappedAngleToward(s, S16_AT(a, 0x56), 0x100)) == s) {
            a[6]++;
        }
        break;
    case 2:
        g_TombaCutsceneControl = 0;
        a[0] = 3;
        S16_AT(a, 0x172) = 0x1E;
        a[4] = 1;
        a[5] = 0x1D;
        a[6] = 1;
        f_UpdateTombaMovementOrientation(a);
        a[0x180] = 6;
        break;
    }
    f_AdvanceActorSkeletalAnimation(a);
    f_UpdateWaterTempleTombaWaterSurfaceMotion(a, 0);
    snap_inl(a);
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
u8 *func_8007AB20();
u8 *f_AllocateActorModelPart();
u8 *func_80112970(u8 *a, u8 *b, s32 c) {
    u8 *p;
    u8 *r;
    s32 i;

    p = func_8007AB20();
    if (p == NULL) {
        return NULL;
    }
    p[0x46] = a[0x14A];
    S16_AT(p, 0x54) = 0;
    S16_AT(p, 0x56) = S16_AT(a, 0x56);
    S16_AT(p, 0x58) = 0;
    PTR_AT(p, 0x1C) = D_80068FBC;
    p[0x2A] = a[0x2A];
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

void func_80112BCC(u8 *a) {
    s32 s;
    s32 c;
    s32 v;

    switch (a[6]) {
    case 0:
        a[0x29] = 0;
        a[0x146] = 0;
        a[0x145] = 0;
        a[6]++;
        f_ResetTombaControlState(a);
        f_ClearTombaInteractionState(a);
        f_SetTombaAnimationIfChanged(a, 0x71, 4);
        f_ApplyTombaHazardDamageAndResetStatus(a);
        S16_AT(a, 0x172) = 0x5A;
        a[0xD] |= 0x82;
        break;
    case 1:
        f_AdvanceActorSkeletalAnimation(a);
        break;
    case 2:
        f_ResetTombaControlState(a);
        f_UpdateTombaModelOrientationFromFacing(a);
        S16_AT(a, 0x44) = 0x3000;
        S16_AT(a, 0x4A) = 0x1000;
        a[0x145] = 2;
        a[6]++;
    case 3:
        f_AdvanceActorSkeletalAnimation(a);
        s = (rcos(S16_AT(a, 0x56)) * S16_AT(a, 0x44)) >> 4;
        c = rsin(S16_AT(a, 0x56)) * S16_AT(a, 0x44);
        S32_AT(a, 0x2C) += s;
        S32_AT(a, 0x30) += S16_AT(a, 0x4A) << 8;
        S32_AT(a, 0x34) -= c >> 4;
        f_UpdateTombaMovementOrientation(a);
        f_UpdateTombaModelOrientationFromFacing(a);
        f_ResolveTombaGroundTerrainContact(a);
        if (((S16_AT(a, 0x6A) & 0x8000) && ((U16_AT(a, 0x6A) & 0xF00) == 0x100 || (U16_AT(a, 0x6A) & 0xF00) == 0x200)) || a[0x29] != 0) {
            a[4] = 2;
            a[5] = 2;
            a[0] = 3;
            a[6] = 0;
            a[7] = 0;
            a[0x145] = 0;
            S16_AT(a, 0x172) = 0x1E;
            a[0x2B] = U16_AT(a, 0x56) >> 4;
        }
        break;
    case 4:
        a[0x61] = 0;
        a[0x146] = 0;
        f_ClearTombaInteractionState(a);
        a[0x145] = 0;
        S16_AT(a, 0x58) = 0;
        f_SetTombaAnimation(a, 2, 0);
        a[0] = 3;
        S16_AT(a, 0x172) = 0x1E;
        a[5] = 0;
        a[6] = 0;
        a[7] = 0;
        f_UpdateTombaModelOrientationFromFacing(a);
        break;
    case 14:
        f_SetTombaJumpLaunchVelocity(a, 0);
        a[0x146] = 0;
        f_ClearTombaInteractionState(a);
        a[5] = 0x17;
        S16_AT(a, 0x58) = 0;
        a[6] = 1;
        a[7] = 0;
        a[0x145] = 1;
        S16_AT(a, 0x50) = 0;
        if (f_IsJumpButtonHeld() != 0) {
            if (a[0x165] != 0) {
                S16_AT(a, 0x4A) = U16_AT(a, 0x4A) - 0xA00;
            } else {
                S16_AT(a, 0x4A) = U16_AT(a, 0x4A) - 0x100;
            }
        }
        f_PlaySoundEffect(0xF, 0, 0);
        f_PlaySoundEffect(0x25, 0, 0);
        f_SetTombaAnimationIfChanged(a, 0x12, 4);
        f_SpawnTombaTerrainContactEffect(a, a + 0x2C, 0);
        f_UpdateTombaModelOrientationFromFacing(a);
        break;
    case 15:
        f_ReadTombaDirectionalInput(a, 1);
        f_UpdateTombaMovementOrientation(a);
        a[0x146] = 0;
        f_ClearTombaInteractionState(a);
        S16_AT(a, 0x58) = 0;
        f_SetTombaAnimationIfChanged(a, 0x16, 3);
        f_UpdateTombaModelOrientationFromFacing(a);
        f_UpdateTombaLostGroundSupportMotion(a, 1);
        a[6]++;
        break;
    case 16:
        f_ReadTombaDirectionalInput(a, 1);
        f_UpdateTombaMovementOrientation(a);
        f_UpdateTombaLostGroundSupportMotion(a, 1);
        if ((v = f_AdvanceActorSkeletalAnimation(a)) == 1) {
            a[5] = 0x17;
            a[6] = v;
            a[7] = 0;
            a[0x145] = v;
            S16_AT(a, 0x50) = 0;
            f_PlaySoundEffect(0xF, 0, 0);
            f_PlaySoundEffect(0x25, 0, 0);
            f_SetTombaAnimationIfChanged(a, 0x12, 4);
            f_SpawnTombaTerrainContactEffect(a, a + 0x2C, 0);
        }
        f_UpdateTombaModelOrientationFromFacing(a);
        break;
    }
}

extern u16 g_JumpButton;
s32 func_80112F84(u8 *a, u8 *b)
{
    u8 *p = *(u8 **)(a + 0x10);
    s32 t, u;
    s16 r;
    s32 t2;

    b[0x29] = 2;
    f_UpdateTombaSupportSwingMotion(a, 3);
    f_AdvanceActorSkeletalAnimation(a);
    if (a[0x169] == 0 && (g_ButtonsHeld & (g_JumpButton | 0x50))) {
        t = (rcos(S16_AT(a, 0x56)) * (S16_AT(a, 0x152) + S16_AT(a, 0x80) + 0x10)) >> 12;
        u = rsin(S16_AT(a, 0x56)) * (S16_AT(a, 0x152) + S16_AT(a, 0x80) + 0x10);
        S16_AT(a, 0x2E) = S16_AT(p, 0x2C) - t;
        S16_AT(a, 0x36) = S16_AT(p, 0x34) + (u >> 12);
        S16_AT(a, 0x32) = S16_AT(a, 0x64) + (S16_AT(p, 0x30) + S16_AT(a, 0x156)) + 0x14;
        return g_ButtonsHeld;
    }
    t = (rcos(S16_AT(a, 0x56)) * S16_AT(a, 0x152)) >> 12;
    u = rsin(S16_AT(a, 0x56)) * S16_AT(a, 0x152);
    S16_AT(a, 0x2E) = S16_AT(p, 0x2C) - t;
    S16_AT(a, 0x36) = S16_AT(p, 0x34) + (u >> 12);
    r = (rsin(S16_AT(a, 0x58)) * S16_AT(a, 0x64)) >> 12;
    t2 = (rcos(S16_AT(a, 0x56)) * r) >> 12;
    u = rsin(S16_AT(a, 0x56)) * r;
    S16_AT(a, 0x2E) -= t2;
    S16_AT(a, 0x36) += u >> 12;
    S16_AT(a, 0x32) = S16_AT(p, 0x30) + S16_AT(a, 0x156);
    S16_AT(a, 0x32) += (rcos(S16_AT(a, 0x58)) * S16_AT(a, 0x64)) >> 12;
    return 0;
}

extern u16 g_WaterHeight;
/* Classifies Tomba's current Water Temple surface contact for the local movement-effect state machine, using
 * terrain queries, vertical motion, and contact flags to select the effect phase. */
s32 f_ClassifyWaterTempleTombaSurfaceContactEffect(u8 *a, u8 *b) {
    s16 v[8];

    switch ((U16_AT(b, 0x6A) >> 8) & 0xF) {
    case 1:
        v[1] = U16_AT(a, 0x2E);
        v[3] = g_WaterHeight;
        v[5] = U16_AT(a, 0x36);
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
        if (f_QueryActorTerrainSurface(a, S16_AT(a, 0x32)) == 0) {
            return 0;
        }
        if (S16_AT(b, 0x32) + S16_AT(b, 0x84) - g_GroundHeight_s16 < 0x15) {
            return 4;
        }
        v[1] = U16_AT(a, 0x2E);
        v[3] = g_GroundHeight_s16;
        v[5] = U16_AT(a, 0x36);
        f_SpawnFlaggedTransientEffectAtFixedPosition(0x909, v, -0xA);
        if ((s16)abs(S16_AT(b, 0x44)) > 0x1000) {
            v[1] = U16_AT(a, 0x2E);
            v[3] = g_GroundHeight_s16;
            v[5] = U16_AT(a, 0x36);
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

void func_80113628(u8 *a, u8 *b)
{
    void *r;

    a[0x78] = 0;
    r = func_80112970(a, b, 0x90);
    if (r != 0) {
        a[0x78] = 3;
        *(void **)(a + 0x10) = r;
        return;
    }
    b[4] = 2;
    b[5] = 2;
    b[6] = 0;
    f_SetTombaAnimationIfChanged(a, 0x26, 0);
    a[0x145] = 1;
    a[7] = 1;
    a[6] = 7;
    a[0x29] = 0;
    a[0x144] = 0;
    a[0x148] = 0;
    *(s16 *)(a + 0x4A) = 0;
    *(s16 *)(a + 0x58) = 0x20;
}

s32 func_801136C4(u8 *a)
{
    u8 *b = *(u8 **)(a + 0x158);

    if (b[0xC] != 4) {
        return 0;
    }
    if (b[2] != 0x58) {
        return 0;
    }
    return func_80112F84(a, b);
}

extern u16 g_GroundHeight;
/* Spawns Water Temple splash effects 0x909 and 0x90A at an actor's X/Z and the active waterline, then plays
 * water-entry sound 7. */
void f_SpawnWaterTempleWaterEntryEffectsAtActor(u8 *a)
{
    s16 v[8];

    v[1] = *(u16 *)(a + 0x2E);
    v[3] = g_GroundHeight;
    v[5] = *(u16 *)(a + 0x36);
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
void func_80114C78(void);
/* Applies Water Temple interior-entry state: weapon restrictions, interior-specific Tomba positions,
 * movement-axis flags, optional cooperative workers, and the current area background track. */
void f_ApplyWaterTempleInteriorEntryState(void) {
    u8 *p;
    u8 *g;
    u8 *gs;

    g_CameraState_mode = 0x80;
    p = g_Tomba;
    if (p[0x181] != 0) {
        f_ResetTombaControlState(p);
        g_Tomba[0] = 7;
        p[0x181] = 1;
        p[5] = 0x2C;
        g_TombaCutsceneControl = 0;
    } else {
        f_ResetTombaControlState(p);
        p[5] = 0x24;
    }
    g = g_SceneState;
    p[6] = 0;
    g[0xE] = 1;
    D_1F800184 = 0;
    p[0x16B] = 0;
    D_1F800210 = MEMBER_AT(u16, p, 0x140);
    switch (g[0xF]) {
    case 0:
        S16_AT(p, 0x2E) = 0x1FFB;
        S16_AT(p, 0x36) = 0x2E3E;
        break;
    case 1:
        p[0x16B] = 8;
        S16_AT(p, 0x2E) = 0x1A5A;
        S16_AT(p, 0x36) = 0x294E;
        break;
    case 2:
        if (D_800E8001 == 0) {
            S16_AT(p, 0x2E) = 0x2C0D;
            S16_AT(p, 0x36) = 0x159B;
        }
        break;
    case 4:
        if (D_800BF8AF != 0) {
            D_1F80019C = 3;
            f_StartCooperativeWorker(func_80114C78, 0x1C, 0, 3);
            D_1F80019C = 0;
        }
        break;
    case 6:
        D_1F80019C = 3;
        f_StartCooperativeWorker(func_80114C78, 0x20, 0, 3);
        D_1F80019C = 0;
        break;
    case 5:
        p[6] = 5;
        p[0x16B] = 8;
        D_1F80019C = 3;
        f_StartCooperativeWorker(func_80114C78, 0x18, 0, 3);
        D_1F80019C = 0;
        break;
    case 7:
        if (g_GameState.pad1[0] != 0x10) {
            S16_AT(p, 0x2E) = 0x3680;
            S16_AT(p, 0x36) = 0x15E4;
        }
        D_1F80019C = 3;
        f_StartCooperativeWorker(func_80114C78, 0x18, 0, 3);
        D_1F80019C = 0;
        break;
    case 9:
        gs = (u8 *)&g_GameState;
        if (gs[1] != 0x13) {
            S16_AT(p, 0x2E) = 0x3328;
            S16_AT(p, 0x36) = 0x1CD0;
        } else {
            gs[1] = 0x12;
        }
        D_1F80019C = 3;
        f_StartCooperativeWorker(func_80114C78, 0x1E, 0, 3);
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
void func_8011399C(void)
{
    u8 *g = g_SceneState_u8Array_18;
    u8 *cam = g_CameraState_u8Array_9;
    u8 *t = g_Tomba_u8Array_7;
    s32 k;

    g[0xE] = 0;
    cam[0x64] = 0;
    cam[3] = 0;
    D_1F800184_s32_4 = 0;
    if (t[0x181] == 0) {
        t[5] = 0x24;
        t[6] = 0;
        t[7] = 0;
        f_ResetTombaControlState(t);
    } else {
        t[0] = 7;
        t[0x181] = 1;
        g[6] = 0;
        t[5] = 0x2C;
        t[6] = 0;
        f_ResetTombaControlState(t);
    }
    k = g_CurrentInterior_u8_3;
    if (k == 0) {
        S16_AT(t, 0x2E) = 0x1E5B;
        S16_AT(t, 0x36) = 0x2D6E;
    } else if (k == 1) {
        S16_AT(t, 0x2E) = 0x1AA7;
        S16_AT(t, 0x36) = 0x28B1;
    } else if (k == 5) {
        t[6] = 5;
    } else if (k == 7) {
        S16_AT(t, 0x2E) = 0x3680;
        S16_AT(t, 0x36) = 0x14BD;
    } else if (k == 8) {
        s16 *c = g_Camera_s16Array_10;

        c[1] = 0x3AE2;
        c[3] = -0x2943;
        c[5] = 0x9E4;
    } else if (k == 9) {
        S16_AT(t, 0x2E) = 0x31BE;
        S16_AT(t, 0x36) = 0x19FC;
    }
    t[0x16B] = 0;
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
s32 func_80113AD8(u8 *a, u8 *b)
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
void func_80113DDC(u8 *a, u8 *b)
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
void func_80114118(u8 *a, u8 *b)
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
void func_801144D4(u8 *a, u8 *b)
{
    Pos44D4 pos;

    switch (a[3]) {
    case 0:
        a[3]++;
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
        switch (b[0x2A]) {
        case 1:
            a[0x64] |= 0x80;
            if (S16_AT(b, 0x2E) >= 0x1952) {
                S16_AT(a, 0xA) = 0x1951;
                S16_AT(a, 0xE) = -0x15C4;
                S16_AT(a, 0x12) = 0x2BC2;
            } else {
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
        case 21:
            if (g_InsideWeaponlessInterior == 0) {
                COPY44D4();
                AIM44D4(0x2945, -0x2447, 0x145F)
                if (g_TimeStopped != 0 && S16_AT(b, 0x2E) >= 0x30E7) {
                    S16_AT(b, 0x2E) = 0x30E6;
                    S16_AT(b, 0x36) = 0x184C;
                }
            }
            break;
        case 26:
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
            if (S16_AT(a, 0xE) >= -0x1A8F) {
                pos.y = U16_AT(b, 0x32) - 0x12C;
            } else {
                pos.y = -0x2375;
            }
            if (f_ApproachFixedPosition3D(g_Camera_s16Array_12, &pos, 0xE0) != 0) {
                a[0x66] = 3;
            }
            break;
        case 44:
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
void func_80114A70(u8 *a)
{
    u8 *b = g_Tomba_u8Array_8;
    u8 *g = g_SceneState_u8Array_19;

    if (g[0xE] != 0 && func_80113AD8(a, b) != 0) {
        return;
    }
    S16_AT(a, 0x26) = -0x190;
    S16_AT(a, 0x56) = 0;
    if (g_AreaSection_u8_7 < 9) {
        func_80113DDC(a, b);
        FLOOR4A70()
    } else if (g_AreaSection_u8_7 < 0x10) {
        func_80114118(a, b);
        FLOOR4A70()
    } else {
        func_801144D4(a, b);
        FLOOR4A70()
    }
}

void func_80114CB8();
void func_80114B90(void)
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
        f_StartCooperativeWorker(func_80114CB8, v, 0, 3);
        D_1F80019C = 0;
    }
}

s32 f_TestAndQueueActorForRender();
s32 func_80114C1C(void *a, s32 k)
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
        return ((s32 (*)(void *, s32, u32))f_TestAndQueueActorForRender)(a, k, s);
    }
    return 0;
}

extern s8 g_CurrentCooperativeWorker_s8Array[];
extern s8 g_DiscReadPending_s8Array[];
void func_80114C78(void) {
    f_LoadResourceChunkIntoGroup(U8_AT(*((volatile void **)g_CurrentCooperativeWorker_s8Array), 0x6E), 0xF);
    *((volatile s8 *)g_DiscReadPending_s8Array) = 1;
    f_TerminateCurrentCooperativeWorker();
}

void func_80114CB8(void) {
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
u8 *f_SpawnLastEvilPigAccessActorFromTable(u8 *a, s32 i);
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
void f_SpawnWaterTempleSceneActorsFromPlacementTable(u8 *a, s32 mode)
{
    u8 *e;
    u8 *p;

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
    S16_AT(a, 8) = 0;
    if (e[0] == 0xFF) {
        return;
    }
    do {
        if (e[0xB] == 1 && ((U16_AT(GS08(), 0x5E6) >> g_GameState.area) & 1)) {
            goto next;
        }
        if (e[0xB] == 2 && GS08()[3] != 0) {
            goto next;
        }
        if (mode != 0 && S16_AT(a, 8) >= 0xF) {
            goto next;
        }
        switch (e[0xA]) {
        case 0:
            break;
        case 1:
            if (mode == 6 || mode == 8) {
                GB08()[0x45] = 1;
            } else {
                GB08()[0x45] = 0;
            }
            U16_AT(GB08(), 8) = U16_AT(e, 4);
            U16_AT(GB08(), 0xA) = U16_AT(e, 6);
            U16_AT(GB08(), 0xC) = U16_AT(e, 8);
            break;
        case 2:
            if (!(GS08()[0x15D] & 2)) {
                break;
            }
            goto next;
        case 3:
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
        case 8:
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
        case 13:
            if (GS08()[0x71] != 0xFF) {
                goto next;
            }
            p = f_SpawnLastEvilPigAccessActorFromTable(0, 0);
            if (p != NULL) {
                S16_AT(p, 0x2E) = 0x3425;
                S16_AT(p, 0x32) = -0x15FE;
                S16_AT(p, 0x36) = 0x1033;
                S16_AT(p, 0x56) = 0x114;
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
    spawn:
        p = f_AllocateActor(a, e[0], e[1], e[2]);
        if (p != NULL) {
            *(s32 *)(p + 0x2C) = S16_AT(e, 4) << 16;
            *(s32 *)(p + 0x30) = S16_AT(e, 6) << 16;
            *(s32 *)(p + 0x34) = S16_AT(e, 8) << 16;
            p[3] = e[3];
            S16_AT(p, 0x54) = 0;
            S16_AT(p, 0x56) = 0;
            S16_AT(p, 0x58) = 0;
            *(s32 *)(p + 0x1C) = *(s32 *)(e + 0xC);
            if (mode != 0) {
                *(u8 **)(a + (S16_AT(a, 8) << 2) + 0xC) = p;
                S16_AT(a, 8)++;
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
void f_UpdateWaterTempleSceneController(u8 *a) {
    u8 *g;
    u8 *h;
    s32 k;
    s32 n;
    switch (a[4]) {
    case 0:
        a[4] = 1;
        f_SpawnWaterTempleSceneActorsFromPlacementTable(a, 0);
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
            a[3] = n + 1;
            f_SpawnWaterTempleSceneActorsFromPlacementTable(a, a[3]);
            a[5] = 3;
        }
        func_8012AADC();
        f_SpawnTransientEffect(0x901, 0);
        f_StreamWaterTempleAnimatedVramTiles(0);
        func_8011B900();
        break;
    case 1:
        if (f_UpdateInteriorSceneHandoff(a) != 0) {
            f_SpawnWaterTempleSceneActorsFromPlacementTable(a, a[3]);
        }
        if (g_EventWakeUpTheGiantFish != 0xFF) {
            h = g_Tomba;
            if (h[0x2A] == 0x15 && g_TombaX_s8Array >= 0x313D && g_TombaZ_s8Array >= 0x18F8) {
                *(s16 *)(h + 0x2E) = 0x313C;
                *(s16 *)(h + 0x36) = 0x18F7;
            }
        }
        f_StreamWaterTempleAnimatedVramTiles(1);
        f_PruneRetiredInteriorSceneChildren(a);
        break;
    case 2:
        break;
    case 3:
        f_RetireSceneController(a);
        break;
    }
}

typedef struct { u16 x, y, z; s16 range, shift, base, mul; u8 state; u8 b1; s32 h; u8 lo; u8 hi; } AmbZone8;
extern AmbZone8 D_80142FD4[];
extern u8 g_Tomba_zone;
extern u16 g_TombaX_u16;
extern u16 g_TombaY_u16;
extern u16 g_TombaZ_u16;
void func_801155D4(u8 *a) {
    s32 vol = 0x7FFC;
    u8 zone = g_Tomba_zone;
    s16 i;
    AmbZone8 *s;
    u32 w;
    u32 d;
    s32 v;
    s16 dx, dy, dz;
    u8 *g;

    switch (a[4]) {
    case 0:
        f_ConfigureSoundEffectVoicePartitions(6);
        for (i = 0; (u16)i < 5; i++) {
            D_80142FD4[i].state = 0;
            D_80142FD4[i].b1 = 0;
        }
        a[4] = 1;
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
        f_RetireSceneController(a);
        break;
    }
}

extern u8 g_EventTooDarkToSee;
extern s16 g_ScriptedButtonsHeld;
void func_8011597C(u8 *a) {
    u8 *e = g_Tomba;

    switch (a[4]) {
    case 0:
        a[4] = 1;
        break;
    case 1:
        if (g_EventTooDarkToSee == 0xFF) {
            a[4] = 3;
            break;
        }
        switch (a[5]) {
        case 0:
            {
                u8 *g0 = g_SceneState;

                if (g0[0xE] != 0 && g0[0xF] == 3 && S32_AT(g0, 0x4C) != 0) {
                    a[5] = 1;
                    g_ScriptedButtonsHeld = 0x20;
                    e[5] = 0;
                    e[6] = 0;
                    e[7] = 0;
                }
            }
            break;
        case 1:
            {
                u8 *g1 = g_SceneState;

                if (g1[7] == 2) {
                    a[5] = 2;
                    S32_AT(g1, 0x4C) = 0;
                }
            }
            break;
        case 2:
            {
                u8 *g2 = g_SceneState;

                if (g2[0xE] == 0 && g2[7] == 0) {
                    a[5] = 0;
                    g_ScriptedInteractionMode = 0;
                }
            }
            break;
        }
        break;
    case 2:
        break;
    case 3:
        f_RetireSceneController(a);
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
/* func_801161C4, inlined */
static inline void func_801161C4_inl(u8 *a)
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
/* func_80116330, inlined */
static inline void func_80116330_inl(u8 *a) {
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
/* func_80116430, inlined */
static inline void func_80116430_inl(u8 *a) {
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
/* func_8011655C, inlined */
static inline void func_8011655C_inl(u8 *a) {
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
/* func_80116674, inlined */
static inline void func_80116674_inl(u8 *a) {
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
/* func_80116704, inlined */
static inline void func_80116704_inl(u8 *p)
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
            func_801161C4_inl(a);
            break;
        case 1:
            func_80116330_inl(a);
            break;
        case 2:
            func_80116430_inl(a);
            break;
        case 3:
            func_8011655C_inl(a);
            break;
        case 4:
            func_80116674_inl(a);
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
            func_80116704_inl(a);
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

void func_801161C4(u8 *a)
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

void func_80116254(void *arg0) {
    f_AddItemWithMessage(0x9E, 1);
    f_DespawnGrabbedItem(arg0);
    D_800BFA33 = 2;
    S8_AT(arg0, 4) = 3;
}

void f_UpdateWaterTempleQuestItemPickupActor();
s32 func_8011629C(u8 *a)
{
    u8 *p = f_AllocateActor(a, 1, 5, 3);

    if (p == NULL) {
        return 0;
    }
    *(void **)(p + 0x1C) = f_UpdateWaterTempleQuestItemPickupActor;
    p[3] = 0;
    p[5] = 1;
    *(s16 *)(p + 0x2E) = *(s16 *)(*(u8 **)(a + 0xD4) + 0x2C);
    *(s16 *)(p + 0x32) = *(s16 *)(*(u8 **)(a + 0xD4) + 0x30);
    *(s16 *)(p + 0x36) = *(s16 *)(*(u8 **)(a + 0xD4) + 0x34);
    return 1;
}

void func_80116330(u8 *a) {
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

void func_801163B0(s32 arg0) {
    if (f_TestAndQueueActorForRender() != 0) {
        f_UpdatePickupBlinkRenderFlag(arg0, 0);
    }
}

/* Starts Crystal Panel Blocks a Hole, grants Round Cog item 0x27 with its acquired message, despawns the
 * grabbed pickup, and retires the actor.\n\nEvent ownership atlas: starts 0x2B Open the Water Gate. */
void f_CollectRoundCogPickup(void *arg0) {
    if (f_StartEvent(0x2B) >= 0) {
        f_AddItemWithMessage(0x27, 1);
        f_DespawnGrabbedItem(arg0);
    }
    S8_AT(arg0, 4) = 3;
}

void func_80116430(u8 *a) {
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

void func_801164C0(void *arg0) {
    u16 temp_a0;

    f_TestAndQueueActorForRender();
    temp_a0 = (U16_AT(arg0, 0x40) + 0x40) & 0xFFF;
    U16_AT(arg0, 0x40) = temp_a0;
    S16_AT(arg0, 0x32) = (s16) (U16_AT(arg0, 0x60) + (rsin(temp_a0) >> 8));
    f_UpdatePickupBlinkRenderFlag(arg0, 0);
}

void func_80116518(void *arg0) {
    f_GrantNonGemPickupReward();
    g_GameState.pad1[0x1CE] |= 0x40;
    S8_AT(arg0, 4) = 3;
}

void func_8011655C(u8 *a) {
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

void func_801165EC(s32 arg0) {
    f_TestAndQueueActorForRender();
    f_UpdatePickupBlinkRenderFlag(arg0, 0);
}

/* Starts 100-Year-Old Man, grants the pickup through the native non-gem path, records event bit 0x80, and
 * retires the actor.\n\nEvent ownership atlas: starts 0x89 100-Year-Old Man. */
void f_Collect100YearAmuletPickup(void *arg0) {
    if (f_StartEvent(0x89) >= 0) {
        f_GrantNonGemPickupReward(arg0);
        g_GameState.pad1[0xCC] |= 0x80;
    }
    S8_AT(arg0, 4) = 3;
}

void func_80116674(u8 *a) {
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

void func_8012485C();
extern u8 g_EventOpenTheWaterGate;
void func_80116704(u8 *p)
{
    f_TestAndQueueActorForRender(p);
    if (g_TombaZone_s8Array == 0x1A) {
        p[0] = 1;
    } else {
        p[0] = 2;
    }
    f_UpdatePickupBlinkRenderFlag(p, 0);
}

void func_80116750(u8 *a)
{
    u8 *p = *(u8 **)(a + 0x10);
    s16 k;

    switch (a[5]) {
    case 0:
        *(s16 *)(a + 0x2E) = *(s16 *)(p + 0x2E);
        *(s16 *)(a + 0x32) = *(s16 *)(p + 0x32) - 0xA0;
        *(s16 *)(a + 0x36) = *(s16 *)(p + 0x36);
        f_ResolveActorAreaPlanePosition(a);
        f_ApplyAreaPlaneDirectionToActor(a);
        *(s16 *)(a + 0x4A) = -0x200;
        *(s16 *)(a + 0x44) = 0x1000;
        a[0x29] = 0;
        a[5]++;
        break;
    case 1:
        if (*(s16 *)(a + 0x4A) >= 0) {
            a[0] = 1;
            a[5]++;
        }
    case 2:
    case 3:
        {
            s32 x, y, z;
            k = *(s16 *)(a + 0x44);
            x = k * *(s16 *)(a + 0x48);
            z = k * *(s16 *)(a + 0x4C);
            y = k * *(s16 *)(a + 0x4A);
            *(s32 *)(a + 0x2C) -= x;
            *(s32 *)(a + 0x34) -= z;
            *(s32 *)(a + 0x30) += y;
            f_ResolveActorAreaPlanePosition(a);
        }
        if (f_ProbeActorTerrainAlongFacing(a, 0, 0x32) == 1) {
            *(s16 *)(a + 0x4A) = -0x100;
            a[5]++;
            *(s16 *)(a + 0x44) = *(s16 *)(a + 0x44) >> 1;
        } else {
            *(s16 *)(a + 0x4A) += 0x30;
            if (*(s16 *)(a + 0x4A) > 0x1000) {
                *(s16 *)(a + 0x4A) = 0x1000;
            }
        }
        break;
    }
    if (f_TestAndQueueActorForRender(a) != 0) {
        f_AdvanceActorTimedFrameSequence(a);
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
void func_80116904(u8 *arg0)
{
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
        if ((u32)(*zp - 4) >= 0x7FC) {
            *zp = -1;
        }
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
        if (c1 || c2 || c3) {
            *(s32 *)px = 0x7FFF7FFF;
            continue;
        }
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
void func_80116D3C(u8 *a) {
    u8 *t = g_Tomba;
    s32 v, n, w, k;

    switch (a[4]) {
    case 0:
        a[4] = 1;
        a[5] = 0;
        a[0x29] = 0;
        S32_AT(a, 0x58) = t[0x147];
        S16_AT(a, 0x4E) = 0;
        S32_AT(a, 0x3C) = (s32)D_80144BEC;
        S16_AT(a, 0x32) = -0x14;
    case 1:
        if (t[0x181] == 0) {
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
        S16_AT(a, 0x2C) += (S16_AT(t, 0x98) * 15) >> 11;
        S16_AT(a, 0x2E) += (S16_AT(t, 0x9E) * 15) >> 11;
        S16_AT(a, 0x30) += (S16_AT(t, 0xA4) * 15) >> 11;
        S16_AT(a, 0x48) = 0;
        S16_AT(a, 0x4A) = U16_AT(t, 0x56);
        S16_AT(a, 0x4C) = U16_AT(t, 0x58);
        if (S32_AT(a, 0x58) != t[0x147]) {
            S32_AT(a, 0x58) = t[0x147];
            S16_AT(a, 0x4E) = 0;
        }
        S16_AT(a, 0x4E) += (__builtin_abs((s16)U16_AT(t, 0x44) >> 1) - S16_AT(a, 0x4E)) >> 3;
        n = S16_AT(a, 0x4E) >> 9;
        n += 5;
        if (n >= 0x10) {
            n = 0xF;
        }
        v = (n + 0x10) << 16;
        __asm__ volatile("");
        w = n | 0x1000;
        S32_AT(a, 0x50) = v | w;
        w = __builtin_abs(S16_AT(t, 0x44));
        w -= 0x28;
        if (w > 0x1000) {
            w = 0;
        } else if (w < 0) {
            w = 0x1000;
        } else {
            w = 0x1000 - w;
        }
        S32_AT(a, 0x54) = w;
        a[1] = t[1];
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
void func_80116F70(u8 *a) {
    u8 *o = *(u8 **)(a + 0x10);
    s32 p; u8 t; s32 y; s32 x;
    switch (a[4]) {
    case 0:
        S16_AT(a, 0x32) = -0x28;
        y = (s32)D_80143CF8;
        x = *(u16 *)y;
        S32_AT(a, 0x38) = 0;
        y = ((u16 *)y)[1];
        a[4] = 1;
        a[6] = 0x32;
        a[5] = 0;
        S32_AT(a, 0x50) = 0;
        S32_AT(a, 0x58) = 0x1000;
        S16_AT(a, 0x44) = x;
        S16_AT(a, 0x46) = y;
    case 1:
    case 2:
        p = S32_AT(a, 0x38);
        S32_AT(a, 0x34) = p;
        if (p == 0) {
            p = (s32)D_80143CFC;
            S32_AT(a, 0x38) = p;
            S32_AT(a, 0x34) = p;
        }
        if (a[4] == 1) {
            switch (a[5]) {
            case 0:
                S32_AT(a, 0x50) += 0x22;
                U32_AT(a, 0x58) >>= 1;
                if (U32_AT(a, 0x50) >= 0x400) {
                    S32_AT(a, 0x54) = 0;
                    a[5]++;
                }
                break;
            case 1:
                x = S32_AT(a, 0x54);
                S32_AT(a, 0x50) = ((rsin(x) << 9) >> 12) + 0x400;
                S32_AT(a, 0x54) += 0x199;
                break;
            }
            if (o[4] >= 2 || (t = a[6]--, t == 0)) {
                a[4] = 2;
            } else {
                S16_AT(a, 0x2E) = U16_AT(o, 0x32) - 0x6E;
                S16_AT(a, 0x2C) = U16_AT(o, 0x2E) - ((S16_AT(o, 0x98) * 5) >> 9);
                S16_AT(a, 0x30) = U16_AT(o, 0x36) - ((S16_AT(o, 0xA4) * 5) >> 9);
            }
        } else {
            S32_AT(a, 0x58) += 0x200;
            y = S32_AT(a, 0x50);
            if ((u32)y < 0x81) {
                a[4] = 3;
                return;
            }
            S32_AT(a, 0x50) = y - 0x66;
        }
        a[1] = o[1];
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

extern u8 D_80144508[];
void func_80117198(u8 *a) {
    s32 st;
    u8 *p;

    st = a[4];
    p = *(u8 **)(a + 0x10);
    switch (st) {
    case 0:
        a[4]++;
        a[5] = 0x2D;
        *(u8 **)(a + 0x3C) = D_80144508;
        a[0x29] = 0;
        S16_AT(a, 0x4E) = 0;
        S16_AT(a, 0x32) = -0x14;
        do {
            st = a[4];
        } while (0);
    case 1:
    case 2:
        a[1] = 1;
        if (st == 1) {
            S16_AT(a, 0x4E) += (0x100 - S16_AT(a, 0x4E)) >> 3;
            if (p[4] >= 2) {
                a[4] = 2;
            } else {
                u8 c = a[5];
                a[5] += 0xFF;
                if (c == 0) {
                    a[4] = 2;
                }
            }
        } else {
            S16_AT(a, 0x4E) += -S16_AT(a, 0x4E) >> 3;
            if (S16_AT(a, 0x4E) <= 0x20) {
                a[4] = 3;
            }
        }
        { s32 w = S16_AT(a, 0x4E) * 3; st = w >> 5;
        st += 3;
        w = (st + 0x10) << 16;
        st |= 0x1000;
        S32_AT(a, 0x50) = w | st; }
        S32_AT(a, 0x54) = (0x100 - S16_AT(a, 0x4E)) << 2;
        a[0x29] += 3;
        if (a[0x29] >= 0x38) {
            a[0x29] -= 0x38;
        }
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

typedef struct { s16 vx, vy, vz, pad; } SV_7a9b;
extern u8 *g_UiPrimitiveCursor_u8Ptr;
extern s32 D_1F800090_s32;
void func_8011731C(u8 *s, s32 dv, s16 dz, s32 du)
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
void func_80117628(u8 *a)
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
        func_80031F84(&pos, &col, a + 0x54);
        func_8011731C(D_80145000, ((u8 *)q)[1], 0, ((u8 *)q)[0]);
        U16_AT(a, 0x5A) += 0x400;
    }
    gte_ldfcdir(0, 0, 0x1000 - q[4]);
    i = 0;
    *dq = (q[4] >> 2) + 0xC00;
    S16_AT(a, 0x58) = 0x800;
    m = 0x80;
    col.g = m;
    for (; i < 4; i++) {
        func_80031F84(&pos, &col, a + 0x54);
        func_8011731C(D_80145000, m - ((u8 *)q)[1], 0, m - ((u8 *)q)[0]);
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
void func_80117920(u8 *a0)
{
    SVecL u;
    SVecL v;
    SVecL w;
    u8 *a = a0;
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
        f_SetEffectRenderTransform(&u, D_800A1CD4, a + 0x48);
        LDV0(&u);
        if (f_ProjectEffectPointToScreenAndDepth(*(s16 *)(a + 0x32)) == 0) {
            *p90 = 0;
            *p84 <<= 2;
            *p88 = *p84;
            func_800328BC(a, tbl + c * 8);
        }
        c++;
        if (c >= 6) {
            c = 0;
        }
    }
    if (a[5] >= 0x24) {
        GTE_LDDQ60_SPLIT();
        tbl = D_80143C5C;
        c = (u16)(g_FrameCounter_u16 % 6u);
        for (j = 0; j < 8; j++) {
            u.x = 0x2DC2;
            u.y = (j * -0x677) / 8 - 0x21FF;
            u.z = 0x2134;
            f_SetEffectRenderTransform(&u, D_800A1CD4, a + 0x48);
            LDV0(&u);
            if (f_ProjectEffectPointToScreenAndDepth(*(s16 *)(a + 0x32)) == 0) {
                *p90 = 0;
                *p84 <<= 1;
                *p88 = *p84;
                func_800328BC(a, tbl + c * 8);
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
        v.y = w.y + (h + k * 3) * k;
        {
            SVecL *pv = &v;

            f_SetEffectRenderTransform(pv, D_800A1CD4, a + 0x48);
            LDV0(pv);
            if (f_ProjectEffectPointToScreenAndDepth(*(s16 *)(a + 0x32)) == 0) {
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
void func_80117E84(u8 *arg0)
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
    for (i = 0; i < 7; i++, v += 2) {
        gte_ldv3(&v[0], &v[1], &v[2]);
        T2_rtpt4();
        gte_stflg(&flg);
        if (flg < 0) {
            continue;
        }
        T2_avsz3();
        T2_stotz(&otz);
        otz += S16_AT(a, 0x32);
        otz = (otz >> (otz >> 10)) + ((otz >> 10) << 9);
        if ((u32)(otz - 4) >= 0x7FC) {
            otz = -1;
        }
        if (otz <= 0) {
            continue;
        }
        T2_stsxy3_f3(p);
        p[1] = col;
        p[5] = 0x55555555;
        ot = &g_RenderOrderingTables[otz];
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
void func_80118374(u8 *a)
{
    s16 sp[6];
    s8 *s = (s8 *)(a + 0x50);
    u8 *e;

    switch (a[4]) {
    case 0:
        *(u8 **)(a + 0x50) = D_800A0B38;
        *(s16 *)(a + 0x48) = 0;
        *(s16 *)(a + 0x4A) = 0;
        *(s16 *)(a + 0x4C) = 0;
        s[4] = 0;
        a[0x29] = 0;
        a[4] = 1;
        a[5] = 0;
    case 1:
        *(u8 **)(a + 0x3C) = D_801450DC + s[4] * 4;
        a[0x29] = D_80145110[s[4]];
        if (++s[4] >= 0xC) {
            a[4] = 2;
        } else {
            f_TestEffectVisibility(a);
        }
        switch (a[5]) {
        case 2: break;
        case 0:
            if (++s[4] >= 6) {
                a[5] = 1;
            }
            break;
        case 1:
            sp[1] = *(s16 *)(a + 0x2C);
            sp[3] = *(s16 *)(a + 0x2E) - 0x8C;
            sp[5] = *(s16 *)(a + 0x30);
            e = f_SpawnTransientEffectAtFixedPosition(8, sp, 0);
            if (e != NULL) {
                e[0x28] = a[0x28];
            }
            a[5]++;
            break;
        }
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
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
void func_80118514(u8 *a) {
    St8514 *p = (St8514 *)(a + 0x50);
    s32 i;
    s32 one;

    switch (a[4]) {
    case 0:
        S32_AT(a, 0x48) = 0;
        S32_AT(a, 0x4C) = 0;
        S32_AT(a, 4) = 1;
    case 1:
        if (g_Tomba_zone != 0x27) {
            a[1] = 0;
            break;
        }
    case 2:
        if (a[4] == 2) {
            one = 1;
            switch (a[5]) {
            case 0:
                do {
                    a[5] = one;
                } while (0);
            case 1:
                p->h2 += (0x800 - p->h2) >> 3;
                p->b1 += (0x10 - p->b1) >> 3;
                break;
            }
        } else {
            switch (a[5]) {
            case 0:
                p->t = 0;
                for (i = 0; i < 12; i++) {
                    p->arr[i] = ~(rand() & 0x3FF);
                }
                a[5]++;
            case 1:
                if (p->b1 >= 0x31) {
                    a[5]++;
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
                    if (a[4] == 1) {
                        p->arr[i] = ~(rand() & 0x1F);
                    } else {
                        p->arr[i] = 0;
                    }
                }
            }
        }
        S16_AT(a, 0x4A) += 0xD;
        p->h8 -= 0x3A;
        a[1] = 1;
        break;
    case 3:
        f_DestroyActor(a);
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
void func_801187F4(u8 *a)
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
    for (; i < 4; i++) {
        do {
            f_SetEffectRenderTransform(a + 0x2C, &col, a + 0x48);
        f_DrawPackedGouraudQuadStream(D_80109914, 0, S16_AT(a, 0x32), 0);
        } while (0);
        U16_AT(a, 0x4A) += 0x400;
    }
    ang = S16_AT(s, 8);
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
    func_80029664(pts, 0x24, cols, flags);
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
                *p88 = *p84;
                f_DrawProjectedSpriteDefinitionStream(D_801099EC.d, D_801099EC.n);
                func_80029664(pts, 3, &x, &c);
            }
        }
        ang += 0x155;
    }
}

extern s16 D_1F8000D2;
void func_80118CC4(u8 *a) {
    u8 *b = a + 0x50;
    s32 t;
    s32 r;

    switch (a[4]) {
    case 0:
        a[4] = 1;
        a[5] = 0;
        a[6] = 0;
        a[7] = 0;
        S16_AT(b, 2) = 0x1000;
        S16_AT(b, 0xC) = 0;
        S16_AT(b, 0x18) = 0;
        b[7] = 0;
        b[0x13] = 0;
        if (g_EventFindAnotherReflector == 0xFF) {
            a[4] = 2;
        }
        break;
    case 1:
        if (g_InsideWeaponlessInterior == 0) {
            a[4] = 3;
            break;
        }
        switch (a[5]) {
        case 0:
            a[5] = 1;
        case 1:
            if (S16_AT(b, 2) > 0) {
                S16_AT(b, 2) -= 0x44;
            } else {
                a[5]++;
            }
            break;
        case 2:
            r = rsin(g_FrameCounter_u16);
            S16_AT(b, 2) = (r >> 4) + (rand() & 0x1FF);
            if (a[6] >= 3 && a[7] >= 3) {
                a[5]++;
            }
            break;
        case 3:
            if (S16_AT(b, 2) < 0x1000) {
                S16_AT(b, 2) += 0x199;
            } else {
                a[5]++;
            }
            break;
        case 4:
            if (a[6] >= 4 && a[7] >= 4) {
                a[4] = 2;
                a[5] = 0;
            }
            break;
        }
        switch (a[6]) {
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
            if (a[5] >= 2) {
                a[6]++;
            }
            break;
        case 1:
            S16_AT(b, 0xC) += 0x2D;
            if (S16_AT(b, 0xC) >= 0x1000) {
                S16_AT(b, 0xC) = 0x1000;
                a[6]++;
            }
            break;
        case 2:
            b[9] -= b[9] >> 2;
            b[0xA] -= b[0xA] >> 2;
            b[4] >>= 1;
            b[5] >>= 1;
            b[6] >>= 1;
            if (b[6] < 0x10) {
                a[6]++;
            }
            break;
        case 3:
            b[8] = rand() | 0x80;
            if (a[5] >= 3) {
                a[6]++;
            }
            break;
        case 4:
            break;
        }
        switch (a[7]) {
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
            if (a[5] >= 2) {
                a[7]++;
            }
            break;
        case 1:
            S16_AT(b, 0x18) += 0x2D;
            if (S16_AT(b, 0x18) >= 0x1000) {
                S16_AT(b, 0x18) = 0x1000;
                a[7]++;
            }
            break;
        case 2:
            b[0x15] -= b[0x15] >> 2;
            b[0x16] -= b[0x16] >> 2;
            b[0x10] >>= 1;
            b[0x11] >>= 1;
            b[0x12] >>= 1;
            if (b[0x12] < 0x10) {
                a[7]++;
            }
            break;
        case 3:
            b[0x14] = rand() | 0x80;
            if (a[5] >= 3) {
                a[7]++;
            }
            break;
        case 4:
            break;
        }
        a[1] = 1;
        break;
    case 2:
        if (g_InsideWeaponlessInterior == 0) {
            a[4] = 3;
            break;
        }
        if (D_1F8000D2 >= 0x394F) {
            a[1] = 0;
            break;
        }
        switch (a[5]) {
        case 0:
            S32_AT(b, 4) = 0;
            S32_AT(b, 0x10) = 0;
            S32_AT(b, 8) = 0;
            S32_AT(b, 0x14) = 0;
            S16_AT(b, 0xC) = 0x1000;
            S16_AT(b, 0x18) = 0x1000;
            a[5] = 1;
        case 1:
            b[8] = b[0x14] = (rand() & 0x7F) - 0x80;
            break;
        }
        a[1] = 1;
        break;
    case 3:
        f_DestroyActor(a);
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
void func_8011920C(u8 *a)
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
    func_800321D8(&v.v[0], &col, &v.v[1]);
    f_DrawPackedGouraudQuadStream(D_8014464C, 0, -0x64, 0);
    func_800321D8(&v.v[2], &col, &v.v[3]);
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
        func_80029664(w, 2, &x, &c);
        f_SetEffectProjectionTransform(6);
        LDV0(w);
        if (f_ProjectEffectPointToScreenAndDepth(0) == 0) {
            { s32 u = S32_AT(s, 8); *p88 = *p84; func_8002E680(0, 0xF, u, 0x28); }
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
        func_80029664(w, 2, &x, &c);
        f_SetEffectProjectionTransform(6);
        LDV0(w);
        if (f_ProjectEffectPointToScreenAndDepth(0) == 0) {
            { s32 u = S32_AT(s, 0x14); *p88 = *p84; func_8002E680(0, 0xF, u, 0x28); }
        }
    }
}

void func_80119578(u8 *a)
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
void func_8011973C(u8 *a)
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
void func_801198CC(u8 *a)
{
    u8 *p;
    u8 *s;
    s32 *q = (s32 *)(a + 0x50);

    switch (a[4]) {
    case 0:
        PTR_AT(a, 0x40) = D_8014511C;
        PTR_AT(a, 0x3C) = D_8014511C;
        PTR_AT(a, 0x50) = D_801450B4;
        a[4] = 1;
        a[5] = 0;
        a[0x29] = 0;
    case 1:
        switch (a[5]) {
        case 0:
            if (S16_AT(a, 0x2E) < q[1]) {
                a[5] = 1;
            } else {
                S16_AT(a, 0x2E) -= 0x1A;
                S16_AT(a, 0x2C) += -0x10 + (rand() >> 11);
                S16_AT(a, 0x30) += -0x10 + (rand() >> 11);
            }
            break;
        case 1:
            p = PTR_AT(a, 0x40);
            PTR_AT(a, 0x3C) = p;
            if (p == NULL) {
                a[4] = 2;
            }
            break;
        }
        if (f_TestEffectVisibility(a) == 0) {
            f_ResolveEffectFourByteStreamPayload(a);
            break;
        }
        s = g_Camera_u8Array;
        S16_AT(a, 0x48) = -S16_AT(s, 0x20);
        S16_AT(a, 0x4A) = -S16_AT(s, 0x22);
        S16_AT(a, 0x4C) = -S16_AT(s, 0x24);
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

#define gte_lddq60() __asm__ volatile("addiu $10, $0, 6; ctc2 $10, $27; addiu $10, $0, 0; ctc2 $10, $28" : : : "$10")
void func_80119A48(u8 *a0)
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
/* func_8011BD98, inlined (its parameters in another order) */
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
void func_80119C84(u8 *a)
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

void func_80119EC4(u8 *a)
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

void func_8011A0F8(u8 *a)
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
void func_8011A7E8(u8 *a)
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

void func_8011AD6C(u8 *a0)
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
void func_8011B124(u8 *a) {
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

s32 func_8011B344(s32 arg0, s32 arg1, s32 arg2, s32 arg3) {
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
void func_8011B398(u8 *a)
{
    s32 i;
    s32 *p;

    switch (a[4]) {
    case 0:
        b398_clear();
        a[4] = 1;
    case 1:
        if (g_PurifiedAreas & 0x100) {
            a[1] = 0;
        } else if (g_InsideWeaponlessInterior != 0) {
            a[1] = 0;
            p = D_801485E8;
        for (i = 0; i < 32; i++) {
                *p = 0x7FFF7FFF;
            }
        } else {
            a[1] = 1;
            *(u16 *)(a + 0x2C) -= 0xC;
            *(u16 *)(a + 0x2E) += 0x65;
            *(u16 *)(a + 0x30) += 0x38;
        }
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

extern s32 D_1F800090[];
void f_UpdateWaterTempleQuestPropActor();
void func_8011B4A8(u8 *p)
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
void func_8011B510(u8 *a) {
    u8 *b = a;
    s32 t;
    s32 r;
    s32 x;
    register s32 w __asm__("$3");
    s32 pad[2];
    s32 *p84 = &D_1F800084;
    s32 *p88 = &D_1F800088;
    if (S32_AT(a, 0x34) == 0) return;
    f_SetEffectProjectionTransform(6);
    t = S32_AT(a, 0x34);
    AREA_gte_ldv0(a + 0x2C);
    if (f_ProjectEffectPointToScreenAndDepth(S16_AT(a, 0x32)) == 0) {
        r = rsin(S32_AT(a, 0x50));
        {
        register s32 k __asm__("$4");
        s32 y;
        x = (k = *p84) * r; //P
        w = S32_AT(a, 0x58); //P
        y = k * (0x1000 - w); //P
        D_1F800090_s32 = w; //P
        *p88 = (x << 1) >> 12; //P
        *p84 = (u32)y >> 12; //P
        }
        t = func_800328BC(a, t);
    }
    S32_AT(b, 0x38) = t;
}

void func_8011B5EC(u8 *p)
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
void func_8011B654(u8 *p)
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
void func_8011B6C0(u8 *a)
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

void func_8011B7E4(u8 *p) {
    s32 *d = D_1F800090;
    s32 i;

    gte_ldfcdir(0, 0, 0);
    *d = 0;
    for (i = 0; i < 4; i++) {
        func_80031AC4(p + 0x2C, p + 0x50, p + 0x48);
        f_DrawPackedGouraudQuadStream(S32_AT(p, 0x3C), 0, S16_AT(p, 0x32), 0);
        S16_AT(p, 0x4E) += 0x400;
    }
    func_80027CB4(p);
}

void func_8011B878(u8 *a)
{
    u32 v;
    switch (a[4]) {
    case 0:
        *(s16 *)(a + 0x32) = -330;
        a[4] = 1;
        a[5] = 0;
    case 1:
        v = a[5];
        a[1] = 1;
        if (v < 36) {
            a[5] = v + 1;
        }
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void func_8011B900(void) {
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

void func_8011B9D0(u8 *a) {
    RiseMotion *m = (RiseMotion *)(a + 0x50);

    switch (a[4]) {
    case 0:
        m->pos = 20;
        a[4] = 1;
        m->vel = 10;
        S16_AT(m, 4) = 200;
    case 1:
        f_TestEffectVisibility(a);
        m->pos += m->vel;
        if (m->pos > 0xC8) {
            a[4] = 2;
        }
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

typedef struct { s16 pos; s16 vel; s16 max; } RiseMotion3;
void func_8011BA90(u8 *a) {
    RiseMotion3 *m = (RiseMotion3 *)(a + 0x50);

    switch (a[4]) {
    case 0:
        a[4] = 1;
        m->vel = 10;
    case 1:
        f_TestEffectVisibility(a);
        m->pos += m->vel;
        if (m->pos > m->max) {
            a[4] = 2;
        }
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void func_8011BB40(u8 *a)
{
    switch (a[4]) {
    case 0:
        a[4] = 1;
        *(s16 *)(a + 0x4E) = 0;
    case 1:
        if (*(s16 *)(a + 0x4E) < 8 && (g_FrameCounter_u16 & 1)) {
            *(s16 *)(a + 0x4E) += 1;
        }
        a[1] = 1;
        break;
    case 2:
        if (*(s16 *)(a + 0x4E) <= 0) {
            goto kill;
        }
        if (g_FrameCounter_u16 & 1) {
            *(s16 *)(a + 0x4E) -= 1;
        }
        a[1] = 1;
        break;
    case 3:
    kill:
        f_DestroyActor(a);
        break;
    }
}

typedef struct { s16 x, y, z, pad; } AreaSVec;
extern u8 D_80143D48[];
extern s32 D_80143D44;
void func_8011BC14(u8 *a) {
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

void func_8011BCC8(u8 *arg) {
    u8 *a = arg;
    u8 *o = arg = *(u8 **)(a + 0x10);
    u8 *p = *(u8 **)(o + 0x10);

    switch (a[4]) {
    case 0:
        S16_AT(a, 0x32) = -0x5A;
        a[4] = 1;
    case 1:
        S16_AT(a, 0x2C) = 0x2687;
        S16_AT(a, 0x2E) = -0xE14;
        S16_AT(a, 0x30) = 0x16FC;
        if (o[5] >= 4) {
            a[4] = 2;
        } else {
            s32 t = S16_AT(p, 0x32);
            a[1] = 1;
            S32_AT(a, 0x50) = (0x140 - t) * 13;
        }
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void func_8011BD98(s32 k, s16 *pos, s32 life)
{
    Spawn914(pos, k, life);
}

void func_8011BF0C(u8 *a)
{
    u8 *o = *(u8 **)(a + 0x10);

    switch (a[4]) {
    case 0:
        a[4] = 1;
    case 1:
        *(s16 *)(a + 0x2C) = *(s16 *)(o + 0x2E);
        *(s16 *)(a + 0x2E) = *(s16 *)(o + 0x32);
        *(s16 *)(a + 0x30) = *(s16 *)(o + 0x36);
        f_SpawnTransientEffectAtShortPosition(0x914, a + 0x2C, -0x1E);
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void func_8011BFA8(u8 *a)
{
    u16 *f = (u16 *)(a + 0x50);
    s32 c;

    switch (a[4]) {
    case 0:
        S16_AT(a, 0x32) = -0x5A;
        S16_AT(a, 0x48) = rand() | 1;
        S16_AT(a, 0x4A) = rand() | 1;
        S16_AT(a, 0x4E) = 0;
        a[4] = 1;
    case 1:
        if (*f & 4) {
            U16_AT(a, 0x4E) += 0x199;
        } else {
            U16_AT(a, 0x4E) += 0x88;
        }
        if (*f & 1) {
            c = S16_AT(a, 0x4E) < 0x2000;
        } else {
            c = S16_AT(a, 0x4E) < 0x1000;
        }
        if (!c) {
            a[4] = 2;
        } else {
            f_TestEffectVisibility(a);
        }
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void func_8011C0C0(void *a, void *b, s32 x, s32 y)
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
void func_8011C148(u8 *a) {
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
    if ((s16)func_8011CC48(a)) {
        f_ConfigureAquaticPlantMotion(a, 0);
        a[5] = 3;
        a[6] = 0;
        S16_AT(a, 0x6C) = 0;
    }
}

#define C0(p) PTR_AT(p, 0xC0)
void func_8011C260(u8 *a)
{
    s16 s = S16_AT(a, 0x76);
    u8 *g;

    switch (s) {
    case 0:
        if (a[0x2B] == 0) {
            return;
        }
        S16_AT(a, 0x76)++;
        break;
    case 1:
        if (a[0x2B] & 0x80) {
            S16_AT(a, 0x48) = S16_AT(a, 0x4C) = 0x200;
            g = g_SceneState;
            if (S32_AT(g, 0x50) == 0) {
                f_SpawnAreaIndexedPersistentPickupOnce(a, 0);
                S32_AT(g, 0x50) = s;
            }
        } else {
            S16_AT(a, 0x48) = S16_AT(a, 0x4C) = 0x180;
        }
        S16_AT(a, 0x52) = -8;
        if (f_TestWrappedAngleSide(a[0x46] << 4, S16_AT(a, 0x56), 1)) {
            S16_AT(a, 0x4C) = -S16_AT(a, 0x4C);
            S16_AT(a, 0x52) = -S16_AT(a, 0x52);
        }
        a[0x2B] = 0;
        a[0x5F] = 1;
        if (a[1]) {
            f_PlaySoundEffect(0xF, -5, 0);
        }
        S16_AT(a, 0x76)++;
        break;
    case 2:
        S16_AT(C0(a), 0xC) += S16_AT(a, 0x4C);
        if (S16_AT(C0(a), 0xC) < -S16_AT(a, 0x48) || S16_AT(a, 0x48) < S16_AT(C0(a), 0xC)) {
            if (S16_AT(a, 0x4C) > 0) {
                S16_AT(C0(a), 0xC) = S16_AT(a, 0x48);
            } else {
                S16_AT(C0(a), 0xC) = -S16_AT(a, 0x48);
            }
            S16_AT(a, 0x48) -= 0x18;
            if (S16_AT(a, 0x48) <= 0) {
                S16_AT(C0(a), 0xC) = 0;
                S16_AT(a, 0x76) = 0;
                break;
            }
            if (S16_AT(a, 0x48) <= 0xA0) {
                a[0x5F] = 0;
            }
            S16_AT(a, 0x4C) = -S16_AT(a, 0x4C);
            S16_AT(a, 0x52) = -S16_AT(a, 0x52);
        }
        S16_AT(a, 0x4C) += S16_AT(a, 0x52);
        if (S16_AT(a, 0x4C) > 0 && S16_AT(a, 0x4C) < 0x60) {
            S16_AT(a, 0x4C) = 0x60;
        } else if (S16_AT(a, 0x4C) < 0) {
            if (S16_AT(a, 0x4C) > -0x60) {
                S16_AT(a, 0x4C) = -0x60;
            }
        }
        break;
    }
    if (a[0x2B]) {
        S16_AT(a, 0x76) = 1;
    }
}

void func_8011C4BC(u8 *a)
{
    s32 r = 0;
    s32 t;
    u8 *g;

    switch (a[6]) {
    case 0:
        U16_AT(*(u8 **)(a + 0xC0), 0x38) += U16_AT(a, 0x4E);
        U16_AT(*(u8 **)(a + 0xC0), 0x3A) -= U16_AT(a, 0x50);
        if (U16_AT(*(u8 **)(a + 0xC0), 0x3A) < S16_AT(a, 0x74) - S16_AT(a, 0x40)) {
            U16_AT(*(u8 **)(a + 0xC0), 0x3A) = S16_AT(a, 0x74) - S16_AT(a, 0x40);
            r = 1;
        }
        t = r;
        break;
    case 1:
        U16_AT(*(u8 **)(a + 0xC0), 0x38) -= U16_AT(a, 0x4E);
        U16_AT(*(u8 **)(a + 0xC0), 0x3A) += U16_AT(a, 0x50);
        if (S16_AT(a, 0x74) + S16_AT(a, 0x40) < U16_AT(*(u8 **)(a + 0xC0), 0x3A)) {
            U16_AT(*(u8 **)(a + 0xC0), 0x3A) = S16_AT(a, 0x74) + S16_AT(a, 0x40);
            r = 1;
        }
        t = r;
        break;
    default:
        t = r;
    }
    if (t) {
        S16_AT(a, 0x40) -= S16_AT(a, 0x4A);
        if (S16_AT(a, 0x40) <= 0) {
            U16_AT(*(u8 **)(a + 0xC0), 0x3A) = S16_AT(a, 0x74);
            if (S16_AT(a, 0x6C) != 0) {
                U16_AT(*(u8 **)(a + 0xC0), 0x38) = S16_AT(a, 0x64);
                U16_AT(*(u8 **)(a + 0xC0), 0x3A) = S16_AT(a, 0x66);
                a[5] = 0;
                a[6] = 0;
                S16_AT(a, 0x40) = 0x14;
            } else {
                a[5] = 4;
            }
            return;
        }
        a[6] = 1 - a[6];
    }
    if (S16_AT(a, 0x6C) == 0) {
        if (a[0x5E] == 0) {
            if (a[0x29] != 0 && a[6] == 0) {
                g = g_Tomba;
                if (!(g[0x145] & 1) && g[0x164] == 0) {
                    U16_AT(g, 0x32) += 5;
                }
            }
        } else {
            f_ConfigureAquaticPlantMotion(a, a[0x5E]);
            a[6] = 1;
            S16_AT(a, 0x6C) = 1;
        }
    } else if ((s16)func_8011CC48(a)) {
        U16_AT(*(u8 **)(a + 0xC0), 0x38) = S16_AT(a, 0x64);
        U16_AT(*(u8 **)(a + 0xC0), 0x3A) = S16_AT(a, 0x66);
        f_ConfigureAquaticPlantMotion(a, 0);
        a[6] = 0;
        S16_AT(a, 0x6C) = 0;
    }
    if (S16_AT(a, 0x50) > 0x20) {
        S16_AT(a, 0x50)--;
    }
    func_8011CCAC(a);
}

/* Main Water Temple aquatic-plant lifecycle, dispatching active, hit, destruction, render, and cleanup
 * phases; destruction starts Secret of the Aquatic Plant. */
void f_UpdateWaterTempleAquaticPlantActor(void *arg0) {
    u8 temp_v1;
    u8 temp_v1_2;

    temp_v1 = U8_AT(arg0, 4);
    switch (temp_v1) {                              /* switch 1; irregular */
    case 0:                                         /* switch 1 */
        func_8011C890(arg0);
        return;
    case 1:                                         /* switch 1 */
        f_TestAndQueueActorForRender(arg0);
        if (g_TimeStopped == 0) {
            temp_v1_2 = U8_AT(arg0, 5);
            switch (temp_v1_2) {                    /* switch 2; irregular */
            case 0:                                 /* switch 2 */
                func_8011C148(arg0);
                break;
            case 3:                                 /* switch 2 */
                func_8011C4BC(arg0);
                break;
            case 4:                                 /* switch 2 */
                func_8011C974(arg0);
                break;
            }
            func_8011CA98(arg0);
            func_8011C260(arg0);
            S8_AT(arg0, 0x29) = 0;
        }
        if (U8_AT(arg0, 1) != 0) {
            f_UpdateActorScaledOffsetModelTransforms(arg0);
            return;
        }
        return;
    case 2:                                         /* switch 1 */
        f_DestroyWaterTempleAquaticPlant(arg0);
        return;
    case 3:                                         /* switch 1 */
        f_DestroyActor(arg0);
        break;
    }
}

void func_8011C890(u8 *a)
{
    if (f_InitializeSinglePartActorModel(a, 0xC, 0x67) == 0) {
        u8 *c;
        S16_AT(a, 0x62) = 1;
        S16_AT(*(u8 **)(a + 0xC0), 0x38) = 0x1000;
        S16_AT(*(u8 **)(a + 0xC0), 0x3A) = 0x1000;
        S16_AT(a, 0x64) = 0x1000;
        S16_AT(a, 0x66) = 0x1000;
        S16_AT(a, 0xBC) = 0x1000;
        S16_AT(a, 0xBA) = 0x1000;
        S16_AT(a, 0xB8) = 0x1000;
        S16_AT(a, 0x40) = 0x14;
        c = *(u8 **)(a + 0xC0);
        a[0] = 1;
        S16_AT(a, 0x6C) = 0;
        S16_AT(a, 0x76) = 0;
        S16_AT(a, 0x78) = 0;
        S16_AT(a, 0x7A) = 0;
        a[0x29] = 0;
        a[0x2B] = 0;
        a[0x5E] = 0;
        a[0x5F] = 0;
        a[4]++;
        S16_AT(c, 0x3C) = S16_AT(c, 0x38);
        func_8011CCAC(a);
        if (f_ResolveActorTerrainSurfaceOrientation(a) != 0) {
            u16 x = g_GroundYaw_u16_2;
            u16 y = g_GroundPitch_u16;
            S16_AT(a, 0x56) = x;
            S16_AT(a, 0x58) = y & 0xFFF;
        }
        f_UpdateActorScaledOffsetModelTransforms(a);
    }
}

void func_8011C974(u8 *a)
{
    if (a[0x29] == 0) {
        f_ConfigureAquaticPlantMotion(a, 1);
        a[5] = 3;
        a[6] = 1;
        *(s16 *)(a + 0x6C) = 1;
    }
}

/* Spawns the aquatic-plant destruction effects, starts Secret of the Aquatic Plant, sets the Water Temple
 * plant bit, increments the global destroyed count, and queues message 0x6E after the tenth plant.\n\nEvent
 * ownership atlas: starts 0x7F Secret of the Aquatic Plant. */
void f_DestroyWaterTempleAquaticPlant(u8 *a) {
    f_SpawnEffectTemplateInstances(S32_AT(PTR_AT(a, 0xC0), 0x40), a + 0x2C, 0xA00, -0x7FDC);
    f_PlaySoundEffect(0xC, 0, 0);
    S16_AT(a, 0x32) -= 0x96;
    f_SpawnEffectTemplateInstances(S32_AT(PTR_AT(a, 0xC0), 0x40), a + 0x2C, 0xA00, 0x2C);
    f_PlaySoundEffect(0xC, 0, 0);
    if (f_StartEvent(0x7F) >= 0) {
        g_GameState.pad1[0x15C] |= 2;
        if (++g_GameState.pad1[0x1C0] >= 10) {
            f_QueueResourceMessage(0x6E, 0x41);
        }
    }
    a[4] = 3;
}

void func_8011CA98(u8 *a)
{
    switch (S16_AT(a, 0x78)) {
    case 1:
        S16_AT(C0(a), 0xC) += S16_AT(C0(a), 0x14);
        S16_AT(C0(a), 0x14) -= 8;
        if (S16_AT(C0(a), 0x14) < -0x20) {
            S16_AT(a, 0x78) = 0;
            S16_AT(C0(a), 0xC) = 0;
        }
        break;
    case 2:
        S16_AT(C0(a), 0xC) -= S16_AT(C0(a), 0x14);
        S16_AT(C0(a), 0x14) -= 8;
        if (S16_AT(C0(a), 0x14) < -0x20) {
            S16_AT(a, 0x78) = 0;
            S16_AT(C0(a), 0xC) = 0;
        }
        break;
    }
    if (a[0x2B]) {
        S16_AT(a, 0x78) = 0;
        S16_AT(C0(a), 0xC) = 0;
    }
}

/* Configures scale velocity, amplitude, center, and step size for the aquatic plant's idle, grabbed, and
 * fast-return motion modes. */
void f_ConfigureAquaticPlantMotion(u8 *a, s16 b)
{
    s32 v = (S16_AT(a, 0x62) << 5) + 0x30;

    S16_AT(a, 0x4E) = v;
    S16_AT(a, 0x50) = v;
    switch (b) {
    case 0:
        S16_AT(a, 0x4A) = 0x10;
        S16_AT(a, 0x74) = S16_AT(a, 0x66) - (S16_AT(a, 0x66) >> 4);
        S16_AT(a, 0x40) = S16_AT(a, 0x66) >> 5;
        break;
    case 1:
        S16_AT(a, 0x74) = S16_AT(a, 0x66);
        S16_AT(a, 0x40) = S16_AT(a, 0x66) >> 5;
        S16_AT(a, 0x40) += S16_AT(a, 0x66) >> 6;
        S16_AT(a, 0x4A) = 0x20;
        break;
    case 2:
        S16_AT(a, 0x74) = S16_AT(a, 0x66);
        S16_AT(a, 0x40) = S16_AT(a, 0x66) >> 3;
        S16_AT(a, 0x4E) += 0x70;
        S16_AT(a, 0x50) += 0x70;
        S16_AT(a, 0x4A) = 0x40;
        break;
    }
}

s32 func_8011CC48(u8 *a)
{
    s16 v;

    if (a[0x29] != 0) {
    if (*(s16 *)(a + 0x78) == 0) {
        v = *(s16 *)(a + 0x44);
        if (v > 0) {
            *(s16 *)(a + 0x78) = 1;
            *(s16 *)(*(u8 **)(a + 0xC0) + 0x14) = 0x20;
        } else if (v < 0) {
            *(s16 *)(a + 0x78) = 2;
            *(s16 *)(*(u8 **)(a + 0xC0) + 0x14) = 0x20;
        }
    }
    return 1;
    }
    return 0;
}

void func_8011CCAC(void *arg0) {
    s32 temp_v0_2;
    u32 temp_v0;

    temp_v0 = (u16) U16_AT(VOIDP_AT(arg0, 0xC0), 0x38) >> 5;
    S16_AT(arg0, 0x80) = (s16) temp_v0;
    S16_AT(arg0, 0x82) = (s16) (temp_v0 * 2);
    temp_v0_2 = (s32) (U16_AT(VOIDP_AT(arg0, 0xC0), 0x3A) * 0x113) >> 0xC;
    S16_AT(arg0, 0x84) = (s16) temp_v0_2;
    S16_AT(arg0, 0x86) = (s16) (temp_v0_2 * 2);
}

extern u8 D_800BFA3A;
extern s32 D_800BF860;
void func_8011CD00(u8 *a)
{
    u8 *g;
    u8 *p;

    f_TestAndQueueActorForRender(a);
    switch (a[5]) {
    case 0:
        g = (u8 *)&g_GameState;
        if (g[0x6F] == 0xFF) {
            if (g[0x6E] != 0xFF) {
                f_SetActorPartModel(*(u8 **)(a + 0xC0), 0xC, 0x2C);
                a[5] = 10;
            } else {
                a[5] = 11;
            }
        } else {
            a[5]++;
        }
        break;
    case 1:
        if (D_800BFA3A == 2) {
            f_PlaySoundEffect(0x1A, 0x1B, 0);
            D_800BF860 = 0;
            f_SetActorPartModel(*(u8 **)(a + 0xC0), 0xC, 0x2C);
            a[5]++;
        }
        break;
    case 2:
        p = g_SceneState;
        if (*(s32 *)(p + 0x58) != 0) {
            *(s32 *)(a + 0x10) = *(s32 *)(p + 0x58);
            *(s32 *)(p + 0x58) = 0;
            a[5]++;
        }
        break;
    case 3:
        *(s16 *)(*(u8 **)(a + 0xC4) + 8) = (0xA00 - (*(u16 *)(*(u8 **)(*(u8 **)(a + 0x10) + 0x38) + 2) << 9)) & 0xFFF;
        if (D_800BFA3A == 10) {
            *(s16 *)(*(u8 **)(a + 0xC4) + 8) = 0;
            a[5] = 10;
        } else if (!(g_FrameCounter_u16 & 7)) {
            f_PlaySoundEffect(0x1A, 0xE, -0x1E);
        }
        break;
    case 10:
        if (g_GameState.pad1[0x6D] == 0xFF) {
            f_SetActorPartModel(*(u8 **)(a + 0xC0), 0xC, 0x2F);
            a[5]++;
        }
        break;
    }
}

extern u8 D_800BFA46;
extern u8 *D_800BF860_u8Ptr;
static inline s32 Chk_cea4(u8 *a, s32 off, s32 i, s32 id)
{
    if ((D_800BFA46 >> i) & 1) {
        f_SetActorPartModel(PTR_AT(a, off), 0xC, id);
        return 1;
    }
    return 0;
}
void func_8011CEA4(u8 *a) {
    s32 n;
    u8 *q;
    u8 *p;
    u8 *g;

    f_TestAndQueueActorForRenderWithXYZOffset(a, 0x15E, 0x3C, 0x14);
    switch (a[5]) {
    case 0:
        g = (u8 *)&g_GameState;
        if (g[0x1D6] & 0x10) {
            break;
        }
        if (*(volatile u8 *)(g + 0x1D6) & 1) {
            f_SetActorPartModel(PTR_AT(a, 0xD0), 0xC, 0x34);
            n = 1;
        } else {
            n = 0;
        }
        n += Chk_cea4(a, 0xCC, 1, 0x33);
        n += Chk_cea4(a, 0xC8, 2, 0x32);
        n += Chk_cea4(a, 0xC4, 3, 0x31);
        g_GameState.pad1[0x1D5] |= 0x10;
        if (n == 4) {
            D_800BF860_u8Ptr = 0;
            a[5]++;
        }
        break;
    case 1:
        q = g_SceneState;
        if (S32_AT(q, 0x58) != 0) {
            S32_AT(a, 0x10) = S32_AT(q, 0x58);
            S32_AT(q, 0x58) = 0;
            S16_AT(a, 0x60) = 0;
            a[5]++;
        }
        break;
    case 2:
        p = PTR_AT(a, 0x10);
        S16_AT(PTR_AT(a, 0xD8), 8) = (0xA00 - (U16_AT(PTR_AT(p, 0x38), 2) << 9)) & 0xFFF;
        S16_AT(PTR_AT(a, 0xD4), 8) = S16_AT(PTR_AT(a, 0xD8), 8) >> 1;
        if (D_800BFA46 & 0x20) {
            S16_AT(PTR_AT(a, 0xD8), 8) = 0;
            a[5] = 10;
            break;
        }
        if (S16_AT(a, 0x60) == 0 && U16_AT(PTR_AT(p, 0x38), 2) >= 2) {
            S16_AT(a, 0x60) = 1;
        }
        if (!(g_FrameCounter_u16 & 7) && S16_AT(a, 0x60) != 0) {
            f_PlaySoundEffect(0x1A, 0xE, -0x1E);
        }
        break;
    }
}

#define PT_e2d4(a, i) (*(u8 **)((a) + 0xC0 + (i) * 4))
extern u8 D_80145324[][2];
extern s16 *D_8014531C[];
void func_8011D144(u8 *a)
{
    s16 *d;
    s32 i;
    u8 *g;

    switch (a[4]) {
    case 0:
        a[8] = D_80145324[a[3]][0];
        if (g_FreeModelPartCount < a[8]) {
            a[4] = 3;
            break;
        }
        a[9] = a[8];
        a[4]++;
        a[0xD] = 0;
        a[0xB] = 0;
        d = D_8014531C[a[3]];
        for (i = 0; i < a[8]; i++) {
            PT_e2d4(a, i) = f_AllocateActorModelPart();
            S16_AT(PT_e2d4(a, i), 6) = *d++;
            S16_AT(PT_e2d4(a, i), 0) = *d++;
            S16_AT(PT_e2d4(a, i), 2) = *d++;
            S16_AT(PT_e2d4(a, i), 4) = *d++;
            S16_AT(PT_e2d4(a, i), 8) = 0;
            S16_AT(PT_e2d4(a, i), 0xA) = 0;
            S16_AT(PT_e2d4(a, i), 0xC) = 0;
            f_SetActorPartModel(PT_e2d4(a, i), 0xC, *d++);
        }
        if (a[3] == 1) {
            g = (u8 *)&g_GameState;
            if (g[0x6E] == 0xFF) {
                g[0x1D6] = (g[0x1D6] | 8) & 0xEF;
            }
        }
        a[0xD] |= 4;
        if (a[3] == 0) {
            PT_e2d4(a, 0)[0x3F] = 0x28;
        } else {
            PT_e2d4(a, 0)[0x3F] = 0x50;
        }
        break;
    case 1:
        switch (a[3]) {
        case 0:
            func_8011CD00(a);
            break;
        case 1:
            func_8011CEA4(a);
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

extern void f_SetActorPartModel();
s32 func_8011D3A0(u8 *a, s32 i)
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

s32 func_8011D458(u8 *a)
{
    u8 *p = g_Tomba;
    u8 *e;
    u8 *e0;
    u8 *e2;
    u8 *e4;

    switch (a[6]) {
    case 0:
        if (a[0x29] != 0 && p[0x17B] == 0) {
            if (p[0x29] != 0) {
                a[6]++;
                f_BeginInteriorEntryTransition(a);
                if (g_ScriptedInteractionMode == 0) {
                    g_ScriptedInteractionMode = 2;
                }
            } else if (p[0x181] != 0) {
                a[0] = 2;
                a[6]++;
                if (a[0xBF] != 0) {
                    f_PlaySoundEffect(0x17, 0, 0xF);
                }
                f_ResetTombaControlState(p);
                e0 = g_SceneState;
                e0[0x10] = 1;
                e0[0xF] = a[3];
                if (g_ScriptedInteractionMode == 0) {
                    g_ScriptedInteractionMode = 2;
                }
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
        e2 = g_SceneState;
        if (e2[0x10] == 2 && e2[7] == 0) {
            a[0] = 1;
            a[6]++;
            a[0x5F] = 1 - a[0x5F];
            S16_AT(a, 0x84) += 0x320;
            S16_AT(a, 0x86) += 0x320;
        }
        break;
    case 3:
        if (a[0x29] != 0 && p[0x17B] == 0) {
            if (p[0x29] != 0) {
                if (g_InteriorTransitionGate == 0) {
                    a[6]++;
                    f_BeginInteriorExitTransition(a);
                    if (g_ScriptedInteractionMode == 0) {
                        g_ScriptedInteractionMode = 2;
                    }
                }
            } else if (p[0x181] != 0) {
                e = g_SceneState;
                if (e[7] == 0) {
                    a[0] = 2;
                    a[6]++;
                    if (a[0xBF] != 0) {
                        f_PlaySoundEffect(0x17, 0, 0xF);
                    }
                    f_ResetTombaControlState(p);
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
            a[6]++;
            e4[0x10] = 0;
        }
        break;
    case 5:
        if (f_CloseInteriorEntranceDoor(a) != 0) {
            a[0] = 1;
            a[6] = 0;
            a[0x5F] = 1 - a[0x5F];
            S16_AT(a, 0x84) -= 0x320;
            S16_AT(a, 0x86) -= 0x320;
            return 1;
        }
        break;
    }
    return 0;
}

/* Runs the mode-2 Water Temple interior transition that coordinates proximity, input readiness, letterboxing,
 * interior entry/exit state, the area-0 spawn mask, facing reversal, and contact-bound expansion. Returns
 * true after Tomba leaves the entrance region and the state resets. */
s32 f_RunWaterTempleMaskedInteriorTransition(u8 *a)
{
    u8 *p = g_Tomba;
    u8 *g;
    u8 *q;
    u8 *c;

    switch (a[6]) {
    case 0:
        if (p[0x2A] != a[0x2A]) {
            goto common;
        }
        if (p[0x181] == 0) {
            return 0;
        }
        if (p[0x61] != 0) {
            return 0;
        }
        {
            s32 one;
            u8 *h;
            u8 *sp;
            s32 m;

            a[0] = 2;
            a[6]++;
            f_ResetTombaControlState(p);
            h = g_SceneState;
            sp = &g_ScriptedInteractionMode;
            one = 1;
            m = a[0x5F];
            h[0x10] = one;
            h[0x17] = (one - m) * 16;
            h[0xF] = a[3];
            if (*sp == 0) {
                *sp = 2;
            }
            *(s32 *)(h + 0x48) = one;
            *(s16 *)(a + 0x68) = one;
        }
        break;
    case 1:
        if (*(s16 *)(a + 0x68) != 0) {
            if (*(volatile u8 *)&g_InsideWeaponlessInterior == 0) {
                return 0;
            }
            a[6]++;
        } else {
            if (g_InsideWeaponlessInterior == 0) {
                return 0;
            }
            a[6]++;
        }
        break;
    case 2:
        g = g_SceneState;
        if (g[0x10] != 2 || g[7] != 0) {
            return 0;
        }
        a[0] = 1;
        a[6]++;
        *(s16 *)(a + 0x68) = 0;
        a[0x5F] = 1 - a[0x5F];
        *(s16 *)(a + 0x84) += 0x320;
        *(s16 *)(a + 0x86) += 0x320;
        break;
    case 3:
        if (a[0x29] == 0 || p[0x17B] != 0) {
            goto common;
        }
        if (p[0x181] != 0) {
            q = g_SceneState;
            if (q[7] != 0) {
                return 0;
            }
            a[0] = 2;
            a[6]++;
            f_ResetTombaControlState(p);
            q[0x10] = 3;
            if (g_ScriptedInteractionMode == 0) {
                g_ScriptedInteractionMode = 2;
            }
            *(s32 *)(q + 0x48) = 1;
            *(s16 *)(a + 0x68) = 1;
        }
        break;
    common:
        c = g_SceneState;
        if (*(s32 *)(c + 0x48) == 0) {
            return 0;
        }
        a[6]++;
        *(s32 *)(c + 0x48) = 0;
        break;
    case 4:
        g = g_SceneState;
        if (g[0x10] == 4) {
            if (g[7] != 0) {
                return 0;
            }
            a[6]++;
            g[0x10] = 0;
        } else {
            if (g[0x10] != 0) {
                return 0;
            }
            a[6]++;
        }
        break;
    case 5:
        a[0] = 1;
        a[6]++;
        *(s16 *)(a + 0x68) = 0;
        a[0x5F] = 1 - a[0x5F];
        *(s16 *)(a + 0x84) -= 0x320;
        *(s16 *)(a + 0x86) -= 0x320;
        break;
    case 6:
        if (p[0x2A] != a[0x2A]) {
            a[6] = 0;
            return 1;
        }
        break;
    }
    return 0;
}

/* Runs the animated mode-2 interior door variant. It begins entry or exit transitions, opens and closes the
 * door model, mirrors its yaw after side changes, coordinates the area-0 spawn mask, and returns true after
 * the full cycle resets. */
s32 f_RunWaterTempleAnimatedInteriorDoorTransition(u8 *a)
{
    u8 *p = g_Tomba;
    u8 *g;
    u8 *q;
    u8 *c;

    switch (a[6]) {
    case 0:
        if (p[0x2A] != a[0x2A]) {
            goto common;
        }
        if (p[5] != 0) {
            return 0;
        }
        {
            s32 one;
            u8 *h;
            s32 m;

            a[6]++;
            g_ScriptedInteractionMode = 2;
            h = g_SceneState;
            one = 1;
            m = a[0x5F];
            h[0x10] = 5;
            h[0x17] = (one - m) * 16;
            h[0xF] = a[3];
            f_BeginInteriorEntryTransition(a);
            *(s32 *)(h + 0x48) = one;
            a[0x29] = *(s16 *)(a + 0x68) = one;
        }
        break;
    case 1:
        if (*(s16 *)(a + 0x68) != 0) {
            if (f_OpenInteriorEntranceDoor(a) != 0 && g_InsideWeaponlessInterior != 0) {
                a[6]++;
                f_ApplyInteriorEntranceDoorMirroredYaw(a);
            }
        } else if (g_InsideWeaponlessInterior != 0) {
            *(s16 *)(a + 0x50) = 0x400;
            a[6]++;
            f_ApplyInteriorEntranceDoorMirroredYaw(a);
        }
        break;
    case 2:
        g = g_SceneState;
        if (g[0x10] != 2 || g[7] != 0) {
            return 0;
        }
        a[0] = 1;
        a[6]++;
        *(s16 *)(a + 0x68) = 0;
        a[0x5F] = 1 - a[0x5F];
        *(s16 *)(a + 0x84) += 0x320;
        *(s16 *)(a + 0x86) += 0x320;
        break;
    case 3:
        if (a[0x29] == 0 || p[0x17B] != 0) {
            goto common;
        }
        if (p[0x29] != 0) {
            q = g_SceneState;
            if (q[7] != 0) {
                return 0;
            }
            a[6]++;
            f_BeginInteriorExitTransition(a);
            if (g_ScriptedInteractionMode == 0) {
                g_ScriptedInteractionMode = 2;
            }
            *(s32 *)(q + 0x48) = 1;
            *(s16 *)(a + 0x68) = 1;
        }
        break;
    common:
        c = g_SceneState;
        if (*(s32 *)(c + 0x48) == 0) {
            return 0;
        }
        a[6]++;
        *(s32 *)(c + 0x48) = 0;
        break;
    case 4:
        g = g_SceneState;
        if (g[0x10] == 4) {
            if (g[7] != 0) {
                return 0;
            }
            a[6]++;
            g[0x10] = 0;
        } else {
            if (g[0x10] != 0) {
                return 0;
            }
            a[6]++;
        }
        break;
    case 5:
        if (*(s16 *)(a + 0x68) != 0) {
            if (f_CloseInteriorEntranceDoor(a) != 0) {
                a[0] = 1;
                a[6]++;
                *(s16 *)(a + 0x68) = 0;
                a[0x5F] = 1 - a[0x5F];
                *(s16 *)(a + 0x84) -= 0x320;
                *(s16 *)(a + 0x86) -= 0x320;
            }
            break;
        }
        a[0xBF] = 0;
        while (f_CloseInteriorEntranceDoor(a) == 0) {
        }
        a[0xBF] = 1;
        a[0] = 1;
        a[6] = 0;
        a[0x5F] = 1 - a[0x5F];
        *(s16 *)(a + 0x84) -= 0x320;
        *(s16 *)(a + 0x86) -= 0x320;
        return 1;
    case 6:
        if (p[0x2A] != a[0x2A]) {
            a[6] = 0;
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
void f_RunWaterTempleCryingDoorTransition(u8 *a) {
    u8 *e = g_Tomba;
    switch (a[5]) {
    case 0:
        if (e[0x2A] != a[0x2A]) break;
        if (e[5] != 0) break;
        a[5]++;
        g_ScriptedInteractionMode = 2;
        f_StartEvent(0x57);
        break;
    case 1:
        if (e[0x17B] != 0) break;
        if (e[0x174] & 2) {
            a[5] = 2;
            e[5] = 0x39;
            e[6] = 2;
        } else if (e[0x174] & 1) {
            a[5] = 5;
            e[5] = 0x38;
            e[6] = 2;
        } else {
            a[5] = 6;
        }
        break;
    case 3:
        a[0x29] = 1;
        a[5]++;
        g_TransitionDirection_u8 = (1 - a[0x5F]) << 4;
        f_QueueResourceMessage(0x50, 0x41);
        f_PlaySoundEffect(0x91, 0, 0);
    case 4:
        if (f_UpdateInteriorEntranceDoorTransition(a) != 0) {
            a[5] = 7;
        }
        break;
    case 2:
    case 5:
        if (g_TombaCutsceneControl == 0) break;
        a[5]++;
        break;
    case 6:
        if (g_TimeStopped == 0) {
            f_QueueResourceMessage(0x51, 0x41);
            f_PlaySoundEffect(0x19, 0, 0);
        }
        a[5]++;
        e[4] = 4;
        e[5] = 0x24;
        e[6] = 0;
        {
        u8 t = a[0x5F];
        g_ScriptedInteractionMode = 0;
        g_TransitionDirection_u8 = t << 4;
        }
        break;
    case 7:
        if (e[0x2A] != a[0x2A]) {
            a[5] = 0;
        }
        break;
    }
}

/* Runs the compact interior entry/exit state machine dispatched by Water Temple entrance mode 6, coordinating
 * control reset, transition direction, letterboxing, facing reversal, and contact-bound expansion. */
void f_RunWaterTempleMode6InteriorTransition(u8 *a)
{
    u8 *p = g_Tomba;
    u8 *g;

    switch (a[6]) {
    case 0:
        if (p[0x2A] == a[0x2A] && p[0x181] != 0 && p[0x61] == 0) {
            u8 *h;
            u8 *sp;
            s32 one;
            s32 m;

            a[0] = 2;
            a[6]++;
            f_ResetTombaControlState(p);
            h = g_SceneState;
            sp = &g_ScriptedInteractionMode;
            one = 1;
            m = a[0x5F];
            h[0x10] = one;
            h[0x17] = (one - m) * 16;
            h[0xF] = a[3];
            if (*sp == 0) {
                *sp = 2;
            }
        }
        break;
    case 1:
        if (g_InsideWeaponlessInterior != 0) {
            a[6]++;
        }
        break;
    case 2:
        g = g_SceneState;
        if (g[0x10] == 2 && g[7] == 0) {
            a[0] = 1;
            a[6]++;
            a[0x5F] = 1 - a[0x5F];
            *(s16 *)(a + 0x84) += 0x320;
            *(s16 *)(a + 0x86) += 0x320;
        }
        break;
    case 3:
        if (a[0x29] != 0 && p[0x17B] == 0 && p[0x181] != 0) {
            u8 *h = g_SceneState;
            if (h[7] == 0) {
                a[0] = 2;
                a[6]++;
                f_ResetTombaControlState(p);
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
            a[6]++;
            g[0x10] = 0;
        }
        break;
    case 5:
        a[0] = 1;
        a[6]++;
        a[0x5F] = 1 - a[0x5F];
        *(s16 *)(a + 0x84) -= 0x320;
        *(s16 *)(a + 0x86) -= 0x320;
        break;
    case 6:
        if (p[0x2A] != a[0x2A]) {
            a[6] = 0;
        }
        break;
    }
}

typedef struct { s16 pad0, a, pad1, b, pad2, c; } V175;
extern s8 g_TransitionDirection;
/* Runs entrance mode 8. On contact it starts letterboxing, emits three dust effects around Tomba, records
 * transition direction, and advances the shared interior-door transition until Tomba leaves the trigger
 * region. */
void f_RunWaterTempleDustEntranceTransition(u8 *a) {
    V175 v;
    u8 *e = g_Tomba;
    u8 *g = g_SceneState;
    if (g[0xE] != 0 && g[0xF] == a[3]) {
        U16_AT(a, 0x36) = U16_AT(a, 0x8C) - 0x48;
    } else {
        U16_AT(a, 0x36) = U16_AT(a, 0x8C);
    }
    switch (a[5]) {
    case 0:
        if (e[0x2A] != a[0x2A]) break;
        if (e[5] != 0) break;
        a[5] = 1;
        g_ScriptedInteractionMode = 2;
        v.a = U16_AT(e, 0x2E);
        if (e[0x174] & 4) {
            v.b = U16_AT(e, 0x32) - 0x50;
        } else {
            v.b = U16_AT(e, 0x32) - 0x8C;
        }
        v.c = U16_AT(e, 0x36);
        f_SpawnTransientEffectAtFixedPosition(8, &v, -0x1E);
        v.b = U16_AT(e, 0x32);
        v.a = U16_AT(e, 0x2E) - 0x3C;
        f_SpawnTransientEffectAtFixedPosition(8, &v, -0x1E);
        v.a = U16_AT(e, 0x2E) + 0x3C;
        f_SpawnTransientEffectAtFixedPosition(8, &v, -0x1E);
        break;
    case 1:
        a[5] = 2;
        a[0x29] = 1;
        g_TransitionDirection = (1 - a[0x5F]) << 4;
    case 2:
        if (f_UpdateInteriorEntranceDoorTransition(a) != 0) {
            a[5]++;
        }
        break;
    case 3:
        if (e[0x2A] != a[0x2A]) {
            a[5] = 0;
        }
        break;
    }
}

extern u8 g_Tomba_facing;
static inline s32 DoorReject_e608(u8 *a)
{
    switch (a[6]) {
    case 0:
        a[6]++;
        g_ScriptedInteractionMode = 0;
        f_QueueResourceMessage(0x2B, 0x41);
        f_PlaySoundEffect(0x19, 0, 0xF);
        break;
    case 1:
        if (a[0x29] == 0 && (g_Tomba_facing & 1) == a[0x5F]) {
            a[6] = 0;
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
    u8 *t = g_Tomba;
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
        if (a[0x29] != 0 && t[0x29] != 0 && t[0x17B] == 0) {
            if (!(g_PurifiedAreas & 2)) {
                a[5]++;
            } else {
                q = (s8 *)g_SceneState;
                if (q[5] == 0 && ((u8 *)q)[0x31] == 0) {
                    a[5] = 5;
                    g_ScriptedInteractionMode = 2;
                    f_ResetTombaControlState(t);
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
    u8 *t = g_Tomba;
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
            S16_AT(t, 0x2E) = 0x4340;
            S16_AT(t, 0x32) = -0x230C;
            S16_AT(t, 0x36) = 0x1100;
            t[0x2A] = 0xF;
            f_SetTombaAnimationIfChanged(t, 0xC4, 8);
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
            f_SetCameraFocusPosition(t + 0x2C);
        }
        break;
    case 5:
        if (--S16_AT(a, 0x42) == -1) {
            a[5]++;
            f_RestorePreviousCameraMode();
            f_SetTombaAnimationIfChanged(t, 2, 4);
        }
        break;
    case 6:
        if (c[0x66] != 3) break;
        a[5]++;
        g_ScriptedButtonsHeld = 0;
        t[5] = 0;
        t[6] = 0;
        t[7] = 0;
        break;
    case 7:
        g_ScriptedButtonsHeld = 0x80;
        break;
    }
}

extern void f_ResetTombaControlState(e);
/* Runs entrance mode 12 as a guarded one-shot warp trigger. After transition readiness and contact checks, it
 * disables control, enables letterboxing, and starts warp destination 0x1300. */
void f_RunWaterTempleMode12WarpTrigger(u8 *a) {
    u8 *e = g_Tomba;
    u8 *g;

    switch (a[5]) {
    case 0:
        a[5] = 1;
        a[0] = 2;
    case 1:
        if (g_InteriorTransitionGate == 0) {
            a[0] = 1;
            a[5]++;
        }
        break;
    case 2:
        if (a[0x29] != 0 && e[0x29] != 0 && e[0x17B] == 0) {
            g = g_SceneState;
            if (*(s8 *)(g + 5) == 0 && g[0x31] == 0) {
                a[5] = 3;
                if (g_ScriptedInteractionMode == 0) {
                    g_ScriptedInteractionMode = 2;
                }
                f_ResetTombaControlState(e);
                a[0] = 2;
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
void f_SpawnWaterTempleRaftDebrisEffects(u8 *a, s32 mode) {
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
    ang2 = S16_AT(a, 0x56) + 0x400;
    for (; j < 4; j++) {
        for (i = 0; i < 2; i++) {
            r = (rand() & 0x3F) + 0xC8;
            if (i != 0) {
                r = -r;
            }
            dx = (rcos(S16_AT(a, 0x56)) * r) >> 12;
            dz = (-rsin(S16_AT(a, 0x56)) * r) >> 12;
            h = rand() & 0x1FF;
            v[1] = U16_AT(a, 0x2E) + dx;
            v[5] = U16_AT(a, 0x36) + dz;
            if (mode == 0) {
                v[3] = U16_AT(a, 0x32) - h;
            } else {
                t = (rcos(ang2) * h) >> 12;
                {
                    s32 u = (-rsin(ang2) * h) >> 12;
                    v[1] -= t;
                    v[5] -= u;
                }
                v[3] = U16_AT(a, 0x32) - (h >> 4);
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
void f_RunWaterTempleRaftTravelWarp(u8 *a) {
    u8 *e = g_Tomba;
    u8 *g;

    switch (a[5]) {
    case 0:
        a[5] = 1;
        a[0] = 2;
    case 1:
        if (g_InteriorTransitionGate == 0) {
            a[0] = 1;
            a[5]++;
        }
        break;
    case 2:
        if (a[0x29] != 0 && e[0x29] != 0 && e[0x17B] == 0) {
            g = g_SceneState;
            if (*(s8 *)(g + 5) == 0 && g[0x31] == 0) {
                a[5] = 3;
                f_ResetTombaControlState(e);
                g_ScriptedInteractionMode = 2;
                a[0] = 2;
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
void func_80122544();
/* Table-driven lifecycle for Water Temple entrances, interior doors, transition triggers, and special gate
 * variants, including the Giant Fish and Round Cog progression branches. */
void f_UpdateWaterTempleEntranceAndDoorActor(u8 *a) {
    u8 k;

    switch (a[4]) {
    case 0:
        if (a[3] == 2) {
            S16_AT(a, 0x66) = 0;
        } else if (a[3] == 0x66) {
            a[3] = 2;
            S16_AT(a, 0x66) = 0x63;
        }
        if (f_InitializeSinglePartActorModel(a, 0xC, D_80145328[a[3]]) != 0) {
            break;
        }
        a[4]++;
        a[0x28] |= 0x80;
        k = D_80145338[a[3]];
        if (k != 0) {
            a[0x2A] = k;
            if (D_80145348[a[3]].x != 0) {
                S16_AT(a, 0x60) = (u16)D_80145348[a[3]].x - U16_AT(a, 0x2E);
            } else {
                S16_AT(a, 0x60) = D_80145348[a[3]].x;
            }
            if (D_80145348[a[3]].z != 0) {
                S16_AT(a, 0x64) = (u16)D_80145348[a[3]].z - U16_AT(a, 0x36);
            } else {
                S16_AT(a, 0x64) = D_80145348[a[3]].z;
            }
            S16_AT(a, 0x62) = D_80145348[a[3]].y;
            a[0x5F] = D_80145348[a[3]].b6;
            S16_AT(a, 0x82) = D_80145348[a[3]].w;
            S16_AT(a, 0x80) = S16_AT(a, 0x82) / 2;
            {
                u16 hh = D_80145348[a[3]].h;
                a[0] = 1;
                S16_AT(a, 0x86) = hh;
            }
            S16_AT(a, 0x84) = S16_AT(a, 0x86) / 2;
        }
        S16_AT(a, 0x50) = 0;
        a[0xBF] = 1;
        S16_AT(a, 0x5A) = U16_AT(a, 0x56);
        switch (a[3]) {
        case 0:
        case 1:
            a[0x46] = 1;
            S16_AT(a, 0x88) = U16_AT(a, 0x2E);
            S16_AT(a, 0x8C) = U16_AT(a, 0x36);
            break;
        case 2:
            a[0x46] = 1;
            S16_AT(a, 0x68) = 0;
            if (S16_AT(a, 0x66) == 0x63) {
                S16_AT(a, 0x62) = -0xC0;
                a[0x2A] = 9;
                S16_AT(a, 0x60) = 0x2C77 - U16_AT(a, 0x2E);
                a[0x5F] = 0;
                S16_AT(a, 0x64) = 0x166D - U16_AT(a, 0x36);
                f_SetActorPartModel(PTR_AT(a, 0xC0), 0xC, 0x19);
            } else if (D_800BFA3A >= 5) {
                S32_AT(PTR_AT(a, 0xC0), 0x40) = 0;
                a[0xBF] = 0;
                a[5] = 3;
            }
            break;
        case 3:
        case 4:
            a[0x46] = 1;
            break;
        case 5:
            a[0x46] = 0;
            if (g_TimeStopped != 0) {
                f_SetActorPartModel(PTR_AT(a, 0xC0), 0xC, 0x71);
            }
            break;
        case 6:
            a[0x46] = 1;
            a[0xBF] = 0;
        case 12:
            a[8] = 0;
            break;
        case 7:
            a[0x46] = 1;
            a[0xBF] = 0;
            a[8] = 0;
            {
                u8 *g = g_SceneState;
                if (g[0xE] != 0 && g[0xF] == a[3]) {
                    a[4] = 1;
                    a[5] = 0;
                    a[6] = 2;
                    f_ApplyInteriorEntranceDoorMirroredYaw(a);
                }
            }
            S16_AT(a, 0x88) = U16_AT(a, 0x2E);
            S16_AT(a, 0x8C) = U16_AT(a, 0x36);
            break;
        case 8:
            a[0x46] = 1;
            a[0xBF] = 0;
            a[8] = 0;
            {
                u8 *g = g_SceneState;
                if (g[0xE] != 0 && g[0xF] == a[3]) {
                    a[4] = 1;
                    a[5] = 2;
                    a[6] = 2;
                    f_ApplyInteriorEntranceDoorMirroredYaw(a);
                }
            }
            S16_AT(a, 0x8C) = U16_AT(a, 0x36);
            break;
        case 9:
            a[0x46] = 1;
            a[0xBF] = 0;
            a[8] = 0;
            if (g_EventWakeUpTheGiantFish != 0xFF) {
                a[0] = 2;
                a[0x5E] = 0;
            } else {
                a[0x5E] = 1;
                {
                    u8 *g = g_SceneState;
                    if (g[0xE] != 0 && g[0xF] == a[3]) {
                        a[4] = 1;
                        a[5] = 0;
                        a[6] = 2;
                        f_ApplyInteriorEntranceDoorMirroredYaw(a);
                        }
                    }
            }
            break;
        case 10:
            a[0x46] = 1;
            a[0xBF] = 1;
            if (g_TimeStopped != 0) {
                f_SetActorPartModel(PTR_AT(a, 0xC0), 0xC, 0x70);
            }
            break;
        case 11:
            if (g_FreeModelPartCount < 2) {
                a[4] = 3;
                break;
            }
            f_InitializeSinglePartActorModel(a, 0xC, 0x3C);
            f_AppendWaterTempleActorModelPart(a, D_801453F8, 4, 0xC, 0x3D);
            S16_AT(a, 0x54) = 0;
            S16_AT(a, 0x56) = 0;
            S16_AT(a, 0x58) = 0;
            if (D_800BFA32 & 0x80) {
                a[5] = 0x63;
                a[0] = 2;
                U16_AT(PTR_AT(a, 0xC0), 0) -= 0x276;
                U16_AT(PTR_AT(a, 0xC4), 0) += 0x276;
            }
            a[0xD] |= 4;
            PTR_AT(a, 0xC0)[0x3F] = 0x28;
            PTR_AT(a, 0xC4)[0x3F] = 0x28;
            {
                u8 *o = f_AllocateActor(PTR_AT(a, 0xC0), 1, 4, 0x4F);
                if (o != NULL) {
                    *(void **)(o + 0x1C) = func_80122544;
                    o[3] = 2;
                }
            }
            break;
        case 13:
            if (D_800BFA44 & 0x80) {
                a[0x5E] = 1;
                a[2] = 0x1F;
                a[8] = 0;
            } else {
                a[0x5E] = 0;
                a[2] = 0x1F;
            }
            a[0xD] |= 4;
            PTR_AT(a, 0xC0)[0x3F] = 0x10;
            S16_AT(a, 0x56) = 0x127;
            S16_AT(a, 0x80) = 0x30;
            S16_AT(a, 0x82) = 0x60;
            S16_AT(a, 0x84) = 0x240;
            S16_AT(a, 0x86) = 0x240;
            break;
        }
        break;
    case 1:
        {
            u8 *g = g_SceneState;
            if (g[0xE] != 0) {
                if (g[0xF] == a[3]) {
                    f_QueueClass4ActorForRender(a);
                }
            } else {
                f_TestAndQueueActorForRender(a);
            }
        }
        switch (a[3]) {
        case 0:
            {
                u8 *g = g_SceneState;
                if (g[0xE] != 0 && g[0xF] == a[3]) {
                    S16_AT(a, 0x2E) = U16_AT(a, 0x88) + 0x163;
                    S16_AT(a, 0x36) = U16_AT(a, 0x8C) + 0xB2;
                } else {
                    S16_AT(a, 0x2E) = U16_AT(a, 0x88);
                    S16_AT(a, 0x36) = U16_AT(a, 0x8C);
                }
            }
            f_UpdateInteriorEntranceDoorTransition(a);
            break;
        case 1:
            {
                u8 *g = g_SceneState;
                if (g[0xE] != 0 && g[0xF] == a[3]) {
                    S16_AT(a, 0x2E) = U16_AT(a, 0x88) - 0x54;
                    S16_AT(a, 0x36) = U16_AT(a, 0x8C) + 0xAB;
                } else {
                    S16_AT(a, 0x2E) = U16_AT(a, 0x88);
                    S16_AT(a, 0x36) = U16_AT(a, 0x8C);
                }
            }
            f_UpdateInteriorEntranceDoorTransition(a);
            f_UpdateEntranceContactIndicator(a, 0x7D);
            break;
        case 2:
            if (S16_AT(a, 0x66) == 0) {
                f_RunRoundCogBarrierBreakEffect(a);
                f_RunWaterTempleMaskedInteriorTransition(a);
            } else {
                f_RunWaterTempleAnimatedInteriorDoorTransition(a);
            }
            f_UpdateEntranceContactIndicator(a, 0x7E);
            break;
        case 3:
            {
                u8 *t = g_Tomba;
                switch (a[5]) {
                case 0:
                    if (t[0x2A] == a[0x2A] && t[5] == 0) {
                        a[5] = 1;
                        g_ScriptedInteractionMode = 2;
                    }
                    break;
                case 1:
                    a[5] = 2;
                    g_TransitionDirection_u8 = (1 - a[0x5F]) << 4;
                    a[0x29] = 1;
                case 2:
                    if (f_UpdateInteriorEntranceDoorTransition(a) != 0) {
                        a[5]++;
                    }
                    break;
                case 3:
                    if (t[0x2A] != a[0x2A]) {
                        a[5] = 0;
                    }
                    break;
                }
            }
            break;
        case 4:
            f_RunWaterTempleCryingDoorTransition(a);
            break;
        case 5:
            if (g_Tomba_statusFlags & 4) {
                f_UpdateInteriorEntranceDoorTransition(a);
            }
            f_UpdateEntranceContactIndicator(a, 0x67);
            break;
        case 6:
            f_RunWaterTempleMode6InteriorTransition(a);
            break;
        case 7:
            {
                u8 *g = g_SceneState;
                s32 z;
                if (g[0xE] != 0 && g[0xF] == a[3]) {
                    z = U16_AT(a, 0x8C) + 0x100;
                } else {
                    z = U16_AT(a, 0x8C);
                }
                S16_AT(a, 0x36) = z;
            }
            if (g_Tomba_statusFlags & 4) {
                f_UpdateInteriorEntranceDoorTransition(a);
            }
            f_UpdateEntranceContactIndicator(a, 0x84);
            break;
        case 8:
            f_RunWaterTempleDustEntranceTransition(a);
            break;
        case 9:
            switch (a[0x5E]) {
            case 0:
                {
                    u8 *gs = (u8 *)&g_GameState;
                    if (gs[0x72] == 0xFF && gs[3] == 0) {
                        a[0] = 1;
                        a[0x5E] = 1;
                    }
                }
                break;
            case 1:
                {
                    u8 *g = g_SceneState;
                    if (g[0xE] != 0 && g[0xF] == a[3]) {
                        S16_AT(a, 0x2E) = 0x3312;
                        S16_AT(a, 0x36) = 0x1CA4;
                    } else {
                        S16_AT(a, 0x2E) = 0x31E0;
                        S16_AT(a, 0x36) = 0x1A36;
                    }
                }
                f_UpdateInteriorEntranceDoorTransition(a);
                f_UpdateEntranceContactIndicator(a, 0x82);
                break;
            }
            break;
        case 10:
            f_RunWaterTemplePurificationWarpDoor(a);
            break;
        case 11:
            if (a[1] == 0 && (g_TombaZone_s8Array == 6 || g_TombaZone_s8Array == 0xC)) {
                a[1] = 1;
                f_QueueClass4ActorForRender(a);
            }
            f_RunPigNosePanelTowerOpeningSequence(a);
            break;
        case 12:
            f_RunWaterTempleMode12WarpTrigger(a);
            break;
        case 13:
            switch (a[0x5E]) {
            case 0:
                f_RunWaterTempleRaftDeploymentSequence(a);
                break;
            case 1:
                f_RunWaterTempleRaftTravelWarp(a);
                break;
            }
            a[1] = 1;
            f_QueueClass4ActorForRender(a);
            break;
        }
        if (a[1] != 0) {
            f_UpdateActorUnscaledModelTransforms(a);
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

void func_8011FC88(u8 *p)
{
    u8 *s = g_SceneState;
    s16 x, z;

    if (s[0xE] && s[0xF] == p[3]) {
        x = *(s16 *)(p + 0x88) + 0x163;
        z = *(s16 *)(p + 0x8C) + 0xB2;
    } else {
        x = *(s16 *)(p + 0x88);
        z = *(s16 *)(p + 0x8C);
    }
    *(s16 *)(p + 0x2E) = x;
    *(s16 *)(p + 0x36) = z;
    f_UpdateInteriorEntranceDoorTransition(p);
}

void func_8011FCF4(u8 *a)
{
    u8 *g = g_SceneState;

    if (g[0xE] != 0 && g[0xF] == a[3]) {
        *(s16 *)(a + 0x2E) = *(s16 *)(a + 0x88) - 0x54;
        *(s16 *)(a + 0x36) = *(s16 *)(a + 0x8C) + 0xAB;
    } else {
        *(s16 *)(a + 0x2E) = *(s16 *)(a + 0x88);
        *(s16 *)(a + 0x36) = *(s16 *)(a + 0x8C);
    }
    f_UpdateInteriorEntranceDoorTransition(a);
    f_UpdateEntranceContactIndicator(a, 0x7D);
}

void func_8011FD74(void *arg0) {
    if (S16_AT(arg0, 0x66) == 0) {
        ((void (*)())f_RunRoundCogBarrierBreakEffect)();
        f_RunWaterTempleMaskedInteriorTransition(arg0);
    } else {
        f_RunWaterTempleAnimatedInteriorDoorTransition(arg0);
    }
    f_UpdateEntranceContactIndicator(arg0, 0x7E);
}

void func_8011FDD0(u8 *a) {
    u8 *e = g_Tomba;
    s32 k = a[5];

    switch (k) {
    case 0:
        if (e[0x2A] == a[0x2A] && e[5] == 0) {
            a[5] = 1;
            g_ScriptedInteractionMode = 2;
        }
        break;
    case 1:
        a[5] = 2;
        g_TransitionDirection = (k - a[0x5F]) * 16;
        a[0x29] = k;
    case 2:
        if (f_UpdateInteriorEntranceDoorTransition(a, e) != 0) {
            a[5]++;
        }
        break;
    case 3:
        if (e[0x2A] != a[0x2A]) {
            a[5] = 0;
        }
        break;
    }
}

void func_8011FECC(s32 arg0) {
    if (g_Tomba_statusFlags & 4) {
        f_UpdateInteriorEntranceDoorTransition();
    }
    f_UpdateEntranceContactIndicator(arg0, 0x67);
}

void func_8011FF10(u8 *a)
{
    u8 *g = g_SceneState;

    if (g[0xE] != 0 && g[0xF] == a[3]) {
        *(s16 *)(a + 0x36) = *(s16 *)(a + 0x8C) + 0x100;
    } else {
        *(s16 *)(a + 0x36) = *(s16 *)(a + 0x8C);
    }
    if (g_Tomba_statusFlags & 4) {
        f_UpdateInteriorEntranceDoorTransition(a);
    }
    f_UpdateEntranceContactIndicator(a, 0x84);
}

void func_8011FF9C(u8 *a) {
    u8 *g;
    u8 *g2;
    switch (a[0x5E]) {
    case 0:
        g = (u8 *)&g_GameState;
        if (g[0x72] == 0xFF && g[3] == 0) {
            a[0] = 1;
            a[0x5E] = 1;
        }
        break;
    case 1:
        g2 = g_SceneState;
        if (g2[0xE] != 0 && g2[0xF] == a[3]) {
            S16_AT(a, 0x2E) = 0x3312;
            S16_AT(a, 0x36) = 0x1CA4;
        } else {
            S16_AT(a, 0x2E) = 0x31E0;
            S16_AT(a, 0x36) = 0x1A36;
        }
        f_UpdateInteriorEntranceDoorTransition(a);
        f_UpdateEntranceContactIndicator(a, 0x82);
        break;
    }
}

void func_80122544();
void func_80120068(void *a0)
{
    u8 *r = f_AllocateActor(a0, 1, 4, 0x4F);

    if (r) {
        *(void **)(r + 0x1C) = func_80122544;
        r[3] = 2;
    }
}

/* func_80120068, inlined */
static inline void func_80120068_inl(void *a0)
{
    u8 *r = f_AllocateActor(a0, 1, 4, 0x4F);

    if (r) {
        *(void **)(r + 0x1C) = func_80122544;
        r[3] = 2;
    }
}
void func_801200AC(u8 *a)
{
    if (g_FreeModelPartCount < 2) {
        a[4] = 3;
        return;
    }
    f_InitializeSinglePartActorModel(a, 0xC, 0x3C);
    f_AppendWaterTempleActorModelPart(a, D_801453F8, 4, 0xC, 0x3D);
    *(s16 *)(a + 0x54) = 0;
    *(s16 *)(a + 0x56) = 0;
    *(s16 *)(a + 0x58) = 0;
    if (D_800BFA32 & 0x80) {
        a[5] = 0x63;
        a[0] = 2;
        **(u16 **)(a + 0xC0) -= 0x276;
        **(u16 **)(a + 0xC4) += 0x276;
    }
    a[0xD] |= 4;
    (*(u8 **)(a + 0xC0))[0x3F] = 0x28;
    (*(u8 **)(a + 0xC4))[0x3F] = 0x28;
    func_80120068_inl(*(u8 **)(a + 0xC0));
}

void func_801201C4(void *arg0) {
    u8 temp_v1;

    temp_v1 = U8_AT(arg0, 0x5E);
    switch (temp_v1) {                              /* irregular */
    case 0:
        f_RunWaterTempleRaftDeploymentSequence(arg0);
        break;
    case 1:
        f_RunWaterTempleRaftTravelWarp(arg0);
        break;
    }
    S8_AT(arg0, 1) = 1;
    f_QueueClass4ActorForRender(arg0);
}

extern PartPose D_80145400[3];
extern PartPose D_80145418[3];
void func_8012022C(PosedActor *a, s32 b, s32 c) {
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
void func_80120338(u8 *a, s32 b) {
    u16 v;
    u8 *p;

    switch (a[5]) {
    case 0:
        if (a[0x29] == 1) {
            a[5]++;
            func_8012022C(a, 0, b);
            f_StartActorSkeletalAnimation(a, D_8001B7B0, 0);
            g_GameState.pad1[0x1A2] |= 1 << a[3];
            f_QueueResourceMessage(0x5B, 0x41);
        }
        break;
    case 1:
        if (a[0x29] == 2) {
            S16_AT(a, 0x50) = 0;
            a[5]++;
            f_SpawnTransientEffectAtFixedPosition(8, a + 0x2C, -0x20);
        }
        break;
    case 2:
        v = (S16_AT(a, 0x50) + 0x100) & 0xFFF;
        S16_AT(a, 0x50) = v;
        if (v == 0) {
            S16_AT(a, 0xBA) = 0x1000;
            a[5]++;
            break;
        }
        if (v == 0xC00) {
            p = f_AllocateActor(a, 0, 5, 4);
            if (p != NULL) {
                VOIDP_AT(p, 0x1C) = D_8004C930;
                S16_AT(p, 0x2E) = S16_AT(a, 0x2E);
                S16_AT(p, 0x32) = S16_AT(a, 0x32) - 0x78;
                S16_AT(p, 0x36) = S16_AT(a, 0x36);
                p[3] = 0xC;
            }
            PTR_AT(a, 0x10) = p;
        }
        S16_AT(a, 0xBA) += (rsin(S16_AT(a, 0x50)) << 8) >> 12;
        break;
    case 3:
        if (PTR_AT(a, 0x10)[4] == 3) {
            g_ScriptedInteractionMode = 0;
            a[5]++;
        }
        break;
    case 4:
        if (a[0x29] == 1) {
            S16_AT(a, 0x52) = 0;
            S16_AT(a, 0x44) = 0x200;
            a[5]++;
        }
        break;
    case 5:
        S16_AT(a, 0x52) = (S16_AT(a, 0x52) + 0x200) & 0xFFF;
        S16_AT(a, 0x58) = (rsin(S16_AT(a, 0x52)) * S16_AT(a, 0x44)) >> 12;
        if (S16_AT(a, 0x52) == 0) {
            a[5]++;
            S16_AT(a, 0x44) -= 0x80;
            f_SpawnTransientEffectAtFixedPosition(8, a + 0x2C, -0x20);
        }
        break;
    case 6:
        S16_AT(a, 0x52) = (S16_AT(a, 0x52) + 0x200) & 0xFFF;
        S16_AT(a, 0x58) = (rsin(S16_AT(a, 0x52)) * S16_AT(a, 0x44)) >> 12;
        if (S16_AT(a, 0x52) == 0) {
            a[5]++;
        }
        break;
    case 7:
        if (a[0x29] == 2) {
            g_ScriptedInteractionMode = 0;
            a[5] = 4;
        }
        break;
    }
}

extern u8 g_FileTable[];
extern u8 g_UsingItem;
extern u8 D_80145400_u8Array[];
void func_801205F8(u8 *a)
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
                    func_8012022C(a, 1, 0x1F);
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
            func_80120338(a, 0x1F);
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
void func_80120848(void) {
    Rect16 r;
    u8 *s;
    s32 w;
    s32 h;

    s = D_800A29B8;
    w = func_80073750(s);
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
    func_8005019C(&r, 7, 1, 1);
}

extern u8 D_800BFA4F;
extern u8 D_80145430[];
extern u8 D_80145448[];
extern u8 D_80145460[];
extern u8 D_80145478[];
s32 func_80120998(u8 *a) {
    s32 s;
    switch (a[6]) {
    case 0:
        a[6] = 1;
        S16_AT(a, 0x42) = 4;
    case 1:
        s = S16_AT(a, 0x42);
        if (s == 4) {
            if (D_800BFA4F & 1) {
                a[6]++;
                f_InitializeActorScript(a, 0, D_80145430);
                a[0x70] = 1;
                if (g_ScriptedInteractionMode == 0) {
                    f_BeginScriptedInteractionAudio(1, 3);
                }
            }
        } else if (s == 3) {
            if (D_800BFA4F & 2) {
                a[6]++;
                f_InitializeActorScript(a, 0, D_80145448);
                a[0x70] = 1;
                if (g_ScriptedInteractionMode == 0) {
                    f_BeginScriptedInteractionAudio(1, 3);
                }
            }
        } else if (s == 2) {
            if (D_800BFA4F & 4) {
                a[6]++;
                f_InitializeActorScript(a, 0, D_80145460);
                a[0x70] = 1;
                if (g_ScriptedInteractionMode == 0) {
                    f_BeginScriptedInteractionAudio(1, 3);
                }
            }
        } else if (s == 1) {
            if (D_800BFA4F & 8) {
                a[6] += 2;
                f_InitializeActorScript(a, 0, D_80145478);
                a[0x70] = s;
                if (g_ScriptedInteractionMode == 0) {
                    f_BeginScriptedInteractionAudio(1, 3);
                }
            }
        } else {
            a[6] = 0;
            return 1;
        }
        S16_AT(a, 0x42)--;
        break;
    case 2:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] != 0xFF) return 0;
        a[6]--;
        break;
    case 3:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] != 0xFF) return 0;
        a[6] = 0;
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
/* func_800737F8, inlined */
static inline void draw_name(u8 *name)
{
    struct { s16 x; s16 y; s16 w; s16 h; } r;
    s32 n = func_80073750(name);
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
    func_8005019C(&r, 7, 1, 0);
}
void func_80120BC8(u8 *a)
{
    s16 t;
    u8 *st;
    u8 *p;

    switch (a[4]) {
    case 0:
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
            if (g_EventNishikiBirdServants == 0xFF) {
                a[4] = 1;
                a[0] = 1;
                break;
            }
            a[5]++;
            *(s16 *)(a + 0x8A) = *(s16 *)(a + 0x32);
            *(s16 *)(a + 0x32) -= 0x200;
            break;
        case 1:
            if (D_800BFA4E >= 0xF) {
                a[5] = 2;
                *(s16 *)(a + 0x4A) = 0;
                *(s16 *)(a + 0x50) = 0x200;
            }
            break;
        case 2:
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
        case 3:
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
    case 1:
        switch (a[5]) {
        case 5:
            a[0] = 1;
            a[5] = 0;
        case 0:
            if (a[0x2B] == 3) {
                a[5]++;
                st = (u8 *)&g_GameState;
                if (st[0x1DE] < 0x28) {
                    st[0x1DE] = 0x28;
                }
            }
            break;
        case 1:
            draw_name(D_800A29B4);
            if (g_ButtonsPressedThisFrame & 0x2000) {
                a[5]++;
                f_PlaySoundEffect(0x11, 0, 0);
            }
            break;
        case 2:
            func_80120848();
            if (g_ButtonsPressedThisFrame & 0x4000) {
                a[5]++;
                D_1F800136 = 2;
                g_CurrentCooperativeWorker[0x6B] = 10;
                *(s16 *)(g_CurrentCooperativeWorker + 0x50) = 0;
                D_800BFA4F = 0;
            } else if (g_ButtonsPressedThisFrame & 0x2000) {
                a[5] += 2;
                f_PlaySequencedMusic(1);
            }
            break;
        case 3:
            if (func_80120998(a) != 0) {
                a[5]++;
            }
            break;
        case 4:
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

void func_80140834(void);
void func_8014095C(void);
void func_80121040(void)
{
    switch (U16_AT(g_CurrentCooperativeWorker, 0x50)) {
    case 0:
        func_80140834();
        break;
    case 1:
        func_8014095C();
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

s32 func_80121110(void *arg0) {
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

void func_801211BC(u8 *p, u8 *a, u8 *b)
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
void func_80121208(u8 *a)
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
void func_801214FC(u8 *a)
{
    u8 *p = g_Tomba;
    u8 *g;
    s32 i;

    switch (a[4]) {
    case 0:
        S16_AT(a, 0x80) = 0x140;
        S16_AT(a, 0x82) = 0x280;
        S16_AT(a, 0x84) = 0x1A0;
        S16_AT(a, 0x86) = 0x1A0;
        a[4] = 1;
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
        switch (a[5]) {
        case 0:
            func_80121208(a);
            break;
        case 1:
            if (a[0x29] != 0) {
                a[5]++;
                ((u8 *)S32_AT(a, 0xC0))[0x3F] = 0xF6;
                D_800BFA35 = 3;
                S16_AT(a, 0x40) = 0;
                if (a[0x29] & 1) {
                    p[0x147] = 1;
                } else {
                    p[0x147] = 0;
                }
                f_UpdateTombaModelOrientationFromFacing(p);
            }
            break;
        case 2:
            if (a[0x29] & 1) {
                if (S16_AT(a, 0x40) < 7) {
                    S16_AT(a, 0x40)++;
                    if (S16_AT(a, 0x40) >= 7) {
                        f_PlaySoundEffect(0x89, 0, 0);
                    }
                }
                S16_AT(p, 0x2E) -= 0xC;
                if (S16_AT(p, 0x2E) < S16_AT(a, 0x2E)) {
                    a[5]++;
                    f_ApplyTombaStatusCommand(p, 7);
                }
            } else {
                if (S16_AT(a, 0x40) < 7) {
                    S16_AT(a, 0x40)++;
                    if (S16_AT(a, 0x40) >= 7) {
                        f_PlaySoundEffect(0x8A, 0, 0);
                    }
                }
                S16_AT(p, 0x2E) += 0xC;
                if (S16_AT(a, 0x2E) < S16_AT(p, 0x2E)) {
                    if (p[0x174] & 4) {
                        a[5]++;
                    } else {
                        a[5] = 6;
                        a[6] = 0;
                        f_ApplyTombaStatusCommand(p, 6);
                    }
                }
            }
            break;
        case 3:
            if (a[0x29] & 1) {
                S16_AT(p, 0x2E) -= 0xC;
                if (S16_AT(p, 0x2E) < S16_AT(a, 0x2E) - S16_AT(a, 0x80) - S16_AT(p, 0x80) - 0x32) {
                    a[5]++;
                }
            } else {
                S16_AT(p, 0x2E) += 0xC;
                if (S16_AT(a, 0x2E) + S16_AT(a, 0x80) + S16_AT(p, 0x80) + 0x32 < S16_AT(p, 0x2E)) {
                    a[5]++;
                }
            }
            break;
        case 4:
            S16_AT(a, 0x40) = 0x14;
            f_SetTombaAnimationIfChanged(p, 2, 6);
            a[5]++;
            break;
        case 5:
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
        case 6:
            if (S16_AT(a, 0x40) < 7) {
                S16_AT(a, 0x40)++;
                if (S16_AT(a, 0x40) >= 7) {
                    f_PlaySoundEffect(0x8A, 0, 0);
                }
            }
            switch (a[6]) {
            case 0:
                if (p[0x6E] != 0) {
                    f_ClearBackItem();
                }
                g = (u8 *)&g_GameState;
                g[0x5E5] = 0;
                if (!(U16_AT(p, 0x17E) & 0x2210)) {
                    D_800BF841 = 1;
                    f_StopVoicePlayback();
                    p[1] = 0;
                    p[0x6F] = 0;
                    g[0x1F] = 0;
                    f_ApplyTombaClothesAppearanceAndPhysics(p);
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
            case 3:
                i = U16_AT(p, 0x17E) & 0xF;
                if (f_StartCooperativeDiscRead(D_800ED014, g_CurrentAreaResourceOffsets[i * 2] >> 11, g_CurrentAreaResourceOffsets[i * 2 + 1] - g_CurrentAreaResourceOffsets[i * 2])) {
                    a[6]++;
                }
                break;
            case 4:
                if (g_DiscReadPending_u8 != 0) {
                    if (g_ScriptedInteractionMode != 1) {
                        f_PlayAreaBackgroundTrack(*(u8 *)&g_GameState);
                    }
                    f_RebuildTombaAppearanceModelParts(p);
                    p[1] = 1;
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
    u8 *e = g_Tomba;
    u8 *g;

    switch (a[6]) {
    case 0:
        if (g_ItemUseState != 0) {
            return 0;
        }
        e[4] = 4;
        e[5] = 0x21;
        e[6] = 0;
        a[6]++;
        break;
    case 1:
        if (f_StepActorYawTowardAngle(e, -0x400, 0x100) != 0) {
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
static inline s32 wt_step0(u8 *a)
{
    u8 *e;

    switch (a[6]) {
    case 0:
        if (a[0x29] != 0) {
            e = g_Tomba;
            a[6] = 1;
            f_ResetTombaControlState(e);
            *(s16 *)(e + 0x2E) = *(s16 *)(a + 0x2E);
            *(s16 *)(e + 0x36) = *(s16 *)(a + 0x36);
            g_Area0SpawnedIndexedPickupMask = 1;
            f_BeginScriptedInteractionAudio(1, 2);
        }
        break;
    case 1:
        a[6] = 2;
        f_InitializeActorScript(a, 0, g_HolyPedestalStartEventScript);
        a[0x70] = 1;
        break;
    case 2:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            a[6] = 0;
            f_EndScriptedInteractionAudio();
            return 1;
        }
        break;
    }
    return 0;
}
static inline s32 wt_lower(u8 *a)
{
    if (*(s16 *)(a + 0x42) != 0) {
        *(s16 *)(a + 0x42) -= 1;
    } else {
        *(s16 *)(a + 0x32) -= 8;
        if (*(s16 *)(a + 0x32) < -0xF5F) {
            *(s16 *)(a + 0x32) = -0xF60;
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
void f_UpdateHolyPedestalActor(u8 *a)
{
    u8 *p;
    u8 *st;
    u8 *st2;

    switch (a[4]) {
    case 0:
        if (f_InitializeSinglePartActorModel(a, 0xC, 0x3B) != 0) {
            break;
        }
        *(s16 *)(a + 0x80) = 0x5D;
        *(s16 *)(a + 0x82) = 0xBA;
        a[0] = 1;
        *(s16 *)(a + 0x84) = 0;
        *(s16 *)(a + 0x86) = 0x40;
        a[0x29] = 0;
        *(s16 *)(a + 0x42) = 0;
        a[4]++;
        p = f_AllocateActor(0, 1, 2, 0xCE);
        if (p != NULL) {
            *(void **)(p + 0x1C) = f_UpdateHolyPedestalActivationEffectActor;
            *(s16 *)(p + 0x2E) = 0x445C;
            *(s16 *)(p + 0x32) = -0x1529;
            *(s16 *)(p + 0x36) = 0x1040;
        }
        if (g_EventHolyPedestal == 0xFF) {
            a[5] = 3;
            *(s16 *)(a + 0x32) = -0xEC0;
            g_Area0SpawnedIndexedPickupMask = 1;
            p = f_AllocateActor(0, 1, 3, 0x10);
            if (p != NULL) {
                *(void **)(p + 0x1C) = f_UpdateWaterTempleQuestPropActor;
                p[3] = 0x11;
            }
        } else if (g_EventHolyPedestal != 0) {
            *(s16 *)(a + 0x32) = -0xF60;
            a[5] = 1;
        } else {
            *(s16 *)(a + 0x32) = -0xF60;
            a[5] = 0;
        }
        break;
    case 1:
        st = g_SceneState;
        if (st[2] != 0 && st[3] != 0x88) {
            f_TestAndQueueActorForRender(a);
            f_UpdateActorUnscaledModelTransforms(a);
            break;
        }
        switch (a[5]) {
        case 0:
            if (wt_step0(a)) {
                a[5]++;
            }
            break;
        case 1:
            a[0x5E] = 0;
            if (a[0x29] != 0) {
                *(s16 *)(a + 0x42) = 0x1E;
                if (*(s16 *)(a + 0x32) == -0xEC0) {
                    a[0x5E] = 1;
                } else {
                    *(s16 *)(a + 0x32) += 8;
                    if (*(s16 *)(a + 0x32) >= -0xEC0) {
                        *(s16 *)(a + 0x32) = -0xEC0;
                        a[0x5E] = 1;
                        f_PlaySoundEffect(0x1A, -8, 0);
                    }
                }
                st2 = g_SceneState;
                *(s32 *)(st2 + 0x48) = 1;
                if (st2[2] != 0 && st2[3] == 0x88) {
                    f_BeginScriptedInteractionAudio(1, 2);
                    a[5]++;
                    p = f_AllocateActor(0, 1, 3, 0x10);
                    if (p != NULL) {
                        *(void **)(p + 0x1C) = f_UpdateWaterTempleQuestPropActor;
                        p[3] = 0x11;
                    }
                }
            } else if (wt_lower(a)) {
                g_Area0SpawnedIndexedPickupMask = 0;
            }
            break;
        case 2:
            if (f_RunHolyPedestalIceStatuePlacementSequence(a)) {
                a[5]++;
            }
            break;
        }
        if (f_TestAndQueueActorForRender(a) != 0) {
            f_UpdateActorUnscaledModelTransforms(a);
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

void f_UpdateHolyPedestalActivationEffectActor();
/* Allocates the Holy Pedestal activation-effect actor at fixed coordinates (0x445C, 0xEAD7, 0x1040). The live
 * pedestal lifecycle currently contains an inlined copy of this wrapper and no incoming reference to this
 * standalone copy is known. */
void f_SpawnHolyPedestalActivationEffectActor(void)
{
    u8 *r = f_AllocateActor(0, 1, 2, 0xCE);

    if (r) {
        *(void **)(r + 0x1C) = f_UpdateHolyPedestalActivationEffectActor;
        *(s16 *)(r + 0x2E) = 0x445C;
        *(s16 *)(r + 0x32) = -0x1529;
        *(s16 *)(r + 0x36) = 0x1040;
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
    u8 *r = f_AllocateActor(0, 1, 3, 0x10);

    if (r) {
        *(void **)(r + 0x1C) = f_UpdateWaterTempleQuestPropActor;
        r[3] = 0x11;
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
s32 f_RunHolyPedestalInitialInteraction(u8 *p)
{
    s32 s = p[6];
    u8 *g;

    switch (s) {
    case 0:
        if (p[0x29] == 0) {
            break;
        }
        p[6] = 1;
        g = g_Tomba;
        f_ResetTombaControlState(g);
        *(s16 *)(g + 0x2E) = *(u16 *)(p + 0x2E);
        *(s16 *)(g + 0x36) = *(u16 *)(p + 0x36);
        g_Area0SpawnedIndexedPickupMask = 1;
        f_BeginScriptedInteractionAudio(1, 2);
        return 0;
    case 1:
        p[6] = 2;
        f_InitializeActorScript(p, 0, g_HolyPedestalStartEventScript);
        p[0x70] = s;
        break;
    case 2:
        f_RunActorScriptInterpreter(p);
        if (p[0x70] != 0xFF) {
            return 0;
        }
        p[6] = 0;
        f_EndScriptedInteractionAudio();
        return 1;
    }
    return 0;
}

extern u8 D_800BFAE9;
extern void f_BeginScriptedInteractionAudio(s32, s32);
extern void f_SetTombaAnimationIfChanged(u8 *, s32, s32);
extern void f_StartEvent(s32);
void func_801294B4(s16 a0);
extern void f_RemoveItemWithMessage(s32, s32);
extern void f_QueueResourceMessage(s32, s32);
extern void f_SetActorPartModel(void *, s32, s32);
extern void f_EndScriptedInteractionAudio();
/* Script callback for inserting a Pig Nose Panel: starts Adventurer's Clue, consumes item 0x35, sets the
 * indexed tower-hole bit, changes the panel model, and opens the tower after all five bits are set.\n\nEvent
 * ownership atlas: starts 0x3B Golden Tower. */
s32 f_InsertPigNosePanelIntoTempleTower(u8 *a)
{
    u8 *e = g_Tomba;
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
            e[4] = 4;
            e[5] = 0x21;
            e[6] = 0;
            e[0x61] = 0;
            f_SetTombaAnimationIfChanged(e, 0x72, 0);
            f_StartEvent(0x3B);
            func_801294B4(a[3]);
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
            f_SetTombaAnimationIfChanged(e, 0x73, 0);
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
void func_80122544(u8 *a)
{
    u8 *p;
    u8 *t;

    switch (a[4]) {
    case 0:
        if (a[3] == 2) {
            if (f_InitializeSinglePartActorModel(a, 0xC, 0x40) != 0) {
                break;
            }
            *(s16 *)(a + 0x54) = 0;
            *(s16 *)(a + 0x56) = 0;
            *(s16 *)(a + 0x58) = 0;
            if (!((D_800BFA32 >> a[3]) & 1)) {
                *(s32 *)(*(u8 **)(a + 0xC0) + 0x40) = 0;
                *(s16 *)(a + 0x80) = 0x50;
                *(s16 *)(a + 0x82) = 0xA0;
                a[0] = 1;
                *(s16 *)(a + 0x84) = 0x68;
                *(s16 *)(a + 0x86) = 0x68;
            }
            a[0xD] |= 4;
            (*(u8 **)(a + 0xC0))[0x3F] = 0x10;
        } else if (!((D_800BFA32 >> a[3]) & 1)) {
            if (f_InitializeSinglePartActorModel(a, 0xC, 0x3E) != 0) {
                break;
            }
            *(s16 *)(a + 0x80) = 0xC8;
            *(s16 *)(a + 0x82) = 0x190;
            a[0] = 1;
            *(s16 *)(a + 0x84) = 0x100;
            *(s16 *)(a + 0x86) = 0x100;
            a[5] = 0;
        } else {
            if (f_InitializeSinglePartActorModel(a, 0xC, 0x3F) != 0) {
                break;
            }
            a[5] = 1;
        }
        a[0x29] = 0;
        a[0x2B] = 0;
        a[4]++;
        break;
    case 1:
        if (a[3] == 2) {
            p = *(u8 **)(a + 0x10);
            *(s16 *)(a + 0x2E) = *(s16 *)(p + 0x2C);
            *(s16 *)(a + 0x32) = *(s16 *)(p + 0x30) - 0x6B;
            *(s16 *)(a + 0x36) = *(s16 *)(p + 0x34);
            if (a[0x29] != 0) {
                t = g_Tomba;
                if (t[0x29] != 0 && !(t[0x174] & 4) && !(g_StoredAppearanceAndPhysics & 0x200) && f_TryPrepareTombaForInteraction() != 0) {
                    a[0x2B] = 3;
                    t[0x147] = f_TestWrappedAngleSide((s16)f_CalculateYawFromPositionToPoint(t + 0x2C, *(s16 *)(a + 0x2E), *(s16 *)(a + 0x36)), *(s16 *)(t + 0x140), 0);
                    f_ApplyTombaFacingYaw(t);
                }
            }
        }
        if (a[5] == 0 && f_InsertPigNosePanelIntoTempleTower(a) != 0) {
            a[5]++;
        }
        if (g_TombaZone_s8Array == 6 || g_TombaZone_s8Array == 0xF) {
            a[1] = 1;
            f_QueueClass4ActorForRender(a);
        } else {
            f_TestAndQueueActorForRender(a);
        }
        if (a[1] != 0) {
            f_UpdateActorUnscaledModelTransforms(a);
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

extern u8 D_800BFA3F;
/* func_80122938, inlined */
static inline void func_80122938_inl(void *arg0) {
    S8_AT(arg0, 1) = 1;
    f_QueueClass4ActorForRender(arg0);
    if (D_800BFA3F & 0x20) {
        f_SpawnEffectTemplateInstances(S32_AT(VOIDP_AT(arg0, 0xC0), 0x40), arg0 + 0x2C, 0x800, 8);
        S8_AT(arg0, 4) = 3;
    }
}
/* Small Water Temple room-prop lifecycle whose visibility and model state are tied to
 * MermaidWaterTankRoomStuff. */
void f_UpdateWaterTankRoomPropActor(u8 *a)
{
    switch (a[4]) {
    case 0:
        *(s16 *)(a + 0x80) = 0xA0;
        *(s16 *)(a + 0x82) = 0x140;
        *(s16 *)(a + 0x84) = 0x20;
        a[0] = 1;
        *(s16 *)(a + 0x86) = 0x40;
        f_InitializeSinglePartActorModel(a, 0xC, 0x24);
        *(s16 *)(a + 0x58) = 0;
        *(s16 *)(a + 0x54) = 0;
        *(s16 *)(a + 0x56) = 0x11E;
        a[4]++;
        break;
    case 1:
        func_80122938_inl(a);
        f_UpdateActorUnscaledModelTransforms(a);
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void func_80122938(void *arg0) {
    S8_AT(arg0, 1) = 1;
    f_QueueClass4ActorForRender();
    if (D_800BFA3F & 0x20) {
        f_SpawnEffectTemplateInstances(S32_AT(VOIDP_AT(arg0, 0xC0), 0x40), arg0 + 0x2C, 0x800, 8);
        S8_AT(arg0, 4) = 3;
    }
}

extern u8 D_800BFA42;
void func_80122998(u8 *a)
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

void func_80122998();
void func_80122C70(u8 *a0)
{
    u8 *r = f_AllocateActor(a0, 1, 4, 0x53);

    if (r) {
        *(void **)(r + 0x1C) = func_80122998;
        r[3] = a0[3];
    }
}

u8 *f_SpawnRoundCogGateLinkedProp(void *a0);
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
    u8 *g; s32 r; s32 t;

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
        g = g_Tomba;
        S16_AT(g, 0x2E) = 0x3F01;
        S16_AT(g, 0x36) = 0x1E3F;
        if (g[4] == 4 || --S16_AT(a, 0x40) < 0) {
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
void f_UpdateWaterTempleMechanismActor(u8 *a) {
    s32 s;

    switch (a[4]) {
    case 0:
        a[0] = 1;
        S16_AT(a, 0x58) = 0;
        S16_AT(a, 0x54) = 0;
        switch (a[3]) {
        case 0:
            S16_AT(a, 0x80) = 0x1C0;
            S16_AT(a, 0x82) = 0x380;
            S16_AT(a, 0x84) = 0x40;
            S16_AT(a, 0x86) = 0x240;
            if (g_EventOpenTheWaterGate == 0xFF) {
                f_InitializeSinglePartActorModel(a, 0xC, 0x59);
                a[0] = 2;
                S16_AT(a, 0x32) = -0xCC0;
                a[5] = 0xA;
                a[0xD] |= 4;
                PTR_AT(a, 0xC0)[0x3F] = 0xEC;
            } else {
                f_InitializeSinglePartActorModel(a, 0xC, 0x1E);
            }
            break;
        case 1:
        case 6:
        case 7:
            S16_AT(a, 0x80) = 0x40;
            S16_AT(a, 0x56) = 0;
            S16_AT(a, 0x82) = 0x80;
            S16_AT(a, 0x84) = 0x80;
            S16_AT(a, 0x86) = 0x80;
            f_InitializeSinglePartActorModel(a, 0xC, 0x26);
            break;
        case 4:
        case 5:
            a[0] = 2;
        case 2:
        case 3:
            S16_AT(a, 0x80) = 0x20;
            S16_AT(a, 0x82) = 0x40;
            S16_AT(a, 0x56) = 0;
            S16_AT(a, 0x84) = 0x80;
            S16_AT(a, 0x86) = 0x80;
            f_InitializeSinglePartActorModel(a, 0xC, 0x4B);
            break;
        }
        a[4]++;
        break;
    case 1:
        switch (a[3]) {
        case 0:
            f_RunRoundCogWaterGateSequence(a);
            break;
        case 1:
        case 6:
            f_TestAndQueueActorForRender(a);
            switch (a[5]) {
            case 0:
                if (D_800BFA43 < 7) {
                    a[5] = 1;
                } else {
                    a[5] = 0xA;
                }
                break;
            case 1:
                if (D_800BFA43 == 3) {
                    a[5] = 2;
                }
                break;
            case 2:
                if (D_800BFA43 != 3) {
                    a[5] = 0xA;
                } else {
                    if (a[3] == 1) {
                        S16_AT(a, 0x56) = U16_AT(a, 0x56) - 0x10;
                    } else {
                        S16_AT(a, 0x56) = U16_AT(a, 0x56) + 0x10;
                    }
                    S16_AT(a, 0x56) = U16_AT(a, 0x56) & 0xFFF;
                }
                break;
            }
            break;
        case 7:
            f_RunWaterPigBagMechanismSequence(a);
            break;
        case 2:
        case 3:
            if (g_InsideWeaponlessInterior == 0) {
                a[4] = 3;
                break;
            }
            f_TestAndQueueActorForRender(a);
            switch (a[5]) {
            case 0:
                if (D_800BFA43 < 7) {
                    a[5] = 1;
                } else {
                    a[5] = 0xA;
                }
                break;
            case 1:
                if (D_800BFA43 == 3) {
                    a[5] = 2;
                }
                break;
            case 2:
                if (D_800BFA43 != 3) {
                    a[5] = 0xA;
                } else {
                    if (a[3] == 2) {
                        S16_AT(a, 0x56) = U16_AT(a, 0x56) - 0x10;
                    } else {
                        S16_AT(a, 0x56) = U16_AT(a, 0x56) + 0x10;
                    }
                    S16_AT(a, 0x56) = U16_AT(a, 0x56) & 0xFFF;
                }
                break;
            }
            break;
        case 4:
            a[1] = 1;
            f_QueueClass4ActorForRender(a);
            switch (a[5]) {
            case 0:
                {
                    u8 *t = g_Tomba;
                    f_PositionActorFromModelParts(a, 0, S32_AT(t, 0xDC), S32_AT(t, 0xD0), 0);
                }
                break;
            case 1:
                {
                    s16 *v = g_ScratchVectorA_s16Array;
                    v[0] = 0;
                    v[1] = 0;
                    v[2] = 0;
                    f_PositionActorFromModelParts(a, 1, D_800E7F5C, 0, v);
                }
                break;
            case 2:
                break;
            }
            break;
        case 5:
            a[1] = 1;
            f_QueueClass4ActorForRender(a);
            s = a[5];
            switch (s) {
            case 0:
                S16_AT(a, 0x2E) = 0x3A4C;
                S16_AT(a, 0x32) = -0x22F1;
                S16_AT(a, 0x36) = 0x23FA;
                S16_AT(a, 0x4A) = -0x2800;
                a[5]++;
                break;
            case 1:
                S16_AT(a, 0x4A) += 0x380;
                if (S16_AT(a, 0x4A) > 0x2800) {
                    S16_AT(a, 0x4A) = 0x2800;
                }
                S32_AT(a, 0x30) += S16_AT(a, 0x4A) << 8;
                if (S16_AT(a, 0x4A) >= 0 && S16_AT(a, 0x32) >= -0x22F1) {
                    f_PlaySoundEffect(0x38, 0x16, 0);
                    f_PlaySoundEffect(0x2A, 0x14, 0);
                    S16_AT(a, 0x32) = -0x22F1;
                    a[0] = s;
                    a[3] = 3;
                }
                break;
            }
            break;
        }
        if (a[1] != 0) {
            if (a[3] != 7) {
                f_UpdateActorUnscaledModelTransforms(a);
            } else {
                f_UpdateActorScaledModelTransforms(a);
            }
        }
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void func_801237A0(u8 *a) {
    f_TestAndQueueActorForRender(a);
    switch (a[5]) {
    case 0:
        if (D_800BFA43 < 7) {
            a[5] = 1;
        } else {
            a[5] = 0xA;
        }
        break;
    case 1:
        if (D_800BFA43 == 3) {
            a[5] = 2;
        }
        break;
    case 2:
        if (D_800BFA43 != 3) {
            a[5] = 0xA;
            break;
        }
        if (a[3] == 1) {
            S16_AT(a, 0x56) = U16_AT(a, 0x56) - 0x10;
        } else {
            S16_AT(a, 0x56) = U16_AT(a, 0x56) + 0x10;
        }
        S16_AT(a, 0x56) = U16_AT(a, 0x56) & 0xFFF;
        break;
    }
}

s32 func_8012388C(void *arg0) {
    U8_AT(arg0, 0x47) = (u8) U8_AT(arg0, 0x72);
    return 1;
}

s32 func_801238A0(void *arg0) {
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
u8 *func_801238D0(void *a0, u8 a1)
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

void func_80123940(u8 *a)
{
    if (g_InsideWeaponlessInterior == 0) {
        a[4] = 3;
        return;
    }
    f_TestAndQueueActorForRender(a);
    switch (a[5]) {
    case 0:
        if (D_800BFA43 < 7) {
            a[5] = 1;
        } else {
            a[5] = 10;
        }
        break;
    case 1:
        if (D_800BFA43 == 3) {
            a[5] = 2;
        }
        break;
    case 2:
        if (D_800BFA43 != 3) {
            a[5] = 10;
        } else {
            if (a[3] == 2) {
                U16_AT(a, 0x56) -= 0x10;
            } else {
                U16_AT(a, 0x56) += 0x10;
            }
            U16_AT(a, 0x56) &= 0xFFF;
        }
        break;
    }
}

void func_80123A48(u8 *a)
{
    u8 *t;
    SVec3 *v;
    a[1] = 1;
    f_QueueClass4ActorForRender(a);
    switch (a[5]) {
    case 0:
        t = g_Tomba;
        f_PositionActorFromModelParts(a, 0, *(s32 *)(t + 0xDC), *(s32 *)(t + 0xD0), 0);
        break;
    case 1:
        g_ScratchVectorA.x = 0;
        v = &g_ScratchVectorA;
        v->y = 0;
        v->z = 0;
        f_PositionActorFromModelParts(a, 1, D_800E7F5C, 0, v);
        break;
    case 2:
        break;
    }
}

void func_80123AE4(u8 *a)
{
    a[1] = 1;
    f_QueueClass4ActorForRender(a);
    switch (a[5]) {
    case 0:
        S16_AT(a, 0x2E) = 0x3A4C;
        S16_AT(a, 0x32) = -0x22F1;
        S16_AT(a, 0x36) = 0x23FA;
        S16_AT(a, 0x4A) = -0x2800;
        a[5]++;
        break;
    case 1:
        S16_AT(a, 0x4A) += 0x380;
        if (S16_AT(a, 0x4A) > 0x2800) {
            S16_AT(a, 0x4A) = 0x2800;
        }
        S32_AT(a, 0x30) += S16_AT(a, 0x4A) << 8;
        if (S16_AT(a, 0x4A) >= 0 && S16_AT(a, 0x32) >= -0x22F1) {
            f_PlaySoundEffect(0x38, 0x16, 0);
            f_PlaySoundEffect(0x2A, 0x14, 0);
            S16_AT(a, 0x32) = -0x22F1;
            a[0] = 1;
            a[3] = 3;
        }
        break;
    }
}

extern u16 D_80145658[];
void func_80123BF0(u8 *a)
{
    u8 *g;

    if (g_FreeModelPartCount < 3) {
        a[4] = 3;
        return;
    }
    if (g_EventOpenTheWaterGate != 0xFF) {
        f_InitializeSinglePartActorModel(a, 0xC, 0x61);
    } else {
        f_InitializeSinglePartActorModel(a, 0xC, 0x72);
    }
    f_AppendWaterTempleActorModelPart(a, D_80145658, 4, 0xC, 0x62);
    f_AppendWaterTempleActorModelPart(a, D_80145658 + 4, 4, 0xC, 0x63);
    S16_AT(a, 0x54) = 0;
    S16_AT(a, 0x58) = 0;
    S16_AT(a, 0x56) = 0x127;
    a[0] = 1;
    S16_AT(a, 0x80) = 0xC0;
    S16_AT(a, 0x82) = 0x180;
    S16_AT(a, 0x86) = 0x100;
    g = (u8 *)&g_GameState;
    S16_AT(a, 0x84) = 0;
    S16_AT(a, 0x40) = 0;
    g[0x1CF] &= 0x7F;
    if (!(g[0x1CF] & 8)) {
        a[5] = 0;
    } else {
        a[5] = 1;
    }
    a[4]++;
}

typedef struct {
    s16 x, y, z;
} Vec3h;
extern u8 D_80145650[];
void func_80123D10(u8 *a) {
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

/* func_80124128, inlined */
static inline s32 func_80124128_inl(u8 *a) {
    u8 *p;
    if (a[0x29] != 0) {
        p = PTR_AT(a, 0xC8);
        if (S16_AT(p, 2) < -0x1C0) {
            S16_AT(p, 2) += 8;
            if (S16_AT(p, 2) >= -0x1C0) {
                f_PlaySoundEffect(0x1A, 0xA, 0);
                S16_AT(PTR_AT(a, 0xC8), 2) = -0x1C0;
            }
        } else {
            S16_AT(a, 0x40) = 0xF;
        }
        return 1;
    }
    p = PTR_AT(a, 0xC8);
    if (S16_AT(p, 2) >= -0x1FF) {
        S16_AT(p, 2) -= 8;
        if (S16_AT(p, 2) < -0x1FF) {
            f_PlaySoundEffect(0x1A, 0x10, -0x1E);
            S16_AT(PTR_AT(a, 0xC8), 2) = -0x200;
        }
    }
    return 0;
}
void func_80123E60(u8 *a) {
    switch (a[5]) {
    case 0:
        if (func_80124128_inl(a) != 0) {
            u8 *g = (u8 *)&g_GameState;
            if (g[0xCE] == 0xFF && g[0x6F] == 0xFF) {
                g[0x1CF] |= 8;
                a[5]++;
            }
        }
        break;
    case 1:
        func_80124128_inl(a);
        break;
    }
    func_80123D10(a);
}

extern u8 D_1F80027A;
void func_80124074(u8 *a)
{
    s32 s = a[4];
    switch (s) {
    case 0:
        func_80123BF0(a);
        break;
    case 1:
        a[1] = s;
        f_QueueClass4ActorForRender(a);
        if (D_1F80027A == 0) {
            func_80123E60(a);
            f_UpdateActorUnscaledModelTransforms(a);
            a[0x29] = 0;
        }
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

s32 func_80124128(void *arg0) {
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
void func_80124210(u8 *a)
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

void func_80124600(u8 *a)
{
    f_InitializeSinglePartActorModel(a, 0xC, 0x44);
    *(s16 *)(a + 0x58) = 0;
    *(s16 *)(a + 0x56) = 0;
    *(s16 *)(a + 0x54) = 0;
    a[0x2B] = 0;
    if (!(D_800BFA42 & 0x80)) {
        a[0] = 1;
        *(s16 *)(a + 0x80) = 0x40;
        *(s16 *)(a + 0x82) = 0x80;
        *(s16 *)(a + 0x84) = 0x80;
        *(s16 *)(a + 0x86) = 0x100;
        a[4]++;
    } else {
        *(s16 *)(a + 0x56) = 0xC00;
        a[6] = 0xA;
        a[4] = 2;
    }
}

void func_80137C5C();
s32 func_80124698(u8 *p)
{
    s32 dx = g_TombaX_s8Array - *(s16 *)(p + 0x2E);
    s32 dz = g_TombaZ_s8Array - *(s16 *)(p + 0x36);

    return SquareRoot0(dx * dx + dz * dz);
}

void func_801246F0(u8 *a) {
    switch (a[4]) {
    case 0:
        f_InitializeSinglePartActorModel(a, 0xC, 0x68);
        S16_AT(a, 0x80) = 0x40;
        S16_AT(a, 0x82) = 0x80;
        S16_AT(a, 0x86) = 0x40;
        a[0] = 1;
        S16_AT(a, 0x84) = 0;
        S16_AT(a, 0xBA) = 0x800;
        a[4]++;
        break;
    case 1:
        if (func_8013900C(a)) {
            f_UpdateActorScaledModelTransforms(a);
        }
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void func_801246F0();
s32 func_801247C4(u8 *a)
{
    u8 *p = f_AllocateActor(a, 1, 4, 0x58);

    if (p != NULL) {
        *(void **)(p + 0x1C) = func_801246F0;
        p[3] = a[3];
        p[0x2A] = a[0x2A];
        *(s16 *)(p + 0x2E) = *(s16 *)(a + 0x7C);
        *(s16 *)(p + 0x32) = *(s16 *)(a + 0x32);
        *(s16 *)(p + 0x36) = *(s16 *)(a + 0x7E);
        *(s16 *)(p + 0x56) = *(s16 *)(a + 0x60);
        *(s16 *)(p + 0x54) = 0;
        *(s16 *)(p + 0x58) = 0;
        return 1;
    }
    return 0;
}

extern u8 g_EventClosedClamshell;
void func_8012485C(u8 *a)
{
    u8 *e;

    switch (a[4]) {
    case 0:
        f_InitializeSinglePartActorModel(a, 0xC, 0x23);
        *(s16 *)(a + 0x2E) = 0x2D04;
        *(s16 *)(a + 0x32) = -0xF90;
        *(s16 *)(a + 0x36) = 0x19EE;
        *(s16 *)(a + 0x56) = -0x2D8;
        *(s16 *)(a + 0x80) = 0x3AC;
        *(s16 *)(a + 0x82) = 0x758;
        *(s16 *)(a + 0x84) = 0x80;
        *(s16 *)(a + 0x86) = 0x100;
        *(s16 *)(a + 0x58) = 0;
        a[0x2B] = 0;
        a[4]++;
        if (g_EventClosedClamshell == 0xFF) {
            a[5] = 2;
            *(s16 *)(a + 0x54) = -0x400;
        } else {
            a[0] = 1;
            *(s16 *)(a + 0x54) = 0;
        }
        break;
    case 1:
        if (g_InsideWeaponlessInterior == 0) {
            a[4] = 3;
            break;
        }
        switch (a[5]) {
        case 2:
            break;
        case 0:
            if (a[0x2B] == 3) {
                e = g_Tomba;
                e[4] = 4;
                e[5] = 0x21;
                e[6] = 0;
                e[0x61] = 0;
                f_BeginScriptedInteractionAudio(1, 2);
                a[0x5E] = 1;
                a[5]++;
            }
            break;
        case 1:
            if (a[0x5E] == 0) {
                if (g_EventClosedClamshell == 0xFF) {
                    a[0] = 2;
                    a[5] = 2;
                } else {
                    a[5] = 0;
                }
            }
            break;
        }
        a[1] = 1;
        f_QueueClass4ActorForRender(a);
        f_UpdateActorSequentialAxisModelTransforms(a);
        a[0x2B] = 0;
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

/* Allocates the linked class-1/subtype-4 actor used by the Closed Clamshell quest, assigns its lifecycle
 * callback, links it to the clamshell owner, and marks it as overlay-owned. */
u8 *f_SpawnClosedClamshellLinkedActor(void *a0)
{
    u8 *r = f_AllocateActor(a0, 1, 4, 0x59);

    if (r) {
        *(void **)(r + 0x1C) = func_8012485C;
        r[0x5E] = 0;
        r[0x28] |= 0x80;
    }
    return r;
}

typedef struct {
    u16 v[4];
} Box4;
extern Box4 D_80145674[];
extern u8 D_801456A4[];
void func_80124A94(u8 *a) {
    switch (a[4]) {
    case 0:
        a[4] = 1;
        a[0] = 1;
        a[8] = 0;
        a[9] = 0;
        a[0xB] = 0;
        U16_AT(a, 0x80) = D_80145674[a[3]].v[0];
        U16_AT(a, 0x82) = D_80145674[a[3]].v[1];
        U16_AT(a, 0x84) = D_80145674[a[3]].v[2];
        U16_AT(a, 0x86) = D_80145674[a[3]].v[3];
        a[0x2A] = D_801456A4[a[3]];
        a[0x2B] = 0;
        if (f_ResolveActorAreaPlanePosition(a) != 0) {
            f_ApplyTerrainProfileOrientationToActor(a);
            U16_AT(a, 0x60) = g_GroundYaw_u16_2;
            U16_AT(a, 0x56) = g_GroundYaw_u16_2;
        }
        U16_AT(a, 0x7C) = 0;
        U16_AT(a, 0x7E) = 0;
        break;
    case 1:
        if (g_TimeStopped != 0) {
            f_TestAndQueueActorForRenderWithXYZOffset(a, 0, (s16)(g_TombaY_u16 - U16_AT(a, 0x32)), 0);
        } else {
            f_TestAndQueueActorForRender(a);
        }
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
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
s32 func_80124C14(DoorActor *a, s16 *d) {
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
void f_InitializeWaterfallEvilPigDoorState(u8 *a, s32 b) {
    s32 i;
    s32 found;

    for (i = 0; i < g_GameState.pad1[0x12]; i++) {
        if ((g_GameState.pad1[0x13 + i] & 0x7F) == S16_AT(a, 0x7E)) {
            found = 1;
            goto done;
        }
    }
    found = 0;
done:
    if (found == 0) {
        goto dead;
    }
    if ((g_GameState.pad1[0x1A8] >> a[3]) & 1) {
        a[4] = 3;
        return;
    }
    if (func_80124C14(a, b) != 0) {
    dead:
        a[4] = 3;
        return;
    }
    if (g_GameState.pad1[0] == S16_AT(a, 0x7A)) {
        S16_AT(PTR_AT(a, 0xC4), 0xA) = 0x800;
        S16_AT(PTR_AT(a, 0xC8), 0xA) = 0x800;
        a[4] = 1;
        a[5] = 0;
        a[0x5E] = 2;
    } else if ((g_GameState.pad1[0x1A6] >> a[3]) & 1) {
        S16_AT(PTR_AT(a, 0xC4), 0xA) = 0x800;
        S16_AT(PTR_AT(a, 0xC8), 0xA) = 0x800;
        a[0] = 1;
        a[4] = 1;
        a[5] = 0;
        a[0x5E] = 1;
    } else {
        a[5]++;
    }
}

extern u8 D_800E806E;
extern u16 D_1F8000D6;
/* Runs the indexed Waterfall Evil Pig door opening cutscene: enables letterboxing, frames the door, chooses
 * opening direction from Tomba's side, rotates the paired door parts apart, records the opened bit, and
 * restores the camera. */
void f_RunWaterfallEvilPigDoorOpeningSequence(u8 *a) {
    u8 *t;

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
            t = g_Tomba;
            a[5]++;
            a[0x46] = f_TestWrappedAngleSide((s16)ratan2(-(s16)(U16_AT(a, 0x36) - U16_AT(t, 0x36)), (s16)(U16_AT(a, 0x2E) - U16_AT(t, 0x2E))), S16_AT(a, 0x60), 0);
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
void f_RunWaterfallDoorTransitionWarp(u8 *a) {
    u8 *t = g_Tomba;
    u8 v;

    switch (a[5]) {
    case 0:
        if (a[0x29] != 0) {
            a[5] = 1;
            v = f_TestWrappedAngleSide((s16)ratan2(-(s16)(U16_AT(a, 0x36) - U16_AT(t, 0x36)), (s16)(U16_AT(a, 0x2E) - U16_AT(t, 0x2E))), S16_AT(a, 0x60), 0);
            a[0x46] = v;
            if (v == 0) {
                S16_AT(a, 0x44) = 0x800;
            } else {
                S16_AT(a, 0x44) = -0x800;
            }
        }
        break;
    case 1:
        if (S16_AT(t, 0x32) > S16_AT(a, 0x32)) {
            S16_AT(t, 0x32) = U16_AT(t, 0x32) - 20;
            if (S16_AT(t, 0x32) < S16_AT(a, 0x32)) {
                S16_AT(t, 0x32) = U16_AT(a, 0x32);
            }
        } else if (S16_AT(t, 0x32) < S16_AT(a, 0x32)) {
            S16_AT(t, 0x32) = U16_AT(t, 0x32) + 20;
            if (S16_AT(t, 0x32) > S16_AT(a, 0x32)) {
                S16_AT(t, 0x32) = U16_AT(a, 0x32);
            }
        }
        S32_AT(t, 0x2C) += S16_AT(a, 0x44) * S16_AT(t, 0x48);
        S32_AT(t, 0x34) += S16_AT(a, 0x44) * S16_AT(t, 0x4C);
        f_ResolveActorAreaPlanePosition(t);
        f_ResolveActorTerrainSurfaceOrientation(t);
        S16_AT(t, 0xB8) -= 0x80;
        S16_AT(t, 0xBA) -= 0x80;
        S16_AT(t, 0xBC) -= 0x80;
        if (U16_AT(t, 0xB8) < 0x101) {
            a[5]++;
        }
        break;
    case 2:
        a[5] = 3;
        g_GameplayPhase = 7;
        g_SceneState[0x31] = 1;
        S16_AT(g_SceneState, 0x32) = a[0xBF] << 4;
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
void f_UpdateOtherSideOfWaterfallQuestActor(u8 *a)
{
    switch (a[4]) {
    case 0:
        switch (a[5]) {
        case 0:
            f_StreamWaterfallDoorAnimatedVramStrip(0);
            a[0xBF] = 0xB0;
            *(s16 *)(a + 0x7E) = 0x18;
            *(s16 *)(a + 0x7C) = 0x400;
            *(s16 *)(a + 0x7A) = 0xC;
            *(s16 *)(a + 0x78) = 0x1B;
            *(s16 *)(a + 0x54) = 0;
            *(s16 *)(a + 0x58) = 0;
            a[5]++;
        case 1:
            f_InitializeWaterfallEvilPigDoorState(a, D_801457A8);
            break;
        case 2:
            if (g_EventOtherSideOfTheWaterfall == 0xFF && g_ScriptedInteractionMode == 0) {
                a[5] = 3;
            }
            break;
        case 3:
            if (f_ApproximateVectorLength3D(g_TombaX - *(s16 *)(a + 0x2E), g_TombaY_s16 - *(s16 *)(a + 0x32), g_TombaZ - *(s16 *)(a + 0x36)) <= 1000
                && D_1F80027A == 0 && g_Tomba_u8 != 6 && D_800BF80D == 0) {
                a[4] = 1;
                a[5] = 0;
                a[0x5E] = 0;
            }
            break;
        }
        break;
    case 1:
        if (f_TestAndQueueActorForRender(a) != 0) {
            f_StreamWaterfallDoorAnimatedVramStrip(1);
            f_UpdateActorScaledModelTransforms(a);
        }
        switch (a[0x5E]) {
        case 0:
            f_RunWaterfallEvilPigDoorOpeningSequence(a);
            a[0x29] = 0;
            break;
        case 1:
            f_RunWaterfallDoorTransitionWarp(a);
            a[0x29] = 0;
            break;
        case 2:
            f_RunWaterfallEvilPigDoorDestructionSequence(a, D_801457C8);
            a[0x29] = 0;
            break;
        default:
            a[0x29] = 0;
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

extern u8 g_EventTheEvilWaterPigPlate;
extern u8 g_Tomba_clothes;
/* Lifecycle for the Evil Water Pig plate. Contact starts its event; using Water Pig clothes 0x16 updates the
 * event, records destroyed-statue bit 4, focuses the camera, plays destruction effects, and retires the
 * plate.\n\nEvent ownership atlas: starts 0x36 The Evil Water Pig Plate!; completes 0x36 The Evil Water Pig
 * Plate!. */
void f_UpdateEvilWaterPigPlateActor(u8 *a)
{
    s16 sp[8];

    switch (a[4]) {
    case 0:
        if (f_InitializeSinglePartActorModel(a, 0xC, 0x6F) == 0) {
            *(s16 *)(a + 0x80) = 0x50;
            *(s16 *)(a + 0x82) = 0xA0;
            *(s16 *)(a + 0x84) = 0x140;
            *(s16 *)(a + 0x86) = 0x140;
            a[0] = 1;
            a[0x2B] = 0;
            a[0x29] = 0;
            *(s16 *)(a + 0x54) = 0;
            *(s16 *)(a + 0x56) = 0xC00;
            *(s16 *)(a + 0x58) = 0;
            a[4]++;
        }
        break;
    case 1:
        if (a[0x29] != 0 && g_EventTheEvilWaterPigPlate == 0) {
            f_StartEvent(0x36);
        }
        if (f_TestAndQueueActorForRender(a) != 0) {
            f_UpdateActorUnscaledModelTransforms(a);
        }
        a[0x2B] = 0;
        a[0x29] = 0;
        break;
    case 2:
        switch (a[6]) {
        case 0:
            if (g_Tomba_clothes != 0x16) {
                a[0] = 1;
                a[4] = 1;
                a[5] = 0;
                a[6] = 0;
                a[0x29] = 0;
                if (f_TestAndQueueActorForRender(a) != 0) {
                    f_UpdateActorUnscaledModelTransforms(a);
                }
            } else {
                a[6] = 1;
                f_UpdateEvent(0x36);
                g_GameState.pad1[0x1CC] |= 1 << a[3];
                f_SetCameraMode(8, &g_GameState);
                sp[1] = *(s16 *)(a + 0x2E);
                sp[3] = *(s16 *)(a + 0x32) - *(s16 *)(a + 0x84) / 2;
                sp[5] = *(s16 *)(a + 0x36);
                f_SetCameraFocusPosition(sp);
                f_SpawnTransientEffectAtFixedPosition(0x37, sp, -0x20);
                f_SpawnEffectTemplateInstances(*(s32 *)(*(u8 **)(a + 0xC0) + 0x40), sp, 0x700, 8);
                f_PlaySoundEffect(0xC, 0, 0);
                f_SpawnEffectTemplateInstances(*(s32 *)(*(u8 **)(a + 0xC0) + 0x40), a + 0x2C, 0x700, 8);
                f_PlaySoundEffect(0xC, 0, 0);
            }
            break;
        case 1:
            if (g_UsingItem == 0) {
                a[4] = 3;
                f_RestorePreviousCameraMode();
            }
            break;
        }
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

extern u8 g_InteriorTransition;
void func_80125D88(u8 *a)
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

void func_80125F6C(u8 *a)
{
    switch (a[5]) {
    case 0:
        if (D_800BFA43 != 5) {
            break;
        }
        a[0xD] |= 4;
        (*(u8 **)(a + 0xC4))[0x3F] = 0x46;
        (*(u8 **)(a + 0xC8))[0x3F] = 0x46;
        a[5]++;
        break;
    case 1:
        U16_AT(*(u8 **)(a + 0xC4), 2) -= 4;
        U16_AT(*(u8 **)(a + 0xC8), 2) += 4;
        if (S16_AT(*(u8 **)(a + 0xC8), 2) < 0xC8) {
            break;
        }
        D_800BFA43 = 6;
        S16_AT(*(u8 **)(a + 0xC4), 2) = -0x188;
        S16_AT(*(u8 **)(a + 0xC8), 2) = 0xC8;
        a[5]++;
        break;
    case 2:
        if (D_800BFA43 != 7) {
            break;
        }
        a[8] = 1;
        a[5] = 0xA;
        a[0xD] &= ~4;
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
static inline s32 Talk6090(u8 *a)
{
    switch (a[6]) {
    case 0:
        if (g_InteriorTransitionGate == 0) {
            a[6] = 1;
            f_BeginScriptedInteractionAudio(1, 2);
            f_InitializeActorScript(a, 0, D_8014597C);
            a[0x70] = 1;
        }
        break;
    case 1:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            a[6] = 0;
            f_EndScriptedInteractionAudio();
            return 1;
        }
        break;
    }
    return 0;
}
/* Table-driven Water Temple interior environment and door lifecycle. Builds mode-selected multipart geometry
 * and reacts to interior transitions, Open the Water Gate, Round Cog, darkness, and Great Temple cutscenes. */
void f_UpdateWaterTempleInteriorEnvironmentActor(u8 *a)
{
    s16 *d;
    s32 i;
    u8 *g;

    switch (a[4]) {
    case 0:
        a[8] = D_8014595C[a[3]][0];
        if (g_FreeModelPartCount < a[8]) {
            a[4] = 3;
            break;
        }
        a[9] = a[8];
        a[4]++;
        a[0xD] = 0;
        a[0xB] = 0;
        S16_AT(a, 0x54) = 0;
        S16_AT(a, 0x58) = 0;
        d = D_80145934[a[3]];
        for (i = 0; i < a[8]; i++) {
            PT(a, i) = f_AllocateActorModelPart();
            S16_AT(PT(a, i), 6) = *d++;
            S16_AT(PT(a, i), 0) = *d++;
            S16_AT(PT(a, i), 2) = *d++;
            S16_AT(PT(a, i), 4) = *d++;
            S16_AT(PT(a, i), 8) = *d++;
            S16_AT(PT(a, i), 0xA) = *d++;
            S16_AT(PT(a, i), 0xC) = *d++;
            f_SetActorPartModel(PT(a, i), 0xC, *d++);
        }
        a[0xBF] = 1;
        switch (a[3]) {
        case 0:
            S16_AT(a, 0x56) = 0x2CC;
            a[0x46] = 1;
            break;
        case 1:
            S16_AT(a, 0x56) = -0x127;
            a[0x46] = 1;
            break;
        case 2:
            g = (u8 *)&g_GameState;
            if (g[0x6F] != 0xFF) {
                f_SetActorPartModel(PT(a, 3), 0xC, 0x74);
            }
            if (g[0x1CA] >= 5) {
                S32_AT(PT(a, 2), 0x40) = 0;
            }
            if (g[0x1CF] & 0x10) {
                S16_AT(PT(a, 4), 2) = -0x2DC;
                a[6] = 0xA;
            }
            S16_AT(a, 0x56) = 0x127;
            a[0x46] = 1;
            break;
        case 3:
        case 4:
            a[0x46] = 1;
            S16_AT(a, 0x56) = 0;
            break;
        case 5:
            a[0x46] = 0;
            S16_AT(a, 0x56) = 0x400;
            break;
        case 6:
            S16_AT(a, 0x56) = -0x2D8;
            a[0xBF] = 0;
            break;
        case 7:
        case 8:
            S16_AT(a, 0x56) = 0;
            a[0xBF] = 0;
            break;
        case 9:
            S16_AT(a, 0x56) = 0x127;
            if (D_800BFA43 >= 7) {
                a[8] = 1;
                a[5] = 0xA;
            }
            a[0xBF] = 0;
            break;
        }
        break;
    case 1:
        switch (a[3]) {
        case 0:
            DOORSEQ(a)
            break;
        case 1:
            DOORSEQ(a)
            break;
        case 2:
            func_80125D88(a);
            break;
        case 3:
            DOORSEQ(a)
            if (g_EventTooDarkToSee == 0xFF) {
                a[1] = 1;
                f_UpdateActorUnscaledModelTransforms(a);
            }
            return;
        case 4:
            DOORSEQ(a)
            break;
        case 5:
            DOORSEQ(a)
            break;
        case 6:
        case 7:
            break;
        case 8:
            switch (a[5]) {
            case 0:
                if (g_EventOtherSideOfTheWaterfall == 0xFF) {
                    a[5] = 2;
                } else {
                    a[5] = 1;
                }
                break;
            case 1:
                if (Talk6090(a)) {
                    a[5]++;
                }
                break;
            case 2:
                break;
            }
            break;
        case 9:
            func_80125F6C(a);
            break;
        }
        a[1] = 1;
        f_UpdateActorUnscaledModelTransforms(a);
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void func_801267D4(u8 *a)
{
    s32 s = a[5];
    s32 r;

    switch (s) {
    case 0:
        if (g_EventOtherSideOfTheWaterfall == 0xFF) {
            a[5] = 2;
        } else {
            a[5] = 1;
        }
        break;
    case 1:
        switch (a[6]) {
        case 0:
            if (g_InteriorTransitionGate != 0) {
                r = 0;
                goto done;
            }
            a[6] = s;
            f_BeginScriptedInteractionAudio(1, 2);
            f_InitializeActorScript(a, 0, D_8014597C);
            a[0x70] = s;
            break;
        case 1:
            f_RunActorScriptInterpreter(a);
            if (a[0x70] != 0xFF) {
                r = 0;
                goto done;
            }
            a[6] = 0;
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
            a[5]++;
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
s32 f_AppendWaterTempleActorModelPart(u8 *a0, u16 *src, s32 n, s32 d, s32 e)
{
    s16 buf[7];
    u8 *a = a0;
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
    PART(a) = f_AllocateActorModelPart();
    *(s16 *)(PART(a) + 6) = buf[0];
    *(s16 *)(PART(a) + 0) = buf[1];
    *(s16 *)(PART(a) + 2) = buf[2];
    *(s16 *)(PART(a) + 4) = buf[3];
    *(s16 *)(PART(a) + 8) = buf[4];
    *(s16 *)(PART(a) + 0xA) = buf[5];
    *(s16 *)(PART(a) + 0xC) = buf[6];
    *(s16 *)(PART(a) + 0x38) = 0x1000;
    *(s16 *)(PART(a) + 0x3A) = 0x1000;
    *(s16 *)(PART(a) + 0x3C) = 0x1000;
    f_SetActorPartModel(PART(a), d, e);
    a[8]++;
    a[9]++;
    return 0;
}

extern u8 D_800BFA3B;
extern s32 g_CurrentScriptActor_s8Array;
/* Runs quest-prop mode 6 through GiantFishCutscene states 0x10-0x12. It initializes diagonal motion, starts
 * the linked script actor and Tomba animations at the first threshold, and moves the prop to zero before
 * advancing the cutscene. */
void f_RunGiantFishCutsceneMode6Motion(u8 *a)
{
    switch (a[5]) {
    case 0:
        if (D_800BFA3B == 0x10) {
            *(s16 *)(a + 0x48) = rcos(0x52E) >> 4;
            *(s16 *)(a + 0x4C) = rsin(-0x52E) >> 4;
            *(s16 *)(a + 0x44) = 0xC00;
            a[5]++;
        }
        break;
    case 1:
        if (*(s16 *)(a + 0x36) < 0x640) {
            f_SetActorAnimation(g_CurrentScriptActor_s8Array, 4, 4);
            f_StartTombaScriptedAnimation(g_Tomba, 0xB4, 4);
            a[5]++;
        }
    case 2:
        a[1] = 1;
        func_80041A1C(a, 1);
        if (*(s16 *)(a + 0x36) < 0x44C) {
            D_800BFA3B = 0x11;
            a[5]++;
        }
        break;
    case 3:
        a[1] = 1;
        func_80041A1C(a, 1);
        if (*(s16 *)(a + 0x2E) <= 0 || *(s16 *)(a + 0x36) <= 0) {
            *(s16 *)(a + 0x36) = 0;
            *(s16 *)(a + 0x2E) = 0;
            D_800BFA3B = 0x12;
            a[5] = 0xA;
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
        a[1] = 1;
        break;
    }
    if (a[1] != 0) {
        f_UpdateActorUnscaledModelTransforms(a);
    }
}

/* Runs quest-prop mode 7 through GiantFishCutscene states 0x0C-0x0F. It raises the prop to its fixed height,
 * waits across cutscene phases, retires it at state 0x0F, and emits four periodic effect groups while active. */
void f_RunGiantFishCutsceneMode7Motion(u8 *a) {
    s16 v[3];
    s32 st = a[5];
    switch (st) {
    case 0:
        if (D_800BFA3B == 0xC) {
            a[5] = 1;
        }
        break;
    case 1:
        *(s16 *)(a + 0x32) += 0x10;
        if (*(s16 *)(a + 0x32) >= 0x27B) {
            D_800BFA3B = 0xD;
            *(s16 *)(a + 0x32) = 0x27B;
            a[5]++;
        }
        break;
    case 2:
        if (D_800BFA3B == 0xE) {
            a[5] = 3;
        }
        break;
    case 3:
        if (D_800BFA3B != 0xF) {
            *(s16 *)(a + 0x32) += 0x10;
        } else {
            a[4] = st;
        }
        break;
    }
    if (a[5] != 0 && (*(u16 *)g_FrameCounter & 7) == 0) {
        v[1] = -0x2138;
        v[0] = 0x31F2;
        v[2] = 0x1E4A;
        func_8011BD98(5, v, 2);
        v[0] = 0x3515;
        v[2] = 0x1CBA;
        func_8011BD98(5, v, 2);
        v[0] = 0x3062;
        v[2] = 0x1B27;
        func_8011BD98(5, v, 2);
        v[0] = 0x3385;
        v[2] = 0x1997;
        func_8011BD98(5, v, 2);
    }
    a[1] = 1;
    f_UpdateActorUnscaledModelTransforms(a);
}

extern s32 g_Travelling;
extern u8 D_800BFB22;
/* Runs the Taboo Fruit pedestal interaction: locks presentation state, emits effects, moves Tomba, spawns the
 * fruit reward actor, waits for ownership, updates Taboo Fruit, and restores control.\n\nEvent ownership
 * atlas: completes 0x72 Taboo Fruit. */
void f_RunTabooFruitPedestalSequence(u8 *a)
{
    u8 *g = g_Tomba;
    s16 v[6];
    u8 *e;

    switch (a[5]) {
    case 0:
        if (!(g_Travelling & 0x3000)) {
            u8 *g2 = g_Tomba;
            switch (a[6]) {
            case 0:
                if (g2[0x29] != 0 && a[0x5F] != 0) {
                    f_QueueResourceMessage(0x51, 0x41);
                    a[6]++;
                }
                break;
            case 1:
                if (g2[0x29] == 0 && a[0x5F] == 0) {
                    a[6] = 0;
                }
                break;
            }
        } else if (g[0x29] != 0 && a[0x5F] != 0) {
            a[0] = 2;
            a[5]++;
            g_ScriptedInteractionMode = 2;
            g[4] = 4;
            g[5] = 0x21;
            g[6] = 0;
            f_SetTombaAnimationIfChanged(g, 2, 4);
        }
        break;
    case 1:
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
    case 2:
        if (--S16_AT(a, 0x40) == -1) {
            S16_AT(a, 0x40) = 8;
            a[5]++;
        }
        S32_AT(g, 0x2C) += S16_AT(g, 0x48) * S16_AT(a, 0x44);
        S32_AT(g, 0x34) += S16_AT(g, 0x4C) * S16_AT(a, 0x44);
        if (S16_AT(a, 0x44) < 0x1000) {
            S16_AT(a, 0x44) += 0xF0;
        }
        break;
    case 3:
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
    case 4:
        if (--S16_AT(a, 0x40) == -1) {
            S16_AT(a, 0x40) = 4;
            a[5]++;
            S32_AT(S32_AT(a, 0xC0), 0x40) = 0;
            U8_AT(S32_AT(a, 0x10), 4) = 2;
            U8_AT(S32_AT(a, 0x10), 5) = 0;
        }
        break;
    case 5:
        if (--S16_AT(a, 0x40) == -1) {
            S16_AT(a, 0x40) = 8;
            a[5]++;
            e = f_AllocateActor(a, 0, 5, 4);
            if (e != 0) {
                S32_AT(e, 0x1C) = (s32)D_8004C930;
                S16_AT(e, 0x2E) = S16_AT(a, 0x2E);
                S16_AT(e, 0x32) = S16_AT(a, 0x32) - S16_AT(a, 0x84) / 2;
                S16_AT(e, 0x36) = S16_AT(a, 0x36);
                e[3] = 0x27;
            }
        }
        break;
    case 6:
        if (D_800BFB22 != 0) {
            a[5]++;
            f_UpdateEvent(0x72);
            U8_AT(S32_AT(a, 0x10), 4) = 3;
        }
        break;
    case 7:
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
void f_RunRaftGuyCutscenePropDeparture(u8 *a) {
    s16 ang;

    switch (a[5]) {
    case 0:
        f_TestAndQueueActorForRender(a);
        if (D_800BFA42 != 0x81) break;
        S16_AT(a, 0x2E) = 0x3280;
        S16_AT(a, 0x32) = -0x1380;
        S16_AT(a, 0x36) = 0x1100;
        S16_AT(a, 0x58) = 0;
        S16_AT(a, 0x54) = 0;
        S16_AT(a, 0x56) = 0x51C;
        a[5]++;
        break;
    case 1:
        a[1] = 1;
        if (D_800BFA42 == 0x84) {
            a[5]++;
        }
        if ((g_FrameCounter_u16 & 7) == 0) {
            S16_AT(a, 0x32) -= 0x1E;
            f_SpawnTransientEffectAtFixedPosition(0x90A, a + 0x2C, -0x14);
            S16_AT(a, 0x32) += 0x1E;
        }
        break;
    case 2:
        a[1] = 1;
        ang = -ratan2((s16)(0x11D7 - U16_AT(a, 0x36)), (s16)(0x30D4 - U16_AT(a, 0x2E)));
        S16_AT(a, 0x48) = rcos(ang) >> 4;
        S16_AT(a, 0x4C) = -rsin(ang) >> 4;
        S16_AT(a, 0x44) = 0x800;
        a[5]++;
        break;
    case 3:
        a[1] = 1;
        S32_AT(a, 0x2C) += S16_AT(a, 0x48) * S16_AT(a, 0x44);
        S32_AT(a, 0x34) += S16_AT(a, 0x4C) * S16_AT(a, 0x44);
        if (S16_AT(a, 0x2E) <= 0x30D4) {
            a[4] = 3;
        }
        break;
    }
    if (a[1] != 0) {
        f_UpdateActorUnscaledModelTransforms(a);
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
static inline s32 f40_fade(u8 *a) {
    s32 c;

    switch (a[6]) {
    case 0:
        S16_AT(a, 0x40) += 8;
        if (S16_AT(a, 0x40) >= 0x100) {
            S16_AT(a, 0x40) = 0xFF;
            a[6]++;
        }
        break;
    case 1:
        if (D_800BFA50 == 0x15) a[6] = 2;
        break;
    case 2:
        S16_AT(a, 0x40) -= 8;
        if (S16_AT(a, 0x40) <= 0) return 1;
        break;
    }
    c = a[0x40];
    f_DrawFullscreenOverlay((c << 16) | (c << 8) | c, 1, 4);
    return 0;
}
/* Runs the mode-0x1A Too Dark to See reveal: delays and moves the attached prop, spawns effect variants 0-19
 * in timed waves, advances cutscene states 0x0A and 0x16, animates a one-row VRAM strip, and fades the screen
 * to black before retiring. */
void f_RunTooDarkToSeeRevealSequence(u8 *a) {
    u8 *t = g_Tomba;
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
        f_PositionActorFromModelParts(a, 0, S32_AT(t, 0xDC), S32_AT(t, 0xD0), 0);
        S16_AT(a, 0x36) += 0x14;
        if (--S16_AT(a, 0x40) == -1) a[5]++;
        break;
    case 3:
        f_PositionActorFromModelParts(a, 0, S32_AT(t, 0xDC), S32_AT(t, 0xD0), 0);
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
void func_8011973C();
extern u16 D_1F8000E2;
extern u8 D_800BFA30;
static inline void func_80128C78_inl(u8 *p)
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
static inline void func_80128E30_inl(u8 *p)
{
    f_InitializeSinglePartActorModel(p, 0xC, 0x20);
    if (g_EventWakeUpTheGiantFish == 0xFF) {
        p[5] = 10;
    } else {
        *(s16 *)(p + 0x2E) = 0x3FC;
        *(s16 *)(p + 0x36) = 0x7F0;
    }
}
static inline void func_80128F08_inl(u8 *a)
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
static inline void func_80128FA4_inl(u8 *p)
{
    f_InitializeSinglePartActorModel(p, 0xC, 0x1F);
    f_UpdateActorUnscaledModelTransforms(p);
    if (g_EventOpenTheWaterGate == 0xFF) {
        p[5] = 1;
    }
}
static inline void func_801290DC_inl(void *arg0) {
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
static inline void func_8012920C_inl(u8 *p)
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
static inline void func_80129300_inl(u8 *p)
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
static inline void func_801293B0_inl(u8 *p)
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
static inline void func_80129424_inl(u8 *a)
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
static inline void func_801295C4_inl(u8 *a) {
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
static inline void func_80129960_inl(void *arg0) {
    S8_AT(arg0, 0xB) = 0x20;
    M2C_FIELD(arg0, M2C_UNK **, 0x18) = &func_8011973C;
    S16_AT(arg0, 0x2E) = 0x3053;
    S16_AT(arg0, 0x32) = -0x1116;
    S16_AT(arg0, 0x36) = 0x17C3;
    S16_AT(arg0, 0x84) = 0xC8;
    S16_AT(arg0, 0x80) = 0;
    S16_AT(arg0, 0x82) = 0;
    S16_AT(arg0, 0x86) = 0x190;
}
static inline void func_801299A8_inl(u8 *a)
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
static inline void func_80129B40_inl(void *arg0) {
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
        switch (a[3]) {
        case 0:
        case 1:
        case 2:
        case 3:
            f_InitializeSinglePartActorModel(a, 0xC, D_801459AC[a[3]]);
            f_UpdateActorUnscaledModelTransforms(a);
            break;
        case 4:
            func_80128C78_inl(a);
            break;
        case 5:
            func_80128D60_inl(a);
            break;
        case 6:
            func_80128E30_inl(a);
            break;
        case 7:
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
            func_80128FA4_inl(a);
            break;
        case 10:
            func_801290DC_inl(a);
            break;
        case 11:
            func_8012920C_inl(a);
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
            func_80129300_inl(a);
            break;
        case 17:
            func_801293B0_inl(a);
            break;
        case 18:
            func_801297E8_inl(a, 0xC);
            break;
        case 19:
            func_801295C4_inl(a);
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
            if (D_800BFA42 != 0) {
                a[4] = 3;
            } else {
                f_InitializeSinglePartActorModel(a, 0xC, 0x6C);
            }
            break;
        case 24:
            func_80129960_inl(a);
            break;
        case 25:
            f_InitializeTooDarkToSeeBarrierProp(a);
            break;
        case 26:
            f_InitializeTooDarkToSeeRevealProp(a);
            break;
        case 27:
            func_80129B40_inl(a);
            break;
        }
        break;
    case 1:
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
            func_80128F08_inl(a);
            break;
        case 9:
            switch (a[5]) {
            case 0:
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
            func_80129424_inl(a);
            break;
        case 18:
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
            func_801299A8_inl(a);
            break;
        case 25:
            g = (u8 *)&g_GameState;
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

void func_80128BF8(u8 *p)
{
    f_InitializeSinglePartActorModel(p, 0xC, D_801459AC[p[3]]);
    f_UpdateActorUnscaledModelTransforms(p);
}

s32 f_TestAndQueueActorForRenderWithYOffset(void *, s16);
s32 func_80128C40(u8 *a0)
{
    return f_TestAndQueueActorForRenderWithYOffset(a0, D_1F8000E2 - *(u16 *)(a0 + 0x32));
}

void func_80128C78(u8 *p)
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

s32 func_80128CE4(u8 *a0)
{
    return f_TestAndQueueActorForRenderWithYOffset(a0, D_1F8000E2 - *(u16 *)(a0 + 0x32));
}

void f_UpdateWaterTempleQuestPropActor();
u8 *func_80128D1C(void *a0)
{
    u8 *r = f_AllocateActor(a0, 0x80, 3, 0x10);

    if (r) {
        *(void **)(r + 0x1C) = f_UpdateWaterTempleQuestPropActor;
        r[3] = 5;
    }
    return r;
}

void func_80128D60(u8 *p)
{
    *(s32 *)(p + 0x3C) = g_FileTableEntry10;
    f_StartActorTimedFrameSequence(p, D_801486EC, 0x9);
    p[0xB] = 0x10;
    *(s16 *)(p + 0x5C) = 0;
    *(s16 *)(p + 0x5A) = 0;
    p[0x47] = 0;
    p[8] = 0xF0;
}

void func_80128DB8(void *arg0) {
    void *temp_v1;

    temp_v1 = VOIDP_AT(arg0, 0x10);
    if (D_800BFA4E == 1) {
        f_AddItemWithMessage(0x54, 1);
        f_DespawnGrabbedItem(arg0);
        S8_AT(arg0, 4) = 3;
        return;
    }
    f_PositionActorFromModelParts(arg0, 0, S32_AT(temp_v1, 0xD8), S32_AT(temp_v1, 0xCC), 0);
    S8_AT(arg0, 1) = 1;
}

void func_80128E30(u8 *p)
{
    f_InitializeSinglePartActorModel(p, 0xC, 0x20);
    if (g_EventWakeUpTheGiantFish == 0xFF) {
        p[5] = 10;
    } else {
        *(s16 *)(p + 0x2E) = 0x3FC;
        *(s16 *)(p + 0x36) = 0x7F0;
    }
}

void func_80128E88(u8 *p)
{
    if (g_EventWakeUpTheGiantFish == 0xFF) {
        p[4] = 3;
    } else {
        f_InitializeSinglePartActorModel(p, 0xC, 0x21);
    }
}

void func_80128EC8(u8 *p)
{
    if (g_EventWakeUpTheGiantFish == 0xFF) {
        p[4] = 3;
    } else {
        f_InitializeSinglePartActorModel(p, 0xC, 0x22);
    }
}

void func_80128F08(u8 *a)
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

void func_80128FA4(u8 *p)
{
    f_InitializeSinglePartActorModel(p, 0xC, 0x1F);
    f_UpdateActorUnscaledModelTransforms(p);
    if (g_EventOpenTheWaterGate == 0xFF) {
        p[5] = 1;
    }
}

void func_80128FF0(u8 *p)
{
    switch (p[5]) {
    case 0:
        if (D_800BFA3A >= 0xB) {
            p[5] = 1;
        }
        break;
    case 1:
        p[1] = 1;
        f_UpdateActorUnscaledModelTransforms(p);
        break;
    }
}

void D_8004C930();
u8 *func_80129050(u8 *a) {
    u8 *p = f_AllocateActor(a, 0, 5, 4);

    if (p != NULL) {
        VOIDP_AT(p, 0x1C) = D_8004C930;
        S16_AT(p, 0x2E) = U16_AT(a, 0x2E);
        S16_AT(p, 0x32) = U16_AT(a, 0x32) - S16_AT(a, 0x84) / 2;
        S16_AT(p, 0x36) = U16_AT(a, 0x36);
        p[3] = 39;
    }
    return p;
}

void func_801290DC(void *arg0) {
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
    U16_AT(arg0, 0x60) = (u16) *(u16 *)0x1F8001A0;
    f_UpdateActorUnscaledModelTransforms(arg0);
    S32_AT(arg0, 0x10) = f_SpawnTransientEffectAtFixedPosition(0x90B, arg0 + 0x2C, -0x20);
}

u8 *func_801291BC(void *a0)
{
    u8 *r = f_AllocateActor(a0, 1, 3, 0x10);

    if (r) {
        *(void **)(r + 0x1C) = f_UpdateWaterTempleQuestPropActor;
        r[3] = 0xB;
        r[0x28] |= 0x80;
    }
    return r;
}

void func_8012920C(u8 *p)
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

void func_80129268(void *arg0) {
    if (g_InsideWeaponlessInterior == 0) {
        S8_AT(arg0, 4) = 3;
        return;
    }
    if (f_TestAndQueueActorForRender(arg0) != 0) {
        f_UpdateActorUnscaledModelTransforms(arg0);
    }
}

void func_801292B8(void *a)
{
    if (f_InitializeSinglePartActorModel(a, 0xC, 0x2B) == 0) {
        f_UpdateActorUnscaledModelTransforms(a);
    }
}

void func_801292F4(void *arg0) {
    S8_AT(arg0, 1) = 1;
}

void func_80129300(u8 *p)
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

void func_80129374(void) {
    f_TestAndQueueActorForRender();
}

void func_80129394(void *arg0) {
    S16_AT(arg0, 0x2E) = 0x40C9;
    S16_AT(arg0, 0x32) = -0xEB8;
    S16_AT(arg0, 0x36) = 0x10ED;
}

void func_801293B0(u8 *p)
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

void func_80129424(u8 *a)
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

void func_801294B4(s16 a0)
{
    u8 *r = f_AllocateActor(0, 0, 3, 0x10);

    if (r) {
        *(void **)(r + 0x1C) = f_UpdateWaterTempleQuestPropActor;
        r[3] = 0x12;
        *(s16 *)(r + 0x60) = a0;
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
void func_80129508(u8 *p)
{
    *(s32 *)(p + 0x3C) = g_FileTableEntry10;
    f_StartActorTimedFrameSequence(p, D_801486EC, 0xC);
    p[0xD] = 0;
    *(s16 *)(p + 0x5C) = 0;
    p[0xB] = 0x10;
    *(s16 *)(p + 0x5A) = 0;
    p[0x47] = 0;
}

void func_8012955C(void *arg0) {
    if (((s32) D_800BFA32 >> S16_AT(arg0, 0x60)) & 1) {
        S8_AT(arg0, 4) = 3;
        return;
    }
    S8_AT(arg0, 1) = 1;
    f_UpdateUsedItemAttachmentPresentation(arg0);
    U16_AT(arg0, 0x2E) = (u16) (U16_AT(arg0, 0x2E) + 0x20);
}

void func_801295C4(u8 *a) {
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

/* Allocates the companion actor used by the Round Cog gate sequence, configures it as Water Temple quest-prop
 * mode 0x14, links it back to the gate, and initializes its local position. */
u8 *f_SpawnRoundCogGateLinkedProp(void *a0)
{
    u8 *r = f_AllocateActor(a0, 1, 3, 0x10);

    if (r == 0) {
        return 0;
    }
    r[3] = 0x14;
    *(void **)(r + 0x1C) = f_UpdateWaterTempleQuestPropActor;
    *(void **)(r + 0x10) = a0;
    *(s16 *)(r + 0x36) = 0;
    *(s16 *)(r + 0x2E) = 0;
    *(s16 *)(r + 0x32) = 0x140;
    return r;
}

void func_801296A0(u8 *p)
{
    if (f_InitializeSinglePartActorModel(p, 0xC, 0x6E) == 0) {
        *(s16 *)(p + 0x58) = 0;
        *(s16 *)(p + 0x56) = 0;
        *(s16 *)(p + 0x54) = 0;
    }
}

void func_801296E0(void *arg0) {
    if (D_800BFA3A == 0xB) {
        S8_AT(arg0, 4) = 3;
        return;
    }
    S8_AT(arg0, 1) = 1;
    f_UpdateActorUnscaledModelTransforms();
}

void func_80129720(u8 *a)
{
    if (f_InitializeSinglePartActorModel(a, 0xC, 0x6D) == 0) {
        *(s16 *)(a + 0x58) = 0;
        *(s16 *)(a + 0x56) = 0;
        *(s16 *)(a + 0x54) = 0;
    }
}

void func_80129760(void *arg0) {
    S8_AT(arg0, 1) = 1;
    f_UpdateActorUnscaledModelTransforms();
}

u8 *func_80129784(void *a0)
{
    u8 *r = f_AllocateActor(0, 0, 3, 0x10);

    if (r) {
        *(void **)(r + 0x1C) = f_UpdateWaterTempleQuestPropActor;
        *(void **)(r + 0x10) = a0;
        r[3] = 0x16;
        r[0x28] |= 0x80;
    }
    return r;
}

void func_801297E8(u8 *p)
{
    *(s32 *)(p + 0x3C) = g_FileTableEntry10;
    f_StartActorTimedFrameSequence(p, D_801486EC, 5);
    p[0xD] = 0;
    *(s16 *)(p + 0x5C) = 0;
    p[0xB] = 0x10;
    *(s16 *)(p + 0x5A) = 0;
    p[0x47] = 0;
}

void func_8012983C(u8 *a) {
    u8 *e;
    u8 *g;

    a[1] = 1;
    switch (a[5]) {
    case 0:
        g = g_Tomba;
        f_PositionActorFromModelParts(a, 0, PTR_AT(g, 0xDC), PTR_AT(g, 0xD0), 0);
        break;
    case 1:
        e = PTR_AT(a, 0x10);
        S16_AT(a, 0x2E) = (S32_AT(PTR_AT(e, 0xD0), 0x2C) + S32_AT(PTR_AT(e, 0xDC), 0x2C)) / 2;
        S16_AT(a, 0x32) = (S32_AT(PTR_AT(e, 0xD0), 0x30) + S32_AT(PTR_AT(e, 0xDC), 0x30)) / 2 - 0x28;
        S16_AT(a, 0x36) = (S32_AT(PTR_AT(e, 0xD0), 0x34) + S32_AT(PTR_AT(e, 0xDC), 0x34)) / 2;
        break;
    case 2:
        break;
    }
}

void func_80129924(u8 *p)
{
    if (D_800BFA42) {
        p[4] = 3;
    } else {
        f_InitializeSinglePartActorModel(p, 0xC, 0x6C);
    }
}

void func_80129960(void *arg0) {
    S8_AT(arg0, 0xB) = 0x20;
    M2C_FIELD(arg0, M2C_UNK **, 0x18) = &func_8011973C;
    S16_AT(arg0, 0x2E) = 0x3053;
    S16_AT(arg0, 0x32) = -0x1116;
    S16_AT(arg0, 0x36) = 0x17C3;
    S16_AT(arg0, 0x84) = 0xC8;
    S16_AT(arg0, 0x80) = 0;
    S16_AT(arg0, 0x82) = 0;
    S16_AT(arg0, 0x86) = 0x190;
}

void func_801299A8(u8 *a)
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

void func_80129A5C(u8 *a)
{
    u8 *g = (u8 *)&g_GameState;

    if (g[0xB2] != 0xFF) {
        return;
    }
    switch (a[5]) {
    case 0:
        if (g[0x1E0] >= 0x1E) {
            a[5] = 1;
            f_PlaySoundEffect(0x1A, 0x1B, 0);
        }
        break;
    case 1:
        *(s16 *)(*(u8 **)(a + 0xC4) + 8) -= 0x40;
        if (*(s16 *)(*(u8 **)(a + 0xC4) + 8) < -0x6FF) {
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

void func_80129B40(void *arg0) {
    S8_AT(arg0, 0) = 1;
    S16_AT(arg0, 0x80) = 0x40;
    S16_AT(arg0, 0x82) = 0x80;
    S16_AT(arg0, 0x84) = 0x190;
    S16_AT(arg0, 0x86) = 0x320;
}

void func_80129B6C(void *arg0) {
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
u32 *func_80129BAC(u32 *f, u32 *ot, s32 n, s32 dp)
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
                    T2_stsz1(&D_1F800084);
                    T2_stsz2(&D_1F800088);
                    T2_stsz3(&D_1F80008C_s32);
                    mode = (c >> 24) & 3;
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
                    if ((u32)(*otz - 4) >= 0x7FC) {
                        *otz = -1;
                    }
                    if (*otz >= 0) {
                        p->uv2 = ((u16 *)f)[0x11];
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
u32 *func_8012A06C(u32 *f, u32 *ot, s32 n, s32 dp)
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
                        T2_stsz0(&D_1F800084);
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
void func_8012A638(RECT16 *a) {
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
u32 *func_80140FBC();
void func_8012A7CC(u8 *a)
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
            func_8012A06C(func_80129BAC(m + 1, ot, w & 0xFFFF, 0), ot, w >> 16, 0);
        }
    } else {
        end = (u16 *)(a + 0x10 + a[6] * 2);
        tbl = *(u32 **)(a + 0xC);
        ot_f = g_RenderOrderingTables;
        for (; i < end; i++) {
            m_f = tbl + *i;
            w_f = *m_f;
            m_f = func_80140FBC(m_f + 1, ot_f, w_f & 0xFF);
            w_f >>= 16;
            f_UpdateWaterTempleRaftNpcActor(m_f, ot_f, w_f & 0xFF);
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
void func_8012A9DC(u32 *a0, void *a1)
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
        func_8012A06C(func_80129BAC(a0, a1, w & 0xFFFF, s0), a1, w >> 16, s0);
    } else {
        w = *s1;
        f_UpdateWaterTempleRaftNpcActor(func_80140FBC(a0, a1, w & 0xFFFF), a1, w >> 16);
    }
}

extern S8 D_80145A70[];
void func_8012AADC(void)
{
    u32 i;

    if (g_TimeStopped) {
        for (i = 0; i < 6; i++) {
            func_8012A638(&D_80145A70[i]);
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
void func_8012AEC0(u8 *a, s32 *p0, s32 *p1, s32 *p2);
void func_8012AB30(u8 *a)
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
    func_8012AEC0(a, &v0, &v1, &v2);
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
void func_8012AEC0(u8 *a, s32 *p0, s32 *p1, s32 *p2) {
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

void func_8012B3E8(u8 *a)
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
        switch (a[5]) {
        case 0:
            if (D_800BFA4E == 10) {
                a[5] = 2;
                a[6] = 0;
                *(s16 *)(a + 0x40) = rand() & 0xF;
                break;
            }
            switch (a[6]) {
            case 0:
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
            if (g_ScriptedInteractionMode == 0) {
                g_NishikiWingCutscene = 0x81;
                f_UpdateEvent(0x40);
                a[5] = 0;
            }
            break;
        case 2:
            f_AdvanceActorSkeletalAnimation(a);
            switch (a[6]) {
            case 0:
                if (--*(s16 *)(a + 0x40) > 0) {
                    break;
                }
                f_StartActorSkeletalAnimationBlend(a, D_80149D08, 0, 4);
                a[6]++;
                break;
            case 1:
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
            case 3:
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
u8 *f_SpawnLastEvilPigAccessActorFromTable(u8 *a, s32 i)
{
    Entry10 *t = D_80145AA0;
    Entry10 *e = &t[i];
    u8 *p;

    if (f_TestWorldOrOtherPickupCollectedBit(e->id, 1)) {
        return NULL;
    }
    p = f_AllocateActor(a, 2, 2, 8);
    if (p != NULL) {
        *(void **)(p + 0x1C) = f_UpdateLastEvilPigAccessActor;
        p[0x5E] = 0;
        *(s16 *)(p + 0xE) = e->id;
        p[3] = e->k;
        *(s16 *)(p + 0x68) = e->v6;
        *(s16 *)(p + 0x60) = e->v8;
        if (*(s16 *)(p + 0x68) == 0) {
            *(s16 *)(p + 0x62) = 1;
        } else {
            *(s16 *)(p + 0x62) = 4;
        }
        *(s16 *)(p + 0x64) = 2;
        p[0x2A] = 0;
        return p;
    }
    return NULL;
}

extern u8 g_RedKeyItem;
static inline void EvilTalk(u8 *a)
{
    u8 *g = g_SceneState;

    if (g[0xE] != 0 && g[0xF] == S16_AT(a, 0x6A)) {
        if (a[0x28] & 0x80) {
            a[1] = 1;
            f_QueueClass2Or9ActorForRender(a);
            f_UpdateActorUnscaledModelTransforms(a);
        }
    } else if (!(a[0x28] & 0x80) && f_TestAndQueueActorForRender(a) != 0) {
        f_UpdateActorUnscaledModelTransforms(a);
    }
}
/* Interior-aware access actor using the shared grabbed-object lifecycle; its Red Key branch starts Capture
 * the Last Evil Pig.\n\nEvent ownership atlas: starts 0x38 A Red Treasure Chest. */
void f_UpdateLastEvilPigAccessActor(u8 *a)
{
    switch (a[4]) {
    case 0:
        if (func_80040410(a, a[3]) != 0) {
            S16_AT(a, 0x80) = 0x40;
            S16_AT(a, 0x82) = 0x80;
            a[4] = 1;
            a[0] = 1;
            S16_AT(a, 0x84) = 0x96;
            S16_AT(a, 0x86) = 0x96;
            a[0x46] = 0;
            a[0x29] = 0;
            a[0x2B] = 0;
            a[0x5F] = 0;
            a[0x5E] = 1;
        }
        break;
    case 1:
        switch (a[5]) {
        case 0:
            func_8003FD10(a);
            break;
        case 1:
            func_8003FED8(a);
            break;
        case 2:
            f_UpdatePersistentChestOpeningAndSpawnDrop(a);
            break;
        case 3:
            func_8004022C(a);
            break;
        case 4:
            func_80040390(a);
            break;
        }
        EvilTalk(a);
        a[0x29] = 0;
        a[0x5F] = 0;
        break;
    case 2:
        switch (a[5]) {
        case 0:
            break;
        case 1:
            if (a[3] == 0 && g_RedKeyItem == 0) {
                f_StartEvent(0x38);
            }
            break;
        case 2:
            func_8003FE00(a);
            break;
        case 3:
            func_8003FED8(a);
            break;
        case 4:
            break;
        }
        EvilTalk(a);
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

extern u8 D_80145AAC[];
extern u8 D_8001B4DC[];
extern u8 D_800A3D18[];
extern u8 D_80145B34[];
extern u8 D_800A3CF0[];
extern u8 D_80145B24[];
void func_8012BC44(u8 *a)
{
    u8 *g;

    switch (a[4]) {
    case 0:
        g = g_FileTable;
        if (f_InitializeMultiPartActorModel(a, 0xF, *(s32 *)(g + 0x3C), D_80145AAC) != 0) {
            break;
        }
        *(s32 *)(a + 0x3C) = *(s32 *)(g + 0x8C);
        f_InitializeActorScript(a, D_8001B4DC, D_800A3D18);
        a[0x7B] = 5;
        *(s16 *)(a + 0xB8) = 0x800;
        a[0] = 9;
        *(s16 *)(a + 0x80) = 0x5A;
        *(s16 *)(a + 0x82) = 0xB4;
        *(s16 *)(a + 0x84) = 0x50;
        *(s16 *)(a + 0x86) = 0x90;
        *(s16 *)(a + 0xBA) = 0x800;
        *(s16 *)(a + 0xBC) = 0x800;
        if (!(D_800BFA46 & 0x40)) {
            a[3] = 0;
            *(s16 *)(a + 0x56) = 0x800;
            f_SetActorAnimation(a, 8, 0);
        } else {
            *(s16 *)(a + 0x56) = 0x400;
            *(s16 *)(a + 0x2E) = 0x4661;
            *(s16 *)(a + 0x32) = -0x1B34;
            *(s16 *)(a + 0x36) = 0x10D0;
            f_SetActorAnimation(a, 5, 0);
            a[3] = 1;
        }
        a[0x2B] = 0;
        a[0x29] = 0;
        a[4]++;
        break;
    case 1:
        switch (a[3]) {
        case 0:
            switch (a[5]) {
            case 0:
                f_TestAndQueueActorForRender(a);
                if (D_800BFA46 & 0x40) {
                    f_LoadActorScript(a, D_80145B34);
                    a[0x70] = 2;
                    a[5]++;
                }
                break;
            case 1:
                a[1] = 1;
                f_QueueClass2Or9ActorForRender(a);
                f_RunActorScriptInterpreter(a);
                if (a[0x70] == 0xFF) {
                    a[3] = 1;
                    a[5] = 0;
                }
                break;
            }
            f_AdvanceActorAnimationAndStoreCompletion(a);
            break;
        case 1:
            switch (a[5]) {
            case 0:
                f_TestAndQueueActorForRender(a);
                if (a[0x2B] == 3) {
                    f_BeginScriptedInteractionAudio(1, 3);
                    f_LoadActorScript(a, D_800A3CF0);
                    a[0x70] = 2;
                    a[6] = 0;
                    a[5] = 1;
                }
                break;
            case 1:
                a[1] = 1;
                f_QueueClass2Or9ActorForRender(a);
                f_RunActorScriptInterpreter(a);
                if (a[0x70] == 0xFF) {
                    switch (a[6]) {
                    case 0:
                        a[0x7A] = 0x13;
                        f_LoadActorScript(a, D_80145B24);
                        a[0x70] = 2;
                        a[6] = 1;
                        break;
                    case 1:
                        a[5] = 0;
                        break;
                    }
                }
                break;
            }
            f_AdvanceActorAnimationAndStoreCompletion(a);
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

s32 func_8012BF5C(u8 *a)
{
    s32 s = a[5];

    switch (s) {
    case 0:
        f_TestAndQueueActorForRender(a);
        if (D_800BFA46 & 0x40) {
            f_LoadActorScript(a, D_80145B34);
            a[0x70] = 2;
            a[5]++;
        }
        break;
    case 1:
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            a[3] = 1;
            a[5] = 0;
        }
        break;
    }
    return f_AdvanceActorAnimationAndStoreCompletion(a);
}

void func_8012C018(u8 *a) {
    switch (a[5]) {
    case 0:
        f_TestAndQueueActorForRender(a);
        if (a[0x2B] == 3) {
            f_BeginScriptedInteractionAudio(1, 3);
            f_LoadActorScript(a, D_800A3CF0);
            a[0x70] = 2;
            a[6] = 0;
            a[5] = 1;
        }
        break;
    case 1:
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            switch (a[6]) {
            case 0:
                a[0x7A] = 0x13;
                f_LoadActorScript(a, D_80145B24);
                a[0x70] = 2;
                a[6] = 1;
                break;
            case 1:
                a[5] = 0;
                break;
            }
        }
        break;
    }
    f_AdvanceActorAnimationAndStoreCompletion(a);
}

extern u8 D_80145BC0[];
extern u8 D_80145C50[];
extern u8 D_80145C88[];
extern u8 D_80145D08[];
extern u8 D_80145D50[];
/* Runs Nishiki nest reward mode 0 across the With the Nishiki Bird and Nishiki Bird Servants states. It
 * selects area/event-specific scripts, handles contact dialogue, and retires the terminal nest actor after
 * its final script. */
void f_RunNishikiBirdNestInteraction(u8 *a)
{
    u8 *g;

    switch (a[5]) {
    case 0:
        g = (u8 *)&g_GameState;
        if (g[0x84] == 0xFF) {
            a[5] = 1;
            g[1] = 0x12;
            break;
        }
        switch (a[6]) {
        case 0:
            if (a[0x2B] == 3) {
                a[6] = 1;
                f_BeginScriptedInteractionAudio(1, 3);
            }
            break;
        case 1:
            a[6] = 2;
            if (g[0x84] == 0) {
                f_InitializeActorScript(a, D_8001B4DC, D_80145BC0);
            } else {
                f_InitializeActorScript(a, D_8001B4DC, D_80145C50);
            }
            a[0x70] = 1;
            break;
        case 2:
            f_RunActorScriptInterpreter(a);
            if (a[0x70] == 0xFF) {
                a[6] = 0;
                f_EndScriptedInteractionAudio();
            }
            break;
        }
        break;
    case 1:
        switch (a[6]) {
        case 0:
            if (a[0x2B] == 3) {
                a[6] = 1;
                f_BeginScriptedInteractionAudio(1, 3);
            }
            break;
        case 1:
            a[6] = 2;
            if (g_EventNishikiBirdServants == 0) {
                f_InitializeActorScript(a, D_8001B4DC, D_80145C88);
            } else {
                f_InitializeActorScript(a, D_8001B4DC, D_80145D08);
            }
            a[0x70] = 1;
            break;
        case 2:
            f_RunActorScriptInterpreter(a);
            if (a[0x70] == 0xFF) {
                a[6] = 0;
                f_EndScriptedInteractionAudio();
            }
            break;
        }
        break;
    case 2:
        switch (a[6]) {
        case 0:
            if (a[0x2B] == 3) {
                a[6] = 1;
                f_BeginScriptedInteractionAudio(1, 3);
            }
            break;
        case 1:
            a[6] = 2;
            f_InitializeActorScript(a, D_8001B4DC, D_80145D50);
            a[0x70] = 1;
            break;
        case 2:
            f_RunActorScriptInterpreter(a);
            if (a[0x70] == 0xFF) {
                a[4] = 3;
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
s32 f_RunNishikiBirdServantInteraction(u8 *a) {
    u8 *g;
    s32 n;

    switch (a[6]) {
    case 0:
        if (a[0x2B] == 3) {
            a[6]++;
            f_BeginScriptedInteractionAudio(1, 3);
        }
        break;
    case 1:
        a[6] = 2;
        g = (u8 *)&g_GameState;
        if (g[0x1DE] < 0x28) {
            f_InitializeActorScript(a, D_8001B4DC, D_80145EC0);
        } else {
            f_InitializeActorScript(a, D_8001B4DC, D_80145EE0);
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
                a[0x7A] = 0x13;
                break;
            case 4:
                a[0x7A] = 0x15;
                break;
            default:
                a[0x7A] = 0x14;
                break;
            }
        }
        a[0x70] = 1;
        break;
    case 2:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            f_EndScriptedInteractionAudio();
            a[6] = 0;
            return 1;
        }
        break;
    }
    return 0;
}

extern u8 D_800BFA48;
extern u8 D_80145E80[];
static inline s32 nest_step(u8 *a)
{
    switch (a[6]) {
    case 0:
        if (D_800BFA4E >= 0x1E) {
            a[6] = 1;
        }
        break;
    case 1:
        a[6] = 2;
        f_InitializeActorScript(a, D_8001B4DC, D_80145E80);
        a[0x70] = 1;
        break;
    case 2:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            a[6] = 0;
            f_EndScriptedInteractionAudio();
            return 1;
        }
        break;
    }
    return 0;
}
/* Shared nest and attendant lifecycle selected by Nishiki progress, bird count, current area, and the Nishiki
 * bird events. */
void f_UpdateNishikiBirdNestActor(u8 *a)
{
    u8 *g;
    u8 *st;

    switch (a[4]) {
    case 0:
        g = g_FileTable;
        if (f_InitializeMultiPartActorModel(a, 0xF, *(s32 *)(g + 0x3C), D_80145AAC) != 0) {
            break;
        }
        *(s32 *)(a + 0x3C) = *(s32 *)(g + 0x8C);
        a[0] = 9;
        *(s16 *)(a + 0x80) = 0x3C;
        *(s16 *)(a + 0x82) = 0x78;
        *(s16 *)(a + 0x84) = 0x50;
        *(s16 *)(a + 0x86) = 0x90;
        *(s16 *)(a + 0xB8) = 0x800;
        *(s16 *)(a + 0xBA) = 0x800;
        *(s16 *)(a + 0xBC) = 0x800;
        *(s16 *)(a + 0x54) = 0;
        *(s16 *)(a + 0x58) = 0;
        a[4]++;
        if (a[3] == 0) {
            st = (u8 *)&g_GameState;
            if (st[0x1DE] >= 3) {
                a[5] = 2;
                *(s16 *)(a + 0x56) = 0xD00;
                f_StartActorSkeletalAnimation(a, D_8001B4DC, 6);
            } else {
                a[5] = 0;
                if (st[1] == 0x10 || st[0x84] == 0xFF) {
                    *(s16 *)(a + 0x56) = 0xF00;
                } else {
                    *(s16 *)(a + 0x56) = 0x800;
                }
                f_StartActorSkeletalAnimation(a, D_8001B4DC, 5);
            }
        } else {
            if (D_800BFA48 == 0) {
                f_SetActorPartModel(*(u8 **)(a + 0xEC), 0xF, 0xF);
                f_SetActorPartModel(*(u8 **)(a + 0xF0), 0xF, 0x10);
            } else if (D_800BFA48 == 1) {
                f_SetActorPartModel(*(u8 **)(a + 0xEC), 0xF, 0x13);
                f_SetActorPartModel(*(u8 **)(a + 0xF0), 0xF, 0x14);
            } else {
                f_SetActorPartModel(*(u8 **)(a + 0xEC), 0xF, 0x11);
                f_SetActorPartModel(*(u8 **)(a + 0xF0), 0xF, 0x12);
            }
            if (g_EventNishikiBirdServants != 0xFF) {
                a[5] = 0;
            } else {
                a[5] = 1;
                *(s16 *)(a + 0x2E) = 0x373D;
                *(s16 *)(a + 0x32) = -0x22D0;
                *(s16 *)(a + 0x36) = 0x1784;
            }
            *(s16 *)(a + 0x56) = 0x800;
            f_StartActorSkeletalAnimation(a, D_8001B4DC, 5);
        }
        a[0x2B] = 0;
        a[0x29] = 0;
        break;
    case 1:
        switch (a[3]) {
        case 0:
            f_RunNishikiBirdNestInteraction(a);
            break;
        case 1:
            switch (a[5]) {
            case 0:
                if (nest_step(a)) {
                    a[5]++;
                }
                break;
            case 1:
                f_RunNishikiBirdServantInteraction(a);
                break;
            }
            break;
        }
        f_TestAndQueueActorForRender(a);
        f_AdvanceActorAnimationAndStoreCompletion(a);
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

s32 func_8012C8AC(void *arg0) {
    func_80128D1C(arg0);
    return 1;
}

s32 func_8012C8CC(u8 *p)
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
s32 func_8012C904(void) {
    D_800E807E = 1;
    return 1;
}

s32 func_8012C918(void) {
    D_800E807E = 0;
    return 1;
}

void func_8012C928(u8 *a)
{
    s32 s;
    s32 r;

    switch (a[5]) {
    case 0:
        s = a[6];
        switch (s) {
        case 0:
            if (D_800BFA4E < 30) {
                r = 0;
                goto done;
            }
            a[6] = 1;
            r = 0;
            goto done;
        case 1:
            a[6] = 2;
            f_InitializeActorScript(a, D_8001B4DC, D_80145E80);
            a[0x70] = s;
            break;
        case 2:
            f_RunActorScriptInterpreter(a);
            if (a[0x70] != 0xFF) {
                r = 0;
                goto done;
            }
            a[6] = 0;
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
            a[5]++;
        }
        break;
    case 1:
        f_RunNishikiBirdServantInteraction(a);
        break;
    }
}

extern u8 D_8014159C[];
extern u8 D_80148790[];
extern u8 D_800A3D90_u8Array[];
extern u8 D_80145EF8[];
void f_AdvanceStarvingTravelerResponseScript(u8 *a);
void f_FinishStarvingTravelerInteraction(u8 *a);
/* Scripted traveler lifecycle selected by Forgotten Rucksack and Starving Traveler state, including the
 * Rucksack ownership branch and post-event dialogue. */
void f_UpdateStarvingTravelerActor(u8 *a)
{
    u8 *g;
    u8 *st;

    switch (a[4]) {
    case 0:
        g = g_FileTable;
        if (f_InitializeMultiPartActorModel(a, 0xF, *(s32 *)(g + 0x6C), D_8014159C) != 0) {
            break;
        }
        *(s32 *)(a + 0x3C) = *(s32 *)(g + 0x38);
        f_InitializeActorScript(a, D_80148790, D_800A3D90_u8Array);
        st = (u8 *)&g_GameState;
        if (st[0xA5] == 0xFF) {
            f_SetActorPartModel(*(u8 **)(a + 0xC0), 0x1B, 0xF);
            f_SetActorAnimation(a, 0, 0);
            a[0x5E] = 5;
        } else {
            f_SetActorAnimation(a, 0xB, 0);
            if (st[0xA4] == 0xFF) {
                if (st[0x296] != 0) {
                    a[0x5E] = 4;
                } else {
                    a[0x5E] = 3;
                }
            } else if (st[0xA4] != 0) {
                a[0x5E] = 1;
            } else {
                a[0x5E] = 0;
            }
        }
        a[0] = 9;
        *(s16 *)(a + 0x80) = 0x8C;
        *(s16 *)(a + 0x82) = 0x118;
        *(s16 *)(a + 0x84) = 0x78;
        *(s16 *)(a + 0x86) = 0xF0;
        *(s16 *)(a + 0x56) = 0x6D2;
        a[0x2B] = 0;
        a[0x29] = 0;
        *(s16 *)(a + 0x54) = 0;
        *(s16 *)(a + 0x58) = 0;
        a[4]++;
        if (g_TombaZone_s8Array == 0x27) {
            a[5] = 3;
            f_LoadActorScript(a, D_80145EF8);
            a[0x70] = 1;
            a[0] = 2;
        }
        break;
    case 1:
        f_TestAndQueueActorForRender(a);
        f_RunActorScriptInterpreter(a);
        f_AdvanceActorAnimationAndStoreCompletion(a);
        switch (a[5]) {
        case 0:
            f_BeginStarvingTravelerInteraction(a);
            break;
        case 1:
            f_AdvanceStarvingTravelerResponseScript(a);
            break;
        case 2:
            f_UpdateStarvingTravelerMealReaction(a);
            break;
        case 3:
            f_FinishStarvingTravelerInteraction(a);
            break;
        }
        a[0x2B] = 0;
        if (a[1] != 0) {
            f_UpdateActorScaledOffsetModelTransforms(a);
        }
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

extern s32 g_FileTableEntry14;
void func_8012CCD4(u8 *a)
{
    u8 *p = *(u8 **)(a + 0x10);
    u8 *t;

    switch (a[4]) {
    case 0:
        if (f_InitializeSinglePartActorModel(a, 0x1B, 0x10) != 0) {
            break;
        }
        *(s32 *)(a + 0x3C) = g_FileTableEntry14;
        *(s16 *)(*(u8 **)(a + 0xC0) + 0) -= 0x2D;
        *(s16 *)(*(u8 **)(a + 0xC0) + 4) += 0x28;
        *(s16 *)(a + 0x54) = 0;
        *(s16 *)(a + 0x58) = 0;
        a[4]++;
        *(s16 *)(a + 0x56) = *(s16 *)(p + 0x56);
        *(s16 *)(a + 0x32) = *(s16 *)(p + 0x32);
        *(s16 *)(a + 0x40) = 0;
    case 1:
        switch (a[5]) {
        case 0:
            t = g_Tomba;
            *(s16 *)(a + 0x2E) = *(s16 *)(*(u8 **)(t + 0xD0) + 0x2C);
            *(s16 *)(a + 0x36) = *(s16 *)(*(u8 * volatile *)(t + 0xD0) + 0x34);
            break;
        case 2:
            *(s16 *)(a + 0x56) += 0x70;
            if (*(s16 *)(a + 0x56) >= *(s16 *)(p + 0x56) + 0x1000) {
                *(s16 *)(a + 0x56) = *(s16 *)(p + 0x56) + 0x1000;
            }
            *(s16 *)(a + 0x40) += 1;
        case 1:
            *(s16 *)(a + 0x2E) = *(s16 *)(*(u8 **)(p + 0xDC) + 0x2C);
            *(s16 *)(a + 0x36) = *(s16 *)(*(u8 **)(p + 0xDC) + 0x34);
            *(s16 *)(a + 0x2E) -= (rcos(*(s16 *)(p + 0x56)) * *(s16 *)(a + 0x40)) >> 12;
            *(s16 *)(a + 0x36) -= (-rsin(*(s16 *)(p + 0x56)) * *(s16 *)(a + 0x40)) >> 12;
            break;
        case 3:
            a[4] = 3;
            return;
        }
        if (p[1] != 0) {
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

extern s32 f_TrySelectStarvingTravelerMealItem();
extern u8 *f_SpawnAreaLinkedItemPickupActor();
/* Begins the Starving Traveler's contact or item-use interaction. In item-use mode it rejects blocked player
 * states, validates and records an accepted meal, spawns the held-item presentation actor, and pins Tomba at
 * the scripted interaction position before starting the shared dialogue preamble. */
void f_BeginStarvingTravelerInteraction(u8 *a) {
    u8 *g;
    u8 *s;
    u8 *e;
    switch (a[0x2B]) {
    case 2:
        g = g_Tomba;
        if (S16_AT(g, 0x17E) & 0x8200) {
            return;
        }
        s = g_SceneState;
        if (s[2] != 1) {
            return;
        }
        if (f_TrySelectStarvingTravelerMealItem(a) == 0) {
            return;
        }
        e = f_SpawnAreaLinkedItemPickupActor(a, s[3]);
        PTR_AT(s, 0x3C) = e;
        if (e != NULL) {
            e[0x5E] = 0;
        }
        S16_AT(g, 0x2E) = 0x16C1;
        S16_AT(g, 0x36) = 0x307C;
    case 3:
        f_BeginScriptedInteractionAudio(1, 1);
        f_LoadActorScript(a, D_800A3D90_u8Array);
        a[0x70] = 1;
        a[5] = 1;
        break;
    }
}

extern void *D_801461F0[];
/* After the dialogue preamble finishes, loads the response script selected by the traveler's behavior state
 * and advances the interaction to its response phase. */
void f_AdvanceStarvingTravelerResponseScript(u8 *a)
{
    if (a[0x71] == 0xFF) {
        f_LoadActorScript(a, D_801461F0[a[0x5E]]);
        a[5] = 2;
        a[6] = 0;
        a[0x70] = 1;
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
void f_FinishStarvingTravelerInteraction(u8 *a)
{
    if (a[0x71] == 0xFF) {
        if (a[6] == 0) {
            if (a[0x5E] == 5) {
                f_SetActorAnimationIfChanged(a, 0, 4);
            } else {
                f_SetActorAnimationIfChanged(a, 0xB, 4);
            }
            f_PlaySoundEffect(3, 0, 0);
        }
        a[5] = 0;
        a[0] = 9;
    }
}

s32 func_8012D1C4(void *arg0) {
    f_SetActorPartModel(S32_AT(arg0, 0xC0), 0x1B, 0xF);
    return 1;
}

extern u8 g_EventStarvingTraveler;
/* Validates the currently used item for the Starving Traveler. It accepts meal IDs 0x59-0x5C and 0x66-0x68,
 * stores the selected ID at actor +0x60, selects accepted-food behavior 2, and otherwise stores 0xFFFF and
 * returns false. */
s32 f_TrySelectStarvingTravelerMealItem(u8 *a)
{
    u8 *g;
    if (g_EventStarvingTraveler == 0xFF) {
        return 0;
    }
    g = g_SceneState;
    *(s16 *)(a + 0x60) = g[3];
    switch (g[3]) {
    case 0x59 ... 0x5C:
    case 0x66 ... 0x68:
        a[0x5E] = 2;
        break;
    default:
        *(s16 *)(a + 0x60) = -1;
        return 0;
    }
    return 1;
}

extern u8 D_800BFB06;
s32 func_8012D270(u8 *a)
{
    if (D_800BFB06 != 0) {
        a[0x5E] = 4;
        return 3;
    }
    return 2;
}

s32 func_8012D298(u8 *p)
{
    if ((*(s32 *)(p + 0x14) = func_8012D398(p)) != 0) {
        f_RemoveItemWithoutMessage(0x52, 1);
        return 1;
    }
    return 0;
}

s32 func_8012D2DC(void *arg0) {
    void *temp_v1;

    if (S16_AT(arg0, 0x72) == 0) {
        U8_AT(arg0, 6) = (u8) (U8_AT(arg0, 6) + 1);
    } else {
        temp_v1 = VOIDP_AT(arg0, 0x14);
        U8_AT(temp_v1, 5) = (u8) (U8_AT(temp_v1, 5) + 1);
    }
    return 1;
}

s32 func_8012D320(void) {
    f_QueueItemMessage(0x52, 4);
    return 1;
}

s32 func_8012D344(void)
{
    u8 *e = g_Tomba;

    if (e[0x29] == 0x81 && g_TombaY >= -0x157C) {
        if (*(s16 *)(e + 0x17E) & 0x8200) {
            return 3;
        }
        return 2;
    }
    return 0;
}

void func_8012CCD4();
u8 *func_8012D398(void *a)
{
    u8 *r = f_AllocateActor(a, 1, 3, 0x26);

    if (r != NULL) {
        *(void **)(r + 0x1C) = func_8012CCD4;
    }
    return r;
}

void func_8012D3D4(u8 *a)
{
    switch (a[4]) {
    case 0:
        if (f_InitializeSinglePartActorModel(a, 0xC, 0x60) != 0) {
            break;
        }
        *(s16 *)(a + 0x80) = 0x7F;
        *(s16 *)(a + 0x82) = 0xFE;
        *(s16 *)(a + 0x84) = 0xBE;
        *(s16 *)(a + 0x86) = 0x114;
        a[0xB] = 0;
        a[0] = 1;
        a[0x29] = 0;
        a[0x2A] = 0x2B;
        a[4]++;
        break;
    case 2:
        switch (a[5]) {
        case 0:
        case 1:
            break;
        case 2:
            func_8012D560(a);
            a[4] = 3;
            return;
        case 3:
            *(s16 *)(a + 0x58) += 0x200;
            *(s16 *)(a + 0x32) += 0x20;
            if (f_ResolveActorAreaPlanePosition(a) == 0) {
                return;
            }
            if (a[0x29] != 0 || f_ProbeActorTerrainAlongFacing(a, 0, (s16)(*(u16 *)(a + 0x86) - *(u16 *)(a + 0x84)))) {
                func_8012D560(a);
                a[4] = 3;
                return;
            }
            break;
        }
    case 1:
        if (f_TestAndQueueActorForRender(a)) {
            f_UpdateActorUnscaledModelTransforms(a);
        }
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void func_8012D560(void *arg0) {
    s32 temp_s1;

    temp_s1 = arg0 + 0x2C;
    f_SpawnEffectTemplateInstances(S32_AT(VOIDP_AT(arg0, 0xC0), 0x40), temp_s1, 0x700, 0x18);
    f_PlaySoundEffect(0xC, 0, 0);
    U16_AT(arg0, 0x32) = (u16) (U16_AT(arg0, 0x32) + 0x64);
    f_SpawnEffectTemplateInstances(S32_AT(VOIDP_AT(arg0, 0xC0), 0x40), temp_s1, 0x800, -0x7FE8);
    f_PlaySoundEffect(0xC, 0, 0);
    if (func_801238D0(arg0, 5) != 0) {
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

void func_8012D8F4(void *arg0) {
    u16 temp_v0;
    u16 temp_v0_2;
    u8 temp_s1;

    f_ResolveActorAreaPlanePosition();
    temp_s1 = U8_AT(arg0, 5);
    switch (temp_s1) {                              /* irregular */
    case 0:
        temp_v0 = U16_AT(arg0, 0x32) - 0xA;
        U16_AT(arg0, 0x32) = temp_v0;
        if (S16_AT(arg0, 0x64) >= (s16) temp_v0) {
            U16_AT(arg0, 0x32) = (u16) S16_AT(arg0, 0x64);
            U8_AT(arg0, 5) = 2U;
            return;
        }
        return;
    case 1:
        temp_v0_2 = U16_AT(arg0, 0x32) + 0xA;
        U16_AT(arg0, 0x32) = temp_v0_2;
        if ((s16) temp_v0_2 >= S16_AT(arg0, 0x64)) {
            U16_AT(arg0, 0x32) = (u16) S16_AT(arg0, 0x64);
            U8_AT(arg0, 5) = 2U;
            return;
        }
        if ((U8_AT(arg0, 0x29) != 0) || (f_ProbeActorTerrainAlongFacing(arg0, 0, 0x1E) == temp_s1)) {
            U8_AT(arg0, 5) = 3U;
            return;
        }
        break;
    case 2:
        if (S16_AT(arg0, 0x4A) == 0) {
            func_8011B344(arg0 + 0x2C, -0xA, 0x14, 0x64);
        }
        U16_AT(arg0, 0x32) = (u16) ((u16) S16_AT(arg0, 0x64) + (rsin(S16_AT(arg0, 0x4A)) >> 7));
        S16_AT(arg0, 0x4A) = (s16) (((u16) S16_AT(arg0, 0x4A) + 0x40) & 0xFFF);
        break;
    }
}

extern u8 g_PigBallMinifiedPig;
void func_8012DA44(u8 *a) {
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
        func_8012DE84(a, S16_AT(a, 0x32));
        S16_AT(a, 0x64) = g_GroundHeight;
        if (S16_AT(a, 0x32) < S16_AT(a, 0x64)) {
            a[5] = 1;
        }
        break;
    case 1:
        f_AdvanceActorTimedFrameSequence(a);
        func_8012D8F4(a);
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
s32 func_8012DC6C(void)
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
s32 func_8012DE84(u8 *a, s16 y) {
    u8 *p;
    s8 h;
    s32 x;
    s32 z;

    if (g_TimeStopped != 0) {
        return 0;
    }
    D_1F8001BC = S16_AT(a, 0x2E);
    D_1F8001BE_s16 = y;
    D_1F8001C0 = S16_AT(a, 0x36);
    do {
        f_ProjectActorOntoAreaPlane(a);
        f_SelectAreaPlaneCollisionTables(a[0x2A]);
        if (f_FindAreaPlaneCollisionCell() == 0) {
            return 0;
        }
        if (!(*(u16 *)D_1F8001E0 & 0x4000)) {
            break;
        }
        a[0x2A] = *D_1F8001E0;
    } while (*(u16 *)D_1F8001E0 & 0x4000);
    if (func_8012DC6C() == 0) {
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

s32 func_8012DFDC(u8 c)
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

s32 func_8012E168(u8 *p)
{
    if (func_8012DFDC(p[0x2A]) == 0) {
        return 0;
    }
    return f_TestAndQueueActorForRender(p);
}

void func_8012DA44();
s32 func_8012E1A4(u8 *a) {
    u8 *g = (u8 *)&g_GameState;
    u8 *e;

    if (g[0xC6] & 0x20) {
        goto fail;
    }
    if (g[0x164] != 0) {
        return 0;
    }
    e = f_AllocateActor(a, 0, 2, 0x56);
    if (e == NULL) {
    fail:
        return 0;
    }
    VOIDP_AT(e, 0x1C) = func_8012DA44;
    S16_AT(e, 0x2E) = S16_AT(a, 0x2E);
    S16_AT(e, 0x32) = S16_AT(a, 0x32);
    S16_AT(e, 0x36) = S16_AT(a, 0x36);
    e[0x2A] = a[0x2A];
    g[0x164] = 1;
    f_SpawnTransientEffectAtFixedPosition(0x30, e + 0x2C, -0xA);
    f_PlaySoundEffect(0x37, 0x20, 0);
    return 1;
}

extern s32 g_FileTableEntry22;
void func_8011B654();
void func_8012E274(u8 *a)
{
    u8 *c = a + 0x60;
    s32 unused[2];

    switch (a[4]) {
    case 0:
        a[0] = 1;
        if (a[3] != 0) {
            *(s16 *)(a + 0x80) = 0x19;
            *(s16 *)(a + 0x82) = 0x32;
            *(s16 *)(a + 0x86) = 0x32;
            a[0xB] = 0x20;
            *(void **)(a + 0x18) = func_8011B654;
            *(s16 *)(a + 0x84) = 0x19;
            a[0x60] = 0;
            *(s16 *)(a + 0x42) = 0x1E;
        } else {
            if (f_InitializeSinglePartActorModel(a, 0x15, 3) != 0) {
                break;
            }
            *(s32 *)(a + 0x3C) = g_FileTableEntry22;
            *(s16 *)(*(u8 **)(a + 0xC0) + 0) -= 0x32;
            *(s16 *)(a + 0x80) = 0x32;
            *(s16 *)(a + 0x82) = 0x64;
            *(s16 *)(a + 0x84) = 0xF;
            *(s16 *)(a + 0x86) = 0x37;
        }
        *(s16 *)(a + 0x54) = 0;
        switch (a[3]) {
        case 0:
            *(s16 *)(a + 0x58) = 0xEFA;
            *(s16 *)(a + 0x44) = 0x2D00;
            *(s16 *)(a + 0x4A) = 0;
            *(s16 *)(a + 0x50) = 0;
            break;
        case 1:
            *(s16 *)(a + 0x44) = 0x2F00;
            *(s16 *)(a + 0x4A) = -0xE4;
            *(s16 *)(a + 0x50) = 0x10;
            break;
        case 2:
            *(s16 *)(a + 0x44) = 0x2F00;
            *(s16 *)(a + 0x4A) = -0x2AA;
            *(s16 *)(a + 0x50) = 0x30;
            break;
        case 3:
            *(s16 *)(a + 0x44) = 0x2F00;
            *(s16 *)(a + 0x4A) = -0x554;
            *(s16 *)(a + 0x50) = 0x50;
            break;
        }
        *(s16 *)(a + 0x48) = rcos(*(s16 *)(a + 0x56)) >> 4;
        *(s16 *)(a + 0x4C) = -rsin(*(s16 *)(a + 0x56)) >> 4;
        a[0x2B] = 0;
        a[4] = 1;
    case 1:
        if (g_ScriptedInteractionMode != 0) {
            f_TestAndQueueActorForRender(a);
            break;
        }
        if (a[0x2B] != 0) {
            a[0x2B]--;
            f_TestAndQueueActorForRender(a);
            break;
        }
        if (a[3] != 0) {
            *(s16 *)(a + 0x4A) += *(s16 *)(a + 0x50);
            *(s16 *)(a + 0x32) += *(s16 *)(a + 0x4A) >> 4;
            *(s16 *)(a + 0x58) = *(s16 *)(a + 0x4A) >> 1;
        }
        *(s32 *)(a + 0x2C) += *(s16 *)(a + 0x44) * *(s16 *)(a + 0x48);
        *(s32 *)(a + 0x34) += *(s16 *)(a + 0x44) * *(s16 *)(a + 0x4C);
        if (f_TestAndQueueActorForRender(a) == 0) {
            a[0] = 2;
            a[4] = 3;
            break;
        }
        f_ResolveActorAreaPlanePosition(a);
        if (f_ClassifyActorDirectionalTerrainAlongFacing(a, 0, 0) != 0) {
            a[0] = 2;
            a[4] = 3;
            if (a[3] != 0) {
                f_SpawnMovingTransientEffectAtFixedPosition(0x906, a + 0x2C, -0x1E, a + 0x54);
                f_PlaySoundEffect(0x88, 0x19, -0x32);
            }
            break;
        }
        if (a[3] != 0) {
            c[0] += 0x28;
            if (c[0] >= 0xF0) {
                c[0] = 0;
            }
        } else {
            f_UpdateActorUnscaledModelTransforms(a);
        }
        break;
    case 2:
        a[0] = 2;
        a[4] = 3;
        if (a[3] != 0) {
            f_SpawnMovingTransientEffectAtFixedPosition(0x906, a + 0x2C, -0x1E, a + 0x54);
            f_PlaySoundEffect(0x88, 0x19, -0x32);
        }
    case 3:
        f_DestroyActor(a);
        break;
    }
}

extern u8 *f_AllocateActorRecordByType(s32, s32, s32);
void func_8012E274(u8 *a);
u8 *func_8012E61C(s16 kind, u8 *owner, u16 *pos)
{
    u8 *p = f_AllocateActorRecordByType(1, 2, 0);

    if (p == NULL) {
        return NULL;
    }
    *(void **)(p + 0x1C) = func_8012E274;
    *(u8 **)(p + 0x10) = owner;
    p[2] = 0x5B;
    p[3] = kind;
    p[0x2A] = owner[0x2A];
    *(s16 *)(p + 0x2E) = pos[0];
    *(s16 *)(p + 0x32) = pos[1];
    *(s16 *)(p + 0x36) = pos[2];
    *(s16 *)(p + 0x56) = *(s16 *)(owner + 0x56);
    return p;
}

extern u16 g_FrameCounter_u16_3;
extern u16 g_CameraYaw_u16_3;
void func_8012E6CC(u8 *a)
{
    u8 *s = a + 0x60;
    s16 d;

    a[0x60] += 0x40;
    if (a[0x60] >= 0xC0) {
        a[0x60] = 0;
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
    if (a[0x29] & 0x80) {
        U16_AT(s, 4) += (S16_AT(s, 6) - S16_AT(s, 4)) >> 3;
    } else if ((s8)a[0x29] >= 2) {
        U16_AT(s, 4) += (S16_AT(s, 6) - S16_AT(s, 4)) >> 3;
    } else {
        U16_AT(s, 4) += (S16_AT(s, 6) - S16_AT(s, 4)) >> 4;
    }
    S16_AT(a, 0x84) = U16_AT(s, 4) + 0x40;
    S16_AT(a, 0x86) = U16_AT(s, 4) + 0x1D0;
    S16_AT(a, 0x54) = 0;
    S16_AT(a, 0x56) = -g_CameraYaw_u16_3;
    S16_AT(a, 0x58) = 0;
}

extern s32 SquareRoot0(s32);
void func_8012E82C(u8 *a)
{
    u8 *s = a + 0x60;
    u8 *p;
    s16 dx, dz;

    switch (a[7]) {
    case 0:
        p = g_Tomba;
        dx = U16_AT(p, 0x2E) - U16_AT(a, 0x2E);
        dz = U16_AT(p, 0x36) - U16_AT(a, 0x36);
        if ((u16)SquareRoot0(dx * dx + dz * dz) <= S16_AT(p, 0x80) &&
            (u16)(U16_AT(p, 0x32) - U16_AT(a, 0x32) + 600 + (U16_AT(p, 0x84) + U16_AT(a, 0x84))) <= S16_AT(p, 0x86) + S16_AT(a, 0x86) + 600) {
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
void func_80117628();
void func_8012EA68(u8 *a)
{
    u8 *w = a + 0x60;

    switch (a[4]) {
    case 0:
        if (a[3] < 3 && (D_800BFA42 & 0x80)) {
            a[4] = 3;
            break;
        }
        a[0xB] = 0x20;
        *(void **)(a + 0x18) = func_80117628;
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
        func_80122C70(a);
        a[0x2A] = D_80146208[a[3]];
        break;
    case 1:
        if (a[3] < 3) {
            switch (a[5]) {
            case 0:
                if (D_800BFA42 == 0) {
                    func_8012E82C(a);
                } else {
                    a[0x29] = 0;
                    a[5]++;
                }
                break;
            case 1:
                func_8012E82C(a);
                if ((a[3] + 1) * 2 == D_800BFA42) {
                    a[4] = 2;
                    a[5] = 0;
                    a[0x29] = 2;
                }
                break;
            }
        } else {
            func_8012E82C(a);
        }
        func_8012E6CC(a);
        func_8012E168(a);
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

s32 func_8012ED44(u8 *a)
{
    u8 *p = g_Tomba;
    s16 dx, dz;
    dx = S16_AT(p, 0x2E) - S16_AT(a, 0x2E);
    dz = S16_AT(p, 0x36) - S16_AT(a, 0x36);
    if ((u16)SquareRoot0(dx * dx + dz * dz) > S16_AT(p, 0x80)) {
        return 0;
    }
    if ((u16)(S16_AT(p, 0x32) - S16_AT(a, 0x32) + 0x258 + (S16_AT(p, 0x84) + S16_AT(a, 0x84))) > S16_AT(p, 0x86) + S16_AT(a, 0x86) + 0x258) {
        return 0;
    }
    a[0x29] = 0x80;
    return 1;
}

void func_8012EE20(void *arg0) {
    u8 temp_v1;

    temp_v1 = U8_AT(arg0, 5);
    switch (temp_v1) {                              /* irregular */
    case 0:
        if (D_800BFA42 != 0) {
            S8_AT(arg0, 0x29) = 0;
            U8_AT(arg0, 5) = (u8) (U8_AT(arg0, 5) + 1);
            return;
        }
        func_8012E82C(arg0);
        return;
    case 1:
        func_8012E82C(arg0);
        if (((U8_AT(arg0, 3) + 1) * 2) == D_800BFA42) {
            S8_AT(arg0, 4) = 2;
            U8_AT(arg0, 5) = 0U;
            S8_AT(arg0, 0x29) = 2;
        }
        return;
    }
}

typedef struct { s32 pad[3]; s32 ch[8]; } Par_eec8;
extern u8 D_800E7FC5;
void func_8012EEC8(u8 *a) {
    s32 t;
    s32 r;
    u16 tt;

    switch (a[4]) {
    case 0:
        f_InitializeSinglePartActorModel(a, 0xC, 0x6A);
        U16_AT(PTR_AT(a, 0xC0), 2) -= 0x46;
        S16_AT(a, 0x80) = 0x96;
        S16_AT(a, 0x82) = 0x12C;
        S16_AT(a, 0x84) = 0x46;
        S16_AT(a, 0x86) = 0x8C;
        a[4]++;
        if (a[3] == 0) {
            a[0xD] |= 4;
            PTR_AT(a, 0xC0)[0x3F] = 5;
            S16_AT(a, 0x2E) = 0x24BA;
            S16_AT(a, 0x32) = -0x24C4;
            S16_AT(a, 0x36) = 0x22A4;
            a[0x2A] = 0x1C;
            S16_AT(a, 0x56) = 0x2D2;
            if (a[0x47] == 0) {
                S16_AT(a, 0x44) = 0xE00;
            } else {
                s32 k = 0x1800;
                S16_AT(a, 0x44) = k;
            }
            S16_AT(a, 0x7C) = -0x1C40;
            S16_AT(a, 0x7E) = 0x25EC;
            a[0x46] = 1;
            a[0xBE] = 0;
            a[0] = 2;
        } else {
            S16_AT(a, 0x2E) = 0x3318;
            S16_AT(a, 0x32) = -0x1380;
            S16_AT(a, 0x36) = 0x10B4;
            a[0x2A] = 0x23;
            S16_AT(a, 0x56) = 0x12E;
            if (a[0x47] == 0) {
                S16_AT(a, 0x44) = -0xE00;
            } else {
                s32 k = -0x1800;
                S16_AT(a, 0x44) = k;
            }
            a[0xBE] = 1;
            S16_AT(a, 0x7C) = -0xC00;
            S16_AT(a, 0x7E) = 0x1F54;
            a[0x46] = 0;
            a[0] = 1;
        }
        a[0x2B] = 0;
        a[0x29] = 0;
        S16_AT(a, 0x54) = 0;
        S16_AT(a, 0x58) = 0;
        S16_AT(a, 0x48) = rcos(S16_AT(a, 0x56)) >> 4;
        S16_AT(a, 0x4A) = 0;
        S16_AT(a, 0x4C) = -rsin(S16_AT(a, 0x56)) >> 4;
        S16_AT(a, 0x50) = 0;
        S16_AT(a, 0x7A) = U16_AT(a, 0x32);
        break;
    case 1:
        func_8012FB28(a);
        if (g_UsingItem != 0) {
            return;
        }
        if (g_ScriptedInteractionMode != 0) {
            return;
        }
        switch (a[5]) {
        case 0:
            func_8012FBB4(a, 0x32, 0xC8);
            S32_AT(a, 0x2C) += S16_AT(a, 0x48) * S16_AT(a, 0x44);
            S32_AT(a, 0x30) += S16_AT(a, 0x4A) * S16_AT(a, 0x44);
            S32_AT(a, 0x34) += S16_AT(a, 0x4C) * S16_AT(a, 0x44);
            S16_AT(a, 0x32) += 8;
            if (a[3] == 0) {
                if (S16_AT(a, 0x2E) >= S16_AT(a, 0x7E)) {
                    S16_AT(a, 0x2E) = U16_AT(a, 0x7E);
                    S16_AT(a, 0x4A) = 0;
                    S16_AT(a, 0x52) = 0x40;
                    a[5]++;
                    break;
                }
            } else {
                if (S16_AT(a, 0x2E) <= S16_AT(a, 0x7E)) {
                    S16_AT(a, 0x2E) = U16_AT(a, 0x7E);
                    S16_AT(a, 0x4A) = 0;
                    S16_AT(a, 0x52) = -0x40;
                    a[5]++;
                    break;
                }
            }
            if (a[0x46] != 0) {
                break;
            }
            f_ResolveActorAreaPlanePosition(a);
            func_8012DE84(a, S16_AT(a, 0x32));
            if (S16_AT(a, 0x7A) >= g_GroundHeight_s16 - 0x1F4) {
                S16_AT(a, 0x7A) = g_GroundHeight_s16;
                f_ApplyTerrainProfileOrientationToActor(a);
                {
                    u16 x = g_GroundYaw_u16_2;
                    u16 y = g_GroundPitch;
                    S16_AT(a, 0x60) = x;
                    S16_AT(a, 0x56) = x;
                    S16_AT(a, 0x62) = y;
                }
            }
            if (S16_AT(a, 0x58) < g_GroundPitch) {
                S16_AT(a, 0x58) += 0x20;
                if (S16_AT(a, 0x58) >= g_GroundPitch) {
                    S16_AT(a, 0x58) = g_GroundPitch;
                }
            } else if (g_GroundPitch < S16_AT(a, 0x58)) {
                S16_AT(a, 0x58) -= 0x20;
                if (g_GroundPitch >= S16_AT(a, 0x58)) {
                    S16_AT(a, 0x58) = g_GroundPitch;
                }
            }
            break;
        case 1:
            S16_AT(a, 0x58) += S16_AT(a, 0x52);
            if (a[3] == 0) {
                if (S16_AT(a, 0x58) >= 0x400) {
                    S16_AT(a, 0x58) = 0x400;
                    a[0] = 2;
                    a[5]++;
                    break;
                }
            } else {
                if (S16_AT(a, 0x58) < -0x3FF) {
                    S16_AT(a, 0x58) = -0x400;
                    a[0] = 2;
                    a[5]++;
                    break;
                }
            }
        case 2:
            S16_AT(a, 0x4A) += 0x200;
            if (S16_AT(a, 0x4A) >= 0x2800) {
                S16_AT(a, 0x4A) = 0x2800;
            }
            S16_AT(a, 0x32) += S16_AT(a, 0x4A) >> 8;
            if (S16_AT(a, 0x32) >= S16_AT(a, 0x7C) - 0x96) {
                if (a[3] == 0) {
                    func_8012FC74(a, 0xA);
                    if (a[0x46] == 0) {
                        S16_AT(a, 0x7C) += 0x140;
                    }
                }
                a[5] = 3;
            }
            break;
        case 3:
            S16_AT(a, 0x32) += S16_AT(a, 0x4A) >> 8;
            if (S16_AT(a, 0x32) >= S16_AT(a, 0x7C)) {
                if (a[0x46] != 0) {
                    a[0x46] = 0;
                    a[5]++;
                } else {
                    a[4] = 3;
                }
            }
            break;
        case 4:
            if (S16_AT(a, 0x4A) <= 0) {
                a[0] = 1;
                a[0xD] = 0;
                a[5]++;
                PTR_AT(a, 0xC0)[0x3F] = 0;
            }
        case 5:
            S16_AT(a, 0x4A) -= 0x200;
            if (S16_AT(a, 0x4A) < -0x1FFF) {
                S16_AT(a, 0x4A) = -0x2000;
            }
            S16_AT(a, 0x58) -= S16_AT(a, 0x52);
            if (S16_AT(a, 0x58) < -0xFF) {
                S16_AT(a, 0x58) = -0x100;
            }
            S16_AT(a, 0x32) += S16_AT(a, 0x4A) >> 8;
            S32_AT(a, 0x2C) += (S16_AT(a, 0x48) * S16_AT(a, 0x44)) >> 1;
            S32_AT(a, 0x34) += (S16_AT(a, 0x4C) * S16_AT(a, 0x44)) >> 1;
            f_ResolveActorAreaPlanePosition(a);
            if (S16_AT(a, 0x32) <= S16_AT(a, 0x7C)) {
                S16_AT(a, 0x32) = U16_AT(a, 0x7C);
                tt = U16_AT(a, 0x7C);
                do {
                S16_AT(a, 0x7C) = -0x1380;
                S16_AT(a, 0x7E) = 0x32C8;
                S16_AT(a, 0x4A) = 0;
                S16_AT(a, 0x50) = 0;
                a[5] = 0;
                } while (0);
                S16_AT(a, 0x7A) = tt;
            }
            break;
        }
        if (a[1] != 0) {
            f_UpdateActorUnscaledModelTransforms(a);
        }
        break;
    case 2:
        f_TestAndQueueActorForRender(a);
        if (a[5] == 1) {
            if (a[6] == 0 && D_800E7FC5 != 0) {
                f_SetActorPartModel(PTR_AT(a, 0xC0), 0xC, 0x69);
                a[6]++;
            }
        } else {
            func_8012F5F0(a);
        }
        a[0x29] = 0;
        a[0x5F] = 0;
        if (a[1] != 0) {
            f_UpdateActorUnscaledModelTransforms(a);
        }
        break;
    case 3:
        ((Par_eec8 *)PTR_AT(a, 0x10))->ch[a[0x5E]] = 0;
        f_DestroyActor(a);
        break;
    }
}

void func_8012F5F0(u8 *a) {
    s32 g;
    s32 r;
    s32 t;
    switch (a[6]) {
    case 0:
        f_SetActorPartModel(S32_AT(a, 0xC0), 0xC, 0x69);
        if (a[0xBE] == 0) {
            t = U16_AT(a, 0x60);
        } else {
            t = U16_AT(a, 0x60) + 0x800;
        }
        g = (s16)t;
        if (f_TestWrappedAngleSide(a[0x2B] << 4, g, 0) != 0) {
            S16_AT(a, 0x48) = -rcos(g) >> 4;
            S16_AT(a, 0x4C) = rsin(g) >> 4;
        } else {
            S16_AT(a, 0x48) = rcos(g) >> 4;
            S16_AT(a, 0x4C) = -rsin(g) >> 4;
        }
        S16_AT(a, 0x4A) = -0x200;
        S16_AT(a, 0x44) = 0x1000;
        S16_AT(a, 0x40) = 0x14;
        a[0] = 2;
        a[6]++;
        break;
    case 1:
        S32_AT(a, 0x2C) += S16_AT(a, 0x48) * S16_AT(a, 0x44);
        S32_AT(a, 0x34) += S16_AT(a, 0x4C) * S16_AT(a, 0x44);
        S32_AT(a, 0x30) += S16_AT(a, 0x4A) * S16_AT(a, 0x44);
        S16_AT(a, 0x58) += 0x180;
        f_ResolveActorAreaPlanePosition(a);
        if (S16_AT(a, 0x40) != 0) {
            S16_AT(a, 0x40)--;
        } else {
            r = (s16)f_ClassifyActorDirectionalTerrainAlongFacing(a, 0x5A, 0x5A);
            if (r != 0) {
                if (r != -1 || (g_GroundFlags & 0xF00) != 0x700) {
                    if (a[1] != 0) {
                        f_PlaySoundEffect(0x1B, 0, 0);
                        f_SpawnActorImpactEffectPair(a + 0x2C);
                    }
                }
                a[4] = 3;
                break;
            }
        }
        S16_AT(a, 0x4A) += 0x30;
        if (S16_AT(a, 0x4A) > 0x1000) {
            S16_AT(a, 0x4A) = 0x1000;
        }
        break;
    }
}

extern u8 g_EventSinkTheWhitePlatform;
extern u8 D_80146210[];
/* func_8012FCD8, inlined */
static inline u8 *fcd8_inl(u8 *a0, u8 a1)
{
    extern void func_8012EEC8();
    u8 *r = f_AllocateActor(a0, 1, 2, 0x5C);

    if (r) {
        *(void **)(r + 0x1C) = func_8012EEC8;
        r[3] = a0[3];
        r[0x5E] = a1;
    }
    return r;
}
static inline s32 fd38_ok2(u8 *a)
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
/* func_8012FD38, inlined */
static inline s32 fd38_inl(u8 *a)
{
    s32 i;

    if (!fd38_ok2(a)) {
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
void func_8012F820(u8 *a)
{
    u8 *g;
    u8 *e;
    u8 *r;
    s32 i;
    u32 s;

    switch (a[4]) {
    case 0:
        g = (u8 *)&g_GameState;
        if (g[3] != 0) {
            a[3] = 2;
        } else {
            s = g[1];
            if (s < 9) {
                a[3] = 1;
            } else if (s < 0x10) {
                a[3] = 2;
            } else if (s < 0x15) {
                a[3] = 0;
            } else {
                a[3] = 2;
            }
        }
        S16_AT(a, 0xA) = rand() & 0xF;
        a[4]++;
        break;
    case 1:
        if (a[3] == 2) {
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
        switch (a[5]) {
        case 0:
            for (i = 4; i >= 0; i--) {
                S32_AT(a, 0xC + i * 4) = 0;
            }
            S16_AT(a, 8) = 0;
            a[5]++;
            break;
        case 1:
            if (--S16_AT(a, 8) > 0) {
                break;
            }
            i = fd38_inl(a);
            if (i >= 0) {
                r = fcd8_inl(a, i);
                ((struct { s32 pad[3]; u8 *s[5]; } *)a)->s[i] = r;
                if (r != 0) {
                    r[0x47] = D_80146210[S16_AT(a, 0xA)];
                    S16_AT(a, 0xA) = (U16_AT(a, 0xA) + 1) & 0xF;
                    if (r[0x47] == D_80146210[S16_AT(a, 0xA)]) {
                        S16_AT(a, 8) = 0x78;
                    } else if (r[0x47] == 0) {
                        S16_AT(a, 8) = 0xF0;
                    } else {
                        S16_AT(a, 8) = 0x5A;
                    }
                    break;
                }
            }
            S16_AT(a, 8) = 0x96;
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

s32 func_8012FB28(u8 *p)
{
    if (func_8012FB64(p[3]) == 0) {
        return 0;
    }
    return f_TestAndQueueActorForRender(p);
}

s32 func_8012FB64(u8 a)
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

extern s32 func_8011B344();
extern s32 rsin(s32);
s32 func_8012FBB4(u8 *a, s32 x, s32 y)
{
    u8 *q;
    s16 t = *(u16 *)(a + 0x50) & 0xFFF;

    if (a[1] != 0) {
        if (t == 0 || t == 0x800) {
            q = (u8 *)func_8011B344(a + 0x2C, -10, (s16)x, (s16)y);
            if (q != NULL) {
                *(u16 *)(q + 0x2E) = *(u16 *)(a + 0x7A);
            }
        }
    }
    *(u16 *)(a + 0x50) += 0x40;
    *(u16 *)(a + 0x32) = *(u16 *)(a + 0x7A) + (rsin(t) >> 7);
    if (t == 0 || t == 0x800) {
        return 1;
    }
    return 0;
}

void func_8012FC74(u8 *p, s32 a1)
{
    SV v;

    if (p[1]) {
        v.a = *(s16 *)(p + 0x2E);
        v.c = *(s16 *)(p + 0x36);
        v.b = *(s16 *)(p + 0x7C);
        func_8011BD98(9, &v, a1);
        f_PlaySoundEffect(7, 7, -0x28);
    }
}

void func_8012EEC8();
u8 *func_8012FCD8(u8 *a0, u8 a1)
{
    u8 *r = f_AllocateActor(a0, 1, 2, 0x5C);

    if (r) {
        *(void **)(r + 0x1C) = func_8012EEC8;
        r[3] = a0[3];
        r[0x5E] = a1;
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
s32 func_8012FD38(u8 *a)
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
void f_InitializeClosedClamshellMainActor(u8 *a)
{
    u8 *g;
    u8 c;

    f_InitializeActorScript(a, D_80148E68, D_800A3D40);
    *(s16 *)(a + 0x56) = 0x800;
    g = (u8 *)&g_GameState;
    c = g[0xC3];
    if (c == 0xFF) {
        if (g[0x88] == c) {
            a[0x5E] = 4;
        } else {
            a[0x5E] = 3;
        }
        f_SetActorAnimation(a, 1, 0);
    } else if (g[0x1C1] >= 10) {
        a[0x5E] = 2;
        f_SetActorAnimation(a, 1, 0);
    } else {
        if (c & 0x80) {
            a[0x5E] = 1;
        } else {
            a[0x5E] = 0;
        }
        f_SetActorAnimation(a, 0, 0);
    }
    *(s16 *)(a + 0x80) = 0xA5;
    *(s16 *)(a + 0x82) = 0x14A;
    *(s16 *)(a + 0x84) = 0x96;
    *(s16 *)(a + 0x86) = 0x1C2;
    if (D_800BFA31 >= 10) {
        *(s16 *)(a + 0x2E) = 0x19A0;
        *(s16 *)(a + 0x32) = -0x1559;
        *(s16 *)(a + 0x36) = 0x2D50;
    }
}

typedef struct {
    s16 x, y, z, p;
} SV_4634;
extern SV_4634 g_ScratchVectorA_SV;
s32 func_8012FF00(u8 *a) {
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
 *   inl_8013073C (a08:func_8013073C, cover 0.95, regs 0.98): s0->s1
 *   inl_80130500 (a08:func_80130500, cover 0.90, regs 0.96): s0->s1
 *   inl_8013080C (a08:func_8013080C, cover 0.90, regs 0.92): s0->s1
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
/* func_8013073C, inlined */
static inline void inl_8013073C(u8 *a)
{
    u8 *g;

    *(s32 *)(a + 0x14) = f_SpawnClosedClamshellLinkedActor(a);
    f_InitializeActorScript(a, D_80148E68, D_800A3D40);
    f_SetActorAnimation(a, 1, 0);
    *(s16 *)(a + 0x56) = 0x140;
    g = (u8 *)&g_GameState;
    if (g[0x88] == 0xFF) {
        a[0x5E] = 3;
    } else if (g[0x88] == 0) {
        a[0x5E] = 0;
        a[0] = 2;
    } else if (g[0x267]) {
        a[0x5E] = 2;
        a[0] = 2;
    } else {
        a[0x5E] = 1;
        a[0] = 2;
    }
    *(s16 *)(a + 0x80) = 0xAE;
    *(s16 *)(a + 0x82) = 0x15C;
    *(s16 *)(a + 0x84) = 0x96;
    *(s16 *)(a + 0x86) = 0x12C;
}
/* func_80130500, inlined */
static inline void inl_80130500(void *arg0) {
    u8 temp_v1;

    f_TestAndQueueActorForRender(arg0);
    f_RunActorScriptInterpreter(arg0);
    f_AdvanceActorAnimationAndStoreCompletion(arg0);
    temp_v1 = U8_AT(arg0, 5);
    switch (temp_v1) {                               
    case 0:
        f_UpdateClosedClamshellApproachInteraction(arg0);
        break;
    case 1:
        f_LoadClosedClamshellStateScript(arg0);
        break;
    case 2:
        f_AdvanceClosedClamshellStateAfterScript(arg0);
        break;
    }
    if (U8_AT(arg0, 1) != 0) {
        f_UpdateActorScaledOffsetModelTransforms(arg0);
    }
}
/* func_8013080C, inlined */
static inline void inl_8013080C(void *arg0) {
    u8 temp_v1;

    S8_AT(arg0, 1) = 1;
    f_QueueClass2Or9ActorForRender(arg0);
    f_RunActorScriptInterpreter(arg0);
    f_AdvanceActorAnimationAndStoreCompletion(arg0);
    temp_v1 = U8_AT(arg0, 5);
    switch (temp_v1) {                               
    case 0:
        f_BeginClosedClamshellLinkedInteraction(arg0);
        break;
    case 1:
        f_LoadClosedClamshellLinkedStateScript(arg0);
        break;
    case 2:
        f_AdvanceClosedClamshellLinkedStateAfterScript(arg0);
        break;
    }
    f_UpdateActorScaledOffsetModelTransforms(arg0);
}
/* Scripted closed-clamshell lifecycle selected by Mermaid Scale ownership and Closed Clamshell event state,
 * with linked movement and dialogue phases. */
void f_UpdateClosedClamshellQuestActor(u8 *a)
{
    s32 v;
    s32 k;
    s32 m;
    s32 v_f;

    switch (a[4]) {
    case 0:
        if (a[3] == 0) {
            v = f_InitializeMultiPartActorModel(a, 0xB, g_FileTableEntry19, &D_8014168C);
        } else {
            v = f_InitializeMultiPartActorModel(a, 0xB, g_FileTableEntry15, &D_8014168C);
        }
        if (v == 0) {
            v_f = g_FileTableEntry20;
            a[0] = 9;
            k = a[3];
            a[0x2B] = 0;
            a[0x29] = 0;
            S16_AT(a, 0x54) = 0;
            S16_AT(a, 0x58) = 0;
            S32_AT(a, 0x3C) = v_f;
            a[4]++;
            switch (k) {
            case 0:
                f_InitializeClosedClamshellMainActor(a);
                break;
            case 1:
                inl_8013073C(a);
                break;
            }
        }
        break;
    case 1:
        switch (a[3]) {
        case 0:
            inl_80130500(a);
            break;
        case 1:
            inl_8013080C(a);
            break;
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

extern u8 D_801463C4[];
extern void f_BeginScriptedInteractionAudio();
extern void f_LoadActorScript();
/* Starts the main clamshell interaction on contact and toggles its active class as Tomba enters or leaves the
 * required approximate location. */
void f_UpdateClosedClamshellApproachInteraction(u8 *a)
{
    switch (a[6]) {
    case 0:
        if (a[0x2B] == 3) {
            f_BeginScriptedInteractionAudio(1, 2);
            f_LoadActorScript(a, D_801463C4);
            a[0x70] = 1;
            a[5] = 1;
        } else if (g_TombaZone_s8Array != 1) {
            a[0] = 2;
            a[6]++;
        }
        break;
    case 1:
        if (g_TombaZone_s8Array == 1) {
            a[0] = 9;
            a[6] = 0;
        }
        break;
    }
}

extern void *D_801463B0[];
/* After the current script ends, loads the main clamshell script indexed by pickup behavior and advances the
 * actor into its script-completion phase. */
void f_LoadClosedClamshellStateScript(u8 *a)
{
    if (a[0x71] == 0xFF) {
        f_LoadActorScript(a, D_801463B0[a[0x5E]]);
        a[5] = 2;
        a[6] = 0;
        a[0x70] = 1;
    }
}

/* Advances the main clamshell state after its script finishes, records the first Secret of the Aquatic Plant
 * interaction bit, and selects the completed Closed Clamshell branch when appropriate. */
void f_AdvanceClosedClamshellStateAfterScript(u8 *a)
{
    u8 k = a[0x71];

    if (k == 0xFF) {
        switch (a[0x5E]) {
        case 0:
            g_GameState.pad1[0xC2] |= 0x80;
            a[0x5E]++;
            break;
        case 2:
            if (g_EventClosedClamshell == k) {
                a[0x5E] = 4;
            } else {
                a[0x5E] = 3;
            }
            break;
        }
        a[5] = 0;
        a[6] = 0;
    }
}

void func_80130500(void *arg0) {
    u8 temp_v1;

    f_TestAndQueueActorForRender();
    f_RunActorScriptInterpreter(arg0);
    f_AdvanceActorAnimationAndStoreCompletion(arg0);
    temp_v1 = U8_AT(arg0, 5);
    switch (temp_v1) {                              /* irregular */
    case 0:
        f_UpdateClosedClamshellApproachInteraction(arg0);
        break;
    case 1:
        f_LoadClosedClamshellStateScript(arg0);
        break;
    case 2:
        f_AdvanceClosedClamshellStateAfterScript(arg0);
        break;
    }
    if (U8_AT(arg0, 1) != 0) {
        f_UpdateActorScaledOffsetModelTransforms(arg0);
    }
}

extern u8 D_80146604[];
extern u8 D_8014661C[];
/* Begins the linked Closed Clamshell actor's interaction, selecting its script from the linked shell state
 * and the completed-event behavior mode. */
void f_BeginClosedClamshellLinkedInteraction(u8 *a)
{
    u8 s = a[0x5E];

    if (s == 3) {
        if (a[0x2B] != s) {
            return;
        }
        f_BeginScriptedInteractionAudio(1, 2);
        f_LoadActorScript(a, D_80146604);
    } else {
        if ((*(u8 **)(a + 0x14))[0x5E] == 0) {
            return;
        }
        if (s == 0) {
            f_LoadActorScript(a, D_8014661C);
        } else {
            f_LoadActorScript(a, D_80146604);
        }
    }
    a[0x70] = 1;
    a[5] = 1;
}

extern void *D_801465F4[];
/* After the current linked-actor script ends, loads the script indexed by pickup behavior and advances into
 * the linked completion phase. */
void f_LoadClosedClamshellLinkedStateScript(u8 *a)
{
    if (a[0x71] == 0xFF) {
        f_LoadActorScript(a, D_801465F4[a[0x5E]]);
        a[5] = 2;
        a[6] = 0;
        a[0x70] = 1;
    }
}

/* Advances the linked Closed Clamshell actor after script completion, propagates state to the main shell, and
 * clears the global item-use latch. */
void f_AdvanceClosedClamshellLinkedStateAfterScript(u8 *p)
{
    u8 *q;

    if (p[0x71] == 0xFF) {
        q = *(u8 **)(p + 0x14);
        switch (p[0x5E]) {
        case 2:
            p[0] = 9;
        case 0:
            p[0x5E]++;
        case 1:
            q[0x5E] = 0;
            g_UsingItem = 0;
            break;
        }
        p[5] = 0;
    }
}

s32 func_80130714(u8 *a)
{
    if (g_MermaidScaleItem != 0) {
        a[0x5E] = 0x2;
        return 3;
    }
    return 2;
}

void func_8013073C(u8 *a)
{
    u8 *g;

    *(s32 *)(a + 0x14) = f_SpawnClosedClamshellLinkedActor(a);
    f_InitializeActorScript(a, D_80148E68, D_800A3D40);
    f_SetActorAnimation(a, 1, 0);
    *(s16 *)(a + 0x56) = 0x140;
    g = (u8 *)&g_GameState;
    if (g[0x88] == 0xFF) {
        a[0x5E] = 3;
    } else if (g[0x88] == 0) {
        a[0x5E] = 0;
        a[0] = 2;
    } else if (g[0x267]) {
        a[0x5E] = 2;
        a[0] = 2;
    } else {
        a[0x5E] = 1;
        a[0] = 2;
    }
    *(s16 *)(a + 0x80) = 0xAE;
    *(s16 *)(a + 0x82) = 0x15C;
    *(s16 *)(a + 0x84) = 0x96;
    *(s16 *)(a + 0x86) = 0x12C;
}

void func_8013080C(void *arg0) {
    u8 temp_v1;

    S8_AT(arg0, 1) = 1;
    f_QueueClass2Or9ActorForRender();
    f_RunActorScriptInterpreter(arg0);
    f_AdvanceActorAnimationAndStoreCompletion(arg0);
    temp_v1 = U8_AT(arg0, 5);
    switch (temp_v1) {                              /* irregular */
    case 0:
        f_BeginClosedClamshellLinkedInteraction(arg0);
        break;
    case 1:
        f_LoadClosedClamshellLinkedStateScript(arg0);
        break;
    case 2:
        f_AdvanceClosedClamshellLinkedStateAfterScript(arg0);
        break;
    }
    f_UpdateActorScaledOffsetModelTransforms(arg0);
}

s32 func_801308B0(u8 *a) {
    u8 *g;

    switch (a[0x78]) {
    case 0:
        g = (u8 *)&g_GameState;
        a[0x47] = 0;
        g[0x1CF] |= 0x10;
    case 1:
        S16_AT(a, 0x32) -= 4;
        if (S16_AT(a, 0x32) < -0xFEF) {
            S16_AT(a, 0x56) = -ratan2((s16)(0x1768 - U16_AT(a, 0x36)), (s16)(0x2E6B - U16_AT(a, 0x2E)));
            S16_AT(a, 0x48) = rcos(S16_AT(a, 0x56)) >> 4;
            S16_AT(a, 0x4C) = -rsin(S16_AT(a, 0x56)) >> 4;
            S16_AT(a, 0x4A) = -0x2800;
            S16_AT(a, 0x50) = 0x1A0;
            S16_AT(a, 0x44) = 0xC00;
            S16_AT(a, 0x32) = -0xFF0;
            f_SetActorAnimation(a, 0xB, 8);
            f_PlaySoundEffect(2, 3, 0);
            S16_AT(a, 0x32) += 0x46;
            f_SpawnFlaggedTransientEffectAtFixedPosition(0x90A, a + 0x2C, -10);
            S16_AT(a, 0x32) -= 0x46;
            a[0x78]++;
        }
        break;
    case 2:
        if (S16_AT(a, 0x32) >= -0xE54) {
            f_PlaySoundEffect(7, 2, 0);
            S16_AT(a, 0x32) += 0x46;
            f_SpawnFlaggedTransientEffectAtFixedPosition(0x90A, a + 0x2C, -10);
            S16_AT(a, 0x32) -= 0x46;
            a[0x78]++;
        }
    case 3:
        S32_AT(a, 0x2C) += S16_AT(a, 0x48) * S16_AT(a, 0x44);
        S32_AT(a, 0x34) += S16_AT(a, 0x4C) * S16_AT(a, 0x44);
        if (S16_AT(a, 0x2E) <= 0x2E6B) {
            S16_AT(a, 0x2E) = 0x2E6B;
            S16_AT(a, 0x36) = 0x1768;
        }
        S16_AT(a, 0x4A) += S16_AT(a, 0x50);
        if (S16_AT(a, 0x4A) >= 0x2800) {
            S16_AT(a, 0x4A) = 0x2800;
        }
        S32_AT(a, 0x30) += S16_AT(a, 0x4A) << 8;
        if (S16_AT(a, 0x32) < -0xD8C) break;
        S16_AT(a, 0x2E) = 0x2E6B;
        S16_AT(a, 0x32) = -0xD8C;
        S16_AT(a, 0x36) = 0x1768;
        f_SetActorAnimation(a, 0, 8);
        a[0x78]++;
        break;
    case 4:
        {
        s16 k = -0xE54;
        s16 e;
        s32 d;
        d = (s16)(k - U16_AT(a, 0x32)) >> 4;
        e = d;
        if (d >= -0xF) {
            e = -0x10;
        }
        S16_AT(a, 0x32) += e;
        if (S16_AT(a, 0x32) < -0xE53) {
            S16_AT(a, 0x32) = k;
            return 1;
        }
        }
        break;
    }
    return 0;
}

extern u8 g_PresentationBusyFlags;
s32 func_80130BA0(u8 *a)
{
    u8 *p = g_Tomba;
    u8 *b;

    switch (a[0x78]) {
    case 0:
        b = func_80129784(a);
        if (b != 0) {
            *(u8 **)(a + 0x14) = b;
            f_StartTombaScriptedAnimation(p, 0xCF, 2);
            f_QueueItemMessage(0x10, 4);
            f_RemoveItemWithoutMessage(0x10, 1);
            a[0x78]++;
        }
        break;
    case 1:
        if (g_TombaCutsceneControl != 0) {
            f_SetActorAnimation(a, 7, 4);
            a[0x78]++;
        }
        break;
    case 2:
        if ((*(u8 **)(a + 0x38))[4] != 0) {
            (*(u8 **)(a + 0x14))[5] = 1;
            f_StartTombaScriptedAnimation(p, 2, 4);
            a[0x78]++;
        }
        break;
    case 3:
        if (a[0x79] != 1) {
            return 0;
        }
        f_SetActorAnimation(a, 9, 4);
        a[0x78]++;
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
s32 func_80130CE0(u8 *a) {
    u8 *t;
    u8 *p;
    s32 v;
    u8 *g;
    u8 *e;
    u8 *n;

    t = g_Tomba;
    p = *(u8 **)(a + 0x14);
    switch (a[0x78]) {
    case 0:
        if (a[0x79] == 1) {
            v = U16_AT(p, 0x32);
            p[5] = 2;
            S16_AT(a, 0x40) = 0;
            S16_AT(a, 0x60) = v - 0x78;
            a[0x78]++;
        }
        break;
    case 1:
        S16_AT(p, 0x32) -= 4;
        if (S16_AT(a, 0x60) >= S16_AT(p, 0x32)) {
            S16_AT(p, 0x32) = S16_AT(a, 0x60);
            S16_AT(a, 0x40) = 0;
            a[0x78]++;
        }
        break;
    case 2:
        if (++S16_AT(a, 0x40) < 0x15) {
            return 0;
        }
        n = f_SpawnTransientEffectAtFixedPosition(0x91A, p + 0x2C, -10);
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
        S16_AT(p, 0x32) += 4;
        if (S16_AT(p, 0x32) < S16_AT(a, 0x60)) {
            return 0;
        }
        S16_AT(p, 0x32) = S16_AT(a, 0x60);
        p[5] = 1;
        f_SetActorAnimation(a, 7, 4);
        a[0x78]++;
        break;
    case 5:
        if (a[0x79] != 1) {
            return 0;
        }
        f_StartTombaScriptedAnimation(t, 0xCF, 2);
        a[0x78]++;
        break;
    case 6:
        g = g_SceneState;
        if (g[6] != 0) {
            p[5] = 0;
            f_StartTombaScriptedAnimation(t, 2, 4);
            p[4] = 3;
            f_SetActorAnimation(a, 0, 4);
            e = f_SpawnLinkedItemPickupActor(a, 0x11);
            if (e != 0) {
                *(V3_0ce0 *)(e + 0x2C) = *(V3_0ce0 *)(t + 0x2C);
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

s32 func_80130F84(u8 *a) {
    u8 *e = g_Tomba;
    u8 *g;

    switch (a[0x78]) {
    case 0:
        f_StartTombaScriptedAnimation(e, 0xBE, 4);
        a[0x78]++;
    case 1:
        if (((u8 *)S32_AT(e, 0x38))[4] != 2) {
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
        S16_AT(e, 0x2E) = 0x2D3B;
        e[5] = 0;
        e[7] = 0;
        e[6] = 0;
        S16_AT(e, 0x36) = 0x17F6;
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
void f_UpdateWaterTankGiantFishInteraction(u8 *a) {
    s32 d;
    s32 t;
    u8 *r;

    a[1] = 1;
    f_QueueClass2Or9ActorForRender(a);
    switch (a[5]) {
    case 0: {
        u8 *g = (u8 *)&g_GameState;
        a[0x47] = 1;
        if (g[0xCE] != 0xFF) {
            a[5] = 1;
            break;
        }
        if (!(g[0x1CF] & 0x20)) {
            if (!(g[0x1CF] & 0x10)) {
                a[5] = 3;
            } else {
                S16_AT(a, 0x2E) = 0x2E6B;
                S16_AT(a, 0x32) = -0xE54;
                S16_AT(a, 0x36) = 0x1768;
                a[5] = 6;
            }
        } else {
            S16_AT(a, 0x2E) = 0x2DBB;
            S16_AT(a, 0x32) = -0xE54;
            S16_AT(a, 0x36) = 0x1698;
            a[5] = 8;
        }
        break;
    }
    case 1:
        if (a[0x2B] == 3) {
            f_BeginScriptedInteractionAudio(1, 2);
            f_LoadActorScript(a, D_800A3D70);
            a[0x70] = 2;
            a[6] = 0;
            a[5] = 2;
        }
        break;
    case 2:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] != 0xFF) {
            break;
        }
        switch (t = a[6]) {
        case 0: {
            u8 *g = (u8 *)&g_GameState;
            if (g[0x6E] == 0) {
                f_LoadActorScript(a, D_80146694);
                if (g[0x2E3] == 0) {
                    a[6] = 1;
                } else {
                    a[6] = 2;
                }
            } else if (g[0x2E3] == 0) {
                a[0x7A] = 0xC;
                f_LoadActorScript(a, D_80146654);
                a[6] = 1;
            } else {
                f_LoadActorScript(a, D_801467FC);
                a[6] = 2;
            }
            a[0x70] = 2;
            break;
        }
        case 2:
            if (g_EventOpenTheWaterGate == 0xFF) {
                a[0x7A] = 0xF;
            } else {
                a[0x7A] = 0xE;
            }
            f_LoadActorScript(a, D_80146644);
            a[0x70] = 2;
            a[6]++;
            break;
        case 1:
        case 3:
            a[5] = t;
            break;
        }
        break;
    case 3: {
        u8 *g = (u8 *)&g_GameState;
        if (g[0x1CF] & 8) {
            if (g[0xCE] != 0xFF) {
                break;
            }
            f_ResetTombaControlState(g_Tomba);
            f_BeginScriptedInteractionAudio(1, 2);
            f_LoadActorScript(a, D_801468F4);
            a[0x70] = 2;
            a[6] = 0;
            a[5] = 5;
        } else if (a[0x2B] == 3) {
            f_BeginScriptedInteractionAudio(1, 2);
            f_LoadActorScript(a, D_800A3D70);
            a[0x70] = 2;
            a[6] = 0;
            a[5] = 4;
        }
        break;
    }
    case 4:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] != 0xFF) {
            break;
        }
        switch (a[6]) {
        case 0:
            if (g_EventOpenTheWaterGate == 0xFF) {
                a[0x7A] = 0xF;
            } else {
                a[0x7A] = 0xE;
            }
            f_LoadActorScript(a, D_80146644);
            a[0x70] = 2;
            a[6]++;
            break;
        case 1:
            a[5] = 3;
            break;
        }
        break;
    case 5:
        if (a[6] == 0) {
            f_RunActorScriptInterpreter(a);
            if (a[0x70] == 0xFF) {
                a[0x47] = 1;
                a[5] = 6;
            }
        }
        break;
    case 6:
        if (a[0x2B] == 3) {
            f_BeginScriptedInteractionAudio(1, 2);
            f_LoadActorScript(a, D_800A3D70);
            a[0x70] = 2;
            a[6] = 0;
            a[5] = 7;
        }
        break;
    case 7:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] != 0xFF) {
            break;
        }
        switch (a[6]) {
        case 0:
            f_LoadActorScript(a, D_80146954);
            a[0x70] = 2;
            a[6]++;
            break;
        case 1:
            a[5] = 8;
            break;
        }
        break;
    case 8:
        if (a[0x2B] == 3) {
            f_BeginScriptedInteractionAudio(1, 2);
            f_LoadActorScript(a, D_800A3D70);
            a[0x70] = 2;
            a[6] = 0;
            a[5] = 9;
        }
        break;
    case 9:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] != 0xFF) {
            break;
        }
        switch (a[6]) {
        case 0:
            if (g_EventTheBrokenUpMermaidHarp == 0) {
                f_LoadActorScript(a, D_8014682C);
                a[6] = 1;
            } else {
                a[0x7A] = 9;
                f_LoadActorScript(a, D_80146674);
                a[6] = 2;
            }
            a[0x70] = 2;
            break;
        case 1:
            f_LoadActorScript(a, D_8014683C);
            a[0x70] = 2;
            a[6] = 2;
            break;
        case 2:
            a[5] = 8;
            break;
        }
        break;
    }
    switch (a[0x46]) {
    case 0:
    case 2:
    case 3:
    case 4:
    case 6:
    case 7:
    case 9:
        if (!(g_FrameCounter_u16 & 0x1F) && a[0x47] != 0) {
            if (a[5] < 6) {
                d = -0x3C;
            } else {
                d = 0x64;
            }
            S16_AT(a, 0x32) += d;
            r = (u8 *)func_8011B344(a + 0x2C, -0xA, 0x14, 0xC8);
            S16_AT(a, 0x32) -= d;
            if (r != 0) {
                r[0x28] |= 0x80;
            }
        }
        break;
    }
    f_AdvanceActorAnimationAndStoreCompletion(a);
}

s32 func_8013169C(u8 *a) {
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

s32 func_80131964(u8 *a) {
    s32 d;

    switch (a[0x78]) {
    case 0:
        S16_AT(a, 0x56) = -ratan2((s16)(0x1750 - U16_AT(a, 0x36)), (s16)(0x3332 - U16_AT(a, 0x2E)));
        S16_AT(a, 0x48) = rcos(S16_AT(a, 0x56)) >> 4;
        S16_AT(a, 0x4C) = -rsin(S16_AT(a, 0x56)) >> 4;
        S16_AT(a, 0x4A) = -0x1800;
        S16_AT(a, 0x50) = 0x1A0;
        S16_AT(a, 0x44) = 0xC00;
        f_SetActorAnimation(a, 0xB, 8);
        a[0x78]++;
        break;
    case 1:
        S32_AT(a, 0x2C) += S16_AT(a, 0x48) * S16_AT(a, 0x44);
        S32_AT(a, 0x34) += S16_AT(a, 0x4C) * S16_AT(a, 0x44);
        if (S16_AT(a, 0x2E) <= 0x3332) {
            S16_AT(a, 0x2E) = 0x3332;
            S16_AT(a, 0x36) = 0x1750;
        }
        S16_AT(a, 0x4A) += S16_AT(a, 0x50);
        if (S16_AT(a, 0x4A) >= 0x3800) {
            S16_AT(a, 0x4A) = 0x3800;
        }
        S32_AT(a, 0x30) += S16_AT(a, 0x4A) << 8;
        if (S16_AT(a, 0x32) < -0x2104) break;
        S16_AT(a, 0x2E) = 0x3332;
        S16_AT(a, 0x32) = -0x2104;
        S16_AT(a, 0x36) = 0x1750;
        f_SetActorAnimation(a, 0, 8);
        f_PlaySoundEffect(7, 2, 0);
        S16_AT(a, 0x32) += 0x46;
        f_SpawnFlaggedTransientEffectAtFixedPosition(0x90A, a + 0x2C, -10);
        S16_AT(a, 0x32) -= 0x46;
        a[0x78]++;
        break;
    case 2:
        {
        s16 k = -0x21CC;
        s16 e;
        d = (s16)(k - U16_AT(a, 0x32)) >> 4;
        e = d;
        if (d >= -0xF) {
            e = -0x10;
        }
        S16_AT(a, 0x32) += e;
        if (S16_AT(a, 0x32) < -0x21CB) {
            S16_AT(a, 0x32) = k;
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
void f_UpdateSleepingGiantFishInteraction(u8 *a) {
    u8 *g;
    u8 *e;
    s16 m;
    s16 k;
    s16 d;
    s16 half;
    s32 n;
    s32 q;
    s32 t;

    n = a[5];
    switch (n) {
    case 0:
        g = (u8 *)&g_GameState;
        a[0xBF] = 0;
        if (g[0x72] == 0xFF) {
            S16_AT(a, 0x2E) = 0x3481;
            S16_AT(a, 0x36) = -0x22C2;
            S16_AT(a, 0x32) = 0x169C;
            a[5] = 4;
        } else {
            S16_AT(a, 0x2E) = 0x3332;
            S16_AT(a, 0x36) = 0x1750;
            if (g[0x72] == 0) {
                S16_AT(a, 0x32) = -0x2104;
                a[5] = 1;
            } else {
                S16_AT(a, 0x32) = -0x21CC;
                a[5] = 2;
            }
        }
        a[6] = 0;
        break;
    case 1:
        q = a[6];
        switch (q) {
        case 0:
            if (D_800BFA3B != 1) {
                return;
            }
            a[6] = 1;
            break;
        case 1:
            a[1] = 1;
            f_QueueClass2Or9ActorForRender(a);
            k = -0x21CC;
            d = (s16)(k - U16_AT(a, 0x32)) >> 4;
            if (d >= -0xF) {
                d = -0x10;
            }
            S16_AT(a, 0x32) += d;
            if (S16_AT(a, 0x32) < -0x21CB) {
                S16_AT(a, 0x32) = k;
                if (g_EventTheBrokenUpMermaidHarp == 0) {
                    f_LoadActorScript(a, D_8014683C);
                } else {
                    f_LoadActorScript(a, D_801468DC);
                }
                a[0x70] = 2;
                a[6]++;
            }
            break;
        case 2:
            a[1] = 1;
            f_QueueClass2Or9ActorForRender(a);
            f_RunActorScriptInterpreter(a);
            if (a[0x70] == 0xFF) {
                D_800BFA3B = 2;
                a[6] = 0;
                a[5]++;
            }
            break;
        }
        break;
    case 2:
        if (f_TestAndQueueActorForRender(a)) {
            t = a[0x2B];
            if (t == 3) {
                f_BeginScriptedInteractionAudio(1, 2);
                f_LoadActorScript(a, D_800A3D90_u8Array);
                a[0x70] = 2;
                a[6] = 0;
                a[5] = t;
                a[0xBF] = 0;
            }
        }
        break;
    case 3:
        f_RunActorScriptInterpreter(a);
        switch (a[6]) {
        case 0:
            n = 1;
            a[1] = n;
            if (a[0x70] == 0xFF) {
                if (D_800BFB58 != 0) {
                    f_LoadActorScript(a, D_80146ACC);
                    a[0x5F] = n;
                    a[6] = 2;
                } else {
                    a[0x7A] = 9;
                    f_LoadActorScript(a, D_80146674);
                    a[6] = n;
                }
                a[0x70] = 2;
            }
            break;
        case 1:
            a[1] = 1;
            if (a[0x70] == 0xFF) {
                a[5] = 2;
            }
            break;
        case 2:
            a[1] = 1;
            if (D_800BFA3B >= 0xB) {
                a[6]++;
            }
            break;
        case 3:
            a[1] = a[0x5F];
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
                a[6]++;
                break;
            }
            if (D_800BFA3B < 0x15) {
                e = g_CameraState_u8Array;
                S16_AT(e, 0x3A) = U16_AT(a, 0x4E);
                S16_AT(e, 0x3E) = U16_AT(a, 0x50);
                S16_AT(e, 0x42) = U16_AT(a, 0x52);
                half = m >> 1;
                if (m != 0) {
                    S16_AT(e, 0x3A) += half - (m & rand());
                    S16_AT(e, 0x3E) += half - (m & rand());
                    S16_AT(e, 0x42) += half - (m & rand());
                }
            }
            break;
        case 4:
            a[1] = 1;
            if (a[0x70] == 0xFF) {
                a[5] = 0;
                a[0x5E] = 2;
            }
            break;
        }
        if (a[1] != 0) {
            f_QueueClass2Or9ActorForRender(a);
        }
        break;
    }
    f_AdvanceActorAnimationAndStoreCompletion(a);
    if (a[0xBF] != 0) {
        a[8] = 0xC;
    }
}

extern u8 D_80146684[];
/* Runs the post-wake Giant Fish dialogue and chooses its response from Find Another Reflector completion and
 * Water Temple purification state. */
void f_UpdateAwakeGiantFishInteraction(u8 *a) {
    u8 *g;

    switch (a[5]) {
    case 0:
        S16_AT(a, 0x2E) = 0x3332;
        S16_AT(a, 0x32) = -0x21CC;
        a[0x7B] = 0;
        S16_AT(a, 0x36) = 0x1750;
        a[5]++;
    case 1:
        if (f_TestAndQueueActorForRender(a) != 0 && a[0x2B] == 3) {
            f_BeginScriptedInteractionAudio(1, 2);
            f_LoadActorScript(a, D_800A3D90_u8Array);
            a[0x70] = 2;
            a[6] = 0;
            a[5] = 2;
        }
        break;
    case 2:
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            switch (a[6]) {
            case 0:
                g = (u8 *)&g_GameState;
                if (g[0x73] != 0xFF) {
                    a[0x7A] = 0xB;
                } else if (*(u16 *)(g + 0x5E6) & 0x100) {
                    a[0x7A] = 0xD;
                } else {
                    a[0x7A] = 0xC;
                }
                f_LoadActorScript(a, D_80146684);
                a[0x70] = 2;
                a[6]++;
                break;
            case 1:
                a[5] = 1;
                break;
            }
        }
        break;
    }
    f_AdvanceActorAnimationAndStoreCompletion(a);
}

extern s32 g_FileTableEntry18;
extern u8 D_8014168C_u8Array[];
/* Main multipart Giant Fish lifecycle, dispatching initialization, scripted animation, wake-up behavior,
 * rendering, and cleanup around Wake Up the Giant Fish. */
void f_UpdateGiantFishActor(u8 *a)
{
    switch (a[4]) {
    case 0:
        switch (a[3]) {
        case 0:
            if (f_InitializeMultiPartActorModel(a, 0xB, g_FileTableEntry18, D_8014168C_u8Array) != 0) {
                return;
            }
            *(s16 *)(a + 0x80) = 0xAA;
            *(s16 *)(a + 0x82) = 0x154;
            *(s16 *)(a + 0x84) = 0x154;
            *(s16 *)(a + 0x86) = 0x3AC;
            break;
        case 1:
            if (f_InitializeMultiPartActorModel(a, 0xC, g_FileTableEntry18, D_8014168C_u8Array) != 0) {
                return;
            }
            f_SetActorPartModel(*(u8 **)(a + ((a[9] - 1) << 2) + 0xC0), 0x12, 0xB);
            *(s16 *)(a + 0x80) = 0x96;
            *(s16 *)(a + 0x82) = 0x12C;
            *(s16 *)(a + 0x84) = 0x12C;
            *(s16 *)(a + 0x86) = 0x384;
            break;
        }
        *(s32 *)(a + 0x3C) = g_FileTableEntry20;
        f_InitializeActorScript(a, D_80148E68, D_800A3D18);
        a[0x7B] = 0;
        f_SetActorAnimation(a, 0, 0);
        a[0] = 9;
        *(s16 *)(a + 0x56) = 0x92E;
        a[0x2B] = 0;
        a[0x29] = 0;
        *(s16 *)(a + 0x58) = 0;
        *(s16 *)(a + 0x54) = 0;
        if (a[3] == 1) {
            if (g_EventWakeUpTheGiantFish != 0xFF) {
                a[0x5E] = 1;
            } else {
                a[0x5E] = 2;
            }
        } else {
            a[0x5E] = 0;
        }
        a[3] = 2;
        a[4]++;
        break;
    case 1:
        switch (a[0x5E]) {
        case 0:
            f_UpdateWaterTankGiantFishInteraction(a);
            break;
        case 1:
            f_UpdateSleepingGiantFishInteraction(a);
            break;
        case 2:
            f_UpdateAwakeGiantFishInteraction(a);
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

extern u8 D_800BFB53;
s32 func_80132468(void)
{
    if (D_800BFB53 != 0) {
        return 0x3;
    }
    return 0x2;
}

extern s16 g_TombaTargetYaw;
s32 func_80132488(u8 *a) {
    u8 *g = g_Tomba;
    s16 v;
    switch (a[0x78]) {
    case 0:
        f_SetTombaAnimation(g, 2, 4);
        g_ScriptedButtonsHeld = 0;
        g_TombaTargetYaw = 0;
        g[5] = 0x1F;
        g[6] = 0;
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
s32 func_80132564(u8 *a)
{
    u8 *t = g_Tomba;

    switch (a[0x78]) {
    case 0:
        if (!(*(u16 *)(t + 0x17E) & 0x180)) {
            return 1;
        }
        D_800BF81E = 0;
        t[4] = 4;
        t[5] = 0x21;
        t[6] = 0;
        t[7] = 0;
        D_1F80023C = *(s32 *)(t + 4);
        f_QueueItemMessage(t[0x6F], 3);
        t[0x6F] = 0;
        t[5] = 0x3A;
        t[6] = 0;
        a[0x78]++;
        break;
    case 1:
        if (t[5] == 0x21) {
            return 1;
        }
        break;
    }
    return 0;
}

s32 func_8013263C(u8 *a)
{
    u8 *t = g_Tomba;

    switch (a[0x78]) {
    case 0:
        D_800BF81E = 0;
        t[4] = 4;
        t[5] = 0x21;
        t[6] = 0;
        t[7] = 0;
        D_1F80023C = *(s32 *)(t + 4);
        if (t[0x6F] == 0) {
            f_QueueItemMessage(0x11, 0);
        } else {
            func_8004EDDC(t[0x6F], 0x11);
        }
        t[0x6F] = 0x11;
        t[5] = 0x3A;
        t[6] = 0;
        a[0x78]++;
        break;
    case 1:
        if (t[5] == 0x21) {
            return 1;
        }
        break;
    }
    return 0;
}

s32 func_8013271C(void *arg0) {
    if (S16_AT(arg0, 0x72) != 0) {
        S8_AT(arg0, 0xBF) = 1;
    } else {
        S8_AT(arg0, 0xBF) = 0;
    }
    return 1;
}

s32 func_80132740(void *arg0) {
    U8_AT(arg0, 0x7B) = (u8) U8_AT(arg0, 0x72);
    return 1;
}

s32 func_80132754(s32 arg0) {
    void *temp_v0;

    temp_v0 = f_SpawnTransientEffectAtShortPosition(0x919, 0, -0x1E);
    if (temp_v0 != NULL) {
        S32_AT(temp_v0, 0x10) = arg0;
    }
    return 1;
}

s32 func_80132794(void *arg0) {
    U8_AT(arg0, 0x5F) = (u8) U8_AT(arg0, 0x72);
    return 1;
}

extern u8 D_801416E4[];
extern u8 D_80146DDC[];
s32 func_801352CC(u8 *a);
s32 func_80135354(void *a0);
void func_80134F68(u8 *a);
void func_8013500C(void *arg0);
void func_801350D8(void *arg0);
void func_801327A8(u8 *a)
{
    u8 *g;

    switch (a[4]) {
    case 0:
        g = g_FileTable;
        if (f_InitializeMultiPartActorModel(a, 0xF, *(s32 *)(g + 0x64), D_801416E4) != 0) {
            break;
        }
        *(s32 *)(a + 0x3C) = *(s32 *)(g + 0x68);
        f_SetActorPartModel(*(u8 **)(a + 0xC4), 0x19, 0x10);
        func_80135630(a, 0, 0);
        *(s16 *)(a + 0x6E) = -1;
        a[4]++;
        a[0] = 1;
        a[0x2B] = 0;
        a[0x29] = 0;
        a[0x5F] = 0;
        a[0x5E] = 0;
        a[0xBF] = 0;
        a[0x46] = 0;
        a[0x47] = 0;
        *(s16 *)(a + 0x54) = 0;
        *(s16 *)(a + 0x58) = 0;
        *(s16 *)(a + 0x74) = 0;
        *(s16 *)(a + 0x78) = 0;
        a[0x2A] = D_80146DDC[a[3]];
        f_ResolveActorAreaPlanePosition(a);
        func_8012DE84(a, *(s16 *)(a + 0x32));
        *(s16 *)(a + 0x32) = g_GroundHeight_s16 + 0x28;
        *(s16 *)(a + 0x7A) = g_GroundHeight_s16;
        *(s16 *)(a + 0x7C) = *(s16 *)(a + 0x2E);
        *(s16 *)(a + 0x7E) = *(s16 *)(a + 0x36);
        f_ApplyTerrainProfileOrientationToActor(a);
        *(s16 *)(a + 0x60) = g_GroundYaw_s16;
        *(s16 *)(a + 0x56) = g_GroundYaw_s16;
        a[0xBE] = 0;
        if (func_801352CC(a) != 0) {
            *(s16 *)(a + 0x56) = (g_GroundYaw_s16 + 0x800) & 0xFFF;
            a[0xBE] ^= 1;
        }
        break;
    case 1:
        func_80135354(a);
        if (a[0x2B] != 0) {
            a[0x2B]--;
        } else {
            if (g_UsingItem != 0 || g_ScriptedInteractionMode != 0) {
                break;
            }
            *(s16 *)(a + 0x6A) = f_AdvanceActorSkeletalAnimation(a);
            switch (a[5]) {
            case 0:
                func_80134E44(a);
                break;
            case 1:
                func_80132BC8(a);
                break;
            case 2:
                func_80132DD4(a);
                break;
            case 3:
                func_80132F90(a);
                break;
            case 4:
                func_80134F68(a);
                break;
            case 5:
                func_8013500C(a);
                break;
            case 6:
                func_801331A8(a);
                break;
            case 7:
                func_8013342C(a);
                break;
            case 8:
                func_801336F0(a);
                break;
            case 9:
                func_80133CB8(a);
                break;
            case 10:
                func_80133E8C(a);
                break;
            }
        }
        if (a[1] != 0) {
            f_UpdateActorScaledOffsetModelTransforms(a);
        }
        a[0x29] = 0;
        a[0x5F] = 0;
        break;
    case 2:
        switch (a[5]) {
        case 0:
        case 4:
        case 5:
        case 6:
            func_80135354(a);
            if (g_UsingItem != 0 || g_ScriptedInteractionMode != 0) {
                break;
            }
            if (*(s16 *)(a + 0x74) == 0) {
                f_AdvanceActorSkeletalAnimation(a);
            }
            func_8013404C(a);
            break;
        case 1:
            f_TestAndQueueActorForRender(a);
            f_AdvanceActorSkeletalAnimation(a);
            func_801350D8(a);
            break;
        case 10:
            if ((s16)func_8012E1A4(a) != 0) {
                a[4] = 3;
                return;
            }
            a[5] = 2;
            goto c2;
        case 11:
            if (f_SpawnIceCandyPickup(a, *(u8 **)(a + 0xC0), 2) != 0) {
                a[4] = 3;
                return;
            }
            a[5] = 2;
        case 2:
        case 7:
        case 8:
        c2:
            f_TestAndQueueActorForRender(a);
            func_801345B4(a);
            break;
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
            break;
        }
        f_DestroyActor(a);
        break;
    }
}

s32 func_80135158();
s32 func_80134904(u8 *a);
extern u8 D_80146DE4[][16];
extern u8 D_80146E14[][16];
void func_80132BC8(u8 *a) {
    s32 r, k, t;

    if (func_80135158(a) == -1) return;
    r = func_80134904(a);
    func_80135574(a, 0x14, 0xC8);
    switch (a[6]) {
    case 0:
        func_80135630(a, 2, 2);
        S16_AT(a, 0x40) = 0x1E;
        a[6]++;
        break;
    case 1:
        if (--S16_AT(a, 0x40) > 0) break;
        func_80135630(a, 1, 2);
        S16_AT(a, 0x40) = 0x5A;
        if (func_801352CC(a) != 0) {
            S16_AT(a, 0x6E) = 0;
            a[6]++;
        } else {
            a[6] = 3;
        }
        break;
    case 2:
        if (func_80134814(a) != 0) {
            a[6]++;
        }
        break;
    case 3:
        if (func_801352CC(a) != 0) {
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

s32 func_80135158();
void func_80132DD4(u8 *a) {
    s32 st = a[6];
    s32 f = 0;

    switch (st) {
    case 0:
        if (func_80135158(a) == -1) break;
        S16_AT(a, 0x44) = 0xC00;
        func_80135630(a, 3, 6);
        a[6]++;
        break;
    case 1:
        if (--S16_AT(a, 0x40) < 11) {
            f = 1;
        } else if (a[0x5F] & 2) {
            f = (a[0xBE] ^ (a[0x5F] & 1)) ^ 1;
        }
        f |= (s16)func_801349CC(a);
        if (func_80135424(a, 0, 0, 8) == -1) break;
        func_801354F4(a);
        if (f) {
            S16_AT(a, 0x40) = 10;
            func_80135630(a, 1, 10);
            a[6]++;
        }
        break;
    case 2:
        S16_AT(a, 0x44) -= 0x100;
        func_801349CC(a);
        if (func_80135424(a, 0, 0, 8) == -1) break;
        func_801354F4(a);
        if (--S16_AT(a, 0x40) == 0) {
            a[5] = 10;
            a[6] = 0;
            S16_AT(a, 0x40) = 2;
        }
        break;
    }
}

s32 func_80135158();
s32 func_80134904(u8 *a);
void func_80132F90(u8 *a) {
    s32 st = a[6];
    s32 f = 0;

    switch (st) {
    case 0:
        if (func_80135158(a) == -1) break;
        func_80135630(a, 0xD, 6);
        a[0x5E] = 1;
        a[6]++;
        func_80134B2C(a, 0, 3);
        break;
    case 1:
        S16_AT(a, 0x32) += 0x14;
        if (S16_AT(a, 0x32) < S16_AT(a, 0x7A) + 0xC8) break;
        S16_AT(a, 0x32) = S16_AT(a, 0x7A) + 0xC8;
        S16_AT(a, 0x44) = 0x1800;
        S16_AT(a, 0x42) = 0xF;
        func_80135630(a, 4, 6);
        a[6]++;
        break;
    case 2:
        func_80134904(a);
        if (S16_AT(a, 0x70) < 0x259 && --S16_AT(a, 0x42) <= 0) {
            func_80135630(a, 1, 6);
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
        f |= (s16)func_801349CC(a);
        if (func_80135424(a, 0xC8, 0, 8) == -1) break;
        func_801354F4(a);
        if (f) {
            a[5] = 9;
            a[6] = 0;
        }
        break;
    }
}

s32 func_80135158();
extern u16 D_80146E4C[];
extern u16 D_80146E54[];
void func_801331A8(u8 *a) {
    s32 pos[3];
    s16 v[3];
    u8 *o;
    s16 r;

    if (func_80135158(a) == -1) return;
    func_80135574(a, 0x14, 0xC8);
    switch (a[6]) {
    case 0:
        func_80135630(a, 7, 6);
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
        func_80135194(a);
        a[6]++;
        break;
    case 2:
        if (--S16_AT(a, 0x40) != 0) break;
        v[1] = S16_AT(a, 0x32) - D_80146E4C[S16_AT(a, 0x72)];
        r = D_80146E54[S16_AT(a, 0x72)];
        v[0] = S16_AT(a, 0x2E) + ((rcos(S16_AT(a, 0x56)) * r) >> 12);
        v[2] = S16_AT(a, 0x36) + ((-rsin(S16_AT(a, 0x56)) * r) >> 12);
        func_8012E61C((s16)(S16_AT(a, 0x72) + 1), a, v);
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

s32 func_80135158();
s32 func_80134904(u8 *a);
void func_8013342C(u8 *a) {
    s32 f;

    switch (a[6]) {
    case 0:
        if (func_80135158(a) == -1) break;
        func_80135630(a, 4, 6);
        S16_AT(a, 0x40) = 1;
        a[6]++;
        break;
    case 1:
        if (func_80135158(a) == -1) break;
        if ((s16)func_80135574(a, 0x64, 0x12C) == 0) break;
        if (--S16_AT(a, 0x40) > 0) break;
        S16_AT(a, 0x44) = 0x1E00;
        S16_AT(a, 0x40) = 0x32;
        a[6]++;
        break;
    case 2:
        f = (s16)func_801349CC(a);
        if (func_80135424(a, 0, 1, 5) == -1) break;
        func_801354F4(a);
        if (a[0x5F] & 2) {
            f |= (a[0xBE] ^ (a[0x5F] & 1)) ^ 1;
        }
        if (f & 2) break;
        if (f == 0) {
            if (--S16_AT(a, 0x40) <= 0) {
                f = 1;
            } else if (func_801352CC(a) != 0) {
                func_80134904(a);
                if (S16_AT(a, 0x70) >= 0xC8) {
                    f = 1;
                }
            }
            if (f == 0) break;
        }
        func_80135630(a, 0xC, 0xA);
        S16_AT(a, 0x6E) = 0;
        a[6]++;
        break;
    case 3:
        func_80134B2C(a, 3, 1);
        S16_AT(a, 0x44) -= 0x100;
        func_801349CC(a);
        if (func_80135424(a, 0, 1, 5) == -1) break;
        func_801354F4(a);
        if (func_80134814(a) != 0) {
            S16_AT(a, 0x44) = -S16_AT(a, 0x44);
            a[6]++;
        }
        break;
    case 4:
        func_80134B2C(a, 3, 2);
        S16_AT(a, 0x44) += 0x100;
        if (S16_AT(a, 0x44) >= 0) {
            S16_AT(a, 0x44) = -0x80;
        }
        func_801349CC(a);
        f = func_80135424(a, 0, 1, 5);
        if (f == -1) break;
        func_801354F4(a);
        if (f != 0) {
            a[5] = 10;
            a[6] = 0;
            S16_AT(a, 0x40) = 4;
        }
        break;
    }
}

s32 func_80135158();
s32 func_80134904(u8 *a);
extern s16 g_GroundFlags_s16;
void func_801336F0(u8 *a) {
    s32 r;

    switch (a[6]) {
    case 0:
        if (func_80135158(a) == -1) break;
        func_80135630(a, 0xD, 6);
        a[0x5E] = 1;
        S16_AT(a, 0x40) = 0x2D;
        a[6]++;
        func_80134B2C(a, 0, 3);
        break;
    case 1:
        S16_AT(a, 0x40)--;
        S16_AT(a, 0x32) += 0x14;
        if (S16_AT(a, 0x32) < S16_AT(a, 0x7A) + 0xC8) break;
        S16_AT(a, 0x32) = S16_AT(a, 0x7A) + 0xC8;
        func_80135630(a, 1, 6);
        a[6]++;
        break;
    case 2:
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
        func_80134904(a);
        if (S16_AT(a, 0x70) >= 0x12D) {
            a[5] = 9;
            a[6] = 1;
            break;
        }
        a[6]++;
    case 3:
        if (func_801352CC(a) != 0) {
            S16_AT(a, 0x6E) = 0;
            a[6]++;
            break;
        }
        a[6] = 5;
        break;
    case 4:
        if (func_80134814(a) != 0) {
            a[6]++;
        }
        break;
    case 5:
        if (a[0x47] == 0) {
            S16_AT(a, 0x58) = func_80135230(a);
        } else {
            S16_AT(a, 0x58) = 0x100;
        }
        S16_AT(a, 0x4A) = -0x2400;
        S16_AT(a, 0x44) = (u32)(rsin(S16_AT(a, 0x58)) * 3) >> 1;
        a[0xBF] = 1;
        func_80135630(a, 0xF, 4);
        S16_AT(a, 0x40) = 1;
        a[6]++;
    case 6:
        if (S16_AT(a, 0x7A) >= S16_AT(a, 0x32) - 0x8C) {
            func_80134B2C(a, 0xA, 0);
            a[0x5E] = 0;
            a[6]++;
        }
    case 7:
        func_801349CC(a);
        S16_AT(a, 0x4A) += 0x180;
        if (S16_AT(a, 0x4A) >= 0) {
            func_80135630(a, 0x10, 4);
            S16_AT(a, 0x58) = 0;
            a[6] = 8;
            a[0xBF]++;
        } else if (func_800493E8(a, 0, -0x8C) != 0) {
            func_80135630(a, 0x10, 4);
            S16_AT(a, 0x4A) = 0;
            S16_AT(a, 0x58) = 0;
            a[6] = 8;
            a[0xBF]++;
        }
        func_801354F4(a);
        break;
    case 8:
        func_801349CC(a);
        S16_AT(a, 0x4A) += 0x180;
        if (S16_AT(a, 0x4A) >= 0x1000) {
            S16_AT(a, 0x4A) = 0x1000;
        }
        r = f_ProbeActorTerrainAlongFacing(a, 0, 0x50);
        if (r == 1 || a[0x29] != 0) {
            if (S16_AT(a, 0x40) == 0) {
                if (f_TestWrappedAngleSide((s16)-ratan2((s16)(U16_AT(a, 0x7C) - U16_AT(a, 0x2E)), (s16)(U16_AT(a, 0x7E) - U16_AT(a, 0x36))), S16_AT(a, 0x56), 1) != 0) {
                    a[0xBE] ^= 1;
                    S16_AT(a, 0x56) = (S16_AT(a, 0x56) + 0x800) & 0xFFF;
                }
                S16_AT(a, 0x40)--;
            } else if (S16_AT(a, 0x40) > 0) {
                S16_AT(a, 0x40)--;
            }
            a[0xBF] = 1;
            S16_AT(a, 0x4A) = -0x1400;
            a[6] = 7;
            if (a[1] != 0) {
                f_PlaySoundEffect(0xF, -5, 0);
            }
        } else if (r == 2) {
            if (((*(u16 *)&g_GroundFlags_s16) & 0xF00) == 0x700) {
                a[4] = 3;
                return;
            }
            func_80134B2C(a, 0xA, 0);
            if (a[0x2A] == 0x1C && S16_AT(a, 0x32) < -0x1D4C) {
                func_8012DE84(a, S16_AT(a, 0x32));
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
        func_801354F4(a);
        break;
    case 9:
        S16_AT(a, 0x44) -= 0x100;
        if (S16_AT(a, 0x44) <= 0) {
            S16_AT(a, 0x44) = 0;
        }
        func_801349CC(a);
        S16_AT(a, 0x4A) -= 0x140;
        if (S16_AT(a, 0x4A) > 0) break;
        a[0xBF] = 0;
        func_80135630(a, 1, 6);
        a[6]++;
        break;
    case 10:
        if (func_80135158(a) == -1) break;
        S16_AT(a, 0x32) -= 0x14;
        if (S16_AT(a, 0x32) > S16_AT(a, 0x7A) + 0x28) break;
        S16_AT(a, 0x32) = S16_AT(a, 0x7A) + 0x28;
        func_80134B2C(a, 0, 3);
        if (a[0x47] == 0) {
            a[5] = 0xA;
            a[6] = 1;
        } else {
            a[6] = 0;
        }
        break;
    }
}

s32 func_80135158();
void func_80133CB8(u8 *a) {
    u8 *o;

    if (func_80135158(a) == -1) return;
    switch (a[6]) {
    case 0:
        func_80135630(a, 1, 6);
        a[6]++;
        break;
    case 1:
        if (S16_AT(a, 0x7A) >= S16_AT(a, 0x32) - 0x8C) {
            func_80134B2C(a, 0, 3);
            a[6]++;
        }
    case 2:
        S16_AT(a, 0x32) -= 0x14;
        if (S16_AT(a, 0x32) > S16_AT(a, 0x7A) + 0x28) break;
        S16_AT(a, 0x32) = S16_AT(a, 0x7A) + 0x28;
        func_80135630(a, 5, 6);
        S16_AT(a, 0x40) = 0x3C;
        a[0x5E] = 0;
        a[6] = 3;
        break;
    case 3:
        func_80135574(a, 0x14, 0xC8);
        if (U16_AT(S32_AT(a, 0x38), 4) != 1) break;
        o = f_SpawnTransientEffectAtFixedPosition(0x904, a + 0x2C, -10);
        if (o != NULL) {
            S32_AT(o, 0x10) = (s32)a;
        }
        a[6]++;
        break;
    case 4:
        func_80135574(a, 0x14, 0xC8);
        if (--S16_AT(a, 0x40) > 0) break;
        if (S16_AT(a, 0x78) == 0) {
            a[5] = 10;
            a[6] = 0;
            S16_AT(a, 0x40) = 6;
        } else {
            a[5] = 0;
            a[6] = 0;
            f_SetActorPartModel(S32_AT(a, 0xC4), 0x19, 0x10);
            func_80135630(a, 0, 6);
            S16_AT(a, 0x78) = 0;
        }
        break;
    }
}

s32 func_80135158();
s32 func_80134904(u8 *a);
void func_80133E8C(u8 *a) {
    s32 st;
    s16 dx, dz;

    if (func_80135158(a) == -1) return;
    func_80135574(a, 0x14, 0xC8);
    st = a[6];
    switch (st) {
    case 0:
        func_80135630(a, 2, S16_AT(a, 0x40));
    case 1:
        S16_AT(a, 0x40) = 0x5A;
        a[6] = 2;
        break;
    case 2:
        if (func_80134904(a) != 0) goto hit;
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
        if (func_80134814(a) != 0) {
            a[5] = 3;
            a[6] = 0;
        }
        break;
    }
}

#define SPH(x) (*(s16 *)(x))
#define SPHU(x) (*(u16 *)(x))
void func_8013404C(u8 *a) {
    s32 r;
    u16 v;

    f_ResolveActorAreaPlanePosition(a);
    switch (a[6]) {
    case 0:
        if (a[1] != 0) {
            f_PlaySoundEffect(0x84, 0, 0);
        }
        if (!(a[0x1B] & 0x40)) {
            f_SpawnLinkedActorSpriteRingEffect(a, S32_AT(a, 0xC0), -0x64, 0);
            a[0x1B] |= 0x40;
        }
        f_SetActorPartModel(S32_AT(a, 0xC4), 0x19, 0xF);
        func_80135630(a, 0x12, 0);
        f_ApplyAreaPlaneDirectionToActor(a);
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
        if (S16_AT(a, 0x32) >= S16_AT(a, 0x7A)) {
            a[6] = 3;
            a[0x46] = 0;
            func_80135630(a, 0x11, 8);
            break;
        }
        a[6]++;
        break;
    case 1:
        S16_AT(a, 0x4A) += S16_AT(a, 0x50);
        if (S16_AT(a, 0x4A) >= 0x1800) {
            S16_AT(a, 0x4A) = 0x1800;
        }
        S16_AT(a, 0x32) += S16_AT(a, 0x4A) >> 7;
        r = f_ProbeActorTerrainAlongFacing(a, 0, 0x50);
        if (r == 1 || a[0x29] != 0) {
            a[0x46] = 1;
            a[6] = 4;
        } else if (r == 2) {
            if (((*(u16 *)&g_GroundFlags_s16) & 0xF00) == 0x700) {
                a[4] = 3;
                return;
            }
            if (a[3] >= 4 && g_GroundHeight_s16 >= -0x1388) {
                if (a[1] != 0) {
                    f_PlaySoundEffect(0x1B, 0, 0);
                    f_SpawnActorImpactEffectPair(a + 0x2C);
                }
                a[4] = 3;
                return;
            }
            func_80134B2C(a, 0, 3);
            if (a[0x2A] == 0x1C && S16_AT(a, 0x32) < -0x1D4C) {
                a[0x47] = 1;
            } else {
                a[0x47] = 0;
            }
            a[0x46] = 0;
            S16_AT(a, 0x7A) = (*(u16 *)&g_GroundHeight_s16);
            func_80135630(a, 0x11, 8);
            S16_AT(a, 0x50) = 0x180;
            a[6]++;
        }
        func_801354F4(a);
        break;
    case 2:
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
    case 4:
        if (a[0x46] == 0) {
            func_8012DE84(a, S16_AT(a, 0x32));
            if ((u16)(U16_AT(a, 0x7A) - (*(u16 *)&g_GroundHeight_s16) + 0x140) < 0x281) {
                S16_AT(a, 0x7A) = (*(u16 *)&g_GroundHeight_s16);
                func_80135574(a, 0x64, 0x12C);
            } else {
                S16_AT(a, 0x4A) = 0;
                a[6] = 1;
                func_80135630(a, 0x12, 4);
            }
        } else {
            S16_AT(a, 0x32) += 8;
            if (f_ProbeActorTerrainAlongFacing(a, 0, 0x50) == 2 && g_GroundHeight_s16 <= S16_AT(a, 0x32) && ((*(u16 *)&g_GroundFlags_s16) & 0xF00) == 0x100) {
                a[0x46] = 0;
                S16_AT(a, 0x7A) = (*(u16 *)&g_GroundHeight_s16);
            }
        }
        if (--S16_AT(a, 0x40) != 0) break;
        a[0] = 1;
        a[4] = 1;
        f_SetActorPartModel(S32_AT(a, 0xC4), 0x19, 1);
        if (a[0x46] == 0) {
            if (a[0x47] == 0) {
                a[5] = 1;
                a[6] = 1;
                func_80135630(a, 1, 6);
                S16_AT(a, 0x40) = 0x1E;
            } else {
                a[5] = 8;
                a[6] = 0;
            }
        } else {
            a[5] = 8;
            a[6] = 8;
            func_80135630(a, 0x10, 8);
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

void func_801345B4(u8 *a) {
    s32 dx, dy, dz;

    switch (a[6]) {
    case 0:
        a[0x2A] = g_TombaZone_s8Array;
        a[0x1B] &= 0xBF;
        f_SetActorPartModel(S32_AT(a, 0xC4), 0x19, 0xF);
        func_80135630(a, 0x14, 0);
        if (f_TestWrappedAngleSide(a[0x2B] << 4, S16_AT(a, 0x56), 0) != 0) {
            S16_AT(a, 0x48) = -rcos(S16_AT(a, 0x56)) >> 4;
            S16_AT(a, 0x4C) = rsin(S16_AT(a, 0x56)) >> 4;
        } else {
            S16_AT(a, 0x48) = rcos(S16_AT(a, 0x56)) >> 4;
            S16_AT(a, 0x4C) = -rsin(S16_AT(a, 0x56)) >> 4;
        }
        S16_AT(a, 0x4A) = -0x200;
        S16_AT(a, 0x44) = 0x1000;
        switch (a[5]) {
        case 7:
            f_SetActorRenderTint(a, 0x60, 0x60, 0x81);
            break;
        case 8:
            f_SetActorRenderTint(a, 0xFF, 0x40, 0x40);
            break;
        }
        if (a[1] != 0) {
            f_PlaySoundEffect(0x86, 0, 0);
        }
        S16_AT(a, 0x40) = 0x14;
        a[6]++;
        break;
    case 1:
        S32_AT(a, 0x2C) += S16_AT(a, 0x48) * S16_AT(a, 0x44);
        S32_AT(a, 0x34) += S16_AT(a, 0x4C) * S16_AT(a, 0x44);
        S32_AT(a, 0x30) += S16_AT(a, 0x4A) * S16_AT(a, 0x44);
        S16_AT(a, 0x58) += 0x180;
        f_ResolveActorAreaPlanePosition(a);
        if (S16_AT(a, 0x40) != 0) {
            S16_AT(a, 0x40)--;
        } else if (f_ClassifyActorDirectionalTerrainAlongFacing(a, 0x5A, 0x5A) != 0) {
            if (a[1] != 0) {
                f_PlaySoundEffect(0x1B, 0, 0);
                f_SpawnActorImpactEffectPair(a + 0x2C);
            }
            a[4] = 3;
            break;
        }
        S16_AT(a, 0x4A) += 0x30;
        if (S16_AT(a, 0x4A) > 0x1000) {
            S16_AT(a, 0x4A) = 0x1000;
        }
        break;
    }
}

s32 func_80134814(T4814 *a)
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
extern s32 func_80135388();
s32 func_80134904(u8 *a)
{
    s16 dx, dz;
    s16 d;

    if (g_Tomba_appearanceFlags & 0x8200) {
        return 0;
    }
    if (!func_80135388(a)) {
        return 0;
    }
    dx = g_TombaX_u16 - *(u16 *)(a + 0x2E);
    dz = g_TombaZ_u16 - *(u16 *)(a + 0x36);
    d = SquareRoot0(dx * dx + dz * dz);
    *(s16 *)(a + 0x70) = d;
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

s32 func_801349CC(u8 *a)
{
    s16 v;
    s16 ang;

    if (a[0xBE] == 0) {
        v = *(u16 *)(a + 0x44);
        ang = *(u16 *)(a + 0x60);
    } else {
        v = -*(u16 *)(a + 0x44);
        ang = (*(u16 *)(a + 0x60) + 0x800) & 0xFFF;
    }
    *(s32 *)(a + 0x2C) += *(s16 *)(a + 0x48) * v;
    *(s32 *)(a + 0x34) += *(s16 *)(a + 0x4C) * v;
    if (a[0xBF]) {
        *(s16 *)(a + 0x32) += *(s16 *)(a + 0x4A) >> 7;
    } else {
        *(s32 *)(a + 0x30) += *(s16 *)(a + 0x4A) * v;
        *(s16 *)(a + 0x32) += 8;
    }
    f_ResolveActorAreaPlanePosition(a);
    if (f_ResolveActorRadialTerrainContact(a, 0x64, 0, ang)) {
        return 1;
    }
    if (f_TestActorRadialTerrainContact(a, 0x12C, 0, ang)) {
        return 1;
    }
    f_ClassifyActorTerrainAtOffset(a, 0x1F4, 0x8C, ang);
    return *(s16 *)(a + 0x32) < g_GroundHeight_s16 - 0x1F4;
}

void func_80134B2C(u8 *a, s32 k, s32 mode) {
    s16 w[6];
    s16 v[3];
    s16 ang;
    if (a[1] == 0) {
        return;
    }
    switch (mode) {
    case 0:
        v[0] = U16_AT(a, 0x2E);
        v[2] = U16_AT(a, 0x36);
        v[1] = U16_AT(a, 0x7A);
        func_8011BD98(9, v, k);
        f_PlaySoundEffect(7, 7, -0x28);
        break;
    case 1:
    case 2:
        if (*(u16 *)g_FrameCounter & 1) {
            if (mode & 2) {
                mode = 0;
            }
            if (a[0xBE] == 0) {
                mode ^= 1;
            }
            if (mode != 0) {
                ang = U16_AT(a, 0x60) + 0x800;
            } else {
                ang = U16_AT(a, 0x60);
            }
            v[0] = U16_AT(a, 0x2E) + ((rcos(ang) << 6) >> 12);
            v[2] = U16_AT(a, 0x36) - ((rsin(ang) << 6) >> 12);
            v[1] = U16_AT(a, 0x7A);
            func_8011C0C0(0xA, v, k, ang);
        }
        if ((*(u16 *)g_FrameCounter & 3) == 0) {
            f_PlaySoundEffect(7, 5, -0x4B);
        }
        break;
    case 3:
        w[1] = U16_AT(a, 0x2E);
        w[5] = U16_AT(a, 0x36);
        w[3] = U16_AT(a, 0x7A);
        func_8011B344(w, -0xA, 0x14, 0x64);
        f_PlaySoundEffect(0x88, 8, -0x32);
        break;
    }
}

extern u8 D_80149190[];
extern s16 D_80146E7C;
extern s16 D_80146E88[][3];
s32 func_80134CEC(u8 *a) {
    s16 *t;

    func_8012DE84(a, S16_AT(a, 0x32));
    if (S16_AT(a, 0x7A) < g_GroundHeight_s16 - 0x1F4) {
        a[5] = 8;
        a[6] = 8;
        S16_AT(a, 0x40) = 0;
        f_StartActorSkeletalAnimationBlend(a, D_80149190, 0x10, 4);
        {
            s32 i = D_80146E7C;
            s16 (*tbl)[3] = D_80146E88;

            t = tbl[i];
        }
        U16_AT(a, 0x80) = t[0];
        S16_AT(a, 0x82) = t[0] * 2;
        U16_AT(a, 0x84) = t[1];
        U16_AT(a, 0x86) = t[2];
        if (S16_AT(a, 0x6E) != -1) {
            S16_AT(a, 0x6E) = -1;
        }
        if (S16_AT(a, 0x7A) < -0x1B57) {
            a[0xBE] = 1;
        } else if (S16_AT(a, 0x7A) < -0x157C) {
            a[0xBE] = 0;
        } else {
            a[0xBE] = 1;
        }
        if (a[0xBE] != 0) {
            U16_AT(a, 0x56) = (U16_AT(a, 0x60) + 0x800) & 0xFFF;
        } else {
            U16_AT(a, 0x56) = U16_AT(a, 0x60);
        }
        S16_AT(a, 0x44) = 0x1000;
        S16_AT(a, 0x4A) = 0;
        a[0xBF] = 2;
        return 1;
    }
    S16_AT(a, 0x7A) = g_GroundHeight_s16;
    return 0;
}

s32 func_80135158();
void func_80134E44(u8 *a) {
    s32 r;

    if (func_80135158(a) == -1) return;
    r = func_80134904(a);
    func_80135574(a, 100, 300);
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
            func_80135630(a, 1, 6);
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

void func_80134F68(u8 *a)
{
    if (func_80135158(a) != -1) {
        func_80135574(a, 0x14, 0xC8);
        switch (a[6]) {
        case 0:
            func_80135630(a, 2, 4);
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

void func_8013500C(void *arg0) {
    u16 temp_v0;
    u8 temp_v1;

    if (func_80135158() != -1) {
        func_80135574(arg0, 0x64, 0x12C);
        temp_v1 = U8_AT(arg0, 6);
        switch (temp_v1) {                          /* irregular */
        case 0:
            f_SetActorPartModel(S32_AT(arg0, 0xC4), 0x19, 0x10);
            func_80135630(arg0, 0, 6);
            U8_AT(arg0, 6) = (u8) (U8_AT(arg0, 6) + 1);
            return;
        case 1:
            temp_v0 = U16_AT(arg0, 0x40) - 1;
            U16_AT(arg0, 0x40) = temp_v0;
            if ((temp_v0 << 0x10) == 0) {
                f_SetActorPartModel(S32_AT(arg0, 0xC4), 0x19, 1);
                S8_AT(arg0, 5) = 0xA;
                U8_AT(arg0, 6) = 0U;
                U16_AT(arg0, 0x40) = 6U;
            }
            break;
        }
    }
}

void func_801350D8(void *arg0) {
    if (U8_AT(arg0, 6) == 0) {
        U8_AT(arg0, 0x1B) = (u8) (U8_AT(arg0, 0x1B) & 0xBF);
        f_SetActorPartModel(S32_AT(arg0, 0xC4), 0x19, 0xF);
        func_80135630(arg0, 0x12, 4);
        f_AddEvilPigRobePower(8);
        f_PlaySoundEffect(0x85, 0, 0);
        U8_AT(arg0, 6) = (u8) (U8_AT(arg0, 6) + 1);
    }
}

s32 func_80135158(void *a0)
{
    f_ResolveActorAreaPlanePosition(a0);
    if (func_80134CEC(a0) != 0) {
        return -1;
    }
    return 0;
}

void func_80135194(void *arg0) {
    s16 temp_v0;

    if (((s32 (*)())func_80134904)() < 2) {
        if (S16_AT(arg0, 0x70) < 0x47F) {
            S16_AT(arg0, 0x72) = 1;
        } else {
            goto block_4;
        }
    } else {
        temp_v0 = func_80135230(arg0);
        if (temp_v0 < 0x1FE) {
block_4:
            S16_AT(arg0, 0x72) = 2;
        } else if (temp_v0 < 0x352) {
            S16_AT(arg0, 0x72) = 1;
        } else {
            S16_AT(arg0, 0x72) = 0;
        }
    }
    func_80135630(arg0, S16_AT(arg0, 0x72) + 8, 4);
}

s32 func_80135230(u8 *a)
{
    s16 dx = g_TombaX_s8Array - *(s16 *)(a + 0x2E);
    s16 dz = g_TombaZ_s8Array - *(s16 *)(a + 0x36);
    s16 dy = g_TombaY - *(s16 *)(a + 0x32);
    return (ratan2((s16)dy, (s16)SquareRoot0(dx * dx + dz * dz)) + 0x400) & 0xFFF;
}

extern s8 g_TombaZ_s8Array_2[];
extern s8 g_TombaX_s8Array_2[];
s32 func_801352CC(u8 *a) {
    s16 dz, dx;

    if (g_Tomba_appearanceFlags & 0x8200) {
        return 0;
    }
    dx = *(u16 *)g_TombaX_s8Array_2 - U16_AT(a, 0x2E);
    dz = *(u16 *)g_TombaZ_s8Array_2 - U16_AT(a, 0x36);
    return f_TestWrappedAngleSide((s16)-ratan2(dz, dx), S16_AT(a, 0x56), 0) != 0;
}

s32 func_80135354(void *a0)
{
    if (func_80135388(a0) == 0) {
        return 0;
    }
    return f_TestAndQueueActorForRender(a0);
}

s32 func_80135388(u8 *a)
{
    u8 s;
    switch (a[3]) {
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
s32 func_80135424(u8 *a, s32 x, s32 k, s32 sh)
{
    s16 v;
    s16 w;
    u16 m;

    if (func_80134CEC(a) != 0) {
        return -1;
    }
    m = *(u16 *)g_FrameCounter;
    MEMBER_AT(u16, a, 0x32) = g_GroundHeight + (x + 0x28);
    v = m & D_80146E44[(s16)k];
    w = v << (s16)k;
    *(u16 *)(a + 0x32) += rsin(v << (k + 6)) >> sh;
    if (v == 0 || w == 0x20) {
        return 1;
    }
    return 0;
}

extern s8 g_GroundYaw[];
void func_801354F4(void *arg0) {
    u16 temp_a0;

    if (U8_AT(arg0, 0xBF) != 0) {
        f_ApplyAreaPlaneDirectionToActor();
    } else {
        f_ApplyTerrainProfileOrientationToActor(arg0);
    }
    temp_a0 = *((u16 *)g_GroundYaw);
    U16_AT(arg0, 0x60) = temp_a0;
    if (S16_AT(arg0, 0x6E) == -1) {
        if (U8_AT(arg0, 0xBE) == 0) {
            U16_AT(arg0, 0x56) = temp_a0;
            return;
        }
        U16_AT(arg0, 0x56) = (u16) ((temp_a0 + 0x800) & 0xFFF);
    }
}

s32 func_80135574(u8 *a, s32 x, s32 y)
{
    u8 *q;
    s16 t = g_FrameCounter_u16 & 0x3F;

    if (a[1] != 0) {
        if (t == 0 || t == 0x20) {
            q = (u8 *)func_8011B344(a + 0x2C, -10, (s16)x, (s16)y);
            if (q != NULL) {
                *(u16 *)(q + 0x2E) = *(u16 *)(a + 0x7A);
            }
        }
    }
    *(u16 *)(a + 0x32) = *(u16 *)(a + 0x7A) + ((rsin(t << 6) >> 7) + 0x28);
    if (t == 0 || t == 0x20) {
        return 1;
    }
    return 0;
}

extern s16 D_80146E5C[];
void func_80135630(u8 *a, s32 k, s32 m)
{
    s16 *p;
    s32 i = m;

    if (i == 0) {
        f_StartActorSkeletalAnimation(a, D_80149190, k);
    } else {
        f_StartActorSkeletalAnimationBlend(a, D_80149190, k, (s16)i);
    }
    i = D_80146E5C[k];
    {
        s16 (*tbl)[3] = D_80146E88;
        p = tbl[i];
    }
    *(u16 *)(a + 0x80) = p[0];
    *(s16 *)(a + 0x82) = p[0] * 2;
    *(u16 *)(a + 0x84) = p[1];
    *(u16 *)(a + 0x86) = p[2];
}

extern u8 D_800BFA33_u8;
extern u8 D_8014175C[];
extern u8 D_80149588[];
extern u8 D_80146E9C[];
u8 *func_80138398(u8 *a0);
s32 func_80137898(u8 *a);
void func_801356F8(u8 *a) {
    s32 st = a[4];
    u8 *g;
    u8 *o;
    s32 t;

    switch (st) {
    case 0:
        g = g_FileTable;
        if (f_InitializeMultiPartActorModel(a, 0x12, S32_AT(g, 0x5C), D_8014175C) != 0) break;
        S32_AT(a, 0x3C) = S32_AT(g, 0x60);
        if (a[3] == 0) {
            if (D_800BFA33_u8 != 0) {
                a[3] = 1;
            }
        }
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
        if (func_80137898(a) != 0) {
            S16_AT(a, 0x56) = (g_GroundYaw_s16 + 0x800) & 0xFFF;
            a[0xBE] ^= 1;
        }
        a[0x46] = 1;
        a[0xBF] = 1;
        o = func_80138398(a);
        S32_AT(a, 0x10) = (s32)o;
        if (o != NULL) {
            a[0x5E] = 0;
        } else {
            a[0x5E] = 1;
        }
        func_8012DE84(a, S16_AT(a, 0x32));
        S16_AT(a, 0x7A) = g_GroundHeight_s16;
        S16_AT(a, 0x7C) = U16_AT(a, 0x2E);
        S16_AT(a, 0x7E) = U16_AT(a, 0x36);
        break;
    case 1:
        func_80137920(a);
        if (a[0x2B] != 0) {
            a[0x2B]--;
        } else {
            if (g_UsingItem != 0) break;
            if (g_ScriptedInteractionMode != 0) break;
            if (a[5] != 0 && g_TombaZone_s8Array == 0xA) {
                t = S16_AT(a, 0x6E);
                a[0] = 2;
                a[6] = 3;
                a[5] = 0;
                a[0x46] = 1;
                if (t == -1) {
                    a[0xBF] = 1;
                    f_StartActorSkeletalAnimationBlend(a, D_80149588, 0, 0x10);
                    func_8012DE84(a, S16_AT(a, 0x32));
                    S16_AT(a, 0x7A) = g_GroundHeight_s16;
                }
            }
            S16_AT(a, 0x6A) = f_AdvanceActorSkeletalAnimation(a);
            switch (a[5]) {
            case 0:
                func_80135CB8(a);
                break;
            case 1:
                func_80135EE8(a);
                break;
            case 2:
                func_801364F8(a);
                break;
            case 3:
                func_801366A4(a);
                break;
            case 4:
                func_80136C94(a);
                break;
            }
        }
        if (a[1] != 0) {
            f_UpdateActorScaledOffsetModelTransforms(a);
            func_8013698C(a);
        }
        a[0x47] = 0;
        break;
    case 2:
        switch (a[5]) {
        case 0:
        case 4:
        case 5:
        case 6:
            func_80137920(a);
            if (g_UsingItem != 0) break;
            if (g_ScriptedInteractionMode != 0) break;
            if (S16_AT(a, 0x74) == 0) {
                f_AdvanceActorSkeletalAnimation(a);
            }
            func_80136DE0(a);
            break;
        case 1:
            func_80137920(a);
            f_AdvanceActorSkeletalAnimation(a);
            func_80137780(a);
            break;
        case 0xB:
            if (f_SpawnIceCandyPickup(a, S32_AT(a, 0xC0), 2) != 0) {
                a[4] = 3;
                return;
            }
            a[5] = 2;
        case 2:
        case 7:
        case 8:
            func_80137920(a);
            func_80136F5C(a);
            break;
        case 0xFF:
            func_80137920(a);
            switch (a[6]) {
            case 0:
                if (--S16_AT(a, 0x40) == 0) {
                    a[6]++;
                }
                break;
            case 1:
                S16_AT(a, 0x32) += 0xA;
                if (f_AdvanceActorSkeletalAnimation(a) == 1) {
                    func_80137B18(a, 6, 0);
                    a[4] = 3;
                }
                break;
            }
            break;
        case 9:
            func_801371CC(a);
            if (a[3] == 0 && func_8011629C(a) != 0) {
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

s32 func_80137500(u8 *a);
void func_801379BC(u8 *a);
void func_80137B18(u8 *a, s32 idx, s32 kind);
s32 func_80137898(u8 *a);
s32 func_80137410(T4814 *a);
void func_80135CB8(u8 *a) {
    s32 d = 0;
    s32 r = func_80137500(a);
    func_801379BC(a);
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
                func_80137B18(a, 0, 1);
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
            if (func_80137898(a) != 0) {
                S16_AT(a, 0x6E) = 0;
            }
        } else {
            func_80137410(a);
        }
    }
}

s32 func_80137898(u8 *a);
void func_80135EE8(u8 *a) {
    s32 r = func_80137500(a);
    s32 k;
    s32 v;

    switch (a[6]) {
    case 0:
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
            if (func_80137A90(a) != 0) {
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
            if (func_80137898(a) != 0) {
                func_8012DE84(a, S16_AT(a, 0x32));
                v = *(u16 *)&g_GroundHeight_s16;
                S16_AT(a, 0x40) = 6;
                S16_AT(a, 0x7A) = v;
                f_StartActorSkeletalAnimationBlend(a, D_80149588, 0, 6);
                a[7]++;
                break;
            }
            if (r < 0) {
                if (--S16_AT(a, 0x40) != 0) break;
                a[0] = 2;
                a[0xBF] = 1;
                func_8012DE84(a, S16_AT(a, 0x32));
                {
                    u16 y = *(u16 *)&g_GroundHeight_s16;
                    a[5] = 0;
                    a[6] = 0;
                    S16_AT(a, 0x7A) = y;
                }
                f_StartActorSkeletalAnimationBlend(a, D_80149588, 0, 8);
                break;
            }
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
        case 3:
            if (S32_AT(S32_AT(a, 0xC0), 0x30) + 0x14 >= S16_AT(a, 0x7A)) {
                a[0] = 2;
                func_80137B18(a, 0, 2);
                a[7]++;
            }
        case 4:
            if (--S16_AT(a, 0x40) != 0) break;
            a[0] = 2;
            a[0xBF] = 1;
            S16_AT(a, 0x6E) = 0;
            a[7] = 5;
            break;
        case 5:
            func_801379BC(a);
            if (func_80137410(a) == 0) break;
            f_StartActorSkeletalAnimationBlend(a, D_80149588, 1, 6);
            a[0] = 1;
            a[0xBF] = 0;
            S16_AT(a, 0x40) = 6;
            a[7]++;
            break;
        case 6:
            if (S16_AT(a, 0x7A) >= S32_AT(S32_AT(a, 0xC0), 0x30) - 0x8C) {
                a[0] = 1;
                func_80137B18(a, 0, 1);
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
        switch (a[7]) {
        case 0:
            S16_AT(a, 0x44) = 0x1200;
            f_StartActorSkeletalAnimationBlend(a, D_80149588, 4, 4);
            a[7]++;
        case 1:
            if ((s16)func_801375D4(a) != 0) {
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
        if (S16_AT(a, 0x68) != 0 && r == 2) {
            S16_AT(a, 0x40) = 0x1E;
            a[6] = 0;
            a[7] = r;
            break;
        }
        if (func_80137A90(a) != 0) {
            a[6] = 3;
            a[7] = 0;
            break;
        }
        if (--S16_AT(a, 0x40) != 0) break;
        a[6] = 0;
        a[7] = 0;
        break;
    case 3:
        switch (a[7]) {
        case 0:
            f_StartActorSkeletalAnimationBlend(a, D_80149588, 0x15, 2);
            a[7]++;
            break;
        case 1:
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
            if ((s16)func_801375D4(a) != 0) {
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

void func_801364F8(u8 *a)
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
            func_8013731C(a);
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
        if ((s16)func_801375D4(a) != 0) {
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

void func_801366A4(u8 *a)
{
    u8 *p;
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
            p = g_Tomba;
            p[6] = 2;
            p[0x147] = a[0xBE];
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
void func_8013698C(u8 *a) {
    SV_d501 in;
    SV_d501 out;
    u8 *m;
    u8 *t;
    s16 dx, dz, d;
    s16 ang;
    s32 qx, qy, qz;
    u8 *t2;
    s32 rr;

    if (a[0x46] < 4) return;
    in.x = 0x64;
    in.y = 0;
    in.z = 0;
    m = (u8 *)S32_AT(a, 0xD4);
    ApplyMatrixSV(m + 0x18, &in, &out);
    out.x += U16_AT(m, 0x2C);
    out.y += U16_AT(m, 0x30);
    out.z += U16_AT(m, 0x34);
    if (a[0x46] == 4) {
        t = g_Tomba;
        dz = out.x - U16_AT(a, 0x2E);
        dx = out.x - U16_AT(t, 0x2E);
        if (dz * dx >= 0 || dx + 0x32 < 0x65) {
            a[0x46] = 5;
            S16_AT(t, 0x2E) = out.x;
            S16_AT(t, 0x32) = out.y;
            S16_AT(t, 0x36) = out.z;
        } else {
            out.y -= U16_AT(t, 0x32);
            out.z -= U16_AT(t, 0x36);
            d = SquareRoot0(dx * dx + out.y * out.y + out.z * out.z);
            qx = dx * 30 / d;
            qy = out.y * 30 / d;
            qz = out.z * 30 / d;
            S16_AT(t, 0x2E) += qx;
            S16_AT(t, 0x32) += qy;
            S16_AT(t, 0x36) += qz;
        }
    } else {
        dx = out.x - U16_AT(a, 0x2E);
        dz = out.z - U16_AT(a, 0x36);
        d = SquareRoot0(dx * dx + dz * dz);
        rr = ratan2((s16)(out.y - U16_AT(a, 0x32)), d) & 0xFFF;
        ang = rr;
        if (a[0xBE] == 0) {
            ang = 0x1000 - rr;
        }
        t2 = g_Tomba;
        if (t2[0x147] != 1) {
            ang = 0x1000 - ang;
        }
        S16_AT(t2, 0x58) = ang;
        S16_AT(t2, 0x2E) = out.x;
        S16_AT(t2, 0x32) = out.y;
        S16_AT(t2, 0x36) = out.z;
    }
}

void func_80136C94(u8 *a) {
    switch (a[6]) {
    case 0:
        f_StartActorSkeletalAnimationBlend(a, D_80149588, 0x14, 4);
        a[6]++;
        break;
    case 1:
        if (U16_AT(PTR_AT(a, 0x38), 4) == 1) {
            S16_AT(a, 0x44) = 0x800;
            a[6]++;
        }
        break;
    case 2:
        if (S32_AT(PTR_AT(a, 0xD4), 0x30) >= S16_AT(a, 0x7A)) {
            func_80137B18(a, 5, 3);
            a[6]++;
        }
    case 3:
        if ((s16)func_801375D4(a) != 0) {
            S16_AT(a, 0x44) = 0;
        }
        if (U16_AT(PTR_AT(a, 0x38), 4) == 2) {
            if (a[1] != 0) {
                f_PlaySoundEffect(0x8E, 0, 0);
            }
            a[6] = 4;
        }
        break;
    case 4:
        if (S16_AT(a, 0x6A) == 1) {
            a[5] = 1;
            a[6] = 0;
            a[7] = 0;
        }
        break;
    }
}

void func_80136DE0(u8 *a) {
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

void func_80136F5C(u8 *a)
{
    s32 i;

    switch (a[6]) {
    case 0:
        a[0x1B] &= 0xBF;
        f_StartActorSkeletalAnimation(a, D_80149588, 0x18);
        for (i = 6; i < 0x12; i++) {
            S32_AT(PTR_AT(a, 0xC0 + i * 4), 0x40) = 0;
        }
        if (f_TestWrappedAngleSide(a[0x2B] << 4, S16_AT(a, 0x56), 0) != 0) {
            S16_AT(a, 0x48) = -rcos(S16_AT(a, 0x56)) >> 4;
            S16_AT(a, 0x4C) = rsin(S16_AT(a, 0x56)) >> 4;
        } else {
            S16_AT(a, 0x48) = rcos(S16_AT(a, 0x56)) >> 4;
            S16_AT(a, 0x4C) = -rsin(S16_AT(a, 0x56)) >> 4;
        }
        S16_AT(a, 0x4A) = -0x200;
        S16_AT(a, 0x44) = 0x1000;
        switch (a[5]) {
        case 7:
            f_SetActorRenderTint(a, 0x40, 0x70, 0xA0);
            break;
        case 8:
            f_SetActorRenderTint(a, 0x90, 0x80, 0x81);
            break;
        }
        func_801371CC(a);
        if (a[3] == 0 && func_8011629C(a) != 0) {
            S32_AT(PTR_AT(a, 0xD4), 0x40) = 0;
            D_800BFA33 = 1;
        }
        if (a[1] != 0) {
            f_PlaySoundEffect(0x8F, 0, 0);
        }
        a[6]++;
        break;
    case 1:
        S16_AT(a, 0x58) += 0x180;
        S32_AT(a, 0x2C) += S16_AT(a, 0x48) * S16_AT(a, 0x44);
        S32_AT(a, 0x34) += S16_AT(a, 0x4C) * S16_AT(a, 0x44);
        S32_AT(a, 0x30) += S16_AT(a, 0x4A) * S16_AT(a, 0x44);
        f_ResolveActorAreaPlanePosition(a);
        if (f_ClassifyActorDirectionalTerrainAlongFacing(a, 0x5A, 0x5A) != 0) {
            func_80137B18(a, 0, 0);
            a[4] = 3;
        } else {
            S16_AT(a, 0x4A) += 0x30;
            if (S16_AT(a, 0x4A) > 0x1000) {
                S16_AT(a, 0x4A) = 0x1000;
            }
        }
        break;
    }
}

extern void func_801356F8();
extern u8 *f_AllocateActor();
extern s32 f_InitializeMultiPartActorModel();
s32 func_801371CC(u8 *a) {
    u8 *e = f_AllocateActor(a, 3, 2, 0x5F);
    u8 *t;
    s32 i;
    if (e == NULL) {
        goto ret0;
    }
    *(void (**)())(e + 0x1C) = func_801356F8;
    t = g_FileTable;
    if (f_InitializeMultiPartActorModel(e, 0x12, S32_AT(t, 0x5C), D_8014175C) != 0) {
        e[4] = 3;
        goto ret0;
    }
    e[4] = 2;
    e[5] = 0xFF;
    S16_AT(e, 0x40) = 0xF;
    S32_AT(e, 0x3C) = S32_AT(t, 0x60);
    f_StartActorSkeletalAnimation(e, D_80149588, 0x19);
    e[0xD] = a[0xD];
    e[0x18] = a[0x18];
    e[0x19] = a[0x19];
    e[0x1A] = a[0x1A];
    for (i = 0; i < 6; i++) {
        S32_AT(((u8 **)(e + 0xC0))[i], 0x40) = 0;
    }
    U16_AT(e, 0x2E) = U16_AT(a, 0x2E);
    U16_AT(e, 0x32) = U16_AT(a, 0x32);
    U16_AT(e, 0x36) = U16_AT(a, 0x36);
    S16_AT(e, 0x54) = 0;
    U16_AT(e, 0x56) = U16_AT(a, 0x56);
    S16_AT(e, 0x58) = 0;
    e[0x2A] = a[0x2A];
    e[3] = a[3];
    return 1;
ret0:
    return 0;
}

void func_8013731C(u8 *a)
{
    s16 dx = g_TombaX_s8Array - *(s16 *)(a + 0x2E);
    s16 dz = g_TombaZ_s8Array - *(s16 *)(a + 0x36);
    s16 dy = g_TombaY - *(s16 *)(a + 0x32);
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
    f_StartActorSkeletalAnimation(a, D_80149588, k + 7);
}

s32 func_80137410(T4814 *a)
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

s32 func_80137500(u8 *a)
{
    s16 dx, dz;
    s16 d;

    if (g_Tomba_appearanceFlags & 0x8200) {
        return 0;
    }
    if (g_TombaZone_s8Array != a[0x2A]) {
        return 0;
    }
    dx = g_TombaX_u16 - *(u16 *)(a + 0x2E);
    dz = g_TombaZ_u16 - *(u16 *)(a + 0x36);
    d = SquareRoot0(dx * dx + dz * dz);
    *(s16 *)(a + 0x70) = d;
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

s32 func_801375D4(u8 *a) {
    s16 v;
    s16 dx, dz;
    s32 x, y, z;
    u16 t;

    if (a[0xBE] == 0) {
        v = U16_AT(a, 0x44);
    } else {
        v = -U16_AT(a, 0x44);
    }
    S32_AT(a, 0x2C) += S16_AT(a, 0x48) * v;
    S32_AT(a, 0x30) += S16_AT(a, 0x4A) * v;
    S32_AT(a, 0x34) += S16_AT(a, 0x4C) * v;
    S16_AT(a, 0x32) += 8;
    f_ResolveActorAreaPlanePosition(a);
    if (a[3] != 3) {
        {
            s16 k;
            if (S16_AT(a, 0x44) > 0) {
                k = 0x12C;
            } else {
                k = -0x12C;
            }
            v = f_ResolveActorFacingTerrainContact(a, k, 0x12C);
        }
    } else {
        dx = U16_AT(a, 0x7C) - U16_AT(a, 0x2E);
        dz = U16_AT(a, 0x7E) - U16_AT(a, 0x36);
        if (dx * dx + dz * dz > 0x40000) {
            v = (u32)(v * dx) >> 31;
        } else {
            v = 0;
        }
    }
    f_ProbeActorTerrainAlongFacing(a, 0, 0x212);
    f_ApplyTerrainProfileOrientationToActor(a);
    t = *(u16 *)g_GroundYaw;
    S16_AT(a, 0x60) = t;
    if (a[0xBE] == 0) {
        S16_AT(a, 0x56) = t;
    } else {
        S16_AT(a, 0x56) = (t + 0x800) & 0xFFF;
    }
    return v;
}

void func_80137780(u8 *a)
{
    switch (a[6]) {
    case 0:
        a[0x1B] &= 0xBF;
        f_AddEvilPigRobePower(0xC);
    case 0x80:
        f_PlaySoundEffect(0x8F, 0, 0);
        a[0x46] = 1;
        f_StartActorSkeletalAnimationBlend(a, D_80149588, 0x16, 4);
        a[6]++;
        break;
    case 0x81:
        if (a[0x5E] != 0) {
            a[0xBF] = 1;
            f_StartActorSkeletalAnimationBlend(a, D_80149588, 0, 8);
            func_8012DE84(a, S16_AT(a, 0x32));
            {
            u16 y = g_GroundHeight;
            a[6] = 3;
            a[4] = 1;
            a[5] = 0;
            S16_AT(a, 0x40) = 0x3C;
            S16_AT(a, 0x7A) = y;
            }
        }
        break;
    }
}

s32 func_80137898(u8 *a) {
    s16 dz, dx;

    if (g_Tomba_appearanceFlags & 0x8200) {
        return 0;
    }
    dx = *(u16 *)g_TombaX_s8Array_2 - U16_AT(a, 0x2E);
    dz = *(u16 *)g_TombaZ_s8Array_2 - U16_AT(a, 0x36);
    return f_TestWrappedAngleSide((s16)-ratan2(dz, dx), S16_AT(a, 0x56), 0) != 0;
}

s32 func_80137920(u8 *a)
{
    switch (a[3]) {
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
    return f_TestAndQueueActorForRender(a);
}

extern u8 *f_SpawnTransientEffectAtFixedPosition();
extern s32 rcos(s32);
void func_801379BC(u8 *a)
{
    u8 *q;

    if (a[1] != 0 && !(g_FrameCounter_u16 & 7)) {
        q = f_SpawnTransientEffectAtFixedPosition(0x90F, a + 0x2C, -10);
        if (q != NULL) {
            *(u16 *)(q + 0x2E) = *(u16 *)(*(u8 **)(a + 0xC0) + 0x30);
            *(u16 *)(q + 0x2C) += (rcos(*(s16 *)(a + 0x56)) * 120) >> 12;
            *(u16 *)(q + 0x30) += (-rsin(*(s16 *)(a + 0x56)) * 120) >> 12;
            *(s32 *)(q + 0x54) = *(s16 *)(a + 0x7A);
        }
    }
}

s32 func_80137A90(u8 *a)
{
    u8 *t;
    s32 lim;

    if (a[0x5E] != 0) {
        return 0;
    }
    t = g_Tomba;
    if (t[0x147] != a[0xBE]) {
        if (t[0x146] & 1) {
            s32 n = t[0x176];
            lim = 1000;
            if (n < 9) {
                if (n >= 6) {
                    lim = 600;
                }
            }
            if (lim >= *(s16 *)(a + 0x70)) return 1;
        }
    }
    return 0;
}

void func_80137B18(u8 *a, s32 idx, s32 kind) {
    s32 pos[3];
    s16 v[3];

    if (a[1] == 0) {
        return;
    }
    switch (kind) {
    case 0:
        U16_AT(pos, 2) = U16_AT(a, 0x2E);
        U16_AT(pos, 10) = U16_AT(a, 0x36);
        U16_AT(pos, 6) = U16_AT(S32_AT(&a[idx << 2], 0xC0), 0x30);
        f_PlaySoundEffect(0x1B, 0, 0);
        f_SpawnActorImpactEffectPair(pos);
        break;
    case 1:
        v[0] = U16_AT(a, 0x2E);
        v[2] = U16_AT(a, 0x36);
        v[1] = U16_AT(a, 0x7A);
        func_8011BD98(8, v, 0xA);
        f_PlaySoundEffect(7, 7, -0x28);
        break;
    case 2:
        v[0] = U16_AT(a, 0x2E);
        v[2] = U16_AT(a, 0x36);
        v[1] = U16_AT(a, 0x7A);
        func_8011BD98(8, v, 0xA);
        f_PlaySoundEffect(7, 7, -0x28);
        break;
    case 3:
        v[0] = U16_AT(S32_AT(&a[idx << 2], 0xC0), 0x2C);
        v[2] = U16_AT(S32_AT(&a[idx << 2], 0xC0), 0x34);
        v[1] = U16_AT(a, 0x7A);
        func_8011BD98(8, v, 0x10);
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
void func_80137C5C(u8 *a)
{
    u8 *o;
    u8 *q;

    switch (a[4]) {
    case 0:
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
    case 1:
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
    case 2:
        q = (u8 *)S32_AT(a, 0x10);
        switch (a[5]) {
        case 1:
            switch (a[6]) {
            case 0:
                q[6] = 0x80;
                q[4] = 2;
                q[5] = 1;
                q[0] = 2;
                S16_AT(a, 0x84) = 0xA0;
                S16_AT(a, 0x86) = 0xB4;
                a[0xD] |= 4;
                P0(a)[0x3F] = 3;
                a[6]++;
            case 1:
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
            case 2:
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
        case 0:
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
            case 1:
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
        case 0xB:
            goto set3;
        }
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void func_8013829C(s32 arg0) {
    void *temp_a0;

    temp_a0 = VOIDP_AT(arg0, 0x10);
    if (temp_a0 != NULL) {
        U16_AT(arg0, 0x2E) = (u16) U16_AT(VOIDP_AT(temp_a0, 0xC0), 0x2C);
        U16_AT(arg0, 0x32) = (u16) U16_AT(VOIDP_AT(temp_a0, 0xC0), 0x30);
        U16_AT(arg0, 0x36) = (u16) U16_AT(VOIDP_AT(temp_a0, 0xC0), 0x34);
        U16_AT(arg0, 0x56) = (u16) U16_AT(temp_a0, 0x56);
        U16_AT(VOIDP_AT(arg0, 0xC0), 0xC) = (u16) U16_AT(VOIDP_AT(temp_a0, 0xC0), 0xC);
        U16_AT(arg0, 0x60) = (u16) U16_AT(temp_a0, 0x60);
        U8_AT(arg0, 0xBE) = (u8) U8_AT(temp_a0, 0xBE);
        U8_AT(arg0, 0xBF) = (u8) U8_AT(temp_a0, 0xBF);
        if (U8_AT(arg0, 4) == 1) {
            U8_AT(temp_a0, 0x47) = (u8) U8_AT(arg0, 0x47);
            U8_AT(temp_a0, 0x2B) = (u8) U8_AT(arg0, 0x2B);
        }
        if (U8_AT(temp_a0, 1) != 0) {
            S8_AT(arg0, 1) = 1;
            f_QueueClass2Or9ActorForRender(arg0);
            f_UpdateActorUnscaledModelTransforms(arg0);
        }
    }
}

u8 *func_80138398(u8 *a0)
{
    u8 *r = f_AllocateActor(a0, 1, 2, 0x5F);

    if (r) {
        *(void **)(r + 0x1C) = func_80137C5C;
        r[3] = a0[3] | 0x80;
    }
    return r;
}

extern u8 D_801417EC[];
extern u8 D_80149A50_u8Array[];
extern u8 D_80146EA0[];
s32 func_801391C4(u8 *a);
s32 func_8013900C(void *a0);
void func_80138F00(void *arg0);
void func_801383F0(u8 *a)
{
    u8 *g;
    s32 f = 0;
    s32 s;

    switch (a[4]) {
    case 0:
        g = g_FileTable;
        if (f_InitializeMultiPartActorModel(a, 5, *(s32 *)(g + 0x54), D_801417EC) != 0) {
            break;
        }
        *(s32 *)(a + 0x3C) = *(s32 *)(g + 0x58);
        *(s16 *)(a + 0x80) = 0x6E;
        *(s16 *)(a + 0x82) = 0xDC;
        *(s16 *)(a + 0x84) = 0xAA;
        a[0] = 1;
        *(s16 *)(a + 0x86) = 0xCD;
        a[0x2B] = 0;
        a[0x29] = 0;
        *(s16 *)(a + 0x54) = 0;
        *(s16 *)(a + 0x58) = 0;
        a[4]++;
        f_StartActorSkeletalAnimation(a, D_80149A50_u8Array, 0);
        a[0x2A] = D_80146EA0[a[3]];
        f_ResolveActorAreaPlanePosition(a);
        f_ApplyAreaPlaneDirectionToActor(a);
        *(s16 *)(a + 0x60) = g_GroundYaw_s16;
        *(s16 *)(a + 0x56) = g_GroundYaw_s16;
        a[0xBE] = 0;
        if (func_801391C4(a) != 0) {
            *(s16 *)(a + 0x56) = (g_GroundYaw_s16 + 0x800) & 0xFFF;
            a[0xBE] ^= 1;
        }
        *(s16 *)(a + 0x4A) = 0;
        *(s16 *)(a + 0x4E) = 0;
        *(s16 *)(a + 0x6E) = -1;
        *(s16 *)(a + 0x7A) = *(s16 *)(a + 0x32);
        *(s16 *)(a + 0x7C) = *(s16 *)(a + 0x2E);
        *(s16 *)(a + 0x7E) = *(s16 *)(a + 0x36);
        break;
    case 1:
        func_8013900C(a);
        *(s16 *)(a + 0x6A) = f_AdvanceActorSkeletalAnimation(a);
        if (g_UsingItem != 0 || g_ScriptedInteractionMode != 0) {
            break;
        }
        if (a[0x29] != 0) {
            a[5] = 3;
            a[6] = 0;
        } else if (a[0x2B] & 2) {
            a[5] = 2;
            a[6] = 0;
        }
        switch (a[5]) {
        case 0:
            func_80138784(a);
            break;
        case 1:
            func_80138B08(a);
            break;
        case 2:
            f = 1;
            func_80138F00(a);
            break;
        case 3:
            f = 1;
            func_80138CFC(a);
            break;
        }
        if (f == 0) {
            *(s16 *)(a + 0x4A) += 0x40;
            *(s32 *)(a + 0x30) += rsin(*(s16 *)(a + 0x4A)) << 6;
            *(s16 *)(a + 0x4E) += 0x18;
            f = rcos(*(s16 *)(a + 0x4E)) >> 3;
            *(s32 *)(a + 0x2C) += *(s16 *)(a + 0x48) * f;
            *(s32 *)(a + 0x34) += *(s16 *)(a + 0x4C) * f;
        }
        a[0x2B] = 0;
        a[0x29] = 0;
        if (a[1] != 0) {
            f_UpdateActorScaledOffsetModelTransforms(a);
        }
        break;
    case 2:
        func_8013900C(a);
        if (a[5] == 0xB && f_SpawnIceCandyPickup(a, *(u8 **)(a + 0xC0), 0) != 0) {
            a[4] = 3;
            break;
        }
        if (a[1] != 0) {
            f_PlaySoundEffect(0x8C, 0, 0);
            f_SpawnActorImpactEffectPair(a + 0x2C);
        }
        func_801247C4(a);
        a[4] = 3;
        if (a[1] != 0) {
            f_UpdateActorScaledOffsetModelTransforms(a);
        }
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void func_80138784(u8 *a) {
    s32 k;
    s32 d;

    switch (a[6]) {
    case 0:
        a[7] = 0;
        S16_AT(a, 0x40) = 0x3C;
        a[6]++;
    case 1:
        if (func_80139040(a) == 0) {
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
        if (func_80139040(a) != 0 || --S16_AT(a, 0x40) == 0) {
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
        if (func_80138E10(a) != 0) {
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
void func_80138B08(u8 *a)
{
    Vec_8b08 v;

    switch (a[6]) {
    case 0:
        if (func_801391C4(a) != 0) {
            S16_AT(a, 0x6E) = 0;
            a[6]++;
        } else {
            a[6] = 2;
        }
        f_StartActorSkeletalAnimationBlend(a, D_80149A50_u8Array, 0, 2);
        break;
    case 1:
        if (func_80138E10(a) == 0) {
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
            func_8012E61C(0, a, &v);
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

void func_80138CFC(u8 *a)
{
    if (S16_AT(a, 0x6E) != -1) {
        func_80138E10(a);
    }
    switch (a[6]) {
    case 0:
        f_StartActorSkeletalAnimation(a, D_80149A50_u8Array, 8);
        S16_AT(a, 0x44) = 0x1800;
        a[6]++;
        break;
    case 1:
        S16_AT(a, 0x44) -= 0x80;
        if (S16_AT(a, 0x44) >= 0) {
            S32_AT(a, 0x30) += S16_AT(a, 0x44) << 7;
            if (S16_AT(a, 0x32) < S16_AT(a, 0x7A) + 0x140) {
                goto check;
            }
            S16_AT(a, 0x32) = U16_AT(a, 0x7A) + 0x140;
        }
        S16_AT(a, 0x44) = 0;
        a[6] = 2;
    case 2:
    check:
        if (S16_AT(a, 0x6A) == 1) {
            a[5] = 0;
            a[6] = 3;
            a[7] = 0;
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
s32 func_80138E10(T8E10 *a)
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
void func_80138F00(void *arg0) {
    s8 temp_v0;
    u16 temp_v0_2;
    u16 var_v0;
    u8 temp_v1;

    temp_v1 = U8_AT(arg0, 6);
    switch (temp_v1) {                              /* irregular */
    case 0:
        U16_AT(arg0, 0x40) = 0x1EU;
        f_StartActorSkeletalAnimation(arg0, &D_80149A50, 9);
        S16_AT(VOIDP_AT(arg0, 0xD0), 0x38) = 0x1000;
        S16_AT(VOIDP_AT(arg0, 0xD0), 0x3A) = 0x1000;
        S16_AT(VOIDP_AT(arg0, 0xD0), 0x3C) = 0x1000;
        temp_v0 = (U8_AT(arg0, 0x2B) & 1) ^ 1;
        S8_AT(arg0, 0xBE) = temp_v0;
        if (temp_v0 != 0) {
            var_v0 = (U16_AT(arg0, 0x60) + 0x800) & 0xFFF;
        } else {
            var_v0 = U16_AT(arg0, 0x60);
        }
        U16_AT(arg0, 0x56) = var_v0;
        S16_AT(arg0, 0x6E) = -1;
        U8_AT(arg0, 6) = (u8) (U8_AT(arg0, 6) + 1);
        /* fallthrough */
    case 1:
        temp_v0_2 = U16_AT(arg0, 0x40) - 1;
        U16_AT(arg0, 0x40) = temp_v0_2;
        if ((temp_v0_2 << 0x10) == 0) {
            S8_AT(arg0, 5) = 0;
            U8_AT(arg0, 6) = 3U;
            S8_AT(arg0, 7) = 0;
            f_StartActorSkeletalAnimationBlend(arg0, &D_80149A50, 0, 4);
        }
        return;
    }
}

s32 func_8013900C(void *a0)
{
    if (func_8013910C(a0) == 0) {
        return 0;
    }
    return f_TestAndQueueActorForRender(a0);
}

extern s32 func_8013910C();
s32 func_80139040(u8 *a)
{
    s16 dx, dz;
    s32 d;

    if (g_Tomba_appearanceFlags & 0x8200) {
        return 0;
    }
    if (func_8013910C(a) && (u16)(g_TombaY_u16 - *(u16 *)(a + 0x32) + 0xC8) < 0x191) {
        dx = g_TombaX_u16 - *(u16 *)(a + 0x2E);
        dz = g_TombaZ_u16 - *(u16 *)(a + 0x36);
        d = SquareRoot0(dx * dx + dz * dz);
        *(s16 *)(a + 0x70) = d;
        return (s16)d < 0x5DD;
    }
    return 0;
}

s32 func_8013910C(u8 *a)
{
    switch (a[3]) {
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

s32 func_801391C4(u8 *a) {
    s16 dz, dx;

    if (g_Tomba_appearanceFlags & 0x8200) {
        return 0;
    }
    dx = *(u16 *)g_TombaX_s8Array_2 - U16_AT(a, 0x2E);
    dz = *(u16 *)g_TombaZ_s8Array_2 - U16_AT(a, 0x36);
    return f_TestWrappedAngleSide((s16)-ratan2(dz, dx), S16_AT(a, 0x56), 0) != 0;
}

extern u8 D_800A3E38[];
extern u8 D_80146EA8[];
extern u8 D_80146EB8[];
extern u8 D_80146EE0[];
extern u8 D_80146F78[];
/* Runs the Water Temple mermaid interaction, selecting dialogue from A Mermaid in a Water Temple, Open the
 * Water Gate, Round Cog cutscene, and Round Cog ownership state. */
void f_RunWaterTempleMermaidInteraction(u8 *a) {
    u8 *g = (u8 *)&g_GameState;
    s32 s;
    u8 *m;
    if (g[0x6E] == 0xFF) {
        a[4] = 3;
        return;
    }
    s = a[5];
    switch (s) {
    case 0:
        func_8012E168(a);
        if (a[0x2B] == 3) {
            f_BeginScriptedInteractionAudio(1, 2);
            f_LoadActorScript(a, D_800A3D90_u8Array);
            a[0x70] = 2;
            a[6] = 0;
            a[5] = 1;
        }
        break;
    case 1:
        a[1] = s;
        f_QueueClass2Or9ActorForRender(a);
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            switch (a[6]) {
            case 0:
                f_LoadActorScript(a, D_80146EA8);
                a[0x70] = 2;
                a[6]++;
                break;
            case 1:
                if (g[0x6F] == 0xFF) goto c;
                if (g[0x1CA] == 0) {
                    f_LoadActorScript(a, D_80146EE0);
                    a[6] = 2;
                } else {
                    if (g[0x26B] != 0) {
                        f_LoadActorScript(a, D_80146F78);
                    } else {
                        a[0x7A] = 6;
                        f_LoadActorScript(a, D_80146EB8);
                    }
                    a[6] = 3;
                }
                a[0x70] = 2;
                break;
            c:
                a[0x7A] = 0xC;
                f_LoadActorScript(a, D_80146EB8);
                a[6] = 3;
                a[0x70] = 2;
                break;
            case 2:
                if (g[0x26B] != 0) {
                    f_LoadActorScript(a, D_80146F78);
                } else {
                    f_LoadActorScript(a, D_800A3E38);
                }
                a[6] = 3;
                a[0x70] = 2;
                break;
            case 3:
                a[5] = 0;
                break;
            }
        }
        break;
    }
    f_AdvanceActorAnimationAndStoreCompletion(a);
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
void f_RunTinyTombaMinaTombaGearInteraction(u8 *a)
{
    u8 *g;
    s32 r;
    s32 v;

    switch (a[5]) {
    case 0:
        if (g_InsideWeaponlessInterior != 0) {
            return;
        }
        f_TestAndQueueActorForRender(a);
        if (a[0x2B] == 3) {
            f_BeginScriptedInteractionAudio(1, 2);
            f_LoadActorScript(a, D_800A3D70);
            a[0x70] = 2;
            a[6] = 0;
            a[5] = 1;
        }
        break;
    case 1:
        if (g_InsideWeaponlessInterior == 0) {
            a[1] = 1;
            f_QueueClass2Or9ActorForRender(a);
        }
        f_RunActorScriptInterpreter(a);
        if (a[0x46] == 0x17 && !(*(u16 *)g_FrameCounter & 0xF)) {
            f_PlaySoundEffect(0x35, 0x14, 0);
        }
        if (a[0x70] == 0xFF) {
            switch (a[6]) {
            case 0:
                f_LoadActorScript(a, D_80146EA8);
                a[0x70] = 2;
                a[6] = 1;
                break;
            case 1:
                v = g_EventTinyTombaMinaTomba;
                if (v == 0) {
                    f_LoadActorScript(a, D_80147108);
                    a[0x70] = 2;
                    a[6] = 3;
                } else if (v != 0xFF) {
                    a[0x7A] = 7;
                    f_LoadActorScript(a, D_80146ED8);
                    a[0x70] = 2;
                    a[6] = 2;
                } else {
                    a[0x7A] = 0x14;
                    f_LoadActorScript(a, D_80146EC8);
                    a[0x70] = 2;
                    a[6] = 3;
                }
                break;
            case 2:
                g = (u8 *)&g_GameState;
                if (g[0x268] != 0) {
                    a[0x47] = 0;
                    f_LoadActorScript(a, D_801471D0);
                    r = 0;
                } else if (g[0x269] != 0) {
                    a[0x47] = 1;
                    f_LoadActorScript(a, D_80147210);
                    r = 0;
                } else if (g[0x26A] != 0) {
                    a[0x47] = 2;
                    f_LoadActorScript(a, D_80147250);
                    r = 0;
                } else if ((g[0x1D6] & 0xF) != 0xF) {
                    f_LoadActorScript(a, D_80147290);
                    r = 1;
                } else {
                    f_LoadActorScript(a, D_801472A8);
                    r = 2;
                }
                switch (r) {
                case 1:
                case 2:
                    a[6] = 3;
                    break;
                }
                a[0x70] = 2;
                break;
            case 3:
                a[5] = 0;
                break;
            }
        }
        break;
    }
    f_AdvanceActorAnimationAndStoreCompletion(a);
}

extern u8 D_80141434[];
/* Two-mode scripted NPC lifecycle. Mode 0 handles the Water Temple mermaid and Round Cog/water-gate dialogue;
 * mode 1 handles Tiny Tomba/Mina Tomba and the three gear items. */
void f_UpdateWaterTempleMermaidAndGearNpcActor(u8 *a)
{
    u8 *g;

    switch (a[4]) {
    case 0:
        g = g_FileTable;
        if (f_InitializeMultiPartActorModel(a, 0xF, *(s32 *)(g + 0x70), D_80141434) != 0) {
            break;
        }
        *(s32 *)(a + 0x3C) = *(s32 *)(g + 0x38);
        f_InitializeActorScript(a, D_80148790, D_800A3D18);
        a[0x7B] = 1;
        f_SetActorAnimation(a, 1, 0);
        a[0] = 9;
        *(s16 *)(a + 0x80) = 0x8C;
        *(s16 *)(a + 0x82) = 0x118;
        *(s16 *)(a + 0x84) = 0xC0;
        *(s16 *)(a + 0x86) = 0x180;
        *(s16 *)(a + 0x58) = 0;
        *(s16 *)(a + 0x54) = 0;
        a[0xB] = (a[0xB] & 0xC0) | 0x80;
        switch (a[3]) {
        case 0:
            if (D_800BFA3A != 0) {
                *(s16 *)(a + 0x56) = 0x52E;
            } else {
                *(s16 *)(a + 0x56) = 0xE60;
            }
            break;
        case 1:
            *(s16 *)(a + 0x56) = 0x400;
            break;
        }
        a[0x2B] = 0;
        a[4]++;
        break;
    case 1:
        switch (a[3]) {
        case 0:
            f_RunWaterTempleMermaidInteraction(a);
            break;
        case 1:
            f_RunTinyTombaMinaTombaGearInteraction(a);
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

s32 func_801398C0(s32 arg0) {
    D_800BF860 = arg0;
    return 1;
}

s32 func_801398D0(void) {
    return D_800BF860 == 0;
}

s32 func_801398E0(void *arg0) {
    g_GameState.pad1[0x1D5] = (g_GameState.pad1[0x1D5] | (1 << U8_AT(arg0, 0x47))) & 0xEF;
    f_PlaySoundEffect(0x1A, 0x1B, 0);
    return 1;
}

extern s16 g_ForwardButton;
s32 func_8013992C(u8 *a)
{
    u8 *t;
    switch (a[0x78]) {
    case 0:
        g_ScriptedButtonsHeld = 0;
        g_TombaTargetYaw = 0;
        t = g_Tomba;
        t[5] = 0x1F;
        t[6] = 0;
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
s32 func_801399B4(u8 *a) {
    u8 *g = g_Tomba;
    switch (a[0x78]) {
    case 0:
        g_ScriptedButtonsHeld = 0;
        g_TombaTargetYaw = 0;
        g[5] = 0x1F;
        g[6] = 0;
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
        S16_AT(g, 0x2E) = 0x45BA;
        S16_AT(g, 0x32) = -0x1B3F;
        S16_AT(g, 0x36) = 0x1040;
        g[0x2A] = 6;
        break;
    default:
        return 0;
    }
    return 0;
}

extern s32 g_FileTableEntry4;
extern u8 D_80017FE8[];
s32 func_80139A9C(u8 *a) {
    switch (a[0x78]) {
    case 0:
        a[0xB] &= 0x3F;
        g_CameraState_mode = 8;
        S16_AT(a, 0x56) = -ratan2((s16)(0x10F3 - U16_AT(a, 0x36)), (s16)(0x3275 - U16_AT(a, 0x2E)));
        S16_AT(a, 0x48) = rcos(S16_AT(a, 0x56)) >> 4;
        S16_AT(a, 0x4C) = -rsin(S16_AT(a, 0x56)) >> 4;
        S16_AT(a, 0x4A) = -0x1800;
        S16_AT(a, 0x50) = 0x1A0;
        S16_AT(a, 0x44) = 0xC00;
        {
            s32 t = g_FileTableEntry4;
            S32_AT(a, 0x7C) = (s32)D_80017FE8;
            S32_AT(a, 0x3C) = t;
        }
        f_SetActorAnimation(a, 0x66, 0);
        a[0x78]++;
        break;
    case 1:
        if (S16_AT(a, 0x4A) > 0) {
            f_SetActorAnimation(a, 0x67, 8);
            a[0x78]++;
        }
    case 2:
        S32_AT(a, 0x2C) += S16_AT(a, 0x48) * S16_AT(a, 0x44);
        S32_AT(a, 0x34) += S16_AT(a, 0x4C) * S16_AT(a, 0x44);
        if (S16_AT(a, 0x2E) <= 0x3275) {
            S16_AT(a, 0x2E) = 0x3275;
            S16_AT(a, 0x36) = 0x10F3;
        }
        S16_AT(a, 0x4A) += S16_AT(a, 0x50);
        if (S16_AT(a, 0x4A) >= 0x3800) {
            S16_AT(a, 0x4A) = 0x3800;
        }
        S32_AT(a, 0x30) += S16_AT(a, 0x4A) << 8;
        if (S16_AT(a, 0x32) >= -0x1410) {
            f_PlaySoundEffect(0x17, -8, 0);
            S16_AT(a, 0x2E) = 0x3275;
            S16_AT(a, 0x32) = -0x1410;
            S16_AT(a, 0x36) = 0x10F3;
            a[0xB] = (a[0xB] & 0xC0) | 0x80;
            f_SetActorAnimation(a, 0x68, 8);
            return 1;
        }
        break;
    }
    f_SetCameraFocusPosition(a + 0x2C);
    return 0;
}

s32 func_80139CEC(u8 *a)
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
void f_RunRaftGuySinkWhitePlatformInteraction(u8 *a)
{
    u8 *b;
    u8 *t;

    b = PTR_AT(a, 0x14);
    switch (a[5]) {
    case 0:
        f_TestAndQueueActorForRender(a);
        if (D_800BFA42 == 0x80) {
            D_800BF841 = 0;
            t = g_Tomba;
            S16_AT(t, 0x2E) = 0x3545;
            S16_AT(t, 0x32) = -0x168C;
            S16_AT(t, 0x36) = 0x1040;
            t[0x2A] = 0x21;
            t[4] = 4;
            t[5] = 0x18;
            t[6] = 4;
            f_LoadActorScript(a, D_801474AC);
            a[0x70] = 2;
            a[6] = 2;
            a[5] = 1;
        } else if (a[0x2B] == 3) {
            f_BeginScriptedInteractionAudio(1, 2);
            f_LoadActorScript(a, D_800A3D70);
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
            switch (a[6]) {
            case 0:
                if (g_EventSinkTheWhitePlatform == 0) {
                    f_LoadActorScript(a, D_8014744C);
                } else {
                    a[0x7A] = 1;
                    f_LoadActorScript(a, D_80147434);
                }
                a[0x70] = 2;
                a[6]++;
                break;
            case 1:
                a[5] = 0;
                break;
            case 2:
                a[4] = 3;
                break;
            }
        }
        break;
    }
    switch (a[0x5F]) {
    case 0:
        S16_AT(b, 0x2E) = S16_AT(a, 0x2E);
        S16_AT(b, 0x32) = S16_AT(a, 0x32) + 0x12C;
        S16_AT(b, 0x36) = S16_AT(a, 0x36);
        break;
    case 1:
        S16_AT(b, 0x2E) = (S32_AT(PTR_AT(a, 0xD0), 0x2C) + S32_AT(PTR_AT(a, 0xDC), 0x2C)) / 2;
        S16_AT(b, 0x32) = (S32_AT(PTR_AT(a, 0xD0), 0x30) + S32_AT(PTR_AT(a, 0xDC), 0x30)) / 2;
        S16_AT(b, 0x36) = (S32_AT(PTR_AT(a, 0xD0), 0x34) + S32_AT(PTR_AT(a, 0xDC), 0x34)) / 2;
        S16_AT(b, 0x56) = (S16_AT(a, 0x56) - 0x400) & 0xFFF;
        S16_AT(b, 0x2E) += (rcos(S16_AT(a, 0x56)) * 40) >> 12;
        S16_AT(b, 0x36) += (-rsin(S16_AT(a, 0x56)) * 40) >> 12;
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
            a[0x5F] = 3;
        }
        break;
    }
    f_AdvanceActorAnimationAndStoreCompletion(a);
}

extern u8 D_801475E4[];
/* Runs the alternate raft-side NPC interaction, records the first raft introduction bit, and selects later
 * dialogue from Nishiki Bird, Potato Bug, and Evil Water Pig progress. */
void f_RunWaterTempleRaftProgressInteraction(u8 *a) {
    u8 *g;

    switch (a[5]) {
    case 0:
        if (f_TestAndQueueActorForRender(a) != 0 && a[0x2B] == 3) {
            f_BeginScriptedInteractionAudio(1, 2);
            f_LoadActorScript(a, D_800A3D70);
            a[0x70] = 2;
            a[6] = 0;
            a[5] = 1;
        }
        break;
    case 1:
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            switch (a[6]) {
            case 0:
                g = (u8 *)&g_GameState;
                if (!(g[0x1D4] & 1)) {
                    g[0x1D4] |= 1;
                    f_LoadActorScript(a, D_801475E4);
                } else {
                    if (g[0x84] != 0xFF) {
                        a[0x7A] = 8;
                    } else if (g[0xAF] != 0xFF) {
                        a[0x7A] = 9;
                    } else if (g[0x74] != 0xFF) {
                        a[0x7A] = 0xA;
                    } else {
                        a[0x7A] = 0xB;
                    }
                    f_LoadActorScript(a, D_80147434);
                }
                a[6] = 1;
                a[0x70] = 2;
                break;
            case 1:
                if (f_StepActorYawTowardAngle(a, 0x2A8, 0x100) != 0) {
                    a[5] = 0;
                }
                break;
            }
        }
        break;
    }
    f_AdvanceActorAnimationAndStoreCompletion(a);
}

extern u8 D_80141524[];
/* Two-mode scripted raft-side NPC lifecycle. One branch coordinates Sink the White Platform and the Raft Guy
 * cutscene; the other records the Water Pig Bag/raft introduction state and quest-dependent dialogue. */
void func_8013A398(u8 *a)
{
    u8 *g;

    switch (a[4]) {
    case 0:
        g = g_FileTable;
        if (f_InitializeMultiPartActorModel(a, 0xF, *(s32 *)(g + 0x78), D_80141524) != 0) {
            break;
        }
        f_SetActorPartModel(*(u8 **)(a + 0xC0), 0x1E, 0xF);
        f_SetActorPartModel(*(u8 **)(a + 0xE0), 0x1E, 0x10);
        *(s32 *)(a + 0x3C) = *(s32 *)(g + 0x38);
        f_InitializeActorScript(a, D_80148790, D_800A3D18);
        a[0x7B] = 0;
        f_SetActorAnimation(a, 0, 0);
        a[0] = 9;
        *(s16 *)(a + 0x80) = 0x8C;
        *(s16 *)(a + 0x82) = 0x118;
        *(s16 *)(a + 0x84) = 0xC0;
        *(s16 *)(a + 0x86) = 0x156;
        *(s16 *)(a + 0x58) = 0;
        *(s16 *)(a + 0x54) = 0;
        switch (a[3]) {
        case 0:
            *(s16 *)(a + 0x56) = 0x400;
            *(void **)(a + 0x14) = f_SpawnLastEvilPigAccessActorFromTable(a, 0);
            break;
        case 1:
            func_801291BC(a);
            *(s16 *)(a + 0x56) = 0x2A8;
            a[0xB] = (a[0xB] & 0xC0) | 0x80;
            break;
        }
        a[0x2B] = 0;
        a[4]++;
        break;
    case 1:
        switch (a[3]) {
        case 0:
            f_RunRaftGuySinkWhitePlatformInteraction(a);
            break;
        case 1:
            f_RunWaterTempleRaftProgressInteraction(a);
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

extern void f_SetActorAnimation();
s32 func_8013A578(u8 *a)
{
    switch (a[0x78]) {
    case 0:
        f_SetActorAnimation(a, 0xA, 0);
        a[0x5F] = 1;
        a[0x78]++;
        break;
    case 1:
        if (a[0x79] == 1) {
            *(s16 *)(a + 0x2E) = 0x3465;
            *(s16 *)(a + 0x32) = -0x168C;
            *(s16 *)(a + 0x56) = 0x514;
            a[0xB] = (a[0xB] & 0xC0) | 0x80;
            D_800BFA42 = 0x82;
            return 1;
        }
        break;
    }
    return 0;
}

s32 func_8013A630(u8 *a)
{
    switch (a[0x78]) {
    default:
        return 0;
    case 0:
        a[0x5F] = 2;
        a[0x78]++;
        break;
    case 1:
        if (a[0x5F] == 3) {
            f_SetActorAnimation(a, 0, 0);
            return 1;
        }
        return 0;
    }
    return 0;
}

/* Runs the three-phase arrival motion embedded in the Too Dark to See completion script. It switches from
 * animation 99 to 100, applies accelerating fixed-point Z motion while lowering Y, clamps Z to 0xF0E2, and
 * returns true at the destination. */
s32 f_RunTooDarkToSeeNpcArrivalMotion(u8 *a)
{
    switch (a[0x78]) {
    case 0:
        a[0x78] = 1;
        f_SetActorAnimationIfChanged(a, 0x63, 0);
        S16_AT(a, 0x4A) = -0x1800;
        S16_AT(a, 0x50) = 0x200;
        break;
    case 1:
        S32_AT(a, 0x30) += S16_AT(a, 0x4A) << 8;
        U16_AT(a, 0x36) -= 8;
        U16_AT(a, 0x4A) += U16_AT(a, 0x50);
        if (S16_AT(a, 0x4A) > 0) {
            a[0x78]++;
            f_SetActorAnimationIfChanged(a, 0x64, 8);
        }
        break;
    case 2:
        S32_AT(a, 0x30) += S16_AT(a, 0x4A) << 8;
        U16_AT(a, 0x36) -= 8;
        U16_AT(a, 0x4A) += U16_AT(a, 0x50);
        if (S16_AT(a, 0x32) >= -0xF1E) {
            S16_AT(a, 0x32) = -0xF1E;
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
s32 f_RunTooDarkToSeeQuestStartAndBoxTurnIn(u8 *a)
{
    u8 *g;

    switch (a[6]) {
    case 0:
        if (g_InteriorTransitionGate == 0) {
            a[6]++;
            f_BeginScriptedInteractionAudio(1, 2);
            f_InitializeActorScript(a, D_80148790, g_TooDarkToSeeQuestStartScript);
            a[0x70] = 1;
        }
        break;
    case 1:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            a[6]++;
            g = (u8 *)&g_GameState;
            if ((*(u16 *)(g + 0x2E) & 0x200) || (g[0x11] & 4)) {
                f_InitializeActorScript(a, D_80148790, g_TooDarkToSeeStartFollowupAlternateScript);
                a[0xBF] = 1;
            } else {
                f_InitializeActorScript(a, D_80148790, g_TooDarkToSeeStartFollowupNormalScript);
                a[0xBF] = 0;
            }
            a[0x70] = 1;
        }
        break;
    case 2:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            if (D_800BFB04 != 0 && a[0xBF] == 0) {
                a[6] = 0;
                f_InitializeActorScript(a, D_80148790, g_TooDarkToSeeCompletionAndWisdomRewardScript);
                a[0x70] = 1;
                return 2;
            }
            a[6]++;
            f_InitializeActorScript(a, D_80148790, g_TooDarkToSeeQuestStartFallbackScript);
            a[0x70] = 1;
        }
        break;
    case 3:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            a[6]++;
            f_EndScriptedInteractionAudio();
            g_ScriptedInteractionMode = 2;
        }
        break;
    case 4:
        if (D_800E806E == 3) {
            a[6]++;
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
static inline void f_RunTooDarkToSeeInProgressDialogue_inl(u8 *a)
{
    s32 s = a[6];
    u8 *g;

    switch (s) {
    case 0:
        if (g_InteriorTransitionGate == 0) {
            {
                s32 one = 1;
                a[6] = one;
                f_BeginScriptedInteractionAudio(one, 2);
            }
            g = (u8 *)&g_GameState;
            if ((*(u16 *)(g + 0x2E) & 0x200) || (g[0x11] & 4)) {
                f_InitializeActorScript(a, D_80148790, g_TooDarkToSeeInProgressDialogueAlternateScript);
            } else {
                f_InitializeActorScript(a, D_80148790, g_TooDarkToSeeInProgressDialogueNormalScript);
            }
            a[0x70] = 1;
        }
        break;
    case 1:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            a[6]++;
            f_EndScriptedInteractionAudio();
            g_ScriptedInteractionMode = 2;
            D_800BF854 = s;
        }
        break;
    }
}
/* f_RunTooDarkToSeeBoxTurnInEntryScript, inlined */
static inline s32 f_RunTooDarkToSeeBoxTurnInEntryScript_inl(u8 *a)
{
    switch (a[6]) {
    case 0:
        if (g_InteriorTransitionGate != 0) {
            return 0;
        }
        {
            s32 one = 1;
            a[6] = one;
            f_BeginScriptedInteractionAudio(one, 2);
        }
        f_InitializeActorScript(a, D_80148790, g_TooDarkToSeeBoxTurnInEntryScript);
        a[0x70] = 1;
        break;
    case 1:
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
/* f_RunTooDarkToSeePostQuestDialogue, inlined */
static inline void f_RunTooDarkToSeePostQuestDialogue_inl(u8 *a)
{
    switch (a[6]) {
    case 0:
        if (a[0x2B] == 3) {
            {
                s32 one = 1;
                a[6] = one;
                f_BeginScriptedInteractionAudio(one, 2);
            }
            if (g_EventHolyPedestal == 0xFF) {
                f_InitializeActorScript(a, D_80148790, g_TooDarkToSeePostQuestAfterHolyPedestalDialogueScript);
            } else {
                f_InitializeActorScript(a, D_80148790, g_TooDarkToSeePostQuestBeforeHolyPedestalDialogueScript);
            }
            a[0x70] = 1;
        }
        break;
    case 1:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            a[6] = 0;
            f_EndScriptedInteractionAudio();
        }
        break;
    }
}
/* Lifecycle for the Water Temple NPC that owns Too Dark to See. It derives its phase from event 0x6E and Snow
 * Firefly Box ownership, starts or resumes the box turn-in scripts, runs the completion and movement
 * sequence, and selects post-quest dialogue according to Holy Pedestal event 0x74. */
void f_UpdateTooDarkToSeeQuestNpcActor(u8 *a)
{
    s32 one = 1;
    u8 *g;
    u8 *h;

    switch (a[4]) {
    case 0:
        g = g_FileTable;
        if (f_InitializeMultiPartActorModel(a, 0xF, *(s32 *)(g + 0x78), D_80141524) != 0) {
            break;
        }
        *(s32 *)(a + 0x3C) = *(s32 *)(g + 0x38);
        f_StartActorSkeletalAnimation(a, D_80148790, 0);
        a[0] = 9;
        *(s16 *)(a + 0x80) = 0x50;
        *(s16 *)(a + 0x82) = 0xA0;
        *(s16 *)(a + 0x84) = 0xC0;
        *(s16 *)(a + 0x86) = 0x156;
        *(s16 *)(a + 0x56) = 0x800;
        h = (u8 *)&g_GameState;
        *(s16 *)(a + 0x54) = 0;
        *(s16 *)(a + 0x58) = 0;
        a[0x2B] = 0;
        a[0x29] = 0;
        a[4]++;
        if (h[0xB2] == 0xFF) {
            a[5] = 3;
            *(s16 *)(a + 0x32) = -0xF1E;
            *(s16 *)(a + 0x36) = 0x1602;
        } else if (h[0xB2] == 0) {
            a[5] = 0;
        } else if (!(*(u16 *)(h + 0x2E) & 0x200) && !(h[0x11] & 4) && h[0x294] != 0) {
            a[5] = 2;
        } else {
            a[5] = one;
        }
        break;
    case 1:
        f_TestAndQueueActorForRender(a);
        f_AdvanceActorAnimationAndStoreCompletion(a);
        switch (a[5]) {
        case 0:
            if (f_RunTooDarkToSeeQuestStartAndBoxTurnIn(a) == 2) {
                a[5] = 2;
                a[6] = 1;
            }
            break;
        case 1:
            f_RunTooDarkToSeeInProgressDialogue_inl(a);
            break;
        case 2:
            if (f_RunTooDarkToSeeBoxTurnInEntryScript_inl(a) != 0) {
                a[5]++;
            }
            break;
        case 3:
            f_RunTooDarkToSeePostQuestDialogue_inl(a);
            break;
        }
        f_UpdateActorScaledOffsetModelTransforms(a);
        a[0x2B] = 0;
        if (g_EventTooDarkToSee != 0xFF) {
            a[1] = 0;
        }
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(a);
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
s32 f_SpawnTooDarkToSeeRevealPropAndConsumeSnowFireflyBox(void *a0)
{
    u8 *r = f_AllocateActor(a0, 2, 3, 0x10);

    if (r != 0) {
        *(void **)(r + 0x1C) = f_UpdateWaterTempleQuestPropActor;
        r[3] = 0x1A;
        r[0x28] |= 0x80;
        f_RemoveItemWithMessage(0x50, 1);
        return 1;
    }
    return 0;
}

/* Configures the completion-script interaction position from Tomba X, Tomba Z minus 200, and fixed Y 0x15ED,
 * switches the current script actor to control mode 3, and returns true. */
s32 f_ConfigureTooDarkToSeeRewardInteractionPosition(void *a0)
{
    S13AE38 v;
    u8 *e;

    e = g_Tomba;
    v.a = *(s16 *)(e + 0x2E);
    v.b = *(s16 *)(e + 0x32) - 0xC8;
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
void f_RunTooDarkToSeeInProgressDialogue(u8 *a)
{
    s32 s = a[6];
    u8 *g;

    switch (s) {
    case 0:
        if (g_InteriorTransitionGate == 0) {
            {
                s32 one = 1;
                a[6] = one;
                f_BeginScriptedInteractionAudio(one, 2);
            }
            g = (u8 *)&g_GameState;
            if ((*(u16 *)(g + 0x2E) & 0x200) || (g[0x11] & 4)) {
                f_InitializeActorScript(a, D_80148790, g_TooDarkToSeeInProgressDialogueAlternateScript);
            } else {
                f_InitializeActorScript(a, D_80148790, g_TooDarkToSeeInProgressDialogueNormalScript);
            }
            a[0x70] = 1;
        }
        break;
    case 1:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            a[6]++;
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
s32 f_RunTooDarkToSeeBoxTurnInEntryScript(u8 *a)
{
    switch (a[6]) {
    case 0:
        if (g_InteriorTransitionGate != 0) {
            return 0;
        }
        {
            s32 one = 1;
            a[6] = one;
            f_BeginScriptedInteractionAudio(one, 2);
        }
        f_InitializeActorScript(a, D_80148790, g_TooDarkToSeeBoxTurnInEntryScript);
        a[0x70] = 1;
        break;
    case 1:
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

/* Standalone post-quest dialogue state machine for the Too Dark to See NPC. On interaction it selects
 * dialogue according to whether Holy Pedestal event 0x74 is complete, runs the script, and restores scripted
 * audio state. */
void f_RunTooDarkToSeePostQuestDialogue(u8 *a)
{
    switch (a[6]) {
    case 0:
        if (a[0x2B] == 3) {
            {
                s32 one = 1;
                a[6] = one;
                f_BeginScriptedInteractionAudio(one, 2);
            }
            if (g_EventHolyPedestal == 0xFF) {
                f_InitializeActorScript(a, D_80148790, g_TooDarkToSeePostQuestAfterHolyPedestalDialogueScript);
            } else {
                f_InitializeActorScript(a, D_80148790, g_TooDarkToSeePostQuestBeforeHolyPedestalDialogueScript);
            }
            a[0x70] = 1;
        }
        break;
    case 1:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            a[6] = 0;
            f_EndScriptedInteractionAudio();
        }
        break;
    }
}

extern u8 D_8014796C[];
void func_8013B1DC(u8 *a) {
    if (g_TombaZone_s8Array == 0x2B) {
        a[0] = 3;
    } else {
        a[0] = 2;
    }
    f_TestAndQueueActorForRender(a);
    switch (a[5]) {
    case 0:
        if (!(g_Tomba_appearanceFlags & 0x8200) && g_TombaZone_s8Array == 0x2B && g_TombaX_s8Array >= 0x37AA) {
            a[5] = 1;
        }
        break;
    case 1:
        if (f_TryPrepareTombaForInteraction() != 0) {
            f_BeginScriptedInteractionAudio(1, 2);
            f_LoadActorScript(a, D_8014796C);
            a[0x70] = 2;
            a[5]++;
        }
        break;
    case 2:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            D_800BFA43 = 1;
            a[0] = 9;
            S16_AT(a, 0x84) = 0xC0;
            S16_AT(a, 0x86) = 0x180;
            a[6] = 0;
            a[5] = 0;
            a[0x5E] = 1;
        }
        break;
    }
    f_AdvanceActorAnimationAndStoreCompletion(a);
}

extern u8 D_800BFA38;
extern u8 D_80147A3C[];
extern u8 D_8014795C[];
void func_8013B32C(u8 *a) {
    if (g_TombaZone_s8Array == 0x2B) {
        a[0] = 9;
    } else {
        a[0] = 2;
    }
    switch (a[5]) {
    case 0:
        if (f_TestAndQueueActorForRender(a) != 0 && a[0x2B] == 3) {
            f_BeginScriptedInteractionAudio(1, 2);
            f_LoadActorScript(a, D_800A3D70);
            a[0x70] = 2;
            a[6] = 0;
            a[5] = 1;
        }
        break;
    case 1:
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            switch (a[6]) {
            case 0:
                if (D_800BFA38 != 0) {
                    f_LoadActorScript(a, D_80147A3C);
                    a[6] = 2;
                } else {
                    a[0x7A] = 4;
                    f_LoadActorScript(a, D_8014795C);
                    a[6] = 1;
                }
                a[0x70] = 2;
                break;
            case 2:
                D_800BFA43 = 2;
                a[0x5E] = 2;
            case 1:
                a[5] = 0;
                break;
            }
        }
        break;
    }
    f_AdvanceActorAnimationAndStoreCompletion(a);
}

s32 func_8013B49C(u8 *a)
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
s32 func_8013B6FC(u8 *a)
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
void func_8013B9F8(u8 *a) {
    if (g_TombaZone_s8Array == 0x2D) {
        a[0] = 9;
    } else {
        a[0] = 2;
    }
    switch (a[5]) {
    case 0:
        if (f_TestAndQueueActorForRender(a) != 0 && a[0x2B] == 3) {
            f_BeginScriptedInteractionAudio(1, 2);
            f_LoadActorScript(a, D_800A3D70);
            a[0x70] = 2;
            a[6] = 0;
            a[5] = 1;
        }
        break;
    case 1:
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            switch (a[6]) {
            case 0:
                if (D_800BFB51 != 0) {
                    f_LoadActorScript(a, D_80147AF4);
                    a[6] = 2;
                } else {
                    a[0x7A] = 0xC;
                    f_LoadActorScript(a, D_8014795C);
                    a[6] = 1;
                }
                a[0x70] = 2;
                break;
            case 2:
                a[0x5E] = 3;
            case 1:
                a[5] = 0;
                break;
            }
        }
        break;
    }
    f_AdvanceActorAnimationAndStoreCompletion(a);
}

void func_8013BB64(u8 *a) {
    if (g_TombaZone_s8Array == 0x2D) {
        a[0] = 9;
    } else {
        a[0] = 2;
    }
    switch (a[5]) {
    case 0:
        if (f_TestAndQueueActorForRender(a) != 0 && a[0x2B] == 3) {
            f_BeginScriptedInteractionAudio(1, 2);
            f_LoadActorScript(a, D_800A3D70);
            a[0x70] = 2;
            a[6] = 0;
            a[5] = 1;
        }
        break;
    case 1:
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            switch (a[6]) {
            case 0:
                if (g_PurifiedAreas & 0x100) {
                    a[0x7A] = 0x11;
                } else {
                    a[0x7A] = 0x10;
                }
                f_LoadActorScript(a, D_8014795C);
                a[6] = 1;
                a[0x70] = 2;
                break;
            case 1:
                a[5] = 0;
                break;
            }
        }
        break;
    }
    f_AdvanceActorAnimationAndStoreCompletion(a);
}

extern u8 D_801414AC[];
void func_8013BCAC(u8 *a)
{
    u8 *g;

    switch (a[4]) {
    case 0:
        g = g_FileTable;
        if (f_InitializeMultiPartActorModel(a, 0xF, *(s32 *)(g + 0x3C), D_801414AC) != 0) {
            break;
        }
        *(s32 *)(a + 0x3C) = *(s32 *)(g + 0x38);
        f_InitializeActorScript(a, D_80148790, D_800A3D18);
        a[0x7B] = 0;
        f_SetActorAnimation(a, 0, 0);
        a[0] = 9;
        *(s16 *)(a + 0x80) = 0x8C;
        *(s16 *)(a + 0x82) = 0x118;
        *(s16 *)(a + 0x84) = 0xC0;
        *(s16 *)(a + 0x86) = 0x180;
        *(s16 *)(a + 0x58) = 0;
        *(s16 *)(a + 0x54) = 0;
        *(s16 *)(a + 0x42) = 0;
        a[0xB] = (a[0xB] & 0xC0) | 0x80;
        switch (D_800BFA43) {
        case 0:
            a[0] = 2;
            *(s16 *)(a + 0x84) = 0x7D0;
            *(s16 *)(a + 0x86) = 0x890;
            *(s16 *)(a + 0x56) = 0x92E;
            a[0x5E] = 0;
            break;
        case 1:
            *(s16 *)(a + 0x2E) = 0x3911;
            *(s16 *)(a + 0x32) = -0x231C;
            *(s16 *)(a + 0x36) = 0x23A8;
            *(s16 *)(a + 0x56) = 0xD2A;
            a[0x5E] = 1;
            break;
        case 2:
        default:
            a[0] = 2;
            *(s16 *)(a + 0x2E) = 0x3731;
            *(s16 *)(a + 0x32) = -0x231C;
            *(s16 *)(a + 0x36) = 0x2008;
            *(s16 *)(a + 0x56) = 0x52A;
            if (D_800BFA43 == 2) {
                a[0x5E] = 2;
            } else {
                f_SpawnFlaggedTransientEffectAtFixedPosition(0x90C, a + 0x2C, -0xA);
                a[0x5E] = 3;
            }
            break;
        }
        a[0x2B] = 0;
        a[4]++;
        break;
    case 1:
        switch (a[0x5E]) {
        case 0:
            func_8013B1DC(a);
            break;
        case 1:
            func_8013B32C(a);
            break;
        case 2:
            func_8013B9F8(a);
            break;
        case 3:
            func_8013BB64(a);
            break;
        }
        if (a[1] != 0) {
            f_UpdateActorScaledOffsetModelTransforms(a);
        }
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

s32 func_8013BF30(u8 *a)
{
    void *r;
    switch (a[0x78]) {
    default:
        return 0;
    case 0:
        r = func_801238D0(a, 4);
        if (r != 0) {
            D_800BFA38 = 2;
            *(void **)(a + 0x14) = r;
            f_StartTombaScriptedAnimation(g_Tomba, 0xCF, 2);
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

s32 func_8013BFD0(void *arg0) {
    S8_AT(VOIDP_AT(arg0, 0x14), 5) = 1;
    return 1;
}

s32 func_8013BFE4(u8 *a) {
    u8 *c = g_SpawnedPickup;
    s32 r;

    switch (a[0x78]) {
    case 0:
        f_SetActorAnimation(a, 0x11, 4);
        f_StartTombaScriptedAnimation(g_Tomba, 0x80B4, 4);
        a[0x78]++;
        break;
    case 1:
        if (*(u16 *)(*(u8 **)(a + 0x38) + 4) != 0) {
            f_StartControllerVibration(0, 0, 0xA0, 4);
            if (S16_AT(a, 0x72) == 0) {
                f_PlaySoundEffect(0x31, 8, 0);
            } else {
                f_PlaySoundEffect(0xF, 5, 0);
            }
            a[0x78] = 2;
        }
        break;
    case 2:
        r = rand() & 0xF;
        *(s16 *)(c + 0x2E) = U16_AT(a, 0x48) + 7 - r;
        r = rand() & 0xF;
        *(s16 *)(c + 0x32) = U16_AT(a, 0x4A) + 7 - r;
        r = rand() & 0xF;
        *(s16 *)(c + 0x36) = U16_AT(a, 0x4C) + 7 - r;
        if (a[0x79] == 1) {
            *(s16 *)(c + 0x2E) = U16_AT(a, 0x48);
            *(s16 *)(c + 0x32) = U16_AT(a, 0x4A);
            *(s16 *)(c + 0x36) = U16_AT(a, 0x4C);
            return 1;
        }
        break;
    }
    return 0;
}

s32 func_8013C170(u8 *a) {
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
void f_RunCrystalPanelMakerCraftingInteraction(u8 *a) {
    u8 *g;
    s32 n;
    s32 st = a[5];
    switch (st) {
    case 0:
        if (f_TestAndQueueActorForRender(a) != 0 && a[0x2B] == 3) {
            f_BeginScriptedInteractionAudio(1, 2);
            f_LoadActorScript(a, D_800A3D90_u8Array);
            a[0x70] = 2;
            if (D_800BFA36 == 0) {
                a[6] = 0;
            } else {
                a[6] = 1;
            }
            a[5] = 1;
        }
        break;
    case 1:
        a[1] = st;
        f_QueueClass2Or9ActorForRender(a);
        f_RunActorScriptInterpreter(a);
        if (a[0x70] != 0xFF) break;
        n = a[6];
        switch (n) {
        case 0:
            f_LoadActorScript(a, D_80147C3C);
            a[0x70] = 2;
            a[6] = 1;
            break;
        case 1:
            g = (u8 *)&g_GameState;
            if (g[0x2E2] == 0) {
                if (g[0x1C6] == 0) {
                    g[0x1C6] = 1;
                    f_LoadActorScript(a, D_800A3E58);
                } else {
                    a[0x7A] = 3;
                    f_LoadActorScript(a, D_80147C2C);
                }
            } else {
                g[0x1C6] = 2;
                f_LoadActorScript(a, D_80147C64);
            }
            a[6] = 2;
            a[0x70] = 2;
            break;
        case 2:
            if (f_StepActorYawTowardAngle(a, 0x6D2, 0x100) != 0) {
                if (D_800BFA36 == 2) {
                    a[0x5E] = 1;
                }
                a[5] = 0;
            }
            break;
        }
        break;
    }
    f_AdvanceActorAnimationAndStoreCompletion(a);
}

/* Runs the Crystal Panel maker's post-crafting dialogue, selecting text from the mermaid, white-platform,
 * reflector, and Evil Water Pig quest states. */
void f_RunCrystalPanelMakerPostCraftInteraction(u8 *a) {
    u8 *g;

    switch (a[5]) {
    case 0:
        if (f_TestAndQueueActorForRender(a) != 0 && a[0x2B] == 3) {
            f_BeginScriptedInteractionAudio(1, 2);
            f_LoadActorScript(a, D_800A3D90_u8Array);
            a[0x70] = 2;
            a[6] = 0;
            a[5] = 1;
        }
        break;
    case 1:
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            switch (a[6]) {
            case 0:
                g = (u8 *)&g_GameState;
                if (g[0x6E] != 0xFF) {
                    a[0x7A] = 0xA;
                } else if (g[0x71] != 0xFF) {
                    a[0x7A] = 0xC;
                } else if (g[0x73] == 0) {
                    a[0x7A] = 0xD;
                } else if (g[0x73] != 0xFF) {
                    a[0x7A] = 0xB;
                } else if (g[0x74] != 0xFF) {
                    a[0x7A] = 0xD;
                } else {
                    a[0x7A] = 0xE;
                }
                f_LoadActorScript(a, D_80147C2C);
                a[0x70] = 2;
                a[6]++;
                break;
            case 1:
                a[5] = 0;
                break;
            }
        }
        break;
    }
    f_AdvanceActorAnimationAndStoreCompletion(a);
}

/* Scripted Crystal Panel maker lifecycle. It branches on Crystal ownership and MakingCrystalPanelCutscene,
 * then switches to post-crafting dialogue after the panel is made. */
void f_UpdateCrystalPanelMakerNpcActor(u8 *a)
{
    u8 *g;
    s32 k;

    switch (a[4]) {
    case 0:
        g = g_FileTable;
        if (f_InitializeMultiPartActorModel(a, 0xF, *(s32 *)(g + 0x78), D_80141524) != 0) {
            break;
        }
        f_SetActorPartModel(*(u8 **)(a + 0xC4), 0x1E, 0x11);
        *(s32 *)(a + 0x3C) = *(s32 *)(g + 0x38);
        f_InitializeActorScript(a, D_80148790, D_800A3D18);
        a[0x7B] = 2;
        f_SetActorAnimation(a, 2, 0);
        k = 0x80;
        a[0xB] = k;
        a[0] = 9;
        *(s16 *)(a + 0x82) = 0x100;
        *(s16 *)(a + 0x84) = 0xA0;
        *(s16 *)(a + 0x86) = 0x136;
        *(s16 *)(a + 0x56) = 0x6D2;
        *(s16 *)(a + 0x80) = k;
        *(s16 *)(a + 0x58) = 0;
        *(s16 *)(a + 0x54) = 0;
        if (D_800BFA36 != 2) {
            a[0x5E] = 0;
        } else {
            a[0x5E] = 1;
        }
        a[0x2B] = 0;
        a[4]++;
        break;
    case 1:
        switch (a[0x5E]) {
        case 0:
            f_RunCrystalPanelMakerCraftingInteraction(a);
            break;
        case 1:
            f_RunCrystalPanelMakerPostCraftInteraction(a);
            break;
        }
        if (a[1] != 0) {
            f_UpdateActorScaledOffsetModelTransforms(a);
        }
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

s32 func_8013C860(u8 *p)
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
void func_8013CAC0(void *arg0);
void func_8013CB14(u8 *a);
void f_Advance100YearOldManScriptState(u8 *p);
/* Scripted 100-Year-Old Man lifecycle selected by event and 100-Year Amulet ownership, including pre-event,
 * turn, dialogue, and completion phases. */
void f_Update100YearOldManActor(u8 *a)
{
    u8 *g;
    u8 *st;
    u8 v;

    switch (a[4]) {
    case 0:
        g = g_FileTable;
        if (f_InitializeMultiPartActorModel(a, 0xF, *(s32 *)(g + 0x3C), D_80141614) != 0) {
            break;
        }
        *(s32 *)(a + 0x3C) = *(s32 *)(g + 0x38);
        f_InitializeActorScript(a, D_80148790, D_800A3D90_u8Array);
        f_SetActorAnimation(a, 0xB, 0);
        *(s16 *)(a + 0x56) = 0x140;
        st = (u8 *)&g_GameState;
        v = st[0xCD];
        if (v == 0xFF) {
            a[0x5E] = 3;
            f_SetActorAnimationIfChanged(a, 0, 0);
        } else if (!(v & 0x40)) {
            a[0x5E] = 0;
        } else if (st[0x2E9] != 0) {
            a[0x5E] = 2;
        } else {
            a[0x5E] = 1;
        }
        a[0] = 9;
        *(s16 *)(a + 0x80) = 0x8C;
        *(s16 *)(a + 0x82) = 0x118;
        *(s16 *)(a + 0x84) = 0x50;
        *(s16 *)(a + 0x86) = 0x90;
        a[0x2B] = 0;
        a[0x29] = 0;
        *(s16 *)(a + 0x54) = 0;
        *(s16 *)(a + 0x56) = 0x800;
        *(s16 *)(a + 0x58) = 0;
        a[4]++;
        break;
    case 1:
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        f_RunActorScriptInterpreter(a);
        f_AdvanceActorAnimationAndStoreCompletion(a);
        switch (a[5]) {
        case 0:
            func_8013CAC0(a);
            break;
        case 1:
            func_8013CB14(a);
            break;
        case 2:
            f_Advance100YearOldManScriptState(a);
            break;
        }
        a[0x2B] = 0;
        f_UpdateActorScaledOffsetModelTransforms(a);
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

extern M2C_UNK D_800A3D90;
void func_8013CAC0(void *arg0) {
    if (U8_AT(arg0, 0x2B) == 3) {
        f_BeginScriptedInteractionAudio(1, 1);
        f_LoadActorScript(arg0, &D_800A3D90);
        S8_AT(arg0, 0x70) = 1;
        S8_AT(arg0, 5) = 1;
    }
}

extern void *D_80147E24[];
void func_8013CB14(u8 *a)
{
    if (a[0x71] == 0xFF) {
        f_LoadActorScript(a, D_80147E24[a[0x5E]]);
        a[5] = 2;
        a[0x70] = 1;
    }
}

/* Script callback for the 100-Year-Old Man actor. After script completion it records the event's intermediate
 * bit, advances the actor's script mode, and resets its interaction phase. */
void f_Advance100YearOldManScriptState(u8 *p)
{
    u8 *g;

    if (p[0x71] == 0xFF) {
        switch (p[0x5E]) {
        case 0:
            g = (u8 *)&g_GameState;
            g[0xCD] |= 0x40;
        case 2:
            p[0x5E]++;
            break;
        }
        p[5] = 0;
    }
}

extern u8 D_800BFB59;
s32 func_8013CBD4(u8 *a)
{
    if (D_800BFB59 != 0) {
        a[0x5E] = 0x2;
        return 3;
    }
    return 2;
}

extern s16 D_80147E98[][5];
s32 func_8013CBFC(u8 *a)
{
    s16 v[3];
    s16 *t = D_80147E98[S16_AT(a, 0x72)];
    u8 *r;
    u8 *q;
    s32 hy, tx, ty, tz, tw;

    switch (a[0x78]) {
    case 0:
        if (S16_AT(a, 0x72) == 1) {
            g_CameraState_mode = 8;
            f_SetCameraFocusPosition(a + 0x2C);
            r = f_SpawnTransientEffectAtShortPosition(0x913, 0, -0x1E);
            if (r != 0) {
                *(u8 **)(r + 0x10) = a;
            }
            *(u8 **)(a + 0x10) = r;
        } else {
            f_PlaySoundEffect(2, -7, 0);
            S32_AT(a, 0x10) = 0;
        }
        f_SetActorAnimation(a, 2, 4);
        ty = t[1];
        hy = S16_AT(a, 0x32);
        tz = t[2];
        tw = t[3];
        S16_AT(a, 0x4E) = ((t[0] - S16_AT(a, 0x2E)) << 8) / t[4];
        S16_AT(a, 0x50) = ((ty - hy) << 8) / t[4];
        S16_AT(a, 0x52) = ((tz - S16_AT(a, 0x36)) << 8) / t[4];
        S16_AT(a, 0x4C) = ((tw - S16_AT(a, 0x58)) << 8) / t[4];
        S16_AT(a, 0x40) = t[4];
        a[0x78]++;
    case 1:
        if (S16_AT(a, 0x72) == 0 && S16_AT(a, 0x40) == t[4] - 7) {
            v[0] = U16_AT(S32_AT(a, 0xD8), 0x2C);
            v[1] = -0x2208;
            v[2] = U16_AT(S32_AT(a, 0xD8), 0x34);
            func_8011BD98(7, v, 0x10);
        }
        if (S16_AT(a, 0x40) == 0) {
            f_SetActorAnimation(a, 0, 4);
            S16_AT(a, 0x2E) = t[0];
            S16_AT(a, 0x32) = t[1];
            S16_AT(a, 0x36) = t[2];
            S16_AT(a, 0x58) = t[3];
            q = (u8 *)S32_AT(a, 0x10);
            if (q != 0) {
                q[4] = 2;
            }
            return 1;
        }
        if (S16_AT(a, 0x72) == 1 && S16_AT(a, 0x32) >= -0x2AF8) {
            f_SetCameraFocusPosition(a + 0x2C);
        }
        S16_AT(a, 0x40)--;
        S32_AT(a, 0x2C) += S16_AT(a, 0x4E) << 8;
        S32_AT(a, 0x30) += S16_AT(a, 0x50) << 8;
        S32_AT(a, 0x34) += S16_AT(a, 0x52) << 8;
        S16_AT(a, 0x58) += S16_AT(a, 0x4C) >> 8;
        break;
    }
    return 0;
}

s32 func_8013CF34(u8 *a) {
    u8 *o;
    s32 dx, dy, dz, dw;
    switch (a[0x78]) {
    case 0:
        o = f_SpawnTransientEffectAtShortPosition(0x918, 0, -0x1E);
        if (o != 0) {
            *(u8 **)(o + 0x10) = a;
        }
        f_PlaySoundEffect(7, 0xF, 0);
        f_SetActorAnimation(a, 2, 4);
        dx = 0x3335 - S16_AT(a, 0x2E);
        dy = -0x21BC - S16_AT(a, 0x32);
        dz = 0x1D15 - S16_AT(a, 0x36);
        dw = 0xD20 - S16_AT(a, 0x56);
        S16_AT(a, 0x4E) = (dx << 8) / 32;
        S16_AT(a, 0x50) = (dy << 8) / 32;
        S16_AT(a, 0x52) = (dz << 8) / 32;
        S16_AT(a, 0x4C) = (dw << 8) / 32;
        S16_AT(a, 0x4A) = -0x2C00;
        S16_AT(a, 0x40) = 0x20;
        a[0x78]++;
    case 1:
        if (S16_AT(a, 0x40) == 0) {
            f_SetActorAnimation(a, 0, 4);
            S16_AT(a, 0x2E) = 0x3335;
            S16_AT(a, 0x32) = -0x21BC;
            S16_AT(a, 0x36) = 0x1D15;
            S16_AT(a, 0x58) = 0xD20;
            f_PlaySoundEffect(7, 2, 0);
            return 1;
        }
        S16_AT(a, 0x40)--;
        S32_AT(a, 0x2C) += S16_AT(a, 0x4E) << 8;
        S32_AT(a, 0x30) += S16_AT(a, 0x50) << 8;
        S32_AT(a, 0x34) += S16_AT(a, 0x52) << 8;
        S16_AT(a, 0x56) += S16_AT(a, 0x4C) >> 8;
        S32_AT(a, 0x30) += S16_AT(a, 0x4A) << 8;
        S16_AT(a, 0x4A) += 0x380;
        if (S16_AT(a, 0x32) >= -0x21BB) {
            S16_AT(a, 0x32) = -0x21BC;
        }
        if (S16_AT(a, 0x4A) >= 0) {
            S16_AT(a, 0x58) += 0x18;
            if (S16_AT(a, 0x58) > 0x1000) {
                S16_AT(a, 0x58) = 0x1000;
            }
        }
        break;
    }
    return 0;
}

extern u8 D_80147E40[];
extern u8 D_80147EAC[];
void func_8013D178(u8 *a) {
    u8 *o;
    s32 s;
    switch (a[5]) {
    case 0:
        if (g_EventWakeUpTheGiantFish == 0) {
            a[5] = 1;
        } else {
            a[5] = 2;
        }
        a[6] = 0;
        break;
    case 1:
        f_TestAndQueueActorForRender(a);
        switch (a[6]) {
        case 0:
            if (g_Tomba_appearanceFlags & 0x8200) break;
            if (g_TombaZone_s8Array != 0x15) break;
            if (g_TombaZ_s8Array < 0x16A8) break;
            a[6] = 1;
            break;
        case 1:
            if (f_TryPrepareTombaForInteraction() != 0) {
                f_BeginScriptedInteractionAudio(1, 2);
                f_LoadActorScript(a, D_80147E40);
                a[0x70] = 2;
                a[6]++;
            }
            break;
        case 2:
            f_RunActorScriptInterpreter(a);
            if (a[0x70] == 0xFF) {
                a[6] = 0;
                a[5]++;
            }
            break;
        }
        break;
    case 2:
        s = a[6];
        switch (s) {
        case 0:
            if (g_TombaZone_s8Array == 0x15) {
                a[1] = 1;
                f_QueueClass2Or9ActorForRender(a);
            } else {
                f_TestAndQueueActorForRender(a);
            }
            if (D_800BFA3B == 3) {
                o = f_SpawnTransientEffectAtShortPosition(0x915, 0, -0x1E);
                if (o != 0) {
                    *(u8 **)(o + 0x10) = a;
                }
                f_LoadActorScript(a, D_80147EAC);
                a[0x70] = 2;
                f_SetActorPartModel(*(s32 *)(a + 0xD8), 0x21, 6);
                a[6]++;
            }
            break;
        case 1:
            a[1] = s;
            f_QueueClass2Or9ActorForRender(a);
            f_RunActorScriptInterpreter(a);
            if (a[0x70] == 0xFF) {
                a[4] = 3;
            }
            break;
        }
        break;
    }
    f_AdvanceActorAnimationAndStoreCompletion(a);
}

extern u8 D_80141814[];
extern u8 D_80149E30[];
/* Scripted Giant Fish wake-up actor. It waits for the matching location and event state, prepares Tomba
 * interaction, runs the wake-up presentation, swaps the fish model, and retires afterward. */
void f_UpdateGiantFishWakeupActor(u8 *a)
{
    u8 *g;

    switch (a[4]) {
    case 0:
        g = g_FileTable;
        if (f_InitializeMultiPartActorModel(a, 7, *(s32 *)(g + 0x84), D_80141814) != 0) {
            break;
        }
        *(s32 *)(a + 0x3C) = *(s32 *)(g + 0x88);
        f_SetActorPartModel(*(u8 **)(a + 0xD8), 0x21, 7);
        f_InitializeActorScript(a, D_80149E30, D_800A3D18);
        f_SetActorAnimation(a, 0, 0);
        a[0] = 2;
        a[0x2B] = 0;
        a[0x29] = 0;
        *(s16 *)(a + 0x54) = 0;
        *(s16 *)(a + 0x56) = 0x568;
        *(s16 *)(a + 0x58) = 0;
        a[4]++;
        break;
    case 1:
        func_8013D178(a);
        if (a[1] != 0) {
            f_UpdateActorScaledOffsetModelTransforms(a);
        }
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

s32 func_8013D4EC(void *arg0) {
    u16 temp_v0;

    if ((g_TombaCutsceneControl != 0) || (temp_v0 = U16_AT(arg0, 0x72), U16_AT(arg0, 0x72) = (u16) (temp_v0 - 1), ((temp_v0 << 0x10) <= 0))) {
        return 1;
    }
    return 0;
}

s32 func_8013D528(u8 *a) {
    s32 k = 0x66;
    s32 t;
    if (S16_AT(a, 0x72) == 0) {
        k = 0x2C;
    }
    switch (a[0x78]) {
    case 0:
        f_PlaySoundEffect(7, -6, 0);
        S16_AT(a, 0x64) = U16_AT(a, 0x56) + 0x800;
        if (S16_AT(a, 0x72) == 0) {
            f_SetActorAnimation(a, 1, 4);
        } else {
            f_SetActorAnimation(a, 2, 4);
        }
        a[0x78]++;
        break;
    case 1:
        t = U16_AT(a, 0x56) + k;
        U16_AT(a, 0x56) = t;
        if ((s16)t >= S16_AT(a, 0x64)) {
            U16_AT(a, 0x56) = t & 0xFFF;
            f_SetActorAnimation(a, 0, 4);
            return 1;
        }
        break;
    default:
        return 0;
    }
    return 0;
}

s32 func_8013D614(u8 *p)
{
    s32 i = 0;

    p[0xD] |= 4;
    for (; i < p[9]; i++) {
        (*(u8 **)(p + 0xC0 + i * 4))[0x3F] = 0xF1;
    }
    return 1;
}

s32 func_8013D65C(void *arg0) {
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
void func_8013D670(s16 kind, s16 idx)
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

void func_8011BC14();
/* Lifecycle for one Too Dark to See reveal effect. It initializes the effect renderer and motion, keeps it
 * visible, adds escalating sound for variant 0 after cutscene state 0x13, and retires other variants once the
 * sequence passes that state. */
void f_UpdateTooDarkToSeeCutsceneEffectActor(u8 *a) {
    switch (a[4]) {
    case 0:
        a[0xB] = 0x16;
        a[0xD] = 1;
        S32_AT(a, 0x78) = 0;
        S32_AT(a, 0x7C) = (s32)func_8011BC14;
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
    u8 *p = f_AllocateActor(0, 0, 2, 71);

    if (p != NULL) {
        VOIDP_AT(p, 0x1C) = f_UpdateTooDarkToSeeCutsceneEffectActor;
        p[0x3] = b;
        p[0x28] = (p[0x28] | 0x80);
        S16_AT(p, 0x2E) = U16_AT(a, 0x2);
        S16_AT(p, 0x32) = U16_AT(a, 0x6);
        S16_AT(p, 0x36) = U16_AT(a, 0xA);
    }
    return p;
}

/* Updates the Holy Pedestal's fixed activation field. It eases radius and intensity in or out with the shared
 * activation flag, renders effect 0x907 every 16 frames, and after 31 overlapping frames advances the matched
 * active type-1/class-0 actor to lifecycle 2, phase 3. It is spawned directly by the pedestal lifecycle. */
void f_UpdateHolyPedestalActivationEffectActor(u8 *a)
{
    u8 *o;

    switch (a[4]) {
    case 0:
        a[0xB] = 0x20;
        *(void **)(a + 0x18) = func_8011973C;
        S16_AT(a, 0x86) = 0x1A4;
        S16_AT(a, 0x84) = 0;
        S16_AT(a, 0x40) = 0;
        if (g_Area0SpawnedIndexedPickupMask != 0) {
            S16_AT(a, 0x60) = 0x100;
            a[4] = 1;
            S16_AT(a, 0x80) = 0x32;
            a[0] = 1;
        } else {
            a[4] = 2;
            S16_AT(a, 0x80) = 0;
            S16_AT(a, 0x60) = 0;
            a[0] = 2;
        }
        S16_AT(a, 0x82) = U16_AT(a, 0x80) * 2;
        break;
    case 1:
        if (g_Area0SpawnedIndexedPickupMask == 0) {
            a[4] = 2;
            a[0] = 2;
        }
        if (S16_AT(a, 0x60) < 0x100) {
            S16_AT(a, 0x60) += ((0x100 - S16_AT(a, 0x60)) >> 2) + 1;
        }
        if (S16_AT(a, 0x80) < 0x32) {
            S16_AT(a, 0x80) += ((0x32 - S16_AT(a, 0x80)) >> 2) + 1;
        }
        if (f_TestAndQueueActorForRender(a) != 0 && !(*(u16 *)g_FrameCounter & 0xF)) {
            f_SpawnTransientEffectAtFixedPosition(0x907, a + 0x2C, -0x14);
        }
        if (a[1] != 0 && S16_AT(a, 0x80) >= 0xB && (o = f_FindOverlappingActiveType1Class0Actor(a)) != 0) {
            S16_AT(a, 0x40)++;
            if (S16_AT(a, 0x40) >= 0x1F) {
                o[0] = 2;
                o[4] = 2;
                o[5] = 3;
                o[6] = 0;
            }
        } else {
            S16_AT(a, 0x40) = 0;
        }
        break;
    case 2:
        S16_AT(a, 0x40) = 0;
        if (g_Area0SpawnedIndexedPickupMask != 0) {
            a[4] = 1;
        }
        if (S16_AT(a, 0x60) != 0) {
            S16_AT(a, 0x60) -= (S16_AT(a, 0x60) >> 2) + 1;
        }
        if (S16_AT(a, 0x80) != 0) {
            S16_AT(a, 0x80) -= (S16_AT(a, 0x80) >> 2) + 1;
        }
        f_TestAndQueueActorForRender(a);
        break;
    case 3:
        f_DestroyActor(a);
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
u8 func_8013E038(CrdMenu *a)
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
void func_8013E278(CrdMenu *a)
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
        func_8001CBA8(a, a->x46);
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
void func_8013E3E0(CrdMenu *a)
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
            func_80121110(a->x14);
            e = D_800BED90 + a->x46 * 0x384;
            func_801211BC(a->x14, e + 0x32, e + 0x30);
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
void func_8013E638(CrdMenu *a)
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

    switch (a->x1) {
    case 0:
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
        if (firstfile(path, &dir) != 0) {
            nm = (char *)&dir;
            do {
                if (strncmp(D_8010A48C, nm, 0x12) == 0) {
                    sprintf(path, D_8010A4A0, (u8)port, nm);
                    pp = path;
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
                    if (ok == 0) {
                        func_8001CBA8(a, a->x46);
                        a->x3E = 2;
                        a->x3F = 0x64;
                        a->x40 = 0;
                        a->x1 = 0;
                        return;
                    }
                    h = hdr;
                    if (nm[n] == '0') {
                        e = tbl + atoi(&nm[n + 1]) * 0x3C;
                    } else {
                        e = tbl + atoi(&nm[n]) * 0x3C;
                    }
                    ((CrdEnt *)e)->used = 1;
                    ((CrdEnt *)e)->x2 = 1;
                    strcpy(e + 3, path);
                    ((CrdEnt *)e)->x24 = h[0x13];
                    ((CrdEnt *)e)->x34 = *(u32 *)(h + 8);
                    ((CrdEnt *)e)->x38 = *(u32 *)(h + 0xC);
                }
            } while (nextfile(&dir) != 0);
        }
        e = (u8 *)CRD_ENT[a->x46];
        ((u8 *)a + a->x46)[0x4E] = 0;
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
    case 1:
        _card_info((u8)port);
        a->x43 = 0;
        a->x1++;
        break;
    case 2:
        a->x3E = crd_card_event_wait();
        if (a->x3E == 0) {
            break;
        }
        if (a->x3E != 1) {
            func_8001CBA8(a, a->x46);
            a->x3E = 2;
        }
        a->x3F = 0x64;
        a->x40 = 0;
        a->x1 = 0;
        break;
    }
}

extern s32 D_800A2928;
void func_80140C00(u8 *p, u8 a1);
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
void func_8013EB88(CrdMenu *a)
{
    s32 port = a->x46 << 4;

    switch (a->x1) {
    case 0:
        _card_info((u8)port);
        a->x43 = 0;
        ((u8 *)a + a->x46)[0x4C] = 0;
        a->x1++;
        break;
    case 1:
        a->x3E = crd_card_event_wait();
        if (a->x3E == 0) {
            break;
        }
        switch (a->x3E) {
        case 1:
            if (((u8 *)a + a->x46)[0x4E] != 0xFF) {
                a->x3F = 0x64;
                a->x40 = 0;
                break;
            }
        case 4:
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
        case 2:
            a->x3F = 0x64;
            a->x40 = 0;
            CRD_MSG_EB(0x35, D_800A2928);
            func_80140C00((u8 *)a, 0x1E);
            break;
        default:
            func_8001CBA8(a, a->x46);
            a->x3E = 2;
            a->x3F = 0x64;
            a->x40 = 0;
            break;
        }
        break;
    case 2:
        TestEvent(D_800BF498.x1C);
        TestEvent(D_800BF498.x20);
        TestEvent(D_800BF498.x24);
        TestEvent(D_800BF498.x28);
        _card_load((u8)port);
        a->x43 = 0;
        a->x1++;
        break;
    case 3:
        a->x3E = crd_card_event_wait();
        if (a->x3E == 0) {
            break;
        }
        switch (a->x3E) {
        case 4:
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
        case 2:
            CRD_MSG_EB(0x35, D_800A2928);
            func_80140C00((u8 *)a, 0x1E);
            a->x3F = 0x64;
            a->x40 = 0;
            break;
        case 3:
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
void func_8013F03C(u8 *a)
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
void func_8013F150(u8 *a)
{
    QHud q;
    RHud r;
    u8 *p;
    u32 *p2;
    s32 i, j;

    f_DrawTallMenuText(0x14, 0x12, 0, D_8010A4AC, 5);
    func_8005019C(D_8010A4B4, 0x40, 0, 5);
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
void func_8013F40C(CrdMenu *a)
{
    CrdRect r;
    s32 w, n;
    u8 *s;

    if (*a->x10 != 0) {
        f_DrawTallMenuText(0x64, 8, 0, a->x10, 4);
        func_8005019C(D_8010A4C4, 0x40, 0, 4);
    }
    s = a->xC;
    if (*s != 0) {
        crd_measure(s, &w, &n);
        r.x = 0xA0 - w * 4;
        r.y = 0x52;
        r.w = w * 8;
        r.h = n * 16;
        f_DrawTallMenuText(r.x, 0x52, 0, D_800BF498.xC, 4);
        func_8005019C(&r, 0x40, 0, 4);
    }
}

void func_8013F57C(u8 *a)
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
        func_8005019C(&r, mode, 0, 3);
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
    func_8005019C(r, mode, 0, 3);
}
void func_8013F6E4(u8 *a)
{
    CrdRect r;

    func_8013F150(a);
    func_8013F40C(a);
    switch (a[0]) {
    case 0x65:
        func_8013F57C(a);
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

void func_8013F8B4(u8 *a) {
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
    if (g_ButtonsPressedThisFrame & 0x2000) {
        func_8001CBA8(a, 0);
        func_8001CBA8(a, 1);
        S16_AT(g_CurrentCooperativeWorker, 0x50) = 2;
    }
    if (g_ButtonsPressedThisFrame & 0x1000) {
        func_8001CBA8(a, 0);
        func_8001CBA8(a, 1);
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
void func_8013FA00(u8 *a)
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
        if ((g_ButtonsPressedThisFrame & 0x80) && (mask & 1) && a[0x44] != 1) {
            f_PlaySoundEffect(0x15, 0, 0);
            a[0x44] = 1;
        }
        if ((g_ButtonsPressedThisFrame & 0x20) && (mask & 2) && a[0x44] != 2) {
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
    if (g_ButtonsPressedThisFrame & 0x2000) {
        func_8001CBA8(a, 0);
        func_8001CBA8(a, 1);
        *(u16 *)(g_CurrentCooperativeWorker + 0x50) = 2;
    }
    p = g_ButtonsPressedThisFrame;
    if (p & 0x1000) {
        func_8001CBA8(a, 0);
        func_8001CBA8(a, 1);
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
void func_8013FCD4(u8 *a)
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
                func_8013F03C(a);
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
void func_8013FEEC(u8 *a)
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
    if (g_ButtonsPressedThisFrame & 0x80) {
        if (a[0x53] != 0) {
            f_PlaySoundEffect(0x15, 0, 0);
            a[0x53] = 0;
        }
    }
    if (g_ButtonsPressedThisFrame & 0x20) {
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
void func_801401AC(u8 *a)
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
void func_80140314(u8 *a)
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

void func_80140608(u8 *a)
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
    } else if (g_ButtonsPressedThisFrame & 0x6000) {
        f_PlaySoundEffect(0x11, 0, 0);
        a[1] = 0;
        a[0] = a[3];
    }
}

void func_80140730(u8 *a)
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
void func_80140834(void)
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
    func_8001CBA8(m, 0);
    func_8001CBA8(m, 1);
    *(s16 *)(g_CurrentCooperativeWorker + 0x50) = 1;
    MSG_80140834(0x30, D_800A2914);
}

void func_8014095C(void)
{
    u8 *a = (u8 *)&D_800BF498;
    s32 r;

    a[0x3E] = 0;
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
            func_8013E278(a);
            break;
        case 0x67:
            func_8013E3E0(a);
            break;
        case 0x69:
            func_8013E638(a);
            break;
        case 0x6B:
            func_8013EB88(a);
            break;
        }
    }
    func_8013E038(a);
    switch (a[0]) {
    case 0x64:
        func_8013F8B4(a);
        break;
    case 0x65:
        func_8013FA00(a);
        break;
    case 0x66:
        func_8013FCD4(a);
        break;
    case 0x67:
        if (a[0x3E] == 0) {
            break;
        }
        switch (a[0x3E]) {
        case 1:
            func_8013F03C(a);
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
        func_8013FEEC(a);
        break;
    case 0x6A:
        func_801401AC(a);
        break;
    case 0x6B:
        switch (a[1]) {
        case 0:
            if (a[0x50] != 0) {
                a[0x50]--;
            } else {
                func_80140314(a);
                a[1]++;
            }
            break;
        case 1:
            if (g_ButtonsPressedThisFrame & 0x4000) {
                func_8001CBA8(a, 0);
                func_8001CBA8(a, 1);
                S16_AT(g_CurrentCooperativeWorker_u8Ptr, 0x50) = 3;
            }
            break;
        }
        break;
    case 0x6C:
        func_80140608(a);
        break;
    case 0x6D:
        if (a[0x50] != 0) {
            a[0x50]--;
        } else if (a[0x41] != 0xFF) {
            a[1] = 0;
            a[0] = a[3];
        }
        break;
    case 0x6E:
        func_80140730(a);
        break;
    }
    func_8013F6E4(a);
}

void func_80140C00(u8 *p, u8 a1)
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

s32 func_80140C4C(u8 *a)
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
void f_UpdateWaterPigBagPickupActor(u8 *a)
{
    u8 *e;
    u8 *g;

    switch (a[4]) {
    case 0:
        if (f_InitializeSinglePartActorModel(a, 0xC, 0x41) != 0) {
            break;
        }
        *(s16 *)(a + 0x80) = 0x3C;
        *(s16 *)(a + 0x82) = 0x78;
        *(s16 *)(a + 0x84) = 0xA0;
        a[0] = 1;
        *(s16 *)(a + 0x86) = 0x88;
        a[0x29] = 0;
        *(s16 *)(a + 0x58) = 0;
        *(s16 *)(a + 0x56) = 0;
        *(s16 *)(a + 0x54) = 0;
        f_UpdateActorUnscaledModelTransforms(a);
        a[4]++;
        break;
    case 1:
        f_TestAndQueueActorForRender(a);
        f_UpdateActorUnscaledModelTransforms(a);
        break;
    case 2:
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        f_UpdateActorUnscaledModelTransforms(a);
        switch (a[5]) {
        case 1:
            if (a[6] == 0) {
                *(s16 *)(a + 0x84) = 0x5A;
                *(s16 *)(a + 0x86) = 0x50;
                a[6]++;
            }
            break;
        case 2:
        case 3:
            f_BeginScriptedInteractionAudio(1, 1);
            e = g_Tomba;
            g = (u8 *)&g_GameState;
            *(s16 *)(e + 0x2E) = 0x3F01;
            *(s16 *)(e + 0x36) = 0x1E3F;
            g[0x1D4] |= 2;
            f_AddItemWithMessage(0x1B, 1);
            f_DespawnGrabbedItem(a);
            f_StartEvent(0x30);
            a[4] = 3;
            break;
        }
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

// ASM by design: hand-written GTE routine (no stack frame, trapping add / addi / sub, `or rd, $zero, rs` moves: never emitted by gcc 2.8.1).
INCLUDE_ASM("asm/a08/nonmatchings/a08", func_80140FBC);

// ASM by design: hand-written GTE routine (no stack frame, trapping add / addi / sub, `or rd, $zero, rs` moves: never emitted by gcc 2.8.1).
INCLUDE_ASM("asm/a08/nonmatchings/a08", f_UpdateWaterTempleRaftNpcActor);
