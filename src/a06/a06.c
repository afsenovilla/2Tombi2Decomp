#include "common.h"
#include "game.h"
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

void func_8010A518(u8 *a, u8 *b) {
    s32 t, u;

    if (g_ScriptedInteractionMode != 0 || g_SceneState[5] != 0) {
        return;
    }
    if (M2C_FIELD(a, s16 *, 0x17E) & 0x8200) {
        if (f_TestActorCylinderOverlapWithRadius(a, b, 0x20) != 0) {
            if (!(a[0] & 4)) {
                t = (rcos(g_ContactAngle + 0x800) * (M2C_FIELD(a, s16 *, 0x80) + 0x20)) >> 12;
                u = rsin(g_ContactAngle + 0x800) * (M2C_FIELD(a, s16 *, 0x80) + 0x20);
                M2C_FIELD(a, s16 *, 0x2E) = M2C_FIELD(b, s16 *, 0x2E) + t;
                M2C_FIELD(a, s16 *, 0x36) = M2C_FIELD(b, s16 *, 0x36) - (u >> 12);
            }
            M2C_FIELD(a, s8 *, 0x5F) = f_TestWrappedAngleSide((s16)(*(u16 *)&g_ContactAngle + 0x800), M2C_FIELD(a, s16 *, 0x140), 1) + 2;
        }
    } else if (f_TestActorCylinderOverlap(a, b) != 0) {
        b[0x29] = 1;
        g_ScriptedInteractionMode = 2;
        g_SceneState[0x39] = 1;
    }
}

#define F16(p, o) M2C_FIELD(p, s16 *, o)
#define FU16(p, o) M2C_FIELD(p, u16 *, o)
extern s8 D_800BF80D;
extern u8 g_ActorLoopCount;
#define F16(p, o) M2C_FIELD(p, s16 *, o)
#define FU16(p, o) M2C_FIELD(p, u16 *, o)
extern u8 g_ActorLoopCount;
void func_8010A66C(u8 *a, u8 *b) {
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
        if ((u16)(FU16(a, 0x84) + (FU16(a, 0x32) - (FU16(b, 0x32) + (FU16(b, 0x86) - FU16(b, 0x84))) + 20)) <= F16(a, 0x86) + 40) {
            k = a[0x46] >> 1;
            if ((s32)k >= 0) {
                if ((s32)k < 2) {
                    s = (rcos(F16(q, 8) + 0x800) * (F16(a, 0x80) + 0x20)) >> 12;
                    c = rsin(F16(q, 8) + 0x800) * (F16(a, 0x80) + 0x20);
                    F16(a, 0x2E) = FU16(b, 0x2E) + s;
                    F16(a, 0x36) = FU16(b, 0x36) - (c >> 12);
                    F16(a, 0x32) = FU16(b, 0x32) + (FU16(b, 0x86) - FU16(b, 0x84));
                } else if ((s32)k < 4) {
                    F16(a, 0x32) = FU16(b, 0x32) + (FU16(b, 0x86) - FU16(b, 0x84));
                    F16(a, 0x2E) = FU16(b, 0x2E);
                    F16(a, 0x36) = FU16(b, 0x36);
                }
            }
            f_ApplyActiveColliderImpactResponse(a, b, 0, 0x100);
        } else {
            f_ApplyActiveColliderImpactResponse(a, b, 0, 0);
        }
        g_ActorLoopCount = 0;
    } else if (!(f_ApplyActiveColliderImpactResponse(a, b, 0, 0) & 0x80)) {
        g_ActorLoopCount = 0;
    }
}

extern u8 D_1F800253;
#define F16(p, o) M2C_FIELD(p, s16 *, o)
#define FU16(p, o) M2C_FIELD(p, u16 *, o)
s32 func_8010A838(u8 *a, u8 *b) {
    s16 dx, dz, dy, d;
    u16 h, r, bh, ah;
    s32 y;

    dx = F16(a, 0x2E) - F16(b, 0x2E);
    dz = F16(a, 0x36) - F16(b, 0x36);
    r = SquareRoot0(dx * dx + dz * dz);
    if (F16(a, 0x80) + F16(b, 0x80) < r) {
        return -1;
    }
    {
        dy = FU16(a, 0x32) - FU16(b, 0x32);
        bh = FU16(b, 0x84); ah = FU16(a, 0x84); h = bh + ah;
        if ((u16)(dy + h) > F16(a, 0x86) + F16(b, 0x86)) {
        fail:
            return -1;
        }
        if (dy < 0) {
            d = -h;
        } else {
            d = (F16(b, 0x86) - bh) + (F16(a, 0x86) - ah);
        }
        if (d <= 0) {
            if (a[0x145] & 1) {
                goto fail;
            }
            b[0x29] = 1;
            M2C_FIELD(a, s32 *, 0x30) = (F16(b, 0x32) + d) << 16;
            f_ApplyTombaSupportedContactState(a);
            return 2;
        }
        y = F16(b, 0x32) + d;
        D_1F800253 = 4;
        M2C_FIELD(a, s32 *, 0x30) = y << 16;
        if (a[0x145] == 1 && F16(a, 0x4A) < 0) {
            F16(a, 0x4A) = 0;
        }
        return 3;
    }
}

extern s32 D_1F800098;
s32 func_8010A9AC(u8 *a, u8 *b, u8 *c) {
    s16 dx, dz, dy, e, f;
    u16 h, bh, ah;
    u16 r;
    s32 ang, s, t, k, y;

    dx = FU16(a, 0x2E) - FU16(c, 0x2C);
    dz = FU16(a, 0x36) - FU16(c, 0x34);
    r = SquareRoot0(dx * dx + dz * dz);
    if (r > F16(a, 0x80) + F16(b, 0x80)) {
        return -1;
    }
    dy = FU16(a, 0x32) - FU16(c, 0x30);
    bh = FU16(b, 0x84); ah = FU16(a, 0x84); h = bh + ah;
    if ((u16)(dy + h) > F16(a, 0x86) + F16(b, 0x86)) {
    fail:
        return -1;
    }
    if (dy < 0) {
        dy = -dy;
        e = h;
        f = -h;
    } else {
        f = e = (FU16(b, 0x86) - bh) + (FU16(a, 0x86) - ah);
    }
    ang = ratan2(-dz, dx);
    s = F16(a, 0x80) + F16(b, 0x80) - (s16)r;
    k = e - dy;
    g_ContactAngle = ang;
    if (s < k) {
        if (!(a[0] & 4)) {
                        e = (rcos(ang) * (F16(a, 0x80) + F16(b, 0x80))) >> 12;
                        t = rsin(g_ContactAngle) * (F16(a, 0x80) + F16(b, 0x80));
                        F16(a, 0x2E) = FU16(c, 0x2C) + e;
            F16(a, 0x36) = FU16(c, 0x34) - (t >> 12);
        }
        a[0x5F] = f_TestWrappedAngleSide((s16)g_ContactAngle, F16(a, 0x140), 1) + 2;
        if (k >= 0x92) {
            a[0x60] = 1;
        }
        return 1;
    }
    if (f <= 0) {
        if (a[0x145] & 1) {
            goto fail;
        }
        b[0x29] = 1;
        M2C_FIELD(a, s32 *, 0x30) = (F16(c, 0x30) + f) << 16;
        f_ApplyTombaSupportedContactState(a);
        return 2;
    }
    if (D_1F800098 == 0) {
        y = F16(c, 0x30) + f;
        D_1F800253 = 4;
        M2C_FIELD(a, s32 *, 0x30) = y << 16;
        if (a[0x145] == 1 && F16(a, 0x4A) < 0) {
            F16(a, 0x4A) = 0;
        }
    }
    return 3;
}

extern u8 D_800BF840;
extern u16 g_ContactAngle_u16;
extern s16 D_1F80018C_s16;
extern s16 D_1F80018E_s16;
extern u16 D_1F80008C;
void func_8010AC90(u8 *a, u8 *b)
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
                D_1F80018E_s16 = 0x4101;
                D_1F80018C_s16 = *(u16 *)(a + 0x140) - 0x400;
                D_800BF840 = 0x42;
            } else {
                s32 m = *(u16 *)(a + 0x140) + 0x400;
                t = d - m * 16;
                if (abs(t) < 0x1000) {
                    D_1F80018C_s16 = m;
                    D_1F80018E_s16 = 0x4201;
                    D_800BF840 = 0x43;
                }
            }
        }
        if (*(s16 *)(a + 0x80) + *(s16 *)(b + 0x80) + 0x50 >= D_1F80008C) {
            b[0x2B] = 2;
            if (*(s16 *)(a + 0x80) + *(s16 *)(b + 0x80) >= D_1F80008C && !(a[0] & 4)) {
                s32 x = (rcos(ang) * (*(s16 *)(a + 0x80) + *(s16 *)(b + 0x80))) >> 12;
                s32 z = rsin(ang) * (*(s16 *)(a + 0x80) + *(s16 *)(b + 0x80));
                *(s16 *)(a + 0x2E) = *(s16 *)(b + 0x2E) + x;
                *(s16 *)(a + 0x36) = *(s16 *)(b + 0x36) - (z >> 12);
            }
        }
    }
}

#define H(p, o) (*(s16 *)((u8 *)(p) + (o)))
extern u8 g_SceneState_u8Array[];
extern u8 g_EventUseRockCrabsForBalance;
extern u8 g_GameplayPhase;
#define WARP(v) \
    g_ScriptedInteractionMode = 2; \
    g[7] = 2; \
    g[0x31] = 3; \
    H(g, 0x32) = v;
void func_8010AEAC(u8 *a) {
    u8 *g = g_SceneState_u8Array;
    u8 *st;
    s32 busy;
    u32 area;

    busy = a[0x17B];
    busy |= ((s8 *)g)[5];
    st = (u8 *)&g_GameState;
    busy |= g[0x31];
    area = st[1];
    if (area < 6) {
        if (a[0x2A] == 3) {
            if (busy == 0 && H(a, 0x2E) < 0x47D6 && H(a, 0x32) >= -0x595 && a[0x181] != 0) {
                WARP(0x606)
            }
        } else if (a[0x2A] == 6) {
            if (H(a, 0x2E) < 0x4394) {
                if (busy == 0) {
                    WARP(0x609)
                } else {
                    H(a, 0x2E) = 0x4394;
                }
            }
        }
    } else if (area < 9) {
        if (H(a, 0x2E) >= 0x476D) {
            if (busy == 0) {
                WARP(0x604)
            } else {
                H(a, 0x2E) = 0x476C;
            }
        } else if (H(a, 0x2E) < 0x3865) {
            if (busy == 0) {
                WARP(0x60A)
            } else {
                H(a, 0x2E) = 0x3865;
            }
        }
    } else if (area < 0x11) {
        if (a[0x2A] == 6) {
            if (H(a, 0x2E) >= 0x4237) {
                if (st[3] == 0 && busy == 0) {
                    WARP(0x605)
                }
                H(a, 0x2E) = 0x4236;
                H(a, 0x36) = 0x20CA;
                f_ResetTombaControlState(a);
            }
        } else if (a[0x2A] == 7) {
            if (H(a, 0x2E) >= 0x35C1 && H(a, 0x32) >= -0x595 && a[0x181] != 0 && busy == 0) {
                WARP(0x608)
            }
        }
    } else {
        if (a[0x2A] == 0x11) {
            if (a[0x146] == 4 && H(a, 0x36) >= 0x6031) {
                if (H(a, 0x32) < -0x1A2C) {
                    if (H(a, 0x32) >= -0x1C1F) {
                        a[0x146] = 0;
                    }
                }
                H(a, 0x36) = 0x6031;
            }
        }
        if (a[0x2A] == 0x13 && g_EventUseRockCrabsForBalance == 0xFF && H(a, 0x36) >= 0x7775 && H(a, 0x32) < -0x1D4C && busy == 0) {
            g_ScriptedInteractionMode = 2;
            g_GameplayPhase = 1;
            g_SceneState_u8Array[0x31] = 1;
            g_SceneState_u8Array[7] = 2;
            H(g_SceneState_u8Array, 0x32) = 0x700;
        }
    }
}

typedef struct { u16 x, y, z; } PoolPt;
#define H(p, o) (*(s16 *)((u8 *)(p) + (o)))
#define U(p, o) (*(u16 *)((u8 *)(p) + (o)))
extern PoolPt D_80142294[];
#define H(p, o) (*(s16 *)((u8 *)(p) + (o)))
#define U(p, o) (*(u16 *)((u8 *)(p) + (o)))
#define H(p, o) (*(s16 *)((u8 *)(p) + (o)))
#define U(p, o) (*(u16 *)((u8 *)(p) + (o)))
#define H(p, o) (*(s16 *)((u8 *)(p) + (o)))
#define H(p, o) (*(s16 *)((u8 *)(p) + (o)))
#define H(p, o) (*(s16 *)((u8 *)(p) + (o)))
#define H(p, o) (*(s16 *)((u8 *)(p) + (o)))
#define H(p, o) (*(s16 *)((u8 *)(p) + (o)))
void func_8010B1F8(u8 *a) {
    s32 i;
    PoolPt *p;
    s16 dx;
    s16 dz;

    if (a[0x2A] != 2) {
        return;
    }
    for (i = 0; i < 2; i++) {
        dx = U(a, 0x2E) - D_80142294[i].x;
        dz = U(a, 0x36) - D_80142294[i].z;
        if ((u16)SquareRoot0(dx * dx + dz * dz) <= H(a, 0x80) + 0x28 &&
            (u16)(U(a, 0x84) + (U(a, 0x32) - D_80142294[i].y + 0x50)) <= H(a, 0x86) + 0xA0) {
            if (H(a, 0x4A) < 0 && f_CanTombaTakeDamage(a) != 0) {
                a[0x2B] = ratan2(-dz, dx) >> 4;
                f_ApplyTombaEnvironmentalDamage(a, 1);
            }
            return;
        }
    }
}

#define UH(p, o) (*(u16 *)((u8 *)(p) + (o)))
extern u16 g_PurifiedAreas;
extern u8 g_TombaSupportTransitionClass;
extern u16 D_801422A0[];
void func_8010B334(u8 *a) {
    s8 *g;
    s32 k;
    s32 i;
    u16 w;

    if (a[0] == 6) {
        return;
    }
    g = g_SceneState;
    if (g[5] != 0) {
        return;
    }
    if (D_1F800253 == 2) {
        H(a, 0x6A) = -0x7700;
    }
    if (!(UH(a, 0x17E) & 0x200)) {
        func_8010B1F8(a);
    }
    k = UH(a, 0x6A) & 0xF00;
    if (!(UH(a, 0x6A) & 0x8000)) {
        return;
    }
    g[0x16] = 0;
    if (k == 0x100 || k == 0x200) {
        if (a[5] == 0x18) {
            return;
        }
        if (a[4] >= 2) {
            return;
        }
        if ((g_PurifiedAreas & 0x40) && (UH(a, 0x17E) & 0x100)) {
            if (a[0x181] != 0) {
                return;
            }
            if (a[0x146] == 4 && g_TombaSupportTransitionClass != 0) {
                return;
            }
            if (a[5] == 6) {
                H(a, 0x6A) = 0;
                a[5] = 0x32;
                a[0x149] = (a[0x149] & 1) | 2;
            } else {
                a[5] = 0x1D;
                a[6] = 0;
            }
            a[4] = 1;
            a[0x16A] = 0;
            a[7] = 0;
            if (a[0x144] == 1) {
                a[0x144] = 0;
            }
            return;
        }
        a[0] = 3;
        a[4] = 2;
        a[5] = 4;
        a[6] = 0;
        a[7] = 0;
    } else if (k == 0x700) {
        a[0] = 3;
        H(a, 0x6A) = 0;
        a[4] = 2;
        a[5] = 5;
        a[6] = 0;
        a[7] = 0;
    } else if (k == 0x900) {
        a[5] = 3;
        H(a, 0x6A) = 0;
        a[4] = 2;
        a[6] = 0;
        a[7] = 0;
        a[0] |= 4;
        i = H(a, 0x36) >= 0x3A98;
        H(a, 0x7A) = D_801422A0[i * 4];
        H(a, 0x7C) = D_801422A0[i * 4 + 1];
        H(a, 0x7E) = D_801422A0[i * 4 + 2];
        w = D_801422A0[i * 4 + 3];
        a[0x2A] = w >> 8;
        a[0x147] = w & 1;
    }
}

extern u8 g_InteriorTransitionGate;
void func_8010B59C(u8 *a) {
    u8 *g = g_SceneState_u8Array;
    u16 y;

    if (g[0xE] != 0 && a[0x16B] == 8) {
        y = *(u16 *)(g + 0xA);
        if (g[0xF] == 0xA && *(s16 *)(a + 0x36) >= 0x6218) {
            *(s16 *)(a + 0x36) = 0x6217;
        }
        if (!(a[0x145] & 1) && *(s16 *)(a + 0x32) >= (s16)y - *(s16 *)(a + 0x62)) {
            *(s16 *)(a + 0x32) = y - *(u16 *)(a + 0x62);
            f_ApplyTombaSupportedContactState(a);
            a[0x29] |= 0x80;
        }
    } else if (g_ScriptedInteractionMode == 0) {
        func_8010B334(a);
    }
    if (g_ScriptedInteractionMode == 0 && g_InteriorTransitionGate == 0) {
        func_8010AEAC(a);
    }
}

extern u8 g_Tomba[];
extern u8 *D_1F800080_u8Ptr;
extern u8 **g_ActorListAPrevious;
extern u8 g_ActorListAPreviousCount;
extern u8 **g_ActorListBPrevious;
extern u8 g_ActorListBPreviousCount;
u8 *func_8010B6B0(void) {
    u8 **pp;
    u8 *p;
    u8 *e = g_Tomba;
    pp = g_ActorListAPrevious;
    D_1F800080_u8Ptr = 0;
    for (g_ActorLoopCount = g_ActorListAPreviousCount; g_ActorLoopCount != 0;) {
        p = *pp++;
        g_ActorLoopCount--;
        if ((p[0] & 1) && p[0xC] == 9 && (p[2] == 0x17 || p[2] == 0x3D) &&
            f_TestActorCylinderOverlapWithRadius(e, p, *(s16 *)(p + 0x80) * 3) != 0) {
            D_1F800080_u8Ptr = p;
            g_ActorLoopCount = 0;
            p[0x2B] = 2;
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
            if ((p[0] & 1) && p[2] == 0x33 &&
                f_TestActorCylinderOverlapWithRadius(e, p, *(s16 *)(p + 0x80)) != 0) {
                D_1F800080_u8Ptr = p;
                g_ActorLoopCount = 0;
                p[0x2B] = 2;
            }
        }
    }
    return D_1F800080_u8Ptr;
}

#define H(p,o) (*(s16 *)((u8 *)(p) + (o)))
#define U(p,o) (*(u16 *)((u8 *)(p) + (o)))
void func_8010B860(u8 *a, u8 *b) {
    u16 f = U(a,0x17E);
    s32 r;
    s32 s;
    s32 c;
    s16 ang;
    if (f & 0x200) {
        return;
    }
    if (f & 0x8000) {
        if (f_TestActorCylinderOverlap(a, b) == 0) {
            return;
        }
        if ((a[0x5F] = f_TestWrappedAngleSide((s16)g_ContactAngle, H(a,0x140), 1) + 2) & 1) {
            ang = H(a,0x140);
        } else {
            ang = H(a,0x140) + 0x800;
        }
        s = (rcos(ang) * (H(a,0x80) + H(b,0x80))) >> 12;
        c = rsin(ang) * (H(a,0x80) + H(b,0x80));
        H(a,0x2E) = U(b,0x2E) + s;
        H(a,0x36) = U(b,0x36) - (c >> 12);
        return;
    }
    r = f_ClassifyTombaActorCylinderContact(a, b, 0);
    if (r < 0) {
        return;
    }
    if (b[0] != 1) {
        return;
    }
    if (a[0x144] == 1 && r < 2) {
        f_StartActorImpactOrTombaRebound(b, -0x7FFF, 3, 0x1E);
        return;
    }
    if (r & 1) {
        return;
    }
    if (!(a[0] & 4)) {
        s = (rcos(g_ContactAngle) * (H(a,0x80) + H(b,0x80))) >> 12;
        c = rsin(g_ContactAngle) * (H(a,0x80) + H(b,0x80));
        H(a,0x2E) = U(b,0x2E) + s;
        H(a,0x36) = U(b,0x36) - (c >> 12);
    }
    a[0x5F] = f_TestWrappedAngleSide((s16)g_ContactAngle, H(a,0x140), 1) + 2;
}

static inline s32 land_inl_4199(u8 *a, u8 *b, u8 *c, s16 f, s16 rr)
{


    b[0x29] = 1;
    if (b[0x5E] == 0) {
        if (b[3] == 2 && g_ScriptedInteractionMode == 0 && a[0x145] == 2 && a[4] < 2) {
            if (f_IsJumpButtonHeld() != 0) {
                a[0x145] = 0;
                a[0x148] = 0;
                F16(a, 0x50) = 0;
                a[5] = 0x17;
                a[6] = 0;
                a[7] = 0;

                goto done;
            }
            if (a[5] != 0x17 || F16(a, 0x4A) > 0x2C00) {
                a[0x145] = 0;
                a[0x148] = 0;
                F16(a, 0x50) = 0;
                a[5] = 0x17;
                a[6] = 0;
                a[7] = 0;

                goto done;
            }
        }
        f_ApplyTombaSupportedContactState(a);

        goto done;
    }
    f_ApplyTombaSupportedContactState(a);
    if (rr <= F16(a, 0x80) && a[0] == 1 && !(FU16(a, 0x17E) & 0x200)) {
        a[0x2B] = g_ContactAngle >> 4;
        f_TryApplyTombaActorDamage(a, b, 1, 1);

        goto done;
    }
    if (f_TestWrappedAngleSide((s16)g_ContactAngle, F16(a, 0x140), 1) != 0) {
        F16(a, 0x142) = 0x100;
    } else {
        F16(a, 0x142) = -0x100;
    }
    a[0x16A] = 10;

done:
    M2C_FIELD(a, s32 *, 0x30) = (F16(c, 0x30) + f) << 16;
    return 2;
}
s32 func_8010BA74(u8 *a, u8 *b, u8 *c) {
    s16 dx, dz, dy, e, f;
    u16 h, bh, ah;
    u16 r;
    s32 s, t, k, m, ret;

    dx = FU16(a, 0x2E) - FU16(c, 0x2C);
    dz = FU16(a, 0x36) - FU16(c, 0x34);
    r = SquareRoot0(dx * dx + dz * dz);
    if (r > F16(a, 0x80) + F16(b, 0x80)) {
        return -1;
    }
    dy = FU16(a, 0x32) - FU16(c, 0x30);
    bh = FU16(b, 0x84); ah = FU16(a, 0x84); h = bh + ah;
    if ((u16)(dy + h) > F16(a, 0x86) + F16(b, 0x86)) {
        return -1;
    }
    if (dy < 0) {
        dy = -dy;
        e = h;
        f = -h;
    } else {
        f = e = (FU16(b, 0x86) - bh) + (FU16(a, 0x86) - ah);
    }
    g_ContactAngle = ratan2(-dz, dx);
    if (f < 0 && e - dy < 0x28) {
        if (a[0x145] & 1) {
            return -1;
        }
        return land_inl_4199(a, b, c, f, r);
    }
    s = F16(a, 0x80) + F16(b, 0x80) - (s16)r;
    k = e - dy;
    if (s < k) {
        if (!(a[0] & 4)) {
            m = (rcos(g_ContactAngle) * (F16(a, 0x80) + F16(b, 0x80))) >> 12;
            t = rsin(g_ContactAngle) * (F16(a, 0x80) + F16(b, 0x80));
            F16(a, 0x2E) = FU16(c, 0x2C) + m;
            F16(a, 0x36) = FU16(c, 0x34) - (t >> 12);
        }
        if (k >= 0x92) {
            a[0x60] = 1;
        }
        a[0x5F] = f_TestWrappedAngleSide((s16)g_ContactAngle, F16(a, 0x140), 1) + 2;
        return 1;
    }
    if (f <= 0) {
        if (a[0x145] & 1) {
            return -1;
        }
        return land_inl_4199(a, b, c, f, r);
    }
    if (D_1F800098 != 0) {
        return 3;
    }
    {
        s32 y = F16(c, 0x30) + f;
        D_1F800253 = 4;
        M2C_FIELD(a, s32 *, 0x30) = y << 16;
    }
    if (a[0x145] == 1 && F16(a, 0x4A) < 0) {
        F16(a, 0x4A) = 0;
    }
    if (b[0x5E] == 0 && (s16)r <= F16(a, 0x80)) {
        a[0x2B] = g_ContactAngle >> 4;
        f_TryApplyTombaActorDamage(a, b, 1, 1);
    }
    return 3;
}

typedef struct { u8 pad[0xC0]; u8 *xC0[1]; } PC0;
#define PART_65b7(b) (((PC0 *)(b))->xC0[D_801422B0[(b)[3]]])
extern u8 D_801422B0[];
void func_8010C034(u8 *a, u8 *b)
{
    u8 *q = a + 0x60;
    s32 r;
    s32 t;
    s32 v;
    s32 t_f;

    r = f_ClassifyActiveColliderPartCylinderContact(a, b, PART_65b7(b));
    if (r < 0) {
        return;
    }
    if (a[0x5F] == 0x10) {
        switch (a[0x46] >> 1) {
        case 0:
        case 1:
            t = (rcos(H(q, 8) + 0x800) * H(b, 0x80)) >> 12;
            v = rsin(H(q, 8) + 0x800) * H(b, 0x80);
            H(a, 0x2E) = UH(PART_65b7(b), 0x2C) + t;
            H(a, 0x36) = UH(PART_65b7(b), 0x34) - (v >> 12);
            break;
        case 2:
            if (r == 3) {
                H(a, 0x32) = UH(a, 0x84) + (UH(PART_65b7(b), 0x30) + (UH(b, 0x86) - UH(b, 0x84)));
            } else {
                t_f = (rcos(H(q, 8) + 0x800) * H(b, 0x80)) >> 12;
                v = rsin(H(q, 8) + 0x800) * H(b, 0x80);
                H(a, 0x2E) = UH(PART_65b7(b), 0x2C) + t_f;
                H(a, 0x36) = UH(PART_65b7(b), 0x34) - (v >> 12);
            }
            break;
        case 3:
            H(a, 0x32) = UH(a, 0x84) + (UH(PART_65b7(b), 0x30) + (UH(b, 0x86) - UH(b, 0x84)));
            break;
        }
    }
    if (f_ApplyActiveColliderImpactResponse(a, b, PART_65b7(b), 0x200) & 0x80) {
        if (b[0x29] == 0) {
            b[0x29] = 1;
        }
    } else {
        b[0x2B] = 1;
    }
    g_ActorLoopCount = 0;
}

typedef struct { u8 pad[0xC0]; u8 *xC0[16]; } SC240;
#define HU(p,o) (*(u16 *)((u8 *)(p) + (o)))
extern s32 D_1F800088;
extern s32 D_1F80008C_s32;
extern u8 *D_1F800084;
void func_8010C240(u8 *a, u8 *b) {
    u8 *c;
    s16 dx;
    s16 dz;
    s32 r;

    if (b[0x5E] != 0) {
        return;
    }
    c = ((SC240 *)b)->xC0[D_801422B0[b[3]]];
    dx = HU(a,0x14C) - HU(c,0x2C);
    dz = HU(a,0x150) - HU(c,0x34);
    if ((SquareRoot0(dx * dx + dz * dz) & 0xFFFF) > H(b,0x80) + D_1F800088) {
        r = 0;
    } else if ((u16)(HU(a,0x68) + (HU(a,0x14E) - (HU(c,0x30) - (HU(b,0x86) - HU(b,0x84))))) > H(a,0x68) * 2 + 0x20) {
        r = 0;
    } else {
        { s32 v = ratan2(-dz, dx);
        r = 1;
        D_1F80008C_s32 = v; }
        { u16 p = HU(a,0x32); u16 q = HU(c,0x30);
        D_1F800084 = c;
        H(a,0x156) = p - q; }
    }
    if (r) {
        u16 t;
        H(a,0x156) = -0x8C;
        t = HU(b,0x80);
        a[0x164] = 2;
        D_1F800080_u8Ptr = b;
        g_ActorLoopCount = 0;
        H(a,0x152) = t;
    }
}

s32 func_8010C3B4(u8 *a, u8 *b, u8 *c) {
    s16 dx, dz, dy, e, f, v;
    u16 h, bh, ah;
    u16 r;
    s32 ang, s, t, m;

    dx = FU16(a, 0x2E) - FU16(c, 0x2C);
    dz = FU16(a, 0x36) - FU16(c, 0x34);
    r = SquareRoot0(dx * dx + dz * dz);
    if (r > F16(a, 0x80) + F16(b, 0x80)) {
        return 0;
    }
    dy = FU16(a, 0x32) - FU16(c, 0x30);
    ah = FU16(a, 0x84); bh = FU16(b, 0x84); h = ah + bh;
    if ((u16)(dy + h) > F16(a, 0x86) + F16(b, 0x86)) {
        return 0;
    }
    if (dy < 0) {
        dy = -dy;
        e = h;
        f = -h;
    } else {
        f = e = (FU16(b, 0x86) - bh) + (FU16(a, 0x86) - ah);
    }
    ang = ratan2(-dz, dx);
    s = F16(a, 0x80) + F16(b, 0x80) - (s16)r;
    g_ContactAngle = ang;
    if (s < e - dy || s < 3) {
        m = (rcos(ang) * (F16(a, 0x80) + F16(b, 0x80))) >> 12;
        t = rsin(g_ContactAngle) * (F16(a, 0x80) + F16(b, 0x80));
        F16(a, 0x2E) = FU16(c, 0x2C) + m;
        MEMBER_AT(s16, a, 0x36) = FU16(c, 0x34) - (t >> 12);
        a[0x60] = 1;
        a[0x5F] = f_TestWrappedAngleSide((s16)g_ContactAngle, F16(a, 0x140), 1) + 2;
        if (f_TestWrappedAngleSide(F16(a, 0x56), (s16)g_ContactAngle, 0) != 0) {
            if (b[0x5F] == 1) {
                if (a[4] == 1 && a[5] != 0x13) {
                    s32 d = g_ContactAngle;
                    a[5] = 0x13;
                    a[6] = 0;
                    a[7] = 0;
                    a[0x2B] = d >> 4;
                }
            } else if (a[0x165] != 0) {
                if (D_1F800098 != 1) {
                    goto ret1;
                }
                if (F16(a, 0x44) < 0) {
                    dx = -F16(a, 0x44);
                } else {
                    dx = F16(a, 0x44);
                }
                if (dx <= 0x1A00) {
                    goto ret1;
                }
                if (a[4] != 1) {
                    goto ret1;
                }
                if (a[5] != 0x13) {
                    s32 d2 = g_ContactAngle;
                    a[5] = 0x13;
                    a[6] = 0;
                    a[7] = 0;
                    a[0x2B] = d2 >> 4;
                    g_ContactAngle = (g_ContactAngle - 0x400) & 0xFFF;
                    if (g_ContactAngle < 0x800) {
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
    M2C_FIELD(a, s32 *, 0x30) = (M2C_FIELD(c, s32 *, 0x30) + f) << 16;
    F16(b, 0x44) = F16(a, 0x44);
    b[0x29] = 1;
    if (F16(b, 0x62) != 0 && !(a[0] & 4) && a[0x145] == 2 && a[4] < 2) {
        if (f_IsJumpButtonHeld() != 0) {
            a[0x145] = 0;
            b[0x5E] = 2;
            a[0x148] = 0;
            F16(a, 0x50) = 0;
            a[5] = 0x17;
            a[6] = 0;
            a[7] = 0;
            goto done;
        }
        if (a[5] != 0x17 || F16(a, 0x4A) > 0x2C00) {
            a[0x145] = 0;
            b[0x5E] = 1;
            a[0x148] = 0;
            F16(a, 0x50) = 0;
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

#define H_f12c(p, o) (*(s16 *)((u8 *)(p) + (o)))
#define PARTS(a) (((struct { u8 pad[0xC0]; u8 *parts[16]; } *)(a))->parts)
extern s16 D_1F800196;
s32 func_8010C7F8(u8 *a, u8 *b, u8 *c)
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
    dz = U(a, 0x2E) - U(c, 0x2C);
    side = 2;
    if (a[0x16B] & 1) {
        if (a[0x16B] == 3) {
            lim = (u32)(rcos(H_f12c(c, 0xA)) * 787) >> 12;
        } else {
            lim = (u32)(rcos(H_f12c(c, 0xA)) * 137) >> 10;
        }
        if (dz < 0) {
            lim = -lim;
            idx = 2;
        }
        t = (rcos(H_f12c(c, 8)) * lim) >> 12;
        if (dz >= 0) {
            if (t < dz) {
                dz = t;
                side = 1;
                U(a, 0x2E) = U(c, 0x2C) + t;
            }
        } else {
            if (dz < t) {
                dz = t;
                side = 0;
                U(a, 0x2E) = U(c, 0x2C) + t;
            }
        }
    }
    sx = -(rsin(H_f12c(c, 0xA)) * dz) >> 12;
    sy = (rsin(H_f12c(c, 8)) * dz) >> 12;
    U(a, 0x36) = U(c, 0x34) + sx;
    if (a[0x16B] == 3) {
        y = U(PARTS(b)[idx], 0x30) - U(a, 0x62) - U(b, 0x84);
    } else {
        y = U(c, 0x30) - sy - (U(a, 0x62) + 0x64);
    }
    if (H_f12c(a, 0x32) < y) {
        return;
    }
    if (a[0x145] & 1) {
        return 0;
    }
    if (a[0x16B] == 1) {
        D_800BF840 = 0x46;
    }
    H_f12c(a, 0x32) = y;
    f_ApplyTombaSupportedContactState(a);
    ang = U(c, 8);
    if ((ang & 0xFFF) > 0x800) {
        H_f12c(a, 0x142) = ang - 0x1000;
    } else {
        H_f12c(a, 0x142) = ang;
    }
    b[0x29] = 4;
    {
        s32 f = g_ScriptedInteractionMode;
        H_f12c(b, 0x44) = -dz;
        if (f != 0) {
            return;
        }
    }
    if (a[0x16B] != 1) {
        return;
    }
    if (a[0x78] != 0) {
        return;
    }
    if (a[0x46] == 0x14) {
        return;
    }
    if (side != a[0x147]) {
        return;
    }
    D_1F800196 = U(a, 0x140);
    a[0x61] = 0x41;
    a[4] = 1;
    a[5] = 0xE;
    a[6] = 0;
    a[7] = 0;
    a[0x146] = 0;
    a[0] |= 4;
}

extern u8 *D_1F800184_u8Ptr;
extern s16 D_1F800188;
extern s16 D_1F80018A;
static inline void land_inl(u8 *p, s32 y)
{
    M2C_FIELD(p, s32 *, 0x30) = y << 16;
    f_ApplyTombaSupportedContactState(p);
}
s32 func_8010CAE8(u8 *a, u8 *b, u8 *c) {
    s16 dx, dz, dy, e, f;
    u16 h, bh, ah;
    u16 r;
    s32 ang, s, t, k, m;

    dx = FU16(a, 0x2E) - FU16(c, 0x2C);
    dz = FU16(a, 0x36) - FU16(c, 0x34);
    r = SquareRoot0(dx * dx + dz * dz);
    if (r > F16(a, 0x80) + F16(b, 0x80)) {
        return 0;
    }
    dy = FU16(a, 0x32) - FU16(c, 0x30);
    ah = FU16(a, 0x84); bh = FU16(b, 0x84); h = ah + bh;
    if ((u16)(dy + h) > F16(a, 0x86) + F16(b, 0x86)) {
        return 0;
    }
    if (dy < 0) {
        dy = -dy;
        e = h;
        f = -h;
    } else {
        f = e = (FU16(b, 0x86) - bh) + (FU16(a, 0x86) - ah);
    }
    ang = ratan2(-dz, dx);
    s = F16(a, 0x80) + F16(b, 0x80) - (s16)r;
    k = e - dy;
    g_ContactAngle = ang;
    if (s < k || s < 3) {
        m = (rcos(ang) * (F16(a, 0x80) + F16(b, 0x80))) >> 12;
        t = rsin(g_ContactAngle) * (F16(a, 0x80) + F16(b, 0x80));
        F16(a, 0x2E) = FU16(c, 0x2C) + m;
        F16(a, 0x36) = FU16(c, 0x34) - (t >> 12);
        if (k >= 0x92) {
            a[0x60] = 1;
        }
        a[0x5F] = f_TestWrappedAngleSide((s16)g_ContactAngle, F16(a, 0x140), 1) + 2;
        if (b[0x5E] >= 2 && a[4] == 1 && a[5] != 0x13) {
            s32 d = g_ContactAngle;
            a[5] = 0x13;
            a[6] = 0;
            a[7] = 0;
            a[0x2B] = d >> 4;
        }
        return 1;
    }
    if (f <= 0) {
        if (a[0x145] & 1) {
            return 0;
        }
        land_inl(a, M2C_FIELD(c, s32 *, 0x30) + f);
        if ((s16)r < 0x51) {
            s16 v;
            D_1F80018E_s16 = 1;
            D_1F800184_u8Ptr = b;
            D_1F800188 = MEMBER_AT(u16, c, 0x2C);
            D_1F80018A = FU16(c, 0x34);
            D_1F800196 = D_1F80018C_s16 = (FU16(b, 0x56) + FU16(*(u8 **)(b + 0xC4), 0xA) + 0x400) & 0xFFF;
        }
        return 2;
    }
    if (D_1F800098 == 0) {
        s32 y = M2C_FIELD(c, s32 *, 0x30) + f;
        D_1F800253 = 4;
        M2C_FIELD(a, s32 *, 0x30) = y << 16;
        if (F16(a, 0x4A) < 0) {
            F16(a, 0x4A) = 0;
        }
    }
    return 3;
}

typedef struct { u8 pad[0x80]; s16 f80; } SA;
#define A80(p) (((SA *)(p))->f80)
#define F16_ea3e(p, o) (*(s16 *)((u8 *)(p) + (o)))
#define FU16_f30b(p, o) (*(u16 *)((u8 *)(p) + (o)))
s32 func_8010CE50(u8 *a, u8 *c, s16 rad, s32 flags)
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
    dx = FU16_f30b(a, 0x2E) - FU16_f30b(c, 0x2C);
    zz = cz + FU16_f30b(c, 0x34);
    dz = FU16_f30b(a, 0x36) - zz;
    cz = zz;
    r = SquareRoot0(dx * dx + dz * dz);
    if (r > A80(a) + rad) {
        return -1;
    }
    dy = FU16_f30b(a, 0x32) - FU16_f30b(c, 0x30);
    ah = FU16_f30b(a, 0x84); hh = h + ah;
    if ((u16)(dy + hh) > F16_ea3e(a, 0x86) + h * 2) {
        return -1;
    }
    if (dy < 0) {
        dy = -dy;
        e = hh;
        f = -hh;
    } else {
        f = e = h + (FU16_f30b(a, 0x86) - ah);
    }
    ang = ratan2(-dz, dx);
    s = A80(a) + rad - (s16)r;
    k = e - dy;
    g_ContactAngle = ang;
    if (s < k) {
        if (!(a[0] & 4)) {
            m = (rcos(ang) * (A80(a) + rad)) >> 12;
            t = rsin(g_ContactAngle) * (A80(a) + rad);
            F16_ea3e(a, 0x2E) = FU16_f30b(c, 0x2C) + m;
            F16_ea3e(a, 0x36) = cz - (t >> 12);
        }
        a[0x5F] = f_TestWrappedAngleSide((s16)g_ContactAngle, F16_ea3e(a, 0x140), 1) + 2;
        return 1;
    }
    if (f <= 0) {
        if (a[0x145] & 1) {
            return -1;
        }
        *(s32 *)(a + 0x30) = (F16_ea3e(c, 0x30) + f) << 16;
        f_ApplyTombaSupportedContactState(a);
        return 2;
    }
    if (D_1F800098 != 0) {
        return 3;
    }
    {
        s32 y = F16_ea3e(c, 0x30) + f;
        D_1F800253 = 4;
        *(s32 *)(a + 0x30) = y << 16;
    }
    if (a[0x145] == 1 && F16_ea3e(a, 0x4A) < 0) {
        F16_ea3e(a, 0x4A) = 0;
    }
    return 3;
}

extern s32 D_1F800184;
void func_8010D134(u8 *a, u8 *b)
{
    if (a[0] == 6) {
        return;
    }
    b[0x29] = 0;
    if (a[0x16B] != 0) {
        if (D_1F800184 == (s32)b) {
            func_8010C7F8(a, b, *(u8 **)(b + 0xC4));
            if (*(s16 *)(b + 0x72) != 0 && (func_8010CE50(a, *(u8 **)(b + 0xD0), 0x64, 0x28) == 2 || func_8010CE50(a, *(u8 **)(b + 0xD8), 0x64, -0x7F88) >= 0)) {
                a[0x2B] = g_ContactAngle >> 4;
                f_TryApplyTombaActorDamage(a, b, 1, 1);
            }
        }
    } else {
        switch (func_8010CAE8(a, b, *(u8 **)(b + 0xC8))) {
        case 2:
            b[0x29] = 1;
            if (D_1F80018E_s16 != 0) {
                D_1F80018E_s16 = 0x10;
            }
            break;
        case 0:
            if (func_8010CAE8(a, b, *(u8 **)(b + 0xCC)) == 2) {
                b[0x29] = 0x81;
                if (D_1F80018E_s16 != 0) {
                    D_1F80018E_s16 = 0x20;
                }
            }
            break;
        }
    }
}

s32 func_8010D288(u8 *a, u8 *b, u8 *c)
{
    s16 dx = *(u16 *)(a + 0x14C) - *(u16 *)(c + 0x2C);
    s16 dz = *(u16 *)(a + 0x150) - *(u16 *)(c + 0x34);
    u16 d = SquareRoot0(dx * dx + dz * dz);
    u16 cy;
    s16 t;
    u16 h;

    if (*(s16 *)(b + 0x80) + D_1F800088 < d) {
        return 0;
    }
    {
        s32 k = *(u16 *)(a + 0x14E);
        cy = *(u16 *)(c + 0x30);
        k = k - cy + 0x64;
        h = *(volatile u16 *)(a + 0x68);
        k = (u16)(h + k);
        if ((s16)h + 0xC8 < k) {
            return 0;
        }
    }
    t = *(u16 *)(a + 0x32) - cy;
    if ((u16)(t + 0x3C) >= 0x51) {
        if (t < 0) {
            *(s16 *)(a + 0x156) = -0x3C;
        } else {
            *(s16 *)(a + 0x156) = 0x14;
        }
    } else {
        *(s16 *)(a + 0x156) = t;
    }
    D_1F800084 = c;
    {
        u16 w = *(u16 *)(b + 0x80);
        g_ActorLoopCount = 0;
        *(s16 *)(a + 0x152) = w + 0x1E;
    }
    return 1;
}

typedef struct { u8 pad[0xC0]; u8 *parts[8]; } PO;
#define PT_ff7a(p, i) (((PO *)(p))->parts[i])
extern u8 g_SeesawMovementAxis;
/* func_8011146C, inlined */
static inline s32 inl_8011146C(u8 *a, u8 *b, u8 *c)
{
    s16 dx = UH(a, 0x2E) - UH(c, 0x2C);
    s16 dz = UH(a, 0x36) - UH(c, 0x34);
    s32 v;
    s32 t;

    if ((u16)SquareRoot0(dx * dx + dz * dz) > H(a, 0x80) + 0x244) {
        return 0;
    }
    t = (rsin(H(c, 8)) * dx) >> 12;
    if (H(a, 0x32) < (s16)(UH(c, 0x30) - t - (UH(a, 0x84) + 0x50))) {
        return 0;
    }
    if (H(b, 0x72) != 0) {
        return 1;
    }
    b[0x29] = 4;
    v = 0x800;
    if (a[0x5E] != 0) {
        v = 0x1200;
    }
    if (dz > 0) {
        H(b, 0x48) = -v;
    } else {
        H(b, 0x48) = v;
    }
    return 1;
}
/* func_8011159C, inlined */
static inline s32 inl_8011159C(u8 *a, u8 *p, s16 r, s32 f)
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
void func_8010D3BC(u8 *a, u8 *b)
{
    u8 *m = a + 0x60;
    s32 i;
    s32 r;
    s32 x, z;
    s32 k;

    if (g_SeesawMovementAxis != 0 && D_1F800184_u8Ptr == b) {
        if (inl_8011146C(a, b, PT_ff7a(b, 1))) {
            f_ApplyActiveColliderImpactResponse(a, b, 0, 0);
            g_ActorLoopCount = 0;
            return;
        }
        if (H(b, 0x72) != 0) {
            if (inl_8011159C(a, PT_ff7a(b, 4), 0x64, 0x28)) {
                f_ApplyActiveColliderImpactResponse(a, b, 0, 0);
                g_ActorLoopCount = 0;
                return;
            }
            if (inl_8011159C(a, PT_ff7a(b, 6), 0x64, 0x8078)) {
                f_ApplyActiveColliderImpactResponse(a, b, 0, 0);
                PT_ff7a(b, 6)[0x3E] = (a[0x46] & 1) + 2;
                g_ActorLoopCount = 0;
                return;
            }
        }
    }
    i = 2;
    r = f_ClassifyActiveColliderPartCylinderContact(a, b, PT_ff7a(b, 2));
    if (r < 0) {
        i = 3;
        r = f_ClassifyActiveColliderPartCylinderContact(a, b, PT_ff7a(b, 3));
        if (r < 0) {
            return;
        }
    }
    if (g_SeesawMovementAxis != 0) {
        f_ApplyActiveColliderImpactResponse(a, b, PT_ff7a(b, i), 0);
    } else {
        switch (a[0x46]) {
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
        if (a[0x5F] == 0x10) {
            k = a[0x46] >> 1;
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
            x = (rcos(*(s16 *)(m + 8) + 0x800) * (*(s16 *)(a + 0x80) + *(s16 *)(b + 0x80))) >> 12;
            z = (rsin(*(s16 *)(m + 8) + 0x800) * (*(s16 *)(a + 0x80) + *(s16 *)(b + 0x80))) >> 12;
            *(s16 *)(a + 0x2E) = *(u16 *)(PT_ff7a(b, i) + 0x2C) + x;
            *(s16 *)(a + 0x36) = *(u16 *)(PT_ff7a(b, i) + 0x34) - z;
            goto call;
        top:
            *(s16 *)(a + 0x2E) = *(u16 *)(PT_ff7a(b, i) + 0x2C);
            *(s16 *)(a + 0x36) = *(u16 *)(PT_ff7a(b, i) + 0x34);
            *(s16 *)(a + 0x32) = *(u16 *)(a + 0x84) + (*(u16 *)(PT_ff7a(b, i) + 0x30) + (*(u16 *)(b + 0x86) - *(u16 *)(b + 0x84)));
            goto call;
        } else {
            switch (r) {
            case 1:
                {
                    s32 raw = UH(a, 0x32) - UH(PT_ff7a(b, i), 0x30);
                    s16 d = raw;
                    s16 ad = raw;
                    if (d < 0) {
                        ad = -raw;
                    }
                    if (ad < (H(b, 0x84) >> 2)) {
                        b[0x47] = 5;
                    } else if (d < 0) {
                        b[0x47] = 7;
                    } else {
                        b[0x47] = 6;
                    }
                    b[0x46] = g_ContactAngle >> 4;
                }
                break;
            case 2:
                b[0x47] = 3;
                break;
            case 3:
                b[0x47] = 2;
                break;
            }
            if (a[0x5E] != 0) {
                b[0x47] |= 0x80;
            }
            b[0x2B] = i;
        }
    call:
        f_ApplyActiveColliderImpactResponse(a, b, PT_ff7a(b, i), 0x1200);
    }
    f_PlaySoundEffect(0x82, 0, 0);
    g_ActorLoopCount = 0;
}

#define H_f12c(p, o) (*(s16 *)((u8 *)(p) + (o)))
#define H_f12c(p, o) (*(s16 *)((u8 *)(p) + (o)))
extern s32 rsin();
extern s32 rcos();
extern void f_ApplyTombaSupportedContactState();
#define H_f12c(p, o) (*(s16 *)((u8 *)(p) + (o)))
s32 func_8010D9F0(u8 *a, u8 *b, u8 *c)
{
    s16 dx, dz, dy, oy, hh;
    u16 r;
    s16 k;
    s16 t;

    dx = U(a, 0x2E) - U(c, 0x2C);
    dz = U(a, 0x36) - U(c, 0x34);
    r = SquareRoot0(dx * dx + dz * dz);
    if (r > H_f12c(a, 0x80) + H_f12c(b, 0x80)) {
        return 0;
    }
    k = 0;
    if (a[5] != 0xF) {
        k = 0x24;
        if (H_f12c(a, 0x17E) >= 0) {
            k = 0x48;
        }
    }
    dy = U(a, 0x32) - U(c, 0x30);
    {
    u16 ah = U(a, 0x84);
    u16 bh = U(b, 0x84);
    hh = bh + (ah - k);
    if ((u16)(dy + hh) > H_f12c(a, 0x86) - k * 2 + H_f12c(b, 0x86)) {
        return 0;
    }
    if (dy < 0) {
        oy = -hh;
    } else {
        oy = (U(b, 0x86) - bh) + (U(a, 0x86) - ah) - k;
    }
    }
    dz = ratan2(-dz, dx);
    t = dz;
    if (H_f12c(a, 0x16E) == 0 || a[0x78] != 0 || (s16)r > H_f12c(b, 0x80) + H_f12c(a, 0x80) - 0x14) {
        if (f_TestWrappedAngleSide(t, H_f12c(b, 0x56), 0) != 0) {
            dx = (u32)(rcos(H_f12c(b, 0x56) + 0x800) * (H_f12c(a, 0x80) + H_f12c(b, 0x80))) >> 12;
            dz = (u32)(rsin(H_f12c(b, 0x56) + 0x800) * (H_f12c(a, 0x80) + H_f12c(b, 0x80))) >> 12;
        } else {
            dx = (u32)(rcos(H_f12c(b, 0x56)) * (H_f12c(a, 0x80) + H_f12c(b, 0x80))) >> 12;
            dz = (u32)(rsin(H_f12c(b, 0x56)) * (H_f12c(a, 0x80) + H_f12c(b, 0x80))) >> 12;
        }
        U(a, 0x2E) = U(c, 0x2C) + dx;
        U(a, 0x36) = U(c, 0x34) - dz;
        H_f12c(a, 0x44) = 0;
        return 1;
    }
    if (oy <= 0) {
        if (a[0x145] & 1) {
            return 0;
        }
        f_ApplyTombaSupportedContactState(a);
        if (a[0x78] == 0) {
            if (f_TestWrappedAngleSide(dz, H_f12c(b, 0x56), 0) != 0) {
                a[0x16A] = 3;
            } else {
                a[0x16A] = 2;
            }
            f_SelectTombaContactAnimation6AOr6C(a, 0, 0);
            if (a[5] != 0xF) {
                k = 0x37;
                if (H_f12c(a, 0x17E) >= 0) {
                    k = 0x6E;
                }
                U(a, 0x32) = U(c, 0x30) - (k + U(b, 0x84));
            } else {
                U(a, 0x32) = U(c, 0x30) + oy;
            }
        } else {
            U(a, 0x32) = U(c, 0x30) + oy - k;
        }
        return 2;
    }
    D_1F800253 = 4;
    U(a, 0x32) = U(c, 0x30) + oy;
    if (H_f12c(a, 0x4A) < 0) {
        H_f12c(a, 0x4A) = 0;
    }
    return 3;
}

void func_8010DD58(u8 *a, u8 *b)
{
    u8 *q = a + 0x60;
    s32 r;
    s32 t;
    s32 v;

    if (!f_TestActorCylinderOverlap(a, b)) {
        return;
    }
    r = f_ClassifyActorCylinderContact(a, b);
    if (r < 0) {
        return;
    }
    if (a[0x5F] == 0x10) {
        switch (a[0x46] >> 1) {
        case 0:
        case 1:
            t = (rcos(H(q, 8) + 0x800) * (H(a, 0x80) + H(b, 0x80))) >> 12;
            v = rsin(H(q, 8) + 0x800) * (H(a, 0x80) + H(b, 0x80));
            H(a, 0x2E) = UH(b, 0x2E) + t;
            H(a, 0x36) = UH(b, 0x36) - (v >> 12);
            break;
        case 2:
            if (r == 3) {
            H(a, 0x32) = UH(a, 0x84) + (UH(b, 0x32) + (UH(b, 0x86) - UH(b, 0x84)));
            } else {
            t = (rcos(H(q, 8) + 0x800) * (H(a, 0x80) + H(b, 0x80))) >> 12;
            v = rsin(H(q, 8) + 0x800) * (H(a, 0x80) + H(b, 0x80));
            H(a, 0x2E) = UH(b, 0x2E) + t;
            H(a, 0x36) = UH(b, 0x36) - (v >> 12);
            }
            break;
        case 3:
            H(a, 0x32) = UH(a, 0x84) + (UH(b, 0x32) + (UH(b, 0x86) - UH(b, 0x84)));
            break;
        }
    }
    if (b[2] == 0x3B && b[0x5E] == 0) {
        f_ApplyActiveColliderImpactResponse(a, b, 0, 0);
    } else {
        f_ApplyActiveColliderImpactResponse(a, b, 0, 0x100);
    }
    if (b[0x5E] == 1) {
        u16 w = UH(q, 8);
        b[4] = 2;
        b[5] = 0;
        b[6] = 0;
        b[0x2B] = w >> 4;
    }
    g_ActorLoopCount = 0;
}

s32 func_8010DF24(u8 *a, u8 *b, u8 *c) {
    s16 dx, dz, dy, e;
    u16 h, bh, ah;
    u16 r;
    s32 ang, s, t, k, t2;

    dx = FU16(a, 0x2E) - FU16(c, 0x2C);
    dz = FU16(a, 0x36) - FU16(c, 0x34);
    r = SquareRoot0(dx * dx + dz * dz);
    if (r > F16(a, 0x80) + F16(b, 0x80)) {
        return -1;
    }
    dy = FU16(a, 0x32) - FU16(c, 0x30);
    bh = FU16(b, 0x84); ah = FU16(a, 0x84); h = bh + ah;
    if ((u16)(dy + h) > F16(a, 0x86) + F16(b, 0x86)) {
        return -1;
    }
    if (dy < 0) {
        dy = -dy;
        e = h;
    } else {
        e = (FU16(b, 0x86) - bh) + (FU16(a, 0x86) - ah);
    }
    ang = ratan2(-dz, dx);
    s = F16(a, 0x80) + F16(b, 0x80) - (s16)r;
    k = e - dy;
    g_ContactAngle = ang;
    if (s < k) {
        if (!(a[0] & 4)) {
            e = (rcos(ang) * (F16(a, 0x80) + F16(b, 0x80))) >> 12;
            t = rsin(g_ContactAngle) * (F16(a, 0x80) + F16(b, 0x80));
            F16(a, 0x2E) = FU16(c, 0x2C) + e;
            F16(a, 0x36) = FU16(c, 0x34) - (t >> 12);
        }
        if (k >= 0x92) {
            a[0x60] = 1;
        }
        a[0x5F] = f_TestWrappedAngleSide((s16)g_ContactAngle, F16(a, 0x140), 1) + 2;
    } else if (!(a[0] & 4)) {
        e = (rcos(ang) * F16(a, 0x80)) >> 12;
        t2 = rsin(g_ContactAngle) * F16(a, 0x80);
        F16(a, 0x2E) = FU16(a, 0x2E) + e;
        F16(a, 0x36) = FU16(a, 0x36) - (t2 >> 12);
    }
    return 1;
}

void func_8010E1C4(u8 *a, u8 *b) {
    s32 r;
    s32 s;
    s32 c;
    s32 s2;
    s32 c2;
    if (b[0x5E] == 0) {
        if (U(a,0x17E) & 0x200) {
            return;
        }
        if (b[3] == 0) {
            if (f_TestActorCylinderOverlap(a, b) == 0) {
                return;
            }
            if (!(a[0] & 4)) {
                s = (rcos(H(a,0x140)) * (H(a,0x80) + H(b,0x80))) >> 12;
                c = rsin(H(a,0x140)) * (H(a,0x80) + H(b,0x80));
                H(a,0x2E) = U(b,0x2E) + s;
                H(a,0x36) = U(b,0x36) - (c >> 12);
            }
            a[0x2B] = U(a,0x140) >> 4;
            f_TryApplyTombaActorDamage(a, b, 1, 0);
        } else {
            if (f_TestActorCylinderOverlap(a, b) == 0) {
                return;
            }
            a[0x2B] = g_ContactAngle >> 4;
            f_TryApplyTombaActorDamage(a, b, 1, 0);
        }
    } else {
        r = f_ClassifyTombaActorCylinderContact(a, b, 1);
        if (r < 0) {
            return;
        }
        if (b[3] == 0) {
            if (f_ResolveTombaActorImpactResponse(a, b, r, 3) == 2 && !(a[0] & 4)) {
                s2 = (rcos(H(a,0x140)) * (H(a,0x80) + H(b,0x80))) >> 12;
                c2 = rsin(H(a,0x140)) * (H(a,0x80) + H(b,0x80));
                H(a,0x2E) = U(b,0x2E) + s2;
                H(a,0x36) = U(b,0x36) - (c2 >> 12);
            }
        } else {
            f_ResolveTombaActorImpactResponse(a, b, r, 2);
        }
    }
}

static inline s32 inl_cyl(u8 *a, u8 *c)
{
    s16 dx, dz;
    u16 d;
    s16 dy, hh;

    dx = *(u16 *)(a + 0x2E) - *(u16 *)(c + 0x2C);
    dz = *(u16 *)(a + 0x36) - *(u16 *)(c + 0x34);
    d = SquareRoot0(dx * dx + dz * dz);
    if (*(s16 *)(a + 0x80) + 0x64 < d) {
        return 0;
    }
    dy = *(u16 *)(a + 0x32) - *(u16 *)(c + 0x30);
    hh = *(u16 *)(a + 0x84) + 0x28;
    if ((u16)(dy + hh) > *(s16 *)(a + 0x86) + 0x50) {
        return 0;
    }
    g_ContactAngle = ratan2(-dz, dx);
    return 1;
}
void func_8010E3DC(u8 *a, u8 *b)
{
    s32 i;
    s32 rs_k;
    rs_k = 0xC0;

    if (f_TestActorCylinderOverlap(a, b)) {
        a[0x2B] = g_ContactAngle >> 4;
        f_TryApplyTombaActorDamage(a, b, 1, 0);
        return;
    }
    if (b[0x5E]) {
        for (i = 8; i < 0x10; i++) {
            if (i >= b[8]) {
                return;
            }
            rs_k = 0xC0;
            if (inl_cyl(a, *(u8 **)(b + rs_k + i * 4))) {
                    a[0x2B] = g_ContactAngle >> 4;
                    f_TryApplyTombaActorDamage(a, b, 1, 0);
                    return;
            }
        }
    }
}

typedef struct { u8 pad[0xC0]; u8 *parts[1]; } ActE548;
extern u8 g_WeaponCooldown;
static inline s32 hit_e548(u8 *a, u8 *c, s32 rad)
{
    s16 dx;
    s16 dz;

    dx = *(u16 *)(a + 0x2E) - *(u16 *)(c + 0x2C);
    dz = *(u16 *)(a + 0x36) - *(u16 *)(c + 0x34);
    if ((u16)SquareRoot0(dx * dx + dz * dz) > *(s16 *)(a + 0x80) + rad) {
        return 0;
    }
    if ((u16)((*(u16 *)(a + 0x32) - *(u16 *)(c + 0x30)) + (u16)(*(u16 *)(a + 0x84) + 0x28)) > *(s16 *)(a + 0x86) + 0x50) {
        return 0;
    }
    g_ContactAngle = ratan2(-dz, dx);
    return 1;
}
void func_8010E548(u8 *a, u8 *b)
{
    s32 i;

    if (f_TestActorCylinderOverlap(a, b) != 0) {
        f_ApplyActiveColliderImpactResponse(a, b, 0, 1);
        g_ActorLoopCount = 0;
        return;
    }
    if (b[0x5E] == 0) {
        return;
    }
    if (hit_e548(a, *(u8 **)(b + 0xFC), 0x78)) {
        if (f_ApplyActiveColliderBlockingResponse(a, b, 0, 0x81) & 0x80) {
            g_WeaponCooldown = 1;
            a[0x2B] = 2;
        }
        g_ActorLoopCount = 0;
    }
    for (i = 8; i < 0xF; i++) {
        if (i >= b[8]) {
            break;
        }
        if (hit_e548(a, ((ActE548 *)b)->parts[i], 0x64)) {
            if (f_ApplyActiveColliderImpactResponse(a, b, 0, 1) & 0x80) {
                g_Tomba[0x79] = 1;
                a[0x2B] = 2;
            }
            g_ActorLoopCount = 0;
            return;
        }
    }
}

s32 func_8010E7D4(u8 *a, u8 *b, u8 *c)
{
    s16 dx = *(u16 *)(a + 0x14C) - *(u16 *)(c + 0x2C);
    s16 dz = *(u16 *)(a + 0x150) - *(u16 *)(c + 0x34);
    u16 d = SquareRoot0(dx * dx + dz * dz);
    u16 cy;
    s16 t;
    u16 h;

    if (*(s16 *)(b + 0x80) + D_1F800088 < d) {
        return 0;
    }
    {
        s32 k = *(u16 *)(a + 0x14E);
        cy = *(u16 *)(c + 0x30);
        k = k - cy + 0x8C;
        h = *(volatile u16 *)(a + 0x68);
        k = (u16)(h + k);
        if ((s16)h + 0x118 < k) {
            return 0;
        }
    }
    t = *(u16 *)(a + 0x32) - cy;
    if ((u16)(t + 0x3C) >= 0x51) {
        if (t < 0) {
            *(s16 *)(a + 0x156) = -0x3C;
        } else {
            *(s16 *)(a + 0x156) = 0x14;
        }
    } else {
        *(s16 *)(a + 0x156) = t;
    }
    D_1F800084 = c;
    {
        u16 w = *(u16 *)(b + 0x80);
        g_ActorLoopCount = 0;
        *(s16 *)(a + 0x152) = w + 0x1E;
    }
    return 1;
}

s32 func_8010E908(u8 *a, u8 *b, u8 *c)
{
    s16 dx, dz, dy, oy, hh;
    u16 r;
    s16 tt;
    s16 k;

    s16 rad;
    s16 cx, cz, cy;
    s32 sx, sz;

    rad = (rsin(H_f12c(c, 0xC)) * 110) >> 12;
    sx = (rcos(H_f12c(b, 0x56)) * rad) >> 12;
    sz = (rsin(H_f12c(b, 0x56)) * rad) >> 12;
    cx = U(c, 0x2C) - sx;
    dx = U(a, 0x2E) - cx;
    cz = U(c, 0x34) + sz;
    dz = U(a, 0x36) - cz;
    r = SquareRoot0(dx * dx + dz * dz);
    if (r > H_f12c(a, 0x80) + H_f12c(b, 0x80)) {
        return 0;
    }
    k = 0;
    if (a[5] != 0xF) {
        k = 0x24;
        if (H_f12c(a, 0x17E) >= 0) {
            k = 0x48;
        }
    }
    {
    s32 t = U(c, 0x30) + ((rcos(H_f12c(c, 0xC)) * 110) >> 12);
    dy = U(a, 0x32) - t;
    {
    u16 ah = U(a, 0x84);
    u16 bh = U(b, 0x84);
    hh = bh + (ah - k);
    {
    u16 q = dy + hh;
    cy = t;
    if (q > H_f12c(a, 0x86) - k * 2 + H_f12c(b, 0x86)) {
        return 0;
    }
    }
    if (dy < 0) {
        oy = -hh;
    } else {
        oy = (U(b, 0x86) - bh) + (U(a, 0x86) - ah) - k;
    }
    }
    }
    dz = ratan2(-dz, dx);
    tt = dz;
    if (H_f12c(a, 0x16E) == 0 || a[0x78] != 0 || (s16)r > H_f12c(b, 0x80) + H_f12c(a, 0x80) - 0x14) {
        if (f_TestWrappedAngleSide(tt, H_f12c(b, 0x56), 0) != 0) {
            dx = (u32)(rcos(H_f12c(b, 0x56) + 0x800) * (H_f12c(a, 0x80) + H_f12c(b, 0x80))) >> 12;
            dz = (u32)(rsin(H_f12c(b, 0x56) + 0x800) * (H_f12c(a, 0x80) + H_f12c(b, 0x80))) >> 12;
        } else {
            dx = (u32)(rcos(H_f12c(b, 0x56)) * (H_f12c(a, 0x80) + H_f12c(b, 0x80))) >> 12;
            dz = (u32)(rsin(H_f12c(b, 0x56)) * (H_f12c(a, 0x80) + H_f12c(b, 0x80))) >> 12;
        }
        U(a, 0x2E) = cx + dx;
        U(a, 0x36) = cz - dz;
        H_f12c(a, 0x44) = 0;
        return 1;
    }
    if (oy <= 0) {
        if (a[0x145] & 1) {
            return 0;
        }
        f_ApplyTombaSupportedContactState(a);
        if (a[0x78] == 0) {
            if (f_TestWrappedAngleSide(dz, H_f12c(b, 0x56), 0) != 0) {
                a[0x16A] = 3;
            } else {
                a[0x16A] = 2;
            }
            f_SelectTombaContactAnimation6AOr6C(a, 0, 0);
            if (b[2] == 4) {
                b[0x46] = 0x1E;
            }
            if (a[5] != 0xF) {
                k = 0x37;
                if (H_f12c(a, 0x17E) >= 0) {
                    k = 0x6E;
                }
                do {
                    U(a, 0x32) = cy - (k + U(b, 0x84));
                } while (0);
            } else {
                U(a, 0x32) = cy + oy;
            }
        } else {
            U(a, 0x32) = cy + oy - k;
        }
        return 2;
    }
    U(a, 0x32) = cy + oy;
    D_1F800253 = 4;
    if (a[0x145] == 1 && H_f12c(a, 0x4A) < 0) {
        H_f12c(a, 0x4A) = 0;
    }
    return 3;
}

/* Tests Tomba's contact point against an actor part offset along the actor's rotation. It checks radial and
 * vertical bounds, records the contacted part, and applies the vertical correction used by the support
 * solver. */
s32 f_CheckTombaRotatedCircularContact(u8 *a, u8 *b, u8 *c) {
    s16 rad, ox, oz, dx, dz;
    u16 r, ah, ay;
    s32 h;

    rad = (rsin(F16(c, 0xC)) * 110) >> 12;
    ox = (rsin(F16(b, 0x56)) * rad) >> 12;
    oz = (rcos(F16(b, 0x56)) * rad) >> 12;
    dx = FU16(a, 0x14C) - (FU16(c, 0x2C) - oz);
    dz = FU16(a, 0x150) - (FU16(c, 0x34) + ox);
    r = SquareRoot0(dx * dx + dz * dz);
    if (F16(b, 0x80) + D_1F800088 < r) {
        return 0;
    }
    h = ((rcos(F16(c, 0xC)) * 110) >> 12) + FU16(c, 0x30);
    ay = FU16(a, 0x14E);
    ah = FU16(a, 0x68);
    if ((u16)(ay - h + (FU16(b, 0x84) + ah)) > F16(b, 0x86) + ((s16)ah << 1)) {
        return 0;
    }
    F16(a, 0x156) = 110;
    D_1F800084 = c;
    return 1;
}

/* Resolves contact between the active collider and one rotated actor part, including support state, side
 * classification, and collision response. Its control-flow shape and helper calls match the reviewed A00
 * implementation. */
void f_ResolveActiveColliderRotatedPartContact(u8 *a, u8 *b, u8 *c) {
    u8 *q = a + 0x60;
    s32 r;
    s32 s1;
    u16 x;
    u16 z;
    u16 y;
    s16 dx;
    s16 dz;
    s32 t;
    s32 u;

    r = (rsin(F16(c, 0xC)) * 0x6E) >> 12;
    s1 = (rsin(F16(b, 0x56)) * (s16)r) >> 12;
    x = FU16(c, 0x2C) - ((rcos(F16(b, 0x56)) * (s16)r) >> 12);
    dx = FU16(a, 0x2E) - x;
    z = FU16(c, 0x34) + s1;
    dz = FU16(a, 0x36) - z;
    if ((u16)SquareRoot0(dx * dx + dz * dz) > F16(a, 0x80) + F16(b, 0x80)) {
        return;
    }
    y = FU16(c, 0x30) + ((rcos(F16(c, 0xC)) * 0x6E) >> 12);
    if ((u16)((FU16(a, 0x32) - y) + (FU16(a, 0x84) + FU16(b, 0x84))) > F16(a, 0x86) + F16(b, 0x86)) {
        return;
    }
    if (a[0x5F] == 0x10) {
        switch (a[0x46] >> 1) {
        case 0:
        case 1:
            t = (rcos(F16(q, 8) + 0x800) * (F16(a, 0x80) + F16(b, 0x80))) >> 12;
            u = rsin(F16(q, 8) + 0x800) * (F16(a, 0x80) + F16(b, 0x80));
            F16(a, 0x2E) = x + t;
            F16(a, 0x32) = y;
            F16(a, 0x36) = z - (u >> 12);
            break;
        case 2:
        case 3:
            F16(a, 0x2E) = x;
            F16(a, 0x36) = z;
            F16(a, 0x32) = FU16(a, 0x84) + (y + (FU16(b, 0x86) - FU16(b, 0x84)));
            break;
        }
    } else {
        b[0x2B] = 1;
        b[0x5F] = FU16(a, 0x56) >> 4;
    }
    f_ApplyActiveColliderImpactResponse(a, b, c, 0x200);
    g_ActorLoopCount = 0;
}

#define H(p, o) (*(s16 *)((u8 *)(p) + (o)))
#define U(p, o) (*(u16 *)((u8 *)(p) + (o)))
extern u16 D_1F80018E;
extern u16 D_1F80018C;
void func_8010F0F0(u8 *a, u8 *b)
{
    s32 k;
    s32 g;
    s32 m;
    s32 c;
    s32 x, y;
    if (f_TestActorCylinderOverlapWithRadius(a, b, H(b, 0x80) * 4) == 0) {
        return;
    }
    k = g_ContactAngle_u16 + 0x800;
    b[0x2B] = 1;
    if (g_ScriptedInteractionMode == 0) {
        m = U(a, 0x140) - 0x400;
        g = ratan2(-(s16)(U(b, 0x36) - U(a, 0x36)), (s16)(U(b, 0x2E) - U(a, 0x2E))) << 4;
        if (abs((s16)(g - m * 16)) < 0x1000) {
            D_1F80018E = 0x4100;
            D_1F80018C = U(a, 0x140) - 0x400;
            D_800BF840 = 0x42;
        } else {
            c = U(a, 0x140) + 0x400;
            if (abs((s16)(g - c * 16)) < 0x1000) {
                D_1F80018C = c;
                D_1F80018E = 0x4200;
                D_800BF840 = 0x43;
            }
        }
    }
    if (H(a, 0x80) + H(b, 0x80) + 0x50 < D_1F80008C) {
        return;
    }
    b[0x2B] = 2;
    if (H(a, 0x80) + H(b, 0x80) < D_1F80008C) {
        return;
    }
    x = (rcos((s16)k) * (H(a, 0x80) + H(b, 0x80))) >> 12;
    y = (rsin((s16)k) * (H(a, 0x80) + H(b, 0x80))) >> 12;
    U(a, 0x2E) = U(b, 0x2E) + x;
    U(a, 0x36) = U(b, 0x36) - y;
}

typedef struct {
    u8 pad0[0xC0];
    s32 xC0[1];
} S11130C;
extern u8 **g_ActorListA;
extern u8 g_ActorListACount;
extern u8 **g_ActorListB;
extern u8 g_ActorListBCount;
void func_8010F2E8(u8 *a)
{
    u8 **l = g_ActorListB;
    u8 *p;

    g_ActorLoopCount = g_ActorListBCount;
    while (g_ActorLoopCount != 0) {
        p = *l;
        g_ActorLoopCount--;
        l++;
        if ((p[0] & 1) && p[2] == 0x3B && f_ResolveActorPartCylinderContactClass(a, p, ((S11130C *)p)->xC0[D_801422B0[p[3]]], 0) != 0) {
            g_ActorLoopCount = 0;
        }
    }
    l = g_ActorListA;
    g_ActorLoopCount = g_ActorListACount;
    while (g_ActorLoopCount != 0) {
        p = *l;
        g_ActorLoopCount--;
        l++;
        if ((p[0] & 1) && p[2] == 8 && f_SnapActorOntoCylinderTop(a, p) == 2) {
            g_ActorLoopCount = 0;
        }
    }
}

s32 func_8010F450(u8 *a, u8 *b, u8 *c) {
    s32 side;
    s16 dz;
    s16 lim;
    s16 t;
    s16 sx;
    s16 y;
    s32 sy;

    dz = U(a, 0x2E) - U(c, 0x2C);
    side = 2;
    if (a[0xBF] == 0) {
        lim = (u32)(rcos(H(c, 0xA)) * 145) >> 10;
    } else {
        lim = (u32)(rcos(H(c, 0xA)) * 25) >> 7;
    }
    if (dz < 0) {
        lim = -lim;
    }
    t = (rcos(H(c, 8)) * lim) >> 12;
    if (dz >= 0) {
        if (t < dz) {
            dz = t;
            side = 1;
            U(a, 0x2E) = U(c, 0x2C) + t;
        }
    } else {
        if (dz < t) {
            dz = t;
            side = 0;
            U(a, 0x2E) = U(c, 0x2C) + t;
        }
    }
    sx = -(rsin(H(c, 0xA)) * dz) >> 12;
    sy = (rsin(H(c, 8)) * dz) >> 12;
    U(a, 0x36) = U(c, 0x34) + sx;
    y = U(c, 0x30) - sy - (s16)(U(a, 0x86) - U(a, 0x84) + 0x64);
    if (H(a, 0x32) < y) {
        return 0;
    }
    H(a, 0x32) = y;
    a[0x29] = 1;
    a[0x5F] = side;
    return 1;
}

extern u8 g_ActorLoopCount2;
void func_8010F608(void)
{
    u8 **l = g_ActorListA;
    u8 **m;
    u8 *a;
    u8 *b;
    s32 i;

    g_ActorLoopCount2 = g_ActorListACount;
    if (*(s16 *)&g_ActorListBCount == 0) {
        return;
    }
    while (g_ActorLoopCount2 != 0) {
        a = *l;
        g_ActorLoopCount2--;
        l++;
        if (a[2] == 0x48 || a[0] == 2 || (a[0] & 8)) {
            continue;
        }
        m = g_ActorListB;
        g_ActorLoopCount = g_ActorListBCount;
        while (g_ActorLoopCount != 0) {
            b = *m;
            g_ActorLoopCount--;
            m++;
            if (b[0] & 1) {
                switch (b[2]) {
                case 0:
                    if (f_ResolveActorPartCylinderContactClass(a, b, *(u8 **)(b + 0xC8), 0) != 0 || f_ResolveActorPartCylinderContactClass(a, b, *(u8 **)(b + 0xCC), 0) != 0) {
                        g_ActorLoopCount = 0;
                    }
                    break;
                case 2:
                case 17:
                    f_ResolveActorPartCylinderContactClass(a, b, *(u8 **)(b + 0xC0), 0);
                    break;
                case 12:
                case 31:
                case 67:
                    if (a[2] != 8 && func_8002421C(a, b) == 2) {
                        a[0x29] = 1;
                    }
                    break;
                case 59:
                    f_ResolveActorPartCylinderContactClass(a, b, ((S11130C *)b)->xC0[D_801422B0[b[3]]], 0);
                    break;
                case 11:
                    for (i = 0; i < b[8] - 1; i++) {
                        if (f_PushActorOutsidePartCylinder(a, b, ((void **)(b + 0xC0))[i]) != 0) {
                            break;
                        }
                    }
                    break;
                }
            }
        }
    }
}

void func_8010F870(void)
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
void func_8010F91C(u8 *a)
{
    u8 **l = g_ActorListA;
    u8 *b;

    g_ActorLoopCount = g_ActorListACount;
    while (g_ActorLoopCount != 0) {
        b = *l;
        g_ActorLoopCount--;
        l++;
        if (!(b[0] & 1)) {
            continue;
        }
        if (b[0xC] == 9) {
            if (!(H(a, 0x17E) & 0x8200)) {
                func_8010F0F0(a, b);
            }
            continue;
        }
        switch (b[2]) {
        case 0xB:
            func_8010AC90(a, b);
            break;
        case 8:
            f_ResolveTombaType8ActorContact(a, b);
            break;
        case 0x3B:
            {
                u16 f = U(a, 0x17E);
                s32 r;
                if (f & 0x200) {
                    break;
                }
                if (f & 0x8000) {
                    func_8001F054(a, b);
                    break;
                }
                r = f_ClassifyTombaActorCylinderContact(a, b, 1);
                if (r < 0) {
                    break;
                }
                if (a[0x144] == 1 && r < 2) {
                    f_StartActorImpactOrTombaRebound(b, 8, 0x10, 0x20);
                    break;
                }
                if (!(a[0] & 4)) {
                    s32 t = (rcos(g_ContactAngle) * (H(a, 0x80) + H(b, 0x80))) >> 12;
                    s32 u = rsin(g_ContactAngle) * (H(a, 0x80) + H(b, 0x80));
                    H(a, 0x2E) = U(b, 0x2E) + t;
                    H(a, 0x36) = U(b, 0x36) - (u >> 12);
                }
            }
            break;
        case 0x3C:
            f_ResolveTombaConfiguredActorContact(a, b, 2);
            break;
        case 0x3F:
            if (a[0] == 6) {
                break;
            }
            if (!(U(a, 0x17E) & 0x200)) {
                if (b[0x5E] == 0) {
                    if (f_TestActorCylinderOverlap(a, b) != 0 && a[4] == 1 && a[5] != 0x13) {
                        s32 v = g_ContactAngle;
                        a[5] = 0x13;
                        a[6] = 0;
                        a[7] = 0;
                        a[0x2B] = v >> 4;
                    }
                } else {
                    f_ResolveTombaConfiguredActorContact(a, b, 2);
                }
            }
            break;
        case 0x45:
            {
            s32 r = f_ClassifyTombaActorCylinderContact(a, b, 1);
            if (r >= 0) {
                if (a[0x144] == 1 && r < 2) {
                    f_StartActorImpactOrTombaRebound(b, 1, 3, 0x1C);
                    break;
                }
                a[0x2B] = g_ContactAngle >> 4;
                f_TryApplyTombaActorDamage(a, b, 1, 0);
            }
            }
            break;
        case 0x40:
            func_8010E1C4(a, b);
            break;
        case 0x44:
            func_8010E3DC(a, b);
            break;
        case 0x46:
            if (GS91C()[0x5E5] != 0) {
                break;
            }
            if (U(a, 0x17E) & 0x200) {
                break;
            }
            if (f_TestActorCylinderOverlap(a, b) == 0) {
                break;
            }
            f_ApplyTombaStatusCommand(a, 1);
            if (GS91C()[0x266] != 0) {
                break;
            }
            a[0x2B] = g_ContactAngle >> 4;
            f_TryApplyTombaActorDamage(a, b, 1, 1);
            break;
        case 0x41:
            {
                s32 r = f_ClassifyTombaActorCylinderContact(a, b, 1);
                if (r >= 0) {
                    f_ResolveTombaActorImpactResponse(a, b, r, 1);
                }
            }
            break;
        case 0x48:
            if (!(U(a, 0x17E) & 0x200) && a[0x78] == 0 && a[0x144] < 2 && !(a[0] & 6) && g_ScriptedInteractionMode == 0
                && f_TestActorCylinderOverlap(a, b) != 0) {
                if (H(a, 0x16E) < 2) {
                    a[0x2B] = g_ContactAngle >> 4;
                    f_TryApplyTombaActorDamage(a, b, 1, 1);
                } else {
                    b[0x29] = 1;
                    b[0] = 2;
                    a[0] = 6;
                    a[5] = 0x18;
                    a[6] = 0;
                    a[7] = 0;
                }
                g_ActorLoopCount = 0;
            }
            break;
        case 0x3E:
            {
            s32 r;
            if (U(a, 0x17E) & 0x200) {
                break;
            }
            if (U(a, 0x17E) & 0x8000) {
                func_8001F054(a, b);
                break;
            }
            r = f_ClassifyTombaActorCylinderContact(a, b, 1);
            if (r < 0) {
                break;
            }
            if (b[0] & 8) {
                b[0x2B] = 1;
                b[0] = 4;
                break;
            }
            if (a[0x144] == 1 && r < 2) {
                f_StartActorImpactOrTombaRebound(b, 7, 0x10, 0x20);
                a[0x14A] = 2;
                f_BeginScriptedInteractionAudio(1, 3);
            }
            }
            break;
        case 1:
            func_8010B860(a, b);
            break;
        case 0x47:
        case 0x50:
        case 0x56:
            f_ResolveTombaConfiguredActorContact(a, b, 0);
            break;
        }
    }
}

/* func_801112BC, inlined */
static inline void inl_801112BC(u8 *a0, S11130C *a1)
{
    if (a0[0] != 6) {
        func_8010BA74(a0, (u8 *)a1, (u8 *)a1->xC0[D_801422B0[((u8 *)a1)[3]]]);
    }
}
void func_8010FECC(u8 *a)
{
    u8 **l = g_ActorListB;
    u8 *b;
    s32 i;

    g_ActorLoopCount = g_ActorListBCount;
    while (g_ActorLoopCount != 0) {
        b = *l;
        g_ActorLoopCount--;
        l++;
        if (b[0] & 1) {
            switch (b[2]) {
            case 0:
                func_8010D134(a, b);
                break;
            case 3:
                if (a[0] != 6 && a[0x78] != 7) {
                    func_8010C3B4(a, b, *(u8 **)(b + 0xC0));
                }
                break;
            case 14:
            case 15:
                f_ArmTombaFacingInteraction44(a, b);
                break;
            case 12:
                f_ResolveTombaPlaneTransitionActorContact(a, b);
                break;
            case 24:
                f_TestAndMarkTombaActorCylinderOverlap(a, b);
                break;
            case 31:
                func_80023764(a, b);
                break;
            case 17:
                func_8010D9F0(a, b, *(u8 **)(b + 0xC0));
                break;
            case 32:
                if (func_8001EC3C(a, b) == 1 && b[0x5E] != 0 && (a[0x5F] & 1) == a[0x147] && a[0x46] == 0xC6) {
                    b[0x5F] = a[0x5F];
                    a[0x5F] |= 8;
                }
                break;
            case 60:
                func_8010DF24(a, b, *(u8 **)(b + 0xC0));
                break;
            case 2:
                func_8010E908(a, b, *(u8 **)(b + 0xC0));
                break;
            case 59:
                inl_801112BC(a, (S11130C *)b);
                break;
            case 101:
                func_8010A518(a, b);
                break;
            case 58:
                func_8010A838(a, b);
                break;
            case 18:
            case 26:
            case 67:
                f_ResolveTombaType12ActorContact(a, b);
                break;
            case 66:
                if (f_ResolveTombaRadialContactAndSide(a, b) != 0) {
                    a[0x2B] = g_ContactAngle >> 4;
                    f_TryApplyTombaActorDamage(a, b, 1, 1);
                }
                break;
            case 11:
                for (i = 0; i < b[8] - 1; i++) {
                    if (f_ResolveActorAgainstPartCylinderContact(a, b, ((void **)(b + 0xC0))[i]) != 0) {
                        break;
                    }
                }
                break;
            case 51:
            case 75:
                f_ArmTombaFacingInteraction45(a, b);
                break;
            case 103:
                {
                    s16 dx = *(u16 *)(a + 0x2E) - *(u16 *)(b + 0x2E);
                    s16 dz = *(u16 *)(a + 0x36) - *(u16 *)(b + 0x36);
                    s32 d = SquareRoot0(dx * dx + dz * dz);

                    if ((u16)d > *(s16 *)(a + 0x80) + 0xC8) {
                        break;
                    }
                    if ((u16)(*(u16 *)(a + 0x84) + (*(u16 *)(a + 0x32) - *(u16 *)(b + 0x32) + 0x140)) > *(s16 *)(a + 0x86) + 0x140) {
                        break;
                    }
                    b[0x29] = 1;
                    f_ResolveTombaRadialContactAndSide(a, b);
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
void func_801102A4(void)
{
    u8 *a;
    u8 **p;
    u8 *b;

    if (g_ActorListACount_s16 == 0) {
        return;
    }
    for (a = g_ActiveWorldActors; a != NULL; a = *(u8 **)(a + 0x24)) {
        if ((a[0] & 1) && a[0x2B] == 0) {
            p = g_ActorListA;
            g_ActorLoopCount = *(u8 *)&g_ActorListACount_s16;
            while (g_ActorLoopCount != 0) {
                b = *p;
                g_ActorLoopCount--;
                p++;
                if (b[0] & 1) {
                    switch (b[2]) {
                    case 8:
                        f_ResolveActiveColliderConfiguredActorContact(a, b, 0x100);
                        break;
                    case 0x3B:
                    case 0x3C:
                        func_8010DD58(a, b);
                        break;
                    case 0x3F:
                        f_ResolveActiveColliderActorContact(a, b, 0);
                        break;
                    case 0x45:
                        if (f_TestActorCylinderOverlap(a, b) != 0) {
                            if (f_ApplyActiveColliderBlockingResponse(a, b, 0, 1) & 0x80) {
                                a[0x2B] = 2;
                            }
                            g_ActorLoopCount = 0;
                        }
                        break;
                    case 0x41:
                        if (f_TestActorCylinderOverlap(a, b) != 0) {
                            if (f_ApplyActiveColliderBlockingResponse(a, b, 0, 0x801) & 0x80) {
                                a[0x2B] = 2;
                            }
                            g_ActorLoopCount = 0;
                        }
                        break;
                    case 0x40:
                        if (b[0x5E] == 0) {
                            s32 k = D_80142288[a[2]];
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
                            if (a[0x5E] != 0) {
                                k |= 8;
                            }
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
                        func_8010E548(a, b);
                        break;
                    case 0x46:
                        if (f_TestActorCylinderOverlap(a, b) != 0) {
                            if (f_ApplyActiveColliderBlockingResponse(a, b, 0, 2) & 0x80) {
                                a[0x2B] = 2;
                            }
                            g_ActorLoopCount = 0;
                        }
                        break;
                    case 0x48:
                        if (f_TestActorCylinderOverlap(a, b) != 0) {
                            if (f_ApplyActiveColliderBlockingResponse(a, b, 0, 1) & 0x80) {
                                a[0x2B] = 2;
                            }
                            b[0] = 2;
                            g_ActorLoopCount = 0;
                        }
                        break;
                    case 0x3E:
                        if (f_ResolveActiveColliderActorContact(a, b, 0) && g_EventPotatoBugEatsLeaves != 0xFF) {
                            b[0] = 4;
                        }
                        break;
                    case 0x50:
                        func_80021DF4(a, b);
                        break;
                    }
                }
            }
        }
    }
}

#define W_d1fb(p, o) (*(s32 *)((u8 *)(p) + (o)))
extern s16 g_ActorListBCount_s16;
static inline u8 *TombaBase(void)
{
    return g_Tomba;
}
void func_8011065C(void)
{
    u8 *a;
    u8 **l;
    u8 *b;
    s32 i;
    s32 t;

    if (g_ActorListBCount_s16 == 0) {
        return;
    }
    for (a = g_ActiveWorldActors; a != 0; a = *(u8 **)(a + 0x24)) {
        if ((a[0] & 1) && a[0x2B] == 0) {
            l = g_ActorListB;
            g_ActorLoopCount = *(u8 *)&g_ActorListBCount_s16;
            while (g_ActorLoopCount != 0) {
                b = *l;
                g_ActorLoopCount--;
                l++;
                if (b[0] & 1) {
                    switch (b[2]) {
                    case 0:
                        if (a[2] == 0 || b != *(u8 **)(TombaBase() + 0x158)) {
                            func_8010D3BC(a, b);
                        }
                        break;
                    case 3:
                        if (f_TestActorAgainstPartCylinderBounds(a, b, PT_ff7a(b, 0)) != 0) {
                            f_ApplyActiveColliderImpactResponse(a, b, PT_ff7a(b, 0), 0x400);
                            t = g_ContactAngle;
                            b[0x2B] = 1;
                            b[0x46] = t >> 4;
                            if (a[0x5E] != 0) {
                                b[0x2B] = 0x81;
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
                        f_ResolveActiveColliderConfiguredPartContact(a, b, PT_ff7a(b, 0), 0x200);
                        break;
                    case 2:
                        f_ResolveActiveColliderRotatedPartContact(a, b, PT_ff7a(b, 0));
                        break;
                    case 0x1A:
                        if (f_TestActorCylinderOverlap(a, b) != 0) {
                            if (f_ApplyActiveColliderBlockingResponse(a, b, 0, 0x81) & 0x80) {
                                a[0x2B] = 2;
                                b[0] = 2;
                            }
                            b[0x2B] = 1;
                            g_ActorLoopCount = 0;
                        }
                        break;
                    case 0x3C:
                        if (a[2] == 0 || b != *(u8 **)(TombaBase() + 0x158)) {
                            f_ResolveActiveColliderActorContact(a, b, 0x100);
                        }
                        break;
                    case 0x3B:
                        func_8010C034(a, b);
                        break;
                    case 0x65:
                        func_8010A66C(a, b);
                        break;
                    case 0xB:
                        for (i = 0; i < b[8] - 1; i++) {
                            if (f_TestActorAgainstPartCylinderOverlap(a, b, PT_ff7a(b, i)) != 0) {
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
                    hit:
                        f_ApplyActiveColliderImpactResponse(a, b, PT_ff7a(b, i), 0);
                        g_ActorLoopCount = 0;
                        break;
                    case 0x20:
                        if (f_TestActorCylinderOverlap(a, b) != 0) {
                            if (f_ApplyActiveColliderBlockingResponse(a, b, 0, 0x80) & 0x80) {
                                a[0x2B] = 2;
                                b[0] = 2;
                                b[4] = 2;
                                b[5] = 6;
                                b[6] = 0;
                            }
                            b[0x2B] = 1;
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
/* func_801121D0, inlined */
static inline void func_801121D0_inl(void)
{
    u8 **list = g_ActorListC;
    u8 *a;

    for (g_ActorLoopCount2 = g_ActorListCCount; g_ActorLoopCount2 != 0;) {
        a = *list++;
        g_ActorLoopCount2--;
        if (!(a[0] & 2)) {
            switch (a[2]) {
            case 1:
                if (a[3] != 1) {
                    break;
                }
            case 0:
            case 4:
                func_8010F2E8(a);
                break;
            }
        }
    }
}
void func_801109F8(void)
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
        do {
            f_ResolveTombaClass5ActorContacts(p);
        } while (0);
        func_8010F91C(p);
        if (p[0] == 6) {
            break;
        }
    case 2:
        if (*(u32 *)(p + 0x158) < 2) {
            func_8010FECC(p);
        }
        break;
    }
    f_ResolveFlag40ActorClass5Contacts();
    func_801102A4();
    func_8011065C();
    func_801121D0_inl();
    func_8010F608();
    func_8010F870();
    func_8010B59C(p);
}

#define W_d1fb(p, o) (*(s32 *)((u8 *)(p) + (o)))
u8 *func_80110B7C(u8 *a)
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
            if (func_8010D288(a, p, W_d1fb(p, 0xC8)) != 0) {
                D_1F800080_u8Ptr = p;
                a[0x15C] = 0;
                a[0x164] = 1;
                p[0x29] = 1;
            } else if (func_8010D288(a, p, W_d1fb(p, 0xCC)) != 0) {
                D_1F800080_u8Ptr = p;
                a[0x15C] = 1;
                a[0x164] = 1;
                p[0x29] = 0x81;
            }
            break;
        case 11:
            for (i = 0; i < p[8] - 1; i++) {
                if (f_TestTombaSupportPointAgainstPartBounds(a, p, ((s32 *)(p + 0xC0))[i]) != 0) {
                    goto found5;
                }
            }
            break;
        case 17:
            if (f_TestTombaSupportPointAgainstPartBounds(a, p, W_d1fb(p, 0xC0)) != 0) {
                p[0x29] = 1;
                a[0x164] = 3;
                    D_1F800080_u8Ptr = p;
                    g_ActorLoopCount = 0;
                    break;
            }
            break;
        case 60:
            if (p[0x5E] == 0 && func_8010E7D4(a, p, W_d1fb(p, 0xC0)) != 0) {
                D_1F800080_u8Ptr = p;
                a[0x15C] = 0;
                a[0x164] = 0xB;
                p[0x29] = 1;
            }
            break;
        case 2:
            if (f_CheckTombaRotatedCircularContact(a, p, W_d1fb(p, 0xC0)) != 0) {
                a[0x164] = 3;
                goto hit;
            }
            break;
        found5:
            a[0x164] = 5;
            a[0x15C] = 1;
        hit:
            D_1F800080_u8Ptr = p;
            g_ActorLoopCount = 0;
            break;
        case 59:
            func_8010C240(a, p);
            break;
        }
    }
    return D_1F800080_u8Ptr;
}

extern s8 g_TombaSupportTransitionClass_s8Array[];
void func_80110DD0(void *arg0) {
    if ((M2C_FIELD(arg0, u8 *, 0x181) == 0) && ((M2C_FIELD(arg0, u8 *, 0x146) != 4) || (*((u8 *)g_TombaSupportTransitionClass_s8Array) == 0))) {
        if (M2C_FIELD(arg0, u8 *, 5) == 6) {
            M2C_FIELD(arg0, s16 *, 0x6A) = 0;
            M2C_FIELD(arg0, u8 *, 5) = 0x32U;
            M2C_FIELD(arg0, u8 *, 0x149) = (u8) ((M2C_FIELD(arg0, u8 *, 0x149) & 1) | 2);
        } else {
            M2C_FIELD(arg0, u8 *, 5) = 0x1DU;
            M2C_FIELD(arg0, s8 *, 6) = 0;
        }
        M2C_FIELD(arg0, s8 *, 4) = 1;
        M2C_FIELD(arg0, s8 *, 0x16A) = 0;
        M2C_FIELD(arg0, s8 *, 7) = 0;
        if (M2C_FIELD(arg0, u8 *, 0x144) == 1) {
            M2C_FIELD(arg0, u8 *, 0x144) = 0U;
        }
    }
}

extern s32 f_TestTombaSupportPointAgainstPartBounds();
s32 func_80110E60(u8 *a, u8 *b) {
    s32 i;
    for (i = 0; i < b[8] - 1; i++) {
        if (f_TestTombaSupportPointAgainstPartBounds(a, b, ((s32 *)(b + 0xC0))[i]) != 0) {
            a[0x164] = 5;
            a[0x15C] = 1;
            D_1F800080_u8Ptr = b;
            g_ActorLoopCount = 0;
            return 1;
        }
    }
    return 0;
}

void func_80110F28(void *arg0, s32 arg1) {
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
        if (M2C_FIELD(arg0, s16 *, 0x2E) >= 0x55F1) {
            g_GameState.pad1[0] = 2;
            return;
        }
        g_GameState.pad1[0] = 3;
        return;
    }
    if ((u8) g_GameState.pad1[0] < 0x10U) {
        temp_a0 = M2C_FIELD(arg0, s16 *, 0x2E);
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

void func_80110FE0(u8 *a)
{
    u8 *g = g_SceneState_u8Array;
    s32 h = *(u16 *)(g + 0xA);

    if (g[0xF] == 0xA && *(s16 *)(a + 0x36) >= 0x6218) {
        *(s16 *)(a + 0x36) = 0x6217;
    }
    if (!(a[0x145] & 1) && *(s16 *)(a + 0x32) >= (s16)h - *(s16 *)(a + 0x62)) {
        *(s16 *)(a + 0x32) = h - *(s16 *)(a + 0x62);
        f_ApplyTombaSupportedContactState(a, h);
        a[0x29] |= 0x80;
    }
}

void func_80111084(void *a, u8 *b)
{
    s32 i;

    for (i = 0; i < b[8] - 1; i++) {
        if (f_PushActorOutsidePartCylinder(a, b, ((void **)(b + 0xC0))[i]) != 0) {
            break;
        }
    }
}

void func_80111108(void *a, u8 *b)
{
    s32 i;

    for (i = 0; i < b[8] - 1; i++) {
        if (f_ResolveActorAgainstPartCylinderContact(a, b, ((void **)(b + 0xC0))[i]) != 0) {
            break;
        }
    }
}

void func_8011118C(void *a, u8 *b)
{
    s32 i;

    for (i = 0; i < b[8] - 1; i++) {
        if (f_TestActorAgainstPartCylinderOverlap(a, b, ((void **)(b + 0xC0))[i]) != 0) {
            f_ApplyActiveColliderImpactResponse(a, b, ((void **)(b + 0xC0))[i], 0);
            g_ActorLoopCount = 0;
            return;
        }
    }
}

void func_80111238(void *arg0, void *arg1) {
    u8 temp_a0;

    if ((func_8001EC3C() == 1) && (M2C_FIELD(arg1, u8 *, 0x5E) != 0)) {
        temp_a0 = M2C_FIELD(arg0, u8 *, 0x5F);
        if (((temp_a0 & 1) == M2C_FIELD(arg0, u8 *, 0x147)) && (M2C_FIELD(arg0, u8 *, 0x46) == 0xC6)) {
            M2C_FIELD(arg1, u8 *, 0x5F) = temp_a0;
            M2C_FIELD(arg0, u8 *, 0x5F) = (u8) (M2C_FIELD(arg0, u8 *, 0x5F) | 8);
        }
    }
}

void f_UpdateDonglinInteriorQuestObjectActor();
extern s32 g_UiPrimitiveCursor;
void func_801112BC(u8 *a0, S11130C *a1)
{
    if (a0[0] != 6) {
        func_8010BA74(a0, a1, a1->xC0[D_801422B0[((u8 *)a1)[3]]]);
    }
}

void func_8011130C(void *a0, S11130C *a1)
{
    f_ResolveActorPartCylinderContactClass(a0, a1, a1->xC0[D_801422B0[((u8 *)a1)[3]]], 0);
}

extern s32 g_ContactAngle;
void f_UpdateMoreBlueQuestPickup();
void func_80111350(u8 *a0, void *a1)
{
    if (f_ResolveTombaRadialContactAndSide(a0, a1)) {
        a0[0x2B] = g_ContactAngle >> 4;
        f_TryApplyTombaActorDamage(a0, a1, 1, 1);
    }
}

void func_801113A8(u8 *a0, u8 *a1)
{
    if (a0[0] != 6 && a0[0x78] != 7) {
        func_8010C3B4(a0, a1, *(s32 *)(a1 + 0xC0));
    }
}

void func_801113EC(u8 *a, u8 *b) {
    if (func_8010D288(a, b, M2C_FIELD(b, u8 **, 0xC8)) != 0) {
        D_1F800080_u8Ptr = b;
        a[0x15C] = 0;
        a[0x164] = 1;
        b[0x29] = 1;
    } else if (func_8010D288(a, b, M2C_FIELD(b, u8 **, 0xCC)) != 0) {
        D_1F800080_u8Ptr = b;
        a[0x15C] = 1;
        a[0x164] = 1;
        b[0x29] = 0x81;
    }
}

#define UH(p, o) (*(u16 *)((u8 *)(p) + (o)))
s32 func_8011146C(u8 *a, u8 *b, u8 *c)
{
    s16 dx = UH(a, 0x2E) - UH(c, 0x2C);
    s16 dz = UH(a, 0x36) - UH(c, 0x34);
    s32 v;
    s32 t;

    if ((u16)SquareRoot0(dx * dx + dz * dz) > H(a, 0x80) + 0x244) {
        return 0;
    }
    t = (rsin(H(c, 8)) * dx) >> 12;
    if (H(a, 0x32) < (s16)(UH(c, 0x30) - t - (UH(a, 0x84) + 0x50))) {
        return 0;
    }
    if (H(b, 0x72) != 0) {
        return 1;
    }
    b[0x29] = 4;
    v = 0x800;
    if (a[0x5E] != 0) {
        v = 0x1200;
    }
    if (dz > 0) {
        H(b, 0x48) = -v;
    } else {
        H(b, 0x48) = v;
    }
    return 1;
}

s32 func_8011159C(u8 *a, u8 *p, s16 r, s32 f)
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

extern u8 g_ActorLoopCount;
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
        g_ActorLoopCount = 0;
    }
}

extern void *D_1F800080;
extern u8 g_ActorLoopCount;
/* Checks Tomba against the actor's secondary circular support part and projects successful contact into the
 * shared support/contact state. */
void f_ResolveTombaSecondaryCircularSupportContact(u8 *a, u8 *b)
{
    if (f_TestTombaSupportPointAgainstPartBounds(a, b, *(void **)(b + 0xC0)) != 0) {
        b[0x29] = 1;
        a[0x164] = 3;
        D_1F800080 = b;
        g_ActorLoopCount = 0;
    }
}

s32 func_80111790(s32 arg0, s32 arg1) {
    return func_8010D9F0(arg0, arg1, M2C_FIELD(arg1, s32 *, 0xC0));
}

void func_801117B4(u8 *a, u8 *b)
{
    u16 f = *(u16 *)(a + 0x17E);
    s32 r;

    if (f & 0x200) {
        return;
    }
    if (f & 0x8000) {
        func_8001F054(a, b);
        return;
    }
    r = f_ClassifyTombaActorCylinderContact(a, b, 1);
    if (r < 0) {
        return;
    }
    if (a[0x144] == 1 && r < 2) {
        f_StartActorImpactOrTombaRebound(b, 8, 0x10, 0x20);
        return;
    }
    if (!(a[0] & 4)) {
        s32 temp_s0 = (s32) (rcos(g_ContactAngle) * (M2C_FIELD(a, s16 *, 0x80) + M2C_FIELD(b, s16 *, 0x80))) >> 0xC;
        s32 temp_lo = rsin(g_ContactAngle) * (M2C_FIELD(a, s16 *, 0x80) + M2C_FIELD(b, s16 *, 0x80));
        M2C_FIELD(a, s16 *, 0x2E) = (s16) (M2C_FIELD(b, u16 *, 0x2E) + temp_s0);
        M2C_FIELD(a, s16 *, 0x36) = (s16) (M2C_FIELD(b, u16 *, 0x36) - (temp_lo >> 0xC));
    }
}

void func_801118DC(u8 *a, u8 *b)
{
    if (a[0] != 6 && !(*(u16 *)(a + 0x17E) & 0x200)) {
        if (b[0x5E] == 0) {
            if (f_TestActorCylinderOverlap(a, b) != 0 && a[4] == 1 && a[5] != 0x13) {
                s32 v = g_ContactAngle;
                a[5] = 0x13;
                a[6] = 0;
                a[7] = 0;
                a[0x2B] = v >> 4;
            }
        } else {
            f_ResolveTombaConfiguredActorContact(a, b, 2);
        }
    }
}

s32 func_80111988(s32 arg0, s32 arg1) {
    return func_8010DF24(arg0, arg1, M2C_FIELD(arg1, s32 *, 0xC0));
}

#define W_d1fb(p, o) (*(s32 *)((u8 *)(p) + (o)))
#define P_7be1(p, o) (*(u8 **)((u8 *)(p) + (o)))
void func_801119AC(u8 *a, u8 *b) {
    s32 r;
    if (UH(a, 0x17E) & 0x200) {
        return;
    }
    if (UH(a, 0x17E) & 0x8000) {
        func_8001F054(a, b);
        return;
    }
    r = f_ClassifyTombaActorCylinderContact(a, b, 1);
    if (r < 0) {
        return;
    }
    if (b[0] & 8) {
        b[0x2B] = 1;
        b[0] = 4;
        return;
    }
    if (a[0x144] == 1 && r < 2) {
        f_StartActorImpactOrTombaRebound(b, 7, 0x10, 0x20);
        a[0x14A] = 2;
        f_BeginScriptedInteractionAudio(1, 3);
    }
}

void func_80111A80(void *a0, u8 *a1)
{
    if (f_ResolveActiveColliderActorContact(a0, a1, 0) && g_EventPotatoBugEatsLeaves != 0xFF) {
        a1[0] = 4;
    }
}

void func_80111AC4(u8 *a, u8 *b)
{
    s32 r = f_ClassifyTombaActorCylinderContact(a, b, 1);

    if (r >= 0) {
        if (a[0x144] == 1 && r < 2) {
            f_StartActorImpactOrTombaRebound(b, 1, 3, 0x1C);
            return;
        }
        a[0x2B] = *(s32 *)0x1F80009C >> 4;
        f_TryApplyTombaActorDamage(a, b, 1, 0);
    }
}

void func_80111B58(void *a0, void *a1)
{
    s32 r = f_ClassifyTombaActorCylinderContact(a0, a1, 1);

    if (r >= 0) {
        f_ResolveTombaActorImpactResponse(a0, a1, r, 1);
    }
}

#define UH(p, o) (*(u16 *)((u8 *)(p) + (o)))
#define W_d1fb(p, o) (*(s32 *)((u8 *)(p) + (o)))
void func_80111BA4(u8 *t, u8 *b)
{
    if (!(UH(t, 0x17E) & 0x200) && t[0x78] == 0 && t[0x144] < 2 && !(t[0] & 6) && g_ScriptedInteractionMode == 0
        && f_TestActorCylinderOverlap(t, b) != 0) {
        if (H(t, 0x16E) < 2) {
            t[0x2B] = g_ContactAngle >> 4;
            f_TryApplyTombaActorDamage(t, b, 1, 1);
        } else {
            b[0x29] = 1;
            b[0] = 2;
            t[0] = 6;
            t[5] = 0x18;
            t[6] = 0;
            t[7] = 0;
        }
        g_ActorLoopCount = 0;
    }
}

void func_80111CA4(u8 *a, u8 *b)
{
    s32 k;

    if (b[0x5E] == 0) {
        k = D_80142288[a[2]];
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
        if (a[0x5E] != 0) {
            k |= 8;
        }
        if ((k & 7) == 4 && f_TestActorCylinderOverlap(a, b) != 0) {
            f_ApplyActiveColliderBlockingResponse(a, b, 0, 0);
            g_ActorLoopCount = 0;
        }
    } else {
        if (f_TestActorCylinderOverlap(a, b) != 0 && !(f_ApplyActiveColliderBlockingResponse(a, b, 0, 1) & 0x80)) {
            g_ActorLoopCount = 0;
        }
    }
}

s32 func_80111DC4(u8 *a, u8 *c, s16 r, s16 h)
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
void func_80111ED4(u8 *a0, u8 *a1)
{
    if (a1[0x5E] == 0 && func_8010E7D4(a0, a1, *(s32 *)(a1 + 0xC0))) {
        D_1F800080_u8Ptr = a1;
        a0[0x164] = 0xB;
        a0[0x15C] = 0;
        a1[0x29] = 1;
    }
}

extern s8 g_ActorLoopCount_u8[];
void func_80111F38(void *arg0, void *arg1) {
    if (f_TestActorCylinderOverlap() != 0) {
        if (f_ApplyActiveColliderBlockingResponse(arg0, arg1, 0, 0x81) & 0x80) {
            M2C_FIELD(arg0, s8 *, 0x2B) = 2;
            M2C_FIELD(arg1, s8 *, 0) = 2;
        }
        M2C_FIELD(arg1, s8 *, 0x2B) = 1;
        *((s8 *)g_ActorLoopCount_u8) = 0;
    }
}

s32 func_80111FA4(s32 arg0, s32 arg1) {
    return func_8010E908(arg0, arg1, M2C_FIELD(arg1, s32 *, 0xC0));
}

extern void *D_1F800080;
extern u8 g_ActorLoopCount;
extern void *D_1F800080;
extern u8 g_ActorLoopCount;
/* Adapts the rotated circular-contact test to Tomba's support system and records the resulting support class
 * on successful contact. */
void f_ResolveTombaRotatedCircularSupportContact(u8 *a, u8 *b)
{
    if (f_CheckTombaRotatedCircularContact(a, b, *(void **)(b + 0xC0)) != 0) {
        a[0x164] = 3;
        D_1F800080 = b;
        g_ActorLoopCount = 0;
    }
}

s32 func_80112018(void *arg0, s8 *arg1) {
    if (f_TestActorCylinderOverlap(arg0, arg1) == 0) {
        return 0;
    }
    if (f_ApplyActiveColliderBlockingResponse(arg0, arg1, 0, 2) & 0x80) {
        M2C_FIELD(arg0, s8 *, 0x2B) = 2;
    }
    *((s8 *)g_ActorLoopCount_u8) = 0;
    return 1;
}

s32 func_80112084(void *arg0, s8 *arg1) {
    if (f_TestActorCylinderOverlap(arg0, arg1) == 0) {
        return 0;
    }
    if (f_ApplyActiveColliderBlockingResponse(arg0, arg1, 0, 1) & 0x80) {
        M2C_FIELD(arg0, s8 *, 0x2B) = 2;
    }
    *((s8 *)g_ActorLoopCount_u8) = 0;
    return 1;
}

s32 func_801120F0(void *arg0, s8 *arg1) {
    if (f_TestActorCylinderOverlap(arg0, arg1) == 0) {
        return 0;
    }
    if (f_ApplyActiveColliderBlockingResponse(arg0, arg1, 0, 0x801) & 0x80) {
        M2C_FIELD(arg0, s8 *, 0x2B) = 2;
    }
    *((s8 *)g_ActorLoopCount_u8) = 0;
    return 1;
}

extern s8 g_ActorLoopCount_u8[];
s32 func_8011215C(void *arg0, s8 *arg1) {
    if (f_TestActorCylinderOverlap() == 0) {
        return 0;
    }
    if (f_ApplyActiveColliderBlockingResponse(arg0, arg1, 0, 1) & 0x80) {
        M2C_FIELD(arg0, s8 *, 0x2B) = 2;
    }
    *arg1 = 2;
    *((s8 *)g_ActorLoopCount_u8) = 0;
    return 1;
}

void func_801121D0(void) {
    u8 **list = g_ActorListC;
    u8 *a;

    for (g_ActorLoopCount2 = g_ActorListCCount; g_ActorLoopCount2 != 0;) {
        a = *list++;
        g_ActorLoopCount2--;
        if (!(a[0] & 2)) {
            switch (a[2]) {
            case 1:
                if (a[3] != 1) {
                    break;
                }
            case 0:
            case 4:
                func_8010F2E8(a);
                break;
            }
        }
    }
}

extern u8 g_EventMoreBlueForThePicture;
void func_801122A0(void *a0, u8 *a1)
{
    if (f_ResolveActorPartCylinderContactClass(a0, a1, *(s32 *)(a1 + 0xC8), 0) || f_ResolveActorPartCylinderContactClass(a0, a1, *(s32 *)(a1 + 0xCC), 0)) {
        *((s8 *)g_ActorLoopCount_u8) = 0;
    }
}

extern s8 g_ActorLoopCount_u8[];
void func_80112300(void *arg0, void *arg1) {
    if (f_TestActorCylinderOverlap() != 0) {
        if (f_ApplyActiveColliderBlockingResponse(arg0, arg1, 0, 0x80) & 0x80) {
            M2C_FIELD(arg0, s8 *, 0x2B) = 2;
            M2C_FIELD(arg1, s8 *, 0) = 2;
            M2C_FIELD(arg1, s8 *, 4) = 2;
            M2C_FIELD(arg1, s8 *, 5) = 6;
            M2C_FIELD(arg1, s8 *, 6) = 0;
        }
        M2C_FIELD(arg1, s8 *, 0x2B) = 1;
        *((s8 *)g_ActorLoopCount_u8) = 0;
    }
}

#define W(p, o) (*(s32 *)((u8 *)(p) + (o)))
extern s16 g_WaterHeight;
extern u16 g_FrameCounter_u16;
/* Updates Tomba's water-surface movement, buoyancy, splash cadence, sound, and surface effects in Donglin
 * Forest. The routine is a structural homolog of the reviewed A00 water-surface controller. */
void f_UpdateDonglinTombaWaterSurfaceMotion(u8 *a, s32 arg1)
{
    s16 sp[8];
    s16 d;
    s16 t;

    s32 k;

    if (a[0x145] & 1) {
        return;
    }
    d = -0x14;
    if (H(a, 0x17E) < 0) {
        d = -0xA;
    }
    switch (a[7]) {
    case 0:
        f_ApplyTombaStatusCommand(a, 2);
        t = U(a, 0x4A) - 0x3200;
        if (t < 0) {
            H(a, 0x50) = 0x1400;
        } else {
            if (t > 0xC00) {
                t = 0xC00;
            }
            H(a, 0x50) = t / 2 + 0x1400;
        }
        a[7]++;
    case 1:
        W(a, 0x30) += H(a, 0x50) << 8;
        t = U(a, 0x50) - 0x180;
        H(a, 0x50) = t;
        if (t <= 0) {
            a[7]++;
        }
        break;
    case 2:
        if (g_GameState.area == 0) {
            k = 0x10E;
        } else if (g_GameState.area == 6) {
            k = 0x70E;
        } else if (g_GameState.area == 0xE) {
            k = 0xF0D;
        } else {
            goto s2;
        }
        f_SpawnFlaggedTransientEffectAtFixedPosition(k, a + 0x2C, -0xA);
    s2:
        a[7]++;
    case 3:
    case 4:
        W(a, 0x30) -= H(a, 0x50) << 8;
        if (a[7] == 3) {
            U(a, 0x50) += 0x180;
        } else {
            U(a, 0x50) += 0x80;
        }
        if (H(a, 0x50) >= 0x1000) {
            H(a, 0x50) = 0x1000;
        }
        if (g_WaterHeight + d >= H(a, 0x32)) {
            U(a, 0x32) = *(u16 *)&g_WaterHeight;
            if (g_GameState.area == 0) {
                f_SpawnTransientEffectAtFixedPosition(0x10D, a + 0x2C, -0xA);
            } else if (g_GameState.area == 6) {
                f_SpawnFlaggedTransientEffectAtFixedPosition(0x704, a + 0x2C, -0xA);
            } else if (g_GameState.area == 0xE) {
                f_SpawnFlaggedTransientEffectAtFixedPosition(0xF06, a + 0x2C, -0xA);
            }
            U(a, 0x32) += d;
            if (a[0x146] == 0 && !(a[0x14A] & 2)) {
                a[7] = 6;
            } else {
                a[7] = 5;
            }
            H(a, 0x50) = 0;
        }
        break;
    case 5:
        W(a, 0x30) += H(a, 0x50) << 8;
        t = U(a, 0x50) + 0x80;
        H(a, 0x50) = t;
        if (t >= 0x600) {
            H(a, 0x50) = 0;
            a[7]--;
        }
        break;
    case 6:
        if (g_WaterHeight + d < H(a, 0x32)) {
            W(a, 0x30) -= H(a, 0x50) << 8;
            t = U(a, 0x50) + 0x100;
            H(a, 0x50) = t;
            if (t >= 0x1000) {
                H(a, 0x50) = 0x1000;
            }
            if (g_WaterHeight + d >= H(a, 0x32)) {
                U(a, 0x32) = *(u16 *)&g_WaterHeight;
                if (g_GameState.area == 0) {
                    f_SpawnTransientEffectAtFixedPosition(0x10D, a + 0x2C, -0xA);
                } else if (g_GameState.area == 6) {
                    f_SpawnFlaggedTransientEffectAtFixedPosition(0x704, a + 0x2C, -0xA);
                } else if (g_GameState.area == 0xE) {
                    f_SpawnFlaggedTransientEffectAtFixedPosition(0xF06, a + 0x2C, -0xA);
                }
                H(a, 0x50) = 0;
                U(a, 0x32) += d;
            }
        } else if (a[0x146] != 0 || (a[0x14A] & 2)) {
            a[7] = 5;
        }
        if (arg1 != 0) {
            arg1 = 7;
        } else {
            arg1 = 3;
        }
        if (!(g_FrameCounter_u16 & arg1)) {
            sp[1] = U(a, 0x2E) + ((rcos(H(a, 0x56) + 0x800) * 100) >> 12);
            sp[3] = *(u16 *)&g_WaterHeight + 0x1E;
            sp[5] = U(a, 0x36) - ((rsin(H(a, 0x56) + 0x800) * 100) >> 12);
            f_SpawnTransientEffectAtFixedPosition(8, sp, -0x50);
        }
        break;
    }
    if (g_WaterHeight + H(a, 0x62) / 2 < H(a, 0x32)) {
        a[0x148] = 1;
    } else {
        a[0x148] = 0;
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
    case 0:
        a[0x16A] = 0;
        H(a, 0x50) = 0;
        a[0x17B] = 1;
        H(a, 0x58) = 0;
        a[0x145] = 0;
        f_ClearTombaInteractionState(a);
        a[0x181] = 1;
        a[0x146] = 0;
        a[7] = 0;
        a[6]++;
        f_SetTombaAnimationIfChanged(a, 0xDC, 4);
    case 1:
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
        H(a, 0x16C) = 0;
        H(a, 0x6A) = 0;
        if (f_QueryActorTerrainSurface(a, H(a, 0x32)) != 0) {
            s32 p = g_GroundFlags;
            s32 q = D_1F8001A8;
            H(a, 0x6A) = p;
            H(a, 0x16C) = q;
        }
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
                H(a, 0x40) = 8;
                H(a, 0x42) = 1;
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
        H(a, 0x16C) = 0;
        H(a, 0x6A) = 0;
        if (f_QueryActorTerrainSurface(a, H(a, 0x32)) != 0) {
            s32 p = g_GroundFlags;
            s32 q = D_1F8001A8;
            H(a, 0x6A) = p;
            H(a, 0x16C) = q;
        }
        if ((u16)(g_FrameCounter_u16 % 15) == 0) {
            f_PlaySoundEffect(0x33, 0, 0);
        }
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
                H(a, 0x40) = 8;
                H(a, 0x42)++;
                f_UpdateTombaSwimHorizontalVelocity(a, a[0x14A], H(a, 0x42));
            } else {
                f_UpdateTombaSwimHorizontalVelocity(a, a[0x14A], 0);
            }
            if (--H(a, 0x40) == 0) {
                a[6]--;
            }
        }
        f_UpdateDonglinTombaWaterSurfaceMotion(a, 1);
        f_AdvanceTombaAlongMovementVector(a, 1);
        f_UpdateTombaMovementOrientation(a);
        f_ProcessTombaActionAndJumpInput(a);
        H(a, 0x16C) = 0;
        H(a, 0x6A) = 0;
        if (f_QueryActorTerrainSurface(a, H(a, 0x32)) != 0) {
            s32 p = g_GroundFlags;
            s32 q = D_1F8001A8;
            H(a, 0x6A) = p;
            H(a, 0x16C) = q;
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
void func_80112C60(u8 *a) {
    u8 *g;
    u8 *e;
    s32 k;

    f_SpawnTombaMovementHintController(a);
    a[1] = 1;
    g = (u8 *)g_SceneState;
    if (g[0xE] != 0) {
        if (g[0xF] == 9) {
            g[0x17] = a[0x147] << 4;
            ((TS *)a)->h140 = 0xE00;
            ((TS *)a)->h142 = 0;
            ((TS *)a)->h58 = 0;
            H(g_CurrentCooperativeWorker, 0x4C) = 3;
            H(g_CurrentCooperativeWorker, 0x4E) = 1;
            f_ApplyTombaFacingYaw(a);
            f_SetTombaAnimationIfChanged(a, 2, 0);
            f_StopVoicePlayback();
            func_80114840();
            goto end;
        }
        if (g[0xF] == 4) {
            g[0x10] = 2;
            g[0x17] = a[0x147] << 4;
            ((TS *)a)->h140 = 0x400;
            ((TS *)a)->h142 = 0;
            ((TS *)a)->h58 = 0;
            H(g_CurrentCooperativeWorker, 0x4C) = 3;
            H(g_CurrentCooperativeWorker, 0x4E) = 1;
            f_ApplyTombaFacingYaw(a);
            f_SetTombaAnimationIfChanged(a, 2, 0);
            f_StopVoicePlayback();
            func_80114840();
            g_AreaSection = 0x13;
            goto end;
        }
    }
    e = (u8 *)&g_GameState;
    k = e[1];
    if (k == 0) {
        g_ScriptedInteractionMode = 2;
        a[4] = 4;
        a[5] = 0x21;
        a[6] = 0;
    } else if (k == 2 && e[0x1BB] != 0) {
        g_ScriptedInteractionMode = k;
    }
    f_UpdateTombaMovementOrientation(a);
    H(a, 0x142) = 0;
    H(a, 0x58) = 0;
    f_ResetTombaControlState(a);
    f_ApplyTombaFacingYaw(a);
    f_SetTombaAnimationIfChanged(a, 2, 0);
end:
    f_SpawnLinkedActorShadow(a);
}

#define W_d1fb(p, o) (*(s32 *)((u8 *)(p) + (o)))
void func_80112E24(u8 *a) {
    s16 h;

    switch (a[6]) {
    case 0:
        f_ClearTombaInteractionState(a);
        a[0x145] = 0;
        a[0x146] = 0;
        H(a, 0x4A) = 0;
        f_SelectTombaContactAnimation6AOr6C(a, 2, 0);
        a[0x29] = 0;
        H(a, 0x42) = 0;
        if (H(a, 0x142) == 0) {
            if (H(a, 0x44) == 0) {
                if (a[0x147] != 0) {
                    H(a, 0x44) = -0x1000;
                } else {
                    H(a, 0x44) = 0x1000;
                }
            } else if (H(a, 0x44) > 0) {
                H(a, 0x44) = U(a, 0x44) + 0x400;
            } else {
                H(a, 0x44) = U(a, 0x44) - 0x400;
            }
        } else if (H(a, 0x142) > 0) {
            H(a, 0x44) = 0x1200;
        } else {
            H(a, 0x44) = -0x1200;
        }
        a[0x144] = 1;
        a[6]++;
    case 1:
        if (a[0x29] == 0 && a[0x181] == 0) {
            h = H(a, 0x44) / 2;
            H(a, 0x42)++;
            W_d1fb(a, 0x2C) += H(a, 0x48) * h;
            W_d1fb(a, 0x34) += H(a, 0x4C) * h;
            if (a[0x16B] == 0 && a[0x61] == 0) {
                f_UpdateTombaForwardTerrainContact(a, 0);
            } else {
                a[0x5F] &= 0xFB;
            }
            H(a, 0x32) += 8;
            W_d1fb(a, 0x30) += abs(H(a, 0x44)) << 8;
        } else {
            H(a, 0x42) = 0;
            f_AdvanceTombaAlongMovementVector(a, 1);
            H(a, 0x32) += 0xA;
        }
        f_UpdateTombaMovementOrientation(a);
        f_AdvanceActorSkeletalAnimation(a);
        if (H(a, 0x142) == 0) {
            if (H(a, 0x44) > 0) {
                H(a, 0x44) = U(a, 0x44) + 0x80;
            } else {
                H(a, 0x44) = U(a, 0x44) - 0x80;
            }
        } else {
            H(a, 0x44) = U(a, 0x44) + (H(a, 0x142) >> 1);
        }
        if (H(a, 0x44) > 0x2400) {
            H(a, 0x44) = 0x2400;
        } else if (H(a, 0x44) < -0x2400) {
            H(a, 0x44) = -0x2400;
        }
        f_ResolveTombaGroundTerrainContact(a);
        if (a[0x29] & 0x80) {
            if (a[0x144] < 2) {
                a[0x144] = 0;
            }
            f_PlayTombaTerrainContactSound(a);
            a[0x16A] = 0;
            a[0x177] = 0;
            a[5] = 0;
            a[6] = 0;
            a[7] = 0;
            f_ResetTombaControlState(a);
        } else if (H(a, 0x42) >= 5) {
            H(a, 0x44) = H(a, 0x44) / 2;
            f_DetachTombaFromSupport(a, 0);
        }
        break;
    }
    f_UpdateTombaModelOrientationFromFacing(a);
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
extern u16 g_AttackButton_u16;
extern u16 g_ButtonsHeld;
extern u16 g_ButtonsHeld;
extern s16 g_ForwardButton_s16;
extern s16 g_BackwardButton_s16;
extern u16 g_ButtonsHeld;
void func_80113110(u8 *a)
{
    u8 k;
    s32 m;

    a[0x177] |= 1;
    *(s16 *)(a + 0x154) -= 0x20;
    if (*(s16 *)(a + 0x154) < 0x20) {
        *(s16 *)(a + 0x154) = 0x20;
    }
    *(u16 *)(a + 0x42) += *(u16 *)(a + 0x154);
    m = a[0x147];
    if (a[0x15C] == m) {
        *(u16 *)(a + 0x14E) -= *(u16 *)(a + 0x154);
        *(u16 *)(a + 0x56) = *(u16 *)(a + 0x140) + 0x800;
    } else {
        *(u16 *)(a + 0x14E) += *(u16 *)(a + 0x154);
    }
    if (*(s16 *)(a + 0x42) > 0x400) {
        if (g_ButtonsPressedThisFrame & g_JumpButton_u16) {
            a[0x5E] |= 1;
        }
        if (!(a[0x174] & 7) && (g_ButtonsPressedThisFrame & g_AttackButton_u16)) {
            a[0x5E] |= 2;
        }
    }
    if (*(s16 *)(a + 0x42) > 0x800) {
        a[0x177] = 0;
        if (a[0x147] == 0) {
            a[0x147] = 1;
            a[0x149] = 3;
            a[0x14A] = 3;
            *(s16 *)(a + 0x14E) = 0;
            *(u16 *)(a + 0x56) = *(u16 *)(a + 0x140) + 0x800;
        } else {
            a[0x149] = 2;
            a[0x14A] = 2;
            a[0x147] = 0;
            *(s16 *)(a + 0x14E) = 0x800;
            *(u16 *)(a + 0x56) = *(u16 *)(a + 0x140);
        }
        if (*(s16 *)(a + 0x16E) <= 0 || ((k = a[0]) & 2)) {
            *(s16 *)(a + 0x42) = 0;
            a[7] = 2;
            a[0] &= 3;
        } else if (a[0x5E] & 1) {
            a[0] = k & 3;
            a[0x5E] = 0;
            func_80064524(a);
        } else if (a[0x5E] & 2) {
            a[0] = k & 3;
            a[0x5E] = 0;
            func_800645CC(a);
        } else {
            *(s16 *)(a + 0x154) = 0;
            *(s16 *)(a + 0x42) = 0;
            if ((g_ButtonsHeld & g_ForwardButton_s16) && a[0x147] == 0) {
                a[7] = 0;
            } else if ((g_ButtonsHeld & g_BackwardButton_s16) && a[0x147] == 1) {
                a[7] = 0;
            } else {
                a[7] = 2;
                a[0] &= 3;
            }
        }
    }
}

extern s16 g_ForwardButton;
extern s16 g_BackwardButton;
void func_80113390(u8 *a, u8 *b)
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
/* func_80114654, inlined */
static inline void inl_80114654(u8 *a)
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
void func_801134E4(u8 *a, u8 *b, s32 f)
{
    u8 *p;
    s16 ang;

    a[0x160] = 1;
    if (f == 0) {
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
                func_80113110(a);
            } else {
                f_DecelerateTombaClingTurn(a);
            }
            f_AdvanceActorSkeletalAnimation(a);
            break;
        case 2:
            if (b[2] == 0x3C) {
                if (a[0x147] == 0) {
                    H(a, 0x14E) = 0x800;
                } else {
                    H(a, 0x14E) = 0;
                }
            }
            a[0x5E] = 0;
            H(a, 0x42) = 0;
            f_SetTombaAnimationIfChanged(a, 0x31, 4);
            H(a, 0x40) = 0x5A;
            a[7]++;
        case 3:
            if (--H(a, 0x40) == 0) {
                H(a, 0x40) = 0x5A;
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
            } else {
                func_80113390(a, b);
                f_AdvanceActorSkeletalAnimation(a);
            }
            break;
        case 4:
            if (--H(a, 0x40) == 0) {
                a[7]--;
                if (H(a, 0x42) < 8) {
                    H(a, 0x42) = 8;
                }
                f_SetTombaAnimationIfChanged(a, 0x31, 4);
                H(a, 0x40) = ((rand() & 3) + 3) * 30;
            }
            func_80113390(a, b);
            f_AdvanceActorSkeletalAnimation(a);
            break;
        case 5:
            if (f_AdvanceActorSkeletalAnimation(a) == 1) {
                a[7] = 3;
                if (H(a, 0x42) < 8) {
                    H(a, 0x42) = 8;
                }
                f_SetTombaAnimationIfChanged(a, 0x31, 4);
                H(a, 0x40) = ((rand() & 3) + 3) * 30;
            }
            func_80113390(a, b);
            break;
        case 6:
            if (g_ButtonsHeld & 0xA0) {
                if ((g_ButtonsHeld & g_ForwardButton) && a[0x147] == 0) {
                    a[7] = 0;
                    H(a, 0x154) = 0;
                    H(a, 0x42) = 0;
                    a[0] |= 4;
                    f_SetTombaAnimationIfChanged(a, 0x38, 0);
                } else if ((g_ButtonsHeld & g_BackwardButton) && a[0x147] == 1) {
                    a[7] = 0;
                    H(a, 0x154) = 0;
                    H(a, 0x42) = 0;
                    a[0] |= 4;
                    f_SetTombaAnimationIfChanged(a, 0x38, 0);
                } else {
                    f_AdvanceActorSkeletalAnimation(a);
                }
            } else {
                H(a, 0x40) = 0x5A;
                H(a, 0x42) = 8;
                a[7] = 3;
                f_SetTombaAnimationIfChanged(a, 0xAB, 0);
            }
            break;
        }
    }
    p = *(u8 **)(a + 0x10);
    if (b[2] == 0x3C) {
        if (*(s32 *)(a + 0x158) != 0) {
            if (a[0x177] != 0 || a[0x147] != 0) {
                ang = -H(p, 0xC);
            } else {
                ang = H(p, 0xC);
            }
            H(a, 0x58) = ang;
            g_ScratchVectorB.x = H(a, 0x152);
            g_ScratchVectorB.y = H(a, 0x156);
            g_ScratchVectorB.z = 0;
            g_ScratchVectorA_ClingSVec.x = 0;
            g_ScratchVectorA_ClingSVec.y = H(a, 0x14E);
            g_ScratchVectorA_ClingSVec.z = 0;
            RotMatrix_gte(&g_ScratchVectorA_ClingSVec, &g_ScratchMatrix0_ClingMat);
            MulMatrix0(p + 0x18, &g_ScratchMatrix0_ClingMat, &g_ScratchMatrix2_ClingMat);
            ApplyMatrix(&g_ScratchMatrix2_ClingMat, &g_ScratchVectorB, g_ScratchMatrix2_ClingMat.t);
            H(a, 0x2E) = H(p, 0x2C) + g_ScratchMatrix2_ClingMat.t[0];
            H(a, 0x32) = H(p, 0x30) + g_ScratchMatrix2_ClingMat.t[1];
            H(a, 0x36) = H(p, 0x34) + g_ScratchMatrix2_ClingMat.t[2];
        }
    } else {
        if (*(s32 *)(a + 0x158) != 0) {
            ang = H(a, 0x56) + 0x800;
            H(a, 0x2E) = H(p, 0x2C) + ((rcos(ang) * H(a, 0x152)) >> 12);
            H(a, 0x36) = H(p, 0x34) - ((rsin(ang) * H(a, 0x152)) >> 12);
        }
        H(a, 0x32) = H(p, 0x30) + H(a, 0x156);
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

    temp_s2 = M2C_FIELD(arg0, void **, 0x10);
    M2C_FIELD(arg0, u16 *, 0x32) = (u16) (M2C_FIELD(temp_s2, u16 *, 0x30) + ((s32) (rcos(M2C_FIELD(temp_s2, s16 *, 0xC)) * M2C_FIELD(arg0, s16 *, 0x156)) >> 0xC));
    M2C_FIELD(arg0, u16 *, 0x32) = (u16) (M2C_FIELD(arg0, u16 *, 0x32) + ((s32) (rcos(M2C_FIELD(arg0, s16 *, 0x58)) * M2C_FIELD(arg0, s16 *, 0x64)) >> 0xC));
    temp_s0 = (s32) (rsin(M2C_FIELD(temp_s2, s16 *, 0xC)) * M2C_FIELD(arg0, s16 *, 0x156)) >> 0xC;
    temp_s3 = (s32) (rsin(M2C_FIELD(arg1, s16 *, 0x56)) * (s16) temp_s0) >> 0xC;
    M2C_FIELD(arg0, u16 *, 0x2E) = (u16) (M2C_FIELD(temp_s2, u16 *, 0x2C) - ((s32) (rcos(M2C_FIELD(arg1, s16 *, 0x56)) * (s16) temp_s0) >> 0xC));
    M2C_FIELD(arg0, u16 *, 0x36) = (u16) (M2C_FIELD(temp_s2, u16 *, 0x34) + temp_s3);
    temp_s0_2 = (s32) (rsin(M2C_FIELD(arg0, s16 *, 0x58)) * M2C_FIELD(arg0, s16 *, 0x64)) >> 0xC;
    temp_s2_2 = (s32) (rsin(M2C_FIELD(arg0, s16 *, 0x56)) * (s16) temp_s0_2) >> 0xC;
    temp_lo = rcos(M2C_FIELD(arg0, s16 *, 0x56)) * (s16) temp_s0_2;
    M2C_FIELD(arg0, u16 *, 0x36) = (u16) (M2C_FIELD(arg0, u16 *, 0x36) + temp_s2_2);
    M2C_FIELD(arg0, u16 *, 0x2E) = (u16) (M2C_FIELD(arg0, u16 *, 0x2E) - (temp_lo >> 0xC));
}

extern u16 g_JumpButton;
s32 func_80113C30(u8 *a, u8 *b)
{
    u8 *p = *(u8 **)(a + 0x10);
    s32 t, u;
    s16 r;
    s32 t2;

    b[0x29] = 2;
    f_UpdateTombaSupportSwingMotion(a, 3);
    f_AdvanceActorSkeletalAnimation(a);
    if (a[0x169] == 0 && (g_ButtonsHeld & (g_JumpButton | 0x50))) {
        t = (rcos(H(a, 0x56)) * (H(a, 0x152) + H(a, 0x80) + 0x10)) >> 12;
        u = rsin(H(a, 0x56)) * (H(a, 0x152) + H(a, 0x80) + 0x10);
        H(a, 0x2E) = H(p, 0x2C) - t;
        H(a, 0x36) = H(p, 0x34) + (u >> 12);
        H(a, 0x32) = H(a, 0x64) + (H(p, 0x30) + H(a, 0x156)) + 0x14;
        return g_ButtonsHeld;
    }
    t = (rcos(H(a, 0x56)) * H(a, 0x152)) >> 12;
    u = rsin(H(a, 0x56)) * H(a, 0x152);
    H(a, 0x2E) = H(p, 0x2C) - t;
    H(a, 0x36) = H(p, 0x34) + (u >> 12);
    r = (rsin(H(a, 0x58)) * H(a, 0x64)) >> 12;
    t2 = (rcos(H(a, 0x56)) * r) >> 12;
    u = rsin(H(a, 0x56)) * r;
    H(a, 0x2E) -= t2;
    H(a, 0x36) += u >> 12;
    H(a, 0x32) = H(p, 0x30) + H(a, 0x156);
    H(a, 0x32) += (rcos(H(a, 0x58)) * H(a, 0x64)) >> 12;
    return 0;
}

extern u8 g_Camera_u8Array[];
void func_80113E3C(u8 *a) {
    s32 k;

    switch (a[6]) {
    case 0:
        f_ResetTombaControlState(a);
        f_SetTombaAnimationIfChanged(a, 0x40, 0);
        a[7] = 0;
        a[6]++;
    case 1:
        if (g_ButtonsHeld & 0x10) {
            if (!(g_FrameCounter_u16 & 3)) {
                f_PlaySoundEffect(5, 3, -0x3C);
            }
            k = 0;
            f_SetTombaAnimationIfChanged(a, 0x41, 0);
            f_AdvanceActorSkeletalAnimation(a);
        } else if (g_ButtonsHeld & 0x40) {
            if (!(g_FrameCounter_u16 & 3)) {
                f_PlaySoundEffect(5, -2, -0x3C);
            }
            k = 1;
            f_SetTombaAnimationIfChanged(a, 0x42, 0);
            f_AdvanceActorSkeletalAnimation(a);
        } else {
            f_AdvanceActorSkeletalAnimation(a);
            f_SetTombaAnimationIfChanged(a, 0x40, 4);
            k = 2;
        }
        if (f_UpdateTombaVerticalClimbTraversal(a, k) != 0 && f_IsJumpButtonPressed() != 0) {
            a[5] = 4;
            a[6] = 2;
            a[0x164] = 0;
            M2C_FIELD(a, s32 *, 0x158) = 0;
            a[7] = 0;
            F16(a, 0x58) = 0;
            F16(a, 0x40) = 8;
            f_PlaySoundEffect(0x1D, 0, 0);
            f_ReadTombaDirectionalInput(a, 0);
            a[0x149] = (a[0x14A] & 1) + 2;
            f_SetTombaAnimationIfChanged(a, 0x14, 0);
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
s32 func_8011403C(u8 *a, u8 *b) {
    FV v;

    switch ((UH(b, 0x6A) >> 8) & 0xF) {
    case 1:
        v.x = UH(a, 0x2E);
        v.y = g_WaterHeight_u16;
        v.z = UH(a, 0x36);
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
        if (f_QueryActorTerrainSurface(a, H(a, 0x32)) != 0) {
            if (H(b, 0x32) + H(b, 0x84) - g_GroundHeight_s16 < 0x15) {
                return 4;
            }
            v.x = UH(a, 0x2E);
            v.y = g_GroundHeight_s16;
            v.z = UH(a, 0x36);
            f_SpawnFlaggedTransientEffectAtFixedPosition(0x704, &v, -0xA);
            if ((s16)__builtin_abs(H(b, 0x44)) > 0x1000) {
                v.x = UH(a, 0x2E);
                v.y = g_GroundHeight_s16;
                v.z = UH(a, 0x36);
                f_SpawnFlaggedTransientEffectAtFixedPosition(8, &v, -0x50);
            }
            return 3;
        }
        break;
    case 8:
        if (g_ScriptedInteractionMode != 0) {
            return 0;
        }
        if (a[0x2B] != 0) {
            return 0;
        }
        if (__builtin_abs(H(b, 0x44)) < 0xC11) {
            return 0;
        }
        if (rand() & 0xF) {
            return 0;
        }
        if (b[0x61] != 0) {
            return 0;
        }
        v.x = UH(b, 0x2E);
        v.y = UH(b, 0x32) + UH(b, 0x62);
        v.z = UH(b, 0x36);
        f_SpawnDonglinSnowFireflyActor(&v, 2, 0);
        a[0x2B] = 0xB4;
        break;
    default:
        return 0;
    }
    return 0;
}

extern u8 D_801422B4[];
void func_80114294(u8 *a, u8 *p) {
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
        r = func_8011403C(a, p);
        if (r == 0) {
            break;
        }
        a[5] = r;
        if (r == 2) {
            H(a, 0xE) = 0xA;
            break;
        }
        d = __builtin_abs(H(p, 0x44));
        if (d > 0x3800) {
            d = 0x3800;
        }
        H(a, 0xE) = D_801422B4[d >> 11];
        if (d > 0x800) {
            a[6] = 0;
        } else {
            a[6] = 1;
        }
        break;
    case 1:
    case 3:
        if (--H(a, 0xE) == 0) {
            goto zero;
        }
        if (a[6] == 0) {
            break;
        }
        if (__builtin_abs(H(p, 0x44)) > 0x800) {
            goto zero;
        }
        if (p[0x145] != 0) {
            a[5] = 0;
        }
        break;
    case 2:
        if (--H(a, 0xE) != 0) {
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
            v[1] = H(p, 0x2E);
            v[3] = UH(p, 0x32) - (UH(p, 0x86) - UH(p, 0x84));
            v[5] = H(p, 0x36);
            func_8011A7A8((u8 *)v, 0);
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

void func_801144F4(void *arg0) {
    u8 temp_v1;

    temp_v1 = M2C_FIELD(arg0, u8 *, 6);
    switch (temp_v1) {                              /* irregular */
    case 0:
        M2C_FIELD(arg0, s8 *, 0x146) = 0;
        f_ResetTombaControlState(arg0);
        f_ClearTombaInteractionState(arg0);
        M2C_FIELD(arg0, u8 *, 6) = (u8) (M2C_FIELD(arg0, u8 *, 6) + 1);
        f_SetTombaAnimationIfChanged(arg0, 0x57, 4);
        f_ApplyTombaHazardDamageAndResetStatus(arg0);
        M2C_FIELD(arg0, s16 *, 0x172) = 0x5A;
        M2C_FIELD(arg0, u8 *, 0xD) = (u8) (M2C_FIELD(arg0, u8 *, 0xD) | 0x82);
        return;
    case 1:
        f_AdvanceActorSkeletalAnimation(arg0);
        return;
    case 2:
        M2C_FIELD(arg0, s8 *, 0) = 3;
        M2C_FIELD(arg0, s16 *, 0x172) = 0x14;
        f_ResolveTombaGroundTerrainContact(arg0);
        if (M2C_FIELD(arg0, u8 *, 0x29) == 0) {
            f_DetachTombaFromSupport(arg0, 0);
            return;
        }
        M2C_FIELD(arg0, s8 *, 5) = 0;
        M2C_FIELD(arg0, u8 *, 6) = 0U;
        M2C_FIELD(arg0, s8 *, 7) = 0;
        return;
    }
}

void func_801145EC(void) {
    ((void (*)())f_UpdateDonglinTombaSwimming)();
}

void func_8011460C(void *a, void *b)
{
    f_AdvanceTombaAlongMovementVector(a, 1);
    f_UpdateDonglinTombaWaterSurfaceMotion(a, b);
    f_UpdateTombaMovementOrientation(a);
}

void func_80114654(u8 *a)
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

void func_80114730(u8 *a0, s32 a1)
{
    u8 *q = *(u8 **)(a0 + 0x158);

    if (q[0xC] == 4 && (q[2] == 0 || q[2] == 0x3C)) {
        func_801134E4(a0, q, a1);
    }
}

s32 func_80114784(u8 *a)
{
    u8 *b = *(u8 **)(a + 0x158);

    if (b[0xC] != 4) {
        return 0;
    }
    if (b[2] != 0x3B) {
        return 0;
    }
    return func_80113C30(a, b);
}

extern u16 g_GroundHeight;
void func_801147CC(u8 *a)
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
void func_801153F8(void);
#define PH(o) (*(s16 *)(p + (o)))
void func_80114840(void) {
    u8 *p = g_Tomba;
    u8 *g;

    g_CameraState_mode_u8 = 0x80;
    f_ResetTombaControlState(p);
    g = g_SceneState_u8Array;
    g[0xE] = 1;
    D_1F800184 = 0;
    p[5] = 0x24;
    p[6] = 0;
    switch (g[0xF]) {
    case 0:
    case 9:
        p[0x16B] = 8;
        D_1F800210 = MEMBER_AT(u16, p, 0x140);
        break;
    case 1:
        p[0x16B] = 0;
        D_1F80019C = 3;
        f_StartCooperativeWorker(func_801153F8, 0x1A, 0, 3);
        D_1F80019C = 0;
        break;
    case 2:
        PH(0x36) = 0x1CE8;
        p[6] = 8;
        p[0x16B] = 0;
        D_1F80019C = 3;
        f_StartCooperativeWorker(func_801153F8, 0x20, 0, 3);
        D_1F80019C = 0;
        break;
    case 4:
        p[0x2A] = 0x13;
        p[0x16B] = 0;
        D_1F80019C = 3;
        f_StartCooperativeWorker(func_801153F8, 0x1C, 0, 3);
        D_1F80019C = 0;
        break;
    case 6:
        p[0x16B] = 0;
        D_1F80019C = 3;
        f_StartCooperativeWorker(func_801153F8, 0x1E, 0, 3);
        D_1F80019C = 0;
        break;
    case 8:
        p[0x16B] = 8;
        D_1F80019C = 3;
        D_1F800210 = MEMBER_AT(u16, p, 0x140);
        f_StartCooperativeWorker(func_801153F8, 0x16, 0, 3);
        D_1F80019C = 0;
        break;
    case 10:
        p[6] = 5;
        p[0x16B] = 8;
        D_1F80019C = 3;
        D_1F800210 = MEMBER_AT(u16, p, 0x140);
        f_StartCooperativeWorker(func_801153F8, 0x18, 0, 3);
        D_1F80019C = 0;
        break;
    default:
        p[0x16B] = 0;
        break;
    }
    f_PlayAreaBackgroundTrack(*(u8 *)&g_GameState);
}

typedef struct { s16 l0, x, l1, y, l2, z; } V3Hi;
#define CH(o) (*(s16 *)(c + (o)))
#define AH(o) (*(s16 *)(a + (o)))
#define DH(o) (*(s16 *)(d + (o)))
void func_80114A18(u8 *c, u8 *a)
{
    V3Hi v;
    u8 *d;

    CH(0x26) = 0xFA;
    d = g_Camera_u8Array;
    DH(0x1E) = -0x960;
    switch (c[3]) {
    case 0:
        c[3] = 1;
        if (a[0x2A] == 1) {
            DH(0x2) = 0x6FEA;
            DH(0x6) = -0x8F9;
            DH(0xA) = 0x4AC9;
        }
    case 1:
        c[0x64] &= 0x7F;
        if (a[0x2A] == 1) {
            if (AH(0x36) > 0x4E20) {
                c[0x64] |= 0x80;
                CH(0xA) = AH(0x2E);
                CH(0xE) = AH(0x32);
                CH(0x12) = AH(0x36);
                f_ApproachCameraPositionAndRebuildView(c, c + 8);
                v.x = 0x6FEA;
                v.y = -0x8F9;
                v.z = 0x4AC9;
                f_ApproachFixedPosition3D(g_Camera_u8Array, &v, 0xE0);
            } else if (AH(0x2E) > 0x64C8) {
                CH(0x26) = 0;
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
            if (AH(0x32) < -0x1C20 && AH(0x36) > 0x3E1C) {
                c[0x72] = 2;
            }
            break;
        case 3:
            if (AH(0x32) < -0x1EA0 && AH(0x36) < 0x2A76) {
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
void func_801406A4(s32 i);
#define COPY4C1C() \
    a[0x64] |= 0x80; \
    H(a, 0xA) = U(b, 0x2E); \
    H(a, 0xE) = U(b, 0x32); \
    H(a, 0x12) = U(b, 0x36); \
    f_ApproachCameraPositionAndRebuildView(a, a + 8)
#define SLOW4C1C() \
    a[0x77] = 0; \
    g_CameraDistance_s16_5 = -0x7CE; \
    H(a, 0x26) = -0x3E0
void func_80114C1C(u8 *a, u8 *b)
{
    a[0x72] = 0;
    H(a, 0x56) = 0x100;
    a[0x64] &= 0x7F;
    g_CameraDistance_s16_5 = -0x6D6;
    W_d1fb(a, 0x24) = 0;
    switch (a[3]) {
    case 0:
        if (g_AreaSection_u8 < 0xF) {
            a[3] = 1;
        } else {
            a[3] = 2;
        }
    case 1:
    case 2:
        switch (b[0x2A]) {
        case 7:
            {
                s16 *c = g_Camera_s16Array;

                if (c[1] < 0x2134) {
                    a[0x66] |= 1;
                    c[1] = 0x2134;
                }
            }
            break;
        case 9:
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
            H(a, 0x56) = 0x200;
        case 11:
            a[0x72] = 3;
            break;
        case 13:
            {
                Pos4C1C pos;

                COPY4C1C();
                pos.x = 0x1D9A;
                pos.y = -0x184D;
                pos.z = 0x1CB8;
                f_ApproachFixedPosition3D(g_Camera_s16Array, &pos, 0x200);
                a[0x66] = 3;
            }
            if (g_TimeStopped_u8_2 == 0) {
                if (b[0x61] == 0x11) {
                    if (a[3] == 1 && D_1F80027A_u8 == 0) {
                        a[3] = 2;
                        func_801406A4(1);
                    }
                } else if (b[0x61] == 0x21) {
                    if (a[3] == 2 && D_1F80027A_u8 == 0) {
                        a[3] = 1;
                        func_801406A4(3);
                    }
                }
                g_AreaSection_u8 = 0x11;
            }
            break;
        case 0:
            a[0x72] = 3;
            H(a, 0x56) = 0;
            goto slow;
        case 12:
            g_AreaSection_u8 = 9;
            break;
        case 14:
            if (H(b, 0x36) < 0x25E4) {
                Pos4C1C pos;

                COPY4C1C();
                pos.x = 0x1E4A;
                pos.y = -0x1763;
                pos.z = 0x2A44;
                f_ApproachFixedPosition3D(g_Camera_s16Array, &pos, 0x200);
                a[0x66] = 3;
            } else {
                if (H(b, 0x36) >= 0x47E1 && H(b, 0x36) < 0x547E) {
                    SLOW4C1C();
                    H(a, 0x56) = 0;
                }
                if (H(b, 0x32) < -0x15D3) {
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
        case 17:
            if (g_AreaSection_u8 == 0x14 || g_AreaSection_u8 < 0x13) {
                if (H(b, 0x36) >= 0x5D71) {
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
        case 18:
            H(a, 0x56) = 0x80;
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
        case 19:
            if (g_InsideWeaponlessInterior_u8_2 == 0) {
                s16 *c;

                H(a, 0x56) = 0x80;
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
    if (g_InsideWeaponlessInterior_u8_2 == 0) {
        if (b[0x2A] < 0xF) {
            s16 *c = g_Camera_s16Array;

            if (c[3] >= -0x7D0) {
                a[0x74] = 2;
                c[3] = -0x7D0;
                H(a, 0x4A) = -0x7D0;
            } else if (c[3] < -0x1E77) {
                a[0x74] = 8;
                c[3] = -0x1E78;
                H(a, 0x4A) = -0x1E78;
            } else {
                a[0x74] = 0;
            }
        } else {
            s16 *c = g_Camera_s16Array;

            if (c[3] >= -0x1388) {
                a[0x74] = 2;
                c[3] = -0x1388;
                H(a, 0x4A) = -0x1388;
            } else if (c[3] < -0x1E77) {
                a[0x74] = 8;
                c[3] = -0x1E78;
                H(a, 0x4A) = -0x1E78;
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
            H(a, 0x4A) = -0x7D0; \
        } else { \
            a[0x74] = 0; \
        } \
    } else { \
        a[0x74] = 0; \
    }
/* func_801154D4, inlined */
static inline s32 Inl51D8(u8 *a, u8 *b)
{
    Pos51D8 pos;
    u8 *g = g_SceneState_u8Array_4;

    switch (g[0xF]) {
    case 8:
        H(b, 0x2E) = 0x2380;
        if (H(b, 0x36) < 0x34B8) {
            H(b, 0x36) = 0x34B8;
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
void func_801151D8(u8 *a)
{
    u8 *b = g_Tomba_u8Array_6;
    u8 *g = g_SceneState_u8Array_4;

    if (g[0xE] != 0 && Inl51D8(a, b)) {
        return;
    }
    if (g_AreaSection_u8_5 < 6) {
        func_80114A18(a, b);
        FLOOR51D8()
    } else if (g_AreaSection_u8_5 < 9) {
        a[0x72] = 0;
        switch (a[3]) {
        case 0:
            a[3] = 1;
        case 1:
            if (H(b, 0x2E) >= 0x45ED) {
                a[0x72] = 2;
            } else if (H(b, 0x2E) < 0x396C) {
                a[0x72] = 3;
            }
            break;
        }
        FLOOR51D8()
    } else {
        func_80114C1C(a, b);
    }
}

extern s8 g_CurrentCooperativeWorker_s8Array[];
extern s8 g_DiscReadPending_s8Array[];
void func_801153F8(void) {
    f_LoadResourceChunkIntoGroup(M2C_FIELD(*((volatile void **)g_CurrentCooperativeWorker_s8Array), u8 *, 0x6E), 0xF);
    *((volatile s8 *)g_DiscReadPending_s8Array) = 1;
    f_TerminateCurrentCooperativeWorker();
}

void func_80115438(void)
{
    u8 *s = g_SceneState_u8Array;
    u8 *g;
    u8 k;

    s[0xE] = 0;
    g_CameraState_mode_u8 = 0;
    D_1F800184 = 0;
    g = g_Tomba;
    g[5] = 0x24;
    g[6] = 0;
    g[7] = 0;
    k = s[0xF];
    if (k == 2) {
        g[6] = 9;
    } else if (k == 4) {
        g[0x2A] = 0x13;
        *(s16 *)(g + 0x36) = 0x6A54;
    } else if (k == 10) {
        g[6] = 5;
    }
    f_ResetTombaControlState(g);
    g[0x16B] = 0;
}

typedef struct { s16 xl, x, yl, y, zl, z; } Pos54D4;
typedef struct { s16 x, y, z; } Ent54D4;
extern u8 g_SceneState_u8Array_15[];
extern u8 g_CurrentInterior_u8_2;
extern u8 g_Tomba_x_u8Array_2[];
extern u8 g_CameraState_u8Array_8[];
extern Ent54D4 D_801422BC[];
extern s16 g_Camera_s16Array_17[];
s32 func_801154D4(u8 *a, u8 *b)
{
    Pos54D4 pos;
    u8 *g = g_SceneState_u8Array_15;

    switch (g[0xF]) {
    case 8:
        H(b, 0x2E) = 0x2380;
        if (H(b, 0x36) < 0x34B8) {
            H(b, 0x36) = 0x34B8;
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

void func_801155C4(u8 *p, u8 *a1)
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
u8 *func_80128028(u8 *a, s32 i);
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
void f_SpawnDonglinForestSceneActorsFromPlacementTable(u8 *a, s32 mode)
{
    u8 *e;
    u8 *p;

    if (mode == 0) {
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
    H(a, 8) = 0;
    if (e[0] == 0xFF) {
        return;
    }
    do {
        if (e[0xB] == 1 && ((U(GS06(), 0x5E6) >> g_GameState.area) & 1)) {
            goto next;
        }
        if (e[0xB] == 2 && GS06()[3] != 0) {
            goto next;
        }
        if (mode != 0 && H(a, 8) >= 0xF) {
            goto next;
        }
        switch (e[0xA]) {

        case 0:
            break;
        case 1:
            if (mode == 0xB) {
                GB06()[0x45] = 1;
            } else {
                GB06()[0x45] = 0;
            }
            U(GB06(), 8) = U(e, 4);
            U(GB06(), 0xA) = U(e, 6);
            U(GB06(), 0xC) = U(e, 8);
            if (mode == 1 || mode == 4) {
                f_UpdateEvent(0x57);
            } else if (mode == 3 || mode == 7) {
                f_UpdateEvent(0x56);
            }
            break;
        case 2:
            if ((GS06()[0x1A4] & 7) == 7) {
                goto next;
            }
            if (!((GS06()[0x1A4] >> e[3]) & 1)) {
                break;
            }
            f_SpawnCapturedForestGhostQuestActor(0, e[3]);
            goto next;
        case 3:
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
            if (!((GS06()[0x15B] >> H(e, 4)) & 1)) {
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
            func_80128028(0, 0);
            goto next;
        }
        p = f_AllocateActor(a, e[0], e[1], e[2]);
        if (p != NULL) {
            *(s32 *)(p + 0x2C) = H(e, 4) << 16;
            *(s32 *)(p + 0x30) = H(e, 6) << 16;
            *(s32 *)(p + 0x34) = H(e, 8) << 16;
            p[3] = e[3];
            H(p, 0x54) = 0;
            H(p, 0x56) = 0;
            H(p, 0x58) = 0;
            *(s32 *)(p + 0x1C) = *(s32 *)(e + 0xC);
            if (mode != 0) {
                *(u8 **)(a + (H(a, 8) << 2) + 0xC) = p;
                H(a, 8)++;
            }
        }
    next:
        e += 0x10;
    } while (e[0] != 0xFF);
}

void func_80115A04(u8 *a) {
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
    switch (a[7]) {
    case 0:
        if (g8[7] == 0) {
            a[7] = 1;
            *(s16 *)(a + 0xA) = rand() & 0x7F;
        }
        break;
    case 1:
        if (--*(s16 *)(a + 0xA) == -1) {
            a[7]++;
        }
        break;
    case 2:
        a[7]++;
        r = rand() % 3;
        if (r == 0) {
            f_PlaySoundEffect(0x96, 9, 0);
        } else if (r == 1) {
            f_PlaySoundEffect(0x96, 4, 0);
        } else {
            f_PlaySoundEffect(0x96, -3, 0);
        }
        r = rand() % 3;
        *(s16 *)(a + 0xA) = (r + 2) * 150;
        break;
    case 3:
        if (--*(s16 *)(a + 0xA) == -1) {
            a[7] = 2;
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
void func_80115BC8(s32 mode) {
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
void func_8013FCF0(void);
void func_8013D668(void);
/* Spawns Donglin Forest exterior and interior placements, persistent pickups, and scene resources while
 * managing interior handoff and controller teardown. */
void f_UpdateDonglinForestSceneController(u8 *a)
{
    u8 *g;

    switch (a[4]) {
    case 0:
        a[4] = 1;
        f_SpawnDonglinForestSceneActorsFromPlacementTable(a, 0);
        func_80115BC8(0);
        func_8013D668();
        if (g_AreaSection < 6) {
            f_SpawnPersistentPickupPlacementTable(0xA, 0);
        } else if (g_AreaSection >= 9) {
            f_SpawnPersistentPickupPlacementTable(0x12, 0);
        }
        func_8013FCF0();
        g = g_SceneState_u8Array;
        if (g[0xE] != 0) {
            u32 k = g[0xF];
            switch ((u8)k) {
            case 4:
            case 9:
                a[3] = k + 1;
                f_SpawnDonglinForestSceneActorsFromPlacementTable(a, a[3]);
                a[5] = 3;
                break;
            }
        }
        f_ConfigureSoundEffectVoicePartitions(0);
        f_SetCommonAudioMixTarget(0x1FFF);
        break;
    case 1:
        if (f_UpdateInteriorSceneHandoff(a) != 0) {
            f_SpawnDonglinForestSceneActorsFromPlacementTable(a, a[3]);
        }
        func_80115A04(a);
        func_80115BC8(1);
        f_PruneRetiredInteriorSceneChildren(a);
        break;
    case 2:
        break;
    case 3:
        f_RetireSceneController(a);
        break;
    }
}

extern s32 D_800BF854;
extern s32 f_CalculateYawFromPositionToPoint();
extern s32 f_StepActorYawTowardAngle();
extern s32 func_8004B528();
void func_80115E9C(u8 *a) {
    u8 *o = P_7be1(a, 0x14);
    u8 *t = g_Tomba;
    switch (a[5]) {
    case 0:
        if (t[5] != 0x12) {
            return;
        }
        a[5] = 1;
        f_ResetTombaControlState(t);
        t[0x61] = 0;
        H(a, 0x4E) = f_CalculateYawFromPositionToPoint(t + 0x2C, H(o, 0x2E), H(o, 0x36));
        return;
    case 1:
        if (f_StepActorYawTowardAngle(t, H(a, 0x4E), 0x100)) {
            a[5]++;
            f_StartEvent(0x7D);
            D_800BF854 = 0x80;
        }
        H(a, 0x56) = UH(t, 0x56);
        break;
    case 2:
        if (D_800BF854 == 0) {
            a[5] = 3;
        }
        break;
    case 3:
        if (func_8004B528(a, o) == 2) {
            D_800BF854 = 1;
            a[4] = 3;
        }
        break;
    }
    f_PositionActorFromModelParts(a, 0, W_d1fb(t, 0xDC), W_d1fb(t, 0xD0), 0);
    a[1] = 1;
    f_QueueClass5ActorForRender(a);
}

void func_8011600C(void *arg0) {
    u8 temp_v1;

    temp_v1 = M2C_FIELD(arg0, u8 *, 4);
    switch (temp_v1) {                              /* irregular */
    case 0:
        if (M2C_FIELD(arg0, u8 *, 0x5E) == 0) {
            f_InitializeBackEquipmentProxyModel(arg0);
        }
        M2C_FIELD(arg0, u8 *, 4) = (u8) (M2C_FIELD(arg0, u8 *, 4) + 1);
        return;
    case 1:
        if (M2C_FIELD(arg0, u8 *, 0x5E) == 0) {
            func_80115E9C(arg0);
            return;
        }
        return;
    case 2:
        f_FillEquippedBucketFromSource(arg0);
        return;
    case 3:
        f_DestroyActor(arg0);
        break;
    }
}

void func_801160D4(u8 *a)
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
            {
                s32 rs_t = k * *(s16 *)(a + 0x4A);
                y = rs_t;
            }
            z = k * *(s16 *)(a + 0x4C); 
            *(s32 *)(a + 0x2C) += x; 
            *(s32 *)(a + 0x30) += y; 
            *(s32 *)(a + 0x34) += z; 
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

void func_80116288(u8 *a)
{
    u8 *o = *(u8 **)(a + 0x10);

    switch (a[5]) {
    case 0:
        a[5]++;
        a[0] = 1;
    case 1:
        *(s16 *)(a + 0x2E) = *(s16 *)(*(u8 **)(o + 0xC8) + 0x2C);
        *(s16 *)(a + 0x32) = *(s16 *)(*(u8 **)(o + 0xC8) + 0x30) - 0xC8;
        *(s16 *)(a + 0x36) = *(s16 *)(*(u8 **)(o + 0xC8) + 0x34);
        break;
    }
    f_TestAndQueueActorForRender(a);
}

extern u8 g_InteriorTransition_u8;
void func_80116310(u8 *a, u8 *b) {
    u8 *t;

    switch (a[5]) {
    case 0:
        a[5]++;
        F16(b, 0xE) = F16(b, 0xA);
        f_InitializeInteriorDoorPartOpenYaw(a);
        a[0x5E] = 1;
        break;
    case 1:
        if (g_InteriorTransition_u8 == 2) {
            F16(a, 0x40) = 0;
            a[5]++;
        }
        break;
    case 2:
        if (++F16(a, 0x40) >= 0x19 && f_CloseMirroredInteriorDoorPart(a) != 0) {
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
            F16(a, 0x40) = 0x18;
            a[5]++;
        }
        break;
    case 7:
        if (--F16(a, 0x40) == 0) {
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
static inline void Done64CC(u8 *a)
{
    a[1] = 1;
    f_UpdateActorUnscaledModelTransforms(a);
}
/* Table-driven interior environment lifecycle. Selects room-specific model parts and reacts to Treasure
 * House, Rock Crab balance, and current-area state. */
void f_UpdateDonglinInteriorEnvironmentActor(u8 *a)
{
    s16 *d;
    s32 i;

    switch (a[4]) {
    case 0:
        a[8] = D_80144230[a[3]][0];
        if (g_FreeModelPartCount < a[8]) {
            a[4] = 3;
            break;
        }
        a[9] = a[8];
        a[0xD] = 4;
        a[0xB] = 0;
        H(a, 0x54) = 0;
        H(a, 0x58) = 0;
        a[4]++;
        d = D_80144204[a[3]];
        for (i = 0; i < a[8]; i++) {
            PT_98fa(a, i) = f_AllocateActorModelPart();
            H(PT_98fa(a, i), 6) = *d++;
            H(PT_98fa(a, i), 0) = *d++;
            H(PT_98fa(a, i), 2) = *d++;
            H(PT_98fa(a, i), 4) = *d++;
            H(PT_98fa(a, i), 8) = *d++;
            H(PT_98fa(a, i), 0xA) = *d++;
            H(PT_98fa(a, i), 0xC) = *d++;
            f_SetActorPartModel(PT_98fa(a, i), 0xC, *d++);
            PT_98fa(a, i)[0x3F] = 0;
        }
        switch (a[3]) {
        case 0:
            a[0x46] = 1;
            a[0xBF] = 1;
            H(a, 0x56) = 0;
            break;
        case 1:
            a[0x46] = 0;
            a[0xBF] = 0;
            H(a, 0x56) = -0x244;
            break;
        case 2:
            a[0x46] = 1;
            a[0xBF] = 1;
            H(a, 0x56) = 0;
            break;
        case 3:
            a[0x46] = 1;
            a[0xBF] = 1;
            H(a, 0x56) = 0;
            break;
        case 4:
            a[0x46] = 0;
            a[0xBF] = 0;
            H(a, 0x56) = 0x800;
            break;
        case 5:
            a[0x46] = 0;
            a[0xBF] = 0;
            H(a, 0x56) = 0x800;
            break;
        case 6:
            a[0x46] = 1;
            a[0xBF] = 1;
            H(a, 0x56) = -0x271;
            break;
        case 7:
            a[0xBF] = 0;
            break;
        case 8:
            a[0xBF] = 0;
            H(a, 0x56) = 0x800;
            break;
        case 9:
            a[0xBF] = 0;
            H(a, 0x56) = -0x200;
            break;
        case 10:
            a[0x46] = 0;
            a[0xBF] = 1;
            H(a, 0x56) = 0;
            break;
        }
        break;
    case 1:
        switch (a[3]) {
        case 0:
            a[0x46] = 1;
            H(a, 0x60) = a[5];
            func_80116310(a, PT_98fa(a, 1));
            H(PT_98fa(a, 2), 0xA) = H(PT_98fa(a, 1), 0xA);
            a[0x46] = 0;
            a[5] = H(a, 0x60);
            func_80116310(a, PT_98fa(a, 3));
            H(PT_98fa(a, 4), 0xA) = H(PT_98fa(a, 3), 0xA);
            Done64CC(a);
            break;
        case 4:
            switch (a[5]) {
            case 0:
                if (g_EventUseRockCrabsForBalance == 0xFF) {
                    f_SetActorPartModel(PT_98fa(a, 1), 0xC, 0x34);
                    a[5] = 2;
                } else {
                    a[5] = 1;
                }
                break;
            case 1:
                if (D_800BFA22 >= 0x2B) {
                    f_SetActorPartModel(PT_98fa(a, 1), 0xC, 0x34);
                    a[5]++;
                }
                break;
            case 2:
                break;
            }
            a[1] = 1;
            f_UpdateActorUnscaledModelTransforms(a);
            break;
        case 7:
            if (g_AreaSection_u8_10 != 0x13) {
                break;
            }
        case 1:
        case 5:
        case 8:
        case 9:
            a[1] = 1;
            f_UpdateActorUnscaledModelTransforms(a);
            break;
        case 2:
        case 3:
        case 6:
            func_80116310(a, PT_98fa(a, 1));
            H(PT_98fa(a, 2), 0xA) = H(PT_98fa(a, 1), 0xA);
            Done64CC(a);
            break;
        case 10:
            func_80116310(a, PT_98fa(a, 1));
            Done64CC(a);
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

typedef struct { u8 pad[0xC0]; u8 *parts[4]; } A223;
extern u8 *D_800BF864;
extern s16 D_80144CD4[][5];
extern u8 *f_AllocateActorModelPart();
extern u8 *f_AllocateActor();
void func_80120FB4();
#define PT_5190(a,i) (((A223 *)(a))->parts[i])
void func_801168E4(u8 *a) {
    s32 i;
    s32 k;
    u8 *n;
    a[8] = 3;
    k = 3;
    if (g_FreeModelPartCount < k) {
        a[4] = k;
        return;
    }
    a[9] = k;
    a[0xD] = 4;
    a[0xB] = 0;
    H(a,0x54) = 0;
    H(a,0x56) = 0x800;
    H(a,0x58) = 0;
    for (i = 0; i < a[8]; i++) {
        PT_5190(a,i) = f_AllocateActorModelPart();
        H(PT_5190(a,i),6) = D_80144CD4[i][0];
        H(PT_5190(a,i),0) = D_80144CD4[i][1];
        H(PT_5190(a,i),2) = D_80144CD4[i][2];
        H(PT_5190(a,i),4) = D_80144CD4[i][3];
        H(PT_5190(a,i),8) = 0;
        H(PT_5190(a,i),0xA) = 0;
        H(PT_5190(a,i),0xC) = 0;
        f_SetActorPartModel(PT_5190(a,i), 0xC, D_80144CD4[i][4]);
    }
    H(a,0x8A) = H(a,0x32);
    H(a,0x32) -= 0x1F4;
    H(PT_5190(a,0),8) = -0x100;
    H(PT_5190(a,1),8) = 0x100;
    H(PT_5190(a,2),8) = 0x100;
    D_800BF864 = a;
    if (g_EventUseRockCrabsForBalance == 0xFF) {
        f_SpawnRockCrabHandoffActor(a);
        H(a,0x32) = -0x1F80;
        H(PT_5190(a,0),8) = 0;
        H(PT_5190(a,1),8) = 0;
        H(PT_5190(a,2),8) = 0;
        a[5] = 0x63;
    }
    n = f_AllocateActor(a, 1, 4, 0x17);
    if (n != 0) {
        *(void **)(n + 0x1C) = func_80120FB4;
        n[3] = 1;
        n[0x28] |= 0x80;
        H(n,0x2E) = H(a,0x2E);
        H(n,0x32) = H(a,0x32);
        H(n,0x36) = H(a,0x36);
    }
}

void func_80116AF8(u8 *a)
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
void func_80116D00(PartsOwner *a)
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
void func_80116E48(u8 *a) {
    u8 *p;
    u8 *o;
    SV *v;
    switch (a[6]) {
    case 0:
        f_UpdatePickupBlinkRenderFlag(a, 1);
        if (D_800BFA22 >= 0x1B) {
            a[6]++;
        }
        break;
    case 1:
        p = P_7be1(a, 0xC0);
        if (H(p, 0xC) >= -0x7FF) {
            H(p, 0xC) -= 0x40;
        } else {
            a[6]++;
        }
        break;
    case 2:
        if (D_800BFA22 >= 0x2D) {
            a[6]++;
            func_801197EC(a);
        }
        break;
    case 3:
        if (D_800BFA22 >= 0x32) {
            a[6]++;
            H(P_7be1(a, 0xC0), 0xC) = 0;
            H(a, 0x58) = 0x800;
        }
        break;
    case 4:
        if (D_800BFA22 >= 0x33) {
            a[4] = 3;
        }
        o = D_800BF868;
        g_ScratchVectorA_SV.x = 0;
        v = &g_ScratchVectorA_SV;
        v->y = -0x14;
        v->z = 0;
        f_PositionActorFromModelParts(a, 1, W_d1fb(o, 0xDC), W_d1fb(o, 0xD0), v);
        break;
    }
    a[1] = 1;
    f_UpdateActorUnscaledModelTransforms(a);
}

#define U_0cc7(p, o) (*(u16 *)((p) + (o)))
#define S(p, o) (*(s16 *)((p) + (o)))
#define W_c789(p, o) (*(s32 *)((p) + (o)))
#define PT_3932(a, i) (((u8 **)((a) + 0xC0))[i])
extern u16 D_80144D08[][5];
extern u8 g_GameState_u8Array_4[];
void func_80116FCC(u8 *a)
{
    s32 i;
    u8 *m;
    u8 *g;

    a[8] = 3;
    if (g_FreeModelPartCount < a[8]) {
        a[4] = 3;
        return;
    }
    a[9] = 3;
    S(a, 0xB8) = 0x1000;
    S(a, 0xBA) = 0x1000;
    S(a, 0xBC) = 0x1000;
    S(a, 0x54) = 0;
    S(a, 0x56) = 0;
    S(a, 0x58) = 0;
    a[0xD] |= 4;
    U_0cc7(a, 0x32) -= 0x64;
    for (i = 0; i < a[8]; i++) {
        m = PT_3932(a, i) = f_AllocateActorModelPart();
        U_0cc7(m, 6) = D_80144D08[i][0];
        U_0cc7(PT_3932(a, i), 0) = D_80144D08[i][1];
        U_0cc7(PT_3932(a, i), 2) = D_80144D08[i][2];
        U_0cc7(PT_3932(a, i), 4) = D_80144D08[i][3];
        U_0cc7(PT_3932(a, i), 8) = 0;
        U_0cc7(PT_3932(a, i), 0xA) = 0;
        U_0cc7(PT_3932(a, i), 0xC) = 0;
        f_SetActorPartModel(PT_3932(a, i), 0xC, (s16)D_80144D08[i][4]);
        PT_3932(a, i)[0x3F] = 0xE0;
        S(PT_3932(a, i), 0x38) = 0x1000;
        S(PT_3932(a, i), 0x3A) = 0x1000;
        S(PT_3932(a, i), 0x3C) = 0x1000;
        U_0cc7(PT_3932(a, i), 2) += 0x64;
    }
    U_0cc7(PT_3932(a, 0), 0x12) = D_80144D08[1][2] - D_80144D08[0][2];
    U_0cc7(PT_3932(a, 1), 0x12) = D_80144D08[2][2] - D_80144D08[1][2];
    g = g_GameState_u8Array_4;
    if (g[0x1DC] == 0) {
        a[0] = 1;
        S(a, 0x80) = 0x168;
        S(a, 0x82) = 0x2D0;
        a[5] = 0;
        S(a, 0x84) = 0xDAC;
        S(a, 0x86) = 0xDAC;
    } else if (g[0x1DC] == 1) {
        a[5] = 1;
        S(PT_3932(a, 0), 0x3A) = 0;
        W_c789(PT_3932(a, 0), 0x40) = 0;
        U_0cc7(PT_3932(a, 1), 2) = 0;
        U_0cc7(PT_3932(a, 2), 2) = U_0cc7(PT_3932(a, 1), 0x12);
        S(a, 0x80) = 0x168;
        S(a, 0x82) = 0x2D0;
        a[0] = 1;
        S(a, 0x84) = 0xDAC;
        S(a, 0x86) = 0xDAC;
    } else if (g[0x1DC] == 2) {
        a[5] = 2;
        S(PT_3932(a, 0), 0x3A) = 0;
        W_c789(PT_3932(a, 0), 0x40) = 0;
        S(PT_3932(a, 1), 0x3A) = 0;
        W_c789(PT_3932(a, 1), 0x40) = 0;
        U_0cc7(PT_3932(a, 2), 2) = 0;
        S(a, 0x80) = 0x168;
        S(a, 0x82) = 0x2D0;
        a[0] = 1;
        S(a, 0x84) = 0xDAC;
        S(a, 0x86) = 0xDAC;
    } else if (g[0x1AD] & 1) {
        a[4] = 3;
    } else {
        a[4] = 2;
    }
}

typedef struct { s16 pad0, a, pad1, b, pad2, c; } V174;
extern u8 D_800BFA4C;
extern u8 g_CameraState_u8Array[];
extern u8 D_800E807E;
s32 func_80117290(u8 *a) {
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

s32 func_801174BC(u8 *a) {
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
s32 func_801176D4(u8 *a) {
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
void func_801178A4(u8 *a)
{
    switch (a[6]) {
    case 0:
        if (D_800BFA20 >= 2) {
            H(a, 0x40) = 0;
            a[6]++;
        }
        break;
    case 1:
        f_DrawFullscreenOverlay(D_80144D58[H(a, 0x40)], 1, 4);
        if (g_FrameCounter_u16 & 1) {
            H(a, 0x40) = (H(a, 0x40) + 1) & 7;
        }
        if (D_800BFA20 >= 3 && H(a, 0x40) == 0) {
            H(a, 0x40) = 0x20;
            a[6]++;
        }
        break;
    case 2:
        FADE();
        if (H(a, 0x40) < 0x40) {
            H(a, 0x40) += 8;
        } else if (D_800BFA20 >= 4) {
            a[6]++;
        }
        break;
    case 3:
        FADE();
        if (H(a, 0x40) < 0x80) {
            H(a, 0x40) += 8;
        } else if (D_800BFA20 >= 5) {
            a[6]++;
        }
        break;
    case 4:
        FADE();
        if (H(a, 0x40) < 0xF8) {
            H(a, 0x40) += 8;
        } else if (D_800BFA20 >= 6) {
            f_SetActorPartModel(*(s32 *)(a + 0xC0), 0xC, 0x49);
            a[6] = 0;
            a[5]++;
        }
        break;
    }
}

void func_80117AAC(void *arg0) {
    s16 temp_v0;
    u8 temp_v1;
    u8 temp_v1_2;

    temp_v1 = M2C_FIELD(arg0, u8 *, 6);
    switch (temp_v1) {                              /* irregular */
    case 0:
        if ((u8) D_800BFA20 >= 8U) {
            M2C_FIELD(arg0, u8 *, 6) = 1U;
            M2C_FIELD(arg0, s16 *, 0x40) = 0x1E;
            return;
        }
        return;
    case 1:
        f_DrawFullscreenOverlay(0xFFFFFF, 1, 4);
        temp_v0 = (u16) M2C_FIELD(arg0, s16 *, 0x40) - 1;
        M2C_FIELD(arg0, s16 *, 0x40) = temp_v0;
        if (temp_v0 == -1) {
            M2C_FIELD(arg0, s16 *, 0x40) = 0xF0;
            M2C_FIELD(arg0, u8 *, 6) = (u8) (M2C_FIELD(arg0, u8 *, 6) + 1);
            return;
        }
        break;
    case 2:
        temp_v1_2 = (u8) M2C_FIELD(arg0, s16 *, 0x40);
        f_DrawFullscreenOverlay((temp_v1_2 << 0x10) | (temp_v1_2 << 8) | temp_v1_2, 1, 4);
        if (M2C_FIELD(arg0, s16 *, 0x40) >= 0x21) {
            M2C_FIELD(arg0, s16 *, 0x40) = (s16) ((u16) M2C_FIELD(arg0, s16 *, 0x40) - 0x20);
            return;
        }
        f_SetActorPartModel(M2C_FIELD(arg0, s32 *, 0xC0), 0xC, 0x48);
        D_800BFA20 = 9;
        M2C_FIELD(arg0, u8 *, 6) = 0U;
        M2C_FIELD(arg0, u8 *, 5) = (u8) (M2C_FIELD(arg0, u8 *, 5) + 1);
        break;
    }
}

extern PartInit D_80144D78[];
void func_80117BD4(PartsOwner *a)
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
#define H_d43e(o) (*(s16 *)(a + (o)))
void func_80117CF4(u8 *a)
{
    u8 *t = g_Tomba;
    u8 *o = *(u8 **)(a + 0x10);
    Rect_7cf4 r;
    u8 *e;

    switch (a[5]) {
    case 0:
        H_d43e(0x40) = 8;
        a[5]++;
        break;
    case 1:
        if (--H_d43e(0x40) == -1) {
            a[5]++;
        }
        break;
    case 2:
        f_PositionActorFromModelParts(a, 0, *(s32 *)(t + 0xDC), *(s32 *)(t + 0xD0), 0);
        if (D_800BFA20 >= 7) {
            a[5]++;
        }
        a[1] = 1;
        break;
    case 3:
        f_PositionActorFromModelParts(a, 0, *(s32 *)(o + 0xDC), *(s32 *)(o + 0xD0), 0);
        if (D_800BFA20 >= 8) {
            H_d43e(0x40) = 0;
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
        f_PositionActorFromModelParts(a, 0, *(s32 *)(t + 0xDC), *(s32 *)(t + 0xD0), 0);
        if (D_800BFA20 >= 11) {
            a[4] = 3;
        }
        a[1] = 1;
        break;
    }
    if (a[5] >= 4 && !(g_FrameCounter_u16 & 3)) {
        if (++H_d43e(0x40) >= 6) {
            H_d43e(0x40) = 0;
        }
        e = D_80144D88 + D_80144E08[H_d43e(0x40)] * 0x20;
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

void func_80117F34(u8 *a) {
    u8 *o = D_800BF868;
    SV *v;
    s32 t;
    switch (a[5]) {
    case 0:
        if (UH(a, 0xB8) < 0x1000) {
            UH(a, 0xB8) += 0x100;
            UH(a, 0xBA) += 0x100;
            UH(a, 0xBC) += 0x100;
        } else {
            a[5] = 1;
            H(a, 0x50) = 0;
        }
        break;
    case 1:
        t = (UH(a, 0x50) + 0x80) & 0xFFF;
        UH(a, 0x50) = t;
        W_d1fb(a, 0x30) -= rcos(t) << 7;
        if (D_800BFA22 >= 0x2E) {
            a[5]++;
        }
        break;
    case 2:
        g_ScratchVectorA_SV.x = 0;
        v = &g_ScratchVectorA_SV;
        v->y = 0x5A;
        v->z = 0;
        f_PositionActorFromModelParts(a, 1, W_d1fb(o, 0xDC), W_d1fb(o, 0xD0), v);
        if (D_800BFA22 >= 0x31) {
            a[4] = 3;
            f_AddItemWithMessage(0x19, 1);
            func_8004B2E8(a);
        }
        break;
    }
    f_UpdatePickupBlinkRenderFlag(a, 1);
    a[1] = 1;
    f_UpdateActorScaledModelTransforms(a);
}

static inline void setmove4(u8 *a, s32 x, s32 y, s32 z, s16 n) {
    H(a, 0x40) = n;
    H(a, 0x48) = (x << 4) / n;
    H(a, 0x50) = -0x2800;
    H(a, 0x52) = 0x280;
    H(a, 0x4A) = (y << 4) / H(a, 0x40);
    H(a, 0x4C) = (z << 4) / H(a, 0x40);
}
void func_801180A0(u8 *a) {
    u8 *g = g_Tomba;
    s32 st = a[6];

    switch (st) {
    case 0:
        a[6] = 1;
        { s32 x, y, z;
        x = H(g, 0x2E) - H(a, 0x2E);
        { s32 gy = H(g, 0x32); s32 ty = H(a, 0x32) + 0xC8;
        y = gy - ty; }
        z = H(g, 0x36) - H(a, 0x36);
        setmove4(a, x, y, z, 0x1E); }
        break;
    case 1:
        *(s32 *)(a + 0x2C) += H(a, 0x48) << 12;
        *(s32 *)(a + 0x30) += H(a, 0x4A) << 12;
        *(s32 *)(a + 0x34) += H(a, 0x4C) << 12;
        *(s32 *)(a + 0x30) += H(a, 0x50) << 8;
        UH(a, 0x50) += UH(a, 0x52);
        if (--H(a, 0x40) == 0) {
            a[6]++;
        }
        break;
    case 2:
        *(s32 *)(a + 0x30) += H(a, 0x50) << 8;
        UH(a, 0x50) += UH(a, 0x52);
        if (H(a, 0x32) >= H(g, 0x32)) {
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
s32 func_801182F4(u8 *a) {
    if (a[0x5E] == 0) {
        if (H(a, 0x40) >= 0x5A) {
            return 1;
        }
        H(a, 0x2E) = D_8014489C[H(a, 0x40)].d; 
        H(a, 0x32) = D_8014489C[H(a, 0x40)].e; 
        H(a, 0x36) = D_8014489C[H(a, 0x40)].f; 
        g_Camera_s16Array[1] = D_8014489C[H(a, 0x40)].a; 
        g_Camera_s16Array[3] = D_8014489C[H(a, 0x40)].b; 
        g_Camera_s16Array[5] = D_8014489C[H(a, 0x40)].c;
    } else if (a[0x5E] == 1) {
        if (H(a, 0x40) >= 0x5A) {
            return 1;
        }
        H(a, 0x2E) = D_80144248[H(a, 0x40)].d + 0x99; 
        H(a, 0x32) = D_80144248[H(a, 0x40)].e + 0xF9; 
        H(a, 0x36) = D_80144248[H(a, 0x40)].f; 
        g_Camera_s16Array[1] = D_80144248[H(a, 0x40)].a; 
        g_Camera_s16Array[3] = D_80144248[H(a, 0x40)].b; 
        g_Camera_s16Array[5] = D_80144248[H(a, 0x40)].c;
    } else {
        if (H(a, 0x40) >= 0x2D) {
            return 1;
        }
        H(a, 0x2E) = D_80144680[H(a, 0x40)].d; 
        H(a, 0x32) = D_80144680[H(a, 0x40)].e; 
        H(a, 0x36) = D_80144680[H(a, 0x40)].f; 
        g_Camera_s16Array[1] = D_80144680[H(a, 0x40)].a; 
        g_Camera_s16Array[3] = D_80144680[H(a, 0x40)].b; 
        g_Camera_s16Array[5] = D_80144680[H(a, 0x40)].c;
    }
    f_SetCameraFocusPosition(a + 0x2C);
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
void func_8011847C(u8 *a, u8 *b, s32 col) {
    s32 v[3];
    LineG3 *p;
    DrMode *q;
    s32 t;
    s32 n;
    s32 mid;
    u32 *o;
    u32 *o2;
    v[2] = func_8003F7A0(a, &v[0]);
    t = (v[2] + func_8003F7A0(b, &v[1])) / 2 + 0x10;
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
void func_80118664(u8 *a)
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
    if (a[0x5E] == 0) {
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
            func_8011847C(&v0, &v1, 0x103050);
        }
    } else if (a[0x5E] == 1) {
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
            func_8011847C(&v0, &v1, 0x103050);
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
            func_8011847C(&v0, &v1, 0x103050);
        }
    }
    v0.x = 0x1CC1;
    v0.y = -0xA28;
    v0.z = 0x1A40;
    func_8011847C(&v1, &v0, 0x103050);
}

extern u8 D_800BF9CB;
void func_801188B0(u8 *a)
{
    u8 *e;

    switch (a[5]) {
    case 0:
        if ((D_800BF9CB >> a[0x5E]) & 1) {
            a[5] = 1;
            g_ScriptedInteractionMode = 2;
            *(s16 *)(a + 0x40) = 0;
            {
                u8 *g = g_SceneState_u8Array;
                s32 one = 1;
                g[0x39] = one;
                g[1] = one;
            }
            f_SetCameraMode(8);
            func_801182F4(a);
        }
        break;
    case 1:
        if (func_801182F4(a)) {
            a[4] = 3;
            g_GameState_u8Array_4[0x1DC]++;
        } else {
            if ((*(u16 *)(a + 0x40) & 7) == 0) {
                *(u8 **)(a + 0x10) = f_SpawnTransientEffectAtFixedPosition(0x715, a + 0x2C, -0x5A);
            } else {
                e = *(u8 **)(a + 0x10);
                *(s16 *)(e + 0x2C) = *(u16 *)(a + 0x2E);
                *(s16 *)(e + 0x2E) = *(u16 *)(a + 0x32);
                *(s16 *)(e + 0x30) = *(u16 *)(a + 0x36);
            }
            (*(s16 *)(a + 0x40))++;
        }
        break;
    }
    func_80118664(a);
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
static inline void func_80119674_inl(u8 *p)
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
static inline void func_801196E4_inl(u8 *a)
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
static inline void func_80119998_inl(u8 *a)
{
    void func_80120FB4();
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
        *(void **)(p + 0x1C) = func_80120FB4;
        p[3] = 0;
        p[0x28] |= 0x80;
        *(s16 *)(p + 0x2E) = *(s16 *)(a + 0x2E);
        *(s16 *)(p + 0x32) = *(s16 *)(a + 0x32);
        *(s16 *)(p + 0x36) = *(s16 *)(a + 0x36);
    }
}
static inline void func_80119B64_inl(u8 *a) {
    M2C_FIELD(a, void **, 0x3C) = g_FileTableEntry10_voidPtr;
    f_StartActorTimedFrameSequence(a, D_8014CEF0, 9);
    M2C_FIELD(a, s16 *, 0x5C) = 0;
    a[0xD] = 3;
    a[0xB] = 0x11;
    M2C_FIELD(a, s16 *, 0x7A) = 0x2800;
    M2C_FIELD(a, s16 *, 0x7C) = 0x2000;
    a[8] = 0x30;
    a[0x18] = a[0x19] = a[0x1A] = 0x40;
    M2C_FIELD(a, s16 *, 0x7E) = 0x2800;
    M2C_FIELD(a, s16 *, 0x5A) = 0;
    a[0x47] = 0;
    M2C_FIELD(a, s16 *, 0x60) = 150;
}
static inline void func_80119D94_inl(u8 *a)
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
static inline void func_80119E88_inl(u8 *p)
{
    if (g_EventMoreBlueForThePicture != 0xFF) {
        f_InitializeSinglePartActorModel(p, 0xC, 0x4C);
    } else {
        f_InitializeSinglePartActorModel(p, 0xC, 0x4D);
    }
    *(s16 *)(p + 0x56) = -0x244;
    f_UpdateActorUnscaledModelTransforms(p);
}
static inline void func_8011A024_inl(u8 *p)
{
    switch (p[5]) {
    case 0:
        func_801178A4(p);
        break;
    case 1:
        func_80117AAC(p);
        break;
    case 2:
        break;
    }
    f_TestAndQueueActorForRender(p);
    f_UpdateActorUnscaledModelTransforms(p);
}
static inline void func_8011A104_inl(u8 *a)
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
static inline void func_8011A2E8_inl(u8 *p)
{
    f_InitializeSinglePartActorModel(p, 0xC, 0x47);
    p[0xD] |= 4;
    (*(u8 **)(p + 0xC0))[0x3F] = 0xF6;
    *(s16 *)(p + 0x2E) = 0x2380;
    *(s16 *)(p + 0x32) = -0xC76;
    *(s16 *)(p + 0x36) = 0x34D4;
}
static inline void func_8011A344_inl(void *arg0) {
    if (f_TestAndQueueActorForRender(arg0) != 0) {
        f_UpdateActorUnscaledModelTransforms(arg0);
    }
    if (g_GameState.pad1[0x162] == 6) {
        g_GameState.pad1[0x162] = 7;
        f_SpawnEffectTemplateInstances(M2C_FIELD(M2C_FIELD(arg0, void **, 0xC0), s32 *, 0x40), arg0 + 0x2C, 0x700, 0x24);
        f_PlaySoundEffect(0xC, 0, 0);
        M2C_FIELD(arg0, s8 *, 4) = 3;
    }
}
static inline void func_8011A3C4_inl(u8 *p)
{
    f_InitializeSinglePartActorModel(p, 0xC, 0x59);
    p[0xD] |= 4;
    (*(u8 **)(p + 0xC0))[0x3F] = 0x20;
    f_UpdateActorUnscaledModelTransforms(p);
}
static inline void func_8011A410_inl(u8 *a)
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
static inline void func_8011A48C_inl(u8 *p)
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
static inline void func_8011A4F4_inl(u8 *p)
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
    case 0:
        a[4] = 1;
        switch (a[3]) {
        case 0:
            func_80119674_inl(a);
            break;
        case 1:
            *(s32 *)(a + 0x3C) = g_FileTableEntry10;
            f_StartActorTimedFrameSequence(a, D_8014CEF0, 6);
            a[0xD] = 1;
            H(a, 0x5C) = 0;
            a[0xB] = 0x10;
            H(a, 0x5A) = 0;
            a[0x47] = 0;
            a[8] = 0;
            break;
        case 2:
            break;
        case 3:
            func_801168E4(a);
            break;
        case 4:
            func_80116D00(a);
            break;
        case 5:
            f_InitializeSinglePartActorModel(a, 0xC, 0x26);
            H(a, 0x54) = 0;
            H(a, 0x56) = 0x800;
            H(a, 0x58) = 0;
            break;
        case 6:
            func_80119998_inl(a);
            break;
        case 7:
            func_80119B64_inl(a);
            break;
        case 8:
            func_80116FCC(a);
            break;
        case 9:
            func_80119E88_inl(a);
            break;
        case 10:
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
            func_8011A104_inl(a);
            break;
        case 12:
            func_80117BD4(a);
            break;
        case 13:
            func_8011A2E8_inl(a);
            break;
        case 14:
            func_8011A3C4_inl(a);
            break;
        case 15:
            func_8011A410_inl(a);
            break;
        case 16:
            func_8011A48C_inl(a);
            break;
        case 17:
            func_8011A4F4_inl(a);
            break;
        }
        break;
    case 1:
        switch (a[3]) {
        case 0:
            func_801196E4_inl(a);
            break;
        case 1:
            f_AdvanceActorTimedFrameSequence(a);
            a[1] = 1;
            break;
        case 2:
            break;
        case 3:
            func_80116AF8(a);
            break;
        case 4:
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
                func_80116E48(a);
                break;
            }
            break;
        case 5:
            a[1] = 1;
            f_UpdateActorUnscaledModelTransforms(a);
            break;
        case 6:
            switch (a[5]) {
            case 0:
                if (D_800BFA22 >= 0x19) {
                    a[5] = 1;
                    H(a, 0x4A) = 0;
                }
                break;
            case 1:
                *(s32 *)(a + 0x30) -= H(a, 0x4A) << 8;
                H(a, 0x4A) += 0x100;
                if (H(a, 0x4A) > 0x1000) {
                    H(a, 0x4A) = 0x1000;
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
        case 7:
            p = *(u8 **)(a + 0x10);
            switch (a[5]) {
            case 0:
                if (p[0x5E] == 1) {
                    a[5] = p[0x5E];
                }
                break;
            case 1:
                H(a, 0x60) -= 10;
                H(a, 0x7C) -= 0x200;
                a[0x18] += 0x10;
                a[0x19] += 0x10;
                a[0x1A] += 0x10;
                if (a[0x18] == 0) {
                    a[4] = 3;
                }
                break;
            }
            H(a, 0x2E) = H(p, 0x2E);
            H(a, 0x32) = H(p, 0x32) - H(a, 0x60);
            H(a, 0x36) = H(p, 0x36);
            a[1] = p[1];
            f_AdvanceActorTimedFrameSequence(a);
            break;
        case 8:
            f_TestAndQueueActorForRenderWithYOffset(a, (s16)(D_1F8000E2 - H(a, 0x32)));
            s = a[5];
            switch (s) {
            case 0:
                if (func_80117290(a) != 0) {
                    a[5]++;
                }
                break;
            case 1:
                if (func_801174BC(a) != 0) {
                    a[5]++;
                }
                break;
            case 2:
                if (func_801176D4(a) != 0) {
                    a[4] = s;
                    a[5] = 0;
                }
                break;
            }
            f_UpdateActorScaledModelTransforms(a);
            break;
        case 9:
            if ((g_GameState.pad1[0x62] != 0xFF) && (g_GameState.pad1[0x62] & 4)) {
                g_GameState.pad1[0x62] &= 0xFB;
                f_SetActorPartModel(M2C_FIELD(a, s32 *, 0xC0), 0xC, 0x4D);
            }
            f_TestAndQueueActorForRender(a);
            break;
        case 10:
            func_8011A024_inl(a);
            break;
        case 11:
            a[1] = 1;
            p = *(u8 **)(a + 0x10);
            switch (a[5]) {
            case 0:
                H(a, 0x4A) += H(a, 0x50);
                if (H(a, 0x4A) > 0) {
                    H(a, 0x50) = H(a, 0x50) >> 2;
                    a[5]++;
                }
                *(s32 *)(a + 0x30) += H(a, 0x4A) << 8;
                break;
            case 1:
                H(a, 0x4A) += H(a, 0x50);
                *(s32 *)(a + 0x30) += H(a, 0x4A) << 8;
                if (*(s32 *)(*(u8 **)(p + 0xDC) + 0x30) - 0x3C < H(a, 0x32)) {
                    a[5]++;
                }
                break;
            case 2:
                H(a, 0x2E) = H(*(u8 **)(p + 0xDC), 0x2C);
                H(a, 0x32) = H(*(u8 **)(p + 0xDC), 0x30) - 0xF;
                H(a, 0x36) = H(*(u8 **)(p + 0xDC), 0x34);
                break;
            }
            break;
        case 12:
            func_80117CF4(a);
            break;
        case 13:
            func_8011A344_inl(a);
            break;
        case 14:
            f_TestAndQueueActorForRender(a);
            break;
        case 15:
            func_80117F34(a);
            break;
        case 16:
            func_801180A0(a);
            break;
        case 17:
            func_801188B0(a);
            break;
        }
        break;
    case 2:
        if (a[3] == 8) {
            func_80119D94_inl(a);
        }
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void func_80119674(u8 *p)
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

void func_801196E4(u8 *a)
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

void func_80136848();
void func_80119764(u8 *p)
{
    *(s32 *)(p + 0x3C) = g_FileTableEntry10;
    f_StartActorTimedFrameSequence(p, D_8014CEF0, 6);
    p[0xD] = 1;
    *(s16 *)(p + 0x5C) = 0;
    p[0xB] = 0x10;
    *(s16 *)(p + 0x5A) = 0;
    p[0x47] = 0;
    p[8] = 0;
}

void func_801197C0(void *arg0) {
    f_AdvanceActorTimedFrameSequence();
    M2C_FIELD(arg0, s8 *, 1) = 1;
}

s32 func_801197EC(void *a0)
{
    u8 *r = f_AllocateActor(a0, 1, 3, 0x10);

    if (r) {
        *(void **)(r + 0x1C) = f_UpdateDonglinInteriorQuestObjectActor;
        r[3] = 0xF;
        r[0x28] |= 0x80;
    }
    return 1;
}

void func_8011983C(void *arg0) {
    M2C_FIELD(arg0, s8 *, 1) = 1;
    f_UpdateActorUnscaledModelTransforms();
    f_UpdatePickupBlinkRenderFlag(arg0, 1);
}

void func_80119874(u8 *a)
{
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
            break;
        }
        a[1] = 1;
        f_UpdateActorUnscaledModelTransforms(a);
        f_UpdatePickupBlinkRenderFlag(a, 1);
        break;
    case 2:
        func_80116E48(a);
        break;
    }
}

void func_80119938(u8 *p)
{
    f_InitializeSinglePartActorModel(p, 0xC, 0x26);
    *(s16 *)(p + 0x54) = 0;
    *(s16 *)(p + 0x56) = 0x800;
    *(s16 *)(p + 0x58) = 0;
}

void func_80119974(void *arg0) {
    M2C_FIELD(arg0, s8 *, 1) = 1;
    f_UpdateActorUnscaledModelTransforms();
}

void func_80120FB4();
void func_80119998(u8 *a)
{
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
        *(void **)(p + 0x1C) = func_80120FB4;
        p[3] = 0;
        p[0x28] |= 0x80;
        *(s16 *)(p + 0x2E) = *(s16 *)(a + 0x2E);
        *(s16 *)(p + 0x32) = *(s16 *)(a + 0x32);
        *(s16 *)(p + 0x36) = *(s16 *)(a + 0x36);
    }
}

#define P_7be1(p, o) (*(u8 **)((u8 *)(p) + (o)))
void func_80119A50(u8 *a) {
    switch (a[5]) {
    case 0:
        if (D_800BFA22 >= 0x19) {
            a[5] = 1;
            H(a, 0x4A) = 0;
        }
        break;
    case 1:
        W_d1fb(a, 0x30) -= H(a, 0x4A) << 8;
        H(a, 0x4A) += 0x100;
        if (H(a, 0x4A) > 0x1000) {
            H(a, 0x4A) = 0x1000;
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
}

void f_UpdateDonglinInteriorQuestObjectActor();
u8 *func_80119B20(void *a)
{
    u8 *r = f_AllocateActor(a, 0, 3, 0x10);

    if (r != NULL) {
        *(void **)(r + 0x1C) = f_UpdateDonglinInteriorQuestObjectActor;
        r[3] = 7;
    }
    return r;
}

void func_80119B64(u8 *a) {
    M2C_FIELD(a, void **, 0x3C) = g_FileTableEntry10_voidPtr;
    f_StartActorTimedFrameSequence(a, D_8014CEF0, 9);
    M2C_FIELD(a, s16 *, 0x5C) = 0;
    a[0xD] = 3;
    a[0xB] = 0x11;
    M2C_FIELD(a, s16 *, 0x7A) = 0x2800;
    M2C_FIELD(a, s16 *, 0x7C) = 0x2000;
    a[8] = 0x30;
    a[0x18] = a[0x19] = a[0x1A] = 0x40;
    M2C_FIELD(a, s16 *, 0x7E) = 0x2800;
    M2C_FIELD(a, s16 *, 0x5A) = 0;
    a[0x47] = 0;
    M2C_FIELD(a, s16 *, 0x60) = 150;
}

#define P_7be1(p, o) (*(u8 **)((u8 *)(p) + (o)))
void func_80119BF0(u8 *a) {
    u8 *b = P_7be1(a, 0x10);
    switch (a[5]) {
    case 0:
        if (b[0x5E] == 1) {
            a[5] = 1;
        }
        break;
    case 1:
        UH(a, 0x60) -= 10;
        UH(a, 0x7C) -= 0x200;
        a[0x18] += 0x10;
        a[0x19] += 0x10;
        a[0x1A] += 0x10;
        if (a[0x18] == 0) {
            a[4] = 3;
        }
        break;
    }
    UH(a, 0x2E) = UH(b, 0x2E);
    UH(a, 0x32) = UH(b, 0x32) - UH(a, 0x60);
    UH(a, 0x36) = UH(b, 0x36);
    a[1] = b[1];
    f_AdvanceActorTimedFrameSequence(a);
}

void func_80119CC0(u8 *a)
{
    s32 s;

    f_TestAndQueueActorForRenderWithYOffset(a, (s16)(D_1F8000E2 - M2C_FIELD(a, s16 *, 0x32)));
    s = a[5];
    switch (s) {
    case 0:
        if (func_80117290(a) != 0) {
            a[5]++;
        }
        break;
    case 1:
        if (func_801174BC(a) != 0) {
            a[5]++;
        }
        break;
    case 2:
        if (func_801176D4(a) != 0) {
            a[4] = s;
            a[5] = 0;
        }
        break;
    }
    f_UpdateActorScaledModelTransforms(a);
}

void func_80119D94(u8 *a)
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

void func_80119E88(u8 *p)
{
    if (g_EventMoreBlueForThePicture != 0xFF) {
        f_InitializeSinglePartActorModel(p, 0xC, 0x4C);
    } else {
        f_InitializeSinglePartActorModel(p, 0xC, 0x4D);
    }
    *(s16 *)(p + 0x56) = -0x244;
    f_UpdateActorUnscaledModelTransforms(p);
}

void func_80119EE8(void *arg0) {
    if ((g_GameState.pad1[0x62] != 0xFF) && (g_GameState.pad1[0x62] & 4)) {
        g_GameState.pad1[0x62] &= 0xFB;
        f_SetActorPartModel(M2C_FIELD(arg0, s32 *, 0xC0), 0xC, 0x4D);
    }
    f_TestAndQueueActorForRender(arg0);
}

u8 *f_SpawnDonglinSnowFireflyActor();
void func_80119F44(u8 *a) {
    s32 i;
    if (g_GameState.pad1[0xB0] == 0xFF) {
        if (g_GameState.pad1[0xB1] == 0xFF || g_GameState.itemCounts[0x50] != 0) {
            f_InitializeSinglePartActorModel(a, 0xC, 0x48);
            a[5] = 2;
        } else {
            f_InitializeSinglePartActorModel(a, 0xC, 0x49);
            a[5] = 1;
        }
    } else {
        f_InitializeSinglePartActorModel(a, 0xC, 0x48);
        a[5] = 0;
        for (i = 0; i < g_GameState.pad1[0x1B0]; i++) {
            if (i >= 0xA) break;
            f_SpawnDonglinSnowFireflyActor(a + 0x2C, 1, 0);
        }
    }
}

extern u16 g_TombaX_s8Array;
extern u16 g_TombaZ_s8Array;
void func_8011A024(u8 *p)
{
    switch (p[5]) {
    case 0:
        func_801178A4(p);
        break;
    case 1:
        func_80117AAC(p);
        break;
    case 2:
        break;
    }
    f_TestAndQueueActorForRender(p);
    f_UpdateActorUnscaledModelTransforms(p);
}

u8 *func_8011A08C(void *a0, u8 a1)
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

void func_8011A104(u8 *a)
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

void func_8011A1AC(u8 *a)
{
    u8 *o;

    a[1] = 1;
    o = *(u8 **)(a + 0x10);
    switch (a[5]) {
    case 0:
        U(a, 0x4A) += U(a, 0x50);
        if (H(a, 0x4A) > 0) {
            H(a, 0x50) = H(a, 0x50) >> 2;
            a[5]++;
        }
        W_d1fb(a, 0x30) += H(a, 0x4A) << 8;
        break;
    case 1:
        U(a, 0x4A) += U(a, 0x50);
        W_d1fb(a, 0x30) += H(a, 0x4A) << 8;
        if (W_d1fb(*(u8 **)(o + 0xDC), 0x30) - 0x3C < H(a, 0x32)) {
            a[5]++;
        }
        break;
    case 2:
        U(a, 0x2E) = U(*(u8 **)(o + 0xDC), 0x2C);
        U(a, 0x32) = U(*(u8 **)(o + 0xDC), 0x30) - 0xF;
        U(a, 0x36) = U(*(u8 **)(o + 0xDC), 0x34);
        break;
    }
}

void func_8011A2E8(u8 *p)
{
    f_InitializeSinglePartActorModel(p, 0xC, 0x47);
    p[0xD] |= 4;
    (*(u8 **)(p + 0xC0))[0x3F] = 0xF6;
    *(s16 *)(p + 0x2E) = 0x2380;
    *(s16 *)(p + 0x32) = -0xC76;
    *(s16 *)(p + 0x36) = 0x34D4;
}

void func_8011A344(void *arg0) {
    if (f_TestAndQueueActorForRender() != 0) {
        f_UpdateActorUnscaledModelTransforms(arg0);
    }
    if (g_GameState.pad1[0x162] == 6) {
        g_GameState.pad1[0x162] = 7;
        f_SpawnEffectTemplateInstances(M2C_FIELD(M2C_FIELD(arg0, void **, 0xC0), s32 *, 0x40), arg0 + 0x2C, 0x700, 0x24);
        f_PlaySoundEffect(0xC, 0, 0);
        M2C_FIELD(arg0, s8 *, 4) = 3;
    }
}

void func_8011A3C4(u8 *p)
{
    f_InitializeSinglePartActorModel(p, 0xC, 0x59);
    p[0xD] |= 4;
    (*(u8 **)(p + 0xC0))[0x3F] = 0x20;
    f_UpdateActorUnscaledModelTransforms(p);
}

void func_8011A410(u8 *a)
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

void func_8011A48C(u8 *p)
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

void func_8011A4F4(u8 *p)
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

void func_8011A8B8(u8 *a);
#define UH(p,o) (*(u16 *)((u8 *)(p) + (o)))
#define W_bd21(p,o) (*(s32 *)((u8 *)(p) + (o)))
void func_8011A564(u8 *a) {
    s32 r;
    switch (a[4]) {
    case 0:
        if (H(a,0x40) != 0) {
            H(a,0x40)--;
            break;
        }
        r = rand() & 3;
        if (a[3] == 0 && !(g_PurifiedAreas & 0x40)) {
            H(a,0x5C) = 0;
        } else {
            H(a,0x5C) = 0x75E7;
        }
        a[0xB] = 0x12;
        a[0xD] = 0;
        H(a,0x5A) = 0;
        a[8] = 0xC4;
        a[4]++;
        H(a,0x40) = (rand() & 0x1F) + 0x1E;
        H(a,0x60) = 1;
        f_ResolveActorAreaPlanePosition(a);
        f_ApplyAreaPlaneDirectionToActor(a);
        func_8011A8B8(a);
        W_bd21(a,0x3C) = g_FileTableEntry10;
        f_StartActorTimedFrameSequence(a, D_8014CEF0, r | 0xC);
        break;
    case 1:
        f_TestAndQueueActorForRender(a);
        H(a,0x40)--;
        if (a[1] == 0 || H(a,0x40) <= 0) {
            a[4] = 3;
            break;
        }
        W_bd21(a,0x2C) += H(a,0x44) * H(a,0x48);
        W_bd21(a,0x34) += H(a,0x44) * H(a,0x4C);
        H(a,0x32) += H(a,0x4A) >> 8;
        H(a,0x54) += H(a,0x4E);
        H(a,0x4A) += H(a,0x50);
        if (a[3] == 0) {
            if (H(a,0x4A) <= H(a,0x60)) {
                func_8011A8B8(a);
            }
        } else {
            if (H(a,0x4A) >= H(a,0x60)) {
                H(a,0x4A) = H(a,0x60);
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

extern void func_8011A564();
void func_8011A7A8(u8 *p, s32 kind)
{
    s32 n = (rand() & 3) + 2;
    u8 *a;
    s32 r;

    for (; n >= 0; n--) {
        a = (u8 *)f_AllocateActor(0, 0, 3, 0x11);
        if (a == 0) {
            break;
        }
        *(void (**)())(a + 0x1C) = func_8011A564;
        r = rand();
        H(a, 0x40) = n;
        a[3] = kind;
        if ((kind & 0xFF) == 1) {
            a[0x28] |= 0x80;
            H(a, 0x2E) = UH(p, 2);
            H(a, 0x32) = UH(p, 6) - (r & 0x3F);
            H(a, 0x36) = UH(p, 0xA) - (r & 0x3F);
        } else {
            H(a, 0x2E) = UH(p, 2);
            H(a, 0x32) = UH(p, 6) - (r & 0xF0);
            H(a, 0x36) = UH(p, 0xA) + (r & 0xF0);
        }
    }
}

void func_8011A8B8(u8 *a) {
    s16 r = rand();

    if (r & 1) {
        M2C_FIELD(a, s16 *, 0x44) = 0x800;
    } else {
        M2C_FIELD(a, s16 *, 0x44) = -0x800;
    }
    if (r & 2) {
        M2C_FIELD(a, s16 *, 0x4E) = 0x180;
    } else {
        M2C_FIELD(a, s16 *, 0x54) = 0;
        M2C_FIELD(a, s16 *, 0x4E) = 0;
    }
    M2C_FIELD(a, s16 *, 0x44) += r & 0x300;
    if (a[3] == 0) {
        M2C_FIELD(a, s16 *, 0x4A) = (r & 0x700) + 0x1000;
        M2C_FIELD(a, s16 *, 0x50) = (r & 0x30) - 0x100;
        M2C_FIELD(a, s16 *, 0x60) = -0x400 - (r & 0x70);
    } else {
        s16 k = -0xA00;

        M2C_FIELD(a, s16 *, 0x4A) = k - (r & 0x700);
        M2C_FIELD(a, s16 *, 0x50) = (r & 0x30) + 0xC0;
        M2C_FIELD(a, s16 *, 0x60) = 0x1000;
    }
}

#define SH(o) (*(s16 *)(a + (o)))
#define UH_1ff1(o) (*(u16 *)(a + (o)))
void func_8011A974(u8 *a) {
    u8 *p = *(u8 **)(a + 0x10);
    u8 *m;
    s16 *g;
    s32 dx, dy, dz;
    if (p[0x5E] != 0) {
        a[4] = 3;
        return;
    }
    if ((a[1] = p[1]) == 0) {
        f_TestAndQueueActorForRender(a);
    }
    if (a[1] == 0) {
        return;
    }
    g = g_Camera_s16Array;
    m = *(u8 **)(p + 0xC0) + 0x18;
    dx = g[0x14] >> 8;
    dy = g[0x15] >> 8;
    dz = g[0x16] >> 8;
    SH(0x60) = SH(0x66) = *(u16 *)(m + 0x14) - ((*(s16 *)(m + 2) * 3) >> 6);
    SH(0x62) = SH(0x68) = *(u16 *)(m + 0x18) - ((*(s16 *)(m + 8) * 3) >> 6);
    SH(0x64) = SH(0x6A) = *(u16 *)(m + 0x1C) - ((*(s16 *)(m + 0xE) * 3) >> 6);
    SH(0x6C) = SH(0x72) = *(u16 *)(p + 0x60);
    SH(0x6E) = SH(0x74) = *(u16 *)(p + 0x62);
    SH(0x70) = SH(0x76) = *(u16 *)(p + 0x64);
    SH(0x60) -= dx;
    SH(0x62) -= dy;
    SH(0x64) -= dz;
    SH(0x66) += dx;
    SH(0x68) += dy;
    SH(0x6A) += dz;
    SH(0x6C) -= dx;
    SH(0x6E) -= dy;
    SH(0x70) -= dz;
    SH(0x72) += dx;
    SH(0x74) += dy;
    SH(0x76) += dz;
}

/* func_8011AD3C, inlined */
static inline void func_8011AD3C_inl(void *arg0) {
    u8 temp_v0;
    void *temp_v1;

    temp_v1 = M2C_FIELD(arg0, void **, 0x10);
    temp_v0 = M2C_FIELD(temp_v1, u8 *, 1);
    M2C_FIELD(arg0, u8 *, 1) = temp_v0;
    if (temp_v0 & 0xFF) {
        M2C_FIELD(arg0, u16 *, 0x60) = (u16) M2C_FIELD(temp_v1, u16 *, 0x2E);
        M2C_FIELD(arg0, u16 *, 0x62) = (u16) M2C_FIELD(temp_v1, u16 *, 0x32);
        M2C_FIELD(arg0, s16 *, 0x64) = (s16) (M2C_FIELD(temp_v1, u16 *, 0x36) - 4);
        M2C_FIELD(arg0, u16 *, 0x66) = (u16) M2C_FIELD(temp_v1, u16 *, 0x2E);
        M2C_FIELD(arg0, u16 *, 0x68) = (u16) M2C_FIELD(temp_v1, u16 *, 0x32);
        M2C_FIELD(arg0, s16 *, 0x6A) = (s16) (M2C_FIELD(temp_v1, u16 *, 0x36) + 4);
        M2C_FIELD(arg0, u16 *, 0x6C) = (u16) M2C_FIELD(temp_v1, u16 *, 0x6A);
        M2C_FIELD(arg0, u16 *, 0x6E) = (u16) M2C_FIELD(temp_v1, u16 *, 0x6C);
        M2C_FIELD(arg0, s16 *, 0x70) = (s16) (M2C_FIELD(temp_v1, u16 *, 0x6E) - 4);
        M2C_FIELD(arg0, u16 *, 0x72) = (u16) M2C_FIELD(temp_v1, u16 *, 0x6A);
        M2C_FIELD(arg0, u16 *, 0x74) = (u16) M2C_FIELD(temp_v1, u16 *, 0x6C);
        M2C_FIELD(arg0, s16 *, 0x76) = (s16) (M2C_FIELD(temp_v1, u16 *, 0x6E) + 4);
    }
}
void func_8011AB30(u8 *a)
{
    switch (a[4]) {
    case 0:
        a[0xB] = 0x14;
        a[4]++;
        break;
    case 1:
        switch (a[3]) {
        case 0:
            func_8011A974(a);
            break;
        case 1:
            func_8011AD3C_inl(a);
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

void func_8011AB30();
u8 *func_8011AC9C(void *parent)
{
    u8 *p = f_AllocateActor(0, 0, 3, 0x18);

    if (p != NULL) {
    *(void **)(p + 0x1C) = func_8011AB30;
    p[3] = 0;
    *(void **)(p + 0x10) = parent;
    *(s32 *)(p + 0x3C) = g_FileTableEntry10;
    f_StartActorTimedFrameSequence(p, D_8014CEF0, 7);
    p[0xD] = 0;
    *(s16 *)(p + 0x5C) = 0;
    *(s16 *)(p + 0x5A) = 0;
    p[0x47] = 0;
    p[8] = 0;
        return p;
    }
    return NULL;
}

s32 func_8011AD34(void) {
    return 0;
}

void func_8011AD3C(void *arg0) {
    u8 temp_v0;
    void *temp_v1;

    temp_v1 = M2C_FIELD(arg0, void **, 0x10);
    temp_v0 = M2C_FIELD(temp_v1, u8 *, 1);
    M2C_FIELD(arg0, u8 *, 1) = temp_v0;
    if (temp_v0 & 0xFF) {
        M2C_FIELD(arg0, u16 *, 0x60) = (u16) M2C_FIELD(temp_v1, u16 *, 0x2E);
        M2C_FIELD(arg0, u16 *, 0x62) = (u16) M2C_FIELD(temp_v1, u16 *, 0x32);
        M2C_FIELD(arg0, s16 *, 0x64) = (s16) (M2C_FIELD(temp_v1, u16 *, 0x36) - 4);
        M2C_FIELD(arg0, u16 *, 0x66) = (u16) M2C_FIELD(temp_v1, u16 *, 0x2E);
        M2C_FIELD(arg0, u16 *, 0x68) = (u16) M2C_FIELD(temp_v1, u16 *, 0x32);
        M2C_FIELD(arg0, s16 *, 0x6A) = (s16) (M2C_FIELD(temp_v1, u16 *, 0x36) + 4);
        M2C_FIELD(arg0, u16 *, 0x6C) = (u16) M2C_FIELD(temp_v1, u16 *, 0x6A);
        M2C_FIELD(arg0, u16 *, 0x6E) = (u16) M2C_FIELD(temp_v1, u16 *, 0x6C);
        M2C_FIELD(arg0, s16 *, 0x70) = (s16) (M2C_FIELD(temp_v1, u16 *, 0x6E) - 4);
        M2C_FIELD(arg0, u16 *, 0x72) = (u16) M2C_FIELD(temp_v1, u16 *, 0x6A);
        M2C_FIELD(arg0, u16 *, 0x74) = (u16) M2C_FIELD(temp_v1, u16 *, 0x6C);
        M2C_FIELD(arg0, s16 *, 0x76) = (s16) (M2C_FIELD(temp_v1, u16 *, 0x6E) + 4);
    }
}

extern u8 D_800BFA1C;
extern u16 D_80144E10[][3];
void f_UpdateSpiritsEyeQuestActor();
/* Allocates one of the three captured Forest Entrance ghost quest actors. An uncaught ghost starts at its
 * source actor and enters the Spirit's Eye sequence; an already-caught ghost starts at its indexed fixed
 * position for scene restoration or the Treasure House guard encounter. Completed guard-damage stages are
 * suppressed. */
u8 *f_SpawnCapturedForestGhostQuestActor(u8 *a, s32 k) {
    u8 *g = (u8 *)&g_GameState;
    s32 flags = g[0x1A4];
    s32 done = (flags >> k) & 1;
    u8 *p;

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
        W_d1fb(p, 0x1C) = (s32)f_UpdateSpiritsEyeQuestActor;
        p[3] = k;
        if (!done) {
            UH(p, 0x2E) = UH(a, 0x2E);
            UH(p, 0x32) = UH(a, 0x32);
            UH(p, 0x36) = UH(a, 0x36);
            p[0x5E] = 0;
        } else {
            UH(p, 0x2E) = D_80144E10[k][0];
            UH(p, 0x32) = D_80144E10[k][1];
            UH(p, 0x36) = D_80144E10[k][2];
            p[0x5E] = 1;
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
        H(a, 0x44) = -0x3000;
        H(a, 0x40) = 0x28;
        H(a, 0x60) = UH(a, 0x2E);
        H(a, 0x62) = UH(a, 0x32);
        H(a, 0x64) = UH(a, 0x36);
        dy = D_80144E10_EyeVecArray[a[3]].y - H(a, 0x32);
        H(a, 0x4A) = (dy << 8) / (dy / (-H(a, 0x44) >> 8) + 1);
    case 1:
        tbl = D_80144E10_EyeVecArray;
        if (H(a, 0x32) < tbl[a[3]].y) {
            W_d1fb(a, 0x30) += H(a, 0x4A) << 8;
        }
        W_d1fb(a, 0x2C) += H(a, 0x44) * H(a, 0x48);
        W_d1fb(a, 0x34) += H(a, 0x44) * H(a, 0x4C);
        f_ResolveActorAreaPlanePosition(a);
        f_ApplyAreaPlaneDirectionToActor(a);
        if (--H(a, 0x40) == 0) {
            s32 dz;
            u8 *p;
            p = g_CameraState_u8Array;
            p[0x64] = 2;
            H(p, 0x6E) = 0x80;
            H(p, 0x70) = -0x140;
            H(p, 0x6C) = D_801003F8 * 5;
            H(p, 0x3A) = tbl[a[3]].x;
            H(p, 0x3E) = tbl[a[3]].y + 0x64;
            H(p, 0x42) = tbl[a[3]].z;
            H(a, 0x2E) = 0x47EA;
            H(a, 0x32) = -0x9B9;
            a[5]++;
            H(a, 0x36) = 0x266A;
            { EyeVec *e = &tbl[a[3]];
            dy = e->y - H(a, 0x32);
            dx = e->x - H(a, 0x2E);
            dz = e->z - H(a, 0x36);
            if (a[3] == 0) { H(a, 0x40) = 0x5A; } else if (a[3] == 1) { H(a, 0x40) = 0x1E; } else { H(a, 0x40) = 0x5A; } }
            H(a, 0x48) = (dx << 8) / H(a, 0x40);
            H(a, 0x4A) = (dy << 8) / H(a, 0x40);
            H(a, 0x4C) = (dz << 8) / H(a, 0x40);
        } else {
            f_SetCameraFocusPosition(a + 0x2C);
        }
        break;
    case 2:
        W_d1fb(a, 0x2C) += H(a, 0x48) << 8;
        W_d1fb(a, 0x30) += H(a, 0x4A) << 8;
        W_d1fb(a, 0x34) += H(a, 0x4C) << 8;
        if (--H(a, 0x40) == 0) {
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
        if (W_d1fb(st, 0x4C) == 0) {
            a[5] = 0;
            a[0x5E] = 1;
            g_ScriptedInteractionMode = 0;
            st[0x39] = 0;
            f_UpdateCameraFollowTomba();
            g_CameraState_mode_u8 = 0;
        } else if (W_d1fb(st, 0x4C) == 0xFF) {
            a[5] = 0;
            a[0x5E] = 2;
        }
        break;
    }
}

extern u8 *D_800BF860;
static inline void SetOrbitMove(u8 *a, s32 x, s32 y, s32 z, s16 n) {
    H(a, 0x40) = n;
    H(a, 0x48) = (x << 8) / n;
    H(a, 0x4A) = (y << 8) / H(a, 0x40);
    H(a, 0x4C) = (z << 8) / H(a, 0x40);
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
        x = H(g, 0x2E) - H(a, 0x2E);
        z = H(g, 0x36) - H(a, 0x36);
        { s32 ty = H(a, 0x32) + 0x104;
        y = H(g, 0x32) - ty; }
        H(a, 0x4E) = a[3] * 0x560;
        x += (rsin(H(a, 0x4E)) * 0xA0) >> 12;
        z += (rcos(H(a, 0x4E)) * 0xA0) >> 12;
        SetOrbitMove(a, x, y, z, 0x1E);
        break;
    case 1:
        W_d1fb(a, 0x2C) += H(a, 0x48) << 8;
        W_d1fb(a, 0x30) += H(a, 0x4A) << 8;
        W_d1fb(a, 0x34) += H(a, 0x4C) << 8;
        if (--H(a, 0x40) == 0) {
            a[5]++;
        }
        break;
    case 2:
        U(a, 0x4E) = (U(a, 0x4E) + 0x40) & 0xFFF;
        U(a, 0x32) = U(g, 0x32) - 0x104;
        U(a, 0x2E) = U(g, 0x2E);
        U(a, 0x36) = U(g, 0x36);
        W_d1fb(a, 0x2C) += (rsin(H(a, 0x4E)) * 0xA0) << 4;
        W_d1fb(a, 0x34) += (rcos(H(a, 0x4E)) * 0xA0) << 4;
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
void f_UpdateSpiritsEyeQuestActor(u8 *a)
{
    u8 *r;

    switch (a[4]) {
    case 0:
        a[4] = 1;
        a[0xB] = 0x10;
        r = f_SpawnTransientEffect(0x707, 0);
        if (r != 0) {
            *(u8 **)(r + 0x10) = a;
            *(u8 **)(a + 0x10) = r;
        }
        if (g_EventPutInTheSpiritsEye == 0xFF) {
            a[0x5E] = 2;
            do {
                f_UpdateCapturedForestGhostGuardOrbit(a);
            } while (a[5] != 2);
        }
        break;
    case 1:
        switch (a[0x5E]) {
        case 0:
            f_RunCapturedForestGhostSpiritsEyeInsertion(a);
            break;
        case 1:
            if (D_800BF854 == 0xFF) {
                a[5] = 0;
                a[0x5E] = 2;
                if (a[3] == 0) {
                    f_PlaySoundEffect(0x94, -10, -30);
                }
            }
            break;
        case 2:
            f_UpdateCapturedForestGhostGuardOrbit(a);
            break;
        }
        f_TestAndQueueActorForRender(a);
        break;
    case 2:
        (*(u8 **)(a + 0x10))[4] = 2;
        (*(u8 **)(a + 0x10))[5] = 0;
        (*(u8 **)(a + 0x10))[6] = 0;
        a[4] = 3;
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void func_8011B90C(void *arg0) {
    if (D_800BF854 == 0xFF) {
        M2C_FIELD(arg0, s8 *, 5) = 0;
        M2C_FIELD(arg0, s8 *, 0x5E) = 2;
        if (M2C_FIELD(arg0, u8 *, 3) == 0) {
            f_PlaySoundEffect(0x94, -0xA, -0x1E);
        }
    }
}

typedef struct { u8 pad[0xC0]; u8 *parts[16]; } AB958;
#define PT(a, i) (((AB958 *)(a))->parts[i])
extern u8 g_ScratchMatrix0_u8Array[];
extern u8 g_ScratchMatrix1_u8Array_2[];
extern s16 D_80144E94[];
void func_8011B958(u8 *a)
{
    s32 i;
    s16 k;
    u8 *a_p = a;

    RotMatrix_gte(a_p + 0x54, a_p + 0x98);
    for (i = 0; i < a_p[8]; i++) {
        k = H(PT(a_p, i), 6);
        if (k == -1) {
            RotMatrix_gte(PT(a_p, i) + 8, g_ScratchMatrix0_u8Array);
            MulMatrix0(a_p + 0x98, g_ScratchMatrix0_u8Array, PT(a_p, i) + 0x18);
            ApplyRotMatrix(PT(a_p, i), PT(a_p, i) + 0x2C);
            W_d1fb(PT(a_p, i), 0x2C) += H(a_p, 0x2E);
            W_d1fb(PT(a_p, i), 0x30) += H(a_p, 0x32);
            W_d1fb(PT(a_p, i), 0x34) += H(a_p, 0x36);
        } else {
            if ((u32)(i - 2) < 2) {
                RotMatrix_gte(PT(a_p, i) + 8, g_ScratchMatrix0_u8Array);
                f_SetIdentityMatrix(g_ScratchMatrix1_u8Array_2);
                RotMatrixZ(H(*(u8 **)(a_p + 0xC4), 0xC), g_ScratchMatrix1_u8Array_2);
                RotMatrixY(H(a_p, 0x56), g_ScratchMatrix1_u8Array_2);
                MulMatrix0(g_ScratchMatrix1_u8Array_2, g_ScratchMatrix0_u8Array, PT(a_p, i) + 0x18);
                ApplyMatrix(PT(a_p, k) + 0x18, PT(a_p, i), PT(a_p, i) + 0x2C);
            } else {
                f_SetIdentityMatrix(g_ScratchMatrix0_u8Array);
                RotMatrixZYX(PT(a_p, i) + 8, g_ScratchMatrix0_u8Array);
                MulMatrix0(PT(a_p, k) + 0x18, g_ScratchMatrix0_u8Array, PT(a_p, i) + 0x18);
                ApplyRotMatrix(PT(a_p, i), PT(a_p, i) + 0x2C);
            }
            W_d1fb(PT(a_p, i), 0x2C) += W_d1fb(PT(a_p, k), 0x2C);
            W_d1fb(PT(a_p, i), 0x30) += W_d1fb(PT(a_p, k), 0x30);
            W_d1fb(PT(a_p, i), 0x34) += W_d1fb(PT(a_p, k), 0x34);
        }
    }
    switch (a_p[3]) {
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
    W_d1fb(*(u8 **)(a_p + 0xC8), 0x2C) = D_80144E94[i];
    W_d1fb(*(u8 **)(a_p + 0xCC), 0x2C) = D_80144E94[i + 1];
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
void func_8011BC18(u8 *a)
{
    s32 i;
    u8 *base;
    u8 *q;
    s32 *tab;

    for (i = 0; i < 2; i++) {
        H(a, 0x60 + i * 2) = D_80144E84[a[3]][i];
    }
    a[0] = 1;
    a[4]++;
    base = g_FileTableEntry18;
    a[0xD] = 4;
    a[0xB] = 0;
    a[9] = 0;
    a[8] = 9;
    tab = (s32 *)(base + 4);
    for (i = 0; i < a[8]; i++) {
        q = f_AllocateActorModelPart();
        if (q == NULL) {
            a[4] = 3;
            return;
        }
        PT_d090(a, i) = q;
        H(q, 6) = D_80144E28[i].v[0];
        H(PT_d090(a, i), 0) = D_80144E28[i].v[1];
        H(PT_d090(a, i), 2) = D_80144E28[i].v[2];
        H(PT_d090(a, i), 4) = D_80144E28[i].v[3];
        H(PT_d090(a, i), 8) = 0;
        if (i == 3) {
            H(PT_d090(a, 3), 0xA) = 0x800;
        } else {
            H(PT_d090(a, i), 0xA) = 0;
        }
        H(PT_d090(a, i), 0xC) = 0;
        W_d1fb(PT_d090(a, i), 0x40) = (s32)(base + tab[D_80144E28[i].idx]);
        a[9]++;
    }
    H(a, 0x80) = 0x64;
    H(a, 0x82) = 0xC8;
    H(a, 0x84) = 0x7D;
    H(a, 0x86) = 0xFA;
    H(a, 0x6A) = 0x2A0;
    switch (a[3]) {
    case 0:
        H(a, 0x70) = -0x111;
        D_1F80024C = a;
        f_SpawnAreaIndexedPersistentPickupOnce(a, 1);
        break;
    case 2:
        H(a, 0x70) = -0x111;
        D_1F800248 = a;
        f_SpawnAreaIndexedPersistentPickupOnce(a, 2);
        break;
    case 1:
        H(a, 0x70) = -0x5B;
        f_SpawnAreaIndexedPersistentPickupOnce(a, 3);
        break;
    case 3:
        H(a, 0x70) = 0x111;
        D_1F800240 = a;
        break;
    }
    H(PT_d090(a, 1), 0xA) = H(a, 0x70);
    if ((D_800BF9CE >> a[3]) & 1) {
        H(a, 0x68) = 1;
        H(PT_d090(a, 1), 8) = H(a, 0x62);
        H(PT_d090(a, 5), 0xA) = -0x400;
        H(PT_d090(a, 7), 8) = (s16)U(a, 0x62) >> 1;
        H(PT_d090(a, 8), 8) = -H(a, 0x62) >> 1;
        PT_d090(a, 8)[0x3E] = 1;
    } else {
        H(a, 0x68) = 0;
        H(PT_d090(a, 1), 8) = H(a, 0x60) & 0xFFF;
        H(PT_d090(a, 5), 0xA) = 0x400;
        H(PT_d090(a, 7), 8) = (s16)U(a, 0x60) >> 1;
        H(PT_d090(a, 8), 8) = -H(a, 0x60) >> 1;
        PT_d090(a, 8)[0x3E] = 0;
    }
    func_8011CEDC(a);
    func_8011B958(a);
    a[0x29] = 0;
    a[0x2B] = 0;
    H(a, 0x72) = 0;
    H(a, 0x74) = 0;
    PT_d090(a, 6)[0x3E] = 0;
}

#define HU(p, o) (*(u16 *)((u8 *)(p) + (o)))
#define W_5ed0(p, o) (*(u8 **)((u8 *)(p) + (o)))
extern s32 D_80144E24;
extern s16 g_Tomba_health;
extern void f_PlaySoundEffect();
s32 func_8011C848(u8 *a, s32 m);
void func_8011CEDC(u8 *a);
#define CLAMP48() \
    H(a, 0x48) += H(a, 0x4E); \
    if (H(a, 0x48) > 0x1600) { H(a, 0x48) = 0x1600; } \
    else if (H(a, 0x48) < -0x1600) { H(a, 0x48) = -0x1600; }
void func_8011BF84(u8 *a)
{
    u8 *g = g_Tomba;
    s32 r;
    s16 ang;
    s16 old;
    s16 d;
    s8 hit = 0;

    if (g[0x61] == 0x31 || g[0x61] == 0x41 || D_800BF841 != 0) {
        return;
    }
    ang = H(W_5ed0(a, 0xC4), 8);
    if (ang > 0x800) {
        ang |= 0xF000;
    }
    old = ang;
    switch (a[6]) {
    case 0:
        if (a[1] != 0 && D_80144E24 == 0) {
            r = 1;
            if (ang == H(a, 0x60)) {
                if (((a[0x29] & 4) && H(a, 0x44) < 0) || (a[0x29] & 0x80)) {
                    r = 0;
                }
            } else if (ang == H(a, 0x62)) {
                if (a[0x29] & 4) {
                    if (H(a, 0x44) > 0) {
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
    case 1:
        r = func_8011C848(a, 1);
        if (r == 0) {
            d = H(a, 0x48) + H(a, 0x4E);
            if (H(a, 0x4E) * d >= 0) {
                s32 q;
                a[5] = 0;
                a[6] = 0;
                q = D_80144E24;
                H(a, 0x48) = 0;
                H(a, 0x4E) = 0;
                if (q != 0) {
                    f_StopSoundEffectHandle(q);
                    D_80144E24 = 0;
                }
                break;
            }
        } else if (r == 1 && !(g[0x145] & 1)) {
            d = (rsin(ang) * -H(W_5ed0(a, 0xC8), 4)) >> 12;
            hit = 1;
        }
        CLAMP48();
        ang += (s16)HU(a, 0x48) >> 8;
        if (ang < H(a, 0x60) || H(a, 0x62) < ang) {
            if (a[1] != 0 && old != H(a, 0x60) && old != H(a, 0x62)) {
                f_StopSoundEffectHandle(D_80144E24);
                D_80144E24 = 0;
            }
            if (ang < 0) {
                ang = H(a, 0x60);
                if (a[0x29] != 0 && H(a, 0x48) < -0xA00) {
                    H(a, 0x48) = 0xA00;
                    H(a, 0x4E) = -0x200;
                    a[0x5E] = 1;
                    a[6]++;
                    if (g_Tomba_health != 0) {
                        u8 *gs = (u8 *)&g_GameState;
 gs[0x15E] &= ~(1 << a[3]);
                    }
                    break;
                }
                H(a, 0x48) = 0;
                H(a, 0x4E) = 0;
                if (r == 0) {
                    a[5] = 0;
                    a[6] = 0;
                }
            } else if (ang > 0) {
                ang = H(a, 0x62);
                if (a[0x29] != 0 && H(a, 0x48) > 0xA00) {
                    H(a, 0x48) = -0xA00;
                    H(a, 0x4E) = 0x200;
                    a[0x5E] = 1;
                    a[6]++;
                    if (g_Tomba_health != 0) {
                        u8 *gs = (u8 *)&g_GameState;
 gs[0x15E] |= 1 << a[3];
                    }
                    break;
                }
                H(a, 0x48) = 0;
                H(a, 0x4E) = 0;
                if (r == 0) {
                    a[5] = 0;
                    a[6] = 0;
                }
            }
        }
        break;
    case 2:
        if (func_8011C848(a, 0) == 1 && !(g[0x145] & 1)) {
            d = (rsin(ang) * -H(W_5ed0(a, 0xC8), 4)) >> 12;
            hit = 1;
        }
        CLAMP48();
        {
            r = ang;
            ang += (s16)HU(a, 0x48) >> 8;
            if (r * ang <= 0) {
                a[6] = 1;
            }
        }
        if (ang < H(a, 0x60) || H(a, 0x62) < ang) {
            if (ang < 0) {
                ang = H(a, 0x60);
                W_5ed0(a, 0xE0)[0x3E] = 0;
            } else if (ang > 0) {
                ang = H(a, 0x62);
                W_5ed0(a, 0xE0)[0x3E] = 1;
            }
            H(a, 0x48) = 0;
            H(a, 0x4E) = 0;
            H(a, 0x72) = 1;
            H(a, 0x74) = 1;
            a[5] = 0;
            a[6] = 0;
            a[0x5E] = 0;
        }
        break;
    }
    H(W_5ed0(a, 0xC4), 8) = ang & 0xFFF;
    H(W_5ed0(a, 0xDC), 8) = ang >> 1;
    if (H(a, 0x68) != 0) {
        H(W_5ed0(a, 0xE0), 8) = (-ang >> 1) + 0x800;
    } else {
        H(W_5ed0(a, 0xE0), 8) = -ang >> 1;
    }
    func_8011CEDC(a);
    if (hit) {
        s16 e = ((rsin(ang) * -H(W_5ed0(a, 0xC8), 4)) >> 12) - d;
        if (e < 0) {
            u8 *p = g_Tomba;
            H(p, 0x32) -= e;
        } else {
            u8 *p2 = g_Tomba;
            H(p2, 0x32) += e;
        }
    }
    func_8011C974(a);
}

#define H_f12c(p, o) (*(s16 *)((u8 *)(p) + (o)))
#define H_f12c(p, o) (*(s16 *)((u8 *)(p) + (o)))
#define H_f12c(p, o) (*(s16 *)((u8 *)(p) + (o)))
void func_8011C614(AreaPartsOwner *a)
{
    u8 v;
    u8 f;
    u8 *p;

    switch (a->pad[6]) {
    case 0:
        f = a->pad[0x47];
        if (f & 0x40) {
            H_f12c(a->parts[1], 0x12) = 0x20;
            H_f12c(a, 0x40) = 0x20;
        } else if (f & 0x80) {
            H_f12c(a->parts[1], 0x12) = 0x60;
            H_f12c(a, 0x40) = 0x60;
        } else {
            H_f12c(a->parts[1], 0x12) = 0x40;
            H_f12c(a, 0x40) = 0x40;
        }
        if (f_TestWrappedAngleSide(a->pad[0x46] << 4, H_f12c(a->parts[H_f12c(a, 0x6C)], 0xA), 0) != 0) {
            H_f12c(a->parts[1], 0x12) = -H_f12c(a->parts[1], 0x12);
        }
        a->pad[0x5E] = 4;
        a->pad[6]++;
        break;
    case 1:
        H_f12c(a->parts[1], 0xA) += U(a->parts[1], 0x12);
        {
        u8 *p = a->parts[1];
        if (H_f12c(p, 0xA) > H_f12c(a, 0x70) + H_f12c(a, 0x40) || H_f12c(p, 0xA) < H_f12c(a, 0x70) - H_f12c(a, 0x40)) {
            if (H_f12c(p, 0x12) > 0) {
                H_f12c(p, 0xA) = U(a, 0x70) + U(a, 0x40);
            } else {
                H_f12c(p, 0xA) = U(a, 0x70) - U(a, 0x40);
            }
            H_f12c(a->parts[1], 0x12) = -H_f12c(a->parts[1], 0x12);
            H_f12c(a, 0x40) -= 0x10;
            if (H_f12c(a, 0x40) <= 0) {
                H_f12c(a, 0x40) = 10;
                a->pad[0x5E] = 0;
                a->pad[6]++;
            }
        }
        }
        break;
    case 2:
        p = a->parts[1];
        if (H_f12c(a, 0x70) < H_f12c(p, 0xA)) {
            H_f12c(p, 0xA) = U(p, 0xA) - 8;
        } else {
            H_f12c(p, 0xA) = U(p, 0xA) + 8;
        }
        if (--H_f12c(a, 0x40) == 0) {
            H_f12c(a->parts[1], 0xA) = U(a, 0x70);
            a->pad[5] = 0;
            a->pad[6] = 0;
            H_f12c(a, 0x48) = 0;
            H_f12c(a, 0x4E) = 0;
        }
        break;
    }
    if (func_8011C974(a) != 0) {
        H_f12c(a->parts[1], 0xA) = U(a, 0x70);
    }
}

#define H_f12c(p, o) (*(s16 *)((u8 *)(p) + (o)))
#define H_f12c(p, o) (*(s16 *)((u8 *)(p) + (o)))
#define H_f12c(p, o) (*(s16 *)((u8 *)(p) + (o)))
s32 func_8011C848(u8 *a, s32 m)
{
    u8 f;

    if (H_f12c(a, 0x72) != 0) {
        return 0;
    }
    f = a[0x29];

    if (f & 1) {
        if (f & 0x80) {
            if (m != 0) {
                H_f12c(a, 0x4E) = -0x100;
            }
            if (H_f12c(a, 0x48) >= 0) {
                goto ret2;
            }
            return 1;
        } else {
            if (m != 0) {
                H_f12c(a, 0x4E) = 0x100;
            }
            if (H_f12c(a, 0x48) <= 0) {
                goto ret2;
            }
            return 1;
        }
    }
    if (f & 4) {
        if (m != 0) {
            H_f12c(a, 0x4E) = (H_f12c(a, 0x44) << 7) / H_f12c(a, 0x6A);
        }
        if (H_f12c(a, 0x44) * H_f12c(a, 0x48) <= 0) {
            goto ret2;
        }
        return 1;
    }
    if (m != 0) {
        if (H_f12c(a, 0x48) > 0) {
            H_f12c(a, 0x4E) = -0x80;
        } else if (H_f12c(a, 0x48) < 0) {
            H_f12c(a, 0x4E) = 0x80;
        }
    }
    return 0;
ret2:
    return 2;
}

s32 func_8011C974(u8 *a)
{
    s16 f; s32 g;

    if (a[0x2B] != 0) {
    *(s16 *)(a + 0x6C) = a[0x2B];
    f = a[0x47];
    a[0x2B] = 0;
    if (f & 4) {
        a[5] = 2;
        a[6] = 0;
    } else {
        if (*(s16 *)(a + 0x72) != 0) {
            return 0;
        }
        if (!(f & 1)) {
            if (*(s16 *)(a + 0x6C) == 2) {
                *(s16 *)(a + 0x48) = -0x2000;
                *(s16 *)(a + 0x4E) = 0x80;
            } else {
                *(s16 *)(a + 0x48) = 0x2000;
                *(s16 *)(a + 0x4E) = -0x80;
            }
            g = *(s16 *)(*(u8 **)(a + 0xC4) + 8); a[5] = 1; a[6] = 1; __asm__ volatile("" :: "r"(g));
        }
    }
    return 1;
    }
    return 0;
}

typedef struct { u8 pad[0xC0]; u8 *s[8]; } AS8011CA24;
typedef struct { s16 x, y, z, pad; } SV8011CA24;
extern u8 g_Tomba_zone;
s32 func_8011CA24(u8 *a)
{
    SV8011CA24 v[3];
    s32 i;
    SV8011CA24 *w;

    if (g_SeesawMovementAxis != 0 && D_1F800184_u8Ptr == a) {
        return 1;
    }
    if ((u32)(g_Tomba_zone - 1) < 0xD) {
        return 0;
    }
    for (i = 0; i < 3; i++) {
        w = i + v;
        w->x = UH(((AS8011CA24 *)a)->s[i + 1], 0x2C) - UH(a, 0x2E);
        w->y = UH(((AS8011CA24 *)a)->s[i + 1], 0x30) - UH(a, 0x32);
        w->z = UH(((AS8011CA24 *)a)->s[i + 1], 0x34) - UH(a, 0x36);
    }
    if (f_TestActorVisibilityWithXYZOffset(a, v[0].x, v[0].y, v[0].z) || f_TestActorVisibilityWithXYZOffset(a, v[1].x, v[1].y, v[1].z) || f_TestActorVisibilityWithXYZOffset(a, v[2].x, v[2].y, v[2].z)) {
        return 1;
    }
    return 0;
}

#define H_d43e(o) (*(s16 *)(a + (o)))
#define P_5c5d(o) (*(u8 **)(a + (o)))
#define HP(p, o) (*(s16 *)((p) + (o)))
void func_8011CB44(u8 *a)
{
    u8 *m;
    u8 *n;
    s32 v;

    switch (H_d43e(0x74)) {
    case 1:
        if (H_d43e(0x68) == P_5c5d(0xE0)[0x3E]) {
            HP(P_5c5d(0xE0), 0x10) = 0;
        } else if (H_d43e(0x68) != 0) {
            HP(P_5c5d(0xE0), 0x10) = -0x100;
        } else {
            HP(P_5c5d(0xE0), 0x10) = 0x100;
        }
        H_d43e(0x68) = P_5c5d(0xE0)[0x3E];
        if (HP(P_5c5d(0xD4), 0xA) > 0) {
            HP(P_5c5d(0xD4), 0x12) = -0x80;
        } else {
            HP(P_5c5d(0xD4), 0x12) = 0x80;
        }
        HP(P_5c5d(0xD0), 0x14) = -0x80;
        H_d43e(0x42) = 8;
        H_d43e(0x74)++;
        f_PlaySoundEffect(0x8A, 0, 0);
        break;
    case 2:
        HP(P_5c5d(0xE0), 8) += HP(P_5c5d(0xE0), 0x10);
    case 4:
        HP(P_5c5d(0xD0), 0xC) += HP(P_5c5d(0xD0), 0x14);
        HP(P_5c5d(0xD4), 0xA) += HP(P_5c5d(0xD4), 0x12);
        if (--H_d43e(0x42) == 0) {
            H_d43e(0x72) = 2;
            H_d43e(0x74)++;
        }
        break;
    case 3:
        if (P_5c5d(0xD8)[0x3E] != 0) {
            if (P_5c5d(0xD8)[0x3E] & 1) {
                HP(P_5c5d(0xD4), 0x12) = 0x80;
            } else {
                HP(P_5c5d(0xD4), 0x12) = -0x80;
            }
            HP(P_5c5d(0xD0), 0x14) = 0x80;
            H_d43e(0x42) = 8;
            H_d43e(0x72) = 1;
            H_d43e(0x74)++;
            f_PlaySoundEffect(0x8A, 0, 0);
        }
        break;
    case 5:
        H_d43e(0x72) = 0;
        H_d43e(0x74) = 0;
        break;
    }
    P_5c5d(0xD8)[0x3E] = 0;
}

void func_8011CD34(u8 *a) {
    switch (a[4]) {
    case 0:
        func_8011BC18(a);
        break;
    case 1:
        if (func_8011CA24(a) != 0) {
            a[1] = 1;
            f_QueueClass4ActorForRender(a);
        }
        switch (a[5]) {
        case 0:
            func_8011CE70(a);
            break;
        case 1:
            if (g_ScriptedInteractionMode == 0) {
                func_8011BF84(a);
            }
            break;
        case 2:
            func_8011C614(a);
            break;
        }
        func_8011CB44(a);
        if (a[1] != 0) {
            func_8011B958(a);
        }
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

s32 func_8011CE70(s32 arg0) {
    if (M2C_FIELD(arg0, u8 *, 6) == 0) {
        func_8011CEDC(arg0);
        M2C_FIELD(arg0, u8 *, 6) = (u8) (M2C_FIELD(arg0, u8 *, 6) + 1);
    }
    if (func_8011C848(arg0, 1) != 0) {
        M2C_FIELD(arg0, s8 *, 5) = 1;
        M2C_FIELD(arg0, u8 *, 6) = 0U;
    }
    return func_8011C974(arg0);
}

extern u8 *f_SpawnAreaIndexedPersistentPickupOnce();
extern void f_HandleLaunchedTownActorChild();
extern void f_SetEffectRenderTransform();
void func_8011CEDC(u8 *a)
{
    s32 q;
    s32 k;

    q = rcos(H_f12c(P_7be1(a, 0xC4), 8));
    k = H_f12c(a, 0x6A) << 12;
    q = k / q;
    k = rsin(H_f12c(P_7be1(a, 0xC4), 8));
    if (k < 0) {
        k = -k;
    }
    k >>= 6;
    q = q + k;
    H_f12c(P_7be1(a, 0xC8), 4) = -q;
    H_f12c(P_7be1(a, 0xCC), 4) = q;
}

void func_8011CF8C(u8 *a) {
    u8 k = a[0x2B];
    s32 t;

    if (k == 0) {
        return;
    }
    switch (a[0x47] & 3) {
    case 0:
        if (k != 2) {
            M2C_FIELD(a, s16 *, 0x48) -= 0x2000;
        } else {
            M2C_FIELD(a, s16 *, 0x48) += 0x2000;
        }
        break;
    case 2:
        if (k == 2) {
            M2C_FIELD(a, s16 *, 0x48) -= 0x2000;
        } else {
            M2C_FIELD(a, s16 *, 0x48) += 0x2000;
        }
        break;
    }
    t = a[0x2B];
    a[0x2B] = 0;
    a[6] = 1;
    M2C_FIELD(a, s16 *, 0x6C) = t;
}

s32 func_8011D014(AreaPartsOwner *a) {
    s16 v = M2C_FIELD(a, s16 *, 0x44);
    s16 ang = M2C_FIELD(a->parts[0], u16 *, 0xC);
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
    M2C_FIELD(a, s16 *, 0x44) = v;
    M2C_FIELD(a->parts[0], s16 *, 0xC) = ang;
    return 0;
}

#define UH(p, o) (*(u16 *)((u8 *)(p) + (o)))
#define PP(p, o) (*(u8 **)((u8 *)(p) + (o)))
static inline s32 Turn8011D100(u8 *a)
{
    switch (a[7]) {
    case 0:
        a[7] = 1;
        H(a, 0x40) = 4;
        break;
    case 1:
        if (a[0x46] == 0) {
            UH(PP(a, 0xC0), 0xC) -= 0x100;
        } else {
            UH(PP(a, 0xC0), 0xC) += 0x100;
        }
        if (--H(a, 0x40) == 0) {
            a[7]++;
        }
        break;
    case 2:
        if (a[0x46] == 0) {
            H(a, 0x44) = 0x40;
        } else {
            H(a, 0x44) = -0x40;
        }
        return 1;
    }
    return 0;
}
void func_8011D100(u8 *a)
{
    u8 *g = g_Tomba;

    switch (a[6]) {
    case 0:
        if (a[0x29] != 0) {
            a[6] = 1;
            a[7] = 0;
            break;
        }
        if (a[0x2B] != 0) {
            a[0x46] = f_TestWrappedAngleSide(a[0x5F] << 4, 0x1A, 0);
            a[6] = 3;
            a[7] = 0;
            break;
        }
        if (H(a, 0x62) <= H(a, 0x32)) {
            switch (a[7]) {
            case 0:
                a[7] = 1;
                H(a, 0x52) = 0x40;
                H(a, 0x4C) = 0;
            case 1:
                H(PP(a, 0xC0), 0xC) = (u32)rcos(H(a, 0x4C)) >> 6;
                UH(a, 0x4C) = (UH(a, 0x4C) + H(a, 0x52) * 3) & 0xFFF;
                break;
            case 2:
                UH(a, 0x4C) = (UH(a, 0x4C) + H(a, 0x52) * 8) & 0xFFF;
                break;
            }
            if (H(a, 0x4C) == 0) {
                a[7] = (rand() & 1) + 1;
            }
        } else {
            W_d1fb(a, 0x30) += 0xF0000;
            if (H(a, 0x62) <= H(a, 0x32)) {
                H(a, 0x44) = 0x100;
                H(a, 0x32) = UH(a, 0x62);
            }
        }
        break;
    case 1:
        if (a[0x29] == 0) {
            s32 two = 2;
            a[6] = two;
            switch (g[0x168]) {
            case 0:
                H(a, 0x44) = 0x40;
                break;
            case 1:
                H(a, 0x44) = 0x60;
                break;
            case 2:
                H(a, 0x44) = 0x80;
                break;
            default:
                H(a, 0x44) = 0x100;
                break;
            }
            if (g[0x147] == 0) {
                H(a, 0x44) = -H(a, 0x44);
            }
        } else {
            u8 *g2 = g;
            if (g2[0x147] == 0) {
                H(PP(a, 0xC0), 0xC) = UH(g2, 0x58);
            } else {
                H(PP(a, 0xC0), 0xC) = -UH(g2, 0x58);
            }
            if (g2[0x168] >= 3) {
                if (g2[0x147] == 0) {
                    W_d1fb(a, 0x30) -= H(a, 0x50) << 8;
                    if (H(a, 0x32) < H(a, 0x60)) {
                        H(a, 0x32) = UH(a, 0x60);
                    }
                } else {
                    W_d1fb(a, 0x30) += H(a, 0x50) << 8;
                    if (H(a, 0x32) > H(a, 0x62)) {
                        H(a, 0x32) = UH(a, 0x62);
                    }
                }
            }
        }
        break;
    case 2:
        if (a[0x29] != 0) {
            a[6] = 1;
            a[7] = 0;
        } else if (func_8011D014(a) != 0) {
            a[6] = 0;
            a[7] = 0;
        }
        break;
    case 3:
        if (Turn8011D100(a) != 0) {
            a[7] = 0;
            a[6]--;
        }
        break;
    }
}

extern s16 D_80144E9C[];
extern s32 f_InitializeSinglePartActorModel(u8 *, s32, s32);
u8 *func_8012A900(void *a0);
extern s32 f_TestAndQueueActorForRender();
extern void func_8011D100();
extern s32 f_UpdateActorUnscaledModelTransforms();
extern s32 f_DestroyActor();
void func_8011D520(u8 *a)
{
    u8 *g;

    switch (a[4]) {
    case 0:
        if (f_InitializeSinglePartActorModel(a, 0xC, 0x36) != 0) {
            break;
        }
        H(a, 0x80) = 0x1E;
        H(a, 0x82) = 0x3C;
        H(a, 0x84) = 0x32;
        H(a, 0x86) = 0x64;
        a[4]++;
        a[0] = 1;
        a[0x29] = 0;
        H(a, 0x50) = 0x780;
        H(a, 0x60) = H(a, 0x32) - D_80144E9C[a[3]];
        H(a, 0x62) = H(a, 0x32);
        if (a[3] == 0) {
            g = (u8 *)&g_GameState;
            if (g[0x63] != 0xFF && g[0x274] == 0) {
                func_8012A900(a);
            }
        }
        break;
    case 1:
        f_TestAndQueueActorForRender(a);
        func_8011D100(a);
        if (a[1] != 0) {
            f_UpdateActorUnscaledModelTransforms(a);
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

extern s32 rand();
void func_8011D67C(u8 *a) {
    switch (a[7]) {
    case 0:
        a[7] = 1;
        H(a, 0x52) = 0x40;
        H(a, 0x4C) = 0;
    case 1:
        UH(P_7be1(a, 0xC0), 0xC) = (u32)rcos(H(a, 0x4C)) >> 6;
        UH(a, 0x4C) = (UH(a, 0x4C) + H(a, 0x52) * 3) & 0xFFF;
        break;
    case 2:
        UH(a, 0x4C) = (UH(a, 0x4C) + H(a, 0x52) * 8) & 0xFFF;
        break;
    }
    if (H(a, 0x4C) == 0) {
        a[7] = (rand() & 1) + 1;
    }
}

#define P_7be1(p, o) (*(u8 **)((u8 *)(p) + (o)))
s32 func_8011D748(u8 *a) {
    u8 *g = g_Tomba;
    if (g[0x147] == 0) {
        UH(P_7be1(a, 0xC0), 0xC) = UH(g, 0x58);
    } else {
        UH(P_7be1(a, 0xC0), 0xC) = -UH(g, 0x58);
    }
    if (g[0x168] >= 3) {
        if (g[0x147] == 0) {
            W_d1fb(a, 0x30) -= H(a, 0x50) << 8;
            if (H(a, 0x32) < H(a, 0x60)) {
                H(a, 0x32) = H(a, 0x60);
            }
        } else {
            W_d1fb(a, 0x30) += H(a, 0x50) << 8;
            if (H(a, 0x32) > H(a, 0x62)) {
                H(a, 0x32) = H(a, 0x62);
            }
        }
    }
    return 0;
}

s32 func_8011D810(u8 *a) {
    switch (a[7]) {
    case 0:
        a[7] = 1;
        H(a, 0x40) = 4;
        break;
    case 1:
        if (a[0x46] == 0) {
            UH(P_7be1(a, 0xC0), 0xC) -= 0x100;
        } else {
            UH(P_7be1(a, 0xC0), 0xC) += 0x100;
        }
        if (--H(a, 0x40) == 0) {
            a[7]++;
        }
        break;
    case 2:
        if (a[0x46] == 0) {
            H(a, 0x44) = 0x40;
        } else {
            H(a, 0x44) = -0x40;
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
void func_8011D8F8(u8 *a) {
    s16 i;

    switch (a[6]) {
    case 0:
        if (--M2C_FIELD(a, s16 *, 0x40) <= 0) {
            a[6]++;
        }
        break;
    case 1:
        if (!(*(u16 *)g_FrameCounter & 0xF)) {
            M2C_FIELD(a, s16 *, 0xB8) = D_80144EA0[M2C_FIELD(a, s16 *, 0x7A)].x;
            M2C_FIELD(a, s16 *, 0xBA) = D_80144EA0[M2C_FIELD(a, s16 *, 0x7A)].y;
            M2C_FIELD(a, s16 *, 0xBC) = D_80144EA0[M2C_FIELD(a, s16 *, 0x7A)].z;
            M2C_FIELD(a, s16 *, 0x7A) = (M2C_FIELD(a, s16 *, 0x7A) + 1) & 7;
        }
        break;
    }
    if ((s16)func_8011E3F8(a)) {
        f_ConfigureAquaticPlantMotion(a, 0);
        a[5] = 3;
        a[6] = 0;
        M2C_FIELD(a, s16 *, 0x6C) = 0;
    }
}

#define C0(p) M2C_FIELD(p, u8 **, 0xC0)
#define C0(p) M2C_FIELD(p, u8 **, 0xC0)
void func_8011DA10(u8 *a)
{
    s16 s = F16(a, 0x76);
    u8 *g;

    switch (s) {
    case 0:
        if (a[0x2B] == 0) {
            return;
        }
        F16(a, 0x76)++;
        break;
    case 1:
        if (a[0x2B] & 0x80) {
            F16(a, 0x48) = F16(a, 0x4C) = 0x200;
            g = g_SceneState_u8Array;
            if (M2C_FIELD(g, s32 *, 0x64) == 0) {
                f_SpawnAreaIndexedPersistentPickupOnce(a, 0);
                M2C_FIELD(g, s32 *, 0x64) = s;
            }
        } else {
            F16(a, 0x48) = F16(a, 0x4C) = 0x180;
        }
        F16(a, 0x52) = -8;
        if (f_TestWrappedAngleSide(a[0x46] << 4, F16(a, 0x56), 1)) {
            F16(a, 0x4C) = -F16(a, 0x4C);
            F16(a, 0x52) = -F16(a, 0x52);
        }
        a[0x2B] = 0;
        a[0x5F] = 1;
        if (a[1]) {
            f_PlaySoundEffect(0xF, -5, 0);
        }
        F16(a, 0x76)++;
        break;
    case 2:
        F16(C0(a), 0xC) += F16(a, 0x4C);
        if (F16(C0(a), 0xC) < -F16(a, 0x48) || F16(a, 0x48) < F16(C0(a), 0xC)) {
            if (F16(a, 0x4C) > 0) {
                F16(C0(a), 0xC) = F16(a, 0x48);
            } else {
                F16(C0(a), 0xC) = -F16(a, 0x48);
            }
            F16(a, 0x48) -= 0x18;
            if (F16(a, 0x48) <= 0) {
                F16(C0(a), 0xC) = 0;
                F16(a, 0x76) = 0;
                break;
            }
            if (F16(a, 0x48) <= 0xA0) {
                a[0x5F] = 0;
            }
            F16(a, 0x4C) = -F16(a, 0x4C);
            F16(a, 0x52) = -F16(a, 0x52);
        }
        F16(a, 0x4C) += F16(a, 0x52);
        if (F16(a, 0x4C) > 0 && F16(a, 0x4C) < 0x60) {
            F16(a, 0x4C) = 0x60;
        } else if (F16(a, 0x4C) < 0) {
            if (F16(a, 0x4C) > -0x60) {
                F16(a, 0x4C) = -0x60;
            }
        }
        break;
    }
    if (a[0x2B]) {
        F16(a, 0x76) = 1;
    }
}

void func_8011DC6C(u8 *a)
{
    s32 r = 0;
    s32 t;
    u8 *g;

    switch (a[6]) {
    case 0:
        M2C_FIELD(*(u8 **)(a + 0xC0), u16 *, 0x38) += M2C_FIELD(a, u16 *, 0x4E);
        M2C_FIELD(*(u8 **)(a + 0xC0), u16 *, 0x3A) -= M2C_FIELD(a, u16 *, 0x50);
        if (M2C_FIELD(*(u8 **)(a + 0xC0), u16 *, 0x3A) < M2C_FIELD(a, s16 *, 0x74) - M2C_FIELD(a, s16 *, 0x40)) {
            M2C_FIELD(*(u8 **)(a + 0xC0), u16 *, 0x3A) = M2C_FIELD(a, s16 *, 0x74) - M2C_FIELD(a, s16 *, 0x40);
            r = 1;
        }
        t = r;
        break;
    case 1:
        M2C_FIELD(*(u8 **)(a + 0xC0), u16 *, 0x38) -= M2C_FIELD(a, u16 *, 0x4E);
        M2C_FIELD(*(u8 **)(a + 0xC0), u16 *, 0x3A) += M2C_FIELD(a, u16 *, 0x50);
        if (M2C_FIELD(a, s16 *, 0x74) + M2C_FIELD(a, s16 *, 0x40) < M2C_FIELD(*(u8 **)(a + 0xC0), u16 *, 0x3A)) {
            M2C_FIELD(*(u8 **)(a + 0xC0), u16 *, 0x3A) = M2C_FIELD(a, s16 *, 0x74) + M2C_FIELD(a, s16 *, 0x40);
            r = 1;
        }
        t = r;
        break;
    default:
        t = r;
    }
    if (t) {
        M2C_FIELD(a, s16 *, 0x40) -= M2C_FIELD(a, s16 *, 0x4A);
        if (M2C_FIELD(a, s16 *, 0x40) <= 0) {
            M2C_FIELD(*(u8 **)(a + 0xC0), u16 *, 0x3A) = M2C_FIELD(a, s16 *, 0x74);
            if (M2C_FIELD(a, s16 *, 0x6C) != 0) {
                M2C_FIELD(*(u8 **)(a + 0xC0), u16 *, 0x38) = M2C_FIELD(a, s16 *, 0x64);
                M2C_FIELD(*(u8 **)(a + 0xC0), u16 *, 0x3A) = M2C_FIELD(a, s16 *, 0x66);
                a[5] = 0;
                a[6] = 0;
                M2C_FIELD(a, s16 *, 0x40) = 0x14;
            } else {
                a[5] = 4;
            }
            return;
        }
        a[6] = 1 - a[6];
    }
    if (M2C_FIELD(a, s16 *, 0x6C) == 0) {
        if (a[0x5E] == 0) {
            if (a[0x29] != 0 && a[6] == 0) {
                g = g_Tomba;
                if (!(g[0x145] & 1) && g[0x164] == 0) {
                    M2C_FIELD(g, u16 *, 0x32) += 5;
                }
            }
        } else {
            f_ConfigureAquaticPlantMotion(a, a[0x5E]);
            a[6] = 1;
            M2C_FIELD(a, s16 *, 0x6C) = 1;
        }
    } else if ((s16)func_8011E3F8(a)) {
        M2C_FIELD(*(u8 **)(a + 0xC0), u16 *, 0x38) = M2C_FIELD(a, s16 *, 0x64);
        M2C_FIELD(*(u8 **)(a + 0xC0), u16 *, 0x3A) = M2C_FIELD(a, s16 *, 0x66);
        f_ConfigureAquaticPlantMotion(a, 0);
        a[6] = 0;
        M2C_FIELD(a, s16 *, 0x6C) = 0;
    }
    if (M2C_FIELD(a, s16 *, 0x50) > 0x20) {
        M2C_FIELD(a, s16 *, 0x50)--;
    }
    func_8011E45C(a);
}

/* Main lifecycle for the Donglin Forest aquatic plant, dispatching active, hit, destruction, render, and
 * cleanup phases; collection starts Secret of the Aquatic Plant (event 0x7F). */
void f_UpdateDonglinAquaticPlantActor(void *arg0) {
    u8 temp_v1;
    u8 temp_v1_2;

    temp_v1 = M2C_FIELD(arg0, u8 *, 4);
    switch (temp_v1) {                              /* switch 1; irregular */
    case 0:                                         /* switch 1 */
        func_8011E040(arg0);
        return;
    case 1:                                         /* switch 1 */
        f_TestAndQueueActorForRender(arg0);
        if (g_TimeStopped == 0) {
            temp_v1_2 = M2C_FIELD(arg0, u8 *, 5);
            switch (temp_v1_2) {                    /* switch 2; irregular */
            case 0:                                 /* switch 2 */
                func_8011D8F8(arg0);
                break;
            case 3:                                 /* switch 2 */
                func_8011DC6C(arg0);
                break;
            case 4:                                 /* switch 2 */
                func_8011E124(arg0);
                break;
            }
            func_8011E248(arg0);
            func_8011DA10(arg0);
            M2C_FIELD(arg0, s8 *, 0x29) = 0;
        }
        if (M2C_FIELD(arg0, u8 *, 1) != 0) {
            f_UpdateActorScaledOffsetModelTransforms(arg0);
            return;
        }
        return;
    case 2:                                         /* switch 1 */
        f_CompleteDonglinAquaticPlantDestruction(arg0);
        return;
    case 3:                                         /* switch 1 */
        f_DestroyActor(arg0);
        break;
    }
}

void func_8011E45C(void *arg0);
extern u16 g_GroundYaw_u16;
extern u16 g_GroundPitch_u16;
void func_8011E040(u8 *a)
{
    if (f_InitializeSinglePartActorModel(a, 0xC, 0xB) == 0) {
        u8 *c;
        H(a, 0x62) = 1;
        H(*(u8 **)(a + 0xC0), 0x38) = 0x1000;
        H(*(u8 **)(a + 0xC0), 0x3A) = 0x1000;
        H(a, 0x64) = 0x1000;
        H(a, 0x66) = 0x1000;
        H(a, 0xBC) = 0x1000;
        H(a, 0xBA) = 0x1000;
        H(a, 0xB8) = 0x1000;
        H(a, 0x40) = 0x14;
        c = *(u8 **)(a + 0xC0);
        a[0] = 1;
        H(a, 0x6C) = 0;
        H(a, 0x76) = 0;
        H(a, 0x78) = 0;
        H(a, 0x7A) = 0;
        a[0x29] = 0;
        a[0x2B] = 0;
        a[0x5E] = 0;
        a[0x5F] = 0;
        a[4]++;
        H(c, 0x3C) = H(c, 0x38);
        func_8011E45C(a);
        if (f_ResolveActorTerrainSurfaceOrientation(a) != 0) {
            u16 x = g_GroundYaw_u16;
            u16 y = g_GroundPitch_u16;
            H(a, 0x56) = x;
            H(a, 0x58) = y & 0xFFF;
        }
        f_UpdateActorScaledOffsetModelTransforms(a);
    }
}

void func_8011E124(u8 *a)
{
    if (a[0x29] == 0) {
        f_ConfigureAquaticPlantMotion(a, 1);
        a[5] = 3;
        a[6] = 1;
        *(s16 *)(a + 0x6C) = 1;
    }
}

/* Completes destruction of a Donglin aquatic plant, starts Secret of the Aquatic Plant, emits the break
 * effects, and advances the actor to its destroyed state. */
void f_CompleteDonglinAquaticPlantDestruction(u8 *a) {
    f_SpawnEffectTemplateInstances(M2C_FIELD(M2C_FIELD(a, u8 **, 0xC0), s32 *, 0x40), a + 0x2C, 0xA00, -0x7FDC);
    f_PlaySoundEffect(0xC, 0, 0);
    M2C_FIELD(a, s16 *, 0x32) -= 0x96;
    f_SpawnEffectTemplateInstances(M2C_FIELD(M2C_FIELD(a, u8 **, 0xC0), s32 *, 0x40), a + 0x2C, 0xA00, 0x2C);
    f_PlaySoundEffect(0xC, 0, 0);
    if (f_StartEvent(0x7F) >= 0) {
        g_GameState.pad1[0x15C] |= 1;
        if (++g_GameState.pad1[0x1C0] >= 10) {
            f_QueueResourceMessage(0x6E, 0x41);
        }
    }
    a[4] = 3;
}

void func_8011E248(u8 *a)
{
    switch (F16(a, 0x78)) {
    case 1:
        F16(C0(a), 0xC) += F16(C0(a), 0x14);
        F16(C0(a), 0x14) -= 8;
        if (F16(C0(a), 0x14) < -0x20) {
            F16(a, 0x78) = 0;
            F16(C0(a), 0xC) = 0;
        }
        break;
    case 2:
        F16(C0(a), 0xC) -= F16(C0(a), 0x14);
        F16(C0(a), 0x14) -= 8;
        if (F16(C0(a), 0x14) < -0x20) {
            F16(a, 0x78) = 0;
            F16(C0(a), 0xC) = 0;
        }
        break;
    }
    if (a[0x2B]) {
        F16(a, 0x78) = 0;
        F16(C0(a), 0xC) = 0;
    }
}

/* Configures scale velocity, amplitude, center, and step size for the aquatic plant's idle, grabbed, and
 * fast-return motion modes. */
void f_ConfigureAquaticPlantMotion(u8 *a, s16 b)
{
    s32 v = (F16(a, 0x62) << 5) + 0x30;

    F16(a, 0x4E) = v;
    F16(a, 0x50) = v;
    switch (b) {
    case 0:
        F16(a, 0x4A) = 0x10;
        F16(a, 0x74) = F16(a, 0x66) - (F16(a, 0x66) >> 4);
        F16(a, 0x40) = F16(a, 0x66) >> 5;
        break;
    case 1:
        F16(a, 0x74) = F16(a, 0x66);
        F16(a, 0x40) = F16(a, 0x66) >> 5;
        F16(a, 0x40) += F16(a, 0x66) >> 6;
        F16(a, 0x4A) = 0x20;
        break;
    case 2:
        F16(a, 0x74) = F16(a, 0x66);
        F16(a, 0x40) = F16(a, 0x66) >> 3;
        F16(a, 0x4E) += 0x70;
        F16(a, 0x50) += 0x70;
        F16(a, 0x4A) = 0x40;
        break;
    }
}

s32 func_8011E3F8(u8 *a)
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

void func_8011E45C(void *arg0) {
    s32 temp_v0_2;
    u32 temp_v0;

    temp_v0 = (u16) M2C_FIELD(M2C_FIELD(arg0, void **, 0xC0), u16 *, 0x38) >> 5;
    M2C_FIELD(arg0, s16 *, 0x80) = (s16) temp_v0;
    M2C_FIELD(arg0, s16 *, 0x82) = (s16) (temp_v0 * 2);
    temp_v0_2 = (s32) (M2C_FIELD(M2C_FIELD(arg0, void **, 0xC0), u16 *, 0x3A) * 0x113) >> 0xC;
    M2C_FIELD(arg0, s16 *, 0x84) = (s16) temp_v0_2;
    M2C_FIELD(arg0, s16 *, 0x86) = (s16) (temp_v0_2 * 2);
}

#define U_0cc7(p, o) (*(u16 *)((p) + (o)))
#define S(p, o) (*(s16 *)((p) + (o)))
#define PT_3932(a, i) (((u8 **)((a) + 0xC0))[i])
extern u16 D_80144ED0[][4];
void func_8011E4B0(u8 *a)
{
    s32 i;
    u8 *m;
    u8 *q;
    s32 j;

    switch (a[4]) {
    case 0:
        a[8] = 0xA;
        if (g_FreeModelPartCount < a[8]) {
            a[4] = 3;
        } else {
            a[9] = 0xA;
            S(a, 0x80) = 0x60;
            S(a, 0x82) = 0xC0;
            S(a, 0x86) = 0x180;
            a[0xD] = 0;
            a[0xB] = 0;
            a[0] = 1;
            a[0x29] = 0;
            S(a, 0x84) = 0;
            a[4]++;
            for (i = 0; i < a[8]; i++) {
                m = PT_3932(a, i) = f_AllocateActorModelPart();
                U_0cc7(m, 6) = D_80144ED0[i][0];
                U_0cc7(PT_3932(a, i), 0) = D_80144ED0[i][1];
                U_0cc7(PT_3932(a, i), 2) = D_80144ED0[i][2];
                U_0cc7(PT_3932(a, i), 4) = D_80144ED0[i][3];
                U_0cc7(PT_3932(a, i), 8) = 0;
                U_0cc7(PT_3932(a, i), 0xA) = 0;
                U_0cc7(PT_3932(a, i), 0xC) = 0;
                f_SetActorPartModel(PT_3932(a, i), 0xC, i + 0x38);
                U_0cc7(PT_3932(a, i), 0x16) = 0;
                PT_3932(a, i)[0x3E] = i;
                S(PT_3932(a, i), 0x10) = -2;
            }
        }
        break;
    case 1:
        if (f_TestAndQueueActorForRenderWithYOffset(a, (s16)(D_1F8000E2 - U_0cc7(a, 0x32))) != 0) {
            if ((g_FrameCounter_u16 & 3) == 0) {
                for (j = 5; j < a[8]; j++) {
                    m = PT_3932(a, j);
                    U_0cc7(m, 8) += U_0cc7(m, 0x10);
                    U_0cc7(PT_3932(a, j), 8) &= 0xFFF;
                    q = PT_3932(a, j);
                    if (S(q, 8) == 0x10 || S(q, 8) == 0xFF0) {
                        S(q, 0x10) *= -1;
                    }
                }
            }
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

extern u8 g_TombaCutsceneControl;
extern u8 g_TransitionDirection_u8;
/* Runs the Laughing Door contact and transition state machine. It starts event 0x56 outside an interior,
 * branches on Tomba's active status, queues the status-specific message, advances the shared entrance-door
 * transition, and restores control when the interaction ends. */
void f_RunLaughingDoorEntranceTransition(u8 *a) {
    u8 *e = g_Tomba;
    switch (a[5]) {
    case 0:
        if (e[0x2A] != a[0x2A]) break;
        if (e[5] != 0) break;
        a[5]++;
        g_ScriptedInteractionMode = 2;
        break;
    case 1:
        if (e[0x17B] != 0) break;
        if (g_TimeStopped == 0) {
            f_StartEvent(0x56);
        }
        if (e[0x174] & 1) {
            a[5] = 2;
            e[5] = 0x38;
            e[6] = 2;
        } else if (e[0x174] & 2) {
            a[5] = 5;
            e[5] = 0x39;
            e[6] = 2;
        } else {
            a[5] = 6;
        }
        break;
    case 2:
        if (g_TombaCutsceneControl == 0) break;
        a[5]++;
        f_PlaySoundEffect(0x84, 0, 0);
        f_QueueResourceMessage(0x4F, 0x41);
        break;
    case 3:
        a[0x29] = 1;
        a[5]++;
        g_TransitionDirection_u8 = (1 - a[0x5F]) << 4;
    case 4:
        if (f_UpdateInteriorEntranceDoorTransition(a) != 0) {
            a[5] = 7;
        }
        break;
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

/* Runs the Crying Door contact and transition state machine. It starts event 0x57, selects the
 * status-specific Tomba response and message, advances the shared entrance-door transition, and restores
 * control when the interaction ends. */
void f_RunCryingDoorEntranceTransition(u8 *a) {
    u8 *e = g_Tomba;
    switch (a[5]) {
    case 0:
        if (e[0x2A] != a[0x2A]) break;
        if (e[5] != 0) break;
        a[5]++;
        g_ScriptedInteractionMode = 2;
        break;
    case 1:
        if (e[0x17B] != 0) break;
        f_StartEvent(0x57);
        if (e[0x174] & 1) {
            a[5] = 5;
            e[5] = 0x38;
            e[6] = 2;
        } else if (e[0x174] & 2) {
            a[5] = 2;
            e[5] = 0x39;
            e[6] = 2;
        } else {
            a[5] = 6;
        }
        break;
    case 2:
        if (g_TombaCutsceneControl == 0) break;
        a[5]++;
        f_PlaySoundEffect(0x85, 0, 0);
        f_QueueResourceMessage(0x50, 0x41);
        break;
    case 3:
        a[0x29] = 1;
        a[5]++;
        g_TransitionDirection_u8 = (1 - a[0x5F]) << 4;
    case 4:
        if (f_UpdateInteriorEntranceDoorTransition(a) != 0) {
            a[5] = 7;
        }
        break;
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

extern u8 g_InsideWeaponlessInterior;
/* Runs the persistent interior entry and exit cycle used by the Crying Door mode-0/mode-12 path. It opens and
 * closes the door, drives interior-transition handshakes, mirrors the door yaw, handles the mode-12 X offset,
 * and returns true after the complete exit reset. */
s32 f_RunCryingDoorPersistentInteriorTransition(u8 *a) {
    u8 *t = g_Tomba;
    s32 r;

    switch (a[6]) {
    case 0:
        if (H(a, 0x68) != 0) {
            if (f_OpenInteriorEntranceDoor(a)) {
                a[6]++;
                f_BeginInteriorEntryTransition(a);
            }
        } else {
            a[6]++;
        }
        break;
    case 1:
        if (g_InsideWeaponlessInterior != 0) {
            a[6]++;
            f_ApplyInteriorEntranceDoorMirroredYaw(a);
            {
            s32 m = H(a, 0x66);
            s32 n = H(a, 0x68);
            if (m == 0x63) {
                H(a, 0x2E) -= 0x334;
                if (n != 0) {
                    u8 *g = g_CameraState_u8Array;
                    H(t, 0x2E) -= 0x334;
                    H(g, 0xA) -= 0x334;
                }
            }
            }
        }
        break;
    case 2:
        if (g_SceneState_u8Array[0x10] == 2 && g_SceneState_u8Array[7] == 0) {
            a[6]++;
            a[0] = 1;
            a[0x5F] = 1 - a[0x5F];
            H(a, 0x84) += 0x320;
            H(a, 0x86) += 0x320;
        }
        break;
    case 3:
        if (a[0x29] != 0 && t[0x29] != 0 && t[0x17B] == 0) {
            u8 *g = g_SceneState_u8Array;
            if (g[7] == 0) {
                a[6]++;
                W_d1fb(g, 0x48) = 1;
                H(a, 0x68) = 1;
                f_BeginInteriorExitTransition(a);
                if (g_ScriptedInteractionMode == 0) {
                    g_ScriptedInteractionMode = 2;
                }
            }
        } else {
            u8 *g = g_SceneState_u8Array;
            if (W_d1fb(g, 0x48) == 1) {
                H(a, 0x68) = 0;
                a[6]++;
                W_d1fb(g, 0x48) = 0;
            }
        }
        break;
    case 4:
        if (g_SceneState_u8Array[0x10] == 4) {
            a[6]++;
            g_SceneState_u8Array[0x10] = 0;
        } else if (g_SceneState_u8Array[0x10] == 0) {
            a[6]++;
        }
        break;
    case 5:
        a[6]++;
        {
            s32 m = H(a, 0x66);
            s32 n = H(a, 0x68);
            if (m == 0x63) {
                H(a, 0x2E) += 0x334;
                if (n != 0) {
                    u8 *g = g_CameraState_u8Array;
                    H(t, 0x2E) += 0x334;
                    H(g, 0xA) += 0x334;
                }
            }
            }
    case 6:
        if (H(a, 0x68) != 0) {
            if (!f_CloseInteriorEntranceDoor(a)) {
                break;
            }
            a[0] = 1;
            a[6] = 0;
            H(a, 0x68) = 0;
            a[0x5F] = 1 - a[0x5F];
            H(a, 0x84) -= 0x320;
            H(a, 0x86) -= 0x320;
            return 1;
        } else {
            a[0xBF] = 0;
            while (!f_CloseInteriorEntranceDoor(a)) {
            }
            a[0xBF] = 1;
            a[0] = 1;
            a[6] = 0;
            H(a, 0x68) = 0;
            a[0x5F] = 1 - a[0x5F];
            H(a, 0x84) -= 0x320;
            H(a, 0x86) -= 0x320;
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
s32 f_RunCryingDoorMode0Or12EntranceSequence(u8 *a)
{
    u8 *g = g_Tomba;
    u8 *s;
    u8 *s2;

    switch (a[5]) {
    case 0:
        if (a[0x29] != 0 && g[0x29] != 0 && g[0x17B] == 0) {
            g_ScriptedInteractionMode = 2;
            g[0x145] = 0;
            f_ResetTombaControlState(g);
            g[5] = 0;
            g[6] = 0;
            g[7] = 0;
            if (H(a, 0x66) == 0) {
                f_StartEvent(0x57);
                if (g[0x174] & 2) {
                    a[5] = 1;
                    g[5] = 0x39;
                    g[6] = 2;
                } else if (g[0x174] & 1) {
                    a[5] = 3;
                    g[5] = 0x38;
                    g[6] = 2;
                } else {
                    a[5] = 4;
                }
            } else {
                H(a, 0x68) = 1;
                a[5] = 2;
                g_Area0SpawnedIndexedPickupMask = 1;
            }
        } else {
            s = g_SceneState_u8Array;
            if (W_d1fb(s, 0x48) == 1) {
                a[5] = 2;
                H(a, 0x68) = 0;
                W_d1fb(s, 0x48) = 0;
            }
        }
        break;
    case 1:
        s2 = g_SceneState_u8Array;
        if (s2[6] != 0) {
            H(a, 0x68) = 1;
            a[5]++;
            W_d1fb(s2, 0x48) = 1;
            f_PlaySoundEffect(0x85, 0, 0);
            f_QueueResourceMessage(0x50, 0x41);
        }
        break;
    case 2:
        if (f_RunCryingDoorPersistentInteriorTransition(a) != 0) {
            a[5] = 0;
        }
        break;
    case 3:
        if (g_TombaCutsceneControl != 0) {
            a[5]++;
        }
        break;
    case 4:
        switch (a[6]) {
        case 0:
            a[6]++;
            if (g_ScriptedInteractionMode == 2) {
                g_ScriptedInteractionMode = 0;
            }
            f_QueueResourceMessage(0x51, 0x41);
            f_PlaySoundEffect(0x19, 0, 0xF);
            break;
        case 1:
            if (a[0x29] == 0) {
                if ((g_Tomba_facing & 1) == a[0x5F]) {
                    a[5] = 0;
                    a[6] = 0;
                }
            } else if ((g[0x174] & 2) && (g[0x29] & 0x80) && g[0x17B] == 0) {
                g_ScriptedInteractionMode = 2;
                D_800BF81E = 0;
                a[5] = 1;
                a[6] = 0;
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
void f_RunDonglinSections12And13PassageTransition(u8 *a) {
    u8 *t = g_Tomba;
    u8 *g;
    u8 *g2;

    switch (a[6]) {
    case 0:
        if (a[0x29] != 0 && t[0x29] != 0 && t[0x17B] == 0) {
            a[6]++;
            f_PrepareInteriorTransition(a);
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
            a[6]++;
            t[4] = 4;
            t[5] = 0x24;
            t[6] = 0;
            g[0x17] = 0x10;
            UH(t, 0x36) += 0xC4;
            UH(a, 0x36) += 0x80;
        }
        break;
    case 2:
        if (g_InteriorTransitionGate == 0) {
            a[6]++;
            g_ScriptedInteractionMode = 0;
            a[0] = 1;
            ((TS_6dce *)a)->h84 += 0x320;
            ((TS_6dce *)a)->h86 += 0x320;
            a[0x5F] = 1 - a[0x5F];
        }
        break;
    case 3:
        if (a[0x29] != 0) {
            if (t[0x29] != 0 && t[0x17B] == 0) {
                a[6]++;
                f_PrepareInteriorTransition(a);
                if (g_ScriptedInteractionMode == 0) {
                    g_ScriptedInteractionMode = 2;
                }
                g_InteriorTransitionGate = 2;
            }
            a[0x29] = 0;
        }
        break;
    case 4:
        g2 = g_SceneState_u8Array;
        if (g2[7] == 0) {
            g_AreaSection = 0x12;
            g2[7] = 1;
            a[6]++;
            t[4] = 4;
            t[5] = 0x24;
            t[6] = 0;
            g2[0x17] = 0;
            UH(t, 0x36) -= 0xC4;
            UH(a, 0x36) -= 0x80;
        }
        break;
    case 5:
        if (g_InteriorTransitionGate == 0) {
            a[6] = 0;
            g_ScriptedInteractionMode = 0;
            a[0] = 1;
            a[0x5F] = 1 - a[0x5F];
            UH(a, 0x84) -= 0x320;
            UH(a, 0x86) -= 0x320;
        }
        break;
    }
    f_UpdateEntranceContactIndicator(a, 0x63);
}

/* Runs router mode 0x0B as a full weaponless-interior door lifecycle. It begins entry, opens and mirrors the
 * door, waits for the interior-transition handshake, supports a later exit request, closes the door, and
 * restores the entrance scale and side state. */
void f_RunDonglinInteriorMode0BDoorTransition(u8 *a)
{
    u8 *p = g_Tomba;
    u8 *g;

    if (p[0x78] == 7) {
    switch (a[6]) {
    case 0:
        if (a[0x29] != 0 && p[0x29] != 0 && p[0x17B] == 0) {
            u8 *h = g_SceneState_u8Array;
            u8 *sp = &g_ScriptedInteractionMode;
            a[0] = 2;
            a[6]++;
            h[0x10] = 1;
            h[0xF] = a[3];
            if (*sp == 0) {
                *sp = 2;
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
        g = g_SceneState_u8Array;
        if (g[0x10] == 2 && g[7] == 0) {
            a[0] = 1;
            a[6]++;
            a[0x5F] = 1 - a[0x5F];
            *(s16 *)(a + 0x84) += 0x320;
            *(s16 *)(a + 0x86) += 0x320;
        }
        break;
    case 3:
        if (a[0x29] != 0 && p[0x29] != 0 && p[0x17B] == 0 && g_InteriorTransitionGate == 0) {
            a[6]++;
            f_BeginInteriorExitTransition(a);
            if (g_ScriptedInteractionMode == 0) {
                g_ScriptedInteractionMode = 2;
            }
        }
        break;
    case 4:
        g = g_SceneState_u8Array;
        if (g[0x10] == 4 && g[7] == 0) {
            a[6]++;
            g[0x10] = 0;
        }
        break;
    case 5:
        if (f_CloseInteriorEntranceDoor(a) != 0) {
            a[0] = 1;
            a[6] = 0;
            a[0x5F] = 1 - a[0x5F];
            *(s16 *)(a + 0x84) -= 0x320;
            *(s16 *)(a + 0x86) -= 0x320;
        }
        break;
    }
    } else {
        f_UpdateInteriorEntranceDoorTransition(a);
    }
}

extern u16 g_FrameCounter_u16_2;
extern u8 g_EventMythicalTowerOfWisdom;
extern s8 g_TransitionDirection;
static inline void inl_gate(u8 *a, u8 *g) {
    s32 done = 0;
    u16 f;

    switch (a[0x46]) {
    case 0:
        if ((H(a, 0x50) -= 0x10) < -0x300) {
            H(a, 0x50) = -0x300;
            done = 1;
        }
        break;
    case 1:
        if ((H(a, 0x50) += 0x10) > 0x300) {
            H(a, 0x50) = 0x300;
            done = 1;
        }
        break;
    }
    f = g_FrameCounter_u16_2;
    H(a, 0x56) = H(a, 0x5A) + H(a, 0x50);
    if ((f & 0xF) == 0) {
        f_PlaySoundEffect(0xD, -0x1D, 0);
    }
    if (done) {
        a[5] = 2;
        a[0] = 2;
        H(a, 0x40) = 0xF;
        g[4] = 4;
        g[5] = 0x24;
        g[6] = 0;
        g_TransitionDirection = 0x10;
    }
}
static inline s32 inl_wait(u8 *a, u8 *g) {
    switch (a[6]) {
    case 0:
        a[6] = 1;
        if (g_ScriptedInteractionMode == 2) {
            g_ScriptedInteractionMode = 0;
        }
        f_QueueResourceMessage(0x42, 0x41);
        f_PlaySoundEffect(0x19, 0, 0xF);
        break;
    case 1:
        if (a[0x29] != 0) {
            return 0;
        }
        if ((g[0x147] & 1) != a[0x5F]) {
            return 0;
        }
        a[6] = 0;
        return 1;
    default:
        return 0;
    }
    return 0;
}
/* Runs the Mythical Tower of Wisdom entrance effect and contact path. Before event 0x64 is complete it
 * presents message 0x42; after completion it animates the entrance's rotation offset, stages Tomba's
 * transition state, and initiates warp destination 0x1200. */
void f_RunMythicalTowerWisdomEntranceSequence(u8 *a) {
    u8 *g = g_Tomba;

    switch (a[5]) {
    case 0:
        if (g_EventMythicalTowerOfWisdom >= 3) {
            inl_gate(a, g);
        } else if (a[0x29] != 0 && g[0x29] != 0 && g[0x17B] == 0) {
            a[5] = 1;
        }
        break;
    case 1:
        if (inl_wait(a, g)) {
            a[5] = 0;
            break;
        }
        if (g_EventMythicalTowerOfWisdom >= 3) {
            inl_gate(a, g);
        }
        break;
    case 2:
        do {
            a[5] = 3;
        } while (0);
        g_GameplayPhase = 1;
        g_SceneState_u8Array[7] = 2;
        g_SceneState_u8Array[0x31] = 1;
        H(g_SceneState_u8Array, 0x32) = 0x1200;
        break;
    }
}

#define P_7be1(p, o) (*(u8 **)((u8 *)(p) + (o)))
#define P_7be1(p, o) (*(u8 **)((u8 *)(p) + (o)))
#define P_7be1(p, o) (*(u8 **)((u8 *)(p) + (o)))
/* Runs the complementary Mythical Tower of Wisdom route. On section 0x14 it first closes and mirrors the
 * entrance and records section 0x11; subsequent contact animates the same rotation offset and initiates warp
 * destination 0x1200. */
void f_RunMythicalTowerWisdomReturnSequence(u8 *a)
{
    u8 *g = g_Tomba;
    s32 done;
    u16 t;

    switch (a[5]) {
    case 0:
        if (g_AreaSection == 20) {
            a[0] = 2;
            a[5] = 1;
            H(a, 0x50) = 0x400;
            f_ApplyInteriorEntranceDoorMirroredYaw(a);
        } else {
            a[5] = 2;
        }
        break;
    case 1:
        if (f_CloseInteriorEntranceDoor(a) != 0) {
            a[0] = 1;
            a[5]++;
            g_AreaSection = 17;
        }
        break;
    case 2:
        if (a[0x29] != 0 && g[0x29] != 0 && g[0x17B] == 0) {
            a[5] = 3;
            g_ScriptedInteractionMode = 2;
        }
        break;
    case 3:
        done = 0;
        switch (a[0x46]) {
        case 0:
            H(a, 0x50) -= 0x10;
            if (H(a, 0x50) < -0x300) {
                H(a, 0x50) = -0x300;
                done = 1;
            }
            break;
        case 1:
            H(a, 0x50) += 0x10;
            if (H(a, 0x50) > 0x300) {
                H(a, 0x50) = 0x300;
                done = 1;
            }
            break;
        }
        t = g_FrameCounter_u16;
        H(a, 0x56) = U(a, 0x5A) + U(a, 0x50);
        if (!(t & 0xF)) {
            f_PlaySoundEffect(0xD, -0x1D, 0);
        }
        if (done) {
            u8 *s;
            a[5]++;
            g_GameplayPhase = 1;
            s = g_SceneState_u8Array;
            s[0x31] = 1;
            s[7] = 2;
            H(s, 0x32) = 0x1200;
        }
        break;
    }
}

/* Runs the purification-gated door between Donglin section IDs 0x0E and 0x0F. It closes and mirrors the
 * entrance when arriving from section 0x0E, presents message 0x2B while the area is unpurified, and after
 * purification opens the door and initiates warp destination 0x011C. */
void f_RunDonglinSections0EAnd0FPurificationDoor(u8 *a)
{
    u8 *t = g_Tomba;
    u8 *g;
    s8 *q;

    switch (a[5]) {
    case 0:
        if (g_GameState.pad1[0] == 0xE) {
            a[5] = 1;
            a[0] = 2;
            H_d43e(0x50) = 0x400;
            f_ApplyInteriorEntranceDoorMirroredYaw(a);
            H_d43e(0x42) = 0xF;
        } else {
            a[5] = 3;
        }
        break;
    case 1:
        if (--H_d43e(0x42) == -1) {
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
        if (a[0x29] != 0 && t[0x29] != 0 && t[0x17B] == 0) {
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
void f_UpdateDonglinInteriorEntranceActor(u8 *a) {
    u8 k;

    switch (a[4]) {
    case 0:
        if (a[3] == 0x63) {
            a[3] = 0;
            H(a, 0x66) = 0x63;
        } else {
            H(a, 0x66) = 0;
        }
        if (f_InitializeSinglePartActorModel(a, 0xC, D_80144F20[a[3]]) != 0) {
            break;
        }
        a[4]++;
        a[0x28] |= 0x80;
        k = D_80144F30[a[3]];
        if (k != 0) {
            a[0x2A] = k;
            if (D_80144F40[a[3]].x != 0) {
                H(a, 0x60) = (u16)D_80144F40[a[3]].x - U(a, 0x2E);
            } else {
                H(a, 0x60) = D_80144F40[a[3]].x;
            }
            if (D_80144F40[a[3]].z != 0) {
                H(a, 0x64) = (u16)D_80144F40[a[3]].z - U(a, 0x36);
            } else {
                H(a, 0x64) = D_80144F40[a[3]].z;
            }
            H(a, 0x62) = D_80144F40[a[3]].y;
            a[0x5F] = D_80144F40[a[3]].b6;
            H(a, 0x82) = D_80144F40[a[3]].w;
            H(a, 0x80) = H(a, 0x82) / 2;
            {
                u16 hh = D_80144F40[a[3]].h;
                a[0] = 1;
                H(a, 0x86) = hh;
            }
            H(a, 0x84) = H(a, 0x86) / 2;
        }
        H(a, 0x50) = 0;
        a[0x29] = 0;
        a[0xBF] = 1;
        H(a, 0x5A) = U(a, 0x56);
        switch (a[3]) {
        case 0:
            H(a, 0x68) = 0;
            a[0x46] = 1;
            if (H(a, 0x66) == 0x63) {
                H(a, 0x60) = 0x2569 - U(a, 0x2E);
                H(a, 0x62) = D_80144F40[a[3]].y;
                H(a, 0x64) = 0x1FC0 - U(a, 0x36);
                a[0x5F] = 1;
                f_SetActorPartModel(P_7be1(a, 0xC0), 0xC, 0x1D);
            }
            break;
        case 4:
            {
                u8 *g = g_SceneState_u8Array;
                if (g[0xE] != 0 && g[0xF] == 4) {
                    a[4] = 1;
                    a[5] = 0;
                    a[6] = 2;
                }
            }
        case 5:
            a[8] = 0;
            a[0xBF] = 0;
            break;
        case 2:
        case 3:
        case 6:
            a[0x46] = 1;
            break;
        case 7:
            a[0xBF] = 0;
            a[8] = 0;
            {
                u8 *g = g_SceneState_u8Array;
                if (g[0xE] != 0 && g[0xF] == 4) {
                    a[4] = 1;
                    a[5] = 0;
                    a[6] = 2;
                }
            }
            break;
        case 1:
        case 8:
            a[0xBF] = 0;
            a[8] = 0;
            break;
        case 10:
            a[0x46] = 0;
            break;
        case 11:
            a[0x46] = 1;
            if (g_EventMythicalTowerOfWisdom == 0) {
                a[0x5E] = 0;
            } else if (g_EventMythicalTowerOfWisdom < 3) {
                a[0x5E] = 1;
            } else {
                a[0x5E] = 2;
            }
            break;
        case 12:
            a[0x46] = 1;
            if (g_TimeStopped != 0) {
                f_SetActorPartModel(P_7be1(a, 0xC0), 0xC, 0x5F);
            }
            break;
        case 9:
            break;
        }
        break;
    case 1:
        {
            u8 *g = g_SceneState_u8Array;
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
            f_RunCryingDoorMode0Or12EntranceSequence(a);
            break;
        case 1:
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
                    a[0x29] = 1;
                    g_TransitionDirection_u8 = (1 - a[0x5F]) << 4;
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
                f_UpdateEntranceContactIndicator(a, 0x5D);
            }
            break;
        case 2:
            f_RunLaughingDoorEntranceTransition(a);
            break;
        case 3:
            f_RunCryingDoorEntranceTransition(a);
            break;
        case 4:
        case 5:
            f_UpdateInteriorEntranceDoorTransition(a);
            break;
        case 6:
            f_RunLaughingDoorEntranceTransition(a);
            f_UpdateEntranceContactIndicator(a, 0x5F);
            break;
        case 7:
            f_RunDonglinSections12And13PassageTransition(a);
            break;
        case 8:
            f_RunDonglinInteriorMode0BDoorTransition(a);
            break;
        case 10:
            {
                u8 *g = (u8 *)&g_GameState;
                if (g[1] == 0x13) {
                    a[1] = 0;
                    break;
                }
                if (g_Tomba_statusFlags & 4) {
                    f_UpdateInteriorEntranceDoorTransition(a);
                }
                if (g[1] == 0x13) {
                    u8 *o = P_7be1(a, 0x14);
                    if (o != NULL && o[4] < 2) {
                        o[4] = 2;
                        W_d1fb(a, 0x14) = 0;
                        a[7] = 0;
                    }
                } else {
                    f_UpdateEntranceContactIndicator(a, 0x67);
                }
            }
            break;
        case 11:
            switch (a[0x5E]) {
            case 0:
                switch (a[5]) {
                case 0:
                    if (g_EventMythicalTowerOfWisdom == 1) {
                        a[5] = 1;
                        f_SpawnMovingTransientEffectAtFixedPosition(0x719, a + 0x2C, -0x20, a + 0x54);
                        f_PlaySoundEffect(0xD, -0x1D, 0);
                    }
                    break;
                case 1:
                    if (g_EventMythicalTowerOfWisdom >= 2) {
                        a[0x5E] = 1;
                        a[5] = 0;
                    }
                    if (!(g_FrameCounter_u16 & 0xF)) {
                        f_PlaySoundEffect(0xD, -0x1D, 0);
                    }
                    break;
                }
                a[1] = 0;
                break;
            case 1:
                f_RunMythicalTowerWisdomEntranceSequence(a);
                f_UpdateEntranceContactIndicator(a, 0x6C);
                break;
            case 2:
                f_RunMythicalTowerWisdomReturnSequence(a);
                f_UpdateEntranceContactIndicator(a, 0x6C);
                break;
            }
            break;
        case 12:
            f_RunDonglinSections0EAnd0FPurificationDoor(a);
            break;
        case 9:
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

void func_801205E8(void) {
    ((s32 (*)())f_RunCryingDoorMode0Or12EntranceSequence)();
}

void func_80120608(u8 *a) {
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
        a[0x29] = k;
        g_TransitionDirection = (k - a[0x5F]) * 16;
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
    f_UpdateEntranceContactIndicator(a, 0x5D);
}

void func_8012070C(void) {
    ((void (*)())f_RunLaughingDoorEntranceTransition)();
}

void func_8012072C(void) {
    ((void (*)())f_RunCryingDoorEntranceTransition)();
}

void func_8012074C(void) {
    f_UpdateInteriorEntranceDoorTransition();
}

void func_8012076C(void) {
    f_UpdateInteriorEntranceDoorTransition();
}

void func_8012078C(s32 arg0) {
    ((void (*)())f_RunLaughingDoorEntranceTransition)();
    f_UpdateEntranceContactIndicator(arg0, 0x5F);
}

void func_801207BC(u8 *a)
{
    u8 *t;

    if (g_Tomba_statusFlags & 4) {
        f_UpdateInteriorEntranceDoorTransition(a);
    }
    if (g_AreaSection == 0x13) {
        t = *(u8 **)(a + 0x14);
        if (t != NULL && t[4] < 2) {
            t[4] = 2;
            *(u8 **)(a + 0x14) = NULL;
            a[7] = 0;
        }
    } else {
        f_UpdateEntranceContactIndicator(a, 0x67);
    }
}

/* Updates the Mythical Tower of Wisdom entrance effect and its contact indicator. Visibility and lifecycle
 * are gated directly by the tower event state. */
void f_UpdateMythicalTowerEntranceEffect(u8 *a) {
    switch (a[0x5E]) {
    case 0:
        switch (a[5]) {
        case 0:
            if (g_EventMythicalTowerOfWisdom == 1) {
                a[5] = 1;
                f_SpawnMovingTransientEffectAtFixedPosition(0x719, a + 0x2C, -0x20, a + 0x54);
                f_PlaySoundEffect(0xD, -0x1D, 0);
            }
            break;
        case 1:
            if (g_EventMythicalTowerOfWisdom >= 2) {
                a[0x5E] = 1;
                a[5] = 0;
            }
            if (!(g_FrameCounter_u16 & 0xF)) {
                f_PlaySoundEffect(0xD, -0x1D, 0);
            }
            break;
        }
        a[1] = 0;
        break;
    case 1:
        f_RunMythicalTowerWisdomEntranceSequence(a);
        f_UpdateEntranceContactIndicator(a, 0x6C);
        break;
    case 2:
        f_RunMythicalTowerWisdomReturnSequence(a);
        f_UpdateEntranceContactIndicator(a, 0x6C);
        break;
    }
}

#define P (*(s16 **)(a + 0xC0))
void func_80120954(u8 *a)
{
    u8 *g;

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
            g = g_Tomba;
            if (!(g[0x147] & 1)) {
                P[0] = -(rsin(*(s16 *)(g + 0x58)) * 8) >> 12;
                P[1] = (u32)rcos(*(s16 *)(g + 0x58)) >> 9;
            } else {
                P[0] = -(rsin(-*(s16 *)(g + 0x58)) * 8) >> 12;
                P[1] = (u32)rcos(-*(s16 *)(g + 0x58)) >> 9;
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
void func_80120B0C(u8 *a)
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
void func_80120D2C(u8 *a) {
    g_ScratchVectorA.x = M2C_FIELD(M2C_FIELD(a, u8 **, 0xC0), s16 *, 0x2C);
    g_ScratchVectorA.y = M2C_FIELD(M2C_FIELD(a, u8 **, 0xC0), s16 *, 0x30);
    g_ScratchVectorA.z = M2C_FIELD(M2C_FIELD(a, u8 **, 0xC0), s16 *, 0x34);
    MulMatrix0(&g_Camera.m, M2C_FIELD(a, u8 **, 0xC0) + 0x18, &g_ScratchMatrix0_AreaMatrix);
    ApplyRotMatrix(&g_ScratchVectorA, g_ScratchMatrix0_AreaMatrix.t);
    g_ScratchMatrix0_AreaMatrix.t[0] += g_Camera.m.t[0];
    g_ScratchMatrix0_AreaMatrix.t[1] += g_Camera.m.t[1];
    g_ScratchMatrix0_AreaMatrix.t[2] += g_Camera.m.t[2];
    SetRotMatrix(&g_ScratchMatrix0_AreaMatrix);
    SetTransMatrix(&g_ScratchMatrix0_AreaMatrix);
    func_80120B0C(a);
}

#define SH(o) (*(s16 *)(a + (o)))
#define UH_1ff1(o) (*(u16 *)(a + (o)))
#define C (*(u8 **)(a + 0xC0))
extern u16 D_80144FDC[];
void func_80120E0C(u8 *a) {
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
    SH(0x60) = 0xF;
    SH(0x62) = 0x3EFF;
    SH(0x64) = 0x1C00;
    SH(0x66) = 0x1C0F;
    SH(0x68) = 0x2C00;
    SH(0x6A) = 0x2C0F;
    SH(0x6C) = 0x50;
    a[9] = one;
    SH(0x6E) = 0;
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
    SH(0x88) = 0;
    SH(0x8A) = 0;
    SH(0x8C) = 0;
    SH(0x54) = t[0];
    SH(0x56) = t[1];
    SH(0x58) = t[2];
    n = a[3];
    if (n != 0) {
        if (n != one) {
            goto other;
        }
        SH(0x2E) = 0x3500;
    }
    *(s16 *)(C + 0x3A) = UH_1ff1(0x32) + 0x23C0;
    SH(0x32) -= *(u16 *)(C + 0x3A);
    return;
other:
    SH(0x32) -= 0x118;
    *(s16 *)(C + 0x3A) = 0x300;
    SH(0x56) = 0x400;
}

extern u16 g_CameraYaw;
void func_80120FB4(u8 *a) {
    s32 st = a[4];
    switch (st) {
    case 0:
        func_80120E0C(a);
        break;
    case 1:
        if (g_InsideWeaponlessInterior == 0) {
            a[4] = 3;
            break;
        }
        if (a[3] < 2) {
            UH(a, 0x32) = UH(P_7be1(a, 0x10), 0x32);
            UH(P_7be1(a, 0xC0), 0x3A) = UH(a, 0x32) + 0x23C0;
            UH(a, 0x32) -= UH(P_7be1(a, 0xC0), 0x3A);
            UH(a, 0x56) = -g_CameraYaw;
        }
        f_UpdateActorUnscaledModelTransforms(a);
        a[1] = st;
        f_QueueClass4ActorForRender(a);
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(a);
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
    u8 *t = g_Tomba;
    u8 *c = g_CameraState_u8Array;

    switch (a[6]) {
    case 0:
        if (a[0x29] != 0 && t[0x29] != 0 && t[0x17B] == 0) {
            if (g_StoredAppearanceAndPhysics & 0x200) {
                a[6]++;
                f_BeginScriptedInteractionAudio(1, 2);
                f_ResetTombaControlState(t);
                t[4] = 4;
                t[5] = 0x21;
                t[6] = 0;
                f_SetTombaAnimationIfChanged(t, 2, 4);
            }
            f_StartEvent(0x7C);
        }
        break;
    case 1:
        a[6]++;
        c[0x64] = 1;
        *(s16 *)(c + 0x6E) = 0x80;
        *(s16 *)(c + 0x70) = -0x200;
        *(s16 *)(c + 0x6C) = D_801003F8 * 5;
        f_SetCameraFocusPosition(a + 0x2C);
        break;
    case 2:
        if (c[0x66] == 3 && f_StepActorYawTowardAngle(t, (s16)(*(s16 *)(t + 0x140) + 0x800), 0x100) != 0) {
            *(s16 *)(a + 0x40) = 0x18;
            *(s16 *)(a + 0x44) = 0;
            a[6]++;
        }
        break;
    case 3:
        if (--*(s16 *)(a + 0x40) == 0) {
            a[6]++;
        } else {
            *(s32 *)(t + 0x2C) -= *(s16 *)(t + 0x48) * *(s16 *)(a + 0x44);
            *(s32 *)(t + 0x34) -= *(s16 *)(t + 0x4C) * *(s16 *)(a + 0x44);
            if (*(s16 *)(a + 0x44) < 0x2000) {
                *(s16 *)(a + 0x44) += 0x200;
            }
        }
        break;
    case 4:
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
    case 7:
        if (f_StepActorYawTowardAngle(t, *(s16 *)(t + 0x140), 0x100) != 0) {
            *(s16 *)(a + 0x40) = 0x1E;
            *(s16 *)(a + 0x44) = 0x1A00;
            *(s16 *)(a + 0x4A) = -0x1800;
            *(s16 *)(a + 0x50) = 0x1C0;
            a[6]++;
            f_SetTombaAnimationIfChanged(t, 0x69, 0);
        }
        break;
    case 8:
        if (*(s16 *)(a + 0x4A) > 0) {
            t[5] = 0x22;
            a[6]++;
        }
    case 9:
        if (--*(s16 *)(a + 0x40) == 0) {
            a[6]++;
            c[0x64] = 6;
            f_SetTombaAnimationIfChanged(t, 2, 0);
            f_UpdateEvent(0x7C);
        } else {
            *(s32 *)(t + 0x2C) += *(s16 *)(t + 0x48) * *(s16 *)(a + 0x44);
            *(s32 *)(t + 0x34) += *(s16 *)(t + 0x4C) * *(s16 *)(a + 0x44);
            *(s32 *)(t + 0x30) += *(s16 *)(a + 0x4A) << 8;
            *(s16 *)(a + 0x4A) += *(s16 *)(a + 0x50);
        }
        break;
    case 10:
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
    u8 *t = g_Tomba;
    u8 *c = g_CameraState_u8Array;

    switch (a[6]) {
    case 0:
        a[6]++;
        t[4] = 4;
        t[5] = 0x21;
        t[6] = 0;
        f_SetTombaAnimationIfChanged(t, 2, 0);
        *(s16 *)(t + 0x2E) = 0x647D;
        *(s16 *)(t + 0x32) = -0x70C;
        *(s16 *)(t + 0x36) = 0x478C;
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
        if (f_StepActorYawTowardAngle(t, *(s16 *)(t + 0x140), 0x100) != 0) {
            *(s16 *)(a + 0x40) = 0x1E;
            *(s16 *)(a + 0x44) = 0x1A00;
            *(s16 *)(a + 0x4A) = -0x1800;
            *(s16 *)(a + 0x50) = 0x1C0;
            a[6]++;
            f_SetTombaAnimationIfChanged(t, 0x69, 0);
        }
        break;
    case 5:
        if (*(s16 *)(a + 0x4A) > 0) {
            t[5] = 0x22;
            a[6]++;
        }
    case 6:
        if (--*(s16 *)(a + 0x40) == 0) {
            a[6]++;
            f_RestorePreviousCameraMode();
            f_SetTombaAnimationIfChanged(t, 2, 0);
            f_UpdateEvent(0x7C);
        } else {
            *(s32 *)(t + 0x2C) += *(s16 *)(t + 0x48) * *(s16 *)(a + 0x44);
            *(s32 *)(t + 0x34) += *(s16 *)(t + 0x4C) * *(s16 *)(a + 0x44);
            *(s32 *)(t + 0x30) += *(s16 *)(a + 0x4A) << 8;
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
extern s32 func_8013B738();
extern s32 f_SpawnTransientEffectAtFixedPosition();
extern void f_ResetTombaControlState();
extern void SetTexWindow();
extern s32 f_SpawnMovementHintActor();
extern s32 f_OpenInteriorEntranceDoor();
extern void f_ApplyInteriorEntranceDoorMirroredYaw();
extern s32 f_CloseInteriorEntranceDoor();
extern void f_RunActorScriptInterpreter(u8 *);
extern s32 f_TestAndQueueActorForRender(u8 *);
extern void f_LoadActorScript(u8 *, u8 *);
extern void f_QueueClass2Or9ActorForRender(u8 *);
extern s32 f_StepActorYawTowardAngle(u8 *, s32, s32);
extern void f_AdvanceActorAnimationAndStoreCompletion(u8 *);
/* Runs Ghost Sticker reward mode 1. The first eligible completion sets DonglinForestProgress bit 3 and grants
 * item 0x4F; later or already-consumed branches skip the item or use the native health fallback, then
 * complete event 0x7C. */
void f_RunGhostStickerMode1RewardSequence(u8 *a)
{
    u8 *t = g_Tomba;
    u8 *c = g_CameraState_u8Array;

    switch (a[5]) {
    case 0:
        if (a[0x29] != 0 && t[0x29] != 0 && t[0x17B] == 0) {
            if (g_StoredAppearanceAndPhysics & 0x200) {
                a[5]++;
                f_BeginScriptedInteractionAudio(1, 2);
                f_ResetTombaControlState(t);
                t[4] = 4;
                t[5] = 0x21;
                t[6] = 0;
                f_SetTombaAnimationIfChanged(t, 2, 4);
            }
            f_StartEvent(0x7C);
        }
        break;
    case 1:
        a[5]++;
        c[0x64] = 1;
        *(s16 *)(c + 0x6E) = 0x80;
        *(s16 *)(c + 0x70) = -0x200;
        *(s16 *)(c + 0x6C) = D_801003F8 * 5;
        f_SetCameraFocusPosition(a + 0x2C);
        break;
    case 2:
        if (c[0x66] == 3 && f_StepActorYawTowardAngle(t, (s16)(*(s16 *)(t + 0x140) + 0x800), 0x100) != 0) {
            *(s16 *)(a + 0x40) = 0x18;
            *(s16 *)(a + 0x44) = 0;
            a[5]++;
        }
        break;
    case 3:
        if (--*(s16 *)(a + 0x40) == 0) {
            a[5]++;
        } else {
            *(s32 *)(t + 0x2C) -= *(s16 *)(t + 0x48) * *(s16 *)(a + 0x44);
            *(s32 *)(t + 0x34) -= *(s16 *)(t + 0x4C) * *(s16 *)(a + 0x44);
            if (*(s16 *)(a + 0x44) < 0x2000) {
                *(s16 *)(a + 0x44) += 0x200;
            }
        }
        break;
    case 4:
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
    case 5:
        if (f_GrantNonGemPickupReward(a) != 0) {
            a[5] += 2;
        }
        break;
    case 6:
        if (f_GrantPickupHealth(a, 1) != 0) {
            a[7] = 0;
            a[5]++;
        }
        break;
    case 7:
        if (f_StepActorYawTowardAngle(t, *(s16 *)(t + 0x140), 0x100) != 0) {
            *(s16 *)(a + 0x40) = 0x1E;
            *(s16 *)(a + 0x44) = 0x1A00;
            *(s16 *)(a + 0x4A) = -0x1800;
            *(s16 *)(a + 0x50) = 0x1C0;
            a[5]++;
            f_SetTombaAnimationIfChanged(t, 0x69, 0);
        }
        break;
    case 8:
        if (*(s16 *)(a + 0x4A) > 0) {
            t[5] = 0x22;
            a[5]++;
        }
    case 9:
        if (--*(s16 *)(a + 0x40) == 0) {
            a[5]++;
            c[0x64] = 6;
            f_SetTombaAnimationIfChanged(t, 2, 0);
            f_UpdateEvent(0x7C);
        } else {
            *(s32 *)(t + 0x2C) += *(s16 *)(t + 0x48) * *(s16 *)(a + 0x44);
            *(s32 *)(t + 0x34) += *(s16 *)(t + 0x4C) * *(s16 *)(a + 0x44);
            *(s32 *)(t + 0x30) += *(s16 *)(a + 0x4A) << 8;
            *(s16 *)(a + 0x4A) += *(s16 *)(a + 0x50);
        }
        break;
    case 10:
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
    u8 *t = g_Tomba;
    u8 *c = g_CameraState_u8Array;

    switch (a[5]) {
    case 0:
        if (a[0x29] != 0 && t[0x29] != 0 && t[0x17B] == 0) {
            if (g_StoredAppearanceAndPhysics & 0x200) {
                a[5]++;
                f_BeginScriptedInteractionAudio(1, 2);
                f_ResetTombaControlState(t);
                t[4] = 4;
                t[5] = 0x21;
                t[6] = 0;
                f_SetTombaAnimationIfChanged(t, 2, 4);
            }
            f_StartEvent(0x7C);
        }
        break;
    case 1:
        a[5]++;
        c[0x64] = 1;
        *(s16 *)(c + 0x6E) = 0x80;
        *(s16 *)(c + 0x70) = -0x400;
        *(s16 *)(c + 0x6C) = D_801003F8 * 5;
        f_SetCameraFocusPosition(a + 0x2C);
        break;
    case 2:
        if (c[0x66] == 3 && f_StepActorYawTowardAngle(t, *(s16 *)(t + 0x140), 0x100) != 0) {
            *(s16 *)(a + 0x40) = 0x18;
            *(s16 *)(a + 0x44) = 0;
            a[5]++;
        }
        break;
    case 3:
        if (--*(s16 *)(a + 0x40) == 0) {
            a[5]++;
        } else {
            *(s32 *)(t + 0x2C) += *(s16 *)(t + 0x48) * *(s16 *)(a + 0x44);
            *(s32 *)(t + 0x34) += *(s16 *)(t + 0x4C) * *(s16 *)(a + 0x44);
            if (*(s16 *)(a + 0x44) < 0x2000) {
                *(s16 *)(a + 0x44) += 0x200;
            }
        }
        break;
    case 4:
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
    case 5:
        if (f_GrantNonGemPickupReward(a) != 0) {
            a[5] += 2;
        }
        break;
    case 6:
        if (f_GrantPickupHealth(a, 1) != 0) {
            a[7] = 0;
            a[5]++;
        }
        break;
    case 7:
        if (f_StepActorYawTowardAngle(t, (s16)(*(s16 *)(t + 0x140) + 0x800), 0x100) != 0) {
            *(s16 *)(a + 0x40) = 0x1E;
            *(s16 *)(a + 0x44) = 0x1A00;
            *(s16 *)(a + 0x4A) = -0x1800;
            *(s16 *)(a + 0x50) = 0x1C0;
            a[5]++;
            f_SetTombaAnimationIfChanged(t, 0x69, 0);
        }
        break;
    case 8:
        if (*(s16 *)(a + 0x4A) > 0) {
            t[5] = 0x22;
            a[5]++;
        }
    case 9:
        if (--*(s16 *)(a + 0x40) == 0) {
            a[5]++;
            c[0x64] = 6;
            f_SetTombaAnimationIfChanged(t, 2, 0);
            f_UpdateEvent(0x7C);
        } else {
            *(s32 *)(t + 0x2C) -= *(s16 *)(t + 0x48) * *(s16 *)(a + 0x44);
            *(s32 *)(t + 0x34) -= *(s16 *)(t + 0x4C) * *(s16 *)(a + 0x44);
            *(s32 *)(t + 0x30) += *(s16 *)(a + 0x4A) << 8;
            *(s16 *)(a + 0x4A) += *(s16 *)(a + 0x50);
        }
        break;
    case 10:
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
void f_UpdateGhostStickerQuestActor(u8 *a)
{
    s32 st = a[4];
    u8 *g;

    switch (st) {
    case 0:
        a[4] = 1;
        a[0] = 1;
        switch (a[3]) {
        case 0:
            *(s16 *)(a + 0x80) = 0x78;
            *(s16 *)(a + 0x82) = 0xF0;
            *(s16 *)(a + 0x84) = 0xC8;
            *(s16 *)(a + 0x86) = 0x190;
            break;
        case 1:
        case 2:
            *(s16 *)(a + 0x80) = 0x40;
            *(s16 *)(a + 0x82) = 0x80;
            *(s16 *)(a + 0x84) = 0xC8;
            *(s16 *)(a + 0x86) = 0x190;
            break;
        }
        a[0x29] = 0;
        f_ResolveActorAreaPlanePosition(a);
        break;
    case 1:
        switch (a[3]) {
        case 0:
            switch (a[5]) {
            case 0:
                g = (u8 *)&g_GameState;
                if (g[1] == 2 && g[0x1BB] != 0) {
                    a[5] = 2;
                } else {
                    a[5] = 1;
                }
                break;
            case 1:
                f_RunGhostStickerMode0CaptureSequence(a);
                break;
            case 2:
                if (f_RunGhostStickerMode0PortraitResumeSequence(a)) {
                    a[5] = 1;
                    D_800BFA2B_u8 = 0;
                }
                break;
            }
            break;
        case 1:
            f_RunGhostStickerMode1RewardSequence(a);
            break;
        case 2:
            f_RunGhostStickerMode2RewardSequence(a);
            break;
        }
        f_TestAndQueueActorForRender(a);
        a[0x29] = 0;
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

extern s8 D_800BFA2B;
void func_80122204(void *arg0) {
    u8 temp_v1;

    temp_v1 = M2C_FIELD(arg0, u8 *, 5);
    switch (temp_v1) {                              /* irregular */
    case 0:
        if ((g_GameState.pad1[0] == 2) && (g_GameState.pad1[0x1BA] != 0)) {
            M2C_FIELD(arg0, u8 *, 5) = (u8) g_GameState.pad1[0];
            return;
        }
        M2C_FIELD(arg0, u8 *, 5) = 1U;
        return;
    case 1:
        f_RunGhostStickerMode0CaptureSequence(arg0);
        return;
    case 2:
        if (f_RunGhostStickerMode0PortraitResumeSequence(arg0) != 0) {
            M2C_FIELD(arg0, u8 *, 5) = 1U;
            D_800BFA2B = 0;
        }
        return;
    }
}

void func_801222C4(u8 *a) {
    s32 st = a[6];
    u8 *g;
    switch (st) {
    case 0:
        if (g_Tomba_health != 0) {
            g_ScriptedInteractionMode = 2;
            a[0] = 2;
            f_PlaySoundEffect(0x82, 0, 0);
            a[6]++;
            a[0xD] |= 4;
            P_7be1(a, 0xC0)[0x3F] = 0x10;
            if (a[3] == 0) {
                f_UnlockWarpDestinationAndAreaDoor(6, 0x14);
            }
        }
        break;
    case 1:
        if (UH(a, 0xBA) <= 0x200) {
            UH(a, 0xBA) = 0x100;
            UH(a, 0x32) += 0x10;
            a[6]++;
            f_StartEvent(0x1E);
            g = (u8 *)&g_GameState;
            g[0x15B] |= st << a[3];
        } else {
            UH(a, 0xBA) -= 0x1D0;
        }
        break;
    case 2:
        break;
    }
}

/* Lifecycle for indexed Forest Peg actors. Hammering a peg records its persistent bit, starts Take the
 * Grapple (event 0x1E), and unlocks the first associated warp destination. */
void f_UpdateDonglinForestPegActor(u8 *a)
{
    switch (a[4]) {
    case 0:
        if (f_InitializeSinglePartActorModel(a, 0xC, 0x2C) != 0) {
            break;
        }
        *(s16 *)(a + 0x80) = 0x50;
        *(s16 *)(a + 0x82) = 0xA0;
        *(s16 *)(a + 0x84) = 0xFA;
        *(s16 *)(a + 0x86) = 0xFA;
        a[0] = 1;
        a[0x2B] = 0;
        a[4]++;
        if ((D_800BF9CB >> a[3]) & 1) {
            *(s16 *)(a + 0xBA) = 0x100;
            a[0] = 2;
            *(s16 *)(a + 0x32) += 0x10;
            a[0xD] |= 4;
            (*(u8 **)(a + 0xC0))[0x3F] = 0x10;
        }
        break;
    case 1:
        if (f_TestAndQueueActorForRender(a)) {
            f_UpdateActorScaledModelTransforms(a);
        }
        a[0x2B] = 0;
        break;
    case 2:
        f_TestAndQueueActorForRender(a);
        func_801222C4(a);
        f_UpdateActorScaledModelTransforms(a);
        break;
    case 3:
        f_DestroyActor(a);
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
            H_d43e(0x40) = 0xA;
            a[5]++;
        }
        break;
    case 1:
        H_d43e(0x32) += 0xA;
        if (--H_d43e(0x40) == 0) {
            f_UpdateEvent(0x7E);
            a[5]++;
        }
        break;
    case 2:
        if (a[3] != D_800BFA10) {
            H_d43e(0x40) = 0xA;
            a[5]++;
        }
        break;
    case 3:
        H_d43e(0x32) -= 0xA;
        if (--H_d43e(0x40) == 0) {
            a[5] = 0;
        }
        break;
    case 4:
        v = a[0x5F];
        if (v & 2) {
            if (!(v & 1)) {
                H_d43e(0x40) = 0xA;
                a[5]++;
            }
        }
        break;
    case 5:
        if ((*(s32 *)(a + 0x5C) & 0x3000000) == 0x2000000) {
            if (H_d43e(0x40) == 0) {
                a[5]++;
            } else {
                H_d43e(0x40)--;
            }
        } else {
            a[5]--;
        }
        break;
    case 6:
        H_d43e(0x36) -= 0xA;
        if (H_d43e(0x36) <= H_d43e(0x74)) {
            H_d43e(0x36) = H_d43e(0x74);
            a[0x5E] = 0;
            H_d43e(0x40) = 4;
            a[5]++;
        }
        break;
    case 7:
        H_d43e(0x32) += 8;
        if (--H_d43e(0x40) == 0) {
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
    u8 *e;
    u8 *g;

    switch (a[6]) {
    case 0:
        if (a[0x29] != 0) {
            e = g_Tomba;
            a[6] = 1;
            f_ResetTombaControlState(e);
            UH(e, 0x2E) = UH(a, 0x2E);
            UH(e, 0x36) = UH(a, 0x36);
            g_ScriptedInteractionMode = 2;
            f_PlaySoundEffect(0x1A, 0xA, 0);
            H(a, 0x40) = 8;
            g = (u8 *)&g_GameState;
            g[0x1AD] |= 4;
        }
        break;
    case 1:
        if (--H(a, 0x40) == -1) {
            H(a, 0x40) = 0x3C;
            a[6]++;
        } else {
            UH(a, 0x32) += 8;
        }
        break;
    case 2:
        if (--H(a, 0x40) == -1) {
            a[6] = 0;
            a[5]++;
            g_ScriptedInteractionMode = 0;
        }
        break;
    }
}

void func_80122878(u8 *a) {
    if (g_TimeStopped != 0 || a[5] != 6) {
        goto out;
    }
    switch (a[6]) {
    case 0:
        a[6]++;
        a[0] = 1;
        H(a, 0x40) = 0x1E;
        if (H(a, 0x42) >= 0x5A) {
            func_80141198(a);
            H(a, 0x42) = 0;
        }
        break;
    case 1:
        if (--H(a, 0x40) == -1) {
            H(P_7be1(a, 0xC0), 2) = 0;
            H(P_7be1(a, 0xC0), 0) = 0;
            a[4] = 1;
        } else {
            H(P_7be1(a, 0xC0), 2) = (g_FrameCounter_u16 & 1) * 6;
            H(P_7be1(a, 0xC0), 0) = ((rand() & 3) - 2) * 6;
        }
        H(a, 0x42)++;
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
void f_UpdateDonglinSwitchActor(u8 *a)
{
    s16 t;

    switch (a[4]) {
    case 0:
        switch (a[3]) {
        case 0:
        case 1:
            if (f_InitializeSinglePartActorModel(a, 0xC, 0x29) != 0) {
                break;
            }
            *(s16 *)(a + 0x80) = 0x64;
            *(s16 *)(a + 0x82) = 0xC8;
            *(s16 *)(a + 0x84) = 0x9A;
            *(s16 *)(a + 0x86) = 0x9A;
            a[0] = 1;
            a[0x29] = 0;
            *(s16 *)(a + 0x54) = 0;
            *(s16 *)(a + 0x56) = 0;
            *(s16 *)(a + 0x58) = 0;
            a[4]++;
            if (a[3] == 1 && g_EventSwitchWithDonglin < 2) {
                f_StartEvent(0x7E);
                t = *(s16 *)(a + 0x36);
                *(s16 *)(a + 0x36) = 0x21A0;
                a[0x5E] = 1;
                a[0x5F] = 0;
                a[5] = 4;
                *(s16 *)(a + 0x32) -= 0x20;
                *(s16 *)(a + 0x74) = t;
                break;
            }
            a[0x5E] = 0;
            if (a[3] == D_800BFA10) {
                a[5] = 2;
                *(s16 *)(a + 0x32) += 0x64;
            }
            break;
        case 2:
            if (f_InitializeSinglePartActorModel(a, 0xC, 0x2B) != 0) {
                break;
            }
            *(s16 *)(a + 0x80) = 0xE0;
            *(s16 *)(a + 0x82) = 0x1C0;
            *(s16 *)(a + 0x84) = 0x10;
            *(s16 *)(a + 0x86) = 0x40;
            *(s16 *)(a + 0x56) = 0x800;
            a[0] = 1;
            *(s16 *)(a + 0x54) = 0;
            *(s16 *)(a + 0x58) = 0;
            a[4]++;
            if (D_800BFA1D & 4) {
                a[5] = 1;
                *(s16 *)(a + 0x32) += 0x40;
            }
            break;
        case 3:
            if (f_InitializeSinglePartActorModel(a, 0xC, 0x46) != 0) {
                break;
            }
            *(s16 *)(a + 0x80) = 0x64;
            *(s16 *)(a + 0x82) = 0xC8;
            a[0] = 1;
            *(s16 *)(a + 0x84) = 0x4D;
            *(s16 *)(a + 0x86) = 0x4D;
            *(s16 *)(a + 0x54) = 0;
            *(s16 *)(a + 0x56) = 0;
            *(s16 *)(a + 0x58) = 0;
            *(s16 *)(a + 0x42) = 0;
            a[4]++;
            break;
        }
        break;
    case 1:
        switch (a[3]) {
        case 0:
        case 1:
            f_UpdateDonglinSwitchMechanismState(a);
            break;
        case 2:
            if (a[5] == 0) {
                f_RunDonglinSwitchActivationCutscene(a);
            }
            break;
        case 3:
            *(s16 *)(a + 0x42) += 1;
            break;
        }
        if (f_TestAndQueueActorForRender(a) != 0) {
            f_UpdateActorUnscaledModelTransforms(a);
        }
        a[0x29] = 0;
        break;
    case 2:
        if (a[3] == 3) {
            func_80122878(a);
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

void func_80122CAC(u8 *a)
{
    switch (a[4]) {
    case 0:
        *(s16 *)(a + 0x80) = 0x8C;
        *(s16 *)(a + 0x82) = 0x118;
        *(s16 *)(a + 0x84) = 0x190;
        *(s16 *)(a + 0x86) = 0x320;
        a[8] = 0;
        a[9] = 0;
        a[0] = 1;
        a[0xB] = 0;
        a[0x5E] = 0;
        a[0x29] = 0;
        a[0x2A] = 0x12;
        a[4]++;
        break;
    case 1:
        f_TestAndQueueActorForRender(a);
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void func_80122D64(u8 *a) {
    if (f_InitializeSinglePartActorModel(a, 0xC, 0x2B) == 0) {
        a[0] = 1;
        M2C_FIELD(a, s16 *, 0x80) = 0xE0;
        M2C_FIELD(a, s16 *, 0x82) = 0x1C0;
        M2C_FIELD(a, s16 *, 0x84) = 0x10;
        M2C_FIELD(a, s16 *, 0x86) = 0x40;
        M2C_FIELD(a, s16 *, 0x54) = 0;
        M2C_FIELD(a, s16 *, 0x56) = 0x800;
        M2C_FIELD(a, s16 *, 0x58) = 0;
        a[4]++;
        if (D_800BFA1D & 4) {
            a[5] = 1;
            M2C_FIELD(a, s16 *, 0x32) += 0x40;
        }
    }
}

void func_80122E00(void *arg0) {
    if (M2C_FIELD(arg0, u8 *, 5) == 0) {
        ((void (*)())f_RunDonglinSwitchActivationCutscene)();
    }
}

void func_80122E30(u8 *p)
{
    if (f_InitializeSinglePartActorModel(p, 0xC, 0x46) == 0) {
        p[0] = 1;
        *(s16 *)(p + 0x80) = 100;
        *(s16 *)(p + 0x82) = 200;
        *(s16 *)(p + 0x84) = 0x4D;
        *(s16 *)(p + 0x86) = 0x4D;
        *(s16 *)(p + 0x54) = 0;
        *(s16 *)(p + 0x56) = 0;
        *(s16 *)(p + 0x58) = 0;
        *(s16 *)(p + 0x42) = 0;
        p[4]++;
    }
}

typedef struct { s16 v; } S16S;
static inline void setv(u8 *a, s32 x, s16 n) {
    { s32 q = ((x - *(s16 *)(a + 0x2E)) << 4) / n;
    { register s32 t __asm__("$3") = n; *(s16 *)(a + 0x40) = t; }
    ((struct { u8 pad[0x48]; s16 v; } *)a)->v = q; }
    { register s32 m __asm__("$4") = *(s16 *)(a + 0x36); register s32 e __asm__("$3") = *(s16 *)(a + 0x40); *(s16 *)(a + 0x4C) = (((s16)g_TombaZ_s8Array - m) << 4) / e; }
}
s32 func_80122EA0(u8 *a) {
    s32 one = 1;
    switch (a[0x78]) {
    case 0:
        do {
            a[0x78] = one;
        } while (0);
        setv(a, (s16)g_TombaX_s8Array, 0x10);
        f_SetActorAnimationIfChanged(a, 3, 4);
        break;
    case 1:
        if (*(s16 *)(a + 0x40) == 0) {
            *(s16 *)(a + 0xB8) = 0;
            *(s16 *)(a + 0xBA) = 0;
            *(s16 *)(a + 0xBC) = 0;
            f_AddItemWithMessage(0x5F, 1);
            return 1;
        }
        (*(u16 *)(a + 0x40))--;
        *(s32 *)(a + 0x2C) += *(s16 *)(a + 0x48) << 12;
        *(s32 *)(a + 0x34) += *(s16 *)(a + 0x4C) << 12;
        *(u16 *)(a + 0xB8) -= 0x100;
        *(u16 *)(a + 0xBA) -= 0x100;
        *(u16 *)(a + 0xBC) -= 0x100;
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
void func_80123018(u8 *a)
{
    u8 *g;
    u8 *st;
    u8 *e;

    switch (a[4]) {
    case 0:
        if (g_EventBaronTurnedToStone == 0xFF) {
            a[4] = 3;
            break;
        }
        g = g_FileTable_u8Array;
        if (f_InitializeMultiPartActorModel(a, 0x12, *(s32 *)(g + 0x14), D_800A43E8) != 0) {
            break;
        }
        *(s32 *)(a + 0x3C) = *(s32 *)(g + 0x18);
        f_StartActorSkeletalAnimation(a, D_8001B354, 9);
        *(s16 *)(a + 0x80) = 0xF0;
        *(s16 *)(a + 0x82) = 0x1E0;
        *(s16 *)(a + 0x84) = 0x88;
        *(s16 *)(a + 0x86) = 0x100;
        *(s16 *)(a + 0x56) = 0x100;
        a[0x18] = 0x38;
        a[0x19] = 0x3C;
        a[0] = 1;
        a[0x29] = 0;
        a[0x2B] = 0;
        *(s16 *)(a + 0x54) = 0;
        *(s16 *)(a + 0x58) = 0;
        a[0xB] = 1;
        a[0x1A] = 0x40;
        a[4]++;
        break;
    case 1:
        f_TestAndQueueActorForRender(a);
        switch (a[5]) {
        case 0:
            st = g_SceneState_u8Array;
            if (*(s32 *)(st + 0x4C) & 0x80) {
                a[5] = 1;
                break;
            }
            e = g_Tomba;
            switch (a[6]) {
            case 0:
                if (a[0x2B] == 3) {
                    a[6] = 1;
                    e[4] = 4;
                    e[5] = 0x21;
                    e[6] = 0;
                    e[0x61] = 0;
                    if (g_EventBaronTurnedToStone == 0) {
                        f_BeginScriptedInteractionAudio(1, 4);
                        f_InitializeActorScript(a, D_8001B354, D_80145000);
                    } else {
                        f_BeginScriptedInteractionAudio(1, 2);
                        f_InitializeActorScript(a, D_8001B354, D_801450D0);
                    }
                    a[0x70] = 1;
                }
                break;
            case 1:
                f_RunActorScriptInterpreter(a);
                if (a[0x70] == 0xFF) {
                    f_EndScriptedInteractionAudio();
                    st[1] = 0;
                    a[6] = 0;
                }
                break;
            }
            break;
        case 2:
            f_AdvanceActorAnimationAndStoreCompletion(a);
        case 1:
            switch (a[6]) {
            case 0:
                a[6]++;
                f_InitializeActorScript(a, D_8001B354, D_80145100);
                a[0x70] = 1;
                break;
            case 1:
                f_RunActorScriptInterpreter(a);
                if (a[0x70] == 0xFF) {
                    f_EndScriptedInteractionAudio();
                    a[4] = 3;
                }
                break;
            }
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

#define MOD3318(d, k) \
    t = ((d) * (k)) / 128; \
    v = t; \
    if (t > 0xFF) { \
        v = 0xFF; \
    } \
    (d) = v
void func_80123318(u8 *a, u8 *p, u8 *end)
{
    u8 v;
    s32 t;
    u8 *p_p = p;

    while (p_p < end) {
        switch (p_p[7] & 0xFC) {
        case 0x34:
            MOD3318(p_p[4], a[0x18]);
            MOD3318(p_p[0x10], a[0x18]);
            MOD3318(p_p[0x1C], a[0x18]);
            MOD3318(p_p[5], a[0x19]);
            MOD3318(p_p[0x11], a[0x19]);
            MOD3318(p_p[0x1D], a[0x19]);
            MOD3318(p_p[6], a[0x1A]);
            MOD3318(p_p[0x12], a[0x1A]);
            MOD3318(p_p[0x1E], a[0x1A]);
            p_p += 0x28;
            break;
        case 0x3C:
            MOD3318(p_p[4], a[0x18]);
            MOD3318(p_p[0x10], a[0x18]);
            MOD3318(p_p[0x1C], a[0x18]);
            MOD3318(p_p[0x28], a[0x18]);
            MOD3318(p_p[5], a[0x19]);
            MOD3318(p_p[0x11], a[0x19]);
            MOD3318(p_p[0x1D], a[0x19]);
            MOD3318(p_p[0x29], a[0x19]);
            MOD3318(p_p[6], a[0x1A]);
            MOD3318(p_p[0x12], a[0x1A]);
            MOD3318(p_p[0x1E], a[0x1A]);
            MOD3318(p_p[0x2A], a[0x1A]);
            p_p += 0x34;
            break;
        }
    }
}

extern u8 D_800E806E;
s32 func_80123860(u8 *a) {
    u8 *c;
    switch (a[0x78]) {
    case 0:
        a[0x78]++;
        c = g_CameraState_u8Array;
        H(c, 0x70) = 0;
        c[0x64] = 1;
        H(c, 0x6E) = 0xC0;
        H(c, 0x6C) = D_801003F8 * 35 / 10;
        f_SetCameraFocusPosition(a + 0x2C);
        break;
    case 1:
        if (D_800E806E == 3) {
            return 1;
        }
        break;
    }
    if (!(UH(a, 0x40) & 0xF)) {
        f_PlaySoundEffect(0x38, 0, 0);
    }
    UH(a, 0x40)++;
    return 0;
}

s32 func_80123948(u8 *a)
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

extern s32 D_800BF854;
s32 func_80123A08(void) {
    D_800BF854 = 0;
    return 1;
}

extern s32 D_800BF854;
s32 func_80123A18(void) {
    return D_800BF854 == 1;
}

s32 func_80123A30(void *arg0) {
    M2C_FIELD(arg0, u8 *, 5) = (u8) (M2C_FIELD(arg0, u8 *, 5) + 1);
    f_BeginScriptedInteractionAudio(1, 3);
    return 1;
}

s32 func_80123A60(u8 *p)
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

s32 func_80123AC4(u8 *a) {
    switch (a[0x78]) {
    case 0:
        a[0x78] = 1;
        H(a, 0x42) = 0x1E;
    case 1:
        if (g_FrameCounter_u16 & 1) {
            a[0xB] = 0;
        } else {
            a[0xB] = 1;
        }
        if (--H(a, 0x42) == -1) {
            a[0x78]++;
        }
        break;
    case 2:
        a[0xB] = 0;
        return 1;
    }
    if (!(UH(a, 0x40) & 0xF)) {
        f_PlaySoundEffect(0x38, 0, 0);
    }
    UH(a, 0x40)++;
    return 0;
}

s32 func_80123BB8(u8 *p)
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
s32 func_80123BE8(u8 *p)
{
    u16 x = g_TombaX_s8Array;
    u16 z = g_TombaZ_s8Array;

    *(s16 *)(p + 0x58) = 0;
    *(s16 *)(p + 0x2E) = x + 0xC4;
    *(s16 *)(p + 0x36) = z + 0xC4;
    return 1;
}

void func_80123C14(void *a0)
{
    s32 t = g_UiPrimitiveCursor;

    f_BuildActorModelPartPrimitives(a0, 1);
    func_80123318(a0, t, g_UiPrimitiveCursor);
}

s32 func_80123C64(u8 *a) {
    u8 *e = g_Tomba;
    switch (a[6]) {
    case 0:
        if (g_AreaSection != 0) return 1;
        *(s16 *)(a + 0x40) = 8;
        a[6] = 1;
        *(s16 *)(a + 0x32) -= 0x190;
        *(s16 *)(e + 0x2E) = *(u16 *)(a + 0x2E);
        *(s16 *)(e + 0x32) = *(u16 *)(a + 0x32) - *(u16 *)(e + 0x84);
        *(s16 *)(e + 0x36) = *(u16 *)(a + 0x36);
        break;
    case 1:
        if (--*(s16 *)(a + 0x40) == -1) {
            *(s16 *)(a + 0x40) = 0x28;
            a[6]++;
        }
        break;
    case 2:
        *(s16 *)(a + 0x32) += 0xA;
        *(s16 *)(e + 0x32) += 0xA;
        if (--*(s16 *)(a + 0x40) == 0) {
            a[6]++;
        }
        break;
    case 3:
        e[4] = 4;
        e[5] = 0x24;
        e[6] = 4;
        e[7] = 0;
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

s32 func_80123E30(u8 *a) {
    u8 *p = g_Tomba;
    u8 *e;
    s32 s = a[6];
    switch (s) {
    case 0:
        if (p[0x2A] == 1 && H(p,0x2E) > H(a,0x2E)) {
            H(p,0x2E) = H(a,0x2E);
            H(p,0x36) = H(a,0x36);
            if (p[0x29] != 0 && p[0x17B] == 0) {
                e = (u8 *)g_SceneState;
                if (((s8 *)e)[5] == 0 && e[0x31] == 0) {
                    g_ScriptedInteractionMode = 2;
                    H(a,0x40) = 0xF;
                    a[6]++;
                    f_SetTombaAnimationIfChanged(p, 2, 6);
                    p[4] = 4;
                    p[5] = 0x21;
                    p[6] = 0;
                    H(p,0x56) = 0x570;
                }
            }
        }
        break;
    case 1:
        H(a,0x32) -= 0xA;
        H(p,0x32) -= 0xA;
        if (--H(a,0x40) == -1) {
            a[6]++;
        }
        break;
    case 2:
        g_GameplayPhase = 3;
        {
            u8 *e2 = (u8 *)g_SceneState;
            e2[0x31] = 1;
            e2[7] = s;
            H(e2,0x32) = 0x506;
        }
        a[6]++;
        break;
    case 3:
        H(a,0x32) -= 0xA;
        H(p,0x32) -= 0xA;
        break;
    }
    if (a[6] != 0 && (u16)(*(u16 *)g_FrameCounter % 10) == 0) {
        f_PlaySoundEffect(0x27, -0x10, -0x28);
    }
}

void func_80124058(u8 *a)
{
    switch (a[4]) {
    case 0:
        switch (a[5]) {
        case 0:
            if (f_InitializeSinglePartActorModel(a, 0xC, 0x37) != 0) {
                break;
            }
            *(s16 *)(a + 0x80) = 0x12C;
            *(s16 *)(a + 0x82) = 0x258;
            *(s16 *)(a + 0x54) = 0;
            *(s16 *)(a + 0x58) = 0;
            a[0] = 1;
            *(s16 *)(a + 0x84) = 0;
            *(s16 *)(a + 0x86) = 0x40;
            a[5]++;
            f_ResolveActorAreaPlanePosition(a);
            f_ResolveActorTerrainSurfaceOrientation(a);
            *(s16 *)(a + 0x56) = g_GroundYaw_u16;
            break;
        case 1:
            if (func_80123C64(a)) {
                a[4] = 1;
                a[5] = 0;
                a[6] = 0;
            }
            goto common;
        }
        break;
    case 1:
        func_80123E30(a);
    common:
        f_TestAndQueueActorForRender(a);
        f_UpdateActorUnscaledModelTransforms(a);
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(a);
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
s32 func_80124BCC(u8 *a);
void func_80124198(u8 *a)
{
    s32 i;
    s32 k;
    s32 r;
    u16 *d;
    u8 *q;

    switch (a[4]) {
    case 0:
        H(a, 0x74) = a[3];
        k = H(a, 0x74);
        if (k < 0x14) {
            H(a, 0x60) = D_8014530C[k];
            a[3] = 0;
        } else if (k < 0x1E) {
            u16 v = D_8014532C[k - 0x14];
            a[3] = 1;
            H(a, 0x60) = v;
        } else if (k < 0x28) {
            u16 v = D_80145334[k - 0x1E];
            a[3] = 2;
            H(a, 0x60) = v;
        } else if (k < 0x32) {
            a[3] = 3;
            H(a, 0x54) = 0;
            H(a, 0x56) = 0x400;
            H(a, 0x58) = 0;
        } else {
            a[3] = 4;
            H(a, 0x54) = 0;
            H(a, 0x56) = 0;
            H(a, 0x58) = 0x800;
        }
        a[8] = D_80145300[a[3] * 2];
        if (g_FreeModelPartCount < a[8]) {
            a[4] = 3;
            break;
        }
        a[9] = a[8];
        a[4]++;
        a[0xD] = 0;
        a[0xB] = 0;
        d = D_801452EC[a[3]];
        for (i = 0; i < a[8]; i++) {
            q = f_AllocateActorModelPart();
            PT_d090(a, i) = q;
            H(q, 6) = *d++;
            H(PT_d090(a, i), 0) = *d++;
            H(PT_d090(a, i), 2) = *d++;
            H(PT_d090(a, i), 4) = *d++;
            H(PT_d090(a, i), 8) = 0;
            H(PT_d090(a, i), 0xA) = 0;
            H(PT_d090(a, i), 0xC) = 0;
            f_SetActorPartModel(PT_d090(a, i), 0xC, (s16)*d++);
        }
        if (a[3] < 3) {
            a[0] = 1;
        } else {
            a[0] = 2;
        }
        r = U(a, 0x58);
        H(a, 0x58) = 0;
        if ((u8)(a[3] - 2) < 2) {
            u8 *g = (u8 *)&g_GameState;
            a[0xBF] = g[0x1A0];
            if (g[0x1A0] != 0) {
                r += 0x800;
            }
        }
        {
            s32 m = r & 0xFFF;
            r = (s16)m;
            if (m == 0) {
                a[0x5E] = 0;
                H(a, 0x84) = 0x82;
            } else {
                a[0x5E] = 1;
                H(a, 0x84) = 0x64;
            }
        }
        H(a, 0x80) = 0xBE;
        H(a, 0x82) = 0x17C;
        H(a, 0x86) = 0xE6;
        H(PT_d090(a, a[9] - 1), 0xC) = r;
        f_UpdateActorSequentialAxisModelTransforms(a);
        H(a, 0x6A) = 0;
        H(a, 0x76) = U(PT_d090(a, a[9] - 1), 0x2C);
        H(a, 0x78) = U(PT_d090(a, a[9] - 1), 0x30);
        H(a, 0x7A) = U(PT_d090(a, a[9] - 1), 0x34);
        H(a, 0x7C) = 0;
        break;
    case 1:
        if (g_TimeStopped == 0) {
            switch (a[3]) {
            case 0:
            case 1:
                func_80124CEC(a);
                break;
            case 2:
                func_80124AA0(a);
                break;
            case 3:
                func_80124DE0(a);
                break;
            case 4:
                break;
            }
        }
        if (func_80124BCC(a) != 0) {
            a[1] = 1;
            f_QueueClass4ActorForRender(a);
            f_UpdateActorSequentialAxisModelTransforms(a);
            if (H(a, 0x7C) != 0) {
                { u8 *t = g_Tomba; U(t, 0x32) += U(PT_d090(a, a[9] - 1), 0x30) - U(a, 0x78); }
            }
            H(a, 0x78) = U(PT_d090(a, a[9] - 1), 0x30);
        }
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

#define P_faf2(a, o) (*(u8 **)((a) + (o)))
void func_8012462C(u8 *a)
{
    s16 y = H(P_faf2(a, 0xC0), 8);

    switch (a[7]) {
    case 1:
        if (a[3] == 0) {
            H(a, 0x4E) = 0x20;
            H(a, 0x42) = 2;
            H(a, 0x48) = 0;
            H(a, 0x40) = 0xB;
            f_PlaySoundEffect(0x87, 0, 0);
        } else {
            H(a, 0x4E) = 0x10;
            H(a, 0x40) = 0xB;
            H(a, 0x48) = 0;
            H(a, 0x42) = 3;
        }
        a[7]++;
        break;
    case 2:
        H(a, 0x48) += H(a, 0x4E);
        y += H(a, 0x48) >> 4;
        if (y >= H(a, 0x40)) {
            y = H(a, 0x40);
            if (--H(a, 0x42) != 0) {
                H(a, 0x48) = -H(a, 0x48);
            } else {
                a[7] = 0;
            }
        }
        break;
    case 3:
        if (a[3] == 0) {
            H(a, 0x48) = 0x10;
            H(a, 0x4E) = -0x20;
            H(a, 0x42) = 2;
        } else {
            H(a, 0x48) = 0x10;
            H(a, 0x4E) = -0x10;
            H(a, 0x42) = 3;
        }
        H(a, 0x40) = 0;
        a[7]++;
        break;
    case 4:
        H(a, 0x48) += H(a, 0x4E);
        y += H(a, 0x48) >> 4;
        if (y <= H(a, 0x40)) {
            y = H(a, 0x40);
            if (--H(a, 0x42) != 0) {
                H(a, 0x48) = -H(a, 0x48);
            } else {
                a[7] = 0;
            }
        }
        break;
    }
    if (a[0x29] != 0 && H(P_faf2(a, 0xC0), 8) < y && !(g_Tomba[0x145] & 1) && g_Tomba[0x164] == 0) {
        H(a, 0x7C) = 1;
    } else {
        H(a, 0x7C) = 0;
    }
    H(P_faf2(a, 0xC0), 8) = y;
    H(P_faf2(a, 0xC4), 8) = y;
    if (a[3] == 2) {
        H(P_faf2(a, 0xC8), 8) = y;
    }
}

#define O(a) (*(u8 **)((a) + 0xC0))
void func_801248B4(u8 *a)
{
    if (a[0x2B] != 0) {
        H(a, 0x6A) = 1;
        H(O(a), 0xA) = 0;
        if (a[3] == 1) {
            H(a, 0x58) = 0;
        } else {
            H(O(a), 0xC) = 0;
        }
    }
    switch (H(a, 0x6A)) {
    case 1:
        if (a[3] == 0) {
            H(a, 0x4A) = 4;
            H(a, 0x6C) = 4;
            H(a, 0x6E) = 0xF;
        } else {
            H(a, 0x4A) = 8;
            H(a, 0x6C) = 8;
            H(a, 0x6E) = 0x1E;
        }
        if (rand() & 1) {
            H(a, 0x4A) = -H(a, 0x4A);
        }
        H(a, 0x6A)++;
        break;
    case 2:
        H(O(a), 0xA) += H(a, 0x4A);
        if ((u16)(H(O(a), 0xA) + H(a, 0x6C)) > H(a, 0x6C) * 2) {
            if (H(a, 0x4A) > 0) {
                H(O(a), 0xA) = H(a, 0x6C);
            } else {
                H(O(a), 0xA) = -H(a, 0x6C);
            }
            if (--H(a, 0x6C) < 3) {
                H(a, 0x6C) = 2;
            }
            H(a, 0x4A) = -H(a, 0x4A);
        }
        if (--H(a, 0x6E) <= 0) {
            H(O(a), 0xA) = 0;
            H(a, 0x6A) = 0;
        }
        if (a[3] == 1) {
            H(a, 0x58) = *(u16 *)(O(a) + 0xA) * 4;
        } else {
            H(O(a), 0xC) = *(u16 *)(O(a) + 0xA) * 4;
        }
        break;
    }
}

void func_80124D70();
/* func_80124CEC, inlined */
static inline void func_80124CEC_inl(void *arg0) {
    u8 temp_v0;

    if (M2C_FIELD(arg0, u8 *, 0x5E) == 0) {
        if (M2C_FIELD(arg0, u8 *, 5) == 0) {
            func_80124D70(arg0);
            goto block_6;
        }
    } else if (M2C_FIELD(arg0, u8 *, 5) == 0) {
        temp_v0 = M2C_FIELD(arg0, u8 *, 0x29);
        if (temp_v0 != 0) {
            M2C_FIELD(arg0, u8 *, 0x2B) = temp_v0;
        }
block_6:
        func_801248B4(arg0);
    }
    M2C_FIELD(arg0, u8 *, 0x29) = 0U;
    M2C_FIELD(arg0, u8 *, 0x2B) = 0U;
}
void func_80124AA0(u8 *a0)
{
    u8 *a = a0;
    if (D_800BFA10 != a[0xBF]) {
        u8 f;
        *(u16 *)(((PartsOwner *)a)->parts[a[9] - 1] + 0xC) += 0x800;
        *(u16 *)(((PartsOwner *)a)->parts[a[9] - 1] + 0xC) &= 0xFFF;
        f = a[0x5E] ^ 1;
        a[0xBF] ^= 1;
        a[0x5E] = f;
        if (f == 0) {
            *(s16 *)(a + 0x84) = 0x82;
        } else {
            *(s16 *)(a + 0x84) = 0x64;
        }
        a[5] = 0;
        a[6] = 0;
        a[7] = 0;
    }
    func_80124CEC_inl(a);
}

typedef struct { s16 x, y, z; } D3;
typedef struct { u8 pad[0xC0]; u8 *parts[4]; } PartsActor;
extern u8 g_TombaZone_s8Array;
s32 func_80124BCC(u8 *a)
{
    D3 d;

    if (a[3] >= 3) {
        return 1;
    }
    if (*(s16 *)(a + 0x60) == 0x400) {
        if ((u32)(g_TombaZone_s8Array - 1) < 13) {
            return 0;
        }
        if (g_AreaSection == 0x13) {
            return 0;
        }
    }
    d.x = *(u16 *)(((PartsActor *)a)->parts[a[9] - 1] + 0x2C) - *(u16 *)(a + 0x2E);
    d.y = *(u16 *)(((PartsActor *)a)->parts[a[9] - 1] + 0x30) - *(u16 *)(a + 0x32);
    d.z = *(u16 *)(((PartsActor *)a)->parts[a[9] - 1] + 0x34) - *(u16 *)(a + 0x36);
    if (f_TestActorVisibilityWithXYZOffset(a, 0, 0, 0)) {
        return 1;
    }
    return f_TestActorVisibilityWithXYZOffset(a, d.x, d.y, d.z) != 0;
}

void func_80124CEC(void *arg0) {
    u8 temp_v0;

    if (M2C_FIELD(arg0, u8 *, 0x5E) == 0) {
        if (M2C_FIELD(arg0, u8 *, 5) == 0) {
            func_80124D70();
            goto block_6;
        }
    } else if (M2C_FIELD(arg0, u8 *, 5) == 0) {
        temp_v0 = M2C_FIELD(arg0, u8 *, 0x29);
        if (temp_v0 != 0) {
            M2C_FIELD(arg0, u8 *, 0x2B) = temp_v0;
        }
block_6:
        func_801248B4(arg0);
    }
    M2C_FIELD(arg0, u8 *, 0x29) = 0U;
    M2C_FIELD(arg0, u8 *, 0x2B) = 0U;
}

extern u8 D_80142028[];
extern u8 D_8014D798[];
void func_80124D70(u8 *p)
{
    switch (p[6]) {
    case 0:
        if (p[0x29]) {
            p[6] = 1;
            p[7] = 1;
        }
        break;
    case 1:
        if (p[0x29] == 0) {
            p[6] = 0;
            p[7] = 3;
        }
        break;
    }
    func_8012462C(p);
}

typedef struct {
    u8 pad[0xC0];
    u8 *parts[2];
} PT;
void func_80124DE0(u8 *a) {
    switch (a[5]) {
    case 0:
        if (a[0xBF] != D_800BFA10) {
            H(a, 0x40) = 8;
            a[5]++;
        }
        break;
    case 1:
        UH(((PT *)a)->parts[a[9] - 1], 0xC) += 0x100;
        UH(((PT *)a)->parts[a[9] - 1], 0xC) &= 0xFFF;
        if (--H(a, 0x40) == 0) {
            a[5] = 0;
            a[0xBF] ^= 1;
            f_PlaySoundEffect(0x1A, -8, 0);
        }
        break;
    }
}

extern u8 D_800BFAB5;
extern u16 D_80145340[][6];
s32 func_80124ED4(u8 *a) {
    u16 *t;
    u16 *p;

    if (f_InitializeSinglePartActorModel(a, 0xC, 0xC) != 0) {
        return 0;
    }
    a[0] = 1;
    H(a, 0x80) = 0x60;
    H(a, 0x82) = 0xC0;
    H(a, 0x84) = 0xB4;
    H(a, 0x86) = 0x168;
    a[0x29] = 0;
    if (D_800BFAB5 == 0) {
        W_d1fb(a, 0x10) = func_8011AC9C(a);
        t = D_80145340[a[3]];
        p = (u16 *)(a + 0x60);
        UH(a, 0x2E) = p[0] = t[0];
        UH(a, 0x32) = p[1] = t[1];
        UH(a, 0x36) = p[2] = t[2];
        f_ResolveActorAreaPlanePosition(a);
        f_ApplyAreaPlaneDirectionToActor(a);
        p[4] = t[3];
        p[5] = t[4];
        p[6] = t[5];
        p[3] = 0;
        p[7] = g_GroundYaw_u16;
        a[0x5E] = 0;
        H(a, 0x56) = g_GroundYaw_u16;
        H(a, 0x58) = 0;
        H(a, 0x54) = 0;
        a[4] = 1;
    } else {
        a[4] = 3;
    }
}

extern s16 g_GroundYaw;
void func_80125010(u8 *a) {
    s16 *p;
    s32 vis;
    s16 r;
    s16 old;
    s16 new;
    if (D_800BFAB5 != 0) {
        a[0x5E] = 1;
        a[4] = 2;
        return;
    }
    vis = 0;
    if (*(u8 **)(a + 0x10) != 0) {
        vis = (*(u8 **)(a + 0x10))[1];
    }
    p = (s16 *)(a + 0x60);
    old = p[3];
    new = old + p[5];
    p[3] = new;
    if (a[1] != 0) {
        if (old < 0x800 && new >= 0x800) {
            f_PlaySoundEffect(0x86, 0, 0);
        } else if (p[3] >= 0x1000) {
            p[3] = 0;
            f_PlaySoundEffect(0x86, 0, 0);
        }
    }
    r = (rsin(p[3]) * p[4]) >> 12;
    *(s16 *)(*(u8 **)(a + 0xC0) + 0xC) = r;
    *(s16 *)(a + 0x32) = p[1] + ((rcos(r) * p[6]) >> 12);
    r = (-rsin(r) * p[6]) >> 12;
    *(s16 *)(a + 0x2E) = p[0] + ((rcos(p[7]) * r) >> 12);
    *(s16 *)(a + 0x36) = p[2] + ((-rsin(p[7]) * r) >> 12);
    f_ResolveActorAreaPlanePosition(a);
    f_ApplyAreaPlaneDirectionToActor(a);
    *(s16 *)(a + 0x56) = (u16)g_GroundYaw;
    if (a[1] != 0 || vis != 0) {
        f_UpdateActorUnscaledModelTransforms(a);
    }
}

void func_801251E8(u8 *a)
{
    switch (a[4]) {
    case 0:
        func_80124ED4(a);
        break;
    case 1:
        f_TestAndQueueActorForRender(a);
        func_80125010(a);
        a[0x29] = 0;
        break;
    case 2:
        a[4]++;
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void func_80125284(void *arg0) {
    u8 temp_v1;

    temp_v1 = M2C_FIELD(arg0, u8 *, 4);
    switch (temp_v1) {                              /* irregular */
    case 0:
        if (f_InitializeSinglePartActorModel(arg0, 0xC, 0x1F) == 0) {
            M2C_FIELD(arg0, u8 *, 4) = (u8) (M2C_FIELD(arg0, u8 *, 4) + 1);
            return;
        }
    case 2:
        return;
    case 1:
        if (f_TestAndQueueActorForRender(arg0) != 0) {
            f_UpdateActorUnscaledModelTransforms(arg0);
            return;
        }
        break;
    case 3:
        f_DestroyActor(arg0);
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
    s16 *v = tb[H(a, 0xE)]; \
    u8 *m = *(u8 **)(*(u8 **)((a) + 0xC0) + 0x40); \
    s32 i; s32 n; u8 *idx; u8 *d; \
    n = U(m, 0); \
    d = m + 0xC; \
    for (i = 0; i < n; d += 0x24, i++) { \
        idx = D_80147824 + i * 3; \
        k = idx[0]; \
        s = (s16 *)((u8 *)v + k * 6); \
        H(d, 0x14) = *s++; \
        H(d, 0x16) = s[0]; \
        H(d, 0x18) = s[1]; \
        k = idx[1]; \
        s = (s16 *)((u8 *)v + k * 6); \
        H(d, 0x1C) = *s++; \
        H(d, 0x1E) = s[0]; \
        H(d, 0x1A) = s[1]; \
        k = idx[2]; \
        s = (s16 *)((u8 *)v + k * 6); \
        H(d, 0x20) = *s++; \
        H(d, 0x22) = s[0]; \
        H(d, 0x24) = s[1]; \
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
            H(a, 0xE) = 0;
            a[6]++;
        }
        return;
    case 1:
        cnt = H(a, 0xE);
        if (cnt == 7) {
            H(a, 0x40) = 0x10;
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
        if (--H(a, 0x40) == 0) {
            a[6]--;
        }
        return;
    case 3:
        if ((D_800BFA14 & 7) == 7) {
            H(a, 0xE) = 0;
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
        if (H(a, 0xE) == 4) {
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
        if (H(a, 0xE) >= 0xC) {
            a[6] = 0;
            a[5]++;
            return;
        }
        GATE_FRAME(a, D_801477F4);
        break;
    default:
        return;
    }
    H(a, 0xE)++;
}

typedef struct { s16 x0, y0, z0, z1, x1, y1, x2, y2, z2; s16 pad[9]; } Tri59F8;
typedef struct { u16 n; u8 pad[0x1E]; Tri59F8 t[1]; } Mesh59F8;
extern u16 *D_80146EC4_u16PtrArray[];
s32 func_801259F8(u8 *a)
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
s32 f_RunForestEntranceGhostGateCompletionScript(u8 *a) {
    u8 *e = g_Tomba;
    GateCam *c;

    switch (a[7]) {
    case 0:
        a[7] = 1;
        H(e, 0x2E) = 0x45E6;
        H(e, 0x32) = -0x74C;
        H(e, 0x36) = 0x2466;
        D_800BF841 = 0;
        e[4] = 4;
        e[5] = 0x21;
        e[6] = 0;
        f_SetTombaAnimationIfChanged(e, 2, 0);
        c = (GateCam *)g_CameraState_u8Array;
        c->f64 = 1;
        c->f6E = 0;
        c->f70 = -0x100;
        c->f6C = D_801003F8 * 5;
        break;
    case 1:
        if (D_800E806E == 3) {
            a[7] = 2;
            f_InitializeActorScript(a, 0, D_801478C0);
            a[0x70] = 1;
        }
        break;
    case 2:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            a[7] = 0;
            return 1;
        }
        break;
    }
    return 0;
}

/* Waits until the Treasure House guard chain has advanced PurpleGhostDamageDealt beyond three, then starts
 * the gate's camera presentation, runs its completion script, and retires the gate actor as its presentation
 * intensity reaches zero. */
void f_RunForestEntranceGhostGateCompletionSequence(u8 *a) {
    u8 *c;
    switch (a[6]) {
    case 0:
        if (D_800BFA1C >= 4) {
            c = g_CameraState_u8Array;
            a[0x1A] = 0x80;
            a[0x19] = 0x80;
            a[0x18] = 0x80;
            a[6] = 1;
            H(c, 0x6E) = 0x80;
            c[0x64] = 1;
            H(c, 0x70) = -0x200;
            H(c, 0x6C) = D_801003F8 * 4;
            UH(c, 0x3A) = UH(a, 0x2E);
            UH(c, 0x3E) = UH(a, 0x32) - H(a, 0x84) / 3;
            UH(c, 0x42) = UH(a, 0x36);
        }
        break;
    case 1:
        if (D_800E806E == 3) {
            a[6] = 2;
            a[7] = 0;
        }
        break;
    case 2:
        if (f_RunForestEntranceGhostGateCompletionScript(a) != 0) {
            a[4] = 3;
        }
        if (a[0x18] == 0) {
            a[1] = 0;
        }
        break;
    }
}

u8 *f_SpawnTreasureHouseGuardQuestActor(s32 a, s32 b);
/* Large Forest Entrance quest actor gated by Kill the Guards; changes behavior after all three entrance-ghost
 * bits are set and coordinates its linked visual effect. */
void f_UpdateForestEntranceGhostGateActor(u8 *a)
{
    S13AE38 v;
    u8 *r;

    switch (a[4]) {
    case 0:
        if (f_InitializeSinglePartActorModel(a, 0xC, 0x60) != 0) {
            break;
        }
        *(s16 *)(a + 0x80) = 0x12C;
        *(s16 *)(a + 0x82) = 0x258;
        *(s16 *)(a + 0x84) = 0x3E8;
        *(s16 *)(a + 0x86) = 0x3E8;
        *(s16 *)(a + 0x56) = -0x600;
        a[0] = 1;
        *(s16 *)(a + 0x54) = 0;
        *(s16 *)(a + 0x58) = 0;
        a[4]++;
        v.a = *(s16 *)(a + 0x2E);
        v.b = *(s16 *)(a + 0x32) - 0x118;
        v.c = *(s16 *)(a + 0x36);
        r = f_SpawnTransientEffectAtFixedPosition(0x702, &v, -0x30);
        if (r != NULL) {
            *(u8 **)(r + 0x10) = a;
        }
        f_UpdateActorUnscaledModelTransforms(a);
        if ((D_800BFA14 & 7) == 7) {
            f_SpawnTreasureHouseGuardQuestActor(a, 1);
            a[5] = 1;
        }
        break;
    case 1:
        f_TestAndQueueActorForRender(a);
        switch (a[5]) {
        case 0:
            f_RunForestEntranceGhostGateProgressSequence(a);
            break;
        case 1:
            f_RunForestEntranceGhostGateCompletionSequence(a);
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

s32 func_80125FC8(u8 *a0)
{
    u8 *r = f_AllocateActor(a0, 0, 3, 0x10);

    if (r) {
        *(void **)(r + 0x1C) = f_UpdateDonglinInteriorQuestObjectActor;
        r[3] = 0x10;
        *(s16 *)(r + 0x2E) = *(s16 *)(a0 + 0x2E);
        *(s16 *)(r + 0x32) = *(s16 *)(a0 + 0x32) - 0x12C;
        *(s16 *)(r + 0x36) = *(s16 *)(a0 + 0x36);
    }
    return 1;
}

extern u8 D_800BFB5B;
s32 func_80126040(void) {
    return D_800BFB5B != 0;
}

extern s16 D_80147938[];
extern u8 g_EventDeviceGuardsTheTreasure;
void func_801265E4(u8 *p);
/* Table-driven Deep Forest seesaw/device lifecycle. Projects DeepForestSeesaws bits into actor state and
 * starts or updates Device Guards the Treasure (event 0x20).\n\nEvent ownership atlas: starts 0x20 Device
 * Guards the Treasure!. */
void f_UpdateDeepForestSeesawActor(u8 *a)
{
    switch (a[4]) {
    case 0:
        if (a[3] & 0x80) {
            if (f_InitializeSinglePartActorModel(a, 0xC, 0x53) != 0) {
                break;
            }
            *(s16 *)(a + 0x80) = 0xA0;
            *(s16 *)(a + 0x82) = 0x140;
            *(s16 *)(a + 0x84) = 0xA0;
            *(s16 *)(a + 0x86) = 0x140;
            f_UpdateActorUnscaledModelTransforms(a);
        } else {
            if (f_InitializeSinglePartActorModel(a, 0xC, D_80147938[a[3]]) != 0) {
                break;
            }
            if (!(a[3] & 2)) {
                *(s16 *)(a + 0x80) = 0x60;
            } else {
                *(s16 *)(a + 0x80) = 0x80;
            }
            *(s16 *)(a + 0x84) = 0x300;
            *(s16 *)(a + 0x86) = 0x300;
            *(s16 *)(a + 0x82) = *(s16 *)(a + 0x80) * 2;
            if (a[3] == 0) {
                if (g_EventDeviceGuardsTheTreasure == 1) {
                    a[5] = 2;
                } else if (g_EventDeviceGuardsTheTreasure == 0xFF) {
                    a[5] = 4;
                }
            }
        }
        a[0] = 1;
        a[4]++;
    case 1:
        if (a[3] & 0x80) {
            if ((D_800BF9CE >> (a[3] & 3)) & 1) {
                a[0] = 1;
                if (g_TombaZone_s8Array == 0xE) {
                    f_TestAndQueueActorForRender(a);
                }
            } else {
                a[0] = 2;
            }
        } else {
            if (!((D_800BF9CE >> a[3]) & 1)) {
                *(s16 *)(a + 0x32) = -0x1C00;
            } else {
                *(s16 *)(a + 0x32) = -0x1A40;
            }
            if (g_AreaSection == 0x13) {
                a[1] = 1;
                f_QueueClass4ActorForRender(a);
                f_UpdateActorUnscaledModelTransforms(a);
            }
        }
        if (a[3] != 0 || g_Tomba_health == 0) {
            break;
        }
        switch (a[5]) {
        case 0:
            if (D_800BF9CE == 4) {
                if (a[1] != 0) {
                    f_StartEvent(0x20);
                    a[5] = 2;
                }
            } else {
                func_801265E4(a);
            }
            break;
        case 1:
            func_80126334(a, 0);
            break;
        case 2:
            if (D_800BF9CE == 0xF) {
                func_801265E4(a);
            }
            break;
        case 3:
            func_80126334(a, 1);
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

extern u8 D_1F8000DC[];
extern s16 D_80147920[];
extern u8 D_8014792C[];
void func_80126334(u8 *a, s32 b) {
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
            H(c, 0x78) = 0;
            H(c, 0x7A) = 0;
            H(c, 0x7C) = 0;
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
            H(a, 0x40) = 0xF;
            a[6]++;
        }
        break;
    case 4:
        if (--H(a, 0x40) == 0) {
            c[0x76] = 1;
            H(a, 0x40) = 0x5A;
            H(a, 0x42) = 6;
            a[6]++;
        }
        break;
    case 5:
        if (--H(a, 0x42) == 0) {
            H(a, 0x42) = 6;
            f_PlaySoundEffect(0x8A, -0x14, 0);
        }
        if (--H(a, 0x40) < 0) {
            c[0x76] = 5;
            H(a, 0x40) = 10;
            a[6]++;
        }
        break;
    case 6:
        if (--H(a, 0x40) < 0) {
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

void func_801265E4(u8 *p)
{
    u8 *e;

    if (f_TryPrepareTombaForInteraction(p)) {
        e = g_Tomba;
        if (e[0x164] == 0) {
            e[4] = 4;
            e[5] = 0x21;
            e[6] = 0;
            f_SetTombaAnimationIfChanged(e, 2, 6);
        }
        f_BeginScriptedInteractionAudio(1, 1);
        p[6] = 0;
        p[5]++;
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
s32 func_8012665C(DoorActor *a, s16 *d) {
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
    M2C_FIELD(a->b, s16 *, 0x80) = 0x80;
    M2C_FIELD(a->b, s16 *, 0x82) = 0x100;
    M2C_FIELD(a->b, s16 *, 0x84) = 0xDC;
    M2C_FIELD(a->b, s16 *, 0x86) = 0x1C2;
    a->b[0xB] = 0;
    M2C_FIELD(a->b, s16 *, 0xB8) = 0x1000;
    M2C_FIELD(a->b, s16 *, 0xBA) = 0x1000;
    M2C_FIELD(a->b, s16 *, 0xBC) = 0x1000;
    for (i = 0; i < a->b[8]; i++) {
        a->parts[i] = f_AllocateActorModelPart();
        M2C_FIELD(a->parts[i], s16 *, 6) = *d++;
        M2C_FIELD(a->parts[i], s16 *, 0) = *d++;
        M2C_FIELD(a->parts[i], s16 *, 2) = *d++;
        M2C_FIELD(a->parts[i], s16 *, 4) = *d++;
        M2C_FIELD(a->parts[i], s16 *, 8) = 0;
        M2C_FIELD(a->parts[i], s16 *, 0xA) = 0;
        M2C_FIELD(a->parts[i], s16 *, 0xC) = 0;
        M2C_FIELD(a->parts[i], s16 *, 0x38) = 0x1000;
        M2C_FIELD(a->parts[i], s16 *, 0x3A) = 0x1000;
        M2C_FIELD(a->parts[i], s16 *, 0x3C) = 0x1000;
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
    M2C_FIELD(a->parts[0], s16 *, 0xA) = M2C_FIELD(a->b, s16 *, 0x7C);
    return 0;
}

void func_80126834(u8 *a, s32 b) {
    s32 i;
    s32 found;

    for (i = 0; i < g_GameState.pad1[0x12]; i++) {
        if ((g_GameState.pad1[0x13 + i] & 0x7F) == M2C_FIELD(a, s16 *, 0x7E)) {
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
    if (func_8012665C(a, b) != 0) {
    dead:
        a[4] = 3;
        return;
    }
    if (g_GameState.pad1[0] == M2C_FIELD(a, s16 *, 0x7A)) {
        M2C_FIELD(M2C_FIELD(a, u8 **, 0xC4), s16 *, 0xA) = 0x800;
        M2C_FIELD(M2C_FIELD(a, u8 **, 0xC8), s16 *, 0xA) = 0x800;
        a[4] = 1;
        a[5] = 0;
        a[0x5E] = 2;
    } else if ((g_GameState.pad1[0x1A6] >> a[3]) & 1) {
        M2C_FIELD(M2C_FIELD(a, u8 **, 0xC4), s16 *, 0xA) = 0x800;
        M2C_FIELD(M2C_FIELD(a, u8 **, 0xC8), s16 *, 0xA) = 0x800;
        a[0] = 1;
        a[4] = 1;
        a[5] = 0;
        a[0x5E] = 1;
    } else {
        a[5]++;
    }
}

extern u16 D_1F8000D6;
void func_80126990(u8 *a) {
    u8 *t;

    switch (a[5]) {
    case 0:
        g_ScriptedInteractionMode = 2;
        D_800BF841 = 1;
        f_SetCameraMode(8);
        f_SetCameraFocusPosition(a + 0x2C);
        D_1F8000D6 = FU16(a, 0x32);
        a[5]++;
        break;
    case 1:
        if ((D_800E806E & 3) == 3) {
            t = g_Tomba;
            a[5]++;
            a[0x46] = f_TestWrappedAngleSide((s16)ratan2(-(s16)(FU16(a, 0x36) - FU16(t, 0x36)), (s16)(FU16(a, 0x2E) - FU16(t, 0x2E))), F16(a, 0x60), 0);
            f_PlaySoundEffect(0x17, -0x12, 0x1E);
        }
        break;
    case 2:
        if (a[0x46] == 0) {
            F16(M2C_FIELD(a, u8 **, 0xC4), 0xA) -= 0x40;
            F16(M2C_FIELD(a, u8 **, 0xC8), 0xA) += 0x40;
            if (F16(M2C_FIELD(a, u8 **, 0xC4), 0xA) < -0x7FF) {
                a[5]++;
            }
        } else {
            F16(M2C_FIELD(a, u8 **, 0xC4), 0xA) += 0x40;
            F16(M2C_FIELD(a, u8 **, 0xC8), 0xA) -= 0x40;
            if (F16(M2C_FIELD(a, u8 **, 0xC4), 0xA) >= 0x800) {
                a[5]++;
            }
        }
        break;
    case 3:
        F16(a, 0x40) = 30;
        a[5]++;
        break;
    case 4:
        if (--F16(a, 0x40) == 0) {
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

void func_80126BD8(u8 *a) {
    u8 *t = g_Tomba;
    u8 v;

    switch (a[5]) {
    case 0:
        if (a[0x29] != 0) {
            a[5] = 1;
            v = f_TestWrappedAngleSide((s16)ratan2(-(s16)(FU16(a, 0x36) - FU16(t, 0x36)), (s16)(FU16(a, 0x2E) - FU16(t, 0x2E))), F16(a, 0x60), 0);
            a[0x46] = v;
            if (v == 0) {
                F16(a, 0x44) = 0x800;
            } else {
                F16(a, 0x44) = -0x800;
            }
        }
        break;
    case 1:
        if (F16(t, 0x32) > F16(a, 0x32)) {
            F16(t, 0x32) = FU16(t, 0x32) - 20;
            if (F16(t, 0x32) < F16(a, 0x32)) {
                F16(t, 0x32) = FU16(a, 0x32);
            }
        } else if (F16(t, 0x32) < F16(a, 0x32)) {
            F16(t, 0x32) = FU16(t, 0x32) + 20;
            if (F16(t, 0x32) > F16(a, 0x32)) {
                F16(t, 0x32) = FU16(a, 0x32);
            }
        }
        M2C_FIELD(t, s32 *, 0x2C) += F16(a, 0x44) * F16(t, 0x48);
        M2C_FIELD(t, s32 *, 0x34) += F16(a, 0x44) * F16(t, 0x4C);
        f_ResolveActorAreaPlanePosition(t);
        f_ResolveActorTerrainSurfaceOrientation(t);
        F16(t, 0xB8) -= 0x80;
        F16(t, 0xBA) -= 0x80;
        F16(t, 0xBC) -= 0x80;
        if (FU16(t, 0xB8) < 0x101) {
            a[5]++;
        }
        break;
    case 2:
        a[5] = 3;
        g_GameplayPhase = 7;
        g_SceneState_u8Array[0x31] = 1;
        F16(g_SceneState_u8Array, 0x32) = a[0xBF] << 4;
        break;
    }
}

#define P_7be1(p, o) (*(u8 **)((u8 *)(p) + (o)))
extern u16 g_Camera_u16Array[];
extern u16 g_CameraState_u16Array[];
void func_80126DF0(u8 *a, u16 *b) {
    s16 v[8];
    u8 *p;
    u8 *q;
    u16 t;

    switch (a[5]) {
    case 0:
        H(a, 0x40) = 0x3C;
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
        if (--H(a, 0x40) == -1) {
            H(a, 0x40) = 0x3C;
            a[5]++;
            v[1] = U(a, 0x2E);
            v[3] = U(a, 0x32) + 0x80;
            v[5] = U(a, 0x36);
            p = f_SpawnTransientEffectAtFixedPosition(0x15, v, -0x32);
            p[0x28] |= 0x80;
            p = f_SpawnTransientEffectAtFixedPosition(0x24, v, -0x32);
            p[0x28] |= 0x80;
            f_SpawnEffectTemplateInstances(*(s32 *)(P_7be1(a, 0xC0) + 0x40), v, 0x800, 8);
            f_PlaySoundEffect(0xC, 0, 0);
            q = a + 0x2C;
            f_SpawnEffectTemplateInstances(*(s32 *)(P_7be1(a, 0xC0) + 0x40), q, 0x600, 0x18);
            f_PlaySoundEffect(0xC, 0, 0);
            v[1] = U(P_7be1(a, 0xC4), 0x2C);
            v[1] = U(P_7be1(a, 0xC4), 0x30) + 0x80;
            v[1] = U(P_7be1(a, 0xC4), 0x34);
            p = f_SpawnTransientEffectAtFixedPosition(0x24, v, -0x32);
            p[0x28] |= 0x80;
            f_SpawnEffectTemplateInstances(*(s32 *)(P_7be1(a, 0xC4) + 0x40), q, 0x800, 8);
            f_PlaySoundEffect(0xC, 0, 0);
            f_SpawnEffectTemplateInstances(*(s32 *)(P_7be1(a, 0xC4) + 0x40), q, 0x600, 0x18);
            f_PlaySoundEffect(0xC, 0, 0);
            v[1] = U(P_7be1(a, 0xC8), 0x2C);
            v[1] = U(P_7be1(a, 0xC8), 0x30) + 0x80;
            v[1] = U(P_7be1(a, 0xCC), 0x34);
            p = f_SpawnTransientEffectAtFixedPosition(0x24, v, -0x32);
            p[0x28] |= 0x80;
            f_SpawnEffectTemplateInstances(*(s32 *)(P_7be1(a, 0xC8) + 0x40), q, 0x800, 8);
            f_PlaySoundEffect(0xC, 0, 0);
            f_SpawnEffectTemplateInstances(*(s32 *)(P_7be1(a, 0xC8) + 0x40), q, 0x600, 0x18);
            f_PlaySoundEffect(0xC, 0, 0);
        } else {
            H(P_7be1(a, 0xC0), 2) = (g_FrameCounter_u16 & 1) * 6;
            H(P_7be1(a, 0xC0), 0) = ((rand() & 3) - 2) * 6;
        }
        break;
    case 4:
        if (--H(a, 0x40) == -1) {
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
void func_801271E4(s32 arg0) {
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

extern s8 D_800BF80D;
extern u8 g_Tomba_u8;
extern u8 D_80147A3C[];
extern u8 D_80147A5C[];
extern s16 g_TombaX;
extern s16 g_TombaY_s16;
extern s16 g_TombaZ;
extern u8 D_1F80027A;
void func_80127304(u8 *a)
{
    switch (a[4]) {
    case 0:
        switch (a[5]) {
        case 0:
            func_801271E4(0);
            a[0xBF] = 0xA0;
            *(s16 *)(a + 0x7E) = 0x17;
            *(s16 *)(a + 0x7C) = 0x400;
            *(s16 *)(a + 0x7A) = 7;
            *(s16 *)(a + 0x78) = 0x13;
            *(s16 *)(a + 0x54) = 0;
            *(s16 *)(a + 0x58) = 0;
            a[5]++;
        case 1:
            func_80126834(a, D_80147A3C);
            break;
        case 2:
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
            func_801271E4(1);
            f_UpdateActorScaledModelTransforms(a);
        }
        switch (a[0x5E]) {
        case 0:
            func_80126990(a);
            a[0x29] = 0;
            break;
        case 1:
            func_80126BD8(a);
            a[0x29] = 0;
            break;
        case 2:
            func_80126DF0(a, D_80147A5C);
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

extern u8 g_UsingItem;
extern u8 g_EventTheEvilGhostPigPlate;
extern u8 g_Tomba_clothes;
/* Lifecycle for the Evil Ghost Pig plate. Contact starts event 0x34; using clothes 0x14 updates the event,
 * records the indexed destroyed-statue bit, focuses the camera, and destroys the plate.\n\nEvent ownership
 * atlas: starts 0x34 The Evil Ghost Pig Plate!; completes 0x34 The Evil Ghost Pig Plate!. */
void f_UpdateEvilGhostPigPlateActor(u8 *a)
{
    s16 sp[8];

    switch (a[4]) {
    case 0:
        if (f_InitializeSinglePartActorModel(a, 0xC, 0x64) == 0) {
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
        if (a[0x29] != 0 && g_EventTheEvilGhostPigPlate == 0) {
            f_StartEvent(0x34);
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
            if (g_Tomba_clothes != 0x14) {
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
                f_UpdateEvent(0x34);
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

extern u8 *g_SpawnedPickup_u8Ptr;
extern u8 D_800ED058[];
extern u8 g_PresentationBusyFlags;
s32 func_8012779C(u8 *a)
{
    u8 *q;
    u8 *e;

    switch (a[0x78]) {
    case 0:
        q = g_SpawnedPickup_u8Ptr = f_SpawnAreaLinkedItemPickupActor(a, 0x91);
        if (q != 0) {
            *(s16 *)(q + 0x60) = -0x20;
            *(s16 *)(q + 0x62) = 0x30;
            q[0x5E] = 1;
            q[0x5F] |= 1;
            f_SetActorAnimation(a, 0xC, 4);
            a[0x78]++;
        }
        break;
    case 1:
        if (a[0x79] != 1) {
            return 0;
        }
        f_StartTombaScriptedAnimation(g_Tomba, 0xCF, 2);
        a[0x78]++;
        break;
    case 2:
        e = g_SceneState_u8Array;
        if (e[6] != 0) {
            func_80025934(D_800ED058, 0, 0);
            f_StartTombaScriptedAnimation(g_Tomba, 2, 4);
            q = *(u8 **)(e + 0x3C);
            q[4] = 2;
            q[5] = 0;
            q[6] = 0;
            f_SetActorAnimation(a, 0x10, 4);
            a[0x78]++;
        }
        break;
    case 3:
        func_80025934(D_800ED058, 0, 0);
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
void f_RunPotatoBugQuestNpcInteraction(u8 *a)
{
    u8 *g;

    f_TestAndQueueActorForRender(a);
    switch (a[5]) {
    case 0:
        g = (u8 *)&g_GameState;
        if (g[0xAE] == 0) {
            if (g_Tomba_appearanceFlags & 0x8200) {
                a[5] = 7;
            } else {
                a[5] = 1;
            }
        } else if (g[0x163] == 2) {
            a[5] = 2;
        } else {
            a[5] = 4;
        }
        a[6] = 0;
        break;
    case 7:
        if (g_ScriptedInteractionMode == 0 && !(g_Tomba_appearanceFlags & 0x8200) && f_TryPrepareTombaForInteraction() != 0) {
            a[0] = 2;
            f_BeginScriptedInteractionAudio(1, 3);
            f_LoadActorScript(a, D_80147B20);
            a[0x70] = 2;
            a[6] = 1;
            a[5] = 1;
        }
        break;
    case 1:
        switch (a[6]) {
        case 0:
            if (g_InteriorTransitionGate == 0 && !(g_Tomba_appearanceFlags & 0x8200)) {
                a[0] = 2;
                if (D_800BF9D3 < 2) {
                    f_BeginScriptedInteractionAudio(1, 3);
                }
                f_LoadActorScript(a, D_80147B10);
                a[0x70] = 2;
                a[6]++;
            }
            break;
        case 1:
            if (a[0x70] == 0xFF) {
                a[0] = 1;
                if (D_800BF9D3 >= 2) {
                    a[0] = 2;
                    f_LoadActorScript(a, D_80147BD0);
                    a[6] = 0;
                    a[5] = 3;
                } else {
                    f_LoadActorScript(a, D_80147B38);
                    a[6]++;
                }
                a[0x70] = 2;
            }
            break;
        case 2:
            if (a[0x70] == 0xFF) {
                a[5] = 4;
            }
            break;
        }
        break;
    case 2:
        switch (a[6]) {
        case 0:
            if (g_InteriorTransitionGate == 0) {
                f_LoadActorScript(a, D_80147BA0);
                a[0x70] = 2;
                a[6]++;
            }
            break;
        case 1:
            if (a[0x70] == 0xFF) {
                a[0] = 2;
                f_LoadActorScript(a, D_80147BD0);
                a[6] = 0;
                a[5] = 3;
                a[0x70] = 2;
            }
            break;
        }
        break;
    case 3:
        if (a[0x70] == 0xFF) {
            a[4] = 3;
        }
        break;
    }
    f_RunActorScriptInterpreter(a);
    f_AdvanceActorAnimationAndStoreCompletion(a);
}

extern u8 D_80141F80[];
extern u8 D_800A3D18[];
/* Scripted Donglin NPC lifecycle selected by PotatoBugProgress and placed during the Itchy Charles/Wormy
 * Charles sequence. */
void func_80127C28(u8 *a)
{
    u8 *g;
    u8 *st;

    switch (a[4]) {
    case 0:
        g = g_FileTable_u8Array;
        if (f_InitializeMultiPartActorModel(a, 0xF, *(s32 *)(g + 0x3C), D_80141F80) != 0) {
            break;
        }
        *(s32 *)(a + 0x3C) = *(s32 *)(g + 0x38);
        f_InitializeActorScript(a, D_8014D014, D_800A3D18);
        *(s16 *)(a + 0x80) = 0x78;
        *(s16 *)(a + 0x82) = 0xF0;
        *(s16 *)(a + 0x84) = 0x80;
        *(s16 *)(a + 0x86) = 0xE0;
        a[0xB] = 0;
        a[0] = 1;
        a[0x2B] = 0;
        a[0x29] = 0;
        a[0x7B] = 0x10;
        f_SetActorAnimation(a, 0x10, 1);
        a[0x2A] = 0xE;
        *(s32 *)(a + 0x2C) = 0x23800000;
        *(s32 *)(a + 0x30) = 0xF3120000;
        *(s32 *)(a + 0x34) = 0x34B80000;
        f_ResolveActorAreaPlanePosition(a);
        *(s16 *)(a + 0x56) = 0xC00;
        st = (u8 *)&g_GameState;
        *(s16 *)(a + 0x58) = 0;
        *(s16 *)(a + 0x54) = 0;
        if (st[0x163] == 1) {
            st[0x163] = 2;
        }
        a[4]++;
        break;
    case 1:
        f_RunPotatoBugQuestNpcInteraction(a);
        if (a[1] != 0) {
            f_UpdateActorScaledOffsetModelTransforms(a);
        }
        a[0x2B] = 0;
        a[0x5F] = 0;
        a[0x29] = 0;
        break;
    case 2:
        if (f_TestAndQueueActorForRender(a)) {
            f_UpdateActorScaledOffsetModelTransforms(a);
        }
        switch (a[5]) {
        case 2:
        case 3:
            a[5] = 4;
            *(s16 *)(a + 0x84) = 0x80;
            a[4] = 1;
            a[0] = 1;
            *(s16 *)(a + 0x86) = 0xE0;
            break;
        }
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

typedef struct { s16 p0, x, p4, y, p8, z; } HV;
extern u8 *g_CurrentScriptActor_s8Array;
s32 func_80127E18(u8 *a)
{
    HV v;
    u8 *g = g_CurrentScriptActor_s8Array;

    switch (a[0x78]) {
    default:
        return 0;
    case 0:
        if (*(s16 *)(a + 0x72) == 0 && D_800BF9D3 != 0) {
            return 1;
        }
        v.x = *(s16 *)(g + 0x2E);
        v.y = *(s16 *)(g + 0x32);
        if (*(s16 *)(a + 0x72) == 0) {
            v.z = 0x35B6;
        } else {
            v.z = g_TombaZ;
        }
        f_SetScriptActorInteractionOffset(a, 1, &v);
        f_SetCurrentScriptActorMode(3);
        a[0x78]++;
        break;
    case 1:
        if (g[3] == 0) {
            return 1;
        }
        break;
    }
    return 0;
}

s32 func_80127EF8(u8 *a) {
    u8 *g = g_Tomba;
    switch (a[0x78]) {
    case 0:
        f_PlaySoundEffect(0x20, 0, 0);
        f_StartTombaScriptedAnimation(g, 0x50, 4);
        H(a, 0x72) = 0;
        a[0x78]++;
        break;
    case 1:
        if (++H(a, 0x72) >= 6) {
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

s32 func_80127FEC(void *arg0) {
    u16 temp_v0;

    if ((g_TombaCutsceneControl != 0) || (temp_v0 = M2C_FIELD(arg0, u16 *, 0x72), M2C_FIELD(arg0, u16 *, 0x72) = (u16) (temp_v0 - 1), ((temp_v0 << 0x10) <= 0))) {
        return 1;
    }
    return 0;
}

typedef struct { s16 x0; s16 id; u8 k; u8 p5; s16 v6; s16 v8; } Entry10;
extern Entry10 D_80147D58[];
void f_UpdateLastEvilPigAccessActor();
u8 *func_80128028(u8 *a, s32 i)
{
    Entry10 *t = D_80147D58;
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
        p[0x2A] = 0x12;
        *(s16 *)(p + 0x6A) = 5;
        p[0x28] |= 0x80;
        return p;
    }
    return NULL;
}

extern u8 g_RedKeyItem;
/* Interior-aware access actor controlled by DonglinForestProgress and the Red Key; its active interaction
 * starts Capture the Last Evil Pig (event 0x38).\n\nEvent ownership atlas: starts 0x38 A Red Treasure Chest. */
void f_UpdateLastEvilPigAccessActor(u8 *a)
{
    u8 *g;
    u8 *r;

    switch (a[4]) {
    case 0:
        switch (a[5]) {
        case 0:
            if (!(D_800BFA1D & 4)) {
                a[5] = 1;
                H(a, 0x2E) = 0x3340;
                H(a, 0x32) = -0x1D60;
                a[0x5F] = 0;
                H(a, 0x36) = 0x6D42;
            } else {
                a[5] = 2;
                H(a, 0x2E) = 0x3340;
                H(a, 0x32) = -0x1A40;
                a[0x5F] = 1;
                H(a, 0x36) = 0x6D42;
            }
            break;
        case 1:
            if (D_800BFA1D & 4) {
                a[5] = 2;
            }
            break;
        case 2:
            if (func_80040410(a, a[3]) != 0) {
                if (a[0x5F] == 0) {
                    H(a, 0x4A) = 0;
                    H(a, 0x50) = 0x200;
                    a[5]++;
                } else {
                    a[5] = 0;
                    a[4]++;
                }
                a[0] = 1;
                H(a, 0x80) = 0x40;
                H(a, 0x82) = 0x80;
                H(a, 0x84) = 0x96;
                H(a, 0x86) = 0x96;
                a[0x46] = 0;
                a[0x29] = 0;
                a[0x2B] = 0;
                a[0x5E] = 1;
                H(a, 0x54) = 0;
                H(a, 0x56) = 0x400;
                H(a, 0x58) = 0;
            }
            break;
        case 3:
            H(a, 0x4A) += H(a, 0x50);
            if (H(a, 0x4A) > 0x3800) {
                H(a, 0x4A) = 0x3800;
            }
            W_d1fb(a, 0x30) += H(a, 0x4A) << 8;
            if (H(a, 0x32) >= -0x1A40) {
                H(a, 0x32) = -0x1A40;
                a[4] = 1;
                a[5] = 0;
                r = f_SpawnTransientEffectAtFixedPosition(0, a + 0x2C, -0x40);
                r[0x28] |= 0x80;
                f_PlaySoundEffect(0x32, -0xE, 0);
            }
            a[1] = 1;
            f_QueueClass2Or9ActorForRender(a);
            f_UpdateActorUnscaledModelTransforms(a);
            break;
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
        g = g_SceneState_u8Array;
        if (g[0xE] != 0 && g[0xF] == H(a, 0x6A)) {
            a[1] = 1;
            f_QueueClass2Or9ActorForRender(a);
            f_UpdateActorUnscaledModelTransforms(a);
        }
        a[0x29] = 0;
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
        g = g_SceneState_u8Array;
        if (g[0xE] != 0 && g[0xF] == H(a, 0x6A)) {
            a[1] = 1;
            f_QueueClass2Or9ActorForRender(a);
            f_UpdateActorUnscaledModelTransforms(a);
        }
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

extern u8 D_80147D64[];
extern u8 D_8001B4DC[];
extern u8 D_80147DDC[];
extern u8 D_80147E6C[];
/* Scripted Nishiki bird lifecycle that advances NishikiTempleStuff when the required bird has been returned,
 * then runs the completion interaction and retires the actor. */
void f_UpdateNishikiTempleBirdActor(u8 *a)
{
    u8 *g;
    u8 *st;

    switch (a[4]) {
    case 0:
        g = g_FileTable_u8Array;
        if (f_InitializeMultiPartActorModel(a, 0xF, *(s32 *)(g + 0x3C), D_80147D64) != 0) {
            break;
        }
        *(s32 *)(a + 0x3C) = *(s32 *)(g + 0x7C);
        f_StartActorSkeletalAnimation(a, D_8001B4DC, 0);
        *(s16 *)(a + 0xB8) = 0x800;
        *(s16 *)(a + 0xBA) = 0x800;
        *(s16 *)(a + 0xBC) = 0x800;
        *(s16 *)(a + 0x56) = 0xC00;
        a[0] = 9;
        *(s16 *)(a + 0x80) = 0x3C;
        *(s16 *)(a + 0x82) = 0x78;
        *(s16 *)(a + 0x84) = 0x50;
        *(s16 *)(a + 0x54) = 0;
        *(s16 *)(a + 0x58) = 0;
        *(s16 *)(a + 0x86) = 0x90;
        a[0x2B] = 0;
        a[4]++;
        f_SetActorPartModel(*(u8 **)(a + 0xEC), 0xF, 0x13);
        f_SetActorPartModel(*(u8 **)(a + 0xF0), 0xF, 0x14);
        break;
    case 1:
        f_TestAndQueueActorForRender(a);
        f_AdvanceActorAnimationAndStoreCompletion(a);
        switch (a[6]) {
        case 0:
            if (a[0x2B] == 3) {
                a[6] = 1;
                f_BeginScriptedInteractionAudio(1, 3);
            }
            break;
        case 1:
            st = (u8 *)&g_GameState;
            if (st[0x1DE] == 2 && st[0x1D8] == 1) {
                f_InitializeActorScript(a, D_8001B4DC, D_80147DDC);
                st[0x1DE] = 3;
                a[6] += 2;
            } else {
                f_InitializeActorScript(a, D_8001B4DC, D_80147E6C);
                a[6]++;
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
        case 3:
            f_RunActorScriptInterpreter(a);
            if (a[0x70] == 0xFF) {
                a[4] = 3;
                f_EndScriptedInteractionAudio();
            }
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

extern s8 g_InteriorTransition;
s32 func_80128780(void) {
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
void f_RunLaughingTravelerItemUseExchange(u8 *a)
{
    s32 r;
    u8 *e;
    u8 *q;
    u8 *e2;

    switch (a[5]) {
    case 0:
        if (f_TestAndQueueActorForRender(a) == 0) {
            break;
        }
        r = a[0x2B];
        if (r == 3) {
            f_BeginScriptedInteractionAudio(1, 3);
            f_LoadActorScript(a, D_800A3D70);
            a[0x70] = 2;
            a[6] = 0;
            a[5] = 1;
        } else {
            e = g_SceneState_u8Array;
            if (e[2] == 1 && r == 2) {
                switch (a[0x5F] = e[3]) {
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
                    q = f_SpawnAreaLinkedItemPickupActor(a, e2[3]);
                    *(u8 **)(e2 + 0x3C) = q;
                    if (q != 0) {
                        q[0x5E] = 0;
                    }
                    f_LoadActorScript(a, D_80147EDC);
                    g_Tomba_zInt = *(u16 *)(a + 0x36);
                    a[6] = 0;
                    a[5] = 2;
                    break;
                }
            }
        }
        break;
    case 1:
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        if (a[0x70] == 0xFF) {
            switch (a[6]) {
            case 0:
                f_LoadActorScript(a, D_80147EA4);
                a[0x70] = 2;
                a[6]++;
                break;
            case 1:
                a[5] = 0;
                break;
            }
        }
        f_RunActorScriptInterpreter(a);
        break;
    case 2:
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        switch (a[6]) {
        case 0:
            if (g_ItemUseState == 0) {
                a[0x70] = 2;
                a[7] = 0;
                a[6]++;
            }
            break;
        case 1:
            if (a[0x70] == 0xFF) {
                switch (a[7]) {
                case 0:
                    if (a[0x5F] == 0x68) {
                        f_LoadActorScript(a, D_80147EF4);
                        a[7] = 1;
                    } else {
                        f_LoadActorScript(a, D_80148004);
                        a[7] = 2;
                    }
                    a[0x70] = 2;
                    break;
                case 1:
                    a[0x7B] = 0;
                    a[0x5E] = 1;
                    a[5] = 0;
                    break;
                case 2:
                    f_AddItemWithoutMessage(a[0x5F], 1);
                    a[5] = 0;
                    break;
                }
            }
            break;
        }
        f_RunActorScriptInterpreter(a);
        break;
    }
    f_AdvanceActorAnimationAndStoreCompletion(a);
}

extern u8 D_80141F08[];
extern u8 D_8014801C[];
/* Scripted Laughing Traveler lifecycle, selecting animation and interaction behavior from
 * EventLaughingTraveler and handling the completed-event dialogue branch. */
void f_UpdateLaughingTravelerActor(u8 *a)
{
    u8 *g;
    u8 *st;

    switch (a[4]) {
    case 0:
        g = g_FileTable_u8Array;
        if (f_InitializeMultiPartActorModel(a, 0xF, *(s32 *)(g + 0x3C), D_80141F08) != 0) {
            break;
        }
        *(s32 *)(a + 0x3C) = *(s32 *)(g + 0x38);
        f_InitializeActorScript(a, D_8014D014, D_800A3D18);
        a[0] = 9;
        *(s16 *)(a + 0x80) = 0x60;
        *(s16 *)(a + 0x82) = 0xC0;
        *(s16 *)(a + 0x84) = 0xC0;
        *(s16 *)(a + 0x86) = 0x160;
        *(s16 *)(a + 0x58) = 0;
        *(s16 *)(a + 0x54) = 0;
        *(s16 *)(a + 0x56) = 0x800;
        a[0xB] = (a[0xB] & 0xC0) | 0x80;
        st = (u8 *)&g_GameState;
        if (st[0xA2] != 0xFF) {
            f_SetActorModelResources(a, -1, 0);
            if (st[0xA2] == 0) {
                a[0x7B] = 0xBD;
            } else {
                a[0x7B] = 0xE1;
            }
            a[0x5E] = 0;
        } else {
            a[0x7B] = 0;
            a[0x5E] = 1;
        }
        f_SetActorAnimation(a, a[0x7B], 0);
        a[0x2B] = 0;
        a[0x29] = 0;
        a[4]++;
        break;
    case 1:
        switch (a[0x5E]) {
        case 0:
            f_RunLaughingTravelerItemUseExchange(a);
            break;
        case 1:
            switch (a[5]) {
            case 0:
                if (f_TestAndQueueActorForRender(a) != 0 && a[0x2B] == 3) {
                    f_SetActorAnimationIfChanged(a, a[0x7B], 4);
                    f_BeginScriptedInteractionAudio(1, 3);
                    f_LoadActorScript(a, D_800A3D70);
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
                        a[0x7A] = 5;
                        f_LoadActorScript(a, D_8014801C);
                        a[0x70] = 2;
                        a[6]++;
                        break;
                    case 1:
                        a[5] = 0;
                        break;
                    }
                }
                f_RunActorScriptInterpreter(a);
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

s32 func_80128D30(u8 *a)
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

#define SW(o) (*(s32 *)(a + (o)))
s32 func_80128DF0(u8 *a) {
    s32 r;
    switch (a[6]) {
    case 0:
        if (a[0x5E] == 0) {
            r = 3;
        } else {
            r = rand() % 3;
        }
        if (r == 0) {
            SH(0x4A) = -0x800;
            SH(0x50) = 0x100;
            a[6] = 1;
        } else if (r == 1) {
            SH(0x4A) = -0x1000;
            SH(0x50) = 0x200;
            a[6] = 1;
        } else if (r == 2) {
            if ((rand() & 1) && g_ScriptedInteractionMode != 1) {
                f_PlaySoundEffect(0x80, 0, -0x28);
            }
            SH(0x4A) = -0x2000;
            SH(0x50) = 0x400;
            a[6] = 1;
        } else {
            SH(0x42) = 0x20;
            a[6] = 2;
        }
        break;
    case 1:
        SW(0x30) += SH(0x4A) << 8;
        UH_1ff1(0x4A) += UH_1ff1(0x50);
        if (SH(0x32) >= SH(0x66)) {
            SH(0x32) = UH_1ff1(0x66);
            a[6] = 0;
            return 1;
        }
        break;
    case 2:
        if (--SH(0x42) == 0) {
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
s32 func_80128F98(u8 *a)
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
            H(a, 0x42) = 0x20;
            a[6] = 2;
            break;
        }
        if (r == 1) {
            H(a, 0x44) = 0xC00;
            a[6] = 1;
            a[0x46] = (g_FrameCounter_u8 + g_ActorListAPreviousCount) & 1;
            H(a, 0x4E) = -0x200;
            if (rand() & 1) {
                if (g_ScriptedInteractionMode != 1) {
                    f_PlaySoundEffect(0x81, 0, -0x28);
                }
            }
        } else {
            H(a, 0x44) = 0x1800;
            a[6] = 1;
            a[0x46] = (g_FrameCounter_u8 + g_ActorListAPreviousCount) & 1;
            H(a, 0x4E) = -0x400;
        }
        break;
    case 1:
        if (a[0x46] == 0) {
            W_d1fb(a, 0x2C) += H(a, 0x44) * H(a, 0x48);
            W_d1fb(a, 0x34) += H(a, 0x44) * H(a, 0x4C);
            H(a, 0x44) += H(a, 0x4E);
            if (H(a, 0x2E) <= H(a, 0x64)) {
                H(a, 0x2E) = H(a, 0x64);
                a[6] = 0;
                H(a, 0x36) = H(a, 0x68);
                return 1;
            }
        } else {
            W_d1fb(a, 0x2C) -= H(a, 0x44) * H(a, 0x48);
            W_d1fb(a, 0x34) -= H(a, 0x44) * H(a, 0x4C);
            H(a, 0x44) += H(a, 0x4E);
            if (H(a, 0x2E) >= H(a, 0x64)) {
                H(a, 0x2E) = H(a, 0x64);
                a[6] = 0;
                H(a, 0x36) = H(a, 0x68);
                return 1;
            }
        }
        f_ResolveActorAreaPlanePosition(a);
        f_ResolveActorFacingTerrainContact(a, H(a, 0x80), 0);
        break;
    case 2:
        if (--H(a, 0x42) == 0) {
            a[6] = 0;
            return 1;
        }
        break;
    }
    return 0;
}

extern u8 D_8014E4D4[];
/* func_8012A2B8, inlined */
static inline s32 Chk9218(u8 *a)
{
    if (H(a, 0x7C) == 1) {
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

static inline void Next9218(u8 *a, s32 k)
{
    a[5]++;
    f_StartActorSkeletalAnimation(a, D_8014E4D4, k);
}
void func_80129218(u8 *a)
{
    switch (a[5]) {
    case 0:
        H(a, 0x40) = 0x96;
        a[5]++;
        break;
    case 1:
        if (H(a, 0x40) != 0) {
            H(a, 0x40)--;
        }
        if (func_80128DF0(a) != 0 && H(a, 0x40) == 0) {
            a[5]++;
        }
        break;
    case 2:
        if (Chk9218(a) != 0) {
          a[5]++;
            f_StartActorSkeletalAnimation(a, D_8014E4D4, 5);
            H(a, 0x40) = 8;
        } else {
            a[5] = 0;
        }
        break;
    case 3:
        if (a[0x18] == 0) {
            break;
        }
        H(a, 0x40)--;
        if (H(a, 0x40) != 0) {
            break;
        }
        Next9218(a, 7);
        break;
    case 4:
        if (a[0x18] != 0) {
            Next9218(a, 6);
        }
        break;
    case 5:
        if (a[0x18] != 0) {
            a[5] = 0;
            a[3] = 2;
            f_SetActorPartModel(P_7be1(a, 0xC0), 0xC, 8);
            f_StartActorSkeletalAnimation(a, D_8014E4D4, 1);
        }
        break;
    }
}

static inline void Next945C(u8 *a, s32 k)
{
    a[5]++;
    f_StartActorSkeletalAnimation(a, D_8014E4D4, k);
}
void func_8012945C(u8 *a)
{
    switch (a[5]) {
    case 0:
        H(a, 0x40) = 0x96;
        a[5]++;
        break;
    case 1:
        if (H(a, 0x40) != 0) {
            H(a, 0x40)--;
        }
        if (func_80128F98(a) != 0 && H(a, 0x40) == 0) {
            a[5]++;
        }
        break;
    case 2:
        if (Chk9218(a) != 0) {
          a[5]++;
            f_StartActorSkeletalAnimation(a, D_8014E4D4, 2);
            H(a, 0x40) = 8;
        } else {
            a[5] = 0;
        }
        break;
    case 3:
        if (a[0x18] == 0) {
            break;
        }
        H(a, 0x40)--;
        if (H(a, 0x40) != 0) {
            break;
        }
        Next945C(a, 7);
        break;
    case 4:
        if (a[0x18] != 0) {
            Next945C(a, 3);
        }
        break;
    case 5:
        if (a[0x18] != 0) {
            a[5] = 0;
            a[3] = 1;
            f_SetActorPartModel(P_7be1(a, 0xC0), 0xC, 9);
            f_StartActorSkeletalAnimation(a, D_8014E4D4, 4);
        }
        break;
    }
}

void func_801296A0(u8 *a)
{
    s32 k = 0x100;

    switch (a[6]) {
    case 0:
        a[6]++;
        a[0x46] = f_TestWrappedAngleSide(a[0x2B] << 4, *(s16 *)(a + 0x60), 0);
        *(s16 *)(a + 0x44) = 0;
    case 1:
        if ((*(s16 *)(a + 0x44) += 0x40) > 0x180) {
            a[6]++;
        }
        break;
    case 2:
        if ((*(s16 *)(a + 0x44) -= 0x30) < -0x100) {
            a[6]++;
        }
        break;
    case 3:
        if ((*(s16 *)(a + 0x44) += 0x20) > 0x80) {
            a[6]++;
        }
        break;
    case 4:
        if ((*(s16 *)(a + 0x44) -= 0x10) < 0) {
            *(s16 *)(a + 0x44) = 0;
            a[4] = 1;
            a[5] = 0;
            a[6] = 0;
        }
        break;
    }
    *(s16 *)(a + 0x2E) = *(s16 *)(a + 0x64);
    *(s16 *)(a + 0x32) = *(s16 *)(a + 0x66) - k;
    *(s32 *)(a + 0x30) += (rcos(*(s16 *)(a + 0x44)) * k) << 4;
    if (a[0x46] == 0) {
        *(s32 *)(a + 0x2C) += (rsin(*(s16 *)(a + 0x44)) * k) << 4;
    } else {
        *(s32 *)(a + 0x2C) -= (rsin(*(s16 *)(a + 0x44)) * k) << 4;
    }
}

extern s16 D_80148044[];
/* func_8012A410, inlined */
static inline void func_8012A410_inl(u8 *a)
{
    if (a[3] == 0) {
        f_SetActorPartModel(*(void **)(a + 0xC0), 0xC, 7);
        f_StartActorSkeletalAnimation(a, D_8014E4D4, 0);
    } else if (a[3] == 1) {
        f_SetActorPartModel(*(void **)(a + 0xC0), 0xC, 9);
        f_StartActorSkeletalAnimation(a, D_8014E4D4, 4);
    } else {
        f_SetActorPartModel(*(void **)(a + 0xC0), 0xC, 8);
        f_StartActorSkeletalAnimation(a, D_8014E4D4, 1);
    }
}
/* func_8012A384, inlined */
static inline void func_8012A384_inl(u8 *a)
{
    if (a[0x5E] == 0) {
        a[0x2A] = 0;
        f_PlaceActorOnTerrainSurface(a, *(s16 *)(a + 0x86) - *(s16 *)(a + 0x84), 0, 0);
        return;
    }
    f_ResolveActorAreaPlanePosition(a);
    f_ApplyAreaPlaneDirectionToActor(a);
    *(s16 *)(a + 0x60) = g_GroundYaw;
    *(s16 *)(a + 0x62) = g_GroundPitch;
    *(s16 *)(a + 0x56) = *(s16 *)(a + 0x60);
    ((void (*)(void *))func_8011AD34)(a);
}
void func_80129858(u8 *a)
{
    s32 t;
    s16 n;

    switch (a[5]) {
    case 0:
        H(a, 0x40) = 0x384;
        a[5]++;
        a[3] = a[0x7C];
        func_8012A410_inl(a);
        H(a, 0x2E) = H(a, 0x64);
        H(a, 0x36) = H(a, 0x68);
        return;
    case 1:
        if (--H(a, 0x40) == 0) {
            if (a[0x5E] == 1) {
                s16 v = D_80148044[H(a, 0x7E)];
                H(a, 0x50) = 0x200;
                H(a, 0x4A) = 0;
                a[5] = 2;
                H(a, 0x32) = v;
            } else {
                H(a, 0x4A) = -0x1000;
                a[5] = 3;
                H(a, 0x32) = H(a, 0x66) + 0x12C;
            }
        }
        return;
    case 2:
        *(s32 *)(a + 0x30) += H(a, 0x4A) << 8;
        n = H(a, 0x4A) + H(a, 0x50);
        H(a, 0x4A) = n;
        if (n > 0x3000) {
            H(a, 0x4A) = 0x3000;
        }
        if (!(H(a, 0x32) < H(a, 0x66))) {
            H(a, 0x32) = H(a, 0x66);
            a[5] = 4;
        }
        break;
    case 3:
        *(s32 *)(a + 0x30) += H(a, 0x4A) << 8;
        if (H(a, 0x32) <= H(a, 0x66)) {
            H(a, 0x32) = H(a, 0x66);
            a[5] = 4;
        }
        break;
    case 4:
        func_8012A384_inl(a);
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

#define primSetAddr(p, a) (((PrimTag *)(p))->addr = (u32)(a))
#define primGetAddr(p) ((u32)((PrimTag *)(p))->addr)
#define primAdd(ot, p) primSetAddr(p, primGetAddr(ot)), primSetAddr(ot, p)
void func_80129AF8(s32 xy0, s32 xy1, s32 col, s32 otz) {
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
/* func_8012A384, inlined */
static inline void Land_a384(u8 *a)
{
    if (a[0x5E] == 0) {
        a[0x2A] = 0;
        f_PlaceActorOnTerrainSurface(a, *(s16 *)(a + 0x86) - *(s16 *)(a + 0x84), 0, 0);
        return;
    }
    f_ResolveActorAreaPlanePosition(a);
    f_ApplyAreaPlaneDirectionToActor(a);
    *(s16 *)(a + 0x60) = g_GroundYaw;
    *(s16 *)(a + 0x62) = g_GroundPitch;
    *(s16 *)(a + 0x56) = *(s16 *)(a + 0x60);
    ((void (*)(void *))func_8011AD34)(a);
}
/* func_8012A410, inlined */
static inline void Anim_a410(u8 *a)
{
    if (a[3] == 0) {
        f_SetActorPartModel(*(void **)(a + 0xC0), 0xC, 7);
        f_StartActorSkeletalAnimation(a, D_8014E4D4, 0);
    } else if (a[3] == 1) {
        f_SetActorPartModel(*(void **)(a + 0xC0), 0xC, 9);
        f_StartActorSkeletalAnimation(a, D_8014E4D4, 4);
    } else {
        f_SetActorPartModel(*(void **)(a + 0xC0), 0xC, 8);
        f_StartActorSkeletalAnimation(a, D_8014E4D4, 1);
    }
}
/* func_8012A4B0, inlined */
static inline void Event_a4b0(u8 *a)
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
/* Physical trigger shared by the Laughing and Crying Doors. Its mode-selected impact sequence starts event
 * 0x56 or 0x57 and applies the corresponding Tomba status response.\n\nEvent ownership atlas: starts 0x56 The
 * Laughing Door, 0x57 The Crying Door . */
void f_UpdateLaughingCryingDoorTriggerActor(u8 *a)
{
    s16 v[3];

    switch (a[4]) {
    case 0:
        {
            s32 r;
            s32 g;
            H(a, 0x7E) = a[3] & 0xF;
            a[3] >>= 4;
            H(a, 0x7C) = a[3];
            a[0x5E] = D_80148034[H(a, 0x7E)];
            if (a[3] == 0) {
                r = f_InitializeSinglePartActorModel(a, 0xC, 7);
            } else if (a[3] == 1) {
                r = f_InitializeSinglePartActorModel(a, 0xC, 9);
            } else {
                r = f_InitializeSinglePartActorModel(a, 0xC, 8);
            }
            if (r != 0) {
                break;
            }
            g = g_FileTableEntry30;
            a[0] = 1;
            H(a, 0x80) = 0x64;
            H(a, 0x82) = 0xC8;
            H(a, 0x86) = 0xAA;
            H(a, 0x84) = 0;
            a[0x2B] = 0;
            *(s32 *)(a + 0x3C) = g;
            a[4]++;
            Anim_a410(a);
            Land_a384(a);
            a[0x18] = 0;
            H(a, 0x64) = U(a, 0x2E);
            H(a, 0x66) = U(a, 0x32);
            H(a, 0x68) = U(a, 0x36);
            H(a, 0x6E) = U(a, 0x32) - 0x2BC;
        }
        break;
    case 1:
        if (f_TestAndQueueActorForRender(a) == 0) {
            break;
        }
        if ((g_Tomba_statusFlags & 4) && D_1F80027A != 0) {
            if (a[0x5E] == 0) {
                break;
            }
            {
                s32 ox;
                s32 oy;
                s32 oz;
                u8 *m = g_ViewMatrix_u8Array;
                H(a, 0x6C) = U(a, 0x64);
                H(a, 0x70) = U(a, 0x68);
                SetRotMatrix(m);
                SetTransMatrix(m);
                v[0] = U(a, 0x2E);
                v[1] = U(a, 0x32);
                v[2] = U(a, 0x36);
                oz = func_8003F7A0(v, &ox);
                func_8003F7A0(a + 0x6C, &oy);
                ClampOtz_blue(&oz);
                if (oz > 0) {
                    if (a[3] == 2) {
                        func_80129AF8(ox, oy, 0xFF0040, oz);
                    } else {
                        func_80129AF8(ox, oy, 0xFF, oz);
                    }
                }
            }
        } else {
            switch (a[3]) {
            case 0:
                break;
            case 1:
                func_80129218(a);
                break;
            case 2:
                func_8012945C(a);
                break;
            }
            a[0x18] = f_AdvanceActorSkeletalAnimation(a);
            f_UpdateActorScaledOffsetModelTransforms(a);
            if (a[0x5E] == 0) {
                break;
            }
            {
                s32 ox;
                s32 oy;
                s32 oz;
                u8 *m = g_ViewMatrix_u8Array;
                H(a, 0x6C) = U(a, 0x64);
                H(a, 0x70) = U(a, 0x68);
                SetRotMatrix(m);
                SetTransMatrix(m);
                v[0] = U(a, 0x2E);
                v[1] = U(a, 0x32);
                v[2] = U(a, 0x36);
                oz = func_8003F7A0(v, &ox);
                func_8003F7A0(a + 0x6C, &oy);
                ClampOtz_blue(&oz);
                if (oz > 0) {
                    if (a[3] == 2) {
                        func_80129AF8(ox, oy, 0xFF0040, oz);
                    } else {
                        func_80129AF8(ox, oy, 0xFF, oz);
                    }
                }
            }
        }
        break;
    case 2:
        switch (a[5]) {
        case 0:
        case 4:
        case 5:
        case 6:
            func_801296A0(a);
            break;
        case 1:
            if (a[6] == 0) {
                a[6] = 1;
            }
            break;
        case 2:
            a[5] = 3;
            break;
        case 3:
            Event_a4b0(a);
            break;
        }
        f_TestAndQueueActorForRender(a);
        f_AdvanceActorSkeletalAnimation(a);
        f_UpdateActorScaledOffsetModelTransforms(a);
        if (a[0x5E] == 0) {
            break;
        }
        {
            s32 ox;
            s32 oy;
            s32 oz;
            u8 *m = g_ViewMatrix_u8Array;
            H(a, 0x6C) = U(a, 0x64);
            H(a, 0x70) = U(a, 0x68);
            SetRotMatrix(m);
            SetTransMatrix(m);
            v[0] = U(a, 0x2E);
            v[1] = U(a, 0x32);
            v[2] = U(a, 0x36);
            oz = func_8003F7A0(v, &ox);
            func_8003F7A0(a + 0x6C, &oy);
            ClampOtz_blue(&oz);
            if (oz > 0) {
                if (a[3] == 2) {
                    func_80129AF8(ox, oy, 0xFF0040, oz);
                } else {
                    func_80129AF8(ox, oy, 0xFF, oz);
                }
            }
        }
        break;
    case 3:
        f_DestroyActor(a);
        break;
    case 4:
        func_80129858(a);
        break;
    }
}

s32 func_8012A2B8(u8 *a)
{
    if (H(a, 0x7C) == 1) {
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

s32 func_8011AD34(void);
void func_8012A384(u8 *a)
{
    if (a[0x5E] == 0) {
        a[0x2A] = 0;
        f_PlaceActorOnTerrainSurface(a, *(s16 *)(a + 0x86) - *(s16 *)(a + 0x84), 0, 0);
        return;
    }
    f_ResolveActorAreaPlanePosition(a);
    f_ApplyAreaPlaneDirectionToActor(a);
    *(s16 *)(a + 0x60) = g_GroundYaw;
    *(s16 *)(a + 0x62) = g_GroundPitch;
    *(s16 *)(a + 0x56) = *(s16 *)(a + 0x60);
    ((void (*)(void *))func_8011AD34)(a);
}

void func_8012A410(u8 *a)
{
    if (a[3] == 0) {
        f_SetActorPartModel(*(void **)(a + 0xC0), 0xC, 7);
        f_StartActorSkeletalAnimation(a, D_8014E4D4, 0);
    } else if (a[3] == 1) {
        f_SetActorPartModel(*(void **)(a + 0xC0), 0xC, 9);
        f_StartActorSkeletalAnimation(a, D_8014E4D4, 4);
    } else {
        f_SetActorPartModel(*(void **)(a + 0xC0), 0xC, 8);
        f_StartActorSkeletalAnimation(a, D_8014E4D4, 1);
    }
}

void func_8012A4B0(u8 *a)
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

void func_8012A548(void *arg0) {
    if (M2C_FIELD(arg0, u8 *, 6) == 0) {
        M2C_FIELD(arg0, u8 *, 6) = 1U;
    }
}

/* Pickup lifecycle for More Blue for the Picture. On collection it starts event 0x1F, grants item 0x30 with
 * the native message, despawns the pickup, and retires the actor.\n\nEvent ownership atlas: starts 0x1F More
 * Blue for the Picture!. */
void f_UpdateMoreBlueQuestPickup(u8 *a) {
    s16 v[3];

    switch (a[4]) {
    case 0:
        if (f_InitializeSinglePartActorModel(a, 0xC, 0x35) == 0) {
            u8 *e;
            s32 y;
            s32 t;
            e = P_7be1(a, 0x10);
            H(a, 0x2E) = 0x5000;
            H(a, 0x32) = -0x1640;
            H(a, 0x36) = 0x2E80;
            y = U(e, 0x32);
            a[4]++;
            H(a, 0x80) = 0x50;
            H(a, 0x82) = 0x50;
            H(a, 0x84) = 0x46;
            a[0] = 1;
            H(a, 0x86) = 0x8C;
            H(a, 0x40) = 0;
            H(a, 0x60) = y;
            f_ResolveActorAreaPlanePosition(a);
            f_ResolveActorTerrainSurfaceOrientation(a);
            t = g_GroundYaw_u16;
            H(a, 0x54) = 0;
            H(a, 0x58) = 0;
            a[0x5E] = 1;
            H(a, 0x56) = t;
            f_SetPickupWhiteTintEnabled(a, 1);
        }
        break;
    case 1:
        {
            s32 ox;
            s32 oy;
            s32 oz;
            H(a, 0x32) = U(a, 0x60) - U(P_7be1(a, 0x10), 0x32) - 0x1640;
            if (f_TestAndQueueActorForRender(a)) {
                f_UpdateActorScaledModelTransforms(a);
                f_UpdatePickupBlinkRenderFlag(a, 1);
            }
            if (a[1] != 0) {
                H(a, 0x40) = 0;
            } else {
                if (H(a, 0x40) >= 0x96) {
                    break;
                }
                H(a, 0x40)++;
            }
            SetRotMatrix(g_ViewMatrix_u8Array);
            SetTransMatrix(g_ViewMatrix_u8Array);
            v[0] = U(a, 0x2E);
            v[1] = U(a, 0x32) - 0x70;
            v[2] = U(a, 0x36);
            oz = func_8003F7A0(v, &ox);
            v[1] = -0x1900;
            func_8003F7A0(v, &oy);
            ClampOtz_blue(&oz);
            if (oz > 0) {
                func_80129AF8(ox, oy, 0xFF0000, oz);
            }
        }
        break;
    case 2:
        {
            s32 ox;
            s32 oy;
            s32 oz;
            switch (a[5]) {
            case 0:
            case 4:
            case 5:
            case 6:
                a[4] = 1;
                a[5] = 0;
                a[6] = 0;
                break;
            case 2:
                a[5] = 3;
            case 3:
                if (f_StartEvent(0x1F) >= 0) {
                    f_AddItemWithMessage(0x30, 1);
                    f_DespawnGrabbedItem(a);
                }
                a[4] = 3;
            case 1:
                break;
            }
            if (f_TestAndQueueActorForRender(a)) {
                f_UpdateActorScaledModelTransforms(a);
            }
            if (a[1] != 0) {
                H(a, 0x40) = 0;
            } else {
                if (H(a, 0x40) >= 0x96) {
                    break;
                }
                H(a, 0x40)++;
            }
            SetRotMatrix(g_ViewMatrix_u8Array);
            SetTransMatrix(g_ViewMatrix_u8Array);
            v[0] = U(a, 0x2E);
            v[1] = U(a, 0x32) - 0x70;
            v[2] = U(a, 0x36);
            oz = func_8003F7A0(v, &ox);
            v[1] = -0x1900;
            func_8003F7A0(v, &oy);
            ClampOtz_blue(&oz);
            if (oz > 0) {
                func_80129AF8(ox, oy, 0xFF0000, oz);
            }
        }
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

u8 *func_8012A900(void *a0)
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

s32 func_8012A958(u8 *a)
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
        *(u8 **)(a + 0x14) = func_8011A08C(a, a[0x5F] != 0x3E);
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
#define P_721a(p,o) (*(u8 **)((u8 *)(p) + (o)))
s32 func_8012AAF0(u8 *a) {
    V267 v;
    u8 *o;
    s32 id;
    switch (a[0x78]) {
    case 0:
        if (UH(P_721a(a,0x38),4) != 1) {
            return 0;
        }
        if (P_721a(a,0x14) != 0) {
            P_721a(a,0x14)[4] = 3;
        }
        f_StartTombaScriptedAnimation(g_Tomba, 0xBD, 4);
        H(a,0x64) = 0;
        a[0x78]++;
        break;
    case 1:
        if (a[0x79] == 1) {
            f_SetActorAnimationIfChanged(a, 0, 4);
            a[0x78]++;
        }
    case 2:
        if (H(a,0x64) >= 0x1F) {
            f_SetActorAnimationIfChanged(a, 0, 4);
            H(a,0x64) = 0;
            a[0x78] = 3;
            break;
        }
        if ((UH(a,0x64) & 0xF) == 0) {
            f_PlaySoundEffect(0x38, 0, 0);
        }
        if ((s16)(H(a,0x64) % 3) == 0) {
            u8 *e = g_Tomba;
            v = *(V267 *)(e + 0x2C);
            v.y.h[1] -= 0xA0;
            o = f_SpawnTransientEffectAtFixedPosition(a[0x5F] == 0x3E ? 0x712 : 0x713, &v, -0x14);
            if (o != 0) {
                o[0x28] |= 0x80;
            }
        }
        H(a,0x64)++;
        break;
    case 3:
        if (H(a,0x64) >= 0x1F) {
            o = f_SpawnLinkedItemPickupActor(a, a[0x5F] == 0x3E ? 0x22 : 0x21);
            g_SpawnedPickup_u8Ptr = o;
            if (o != 0) {
                u8 *e = g_Tomba;
                *(V267 *)(o + 0x2C) = *(V267 *)(e + 0x2C);
                return 1;
            }
            break;
        }
        H(a,0x64)++;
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
void func_8012AD3C(u8 *a)
{
    s32 r;
    s32 n;
    s32 m;
    u8 t;
    u8 *e;
    u8 *q;

    switch (a[5]) {
    case 0:
        if (f_TestAndQueueActorForRender(a) == 0) {
            return;
        }
        r = a[0x2B];
        if (r == 3) {
            f_BeginScriptedInteractionAudio(1, 2);
            f_SetActorAnimationIfChanged(a, a[0x7B], 4);
            if (g_DeliveredAnemones == 0) {
                f_LoadActorScript(a, D_80148064);
            } else {
                f_LoadActorScript(a, D_800A3D70);
            }
            a[0x70] = 2;
            a[6] = 0;
            a[5] = 1;
        } else {
            e = g_SceneState_u8Array;
            if (e[2] == 1 && r == 2) {
                switch (a[0x5F] = e[3]) {
                case 0x3E:
                case 0x3F:
                    a[0x5F] = e[3];
                    f_BeginScriptedInteractionAudio(1, 2);
                    f_SetActorAnimationIfChanged(a, a[0x7B], 4);
                    q = f_SpawnAreaLinkedItemPickupActor(a, e[3]);
                    PP(e, 0x3C) = q;
                    if (q != 0) {
                        q[0x5E] = 0;
                    }
                    {
                        u8 *g = g_Tomba;
                        H(g, 0x2E) = 0x5BE4;
                        H(g, 0x36) = 0x40B4;
                    }
                    a[6] = 0;
                    a[5] = r;
                    break;
                }
            }
        }
        break;
    case 1:
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        if (a[0x70] == 0xFF) {
            switch (a[6]) {
            case 0: {
                u8 *g = (u8 *)&g_GameState;
                if (g[0x1AF] == 0) {
                    g[0x1AF] |= 0x10;
                    f_LoadActorScript(a, D_80148074);
                } else if (g[0x29A] == 0) {
                    n = g[0x265] != 0;
                    if (g[0x266] != 0) {
                        n++;
                    }
                    switch (n) {
                    case 0:
                        a[0x7A] = 3;
                        break;
                    case 1:
                        a[0x7A] = 9;
                        break;
                    case 2:
                        a[0x7A] = 0xB;
                        break;
                    }
                    f_LoadActorScript(a, D_801480DC);
                } else {
                    f_LoadActorScript(a, D_801482A4);
                }
                a[0x70] = 2;
                a[6]++;
                break;
            }
            case 1:
                a[5] = 0;
                break;
            }
        }
        f_RunActorScriptInterpreter(a);
        break;
    case 2:
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        switch (a[6]) {
        case 0:
            if (g_ItemUseState == 0) {
                f_LoadActorScript(a, D_801480F4);
                a[0x70] = 2;
                a[7] = 0;
                a[6]++;
            }
            break;
        case 1:
            if (a[0x70] == 0xFF) {
                switch (a[7]) {
                case 0: {
                    u8 *g;
                    if (a[0x5F] == 0x3E) {
                        m = 1;
                        t = (g_DeliveredAnemones >> 2) & 3;
                    } else {
                        m = 4;
                        t = g_DeliveredAnemones & 3;
                    }
                    g = (u8 *)&g_GameState;
                    if (g[0x1AF] & m) {
                        g[0x1AF] |= m << 1;
                        f_LoadActorScript(a, D_80148114);
                    } else {
                        g[0x1AF] |= m;
                        switch (t) {
                        case 0:
                            f_LoadActorScript(a, D_801481E4);
                            break;
                        case 1:
                            a[0x7A] = 0xC;
                            f_LoadActorScript(a, D_8014825C);
                            break;
                        case 3:
                            a[0x7A] = 0xD;
                            f_LoadActorScript(a, D_8014825C);
                            break;
                        }
                    }
                    a[0x70] = 2;
                    a[7]++;
                    break;
                }
                case 1:
                    a[5] = 0;
                    break;
                }
            }
            break;
        }
        f_RunActorScriptInterpreter(a);
        break;
    }
    f_AdvanceActorAnimationAndStoreCompletion(a);
}

extern u8 D_80141D98[];
void func_8012B14C(u8 *a)
{
    u8 *g;

    switch (a[4]) {
    case 0:
        g = g_FileTable_u8Array;
        if (f_InitializeMultiPartActorModel(a, 0x10, *(s32 *)(g + 0x3C), D_80141D98) != 0) {
            break;
        }
        *(s32 *)(a + 0x3C) = *(s32 *)(g + 0x38);
        f_InitializeActorScript(a, D_8014D014, D_800A3D18);
        (*(u8 **)(a + ((a[9] - 1) << 2) + 0xC0))[0x3F] = 0xF;
        *(s16 *)(a + 0x56) = 0x1A3;
        a[0xD] = 4;
        a[0] = 9;
        *(s16 *)(a + 0x80) = 0x60;
        *(s16 *)(a + 0x82) = 0xC0;
        *(s16 *)(a + 0x84) = 0x100;
        a[0xB] = 0;
        *(s16 *)(a + 0x86) = 0x160;
        a[0x2B] = 0;
        a[0x29] = 0;
        a[0x7B] = 0;
        *(s16 *)(a + 0x58) = 0;
        *(s16 *)(a + 0x54) = 0;
        *(s32 *)(a + 0x30) = 0xE3E00000;
        a[0xB] = (a[0xB] & 0xC0) | 0x40;
        *(s16 *)(a + 0x2E) = 0x5D2A - ((rcos(*(s16 *)(a + 0x56)) * 0xC0) >> 12);
        *(s16 *)(a + 0x36) = 0x4122 - ((-rsin(*(s16 *)(a + 0x56)) * 0xC0) >> 12);
        f_SetActorAnimation(a, 0x1B, 0);
        a[4]++;
        break;
    case 1:
        func_8012AD3C(a);
        if (a[1] != 0) {
            f_UpdateActorScaledOffsetModelTransforms(a);
            if (a[0x46] == 0x1B && !(g_FrameCounter_u16 & 0x1F)) {
                f_PlaySoundEffect(2, 7, 0);
            }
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

s32 func_8012B350(u8 *p)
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

s32 func_8012B3C0(void)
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
        if (g[3] != 0 || g[0xAE] == 0xFF) {
            a[4] = 3;
            break;
        }
        if (D_1F800240 == 0) {
            break;
        }
        P_7be1(a, 0x10) = D_1F800240;
        P_7be1(a, 0x14) = 0;
        if (f_InitializeSinglePartActorModel(a, 0xC, 0x1E) != 0) {
            break;
        }
        H(a, 0xE) = 0;
        a[4]++;
        if (g[0xAF] == 0xFF) {
            H(a, 0x80) = 0x8C;
            H(a, 0x82) = 0x118;
            H(a, 0x84) = 0x78;
            H(a, 0x86) = 0x78;
            f_ResetPotatoBugToForestAnchor(a);
        } else {
            H(a, 0x80) = 0x28;
            H(a, 0x82) = 0x50;
            H(a, 0x84) = 0x8C;
            H(a, 0x86) = 0xF0;
            a[0] = 9;
            H(P_7be1(a, 0xC0), 0) = 0x8C;
            q = D_1F800240;
            H(a, 0x58) = -0x400;
            x = UH(P_7be1(q, 0xC4), 0xA);
            H(a, 0x60) = 0;
            H(a, 0x68) = 0;
            a[0xBF] = 0;
            H(a, 0x56) = x + 0x800;
        }
        H(a, 0x62) = 0;
        break;
    case 1:
        if ((g_FrameCounter_u16 & 3) == 0) {
            if ((s16)++H(a, 0xE) >= 6) {
                H(a, 0xE) = 0;
            }
            if (H(a, 0x60) == 0) {
                H(P_7be1(a, 0xC0), 0x38) = D_801482FC[H(a, 0xE)].a;
                H(P_7be1(a, 0xC0), 0x3A) = D_801482FC[H(a, 0xE)].b;
                H(P_7be1(a, 0xC0), 0x3C) = D_801482FC[H(a, 0xE)].c;
            } else {
                H(P_7be1(a, 0xC0), 0x38) = D_8014832C[H(a, 0xE)].a;
                H(P_7be1(a, 0xC0), 0x3A) = D_8014832C[H(a, 0xE)].b;
                H(P_7be1(a, 0xC0), 0x3C) = D_8014832C[H(a, 0xE)].c;
                UH(P_7be1(a, 0xC0), 0) += D_8014832C[H(a, 0xE)].d;
            }
        }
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
        if (f_TestAndQueueActorForRender(a) != 0) {
            if (H(a, 0x62) == 0) {
                f_UpdateActorScaledModelTransforms(a);
            } else {
                f_UpdatePotatoBugLinkedModelTransform(a);
            }
        }
        if (g_EventPotatoBugEatsLeaves != 0xFF) {
            f_DrawPotatoBugTargetLinkRibbons(a);
        }
        break;
    case 2:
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
void f_UpdatePotatoBugLinkedModelTransform(void *arg0) {
    M2C_UNK *temp_s4;
    void *temp_s2;

    temp_s2 = M2C_FIELD(arg0, void **, 0xC0);
    f_SetScaleMatrix(&g_ScratchMatrix0, M2C_FIELD(arg0, s16 *, 0xB8), M2C_FIELD(arg0, s16 *, 0xBA), M2C_FIELD(arg0, s16 *, 0xBC));
    f_SetIdentityMatrix(&g_ScratchMatrix1_u8Array);
    RotMatrixX(M2C_FIELD(arg0, s16 *, 0x54), &g_ScratchMatrix1_u8Array);
    RotMatrixZ(M2C_FIELD(arg0, s16 *, 0x58), &g_ScratchMatrix1_u8Array);
    RotMatrixY(M2C_FIELD(arg0, s16 *, 0x56), &g_ScratchMatrix1_u8Array);
    temp_s4 = arg0 + 0x98;
    MulMatrix0(&g_ScratchMatrix1_u8Array, &g_ScratchMatrix0, temp_s4);
    M2C_FIELD(arg0, s32 *, 0xAC) = (s32) M2C_FIELD(arg0, s16 *, 0x2E);
    M2C_FIELD(arg0, s32 *, 0xB0) = (s32) M2C_FIELD(arg0, s16 *, 0x32);
    M2C_FIELD(arg0, s32 *, 0xB4) = (s32) M2C_FIELD(arg0, s16 *, 0x36);
    f_SetScaleMatrix(&g_ScratchMatrix0, M2C_FIELD(temp_s2, s16 *, 0x38), M2C_FIELD(temp_s2, s16 *, 0x3A), M2C_FIELD(temp_s2, s16 *, 0x3C));
    f_SetIdentityMatrix(&g_ScratchMatrix1_u8Array);
    RotMatrixX(M2C_FIELD(temp_s2, s16 *, 8), &g_ScratchMatrix1_u8Array);
    RotMatrixZ(M2C_FIELD(temp_s2, s16 *, 0xC), &g_ScratchMatrix1_u8Array);
    RotMatrixY(M2C_FIELD(temp_s2, s16 *, 0xA), &g_ScratchMatrix1_u8Array);
    MulMatrix0(&g_ScratchMatrix0, &g_ScratchMatrix1_u8Array, &g_ScratchMatrix2);
    MulMatrix0(temp_s4, &g_ScratchMatrix2, temp_s2 + 0x18);
    ApplyRotMatrix(temp_s2, temp_s2 + 0x2C);
    M2C_FIELD(temp_s2, s32 *, 0x2C) = (s32) (M2C_FIELD(temp_s2, s32 *, 0x2C) + M2C_FIELD(arg0, s32 *, 0xAC));
    M2C_FIELD(temp_s2, s32 *, 0x30) = (s32) (M2C_FIELD(temp_s2, s32 *, 0x30) + M2C_FIELD(arg0, s32 *, 0xB0));
    M2C_FIELD(temp_s2, s32 *, 0x34) = (s32) (M2C_FIELD(temp_s2, s32 *, 0x34) + M2C_FIELD(arg0, s32 *, 0xB4));
}

typedef struct {
    u32 tag;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    s16 x1, y1;
    s16 x2, y2;
    u32 pad;
} LineF3;
#define primSetAddr(p, a) (((PrimTag *)(p))->addr = (u32)(a))
#define primGetAddr(p) ((u32)((PrimTag *)(p))->addr)
#define primAdd(ot, p) primSetAddr(p, primGetAddr(ot)), primSetAddr(ot, p)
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
#define LOAD(A, B) q = (u8 *)W_d1fb(A, 0xC8), cnt = A[1] + B[1], s = (u8 *)W_d1fb(B, 0xCC)
/* Projects the Potato Bug and the three scratchpad-linked target actors, then draws ribbon segments between
 * valid projected points. Before the event it also draws two vertical segments from the bug's linked model
 * part. */
void f_DrawPotatoBugTargetLinkRibbons(u8 *a) {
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
    if (H(a, 0x68) == 0 && a[1] != 0) {
        v.x = UH(W_d1fb(a, 0xC0), 0x2C) - (rcos(H(a, 0x56)) >> 7);
        v.y = UH(W_d1fb(a, 0xC0), 0x30);
        v.z = UH(W_d1fb(a, 0xC0), 0x34) + (rsin(H(a, 0x56)) >> 7);
        r = func_8003F7A0(&v, &p0);
        DEPTH(p0, r)
        if (p0.z > 0) {
            for (i = 0; i < 2; i++) {
                v.y -= 0x320;
                func_8003F7A0(&v, &p1);
                f_DrawPotatoBugTargetRibbonSegment(p0.xy, p1.xy, p0.z);
                p0.xy = p1.xy;
            }
        }
    }
    for (i = 0, LOAD(D_1F800240, D_1F800248); i < 2; i++, LOAD(D_1F800248, D_1F80024C)) {
        if (cnt != 0) {
            v.x = UH(q, 0x2C);
            v.y = UH(q, 0x30);
            v.z = UH(q, 0x34);
            r = func_8003F7A0(&v, &p0);
            DEPTH(p0, r)
            v.x = UH(s, 0x2C);
            v.y = UH(s, 0x30);
            v.z = UH(s, 0x34);
            r = func_8003F7A0(&v, &p1);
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
void f_BeginPotatoBugEatsLeavesEvent(u8 *a) {
    u8 *p = *(u8 **)(a + 0x10);
    u8 *q = *(u8 **)(p + 0xC4);
    u16 ang;
    u8 *r;
    u16 v;

    v = UH(q, 8);
    if (H(q, 8) >= 0x800) {
        ang = v | 0xF000;
    } else {
        ang = v;
    }
    func_8010F450(a, p, q);
    switch (a[6]) {
    case 0:
        if (a[0x2B] != 0) {
            D_800BF841 = 1;
            f_SetCameraMode(8);
            f_SetCameraFocusPosition(a + 0x2C);
            H(a, 0x48) = rcos(H(a, 0x56)) >> 4;
            H(a, 0x4C) = -rsin(H(a, 0x56)) >> 4;
            H(a, 0x80) = 0x8C;
            H(a, 0x82) = 0x118;
            H(a, 0x84) = 0x78;
            H(a, 0x86) = 0x78;
            H(a, 0x4A) = 0;
            H(a, 0x68) = 1;
            a[6]++;
        }
        break;
    case 1:
        f_SetCameraFocusPosition(a + 0x2C);
        H(a, 0x58) += 0x80;
        if (H(a, 0x58) >= (s16)ang) {
            H(a, 0x58) = ang;
            a[6]++;
        }
    case 2:
        f_SetCameraFocusPosition(a + 0x2C);
        H(a, 0x4A) += 0x100;
        if (H(a, 0x4A) >= 0x1000) {
            H(a, 0x4A) = 0x1000;
        }
        W_d1fb(a, 0x30) += H(a, 0x4A) << 8;
        if (a[0x29] != 0) {
            H(a, 0x62) = 1;
            a[0x46] = 0;
            H(a, 0x44) = 0x800;
            a[6]++;
        }
        break;
    case 3:
        f_SetCameraFocusPosition(a + 0x2C);
        if (H(a, 0xE) == 0) {
            H(a, 0x60) = 1;
            a[6]++;
        }
        break;
    case 4:
        f_SetCameraFocusPosition(a + 0x2C);
        if (H(a, 0xE) != 0) {
            a[6]++;
        }
        break;
    case 5:
        f_SetCameraFocusPosition(a + 0x2C);
        if ((u32)(a[0xE] - 1) >= 3) {
            W_d1fb(a, 0x2C) += H(a, 0x44) * H(a, 0x48);
            W_d1fb(a, 0x34) += H(a, 0x44) * H(a, 0x4C);
            r = *(u8 **)(a + 0xC0);
            H(r, 2) -= 4;
            H(a, 0x54) += 0x40;
            if (H(a, 0x54) >= 0x500) {
                H(a, 0x54) = 0x500;
                a[5] = 1;
                a[6] = 0;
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
extern s32 func_8010F450(u8 *, u8 *, u8 *);
/* Runs pickup phase 1, the Potato Bug's ordinary movement state machine around its linked target. It selects
 * facing from target yaw, responds to animation gates and proximity, adjusts yaw toward the target, and
 * advances the bug along its current heading. */
void f_UpdatePotatoBugLinkedTargetMovement(u8 *a)
{
    u8 *b = P_7be1(a, 0x10);
    u8 *c = P_7be1(b, 0xC4);
    s16 ang;
    s32 raw;
    s32 sv;
    u8 k;
    s16 dx;
    s16 dz;
    u16 v;



    sv = H(c, 8);
    raw = UH(c, 8);
    if (sv >= 0x800) {
        ang = raw | 0xF000;
    } else {
        ang = raw;
    }
    W_d1fb(a, 0x30) += H(a, 0x4A) << 8;
    func_8010F450(a, b, c);
    switch (a[6]) {
    case 0:
        if (a[0x46] == 0) {
            H(a, 0x58) = ang;
        } else {
            H(a, 0x58) = ang - 0x800;
        }
        if (a[0x5F] == 0) {
            a[0xBF] = 1;
            a[6] = 8;
        } else if (a[0x5F] == 1) {
            a[6] = 6;
        } else {
            k = 2;
            if (ang != 0) {
                k = ang > 0;
            }
            if (a[0x46] == k) {
                a[6]++;
            }
        }
        if (!(g_Tomba_appearanceFlags & 0x8200)) {
            dx = g_TombaX_u16_2 - UH(a, 0x2E);
            dz = g_TombaZ_u16_2 - UH(a, 0x36);
            if (SquareRoot0(dx * dx + dz * dz) < 0x2BD) {
                goto tail;
            }
        }
        a[6] = 9;
        a[7] = 0;
        break;
    case 1:
        if (H(a, 0xE) != 0) {
            break;
        }
        H(a, 0x60) = 0;
        H(P_7be1(a, 0xC0), 0) = 0x8C;
        if (a[0x46] == 0) {
            a[6]++;
        } else {
            a[6] = 3;
        }
        break;
    case 2:
        H(a, 0x58) -= 0x80;
        if ((s16)ang - 0x800 >= H(a, 0x58)) {
            H(a, 0x58) = ang - 0x800;
            a[0x46] = 1;
            a[6] = 4;
        }
        break;
    case 3:
        H(a, 0x58) += 0x80;
        if (H(a, 0x58) >= (s16)ang) {
            H(a, 0x58) = ang;
            a[0x46] = 0;
            a[6]++;
        }
        break;
    case 4:
        if (H(a, 0xE) == 0) {
            a[6]++;
        }
        break;
    case 5:
        if (H(a, 0xE) == 0) {
            break;
        }
        if (a[0x46] != 0) {
            H(a, 0x44) = -0x800;
        } else {
            H(a, 0x44) = 0x800;
        }
        H(a, 0x60) = 1;
        a[6] = 0;
        break;
    case 6:
        H(a, 0x58) = ang - 0x800;
        if (H(a, 0xE) != 0) {
            break;
        }
        H(a, 0x60) = 0;
        H(P_7be1(a, 0xC0), 0) = 0x8C;
        a[6]++;
        break;
    case 7:
        H(a, 0x58) = ang - 0x800;
        if ((s16)ang > 0) {
            a[6] = 3;
        }
        break;
    case 8:
        H(a, 0x58) = ang;
        if (a[0x5F] == 0) {
            a[5] = 2;
            a[6] = 0;
            H(a, 0x66) = 2;
        } else {
        tail:
            if ((u32)(a[0xE] - 1) < 3) {
                break;
            }
        }
        W_d1fb(a, 0x2C) += H(a, 0x44) * H(a, 0x48);
        W_d1fb(a, 0x34) += H(a, 0x44) * H(a, 0x4C);
        break;
    case 9:
        if (a[0x46] == 0) {
            H(a, 0x58) = ang;
        } else {
            H(a, 0x58) = ang - 0x800;
        }
        switch (a[7]) {
        case 0:
            if (H(a, 0xE) != 0) {
                break;
            }
            H(a, 0x60) = 0;
            H(P_7be1(a, 0xC0), 0) = 0x8C;
            a[7]++;
            break;
        case 1:
            if (g_Tomba_appearanceFlags & 0x8200) {
                break;
            }
            dx = g_TombaX_u16_2 - UH(a, 0x2E);
            dz = g_TombaZ_u16_2 - UH(a, 0x36);
            if (SquareRoot0(dx * dx + dz * dz) < 0x2BD) {
                a[7]++;
            }
            break;
        case 2:
            if (H(a, 0xE) != 0) {
                break;
            }
            H(a, 0x60) = 1;
            a[6] = 0;
            break;
        }
        break;
    }
}

s32 f_StepPotatoBugYawTowardTarget(u8 *p, s32 a1, s32 step);
/* Runs pickup phase 2, the event-completion choreography. It interpolates the bug between the three linked
 * leaf/plant targets, animates its model through eating passes, handles the camera-controlled final approach,
 * restores the forest anchor, and completes event 0x6B. */
void f_RunPotatoBugLeafEatingCompletionSequence(u8 *a)
{
    u8 *q = P_7be1(a, 0x10);
    u8 *t = P_7be1(q + (H(a, 0x66) << 2), 0xC0);
    s32 done = 0;
    s16 dx, dy, dz;
    u8 *u;
    s16 ang;
    s32 px, py, pz, ty, tz;

    switch (a[6]) {
    case 0:
        a[0] = 2;
        H(a, 0x40) = 0x10;
        H(a, 0x7A) = UH(a, 0x2E);
        H(a, 0x7C) = UH(a, 0x32);
        H(a, 0x7E) = UH(a, 0x36);
        a[6]++;
        break;
    case 1: {
        dx = UH(a, 0x7A) - UH(t, 0x2C);
        dy = UH(a, 0x7C) - UH(t, 0x30);
        dz = UH(a, 0x7E) - UH(t, 0x34);
        if ((u32)(a[0xE] - 1) >= 3) {
            if (H(a, 0x40) != 0) {
                H(a, 0x40)--;
            }
            H(a, 0x54) -= 0x10;
            if (H(a, 0x54) <= 0x400) {
                H(a, 0x54) = 0x400;
            }
            done = f_StepPotatoBugYawTowardTarget(a, 0, 0x40);
            if (H(a, 0x40) == 0 && done != 0) {
                if (P_7be1(a, 0x10) == D_1F800240) {
                    P_7be1(a, 0x14) = D_1F800248;
                    a[6]++;
                } else if (P_7be1(a, 0x10) == D_1F800248) {
                    P_7be1(a, 0x14) = D_1F80024C;
                    a[6]++;
                } else {
                    a[6] = 5;
                }
            }
        }
        px = dx * H(a, 0x40);
        py = dy * H(a, 0x40);
        pz = dz * H(a, 0x40);
        H(a, 0x2E) = UH(t, 0x2C) + (px >> 4);
        H(a, 0x32) = UH(t, 0x30) + (py >> 4);
        H(a, 0x36) = UH(t, 0x34) + (pz >> 4);
        break;
    }
    case 2:
        H(a, 0x2E) = UH(t, 0x2C);
        H(a, 0x32) = UH(t, 0x30);
        H(a, 0x36) = UH(t, 0x34);
        if ((u32)(a[0xE] - 1) >= 3) {
            H(a, 0x56) -= 0x40;
            if (H(a, 0x56) <= 0x200) {
                s16 v;
                H(a, 0x56) = 0x200;
                v = H(P_7be1(a, 0xC0), 2);
                a[6]++;
                a[7] = 0;
                H(a, 0x40) = 0x40;
                H(a, 0x64) = 0;
                H(a, 0x50) = v >> 3;
            }
        }
        break;
    case 3: {
        u = P_7be1(P_7be1(a, 0x14), 0xCC);
        dx = UH(t, 0x2C) - UH(u, 0x2C);
        dy = UH(t, 0x30) - UH(u, 0x30);
        dz = UH(t, 0x34) - UH(u, 0x34);
        ang = ratan2(-dy, dz);
        if ((u32)(a[0xE] - 1) >= 3) {
            if (H(a, 0x40) != 0) {
                H(a, 0x40)--;
            }
            switch (a[7]) {
            case 0:
                UH(P_7be1(a, 0xC0), 2) -= UH(a, 0x50);
                H(a, 0x56) += 0x40;
                if (H(a, 0x56) >= 0x400) {
                    H(a, 0x56) = 0x400;
                    H(P_7be1(a, 0xC0), 2) = 0;
                    H(a, 0x4E) = H(a, 0x54) >> 3;
                    a[7]++;
                }
                break;
            case 1:
                H(a, 0x54) -= UH(a, 0x4E);
                if (H(a, 0x54) <= 0) {
                    H(a, 0x54) = 0;
                    a[7]++;
                }
                break;
            case 2:
                if (H(a, 0x40) < 0x10) {
                    done = 1;
                    H(a, 0x64) = 0;
                    a[7] += done;
                }
                break;
            case 3:
                done = 1;
                H(a, 0x54) += UH(a, 0x4E);
                if (H(a, 0x54) >= 0x400) {
                    H(a, 0x54) = 0x400;
                    a[7] += done;
                }
                break;
            case 4:
                done = 1;
                UH(P_7be1(a, 0xC0), 2) += UH(a, 0x50);
                H(a, 0x56) += 0x40;
                if (H(a, 0x56) >= 0x600) {
                    H(a, 0x56) = 0x600;
                    H(P_7be1(a, 0xC0), 2) = -0x50;
                    a[7] += done;
                }
                break;
            case 5:
                done = 2;
                break;
            }
            if (done == 0) {
                if (H(a, 0x64) == 0) {
                    if (f_StepPotatoBugYawTowardTarget(a, ang, 0x40) != 0) {
                        H(a, 0x64) = 1;
                    }
                }
            } else {
                s32 sv, raw;
                t = P_7be1(P_7be1(a, 0x14), 0xC4);
                sv = H(t, 8);
                raw = UH(t, 8);
                if (sv >= 0x800) {
                    ang = raw | 0xF000;
                } else {
                    ang = raw;
                }
                if (f_StepPotatoBugYawTowardTarget(a, ang, 0x40) != 0 && done == 2) {
                    if (P_7be1(a, 0x10) == D_1F800240) {
                        P_7be1(a, 0x10) = D_1F800248;
                    } else {
                        P_7be1(a, 0x10) = D_1F80024C;
                    }
                    H(a, 0x66) = 3;
                    H(a, 0x42) = 0x20;
                    a[7] = 0;
                    a[6]++;
                }
            }
        }
        if (H(a, 0x64) != 0) {
            H(a, 0x58) = ang;
        }
        px = dx * H(a, 0x40);
        py = dy * H(a, 0x40);
        pz = dz * H(a, 0x40);
        H(a, 0x2E) = UH(u, 0x2C) + (px >> 6);
        H(a, 0x32) = UH(u, 0x30) + (py >> 6);
        H(a, 0x36) = UH(u, 0x34) + (pz >> 6);
        break;
    }
    case 4: {
        s32 oy, oz, r, sw;
        s16 x, y, z;
        u = P_7be1(q, 0xC4);
        oy = -(rsin(H(u, 8)) * 580) >> 12;
        r = -(rcos(H(u, 8)) * 540) >> 12;
        oz = (rsin(H(u, 0xA)) * (s16)r) >> 12;
        H(a, 0x7A) = UH(u, 0x2C) + (-(rcos(H(u, 0xA)) * (s16)r) >> 12);
        H(a, 0x7C) = UH(u, 0x30) + oy;
        H(a, 0x7E) = UH(u, 0x34) + oz;
        dx = UH(t, 0x2C) - UH(a, 0x7A);
        dy = UH(t, 0x30) - UH(a, 0x7C);
        dz = UH(t, 0x34) - UH(a, 0x7E);
        if ((u32)(a[0xE] - 1) >= 3) {
            if (H(a, 0x42) != 0) {
                H(a, 0x42)--;
            }
            sw = a[7];
            switch (sw) {
            case 0:
                H(a, 0x54) += 0x40;
                if (H(a, 0x54) >= 0x500) {
                    H(a, 0x54) = 0x500;
                    done = 1;
                }
                {
                s16 v, lim;
                v = UH(a, 0x56) + 0x40;
                lim = UH(u, 0xA) + 0x800;
                H(a, 0x56) = v;
                if (v >= lim) {
                    H(a, 0x56) = lim;
                    if (done != 0) {
                        a[0xBF] = 0;
                        a[7]++;
                    }
                }
                }
                break;
            case 1:
                if (H(a, 0x42) == 0) {
                    H(a, 0x48) = rcos(H(u, 0xA) + 0x800) >> 4;
                    H(a, 0x4C) = -rsin(H(u, 0xA) + 0x800) >> 4;
                    H(a, 0x4A) = 0x1000;
                    a[0x46] = 0;
                    H(a, 0x44) = 0x800;
                    a[5] = sw;
                    a[6] = 0;
                }
                break;
            }
        }
        px = dx * H(a, 0x42);
        py = dy * H(a, 0x42);
        pz = dz * H(a, 0x42);
        H(a, 0x2E) = UH(a, 0x7A) + (px >> 5);
        H(a, 0x32) = UH(a, 0x7C) + (py >> 5);
        H(a, 0x36) = UH(a, 0x7E) + (pz >> 5);
        break;
    }
    case 5:
        H(a, 0x32) = UH(t, 0x30);
        if (g_Tomba_appearanceFlags & 0x8200) {
            break;
        }
        {
            s32 ex = (s16)(g_TombaX_s8Array - UH(a, 0x2E));
            s32 ez = (s16)(g_TombaZ_s8Array - UH(a, 0x36));
            if (SquareRoot0(ex * ex + ez * ez) >= 0x191) {
                break;
            }
        }
        D_800BF841 = 1;
        f_SetCameraMode(8);
        f_SetCameraFocusPosition(a + 0x2C);
        P_7be1(a, 0x14) = 0;
        H(a, 0x52) = (0x4B1A - *(s32 *)(t + 0x34)) / 16;
        a[7] = 0;
        a[6]++;
    case 6:
        f_SetCameraFocusPosition(a + 0x2C);
        H(a, 0x32) += 0x10;
        if (H(a, 0x32) >= -0xD98) {
            H(a, 0x32) = -0xD98;
        }
        switch (a[7]) {
        case 0:
            UH(P_7be1(a, 0xC0), 2) += 5;
            H(a, 0x36) += UH(a, 0x52);
            if (H(P_7be1(a, 0xC0), 2) >= 0) {
                done++;
                H(P_7be1(a, 0xC0), 2) = 0;
                H(a, 0x36) = 0x4B1A;
            }
            H(a, 0x54) -= 0x40;
            if (H(a, 0x54) <= 0) {
                H(a, 0x54) = 0;
                done++;
            }
            if (done == 2) {
                a[7]++;
            }
            break;
        case 1:
            H(a, 0x56) -= 0x40;
            if (H(a, 0x56) <= 0x400) {
                H(a, 0x56) = 0x400;
                a[7]++;
            }
            break;
        case 2:
            if (H(a, 0x32) == -0xD98) {
                f_PlaySoundEffect(0x1C, 0, 0);
                a[7]++;
            }
            break;
        case 3:
            if (H(a, 0xE) == 0) {
                s16 yy = -0xD98;
                H(a, 0x2E) = 0x2380;
                P_7be1(a, 0x10) = 0;
                H(a, 0x32) = yy;
                H(a, 0x36) = 0x4B1A;
                H(P_7be1(a, 0xC0), 0) = 0x8C;
                f_PlaceActorOnTerrainSurface(a, H(a, 0x86) - H(a, 0x84), 0, 0);
                H(a, 0x32) = yy;
                H(a, 0x60) = 0;
                a[0] = 1;
                a[5] = 3;
                a[6] = 0;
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
    u8 *g = g_Tomba;
    u8 *cam = g_CameraState_u8Array;

    switch (a[6]) {
    case 0:
        if (H(a, 0xE) != 0) {
            break;
        }
        D_800BF9D3 = 1;
        H(a, 0x60) = 1;
        a[6]++;
    case 1:
        if (H(a, 0xE) == 0) {
            break;
        }
        H(a, 0x40) = 3;
        a[7] = 0;
        a[6]++;
    case 2:
        if ((u32)(a[0xE] - 1) < 3) {
            break;
        }
        H(a, 0x36) -= 8;
        switch (a[7]) {
        case 0:
            if (H(a, 0xE) != 0) {
                break;
            }
            if (--H(a, 0x40) == 0) {
                a[6]++;
            } else {
                a[7]++;
            }
            break;
        case 1:
            if (H(a, 0xE) != 0) {
                a[7] = 0;
            }
            break;
        }
        break;
    case 3:
        f_SetCameraMode(7);
        f_SetCameraFocusPosition(D_1F8000DC);
        f_StartCameraTransformInterpolation(cam, D_8014835C, 0x1E);
        a[6]++;
    case 4:
        if (f_UpdateCameraTransformInterpolation(cam) != 0) {
            H(a, 0x36) = 0x3CF0;
            if (D_800BF9CD & 1) {
                H(a, 0x40) = 0x3C28;
            } else {
                H(a, 0x40) = 0x3AB6;
            }
            a[6]++;
        }
        if ((u32)(a[0xE] - 1) >= 3) {
            H(a, 0x36) -= 8;
        }
        break;
    case 5:
        if ((u32)(a[0xE] - 1) < 3) {
            break;
        }
        H(a, 0x36) -= 8;
        if (H(a, 0x36) <= H(a, 0x40)) {
            a[6]++;
        }
        break;
    case 6:
        H(a, 0x32) += 0x10;
        if (H(a, 0x32) >= -0xC80) {
            H(a, 0x32) = -0xC80;
            a[6]++;
        }
        if ((u32)(a[0xE] - 1) >= 3) {
            H(a, 0x36) -= 8;
        }
        break;
    case 7:
        if (g_InteriorTransitionGate == 2) {
            a[6]++;
        }
        if ((u32)(a[0xE] - 1) >= 3) {
            H(a, 0x36) -= 8;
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
        H(g, 0x36) -= 0x82;
        H(a, 0x32) = -0xC80;
        H(a, 0x36) = 0x36B0;
        H(a, 0x60) = 0;
        H(P_7be1(a, 0xC0), 0) = 0x8C;
        a[6]++;
        break;
    case 9:
        if (g_InteriorTransitionGate != 0) {
            break;
        }
        if (D_800BF9D3 != 1) {
            a[5] = 5;
            a[6] = 0;
            break;
        }
        H(a, 0x50) = 0x40;
        a[6]++;
        break;
    case 10:
        H(a, 0x56) += H(a, 0x50);
        if (H(a, 0x56) >= 0x800) {
            H(a, 0x56) = 0x800;
            H(a, 0x60) = 1;
            H(a, 0x40) = H(g, 0x36) - H(a, 0x36);
            a[6]++;
        }
        break;
    case 11:
        if ((u32)(a[0xE] - 1) >= 3) {
            H(a, 0x56) += H(a, 0x50);
            if (H(a, 0x56) >= 0x1000) {
                H(a, 0x56) = 0x1000;
                a[6]++;
            }
        }
        H(a, 0x2E) = H(g, 0x2E) + ((rcos(H(a, 0x56) - 0x400) * H(a, 0x40)) >> 12);
        H(a, 0x36) = H(g, 0x36) + ((-rsin(H(a, 0x56) - 0x400) * H(a, 0x40)) >> 12);
        break;
    case 12:
        H(a, 0x56) -= H(a, 0x50);
        if (H(a, 0x56) <= 0xC00) {
            H(a, 0x56) = 0xC00;
            a[6]++;
        }
        break;
    case 13:
        if ((u32)(a[0xE] - 1) < 3) {
            break;
        }
        H(a, 0x36) += 8;
        if (H(a, 0x36) >= 0x3A34) {
            s32 y;
            D_800BF9D3 = 0;
            f_RestorePreviousCameraMode();
            f_EndScriptedInteractionAudio();
            y = -0xD98;
            H(a, 0x2E) = 0x2380;
            H(a, 0x36) = 0x4B1A;
            H(a, 0x32) = y;
            H(P_7be1(a, 0xC0), 0) = 0x8C;
            f_PlaceActorOnTerrainSurface(a, H(a, 0x86) - H(a, 0x84), 0, 0);
            a[0] = 1;
            H(a, 0x32) = y;
            H(a, 0x60) = 0;
            a[5] = 3;
            a[6] = 0;
        }
        break;
    }
    if (a[6] < 8) {
        H(g, 0x58) = -0x100;
    }
}

/* Runs pickup phase 5 through PotatoBugProgress states 3, 4, 10, and 11. It lowers the bug into its scene,
 * emits periodic eating effects and sounds, performs the final orbit around Tomba, then moves it out and
 * destroys the actor. */
void f_RunPotatoBugPostEventDepartureSequence(u8 *a)
{
    u8 *t = g_Tomba;

    switch (a[6]) {
    case 0:
        if (D_800BF9D3 == 3) {
            U(a, 0x60) = 1;
            a[6]++;
        }
        break;
    case 1:
        if ((u8)(a[0xE] - 1) < 3) {
            break;
        }
        U(a, 0x36) -= 8;
        if (H(a, 0x36) < 0x35E9) {
            U(a, 0x60) = 0;
            D_800BF9D3 = 4;
            U(a, 0x36) = 0x35E8;
            a[6]++;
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
            U(a, 0x36) -= 0x96;
            func_8011A7A8(a + 0x2C, 1);
            U(a, 0x36) += 0x96;
        }
        if (D_800BF9D3 == 7) {
            U(a, 0x50) = 0x40;
            a[6]++;
        }
        break;
    case 3:
        U(a, 0x56) += U(a, 0x50);
        if (H(a, 0x56) >= 0xC00) {
            U(a, 0x56) = 0xC00;
            U(a, 0x60) = 1;
            a[6]++;
        }
        break;
    case 4:
        U(a, 0x36) += 8;
        if (H(a, 0x36) >= 0x367E) {
            U(a, 0x36) = 0x364C;
            a[6]++;
        }
        break;
    case 5:
        U(a, 0x56) -= U(a, 0x50);
        if (H(a, 0x56) < 0x801) {
            U(a, 0x56) = 0x800;
            U(a, 0x40) = U(t, 0x36) - U(a, 0x36);
            a[6]++;
        }
        break;
    case 6:
        if ((u8)(a[0xE] - 1) >= 3) {
            U(a, 0x56) += U(a, 0x50);
            if (H(a, 0x56) >= 0x1000) {
                D_800BF9D3 = 8;
                U(a, 0x56) = 0x1000;
                a[6]++;
            }
        }
        U(a, 0x2E) = U(t, 0x2E) + ((rcos(H(a, 0x56) - 0x400) * H(a, 0x40)) >> 12);
        U(a, 0x36) = U(t, 0x36) + ((-rsin(H(a, 0x56) - 0x400) * H(a, 0x40)) >> 12);
        break;
    case 7:
        U(a, 0x56) -= U(a, 0x50);
        if (H(a, 0x56) < 0xC01) {
            U(a, 0x56) = 0xC00;
            a[6]++;
        }
        break;
    case 8:
        if ((u8)(a[0xE] - 1) < 3) {
            break;
        }
        U(a, 0x36) += 0x10;
        if (H(a, 0x36) >= 0x3872) {
            a[4] = 3;
        }
        break;
    }
}

/* Restores the Potato Bug to its fixed forest anchor, places it on terrain, resets presentation state, and
 * selects pickup phase 3 with a cleared special phase. */
void f_ResetPotatoBugToForestAnchor(u8 *a)
{
    s16 y = -0xD98;
    *(s16 *)(a + 0x2E) = 0x2380;
    *(s16 *)(a + 0x32) = y;
    *(s16 *)(a + 0x36) = 0x4B1A;
    **(s16 **)(a + 0xC0) = 0x8C;
    f_PlaceActorOnTerrainSurface(a, *(s16 *)(a + 0x86) - *(s16 *)(a + 0x84), 0, 0);
    a[0] = 1;
    *(s16 *)(a + 0x32) = y;
    *(s16 *)(a + 0x60) = 0;
    a[5] = 3;
    a[6] = 0;
}

/* Moves the Potato Bug's Y rotation toward a target by a fixed step without overshooting. Returns true once
 * the target yaw is reached exactly. */
s32 f_StepPotatoBugYawTowardTarget(u8 *p, s32 a1, s32 step)
{
    s16 target = a1;
    s16 cur = *(s16 *)(p + 0x58);

    if (cur == target) {
        return 1;
    }
    if (target < cur) {
        *(s16 *)(p + 0x58) = cur - step;
        if (target >= *(s16 *)(p + 0x58)) {
            *(s16 *)(p + 0x58) = a1;
            return 1;
        }
    } else if (cur < target) {
        *(s16 *)(p + 0x58) = cur + step;
        if (*(s16 *)(p + 0x58) >= target) {
            *(s16 *)(p + 0x58) = a1;
            return 1;
        }
    }
    return 0;
}

/* Runs pickup phase 3 by raising the bug toward its fixed forest height and, once its current animation gate
 * clears, resetting the local animation flag and advancing the phase substate. */
void f_UpdatePotatoBugForestSettlePhase(u8 *p)
{
    *(s16 *)(p + 0x32) += 0x10;
    if (*(s16 *)(p + 0x32) >= -0xD98) {
        *(s16 *)(p + 0x32) = -0xD98;
    }
    if (p[6] == 0 && *(s16 *)(p + 0xE) == 0) {
        *(s16 *)(p + 0x60) = 0;
        p[6]++;
    }
}

extern u8 D_8014D94C[];
void func_8012D9B4(u8 *a) {
    switch (a[6]) {
    case 0:
        if (a[0x2B] != 0) {
            H(a, 0x4A) = -0x1000;
            H(a, 0x50) = 0x200;
            a[6]++;
        }
        break;
    case 1:
        a[8] = 1;
        if (H(a, 0x54) < 0x800) {
            H(a, 0x54) = (UH(a, 0x54) + 0x100) & 0xFFF;
        }
        W_d1fb(a, 0x30) += H(a, 0x4A) << 8;
        UH(a, 0x4A) += UH(a, 0x50);
        if (H(a, 0x4A) >= 0) {
            a[6]++;
        }
        break;
    case 2:
        a[8] = 1;
        if (H(a, 0x54) < 0x800) {
            H(a, 0x54) = (UH(a, 0x54) + 0x100) & 0xFFF;
        }
        W_d1fb(a, 0x30) += H(a, 0x4A) << 8;
        UH(a, 0x4A) += UH(a, 0x50);
        f_ResolveActorAreaPlanePosition(a);
        if (f_ProbeActorTerrainAlongFacing(a, 0, (s16)(UH(a, 0x86) - UH(a, 0x84))) != 0) {
            H(a, 0x40) = 0x96;
            H(a, 0x80) = 0x8C;
            H(a, 0x82) = 0x118;
            H(a, 0x84) = 0x3C;
            a[0x5E] = 1;
            H(a, 0x86) = 0xC4;
            a[6]++;
            f_StartActorSkeletalAnimation(a, D_8014D94C, 1);
        }
        break;
    case 3:
        if (--H(a, 0x40) == 0) {
            a[0x5E] = 0;
            a[6]++;
        }
        break;
    case 4:
        a[8] = 1;
        if (H(a, 0x54) > 0) {
            H(a, 0x54) = (UH(a, 0x54) + 0x100) & 0xFFF;
        } else {
            H(a, 0x80) = 0x8C;
            H(a, 0x82) = 0x118;
            H(a, 0x84) = 0x88;
            H(a, 0x86) = 0xC4;
            a[6] = 0;
            f_PlaceActorOnTerrainSurface(a, 0xC4 - H(a, 0x84), 0, 0);
            f_StartActorSkeletalAnimation(a, D_8014D94C, 0);
        }
        break;
    }
}

extern s8 g_CameraState_mode;
extern s32 D_800E7F5C;
s32 func_8012DBF8(u8 *a) {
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

#define U_0cc7(p, o) (*(u16 *)((p) + (o)))
#define S(p, o) (*(s16 *)((p) + (o)))
#define W_c789(p, o) (*(s32 *)((p) + (o)))
#define P_9f5f(p, o) (*(u8 **)((p) + (o)))
s32 func_8012DDC4(u8 *a, u8 *b)
{
    u8 *m;
    s32 t;
    s32 d;
    s32 e;
    s32 x, y, z;

    switch (a[6]) {
    case 0:
        a[6] = 1;
        m = P_9f5f(b, 0xC4);
        x = W_c789(m, 0x2C);
        d = S(a, 0x86) - S(a, 0x84) - 0x1F4;
        y = W_c789(m, 0x30);
        z = W_c789(m, 0x34);
        S(a, 0x40) = 0x1B;
        S(a, 0x48) = ((x - S(a, 0x2E)) << 8) / S(a, 0x40);
        S(a, 0x4A) = ((y - d - S(a, 0x32)) << 8) / S(a, 0x40);
        e = S(a, 0x36) - 0x14;
        S(a, 0x4C) = ((z - e) << 8) / S(a, 0x40);
        S(a, 0x50) = -0x3000;
        S(a, 0x52) = 0x360;
        break;
    case 1:
        if (S(a, 0x40) == 0) {
            a[6] = 2;
            S(a, 0x40) = 0xF;
            U_0cc7(a, 0x2E) = U_0cc7(P_9f5f(b, 0xC4), 0x2C);
            U_0cc7(a, 0x32) = U_0cc7(P_9f5f(b, 0xC4), 0x30) - (U_0cc7(a, 0x86) - U_0cc7(a, 0x84) - 0x1F4);
            U_0cc7(a, 0x36) = U_0cc7(P_9f5f(b, 0xC4), 0x34) + 0x14;
        } else {
            U_0cc7(a, 0x40)--;
            W_c789(a, 0x2C) += S(a, 0x48) << 8;
            W_c789(a, 0x30) += S(a, 0x4A) << 8;
            W_c789(a, 0x34) += S(a, 0x4C) << 8;
            t = S(a, 0x50);
            U_0cc7(a, 0x50) += U_0cc7(a, 0x52);
            W_c789(a, 0x30) += t << 8;
        }
        break;
    case 2:
        if (--S(a, 0x40) == -1) {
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

void func_8012E048(u8 *a) {
    u8 *p;
    u8 *g;
    s32 d;

    g = g_SceneState_u8Array;
    p = (u8 *)W_d1fb(g, 0x5C);
    if (g[0xE] == 0) {
        a[4] = 3;
    }
    switch (a[5]) {
    case 0:
        if (g_EventUseRockCrabsForBalance == 0xFF) {
            a[5] = 4;
        } else {
            H(a, 0x40) = 0xC;
            a[5]++;
        }
        break;
    case 1:
        if (--H(a, 0x40) == -1) {
            a[5]++;
        }
        a[1] = 0;
        break;
    case 2:
        if (func_8012DBF8(a) != 0) {
            a[5]++;
        }
        break;
    case 3:
        if (func_8012DDC4(a, p) != 0) {
            a[5]++;
        }
        break;
    case 4:
        H(a, 0x2E) = UH(W_d1fb(p, 0xC4), 0x2C);
        d = UH(a, 0x86) - UH(a, 0x84) - 0x1F4;
        H(a, 0x32) = UH(W_d1fb(p, 0xC4), 0x30) - d;
        H(a, 0x36) = UH(W_d1fb(p, 0xC4), 0x34) + 0x14;
        break;
    }
}

extern u8 D_80141FF8[];
/* Three-mode Rock Crab item lifecycle. The grabbed-item path starts Use Rock Crabs for Balance (event 0x21),
 * grants item 0x31, and despawns the pickup.\n\nEvent ownership atlas: starts 0x21 Use Rock Crabs for
 * Balance!. */
void f_UpdateRockCrabItemPickupActor(u8 *a)
{
    u8 *g;
    u8 *st;
    s16 d;
    s32 k;

    switch (a[4]) {
    case 0:
        g = g_FileTable_u8Array;
        if (f_InitializeMultiPartActorModel(a, 6, *(s32 *)(g + 0x50), D_80141FF8) != 0) {
            break;
        }
        *(s32 *)(a + 0x3C) = *(s32 *)(g + 0x54);
        f_StartActorSkeletalAnimation(a, D_8014D94C, 0);
        *(s16 *)(a + 0x80) = 0x8C;
        *(s16 *)(a + 0x82) = 0x118;
        *(s16 *)(a + 0x84) = 0x88;
        *(s16 *)(a + 0x86) = 0xC4;
        *(s16 *)(a + 0x54) = 0;
        *(s16 *)(a + 0x58) = 0;
        a[4]++;
        switch (a[3]) {
        case 0:
            a[0] = 1;
            a[0x2B] = 0;
            a[0xBE] = 0;
            f_PlaceActorOnTerrainSurface(a, *(s16 *)(a + 0x86) - *(s16 *)(a + 0x84), 0, 0);
            f_ApplyActorOrientationToRotation(a, 0);
            a[0x5E] = 0;
            break;
        case 1:
            *(s16 *)(a + 0x56) = -0x400;
            break;
        case 2:
            *(s16 *)(a + 0x56) = 0x400;
            break;
        }
        break;
    case 1:
        f_TestAndQueueActorForRender(a);
        st = g_SceneState_u8Array;
        if (st[1] == 0) {
            switch (a[3]) {
            case 0:
                func_8012D9B4(a);
                a[0x2B] = 0;
                break;
            case 1:
                st = *(u8 **)(st + 0x5C);
                d = *(s16 *)(a + 0x86) - *(s16 *)(a + 0x84) - 0x1F4;
                *(s16 *)(a + 0x32) = *(s16 *)(*(u8 **)(st + 0xC8) + 0x30) - d;
                break;
            case 2:
                func_8012E048(a);
                break;
            }
            if (a[1] == 0) {
                break;
            }
            f_AdvanceActorAnimationAndStoreCompletion(a);
        }
        f_UpdateActorScaledOffsetModelTransforms(a);
        break;
    case 2:
        f_TestAndQueueActorForRender(a);
        f_AdvanceActorAnimationAndStoreCompletion(a);
        k = a[5];
        if (k == 1) {
            a[8] = 1;
        } else if (k != 0 && k < 4) {
            if (g_Tomba_health != 0) {
                f_StartEvent(0x21);
                f_AddItemWithMessage(0x31, 1);
                f_DespawnGrabbedItem(a);
            }
            a[4] = 3;
        }
        f_UpdateActorScaledOffsetModelTransforms(a);
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void func_8012E438(void *arg0) {
    M2C_FIELD(arg0, s16 *, 0x80) = 0x8C;
    M2C_FIELD(arg0, s16 *, 0x82) = 0x118;
    M2C_FIELD(arg0, s16 *, 0x84) = 0x88;
    M2C_FIELD(arg0, s16 *, 0x86) = 0xC4;
}

void func_8012E45C(void *arg0) {
    M2C_FIELD(arg0, s16 *, 0x80) = 0x8C;
    M2C_FIELD(arg0, s16 *, 0x82) = 0x118;
    M2C_FIELD(arg0, s16 *, 0x84) = 0x3C;
    M2C_FIELD(arg0, s16 *, 0x86) = 0xC4;
}

/* Compact Rock Crab collection helper that starts event 0x21, grants item 0x31 with its native message,
 * despawns the grabbed actor, and marks it retired.\n\nEvent ownership atlas: starts 0x21 Use Rock Crabs for
 * Balance!. */
void f_CollectRockCrabItemPickup(void *arg0) {
    if (g_Tomba_health != 0) {
        f_StartEvent(0x21);
        f_AddItemWithMessage(0x31, 1);
        f_DespawnGrabbedItem(arg0);
    }
    M2C_FIELD(arg0, s8 *, 4) = 3;
}

typedef struct { u16 x, y, z; } PtE4D0;
extern u8 D_8014D97C[];
extern PtE4D0 *D_80148C2C[];
#define VH(p, o) (*(volatile s16 *)((u8 *)(p) + (o)))
void func_8012E4D0(u8 *a)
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
        H(a, 0x6A) = r;
        p = (u16 *)D_80148C2C[a[3]]; p += r * 3;
        UH(a, 0x64) = *p++;
        UH(a, 0x66) = p[0];
        UH(a, 0x68) = p[1];
        a[0xBE] = f_TestWrappedAngleSide((s16)ratan2(-(s16)(UH(a, 0x68) - UH(a, 0x36)), (s16)(UH(a, 0x64) - UH(a, 0x2E))), H(a, 0x60), 0);
        if (a[0xBE] != old) {
            H(a, 0x40) = 0x10;
            a[6]++;
        } else {
            a[6] = 2;
        }
        break;
    case 1:
        if (--H(a, 0x40) == 0) {
            a[6]++;
            f_ApplyActorOrientationToRotation(a, 0);
        } else {
            UH(a, 0x56) += 0x80;
        }
        break;
    case 2:
        a[6]++;
        f_StartActorSkeletalAnimationBlend(a, D_8014D97C, 1, 4);
        H(a, 0x40) = 0x2D;
        H(a, 0x4E) = ((H(a, 0x64) - H(a, 0x2E)) << 8) / H(a, 0x40);
        H(a, 0x50) = ((H(a, 0x66) - H(a, 0x32)) << 8) / H(a, 0x40);
        H(a, 0x52) = ((H(a, 0x68) - H(a, 0x36)) << 8) / H(a, 0x40);
        break;
    case 3:
        if (--H(a, 0x40) == 0) {
            a[6] = 0;
        }
        *(s32 *)(a + 0x2C) += H(a, 0x4E) << 8;
        *(s32 *)(a + 0x30) += H(a, 0x50) << 8;
        *(s32 *)(a + 0x34) += H(a, 0x52) << 8;
        break;
    }
}

extern s16 g_TombaY;
#define H(p,o) (*(s16 *)((u8 *)(p) + (o)))
#define W_bd21(p,o) (*(s32 *)((u8 *)(p) + (o)))
void func_8012E7A8(u8 *a) {
    s32 *p = (s32 *)(a + 0x6C);
    s32 d;
    u16 y;
    switch (a[6]) {
    case 0:
        a[6] = 1;
        H(a,0x50) = 0;
        p[1] = 0;
    case 1:
        y = (u16)g_TombaY;
        if ((u16)(y + 0xA26) < 0x11B) {
            H(a,0x32) = y;
            H(a,0x50) += 0x40;
            p[1] -= rsin(H(a,0x50)) * 96;
            W_bd21(a,0x30) += p[1];
        } else {
            H(a,0x66) = H(a,0x32);
            H(a,0x50) = 0;
            a[6]++;
            p[1] = 0;
        }
        break;
    case 2:
        if ((u16)((u16)g_TombaY + 0xA26) < 0x11B) {
            a[6] = 3;
        } else {
            H(a,0x50) += 0x40;
            p[1] -= rsin(H(a,0x50)) * 96;
            W_bd21(a,0x30) = (H(a,0x66) << 16) + p[1];
        }
        break;
    case 3:
        d = g_TombaY - H(a,0x32);
        if ((u16)(d + 0xA) >= 0x15) {
            W_bd21(a,0x30) += d << 13;
        } else {
            a[6] = 0;
            H(a,0x32) = (u16)g_TombaY;
        }
        break;
    }
    d = H(a,0x32);
    if (d >= -0x90B) {
        H(a,0x32) = -0x90C;
    } else if (d < -0xA26) {
        H(a,0x32) = -0xA26;
    }
}

extern s16 *D_80148C38[];
#define PT_136b() pt = D_80148C38[a[3] - 3]; pt += H(a, 0x40) * 3
void func_8012E984(u8 *a) {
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
            H(a, 0x40) = 0x3C;
        } else {
            H(a, 0x40) = 0;
            a[0x5F] = 0;
        }
        H(a, 0x4E) = 0x20;
        a[6]++;
    case 1:
        PT_136b();
        g = g_SceneState_u8Array;
        x = H(g, 8) - pt[0];
        y = H(g, 0xA) + pt[1];
        z = H(g, 0xC) + pt[2];
        if (a[0x5F] & 1) {
            if (++H(a, 0x40) >= 0x78) {
                H(a, 0x40) = 0;
            }
            PT_136b();
            x += H(g, 8) - pt[0];
            x /= 2;
            y += H(g, 0xA) + pt[1];
            y /= 2;
            z += H(g, 0xC) + pt[2];
            z /= 2;
            if (!(H(a, 0x40) & 7)) {
                H(a, 0x42) = f_CalculateYawFromPositionToPoint(a + 0x2C, (s16)x, (s16)z) & 0xFFF;
            }
        }
        a[0x5F]++;
        if (D_800BFA22 >= 0x28) {
            H(a, 0x4E) = 0x40;
            a[6]++;
        }
        goto setpos;
    case 2:
        PT_136b();
        g2 = g_SceneState_u8Array;
        x = H(g2, 8) - pt[0];
        y = H(g2, 0xA) + pt[1];
        z = H(g2, 0xC) + pt[2];
        if (++H(a, 0x40) >= 0x78) {
            H(a, 0x40) = 0;
        }
        if (!(H(a, 0x40) & 7)) {
            H(a, 0x42) = f_CalculateYawFromPositionToPoint(a + 0x2C, (s16)x, (s16)z) & 0xFFF;
        }
    setpos:
        H(a, 0x2E) = x;
        H(a, 0x32) = y;
        H(a, 0x36) = z;
        break;
    }
    H(a, 0x56) = f_StepWrappedAngleToward(H(a, 0x42), H(a, 0x56), H(a, 0x4E));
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
static inline void setmove3(u8 *a, s32 x, s32 y, s32 z, s16 n) {
    H(a, 0x40) = n;
    H(a, 0x48) = ((x - H(a, 0x2E)) << 4) / n;
    H(a, 0x4A) = ((y - H(a, 0x32)) << 4) / H(a, 0x40);
    H(a, 0x4C) = ((z - H(a, 0x36)) << 4) / H(a, 0x40);
}
void func_8012ED0C(u8 *a) {
    u8 *p;
    s16 n;

    switch (a[6]) {
    case 0:
        setmove3(a, 0x3340, -0x23F0, 0x72D8, 0x20);
        a[6] = 1;
        H(a, 0x56) = f_CalculateYawFromPositionToPoint(a + 0x2C, 0x3340, 0x72D8) & 0xFFF;
        break;
    case 1:
        *(s32 *)(a + 0x2C) += H(a, 0x48) << 12;
        *(s32 *)(a + 0x30) += H(a, 0x4A) << 12;
        *(s32 *)(a + 0x34) += H(a, 0x4C) << 12;
        n = --H(a, 0x40);
        if (n == 0) {
            if (a[3] == 3) {
                f_PlaySoundEffect(0x94, -0xA, -0x14);
                p = f_SpawnTreasureHouseGuardQuestActor(a, 2);
                H(p, 0x2E) = 0x3340;
                H(p, 0x32) = -0x23F0;
                H(p, 0x36) = 0x72D8;
                p[0x28] |= 0x80;
            }
            a[4] = 3;
        } else if (n == 8) {
            p = f_SpawnTransientEffectAtFixedPosition(0x706, a + 0x2C, -0x32);
            p[0x28] |= 0x80;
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
    switch (H(a, 0x7E)) {                                                                                              \
    case 0:                                                                                                            \
        UH(a, 0xB8) += 0x10;                                                                                           \
        UH(a, 0xBA) += 0x10;                                                                                           \
        UH(a, 0xBC) += 0x10;                                                                                           \
        if (UH(a, 0xB8) >= 0x1200) {                                                                                   \
            H(a, 0x7E)++;                                                                                              \
        }                                                                                                              \
        break;                                                                                                         \
    case 1:                                                                                                            \
        UH(a, 0xB8) -= 0x10;                                                                                           \
        UH(a, 0xBA) -= 0x10;                                                                                           \
        UH(a, 0xBC) -= 0x10;                                                                                           \
        if (UH(a, 0xB8) <= 0x1000) {                                                                                   \
            H(a, 0x7E)--;                                                                                              \
        }                                                                                                              \
        break;                                                                                                         \
    }                                                                                                                  \
    f_UpdateActorScaledOffsetModelTransforms(a);
/* Shared multipart lifecycle used by Forest Entrance ghost modes 0-2 and Rock Crab balance modes 3-8,
 * including terrain placement, animation, effects, rendering, and cleanup. */
void f_UpdateForestGhostAndRockCrabActor(u8 *a)
{
    u8 *s;
    u8 *st;
    u8 *g;
    s32 v;

    switch (a[4]) {
    case 0:
        s = g_FileTable_u8Array;
        if (f_InitializeMultiPartActorModel(a, 7, W_d1fb(s, 0x58), D_80142120) != 0) {
            break;
        }
        v = W_d1fb(s, 0x5C);
        H(a, 0x80) = 0x50;
        H(a, 0x82) = 0xA0;
        H(a, 0x84) = 0x64;
        H(a, 0x86) = 0xC8;
        a[0x1B] = 1;
        a[0] = 1;
        a[0x5E] = 0;
        a[0x29] = 0;
        a[0xD] |= 1;
        W_d1fb(a, 0x3C) = v;
        a[4]++;
        if (a[3] < 3) {
            f_ResolveActorAreaPlanePosition(a);
            f_ApplyAreaPlaneDirectionToActor(a);
            {
                u16 x = g_GroundYaw_u16;
                u16 y = g_GroundPitch_u16;
                H(a, 0x7E) = 0;
                H(a, 0x60) = x;
                H(a, 0x62) = y;
            }
            func_80119B20(a);
        }
        H(a, 0x6A) = 0;
        H(a, 0x64) = UH(a, 0x2E);
        H(a, 0x66) = UH(a, 0x32);
        H(a, 0x68) = UH(a, 0x36);
        if (a[3] == 0) {
            a[0xBE] = 0;
            f_ApplyActorOrientationToRotation(a, 0);
            f_StartActorSkeletalAnimation(a, D_8014D97C, 1);
            a[5] = 1;
        } else if ((u8)(a[3] - 1) < 2) {
            a[0xBE] = 1;
            f_ApplyActorOrientationToRotation(a, 0);
            f_StartActorSkeletalAnimation(a, D_8014D97C, 0);
            a[5] = 0;
        } else {
            f_StartActorSkeletalAnimation(a, D_8014D97C, 1);
            a[5] = 3;
            a[0] = 2;
        }
        break;
    case 1:
        if (g_UsingItem != 0 || g_ScriptedInteractionMode != 0) {
            if (f_TestAndQueueActorForRender(a) != 0) {
                PULSE_F54(a)
            }
        }
        switch (a[5]) {
        case 0:
            f_TestAndQueueActorForRender(a);
            func_8012E4D0(a);
            break;
        case 1:
            f_TestAndQueueActorForRender(a);
            func_8012E7A8(a);
            break;
        case 3:
            a[1] = 1;
            func_8012E984(a);
            break;
        case 4:
            a[1] = 1;
            func_8012ED0C(a);
            break;
        }
        if (a[1] != 0) {
            PULSE_F54(a)
        }
        break;
    case 2:
        f_TestAndQueueActorForRender(a);
        switch (a[5]) {
        case 0:
        case 5:
        case 6:
        case 8:
            switch (a[6]) {
            case 0:
                a[6]++;
                a[0] = 1;
                if (a[3] == 0) {
                    H(a, 0x40) = 0;
                } else {
                    H(a, 0x40) = 0x10;
                    f_StartActorSkeletalAnimation(a, D_8014D97C, 2);
                }
            case 1:
                H(a, 0x40)--;
                if (H(a, 0x40) == -1) {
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
            break;
        case 4:
        case 7:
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
                    H(a, 0x40) = 0;
                } else {
                    H(a, 0x40) = 0x10;
                    f_StartActorSkeletalAnimation(a, D_8014D97C, 2);
                }
            case 1:
                H(a, 0x40)--;
                if (H(a, 0x40) == -1) {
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
            break;
        case 1:
            switch (a[6]) {
            case 0:
                a[6] = 1;
                f_StartActorSkeletalAnimation(a, D_8014D97C, 3);
                f_PlaySoundEffect(0x95, 0, 0);
                break;
            case 1:
                break;
            case 2:
                if (g_TombaX < 0x4930) {
                    g = g_Tomba;
                    H(g, 0x2E) = 0x4930;
                    H(g, 0x36) = 0x27B0;
                }
                break;
            }
            break;
        case 2:
            a[5] = 3;
            break;
        case 3:
            if (g_Tomba_health == 0) {
                a[0] = 2;
                a[4] = 3;
                f_SpawnTransientEffectAtFixedPosition(0x706, a + 0x2C, -0x20);
            } else {
                a[0] = 2;
                a[4] = 3;
                f_SpawnCapturedForestGhostQuestActor(a, a[3]);
                st = (u8 *)&g_GameState;
                st[0x1A4] |= 1 << a[3];
                f_SpawnTransientEffectAtFixedPosition(0x706, a + 0x2C, -0x20);
            }
            break;
        }
        if (a[1] != 0) {
            PULSE_F54(a)
        }
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void func_8012F694(u8 *a)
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
            H(a, 0x40) = 0;
        } else {
            H(a, 0x40) = 0x10;
            f_StartActorSkeletalAnimation(a, D_8014D97C, 2);
        }
    case 1:
        if (--H(a, 0x40) == -1) {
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

void func_8012F79C(u8 *a)
{
    switch (a[6]) {
    case 0:
        a[6]++;
        f_StartActorSkeletalAnimation(a, D_8014D97C, 3);
        f_PlaySoundEffect(0x95, 0, 0);
        break;
    case 1:
        break;
    case 2:
        if (g_TombaX < 0x4930) {
            u8 *t = g_Tomba;
            *(s16 *)(t + 0x2E) = 0x4930;
            *(s16 *)(t + 0x36) = 0x27B0;
        }
        break;
    }
}

void func_8012F844(u8 *a)
{
    if (g_Tomba_health == 0) {
        a[0] = 2;
        a[4] = 3;
        f_SpawnTransientEffectAtFixedPosition(0x706, a + 0x2C, -0x20);
    } else {
        a[0] = 2;
        a[4] = 3;
        f_SpawnCapturedForestGhostQuestActor(a, a[3]);
        g_GameState.pad1[0x1A3] |= 1 << a[3];
        f_SpawnTransientEffectAtFixedPosition(0x706, a + 0x2C, -0x20);
    }
}

void func_8012F8E0(u8 *a) {
    switch (a[6]) {
    case 0:
        a[6]++;
        a[0] = 1;
        if (a[3] == 0) {
            H(a, 0x40) = 0;
        } else {
            H(a, 0x40) = 0x10;
            f_StartActorSkeletalAnimation(a, D_8014D97C, 2);
        }
    case 1:
        if (--H(a, 0x40) == -1) {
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
u8 *func_80136C10(u8 *a0);
void func_8012F9A8(u8 *a) {
    switch (a[5]) {
    case 0:
        if (f_InitializeMultiPartActorModel(a, 4, g_FileTable_s32Array[0x18], D_80142258) != 0) {
            break;
        }
        {
            s32 r = g_FileTable_s32Array[0x19];
            u16 x = UH(a, 0x2E);
            u16 y = UH(a, 0x32);
            u16 z = UH(a, 0x36);

            W_d1fb(a, 0x7C) = (s32)D_8014DA1C;
            W_d1fb(a, 0x3C) = r;
            UH(a, 0x74) = x;
            UH(a, 0x76) = y;
            UH(a, 0x6A) = z;
        }
    case 1:
        a[0x2A] = 0;
        UH(a, 0x2E) = UH(a, 0x74);
        UH(a, 0x32) = UH(a, 0x76);
        UH(a, 0x36) = UH(a, 0x6A);
        f_UpdateActorScaledOffsetModelTransforms(a);
        f_SetActorAnimation(a, 0, 0);
        a[0] = 2;
        H(a, 0x80) = 0x60;
        H(a, 0x82) = 0xC0;
        H(a, 0x84) = 0xA0;
        H(a, 0x86) = 0x100;
        func_80041AC0(a);
        H(a, 0x62) = 0;
        H(a, 0x54) = 0;
        f_ApplyActorOrientationToRotation(a, 1);
        a[0x5F] = 0;
        a[0x29] = 0;
        a[0x2B] = 0;
        a[0xBF] = 0;
        if ((W_d1fb(a, 0x10) = func_80136C10(a)) != 0) {
            a[5] = 5;
            a[7] = 0;
            a[6] = 0;
            a[4] = 1;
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
s32 func_8012FAF0(u8 *a)
{
    s32 n = func_8013B738(a, g_Tomba_x_u8Array, 1);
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
    if (!(a[3] & 0x80)) {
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

s32 func_8013B738();
void func_8013B7DC(u8 *p);
static inline s32 Turn_FBF0(u8 *a)
{
    switch (a[7]) {
    case 0:
        f_ApplyAreaPlaneDirectionToActor(a);
        U_0cc7(a, 0x60) = g_GroundYaw;
        S(a, 0x62) = 0;
        S(a, 0x58) = 0;
        if (a[0xBE] == 0) {
            U_0cc7(a, 0x64) = U_0cc7(a, 0x60) + 0x7F8;
        } else {
            U_0cc7(a, 0x64) = U_0cc7(a, 0x60) + 8;
        }
        U_0cc7(a, 0x64) &= 0xFFF;
        a[7]++;
    case 1:
        if (f_StepAngleTowardTarget(a + 0x56, S(a, 0x64), 0x80) != 0) {
            U_0cc7(a, 0x56) = U_0cc7(a, 0x64);
            S(a, 0x64) = -1;
            a[0xBE] = 1 - a[0xBE];
            return 1;
        }
        break;
    }
    return 0;
}
void func_8012FBF0(u8 *a)
{
    s32 r;
    s32 k;

    f_ResolveActorAreaPlanePosition(a);
    switch (a[6]) {
    case 0:
        f_SetActorAnimationIfChanged(a, 1, 4);
        S(a, 0x62) = 0;
        S(a, 0x58) = 0;
        S(a, 0x40) = (rand() & 0x1F) + 0xF;
        a[6]++;
    case 1:
        if (a[1] != 0) {
            if (func_8013B738(a, g_Tomba_x_u8Array, 1) < 2) {
                S(a, 0x40) = 0;
            }
            if (--S(a, 0x40) < 0) {
                r = func_8012FAF0(a);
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
                    if (((s32 (*)())func_8013B7DC)(a) == a[0xBE]) {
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
            S(a, 0x40) = (rand() & 0x1F) + 0xF;
            a[6]--;
        }
        break;
    }
    U_0cc7(a, 0x42) += 0x1F;
    U_0cc7(a, 0x32) += rsin(S(a, 0x42)) >> 10;
}

static inline void ProbeE60(u8 *a)
{
    func_80041AC0(a);
    if (a[0x29] == 0) {
        a[0x5F] = f_ProbeActorTerrainAlongFacing(a, 0, 0xC0);
        if (a[0x5F] != 0) {
            a[0x29] = 4;
            if (a[0x5F] == 2) {
                return;
            }
            a[0x5F] = 0;
        }
        a[0x29] |= f_ResolveActorFacingTerrainContact(a, 0x30, 0x60) != 0;
        a[0x29] |= f_ResolveActorFacingTerrainContact(a, 0x30, -0xA0) != 0;
        a[0x29] |= func_800493E8(a, 0, -0x140) != 0 ? 2 : 0;
    }
}
static inline s32 TurnE60(u8 *a)
{
    switch (a[7]) {
    case 0:
        f_ApplyAreaPlaneDirectionToActor(a);
        H(a, 0x60) = g_GroundYaw_u16;
        H(a, 0x62) = 0;
        H(a, 0x58) = 0;
        if (a[0xBE] == 0) {
            H(a, 0x64) = H(a, 0x60) + 0x7F8;
        } else {
            H(a, 0x64) = H(a, 0x60) + 8;
        }
        H(a, 0x64) &= 0xFFF;
        a[7]++;
    case 1:
        if (f_StepAngleTowardTarget(a + 0x56, H(a, 0x64), 0x80) != 0) {
            H(a, 0x56) = H(a, 0x64);
            H(a, 0x64) = -1;
            a[0xBE] = 1 - a[0xBE];
            return 1;
        }
        break;
    }
    return 0;
}
void func_8012FE60(u8 *a)
{
    s32 sh;
    s16 ang;
    s32 n;
    s32 r;
    s32 k;

    switch (a[6]) {
    case 0:
        f_SetActorAnimationIfChanged(a, 0, 4);
        {
            u8 *g = g_Tomba;
            if (H(g, 0x17E) & 0x8200) {
                H(a, 0x44) = 0;
                a[5] = 0;
                return;
            }
            H(a, 0x66) = func_8013B844(a, g + 0x2C);
        }
        H(a, 0x44) = 0x400;
        a[6]++;
    case 1:
        ang = func_8013B844(a, g_Tomba_x_u8Array);
        n = (g_FrameCounter_u16 + (a[3] & 0xF) * 24) & 0x3F;
        if (((s32 (*)())func_8013B7DC)(a) == a[0xBE]) {
            f_StepAngleTowardTarget(a + 0x66, ang, 0x20);
            if (__builtin_abs(H(a, 0x66) - ang) < 0xC9) {
                H(a, 0x44) += 0x38;
                if (H(a, 0x44) > 0xC00) {
                    H(a, 0x44) = 0xC00;
                }
            } else {
                H(a, 0x44) -= 0x38;
                if (H(a, 0x44) < 0x400) {
                    H(a, 0x44) = 0x400;
                }
            }
            if (n == 0) {
                r = func_8013B738(a, g_Tomba_x_u8Array, 1);
                if (r >= 6) {
                    H(a, 0x44) = 0;
                    a[6] = 0;
                    a[5] = 0;
                    return;
                }
                if (r < 4) {
                    if (rand() & 3) {
                        a[6] = 2;
                        a[7] = 3;
                        return;
                    }
                }
            }
        } else {
            H(a, 0x44) -= 0xA0;
            if (H(a, 0x44) <= 0) {
                H(a, 0x44) = 0;
                a[7] = 0;
                a[6] = 3;
                return;
            }
        }
        func_8013B8F4(a, H(a, 0x66), H(a, 0x44) >> 8);
        ProbeE60(a);
        f_ApplyActorOrientationToRotation(a, 0);
        H(a, 0x58) = H(a, 0x62) = (s16)HU(a, 0x44) >> 4;
        if ((n == 0 && a[0x29] != 0) || a[0x5F] != 0) {
            H(a, 0x44) = 0;
            if (a[0x29] != 7) {
                a[6] = 0;
                a[5] = 2;
            } else {
                H(a, 0x62) = 0;
                H(a, 0x58) = 0;
                a[7] = 0;
                a[6] = 3;
            }
        }
        break;
    case 2:
        H(a, 0x44) -= 0x140;
        if (H(a, 0x44) <= 0) {
            H(a, 0x44) = 0;
            a[6] = 0;
            a[5] = a[7];
        }
        func_8013B8F4(a, H(a, 0x66), H(a, 0x44) >> 8);
        ProbeE60(a);
        f_ApplyActorOrientationToRotation(a, 0);
        H(a, 0x58) = H(a, 0x62) = (s16)HU(a, 0x44) >> 4;
        break;
    case 3:
        if (TurnE60(a)) {
            if (((s32 (*)())func_8013B7DC)(a) != a[0xBE]) {
                k = 0;
            } else {
                k = func_8012FAF0(a);
                if (((k & 0xFF) == 2 || (k & 0xFF) == 0xFF) && !(g_Tomba_appearanceFlags & 0x8200)) {
                    k = 1;
                }
            }
            a[6] = 0;
            a[5] = k;
        }
        break;
    }
    sh = 8;
    if ((HU(a, 0x66) >= 0xB00 && HU(a, 0x66) <= 0xD00) || (HU(a, 0x66) >= 0x100 && HU(a, 0x66) <= 0x500)) {
        sh = 0xA;
    }
    H(a, 0x42) += 0x1F;
    H(a, 0x32) += rsin(H(a, 0x42)) >> sh;
}

static inline void Probe468(u8 *a)
{
    func_80041AC0(a);
    if (a[0x29] == 0) {
        a[0x5F] = f_ProbeActorTerrainAlongFacing(a, 0, 0xC0);
        if (a[0x5F] != 0) {
            a[0x29] = 4;
            if (a[0x5F] == 2) {
                return;
            }
            a[0x5F] = 0;
        }
        a[0x29] |= f_ResolveActorFacingTerrainContact(a, 0x30, 0x60) != 0;
        a[0x29] |= f_ResolveActorFacingTerrainContact(a, 0x30, -0xA0) != 0;
        a[0x29] |= func_800493E8(a, 0, -0x140) != 0 ? 2 : 0;
    }
}
static inline s32 Turn468(u8 *a)
{
    switch (a[7]) {
    case 0:
        f_ApplyAreaPlaneDirectionToActor(a);
        H(a, 0x60) = g_GroundYaw_u16;
        H(a, 0x62) = 0;
        H(a, 0x58) = 0;
        if (a[0xBE] == 0) {
            H(a, 0x64) = H(a, 0x60) + 0x7F8;
        } else {
            H(a, 0x64) = H(a, 0x60) + 8;
        }
        H(a, 0x64) &= 0xFFF;
        a[7]++;
    case 1:
        if (f_StepAngleTowardTarget(a + 0x56, H(a, 0x64), 0x80) != 0) {
            H(a, 0x56) = H(a, 0x64);
            H(a, 0x64) = -1;
            a[0xBE] = 1 - a[0xBE];
            return 1;
        }
        break;
    }
    return 0;
}
void func_80130468(u8 *a)
{
    s32 t;
    s32 sh;
    s16 n;

    switch (a[6]) {
    case 0:
        Probe468(a);
        if (a[0x29] == 0) {
            H(a, 0x66) = (rand() & 7) << 9;
            if ((rand() & 3) != 0 && (H(a, 0x66) & 0x3FF) != 0) {
                if (rand() & 0x80) {
                    H(a, 0x66) += 0x200;
                } else {
                    H(a, 0x66) -= 0x200;
                }
            }
        } else {
            switch (a[0x29]) {
            case 2:
            case 3:
                H(a, 0x66) = 0x400;
                break;
            case 1:
            case 6:
            case 7:
                if (a[0xBE] != 0) {
                    H(a, 0x66) = 0;
                } else {
                    H(a, 0x66) = 0x800;
                }
                break;
            default:
                H(a, 0x66) = 0xC00;
                break;
            }
        }
        H(a, 0x40) = (rand() & 0x3F) + 0x14;
        H(a, 0x44) = 0x400;
        if (f_TestWrappedAngleSide((s16)(H(a, 0x66) + H(a, 0x60)), H(a, 0x56), 0) != 0) {
            a[7] = 0;
            a[6] = 3;
        } else {
            a[6]++;
        }
        break;
    case 1:
        H(a, 0x44) += 0x38;
        if (H(a, 0x44) > 0xC00) {
            H(a, 0x44) = 0xC00;
        }
        func_8013B8F4(a, H(a, 0x66), H(a, 0x44) >> 8);
        Probe468(a);
        f_ApplyActorOrientationToRotation(a, 0);
        H(a, 0x58) = H(a, 0x62) = (s16)HU(a, 0x44) >> 4;
        if (--H(a, 0x40) < 0 || (a[0x5F] != 0 && H(a, 0x66) != 0xC00)) {
            a[6]++;
        }
        break;
    case 2:
        func_8013B8F4(a, H(a, 0x66), H(a, 0x44) >> 8);
        Probe468(a);
        f_ApplyActorOrientationToRotation(a, 0);
        H(a, 0x58) = H(a, 0x62) = (s16)HU(a, 0x44) >> 4;
        H(a, 0x44) -= 0x38;
        if (H(a, 0x44) < 0) {
            if (a[0x5F] != 0) {
                a[6] = 0;
            } else {
                a[6] = 0;
                a[5] = 0;
            }
            H(a, 0x44) = 0;
        }
        break;
    case 3:
        if (Turn468(a)) {
            a[6] = 1;
        }
        break;
    }
    sh = 8;
    if ((HU(a, 0x66) >= 0xB00 && HU(a, 0x66) <= 0xD00) || (HU(a, 0x66) >= 0x100 && HU(a, 0x66) <= 0x500)) {
        sh = 0xA;
    }
    H(a, 0x42) += 0x1F;
    H(a, 0x32) += rsin(H(a, 0x42)) >> sh;
}

#define SH(o) (*(s16 *)(a + (o)))
void func_80130A2C(u8 *a) {
    u8 *p = *(u8 **)(a + 0x10);

    f_ResolveActorAreaPlanePosition(a);
    switch (a[6]) {
    case 0:
        f_SetActorAnimationIfChanged(a, 0, 4);
        if (g_Tomba_appearanceFlags & 0x8200) {
            SH(0x44) = 0;
            a[5] = 0;
            return;
        }
        p[6] = 0;
        p[5] = 1;
        a[6]++;
    case 1:
        if (p[4] == 1) {
            switch (p[5]) {
            case 0:
            case 3:
            case 4:
                if (a[0x47] != 0) {
                    f_SetActorAnimationIfChanged(a, 5, 4);
                }
                a[0x47] = 0;
                a[6] = 2;
                break;
            case 5:
                a[6] = 0;
                a[5] = 4;
                break;
            }
        }
        break;
    case 2:
        if (p[5] == 0) {
            a[6] = 0;
            a[5] = 1;
        }
        break;
    }
    SH(0x42) += 0x1F;
    SH(0x32) += rsin(SH(0x42)) >> 9;
}

extern s32 D_1F80023C;
s32 func_8013B844(u8 *a, u8 *b);
void func_8013B7DC(u8 *p);
void func_8013B8F4(u8 *a, s16 ang, s16 spd);
void func_80130BB4(u8 *a) {
    u8 *e = g_Tomba;
    u8 *o = *(u8 **)(a + 0x10);
    u8 *q;
    switch (a[6]) {
    case 0:
        a[0] = 2;
        H(a,0x66) = func_8013B844(a, o + 0x2C);
        a[0xBE] = ((s32 (*)())func_8013B7DC)(a);
        H(a,0x44) = 0x800;
        a[6]++;
    case 1:
        H(a,0x44) += 0x180;
        if (H(a,0x44) > 0x3000) {
            H(a,0x44) = 0x3000;
        }
        func_8013B8F4(a, H(a,0x66), H(a,0x44) >> 8);
        func_80041AC0(a);
        f_ApplyActorOrientationToRotation(a, 0);
        H(a,0x58) = H(a,0x62) = H(a,0x44) >> 5;
        if (f_TestActorCylinderOverlap(g_Tomba, a) != 0) {
            f_PlaySoundEffect(0x94, 0, 0);
            q = *(u8 **)(a + 0x10);
            if (q != 0) {
                q[6] = 0;
                q[5] = 0;
                q[4] = 3;
                *(u8 **)(a + 0x10) = 0;
            }
            {
                u16 x = g_TombaX_s8Array;
                u16 y = g_TombaY;
                u16 z = g_TombaZ_s8Array;
                H(a,0x2E) = x;
                H(a,0x32) = y;
                H(a,0x36) = z;
            }
            f_SpawnTransientEffectAtFixedPosition(0x706, a + 0x2C, -0x1E);
            if (!(*(u16 *)(e + 0x17E) & 0x200)) {
                if (e[0x6E] != 0) {
                    f_ClearBackItem();
                }
                e[6] = 2;
                g_ScriptedInteractionMode = 2;
                D_800BF81E = 0;
                D_1F80023C = *(s32 *)(e + 4);
                e[0x6F] = 0x6C;
                e[5] = 0x3A;
                e[6] = 0;
                f_QueueResourceMessage(0x43, 0x41);
            }
            a[5] = 0;
            a[4] = 4;
        }
        break;
    }
}

/* func_80131BB4, inlined */
static inline void Check_1BE8(void)
{
    u8 *s = g_Tomba;

    if (s[5] == 0x18 && s[0] == 6) {
        s[6] = 2;
    }
}
void func_80130D98(u8 *a)
{
    u8 *s = g_Tomba;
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
        if (*(u16 *)(s + 0x17E) & 0x200) {
            D_800BF81E = 0;
            g_ScriptedInteractionMode = 2;
        }
        a[6]++;
        break;
    case 1:
        if (--*(s16 *)(a + 0x40) < 0) {
            if (*(u16 *)(s + 0x17E) & 0x200) {
                if (*(s16 *)(s + 0x16E) != 0 && s[4] != 2) {
                    D_800BF81E = 0;
                    D_1F80023C = *(s32 *)(s + 4);
                    s[5] = 0x3A;
                    s[0x6F] = 0;
                    s[6] = 0;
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
/* func_80131B10, inlined */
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
/* func_80131BE8, inlined */
static inline void inl_80131BE8(u8 *a)
{
    switch (a[6]) {
    case 0:
        Check_1BE8();
        f_PlaySoundEffect(0x95, 0, 0);
        *(s16 *)(a + 0x84) = 0x20;
        *(s16 *)(a + 0x86) = 0x94;
        f_SetActorAnimationIfChanged(a, 3, 4);
        f_AddEvilPigRobePower(4);
        *(s16 *)(a + 0x72) = *(s16 *)(a + 0x32);
        a[6]++;
    case 1:
        *(s16 *)(a + 0x42) += rand() & 0x3F;
        *(s16 *)(a + 0x32) = *(s16 *)(a + 0x72) + (rsin(*(s16 *)(a + 0x42)) >> 7);
        break;
    }
}
/* func_80131CD4, inlined */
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
/* func_80131650, inlined */
static inline s32 inl_80131650(u8 *p)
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
void func_80130F1C(u8 *a)
{
    u8 c;
    u8 *q;

    switch (a[4]) {
    case 0:
        func_8012F9A8(a);
        break;
    case 1:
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
                    func_8012FBF0(a);
                    break;
                case 1:
                    func_8012FE60(a);
                    break;
                case 2:
                    func_80130468(a);
                    break;
                case 3:
                    func_80130A2C(a);
                    break;
                case 4:
                    func_80130BB4(a);
                    break;
                case 5:
                    switch (a[6]) {
                    case 0:
                        if (func_8013B738(a, g_Tomba_x_u8Array_3, 1) < 3) {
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
        switch (a[5]) {
        case 1:
            f_TestAndQueueActorForRender(a);
            inl_80131BE8(a);
            break;
        case 10:
            if ((s16)func_8013B668(a) != 0) {
                Check_1BE8();
                f_PlaySoundEffect(0x37, 0x20, 0);
                goto release;
            }
            a[6] = 0;
            a[5] = 0;
            break;
        case 2:
            func_80130D98(a);
            break;
        case 11:
            if (f_SpawnIceCandyPickup(a, *(s32 *)(a + 0xC0), 0) != 0) {
                Check_1BE8();
            release:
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
        case 0:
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
    case 4:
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

s32 func_80131650(u8 *p)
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

u8 func_80131680(u8 *a)
{
    s32 r;

    if (a[0x29] == 0) {
        r = f_ProbeActorTerrainAlongFacing(a, 0, 0xC0);
        a[0x5F] = r;
        if (r & 0xFF) {
            a[0x29] = 4;
            if (a[0x5F] == 2) {
                return a[0x29];
            }
            a[0x5F] = 0;
        }
        a[0x29] |= f_ResolveActorFacingTerrainContact(a, 0x30, 0x60) != 0;
        a[0x29] |= f_ResolveActorFacingTerrainContact(a, 0x30, -0xA0) != 0;
        a[0x29] |= func_800493E8(a, 0, -0x140) != 0 ? 2 : 0;
    }
    return a[0x29];
}

void func_80131750(u8 *a, s16 x, s16 y, s32 flag)
{
    s32 r;

    func_8013B8F4(a, x, y);
    if (flag & 1) {
        func_80041AC0(a);
        if (a[0x29] == 0) {
            r = f_ProbeActorTerrainAlongFacing(a, 0, 0xC0);
            a[0x5F] = r;
            if (r & 0xFF) {
                a[0x29] = 4;
                if (a[0x5F] == 2) {
                    goto end;
                }
                a[0x5F] = 0;
            }
            a[0x29] |= f_ResolveActorFacingTerrainContact(a, 0x30, 0x60) != 0;
            a[0x29] |= f_ResolveActorFacingTerrainContact(a, 0x30, -0xA0) != 0;
            a[0x29] |= func_800493E8(a, 0, -0x140) != 0 ? 2 : 0;
        }
    end:
        f_ApplyActorOrientationToRotation(a, 0);
        H(a, 0x58) = H(a, 0x62) = H(a, 0x44) >> 4;
    }
}

void func_80131870(u8 *p)
{
    if (p[0xBE] == 0) {
        *(s16 *)(p + 0x62) = *(s16 *)(p + 0x44) >> 4;
    } else {
        *(s16 *)(p + 0x62) = (0x1000 - (*(s16 *)(p + 0x44) >> 4)) & 0xFFF;
    }
    *(s16 *)(p + 0x58) = *(s16 *)(p + 0x62);
}

void func_801318BC(void *arg0, s32 arg1) {
    s32 var_s0;
    u16 temp_a0;
    u16 temp_v1;

    var_s0 = arg1;
    if ((var_s0 == 8) && ((temp_v1 = M2C_FIELD(arg0, u16 *, 0x66), (((u32) (temp_v1 - 0xB00) < 0x201U) != 0)) || ((u32) (temp_v1 - 0x100) < 0x401U))) {
        var_s0 = 0xA;
    }
    temp_a0 = M2C_FIELD(arg0, u16 *, 0x42) + 0x1F;
    M2C_FIELD(arg0, u16 *, 0x42) = temp_a0;
    M2C_FIELD(arg0, u16 *, 0x32) = (u16) (M2C_FIELD(arg0, u16 *, 0x32) + (rsin((s16) temp_a0) >> var_s0));
}

s32 func_80131944(u8 *a)
{
    s16 t;
    s32 b;

    switch (a[7]) {
    case 0:
        f_ApplyAreaPlaneDirectionToActor(a);
        t = g_GroundYaw;
        b = a[0xBE];
        M2C_FIELD(a, s16 *, 0x62) = 0;
        M2C_FIELD(a, s16 *, 0x58) = 0;
        M2C_FIELD(a, s16 *, 0x60) = t;
        if (b == 0) {
            M2C_FIELD(a, s16 *, 0x64) = t + 0x7F8;
        } else {
            M2C_FIELD(a, s16 *, 0x64) = *(volatile s16 *)(a + 0x60) + 8;
        }
        M2C_FIELD(a, s16 *, 0x64) &= 0xFFF;
        a[7]++;
    case 1:
        if (f_StepAngleTowardTarget(a + 0x56, M2C_FIELD(a, s16 *, 0x64), 0x80) != 0) {
            b = *(volatile s16 *)&(M2C_FIELD(a, s16 *, 0x64));
            M2C_FIELD(a, s16 *, 0x56) = b;
            M2C_FIELD(a, s16 *, 0x64) = -1;
            a[0xBE] = 1 - a[0xBE];
            return 1;
        }
        return 0;
    }
    return 0;
}

void func_80131A18(u8 *a) {
    switch (a[6]) {
    case 0:
        if (func_8013B738(a, g_Tomba_x_u8Array, 1) < 3) {
            f_SpawnTransientEffectAtFixedPosition(0x70C, a + 0x2C, -0x14);
            H(a, 0x40) = 0xE;
            a[6]++;
        }
        break;
    case 1:
        if (--H(a, 0x40) < 0) {
            f_SpawnTransientEffectAtFixedPosition(0x705, a + 0x2C, -0x14);
            H(a, 0x40) = 0x14;
            a[6]++;
        }
        break;
    case 2:
        if (--H(a, 0x40) < 0) {
            a[0] = 1;
            a[6] = 0;
            a[5] = 0;
        }
        break;
    }
}

void func_80131B10(u8 *a)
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

void func_80131BB4(void)
{
    u8 *s = g_Tomba;

    if (s[5] == 0x18 && s[0] == 6) {
        s[6] = 2;
    }
}

void func_80131BE8(u8 *a)
{
    switch (a[6]) {
    case 0:
        Check_1BE8();
        f_PlaySoundEffect(0x95, 0, 0);
        *(s16 *)(a + 0x84) = 0x20;
        *(s16 *)(a + 0x86) = 0x94;
        f_SetActorAnimationIfChanged(a, 3, 4);
        f_AddEvilPigRobePower(4);
        *(s16 *)(a + 0x72) = *(s16 *)(a + 0x32);
        a[6]++;
    case 1:
        *(s16 *)(a + 0x42) += rand() & 0x3F;
        *(s16 *)(a + 0x32) = *(s16 *)(a + 0x72) + (rsin(*(s16 *)(a + 0x42)) >> 7);
        break;
    }
}

void func_80131CD4(u8 *a)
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
        H(a, 0xB8) = 0x100;
        H(a, 0x40) = 0x10;
        H(a, 0x44) = 0xC00;
        H(a, 0xBA) = 0x100;
        H(a, 0xBC) = 0x100;
        g_CameraState_u8Array[0x64] = 1;
        H(g_CameraState_u8Array, 0x6E) = 0x100;
        H(g_CameraState_u8Array, 0x70) = 0x100;
        f_PlaySoundEffect(0x8F, 0, 0);
        break;
    case 1:
        if (H(a, 0x40) != 0) {
            UH(a, 0x40)--;
            UH(a, 0x32) -= 4;
        }
        UH(a, 0xB8) += 0x40;
        UH(a, 0xBA) += 0x40;
        UH(a, 0xBC) += 0x40;
        if (UH(a, 0xB8) >= 0x1000) {
            a[6]++;
            H(a, 0x40) = 0x28;
            g_SceneState_s32Array[0x13] = 0xFF;
            g_SceneState_s32Array[0x16] = (s32)a;
            break;
        }
        if (a[0xBE] == 0) {
            *(s32 *)(a + 0x2C) += H(a, 0x48) * H(a, 0x44);
            *(s32 *)(a + 0x34) += H(a, 0x4C) * H(a, 0x44);
        } else {
            *(s32 *)(a + 0x2C) -= H(a, 0x48) * H(a, 0x44);
            *(s32 *)(a + 0x34) -= H(a, 0x4C) * H(a, 0x44);
        }
        f_ResolveActorAreaPlanePosition(a);
        f_ApplyAreaPlaneDirectionToActor(a);
        UH(a, 0x56) = g_GroundYaw_u16;
        f_SetCameraFocusPosition(a + 0x2C);
        break;
    case 2:
        if (--H(a, 0x40) == 0) {
            a[6]++;
            f_StartEvent(0x1D);
            H(a, 0x40) = 0x1E;
        }
        break;
    case 3:
        if (--H(a, 0x40) == 0) {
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
void func_8013203C(u8 *a)
{
    s32 i, j;
    s32 n;

    switch (a[6]) {
    case 0:
        H(a, 0x40) = 0x3C;
        a[0x5E] = 0;
        a[6]++;
        f_StartActorSkeletalAnimationBlend(a, D_8014DAF8, 2, 4);
        H(a, 0x44) = 0x1800;
        break;
    case 1:
        if (--H(a, 0x40) == -1) {
            a[6]++;
        }
        break;
    case 2:
        if (!(rand() & 1)) {
            H(a, 0x40) = 0x10;
            a[6]++;
            break;
        }
        a[6] += 2;
        n = H(a, 0x64);
        if (n == 0) {
            H(a, 0x40) = 0x10;
            a[0xBE] = 1;
            H(a, 0x64) = 1;
        } else if (n == 2) {
            H(a, 0x40) = 8;
            a[0xBE] = 1;
            H(a, 0x64) = 1;
        } else {
            a[0xBE] = 0;
            if (rand() & 1) {
                H(a, 0x64) = 2;
                H(a, 0x40) = 8;
            } else {
                H(a, 0x64) = 0;
                H(a, 0x40) = 0x10;
            }
        }
        f_PlaySoundEffect(0x8F, 0, 0);
        break;
    case 3:
        if (--H(a, 0x40) == -1) {
            a[6] += 2;
        }
        break;
    case 4:
        if (--H(a, 0x40) == -1) {
            a[6]++;
            break;
        }
        if (a[0xBE] == 0) {
            W_d1fb(a, 0x2C) += H(a, 0x48) * H(a, 0x44);
            W_d1fb(a, 0x34) += H(a, 0x4C) * H(a, 0x44);
        } else {
            W_d1fb(a, 0x2C) -= H(a, 0x48) * H(a, 0x44);
            W_d1fb(a, 0x34) -= H(a, 0x4C) * H(a, 0x44);
        }
        f_ResolveActorAreaPlanePosition(a);
        f_ApplyAreaPlaneDirectionToActor(a);
        H(a, 0x56) = g_GroundYaw_u16;
        break;
    case 5:
        a[6]++;
        n = H(a, 0x64);
        if (n == 0 || n == 2) {
            f_StartActorSkeletalAnimationBlend(a, D_8014DAF8, 4, 4);
            a[0xBF] = 0;
        } else {
            f_StartActorSkeletalAnimationBlend(a, D_8014DAF8, 9, 4);
            a[0xBF] = 1;
        }
        break;
    case 6:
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
    case 7:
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
    case 8:
        if (a[0x79] != 1) {
            break;
        }
        a[6]++;
        if (rand() & 1) {
            H(a, 0x40) = 0x14;
        } else {
            H(a, 0x40) = 0x28;
        }
        break;
    case 9:
        if (--H(a, 0x40) != -1) {
            break;
        }
        a[6]++;
        if (a[0xBF] == 0) {
            f_StartActorSkeletalAnimationBlend(a, D_8014DAF8, 7, 4);
        } else {
            f_StartActorSkeletalAnimationBlend(a, D_8014DAF8, 0xC, 4);
        }
        break;
    case 10:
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
void f_RunTreasureHouseGuardGhostDamageSequence(u8 *a)
{
    u8 *g;

    switch (a[6]) {
    case 0:
        a[6]++;
        if (a[0xBF] == 0) {
            f_StartActorSkeletalAnimationBlend(a, D_8014DAF8, 8, 1);
        } else {
            f_StartActorSkeletalAnimationBlend(a, D_8014DAF8, 0xD, 1);
        }
        a[0x5E] = 0;
        f_PlaySoundEffect(0x93, 0, 0);
        if (g_Tomba_health != 0) {
            if (++GS_256c()[0x1AC] >= 3) {
                g_ScriptedInteractionMode = 2;
                D_800BF841 = 1;
                f_SetCameraMode(8);
                f_SetCameraFocusPosition(a + 0x2C);
            }
        }
        break;
    case 2:
        if (g_GameState.pad1[0x1AB] >= 3) {
            a[6]++;
            f_StartActorSkeletalAnimationBlend(a, D_8014DAF8, 3, 1);
        } else {
            a[4] = 1;
            a[5] = 1;
            a[6] = 0;
            a[0] = 1;
        }
        break;
    case 3:
        if (D_800E806E != 3) {
            break;
        }
    case 1:
        if (a[0x79] == 1) {
            a[6]++;
        }
        break;
    case 4:
        *(s16 *)(a + 0xB8) -= 0x100;
        *(s16 *)(a + 0xBA) += 0x20;
        *(s16 *)(a + 0xBC) -= 0x100;
        if (*(u16 *)(a + 0xB8) < 0x81) {
            a[4] = 3;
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
static inline void WakeGuard(u8 *a)
{
    if (f_TestAndQueueActorForRender(a) == 0) {
        if (g_TombaX >= 0x4D65) {
            return;
        }
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
    }
    f_AdvanceActorAnimationAndStoreCompletion(a);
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
        W_d1fb(a, 0x3C) = g_FileTable_s32Array[0x1D];
        f_StartActorSkeletalAnimation(a, D_8014DAF8, 0);
        a[0] = 1;
        H(a, 0x80) = 0x50;
        H(a, 0x82) = 0xA0;
        H(a, 0x84) = 0x64;
        H(a, 0x86) = 0xC8;
        a[0x5E] = 0;
        a[4]++;
        k = a[3];
        if (k == 2) {
            a[4] = 4;
        } else {
            if (k == 1) {
                u8 *g = g_SceneState_u8Array;
                W_d1fb(g, 0x4C) = 0xFF;
                P_7be1(g, 0x58) = a;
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
                H(a, 0x60) = x;
                H(a, 0x62) = y;
            }
            f_ApplyActorOrientationToRotation(a, 0);
        }
        H(a, 0x54) = 0;
        H(a, 0x58) = 0;
        H(a, 0x64) = 0;
        break;
    case 1:
        WakeGuard(a);
        switch (a[5]) {
        case 0:
            f_RunTreasureHouseGuardIntroSequence(a);
            break;
        case 1:
            if (g_ScriptedInteractionMode != 0) {
                return;
            }
            if (g_UsingItem != 0) {
                return;
            }
            func_8013203C(a);
            break;
        }
        if (a[1] != 0) {
            f_UpdateActorScaledOffsetModelTransforms(a);
        }
        break;
    case 2:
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
    case 4:
        switch (a[5]) {
        case 0:
            H(a, 0x56) = 0x400;
            H(a, 0x58) = 0x180;
            a[5]++;
            f_StartActorSkeletalAnimation(a, D_8014DAF8, 2);
            H(a, 0x40) = 0x1E;
            break;
        case 1:
            if (--H(a, 0x40) == -1) {
                H(a, 0x40) = 0x28;
                a[5]++;
            }
            break;
        case 2:
            if (--H(a, 0x40) == -1) {
                a[5]++;
                break;
            }
            H(a, 0x32) += 0xA;
            H(a, 0x36) -= 0xA;
            break;
        case 3:
            {
            u8 *cam;
            H(a, 0x40) = 0x3C;
            a[5]++;
            cam = g_CameraState_u8Array;
            cam[0x64] = 2;
            H(cam, 0x6E) = -0x100;
            H(cam, 0x6C) = D_801003F8 * 3;
            H(cam, 0x70) = 0x400;
            f_SetCameraFocusPosition(a + 0x2C);
            }
            break;
        case 4:
            if (--H(a, 0x40) == -1) {
                a[5]++;
                D_800BFA22 = 0x2A;
            }
            break;
        case 5:
            if (D_800BFA5A != 0) {
                a[5]++;
            }
            break;
        case 6:
            if (D_800BFA22 >= 0x2B) {
            u8 *cam;
            a[5]++;
            cam = g_CameraState_u8Array;
            cam[0x64] = 2;
            H(cam, 0x6E) = -0x200;
            H(cam, 0x6C) = D_801003F8 * 4;
            H(cam, 0x70) = 0x400;
            f_SetCameraFocusPosition(a + 0x2C);
            H(a, 0x40) = 0x10;
            v.x = H(a, 0x2E);
            v.y = H(a, 0x32) + 0x64;
            v.z = H(a, 0x36);
            f_SpawnEffectTemplateInstances(W_d1fb(P_7be1(a, 0xC0), 0x40), &v, 0x800, 0x28);
            f_PlaySoundEffect(0xC, 0, 0);
            f_PlaySoundEffect(0x85, -3, 0x32);
            H(a, 0x40) = 0;
            f_PlaySoundEffect(0x32, -0xE, 0x32);
            break;
            }
            H(a, 0x32) += 0xA;
            H(a, 0x36) -= 0xA;
            break;
        case 7:
            if (HU(a, 0xB8) >= 0x100) {
                HU(a, 0xB8) -= 0x100;
                HU(a, 0xBC) -= 0x100;
            } else {
                a[4] = 3;
            }
            H(a, 0x40)++;
            if ((H(a, 0x40) & 3) == 0) {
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
u8 *f_SpawnTreasureHouseGuardQuestActor(s32 a, s32 b)
{
    u8 *p = f_AllocateActor(0, 3, 2, 0x44);

    if (p != NULL) {
        *(void **)(p + 0x1C) = f_UpdateTreasureHouseGuardActor;
        p[3] = b;
        if (b == 0) {
            *(s16 *)(p + 0x2E) = 0x444A;
            *(s16 *)(p + 0x32) = -0x782;
            *(s16 *)(p + 0x36) = 0x22CA;
        } else if (b == 1) {
            *(s16 *)(p + 0x2E) = 0x46B5;
            *(s16 *)(p + 0x32) = -0x7C2;
            *(s16 *)(p + 0x36) = 0x2535;
        }
    }
    return p;
}

extern u8 D_80142090[];
extern u8 D_8014E0F8[];
void func_80134B60(u8 *a);
void func_80132D84(u8 *a)
{
    u8 *t = g_FileTable_u8Array;
    u8 *m;
    s32 rs_l1;

    if (f_InitializeMultiPartActorModel(a, 0x12, *(s32 *)(t + 0x68), D_80142090)) {
        return;
    }
    m = D_8014E0F8;
    rs_l1 = *(s32 *)(t + 0x6C);
    *(u8 **)(a + 0x7C) = m;
    *(s32 *)(a + 0x3C) = rs_l1;
    f_SetActorAnimation(a, 0xE, 0);
    {
        u8 k = **(u8 **)(m + 0x28);
        a[0] = 1;
    *(s16 *)(a + 0x80) = 0xA0;
    *(s16 *)(a + 0x82) = 0x140;
    *(s16 *)(a + 0x84) = 0x60;
    *(s16 *)(a + 0x86) = 0xE0;
        a[0x47] = k;
    }
    if (!(a[3] & 0x80)) {
        f_PlaceActorOnTerrainSurface(a, 0x80, 0, 0);
        *(s16 *)(a + 0x72) = g_GroundHeight - 0x2A0;
    } else {
        func_80041AC0(a);
        *(s16 *)(a + 0x62) = 0;
        *(s16 *)(a + 0x72) = *(u16 *)(a + 0x32);
    }
    *(s16 *)(a + 0x54) = 0;
    *(s16 *)(a + 0x74) = *(u16 *)(a + 0x2E);
    *(s16 *)(a + 0x76) = *(u16 *)(a + 0x36);
    f_ApplyActorOrientationToRotation(a, 1);
    *(s16 *)(a + 0x64) = -1;
    *(s16 *)(a + 0x66) = 0;
    func_80134B60(a);
    a[0x5F] = 0;
    a[0x29] = 0;
    a[0x2B] = 0;
    do {
        a[0x1B] &= 0xBF;
    } while (0);
    *(s16 *)(a + 0x6A) = 0;
    a[5] = 0;
    a[4] = 1;
}

extern s16 g_Tomba_yInt;
extern u16 g_TombaY_u16;
s32 func_80132ED0(u8 *a) {
    s32 r;
    s32 d;
    s16 dx, dz, dy;

    r = 0;
    if (g_Tomba_appearanceFlags & 0x8200) {
        return -1;
    }
    dx = g_TombaX_s8Array - *(u16 *)(a + 0x2E);
    dz = g_TombaZ_s8Array - *(u16 *)(a + 0x36);
    dy = g_TombaY_u16 - *(u16 *)(a + 0x32);
    d = SquareRoot0(dx * dx + dz * dz);
    if (d < *(s16 *)(a + 0x80)) {
        if (!((*(s16 *)(a + 0x80) >> 1) < d)) {
            *(s16 *)(a + 0x6A) = 0;
            if (dy < 0) {
                r = -1;
            } else if (dy < 0x12C) {
                r = 2;
            } else if (dy < 0x3E8) {
                r = 1;
            }
        } else {
            (*(u16 *)(a + 0x6A))++;
            if (*(s16 *)(a + 0x6A) >= 0xD) {
                if (dy >= 0) {
                    r = 1;
                }
                *(s16 *)(a + 0x6A) = 0;
            }
        }
    } else {
        *(s16 *)(a + 0x6A) = 0;
    }
    if (r != 0) {
        func_80048894(a);
        if (g_GroundHeight_s16 < g_Tomba_yInt) {
            r = 0;
        }
    }
    return r;
}

typedef struct { u8 c[4]; } T4;
extern T4 D_8010A134;
void func_8013304C(u8 *a) {
    s16 d;
    s16 w;
    s32 k;

    switch (a[6]) {
    case 0:
        a[0] = 3;
        H(a, 0x62) = 0;
        H(a, 0x58) = 0;
        f_SetActorAnimationIfChanged(a, 0xB, 4);
        a[6]++;
    case 1:
        d = (H(a, 0x72) - H(a, 0x32)) >> 3;
        if (d >= -0xF) {
            f_SetActorAnimationIfChanged(a, 0xC, 4);
            d = -0x10;
        } else if (d < -0x30) {
            d = -0x30;
        }
        UH(a, 0x32) += d;
        func_80048894(a);
        w = g_GroundHeight - UH(a, 0x32);
        if (w > 0x280) {
            w = 0x280;
        } else if (w < 0x80) {
            w = 0x80;
        }
        if (w != 0x280 || H(a, 0x66) != w) {
            H(a, 0x66) = w;
            H(*(u8 **)(a + 0x104), 0x3A) = (w * 819) >> 7;
        }
        if (H(a, 0x32) < H(a, 0x72)) {
            UH(a, 0x32) = UH(a, 0x72);
            a[6]++;
        }
        break;
    case 2:
        if (a[0x79] == 1) {
            a[0] = a[0x79];
            a[6] = 0;
            if (!(g_Tomba_appearanceFlags & 0x8200)) {
                k = a[0xBE];
                if (k != ((s32 (*)())func_8013B7DC)(a)) {
                    a[5] = 6;
                    break;
                }
            }
            {
                T4 tb = D_8010A134;
                a[5] = tb.c[rand() & 3];
            }
        }
        break;
    }
}

void func_80133274(u8 *a) {
    s16 w;
    if (func_80132ED0(a) > 0) {
        a[6] = 0;
        a[5] = 4;
        return;
    }
    if (!(g_Tomba_appearanceFlags & 0x8200) && a[0xBE] != ((s32(*)())func_8013B7DC)(a)) {
        a[6] = 0;
        a[5] = 6;
        return;
    }
    if (!(a[3] & 0x80) && a[1] == 0 && func_8013B738(a, g_Tomba_x_u8Array, 0) >= 8) {
        f_SetActorAnimation(a, 0xE, 0);
        (*(s16 *)((u8 *)(a) + (0x2E))) = (*(s16 *)((u8 *)(a) + (0x74)));
        (*(s16 *)((u8 *)(a) + (0x36))) = (*(s16 *)((u8 *)(a) + (0x76)));
        f_PlaceActorOnTerrainSurface(a, 0x80, a[0xBE], 0);
        (*(s16 *)((u8 *)(a) + (0x66))) = 0;
        func_80048894(a);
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
    case 1:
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
    case 2:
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
        func_80048894(a);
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
void func_80133644(u8 *a) {
    s16 w;

    switch (a[6]) {
    case 0:
        func_80132ED0(a);
        H(a, 0x4A) = 0x1600;
        do {
            H(a, 0x50) = 0x580;
        } while (0);
        f_SetActorAnimation(a, 8, 0);
        a[6]++;
    case 1:
        if (a[0x79] == 1) {
            f_SetActorAnimation(a, 9, 4);
            a[6]++;
        }
    case 2:
        UH(a, 0x4A) += UH(a, 0x50);
        if (H(a, 0x4A) >= 0x4800) {
            H(a, 0x4A) = 0x4800;
        }
        *(s32 *)(a + 0x30) += H(a, 0x4A) << 8;
        func_80048894(a);
        w = g_GroundHeight - UH(a, 0x32);
        if (w > 0x280) {
            w = 0x280;
        } else if (w < 0x80) {
            w = 0x80;
        }
        if (w != 0x280 || H(a, 0x66) != w) {
            H(a, 0x66) = w;
            H(*(u8 **)(a + 0x104), 0x3A) = (w * 819) >> 7;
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
            if (g_Tomba_u8 != 1) {
                f_SetActorAnimationIfChanged(a, 0xD, 4);
                H(a, 0x40) = (rand() & 0x1F) + 0x32;
            } else {
                f_SetActorAnimationIfChanged(a, 0xE, 4);
                H(a, 0x40) = (rand() & 0x1F) + 0x1E;
            }
            a[5] = 1;
            a[6] = 2;
        }
        break;
    }
}

typedef struct {
    s16 xl, x, yl, y, zl, z;
} V38A8;
static inline s32 Wall38A8(u8 *a, s16 dir, s16 d)
{
    if (dir == 0) {
        return 0;
    }
    if (dir < 0) {
        d = -d;
    }
    a[0x5F] = f_ResolveActorRadialTerrainContact(a, d, 0, H(a, 0x60));
    if (a[0x5F] == 0) {
        a[0x5F] |= f_ResolveActorRadialTerrainContact(a, d, 0xFA, H(a, 0x60)) << 1;
        if (a[0x5F] == 0) {
            a[0x5F] |= f_ResolveActorRadialTerrainContact(a, d, 0x1F4, H(a, 0x60)) << 2;
        }
    }
    return a[0x5F];
}
static inline void Anim38A8(u8 *a)
{
    s16 t = H(a, 0x4E);

    if (a[0xBE] != 0) {
        t = -t;
    }
    if (t > 0) {
        f_SetActorAnimation(a, 2, 4);
    } else {
        f_SetActorAnimation(a, 3, 4);
    }
    if (a[1] != 0) {
        f_PlaySoundEffect(0x8F, 0, 0);
    }
}
static inline void Move38A8(u8 *a)
{
    func_80041A1C(a, 1);
    func_80041AC0(a);
    f_ApplyActorOrientationToRotation(a, 0);
    if (a[0xBE] == 0) {
        H(a, 0x62) = (s16)UH(a, 0x44) >> 4;
    } else {
        H(a, 0x62) = (0x1000 - ((s16)UH(a, 0x44) >> 4)) & 0xFFF;
    }
    H(a, 0x58) = H(a, 0x62);
    if (!(a[3] & 0x80)) {
        u16 t;
        s16 d;
        func_80048894(a);
        t = g_GroundHeight - 0x2A0;
        d = t - UH(a, 0x72);
        if (d > 0) {
            if (d <= 0x80) {
                H(a, 0x72) = t;
            }
        } else {
            H(a, 0x72) = t;
        }
    }
}
void func_801338A8(u8 *a)
{
    V38A8 v;
    s32 f;

    if (func_80132ED0(a) > 0) {
        H(a, 0x62) = 0;
        H(a, 0x58) = 0;
        a[6] = 0;
        a[5] = 4;
        return;
    }
    switch (a[6]) {
    case 0:
        func_80041AC0(a);
        v.x = H(a, 0x74);
        v.y = H(a, 0x72);
        v.z = H(a, 0x76);
        f = 0;
        if (!(a[3] & 0x80)) {
            if (a[3] == 0) {
                f = H(a, 0x2E) >= 0x3520;
            } else if (H(a, 0x2E) >= 0x23F0) {
                f = 1;
            }
        }
        if (f == 0) {
            f = func_8013B738(a, &v, 0);
        }
        if (f > 0) {
            s32 t;
            if (!(a[3] & 0x40)) {
                if (H(a, 0x74) < H(a, 0x2E)) {
                    H(a, 0x4E) = -0x40;
                } else {
                    H(a, 0x4E) = 0x40;
                }
                t = H(a, 0x48);
            } else {
                if (H(a, 0x76) < H(a, 0x36)) {
                    H(a, 0x4E) = -0x40;
                } else {
                    H(a, 0x4E) = 0x40;
                }
                t = H(a, 0x4C);
            }
            if (t < 0) {
                H(a, 0x4E) = -H(a, 0x4E);
            }
            H(a, 0x40) = f * 8 + 0x28;
            H(a, 0x42) = 3;
        } else {
            if (rand() & 1) {
                H(a, 0x4E) = 0x40;
            } else {
                H(a, 0x4E) = -0x40;
            }
            H(a, 0x40) = (rand() & 0x1F) + 0x1E;
            H(a, 0x42) = 0;
        }
        H(a, 0x44) = H(a, 0x4E);
        if (Wall38A8(a, H(a, 0x44), H(a, 0x80))) {
            H(a, 0x4E) = -H(a, 0x4E);
            H(a, 0x44) = -H(a, 0x44);
        }
        Anim38A8(a);
        a[6]++;
        break;
    case 1:
        H(a, 0x44) += H(a, 0x4E);
        if (__builtin_abs(H(a, 0x44)) > 0xC00) {
            if (H(a, 0x4E) > 0) {
                H(a, 0x44) = 0xC00;
            } else {
                H(a, 0x44) = -0xC00;
            }
        }
        Move38A8(a);
        if (Wall38A8(a, H(a, 0x44), H(a, 0x80) << 1)) {
            H(a, 0x40) = 0;
            H(a, 0x44) = (s16)UH(a, 0x44) >> 1;
        }
        if (H(a, 0x42) != 3) {
            v.x = H(a, 0x74);
            v.y = H(a, 0x72);
            v.z = H(a, 0x76);
            f = func_8013B738(a, &v, 0);
            if (!(a[3] & 0x80)) {
                s32 c;
                if (a[3] == 0) {
                    c = H(a, 0x2E) < 0x3520;
                } else {
                    c = H(a, 0x2E) < 0x23F0;
                }
                if (!c) {
                    f = 2;
                }
            }
            if (f >= 2) {
                H(a, 0x40) = 0;
                H(a, 0x42) = 3;
            }
        }
        if (--H(a, 0x40) < 0) {
            H(a, 0x4E) = -(H(a, 0x4E) << 1);
            a[6]++;
        }
        break;
    case 2:
        H(a, 0x44) += H(a, 0x4E);
        if (H(a, 0x4E) > 0) {
            if (H(a, 0x44) >= 0) {
                H(a, 0x44) = 0;
            }
        } else {
            if (H(a, 0x44) <= 0) {
                H(a, 0x44) = 0;
            }
        }
        if (Wall38A8(a, H(a, 0x44), H(a, 0x80))) {
            H(a, 0x44) = 0;
        }
        Move38A8(a);
        if (H(a, 0x44) == 0) {
            if (!(g_Tomba_appearanceFlags & 0x8200) && a[0xBE] != ((s32 (*)())func_8013B7DC)(a)) {
                a[6] = 0;
                a[5] = 6;
            } else if ((rand() & 3) == 0 || ++H(a, 0x42) >= 3) {
                a[6] = 0;
                a[5] = 3;
            } else {
                Anim38A8(a);
                H(a, 0x4E) = (s16)UH(a, 0x4E) >> 1;
                H(a, 0x44) = H(a, 0x4E);
                H(a, 0x40) = (rand() & 0x1F) + 0x1E;
                a[6] = 1;
            }
        }
        break;
    }
    if (a[0xBE] == 0) {
        H(a, 0x32) = H(a, 0x72) - ((s16)UH(a, 0x44) >> 5);
    } else {
        H(a, 0x32) = H(a, 0x72) + ((s16)UH(a, 0x44) >> 5);
    }
}

void func_801340FC(u8 *a) {
    switch (a[6]) {
    case 0:
        do {
            a[0x1B] &= 0xBF;
        } while (0);
        f_SetActorAnimationIfChanged(a, 0xF, 4);
        if (f_TestWrappedAngleSide(a[0x2B] << 4, SH(0x56), 0) != 0) {
            SH(0x48) = -rcos(SH(0x56)) >> 4;
            SH(0x4C) = rsin(SH(0x56)) >> 4;
        } else {
            SH(0x48) = rcos(SH(0x56)) >> 4;
            SH(0x4C) = -rsin(SH(0x56)) >> 4;
        }
        SH(0x4A) = -0x200;
        SH(0x44) = 0x1000;
        SH(0x40) = 0x5A;
        a[6]++;
        break;
    case 1:
        SH(0x58) += 0x200;
        func_80041A1C(a, 0);
        func_80041AC0(a);
        SH(0x4A) += 0x30;
        if (SH(0x4A) > 0x1000) {
            SH(0x4A) = 0x1000;
        }
        if (f_ClassifyActorDirectionalTerrainAlongFacing(a, 0x80, 0) != 0 || --SH(0x40) <= 0) {
            if (a[1] != 0) {
                f_PlaySoundEffect(0x1B, 0, 0);
            }
            a[4] = 3;
        }
        break;
    }
}

void func_8013428C(u8 *a) {
    s16 w;

    switch (a[6]) {
    case 0:
        if (H(a, 0x64) != -1) {
            H(a, 0x64) = -1;
            a[0xBE] = 1 - a[0xBE];
            f_ApplyActorOrientationToRotation(a, 0);
        }
        H(a, 0x62) = 0;
        H(a, 0x58) = 0;
        f_PlaySoundEffect(0x90, 0, 0);
        if (!(a[0x1B] & 0x40)) {
            f_SpawnLinkedActorSpriteRingEffect(a, *(s32 *)(a + 0xDC), -0xC8, 0);
            a[0x1B] |= 0x40;
        }
        H(a, 0x4A) = 0x400;
        H(a, 0x50) = 0x380;
        f_SetActorAnimationIfChanged(a, 4, 2);
        a[6]++;
    case 1:
        if (a[0x79] == 1) {
            f_SetActorAnimationIfChanged(a, 5, 2);
            a[6]++;
        }
    case 2:
        UH(a, 0x4A) += UH(a, 0x50);
        if (H(a, 0x4A) >= 0x4000) {
            H(a, 0x4A) = 0x4000;
        }
        *(s32 *)(a + 0x30) += H(a, 0x4A) << 8;
        func_80048894(a);
        w = g_GroundHeight - UH(a, 0x32);
        if (w > 0x280) {
            w = 0x280;
        } else if (w < 0x80) {
            w = 0x80;
        }
        if (w != 0x280 || H(a, 0x66) != w) {
            H(a, 0x66) = w;
            H(*(u8 **)(a + 0x104), 0x3A) = (w * 819) >> 7;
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
            H(a, 0x40) = 0x5A;
        }
        break;
    case 3:
        if (--H(a, 0x40) < 0) {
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

void func_8013D6BC(s32 arg0);
static inline void Wobble4564(u8 *a)
{
    s32 t = H(a, 0x44);
    s32 n = (__builtin_abs(t) >> 7) + 8;

    if (t >= 0) {
        n = -n;
    }
    func_8013D6BC(n);
}
void func_80134564(u8 *a)
{
    s32 n;
    s32 k;

    switch (a[4]) {
    case 0:
        func_80132D84(a);
        break;
    case 1:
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
            if (a[0x2B] != 0) {
                if (g_FrameCounter_u16 & 1) {
                    H(a, 0x56) += 0x80;
                } else {
                    H(a, 0x56) -= 0x80;
                }
                if (--a[0x2B] == 0) {
                    if (a[5] != 6) {
                        f_ApplyActorOrientationToRotation(a, 0);
                    }
                }
            } else {
                switch (a[5]) {
                case 0:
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
                            u8 *g = g_Tomba;
                            if (H(g, 0x17E) & 0x8200) {
                                break;
                            }
                            if (func_8013B738(a, g + 0x2C, 0) < 4) {
                                a[6] = 0;
                                a[5] = 1;
                            }
                        }
                        break;
                    }
                    break;
                case 1:
                    n = func_8013B738(a, g_Tomba_x_u8Array, 0);
                    switch (a[6]) {
                    case 0:
                        f_SetActorAnimationIfChanged(a, 0xD, 4);
                        H(a, 0x40) = (n & 0xFF) << 4;
                        a[6]++;
                        break;
                    case 2:
                        n = 8;
                    case 1:
                        if (H(a, 0x40) == 0 || --H(a, 0x40) == 0 || n < 3) {
                            a[6] = 0;
                            a[5] = 2;
                        }
                        break;
                    }
                    break;
                case 2:
                    func_8013304C(a);
                    break;
                case 3:
                    func_80133274(a);
                    break;
                case 4:
                    func_80133644(a);
                    break;
                case 5:
                    func_801338A8(a);
                    break;
                case 6:
                    n = a[6];
                    switch (n) {
                    case 0:
                        func_80041AC0(a);
                        H(a, 0x62) = 0;
                        H(a, 0x58) = 0;
                        if (a[0xBE] == 0) {
                            H(a, 0x64) = H(a, 0x60) + 0x7F8;
                        } else {
                            H(a, 0x64) = H(a, 0x60) + 8;
                        }
                        H(a, 0x64) &= 0xFFF;
                        f_SetActorAnimationIfChanged(a, 2, 4);
                        a[6]++;
                        break;
                    case 1:
                        H(a, 0x56) = f_StepWrappedAngleToward(H(a, 0x64), H(a, 0x56), 0xC0);
                        if (H(a, 0x64) == H(a, 0x56)) {
                            H(a, 0x64) = -1;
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
        switch (a[5]) {
        case 1:
            switch (a[6]) {
            case 0:
                f_PlaySoundEffect(0x95, 0, 0);
                do {
                    a[0x1B] &= 0xBF;
                } while (0);
                H(a, 0x84) = 0;
                H(a, 0x86) = 0x80;
                f_SetActorAnimationIfChanged(a, 9, 6);
                f_AddEvilPigRobePower(8);
                a[6]++;
            case 1:
                {
                    u8 *q = P_7be1(a, 0x104);
                    UH(q, 0x3A) -= 0x1C0;
                    if (UH(q, 0x3A) >= 0x334) {
                        break;
                    }
                }
                {
                    H(P_7be1(a, 0x104), 0x3A) = 0x333;
                    f_SetActorAnimationIfChanged(a, 7, 6);
                    a[6]++;
                }
                break;
            }
            break;
        case 11:
            if (f_SpawnIceCandyPickup(a, P_7be1(a, 0xC0), 0) != 0) {
                a[4] = 3;
                return;
            }
        case 2:
        case 3:
        case 10:
            func_801340FC(a);
            break;
        case 0:
        case 4:
        case 5:
        case 6:
        case 7:
        case 8:
            func_8013428C(a);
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

void func_80134B60(u8 *a)
{
    s16 d;

    func_80048894(a);
    d = *(u16 *)0x1F8001A4 - *(u16 *)(a + 0x32);
    if (d > 0x280) {
        d = 0x280;
    } else if (d < 0x80) {
        d = 0x80;
    }
    if (d != 0x280 || *(s16 *)(a + 0x66) != d) {
        *(s16 *)(a + 0x66) = d;
        *(s16 *)(*(u8 **)(a + 0x104) + 0x3A) = (d * 819) >> 7;
    }
}

typedef struct { u16 *p; s32 pad; } T4C0C;
extern T4C0C D_80148E70_T4C0CArray[];
extern u8 *f_SpawnTransientEffect();
void func_80134C0C(u8 *a)
{
    u16 *p;
    u8 *c;
    s32 v;
    T4C0C *q;

    *(s32 *)(a + 0x3C) = g_FileTableEntry10;
    f_StartActorTimedFrameSequence(a, D_8014CEF0, 3);
    *(s16 *)(a + 0x5C) = 0;
    a[0x47] = 0;
    *(s16 *)(a + 0x5A) = 0;
    a[8] = 0xEC;
    if (!(a[3] & 0x80)) {
        a[0x47] = 0;
    } else if (a[3] & 0x40) {
        a[0x47] = 2;
    } else {
        a[0x47] = 1;
    }
    a[0] = 1;
    *(s16 *)(a + 0x80) = 0x3C;
    a[3] &= 0x3F;
    q = &D_80148E70_T4C0CArray[a[3]];
    *(s16 *)(a + 0x82) = 0x78;
    *(s16 *)(a + 0x84) = 0x3C;
    *(s16 *)(a + 0x86) = 0x78;
    p = q->p;
    *(u16 *)(a + 0x2E) = p[0];
    *(u16 *)(a + 0x32) = p[1];
    *(u16 *)(a + 0x36) = p[2];
    func_80041AC0(a);
    *(s16 *)(a + 0x7E) = 0x1000;
    *(s16 *)(a + 0x7C) = 0x1000;
    *(s16 *)(a + 0x7A) = 0x1000;
    *(s16 *)(a + 0x62) = 0;
    *(s16 *)(a + 0x64) = 0;
    a[0x46] = 0;
    *(s32 *)(a + 0x10) = 0;
    a[0xD] = 1;
    a[0xB] = 0xFF;
    c = f_SpawnTransientEffect(0x703, 0);
    if (c != 0) {
        *(u8 **)(c + 0x10) = a;
        *(u8 **)(a + 0x10) = c;
    }
    a[0x29] = 0;
    a[4]++;
}

typedef struct {
    s16 *pts;
    u8 n;
} Ent_4d54;
extern Ent_4d54 D_80148E70[];
s32 func_8013B844();
void func_8013B8F4(u8 *a, s16 ang, s16 spd);
s32 func_8013B9C0();
void func_80134D54(u8 *a) {
    s16 pos[6];
    Ent_4d54 *e;
    s16 *pt;

    switch (a[5]) {
    case 0:
        H(a, 0x68) = 0x600;
        H(a, 0x6A) = (rand() & 0x3FF) + 0x1000;
        H(a, 0x4E) = (rand() & 0x1F) + 0x20;
        a[5]++;
    case 1:
        H(a, 0x68) += H(a, 0x4E);
        if (H(a, 0x68) >= H(a, 0x6A)) {
            H(a, 0x68) = H(a, 0x6A);
            a[5]++;
        }
        break;
    case 2:
        H(a, 0x68) -= H(a, 0x4E);
        if (H(a, 0x68) <= 0x600) {
            H(a, 0x68) = 0x600;
            H(a, 0x40) = (rand() & 0xF) + 8;
            a[5]++;
        }
        break;
    case 3:
        if (--H(a, 0x40) == 0) {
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
        H(a, 0x64) = func_8013B844(a, pos);
    }
    H(a, 0x66) = (__builtin_abs(H(a, 0x64) - H(a, 0x62)) >> 5) + 0x20;
    f_StepAngleTowardTarget(a + 0x62, H(a, 0x64), H(a, 0x66));
    func_8013B8F4(a, H(a, 0x62), H(a, 0x68) >> 8);
    func_80041AC0(a);
    if ((s16)func_8013B9C0(a, pos) <= 0x40) {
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
    H(a, 0x32) += rsin(g_FrameCounter_u16 << 4) >> 10;
}

void func_8013500C(u8 *a) {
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
        H(a, 0x7E) = 0x1000;
        H(a, 0x7C) = 0x1000;
        H(a, 0x7A) = 0x1000;
        H(a, 0x40) = 0xC;
        H(a, 0x5A) = 0;
        H(a, 0x4A) = 0;
        H(a, 0x50) = 0x380;
        f_StartActorTimedFrameSequence(a, D_8014CEF0, 2);
        a[6]++;
        break;
    case 1:
        if (--H(a, 0x40) == 0) {
            a[6]++;
        }
        break;
    case 2:
        UH(a, 0x4A) += UH(a, 0x50);
        if (H(a, 0x4A) >= 0x4000) {
            H(a, 0x4A) = 0x4000;
        }
        *(s32 *)(a + 0x30) += H(a, 0x4A) << 8;
        f_ResolveActorAreaPlanePosition(a);
        if (a[0x29] == 0) {
            a[0x29] = f_ProbeActorTerrainAlongFacing(a, 0, 0x50) << 1;
        }
        f_ApplyAreaPlaneDirectionToActor(a);
        UH(a, 0x60) = g_GroundYaw_u16;
        if (a[0x29] != 0) {
            a[6]++;
        }
        break;
    case 3:
        UH(a, 0x7A) -= 0x180;
        if (H(a, 0x7A) < 0x200) {
            H(a, 0x7A) = 0x200;
            a[4] = 3;
        }
        UH(a, 0x7C) = UH(a, 0x7E) = UH(a, 0x7A);
        t = (H(a, 0x7A) * 40) / 4096;
        H(a, 0x84) = t;
        H(a, 0x80) = t;
        H(a, 0x86) = t * 2;
        H(a, 0x82) = t * 2;
        UH(a, 0x32) += 8;
        d = UH(a, 0x86) - UH(a, 0x84);
        f_ResolveActorAreaPlanePosition(a);
        if (a[0x29] == 0) {
            a[0x29] = f_ProbeActorTerrainAlongFacing(a, 0, d) << 1;
        }
        f_ApplyAreaPlaneDirectionToActor(a);
        UH(a, 0x60) = g_GroundYaw_u16;
        if (a[0x29] == 4) {
            UH(a, 0x32) -= 8;
        }
        break;
    }
}

void func_8013529C(u8 *a)
{
    s32 st = a[4];
    u8 *p;

    switch (st) {
    case 0:
        func_80134C0C(a);
        break;
    case 1:
        switch (a[0x47]) {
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
        if (f_TestAndQueueActorForRender(a)) {
            f_AdvanceActorTimedFrameSequence(a);
        }
        if (g_ScriptedInteractionMode == 0 && g_UsingItem == 0) {
            func_80134D54(a);
        }
        a[0x29] = 0;
        break;
    case 2:
        switch (a[5]) {
        case 0xB:
            switch (a[6]) {
            case 0:
                if (f_SpawnIceCandyPickup(a, 0, 0)) {
                    p = *(u8 **)(a + 0x10);
                    if (p != 0) {
                        p[4] = 3;
                    }
                    a[6]++;
                } else {
                    if (f_TestAndQueueActorForRender(a)) {
                        f_AdvanceActorTimedFrameSequence(a);
                    }
                    a[5] = 2;
                }
                break;
            case 1:
                a[4] = 3;
                break;
            }
            break;
        case 2:
        default:
            if (f_TestAndQueueActorForRender(a)) {
                f_AdvanceActorTimedFrameSequence(a);
            }
            func_8013500C(a);
            a[0x29] = 0;
            break;
        }
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

typedef struct {
    s32 x, y, z;
} Vec3w;
void func_801354C0(u8 *a) {
    s32 i;
    u8 *c;
    u8 *q;

    if (g_FreeModelPartCount < 2) {
        q = a + 0x10;
        if (q != 0) {
            W_d1fb(q, 0x10) = 0;
        }
        a[9] = 0;
        a[4] = 3;
        return;
    }
    a[8] = 2;
    a[9] = 2;
    a[0xD] = 0;
    H(a, 0xBC) = 0x1000;
    H(a, 0xBA) = 0x1000;
    H(a, 0xB8) = 0x1000;
    for (i = 0; i < 2; i++) {
        c = f_AllocateActorModelPart();
        W_d1fb(a + i * 4, 0xC0) = (s32)c;
        H(c, 6) = -1;
        H(c, 4) = 0;
        H(c, 2) = 0;
        H(c, 0) = 0;
        H(c, 0x3C) = 0x1000;
        H(c, 0x3A) = 0x1000;
        H(c, 0x38) = 0x1000;
        f_SetActorPartModel(c, 0x18, i + 4);
    }
    *(Vec3w *)(a + 0x2C) = *(Vec3w *)((u8 *)W_d1fb(a, 0x10) + 0x2C);
    H(a, 0x82) = 0x80;
    W_d1fb(a, 0x14) = 0;
    H(a, 0x80) = 0x40;
    H(a, 0x84) = 0x20;
    H(a, 0x86) = 0x40;
    H(a, 0x58) = 0;
    H(a, 0x56) = 0;
    H(a, 0x54) = 0;
    a[0x5F] = 0;
    a[0x29] = 0;
    a[0x2B] = 0;
    a[4] = 1;
    a[5] = 0;
    a[6] = 0;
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
void func_8013560C(u8 *a) {
    u8 *p;

    p = *(u8 **)(a + 0x10);
    if (a[6] == 0) {
        a[0] = 2;
        H(a, 0x58) = 0;
        H(a, 0x56) = 0;
        H(a, 0x54) = 0;
        H(PART(a, 0), 0) = 0;
        H(PART(a, 0), 2) = 0x50;
        H(PART(a, 0), 4) = 0x68;
        H(PART(a, 1), 0) = 0;
        H(PART(a, 1), 2) = 0x50;
        H(PART(a, 1), 4) = -0x68;
        H(PART(a, 0), 8) = 0;
        H(PART(a, 0), 0xA) = 0;
        H(PART(a, 0), 0xC) = 0;
        H(PART(a, 1), 8) = 0;
        H(PART(a, 1), 0xA) = 0;
        H(PART(a, 1), 0xC) = 0;
        H(a, 0x40) = 0;
        a[6]++;
    }
    H(a, 0x40) += 0x20;
    H(PART(a, 0), 8) = -0x100 - __builtin_abs(rsin(H(a, 0x40)) >> 3);
    H(PART(a, 1), 8) = __builtin_abs(rsin(H(a, 0x40)) >> 3) + 0x100;
    f_StepAngleTowardTarget(a + 0x58, ((H(p, 0x44) >> 5) + 0xE80) & 0xFFF, 0x20);
    func_80051B34(W_d1fb(p, 0xC0) + 0x18, g_ScratchMatrix1_u8Array_2);
    RotMatrix_gte(a + 0x54, g_ScratchMatrix2_u8Array);
    MulMatrix0(g_ScratchMatrix1_u8Array_2, g_ScratchMatrix2_u8Array, a + 0x98);
    g_ScratchVectorA_s16Array[1] = -0x78;
    g_ScratchVectorA_s16Array[2] = 0;
    g_ScratchVectorA_s16Array[0] = 0;
    f_TransformPointByModelPart(W_d1fb(p, 0xC0), g_ScratchVectorA_s16Array, g_ScratchVectorB_s16Array);
    if (H(a, 0x32) < g_ScratchVectorB_s16Array[1]) {
        H(a, 0x32) = g_ScratchVectorB_s16Array[1];
    }
    approach((s16 *)(a + 0x2E), g_ScratchVectorB_s16Array[0]);
    approach((s16 *)(a + 0x32), g_ScratchVectorB_s16Array[1]);
    approach((s16 *)(a + 0x36), g_ScratchVectorB_s16Array[2]);
    ApplyMatrix(a + 0x98, a + 0x88, a + 0xAC);
    W_d1fb(a, 0xAC) += H(a, 0x2E);
    W_d1fb(a, 0xB0) += H(a, 0x32);
    W_d1fb(a, 0xB4) += H(a, 0x36);
    f_UpdateActorScaledPartTransforms(a);
}

typedef struct { s32 x, y, z; } V3w;
typedef struct { s16 v[4]; } S8h;
#define PART(a, i) (((u8 **)((a) + 0xC0))[i])
void func_80135A20(u8 *a) {
    u8 *p;
    s32 v;

    p = *(u8 **)(a + 0x10);
    *(V3w *)(a + 0x2C) = *(V3w *)(p + 0x2C);
    UH(a, 0x32) -= 0x50;
    if (p[4] == 2) {
        a[6] = 0;
        a[5] = 4;
        return;
    }
    switch (a[6]) {
    case 0:
        a[0] = 2;
        a[0xBE] = p[0xBE];
        func_80041AC0(a);
        H(PART(a, 0), 0) = 0;
        H(PART(a, 0), 2) = 0x50;
        H(PART(a, 0), 4) = 0x68;
        H(PART(a, 1), 0) = 0;
        H(PART(a, 1), 2) = 0x50;
        H(PART(a, 1), 4) = -0x68;
        H(PART(a, 0), 8) = 0;
        H(PART(a, 0), 0xA) = 0;
        H(PART(a, 0), 0xC) = 0;
        H(PART(a, 1), 8) = 0;
        H(PART(a, 1), 0xA) = 0;
        H(PART(a, 1), 0xC) = 0;
        *(S8h *)(a + 0x54) = *(S8h *)(p + 0x54);
        H(a, 0x64) = 0x820;
        H(a, 0x40) = 0;
        a[6]++;
    case 1:
        if (f_StepAngleTowardTarget(a + 0x58, H(a, 0x64), 0xA0) != 0) {
            if (H(a, 0x64) == 0x820) {
                H(a, 0x64) = 0x680;
            } else {
                a[6]++;
            }
        }
        break;
    case 2:
        UH(a, 0xB8) += 0x40;
        if (UH(a, 0xB8) >= 0x157C) {
            H(a, 0x64) = 0x801;
            H(a, 0xB8) = 0x157C;
            a[6]++;
        }
        UH(a, 0xBA) = UH(a, 0xBC) = UH(a, 0xB8);
        break;
    case 3:
        if (((s32 (*)())func_8013B7DC)(p) != p[0xBE]) {
            a[6] = 0;
            a[5] = 4;
            break;
        }
        if (f_StepAngleTowardTarget(a + 0x58, H(a, 0x64), 0x100) != 0) {
            if (H(a, 0x64) == 0x801) {
                v = func_8013B844(a, g_Tomba_x_u8Array) - 0x400;
                H(a, 0x64) = v;
                if (p[0xBE] != 0) {
                    H(a, 0x64) = 0x1000 - v;
                }
                UH(a, 0x64) &= 0xFFF;
            } else {
                a[6] = 0;
                a[5] = 2;
            }
        }
        break;
    }
    UH(a, 0x40) += 0x20;
    H(PART(a, 0), 8) = -0x100 - __builtin_abs(rsin(H(a, 0x40)) >> 3);
    H(PART(a, 1), 8) = __builtin_abs(rsin(H(a, 0x40)) >> 3) + 0x100;
    if (a[1] != 0) {
        f_UpdateActorScaledOffsetModelTransforms(a);
    }
}

s32 func_80135D58(u8 *a)
{
    if (a[0x29] == 1) {
        {
            u16 x = g_TombaX_s8Array;
            u16 y = g_TombaY_u16;
            u16 z = g_TombaZ_s8Array;
            H(a, 0x2E) = x;
            H(a, 0x32) = y;
            H(a, 0x36) = z;
        }
        func_8013B8F4(a, H(a, 0x64), -0x50);
        a[6] = 0;
        a[5] = 5;
        PP(a, 0x10)[0xBF] = 1;
        return 1;
    }
    if (f_ClassifyActorDirectionalTerrainAlongFacing(a, 0, 0) != 0 || a[0x5F] != 0) {
        PP(a, 0x10)[0x47] = 1;
        a[0] = 2;
        a[6] = 0;
        a[5] = 3;
        return 2;
    }
    func_8013B8F4(a, H(a, 0x64), H(a, 0x44) >> 8);
    func_80041AC0(a);
    if (a[0xBE] == 0) {
        H(a, 0x58) = UH(a, 0x64) - 0x400;
    } else {
        H(a, 0x58) = 0x1400 - UH(a, 0x64);
    }
    UH(a, 0x58) &= 0xFFF;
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
void func_80135E7C(u8 *a)
{
    V5E7C v;
    u8 *b = P_7be1(a, 0x10);
    u8 *c;

    if (b[4] == 2) {
        a[0] = 2;
        a[6] = 0;
        a[5] = 3;
        return;
    }
    switch (a[6]) {
    case 0:
        if (P_7be1(a, 0x14) != 0) {
            P_7be1(a, 0x14)[4] = 2;
            P_7be1(a, 0x14) = 0;
        }
        c = f_SpawnTransientEffect(0x700, 0);
        if (c != 0) {
            P_7be1(c, 0x10) = a;
        }
        P_7be1(a, 0x14) = c;
        b[0x47] = 0;
        a[0] = 1;
        H(P_7be1(a, 0xC0), 8) = -0x4E2;
        H(P_7be1(a, 0xC4), 8) = 0x4E2;
        v = ((G5E7C *)g_Tomba)->v;
        v.yh -= 0x28;
        H(a, 0x64) = func_8013B844(a, (u8 *)&v);
        a[0xBE] = b[0xBE];
        func_80041AC0(a);
        H(a, 0x44) = 0x1000;
        H(a, 0x40) = 0;
        H(a, 0x42) = 5;
        a[6]++;
    case 1:
        if (func_80135D58(a) == 0) {
            if (--H(a, 0x42) <= 0) {
                if (rand() & 1) {
                    H(a, 0x68) = 0x140;
                } else {
                    H(a, 0x68) = -0x140;
                }
                H(a, 0x66) = H(a, 0x64) + H(a, 0x68);
                a[6]++;
            }
        }
        break;
    case 2:
        if (func_80135D58(a) == 0) {
            if (f_StepAngleTowardTarget(a + 0x64, H(a, 0x66), 0x20) != 0) {
                H(a, 0x42) = 5;
                a[6]++;
            }
        }
        break;
    case 3:
        if (func_80135D58(a) != 0) {
            break;
        }
        if (--H(a, 0x42) <= 0) {
            if (((s32 (*)())func_8013B7DC)(a) != a[0xBE]) {
                a[6] = 5;
                H(a, 0x66) -= H(a, 0x68);
            } else {
                a[6] = 4;
            }
            H(a, 0x42) = 0x1E;
        }
        H(a, 0x44) += 0xC0;
        break;
    case 4:
        if (((s32 (*)())func_8013B7DC)(a) == a[0xBE]) {
            v = ((G5E7C *)g_Tomba)->v;
            v.yh -= 0x28;
            H(a, 0x66) = func_8013B844(a, (u8 *)&v);
        }
    case 5:
        if (func_80135D58(a) != 0) {
            break;
        }
        if (--H(a, 0x42) <= 0) {
            a[0] = 2;
            a[6] = 0;
            a[5] = 3;
            break;
        }
        f_StepAngleTowardTarget(a + 0x64, H(a, 0x66), 0x20);
        H(a, 0x44) += 0x180;
        if (H(a, 0x44) > 0x3800) {
            H(a, 0x44) = 0x3800;
        }
        break;
    }
    H(a, 0x40) += 0xC0;
    if (H(a, 0x48) == 0) {
        H(P_7be1(a, 0xC0), 0) = (rsin(H(a, 0x40)) * 104) >> 12;
        H(P_7be1(a, 0xC4), 0) = -(rsin(H(a, 0x40)) * 104) >> 12;
        H(P_7be1(a, 0xC0), 4) = (rcos(H(a, 0x40)) * 104) >> 12;
        H(P_7be1(a, 0xC4), 4) = -(rcos(H(a, 0x40)) * 104) >> 12;
    } else {
        H(P_7be1(a, 0xC0), 0) = (((rsin(H(a, 0x40)) * 104) >> 12) * H(a, 0x48)) >> 8;
        H(P_7be1(a, 0xC4), 0) = (-((rsin(H(a, 0x40)) * 104) >> 12) * H(a, 0x48)) >> 8;
        H(P_7be1(a, 0xC0), 4) = (((rcos(H(a, 0x40)) * 104) >> 12) * H(a, 0x4C)) >> 8;
        H(P_7be1(a, 0xC4), 4) = (-((rcos(H(a, 0x40)) * 104) >> 12) * H(a, 0x4C)) >> 8;
    }
    if (H(P_7be1(a, 0xC0), 2) > 0) {
        H(P_7be1(a, 0xC0), 2) -= 8;
        if (H(P_7be1(a, 0xC0), 2) <= 0) {
            H(P_7be1(a, 0xC0), 2) = 0;
        }
        H(P_7be1(a, 0xC4), 2) = H(P_7be1(a, 0xC0), 2);
    }
    H(P_7be1(a, 0xC0), 0xC) = H(a, 0x40) & 0xFFF;
    H(P_7be1(a, 0xC4), 0xC) = -(H(a, 0x40) & 0xFFF);
    if (a[1] != 0) {
        f_UpdateActorScaledOffsetModelTransforms(a);
    }
}

typedef struct { s32 x; union { s32 w; s16 h[2]; } y; s32 z; } V230;
#define W_498a(p,o) (*(u8 **)((u8 *)(p) + (o)))
void func_801363E8(u8 *a) {
    u8 *t = W_498a(a,0x10);
    V230 v;
    s32 ang;
    s32 k;
    switch (a[6]) {
    case 0:
        a[0] = 2;
        H(W_498a(a,0xC0),0) = 0;
        H(W_498a(a,0xC0),2) = 0x50;
        H(W_498a(a,0xC0),4) = 0x68;
        H(W_498a(a,0xC4),0) = 0;
        H(W_498a(a,0xC4),2) = 0x50;
        H(W_498a(a,0xC4),4) = -0x68;
        H(W_498a(a,0xC0),8) = 0;
        H(W_498a(a,0xC0),0xA) = 0;
        H(W_498a(a,0xC0),0xC) = 0;
        H(W_498a(a,0xC4),8) = 0;
        H(W_498a(a,0xC4),0xA) = 0;
        H(W_498a(a,0xC4),0xC) = 0;
        H(W_498a(a,0xC0),8) = -0x4E2;
        H(W_498a(a,0xC4),8) = 0x4E2;
        H(a,0x44) = 0x3C;
        a[6]++;
    case 1:
        v = *(V230 *)(t + 0x2C);
        v.y.h[1] -= 0x50;
        ang = func_8013B844(a, &v);
        func_8013B8F4(a, (s16)ang, H(a,0x44));
        func_80041AC0(a);
        if (U(a,0xB8) > 0x1000) {
            U(a,0xB8) -= 0x80;
            if (U(a,0xB8) <= 0x1000) {
                H(a,0xB8) = 0x1000;
            }
            H(a,0xBA) = H(a,0xBC) = U(a,0xB8);
        }
        if (func_8013B9C0(a, &v) < 0x3D) {
            H(a,0xB8) = H(a,0xBA) = H(a,0xBC) = 0x1000;
            a[6] = 0;
            a[5] = 4;
        } else {
            k = ang + 0x400;
            if (a[0xBE] == 0) {
                H(a,0x58) = k;
            } else {
                H(a,0x58) = 0x1000 - k;
            }
            H(a,0x58) &= 0xFFF;
        }
        break;
    }
    if (a[1] != 0) {
        f_UpdateActorScaledOffsetModelTransforms(a);
    }
}

typedef struct { s32 x, y, z; } V262;
void func_80136600(u8 *a) {
    s32 r;
    *(V262 *)(a + 0x2C) = *(V262 *)(W_498a(a,0x10) + 0x2C);
    H(a,0x32) -= 0x50;
    switch (a[6]) {
    case 0:
        a[0] = 2;
        if (U(a,0x58) < 0x820) {
            H(a,0x64) = 0x820;
        } else {
            H(a,0x64) = U(a,0x58);
        }
        H(W_498a(a,0xC0),0) = 0;
        H(W_498a(a,0xC0),2) = 0x50;
        H(W_498a(a,0xC0),4) = 0x68;
        H(W_498a(a,0xC4),0) = 0;
        H(W_498a(a,0xC4),2) = 0x50;
        H(W_498a(a,0xC4),4) = -0x68;
        H(W_498a(a,0xC0),8) = 0;
        H(W_498a(a,0xC0),0xA) = 0;
        H(W_498a(a,0xC0),0xC) = 0;
        H(W_498a(a,0xC4),8) = 0;
        H(W_498a(a,0xC4),0xA) = 0;
        H(W_498a(a,0xC4),0xC) = 0;
        H(a,0x40) = 0;
        a[6]++;
    case 1:
        if (U(a,0xB8) > 0x1000) {
            U(a,0xB8) -= 0x80;
            if (U(a,0xB8) <= 0x1000) {
                H(a,0xB8) = 0x1000;
            }
            H(a,0xBA) = H(a,0xBC) = U(a,0xB8);
        }
        if (f_StepAngleTowardTarget(a + 0x58, H(a,0x64), 0xE0) != 0) {
            if (H(a,0x64) == 0) {
                if (W_498a(a,0x14) != 0) {
                    W_498a(a,0x14)[4] = 2;
                    W_498a(a,0x14) = 0;
                }
                H(a,0xB8) = H(a,0xBA) = H(a,0xBC) = 0x1000;
                a[6] = 0;
                a[5] = 0;
            } else {
                H(a,0x64) = 0;
            }
        }
        break;
    }
    H(a,0x40) += 0x20;
    H(W_498a(a,0xC0),8) = -0x100 - abs(rsin(H(a,0x40)) >> 3);
    H(W_498a(a,0xC4),8) = abs(rsin(H(a,0x40)) >> 3) + 0x100;
    if (a[1] != 0) {
        f_UpdateActorScaledOffsetModelTransforms(a);
    }
}

static inline s32 Kill6848(u8 *a)
{
    if (P_7be1(a, 0x14) != 0) {
        P_7be1(a, 0x14)[4] = 2;
        P_7be1(a, 0x14) = 0;
        return 1;
    }
    return 0;
}
void func_80136848(u8 *a)
{
    u8 *b = P_7be1(a, 0x10);
    s32 flag;

    switch (a[4]) {
    case 0:
        func_801354C0(a);
        break;
    case 1:
        a[1] = b[1];
        if (a[1] != 0) {
            f_QueueClass2Or9ActorForRender(a);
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
                f_TestAndQueueActorForRender(a);
            }
        }
        if (g_ScriptedInteractionMode == 0) {
            if (g_UsingItem == 0) {
            if (a[0x2B] != 0) {
                a[0x2B]--;
            } else {
            switch (a[5]) {
            case 0:
                func_8013560C(a);
                break;
            case 1:
                func_80135A20(a);
                break;
            case 2:
                func_80135E7C(a);
                break;
            case 3:
                func_801363E8(a);
                break;
            case 4:
                func_80136600(a);
                break;
            case 5:
                if (a[6] == 0) {
                    H(P_7be1(a, 0xC0), 0) = 0;
                    H(P_7be1(a, 0xC0), 2) = 0x50;
                    H(P_7be1(a, 0xC0), 4) = 0x68;
                    H(P_7be1(a, 0xC4), 0) = 0;
                    H(P_7be1(a, 0xC4), 2) = 0x50;
                    H(P_7be1(a, 0xC4), 4) = -0x68;
                    H(P_7be1(a, 0xC0), 8) = 0;
                    H(P_7be1(a, 0xC0), 0xA) = 0;
                    H(P_7be1(a, 0xC0), 0xC) = 0;
                    H(P_7be1(a, 0xC4), 8) = 0;
                    H(P_7be1(a, 0xC4), 0xA) = 0;
                    H(P_7be1(a, 0xC4), 0xC) = 0;
                    H(P_7be1(a, 0xC0), 2) = 0;
                    H(P_7be1(a, 0xC4), 2) = 0;
                    H(P_7be1(a, 0xC0), 8) = -0x4E2;
                    H(P_7be1(a, 0xC4), 8) = 0x4E2;
                    H(a, 0x58) = 0xC00;
                    a[6]++;
                }
                if (a[1] != 0) {
                    f_UpdateActorScaledOffsetModelTransforms(a);
                }
                break;
            }
            }
            }
        } else {
            if (a[5] == 2 && a[0x29] == 1) {
                u16 x = g_TombaX;
                u16 y = g_TombaY;
                u16 z = g_TombaZ;
                H(a, 0x2E) = x;
                H(a, 0x32) = y;
                H(a, 0x36) = z;
                func_8013B8F4(a, H(a, 0x64), -0x50);
                a[6] = 0;
                a[5] = 5;
            }
        }
        a[0x29] = 0;
        a[0x5F] = 0;
        break;
    case 2:
        Kill6848(a);
        P_7be1(a, 0x10)[0x47] = 1;
        a[0x2B] = 0;
        a[6] = 0;
        a[5] = 3;
        a[4] = 1;
        a[0x29] = 0;
        a[0x5F] = 0;
        break;
    case 3:
        if (!Kill6848(a)) {
            f_DestroyActor(a);
        }
        break;
    }
}

u8 *func_80136C10(u8 *a0)
{
    u8 *r = f_AllocateActorRecordByType(2, 2, 0);

    if (r == 0) {
        return 0;
    }
    r[2] = 0x48;
    r[3] = a0[3];
    *(void **)(r + 0x1C) = func_80136848;
    *(void **)(r + 0x10) = a0;
    return r;
}

void func_80136C6C(void *arg0) {
    if (M2C_FIELD(arg0, u8 *, 6) == 0) {
        M2C_FIELD(M2C_FIELD(arg0, void **, 0xC0), s16 *, 0) = 0;
        M2C_FIELD(M2C_FIELD(arg0, void **, 0xC0), s16 *, 2) = 0x50;
        M2C_FIELD(M2C_FIELD(arg0, void **, 0xC0), s16 *, 4) = 0x68;
        M2C_FIELD(M2C_FIELD(arg0, void **, 0xC4), s16 *, 0) = 0;
        M2C_FIELD(M2C_FIELD(arg0, void **, 0xC4), s16 *, 2) = 0x50;
        M2C_FIELD(M2C_FIELD(arg0, void **, 0xC4), s16 *, 4) = -0x68;
        M2C_FIELD(M2C_FIELD(arg0, void **, 0xC0), s16 *, 8) = 0;
        M2C_FIELD(M2C_FIELD(arg0, void **, 0xC0), s16 *, 0xA) = 0;
        M2C_FIELD(M2C_FIELD(arg0, void **, 0xC0), s16 *, 0xC) = 0;
        M2C_FIELD(M2C_FIELD(arg0, void **, 0xC4), s16 *, 8) = 0;
        M2C_FIELD(M2C_FIELD(arg0, void **, 0xC4), s16 *, 0xA) = 0;
        M2C_FIELD(M2C_FIELD(arg0, void **, 0xC4), s16 *, 0xC) = 0;
        M2C_FIELD(M2C_FIELD(arg0, void **, 0xC0), s16 *, 2) = 0;
        M2C_FIELD(M2C_FIELD(arg0, void **, 0xC4), s16 *, 2) = 0;
        M2C_FIELD(M2C_FIELD(arg0, void **, 0xC0), s16 *, 8) = -0x4E2;
        M2C_FIELD(M2C_FIELD(arg0, void **, 0xC4), s16 *, 8) = 0x4E2;
        M2C_FIELD(arg0, s16 *, 0x58) = 0xC00;
        M2C_FIELD(arg0, u8 *, 6) = (u8) (M2C_FIELD(arg0, u8 *, 6) + 1);
    }
    if (M2C_FIELD(arg0, u8 *, 1) != 0) {
        f_UpdateActorScaledOffsetModelTransforms(arg0, arg0);
    }
}

typedef struct { u8 f0[0x140]; u16 h140; } Tm;
typedef struct { s32 x; s16 ylo; u16 yhi; s32 z; } V3;
typedef struct { u8 f0[5]; u8 b5; u8 f6[0x28]; u16 h2E; u16 h30; u16 h32; u16 h34; u16 h36; u8 f38[0xC]; s16 h44; s16 h46; s16 h48; s16 h4A; u8 f4C[0x14]; s16 h60; } Ob;
extern u8 D_8010A1EC[];
s32 func_80136D84(u8 *a)
{
    V3 pos;
    u8 *o = g_SpawnedPickup_u8Ptr;
    u8 *p;
    s32 v;

    switch (a[0x78]) {
    case 0:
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
        U(a, 0x56) = ((Tm *)t)->h140;
        H(a, 0x48) = rcos(-H(a, 0x56)) >> 4;
        H(a, 0x4C) = rsin(-H(a, 0x56)) >> 4;
        H(a, 0x44) = -0x480;
        f_SetActorAnimationIfChanged(a, 0xF, 4);
        f_StartTombaScriptedAnimation(t, 0x57, 4);
        f_PlaySoundEffect(0x32, 0, 0x14);
        D_800E807E = 1;
        }
        a[0x78]++;
        break;
    case 1:
        if (a[0x79] == 1) {
            f_SetActorAnimationIfChanged(a, 0x13, 4);
            a[0x78]++;
        }
        func_80041A1C(a, 1);
    case 2:
        U(o, 0x58) = (U(o, 0x58) + 0x100) & 0xFFF;
        U(o, 0x4A) += U(o, 0x44);
        if (H(o, 0x4A) >= 0) {
            if (H(o, 0x58) >= 0x800) {
                U(o, 0x58) -= 0x1000;
            }
            f_SetActorAnimationIfChanged(a, 0x13, 4);
            f_StartTombaScriptedAnimation(g_Tomba, 0xB4, 4);
            D_800E807E = 0;
            a[0x78]++;
        }
        W_d1fb(o, 0x30) += H(o, 0x4A) << 8;
        break;
    case 3:
        v = (U(o, 0x58) + 0x100) & 0xFFF;
        U(o, 0x58) = v;
        if (v < 0x800) {
            return 0;
        }
        U(o, 0x58) = 0x800;
        pos = *(V3 *)(o + 0x2C);
        pos.yhi += 0xD2;
        p = f_SpawnMovingTransientEffectAtFixedPosition(0x70A, &pos, -0x14, D_8010A1EC);
        if (p != 0) {
            p[0x28] |= 0x80;
        }
        p = f_SpawnTransientEffectAtFixedPosition(0x70B, &pos, -0x14);
        if (p != 0) {
            p[0x28] |= 0x80;
        }
        H(a, 0x40) = 0;
        f_PlaySoundEffect(7, 7, 0);
        a[0x78]++;
        break;
    case 4:
        if (++H(a, 0x40) < 3) {
            return 0;
        }
        {
            u8 *t = g_Tomba;
            H(a, 0x60) = t[0x18] | (t[0xD] << 8);
            H(a, 0x62) = t[0x1A] | (t[0x19] << 8);
            t[0xD] = 0x32;
            t[0x19] = 0x20;
            t[0x18] = 0x20;
            t[0x1A] = 0x7F;
        }
        a[0x78]++;
        break;
    case 5:
        U(o, 0x4A) += U(o, 0x44);
        W_d1fb(o, 0x30) += H(o, 0x4A) << 8;
        if (H(o, 0x32) >= -0x1549) {
            o[0x5E] = 5;
            H(o, 0x58) = 0;
            o[5] = 0;
            H(o, 0x60) = 0x40;
            f_StartTombaScriptedAnimation(g_Tomba, 0xC8, 4);
            return 1;
        }
        break;
    }
    return 0;
}

M2C_UNK f_SetActorAnimationIfChanged(void *, M2C_UNK, M2C_UNK);
M2C_UNK f_StartTombaScriptedAnimation(M2C_UNK *, M2C_UNK, M2C_UNK);
M2C_UNK f_RemoveItemWithoutMessage(M2C_UNK, M2C_UNK);
M2C_UNK f_QueueItemMessage(M2C_UNK, M2C_UNK);
extern u8 g_TombaCutsceneControl;
extern void *g_SpawnedPickup;
s32 func_80137148(u8 *a) {
    u8 *s = g_SpawnedPickup;
    switch (a[0x78]) {
    case 0:
        f_StartTombaScriptedAnimation(g_Tomba, 0xCF, 4);
        s[5] = 0;
        s[0x5E] = 0;
        f_QueueItemMessage(0x30, 4);
        f_RemoveItemWithoutMessage(0x30, 1);
        a[0x78]++;
        break;
    case 1:
        if (g_TombaCutsceneControl != 0) {
            f_SetActorAnimationIfChanged(a, 0xC, 4);
            a[0x78]++;
        }
        break;
    case 2:
        if ((*(u8 **)(a + 0x38))[4] != 0) {
            s[4] = 2;
            f_StartTombaScriptedAnimation(g_Tomba, 2, 4);
            a[0x78]++;
        }
        break;
    case 3:
        if (a[0x79] == 1) {
            f_SetActorAnimationIfChanged(a, 0x17, 4);
            a[0x78]++;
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
        s32 dz_ = (s16)(tz - UH(g_, 0x36));                                                                            \
        s32 dx_ = (s16)(tx - UH(g_, 0x2E));                                                                            \
        s32 ang_ = (s16)-ratan2(dz_, dx_);                                                                      \
        s32 d_, dy_;                                                                                                   \
        H(a, 0x48) = rcos(ang_) >> 4;                                                                         \
        H(a, 0x4C) = -rsin(ang_) >> 4;                                                                        \
        d_ = SquareRoot0(dx_ * dx_ + dz_ * dz_);                                                                     \
        dy_ = ty - UH(g_, 0x32);                                                                                       \
        H(a, 0x4A) = -rsin(-ratan2((s16)dy_, (s16)d_)) >> 4;                                           \
    }
s32 func_80137284(u8 *a)
{
    u8 *g = g_Tomba;
    u8 *c;
    u8 *e;
    u8 *st;

    switch (a[0x78]) {
    case 0:
        f_PlaySoundEffect(6, 4, -0x14);
        D_1F800184 = 1;
        f_SetActorAnimationIfChanged(a, 0x1A, 4);
        f_StartTombaScriptedAnimation(g, 0xEB, 4);
        H(a, 0x4A) = 0;
        g[5] = 0x21;
        g[6] = 0;
        a[0x78]++;
        break;
    case 1:
        H(a, 0x4A) += 4;
        if (H(a, 0x4A) > 0x80) {
            H(a, 0x4A) = 0x80;
        }
        H(a, 0x56) -= UH(a, 0x4A);
        if (H(a, 0x56) <= 0x1B8) {
            f_PlaySoundEffect(6, 0xC, -0x14);
            f_StartTombaScriptedAnimation(g, 0x71, 0);
            Aim7284(a, 0x5759, -0x1583, 0x3F8B)
            H(a, 0x44) = 0x1800;
            H(a, 0x56) = 0x1B8;
            f_SetActorAnimationIfChanged(a, 0x17, 4);
            a[0x78]++;
        }
        H(g, 0x56) = (UH(a, 0x56) - 0x400) & 0xFFF;
        H(g, 0x2E) = UH(a, 0x2E) + (rcos(H(a, 0x56)) >> 4);
        H(g, 0x36) = UH(a, 0x36) - (rsin(H(a, 0x56)) >> 4);
        break;
    case 2:
        f_StepAngleTowardTarget(a + 0x56, 0xED0, 0x80);
        f_StepAngleTowardTarget(g_CurrentScriptActor_s8Array + 0x56, 0xED0, 0x80);
        H(a, 0x44) += 0x180;
        W_d1fb(g, 0x2C) += H(a, 0x48) * H(a, 0x44);
        W_d1fb(g, 0x30) += H(a, 0x4A) * H(a, 0x44);
        W_d1fb(g, 0x34) += H(a, 0x4C) * H(a, 0x44);
        if (H(g, 0x36) < 0x3F8B) {
            return 0;
        }
        f_PlaySoundEffect(0x32, -0x11, 0);
        e = f_SpawnMovingTransientEffectAtFixedPosition(0x70A, g + 0x2C, -0x1E, D_8010A220);
        if (e != 0) {
            e[0x28] |= 0x80;
        }
        e = f_SpawnTransientEffectAtFixedPosition(0x70B, g + 0x2C, -0x1E);
        if (e != 0) {
            e[0x28] |= 0x80;
        }
        g[0xD] = UH(a, 0x60) >> 8;
        g[0x18] = a[0x60];
        g[0x19] = UH(a, 0x62) >> 8;
        g[0x1A] = a[0x62];
        st = (u8 *)&g_GameState;
        st[0x63] |= 4;
        H(a, 0x40) = 0;
        H(g, 0x2E) = 0x5759;
        H(g, 0x32) = -0x1583;
        H(g, 0x36) = 0x3F8B;
        f_StartTombaScriptedAnimation(g, 0xED, 4);
        c = D_1F8000DC;
        H(a, 0x4E) = UH(c, 2);
        H(a, 0x50) = UH(c, 6);
        H(a, 0x52) = UH(c, 0xA);
        f_StartControllerVibration(0, 0, 0xFA, 0x1E);
        a[0x78]++;
        break;
    case 3:
        H(g, 0x2E) = 0x5759;
        H(g, 0x32) = -0x1583;
        H(g, 0x36) = 0x3F8B;
        c = D_1F8000DC;
        H(c, 2) = UH(a, 0x4E);
        H(c, 6) = UH(a, 0x50);
        H(c, 0xA) = UH(a, 0x52);
        H(a, 0x40)++;
        if (H(a, 0x40) >= 0x1F) {
            f_StartTombaScriptedAnimation(g, 0xEC, 4);
            H(a, 0x4A) = 0x800;
            a[0x78]++;
            break;
        }
        if ((H(a, 0x40) & 7) == 0) {
            f_PlaySoundEffect(0x32, -0x11, 0);
        }
        H(c, 2) += 0x3F - (rand() & 0x7F);
        H(c, 6) += 0x3F - (rand() & 0x7F);
        H(c, 0xA) += 0x3F - (rand() & 0x7F);
        if (H(a, 0x40) >= 8) {
            return 0;
        }
        H(g, 0x2E) += 0x10 - (rand() & 0x1F);
        H(g, 0x32) += 0x10 - (rand() & 0x1F);
        H(g, 0x36) += 0x10 - (rand() & 0x1F);
        break;
    case 4:
        H(a, 0x4A) += 0xA8;
        W_d1fb(g, 0x30) += H(a, 0x4A) << 8;
        if (H(g, 0x32) < -0x14CC) {
            return 0;
        }
        {
            s32 y;
            Aim7284(a, 0x5698, -0x14CC, 0x3E79)
            H(a, 0x44) = 0x1400;
            y = -0x14CC;
            H(g, 0x32) = y;
        }
        f_StartTombaScriptedAnimation(g, 0x5A, 4);
        a[0x78]++;
        break;
    case 5:
        if ((g_FrameCounter_u16 & 7) == 0) {
            f_PlaySoundEffect(0x10, 0, 0);
        }
        W_d1fb(g, 0x2C) += H(a, 0x48) * H(a, 0x44);
        W_d1fb(g, 0x34) += H(a, 0x4C) * H(a, 0x44);
        H(g, 0x58) = (UH(g, 0x58) - 0x200) & 0xFFF;
        if (H(g, 0x36) < 0x3E7A) {
            D_1F800184 = 0;
            f_StartTombaScriptedAnimation(g, 0xEC, 4);
            H(g, 0x2E) = 0x5698;
            H(g, 0x36) = 0x3E79;
            H(g, 0x58) = 0;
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
void f_RunMoreBlueForPictureNpcInteraction(u8 *a)
{
    a[1] = 1;
    f_QueueClass2Or9ActorForRender(a);
    switch (a[5]) {
    case 0:
        if (g_GameState.pad1[0x62] == 0xFF) {
            a[5] = 3;
        } else if (!(g_GameState.pad1[0x62] & 2)) {
            a[5] = 1;
        } else if (g_GameState.pad1[0x273] != 0) {
            a[5] = 2;
        } else {
            a[5] = 3;
        }
        a[7] = 0;
        a[6] = 0;
        a[0x70] = 0xFF;
        break;
    case 1:
        switch (a[6]) {
        case 0:
            if (g_ScriptedInteractionMode == 0 && !(g_Tomba_appearanceFlags & 0x8200)) {
                f_BeginScriptedInteractionAudio(1, 3);
                f_LoadActorScript(a, D_80148ECC);
                a[0x70] = 2;
                a[6]++;
            }
            break;
        case 1:
            if (a[0x70] == 0xFF) {
                g_GameState.pad1[0x62] |= 2;
                if (g_GameState.pad1[0x273] == 0) {
                    f_EndScriptedInteractionAudio();
                    a[6] = 0;
                    a[5] = 3;
                } else {
                    f_LoadActorScript(a, D_80148FB4);
                    a[5] = 4;
                    a[6] = 0;
                    a[0x70] = 2;
                }
            }
            break;
        }
        break;
    case 2:
        if (g_ScriptedInteractionMode == 0 && !(g_Tomba_appearanceFlags & 0x8200)) {
            f_BeginScriptedInteractionAudio(1, 3);
            f_LoadActorScript(a, D_80148FB4);
            a[5] = 4;
            a[6] = 0;
            a[0x70] = 2;
        }
        break;
    case 3:
        switch (a[6]) {
        case 0:
            if (a[0x2B] == 3) {
                f_BeginScriptedInteractionAudio(1, 3);
                f_LoadActorScript(a, D_800A3D40);
                a[7] = 0;
                a[0x70] = 2;
                a[6]++;
            }
            break;
        case 1:
            if (a[0x70] == 0xFF) {
                switch (a[7]) {
                case 0:
                    if (g_GameState.pad1[0x62] != 0xFF) {
                        f_LoadActorScript(a, D_80148F74);
                    } else {
                        if (g_GameState.pad1[0x9A] == 0xFF) {
                            a[0x7A] = 0xE;
                        } else {
                            a[0x7A] = 0xD;
                        }
                        f_LoadActorScript(a, D_80148F84);
                    }
                    a[0x70] = 2;
                    a[7]++;
                    break;
                case 1:
                    a[6] = 0;
                    break;
                }
            }
            break;
        }
        break;
    case 4:
        if (a[0x70] == 0xFF) {
            a[6] = 0;
            a[5] = 3;
        }
        break;
    case 5:
        break;
    }
    f_RunActorScriptInterpreter(a);
    f_AdvanceActorAnimationAndStoreCompletion(a);
}

extern u8 D_80141E18[];
/* Scripted NPC lifecycle whose model, animation, and interaction behavior are selected by More Blue for the
 * Picture event state. */
void f_UpdateMoreBlueForPictureNpcActor(u8 *a)
{
    u8 *g;

    switch (a[4]) {
    case 0:
        g = g_FileTable_u8Array;
        if (f_InitializeMultiPartActorModel(a, 0xF, *(s32 *)(g + 0x3C), D_80141E18) != 0) {
            break;
        }
        *(s32 *)(a + 0x3C) = *(s32 *)(g + 0x38);
        f_InitializeActorScript(a, D_8014D014, D_800A3D18);
        a[0] = 9;
        *(s16 *)(a + 0x80) = 0x60;
        *(s16 *)(a + 0x82) = 0xC0;
        *(s16 *)(a + 0x84) = 0xC0;
        *(s16 *)(a + 0x86) = 0x160;
        a[0x2A] = 5;
        *(s16 *)(a + 0x56) = 0xDB6;
        *(s16 *)(a + 0x58) = 0;
        *(s16 *)(a + 0x54) = 0;
        a[0x7B] = 0x17;
        a[0xB] = (a[0xB] & 0xC0) | 0x40;
        if (g_EventMoreBlueForThePicture != 0xFF) {
            f_SetActorModelResources(a, -1, 0);
            f_SetActorAnimation(a, 0xB7, 0);
        } else {
            f_SetActorAnimation(a, 0x17, 0);
        }
        a[4]++;
        break;
    case 1:
        f_RunMoreBlueForPictureNpcInteraction(a);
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

extern u8 g_TombaCutsceneControl;
s32 func_80137E18(void *arg0) {
    u16 temp_v0;

    if ((g_TombaCutsceneControl != 0) || (temp_v0 = M2C_FIELD(arg0, u16 *, 0x72), M2C_FIELD(arg0, u16 *, 0x72) = (u16) (temp_v0 - 1), ((temp_v0 << 0x10) <= 0))) {
        return 1;
    }
    return 0;
}

s32 func_80137E54(u8 *p)
{
    u8 *e = g_Tomba;

    if (*(s16 *)(p + 0x72) == 0) {
        f_StartTombaScriptedAnimation(e, 0xB9, 4);
        D_1F800184 = 2;
    } else {
        D_1F800184 = 0;
    }
    return 1;
}

#define primSetAddr(p, a) (((PrimTag *)(p))->addr = (u32)(a))
#define primGetAddr(p) ((u32)((PrimTag *)(p))->addr)
#define primAdd(ot, p) primSetAddr(p, primGetAddr(ot)), primSetAddr(ot, p)
void func_80137EA4(s32 xy0, s32 xy1, s32 otz) {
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

void func_80138000(u8 *a) {
    s16 v[4];
    s32 xy0;
    s32 xy1;
    s32 z;
    u8 *b = *(u8 **)(a + 0x10);
    switch (a[4]) {
    case 0:
        SH(0x60) = 0x25B5;
        a[4] = 1;
        SH(0x64) = 0x20DE;
    case 1:
        if (b[0x5F] == 0 || g_InsideWeaponlessInterior == 0) {
            a[4] = 3;
            break;
        }
        SH(0x2E) = *(u16 *)(*(u8 **)(b + 0xDC) + 0x2C);
        SH(0x32) = *(u16 *)(*(u8 **)(b + 0xDC) + 0x30);
        SH(0x36) = *(u16 *)(*(u8 **)(b + 0xDC) + 0x34);
        switch (a[5]) {
        case 0:
            a[5] = 1;
            SH(0x62) = UH_1ff1(0x32);
        case 1:
            if (SH(0x62) < -0x1738) {
                a[5]++;
            } else {
                SH(0x62) -= 0x60;
            }
            break;
        case 2:
            break;
        }
        SetRotMatrix(g_ViewMatrix_u8Array);
        SetTransMatrix(g_ViewMatrix_u8Array);
        v[0] = UH_1ff1(0x2E);
        v[1] = UH_1ff1(0x32);
        v[2] = UH_1ff1(0x36);
        z = func_8003F7A0(v, &xy0);
        func_8003F7A0(a + 0x60, &xy1);
        if (z > 0) {
            func_80137EA4(xy0, xy1, z);
        }
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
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
static inline s32 anim_r(u8 *p, u8 *t, s32 k) {
    switch (p[6]) {
    case 0:
        if (p[0x2B] == 3) {
            p[6] = 1;
            f_BeginScriptedInteractionAudio(1, k);
        }
        break;
    case 1:
        p[6] = 2;
        f_InitializeActorScript(p, D_8014D014, t);
        p[0x70] = 1;
        break;
    case 2:
        f_RunActorScriptInterpreter(p);
        if (p[0x70] == 0xFF) {
            p[6] = 0;
            f_EndScriptedInteractionAudio();
            return 1;
        }
        break;
    }
    return 0;
}
static inline void anim(u8 *p, u8 *t, s32 k)
{
    switch (p[6]) {
    case 0:
        if (p[0x2B] == 3) {
            p[6] = 1;
            f_BeginScriptedInteractionAudio(1, k);
        }
        break;
    case 1:
        p[6] = 2;
        f_InitializeActorScript(p, D_8014D014, t);
        p[0x70] = 1;
        break;
    case 2:
        f_RunActorScriptInterpreter(p);
        if (p[0x70] == 0xFF) {
            p[6] = 0;
            f_EndScriptedInteractionAudio();
        }
        break;
    }
}
/* Runs the mode-zero Donglin quest-guide dialogue state machine. It selects scripts from purification,
 * Spirit's Eye, Kill the Guards, Rock Crab, and local Donglin progress state, and records completion of the
 * initial guide exchange. */
void f_UpdateDonglinStoryGuideQuestRole(u8 *a)
{
    u8 *g;

    switch (a[5]) {
    case 0:
        g = (u8 *)&g_GameState;
        if (*(u16 *)(g + 0x5E6) & 0x40) {
            a[5] = 7;
        } else if (g[0x65] == 0xFF) {
            a[5] = 6;
        } else if (g[0x61] == 0xFF) {
            a[5] = 5;
        } else if (g[0x61] != 0) {
            a[5] = 4;
        } else if (g[0x60] != 0) {
            a[5] = 3;
        } else if (g[0x1AB] == 1) {
            a[5] = 2;
        } else {
            a[5] = 1;
        }
        break;
    case 1:
        if (g_EventPutInTheSpiritsEye != 0) {
            a[5] += 2;
        } else if (anim_r(a, g_DonglinStoryGuideInitialScript, 2) != 0) {
            D_800BFA1B = 1;
            a[5]++;
        }
        break;
    case 2:
        if (g_EventPutInTheSpiritsEye != 0) {
            a[5]++;
        } else {
            anim(a, g_DonglinStoryGuideProgressScript, 2);
        }
        break;
    case 3:
        if (g_EventKillTheGuards != 0) {
            a[5]++;
        } else {
            anim(a, g_DonglinStoryGuideSpiritsEyeScript, 2);
        }
        break;
    case 4:
        if (g_EventKillTheGuards == 0xFF) {
            a[5]++;
        } else {
            anim(a, g_DonglinStoryGuideGuardsActiveScript, 2);
        }
        break;
    case 5:
        anim(a, g_DonglinStoryGuideGuardsCompleteScript, 1);
        break;
    case 6:
        anim(a, g_DonglinStoryGuideRockCrabsCompleteScript, 1);
        break;
    case 7:
        anim(a, g_DonglinStoryGuidePurifiedScript, 1);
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
        H(a, 0x44) = 0;
        H(a, 0x4E) = 0;
        H(a, 0x40) = 0;
        a[7]++;
        f_PlaySoundEffect(6, 3, -0x14);
    case 1:
        H(a, 0x44) += 8;
        if (H(a, 0x44) > 0x80) {
            H(a, 0x44) = 0x80;
        }
        H(a, 0x4E) -= H(a, 0x44);
        if (H(a, 0x4E) < 0) {
            if (++H(a, 0x40) >= 6) {
                a[0xBF]++;
                if (a[0x47] == 1) {
                    a[0x5E] = 0;
                } else {
                    a[0x5E] = 1;
                }
            }
            a[7]++;
            if (H(a, 0x40) >= 3) {
                f_PlaySoundEffect(6, 3, -0x14);
            }
        }
        break;
    case 2:
        H(a, 0x44) -= 8;
        if (H(a, 0x44) < 0) {
            H(a, 0x44) = 0;
            a[7]++;
        }
        H(a, 0x4E) -= H(a, 0x44);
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
        H(a, 0x44) += 8;
        if (H(a, 0x44) > 0x80) {
            H(a, 0x44) = 0x80;
        }
        H(a, 0x4E) += H(a, 0x44);
        if (H(a, 0x4E) > 0) {
            a[7]++;
            if (H(a, 0x40) >= 3) {
                f_PlaySoundEffect(6, 3, -0x14);
            }
        }
        break;
    case 4:
        H(a, 0x44) -= 8;
        if (H(a, 0x44) < 0) {
            H(a, 0x44) = 0;
            a[7] = 1;
        }
        H(a, 0x4E) += H(a, 0x44);
        break;
    }
    if (a[0x47] != 0) {
        H(a, 0x58) = U(a, 0x4E);
        H(a, 0x2E) = U(a, 0x48);
        H(a, 0x32) = U(a, 0x4A);
        W_d1fb(a, 0x2C) += (rsin(H(a, 0x58)) * 3) << 12;
        W_d1fb(a, 0x30) += (rcos(H(a, 0x58)) * 3) << 12;
    } else {
        H(a, 0x58) = U(a, 0x4E);
        H(a, 0x2E) = U(a, 0x48);
        H(a, 0x32) = U(a, 0x4A);
        W_d1fb(a, 0x2C) += (rsin(-H(a, 0x58)) * 3) << 12;
        W_d1fb(a, 0x30) += (rcos(-H(a, 0x58)) * 3) << 12;
    }
    tbl = D_801494C8;
    e = abs(H(a, 0x58));
    if (e >= 0xE2) {
        k = 3;
    } else if (e >= 0x97) {
        k = 2;
    } else {
        k = e >= 0x4C;
    }
    if (H(a, 0x58) < 0) {
        k = 0xF - k;
    }
    f_SetActorAnimationIfChanged(a, tbl[k], 4);
    return 0;
}

extern s32 g_FileTableEntry4_s32;
extern u8 D_80017FE8[];
extern s16 D_800E8046;
void func_80138000();
/* Script callback that turns the quest NPC, swaps presentation resources, spawns a linked helper, coordinates
 * letterbox and camera offsets, moves the actor vertically, and returns one when the sequence resets. */
s32 f_RunDonglinQuestNpcRiseAndCameraSequence(u8 *a) {
    u8 *e;

    switch (a[0x78]) {
    case 0:
        if (f_StepActorYawTowardAngle(a, (a[0x47] == 1) << 11, 0x80)) {
            a[0x78]++;
            W_d1fb(a, 0x3C) = g_FileTableEntry4_s32;
            W_d1fb(a, 0x7C) = (s32)D_80017FE8;
            f_SetActorAnimationIfChanged(a, 2, 0);
            H(a, 0x40) = 0x14;
        }
        break;
    case 1:
        if (--H(a, 0x40) == -1) {
            a[0x78]++;
            f_SetActorAnimationIfChanged(a, 0x54, 8);
            a[0x5F] = 1;
            e = f_AllocateActor(a, 0, 3, 0x18);
            if (e != NULL) {
                W_d1fb(e, 0x1C) = (s32)func_80138000;
                e[0x28] |= 0x80;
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
            H(g, 0x6E) = -0x100;
            if (a[0x47] == 1) {
                H(g, 0x70) = 0x300;
            } else {
                H(g, 0x70) = 0x500;
            }
            D_800E8046 = U(a, 0x32) - 0x258;
        }
        break;
    case 3:
        if (g_ScriptedInteractionMode == 0 || D_800E806E == 3) {
            f_SetActorAnimationIfChanged(a, 0xDA, 8);
            H(a, 0x40) = 0x1E;
            a[0x78]++;
        }
        break;
    case 4:
        if (--H(a, 0x40) == 0) {
            u8 *g;
            s32 x;
            s32 z;
            x = U(a, 0x2E);
            z = U(a, 0x36);
            a[0x78] = 0;
            H(a, 0x48) = x;
            H(a, 0x4A) = U(a, 0x32) - 0x300;
            H(a, 0x4C) = z;
            g = g_CameraState_u8Array;
            H(g, 0x6E) = -0x80;
            H(g, 0x3E) = U(a, 0x32);
            return 1;
        }
        H(a, 0x32) -= 0xC;
        break;
    }
    return 0;
}

extern u8 *g_FileTableEntry14;
extern u8 *g_FileTableEntry4;
/* Script callback that turns the NPC, alternates between the ordinary and secondary presentation resources,
 * toggles its direction selector, and returns one after the swap completes. */
s32 f_RunDonglinQuestNpcTurnAndModelSwap(u8 *a)
{
    __typeof__(g_FileTableEntry14) rs_l3;
    __typeof__(g_FileTableEntry4) rs_l7;
    switch (a[0x78]) {
    case 0:
        a[0x78] = 1;
        rs_l3 = g_FileTableEntry14;
        *(u8 **)(a + 0x7C) = D_8014D014;
        *(u8 **)(a + 0x3C) = rs_l3;
        f_SetActorAnimationIfChanged(a, 0, 0);
        break;
    case 1:
        if (f_StepActorYawTowardAngle(a, -0x400, 0x100)) {
            a[0x78]++;
            f_SetActorAnimationIfChanged(a, 0xB, 8);
        }
        break;
    case 2:
        if (a[0x79] == 1) {
            a[0x78] = 3;
            rs_l7 = g_FileTableEntry4;
            *(u8 **)(a + 0x7C) = D_80017FE8;
            *(u8 **)(a + 0x3C) = rs_l7;
            f_SetActorAnimationIfChanged(a, 2, 0);
        }
        break;
    case 3:
        a[0x78] = 0;
        a[0x5E] = 2;
        a[0x47] = 1 - a[0x47];
        return 1;
    }
    return 0;
}

typedef struct { s16 lo, hi; } Fx32;
extern s32 g_FileTableEntry14_s32;
static inline void RestoreNpc(u8 *a) {
    a[0x78] = 0;
    W_d1fb(a, 0x3C) = g_FileTableEntry14;
    W_d1fb(a, 0x7C) = (s32)D_8014D014;
    f_SetActorAnimationIfChanged(a, 0, 0);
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
    case 0:
        if (f_StepActorYawTowardAngle(a, (a[0x47] == 1) << 11, 0x80) == 0) {
            return 0;
        }
        a[0x78]++;
        break;
    case 1:
        a[0x78]++;
        f_SetActorAnimationIfChanged(a, 0x63, 3);
        if (a[0x5E] == 0) {
            { s32 x; s32 z; s32 y;
            y = -0x14D8;
            H(a, 0x64) = y;
            H(a, 0x40) = 0x10;
            H(a, 0x50) = -0x2000;
            H(a, 0x52) = 0x400;
            H(a, 0x42) = 4;
            x = 0x2378; z = 0x211C;
            dx = x - H(a, 0x2E);
            dy = y - H(a, 0x32);
            dz = z - H(a, 0x36); }
        } else if (a[0x5E] == 1) {
            { s32 x; s32 z; s32 y;
            y = -0x14D8;
            H(a, 0x64) = y;
            H(a, 0x40) = 0x10;
            H(a, 0x50) = -0x2000;
            H(a, 0x52) = 0x400;
            H(a, 0x42) = 4;
            x = 0x27B3; z = 0x2114;
            dx = x - H(a, 0x2E);
            dy = y - H(a, 0x32);
            dz = z - H(a, 0x36); }
        } else {
            { s32 x; s32 z; s32 y;
            y = -0x1304;
            H(a, 0x64) = y;
            H(a, 0x40) = 0x20;
            H(a, 0x50) = -0x2000;
            H(a, 0x52) = 0x200;
            H(a, 0x42) = 0x14;
            x = 0x259D; z = 0x2088;
            dx = x - H(a, 0x2E);
            dy = y - H(a, 0x32);
            dz = z - H(a, 0x36); }
            f_PlaySoundEffect(0xE, 5, -0x28);
        }
        H(a, 0x48) = (dx << 4) / H(a, 0x40);
        H(a, 0x4A) = (dy << 4) / H(a, 0x40);
        H(a, 0x4C) = (dz << 4) / H(a, 0x40);
        break;
    case 2:
        if (H(a, 0x42) == 0) {
            u8 *g;
            f_SetActorAnimationIfChanged(a, 0x65, 0xC);
            g = g_CameraState_u8Array;
            H(g, 0x6E) = 0x80;
            U(g, 0x3E) = U(a, 0x32);
            a[0x5F] = 0;
        } else {
            H(a, 0x42)--;
        }
        W_d1fb(a, 0x2C) += H(a, 0x48) << 12;
        W_d1fb(a, 0x30) += H(a, 0x4A) << 12;
        W_d1fb(a, 0x34) += H(a, 0x4C) << 12;
        W_d1fb(a, 0x30) += H(a, 0x50) << 8;
        U(a, 0x50) += U(a, 0x52);
        if (--H(a, 0x40) == 0) {
            a[0x78]++;
        }
        break;
    case 3:
        W_d1fb(a, 0x30) += H(a, 0x50) << 8;
        U(a, 0x50) += U(a, 0x52);
        if (H(a, 0x32) >= H(a, 0x64)) {
            H(a, 0x32) = H(a, 0x64);
            H(a, 0x58) = 0;
            a[0x78]++;
            f_SetActorAnimationIfChanged(a, 2, 6);
            f_PlaySoundEffect(0xE, 5, -0x28);
            pos[0].hi = U(a, 0x2E);
            pos[1].hi = U(a, 0x32) + 0x78;
            pos[2].hi = U(a, 0x36);
            q = f_SpawnTransientEffectAtFixedPosition(0, pos, -0x40);
            q[0x28] |= 0x80;
        }
        break;
    case 4:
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
void f_RunDonglinGrappleGuideIntroSequence(u8 *a)
{
    s16 x;

    switch (a[6]) {
    case 0:
        a[6]++;
        f_SetActorAnimationIfChanged(a, 8, 0);
        break;
    case 1:
        if (g_StoredAppearanceAndPhysics & 0x200) {
            a[6] = 4;
            break;
        }
        if (g_InteriorTransitionGate == 0) {
            a[6]++;
            f_BeginScriptedInteractionAudio(1, 2);
            f_InitializeActorScript(a, D_8014D014, g_DonglinGrappleGuideIntroScript);
            a[0x70] = 1;
            a[0x47] = 0;
            f_SetCameraMode(1);
            f_SetCameraFocusPosition(a + 0x2C);
            g_CameraState_Cam8008.h6E = 0x80;
            g_CameraState_Cam8008.h70 = 0x200;
            g_CameraState_Cam8008.h6C = D_801003F8 * 5;
            *(s16 *)(a + 0x5C) = 0;
        }
        break;
    case 2:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            a[6]++;
            x = g_TombaX;
            if (x > 0x2738) {
                f_InitializeActorScript(a, D_8014D014, g_DonglinGrappleGuideHighFollowupScript);
            } else if (x < 0x25A8) {
                f_InitializeActorScript(a, D_8014D014, g_DonglinGrappleGuideLowFollowupScript);
            } else {
                f_InitializeActorScript(a, D_8014D014, g_DonglinGrappleGuideMiddleFollowupScript);
            }
            a[0x70] = 1;
        }
        break;
    case 3:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            a[6] = 0;
            a[5]++;
            f_EndScriptedInteractionAudio();
            g_GameState.pad1[0x1AC] |= 2;
            f_RestorePreviousCameraMode();
        }
        break;
    case 4:
        if (!(g_StoredAppearanceAndPhysics & 0x200)) {
            a[6]++;
        }
        break;
    case 5:
        if (f_TryPrepareTombaForInteraction() != 0) {
            a[6] = 2;
            f_BeginScriptedInteractionAudio(1, 2);
            f_InitializeActorScript(a, D_8014D014, g_DonglinGrappleGuideIntroScript);
            a[0x70] = 1;
            a[0x47] = 0;
            f_SetCameraMode(1);
            f_SetCameraFocusPosition(a + 0x2C);
            g_CameraState_Cam8008.h6E = 0x80;
            g_CameraState_Cam8008.h70 = 0x200;
            g_CameraState_Cam8008.h6C = D_801003F8 * 5;
            *(s16 *)(a + 0x5C) = 0;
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
            H_d43e(0x40) = 0x1E;
            a[0x78]++;
        }
        break;
    case 2:
        if (--H_d43e(0x40) == -1) {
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
            H_d43e(0x40) = 0x1E;
            a[0x78]++;
        }
        break;
    case 6:
        if (--H_d43e(0x40) == -1) {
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
            H_d43e(0x40) = 0x2D;
            a[0x78]++;
            f_StartEvent(0x21);
        }
        break;
    case 10:
        if (--H_d43e(0x40) == -1) {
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
        H(a, 0x40) = 0;
        a[0x78]++;
    case 1:
    case 3:
        H(a, 0x40) += 0x40;
        if (H(a, 0x40) >= 0x80) {
            a[0x78]++;
        }
        break;
    case 2:
        H(a, 0x40) -= 0x40;
        if (H(a, 0x40) == 0) {
            a[0x78]++;
        }
        break;
    case 4:
        H(a, 0x40) -= 0x40;
        if (H(a, 0x40) == 0) {
            a[0x78]++;
            D_800BFA22 = 0x2B;
        }
        break;
    case 5:
        H(a, 0x40) += 0x10;
        if (H(a, 0x40) >= 0x100) {
            H(a, 0x40) = 0xFF;
            H(a, 0x42) = 0x1E;
            a[0x78]++;
            g_CameraState_u8Array[0x64] = 7;
            f_SetCameraTransform(g_CameraState_u8Array, D_8014994C);
        }
        break;
    case 6:
        H(a, 0x42)--;
        if (H(a, 0x42) == -1) {
            a[0x78]++;
        }
        break;
    case 7:
        H(a, 0x40) -= 0x10;
        if (H(a, 0x40) <= 0) {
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
s32 f_RunRockCrabItemHandoffScriptSequence(u8 *a)
{
    switch (a[7]) {
    case 0:
        a[7] = 1;
        f_InitializeActorScript(a, D_8014D014, g_RockCrabQuestNpcTurnInPromptScript);
        a[0x70] = 1;
        break;
    case 1:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            a[7]++;
            f_InitializeActorScript(a, D_8014D014, g_RockCrabQuestNpcHandoffSetupScript);
            a[0x70] = 1;
        }
        break;
    case 2:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            if (D_800BFAE5 == 0) {
                a[7]++;
                f_InitializeActorScript(a, D_8014D014, g_RockCrabQuestNpcNoItemFollowupScript);
                a[0x70] = 1;
            } else {
                a[7] = 0;
                return 3;
            }
        }
        break;
    case 3:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            a[7] = 0;
            return 2;
        }
        break;
    }
    return 0;
}

extern u8 g_RockCrabQuestNpcMissingItemScript[];
extern u8 g_RockCrabQuestNpcTurnInPromptScript[];
extern u8 g_RockCrabQuestNpcHandoffCutsceneScript[];
static inline s32 f_RunRockCrabQuestNpcInteraction_missing(u8 *a)
{
    switch (a[7]) {
    case 0:
        a[7] = 1;
        f_InitializeActorScript(a, D_8014D014, g_RockCrabQuestNpcMissingItemScript);
        a[0x70] = 1;
        break;
    case 1:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            a[7] = 0;
            return 1;
        }
        break;
    }
    return 0;
}
static inline s32 f_RunRockCrabQuestNpcInteraction_turnin(u8 *a)
{
    switch (a[7]) {
    case 0:
        a[7] = 1;
        f_InitializeActorScript(a, D_8014D014, g_RockCrabQuestNpcTurnInPromptScript);
        a[0x70] = 1;
        break;
    case 1:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            a[7]++;
            f_InitializeActorScript(a, D_8014D014, g_RockCrabQuestNpcHandoffCutsceneScript);
            a[0x70] = 1;
        }
        break;
    case 2:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            a[7] = 0;
            return 1;
        }
        break;
    }
    return 0;
}
static inline s32 f_RunRockCrabQuestNpcInteraction_handoff(u8 *a)
{
    switch (a[7]) {
    case 0:
        a[7] = 1;
        f_InitializeActorScript(a, D_8014D014, g_RockCrabQuestNpcHandoffCutsceneScript);
        a[0x70] = 1;
        break;
    case 1:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            a[7] = 0;
            return 1;
        }
        break;
    }
    return 0;
}
/* Runs the Rock Crab quest NPC interaction after the Treasure House setup. It selects missing-item or handoff
 * script chains and retires the actor when the final scripted branch completes. */
void f_RunRockCrabQuestNpcInteraction(u8 *a) {
    s32 r;
    switch (a[6]) {
    case 0:
        if (a[0x2B] != 3) break;
        f_BeginScriptedInteractionAudio(1, 4);
        if (D_800BFAE5 == 0) {
            a[6] = 1;
        } else {
            a[6] = 2;
        }
        break;
    case 1:
        if (f_RunRockCrabQuestNpcInteraction_missing(a) == 1) {
            f_EndScriptedInteractionAudio();
            a[6] = 0;
        }
        break;
    case 2:
        r = f_RunRockCrabQuestNpcInteraction_turnin(a);
        goto chk;
    case 3:
        r = f_RunRockCrabQuestNpcInteraction_handoff(a);
    chk:
        if (r == 1) {
            f_EndScriptedInteractionAudio();
            a[4] = 3;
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
void f_UpdateRockCrabQuestNpcRole(u8 *a) {
    u8 *st;
    s32 s;
    s32 r;

    switch (a[5]) {
    case 0:
        st = (u8 *)&g_GameState;
        if (st[0x65] == 0xFF) {
            a[5] = 4;
            f_StartActorSkeletalAnimation(a, D_8014D014, 0);
        } else if (st[0x1B2] >= 0x14) {
            a[5] = 3;
        } else if (st[0x1B2] >= 0xA) {
            a[5] = 2;
        } else {
            a[5] = 1;
        }
        break;
    case 1:
        switch (a[6]) {
        case 0:
            if (g_InteriorTransitionGate == 0) {
                a[6]++;
                f_BeginScriptedInteractionAudio(1, 4);
                f_InitializeActorScript(a, D_8014D014, g_RockCrabQuestNpcSetupScript);
                    a[0x70] = 1;
                    break;
            }
            break;
        case 1:
            f_RunActorScriptInterpreter(a);
            if (a[0x70] == 0xFF) {
                f_EndScriptedInteractionAudio();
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
            if (a[0x2B] == 3) {
                a[6] = 2;
                f_BeginScriptedInteractionAudio(1, 4);
            }
            break;
        case 2:
            r = f_RunRockCrabItemHandoffScriptSequence(a);
            if (r == s) {
                f_EndScriptedInteractionAudio();
                a[6] = 0;
                a[5]++;
            } else if (r == 3) {
                a[6] = r;
                a[5]++;
            }
            break;
        }
        break;
    case 3:
        f_RunRockCrabQuestNpcInteraction(a);
        break;
    case 4:
        switch (a[6]) {
        case 0:
            if (a[0x2B] == 3) {
                a[6] = 1;
                f_BeginScriptedInteractionAudio(1, 1);
            }
            break;
        case 1:
            a[6] = 2;
            if ((MEMBER_AT(u16, &g_GameState, 0x5E6) >> g_GameState.area) & 1) {
                f_InitializeActorScript(a, D_8014D014, g_RockCrabQuestNpcPurifiedFollowupScript);
            } else {
                f_InitializeActorScript(a, D_8014D014, g_RockCrabQuestNpcUnpurifiedFollowupScript);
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
    }
}

extern u8 D_800BFB29;
extern u8 g_SnowFireflyQuestNpcInitialProgressScript[];
extern u8 g_SnowFireflyQuestNpcTurnInPromptScript[];
extern u8 g_CollectSnowFirefliesEventStartScript[];
/* Advances the initial Snow Firefly item-check scripts. It returns zero while active, two after the
 * missing-item branch, or three when Snow Fireflies are available for delivery. */
s32 f_RunSnowFireflyItemCheckScriptSequence(u8 *a)
{
    switch (a[7]) {
    case 0:
        a[7] = 1;
        f_InitializeActorScript(a, D_8014D014, g_SnowFireflyQuestNpcTurnInPromptScript);
        a[0x70] = 1;
        break;
    case 1:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            a[7]++;
            f_InitializeActorScript(a, D_8014D014, g_SnowFireflyQuestNpcInitialProgressScript);
            a[0x70] = 1;
        }
        break;
    case 2:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            if (D_800BFB29 == 0) {
                a[7]++;
                f_InitializeActorScript(a, D_8014D014, g_CollectSnowFirefliesEventStartScript);
                a[0x70] = 1;
            } else {
                a[7] = 0;
                return 3;
            }
        }
        break;
    case 3:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            a[7] = 0;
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
s32 f_RunSnowFireflyDeliveryScriptSequence(u8 *a)
{
    switch (a[7]) {
    case 0:
        a[7]++;
        f_InitializeActorScript(a, D_8014D014, g_SnowFireflyQuestNpcTurnInPromptScript);
        a[0x70] = 1;
        break;
    case 1:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            a[7]++;
            f_InitializeActorScript(a, D_8014D014, g_SnowFireflyDeliverySetupScript);
            a[0x70] = 1;
        }
        break;
    case 2:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            if (g_DeliveredFireflies < 0x14) {
                a[7]++;
                f_InitializeActorScript(a, D_8014D014, g_SnowFireflyPartialDeliveryScript);
                a[0x70] = 1;
            } else {
                a[7] += 2;
                f_InitializeActorScript(a, D_8014D014, g_SnowFireflyFinalDeliveryScript);
                a[0x70] = 1;
            }
        }
        break;
    case 3:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            a[7] = 0;
            return 1;
        }
        break;
    case 4:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            if (D_800BFB03 == 0) {
                a[7]++;
                f_InitializeActorScript(a, D_8014D014, g_LightCuttingBoxFirstHandoffScript);
                a[0x70] = 1;
            } else {
                a[7] = 0;
                return 3;
            }
        }
        break;
    case 5:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            a[7] = 0;
            return 2;
        }
        break;
    }
    return 0;
}

/* Repeat-entry form of the Snow Firefly delivery graph. It begins after the initial prompt but preserves the
 * same twenty-firefly and Light-Cutting Box branch results. */
s32 f_RunRepeatSnowFireflyDeliveryScriptSequence(u8 *a)
{
    switch (a[7]) {
    case 0:
        a[7]++;
        f_InitializeActorScript(a, D_8014D014, g_SnowFireflyDeliverySetupScript);
        a[0x70] = 1;
        break;
    case 1:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            if (g_DeliveredFireflies < 0x14) {
                a[7]++;
                f_InitializeActorScript(a, D_8014D014, g_SnowFireflyPartialDeliveryScript);
                a[0x70] = 1;
            } else {
                a[7] += 2;
                f_InitializeActorScript(a, D_8014D014, g_SnowFireflyFinalDeliveryScript);
                a[0x70] = 1;
            }
        }
        break;
    case 2:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            a[7] = 0;
            return 1;
        }
        break;
    case 3:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            if (D_800BFB03 == 0) {
                a[7]++;
                f_InitializeActorScript(a, D_8014D014, g_LightCuttingBoxFirstHandoffScript);
                a[0x70] = 1;
            } else {
                a[7] = 0;
                return 3;
            }
        }
        break;
    case 4:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            a[7] = 0;
            return 2;
        }
        break;
    }
    return 0;
}

extern u8 g_SnowFireflyQuestNpcMissingFirefliesScript[];
static inline s32 talk(u8 *a) {
    switch (a[7]) {
    case 0:
        a[7] = 1;
        f_InitializeActorScript(a, D_8014D014, g_SnowFireflyQuestNpcMissingFirefliesScript);
        a[0x70] = 1;
        break;
    case 1:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            a[7] = 0;
            return 1;
        }
        break;
    }
    return 0;
}
/* Runs the Snow Firefly interaction for mode five. It chooses missing-item dialogue or the first/repeat
 * delivery graph and advances to the Light-Cutting Box stage when the script return code requests it. */
void f_RunSnowFireflyQuestNpcInteraction(u8 *a) {
    s32 r;
    s32 st = a[6];
    switch (st) {
    case 0:
        if (a[0x2B] != 3) break;
        f_BeginScriptedInteractionAudio(1, 1);
        if (D_800BFB29 == 0) a[6] = 1;
        else a[6] = 2;
        break;
    case 1:
        if (talk(a) == 1) goto done;
        break;
    case 2:
        r = f_RunSnowFireflyDeliveryScriptSequence(a);
        if (r == 1) goto done;
        if (r == 2) {
            f_EndScriptedInteractionAudio();
            a[6] = 0;
            a[5]++;
        } else if (r == 3) {
            a[6] = r;
            a[5]++;
        }
        break;
    case 3:
        r = f_RunRepeatSnowFireflyDeliveryScriptSequence(a);
        if (r == 1) {
        done:
            f_EndScriptedInteractionAudio();
            a[6] = 0;
        } else if (r == 2) {
            f_EndScriptedInteractionAudio();
            a[6] = 0;
            a[5]++;
        } else if (r == 3) {
            a[6] = r;
            a[5]++;
        }
        break;
    }
}

extern u8 g_SnowFireflyQuestNpcMissingLightBoxScript[];
extern u8 g_SnowFireflyQuestNpcTurnInPromptScript[];
extern u8 g_LightCuttingBoxRepeatHandoffScript[];
static inline s32 f_RunLightCuttingBoxQuestNpcInteraction_missing(u8 *a)
{
    switch (a[7]) {
    case 0:
        a[7] = 1;
        f_InitializeActorScript(a, D_8014D014, g_SnowFireflyQuestNpcMissingLightBoxScript);
        a[0x70] = 1;
        break;
    case 1:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            a[7] = 0;
            return 1;
        }
        break;
    }
    return 0;
}
static inline s32 f_RunLightCuttingBoxQuestNpcInteraction_turnin(u8 *a)
{
    switch (a[7]) {
    case 0:
        a[7] = 1;
        f_InitializeActorScript(a, D_8014D014, g_SnowFireflyQuestNpcTurnInPromptScript);
        a[0x70] = 1;
        break;
    case 1:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            a[7]++;
            f_InitializeActorScript(a, D_8014D014, g_LightCuttingBoxRepeatHandoffScript);
            a[0x70] = 1;
        }
        break;
    case 2:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            a[7] = 0;
            return 2;
        }
        break;
    }
    return 0;
}
static inline s32 f_RunLightCuttingBoxQuestNpcInteraction_handoff(u8 *a)
{
    switch (a[7]) {
    case 0:
        a[7] = 1;
        f_InitializeActorScript(a, D_8014D014, g_LightCuttingBoxRepeatHandoffScript);
        a[0x70] = 1;
        break;
    case 1:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            a[7] = 0;
            return 2;
        }
        break;
    }
    return 0;
}
/* Runs the Light-Cutting Box exchange branch. It selects missing-item or handoff scripts, then advances the
 * shared role after the scripted exchange completes. */
void f_RunLightCuttingBoxQuestNpcInteraction(u8 *a) {
    switch (a[6]) {
    case 0:
        if (a[0x2B] != 3) break;
        f_BeginScriptedInteractionAudio(1, 1);
        if (D_800BFB03 == 0) {
            a[6] = 1;
        } else {
            a[6] = 2;
        }
        break;
    case 1:
        if (f_RunLightCuttingBoxQuestNpcInteraction_missing(a) == 1) {
            f_EndScriptedInteractionAudio();
            a[6] = 0;
        }
        break;
    case 2:
        if (f_RunLightCuttingBoxQuestNpcInteraction_turnin(a) != 0) {
            f_EndScriptedInteractionAudio();
            goto adv;
        }
        break;
    case 3:
        if (f_RunLightCuttingBoxQuestNpcInteraction_handoff(a) != 0) {
        adv:
            a[6] = 0;
            a[5]++;
        }
        break;
    }
}

extern u8 g_SnowFireflyQuestNpcCompletedScript[];
/* Runs mode five of the shared quest NPC. It selects phases from LightCuttingBoxCutscene, Too Dark to See,
 * Collect Snow Fireflies, and SnowFireflyBox state, then dispatches Snow Firefly delivery or Light-Cutting
 * Box exchange logic. */
void f_UpdateSnowFireflyQuestNpcRole(u8 *a) {
    s32 s;
    s32 r;
    switch (a[5]) {
    case 0:
        {
        u8 *g = (u8 *)&g_GameState;
        if (g[0x1B0] == 0) {
            a[5] = 1;
        } else if (g[0xB2] == 0xFF || g[0x294] != 0) {
            a[5] = 4;
        } else if (g[0xB1] == 0xFF) {
            a[5] = 3;
        } else {
            a[5] = 2;
        }
        }
        break;
    case 1:
        s = a[6];
        switch (s) {
        case 0:
            if (a[0x2B] != 3) break;
            a[6] = 2;
            f_BeginScriptedInteractionAudio(1, 1);
            break;
        case 2:
            r = f_RunSnowFireflyItemCheckScriptSequence(a);
            if (r == s) {
                f_EndScriptedInteractionAudio();
                a[6] = 0;
                a[5]++;
            } else if (r == 3) {
                a[6] = r;
                a[5]++;
            }
            break;
        }
        break;
    case 2:
        f_RunSnowFireflyQuestNpcInteraction(a);
        break;
    case 3:
        f_RunLightCuttingBoxQuestNpcInteraction(a);
        break;
    case 4:
        switch (a[6]) {
        case 0:
            if (a[0x2B] != 3) break;
            a[6] = 2;
            f_BeginScriptedInteractionAudio(1, 1);
            f_InitializeActorScript(a, D_8014D014, g_SnowFireflyQuestNpcCompletedScript);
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
    }
}

extern u8 D_80141E90[];
extern u8 g_EventStrangeFruit;
extern u8 g_EventNormalFruit;
extern u8 g_StrangeFruitQuestStartScript[];
extern u8 g_StrangeFruitQuestFollowupScript[];
extern u8 g_NormalFruitQuestStartScript[];
extern u8 g_NormalFruitQuestFollowupScript[];
static inline void DongCase0(u8 *a)
{
    u8 *g = (u8 *)g_FileTable;

    if (f_InitializeMultiPartActorModel(a, 0xF, W_d1fb(g, 0x4C), D_80141E90) != 0) {
        return;
    }
    {
        s32 t = W_d1fb(g, 0x38);

        P_7be1(a, 0x7C) = D_8014D014;
        W_d1fb(a, 0x3C) = t;
    }
    f_SetActorAnimation(a, 0, 0);
    a[0] = 9;
    H(a, 0x54) = 0;
    H(a, 0x58) = 0;
    a[0xBF] = 0;
    a[0x5F] = 0;
    a[0x2B] = 0;
    a[4]++;
    switch (a[3]) {
    case 0:
        H(a, 0x56) = 0x80;
        H(a, 0x80) = 0x50;
        H(a, 0x82) = 0xA0;
        break;
    case 1:
        H(a, 0x56) = 0xC00;
        H(a, 0x80) = 0x8C;
        H(a, 0x82) = 0x118;
        break;
    case 2:
        H(a, 0x56) = 0x800;
        H(a, 0x80) = 0x50;
        H(a, 0x82) = 0xA0;
        break;
    case 3:
        H(a, 0x56) = 0x200;
        H(a, 0x80) = 0x50;
        H(a, 0x82) = 0xA0;
        break;
    case 4:
        H(a, 0x80) = 0x50;
        H(a, 0x56) = 0;
        H(a, 0x82) = 0xA0;
        f_SetActorPartModel(P_7be1(a, 0xC4), 0x13, 0xF);
        f_StartActorSkeletalAnimation(a, D_8014D014, 0x15);
        D_800BF868 = a;
        break;
    case 5:
        H(a, 0x56) = 0x100;
        H(a, 0x80) = 0x50;
        H(a, 0x82) = 0xA0;
        break;
    }
    H(a, 0x84) = 0x88;
    H(a, 0x86) = 0xA6;
}
/* Shared multipart lifecycle for six Donglin quest-NPC roles selected by reward_type 0 through 5. It
 * initializes model 0x0F, configures role-specific bounds and presentation, dispatches the guide, fruit, Rock
 * Crab, and Snow Firefly state machines, and destroys retired instances. */
void f_UpdateDonglinMultiRoleQuestNpcActor(u8 *a)
{
    u8 *g;

    switch (a[4]) {
    case 0:
        DongCase0(a);
        break;
    case 1:
        f_TestAndQueueActorForRender(a);
        f_AdvanceActorAnimationAndStoreCompletion(a);
        switch (a[3]) {
        case 0:
            f_UpdateDonglinStoryGuideQuestRole(a);
            break;
        case 1:
            switch (a[5]) {
            case 0:
                g = (u8 *)&g_GameState;
                if (!(g[0x1AD] & 2) && g[0x62] != 0xFF) {
                    a[5] = 1;
                } else {
                    a[5] = 2;
                }
                break;
            case 1:
                f_RunDonglinGrappleGuideIntroSequence(a);
                break;
            case 2:
                f_RunDonglinGrappleGuideFollowupDialogue(a);
                break;
            }
            break;
        case 2:
            switch (a[6]) {
            case 0:
                if (a[0x2B] == 3) {
                    a[6]++;
                    f_BeginScriptedInteractionAudio(1, 2);
                }
                break;
            case 1:
                a[6]++;
                if (g_EventStrangeFruit == 0) {
                    f_InitializeActorScript(a, D_8014D014, g_StrangeFruitQuestStartScript);
                } else {
                    f_InitializeActorScript(a, D_8014D014, g_StrangeFruitQuestFollowupScript);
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
        case 3:
            switch (a[6]) {
            case 0:
                if (a[0x2B] == 3) {
                    a[6]++;
                    f_BeginScriptedInteractionAudio(1, 2);
                }
                break;
            case 1:
                a[6]++;
                if (g_EventNormalFruit == 0) {
                    f_InitializeActorScript(a, D_8014D014, g_NormalFruitQuestStartScript);
                } else {
                    f_InitializeActorScript(a, D_8014D014, g_NormalFruitQuestFollowupScript);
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
        case 4:
            f_UpdateRockCrabQuestNpcRole(a);
            break;
        case 5:
            f_UpdateSnowFireflyQuestNpcRole(a);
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

/* One-shot actor-script callback that restores the previous camera mode and returns true. */
s32 f_RestoreQuestNpcCameraScriptCallback(void) {
    f_RestorePreviousCameraMode();
    return 1;
}

/* Positions the active script actor at fixed X 0x2738, 200 units behind Tomba on Z, preserves Tomba Y,
 * selects script-actor mode three, and returns true. */
s32 f_SetRockCrabNpcRightInteractionPosition(void *a0)
{
    S13AE38 v;
    u8 *e;

    v.a = 0x2738;
    e = g_Tomba;
    v.b = *(s16 *)(e + 0x32) - 0xC8;
    v.c = *(s16 *)(e + 0x36);
    f_SetScriptActorInteractionOffset(a0, 1, &v);
    f_SetCurrentScriptActorMode(3);
    return 1;
}

/* Positions the active script actor at fixed X 0x25A8, 200 units behind Tomba on Z, preserves Tomba Y,
 * selects script-actor mode three, and returns true. */
s32 f_SetRockCrabNpcLeftInteractionPosition(void *a0)
{
    S13AE38 v;
    u8 *e;

    v.a = 0x25A8;
    e = g_Tomba;
    v.b = *(s16 *)(e + 0x32) - 0xC8;
    v.c = *(s16 *)(e + 0x36);
    f_SetScriptActorInteractionOffset(a0, 1, &v);
    f_SetCurrentScriptActorMode(3);
    return 1;
}

/* Returns whether byte +0x03 of the current script actor is zero. */
s32 f_IsCurrentScriptActorSubtypeZero(void) {
    return M2C_FIELD(*(void **)0x1F800214, u8 *, 3) == 0;
}

void f_UpdateRockCrabItemPickupActor();
/* Allocates the temporary Rock Crab pickup actor used by the handoff, selects reward_type two, marks it
 * linked, removes inventory item 0x31 when the event is still active, and returns whether allocation
 * succeeded. */
s32 f_SpawnRockCrabHandoffActor(void *a0)
{
    u8 *r = f_AllocateActor(a0, 3, 3, 0x3F);

    if (r) {
        *(void **)(r + 0x1C) = f_UpdateRockCrabItemPickupActor;
        r[3] = 2;
        r[0x28] |= 0x80;
        if (g_EventUseRockCrabsForBalance != 0xFF) {
            f_RemoveItemWithMessage(0x31, 1);
        }
        return 1;
    }
    return 0;
}

/* Releases the current NPC parts, initializes multipart model 0x0D and its associated resources, starts
 * skeletal animation zero, and returns true. */
s32 f_SwapRockCrabQuestNpcPresentation(u8 *p)
{
    s8 **t;

    f_ReleaseActorModelParts(p);
    t = g_FileTable;
    f_InitializeMultiPartActorModel(p, 0xD, (s32)t[0x3C / 4], D_80142028);
    *(s32 *)(p + 0x3C) = (s32)t[0x80 / 4];
    *(void **)(p + 0x7C) = D_8014D798;
    f_StartActorSkeletalAnimation(p, D_8014D798, 0);
    return 1;
}

/* Moves the current script actor toward fixed Rock Crab scene coordinates in mode three, then waits until the
 * linked scratch actor's subtype byte reaches zero. */
s32 f_MoveRockCrabScriptActorToScenePosition(u8 *a)
{
    HV v;
    u8 *g = g_CurrentScriptActor_s8Array;

    switch (a[0x78]) {
    default:
        return 0;
    case 0:
        v.x = 0x34E8;
        v.y = -0x1E46;
        v.z = 0x7530;
        f_SetScriptActorInteractionOffset(a, 1, &v);
        f_SetCurrentScriptActorMode(3);
        a[0x78]++;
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
s32 func_8013B148(void) {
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
    f_SetActorPartModel(M2C_FIELD(arg0, s32 *, 0xD0), 0xF, 0xD);
    return 1;
}

/* Sets multipart slot 0x0F to model 0x04 and returns true. */
s32 f_SetDonglinQuestNpcPartModel4(void *arg0) {
    f_SetActorPartModel(M2C_FIELD(arg0, s32 *, 0xD0), 0xF, 4);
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
    M2C_FIELD(arg0, s8 *, 0xBF) = 0;
    M2C_FIELD(arg0, u8 *, 0x5F) = temp_s1;
    f_SpawnDonglinSnowFireflyActor(0, 0, arg0);
    return 1;
}

/* Sets quest-NPC byte +0xBF to one and returns true. */
s32 f_SetDonglinQuestNpcPresentationFlag(void *arg0) {
    M2C_FIELD(arg0, s8 *, 0xBF) = 1;
    return 1;
}

extern u8 D_8014CA58[];
/* Spawns a class-2/subclass-3/variant-0x10 interior quest object, assigns the Donglin interior-object
 * lifecycle and reward_type 0x0C, then returns true. */
s32 f_SpawnLightCuttingBoxQuestObject(void *a0)
{
    u8 *r = f_AllocateActor(a0, 2, 3, 0x10);

    if (r) {
        *(void **)(r + 0x1C) = f_UpdateDonglinInteriorQuestObjectActor;
        r[3] = 0xC;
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

extern s8 D_800BFA20_s8;
/* Grants item 0x50 with its native message, runs the associated inventory helper, advances
 * LightCuttingBoxCutscene to ten, and returns true. */
s32 f_GrantSnowFireflyBoxItem(void) {
    f_AddItemWithMessage(0x50, 1);
    func_8004B2E8();
    D_800BFA20_s8 = 0xA;
    return 1;
}

extern u8 g_PigBallMinifiedPig;
#define UH(p,o) (*(u16 *)((u8 *)(p) + (o)))
void func_8013B438(u8 *a) {
    s32 s = a[4];
    switch (s) {
    case 0:
        a[4] = 1;
        W_bd21(a,0x3C) = g_FileTableEntry10;
        a[0xD] = 0;
        H(a,0x5A) = 0;
        a[0xB] = 0x10;
        a[8] = 0;
        H(a,0x5C) = 0;
        a[0x5E] = 1;
        a[3] = 4;
        f_StartActorTimedFrameSequence(a, D_8014CEF0, 0xA);
        a[0x47] = 0;
        f_ResolveActorAreaPlanePosition(a);
        H(a,0x80) = 0x1E;
        H(a,0x82) = 0x3C;
        H(a,0x84) = 0x3C;
        H(a,0x86) = 0x5A;
        a[0] = 1;
        H(a,0x4A) = 0;
        a[5] = 1;
        a[6] = 2;
        H(a,0x60) = 0;
        H(a,0x64) = H(a,0x32);
        break;
    case 1:
        f_AdvanceActorTimedFrameSequence(a);
        f_ResolveActorAreaPlanePosition(a);
        H(a,0x32) = UH(a,0x64) + (rsin(H(a,0x4A)) >> 6);
        H(a,0x4A) += 0x40;
        f_TestAndQueueActorForRender(a);
        switch (H(a,0x60)) {
        case 0:
            if (a[1] == 0) {
                H(a,0x60)++;
                H(a,0x62) = 0x5A;
            }
            break;
        case 1:
            if (a[1] != 0) {
                H(a,0x60) = 0;
            } else if (--H(a,0x62) < 0) {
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

void func_8013B438();
s32 func_8013B668(u8 *a) {
    u8 *g = (u8 *)&g_GameState;
    u8 *e;

    if (g[0xC6] & 0x10) {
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
    M2C_FIELD(e, void **, 0x1C) = func_8013B438;
    M2C_FIELD(e, s16 *, 0x2E) = M2C_FIELD(a, s16 *, 0x2E);
    M2C_FIELD(e, s16 *, 0x32) = M2C_FIELD(a, s16 *, 0x32);
    M2C_FIELD(e, s16 *, 0x36) = M2C_FIELD(a, s16 *, 0x36);
    e[0x2A] = a[0x2A];
    g[0x164] = 1;
    f_SpawnTransientEffectAtFixedPosition(0x30, e + 0x2C, -0xA);
    f_PlaySoundEffect(0x37, 0x20, 0);
    return 1;
}

s32 func_8013B738(u8 *a, u8 *b, s32 f)
{
    s16 dx, dz, dy;
    s32 d;

    f &= 1;
    dx = *(s16 *)(b + 2) - *(s16 *)(a + 0x2E);
    dz = *(s16 *)(b + 0xA) - *(s16 *)(a + 0x36);
    if (f) {
        dy = *(s16 *)(b + 6) - *(s16 *)(a + 0x32);
    } else {
        dy = 0;
    }
    d = SquareRoot0(dx * dx + dz * dz + dy * dy);
    if (d >= 0x800) {
        return 8;
    }
    return d >> 8;
}

void func_8013B7DC(u8 *p)
{
    u16 cz = g_TombaZ_s8Array;
    u16 cx = g_TombaX_s8Array;
    s16 dz = cz - *(u16 *)(p + 0x36);
    s16 dx = cx - *(u16 *)(p + 0x2E);
    s32 a = ratan2(-dz, dx);

    f_TestWrappedAngleSide(a & 0xFFF, *(s16 *)(p + 0x60), 0);
}

s32 func_8013B844(u8 *a, u8 *b)
{
    s16 dx = *(s16 *)(b + 2) - *(s16 *)(a + 0x2E);
    s16 dy = *(s16 *)(b + 6) - *(s16 *)(a + 0x32);
    s16 dz = *(s16 *)(b + 0xA) - *(s16 *)(a + 0x36);
    s32 c = rcos(-*(s16 *)(a + 0x60));
    return ratan2(dy, (c * dx + rsin(-*(s16 *)(a + 0x60)) * dz) >> 12) & 0xFFF;
}

void func_8013B8F4(u8 *a, s16 ang, s16 spd)
{
    s32 s = rsin(ang);
    s32 c = (s16)rcos(ang) >> 4;
    s32 x = c * *(s16 *)(a + 0x48);
    s32 z = c * *(s16 *)(a + 0x4C);

    s32 px = spd * x;
    s32 py = spd * ((s >> 4) << 8);
    s32 pz = spd * z;

    *(s32 *)(a + 0x30) += py;
    *(s32 *)(a + 0x2C) += px;
    *(s32 *)(a + 0x34) += pz;
}

s32 func_8013B9C0(u8 *a, u8 *b)
{
    s16 dx = *(s16 *)(b + 2) - *(s16 *)(a + 0x2E);
    s16 dy = *(s16 *)(b + 6) - *(s16 *)(a + 0x32);
    s16 dz = *(s16 *)(b + 0xA) - *(s16 *)(a + 0x36);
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
extern void *g_UiPrimitiveCursor_voidPtr;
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
extern void *g_UiPrimitiveCursor_voidPtr;
#define T2_rtpt() __asm__ volatile(".word 0x4A280030")
#define T2_nclip() __asm__ volatile(".word 0x4B400006")
#define T2_stflg(r0) __asm__ volatile("cfc2 $12, $31;" "nop;" "sw $12, 0( %0 )" : : "r"(r0) : "$12", "memory")
#define T2_stopz(r0) __asm__ volatile("swc2 $24, 0( %0 )" : : "r"(r0) : "memory")
#define T2_stotz(r0) __asm__ volatile("swc2 $7, 0( %0 )" : : "r"(r0) : "memory")
#define T2_stsz1(r0) __asm__ volatile("swc2 $17, 0( %0 )" : : "r"(r0) : "memory")
#define T2_stsz2(r0) __asm__ volatile("swc2 $18, 0( %0 )" : : "r"(r0) : "memory")
#define T2_stsz3(r0) __asm__ volatile("swc2 $19, 0( %0 )" : : "r"(r0) : "memory")
extern void *g_UiPrimitiveCursor_voidPtr;
u32 *func_8013BA44(u32 *f, u32 *ot, s32 n)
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
u32 *func_8013BD40(u32 *f, u32 *ot, s32 n)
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
                        mode = c >> 24;
                        if ((mode & 4) && g_ContactAngle != 0) {
                            goto next;
                        }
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
    next:
        f += 11;
    }
    g_UiPrimitiveCursor_voidPtr = p;
    return f;
}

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
extern s32 D_1F800084_s32;
#define T2_lddp(r0) __asm__ volatile("mtc2 %0, $8" : : "r"(r0))
#define T2_ldrgb(r0) __asm__ volatile("mtc2 %0, $6" : : "r"(r0))
#define T2_dpcs() __asm__ volatile("nop; nop; .word 0x4A780010")
#define T2_strgb(r0) __asm__ volatile("swc2 $22, 0( %0 )" : : "r"(r0) : "memory")
u32 *func_8013C0D8(u32 *f, u32 *ot, s32 n, s32 dp)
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
extern s32 D_1F800090;
u32 *func_8013C5B4(u32 *f, u32 *ot, s32 n, s32 dp)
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
void func_8013CBA0(RECT16 *a) {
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
void func_8013CD34(u8 *a)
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
            func_8013C5B4(func_8013C0D8(m + 1, ot, w & 0xFFFF, 0), ot, w >> 16, 0);
        }
    } else {
        end = (u16 *)(a + 0x10 + a[6] * 2);
        tbl = *(u32 **)(a + 0xC);
        ot_f = g_RenderOrderingTables_u32Ptr;
        for (; i < end; i++) {
            m_f = tbl + *i;
            w_f = *m_f;
            m_f = func_8013BA44(m_f + 1, ot_f, w_f & 0xFF);
            w_f >>= 16;
            func_8013BD40(m_f, ot_f, w_f & 0xFF);
        }
    }
}

extern s32 D_1F800080_s32;
extern u16 D_8014A450;
u32 *func_8013CF00(u32 *f, u32 *ot, s32 n)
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
u32 *func_8013D1E4(u32 *f, u32 *ot, s32 n)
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
void func_8013D568(u32 *a0, void *a1)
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
        func_8013C5B4(func_8013C0D8(a0, a1, w & 0xFFFF, s0), a1, w >> 16, s0);
    } else {
        w = *s1;
        func_8013D1E4(func_8013CF00(a0, a1, w & 0xFFFF), a1, w >> 16);
    }
}

typedef struct {
    u8 x[8];
} S8;
extern S8 D_8014A428[];
void func_8013D668(void)
{
    u32 i;

    if (g_TimeStopped) {
        for (i = 0; i < 5; i++) {
            func_8013CBA0(&D_8014A428[i]);
        }
    }
}

void func_8013D6BC(s32 arg0) {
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
void func_8013DA8C(u8 *a, s32 *p0, s32 *p1, s32 *p2);
void func_8013D6D8(u8 *a)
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
        D_8014CE68 = func_8013E0F4((s16)(c0->tx / 640), (s16)(c0->tz / 640));
    } else {
        D_8014CE68 = func_8013E0F4((s16)(g_TombaX / 640), (s16)(g_TombaZ / 640));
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
    func_8013DA8C(a, &p[0], &p[2], &p[4]);
}

#define GH(p, o) (*(s16 *)((u8 *)(p) + (o)))
typedef struct { u8 pad[0x10]; u16 cells[1]; } A00CellList;
static inline void tri_span(u8 *a, s32 y, s32 l, s32 r) {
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
            if (*p != -1 && (s16)func_8013E090(x, y) != 0) {
                u8 n = a[6];
                if (n < 0xFE) {
                    a[6] = n + 1;
                    ((A00CellList *)a)->cells[n] = *p;
                }
            }
            off = GH(a, 0xA);
            x++;
        }
    }
}
void func_8013DA8C(u8 *a, s32 *p0, s32 *p1, s32 *p2) {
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

u32 func_8013E090(s32 x, u32 y)
{
    u32 v;

    if (y >= 0x34 || x < 0 || x >= 0x34) {
        v = 0;
    } else {
        v = D_8014CE6C_u8Ptr[y * 0x34 + x];
    }
    return v & (D_8014CE68 << 4);
}

s32 func_8013E0F4(s32 x, u32 y)
{
    if (y >= 0x34 || x < 0 || x >= 0x34) {
        return 0;
    }
    return D_8014CE6C_u8Ptr[y * 0x34 + x];
}

extern s8 *D_8014CE6C;
void func_8013E144(u8 *a)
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
void func_8013E180(u8 *a) {
    u8 *p = *(u8 **)(a + 0x10);
    TrailSet *q = (TrailSet *)(a + 0x2C);
    s32 i;
    u8 *src;

    switch (a[4]) {
    case 0:
        for (i = 0; i < 10; i++) {
            *(s32 *)&q->e[i].x = 0;
            q->e[i].z = 0;
            q->e[i].t = -1;
        }
        q->b0 = 0;
        q->b1 = 0;
        a[4] = 1;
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
        a[1] = p[1];
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

typedef struct { s16 x, y, z, w; } Seg4;
extern u8 D_8014C1B4[];
#define UH(p, o) (*(u16 *)((u8 *)(p) + (o)))
void func_8013E30C(u8 *a)
{
    u8 *o = *(u8 **)(a + 0x10);
    Seg4 *e;
    s32 i;
    s32 dx, dy, dz;

    switch (a[4]) {
    case 0:
        e = (Seg4 *)(a + 0x50);
        for (i = 0; i < 7; i++) {
            e->x = UH(o, 0x2E);
            e->y = UH(o, 0x32);
            e->z = UH(o, 0x36);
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
        e->x = UH(o, 0x2E);
        e->y = UH(o, 0x32);
        e->z = UH(o, 0x36);
        if (++e->w >= 7) {
            e->w -= 7;
        }
        break;
    case 2:
        switch (a[5]) {
        default:
        case 0:
            H(a, 0x4A) = -(rand() & 0xF) - 7;
            a[5] = 1;
            a[7] = 0;
        case 1:
            e = (Seg4 *)(a + 0x50);
            for (i = 0; i < 7; i++) {
                e->x += rcos(i << 9) >> 8;
                e->z += rsin(i << 9) >> 8;
                e->y += H(a, 0x4A);
                e++;
            }
            H(a, 0x4A) += 2;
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
void func_8013E5D8(u8 *a)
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
#define T2_rtpt4() __asm__ volatile("nop;nop;nop;nop;.word 0x4A280030;nop;nop;nop;nop")
#define T2_stsxy3_f3(r0) __asm__ volatile("addu $12,%0,$0;" "swc2 $12,8($12);" "swc2 $13,12($12);" "swc2 $14,16($12)" : : "r"(r0) : "$12", "$13", "$14", "$15", "memory")
void func_8013E738(u8 *a)
{
    Mat *m = &g_ScratchMatrix0_Mat_2;
    s32 s = H(a, 0x50);
    s16 c;
    u32 col;
    u32 *p;
    u32 *q;
    RingVec *v;
    s16 i;
    s32 flg;
    s32 otz;
    u32 *ot;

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
    for (i = 0; i < 7; i++, v += 2) {
        gte_ldv3(&v[0], &v[1], &v[2]);
        T2_rtpt4();
        gte_stflg(&flg);
        if (flg < 0) {
            continue;
        }
        T2_avsz3();
        T2_stotz(&otz);
        otz += H(a, 0x32);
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
        ot = &g_RenderOrderingTables_u32Ptr[otz];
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
void func_8013EC14(u8 *a) {
    P8 *p;
    s16 i;
    s16 r;
    u16 x, y, z;
    p = (P8 *)(a + 0x50);
    switch (a[4]) {
    case 0:
        x = UH_1ff1(0x2C);
        y = UH_1ff1(0x2E);
        z = UH_1ff1(0x30);
        SH(0x4E) = 7;
        for (i = 0; i < 7; i++, p++) {
            p->x = x + (rand() & 0x3FF) - 0x200;
            p->y = y + (rand() & 0x3FF) - 0x200;
            p->z = z + (rand() & 0x3FF) - 0x200;
            p->w = (rand() & 0x1FF) + 0x100;
        }
        *(s32 *)(a + 4) = 1;
        f_SpawnTransientEffectAtShortPosition(0x70D, a + 0x2C, 0);
    case 1:
        a[7] += rand() >> 10;
        r = f_TestEffectVisibility(a);
        if ((s8)a[7] < 0) {
            a[7] += 0x80;
            break;
        }
        if ((SW(0x34) = SW(0x38)) == 0) {
            a[4] = 2;
            break;
        }
        if (r == 0) {
            f_ResolveEffectEightByteStreamPayload(a);
        }
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

extern u8 D_800A0B38[];
extern u8 D_8014C828[];
extern u8 D_8014C85C[];
void func_8013EDC0(u8 *a)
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
        *(u8 **)(a + 0x3C) = D_8014C828 + s[4] * 4;
        a[0x29] = D_8014C85C[s[4]];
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

typedef struct { u8 a, b, c, d; } Ent;
extern u8 *g_FileTableEntry12;
void func_8013EF60(u8 *a)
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

#define W(p, o) (*(s32 *)((u8 *)(p) + (o)))
typedef struct {
    u8 b[4];
} T2Bytes4;
typedef struct {
    s16 x, y, z;
} T2Vec3s;
extern T2Bytes4 D_8010A460;
extern s32 g_RenderOrderingTables;
void func_8013F14C(u8 *a)
{
    T2Bytes4 c;
    T2Vec3s pos, rot;
    s32 i = 0;
    u8 *e = a + 0x50;
    s32 ang;
    s32 r, sx, sz, k, o;

    c = D_8010A460;
    ang = H(a, 0x4C);
    do {
        r = e[i * 4 + 2] * 16;
        sx = rcos(ang) * e[i * 4 + 1];
        sz = rsin(ang) * e[i * 4 + 1];
        pos.x = U(a, 0x2C) + ((sx * r) >> 20);
        pos.z = U(a, 0x30) + ((sz * r) >> 20);
        pos.y = U(a, 0x2E) - ((rsin(r) * e[i * 4 + 0]) >> 10);
        k = i & 3;
        if (i & 1) {
            rot.x = -U(a, 0x48);
            rot.y = -U(a, 0x4A);
            rot.z = -U(a, 0x4C);
        } else {
            rot.x = U(a, 0x48);
            rot.y = U(a, 0x4A);
            rot.z = U(a, 0x4C);
        }
        f_SetEffectRenderTransform(&pos, &c, &rot);
        if (k == 0) {
            f_DrawModelPrimitiveStreamForCurrentArea(W(a, 0x3C), g_RenderOrderingTables, 0);
        } else if (k == 1) {
            f_DrawModelPrimitiveStreamForCurrentArea(W(a, 0x34), g_RenderOrderingTables, 0);
        } else {
            f_DrawModelPrimitiveStreamForCurrentArea(W(a, 0x38), g_RenderOrderingTables, 0);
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
    u8 *g = g_Tomba;
    s32 v;
    s32 w;
    s32 k;

    switch (a[4]) {
    case 0:
        *(s16 *)(a + 4) = 1;
        a[0x29] = 0;
        *(s32 *)(a + 0x58) = g[0x147];
        *(s16 *)(a + 0x4E) = 0;
        *(u8 **)(a + 0x3C) = D_8014C7D4;
        *(s16 *)(a + 0x32) = -0x14;
    case 1:
        if (g[0x181] == 0) {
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
        *(s16 *)(a + 0x2C) += (*(s16 *)(g + 0x98) * 15) >> 11;
        *(s16 *)(a + 0x2E) += (*(s16 *)(g + 0x9E) * 15) >> 11;
        *(s16 *)(a + 0x30) += (*(s16 *)(g + 0xA4) * 15) >> 11;
        *(s16 *)(a + 0x48) = 0;
        *(s16 *)(a + 0x4A) = *(s16 *)(g + 0x56);
        *(s16 *)(a + 0x4C) = 0;
        if (*(s32 *)(a + 0x58) != g[0x147]) {
            *(s32 *)(a + 0x58) = g[0x147];
            *(s16 *)(a + 0x4E) = 0;
        }
        {
            s16 t;
            s16 q;
            do {
                t = *(s16 *)(a + 0x4E) + ((__builtin_abs(*(s16 *)(g + 0x44)) - *(s16 *)(a + 0x4E)) >> 3);
            } while (0);
            q = t >> 9;
            q += 5;
            *(s16 *)(a + 0x4E) = t;
            *(s32 *)(a + 0x50) = ((q + 0x10) << 16) | (q | 0x1000);
        }
        w = __builtin_abs(*(s16 *)(g + 0x44));
        if (w > 0x1000) {
            w = 0;
        } else {
            w = 0x1000 - w;
        }
        *(s32 *)(a + 0x54) = w;
        a[1] = g[1];
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void func_8013F51C(u8 *a)
{
    s16 *q = (s16 *)(a + 0x50);

    switch (a[4]) {
    case 0:
        a[0x29] = 0;
        *(s32 *)(a + 0x48) = 0;
        *(s32 *)(a + 0x4C) = 0;
        *(s32 *)(a + 4) = 1;
        break;
    case 1:
        switch (a[5]) {
        case 0:
            *(s16 *)(a + 0x50) = 0x1000;
            q[1] = 0;
            q[2] = 0;
            a[5] = 1;
            break;
        case 1:
            if (*(s16 *)(a + 0x50) > 0) {
                *(s16 *)(a + 0x50) -= 0x199;
            }
            if (q[2] >= 0x80) {
                a[5] = 2;
            }
            break;
        case 2:
            if (*(s16 *)(a + 0x50) < 0x1000) {
                *(s16 *)(a + 0x50) += 0x199;
            } else {
                a[4] = 2;
            }
            break;
        }
        q[2] += 6;
        *(s16 *)(a + 0x4A) += 0x22;
        f_TestEffectVisibility(a);
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

#define W(p, o) M2C_FIELD(p, u32 *, o)
extern FlickerTbl D_8010A468;
void func_8013F658(u8 *a) {
    FlickerTbl t = D_8010A468;

    switch (a[4]) {
    case 0:
        a[4] = 1;
        W(a, 0x60) = 0x100;
        W(a, 0x64) = 0x200;
        W(a, 0x68) = 0x200;
        W(a, 0x6C) = 0x100;
        M2C_FIELD(a, s16 *, 0x32) = -200;
    case 1:
    case 2:
        W(a, 0x60) -= W(a, 0x60) >> 2;
        W(a, 0x64) -= W(a, 0x64) >> 2;
        W(a, 0x68) -= W(a, 0x68) >> 2;
        W(a, 0x6C) -= W(a, 0x6C) >> 2;
        if (W(a, 0x6C) < 9) {
            a[4] = 3;
        }
        if (++a[7] >= 6) {
            a[7] = 0;
        }
        W(a, 0x50) = (W(a, 0x60) * t.b[a[7]][0]) >> 4;
        W(a, 0x54) = (W(a, 0x64) * t.b[a[7]][1]) >> 4;
        W(a, 0x58) = (W(a, 0x68) * t.b[a[7]][2]) >> 4;
        W(a, 0x5C) = (W(a, 0x6C) * t.b[a[7]][3]) >> 4;
        a[1] = 1;
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

#define U32(p, o) M2C_FIELD(p, u32 *, o)
void func_8013F878(u8 *a) {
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
        goto common;
    case 2:
        v = U32(a, 0x58);
        a[1] = 1;
        if (v <= 0x1000) {
            U32(a, 0x58) = v + 0x111;
        } else {
            a[4] = 3;
        }
    common:
        if (g_FrameCounter_u16 & 1) {
            if ((U32(a, 0x5C) += 0x20) >= 0xC0) {
                U32(a, 0x5C) = 0;
            }
        }
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void func_8013F99C(u8 *a) {
    switch (a[4]) {
    case 0:
        W_d1fb(a, 4) = 1;
    case 1:
        switch (a[5]) {
        case 0:
            a[7] += 2;
            if (a[7] >= 0x10) {
                a[5]++;
            }
            break;
        case 1:
            if ((g_FrameCounter_u16 & 3) == 0) {
                a[7]++;
            }
            a[6]++;
            if (a[6] >= 0xF) {
                a[5]++;
            }
            break;
        case 2:
            a[7] += 4;
            if ((s8)a[7] < 0) {
                a[5]++;
            }
            break;
        default:
            a[4] = 2;
            break;
        }
        a[1] = 1;
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

extern s32 D_8014A544[];
#define LDV0(r0) __asm__ volatile("lwc2	$0, 0( %0 );" "lwc2	$1, 4( %0 )" : : "r"(r0))
void func_8013FAE4(u8 *a)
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
void func_8013FBD0(u8 *a)
{
    u8 *o = PP(a, 0x10);
    u8 *t;
    s32 lo;

    switch (a[4]) {
    case 0:
        PP(a, 0x40) = D_8014C818;
        PP(a, 0x50) = D_8014C7F8;
        W_d1fb(a, 0x54) = 0;
        a[4] = 1;
        W_d1fb(a, 0x34) = 0x05000300;
    case 1:
        if (o[4] >= 2) {
            a[4] = 2;
        }
        if (o[1] != 0) {
            a[1] = 1;
            t = PP(a, 0x40);
            PP(a, 0x3C) = t;
            if (t == 0) {
                PP(a, 0x40) = D_8014C818;
                PP(a, 0x3C) = D_8014C818;
            }
            lo = (rcos(W_d1fb(a, 0x54)) >> 5) + 0x300;
            W_d1fb(a, 0x34) = lo + (((rsin(W_d1fb(a, 0x54)) >> 5) + 0x500) << 16);
            W_d1fb(a, 0x54) += 0xCC;
        }
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void func_8013FCF0(void) {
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
void f_UpdateDonglinWaterRippleActor(u8 *a) {
    RiseMotion *m = (RiseMotion *)(a + 0x50);

    switch (a[4]) {
    case 0:
        m->pos = 20;
        a[4] = 1;
        m->vel = 10;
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

typedef struct { s32 a, b; } Pair9F44;
typedef struct { Pair9F44 e[14]; } Tbl9F44;
extern Tbl9F44 D_8010A3F0;
void func_8013FE78(u8 *a)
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

void func_8013FFAC(u8 *p) {
    s32 *d = D_1F800090_s32Array;
    s32 i;

    gte_ldfcdir(0, 0, 0);
    *d = 0;
    for (i = 0; i < 4; i++) {
        func_80031AC4(p + 0x2C, p + 0x50, p + 0x48);
        f_DrawPackedGouraudQuadStream(M2C_FIELD(p, s32 *, 0x3C), 0, M2C_FIELD(p, s16 *, 0x32), 0);
        M2C_FIELD(p, s16 *, 0x4E) += 0x400;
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
void func_80140088(u8 *a) {
    AreaSVec v;
    u8 *p;
    s32 r, k;

    p = M2C_FIELD(a, u8 **, 0x78);
    if (p == NULL) {
        p = D_8014A5E8;
    }
    f_SetEffectProjectionTransform(6);
    v.x = M2C_FIELD(a, s16 *, 0x2E);
    v.y = M2C_FIELD(a, s16 *, 0x32);
    v.z = M2C_FIELD(a, s16 *, 0x36);
    AREA_gte_ldv0(&v);
    if (f_ProjectEffectPointToScreenAndDepth(-10) == 0) {
        D_1F800088 = D_1F800084_s32;
        r = rand();
        k = D_8014A5E4;
        r &= 0x7FF;
        D_1F800090 = r;
        M2C_FIELD(a, u8 **, 0x78) = f_DrawProjectedSpriteDefinitionStream(p, k);
    }
}

typedef struct { s8 x, y, z; } Byte3;
extern Byte3 D_8010A464;
extern u8 D_8014C42C[];
void func_8014013C(u8 *a)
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
    func_80031D24(a + 0x2C, &c, a + 0x48);
    f_DrawPackedGouraudQuadStream(D_8014C42C, 0, -0x1E, *(s16 *)(s + 2));
}

extern u8 D_8014C6FC[];
void func_801401D8(u8 *a) {
    s32 *d;
    s32 t;

    d = &D_1F800090;
    gte_ldfcdir(0, 0, 0);
    t = M2C_FIELD(a, u16 *, 0x4A) + 0x400;
    *d = M2C_FIELD(a, s32 *, 0x58);
    M2C_FIELD(a, s16 *, 0x4A) = t;
    f_SetEffectRenderTransform(a + 0x2C, a + 0x50, a + 0x48);
    M2C_FIELD(a, s16 *, 0x4A) -= 0x400;
    f_DrawPackedGouraudQuadStream(D_8014C6FC, 0, -0x14, M2C_FIELD(a, s32 *, 0x5C));
    f_SetEffectRenderTransform(a + 0x2C, a + 0x50, a + 0x48);
    f_DrawPackedGouraudQuadStream(D_8014C6FC, 0, -0x14, M2C_FIELD(a, s32 *, 0x5C));
}

typedef struct { u8 b[4]; } B4;
extern B4 D_8010A480;
void func_801402B0(u8 *a)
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
        func_8002E680(z, t3, w, k);
        func_8002E680(t3, t, 0x808040, 0);
    }
}

void func_80140380(u8 *a) {
    switch (a[4]) {
    case 0:
        a[4] = 1;
        M2C_FIELD(a, s32 *, 0x50) = 0;
        M2C_FIELD(a, s16 *, 0x4E) = 0;
        M2C_FIELD(a, s16 *, 0x32) = -50;
    case 1:
        if (g_FrameCounter_u16 & 1) {
            if (++M2C_FIELD(a, s16 *, 0x4E) == 25) {
                g_EventMythicalTowerOfWisdom = 2;
                a[4] = 2;
            }
        }
        a[1] = 1;
        break;
    case 2:
        M2C_FIELD(a, u32 *, 0x50) += 0xCC;
        if (M2C_FIELD(a, u32 *, 0x50) >= 0x1000) {
            a[4] = 3;
        }
        a[1] = 1;
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void func_8014046C(u8 *p)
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
void func_801404DC(s16 kind, s16 idx)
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

void func_801406A4(s32 i)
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
    u8 *t = g_Tomba;
    u8 *o = *(u8 **)(a + 0x10);
    u8 *n;
    s16 *v;
    u8 *src;

    switch (a[5]) {
    case 0:
        a[0] = 2;
        a[5]++;
    case 1:
        f_PositionActorFromModelParts(a, 0, *(s32 *)(t + 0xDC), *(s32 *)(t + 0xD0), 0);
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
                *(void **)(n + 0x1C) = f_UpdateDonglinSnowFireflyPickup;
                n[0x5E] = 1;
                n[3] = 0;
                *(s16 *)(n + 0x2E) = *(u16 *)(src + 2);
                *(s16 *)(n + 0x32) = *(u16 *)(src + 6);
                *(s16 *)(n + 0x36) = *(u16 *)(src + 0xA);
                n[0x2A] = g_Tomba_zone;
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
void f_UpdateCapturedSnowFireflyMotion(u8 *a)
{
    switch (a[5]) {

    case 0:
        a[5]++;
        {
            u8 r = g_FrameCounter_u8;
            H(a, 0x4E) = 0;
            H(a, 0x4A) = -4;
            H(a, 0x40) = 0;
            a[0x46] = r & 1;
        }
    case 1:
        f_ResolveActorAreaPlanePosition(a);
        f_ApplyAreaPlaneDirectionToActor(a);
        H(a, 0x32) += H(a, 0x4A);
        H(a, 0x44) = rsin(H(a, 0x4E));
        {

            s32 z;
            H(a, 0x4E) += 0x40;
            *(s32 *)(a + 0x2C) += H(a, 0x48) * H(a, 0x44);
            *(s32 *)(a + 0x34) += H(a, 0x4C) * H(a, 0x44);
        }
        if (a[0x46] == 0) {
            *(s32 *)(a + 0x2C) += H(a, 0x48) << 10;
            *(s32 *)(a + 0x34) += H(a, 0x4C) << 10;
        } else {
            *(s32 *)(a + 0x2C) -= H(a, 0x48) << 10;
            *(s32 *)(a + 0x34) -= H(a, 0x4C) << 10;
        }
        f_ResolveActorFacingTerrainContact(a, H(a, 0x80), 0);
        H(a, 0x40)++;
        break;
    }
    if (a[1] == 0 && H(a, 0x40) > 0x96) {
        a[4] = 3;
        D_800BF85C = 0;
    }
}

void func_80140088();
/* Snow Firefly pickup lifecycle. Collection increments FirefliesCaughtInDonglin, starts Collect Snow
 * Fireflies (event 0x6D), grants item 0x75, and retires the actor.\n\nEvent ownership atlas: starts 0x6D
 * Collect Snow Fireflies. */
void f_UpdateDonglinSnowFireflyPickup(u8 *a) {
    u8 *st;
    s32 s;

    s = a[4];
    switch (s) {
    case 0:
        a[0xB] = 0x16;
        W_d1fb(a, 0x7C) = (s32)func_80140088;
        a[0xD] = 1;
        a[0] = 1;
        W_d1fb(a, 0x78) = 0;
        H(a, 0x80) = 0x28;
        H(a, 0x82) = 0x50;
        H(a, 0x84) = 0x28;
        H(a, 0x86) = 0x50;
        a[4]++;
        break;
    case 1:
        if (D_800BFA20 < 6) {
            f_TestAndQueueActorForRender(a);
            switch (a[0x5E]) {
            case 0:
                f_UpdateSnowFireflyEmitterAttachment(a);
                break;
            case 1:
                f_UpdateReleasedSnowFireflyMotion(a);
                break;
            case 2:
                f_UpdateCapturedSnowFireflyMotion(a);
                break;
            }
        } else {
            a[4] = 3;
        }
        break;
    case 2:
        f_TestAndQueueActorForRender(a);
        switch (a[5]) {
        case 2:
            a[5] = 3;
            break;
        case 3:
            if (g_Tomba_health != 0) {
                st = (u8 *)&g_GameState;
                D_800BF85C = 0;
                st[0x19E]++;
                f_StartEvent(0x6D);
                f_AddItemWithMessage(0x75, 1);
                a[4] = 3;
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
        f_DestroyActor(a);
        break;
    }
}

void f_UpdateDonglinSnowFireflyPickup();
/* Allocates a Snow Firefly actor and selects linked-emitter, released-flight, or collectible behavior.
 * Collectible mode enforces area, active-instance, and per-region/combined catch-count limits before
 * spawning. */
u8 *f_SpawnDonglinSnowFireflyActor(u8 *a, s32 b, s32 c)
{
    u8 *p;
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
        *(void **)(p + 0x1C) = f_UpdateDonglinSnowFireflyPickup;
        p[0x5E] = b;
        p[3] = c;
        if (b == 0) {
            *(s32 *)(p + 0x10) = c;
        } else {
            *(s16 *)(p + 0x2E) = *(s16 *)(a + 2);
            *(s16 *)(p + 0x32) = *(s16 *)(a + 6);
            *(s16 *)(p + 0x36) = *(s16 *)(a + 0xA);
            p[0x2A] = g_Tomba_zone;
        }
    }
    return p;
}

extern s16 g_Tomba_health;
void func_80141134(void *arg0) {
    if (g_Tomba_health != 0) {
        D_800BF85C = 0;
        g_GameState.pad1[0x19D] += 1;
        f_StartEvent(0x6D, &g_GameState);
        f_AddItemWithMessage(0x75, 1);
        M2C_FIELD(arg0, s8 *, 4) = 3;
    }
}

extern u8 D_800BFA49;
extern u8 D_800BFA4A;
void func_80141480(u8 *a);
u8 *func_80141198(u8 *a) {
    s32 pos[3];
    s32 k;
    s32 r;
    u8 *p;

    H(pos, 2) = 0x332C;
    H(pos, 6) = -0x52C;
    H(pos, 10) = 0x1A40;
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
        p = f_AllocateActor(a, 0, 2, 0x50);
    } else {
        p = f_AllocateActor(a, 0, 5, 3);
    }
    if (p != 0) {
        W_d1fb(p, 0x1C) = (s32)func_80141480;
        p[3] = k;
        UH(p, 0x2E) = UH(pos, 2);
        UH(p, 0x32) = UH(pos, 6);
        UH(p, 0x36) = UH(pos, 10);
    }
    return p;
}

#define SH(o) (*(s16 *)(a + (o)))
#define SW(o) (*(s32 *)(a + (o)))
void func_80141304(u8 *a) {
    a[0xB] = 0x10;
    a[0xD] = 0;
    SH(0x5C) = 0;
    SH(0x5A) = 0;
    a[0x47] = 0;
    a[4]++;
    a[8] = 0xF0;
    switch (a[3]) {
    case 0:
        SW(0x3C) = g_FileTableEntry10;
        f_StartActorTimedFrameSequence(a, D_8014CEF0, 4);
        SH(0x80) = 0x20;
        SH(0x82) = 0x40;
        SH(0x84) = 0x20;
        SH(0x86) = 0x40;
        break;
    case 1:
        SW(0x3C) = (s32)g_FileTable[0];
        f_StartActorTimedFrameSequence(a, D_80017334, 0);
        SH(0x80) = 0x20;
        SH(0x82) = 0x40;
        SH(0x84) = 0x20;
        SH(0x86) = 0x40;
        break;
    case 2:
        SW(0x3C) = (s32)g_FileTable[0];
        f_StartActorTimedFrameSequence(a, D_80017334, 1);
        SH(0x80) = 0x20;
        SH(0x82) = 0x40;
        SH(0x84) = 0x40;
        SH(0x86) = 0x80;
        a[0x5E] = 0x64;
        SH(0x5C) = 0x2B1F;
        break;
    case 3:
        SW(0x3C) = (s32)g_FileTable[0];
        f_StartActorTimedFrameSequence(a, D_80017334, 1);
        SH(0x80) = 0x20;
        SH(0x82) = 0x40;
        SH(0x84) = 0x40;
        SH(0x86) = 0x80;
        SH(0x5C) = 0x2A5F;
        a[0x5E] = 0xC8;
        break;
    }
}

/* func_80141770, inlined */
static inline void inl_80141770(void *arg0)
{
    f_AddItemWithMessage(0x3D, 1);
    f_DespawnGrabbedItem(arg0);
    M2C_FIELD(arg0, s8 *, 4) = 3;
    g_GameState.pad1[0x1D8] |= 2;
}
/* func_801417C4, inlined */
static inline void inl_801417C4(u8 *p)
{
    u8 *g;

    switch (p[6]) {
    case 0:
        p[6]++;
        p[7] = 0;
    case 1:
        if (f_GrantPickupAP(p, p[0x5E])) {
            g = (u8 *)&g_GameState;
            p[4] = 3;
            g[0x1DA]++;
        }
        break;
    }
}
/* func_8014183C, inlined */
static inline void inl_8014183C(u8 *p)
{
    switch (p[6]) {
    case 0:
        p[6]++;
        p[7] = 0;
    case 1:
        if (f_GrantPickupHealth(p, 1)) {
            p[4] = 3;
        }
        break;
    }
}
void func_80141480(u8 *a)
{
    switch (a[4]) {
    case 0:
        func_80141304(a);
        break;
    case 1:
        switch (a[5]) {
        case 0:
            *(s16 *)(a + 0x4A) = -0x4000;
            *(s16 *)(a + 0x50) = 0x280;
            a[5] = 1;
            *(s16 *)(a + 0x60) = 0x4000;
            a[0] = 1;
            break;
        case 1:
            *(s32 *)(a + 0x30) += *(s16 *)(a + 0x4A) << 8;
            *(s16 *)(a + 0x4A) += *(u16 *)(a + 0x50);
            if (*(s16 *)(a + 0x4A) > 0) {
                *(s16 *)(a + 0x4E) = 0;
                a[5]++;
            }
            break;
        case 2:
            *(s16 *)(a + 0x4E) += 0x200;
            if (*(s16 *)(a + 0x4E) >= 0x1000) {
                a[5]++;
            }
            break;
        case 3:
            *(s32 *)(a + 0x30) += *(s16 *)(a + 0x4A) << 8;
            *(s16 *)(a + 0x4A) += *(u16 *)(a + 0x50);
            if (*(s16 *)(a + 0x60) < *(s16 *)(a + 0x4A)) {
                a[4] = 3;
                f_SpawnTransientEffectAtFixedPosition(8, a + 0x2C, -0x20);
            }
            break;
        }
        if (f_TestAndQueueActorForRender(a) != 0) {
            f_AdvanceActorTimedFrameSequence(a);
        }
        break;
    case 2:
        switch (a[3]) {
        case 0:
            switch (a[5]) {
            case 1:
                if (f_TestAndQueueActorForRender(a) != 0) {
                    f_AdvanceActorTimedFrameSequence(a);
                }
                break;
            case 2:
            case 3:
                inl_80141770(a);
                break;
            }
            break;
        case 2:
        case 3:
            inl_801417C4(a);
            break;
        case 1:
            inl_8014183C(a);
            break;
        }
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void func_80141770(void *arg0) {
    f_AddItemWithMessage(0x3D, 1);
    f_DespawnGrabbedItem(arg0);
    M2C_FIELD(arg0, s8 *, 4) = 3;
    g_GameState.pad1[0x1D8] |= 2;
}

void func_801417C4(u8 *p)
{
    u8 *g;

    switch (p[6]) {
    case 0:
        p[6]++;
        p[7] = 0;
    case 1:
        if (f_GrantPickupAP(p, p[0x5E])) {
            g = (u8 *)&g_GameState;
            p[4] = 3;
            g[0x1DA]++;
        }
        break;
    }
}

void func_8014183C(u8 *p)
{
    switch (p[6]) {
    case 0:
        p[6]++;
        p[7] = 0;
    case 1:
        if (f_GrantPickupHealth(p, 1)) {
            p[4] = 3;
        }
        break;
    }
}

extern u8 *g_FileTableEntry11;
extern s16 D_1F8000F0;
extern s16 g_CameraYaw_s16;
void func_8014189C(u8 *a)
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
#define U_0cc7(p, o) (*(u16 *)((p) + (o)))
extern T2Sprt16b *g_UiPrimitiveCursor_T2Sprt16bPtr;
void f_UpdatePotatoBugQuestNpcActor(u8 *a)
{
    s32 w2 = a[0x10] * 2;
    u16 sy = U_0cc7(a, 0x2A);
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
    sx = U_0cc7(a, 0x28);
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
            p->clut = U_0cc7(a, 6) + ((t & 0xF00) >> 2);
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
    SetDrawMode(p, 0, 0, U_0cc7(a, 4), 0);
    p->tag = (u32)start | 0x02000000;
    *(T2Sprt16b **)&g_RenderOrderingTables_u32Ptr[0x7FF] = p;
    { u32 *q = (u32 *)p + 3; g_UiPrimitiveCursor_T2Sprt16bPtr = (T2Sprt16b *)q; }
}
