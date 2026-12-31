#include "common.h"
#include "game.h"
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

void func_8010A514(u8 *a, u8 *b) {
    s32 t, u;

    if (g_ScriptedInteractionMode_u8 != 0 || g_SceneState_s8Array[5] != 0) {
        return;
    }
    if (M2C_FIELD(a, s16 *, 0x17E) & 0x8200) {
        if (f_TestActorCylinderOverlapWithRadius(a, b, 0x20) != 0) {
            if (!(a[0] & 4)) {
                t = (rcos(g_ContactAngle_s32 + 0x800) * (M2C_FIELD(a, s16 *, 0x80) + 0x20)) >> 12;
                u = rsin(g_ContactAngle_s32 + 0x800) * (M2C_FIELD(a, s16 *, 0x80) + 0x20);
                M2C_FIELD(a, s16 *, 0x2E) = M2C_FIELD(b, s16 *, 0x2E) + t;
                M2C_FIELD(a, s16 *, 0x36) = M2C_FIELD(b, s16 *, 0x36) - (u >> 12);
            }
            M2C_FIELD(a, s8 *, 0x5F) = f_TestWrappedAngleSide((s16)(*(u16 *)&g_ContactAngle_s32 + 0x800), M2C_FIELD(a, s16 *, 0x140), 1) + 2;
        }
    } else if (f_TestActorCylinderOverlap(a, b) != 0) {
        b[0x29] = 1;
        g_ScriptedInteractionMode_u8 = 2;
        g_SceneState_s8Array[0x39] = 1;
    }
}

#define F16(p, o) M2C_FIELD(p, s16 *, o)
#define FU16(p, o) M2C_FIELD(p, u16 *, o)
extern s8 D_800BF80D;
extern u8 g_ActorLoopCount;
#define F16(p, o) M2C_FIELD(p, s16 *, o)
#define FU16(p, o) M2C_FIELD(p, u16 *, o)
extern u8 g_ActorLoopCount;
void func_8010A668(u8 *a, u8 *b) {
    u8 *q = a + 0x60;
    u32 k;
    s32 s;
    s32 c;

    if (g_ScriptedInteractionMode_u8 != 0) {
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
s32 func_8010A834(u8 *a, u8 *b) {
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
s32 func_8010A9A8(u8 *a, u8 *b, u8 *c) {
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
    g_ContactAngle_s32 = ang;
    if (s < k) {
        if (!(a[0] & 4)) {
                        e = (rcos(ang) * (F16(a, 0x80) + F16(b, 0x80))) >> 12;
                        t = rsin(g_ContactAngle_s32) * (F16(a, 0x80) + F16(b, 0x80));
                        F16(a, 0x2E) = FU16(c, 0x2C) + e;
            F16(a, 0x36) = FU16(c, 0x34) - (t >> 12);
        }
        a[0x5F] = f_TestWrappedAngleSide((s16)g_ContactAngle_s32, F16(a, 0x140), 1) + 2;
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
extern s16 D_1F80018C;
extern s16 D_1F80018E;
extern u16 D_1F80008C;
void func_8010AC8C(u8 *a, u8 *b)
{
    s16 ang;
    s32 d;
    s32 k;
    s16 t;

    if (!(*(u16 *)(a + 0x17E) & 0x200) && f_TestActorCylinderOverlapWithRadius(a, b, *(s16 *)(b + 0x80) * 4) != 0) {
        ang = g_ContactAngle_u16 + 0x800;
        b[0x2B] = 1;
        if (g_ScriptedInteractionMode_u8 == 0) {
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

extern u8 g_SceneState_u8Array[];
extern u16 D_800BF812;
extern u8 g_CameraState_u8Array[];
extern u8 g_Camera[];
void func_8010AEA8(p)
u8 *p;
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

        if (!(p[0x145] & 1) && !(*(s16 *)(p + 0x32) < (s16)h - *(s16 *)(p + 0x62))) {
            *(s16 *)(p + 0x32) = h - *(s16 *)(p + 0x62);
            f_ApplyTombaSupportedContactState(p);
            p[0x29] |= 0x80;
        }
        if (g_ScriptedInteractionMode_u8 == 0 && *(s16 *)(p + 0x32) < -0x2E2C && *(s16 *)(p + 0x36) >= 0x357B) {
            *(s16 *)(p + 0x36) = 0x357A;
        }
        break;
    }
    default: {
        u16 h = D_800BF812;

        if (!(p[0x145] & 1) && !(*(s16 *)(p + 0x32) < (s16)h - *(s16 *)(p + 0x62))) {
            *(s16 *)(p + 0x32) = h - *(s16 *)(p + 0x62);
            f_ApplyTombaSupportedContactState(p);
            p[0x29] |= 0x80;
        }
        break;
    }
    }
}

#define H(p, o) (*(s16 *)((u8 *)(p) + (o)))
#define UH(p, o) (*(u16 *)((u8 *)(p) + (o)))
extern u8 g_AreaSection;
void func_8010B024(u8 *a) {
    s32 unused[4];
    u8 *g = g_SceneState_u8Array;
    s32 k;

    if (*(s8 *)(g + 5) != 0) {
        return;
    }
    if (g_AreaSection == 7) {
        if ((UH(a, 0x6A) & 0xF00) == 0x700) {
            k = UH(a, 0x6A) >> 12;
            g_ScriptedInteractionMode_u8 = 2;
            g[7] = 2;
            g[0x31] = 3;
            f_SetDoubleBufferedClearColor(0, 0, 0);
            if (k == 1) {
                H(g, 0x32) = 0x408;
            } else {
                H(g, 0x32) = 0x402;
            }
        }
    } else if (H(a, 0x6A) & 0x8000) {
        g[0x16] = 0;
        if ((UH(a, 0x6A) & 0xF00) == 0x700) {
            a[0] = 3;
            a[4] = 2;
            H(a, 0x6A) = 0;
            a[5] = 5;
            a[6] = 0;
            a[7] = 0;
        }
    } else if (a[0x16A] != 6 && (UH(a, 0x17E) & 0x60) && a[0x78] == 0 && a[0x2A] >= 0x27) {
        g[0x11] = 4;
    }
}

void func_8010B168(u8 *a, u8 *b)
{
    s32 r = f_ClassifyTombaActorCylinderContact(a, b, 0);

    if (r < 0 || b[0] != 1) {
        return;
    }
    if (a[0x144] == 1 && r < 2) {
        if (*(s16 *)(a + 0x17E) & 0x8000) {
            func_8001F054(a, b);
            return;
        }
        f_StartActorImpactOrTombaRebound(b, -0x7FFF, 3, 0x1E);
        return;
    }
    if (!(r & 1)) {
        if (!(a[0] & 4)) {
            s32 temp_s0 = (s32) (rcos(g_ContactAngle_s32) * (M2C_FIELD(a, s16 *, 0x80) + M2C_FIELD(b, s16 *, 0x80))) >> 0xC;
            s32 temp_lo = rsin(g_ContactAngle_s32) * (M2C_FIELD(a, s16 *, 0x80) + M2C_FIELD(b, s16 *, 0x80));
            M2C_FIELD(a, s16 *, 0x2E) = (s16) (M2C_FIELD(b, u16 *, 0x2E) + temp_s0);
            M2C_FIELD(a, s16 *, 0x36) = (s16) (M2C_FIELD(b, u16 *, 0x36) - (temp_lo >> 0xC));
        }
        a[0x5F] = f_TestWrappedAngleSide((s16)g_ContactAngle_s32, *(s16 *)(a + 0x140), 1) + 2;
        return;
    }
    if (r == 1 && !(a[0x145] & 1)) {
        *(s16 *)(a + 0x32) = *(s16 *)(b + 0x32) - (*(s16 *)(a + 0x84) + *(s16 *)(b + 0x84));
        f_ApplyTombaSupportedContactState(a);
    }
}

extern s8 g_ContactAngle[];
extern s8 g_ScriptedInteractionMode[];
void func_8010B2FC(void *arg0, void *arg1, s32 arg2) {
    s32 temp_lo;
    s32 temp_s0;
    s32 temp_v0;
    u16 temp_v1;

    temp_v1 = M2C_FIELD(arg0, u16 *, 0x17E);
    if (!(temp_v1 & 0x200)) {
        if (temp_v1 & 0x8000) {
            if (M2C_FIELD(arg1, u8 *, 0) == 1) {
                f_ResolveTombaRadialContactAndSide();
            }
        } else {
            temp_v0 = f_ClassifyTombaActorCylinderContact(arg0, arg1, 1);
            if (temp_v0 >= 0) {
                if ((M2C_FIELD(arg0, u8 *, 0x144) == 1) && (temp_v0 < 2)) {
                    f_StartActorImpactOrTombaRebound(arg1, 2, 0x10, 0x1E);
                    *((s8 *)g_ScriptedInteractionMode) = 2;
                    return;
                }
                if ((arg2 != 0) && (M2C_FIELD(arg1, u8 *, 0) == 5)) {
                    M2C_FIELD(arg1, u8 *, 0) = 1U;
                    M2C_FIELD(arg1, s8 *, 4) = 2;
                    M2C_FIELD(arg1, s8 *, 5) = 0;
                    M2C_FIELD(arg1, s8 *, 6) = 0;
                }
                temp_s0 = (s32) (rcos(*((s32 *)g_ContactAngle)) * (M2C_FIELD(arg0, s16 *, 0x80) + M2C_FIELD(arg1, s16 *, 0x80))) >> 0xC;
                temp_lo = rsin(*((s32 *)g_ContactAngle)) * (M2C_FIELD(arg0, s16 *, 0x80) + M2C_FIELD(arg1, s16 *, 0x80));
                M2C_FIELD(arg0, s16 *, 0x2E) = (s16) (M2C_FIELD(arg1, u16 *, 0x2E) + temp_s0);
                M2C_FIELD(arg0, s16 *, 0x36) = (s16) (M2C_FIELD(arg1, u16 *, 0x36) - (temp_lo >> 0xC));
            }
        }
    }
}

s32 func_8010B45C(u8 *a, u8 *b, u8 *c) {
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
    g_ContactAngle_s32 = ang;
    if (s < e - dy || s < 3) {
        m = (rcos(ang) * (F16(a, 0x80) + F16(b, 0x80))) >> 12;
        t = rsin(g_ContactAngle_s32) * (F16(a, 0x80) + F16(b, 0x80));
        F16(a, 0x2E) = FU16(c, 0x2C) + m;
        MEMBER_AT(s16, a, 0x36) = FU16(c, 0x34) - (t >> 12);
        a[0x60] = 1;
        a[0x5F] = f_TestWrappedAngleSide((s16)g_ContactAngle_s32, F16(a, 0x140), 1) + 2;
        if (f_TestWrappedAngleSide(F16(a, 0x56), (s16)g_ContactAngle_s32, 0) != 0) {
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

extern u8 D_800BFAD5;
static inline s32 inl_8010B8A0(u8 *a, u8 *p) {
    s16 dx = UH(a, 0x2E) - UH(p, 0x2C);
    s16 dz = UH(a, 0x36) - UH(p, 0x34);
    if ((u16)SquareRoot0(dx * dx + dz * dz) > H(a, 0x80) + 0x64) {
        return 0;
    }
    if ((u16)(H(a, 0x32) - H(p, 0x30) + (H(a, 0x84) + 0x32)) > H(a, 0x86) + 0x64) {
        return 0;
    }
    g_ContactAngle_s32 = ratan2(-dz, dx);
    return 1;
}
void func_8010B8A0(u8 *a, u8 *b) {
    s32 r = f_ClassifyTombaActorCylinderContact(a, b, 1);
    if (r < 0) {
        if (!(UH(a, 0x17E) & 0x200) && (UH(b, 0x62) & 8)) {
            if (inl_8010B8A0(a, *(u8 **)(b + 0xFC)) && D_800BFAD5 == 0) {
                a[0x2B] = g_ContactAngle_s32 >> 4;
                f_TryApplyTombaActorDamage(a, b, 1, 0);
            }
        }
    } else {
        f_ResolveTombaActorImpactResponse(a, b, r, 1);
    }
}

void func_8010BA18(u8 *a, u8 *b) {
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
            b[0] = 2;
            b[4] = 2;
            b[5] = 2;
            b[6] = 0;
        }
        return;
    }
    r = f_ClassifyTombaActorCylinderContact(a, b, 0);
    if (r < 0) {
        return;
    }
    if (a[0x144] == 1 && r < 2) {
        f_StartActorImpactOrTombaRebound(b, 1, 3, 0x1E);
        return;
    }
    if (UH(a, 0x17E) & 0x200) {
        return;
    }
    if (a[0] & 4) {
        return;
    }
    if (b[0x46] != 0) {
        if (a[4] == 1) {
            if (a[5] != 0x13) {
                rs_l2 = g_ContactAngle_s32;
                a[5] = 0x13;
                a[6] = 0;
                a[7] = 0;
                a[0x2B] = rs_l2 >> 4;
            }
        }
        b[0] = 2;
        b[4] = 2;
        b[5] = 2;
        b[6] = 0;
        b[0x2B] = (g_ContactAngle_s32 + 0x800) >> 4;
        return;
    }
    one = 1;
    if (r == one) {
        if (a[0x145] & one) {
            return;
        }
        H(a, 0x32) = H(b, 0x32) - (UH(b, 0x84) + UH(a, 0x84));
        f_ApplyTombaSupportedContactState(a);
        return;
    }
    if (r & 2) {
        do {
            d = &g_ContactAngle_s32;
            x = (rcos(*d) * (H(a, 0x80) + H(b, 0x80))) >> 12;
            z = (rsin(*d) * (H(a, 0x80) + H(b, 0x80))) >> 12;
            H(a, 0x2E) = H(b, 0x2E) + x;
            w = UH(b, 0x36) - z;
            a[0x60] = one;
            t = *(s16 *)d;
            H(a, 0x36) = w;
            u = f_TestWrappedAngleSide(t, H(a, 0x140), 1) + 2;
        } while (0);
        a[0x5F] = u;
        b[0x5E] = u;
        if ((a[0x5F] & 1) == a[0x147] && a[0x46] == 0xC6) {
            a[0x5F] |= 8;
            b[0x5E] |= 8;
        }
    }
}

void func_8010BC80(u8 *a, u8 *b)
{
    u16 f = *(u16 *)(a + 0x17E);
    s32 r;

    if (f & 0x200) {
        return;
    }
    if (f & 0x8000) {
        f_ResolveTombaRadialContactAndSide(a, b);
        return;
    }
    r = f_ClassifyTombaActorCylinderContact(a, b, 0);
    if (r < 0) {
        return;
    }
    if (a[0x144] == 1 && r < 2) {
        f_StartActorImpactOrTombaRebound(b, -0x7FFC, 0x10, 0x1E);
        return;
    }
    if (r == 1) {
        if (!(a[0x145] & 1)) {
            f_ApplyTombaSupportedContactState(a);
            *(s32 *)(a + 0x30) = (*(s16 *)(b + 0x32) - (*(s16 *)(b + 0x84) + *(s16 *)(a + 0x84))) << 16;
        }
    } else {
        if (!(a[0] & 4)) {
            s32 temp_s0 = (s32) (rcos(g_ContactAngle_s32) * (M2C_FIELD(a, s16 *, 0x80) + M2C_FIELD(b, s16 *, 0x80))) >> 0xC;
            s32 temp_lo = rsin(g_ContactAngle_s32) * (M2C_FIELD(a, s16 *, 0x80) + M2C_FIELD(b, s16 *, 0x80));
            M2C_FIELD(a, s16 *, 0x2E) = (s16) (M2C_FIELD(b, u16 *, 0x2E) + temp_s0);
            M2C_FIELD(a, s16 *, 0x36) = (s16) (M2C_FIELD(b, u16 *, 0x36) - (temp_lo >> 0xC));
        }
        a[0x60] = 1;
        a[0x5F] = f_TestWrappedAngleSide((s16)g_ContactAngle_s32, *(s16 *)(a + 0x140), 1) + 2;
    }
}

typedef struct { u8 pad[0x38]; u8 *p38; u8 pad2[0x24]; s16 st[48]; u8 *parts[5]; } Obj;
#define U(p, o) (*(u16 *)((u8 *)(p) + (o)))
extern u8 *g_FileTableEntry33;
extern u8 *g_FileTableEntry34;
extern u8 *g_FileTableEntry35;
extern u16 D_801416BC[][4];
extern u16 D_801416E4[][4];
extern u16 D_8014170C[][4];
s32 func_8010BE1C(u8 *a, u8 *b, u8 *c, s32 mode)
{
    s16 dx = *(u16 *)(a + 0x2E) - (*(u16 *)(c + 0x2C) + *(u16 *)(b + 0x60));
    s16 dz = *(u16 *)(a + 0x36) - (*(u16 *)(c + 0x34) + *(u16 *)(b + 0x64));
    s32 d = SquareRoot0(dx * dx + dz * dz);
    s16 dy;
    s16 h;
    s16 e;
    s16 k;
    s16 y0;
    s16 t;

    if ((u16)d > *(s16 *)(a + 0x80) + 0x5A) {
        return -1;
    }
    dy = *(u16 *)(a + 0x32) - (*(u16 *)(c + 0x30) + *(u16 *)(b + 0x62));
    h = *(u16 *)(a + 0x84) + 0x5A;
    if ((u16)(dy + h) > *(s16 *)(a + 0x86) + 0xB4) {
        return -1;
    }
    g_ContactAngle_s32 = ratan2(-dz, dx);
    y0 = dy;
    {
        s32 d2 = d - 0x5A;
        e = *(u16 *)(a + 0x80) - d2;
    }
    if (dy < 0) {
        dy = -dy;
    } else {
        h = (*(u16 *)(a + 0x86) - *(u16 *)(a + 0x84)) + 0x5A;
    }
    t = h - dy;
    if (y0 < -((k = *(u16 *)(a + 0x84)) / 2)) {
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
        u16 h2 = *(u16 *)(a + 0x86);
        D_1F800253 = 4;
        *(u16 *)(a + 0x32) = *(u16 *)(c + 0x30) + ((h2 - k) + 0x5A);
    }
    if (a[0x145] == 1 && *(s16 *)(a + 0x4A) < 0) {
        *(s16 *)(a + 0x4A) = 0;
    }
    return 3;
}

extern s32 rsin();
extern s32 rcos();
extern void f_ApplyTombaSupportedContactState();
extern s32 SquareRoot0();
extern s32 ratan2();
extern s32 f_TestWrappedAngleSide();
void func_8010C03C(u8 *a, u8 *b)
{
    s16 dx, dz, dy, oy, hh, pen, ady;
    u16 r;

    dx = U(a, 0x2E) - U(b, 0x2E);
    dz = U(a, 0x36) - U(b, 0x36);
    r = SquareRoot0(dx * dx + dz * dz);
    if (r > H(a, 0x80) + H(b, 0x80)) {
        return;
    }
    dy = U(a, 0x32) - U(b, 0x32);
    {
    u16 bh = U(b, 0x84);
    u16 ah = U(a, 0x84);
    hh = bh + ah;
    ady = dy;
    if ((u16)(dy + hh) > H(a, 0x86) + H(b, 0x86)) {
        return;
    }
    if (dy < 0) {
        ady = -dy;
        pen = hh;
        oy = -hh;
    } else {
        pen = (U(b, 0x86) - bh) + (U(a, 0x86) - ah);
        oy = pen;
    }
    }
    if (H(a, 0x80) + H(b, 0x80) - (s16)r < pen - ady) {
        s32 ang = ratan2(-dz, dx);
        g_ContactAngle_s32 = ang;
        if (!(a[0] & 4)) {
            s32 v;
            dz = (rcos(ang) * (H(a, 0x80) + H(b, 0x80))) >> 12;
            v = rsin(g_ContactAngle_s32) * (H(a, 0x80) + H(b, 0x80));
            U(a, 0x2E) = U(b, 0x2E) + dz;
            U(a, 0x36) = U(b, 0x36) - (v >> 12);
        }
        a[0x60] = 1;
        a[0x5F] = f_TestWrappedAngleSide(*(s16 *)&g_ContactAngle_s32, H(a, 0x140), 1) + 2;
        return;
    }
    if (a[0x145] & 1) {
        return;
    }
    *(s32 *)(a + 0x30) = (H(b, 0x32) + oy) << 16;
    if ((s16)r < H(a, 0x80) + H(b, 0x80) - 0x64) {
        if (a[0x145] == 0) {
            b[0x29] = 1;
            if (a[5] == 0x18) {
                a[0x29] = 1;
                return;
            }
        } else {
            b[0x29] = 2;
            if (a[4] < 2) {
                if (a[5] != 0x18) {
                    a[0x29] = 1;
                    a[0x145] = 0;
                    {
                    u16 v = U(a, 0x4A);
                    H(a, 0x4A) = 0;
                    a[0x148] = 0;
                    a[5] = 0x18;
                    a[6] = 0xE;
                    a[7] = 0;
                    H(a, 0x50) = -v;
                    }
                }
                return;
            }
        }
    }
    f_ApplyTombaSupportedContactState(a);
}

#define W(p, o) (*(s32 *)((u8 *)(p) + (o)))
extern u8 D_800BF81E;
static inline void inl_8010C320(u8 *a, u8 *b) {
    s32 *d = &g_ContactAngle_s32;
    s32 x = (rcos(*d) * (H(a, 0x80) + H(b, 0x80))) >> 12;
    s32 z = (rsin(*d) * (H(a, 0x80) + H(b, 0x80))) >> 12;
    H(a, 0x2E) = H(b, 0x2E) + x;
    H(a, 0x36) = H(b, 0x36) - z;
}
void func_8010C320(u8 *a, u8 *b) {
    s32 f = 0;
    if (UH(a, 0x17E) & 0x200) {
        return;
    }
    if (a[0] >= 4) {
        return;
    }
    if (b[3] & 0x80) {
        if (f_ResolveTombaRadialContactAndSide(a, b) != 0) {
            a[0x2B] = g_ContactAngle_s32 >> 4;
            f_TryApplyTombaActorDamage(a, b, 1, 1);
        }
        return;
    }
    if (func_8010BE1C(a, b, W(b, 0xCC), 1) < 0) {
        if (f_TestActorCylinderOverlap(a, b) == 0) {
            return;
        }
        f = 1;
    }
    if (a[0] & 2) {
        if (f_TestActorCylinderOverlap(a, b) == 0) {
            return;
        }
        if (a[0] & 4) {
            return;
        }
        inl_8010C320(a, b);
        return;
    }
    if (f == 0 && H(b, 0x7E) != 0) {
        if (g_ScriptedInteractionMode_u8 != 0) {
            return;
        }
        D_800BF81E = 0;
        a[0] = 6;
        a[5] = 0x18;
        a[6] = 4;
        b[0x2B] = 3;
        W(b, 0x10) = (s32)a;
        g_ActorLoopCount = 0;
        return;
    }
    a[0x2B] = g_ContactAngle_s32 >> 4;
    if (!(a[0] & 4)) {
        inl_8010C320(a, b);
    }
    f_TryApplyTombaActorDamage(a, b, 1, 0);
}

extern u8 D_8013FF3C[];
extern u8 g_Tomba[];
#define H(p, o) (*(s16 *)((u8 *)(p) + (o)))
#define U(p, o) (*(u16 *)((u8 *)(p) + (o)))
extern u8 D_8014190C[];
void func_8010C588(u8 *a, u8 *b) {
    s32 r = 0;
    s32 k;
    u8 v;

    if (D_800BF80D != 0) {
        return;
    }
    if (b[3] & 0x80) {
        if (f_TestActorCylinderOverlap(a, b) == 0) {
            return;
        }
        f_ApplyActiveColliderBlockingResponse(a, b, r, 0x5);
        g_ActorLoopCount = 0;
        return;
    }
    if (func_8010BE1C(a, b, *(u8 **)(b + 0xCC), 1) < 0) {
        if (f_TestActorCylinderOverlap(a, b) == 0) {
            return;
        }
        r = 1;
    }
    if (r == 0) {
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
        if (a[0x5E] != 0) {
            k |= 8;
            r = k & 0xF;
        }
        if (r == 2) {
            v = b[0x5E];
            if (v == r) {
                a[0] = v;
                a[0x2B] = v;
                a[4] = v;
                a[5] = v;
                b[0x2B] = v;
                *(u8 **)(b + 0x10) = a;
                g_ActorLoopCount = 0;
                return;
            }
        }
    }
    f_ApplyActiveColliderImpactResponse(a, b, 0, 0);
    g_ActorLoopCount = 0;
}

extern u8 *D_1F800080_u8Ptr;
extern u8 **g_ActorListAPrevious;
extern u8 g_ActorListAPreviousCount;
extern u8 **g_ActorListBPrevious;
extern u8 g_ActorListBPreviousCount;
u8 *func_8010C710(void) {
    u8 **pp;
    u8 *p;
    u8 *e = g_Tomba;
    pp = g_ActorListAPrevious;
    D_1F800080_u8Ptr = 0;
    for (g_ActorLoopCount = g_ActorListAPreviousCount; g_ActorLoopCount != 0;) {
        p = *pp++;
        g_ActorLoopCount--;
        if ((p[0] & 1) && p[0xC] == 9 && p[2] == 0x17 &&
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
            if ((p[0] & 1) && p[2] == 0x49 &&
                f_TestActorCylinderOverlapWithRadius(e, p, *(s16 *)(p + 0x80) * 2) != 0) {
                g_ActorLoopCount = 0;
                D_1F800080_u8Ptr = p;
            }
        }
    }
    return D_1F800080_u8Ptr;
}

s32 func_8010C8B4(a, b) u8 *a; u8 *b; {
    s16 dx, dz, dy, e, f;
    u16 h, bh, ah;
    u16 r;
    s32 s, t, k, y;

    dx = FU16(a, 0x2E) - FU16(b, 0x2E);
    dz = FU16(a, 0x36) - FU16(b, 0x36);
    r = SquareRoot0(dx * dx + dz * dz);
    if (r > F16(a, 0x80) + F16(b, 0x80)) {
        return -1;
    }
    dy = FU16(a, 0x32) - FU16(b, 0x32);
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
    g_ContactAngle_s32 = ratan2(-dz, dx);
    if (f < 0 && e - dy < 0x1A) {
        if (a[0x145] & 1) {
            goto fail;
        }
        b[0x29] = 1;
        f_ApplyTombaSupportedContactState(a);
        M2C_FIELD(a, s32 *, 0x30) = (F16(b, 0x32) + f) << 16;
        return 2;
    }
    s = F16(a, 0x80) + F16(b, 0x80) - (s16)r;
    k = e - dy;
    if (s < k) {
        if (!(a[0] & 4)) {
            e = (rcos(g_ContactAngle_s32) * (F16(a, 0x80) + F16(b, 0x80))) >> 12;
            t = rsin(g_ContactAngle_s32) * (F16(a, 0x80) + F16(b, 0x80));
            F16(a, 0x2E) = FU16(b, 0x2E) + e;
            F16(a, 0x36) = FU16(b, 0x36) - (t >> 12);
        }
        if (k >= 0x92) {
            a[0x60] = 1;
        }
        a[0x5F] = f_TestWrappedAngleSide((s16)g_ContactAngle_s32, F16(a, 0x140), 1) + 2;
        return 1;
    }
    if (f <= 0) {
        if (a[0x145] & 1) {
            goto fail;
        }
        b[0x29] = 1;
        f_ApplyTombaSupportedContactState(a);
        M2C_FIELD(a, s32 *, 0x30) = (F16(b, 0x32) + f) << 16;
        return 2;
    }
    if (D_1F800098 == 0) {
        y = F16(b, 0x32) + f;
        D_1F800253 = 4;
        M2C_FIELD(a, s32 *, 0x30) = y << 16;
        if (a[0x145] == 1 && F16(a, 0x4A) < 0) {
            F16(a, 0x4A) = 0;
        }
    }
    return 3;
}

void func_8010CBFC(u8 *a, u8 *b) {
    s16 dx, dz, dy, h, w, r;
    u16 d, ar, br;

    dx = FU16(a, 0x2E) - FU16(b, 0x2E);
    dz = FU16(a, 0x36) - FU16(b, 0x36);
    d = SquareRoot0(dx * dx + dz * dz);
    ar = FU16(a, 0x80); br = FU16(b, 0x80);
    if (d > F16(a, 0x80) + F16(b, 0x80)) {
        return;
    }
    dy = FU16(a, 0x32) - FU16(b, 0x32);
    h = FU16(b, 0x84) + FU16(a, 0x84);
    if ((u16)(dy + h) > F16(a, 0x86) + F16(b, 0x86)) {
        return;
    }
    w = (ar + (FU16(b, 0x36) + br)) - (FU16(b, 0x36) - br - ar);
    r = w;
    if (dy < -400) {
        { s16 e = dy + 400; r = w - -(w * e) / h; }
    }
    __asm__ volatile("" ::: "memory");
    if (F16(a, 0x36) < F16(b, 0x36) + F16(b, 0x80) + F16(a, 0x80) - r) {
        return;
    }
    F16(a, 0x36) = FU16(a, 0x80) + (FU16(b, 0x36) + FU16(b, 0x80)) - r;
    a[0x60] = 1;
    a[0x5F] = 2;
    b[0x2B] = 1;
}

#define UH(p, o) (*(u16 *)((u8 *)(p) + (o)))
void func_8010CDB4(u8 *a, u8 *b, u8 *c)
{
    volatile u16 off[2];
    s32 dx, dy;
    s32 s, cs;
    s16 as, ac;
    s32 mode;
    s16 v;
    s32 t, t2, ts, tc, lim, r;

    if ((u16)(UH(a, 0x2E) - UH(c, 0x2C) + 0x258) > 0x258) {
        return;
    }
    t = UH(a, 0x36) - UH(c, 0x34);
    r = UH(b, 0x80);
    lim = H(b, 0x82);
    as = r + t;
    dx = t;
    if ((u16)as > lim) {
        return;
    }
    t2 = UH(a, 0x32) - UH(c, 0x30);
    ac = r + t2;
    dy = t2;
    if ((u16)ac > lim) {
        return;
    }
    ts = (rcos(H(c, 0xC)) * H(b, 0x80)) >> 12;
    s = ts;
    tc = -(rsin(H(c, 0xC)) * H(b, 0x80)) >> 12;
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
    if (!(mode & 1)) {
        s32 ay = H(a, 0x32);
        s32 cy = H(c, 0x30);
        u16 ucy = UH(c, 0x30);
        if (ay - 0x40 < cy - (s16)off[0]) {
            s32 k = (s16)off[0] + 0x40;
            u16 uh = UH(a, 0x84);
            s32 k2;
            if (cy - k > ay + H(a, 0x84)) {
                return;
            }
            if (a[0x145] & 1) {
                return;
            }
            k2 = off[0] + 0x40;
            H(a, 0x32) = ucy - k2 - uh;
            H(b, 0x60) = dx;
            f_ApplyTombaSupportedContactState(a);
            H(a, 0x48) = 0;
            H(a, 0x4C) = rcos(H(c, 0xC)) >> 4;
            H(a, 0x4A) = rsin(H(c, 0xC)) >> 4;
            H(a, 0x142) = UH(c, 0xC);
            b[0x29] = 1;
        } else {
            s32 k = (s16)off[0] - 0x40;
            u16 ug = UH(a, 0x86);
            u16 uh = UH(a, 0x84);
            s32 k2;
            if (cy - k < ay - (H(a, 0x86) - H(a, 0x84))) {
                return;
            }
            D_1F800253 = 4;
            k2 = off[0] - 0x40;
            H(a, 0x32) = ucy - k2 + (ug - uh);
            if (H(a, 0x4A) < 0) {
                H(a, 0x4A) = 0;
            }
        }
    } else {
        s32 cx = H(c, 0x34);
        s32 ax = H(a, 0x36);
        u16 ucx = UH(c, 0x34);
        if (cx + (s16)off[1] < ax) {
            s32 k = (s16)off[1] + 0x60;
            u16 ug = UH(a, 0x82);
            u16 uh = UH(a, 0x80);
            s32 k2;
            if (cx + k < ax - (H(a, 0x82) - H(a, 0x80))) {
                return;
            }
            k2 = off[1] + 0x60;
            H(a, 0x36) = ucx + k2 + (ug - uh);
        } else {
            s32 k = (s16)off[1] - 0x60;
            u16 uh = UH(a, 0x80);
            s32 k2;
            if (cx + k > ax + H(a, 0x80)) {
                return;
            }
            k2 = off[1] - 0x60;
            H(a, 0x36) = ucx + k2 - uh;
        }
    }
}

extern u8 g_Tomba_zone;
extern u8 D_8013FF48[];
void func_8010D270(u8 *a, u8 *b, u8 *c)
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

    if ((u16)(UH(a, 0x2E) - UH(c, 0x2C) + 0x258) > 0x258) {
        return;
    }
    d = UH(a, 0x36);
    v = UH(c, 0x34);
    d -= v;
    g = UH(b, 0x80);
    lim = H(b, 0x82);
    t = g + d;
    dx = d;
    if (lim < (u16)t) {
        return;
    }
    d = UH(a, 0x32);
    v = UH(c, 0x30);
    d -= v;
    g += d;
    dy = d;
    if (lim < (u16)g) {
        return;
    }
    flag = 0;
    vx = (rcos(H(c, 0xC)) * H(b, 0x80)) >> 12;
    vy = -(rsin(H(c, 0xC)) * H(b, 0x80)) >> 12;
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
            cy = UH(c, 0x30);
            py = UH(a, 0x32);
            r = UH(a, 0x84);
            cq = cy - q;
            e = py - cq + 0x40;
            g = r + e;
            uf = (u16)g;
            g = UH(a, 0x86);
            if ((s16)g + 0x80 < uf) {
                return;
            }
            if (a[0x5F] == 0x10) {
                if ((s16)py > (s16)cy - (s16)q) {
                    H(a, 0x32) = cq + (g - r);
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
            e = UH(a, 0x36) - (UH(c, 0x34) - q) + 0x40;
            t = UH(a, 0x80) + e;
            goto chk;
        }
    case 2:
        {
            s32 cy, py, r, e, uf;
            py = UH(a, 0x32);
            cy = UH(c, 0x30);
            r = UH(a, 0x84);
            e = py - cy + 0x40;
            g = r + e;
            uf = (u16)g;
            g = UH(a, 0x86);
            if ((s16)g + 0x80 < uf) {
                return;
            }
            if (a[0x5F] == 0x10) {
                if ((s16)py > (s16)cy) {
                    H(a, 0x32) = cy + (g - r);
                    flag = 1;
                }
            }
        }
        break;
    case 3:
        {
            s32 e;
            e = UH(a, 0x36) - UH(c, 0x34) + 0x40;
            t = UH(a, 0x80) + e;
        }
    chk:
        if (H(a, 0x82) + 0x80 < (u16)t) {
            return;
        }
        break;
    }
    v = (UH(c, 0xC) >> 4) & 0xFF;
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
    if (a[0x46] & 8) {
        v = 0x40;
    } else {
        v = D_8013FF48[a[0x46] & 7];
    }
    v = (v - dir) & 0xFF;
    if (a[0x5E] != 0) {
        sp = 0xE00;
    } else {
        sp = 0xA00;
    }
    if ((u32)v < 0x80) {
        H(b, 0x44) = sp;
    } else {
        H(b, 0x44) = -sp;
    }
    if (flag) {
        f_ApplyActiveColliderImpactResponse(a, b, c, 0x200);
    } else {
        f_ApplyActiveColliderImpactResponse(a, b, c, 0);
    }
    g_ActorLoopCount = 0;
}

extern u8 *D_1F800084_u8Ptr;
s32 func_8010D700(u8 *a, u8 *b, u8 *c)
{
    volatile u16 w[3];
    s32 dx, dy;
    s32 s, cs;
    s16 as, ac;
    s16 mode;
    s32 t, t2, ts, tc, lim, r;

    if ((u16)(UH(a, 0x14C) - UH(c, 0x2C) + 0x258) > 0x258) {
        return 0;
    }
    t = UH(a, 0x150) - UH(c, 0x34);
    ac = UH(b, 0x80);
    lim = H(b, 0x82);
    as = ac + t;
    dx = t;
    if ((u16)as > lim) {
        return 0;
    }
    t2 = UH(a, 0x14E) - UH(c, 0x30);
    ac = ac + t2;
    dy = t2;
    if ((u16)ac > lim) {
        return 0;
    }
    ts = (rcos(H(c, 0xC)) * H(b, 0x80)) >> 12;
    s = ts;
    tc = -(rsin(H(c, 0xC)) * H(b, 0x80)) >> 12;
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
    if (mode & 1) {
        return 0;
    }
    ac = UH(a, 0x14E) - (UH(c, 0x30) - w[2]) + 0x40;
    if ((u16)ac > 0x80) {
        return 0;
    }
    w[0] = as - w[0];
    if (w[0] >= 0x55) {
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
    b[0x29] = 1;
    H(b, 0x60) = dx;
    H(a, 0x156) = -0x20;
    if ((s16)dx > 0) {
        H(a, 0x152) = 0x1E - UH(b, 0x80);
    } else {
        H(a, 0x152) = UH(b, 0x80) - 0x1E;
    }
    D_1F800084_u8Ptr = c;
    D_1F800080_u8Ptr = b;
    a[0x164] = 8;
    g_ActorLoopCount = 0;
    return 1;
ret0:
    return 0;
}

extern s32 f_SelectTombaContactAnimation6AOr6C();
s32 func_8010DB48(u8 *a, u8 *b, u8 *c)
{
    s16 dx, dz, dy, oy, hh;
    u16 r;
    s16 k;
    s16 t;

    dx = U(a, 0x2E) - U(c, 0x2C);
    dz = U(a, 0x36) - U(c, 0x34);
    r = SquareRoot0(dx * dx + dz * dz);
    if (r > H(a, 0x80) + H(b, 0x80)) {
        return 0;
    }
    k = 0;
    if (a[5] != 0xF) {
        k = 0x24;
        if (H(a, 0x17E) >= 0) {
            k = 0x48;
        }
    }
    dy = U(a, 0x32) - U(c, 0x30);
    {
    u16 ah = U(a, 0x84);
    u16 bh = U(b, 0x84);
    hh = bh + (ah - k);
    if ((u16)(dy + hh) > H(a, 0x86) - k * 2 + H(b, 0x86)) {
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
    if (a[0x78] != 0 || H(a, 0x16E) == 0) {
        if (f_TestWrappedAngleSide(t, H(b, 0x56), 0) != 0) {
            dx = (u32)(rcos(H(b, 0x56) + 0x800) * (H(a, 0x80) + H(b, 0x80))) >> 12;
            dz = (u32)(rsin(H(b, 0x56) + 0x800) * (H(a, 0x80) + H(b, 0x80))) >> 12;
        } else {
            dx = (u32)(rcos(H(b, 0x56)) * (H(a, 0x80) + H(b, 0x80))) >> 12;
            dz = (u32)(rsin(H(b, 0x56)) * (H(a, 0x80) + H(b, 0x80))) >> 12;
        }
        U(a, 0x2E) = U(c, 0x2C) + dx;
        U(a, 0x36) = U(c, 0x34) - dz;
        H(a, 0x44) = 0;
        return 1;
    }
    if ((s16)r > H(b, 0x80) + H(a, 0x80) - 0x14) {
        if (f_TestWrappedAngleSide(t, H(b, 0x56), 0) != 0) {
            dx = (u32)(rcos(H(b, 0x56) + 0x800) * (H(a, 0x80) + H(b, 0x80))) >> 12;
            dz = (u32)(rsin(H(b, 0x56) + 0x800) * (H(a, 0x80) + H(b, 0x80))) >> 12;
        } else {
            dx = (u32)(rcos(H(b, 0x56)) * (H(a, 0x80) + H(b, 0x80))) >> 12;
            dz = (u32)(rsin(H(b, 0x56)) * (H(a, 0x80) + H(b, 0x80))) >> 12;
        }
        U(a, 0x2E) = U(c, 0x2C) + dx;
        U(a, 0x36) = U(c, 0x34) - dz;
        H(a, 0x44) = 0;
        return 1;
    }
    if (oy <= 0) {
        if (a[0x145] & 1) {
            return 0;
        }
        f_ApplyTombaSupportedContactState(a);
        if (a[0x78] == 0) {
            if (f_TestWrappedAngleSide(dz, H(b, 0x56), 0) != 0) {
                a[0x16A] = 3;
            } else {
                a[0x16A] = 2;
            }
            f_SelectTombaContactAnimation6AOr6C(a, 0, 0);
            if (a[5] != 0xF) {
                k = 0x37;
                if (H(a, 0x17E) >= 0) {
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
    if (H(a, 0x4A) < 0) {
        H(a, 0x4A) = 0;
    }
    return 3;
}

void func_8010DEF0(u8 *a, u8 *b)
{
    s16 ang;
    s32 d;
    s32 k;
    s16 t;

    if (f_TestActorCylinderOverlapWithRadius(a, b, *(s16 *)(b + 0x80) * 4) != 0) {
        ang = g_ContactAngle_u16 + 0x800;
        b[0x2B] = 1;
        if (g_ScriptedInteractionMode_u8 == 0) {
            k = *(u16 *)(a + 0x140) - 0x400;
            d = ratan2(-(s16)(*(u16 *)(b + 0x36) - *(u16 *)(a + 0x36)), (s16)(*(u16 *)(b + 0x2E) - *(u16 *)(a + 0x2E))) << 4;
            t = d - k * 16;
            if (abs(t) < 0x1000) {
                D_1F80018E = 0x4100;
                D_1F80018C = *(u16 *)(a + 0x140) - 0x400;
                D_800BF840 = 0x42;
            } else {
                s32 m = *(u16 *)(a + 0x140) + 0x400;
                t = d - m * 16;
                if (abs(t) < 0x1000) {
                    D_1F80018C = m;
                    D_1F80018E = 0x4200;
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
void func_8010E0FC(void) {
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
void func_8010E2D0(u8 *a, u8 *b, u8 *c)
{
    volatile s32 q;
    s16 dx;
    s16 vx, vy;
    s16 t, ay;
    s32 d;
    s32 g, lim;
    s32 cy, py, ucy;

    if ((u16)(UH(a, 0x2E) - UH(c, 0x2C) + 0x258) > 0x258) {
        return;
    }
    d = UH(a, 0x36) - UH(c, 0x34);
    g = UH(b, 0x80);
    lim = H(b, 0x82);
    t = g + d;
    do {
        dx = d;
    } while (0);
    if (lim < (u16)t) {
        return;
    }
    g += UH(a, 0x32) - UH(c, 0x30);
    if (lim < (u16)g) {
        return;
    }
    __asm__ volatile("" : : "r"(b));
    vx = (rcos(H(c, 0xC)) * H(b, 0x80)) >> 12;
    vy = -(rsin(H(c, 0xC)) * H(b, 0x80)) >> 12;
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
    py = H(a, 0x32);
    cy = H(c, 0x30);
    ucy = UH(c, 0x30);
    if (py - 0x40 < cy - q) {
        s32 w, r, e, f, cmp;

        e = q + 0x40;
        f = cy - e;
        cmp = py + (H(a, 0x86) - H(a, 0x84)) < f;
        w = UH(a, 0x86);
        r = UH(a, 0x84);
        if (cmp) {
            return;
        }
        if (H(a, 0x4A) < 0) {
            return;
        }
        {
            s32 qq = q;
            a[0x29] = 1;
            H(a, 0x32) = ucy - (qq + 0x40) - (w - r);
        }
    } else {
        s32 r, cmp, e, f;

        e = q - 0x40;
        f = cy - e;
        cmp = f < py - H(a, 0x84);
        r = UH(a, 0x84);
        if (cmp) {
            return;
        }
        if (H(a, 0x4A) >= 0) {
            return;
        }
        {
            s32 qq = q;
            a[0x29] = 0x80;
            qq -= 0x40;
            H(a, 0x32) = r + (ucy - qq);
        }
    }
}

s32 func_8010E554(u8 *a, u8 *b)
{
    s16 dx = *(u16 *)(a + 0x2E) - *(u16 *)(b + 0x2E);
    s16 dz = *(u16 *)(a + 0x36) - *(u16 *)(b + 0x36);
    s32 d = SquareRoot0(dx * dx + dz * dz);

    if ((u16)d > *(s16 *)(a + 0x80) + *(s16 *)(b + 0x80)) {
        return 0;
    }
    if ((u16)((*(u16 *)(a + 0x32) - *(u16 *)(b + 0x32)) + (*(u16 *)(b + 0x84) + (*(u16 *)(a + 0x86) - *(u16 *)(a + 0x84)))) > *(s16 *)(a + 0x86) + *(s16 *)(b + 0x86)) {
        return 0;
    }
    g_ContactAngle_s32 = ratan2(-dz, dx);
    if (a[0xC] == 2) {
        a[0x5F] = f_TestWrappedAngleSide((s16)g_ContactAngle_s32, *(s16 *)(a + 0x60), 1) + 2;
    }
    {
        s32 temp_s0 = (s32) (rcos(g_ContactAngle_s32) * (M2C_FIELD(a, s16 *, 0x80) + M2C_FIELD(b, s16 *, 0x80))) >> 0xC;
        s32 temp_lo = rsin(g_ContactAngle_s32) * (M2C_FIELD(a, s16 *, 0x80) + M2C_FIELD(b, s16 *, 0x80));
        M2C_FIELD(a, s16 *, 0x2E) = (s16) (M2C_FIELD(b, u16 *, 0x2E) + temp_s0);
        M2C_FIELD(a, s16 *, 0x36) = (s16) (M2C_FIELD(b, u16 *, 0x36) - (temp_lo >> 0xC));
    }
    return 1;
}

void func_8010E6DC(u8 *a, u8 *b)
{
    if (f_TestActorCylinderOverlap() == 0) {
        return;
    }
    if (b[0] & 8) {
        f_ApplyActiveColliderImpactResponse(a, b, 0, 0);
        return;
    }
    switch (a[2]) {
    case 1:
    case 7:
        f_ApplyActiveColliderBlockingResponse(a, b, 0, 0);
        b[0] = 2;
        g_ActorLoopCount = 0;
        break;
    case 0:
    case 3:
        f_ApplyActiveColliderBlockingResponse(a, b, 0, 0);
        b[0] = 2;
        g_ActorLoopCount = 0;
        break;
    case 2:
    case 4:
    case 5:
    case 6:
    case 10:
        f_ApplyActiveColliderImpactResponse(a, b, 0, 0);
        g_ActorLoopCount = 0;
        break;
    case 8:
        f_ApplyActiveColliderBlockingResponse(a, b, 0, 0);
        b[0] = 2;
        a[0x2B] = 2;
        g_ActorLoopCount = 0;
        break;
    case 9:
        f_ApplyActiveColliderBlockingResponse(a, b, 0, 0);
        b[0] = 2;
        break;
    }
}

#define H(p, o) (*(s16 *)((u8 *)(p) + (o)))
#define U(p, o) (*(u16 *)((u8 *)(p) + (o)))
static inline s32 e814_hit(u8 *a, u8 *b)
{
    s16 dx = U(a, 0x2E) - (U(b, 0x2E) + U(b, 0x60));
    s16 dz = U(a, 0x36) - (U(b, 0x36) + U(b, 0x64));

    u16 d = SquareRoot0(dx * dx + dz * dz);
    u16 h;

    if (H(a, 0x80) + H(b, 0x80) < d) {
        return 0;
    }
    h = U(a, 0x86);
    return (u16)((U(a, 0x32) - (U(b, 0x32) + U(b, 0x62))) + (U(b, 0x84) + (h - U(a, 0x84)))) <= (s16)h + H(b, 0x86);
}
void func_8010E814(u8 *a, u8 *b)
{
    if (e814_hit(a, b)) {
        s16 ang;
        s32 t, u;
        if (b[0x5F] == 0) {
            ang = U(a, 0x60);
        } else {
            ang = U(a, 0x60) + 0x800;
        }
        t = (rcos(ang) * (H(a, 0x80) + H(b, 0x80))) >> 12;
        u = rsin(ang) * (H(a, 0x80) + H(b, 0x80));
        H(a, 0x2E) = t + (U(b, 0x2E) + U(b, 0x60));
        { s32 w = u >> 12; H(a, 0x36) = (U(b, 0x36) + U(b, 0x64)) - w; }
    }
}

extern u8 **g_ActorListB;
extern s16 g_ActorListBCount_s16;
extern s32 D_1F80008C_s32;
void func_8010E9AC(void)
{
    u8 **l = g_ActorListA;
    u8 **m;
    u8 *a;
    u8 *b;
    s32 r;

    g_ActorLoopCount2 = g_ActorListACount;
    if (g_ActorListBCount_s16 == 0) {
        return;
    }
    while (g_ActorLoopCount2 != 0) {
        a = *l;
        g_ActorLoopCount2--;
        l++;
        if (a[2] == 0x34) {
            continue;
        }
        if (a[0] == 2) {
            continue;
        }
        if (a[0] & 8) {
            continue;
        }
        m = g_ActorListB;
        g_ActorLoopCount = *(u8 *)&g_ActorListBCount_s16;
        while (g_ActorLoopCount != 0) {
            b = *m;
            g_ActorLoopCount--;
            m++;
            if (!(b[0] & 1)) {
                continue;
            }
            if (a[2] == 0x1B) {
                switch (b[2]) {
                case 1:
                    f_PushActorOutsidePartCylinder(a, b, W(b, 0xC0));
                    break;
                case 18:
                case 24:
                case 31:
                case 45:
                case 64:
                case 73:
                    func_8010E554(a, b);
                    break;
                case 43:
                    if (f_ResolveActorPairCylinderContactClass(a, b, 3) >= 0) {
                        a[0x5F] = f_TestWrappedAngleSide((s16)g_ContactAngle_s32, H(a, 0x60), 1) + 2;
                    }
                    break;
                case 49:
                    r = f_ResolveActorPairCylinderContactClass(a, b, 4);
                    if (r < 0) {
                        break;
                    }
                    if (a[3] == 4) {
                        if (r == 0) {
                            a[0x5F] = f_TestWrappedAngleSide((s16)g_ContactAngle_s32, H(a, 0x60), 1) + 2;
                            break;
                        }
                        if (r != 2) {
                            break;
                        }
                        if (D_1F80008C_s32 < H(a, 0x80) + H(b, 0x80) - 0x28) {
                            a[0x29] = 1;
                            break;
                        }
                    }
                    a[0x5F] = a[0xBE] + 2;
                    break;
                case 68:
                    if (func_800240FC(a, b) != 0) {
                        if (g_Tomba[0x78] != 0 && a == *(u8 **)(g_Tomba + 0x10)) {
                            break;
                        }
                        if (a[4] < 3) {
                            a[0] = 2;
                            a[4] = 3;
                        }
                    }
                    break;
                }
            } else if (a[2] == 0x33) {
                if (b[2] == 0x45) {
                    if (func_800240FC(a, b) != 0) {
                        a[0] = 2;
                        a[4] = 2;
                        a[5] = 3;
                        a[6] = 0;
                        b[0] = 2;
                        b[4] = 2;
                        b[5] = 0;
                    }
                }
            } else {
                switch (b[2]) {
                case 12:
                    if (a[2] == 0x27) {
                        func_8010E814(a, b);
                    }
                    break;
                case 1:
                    f_PushActorOutsidePartCylinder(a, b, W(b, 0xC0));
                    break;
                case 8:
                    func_8010E2D0(a, b, W(b, 0xC0));
                    break;
                case 49:
                    if (f_ResolveActorPairCylinderContactClass(a, b, 3) == 2) {
                        a[0x29] = 1;
                    }
                    break;
                case 18:
                case 24:
                case 31:
                case 43:
                case 45:
                case 64:
                    func_8002421C(a, b);
                    break;
                case 68:
                    if (func_800240FC(a, b) != 0) {
                        if (g_Tomba[0x78] != 0 && a == *(u8 **)(g_Tomba + 0x10)) {
                            break;
                        }
                        if (a[4] < 3) {
                            a[0] = 2;
                            a[4] = 3;
                        }
                    }
                    break;
                case 69:
                    if (a[2] == 0x1C && func_800240FC(a, b) != 0) {
                        a[0] = 2;
                        a[4] = 2;
                        a[5] = 2;
                        a[6] = 0;
                        a[0x2B] = g_ContactAngle_s32 >> 4;
                    }
                    break;
                }
            }
        }
    }
}

#define HIT(x) ((x)[0x5F] = f_TestWrappedAngleSide((s16)g_ContactAngle_s32, *(s16 *)((x) + 0x60), 1) + 2)

static inline s32 hit3(u8 *a, u8 *b, s32 n) {
    if (f_ResolveActorPairCylinderContactClass(a, b, n) < 0) {
        return 0;
    }
    HIT(a);
    return 1;
}
void func_8010EDB0(void) {
    u8 **l;
    u8 **m;
    u8 *a;
    u8 *b;
    s32 r;

    u8 n = g_ActorListACount;
    g_ActorLoopCount2 = n;
    if (n >= 2) {
        l = g_ActorListA;
        g_ActorLoopCount2 = n - 1;
        while (g_ActorLoopCount2 != 0) {
            a = *l++;
            if (a[0] != 2 && a[0] != 7) {
                g_ActorLoopCount = g_ActorLoopCount2;
                m = l;
                while (g_ActorLoopCount != 0) {
                    b = *m;
                    g_ActorLoopCount--;
                    m++;
                    if (b[0] != 2 && b[0] != 7) {
                        switch (a[2]) {
                        case 0x27:
                            if (b[2] == 0x30) {
                                func_8010E554(a, b);
                            }
                            break;
                        case 0x30:
                            if (b[2] == 0x27) {
                                func_8010E554(b, a);
                            }
                            break;
                        case 0x1C:
                            if (b[2] == 0x2A) {
                                r = f_ResolveActorPairCylinderContactClass(a, b, 1);
                                if (r >= 0) {
                                    if (r == 0) {
                                        HIT(a);
                                    } else if (r == 2) {
                                        a[0x29] = 1;
                                    }
                                }
                            }
                            break;
                        case 0x2A:
                            if (b[2] == 0x1C) {
                                r = f_ResolveActorPairCylinderContactClass(b, a, 1);
                                if (r >= 0) {
                                    if (r == 0) {
                                        HIT(b);
                                    } else if (r == 2) {
                                        b[0x29] = 1;
                                    }
                                }
                            }
                            break;
                        case 0x1B:
                            if (b[2] == 0x29) {
                                hit3(a, b, 3);
                            } else if (b[2] == 0x1B) {
                                if (hit3(a, b, 3)) {
                                    b[0x5F] = a[0x5F];
                                }
                            } else if (b[2] == 0x11) {
                                hit3(a, b, 3);
                            } else if (b[2] == 8) {
                                hit3(a, b, 3);
                            }
                            break;
                        case 0x11:
                            if (b[2] == 0x1B) {
                                hit3(b, a, 3);
                            } else if (b[2] == 0x29) {
                                if (f_ResolveActorPairCylinderContactClass(b, a, 4) == 2) {
                                    b[0x29] = 1;
                                }
                            }
                            break;
                        case 0x29:
                            switch (b[2]) {
                            case 0x1B:
                                hit3(b, a, 3);
                                break;
                            case 0x11:
                            case 8:
                                if (f_ResolveActorPairCylinderContactClass(a, b, 4) == 2) {
                                    a[0x29] = 1;
                                }
                                break;
                            }
                            break;
                        case 8:
                            switch (b[2]) {
                            case 0xD:
                                if (a[0] == 5) {
                                    func_8010E554(b, a);
                                } else if (f_ResolveActorPairCylinderContactClass(b, a, 0) == 2) {
                                    b[0x29] = 1;
                                }
                                break;
                            case 0x1B:
                                hit3(b, a, 3);
                                break;
                            case 0x29:
                                if (f_ResolveActorPairCylinderContactClass(b, a, 4) == 2) {
                                    b[0x29] = 1;
                                }
                                break;
                            }
                            break;
                        case 0xD:
                            if (b[2] == 8) {
                                if (b[0] == 5) {
                                    func_8010E554(a, b);
                                } else if (f_ResolveActorPairCylinderContactClass(a, b, 0) == 2) {
                                    a[0x29] = 1;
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

#define H(p,o) (*(s16 *)((u8 *)(p) + (o)))
#define U(p,o) (*(u16 *)((u8 *)(p) + (o)))
#define BF870 ((u8 *)&g_GameState)
static inline u8 *GS04(void)
{
    return (u8 *)&g_GameState;
}
void func_8010F1CC(u8 *a) {
    u8 **l = g_ActorListA;
    u8 *b;
    s32 r;
    s32 r2;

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
                func_8010DEF0(a, b);
            }
            continue;
        }
        switch (b[2]) {
        case 0xB:
            func_8010AC8C(a, b);
            break;
        case 8:
            f_ResolveTombaType8ActorContact(a, b);
            break;
        case 0x11:
            func_8010C320(a, b);
            break;
        case 0x1C:
            r = f_ClassifyTombaActorCylinderContact(a, b, 1);
            if (r < 0) {
                break;
            }
            if (a[0x164] == 0xC) {
                f_ResolveTombaActorImpactResponse(a, b, r, 4);
            } else if (b[0x5E] == 1 && r == 3 && a[0] == 1) {
                if (H(a, 0x16E) == 0) {
                    break;
                }
                if (g_ScriptedInteractionMode_u8 != 0) {
                    break;
                }
                if (U(a, 0x17E) & 0x200) {
                    break;
                }
                a[0] |= 2;
                b[0] = 2;
                b[0x5E] = 2;
                a[5] = 0x18;
                a[6] = 0;
                a[7] = 0;
            } else {
                f_ResolveTombaActorImpactResponse(a, b, r, 1);
            }
            g_ActorLoopCount = 0;
            break;
        case 0x27:
            f_ResolveTombaType7ActorContact(a, b);
            break;
        case 0x1B:
            func_8010BA18(a, b);
            break;
        case 0xD:
            func_8010B8A0(a, b);
            break;
        case 0x28:
            if (f_ResolveTombaRadialContactAndSide(a, b) != 0) {
                a[0x2B] = g_ContactAngle_s32 >> 4;
                if (f_TryApplyTombaActorDamage(a, 0, 1, 1) != 0 && !(a[0x177] & 2) && (U(a, 0x17E) & 0x30)) {
                    a[5] = 0;
                    a[6] = 4;
                    a[7] = 0;
                    a[0] |= 8;
                }
            }
            break;
        case 0x29:
            if (func_80023548(a, b) != 0) {
                b[0x5E] = 1;
            }
            break;
        case 0x2A:
            func_8010BC80(a, b);
            break;
        case 0x30:
            if (U(a, 0x17E) & 0x200) {
                break;
            }
            if (b[0x5E] != 0) {
                if (f_TestActorCylinderOverlap(a, b) != 0 && a[4] == 1 && a[5] != 0x13) {
                    s32 t = g_ContactAngle_s32;
                    a[5] = 0x13;
                    a[6] = 0;
                    a[7] = 0;
                    a[0x2B] = t >> 4;
                }
            } else {
                f_ResolveTombaConfiguredActorContact(a, b, 2);
            }
            break;
        case 0x31:
            if (U(a, 0x17E) & 0x200) {
                break;
            }
            if (f_TestActorCylinderOverlap(a, b) != 0) {
                a[0x2B] = g_ContactAngle_s32 >> 4;
                f_TryApplyTombaActorDamage(a, b, 1, 0);
                b[0x2B] = 1;
            }
            break;
        case 0x43:
            if (U(a, 0x17E) & 0x200) {
                break;
            }
            if (f_TestActorCylinderOverlap(a, b) != 0) {
                a[0x2B] = g_ContactAngle_s32 >> 4;
                if (b[0] & 8) {
                    if (GS04()[0x265] == 0) {
                        f_TryApplyTombaActorDamage(a, b, 1, 1);
                    }
                } else {
                    if (GS04()[0x265] == 0) {
                        f_TryApplyTombaActorDamage(a, b, 1, 0);
                    }
                    b[0] = 2;
                    b[4] = 2;
                    b[5] = 2;
                    b[6] = 0;
                }
            }
            break;
        case 0x34:
            r2 = func_8010C8B4(a, b);
            if (r2 >= 0 && (GS04()[0x19A] & 0xF) >= 2) {
                if (r2 == 1) {
                    H(a, 0x142) = -0x300;
                } else {
                    H(a, 0x142) = -0x100;
                    a[0x16A] = 0xA;
                }
            }
            break;
        case 0x33:
            func_8010B168(a, b);
            break;
        case 0x23:
            func_8010B2FC(a, b, 1);
            break;
        case 0x24:
        case 0x25:
            func_8010B2FC(a, b, 0);
            break;
        case 0x4E:
            if (func_8001F054(a, b) == 2 && !(U(a, 0x17E) & 0x200)) {
                a[0x2B] = g_ContactAngle_s32 >> 4;
                f_TryApplyTombaActorDamage(a, b, 1, 1);
            }
            break;
        case 0x26:
        case 0x47:
        case 0x56:
        case 0xCF:
            f_ResolveTombaConfiguredActorContact(a, b, 0);
            break;
        }
    }
}

extern u8 g_ActorListBCount;
extern s32 func_8010B45C();
extern s32 f_ResolveActorAgainstPartCylinderContact();
extern s32 f_ArmTombaFacingInteraction44();
extern void func_8010CDB4();
extern s32 func_8010DB48();
extern s32 f_ResolveTombaPlaneTransitionActorContact();
extern s32 f_TestAndMarkTombaActorCylinderOverlap();
extern s32 func_8001EC3C();
extern s32 func_8010C8B4();
extern s32 f_ResolveTombaType12ActorContact();
extern s32 f_ResolveTombaRadialContactAndSide();
extern void func_8010C03C();
extern void func_80023764();
extern void func_8010CBFC();
extern void func_8010A514();
extern s32 f_ArmTombaFacingInteraction45();
/* func_80111398, inlined */
static inline void Grab(u8 *t, u8 *b)
{
    s32 r = f_ResolveActorAgainstPartCylinderContact(t, b, W(b, 0xC0));

    if (r == 1 && g_ScriptedInteractionMode_u8 == 0 && t[0x16A] == 8 && (U(t, 0x17E) & 0x30)) {
        if (t[0x147] == (t[0x5F] & 1)) {
            H(t, 0x156) = 0x28;
            H(t, 0x152) = U(b, 0x80) + U(t, 0x80) - 0xC;
            t[0x164] = r;
            t[0x15C] = 0;
            W(t, 0x158) = (s32)b;
            W(t, 0x10) = W(b, 0xC0);
            t[0x145] = 0;
            t[0x144] = 0;
            H(t, 0x44) = 0;
            t[5] = 4;
            t[6] = 0;
            t[7] = 0;
            g_SceneState_u8Array[0x16] = 0;
            f_PlaySoundEffect(5, 0, 0);
            g_ActorLoopCount = 0;
        } else if (t[0x147] == 0) {
            H(t, 0x44) = 0x1400;
        } else {
            H(t, 0x44) = -0x1400;
        }
    }
}
void func_8010F75C(u8 *a)
{
    u8 *b;
    u8 **p;
    s32 r;

    p = g_ActorListB;
    for (g_ActorLoopCount = g_ActorListBCount; g_ActorLoopCount != 0;) {
        b = *p;
        g_ActorLoopCount--;
        p++;
        if (!(b[0] & 1)) continue;
        switch (b[2]) {
        case 3:
            func_8010B45C(a, b, W(b, 0xC0));
            break;
        case 1:
            Grab(a, b);
            break;
        case 14:
        case 15:
        case 57:
            f_ArmTombaFacingInteraction44(a, b);
            break;
        case 8:
            func_8010CDB4(a, b, W(b, 0xC0));
            break;
        case 17:
            func_8010DB48(a, b, W(b, 0xC0));
            break;
        case 12:
            f_ResolveTombaPlaneTransitionActorContact(a, b);
            break;
        case 68:
            if (b[0] & 2) break;
            if (f_TestActorCylinderOverlap(a, b) == 0) break;
            if (g_SceneState_u8Array[0xE] == 0 || a[0x164] == 4) {
                b[0x29] = 1;
                break;
            }
            if (H(b, 0x32) > H(a, 0x32)) {
                H(a, 0x32) = U(b, 0x32);
            }
            break;
        case 24:
            f_TestAndMarkTombaActorCylinderOverlap(a, b);
            break;
        case 45:
            if (func_8001EC3C(a, b) != 1) break;
            if ((a[0x5F] & 1) != a[0x147]) break;
            if (a[0x46] != 0xC6) break;
            b[0x5F] = a[0x5F];
            a[0x5F] |= 8;
            break;
        case 43:
            r = func_8010C8B4(a, b);
            if (r < 0) break;
            if (r == 1) {
                if (a[0x5F] & 1) {
                    H(a, 0x142) = 0x300;
                } else {
                    H(a, 0x142) = -0x300;
                }
                break;
            }
            if (b[3] == 8) {
                H(a, 0x142) = 0x100;
            } else if (b[3] == 6) {
                H(a, 0x142) = -0x100;
            } else if (f_TestWrappedAngleSide(*(s16 *)&g_ContactAngle_s32, H(a, 0x140), 1) != 0) {
                H(a, 0x142) = 0x100;
            } else {
                H(a, 0x142) = -0x100;
            }
            a[0x16A] = 0xA;
            break;
        case 18:
        case 37:
            f_ResolveTombaType12ActorContact(a, b);
            break;
        case 53:
            f_ResolveTombaRadialContactAndSide(a, b);
            break;
        case 49:
            func_8010C03C(a, b);
            break;
        case 31:
        case 46:
        case 73:
            func_80023764(a, b);
            break;
        case 64:
            func_8010CBFC(a, b);
            break;
        case 69:
            r = func_8001EC3C(a, b);
            if (r < 0) break;
            if (r != 1) break;
            b[0x5E] = a[0x5F];
            if (b[0x5E] & 1) break;
            if ((a[0x5F] & 1) != a[0x147]) break;
            if (a[0x46] != 0xC6) break;
            a[0x5F] |= 8;
            b[0x5E] |= 8;
            g_SceneState_u8Array[0x16] = 0;
            break;
        case 101:
            func_8010A514(a, b);
            break;
        case 75:
            f_ArmTombaFacingInteraction45(a, b);
            break;
        }
    }
}

extern s16 g_ActorListACount_s16;
extern u8 *g_ActiveWorldActors;
/* func_80110BD0, inlined */
static inline void inl_80110BD0(u8 *a, u8 *b)
{
    if (f_TestActorCylinderOverlap(a, b) != 0) {
        if (b[0] & 4) {
            f_ApplyActiveColliderImpactResponse(a, b, 0, 0);
            b[0x2B] = 4;
            return;
        }
        if (!(f_ApplyActiveColliderBlockingResponse(a, b, 0, 0) & 0x80)) {
            g_ActorLoopCount = 0;
        }
    }
}
void func_8010FBEC(void)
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
                    case 17:
                        func_8010C588(a, b);
                        break;
                    case 28:
                        f_ResolveActiveColliderConfiguredStaticContact(a, b, 2);
                        break;
                    case 39:
                        f_ResolveActiveColliderConfiguredStaticContact(a, b, 1);
                        break;
                    case 13:
                        f_ResolveActiveColliderStaticActorContact(a, b, 0);
                        break;
                    case 27:
                        if (f_TestActorCylinderOverlap(a, b) != 0) {
                            switch (a[2]) {
                            case 0:
                            case 1:
                            case 3:
                            case 7:
                                f_ApplyActiveColliderBlockingResponse(a, b, 0, 0);
                                b[0] = 2;
                                g_ActorLoopCount = 0;
                                break;
                            case 2:
                            case 4:
                            case 5:
                            case 6:
                            case 10:
                                f_ApplyActiveColliderImpactResponse(a, b, 0, 0);
                                g_ActorLoopCount = 0;
                                break;
                            case 8:
                                do {
                                    f_ApplyActiveColliderBlockingResponse(a, b, 0, 0);
                                    b[0] = 2;
                                    a[0x2B] = 2;
                                } while (0);
                                g_ActorLoopCount = 0;
                                break;
                            case 9:
                                f_ApplyActiveColliderBlockingResponse(a, b, 0, 0);
                                b[0] = 2;
                                break;
                            }
                        }
                        break;
                    case 40:
                        if (f_TestActorCylinderOverlap(a, b) != 0) {
                            if (b[0x5E] != 0) {
                                f_ApplyActiveColliderImpactResponse(a, b, 0, 0);
                            } else {
                                f_ApplyActiveColliderBlockingResponse(a, b, 0, 5);
                            }
                            g_ActorLoopCount = 0;
                        }
                        break;
                    case 41:
                        inl_80110BD0(a, b);
                        break;
                    case 49:
                        if (f_TestActorCylinderOverlap(a, b) != 0) {
                            s32 r = f_ApplyActiveColliderBlockingResponse(a, b, 0, 0);
                            b[0x2B] = 2;
                            if (!(r & 0x80)) {
                                g_ActorLoopCount = 0;
                            }
                        }
                        break;
                    case 52:
                        f_ResolveActiveColliderStaticActorContact(a, b, 1);
                        break;
                    case 67:
                        func_8010E6DC(a, b);
                        break;
                    case 35:
                    case 36:
                    case 37:
                        func_80021DF4(a, b);
                        break;
                    case 42:
                    case 48:
                    case 51:
                        f_ResolveActiveColliderActorContact(a, b, 0);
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
extern void func_8010D270();
extern s32 f_ResolveActiveColliderOffsetActorContact();
extern s32 f_ApplyActiveColliderBlockingResponse();
extern void func_8010A668();
extern s32 f_ResolveActiveColliderActorContact();
/* func_801115D0, inlined */
static inline s32 Hit1(u8 *a, u8 *b, u8 *c)
{
    u8 *p = a + 0x60;
    s32 r;
    s32 s;
    s32 t;

    if (f_TestActorAgainstPartCylinderOverlap(a, b, c) == 0) {
        return 0;
    }
    if (b[3] >= 0x62) {
        r = f_ApplyActiveColliderImpactResponse(a, b, c, 0);
    } else {
        if (a[0x5F] == 0x10) {
            s = (rcos(*(s16 *)(p + 8) + 0x800) * (*(s16 *)(a + 0x80) + *(s16 *)(b + 0x80))) >> 12;
            t = (rsin(*(s16 *)(p + 8) + 0x800) * (*(s16 *)(a + 0x80) + *(s16 *)(b + 0x80))) >> 12;
            *(s16 *)(a + 0x2E) = *(s16 *)(c + 0x2C) + s;
            *(s16 *)(a + 0x36) = *(s16 *)(c + 0x34) - t;
        }
        r = f_ApplyActiveColliderImpactResponse(a, b, c, 0x1200);
    }
    if (b[3] != 3) {
        b[0x2B] = 1;
    } else if (r == 0) {
        b[0x2B] = 1;
    }
    g_ActorLoopCount = 0;
    return 1;
}
/* func_80110FD8, inlined */
static inline void Hit55(u8 *a, u8 *b)
{
    s32 k;
    s32 v;

    if (f_TestActorCylinderOverlap(a, b) == 0) {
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
/* func_801110B8, inlined */
static inline void Hit43(u8 *a, u8 *b)
{
    if (f_TestActorCylinderOverlap(a, b) != 0) {
        if (f_ApplyActiveColliderBlockingResponse(a, b, 0, 0) & 0x80) {
            a[0x2B] = 2;
        }
        g_ActorLoopCount = 0;
    }
}
void func_8010FF6C(void)
{
    u8 *a;
    u8 *b;
    u8 **p;
    s32 r;

    if (*(s16 *)&g_ActorListBCount == 0) return;
    for (a = g_ActiveWorldActors; a != 0; a = *(u8 **)(a + 0x24)) {
        if (!(a[0] & 1)) continue;
        if (a[0x2B] != 0) continue;
        p = g_ActorListB;
        for (g_ActorLoopCount = g_ActorListBCount; g_ActorLoopCount != 0;) {
            b = *p;
            g_ActorLoopCount--;
            p++;
            if (!(b[0] & 1)) continue;
            switch (b[2]) {
            case 3:
                if (f_TestActorAgainstPartCylinderBounds(a, b, W(b, 0xC0)) != 0) {
                    f_ApplyActiveColliderImpactResponse(a, b, W(b, 0xC0), 0x400);
                    {
                        s32 t = g_ContactAngle_s32;
                        b[0x2B] = 1;
                        b[0x46] = t >> 4;
                    }
                    if (a[0x5E] != 0) b[0x2B] = 0x81;
                    g_ActorLoopCount = 0;
                }
                break;
            case 1:
                if (a[2] != 0 && b == D_800E7FD8) break;
                Hit1(a, b, *(u8 **)(b + 0xC0));
                break;
            case 17:
                f_ResolveActiveColliderConfiguredPartContact(a, b, W(b, 0xC0), 0x200);
                break;
            case 8:
                func_8010D270(a, b, W(b, 0xC0));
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
                    b[0x2B] = 1;
                    if (!(r & 0x80)) {
                        g_ActorLoopCount = 0;
                    }
                }
                break;
            case 101:
                func_8010A668(a, b);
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
u8 *func_801103F0(u8 *a)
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
                if (f_TestTombaSupportPointAgainstPartBounds(a, b, *(void **)(b + 0xC0)) != 0) {
                    b[0x29] = 1;
                    *(s16 *)(a + 0x152) = *(u16 *)(b + 0x80) + *(u16 *)(a + 0x80) - 12;
                    if (b[3] == 0x63) {
                        g_ScriptedInteractionMode_u8 = 2;
                        a[4] = 4;
                        a[0x164] = 1;
                        g_ScriptedButtonsPressed = 0;
                        g_ScriptedButtonsHeld = 0;
                    } else if (b[3] == 0 || b[3] == 0x62) {
                        a[0x164] = 1;
                    } else {
                        a[0x164] = 9;
                    }
                    a[0x15C] = 0;
                    D_1F800080_u8Ptr = b;
                    g_ActorLoopCount = 0;
                }
                break;
            case 17:
                if (f_TestTombaSupportPointAgainstPartBounds(a, b, *(void **)(b + 0xC0)) != 0) {
                    b[0x29] = 1;
                    a[0x164] = 3;
                    D_1F800080_u8Ptr = b;
                    g_ActorLoopCount = 0;
                }
                break;
            case 8:
                func_8010D700(a, b, *(void **)(b + 0xC0));
                break;
            case 53:
                if (f_TestTombaSupportPointAgainstPartBounds(a, b, *(void **)(b + 0xC0)) != 0) {
                    s16 t;

                    D_800BF81E = 0;
                    b[0x29] = 1;
                    t = *(u16 *)(b + 0x80) + *(u16 *)(a + 0x80) - 12;
                    a[0x164] = 0x81;
                    a[0x15C] = 0;
                    D_1F800080_u8Ptr = b;
                    g_ActorLoopCount = 0;
                    *(s16 *)(a + 0x152) = t;
                }
                break;
            }
        }
    }
    return D_1F800080_u8Ptr;
}

extern u8 g_InsideWeaponlessInterior;
void func_80110608(void) {
    u8 *g = g_Tomba;

    f_PrepareTombaCollisionFrame(g);
    switch (g_Tomba[0]) {
    case 8:
        f_ResolveTombaClass5ActorContacts(g);
        break;
    default:
    case 1:
    case 3:
    case 4:
    case 5:
    case 7:
        f_ResolveTombaClass5ActorContacts(g);
        func_8010F1CC(g);
    case 2:
        if (*(u32 *)(g + 0x158) < 2) {
            func_8010F75C(g);
        }
    case 0:
    case 6:
        break;
    }
    f_ResolveFlag40ActorClass5Contacts();
    func_8010FBEC();
    func_8010FF6C();
    func_8010E0FC();
    func_8010E9AC();
    func_8010EDB0();
    if (g_InsideWeaponlessInterior) {
        func_8010AEA8(g);
    } else if (g_ScriptedInteractionMode_u8 == 0) {
        func_8010B024(g);
    }
}

extern void *D_1F800080;
void func_80110714(u8 *a, u8 *b)
{
    if (f_TestTombaSupportPointAgainstPartBounds(a, b, *(void **)(b + 0xC0)) != 0) {
        b[0x29] = 1;
        a[0x164] = 3;
        D_1F800080 = b;
        g_ActorLoopCount = 0;
    }
}

void func_8011076C(u8 *a0, u8 *a1)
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

void func_80110800(u8 *a, u8 *b)
{
    switch (a[2]) {
    case 1:
    case 7:
        f_ApplyActiveColliderBlockingResponse(a, b, 0, 0);
        b[0] = 2;
        g_ActorLoopCount = 0;
        break;
    case 0:
    case 3:
        f_ApplyActiveColliderBlockingResponse(a, b, 0, 0);
        b[0] = 2;
        g_ActorLoopCount = 0;
        break;
    case 2:
    case 4:
    case 5:
    case 6:
    case 10:
        f_ApplyActiveColliderImpactResponse(a, b, 0, 0);
        g_ActorLoopCount = 0;
        break;
    case 8:
        f_ApplyActiveColliderBlockingResponse(a, b, 0, 0);
        b[0] = 2;
        a[0x2B] = 2;
        g_ActorLoopCount = 0;
        break;
    case 9:
        f_ApplyActiveColliderBlockingResponse(a, b, 0, 0);
        b[0] = 2;
        break;
    }
}

void func_80110900(void) {
    if (g_InsideWeaponlessInterior != 0) {
        func_8010AEA8();
        return;
    }
    if (*(u8 *)0x1F800137 == 0) {
        ((void (*)())func_8010B024)();
    }
}

void func_80110950(u8 *a, u8 *b) {
    s32 r;

    if (f_TestActorCylinderOverlap(a, b) != 0) {
        r = f_ApplyActiveColliderImpactResponse(a, b, 0, 0);
        b[0x2B] = 1;
        if (!(r & 0x80)) {
            g_ActorLoopCount = 0;
        }
    }
}

void func_801109B0(u8 *a, u8 *b)
{
    s32 v;

    if (f_TestActorAgainstPartCylinderBounds(a, b, *(void **)(b + 0xC0)) != 0) {
        f_ApplyActiveColliderImpactResponse(a, b, *(void **)(b + 0xC0), 0x400);
        v = g_ContactAngle_s32;
        b[0x2B] = 1;
        b[0x46] = v >> 4;
        if (a[0x5E] != 0) {
            b[0x2B] = 0x81;
        }
        g_ActorLoopCount = 0;
    }
}

void func_80110A30(u8 *a, u8 *b)
{
    if (f_ResolveTombaRadialContactAndSide(a, b) != 0) {
        a[0x2B] = g_ContactAngle_s32 >> 4;
        if (f_TryApplyTombaActorDamage(a, 0, 1, 1) != 0 && !(a[0x177] & 2) && (*(u16 *)(a + 0x17E) & 0x30)) {
            a[5] = 0;
            a[6] = 4;
            a[7] = 0;
            a[0] |= 8;
        }
    }
}

void func_80110AC4(u8 *a, u8 *b)
{
    if (f_TestActorCylinderOverlap() == 0) {
        return;
    }
    switch (a[2]) {
    case 1:
    case 7:
        f_ApplyActiveColliderBlockingResponse(a, b, 0, 0);
        b[0] = 2;
        g_ActorLoopCount = 0;
        break;
    case 0:
    case 3:
        f_ApplyActiveColliderBlockingResponse(a, b, 0, 0);
        b[0] = 2;
        g_ActorLoopCount = 0;
        break;
    case 2:
    case 4:
    case 5:
    case 6:
    case 10:
        f_ApplyActiveColliderImpactResponse(a, b, 0, 0);
        g_ActorLoopCount = 0;
        break;
    case 8:
        f_ApplyActiveColliderBlockingResponse(a, b, 0, 0);
        b[0] = 2;
        a[0x2B] = 2;
        g_ActorLoopCount = 0;
        break;
    case 9:
        f_ApplyActiveColliderBlockingResponse(a, b, 0, 0);
        b[0] = 2;
        break;
    }
}

void func_80110BD0(u8 *a, u8 *b)
{
    if (f_TestActorCylinderOverlap(a, b) != 0) {
        if (b[0] & 4) {
            f_ApplyActiveColliderImpactResponse(a, b, 0, 0);
            b[0x2B] = 4;
            return;
        }
        if (!(f_ApplyActiveColliderBlockingResponse(a, b, 0, 0) & 0x80)) {
            g_ActorLoopCount = 0;
        }
    }
}

void func_80110C58(u8 *a, u8 *b) {
    if (f_TestActorCylinderOverlap(a, b) != 0) {
        if (b[0x5E] != 0) {
            f_ApplyActiveColliderImpactResponse(a, b, 0, 0);
        } else {
            f_ApplyActiveColliderBlockingResponse(a, b, 0, 5);
        }
        g_ActorLoopCount = 0;
    }
}

void func_80110CD0(u8 *a, u8 *b)
{
    s32 r = func_8001EC3C(a, b);
    u8 v;

    if (r < 0) {
        return;
    }
    if (r == 1) {
        b[0x5E] = v = a[0x5F];
        if (!(v & 1)) {
            if ((a[0x5F] & 1) == a[0x147] && a[0x46] == 0xC6) {
                a[0x5F] |= 8;
                b[0x5E] |= 8;
                D_800BF81E = 0;
            }
        }
    }
}

extern s16 g_ContactAngle_s16;
void func_80110D6C(u8 *a, u8 *b)
{
    s32 r = func_8010C8B4(a, b);

    if (r < 0) {
        return;
    }
    if (r == 1) {
        if (a[0x5F] & 1) {
            *(s16 *)(a + 0x142) = 0x300;
        } else {
            *(s16 *)(a + 0x142) = -0x300;
        }
        return;
    }
    if (b[3] == 8) {
        *(s16 *)(a + 0x142) = 0x100;
    } else if (b[3] != 6 && f_TestWrappedAngleSide(g_ContactAngle_s16, *(s16 *)(a + 0x140), 1) != 0) {
        *(s16 *)(a + 0x142) = 0x100;
    } else {
        *(s16 *)(a + 0x142) = -0x100;
    }
    a[0x16A] = 0xA;
}

extern u8 D_800BFA0A;
void func_80110E20(void *arg0) {
    s32 temp_v0;

    temp_v0 = func_8010C8B4();
    if ((temp_v0 >= 0) && ((u32) (D_800BFA0A & 0xF) >= 2U)) {
        if (temp_v0 == 1) {
            M2C_FIELD(arg0, s16 *, 0x142) = -0x300;
            return;
        }
        M2C_FIELD(arg0, s16 *, 0x142) = -0x100;
        M2C_FIELD(arg0, s8 *, 0x16A) = 0xA;
    }
}

#define W(p, o) (*(s32 *)((u8 *)(p) + (o)))
#define P_7be1(p, o) (*(u8 **)((u8 *)(p) + (o)))
extern s32 f_ClassifyTombaActorCylinderContact();
void func_80110E88(u8 *a, u8 *b) {
    s32 r = f_ClassifyTombaActorCylinderContact(a, b, 1);
    if (r < 0) {
        return;
    }
    if (a[0x164] == 0xC) {
        f_ResolveTombaActorImpactResponse(a, b, r, 4);
    } else if (b[0x5E] == 1 && r == 3 && a[0] == 1) {
        if (H(a, 0x16E) == 0) {
            return;
        }
        if (g_ScriptedInteractionMode_u8 != 0) {
            return;
        }
        if (UH(a, 0x17E) & 0x200) {
            return;
        }
        a[0] |= 2;
        b[0] = 2;
        b[0x5E] = 2;
        a[5] = 0x18;
        a[6] = 0;
        a[7] = 0;
    } else {
        f_ResolveTombaActorImpactResponse(a, b, r, 1);
    }
    g_ActorLoopCount = 0;
}

void func_80110F88(s32 arg0, M2C_UNK arg1) {
    if (f_TestActorCylinderOverlap() != 0) {
        f_ApplyActiveColliderBlockingResponse(arg0, arg1, 0, 5);
        *((s8 *)g_ActorLoopCount_u8) = 0;
    }
}

void func_80110FD8(u8 *a, u8 *b)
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

void func_801110B8(u8 *a, u8 *b) {
    if (f_TestActorCylinderOverlap(a, b) != 0) {
        if (f_ApplyActiveColliderBlockingResponse(a, b, 0, 0) & 0x80) {
            a[0x2B] = 2;
        }
        g_ActorLoopCount = 0;
    }
}

void func_80111118(u8 *a, u8 *b) {
    if (!(M2C_FIELD(a, u16 *, 0x17E) & 0x200) && f_TestActorCylinderOverlap(a, b) != 0) {
        a[0x2B] = g_ContactAngle_s32 >> 4;
        f_TryApplyTombaActorDamage(a, b, 1, 0);
        b[0x2B] = 1;
    }
}

void func_8011118C(u8 *a, u8 *b) {
    s32 r;

    if (f_TestActorCylinderOverlap(a, b) != 0) {
        r = f_ApplyActiveColliderBlockingResponse(a, b, 0, 0);
        b[0x2B] = 2;
        if (!(r & 0x80)) {
            g_ActorLoopCount = 0;
        }
    }
}

void func_801111EC(void *arg0, void *arg1) {
    u8 temp_a0;

    if (func_8001EC3C() == 1) {
        temp_a0 = M2C_FIELD(arg0, u8 *, 0x5F);
        if (((temp_a0 & 1) == M2C_FIELD(arg0, u8 *, 0x147)) && (M2C_FIELD(arg0, u8 *, 0x46) == 0xC6)) {
            M2C_FIELD(arg1, u8 *, 0x5F) = temp_a0;
            M2C_FIELD(arg0, u8 *, 0x5F) = (u8) (M2C_FIELD(arg0, u8 *, 0x5F) | 8);
        }
    }
}

void func_80111260(u8 *a, u8 *b)
{
    if (f_TestTombaSupportPointAgainstPartBounds(a, b, *(void **)(b + 0xC0)) != 0) {
        b[0x29] = 1;
        *(s16 *)(a + 0x152) = *(u16 *)(b + 0x80) + *(u16 *)(a + 0x80) - 12;
        if (b[3] == 0x63) {
            g_ScriptedInteractionMode_u8 = 2;
            a[4] = 4;
            a[0x164] = 1;
            g_ScriptedButtonsPressed = 0;
            g_ScriptedButtonsHeld = 0;
        } else if (b[3] == 0 || b[3] == 0x62) {
            a[0x164] = 1;
        } else {
            a[0x164] = 9;
        }
        a[0x15C] = 0;
        D_1F800080_u8Ptr = b;
        g_ActorLoopCount = 0;
    }
}

void func_80111320(u8 *a, u8 *b) {
    s16 t;

    if (f_TestTombaSupportPointAgainstPartBounds(a, b, M2C_FIELD(b, u8 **, 0xC0)) != 0) {
        D_800BF81E = 0;
        b[0x29] = 1;
        t = M2C_FIELD(b, s16 *, 0x80) + M2C_FIELD(a, s16 *, 0x80);
        a[0x164] = 0x81;
        a[0x15C] = 0;
        D_1F800080_u8Ptr = b;
        g_ActorLoopCount = 0;
        M2C_FIELD(a, s16 *, 0x152) = t - 0xC;
    }
}

#define W(p, o) (*(s32 *)((u8 *)(p) + (o)))
#define PP(p, o) (*(u8 **)((u8 *)(p) + (o)))
void func_80111398(u8 *t, u8 *b)
{
    s32 r = f_ResolveActorAgainstPartCylinderContact(t, b, W(b, 0xC0));

    if (r == 1 && g_ScriptedInteractionMode_u8 == 0 && t[0x16A] == 8 && (UH(t, 0x17E) & 0x30)) {
        if (t[0x147] == (t[0x5F] & 1)) {
            H(t, 0x156) = 0x28;
            H(t, 0x152) = UH(b, 0x80) + UH(t, 0x80) - 0xC;
            t[0x164] = r;
            t[0x15C] = 0;
            PP(t, 0x158) = b;
            W(t, 0x10) = W(b, 0xC0);
            t[0x145] = 0;
            t[5] = 4;
            t[0x144] = 0;
            H(t, 0x44) = 0;
            t[6] = 0;
            t[7] = 0;
            D_800BF81E = 0;
            f_PlaySoundEffect(5, 0, 0);
            g_ActorLoopCount = 0;
        } else if (t[0x147] == 0) {
            H(t, 0x44) = 0x1400;
        } else {
            H(t, 0x44) = -0x1400;
        }
    }
}

s32 func_801114A0(s32 arg0, s32 arg1) {
    return func_8010DB48(arg0, arg1, M2C_FIELD(arg1, s32 *, 0xC0));
}

void func_801114C4(u8 *a, u8 *b)
{
    if (!(*(u16 *)(a + 0x17E) & 0x200)) {
        if (b[0x5E] != 0) {
            if (f_TestActorCylinderOverlap(a, b) != 0 && a[4] == 1 && a[5] != 0x13) {
                s32 v = g_ContactAngle_s32;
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

void func_80111560(u8 *a, u8 *b) {
    if (func_8001F054(a, b) == 2 && !(M2C_FIELD(a, u16 *, 0x17E) & 0x200)) {
        a[0x2B] = g_ContactAngle_s32 >> 4;
        f_TryApplyTombaActorDamage(a, b, 1, 1);
    }
}

s32 func_801115D0(u8 *a, u8 *b, u8 *c)
{
    u8 *p = a + 0x60;
    s32 r;
    s32 s;
    s32 t;

    if (f_TestActorAgainstPartCylinderOverlap(a, b, c) == 0) {
        return 0;
    }
    if (b[3] >= 0x62) {
        r = f_ApplyActiveColliderImpactResponse(a, b, c, 0);
    } else {
        if (a[0x5F] == 0x10) {
            s = (rcos(*(s16 *)(p + 8) + 0x800) * (*(s16 *)(a + 0x80) + *(s16 *)(b + 0x80))) >> 12;
            t = (rsin(*(s16 *)(p + 8) + 0x800) * (*(s16 *)(a + 0x80) + *(s16 *)(b + 0x80))) >> 12;
            *(s16 *)(a + 0x2E) = *(s16 *)(c + 0x2C) + s;
            *(s16 *)(a + 0x36) = *(s16 *)(c + 0x34) - t;
        }
        r = f_ApplyActiveColliderImpactResponse(a, b, c, 0x1200);
    }
    if (b[3] != 3 || r == 0) {
        b[0x2B] = 1;
    }
    g_ActorLoopCount = 0;
    return 1;
}

void func_80111710(u8 *a)
{
    u8 **l = g_ActorListA;
    u8 *p;
    g_ActorLoopCount = g_ActorListACount;
    while (g_ActorLoopCount != 0) {
        p = *l;
        g_ActorLoopCount--;
        l++;
        if ((p[0] & 1) && p[2] == 8) {
            f_SnapActorOntoCylinderTop(a, p);
        }
    }
}

void func_801117C0(u8 *a, s32 b) {
    s32 r = f_ResolveActorPairCylinderContactClass(a, b, 1);

    if (r < 0) {
        return;
    }
    if (r == 0) {
        a[0x5F] = f_TestWrappedAngleSide(g_ContactAngle_s16, M2C_FIELD(a, s16 *, 0x60), 1) + 2;
    } else if (r == 2) {
        a[0x29] = 1;
    }
}

extern u16 g_PurifiedAreas;
typedef struct { u8 pad[0x48]; s32 unk48; } AreaState808;
extern AreaState808 g_SceneState;
s32 func_80111828(u8 *a, s32 b) {
    if (f_ResolveActorPairCylinderContactClass(a, b, 3) < 0) {
        return 0;
    }
    a[0x5F] = f_TestWrappedAngleSide(g_ContactAngle_s16, M2C_FIELD(a, s16 *, 0x60), 1) + 2;
    return 1;
}

extern s32 f_ResolveActorPairCylinderContactClass();
void func_8011187C(u8 *a, u8 *b) {
    s32 r = f_ResolveActorPairCylinderContactClass(a, b, 4);
    if (r < 0) {
        return;
    }
    if (a[3] == 4) {
        if (r == 0) {
            a[0x5F] = f_TestWrappedAngleSide(g_ContactAngle_s16, *(s16 *)(a + 0x60), 1) + 2;
            return;
        }
        if (r != 2) {
            return;
        }
        if (D_1F80008C_s32 < *(s16 *)(a + 0x80) + *(s16 *)(b + 0x80) - 0x28) {
            a[0x29] = 1;
            return;
        }
    }
    a[0x5F] = a[0xBE] + 2;
}

extern s8 g_ContactAngle[];
void func_80111934(void *arg0, void *arg1) {
    if (!(M2C_FIELD(arg0, u16 *, 0x17E) & 0x200) && (f_TestActorCylinderOverlap() != 0)) {
        M2C_FIELD(arg0, s8 *, 0x2B) = (s8) ((s32) *((s32 *)g_ContactAngle) >> 4);
        if (M2C_FIELD(arg1, u8 *, 0) & 8) {
            if (D_800BFAD5 == 0) {
                f_TryApplyTombaActorDamage(arg0, arg1, 1, 1);
            }
        } else {
            if (D_800BFAD5 == 0) {
                f_TryApplyTombaActorDamage(arg0, arg1, 1, 0);
            }
            M2C_FIELD(arg1, u8 *, 0) = 2U;
            M2C_FIELD(arg1, s8 *, 4) = 2;
            M2C_FIELD(arg1, s8 *, 5) = 2;
            M2C_FIELD(arg1, s8 *, 6) = 0;
        }
    }
}

extern void *g_FileTableEntry10;
extern u8 D_80144360[];
void func_80111A04(u8 *a, u8 *b) {
    u8 *g;

    if (func_800240FC(a, b) != 0) {
        g = g_Tomba;
        if ((g[0x78] == 0 || a != M2C_FIELD(g, u8 **, 0x10)) && a[4] < 3) {
            a[0] = 2;
            a[4] = 3;
        }
    }
}

#define PH(o) (*(s16 *)(p + (o)))
extern s32 D_1F800184;
extern u8 D_1F80019C;
extern u16 D_1F800210;
void func_801127AC(void);
void func_80111A74(void) {
    u8 *p = g_Tomba;
    u8 *g;

    f_ResetTombaControlState(p);
    g = g_SceneState_u8Array;
    g[0xE] = 1;
    D_1F800184 = 0;
    switch (g[0xF]) {
    case 0:
        p[0x2A] = 0x2B;
        PH(0x2E) = 0x1280;
        PH(0x32) = -0x1DB0;
        p[0x16B] = 0;
        p[0x146] = 0;
        PH(0x36) = 0x2799;
        f_DetachTombaFromSupport(p, 0);
        g[0x39] = 0;
        D_1F80019C = 3;
        f_StartCooperativeWorker(func_801127AC, 0x1A, 0, 3);
        D_1F80019C = 0;
        break;
    case 1:
        p[0x16B] = 8;
        p[5] = 0x24;
        p[6] = 0;
        D_1F80019C = 3;
        D_1F800210 = MEMBER_AT(u16, p, 0x140);
        f_StartCooperativeWorker(func_801127AC, 0x1C, 0, 3);
        D_1F80019C = 0;
        break;
    case 2:
        p[0x16B] = 8;
        p[5] = 0x24;
        p[6] = 5;
        D_1F80019C = 3;
        D_1F800210 = MEMBER_AT(u16, p, 0x140);
        f_StartCooperativeWorker(func_801127AC, 0x18, 0, 3);
        D_1F80019C = 0;
        break;
    default:
        p[0x16B] = 8;
        p[5] = 0x24;
        p[6] = 0;
        D_1F800210 = MEMBER_AT(u16, p, 0x140);
        break;
    }
    f_PlayAreaBackgroundTrack(*(u8 *)&g_GameState);
}

#define W(p, o) (*(s32 *)((u8 *)(p) + (o)))
extern u8 g_SceneState_u8Array_9[];
extern u8 g_CameraState_u8Array_4[];
extern u8 g_Tomba_u8Array_3[];
extern s32 D_1F800184_s32_3;
extern s16 D_1F8000DA_s16;
extern u8 g_Camera_u8Array_6[];
void func_80111C08(void)
{
    u8 *g = g_SceneState_u8Array_9;
    u8 *cam = g_CameraState_u8Array_4;
    u8 *t;

    g[0xE] = 0;
    cam[0x64] = 0;
    D_1F800184_s32_3 = 0;
    t = g_Tomba_u8Array_3;
    t[5] = 0x24;
    t[0x16B] = 0;
    if (g[0xF] == 0) {
        u8 *c;

        g[0x39] = 0;
        t[6] = 3;
        t[7] = 1;
        f_ClearTombaInteractionState(t);
        t[0x2A] = 0xA;
        H(t, 0x2E) = 0x1280;
        H(t, 0x32) = -0x20D8;
        H(t, 0x36) = 0x277E;
        H(t, 0x6A) = 0;
        t[0x164] = 4;
        t[0x147] = 1;
        f_ApplyTombaFacingYaw(t);
        f_SetTombaAnimationIfChanged(t, 0x1A, 0);
        H(cam, 0xE) = U(t, 0x32);
        c = g_Camera_u8Array_6;
        W(cam, 0x18) = 0;
        W(c, 0x10) = W(cam, 0xC);
        f_SetCameraPositionVertical(cam, cam + 8);
        func_8006E0F0(cam);
        func_8006E918(cam);
        H(c, 6) = -0x2648;
    } else if (g[0xF] == 1) {
        D_1F8000DA_s16 = 0x2B18;
        H(t, 0x32) = -0x2C0C;
        t[6] = 0;
        t[7] = 0;
    } else if (g[0xF] == 2) {
        t[6] = 5;
    } else {
        t[6] = 0;
        t[7] = 0;
    }
    f_ResetTombaControlState(t);
    t[0x16B] = 0;
}

void func_80111D60(u8 *a) {
    u8 *g = g_Tomba;
    s32 y = W(g, 0x30);
    s32 d = y - W(a, 0xC);
    s32 r, off;
    s32 v;
    u8 f;
    if (*(s16 *)(g + 0x17E) >= 0) {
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
            W(a, 0x18) = 0;
            return;
        }
        f = 1;
    }
    if (!f) {
        if (d > 0x80000) {
            v = W(a, 0x18);
            if (d < v) {
                if (d > 0x4FFFFF) {
                    W(a, 0x18) = 0x500000;
                } else {
                    W(a, 0x18) = d;
                }
            } else {
                if (v < 0) {
                    W(a, 0x18) = 0;
                }
                W(a, 0x18) += 0x100000;
            }
        } else {
            W(a, 0xC) = y + off;
            return;
        }
        W(a, 0xC) += W(a, 0x18); return;
    } else if (g[0x145] == 0) {
        r = 0xFFEA0000;
        if (d < r) {
            v = W(a, 0x18);
            if (v < d) {
                if (r < d) {
                    W(a, 0x18) = d;
                } else {
                    W(a, 0x18) = r;
                }
            } else {
                if (v > 0) {
                    W(a, 0x18) = 0;
                }
                W(a, 0x18) += 0xFFFEA000;
            }
        } else {
            W(a, 0x18) = d;
        }
        W(a, 0xC) += W(a, 0x18); return;
    } else {
        if (d < (s32)0xFF000000) {
            d += 0x1000000;
            if (d > (s32)0xFFA00000) {
                W(a, 0x18) = d;
            } else {
                W(a, 0x18) = 0xFFA00000;
            }
        } else {
            return;
        }
        W(a, 0xC) += W(a, 0x18); return;
    }
    
}

extern s16 g_Camera_s16Array_2[];
extern u16 g_Camera_u16Array[];
#define CW(c, o) (*(s32 *)((u8 *)(c) + (o)))
void func_80111EC8(u8 *a)
{
    u8 *g = g_Tomba;
    s32 e;
    s32 flag;
    s32 d;
    s32 t;
    s32 d2;
    u16 h;
    s16 *c;

    func_8006D2AC(a);
    f_ApproachCameraPositionHorizontal(a, a + 8);
    func_8006D654(a);
    f_ApproachCameraPositionVertical(a, a + 8);
    {
        s16 *c0 = (s16 *)g_Camera;
        if (c0[9] >= -0x1931) {
            c0[9] = -0x1932;
        }
    }
    if (a[0x76] == 0 && g[0x17A] == 0) {
        s16 *c2;
        e = 0;
        if (*(s16 *)(g + 0x36) > 0x30D4) {
            e = (u32)(*(s16 *)(g + 0x36) - 0x30D4) >> 1;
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
            CW(c3, 4) -= (s16)d2 << 13;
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
    CW(c, 0x44) -= *(s32 *)(a + 0x28) + *(s32 *)(a + 0x34);
}

typedef struct { s16 xl, x, yl, y, zl, z; } Pos2068;
extern s16 g_CameraDistance_s16_4;
extern u8 g_Tomba_u8Array_4[];
extern u8 g_SceneState_u8Array_10[];
extern u8 g_InsideWeaponlessInterior_u8_3;
#define COPY2068() \
    a[0x64] |= 0x80; \
    H(a, 0xA) = U(b, 0x2E); \
    H(a, 0xE) = U(b, 0x32); \
    H(a, 0x12) = U(b, 0x36); \
    f_ApproachCameraPositionAndRebuildView(a, a + 8)
void func_80112068(u8 *a)
{
    Pos2068 pos;
    u8 *b = g_Tomba_u8Array_4;

    if (b[0x61] != 0) {
        a[0x72] = 0x40;
    } else {
        a[0x72] = 0;
    }
    a[0x64] &= 0x7F;
    switch (a[3]) {
    case 0:
        a[3]++;
    case 1:
        {
            s16 *c = g_Camera_s16Array_2;

            a[0x74] = 0;
            H(a, 0x26) = 0;
            c[0xF] = -0x6D6;
            H(a, 0x56) = 0x100;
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
        switch (b[0x2A]) {
        case 5:
        case 6:
            break;
        case 7:
            if (H(b, 0x36) >= 0x3C33) {
                a[0x72] |= 2;
            }
            break;
        case 9:
        case 10:
            if (H(b, 0x36) >= 0x251C) {
                COPY2068();
                pos.x = 0x1900;
                pos.y = -0x2648;
                pos.z = 0x251C;
                f_ApproachFixedPosition3D(g_Camera_s16Array_2, &pos, 0xE0);
            }
            break;
        case 15:
            if (H(b, 0x32) < -0x2AF8) {
                if (H(b, 0x36) < 0x142A) {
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
                if (H(b, 0x36) < 0x139E) {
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
                    H(a, 0x4A) = -0x23AA;
                }
            }
            break;
        case 21:
            a[0x72] |= 6;
            break;
        case 23:
            {
                u8 *g = g_SceneState_u8Array_10;

                if (g[0xE] != 0 && g[0xF] == 2) {
                    a[0x64] |= 0x80;
                    if (H(b, 0x36) >= 0x2EE1) {
                        H(b, 0x36) = 0x2EE0;
                    }
                    H(a, 0xA) = U(b, 0x2E);
                    H(a, 0xE) = U(b, 0x32);
                    H(a, 0x12) = U(b, 0x36);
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
        case 25:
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
            if (H(b, 0x36) < 0x10CC) {
                H(a, 0x56) = 0;
            }
            if (H(b, 0x36) < 0x189C) {
                s16 *c = g_Camera_s16Array_2;

                if (c[3] >= -0x1E78) {
                    a[0x74] = 2;
                    c[3] = -0x1E78;
                    H(a, 0x4A) = -0x1E78;
                }
            }
            break;
        }
        break;
    case 2:
        a[0x72] = 0;
        a[0x64] |= 0x80;
        if (b[0x2A] == 1) {
            a[3]--;
            break;
        }
        if (H(b, 0x36) >= 0x4268) {
            a[0x72] = 2;
        }
        func_80111EC8(a);
        func_8006E464(a);
        break;
    case 20:
        if (b[0] != 8) {
            a[3] = 0;
            break;
        }
        if (b[0x2A] < 6) {
            H(a, 0x26) = -0x708;
            H(a, 0x56) = -0x240;
            g_CameraDistance_s16_4 = -0x6D6;
        }
        break;
    case 21:
        {
            s16 *c = g_Camera_s16Array_2;

            c[0xF] = -0x8CA;
            H(a, 0x26) = 0;
            H(a, 0x56) = 0;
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
    case 22:
        a[0x74] = 0;
        H(a, 0x56) = 0x100;
        if (b[0x16A] == 6) {
            a[0x72] = 0x40;
            H(a, 0x8C) += 3;
            if (H(a, 0x8C) > 0x80) {
                H(a, 0x8C) = 0x80;
            }
            H(a, 0x26) += 0xA;
            if (H(a, 0x26) > 0x1F4) {
                H(a, 0x26) = 0x1F4;
            }
            {
                s16 *c = g_Camera_s16Array_2;

                c[0xF] = -0xEA6;
                if (c[1] >= 0x1C10) {
                    c[1] = 0x1C10;
                }
            }
        } else {
            H(a, 0x26) = 0;
            a[3] = 0;
            g_CameraDistance_s16_4 = -0x6D6;
        }
        break;
    }
    {
        s16 *c = g_Camera_s16Array_2;

        if (c[3] >= -0x1A90) {
            a[0x74] = 2;
            c[3] = -0x1A90;
            H(a, 0x4A) = -0x1A90;
        }
    }
}

extern s8 g_CurrentCooperativeWorker_s8Array[];
extern s8 g_DiscReadPending_s8Array[];
void func_801127AC(void) {
    f_LoadResourceChunkIntoGroup(M2C_FIELD(*((volatile void **)g_CurrentCooperativeWorker_s8Array), u8 *, 0x6E), 0xF);
    *((volatile s8 *)g_DiscReadPending_s8Array) = 1;
    f_TerminateCurrentCooperativeWorker();
}

typedef struct { u8 pad[0x58]; s16 f58; u8 pad2[0xE6]; s16 f140; s16 f142; } T27;
extern u8 *g_CurrentCooperativeWorker;
extern s16 D_1F800210_s16;
void func_80115EB0(void);
void func_801127EC(u8 *a)
{
    u8 *g;
    u8 *e;
    s32 k;
    u8 *p;
    u8 t;

    f_SpawnTombaMovementHintController(a);
    a[1] = 1;
    g = g_SceneState_u8Array;
    if (g[0xE] != 0 && (k = g[0xF]) == 1) {
        g_ScriptedInteractionMode_u8 = 2;
        D_1F800184 = 0;
        { s32 c;
        c = 0xC00;
        a[0x16B] = 8;
        D_1F800210_s16 = c;
        ((T27 *)a)->f140 = c;
        ((T27 *)a)->f142 = 0;
        ((T27 *)a)->f58 = 0;
        H(g_CurrentCooperativeWorker, 0x4C) = 3;
        H(g_CurrentCooperativeWorker, 0x4E) = k;
        }
        g[0x10] = 2;
        f_ResetTombaControlState(a);
        f_ApplyTombaFacingYaw(a);
        f_SetTombaAnimationIfChanged(a, 2, 0);
        a[4] = 4;
        a[5] = 0x21;
        a[6] = 0;
        D_1F80019C = 3;
        f_StopVoicePlayback();
        f_StartCooperativeWorker(func_80115EB0, 0x1C, 0, 3);
        D_1F80019C = 0;
        f_PlayAreaBackgroundTrack(*(u8 *)&g_GameState);
    } else {
        f_UpdateTombaMovementOrientation(a);
        H(a, 0x142) = 0;
        H(a, 0x58) = 0;
        f_ResetTombaControlState(a);
        f_ApplyTombaFacingYaw(a);
        f_SetTombaAnimationIfChanged(a, 2, 0);
        t = g_AreaSection;
        if (t == 0) {
            g_ScriptedInteractionMode_u8 = 2;
            a[4] = 4;
        } else if ((u8)(t - 7) < 2) {
            g_ScriptedInteractionMode_u8 = 2;
            a[4] = 4;
            a[5] = 0x21;
            a[6] = 0;
        }
    }
    f_SpawnLinkedActorShadow(a);
    e = (u8 *)&g_GameState;
    if (!((U(e, 0x5E6) >> e[0]) & 1)) {
        a[0x17C] = 1;
    }
}

extern u8 D_80140360[];
void func_801129C0(u8 *a, s32 f)
{
    register s32 k __asm__("$4");
    s32 t;
    u8 *tbl;

    if (a[2] == 0) {
        a[0x177] |= 1;
    }
    switch (a[7]) {
    case 0:
        H(a, 0x40) = 0;
        H(a, 0x150) = 0;
        a[7]++;
    case 1:
        H(a, 0x14C) = D_80140360[H(a, 0x40) * 2];
        a[7]++;
        break;
    case 2:
        if (f == 1 && --H(a, 0x14C) == 0) {
            a[7] = f;
            H(a, 0x40) = (U(a, 0x40) + 1) & 7;
        }
        tbl = D_80140360;
        k = (tbl + H(a, 0x40) * 2)[1];
        if (H(a, 0x150) != k) {
            {
                s32 n = 0;
                if (k == 1) {
                    n = (u32)n < a[0x147];
                }
                { s32 m = n << 1;
                t = k + m; }
                t <<= 10;
            }
            H(a, 0x14E) = f_StepWrappedAngleToward((s16)t, H(a, 0x14E), 0x80);
            if (H(a, 0x14E) == t) {
                H(a, 0x150) = (tbl + H(a, 0x40) * 2)[1];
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
void func_801196C8();
static inline void T2bSpawn(void)
{
    u8 *p = f_AllocateActorRecordByType(2, 3, 1);

    if (p != 0) {
        W(p, 0x1C) = (s32)func_801196C8;
        p[2] = 0;
        p[3] = 1;
        p[0x28] |= 0x80;
    }
}
static inline void T2bFall(u8 *a)
{
    a[5] = 1;
    a[6] = 0;
    if (a[0x46] == 0xDE) {
        f_UpdateTombaGroundMovementAnimation(a, 4);
    } else {
        f_UpdateTombaGroundMovementAnimation(a, 1);
    }
    f_SpawnTombaTerrainContactEffect(a, a + 0x2C, 0);
}
static inline void T2bTail(u8 *a)
{
    if (a[5] == 0 && a[0x29] != 0) {
        D_800BF81E = 1;
    }
}
void func_80112B50(u8 *a)
{
    s32 r = 0;
    s32 k;
    s32 c;
    s32 t;
    s32 lo;
    s32 m;

    switch (a[6]) {
    case 0:
        H(a, 0x44) = 0;
        f_SetTombaAnimationIfChanged(a, 0xDE, 4);
        H(a, 0x14E) = 0;
        a[7] = 0;
        H(a, 0x42) = 0;
        a[6]++;
    case 1:
        if (g_ScriptedInteractionMode_u8 != 0 || (a[0] & 2)) {
            H(a, 0x42) = 0;
        } else {
            U(a, 0x42)++;
        }
        f_ReadTombaDirectionalInput(a, 1);
        f_UpdateTombaHorizontalMovementSpeed(a, a[0x14A]);
        f_AdvanceTombaAlongMovementVector(a, 0);
        f_UpdateTombaMovementOrientation(a);
        U(a, 0x32) += 8;
        f_ResolveTombaGroundTerrainContact(a);
        if (f_TryStartTombaContactAction(a) == 0 && (r = f_ProcessTombaActionAndJumpInput(a)) == 0 && f_TryStartTombaDirectionalPlaneAction(a) == 0) {
            if (a[0x14A] & 2) {
                m = f_AdvanceActorSkeletalAnimation(a);
                if (g_ScriptedInteractionMode_u8 == 0) {
                    func_801129C0(a, m);
                    if (H(a, 0x42) > 0x5A) {
                        a[6] = 2;
                        T2bSpawn();
                        a[0x177] |= 2;
                    }
                }
            } else {
                T2bFall(a);
            }
        }
        if ((a[0x29] & 0x80) && f_TryStartTombaTerrainPlaneTransition(a) == 0 && r == 0) {
            f_TryStartTombaContactPlaneSwitch(a);
        }
        f_UpdateTombaModelOrientationFromFacing(a);
        f_UpdateTombaLostGroundSupportMotion(a, 0);
        T2bTail(a);
        break;
    case 2:
        if (g_ScriptedInteractionMode_u8 != 0 || (a[0] & 2)) {
            H(a, 0x42) = 0;
            a[6] = 1;
        } else {
            a[0x177] |= 2;
            U(a, 0x42)++;
        }
        f_ReadTombaDirectionalInput(a, 1);
        f_UpdateTombaHorizontalMovementSpeed(a, a[0x14A]);
        f_AdvanceTombaAlongMovementVector(a, 0);
        f_UpdateTombaMovementOrientation(a);
        U(a, 0x32) += 8;
        f_ResolveTombaGroundTerrainContact(a);
        if ((r = f_ProcessTombaActionAndJumpInput(a)) == 0 && f_TryStartTombaDirectionalPlaneAction(a) == 0) {
            if (a[0x14A] & 2) {
                f_AdvanceActorSkeletalAnimation(a);
                if (H(a, 0x42) > 0x6E) {
                    a[6] = 3;
                    H(a, 0x40) = 0;
                    H(a, 0x7E) = U(a, 0x58);
                    if (D_800BFAD5 == 0) {
                        f_ApplyTombaEnvironmentalDamage(a, 1);
                    }
                    a[0] |= 8;
                }
            } else {
                T2bFall(a);
            }
        }
        if ((a[0x29] & 0x80) && a[6] != 3 && f_TryStartTombaTerrainPlaneTransition(a) == 0 && r == 0) {
            f_TryStartTombaContactPlaneSwitch(a);
        }
        f_UpdateTombaModelOrientationFromFacing(a);
        if (a[6] == 3) {
            f_UpdateTombaLostGroundSupportMotion(a, 1);
        } else {
            f_UpdateTombaLostGroundSupportMotion(a, 0);
        }
        T2bTail(a);
        break;
    case 3:
        t = U(a, 0x40) + 1;
        H(a, 0x40) = t;
        a[0x177] |= 2;
        lo = t & 0xFF;
        k = lo;
        lo = lo < 0x80;
        if (!lo) {
            k = 0x80;
        }
        H(a, 0x40) = (t & -0x100) | k;
        lo = 0;
        ((T2bAct *)a)->f42++;
        if (g_ButtonsPressedThisFrame & ((g_DashButton | 0xF0) | g_JumpButton | g_AttackButton)) {
            H(a, 0x58) = U(a, 0x7E) + (((rand() & 0x1F) - 0x10) << 2);
            t = U(a, 0x40);
            if ((t & 0xFF) < 0xA) {
                H(a, 0x40) = (t + 0x100) & -0x100;
                if (H(a, 0x40) >= 0x500) {
                    a[6] = 0;
                    a[0x177] &= 2;
                }
            } else {
                H(a, 0x40) = 0;
            }
        } else {
            H(a, 0x58) = U(a, 0x7E);
        }
        U(a, 0x32) += 8;
        if (a[0x29] == 0) {
            f_ResolveTombaGroundTerrainContact(a);
        }
        f_UpdateTombaLostGroundSupportMotion(a, 1);
        T2bTail(a);
        break;
    case 4:
        a[0x177] |= 2;
        H(a, 0x42) = 0x5B;
        T2bSpawn();
        f_PlaySoundEffect(0x23, 0, 0);
        f_ClearTombaInteractionState(a);
        H(a, 0x58) = 0;
        a[0x61] = 0;
        a[0x146] = 0;
        f_BeginTombaDamageKnockback(a, 0);
        break;
    case 5:
        a[0x177] |= 2;
        U(a, 0x42)++;
        f_UpdateTombaDamageKnockbackAscent(a);
        break;
    case 6:
        a[0x177] |= 2;
        U(a, 0x42)++;
        f_UpdateTombaDamageKnockbackDescent(a);
        a[0x144] = 0;
        if (a[0x29] != 0) {
            f_PlayTombaTerrainContactSound(a);
            H(a, 0x44) = 0;
            a[0x145] = 0;
            H(a, 0x50) = 0;
            a[0x148] = 0;
            H(a, 0x40) = 0;
            a[6] = 3;
            H(a, 0x7E) = U(a, 0x58);
        }
        f_UpdateTombaModelOrientationFromFacing(a);
        break;
    }
}

extern u16 g_ButtonsHeld;
extern s16 g_ForwardButton;
extern s16 g_BackwardButton;
void func_801131E0(u8 *a, u8 *b) {
    if (++H(a, 0x42) >= 6) {
        if ((g_ButtonsHeld & g_ForwardButton) && a[0x147] == 0) {
            a[7] = 0;
            H(a, 0x154) = 0;
            H(a, 0x42) = 0;
            a[0] |= 4;
            f_SetTombaAnimationIfChanged(a, 0x37, 0);
            return;
        } else if ((g_ButtonsHeld & g_BackwardButton) && a[0x147] == 1) {
            a[7] = 0;
            H(a, 0x154) = 0;
            H(a, 0x42) = 0;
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
    } else if (g_ButtonsHeld & 0x10) {
        a[7] = 5;
        f_SetTombaAnimationIfChanged(a, 0x34, 0);
        f_UpdateTombaClingVerticalMotion(a, b, 0);
    } else if (g_ButtonsHeld & 0x40) {
        a[7] = 5;
        f_SetTombaAnimationIfChanged(a, 0x3D, 0);
        f_UpdateTombaClingVerticalMotion(a, b, 0x81);
    } else if (H(a, 0x42) >= 0x97) {
        D_800BF840 = 0x48;
    }
}

extern u16 g_FrameCounter_u16;
/* func_80115FE0, inlined */
static inline void inl_80115FE0(u8 *a, s32 b) {
    f_SetTombaAnimationIfChanged(a, 0x3D, 0);
    f_UpdateTombaClingVerticalMotion(a, b, 0x85);
    if (!(g_FrameCounter_u16 & 3)) {
        f_PlaySoundEffect(0x27, -3, -0x46);
    }
}
static inline s32 ClingTurn(u8 *a)
{
    *(u16 *)(a + 0x42) += *(u16 *)(a + 0x154);
    if ((a[0x147] ^ a[0x15C]) == 0) {
        *(u16 *)(a + 0x56) -= *(u16 *)(a + 0x154);
    } else {
        *(u16 *)(a + 0x56) += *(u16 *)(a + 0x154);
    }
    if (*(s16 *)(a + 0x42) > 0x800) {
        if (a[0x147] == 0) {
            a[0x147] = 1;
            a[0x149] = 3;
            a[0x14A] = 3;
            *(u16 *)(a + 0x56) = *(u16 *)(a + 0x140) + 0x800;
        } else {
            a[0x147] = 0;
            a[0x149] = 2;
            a[0x14A] = 2;
            *(u16 *)(a + 0x56) = *(u16 *)(a + 0x140);
        }
        H(a, 0x42) = 0;
        a[7] = 3;
        H(a, 0x154) = 0;
        a[0] &= 3;
        return 1;
    }
    return 0;
}
void func_801133CC(u8 *a, u8 *b, s32 f, s32 g)
{
    u8 *p;
    s16 ang;

    a[0x160] = 0;
    if (f == 0) {
        if (g == 0 && !(g_PurifiedAreas & 0x10) && !(*(u16 *)(a + 0x17E) & 0x40)) {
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
            case 2:
                a[7] = 0;
                H(a, 0x154) = 0;
                a[0x5E] = 0;
                H(a, 0x42) = 0;
                a[0] |= 4;
                f_SetTombaAnimationIfChanged(a, 0x29, 4);
                break;
            case 3:
                inl_80115FE0(a, b);
                f_AdvanceActorSkeletalAnimation(a);
                break;
            }
        } else {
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
                H(a, 0x42) = 0;
                f_SetTombaAnimationIfChanged(a, 0x29, 4);
                H(a, 0x40) = 0x5A;
                a[7]++;
            case 3:
                if (--H(a, 0x40) == 0) {
                    H(a, 0x40) = 0x5A;
                    a[7]++;
                    if (!(rand() & 1)) {
                        f_SetTombaAnimationIfChanged(a, 0x28, 0);
                    } else {
                        f_SetTombaAnimationIfChanged(a, 0x27, 0);
                    }
                }
                func_801131E0(a, b);
                f_AdvanceActorSkeletalAnimation(a);
                break;
            case 4:
                if (--H(a, 0x40) == 0) {
                    a[7]--;
                    H(a, 0x40) = ((rand() & 3) + 3) * 30;
                    if (H(a, 0x42) < 8) {
                        H(a, 0x42) = 8;
                    }
                    f_SetTombaAnimationIfChanged(a, 0x29, 4);
                }
                func_801131E0(a, b);
                f_AdvanceActorSkeletalAnimation(a);
                break;
            case 5:
                f_AdvanceActorSkeletalAnimation(a);
                if (g_ButtonsHeld & 0x10) {
                    if (!(g_FrameCounter_u16 & 3)) {
                        f_PlaySoundEffect(0x27, -5, -0x46);
                    }
                    f_SetTombaAnimationIfChanged(a, 0x34, 0);
                    f_UpdateTombaClingVerticalMotion(a, b, 0);
                } else if (g_ButtonsHeld & 0x40) {
                    if (!(g_FrameCounter_u16 & 3)) {
                        f_PlaySoundEffect(0x27, -3, -0x46);
                    }
                    f_SetTombaAnimationIfChanged(a, 0x3D, 0);
                    f_UpdateTombaClingVerticalMotion(a, b, 0x81);
                } else {
                    a[7] = 3;
                    H(a, 0x42) = 8;
                    f_SetTombaAnimationIfChanged(a, 0x29, 4);
                    H(a, 0x40) = 0x5A;
                }
                break;
            case 6:
                if (g_ButtonsHeld & 0xF0) {
                    if ((g_ButtonsHeld & g_ForwardButton) && a[0x147] == 0) {
                        a[7] = 0;
                        H(a, 0x154) = 0;
                        H(a, 0x42) = 0;
                        a[0] |= 4;
                        f_SetTombaAnimationIfChanged(a, 0x37, 0);
                    } else if ((g_ButtonsHeld & g_BackwardButton) && a[0x147] == 1) {
                        a[7] = 0;
                        H(a, 0x154) = 0;
                        H(a, 0x42) = 0;
                        a[0] |= 4;
                        f_SetTombaAnimationIfChanged(a, 0x37, 0);
                    } else if (g_ButtonsHeld & 0x10) {
                        a[7] = 5;
                        f_SetTombaAnimationIfChanged(a, 0x34, 0);
                        f_UpdateTombaClingVerticalMotion(a, b, 0);
                    } else if (g_ButtonsHeld & 0x40) {
                        a[7] = 5;
                        f_SetTombaAnimationIfChanged(a, 0x3D, 0);
                        f_UpdateTombaClingVerticalMotion(a, b, 0x81);
                    } else {
                        f_AdvanceActorSkeletalAnimation(a);
                    }
                } else {
                    H(a, 0x40) = 0x5A;
                    H(a, 0x42) = 8;
                    a[7] = 3;
                    f_SetTombaAnimationIfChanged(a, 0xA9, 0);
                }
                break;
            }
        }
    }
    p = *(u8 **)(a + 0x10);
    if (*(s32 *)(a + 0x158) != 0) {
        ang = H(a, 0x56) + 0x800;
        H(a, 0x2E) = H(p, 0x2C) + ((rcos(ang) * H(a, 0x152)) >> 12);
        H(a, 0x36) = H(p, 0x34) - ((rsin(ang) * H(a, 0x152)) >> 12);
    }
    H(a, 0x32) = H(p, 0x30) + H(a, 0x156);
}

#define W(p, o) (*(s32 *)((u8 *)(p) + (o)))
extern u8 D_800E800B;
void func_801139F4(u8 *a) {
    u8 *t;
    s16 ang;
    s32 r;
    u16 w;

    switch (a[6]) {
    case 0:
        a[0x146] = 0;
        f_ResetTombaControlState(a);
        f_ClearTombaInteractionState(a);
        a[6]++;
        f_SetTombaAnimationIfChanged(a, 0x71, 4);
        break;
    case 2:
        f_ApplyTombaEnvironmentalDamage(a, 1);
        H(a, 0x172) = 0;
        a[0] |= 8;
        f_DetachTombaFromSupport(a, 0);
        break;
    case 3:
        a[0] = 3;
        H(a, 0x172) = 0x14;
        f_DetachTombaFromSupport(a, 0);
        break;
    case 4:
        a[0x146] = 0;
        f_ResetTombaControlState(a);
        f_ClearTombaInteractionState(a);
        a[6]++;
        f_SetTombaAnimationIfChanged(a, 0x12, 4);
        break;
    case 6:
        H(a, 0x50) = -0x4000;
        if (!(g_PurifiedAreas & 0x10)) {
            func_8011B4F0(a);
        }
        f_SetTombaAnimationIfChanged(a, 2, 4);
        a[0x147] = 0;
        H(a, 0x44) = 0xA00;
        f_UpdateTombaModelOrientationFromFacing(a);
        a[0x145] = 1;
        a[6]++;
        break;
    case 7:
        f_ResolveTombaOverheadTerrainContact(a, 1);
        f_AdvanceTombaAlongMovementVector(a, 1);
        f_UpdateTombaForwardTerrainContact(a, 0);
        f_UpdateTombaMovementOrientation(a);
        H(a, 0x58) += 0x100;
        w = U(a, 0x50) + 0x300;
        H(a, 0x50) = w;
        if ((s16)w > 0) {
            a[0] = 3;
            a[0x145] = 2;
            a[6]++;
        }
        W(a, 0x30) += H(a, 0x50) << 8;
        break;
    case 8:
        f_ResolveTombaOverheadTerrainContact(a, 1);
        f_AdvanceTombaAlongMovementVector(a, 1);
        f_UpdateTombaForwardTerrainContact(a, 0);
        f_UpdateTombaMovementOrientation(a);
        H(a, 0x58) += 0x100;
        w = U(a, 0x50) + 0x300;
        H(a, 0x50) = w;
        if ((s16)w > 0x3800) {
            H(a, 0x50) = 0x3800;
        }
        W(a, 0x30) += H(a, 0x50) << 8;
        if (f_ResolveTombaGroundTerrainContact(a) != 0) {
            u8 *g;

            a[0] = 3;
            g = (u8 *)&g_GameState;
            if (g[0x5E5] == 0 && g[0x265] == 0) {
                a[0x2B] = U(a, 0x140) >> 4;
                f_ApplyTombaEnvironmentalDamage(a, 1);
                a[6]++;
            } else {
                a[6] = 3;
            }
        }
        break;
    case 10:
        a[0x146] = 0;
        f_ResetTombaControlState(a);
        f_ClearTombaInteractionState(a);
        a[6]++;
        f_SetTombaAnimationIfChanged(a, 2, 4);
        break;
    case 1:
    case 5:
    case 11:
        f_AdvanceActorSkeletalAnimation(a);
        break;
    case 12:
        a[0x146] = 0;
        f_SetTombaAnimationIfChanged(a, 0x29, 4);
        a[7] = 0;
        a[6]++;
    case 13:
        switch (a[7]) {
        case 0:
            f_AdvanceActorSkeletalAnimation(a);
            t = *(u8 **)(a + 0x10);
            ang = H(a, 0x56) + 0x800;
            H(a, 0x2E) = H(t, 0x2C) + ((rcos(ang) * H(a, 0x152)) >> 0xC);
            H(a, 0x36) = H(t, 0x34) - ((rsin(ang) * H(a, 0x152)) >> 0xC);
            H(a, 0x32) = H(t, 0x30) + H(a, 0x156);
            break;
        case 1:
            if ((s16)(H(a, 0x32) += 0x40) > -0x2D6B) {
                H(a, 0x32) = -0x2D6A;
            }
            break;
        case 2:
            H(a, 0x2E) = 0x10FE;
            H(a, 0x32) = -0x2D6A;
            a[1] = 1;
            H(a, 0x36) = 0x3D43;
            f_ClearTombaInteractionState(a);
            a[0x147] = 1;
            f_ResetTombaControlState(a);
            f_ApplyTombaFacingYaw(a);
            f_SetTombaAnimationIfChanged(a, 2, 0);
            if (func_8012C724(a) == 0) {
                a[0] = 3;
                H(a, 0x172) = 0x1E;
                a[5] = 0;
                a[6] = 0;
                a[7] = 0;
            } else {
                a[0] = 8;
                a[6] = 0xB;
                H(a, 0x172) = 0;
                D_800E800B = 0x14;
            }
            break;
        }
        break;
    case 14:
        f_ReadTombaDirectionalInput(a, 1);
        f_UpdateTombaMovementOrientation(a);
        f_SetTombaJumpLaunchVelocity(a, 0);
        a[0x146] = 0;
        a[6]++;
        f_ClearTombaInteractionState(a);
        H(a, 0x58) = 0;
        f_SetTombaAnimationIfChanged(a, 0x16, 3);
        f_UpdateTombaModelOrientationFromFacing(a);
        break;
    case 15:
        f_ReadTombaDirectionalInput(a, 1);
        f_UpdateTombaMovementOrientation(a);
        r = f_AdvanceActorSkeletalAnimation(a);
        if (r == 1) {
            a[5] = 0x17;
            a[6] = r;
            a[7] = 0;
            a[0x145] = r;
            H(a, 0x50) = 0;
            if (f_IsJumpButtonHeld() != 0) {
                if (a[0x165] != 0) {
                    H(a, 0x4A) -= 0x800;
                } else {
                    H(a, 0x4A) -= 0x400;
                }
            }
            f_PlaySoundEffect(0xF, 0, 0);
            f_PlaySoundEffect(0x25, 0, 0);
            f_SetTombaAnimationIfChanged(a, 0x12, 4);
            f_SpawnTombaTerrainContactEffect(a, a + 0x2C, 0);
        }
        f_UpdateTombaModelOrientationFromFacing(a);
        break;
    }
}

void func_80113FA4(void *arg0, s32 arg1) {
    s16 temp_s0;
    s16 temp_v1_2;
    s32 temp_lo;
    s32 var_a1;
    u16 temp_v0;
    u8 temp_v1;
    void *temp_s1;

    var_a1 = arg1;
    temp_v1 = M2C_FIELD(arg0, u8 *, 7);
    switch (temp_v1) {                              /* irregular */
    case 0:
        M2C_FIELD(arg0, u16 *, 0x154) = 0x100U;
        M2C_FIELD(arg0, u16 *, 0x56) = 0U;
        M2C_FIELD(arg0, u8 *, 7) = (u8) (M2C_FIELD(arg0, u8 *, 7) + 1);
        /* fallthrough */
    case 1:
        temp_v0 = M2C_FIELD(arg0, u16 *, 0x154) - 0x20;
        M2C_FIELD(arg0, u16 *, 0x154) = temp_v0;
        if ((s16) temp_v0 < 0x20) {
            M2C_FIELD(arg0, u16 *, 0x154) = 0x20U;
        }
        temp_v1_2 = M2C_FIELD(arg0, u16 *, 0x56) - M2C_FIELD(arg0, u16 *, 0x154);
        M2C_FIELD(arg0, u16 *, 0x56) = (u16) temp_v1_2;
        if (temp_v1_2 < -0x3FF) {
            M2C_FIELD(arg0, s8 *, 0x149) = 2;
            M2C_FIELD(arg0, s8 *, 0x14A) = 2;
            M2C_FIELD(arg0, u16 *, 0x56) = 0xC00U;
            M2C_FIELD(arg0, s16 *, 0x140) = 0xC00;
            M2C_FIELD(arg0, s8 *, 0x2A) = 1;
            M2C_FIELD(arg0, s8 *, 0x147) = 0;
            M2C_FIELD(arg0, s8 *, 5) = 4;
            M2C_FIELD(arg0, s8 *, 6) = 0;
            M2C_FIELD(arg0, u8 *, 7) = 0U;
            M2C_FIELD(arg0, s8 *, 0x61) = 0;
            M2C_FIELD(arg0, u8 *, 0) = (u8) (M2C_FIELD(arg0, u8 *, 0) & 3);
        } else {
            temp_s0 = temp_v1_2 + 0x800;
            temp_s1 = M2C_FIELD(arg0, void **, 0x10);
            temp_lo = rcos(temp_s0) * M2C_FIELD(arg0, s16 *, 0x152);
            M2C_FIELD(arg0, s16 *, 0x2E) = (s16) (M2C_FIELD(temp_s1, u16 *, 0x2C) + (temp_lo >> 0xC));
            var_a1 = rsin(temp_s0, temp_lo) * M2C_FIELD(arg0, s16 *, 0x152);
            M2C_FIELD(arg0, s16 *, 0x36) = (s16) (M2C_FIELD(temp_s1, u16 *, 0x34) - (var_a1 >> 0xC));
            M2C_FIELD(arg0, s16 *, 0x32) = (s16) (M2C_FIELD(temp_s1, u16 *, 0x30) + M2C_FIELD(arg0, u16 *, 0x156));
        }
        break;
    }
    f_AdvanceActorSkeletalAnimation(arg0, var_a1);
}

#define W(p, o) (*(s32 *)((u8 *)(p) + (o)))
void func_8011411C(u8 *a) {
    a[0x16A] = 6;
    switch (a[6]) {
    case 0:
        g_CameraState_u8Array[3] = 0x16;
        *(s16 *)(g_CameraState_u8Array + 0x26) = 0;
        *(s16 *)(g_CameraState_u8Array + 0x8C) = 0;
        f_PlaySoundEffect(0x82, 0, 0);
        f_ClearTombaInteractionState(a);
        a[0x147] = 1;
        a[0x14A] = 1;
        a[0x149] = 1;
        a[0x145] = 0;
        a[0x146] = 0;
        a[0] |= 2;
        f_SelectTombaContactAnimation6AOr6C(a, 1, 0);
        H(a, 0x4A) = 0;
        if (H(a, 0x44) >= -0xFFF) {
            H(a, 0x44) = -0x1000;
        }
        H(a, 0x40) = 0;
        a[6]++;
    case 1:
        if (H(a, 0x40)++ >= 0xC) {
            f_PlaySoundEffect(0x83, 0, 0);
            H(a, 0x40) = 0;
        }
        if ((s16)(H(a, 0x44) -= U(a, 0x58) * 4) < -0x4000) {
            H(a, 0x44) = -0x4000;
        }
        f_AdvanceTombaAlongMovementVector(a, 0);
        f_UpdateTombaMovementOrientation(a);
        f_AdvanceActorSkeletalAnimation(a);
        H(a, 0x32) += 8;
        f_ResolveTombaGroundTerrainContact(a);
        f_UpdateTombaLostGroundSupportMotion(a, 1);
        if (a[0x29] != 0 && H(a, 0x142) == 0) {
            a[6]++;
        }
        break;
    case 2:
        if (H(a, 0x40)++ >= 0xC) {
            f_PlaySoundEffect(0x83, 0, 0);
            H(a, 0x40) = 0;
        }
        f_AdvanceTombaAlongMovementVector(a, 0);
        f_UpdateTombaMovementOrientation(a);
        f_AdvanceActorSkeletalAnimation(a);
        H(a, 0x32) += 8;
        f_ResolveTombaGroundTerrainContact(a);
        if ((s16)(H(a, 0x44) += U(a, 0x142) * 4) > -0x1800) {
            H(a, 0x44) = -0x1800;
        }
        f_UpdateTombaLostGroundSupportMotion(a, 1);
        if (a[0x29] != 0 && H(a, 0x142) > 0x280) {
            a[0] = 3;
            H(a, 0x172) = 0x3C;
            a[7] = 0;
            H(a, 0x4A) = -0x2600;
            a[6]++;
            f_SetTombaAnimationIfChanged(a, 0x69, 6);
            H(a, 0x44) = -0x2600;
        }
        break;
    case 3:
        if ((s16)(H(a, 0x44) += 0x80) >= 0) {
            H(a, 0x44) = 0;
        }
        f_AdvanceTombaAlongMovementVector(a, 1);
        f_UpdateTombaMovementOrientation(a);
        f_AdvanceActorSkeletalAnimation(a);
        if ((s16)(H(a, 0x4A) += 0x200) > 0x3E00) {
            H(a, 0x4A) = 0x3E00;
        }
        W(a, 0x30) += H(a, 0x4A) << 8;
        if (H(a, 0x4A) > 0) {
            if (a[7] == 0) {
                a[0x144] = 1;
                a[7] = 1;
            }
            f_ResolveTombaGroundTerrainContact(a);
            if (a[0x29] != 0) {
                f_PlayTombaTerrainContactSound(a);
                if (a[0x144] < 2) {
                    a[0x144] = 0;
                }
                a[6]++;
                f_ResetTombaControlState(a);
                f_SetTombaAnimationIfChanged(a, 0x66, 4);
            }
        }
        break;
    case 4:
        if (f_AdvanceActorSkeletalAnimation(a) != 2) {
            a[0x16A] = 0;
            a[5] = 0;
            a[6] = 0;
            a[7] = 0;
        }
        break;
    }
    f_UpdateTombaModelOrientationFromFacing(a);
}

#define W(p, o) (*(s32 *)((u8 *)(p) + (o)))
void func_801144FC(u8 *a) {
    s16 v;
    s16 t;

    switch (a[6]) {
    case 0:
        f_PlaySoundEffect(0x82, 0, 0);
        a[0x145] = 0;
        a[0x146] = 0;
        f_ClearTombaInteractionState(a);
        f_SelectTombaContactAnimation6AOr6C(a, 1, 0);
        H(a, 0x4A) = 0;
        H(a, 0x50) = 0;
        a[0x148] = 0;
        H(a, 0x32) += 8;
        f_ResolveTombaGroundTerrainContact(a);
        a[0x29] = 0;
        if (H(a, 0x142) == 0) {
            if (H(a, 0x44) == 0) {
                if (a[0x147] != 0) {
                    H(a, 0x44) = -0x1400;
                } else {
                    H(a, 0x44) = 0x1400;
                }
            } else if (H(a, 0x44) > 0) {
                H(a, 0x44) = U(a, 0x44) + 0x200;
            } else {
                H(a, 0x44) = U(a, 0x44) - 0x200;
            }
        } else if (H(a, 0x142) > 0) {
            H(a, 0x44) = 0x1400;
        } else {
            H(a, 0x44) = -0x1400;
        }
        if (H(a, 0x44) >= 0) {
            a[0x147] = 0;
        } else {
            a[0x147] = 1;
        }
        H(a, 0x40) = 0;
        a[0x149] = a[0x14A] = a[0x147] + 2;
        a[6]++;
    case 1:
        if (H(a, 0x40)++ >= 0xC) {
            f_PlaySoundEffect(0x83, 0, 0);
            H(a, 0x40) = 0;
        }
        f_AdvanceTombaAlongMovementVector(a, 1);
        f_UpdateTombaMovementOrientation(a);
        f_AdvanceActorSkeletalAnimation(a);
        H(a, 0x32) += 8;
        W(a, 0x30) += (abs(H(a, 0x44)) / 2) << 8;
        f_ResolveTombaGroundTerrainContact(a);
        if (a[0x29] == 0) {
            H(a, 0x32) -= 8;
            W(a, 0x30) -= (abs(H(a, 0x44)) / 2) << 8;
            f_UpdateTombaLostGroundSupportMotion(a, 0);
        } else {
            W(a, 0x30) += H(a, 0x4A) * H(a, 0x44);
            f_UpdateTombaLostGroundSupportMotion(a, 1);
        }
        if (H(a, 0x142) == 0) {
            if (H(a, 0x44) == 0) {
                if (a[0x147] != 0) {
                    H(a, 0x44) = U(a, 0x44) - 0x200;
                } else {
                    H(a, 0x44) = U(a, 0x44) + 0x200;
                }
            } else if (H(a, 0x44) > 0) {
                H(a, 0x44) = U(a, 0x44) + 0x200;
            } else {
                H(a, 0x44) = U(a, 0x44) - 0x200;
            }
        } else {
            H(a, 0x44) = U(a, 0x44) + (H(a, 0x142) >> 1);
        }
        if (H(a, 0x44) > 0x2400) {
            H(a, 0x44) = 0x2400;
        } else if (H(a, 0x44) < -0x2400) {
            H(a, 0x44) = -0x2400;
        }
        if (a[0x148] != 0) {
            a[0x16A] = 0;
        } else if (a[0x29] != 0) {
            if (f_IsJumpButtonPressed() != 0) {
                a[0x16A] = 0;
                a[5] = 2;
                a[6] = 0;
                a[7] = 0;
            } else if ((H(a, 0x6A) & 0xF000) != 0x4000) {
                a[7] = 0;
                H(a, 0x4A) = -0x2000;
                a[6]++;
                f_SetTombaAnimationIfChanged(a, 0x69, 6);
            }
        }
        break;
    case 2:
        v = abs(H(a, 0x44));
        t = v;
        if (v != 0) {
            t = v - 0x80;
            if (t <= 0) {
                t = 0;
            }
        }
        if (a[0x147] == 0) {
            H(a, 0x44) = t;
        } else {
            H(a, 0x44) = -t;
        }
        f_AdvanceTombaAlongMovementVector(a, 1);
        f_UpdateTombaMovementOrientation(a);
        f_AdvanceActorSkeletalAnimation(a);
        if ((s16)(H(a, 0x4A) += 0x320) > 0x3E00) {
            H(a, 0x4A) = 0x3E00;
        }
        W(a, 0x30) += H(a, 0x4A) << 8;
        if (H(a, 0x4A) > 0) {
            if (a[7] == 0) {
                a[0x144] = 1;
                a[7] = 1;
            }
            f_ResolveTombaGroundTerrainContact(a);
            if (a[0x29] != 0) {
                f_PlayTombaTerrainContactSound(a);
                if (a[0x144] < 2) {
                    a[0x144] = 0;
                }
                a[6]++;
                f_ResetTombaControlState(a);
                f_SetTombaAnimationIfChanged(a, 0x66, 4);
            }
        }
        break;
    case 3:
        if (f_AdvanceActorSkeletalAnimation(a) != 2) {
            a[0x16A] = 0;
            a[5] = 0;
            a[6] = 0;
            a[7] = 0;
        }
        break;
    }
    f_UpdateTombaModelOrientationFromFacing(a);
}

void func_801149B8(u8 *a) {
    s16 v;
    s16 t;
    s16 m;

    switch (a[6]) {
    case 0:
        f_ClearTombaInteractionState(a);
        f_PlaySoundEffect(0x82, 0, 0);
        a[0x145] = 0;
        a[0x146] = 0;
        H(a, 0x4A) = 0;
        f_SelectTombaContactAnimation6AOr6C(a, 2, 0);
        H(a, 0x14E) = 0;
        a[0x29] = 0;
        H(a, 0x40) = 0;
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
        if (H(a, 0x40)++ >= 0xC) {
            f_PlaySoundEffect(0x83, 0, 0);
            H(a, 0x40) = 0;
        }
        if (a[0x29] == 0) {
            m = H(a, 0x44) / 2;
            W(a, 0x2C) += H(a, 0x48) * m;
            W(a, 0x34) += H(a, 0x4C) * m;
            H(a, 0x42)++;
            if (a[0x16B] == 0 && a[0x61] == 0) {
                f_UpdateTombaForwardTerrainContact(a, 0);
            } else {
                a[0x5F] &= 0xFB;
            }
            H(a, 0x32) += 8;
            W(a, 0x30) += abs(H(a, 0x44)) << 8;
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
            H(a, 0x42) = 0;
            f_PlayTombaTerrainContactSound(a);
            if (a[0x144] < 2) {
                a[0x144] = 0;
            }
            if (f_TryStartTombaContactAction(a) == 0) {
                if (H(a, 0x44) >= 0) {
                    a[0x147] = 0;
                } else {
                    a[0x147] = 1;
                }
                a[0x177] |= 1;
                H(a, 0x14E) += H(a, 0x44) >> 4;
                a[6]++;
            }
            f_UpdateTombaModelOrientationFromFacing(a);
        } else if (H(a, 0x42) > 0x14) {
            H(a, 0x44) = H(a, 0x44) / 2;
            f_DetachTombaFromSupport(a, 0);
        }
        break;
    case 2:
        if (H(a, 0x40)++ >= 0xC) {
            f_PlaySoundEffect(0x83, 0, 0);
            H(a, 0x40) = 0;
        }
        if (g_ButtonsHeld & 0xF0) {
            f_SelectTombaContactAnimation6AOr6C(a, 2, 1);
            if (g_ButtonsPressedThisFrame & 0xF0) {
                v = abs(H(a, 0x44));
                t = v;
                if (v != 0) {
                    t = v - 0xA0;
                    if (t <= 0) {
                        t = 0;
                    }
                }
                if (a[0x147] == 0) {
                    H(a, 0x44) = t;
                } else {
                    H(a, 0x44) = -t;
                }
            }
        } else {
            f_SelectTombaContactAnimation6AOr6C(a, 2, 0);
        }
        f_AdvanceTombaAlongMovementVector(a, 1);
        f_UpdateTombaMovementOrientation(a);
        f_AdvanceActorSkeletalAnimation(a);
        H(a, 0x32) += 8;
        f_ResolveTombaGroundTerrainContact(a);
        m = abs(H(a, 0x142));
        if (H(a, 0x17E) & 0x640) {
            if (m <= 0xA0) {
                v = abs(H(a, 0x44));
                t = v;
                if (v != 0) {
                    t = v - 0xA0;
                    if (t <= 0) {
                        t = 0;
                    }
                }
                if (a[0x147] == 0) {
                    H(a, 0x44) = t;
                } else {
                    H(a, 0x44) = -t;
                }
            } else if (a[0x147] == 0) {
                if ((s16)(H(a, 0x44) = U(a, 0x44) + U(a, 0x142) - 0x40) < 0) {
                    H(a, 0x44) = 0;
                }
            } else {
                if ((s16)(H(a, 0x44) = U(a, 0x44) + U(a, 0x142) + 0x40) > 0) {
                    H(a, 0x44) = 0;
                }
            }
        } else {
            if (m <= 0x80) {
                v = abs(H(a, 0x44));
                t = v;
                if (v != 0) {
                    t = v - 0x80;
                    if (t <= 0) {
                        t = 0;
                    }
                }
                if (a[0x147] == 0) {
                    H(a, 0x44) = t;
                } else {
                    H(a, 0x44) = -t;
                }
            } else {
                H(a, 0x44) = U(a, 0x44) + U(a, 0x142);
                if (a[0x147] == 0) {
                    if (H(a, 0x44) < 0) {
                        H(a, 0x44) = 0;
                    }
                } else if (H(a, 0x44) > 0) {
                    H(a, 0x44) = 0;
                }
            }
        }
        if (H(a, 0x44) > 0x2400) {
            H(a, 0x44) = 0x2400;
        } else if (H(a, 0x44) < -0x2400) {
            H(a, 0x44) = -0x2400;
        }
        f_UpdateTombaLostGroundSupportMotion(a, 0);
        if (a[5] == 0x36) {
            a[0x177] |= 1;
            H(a, 0x14E) += H(a, 0x44) >> 4;
            if (a[0x29] & 0x80) {
                if (f_IsJumpButtonPressed() != 0) {
                    a[0x16A] = 0;
                    a[0x177] = 0;
                    a[5] = 2;
                    a[6] = 0;
                    a[7] = 0;
                    f_UpdateTombaModelOrientationFromFacing(a);
                } else if (f_TryStartTombaContactAction(a) != 0) {
                    f_UpdateTombaModelOrientationFromFacing(a);
                } else if (H(a, 0x44) == 0 || (a[0x5F] != 0 && (a[0x5F] & 1) == a[0x147])) {
                    a[0x16A] = 0;
                    a[0x177] = 0;
                    a[5] = 0;
                    a[6] = 0;
                    a[7] = 0;
                    f_ResetTombaControlState(a);
                }
            }
        }
        break;
    }
    f_UpdateTombaModelOrientationFromFacing(a);
}

void func_801150C4(u8 *a) {
    s16 v;
    s16 t;
    s16 m;

    switch (a[6]) {
    case 0:
        f_ClearTombaInteractionState(a);
        f_PlaySoundEffect(0x82, 0, 0);
        a[0x145] = 0;
        a[0x146] = 0;
        H(a, 0x4A) = 0;
        f_SelectTombaContactAnimation6AOr6C(a, 1, 0);
        H(a, 0x14E) = 0;
        a[0x29] = 0;
        H(a, 0x40) = 0;
        H(a, 0x42) = 0;
        if (H(a, 0x44) >= 0) {
            H(a, 0x44) = U(a, 0x44) + 0x600;
            a[0x147] = 0;
        } else {
            H(a, 0x44) = U(a, 0x44) - 0x600;
            a[0x147] = 1;
        }
        a[0x177] |= 1;
        H(a, 0x14E) += H(a, 0x44) >> 4;
        a[6]++;
    case 1:
        if (H(a, 0x40)++ >= 0xC) {
            f_PlaySoundEffect(0x83, 0, 0);
            H(a, 0x40) = 0;
        }
        if (g_ButtonsHeld & 0xF0) {
            f_SelectTombaContactAnimation6AOr6C(a, 1, 1);
            if (g_ButtonsPressedThisFrame & 0xF0) {
                v = abs(H(a, 0x44));
                t = v;
                if (v != 0) {
                    t = v - 0xA0;
                    if (t <= 0) {
                        t = 0;
                    }
                }
                if (a[0x147] == 0) {
                    H(a, 0x44) = t;
                } else {
                    H(a, 0x44) = -t;
                }
            }
        } else {
            f_SelectTombaContactAnimation6AOr6C(a, 1, 0);
        }
        f_AdvanceTombaAlongMovementVector(a, 1);
        f_UpdateTombaMovementOrientation(a);
        f_AdvanceActorSkeletalAnimation(a);
        H(a, 0x32) += 8;
        f_ResolveTombaGroundTerrainContact(a);
        m = abs(H(a, 0x142));
        if (H(a, 0x17E) & 0x640) {
            if (m <= 0xA0) {
                v = abs(H(a, 0x44));
                t = v;
                if (v != 0) {
                    t = v - 0xA0;
                    if (t <= 0) {
                        t = 0;
                    }
                }
                if (a[0x147] == 0) {
                    H(a, 0x44) = t;
                } else {
                    H(a, 0x44) = -t;
                }
            } else if (a[0x147] == 0) {
                if ((s16)(H(a, 0x44) = U(a, 0x44) + U(a, 0x142) - 0x40) < 0) {
                    H(a, 0x44) = 0;
                }
            } else {
                if ((s16)(H(a, 0x44) = U(a, 0x44) + U(a, 0x142) + 0x40) > 0) {
                    H(a, 0x44) = 0;
                }
            }
        } else {
            if (m <= 0x80) {
                v = abs(H(a, 0x44));
                t = v;
                if (v != 0) {
                    t = v - 0x80;
                    if (t <= 0) {
                        t = 0;
                    }
                }
                if (a[0x147] == 0) {
                    H(a, 0x44) = t;
                } else {
                    H(a, 0x44) = -t;
                }
            } else {
                H(a, 0x44) = U(a, 0x44) + U(a, 0x142);
                if (a[0x147] == 0) {
                    if (H(a, 0x44) < 0) {
                        H(a, 0x44) = 0;
                    }
                } else if (H(a, 0x44) > 0) {
                    H(a, 0x44) = 0;
                }
            }
        }
        if (H(a, 0x44) > 0x2400) {
            H(a, 0x44) = 0x2400;
        } else if (H(a, 0x44) < -0x2400) {
            H(a, 0x44) = -0x2400;
        }
        f_UpdateTombaLostGroundSupportMotion(a, 0);
        if (a[5] == 0x37) {
            a[0x177] |= 1;
            H(a, 0x14E) += H(a, 0x44) >> 4;
            if (a[0x29] & 0x80) {
                if (f_IsJumpButtonPressed() != 0) {
                    a[0x16A] = 0;
                    a[0x177] = 0;
                    a[5] = 2;
                    a[6] = 0;
                    a[7] = 0;
                    f_UpdateTombaModelOrientationFromFacing(a);
                } else if (f_TryStartTombaContactAction(a) != 0) {
                    f_UpdateTombaModelOrientationFromFacing(a);
                } else if (H(a, 0x44) == 0 || (a[0x5F] != 0 && (a[0x5F] & 1) == a[0x147])) {
                    a[0x16A] = 0;
                    a[0x177] = 0;
                    a[5] = 0;
                    a[6] = 0;
                    a[7] = 0;
                    f_ResetTombaControlState(a);
                }
            }
        }
        break;
    }
    f_UpdateTombaModelOrientationFromFacing(a);
}

#define H(p, o) (*(s16 *)((u8 *)(p) + (o)))
void func_80115534(u8 *a, u8 *b)
{
    u8 *p = *(u8 **)(a + 0x10);
    s32 t, u, s;
    s16 r;
    s16 x;
    s16 z;

    t = (rcos(H(p, 0xC)) * H(a, 0x156)) >> 12;
    u = rsin(H(p, 0xC)) * H(a, 0x152);
    H(a, 0x32) = t + (H(p, 0x30) + (-u >> 12));
    r = (rcos(H(p, 0xC) + 0x400) * H(a, 0x156)) >> 12;
    s = (rcos(H(p, 0xA)) * r) >> 12;
    u = rsin(H(p, 0xA)) * r;
    x = H(p, 0x2C) - (u >> 12);
    z = H(p, 0x34) + s;
    r = (rcos(H(p, 0xC)) * H(a, 0x152)) >> 12;
    u = rsin(H(b, 0x56)) * r;
    H(a, 0x2E) = x;
    H(a, 0x36) = z + (u >> 12);
    r = (rsin(H(a, 0x58)) * H(a, 0x64)) >> 12;
    z = (rsin(H(a, 0x56)) * r) >> 12;
    u = rcos(H(a, 0x56)) * r;
    H(a, 0x36) += z;
    H(a, 0x2E) -= u >> 12;
    H(a, 0x32) += (rcos(H(a, 0x58)) * H(a, 0x64)) >> 12;
}

extern u16 g_WaterHeight;
extern s16 g_GroundHeight_s16;
s32 func_80115708(u8 *a, u8 *b) {
    s16 v[6];
    s32 t;
    switch ((UH(b, 0x6A) >> 8) & 0xF) {
    case 0:
    case 3:
        t = H(b, 0x6A);
        if (t & 0xF000) {
            return 0;
        }
        if (t == 0) {
            break;
        }
        if (g_ScriptedInteractionMode_u8 != 0) {
            return 0;
        }
        if (a[0x2B] != 0) {
            return 0;
        }
        if (abs(H(b, 0x44)) < 0xC11) {
            return 0;
        }
        if (rand() & 0xF0) {
            return 0;
        }
        if (b[0x61] != 0) {
            return 0;
        }
        v[1] = H(b, 0x2E);
        v[3] = H(b, 0x32) + UH(b, 0x62);
        v[5] = H(b, 0x36);
        f_SpawnSnowFireflyActor(v, 2, 0);
        a[0x2B] = 0xB4;
        break;
    case 1:
        v[1] = H(a, 0x2E);
        v[3] = g_WaterHeight;
        v[5] = H(a, 0x36);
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
        if (f_QueryActorTerrainSurface(a, H(a, 0x32)) == 0) {
            break;
        }
        if (H(b, 0x32) + H(b, 0x84) - g_GroundHeight_s16 < 0x15) {
            return 4;
        }
        v[1] = H(a, 0x2E);
        v[3] = g_GroundHeight_s16;
        v[5] = H(a, 0x36);
        f_SpawnFlaggedTransientEffectAtFixedPosition(0x515, v, -0xA);
        if ((s16)abs(H(b, 0x44)) > 0x1000) {
            v[1] = H(a, 0x2E);
            v[3] = g_GroundHeight_s16;
            v[5] = H(a, 0x36);
            f_SpawnTransientEffectAtFixedPosition(8, v, -0x50);
        }
        return 3;
    }
    return 0;
}

u8 *f_SpawnSnowFireflyActor();
s32 func_80115978(u8 *a, u8 *b) {
    s16 v[6];
    switch ((UH(b, 0x6A) >> 8) & 0xF) {
    case 0:
        if (b[0x16A] == 10) {
            v[1] = UH(a, 0x2E);
            v[3] = UH(a, 0x32) + 0x28;
            v[5] = UH(a, 0x36);
            f_SpawnTransientEffectAtFixedPosition(0x513, v, -0x32);
            return 1;
        }
        break;
    case 5:
        if (f_QueryActorTerrainSurface(a, H(a, 0x32))) {
            if (H(b, 0x32) + H(b, 0x84) - g_GroundHeight_s16 < 0x15) {
                return 0;
            }
            v[1] = UH(a, 0x2E);
            v[3] = g_GroundHeight_s16 - 0x28;
            v[5] = UH(a, 0x36);
            f_SpawnTransientEffectAtFixedPosition(0x513, v, -0x32);
            if ((rand() & 7) == 0 && b[0x61] == 0 && g_ScriptedInteractionMode_u8 == 0) {
                f_SpawnSnowFireflyActor(v, 2, 0);
            }
            return 1;
        }
        break;
    case 6:
        v[1] = UH(a, 0x2E);
        v[3] = g_WaterHeight - 0x28;
        v[5] = UH(a, 0x36);
        f_SpawnTransientEffectAtFixedPosition(0x513, v, -0x32);
        return 1;
    default:
        return 0;
    }
    return 0;
}

typedef struct { s16 x, y, z, pad; } SV;
#define HS(p, o) (*(s16 *)((u8 *)(p) + (o)))
#define HU_e890(p, o) (*(u16 *)((u8 *)(p) + (o)))
extern u8 D_80140378[];
extern u8 D_80140370[];
extern SV g_ScratchVectorA_SV;
extern SV g_ScratchVectorB;
extern s32 f_SpawnTransientEffectAtFixedPosition();
extern void ApplyMatrixSV();
void func_80115AFC(u8 *a, u8 *b) {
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
            r = func_80115708(a, b);
            if (r == 0) {
                break;
            }
            a[5] = r;
            if (r == 2) {
                HS(a, 0xE) = 10;
                break;
            }
            d = abs(HS(b, 0x44));
            if (d > 0x3800) {
                d = 0x3800;
            }
            HS(a, 0xE) = D_80140378[d >> 11];
            if (d > 0x800) {
                a[6] = 0;
                break;
            }
            a[6] = 1;
            break;
        case 1:
        case 3:
            if (--HS(a, 0xE) == 0 || (a[6] != 0 && (abs(HS(b, 0x44)) > 0x800 || b[0x145] != 0))) {
                a[5] = 0;
            }
            break;
        case 2:
            if (--HS(a, 0xE) == 0) {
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
        t = abs(HS(b, 0x44));
        d = t;
        if (b[0x145] != 0 || t >= 0x800) {
            if (func_80115978(a, b)) {
                a[5] = 1;
                if (t > 0x3800) {
                    d = 0x3800;
                }
                HS(a, 0xE) = D_80140370[d >> 11];
            }
        }
        break;
    case 1:
        if (--HS(a, 0xE) == 0) {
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
            v[1] = HU_e890(*(u8 **)(b + 0xC4), 0x2C) + g_ScratchVectorB.x;
            v[3] = HU_e890(*(u8 **)(b + 0xC4), 0x30) + g_ScratchVectorB.y;
            v[5] = HU_e890(*(u8 **)(b + 0xC4), 0x34) + g_ScratchVectorB.z;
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

extern s8 g_CurrentCooperativeWorker_s8Array[];
extern s8 g_DiscReadPending_s8Array[];
void func_80115EB0(void) {
    f_LoadResourceChunkIntoGroup(M2C_FIELD(*((volatile void **)g_CurrentCooperativeWorker_s8Array), u8 *, 0x6E), 0xF);
    *((volatile s8 *)g_DiscReadPending_s8Array) = 1;
    f_TerminateCurrentCooperativeWorker();
}

s32 func_80115EF0(u8 *a, void *k)
{
    u8 *t = *(u8 **)(a + 0x158);

    if (t[2] == 1) {
        if (t[3] >= 0x62) {
            func_801133CC(a, t, k, 1);
            return 0;
        }
        func_801133CC(a, t, k, 0);
        if (!(g_PurifiedAreas & 0x10)) {
            if (!(*(u16 *)(a + 0x17E) & 0x40)) {
                return 1;
            }
        }
    }
    return 0;
}

void func_801196C8();
void func_8011B674();
void f_UpdateBigIcePigActor();
void func_80120F08();
void func_80115F8C(void) {
    u8 *p = f_AllocateActorRecordByType(2, 3, 1);

    if (p != NULL) {
        M2C_FIELD(p, void **, 0x1C) = func_801196C8;
        p[0x2] = 0;
        p[0x3] = 1;
        p[0x28] = (p[0x28] | 0x80);
    }
}

void func_80115FE0(u8 *a, s32 b) {
    f_SetTombaAnimationIfChanged(a, 0x3D, 0);
    f_UpdateTombaClingVerticalMotion(a, b, 0x85);
    if (!(g_FrameCounter_u16 & 3)) {
        f_PlaySoundEffect(0x27, -3, -0x46);
    }
}

#define P_7be1(p, o) (*(u8 **)((u8 *)(p) + (o)))
#define gte_ldv0m(p) __asm__ volatile("lwc2	$0, %0;" "lwc2	$1, %1" : : "m"(((s32 *)(p))[0]), "m"(((s32 *)(p))[1]))
s32 func_8011604C(u8 *a) {
    s32 x;
    UH(a, 0x42) += UH(a, 0x154);
    x = a[0x147];
    if (a[0x15C] == x) {
        UH(a, 0x56) -= UH(a, 0x154);
    } else {
        UH(a, 0x56) += UH(a, 0x154);
    }
    if (H(a, 0x42) > 0x800) {
        if (a[0x147] == 0) {
            a[0x147] = 1;
            a[0x149] = 3;
            a[0x14A] = 3;
            UH(a, 0x56) = UH(a, 0x140) + 0x800;
        } else {
            a[0x147] = 0;
            a[0x149] = 2;
            a[0x14A] = 2;
            UH(a, 0x56) = UH(a, 0x140);
        }
        H(a, 0x42) = 0;
        a[7] = 3;
        H(a, 0x154) = 0;
        a[0] &= 3;
        return 1;
    }
    return 0;
}

s32 func_80116114(u8 *a, u8 *b)
{
    u8 *o = *(u8 **)(a + 0x10);
    s32 d;
    b[0x29] = 1;
    *(s16 *)(b + 0x60) = -*(u16 *)(a + 0x152);
    f_UpdateTombaSupportSwingMotion(a, 1);
    f_AdvanceActorSkeletalAnimation(a);
    if (a[0x169] == 0 && (g_ButtonsHeld & (g_JumpButton | 0x50))) {
        *(s16 *)(a + 0x58) = 0;
        func_80115534(a, b);
        return g_ButtonsHeld;
    }
    func_80115534(a, b);
    d = *(s16 *)(o + 0xC);
    if (d < 0) {
        d = -d;
    }
    if (d > 0x200) {
        *(s16 *)(a + 0x58) = 0;
        return 0x40;
    }
    return 0;
}

s32 func_801161EC(u8 *a)
{
    u8 *b = *(u8 **)(a + 0x158);
    u8 *o;
    s32 d;
    if (b[0xC] == 4 && b[2] == 8) {
    o = *(u8 **)(a + 0x10);
    b[0x29] = 1;
    *(s16 *)(b + 0x60) = -*(u16 *)(a + 0x152);
    f_UpdateTombaSupportSwingMotion(a, 1);
    f_AdvanceActorSkeletalAnimation(a);
    if (a[0x169] == 0 && (g_ButtonsHeld & (g_JumpButton | 0x50))) {
        *(s16 *)(a + 0x58) = 0;
        func_80115534(a, b);
        return g_ButtonsHeld;
    }
    func_80115534(a, b);
    d = *(s16 *)(o + 0xC);
    if (d < 0) {
        d = -d;
    }
    if (d > 0x200) {
        *(s16 *)(a + 0x58) = 0;
        return 0x40;
    }
    }
    return 0;
}

extern u16 g_GroundHeight;
void func_801162E8(u8 *a)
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
void f_SpawnKujaraRanchSceneActorsFromPlacementTable(u8 *a, s32 mode)
{
    u8 *e;
    u8 *p;

    if (mode == 0) {
        if (g_AreaSection_u8_9 == 7) {
            e = D_80140550;
        } else {
            e = g_KujaraRanchExteriorPlacements;
        }
    } else {
        e = g_KujaraRanchPlacementTablesByScene[mode];
    }
    H(a, 8) = 0;
    if (e[0] == 0xFF) {
        return;
    }
    do {
        if (e[0xB] == 1 && ((U(GS04(), 0x5E6) >> g_GameState.area) & 1)) {
            goto next;
        }
        if (e[0xB] == 2 && GS04()[3] != 0) {
            goto next;
        }
        if (mode != 0 && H(a, 8) >= 0xF) {
            goto next;
        }
        switch (e[0xA]) {
        case 0:
            break;
        case 1:
            if (mode == 3) {
                GB04()[0x45] = 1;
            } else {
                GB04()[0x45] = 0;
            }
            U(GB04(), 8) = U(e, 4);
            U(GB04(), 0xA) = U(e, 6);
            U(GB04(), 0xC) = U(e, 8);
            break;
        case 2:
        case 3:
        case 4:
            if (GS04()[0x5A] != 0xFF) {
                break;
            }
            goto next;
        case 12:
            if (!(U(GS04(), 0x5E6) & 0x10)) {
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
            if (!(U(GS04(), 0x5E6) & 0x10)) {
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
    spawn:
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
void f_UpdateKujaraRanchSceneController(u8 *a) {
    u8 *s;
    s32 k;
    switch (a[4]) {
    case 0:
        a[4] = 1;
        f_SpawnKujaraRanchSceneActorsFromPlacementTable(a, 0);
        f_ConfigureSoundEffectVoicePartitions(0);
        s = g_SceneState_u8Array;
        if (s[0xE] != 0 && s[0xF] == 1) {
            a[3] = s[0xF] + 1;
            f_SpawnKujaraRanchSceneActorsFromPlacementTable(a, 2);
            a[5] = 3;
            a[7] = 2;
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
        if (f_UpdateInteriorSceneHandoff(a) != 0) {
            f_SpawnKujaraRanchSceneActorsFromPlacementTable(a, a[3]);
        }
        f_UpdateKujaraRanchAmbientAnimation(1);
        f_PruneRetiredInteriorSceneChildren(a);
        break;
    case 2:
        break;
    case 3:
        f_RetireSceneController(a);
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
s32 f_TestKujaraRanchActorVisibleForApproxLocation(u8 *a)
{
    s32 c = cls(a[0x2A]);
    if (c & cls(g_TombaZone)) {
        return f_TestAndQueueActorForRender(a, c);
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
void func_801170A8(u8 *a, s32 *p0, s32 *p1, s32 *p2);
void func_80116CCC(u8 *a)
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
    func_801170A8(a, &v0, &v1, &v2);
}

#define GH(p, o) (*(s16 *)((u8 *)(p) + (o)))
typedef struct { u8 pad[0x10]; u16 cells[1]; } GridCellList;
static inline void tri_span_70a8(u8 *a, s32 y, s32 l, s32 r) {
    s32 x;
    s16 *p;
    s32 off;

    if (y >= 0 && y < GH(a, 0xA)) {
        if (r >= GH(a, 8)) r = GH(a, 8) - 1;
        x = l;
        if (x < 0) x = 0;
        p = *(s16 **)(a + 0xC);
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
void func_801170A8(u8 *a, s32 *p0, s32 *p1, s32 *p2) {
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

void func_801175D0(u8 *a)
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
extern s32 D_1F800080_s32;
extern s32 D_1F800084;
extern s32 D_1F800088;
u32 *func_801175FC(u32 *f, u32 *ot, s32 n)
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
#define MAX2(x, y) ((x) > (y) ? (x) : (y))
#define MIN2(x, y) ((x) < (y) ? (x) : (y))
u32 *func_801178A0(u32 *f, u32 *ot, s32 n)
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
void func_80117F68(void)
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
void func_801181E8(void) {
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
        x = (s16)((H(g, 0x22) - 0x400) * 31 / 100 + ((0x295F - H(g, 0xA)) >> 2) - 0x140);
        y = (u16)xy[1];
        if (x < 0x140) {
            y0 = y - 0x60;
            y1 = y + 0x30;
            do {
                if (x >= -0xA0) {
                    W(p, 4) = 0x808080;
                    W(p, 0x10) = 0x808080;
                    W(p, 0x1C) = 0x808080;
                    W(p, 0x28) = 0x808080;
                    p[0xC] = (u8)D_80140BF4 + 0x3F;
                    p[0x18] = (u8)D_80140BF4;
                    p[0x24] = (u8)D_80140BF4 + 0x3F;
                    p[0x30] = (u8)D_80140BF4;
                    H(p, 8) = x;
                    H(p, 0x20) = x;
                    H(p, 0xA) = y0;
                    H(p, 0x16) = y0;
                    H(p, 0x22) = y1;
                    H(p, 0x2E) = y1;
                    p[0xD] = (u8)D_80140BF6;
                    H(p, 0x14) = x + 0xA0;
                    H(p, 0x2C) = x + 0xA0;
                    p[0x19] = (u8)D_80140BF6;
                    H(p, 0xE) = 0x39F7;
                    p[0x25] = (u8)D_80140BF6 + 0x3F;
                    H(p, 0x1A) = 0x2C;
                    p[0x31] = (u8)D_80140BF6 + 0x3F;
                    p[7] = 0x3E;
                    do {
                        ot = g_RenderOrderingTables;
                        W(p, 0) = ot[9] | 0x0C000000;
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
#define H_90e4(o) (*(s16 *)(p + (o)))
#define W_b5bb(o) (*(s32 *)(p + (o)))
void func_80118448(void) {
    u8 *p;
    u8 *q;
    u32 *ot;
    s32 i;
    s32 y;
    y = -(D_1F8000F0 * 2280) >> 12;
    y += 0x78;
    p = g_UiPrimitiveCursor_u8Ptr;
    H_90e4(0xA) = y - 0x140;
    H_90e4(0x12) = y - 0x140;
    H_90e4(0x1A) = y - 0x78;
    H_90e4(0x22) = y - 0x78;
    H_90e4(0x2E) = y - 0x78;
    H_90e4(0x36) = y - 0x78;
    H_90e4(0x3E) = y;
    H_90e4(0x46) = y;
    H_90e4(0x52) = y;
    H_90e4(0x5A) = y;
    W_b5bb(0xC) = 0xEA9898;
    W_b5bb(0x4) = 0xEA9898;
    W_b5bb(0x1C) = 0xEA9898;
    W_b5bb(0x14) = 0xEA9898;
    W_b5bb(0x30) = 0xEA9898;
    W_b5bb(0x28) = 0xEA9898;
    W_b5bb(0x40) = 0xCB4F4F;
    W_b5bb(0x38) = 0xCB4F4F;
    H_90e4(0x62) = y + 0xF0;
    H_90e4(0x6A) = y + 0xF0;
    W_b5bb(0x54) = 0xCB4F4F;
    W_b5bb(0x4C) = 0xCB4F4F;
    W_b5bb(0x64) = 0xAC0606;
    W_b5bb(0x5C) = 0xAC0606;
    H_90e4(0x76) = y + 0xF0;
    H_90e4(0x7E) = y + 0xF0;
    H_90e4(0x86) = y + 0x1E0;
    H_90e4(0x8E) = y + 0x1E0;
    W_b5bb(0x78) = 0xAC0606;
    W_b5bb(0x70) = 0xAC0606;
    W_b5bb(0x88) = 0xAC0606;
    W_b5bb(0x80) = 0xAC0606;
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
u32 *func_8013F418();
u32 *f_UpdateThirdReadyOrNotKujaraDialogue();
extern u8 g_TimeStopped;
extern Mat g_ViewMatrix_Mat;
u32 *func_801175FC();
u32 *func_801178A0();
#define gte_ldfcdir(r0, r1, r2) __asm__ volatile("ctc2	%0, $21;" "ctc2	%1, $22;" "ctc2	%2, $23" : : "r"(r0), "r"(r1), "r"(r2))
void func_801185F0(u8 *a)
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
            m = func_801175FC(m + 1, ot, w & 0xFF);
            w >>= 16;
            func_801178A0(m, ot, w & 0xFF);
        }
        if (g_InsideWeaponlessInterior == 0) {
            if (g_Tomba_zone >= 0x2C) {
                func_80118448();
            } else if (g_TombaZ >= 0x27D9 && g_TombaY_s16 >= -0x1C83) {
                func_801181E8();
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
            m_f = func_8013F418(m_f + 1, ot_f, w_f & 0xFF);
            w_f >>= 16;
            f_UpdateThirdReadyOrNotKujaraDialogue(m_f, ot_f, w_f & 0xFF);
        }
        if (g_InsideWeaponlessInterior == 0) {
            if (g_Tomba_zone >= 0x2C) {
                func_80118448();
            } else {
                func_80117F68();
                if (g_TombaZ >= 0x2857 && g_TombaY_s16 >= -0x1C83) {
                    func_801181E8();
                }
            }
        }
    }
}

void func_80118858(u8 *a) {
    u8 *g = g_Tomba;
    s32 st = a[5];
    u8 *b = P_7be1(a, 0x14);
    switch (st) {
    case 0:
        if (g[5] != 0x12) {
            return;
        }
        a[5] = 1;
        g_ScriptedInteractionMode_u8 = 2;
        f_ResetTombaControlState(g);
        H(a, 0x4E) = f_CalculateYawFromPositionToPoint(g + 0x2C, H(b, 0x2E), H(b, 0x36));
        return;
    case 1:
        if (f_StepActorYawTowardAngle(g, H(a, 0x4E), 0x100) != 0) {
            a[5]++;
        }
        UH(a, 0x56) = UH(g, 0x56);
        break;
    case 2:
        if (func_8004B528(a, b) == 1) {
            b[0xBF] = 1;
            a[5]++;
        }
        break;
    case 3:
        if (func_8004B528(a, b) == 2) {
            a[4] = st;
        }
        break;
    }
    f_PositionActorFromModelParts(a, 0, W(g, 0xDC), W(g, 0xD0), 0);
    a[1] = 1;
    f_QueueClass5ActorForRender(a);
}

void func_801189C4(void *arg0) {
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
            func_80118858(arg0);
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

extern s32 g_FileTableEntry10_s32;
/* func_80118E50, inlined */
static inline void func_80118E50_inl(u8 *a) {
    if (f_InitializeSinglePartActorModel(a, 0xC, 0x37) == 0) {
        a[0xB] = 0xF;
        a[0] = 1;
        a[0xD] = 0;
        M2C_FIELD(a, s16 *, 0x80) = 0x20;
        M2C_FIELD(a, s16 *, 0x82) = 0x40;
        M2C_FIELD(a, s16 *, 0x84) = 0x20;
        M2C_FIELD(a, s16 *, 0x86) = 0x40;
        f_SetPickupWhiteTintEnabled(a, 1);
    }
}
/* func_80118F04, inlined */
static inline void func_80118F04_inl(u8 *a) {
    a[0xB] = 0x11;
    M2C_FIELD(a, s16 *, 0x7A) = 0x1C00;
    M2C_FIELD(a, s16 *, 0x7C) = 0x1C00;
    M2C_FIELD(a, s16 *, 0x7E) = 0x1C00;
    M2C_FIELD(a, s16 *, 0x5A) = 0;
    a[0x47] = 0;
    M2C_FIELD(a, s16 *, 0x5C) = 0;
    a[0xD] = 0;
    M2C_FIELD(a, s32 *, 0x3C) = g_FileTableEntry10_s32;
    f_StartActorTimedFrameSequence(a, D_80144360, 10);
    a[0x2A] = 7;
    a[0] = 1;
    M2C_FIELD(a, s16 *, 0x80) = 0x20;
    M2C_FIELD(a, s16 *, 0x82) = 0x40;
    M2C_FIELD(a, s16 *, 0x84) = 0x40;
    M2C_FIELD(a, s16 *, 0x86) = 0x80;
    f_SetPickupWhiteTintEnabled(a, 0);
}
/* func_80119080, inlined */
static inline void func_80119080_inl(u8 *a) {
    a[0xB] = 0x11;
    M2C_FIELD(a, s16 *, 0x7A) = 0x1C00;
    M2C_FIELD(a, s16 *, 0x7C) = 0x1C00;
    M2C_FIELD(a, s16 *, 0x7E) = 0x1C00;
    M2C_FIELD(a, s16 *, 0x5A) = 0;
    a[0x47] = 0;
    M2C_FIELD(a, s16 *, 0x5C) = 0;
    a[0xD] = 0;
    M2C_FIELD(a, s32 *, 0x3C) = g_FileTableEntry10_s32;
    f_StartActorTimedFrameSequence(a, D_80144360, 11);
    a[0] = 1;
    M2C_FIELD(a, s16 *, 0x80) = 0x20;
    M2C_FIELD(a, s16 *, 0x82) = 0x40;
    M2C_FIELD(a, s16 *, 0x84) = 0x20;
    M2C_FIELD(a, s16 *, 0x86) = 0x40;
}
/* f_CollectPreciousRingPickup, inlined */
static inline void f_CollectPreciousRingPickup_inl(void *arg0) {
    if (f_StartEvent(0x85) >= 0) {
        f_AddItemWithMessage(0x94, 1);
        f_DespawnGrabbedItem(arg0);
        g_GameState.pad1[0xC8] |= 0x10;
    }
    M2C_FIELD(arg0, s8 *, 4) = 3;
}
/* f_CollectSeaAnemoneIcePickup, inlined */
static inline void f_CollectSeaAnemoneIcePickup_inl(void *arg0) {
    if (f_UpdateEvent(0x66) >= 0) {
        f_AddItemWithMessage(0x3F, 1);
        f_DespawnGrabbedItem(arg0);
        g_GameState.pad1[0x17B] += 1 << (M2C_FIELD(arg0, u8 *, 3) * 2);
    }
    M2C_FIELD(arg0, s8 *, 4) = 3;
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
            func_80118E50_inl(a);
            break;
        case 1:
            func_80118F04_inl(a);
            break;
        case 2:
        case 3:
            func_80119080_inl(a);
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

void func_80118E50(u8 *a) {
    if (f_InitializeSinglePartActorModel(a, 0xC, 0x37) == 0) {
        a[0xB] = 0xF;
        a[0] = 1;
        a[0xD] = 0;
        M2C_FIELD(a, s16 *, 0x80) = 0x20;
        M2C_FIELD(a, s16 *, 0x82) = 0x40;
        M2C_FIELD(a, s16 *, 0x84) = 0x20;
        M2C_FIELD(a, s16 *, 0x86) = 0x40;
        f_SetPickupWhiteTintEnabled(a, 1);
    }
}

/* Starts Forgotten Rucksack (event 0x61), grants item 0x52, despawns the pickup, and retires its
 * actor.\n\nEvent ownership atlas: starts 0x61 Forgotten Rucksack. */
void f_CollectForgottenRucksackPickup(void *arg0) {
    if (f_StartEvent(0x61) >= 0) {
        f_AddItemWithMessage(0x52, 1);
        f_DespawnGrabbedItem(arg0);
    }
    M2C_FIELD(arg0, s8 *, 4) = 3;
}

void func_80118F04(u8 *a) {
    a[0xB] = 0x11;
    M2C_FIELD(a, s16 *, 0x7A) = 0x1C00;
    M2C_FIELD(a, s16 *, 0x7C) = 0x1C00;
    M2C_FIELD(a, s16 *, 0x7E) = 0x1C00;
    M2C_FIELD(a, s16 *, 0x5A) = 0;
    a[0x47] = 0;
    M2C_FIELD(a, s16 *, 0x5C) = 0;
    a[0xD] = 0;
    M2C_FIELD(a, s32 *, 0x3C) = g_FileTableEntry10_s32;
    f_StartActorTimedFrameSequence(a, D_80144360, 10);
    a[0x2A] = 7;
    a[0] = 1;
    M2C_FIELD(a, s16 *, 0x80) = 0x20;
    M2C_FIELD(a, s16 *, 0x82) = 0x40;
    M2C_FIELD(a, s16 *, 0x84) = 0x40;
    M2C_FIELD(a, s16 *, 0x86) = 0x80;
    f_SetPickupWhiteTintEnabled(a, 0);
}

/* Starts Precious Ring (event 0x85), grants item 0x94, updates Large Flower Seed progress, and retires the
 * pickup.\n\nEvent ownership atlas: starts 0x85 A Large Flower Seed. */
void f_CollectPreciousRingPickup(void *arg0) {
    if (f_StartEvent(0x85) >= 0) {
        f_AddItemWithMessage(0x94, 1);
        f_DespawnGrabbedItem(arg0);
        g_GameState.pad1[0xC8] |= 0x10;
    }
    M2C_FIELD(arg0, s8 *, 4) = 3;
}

void f_UpdateKujaraQuestPickupActor();
/* Allocates the Kujara quest-pickup actor produced by Sea Anemone defeat, copies the defeated actor's
 * position, and selects reward variant 0 through 3 from its low two reward-type bits. */
u8 *f_SpawnSeaAnemoneDefeatQuestPickup(u8 *a) {
    u8 t;
    u8 *p = f_AllocateActor(a, 0, 5, 3);

    if (p == NULL) {
        return NULL;
    }
    t = a[3];
    M2C_FIELD(p, void **, 0x1C) = f_UpdateKujaraQuestPickupActor;
    p[0x3] = t & 3;
    M2C_FIELD(p, s16 *, 0x2E) = M2C_FIELD(a, u16 *, 0x2E);
    M2C_FIELD(p, s16 *, 0x32) = M2C_FIELD(a, u16 *, 0x32);
    M2C_FIELD(p, s16 *, 0x36) = M2C_FIELD(a, u16 *, 0x36);
    return p;
}

void func_80119080(u8 *a) {
    a[0xB] = 0x11;
    M2C_FIELD(a, s16 *, 0x7A) = 0x1C00;
    M2C_FIELD(a, s16 *, 0x7C) = 0x1C00;
    M2C_FIELD(a, s16 *, 0x7E) = 0x1C00;
    M2C_FIELD(a, s16 *, 0x5A) = 0;
    a[0x47] = 0;
    M2C_FIELD(a, s16 *, 0x5C) = 0;
    a[0xD] = 0;
    M2C_FIELD(a, s32 *, 0x3C) = g_FileTableEntry10_s32;
    f_StartActorTimedFrameSequence(a, D_80144360, 11);
    a[0] = 1;
    M2C_FIELD(a, s16 *, 0x80) = 0x20;
    M2C_FIELD(a, s16 *, 0x82) = 0x40;
    M2C_FIELD(a, s16 *, 0x84) = 0x20;
    M2C_FIELD(a, s16 *, 0x86) = 0x40;

}

/* Updates Sea Anemone's Ice (event 0x66), grants item 0x3F, records the indexed anemone stage, and retires
 * the pickup.\n\nEvent ownership atlas: completes 0x66 Sea Anemone's Ice. */
void f_CollectSeaAnemoneIcePickup(void *arg0) {
    if (f_UpdateEvent(0x66) >= 0) {
        f_AddItemWithMessage(0x3F, 1);
        f_DespawnGrabbedItem(arg0);
        g_GameState.pad1[0x17B] += 1 << (M2C_FIELD(arg0, u8 *, 3) * 2);
    }
    M2C_FIELD(arg0, s8 *, 4) = 3;
}

#define H_d43e(o) (*(s16 *)(a + (o)))
#define W_3fd2(o) (*(s32 *)(a + (o)))
void func_80119170(u8 *a)
{
    switch (a[5]) {
    case 0:
        H_d43e(0x2E) = 0xFC0;
        H_d43e(0x32) = -0x2788;
        H_d43e(0x36) = 0x2D50;
        H_d43e(0x44) = 0x1600;
        H_d43e(0x50) = 0x200;
        H_d43e(0x4A) = 0;
        H_d43e(0x40) = 8;
        a[5]++;
        f_SetPickupWhiteTintEnabled(a, 0);
        break;
    case 1:
        if (--H_d43e(0x40) == -1) {
            a[5]++;
        }
        f_ResolveActorAreaPlanePosition(a);
        f_ApplyAreaPlaneDirectionToActor(a);
        W_3fd2(0x2C) -= H_d43e(0x48) * H_d43e(0x44);
        W_3fd2(0x30) += H_d43e(0x4A) << 8;
        W_3fd2(0x34) -= H_d43e(0x4C) * H_d43e(0x44);
        H_d43e(0x4A) += H_d43e(0x50);
        if (H_d43e(0x4A) > 0x3000) {
            H_d43e(0x4A) = 0x3000;
        }
        f_SetCameraFocusPosition(a + 0x2C);
        break;
    case 2:
        f_ResolveActorAreaPlanePosition(a);
        if (f_ProbeActorTerrainAlongFacing(a, 0, (s16)(*(u16 *)(a + 0x86) - *(u16 *)(a + 0x84))) != 0) {
            H_d43e(0x40) = 0x1E;
            a[5]++;
        } else {
            W_3fd2(0x2C) -= H_d43e(0x48) * H_d43e(0x44);
            W_3fd2(0x30) += H_d43e(0x4A) << 8;
            W_3fd2(0x34) -= H_d43e(0x4C) * H_d43e(0x44);
            H_d43e(0x4A) += H_d43e(0x50);
            f_SetCameraFocusPosition(a + 0x2C);
        }
        break;
    case 3:
        if (--H_d43e(0x40) == 0) {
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

void func_801193D4(u8 *a)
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

void func_80119588(u8 *a) {
    f_SpawnAreaIndexedPersistentPickup(a, 0, 0);
}

typedef struct { s16 h[7]; } E8013F238;
extern E8013F238 D_8014128C[];
void func_801195AC(u8 *a, s32 i)
{
    u8 **slot;
    u8 *e = f_AllocateActorModelPart();

    slot = (u8 **)(a + i * 4);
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
        a[9] = i;
        a[8] = i;
        if (a[3] != 0) {
            f_PlaySoundEffect(0x85, 0, 0);
        }
    } else {
        a[4] = 3;
    }
}

typedef struct {
    u8 pad[0xC0];
    u8 *part[8];
} A4608;
extern s16 g_FreeModelPartCount;
extern s32 *D_800E7E74;
static inline u8 *f4608_part(u8 *a, s32 k)
{
    return ((A4608 *)a)->part[k];
}
void func_801196C8(u8 *a)
{
    u8 *t = g_Tomba;
    s32 i;
    s32 k;
    s32 n;
    u8 *q;
    u8 *p;

    switch (a[4]) {
    case 0:
        if (t[5] == 0 && t[6] >= 2) {
            a[4] = 1;
            a[0xB] = 0;
            a[0xD] = 0;
            func_801195AC(a, 0);
            a[0x46] = 1;
            H(a, 0xBC) = 0x1000;
            H(a, 0xBA) = 0x1000;
            H(a, 0xB8) = 0x1000;
            break;
        }
        a[4] = 3;
        break;
    case 1:
        switch (a[5]) {
        case 0:
            p = f4608_part(a, a[0x46] - 1);
            H(p, 0x3A) += 0x333;
            p = f4608_part(a, a[0x46] - 1);
            if (U(p, 0x3A) >= 0x1000) {
                H(p, 0x3A) = 0x1000;
            }
            if ((s16)(H(t, 0x42) - 90) >= a[0x46] * 5) {
                H(f4608_part(a, a[0x46] - 1), 0x3A) = 0x1000;
                func_801195AC(a, a[0x46]);
                a[0x46]++;
                if (a[0x46] >= 4) {
                    a[5]++;
                }
            }
            break;
        case 1:
            p = f4608_part(a, a[0x46] - 1);
            H(p, 0x3A) += 0x333;
            p = f4608_part(a, a[0x46] - 1);
            if (U(p, 0x3A) >= 0x1000) {
                H(p, 0x3A) = 0x1000;
                a[6] = 0;
                a[5]++;
            }
            break;
        }
        if (t[5] != 0 || t[6] < 2) {
            a[4] = 2;
            a[5] = 0;
        }
        goto tail;
    case 2:
        switch (a[5]) {
        case 0:
            f_PlaySoundEffect(0x2D, 0xB, -0x32);
            k = a[0x46] - 1;
            n = f_CountEffectTemplates(W(f4608_part(a, k), 0x40));
            for (i = 0; i < 6; i++) {
                if (i >= n) {
                    break;
                }
                q = f_AllocateTemplateEffectSlot();
                if (q != 0) {
                    q[1] = 1;
                    H(q, 0xC) = 0x800;
                    q[2] = i;
                    H(q, 0x1E) = U(f4608_part(a, k), 0x2C);
                    H(q, 0x22) = U(f4608_part(a, k), 0x30);
                    H(q, 0x26) = U(f4608_part(a, k), 0x34);
                    f_InitializeEffectSlotFromTemplateIndex(q, W(f4608_part(a, k), 0x40), i);
                }
            }
            g_FreeModelPartCount++;
            *--D_800E7E74 = (s32)((A4608 *)a)->part[k];
            a[9]--;
            a[0x46]--;
            if (a[0x46] == 0) {
                a[4] = 3;
            } else {
                H(a, 0x40) = 3;
                a[5]++;
            }
            break;
        case 1:
            if (--H(a, 0x40) == 0) {
                a[5]--;
            }
            break;
        }
    tail:
        do {
            H(a, 0x2E) = U(t, 0x2E);
            H(a, 0x32) = U(t, 0x32);
            H(a, 0x36) = U(t, 0x36);
        } while (0);
        H(a, 0x54) = U(t, 0x54);
        H(a, 0x56) = U(t, 0x56);
        H(a, 0x58) = U(t, 0x58);
        f_UpdateActorScaledModelTransforms(a);
        a[1] = t[1];
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void func_80119B34(u8 *a)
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
        func_801195AC(a, 0);
        a[0x46] = 1;
        H(a, 0xBC) = 0x1000;
        H(a, 0xBA) = 0x1000;
        H(a, 0xB8) = 0x1000;
        H(a, 0x42) = 0;
        H(a, 0x54) = 0;
        H(a, 0x56) = 0;
        H(a, 0x58) = 0;
        break;
    case 1:
        switch (a[5]) {
        case 0:
            p = f4608_part(a, a[0x46] - 1);
            H(p, 0x3A) += 0x800;
            p = f4608_part(a, a[0x46] - 1);
            if (U(p, 0x3A) >= 0x1000) {
                H(p, 0x3A) = 0x1000;
            }
            H(a, 0x42)++;
            if (H(a, 0x42) >= a[0x46] * 2) {
                H(f4608_part(a, a[0x46] - 1), 0x3A) = 0x1000;
                func_801195AC(a, a[0x46]);
                a[0x46]++;
                if (a[0x46] >= 4) {
                    a[5]++;
                }
            }
            break;
        case 1:
            p = f4608_part(a, a[0x46] - 1);
            H(p, 0x3A) += 0x800;
            p = f4608_part(a, a[0x46] - 1);
            if (U(p, 0x3A) >= 0x1000) {
                H(p, 0x3A) = 0x1000;
                a[5]++;
            }
            break;
        case 2:
            break;
        }
        a[1] = (*(u8 **)(a + 0x10))[1];
        if (a[1] != 0) {
            f_UpdateActorScaledModelTransforms(a);
        }
        break;
    case 2:
        switch (a[5]) {
        case 0:
            f_PlaySoundEffect(0x2D, 0xB, -0x32);
            k = a[0x46] - 1;
            n = f_CountEffectTemplates(W(f4608_part(a, k), 0x40));
            for (i = 0; i < 6; i++) {
                if (i >= n) {
                    break;
                }
                q = f_AllocateTemplateEffectSlot();
                if (q != 0) {
                    q[1] = 1;
                    H(q, 0xC) = 0x800;
                    q[2] = i;
                    H(q, 0x1E) = U(f4608_part(a, k), 0x2C);
                    H(q, 0x22) = U(f4608_part(a, k), 0x30);
                    H(q, 0x26) = U(f4608_part(a, k), 0x34);
                    f_InitializeEffectSlotFromTemplateIndex(q, W(f4608_part(a, k), 0x40), i);
                }
            }
            g_FreeModelPartCount++;
            *--D_800E7E74 = (s32)((A4608 *)a)->part[k];
            a[9]--;
            a[0x46]--;
            if (a[0x46] == 0) {
                a[4] = 3;
            } else {
                H(a, 0x40) = 3;
                a[5]++;
            }
            break;
        case 1:
            if (--H(a, 0x40) == 0) {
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

void func_80119B34();
/* Allocates the bidirectionally linked class-2/subtype-3 effect used by completed Sea Anemones. Variant 0 is
 * installed for an already-recorded Anemone; variant 1 is installed after the Sea Anemone's Ice event starts. */
void f_SpawnSeaAnemoneProgressEffectActor(u8 *a, u8 k)
{
    u8 *e = f_AllocateActorRecordByType(2, 3, 1);

    if (e != NULL) {
        *(void **)(e + 0x1C) = func_80119B34;
        e[2] = 0;
        e[3] = k;
        *(u8 **)(a + 0x10) = e;
        *(u8 **)(e + 0x10) = a;
        *(s16 *)(e + 0x2E) = *(s16 *)(a + 0x2E);
        *(s16 *)(e + 0x32) = *(s16 *)(a + 0x32);
        *(s16 *)(e + 0x36) = *(s16 *)(a + 0x36);
    }
}

extern u8 g_InteriorTransition_u8;
void func_80119FA8(u8 *a, u8 *b) {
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

extern u8 D_80141310[][2];
extern s16 *D_80141304[];
#define H(p,o) (*(s16 *)((u8 *)(p) + (o)))
#define PC(a,i) (((u8 **)((a) + 0xC0))[i])
void func_8011A164(u8 *a) {
    s16 *t;
    s32 i;
    switch (a[4]) {
    case 0:
        a[8] = D_80141310[a[3]][0];
        if (g_FreeModelPartCount < a[8]) {
            a[4] = 3;
            break;
        }
        a[9] = a[8];
        a[0xD] = 4;
        a[0xB] = 0;
        H(a,0x54) = 0;
        H(a,0x56) = 0;
        H(a,0x58) = 0;
        a[4]++;
        t = D_80141304[a[3]];
        for (i = 0; i < a[8]; i++) {
            u8 *o = f_AllocateActorModelPart();
            PC(a,i) = o;
            H(o,6) = *t++;
            H(PC(a,i),0) = *t++;
            H(PC(a,i),2) = *t++;
            H(PC(a,i),4) = *t++;
            H(PC(a,i),8) = *t++;
            H(PC(a,i),0xA) = *t++;
            H(PC(a,i),0xC) = *t++;
            f_SetActorPartModel(PC(a,i), 0xC, *t++);
        }
        switch (a[3]) {
        case 0:
            PC(a,0)[0x3F] = 0x10;
            break;
        case 1:
            PC(a,0)[0x3F] = 0x30;
            break;
        case 2:
            a[0x46] = 0;
            a[0xBF] = 1;
            break;
        }
        break;
    case 1:
        switch (a[3]) {
        case 0:
        case 1:
            break;
        case 2:
            func_80119FA8(a, PC(a,1));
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

#define SH(o) (*(s16 *)(a + (o)))
#define UH_1ff1(o) (*(u16 *)(a + (o)))
extern u8 D_800BF9BB;
void func_8011A3C0(u8 *a) {
    u8 *g;

    switch (a[5]) {
    case 0:
        if (D_800BF9BB == 0) {
            a[5] = 1;
            SH(0x4E) = 0;
        } else {
            a[5] = 2;
        }
        a[0xBF] = 0;
        break;
    case 1:
        g = (u8 *)&g_GameState;
        if (g[0x14B] >= 3 && (g_FrameCounter_u16 & 1)) {
            SH(0x4E) += 2;
            SH(0x54) -= SH(0x4E);
            if (SH(0x4E) >= 0x40) {
                a[5]++;
            } else if (SH(0x4E) >= 0x20) {
                g[0x14B] = 4;
            }
        }
        break;
    case 2:
        SH(0x54) -= 0x40;
        break;
    }
    SH(0x54) &= 0xFFF;
    a[1] = 1;
    f_UpdateActorUnscaledModelTransforms(a);
    if (a[0xBF] == 0) {
        if (SH(0x54) <= 0x700) {
            f_PlaySoundEffect(0x18, 0x14, -0x23);
            a[0xBF] = 1;
        }
    } else if (SH(0x54) >= 0xF00) {
        f_PlaySoundEffect(0x18, 0x14, -0x23);
        a[0xBF] = 0;
    }
}

extern s8 g_FrameCounter[];
void func_8011A554(void *arg0) {
    u16 temp_v0;
    u8 temp_v1;
    void *temp_a0;
    void *temp_a0_2;
    void *temp_v1_2;
    void *temp_v1_3;
    void *temp_v1_4;
    void *temp_v1_5;

    temp_v1 = M2C_FIELD(arg0, u8 *, 5);
    switch (temp_v1) {                              /* irregular */
    case 0:
        if (D_800BF9BB == 0) {
            M2C_FIELD(arg0, u8 *, 5) = 1U;
            M2C_FIELD(arg0, u16 *, 0x50) = 0U;
        } else {
            M2C_FIELD(arg0, u8 *, 5) = 2U;
        }
        break;
    case 1:
        if (((u8) D_800BF9BB >= 3U) && !(*((u16 *)g_FrameCounter) & 3)) {
            temp_v0 = M2C_FIELD(arg0, u16 *, 0x50) + 1;
            M2C_FIELD(arg0, u16 *, 0x50) = temp_v0;
            if ((s16) temp_v0 >= 0xC) {
                M2C_FIELD(arg0, u8 *, 5) = (u8) (M2C_FIELD(arg0, u8 *, 5) + 1);
            }
            temp_a0 = M2C_FIELD(arg0, void **, 0xC0);
            M2C_FIELD(temp_a0, u16 *, 0x3A) = (u16) (M2C_FIELD(temp_a0, u16 *, 0x3A) + M2C_FIELD(arg0, u16 *, 0x50));
            temp_a0_2 = M2C_FIELD(arg0, void **, 0xC4);
            M2C_FIELD(temp_a0_2, u16 *, 0x3A) = (u16) (M2C_FIELD(temp_a0_2, u16 *, 0x3A) - M2C_FIELD(arg0, u16 *, 0x50));
        }
        break;
    case 2:
        temp_v1_2 = M2C_FIELD(arg0, void **, 0xC0);
        M2C_FIELD(temp_v1_2, u16 *, 0x3A) = (u16) (M2C_FIELD(temp_v1_2, u16 *, 0x3A) + 0xC);
        temp_v1_3 = M2C_FIELD(arg0, void **, 0xC4);
        M2C_FIELD(temp_v1_3, u16 *, 0x3A) = (u16) (M2C_FIELD(temp_v1_3, u16 *, 0x3A) - 0xC);
        break;
    }
    temp_v1_4 = M2C_FIELD(arg0, void **, 0xC0);
    if ((u16) M2C_FIELD(temp_v1_4, u16 *, 0x3A) >= 0x780U) {
        M2C_FIELD(temp_v1_4, u16 *, 0x3A) = 0x708U;
    }
    temp_v1_5 = M2C_FIELD(arg0, void **, 0xC4);
    if ((u16) M2C_FIELD(temp_v1_5, u16 *, 0x3A) < 0x691U) {
        M2C_FIELD(temp_v1_5, u16 *, 0x3A) = 0x708U;
    }
    M2C_FIELD(arg0, s8 *, 1) = 1;
}

typedef struct { s32 x, y, z; } V181;
extern u8 D_800BFA00;
extern u8 *D_800BF860;
void func_8011A6C4(u8 *a) {
    V181 v;
    u8 *r;
    u8 *p;
    s16 w;
    switch (a[5]) {
    case 0:
        if (D_800BFA00 == 4) {
            f_PlaySoundEffect(0x95, 0xF, 0);
            v = *(V181 *)(a + 0x2C);
            *(s16 *)((u8 *)&v + 2) += 0x32;
            *(s16 *)((u8 *)&v + 6) += 0x50;
            r = (u8 *)f_SpawnTransientEffectAtFixedPosition(0x24, &v, -0x96);
            if (r != 0) {
                r[0x28] |= 0x80;
            }
            a[5]++;
        }
        break;
    case 1:
        if ((*(u16 *)g_FrameCounter & 3) == 0) {
            r = (u8 *)f_SpawnTransientEffectAtFixedPosition(0x503, a + 0x2C, -0x32);
            if (r != 0) {
                r[0x28] |= 0x80;
            }
        }
        if ((*(u16 *)(*(u8 **)(a + 0xC4) + 0x3A) -= 0x100) <= 0x80) {
            D_800BF860 = a;
            D_800BFA00 = 5;
            a[8]--;
            a[5]++;
        }
        w = (*(u16 *)(a + 0xBA) * 15) / 10;
        p = *(u8 **)(a + 0xC4);
        *(s16 *)(p + 0x3C) = w;
        *(s16 *)(p + 0x38) = w;
        break;
    case 2:
        if (D_800BFA00 == 6) {
            a[4] = 2;
        }
        break;
    }
    a[1] = 1;
    f_UpdateActorScaledModelTransforms(a);
}

void func_8011A8A0(u8 *a)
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
/* func_8011AFD8, inlined */
static inline void func_8011AFD8_inl(u8 *a) {
    M2C_FIELD(a, void **, 0x3C) = g_FileTableEntry10;
    f_StartActorTimedFrameSequence(a, D_80144360, 4);
    a[0xD] = 1;
    M2C_FIELD(a, s16 *, 0x5C) = 0;
    a[0xB] = 0x10;
    M2C_FIELD(a, s16 *, 0x5A) = 0;
    a[0x47] = 0;
    a[8] = 0;
}
/* func_8011B058, inlined */
static inline void func_8011B058_inl(u8 *a)
{
    *(void **)(a + 0x3C) = g_FileTableEntry10;
    f_StartActorTimedFrameSequence(a, D_80144360, 5);
    a[0xD] = 1;
    a[0xB] = 0x10;
    *(s16 *)(a + 0x5C) = 0;
    *(s16 *)(a + 0x5A) = 0;
    a[0x47] = 0;
    a[8] = 0xF0;
}
/* func_8011B0DC, inlined */
static inline void func_8011B0DC_inl(u8 *a)
{
    if (f_InitializeSinglePartActorModel(a, 0xC, 0x15) == 0) {
        *(s16 *)(a + 0x54) = 0;
        *(s16 *)(a + 0x56) = 0;
        *(s16 *)(a + 0x58) = 0;
    }
}
/* func_8011B11C, inlined */
static inline void func_8011B11C_inl(void *arg0) {
    void *temp_v0;

    if (g_FreeModelPartCount < 2) {
        M2C_FIELD(arg0, s8 *, 4) = 3;
        return;
    }
    f_InitializeSinglePartActorModel(arg0, 0xC, 0);
    M2C_FIELD(arg0, s8 *, 0xB) = 7;
    M2C_FIELD(M2C_FIELD(arg0, void **, 0xC0), s16 *, 2) = -0x40;
    M2C_FIELD(M2C_FIELD(arg0, void **, 0xC0), s16 *, 0xC) = -0x700;
    M2C_FIELD(M2C_FIELD(arg0, void **, 0xC0), s16 *, 0x3A) = 0x708;
    temp_v0 = f_AllocateActorModelPart();
    M2C_FIELD(arg0, void **, 0xC4) = temp_v0;
    M2C_FIELD(temp_v0, s16 *, 6) = -1;
    M2C_FIELD(M2C_FIELD(arg0, void **, 0xC4), s16 *, 0) = 0;
    M2C_FIELD(M2C_FIELD(arg0, void **, 0xC4), s16 *, 2) = 0x60;
    M2C_FIELD(M2C_FIELD(arg0, void **, 0xC4), s16 *, 4) = 0;
    M2C_FIELD(M2C_FIELD(arg0, void **, 0xC4), s16 *, 8) = 0;
    M2C_FIELD(M2C_FIELD(arg0, void **, 0xC4), s16 *, 0xA) = 0;
    M2C_FIELD(M2C_FIELD(arg0, void **, 0xC4), s16 *, 0xC) = -0x600;
    M2C_FIELD(M2C_FIELD(arg0, void **, 0xC4), s16 *, 0x3A) = 0x708;
    M2C_FIELD(arg0, s16 *, 0x56) = 0xC00;
    M2C_FIELD(arg0, s16 *, 0x54) = 0;
    M2C_FIELD(arg0, s16 *, 0x58) = 0;
    M2C_FIELD(arg0, s8 *, 8) = 2;
    M2C_FIELD(arg0, s8 *, 9) = 2;
    M2C_FIELD(arg0, s16 *, 0x50) = 0;
    f_UpdateActorUnscaledModelTransforms(arg0);
    func_8013DE84(arg0);
}
/* func_8011B22C, inlined */
static inline void func_8011B22C_inl(u8 *a) {
    if (f_InitializeSinglePartActorModel(a, 1, 0x13) == 0) {
        M2C_FIELD(a, s16 *, 0x54) = 0x400;
        M2C_FIELD(a, s16 *, 0x56) = 0x800;
        M2C_FIELD(a, s16 *, 0x58) = -0x100;
        M2C_FIELD(a, s16 *, 0x40) = 0x64;
    }
}
/* func_8011B460, inlined */
static inline void func_8011B460_inl(u8 *a) {
    M2C_FIELD(a, void **, 0x3C) = g_FileTableEntry10;
    f_StartActorTimedFrameSequence(a, D_80144360, 7);
    a[0xD] = 1;
    a[0xB] = 0x11;
    a[8] = 0xE0;
    M2C_FIELD(a, s16 *, 0x5C) = 0;
    M2C_FIELD(a, s16 *, 0x5A) = 0;
    a[0x47] = 0;
    M2C_FIELD(a, s16 *, 0x7A) = 0x1000;
    M2C_FIELD(a, s16 *, 0x7C) = 0x1000;
    M2C_FIELD(a, s16 *, 0x7E) = 0x1000;
}
/* func_8011B538, inlined */
static inline void func_8011B538_inl(u8 *a) {
    if (f_InitializeSinglePartActorModel(a, 0xC, D_80141AB7) == 0) {
        M2C_FIELD(a, s16 *, 0x54) = 0;
        M2C_FIELD(a, s16 *, 0x56) = 0;
        M2C_FIELD(a, s16 *, 0x58) = 0;
    }
}
/* func_8011B618, inlined */
static inline void func_8011B618_inl(u8 *a) {
    if (f_InitializeSinglePartActorModel(a, 0xC, 0x12) == 0) {
        M2C_FIELD(a, s16 *, 0x54) = 0;
        M2C_FIELD(a, s16 *, 0x56) = 0;
        M2C_FIELD(a, s16 *, 0x58) = 0;
        a[0xD] |= 4;
        M2C_FIELD(a, u8 **, 0xC0)[0x3F] = 0x30;
        a[0x46] = 0;
    }
}
/* func_8011B57C, inlined */
static inline void func_8011B57C_inl(u8 *a)
{
    u8 *t = g_Tomba;

    *(s16 *)(a + 0x2E) = *(s16 *)(t + 0x2E);
    *(s16 *)(a + 0x32) = *(s16 *)(t + 0x32);
    *(s16 *)(a + 0x36) = *(s16 *)(t + 0x36);
    *(s16 *)(a + 0x56) = *(s16 *)(t + 0x140);
    *(s16 *)(a + 0x58) = *(s16 *)(t + 0x58);
    if (t[0x29] != 0) {
        f_SpawnTransientEffectAtFixedPosition(0x506, a + 0x2C, -0x32);
        a[4] = 3;
    }
    if (f_TestAndQueueActorForRender(a) != 0) {
        f_UpdateActorUnscaledModelTransforms(a);
    }
}
void func_8011A9E4(u8 *a)
{
    s16 v[6];
    u8 *p;
    u8 *q;

    switch (a[4]) {
    case 0:
        a[4] = 1;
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
            func_8011B11C_inl(a);
            break;
        case 4:
            func_8011B22C_inl(a);
            break;
        case 5:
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
            func_8011B460_inl(a);
            break;
        case 7:
            func_8011B538_inl(a);
            break;
        case 8:
            func_8011B618_inl(a);
            break;
        }
        break;
    case 1:
        switch (a[3]) {
        case 0:
        case 1:
            a[1] = 1;
            f_AdvanceActorTimedFrameSequence(a);
            break;
        case 2:
            func_8011A3C0(a);
            break;
        case 3:
            func_8011A554(a);
            break;
        case 4:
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
            func_8011A6C4(a);
            break;
        case 6:
            f_TestAndQueueActorForRender(a);
            break;
        case 7:
            func_8011B57C_inl(a);
            break;
        case 8:
            func_8011A8A0(a);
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

void func_8011AFD8(u8 *a) {
    M2C_FIELD(a, void **, 0x3C) = g_FileTableEntry10;
    f_StartActorTimedFrameSequence(a, D_80144360, 4);
    a[0xD] = 1;
    M2C_FIELD(a, s16 *, 0x5C) = 0;
    a[0xB] = 0x10;
    M2C_FIELD(a, s16 *, 0x5A) = 0;
    a[0x47] = 0;
    a[8] = 0;
}

void func_8011B034(void *arg0) {
    M2C_FIELD(arg0, s8 *, 1) = 1;
    f_AdvanceActorTimedFrameSequence();
}

void func_8011B058(u8 *a)
{
    *(void **)(a + 0x3C) = g_FileTableEntry10;
    f_StartActorTimedFrameSequence(a, D_80144360, 5);
    a[0xD] = 1;
    a[0xB] = 0x10;
    *(s16 *)(a + 0x5C) = 0;
    *(s16 *)(a + 0x5A) = 0;
    a[0x47] = 0;
    a[8] = 0xF0;
}

void func_8011B0B8(void *arg0) {
    M2C_FIELD(arg0, s8 *, 1) = 1;
    f_AdvanceActorTimedFrameSequence();
}

void func_8011B0DC(u8 *a)
{
    if (f_InitializeSinglePartActorModel(a, 0xC, 0x15) == 0) {
        *(s16 *)(a + 0x54) = 0;
        *(s16 *)(a + 0x56) = 0;
        *(s16 *)(a + 0x58) = 0;
    }
}

void func_8011B11C(void *arg0) {
    void *temp_v0;

    if (g_FreeModelPartCount < 2) {
        M2C_FIELD(arg0, s8 *, 4) = 3;
        return;
    }
    f_InitializeSinglePartActorModel(arg0, 0xC, 0);
    M2C_FIELD(arg0, s8 *, 0xB) = 7;
    M2C_FIELD(M2C_FIELD(arg0, void **, 0xC0), s16 *, 2) = -0x40;
    M2C_FIELD(M2C_FIELD(arg0, void **, 0xC0), s16 *, 0xC) = -0x700;
    M2C_FIELD(M2C_FIELD(arg0, void **, 0xC0), s16 *, 0x3A) = 0x708;
    temp_v0 = f_AllocateActorModelPart();
    M2C_FIELD(arg0, void **, 0xC4) = temp_v0;
    M2C_FIELD(temp_v0, s16 *, 6) = -1;
    M2C_FIELD(M2C_FIELD(arg0, void **, 0xC4), s16 *, 0) = 0;
    M2C_FIELD(M2C_FIELD(arg0, void **, 0xC4), s16 *, 2) = 0x60;
    M2C_FIELD(M2C_FIELD(arg0, void **, 0xC4), s16 *, 4) = 0;
    M2C_FIELD(M2C_FIELD(arg0, void **, 0xC4), s16 *, 8) = 0;
    M2C_FIELD(M2C_FIELD(arg0, void **, 0xC4), s16 *, 0xA) = 0;
    M2C_FIELD(M2C_FIELD(arg0, void **, 0xC4), s16 *, 0xC) = -0x600;
    M2C_FIELD(M2C_FIELD(arg0, void **, 0xC4), s16 *, 0x3A) = 0x708;
    M2C_FIELD(arg0, s16 *, 0x56) = 0xC00;
    M2C_FIELD(arg0, s16 *, 0x54) = 0;
    M2C_FIELD(arg0, s16 *, 0x58) = 0;
    M2C_FIELD(arg0, s8 *, 8) = 2;
    M2C_FIELD(arg0, s8 *, 9) = 2;
    M2C_FIELD(arg0, s16 *, 0x50) = 0;
    f_UpdateActorUnscaledModelTransforms(arg0);
    func_8013DE84(arg0);
}

void func_8011B22C(u8 *a) {
    if (f_InitializeSinglePartActorModel(a, 1, 0x13) == 0) {
        M2C_FIELD(a, s16 *, 0x54) = 0x400;
        M2C_FIELD(a, s16 *, 0x56) = 0x800;
        M2C_FIELD(a, s16 *, 0x58) = -0x100;
        M2C_FIELD(a, s16 *, 0x40) = 0x64;
    }
}

void func_8011B27C(u8 *a) {
    s16 v[6];
    u8 *e;
    if (D_800BFA00 >= 3) {
        a[4] = 2;
    } else {
        if (--H(a, 0x40) > 0) {
            goto end;
        }
        v[1] = UH(P_7be1(a, 0xC0), 0x2C) + (H(P_7be1(a, 0xC0), 0x18) >> 5);
        v[3] = UH(P_7be1(a, 0xC0), 0x30) + (H(P_7be1(a, 0xC0), 0x1E) >> 5);
        v[5] = UH(P_7be1(a, 0xC0), 0x34) + (H(P_7be1(a, 0xC0), 0x24) >> 5);
        e = (u8 *)f_SpawnTransientEffectAtFixedPosition(0x14, v, -0x32);
        if (e != NULL) {
            e[0x28] |= 0x80;
        }
        H(a, 0x40) = (rand() & 0x3F) + 0x78;
    }
end:
    a[1] = 1;
    f_UpdateActorUnscaledModelTransforms(a);
}

extern s32 f_InitializeSinglePartActorModel();
extern u8 *f_AllocateActorModelPart();
void func_8011B378(u8 *a) {
    u8 *p;
    if (f_InitializeSinglePartActorModel(a, 0xC, 0x19) != 0) {
        return;
    }
    if (g_FreeModelPartCount <= 0) {
        a[4] = 3;
        return;
    }
    a[8] = 2;
    a[9] = 2;
    p = f_AllocateActorModelPart();
    P_7be1(a, 0xC4) = p;
    H(p, 6) = -1;
    H(P_7be1(a, 0xC4), 0) = 0x32;
    H(P_7be1(a, 0xC4), 2) = 0;
    H(P_7be1(a, 0xC4), 4) = 0;
    H(P_7be1(a, 0xC4), 8) = 0;
    H(P_7be1(a, 0xC4), 0xA) = 0;
    H(P_7be1(a, 0xC4), 0xC) = 0;
    H(P_7be1(a, 0xC4), 0x38) = 0x1770;
    H(P_7be1(a, 0xC4), 0x3A) = 0x1000;
    H(P_7be1(a, 0xC4), 0x3C) = 0x1770;
    f_SetActorPartModel(P_7be1(a, 0xC4), 0x12, 0);
    H(a, 0x56) = -0xFA;
}

void func_8011B460(u8 *a) {
    M2C_FIELD(a, void **, 0x3C) = g_FileTableEntry10;
    f_StartActorTimedFrameSequence(a, D_80144360, 7);
    a[0xD] = 1;
    a[0xB] = 0x11;
    a[8] = 0xE0;
    M2C_FIELD(a, s16 *, 0x5C) = 0;
    M2C_FIELD(a, s16 *, 0x5A) = 0;
    a[0x47] = 0;
    M2C_FIELD(a, s16 *, 0x7A) = 0x1000;
    M2C_FIELD(a, s16 *, 0x7C) = 0x1000;
    M2C_FIELD(a, s16 *, 0x7E) = 0x1000;
}

void func_8011B4D0(void) {
    f_TestAndQueueActorForRender();
}

void func_8011A9E4();
void func_8011C3BC();
void func_8011BF60();
void f_UpdateKujaraReflectorRewardPickup();
u8 *func_8011B4F0(s32 a) {
    u8 *p = f_AllocateActor(a, 1, 3, 16);

    if (p == NULL) {
        return NULL;
    }
    M2C_FIELD(p, void **, 0x1C) = func_8011A9E4;
    p[0x3] = 7;
    return p;
}

void func_8011B538(u8 *a) {
    if (f_InitializeSinglePartActorModel(a, 0xC, D_80141AB7) == 0) {
        M2C_FIELD(a, s16 *, 0x54) = 0;
        M2C_FIELD(a, s16 *, 0x56) = 0;
        M2C_FIELD(a, s16 *, 0x58) = 0;
    }
}

void func_8011B57C(u8 *a)
{
    u8 *t = g_Tomba;

    *(s16 *)(a + 0x2E) = *(s16 *)(t + 0x2E);
    *(s16 *)(a + 0x32) = *(s16 *)(t + 0x32);
    *(s16 *)(a + 0x36) = *(s16 *)(t + 0x36);
    *(s16 *)(a + 0x56) = *(s16 *)(t + 0x140);
    *(s16 *)(a + 0x58) = *(s16 *)(t + 0x58);
    if (t[0x29] != 0) {
        f_SpawnTransientEffectAtFixedPosition(0x506, a + 0x2C, -0x32);
        a[4] = 3;
    }
    if (f_TestAndQueueActorForRender(a) != 0) {
        f_UpdateActorUnscaledModelTransforms(a);
    }
}

void func_8011B618(u8 *a) {
    if (f_InitializeSinglePartActorModel(a, 0xC, 0x12) == 0) {
        M2C_FIELD(a, s16 *, 0x54) = 0;
        M2C_FIELD(a, s16 *, 0x56) = 0;
        M2C_FIELD(a, s16 *, 0x58) = 0;
        a[0xD] |= 4;
        M2C_FIELD(a, u8 **, 0xC0)[0x3F] = 0x30;
        a[0x46] = 0;
    }
}

void func_8011B674(u8 *a)
{
    u8 *g;

    switch (a[4]) {
    case 0:
        if (f_InitializeSinglePartActorModel(a, 0xC, 0x2F) != 0) {
            break;
        }
        *(s16 *)(a + 0x88) = -0x5A;
        *(s16 *)(a + 0x8A) = 0x4B;
        *(s16 *)(a + 0x80) = 0x3C;
        *(s16 *)(a + 0x82) = 0x78;
        *(s16 *)(a + 0x84) = 0x96;
        *(s16 *)(a + 0x8C) = 0;
        *(s16 *)(a + 0x86) = 0x64;
        a[0x29] = 0;
        *(s16 *)(a + 0x58) = 0;
        *(s16 *)(a + 0x56) = 0;
        *(s16 *)(a + 0x54) = 0;
        f_UpdateActorUnscaledModelTransforms(a);
        a[4]++;
        break;
    case 1:
        if (D_800BFA00 == 2) {
            a[4] = 3;
            break;
        }
        g = g_Tomba;
        if (g[0x6E] == 0) {
            a[1] = g[1];
            f_AttachActorToTombaModelPart(a, a + 0x88, 0, 0);
        }
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

u8 *func_8011B79C(void) {
    u8 *p = f_AllocateActorRecordByType(1, 3, 1);

    if (p == NULL) {
        return NULL;
    }
    p[0x2] = 18;
    p[0x3] = 0;
    M2C_FIELD(p, void **, 0x1C) = func_8011B674;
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
void func_8011B7F4(s32 xy0, s32 xy1, s32 otz) {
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
#define H(p,o) (*(s16 *)((u8 *)(p) + (o)))
#define U(p,o) (*(u16 *)((u8 *)(p) + (o)))
void func_8011B958(u8 *a) {
    u8 *o = *(u8 **)(a + 0x10);
    u8 *m = *(u8 **)(o + 0xC0);
    switch (a[4]) {
    case 0:
        a[4] = 1;
        a[0xB] = 0x14;
        switch (a[3]) {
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
        ApplyMatrixSV(m + 0x18, &g_ScratchVectorB_SV195, a + 0x60);
        H(a,0x60) += U(o,0x2E);
        H(a,0x62) += U(o,0x32);
        H(a,0x64) += U(o,0x36);
        break;
    case 1:
        if (o[4] == 3) {
            a[4] = 3;
            break;
        }
        a[1] = o[1];
        if (a[1] != 0) {
            switch (a[3]) {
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
            ApplyMatrixSV(m + 0x18, &g_ScratchVectorA_SV195, a + 0x68);
            H(a,0x68) += U(m,0x2C);
            H(a,0x6A) += U(m,0x30);
            H(a,0x6C) += U(m,0x34);
        }
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

extern void f_StartActorTimedFrameSequence();
extern u8 *f_SpawnSnowFireflyActor();
extern s32 rsin(s32);
extern s32 f_DestroyActor();
extern u32 g_FileTableEntry10_u32;
#define UH(p, o) (*(u16 *)((u8 *)(p) + (o)))
void func_8011BB48(u8 *a)
{
    u8 *p;
    u8 *o;
    s16 s;

    switch (a[4]) {
    case 0:
        a[0xB] = 0x11;
        a[0xD] = 3;
        a[0x18] = a[0x19] = a[0x1A] = 0x40;
        a[4] = 1;
        *(u32 *)(a + 0x3C) = g_FileTableEntry10_u32;
        f_StartActorTimedFrameSequence(a, D_80144360, 6);
        a[8] = 0xE0;
        H(a, 0x5C) = 0;
        H(a, 0x5A) = 0;
        a[0x47] = 0;
        H(a, 0x7A) = 0x1000;
        H(a, 0x7C) = 0x1000;
        H(a, 0x7E) = 0x1000;
        break;
    case 1:
        p = *(u8 **)(a + 0x10);
        if (p[4] == 3) {
            f_SpawnSnowFireflyActor(a + 0x2C, 0, a[3]);
            a[4] = 3;
            break;
        }
        o = *(u8 **)(p + 0xC0);
        if ((a[1] = p[1]) == 0) {
            break;
        }
        switch (a[3]) {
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
        H(a, 0x2E) = UH(o, 0x2C) + g_ScratchVectorB.x;
        H(a, 0x32) = UH(o, 0x30) + g_ScratchVectorB.y;
        H(a, 0x36) = UH(o, 0x34) + g_ScratchVectorB.z;
        switch (a[6]) {
        case 0:
            a[6]++;
            H(a, 0x50) = a[3] * 0x300;
            break;
        case 1:
            H(a, 0x50) = (H(a, 0x50) + 0x40) & 0xFFF;
            s = (rsin(H(a, 0x50)) >> 2) + 0x1000;
            H(a, 0x7A) = s;
            H(a, 0x7E) = s;
            H(a, 0x7C) = s;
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

void func_8011B958();
void func_8011BB48();
u8 *func_8011BDFC(u8 *a, s32 b) {
    u8 *p = f_AllocateActor(0, 0, 3, 0x18);

    if (p != NULL) {
    M2C_FIELD(p, void **, 0x1C) = func_8011B958;
    p[3] = b;
    M2C_FIELD(p, u8 **, 0x10) = a;
        return p;
    }
    return NULL;
}

extern u8 g_ViewMatrix[];
void func_8011BE5C(u8 *a)
{
    s32 pad[2];
    s32 v[3];
    s32 d, s;

    SetRotMatrix(g_ViewMatrix);
    SetTransMatrix(g_ViewMatrix);
    v[2] = func_8003F7A0(a + 0x60, &v[0]);
    d = func_8003F7A0(a + 0x68, &v[1]);
    s = d >> 10;
    v[2] = (d >> s) + (s << 9);
    if ((u32)(v[2] - 4) >= 0x7FC) {
        v[2] = -1;
    }
    if (v[2] > 0) {
        func_8011B7F4(v[0], v[1], v[2]);
    }
}

u8 *func_8011BF00(u8 *a, s32 b) {
    u8 *p = f_AllocateActor(0, 0, 3, 0x18);

    if (p != NULL) {
    M2C_FIELD(p, void **, 0x1C) = func_8011BB48;
    p[3] = b;
    M2C_FIELD(p, u8 **, 0x10) = a;
        return p;
    }
    return NULL;
}

u8 *func_8011C31C(s32 a);
void func_8011C204(u8 *a);
void func_8011BF60(u8 *a) {
    void *v;

    switch (a[4]) {
    case 0:
        v = g_FileTableEntry10;
        a[0xD] = 0;
        a[0xB] = 0x10;
        H(a, 0x5A) = 0;
        a[8] = 0;
        *(void **)(a + 0x3C) = v;
        f_StartActorTimedFrameSequence(a, D_80144360, 9);
        H(a, 0x40) = 0xF;
        a[4]++;
        H(a, 0x5C) = 0;
        a[0x47] = 0;
        H(a, 0x54) = 0;
        H(a, 0x56) = 0;
        H(a, 0x58) = 0;
        H(a, 0x42) = 0;
        if (a[5] == 2) {
            H(a, 0x2E) = 0x1194;
            H(a, 0x32) = -0x1B03;
            H(a, 0x36) = 0x24B8;
        }
        func_8011C31C(a);
    case 1:
        if (g_InsideWeaponlessInterior == 0) {
            a[4] = 3;
            break;
        }
        a[1] = 1;
        f_AdvanceActorTimedFrameSequence(a);
        switch (a[5]) {
        case 0:
            func_8011C204(a);
            break;
        case 1:
            switch (a[6]) {
            case 0:
                H(a, 0x50) = -0x10;
                H(a, 0x44) = 0x20;
                H(a, 0x48) = (0x1194 - H(a, 0x2E)) >> 5;
                H(a, 0x4A) = (-0x1B03 - H(a, 0x32)) >> 5;
                H(a, 0x4C) = (0x24B8 - H(a, 0x36)) >> 5;
                a[6]++;
                break;
            case 1:
                H(a, 0x2E) += H(a, 0x48);
                H(a, 0x36) += H(a, 0x4C);
                H(a, 0x32) += H(a, 0x4A);
                H(a, 0x50)++;
                H(a, 0x32) += H(a, 0x50);
                if (--H(a, 0x44) == 0) {
                    a[5]++;
                }
                break;
            }
            break;
        case 2:
            break;
        }
        if (--H(a, 0x40) == 0) {
            H(a, 0x40) = 0xF;
            if (H(a, 0x42) == 0) {
                f_StartActorTimedFrameSequence(a, D_80144360, 8);
            } else {
                f_StartActorTimedFrameSequence(a, D_80144360, 9);
            }
            H(a, 0x42) ^= 1;
        }
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void func_8011C204(u8 *a)
{
    s16 d = -0x3C;
    u8 *o;
    u8 *p1;
    u8 *p2;
    s16 ang;

    if (a[6] == 0) {
        o = g_Tomba;
        p1 = PP(o, 0xDC);
        p2 = PP(o, 0xD0);
        d = 1;
        ang = H(o, 0x56);
    } else {
        o = PP(a, 0x10);
        p1 = PP(o, 0xD8);
        p2 = PP(o, 0xCC);
        ang = H(o, 0x56);
    }
    H(a, 0x2E) = (W(p1, 0x2C) + W(p2, 0x2C)) / 2;
    H(a, 0x32) = (W(p1, 0x30) + W(p2, 0x30)) / 2 - 0xAA;
    H(a, 0x36) = (W(p1, 0x34) + W(p2, 0x34)) / 2;
    H(a, 0x2E) -= (rcos(ang) * d) >> 12;
    H(a, 0x36) -= (-rsin(ang) * d) >> 12;
}

u8 *func_8011C31C(s32 a) {
    u8 *p = f_AllocateActor(a, 1, 3, 40);

    if (p != NULL) {
        M2C_FIELD(p, void **, 0x1C) = func_8011C3BC;
        p[0x28] = (p[0x28] | 0x80);
    }
    return p;
}

u8 *func_8011C364(s32 a, s32 b) {
    u8 *p = f_AllocateActor(a, 0, 3, 39);

    if (p != NULL) {
        M2C_FIELD(p, void **, 0x1C) = func_8011BF60;
        p[0x5] = b;
        p[0x28] = (p[0x28] | 0x80);
    }
    return p;
}

void func_8011C3BC(u8 *a)
{
    u8 *p = *(u8 **)(a + 0x10);

    switch (a[4]) {
    case 0:
        if (f_InitializeSinglePartActorModel(a, 0xC, 0x32) != 0) {
            break;
        }
        *(s16 *)(a + 0x54) = 0;
        *(s16 *)(a + 0x56) = 0;
        *(s16 *)(a + 0x58) = 0;
        a[4]++;
        *(s16 *)(a + 0x2E) = *(s16 *)(p + 0x2E);
        *(s16 *)(a + 0x32) = *(s16 *)(p + 0x32) + 0xCD;
        *(s16 *)(a + 0x36) = *(s16 *)(p + 0x36);
    case 1:
        if (g_InsideWeaponlessInterior == 0) {
            a[4] = 3;
            break;
        }
        *(s16 *)(a + 0x2E) = *(s16 *)(p + 0x2E);
        *(s16 *)(a + 0x32) = *(s16 *)(p + 0x32) + 0xCD;
        *(s16 *)(a + 0x36) = *(s16 *)(p + 0x36);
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

extern u8 g_KujaraSummitProgress;
extern u8 D_800BF841;
#define AH(o) (*(s16 *)(a + (o)))
void func_8011C4E0(u8 *a)
{
    u8 *c = g_CameraState_u8Array;
    u8 *d;
    s32 v;

    switch (a[5]) {
    case 0:
        if (g_KujaraSummitProgress & 0x10) {
            AH(0x86) = 0x7D0;
            AH(0xBA) = 0x1400;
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
            AH(0x40) = 10;
            a[5]++;
            c[0x64] = 8;
            d = g_Camera;
            {
                s16 x = AH(0x2E) - *(s16 *)(d + 0xE);
                s16 z = AH(0x36) - *(s16 *)(d + 0x16);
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
        if (--AH(0x40) == 0) {
            AH(0x40) = 0x10;
            a[5]++;
        }
        break;
    case 3:
        if (--AH(0x40) == 0) {
            AH(0x40) = 0x10;
            a[5]++;
        }
        break;
    case 4:
        *(s16 *)(c + 0x3E) += 100;
        if (--AH(0x40) == 0) {
            a[5]++;
            **(s16 **)(a + 0xC0) = 0;
            *(s16 *)(*(u8 **)(a + 0xC0) + 4) = 0;
            AH(0x40) = 8;
        }
        break;
    case 5:
        AH(0xBA) += 0x80;
        if (--AH(0x40) == 0) {
            AH(0x40) = 0x10;
            AH(0x86) = 0x7D0;
            a[5]++;
        }
        break;
    case 6:
        if (--AH(0x40) == 0) {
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
void func_8011C784(u8 *a)
{
    u8 *st;

    switch (a[4]) {
    case 0:
        if (a[3] == 3) {
            if (f_InitializeSinglePartActorModel(a, 0xC, 0x23) != 0) {
                break;
            }
            st = (u8 *)&g_GameState;
            if ((*(u16 *)(st + 0x5E6) >> st[0]) & 1) {
                *(s32 *)(*(u8 **)(a + 0xC0) + 0x40) = 0;
                st[0x144] |= 0x10;
            }
        } else {
            if (f_InitializeSinglePartActorModel(a, 0xC, 0) != 0) {
                break;
            }
            *(s32 *)(*(u8 **)(a + 0xC0) + 0x40) = 0;
        }
        a[0] = 1;
        a[4]++;
        *(s16 *)(a + 0x80) = D_80141318[a[3]][0];
        *(s16 *)(a + 0x82) = *(s16 *)(a + 0x80) * 2;
        *(s16 *)(a + 0x84) = D_80141318[a[3]][1];
        *(s16 *)(a + 0x86) = D_80141318[a[3]][2];
        a[0x2B] = 0;
        f_UpdateActorUnscaledModelTransforms(a);
        if (a[3] == 0 && (g_PurifiedAreas & 0x10)) {
            *(s16 *)(a + 0x86) += 0x12C;
        }
        break;
    case 1:
        f_TestAndQueueActorForRenderWithYOffset(a, (s16)(g_TombaY_u16 - *(u16 *)(a + 0x32)));
        if (a[3] == 3) {
            func_8011C4E0(a);
            f_UpdateActorScaledModelTransforms(a);
            a[0x2B] = 0;
        }
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

typedef struct { s16 x, y, z; } AreaVec3s;
extern AreaVec3s D_80141344[];
void func_8011C974(u8 *a) {
    s16 i;

    switch (a[6]) {
    case 0:
        if (--M2C_FIELD(a, s16 *, 0x40) <= 0) {
            a[6]++;
        }
        break;
    case 1:
        if (!(*(u16 *)g_FrameCounter & 0xF)) {
            M2C_FIELD(a, s16 *, 0xB8) = D_80141344[M2C_FIELD(a, s16 *, 0x7A)].x;
            M2C_FIELD(a, s16 *, 0xBA) = D_80141344[M2C_FIELD(a, s16 *, 0x7A)].y;
            M2C_FIELD(a, s16 *, 0xBC) = D_80141344[M2C_FIELD(a, s16 *, 0x7A)].z;
            M2C_FIELD(a, s16 *, 0x7A) = (M2C_FIELD(a, s16 *, 0x7A) + 1) & 7;
        }
        break;
    }
    if ((s16)func_8011D504(a)) {
        func_8011D414(a, 0);
        a[5] = 3;
        a[6] = 0;
        M2C_FIELD(a, s16 *, 0x6C) = 0;
    }
}

#define F16(p, o) M2C_FIELD(p, s16 *, o)
#define C0(p) M2C_FIELD(p, u8 **, 0xC0)
void func_8011CA8C(u8 *a)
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
            if (M2C_FIELD(g, s32 *, 0x5C) == 0) {
                f_SpawnAreaIndexedPersistentPickupOnce(a, 7);
                M2C_FIELD(g, s32 *, 0x5C) = s;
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

void func_8011CCE8(u8 *a)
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
            func_8011D414(a, a[0x5E]);
            a[6] = 1;
            M2C_FIELD(a, s16 *, 0x6C) = 1;
        }
    } else if ((s16)func_8011D504(a)) {
        M2C_FIELD(*(u8 **)(a + 0xC0), u16 *, 0x38) = M2C_FIELD(a, s16 *, 0x64);
        M2C_FIELD(*(u8 **)(a + 0xC0), u16 *, 0x3A) = M2C_FIELD(a, s16 *, 0x66);
        func_8011D414(a, 0);
        a[6] = 0;
        M2C_FIELD(a, s16 *, 0x6C) = 0;
    }
    if (M2C_FIELD(a, s16 *, 0x50) > 0x20) {
        M2C_FIELD(a, s16 *, 0x50)--;
    }
    func_8011D568(a);
}

/* Main lifecycle for the destructible aquatic plant used by Secret of the Aquatic Plant, including active
 * reactions and destruction completion. */
void f_UpdateAquaticPlantActor(void *arg0) {
    u8 temp_v1;
    u8 temp_v1_2;

    temp_v1 = M2C_FIELD(arg0, u8 *, 4);
    switch (temp_v1) {                              /* switch 1; irregular */
    case 0:                                         /* switch 1 */
        f_InitializeAquaticPlantActor(arg0);
        return;
    case 1:                                         /* switch 1 */
        f_TestAndQueueActorForRender(arg0);
        temp_v1_2 = M2C_FIELD(arg0, u8 *, 5);
        switch (temp_v1_2) {                        /* switch 2; irregular */
        case 0:                                     /* switch 2 */
            func_8011C974(arg0);
            break;
        case 3:                                     /* switch 2 */
            func_8011CCE8(arg0);
            break;
        case 4:                                     /* switch 2 */
            func_8011D230(arg0);
            break;
        }
        func_8011D354(arg0);
        func_8011CA8C(arg0);
        M2C_FIELD(arg0, s8 *, 0x29) = 0;
        if (M2C_FIELD(arg0, u8 *, 1) != 0) {
            f_UpdateActorScaledOffsetModelTransforms(arg0);
            return;
        }
        return;
    case 2:                                         /* switch 1 */
        f_CompleteAquaticPlantDestruction(arg0);
        return;
    case 3:                                         /* switch 1 */
        f_DestroyActor(arg0);
        break;
    }
}

extern u8 D_800BF9CC;
void f_UpdateAquaticPlantActor();
void f_UpdateKujarasFavoriteRewardActor();
/* Spawns aquatic-plant variant 6 at a Kujara Ranch reward placement while AquaticPlantsDestroyed bit 6 is
 * clear. Returns true only when the actor allocation succeeds. */
s32 f_TrySpawnKujaraRanchAquaticPlant(u8 *a)
{
    u8 *p;

    if (D_800BF9CC & 0x40) {
        return 0;
    }
    {
        p = f_AllocateActor(a, 1, 4, 3);
        if (p != NULL) {
            p[3] = 6;
            *(void **)(p + 0x1C) = f_UpdateAquaticPlantActor;
            p[0x2A] = a[0x2A];
            *(s16 *)(p + 0x2E) = *(s16 *)(a + 0x2E);
            *(s16 *)(p + 0x32) = *(s16 *)(a + 0x32);
            *(s16 *)(p + 0x36) = *(s16 *)(a + 0x36);
            return 1;
        }
    }
    return 0;
}

extern s16 g_GroundYaw;
extern s16 g_GroundPitch;
/* Initializes the aquatic plant model, collision, transform, timers, and terrain-aligned orientation. */
void f_InitializeAquaticPlantActor(u8 *a)
{
    if (f_InitializeSinglePartActorModel(a, 0xC, 0x22) == 0) {
        u8 *c;
        a[0xB] = 0xF;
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
        func_8011D568(a);
        if (func_80048894(a) != 0) {
            u16 z = g_GroundHeight;
            u16 x = g_GroundYaw;
            u16 y = g_GroundPitch;
            H(a, 0x32) = z;
            H(a, 0x56) = x;
            H(a, 0x58) = y & 0xFFF;
        }
        f_UpdateActorScaledOffsetModelTransforms(a);
    }
}

void func_8011D230(u8 *a)
{
    if (a[0x29] == 0) {
        func_8011D414(a, 1);
        a[5] = 3;
        a[6] = 1;
        *(s16 *)(a + 0x6C) = 1;
    }
}

/* Spawns plant-break effects, starts Secret of the Aquatic Plant (event 0x7F), increments the destruction
 * count, and queues the ten-plant message.\n\nEvent ownership atlas: starts 0x7F Secret of the Aquatic Plant. */
void f_CompleteAquaticPlantDestruction(u8 *a) {
    f_SpawnEffectTemplateInstances(M2C_FIELD(M2C_FIELD(a, u8 **, 0xC0), s32 *, 0x40), a + 0x2C, 0xA00, 0x24);
    f_PlaySoundEffect(0xC, 0, 0);
    M2C_FIELD(a, s16 *, 0x32) -= 0x96;
    f_SpawnEffectTemplateInstances(M2C_FIELD(M2C_FIELD(a, u8 **, 0xC0), s32 *, 0x40), a + 0x2C, 0xA00, 0x2C);
    f_PlaySoundEffect(0xC, 0, 0);
    if (f_StartEvent(0x7F) >= 0) {
        g_GameState.pad1[0x15B] |= 0x40;
        if (++g_GameState.pad1[0x1C0] >= 10) {
            f_QueueResourceMessage(0x6E, 0x41);
        }
    }
    a[4] = 3;
}

#define F16(p, o) M2C_FIELD(p, s16 *, o)
#define C0(p) M2C_FIELD(p, u8 **, 0xC0)
void func_8011D354(u8 *a)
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

void func_8011D414(u8 *a, s16 b)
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

s32 func_8011D504(u8 *a)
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

void func_8011D568(void *arg0) {
    s32 temp_v0_2;
    u32 temp_v0;

    temp_v0 = (u16) M2C_FIELD(M2C_FIELD(arg0, void **, 0xC0), u16 *, 0x38) >> 5;
    M2C_FIELD(arg0, s16 *, 0x80) = (s16) temp_v0;
    M2C_FIELD(arg0, s16 *, 0x82) = (s16) (temp_v0 * 2);
    temp_v0_2 = (s32) (M2C_FIELD(M2C_FIELD(arg0, void **, 0xC0), u16 *, 0x3A) * 0x113) >> 0xC;
    M2C_FIELD(arg0, s16 *, 0x84) = (s16) temp_v0_2;
    M2C_FIELD(arg0, s16 *, 0x86) = (s16) (temp_v0_2 + 0x32);
}

extern u8 g_FileTable[];
extern u8 D_8014005C[];
extern u8 D_1F80027A;
void func_8011D5BC(u8 *a)
{
    s32 d;
    s16 h;

    switch (a[4]) {
    case 0:
        if (f_InitializeSinglePartActorModel(a, 0xC, 0x16) != 0) {
            break;
        }
        *(s16 *)(a + 0x56) = 0xC00;
        *(s16 *)(a + 0x80) = 0x1A7;
        *(s16 *)(a + 0x82) = 0x34E;
        *(s16 *)(a + 0x84) = 0x3E;
        a[0] = 1;
        *(s16 *)(a + 0x86) = 0x72;
        a[0x2B] = 0;
        a[0x29] = 0;
        *(s16 *)(a + 0x60) = 0;
        *(s16 *)(a + 0x96) = 0;
        a[0xBF] = 0;
        a[0x46] = 0;
        *(s16 *)(a + 0x40) = 0;
        a[4]++;
        break;
    case 1:
        if (f_TestAndQueueActorForRender(a) == 0 && (u32)(g_TombaZone - 0xF) < 4 && g_TombaY_s16 < -0x2648) {
            f_MarkAndQueueActorForRenderByClass(a);
        }
        if (D_1F80027A != 0) {
            break;
        }
        if (a[1] != 0) {
            h = *(s16 *)(a + 0x44);
            if (h != 0) {
                d = h >> 8;
                if (h < -0x20) {
                    *(s16 *)(a + 0x44) = h + 0x20;
                } else if (h > 0x20) {
                    *(s16 *)(a + 0x44) = h - 0x20;
                } else {
                    *(s16 *)(a + 0x44) = 0;
                }
            } else {
                d = 0;
            }
            if (a[0x29] != 0) {
                d += *(s16 *)(a + 0x60) * 40 / *(s16 *)(a + 0x80);
                d >>= 2;
            }
            if (d != 0) {
                *(s16 *)(*(u8 **)(a + 0xC0) + 0xC) += d;
                if (d > 0) {
                    if (*(s16 *)(*(u8 **)(a + 0xC0) + 0xC) >= 0x200) {
                        *(s16 *)(*(u8 **)(a + 0xC0) + 0xC) = 0x1FF;
                    }
                    if (a[0x46] != 1) {
                        a[0xBF] = 0;
                        a[0x46] = 1;
                    }
                } else {
                    if (*(s16 *)(*(u8 **)(a + 0xC0) + 0xC) < -0x1FF) {
                        *(s16 *)(*(u8 **)(a + 0xC0) + 0xC) = -0x1FF;
                    }
                    if (a[0x46] != 0xFF) {
                        a[0xBF] = 0;
                        a[0x46] = 0xFF;
                    }
                }
                if (a[0xBF] == 0) {
                    f_PlaySoundEffect(0x89, 0, 0);
                    a[0xBF] = 1;
                }
            } else {
                a[0xBF] = 0;
            }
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

extern u8 g_InteriorTransitionGate;
s32 func_8011D878(u8 *a)
{
    u8 *t = g_Tomba;

    switch (a[6]) {
    case 0:
        if (a[0x29] != 0 && (s8)g_SceneState_u8Array[5] == 0) {
            a[6]++;
            g_SceneState_u8Array[0x39] = 1;
            g_SceneState_u8Array[0x10] = 1;
            g_SceneState_u8Array[0xF] = a[3];
        }
        break;
    case 1:
        if (g_InsideWeaponlessInterior != 0) {
            a[6]++;
        }
        break;
    case 2:
        if (g_SceneState_u8Array[0x10] == 2 && g_SceneState_u8Array[7] == 0) {
            a[6]++;
        }
        break;
    case 3:
        if (*(s16 *)(a + 0x32) + *(s16 *)(a + 0x84) + 200 < *(s16 *)(t + 0x32)) {
            a[6]++;
        }
        break;
    case 4:
        if (a[0x29] != 0 && g_SceneState_u8Array[7] == 0) {
            a[6]++;
            g_SceneState_u8Array[0x39] = 1;
            g_SceneState_u8Array[0x10] = 3;
        }
        break;
    case 5:
        if (g_SceneState_u8Array[0x10] == 4) {
            a[6]++;
            g_SceneState_u8Array[0x10] = 0;
        }
        break;
    case 6:
        if (g_InteriorTransitionGate == 0) {
            a[6] = 0;
            return 1;
        }
        break;
    }
    if (a[6] >= 4) {
        a[0x29] = 0;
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
void func_8011DA24(u8 *a) {
    u8 *g = g_Tomba;

    switch (a[5]) {
    case 0:
        if (g_EventMythicalTowerOfStrength >= 3) {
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
        if (g_EventMythicalTowerOfStrength >= 3) {
            inl_gate(a, g);
        }
        break;
    case 2:
        {
            u8 *s = g_SceneState_u8Array;
            a[5] = 3;
            g_GameplayPhase = 1;
            s[0x31] = 1;
            s[7] = 2;
            H(s, 0x32) = 0x1100;
            f_SetDoubleBufferedClearColor(0, 0, 0);
        }
        break;
    }
}

#define P_7be1(p, o) (*(u8 **)((u8 *)(p) + (o)))
#define P_7be1(p, o) (*(u8 **)((u8 *)(p) + (o)))
#define P_7be1(p, o) (*(u8 **)((u8 *)(p) + (o)))
void func_8011DCE4(u8 *a)
{
    u8 *g = g_Tomba;
    s32 done;
    u16 t;

    switch (a[5]) {
    case 0:
        if (g_AreaSection == 5) {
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
            g_AreaSection = 1;
        }
        break;
    case 2:
        if (a[0x29] != 0 && g[0x29] != 0 && g[0x17B] == 0) {
            a[5] = 3;
            g_ScriptedInteractionMode_u8 = 2;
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
            H(s, 0x32) = 0x1100;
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
#define WW(p, o) (*(s32 *)((u8 *)(p) + (o)))
extern u8 D_80141374[];
extern u8 D_8014137C[];
extern DEF4T D_80141384[];
extern u8 g_Tomba_statusFlags;
static inline void def4_go(u8 *b)
{
    b[4] = 1;
    b[5] = 0;
    b[6] = 2;
    f_ApplyInteriorEntranceDoorMirroredYaw(b);
}
void func_8011DEF4(u8 *a)
{
    u8 *g;
    u8 *p;
    s32 st;

    switch (a[4]) {
    case 0:
        if (f_InitializeSinglePartActorModel(a, 0xC, D_80141374[a[3]]) != 0) {
            return;
        }
        a[4]++;
        a[0x28] |= 0x80;
        if (D_8014137C[a[3]] != 0) {
            a[0x2A] = D_8014137C[a[3]];
            if (D_80141384[a[3]].f0 != 0) {
                H(a, 0x60) = D_80141384[a[3]].f0 - UH(a, 0x2E);
            } else {
                H(a, 0x60) = D_80141384[a[3]].f0;
            }
            if (D_80141384[a[3]].f4 != 0) {
                H(a, 0x64) = D_80141384[a[3]].f4 - UH(a, 0x36);
            } else {
                H(a, 0x64) = D_80141384[a[3]].f4;
            }
            H(a, 0x62) = D_80141384[a[3]].f2;
            a[0x5F] = D_80141384[a[3]].f6;
            H(a, 0x82) = D_80141384[a[3]].f8;
            H(a, 0x80) = H(a, 0x82) / 2;
            {
                s16 t = D_80141384[a[3]].fA;
                a[0] = 1;
                H(a, 0x86) = t;
            }
            H(a, 0x84) = H(a, 0x86) / 2;
        }
        H(a, 0x5A) = UH(a, 0x56);
        H(a, 0x50) = 0;
        a[0x29] = 0;
        switch (a[3]) {
        case 0:
            a[0xBF] = 0;
            WW(WW(a, 0xC0), 0x40) = 0;
            H(a, 0x7E) = UH(a, 0x32);
            break;
        case 1:
            a[0xBF] = 1;
            {
                u8 *g1 = (u8 *)&g_SceneState;
                a[0x46] = 0;
                if (g1[0xE] != 0 && g1[0xF] == 1) {
                    def4_go(a);
                }
            }
            break;
        case 2:
            a[0x46] = 0;
            a[0xBF] = 1;
            UH(a, 0x64) += UH(a, 0x80);
            break;
        case 3:
            a[0x46] = 1;
            a[0xBF] = 1;
            if (g_EventMythicalTowerOfStrength == 0) {
                a[0x5E] = 0;
            } else if (g_EventMythicalTowerOfStrength < 3) {
                a[0x5E] = 1;
            } else {
                a[0x5E] = 2;
            }
            break;
        case 4:
            a[8] = 0;
            break;
        }
        break;
    case 1:
        g = (u8 *)&g_SceneState;
        if (g[0xE] != 0) {
            if (g[0xF] == a[3]) {
                f_QueueClass4ActorForRender(a);
            }
        } else {
            f_TestAndQueueActorForRender(a);
        }
        switch (a[3]) {
        case 0:
            if (g_InsideWeaponlessInterior == 0) {
                H(a, 0x32) = UH(a, 0x7E);
            } else {
                H(a, 0x32) = UH(a, 0x7E) + 0x12C;
            }
            func_8011D878(a);
            f_UpdateEntranceContactIndicator(a, 0x56);
            break;
        case 1:
            f_UpdateInteriorEntranceDoorTransition(a);
            f_UpdateEntranceContactIndicator(a, 0x59);
            break;
        case 2:
            if (g_Tomba_statusFlags & 4) {
                f_UpdateInteriorEntranceDoorTransition(a);
            }
            f_UpdateEntranceContactIndicator(a, 0x67);
            break;
        case 3:
            switch (a[0x5E]) {
            case 0:

                switch (a[5]) {
                case 0:
                    if (g_EventMythicalTowerOfStrength == 1) {
                        a[5] = 1;
                        f_SpawnMovingTransientEffectAtFixedPosition(0x510, a + 0x2C, -0x20, a + 0x54);
                        f_PlaySoundEffect(0xD, -0x1D, 0);
                    }
                    break;
                case 1:
                    if (g_EventMythicalTowerOfStrength >= 2) {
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
                func_8011DA24(a);
                f_UpdateEntranceContactIndicator(a, 0x6B);
                break;
            case 2:
                func_8011DCE4(a);
                f_UpdateEntranceContactIndicator(a, 0x6B);
                break;
            }
            break;
        case 4:
            st = a[6];
            switch (st) {
            case 0:
                if (a[0x29] != 0) {
                    s8 *g3 = (s8 *)&g_SceneState;
                    if (g3[5] == 0) {
                        a[6]++;
                        g_ScriptedInteractionMode_u8 = 2;
                        g3[0x39] = 1;
                        f_SetDoubleBufferedClearColor(0, 0, 0);
                    }
                }
                break;
            case 1:
                a[6]++;
                g_GameplayPhase = 4;
                {
                    u8 *g4 = (u8 *)&g_SceneState;
                    g4[7] = 2;
                    g4[0x31] = st;
                    H(g4, 0x32) = 0x817;
                }
                break;
            }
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

extern u8 g_InsideWeaponlessInterior;
void func_8011E4CC(void *arg0) {
    if (g_InsideWeaponlessInterior == 0) {
        M2C_FIELD(arg0, u16 *, 0x32) = (u16) M2C_FIELD(arg0, u16 *, 0x7E);
    } else {
        M2C_FIELD(arg0, u16 *, 0x32) = (u16) (M2C_FIELD(arg0, u16 *, 0x7E) + 0x12C);
    }
    func_8011D878(arg0);
    f_UpdateEntranceContactIndicator(arg0, 0x56);
}

void func_8011E528(s32 arg0) {
    f_UpdateInteriorEntranceDoorTransition();
    f_UpdateEntranceContactIndicator(arg0, 0x59);
}

void func_8011E558(s32 arg0) {
    if (g_Tomba_statusFlags & 4) {
        f_UpdateInteriorEntranceDoorTransition();
    }
    f_UpdateEntranceContactIndicator(arg0, 0x67);
}

void func_8011E59C(u8 *a) {
    switch (a[0x5E]) {
    case 0:
        switch (a[5]) {
        case 0:
            if (g_EventMythicalTowerOfStrength == 1) {
                a[5] = 1;
                f_SpawnMovingTransientEffectAtFixedPosition(0x510, a + 0x2C, -0x20, a + 0x54);
                f_PlaySoundEffect(0xD, -0x1D, 0);
            }
            break;
        case 1:
            if (g_EventMythicalTowerOfStrength >= 2) {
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
        func_8011DA24(a);
        f_UpdateEntranceContactIndicator(a, 0x6B);
        break;
    case 2:
        func_8011DCE4(a);
        f_UpdateEntranceContactIndicator(a, 0x6B);
        break;
    }
}

extern void f_SetDoubleBufferedClearColor();
void func_8011E6AC(u8 *a)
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
void func_8011E764(u8 *a)
{
    u8 *g;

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
void f_UpdateGhostStickerWarpSequence(u8 *a)
{
    u8 *p = g_Tomba;
    u8 *q = g_CameraState_u8Array;
    S808b *g;

    switch (a[5]) {
    case 0:
        if (a[0x29] != 0 && p[0x29] != 0 && p[0x17B] == 0) {
            if (g_StoredAppearanceAndPhysics & 0x200) {
                a[5]++;
                g_ScriptedInteractionMode_u8 = 2;
                f_ResetTombaControlState(p, q);
                p[4] = 4;
                p[5] = 0x21;
                p[6] = 0;
                f_SetTombaAnimationIfChanged(p, 2, 0);
            }
            f_StartEvent(0x7C);
        }
        break;
    case 1:
        a[5]++;
        q[0x64] = 1;
        *(s16 *)(q + 0x6E) = 0x80;
        *(s16 *)(q + 0x70) = -0x200;
        *(s16 *)(q + 0x6C) = D_801003F8 * 5;
        f_SetCameraFocusPosition(a + 0x2C, q);
        break;
    case 2:
        if (q[0x66] == 3 && f_StepActorYawTowardAngle(p, (s16)(*(s16 *)(p + 0x140) + 0x800), 0x100) != 0) {
            *(s16 *)(a + 0x40) = 0x18;
            *(s16 *)(a + 0x44) = 0;
            a[5]++;
        }
        break;
    case 3:
        if (*(s16 *)(a + 0x40) == 0) {
            if (f_IsEventPresentationComplete() != 0) {
                a[5]++;
                f_SetDoubleBufferedClearColor(0, 0, 0);
                g_GameplayPhase = 0;
                g = &g_SceneState_S808b;
                g->unk31 = 1;
                g->unk7 = 2;
                g->unk32 = 0x602;
                D_800BFA2B = 1;
            }
        } else {
            *(s16 *)(a + 0x40) -= 1;
            *(s32 *)(p + 0x2C) -= *(s16 *)(p + 0x48) * *(s16 *)(a + 0x44);
            *(s32 *)(p + 0x34) -= *(s16 *)(p + 0x4C) * *(s16 *)(a + 0x44);
            if (*(s16 *)(a + 0x44) < 0x2000) {
                *(s16 *)(a + 0x44) += 0x200;
            }
        }
        break;
    case 4:
        break;
    }
}

/* Lifecycle for the Ghost Sticker contact trigger; mode zero dispatches the warp sequence and all modes
 * maintain trigger rendering and cleanup. */
void f_UpdateGhostStickerTriggerActor(void *arg0) {
    u8 temp_v1;

    temp_v1 = M2C_FIELD(arg0, u8 *, 4);
    switch (temp_v1) {                              /* irregular */
    case 0:
        M2C_FIELD(arg0, u8 *, 4) = 1U;
        M2C_FIELD(arg0, s8 *, 0) = 1;
        if (M2C_FIELD(arg0, u8 *, 3) == 0) {
            M2C_FIELD(arg0, s16 *, 0x80) = 0x40;
            M2C_FIELD(arg0, s16 *, 0x82) = 0x80;
            M2C_FIELD(arg0, s16 *, 0x84) = 0xC8;
            M2C_FIELD(arg0, s16 *, 0x86) = 0x190;
        }
        M2C_FIELD(arg0, s8 *, 0x29) = 0;
        f_ResolveActorAreaPlanePosition(arg0);
        return;
    case 1:
        if (M2C_FIELD(arg0, u8 *, 3) == 0) {
            f_UpdateGhostStickerWarpSequence(arg0);
        }
        f_TestAndQueueActorForRender(arg0);
        M2C_FIELD(arg0, s8 *, 0x29) = 0;
        return;
    case 3:
        f_DestroyActor(arg0);
        /* fallthrough */
    case 2:
        return;
    }
}

#define W(p,o) (*(s32 *)((u8 *)(p) + (o)))
#define PART(a, i) (((u8 **)((a) + 0xC0))[i])
static inline void setcam(s32 x, s32 y, s32 z) {
    u8 *q = g_CameraState_u8Array;
    H(q, 0xA) = x;
    H(q, 0x12) = z;
    H(q, 0xE) = y;
}
static inline void drop(u8 *a, u8 *t, s32 y) {
    y -= 0x320;
    H(a, 0x36) = y;
    H(t, 0x36) = y;
}
static inline void launch(u8 *a, u8 *t, s32 x, s32 y, s32 h, s32 z, s16 n) {
    t[0x29] = 0;
    H(a, 0x40) = n;
    H(a, 0x48) = ((0x15C0 - x) << 8) / n;
    H(a, 0x50) = -0x2000;
    H(a, 0x4E) = 0x200;
    { s32 k = -0x2043 - y; H(a, 0x4A) = ((k - h) << 8) / H(a, 0x40); }
    H(a, 0x4C) = ((0xF9F - z) << 8) / H(a, 0x40);
}
s32 func_8011ECB0(u8 *a) {
    u8 *t = g_Tomba;
    u8 *q; s32 px;

    switch (a[6]) {
    case 0:
        if (g_AreaSection != 0) {
            return 1;
        }
        {
            a[6]++;
            px = U(a, 0x36);
            H(a, 0x60) = px;
            drop(a, t, U(a, 0x36));
        }
        H(t, 0x32) = U(a, 0x32) - U(t, 0x84);
        setcam(U(t, 0x2E), U(t, 0x32), U(t, 0x36));
        break;
    case 1:
        if (g_InteriorTransitionGate != 0) {
            return 0;
        }
        H(a, 0x52) = 0;
        a[6]++;
        break;
    case 2:
        H(a, 0x52) += 2;
        if (H(a, 0x52) > 0x20) {
            H(a, 0x52) = 0x20;
        }
        H(a, 0x36) += U(a, 0x52);
        if (H(a, 0x36) >= H(a, 0x60)) {
            a[6]++;
            H(a, 0x36) = U(a, 0x60);
            f_PlaySoundEffect(0x9A, 0, 0);
            t[4] = 4;
            t[5] = 0x21;
            t[6] = 0;
            f_SetTombaAnimationIfChanged(t, 0x14, 4);
            launch(a, t, H(t, 0x2E), H(t, 0x32), H(t, 0x84), H(t, 0x36), 0x20);
        }
        H(t, 0x36) = U(a, 0x36);
        U(PART(a, 1), 0xC) -= H(a, 0x52) * 8;
        U(PART(a, 2), 0xC) -= H(a, 0x52) * 8;
        U(PART(a, 3), 0xC) -= H(a, 0x52) * 8;
        U(PART(a, 4), 0xC) -= H(a, 0x52) * 8;
        q = PART(a, 1);
        if (H(q, 0xC) < -0xFFF) {
            H(q, 0xC) = U(q, 0xC) & 0xFFF;
            f_PlaySoundEffect(0x99, 0, 0);
            return 0;
        }
        break;
    case 3:
        if (H(a, 0x50) > 0) {
            a[6]++;
        }
    case 4:
        W(t, 0x2C) += H(a, 0x48) << 8;
        W(t, 0x30) += H(a, 0x4A) << 8;
        W(t, 0x34) += H(a, 0x4C) << 8;
        W(t, 0x30) += H(a, 0x50) << 8;
        H(a, 0x50) += U(a, 0x4E);
        if (--H(a, 0x40) == -1) {
            a[6]++;
            H(a, 0x40) = 6;
            f_SetTombaAnimationIfChanged(t, 0x16, 5);
        }
        t[0x29] = 0;
        break;
    case 5:
        if (--H(a, 0x40) == -1) {
            g_ScriptedInteractionMode_u8 = 0;
            a[0x29] = 0;
            return 1;
        }
        return 0;
    }
    return 0;
}

s32 func_8011F0CC(u8 *a) {
    u8 *g = g_Tomba;
    s8 *p;
    u8 *q;
    s32 y, y2;
    switch (a[6]) {
    case 0:
        if (a[0x29] != 0 && g[0x29] != 0 && H(g, 0x36) <= H(a, 0x36) && g[0x17B] == 0) {
            p = (s8 *)g_SceneState_u8Array;
            if (p[5] == 0 && ((u8 *)p)[0x31] == 0) {
                a[6] = 1;
                g_ScriptedInteractionMode_u8 = 2;
                H(g, 0x32) = H(a, 0x32) - (UH(a, 0x84) + UH(g, 0x62));
                g[4] = 4;
                g[5] = 0x21;
                g[6] = 0;
                f_SetTombaAnimationIfChanged(g, 2, 6);
            }
        }
        if (H(g, 0x36) < H(a, 0x36)) {
            H(g, 0x36) = H(a, 0x36);
        }
        break;
    case 1:
        H(g, 0x32) = H(a, 0x32) - (UH(a, 0x84) + UH(g, 0x62));
        H(a, 0x52) = 0;
        H(a, 0x40) = 0x3C;
        a[6]++;
        f_PlaySoundEffect(0x99, 0, 0);
        break;
    case 2:
        H(g, 0x56) = f_StepWrappedAngleToward(0x400, H(g, 0x56), 0x80);
        if (--H(a, 0x40) == -1) {
            g_GameplayPhase = 2;
            g_ScriptedInteractionMode_u8 = 2;
            g_SceneState_u8Array[7] = 2;
            g_SceneState_u8Array[0x31] = 1;
            H(g_SceneState_u8Array, 0x32) = 0x208;
            a[6]++;
            f_SetDoubleBufferedClearColor(0, 0, 0);
            break;
        }
        H(a, 0x52) += 2;
        if (H(a, 0x52) > 0x20) {
            H(a, 0x52) = 0x20;
        }
        H(a, 0x36) -= H(a, 0x52);
        H(g, 0x36) = H(a, 0x36);
        H(P_7be1(a, 0xC4), 0xC) += H(a, 0x52) * 8;
        H(P_7be1(a, 0xC8), 0xC) += H(a, 0x52) * 8;
        H(P_7be1(a, 0xCC), 0xC) += H(a, 0x52) * 8;
        H(P_7be1(a, 0xD0), 0xC) += H(a, 0x52) * 8;
        q = P_7be1(a, 0xC4);
        if (H(q, 0xC) >= 0x1000) {
            H(q, 0xC) &= 0xFFF;
            f_PlaySoundEffect(0x99, 0, 0);
        }
        break;
    case 3:
        H(g, 0x36) = H(a, 0x36);
        break;
    }
    return 0;
}

typedef struct { s16 v0, v1, v2, v3, v4; } G5;
#define PART(a, i) (((u8 **)((a) + 0xC0))[i])
extern G5 D_801413C8[];
extern u16 g_GroundYaw_u16;
void func_8011F3CC(u8 *a) {
    s32 i;
    u8 *q;
    s32 st;
    s32 one; s16 n;

    one = 1;
    switch (a[4]) {
    case 0:
        st = a[5];
        switch (st) {
        case 0:
            n = 5;
            a[8] = n;
            if (g_FreeModelPartCount < 5) {
                a[4] = 3;
                break;
            }
            i = 0;
            a[9] = 5;
            H(a, 0x80) = 0xDC;
            H(a, 0x82) = 0x1B8;
            a[0xD] = 0;
            a[0xB] = 0;
            a[0] = one;
            H(a, 0x84) = 0;
            H(a, 0x86) = 0x80;
            for (; i < a[8]; i++) {
                q = (u8 *)f_AllocateActorModelPart();
                PART(a, i) = q;
                H(q, 6) = D_801413C8[i].v0;
                H(PART(a, i), 0) = D_801413C8[i].v1;
                H(PART(a, i), 2) = D_801413C8[i].v2;
                H(PART(a, i), 4) = D_801413C8[i].v3;
                H(PART(a, i), 8) = 0;
                H(PART(a, i), 0xA) = 0;
                H(PART(a, i), 0xC) = 0;
                f_SetActorPartModel(PART(a, i), 0xC, D_801413C8[i].v4);
            }
            f_ResolveActorAreaPlanePosition(a);
            f_ResolveActorTerrainSurfaceOrientation(a);
            H(a, 0x56) = g_GroundYaw_u16;
            a[5]++;
            break;
        case 1:
            if (func_8011ECB0(a) != 0) {
                a[4] = st;
                a[5] = 0;
                a[6] = 0;
            }
            f_TestAndQueueActorForRender(a);
            f_UpdateActorUnscaledModelTransforms(a);
            break;
        }
        break;
    case 1:
        func_8011F0CC(a);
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

typedef struct { s16 x0; s16 id; u8 k; u8 p5; s16 v6; s16 v8; } Entry10;
extern Entry10 D_80141414[];
void D_80040558();
/* Tests one Kujara chest/pickup collected bit and, when uncollected, allocates its table-described persistent
 * reward actor. */
s32 f_TrySpawnKujaraChestRewardFromTable(u8 *a, s32 i)
{
    Entry10 *t = D_80141414;
    Entry10 *e = &t[i];
    u8 *p;

    if (f_TestWorldOrOtherPickupCollectedBit(e->id, 1)) {
        return 0;
    }
    p = f_AllocateActor(a, 2, 2, 8);
    if (p != NULL) {
        *(void **)(p + 0x1C) = D_80040558;
        *(s16 *)(p + 0x2E) = *(s16 *)(a + 0x2E);
        *(s16 *)(p + 0x32) = *(s16 *)(a + 0x32);
        *(s16 *)(p + 0x36) = *(s16 *)(a + 0x36);
        p[0x2A] = a[0x2A];
        p[0x5E] = 1;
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
    }
    return 1;
}

#define G GS04()
#define FLAG ((UH(G, 0x5E6) >> g_GameState.area) & 1)
void f_UpdateBigSackPickupActor(u8 *a);
void func_801397C0(void *arg0);
static inline void inl_8011F700(u8 *a, s32 k) {
    u8 *m = (u8 *)f_SpawnAreaIndexedPersistentPickup(a, k, 0);
    H(m, 0x2E) = H(a, 0x2E);
    H(m, 0x32) = H(a, 0x32);
    H(m, 0x36) = H(a, 0x36);
}
/* Routes Kujara Ranch placement modes into persistent pickups, chest rewards, Big Sack, Kujara's Favorite,
 * summit progress, and other area-specific reward actors.\n\nEvent ownership atlas: starts 0x17 Kujara's
 * Favorite!. */
void f_SpawnKujaraRanchPlacementReward(u8 *a) {
    u8 *n;
    u8 *p;
    if (a[3] == 4) {
        if (f_TrySpawnKujaraRanchAquaticPlant(a) != 0) {
            return;
        }
        if (FLAG) {
            return;
        }
        inl_8011F700(a, 1);
    } else if (a[3] == 5) {
        if (FLAG) {
            return;
        }
        func_801211E4(a);
    } else if (a[3] == 7) {
        if (G[0x5B] == 0) {
            f_StartEvent(0x17);
            n = (u8 *)f_AllocateActor(0, 2, 2, 0x30);
            if (n != 0) {
                W(n, 0x1C) = (s32)f_UpdateKujarasFavoriteRewardActor;
                n[3] = 0;
                W(n, 0x10) = (s32)a;
            }
            H(n, 0x2E) = H(a, 0x2E);
            H(n, 0x32) = H(a, 0x32);
            H(n, 0x36) = H(a, 0x36);
            return;
        }
        if (FLAG) {
            return;
        }
        inl_8011F700(a, 2);
    } else if (a[3] == 8) {
        p = g_SceneState_u8Array;
        W(p, 0x4C)++;
        if (a[4] == 0) {
            return;
        }
        if (W(p, 0x48) != 0) {
            return;
        }
        if (FLAG) {
            return;
        }
        inl_8011F700(a, 3);
    } else if (a[3] == 6) {
        G[0x144] |= 1;
    } else if (a[3] == 1) {
        if (G[0x58] != 0xFF && G[0x271] == 0) {
            n = (u8 *)f_AllocateActorRecordByType(1, 2, 0);
            if (n == 0) {
                return;
            }
            n[2] = 0x26;
            n[3] = 0;
            W(n, 0x1C) = (s32)f_UpdateBigSackPickupActor;
            n[0x2A] = a[0x2A];
            H(n, 0x2E) = H(a, 0x2E);
            H(n, 0x32) = H(a, 0x32) + 0x14;
            H(n, 0x36) = H(a, 0x36);
            return;
        }
        if (FLAG) {
            return;
        }
        inl_8011F700(a, 4);
    } else if (a[3] == 2) {
        n = (u8 *)f_AllocateActor(0, 1, 2, 0x4E);
        if (n != 0) {
            W(n, 0x1C) = (s32)func_801397C0;
        }
    } else if (a[3] == 0) {
        if (f_TrySpawnKujaraChestRewardFromTable(a, 0) != 0) {
            return;
        }
        if (FLAG) {
            return;
        }
        inl_8011F700(a, 5);
    } else if (a[3] == 3) {
        if (f_TrySpawnKujaraChestRewardFromTable(a, 1) != 0) {
            return;
        }
        if (FLAG) {
            return;
        }
        inl_8011F700(a, 6);
    }
}

typedef struct { s16 xl, x, yl, y, zl, z; } P3;
#define HU_e890(p, o) (*(u16 *)((u8 *)(p) + (o)))
void func_8011FA5C(u8 *a) {
    P3 p;
    u16 t;
    switch (a[6]) {
    case 0:
        a[6]++;
        f_SpawnKujaraRanchPlacementReward(a);
        f_PlaySoundEffect(0x87, 0, 0);
        if (a[3] == 6) {
            p.x = HU_e890(a, 0x2E);
            p.y = HU_e890(a, 0x32);
            p.z = HU_e890(a, 0x36);
            f_SpawnTransientEffectAtFixedPosition(0x506, &p, -0x64);
            p.z = HU_e890(a, 0x36) - 0xC8;
            f_SpawnTransientEffectAtFixedPosition(0x506, &p, -0x64);
            p.z = HU_e890(a, 0x36) + 0xC8;
            f_SpawnTransientEffectAtFixedPosition(0x506, &p, -0x64);
        } else {
            f_SpawnTransientEffectAtFixedPosition(0x506, a + 0x2C, -0x50);
        }
    case 1:
        if (a[3] == 6) {
            t = g_FrameCounter_u16;
            if (!(t & 3)) {
                p.x = HU_e890(a, 0x2E);
                p.y = HU_e890(a, 0x32) - 0xC8;
                p.z = HU_e890(a, 0x36) + ((t & 0xC) << 5) - 0xC0;
                f_SpawnTransientEffectAtFixedPosition(0x504, &p, -0x64);
            }
        }
        HU_e890(*(u8 **)(a + 0xC0), 0x3A) -= 0x100;
        if (HU_e890(*(u8 **)(a + 0xC0), 0x3A) <= 0x100) {
            a[4] = 3;
        }
        break;
    }
    f_UpdateActorScaledModelTransforms(a);
}

void func_8011FBD4(u8 *a) {
    P3 p;
    u16 t;
    switch (a[6]) {
    case 0:
        a[6]++;
        f_SpawnKujaraRanchPlacementReward(a);
        f_PlaySoundEffect(0x87, 0, 0);
        if (a[3] == 6) {
            p.x = HU_e890(a, 0x2E);
            p.y = HU_e890(a, 0x32);
            p.z = HU_e890(a, 0x36);
            f_SpawnTransientEffectAtFixedPosition(0x506, &p, -0x64);
            p.z = HU_e890(a, 0x36) - 0xC8;
            f_SpawnTransientEffectAtFixedPosition(0x506, &p, -0x64);
            p.z = HU_e890(a, 0x36) + 0xC8;
            f_SpawnTransientEffectAtFixedPosition(0x506, &p, -0x64);
        } else {
            f_SpawnTransientEffectAtFixedPosition(0x506, a + 0x2C, -0x50);
        }
    case 1:
        if (a[3] == 6) {
            t = g_FrameCounter_u16;
            if (!(t & 3)) {
                p.x = HU_e890(a, 0x2E);
                p.y = HU_e890(a, 0x32) - 0xC8;
                p.z = HU_e890(a, 0x36) + (t & 0xC) * 48 - 0x120;
                f_SpawnTransientEffectAtFixedPosition(0x504, &p, -0x64);
            }
        }
        HU_e890(*(u8 **)(a + 0xC0), 0x3A) -= 0x100;
        if (HU_e890(*(u8 **)(a + 0xC0), 0x3A) <= 0x100) {
            a[4] = 3;
        }
        break;
    }
    f_UpdateActorScaledModelTransforms(a);
}

extern s16 D_801413FC[];
extern s32 g_Area0SpawnedIndexedPickupMask;
extern s16 g_TombaX;
extern s16 g_CameraYaw_s16;
/* Shared lifecycle for the visible ranch placement props that reveal or spawn rewards, including purification
 * retirement and mode-specific fade effects. */
void f_UpdateKujaraRanchPlacementRewardActor(u8 *a) {
    u8 *g;
    u8 *n;
    s32 k;
    s32 t;
    switch (a[4]) {
    case 0:
        g = (u8 *)&g_GameState;
        if ((HU_e890(g, 0x5E6) >> g[0]) & 1) {
            f_SpawnKujaraRanchPlacementReward(a);
            a[4] = 3;
            break;
        }
        if (a[3] == 6) {
            if (g[0x144] & 1) {
                a[4] = 3;
                break;
            }
        } else if (a[3] == 7) {
            k = g[0x5B];
            if (k == 1) {
                n = (u8 *)f_AllocateActor(0, 2, 2, 0x30);
                if (n != 0) {
                    *(void **)(n + 0x1C) = f_UpdateKujarasFavoriteRewardActor;
                    n[3] = k;
                    *(u8 **)(n + 0x10) = a;
                }
                HU_e890(n, 0x2E) = HU_e890(a, 0x2E);
                HU_e890(n, 0x32) = HU_e890(a, 0x32);
                HU_e890(n, 0x36) = HU_e890(a, 0x36);
            }
        } else if (a[3] == 0) {
            if ((s8)g[0xB9] > 0) {
                a[4] = 3;
                break;
            }
        }
        if (f_InitializeSinglePartActorModel(a, 0xC, D_801413FC[a[3]]) == 0) {
            a[0] = 1;
            a[0x29] = 0;
            a[4]++;
            t = D_801413FC[a[3]];
            if (t == 0) {
                H(a, 0x80) = 0x6E;
                H(a, 0x82) = 0xDC;
                H(a, 0x84) = 0x12C;
                H(a, 0x86) = 0x12C;
            } else if (t == 1) {
                H(a, 0x80) = 0x8C;
                H(a, 0x82) = 0x118;
                H(a, 0x84) = 0x1AA;
                H(a, 0x86) = 0x1AA;
            } else if (t == 0x1F) {
                H(a, 0x80) = 0x136;
                H(a, 0x82) = 0x26C;
                H(a, 0x84) = 0x1D4;
                H(a, 0x86) = 0x1D4;
            }
            if (a[3] == 6) {
                f_ResolveActorAreaPlanePosition(a);
                f_ResolveActorTerrainSurfaceOrientation(a);
                H(a, 0x56) = g_GroundYaw_u16;
                a[0xD] |= 4;
                (*(u8 **)(a + 0xC0))[0x3F] = 0xF0;
            } else {
                a[0x2A] = 0;
                f_PlaceActorOnTerrainSurface(a, H(a, 0x86) - H(a, 0x84), 1, 0);
            }
        }
        break;
    case 1:
        if (a[3] == 6 &&
            ((g_TombaZ_u16 >= 0x1A2D && g_TombaZ_u16 < 0x2328 && g_TombaX >= 0x157D && g_CameraYaw_s16 < 0x400) ||
             (g_TombaZ_u16 >= 0x2EE1 && g_TombaZ_u16 < 0x3A98 && g_CameraYaw_s16 >= 0x401))) {
            f_MarkAndQueueActorForRenderByClass(a);
        } else {
            f_TestAndQueueActorForRender(a);
        }
        if (a[1] != 0) {
            if (a[3] == 8) {
                switch (a[5]) {
                case 0:
                case 1:
                    a[5]++;
                    break;
                case 2:
                    a[5]++;
                    if (g_Area0SpawnedIndexedPickupMask == 4) {
                        H(a, 0x84) += 0xC8;
                        H(a, 0x86) += 0xC8;
                        H(*(u8 **)(a + 0xC0), 0x3A) = 0x1800;
                    } else if (g_Area0SpawnedIndexedPickupMask == 3) {
                        H(a, 0x84) += 0x78;
                        H(a, 0x86) += 0x78;
                        H(*(u8 **)(a + 0xC0), 0x3A) = 0x1400;
                    } else {
                        H(*(u8 **)(a + 0xC0), 0x3A) = 0x1000;
                    }
                    break;
                case 3:
                    break;
                }
                f_UpdateActorScaledModelTransforms(a);
            } else {
                f_UpdateActorUnscaledModelTransforms(a);
            }
        }
        break;
    case 2:
        a[0] = 2;
        f_TestAndQueueActorForRender(a);
        if (a[5] == 5) {
            func_8011FBD4(a);
        } else {
            func_8011FA5C(a);
        }
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void func_80120188(u8 *a) {
    if (g_PurifiedAreas & 0x10) {
        M2C_FIELD(a, s16 *, 0x32) += 0x5A;
    }
    func_8003FBC4(a);
    g_SceneState.unk48++;
}

extern u8 D_80141410[];
void func_801201E0(u8 *a)
{
    u8 *g = g_SceneState_u8Array;

    if (*(s32 *)(g + 0x4C) != 0 && f_TestAndQueueActorForRender(a) != 0) {
        f_UpdateActorUnscaledModelTransforms(a);
        if (*(s32 *)(g + 0x48) == D_80141410[a[3]]) {
            a[0] = 1;
        } else {
            a[0] = 5;
        }
    }
}

void func_80120260(u8 *a, s32 b)
{
    u8 *p = f_AllocateActor(0, 2, 2, 0x30);

    if (p != NULL) {
        *(void **)(p + 0x1C) = f_UpdateKujarasFavoriteRewardActor;
        p[3] = b;
        if (b == 2) {
            p[0x28] |= 0x80;
        }
        *(u8 **)(p + 0x10) = a;
    }
    *(s16 *)(p + 0x2E) = *(s16 *)(a + 0x2E);
    *(s16 *)(p + 0x32) = *(s16 *)(a + 0x32);
    *(s16 *)(p + 0x36) = *(s16 *)(a + 0x36);
}

void func_801202F8(u8 *a)
{
    switch (a[4]) {
    case 0:
        if (f_InitializeSinglePartActorModel(a, 0xC, 0xD) != 0) {
            break;
        }
        *(s16 *)(a + 0x80) = 0xA0;
        *(s16 *)(a + 0x86) = 0x140;
        *(s16 *)(a + 0x84) = 0x140;
        *(s16 *)(a + 0x82) = 0x140;
        a[0x2A] = 0x2B;
        a[0] = 1;
        a[0x5F] = 0;
        *(s16 *)(a + 0x54) = 0;
        *(s16 *)(a + 0x56) = 0;
        *(s16 *)(a + 0x58) = 0;
        a[0x29] = 0;
        a[4]++;
        f_PlaceActorOnTerrainSurface(a, *(s16 *)(a + 0x86) - *(s16 *)(a + 0x84), 0, 0);
        f_ApplyActorOrientationToRotation(a, 1);
        break;
    case 1:
        switch (a[5]) {
        case 0:
            if (a[0x5F] != 0) {
                a[5] = 1;
                *(s16 *)(a + 0x40) = 10;
                *(s16 *)(a + 0x4E) = 0;
            }
            break;
        case 1:
            if (a[0x5F] != 0) {
                if (*(s16 *)(a + 0x40) == 0) {
                    *(s16 *)(a + 0x44) = -0x400;
                    a[5]++;
                } else {
                    *(s16 *)(a + 0x40) -= 1;
                }
            } else {
                a[5] = 0;
            }
            break;
        case 2:
            *(s16 *)(a + 0x44) -= 0x80;
            if (*(s16 *)(a + 0x44) < -0x1000) {
                *(s16 *)(a + 0x44) = -0x1000;
            }
            func_80041A1C(a, 1);
            if (f_ResolveActorFacingTerrainContact(a, (s16)-*(s16 *)(a + 0x80), -0xA0) != 0) {
                a[5]++;
            }
            *(s16 *)(a + 0x32) += 0x10;
            func_80041938(a, 0, *(s16 *)(a + 0x86) - *(s16 *)(a + 0x84));
            break;
        }
        a[0x5F] = 0;
        a[0x29] = 0;
        a[1] = 1;
        f_QueueClass4ActorForRender(a);
        f_UpdateActorUnscaledModelTransforms(a);
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(a);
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

#define U_0cc7(p, o) (*(u16 *)((p) + (o)))
#define S(p, o) (*(s16 *)((p) + (o)))
#define E8(o) MEMBER_AT(u8, g_CameraState_u8Array, o)
#define E16(o) MEMBER_AT(u16, g_CameraState_u8Array, o)
/* Repositions the lift, Tomba, and camera while arriving from area section 6, then restores control and
 * switches the active section to 5. */
s32 f_UpdateKujaraLiftArrivalTransition(u8 *a)
{
    u8 *t = g_Tomba;
    u8 *m;

    switch (a[6]) {
    case 0:
        if (g_AreaSection != 6) {
            return 1;
        }
        a[6] = 1;
        S(a, 0x40) = 8;
        m = *(u8 **)(a + 0xC0);
        U_0cc7(m, 2) -= 0x190;
        U_0cc7(t, 0x2E) = U_0cc7(a, 0x2E);
        U_0cc7(t, 0x32) = U_0cc7(a, 0x32) + U_0cc7(*(u8 **)(a + 0xC0), 2) - U_0cc7(t, 0x84);
        U_0cc7(t, 0x36) = U_0cc7(a, 0x36);
        f_SetCameraFocusPosition(t + 0x2C);
        E16(0x6C) = 0x6D6;
        E16(0x6E) = 0x40;
        E8(0x64) = 1;
        E16(0x70) = 0x400;
        func_8006E294(g_CameraState_u8Array, g_CameraState_u8Array + 0x38);
        break;
    case 1:
        if (--S(a, 0x40) == -1) {
            S(a, 0x40) = 0x28;
            a[6]++;
        }
        break;
    case 2:
        m = *(u8 **)(a + 0xC0);
        U_0cc7(m, 2) += 0xA;
        U_0cc7(t, 0x32) += 0xA;
        f_SetCameraFocusPosition(t + 0x2C);
        if (--S(a, 0x40) == 0) {
            a[6]++;
            E8(0x64) = 0;
            E16(0xA) = U_0cc7(t, 0x2E);
            E16(0xE) = U_0cc7(t, 0x32);
            E16(0x12) = U_0cc7(t, 0x36);
        }
        break;
    case 3:
        t[4] = 4;
        t[5] = 0x24;
        t[6] = 4;
        t[7] = 0;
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
    u8 *p = g_Tomba;
    u8 *g;
    u8 *q;
    switch (a[6]) {
    case 0:
        if (p[0x2A] == 0x19 && H(p, 0x36) > H(a, 0x36)) {
            H(p, 0x36) = UH(a, 0x36);
            if (p[0x29] != 0 && p[0x17B] == 0) {
                s8 *h = g_SceneState_s8Array;
                if (h[5] == 0 && ((u8 *)h)[0x31] == 0) {
                    g_ScriptedInteractionMode_u8 = 2;
                    f_SetCameraFocusPosition(p + 0x2C);
                    q = g_CameraState_u8Array;
                    q[0x64] = 1;
                    H(q, 0x6C) = 0x6D6;
                    H(q, 0x6E) = 0x40;
                    H(q, 0x70) = 0x400;
                    H(a, 0x40) = 0xF;
                    f_SetTombaAnimationIfChanged(p, 2, 6);
                    p[4] = 4;
                    p[5] = 0x21;
                    p[6] = 0;
                    H(p, 0x56) = 0x400;
                    f_SetCameraFocusPosition(p + 0x2C);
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
        UH(PP(a, 0xC0), 2) -= 10;
        UH(p, 0x32) -= 10;
        f_SetCameraFocusPosition(p + 0x2C);
        if (--H(a, 0x40) == -1) {
            a[6]++;
        }
        break;
    case 3:
        g_GameplayPhase = 3;
        g = g_SceneState_u8Array;
        g[7] = 2;
        g[0x31] = 1;
        H(g, 0x32) = 0x500;
        a[6]++;
        break;
    case 4:
        UH(PP(a, 0xC0), 2) -= 10;
        UH(p, 0x32) -= 10;
        f_SetCameraFocusPosition(p + 0x2C);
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
void f_UpdateKujaraLiftActor(u8 *a) {
    s32 st;
    s32 s;
    s32 i;
    LiftPart *t;
    s32 two;
    u8 *q;
    st = a[4];
    switch (st) {
    case 0:
        s = a[5];
        switch (s) {
        case 0:
            a[8] = 2;
            two = 2;
            if (g_FreeModelPartCount < two) {
                a[4] = 3;
                break;
            }
            H(a, 0x80) = 0xE0;
            H(a, 0x82) = 0x1C0;
            H(a, 0x84) = 0x226;
            H(a, 0x86) = 0x226;
            H(a, 0xB8) = 0x1000;
            H(a, 0xBA) = 0x1000;
            H(a, 0xBC) = 0x1000;
            a[9] = two;
            a[0] = two;
            a[0xD] = 0;
            a[0xB] = 0;
            a[0x29] = 0;
            H(a, 0x54) = 0;
            H(a, 0x56) = 0;
            H(a, 0x58) = 0;
            a[5]++;
            for (i = st; i < a[8]; i++) {
                q = a + i * 4;
                PP(q, 0xC0) = (u8 *)f_AllocateActorModelPart();
                UH(PP(q, 0xC0), 6) = D_80141428[i].f0;
                UH(PP(q, 0xC0), 0) = D_80141428[i].f2;
                UH(PP(q, 0xC0), 2) = D_80141428[i].f4;
                UH(PP(q, 0xC0), 4) = D_80141428[i].f6;
                H(PP(q, 0xC0), 8) = 0;
                H(PP(q, 0xC0), 0xA) = 0;
                H(PP(q, 0xC0), 0xC) = 0;
                H(PP(q, 0xC0), 0x38) = 0x1000;
                H(PP(q, 0xC0), 0x3A) = 0x1000;
                H(PP(q, 0xC0), 0x3C) = 0x1000;
                f_SetActorPartModel(PP(q, 0xC0), 0xC, D_80141428[i].f8);
            }
            if (D_800BF9BB >= 5) {
                H(PP(a, 0xC4), 0x38) = 0x400;
            }
            break;
        case 1:
            if (f_UpdateKujaraLiftArrivalTransition(a) != 0) {
                a[4] = s;
                a[5] = 0;
                a[6] = 0;
            }
            f_TestAndQueueActorForRender(a);
            f_UpdateActorScaledModelTransforms(a);
            break;
        }
        break;
    case 1:
        switch (a[5]) {
        case 0:
            if (D_800BF9BB >= 5) {
                H(PP(a, 0xC4), 0x38) = 0x400;
                a[5] = 2;
            } else {
                a[5] = st;
            }
            break;
        case 1:
            f_UpdateLetsTakeTheLiftActivationSequence(a);
            break;
        case 2:
            f_UpdateKujaraLiftDepartureSequence(a);
            break;
        }
        a[0x29] = 0;
        a[1] = 1;
        f_QueueClass4ActorForRender(a);
        f_UpdateActorScaledModelTransforms(a);
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

u8 *f_AllocateActorModelPart();
void func_80120F08(u8 *a)
{
    s32 t;

    switch (a[4]) {
    case 0:
        if (f_InitializeSinglePartActorModel(a, 0xC, 0x18) != 0) {
            break;
        }
        if ((*(u8 **)(a + 0xC4) = f_AllocateActorModelPart()) == NULL) {
            a[4] = 3;
            break;
        }
        a[8] = 2;
        a[9] = 2;
        *(s16 *)(*(u8 **)(a + 0xC4) + 6) = -1;
        *(s16 *)(*(u8 **)(a + 0xC4) + 0) = 0;
        *(s16 *)(*(u8 **)(a + 0xC4) + 2) = 0;
        *(s16 *)(*(u8 **)(a + 0xC4) + 4) = 0;
        *(s16 *)(*(u8 **)(a + 0xC4) + 8) = 0;
        *(s16 *)(*(u8 **)(a + 0xC4) + 0xA) = 0xC00;
        *(s16 *)(*(u8 **)(a + 0xC4) + 0xC) = 0;
        *(s16 *)(*(u8 **)(a + 0xC4) + 0x38) = 0x1000;
        *(s16 *)(*(u8 **)(a + 0xC4) + 0x3A) = 0x1000;
        *(s16 *)(*(u8 **)(a + 0xC4) + 0x3C) = 0x1000;
        f_SetActorPartModel(*(u8 **)(a + 0xC4), 0xC, 0x17);
        *(s16 *)(a + 0x80) = 0xA0;
        *(s16 *)(a + 0x82) = 0x140;
        *(s16 *)(a + 0x86) = 0xE0;
        a[0] = 1;
        a[0x29] = 0;
        *(s16 *)(a + 0x84) = 0;
        *(s16 *)(a + 0x54) = -0x60;
        *(s16 *)(a + 0x56) = 0;
        *(s16 *)(a + 0x58) = 0;
        a[4]++;
        break;
    case 1:
        switch (a[5]) {
        case 0:
            if (a[0x29] != 0) {
                a[5] = 1;
            }
            *(s16 *)(a + 0x84) = 0;
            break;
        case 1:
            *(s16 *)(*(u8 **)(a + 0xC0) + 0x3A) -= 0x200;
            if (*(u16 *)(*(u8 **)(a + 0xC0) + 0x3A) < 0x200) {
                a[5]++;
            }
            if (a[0x29] == 1) {
                t = (*(u16 *)(*(u8 **)(a + 0xC0) + 0x3A) * 7) >> 7;
                *(s16 *)(a + 0x84) = (0xE0 - t) / 4;
            }
            break;
        case 2:
            *(s16 *)(*(u8 **)(a + 0xC0) + 0x3A) += 0x200;
            if (*(u16 *)(*(u8 **)(a + 0xC0) + 0x3A) >= 0x1000) {
                *(s16 *)(*(u8 **)(a + 0xC0) + 0x3A) = 0x1000;
                a[5] = 0;
                a[0x29] = 0;
            }
            if (a[0x29] == 1) {
                t = (*(u16 *)(*(u8 **)(a + 0xC0) + 0x3A) * 7) >> 7;
                *(s16 *)(a + 0x84) = (0xE0 - t) / 4;
            }
            break;
        }
        if (D_800E800B == 0x14) {
            a[1] = 1;
            f_QueueClass4ActorForRender(a);
        } else if (f_TestAndQueueActorForRender(a) != 0) {
            f_UpdateActorScaledModelTransforms(a);
        }
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

s32 func_801211E4(u8 *a) {
    u8 *p = f_AllocateActorRecordByType(2, 4, 0);

    if (p == NULL) {
        return 0;
    }
    M2C_FIELD(p, void **, 0x1C) = func_80120F08;
    p[0x2] = 49;
    M2C_FIELD(p, s16 *, 0x2E) = M2C_FIELD(a, u16 *, 0x2E);
    M2C_FIELD(p, s16 *, 0x32) = (M2C_FIELD(a, u16 *, 0x32) + -100);
    M2C_FIELD(p, s16 *, 0x36) = M2C_FIELD(a, u16 *, 0x36);
    p[0x2A] = a[0x2A];
    return 1;
}

extern s16 D_80141448[][3];
#define W(p,o) (*(s32 *)((u8 *)(p) + (o)))
void func_8012126C(u8 *a) {
    s32 s = a[4];
    s32 i;
    u8 *o;
    switch (s) {
    case 0:
        a[4] = 1;
        W(a,0x3C) = g_FileTableEntry10_s32;
        f_StartActorTimedFrameSequence(a, D_80144360, 7);
        a[0xB] = 0x11;
        H(a,0x7A) = 0x1C00;
        H(a,0x7C) = 0x1C00;
        H(a,0x7E) = 0x1C00;
        a[8] = 0xE0;
        H(a,0x80) = 0x100;
        H(a,0x82) = 0x200;
        H(a,0x84) = 0x40;
        a[0xD] = 1;
        H(a,0x5C) = 0;
        H(a,0x5A) = 0;
        a[0x47] = 0;
        a[0] = 1;
        H(a,0x86) = 0x80;
        for (i = 0; i < 2; i++) {
            o = f_AllocateActor(a, 0, 3, 0x10);
            if (o != 0) {
                o[3] = 6;
                *(void (**)())(o + 0x1C) = func_8011A9E4;
                H(o,0x2E) = H(a,0x2E) + D_80141448[i][0];
                H(o,0x32) = H(a,0x32) + D_80141448[i][1];
                H(o,0x36) = H(a,0x36) + D_80141448[i][2];
            }
        }
        if (g_KujaraSummitProgress & 8) {
            a[5] = 2;
        }
        break;
    case 1:
        f_TestAndQueueActorForRender(a);
        switch (a[5]) {
        case 0:
            {
            u8 *e = g_Tomba;
            if ((W(e,4) & 0xFFFF00) == 0xB1800 && f_TestActorCylinderOverlap(e, a) != 0) {
                a[5]++;
            }
            }
            break;
        case 1:
            if (f_GrantPotOfLifePickup(a) != 0) {
                u8 *g = (u8 *)&g_GameState;
                g[0x144] |= 8;
                a[5]++;
            }
            break;
        case 2:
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

void func_801214B4(u8 *a)
{
    switch (a[4]) {
    case 0:
        if (g_PurifiedAreas & 0x10) {
            a[4] = 3;
            break;
        }
        if (f_InitializeSinglePartActorModel(a, 0xC, 0x1E) == 0) {
            H(a, 0x80) = 0x20;
            H(a, 0x82) = 0x40;
            H(a, 0x84) = 0x2A8;
            H(a, 0x86) = 0x514;
            a[0] = 1;
            a[0x29] = 0;
            a[4]++;
            H(a, 0x66) = UH(a, 0x32);
        }
        break;
    case 1:
        if (f_TestAndQueueActorForRenderWithYOffset(a, (s16)(g_TombaY_u16 - UH(a, 0x32))) == 0) {
            break;
        }
        switch (a[5]) {
        case 0:
            if (a[0x29] != 0) {
                a[5] = 1;
                H(a, 0x40) = 0x12;
            }
            break;
        case 1:
            if (--H(a, 0x40) == 0) {
                H(a, 0x40) = 5;
                a[5]++;
                UH(a, 0x32) += 0x14;
            }
            break;
        case 2:
            UH(a, 0x32) += 0x14;
            if (--H(a, 0x40) == 0) {
                H(a, 0x40) = 0x14;
                a[5]++;
                f_PlaySoundEffect(0x88, 0, 0);
                func_8013C968(0, H(a, 0x2E), (s16)(UH(a, 0x32) - UH(a, 0x84)), H(a, 0x36));
                func_8013C968(3, H(a, 0x2E), (s16)(UH(a, 0x32) - UH(a, 0x84) - 0x190), H(a, 0x36));
                func_8013C968(1, H(a, 0x2E), (s16)(UH(a, 0x32) - UH(a, 0x84)), (s16)(UH(a, 0x36) + 0x64));
                func_8013C968(1, H(a, 0x2E), (s16)(UH(a, 0x32) - UH(a, 0x84) - 0x190), (s16)(UH(a, 0x36) + 0x64));
                func_8013C968(2, H(a, 0x2E), (s16)(UH(a, 0x32) - UH(a, 0x84)), (s16)(UH(a, 0x36) - 0xC8));
                func_8013C968(2, H(a, 0x2E), (s16)(UH(a, 0x32) - UH(a, 0x84) - 0x190), (s16)(UH(a, 0x36) - 0xC8));
            }
            break;
        case 3:
            if (--H(a, 0x40) == 0) {
                a[5] = 0;
                H(a, 0x32) = UH(a, 0x66);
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
void func_801217F8(u8 *a) {
    s16 v[6];
    u8 *p = *(u8 **)(a + 0x10);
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
            H(e, 0x6E) = 0x120;
            H(e, 0x70) = 0x200;
            H(e, 0x6C) = -g_CameraDistance;
        }
        f_SpawnTransientEffectAtFixedPosition((UH(g, 0x5E6) & 0x10) ? 0 : 0x504, a + 0x2C, -0x32);
        H(a, 0x44) = 0x1C00;
        H(a, 0x40) = 0x14;
        a[5]++;
        H(p, 0x32) = H(a, 0x32);
        break;
    case 1:
        W(p, 0x2C) += H(p, 0x48) * H(a, 0x44);
        W(p, 0x34) += H(p, 0x4C) * H(a, 0x44);
        f_UpdateActorScaledOffsetModelTransforms(p);
        if (--H(a, 0x40) == -1) {
            p[4] = 3;
            a[5]++;
        }
        break;
    case 2:
        v[1] = 0xFC0;
        v[3] = -0x2788;
        *(volatile s16 *)&v[5] = 0x2D50;
        f_SpawnTransientEffectAtFixedPosition((g_PurifiedAreas & 0x10) ? 0 : 0x504, v, -0x32);
        p = (u8 *)&g_GameState;
        if ((s8)p[0xB9] > 0) {
            if (!(p[0xB9] & 8)) {
                f_BeginScriptedInteractionAudio(1, 1);
                p[0xB9] |= 8;
                goto end;
            }
        } else if (!(p[0x144] & 4)) {
            func_80119588(a);
            p[0x144] |= 4;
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

void func_80121A58(void *arg0) {
    u8 temp_v1;

    temp_v1 = M2C_FIELD(arg0, u8 *, 4);
    switch (temp_v1) {                              /* irregular */
    case 0:
        M2C_FIELD(arg0, s16 *, 0x80) = 0x76;
        M2C_FIELD(arg0, s16 *, 0x82) = 0xEC;
        M2C_FIELD(arg0, s16 *, 0x84) = 0xC8;
        M2C_FIELD(arg0, u8 *, 4) = 1U;
        M2C_FIELD(arg0, s8 *, 0) = 1;
        M2C_FIELD(arg0, s16 *, 0x86) = 0x190;
        M2C_FIELD(arg0, s8 *, 0x29) = 0;
        M2C_FIELD(arg0, s8 *, 0x2B) = 0;
        return;
    case 1:
        f_TestAndQueueActorForRender(arg0);
        return;
    case 2:
        f_TestAndQueueActorForRender(arg0);
        func_801217F8(arg0);
        return;
    case 3:
        f_DestroyActor(arg0);
        return;
    }
}

extern s8 g_CameraYaw[];
extern s8 g_TombaZ_s8Array[];
void func_80121B1C(void *arg0) {
    u8 temp_v1;

    temp_v1 = M2C_FIELD(arg0, u8 *, 4);
    switch (temp_v1) {                              /* irregular */
    case 0:
        if (f_InitializeSinglePartActorModel(arg0, 0xC, 7) == 0) {
            M2C_FIELD(arg0, s8 *, 0xB) = 0xF;
            M2C_FIELD(arg0, s16 *, 0x80) = 0x96;
            M2C_FIELD(arg0, s16 *, 0x82) = 0x12C;
            M2C_FIELD(arg0, s16 *, 0x86) = 0x78;
            M2C_FIELD(arg0, s16 *, 0x84) = 0x78;
            M2C_FIELD(arg0, s8 *, 0) = 1;
            M2C_FIELD(arg0, s8 *, 0x29) = 0;
            M2C_FIELD(arg0, s8 *, 0x2A) = 0;
            M2C_FIELD(arg0, u8 *, 4) = (u8) (M2C_FIELD(arg0, u8 *, 4) + 1);
            f_PlaceActorOnTerrainSurface(arg0, M2C_FIELD(arg0, s16 *, 0x86) - M2C_FIELD(arg0, s16 *, 0x84), 0, 0);
            M2C_FIELD(arg0, u16 *, 0x32) = (u16) (M2C_FIELD(arg0, u16 *, 0x32) + 0x28);
            return;
        }
    case 2:
        return;
    case 1:
        if ((*((s16 *)g_TombaZ_s8Array) >= 0x300D) && (*((s16 *)g_CameraYaw) < 0x400)) {
            f_MarkAndQueueActorForRenderByClass(arg0);
        } else {
            f_TestAndQueueActorForRender(arg0);
        }
        if (M2C_FIELD(arg0, u8 *, 1) != 0) {
            f_UpdateActorUnscaledModelTransforms(arg0);
            return;
        }
        break;
    case 3:
        f_DestroyActor(arg0);
        break;
    }
}

void func_80121C70(void) {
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
#define UH_1ff1(o) (*(u16 *)(a + (o)))
/* Begins the giant-ice break effect, records KujaraAreaProgress bit 0x80, shrinks the model, and retires it
 * when the scale reaches its threshold. */
void f_UpdateGiantIceMeltingSequence(u8 *a) {
    FixPos v;
    s32 i;
    s32 n;
    u8 *g;

    switch (a[6]) {
    case 0:
        a[0] = 2;
        f_PlaySoundEffect(0x95, 0xF, 0);
        f_SpawnBigIcePigActor(a, 0);
        g = (u8 *)&g_GameState;
        g[0x197] |= 0x80;
        a[6]++;
        break;
    case 1:
        if ((g_FrameCounter_u16 & 3) == 0) {
            n = (rand() & 1) + 2;
            for (i = 0; i < n; i++) {
                v.w = *(Pos3 *)(a + 0x2C);
                v.h[1] += func_80070698(0x40);
                v.h[3] += func_80070698(0x40);
                v.h[5] += func_80070698(0x40);
                f_SpawnTransientEffectAtFixedPosition(0x503, &v, -0x32);
            }
        }
        UH_1ff1(0xB8) -= 0x80;
        if (UH_1ff1(0xB8) <= 0x200) {
            a[4] = 3;
        }
        UH_1ff1(0xBA) = UH_1ff1(0xBC) = UH_1ff1(0xB8);
        break;
    }
}

extern s8 g_CameraYaw[];
extern s8 g_TombaZone_s8Array[];
/* Lifecycle for the giant ice obstruction: contact starts Melt the Giant Ice (event 0x15), while its
 * destruction state runs the melting sequence.\n\nEvent ownership atlas: starts 0x15 Melt the Giant Ice!. */
void f_UpdateGiantIceActor(void *arg0) {
    u8 temp_v1;

    temp_v1 = M2C_FIELD(arg0, u8 *, 4);
    switch (temp_v1) {                              /* irregular */
    case 0:
        if (f_InitializeSinglePartActorModel(arg0, 0xC, 0x1D) == 0) {
            *M2C_FIELD(arg0, s16 **, 0xC0) = -0xE8;
            M2C_FIELD(arg0, s16 *, 0x80) = 0xFA;
            M2C_FIELD(arg0, s16 *, 0x82) = 0x1F4;
            M2C_FIELD(arg0, s16 *, 0x84) = 0x4E2;
            M2C_FIELD(arg0, u8 *, 0x2B) = 0U;
            M2C_FIELD(arg0, s8 *, 0x29) = 0;
            M2C_FIELD(arg0, s8 *, 0) = 1;
            M2C_FIELD(arg0, s16 *, 0x86) = 0x578;
            M2C_FIELD(arg0, u8 *, 4) = (u8) (M2C_FIELD(arg0, u8 *, 4) + 1);
            return;
        }
        return;
    case 1:
        if (M2C_FIELD(arg0, u8 *, 0x2B) != 0) {
            M2C_FIELD(arg0, u8 *, 0x2B) = 0U;
            f_StartEvent(0x15);
        }
        if (((u32) (*((u8 *)g_TombaZone_s8Array) - 0x10) < 6U) && (*((s16 *)g_CameraYaw) < 0x400)) {
            f_MarkAndQueueActorForRenderByClass(arg0);
        } else {
            f_TestAndQueueActorForRender(arg0);
        }
        if (M2C_FIELD(arg0, u8 *, 1) != 0) {
            f_UpdateActorScaledOffsetModelTransforms(arg0);
            return;
        }
        break;
    case 2:
        f_TestAndQueueActorForRender(arg0);
        f_UpdateActorScaledOffsetModelTransforms(arg0);
        f_UpdateGiantIceMeltingSequence(arg0);
        return;
    case 3:
        f_DestroyActor(arg0);
        break;
    }
}

#define B(p, o) (*(u8 *)((u8 *)(p) + (o)))
extern u16 g_GroundPitch_u16;
void func_8012C8AC(u8 *a, s32 k);
s32 func_801322A8(void *arg0, s16 arg1, s32 arg2);
void func_80121FB8(u8 *a)
{
    u8 x;
    switch (a[4]) {
    case 0:
        if (f_InitializeSinglePartActorModel(a, 0xC, 0x25) == 0) {
            H(a, 0x84) = 0x78;
            H(a, 0x82) = 0xF0;
            H(a, 0x80) = 0x78;
            H(a, 0x86) = 0xF0;
            a[0] = 1;
            a[4]++;
            f_PlaceActorOnTerrainSurface(a, 0xF0 - H(a, 0x84), 0, 0);
            H(a, 0x54) = 0;
            H(a, 0x58) = 0;
            a[0x29] = 0;
            a[0x5F] = 0;
            a[0x5E] = 0;
            a[0xBF] = 0;
        }
        break;
    case 1:
        switch (a[5]) {
        case 0:
            if (f_TestAndQueueActorForRender(a) != 0 && (a[0x5E] & 8)) {
                H(a, 0x40) = 0x14;
                a[5]++;
            }
            break;
        case 1:
            f_QueueClass4ActorForRender(a);
            a[1] = 1;
            switch (a[6]) {
            case 0:
                if (a[0x5E] & 8) {
                    if (--H(a, 0x40) == 0) {
                        f_SetCameraFocusPosition(a + 0x2C);
                        {
                            u8 *p = (u8 *)&g_SceneState;
                            p[0x39] = 1;
                            p[1] = 1;
                        }
                        f_SetCameraMode(8);
                        H(a, 0x44) = 0xA00;
                        a[6]++;
                    }
                } else {
                    a[5]--;
                }
                break;
            case 1:
                H(a, 0x58) += H(a, 0x44) >> 5;
                func_80041A1C(a, 0);
                func_80041AC0(a);
                func_8012C8AC(a, 1);
                x = a[0x29];
                if (x == 0) {
                    H(a, 0x32) += 0x10;
                    if ((a[0x29] = func_801322A8(a, 0, (s16)(UH(a, 0x86) - UH(a, 0x84)))) != 0) {
                        a[0x29] = 0x81;
                        f_ApplyTerrainProfileOrientationToActor(a);
                        H(a, 0x62) = g_GroundPitch_u16;
                    }
                }
                if (a[0x29] == 0) {
                    H(a, 0x4A) = 0x400;
                    a[0xBF] = 2;
                    a[6]++;
                    H(a, 0x42) = H(a, 0x44);
                }
                f_SetCameraFocusPosition(a + 0x2C);
                {
                s16 *c = (s16 *)g_Camera;
                c[3] += 10;
                if (c[3] >= -0x1964) {
                    c[3] = -0x1964;
                }
                }
                break;
            case 2:
                H(a, 0x58) += H(a, 0x42) >> 5;
                H(a, 0x44) -= 0x80;
                if (H(a, 0x44) < 0) {
                    H(a, 0x44) = 0;
                }
                func_80041A1C(a, 1);
                func_80041AC0(a);
                H(a, 0x4A) += 0x360;
                if (H(a, 0x4A) > 0x3800) {
                    H(a, 0x4A) = 0x3800;
                }
                W(a, 0x30) += H(a, 0x4A) << 8;
                if (H(a, 0x32) >= -0x16A7) {
                    a[0] = 2;
                    a[4] = 2;
                    a[5] = 3;
                    H(a, 0x44) = 0;
                }
                f_SetCameraFocusPosition(a + 0x2C);
                {
                s16 *c = (s16 *)g_Camera;
                if (c[3] < H(a, 0x32)) {
                    c[3] += H(a, 0x4A) >> 10;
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
    case 2:
        {
        s16 *c = (s16 *)g_Camera;
        if (c[3] < H(a, 0x32)) {
            c[3] += H(a, 0x4A) >> 9;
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
            H(a, 0x58) += H(a, 0x42) >> 5;
            H(a, 0x4A) += 0x360;
            if (H(a, 0x4A) > 0x3800) {
                H(a, 0x4A) = 0x3800;
            }
            W(a, 0x30) += H(a, 0x4A) << 8;
            if (H(a, 0x32) >= -0x16A7) {
                H(a, 0x40) = 0x3C;
                a[5]++;
            }
            if (f_TestAndQueueActorForRender(a) != 0) {
                f_UpdateActorUnscaledModelTransforms(a);
            }
            break;
        case 2:
            if (--H(a, 0x40) == 0) {
                a[5]++;
            }
            break;
        case 3:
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
#define UH(p,o) (*(u16 *)((u8 *)(p) + (o)))
#define W(p,o) (*(s32 *)((u8 *)(p) + (o)))
#define P_721a(p,o) (*(u8 **)((u8 *)(p) + (o)))
/* Runs the Holy Tree transformation effects and model growth, sets summit progress bit 0x20, updates event
 * 0x6F, and restores normal control after presentation.\n\nEvent ownership atlas: completes 0x6F Holy Tree. */
s32 f_UpdateHolyTreeGrowthSequence(u8 *a) {
    V251 v;
    switch (a[7]) {
    case 0:
        if (a[0xBF] == 0) break;
        a[7] = 1;
        H(a,0x40) = 0x1E;
        v.a = H(a,0x2E);
        v.b = UH(a,0x32) - 0xC8;
        v.c = H(a,0x36);
        f_SpawnTransientEffectAtFixedPosition(0x50D, &v, -0x32);
        f_SetActorPartModel(P_721a(a,0xC0), 0xC, 0x30);
        f_SetActorPartModel(P_721a(a,0xC4), 0xC, 0x31);
        H(P_721a(a,0xC0),0x3A) = 0x80;
        {
        u8 *g = (u8 *)&g_GameState;
        g[0x144] |= 0x20;
        }
        H(a,0x42) = 0;
        a[0xBF] = 0;
        break;
    case 1:
        if (--H(a,0x40) == -1) {
            H(a,0x40) = 0x40;
            a[7]++;
            f_SpawnTransientEffectAtFixedPosition(0x50E, a + 0x2C, -0x32);
        }
        goto snd;
    case 2:
        if (--H(a,0x40) == -1) {
            f_UpdateEvent(0x6F);
            a[7]++;
        } else {
            H(P_721a(a,0xC0),0x3A) += 0x100;
        }
    snd:
        if ((UH(a,0x42) & 0xF) == 0) {
            f_PlaySoundEffect(0x38, 0, 0);
        }
        H(a,0x42)++;
        break;
    case 3:
        if (f_IsEventPresentationComplete() != 0) {
            g_ScriptedInteractionMode_u8 = 0;
            H(a,0x80) = 0x30;
            H(a,0x82) = 0x30;
            a[0x29] = 0;
            a[2] = 1;
            H(a,0x84) = 0xFC0;
            H(a,0x86) = 0xFC0;
            return 1;
        }
        break;
    }
    H(P_721a(a,0xC4),2) = -(UH(P_721a(a,0xC0),0x3A) * 0x1FC) >> 12;
    return 0;
}

extern u8 D_80141464[];
extern u8 g_EventHolyTree;
/* func_80122F08, inlined */
static inline s32 inl_80122F08(u8 *p)
{
    s32 s = p[7];

    switch (s) {
    case 0:
        if (!f_TestActorCylinderOverlapWithRadius(g_Tomba, p, *(s16 *)(p + 0x80) * 2 + 8)) {
            return 0;
        }
        if (f_TryPrepareTombaForInteraction()) {
            p[7]++;
            f_BeginScriptedInteractionAudio(1, 1);
            return 0;
        }
        break;
    case 1:
        p[7] = 2;
        f_InitializeActorScript(p, 0, D_80141464);
        p[0x70] = s;
        break;
    case 2:
        f_RunActorScriptInterpreter(p);
        if (p[0x70] != 0xFF) {
            return 0;
        }
        f_EndScriptedInteractionAudio();
        return 1;
    }
    return 0;
}
/* Handles the Holy Tree contact dialogue before event activation and dispatches the post-event growth
 * sequence. */
void f_UpdateHolyTreeInteractionSequence(u8 *a) {
    switch (a[6]) {
    case 0:
        if (g_EventHolyTree == 0) {
            a[6] = 1;
        } else {
            a[6] = 2;
        }
        break;
    case 1:
        if (inl_80122F08(a)) {
            a[7] = 0;
            a[6]++;
        }
        break;
    case 2:
        if (f_UpdateHolyTreeGrowthSequence(a)) {
            a[6] = 0;
            a[7] = 0;
            a[5]++;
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
void func_8012296C(u8 *a) {
    u8 *m = g_Tomba;
    s32 i;
    u8 *g;

    switch (a[4]) {
    case 0:
        if (a[3] == 0x62 && g_AreaSection != 7) {
            a[4] = 3;
            break;
        }
        if (a[3] == 0x63 && g_AreaSection == 7) {
            a[4] = 3;
            break;
        }
        a[8] = 2;
        if (g_FreeModelPartCount < 2) {
            a[4] = 3;
            break;
        }
        a[0] = 1;
        H(a, 0xB8) = 0x1000;
        H(a, 0xBA) = 0x1000;
        H(a, 0xBC) = 0x1000;
        a[0xD] = 0;
        a[0xB] = 0;
        a[0x29] = 0;
        H(a, 0x54) = 0;
        H(a, 0x56) = 0;
        H(a, 0x58) = 0;
        a[4]++;
        a[9] = a[8];
        for (i = 0; i < a[8]; i++) {
            u8 *q = f_AllocateActorModelPart();
            SL(a, i) = q;
            H(q, 6) = D_80141454[i].a;
            H(SL(a, i), 0) = D_80141454[i].b;
            H(SL(a, i), 2) = D_80141454[i].c;
            H(SL(a, i), 4) = D_80141454[i].d;
            H(SL(a, i), 8) = 0;
            H(SL(a, i), 0xA) = 0;
            H(SL(a, i), 0xC) = 0;
            H(SL(a, i), 0x38) = 0x1000;
            H(SL(a, i), 0x3A) = 0x1000;
            H(SL(a, i), 0x3C) = 0x1000;
        }
        g = g_GameState_u8Array_2;
        if (!(g[0x144] & 0x20)) {
            f_SetActorPartModel(P_7be1(a, 0xC0), 0xC, 0x2E);
            W(P_7be1(a, 0xC4), 0x40) = 0;
            H(a, 0x80) = 0x50;
            H(a, 0x82) = 0x50;
            H(a, 0x84) = 0xC8;
            H(a, 0x86) = 0xC8;
        } else {
            f_SetActorPartModel(P_7be1(a, 0xC0), 0xC, 0x30);
            f_SetActorPartModel(P_7be1(a, 0xC4), 0xC, 0x31);
            H(P_7be1(a, 0xC0), 0x3A) = 0x7FFF;
            H(a, 0x80) = 0x30;
            H(a, 0x82) = 0x30;
            H(a, 0x84) = 0xFC0;
            H(a, 0x86) = 0xFC0;
            a[5] = 1;
            a[2] = 1;
            f_UpdateActorScaledModelTransforms(a);
            if (a[3] == 0x62) {
                P_7be1(m, 0x158) = a;
                {
                    u8 *q = P_7be1(a, 0xC0);
                    s32 f = m[0x147];
                    m[5] = 4;
                    m[6] = 0;
                    m[7] = 0;
                    m[0x15C] = 0;
                    m[0x164] = 1;
                    P_7be1(m, 0x10) = q;
                    m[0x14A] = f | 2;
                }
                H(m, 0x152) = U(a, 0x80) + U(m, 0x80) - 0xC;
                H(m, 0x156) = U(m, 0x32) - U(P_7be1(a, 0xC0), 0x30);
                a[0x29] = 1;
                a[5] = 4;
            } else if (a[3] == 0x63 && g[1] == 8) {
                P_7be1(m, 0x158) = a;
                {
                    u8 *q = P_7be1(a, 0xC0);
                    s32 f = m[0x147];
                    m[5] = 4;
                    m[6] = 0;
                    m[7] = 0;
                    m[0x15C] = 0;
                    m[0x164] = 1;
                    P_7be1(m, 0x10) = q;
                    m[0x14A] = f | 2;
                }
                H(m, 0x152) = U(a, 0x80) + U(m, 0x80) - 0xC;
                H(m, 0x156) = U(m, 0x32) - U(P_7be1(a, 0xC0), 0x30);
                a[0x29] = 1;
                a[5] = 5;
                a[6] = 0;
            }
        }
        a[0xBF] = 0;
        a[0x5F] = 0;
        break;
    case 1:
        f_TestAndQueueActorForRenderWithYOffset(a, (s16)(D_1F8000E2 - U(a, 0x32)));
        switch (a[5]) {
        case 0:
            f_UpdateHolyTreeInteractionSequence(a);
            goto skip;
        case 1:
            if (a[3] == 0x63 && a[0x29] != 0) {
                a[5]++;
            }
            break;
        case 2: {
            u8 *w;
            g_ScriptedButtonsHeld = 0x10;
            w = g_SceneState_u8Array;
            if (w[0x31] == 0 && H(m, 0x32) < -0x2BC0) {
                w[7] = 2;
                w[0x31] = 3;
                H(w, 0x32) = 0x407;
                f_SetDoubleBufferedClearColor(0, 0, 0);
            }
            goto skip;
        }
        case 4:
            g_ScriptedButtonsHeld = 0x10;
            if (H(m, 0x32) < -0x25E4) {
                g_ScriptedInteractionMode_u8 = 0;
                a[5] = 3;
            }
            break;
        case 5:
            switch (a[6]) {
            case 0:
                g_ScriptedButtonsHeld = 0x40;
                if (m[5] != 4) {
                    H(a, 0x40) = 5;
                    a[6]++;
                }
                break;
            case 1:
                {
                    s16 t = H(a, 0x40);
                    g_ScriptedButtonsHeld = 0x20;
                    t--;
                    H(a, 0x40) = t;
                    if (t != 0) {
                        break;
                    }
                }
                {
                    g_ScriptedInteractionMode_u8 = 0;
                    a[5] = 1;
                    a[6] = 0;
                }
                break;
            }
            break;
        default:
            goto skip;
        }
        H(P_7be1(a, 0xC4), 2) = -(U(P_7be1(a, 0xC0), 0x3A) * 0x1FC) >> 12;
    skip:
        if (a[1] != 0) {
            f_UpdateActorScaledModelTransforms(a);
        }
        a[0x5F] = 0;
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

s32 func_80122F08(u8 *p)
{
    s32 s = p[7];

    switch (s) {
    case 0:
        if (!f_TestActorCylinderOverlapWithRadius(g_Tomba, p, *(s16 *)(p + 0x80) * 2 + 8)) {
            return 0;
        }
        if (f_TryPrepareTombaForInteraction()) {
            p[7]++;
            f_BeginScriptedInteractionAudio(1, 1);
            return 0;
        }
        break;
    case 1:
        p[7] = 2;
        f_InitializeActorScript(p, 0, D_80141464);
        p[0x70] = s;
        break;
    case 2:
        f_RunActorScriptInterpreter(p);
        if (p[0x70] != 0xFF) {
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
s32 func_80123008(DoorActor *a, s16 *d) {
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

void func_801231E0(u8 *a, s32 b) {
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
    if (func_80123008(a, b) != 0) {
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

extern u8 D_800E806E;
extern u16 D_1F8000D6;
void func_8012333C(u8 *a) {
    u8 *t;

    switch (a[5]) {
    case 0:
        g_ScriptedInteractionMode_u8 = 2;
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

void func_80123584(u8 *a) {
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
extern u16 g_CameraState_u16Array[];
void func_8012379C(u8 *a, u16 *b) {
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
            g_ScriptedInteractionMode_u8 = 0;
            f_RestorePreviousCameraMode();
        }
        a[1] = 0;
        break;
    }
}

extern ClutCycle D_80141584[];
extern s8 D_801442D0[];
void func_80123B90(s32 arg0) {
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
void func_80123CB0(u8 *a)
{
    switch (a[4]) {
    case 0:
        switch (a[5]) {
        case 0:
            func_80123B90(0);
            a[0xBF] = 0xD0;
            *(s16 *)(a + 0x7E) = 0x1A;
            *(s16 *)(a + 0x7C) = 0x400;
            *(s16 *)(a + 0x7A) = 4;
            *(s16 *)(a + 0x78) = 0x29;
            a[5]++;
        case 1:
            func_801231E0(a, D_80141590);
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
            func_80123B90(1);
            f_UpdateActorScaledModelTransforms(a);
        }
        switch (a[0x5E]) {
        case 0:
            func_8012333C(a);
            a[0x29] = 0;
            break;
        case 1:
            func_80123584(a);
            a[0x29] = 0;
            break;
        case 2:
            func_8012379C(a, D_801415B0);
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

extern u8 D_80141724[];
extern u8 D_8001B4DC[];
extern u8 D_8014179C[];
extern u8 D_8014182C[];
void func_80123EC8(u8 *a)
{
    u8 *g;
    u8 *st;

    switch (a[4]) {
    case 0:
        g = g_FileTable;
        if (f_InitializeMultiPartActorModel(a, 0xF, *(s32 *)(g + 0x3C), D_80141724) != 0) {
            break;
        }
        *(s32 *)(a + 0x3C) = *(s32 *)(g + 0xA0);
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
        f_SetActorPartModel(*(u8 **)(a + 0xEC), 0xF, 0xF);
        f_SetActorPartModel(*(u8 **)(a + 0xF0), 0xF, 0x10);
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
            if (st[0x1DE] == 2 && st[0x1D8] == 0) {
                f_InitializeActorScript(a, D_8001B4DC, D_8014179C);
                st[0x1DE] = 3;
                a[6] += 2;
            } else {
                f_InitializeActorScript(a, D_8001B4DC, D_8014182C);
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
s32 func_80124148(void) {
    g_InteriorTransition = 7;
    return 1;
}

#define WW(p, o) (*(s32 *)((u8 *)(p) + (o)))
extern u8 D_80143DC0[];
extern u8 D_80144F14[];
void func_8012415C(u8 *a) {
    u8 *p = a + 0x60;
    u8 *t = g_FileTable;
    u16 v, w;
    u8 k;
    s32 r;
    s32 one;
    if (f_InitializeMultiPartActorModel(a, 0x10, WW(t, 0x90), D_80143DC0) != 0) {
        return;
    }
    WW(a, 0x3C) = WW(t, 0x94);
    if (f_ResolveActorAreaPlanePosition(a) == 0) {
        a[4] = 3;
        return;
    }
    f_ApplyTerrainProfileOrientationToActor(a);
    v = g_GroundYaw_u16;
    w = g_GroundPitch_u16;
    one = 1;
    H(a, 0x54) = 0;
    H(a, 0x56) = v;
    H(a, 0x58) = w;
    H(a, 0x60) = v;
    p[4] = 0;
    H(p, 2) = 0;
    a[0] = one;
    a[0x5F] = 0;
    __asm__ volatile("");
    a[0x1B] &= 0xBF;
    __asm__ volatile("");
    k = a[3];
    if (k == 0x80) {
        if (a[0x46] != 0) {
            UH(p, 2) &= ~1;
        } else {
            UH(p, 2) |= 1;
        }
        p[0x10] = 0x46;
        a[0] |= 8;
        f_SetActorRenderTint(a, 0x20, 0x30, 0xFF);
        r = 0x501;
    } else {
        if ((u8)(k + 0x7F) < 2) {
            if (k == 0x81) {
                a[0] = 3;
            } else {
                a[0] = one;
            }
            if (a[0x46] != 0) {
                UH(p, 2) |= 1;
            } else {
                UH(p, 2) &= ~1;
            }
            r = 0x10002;
        } else {
            func_80127E68(a);
            r = 1;
        }
        p[0x10] = 0;
    }
    WW(a, 4) = r;
    __asm__ volatile("");
    p[6] = a[3];
    a[0x46] = 0;
    f_StartActorSkeletalAnimation(a, D_80144F14, 0);
    H(a, 0xBC) = 0x1000;
    H(a, 0xBA) = 0x1000;
    H(a, 0xB8) = 0x1000;
    H(a, 0x80) = 0x38;
    H(a, 0x82) = 0x70;
    H(a, 0x84) = 0x8C;
    H(a, 0x4E) = 0;
    H(a, 0x50) = 0;
    H(a, 0x86) = 0xF0;
    H(p, 0x1C) = 0;
    H(p, 0x1E) = 0;
    WW(p, 0xC) = WW(PP(a, 0xFC), 0x40);
    if (g_PurifiedAreas & 0x10) {
        WW(PP(a, 0xFC), 0x40) = 0;
    }
}

#define SB(p, o) (*(s8 *)((u8 *)(p) + (o)))
extern u8 g_UsingItem;
void func_80124394(u8 *a) {
    u8 *p = a + 0x60;
    switch (a[4]) {
    case 0:
        func_8012415C(a);
        break;
    case 1:
        if (SB(p, 0x10) > 0) {
            if (--SB(p, 0x10) == 0) {
                a[0] &= 0xF7;
                a[0xD] &= 0xFD;
            } else if (SB(p, 0x10) < 0x1E) {
                if (p[0x10] & 1) {
                    f_SetActorRenderTint(a, 0x80, 0x80, 0xFF);
                } else {
                    f_SetActorRenderTint(a, 0x20, 0x30, 0x80);
                }
            }
            a[0x2B] = 0;
        } else if (a[0x2B] != 0) {
            a[0x2B]--;
            if (g_FrameCounter_u16 & 1) {
                UH(a, 0x56) += 0x80;
            } else {
                UH(a, 0x56) -= 0x80;
            }
            if (f_TestKujaraRanchActorVisibleForApproxLocation(a) != 0) {
                f_UpdateActorScaledOffsetModelTransforms(a);
            }
            break;
        }
        if (g_ScriptedInteractionMode_u8 != 0 || g_UsingItem != 0) {
            if (func_80127E3C(a) != 0) {
                if (f_TestKujaraRanchActorVisibleForApproxLocation(a) != 0) {
                    f_UpdateActorScaledOffsetModelTransforms(a);
                }
            }
        } else {
            if (func_80127E3C(a) != 0) {
                if (a[3] == 0x80) {
                    func_80127670(a);
                } else {
                    func_801277D4(a);
                }
                if (f_TestKujaraRanchActorVisibleForApproxLocation(a) != 0) {
                    if (p[7] == 2) {
                        f_PlaySoundEffect(0x8D, 0, 0);
                    }
                    f_AdvanceActorSkeletalAnimation(a);
                    f_UpdateActorScaledOffsetModelTransforms(a);
                    if (a[0x29] != 0) {
                        a[0xB] = (a[0xB] & 0xC0) | 0x80;
                    } else {
                        a[0xB] &= 0x3F;
                    }
                }
            }
            a[0x29] = 0;
            a[0x5F] = 0;
            p[7] = 0;
        }
        if (func_80127E14(a) != 0) {
            WW(a, 4) = 0x202;
        }
        func_8012807C(a);
        break;
    case 2:
        func_80124660(a);
        f_AdvanceActorSkeletalAnimation(a);
        func_8012807C(a);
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

typedef struct { u8 b0 : 6; u8 b6 : 1; u8 b7 : 1; } Bits1B;
typedef struct { u8 b0 : 1; u8 b1 : 1; u8 b2 : 6; } BitsD;
s32 func_80124F04(u8 *a);
s32 func_80125B94(u8 *a);
s32 func_80127E14(u8 *a);
void func_80127E44(u8 *a);
s32 func_80139CBC(u8 *a);
void func_80127FE8(u8 *a);
void func_80124660(u8 *a)
{
    u16 *m = (u16 *)(a + 0x60);

    switch (a[5]) {
    case 5:
        if ((WW(a, 4) & 0xFFFF00) == 0x500) {
            f_SetActorRenderTint(a, 0xFF, 0x30, 0x30);
        }
    case 0:
    case 4:
    case 6:
        switch (a[6]) {
        case 0:
            if ((u32)(((((a[0x2B] << 4) - 0x800) & 0xFFF) - m[0] + 0x400) & 0xFFF) >= 0x801) {
                m[1] &= 0xFFFE;
            } else {
                m[1] |= 1;
            }
            f_PlaySoundEffect(0x8B, 0, 0);
            a[7] = 0;
            a[6]++;
        case 1:
            if ((s16)func_80124F04(a) != 0) {
                a[7] = 0;
                a[6]++;
            }
            break;
        case 2:
            if ((s16)func_80125B94(a) != 0) {
                a[0] = 1;
                do { a[0x1B] &= 0xBF; } while (0);
                a[0x2B] = 0;
                WW(a, 4) = 1;
                a[0xD] &= 0xFD;
            }
            break;
        }
        if (func_80127E14(a) != 0) {
            WW(a, 4) = 0x202;
        }
        break;
    case 1:
        if (a[6] == 0) {
            f_AddEvilPigRobePower(8);
            func_80127E44(a);
            f_PlaySoundEffect(0x8B, 4, 0);
            H(a, 0x84) = 0x32;
            H(a, 0x86) = 0x5A;
            do { a[0x1B] &= 0xBF; } while (0);
            a[6] = 1;
        }
        break;
    case 11:
        if (f_SpawnIceCandyPickup(a, WW(a, 0xC0), 1) != 0) {
            a[4] = 3;
            return;
        }
        a[5] = 2;
        goto c2;
    case 10:
        if ((s16)func_80139CBC(a) != 0) {
            a[4] = 3;
            return;
        }
        a[5] = 2;
    case 2:
    case 7:
    case 8:
    c2:
        switch (a[6]) {
        case 0:
            func_80127E44(a);
            f_PlaySoundEffect(0x8B, 0, 0);
            if (f_TestWrappedAngleSide(a[0x2B] << 4, (s16)m[0], 0) != 0) {
                m[1] &= 0xFFFE;
            } else {
                m[1] |= 1;
            }
            H(a, 0x4E) = -0x2000;
            H(a, 0x50) = -0x28;
            a[0x29] = 0;
            a[6] = 1;
            break;
        case 1:
            func_80127FE8(a);
            UH(a, 0x32) += UH(a, 0x50);
            UH(a, 0x58) += 0xCC;
            if (a[0x29] != 0 || f_ClassifyActorDirectionalTerrainAlongFacing(a, 0x32, 0x64) != 0) {
                f_SpawnActorImpactEffectPair(a + 0x2C);
                a[4] = 3;
                return;
            }
            H(a, 0x50) += 4;
            if (H(a, 0x50) > 0x3C) {
                H(a, 0x50) = 0x3C;
            }
            break;
        default:
            a[4] = 3;
            return;
        }
        break;
    }
    if (f_TestKujaraRanchActorVisibleForApproxLocation(a) != 0) {
        f_UpdateActorScaledOffsetModelTransforms(a);
        if (a[0x29] != 0) {
            a[0xB] = (a[0xB] & 0xC0) | 0x80;
        } else {
            a[0xB] &= 0x3F;
        }
    }
    a[0x29] = 0;
}

#define HU_e890(p, o) (*(u16 *)((u8 *)(p) + (o)))
extern u16 g_GroundFlags_u16;
s32 func_80124A08(u8 *a) {
    u8 *q;
    s16 res;
    s32 r;

    res = 0;
    q = a + 0x60;
    if (f_ResolveActorAreaPlanePosition(a) == 0) {
        return 0;
    }
    if ((r = f_ResolveActorRadialTerrainContact(a, 0x50, -0x1E, H(a, 0x56))) == 1) {
        res = 2;
        if (HU_e890(q, 2) & r) {
            a[0x5F] = 2;
        } else {
            a[0x5F] = 3;
        }
    }
    if (a[0x29] != 0) {
        f_ApplyAreaPlaneDirectionToActor(a);
        HU_e890(q, 0) = g_GroundYaw_u16;
    } else {
        r = f_ProbeActorTerrainAlongFacing(a, 0, 0x50);
        if (r & 1) {
            {
                u16 t1 = g_GroundFlags_u16;
                u16 t2 = g_GroundHeight;
                HU_e890(q, 8) = t1;
                HU_e890(q, 0xA) = t2;
            }
            a[0x29] = 1;
            f_ApplyTerrainProfileOrientationToActor(a);
            res |= 1;
            HU_e890(q, 0) = g_GroundYaw_u16;
            if (HU_e890(q, 2) & 1) {
                H(a, 0x58) = (0x1000 - g_GroundPitch_u16) & 0xFFF;
            } else {
                H(a, 0x58) = g_GroundPitch_u16;
            }
        } else if (r != 0) {
            {
                u16 t1 = g_GroundFlags_u16;
                u16 t2 = g_GroundHeight;
                HU_e890(q, 8) = t1;
                HU_e890(q, 0xA) = t2;
            }
        } else {
            f_ApplyAreaPlaneDirectionToActor(a);
            HU_e890(q, 0) = g_GroundYaw_u16;
        }
        if (*(s16 *)&g_GroundFlags_u16 & 0x8000) {
            *(s32 *)(a + 4) = 0x202;
        }
    }
    if (HU_e890(q, 2) & 1) {
        H(a, 0x56) = (g_GroundYaw_u16 - 0x800) & 0xFFF;
    } else {
        H(a, 0x56) = g_GroundYaw_u16;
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
static inline s16 inl_bandA(u8 *a) {
    s16 d = f_ApproximateVectorLength2D(*(s16 *)(a + 0x2E) - g_TombaX, *(s16 *)(a + 0x36) - g_TombaZ);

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
static inline s16 inl_bandB(u8 *a) {
    s16 d = f_ApproximateVectorLength2D(*(s16 *)(a + 0x2E) - g_TombaX, *(s16 *)(a + 0x36) - g_TombaZ);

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
s32 func_80124BD0(u8 *a) {
    u8 r = 0;
    s32 k = (rand() >> 8) & 0xF;
    u8 *g = g_Tomba;

    if (*(s16 *)(g + 0x17E) & 0x8200) {
        return 0;
    }
    if (*(s32 *)(*(u8 **)(a + 0xFC) + 0x40) == 0) {
        if (!(g_PurifiedAreas & 0x10)) {
            r = D_80141894[k];
            goto end;
        }
        goto bandA;
    }
    if (g_PurifiedAreas & 0x10) {
    bandA:
        switch (inl_bandA(a)) {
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
        switch (inl_bandB(a)) {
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

static inline s16 inl_4e18(u8 *a) {
    u8 *q = a + 0x60;
    s8 r;
    s16 res;

    r = (u32)((*(u16 *)(a + 0x60) - f_CalculateYawFromPositionToPoint(a + 0x2C, (s16)g_TombaX_u16, (s16)g_TombaZ_u16) + 0x400) & 0xFFF) > 0x800;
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
s32 func_80124E18(u8 *a) {
    s16 t;
    func_80124A08(a);
    if (g_Tomba_appearanceFlags & 0x8200) {
        t = 0;
    } else {
        t = inl_4e18(a);
    }
    if (t != 0) {
        a[6]++;
    } else {
        a[6] += 2;
    }
    a[7] = 0;
    return t;
}

s32 func_80124F04(u8 *a)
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
            H(a, 0x80) = 0x50;
            H(a, 0x82) = 0xA0;
            H(a, 0x84) = 0x8C;
            H(a, 0x86) = 0xF0;
            p[0xE] = 0;
            p[0xF] = 0;
            p[1] &= 0xFFF7;
        }
        ang = (UH(a, 0x56) - UH(a, 0x60)) & 0xFFF;
        if (p[1] & 1) {
            if ((u32)(ang - 0x401) < 0x7FF) {
                H(a, 0x4E) = 0x33D0;
            } else {
                p[1] ^= 1;
                H(a, 0x4E) = -0x33D0;
            }
        } else {
            if ((u32)(ang - 0x401) < 0x7FF) {
                p[1] ^= 1;
                H(a, 0x4E) = -0x33D0;
            } else {
                H(a, 0x4E) = 0x33D0;
            }
        }
        H(a, 0x50) = -0x2C;
        H(a, 0x40) = 0x16;
        H(a, 0x58) = 0;
        if (a[0] == 3) {
            f_SpawnLinkedActorSpriteRingEffect(a, W(a, 0xC4), -0x64, 0);
            a[0x1B] |= 0x40;
        }
        func_80124A08(a);
        a[7]++;
    case 1:
        { if (UH(a, 0x62) & 1) { 
        W(a, 0x2C) -= H(a, 0x48) * H(a, 0x4E); 
        W(a, 0x34) -= H(a, 0x4C) * H(a, 0x4E); 
    } else { 
        W(a, 0x2C) += H(a, 0x48) * H(a, 0x4E); 
        W(a, 0x34) += H(a, 0x4C) * H(a, 0x4E); 
    } }
        { H(a, 0x32) += H(a, 0x50); 
    if (H(a, 0x50) < 0x3C) { 
        H(a, 0x50) += 4; 
    } }
        if (H(a, 0x4E) < 0) {
            H(a, 0x4E) += 0x300;
            if (H(a, 0x4E) >= -0x1144) {
                H(a, 0x4E) = -0x1145;
            }
        } else {
            H(a, 0x4E) -= 0x300;
            if (H(a, 0x4E) < 0x1145) {
                H(a, 0x4E) = 0x1145;
            }
        }
        if (H(a, 0x40) > 0) {
            H(a, 0x40)--;
        }
        n = 0x400;
        H(a, 0x58) = -(rsin(n - H(a, 0x40) * 46) << 13) >> 12;
        func_80124A08(a);
        if (H(a, 0x50) >= 0) {
            a[7]++;
            H(a, 0x58) = (-(rsin(n - H(a, 0x40) * 46) << 13) + n) >> 12;
            k = 4;
            do {
                p = (s16 *)(a + 0x60);
            } while (0);
            if (a[0x46] != k) {
            a[0x46] = k;
            f_StartActorSkeletalAnimationBlend(a, D_80144F14, 4, 0xB);
            H(a, 0x80) = 0x50;
            H(a, 0x82) = 0xA0;
            H(a, 0x84) = 0x8C;
            H(a, 0x86) = 0xF0;
            p[0xE] = 0;
            p[0xF] = 0;
            p[1] &= 0xFFF7;
        }
        }
        break;
    case 2:
        { if (p[1] & 1) { 
        W(a, 0x2C) -= H(a, 0x48) * H(a, 0x4E); 
        W(a, 0x34) -= H(a, 0x4C) * H(a, 0x4E); 
    } else { 
        W(a, 0x2C) += H(a, 0x48) * H(a, 0x4E); 
        W(a, 0x34) += H(a, 0x4C) * H(a, 0x4E); 
    } }
        { H(a, 0x32) += H(a, 0x50); 
    if (H(a, 0x50) < 0x3C) { 
        H(a, 0x50) += 4; 
    } }
        if (H(a, 0x40) > 0) {
            H(a, 0x40)--;
        }
        H(a, 0x58) = (-(rsin(0x400 - H(a, 0x40) * 46) << 13) + 0x400) >> 12;
        func_80124A08(a);
        if (a[0x29] != 0) {
            H(a, 0x50) = 0;
            H(a, 0x42) = 7;
            a[7]++;
            H(a, 0x50) = -0xE;
            if (a[4] == 2 && (a[0] & 2)) {
                a[0] = 7;
            }
            { { s16 *pv = v; 
    v[1] = UH(a, 0x2E); 
    v[3] = UH(a, 0x32) + 0x50; 
    v[5] = UH(a, 0x36); 
    if (g_PurifiedAreas & 0x10) { f_SpawnTransientEffectAtFixedPosition(0, pv, -0x32); } else { f_SpawnTransientEffectAtFixedPosition(0x502, pv, -0x32); } } }
        }
        break;
    case 3:
        { H(a, 0x32) += H(a, 0x50); 
    if (H(a, 0x50) < 0x3C) { 
        H(a, 0x50) += 4; 
    } }
        if (H(a, 0x4E) < -0xA0) {
            H(a, 0x4E) += 0x2580;
            if (H(a, 0x4E) >= -9) {
                H(a, 0x4E) = -0xA0;
            }
        } else if (H(a, 0x4E) > 0xA0) {
            H(a, 0x4E) -= 0x2580;
            if (H(a, 0x4E) < 10) {
                H(a, 0x4E) = 0xA0;
            }
        }
        { if (UH(a, 0x62) & 1) { 
        W(a, 0x2C) -= H(a, 0x48) * H(a, 0x4E); 
        W(a, 0x34) -= H(a, 0x4C) * H(a, 0x4E); 
    } else { 
        W(a, 0x2C) += H(a, 0x48) * H(a, 0x4E); 
        W(a, 0x34) += H(a, 0x4C) * H(a, 0x4E); 
    } }
        func_80124A08(a);
        if (--H(a, 0x42) == -1 || a[0x29] != 0) {
            if (a[0x29] != 0) {
                { { s16 *pv = v; 
    v[1] = UH(a, 0x2E); 
    v[3] = UH(a, 0x32) + 0x50; 
    v[5] = UH(a, 0x36); 
    if (g_PurifiedAreas & 0x10) { f_SpawnTransientEffectAtFixedPosition(0, pv, -0x32); } else { f_SpawnTransientEffectAtFixedPosition(0x502, pv, -0x32); } } }
            }
            r = 1;
        }
        break;
    }
    return r;
}

s32 func_80125600(u8 *a)
{
    s16 v[6];
    s32 r = 0;
    s16 *p;
    s32 k;

    switch (a[7]) {
    case 0:
        func_80124A08(a);
        k = 2;
        p = (s16 *)(a + 0x60);
        if (a[0x46] != k) {
            a[0x46] = k;
            f_StartActorSkeletalAnimationBlend(a, D_80144F14, 2, 8);
            H(a, 0x80) = 0x50;
            H(a, 0x82) = 0xA0;
            H(a, 0x84) = 0x8C;
            H(a, 0x86) = 0xF0;
            p[0xE] = 0;
            p[0xF] = 0;
            p[1] &= 0xFFF7;
        }
        H(a, 0x4E) = -0x33D0;
        H(a, 0x50) = -0x2C;
        H(a, 0x58) = 0;
        H(a, 0x40) = 0x16;
        a[7]++;
    case 1:
        { if (UH(a, 0x62) & 1) { 
        W(a, 0x2C) -= H(a, 0x48) * H(a, 0x4E); 
        W(a, 0x34) -= H(a, 0x4C) * H(a, 0x4E); 
    } else { 
        W(a, 0x2C) += H(a, 0x48) * H(a, 0x4E); 
        W(a, 0x34) += H(a, 0x4C) * H(a, 0x4E); 
    } }
        { H(a, 0x32) += H(a, 0x50); 
    if (H(a, 0x50) < 0x3C) { 
        H(a, 0x50) += 4; 
    } }
        if (H(a, 0x4E) < 0) {
            H(a, 0x4E) += 0x300;
            if (H(a, 0x4E) >= -0x1144) {
                H(a, 0x4E) = -0x1145;
            }
        }
        if (H(a, 0x40) > 0) {
            H(a, 0x40)--;
        }
        rsin(0x400 - H(a, 0x40) * 46);
        H(a, 0x58) = 0;
        func_80124A08(a);
        if (H(a, 0x50) >= 0) {
            a[7]++;
            rsin(0x400 - H(a, 0x40) * 46);
            H(a, 0x58) = 0;
        }
        break;
    case 2:
        { if (UH(a, 0x62) & 1) { 
        W(a, 0x2C) -= H(a, 0x48) * H(a, 0x4E); 
        W(a, 0x34) -= H(a, 0x4C) * H(a, 0x4E); 
    } else { 
        W(a, 0x2C) += H(a, 0x48) * H(a, 0x4E); 
        W(a, 0x34) += H(a, 0x4C) * H(a, 0x4E); 
    } }
        { H(a, 0x32) += H(a, 0x50); 
    if (H(a, 0x50) < 0x3C) { 
        H(a, 0x50) += 4; 
    } }
        if (H(a, 0x40) > 0) {
            H(a, 0x40)--;
        }
        rsin(0x400 - H(a, 0x40) * 46);
        H(a, 0x58) = 0;
        func_80124A08(a);
        if (a[0x29] == 0) {
            break;
        }
        H(a, 0x42) = 0xE;
        H(a, 0x50) = 0;
        a[7]++;
        H(a, 0x50) = -0x1C;
        if (a[4] == 2 && (a[0] & 2)) {
            a[0] = 7;
        }
        { { s16 *pv = v; 
    v[1] = UH(a, 0x2E); 
    v[3] = UH(a, 0x32) + 0x50; 
    v[5] = UH(a, 0x36); 
    if (g_PurifiedAreas & 0x10) { f_SpawnTransientEffectAtFixedPosition(0, pv, -0x32); } else { f_SpawnTransientEffectAtFixedPosition(0x502, pv, -0x32); } } }
    case 3:
        { H(a, 0x32) += H(a, 0x50); 
    if (H(a, 0x50) < 0x3C) { 
        H(a, 0x50) += 4; 
    } }
        if (H(a, 0x4E) < -0xA0) {
            H(a, 0x4E) += 0x2580;
            if (H(a, 0x4E) >= -9) {
                H(a, 0x4E) = -0xA0;
            }
        }
        { if (UH(a, 0x62) & 1) { 
        W(a, 0x2C) -= H(a, 0x48) * H(a, 0x4E); 
        W(a, 0x34) -= H(a, 0x4C) * H(a, 0x4E); 
    } else { 
        W(a, 0x2C) += H(a, 0x48) * H(a, 0x4E); 
        W(a, 0x34) += H(a, 0x4C) * H(a, 0x4E); 
    } }
        func_80124A08(a);
        if (--H(a, 0x42) == -1 || a[0x29] != 0) {
            if (a[0x29] != 0) {
                { { s16 *pv = v; 
    v[1] = UH(a, 0x2E); 
    v[3] = UH(a, 0x32) + 0x50; 
    v[5] = UH(a, 0x36); 
    if (g_PurifiedAreas & 0x10) { f_SpawnTransientEffectAtFixedPosition(0, pv, -0x32); } else { f_SpawnTransientEffectAtFixedPosition(0x502, pv, -0x32); } } }
            }
            r = 1;
            H(a, 0x4E) = 0;
        }
        break;
    }
    return r;
}

/* func_80127EF0, inlined */
static inline void inl_80127EF0(u8 *a, s32 anim, s32 blend)
{
    u8 *m = a + 0x60;

    if (a[0x46] == anim) {
        return;
    }
    a[0x46] = anim;
    if ((blend & 0xFF) == 0) {
        f_StartActorSkeletalAnimation(a, D_80144F14, anim);
    } else {
        f_StartActorSkeletalAnimationBlend(a, D_80144F14, anim, (u8)blend);
    }
    if (anim == 0x13) {
        *(s16 *)(a + 0x80) = 0x5A;
        *(s16 *)(a + 0x82) = 0xB4;
        *(s16 *)(a + 0x84) = 0x8C;
        *(s16 *)(a + 0x86) = 0xC8;
        *(s16 *)(m + 0x1C) = 0;
    } else {
        *(s16 *)(a + 0x80) = 0x50;
        *(s16 *)(a + 0x82) = 0xA0;
        *(s16 *)(a + 0x84) = 0x8C;
        *(s16 *)(a + 0x86) = 0xF0;
        *(s16 *)(m + 0x1C) = 0;
    }
    *(s16 *)(m + 0x1E) = 0;
    if (anim == 9) {
        *(u16 *)(m + 2) |= 8;
    } else {
        *(u16 *)(m + 2) &= 0xFFF7;
    }
}
s32 func_80125B94(u8 *a) {
    s32 r = 0;
    switch (a[7]) {
    case 0:
        inl_80127EF0(a, 4, 3);
        *(s16 *)(a + 0x42) = 0x5A;
        *(s16 *)(a + 0x58) = 0;
        a[7] = 1;
    case 1:
        if ((*(s16 *)(a + 0x42))-- > 0) {
            break;
        }
        if (a[4] != 2) {
            r = 1;
            break;
        }
        if (rand() & 0x8000) {
            inl_80127EF0(a, 0x11, 8);
        } else {
            inl_80127EF0(a, 0x14, 8);
        }
        *(s16 *)(a + 0x42) = 0x5A;
        a[7] = 2;
    case 2:
        if ((*(s16 *)(a + 0x42))-- > 0) {
            break;
        }
        r = 1;
        break;
    }
    *(u16 *)(a + 0x32) += 0x28;
    func_80124A08(a);
    return r;
}

s16 func_80125D5C(u8 *a, s16 anim, u32 k)
{
    s16 r = 0;
    u32 k_p = k;

    if (a[7] == 0) {
        u32 bl = k_p >> 8;
        inl_80127EF0(a, anim, bl);
        a[7] = k_p;
        *(s16 *)(a + 0x4E) = 0;
    }
    if (a[7] < 2) {
        r = 1;
        a[7] = 0;
        a[6]++;
    } else {
        a[7]--;
    }
    *(s16 *)(a + 0x32) += 0x28;
    func_80124A08(a);
    return r;
}

extern u8 D_801418D4[];
static inline s32 side6718(u8 *a)
{
    u8 *m;
    if (a[0x5F] != 0) {
        m = a + 0x60;
        if (a[0x5F] == 3) {
            if (UH(m, 2) & 1) {
                goto one;
            }
            goto zero;
        }
        if (UH(m, 2) & 1) {
            goto zero;
        }
one:
        return 1;
    }
zero:
    return 0;
}
s32 func_80125ECC(u8 *a)
{
    s16 v[6];
    s32 r = 0;
    u8 *m = a + 0x60;

    switch (a[7]) {
    case 0:
        a[7] = 1;
    case 1:
        H(a, 0x40) = D_801418D4[rand() & 0xF];
        if (g_PurifiedAreas & 0x10) {
            inl_80127EF0(a, 0x13, 8);
        } else {
            inl_80127EF0(a, 0x1F, 8);
        }
        H(a, 0x4C) = 0;
        H(a, 0x4A) = 0;
        H(a, 0x48) = 0;
        a[7]++;
    case 2:
        if (H(a, 0x40)-- > 0) {
            if (side6718(a)) {
                r = 3;
                break;
            }
            if (g_PurifiedAreas & 0x10) {
                H(a, 0x4E) = UH(WW(a, 0x38), 4);
                if (H(a, 0x4E) & 1) {
                    m[7] = 1;
                }
            } else {
                H(a, 0x4E) = 0x800;
            }
            if (UH(a, 0x62) & 1) {
                WW(a, 0x2C) -= H(a, 0x48) * H(a, 0x4E);
                WW(a, 0x34) -= H(a, 0x4C) * H(a, 0x4E);
            } else {
                WW(a, 0x2C) += H(a, 0x48) * H(a, 0x4E);
                WW(a, 0x34) += H(a, 0x4C) * H(a, 0x4E);
            }
        } else {
            if (inl_bandA(a) > 0) {
                r = 4;
            } else {
                r = 1;
            }
        }
        break;
    }
    UH(a, 0x32) += 0x28;
    if (func_80124A08(a) & 2) {
        if (side6718(a)) {
            r = 3;
        }
    }
    if (r != 0) {
        s16 *q = v;
        v[1] = UH(a, 0x2E);
        v[3] = UH(a, 0x32) + 0x50;
        v[5] = UH(a, 0x36);
        if (g_PurifiedAreas & 0x10) {
            f_SpawnTransientEffectAtFixedPosition(0, q, -0x32);
        } else {
            f_SpawnTransientEffectAtFixedPosition(0x502, q, -0x32);
        }
    }
    return r;
}

extern u8 D_801418F4[];
s32 func_801262F4(u8 *a) {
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
    func_80124A08(a);
    return r;
}

s32 func_801264FC(u8 *a, s32 b, s32 c) {
    s16 v[6];
    s32 r = 0;
    u8 *p = a + 0x60;
    switch (a[7]) {
    case 0:
        inl_80127EF0(a, 8, 3);
        H(a, 0x4E) = 0;
        a[7]++;
    case 1:
        if (UH(PP(a, 0x38), 4) == 0) {
            break;
        }
        UH(p, 2) ^= 1;
        UH(a, 0x56) += 0x800;
        inl_80127EF0(a, 0xD, 0);
        a[7]++;
        v[1] = UH(a, 0x2E);
        v[3] = UH(a, 0x32) + 0x50;
        v[5] = UH(a, 0x36);
        { s16 *q = v;
        if (g_PurifiedAreas & 0x10) {
            f_SpawnTransientEffectAtFixedPosition(0, q, -0x32);
        } else {
            f_SpawnTransientEffectAtFixedPosition(0x502, q, -0x32);
        } }
    default:
        if (a[7] >= 0x14) {
            if (b >= 0) {
                a[5] = b;
            }
            if (c >= 0) {
                a[6] = c;
            }
            a[7] = 0;
            r = 1;
        } else {
            a[7]++;
        }
        break;
    }
    UH(a, 0x32) += 0x28;
    func_80124A08(a);
    return r;
}

s16 func_80126718(u8 *a, s32 lim, s32 spd) {
    s16 v[6];
    s16 r = 0;
    s32 d;
    d = f_ApproximateVectorLength2D(H(a, 0x2E) - g_TombaX, H(a, 0x36) - g_TombaZ);
    switch (a[7]) {
    case 0:
        H(a, 0x4E) = 0;
        if (d < lim) {
            r = 1;
            break;
        }
        inl_80127EF0(a, 7, 0);
        H(a, 0x42) = 0x3C;
        a[7]++;
    case 1:
        if (d < lim || --H(a, 0x42) <= 0) {
            r = 1;
        }
        if ((UH(a, 0x42) & 7) == 0) {
            s16 *q = v;
            v[1] = UH(a, 0x2E);
            v[3] = UH(a, 0x32) + 0x50;
            v[5] = UH(a, 0x36);
            if (g_PurifiedAreas & 0x10) {
                f_SpawnTransientEffectAtFixedPosition(0, q, -0x32);
            } else {
                f_SpawnTransientEffectAtFixedPosition(0x502, q, -0x32);
            }
        }
        UH(a, 0x4E) += (spd - H(a, 0x4E)) >> 2;
        break;
    }
    if (side6718(a)) {
        r = -1;
    }
    UH(a, 0x32) += 0x28;
    func_80124A08(a);
    if (UH(a, 0x62) & 1) {
        WW(a, 0x2C) -= H(a, 0x48) * H(a, 0x4E);
        WW(a, 0x34) -= H(a, 0x4C) * H(a, 0x4E);
    } else {
        WW(a, 0x2C) += H(a, 0x48) * H(a, 0x4E);
        WW(a, 0x34) += H(a, 0x4C) * H(a, 0x4E);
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

s16 func_80126A20(u8 *a)
{
    s16 v[6];
    s16 r = 0;
    u8 *m = a + 0x60;

    UH(a, 0x32) += UH(a, 0x50);
    switch (a[7]) {
    case 0:
        inl_80127EF0(a, 0x15, 5);
        H(a, 0x50) = 0x14;
        H(a, 0x4E) = 0;
        H(a, 0x42) = 0x23;
        a[7]++;
    case 1:
        UH(a, 0x4E) += (0x500 - H(a, 0x4E)) >> 6;
        func_80124A08(a);
        if (UH(WW(a, 0x38), 4) != 0) {
            UH(m, 2) ^= 1;
            H(a, 0x4E) = 0;
            UH(a, 0x56) += 0x800;
            H(a, 0x58) = -H(a, 0x58);
            inl_80127EF0(a, 0x16, 0);
            H(a, 0x42) = 0xE;
            a[7]++;
        }
        break;
    case 2:
        func_80124A08(a);
        if (H(a, 0x42)-- <= 0) {
            inl_80127EF0(a, 0x17, 3);
            a[7]++;
            H(a, 0x50) = -0x1F;
            H(a, 0x4E) = -0x1B6C;
            a[7]++;
        }
        break;
    case 3:
        UH(a, 0x50) += 4;
        if (H(a, 0x4E) < 0) {
            H(a, 0x4E) += 0x100;
            if (H(a, 0x4E) >= -0x9FF) {
                H(a, 0x4E) = -0xA00;
            }
        }
        if (side6718(a)) {
            r = -1;
        }
        func_80124A08(a);
        if (H(a, 0x50) >= 0) {
            a[7]++;
        }
        break;
    case 4:
        H(a, 0x50) += 4;
        if (H(a, 0x50) < 0x3C) {
            H(a, 0x50) += 4;
        }
        if (side6718(a)) {
            r = -1;
        }
        func_80124A08(a);
        if (a[0x29] == 0) {
            break;
        }
        H(a, 0x4E) = -0x1400;
        H(a, 0x50) = 0x14;
        H(a, 0x42) = 0x1E;
        inl_80127EF0(a, 0x18, 4);
        {
            s16 *q = v;
            v[1] = UH(a, 0x2E);
            v[3] = UH(a, 0x32) + 0x50;
            v[5] = UH(a, 0x36);
            if (g_PurifiedAreas & 0x10) {
                f_SpawnTransientEffectAtFixedPosition(0, q, -0x32);
            } else {
                f_SpawnTransientEffectAtFixedPosition(0x502, q, -0x32);
            }
        }
        a[7]++;
    case 5:
        func_80124A08(a);
        UH(a, 0x4E) += (-0x800 - H(a, 0x4E)) >> 7;
        if ((UH(a, 0x42) & 3) == 0) {
            s16 *q = v;
            v[1] = UH(a, 0x2E);
            v[3] = UH(a, 0x32) + 0x50;
            v[5] = UH(a, 0x36);
            if (g_PurifiedAreas & 0x10) {
                f_SpawnTransientEffectAtFixedPosition(0, q, -0x32);
            } else {
                f_SpawnTransientEffectAtFixedPosition(0x502, q, -0x32);
            }
        }
        if (H(a, 0x42)-- > 0) {
            break;
        }
        H(a, 0x42) = 0xA;
        H(a, 0x50) = 0x14;
        inl_80127EF0(a, 0x19, 5);
        a[7]++;
    case 6:
        H(a, 0x4E) = -H(a, 0x4E) >> 5;
        func_80124A08(a);
        if (H(a, 0x42)-- <= 0) {
            r = 1;
        }
        break;
    }
    if (UH(a, 0x62) & 1) {
        WW(a, 0x2C) -= H(a, 0x48) * H(a, 0x4E);
        WW(a, 0x34) -= H(a, 0x4C) * H(a, 0x4E);
    } else {
        WW(a, 0x2C) += H(a, 0x48) * H(a, 0x4E);
        WW(a, 0x34) += H(a, 0x4C) * H(a, 0x4E);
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

s16 func_801270EC(u8 *a) {
    s16 r = 0;
    s32 t;
    if (a[7] == 0) {
        inl_80127EF0(a, 0, 2);
        *(s16 *)(a + 0x4E) = 0;
        *(s16 *)(a + 0x50) = -0x1E;
        a[7]++;
    }
    *(u16 *)(a + 0x32) += *(u16 *)(a + 0x50);
    if (*(u16 *)(a + 0x62) & 1) {
        *(s32 *)(a + 0x2C) -= *(s16 *)(a + 0x48) * *(s16 *)(a + 0x4E);
        *(s32 *)(a + 0x34) -= *(s16 *)(a + 0x4C) * *(s16 *)(a + 0x4E);
    } else {
        *(s32 *)(a + 0x2C) += *(s16 *)(a + 0x48) * *(s16 *)(a + 0x4E);
        *(s32 *)(a + 0x34) += *(s16 *)(a + 0x4C) * *(s16 *)(a + 0x4E);
    }
    t = func_80124A08(a);
    if (t & 2) {
        r = -1;
    } else if (t & 1) {
        r = 1;
    }
    *(u16 *)(a + 0x50) += 4;
    if (*(s16 *)(a + 0x50) >= 0x14) {
        *(s16 *)(a + 0x50) = 0x14;
    }
    *(u16 *)(a + 0x58) += 0x88;
    if (r == -1) {
        a[5] = 0xD;
        a[6] = 0;
    } else if (r != 0) {
        a[7] = 0;
        a[6]++;
    }
    return r;
}

void func_801272D8(u8 *a) {
    s16 v[3];
    s16 w[6];
    u8 *q = a + 0x60;
    switch (a[6]) {
    case 0:
        if (*(s32 *)(*(u8 **)(a + 0xFC) + 0x40) != 0) {
            func_80124E18(a);
            break;
        }
        *(s32 *)(a + 4) = 0xE01;
        break;
    case 1:
        func_801264FC(a, -1, 2);
        break;
    case 2:
        func_80125D5C(a, 3, 0x1E28);
        if (*(u16 *)(*(u8 **)(a + 0x38) + 4) != 0) {
            if (*(u16 *)(q + 2) & 1) {
                v[0] = -*(u16 *)(a + 0x48);
                v[2] = -*(u16 *)(a + 0x4C);
            } else {
                v[0] = *(u16 *)(a + 0x48);
                v[2] = *(u16 *)(a + 0x4C);
            }
            v[1] = 0;
            w[1] = *(u16 *)(a + 0x2E);
            w[3] = *(u16 *)(a + 0x32) - 0x32;
            w[5] = *(u16 *)(a + 0x36);
            f_SpawnSnowFireflyAuxiliaryActor(0, a, w, v);
            *(s32 *)(*(u8 **)(a + 0xFC) + 0x40) = 0;
            q[7] = 2;
            a[6]++;
        }
        break;
    case 3:
        func_80125D5C(a, 3, 0x1E28);
        break;
    case 4:
        if (func_80125D5C(a, 0xD, 0xF14) != 0) {
            *(s32 *)(a + 4) = 0x101;
        }
        break;
    }
}

u8 *f_SpawnSnowFireflyAuxiliaryActor(s16 kind, u8 *parent, s32 *pos, s16 *vel);
void func_80127478(u8 *a) {
    u8 *q = a + 0x60;
    u8 *p;
    u8 *e;
    s32 r;
    switch (a[6]) {
    case 0:
        p = *(u8 **)(a + 0xFC);
        *(s16 *)(a + 6) = 1;
        *(s16 *)(a + 0x40) = 0x19;
        if (*(s32 *)(p + 0x40) != 0) {
            *(s32 *)(a + 4) = 0x101;
            break;
        }
        *(s32 *)(p + 0x40) = 0;
    case 1:
        func_80125D5C(a, 0xA, 0x851);
        if ((*(s16 *)(a + 0x40))-- > 0) {
            break;
        }
        *(u8 **)(a + 0x14) = f_SpawnSnowFireflyAuxiliaryActor(1, a, a + 0x2C, 0);
        *(s16 *)(a + 0x40) = 0x5A;
        a[6]++;
        break;
    case 2:
        r = func_80125D5C(a, 0xA, 0x851);
        if ((*(s16 *)(a + 0x40))-- <= 0 || (e = *(u8 **)(a + 0x14)) == 0) {
            *(s16 *)(a + 6) = 4;
            break;
        }
        if (r != 0) {
            e[4] = 3;
            *(s32 *)(*(u8 **)(a + 0xFC) + 0x40) = *(s32 *)(q + 0xC);
            a[6]++;
            a[7] = 0;
            inl_80127EF0(a, 0xC, 0);
        }
        break;
    case 3:
        if (func_80125D5C(a, 0xC, 0x14) != 0) {
            a[7] = 0;
            a[6]++;
        }
        break;
    case 4:
        if (func_80125D5C(a, 0xD, 0x1E28) != 0) {
            *(s32 *)(a + 4) = 0x101;
        }
        break;
    }
}

extern u8 D_80141904[];
void func_80127670(u8 *a) {
    u8 *q = a + 0x60;
    switch (a[5]) {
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
        *(s32 *)(a + 4) = 0x501;
    case 3:
    case 4:
    case 5:
        switch (a[6]) {
        case 0:
            *(s16 *)(a + 6) = 1;
            if (*(s32 *)(*(u8 **)(a + 0xFC) + 0x40) != 0) {
                if (a[5] == 3) {
                    q[0x11] = 0x1A;
                } else if (a[5] == 4) {
                    q[0x11] = 0x1B;
                } else {
                    q[0x11] = 0x1C;
                }
            } else {
                q[0x11] = 0x1C;
            }
        case 1:
            if (func_80125D5C(a, q[0x11], 0x85A) != 0) {
                if (rand() & 1) {
                    *(s32 *)(a + 4) = 1;
                    a[5] = D_80141904[rand() & 7];
                } else if (*(s32 *)(*(u8 **)(a + 0xFC) + 0x40) != 0) {
                    *(s32 *)(a + 4) = 0x601;
                } else {
                    *(s32 *)(a + 4) = 0xE01;
                }
            }
            break;
        }
        break;
    case 14:
        func_80127478(a);
        break;
    case 6:
        func_801272D8(a);
        break;
    }
}

s32 func_8012C658(u8 *a);
void func_801277D4(u8 *a)
{
    u8 *m = a + 0x60;
    s16 r;
    s32 k;

    switch (a[5]) {
    case 0:
        WW(a, 4) = 0x101;
    case 1:
        switch (a[6]) {
        case 0:
            H(a, 6) = 1;
        case 1:
            switch ((s16)func_80125ECC(a)) {
            case 1:
                if ((s8)--m[4] > 0) {
                    WW(a, 4) = 0xA01;
                } else {
                    WW(a, 4) = 0x901;
                    m[4] = (rand() >> 8) & 3;
                }
                break;
            case 2:
            case 3:
                WW(a, 4) = 0xB01;
                break;
            case 4:
                r = ((s32 (*)())func_80124BD0)(a, inl_bandA(a));
                if (r != 0) {
                    WW(a, 4) = (r << 8) | 1;
                } else {
                    WW(a, 4) = 0x901;
                }
                break;
            }
            break;
        }
        break;
    case 12:
    case 13:
        switch (a[6]) {
        case 0:
            H(a, 6) = 1;
        case 1:
            if (a[5] == 0xC) {
                k = (s16)func_80124F04(a);
            } else {
                k = (s16)func_80125600(a);
            }
            if (k == 0) {
                break;
            }
            H(a, 6) = 2;
        case 2:
            if ((s16)func_80125B94(a) != 0) {
                WW(a, 4) = 0x101;
            }
            break;
        }
        break;
    case 10:
        switch (a[6]) {
        case 0:
            H(a, 6) = 1;
        case 1:
            if ((s16)func_801262F4(a) != 0) {
                WW(a, 4) = 0x101;
            }
            break;
        }
        break;
    case 11:
        switch (a[6]) {
        case 0:
            H(a, 6) = 1;
        case 1:
            if ((s16)func_801262F4(a) != 0) {
                H(a, 6) = 2;
            }
            break;
        case 2:
            func_801264FC(a, 1, 0);
            break;
        }
        break;
    case 9:
        switch (a[6]) {
        case 0:
            H(a, 6) = 1;
        case 1:
            if ((s16)func_80125D5C(a, 0xE, 0x82D) != 0) {
                if (rand() & 0x8000) {
                    WW(a, 4) = 0x101;
                }
            }
            break;
        case 2:
            func_801264FC(a, 1, 0);
            break;
        }
        break;
    case 3:
    case 4:
    case 5:
        switch (a[6]) {
        case 0:
            H(a, 6) = 1;
            if (WW(WW(a, 0xFC), 0x40) != 0) {
                if (a[5] == 3) {
                    m[0x11] = 0x1A;
                } else if (a[5] == 4) {
                    m[0x11] = 0x1B;
                } else {
                    m[0x11] = 0x1C;
                }
            } else {
                m[0x11] = 0x1C;
            }
        case 1:
            if ((s16)func_80125D5C(a, m[0x11], 0x832) != 0) {
                WW(a, 4) = 0x101;
            }
            break;
        }
        break;
    case 14:
        func_80127478(a);
        break;
    case 7:
        switch (a[6]) {
        case 0:
            func_80124E18(a);
            break;
        case 1:
            func_801264FC(a, -1, 2);
            break;
        case 2:
            func_80126718(a, 0x300, 0x1E00);
            break;
        case 3:
            func_80126A20(a);
            break;
        case 4:
            if ((s16)func_80125D5C(a, 0xF, 0x83C) != 0) {
                WW(a, 4) = 0x101;
            }
            break;
        }
        break;
    case 8:
        switch (a[6]) {
        case 0:
            if (WW(WW(a, 0xFC), 0x40) == 0) {
                WW(a, 4) = 0x101;
            } else {
                func_80124E18(a);
            }
            break;
        case 1:
            func_801264FC(a, -1, 2);
            break;
        case 2:
            func_80125D5C(a, 9, 0xF19);
            break;
        case 3:
            if ((s16)func_80125D5C(a, 0xD, 0xF14) != 0) {
                WW(a, 4) = 0x101;
            }
            break;
        }
        break;
    case 6:
        func_801272D8(a);
        break;
    case 2:
        switch (a[6]) {
        case 0:
            func_80124E18(a);
            break;
        case 1:
            func_801264FC(a, -1, 2);
            break;
        case 2:
            func_801270EC(a);
            break;
        case 3:
            if (func_8012C658(a) == 0) {
                WW(a, 4) = 0x101;
            } else {
                a[0] = 2;
                a[4] = 3;
            }
            break;
        }
        break;
    default:
        WW(a, 4) = 0x101;
        break;
    }
}

void func_80124394();
void func_8012BC40();
u8 *func_80127D70(u8 *a, s32 b, s32 c) {
    u8 t;
    u8 *p = f_AllocateActor(0, 3, 2, 13);

    if (p != NULL) {
        M2C_FIELD(p, void **, 0x1C) = func_80124394;
        p[0x3] = c - 0x7F;
        M2C_FIELD(p, s32 *, 0x10) = 0;
        M2C_FIELD(p, s32 *, 0x14) = 0;
        M2C_FIELD(p, s32 *, 0x2C) = M2C_FIELD(a, s32 *, 0x2C);
        M2C_FIELD(p, s32 *, 0x30) = M2C_FIELD(a, s32 *, 0x30);
        M2C_FIELD(p, s32 *, 0x34) = M2C_FIELD(a, s32 *, 0x34);
        t = a[0x2A];
        p[0x46] = b;
        p[0x2A] = t;
    }
    return p;
}

s32 func_80127E14(u8 *a) {
    if (a[0x2A] >= 0x1A) {
        return 1;
    }
    return M2C_FIELD(a, s16 *, 0x36) < 0xFC1;
}

s32 func_80127E3C(void) {
    return 1;
}

void func_80127E44(u8 *a) {
    func_80127EF0(a, 4, 4);
}

s32 func_80127E68(u8 *a)
{
    u8 *p = a + 0x60;
    s32 r = (u32)((*(u16 *)(a + 0x60) - f_CalculateYawFromPositionToPoint(a + 0x2C, g_TombaX, g_TombaZ) + 0x400) & 0xFFF) > 0x800;
    u8 s = r;

    if (r) {
        *(u16 *)(p + 2) |= 1;
    } else {
        *(u16 *)(p + 2) &= ~1;
    }
    return s;
}

void func_80127EF0(u8 *a, s32 anim, s32 blend)
{
    u8 *m = a + 0x60;

    if (a[0x46] == anim) {
        return;
    }
    a[0x46] = anim;
    if ((blend & 0xFF) == 0) {
        f_StartActorSkeletalAnimation(a, D_80144F14, anim);
    } else {
        f_StartActorSkeletalAnimationBlend(a, D_80144F14, anim, (u8)blend);
    }
    if (anim == 0x13) {
        *(s16 *)(a + 0x80) = 0x5A;
        *(s16 *)(a + 0x82) = 0xB4;
        *(s16 *)(a + 0x84) = 0x8C;
        *(s16 *)(a + 0x86) = 0xC8;
        *(s16 *)(m + 0x1C) = 0;
    } else {
        *(s16 *)(a + 0x80) = 0x50;
        *(s16 *)(a + 0x82) = 0xA0;
        *(s16 *)(a + 0x84) = 0x8C;
        *(s16 *)(a + 0x86) = 0xF0;
        *(s16 *)(m + 0x1C) = 0;
    }
    *(s16 *)(m + 0x1E) = 0;
    if (anim == 9) {
        *(u16 *)(m + 2) |= 8;
    } else {
        *(u16 *)(m + 2) &= 0xFFF7;
    }
}

void func_80127FE8(u8 *a)
{
    if (*(u16 *)(a + 0x62) & 1) {
        *(s32 *)(a + 0x2C) -= *(s16 *)(a + 0x48) * *(s16 *)(a + 0x4E);
        *(s32 *)(a + 0x34) -= *(s16 *)(a + 0x4C) * *(s16 *)(a + 0x4E);
    } else {
        *(s32 *)(a + 0x2C) += *(s16 *)(a + 0x48) * *(s16 *)(a + 0x4E);
        *(s32 *)(a + 0x34) += *(s16 *)(a + 0x4C) * *(s16 *)(a + 0x4E);
    }
}

void func_8012807C(void *arg0) {
    if ((M2C_FIELD(arg0, u8 *, 0x2A) == 0xF) && (M2C_FIELD(arg0, s16 *, 0x36) < 0x12F6)) {
        M2C_FIELD(arg0, s16 *, 0x36) = 0x12F6;
    }
}

/* Main Sea Anemone lifecycle, dispatching idle, attack/capture, freezing, target movement, animation,
 * rendering, and defeat behavior. */
void f_UpdateSeaAnemoneActor(u8 *a)
{
    s32 k;

    switch (a[4]) {
    case 0:
        f_InitializeSeaAnemoneActor(a);
        break;
    case 1:
        f_TestKujaraRanchActorVisibleForApproxLocation(a);
        if (!(a[3] & 0x80)) {
            *(s16 *)(a + 0x6A) = f_AdvanceSeaAnemoneAnimation(a, 3);
            if (!(a[0x5E] & 2) && !(*(u16 *)(a + 0x7E) & 2) && (s16)f_TestSeaAnemoneTargetRange(a) != 0) {
                f_RetireSeaAnemoneLinkedEffect(a);
                a[0x5E] = 2;
                *(s16 *)(a + 0x6C) = 0xFF;
                *(s16 *)(a + 0x7E) = 0;
                a[5] = 2;
                a[6] = 0;
            }
            switch (a[5]) {
            case 0:
                f_UpdateSeaAnemoneIdleAttackSequence(a);
                break;
            case 1:
                f_UpdateSeaAnemoneTombaCaptureSequence(a);
                break;
            case 2:
                f_UpdateSeaAnemoneFreezeSequence(a);
                break;
            }
        }
        if (a[1] != 0) {
            f_UpdateSeaAnemoneMultipartTransforms(a);
            if (*(s16 *)(a + 0x72) != 0) {
                f_AttachSeaAnemoneTargetToMouth(a);
            }
        }
        break;
    case 2:
        f_TestAndQueueActorForRender(a);
        /* the empty cases need distinct labels (dead stores) for retail's 7-entry jump table */
        switch (a[5]) {
        case 5:
            f_CompleteSeaAnemoneDefeat(a);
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
        if (a[1] != 0) {
            f_UpdateSeaAnemoneMultipartTransforms(a);
        }
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

extern u8 D_801416BC_u8Array[];
extern u8 D_80145A00[];
extern u8 D_800BF9EC;
/* Initializes the five-part Sea Anemone model, progression-selected animation, collision, terrain pose,
 * target state, and effect fields. */
void f_InitializeSeaAnemoneActor(u8 *a) {
    u8 *g = g_FileTable;
    if (f_InitializeMultiPartActorModel(a, 5, W(g, 0x84), D_801416BC_u8Array) == 0) {
        s32 m = W(g, 0x80);
        u8 k2;
        s32 w;
        u16 y, r0, r1;
        W(a, 0x10) = 0;
        W(a, 0x14) = 0;
        W(a, 0x3C) = m;
        if ((D_800BF9EC >> (a[3] * 2)) & 1) {
            f_StartActorSkeletalAnimation(a, D_80145A00, 10);
            f_SpawnSeaAnemoneProgressEffectActor(a, 0);
            a[3] |= 0x80;
        } else {
            f_StartActorSkeletalAnimation(a, D_80145A00, 0);
        }
        a[0] = 1;
        w = 0x50;
        H(a, 0x80) = w;
        H(a, 0x82) = 0xA0;
        *(u16 *)(a + 0x84) = 0x50;
        H(a, 0x86) = 0x96;
        f_ResolveActorAreaPlanePosition(a);
        func_80048894(a);
        y = g_GroundHeight;
        r0 = g_GroundYaw_u16;
        r1 = g_GroundPitch_u16;
        H(a, 0x62) = 0x3C;
        H(a, 0x68) = 0xFF;
        H(a, 0x6C) = 0xFF;
        H(a, 0x6E) = 0x7530;
        k2 = a[4];
        H(a, 0x54) = 0;
        H(a, 0x60) = 0;
        H(a, 0x64) = 0;
        a[0x5E] = 0;
        H(a, 0x7E) = 0;
        a[0x2B] = 0;
        a[0xBF] = 0;
        H(a, 0x66) = 0;
        H(a, 0x72) = 0;
        H(a, 0x74) = 0;
        H(a, 0x32) = y - 0x46;
        H(a, 0x56) = r0;
        H(a, 0x58) = r1;
        a[4] = k2 + 1;
    }
}

/* Runs Sea Anemone pickup phase 0: detects an eligible target, opens through its staged animations, and
 * either enters the attack/capture phase or returns to the closed idle pose. */
void f_UpdateSeaAnemoneIdleAttackSequence(u8 *a) {
    u8 *g;
    s32 t;
    switch (a[6]) {
    case 0:
        if ((s16)func_80128BEC(a, 0) != 0) {
            f_StartSeaAnemoneAnimation(a, 1, 4, 3);
            H(a, 0x40) = 1;
            a[7] = 0;
            a[6]++;
        }
        break;
    case 1:
        if (H(a, 0x6A) == 1) {
            if (--H(a, 0x40) == 0) {
                f_StartSeaAnemoneAnimation(a, 2, 4, 3);
                a[6]++;
            }
        }
        break;
    case 2:
        if (H(a, 0x6A) == 1) {
            if (H(a, 0x7E) != 0) {
                g = g_Tomba;
                g[5] = 0x18;
                g[6] = 6;
                g[1] = 1;
                H(g, 0xB8) = 0x1000;
                H(g, 0xBA) = 0x1000;
                H(g, 0xBC) = 0x1000;
            }
            f_StartSeaAnemoneAnimation(a, 3, 4, 3);
            a[6]++;
        }
        break;
    case 3:
        t = H(a, 0x6A);
        if (t == 1) {
            if (H(a, 0x7E) == 0) {
                f_StartSeaAnemoneAnimation(a, 4, 8, 3);
                f_SetSeaAnemoneMouthTargetOffset(a, 2);
                a[5] = t;
            } else {
                H(a, 0x7E) = 0;
                f_StartSeaAnemoneAnimation(a, 0, 2, 3);
            }
            a[6] = 0;
        }
        break;
    }
}

extern u8 g_Tomba_active;
s32 f_UpdateSeaAnemoneLinkedCaptureEffect(s32 arg0, s32 arg1, s32 arg2, s32 arg3);
s16 f_MoveSeaAnemoneTargetTowardMouth();
s32 func_80128BEC(u8 *a, s32 mode);
static inline void cap6(u8 *p)
{
    H(p, 0x40) = 0x1E;
    p[6]++;
    f_StartSeaAnemoneAnimation(p, 2, 4, 3);
}
/* Runs Sea Anemone pickup phase 1 against Tomba: creates and positions the capture effect, aims and pulls
 * Tomba toward the mouth, handles interruption or completed capture, hides and restores Tomba, and returns
 * the Anemone to idle. */
void f_UpdateSeaAnemoneTombaCaptureSequence(u8 *a) {
    u8 *c;
    s32 pad[4];

    switch (a[6]) {
    case 0:
        H(a, 0x7E) = 1;
        H(a, 0x40) = 0x1F;
        f_PlaySoundEffect(0x94, 0, 0);
        f_PlaySoundEffect(0x95, 0, 0);
        P_721a(a, 0x14) = f_SpawnTransientEffect(0x505, 0);
        c = P_721a(a, 0xCC);
        f_UpdateSeaAnemoneLinkedCaptureEffect(a, (s16)(U(c, 0x2C) + U(a, 0x60)), (s16)(U(c, 0x30) + U(a, 0x62)), (s16)(U(c, 0x34) + U(a, 0x64)));
        a[6]++;
        break;
    case 1:
        f_UpdateSeaAnemoneAimAnimation(a, 0);
        if (--H(a, 0x40) == 0) {
            f_PlaySoundEffect(0x95, 0, 0);
            H(a, 0x40) = 0x1F;
        }
        if (a[0x2B] == 3) {
            f_RetireSeaAnemoneLinkedEffect(a);
            H(a, 0x7E) = 2;
            a[0x2B] = 0;
            a[6] = 4;
        } else if ((s16)func_80128BEC(a, 1) == 0) {
            f_RetireSeaAnemoneLinkedEffect(a);
            H(a, 0x6C) = 0xFF;
            H(a, 0x7E) = 0;
            a[6]++;
            f_StartSeaAnemoneAnimation(a, 0x12, 4, 3);
            f_SetSeaAnemoneMouthTargetOffset(a, 2);
        } else {
            f_MoveSeaAnemoneTargetTowardMouth(a, 0);
        }
        break;
    case 2:
        if (H(a, 0x6A) == 1) {
            f_StartSeaAnemoneAnimation(a, 1, 4, 3);
            a[6]++;
        }
        break;
    case 3:
        if (H(a, 0x6A) == 1) {
            f_StartSeaAnemoneAnimation(a, 0, 2, 3);
            H(a, 0x62) = 0x3C;
            H(a, 0x60) = 0;
            H(a, 0x64) = 0;
            H(a, 0x6C) = 0xFF;
            a[5] = 0;
            a[6] = 0;
        }
        break;
    case 4:
        if (f_MoveSeaAnemoneTargetTowardMouth(a, 0) != 0) {
            f_StartSeaAnemoneAnimation(a, 0x12, 4, 3);
            H(a, 0x72) = 1;
            H(a, 0x40) = 0xC;
            a[6]++;
        }
        break;
    case 5:
        if (--H(a, 0x40) == 0) {
            g_Tomba_active = 0;
            H(a, 0x72) = 0;
            f_PlaySoundEffect(8, 0x12, 0);
            a[6]++;
        }
        break;
    case 6:
        if (H(a, 0x6A) == 1) {
            cap6(a);
        }
        break;
    case 7:
        if (--H(a, 0x40) == 0) {
            H(a, 0x62) = 0x3C;
            H(a, 0x6C) = 0xFF;
            H(a, 0x60) = 0;
            H(a, 0x64) = 0;
            a[5] = 0;
            a[6] = 2;
        }
        break;
    }
}

#define QH(p, o) (*(s16 *)((u8 *)(p) + (o)))
s16 f_MoveSeaAnemoneTargetTowardMouth();
/* Runs the Sea Anemone's linked-target and freezing phases; completion starts event 0x66 and records the
 * indexed AnemoneProgress stage.\n\nEvent ownership atlas: starts 0x66 Sea Anemone's Ice. */
void f_UpdateSeaAnemoneFreezeSequence(u8 *a) {
    u8 *p = *(u8 **)(a + 0x10);
    s32 one;

    if (a[0xBF] == 0 && p != NULL && a[0x2B] == 0 && (p[0x2B] != 0 || p[0] == 2)) {
        *(u8 **)(a + 0x10) = NULL;
        f_StartSeaAnemoneAnimation(a, 0, 0xC, 3);
        QH(a, 0x62) = 0x3C;
        a[0x5E] = 0;
        QH(a, 0x60) = 0;
        QH(a, 0x64) = 0;
        QH(a, 0x6C) = 0xFF;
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
        if (QH(a, 0x6A) == 1) {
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
            QH(a, 0x72) = 1;
            if (QH(a, 0x6C) < 3) {
                f_StartSeaAnemoneAnimation(a, 0x10, 4, 3);
            } else {
                f_StartSeaAnemoneAnimation(a, 0x11, 4, 3);
            }
            QH(a, 0x40) = 4;
            a[6]++;
        }
        break;
    case 4:
        if (QH(a, 0x6A) == 1 && --QH(a, 0x40) == 0) {
            QH(a, 0x40) = 9;
            f_StartSeaAnemoneAnimation(a, 0x12, 2, 3);
            a[6]++;
        }
        break;
    case 5:
        if (--QH(a, 0x40) == 0) {
            a[0xBF] = 1;
            QH(a, 0x72) = 0;
            p[4] = 3;
            *(u8 **)(a + 0x10) = NULL;
            f_PlaySoundEffect(8, 0x12, 0);
        }
        if (QH(a, 0x6A) == 1) {
            f_StartSeaAnemoneAnimation(a, 0x13, 0, 3);
            a[6]++;
        }
        break;
    case 6:
        if ((one = QH(a, 0x6A)) == 1) {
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
                QH(a, 0x62) = 0x3C;
                QH(a, 0x60) = 0;
                QH(a, 0x64) = 0;
                QH(a, 0x6C) = 0xFF;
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

s32 func_80128BEC(u8 *a, s32 mode) {
    u8 *p = g_Tomba;
    s16 dx, dz;
    u8 *q;

    if (*(s16 *)(p + 0x17E) & 0x8200) {
        return 0;
    }
    if (D_800BF80D != 0) {
        return 0;
    }
    if (p[0x164] != 0) {
        return 0;
    }
    if (g_Tomba[0] & 2) {
        return 0;
    }
    if (a[3] == 2) {
        if ((u8)(g_TombaZone - 0xA) >= 3) {
            return 0;
        }
    } else if (g_TombaZone == 1) {
        if (*(s16 *)(p + 0x32) >= -0x21C9) {
            return 0;
        }
    } else if (g_TombaZone != 5) {
        return 0;
    }
    if (mode == 0) {
        dx = g_TombaX_u16 - UH_1ff1(0x2E);
        dz = g_TombaZ_u16 - UH_1ff1(0x36);
        if (dx * dx + dz * dz > 0x84400) {
            return 0;
        }
    } else {
        q = *(u8 **)(a + 0xCC);
        dx = *(u16 *)(q + 0x2C) + SH(0x60) * 2 - g_TombaX_u16;
        dz = *(u16 *)(q + 0x34) + SH(0x64) * 2 - g_TombaZ_u16;
        if (dx * dx + dz * dz > 0x64000) {
            return 0;
        }
    }
    return 1;
}

/* Selects the Sea Anemone aim animation from the vertical angle to Tomba or its linked target and reports
 * whether the aim band changed. */
s32 f_UpdateSeaAnemoneAimAnimation(u8 *a, s32 f) {
    u8 *t;
    s16 dx, dz, dy;
    s16 d, e;
    s32 ang;

    if (f == 0) {
        t = g_Tomba;
    } else {
        t = *(u8 **)(a + 0x10);
    }
    dx = U(a, 0x2E) - U(t, 0x2E);
    dz = U(a, 0x36) - U(t, 0x36);
    dy = U(a, 0x32) - U(t, 0x32);
    d = SquareRoot0(dx * dx + dz * dz);
    e = d;
    if (f_TestWrappedAngleSide(H(a, 0x56), -ratan2(dz, dx) & 0xFFF, 1) != 0) {
        e = -d;
    }
    ang = (ratan2(dy, e) + 0x100) & 0xFFF;
    if (ang > 0xC00) {
        ang = 0;
    } else if (ang > 0x900) {
        ang = 0x900;
    }
    ang >>= 9;
    if (H(a, 0x6C) == ang) {
        return 0;
    }
    f_StartSeaAnemoneAnimation(a, D_8014190C[ang], 8, 3);
    f_SetSeaAnemoneMouthTargetOffset(a, (s16)ang);
    return 1;
}

/* Finds and tracks a compatible target actor and evaluates the staged horizontal, vertical, range, and facing
 * gates used by the anemone interaction. */
s32 f_TestSeaAnemoneTargetRange(u8 *a) {
    u8 *e = *(u8 **)(a + 0x10);
    s16 dy, dx, dz;

    if (e != NULL) {
        if (e[0x2B] != 0) {
            *(u8 **)(a + 0x10) = NULL;
            H(a, 0x74) = 0;
            return 0;
        }
    } else {
        H(a, 0x74) = 0;
    }
    switch (H(a, 0x74)) {
    case 0:
        e = f_FindSeaAnemoneCaptureTargetActor();
        if (e == NULL) {
            return 0;
        }
        *(u8 **)(a + 0x10) = e;
        dy = H(a, 0x32) - (s16)(H(e, 0x32) - 0x46);
        if (H(a, 0x6E) < (u16)dy) {
            goto fail;
        }
        dx = H(a, 0x2E) - H(e, 0x2E);
        dz = H(a, 0x36) - H(e, 0x36);
        if (e[0x46] == 8) {
            if (dx * dx + dz * dz > 40000) {
                goto fail;
            }
            if (dy < 0x385) {
                return 1;
            }
            H(a, 0x74)++;
            goto ret0;
        }
        if (dy < 0x2A9 && f_TestWrappedAngleSide(H(e, 0x56), (s16)-ratan2(dz, dx), 1) != 0) {
            if (dx * dx + dz * dz <= 0x9C400) {
                return 1;
            }
            H(a, 0x74) = 2;
            return 0;
        }
    fail:
        H(a, 0x74) = -1;
        return 0;
    case 1:
        if ((s16)(H(a, 0x32) - (s16)(H(e, 0x32) - 0x46)) >= 0x385) {
            return 0;
        }
        H(a, 0x74) = 0;
        return 1;
    case 2:
        dx = H(a, 0x2E) - H(e, 0x2E);
        dz = H(a, 0x36) - H(e, 0x36);
        if (dx * dx + dz * dz <= 0x9C400) {
            H(a, 0x74) = 0;
            return 1;
        }
        return 0;
    }
ret0:
    return 0;
}

s32 f_UpdateSeaAnemoneLinkedCaptureEffect(s32 arg0, s32 arg1, s32 arg2, s32 arg3);
/* Moves Tomba or the linked target toward the active anemone mouth part and reports arrival, updating
 * linked-target scale and transforms when needed. */
s16 f_MoveSeaAnemoneTargetTowardMouth(u8 *a, s32 m) {
    u8 *e = 0;
    u8 *t;
    u8 *c;
    s16 x, y, z;
    s16 d;
    s16 k;
    s32 dx, dy, dz;

    if (m != 0) {
        t = P_721a(a, 0x10);
    } else {
        t = g_Tomba;
    }
    c = P_721a(a, 0xCC);
    x = U(c, 0x2C) + U(a, 0x60);
    y = U(c, 0x30) + U(a, 0x62);
    z = U(c, 0x34) + U(a, 0x64);
    if (m == 0) {
        e = (u8 *)f_UpdateSeaAnemoneLinkedCaptureEffect(a, x, y, z);
    }
    x -= U(t, 0x2E);
    y -= U(t, 0x32);
    z -= U(t, 0x36);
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
            U(e, 0x4E) = (u16)(U(e, 0x4E) + 1) + k * 2;
        }
    }
    if (d < 0x33) {
        return 1;
    }
    dx = x * k / d;
    dy = y * k / d;
    dz = z * k / d;
    U(t, 0x2E) += dx;
    U(t, 0x32) += dy;
    U(t, 0x36) += dz;
    if (m == 0) {
        return 0;
    }
    U(t, 0x58) = U(P_721a(a, 0xCC), 0xC);
    if (t[3] & 0x80) {
        f_UpdateActorUnscaledModelTransforms(t);
    } else {
        f_UpdateActorScaledOffsetModelTransforms(t);
    }
    if (U(t, 0xB8) > 0xC00) {
        U(t, 0xB8) -= 0x40;
        if (U(t, 0xB8) < 0xC00) {
            U(t, 0xB8) = 0xC00;
        }
        U(t, 0xBA) = U(t, 0xB8);
        U(t, 0xBC) = U(t, 0xB8);
    }
    return 0;
}

#define PW(o) (*(u8 **)(a + (o)))
#define TH(o) (*(s16 *)(t + (o)))
#define TU(o) (*(u16 *)(t + (o)))
#define QU(o) (*(u16 *)(PW(0xCC) + (o)))
/* Positions Tomba or the linked target from the animated mouth part and contracts a linked actor toward scale
 * 0x0C00. */
void f_AttachSeaAnemoneTargetToMouth(u8 *a) {
    u8 *t;

    if (SH(0x7E) == 2) {
        t = g_Tomba;
    } else {
        t = PW(0x10);
    }
    SH(0x62) = (u32)(-rcos(*(s16 *)(PW(0xCC) + 0xC)) * 5) >> 8;
    SH(0x60) = (u32)(rsin(*(s16 *)(PW(0xCC) + 0xC)) * 5) >> 8;
    SH(0x64) = (-rsin(SH(0x56)) * SH(0x60)) >> 12;
    SH(0x60) = (rcos(SH(0x56)) * SH(0x60)) >> 12;
    TH(0x2E) = QU(0x2C) + SH(0x60) * 4;
    TH(0x32) = QU(0x30) + SH(0x62) * 2;
    TH(0x36) = QU(0x34) + SH(0x64) * 4;
    if (SH(0x7E) != 2) {
        TH(0x58) = QU(0xC);
        if (t[3] & 0x80) {
            f_UpdateActorUnscaledModelTransforms(t);
        } else {
            f_UpdateActorScaledOffsetModelTransforms(t);
        }
    }
    if (TU(0xB8) > 0xC00) {
        TU(0xB8) -= 0x40;
        if (TU(0xB8) < 0xC00) {
            TU(0xB8) = 0xC00;
        }
        TU(0xBA) = TU(0xB8);
        TU(0xBC) = TU(0xB8);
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
    s16 k = U(a->p38, 4);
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
            U(p, 6) = t[i][0];
            U(p, 0) = t[i][1];
            U(p, 2) = t[i][2];
            U(p, 4) = t[i][3];
            *(u8 **)(p + 0x40) = base + o[i];
        }
        break;
    case 1:
        base = g_FileTableEntry34;
        t = D_801416E4;
        o = (s32 *)(base + 4);
        for (i = 0; i < 5; i++) {
            p = a->parts[i];
            U(p, 6) = t[i][0];
            U(p, 0) = t[i][1];
            U(p, 2) = t[i][2];
            U(p, 4) = t[i][3];
            *(u8 **)(p + 0x40) = base + o[i];
        }
        break;
    case 2:
        base = g_FileTableEntry35;
        t = D_8014170C;
        o = (s32 *)(base + 4);
        for (i = 0; i < 3; i++) {
            p = a->parts[i];
            U(p, 6) = t[i][0];
            U(p, 0) = t[i][1];
            U(p, 2) = t[i][2];
            U(p, 4) = t[i][3];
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
void f_SetSeaAnemoneMouthTargetOffset(u8 *a, s16 k) {
    s32 t;

    M2C_FIELD(a, s16 *, 0x60) = D_80141914[k].x;
    M2C_FIELD(a, s16 *, 0x62) = D_80141914[k].y;
    M2C_FIELD(a, s16 *, 0x64) = (-rsin(M2C_FIELD(a, s16 *, 0x56)) * M2C_FIELD(a, s16 *, 0x60)) >> 12;
    t = rcos(M2C_FIELD(a, s16 *, 0x56)) * M2C_FIELD(a, s16 *, 0x60);
    M2C_FIELD(a, s16 *, 0x6C) = k;
    M2C_FIELD(a, s16 *, 0x60) = t >> 12;
}

/* Walks the active actor list and returns the first actor whose packed type flags match the Sea Anemone
 * capture-target value 0x000001. Returns null when no compatible actor is active. */
u8 *f_FindSeaAnemoneCaptureTargetActor(void) {
    u8 *p;

    for (p = g_ActiveWorldActors; p != NULL; p = M2C_FIELD(p, u8 **, 0x24)) {
        if ((M2C_FIELD(p, u32 *, 0) & 0xFF00FF) == 1) {
            return p;
        }
    }
    return NULL;
}

/* Updates the linked Tomba-capture effect's target position, orientation, and animation-derived frame value
 * from the Anemone mouth part. Returns the linked effect actor or null when none exists. */
s32 f_UpdateSeaAnemoneLinkedCaptureEffect(s32 arg0, s32 arg1, s32 arg2, s32 arg3) {
    u16 temp_v1_2;
    u16 temp_v1_3;
    void *temp_v0;
    void *temp_v1;
    void *var_t0;

    temp_v0 = M2C_FIELD(arg0, void **, 0x14);
    var_t0 = NULL;
    if (temp_v0 != NULL) {
        var_t0 = temp_v0;
        M2C_FIELD(var_t0, s16 *, 0x2C) = (s16) arg1;
        M2C_FIELD(var_t0, s16 *, 0x2E) = (s16) arg2;
        M2C_FIELD(var_t0, s16 *, 0x30) = (s16) arg3;
        M2C_FIELD(var_t0, u16 *, 0x48) = (u16) M2C_FIELD(M2C_FIELD(arg0, void **, 0xCC), u16 *, 8);
        M2C_FIELD(var_t0, u16 *, 0x4A) = (u16) M2C_FIELD(arg0, u16 *, 0x56);
        temp_v1 = M2C_FIELD(arg0, void **, 0xCC);
        temp_v1_2 = (u16) M2C_FIELD(temp_v1, s16 *, 0xC);
        if (M2C_FIELD(temp_v1, s16 *, 0xC) >= 0x801) {
            M2C_FIELD(var_t0, u16 *, 0x4C) = (u16) (temp_v1_2 - 0x1000);
        } else {
            M2C_FIELD(var_t0, u16 *, 0x4C) = temp_v1_2;
        }
        temp_v1_3 = M2C_FIELD(var_t0, u16 *, 0x4C);
        M2C_FIELD(var_t0, u16 *, 0x4C) = (u16) (temp_v1_3 + ((s32) (temp_v1_3 << 0x10) >> 0x11));
        M2C_FIELD(var_t0, s32 *, 0x58) = (s32) M2C_FIELD(M2C_FIELD(arg0, void **, 0x38), u16 *, 2);
    }
    return (s32) var_t0;
}

/* Retires and clears the Sea Anemone's linked transient-effect actor when one exists. */
void f_RetireSeaAnemoneLinkedEffect(s32 arg0)
{
  void *temp_v1;
  temp_v1 = *((void **) (((signed char *) arg0) + 0x14));
  if (temp_v1 != 0)
  {
    *((s8 *) (((signed char *) temp_v1) + 4)) = 2;
    *((void **) (((signed char *) arg0) + 0x14)) = 0;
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
void func_80129AA8(ActorDF *a, s32 i) {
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
    n = (s16)M2C_FIELD(M2C_FIELD(a, u8 **, 0x38), u16 *, 4) >> 4;
    if (n != a->v[i]) {
        f_SetActorPartModel(M2C_FIELD(a, u8 **, 0xC8), 0x23, n);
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
void f_CompleteSeaAnemoneDefeat(u8 *a) {
    u8 *p = M2C_FIELD(a, u8 **, 0x10);

    if (p != NULL) {
        p[4] = 2;
        M2C_FIELD(a, u8 **, 0x10)[5] = 0;
        M2C_FIELD(a, u8 **, 0x10) = NULL;
    }
    f_SpawnSeaAnemoneDefeatQuestPickup(a);
    f_SpawnTransientEffectAtFixedPosition(0x24, a + 0x2C, -10);
    g_GameState.pad1[0x17B] += 1 << ((a[3] & 0x7F) * 2);
    a[4] = 3;
}

#define HV(p, o) (*(u16 *)((u8 *)(p) + (o)))
extern u8 D_8014192C[];
extern u8 D_80141A8C[];
extern u8 D_80141A84[];
extern u8 D_8014193C[];
extern u8 D_8014199C[];
extern u8 D_80141984[];
extern u8 D_800A3E38[];
extern u8 g_KujaraAreaProgress;
extern u8 D_800BFAE3;
void func_80129D98(u8 *a) {
    s16 v[6];
    s32 st;
    u8 *g;

    st = a[5];
    switch (st) {
    case 0:
        if (f_TestKujaraRanchActorVisibleForApproxLocation(a) == 0) {
            break;
        }
        st = 3;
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
            if (HS(a, 0x36) >= 0x146E) {
                f_LoadActorScript(a, D_80141A8C);
            } else {
                f_LoadActorScript(a, D_80141A84);
            }
            HS(a, 0x64) = 0xA00;
            HS(a, 0x66) = 1;
            HS(a, 0x68) = 0x80;
            HS(a, 0x6A) = -0x4F76;
            a[6]++;
            break;
        case 1:
            if (f_RunScriptedActorInterpolatedMovementCommand(a) != 0) {
                f_SetActorAnimationIfChanged(a, a[0x7B], 4);
                HS(a, 0x40) = (rand() & 0x1F) + 0x3C;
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
            if (--HS(a, 0x40) == 0) {
                a[6] = 0;
            }
            break;
        }
        break;
    case 1:
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        if (a[0x70] == 0xFF) {
            switch (a[6]) {
            case 0:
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
    if (a[1] != 0) {
        if (HS(a, 0x42) == 0) {
            v[1] = HV(*(u8 **)(a + 0xC4), 0x2C) + ((rcos(HS(a, 0x56)) * 70) >> 12);
            v[3] = HV(*(u8 **)(a + 0xC4), 0x30);
            v[5] = HV(*(u8 **)(a + 0xC4), 0x34) - ((rsin(HS(a, 0x56)) * 70) >> 12);
            f_SpawnTransientEffectAtFixedPosition(0x50A, v, -0xA);
            HS(a, 0x42) = (rand() & 0x1F) + 0x14;
        } else {
            HV(a, 0x42)--;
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
void func_8012A180(u8 *a)
{
    u8 *g;

    switch (a[4]) {
    case 0:
        g = g_FileTable;
        if (f_InitializeMultiPartActorModel(a, 0xF, *(s32 *)(g + 0x78), D_8013FD44) != 0) {
            break;
        }
        *(s32 *)(a + 0x3C) = *(s32 *)(g + 0x38);
        f_InitializeActorScript(a, D_80144404, D_800A3D18);
        a[0xB] = 0x40;
        a[0] = 9;
        *(s16 *)(a + 0x80) = 0x55;
        *(s16 *)(a + 0x82) = 0xAA;
        *(s16 *)(a + 0x84) = 0x90;
        *(s16 *)(a + 0x86) = 0x120;
        a[0x2B] = 0;
        a[0x29] = 0;
        *(s16 *)(a + 0x58) = 0;
        *(s16 *)(a + 0x54) = 0;
        switch (a[3]) {
        case 0:
            a[0x2A] = 0xF;
            a[0x7B] = 0xF;
            *(s32 *)(a + 0x2C) = 0xE860000;
            *(s32 *)(a + 0x30) = 0xDD300000;
            *(s32 *)(a + 0x34) = 0x146E0000;
            if (!(g_KujaraAreaProgress & 8)) {
                *(s16 *)(a + 0x56) = 0;
            } else {
                *(s16 *)(a + 0x56) = 0x800;
            }
            *(s16 *)(a + 0x42) = 0;
            break;
        case 1:
            *(s32 *)(a + 0x2C) = 0x9DF0000;
            *(s32 *)(a + 0x30) = 0xD3BC0000;
            *(s32 *)(a + 0x34) = 0x2EDA0000;
            a[0x7B] = 0;
            a[0x2A] = 0x19;
            *(s16 *)(a + 0x56) = 0;
            break;
        }
        f_SetActorAnimation(a, a[0x7B], 0);
        a[4]++;
        break;
    case 1:
        switch (a[3]) {
        case 0:
            func_80129D98(a);
            break;
        case 1:
            switch (a[5]) {
            case 0:
                if (f_TestKujaraRanchActorVisibleForApproxLocation(a) != 0 && a[0x2B] == 3) {
                    f_BeginScriptedInteractionAudio(1, 1);
                    f_LoadActorScript(a, D_800A3D90);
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
                        if (g_EventFindAnotherReflector == 0xFF) {
                            a[0x7A] = 0xF;
                        } else {
                            a[0x7A] = 0xE;
                        }
                        f_LoadActorScript(a, D_80141A94);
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

extern s16 g_GroundFlags_s16;
u8 func_8012A480(u8 *a)
{
    s32 r;

    if (a[0x29] != 0) {
        goto zero;
    }
    UH(a, 0x32) += 0x10;
    r = func_801322A8(a, 0, (s16)(UH(a, 0x86) - UH(a, 0x84)));
    a[0x29] = r;
    if (r & 0xFF) {
        a[0x29] = r & 1;
        if ((g_GroundFlags_s16 & 0x8000) && (*(u16 *)&g_GroundFlags_s16 & 0xF00) == 0x700) {
            a[0x5F] = 0xFF;
        }
        if (a[0x29] != 0) {
            a[0x29] |= 0x80;
            f_ApplyTerrainProfileOrientationToActor(a);
            H(a, 0x62) = g_GroundPitch_u16;
        }
    }
    if (a[0x29] == 0) {
        H(a, 0x68) += 0x300;
        if (H(a, 0x68) > 0x3000) {
            H(a, 0x68) = 0x3000;
        }
        W(a, 0x30) += H(a, 0x68) << 8;
    } else {
    zero:
        H(a, 0x68) = 0;
    }
    return a[0x29];
}

void func_8012A598(u8 *a)
{
    s16 d;

    if (a[0xBE] == 0) {
        d = U(a, 0x62);
        if (g_ButtonsHeld & g_ForwardButton) {
            d += 0x80;
        } else if (g_ButtonsHeld & g_BackwardButton) {
            d -= 0x80;
        }
    } else {
        d = -U(a, 0x62);
        if (g_ButtonsHeld & g_ForwardButton) {
            d -= 0x80;
        } else if (g_ButtonsHeld & g_BackwardButton) {
            d += 0x80;
        }
    }
    if (d <= 0) {
        d = 0;
    }
    if (a[0xBE] == 0) {
        U(a, 0x44) += d;
        if (H(a, 0x44) < 0x1000) {
            if (H(a, 0x66) != 0) {
                H(a, 0x44) = 0x1000;
            } else {
                H(a, 0x44) += 0x100;
            }
        } else if (H(a, 0x44) > 0x1800) {
            H(a, 0x44) = 0x1800;
        }
    } else {
        U(a, 0x44) -= d;
        if (H(a, 0x44) > -0x1000) {
            if (H(a, 0x66) != 0) {
                H(a, 0x44) = -0x1000;
            } else {
                H(a, 0x44) -= 0x100;
            }
        } else if (H(a, 0x44) < -0x1800) {
            H(a, 0x44) = -0x1800;
        }
    }
    if (__builtin_abs(H(a, 0x44)) >= 0x1000) {
        H(a, 0x66) = 1;
    }
}

void func_8012A714(u8 *a, s32 f)
{
    s32 d;
    s32 k; s32 v;

    d = *(s16 *)(a + 0x62) >> 1;
    if (*(s16 *)(a + 0x62) == 0) {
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
    *(s16 *)(a + 0x44) += d;
    if (*(s16 *)(a + 0x44) >= -0x1FFF) {
        if (*(s16 *)(a + 0x66) == 0) {
            *(s16 *)(a + 0x44) -= 0x20;
        } else {
            *(s16 *)(a + 0x44) = -0x2000;
        }
    } else if (*(s16 *)(a + 0x44) < -0x3400) {
        *(s16 *)(a + 0x44) = -0x3400;
    }
    v = *(s16 *)(a + 0x44);
    if (v < 0) {
        v = -v;
    }
    if (v >= 0x2000) {
        *(s16 *)(a + 0x66) = 1;
    }
}

/* func_8012C9E0, inlined */
static inline u8 inl_C9E0(u8 *a)
{
    if (a[0x5F] == 0) {
        s16 v;
        if (*(s16 *)(a + 0x44) >= 0) {
            v = *(s16 *)(a + 0x80);
        } else {
            v = -*(s16 *)(a + 0x80);
        }
        if (f_ResolveActorRadialTerrainContact(a, (s16)v, (s16)(*(s16 *)(a + 0x86) - *(s16 *)(a + 0x84) - 0x18), (s16)*(s16 *)(a + 0x60)) != 0) {
            a[0x5F] = a[0xBE] + 2;
        }
    }
    return a[0x5F];
}
/* func_8012CA80, inlined */
static inline s32 inl_CA80(u8 *a)
{
    u8 f = a[0x5F];
    s32 v;

    if ((f & 0x80) || (f != 0 && (f & 1) == a[0xBE])) {
        a[0] = 2;
        a[4] = 2;
        a[6] = 0;
        if (a[0x5F] & 0x80) {
            a[5] = 3;
        } else {
            a[5] = 2;
            if (a[0xBE] == 0) {
                v = (H(a, 0x60) + 0x800) >> 4;
            } else {
                v = U(a, 0x60) >> 4;
            }
            a[0x2B] = v;
        }
        return 1;
    }
    return 0;
}
void func_8012A80C(u8 *a)
{
    u8 *g;
    s16 r;
    s32 x;
    s32 v;

    U(a, 0x58) += (s16)U(a, 0x44) >> 5;
    U(a, 0x64) += (s16)U(a, 0x44) >> 5;
    g = g_Tomba;
    if (g[0x147] == a[0xBE]) {
        U(g, 0x58) += __builtin_abs((s16)U(a, 0x44) >> 5);
    } else {
        U(g, 0x58) -= __builtin_abs((s16)U(a, 0x44) >> 5);
    }
    if (a[0x29] != 0) {
        func_80041A1C(a, 0);
    } else {
        func_80041A1C(a, 1);
    }
    func_80041AC0(a);
    inl_C9E0(a);
    func_8012A480(a);
    if (inl_CA80(a)) {
        g[0] = 3;
        g[4] = 2;
        g[5] = 2;
        g[6] = 0;
        H(g, 0x172) = 0x78;
        {
            s32 w;
            if (a[0xBE] == 0) {
                w = (H(a, 0x60) + 0x800) >> 4;
            } else {
                w = U(a, 0x60) >> 4;
            }
            g[0x2B] = w;
        }
    }
    U(a, 0x6A) -= 4;
    if (H(a, 0x6A) <= 0) {
        U(a, 0x6A) = 0;
        U(g, 0x2E) = U(a, 0x2E);
        U(g, 0x32) = U(a, 0x32);
        U(g, 0x36) = U(a, 0x36);
    } else {
        U(g, 0x32) = U(a, 0x32) + ((rsin(H(a, 0x64)) * H(a, 0x6A)) >> 12);
        r = (rcos(H(a, 0x64)) * H(a, 0x6A)) >> 12;
        x = (rcos(H(a, 0x56)) * r) >> 12;
        v = (rsin(H(a, 0x56)) * r) >> 12;
        U(g, 0x2E) = U(a, 0x2E) + x;
        U(g, 0x36) = U(a, 0x36) - v;
    }
    g[0x2A] = a[0x2A];
}

extern u8 g_CameraUp;
void func_8012AB58(u8 *a, s32 k)
{
    u8 *g = g_Tomba;

    if (k == 0) {
        U(a, 0x58) += (s16)U(a, 0x44) >> 5;
        if (g[0x147] == a[0xBE]) {
            U(g, 0x58) += __builtin_abs((s16)U(a, 0x44) >> 5);
        } else {
            U(g, 0x58) -= __builtin_abs((s16)U(a, 0x44) >> 5);
        }
    } else {
        U(a, 0x58) += 0x80;
        if (g[0x147] == a[0xBE]) {
            U(g, 0x58) -= 0x80;
        } else {
            U(g, 0x58) += 0x80;
        }
    }
    func_80041A1C(a, 1);
    func_80041AC0(a);
    inl_C9E0(a);
    {
        s16 t;
        if (k == 0) {
            t = U(a, 0x4A) + 0x280;
        } else {
            t = U(a, 0x4A) + 0x180;
        }
        H(a, 0x4A) = t;
        if (t > 0x3E00) {
            H(a, 0x4A) = 0x3E00;
        }
    }
    W(a, 0x30) += H(a, 0x4A) << 8;
    if (k == 0) {
        U(a, 0x44) += 0x40;
    } else if (H(a, 0x4A) > 0) {
        U(a, 0x44) += 0x40;
        if (H(a, 0x44) > 0xA00) {
            H(a, 0x44) = 0xA00;
        }
    } else {
        g[0x145] = 1;
        goto skip;
    }
    if (H(a, 0x4A) > 0) {
        g_CameraUp = 0;
        a[0xBF] = 2;
        g[0x145] = 2;
        if (a[0x29] == 0) {
            if ((a[0x29] = f_ProbeActorTerrainAlongFacing(a, 0, (s16)(U(a, 0x86) - U(a, 0x84)))) != 0) {
                a[0x29] &= 1;
                if ((g_GroundFlags_s16 & 0x8000) && (*(u16 *)&g_GroundFlags_s16 & 0xF00) == 0x700) {
                    a[0x5F] = 0xFF;
                }
                if (a[0x29] != 0) {
                    a[0xBF] = 0;
                    a[0x5F] = a[0xBE] + 2;
                    a[0x29] |= 0x80;
                    f_ApplyTerrainProfileOrientationToActor(a);
                    U(a, 0x62) = g_GroundPitch_u16;
                }
            }
        } else {
            a[0xBF] = 0;
            if (k == 0) {
                a[5]++;
            } else {
                a[0x5F] = a[0xBE] + 2;
            }
        }
    } else {
        g[0x145] = 1;
    }
skip:
    if (inl_CA80(a)) {
        g[0] = 3;
        g[4] = 2;
        g[5] = 2;
        g[0x145] = 0;
        g[6] = 0;
        H(g, 0x172) = 0x78;
        {
            s32 w;
            if (a[0xBE] == 0) {
                w = (H(a, 0x60) + 0x800) >> 4;
            } else {
                w = U(a, 0x60) >> 4;
            }
            g[0x2B] = w;
        }
    }
    U(g, 0x2E) = U(a, 0x2E);
    U(g, 0x32) = U(a, 0x32);
    U(g, 0x36) = U(a, 0x36);
    g[0x2A] = a[0x2A];
}

typedef struct { s16 p0, x, p4, y, p8, z; } HV;
typedef struct { u8 pad[0x6C]; u16 f6C; } A6C;
typedef struct { u8 pad[0x44]; u16 f44; } A44;
u8 func_8012A480(u8 *a);
extern u16 D_800E7F00;
#define F6C (((A6C *)a)->f6C)
extern u8 D_80141AB4[];
extern u8 D_80141ABC[];
/* func_8012CA80, inlined */
static inline s32 inl_CA80_af9c(u8 *a)
{
    u8 f = a[0x5F];
    s32 v;

    if ((f & 0x80) || (f != 0 && (f & 1) == a[0xBE])) {
        a[0] = 2;
        a[4] = 2;
        a[6] = 0;
        if (a[0x5F] & 0x80) {
            a[5] = 3;
        } else {
            a[5] = 2;
            if (a[0xBE] == 0) {
                a[0x2B] = (H(a, 0x60) + 0x800) >> 4;
            } else {
                a[0x2B] = U(a, 0x60) >> 4;
            }
        }
        return 1;
    }
    return 0;
}
/* func_8012C8AC, inlined */
static inline void inl_C8AC(u8 *a, s32 k)
{
    HV v;

    if (k != 0) {
        s32 m;
        if (__builtin_abs(*(s16 *)(a + 0x44)) > 0x1800) {
            m = g_FrameCounter_u16 & 3;
        } else {
            m = g_FrameCounter_u16 & 0xF;
        }
        if (m != 0) {
            return;
        }
    }
    v.x = *(s16 *)(a + 0x2E);
    v.y = *(s16 *)(a + 0x32) + 0x50;
    v.z = *(s16 *)(a + 0x36);
    f_SpawnTransientEffectAtFixedPosition(0x502, &v, -0x32);
}
void func_8012AF9C(u8 *a)
{
    u8 *g = g_Tomba;

    switch (a[5]) {
    case 0:
        if (a[0x5E] & 8) {
            a[5] = 1;
            a[6] = 0;
            H(a, 0x42) = 0;
            U(a, 0x6A) = U(g, 0x80) + U(a, 0x80);
            break;
        }
        if (a[3] == 2) {
            if (H(a, 0x40) == 0) {
                f_SetActorPartModel(*(s32 *)(a + 0xC0), 0xC, D_80141AB4[D_80141ABC[H(a, 0xE)]]);
                U(a, 0xE) = (U(a, 0xE) + 1) & 0xF;
                if (U(a, 0xE) == 0) {
                    U(a, 0x40) = (rand() & 0x3F) + 0xA;
                }
            } else {
                U(a, 0x40) = U(a, 0x40) - 1;
            }
            if (!(H(g, 0x17E) & 0x8200) && f_TestActorCylinderOverlapWithRadius(g, a, 0x384) != 0 && H(a, 0x36) + 0x190 < g_TombaZ) {
                a[3] = 3;
                H(a, 0x44) = 0x1500;
                a[0x46] = 1;
                a[0xBE] = 0;
                f_SetActorPartModel(*(s32 *)(a + 0xC0), 0xC, D_80141AB4[0]);
                break;
            }
        }
        if (a[6] == 0) {
            if (((s32 (*)())func_8012A480)(a) != 0) {
                a[6] = 1;
            }
        }
        inl_CA80_af9c(a);
        break;
    case 1:
        if (a[6] == 0) {
            ((A44 *)a)->f44 = ((A44 *)g)->f44;
            U(a, 0x58) += (s16)((A44 *)g)->f44 >> 5;
            func_80041A1C(a, 0);
            func_80041AC0(a);
            inl_C8AC(a, 1);
            inl_C9E0(a);
            func_8012A480(a);
            if (inl_CA80_af9c(a)) {
                break;
            }
            U(a, 0x42)++;
            if (H(a, 0x42) >= 0x1F) {
                H(a, 0x42) = 0;
                a[6]++;
                U(a, 0x6A) = U(g, 0x80) + U(a, 0x80);
                g[0] = 6;
                g[5] = 0x18;
                g[6] = 0xA;
                g[7] = 0;
                if (H(a, 0x44) < 0) {
                    a[0xBE] = 1;
                    H(a, 0x64) = 0;
                } else {
                    a[0xBE] = 0;
                    H(a, 0x64) = 0x800;
                }
            } else if (!(a[0x5E] & 8)) {
                H(a, 0x42) = 0;
                a[5] = 3;
                if (H(a, 0x44) < 0) {
                    a[0xBE] = 1;
                } else {
                    a[0xBE] = 0;
                }
            }
        } else {
            U(a, 0x42)++;
            if (H(a, 0x42) >= 0x10) {
                a[6] = 0;
                a[5]++;
            } else if (f_IsJumpButtonPressed() != 0) {
                g_Tomba[0] = 1;
                g[5] = 2;
                g[6] = 0;
                g[7] = 0;
                a[5] = 3;
                a[6] = 0;
            }
            func_8012A598(a);
            inl_C8AC(a, 1);
            func_8012A80C(a);
        }
        break;
    case 2:
        {
        s32 t;
        s32 w;
        s32 x;
        s32 t2;
        func_8012A598(a);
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
        func_8012A80C(a);
        }
        break;
    case 3:
        {
        s16 d = __builtin_abs(H(a, 0x44)) - 0x100;
        if (d <= 0) {
            d = 0;
        }
        if (a[0xBE] == 0) {
            H(a, 0x44) = d;
        } else {
            H(a, 0x44) = -d;
        }
        U(a, 0x58) += (s16)U(a, 0x44) >> 5;
        func_80041A1C(a, 0);
        func_80041AC0(a);
        inl_C8AC(a, 1);
        inl_C9E0(a);
        func_8012A480(a);
        if (inl_CA80_af9c(a)) {
            break;
        }
        if (H(a, 0x44) == 0) {
            a[5] = 0;
            a[6] = 0;
        }
        }
        break;
    }
}

#define F6C (((A6C *)a)->f6C)
/* func_8012CA80, inlined */
static inline s32 inl_CA80_92e2(u8 *a)
{
    u8 f = a[0x5F];
    s32 v;

    if ((f & 0x80) || (f != 0 && (f & 1) == a[0xBE])) {
        a[0] = 2;
        a[4] = 2;
        a[6] = 0;
        if (a[0x5F] & 0x80) {
            a[5] = 3;
        } else {
            a[5] = 2;
            if (a[0xBE] == 0) {
                a[0x2B] = (H(a, 0x60) + 0x800) >> 4;
            } else {
                a[0x2B] = U(a, 0x60) >> 4;
            }
        }
        return 1;
    }
    return 0;
}
void func_8012B8B4(u8 *a)
{
    if (a[5] == 0) {
        U(a, 0x6A) = D_800E7F00 + U(a, 0x80);
        U(a, 0x44) += U(a, 0x62);
        if (a[0xBE] == 0) {
            U(a, 0x44) += 0x40;
            if (H(a, 0x44) < 0x1000) {
                H(a, 0x44) = 0x1000;
            }
        } else {
            U(a, 0x44) -= 0x40;
            if (H(a, 0x44) > -0x1000) {
                H(a, 0x44) = -0x1000;
            }
        }
        U(a, 0x58) += (s16)U(a, 0x44) >> 5;
        if (a[0x29] != 0) {
            func_80041A1C(a, 0);
        } else {
            func_80041A1C(a, 1);
        }
        func_80041AC0(a);
        inl_C9E0(a);
        func_8012A480(a);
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
        func_8012A598(a);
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
        func_8012A80C(a);
    }
}

extern u8 D_80141AB4_u8;
extern u8 D_80141AB6;
#define BC_KICK(K) \
    a[5]++; \
    H(a, 0x4A) = U(a, 0x44) - (K); \
    U(a, 0x44) += (K); \
    if (H(a, 0x44) >= 0) { \
        H(a, 0x44) = 0; \
    } \
    H(a, 0x62) = 0; \
    a[0xBF] = 1;
/* func_8012CA80, inlined */
static inline s32 BcHit(u8 *a)
{
    u8 f = a[0x5F];

    if ((f & 0x80) || (f != 0 && (f & 1) == a[0xBE])) {
        a[0] = 2;
        a[4] = 2;
        a[6] = 0;
        if (a[0x5F] & 0x80) {
            a[5] = 3;
        } else {
            a[5] = 2;
            if (a[0xBE] == 0) {
                a[0x2B] = (H(a, 0x60) + 0x800) >> 4;
            } else {
                a[0x2B] = U(a, 0x60) >> 4;
            }
        }
        return 1;
    }
    return 0;
}
void func_8012BC40(u8 *a)
{
    u8 *g = g_Tomba;
    s16 sv[6];
    u8 *p;
    s32 t;
    s32 d;

    switch (a[4]) {
    case 0:
        if (g_PurifiedAreas & 0x10) {
            if (a[3] != 0) {
                p = f_AllocateActorRecordByType(3, 2, 0);
                if (p != 0) {
                    W(p, 0x1C) = (s32)func_80124394;
                    p[2] = 0xD;
                    p[3] = 0;
                    p[0x46] = 1;
                    H(p, 0x2E) = U(a, 0x2E);
                    H(p, 0x32) = U(a, 0x32);
                    H(p, 0x36) = U(a, 0x36);
                    W(p, 0x10) = 0;
                    W(p, 0x14) = 0;
                    H(p, 0x54) = 0;
                    H(p, 0x56) = 0;
                    H(p, 0x58) = 0;
                }
            }
            a[4] = 3;
            break;
        }
        H(a, 0x80) = 0x64;
        H(a, 0x82) = 0xC8;
        H(a, 0x84) = 0x80;
        H(a, 0x44) = 0;
        a[0x46] = 0;
        H(a, 0x86) = 0x100;
        switch (a[3]) {
        case 0:
            if (f_InitializeSinglePartActorModel(a, 0xC, D_80141AB7) != 0) {
                return;
            }
            a[0x2A] = 0;
            f_PlaceActorOnTerrainSurface(a, H(a, 0x86) - H(a, 0x84), 0, 0);
            break;
        case 1:
            if (f_InitializeSinglePartActorModel(a, 0xC, D_80141AB6) != 0) {
                return;
            }
            a[0x2A] = 0;
            f_PlaceActorOnTerrainSurface(a, H(a, 0x86) - H(a, 0x84), 0, 0);
            break;
        case 2:
            if (f_InitializeSinglePartActorModel(a, 0xC, D_80141AB4_u8) != 0) {
                return;
            }
            a[0x2A] = 0;
            f_PlaceActorOnTerrainSurface(a, H(a, 0x86) - H(a, 0x84), 0, 0);
            H(a, 0x40) = (rand() & 0x1F) + 0x1E;
            H(a, 0xE) = 0;
            break;
        case 3:
            if (f_InitializeSinglePartActorModel(a, 0xC, D_80141AB4_u8) != 0) {
                return;
            }
            if (a[0xBE] == 0) {
                H(a, 0x44) = 0x1500;
            } else {
                H(a, 0x44) = -0x1500;
            }
            a[0x46] = 1;
            break;
        case 4:
            if (f_InitializeSinglePartActorModel(a, 0xC, D_80141AB7) != 0) {
                return;
            }
            H(a, 0x42) = 0x1E;
            break;
        }
        a[0] = 1;
        a[4]++;
        a[0x29] = 0;
        a[0x5F] = 0;
        a[0x2B] = 0;
        a[0x5E] = 0;
        a[0xBF] = 0;
        H(a, 0x58) = 0;
        H(a, 0x62) = 0;
        H(a, 0x64) = 0;
        H(a, 0x66) = 0;
        H(a, 0x68) = 0;
        H(a, 0x6C) = 0;
        if (a[3] != 4) {
            H(a, 0x6A) = U(g, 0x80) + U(a, 0x80);
        }
        break;
    case 1:
        a[1] = 0;
        switch (a[3]) {
        case 0 ... 2:
            func_8012AF9C(a);
            break;
        case 3:
            func_8012B8B4(a);
            break;
        case 4:
            a[1] = 1;
            switch (a[5]) {
            case 0:
                if (H(a, 0x42) == 0) {
                    if ((g_FrameCounter_u16 % 20) == 0) {
                        f_PlaySoundEffect(0x86, 0, 0);
                    }
                    if (H(a, 0x36) < 0x3840) {
                        func_8012A714(a, 2);
                    } else {
                        func_8012A714(a, 0);
                    }
                    func_8012A80C(a);
                    if (a[0x29] != 0) {
                        t = H(a, 0x44);
                        if (t < 0) {
                            t = -t;
                        }
                        if (t > 0x1800) {
                            t = g_FrameCounter_u16 & 3;
                        } else {
                            t = g_FrameCounter_u16 & 0xF;
                        }
                        if (t == 0) {
                            sv[1] = U(a, 0x2E);
                            sv[3] = U(a, 0x32) + 0x50;
                            sv[5] = U(a, 0x36);
                            f_SpawnTransientEffectAtFixedPosition(0x502, sv, -0x32);
                        }
                    }
                    if (BcHit(a)) {
                        g[0] = 3;
                        g[4] = 2;
                        g[5] = 2;
                        g[6] = 0;
                        H(g, 0x172) = 0x78;
                        if (a[0xBE] == 0) {
                            g[0x2B] = (H(a, 0x60) + 0x800) >> 4;
                        } else {
                            g[0x2B] = U(a, 0x60) >> 4;
                        }
                    } else if (a[0] == 1) {
                        if (H(a, 0x36) < 0x2B5C) {
                            BC_KICK(0x2000)
                        } else {
                            t = H(a, 0x44);
                            if (t < 0) {
                                t = -t;
                            }
                            if (t >= 0x2E00 && (u16)(U(a, 0x36) - 0x2EE1) < 0x9C && H(a, 0x62) >= 0x100) {
                                BC_KICK(0x1000)
                            }
                        }
                    }
                } else {
                    U(a, 0x42)--;
                    func_8012A480(a);
                }
                break;
            case 1:
                func_8012A714(a, 3);
                func_8012AB58(a, 0);
                break;
            case 2:
                g_CameraUp = 1;
                a[0xBF] = 1;
                g_CameraState_u8Array[3]++;
                H(a, 0x4A) = -0x7800;
                a[0xBE] = 1;
                H(a, 0x44) = 0;
                a[5]++;
                sv[1] = U(a, 0x2E);
                sv[3] = U(a, 0x32) + 0x50;
                sv[5] = U(a, 0x36);
                f_SpawnTransientEffectAtFixedPosition(0x502, sv, -0x32);
                break;
            case 3:
                func_8012AB58(a, 1);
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
        switch (a[5]) {
        case 1:
            H(a, 0x56) = U(a, 0x60);
            switch (a[6]) {
            case 0:
                a[0] = 6;
                d = H(a, 0x32);
                H(a, 0x58) = 0;
                H(a, 0x64) = 0xC00;
                a[6]++;
                H(a, 0x6A) = __builtin_abs(H(g, 0x32) - d);
                if (H(g, 0x44) == 0) {
                    if (g[0x147] == 0) {
                        H(a, 0x44) = 0x200;
                    } else {
                        H(a, 0x44) = -0x200;
                    }
                } else if (H(g, 0x44) > 0) {
                    H(a, 0x44) = 0x200;
                } else {
                    H(a, 0x44) = -0x200;
                }
                if (H(a, 0x44) > 0) {
                    a[0xBE] = 0;
                } else {
                    a[0xBE] = 1;
                }
                H(a, 0x42) = 0;
            case 1:
                if (H(a, 0x42)++ >= 0x10) {
                    a[0] = 1;
                    a[4] = 1;
                    a[5] = 2;
                    a[6] = 0;
                    g[0] = 6;
                    g[5] = 0x18;
                    g[6] = 0xB;
                    g[7] = 0;
                    g[0x144] = 0;
                    g[0x78] = 0;
                    f_SetTombaAnimationIfChanged(g, 2, 4);
                }
                func_8012A598(a);
                func_8012A80C(a);
                if ((g_FrameCounter_u16 % 20) == 0) {
                    f_PlaySoundEffect(0x86, 0, 0);
                }
                break;
            case 2:
                break;
            }
            break;
        case 11:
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
            switch (a[6]) {
            case 0:
                a[0xBE] = f_TestWrappedAngleSide(a[0x2B] << 4, H(a, 0x60), 0);
                a[6]++;
                sv[1] = U(a, 0x2E);
                sv[3] = U(a, 0x32);
                sv[5] = U(a, 0x36);
                f_SpawnTransientEffectAtFixedPosition(0x506, sv, -0x32);
                if (a[5] != 3 && (a[3] & 3)) {
                    if (a[5] == 2) {
                        func_80127D70(a, a[0xBE], 1);
                    } else {
                        func_80127D70(a, a[0xBE], 0);
                    }
                    f_PlaySoundEffect(0x84, 0, 0);
                } else {
                    f_PlaySoundEffect(0x87, 0, 0);
                }
            case 1:
                U(W(a, 0xC0), 0x3A) -= 0x100;
                if (U(W(a, 0xC0), 0x3A) <= 0x100) {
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

s32 func_8012C658(u8 *a)
{
    u8 *q = a + 0x60;
    u8 *p = f_AllocateActorRecordByType(1, 2, 0);

    if (p == 0) {
        return 0;
    }
        *(void **)(p + 0x1C) = func_8012BC40;
        p[2] = 0x1B;
        p[3] = 3;
        *(s16 *)(p + 0x2E) = *(s16 *)(a + 0x2E);
        *(s16 *)(p + 0x32) = *(s16 *)(a + 0x32) - 0x64;
        *(s16 *)(p + 0x36) = *(s16 *)(a + 0x36);
        p[0x2A] = a[0x2A];
        *(s16 *)(p + 0x60) = *(s16 *)(a + 0x60);
        *(s16 *)(p + 0x56) = *(s16 *)(a + 0x60);
        p[0xBE] = q[2] & 1;
        f_SpawnTransientEffectAtFixedPosition(0x506, a + 0x2C, -0x32);
    return 1;
}

s32 func_8012C724(u8 *a) {
    s16 t;
    u8 *p = f_AllocateActorRecordByType(1, 2, 0);

    if (p == NULL) {
        return 0;
    }
    M2C_FIELD(p, void **, 0x1C) = func_8012BC40;
    p[0x2] = 27;
    p[0x3] = 4;
    M2C_FIELD(p, s16 *, 0x2E) = M2C_FIELD(a, u16 *, 0x2E);
    M2C_FIELD(p, s16 *, 0x32) = M2C_FIELD(a, u16 *, 0x32);
    M2C_FIELD(p, s16 *, 0x36) = M2C_FIELD(a, u16 *, 0x36);
    p[0x2A] = a[0x2A];
    t = M2C_FIELD(a, s16 *, 0x140);
    M2C_FIELD(p, s16 *, 0x6A) = 0;
    M2C_FIELD(p, s16 *, 0x56) = M2C_FIELD(p, s16 *, 0x60) = t;
    p[0xBE] = a[0x147];
    return 1;
}

typedef struct { s16 a, x, pad, y, pad2, z; } V6;
void func_8012C7CC(u8 *a) {
    s16 v[8];
    switch (a[6]) {
    case 0:
        a[0x46] &= 1;
        a[6]++;
        v[1] = *(u16 *)(a + 0x2E);
        v[3] = *(u16 *)(a + 0x32);
        v[5] = *(u16 *)(a + 0x36);
        f_SpawnTransientEffectAtFixedPosition(0x506, v, -0x32);
        if ((a[3] & 0x7F) == 0xB) {
            func_80127D70(a, 1 - a[0x46], 0);
        }
    case 1:
        *(u16 *)(*(u8 **)(a + 0xC0) + 0x3A) -= 0x100;
        if (*(u16 *)(*(u8 **)(a + 0xC0) + 0x3A) <= 0x100) {
            a[4] = 3;
        }
        break;
    }
}

void func_8012C8AC(u8 *a, s32 k)
{
    HV v;

    if (k != 0) {
        s32 m;
        if (abs(*(s16 *)(a + 0x44)) > 0x1800) {
            m = g_FrameCounter_u16 & 3;
        } else {
            m = g_FrameCounter_u16 & 0xF;
        }
        if (m != 0) {
            return;
        }
    }
    v.x = *(s16 *)(a + 0x2E);
    v.y = *(s16 *)(a + 0x32) + 0x50;
    v.z = *(s16 *)(a + 0x36);
    f_SpawnTransientEffectAtFixedPosition(0x502, &v, -0x32);
}

void func_8012C934(u8 *a, s32 k)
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

u8 func_8012C9E0(u8 *a)
{
    if (a[0x5F] == 0) {
        s16 v;
        if (*(s16 *)(a + 0x44) >= 0) {
            v = *(s16 *)(a + 0x80);
        } else {
            v = -*(s16 *)(a + 0x80);
        }
        if (f_ResolveActorRadialTerrainContact(a, (s16)v, (s16)(*(s16 *)(a + 0x86) - *(s16 *)(a + 0x84) - 0x18), (s16)*(s16 *)(a + 0x60)) != 0) {
            a[0x5F] = a[0xBE] + 2;
        }
    }
    return a[0x5F];
}

s32 func_8012CA80(void *arg0) {
    s32 var_v0;
    u8 temp_a1;

    temp_a1 = M2C_FIELD(arg0, u8 *, 0x5F);
    if ((temp_a1 & 0x80) || ((temp_a1 != 0) && ((temp_a1 & 1) == M2C_FIELD(arg0, u8 *, 0xBE)))) {
        M2C_FIELD(arg0, s8 *, 0) = 2;
        M2C_FIELD(arg0, s8 *, 4) = 2;
        M2C_FIELD(arg0, s8 *, 6) = 0;
        if (M2C_FIELD(arg0, u8 *, 0x5F) & 0x80) {
            M2C_FIELD(arg0, s8 *, 5) = 3;
        } else {
            M2C_FIELD(arg0, s8 *, 5) = 2;
            if (M2C_FIELD(arg0, u8 *, 0xBE) == 0) {
                var_v0 = (s32) (M2C_FIELD(arg0, s16 *, 0x60) + 0x800) >> 4;
            } else {
                var_v0 = (s32) ((u16) M2C_FIELD(arg0, s16 *, 0x60) >> 4);
            }
            M2C_FIELD(arg0, s8 *, 0x2B) = (s8) var_v0;
        }
        return 1;
    }
    return 0;
}

typedef struct { u8 pad[0x6C]; s16 h6C; } TS6C;
void func_8012CB18(u8 *a) {
    s32 v;
    s16 lo;
    s32 b;
    s16 w;

    v = U(a, 0x6C) + 1;
    H(a, 0x6C) = v;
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
            H(a, 0x6C) = (w + 0x100) & -0x100;
            if (H(a, 0x6C) >= 0x500) {
                a[0x5F] = a[0xBE] + 2;
            }
        } else {
            H(a, 0x6C) = 0;
        }
    }
}

extern u8 D_801415BC[];
extern u8 D_80141B0C[];
extern u8 D_80141B00[];
void func_8012F1E4(void *arg0);
void func_8012CBD4(u8 *a)
{
    u8 *g;

    switch (a[4]) {
    case 0:
        g = g_FileTable;
        if (f_InitializeMultiPartActorModel(a, 0x10, *(s32 *)(g + 0x50), D_801415BC) != 0) {
            break;
        }
        *(s32 *)(a + 0x3C) = *(s32 *)(g + 0x58);
        a[0xB] = 0xF;
        func_8012F41C(a, 1, 0);
        func_8012CF08(a);
        *(s16 *)(a + 0x64) = 0xC8;
        *(s16 *)(a + 0x66) = 0x5A;
        *(s16 *)(a + 0x74) = 3;
        *(s16 *)(a + 0x76) = 4;
        a[4]++;
        break;
    case 1:
        ((void (*)())func_80121C70)(a);
        if (a[0x2B] != 0) {
            a[0x2B]--;
        } else {
            if (g_UsingItem != 0 || g_ScriptedInteractionMode_u8 != 0) {
                break;
            }
            *(s16 *)(a + 0x7C) = f_AdvanceActorSkeletalAnimation(a);
            *(s16 *)(a + 0x4E) = (*(s16 *)(a + 0x4E) + D_80141B0C[*(s16 *)(a + 0x7A)]) & 0xFFF;
            if (*(s16 *)(a + 0x7C) == 1) {
                *(s16 *)(a + 0x4E) = 0;
            }
            switch (a[5]) {
            case 0:
                func_8012D05C(a);
                break;
            case 1:
                func_8012D1A0(a);
                break;
            case 2:
                func_8012D424(a);
                break;
            case 3:
                func_8012D844(a);
                break;
            case 4:
                func_8012DA04(a);
                break;
            }
            a[0x29] = 0;
            a[0x5F] = 0;
            if (a[1] != 0 && D_80141B00[*(s16 *)(a + 0x7A)] != 0 && *(u16 *)(*(u8 **)(a + 0x38) + 4) == 1) {
                f_PlaySoundEffect(0x8F, 0, 0);
            }
        }
        if (a[1] != 0) {
            f_UpdateActorScaledOffsetModelTransforms(a);
        }
        break;
    case 2:
        f_TestAndQueueActorForRender(a);
        switch (a[5]) {
        case 0:
        case 4:
        case 5:
        case 6:
            if (g_UsingItem == 0 && g_ScriptedInteractionMode_u8 == 0) {
                func_8012E0A8(a);
            }
            break;
        case 1:
            func_8012F1E4(a);
            break;
        case 11:
            if (f_SpawnIceCandyPickup(a, 0, 0) != 0) {
                a[4] = 3;
                return;
            }
            a[5] = 2;
        case 2:
        case 7:
        case 8:
            func_8012E6A4(a);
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

extern u16 D_80141ACC[][3];
extern u8 D_800BF9C8;
void func_8012CF08(u8 *a) {
    a[0] = 1;
    a[0x2B] = 0;
    a[0x29] = 0;
    a[0x5F] = 0;
    func_8012F690(a, 0x3C, 0x28, 0x3C);
    UH(a, 0x2E) = D_80141ACC[a[3]][0];
    UH(a, 0x32) = D_80141ACC[a[3]][1];
    UH(a, 0x36) = D_80141ACC[a[3]][2];
    f_ResolveActorAreaPlanePosition(a);
    f_ApplyAreaPlaneDirectionToActor(a);
    H(a, 0x54) = 0;
    H(a, 0x58) = 0;
    a[0x5E] = 0;
    H(a, 0x4E) = 0;
    if (a[2] == 0x1C) {
        s32 x = g_GroundYaw_u16;

        a[0xBE] = 1;
        UH(a, 0x56) = (x + 0x800) & 0xFFF;
    } else {
        s32 x = g_GroundYaw_u16;

        a[0xBE] = 0;
        UH(a, 0x56) = x & 0xFFF;
    }
    UH(a, 0x6C) = UH(a, 0x56);
    if (a[2] == 0x1C && D_800BF9C8 == 0) {
        UH(a, 0x32) -= 0x13C;
        UH(a, 0x70) = UH(a, 0x32) - 0xF0;
    } else {
        UH(a, 0x70) = UH(a, 0x32) - 0x190;
    }
    H(a, 0x6A) = 0;
    H(a, 0x7E) = 0;
}

void func_8012F41C(u8 *a, s32 anim, s32 blend);
void func_8012F298(void *arg0);
void func_8012D05C(u8 *a)
{
    s32 v;

    f_ResolveActorAreaPlanePosition(a);
    f_ResolveActorFacingTerrainContact(a, *(s16 *)(a + 0x64), 0);
    *(s16 *)(a + 0x32) += *(u16 *)(a + 0x4A);
    if (a[0x29] == 0 && f_ProbeActorTerrainAlongFacing(a, 0, *(s16 *)(a + 0x66)) == 0) {
        func_8012F41C(a, 0, 0);
        a[5] = 1;
        a[6] = 0;
        *(s16 *)(a + 0x72) = 0;
        return;
    }
    switch (a[6]) {
    case 0:
        func_8012F298(a);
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

void func_8012D1A0(u8 *a) {
    func_8012F054(a);
    switch (a[6]) {
    case 0:
        if (a[2] == 0x1C && D_800BF9C8 == 0) {
            H(a, 0x40) = 0xF0;
        } else {
            H(a, 0x40) = 0x190;
        }
        H(a, 0x4A) = -0x100;
        H(a, 0x44) = 0x600;
        H(a, 0x70) = UH(a, 0x32) - UH(a, 0x40);
        a[7] = 0;
        a[6]++;
        break;
    case 1:
        f_ResolveActorAreaPlanePosition(a);
        if ((s16)func_8012EAF4(a, 0x1400) != 0) {
            if (H(a, 0x72) != 0) {
                H(a, 0x40) = 0xF;
                a[5] = 4;
                a[6] = 0;
                a[7] = 0;
            } else {
                func_8012F41C(a, 0xA, 8);
                H(a, 0x40) = 0x1E;
                H(a, 0x42) = 1;
                a[6]++;
            }
        }
        break;
    case 2:
        if (--H(a, 0x40) == 0) {
            if ((s16)func_8012E87C(a, 0) != 0) {
                H(a, 0x40) = 0xF;
                a[5] = 4;
                a[6] = 0;
                a[7] = 0;
            } else if ((rand() & 0xF) >= 6) {
                a[5] = 2;
                a[6] = 0;
            } else if (H(a, 0x42) != 0) {
                H(a, 0x40) = 0x3C;
                UH(a, 0x42)--;
                break;
            } else {
                H(a, 0x40) = 0x1E;
                if (a[2] == 0x1C) {
                    a[6]++;
                } else {
                    a[6] = 4;
                }
            }
            func_8012F41C(a, 0, 4);
        }
        break;
    case 3:
        if (--H(a, 0x40) == 0) {
            a[5] = 3;
            a[6] = 0;
        }
        break;
    case 4:
        if (--H(a, 0x40) == 0) {
            if ((s16)func_8012E87C(a, 1) != 0) {
                a[5] = 3;
                a[6] = 0;
            } else {
                func_8012F41C(a, 0xA, 8);
                H(a, 0x40) = 0x1E;
                H(a, 0x42) = 1;
                a[6] = 2;
            }
        }
        break;
    }
}

typedef struct { s16 f0; u16 f2; s16 f4; } T6;
extern T6 D_80141AE0[];
s32 func_8012F734();
void func_8012F41C(u8 *a, s32 anim, s32 blend);
void func_8012F054(void *arg0);
s32 func_8012F32C(u8 *a);
s32 func_8012F4FC();
s32 func_8012E87C();
static inline void d424_next(u8 *b)
{
    H(b, 0x40) = 0x1E;
    b[6]++;
    func_8012F41C(b, 0xA, 8);
}
void func_8012D424(u8 *a)
{
    s16 dx;
    s16 dz;
    s32 f;

    if (a[2] != 0x1C && func_8012F734() != 0) {
        a[0x2A] = 0x11;
        func_8012CF08(a);
        H(a, 0x6E) = 0;
        func_8012F41C(a, 1, 8);
        H(a, 0x40) = 0x1E;
        H(a, 0x4A) = 8;
        H(a, 0x42) = 0;
        a[5] = 0;
        a[6] = 1;
        H(a, 0x72) = 0;
        return;
    }
    func_8012F054(a);
    f_ResolveActorAreaPlanePosition(a);
    f_ApplyAreaPlaneDirectionToActor(a);
    H(a, 0x60) = g_GroundYaw;
    switch (a[6]) {
    case 0:
        if (H(a, 0x6E) != 0) {
            s32 x0 = (u16)D_80141AE0[a[3]].f0;
            s32 z0 = (u16)D_80141AE0[a[3]].f4;
            dx = x0 - UH(a, 0x2E);
            dz = z0 - UH(a, 0x36);
            if (f_TestWrappedAngleSide((s16)-ratan2(dz, dx), g_GroundYaw, 1) != 0) {
                H(a, 0x6C) = g_GroundYaw & 0xFFF;
            } else {
                H(a, 0x6C) = (g_GroundYaw + 0x800) & 0xFFF;
            }
            H(a, 0x40) = SquareRoot0(dx * dx + dz * dz);
        } else {
            if (rand() & 1) {
                H(a, 0x40) = 0x140;
            } else {
                H(a, 0x40) = 0x280;
            }
            if (a[2] == 0x1C || (rand() & 1)) {
                H(a, 0x6C) = UH(a, 0x56) & 0xFFF;
            } else {
                H(a, 0x6C) = (UH(a, 0x56) + 0x800) & 0xFFF;
            }
        }
        H(a, 0x42) = 0xC;
        a[7] = 0;
        a[6]++;
        break;
    case 1:
        dx = ((s16 (*)())func_8012F32C)(a);
        if (dx == 0) {
            break;
        }
        if (dx & 1) {
            a[0xBE] ^= 1;
        }
        if (a[0xBE] != 0) {
            H(a, 0x44) = -0xC00;
        } else {
            H(a, 0x44) = 0xC00;
        }
        a[7] = 0;
        a[6]++;
        break;
    case 2:
        if (a[0xBE] != 0) {
            f = (u16)g_GroundYaw + 0x800;
        } else {
            f = (u16)g_GroundYaw;
        }
        do { H(a, 0x56) = f & 0xFFF; } while (0);
        func_8012F4FC(a, 1);
        UH(a, 0x40) -= UH(a, 0x42);
        if (H(a, 0x40) < 0 || f_ResolveActorFacingTerrainContact(a, H(a, 0x64), 0) != 0) {
            if (H(a, 0x6E) != 0 && a[2] == 0x1C) {
                H(a, 0x6E) = 0;
                if (a[0xBE] == 0) {
                    a[6] = 4;
                    a[7] = 0;
                    UH(a, 0x6C) = UH(a, 0x56) - 0x800;
                } else {
                    a[5] = 3;
                    a[6] = 0;
                }
            } else {
                d424_next(a);
            }
        }
        break;
    case 3:
        if (--H(a, 0x40) != 0) {
            break;
        }
        func_8012F41C(a, 0, 4);
        if ((s16)func_8012E87C(a, 0) != 0) {
            H(a, 0x40) = 0xF;
            a[5] = 4;
            a[6] = 0;
            a[7] = 0;
        } else {
            a[6] = 0;
            UH(a, 0x6E) ^= 1;
        }
        break;
    case 4:
        if ((s16)func_8012F32C(a) != 0) {
            a[5] = 3;
            a[6] = 0;
            a[0xBE] ^= 1;
        }
        break;
    }
}

void func_8012D844(u8 *a) {
    s32 r;
    func_8012F054(a);
    switch (a[6]) {
    case 0:
        func_8012F41C(a, 8, 4);
        if (H(a, 0x6E) != 0) {
            UH(a, 0x70) = D_80141AE0[a[3]].f2 - 0x190;
            UH(a, 0x40) = UH(a, 0x70) - UH(a, 0x32);
        } else {
            UH(a, 0x40) = D_80141AE0[a[3]].f2 - UH(a, 0x32);
        }
        H(a, 0x4A) = 0x100;
        H(a, 0x44) = 0x600;
        a[7] = 0;
        a[6]++;
        break;
    case 1:
        f_ResolveActorAreaPlanePosition(a);
        r = (s16)func_8012EAF4(a, 0x1400);
        if (r == 1) {
            H(a, 0x6E) = 0;
            func_8012F41C(a, 1, 8);
            H(a, 0x40) = 0x1E;
            H(a, 0x42) = 0;
            H(a, 0x4A) = 8;
            a[5] = 0;
            a[6] = 1;
            H(a, 0x72) = 0;
        } else if (r == 2) {
            if (H(a, 0x6E) != 0) {
                H(a, 0x6E) = 0;
                func_8012F41C(a, 0xA, 8);
                H(a, 0x40) = 0x1E;
                H(a, 0x42) = 1;
                a[5] = 1;
                a[6] = 2;
            } else {
                H(a, 0x4A) = -0x100;
                H(a, 0x72) = 0;
                H(a, 0x44) = 0x600;
                a[5] = 1;
                a[6] = 1;
                a[7] = 0;
                UH(a, 0x40) = UH(a, 0x32) - UH(a, 0x70);
            }
        }
        break;
    }
}

s32 func_8012F32C(u8 *a);
void func_8012F054(void *arg0);
s32 func_8012EAF4(u8 *a, s32 lim);
s32 func_8012EC48(u8 *a);
void func_8012E9EC(u8 *a);
s32 func_8012F4FC();
void func_8012F41C(u8 *a, s32 anim, s32 blend);
s32 func_8012EE00(u8 *a);
void func_8012F56C(u8 *a);
void func_8012F690();
s32 func_8012F634(u8 *a);
void func_8012DA04(u8 *a)
{
    s32 f = 0;
    s16 t;
    s32 d;

    switch (a[6]) {
    case 0:
        f = func_8012F32C(a);
        if ((s16)f == 0) {
            break;
        }
        if (f & 1) {
            a[0xBE] ^= 1;
        }
        H(a, 0x40) = 0xF0;
        H(a, 0x4A) = -0x100;
        H(a, 0x44) = 0xC00;
        a[7] = 0;
        a[6]++;
        break;
    case 1:
        func_8012F054(a);
        f_ResolveActorAreaPlanePosition(a);
        if ((s16)func_8012EAF4(a, 0x2800) == 0) {
            break;
        }
        func_8012EC48(a);
        if (a[2] == 0x1C) {
            H(a, 0x70) = UH(a, 0x32);
        }
        a[7] = 0;
        a[6]++;
        break;
    case 2:
        func_8012F054(a);
        f = func_8012F32C(a);
        if ((s16)f == 0) {
            break;
        }
        if (f & 1) {
            a[0xBE] ^= 1;
            func_8012E9EC(a);
            a[6] = 4;
            a[7] = 0;
        } else {
            H(a, 0x42) = 0xF;
            a[6]++;
        }
        H(a, 0x44) = 0x2000;
        break;
    case 3:
        func_8012F054(a);
        if (--H(a, 0x42) != 0) {
            break;
        }
        func_8012E9EC(a);
        a[7] = 0;
        a[6]++;
        break;
    case 4:
        if (g_Tomba_appearanceFlags & 0x8200) {
            a[0x5E] = 0;
        }
        H(a, 0x44) += 0x40;
        if (H(a, 0x44) >= 0x2800) {
            H(a, 0x44) = 0x2800;
        }
        UH(a, 0x58) += UH(a, 0x52);
        if (H(a, 0x52) > 0) {
            if (H(a, 0x58) >= H(a, 0x6A)) {
                H(a, 0x58) = H(a, 0x6A);
            }
        } else if (H(a, 0x52) < 0) {
            if (H(a, 0x6A) >= H(a, 0x58)) {
                H(a, 0x58) = H(a, 0x6A);
            }
        }
        func_8012F4FC(a, 0);
        f_ResolveActorAreaPlanePosition(a);
        UH(a, 0x40) -= H(a, 0x44) >> 8;
        if (H(a, 0x40) < 0 || a[0x5E] == 2 || a[0x5F] != 0 || f_ResolveActorFacingTerrainContact(a, H(a, 0x64), 0) != 0 || f_ProbeActorTerrainAlongFacing(a, 0, H(a, 0x66)) == 1) {
            if (a[0x5E] == 2) {
                func_8012F41C(a, 8, 0);
                a[6] = 7;
                a[7] = 0;
                UH(a, 0x66) += 0x10E;
            } else {
                func_8012F41C(a, 0, 4);
                a[6]++;
            }
            if (H(a, 0x6A) > 0) {
                H(a, 0x52) = -0x80;
            } else if (H(a, 0x6A) < 0) {
                H(a, 0x52) = 0x80;
            } else {
                H(a, 0x52) = 0;
            }
        }
        break;
    case 5:
    case 7:
        H(a, 0x44) -= 0x200;
        if (H(a, 0x44) <= 0x800) {
            H(a, 0x44) = 0x800;
            f |= 1;
        }
        UH(a, 0x6A) += UH(a, 0x52);
        if (H(a, 0x52) > 0) {
            if (H(a, 0x6A) >= 0) {
                H(a, 0x6A) = 0;
                f |= 2;
            }
        } else if (H(a, 0x52) < 0) {
            if (H(a, 0x6A) <= 0) {
                H(a, 0x6A) = 0;
                f |= 2;
            }
        }
        H(a, 0x4A) = rsin(H(a, 0x6A)) >> 4;
        t = -rcos(H(a, 0x6A)) >> 8;
        H(a, 0x48) = (-rcos(H(a, 0x56)) * t) >> 8;
        H(a, 0x4C) = (rsin(H(a, 0x56)) * t) >> 8;
        if (a[0x5E] == 0) {
            H(a, 0x58) = UH(a, 0x6A);
        }
        func_8012F4FC(a, 0);
        f_ResolveActorAreaPlanePosition(a);
        f_ResolveActorFacingTerrainContact(a, H(a, 0x64), 0);
        f_ProbeActorTerrainAlongFacing(a, 0, H(a, 0x66));
        if (a[0x5E] == 2) {
            if (a[6] == 5) {
                a[6] = 7;
                a[7] = 0;
                UH(a, 0x66) += 0x10E;
            } else if (a[6] == 7) {
                switch (a[7]) {
                case 0:
                    if (func_8012EE00(a) != 0) {
                        a[7]++;
                    }
                    break;
                case 1:
                    func_8012F56C(a);
                    break;
                }
            }
        }
        if ((f & 3) != 3) {
            break;
        }
        d = UH(a, 0x32) - UH(a, 0x70);
        H(a, 0x40) = d;
        if ((s16)d >= 0) {
            H(a, 0x4A) = -0x100;
        } else {
            H(a, 0x40) = -d;
            H(a, 0x4A) = 0x100;
        }
        if (a[0x5E] != 2) {
            func_8012F41C(a, 0, 4);
            func_8012F690(a, -1, -1, 0x3C);
            a[0x5E] = 0;
        }
        a[7] = 0;
        a[6]++;
        break;
    case 8:
        if (func_8012F634(a) != 0) {
            g_Tomba[5] = 0x18;
            g_Tomba[6] = 3;
            UH(a, 0x66) -= 0x10E;
            func_8012F41C(a, 0, 4);
            func_8012F690(a, -1, -1, 0x3C);
            a[0] = 1;
            a[0x5E] = 0;
            a[6] = 6;
        } else {
            func_8012F56C(a);
        }
    case 6:
        func_8012F054(a);
        f_ResolveActorAreaPlanePosition(a);
        if ((s16)func_8012EAF4(a, 0x2800) == 0) {
            break;
        }
        if (a[0x5E] == 2) {
            g_Tomba[5] = 0x18;
            g_Tomba[6] = 2;
            func_8012F41C(a, 0, 4);
            UH(a, 0x66) -= 0x10E;
            func_8012F690(a, -1, -1, 0x3C);
            a[0x5E] = 0;
        }
        a[0] = 1;
        H(a, 0x6E) = 1;
        a[5] = 2;
        a[6] = 0;
        break;
    }
}

void func_8012F41C(u8 *a, s32 anim, s32 blend);
static inline void e0a8_aim(u8 *a)
{
    f_ApplyAreaPlaneDirectionToActor(a);
    H(a, 0x60) = g_GroundYaw_u16;
    if (f_TestWrappedAngleSide(H(a, 0x6C), H(a, 0x60), 1) != 0) {
        a[0xBE] = 0;
    } else {
        a[0xBE] = 1;
    }
    UH(a, 0x6C) &= 0xFFF;
    UH(a, 0x56) &= 0xFFF;
    if (H(a, 0x50) > 0) {
        H(a, 0x40) = UH(a, 0x6C) - UH(a, 0x56);
    } else {
        H(a, 0x40) = UH(a, 0x56) - UH(a, 0x6C);
    }
    if (H(a, 0x40) < 0) {
        H(a, 0x40) += 0x1000;
    }
}
static inline void e0a8_hop(u8 *a)
{
    func_8012F690(a, -1, 0x42, 0x5A);
    if (rand() & 1) {
        H(a, 0x50) = 0x100;
    } else {
        H(a, 0x50) = -0x100;
    }
    H(a, 0x52) = 0x80;
}
static inline void e0a8_done(u8 *a)
{
    func_8012F41C(a, 0, 8);
    a[0] = 1;
    func_8012F690(a, -1, 0x28, 0x3C);
    H(a, 0x44) = 0x1400;
    H(a, 0x4A) = -0x100;
    a[5] = 4;
    a[6] = 6;
    a[4] = 1;
    a[0xD] = 0;
    H(a, 0x78) = 0;
    a[7] = 0;
    a[0x1B] &= 0xBF;
    H(a, 0x40) = UH(a, 0x32) - UH(a, 0x70);
}
void func_8012E0A8(u8 *a)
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
            f_SpawnLinkedActorSpriteRingEffect(a, WW(a, 0xC8), -0x32, 0);
            a[0x1B] |= 0x40;
        }
        H(a, 0x42) = 0x64;
        a[6]++;
        if (H(a, 0x58) > 0) {
            H(a, 0x58) = UH(a, 0x58) & 0xFFF;
        }
        f_ResolveActorAreaPlanePosition(a);
        if (a[0x29] != 0 || f_ProbeActorTerrainAlongFacing(a, 0, (s16)(UH(a, 0x66) + 0x32)) == 1) {
            func_8012F41C(a, 5, 4);
            H(a, 0x52) = 0;
            H(a, 0x40) = 0;
            a[7] = 1;
        } else {
            func_8012F41C(a, 6, 0);
            a[7] = 0;
            e0a8_hop(a);
        }
        H(a, 0x4A) = 0x10;
        if (a[5] == 5) {
            if (a[2] == 0x1C) {
                f_SetActorRenderTint(a, 0xFF, 0, 0x77);
            } else {
                f_SetActorRenderTint(a, 0x81, 0x80, 0x80);
            }
        }
        break;
    case 1:
        UH(a, 0x58) -= 0x100;
        f_ResolveActorAreaPlanePosition(a);
        UH(a, 0x32) += UH(a, 0x4A);
        f_ResolveActorRadialTerrainContact(a, H(a, 0x64), 0, H(a, 0x60));
        switch (a[7]) {
        case 0:
            if (H(a, 0x58) < -0x400) {
                UH(a, 0x56) += UH(a, 0x50);
                if (H(a, 0x58) < -0xBFF) {
                    H(a, 0x58) = -0xC00;
                }
            }
            if (a[0x29] != 0 || f_ProbeActorTerrainAlongFacing(a, 0, H(a, 0x66)) == 1) {
                func_8012F41C(a, 5, 4);
                e0a8_aim(a);
                H(a, 0x52) = 0;
                H(a, 0x40) = H(a, 0x40) >> 8;
                UH(a, 0x58) &= 0xFFF;
                a[7]++;
            }
            if (--H(a, 0x42) == 0) {
                e0a8_aim(a);
                a[7] = 2;
                H(a, 0x40) = H(a, 0x40) >> 8;
                UH(a, 0x58) &= 0xFFF;
            }
            break;
        case 1:
            if (H(a, 0x58) <= 0) {
                H(a, 0x58) = 0;
                f = 1;
            }
            if (H(a, 0x40) != 0) {
                H(a, 0x40)--;
                UH(a, 0x56) += UH(a, 0x50);
            } else {
                f |= 2;
            }
            if (H(a, 0x42) == 0) {
                if ((f & 3) == 3) {
                    e0a8_done(a);
                    break;
                }
            } else {
                H(a, 0x42)--;
            }
            if (a[0x29] == 0 && f_ProbeActorTerrainAlongFacing(a, 0, (s16)(UH(a, 0x86) - UH(a, 0x84))) != 1) {
                func_8012F41C(a, 6, 0);
                e0a8_hop(a);
                a[7] = 0;
            }
            break;
        case 2:
            if (H(a, 0x58) <= 0) {
                H(a, 0x58) = 0;
                f = 1;
            }
            if (H(a, 0x40) != 0) {
                H(a, 0x40)--;
                UH(a, 0x56) += UH(a, 0x50);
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

void func_8012E6A4(u8 *a) {
    switch (a[6]) {
    case 0:
        a[0x5E] = 0;
        a[0x1B] &= 0xBF;
        if (a[1] != 0) {
            f_PlaySoundEffect(0x91, 0, 0);
        }
        func_8012F41C(a, 4, 0);
        if (f_TestWrappedAngleSide(a[0x2B] << 4, H(a, 0x56), 0)) {
            H(a, 0x48) = -rcos(H(a, 0x56)) >> 4;
            H(a, 0x4C) = rsin(H(a, 0x56)) >> 4;
        } else {
            H(a, 0x48) = rcos(H(a, 0x56)) >> 4;
            H(a, 0x4C) = -rsin(H(a, 0x56)) >> 4;
        }
        H(a, 0x4A) = -0x200;
        H(a, 0x44) = 0x1000;
        if (a[5] == 8) {
            if (a[2] == 0x1C) {
                f_SetActorRenderTint(a, 0xFF, 0, 0x77);
            } else {
                f_SetActorRenderTint(a, 0x81, 0x80, 0x80);
            }
        }
        a[6]++;
        break;
    case 1:
        func_8012F4FC(a, 0);
        UH(a, 0x58) += 0x180;
        f_ResolveActorAreaPlanePosition(a);
        if (f_ClassifyActorDirectionalTerrainAlongFacing(a, 0x5A, 0x5A)) {
            if (a[1] != 0) {
                f_PlaySoundEffect(0x1B, 0, 0);
                f_SpawnActorImpactEffectPair(a + 0x2C);
            }
            a[4] = 3;
        } else {
            UH(a, 0x4A) += 0x30;
            if (H(a, 0x4A) > 0x1000) {
                H(a, 0x4A) = 0x1000;
            }
        }
        break;
    }
}

s32 func_8012E87C(u8 *a, s32 b) {
    s16 dx;
    s16 dz;
    s32 d;
    s32 k;
    s32 r;
    if ((g_Tomba_appearanceFlags & 0x8200) || g_TombaZone < H(a, 0x74) || H(a, 0x76) < g_TombaZone || (u16)(g_TombaY_u16 - UH(a, 0x32) + 0xF0) >= 0x4D9) {
    ret0:
        return 0;
    }
    dx = g_TombaX_u16 - UH(a, 0x2E);
    dz = g_TombaZ_u16 - UH(a, 0x36);
    d = dx * dx + dz * dz;
    if (f_TestWrappedAngleSide((s16)-ratan2(dz, dx), H(a, 0x6C), 0)) {
        UH(a, 0x6C) = (UH(a, 0x6C) + 0x800) & 0xFFF;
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

void func_8012F41C(u8 *a, s32 anim, s32 blend);
void func_8012F690();
void func_8012E9EC(u8 *a)
{
    if (a[2] == 0x1C && g_TombaY_s16 - 0x82 > *(s16 *)(a + 0x32) + 0x64 && (rand() & 1)) {
        func_8012F41C(a, 7, 4);
        if (!(g_Tomba_appearanceFlags & 0x8200)) {
            a[0x5E] = 1;
        }
        *(s16 *)(a + 0x52) = 0;
        func_8012F690(a, -1, -1, 0x5A);
    } else {
        func_8012F41C(a, 9, 4);
        if (*(s16 *)(a + 0x58) < *(s16 *)(a + 0x6A)) {
            *(s16 *)(a + 0x52) = 0x20;
        } else if (*(s16 *)(a + 0x58) > *(s16 *)(a + 0x6A)) {
            *(s16 *)(a + 0x52) = -0x20;
        } else {
            *(s16 *)(a + 0x52) = 0;
        }
    }
    f_PlaySoundEffect(0x90, 0, 0);
    func_8012EC48(a);
}

s32 func_8012EAF4(u8 *a, s32 lim) {
    switch (a[7]) {
    case 0:
        if (H(a, 0x44) >= (s16)lim) {
            H(a, 0x44) = lim;
            a[7]++;
        }
    case 1:
        f_ApplyAreaPlaneDirectionToActor(a);
        UH(a, 0x60) = g_GroundYaw_u16;
        W(a, 0x30) += H(a, 0x4A) * H(a, 0x44);
        f_ResolveActorFacingTerrainContact(a, H(a, 0x64), 0);
        if (H(a, 0x4A) > 0) {
            if (a[0x29] & 1) {
                return 1;
            }
            if (f_ProbeActorTerrainAlongFacing(a, 0, H(a, 0x66)) == 1) {
                return 1;
            }
        } else {
            if (a[0x29] & 0x80) {
                return 1;
            }
            if (func_800493E8(a, 0, (s16)-UH(a, 0x66)) != 0) {
                return 1;
            }
        }
        UH(a, 0x40) -= H(a, 0x44) >> 8;
        if (H(a, 0x40) < 0) {
            return 2;
        }
        break;
    }
    return 0;
}

s32 func_8012EC48(u8 *a) {
    s32 dy;
    s16 dz;
    s16 dx;
    s32 d;
    s32 h;
    s16 s;
    s16 t;
    u16 rs_l2 = g_TombaX_u16;
    dy = g_TombaY_u16 - UH(a, 0x32) - 0x64;
    dz = g_TombaZ_u16 - UH(a, 0x36);
    dx = rs_l2 - UH(a, 0x2E);
    if (f_TestWrappedAngleSide((s16)-ratan2(dz, dx), H(a, 0x6C), 0)) {
        UH(a, 0x6C) = (UH(a, 0x6C) + 0x800) & 0xFFF;
    }
    if (f_TestWrappedAngleSide(H(a, 0x56), H(a, 0x6C), 1)) {
        d = dx * dx + dz * dz;
        h = SquareRoot0(d);
    } else {
        d = 0;
        h = 0;
    }
    H(a, 0x40) = SquareRoot0(d + (s16)dy * (s16)dy);
    if (a[0x5E] != 0) {
        dy -= 0x82;
    } else {
        dy += 0x64;
    }
    t = ratan2((s16)dy, (s16)h);
    H(a, 0x6A) = t;
    H(a, 0x4A) = rsin(t) >> 4;
    s = -rcos(H(a, 0x6A)) >> 8;
    H(a, 0x48) = (-rcos(H(a, 0x6C)) * s) >> 8;
    H(a, 0x4C) = (rsin(H(a, 0x6C)) * s) >> 8;
    return 1;
}

extern u8 g_Tomba_facing;
s32 func_8012EE00(u8 *a) {
    s16 k;
    s32 dx;
    s32 dy;
    s32 dz;
    u8 *g;
    s32 d;
    s32 len;
    s32 r;
    s32 tx, ty, tz;
    if (g_Tomba_facing != 0) {
        k = (a[0xBE] == 0) << 6;
    } else {
        k = -0x20;
        if (a[0xBE] != 0) {
            k = 0x40;
        }
    }
    g = g_Tomba;
    W(g, 0x2C) += H(a, 0x48) * H(a, 0x44);
    W(g, 0x30) += H(a, 0x4A) * H(a, 0x44);
    W(g, 0x34) += H(a, 0x4C) * H(a, 0x44);
    dx = H(a, 0x2E) - ((rcos(H(a, 0x56)) * k) >> 12) - H(g, 0x2E);
    dy = H(a, 0x32) - H(g, 0x32) + 0xDC;
    dz = H(a, 0x36) + ((rsin(H(a, 0x56)) * k) >> 12) - H(g, 0x36);
    d = dx * dx + dy * dy + dz * dz;
    if (d < 0x9C4) {
        func_8012F56C(a);
        return 1;
    }
    d = SquareRoot0(d);
    tx = (dx << 20) / d;
    ty = (dy << 20) / d;
    tz = (dz << 20) / d;
    W(g, 0x2C) += tx;
    W(g, 0x30) += ty;
    W(g, 0x34) += tz;
    return 0;
}

void func_8012F054(void *arg0) {
    M2C_FIELD(arg0, s32 *, 0x30) = (s32) (M2C_FIELD(arg0, s32 *, 0x30) - (rsin(M2C_FIELD(arg0, s16 *, 0x4E)) << 6));
}

void func_8012F090(u8 *a)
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

void func_8012F148(u8 *a)
{
    s32 one = 1;
    func_8012F41C(a, 0, 8);
    a[0] = one;
    func_8012F690(a, -1, 0x28, 0x3C);
    *(s16 *)(a + 0x44) = 0x1400;
    *(s16 *)(a + 0x4A) = -0x100;
    a[5] = 4;
    a[6] = 6;
    a[4] = one;
    a[0xD] = 0;
    *(s16 *)(a + 0x78) = 0;
    a[7] = 0;
    a[0x1B] &= 0xBF;
    *(s16 *)(a + 0x40) = *(s16 *)(a + 0x32) - *(s16 *)(a + 0x70);
}

void func_8012F1E4(void *arg0) {
    M2C_UNK var_a0;

    if (M2C_FIELD(arg0, u8 *, 6) == 0) {
        f_PlaySoundEffect(0x91, 0, 0);
        M2C_FIELD(arg0, s8 *, 0x5E) = 0;
        M2C_FIELD(arg0, u8 *, 0x1B) = (u8) (M2C_FIELD(arg0, u8 *, 0x1B) & 0xBF);
        func_8012F41C(arg0, 3, 0);
        var_a0 = 6;
        if (M2C_FIELD(arg0, u8 *, 2) == 0x1C) {
            var_a0 = 0xC;
        }
        f_AddEvilPigRobePower(var_a0);
        func_8012F690(arg0, -1, 0x14, 0x3C);
        M2C_FIELD(arg0, u8 *, 6) = (u8) (M2C_FIELD(arg0, u8 *, 6) + 1);
    }
    if (M2C_FIELD(arg0, s16 *, 0x78) == 0) {
        f_AdvanceActorSkeletalAnimation(arg0);
    }
}

void func_8012F298(void *arg0) {
    s32 temp_v1;

    temp_v1 = rand() & 0xF;
    if (temp_v1 >= 0xA) {
        if (M2C_FIELD(arg0, u8 *, 2) == 0x1C) {
            func_8012F41C(arg0, 0, 0);
            M2C_FIELD(arg0, s8 *, 5) = 1;
            M2C_FIELD(arg0, s16 *, 0x72) = 0;
        }
    } else {
        if (temp_v1 >= 7) {
            func_8012F41C(arg0, 2, 0);
            M2C_FIELD(arg0, s16 *, 0x42) = 1;
        } else {
            M2C_FIELD(arg0, s16 *, 0x42) = 0;
        }
        M2C_FIELD(arg0, s16 *, 0x40) = 0x3C;
        M2C_FIELD(arg0, s8 *, 6) = 1;
    }
}

s32 func_8012F32C(u8 *a) {
    s32 t;
    switch (a[7]) {
    case 0:
        if (f_TestWrappedAngleSide(H(a, 0x6C), H(a, 0x56), 1) != 0) {
            return 2;
        }
        if (a[0xBE] != 0) {
            H(a, 0x50) = -0x80;
            H(a, 0x6C) = UH(a, 0x56) - 0x800;
        } else {
            H(a, 0x50) = 0x80;
            H(a, 0x6C) = UH(a, 0x56) + 0x800;
        }
        a[7]++;
    case 1:
        t = UH(a, 0x56) + UH(a, 0x50);
        UH(a, 0x56) = t;
        if (a[0xBE] != 0) {
            if ((s16)t > H(a, 0x6C)) {
                break;
            }
            return 1;
        }
        if ((s16)t >= H(a, 0x6C)) {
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
void func_8012F41C(u8 *a, s32 anim, s32 blend)
{
    s32 v;
    s32 k;

    if (blend == 0) {
        f_StartActorSkeletalAnimation(a, D_80144A98, anim);
    } else {
        f_StartActorSkeletalAnimationBlend(a, D_80144A98, anim, (s16)blend);
    }
    *(s16 *)(a + 0x7A) = anim;
    *(s16 *)(a + 0x4E) = 0x1000 - blend * D_80141B0C[anim];
    v = D_80141AF4[anim];
    if (v != *(s16 *)(a + 0x7E)) {
        k = 0x15;
        if (a[2] == 0x1C) {
            k = 0x14;
        }
        f_SetActorPartModel(*(s32 *)(a + 0xC8), k, v);
        *(s16 *)(a + 0x7E) = v;
    }
}

s32 func_8012F4FC(u8 *a, s32 b) {
    M2C_FIELD(a, s32 *, 0x2C) += M2C_FIELD(a, s16 *, 0x48) * M2C_FIELD(a, s16 *, 0x44);
    M2C_FIELD(a, s32 *, 0x34) += M2C_FIELD(a, s16 *, 0x4C) * M2C_FIELD(a, s16 *, 0x44);
    if (b != 0) {
        return 0;
    }
    M2C_FIELD(a, s32 *, 0x30) += M2C_FIELD(a, s16 *, 0x4A) * M2C_FIELD(a, s16 *, 0x44);
    return 0;
}

#define gte_ldv0m(p) __asm__ volatile("lwc2	$0, %0;" "lwc2	$1, %1" : : "m"(((s32 *)(p))[0]), "m"(((s32 *)(p))[1]))
void func_8012F56C(u8 *a) {
    u8 *g;
    s16 k;
    s32 v;
    if (g_Tomba_facing != 0) {
        k = (a[0xBE] == 0) << 6;
    } else {
        k = -0x20;
        if (a[0xBE] != 0) {
            k = 0x40;
        }
    }
    v = rcos(H(a, 0x56)) * k;
    g = g_Tomba;
    UH(g, 0x2E) = UH(a, 0x2E) - (v >> 12);
    UH(g, 0x32) = UH(a, 0x32) + 0xDC;
    UH(g, 0x36) = UH(a, 0x36) + ((rsin(H(a, 0x56)) * k) >> 12);
}

s32 func_8012F634(u8 *a) {
    s16 m;
    u16 k = g_JumpButton; u16 t = g_AttackButton | 0xF0; m = k | t;
    if (g_ButtonsPressedThisFrame & m) {
        M2C_FIELD(a, s16 *, 0x42)++;
    }
    return M2C_FIELD(a, s16 *, 0x42) >= 3;
}

void func_8012F690(u8 *a, s32 x, s32 z, s32 w)
{
    if (x >= 0) {
        *(s16 *)(a + 0x80) = x;
        if (a[2] == 0x1C) {
            *(s16 *)(a + 0x80) = x + x / 2;
        }
        *(s16 *)(a + 0x82) = *(s16 *)(a + 0x80) * 2;
    }
    if (w >= 0) {
        s16 t;
        if (z >= 0) {
            *(s16 *)(a + 0x84) = z;
            if (a[2] == 0x1C) {
                *(s16 *)(a + 0x84) = z + z / 2;
            }
        }
        t = *(s16 *)(a + 0x84) + w;
        *(s16 *)(a + 0x86) = t;
        if (a[2] == 0x1C) {
            *(s16 *)(a + 0x86) = t + w / 2;
        }
    }
}

s32 func_8012F734(u8 *a)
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
void func_8012F788(u8 *a) {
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
                WW(a, 0x3C) = g_FileTableEntry4;
                PP(a, 0x7C) = D_80017FE8;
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
                H(a, 0x40) = 0;
                a[6]++;
            }
            break;
        case 2:
            if (++H(a, 0x40) >= 0x3C) {
                WW(a, 0x3C) = g_FileTableEntry14;
                PP(a, 0x7C) = D_80144404;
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
static inline s32 fa5c_init(u8 *a)
{
    u8 *g = g_FileTable;
    s32 r;

    if (f_InitializeMultiPartActorModel(a, 0xF, *(s32 *)(g + 0x6C), D_8013FA74) == 0) {
        *(s32 *)(a + 0x3C) = *(s32 *)(g + 0x38);
        f_InitializeActorScript(a, D_80144404, D_800A3D18);
        r = 1;
        a[0xB] = 0x40;
        a[0] = 9;
        *(s16 *)(a + 0x80) = 0x55;
        *(s16 *)(a + 0x82) = 0xAA;
        *(s16 *)(a + 0x84) = 0x80;
        *(s16 *)(a + 0x86) = 0x100;
        a[0x2B] = 0;
        a[0x29] = 0;
        *(s16 *)(a + 0x58) = 0;
        *(s16 *)(a + 0x56) = 0;
        *(s16 *)(a + 0x54) = 0;
    } else {
        r = 0;
    }
    return r;
}
void func_8012FA5C(u8 *a)
{
    switch (a[4]) {
    case 0:
        if (fa5c_init(a)) {
            a[0x7B] = 5;
            *(s32 *)(a + 0x2C) = 0x0ECD0000;
            *(s32 *)(a + 0x30) = 0xDBDD0000;
            *(s32 *)(a + 0x34) = 0x2A960000;
            a[0x2A] = 0x14;
            *(s16 *)(a + 0x56) = 0;
            f_SetActorAnimation(a, a[0x7B], 0);
            a[4]++;
        }
        break;
    case 1:
        func_8012F788(a);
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

extern u8 D_8013FAEC[];
extern u8 D_8013FB64[];
s32 func_8012FBD8(u8 *p)
{
    u8 *s = g_FileTable;

    if (f_InitializeMultiPartActorModel(p, 0xF, *(s32 *)(s + 0x6C), D_8013FA74) != 0) {
        return 0;
    }
    *(s32 *)(p + 0x3C) = *(s32 *)(s + 0x38);
    f_InitializeActorScript(p, D_80144404, D_800A3D18);
    p[0xB] = 0x40;
    p[0] = 9;
    *(s16 *)(p + 0x80) = 0x55;
    *(s16 *)(p + 0x82) = 0xAA;
    *(s16 *)(p + 0x84) = 0x80;
    *(s16 *)(p + 0x86) = 0x100;
    p[0x2B] = 0;
    p[0x29] = 0;
    *(s16 *)(p + 0x58) = 0;
    *(s16 *)(p + 0x56) = 0;
    *(s16 *)(p + 0x54) = 0;
    return 1;
}

extern u8 D_80141B60[];
extern u8 D_80141B70[];
extern u8 D_80141BF0[];
extern u8 D_80141C10[];
void func_8012FC8C(u8 *a) {
    u8 *g;


    if (f_TestKujaraRanchActorVisibleForApproxLocation(a) == 0) {
        return;
    }
    switch (a[5]) {
    case 0:
        if (a[0x2B] == 3) {
            f_BeginScriptedInteractionAudio(1, 1);
            f_LoadActorScript(a, D_80141B60);
            a[0x70] = 2;
            a[6] = 0;
            a[5]++;
        }
        break;
    case 1:
        if (a[0x70] == 0xFF) {
            switch (a[6]) {
            case 0:
                g = (u8 *)&g_GameState;
                if (g[0x24B] == 0) {
                    if (!(g[0x197] & 1)) {
                    g[0x197] |= 1;
                    if (g[0x253] == 0) {
                        f_LoadActorScript(a, D_80141B70);
                    } else {
                        f_LoadActorScript(a, D_80141BF0);
                    }
                        goto done;
                    }
                    a[0x7A] = 9;
                } else {
                    a[0x7A] = 0xC;
                }
                f_LoadActorScript(a, D_80141C10);
            done:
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
    f_RunActorScriptInterpreter(a);
    f_AdvanceActorAnimationAndStoreCompletion(a);
}

static inline s32 fdec_init(u8 *a)
{
    u8 *g = g_FileTable;
    s32 r;

    if (f_InitializeMultiPartActorModel(a, 0xF, *(s32 *)(g + 0x70), D_8013FAEC) == 0) {
        *(s32 *)(a + 0x3C) = *(s32 *)(g + 0x38);
        f_InitializeActorScript(a, D_80144404, D_800A3D18);
        r = 1;
        a[0xB] = 0x40;
        a[0] = 9;
        *(s16 *)(a + 0x80) = 0x55;
        *(s16 *)(a + 0x82) = 0xAA;
        *(s16 *)(a + 0x84) = 0x80;
        *(s16 *)(a + 0x86) = 0xE0;
        a[0x2B] = 0;
        a[0x29] = 0;
        *(s16 *)(a + 0x58) = 0;
        *(s16 *)(a + 0x56) = 0;
        *(s16 *)(a + 0x54) = 0;
    } else {
        r = 0;
    }
    return r;
}
void func_8012FDEC(u8 *a)
{
    switch (a[4]) {
    case 0:
        if (fdec_init(a)) {
            a[0x7B] = 2;
            *(s32 *)(a + 0x2C) = 0x15010000;
            *(s32 *)(a + 0x30) = 0xE2E50000;
            *(s32 *)(a + 0x34) = 0x11EC0000;
            a[0x2A] = 1;
            *(s16 *)(a + 0x56) = 0;
            f_SetActorAnimation(a, a[0x7B], 0);
            a[4]++;
        }
        break;
    case 1:
        func_8012FC8C(a);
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

s32 func_8012FF68(u8 *p)
{
    u8 *s = g_FileTable;

    if (f_InitializeMultiPartActorModel(p, 0xF, *(s32 *)(s + 0x70), D_8013FAEC) != 0) {
        return 0;
    }
    *(s32 *)(p + 0x3C) = *(s32 *)(s + 0x38);
    f_InitializeActorScript(p, D_80144404, D_800A3D18);
    p[0xB] = 0x40;
    p[0] = 9;
    *(s16 *)(p + 0x80) = 0x55;
    *(s16 *)(p + 0x82) = 0xAA;
    *(s16 *)(p + 0x84) = 0x80;
    *(s16 *)(p + 0x86) = 0xE0;
    p[0x2B] = 0;
    p[0x29] = 0;
    *(s16 *)(p + 0x58) = 0;
    *(s16 *)(p + 0x56) = 0;
    *(s16 *)(p + 0x54) = 0;
    return 1;
}

extern u8 D_80141C70[];
extern u8 D_80141C80[];
extern u8 g_EventBringTheBigSack;
static inline s32 init_001c(u8 *a)
{
    u8 *g = g_FileTable;
    s32 r;

    if (f_InitializeMultiPartActorModel(a, 0xF, *(s32 *)(g + 0x74), D_8013FB64) == 0) {
        *(s32 *)(a + 0x3C) = *(s32 *)(g + 0x38);
        f_InitializeActorScript(a, D_80144404, D_800A3D18);
        r = 1;
        a[0xB] = 0x40;
        a[0] = 9;
        *(s16 *)(a + 0x80) = 0x55;
        *(s16 *)(a + 0x82) = 0xAA;
        *(s16 *)(a + 0x84) = 0x80;
        *(s16 *)(a + 0x86) = 0xD0;
        a[0x2B] = 0;
        a[0x29] = 0;
        *(s16 *)(a + 0x58) = 0;
        *(s16 *)(a + 0x56) = 0;
        *(s16 *)(a + 0x54) = 0;
    } else {
        r = 0;
    }
    return r;
}
void func_8013001C(u8 *a)
{
    switch (a[4]) {
    case 0:
        if (init_001c(a)) {
            *(s32 *)(a + 0x2C) = 0x11C60000;
            *(s32 *)(a + 0x30) = 0xDF260000;
            *(s32 *)(a + 0x34) = 0x24CE0000;
            a[0x2A] = 0xA;
            *(s16 *)(a + 0x56) = 0;
            a[0x7B] = 0;
            f_SetActorAnimation(a, 0, 0);
            a[4]++;
        }
        break;
    case 1:
        switch (a[5]) {
        case 0:
            if (f_TestKujaraRanchActorVisibleForApproxLocation(a) == 0) {
                goto skip;
            }
            if (a[0x2B] == 3) {
                f_BeginScriptedInteractionAudio(1, 1);
                f_LoadActorScript(a, D_80141C70);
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
                    if (g_EventBringTheBigSack == 0xFF) {
                        a[0x7A] = 0x20;
                    } else {
                        a[0x7A] = 0x1F;
                    }
                    f_LoadActorScript(a, D_80141C80);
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
        f_RunActorScriptInterpreter(a);
        f_AdvanceActorAnimationAndStoreCompletion(a);
    skip:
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

s32 func_80130290(u8 *p)
{
    u8 *s = g_FileTable;

    if (f_InitializeMultiPartActorModel(p, 0xF, *(s32 *)(s + 0x74), D_8013FB64) != 0) {
        return 0;
    }
    *(s32 *)(p + 0x3C) = *(s32 *)(s + 0x38);
    f_InitializeActorScript(p, D_80144404, D_800A3D18);
    p[0xB] = 0x40;
    p[0] = 9;
    *(s16 *)(p + 0x80) = 0x55;
    *(s16 *)(p + 0x82) = 0xAA;
    *(s16 *)(p + 0x84) = 0x80;
    *(s16 *)(p + 0x86) = 0xD0;
    p[0x2B] = 0;
    p[0x29] = 0;
    *(s16 *)(p + 0x58) = 0;
    *(s16 *)(p + 0x56) = 0;
    *(s16 *)(p + 0x54) = 0;
    return 1;
}

typedef struct { s32 x; s16 ylo; s16 y; s32 z; } Pos0344;
extern u16 D_800E7EC4;
/* Runs the first hidden Kujara's launch, landing, recovery animation, and completion transition, setting
 * Ready Or Not progress bit 0x02. */
void f_UpdateFirstReadyOrNotKujaraFoundSequence(u8 *a)
{
    Pos0344 pos;

    switch (a[6]) {
    case 0:
        f_BeginScriptedInteractionAudio(1, 1);
        a[0xBE] = 1;
        if (a[0x46] != 0x6A) {
            f_SetActorModelResources(a, -1, 0);
            f_SetActorAnimation(a, 0x6A, 0);
        }
        H(a, 0x44) = D_800E7EC4 - 0x1000;
        H(a, 0x32) += 8;
        func_80041938(a, 0, 0x80);
        f_ApplyActorOrientationToRotation(a, 1);
        a[6]++;
    case 1:
        H(a, 0x44) -= U(a, 0x58) << 2;
        if (H(a, 0x44) < -0x4000) {
            H(a, 0x44) = -0x4000;
        }
        func_80041A1C(a, 0);
        func_80041AC0(a);
        f_AdvanceActorAnimationAndStoreCompletion(a);
        H(a, 0x32) += 8;
        func_80041938(a, 0, 0x80);
        f_ApplyActorOrientationToRotation(a, 1);
        if (a[0x29] != 0) {
            if (H(a, 0x62) == 0) {
                a[6]++;
            }
        }
        break;
    case 2:
        func_80041A1C(a, 0);
        func_80041AC0(a);
        f_AdvanceActorAnimationAndStoreCompletion(a);
        H(a, 0x32) += 8;
        func_80041938(a, 0, 0x80);
        f_ApplyActorOrientationToRotation(a, 1);
        H(a, 0x44) += U(a, 0x62) << 2;
        if (H(a, 0x44) >= -0x17FF) {
            H(a, 0x44) = -0x1800;
        }
        if (a[0x29] != 0 && H(a, 0x62) > 0x280) {
            H(a, 0x44) = -0x2C00;
            H(a, 0x4A) = -0x2800;
            if (a[0x46] != 0x69) {
                f_SetActorModelResources(a, -1, 0);
                f_SetActorAnimation(a, 0x69, 6);
            }
            a[6]++;
        }
        break;
    case 3:
        H(a, 0x44) += 0x70;
        if (H(a, 0x44) >= 0) {
            H(a, 0x44) = 0;
        }
        func_80041A1C(a, 1);
        func_80041AC0(a);
        f_AdvanceActorAnimationAndStoreCompletion(a);
        H(a, 0x4A) += 0x200;
        if (H(a, 0x4A) > 0x3E00) {
            H(a, 0x4A) = 0x3E00;
        }
        W(a, 0x30) += H(a, 0x4A) << 8;
        if (H(a, 0x4A) > 0) {
            func_80041938(a, 0, 0x80);
            if (a[0x29] != 0) {
                pos = *(Pos0344 *)(a + 0x2C);
                pos.y += 0x50;
                a[0] = 1;
                if (!(g_PurifiedAreas & 0x10)) {
                    f_SpawnTransientEffectAtFixedPosition(0xD, &pos, -0x14);
                    f_PlaySoundEffect(0x8A, 0xB, -0x32);
                } else {
                    f_PlaySoundEffect(3, 0, 0);
                }
                H(a, 0x44) = 0;
                a[0xB] = (a[0xB] & 0xC0) | 0x40;
                a[6]++;
                if (a[0x46] != 0x66) {
                    f_SetActorModelResources(a, -1, 0);
                    f_SetActorAnimation(a, 0x66, 4);
                }
            }
        }
        break;
    case 4:
        if (f_AdvanceActorSkeletalAnimation(a) != 2) {
            if (a[0x46] != 0xE2) {
                f_SetActorModelResources(a, -1, 0);
                f_SetActorAnimation(a, 0xE2, 0);
            }
            a[4] = 1;
            a[6] = 0;
            a[5] = 0;
            g_GameState.pad1[0xB8] |= 2;
            f_EndScriptedInteractionAudio();
        }
        break;
    }
}

#define SH(o) (*(s16 *)(a + (o)))
#define PW(o) (*(u8 **)(a + (o)))
extern u8 g_PresentationBusyFlags;
s32 func_8013076C(u8 *a) {
    switch (a[0x78]) {
    case 0:
        PW(0x14) = f_SpawnSnowFireflyActor(0, 3, a);
        if (PW(0x14) != 0) {
            SH(0x72) = 0xC8;
            f_SetActorModelResources(a, -1, 0);
            f_SetActorAnimation(a, 0x73, 4);
            a[0x78]++;
        }
        break;
    case 1:
        switch (--SH(0x72)) {
        case 0:
            a[0x78]++;
            break;
        case 0xBE:
            f_StartTombaScriptedAnimation(g_Tomba, 0xCF, 4);
            break;
        }
        if (PW(0x14) == 0 || PW(0x14)[4] == 3) {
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
void f_UpdateFirstReadyOrNotKujaraDialogue(u8 *a)
{
    switch (a[6]) {
    case 0:
        f_ResolveActorAreaPlanePosition(a);
        *(s16 *)(a + 0x4A) += *(s16 *)(a + 0x50);
        *(s32 *)(a + 0x30) += *(s16 *)(a + 0x4A) << 8;
        func_80041938(a, 0, 0x80);
        if (a[0x29] != 0) {
            if (!(g_PurifiedAreas & 0x10)) {
                *(s16 *)(a + 0x32) += 0x50;
                f_SpawnTransientEffectAtFixedPosition(0xD, a + 0x2C, -0x14);
                *(s16 *)(a + 0x32) -= 0x50;
                f_PlaySoundEffect(0x8A, 0xB, -0x32);
            } else {
                f_PlaySoundEffect(3, 0, 0);
            }
            *(s16 *)(a + 0x4A) = 0;
            a[0xB] = (a[0xB] & 0xC0) | 0x40;
            if (a[0x46] != 0xC3) {
                f_SetActorModelResources(a, -1, 0);
                f_SetActorAnimation(a, 0xC3, 4);
            }
            *(s16 *)(a + 0x56) -= 0xC8;
            g_GameState.pad1[0xB8] |= 4;
            a[6]++;
        }
        break;
    case 1:
        if (g_Tomba_onGround & 0x80) {
            f_LoadActorScript(a, D_80141D18);
            a[0x70] = 2;
            a[7] = 0;
            a[6]++;
        }
        break;
    case 2:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            switch (a[7]) {
            case 0:
                a[0x7A] = 0xB;
                f_LoadActorScript(a, D_80141CB0);
                a[0x70] = 2;
                a[7]++;
                break;
            case 1:
                if (!(g_PurifiedAreas & 0x10)) {
                    f_LoadActorScript(a, D_80141D30);
                } else {
                    f_LoadActorScript(a, D_80141D48);
                }
                a[0x70] = 2;
                a[7]++;
                break;
            case 2:
                a[4] = 3;
                break;
            }
        }
        break;
    }
}

extern u8 g_EventReadyOrNotHereICome;
/* Main lifecycle for the first Ready Or Not Kujara branch, including hidden and found positions, launch
 * physics, dialogue, animation, and cleanup. */
void f_UpdateFirstReadyOrNotKujaraActor(u8 *a) {
    u8 *g;
    switch (a[4]) {
    case 0:
        if (func_8012FBD8(a)) {
            a[0x7B] = 5;
            if (a[0x46] != 0xE2) {
                f_SetActorModelResources(a, -1, 0);
                f_SetActorAnimation(a, 0xE2, 0);
            }
            a[0x29] = 0;
            if (!(g_EventReadyOrNotHereICome & 2)) {
                H(a, 0x2E) = 0x10A7;
                H(a, 0x32) = -0x1D2E;
                H(a, 0x36) = 0x1940;
                a[0] = 5;
                a[0x2A] = 0x24;
                a[0xB] &= 0x3F;
                f_PlaceActorOnTerrainSurface(a, 0x80, 0, 0);
                a[5] = 0;
            } else {
                H(a, 0x2E) = 0x15C0;
                H(a, 0x32) = -0x1CE8;
                a[0] = 1;
                H(a, 0x36) = 0x12B7;
                a[0x2A] = 1;
                f_PlaceActorOnTerrainSurface(a, 0x80, 1, 0);
                a[5] = 1;
            }
            H(a, 0x32) += 8;
            func_80041938(a, 0, 0x80);
            f_ApplyActorOrientationToRotation(a, 1);
            a[4]++;
        }
        break;
    case 1:
        if (a[5] == 2) {
            f_UpdateFirstReadyOrNotKujaraDialogue(a);
        }
        if (f_TestKujaraRanchActorVisibleForApproxLocation(a)) {
            f_AdvanceActorAnimationAndStoreCompletion(a);
            f_UpdateActorScaledOffsetModelTransforms(a);
        }
        a[0x29] = 0;
        a[0x2B] = 0;
        break;
    case 2:
        if (f_TestKujaraRanchActorVisibleForApproxLocation(a)) {
            f_AdvanceActorAnimationAndStoreCompletion(a);
            f_UpdateActorScaledOffsetModelTransforms(a);
        }
        switch (a[5]) {
        case 3:
            f_BeginScriptedInteractionAudio(1, 1);
            g = g_Tomba;
            H(g, 0x32) = -0x1DD1;
            H(g, 0x36) = 0x1268;
            a[0] = 9;
            H(a, 0x36) = 0x132E;
            H(a, 0x84) = 0x80;
            H(a, 0x86) = 0x100;
            H(a, 0x32) = -0x1DD1;
            a[0xBE] = 1;
            H(a, 0x4A) = 0;
            H(a, 0x50) = 0x180;
            f_ApplyActorOrientationToRotation(a, 0);
            if (a[0x46] != 0x19) {
                f_SetActorModelResources(a, -1, 0);
                f_SetActorAnimation(a, 0x19, 0);
            }
            a[4] = 1;
            a[5] = 2;
            a[6] = 0;
            a[0xB] &= 0x3F;
            break;
        case 1:
            if (a[6] == 0) {
                H(a, 0x86) = 0x60;
                H(a, 0x84) = 0;
                if (a[0x46] != 0x15) {
                    f_SetActorModelResources(a, 0xE, D_80144404);
                    f_SetActorAnimation(a, 0x15, 0);
                }
                a[6]++;
            }
            break;
        case 0:
            f_UpdateFirstReadyOrNotKujaraFoundSequence(a);
            a[0x29] = 0;
            break;
        }
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

#define gte_ldv0m(p) __asm__ volatile("lwc2	$0, %0;" "lwc2	$1, %1" : : "m"(((s32 *)(p))[0]), "m"(((s32 *)(p))[1]))
extern s32 f_IsEventPresentationComplete();
/* When discovery bits 0x04, 0x10, and 0x40 are all set, updates Ready Or Not (event 0x75), waits for
 * presentation, and selects the caller's completion animation.\n\nEvent ownership atlas: completes 0x75 Ready
 * Or Not! Here I Come!. */
s32 f_TryCompleteReadyOrNotEvent(u8 *a) {
    s32 k;
    switch (a[0x78]) {
    case 0:
        if ((g_EventReadyOrNotHereICome & 0x54) != 0x54) {
            return 2;
        }
        f_UpdateEvent(0x75);
        a[0x78]++;
        break;
    case 1:
        if (f_IsEventPresentationComplete() != 0) {
            switch (a[0xC]) {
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
            f_SetActorAnimationIfChanged(a, k, 4);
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
void f_UpdateSecondReadyOrNotKujaraFoundSequence(u8 *a) {
    switch (a[6]) {
    case 0:
        if (g_EventReadyOrNotHereICome & 8) {
            g_CameraState_mode = 8;
            a[0] = 2;
            func_80041AC0(a);
            H(a, 0x4A) = -0xA00;
            H(a, 0x44) = -0x2000;
            func_80041AC0(a);
            if (a[0x46] != 0x6C) {
                f_SetActorModelResources(a, -1, 0);
                f_SetActorAnimation(a, 0x6C, 0);
            }
            a[6]++;
        }
        break;
    case 1:
        f_SetCameraFocusPosition(a + 0x2C);
        H(a, 0x56) = (H(a, 0x56) + 0xE0) & 0xFFF;
        H(a, 0x44) += 0x60;
        if (H(a, 0x44) >= 0) {
            H(a, 0x44) = 0;
        }
        func_80041A1C(a, 1);
        func_80041AC0(a);
        H(a, 0x4A) += 0x140;
        if (H(a, 0x4A) > 0x1800) {
            H(a, 0x4A) = 0x1800;
        }
        W(a, 0x30) += H(a, 0x4A) << 8;
        if (H(a, 0x4A) > 0) {
            func_80041938(a, 0, 0x60);
            if (a[0x29] != 0) {
                if (!(g_PurifiedAreas & 0x10)) {
                    f_PlaySoundEffect(0x8A, 0xB, -0x32);
                } else {
                    f_PlaySoundEffect(3, 0, 0);
                }
                a[0xB] = (a[0xB] & 0xC0) | 0x40;
                a[6]++;
            }
        }
        break;
    case 2:
        f_SetCameraFocusPosition(a + 0x2C);
        H(a, 0x56) = (H(a, 0x56) + 0xC0) & 0xFFF;
        H(a, 0x44) += 0x60;
        if (H(a, 0x44) >= 0) {
            if (H(a, 0x56) >= 0x400) {
                H(a, 0x56) -= 0x1000;
            }
            H(a, 0x44) = 0;
            a[6]++;
        }
        func_80041A1C(a, 1);
        func_80041AC0(a);
        break;
    case 3:
        H(a, 0x56) += 0x80;
        if (H(a, 0x56) >= 0x400) {
            a[0] = 1;
            if (a[0x46] != 0xE2) {
                f_SetActorModelResources(a, -1, 0);
                f_SetActorAnimation(a, 0xE2, 0);
            }
            f_RestorePreviousCameraMode();
            f_EndScriptedInteractionAudio();
            H(a, 0x56) = 0x400;
            a[5] = 1;
        }
        break;
    }
}

extern u16 g_PurifiedAreas;
extern u8 D_80141D60[];
extern u8 D_80141D70[];
extern u8 D_80141D90[];
/* Runs the second found Kujara's landing and dialogue phases, setting Ready Or Not progress bit 0x10. */
void f_UpdateSecondReadyOrNotKujaraDialogue(u8 *a)
{
    switch (a[6]) {
    case 0:
        f_ResolveActorAreaPlanePosition(a);
        *(s16 *)(a + 0x4A) += *(s16 *)(a + 0x50);
        *(s32 *)(a + 0x30) += *(s16 *)(a + 0x4A) << 8;
        func_80041938(a, 0, 0x60);
        if (a[0x29] != 0) {
            if (!(g_PurifiedAreas & 0x10)) {
                *(s16 *)(a + 0x32) += 0x50;
                f_SpawnTransientEffectAtFixedPosition(0xD, a + 0x2C, -0x14);
                *(s16 *)(a + 0x32) -= 0x50;
                f_PlaySoundEffect(0x8A, 0xB, -0x32);
            } else {
                f_PlaySoundEffect(3, 0, 0);
            }
            *(s16 *)(a + 0x4A) = 0;
            a[0xB] = (a[0xB] & 0xC0) | 0x40;
            if (a[0x46] != 0xC3) {
                f_SetActorModelResources(a, -1, 0);
                f_SetActorAnimation(a, 0xC3, 4);
            }
            *(s16 *)(a + 0x56) -= 0xC8;
            g_GameState.pad1[0xB8] |= 0x10;
            a[6]++;
        }
        break;
    case 1:
        if (g_Tomba_onGround & 0x80) {
            f_LoadActorScript(a, D_80141D60);
            a[0x70] = 2;
            a[7] = 0;
            a[6]++;
        }
        break;
    case 2:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            switch (a[7]) {
            case 0:
                a[0x7A] = 0xA;
                f_LoadActorScript(a, D_80141CB0);
                a[0x70] = 2;
                a[7]++;
                break;
            case 1:
                if (!(g_PurifiedAreas & 0x10)) {
                    f_LoadActorScript(a, D_80141D70);
                } else {
                    f_LoadActorScript(a, D_80141D90);
                }
                a[0x70] = 2;
                a[7]++;
                break;
            case 2:
                a[4] = 3;
                break;
            }
        }
        break;
    }
}

typedef struct { s32 x, y, z; } Vec80131504;
/* Main lifecycle for the second Ready Or Not Kujara branch, including hidden and found positions, emergence,
 * dialogue, rendering, and cleanup. */
void f_UpdateSecondReadyOrNotKujaraActor(u8 *a) {
    u8 *g;
    switch (a[4]) {
    case 0:
        if (func_8012FF68(a)) {
            a[0x7B] = 2;
            if (a[0x46] != 0xE2) {
                f_SetActorModelResources(a, -1, 0);
                f_SetActorAnimation(a, 0xE2, 0);
            }
            a[0x29] = 0;
            a[6] = 0;
            if (!(g_EventReadyOrNotHereICome & 8)) {
                H(a, 0x2E) = 0xFC0;
                H(a, 0x32) = -0x2784;
                H(a, 0x36) = 0x2D1E;
                a[0] = 2;
                a[0x2A] = 0x15;
                a[0xB] &= 0x3F;
                f_ResolveActorAreaPlanePosition(a);
                H(a, 0x56) = 0xC00;
                a[5] = 0;
            } else {
                H(a, 0x2E) = 0x1000;
                H(a, 0x32) = -0x2477;
                H(a, 0x36) = 0x27DE;
                a[0] = 1;
                a[0x2A] = 0x13;
                f_PlaceActorOnTerrainSurface(a, 0x60, 1, 1);
                f_ApplyActorOrientationToRotation(a, 1);
                H(a, 0x56) = 0x400;
                a[5] = 1;
            }
            a[4]++;
        }
        break;
    case 1:
        switch (a[5]) {
        case 0:
            f_UpdateSecondReadyOrNotKujaraFoundSequence(a);
            break;
        case 2:
            f_UpdateSecondReadyOrNotKujaraDialogue(a);
            break;
        }
        if ((u8)(g_TombaZone - 0x16) < 4) {
            f_TestAndQueueActorForRender(a);
        } else {
            f_TestKujaraRanchActorVisibleForApproxLocation(a);
        }
        if (a[1] != 0) {
            f_AdvanceActorAnimationAndStoreCompletion(a);
            f_UpdateActorScaledOffsetModelTransforms(a);
        }
        a[0x29] = 0;
        a[0x2B] = 0;
        break;
    case 2:
        if (f_TestKujaraRanchActorVisibleForApproxLocation(a)) {
            f_AdvanceActorAnimationAndStoreCompletion(a);
            f_UpdateActorScaledOffsetModelTransforms(a);
        }
        switch (a[5]) {
        case 3:
            f_BeginScriptedInteractionAudio(1, 1);
            g = g_Tomba;
            H(g, 0x32) = -0x25DA;
            *(Vec80131504 *)(a + 0x2C) = *(Vec80131504 *)(g + 0x2C);
            H(a, 0x36) += 0x64;
            H(g, 0x36) -= 0x64;
            a[0] = 9;
            H(a, 0x84) = 0x80;
            H(a, 0x86) = 0xE0;
            a[0xBE] = 1;
            H(a, 0x4A) = 0;
            H(a, 0x50) = 0x180;
            f_ApplyActorOrientationToRotation(a, 0);
            if (a[0x46] != 0x19) {
                f_SetActorModelResources(a, -1, 0);
                f_SetActorAnimation(a, 0x19, 0);
            }
            a[4] = 1;
            a[5] = 2;
            a[6] = 0;
            a[0xB] &= 0x3F;
            break;
        case 1:
            if (a[6] == 0) {
                H(a, 0x86) = 0x60;
                H(a, 0x84) = 0;
                if (a[0x46] != 0x15) {
                    f_SetActorModelResources(a, 0xE, D_80144404);
                    f_SetActorAnimation(a, 0x15, 0);
                }
                a[6]++;
            }
            break;
        }
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

extern u16 g_PurifiedAreas;
extern u8 D_80141DB0[];
extern u8 D_80141DC8[];
/* Runs the third found Kujara's landing and dialogue phases, setting Ready Or Not progress bit 0x40. */
void func_80131848(u8 *a)
{
    switch (a[6]) {
    case 0:
        f_ResolveActorAreaPlanePosition(a);
        *(s16 *)(a + 0x4A) += *(s16 *)(a + 0x50);
        *(s32 *)(a + 0x30) += *(s16 *)(a + 0x4A) << 8;
        func_80041938(a, 0, 0x50);
        if (a[0x29] != 0) {
            if (!(g_PurifiedAreas & 0x10)) {
                *(s16 *)(a + 0x32) += 0x50;
                f_SpawnTransientEffectAtFixedPosition(0xD, a + 0x2C, -0x14);
                *(s16 *)(a + 0x32) -= 0x50;
                f_PlaySoundEffect(0x8A, 0xB, -0x32);
            } else {
                f_PlaySoundEffect(3, 0, 0);
            }
            *(s16 *)(a + 0x4A) = 0;
            a[0xB] = (a[0xB] & 0xC0) | 0x40;
            if (a[0x46] != 0xC3) {
                f_SetActorModelResources(a, -1, 0);
                f_SetActorAnimation(a, 0xC3, 4);
            }
            *(s16 *)(a + 0x56) -= 0xC8;
            g_GameState.pad1[0xB8] |= 0x40;
            a[6]++;
        }
        break;
    case 1:
        if (g_Tomba_onGround & 0x80) {
            f_LoadActorScript(a, D_80141DB0);
            a[0x70] = 2;
            a[7] = 0;
            a[6]++;
        }
        break;
    case 2:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            switch (a[7]) {
            case 0:
                a[0x7A] = 9;
                f_LoadActorScript(a, D_80141CB0);
                a[0x70] = 2;
                a[7]++;
                break;
            case 1:
                f_LoadActorScript(a, D_80141DC8);
                a[0x70] = 2;
                a[7]++;
                break;
            case 2:
                a[4] = 3;
                break;
            }
        }
        break;
    }
}

/* Main lifecycle for the third Ready Or Not Kujara branch, including placement, found-state transition,
 * dialogue, animation, and cleanup. */
void f_UpdateThirdReadyOrNotKujaraActor(u8 *a) {
    u8 *g;
    s32 y;
    switch (a[4]) {
    case 0:
        if (func_80130290(a)) {
            a[0] = 1;
            a[0x7B] = 0;
            f_SetActorModelResources(a, -1, 0);
            f_SetActorAnimation(a, 0xE2, 0);
            a[0x2A] = 3;
            f_PlaceActorOnTerrainSurface(a, 0x50, 1, 0);
            a[4]++;
        }
        break;
    case 1:
        f_TestKujaraRanchActorVisibleForApproxLocation(a);
        if (a[5] == 1) {
            func_80131848(a);
        }
        if (a[1] != 0) {
            f_AdvanceActorAnimationAndStoreCompletion(a);
            f_UpdateActorScaledOffsetModelTransforms(a);
        }
        a[0x2B] = 0;
        break;
    case 2:
        if (f_TestKujaraRanchActorVisibleForApproxLocation(a)) {
            f_AdvanceActorAnimationAndStoreCompletion(a);
            f_UpdateActorScaledOffsetModelTransforms(a);
        }
        switch (a[5]) {
        case 3:
            f_BeginScriptedInteractionAudio(1, 1);
            g = g_Tomba;
            y = -0x20D0;
            H(g, 0x2E) = 0x14C1;
            H(g, 0x32) = y;
            H(g, 0x36) = 0x3A3B;
            a[0] = 9;
            H(a, 0x2E) = 0x1473;
            H(a, 0x32) = y;
            H(a, 0x36) = 0x3B26;
            H(a, 0x84) = 0x80;
            H(a, 0x86) = 0xD0;
            a[0xBE] = 1;
            H(a, 0x4A) = 0;
            H(a, 0x50) = 0x180;
            f_ApplyActorOrientationToRotation(a, 0);
            if (a[0x46] != 0x19) {
                f_SetActorModelResources(a, -1, 0);
                f_SetActorAnimation(a, 0x19, 0);
            }
            a[4] = 1;
            a[5] = 1;
            a[6] = 0;
            a[0xB] &= 0x3F;
            break;
        case 1:
            if (a[6] == 0) {
                H(a, 0x86) = 0x60;
                H(a, 0x84) = 0;
                if (a[0x46] != 0x15) {
                    f_SetActorModelResources(a, 0xE, D_80144404);
                    f_SetActorAnimation(a, 0x15, 0);
                }
                a[6]++;
            }
            break;
        }
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

s32 func_80131D14(u8 *a) {
    switch (a[0x78]) {
    case 0:
        a[0xB] &= 0x3F;
        f_SetActorAnimation(a, 0x14, 8);
        H(a, 0x72) = -0x1E00;
        H(a, 0x44) = 0xC00;
        func_80041AC0(a);
        a[0x78]++;
        break;
    case 1:
        H(a, 0x72) += 0x240;
        if (H(a, 0x72) > 0x3800) {
            H(a, 0x72) = 0x3800;
        }
        W(a, 0x30) += H(a, 0x72) << 8;
        func_80041A1C(a, 1);
        func_80041AC0(a);
        if (H(a, 0x36) >= 0x3CBE) {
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
void f_UpdateBigSackPickupActor(u8 *a)
{
    switch (a[4]) {
    case 0:
        if (f_InitializeSinglePartActorModel(a, 0xC, 0x2F) != 0) {
            break;
        }
        *(s16 *)(a + 0x80) = 0x3C;
        *(s16 *)(a + 0x82) = 0x78;
        a[0] = 1;
        *(s16 *)(a + 0x84) = 0xA0;
        *(s16 *)(a + 0x86) = 0xA0;
        a[0x29] = 0;
        *(s16 *)(a + 0x58) = 0;
        *(s16 *)(a + 0x56) = 0;
        *(s16 *)(a + 0x54) = 0;
        f_UpdateActorUnscaledModelTransforms(a);
        a[4]++;
        break;
    case 1:
        f_TestAndQueueActorForRender(a);
        break;
    case 2:
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        f_UpdateActorUnscaledModelTransforms(a);
        switch (a[5]) {
        case 0:
        case 1:
            break;
        case 2:
        case 3:
            if (g_Tomba_back != 0) {
                f_ClearBackItem();
            }
            ((u8 * (*)())func_8011B79C)(g_CurrentScriptActor_s8Array);
            f_AddItemWithMessage(0x2D, 1);
            f_DespawnGrabbedItem(a);
            f_StartEvent(0x14);
            a[4] = 3;
            break;
        }
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

extern u8 D_8014163C[];
s32 f_TestKujaraRanchActorVisibleForApproxLocation();
void func_80131F6C(u8 *a)
{
    u8 *g;

    switch (a[4]) {
    case 0:
        g = g_FileTable;
        if (f_InitializeMultiPartActorModel(a, 0x10, *(s32 *)(g + 0x54), D_8014163C) != 0) {
            break;
        }
        *(s32 *)(a + 0x3C) = *(s32 *)(g + 0x58);
        a[0xB] = 0x0;
        func_8012F41C(a, 1, 0);
        *(u8 *)(a + 0x2A) = 0x11;
        func_8012CF08(a);
        *(s16 *)(a + 0x72) = 0x0;
        *(s16 *)(a + 0x64) = 0x87;
        *(s16 *)(a + 0x66) = 0x3C;
        *(s16 *)(a + 0x74) = 0xF;
        *(s16 *)(a + 0x76) = 0x12;
        a[4]++;
        break;
    case 1:
        ((void (*)())f_TestKujaraRanchActorVisibleForApproxLocation)(a);
        if (a[0x2B] != 0) {
            a[0x2B]--;
        } else {
            if (g_UsingItem != 0 || g_ScriptedInteractionMode_u8 != 0) {
                break;
            }
            *(s16 *)(a + 0x7C) = f_AdvanceActorSkeletalAnimation(a);
            *(s16 *)(a + 0x4E) = (*(s16 *)(a + 0x4E) + D_80141B0C[*(s16 *)(a + 0x7A)]) & 0xFFF;
            if (*(s16 *)(a + 0x7C) == 1) {
                *(s16 *)(a + 0x4E) = 0;
            }
            switch (a[5]) {
            case 0:
                func_801323A4(a);
                break;
            case 1:
                func_8012D1A0(a);
                break;
            case 2:
                func_8012D424(a);
                break;
            case 3:
                func_8012D844(a);
                break;
            case 4:
                func_8012DA04(a);
                break;
            }
            a[0x29] = 0;
            a[0x5F] = 0;
            if (a[1] != 0 && D_80141B00[*(s16 *)(a + 0x7A)] != 0 && *(u16 *)(*(u8 **)(a + 0x38) + 4) == 1) {
                f_PlaySoundEffect(0x8F, 0, 0);
            }
        }
        if (a[1] != 0) {
            f_UpdateActorScaledOffsetModelTransforms(a);
        }
        break;
    case 2:
        f_TestAndQueueActorForRender(a);
        switch (a[5]) {
        case 0:
        case 4:
        case 5:
        case 6:
            if (g_UsingItem == 0 && g_ScriptedInteractionMode_u8 == 0) {
                func_8012E0A8(a);
            }
            break;
        case 1:
            func_8012F1E4(a);
            break;
        case 11:
            if (f_SpawnIceCandyPickup(a, 0, 0) != 0) {
                a[4] = 3;
                return;
            }
            a[5] = 2;
        case 2:
        case 7:
        case 8:
            func_8012E6A4(a);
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

extern s8 g_GroundFlags[];
extern s8 D_1F8001BC[];
extern s8 D_1F8001BE[];
extern s8 D_1F8001C0[];
extern s8 D_1F8001C4[];
s32 func_801322A8(void *arg0, s16 arg1, s32 arg2) {
    s32 temp_a1;
    s32 temp_lo;
    s32 temp_s1;

    temp_s1 = (s32) (-rsin(M2C_FIELD(arg0, s16 *, 0x56)) * arg1) >> 0xC;
    temp_lo = rcos(M2C_FIELD(arg0, s16 *, 0x56)) * arg1;
    *((s16 *)D_1F8001BE) = M2C_FIELD(arg0, u16 *, 0x32) + arg2;
    *((s16 *)D_1F8001C0) = M2C_FIELD(arg0, u16 *, 0x36) + temp_s1;
    temp_a1 = temp_lo >> 0xC;
    *((s16 *)D_1F8001BC) = M2C_FIELD(arg0, u16 *, 0x2E) + temp_a1;
    if (f_FindTerrainCellForActorProbe(arg0, temp_a1) != 0) {
        if (f_ResolveTerrainProbeVerticalContact() != 0) {
            if ((*((u16 *)g_GroundFlags) & 0xF00) == 0x700) {
                return 2;
            }
            M2C_FIELD(arg0, u16 *, 0x32) = (u16) (M2C_FIELD(arg0, u16 *, 0x32) + *((u16 *)D_1F8001C4));
            return 1;
        }
        /* Duplicate return node #6. Try simplifying control flow for better match */
        return 0;
    }
    return 0;
}

s32 func_8012E87C();
void func_801323A4(u8 *a)
{
    s32 v;

    if (((s16 (*)())func_8012E87C)(a, 1)) {
        func_8012F41C(a, 0, 0);
        a[5] = 1;
        a[6] = 0;
        return;
    }
    switch (a[6]) {
    case 0:
        func_8012F298(a);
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
void f_InitializeBigIcePigActor(u8 *a) {
    s32 vis;
    u8 *g;
    u8 *rec;
    s32 s;
    s32 t;
    s32 b2;
    s32 m;
    s32 x2;
    b2 = a[3];
    vis = b2 & 0x80;
    b2 &= 0x7F;
    a[3] = b2;
    g = g_FileTable;
    rec = g_BigIcePigPlacementRecords + a[3] * 12;
    if (f_InitializeMultiPartActorModel(a, 0xF, W(g, 0x5C), D_80143D48) == 0) {
        m = W(g, 0x60);
        W(a, 0x7C) = (s32)D_80144DB4;
        W(a, 0x3C) = m;
        f_SetActorAnimation(a, 0, 0);
        a[0x46] = 0;
        a[0x29] = 0;
        a[0x2B] = 0;
        a[0x5E] = 0;
        a[0xBF] = 0;
        a[0x2A] = rec[0];
        W(a, 0x2C) = H(rec, 2) << 16;
        W(a, 0x30) = H(rec, 4) << 16;
        W(a, 0x34) = H(rec, 6) << 16;
        switch (a[3]) {
        case 0:
            if (D_800BFA0A & 1) {
                H(a, 0xB8) = 0xE00;
            } else {
                H(a, 0xB8) = 0x1200;
            }
            break;
        case 1:
            if (!(D_800BFA0A & 0x10)) {
                H(a, 0xB8) = 0x1200;
            } else {
                H(a, 0xB8) = 0xE00;
            }
            break;
        }
        if (vis) {
            H(a, 0xB8) = 0xE00;
            a[5] = 3;
        } else {
            a[5] = 0;
        }
        H(a, 0xBA) = H(a, 0xBC) = H(a, 0xB8);
        s = H(a, 0xB8);
        H(a, 0x80) = s * 0x90 / 0x1000;
        H(a, 0x82) = H(a, 0x80) * 2;
        x2 = s * 0x140 / 0x1000;
        H(a, 0x84) = x2;
        t = x2 + s * 0x110 / 0x1000;
        H(a, 0x86) = t;
        f_PlaceActorOnTerrainSurface(a, t - H(a, 0x84), H(rec, 0xA), 1);
        f_ApplyActorOrientationToRotation(a, 1);
        H(a, 0x64) = -1;
        W(a, 0x10) = 0;
        W(a, 0x14) = 0;
        a[0] = 1;
        a[4]++;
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
        dx = UH(a, 0x2E) - g_TombaX_u16;
        dz = UH(a, 0x36) - g_TombaZ_u16;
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
            dx = g_TombaX_u16 - UH(a, 0x2E);
            dz = g_TombaZ_u16 - UH(a, 0x36);
            if (side != f_TestWrappedAngleSide(ratan2(-dz, dx) & 0xFFF, H(a, 0x60), 0)) {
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
            H(a, 0x40) = (rand() & 0x1F) + 0x10;
            if (a[0x46] != 0) {
                f_SetActorAnimationIfChanged(a, 0, 8);
            }
            a[6]++;
        }
        break;
    case 1:
        if (--H(a, 0x40) <= 0) {
            f_SetActorAnimationIfChanged(a, 0, 8);
            a[6]--;
        }
        break;
    }
}

/* Turns the Big Ice Pig through 180 degrees, toggles its side/plane selector, resolves the new terrain plane
 * and orientation, then returns to action selection. */
void f_UpdateBigIcePigPlaneTurn(u8 *a) {
    s32 r;
    switch (a[6]) {
    case 0:
        SH(0x62) = 0;
        SH(0x58) = 0;
        if (a[0xBE] == 0) {
            SH(0x64) = UH_1ff1(0x60) + 0x800;
        } else {
            SH(0x64) = UH_1ff1(0x60);
        }
        UH_1ff1(0x64) &= 0xFFF;
        f_SetActorAnimationIfChanged(a, 2, 8);
        a[6]++;
        break;
    case 1:
        SH(0x56) = f_StepWrappedAngleToward(SH(0x64), SH(0x56), 0x60);
        if (SH(0x64) == SH(0x56)) {
            SH(0x64) = -1;
            a[0xBE] = 1 - a[0xBE];
            SH(0x32) += 8;
            if (f_ResolveActorAreaPlanePosition(a) != 0) {
                if (a[0x29] == 0) {
                    r = f_ProbeActorTerrainAlongFacing(a, 0, (s16)(UH_1ff1(0x86) - UH_1ff1(0x84)));
                    a[0x29] = r;
                    if ((r & 0xFF) && (r & 1)) {
                        a[0x29] = r | 0x80;
                    }
                }
                if (a[0x29] & 0x80) {
                    f_ApplyTerrainProfileOrientationToActor(a);
                    SH(0x62) = (u16)g_GroundPitch;
                } else {
                    f_ApplyAreaPlaneDirectionToActor(a);
                    SH(0x62) = 0;
                }
                SH(0x60) = (u16)g_GroundYaw;
            }
            f_ApplyActorOrientationToRotation(a, 1);
            f_SetActorAnimationIfChanged(a, 0, 8);
            a[6] = 0;
            a[5] = 0;
        }
        break;
    }
}

/* Aims the linked ice projectile toward Tomba. It derives horizontal and vertical velocity from the Big Ice
 * Pig's facing and Tomba's position, selects trajectory class 1 or 2, starts the launch sound, and returns
 * that class. */
s32 f_AimBigIcePigIceProjectile(u8 *a) {
    u8 *e = *(u8 **)(a + 0x10);
    s16 dx;
    s16 dz;
    s16 d;
    u16 z;
    s32 r;
    u16 t;
    H(e, 0x48) = rcos(H(a, 0x56)) >> 4;
    H(e, 0x4C) = -rsin(H(a, 0x56)) >> 4;
    H(e, 0x60) = -0x1800;
    z = g_TombaZ_u16;
    H(e, 0x62) = 0x380;
    if (f_TestWrappedAngleSide(ratan2(-(s16)(z - UH(a, 0x36)), (s16)(g_TombaX_u16 - UH(a, 0x2E))) & 0xFFF, H(a, 0x60), 0) == a[0xBE]) {
        dx = g_TombaX_u16 - UH(e, 0x2E);
        dz = g_TombaZ_u16 - UH(e, 0x36);
        d = SquareRoot0(dx * dx + dz * dz);
        H(e, 0x4A) = -rsin(-ratan2((s16)(g_TombaY_u16 - UH(e, 0x32)), d)) >> 4;
        if (H(e, 0x4A) >= 0xB4 && (rand() & 7)) {
            UH(e, 0x4A) <<= 1;
            H(e, 0x48) >>= 2;
            H(e, 0x4C) >>= 2;
        } else {
            r = rand();
            t = UH(e, 0x4A) - 0x46;
            UH(e, 0x4A) = t + (r & 0xFF);
        }
        if (H(e, 0x4A) >= 0x80) {
            H(a, 0x66) = 2;
        } else {
            H(a, 0x66) = 1;
        }
    } else {
        H(e, 0x4A) = 0;
        H(a, 0x66) = 1;
    }
    f_PlaySoundEffect(0x8E, 0, 0);
    H(e, 0x44) = 0x3400;
    return H(a, 0x66);
}

static inline s32 pigchild(u8 *a)
{
    if (a[0xBF] == 0 || PP(a, 0x10) == 0) {
        a[0xBF] = 0;
        PP(a, 0x10) = 0;
        f_SetActorAnimationIfChanged(a, 0, 8);
        a[6] = 0;
        a[5] = 0;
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
            PP(a, 0x10) = (u8 *)f_SpawnBigIcePigIceProjectile(a, 0);
            if (PP(a, 0x10) != 0) {
                a[0xBF] = t;
            } else {
                a[0xBF] = 0;
            }
            a[6]++;
        }
        break;
    case 2:
        if (!pigchild(a)) {
            if (PP(a, 0x10)[5] == 1) {
                H(a, 0x40) = (rand() & 0xF) + 4;
                a[6]++;
            }
        }
        break;
    case 3:
        if (!pigchild(a)) {
            if (--H(a, 0x40) == 0) {
                f_SetActorAnimationIfChanged(a, 4, 8);
                f_AimBigIcePigIceProjectile(a);
                a[6]++;
            }
        }
        break;
    case 4:
        if (!pigchild(a)) {
            if (UH(PP(a, 0x38), 2) == H(a, 0x66)) {
                PP(a, 0x10)[5] = 2;
                a[0xBF] = 0;
                PP(a, 0x10) = 0;
                a[6]++;
            }
        }
        break;
    case 5:
        if (g_Tomba[0] != 1) {
            f_SetActorAnimationIfChanged(a, 1, 4);
            H(a, 0x40) = 0x3C;
            a[6] = 1;
            a[5] = 0;
        } else if (a[0x79] == 1) {
            H(a, 0x40) = 0x1E;
            f_SetActorAnimationIfChanged(a, 0, 8);
            a[6]++;
        }
        break;
    case 6:
        if (g_Tomba[0] != 1) {
            f_SetActorAnimationIfChanged(a, 1, 4);
            H(a, 0x40) = 0x3C;
            a[6] = 1;
            a[5] = 0;
        } else if (--H(a, 0x40) <= 0) {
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
                v[1] += func_80070698(0x40);
                v[3] += func_80070698(0x40);
                v[5] += func_80070698(0x40);
                f_SpawnTransientEffectAtFixedPosition(0x503, v, -0x32);
                f_SpawnTransientEffectAtFixedPosition(0x504, v, -0x32);
            }
        }
        H(a, 0xB8) += 0x20;
        if (UH(a, 0xB8) >= 0x1200) {
            H(a, 0xB8) = 0x1200;
            H(a, 0x40) = 0x14;
            a[6]++;
        }
        H(a, 0xBA) = H(a, 0xBC) = H(a, 0xB8);
        s = H(a, 0xB8);
        H(a, 0x80) = s * 0x90 / 0x1000;
        H(a, 0x82) = H(a, 0x80) * 2;
        x2 = s * 0x140 / 0x1000;
        H(a, 0x84) = x2;
        H(a, 0x86) = x2 + s * 0x110 / 0x1000;
        break;
    case 2:
        if (--H(a, 0x40) == 0) {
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
    H(a, 0x32) += 0x1E;
    if (f_ResolveActorAreaPlanePosition(a) != 0) {
        if (a[0x29] == 0) {
            t = f_ProbeActorTerrainAlongFacing(a, 0, (s16)(UH(a, 0x86) - UH(a, 0x84)));
            a[0x29] = t;
            if ((t & 0xFF) && (t & 1)) {
                a[0x29] = t | 0x80;
            }
        }
        if (a[0x29] & 0x80) {
            f_ApplyTerrainProfileOrientationToActor(a);
            H(a, 0x62) = g_GroundPitch;
        } else {
            f_ApplyAreaPlaneDirectionToActor(a);
            H(a, 0x62) = 0;
        }
        H(a, 0x60) = g_GroundYaw;
    }
}

typedef struct { s32 x, y, z; } Vec801332D0;
extern void func_80124394();
/* Handles Big Ice Pig hit shrinkage, linked projectile response, hit-count progression, completion of Melt
 * the Giant Ice, break effects, and retirement.\n\nEvent ownership atlas: completes 0x15 Melt the Giant Ice!. */
void f_UpdateBigIcePigHitSequence(u8 *a) {
    s16 v[6];
    s32 i, n;
    s32 s, x2, t;
    u8 *b;
    switch (a[6]) {
    case 0:
        if (a[0xBF] != 0 && (b = PP(a, 0x10)) != 0) {
            if (b[5] < 2 && UH(b, 0xB8) >= 0x800) {
                H(b, 0x4A) = 0;
                H(b, 0x48) = rcos(H(a, 0x56)) >> 4;
                H(b, 0x4C) = -rsin(H(a, 0x56)) >> 4;
                H(b, 0x60) = -0x1800;
                H(b, 0x62) = 0x380;
                H(b, 0x44) = 0xF80;
                b[5] = 2;
            } else {
                b[4] = 2;
            }
        }
        a[0x5E] = 1;
        a[0xBF] = 0;
        PP(a, 0x10) = 0;
        if (H(a, 0x64) != -1) {
            H(a, 0x56) = UH(a, 0x64);
            H(a, 0x64) = -1;
            a[0xBE] = f_TestWrappedAngleSide(H(a, 0x56), H(a, 0x60), 0);
            f_ApplyActorOrientationToRotation(a, 1);
        }
        f_PlaySoundEffect(0x95, 0xF, 0);
        f_SetActorAnimationIfChanged(a, 1, 8);
        if (UH(a, 0xB8) == 0x1200) {
            H(a, 0x66) = 0xE00;
        } else {
            H(a, 0x66) = 0xC00;
        }
        if (a[3] < 2) {
            u8 *g1 = (u8 *)&g_GameState;
            g1[0x19A] += 1 << (a[3] * 4);
        }
        a[6]++;
        break;
    case 1:
        if (!(g_FrameCounter_u16 & 3)) {
            i = 0;
            n = (rand() & 1) + 2;
            for (; i < n; i++) {
                do {
                    *(Vec801332D0 *)v = *(Vec801332D0 *)(a + 0x2C);
                } while (0);
                v[1] += func_80070698(0x40);
                v[3] += func_80070698(0x40);
                v[5] += func_80070698(0x40);
                f_SpawnTransientEffectAtFixedPosition(0x503, v, -0x32);
                f_SpawnTransientEffectAtFixedPosition(0x504, v, -0x32);
            }
        }
        { u16 w = UH(a, 0xB8) - 0x20;
        UH(a, 0xB8) = w;
        if (H(a, 0x66) >= w) {
            H(a, 0xB8) = UH(a, 0x66);
            if (H(a, 0x66) == 0xE00) {
                H(a, 0x40) = 8;
                a[6]++;
            } else {
                a[6] = 3;
            }
        }
        }
        if (UH(a, 0xB8) == 0) {
            H(a, 0xB8) = 1;
        }
        H(a, 0xBA) = H(a, 0xBC) = H(a, 0xB8);
        s = H(a, 0xB8);
        H(a, 0x80) = s * 0x90 / 0x1000;
        H(a, 0x82) = H(a, 0x80) * 2;
        x2 = s * 0x140 / 0x1000;
        H(a, 0x84) = x2;
        H(a, 0x86) = x2 + s * 0x110 / 0x1000;
        break;
    case 2:
        if (--H(a, 0x40) == 0) {
            a[0x5E] = 0;
            a[0x2B] = 0;
            a[0] = 1;
            a[4] = 1;
            a[7] = 0;
            a[6] = 0;
            a[5] = 0;
        }
        break;
    case 3:
        if (a[3] == 0 && f_UpdateEvent(0x15) < 0) {
            u8 *g2 = (u8 *)&g_GameState;
            g2[0x19A]--;
        }
        b = (u8 *)f_AllocateActor(0, 3, 2, 0xD);
        if (b != 0) {
            f_SpawnTransientEffectAtFixedPosition(0x504, a + 0x2C, -0x32);
            *(void (**)())(b + 0x1C) = func_80124394;
            b[0x2A] = a[0x2A];
            H(b, 0x2E) = UH(a, 0x2E);
            H(b, 0x32) = UH(a, 0x32);
            H(b, 0x36) = UH(a, 0x36);
            b[3] = 0x80;
            b[0x46] = 1 - a[0xBE];
            f_PlaySoundEffect(0x8B, 0, 0);
        }
        a[4] = 3;
        break;
    }
    H(a, 0x32) += 0x1E;
    if (f_ResolveActorAreaPlanePosition(a) != 0) {
        if (a[0x29] == 0) {
            t = f_ProbeActorTerrainAlongFacing(a, 0, (s16)(UH(a, 0x86) - UH(a, 0x84)));
            a[0x29] = t;
            if ((t & 0xFF) && (t & 1)) {
                a[0x29] = t | 0x80;
            }
        }
        if (a[0x29] & 0x80) {
            f_ApplyTerrainProfileOrientationToActor(a);
            H(a, 0x62) = g_GroundPitch_u16;
        } else {
            f_ApplyAreaPlaneDirectionToActor(a);
            H(a, 0x62) = 0;
        }
        H(a, 0x60) = g_GroundYaw_u16;
    }
}

/* Main Big Ice Pig lifecycle, dispatching initialization, active behavior phases, hit recovery, animation,
 * transforms, and cleanup for its two placement modes. */
void f_UpdateBigIcePigActor(u8 *a) {
    s32 st;
    s32 s;
    s32 t;
    st = a[4];
    switch (st) {
    case 0:
        f_InitializeBigIcePigActor(a);
        break;
    case 1:
        f_TestKujaraRanchActorVisibleForApproxLocation(a);
        if (g_ScriptedInteractionMode_u8 == 0 && g_UsingItem == 0) {
            if (a[0x2B] != 0) {
                a[0x2B]--;
            } else {
                switch (a[5]) {
                case 0:
                    f_SelectBigIcePigAction(a);
                    break;
                case 1:
                    f_UpdateBigIcePigPlaneTurn(a);
                    break;
                case 2:
                    f_UpdateBigIcePigProjectileAttack(a);
                    break;
                case 3:
                    f_UpdateBigIcePigSpawnSequence(a);
                    break;
                }
            }
            if (a[1] != 0) {
                f_AdvanceActorAnimationAndStoreCompletion(a);
                f_UpdateActorScaledOffsetModelTransforms(a);
            }
        }
        a[0x29] = 0;
        break;
    case 2:
        f_TestKujaraRanchActorVisibleForApproxLocation(a);
        switch (a[5]) {
        case 5:
        case 8:
            f_UpdateBigIcePigHitSequence(a);
            break;
        case 0:
        case 1:
        case 2:
        case 3:
        case 4:
        case 6:
        case 7:
            s = H(a, 0xB8);
            a[0x2B] = 0;
            a[0] = 1;
            a[4] = 1;
            H(a, 0x80) = (s * 0x90) / 4096;
            H(a, 0x82) = H(a, 0x80) * 2;
            t = (s * 0x140) / 4096;
            H(a, 0x84) = t;
            H(a, 0x86) = t + (s * 0x110) / 4096;
            if (H(a, 0x64) != -1) {
                a[6] = 1;
                a[5] = 1;
            } else {
                a[6] = 0;
                a[5] = 0;
            }
            a[7] = 0;
            break;
        }
        if (a[1] != 0) {
            f_AdvanceActorAnimationAndStoreCompletion(a);
            f_UpdateActorScaledOffsetModelTransforms(a);
        }
        a[0x29] = 0;
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

/* Allocates a Big Ice Pig actor for the giant-ice sequence. The encounter variant is stored with bit 7 set so
 * initialization enters the visible spawn sequence. */
u8 *f_SpawnBigIcePigActor(s32 a, s32 b) {
    u8 *p = f_AllocateActorRecordByType(3, 2, 0);

    if (p == NULL) {
        return NULL;
    }
    M2C_FIELD(p, void **, 0x1C) = f_UpdateBigIcePigActor;
    p[0x2] = 40;
    p[0x3] = (b | 0x80);
    return p;
}

extern u8 D_80141E1C[];
extern u8 D_80143E40[];
void func_80135300(u8 *a, s32 i);
void func_801351B8();
void func_80133E7C(u8 *a);
void func_80133FF4(u8 *a);
void func_80134350(u8 *a);
void func_80134998(u8 *a);
void func_80134CB4(u8 *a);
void func_80133A88(u8 *a)
{
    s8 **t;
    s32 st;
    s16 i;

    st = a[4];
    switch (st) {
    case 0:
        a[4] = 1;
        a[0x29] = 0;
        a[0x5F] = 0;
        a[0x2B] = 0;
        a[0x5E] = 0;
        a[0xBF] = 0;
        a[0x2A] = D_80141E1C[a[3] * 2];
        for (i = 2; i < 9; i++) {
            ((struct { u8 pad[0x60]; s16 h[9]; } *)a)->h[i] = 0;
        }
        func_80135300(a, 0);
        t = (s8 **)g_FileTable;
        if (f_InitializeMultiPartActorModel(a, 7, t[0x64 / 4], D_80143E40) != 0) {
            return;
        }
        WW(a, 0x3C) = (s32)t[0x68 / 4];
        H(a, 0x6A) = -1;
        a[0xB] = 0;
        if (g_PurifiedAreas & 0x10) {
            a[0] = 0x11;
            func_801351B8(a, 1);
            H(a, 0x42) = 0;
            a[5] = 1;
        } else {
            a[0] = 0x15;
            func_801351B8(a, 0);
        }
        H(WW(a, 0xC0), 0xA) = -0x400;
        H(a, 0x54) = 0;
        f_PlaceActorOnTerrainSurface(a, 0, 1, 0);
        f_ApplyActorOrientationToRotation(a, 1);
        H(a, 0x6E) = -1;
        a[0x47] = a[0xBE];
        break;
    case 1:
        if (a[5] != 0) {
            f_TestKujaraRanchActorVisibleForApproxLocation(a);
        }
        if (a[0x2B] != 0) {
            a[0x2B]--;
        } else {
            if (g_UsingItem != 0) {
                return;
            }
            if (g_ScriptedInteractionMode_u8 != 0) {
                return;
            }
            H(a, 0x68) = f_AdvanceActorSkeletalAnimation(a);
            switch (a[5]) {
            case 0:
                func_80133E7C(a);
                break;
            case 1:
                func_80133FF4(a);
                break;
            case 2:
                func_80134350(a);
                break;
            }
        }
        a[0x29] = 0;
        a[0x5F] = 0;
        if (H(a, 0x36) < 0x19FD) {
            H(a, 0x36) = 0x19FD;
        }
        if (a[1] != 0) {
            f_UpdateActorScaledOffsetModelTransforms(a);
        }
        break;
    case 2:
        f_TestAndQueueActorForRender(a);
        switch (a[5]) {
        case 0:
        case 4:
        case 5:
        case 6:
            if (g_UsingItem == 0 && g_ScriptedInteractionMode_u8 == 0) {
                H(a, 0x68) = f_AdvanceActorSkeletalAnimation(a);
                func_80134998(a);
                if (H(a, 0x36) < 0x19FD) {
                    H(a, 0x36) = 0x19FD;
                }
            }
            break;
        case 1:
            H(a, 0x68) = f_AdvanceActorSkeletalAnimation(a);
            if (a[6] == 0) {
                a[0x1B] &= 0xBF;
                func_801351B8(a, 7);
                f_AddEvilPigRobePower(8);
                f_PlaySoundEffect(0x93, 0, 0);
                a[6]++;
            }
            H(a, 0x58) = 0x800;
            H(a, 0x56) = (UH(a, 0x56) + 0x800) & 0xFFF;
            break;
        case 11:
            if (f_SpawnIceCandyPickup(a, 0, 1) != 0) {
                a[4] = 3;
                return;
            }
            a[5] = 2;
        case 2:
        case 7:
        case 8:
            func_80134CB4(a);
            break;
        }
        a[0x29] = 0;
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

void func_80133E7C(u8 *a) {
    s32 st = a[6];
    s32 st2;
    switch (st) {
    case 0:
        if ((s16)func_80135250(a, 0)) {
            H(a, 0x42) = 0x3C;
            a[7] = 0;
            a[6]++;
        }
        break;
    case 1:
        if (!(g_FrameCounter_u16 & 3)) {
            func_801354B8(a, 0);
        }
        st2 = a[7];
        switch (st2) {
        case 0:
            if (--H(a, 0x42) != 0) {
                if ((s16)func_80135250(a, 1)) {
                    H(a, 0x42) = 0x3C;
                    H(a, 0x40) = 0;
                    H(a, 0x44) = 0x1000;
                    a[7]++;
                }
            } else {
                a[5] = 2;
                a[6] = 0;
            }
            break;
        case 1:
            func_80134EBC(a, 1);
            if (--H(a, 0x42) == 0) {
                if (H(a, 0x40) == 0) {
                    if ((s16)func_80135250(a, 1)) {
                        H(a, 0x42) = 0x3C;
                        H(a, 0x40) = st2;
                        H(a, 0x44) = -0x1000;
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

void func_80133FF4(u8 *a) {
    s32 r;
    s32 hi;
    s32 t;
    s32 v;
    if (H(a, 0x42) > 0) {
        H(a, 0x42)--;
    }
    switch (a[6]) {
    case 0:
        func_80135570(a, 0);
        if (H(a, 0x42) == 0) {
            t = (s16)func_80135250(a, 0);
            if (t != 0) {
                if (t == 1) {
                    r = 8;
                    hi = 0xE;
                } else {
                    r = 3;
                    hi = 0xB;
                }
                t = rand() & 0xF;
                if (t < (s16)r) {
                    if (func_80135340(a)) {
                        H(a, 0x6E) = 0;
                        a[6] = 3;
                    } else {
                        a[6] = 4;
                        a[7] = 0;
                    }
                    H(a, 0x40) = (rand() & 0x3F) + 0x3C;
                    break;
                }
                if (t < hi) {
                    a[5] = 2;
                    a[6] = 0;
                    break;
                }
            }
        }
    case 1:
        t = rand() & 0xF;
        if (t < 4) {
            H(a, 0x40) = 0x3C;
        } else if (t < 0xD) {
            H(a, 0x40) = 0x78;
        } else {
            H(a, 0x40) = 0xD2;
        }
        t = rand();
        if ((t & 0xF) < 2) {
            func_801351B8(a, 0);
            a[6] = 2;
        } else if (t & 1) {
            H(a, 0x6E) = 0;
            a[6] = 3;
        } else {
            a[6] = 4;
            a[7] = 0;
        }
        break;
    case 2:
        func_80135570(a, 0);
        if (--H(a, 0x40) == 0) {
            func_801351B8(a, 1);
            a[6] = 0;
        }
        break;
    case 3:
        func_80135570(a, 0);
        if ((s16)func_801353C8(a, 0x80)) {
            a[6] = 4;
            a[7] = 0;
            a[0xBE] ^= 1;
        }
        break;
    case 4:
        switch (a[7]) {
        case 0:
            if (a[0xBE] == 0) {
                H(a, 0x44) = 0x600;
            } else {
                H(a, 0x44) = -0x600;
            }
            a[7]++;
        case 1:
            if (a[0x5F] != 0 && !((a[0x5F] ^ a[0xBE]) & 1)) {
                r = 0x10;
            } else {
                r = func_80134EBC(a, 0);
            }
            if (r & 0x10) {
                H(a, 0x6E) = 0;
                a[6] = 3;
            } else if (!(r & 3)) {
                a[6]++;
            } else if (!(r & 2) && f_ClassifyActorTerrainAlongFacing(a, H(a, 0x80), (s16)(HU_e890(a, 0x86) - HU_e890(a, 0x84))) == 0 &&
                       g_GroundHeight_s16 - H(a, 0x32) >= 0x259) {
                H(a, 0x6E) = 0;
                a[6] = 3;
            } else if (--H(a, 0x40) == 0) {
                a[6] = 0;
            }
            break;
        }
        break;
    case 5:
        if ((s16)func_80134EBC(a, 1)) {
            a[6] = 4;
        }
        break;
    }
}

s32 func_80134EBC(u8 *a, s32 flag);
void func_801351B8();
s32 func_80135250(void *arg0, s32 arg1);
void func_80135300(u8 *a, s32 i);
s32 func_80135340(u8 *a);
s32 func_801353C8(u8 *a, s32 sp);
void func_80135570(u8 *a, s32 k);
void func_80134350(u8 *a)
{
    s32 f = 0;
    s32 r;

    switch (a[6]) {
    case 0:
        H(a, 0x52) = 0;
        if (func_80135340(a) == 0) {
            a[6] = 2;
            a[7] = 0;
            break;
        }
        H(a, 0x6E) = 0;
        a[6]++;
    case 1:
        func_80135570(a, 0);
        if ((s16)func_801353C8(a, 0x100) != 0) {
            a[0xBE] ^= 1;
            a[7] = 0;
            a[6]++;
        }
        break;
    case 2:
        if (H(a, 0x6E) < 0) {
            if (func_80135340(a) != 0) {
                H(a, 0x6E) = 0;
            } else {
                f = 1;
            }
        } else if ((s16)func_801353C8(a, 0x100) != 0) {
            f = 1;
            a[0xBE] ^= 1;
        }
        UH(a, 0x52) += 0x10;
        UH(a, 0x58) = (UH(a, 0x58) + UH(a, 0x52)) & 0xFFF;
        if (H(a, 0x52) > 0x100) {
            H(a, 0x52) = 0x100;
        }
        switch (a[7]) {
        case 0:
            func_80135570(a, 1);
            func_801351B8(a, 2);
            func_80135300(a, 1);
            H(a, 0x4A) = -0x3800;
            H(a, 0x50) = 0x400;
            H(a, 0x40) = 0;
            H(a, 0x44) = 0;
            H(a, 0x52) = 0x40;
            a[0x5E] = 0;
            a[0xBF] = 1;
            a[0] |= 4;
            f_PlaySoundEffect(7, 0, 0);
            a[7]++;
            break;
        case 1:
            if ((s16)func_80134EBC(a, 1) != 0) {
                H(a, 0x40) = 0x1E;
                a[0xBF] = 0;
                a[7] = 2;
            } else if (H(a, 0x68) == 1) {
                func_801351B8(a, 3);
                H(a, 0x52) = 0;
            }
            break;
        case 2:
            func_80135570(a, 1);
            if (!(g_FrameCounter_u16 & 3)) {
                func_801354B8(a, 1);
            }
            if (H(a, 0x40) != 0) {
                H(a, 0x40)--;
            } else if (H(a, 0x68) == 1) {
                func_801351B8(a, 5);
                a[7]++;
            }
            break;
        case 3:
            func_80135570(a, 1);
            if (f != 0) {
                if (a[0xBE] != 0) {
                    H(a, 0x44) = -0x3200;
                } else {
                    H(a, 0x44) = 0x3200;
                }
                a[7] = 0;
                a[6]++;
            }
            break;
        }
        break;
    case 3:
        MEMBER_AT(u16, a, 0x58) = (UH(a, 0x58) + UH(a, 0x52)) & 0xFFF;
        if (!(g_FrameCounter_u16 & 3)) {
            func_801354B8(a, 1);
        }
        if (a[0x5F] == 0 || ((a[0x5F] ^ a[0xBE]) & 1)) {
            r = (s16)func_80134EBC(a, 1);
        } else {
            r = 0x10;
        }
        if (r & 0x10) {
            a[4] = 2;
            a[0] = 1;
            a[5] = 0;
            a[6] = 0;
            if (a[0xBE] == 1) {
                a[0x2B] = (H(a, 0x60) >> 8) ^ 0x80;
            } else {
                a[0x2B] = UH(a, 0x60) >> 8;
            }
            break;
        }
        if (a[0x5E] != 0) {
            a[6] = 5;
            a[7] = 0;
            H(a, 0x44) = -(H(a, 0x44) >> 3);
            break;
        }
        f = (s16)func_80135250(a, 1);
        if (f == 0 && f_ClassifyActorTerrainAlongFacing(a, 0x12C, (s16)(UH(a, 0x86) - UH(a, 0x84))) == 0 && g_GroundHeight_s16 - H(a, 0x32) > 0x258) {
            a[7] = 1;
        }
        switch (a[7]) {
        case 0:
            if (f == 1) {
                a[7] = f;
            }
            break;
        case 1:
            if (f == 0 && (r & 3)) {
                H(a, 0x42) = H(a, 0x44) >> 2;
                H(a, 0x52) = 0;
                a[7] = 0;
                a[6]++;
            }
            break;
        }
        break;
    case 4:
        func_801354B8(a, 1);
        func_801354B8(a, 1);
        func_80134EBC(a, 1);
        UH(a, 0x44) -= UH(a, 0x42);
        if ((u16)(UH(a, 0x44) + 0x1000) <= 0x2000) {
            H(a, 0x44) = 0;
            a[7] = 0;
            a[6]++;
        }
        break;
    case 5:
        switch (a[7]) {
        case 0:
            func_80135570(a, 1);
            func_801351B8(a, 3);
            H(a, 0x4A) = -0x3800;
            H(a, 0x50) = 0x400;
            H(a, 0x52) = 0x100;
            a[0x5E] = 0;
            a[0xBF] = 1;
            UH(a, 0x58) -= 0x2000;
            a[7]++;
            break;
        case 1:
            if (H(a, 0x68) == 1) {
                a[7] = 2;
                func_801351B8(a, 4);
            }
        case 2:
            UH(a, 0x58) += UH(a, 0x52);
            if (H(a, 0x58) >= 0) {
                H(a, 0x58) = 0;
                f = 1;
            }
            if ((s16)func_80134EBC(a, 1) != 0 && f != 0) {
                a[0xBF] = 0;
                func_80135300(a, 0);
                a[0] &= 0xFB;
                func_801351B8(a, 1);
                H(a, 0x42) = 0x78;
                a[5] = 1;
                a[6] = 0;
                a[7] = 0;
            }
            break;
        }
        break;
    }
}

void func_80134998(u8 *a) {
    s32 r;
    s32 t;
    s32 u;
    switch (a[6]) {
    case 0:
        func_801351B8(a, 6);
        func_80135300(a, 2);
        if (a[1] != 0) {
            f_PlaySoundEffect(0x93, 0, 0);
        }
        if (a[0] == 3 && !(a[0x1B] & 0x40)) {
            f_SpawnLinkedActorSpriteRingEffect(a, WW(a, 0xC4), -0x32, 0);
            a[0x1B] |= 0x40;
        }
        f_ApplyAreaPlaneDirectionToActor(a);
        if (H(a, 0x6E) != -1) {
            H(a, 0x6E) = -1;
            if (a[0xBE] != 0) {
                H(a, 0x56) = (g_GroundYaw_u16 + 0x800) & 0xFFF;
            } else {
                H(a, 0x56) = g_GroundYaw_u16;
            }
        }
        a[0xBF] = 1;
        t = (s16)g_GroundYaw_u16;
        u = a[0x2B];
        H(a, 0x4A) = -0x3800;
        H(a, 0x50) = 0x400;
        if (f_TestWrappedAngleSide(u << 4, t, 1) != 0) {
            H(a, 0x44) = 0x800;
        } else {
            H(a, 0x44) = -0x800;
        }
        if (f_TestWrappedAngleSide(a[0x2B] << 4, H(a, 0x56), 1) != 0) {
            H(a, 0x52) = -0x100;
        } else {
            H(a, 0x52) = 0x100;
        }
        a[0x2B] = 0;
        if (a[5] == 5) {
            f_SetActorRenderTint(a, 0xF0, 0x50, 0x50);
        }
        a[6]++;
        break;
    case 1:
        UH(a, 0x58) -= UH(a, 0x52);
        r = func_80134EBC(a, 1);
        if (r & 3) {
            if (H(a, 0x52) > 0) {
                H(a, 0x40) = (UH(a, 0x58) + 0x800) & 0xFFF;
                H(a, 0x42) = UH(a, 0x52);
            } else {
                H(a, 0x40) = 0x1000 - ((UH(a, 0x58) + 0x800) & 0xFFF);
                H(a, 0x42) = -UH(a, 0x52);
            }
            a[6]++;
        }
        break;
    case 2:
        func_80134EBC(a, 1);
        UH(a, 0x58) -= UH(a, 0x52);
        H(a, 0x40) -= UH(a, 0x42);
        if (H(a, 0x40) <= 0) {
            H(a, 0x58) = 0x800;
            H(a, 0x44) = 0;
            H(a, 0x40) = 0x64;
            a[6]++;
        }
        break;
    case 3:
        r = func_80134EBC(a, 1);
        if (H(a, 0x40) == 0) {
            if (r & 3) {
                a[6]++;
                func_801351B8(a, 2);
            }
        } else {
            UH(a, 0x40)--;
        }
        break;
    case 4:
        if (H(a, 0x68) == 1) {
            a[4] = 1;
            a[5] = 2;
            a[6] = 5;
            a[7] = 0;
            a[0xD] = 0;
            a[0x1B] &= 0xBF;
            func_80135300(a, 1);
            a[0] = 0x11;
        }
        break;
    }
}

#define W(p,o) (*(s32 *)((u8 *)(p) + (o)))
void func_80134CB4(u8 *a) {
    switch (a[6]) {
    case 0:
        a[0x1B] &= 0xBF;
        if (a[1] != 0) {
            f_PlaySoundEffect(0x93, 0, 0);
        }
        f_SetActorPartModel(W(a,0xC4), 0x19, 7);
        func_801351B8(a, 8);
        if (f_TestWrappedAngleSide(a[0x2B] << 4, H(a,0x56), 0) != 0) {
            H(a,0x48) = -rcos(H(a,0x56)) >> 4;
            H(a,0x4C) = rsin(H(a,0x56)) >> 4;
        } else {
            H(a,0x48) = rcos(H(a,0x56)) >> 4;
            H(a,0x4C) = -rsin(H(a,0x56)) >> 4;
        }
        H(a,0x4A) = -0x200;
        H(a,0x44) = 0x1000;
        if (a[5] == 8) {
            f_SetActorRenderTint(a, 0xF0, 0x50, 0x50);
        }
        a[6]++;
        break;
    case 1:
        W(a,0x2C) += H(a,0x48) * H(a,0x44);
        W(a,0x34) += H(a,0x4C) * H(a,0x44);
        W(a,0x30) += H(a,0x4A) * H(a,0x44);
        H(a,0x58) += 0x180;
        f_ResolveActorAreaPlanePosition(a);
        if (f_ClassifyActorDirectionalTerrainAlongFacing(a, 0x80, 0) != 0) {
            if (a[1] != 0) {
                f_PlaySoundEffect(0x1B, 0, 0);
                f_SpawnActorImpactEffectPair(a + 0x2C);
            }
            a[4] = 3;
        } else {
            H(a,0x4A) += 0x30;
            if (H(a,0x4A) > 0x1000) {
                H(a,0x4A) = 0x1000;
            }
        }
        break;
    }
}

s32 func_80134EBC(u8 *a, s32 flag) {
    s32 r;
    s32 t;
    W(a, 0x2C) += H(a, 0x44) * H(a, 0x48);
    W(a, 0x34) += H(a, 0x44) * H(a, 0x4C);
    r = 0;
    switch (a[0xBF]) {
    case 1:
        if (H(a, 0x4A) >= 0) {
            a[0xBF] = 2;
        }
    case 2:
        H(a, 0x4A) += H(a, 0x50);
        if (H(a, 0x4A) > 0x2800) {
            H(a, 0x4A) = 0x2800;
        }
        H(a, 0x32) += H(a, 0x4A) >> 8;
        break;
    default:
        W(a, 0x30) += H(a, 0x44) * H(a, 0x4A);
        H(a, 0x32) += 8;
        break;
    }
    f_ResolveActorAreaPlanePosition(a);
    if (H(a, 0x36) < 0x19FD && a[0xBE] == 1) {
        r = 0x10;
        H(a, 0x36) = 0x19FD;
    } else if (f_ResolveActorFacingTerrainContact(a, H(a, 0x80), 0) != 0) {
        r = 0x10;
    }
    if (a[0xBF] != 1) {
        t = f_ProbeActorTerrainAlongFacing(a, 0, (s16)(UH(a, 0x86) - UH(a, 0x84)));
        if (t == 1) {
            r |= 1;
        } else if (t == 2) {
            if (((g_GroundFlags_u16 >> 8) & 0xF) == 7) {
                a[4] = 3;
                return -1;
            }
        } else if (a[0x29] == 1) {
            r |= 2;
        }
        if (a[0xBF] == 0) {
            if (!(r & 3)) {
                a[0xBF] = 2;
                H(a, 0x4A) = 0;
                H(a, 0x50) = 0x400;
            }
        } else if (r & 3) {
            if (r & 2) {
                H(a, 0x4A) = 0;
            }
            a[0xBF] = 0;
        }
    }
    if (r & 1) {
        f_ApplyTerrainProfileOrientationToActor(a);
    } else {
        f_ApplyAreaPlaneDirectionToActor(a);
    }
    if (H(a, 0x6E) < 0) {
        if (flag == 0) {
            H(a, 0x58) = (s16)g_GroundPitch_u16 >> 2;
        }
        if (a[0xBE] != 0) {
            H(a, 0x56) = (g_GroundYaw_u16 + 0x800) & 0xFFF;
            if (flag == 0) {
                H(a, 0x58) = 0x1000 - H(a, 0x58);
            }
        } else {
            H(a, 0x56) = g_GroundYaw_u16;
        }
        H(a, 0x60) = g_GroundYaw_u16;
        H(a, 0x6C) = H(a, 0x56);
    }
    return (s16)r;
}

extern u8 D_80145770[];
extern void f_StartActorSkeletalAnimation();
extern void f_SetActorPartModel();
void func_801351B8(u8 *a, s32 b)
{
    u16 t;
    s16 hi;

    f_StartActorSkeletalAnimation(a, D_80145770, b);
    t = *(u16 *)(*(u8 **)(a + 0x38) + 4);
    hi = (s16)t >> 4;
    if ((*(u16 *)(a + 0x6A) & 0xF) != (t & 0xF)) {
        f_SetActorPartModel(*(u8 **)(a + 0xC0), 0x19, t & 0xF);
    }
    if (*(s16 *)(a + 0x6A) >> 4 != hi) {
        f_SetActorPartModel(*(u8 **)(a + 0xC4), 0x19, hi);
    }
    *(u16 *)(a + 0x6A) = t;
}

extern s8 g_TombaY[];
extern s8 g_TombaZ_s8Array[];
extern s8 g_TombaZone_s8Array[];
s32 func_80135250(void *arg0, s32 arg1) {
    s32 temp_v1;
    u8 temp_v1_2;

    if ((g_Tomba_appearanceFlags & 0x8200) || ((temp_v1_2 = *((u8 *)g_TombaZone_s8Array), (temp_v1_2 != 1)) && ((u32) (temp_v1_2 - 5) >= 3U)) || ((u32) (((M2C_FIELD(arg0, u16 *, 0x32) - *((u16 *)g_TombaY)) + 0x96) & 0xFFFF) >= 0x259U)) {
        return 0;
    }
    temp_v1 = *((u16 *)g_TombaZ_s8Array) - M2C_FIELD(arg0, u16 *, 0x36);
    if (arg1 != 0) {
        return (u32) ((temp_v1 + 0x12C) & 0xFFFF) < 0x258U;
    }
    if ((u32) ((temp_v1 + 0x1F4) & 0xFFFF) >= 0x3E8U) {
        return ((u32) ((temp_v1 + 0x320) & 0xFFFF) < 0x640U) * 2;
    }
    return 1;
}

extern s16 D_80141E04[][4];
void func_80135300(u8 *a, s32 i) {
    M2C_FIELD(a, s16 *, 0x80) = D_80141E04[i][0];
    M2C_FIELD(a, s16 *, 0x82) = D_80141E04[i][1];
    M2C_FIELD(a, s16 *, 0x84) = D_80141E04[i][2];
    M2C_FIELD(a, s16 *, 0x86) = D_80141E04[i][3];
}

extern s8 g_TombaX_s8Array[];
s32 func_80135340(u8 *a) {
    s16 dz, dx;

    if (g_Tomba_appearanceFlags & 0x8200) {
        return 0;
    }
    dx = *(u16 *)g_TombaX_s8Array - M2C_FIELD(a, u16 *, 0x2E);
    dz = *(u16 *)g_TombaZ_s8Array - M2C_FIELD(a, u16 *, 0x36);
    return f_TestWrappedAngleSide((s16)-ratan2(dz, dx), M2C_FIELD(a, s16 *, 0x56), 0) != 0;
}

#define HH(o) (*(s16 *)(a + (o)))
#define HU(o) (*(u16 *)(a + (o)))
s32 func_801353C8(u8 *a, s32 sp)
{
    switch (HH(0x6E)) {
    case 0:
        if (a[0xBE] != 0) {
            HH(0x4E) = -sp;
            HH(0x6C) = HU(0x56) - 0x800;
        } else {
            HH(0x4E) = sp;
            HH(0x6C) = HU(0x56) + 0x800;
        }
        HH(0x6E)++;
    case 1:
        HH(0x56) += HH(0x4E);
        if (a[0xBE] != 0) {
            if (HH(0x56) <= HH(0x6C)) {
                HH(0x56) = HH(0x6C);
                HH(0x6E) = -1;
                HH(0x58) = 0x1000 - HH(0x58);
                return 1;
            }
        } else {
            if (HH(0x56) >= HH(0x6C)) {
                HH(0x56) = HH(0x6C);
                HH(0x6E) = -1;
                HH(0x58) = 0x1000 - HH(0x58);
                return 1;
            }
        }
        break;
    }
    return 0;
}

extern s32 rand(void);
extern void f_PlaySoundEffect();
void func_801354B8(u8 *a, s16 b)
{
    s32 v[3];

    v[0] = *(s32 *)(a + 0x2C);
    if (b == 0) {
        v[1] = *(s32 *)(a + 0x30);
    } else {
        v[1] = *(s32 *)(a + 0x30) + (*(s16 *)(a + 0x84) << 16);
    }
    v[2] = *(s32 *)(a + 0x34);
    ((s16 *)v)[1] += (rand() & 0x7F) - 0x3F;
    ((s16 *)v)[5] += (rand() & 0x7F) - 0x3F;
    if (g_PurifiedAreas & 0x10) {
        f_SpawnTransientEffectAtFixedPosition(0, v, -0x32);
    } else {
        f_SpawnTransientEffectAtFixedPosition(0xD, v, -0x32);
    }
    f_PlaySoundEffect(0x92, 0, 0);
}

void func_80135570(u8 *a, s32 k)
{
    s32 r;

    UH(a, 0x32) += 8;
    f_ResolveActorAreaPlanePosition(a);
    f_ResolveActorFacingTerrainContact(a, H(a, 0x80), 0);
    r = a[0x29];
    r |= f_ProbeActorTerrainAlongFacing(a, 0, (s16)(UH(a, 0x86) - UH(a, 0x84)));
    if (r) {
        f_ApplyTerrainProfileOrientationToActor(a);
    } else {
        f_ApplyAreaPlaneDirectionToActor(a);
    }
    if (H(a, 0x6E) < 0) {
        if (k == 0) {
            H(a, 0x58) = g_GroundPitch >> 2;
        }
        if (a[0xBE] != 0) {
            H(a, 0x56) = (g_GroundYaw_u16 + 0x800) & 0xFFF;
            if (k == 0) {
                H(a, 0x58) = 0x1000 - UH(a, 0x58);
            }
        } else {
            H(a, 0x56) = g_GroundYaw_u16;
        }
        H(a, 0x60) = g_GroundYaw_u16;
        H(a, 0x6C) = UH(a, 0x56);
    }
}

void f_CompleteKujaraReflectorPegBreak(void *arg0);
/* Lifecycle for the first Kujara reflector/peg progression actor; its break states spawn effects and advance
 * the shared peg-progress low byte. */
void f_UpdateKujaraReflectorPegActor(u8 *a)
{
    s32 v;

    switch (a[4]) {
    case 0:
        if (f_InitializeSinglePartActorModel(a, 0xC, 6) != 0) {
            break;
        }
        a[0xB] = 0xF;
        a[0xD] |= 4;
        (*(u8 **)(a + 0xC0))[0x3F] = 0xC;
        *(s16 *)(a + 0x80) = 0x7F;
        *(s16 *)(a + 0x82) = 0xFE;
        *(s16 *)(a + 0x84) = 0xBE;
        *(s16 *)(a + 0x86) = 0x114;
        a[0] = 1;
        a[0x29] = 0;
        a[0x2A] = 0;
        a[4]++;
        f_PlaceActorOnTerrainSurface(a, *(s16 *)(a + 0x86) - *(s16 *)(a + 0x84), 0, 0);
        break;
    case 1:
        ((void (*)())func_80121C70)(a);
        v = a[1];
        goto tail;
    case 2:
        switch (a[5]) {
        case 0:
        case 1:
            break;
        case 2:
            f_CompleteKujaraReflectorPegBreak(a);
            a[4] = 3;
            return;
        case 3:
            *(s16 *)(a + 0x58) += 0x200;
            *(s16 *)(a + 0x32) += 0x20;
            if (f_ResolveActorAreaPlanePosition(a) == 0) {
                return;
            }
            if (f_ProbeActorTerrainAlongFacing(a, 0, (s16)(*(u16 *)(a + 0x86) - *(u16 *)(a + 0x84)))) {
                f_CompleteKujaraReflectorPegBreak(a);
                a[4] = 3;
                return;
            }
            break;
        }
        v = f_TestAndQueueActorForRender(a);
    tail:
        if (v) {
            f_UpdateActorUnscaledModelTransforms(a);
        }
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

/* Spawns the reflector/peg break effects and increments ReflectorKujaraWashForestPegsProgress when the linked
 * completion helper succeeds. */
void f_CompleteKujaraReflectorPegBreak(void *arg0) {
    s32 temp_s1;

    temp_s1 = arg0 + 0x2C;
    f_SpawnEffectTemplateInstances(M2C_FIELD(M2C_FIELD(arg0, void **, 0xC0), s32 *, 0x40), temp_s1, 0x700, 0x18);
    f_PlaySoundEffect(0xC, 0, 0);
    M2C_FIELD(arg0, u16 *, 0x32) = (u16) (M2C_FIELD(arg0, u16 *, 0x32) + 0x64);
    f_SpawnEffectTemplateInstances(M2C_FIELD(M2C_FIELD(arg0, void **, 0xC0), s32 *, 0x40), temp_s1, 0x800, -0x7FE8);
    f_PlaySoundEffect(0xC, 0, 0);
    if (f_SpawnKujaraReflectorRewardPickup(arg0) != 0) {
        g_GameState.pad1[0x157] += 1;
    }
}

#define M (*(u8 **)(a + 0xFC))
s32 func_80135910(u8 *a) {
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

s32 func_80135AC4(u8 *a)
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
        t = W(a, 0x14);
        W(a, 0x14) = W(g, 0x58);
        W(g, 0x58) = t;
        f_SetActorAnimation(a, 0x16, 4);
        H(a, 0x40) = 0;
        a[0x78]++;
    case 1:
        H(a, 0x36) = 0x238C - H(a, 0x40) * 9;
        H(a, 0x2E) = 0x10C2 - H(a, 0x40) / 3;
        if (++H(a, 0x40) >= 0x12) {
            a[0x78]++;
        }
    case 2:
        if (a[0x79] != 1) {
            break;
        }
        c = g_CameraState_u8Array;
        c[0x64] = 1;
        W(c, 0x38) = 0x12E00000;
        W(c, 0x3C) = 0xE4B90000;
        W(c, 0x40) = 0x24270000;
        H(c, 0x6E) = 0x130;
        H(c, 0x70) = 0x1060;
        c[0x66] = 0;
        H(c, 0x6C) = 0x700;
        dx = U(a, 0x2E) - (u16)g_TombaX;
        dz = U(a, 0x36) - (u16)g_TombaZ;
        H(a, 0x64) = ratan2(dz, dx) & 0xFFF;
        H(a, 0x66) = SquareRoot0(dx * dx + dz * dz);
        H(a, 0x50) = -0x800;
        H(a, 0x68) = U(a, 0x64) + 0x1180;
        f_SetActorAnimation(a, 0x17, 4);
        a[0x78]++;
        break;
    case 3:
        t2 = (ratan2(H(a, 0x36) - g_TombaZ, g_TombaX - H(a, 0x2E)) & 0xFFF) + 0x300;
        H(a, 0x56) += 0x10;
        if (H(a, 0x56) >= t2) {
            H(a, 0x56) = t2;
        }
        H(a, 0x50) += 0x38;
        if (H(a, 0x50) >= -0x400) {
            H(a, 0x50) = -0x400;
        }
        W(a, 0x30) += H(a, 0x50) << 8;
        if (H(a, 0x32) < -0x1BBB) {
            H(a, 0x32) = -0x1BBC;
            H(a, 0x50) = 0;
            return 1;
        }
        p = *(u8 **)(a + 0x14);
        H(p, 0x2E) = U(a, 0x2E) + 0x11;
        H(p, 0x32) = U(a, 0x32) + 0x11;
        H(p, 0x36) = U(a, 0x36) + 0x11;
        H(p, 0x56) = U(a, 0x56);
        H(p, 0x58) = U(a, 0x58);
        break;
    }
    return 0;
}

extern u8 *g_CurrentScriptActor;
static inline void dcc_trail(u8 *a)
{
    s16 v[6];
    u8 *c = P_7be1(a, 0x14);
    u8 *e;
    s32 r;
    s32 q;

    H(c, 0x2E) = UH(a, 0x2E) + 0x11;
    H(c, 0x32) = UH(a, 0x32) + 0x11;
    H(c, 0x36) = UH(a, 0x36) + 0x11;
    H(c, 0x56) = UH(a, 0x56);
    H(c, 0x58) = UH(a, 0x58);
    v[1] = UH(a, 0xAC) + (-H(a, 0x98) >> 4);
    v[3] = UH(a, 0xB0) + (-H(a, 0x9E) >> 4) + (rand() & 0x1F);
    r = rand() & 0x3F;
    q = UH(a, 0xB4) + (-H(a, 0xA4) >> 4) + 0x20;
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
s32 func_80135DCC(u8 *a)
{
    u8 *t = g_CurrentScriptActor;
    s32 z;
    s32 m;
    s32 w;
    u8 *g;
    s32 q, r;
    s32 d;

    H(t, 0x56) = ratan2(-(s16)(UH(a, 0x36) - UH(t, 0x36)), (s16)(UH(a, 0x2E) - UH(t, 0x2E))) & 0xFFF;
    r = ratan2(-(s16)(UH(a, 0x36) - g_TombaZ_u16), (s16)(UH(a, 0x2E) - g_TombaX_u16));
    g = g_Tomba;
    H(g, 0x56) = r & 0xFFF;
    if ((g_FrameCounter_u16 & 0xF) == 0) {
        f_PlaySoundEffect(0x38, 0xD, 0);
    }
    switch (a[0x78]) {
    case 0:
        UH(a, 0x50) += 0x50;
        H(a, 0x32) = (rsin(H(a, 0x50)) >> 6) - 0x1BBC;
        UH(a, 0x44) += 0x80;
        if (H(a, 0x44) >= 0x4000) {
            H(a, 0x44) = 0x4000;
        }
        UH(a, 0x64) += H(a, 0x44) >> 8;
        UH(a, 0x66) -= 1;
        H(a, 0x2E) = g_TombaX_u16 + rcos(H(a, 0x64)) * H(a, 0x66) / 4096;
        m = rsin(H(a, 0x64)) * H(a, 0x66) / 4096;
        d = g_TombaZ_u16;
        z = d + m;
        q = (s16)g_TombaX_u16 - H(a, 0x2E);
        d = (s16)z - (s16)d;
        H(a, 0x36) = z;
        w = ratan2(d, q) + 0x300;
        w -= H(a, 0x44) >> 7;
        H(a, 0x56) = w;
        if (H(a, 0x68) <= H(a, 0x64)) {
            a[0] = 2;
            H(a, 0x4A) = 0;
            H(a, 0x4C) = H(a, 0x44) / 2;
            a[0x78]++;
        }
        dcc_trail(a);
        break;
    case 1:
        if ((s16)g_TombaZ_u16 <= H(a, 0x36)) {
            f_StartTombaScriptedAnimation(g, 0xC4, 8);
            f_SetActorAnimationIfChanged(g_CurrentScriptActor, 0xD, 8);
            a[0x78]++;
        }
    case 2:
        UH(a, 0x4A) += 0x158;
        if (H(a, 0x4A) >= 0x5000) {
            H(a, 0x4A) = 0x5000;
        }
        UH(a, 0x2E) += 0xC;
        W(a, 0x30) -= H(a, 0x4A) << 8;
        W(a, 0x34) += H(a, 0x4C) << 8;
        UH(a, 0x56) -= 0x20;
        UH(a, 0x58) -= 0x18;
        dcc_trail(a);
        if (H(a, 0x32) < -0x2327) {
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
s32 func_8013632C(u8 *a)
{
    u8 *b;
    u8 *e;
    S808 *g;
    s16 t;

    switch (a[0x78]) {
    case 0:
        f_StartTombaScriptedAnimation(g_Tomba, 0xCF, 0);
        e = f_SpawnAreaLinkedItemPickupActor(a, 0x2D);
        g = &g_SceneState_S808;
        g->p3C = e;
        if (e != 0) {
            *(s16 *)(e + 0x60) = 0x30;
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
extern u8 g_SceneState_u8Array[];
#define H(p, o) (*(s16 *)((u8 *)(p) + (o)))
/* Runs Santa's Kujara Ranch conversation scripts and Big Sack handoff phases, selecting dialogue from sack
 * ownership and event state. */
void f_UpdateSantaBringTheBigSackConversation(u8 *a)
{
    u8 *g;
    u8 *t;
    u8 *p;
    u8 v;
    u8 *q;

    switch (a[5]) {
    case 0:
        f_TestAndQueueActorForRender(a);
        if (a[0x2B] == 3) {
            f_BeginScriptedInteractionAudio(1, 1);
            f_LoadActorScript(a, D_80141E20);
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
                g = (u8 *)&g_GameState;
                if (g[0x271] != 0) {
                    f_LoadActorScript(a, D_80141ED8);
                } else {
                    if (g[0x190] != 0) {
                        t = D_80141EC0;
                    } else {
                        t = D_80141E30;
                        g[0x190] = 1;
                    }
                    f_LoadActorScript(a, t);
                }
                a[0x70] = 2;
                a[6]++;
                break;
            case 1:
                if (g_EventBringTheBigSack == 0xFF) {
                    f_LoadActorScript(a, D_80141F50);
                    p = g_SpawnedPickup;
                    a[0x70] = 2;
                    *(u8 **)(a + 0x14) = p;
                    a[6]++;
                } else {
                    a[5] = 0;
                }
                break;
            case 2:
                f_LoadActorScript(a, D_80142078);
                a[0x70] = 2;
                a[6]++;
                break;
            case 3:
                f_LoadActorScript(a, D_80142098);
                a[0x70] = 2;
                a[6]++;
                break;
            case 4:
                p = g_SceneState_u8Array;
                if (*(u8 **)(p + 0x58) != NULL) {
                    (*(u8 **)(p + 0x58))[4] = 2;
                    (*(u8 **)(p + 0x58))[5] = 0;
                }
                a[4] = 2;
                v = 0x10;
                goto set;
            }
        }
        if (a[6] == 3) {
            H(a, 0x50) += 0x20;
            H(a, 0x32) = rsin(H(a, 0x50)) / 64 - 0x1BBC;
            q = *(u8 **)(a + 0x14);
            H(q, 0x2E) = H(a, 0x2E) + 0x11;
            H(q, 0x32) = H(a, 0x32) + 0x11;
            H(q, 0x36) = H(a, 0x36) + 0x11;
            H(q, 0x56) = H(a, 0x56);
            H(q, 0x58) = H(a, 0x58);
        }
        break;
    }
    a[8] = 0x10;
    a[9] = 0x10;
    f_RunActorScriptInterpreter(a);
    f_AdvanceActorAnimationAndStoreCompletion(a);
    if (a[0x47] != 0) {
        a[8] = 0x10;
        a[9] = 0x10;
        return;
    }
    v = 0xF;
set:
    a[8] = v;
    a[9] = v;
}

extern u8 D_8013FBDC[];
static inline s32 santa_setup(u8 *a, u8 *g)
{
    u8 *e;

    a[0x47] = 0;
    if (g_FreeModelPartCount == 0) {
        return 0;
    }
    a[9] = 0x10;
    e = f_AllocateActorModelPart();
    *(u8 **)(a + 0xFC) = e;
    *(s16 *)(e + 6) = 7;
    *(s16 *)(e + 0) = 0;
    *(s16 *)(e + 2) = 0;
    *(s16 *)(e + 4) = 0;
    *(s16 *)(e + 0x38) = 0x1000;
    *(s16 *)(e + 0x3A) = 0x1000;
    *(s16 *)(e + 0x3C) = 0x1000;
    f_SetActorPartModel(e, 1, 0x13);
    *(s32 *)(a + 0x3C) = *(s32 *)(g + 0x10);
    *(u8 **)(a + 0x7C) = D_80017FE8;
    if (D_800BFA00 != 0) {
        f_SetActorAnimation(a, 0xC3, 0);
    } else {
        f_SetActorAnimation(a, 0xC1, 0);
    }
    *(s32 *)(a + 0x2C) = 0x11940000;
    *(s32 *)(a + 0x30) = 0xE5440000;
    *(s32 *)(a + 0x34) = 0x24DF0000;
    a[0x7B] = 0;
    *(s16 *)(a + 0x56) = 0x800;
    return 1;
}
/* Main Santa lifecycle for Bring the Big Sack, including multipart initialization, first-visit state,
 * conversation dispatch, rendering, and cleanup. */
void f_UpdateSantaBringTheBigSackActor(u8 *a)
{
    u8 *g;

    switch (a[4]) {
    case 0:
        g = g_FileTable;
        if (f_InitializeMultiPartActorModel(a, 0xF, *(s32 *)(g + 0x3C), D_8013FBDC) != 0) {
            break;
        }
        *(s32 *)(a + 0x3C) = *(s32 *)(g + 0x38);
        f_InitializeActorScript(a, D_80144404, D_800A3D18);
        a[0] = 9;
        *(s16 *)(a + 0x80) = 0x64;
        *(s16 *)(a + 0x82) = 0xC8;
        *(s16 *)(a + 0x84) = 0x90;
        a[0xB] = 0;
        *(s16 *)(a + 0x86) = 0x110;
        a[0x2B] = 0;
        a[0x29] = 0;
        *(s16 *)(a + 0x58) = 0;
        *(s16 *)(a + 0x56) = 0;
        *(s16 *)(a + 0x54) = 0;
        if (a[3] == 0 && !santa_setup(a, g)) {
            break;
        }
        a[4]++;
        break;
    case 1:
        if (a[3] == 0) {
            f_UpdateSantaBringTheBigSackConversation(a);
        }
        if (a[1] != 0) {
            f_UpdateActorScaledOffsetModelTransforms(a);
        }
        a[0x2B] = 0;
        break;
    case 2:
        break;
    case 3:
        if (a[3] == 0) {
            a[9] = 0x10;
        }
        f_DestroyActor(a);
        break;
    }
}

s32 func_80136AC8(void *arg0) {
    M2C_FIELD(arg0, u8 *, 0x47) = (u8) M2C_FIELD(arg0, u8 *, 0x72);
    return 1;
}

extern u8 D_800BFAE2;
extern u8 D_801420B0[];
extern u8 D_801420F0[];
extern u8 D_80142180[];
extern u8 D_801420C0[];
extern u8 D_80142190[];
void func_80136ADC(u8 *a) {
    u8 *g;
    s32 f;
    s32 n;
    s32 st = a[5];
    switch (st) {
    case 0:
        if (f_TestAndQueueActorForRender(a) == 0) return;
        if (a[0x2B] == 3) {
            f_BeginScriptedInteractionAudio(1, 1);
            f_LoadActorScript(a, D_801420B0);
            a[0x70] = 2;
            a[6] = 0;
            a[5]++;
        }
        break;
    case 1:
        a[1] = st;
        f_QueueClass2Or9ActorForRender(a);
        if (a[0x70] == 0xFF) {
            switch (a[6]) {
            case 0:
                g = (u8 *)&g_GameState;
                f = g[0x197];
                if (!(f & 0x40)) {
                    if (!(f & 4)) {
                        g[0x197] = f | 4;
                        f_LoadActorScript(a, D_801420F0);
                    } else {
                        a[0x7A] = 5;
                        f_LoadActorScript(a, D_80142180);
                    }
                    n = 2;
                } else {
                    if (!(f & 0x10)) {
                        g[0x197] = f | 0x10;
                        a[0x7A] = 6;
                    } else {
                        a[0x7A] = 7;
                    }
                    f_LoadActorScript(a, D_801420C0);
                    n = a[6] + 1;
                }
                goto set;
            case 1:
                a[5] = 0;
                break;
            case 2:
                if (D_800BFAE2 != 0) {
                    f_LoadActorScript(a, D_80142190);
                } else {
                    f_LoadActorScript(a, D_800A3E38);
                }
                n = 1;
            set:
                a[6] = n;
                a[0x70] = 2;
                break;
            }
        }
        break;
    }
    f_RunActorScriptInterpreter(a);
    f_AdvanceActorAnimationAndStoreCompletion(a);
}

extern u8 D_8013FCCC[];
extern u8 D_8013FC54[];
void func_80136CB8(u8 *a)
{
    u8 *g;
    u8 *st;
    u8 *tbl;

    switch (a[4]) {
    case 0:
        st = (u8 *)&g_GameState;
        if (!((*(u16 *)(st + 0x5E6) >> st[0]) & 1)) {
            tbl = D_8013FC54;
        } else {
            tbl = D_8013FCCC;
        }
        g = g_FileTable;
        if (f_InitializeMultiPartActorModel(a, 0xF, *(s32 *)(g + 0x3C), tbl) != 0) {
            break;
        }
        *(s32 *)(a + 0x3C) = *(s32 *)(g + 0x38);
        f_InitializeActorScript(a, D_80144404, D_800A3D18);
        a[0] = 9;
        *(s16 *)(a + 0x80) = 0x64;
        *(s16 *)(a + 0x82) = 0xC8;
        *(s16 *)(a + 0x84) = 0x90;
        a[0xB] = 0;
        *(s16 *)(a + 0x86) = 0x154;
        a[0x2B] = 0;
        a[0x29] = 0;
        *(s16 *)(a + 0x58) = 0;
        *(s16 *)(a + 0x56) = 0;
        *(s16 *)(a + 0x54) = 0;
        if (a[3] == 0) {
            a[0x7B] = 2;
            *(s32 *)(a + 0x2C) = 0x09DF0000;
            *(s32 *)(a + 0x30) = 0xD3BC0000;
            *(s32 *)(a + 0x34) = 0x2EDA0000;
            a[0x2A] = 0x19;
            *(s16 *)(a + 0x56) = 0;
        }
        f_SetActorAnimation(a, a[0x7B], 0);
        a[4]++;
        break;
    case 1:
        if (a[3] == 0) {
            func_80136ADC(a);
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

s32 func_80136E68(u8 *a)
{
    u8 *p;

    switch (a[0x78]) {
    case 0:
        func_80120260(a, 2);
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
#define H_d43e(o) (*(s16 *)(a + (o)))
void func_80136F24(u8 *a)
{
    switch (a[6]) {
    case 0:
        H_d43e(0x40) = 0x1E;
        a[6]++;
        break;
    case 1:
        H_d43e(0x32) -= 4;
        H_d43e(0x36) += 4;
        H_d43e(0x54) += 0x10;
        if (--H_d43e(0x40) == 0) {
            H_d43e(0x40) = 0x1E;
            a[6]++;
            f_StartActorSkeletalAnimation(a, D_80145910, 3);
        } else if (!(g_FrameCounter_u16 & 7)) {
            f_PlaySoundEffect(0x96, 0, -0x14);
        }
        break;
    case 2:
        if (--H_d43e(0x40) == 0) {
            H_d43e(0x40) = 0xA;
            a[0xBF] = 1;
            a[6]++;
            f_StartActorSkeletalAnimation(a, D_80145910, 0);
            f_PlaySoundEffect(0x97, 0, -0x14);
        } else if (!(g_FrameCounter_u16 & 7)) {
            f_PlaySoundEffect(0x96, 0, -0x14);
        }
        break;
    case 3:
        H_d43e(0x32) += 0xC;
        H_d43e(0x36) -= 0xC;
        H_d43e(0x54) -= 0x30;
        if (--H_d43e(0x40) == 0) {
            H_d43e(0x40) = 0x78;
            a[0xBF] = 0;
            a[6]++;
            f_StartActorSkeletalAnimation(a, D_80145910, 2);
        }
        break;
    case 4:
        if (--H_d43e(0x40) == 0) {
            H_d43e(0x40) = 0x1E;
            a[6] = 0;
        } else if (!(g_FrameCounter_u16 & 0xF)) {
            f_PlaySoundEffect(0x96, 0, -0x14);
        }
        break;
    }
}

void func_80137108(u8 *a) {
    switch (a[5]) {
    case 0:
        if (D_800BF9BB == 0) {
            a[5]++;
            f_StartActorSkeletalAnimation(a, D_80145910, 0);
            H(a, 0x54) = -0x300;
        } else {
            a[5] = 6;
            f_StartActorSkeletalAnimation(a, D_80145910, 4);
            H(a, 0x56) = 0xC00;
            H(a, 0x54) = 0x1C0;
            H(a, 0x4E) = 0;
        }
        break;
    case 1:
        if (D_800BF9BB == 2) {
            a[5]++;
            f_StartActorSkeletalAnimation(a, D_80145910, 3);
            H(a, 0x56) = 0x400;
            H(a, 0x54) = 0x1C0;
            f_PlaySoundEffect(0x97, 0, -0x14);
        }
        break;
    case 2:
        if (D_800BF9BB == 3) {
            H(a, 0x4A) = -0x800;
            H(a, 0x50) = 0x80;
            a[5]++;
            H(a, 0x60) = UH(a, 0x32);
        }
        break;
    case 3:
        WW(a, 0x30) += H(a, 0x4A) << 8;
        H(a, 0x4A) += UH(a, 0x50);
        if (H(a, 0x4A) > 0) {
            H(a, 0x50) = 0x100;
        }
        if (H(a, 0x32) >= H(a, 0x60)) {
            a[5]++;
            H(a, 0x32) = UH(a, 0x60);
        }
        break;
    case 4:
        f_StartActorSkeletalAnimation(a, D_80145910, 1);
        H(a, 0x56) = 0xC00;
        a[5]++;
        break;
    case 5:
        if (D_800BF9BB == 4) {
            if (a[0x18] != 0) {
                f_StartActorSkeletalAnimation(a, D_80145910, 2);
                a[5]++;
            }
        }
        if ((g_FrameCounter_u16 & 0xF) == 0) {
            f_PlaySoundEffect(0x96, 0, -0x14);
        }
        break;
    case 6:
        func_80136F24(a);
        break;
    }
    if (a[0xBF] == 0) {
        a[0x18] = f_AdvanceActorSkeletalAnimation(a);
    }
}

void func_80137378(u8 *a)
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

void func_80137514(u8 *a)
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
        func_80137378(a);
        break;
    }
    if (a[0xBF] == 0) {
        a[0x18] = f_AdvanceActorSkeletalAnimation(a);
    }
}

extern u8 D_80143E78[];
void func_80137748(u8 *a)
{
    u8 *g;

    switch (a[4]) {
    case 0:
        g = g_FileTable;
        if (f_InitializeMultiPartActorModel(a, 5, *(s32 *)(g + 0x98), D_80143E78) != 0) {
            break;
        }
        *(s32 *)(a + 0x3C) = *(s32 *)(g + 0x9C);
        f_StartActorSkeletalAnimation(a, D_80145910, 0);
        *(s16 *)(a + 0x54) = 0;
        *(s16 *)(a + 0x56) = 0;
        *(s16 *)(a + 0x58) = 0;
        a[0xBF] = 0;
        a[4]++;
        break;
    case 1:
        switch (a[3]) {
        case 0:
            func_80137108(a);
            break;
        case 1:
            func_80137514(a);
            break;
        }
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        f_UpdateActorScaledOffsetModelTransforms(a);
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

#define SW(o) (*(s32 *)(a + (o)))
/* Runs Kujara's Favorite reward mode 0: initializes reduced scale, raises and oscillates the actor from its
 * stored origin, grows it to full presentation scale, then switches to idle-hover mode 1. */
void f_UpdateKujarasFavoriteRewardEmergence(u8 *a) {
    switch (a[5]) {
    case 0:
        a[5]++;
        a[0x5E] = 1;
        SH(0x4E) = 0;
        UH_1ff1(0xB8) = 0;
        UH_1ff1(0xBA) = 0;
        UH_1ff1(0xBC) = 0;
        *(s16 *)(PW(0xC4) + 0x38) = 0x800;
        *(s16 *)(PW(0xC4) + 0x3A) = 0x800;
        *(s16 *)(PW(0xC4) + 0x3C) = 0x800;
    case 1:
        SH(0x32) -= 0xC;
        SH(0x2E) = UH_1ff1(0x60);
        SH(0x36) = UH_1ff1(0x64);
        SH(0x44) = (rsin(SH(0x4E)) * 0x60) >> 4;
        SH(0x4E) += 0x40;
        SW(0x2C) += SH(0x48) * SH(0x44);
        SW(0x34) += SH(0x4C) * SH(0x44);
        if (SH(0x32) < -0x2B75) {
            SH(0x32) = -0x2B76;
            if ((UH_1ff1(0x4E) & 0xFFF) == 0) {
                a[3] = 1;
                a[5] = 0;
            }
        }
        if (UH_1ff1(0xB8) < 0x1C00) {
            UH_1ff1(0xB8) += 0x100;
            UH_1ff1(0xBA) += 0x100;
            UH_1ff1(0xBC) += 0x100;
        }
        break;
    }
    f_TestAndQueueActorForRenderWithYOffset(a, (s16)(g_TombaY_u16 - UH_1ff1(0x32)));
    f_UpdateActorScaledModelTransforms(a);
}

#define H(p,o) (*(s16 *)((u8 *)(p) + (o)))
#define U(p,o) (*(u16 *)((u8 *)(p) + (o)))
#define W(p,o) (*(s32 *)((u8 *)(p) + (o)))
/* Runs Kujara's Favorite reward mode 1, cycling a four-phase angle counter to hover around the stored origin
 * while rotating its linked decorative model part. */
void f_UpdateKujarasFavoriteRewardIdleHover(u8 *a) {
    s32 d;
    s32 t;
    s32 u;
    switch (a[5]) {
    case 0:
        H(a,0xB8) = 0x1C00;
        H(a,0xBA) = 0x1C00;
        H(a,0xBC) = 0x1C00;
        H(a,0x80) = 0x50;
        H(a,0x82) = 0xA0;
        H(a,0x84) = 0xA0;
        a[5] = 1;
        a[0x5E] = 0;
        H(a,0x4E) = 0;
        H(a,0x86) = 0xAE;
    case 1:
        if (++H(a,0x4E) >= 0x20) {
            a[5]++;
        }
        break;
    case 2:
        if (--H(a,0x4E) < -0x1F) {
            a[5]++;
        }
        break;
    case 3:
        if (++H(a,0x4E) >= 0) {
            a[5] = 1;
        }
        break;
    }
    H(a,0x32) = U(a,0x62);
    d = -0x2B76 - H(a,0x62);
    u = rcos(H(a,0x4E)) * d;
    H(a,0x2E) = U(a,0x60);
    H(a,0x36) = U(a,0x64);
    W(a,0x30) += u << 4;
    t = (rsin(H(a,0x4E)) * d) >> 4;
    W(a,0x2C) += H(a,0x48) * t;
    W(a,0x34) += H(a,0x4C) * t;
    H(*(u8 **)(a + 0xC4),0xC) = -H(a,0x4E);
    if (f_TestAndQueueActorForRenderWithYOffset(a, (s16)(*(u16 *)g_TombaY - U(a,0x32))) != 0) {
        f_UpdateActorScaledModelTransforms(a);
    }
}

/* Runs Kujara's Favorite reward mode 2. It stages Tomba and the reward for the lift animation, queues the
 * item-0x2E message while removing the temporary inventory copy, moves the reward to its destination, and
 * advances KujaraLiftProgress from 1 through 3. */
void f_RunKujarasFavoriteLiftDeliverySequence(u8 *a)
{
    u8 *g = g_Tomba;
    u8 *h = g_CameraState_u8Array;
    s32 x, y, z;
    s32 n;

    switch (a[5]) {
    case 0:
        if (f_StepActorYawTowardAngle(g, -0x400, 0x100) != 0) {
            a[5]++;
        }
        f_PositionActorFromModelParts(a, 1, W(g, 0xDC), 0, a + 0x60);
        break;
    case 1:
        h[0x64] = 8;
        a[5]++;
        g[5] = 0;
        g[6] = 0;
        g[7] = 0;
        H(a, 0x60) = 0;
        H(a, 0x62) = 0;
        H(a, 0x64) = 0;
    case 2:
        g_ScriptedButtonsHeld = 0x20;
        if (H(g, 0x36) >= 0x3189) {
            g_ScriptedButtonsHeld = 0;
            g[5] = 0x1E;
            g[6] = 2;
            g[7] = 0;
            a[5]++;
        }
        f_PositionActorFromModelParts(a, 1, W(g, 0xDC), 0, a + 0x60);
        f_SetCameraFocusPosition(g + 0x2C);
        break;
    case 3:
        if (f_StepActorYawTowardAngle(g, 0x800, 0x100) != 0) {
            g[5] = 0x21;
            g[6] = 0;
            f_SetTombaAnimationIfChanged(g, 0x73, 6);
            H(a, 0x40) = 0x1E;
            a[5]++;
        }
        f_PositionActorFromModelParts(a, 1, W(g, 0xDC), 0, a + 0x60);
        break;
    case 4:
        if (--H(a, 0x40) == -1) {
            a[5]++;
        }
        f_PositionActorFromModelParts(a, 0, W(g, 0xDC), W(g, 0xD0), 0);
        break;
    case 5:
        H(a, 0x40) = 0x20;
        H(a, 0x48) = ((0x920 - H(a, 0x2E)) << 8) / H(a, 0x40);
        H(a, 0x4A) = ((-0x2BFC - H(a, 0x32)) << 8) / H(a, 0x40);
        H(a, 0x4C) = ((0x31A8 - H(a, 0x36)) << 8) / H(a, 0x40);
        H(a, 0x50) = -0x1800;
        H(a, 0x52) = 0x180;
        f_QueueItemMessage(0x2E, 6);
        f_RemoveItemWithoutMessage(0x2E, 1);
        D_800BF9BB = 1;
        a[5]++;
    case 6:
        W(a, 0x2C) += H(a, 0x48) << 8;
        W(a, 0x30) += H(a, 0x4A) << 8;
        W(a, 0x34) += H(a, 0x4C) << 8;
        W(a, 0x30) += H(a, 0x50) << 8;
        H(a, 0x50) += UH(a, 0x52);
        if (--H(a, 0x40) == -1) {
            a[5]++;
            H(a, 0x40) = 0x2D;
            D_800BF9BB = 2;
            f_SetTombaAnimationIfChanged(g, 2, 0);
        }
        break;
    case 7:
        if (--H(a, 0x40) == -1) {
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
void f_RunKujarasFavoritePostLiftExitSequence(u8 *a)
{
    u8 *p = g_Tomba;

    switch (a[5]) {
    case 0:
        if (D_800BF9BB == 6) {
            g_CameraState_mode = 1;
            a[5]++;
            p[5] = 0x1E;
            p[6] = 2;
            p[7] = 0;
        }
        break;
    case 1:
        if (f_StepActorYawTowardAngle(p, 0x400, 0x100) != 0) {
            a[5]++;
            p[5] = 0;
            p[6] = 0;
            p[7] = 0;
        }
        break;
    case 2:
        g_ScriptedButtonsHeld = 0x80;
        if (*(s16 *)(p + 0x36) < 0x2F44) {
            g_ScriptedButtonsHeld = 0;
            p[5] = 0x1E;
            p[6] = 2;
            p[7] = 0;
            f_SetTombaAnimationIfChanged(p, 2, 0);
            a[5]++;
        }
        f_SetCameraFocusPosition(p + 0x2C);
        break;
    case 3:
        if (f_StepActorYawTowardAngle(p, 0x800, 0x100) != 0) {
            a[5]++;
        }
        break;
    case 4:
        D_800BF9BB = 0x80;
        a[4] = 3;
        break;
    }
}

extern s16 g_Tomba_health;
/* func_801383E8, inlined */
static inline void func_801383E8_inl(void *arg0) {
    if (g_Tomba_health != 0) {
        f_AddItemWithMessage(0x2E, 1);
        f_DespawnGrabbedItem(arg0);
        f_UpdateEvent(0x17);
        M2C_FIELD(arg0, s8 *, 4) = 3;
    }
}
/* func_80138438, inlined */
static inline void func_80138438_inl(void *arg0) {
    void *temp_v0;

    temp_v0 = f_AllocateActorModelPart();
    M2C_FIELD(arg0, void **, 0xC4) = temp_v0;
    M2C_FIELD(temp_v0, s16 *, 6) = -1;
    M2C_FIELD(M2C_FIELD(arg0, void **, 0xC4), s16 *, 0) = 0;
    M2C_FIELD(M2C_FIELD(arg0, void **, 0xC4), s16 *, 2) = 0;
    M2C_FIELD(M2C_FIELD(arg0, void **, 0xC4), s16 *, 4) = 0;
    M2C_FIELD(M2C_FIELD(arg0, void **, 0xC4), s16 *, 8) = 0;
    M2C_FIELD(M2C_FIELD(arg0, void **, 0xC4), s16 *, 0xA) = 0x400;
    M2C_FIELD(M2C_FIELD(arg0, void **, 0xC4), s16 *, 0xC) = 0;
    M2C_FIELD(M2C_FIELD(arg0, void **, 0xC4), s16 *, 0x38) = 0x1000;
    M2C_FIELD(M2C_FIELD(arg0, void **, 0xC4), s16 *, 0x3A) = 0x1000;
    M2C_FIELD(M2C_FIELD(arg0, void **, 0xC4), s16 *, 0x3C) = 0x1000;
    f_SetActorPartModel(M2C_FIELD(arg0, void **, 0xC4), 0xC, 0x20);
    M2C_FIELD(arg0, s8 *, 8) = 2;
    M2C_FIELD(arg0, s8 *, 9) = 2;
}
/* Lifecycle for the spawned Kujara's Favorite reward actor; collection grants item 0x2E, despawns it, and
 * updates event 0x17.\n\nEvent ownership atlas: completes 0x17 Kujara's Favorite!. */
void f_UpdateKujarasFavoriteRewardActor(u8 *a)
{
    s32 one = 1;

    switch (a[4]) {
    case 0:
        if (f_InitializeSinglePartActorModel(a, 0xC, 0x10) == 0) {
            *(s16 *)(a + 0x80) = 0x3C;
            *(s16 *)(a + 0x82) = 0x78;
            *(s16 *)(a + 0x84) = 0x6E;
            *(s16 *)(a + 0x86) = 0x7C;
            a[0x5E] = 0;
            a[0xB] = 0;
            *(s16 *)(a + 0x54) = 0;
            *(s16 *)(a + 0x56) = 0;
            *(s16 *)(a + 0x58) = 0;
            a[4]++;
            if (a[3] < 2) {
                a[0] = one;
                *(s16 *)(a + 0x60) = *(s16 *)(a + 0x2E);
                *(s16 *)(a + 0x62) = *(s16 *)(a + 0x32);
                *(s16 *)(a + 0x64) = *(s16 *)(a + 0x36);
                func_80138438_inl(a);
            }
            f_ResolveActorAreaPlanePosition(a);
            f_ApplyAreaPlaneDirectionToActor(a);
            *(s16 *)(a + 0x56) = g_GroundYaw;
        }
        break;
    case 1:
        switch (a[3]) {
        case 0:
            f_UpdateKujarasFavoriteRewardEmergence(a);
            break;
        case 1:
            f_UpdateKujarasFavoriteRewardIdleHover(a);
            break;
        case 2:
            f_RunKujarasFavoriteLiftDeliverySequence(a);
            break;
        case 3:
            f_RunKujarasFavoritePostLiftExitSequence(a);
            break;
        }
        break;
    case 2:
        if (f_TestAndQueueActorForRender(a) != 0) {
            f_UpdateActorScaledModelTransforms(a);
        }
        switch (a[5]) {
        case 0:
        case 1:
            break;
        case 2:
        case 3:
            func_801383E8_inl(a);
            break;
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

void func_801383E8(void *arg0) {
    if (g_Tomba_health != 0) {
        f_AddItemWithMessage(0x2E, 1);
        f_DespawnGrabbedItem(arg0);
        f_UpdateEvent(0x17);
        M2C_FIELD(arg0, s8 *, 4) = 3;
    }
}

void func_80138438(void *arg0) {
    void *temp_v0;

    temp_v0 = f_AllocateActorModelPart();
    M2C_FIELD(arg0, void **, 0xC4) = temp_v0;
    M2C_FIELD(temp_v0, s16 *, 6) = -1;
    M2C_FIELD(M2C_FIELD(arg0, void **, 0xC4), s16 *, 0) = 0;
    M2C_FIELD(M2C_FIELD(arg0, void **, 0xC4), s16 *, 2) = 0;
    M2C_FIELD(M2C_FIELD(arg0, void **, 0xC4), s16 *, 4) = 0;
    M2C_FIELD(M2C_FIELD(arg0, void **, 0xC4), s16 *, 8) = 0;
    M2C_FIELD(M2C_FIELD(arg0, void **, 0xC4), s16 *, 0xA) = 0x400;
    M2C_FIELD(M2C_FIELD(arg0, void **, 0xC4), s16 *, 0xC) = 0;
    M2C_FIELD(M2C_FIELD(arg0, void **, 0xC4), s16 *, 0x38) = 0x1000;
    M2C_FIELD(M2C_FIELD(arg0, void **, 0xC4), s16 *, 0x3A) = 0x1000;
    M2C_FIELD(M2C_FIELD(arg0, void **, 0xC4), s16 *, 0x3C) = 0x1000;
    f_SetActorPartModel(M2C_FIELD(arg0, void **, 0xC4), 0xC, 0x20);
    M2C_FIELD(arg0, s8 *, 8) = 2;
    M2C_FIELD(arg0, s8 *, 9) = 2;
}

#define PP(p, o) (*(u8 **)((u8 *)(p) + (o)))
static inline void Follow801384EC(u8 *a)
{
    u8 *p = PP(a, 0x10);

    H(a, 0x2E) = (W(PP(p, 0xD8), 0x2C) + W(PP(p, 0xE4), 0x2C)) / 2;
    H(a, 0x32) = (W(PP(p, 0xD8), 0x30) + W(PP(p, 0xE4), 0x30)) / 2;
    if (UH(p, 0xB8) == 0x1000) {
        H(a, 0x32) -= 0x82;
    } else {
        H(a, 0x32) -= 0x64;
    }
    H(a, 0x36) = (W(PP(p, 0xD8), 0x34) + W(PP(p, 0xE4), 0x34)) / 2;
}
static inline void Move801384EC(u8 *a)
{
    func_80041A1C(a, 0);
    W(a, 0x30) += H(a, 0x60) << 8;
    UH(a, 0x60) += UH(a, 0x62);
    f_ResolveActorAreaPlanePosition(a);
}
/* Updates a Big Ice Pig ice projectile. It grows while attached to the Pig's model, follows the model
 * attachment until release, then applies launch velocity, gravity, area-plane resolution, terrain collision,
 * and a 50-tick lifetime. */
void f_UpdateBigIcePigIceProjectileMotion(u8 *a)
{
    switch (a[5]) {
    case 0:
        {
            u16 x = UH(a, 0xB8);
            s32 v;
            if (H(a, 0x60) == 0x1800) {
                v = x + 0x140;
            } else {
                v = x + 0x180;
            }
            UH(a, 0xB8) = v;
            if (UH(a, 0xB8) >= H(a, 0x60)) {
                UH(a, 0xB8) = UH(a, 0x60);
                a[5]++;
            }
        }
        if (UH(a, 0xB8) == 0) {
            UH(a, 0xB8) = 1;
        }
        H(a, 0xBA) = H(a, 0xBC) = UH(a, 0xB8);
        H(a, 0x80) = (UH(a, 0xB8) * 100) / 4096;
        H(a, 0x82) = H(a, 0x80) * 2;
        H(a, 0x84) = (UH(a, 0xB8) * 100) / 4096;
        H(a, 0x86) = H(a, 0x84) * 2;
        Follow801384EC(a);
        break;
    case 1:
        Follow801384EC(a);
        break;
    case 2:
        if (PP(a, 0x10) != 0) {
            PP(a, 0x10) = 0;
            Move801384EC(a);
        }
        H(a, 0x40) = 0x32;
        a[5]++;
        break;
    case 3:
        Move801384EC(a);
        if (--H(a, 0x40) == 0 || f_ClassifyActorDirectionalTerrainAlongFacing(a, H(a, 0x80), 0) != 0) {
            a[4] = 2;
        }
        break;
    }
}

/* Lifecycle dispatcher for the Big Ice Pig's linked ice projectile: model initialization, attached/ballistic
 * motion, visibility and transforms, owner unlinking, break effects, and destruction. */
void f_UpdateBigIcePigIceProjectileActor(u8 *a)
{
    u8 *p;

    switch (a[4]) {
    case 0:
        if (f_InitializeSinglePartActorModel(a, 0xC, D_80141AB7) != 0) {
            break;
        }
        a[0] = 1;
        a[0x2B] = 0;
        if (*(u16 *)(*(u8 **)(a + 0x10) + 0xB8) == 0x1200) {
            *(s16 *)(a + 0x60) = 0x1800;
        } else {
            *(s16 *)(a + 0x60) = 0x1400;
        }
        *(s16 *)(a + 0xBC) = 0x200;
        *(s16 *)(a + 0xBA) = 0x200;
        *(s16 *)(a + 0xB8) = 0x200;
        *(s16 *)(a + 0x80) = 0x64;
        *(s16 *)(a + 0x82) = 0xC8;
        *(s16 *)(a + 0x84) = 0x64;
        *(s16 *)(a + 0x86) = 0xC8;
        a[4]++;
        break;
    case 1:
        f_TestKujaraRanchActorVisibleForApproxLocation(a);
        if (a[0x2B] != 0) {
            a[4] = 2;
            break;
        }
        if (g_ScriptedInteractionMode_u8 == 0) {
            f_UpdateBigIcePigIceProjectileMotion(a);
        }
        if (a[1] != 0) {
            f_UpdateActorScaledOffsetModelTransforms(a);
        }
        break;
    case 2:
        p = *(u8 **)(a + 0x10);
        if (p != NULL) {
            p[0xBF] = 0;
            *(u8 **)(a + 0x10) = NULL;
        }
        if (f_TestKujaraRanchActorVisibleForApproxLocation(a)) {
            f_UpdateActorScaledOffsetModelTransforms(a);
        }
        f_SpawnTransientEffectAtFixedPosition(0x504, a + 0x2C, -0x32);
        f_SpawnTransientEffectAtFixedPosition(0x503, a + 0x2C, -0x32);
        a[4] = 3;
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

extern void f_UpdateBigIcePigIceProjectileActor();
static inline void Attach80138998(u8 *a)
{
    u8 *p = PP(a, 0x10);

    H(a, 0x2E) = (W(PP(p, 0xD8), 0x2C) + W(PP(p, 0xE4), 0x2C)) / 2;
    H(a, 0x32) = (W(PP(p, 0xD8), 0x30) + W(PP(p, 0xE4), 0x30)) / 2;
    if (UH(p, 0xB8) == 0x1000) {
        H(a, 0x32) -= 0x82;
    } else {
        H(a, 0x32) -= 0x64;
    }
    H(a, 0x36) = (W(PP(p, 0xD8), 0x34) + W(PP(p, 0xE4), 0x34)) / 2;
}
/* Allocates and links an ice projectile to the Big Ice Pig, selects actor class 0x31, and initializes its
 * position from the midpoint of the owner's model attachment parts. */
u8 *f_SpawnBigIcePigIceProjectile(u8 *o, u8 kind)
{
    u8 *a = (u8 *)f_AllocateActorRecordByType(1, 2, 0);

    if (a == 0) {
        return 0;
    }
    *(void (**)())(a + 0x1C) = f_UpdateBigIcePigIceProjectileActor;
    PP(a, 0x10) = o;
    a[2] = 0x31;
    a[3] = kind;
    a[0x2A] = o[0x2A];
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
        if (M2C_FIELD(a, s16 *, 0xE) == 0) {
            if (++M2C_FIELD(a, s16 *, 0x40) >= 6) {
                a[7]++;
            }
        set:
            e = D_801421B8[M2C_FIELD(a, s16 *, 0x40)];
            M2C_FIELD(a, s16 *, 0x5C) = ((M2C_FIELD(a, s16 *, 0x40) + 0xD8) << 6) | 0x3F;
            M2C_FIELD(a, s16 *, 0xE) = e;
            return;
        }
        M2C_FIELD(a, s16 *, 0xE)--;
        break;
    case 1:
        if (M2C_FIELD(a, s16 *, 0xE) == 0) {
            if (--M2C_FIELD(a, s16 *, 0x40) <= 0) {
                a[7]--;
            }
            goto set;
        }
        M2C_FIELD(a, s16 *, 0xE)--;
        break;
    }
}

/* Runs the nest's sinusoidal closing motion and returns it to the normal active lifecycle after two phases. */
void f_UpdateSnowFireflyNestClosingMotion(void *arg0) {
    u16 temp_v0;
    u16 temp_v0_2;
    u8 temp_v1;

    temp_v1 = M2C_FIELD(arg0, u8 *, 6);
    switch (temp_v1) {                              /* irregular */
    case 0:
        temp_v0 = (M2C_FIELD(arg0, u16 *, 0x4E) - 0x100) & 0xFFF;
        M2C_FIELD(arg0, u16 *, 0x4E) = temp_v0;
        if (temp_v0 == 0) {
            M2C_FIELD(arg0, u8 *, 6) = (u8) (M2C_FIELD(arg0, u8 *, 6) + 1);
        }
        M2C_FIELD(arg0, s16 *, 0x32) = (s16) (M2C_FIELD(arg0, u16 *, 0x66) + ((s32) (rsin((s16) M2C_FIELD(arg0, u16 *, 0x4E)) * 0x60) >> 0xC));
        return;
    case 1:
        temp_v0_2 = (M2C_FIELD(arg0, u16 *, 0x4E) - 0x100) & 0xFFF;
        M2C_FIELD(arg0, u16 *, 0x4E) = temp_v0_2;
        if (temp_v0_2 == 0) {
            M2C_FIELD(arg0, u8 *, 6) = (u8) (M2C_FIELD(arg0, u8 *, 6) + 1);
        }
        M2C_FIELD(arg0, s16 *, 0x32) = (s16) (M2C_FIELD(arg0, u16 *, 0x66) + ((s32) (rsin((s16) M2C_FIELD(arg0, u16 *, 0x4E)) << 6) >> 0xC));
        return;
    case 2:
        M2C_FIELD(arg0, s8 *, 0) = 1;
        M2C_FIELD(arg0, s8 *, 4) = 1;
        M2C_FIELD(arg0, s8 *, 5) = 0;
        M2C_FIELD(arg0, u8 *, 6) = 0U;
        return;
    }
}

/* func_80121C70, inlined */
static inline void func_80121C70_inl(u8 *a) {
    if ((*((s16 *)g_TombaZ_s8Array) >= 0x300C) && (*((s16 *)g_CameraYaw) < 0x400)) {
        f_MarkAndQueueActorForRenderByClass(a);
        return;
    }
    f_TestAndQueueActorForRender(a);
}
/* func_801390EC, inlined */
static inline void func_801390EC_inl(void *arg0) {
    u16 temp_v0;
    u16 temp_v0_2;
    u8 temp_v1;

    temp_v1 = M2C_FIELD(arg0, u8 *, 5);
    switch (temp_v1) {
    case 0:
        if (M2C_FIELD(arg0, u8 *, 0x2B) != 0) {
            M2C_FIELD(arg0, u8 *, 5) = 1U;
            M2C_FIELD(arg0, u16 *, 0x42) = 2U;
            return;
        }
        return;
    case 1:
        temp_v0 = (M2C_FIELD(arg0, u16 *, 0x4E) + 0x200) & 0xFFF;
        M2C_FIELD(arg0, u16 *, 0x4E) = temp_v0;
        if (temp_v0 == 0) {
            temp_v0_2 = M2C_FIELD(arg0, u16 *, 0x42) - 1;
            M2C_FIELD(arg0, u16 *, 0x42) = temp_v0_2;
            if ((temp_v0_2 << 0x10) == 0) {
                M2C_FIELD(arg0, u8 *, 5) = 0U;
            }
        }
        M2C_FIELD(arg0, s16 *, 0x32) = (s16) (M2C_FIELD(arg0, u16 *, 0x66) + ((s32) (rsin((s16) M2C_FIELD(arg0, u16 *, 0x4E)) << 5) >> 0xC));
        break;
    }
}
/* func_80139058, inlined */
static inline void func_80139058_inl(u8 *a)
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
/* Main Snow Firefly Nest lifecycle: initializes the nest and five child parts, starts event 0x6C, animates
 * opening/closing, and respawns missing fireflies after completion.\n\nEvent ownership atlas: starts 0x6C
 * Snow Firefly Nest. */
void f_UpdateSnowFireflyNestActor(u8 *a)
{
    s32 i = 1;


    switch (a[4]) {
    case 0:

        if (g_GameState.pad1[0x19B] & 0x80) {
            for (i = 0; i < 5; i++) {
                if (!((g_GameState.pad1[0x19B] >> i) & 1)) {
                    f_SpawnSnowFireflyActor(a + 0x2C, 1, i);
                }
            }
            a[4] = 3;
            break;
        }
        if (f_InitializeSinglePartActorModel(a, 0xC, 0x24) != 0) {
            break;
        }
        H(a, 0x80) = 100;
        H(a, 0x82) = 100;
        H(a, 0x84) = 0x6E;
        a[0] = i;
        H(a, 0x86) = 0xDC;
        a[4]++;
        f_ResolveActorAreaPlanePosition(a);
        f_ResolveActorTerrainSurfaceOrientation(a);
        H(a, 0x56) = g_GroundYaw;
        H(*(u8 **)(a + 0xC0), 0xC) = 0x300;
        func_8011BDFC(a, 0);
        func_8011BDFC(a, 1);
        func_8011BF00(a, 0);
        func_8011BF00(a, 1);
        func_8011BF00(a, 2);
        func_8011BF00(a, 3);
        func_8011BF00(a, 4);
        H(a, 0x5C) = 0x363F;
        H(a, 0x40) = 0;
        H(a, 0xE) = 0;
        a[0xD] |= 8;
        H(a, 0x64) = H(a, 0x2E);
        H(a, 0x66) = H(a, 0x32);
        H(a, 0x68) = H(a, 0x36);
        f_UpdateActorUnscaledModelTransforms(a);
        H(a, 0x4E) = 0;
        break;
    case 1:
        func_80121C70_inl(a);
        func_801390EC_inl(a);
        if (a[1] != 0) {
            f_UpdateSnowFireflyNestBlink(a);
            f_UpdateActorUnscaledModelTransforms(a);
        }
        a[0x2B] = 0;
        break;
    case 2:
        switch (a[5]) {
        case 0:
            break;
        case 1:
            func_80139058_inl(a);
            break;
        case 2:
            f_UpdateSnowFireflyNestClosingMotion(a);
            break;
        case 3:
            f_SpawnTransientEffectAtFixedPosition(0x50C, a + 0x2C, -0x32);
            a[4] = 3;
            f_StartEvent(0x6C);
            break;
        case 4:
        case 5:
        case 6:
            break;
        }
        if (f_TestAndQueueActorForRender(a) != 0) {
            f_UpdateSnowFireflyNestBlink(a);
            f_UpdateActorUnscaledModelTransforms(a);
        }
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void func_80139058(u8 *a)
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

void func_801390EC(void *arg0) {
    u16 temp_v0;
    u16 temp_v0_2;
    u8 temp_v1;

    temp_v1 = M2C_FIELD(arg0, u8 *, 5);
    switch (temp_v1) {                              /* irregular */
    case 0:
        if (M2C_FIELD(arg0, u8 *, 0x2B) != 0) {
            M2C_FIELD(arg0, u8 *, 5) = 1U;
            M2C_FIELD(arg0, u16 *, 0x42) = 2U;
            return;
        }
        return;
    case 1:
        temp_v0 = (M2C_FIELD(arg0, u16 *, 0x4E) + 0x200) & 0xFFF;
        M2C_FIELD(arg0, u16 *, 0x4E) = temp_v0;
        if (temp_v0 == 0) {
            temp_v0_2 = M2C_FIELD(arg0, u16 *, 0x42) - 1;
            M2C_FIELD(arg0, u16 *, 0x42) = temp_v0_2;
            if ((temp_v0_2 << 0x10) == 0) {
                M2C_FIELD(arg0, u8 *, 5) = 0U;
            }
        }
        M2C_FIELD(arg0, s16 *, 0x32) = (s16) (M2C_FIELD(arg0, u16 *, 0x66) + ((s32) (rsin((s16) M2C_FIELD(arg0, u16 *, 0x4E)) << 5) >> 0xC));
        break;
    }
}

void func_801391A4(void *arg0) {
    f_SpawnTransientEffectAtFixedPosition(0x50C, arg0 + 0x2C, -0x32);
    M2C_FIELD(arg0, s8 *, 4) = 3;
    f_StartEvent(0x6C);
}

void func_80121A58();
/* Lifecycle for the unpurified summit ice object; breaking it sets KujaraSummitProgress bit 0x02, emits ice
 * effects, and spawns the revealed actor. */
void f_UpdateKujaraSummitBreakableIceActor(u8 *a)
{
    u8 *st;
    u8 *e;
    u8 *g;

    switch (a[4]) {
    case 0:
        st = (u8 *)&g_GameState;
        if ((*(u16 *)(st + 0x5E6) >> st[0]) & 1) {
            a[4] = 3;
            break;
        }
        if (f_InitializeSinglePartActorModel(a, 0xC, D_80141AB7) != 0) {
            break;
        }
        *(s16 *)(a + 0x80) = 0x6E;
        *(s16 *)(a + 0x82) = 0xDC;
        *(s16 *)(a + 0x84) = 0x50;
        a[0] = 1;
        *(s16 *)(a + 0x86) = 0x80;
        a[0x29] = 0;
        a[0x2B] = 0;
        *(s16 *)(a + 0x54) = 0;
        *(s16 *)(a + 0x56) = 0;
        *(s16 *)(a + 0x58) = 0;
        a[4]++;
        f_UpdateActorUnscaledModelTransforms(a);
        break;
    case 1:
        f_TestAndQueueActorForRender(a);
        break;
    case 2:
        f_TestAndQueueActorForRender(a);
        if (a[6] != 0) {
            break;
        }
        g = (u8 *)&g_GameState;
        g[0x144] |= 2;
        a[4] = 3;
        f_SpawnTransientEffectAtFixedPosition(0x504, a + 0x2C, -0x32);
        f_SpawnTransientEffectAtFixedPosition(0x503, a + 0x2C, -0x32);
        e = (u8 *)f_AllocateActor(0, 0, 4, 0x37);
        if (e != NULL) {
            *(void **)(e + 0x1C) = func_80121A58;
            *(s16 *)(e + 0x2E) = *(s16 *)(a + 0x2E);
            *(s16 *)(e + 0x32) = *(s16 *)(a + 0x32);
            *(s16 *)(e + 0x36) = *(s16 *)(a + 0x36);
        }
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void func_80121A58();
/* Stackless callback that sets summit progress bit 0x02, retires the ice, emits break effects, and spawns the
 * revealed summit actor. */
void f_ShatterKujaraSummitIceAndSpawnRevealActor(u8 *a)
{
    u8 *p;
    u8 *g;

    if (a[6] == 0) {
        g = (u8 *)&g_GameState;
        g[0x144] |= 2;
        a[4] = 3;
        f_SpawnTransientEffectAtFixedPosition(0x504, a + 0x2C, -0x32);
        f_SpawnTransientEffectAtFixedPosition(0x503, a + 0x2C, -0x32);
        p = f_AllocateActor(0, 0, 4, 0x37);
        if (p != NULL) {
            *(void **)(p + 0x1C) = func_80121A58;
            *(s16 *)(p + 0x2E) = *(s16 *)(a + 0x2E);
            *(s16 *)(p + 0x32) = *(s16 *)(a + 0x32);
            *(s16 *)(p + 0x36) = *(s16 *)(a + 0x36);
        }
    }
}

extern u8 D_801421FC[];
extern u8 D_801421C8[];
extern u8 D_801421D8[];
void func_8013945C(u8 *a) {
    u8 *g;
    u8 *h;
    s32 v;
    s32 st = a[5];
    switch (st) {
    case 0:
        if (f_TestAndQueueActorForRender(a) == 0) {
            return;
        }
        g = (u8 *)&g_GameState;
        if (g[0x14B] == 5) {
            if (g[0x253] != 0) {
                g[0x14B] = 6;
            } else {
                f_LoadActorScript(a, D_801421FC);
                a[0x70] = 2;
                a[6] = 1;
                a[5]++;
            }
        } else if (a[0x2B] == 3) {
            f_BeginScriptedInteractionAudio(1, 1);
            f_LoadActorScript(a, D_801421C8);
            a[0x70] = 2;
            a[6] = 0;
            a[5]++;
        }
        break;
    case 1:
        a[1] = st;
        f_QueueClass2Or9ActorForRender(a);
        if (a[0x70] == 0xFF) {
            switch (a[6]) {
            case 0:
                h = (u8 *)&g_GameState;
                if (h[0x14B] < 4) {
                    a[0x7A] = 8;
                } else if (h[0x5D] != 0xFF) {
                    a[0x7A] = 0xA;
                } else if ((*(u16 *)(h + 0x5E6) >> h[0]) & 1) {
                    a[0x7A] = 0xC;
                } else {
                    a[0x7A] = 0xB;
                }
                f_LoadActorScript(a, D_801421D8);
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
    f_RunActorScriptInterpreter(a);
    f_AdvanceActorAnimationAndStoreCompletion(a);
}

extern u8 D_8013FE34[];
extern u8 D_8013FDBC[];
void func_80139614(u8 *a)
{
    u8 *g;
    u8 *st;
    u8 *tbl;

    switch (a[4]) {
    case 0:
        st = (u8 *)&g_GameState;
        if (!((*(u16 *)(st + 0x5E6) >> st[0]) & 1)) {
            tbl = D_8013FDBC;
        } else {
            tbl = D_8013FE34;
        }
        g = g_FileTable;
        if (f_InitializeMultiPartActorModel(a, 0xF, *(s32 *)(g + 0x7C), tbl) != 0) {
            break;
        }
        *(s32 *)(a + 0x3C) = *(s32 *)(g + 0x38);
        f_InitializeActorScript(a, D_80144404, D_800A3D18);
        a[0] = 9;
        *(s16 *)(a + 0x80) = 0x55;
        *(s16 *)(a + 0x82) = 0xAA;
        *(s16 *)(a + 0x84) = 0x90;
        a[0xB] = 0;
        *(s16 *)(a + 0x86) = 0x130;
        a[0x2B] = 0;
        a[0x29] = 0;
        *(s16 *)(a + 0x58) = 0;
        *(s16 *)(a + 0x56) = 0;
        *(s16 *)(a + 0x54) = 0;
        if (a[3] == 0) {
            *(s32 *)(a + 0x2C) = 0x09AE0000;
            *(s32 *)(a + 0x30) = 0xD3BF0000;
            *(s32 *)(a + 0x34) = 0x33E20000;
            a[0x7B] = 0;
            a[0x2A] = 0x19;
            *(s16 *)(a + 0x56) = 0;
        }
        f_SetActorAnimation(a, a[0x7B], 0);
        a[4]++;
        break;
    case 1:
        if (a[3] == 0) {
            func_8013945C(a);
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

void func_801397C0(void *arg0) {
    u8 temp_v1;

    temp_v1 = M2C_FIELD(arg0, u8 *, 4);
    switch (temp_v1) {                              /* irregular */
    case 0:
        if (f_InitializeSinglePartActorModel(arg0, 0xC, 0x2D) == 0) {
            M2C_FIELD(arg0, s16 *, 0x2E) = 0x1000;
            M2C_FIELD(arg0, s16 *, 0x32) = -0x2454;
            M2C_FIELD(arg0, s16 *, 0x36) = 0x26CD;
            M2C_FIELD(arg0, s16 *, 0x80) = 0x3E;
            M2C_FIELD(arg0, s16 *, 0x82) = 0x77;
            M2C_FIELD(arg0, s16 *, 0x84) = 0x64;
            M2C_FIELD(arg0, s16 *, 0x54) = 0;
            M2C_FIELD(arg0, s16 *, 0x58) = 0;
            M2C_FIELD(arg0, s8 *, 0) = 1;
            M2C_FIELD(arg0, s16 *, 0x86) = 0xC8;
            M2C_FIELD(arg0, u8 *, 4) = (u8) (M2C_FIELD(arg0, u8 *, 4) + 1);
            f_PlaceActorOnTerrainSurface(arg0, 0, 1, 0);
            M2C_FIELD(M2C_FIELD(arg0, void **, 0xC0), s16 *, 0xA) = (s16) -(s16) M2C_FIELD(arg0, u16 *, 0x56);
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

extern u8 g_PigBallMinifiedPig;
void func_801398DC(u8 *a)
{
    s32 r;
    u8 *g;

    switch (a[4]) {
    case 0:
        a[4] = 1;
        W(a, 0x3C) = g_FileTableEntry10_s32;
        a[0xD] = 0;
        a[0xB] = 0x10;
        H(a, 0x5A) = 0;
        a[8] = 0;
        H(a, 0x5C) = 0;
        a[0x5E] = 0;
        a[3] = 3;
        f_StartActorTimedFrameSequence(a, D_80144360, 3);
        a[0x47] = 0;
        f_ResolveActorAreaPlanePosition(a);
        H(a, 0x80) = 0x1E;
        H(a, 0x82) = 0x3C;
        H(a, 0x84) = 0x3C;
        H(a, 0x86) = 0x5A;
        H(a, 0x50) = 0x100;
        a[0] = 1;
        H(a, 0x4A) = 0;
        a[5] = 2;
        a[6] = 1;
        H(a, 0x60) = 0;
        H(a, 0x64) = 0;
        H(a, 0x66) = 0;
        a[0x29] = 0;
        break;
    case 1:
        if (H(a, 0x66) != 0) {
            f_AdvanceActorTimedFrameSequence(a);
            if (H(a, 0xE) == 7) {
                UH(a, 0x64) ^= 1;
            }
        }
        f_ResolveActorAreaPlanePosition(a);
        switch (a[5]) {
        case 0:
            if (--H(a, 0x40) == 0) {
                a[5]++;
            }
            break;
        case 1:
            if (H(a, 0x64) != 0) {
                a[5] = 2;
                H(a, 0x4A) = -0x1400;
                a[6] = 0;
                H(a, 0x50) = 0x100;
                H(a, 0x66) = UH(a, 0xE) - 1;
            }
            break;
        case 2:
            UH(a, 0x32) += (s32)(UH(a, 0x4A) << 16) >> 24;
            UH(a, 0x4A) += UH(a, 0x50);
            if (H(a, 0x66) != 0) {
                UH(a, 0x66)--;
            }
            switch (a[6]) {
            case 0:
                if (H(a, 0x4A) >= 0) {
                    a[6] = 1;
                }
                break;
            case 1:
                if (a[0x29] != 0) {
                    r = 1;
                } else {
                    r = f_ProbeActorTerrainAlongFacing(a, 0, 0x1E);
                }
                if (r != 0) {
                    if (r == 2 && ((g_GroundFlags_u16 >> 8) & 0xF) == 7) {
                        g_PigBallMinifiedPig = 0;
                        a[4] = 3;
                    } else {
                        a[5] = 0;
                        H(a, 0x40) = (rand() & 0x3F) + 0x1E;
                        H(a, 0x66) = 1;
                    }
                }
                if (H(a, 0x4A) > 0x2000) {
                    H(a, 0x4A) = 0x2000;
                }
                break;
            }
            break;
        }
        f_TestAndQueueActorForRender(a);
        switch (H(a, 0x60)) {
        case 0:
            if (a[1] == 0) {
                H(a, 0x60)++;
                H(a, 0x62) = 0x5A;
            }
            break;
        case 1:
            if (a[1] != 0) {
                H(a, 0x60) = 0;
            } else if (--H(a, 0x62) < 0) {
                g_PigBallMinifiedPig = 0;
                a[4] = 3;
            }
            break;
        }
        a[0x29] = 0;
        break;
    case 2:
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

void func_801398DC();
s32 func_80139CBC(u8 *a) {
    u8 *g = (u8 *)&g_GameState;
    u8 *e;

    if (g[0xC6] & 0x8) {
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
    M2C_FIELD(e, void **, 0x1C) = func_801398DC;
    M2C_FIELD(e, s16 *, 0x2E) = M2C_FIELD(a, s16 *, 0x2E);
    M2C_FIELD(e, s16 *, 0x32) = M2C_FIELD(a, s16 *, 0x32);
    M2C_FIELD(e, s16 *, 0x36) = M2C_FIELD(a, s16 *, 0x36);
    e[0x2A] = a[0x2A];
    g[0x164] = 1;
    f_SpawnTransientEffectAtFixedPosition(0x30, e + 0x2C, -0xA);
    f_PlaySoundEffect(0x37, 0x20, 0);
    return 1;
}

extern u8 D_8013FEAC[];
extern u8 D_80146098[];
extern u8 D_800A3D70[];
void func_8013A0D8(u8 *a);
void func_80139D8C(u8 *a)
{
    u8 *g;
    u8 *st;
    u8 c;

    switch (a[4]) {
    case 0:
        g = g_FileTable;
        if (f_InitializeMultiPartActorModel(a, 0xA, *(s32 *)(g + 0xA4), D_8013FEAC) != 0) {
            break;
        }
        *(s32 *)(a + 0x3C) = *(s32 *)(g + 0xA8);
        f_InitializeActorScript(a, D_80146098, D_800A3D70);
        st = (u8 *)&g_GameState;
        *(s16 *)(a + 0x54) = 0;
        *(s16 *)(a + 0x56) = 0;
        *(s16 *)(a + 0x58) = 0;
        c = st[0xC9];
        if (c == 0xFF) {
            a[0x5E] = 5;
            f_SetActorAnimation(a, 0, 0);
            *(s16 *)(a + 0x56) = 0xC00;
        } else if (c & 0x80) {
            if (st[0x2D9] != 0) {
                a[0x5E] = 4;
                f_SetActorAnimation(a, 0, 0);
            } else if (st[0x2D8] != 0) {
                if (c & 0x40) {
                    a[0x5E] = 3;
                    f_SetActorAnimation(a, 0, 0);
                } else {
                    a[0x5E] = 2;
                    f_SetActorAnimation(a, 1, 0);
                }
            } else {
                a[0x5E] = 1;
                f_SetActorAnimation(a, 1, 0);
            }
        } else {
            a[0x5E] = 0;
            f_SetActorAnimation(a, 1, 0);
            *(s16 *)(a + 0x56) = 0x800;
        }
        a[0xB] = 0x40;
        a[0] = 9;
        *(s16 *)(a + 0x80) = 0x78;
        *(s16 *)(a + 0x82) = 0xF0;
        *(s16 *)(a + 0x84) = 0x7A;
        *(s16 *)(a + 0x86) = 0xF4;
        a[0x2B] = 0;
        a[4]++;
        break;
    case 1:
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        f_RunActorScriptInterpreter(a);
        f_AdvanceActorAnimationAndStoreCompletion(a);
        switch (a[5]) {
        case 0:
            func_80139FF0(a);
            break;
        case 1:
            func_8013A0D8(a);
            break;
        case 2:
            func_8013A138(a);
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

extern u8 D_800BFA51;
extern u8 *D_80142454_u8PtrArray[];
void func_80139FF0(u8 *a) {
    s32 n;
    if (a[0x2B] == 3) {
        f_BeginScriptedInteractionAudio(1, 1);
        if (a[0x5E] & 1) {
            f_LoadActorScript(a, D_800A3D70);
            a[5] = 1;
        } else {
            f_LoadActorScript(a, D_80142454_u8PtrArray[a[0x5E]]);
            a[5] = 2;
            D_800BFA51 = 1;
        }
        a[0x70] = 1;
    } else {
        n = D_800BFA51;
        if (n == 2) {
            f_LoadActorScript(a, D_80142454_u8PtrArray[a[0x5E]]);
            a[0x70] = 1;
            a[5] = n;
        }
    }
}

extern void *D_80142454[];
void func_8013A0D8(u8 *a)
{
    if (a[0x71] == 0xFF) {
        f_LoadActorScript(a, D_80142454[a[0x5E]]);
        a[5] = 2;
        a[6] = 0;
        a[0x70] = 1;
    }
}

void func_8013A138(u8 *a)
{
    if (a[0x71] == 0xFF) {
        switch (a[0x5E]) {
        case 0:
            g_GameState_u8Array_2[0xC9] |= 0x80;
        case 2:
        case 4:
            a[0x5E]++;
            break;
        }
        a[5] = 0;
    } else if (a[0x5E] == 4 && a[6] == 1) {
        *(s16 *)(a + 0x56) = ratan2(*(s16 *)(a + 0x36) - g_TombaZ,
                                    g_TombaX - *(s16 *)(a + 0x2E)) & 0xFFF;
    }
}

s32 func_8013A218(void *arg0) {
    M2C_FIELD(arg0, u8 *, 6) = (u8) (M2C_FIELD(arg0, u8 *, 6) + 1);
    return 1;
}

s32 func_8013A230(u8 *a) {
    u8 *g = (u8 *)&g_GameState;

    if (g[0x2D8] != 0) {
        a[0x5E] = 2;
        g[0x1E1] = 2;
        return 3;
    }
    return 2;
}

s32 func_8013A260(u8 *a) {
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
void func_8013A7F8(u8 *a);
void func_8013A294(u8 *a)
{
    u8 *g;
    u8 *st;
    u8 c;

    switch (a[4]) {
    case 0:
        g = g_FileTable;
        if (f_InitializeMultiPartActorModel(a, 8, *(s32 *)(g + 0xAC), D_8013FEFC) != 0) {
            break;
        }
        *(s32 *)(a + 0x3C) = *(s32 *)(g + 0xB0);
        f_InitializeActorScript(a, D_801461BC, D_800A3D70);
        st = (u8 *)&g_GameState;
        *(s16 *)(a + 0x54) = 0;
        *(s16 *)(a + 0x56) = 0;
        *(s16 *)(a + 0x58) = 0;
        c = st[0xC9];
        if (c == 0xFF) {
            a[0x5E] = 5;
            f_SetActorAnimation(a, 0, 0);
            *(s16 *)(a + 0x56) = 0x400;
            func_8011C364(a, 2);
        } else if (c & 0x80) {
            if (st[0x2D9] != 0) {
                a[0x5E] = 4;
                f_SetActorAnimation(a, 0, 0);
            } else if (st[0x2D8] != 0) {
                if (c & 0x40) {
                    a[0x5E] = 3;
                    f_SetActorAnimation(a, 0, 0);
                } else {
                    a[0x5E] = 2;
                    f_SetActorAnimation(a, 1, 0);
                }
            } else {
                a[0x5E] = 1;
                f_SetActorAnimation(a, 1, 0);
            }
        } else {
            a[0x5E] = 0;
            f_SetActorAnimation(a, 1, 0);
            *(s16 *)(a + 0x56) = 0x800;
        }
        a[0xB] = 0x40;
        a[0] = 9;
        *(s16 *)(a + 0x80) = 0x78;
        *(s16 *)(a + 0x82) = 0xF0;
        *(s16 *)(a + 0x84) = 0x7A;
        *(s16 *)(a + 0x86) = 0xC2;
        a[0x2B] = 0;
        a[4]++;
        D_800BFA51 = 0;
        *(s32 *)(a + 0x14) = 0;
        break;
    case 1:
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        f_RunActorScriptInterpreter(a);
        f_AdvanceActorAnimationAndStoreCompletion(a);
        switch (a[5]) {
        case 0:
            func_8013A518(a);
            break;
        case 1:
            func_8013A7F8(a);
            break;
        case 2:
            func_8013A6B8(a);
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

extern u8 D_80142478[];
void func_8013A518(u8 *a) {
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
            if (--SH(0x40) < 0) {
                if (rand() & 1) {
                    SH(0x50) = 0x40;
                } else {
                    SH(0x50) = -0x40;
                }
                SH(0x40) = (rand() & 0xF) + 6;
                a[6]++;
            }
            break;
        case 1:
            UH_1ff1(0x56) = (UH_1ff1(0x56) + UH_1ff1(0x50)) & 0xFFF;
            if (--SH(0x40) < 0) {
                a[6] = 0;
                SH(0x40) = (rand() & 0x3F) + 0x1E;
            }
            break;
        }
    }
}

void func_8013A6B8(u8 *a) {
    u8 *b;

    if (a[0x71] == 0xFF) {
        switch (a[0x5E]) {
        case 2:
            {
                u8 *g = (u8 *)&g_GameState;
                g[0xC9] |= 0x40;
            }
        case 0:
        case 4:
            a[0x5E]++;
        default:
            a[5] = 0;
            break;
        }
        a[6] = 0;
    } else if (a[0x5E] == 4) {
        b = (u8 *)W(a, 0x14);
        switch (a[6]) {
        case 1:
            if ((W(a, 0x14) = (s32)func_8011C364(a, 0)) == 0) {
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
        a[6]++;
    }
}

extern void *D_801426C0[];
void func_8013A7F8(u8 *a)
{
    if (a[0x71] == 0xFF) {
        f_LoadActorScript(a, D_801426C0[a[0x5E]]);
        a[5] = 2;
        a[6] = 0;
        a[0x70] = 1;
    }
}

s32 func_8013A858(void *arg0) {
    M2C_FIELD(arg0, u8 *, 6) = (u8) (M2C_FIELD(arg0, u8 *, 6) + 1);
    return 1;
}

s32 func_8013A870(u8 *a) {
    u8 *g = (u8 *)&g_GameState;

    if (g[0x2D8] != 0) {
        a[0x5E] = 2;
        g[0xC9] |= 0x80;
        return 3;
    }
    return 2;
}

extern u8 D_800BFB49;
s32 func_8013A8A8(u8 *a)
{
    if (D_800BFB49 != 0) {
        a[0x5E] = 4;
        return 3;
    }
    return 2;
}

s32 func_8013A8D0(void *arg0) {
    return M2C_FIELD(arg0, u8 *, 0x79) == 1;
}

/* Lifecycle for the second reflector/peg stage pickup; collection grants item 0x9D and advances the shared
 * peg-progress low byte. */
void f_UpdateKujaraReflectorRewardPickup(u8 *a)
{
    u8 *g;

    switch (a[4]) {
    case 0:
        if (f_InitializeSinglePartActorModel(a, 0xC, 0x36) != 0) {
            break;
        }
        a[0xB] = 0xF;
        *(s16 *)(a + 0x80) = 0x32;
        *(s16 *)(a + 0x82) = 0x64;
        *(s16 *)(a + 0x84) = 0x78;
        *(s16 *)(a + 0x86) = 0x78;
        a[0x2A] = 4;
        a[0] = 1;
        a[0x29] = 0;
        *(s16 *)(a + 0x58) = 0;
        *(s16 *)(a + 0x54) = 0;
        *(s16 *)(a + 0x56) = 0xA00;
        f_UpdateActorUnscaledModelTransforms(a);
        a[4]++;
        break;
    case 1:
        if (f_TestAndQueueActorForRender(a)) {
            f_UpdateActorUnscaledModelTransforms(a);
        }
        f_ResolveActorAreaPlanePosition(a);
        if (a[5] == 0) {
            *(s16 *)(a + 0x32) += 0xA;
            if (f_ProbeActorTerrainAlongFacing(a, 0, 0x32)) {
                a[5]++;
            }
        }
        break;
    case 2:
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        f_UpdateActorUnscaledModelTransforms(a);
        switch (a[5]) {
        case 0:
        case 1:
            break;
        case 2:
        case 3:
            f_AddItemWithMessage(0x9D, 1);
            f_DespawnGrabbedItem(a);
            g = (u8 *)&g_GameState;
            g[0x158]++;
            a[4] = 3;
            break;
        }
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

/* Allocates the reflector reward pickup when a Kujara reflector peg breaks, assigns its reviewed pickup
 * lifecycle, copies the peg position with a small vertical offset, and reports allocation success. */
s32 f_SpawnKujaraReflectorRewardPickup(u8 *a) {
    u8 *p = f_AllocateActor(a, 1, 2, 207);

    if (p == NULL) {
        return 0;
    }
    M2C_FIELD(p, void **, 0x1C) = f_UpdateKujaraReflectorRewardPickup;
    M2C_FIELD(p, s16 *, 0x2E) = M2C_FIELD(a, u16 *, 0x2E);
    M2C_FIELD(p, s16 *, 0x32) = (M2C_FIELD(a, u16 *, 0x32) + -50);
    M2C_FIELD(p, s16 *, 0x36) = M2C_FIELD(a, u16 *, 0x36);
    return 1;
}

void func_8013AB0C(u8 *a) {
    u8 *p = a + 0x50;
    s32 r;
    s32 r_f;
    switch (a[4]) {
    case 0:
        a[4] = 1;
        a[5] = 0;
        H(p, 4) = 0;
        H(a, 0x50) = 0;
        H(p, 2) = 0x155;
        H(p, 8) = 0x1000;
        H(p, 6) = 0;
        WW(p, 0xC) = 0x505050;
        H(p, 0x10) = 0;
        H(p, 0x14) = 0x800;
    case 1:
        a[1] = 1;
        if (g_Tomba_zone < 0x2C && !(g_PurifiedAreas & 0x10)) {
            if (a[5] == 0) {
                if (H(p, 2) > 0x155) {
                    UH(p, 2) -= 3;
                }
                if (H(p, 4) < -8 && (UH(p, 0) & 3) == 0) {
                    UH(p, 4)++;
                }
                r = H(p, 4);
            } else {
                if (H(p, 2) < 0x400) {
                    UH(p, 2) += 3;
                }
                if (H(p, 4) >= -0x27 && (UH(p, 0) & 3) == 0) {
                    UH(p, 4)--;
                }
                r = H(p, 4);
            }
            UH(a, 0x2C) -= 8;
            UH(a, 0x30) += r;
            UH(a, 0x2E) += 8;
            if (--H(p, 0) < 0) {
                if (rand() > 0x6000) {
                    a[5] = 0;
                } else {
                    a[5] = 1;
                    f_PlaySoundEffect(0x81, (s8)((rand() & 0xF) - 7), -0x3C);
                }
                r_f = (rand() >> 10) & 0xF;
                if (r_f < 4) {
                    H(p, 0) = 0x96;
                } else if (r_f < 10) {
                    H(p, 0) = 0x12C;
                } else {
                    H(p, 0) = 0x1C2;
                }
            }
        }
        H(p, 0x10) += 0x33;
        H(p, 0x12) = ((rsin(H(p, 0x10)) >> 1) + 0x1000) >> 1;
        H(p, 0x14) += 0x33;
        H(p, 0x16) = ((rsin(H(p, 0x14)) >> 1) + 0x1000) >> 1;
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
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
#define T2_stflg_cad7(r) __asm__ volatile("cfc2	$12, $31;" "nop;" "sw	$12, %0" : "=m"(*(r)) : : "$12")
void func_8013AD90(u8 *a)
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
    SetTransMatrix(m);
    {
        T2SVec *sv0 = &g_ScratchVectorA_T2SVec;

        g_ScratchVectorA_T2SVec.vx = ((seed >> 16) + dx) & 0x7FF;
        seed = seed * 0x7D2B89DD + 1;
        sv0->vy = ((seed >> 16) + dy) & 0x7FF;
        seed = seed * 0x7D2B89DD + 1;
        sv0->vz = ((seed >> 16) + dz) & 0x7FF;
        seed = seed * 0x7D2B89DD + 1;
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
void func_8013B118(u8 *arg)
{
    u8 *a = arg;
    u8 *q = a + 0x50;
    s32 *p84 = &D_1F800084;
    s32 *p88 = &D_1F800088;
    s32 *d = &D_1F800090;

    f_SetEffectProjectionTransform(6);
    if (g_Tomba_zone >= 0x2C) {
        B118Ids4 ids = D_8010A3DC;
        B118Pts9 pts = D_8010A3EC;
        B118Vec *pp;
        u32 seed;
        s32 ang;
        s32 i;

        gte_ldfcdir(0, 0, 0);
        *d = 0;
        for (i = 0; i < 9; i++) {
            gte_ldv0(&pts.v[i]);
            if (func_80032EB8(0) == 0) {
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
        for (i = 0; i < 0x40; i++, ang += 0x40) {
            v[0] = (rcos(ang * 2) * 150 >> 12) + 0x4E00;
            v[1] = (rsin(ang) * 150 >> 12) - 0x17BE;
            v[2] = seed + 0x140B;
            gte_ldv0(v);
            if (func_80032EB8(0) == 0) {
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
    if (!(g_PurifiedAreas & 0x10)) {
        func_8013AD90(a);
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
void func_8013B7A0(u8 *a) {
    P8 *p;
    s16 *q;
    s16 i;
    s16 ang;
    s32 x, y, r;
    p = (P8 *)(a + 0x50);
    switch (a[4]) {
    case 0:
        SH(0x4E) = 7;
        SH(0x4C) = rand();
        x = SW(0x2C);
        y = SH(0x30);
        for (i = 0; i < 7; i++, p++) {
            ((W8 *)p)->a = x;
            ((W8 *)p)->b = y | (((rand() & 0x1F) - 0x50) << 16);
        }
        p = (P8 *)(a + 0x50);
        a[4] = 1;
    case 1:
        if ((SW(0x34) = SW(0x38)) == 0) {
            a[4] = 3;
            break;
        }
        ang = UH_1ff1(0x4C);
        for (i = 0; i < 7; i++, p++) {
            p->x += rcos(ang) >> 8;
            p->z += rsin(ang) >> 8;
            ang += 0x249;
            p->y += p->w;
            p->w += 4;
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

typedef struct { s16 x, y, z, w; } VB94C;
void func_8013B94C(u8 *a)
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

    v = (VB94C *)(a + 0x50);
    switch (a[4]) {
    case 0:
        x = U(a, 0x2C);
        y = U(a, 0x2E);
        z = U(a, 0x30);
        H(a, 0x4E) = 3;
        for (i = 0; i < 3; i++, v++) {
            v->x = x + (rand() & 0x3F) - 0x20;
            v->y = y + (rand() & 0x3F) - 0x20;
            v->z = z + (rand() & 0x3F) - 0x20;
            v->w = (rand() & 0xFF) + 0x80;
        }
        v = (VB94C *)(a + 0x50);
        W(a, 4) = 1;
    case 1:
        a[7] += rand() >> 10;
        r = f_TestEffectVisibility(a);
        if ((s8)a[7] < 0) {
            a[7] += 0x80;
        } else {
            if ((W(a, 0x34) = W(a, 0x38)) == 0) {
                a[4] = 2;
                break;
            }
            if ((s16)r == 0) {
                f_ResolveEffectEightByteStreamPayload(a);
            }
        }
        x1 = U(a, 0x2C);
        y1 = U(a, 0x2E);
        z1 = U(a, 0x30);
        t = a[7]++;
        for (i = 0; i < 3; i++) {
            v->x += (v->x - x1) >> (t >> 1);
            v->y = v->y + ((v->y - y1) >> (t >> 1)) - 3;
            v->z += (v->z - z1) >> (t >> 1);
            v++;
        }
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

extern u8 D_801433FC[];
void func_8013BB98(u8 *a)
{
    u8 *f = a + 0x50;
    s32 c;
    u8 t;

    switch (a[4]) {
    case 0:
        W(a, 0x3C) = (s32)D_801433FC;
        H(a, 0x44) = 0;
        W(a, 0x50) = 0x105010;
        a[0x29] = 0;
        H(f, 4) = 0;
        a[4] = 1;
        break;
    case 1:
    case 2:
        if (a[4] == 2) {
            UH(f, 4) += 0xCC;
            if (H(f, 4) >= 0x1000) {
                a[4] = 3;
                break;
            }
        }
        if (f_TestEffectVisibility(a) != 0) {
            c = (W(f, 8) << 8) >> 16;
            W(f, 0) = (c << 16) | ((c * 5) << 8) | c;
            t = a[0x29];
            a[0x29] = t + 4;
            if (a[0x29] >= 0x50) {
                a[0x29] = t - 0x4C;
            }
        }
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

typedef struct { s32 t[10]; } Tbl3BCD0;
extern s32 D_8010A4A4[10];
#define SPAWN() \
    pos[1] = UH(a, 0x2C); pos[3] = UH(a, 0x2E); pos[5] = UH(a, 0x30); \
    f_SpawnTransientEffectAtFixedPosition(0x506, pos, -0x32)
void func_8013BCD0(u8 *a)
{
    u8 *g = g_Tomba;
    u8 *q = a + 0x50;
    Tbl3BCD0 tbl = *(Tbl3BCD0 *)D_8010A4A4;
    s16 pos[8];

    switch (a[4]) {
    case 0:
        H(a, 0x44) = 0;
        a[0x29] = 0;
        W(q, 0) = 0x303030;
        H(q, 4) = 0;
        H(q, 6) = 0;
        a[0x2B] = 0x30;
        H(a, 0x48) = 0;
        H(a, 0x4C) = 0;
        switch (a[3]) {
        case 0:
        case 3:
            H(a, 0x4A) = 0xC00 - UH(g, 0x140);
            break;
        case 1:
            H(a, 0x4A) = 0xC00 - UH(g, 0x140);
            break;
        case 2:
            H(a, 0x4A) = 0xE00 - UH(g, 0x140);
            break;
        }
        a[4] = 1;
        break;
    case 1:
        switch (a[5]) {
        case 0:
            H(a, 0x2E) += 0x40;
            if (H(g, 0x32) < H(a, 0x2E)) {
                if (a[3] == 0) {
                    g[1] = 0;
                    g[7] = 1;
                }
                a[5]++;
            }
            break;
        case 1:
            H(a, 0x2E) += 0x40;
            if (H(a, 0x2E) >= -0x2D4C) {
                a[5]++;
                if (a[3] == 0) {
                    SPAWN();
                    g[7] = 2;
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
            W(q, 0) = (a[0x2B] << 8) + 0x300030;
            break;
        }
        if (++H(q, 6) >= 10) {
            H(q, 6) = 0;
            if (a[3] == 0) {
                f_PlaySoundEffect(0x88, 0, 0);
            }
        }
        W(a, 0x3C) = tbl.t[H(q, 6)];
        f_TestEffectVisibility(a);
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void func_8013C050(u8 *a)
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

void func_8013C18C(u8 *a)
{
    s16 *q = (s16 *)(a + 0x50);

    switch (a[4]) {
    case 0:
        a[0x29] = 0;
        *(s32 *)(a + 0x48) = 0;
        *(s32 *)(a + 0x4C) = 0;
        a[4] = 1;
        a[5] = 0;
        a[6] = 0;
        break;
    case 1:
        *(s16 *)(a + 0x4A) += 0x199;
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
            q[2] += 9;
            if (q[2] >= 0x180) {
                a[5] = 2;
            }
            break;
        case 2:
            if (*(s16 *)(a + 0x50) < 0x1000) {
                *(s16 *)(a + 0x50) += 0x199;
            } else {
                a[4] = 2;
            }
            q[2] += 9;
            break;
        }
        q[1] = (q[1] + 2) & 0x1F;
        f_TestEffectVisibility(a);
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

typedef struct { u8 pad[0x3C]; s32 x, y, z; } CamT;
extern Mat g_ScratchMatrix0_Mat;
extern s32 D_1F800014_s32Array[];
extern CamT g_Camera_CamT_2;
extern RingVec D_801442E0[];
#define T2_avsz3() __asm__ volatile(".word 0x4B58002D")
#define T2_rtpt4() __asm__ volatile("nop;nop;nop;nop;.word 0x4A280030;nop;nop;nop;nop")
#define T2_stotz(r0) __asm__ volatile("swc2 $7, 0( %0 )" : : "r"(r0) : "memory")
#define T2_stsxy3_f3(r0) __asm__ volatile("addu $12,%0,$0;" "swc2 $12,8($12);" "swc2 $13,12($12);" "swc2 $14,16($12)" : : "r"(r0) : "$12", "$13", "$14", "$15", "memory")
void func_8013C2EC(u8 *a)
{
    Mat *m = &g_ScratchMatrix0_Mat;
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
extern u8 D_80143BDC[];
extern u8 D_80143C10[];
void func_8013C7C8(u8 *a)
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
        *(u8 **)(a + 0x3C) = D_80143BDC + s[4] * 4;
        a[0x29] = D_80143C10[s[4]];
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

s32 func_8013C968(s32 arg0, s32 arg1, s32 arg2, s32 arg3) {
    void *temp_v0;

    temp_v0 = f_SpawnTransientEffect(0x507, -0x32);
    if (temp_v0 != NULL) {
        M2C_FIELD(temp_v0, s8 *, 3) = (s8) arg0;
        M2C_FIELD(temp_v0, s16 *, 0x2C) = (s16) arg1;
        M2C_FIELD(temp_v0, s16 *, 0x2E) = (s16) arg2;
        M2C_FIELD(temp_v0, s16 *, 0x30) = (s16) arg3;
    }
    return (s32) temp_v0;
}

typedef struct {
    u8 b[8];
} Tbl8013C9D0;
#define LDV0_8013C9D0(r0) __asm__ volatile("lwc2	$0, 0( %0 );" "lwc2	$1, 4( %0 )" : : "r"(r0))
extern Tbl8013C9D0 D_8010A49C;
void func_8013C9D0(u8 *a0)
{
    u8 *a = a0;
    Tbl8013C9D0 tbl = D_8010A49C;
    s32 *p84 = &D_1F800084;
    s32 *p88 = &D_1F800088;
    s16 i;
    u8 *v;
    s32 m;
    s32 t;

    do {
        t = W(a, 0x34);
    } while (0);
    if (t != 0) {
        f_SetEffectProjectionTransform(6);
        i = 0;
        v = a + 0x50;
        m = W(a, 0x34);
        D_1F800090 = 0;
        f_ResolveEffectEightByteStreamPayload(a);
        do {
            LDV0_8013C9D0(v);
            if (f_ProjectEffectPointToScreenAndDepth(H(a, 0x32)) != 0) {
                f_ResolveEffectEightByteStreamPayload(a);
                return;
            }
            *p88 = *p84 = (*p84 * tbl.b[i]) >> 8;
            func_800328BC(a, m);
            v += 8;
            i++;
        } while (i < H(a, 0x4E));
    }
}

#define gte_ldfcdir(r0, r1, r2) __asm__ volatile("ctc2	%0, $21;" "ctc2	%1, $22;" "ctc2	%2, $23" : : "r"(r0), "r"(r1), "r"(r2))
extern s32 D_1F800090_s32Array[];
typedef struct { s8 x, y, z; } Byte3;
extern Byte3 D_8010A4CC;
extern Byte3 D_8010A4D0;
extern u8 D_80143660[];
extern u8 D_80143930[];
void func_8013CB08(u8 *p)
{
    s32 *d = D_1F800090_s32Array;
    s32 i;

    gte_ldfcdir(0, 0, 0);
    *d = *(s16 *)(p + 0x54);
    for (i = 0; i < 8; i++) {
        func_80031D24(p + 0x2C, p + 0x50, p + 0x48);
        f_DrawPackedGouraudQuadStream(*(s32 *)(p + 0x3C), *(u16 *)(p + 0x44), *(s16 *)(p + 0x32), p[0x29]);
        *(s16 *)(p + 0x4E) += 0x200;
    }
}

#define gte_ldfcdir(r0, r1, r2) __asm__ volatile("ctc2	%0, $21;" "ctc2	%1, $22;" "ctc2	%2, $23" : : "r"(r0), "r"(r1), "r"(r2))
void func_8013CB9C(u8 *p)
{
    s32 *d = D_1F800090_s32Array;

    gte_ldfcdir(0, 0, 0);
    *d = *(s16 *)(p + 0x54);
    func_80031D24(p + 0x2C, p + 0x50, p + 0x48);
    f_DrawPackedGouraudQuadStream(*(s32 *)(p + 0x3C), *(u16 *)(p + 0x44), *(s16 *)(p + 0x32), p[0x29]);
}

extern M2C_UNK D_80032918;
void func_8013CC08(void *arg0) {
    M2C_FIELD(arg0, s8 *, 4) = 1;
    M2C_FIELD(arg0, s8 *, 6) = 9;
    M2C_FIELD(arg0, M2C_UNK **, 0x1C) = &D_80032918;
}

#define AREA_gte_ldv0(r0) __asm__ volatile("lwc2	$0, 0( %0 );" "lwc2	$1, 4( %0 )" : : "r"(r0))
extern u8 D_8014296C[];
extern s32 D_80142968;
void func_8013CC28(u8 *a) {
    AreaSVec v;
    u8 *p;
    s32 r, k;

    p = M2C_FIELD(a, u8 **, 0x78);
    if (p == NULL) {
        p = D_8014296C;
    }
    f_SetEffectProjectionTransform(6);
    v.x = M2C_FIELD(a, s16 *, 0x2E);
    v.y = M2C_FIELD(a, s16 *, 0x32);
    v.z = M2C_FIELD(a, s16 *, 0x36);
    AREA_gte_ldv0(&v);
    if (f_ProjectEffectPointToScreenAndDepth(-10) == 0) {
        D_1F800088 = D_1F800084;
        r = rand();
        k = D_80142968;
        r &= 0x7FF;
        D_1F800090 = r;
        M2C_FIELD(a, u8 **, 0x78) = f_DrawProjectedSpriteDefinitionStream(p, k);
    }
}

void func_8013CCDC(u8 *a)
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
    func_80031D24(a + 0x2C, &c, a + 0x48);
    f_DrawPackedGouraudQuadStream(D_80143660, 0, -0x1E, *(s16 *)(s + 2));
}

void func_8013CD78(u8 *a)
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
    func_80031D24(a + 0x2C, &c, a + 0x48);
    f_DrawPackedGouraudQuadStream(D_80143930, 0, -0x1E, *(s16 *)(s + 2));
}

void func_8013CE14(u8 *a) {
    switch (a[4]) {
    case 0:
        a[4] = 1;
        M2C_FIELD(a, s32 *, 0x50) = 0;
        M2C_FIELD(a, s16 *, 0x4E) = 0;
        M2C_FIELD(a, s16 *, 0x32) = -50;
    case 1:
        if (g_FrameCounter_u16 & 1) {
            if (++M2C_FIELD(a, s16 *, 0x4E) == 25) {
                g_EventMythicalTowerOfStrength = 2;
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

extern u8 D_800A1CD4[];
extern u8 D_801435D0[];
void func_8013CF00(u8 *p)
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

void func_8013D040(u8 *a) {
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

extern s32 D_80143D2C;
extern s32 D_80143D30;
#define T2_lddp(r0) __asm__ volatile("mtc2 %0, $8" : : "r"(r0))
#define T2_ldrgb(r0) __asm__ volatile("mtc2 %0, $6" : : "r"(r0))
#define T2_dpcs() __asm__ volatile("nop; nop; .word 0x4A780010")
#define T2_strgb(r0) __asm__ volatile("swc2 $22, 0( %0 )" : : "r"(r0) : "memory")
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
u32 *func_8013D0F8(u32 *f, u32 *ot, s32 n)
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
#define T2_lddp(r0) __asm__ volatile("mtc2 %0, $8" : : "r"(r0))
#define T2_ldrgb(r0) __asm__ volatile("mtc2 %0, $6" : : "r"(r0))
#define T2_dpcs() __asm__ volatile("nop; nop; .word 0x4A780010")
#define T2_strgb(r0) __asm__ volatile("swc2 $22, 0( %0 )" : : "r"(r0) : "memory")
u32 *func_8013D568(u32 *f, u32 *ot, s32 n)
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
                    if ((p->x0 < 320 || p->x1 < 320 || p->x2 < 320 || p->x3 < 320) &&
                        (p->y0 < 240 || p->y1 < 240 || p->y2 < 240 || p->y3 < 240)) {
                        p->uv1 = f[3];
                        T2_stsz0(&sz[0]);
                        T2_stsz1(&sz[1]);
                        T2_stsz2(&sz[2]);
                        T2_stsz3(&sz[3]);
                        mode = (c >> 24) & 3;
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

u32 *func_8007FDB0();
u32 *func_8008007C();
void func_8013DAFC(u32 *p, u32 *ot)
{
    u32 *m = p;
    u32 w;
    s32 c;

    p += 4;
    if ((g_PurifiedAreas & 0x10) || g_InsideWeaponlessInterior != 0 || g_Tomba_zone >= 0x2C) {
        w = *m;
        func_8008007C(func_8007FDB0(p, ot, w & 0xFFFF), ot, w >> 16);
    } else {
        c = 0x800;
        gte_ldfcdir(c, c, c);
        w = *m;
        f_UpdateThirdReadyOrNotKujaraDialogue(func_8013F418(p, ot, w & 0xFFFF), ot, w >> 16);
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
void func_8013DBC0(u8 *a, u8 *b) {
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
void func_8013DD58(u8 *a)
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
        func_8013DBC0(a, o);
    }
}

void func_8013DE84(void *arg0) {
    M2C_FIELD(arg0, s16 *, 0x60) = 0xD;
    M2C_FIELD(arg0, s16 *, 0x62) = 0x38F7;
    M2C_FIELD(arg0, s16 *, 0x64) = -0x6F40;
    M2C_FIELD(arg0, s16 *, 0x66) = -0x6F39;
    M2C_FIELD(arg0, s16 *, 0x68) = -0x6040;
    M2C_FIELD(arg0, s16 *, 0x6A) = -0x6039;
    M2C_FIELD(arg0, s16 *, 0x6C) = 0x28;
    M2C_FIELD(arg0, s16 *, 0x6E) = 0x78;
    M2C_FIELD(arg0, s16 *, 0x70) = 0;
}

static inline void Swing8013DECC(u8 *a)
{
    s32 s = (rsin(H(a, 0x42)) + 0x1000) << 15;

    s >>= 16;

    H(a, 0x54) = s >> 5;
    H(a, 0x58) = (s * 5) >> 2;
    UH(a, 0x50) += 0x200;
    W(a, 0x30) += H(a, 0x50) << 8;
}
void func_8013DECC(u8 *a)
{
    switch (a[5]) {
    case 0:
        H(a, 0x50) = -0x3C00;
        H(a, 0x42) = -0x400;
        H(a, 0x54) = 0;
        H(a, 0x56) = 0;
        H(a, 0x58) = 0;
        a[5] = 1;
        a[0] |= 8;
    case 1:
        UH(a, 0x42) += 0x22;
        if (H(a, 0x50) > 0) {
            a[5]++;
            break;
        }
        Swing8013DECC(a);
        break;
    case 2:
        UH(a, 0x42) += 0x22;
        Swing8013DECC(a);
        break;
    }
}

void func_8013DFE4(u8 *a)
{
    u8 *p;

    switch (a[4]) {
    case 0:
        if (f_InitializeSinglePartActorModel(a, 0xC, 0x21) != 0) {
            break;
        }
        *(s16 *)(a + 0x80) = 0x38;
        *(s16 *)(a + 0x82) = 0x70;
        *(s16 *)(a + 0x84) = 0x8C;
        a[0] = 1;
        a[0x29] = 0;
        *(s16 *)(a + 0x86) = 0xF0;
        a[4] = 1;
        a[5] = 0;
    case 1:
        if (g_ScriptedInteractionMode_u8 != 0) {
            break;
        }
        if (a[3] == 1) {
            func_8013DECC(a);
        } else {
            switch (a[5]) {
            case 0:
                *(s16 *)(a + 0x40) = 0x1E;
                *(s16 *)(a + 0x54) = 0x400;
                *(s16 *)(a + 0x56) = 0;
                *(s16 *)(a + 0x58) = 0;
                a[5] = 1;
            case 1:
                if (!((*(s16 *)(a + 0x40))-- > 0)) {
                    a[0] = 2;
                    a[4] = 2;
                } else {
                    *(s32 *)(a + 0x2C) += *(s16 *)(a + 0x4E) << 8;
                    *(s32 *)(a + 0x30) += *(s16 *)(a + 0x50) << 8;
                    *(s32 *)(a + 0x34) += *(s16 *)(a + 0x52) << 8;
                }
                break;
            }
        }
        f_ResolveActorAreaPlanePosition(a);
        if (f_ClassifyActorDirectionalTerrainAlongFacing(a, *(s16 *)(a + 0x80), 0)) {
            a[0] = 2;
            a[4] = 2;
            break;
        }
        if (f_TestKujaraRanchActorVisibleForApproxLocation(a)) {
            f_UpdateActorUnscaledModelTransforms(a);
        }
        break;
    case 2:
        f_SpawnTransientEffectAtFixedPosition(0x503, a + 0x2C, -0x1E);
    case 3:
        p = *(u8 **)(a + 0x10);
        if (p != NULL) {
            *(s32 *)(p + 0x14) = 0;
        }
        f_DestroyActor(a);
        break;
    }
}

void func_8013E1DC(void *arg0) {
    u16 temp_v0;
    u8 temp_v1;

    temp_v1 = M2C_FIELD(arg0, u8 *, 5);
    switch (temp_v1) {                              /* irregular */
    case 0:
        M2C_FIELD(arg0, u16 *, 0x40) = 0x1EU;
        M2C_FIELD(arg0, s16 *, 0x54) = 0x400;
        M2C_FIELD(arg0, s16 *, 0x56) = 0;
        M2C_FIELD(arg0, s16 *, 0x58) = 0;
        M2C_FIELD(arg0, u8 *, 5) = 1U;
        /* fallthrough */
    case 1:
        temp_v0 = M2C_FIELD(arg0, u16 *, 0x40);
        M2C_FIELD(arg0, u16 *, 0x40) = (u16) (temp_v0 - 1);
        if ((temp_v0 << 0x10) <= 0) {
            M2C_FIELD(arg0, s8 *, 0) = 2;
            M2C_FIELD(arg0, s8 *, 4) = 2;
            return;
        }
        M2C_FIELD(arg0, s32 *, 0x2C) = (s32) (M2C_FIELD(arg0, s32 *, 0x2C) + (M2C_FIELD(arg0, s16 *, 0x4E) << 8));
        M2C_FIELD(arg0, s32 *, 0x30) = (s32) (M2C_FIELD(arg0, s32 *, 0x30) + (M2C_FIELD(arg0, s16 *, 0x50) << 8));
        M2C_FIELD(arg0, s32 *, 0x34) = (s32) (M2C_FIELD(arg0, s32 *, 0x34) + (M2C_FIELD(arg0, s16 *, 0x52) << 8));
        return;
    }
}

u8 *f_AllocateActorRecordByType();
void func_8013DFE4();
/* Allocates the mode-selected Snow Firefly auxiliary actor and copies either a fixed position or scaled
 * velocity vector into it. */
u8 *f_SpawnSnowFireflyAuxiliaryActor(s16 kind, u8 *parent, s32 *pos, s16 *vel) {
    u8 *p;


    p = f_AllocateActorRecordByType(2, 2, 0);

    if (p == 0) {
        return 0;
    }
    W(p, 0x1C) = (s32)func_8013DFE4;
    W(p, 0x10) = (s32)parent;
    p[2] = 0x43;
    p[3] = kind;
    p[0x2A] = parent[0x2A];
    if (kind == 1) {
        W(p, 0x2C) = pos[0];
        W(p, 0x30) = pos[1];
        W(p, 0x34) = pos[2];
    } else {
        W(p, 0x2C) = pos[0];
        W(p, 0x30) = pos[1];
        W(p, 0x34) = pos[2];
        H(p, 0x4E) = vel[0] * 50;
        H(p, 0x50) = vel[1] * 50;
        H(p, 0x52) = vel[2] * 50;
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
void func_8013E3D4(s16 kind, s16 idx)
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
void f_UpdateNestReleasedSnowFireflyMotion(u8 *a)
{
    switch (a[5]) {
    case 0:
        a[5]++;
        a[0x2A] = 4;
        {
            s32 rs_t = a[3] << 9;
            *(s16 *)(a + 0x4E) = rs_t;
        }
        *(s16 *)(a + 0x4A) = -4 - a[3] * 2;
    case 1:
        f_ResolveActorAreaPlanePosition(a);
        f_ApplyAreaPlaneDirectionToActor(a);
        *(s16 *)(a + 0x32) += *(u16 *)(a + 0x4A);
        *(s16 *)(a + 0x44) = rsin(*(s16 *)(a + 0x4E));
        *(s16 *)(a + 0x4E) += 0x40;
        *(s32 *)(a + 0x2C) += *(s16 *)(a + 0x48) * *(s16 *)(a + 0x44);
        *(s32 *)(a + 0x34) += *(s16 *)(a + 0x4C) * *(s16 *)(a + 0x44);
        *(s32 *)(a + 0x2C) -= *(s16 *)(a + 0x48) << 9;
        *(s32 *)(a + 0x34) -= *(s16 *)(a + 0x4C) << 9;
        f_ResolveActorFacingTerrainContact(a, *(s16 *)(a + 0x80), 0);
        if (D_800BFA0C & 0x80) {
            a[0x5E] = 1;
            a[5] = 0;
        }
        break;
    }
}

extern u16 D_801442A8[][3];
/* Initializes a free Snow Firefly from its indexed spawn table and updates its independent vertical and
 * horizontal sinusoidal motion. */
void f_UpdateFreeSnowFireflyMotion(u8 *a)
{
    switch (a[5]) {
    case 0:
        a[5]++;
        UH(a, 0x2E) = D_801442A8[a[3]][0];
        UH(a, 0x32) = D_801442A8[a[3]][1];
        UH(a, 0x36) = D_801442A8[a[3]][2];
        H(a, 0x4E) = (rand() & 3) << 10;
        H(a, 0x50) = a[3] << 9;
    case 1:
        UH(a, 0x50) += 0x20;
        W(a, 0x30) += rsin(H(a, 0x50)) << 6;
        *(volatile s16 *)(a + 0x44) = (u32)rsin(H(a, 0x4E)) >> 1;
        W(a, 0x2C) += H(a, 0x48) * H(a, 0x44);
        W(a, 0x34) += H(a, 0x4C) * H(a, 0x44);
        UH(a, 0x4E) += 0x80;
        break;
    }
}

extern s32 D_800BF858;
extern u8 g_FrameCounter_u8_2;
/* Moves a captured Snow Firefly along the terrain plane and retires stale inactive instances while clearing
 * the singleton flag. */
void f_UpdateCapturedSnowFireflyMotion(u8 *a)
{
    switch (a[5]) {

    case 0:
        a[5]++;
        {
            u8 r = g_FrameCounter_u8_2;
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
        D_800BF858 = 0;
    }
}

void func_8013CC28();
/* f_UpdateSnowFireflyLinkedDelivery, inlined */
static inline void f_UpdateSnowFireflyLinkedDelivery_inl(void *arg0) {
    u16 temp_v0;
    u8 temp_v1;
    void *temp_a2;

    temp_v1 = M2C_FIELD(arg0, u8 *, 5);
    temp_a2 = M2C_FIELD(arg0, void **, 0x10);
    switch (temp_v1) {
    case 0:
        M2C_FIELD(arg0, u16 *, 0x40) = 0x3CU;
        M2C_FIELD(arg0, s16 *, 0x60) = 0;
        M2C_FIELD(arg0, s16 *, 0x62) = -0x20;
        M2C_FIELD(arg0, s16 *, 0x64) = 0;
        M2C_FIELD(arg0, u8 *, 5) = (u8) (M2C_FIELD(arg0, u8 *, 5) + 1);
        /* fallthrough */
    case 1:
        temp_v0 = M2C_FIELD(arg0, u16 *, 0x40) - 1;
        M2C_FIELD(arg0, u16 *, 0x40) = temp_v0;
        if ((temp_v0 << 0x10) == 0) {
            M2C_FIELD(arg0, u8 *, 5) = (u8) (M2C_FIELD(arg0, u8 *, 5) + 1);
        }
        f_PositionActorFromModelParts(arg0, 1, M2C_FIELD(temp_a2, s32 *, 0xDC), 0, arg0 + 0x60);
        return;
    case 2:
        f_AddItemWithMessage(0x75, 1, temp_a2);
        f_StartEvent(0x6D);
        M2C_FIELD(arg0, s8 *, 4) = 3;
        return;
    }
}
/* func_8013EDD8, inlined */
static inline void func_8013EDD8_inl(void *arg0) {
    u8 temp_a1;
    u8 temp_v0;

    if (g_Tomba_health != 0) {
        if (M2C_FIELD(arg0, u8 *, 0x5E) == 2) {
            D_800BF858 = 0;
            g_GameState.pad1[0x19C] += 1;
        } else {
            temp_a1 = M2C_FIELD(arg0, u8 *, 3);
            temp_v0 = g_GameState.pad1[0x19B] | (1 << temp_a1);
            g_GameState.pad1[0x19B] = temp_v0;
            if ((temp_v0 & 0x1F) == 0x1F) {
                f_UpdateEvent(0x6C, temp_a1);
            }
        }
        f_StartEvent(0x6D);
        f_AddItemWithMessage(0x75, 1);
        M2C_FIELD(arg0, s8 *, 4) = 3;
    }
}
/* Main Snow Firefly lifecycle across nest-released, free, captured, and linked-delivery modes; collection
 * updates events 0x6C/0x6D and grants item 0x75.\n\nEvent ownership atlas: starts 0x6D Collect Snow
 * Fireflies; completes 0x6C Snow Firefly Nest. */
void f_UpdateSnowFireflyActor(u8 *a)
{
    switch (a[4]) {
    case 0:
        a[0xB] = 0x16;
        *(void **)(a + 0x7C) = func_8013CC28;
        a[0xD] = 1;
        a[0] = 1;
        *(s32 *)(a + 0x78) = 0;
        *(s16 *)(a + 0x80) = 0x28;
        *(s16 *)(a + 0x82) = 0x50;
        *(s16 *)(a + 0x84) = 0x28;
        *(s16 *)(a + 0x86) = 0x50;
        a[4]++;
        break;
    case 1:
        f_TestAndQueueActorForRender(a);
        switch (a[0x5E]) {
        case 0:
            f_UpdateNestReleasedSnowFireflyMotion(a);
            break;
        case 1:
            f_UpdateFreeSnowFireflyMotion(a);
            break;
        case 2:
            f_UpdateCapturedSnowFireflyMotion(a);
            break;
        case 3:
            f_UpdateSnowFireflyLinkedDelivery_inl(a);
            break;
        }
        break;
    case 2:
        f_TestAndQueueActorForRender(a);
        switch (a[5]) {
        case 0:
        case 1:
            break;
        case 2:
            a[5] = 3;
            break;
        case 3:
            func_8013EDD8_inl(a);
            break;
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

void f_UpdateSnowFireflyActor();
/* Allocates a Snow Firefly actor for the requested movement/delivery mode, enforcing the caught-firefly
 * limits and captured singleton gate. */
u8 *f_SpawnSnowFireflyActor(u8 *a, s32 b, s32 c)
{
    u8 *p;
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
        *(void **)(p + 0x1C) = f_UpdateSnowFireflyActor;
        p[0x5E] = b;
        p[3] = c;
        if (b == 3) {
            *(s32 *)(p + 0x10) = c;
        } else {
            if (b == 1) {
                return p;
            }
            *(s16 *)(p + 0x2E) = *(s16 *)(a + 2);
            *(s16 *)(p + 0x32) = *(s16 *)(a + 6);
            *(s16 *)(p + 0x36) = *(s16 *)(a + 0xA);
            p[0x2A] = g_Tomba_zone;
        }
    }
    return p;
}

/* Positions a linked-delivery Snow Firefly from its parent model, then grants item 0x75 and starts Collect
 * Snow Fireflies (event 0x6D).\n\nEvent ownership atlas: starts 0x6D Collect Snow Fireflies. */
void f_UpdateSnowFireflyLinkedDelivery(void *arg0) {
    u16 temp_v0;
    u8 temp_v1;
    void *temp_a2;

    temp_v1 = M2C_FIELD(arg0, u8 *, 5);
    temp_a2 = M2C_FIELD(arg0, void **, 0x10);
    switch (temp_v1) {                              /* irregular */
    case 0:
        M2C_FIELD(arg0, u16 *, 0x40) = 0x3CU;
        M2C_FIELD(arg0, s16 *, 0x60) = 0;
        M2C_FIELD(arg0, s16 *, 0x62) = -0x20;
        M2C_FIELD(arg0, s16 *, 0x64) = 0;
        M2C_FIELD(arg0, u8 *, 5) = (u8) (M2C_FIELD(arg0, u8 *, 5) + 1);
        /* fallthrough */
    case 1:
        temp_v0 = M2C_FIELD(arg0, u16 *, 0x40) - 1;
        M2C_FIELD(arg0, u16 *, 0x40) = temp_v0;
        if ((temp_v0 << 0x10) == 0) {
            M2C_FIELD(arg0, u8 *, 5) = (u8) (M2C_FIELD(arg0, u8 *, 5) + 1);
        }
        f_PositionActorFromModelParts(arg0, 1, M2C_FIELD(temp_a2, s32 *, 0xDC), 0, arg0 + 0x60);
        return;
    case 2:
        f_AddItemWithMessage(0x75, 1, temp_a2);
        f_StartEvent(0x6D);
        M2C_FIELD(arg0, s8 *, 4) = 3;
        return;
    }
}

extern s16 g_Tomba_health;
void func_8013EDD8(void *arg0) {
    u8 temp_a1;
    u8 temp_v0;

    if (g_Tomba_health != 0) {
        if (M2C_FIELD(arg0, u8 *, 0x5E) == 2) {
            D_800BF858 = 0;
            g_GameState.pad1[0x19C] += 1;
        } else {
            temp_a1 = M2C_FIELD(arg0, u8 *, 3);
            temp_v0 = g_GameState.pad1[0x19B] | (1 << temp_a1);
            g_GameState.pad1[0x19B] = temp_v0;
            if ((temp_v0 & 0x1F) == 0x1F) {
                f_UpdateEvent(0x6C, temp_a1);
            }
        }
        f_StartEvent(0x6D);
        f_AddItemWithMessage(0x75, 1);
        M2C_FIELD(arg0, s8 *, 4) = 3;
    }
}

extern u8 *g_FileTableEntry11;
void func_8013EE84(u8 *a)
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
#define U_0cc7(p, o) (*(u16 *)((p) + (o)))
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
extern T2Sprt16b *g_UiPrimitiveCursor_T2Sprt16bPtr;
void func_8013F0DC(u8 *a)
{
    s32 w2 = a[0x10] * 2;
    s32 size = w2 * a[0x11];
    u16 sx = U_0cc7(a, 0x28);
    u16 sy = U_0cc7(a, 0x2A);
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
            p->clut = U_0cc7(a, 6) + ((t & 0xF00) >> 2);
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
    SetDrawMode(p, 0, 0, U_0cc7(a, 4), 0);
    p->tag = (u32)start | 0x02000000;
    { u32 *q = (u32 *)p + 3; g_UiPrimitiveCursor_T2Sprt16bPtr = (T2Sprt16b *)q; }
    *(T2Sprt16b **)&g_RenderOrderingTables[0x7FF] = p;
}

// ASM by design: hand-written GTE routine (no stack frame, trapping add / addi / sub: never emitted by gcc 2.8.1).
INCLUDE_ASM("asm/a04/nonmatchings/a04", func_8013F418);

// ASM by design: hand-written GTE routine (no stack frame, trapping add / addi / sub: never emitted by gcc 2.8.1).
INCLUDE_ASM("asm/a04/nonmatchings/a04", f_UpdateThirdReadyOrNotKujaraDialogue);
