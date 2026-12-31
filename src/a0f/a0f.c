#include "common.h"
#include "game.h"
#include "m2c.h"
#include "gte.h"
#include "psyq/gtemac.h"
typedef struct { s16 x, y, w, h; } ClutRect;

extern u8 D_1F800246_u8;
#define H(p, o) (*(s16 *)((u8 *)(p) + (o)))

void func_80109320(u8 *a, u8 *b)
{
    s16 dx, dz;
    if (a[0] == 4 && a[0x2B] == 0) {
        if (f_TestWrappedAngleSide(H(a, 0x56), (s16)f_CalculateYawFromPositionToPoint(a + 0x2C, H(b, 0x2E), H(b, 0x36)), 0) != 0) {
            dx = H(a, 0x2E) - H(b, 0x2E);
            dz = H(a, 0x36) - H(b, 0x36);
            if (SquareRoot0(dx * dx + dz * dz) > 0x100) {
                a[0x2B] = 1;
                D_1F800246_u8 = 0;
            }
        } else if (func_800240FC(a, b) != 0) {
            if (((*(u16 *)(*(u8 **)(b + 0xC0) + 8) + 0x100) & 0xFFF) <= 0x200U) {
                b[0x29] = 1;
                a[0] = 0xA;
                a[4] = 2;
                a[6] = 2;
                a[5] = 3;
                D_1F800246_u8 = 3;
            }
        }
    }
}

extern s32 g_ContactAngle;
#define U(p, o) (*(u16 *)((u8 *)(p) + (o)))
typedef struct { u8 pad[0x2E]; u16 x; u8 pad2[6]; u16 z; } ArenaXZ;
void func_80109458(u8 *a, u8 *b)
{
    s32 r = f_ClassifyTombaActorCylinderContact(a, b, 1);
    s32 t, u, s, x, y, z;
    if (r < 0) {
        return;
    }
    b[0x5F] = f_TestWrappedAngleSide((s16)(*(u16 *)&g_ContactAngle + 0x800), H(b, 0x60), 1) + 2;
    s = a[0x144];
    switch (s) {
    case 1:
        if ((g_GameState.area != 14 || b[0xBF] == 0) && !(b[0] & 0x18) && r < 2) {
            f_StartActorImpactOrTombaRebound(b, 6, 3, 0x1E);
            return;
        }
        break;
    case 2:
        if (b[0] & 0xA) {
            if (U(a, 0x17E) & 0x200) {
                return;
            }
            x = (rcos(g_ContactAngle) * (H(a, 0x80) + H(b, 0x80))) >> 12;
            y = (rsin(g_ContactAngle) * (H(a, 0x80) + H(b, 0x80))) >> 12;
            U(b, 0x2E) = U(a, 0x2E) - x;
            U(b, 0x36) = U(a, 0x36) + y;
            return;
        }
        z = g_ContactAngle;
        b[0] = 3;
        b[4] = s;
        b[5] = 0;
        b[6] = 0;
        b[0x2B] = (z + 0x800) >> 4;
        return;
    }
    if (U(a, 0x17E) & 0x200) {
        return;
    }
    t = (rcos(g_ContactAngle) * (H(a, 0x80) + H(b, 0x80))) >> 12;
    u = (rsin(g_ContactAngle) * (H(a, 0x80) + H(b, 0x80))) >> 12;
    ((ArenaXZ *)b)->x = U(a, 0x2E) - t;
    ((ArenaXZ *)b)->z = U(a, 0x36) + u;
    a[0x2B] = g_ContactAngle >> 4;
    f_TryApplyTombaActorDamage(a, b, 1, 0);
}

extern u8 D_1F800253;
#define F16(p, o) M2C_FIELD(p, s16 *, o)
#define FU16(p, o) M2C_FIELD(p, u16 *, o)
s32 func_80109694(u8 *a, u8 *b) {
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
extern void (*D_8009D1D4[])(void);
extern void (*D_8009D22C[])(void);
extern void (*D_8009D314[])(u8 *);
extern void (*D_8009D52C[])(u8 *);
extern void (*D_800A4AF8[])(void);
extern void (*D_800A4B50[])(void);
extern void (*D_800A4AA0[])(u8 *);
extern u8 g_CameraState_u8Array[];
extern u8 D_1F8000DC[];
s32 func_80109808(u8 *a, u8 *b, u8 *c) {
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

extern s32 D_1F800088;
extern u8 *D_1F800084;
s32 func_80109AEC(u8 *a, u8 *b, u8 *c) {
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

extern u8 g_ActorLoopCount_u8;
void func_80109C64(u8 *a, u8 *b, u8 *c) {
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
    g_ActorLoopCount_u8 = 0;
}

#define H_f12c(p, o) (*(s16 *)((u8 *)(p) + (o)))
#define H_f12c(p, o) (*(s16 *)((u8 *)(p) + (o)))
extern s32 rsin();
extern s32 rcos();
extern void f_ApplyTombaSupportedContactState();
#define H_f12c(p, o) (*(s16 *)((u8 *)(p) + (o)))
s32 func_80109ED8(u8 *a, u8 *b, u8 *c)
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

extern u8 **g_ActorListA;
extern u8 g_ActorListACount;
extern s16 g_ActorListBCount_s16;
extern u8 g_ActorListBCount;
extern u8 g_ActorLoopCount2;
extern u8 **g_ActorListB;
void func_8010A2D4(void)
{
    u8 **l = g_ActorListA;
    u8 *e;
    u8 **m;
    u8 *o;
    g_ActorLoopCount2 = g_ActorListACount;
    if (g_ActorListBCount_s16 == 0) {
        return;
    }
    while (g_ActorLoopCount2 != 0) {
        e = *l;
        g_ActorLoopCount2--;
        l++;
        if (e[0] != 2 && !(e[0] & 8)) {
            m = g_ActorListB;
            g_ActorLoopCount_u8 = g_ActorListBCount;
            while (g_ActorLoopCount_u8 != 0) {
                o = *m;
                g_ActorLoopCount_u8--;
                m++;
                if (o[0] & 1) {
                    switch (o[2]) {
                    case 0x17:
                        f_PushActorOutsidePartCylinder(e, o, *(u8 **)(o + 0xC0));
                        break;
                    case 0x18:
                        if (e[0] == 4 && func_800240FC(e) != 0) {
                            e[0x5E] = 1;
                            e[0] = 10;
                        }
                        break;
                    case 0x64:
                        if (e[2] == 0x6A) {
                            func_80109320(e, o);
                        }
                        break;
                    }
                }
            }
        }
    }
}

extern u8 *g_ActiveWorldActors;
void func_8010A47C(void)
{
    u8 *p;
    u8 **l;
    u8 *e;
    s32 r;

    if (*(s16 *)&g_ActorListACount == 0) {
        return;
    }
    for (p = g_ActiveWorldActors; p != NULL; p = *(u8 **)(p + 0x24)) {
        if (!(p[0] & 1) || p[0x2B] != 0) {
            continue;
        }
        l = g_ActorListA;
        g_ActorLoopCount_u8 = g_ActorListACount;
        while (g_ActorLoopCount_u8 != 0) {
            e = *l;
            g_ActorLoopCount_u8--;
            l++;
            if ((e[0] & 1) && e[2] == 0x6A && f_TestActorCylinderOverlap(p, e) != 0) {
                if (g_GameState.area == 14) {
                    if (e[0xBF] != 0) {
                        r = f_ApplyActiveColliderImpactResponse(p, e, 0, 0);
                    } else {
                        r = f_ApplyActiveColliderBlockingResponse(p, e, 0, 1);
                    }
                } else if (e[0] & 8) {
                    r = f_ApplyActiveColliderImpactResponse(p, e, 0, 0);
                } else {
                    r = f_ApplyActiveColliderBlockingResponse(p, e, 0, 1);
                }
                if (!(r & 0x80)) {
                    g_ActorLoopCount_u8 = 0;
                }
            }
        }
    }
}

extern u8 g_Tomba[];
s32 func_8010A5F8(void)
{
    u8 *a;
    u8 **p;
    u8 *b;
    u8 k;
    u8 *g;
    if (g_ActorListBCount_s16 == 0) {
        return;
    }
    a = g_ActiveWorldActors;
    if (a == NULL) {
        return;
    }
    g = g_Tomba;
    for (; a != NULL; a = *(u8 **)(a + 0x24)) {
        if ((a[0] & 1) && a[0x2B] == 0) {
            p = g_ActorListB;
            g_ActorLoopCount_u8 = g_ActorListBCount;
            while (g_ActorLoopCount_u8 != 0) {
                b = *p;
                g_ActorLoopCount_u8--;
                p++;
                if (b[0] & 1) {
                    switch (b[2]) {
                    case 18:
                        f_ResolveActiveColliderActorContact(a, b, 0);
                    case 23:
                        k = a[2];
                        if ((k == 0 || b != *(u8 **)(g + 0x158)) && b[0x47] != 2 && (k != 0 || b != *(u8 **)(g + 0x158))) {
                            f_ResolveActiveColliderPartContact(a, b, *(s32 *)(b + 0xC0), 0x1200);
                        }
                        break;
                    case 7:
                        func_80109C64(a, b, *(s32 *)(b + 0xC0));
                        break;
                    }
                }
            }
        }
    }
}

extern s8 g_SceneState[];
extern u8 g_ScriptedInteractionMode;
/* func_8010AEE4, inlined */
static inline void inl_8010AEE4(void *arg0, void *arg1) {
    u16 var_v0;

    if (f_TestActorCylinderOverlap(arg0, arg1) != 0) {
        if (M2C_FIELD(arg1, u8 *, 0x46) & 1) {
            var_v0 = M2C_FIELD(arg0, u16 *, 0x140) + 0x800;
        } else {
            var_v0 = M2C_FIELD(arg0, u16 *, 0x140);
        }
        M2C_FIELD(arg0, s8 *, 0x2B) = (s8) (var_v0 >> 4);
        f_TryApplyTombaActorDamage(arg0, arg1, 1, 0);
    }
}
/* func_8010AF60, inlined */
static inline void inl_8010AF60(u8 *a)
{
    u8 **l = g_ActorListA;
    u8 *p;
    g_ActorLoopCount_u8 = g_ActorListACount;
    while (g_ActorLoopCount_u8 != 0) {
        p = *l;
        g_ActorLoopCount_u8--;
        l++;
        if (p[0] & 1) {
            if (p[2] != 0x6A) {
                if (p[2] == 0xD3) {
                    inl_8010AEE4(a, p);
                }
            } else {
                func_80109458(a, p);
            }
        }
    }
}
static inline void inl_list148_8010A7A8(u8 *a)
{
    u8 **p;
    u8 *b;
    p = g_ActorListB;
    g_ActorLoopCount_u8 = g_ActorListBCount;
    while (g_ActorLoopCount_u8 != 0) {
        b = *p;
        g_ActorLoopCount_u8--;
        p++;
        if (b[0] & 1) {
            switch (b[2]) {
            case 18:
                f_ResolveTombaType12ActorContact(a, b);
                break;
            case 7:
                func_80109ED8(a, b, *(s32 *)(b + 0xC0));
                break;
            case 23:
                if (b[0x47] == 2) {
                    func_80109808(a, b, *(s32 *)(b + 0xC0));
                } else {
                    f_ResolveActorAgainstPartCylinderContact(a, b, *(s32 *)(b + 0xC0));
                }
                break;
            }
        }
    }
}
void func_8010A7A8(void)
{
    u8 *g = g_Tomba;
    u16 v, m;

    f_PrepareTombaCollisionFrame(g);
    switch (g[0]) {
    case 0:
    case 6:
        break;
    case 2:
        if (*(u32 *)(g + 0x158) < 2) {
            inl_list148_8010A7A8(g);
        }
        break;
    case 1:
    case 3:
    case 4:
    case 5:
    case 7:
    default:
        f_ResolveTombaClass5ActorContacts(g);
        inl_8010AF60(g);
        if (*(u32 *)(g + 0x158) < 2) {
            inl_list148_8010A7A8(g);
        }
        break;
    }
    func_8010A47C();
    func_8010A5F8();
    func_8010A2D4();
    if (g_ScriptedInteractionMode == 0 && g_SceneState[5] == 0) {
        v = *(u16 *)(g + 0x6A);
        m = v & 0xF00;
        if (v & 0x8000) {
            *(u16 *)(g + 0x6A) = 0;
            g_SceneState[0x16] = 0;
            if (m == 0x700) {
                g[0] = 3;
                g[4] = 2;
                g[5] = 5;
                g[6] = 0;
                g[7] = 0;
            }
        }
    }
}

extern u8 **g_ActorListBPrevious;
extern u8 g_ActorListBPreviousCount;
extern void *D_1F800080;
void *func_8010AB94(u8 *a)
{
    u8 **l = g_ActorListBPrevious;
    u8 *p;

    g_ActorLoopCount_u8 = g_ActorListBPreviousCount;
    while (g_ActorLoopCount_u8 != 0) {
        p = *l;
        g_ActorLoopCount_u8--;
        l++;
        if (p[0] & 1) {
            switch (p[2]) {
            case 7:
                if (func_80109AEC(a, p, *(void **)(p + 0xC0)) != 0) {
                    a[0x164] = 3;
                    D_1F800080 = p;
                    g_ActorLoopCount_u8 = 0;
                }
                break;
            case 0x17:
                if (p[0x47] != 2 && f_TestTombaSupportPointAgainstPartBounds(a, p, *(void **)(p + 0xC0)) != 0) {
                    u16 x = *(u16 *)(p + 0x80);
                    u16 y;
                    p[0x29] = 1;
                    y = *(u16 *)(a + 0x80);
                    a[0x164] = 1;
                    a[0x15C] = 0;
                    D_1F800080 = p;
                    g_ActorLoopCount_u8 = 0;
                    *(s16 *)(a + 0x152) = x + y - 0xC;
                }
                break;
            }
        }
    }
    return D_1F800080;
}

extern u16 g_TombaZ_u16;
extern u16 g_TombaX_u16;
void func_8010ACE4(u8 *a)
{
    u16 v, m;
    if (g_ScriptedInteractionMode == 0 && g_SceneState[5] == 0) {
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

extern void *D_1F800080;
extern u8 g_ActorLoopCount_u8;
void func_8010AD58(u8 *a, u8 *b)
{
    if (func_80109AEC(a, b, *(void **)(b + 0xC0)) != 0) {
        a[0x164] = 3;
        D_1F800080 = b;
        g_ActorLoopCount_u8 = 0;
    }
}

void func_8010ADA8(u8 *a, u8 *b)
{
    u16 t, u;
    if (b[0x47] != 2 && f_TestTombaSupportPointAgainstPartBounds(a, b, *(void **)(b + 0xC0)) != 0) {
        t = *(u16 *)(b + 0x80);
        b[0x29] = 1;
        u = *(u16 *)(a + 0x80);
        a[0x164] = 1;
        a[0x15C] = 0;
        D_1F800080 = b;
        g_ActorLoopCount_u8 = 0;
        *(u16 *)(a + 0x152) = t + u - 0xC;
    }
}

void func_8010AE24(void *a, u8 *b)
{
    if (b[0x47] == 2) {
        func_80109808(a, b, *(void **)(b + 0xC0));
    } else {
        f_ResolveActorAgainstPartCylinderContact(a, b, *(void **)(b + 0xC0));
    }
}

extern u8 *D_800E7FD8;
void func_8010AE6C(u8 *a, u8 *b)
{
    if (b[0x47] != 2 && (a[2] != 0 || b != D_800E7FD8)) {
        f_ResolveActiveColliderPartContact(a, b, *(void **)(b + 0xC0), 0x1200);
    }
}

s32 func_8010AEC0(s32 arg0, s32 arg1) {
    return func_80109ED8(arg0, arg1, M2C_FIELD(arg1, s32 *, 0xC0));
}

void func_8010AEE4(void *arg0, void *arg1) {
    u16 var_v0;

    if (f_TestActorCylinderOverlap() != 0) {
        if (M2C_FIELD(arg1, u8 *, 0x46) & 1) {
            var_v0 = M2C_FIELD(arg0, u16 *, 0x140) + 0x800;
        } else {
            var_v0 = M2C_FIELD(arg0, u16 *, 0x140);
        }
        M2C_FIELD(arg0, s8 *, 0x2B) = (s8) (var_v0 >> 4);
        f_TryApplyTombaActorDamage(arg0, arg1, 1, 0);
    }
}

void func_8010AF60(u8 *a)
{
    u8 **l = g_ActorListA;
    u8 *p;
    g_ActorLoopCount_u8 = g_ActorListACount;
    while (g_ActorLoopCount_u8 != 0) {
        p = *l;
        g_ActorLoopCount_u8--;
        l++;
        if (p[0] & 1) {
            if (p[2] != 0x6A) {
                if (p[2] == 0xD3) {
                    inl_8010AEE4(a, p);
                }
            } else {
                func_80109458(a, p);
            }
        }
    }
}

void func_8010B078(u8 *a)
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
            case 0x12:
                f_ResolveTombaType12ActorContact(a, e);
                break;
            case 7:
                func_80109ED8(a, e, *(void **)(e + 0xC0));
                break;
            case 0x17:
                if (e[0x47] == 2) {
                    func_80109808(a, e, *(void **)(e + 0xC0));
                } else {
                    f_ResolveActorAgainstPartCylinderContact(a, e, *(void **)(e + 0xC0));
                }
                break;
            }
        }
    }
}

void func_8010B194(void *arg0, void *arg1) {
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

extern u8 D_800BF840;
extern u16 g_ButtonsHeld;
extern s16 g_ForwardButton;
extern s16 g_BackwardButton;
void func_8010B2F8(u8 *a, u8 *b) {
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
        f_UpdateTombaClingVerticalMotion(a, b, 1);
    } else {
        if (H(a, 0x42) >= 0x97) {
            D_800BF840 = 0x48;
        }
        f_UpdateTombaClingVerticalMotion(a, b, 3);
    }
}

extern u16 g_FrameCounter;
s32 func_8010B4E8(u8 *a, u8 *b, s32 skip) {
    u8 *p;
    s16 ang;

    a[0x160] = 0;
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
            func_8010B2F8(a, b);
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
            func_8010B2F8(a, b);
            f_AdvanceActorSkeletalAnimation(a);
            break;
        case 5:
            f_AdvanceActorSkeletalAnimation(a);
            if (g_ButtonsHeld & 0x10) {
                if (!(g_FrameCounter & 3)) {
                    f_PlaySoundEffect(0x27, -5, -0x46);
                }
                f_SetTombaAnimationIfChanged(a, 0x34, 0);
                f_UpdateTombaClingVerticalMotion(a, b, 0);
            } else if (g_ButtonsHeld & 0x40) {
                if (!(g_FrameCounter & 3)) {
                    f_PlaySoundEffect(0x27, -3, -0x46);
                }
                f_SetTombaAnimationIfChanged(a, 0x3D, 0);
                f_UpdateTombaClingVerticalMotion(a, b, 1);
            } else {
                a[7] = 3;
                H(a, 0x42) = 8;
                f_SetTombaAnimationIfChanged(a, 0x29, 4);
                H(a, 0x40) = 0x5A;
                f_UpdateTombaClingVerticalMotion(a, b, 3);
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
                    f_UpdateTombaClingVerticalMotion(a, b, 1);
                } else {
                    f_AdvanceActorSkeletalAnimation(a);
                    f_UpdateTombaClingVerticalMotion(a, b, 3);
                }
            } else {
                H(a, 0x40) = 0x5A;
                H(a, 0x42) = 8;
                a[7] = 3;
                f_SetTombaAnimationIfChanged(a, 0xA9, 0);
                f_UpdateTombaClingVerticalMotion(a, b, 3);
            }
            break;
        }
    } else {
        f_UpdateTombaClingVerticalMotion(a, b, 3);
    }
    p = *(u8 **)(a + 0x10);
    if (*(s32 *)(a + 0x158) != 0) {
        ang = H(a, 0x56) + 0x800;
        H(a, 0x2E) = H(p, 0x2C) + ((rcos(ang) * H(a, 0x152)) >> 12);
        H(a, 0x36) = H(p, 0x34) - ((rsin(ang) * H(a, 0x152)) >> 12);
        H(a, 0x32) = H(p, 0x30) + H(a, 0x156);
        return 0;
    }
    H(a, 0x32) = H(p, 0x30) + H(a, 0x156);
    return 1;
}

extern s8 g_ScriptedAudioMixBoost_s8Array[];
extern u8 D_800BFA1A;
void func_8010B960(void *arg0) {
    *((s8 *)g_ScriptedAudioMixBoost_s8Array) = 1;
    f_SpawnTombaMovementHintController();
    M2C_FIELD(arg0, s8 *, 1) = 1;
    f_UpdateTombaMovementOrientation(arg0);
    M2C_FIELD(arg0, s16 *, 0x142) = 0;
    M2C_FIELD(arg0, s16 *, 0x58) = 0;
    f_ResetTombaControlState(arg0);
    f_ApplyTombaFacingYaw(arg0);
    f_SetTombaAnimationIfChanged(arg0, 2, 0);
    f_SpawnLinkedActorShadow(arg0);
    if (!(D_800BFA1A & 0x20)) {
        f_BeginScriptedInteractionAudio(1, 5);
        f_StopVoicePlayback();
        M2C_FIELD(arg0, s8 *, 4) = 4;
    }
}

s32 func_8010BA04(s32 arg0, s32 arg1) {
    s32 var_a3;
    void *temp_a1;

    temp_a1 = M2C_FIELD(arg0, void **, 0x158);
    var_a3 = 0;
    if ((M2C_FIELD(temp_a1, u8 *, 0xC) == 4) && (M2C_FIELD(temp_a1, u8 *, 2) == 0x17)) {
        var_a3 = func_8010B4E8(arg0, (s32) temp_a1, arg1);
    }
    return var_a3;
}

typedef struct { u16 lo; u16 hi; } Fix;
typedef struct {
    Fix at[3];
    Fix pos[3];
    s16 dir[3];
    u8 pad1E[0x2A];
    u8 m[0x20];
} Cam;
extern Cam g_Camera_Cam;
extern u16 g_CameraDistance;
#define U(p, o) (*(u16 *)((u8 *)(p) + (o)))
#define W(p, o) (*(s32 *)((u8 *)(p) + (o)))
void func_8010BA54(u8 *a, u8 *b, s32 ang)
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
            if (W(a, 0x60) < 0x190) {
                return;
            }
            h = 0x190;
        } else {
            dist = 0x3E8;
            h = 0x320;
        }
        t = ang + 0x800;
        t = U(b, 0x56) + t;
    } else {
        h = 0x190;
        t = U(b, 0x56) + 0x800;
        dist = -g_CameraDistance;
    }
    c = &g_Camera_Cam;
    d = c->at[1].hi + h - c->pos[1].hi;
    if ((u16)(d + 10) >= 0x15) {
        W(c, 4) -= (d << 16) >> 3;
    } else {
        c->at[1].hi = c->pos[1].hi - h;
        a[0x66] |= 2;
    }
    x = U(b, 0x2E) + ((rcos(t) * dist) >> 12);
    z = U(b, 0x36) - ((rsin(t) * dist) >> 12) - g_Camera_Cam.at[2].hi;
    x = x - g_Camera_Cam.at[0].hi;
    t = ratan2(-z, x);
    dist = SquareRoot0(x * x + z * z);
    W(&g_Camera_Cam, 0) += rcos(t) * dist;
    W(&g_Camera_Cam, 8) -= rsin(t) * dist;
    if (dist < 0x191) {
        a[0x66] |= 1;
    }
}

extern u8 g_Camera_u8Array[];
void func_8010BC78(u8 *a, u8 *b)
{
    s16 ang;
    s32 x, z;
    s16 dx, dz, r, dist;
    s32 k;
    u16 t;
    s16 d16;

    {
        u8 *p = g_Tomba;
        ang = U(p, 0x56);
        if (H(p, 0x2E) > H(b, 0x2E)) {
            ang -= 0x100;
        } else {
            ang += 0x100;
        }
    }
    {
        u8 *c = g_Camera_u8Array;
        t = U(b, 0x7C);
        d16 = U(c, 6) + 0xC8 - t;
        if ((u16)(d16 + 10) >= 0x15) {
            W(c, 4) -= d16 << 13;
        } else {
            U(c, 6) = t - 0xC8;
            a[0x66] |= 2;
        }
    }
    k = 0x578;
    x = U(b, 0x2E) + ((rcos(ang) * k) >> 12);
    {
        u8 *c = g_Camera_u8Array;
        z = U(b, 0x36) - ((rsin(ang) * k) >> 12) - U(c, 0xA);
        dz = z;
        dx = x - U(c, 2);
        r = ratan2(-dz, dx);
        dist = SquareRoot0(dx * dx + dz * dz);
        W(c, 0) += rcos(r) * dist;
        W(c, 8) -= rsin(r) * dist;
    }
    if (dist < 0x191) {
        a[0x66] |= 1;
    }
}

typedef struct { s16 xl, x, yl, y, zl, z; } PosBE48;
extern u8 g_CameraUp;
extern s16 g_CameraDistance_s16_6;
extern u8 D_1F800246_u8_3;
extern u8 *D_1F800248_u8Ptr;
extern u8 *D_1F80024C_u8Ptr_2;
extern u8 g_SceneState_u8Array_22[];
extern u8 g_Camera_u8Array_5[];
void func_8010BC78(u8 *a, u8 *b);
void func_8010BE48(u8 *a)
{
    u8 *g;
    u8 *m;
    PosBE48 pos;

    switch (a[3]) {
    case 0:
        H(a, 0x26) = -0x3E8;
        g_CameraUp = 2;
        H(a, 0x56) = 0;
        g_CameraDistance_s16_6 = -0x6D6;
        a[3]++;
        break;
    case 1:
        if (D_1F800246_u8_3 != 0) {
            a[0x64] |= 0x80;
            a[3]++;
            ((void (*)())func_8010BC78)(a, D_1F800248_u8Ptr, 0);
            f_ApproachCameraPositionAndRebuildView(a, D_1F80024C_u8Ptr_2 + 0x2C);
        }
        break;
    case 2:
        if (D_1F800246_u8_3 == 0) {
            a[0x64] &= 0x7F;
            a[3]++;
            g_CameraUp = 2;
            H(a, 0x56) = 0;
            g_CameraDistance_s16_6 = -0x8CA;
            f_UpdateCameraFollowTomba();
            H(a, 0x68) = 0xC;
        } else if (D_1F800246_u8_3 == 1) {
            ((void (*)())func_8010BC78)(a, D_1F800248_u8Ptr, 0);
            f_ApproachCameraPositionAndRebuildView(a, D_1F80024C_u8Ptr_2 + 0x2C);
        } else if (D_1F800246_u8_3 == 2) {
            f_ApproachCameraPositionAndRebuildView(a, D_1F80024C_u8Ptr_2 + 0x2C);
            pos.x = U(D_1F800248_u8Ptr, 0x2E);
            pos.y = U(D_1F800248_u8Ptr, 0x7C) - 0x64;
            pos.z = 0xAF0;
            f_ApproachFixedPosition3D(g_Camera_u8Array_5, &pos, 0);
        } else {
            f_ApproachCameraPositionAndRebuildView(a, D_1F800248_u8Ptr + 0x2C);
            pos.x = U(D_1F800248_u8Ptr, 0x2E);
            pos.y = U(D_1F800248_u8Ptr, 0x7C) - 0x64;
            pos.z = 0xAF0;
            f_ApproachFixedPosition3D(g_Camera_u8Array_5, &pos, 0);
        }
        break;
    case 3:
        if (--H(a, 0x68) == 0) {
            g = g_SceneState_u8Array_22;
            if (g[0x39] != 0) {
                g[1] = 0;
                g[0x39] = 0;
            }
            a[3] = 1;
        }
        break;
    }
    m = g_Camera_u8Array_5;
    if (H(m, 6) < -0x3366) {
        a[0x74] = 2;
        H(m, 6) = -0x3366;
        H(a, 0x4A) = -0x3366;
    } else {
        a[0x74] = 0;
    }
}

void func_8010C098(void) {
}

void func_8010C0A0(void) {
}

typedef struct { s16 x, y, z, pad; } SVecC0A8;
extern SVecC0A8 g_ScratchVectorA_SVecC0A8;
extern SVecC0A8 g_ScratchVectorB_SVecC0A8;
extern u8 *D_1F80024C_u8Ptr;
/* Returns whether a copied weapon is within 230 units of the Last Evil Pig model attachment point on all
 * three axes. */
s32 f_TestLastEvilPigCopiedWeaponNearOwner(u8 *a)
{
    u8 *t;
    u16 x, y, z;
    u8 *p;
    s32 c;

    g_ScratchVectorA_SVecC0A8.x = 0;
    g_ScratchVectorA_SVecC0A8.y = -0x64;
    g_ScratchVectorA_SVecC0A8.z = 0;
    t = D_1F80024C_u8Ptr;
    ApplyMatrixSV(*(u8 **)(t + 0xE4) + 0x18, &g_ScratchVectorA_SVecC0A8, &g_ScratchVectorB_SVecC0A8);
    p = *(u8 **)(t + 0xE4);
    z = *(u16 *)(p + 0x34) + g_ScratchVectorB_SVecC0A8.z;
    c = (u16)(z - *(u16 *)(a + 0x36) + 0xE6) < 0x1CD;
    x = *(u16 *)(p + 0x2C) + g_ScratchVectorB_SVecC0A8.x;
    y = *(u16 *)(p + 0x30) + g_ScratchVectorB_SVecC0A8.y;
    if (c && (u16)(x - *(u16 *)(a + 0x2E) + 0xE6) < 0x1CD) {
        return (u16)(y - *(u16 *)(a + 0x32) + 0xE6) < 0x1CD;
    }
    return 0;
}

typedef struct { s16 x, y, z, pad; } SVec;
extern SVec g_ScratchVectorA;
extern SVec g_ScratchVectorB;
extern u16 g_LastEvilPigCopiedWeaponInitialSpeedById[];
/* func_8010DAC4, inlined */
static inline void inl_8010DAC4(u8 *a)
{
    u8 *t = D_1F80024C_u8Ptr;
    if (a[3] == 0) {
        g_ScratchVectorA.y = -0xB4;
    } else {
        g_ScratchVectorA.y = -0x3C;
    }
    g_ScratchVectorA.x = 0;
    g_ScratchVectorA.z = 0;
    ApplyMatrixSV(*(u8 **)(t + 0xE4) + 0x18, &g_ScratchVectorA, &g_ScratchVectorB);
    *(u16 *)(a + 0x2E) = *(u16 *)(*(u8 **)(t + 0xE4) + 0x2C) + g_ScratchVectorB.x;
    *(u16 *)(a + 0x32) = *(u16 *)(*(u8 **)(t + 0xE4) + 0x30) + g_ScratchVectorB.y;
    *(u16 *)(a + 0x36) = *(u16 *)(*(u8 **)(t + 0xE4) + 0x34) + g_ScratchVectorB.z;
}
/* func_8010D924, inlined */
static inline void inl_8010D924(u8 *a)
{
    u16 v = g_LastEvilPigCopiedWeaponInitialSpeedById[a[3]];
    *(u16 *)(a + 0x40) = 2;
    *(u16 *)(a + 0x44) = v;
}
/* Initializes a copied Blackjack, Grapple, or Doka Pin actor from the Last Pig model transform,
 * weapon-indexed speed, movement plane, and trail. */
void f_InitializeLastEvilPigCopiedCloseRangeWeaponFlight(u8 *a)
{
    u8 *b = a + 0x60;
    switch ((a[0x46] >> 1) & 3) {
    case 0:
    case 1:
        *(u16 *)(b + 0xA) = 0;
        break;
    case 2:
        *(u16 *)(b + 0xA) = 0xE40;
        break;
    case 3:
        *(u16 *)(b + 0xA) = 0xC10;
        break;
    }
    a[0x46] &= 7;
    *(u16 *)(a + 0x58) = *(u16 *)(b + 0xA);
    inl_8010D924(a);
    inl_8010DAC4(a);
    f_SpawnLinkedActorTrailEffect(a, a[3]);
}

/* Runs contact and speed-reduction subphases for the copied close-range weapon family before return flight. */
void f_UpdateLastEvilPigCopiedCloseRangeImpactRetraction(u8 *a)
{
    u8 *m = a + 0x60;

    switch (a[7]) {
    case 0:
        a[7] = 1;
        *(s16 *)(m + 6) = 3;
    case 1:
        if (a[0x2B] != 0) {
            a[6] = 8;
            *(s16 *)(a + 0x44) = 0;
            return;
        }
        *(s16 *)(a + 0x40) = 1;
        a[7]++;
        return;
    case 2:
        if (a[0x2B] != 0) {
            *(s16 *)(a + 0x44) = 0;
            a[7]++;
            return;
        }
        if (--*(s16 *)(a + 0x40) == 0) {
            a[7]++;
        }
        return;
    case 3:
        if (a[3] == 0) {
            *(s16 *)(a + 0x44) -= *(s16 *)(m + 0x16);
            if (*(s16 *)(a + 0x44) < 0 || a[0x2B] != 0) {
                *(s16 *)(a + 0x44) = 0;
                a[0] = 2;
                a[6]++;
            }
        } else {
            *(s16 *)(a + 0x44) -= *(s16 *)(m + 0x16);
            if (*(s16 *)(a + 0x44) < 0x46 || a[0x2B] != 0) {
                *(s16 *)(a + 0x44) = 0;
                a[0] = 2;
                a[6]++;
            }
        }
        break;
    }
}

/* func_8010DA1C, inlined */
static inline s32 inl_8010DA1C(u8 *a)
{
    s32 r;
    if (f_ResolveActorAreaPlanePosition(a) < 0) {
        f_ApplyAreaPlaneDirectionToActor(a);
        r = 1;
    } else {
        f_ApplyAreaPlaneDirectionToActor(a);
        if (a[0x2B] != 0) {
            r = 0;
        } else {
            r = f_ClassifyActorDirectionalTerrainAlongFacing(a, 0, 0) > 0;
        }
    }
    if (r != 0) {
        a[0] = 2;
        a[0x2B] = 2;
        f_PlaySoundEffect(0xE, 0, 0);
        f_SpawnImpactTransientEffect(2, a + 0x2C, 0, a + 0x68);
        return 1;
    }
    return 0;
}
static inline s32 close_pitch(u8 *a, u8 *own)
{
    u8 *m = a + 0x60;
    u8 *p = *(u8 **)(own + 0xE4);
    s32 dx, dy, dz;
    s32 s2, c2;
    dx = H(p, 0x2C) - H(a, 0x2E);
    dy = H(p, 0x30) - H(a, 0x32);
    dz = H(p, 0x34) - H(a, 0x36);
    s2 = rcos(-H(m, 8));
    c2 = rsin(-H(m, 8));
    return ratan2(dy, (s2 * dx + c2 * dz) >> 12);
}
/* Adapted copy of Tomba's Grapple-family flight machine. It launches from the Last Pig, handles terrain,
 * retracts, homes back to the Pig, and signals actor completion. */
void f_UpdateLastEvilPigCopiedCloseRangeWeaponFlight(u8 *a)
{
    u8 *b = a + 0x60;
    u8 *own = D_1F80024C_u8Ptr;
    s32 g;
    s32 s;

    switch (a[6]) {
    case 0:
        f_InitializeLastEvilPigCopiedCloseRangeWeaponFlight(a);
        a[6]++;
        break;
    case 1:
        inl_8010DAC4(a);
        f_PlaySoundEffect(0xB, -3, 0x14);
        a[0] = 1;
        a[6]++;
        f_HandleGrappleWeaponTerrainImpact(a);
        break;
    case 2:
        inl_8010DAC4(a);
        a[7] = 0;
        a[6]++;
        inl_8010DA1C(a);
        break;
    case 3:
        f_UpdateLastEvilPigCopiedCloseRangeImpactRetraction(a);
        break;
    case 4:
        a[6]++;
        U(b, 0xA) -= 0x500;
    case 5:
        H(b, 6) = 2;
        U(b, 0xA) -= 0x40;
        H(a, 0x44) += 0x28;
        if (H(a, 0x44) > 0x3C) {
            H(a, 0x40) = 0;
            a[6]++;
        }
        break;
    case 6:
        H(b, 0x12) = 1;
        H(b, 0x14) = f_CalculateYawFromPositionToPoint(a + 0x2C, H(*(u8 **)(own + 0xE4), 0x2C), H(*(u8 **)(own + 0xE4), 0x34));
        H(b, 0xA) = close_pitch(a, own);
        H(a, 0x44) += 0x32;
        if (H(a, 0x44) > 0x1A4) {
            H(a, 0x44) = 0x1A4;
        }
        if (f_TestLastEvilPigCopiedWeaponNearOwner(a) == 0) {
            break;
        }
    case 7:
    case 8:
        a[0] = 2;
        a[4]++;
        return;
    }
    if (U(own, 4) != 0x501) {
        a[0] = 2;
        a[4] = 3;
        return;
    }
    if (a[6] < 3) {
        return;
    }
    if (a[0x46] & 1) {
        g = 0x800 - U(b, 0xA);
    } else {
        g = U(b, 0xA);
    }
    if (H(b, 0x12) == 0) {
        s32 ang = (s16)g;
        W(a, 0x30) += (rsin(ang) * H(a, 0x44)) << 4;
        s = (rcos(ang) * H(a, 0x44)) >> 4;
        W(a, 0x2C) += H(a, 0x48) * s;
        W(a, 0x34) += H(a, 0x4C) * s;
        inl_8010DA1C(a);
    } else {
        s32 ang = (s16)g;
        W(a, 0x30) += (rsin(ang) * H(a, 0x44)) << 4;
        s = (rcos(ang) * H(a, 0x44)) >> 4;
        if (s < 0) {
            s = -s;
        }
        W(a, 0x2C) += (rcos(H(b, 0x14)) * s) >> 4;
        W(a, 0x34) -= (rsin(H(b, 0x14)) * s) >> 4;
    }
}

/* Initializes a copied boomerang from the Last Pig model transform, weapon-indexed speed, plane orientation,
 * trail, and contact timers. */
void f_InitializeLastEvilPigCopiedBoomerangFlight(u8 *a)
{
    u8 *b = a + 0x60;
    u8 *t;

    switch ((a[0x46] >> 1) & 3) {
    case 0:
    case 1:
        *(u16 *)(b + 0xA) = 0;
        break;
    case 2:
        *(u16 *)(b + 0xA) = 0xE40;
        break;
    case 3:
        *(u16 *)(b + 0xA) = 0xC20;
        break;
    }
    a[0x46] &= 7;
    inl_8010D924(a);
    f_SpawnLinkedActorTrailEffect(a, a[3]);
    *(u16 *)(a + 0x56) = *(u16 *)(b + 8);
    *(u16 *)(a + 0x42) = 2;
    t = D_1F80024C_u8Ptr;
    g_ScratchVectorA.x = 0;
    g_ScratchVectorA.y = -0xC8;
    g_ScratchVectorA.z = 0;
    ApplyMatrixSV(*(u8 **)(t + 0xE4) + 0x18, &g_ScratchVectorA, &g_ScratchVectorB);
    *(u16 *)(a + 0x2E) = *(u16 *)(*(u8 **)(t + 0xE4) + 0x2C) + g_ScratchVectorB.x;
    *(u16 *)(a + 0x32) = *(u16 *)(*(u8 **)(t + 0xE4) + 0x30) + g_ScratchVectorB.y;
    *(u16 *)(a + 0x36) = *(u16 *)(*(u8 **)(t + 0xE4) + 0x34) + g_ScratchVectorB.z;
}

/* Runs the copied boomerang's contact, deceleration, pitch adjustment, and transition into return flight. */
void f_UpdateLastEvilPigCopiedBoomerangImpactRetraction(u8 *a)
{
    u8 *m = a + 0x60;

    switch (a[7]) {
    case 0:
        a[7] = 1;
    case 1:
        if (a[0x2B] >= 2) {
            *(u16 *)(a + 0x44) = 0;
            a[7] = 3;
            return;
        }
        a[7]++;
        break;
    case 2:
        if (a[0x2B] == 1) {
            *(u16 *)(a + 0x42) = 2;
            a[0x2B] = 0;
        } else if (a[0x2B] >= 2) {
            *(u16 *)(a + 0x44) = 0;
        }
        a[7]++;
        break;
    case 3:
        *(u16 *)(a + 0x44) -= *(u16 *)(m + 0x16);
        *(u16 *)(m + 0xA) -= 0x80;
        if (a[0x2B] == 1) {
            if (--*(s16 *)(a + 0x42) == 0) {
                a[0x2B] = 0;
                *(u16 *)(a + 0x42) = 2;
            }
        }
        if (*(s16 *)(a + 0x44) < 0 || a[0x2B] >= 2) {
            a[0x2B] = 2;
            *(u16 *)(a + 0x44) = 0;
            a[7] = 0;
            a[6]++;
            switch ((a[0x46] >> 1) & 3) {
            case 0:
            case 1:
                *(u16 *)(m + 0xA) = 0xC00;
                break;
            case 2:
                *(u16 *)(m + 0xA) = 0x980;
                break;
            case 3:
                *(u16 *)(m + 0xA) = 0x700;
                break;
            }
        }
        break;
    }
}

/* Resolves copied-boomerang terrain impact and emits the appropriate variant effects, sounds, and
 * terminal-contact state. */
s32 f_HandleLastEvilPigCopiedBoomerangTerrainImpact(u8 *a)
{
    u8 s;

    if (f_ResolveTombaWeaponTerrainContact(a, 0, 0) == 0) {
        return 0;
    }
    if (*(s16 *)(a + 0x44) > 0) {
        *(s16 *)(a + 0x44) = 0;
    }
    a[0] = 2;
    a[0x2B] = 2;
    switch (a[3]) {
    case 4:
    case 5:
        f_PlaySoundEffect(0x2C, 0, 0);
        f_PlaySoundEffect(0x2D, 0, 0);
        f_SpawnEffectTemplateInstances(*(s32 *)(*(u8 **)(a + 0xC0) + 0x40), a + 0x2C, 0x400, 0x15);
        f_PlaySoundEffect(0xC, 0, 0);
        break;
    }
    f_PlaySoundEffect(0x2F, 0, 0);
    f_SpawnImpactTransientEffect(2, a + 0x2C, 0, a + 0x68);
    if (a[3] != 3) {
        s = a[0];
        if (s == 2) {
            a[0x2B] = s;
            a[4] = s;
        }
    }
    return 1;
}

static inline void boom_place(u8 *a)
{
    u8 *t;
    g_ScratchVectorA.x = 0;
    g_ScratchVectorA.y = -0xC8;
    g_ScratchVectorA.z = 0;
    t = D_1F80024C_u8Ptr;
    ApplyMatrixSV(*(u8 **)(t + 0xE4) + 0x18, &g_ScratchVectorA, &g_ScratchVectorB);
    *(u16 *)(a + 0x2E) = *(u16 *)(*(u8 **)(t + 0xE4) + 0x2C) + g_ScratchVectorB.x;
    *(u16 *)(a + 0x32) = *(u16 *)(*(u8 **)(t + 0xE4) + 0x30) + g_ScratchVectorB.y;
    *(u16 *)(a + 0x36) = *(u16 *)(*(u8 **)(t + 0xE4) + 0x34) + g_ScratchVectorB.z;
}
static inline s32 boom_pitch(u8 *a, u8 *own)
{
    u8 *m = a + 0x60;
    u8 *p = *(u8 **)(own + 0xE4);
    s32 dx, dy, dz;
    s32 s2, c2;
    dx = H(p, 0x2C) - H(a, 0x2E);
    dy = H(p, 0x30) - H(a, 0x32);
    dz = H(p, 0x34) - H(a, 0x36);
    s2 = rcos(-H(m, 8));
    c2 = rsin(-H(m, 8));
    return ratan2(dy, (s2 * dx + c2 * dz) >> 12);
}
/* Adapted copy of Tomba's boomerang flight machine. It launches, turns back, accelerates toward the Last Pig,
 * handles terrain, and signals completion on return. */
void f_UpdateLastEvilPigCopiedBoomerangFlight(u8 *a)
{
    u8 *b = a + 0x60;
    u8 *own = D_1F80024C_u8Ptr;
    s32 ang;
    s32 g;
    s32 c;
    s32 s;

    switch (a[6]) {
    case 0:
        f_InitializeLastEvilPigCopiedBoomerangFlight(a);
        a[6]++;
        break;
    case 1:
        boom_place(a);
        f_PlaySoundEffect(0xB, 3, 0x14);
        a[0] = 1;
        H(a, 0x54) = 0;
        a[6]++;
        f_HandleLastEvilPigCopiedBoomerangTerrainImpact(a);
        break;
    case 2:
        a[7] = 0;
        a[6]++;
        H(b, 6) = 0;
        f_HandleLastEvilPigCopiedBoomerangTerrainImpact(a);
        break;
    case 3:
        f_UpdateLastEvilPigCopiedBoomerangImpactRetraction(a);
        if (a[3] != 3 && a[0] == 2) {
            a[4] = a[0x2B] = a[0];
        }
        break;
    case 4:
        a[6]++;
        H(b, 0x10) = 0x40;
    case 5:
        if (a[0x2B] == 1) {
            if (--H(a, 0x42) == 0) {
                a[0x2B] = 0;
                H(a, 0x42) = 2;
            }
        }
        H(a, 0x44) += 0x12;
        if (H(a, 0x44) > 0x50) {
            a[0x2B] = 2;
            H(a, 0x40) = 0;
            a[6]++;
        }
        if (a[3] != 3 && a[0] == 2) {
            a[4] = a[0x2B] = a[0];
        }
        H(b, 0xA) = f_StepWrappedAngleToward((s16)boom_pitch(a, own), H(b, 0xA), H(b, 0x10));
        U(b, 0x10) += U(a, 0x44);
        break;
    case 6:
        H(b, 0xA) = boom_pitch(a, own);
        H(b, 0x12) = 1;
        H(b, 0x14) = f_CalculateYawFromPositionToPoint(a + 0x2C, H(*(u8 **)(own + 0xE4), 0x2C), H(*(u8 **)(own + 0xE4), 0x34));
        H(a, 0x44) += 0x32;
        if (H(a, 0x44) > 0x1A4) {
            H(a, 0x44) = 0x1A4;
        }
        if (f_TestLastEvilPigCopiedWeaponNearOwner(a) == 0) {
            break;
        }
    case 7:
        a[0] = 2;
        a[4]++;
        return;
    }
    if (a[6] < 3) {
        return;
    }
    H(a, 0x58) += 0x280;
    if (a[0x46] & 1) {
        g = 0x800 - U(b, 0xA);
    } else {
        g = U(b, 0xA);
    }
    ang = (s16)g;
    c = rsin(ang) * 80 / 100;
    if (H(b, 0x12) == 0) {
        W(a, 0x30) += (c * H(a, 0x44)) << 4;
        s = (rcos(ang) * H(a, 0x44)) >> 4;
        W(a, 0x2C) += H(a, 0x48) * s;
        W(a, 0x34) += H(a, 0x4C) * s;
        f_HandleLastEvilPigCopiedBoomerangTerrainImpact(a);
    } else {
        W(a, 0x30) += (c * H(a, 0x44)) << 4;
        s = (rcos(ang) * H(a, 0x44)) >> 4;
        if (s < 0) {
            s = -s;
        }
        W(a, 0x2C) += (rcos(H(b, 0x14)) * s) >> 4;
        W(a, 0x34) -= (rsin(H(b, 0x14)) * s) >> 4;
    }
}

extern void *g_FileTableEntry10;
extern u8 D_80129EC0[];
extern u8 g_LastEvilPigCopiedWeaponProjectileModels[];
/* Initializes model, collision bounds, scale, movement state, and area-plane orientation for a Last Pig
 * copied weapon actor. */
void f_InitializeLastEvilPigCopiedWeaponActor(u8 *a)
{
    s16 *p = (s16 *)(a + 0x60);
    s16 v;

    switch (a[3]) {
    case 0:
        a[0xB] = 0x10;
        a[0xD] = 0;
        *(s16 *)(a + 0x5C) = 0;
        *(void **)(a + 0x3C) = g_FileTableEntry10;
        f_StartActorTimedFrameSequence(a, D_80129EC0, 0);
        *(s16 *)(a + 0x80) = 0x46;
        *(s16 *)(a + 0x82) = 0x8C;
        *(s16 *)(a + 0x84) = 0x46;
        *(s16 *)(a + 0x86) = 0x8C;
        break;
    case 1:
        f_InitializeSinglePartActorModel(a, 1, g_LastEvilPigCopiedWeaponProjectileModels[a[3]]);
        a[0xB] = 0;
        *(s16 *)(a + 0x80) = 0x46;
        *(s16 *)(a + 0x82) = 0x8C;
        *(s16 *)(a + 0x84) = 0x46;
        *(s16 *)(a + 0x86) = 0x8C;
        break;
    case 2:
        f_InitializeSinglePartActorModel(a, 1, g_LastEvilPigCopiedWeaponProjectileModels[a[3]]);
        a[0xB] = 0;
        *(s16 *)(a + 0x80) = 0x46;
        *(s16 *)(a + 0x82) = 0x8C;
        *(s16 *)(a + 0x84) = 0x46;
        *(s16 *)(a + 0x86) = 0x8C;
        break;
    case 3:
        f_InitializeSinglePartActorModel(a, 1, g_LastEvilPigCopiedWeaponProjectileModels[a[3]]);
        a[0xB] = 0;
        *(s16 *)(a + 0x80) = 0x46;
        *(s16 *)(a + 0x82) = 0x8C;
        *(s16 *)(a + 0x84) = 0x46;
        *(s16 *)(a + 0x86) = 0x8C;
        break;
    case 4:
        f_InitializeSinglePartActorModel(a, 1, g_LastEvilPigCopiedWeaponProjectileModels[a[3]]);
        a[0xB] = 0;
        *(s16 *)(a + 0x80) = 0x46;
        *(s16 *)(a + 0x82) = 0x8C;
        *(s16 *)(a + 0x84) = 0x46;
        *(s16 *)(a + 0x86) = 0x8C;
        break;
    case 5:
        f_InitializeSinglePartActorModel(a, 1, g_LastEvilPigCopiedWeaponProjectileModels[a[3]]);
        a[0xB] = 0;
        *(s16 *)(a + 0x80) = 0x46;
        *(s16 *)(a + 0x82) = 0x8C;
        *(s16 *)(a + 0x84) = 0x46;
        *(s16 *)(a + 0x86) = 0x8C;
        break;
    }
    p[9] = 0;
    a[0x29] = 0;
    *(s16 *)(a + 0x54) = 0;
    *(s16 *)(a + 0x58) = 0;
    if (a[3] == 5) {
        *(s16 *)(a + 0xB8) = 0x1C00;
        *(s16 *)(a + 0xBA) = 0x1C00;
        *(s16 *)(a + 0xBC) = 0x1C00;
    } else {
        *(s16 *)(a + 0xB8) = 0x1800;
        *(s16 *)(a + 0xBA) = 0x1800;
        *(s16 *)(a + 0xBC) = 0x1800;
    }
    a[0x2B] = 0;
    *(s16 *)(a + 0x44) = 0;
    a[0x5E] = 0;
    f_ResolveActorAreaPlanePosition(a);
    f_ApplyAreaPlaneDirectionToActor(a);
}

extern s16 D_1F800266;
/* func_8010DC78, inlined */
static inline void inl_8010DC78(u8 *a)
{
    s16 v[6];
    if (a[0] < 2 && (f_ClassifyActorDirectionalTerrainAlongFacing(a, 0, 0x5A) > 0 || f_ClassifyActorDirectionalTerrainAlongFacing(a, 0, 0) > 0)) {
        a[0] = 2;
        v[1] = *(s16 *)(a + 0x2E);
        v[3] = *(s16 *)(a + 0x32) + 0x5A;
        v[5] = *(s16 *)(a + 0x36);
        f_SpawnTransientEffectAtFixedPosition(a[3] + 0xD, v, -0x50);
        f_SpawnImpactTransientEffect(2, v, 0, a + 0x68);
        f_PlaySoundEffect(0x32, -3, 0x14);
    }
}
/* Runs copied Hammer, Fire Hammer, or Torch Hammer as a short owner-attached strike, testing terrain after
 * windup and emitting weapon-indexed impact effects. */
void f_UpdateLastEvilPigCopiedHammerAttackActor(u8 *a)
{
    u8 *b = a + 0x60;
    u8 *t = D_1F80024C_u8Ptr;

    switch (a[4]) {
    case 0:
        a[0xB] = 0xFF;
        *(s16 *)(a + 0x80) = 0x96;
        *(s16 *)(a + 0x82) = 0x12C;
        *(s16 *)(a + 0x84) = 0xD2;
        *(s16 *)(a + 0x86) = 0x168;
        a[0] = 1;
        a[0x2B] = 0;
        *(s16 *)(a + 0x40) = 0xA;
        a[4]++;
        f_PlaySoundEffect(0xA, -3, 0x14);
        *(s16 *)(a + 0x56) = *(s16 *)(t + 0x56);
        *(s16 *)(b + 8) = *(s16 *)(t + 0x56);
        *(s16 *)(b + 0xA) = 0x400;
        f_SpawnLinkedActorTrailEffect(a, a[3]);
    case 1:
        if (a[3] == 6) {
            g_ScratchVectorA.y = -0xC8;
        } else if (a[3] == 7) {
            g_ScratchVectorA.y = -0xC8;
        } else {
            g_ScratchVectorA.y = -0xFA;
        }
        g_ScratchVectorA.x = 0;
        g_ScratchVectorA.z = 0;
        ApplyMatrixSV(*(u8 **)(t + 0xE4) + 0x18, &g_ScratchVectorA, &g_ScratchVectorB);
        *(u16 *)(a + 0x2E) = *(u16 *)(*(u8 **)(t + 0xE4) + 0x2C) + g_ScratchVectorB.x;
        *(u16 *)(a + 0x32) = *(u16 *)(*(u8 **)(t + 0xE4) + 0x30) + g_ScratchVectorB.y;
        *(u16 *)(a + 0x36) = *(u16 *)(*(u8 **)(t + 0xE4) + 0x34) + g_ScratchVectorB.z;
        if (*(s16 *)(a + 0x40) < 5) {
            inl_8010DC78(a);
        }
        if (--*(s16 *)(a + 0x40) == 0) {
            a[0] = 2;
            a[4] = 2;
        }
        f_TestAndQueueActorForRender(a);
        break;
    case 2:
    case 3:
        D_1F800266 = 1;
        f_DestroyActor(a);
        break;
    }
}

extern u8 g_LastEvilPigCopiedWeaponRetractionRateById[];
/* Lifecycle dispatcher for the Last Pig's copied Blackjack, Grapple, and Doka Pin actors. */
void f_UpdateLastEvilPigCopiedCloseRangeWeaponActor(u8 *a)
{
    u8 *m = a + 0x60;

    switch (a[4]) {
    case 0:
        f_InitializeLastEvilPigCopiedWeaponActor(a);
        *(s16 *)(m + 8) = *(s16 *)(a + 0x56);
        a[4]++;
        *(s16 *)(m + 6) = 0;
        *(s16 *)(m + 0xA) = 0;
        *(s16 *)(m + 0xC) = 0;
        a[0] = 2;
        *(s16 *)(m + 0x16) = g_LastEvilPigCopiedWeaponRetractionRateById[a[3]];
    case 1:
        f_TestAndQueueActorForRender(a);
        f_UpdateLastEvilPigCopiedCloseRangeWeaponFlight(a);
        if (a[3] != 0) {
            f_UpdateActorScaledModelTransforms(a);
        }
        break;
    case 2:
    case 3:
        D_1F800266 = 1;
        f_DestroyActor(a);
        break;
    }
}

/* Lifecycle dispatcher for the Last Pig's copied Boomerang, Ice Boomerang, and Glacier Boomerang actors. */
void f_UpdateLastEvilPigCopiedBoomerangActor(u8 *a)
{
    u8 *m = a + 0x60;

    switch (a[4]) {
    case 0:
        f_InitializeLastEvilPigCopiedWeaponActor(a);
        a[4]++;
        *(s16 *)(m + 8) = *(s16 *)(a + 0x56);
        *(s16 *)(a + 0x56) = 0;
        *(s16 *)(m + 0xA) = 0;
        *(s16 *)(m + 6) = 1;
        a[0] = 2;
        *(s16 *)(a + 0x54) = 0x400;
        a[0x2B] = 0;
        *(s16 *)(m + 0x16) = g_LastEvilPigCopiedWeaponRetractionRateById[a[3]];
    case 1:
        f_TestAndQueueActorForRender(a);
        f_UpdateLastEvilPigCopiedBoomerangFlight(a);
        f_UpdateActorScaledModelTransforms(a);
        break;
    case 2:
    case 3:
        D_1F800266 = 1;
        f_DestroyActor(a);
        break;
    }
}

extern u8 g_LastEvilPigCopiedWeaponRetractionRateById[];
extern u8 g_StoredEquippedWeapon;
extern u8 D_800BF9EB;
extern s16 D_1F800268;
void func_8010D924(u8 *a)
{
    u16 v = g_LastEvilPigCopiedWeaponInitialSpeedById[a[3]];
    *(u16 *)(a + 0x40) = 2;
    *(u16 *)(a + 0x44) = v;
}

void func_8010D94C(u8 *a)
{
    *(u16 *)(a + 0x76) = g_LastEvilPigCopiedWeaponRetractionRateById[a[3]];
}

s32 func_8010D968(void *a)
{
    return f_ClassifyActorDirectionalTerrainAlongFacing(a, 0, 0) > 0;
}

s32 func_8010D98C(u8 *a, s32 b, s32 c)
{
    if (f_ResolveActorAreaPlanePosition(a) < 0) {
        f_ApplyAreaPlaneDirectionToActor(a);
        return 1;
    }
    f_ApplyAreaPlaneDirectionToActor(a);
    if (c != 0) {
        return 0;
    }
    if (b == 0 && a[0x2B] != 0) {
        return 0;
    }
    return f_ClassifyActorDirectionalTerrainAlongFacing(a, 0, 0) > 0;
}

s32 func_8010DA1C(u8 *a)
{
    s32 r;
    if (f_ResolveActorAreaPlanePosition(a) < 0) {
        f_ApplyAreaPlaneDirectionToActor(a);
        r = 1;
    } else {
        f_ApplyAreaPlaneDirectionToActor(a);
        if (a[0x2B] != 0) {
            r = 0;
        } else {
            r = f_ClassifyActorDirectionalTerrainAlongFacing(a, 0, 0) > 0;
        }
    }
    if (r != 0) {
        a[0] = 2;
        a[0x2B] = 2;
        f_PlaySoundEffect(0xE, 0, 0);
        f_SpawnImpactTransientEffect(2, a + 0x2C, 0, a + 0x68);
        return 1;
    }
    return 0;
}

extern s16 g_TombaX;
extern s16 g_TombaY;
extern s16 g_TombaZ;
void func_8010DAC4(u8 *a)
{
    u8 *t = D_1F80024C_u8Ptr;
    if (a[3] == 0) {
        g_ScratchVectorA.y = -0xB4;
    } else {
        g_ScratchVectorA.y = -0x3C;
    }
    g_ScratchVectorA.x = 0;
    g_ScratchVectorA.z = 0;
    ApplyMatrixSV(*(u8 **)(t + 0xE4) + 0x18, &g_ScratchVectorA, &g_ScratchVectorB);
    *(u16 *)(a + 0x2E) = *(u16 *)(*(u8 **)(t + 0xE4) + 0x2C) + g_ScratchVectorB.x;
    *(u16 *)(a + 0x32) = *(u16 *)(*(u8 **)(t + 0xE4) + 0x30) + g_ScratchVectorB.y;
    *(u16 *)(a + 0x36) = *(u16 *)(*(u8 **)(t + 0xE4) + 0x34) + g_ScratchVectorB.z;
}

void func_8010DB90(u8 *a)
{
    u8 *t;
    g_ScratchVectorA.x = 0;
    g_ScratchVectorA.y = -0xC8;
    g_ScratchVectorA.z = 0;
    t = D_1F80024C_u8Ptr;
    ApplyMatrixSV(*(u8 **)(t + 0xE4) + 0x18, &g_ScratchVectorA, &g_ScratchVectorB);
    *(u16 *)(a + 0x2E) = *(u16 *)(*(u8 **)(t + 0xE4) + 0x2C) + g_ScratchVectorB.x;
    *(u16 *)(a + 0x32) = *(u16 *)(*(u8 **)(t + 0xE4) + 0x30) + g_ScratchVectorB.y;
    *(u16 *)(a + 0x36) = *(u16 *)(*(u8 **)(t + 0xE4) + 0x34) + g_ScratchVectorB.z;
}

void func_8010DC48(void *arg0) {
    u8 temp_v1;

    if (M2C_FIELD(arg0, u8 *, 3) != 3) {
        temp_v1 = M2C_FIELD(arg0, u8 *, 0);
        if (temp_v1 == 2) {
            M2C_FIELD(arg0, u8 *, 0x2B) = temp_v1;
            M2C_FIELD(arg0, u8 *, 4) = temp_v1;
        }
    }
}

void func_8010DC78(u8 *a)
{
    s16 v[6];
    if (a[0] < 2 && (f_ClassifyActorDirectionalTerrainAlongFacing(a, 0, 0x5A) > 0 || f_ClassifyActorDirectionalTerrainAlongFacing(a, 0, 0) > 0)) {
        a[0] = 2;
        v[1] = *(s16 *)(a + 0x2E);
        v[3] = *(s16 *)(a + 0x32) + 0x5A;
        v[5] = *(s16 *)(a + 0x36);
        f_SpawnTransientEffectAtFixedPosition(a[3] + 0xD, v, -0x50);
        f_SpawnImpactTransientEffect(2, v, 0, a + 0x68);
        f_PlaySoundEffect(0x32, -3, 0x14);
    }
}

extern void *g_LastEvilPigCopiedWeaponProjectileCallbacks[];
/* Allocates a copied weapon actor, copies Last Pig position and plane state, stores weapon identity, and
 * selects one of the three family lifecycle callbacks. */
void f_SpawnLastEvilPigCopiedWeaponActor(u8 *a, s32 b, s32 c)
{
    u8 *p = f_AllocateActorRecordByType(3, 2, 0);
    u8 t;
    if (p != 0) {
        *(s16 *)(p + 0x2E) = *(s16 *)(a + 0x2E);
        *(s16 *)(p + 0x32) = *(s16 *)(a + 0x32);
        *(s16 *)(p + 0x36) = *(s16 *)(a + 0x36);
        p[0x46] = b;
        *(s16 *)(p + 0x54) = 0;
        *(s16 *)(p + 0x58) = 0;
        *(s16 *)(p + 0x56) = *(s16 *)(a + 0x56);
        *(void **)(p + 0x1C) = g_LastEvilPigCopiedWeaponProjectileCallbacks[c];
        t = a[0x2A];
        p[2] = 0xD3;
        p[3] = c;
        p[0x2A] = t;
    }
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
typedef struct { u16 x, p0, y, p1, z, p2; } LVec;
typedef struct { u16 a, b; } Range;
/* Walks one sentinel-terminated A0F placement table, allocates its actors, and copies position, mode, and
 * lifecycle callback fields. The active table contains only the resident area-script actor. */
void f_SpawnEvilPigBattleSceneActorsFromPlacementTable(Owner *a, s32 sel)
{
    Spawn *e;
    u8 *p;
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
                *(s32 *)(p + 0x2C) = e->x << 16;
                *(s32 *)(p + 0x30) = e->y << 16;
                *(s32 *)(p + 0x34) = e->z << 16;
                p[3] = e->slot;
                *(s16 *)(p + 0x54) = 0;
                *(s16 *)(p + 0x56) = 0;
                *(s16 *)(p + 0x58) = 0;
                *(void **)(p + 0x1C) = e->cb;
                if (sel != 0) {
                    a->list[a->count] = p;
                    a->count++;
                }
            }
        }
        e++;
    }
}

typedef struct {
    u8 *ptr;
    u8 *clut;
    s16 x;
    s16 y;
} ClutCycle;
extern ClutCycle D_8011AE60[];
extern s8 D_801297A8[];
extern u8 g_TimeStopped;
/* Resets or advances the A0F frame streams and uploads the selected texture strips to VRAM for the Last Evil
 * Pig battle scene. */
void f_UpdateEvilPigBattleTextureAnimation(s32 arg0) {
    ClutRect r;
    s32 i;
    ClutCycle *e;
    u8 *data;

    if (arg0 == 0) {
        s8 *p;
        i = 11;
        p = &D_801297A8[i];
        do {
            *p-- = 0;
        } while (--i >= 0);
        return;
    }
    e = D_8011AE60;
    for (i = 0; i < 12; i++, e++) {
        if (--D_801297A8[i] <= 0) {
            if (e->ptr[0] == 0xFF) {
                e->ptr -= e->ptr[1];
            }
            data = e->clut + e->ptr[0] * 32;
            D_801297A8[i] = e->ptr[1];
            r.x = e->x;
            r.y = e->y;
            r.w = 16;
            r.h = 1;
            LoadImage(&r, data);
            e->ptr += 2;
        }
    }
}

/* Initializes the A0F battle scene and audio, spawns the resident script actor, handles scene handoff, prunes
 * retired children, and retires during teardown. */
void f_UpdateEvilPigBattleSceneController(void *arg0) {
    u8 temp_v1;

    temp_v1 = M2C_FIELD(arg0, u8 *, 4);
    switch (temp_v1) {                              /* irregular */
    case 0:
        M2C_FIELD(arg0, u8 *, 4) = 1U;
        f_SpawnEvilPigBattleSceneActorsFromPlacementTable(arg0, 0U);
        f_UpdateEvilPigBattleTextureAnimation(0);
        f_ConfigureSoundEffectVoicePartitions(0);
        f_SetCommonAudioMixTarget(0x1FFF);
        func_80113330();
        return;
    case 1:
        if (f_UpdateInteriorSceneHandoff(arg0) != 0) {
            f_SpawnEvilPigBattleSceneActorsFromPlacementTable(arg0, M2C_FIELD(arg0, u8 *, 3));
        }
        f_PruneRetiredInteriorSceneChildren(arg0);
        f_UpdateEvilPigBattleTextureAnimation(1);
        return;
    case 3:
        f_RetireSceneController(arg0);
        /* fallthrough */
    case 2:
        return;
    }
}

void func_8010E15C(u8 *a, u8 *b, s32 ang)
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
            if (W(a, 0x60) < 0x190) {
                return;
            }
            h = 0x190;
        } else {
            dist = 0x3E8;
            h = 0x320;
        }
        t = ang + 0x800;
        t = U(b, 0x56) + t;
    } else {
        h = 0x190;
        t = U(b, 0x56) + 0x800;
        dist = -g_CameraDistance;
    }
    c = &g_Camera_Cam;
    d = c->at[1].hi + h - c->pos[1].hi;
    if ((u16)(d + 10) >= 0x15) {
        W(c, 4) -= (d << 16) >> 3;
    } else {
        c->at[1].hi = c->pos[1].hi - h;
        a[0x66] |= 2;
    }
    x = U(b, 0x2E) + ((rcos(t) * dist) >> 12);
    z = U(b, 0x36) - ((rsin(t) * dist) >> 12) - g_Camera_Cam.at[2].hi;
    x = x - g_Camera_Cam.at[0].hi;
    t = ratan2(-z, x);
    dist = SquareRoot0(x * x + z * z);
    W(&g_Camera_Cam, 0) += rcos(t) * dist;
    W(&g_Camera_Cam, 8) -= rsin(t) * dist;
    if (dist < 0x191) {
        a[0x66] |= 1;
    }
}

extern void *g_EvilPigIntroPickupModelsByArea[];
extern u8 *D_1F800248;
/* Initializes the current area's indexed Pig Bag model, follows Tomba during the offering sequence, then
 * launches and retires when the bag is consumed. */
void f_UpdateEvilPigBagDisplayActor(u8 *a)
{
    u8 *pl = g_Tomba;
    s32 s;
    s = a[4];
    switch (s) {
    case 0:
        if (f_InitializeSinglePartActorModel(a, 0xC, g_EvilPigIntroPickupModelsByArea[g_GameState.area - 10]) == 0) {
            H(a, 0x54) = 0;
            a[4]++;
            H(a, 0x56) = f_CalculateYawFromPositionToPoint(a + 0x2C, (s16)g_Camera_Cam.at[0].hi, (s16)g_Camera_Cam.at[2].hi) - 0x400;
            H(a, 0x58) = 0;
            H(a, 0x4A) = 0;
            **(s16 **)(a + 0xC0) = 0x28;
        }
        break;
    case 1:
        H(a, 0x56) = f_CalculateYawFromPositionToPoint(a + 0x2C, (s16)g_Camera_Cam.at[0].hi, (s16)g_Camera_Cam.at[2].hi) - 0x400;
        f_TestAndQueueActorForRender(a);
        switch (a[5]) {
        case 0:
            f_PositionActorFromModelParts(a, 0, W(pl, 0xDC), W(pl, 0xD0), 0);
            break;
        case 1:
            H(a, 0x4A) -= 0x200;
            if (H(a, 0x4A) < -0x3000) {
                H(a, 0x4A) = -0x3000;
            }
            W(a, 0x30) += H(a, 0x4A) << 8;
            if (a[1] == 0) {
                a[4] = 3;
                f_SetCameraMode(7);
                D_1F800248[5] = 2;
            } else {
                f_UpdateActorUnscaledModelTransforms(a);
            }
            break;
        }
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

/* Tests Tomba's active collision volume against the Evil Pig's horizontal radius and vertical bounds. */
s32 f_TestTombaOverlapsEvilPig(u8 *a)
{
    u8 *p = g_Tomba;
    s16 dx, dz;
    if (p[0x144] == 1) {
        dx = H(p, 0x2E) - H(a, 0x2E);
        dz = H(p, 0x36) - H(a, 0x36);
        if ((u16)SquareRoot0(dx * dx + dz * dz) <= H(p, 0x80) + H(a, 0x80) + 0x122) {
            return (u16)(H(p, 0x32) - H(a, 0x32) + 0x258 + (H(p, 0x84) + H(a, 0x84))) <= H(p, 0x86) + H(a, 0x84) + 0x258;
        }
    }
    return 0;
}

extern u8 *g_EvilPigAttackPatternPointersByAreaAndHealth[][2];
/* Consumes the current area's health-band attack-selector stream, initializes the selected attack state, and
 * advances the cyclic selector index. */
void f_SelectNextEvilPigAttack(u8 *a)
{
    s32 low;
    s16 v;
    u16 c;
    u8 *t;
    u8 **tt;
    s32 r;
    if (g_GameState.area == 0xF) {
        low = *(s16 *)(a + 0x6E) < 3;
    } else {
        low = *(s16 *)(a + 0x6E) < 2;
    }
    t = g_EvilPigAttackPatternPointersByAreaAndHealth[g_GameState.area - 10][low];
    c = *(u16 *)(a + 0x66);
    v = t[c & 0xF];
    *(u16 *)(a + 0x66) = c + 1;
    a[6] = 0;
    switch (v) {
    case 0:
        *(u16 *)(a + 0x64) = 1;
        a[5] = 1;
        break;
    case 1:
        *(u16 *)(a + 0x64) = 2;
        a[5] = 1;
        break;
    case 2:
        *(u16 *)(a + 0x64) = 3;
        a[5] = 2;
        break;
    case 3:
        *(u16 *)(a + 0x64) = 4;
        a[5] = 2;
        break;
    case 4:
    default:
        *(u16 *)(a + 0x64) = 5;
        if (rand() & 0x40) {
            a[5] = 3;
        } else {
            a[5] = 1;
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
extern SelPt g_LastEvilPigArenaTargets[];
extern u8 g_Tomba_zone;
extern u8 D_1F80025C[];
extern u16 g_TombaY_u16;
/* Scans 119 A0F arena target records, applies area-specific planar or 3D filtering, retains four nearby
 * candidates, and selects one for the requested attack mode. */
s32 f_SelectEvilPigArenaTarget(void *arg0, s32 mode)
{
    u8 *a = arg0;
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
    *(s16 *)(a + 0x72) = -1;
    D_1F80025C[0] = 0xFF;
    D_1F80025C[1] = 0xFF;
    D_1F80025C[2] = 0xFF;
    D_1F80025C[3] = 0xFF;
    switch (g_GameState.area) {
    case 10:
    case 11:
    case 13:
    case 14:
        fl = g_GameState.area == 11;
        for (i = 0; i < 0x77; i++) {
            if (fl) {
                if (g_Tomba_zone == 1) {
                    if (g_LastEvilPigArenaTargets[i].f != 1) {
                        continue;
                    }
                } else if (g_LastEvilPigArenaTargets[i].f == 1) {
                    continue;
                }
            }
            dx = g_TombaX_u16 - g_LastEvilPigArenaTargets[i].x;
            dz = g_TombaZ_u16 - g_LastEvilPigArenaTargets[i].z;
            d = SquareRoot0(dx * dx + dz * dz);
            dy = g_TombaY_u16 - 0x190;
            if (d < 0x640 && dy < g_LastEvilPigArenaTargets[i].y) {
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
        for (k = 0; k < 4; k++, i++) {
            j = D_1F80025C[i & 3];
            if (j != -1) {
                break;
            }
        }
        if (j != -1) {
            sel = j;
        }
        *(s16 *)(a + 0x72) = sel;
        return sel;
    case 12:
    case 15:
        fl = g_GameState.area == 15;
        for (i = 0; i < 0x77; i++) {
            if (fl) {
                if (g_Tomba_zone == 1) {
                    if (g_LastEvilPigArenaTargets[i].f != 1) {
                        continue;
                    }
                } else if (g_LastEvilPigArenaTargets[i].f == 1) {
                    continue;
                }
            }
            dx = g_TombaX_u16 - g_LastEvilPigArenaTargets[i].x;
            dy = g_TombaY_u16 - g_LastEvilPigArenaTargets[i].y;
            dz = g_TombaZ_u16 - g_LastEvilPigArenaTargets[i].z;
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
        *(s16 *)(a + 0x72) = sel;
        return sel;
    }
}

typedef struct { u16 x, y, z; u8 k; u8 pad; } ArenaPt;
extern u8 g_UsingItem;
extern u8 D_800E7FC5;
extern ArenaPt g_LastEvilPigArenaTargets_ArenaPtArray[];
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

    switch (a[6]) {
    case 0:
        f_SetActorAnimationIfChanged(a, 2, 6);
        a[6]++;
    case 1:
        if (f_TestTombaOverlapsEvilPig(a) != 0) {
            a[0] = 2;
            f_SetActorAnimationIfChanged(a, 3, 2);
        }
        if (U(*(u8 **)(a + 0x38), 2) & 0x8000) {
            f_PlaySoundEffect(0x80, 0, 0);
            a[0] = 2;
            H(a, 0x40) = 0x10;
            a[0x1A] = 0x80;
            a[0x19] = 0x80;
            a[0x18] = 0x80;
            H(a, 0x4A) = 0;
            a[6]++;
            a[0xD] |= 2;
        }
        break;
    case 2:
        if ((H(a, 0x4A) -= 0x300) < -0x3000) {
            H(a, 0x4A) = -0x3000;
        }
        W(a, 0x30) += H(a, 0x4A) << 8;
        if (--H(a, 0x40) == 0) {
            a[1] = 0;
            H(a, 0x40) = 0x28;
            a[6]++;
        }
        a[0x19] = a[0x1A] = a[0x18] -= 8;
        break;
    case 3:
        a[1] = 0;
        if (g_UsingItem != 0) {
            break;
        }
        if (--H(a, 0x40) != 0) {
            break;
        }
        k = f_SelectEvilPigArenaTarget(a, H(a, 0x64));
        switch (g_GameState.area) {
        case 10:
        case 11:
        case 13:
            t = g_LastEvilPigArenaTargets_ArenaPtArray; e = &t[k];
            H(a, 0x2E) = e->x;
            H(a, 0x32) = e->y;
            H(a, 0x36) = e->z;
            a[0x2A] = e->k;
            if (D_800E7FC5 == 0 && H(a, 0x32) > g_TombaY) {
                U(a, 0x32) = *(u16 *)&g_TombaY;
            }
            func_80048894(a);
            if (H(a, 0x32) > g_GroundHeight) {
                U(a, 0x32) = *(u16 *)&g_GroundHeight;
            }
            U(a, 0x32) = (u16)(U(a, 0x32) - 0x168) - (u16)(U(a, 0x86) - U(a, 0x84));
            switch (H(a, 0x64)) {
            case 0:
            case 1:
            case 2:
            case 5:
                U(a, 0x32) -= (rand() & 0x30) * 8;
                break;
            case 3:
                U(a, 0x32) -= 0x64;
                break;
            case 4:
                U(a, 0x32) -= 0xC8;
                break;
            }
            break;
        case 14:
            t2 = g_LastEvilPigArenaTargets_ArenaPtArray; e2 = &t2[k];
            H(a, 0x2E) = e2->x;
            H(a, 0x32) = e2->y;
            H(a, 0x36) = e2->z;
            a[0x2A] = e2->k;
            func_80048894(a);
            if (H(a, 0x32) > g_GroundHeight) {
                U(a, 0x32) = *(u16 *)&g_GroundHeight;
            }
            U(a, 0x32) = (u16)(U(a, 0x32) - 0x168) - (u16)(U(a, 0x86) - U(a, 0x84));
            switch (H(a, 0x64)) {
            case 0:
                U(a, 0x32) -= (rand() & 0x30) * 9;
                break;
            case 1:
            case 2:
            case 5:
                U(a, 0x32) -= (rand() & 0x30) * 8;
                break;
            case 3:
                U(a, 0x32) -= 0x64;
                break;
            case 4:
                U(a, 0x32) -= 0xC8;
                break;
            }
            break;
        case 12:
        case 15:
            t3 = g_LastEvilPigArenaTargets_ArenaPtArray; e3 = &t3[k];
            H(a, 0x2E) = e3->x;
            H(a, 0x32) = e3->y;
            H(a, 0x36) = e3->z;
            a[0x2A] = e3->k;
            U(a, 0x32) = (u16)(U(a, 0x32) - 0x168) - (u16)(U(a, 0x86) - U(a, 0x84));            break;
        }
        H(a, 0x40) = 0x10;
        f_SetActorAnimationIfChanged(a, 4, 4);
        a[6]++;
        MEMBER_AT(s16, a, 0x4A) = 0x3000;
        H(a, 0x56) = f_StepWrappedAngleToward((s16)f_CalculateYawFromPositionToPoint(a + 0x2C, g_TombaX, g_TombaZ), H(a, 0x56), 0x80);
        func_80041AC0(a);
        f_PlaySoundEffect(0x81, 0, 0);
        if (g_GameState.area == 0xD && H(a, 0x6E) >= 2) {
            q = *(u8 **)(a + 0xE0);
            if (W(q, 0x40) == 0 && D_1F80025B == 0) {
                g = (u8 *)&g_SceneState_Pos;
                W(q, 0x40) = W(g, 0x58);
                W(*(u8 **)(a + 0xE8), 0x40) = W(g, 0x60);
            }
        }
        break;
    case 4:
        if ((H(a, 0x4A) -= 0x300) < 0) {
            H(a, 0x4A) = 0;
        }
        W(a, 0x30) += H(a, 0x4A) << 8;
        if (--H(a, 0x40) == 0) {
            a[6]++;
            a[0xD] &= 0xFD;
        }
        a[0x19] = a[0x1A] = a[0x18] += 8;
        H(a, 0x56) = f_StepWrappedAngleToward((s16)f_CalculateYawFromPositionToPoint(a + 0x2C, g_TombaX, g_TombaZ), H(a, 0x56), 0x80);
        break;
    case 5:
        a[0] = 1;
        f_SetActorAnimationIfChanged(a, 0, 6);
        switch (H(a, 0x64)) {
        case 0:
            a[5] = 0;
            break;
        case 1:
        case 2:
            if (g_GameState.area == 0xF) {
                if (H(a, 0x6E) < 3) {
                    a[5] = 6;
                } else {
                    a[5] = 5;
                }
            } else {
                if (H(a, 0x6E) < 2) {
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
        H(a, 0x56) = f_StepWrappedAngleToward((s16)f_CalculateYawFromPositionToPoint(a + 0x2C, g_TombaX, g_TombaZ), H(a, 0x56), 0x80);
        break;
    }
}

extern s16 g_TombaY_s16;
extern u8 D_1F800250;
extern s32 D_8011F084[];
extern s32 f_TestTombaOverlapsEvilPig(u8 *a);
static inline s16 rush_pitch(u8 *a, s16 x, s16 y, s16 z)
{
    s32 dx, dy, dz;
    s32 s2, c2;
    dx = x - H(a, 0x2E);
    dy = y - H(a, 0x32);
    dz = z - H(a, 0x36);
    s2 = rcos(-H(a, 0x56));
    c2 = rsin(-H(a, 0x56));
    return ratan2(dy, (s2 * dx + c2 * dz) >> 12);
}
/* Runs the directional rush attack with facing selection, launch animation, terrain contact, deceleration,
 * overlap response, and next-state routing. */
void f_UpdateEvilPigRushAttack(u8 *a)
{
    s32 s, c;
    s32 k;
    s32 g;

    if (g_UsingItem != 0) {
        return;
    }
    switch (a[6]) {
    case 0:
        if (f_TestTombaOverlapsEvilPig(a) != 0) {
            a[0] = 2;
            f_SetActorAnimationIfChanged(a, 3, 4);
            f_SelectNextEvilPigAttack(a);
            a[5] = 1;
            a[6] = 1;
            a[7] = 0;
            break;
        }
        if (f_TestWrappedAngleSide((s16)f_CalculateYawFromPositionToPoint(a + 0x2C, g_TombaX, g_TombaZ), H(a, 0x60), 0) != 0) {
            a[0xBE] = 1;
        } else {
            a[0xBE] = 0;
        }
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
        H(a, 0x44) = 0x3000;
        a[6]++;
        {
            s16 m;
            s16 t = rush_pitch(a, g_TombaX, g_TombaY_s16, g_TombaZ);
            H(a, 0x6C) = t;
            m = __builtin_abs(t);
            if (m > 0x80) {
                m = 0x80;
            }
            if (t < 0) {
                H(a, 0x6C) = -m;
            } else {
                H(a, 0x6C) = m;
            }
        }
        break;
    case 1:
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
            g = U(a, 0x60);
        } else {
            g = U(a, 0x60) + 0x800;
        }
        H(a, 0x56) = f_StepWrappedAngleToward(g & 0xFFF, H(a, 0x56), 0x80);
        if (U(*(u8 **)(a + 0x38), 2) & 0x8000) {
            f_SetActorAnimationIfChanged(a, 8, 5);
            H(a, 0x40) = 0x28;
            a[6]++;
            D_1F800250 = 1;
            f_SpawnTransientEffect(D_8011F084[g_GameState.area - 10], 0);
            f_PlaySoundEffect(0x82, 0, 0);
        }
        break;
    case 2:
        s = (rcos(H(a, 0x6C)) * H(a, 0x44)) >> 12;
        c = (rsin(H(a, 0x6C)) * H(a, 0x44)) >> 12;
        if (a[0xBE] != 0) {
            s = -s;
        }
        W(a, 0x2C) += H(a, 0x48) * s;
        W(a, 0x30) += c << 8;
        W(a, 0x34) += H(a, 0x4C) * s;
        if (a[0x5F] == 0) {
            s16 h = (H(a, 0x86) - H(a, 0x84)) / 2;
            s16 q = H(a, 0x84) / 2;
            s16 d = U(a, 0x80);
            s16 ang;
            if (a[0xBE] == 0) {
                ang = U(a, 0x60);
            } else {
                ang = U(a, 0x60) + 0x800;
            }
            if (f_ResolveActorRadialTerrainContact(a, d, h, ang) != 0 || f_ResolveActorRadialTerrainContact(a, d, (s16)-q, ang) != 0) {
                a[0x5F] = a[0xBE] + 2;
            }
        }
        if (func_80041AC0(a) < 0) {
            H(a, 0x40) = 1;
        }
        if (a[0x29] == 0) {
            s16 ang;
            if (a[0xBE] == 0) {
                ang = U(a, 0x60);
            } else {
                ang = U(a, 0x60) + 0x800;
            }
            a[0x29] = f_ProbeActorTerrainAtOffset(a, 0, (s16)(U(a, 0x86) - U(a, 0x84) + 0x50), ang);
            if (a[0x29] != 0) {
                a[0x29] &= 1;
                if (a[0x29] != 0) {
                    a[0x29] |= 0x80;
                }
            }
        }
        if (--H(a, 0x40) == 0 || (a[0x5F] != 0 && (a[0x5F] & 1) == a[0xBE])) {
            a[6]++;
        }
        if (U(*(u8 **)(a + 0x38), 2) != 0) {
            U(a, 0x56) -= __builtin_abs(H(a, 0x44) >> 4);
            break;
        }
        if (a[0xBE] == 0) {
            g = U(a, 0x60);
        } else {
            g = U(a, 0x60) + 0x800;
        }
        H(a, 0x56) = f_StepWrappedAngleToward(g & 0xFFF, H(a, 0x56), 0x40);
        break;
    case 3:
        s = (rcos(H(a, 0x6C)) * H(a, 0x44)) >> 12;
        c = (rsin(H(a, 0x6C)) * H(a, 0x44)) >> 12;
        if (a[0xBE] != 0) {
            s = -s;
        }
        W(a, 0x2C) += H(a, 0x48) * s;
        W(a, 0x30) += c << 8;
        W(a, 0x34) += H(a, 0x4C) * s;
        if (a[0x5F] == 0) {
            s16 h = (H(a, 0x86) - H(a, 0x84)) / 2;
            s16 q = H(a, 0x84) / 2;
            s16 d = U(a, 0x80);
            s16 ang;
            if (a[0xBE] == 0) {
                ang = U(a, 0x60);
            } else {
                ang = U(a, 0x60) + 0x800;
            }
            if (f_ResolveActorRadialTerrainContact(a, d, h, ang) != 0 || f_ResolveActorRadialTerrainContact(a, d, (s16)-q, ang) != 0) {
                a[0x5F] = a[0xBE] + 2;
            }
        }
        func_80041AC0(a);
        if (a[0x29] == 0) {
            s16 ang;
            if (a[0xBE] == 0) {
                ang = U(a, 0x60);
            } else {
                ang = U(a, 0x60) + 0x800;
            }
            a[0x29] = f_ProbeActorTerrainAtOffset(a, 0, (s16)(U(a, 0x86) - U(a, 0x84) + 0x50), ang);
            if (a[0x29] != 0) {
                a[0x29] &= 1;
                if (a[0x29] != 0) {
                    a[0x29] |= 0x80;
                }
            }
        }
        {
            s16 m = __builtin_abs(H(a, 0x44)) - 0x200;
            if (m < 0) {
                a[6]++;
                m = 0;
                D_1F800250 = 0;
            }
            if (H(a, 0x44) < 0) {
                H(a, 0x44) = -m;
            } else {
                H(a, 0x44) = m;
            }
        }
        if (U(*(u8 **)(a + 0x38), 2) != 0) {
            U(a, 0x56) -= __builtin_abs(H(a, 0x44) >> 4);
            break;
        }
        if (a[0xBE] == 0) {
            g = U(a, 0x60);
        } else {
            g = U(a, 0x60) + 0x800;
        }
        H(a, 0x56) = f_StepWrappedAngleToward(g & 0xFFF, H(a, 0x56), 0x40);
        break;
    case 4:
        if (f_TestTombaOverlapsEvilPig(a) != 0) {
            a[0] = 2;
            f_SetActorAnimationIfChanged(a, 3, 4);
            f_SelectNextEvilPigAttack(a);
            a[5] = 1;
            a[6] = 1;
            a[7] = 0;
            break;
        }
        if (H(a, 0x64) == 4) {
            H(a, 0x64) = 3;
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
        H(a, 0x64) = 0;
        break;
    }
}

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
/* Handles Pig/Tomba collision, damage, camera focus, scripted movement, control locks, model scaling, and
 * handoff to the capture controller. */
void f_UpdateEvilPigHitAndCaptureState(u8 *a, u8 *b)
{
    Half v[3];
    s32 s, c;
    s16 v44;

    switch (a[5]) {
    case 0:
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
        case 0:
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
                if (b[0x147] != 0) {
                    a[0xBE] = 0;
                    H(a, 0x44) = -0x1000;
                } else {
                    a[0xBE] = 1;
                    H(a, 0x44) = 0x1000;
                }
            } else if (f_TestWrappedAngleSide(H(a, 0x60), a[0x2B] << 4, 0) != 0) {
                a[0xBE] = 0;
                H(a, 0x44) = -0x1000;
            } else {
                a[0xBE] = 1;
                H(a, 0x44) = 0x1000;
            }
            H(a, 0x4A) = -0x3400;
            a[6]++;
            f_SetActorAnimationIfChanged(a, 9, 4);
            f_ApplyActorOrientationToRotation(a, 0);
            break;
        case 1:
            if ((H(a, 0x4A) += 0x360) > 0) {
                a[0x18] = a[0x19] = a[0x1A] = 0x80;
                a[6]++;
                a[0xD] |= 2;
            }
            W(a, 0x30) += H(a, 0x4A) << 8;
            f_AdvanceActorSkeletalAnimation(a);
            func_80041A1C(a, 1);
            if (a[0x5F] == 0) {
                s16 h = (H(a, 0x86) - H(a, 0x84)) / 2;
                s16 q = H(a, 0x84) / 2;
                s16 d = U(a, 0x80);
                s16 ang;
                if (a[0xBE] == 0) {
                    ang = U(a, 0x60);
                } else {
                    ang = U(a, 0x60) + 0x800;
                }
                if (f_ResolveActorRadialTerrainContact(a, d, h, ang) != 0 || f_ResolveActorRadialTerrainContact(a, d, (s16)-q, ang) != 0) {
                    a[0x5F] = a[0xBE] + 2;
                }
            }
            func_80041AC0(a);
            f_ApplyActorOrientationToRotation(a, 0);
            break;
        case 2:
            H(a, 0x4A) += 0x360;
            if (H(a, 0x4A) > 0x3000) {
                H(a, 0x4A) = 0x3000;
            }
            f_AdvanceActorSkeletalAnimation(a);
            func_80041A1C(a, 1);
            W(a, 0x30) += H(a, 0x4A) << 8;
            if (a[0x5F] == 0) {
                s16 h = (H(a, 0x86) - H(a, 0x84)) / 2;
                s16 q = H(a, 0x84) / 2;
                s16 d = U(a, 0x80);
                s16 ang;
                if (a[0xBE] == 0) {
                    ang = U(a, 0x60);
                } else {
                    ang = U(a, 0x60) + 0x800;
                }
                if (f_ResolveActorRadialTerrainContact(a, d, h, ang) != 0 || f_ResolveActorRadialTerrainContact(a, d, (s16)-q, ang) != 0) {
                    a[0x5F] = a[0xBE] + 2;
                }
            }
            func_80041AC0(a);
            f_ApplyActorOrientationToRotation(a, 0);
            a[0x19] = a[0x1A] = (a[0x18] -= 0x10);
            if (a[0x18] == 0) {
                a[1] = 2;
                a[0] = 2;
                a[0x2B] = 0;
                a[4] = 1;
                H(a, 0x40) = 0x3C;
                f_SelectNextEvilPigAttack(a);
                a[5] = 1;
                a[6] = 3;
                a[7] = 0;
                H(a, 0x54) = 0;
                H(a, 0x58) = 0;
            }
            break;
        }
        break;
    case 1:
        switch (a[6]) {
        case 0:
            H(a, 0x80) = 0x64;
            H(a, 0x82) = 0xC8;
            if (g_GameState.area == 0xD) {
                H(a, 0x84) = 0x10E;
                H(a, 0x86) = 0x208;
            } else {
                H(a, 0x84) = 0x64;
                H(a, 0x86) = 0xC8;
            }
            D_1F800250 = 0;
            D_1F800246_u8 = 1;
            f_SetActorAnimation(a, 5, 4);
            a[6]++;
            f_PlaySoundEffect(0x87, 0, 0);
            H(a, 0x40) = 0x5A;
             
        case 1:
            if (H(a, 0x40) == 0) {
                if (g_GameState.area == 0xF) {
                    f_PlaySoundEffect(0x8C, 0, 0);
                }
                if (U(b, 4) != 0x301 || (b[5] == 3 && b[6] >= 3)) {
                    a[6]++;
                } else if (b[0] == 1 && b[5] == 3 && b[6] < 3) {
                    H(a, 0x2E) = H(b, 0x2E);
                    H(a, 0x36) = H(b, 0x36);
                    {
                        u8 e = b[0x2A];
                        H(a, 0x58) = 0;
                        a[0] = 8;
                        a[0x2A] = e;
                    }
                    b[0x2B] = U(b, 0x140) >> 4;
                    if (f_TryApplyTombaActorDamage(b, a, 1, 1) == 0) {
                        b[4] = 2;
                        b[5] = 2;
                        b[6] = 0;
                        b[7] = 0;
                        H(b, 0x172) = 0x78;
                    }
                }
            } else {
                H(a, 0x40)--;
            }
             
        case 2:
        {
            s16 r = f_StepWrappedAngleToward((s16)f_CalculateYawFromPositionToPoint(a + 0x2C, D_1F800240, D_1F800244), H(a, 0x56), 0x80);
            s16 x = D_1F800240;
            H(a, 0x56) = r;
            H(b, 0x56) = r;
            v[0].hi = x;
            v[1].hi = U(b, 0x32);
            v[2].hi = D_1F800244;
        }
            f_SetCameraFocusPosition(v);
            break;
        }
        break;
    case 3:
        switch (a[6]) {
        case 0:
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
            H(b, 0x56) = H(a, 0x56) = f_StepWrappedAngleToward((s16)f_CalculateYawFromPositionToPoint(a + 0x2C, D_1F800240, D_1F800244), H(a, 0x56), 0x80);
            f_SetActorAnimation(a, 6, 4);
            a[6]++;
            v[0].hi = D_1F800240;
            v[1].hi = U(b, 0x32);
            v[2].hi = D_1F800244;
            f_SetCameraFocusPosition(v);
            H(a, 0x44) = 0x40;
            H(a, 0x40) = 0x5A;
            if (((((0xC00 - g_CameraYaw) & 0xFFF) - U(a, 0x56)) & 0xFFF) < 0x800) {
                H(a, 0x6A) = 0x200;
            } else {
                H(a, 0x6A) = -0x200;
            }
            break;
        case 1:
            H(a, 0x58) = (U(a, 0x58) + 0x200) & 0xFFF;
            s = (rcos(H(a, 0x56)) * H(a, 0x44)) >> 12;
            c = rsin(H(a, 0x56));
            H(a, 0x2E) += s;
            H(a, 0x36) += -(c * H(a, 0x44)) >> 12;
            if (a[0x2B] == 0) {
                func_8010E15C(g_CameraState_u8Array, a, H(a, 0x6A));
            }
            if (a[0x5E] != 0) {
                D_1F800246_u8 = 0;
                a[6] = 4;
                a[7] = 0;
            } else if (H(a, 0x40) == 0) {
                a[0] = 8;
                a[6] = 7;
                a[7] = 0;
            } else {
                H(a, 0x40)--;
            }
            break;
        case 2:
        {
            s16 t;
            s16 k;
            s32 m;
            H(a, 0xB8) -= 0x80;
            if (H(a, 0xB8) < 0xC00) {
                H(a, 0xB8) = 0xC00;
            }
            t = H(a, 0x6A);
            m = __builtin_abs(t) + 0x20;
            k = m;
            {
                s16 bb = H(a, 0xB8);
                s16 r58 = (U(a, 0x58) + 0x200) & 0xFFF;
                H(a, 0xBA) = bb;
                H(a, 0xBC) = bb;
                H(a, 0x58) = r58;
            }
            if ((s16)m > 0x380) {
                k = 0x380;
            }
            if (t < 0) {
                H(a, 0x6A) = -k;
            } else {
                H(a, 0x6A) = k;
            }
            func_8010E15C(g_CameraState_u8Array, a, H(a, 0x6A));
            break;
        }
        case 3:
            a[1] = 2;
            H(a, 0xB8) = 0x1000;
            H(a, 0xBA) = 0x1000;
            H(a, 0xBC) = 0x1000;
            func_8010E15C(g_CameraState_u8Array, a, H(a, 0x6A));
            break;
        case 4:
        case 6:
            if (a[6] == 6) {
                func_8010E15C(g_CameraState_u8Array, a, H(a, 0x6A));
            }
            f_SetCameraFocusPosition(a + 0x2C);
            switch (a[7]) {
            case 0:
                if (a[6] == 4) {
                    H(a, 0x4A) = -0x1000;
                    H(a, 0x44) = -0x1400;
                    H(a, 0x50) = 0x200;
                    f_PlaySoundEffect(0xE, 0, 0);
                } else {
                    H(a, 0x44) = -0x3000;
                    H(a, 0x4A) = 0;
                    H(a, 0x50) = 0x40;
                }
                H(a, 0x40) = 0x10;
                a[7]++;
                goto end;
            case 1:
                H(a, 0x58) -= 0x200;
                if ((H(a, 0x4A) += H(a, 0x50)) > 0) {
                    a[0x18] = a[0x19] = a[0x1A] = 0x80;
                    a[7]++;
                    a[0xD] |= 2;
                }
                break;
            case 2:
                a[0x19] = a[0x1A] = (a[0x18] -= 8);
                if (--H(a, 0x40) == 0) {
                    if (a[6] == 6) {
                        D_1F800246_u8 = 0;
                        if (g_GameState.area == 0xE && H(a, 0x6E) == 1) {
                            g_ScriptedInteractionMode = 2;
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
                H(a, 0x58) -= 0x200;
                H(a, 0x4A) += 0x200;
                if (H(a, 0x4A) > 0x2000) {
                    H(a, 0x4A) = 0x2000;
                }
                break;
            default:
                goto end;
            }
            W(a, 0x30) += H(a, 0x4A) << 8;
            W(a, 0x2C) += (rcos(H(a, 0x56)) * H(a, 0x44)) >> 4;
            W(a, 0x34) -= (rsin(H(a, 0x56)) * H(a, 0x44)) >> 4;
            break;
        case 5:
            a[0x2B] = 0;
            a[1] = 2;
            f_SelectNextEvilPigAttack(a);
            H(a, 0x40) = 0x5A;
            a[4] = 1;
            a[5] = 1;
            a[0] = 2;
            a[6] = 3;
            a[7] = 0;
            H(a, 0x54) = 0;
            H(a, 0x58) = 0;
            H(a, 0x56) = 0;
            break;
        case 7:
        {
            s32 t;
            f_SetCameraFocusPosition(a + 0x2C);
            H(a, 0x44) -= 8;
            if (H(a, 0x44) < 0x10) {
                H(a, 0x44) = 0x10;
            }
            t = (U(a, 0x58) + (U(a, 0x44) << 3)) & 0xFFF;
            H(a, 0x58) = t;
            if (H(a, 0x44) == 0x10 && (u32)((t + 0x80) & 0xFFF) < 0x101) {
                H(a, 0x58) = 0;
                a[6]++;
            }
            s = (rcos(H(a, 0x56)) * H(a, 0x44)) >> 12;
            c = rsin(H(a, 0x56));
            H(a, 0x2E) += s;
            H(a, 0x36) += -(c * H(a, 0x44)) >> 12;
            break;
        }
        case 8:
            D_1F800246_u8 = 0;
            a[1] = 2;
            a[0x2B] = 0;
            a[0] = 0xA;
            f_SelectNextEvilPigAttack(a);
            a[4] = 1;
            a[5] = 1;
            a[6] = 0;
            a[7] = 0;
            H(a, 0x54) = 0;
            H(a, 0x58) = 0;
            break;
        case 9:
            a[1] = 2;
            if (g_Area0SpawnedIndexedPickupMask == 0x80) {
                a[6] = 5;
                a[7] = 0;
            }
            break;
        }
        break;
    }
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

extern u8 *D_1F800260;
extern u16 g_GroundYaw;
extern u16 g_GroundPitch;
/* Tracks the linked Evil Pig, queries the arena floor, derives shadow position and scale from height, and
 * retires with its owner. */
void f_UpdateEvilPigShadowActor(u8 *a)
{
    u8 *p = *(u8 **)(a + 0x10);
    s32 r, v;
    switch (a[4]) {
    case 0:
        a[4] = 1;
        H(a, 0x54) = 0;
        if (*(u16 *)(p + 0xB8) == 0x800) {
            H(a, 0x40) = 0x50;
            H(a, 0x42) = 0x6E;
        } else {
            H(a, 0x40) = 0xA0;
            H(a, 0x42) = 0xDC;
        }
        H(a, 0xE) = 0;
        a[0x2B] = 0;
        a[0x46] = 0;
        break;
    case 1:
        if (D_1F80024C_u8Ptr != p && D_1F800260 == 0) {
            a[4] = 3;
            break;
        }
        if ((W(p, 0) & 0xFF0C) != 0x100) {
            break;
        }
        W(a, 0x2C) = W(p, 0x2C);
        W(a, 0x30) = W(p, 0x30);
        W(a, 0x34) = W(p, 0x34);
        a[0x2A] = p[0x2A];
        r = f_QueryActorTerrainSurface(a, H(a, 0x32));
        if (r == 1 && H(a, 0x32) <= g_GroundHeight) {
            s16 y = g_GroundHeight;
            s16 x = H(a, 0x2E);
            s16 z = H(a, 0x36);
            u16 c0 = g_GroundYaw;
            u16 c1 = g_GroundPitch;
            H(a, 0x4A) = y;
            a[1] = r;
            H(a, 0x48) = x;
            H(a, 0x4C) = z;
            H(a, 0x56) = c0;
            H(a, 0x58) = c1;
        } else {
            a[1] = 0;
        }
        if (a[1] == 0) {
            break;
        }
        v = 0x80 - ((H(a, 0x4A) - H(p, 0x32)) >> 4);
        H(a, 0x4E) = v;
        if (v < 0) {
            H(a, 0x4E) = 0;
            a[1] = 0;
        } else if (v > 0x80) {
            H(a, 0x4E) = 0x80;
        }
        v = 0x100 - ((H(a, 0x4A) - H(p, 0x32)) >> 4);
        H(a, 0x50) = v;
        if (v < 0) {
            H(a, 0x50) = 0;
            a[1] = 0;
        } else if (v > 0x100) {
            H(a, 0x50) = 0x100;
        }
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

extern u8 g_TombaCutsceneControl;
extern u8 g_InteriorTransitionGate;
extern u8 D_8011AEF0[];
extern s16 D_8011D770[];
extern s32 g_EvilPigBagItemsByArea[];
void f_UpdateEvilPigBagDisplayActor();
/* Runs the pre-fight Tomba presentation, creates the indexed Pig Bag actor, removes item 0x17..0x1C with its
 * native message, and advances the battle camera. */
void f_UpdateEvilPigBagOfferingSequence(u8 *a)
{
    u8 *pl = g_Tomba;
    u8 *e;
    s16 *t;

    switch (a[6]) {
    case 0:
        pl[5] = 0x22;
        pl[6] = 2;
        f_SetTombaAnimationIfChanged(pl, 0x73, 0);
        e = f_AllocateActor(0, 1, 3, 0x21);
        if (e != NULL) {
            *(void **)(e + 0x1C) = f_UpdateEvilPigBagDisplayActor;
        }
        *(u8 **)(a + 0x14) = e;
        a[6]++;
        break;
    case 1:
        if (g_InteriorTransitionGate == 0) {
            a[6]++;
            pl[6] = 0;
            f_RemoveItemWithMessage(g_EvilPigBagItemsByArea[g_GameState.area - 10], 1);
        }
        break;
    case 2:
        if (g_TombaCutsceneControl != 0) {
            a[6]++;
            f_SetTombaAnimationIfChanged(pl, 0xEA, 2);
            pl[6] = 0;
        }
        break;
    case 3:
        if (g_TombaCutsceneControl != 0) {
            a[6]++;
            (*(u8 **)(a + 0x14))[5] = 1;
            H(a, 0x40) = 10;
        }
        break;
    case 4:
        if (--H(a, 0x40) == 0) {
            a[6]++;
            pl[6] = 0;
            f_SetTombaAnimationIfChanged(pl, 2, 5);
        }
        break;
    case 5:
        if (g_TombaCutsceneControl != 0) {
            a[6]++;
            pl[6] = 0;
            H(a, 0x40) = 100;
        }
        break;
    case 6:
        if (--H(a, 0x40) == 0) {
            a[6]++;
            pl[6] = 0;
            f_SetTombaAnimationIfChanged(pl, 1, 5);
            H(a, 0x40) = 20;
        }
        break;
    case 7:
        if (H(a, 0x40) == 0) {
            if (g_TombaCutsceneControl != 0) {
                a[6]++;
                pl[6] = 0;
            }
        } else {
            H(a, 0x40)--;
        }
        break;
    case 8:
        if (g_CameraState_u8Array[0x64] != 7) {
            a[6] = 0;
            H(a, 0x6A) = 0;
            a[5]++;
            f_SetCameraTransform(g_CameraState_u8Array, D_8011AEF0);
            t = &D_8011D770[H(a, 0x6A) * 3];
            U(a, 0x2E) = t[0];
            U(a, 0x32) = t[1];
            U(a, 0x36) = t[2];
            H(a, 0x6A)++;
            f_SetCameraMode(7);
        }
        break;
    }
}

extern u8 *D_1F800254;
s32 func_80111044(u8 *a)
{
    u8 *p;

    switch (a[0x78]) {
    case 0:
        p = D_1F800254;
        p[5] = 0;
        p[4] = 2;
        a[0x47] = 0;
        a[0x1A] = 0x10;
        a[0x19] = 0x10;
        a[0x18] = 0x10;
        a[0xD] |= 2;
        f_SetActorAnimationIfChanged(a, 2, 6);
        f_PlaySoundEffect(0x81, 0, 0);
        a[0x78]++;
        break;
    case 1:
        a[0x18] += 8;
        if ((s8)a[0x18] < 0) {
            f_SetActorAnimationIfChanged(a, 4, 4);
            a[0x18] = 0x80;
            a[0xD] &= 0xFD;
            a[0x78]++;
        }
        a[0x1A] = a[0x18];
        break;
    case 2:
        if (a[0x79] == 1) {
            f_SetActorAnimationIfChanged(a, 0, 4);
            return 1;
        }
        break;
    }
    return 0;
}

extern s16 g_TombaX_s16_2;
extern s32 g_LastEvilPigCopiedWeaponAnimationsByAim[];
/* Chooses the Last Pig copied-weapon aim category from Tomba's relative elevation and the copied weapon
 * index, then starts the corresponding attack animation. */
void f_SelectLastEvilPigCopiedWeaponAnimation(u8 *a)
{
    s32 dx, dy, dz, c, ang;
    s16 v;

    if (a[3] < 6) {
        {
            s16 *rs_p0 = &g_TombaX_s16_2;
            s16 *rs_p1 = &g_TombaY;
            s16 *rs_p2 = &g_TombaZ;
            dx = (*rs_p0) - *(s16 *)(a + 0x2E);
            dy = (*rs_p1) - *(s16 *)(a + 0x32);
            dz = (*rs_p2) - *(s16 *)(a + 0x36);
        }
        c = rcos(-*(s16 *)(a + 0x56));
        ang = ratan2(dy, (c * dx + rsin(-*(s16 *)(a + 0x56)) * dz) >> 12) & 0xFFF;
        if ((u32)(ang - 0xB80) <= 0x100) {
            v = 6;
        } else {
            v = ((u32)(ang - 0xC81) < 0x280) << 2;
        }
        D_1F800268 = v;
    } else {
        D_1F800268 = 2;
    }
    f_SetActorAnimationIfChanged(a, g_LastEvilPigCopiedWeaponAnimationsByAim[D_1F800268 >> 1], 4);
}

extern u16 g_LastEvilPigCopiedWeaponReachByWeapon[];
/* Tests Tomba against the copied weapon's indexed horizontal reach and the active vertical collision bounds
 * before the Last Pig commits to the attack. */
s32 f_TestLastEvilPigCopiedWeaponRange(u8 *a)
{
    u8 *t = g_Tomba;
    s16 dx, dz;
    s16 reach;

    dx = *(u16 *)(t + 0x2E) - *(u16 *)(a + 0x2E);
    dz = *(u16 *)(t + 0x36) - *(u16 *)(a + 0x36);
    reach = g_LastEvilPigCopiedWeaponReachByWeapon[a[3]];
    if ((SquareRoot0(dx * dx + dz * dz) & 0xFFFF) > *(s16 *)(t + 0x80) + reach) {
        return 0;
    }
    return (u16)(*(u16 *)(t + 0x32) - *(u16 *)(a + 0x32) + 0x3E8 + (*(u16 *)(t + 0x84) + *(u16 *)(a + 0x84))) <= *(s16 *)(t + 0x86) + *(s16 *)(a + 0x86) + 0x3E8;
}

extern s16 D_1F800264;
/* Runs A0F attack state 5: copies Tomba's stored weapon index, selects an aim animation, swaps the Pig's
 * weapon model part, launches the indexed projectile, performs recoil movement, restores the normal model,
 * and returns to attack selection. */
void f_UpdateLastEvilPigCopiedWeaponAttack(u8 *a)
{
    s32 k;
    s32 g;
    s32 k1;

    if (g_UsingItem != 0) {
        return;
    }
    switch (a[6]) {
    case 0:
        if (f_TestWrappedAngleSide((s16)f_CalculateYawFromPositionToPoint(a + 0x2C, g_TombaX, g_TombaZ), H(a, 0x60), 0) != 0) {
            a[0xBE] = 1;
        } else {
            a[0xBE] = 0;
        }
        a[6]++;
    case 1:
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
            g = U(a, 0x60);
        } else {
            g = U(a, 0x60) + 0x800;
        }
        k1 = g & 0xFFF;
        H(a, 0x56) = f_StepWrappedAngleToward(k1, H(a, 0x56), 0x100);
        if (H(a, 0x56) == k1) {
            a[3] = g_StoredEquippedWeapon;
            if (a[3] >= 9) {
                a[3] = 0;
            }
            if (f_TestLastEvilPigCopiedWeaponRange(a) != 0) {
                D_1F800266 = 0;
                f_SelectLastEvilPigCopiedWeaponAnimation(a);
                a[6]++;
            } else {
                a[5] = 0;
                a[6] = 0;
                H(a, 0x64) = 0;
            }
        }
        break;
    case 2:
        {
            s32 w = U(*(u8 **)(a + 0x38), 2);
            s32 n = w;
            s16 *p;
            if (n == 0) {
                n = 9;
            } else {
                if (w == 3) {
                    n = a[3] - 3;
                }
                n += 0x12;
            }
            p = &D_1F800264;
            if (*p != n) {
                *p = n;
                f_SetActorPartModel(*(u8 **)(a + 0xE4), 0x12, n);
            }
            if (w >= 2) {
                a[6]++;
                f_PlaySoundEffect(0x86, 0, 0);
                {
                    s32 f = p[2];
                    f |= a[0xBE];
                    f_SpawnLastEvilPigCopiedWeaponActor(a, f, a[3]);
                }
                H(a, 0x40) = 0x3C;
            }
        }
        break;
    case 3:
        {
            s16 *p = &D_1F800264;
            if (p[1] != 0 || --H(a, 0x40) == 0) {
                p[1] = 0;
                a[6]++;
                if (a[0x46] == 0xC) {
                    f_SetActorAnimationIfChanged(a, 0x11, 5);
                } else {
                    f_SetActorAnimationIfChanged(a, 0, 5);
                }
                if (D_1F800264 != 9) {
                    D_1F800264 = 9;
                    f_SetActorPartModel(*(u8 **)(a + 0xE4), 0x12, 9);
                }
                H(a, 0x40) = 0x3C;
            }
        }
        break;
    case 4:
        if (H(a, 0x64) != 0 && f_TestTombaOverlapsEvilPig(a) != 0) {
            if (f_TestWrappedAngleSide((s16)f_CalculateYawFromPositionToPoint(a + 0x2C, g_TombaX, g_TombaZ), H(a, 0x60), 0) != 0) {
                a[0xBE] = 1;
            } else {
                a[0xBE] = 0;
            }
            if (a[0xBE] == 0) {
                k = U(a, 0x60) & 0xFFF;
            } else {
                k = (U(a, 0x60) + 0x800) & 0xFFF;
            }
            H(a, 0x44) = -0x3000;
            W(a, 0x2C) += (rcos(k) * H(a, 0x44)) >> 4;
            W(a, 0x34) -= (rsin(k) * H(a, 0x44)) >> 4;
            if (a[0x5F] == 0) {
                s16 h = (H(a, 0x86) - H(a, 0x84)) / 2;
                s16 q = H(a, 0x84) / 2;
                s16 d = U(a, 0x80);
                s16 ang;
                if (a[0xBE] == 0) {
                    ang = U(a, 0x60);
                } else {
                    ang = U(a, 0x60) + 0x800;
                }
                if (f_ResolveActorRadialTerrainContact(a, d, h, ang) != 0 || f_ResolveActorRadialTerrainContact(a, d, (s16)-q, ang) != 0) {
                    a[0x5F] = a[0xBE] + 2;
                }
            }
            func_80041AC0(a);
            if (a[0x29] == 0) {
                s16 ang;
                if (a[0xBE] == 0) {
                    ang = U(a, 0x60);
                } else {
                    ang = U(a, 0x60) + 0x800;
                }
                a[0x29] = f_ProbeActorTerrainAtOffset(a, 0, (s16)(U(a, 0x86) - U(a, 0x84) + 0x50), ang);
                if (a[0x29] != 0) {
                    a[0x29] &= 1;
                    if (a[0x29] != 0) {
                        a[0x29] |= 0x80;
                    }
                }
            }
            H(a, 0x40) = 0xA;
            a[6]++;
            break;
        }
        if (H(a, 0x40) < 0x23 && f_TestTombaOverlapsEvilPig(a) != 0) {
            a[0] = 2;
            f_SetActorAnimationIfChanged(a, 3, 4);
            f_SelectNextEvilPigAttack(a);
            a[5] = 1;
            a[6] = 1;
            a[7] = 0;
            break;
        }
        if (--H(a, 0x40) == 0) {
            if (H(a, 0x64) == 2) {
                a[6] = 0;
                H(a, 0x64) = 1;
            } else {
                a[5] = 0;
                a[6] = 0;
                H(a, 0x64) = 0;
            }
        }
        break;
    case 5:
        if (a[0xBE] == 0) {
            k = U(a, 0x60) & 0xFFF;
        } else {
            k = (U(a, 0x60) + 0x800) & 0xFFF;
        }
        H(a, 0x44) += 0x100;
        if (H(a, 0x44) > 0) {
            H(a, 0x44) = 0;
        }
        W(a, 0x2C) += (rcos(k) * H(a, 0x44)) >> 4;
        W(a, 0x34) -= (rsin(k) * H(a, 0x44)) >> 4;
        if (a[0x5F] == 0) {
            s16 h = (H(a, 0x86) - H(a, 0x84)) / 2;
            s16 q = H(a, 0x84) / 2;
            s16 d = U(a, 0x80);
            s16 ang;
            if (a[0xBE] == 0) {
                ang = U(a, 0x60);
            } else {
                ang = U(a, 0x60) + 0x800;
            }
            if (f_ResolveActorRadialTerrainContact(a, d, h, ang) != 0 || f_ResolveActorRadialTerrainContact(a, d, (s16)-q, ang) != 0) {
                a[0x5F] = a[0xBE] + 2;
            }
        }
        func_80041AC0(a);
        if (a[0x29] == 0) {
            s16 ang;
            if (a[0xBE] == 0) {
                ang = U(a, 0x60);
            } else {
                ang = U(a, 0x60) + 0x800;
            }
            a[0x29] = f_ProbeActorTerrainAtOffset(a, 0, (s16)(U(a, 0x86) - U(a, 0x84) + 0x50), ang);
            if (a[0x29] != 0) {
                a[0x29] &= 1;
                if (a[0x29] != 0) {
                    a[0x29] |= 0x80;
                }
            }
        }
        if (H(a, 0x40) == 0) {
            a[6] = 0;
            H(a, 0x64) = 0;
        } else {
            H(a, 0x40)--;
        }
        break;
    }
}

static inline s16 charge_pitch(u8 *a, s16 x, s16 y, s16 z)
{
    s32 dx, dy, dz;
    s32 s2, c2;
    dx = x - H(a, 0x2E);
    dy = y - H(a, 0x32);
    dz = z - H(a, 0x36);
    s2 = rcos(-H(a, 0x56));
    c2 = rsin(-H(a, 0x56));
    return ratan2(dy, (s2 * dx + c2 * dz) >> 12);
}
/* Runs A0F attack state 6: faces Tomba, derives a bounded vertical launch angle, starts effect 0x1004,
 * performs repeated terrain-aware charges, and exits after its cycle or area-plane conditions are met. */
void f_UpdateLastEvilPigRepeatedChargeAttack(u8 *a)
{
    s32 s, c;
    s32 g;
    s32 k1;

    if (g_UsingItem != 0) {
        return;
    }
    switch (a[6]) {
    case 0:
        if (f_TestWrappedAngleSide((s16)f_CalculateYawFromPositionToPoint(a + 0x2C, g_TombaX, g_TombaZ), H(a, 0x60), 0) != 0) {
            a[0xBE] = 1;
        } else {
            a[0xBE] = 0;
        }
        if (a[0x5F] != 0 && (a[0x5F] & 1) == a[0xBE]) {
            a[0] = 2;
            f_SetActorAnimationIfChanged(a, 3, 4);
            f_SelectNextEvilPigAttack(a);
            a[5] = 1;
            a[6] = 1;
            a[7] = 0;
            break;
        }
        a[6]++;
        a[7] = 0;
        if (a[0xBE] == 0) {
            g = U(a, 0x60);
        } else {
            g = U(a, 0x60) + 0x800;
        }
        H(a, 0x56) = f_StepWrappedAngleToward(g & 0xFFF, H(a, 0x56), 0x100);
        break;
    case 1:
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
            g = U(a, 0x60);
        } else {
            g = U(a, 0x60) + 0x800;
        }
        k1 = g & 0xFFF;
        H(a, 0x56) = f_StepWrappedAngleToward(k1, H(a, 0x56), 0x100);
        if (H(a, 0x56) == k1) {
            f_SetActorAnimationIfChanged(a, 0x10, 5);
            H(a, 0x44) = 0x4000;
            {
                s16 m;
                s16 t = charge_pitch(a, g_TombaX, g_TombaY_s16, g_TombaZ);
                H(a, 0x6C) = t;
                m = __builtin_abs(t);
                if (m > 0x80) {
                    m = 0x80;
                }
                if (t < 0) {
                    H(a, 0x6C) = -m;
                } else {
                    H(a, 0x6C) = m;
                }
            }
            D_1F800250 = 1;
            f_SpawnTransientEffect(0x1004, 0);
            f_PlaySoundEffect(0x8B, 0, 0);
            H(a, 0x40) = 0x28;
            a[6]++;
        }
        break;
    case 2:
        s = (rcos(H(a, 0x6C)) * H(a, 0x44)) >> 12;
        c = (rsin(H(a, 0x6C)) * H(a, 0x44)) >> 12;
        if (a[0xBE] != 0) {
            s = -s;
        }
        W(a, 0x2C) += H(a, 0x48) * s;
        W(a, 0x30) += c << 8;
        W(a, 0x34) += H(a, 0x4C) * s;
        if (a[0x5F] == 0) {
            s16 h = (H(a, 0x86) - H(a, 0x84)) / 2;
            s16 q = H(a, 0x84) / 2;
            s16 d = U(a, 0x80);
            s16 ang;
            if (a[0xBE] == 0) {
                ang = U(a, 0x60);
            } else {
                ang = U(a, 0x60) + 0x800;
            }
            if (f_ResolveActorRadialTerrainContact(a, d, h, ang) != 0 || f_ResolveActorRadialTerrainContact(a, d, (s16)-q, ang) != 0) {
                a[0x5F] = a[0xBE] + 2;
            }
        }
        if (func_80041AC0(a) < 0) {
            H(a, 0x40) = 1;
        }
        if (a[0x29] == 0) {
            s16 ang;
            if (a[0xBE] == 0) {
                ang = U(a, 0x60);
            } else {
                ang = U(a, 0x60) + 0x800;
            }
            a[0x29] = f_ProbeActorTerrainAtOffset(a, 0, (s16)(U(a, 0x86) - U(a, 0x84) + 0x50), ang);
            if (a[0x29] != 0) {
                a[0x29] &= 1;
                if (a[0x29] != 0) {
                    a[0x29] |= 0x80;
                }
            }
        }
        if (a[0xBE] == 0) {
            g = U(a, 0x60);
        } else {
            g = U(a, 0x60) + 0x800;
        }
        MEMBER_AT(s16, a, 0x56) = f_StepWrappedAngleToward(g & 0xFFF, H(a, 0x56), 0x40);
        g = f_TestWrappedAngleSide((s16)f_CalculateYawFromPositionToPoint(a + 0x2C, g_TombaX, g_TombaZ), H(a, 0x60), 0) != 0;
        if (a[0xBE] != g) {
            H(a, 0x40) = 1;
        }
        if (--H(a, 0x40) == 0 || (a[0x5F] != 0 && (a[0x5F] & 1) == a[0xBE])) {
            a[6]++;
        }
        break;
    case 3:
        H(a, 0x56) = f_StepWrappedAngleToward((s16)f_CalculateYawFromPositionToPoint(a + 0x2C, g_TombaX, g_TombaZ), H(a, 0x56), 0x80);
        s = (rcos(H(a, 0x6C)) * H(a, 0x44)) >> 12;
        c = (rsin(H(a, 0x6C)) * H(a, 0x44)) >> 12;
        if (a[0xBE] != 0) {
            s = -s;
        }
        W(a, 0x2C) += H(a, 0x48) * s;
        W(a, 0x30) += c << 8;
        W(a, 0x34) += H(a, 0x4C) * s;
        if (a[0x5F] == 0) {
            s16 h = (H(a, 0x86) - H(a, 0x84)) / 2;
            s16 q = H(a, 0x84) / 2;
            s16 d = U(a, 0x80);
            s16 ang;
            if (a[0xBE] == 0) {
                ang = U(a, 0x60);
            } else {
                ang = U(a, 0x60) + 0x800;
            }
            if (f_ResolveActorRadialTerrainContact(a, d, h, ang) != 0 || f_ResolveActorRadialTerrainContact(a, d, (s16)-q, ang) != 0) {
                a[0x5F] = a[0xBE] + 2;
            }
        }
        func_80041AC0(a);
        if (a[0x29] == 0) {
            s16 ang;
            if (a[0xBE] == 0) {
                ang = U(a, 0x60);
            } else {
                ang = U(a, 0x60) + 0x800;
            }
            a[0x29] = f_ProbeActorTerrainAtOffset(a, 0, (s16)(U(a, 0x86) - U(a, 0x84) + 0x50), ang);
            if (a[0x29] != 0) {
                a[0x29] &= 1;
                if (a[0x29] != 0) {
                    a[0x29] |= 0x80;
                }
            }
        }
        {
            s16 m = __builtin_abs(H(a, 0x44)) - 0x380;
            if (m < 0) {
                D_1F800250 = 0;
                a[7]++;
                m = 0;
                if (g_Tomba_zone == 1) {
                    if (a[0x2A] != 1) {
                        a[7] = 6;
                    }
                } else {
                    if (a[0x2A] == 1) {
                        a[7] = 6;
                    }
                }
                if (a[7] >= 4) {
                    a[6]++;
                    f_SetActorAnimationIfChanged(a, 0, 5);
                } else {
                    a[6] = 1;
                    if (f_TestWrappedAngleSide((s16)f_CalculateYawFromPositionToPoint(a + 0x2C, g_TombaX, g_TombaZ), H(a, 0x60), 0) != 0) {
                        a[0xBE] = 1;
                    } else {
                        a[0xBE] = 0;
                    }
                }
            }
            if (H(a, 0x44) < 0) {
                H(a, 0x44) = -m;
            } else {
                H(a, 0x44) = m;
            }
        }
        break;
    case 4:
        if (a[7] == 6) {
            a[0] = 2;
            f_SetActorAnimationIfChanged(a, 3, 4);
            f_SelectNextEvilPigAttack(a);
            a[5] = 1;
            a[6] = 1;
            a[7] = 0;
            break;
        }
        if (H(a, 0x64) != 2) {
            a[5] = 0;
            a[6] = 0;
        } else {
            a[6] = 0;
        }
        a[7] = 0;
        H(a, 0x64) = 0;
        break;
    }
}

extern u8 g_SceneState_u8Array[];
extern u8 g_FileTable_u8Array[];
extern u8 D_8011F198[];
extern u8 D_8011F09C[];
extern u8 D_80129AD4[];
extern u8 D_8002AB5C[];
void f_UpdateEvilPigShadowActor();
void f_UpdateEvilPigBattleIntroduction();
static inline void set_state(u8 *a, void *fn)
{
    *(void **)(a + 0x1C) = fn;
    a[0x7B] = 0;
    a[5] = 0;
    f_SetActorAnimation(a, 0, 0);
}
/* Main A0F Last Evil Pig lifecycle. Initializes the Pig and shadow, runs first-entry presentation, dispatches
 * shared and Last-specific attacks, and routes collision into capture logic. */
void f_UpdateEvilPigBattleActor(u8 *a)
{
    u8 *pl = g_Tomba;
    u8 *t;
    u8 *p;

    switch (a[4]) {
    case 0:
        switch (a[5]) {
        case 0:
            t = g_FileTable_u8Array;
            if (f_InitializeMultiPartActorModel(a, 0x13, *(void **)(t + 0x48), D_8011F198) != 0) {
                break;
            }
            D_1F800264 = 9;
            (&D_1F800264)[1] = 0;
            H(a, 0xB8) = 0xC00;
            H(a, 0xBA) = 0xC00;
            H(a, 0xBC) = 0xC00;
            H(a, 0x80) = 0x46;
            H(a, 0x82) = 0x8C;
            H(a, 0x84) = 0x8C;
            H(a, 0x86) = 0xF0;
            a[0x1B] = 0;
            H(a, 0x58) = 0;
            H(a, 0x56) = 0;
            H(a, 0x54) = 0;
            H(a, 0x40) = 0;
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
            if (D_800BFA1A & 0x20) {
                *(void **)(a + 0x7C) = D_80129AD4;
                a[5]++;
                break;
            }
            a[0] = 8;
            a[0xBE] = 0;
            f_InitializeActorScript(a, D_80129AD4, D_8011F09C);
            set_state(a, f_UpdateEvilPigBattleIntroduction);
            break;
        case 1:
            a[4] = 1;
            a[5] = 0;
            a[6] = 0;
            a[7] = 0;
            H(a, 0x64) = 0;
            H(a, 0x66) = 0;
            H(a, 0x68) = 0;
            H(a, 0x6A) = 0;
            H(a, 0x6C) = 0;
            H(a, 0x6E) = 5;
            a[0x2A] = 0;
            f_SetActorAnimation(a, 0, 0);
            a[0] = 2;
            H(a, 0x56) = f_CalculateYawFromPositionToPoint(a + 0x2C, g_TombaX, g_TombaZ);
            break;
        }
        break;
    case 1:
        a[1] = 1;
        H(a, 0x80) = 0x46;
        H(a, 0x82) = 0x8C;
        H(a, 0x84) = 0x8C;
        H(a, 0x86) = 0xF0;
        if (a[0x2B] != 0) {
            a[0x2B]--;
        } else {
            if (g_UsingItem == 0) {
                f_AdvanceActorAnimationAndStoreCompletion(a);
            }
            switch (a[5]) {
            case 0:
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
                H(a, 0x56) = f_StepWrappedAngleToward((s16)f_CalculateYawFromPositionToPoint(a + 0x2C, g_TombaX, g_TombaZ), H(a, 0x56), 0x80);
                break;
            case 1:
                f_UpdateEvilPigRelocationAttack(a);
                break;
            case 2:
                f_UpdateEvilPigRushAttack(a);
                break;
            case 3:
                f_UpdateEvilPigTauntState(a);
                break;
            case 4:
                if (g_UsingItem != 0) {
                    break;
                }
                switch (a[6]) {
                case 0:
                    f_SetActorAnimationIfChanged(a, 0xA, 4);
                    H(a, 0x40) = (rand() & 0x30) + 0x28;
                    a[6]++;
                    break;
                case 1:
                    if (--H(a, 0x40) == 0) {
                        f_SetActorAnimationIfChanged(a, 0, 0xA);
                        a[5] = 0;
                        a[6] = 0;
                        H(a, 0x64) = 0;
                    }
                    H(a, 0x56) = f_StepWrappedAngleToward((s16)f_CalculateYawFromPositionToPoint(a + 0x2C, g_TombaX, g_TombaZ), H(a, 0x56), 0x80);
                    break;
                }
                break;
            case 5:
                f_UpdateLastEvilPigCopiedWeaponAttack(a);
                break;
            case 6:
                f_UpdateLastEvilPigRepeatedChargeAttack(a);
                break;
            }
        }
        if (a[1] != 0) {
            f_QueueClass2Or9ActorForRender(a);
            f_UpdateActorScaledOffsetModelTransforms(a);
        }
        a[0x5F] = 0;
        a[0x5E] = 0;
        a[0x29] = 0;
        break;
    case 2:
        if (H(a, 0x6E) >= 3) {
            if (D_1F800264 != 9) {
                D_1F800264 = 9;
                f_SetActorPartModel(*(void **)(a + 0xE4), 0x12, 9);
            }
        }
        f_UpdateEvilPigHitAndCaptureState(a, pl);
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void f_UpdateEvilPigBattleActor();
/* Runs the first-entry camera path and Pig Bag offering, restores the combat callback, and records Last
 * battle-started bit 0x20. */
void f_UpdateEvilPigBattleIntroduction(u8 *a)
{
    s16 *t;

    switch (a[5]) {
    case 0:
        f_UpdateEvilPigBagOfferingSequence(a);
        break;
    case 1:
        if (H(a, 0x6A) != -1) {
            f_SetCameraTransform(g_CameraState_u8Array, D_8011AEF0 + H(a, 0x6A) * 12);
            t = &D_8011D770[H(a, 0x6A) * 3];
            U(a, 0x2E) = t[0];
            U(a, 0x32) = t[1];
            U(a, 0x36) = t[2];
            H(a, 0x6A)++;
            if (*(s16 *)(D_8011AEF0 + H(a, 0x6A) * 12) == 0) {
                H(a, 0x6A) = -1;
            }
        }
        switch (a[6]) {
        case 0:
            a[1] = 1;
            D_1F800254 = f_SpawnTransientEffectAtFixedPosition(0x1003, a + 0x2C, 0);
            a[6]++;
        case 1:
        {
            u8 *p = D_1F800254;
            U(p, 0x2C) = U(a, 0x2E);
            U(p, 0x2E) = U(a, 0x32);
            U(p, 0x30) = U(a, 0x36);
            a[1] = 1;
            H(a, 0x56) = f_CalculateYawFromPositionToPoint(a + 0x2C, g_TombaX, g_TombaZ);
            if (H(a, 0x6A) == -1) {
                a[0x47] = 1;
                a[0x70] = 2;
                a[6]++;
            }
            break;
        }
        case 2:
            a[1] = a[0x47];
            f_RunActorScriptInterpreter(a);
            if ((s8)a[0x70] <= 0) {
                a[6]++;
            }
            break;
        case 3:
        {
            u8 *g;
            a[0] = 1;
            *(void **)(a + 0x1C) = f_UpdateEvilPigBattleActor;
            a[5] = 1;
            a[6] = 0;
            f_RestorePreviousCameraMode();
            f_EndScriptedInteractionAudio();
            g = (u8 *)&g_GameState;
            H(a, 0x58) = 0;
            g[0x1AA] |= 0x20;
            break;
        }
        }
        if (a[1] == 0) {
            a[1] = 1;
            f_QueueClass2Or9ActorForRender(a);
            f_AdvanceActorAnimationAndStoreCompletion(a);
            f_UpdateActorScaledOffsetModelTransforms(a);
        }
        break;
    }
}

void func_80112B80(u8 *a, s32 k)
{
    if (k == 0) {
        k = 9;
    } else {
        if (k == 3) {
            k = a[3] - 3;
        }
        k += 0x12;
    }
    if (D_1F800264 != k) {
        D_1F800264 = k;
        f_SetActorPartModel(*(void **)(a + 0xE4), 0x12, k);
    }
}

s32 func_80112BE8(u8 *a)
{
    s16 *p0 = &g_TombaX;
    s16 *p1 = &g_TombaY;
    s16 *p2 = &g_TombaZ;
    s32 dx = *p0 - *(s16 *)(a + 0x2E);
    s32 dy = *p1 - *(s16 *)(a + 0x32);
    s32 dz = *p2 - *(s16 *)(a + 0x36);
    s32 s = rcos(-*(s16 *)(a + 0x56));
    s32 c = rsin(-*(s16 *)(a + 0x56));
    u32 ang = ratan2(dy, (s * dx + c * dz) >> 12) & 0xFFF;
    if (ang - 0xB80 <= 0x100) {
        return 6;
    }
    return (ang - 0xC81 < 0x280) ? 4 : 0;
}

void func_80112CB4(u8 *a)
{
    a[3] = g_StoredEquippedWeapon;
    if (a[3] >= 9) {
        a[3] = 0;
    }
}

void func_80112CE0(u8 *a)
{
    s32 t = D_1F800268;
    t |= a[0xBE];
    f_SpawnLastEvilPigCopiedWeaponActor(a, t, a[3]);
}

typedef struct { s16 vx, vy, vz, pad; } RSV;
typedef struct { s16 x, y; } RXY;
typedef struct {
    u32 tag;
    u32 c0;
    s16 x0, y0;
    u32 c1;
    s16 x1, y1;
    u32 c2;
    s16 x2, y2;
    u32 c3;
    s16 x3, y3;
    u32 pad;
} RG4;
typedef struct { s32 v; } ROtz;
extern u8 *f_AllocateActor();
extern u8 *f_SpawnAreaIndexedPersistentPickupOnce();
extern u8 *f_AllocateActorModelPart();
extern void f_HandleLaunchedTownActorChild();
extern void *g_UiPrimitiveCursor;
extern void f_SetEffectRenderTransform();
extern void *g_RenderOrderingTables_voidPtr;
extern u8 D_8012085C[];
extern ROtz D_1F800080_ROtz;
extern RXY D_1F800084_RXY;
extern RSV g_ScratchVectorA_RSV;
void func_80112D10(RSV *va, RSV *vb)
{
    RG4 *p = g_UiPrimitiveCursor;
    RSV *mid = &g_ScratchVectorA_RSV;
    ROtz *otz = &D_1F800080_ROtz;
    ROtz *flg = otz;
    RXY *xy = &D_1F800084_RXY;
    u16 k;
    u8 c;
    u32 col;
    u32 col0;
    u8 *q;
    u32 *e;
    u8 *t;
    u32 code;

    f_SetEffectProjectionTransform(6);
    mid->vx = (va->vx + vb->vx) >> 1;
    mid->vy = (va->vy + vb->vy) >> 1;
    mid->vz = (va->vz + vb->vz) >> 1;
    gte_ldv3(va, mid, vb);
    p->pad = 0x55555555;
    __asm__ volatile(".word 0x4A280030");
    gte_stflg(flg);
    if (otz->v < 0) {
        return;
    }
    __asm__ volatile(".word 0x4B58002D");
    gte_stotz(otz);
    otz->v = (otz->v >> (otz->v >> 10)) + ((otz->v >> 10) << 9);
    if ((u32)(otz->v - 4) >= 0x7FC) {
        otz->v = -1;
    }
    if (otz->v <= 0) {
        return;
    }
    gte_stsxy0(&p->x0);
    gte_stsxy2(&p->x3);
    gte_stsxy1(xy);
    p->x1 = (p->x0 + xy->x) >> 1;
    p->x2 = (p->x3 + xy->x) >> 1;
    p->y1 = (p->y0 + xy->y) >> 1;
    p->y2 = (p->y3 + xy->y) >> 1;
    k = ((u16)p->x0 + (u16)p->y0) & 0xF;
    t = D_8012085C;
    code = 0x5E000000;
    c = t[k];
    k = (k + 4) & 0xF;
    col0 = c << 16;
    col0 |= (c << 8) | code;
    __asm__ volatile("");
    col0 |= c;
    q = &t[k];
    k = (k + 4) & 0xF;
    p->c0 = col0;
    p[1].c0 = col0;
    c = *q;
    col = (c << 16) | (c << 8) | c;
    p->c1 = col;
    p[1].c1 = col;
    c = t[k];
    k = (k + 4) & 0xF;
    col = (c << 16) | (c << 8) | c;
    p->c2 = col;
    p[1].c2 = col;
    c = t[k];
    col = (c << 16) | (c << 8) | c;
    p->c3 = col;
    p[1].c3 = col;
    do {
        u32 *e = (u32 *)g_RenderOrderingTables_voidPtr + otz->v;
        p->tag = *e | 0x09000000;
        *e = (u32)p;
    } while (0);
    p++;
    *(u32 *)&p->x0 = *(u32 *)&p[-1].x0;
    *(u32 *)&p->x1 = *(u32 *)&p[-1].x1;
    *(u32 *)&p->x2 = *(u32 *)&p[-1].x2;
    *(u32 *)&p->x3 = *(u32 *)&p[-1].x3;
    p->pad = 0x55555555;
    p->y0++;
    p->y1++;
    p->y2++;
    p->y3++;
    do {
        u32 *e = (u32 *)g_RenderOrderingTables_voidPtr + otz->v;
        p->tag = *e | 0x09000000;
        *e = (u32)p;
    } while (0);
    p++;
    SetDrawMode(p, 0, 1, 0x75, 0);
    do {
        u32 *e = (u32 *)g_RenderOrderingTables_voidPtr + otz->v;
        p->tag = *e | 0x02000000;
        *e = (u32)p;
    } while (0);
    p = (RG4 *)((u32 *)p + 3);
    g_UiPrimitiveCursor = p;
}

#define W_211f(p, o) (*(u32 *)((u8 *)(p) + (o)))
typedef struct { u8 v[6][4]; } Tab64;
extern Tab64 D_801091F8;
void func_80113068(u8 *a)
{
    Tab64 t = D_801091F8;
    u32 r, h;

    switch (a[4]) {
    case 0:
        a[4] = 1;
        a[6] = 0xA;
        a[5] = 0;
        a[7] = 0;
        *(s16 *)(a + 0x32) = -0xC8;
    case 1:
    case 2:
        if (a[4] == 1) {
            r = rand() & 0x3F;
            h = r >> 1;
            switch (a[5]) {
            case 0:
                if (--a[6] == 0xFF) {
                    a[5] = 1;
                    a[6] = 0xA;
                }
                break;
            case 1:
                if (--a[6] == 0xFF) {
                    a[4] = 2;
                }
                break;
            }
            W_211f(a, 0x60) = h + 0x200;
            W_211f(a, 0x64) = r + 0x300;
            W_211f(a, 0x68) = r + 0x300;
            W_211f(a, 0x6C) = h + 0x200;
        } else {
            W_211f(a, 0x60) -= W_211f(a, 0x60) >> 2;
            W_211f(a, 0x64) -= W_211f(a, 0x64) >> 2;
            W_211f(a, 0x68) -= W_211f(a, 0x68) >> 2;
            W_211f(a, 0x6C) -= W_211f(a, 0x6C) >> 2;
            if (W_211f(a, 0x6C) < 9) {
                a[4] = 3;
            }
            if (++a[7] >= 6) {
                a[7] = 0;
            }
        }
        W_211f(a, 0x50) = (W_211f(a, 0x60) * t.v[a[7]][0]) >> 4;
        W_211f(a, 0x54) = (W_211f(a, 0x64) * t.v[a[7]][1]) >> 4;
        W_211f(a, 0x58) = (W_211f(a, 0x68) * t.v[a[7]][2]) >> 4;
        W_211f(a, 0x5C) = (W_211f(a, 0x6C) * t.v[a[7]][3]) >> 4;
        a[1] = 1;
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

extern s16 D_80129854[];
extern s32 D_80129954[];
void func_80113330(void)
{
    s16 *p = D_80129854;
    s32 *c = D_80129954;
    u32 seed = 0xEDCBA987;
    s32 pad[2];
    s32 i;
    s32 r, a, b, col, y, x, z;

    for (i = 0; i < 0x20; i++) {
        {
            s32 rs_t = (seed & 0xFF) + 0x40;
            r = rs_t;
        }
        seed = seed * 0x7D2B89DD + 1;
        a = seed;
        seed = seed * 0x7D2B89DD + 1;
        b = seed;
        seed = seed * 0x7D2B89DD + 1;
        col = (seed & 0x3F) + 0xC0;
        *c = col | (col << 8);
        seed = seed * 0x7D2B89DD + 1;
        y = (rsin(a) * r) >> 12;
        r = (rcos(a) * r) >> 12;
        x = (rsin(b) * r) >> 12;
        z = (rcos(b) * r) >> 12;
        c++;
        p[0] = x;
        p[1] = y;
        p[2] = z;
        p += 4;
    }
}

#define UW(p, o) (*(u32 *)((u8 *)(p) + (o)))
void func_8011348C(u8 *a)
{
    switch (a[4]) {
    case 0:
        a[4] = 1;
        a[5] = 0;
        a[6] = 0;
        W(a, 0x54) = rand() >> 9;
        W(a, 0x58) = rand() >> 9;
        W(a, 0x5C) = rand() >> 9;
    case 1:
    case 2:
        if (a[4] == 1) {
            if ((s8)a[6] >= 0) {
                a[6] += 0x10;
            }
            a[5] += (0x60 - a[5]) >> 4;
            if (a[5] >= 0x40) {
                a[4] = 2;
            }
        } else {
            a[5] += (0x60 - a[5]) >> 4;
            a[6] -= 5;
            if (a[6] < 0xA) {
                a[4] = 3;
                break;
            }
        }
        a[1] = 1;
        H(a, 0x48) += U(a, 0x54);
        H(a, 0x4A) += U(a, 0x58);
        H(a, 0x4C) += U(a, 0x5C);
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

typedef struct { s16 m[3][3]; s32 t[3]; } Mat;
typedef struct { u8 pad[0x3C]; s32 x, y, z; } CamT;
extern Mat g_ScratchMatrix0_Mat_2;
extern Mat g_ViewMatrix;
extern s32 D_1F800014[];
extern CamT g_Camera_CamT;
extern s32 D_1F800080_s32;
extern u32 *g_UiPrimitiveCursor_u32Ptr_2;
extern u32 *g_RenderOrderingTables;
extern u32 D_80129954_u32Array[];
#define gte_SetRotMatrix(r0) __asm__ volatile("lw	$12, 0( %0 );" "lw	$13, 4( %0 );" "ctc2	$12, $0;" "ctc2	$13, $1;" "lw	$12, 8( %0 );" "lw	$13, 12( %0 );" "lw	$14, 16( %0 );" "ctc2	$12, $2;" "ctc2	$13, $3;" "ctc2	$14, $4" : : "r"(r0) : "$12", "$13", "$14")
#define gte_SetTransMatrix(r0) __asm__ volatile("lw	$12, 20( %0 );" "lw	$13, 24( %0 );" "ctc2	$12, $5;" "lw	$14, 28( %0 );" "ctc2	$13, $6;" "ctc2	$14, $7" : : "r"(r0) : "$12", "$13", "$14")
void func_801135EC(u8 *a)
{
    s16 *v = D_80129854;
    u32 *c = D_80129954_u32Array;
    Mat *m = &g_ScratchMatrix0_Mat_2;
    u32 *p = g_UiPrimitiveCursor_u32Ptr_2;
    s32 *sz = &D_1F800080_s32;
    s32 *flg;
    s32 pad[2];
    s32 s[4];
    s32 n;
    u32 *ot;

    s[0] = s[1] = s[2] = a[5] << 6;
    flg = sz;
    RotMatrix_gte(a + 0x48, m);
    ScaleMatrix(m, s);
    gte_MulMatrix0(&g_ViewMatrix, &g_ScratchMatrix0_Mat_2, &g_ScratchMatrix0_Mat_2);
    gte_ldv0(a + 0x2C);
    gte_rtv0();
    gte_stlvnl(D_1F800014);
    m->t[0] += g_Camera_CamT.x;
    m->t[1] += g_Camera_CamT.y;
    m->t[2] += g_Camera_CamT.z;
    gte_SetRotMatrix(m);
    gte_SetTransMatrix(m);
    n = a[6] >> 2;
    while (n > 0) {
        gte_ldv0(v);
        gte_rtps();
        gte_stflg(flg);
        if (*flg >= 0) {
            gte_stsz(sz);
            if (*sz > 0) {
                *sz >>= 2;
                if (*sz < 4) {
                    *sz = 4;
                }
                *sz = (*sz >> (*sz >> 10)) + ((*sz >> 10) << 9);
                if ((u32)(*sz - 4) >= 0x7FC) {
                    do {
                        *sz = -1;
                    } while (0);
                }
                gte_stsxy(p + 2);
                p[1] = *c | 0x6A000000;
                do {
                    ot = &g_RenderOrderingTables[*sz];
                } while (0);
                do {
                    p[0] = *ot | 0x02000000;
                } while (0);
                *ot = (u32)p;
                p += 3;
            }
        }
        n--;
        v += 4;
        c++;
    }
    g_UiPrimitiveCursor_u32Ptr_2 = p;
}

void func_8011394C(u8 *a)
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
        H(a, 0x48) = 0;
        H(a, 0x4E) = 0;
        a[5] = 0;
        a[6] = 0xE;
        a[7] = 0;
    case 1:
        if (H(a, 0x48) < 0x400) {
            H(a, 0x4E) += 0x199;
            a[5] += 10;
            a[6] += 10;
            H(a, 0x48) += 0x66;
        } else {
            H(a, 0x48) += 0x28;
        }
        if (H(a, 0x48) >= 0x800) {
            H(a, 0x48) = 0;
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
                    if (H(a, 0x48) < 0x400) {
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

#define gte_ldfcdir(r0, r1, r2) __asm__ volatile("ctc2	%0, $21;" "ctc2	%1, $22;" "ctc2	%2, $23" : : "r"(r0), "r"(r1), "r"(r2))
#define gte_ldv0m(p) __asm__ volatile("lwc2	$0, %0;" "lwc2	$1, %1" : : "m"(((s32 *)(p))[0]), "m"(((s32 *)(p))[1]))
extern s32 D_1F800084_s32Array[];
extern s32 D_1F800090[];
extern u8 D_801207CC[];
extern u8 D_80120784[];
extern u8 D_8012086C[];
void func_80113B78(u8 *a)
{
    s32 s;
    u8 *b = a;
    s32 *p = D_1F800084_s32Array;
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
        func_8002847C(D_801207CC, D_8012086C[b[5] >> 1], 0);
        func_8002847C(D_80120784, D_8012086C[b[6] >> 1], 0);
    }
}

typedef struct { u8 *v[6]; } PtrTab6;
typedef struct { u8 b[8][4]; } ByteTab8;
extern PtrTab6 D_80109210;
extern ByteTab8 D_80109228;
extern u8 D_80120760[];
void func_80113C8C(u8 *a)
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
    p = D_80109210;
    t = D_80109228;
    pp = p.v;
    tt = t.b;
    gte_ldfcdir(0, 0, 0);
    *d = 0;
    if (a[7] < 12) {
        func_80031AC4(a + 0x2C, tt, a + 0x48);
        f_DrawPackedGouraudQuadStream(p.v[a[7] >> 1], 0, 0, 0);
    }
    if (q[7] < 16) {
        e = tt[q[7] >> 1];
        func_80031AC4(q + 0x2C, e, q + 0x48);
        f_DrawPackedGouraudQuadStream(D_80120760, e[3], 0, 0);
    }
}

extern S8 D_801299D4[];
void func_80113E38(u8 *a)
{
    u8 *t = D_1F80024C_u8Ptr;
    s32 i;
    H(a, 0x2C) = H(t, 0x2E);
    H(a, 0x2E) = H(t, 0x32);
    H(a, 0x30) = H(t, 0x36);
    switch (a[4]) {
    case 0:
        for (i = 0; i < 0x20; i++) {
            D_801299D4[i].a = H(a, 0x2C);
            D_801299D4[i].b = H(a, 0x2E);
            D_801299D4[i].c = H(a, 0x30);
            D_801299D4[i].d = 0;
        }
        a[4] = 1;
        a[5] = 0;
    case 1:
        if (D_1F800250 == 0) {
            a[4] = 2;
        }
        for (i = 0x1F; i > 0; i--) {
            D_801299D4[i].a = D_801299D4[i - 1].a;
            D_801299D4[i].b = D_801299D4[i - 1].b;
            D_801299D4[i].c = D_801299D4[i - 1].c;
            D_801299D4[i].d = D_801299D4[i - 1].d;
        }
        D_801299D4[0].a = H(a, 0x2C);
        D_801299D4[0].b = H(a, 0x2E);
        D_801299D4[0].c = H(a, 0x30);
        D_801299D4[0].d = 1;
        a[1] = 1;
        a[5] += (0xFF - a[5]) >> 3;
        break;
    case 2:
        a[1] = 1;
        a[5] >>= 1;
        if (a[5] <= 0x10) {
            a[4] = 3;
        }
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

extern s32 D_801297B4[];
extern u8 D_80129834[];
void func_80113FDC(u8 *a)
{
    s32 i;
    s32 c, g, b;
    for (i = 0; i < 0x20; i++) {
        c = ((0x20 - i) * a[5]) / 32 + 1;
        g = c - (c >> 4);
        b = c - (c >> 3);
        if (D_801299D4[i].d == 0) {
            D_801297B4[i] = 0;
            if (i != 0) {
                D_801297B4[i - 1] = 0;
            }
            if (i != 0x1F) {
                D_801297B4[i + 1] = 0;
            }
            break;
        }
        if (i < 2) {
            D_801297B4[i] = 0;
            D_80129834[i] = 0x10;
        } else {
            D_801297B4[i] = (b << 16) | (g << 8) | c;
            D_80129834[i] = 0x21 - i;
        }
    }
    func_80029664(D_801299D4, i, D_801297B4, D_80129834);
}

extern u8 D_80120880[];
typedef struct { u8 pad[0x48]; s16 r[3]; } RotAct;
void func_801140F4(u8 *a)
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
            *(u8 **)(a + 0x34) = D_80120880;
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
AreaPolyFT4 *func_80114288(AreaPolyFT4 *p, s32 x, s32 y, s32 w, s32 h, s16 c, s16 cy) {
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

#define UH(p, o) (*(u16 *)((u8 *)(p) + (o)))
extern u8 *D_801208B4[];
#define gte_ldv0(r0) __asm__ volatile("lwc2	$0, 0( %0 );" "lwc2	$1, 4( %0 )" : : "r"(r0))
void func_801143C4(u8 *a)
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
        pp = func_80114288(pp, (s16)ax, (s16)ay, 12, 12, (s16)(acc + 0x30), 6);
        ax = ((dx * 3) >> 3) + sxy.x;
        ay = ((dy * 3) >> 3) + sxy.y;
        pp = func_80114288(pp, (s16)ax, (s16)ay, 0x20, 0x20, (s16)(acc + 0x30), 6);
        ax = ((dx * 3) >> 1) + sxy.x;
        ay = ((dy * 3) >> 1) + sxy.y;
        pp = func_80114288(pp, (s16)ax, (s16)ay, 0x30, 0x30, (s16)(acc + 0x28), 7);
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
    *p88 = (u32)(xx << 1) >> 8;
    *p84 = (u32)(yy << 1) >> 8;
    }
    r = rand();
    t = W(a, 0x34);
    *d = (r & 0x3FF) + 0x400;
    W(a, 0x38) = func_800328BC(a, t);
    c = a;
    q84 = p84;
    q88 = p88;
    gte_ldfcdir(0, 0, 0x3FC);
    f_SetEffectProjectionTransform(6);
    kb = g_FrameCounter << 5;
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
            s32 rr = H(c, 0x4E);
            s32 tt = (cs * rr) >> 12;
            w[1] = (sn * rr) >> 12;
            w[0] = (s2 * tt) >> 12;
            w[2] = (c2 * tt) >> 12;
            }
            w[0] += UH(c, 0x2C);
            w[1] += UH(c, 0x2E);
            w[2] += UH(c, 0x30);
            z = 0x1000 - (W(c, 0x50) << 4);
            gte_ldv0(w);
            if (f_ProjectEffectPointToScreenAndDepth(0) == 0) {
                *q88 = *q84 = *q84 >> 2;
                *d = z + (rand() & 0x7FF);
                f_DrawProjectedSpriteDefinitionStream(D_801208B4, D_801208B4[-1]);
            }
        }
    }
}

extern u8 g_ActorPool0FreeCount;
#define H(p, o) (*(s16 *)((u8 *)(p) + (o)))
void func_801148E0(u8 *a)
{
    u8 *t = D_1F80024C_u8Ptr;
    u32 y;
    switch (a[4]) {
    case 0:
        a[4] = 1;
    case 1:
        if (D_1F800250 == 0) {
            a[4] = 2;
        }
        H(a, 0x2C) = H(t, 0x2E);
        H(a, 0x2E) = H(t, 0x32);
        y = g_ActorPool0FreeCount;
        H(a, 0x30) = H(t, 0x36);
        if (y >= 0x10) {
            f_SpawnTransientEffectAtShortPosition(0x1006, a + 0x2C, 0);
        }
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void func_801149AC(u8 *a)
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
extern u8 D_8012092E;
extern u8 D_80120930;
extern u8 D_80120938;
extern u8 D_8012093A;
u32 *func_80114A5C(u32 *f, u32 *ot, s32 n)
{
    s32 sa[6];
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
                    switch (mode & 3) {
                    case 1:
                        T2_stsz1(&sa[0]);
                        T2_stsz2(&sa[1]);
                        T2_stsz3(&sa[2]);
                        if (sa[0] > sa[1]) {
                            b = sa[2];
                            if (b < sa[0]) {
                                b = sa[0];
                            }
                            *otz = b >> 2;
                        } else {
                            b = sa[2];
                            if (b < sa[1]) {
                                b = sa[1];
                            }
                            *otz = b >> 2;
                        }
                        break;
                    case 2:
                        T2_stsz1(&sa[3]);
                        T2_stsz2(&sa[4]);
                        T2_stsz3(&sa[5]);
                        if (sa[3] < sa[4]) {
                            b = sa[5];
                            if (sa[3] < b) {
                                b = sa[3];
                            }
                            *otz = b >> 2;
                        } else {
                            b = sa[5];
                            if (sa[4] < b) {
                                b = sa[4];
                            }
                            *otz = b >> 2;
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
                        p->uv2 = ((u16 *)f)[17];
                        if (mode & 4) {
                            ((u8 *)&p->uv0)[0] += D_8012092E;
                            ((u8 *)&p->uv1)[0] += D_8012092E;
                            ((u8 *)&p->uv2)[0] += D_8012092E;
                            ((u8 *)&p->uv0)[1] += D_80120930;
                            ((u8 *)&p->uv1)[1] += D_80120930;
                            ((u8 *)&p->uv2)[1] += D_80120930;
                            *otz = 0x7FB;
                        } else if (mode & 8) {
                            ((u8 *)&p->uv0)[0] += D_80120938;
                            ((u8 *)&p->uv1)[0] += D_80120938;
                            ((u8 *)&p->uv2)[0] += D_80120938;
                            ((u8 *)&p->uv0)[1] += D_8012093A;
                            ((u8 *)&p->uv1)[1] += D_8012093A;
                            ((u8 *)&p->uv2)[1] += D_8012093A;
                            *otz = 0x7FD;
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
u32 *func_80114E70(u32 *f, u32 *ot, s32 n)
{
    s32 sa[4];
    s32 sb[4];
    s32 *otz = (s32 *)0x1F800004;
    T2PolyGT4 *p = g_UiPrimitiveCursor;
    s32 *flg = (s32 *)0x1F800000;
    u32 c;
    u32 mode;
    s32 a, a2, b, v, e;
    u32 *o;
    u32 c_f;

    while (n-- != 0) {
        T2_ldv3p(f);
        c = f[0];
        p->rgb0 = c & 0xFFF0F0F0;
        T2_rtpt();
        p->rgb1 = (c << 4) & 0xF0F0F0;
        c_f = f[1];
        T2_stflg(flg);
        if (*flg >= 0) {
            T2_nclip();
            p->uv0 = f[2];
            T2_stopz(flg);
            if (*flg > 0) {
                T2_stsxy3_gt4(p);
                T2_ldv1p(f);
                p->rgb2 = c_f & 0xF0F0F0;
                T2_rtps();
                p->rgb3 = (c_f << 4) & 0xF0F0F0;
                p->uv1 = f[3];
                T2_stflg(flg);
                if (*flg >= 0) {
                    T2_stsxy(&p->x3);
                    if ((p->x0 < 320 || p->x1 < 320 || p->x2 < 320 || p->x3 < 320) &&
                        (p->y0 < 240 || p->y1 < 240 || p->y2 < 240 || p->y3 < 240)) {
                        mode = c_f >> 24;
                        switch (mode & 3) {
                        case 1:
                            T2_stsz0(&sa[0]);
                            T2_stsz1(&sa[1]);
                            T2_stsz2(&sa[2]);
                            T2_stsz3(&sa[3]);
                            a = sa[1];
                            if (a < sa[0]) {
                                a = sa[0];
                            }
                            b = sa[3];
                            if (b < sa[2]) {
                                b = sa[2];
                            }
                            if (b < a) {
                                b = a;
                            }
                            *otz = b >> 2;
                            break;
                        case 2:
                            T2_stsz0(&sb[0]);
                            T2_stsz1(&sb[1]);
                            T2_stsz2(&sb[2]);
                            T2_stsz3(&sb[3]);
                            a2 = sb[1];
                            if (sb[0] < a2) {
                                a2 = sb[0];
                            }
                            b = sb[3];
                            if (sb[2] < b) {
                                b = sb[2];
                            }
                            if (a2 < b) {
                                b = a2;
                            }
                            *otz = b >> 2;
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
                            v = f[4];
                            p->uv2 = v;
                            p->uv3 = (u32)v >> 16;
                            if (mode & 4) {
                                ((u8 *)&p->uv0)[0] += D_8012092E;
                                ((u8 *)&p->uv1)[0] += D_8012092E;
                                ((u8 *)&p->uv2)[0] += D_8012092E;
                                ((u8 *)&p->uv3)[0] += D_8012092E;
                                ((u8 *)&p->uv0)[1] += D_80120930;
                                ((u8 *)&p->uv1)[1] += D_80120930;
                                ((u8 *)&p->uv2)[1] += D_80120930;
                                ((u8 *)&p->uv3)[1] += D_80120930;
                                *otz = 0x7FB;
                            } else if (mode & 8) {
                                ((u8 *)&p->uv0)[0] += D_80120938;
                                ((u8 *)&p->uv1)[0] += D_80120938;
                                ((u8 *)&p->uv2)[0] += D_80120938;
                                ((u8 *)&p->uv3)[0] += D_80120938;
                                ((u8 *)&p->uv0)[1] += D_8012093A;
                                ((u8 *)&p->uv1)[1] += D_8012093A;
                                ((u8 *)&p->uv2)[1] += D_8012093A;
                                ((u8 *)&p->uv3)[1] += D_8012093A;
                                *otz = 0x7FD;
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

typedef struct { s16 x, y, w, h; } T2Rect;
extern s16 D_80120928;
extern s16 D_8012092A;
extern s16 D_80120932;
extern s16 D_80120934;
#define TWA(INIT, p, r, X, Y, W, H) do { INIT; (r).x = (X); (r).y = (Y); (r).w = (W); (r).h = (H); (p)[3] = 2; *(u32 *)((p) + 4) = 0xE2000000 | (((u8)(r).y >> 3) << 15) | (((u8)(r).x >> 3) << 10) | ((((-(r).h) & 0xFF) >> 3) << 5) | (((-(r).w) & 0xFF) >> 3); *(u32 *)((p) + 8) = 0; } while (0)
#define TWB(INIT, p, r, X, Y, W, H) do { INIT; (r).w = (W); (r).h = (H); (r).x = (X); (r).y = (Y); (p)[3] = 2; *(u32 *)((p) + 4) = 0xE2000000 | (((u8)(r).y >> 3) << 15) | (((u8)(r).x >> 3) << 10) | ((((-(r).h) & 0xFF) >> 3) << 5) | (((-(r).w) & 0xFF) >> 3); *(u32 *)((p) + 8) = 0; } while (0)
#define T2_Link(p, k, c)                                                                                                   do {                                                                                                                       u32 *o_ = g_RenderOrderingTables;                                                                                                  *(u32 *)(p) = o_[k] | (c);                                                                                             o_[k] = (u32)(p);                                                                                                  } while (0)
void func_80115364(u8 *a)
{
    T2Rect r;
    u8 *p;
    u16 *i;
    u16 *end;
    u32 *ot;
    u32 *tbl;
    u32 *e;
    u32 w;
    s16 v;
    u8 *p_f;

    if (a[6] != 0) {
        TWA(p = g_UiPrimitiveCursor, p, r, 0, 0, 0, 0);
        do { T2_Link(p, 0x7FB, 0x02000000); } while (0);
        p += 0xC;
        TWA(, p, r, 0, 0, 0, 0);
        T2_Link(p, 0x7FD, 0x02000000);
        p += 0xC;
        i = (u16 *)(a + 0x10);
        g_UiPrimitiveCursor = p;
        ot = g_RenderOrderingTables;
        tbl = *(u32 **)(a + 0xC);
        end = (u16 *)(a + 0x10 + a[6] * 2);
        gte_SetRotMatrix(&g_ViewMatrix);
        gte_SetTransMatrix(&g_ViewMatrix);
        for (; i < end; i++) {
            e = tbl + *i;
            w = *e;
            e = func_80114A5C(e + 1, ot, w & 0xFF);
            w >>= 16;
            func_80114E70(e, ot, w & 0xFF);
        }
        TWB(p_f = g_UiPrimitiveCursor, p_f, r, D_80120928, D_8012092A, 0x40, 0x40);
        do { do { T2_Link(p_f, 0x7FB, 0x02000000); } while (0); } while (0);
        TWB(p_f += 0xC, p_f, r, D_80120932, D_80120934, 0x40, 0x40);
        T2_Link(p_f, 0x7FD, 0x02000000);
        p_f += 0xC;
        g_UiPrimitiveCursor = p_f;
        if ((D_80120928 += 0x40) >= 0xC0) {
            D_80120928 -= 0xC0;
            if ((D_8012092A += 0x40) >= 0xC0) {
                D_8012092A -= 0xC0;
            }
        }
        *(u16 *)&D_8012092E = (*(u16 *)&D_8012092E - 2) & 0x3F;
        *(u16 *)&D_80120930 &= 0x3F;
        if (g_FrameCounter & 1) {
            if ((D_80120932 += 0x40) >= 0xC0) {
                D_80120932 -= 0xC0;
                if ((D_80120934 += 0x40) >= 0xC0) {
                    D_80120934 -= 0xC0;
                }
            }
            *(u16 *)&D_80120938 = (*(u16 *)&D_80120938 - 1) & 0x3F;
            *(u16 *)&D_8012093A &= 0x3F;
        }
    }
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
u32 *func_801157CC(u32 *f, u32 *ot, s32 n)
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
u32 *func_80115A70(u32 *f, u32 *ot, s32 n)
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
        p->rgb1 = (c << 4) & 0xF0F0F0;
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
                        p->uv1 = f[3];
                        mode = c >> 24;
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

void func_80115DA4(u32 *p, void *b)
{
    u32 lo = *p;
    u32 packed;

    packed = lo;
    lo = packed & 0xFFFF;
    p += 4;
    func_80115A70(func_801157CC(p, b, lo), b, packed >> 16);
}

extern s32 D_800A3F90;
extern s32 D_800A3F94;
void func_80115FF4();
void func_80115DEC(u8 *a)
{
    s32 v[6];
    u8 *c = g_Camera_u8Array;
    s32 ang;
    u16 t;

    D_800A3F90 = 0x7D00;
    t = *(u16 *)(c + 0x22);
    D_800A3F94 = 0x25E;
    ang = (-(s16)t - D_800A3F94) & 0xFFF;
    v[0] = *(s16 *)(c + 2);
    v[1] = *(s16 *)(c + 0xA);
    v[2] = v[0] + ((rsin(ang) * D_800A3F90) >> 12);
    v[3] = v[1] + ((rcos(ang) * D_800A3F90) >> 12);
    ang = (D_800A3F94 - *(s16 *)(c + 0x22)) & 0xFFF;
    v[4] = v[0] + ((rsin(ang) * D_800A3F90) >> 12);
    v[5] = v[1] + ((rcos(ang) * D_800A3F90) >> 12);
    v[0] /= 640;
    v[1] /= 640;
    v[2] /= 640;
    v[3] /= 640;
    v[4] /= 640;
    v[5] /= 640;
    a[6] = 0;
    func_80115FF4(a, &v[0], &v[2], &v[4]);
}

typedef struct {
    s32 vx, vy;
} T2Pt32;
extern s32 g_FileTable[];
typedef struct { u8 pad0[0x10]; s16 list[1]; } TriGrid;
#define TRI_ROW(L, R, N)                                                 \
    {                                                                    \
        s32 xe = (R) >> 16;                                              \
        s32 xs = (L) >> 16;                                              \
        s32 x;                                                           \
        if (y >= 0 && y < *(s16 *)(g + 0xA)) {                          \
            s16 *cell;                                                   \
            if (xe >= *(s16 *)(g + 8)) {                                 \
                xe = *(s16 *)(g + 8) - 1;                                \
            }                                                            \
            x = xs;                                                      \
            if (x < 0) {                                                 \
                x = 0;                                                   \
            }                                                            \
            cell = (s16 *)g_FileTable[8];                                 \
            cell += 2;                                                   \
            cell += x * *(s16 *)(g + 0xA) + y;                           \
            while (x <= xe) {                                            \
                if (*cell != -1) {                                       \
                    u8 n = g[6];                                         \
                    if (n < 0xFE) {                                      \
                        g[6] = n + 1;                                    \
                        ((TriGrid *)g)->list[n] = *cell;                  \
                    }                                                    \
                }                                                        \
                x++;                                                     \
                cell += *(s16 *)(g + 0xA);                               \
            }                                                            \
        }                                                                \
    }
void func_80115FF4(u8 *g, T2Pt32 *p0, T2Pt32 *p1, T2Pt32 *p2)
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
void func_80116534(u8 *a)
{
    u16 *p = g_FileTableEntry8;
    u16 t;

    *(u16 **)(a + 0xC) = p;
    *(u16 *)(a + 8) = p[0];
    t = p[1];
    a[7] = 0;
    *(u16 *)(a + 0xA) = t;
}

extern u8 *g_FileTableEntry11;
extern s16 g_CameraYaw_s16;
extern s16 D_1F8000F0_s16;
void func_80116560(u8 *a)
{
    s32 pad;
    u8 *p = g_FileTableEntry11;
    s32 x, y;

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
            s32 h = 0x8E8;
            u16 l1;
            u16 l0;
            h = (a[0x11] * h) / 144;
            l1 = *(u16 *)(p + 0xE);
            l0 = *(u16 *)(p + 0x10);
            {
                u8 *b0 = p + 0x14;
                u8 *b1;
                u8 *b2;
                *(u8 **)(a + 0x18) = b0;
                *(u16 *)(a + 0x2C) = 0x280;
                *(u16 *)(a + 0x30) = 0x280;
                b1 = b0 + l0;
                b2 = b1 + l1;
                *(s16 *)(a + 0x2E) = 0x8E8;
                a[0x38] = 1;
                *(u8 **)(a + 0x1C) = b2;
                *(u8 **)(a + 0x14) = b1;
                *(u8 **)(a + 0x34) = *(u8 **)(a + 0x1C);
            }
            *(u16 *)(a + 0x32) = h;
        }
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
        y = ((D_1F8000F0_s16 * *(u16 *)(a + 0x2E)) >> 12) + a[0x11] * 8;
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
    u32 xy;
    u16 uv;
    u16 clut;
} T2Sprt16;
extern T2Sprt16 *g_UiPrimitiveCursor_T2Sprt16Ptr;
void func_80116778(u8 *a)
{
    s32 w2 = a[0x10] * 2;
    s32 size = w2 * a[0x11];
    u16 sx = U(a, 0x28);
    u16 sy = U(a, 0x2A);
    s16 x0 = sx - 160;
    s16 y0 = sy - 120;
    s16 row, col, x, y, c;
    T2Sprt16 *p, *start, *last, *q;
    u16 t;
    u16 k;
    s32 yy;

    last = NULL;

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
    p = g_UiPrimitiveCursor_T2Sprt16Ptr;
    start = p;
    for (y = y0; y < y0 + 0x100; y += 16) {
        c = col;
        yy = (y & 0xFFF0) + (s16)sy;
        for (x = x0; x < x0 + 0x160;) {
            t = *(u16 *)(*(u8 **)(a + 0x14) + (row + c));
            c += 2;
            last = p;
            if (c >= w2) {
                c = 0;
            }
            p->xy = (((x & 0xFFF0) + (s16)sx) & 0xFFFF) | (yy << 16);
            p->uv = ((t << 4) & 0xF0) | ((t & 0xF0) << 8);
            k = U(a, 6);
            p->rgbc = 0x7D808080;
            ((u8 *)p)[3] = 3;
            ((u8 *)p)[7] = 0x7C;
            p->clut = k + ((t & 0xF00) >> 2);
            p++;
            x += 16;
            last->tag = (u32)p | 0x03000000;
        }
        row += w2;
        if (row >= size) {
            row -= size;
        }
    }
    last->tag = (last->tag & 0xFF000000) | g_RenderOrderingTables[0x7FF];
    SetDrawMode(p, 0, 0, U(a, 4), 0);
    p->tag = (u32)start | 0x02000000;
    q = p;
    p = (T2Sprt16 *)((u32 *)p + 3);
    *(T2Sprt16 **)&g_RenderOrderingTables[0x7FF] = q;
    g_UiPrimitiveCursor_T2Sprt16Ptr = p;
}

typedef struct { u16 x, y, z; } V3_6ABC;
typedef struct { s16 a, b, c, d; } E_6ABC;
extern E_6ABC D_8012097C[];
void func_80116ABC(u8 *a) {
    V3_6ABC cur;
    V3_6ABC p0;
    V3_6ABC p1;
    s32 ang = 0;
    s32 i = 0;
    s32 acc2 = 0;
    s32 acc1 = 0;
    E_6ABC *e = &D_8012097C[a[3]];
    s32 y = H(a, 0x32);
    s32 x = H(a, 0x2E);
    s32 eb = e->b;
    s32 ea = e->a;
    s32 ec = e->c;
    s32 dy, d1, d2;
    cur.z = 0x1751;
    eb += 0x5E;
    dy = y - eb;
    d1 = x - ea;
    d2 = x - ec;
    for (; i < 4; i++) {
        cur.y = e->b + ((rsin(ang) * dy) >> 12);
        cur.x = e->a + acc1 / 4;
        if (i != 0) {
            func_80112D10(&cur, &p0);
        }
        p0.x = cur.x;
        p0.y = cur.y;
        p0.z = cur.z;
        cur.x = e->c + acc2 / 4;
        if (i != 0) {
            func_80112D10(&cur, &p1);
        }
        ang += 0x100;
        acc2 += d2;
        acc1 += d1;
        p1.x = cur.x;
        p1.y = cur.y;
        p1.z = cur.z;
    }
    func_80112D10(&p1, &p0);
}

typedef struct { u8 pad[0xC0]; u8 *parts[4]; } NA;
typedef struct { s16 v[4]; } T8;
extern s16 g_FreeModelPartCount;
extern T8 D_8012093C[];
extern T8 D_8012095C[];
void func_80116C2C(u8 *b)
{
    NA *a = (NA *)b;
    s16 *q = (s16 *)(b + 0x60);
    s32 i;
    u8 *s;

    switch (b[4]) {
    case 0:
        if (g_FreeModelPartCount < 4) {
            b[4] = 3;
            break;
        }
        b[8] = 4;
        b[9] = 4;
        H(b, 0x80) = 0x1E;
        H(b, 0x82) = 0x3C;
        H(b, 0x84) = 0x32;
        H(b, 0x86) = 0x64;
        b[0xD] = 0;
        b[0xB] = 0;
        b[0] = 1;
        b[4]++;
        for (i = 0; i < b[8]; i++) {
            s = f_AllocateActorModelPart();
            a->parts[i] = s;
            *(s16 *)(s + 6) = -1;
            *(s16 *)(a->parts[i] + 0) = D_8012093C[i].v[0];
            *(s16 *)(a->parts[i] + 2) = D_8012093C[i].v[1];
            *(s16 *)(a->parts[i] + 4) = D_8012093C[i].v[2];
            *(s32 *)(a->parts[i] + 8) = 0;
            *(s32 *)(a->parts[i] + 0xC) = 0;
            f_SetActorPartModel(a->parts[i], 0xC, D_8012093C[i].v[3]);
        }
        H(b, 0x54) = 0;
        H(b, 0x56) = 0;
        H(b, 0x58) = 0;
        b[0x29] = 0;
        H(b, 0x2E) = D_8012095C[b[3]].v[0];
        H(b, 0x32) = D_8012095C[b[3]].v[1];
        H(b, 0x36) = D_8012095C[b[3]].v[2];
        q[0] = H(b, 0x32);
        break;
    case 1:
        func_801175B8(b);
        f_MarkAndQueueActorForRenderByClass(b);
        if (b[1] != 0) {
            func_80116E5C(b);
            f_UpdateActorUnscaledModelTransforms(b);
            func_80116ABC(b);
        }
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(b);
        break;
    }
}

typedef struct { s16 x0, x1, z0, z1; } Box6E5C;
#define P(p, o) (*(u8 **)((u8 *)(p) + (o)))
extern Box6E5C D_8012096C[];
static inline void Decay6E5C(s16 *q)
{
    if (q[1] > 0) {
        q[2] += 0x88;
        if (--q[1] > 0) {
            return;
        }
    }
    q[1] = 0;
}
static inline void Wave6E5C(u8 *a)
{
    s16 *q = (s16 *)(a + 0x60);

    H(a, 0x32) = H(a, 0x60) + ((rsin(q[2]) * q[1]) >> 12);
}
static inline void Parts6E5C(u8 *a, s16 v)
{
    s16 t;

    H(P(a, 0xC0), 0xC) = v;
    H(P(a, 0xC4), 0xC) = v;
    t = -(v * 3) >> 1;
    H(P(a, 0xC8), 0xC) = t;
    H(P(a, 0xCC), 0xC) = t;
}
void func_80116E5C(u8 *a)
{
    u8 *b;
    s16 *p;
    Box6E5C *r;

    p = (s16 *)(a + 0x60);
    b = g_Tomba;
    switch (a[5]) {
    case 0:
        if (a[0x29] != 0) {
            goto c2;
        }
        {
            s16 *q = (s16 *)(a + 0x60);

            Decay6E5C(q);
            Wave6E5C(a);
            if (q[1] == 0) {
                a[5] = 1;
                a[6] = 0;
                H(a, 0x42) = 0x400;
            }
        }
        break;
    case 1:
        if (a[0x29] != 0) {
            goto c2;
        }
        if (a[0x2B] != 0) {
            if (g_TombaX_s16_2 < H(a, 0x2E)) {
                H(a, 0x44) = -0x200;
            } else {
                H(a, 0x44) = 0x200;
            }
            a[5] = 8;
            a[0x29] = 0;
        } else {
            p[2] += 0x33;
            p[1] = (u32)rcos(H(a, 0x42)) >> 7;
            H(a, 0x42) += 0x22 + (rand() >> 9);
        }
        Wave6E5C(a);
        break;
    case 2:
    c2:
        p[2] = 0x200;
        H(a, 0x62) = 0x32;
        H(a, 0x42) = 0;
        a[5] = 3;
    case 3:
        Decay6E5C((s16 *)(a + 0x60));
        Wave6E5C(a);
        if (a[0x29] == 0) {
            a[5] = 7;
            break;
        }
        H(a, 0x44) = U(b, 0x44);
        if (b[0x147] != 0) {
            Parts6E5C(a, -H(b, 0x58));
        } else {
            u16 v = U(b, 0x58);
            s16 t = -(H(b, 0x58) * 3) >> 1;

            H(P(a, 0xC0), 0xC) = v;
            H(P(a, 0xC4), 0xC) = v;
            H(P(a, 0xC8), 0xC) = t;
            H(P(a, 0xCC), 0xC) = t;
        }
        if (b[0x168] >= 3) {
            a[5] = 4;
        }
        break;
    case 4:
        a[5] = 5;
    case 5:
        if (a[0x29] == 0) {
            a[5] = 7;
            break;
        }
        H(a, 0x44) = U(b, 0x44);
        r = &D_8012096C[a[3]];
        if (b[0x147] == 0) {
            H(a, 0x2E) += (rcos(H(a, 0x56)) * (b[0x168] - 2) * 6) >> 12;
            H(a, 0x36) += (rsin(H(a, 0x56)) * (b[0x168] - 2) * 6) >> 12;
            p[2] = U(b, 0x58);
        } else {
            H(a, 0x2E) -= (rcos(H(a, 0x56)) * (b[0x168] - 2) * 6) >> 12;
            H(a, 0x36) -= (rsin(H(a, 0x56)) * (b[0x168] - 2) * 6) >> 12;
            p[2] = -U(b, 0x58);
        }
        if (H(a, 0x2E) < r->x0) {
            H(a, 0x2E) = r->x0;
        } else if (H(a, 0x2E) > r->x1) {
            H(a, 0x2E) = r->x1;
        }
        if (H(a, 0x36) < r->z0) {
            H(a, 0x36) = r->z0;
        } else if (H(a, 0x36) > r->z1) {
            H(a, 0x36) = r->z1;
        }
        if (b[0x168] < 3) {
            a[5] = 3;
        }
        if (b[0x147] != 0) {
            Parts6E5C(a, -H(b, 0x58));
        } else {
            u16 v = U(b, 0x58);
            s16 t = -(H(b, 0x58) * 3) >> 1;

            H(P(a, 0xC0), 0xC) = v;
            H(P(a, 0xC4), 0xC) = v;
            H(P(a, 0xC8), 0xC) = t;
            H(P(a, 0xCC), 0xC) = t;
        }
        {
            s16 *q = (s16 *)(a + 0x60);

            q[1] = 0x32;
        }
        Wave6E5C(a);
        break;
    case 6:
        break;
    case 7:
        a[5] = 8;
        if (b[0x147] != 0) {
            H(a, 0x44) = -H(a, 0x44);
        }
    case 8:
        Decay6E5C((s16 *)(a + 0x60));
        Wave6E5C(a);
        if (a[0x29] != 0) {
            a[5] = 2;
            a[0x2B] = 0;
            break;
        }
        {
            s16 ang;
            s16 spd;

            ang = H(P(a, 0xC0), 0xC);
            spd = H(a, 0x44);
            ang &= 0xFFF;
            if (spd > 0) {
                spd -= 10;
                if (spd < 0) {
                    spd = 0;
                }
            } else {
                spd += 10;
                if (spd > 0) {
                    spd = 0;
                }
            }
            if (ang > 0x800) {
                ang += spd;
                if (ang < 0x1000) {
                    if (spd < 0x96) {
                        spd += 0x1E;
                    }
                    goto store;
                }
            } else {
                ang += spd;
                if (ang > 0) {
                    goto dec;
                }
            }
            if (__builtin_abs(spd) < 0x5A) {
                ang = 0;
                spd = 0;
                a[5] = 0;
                a[0x2B] = 0;
            }
            goto store;
        dec:
            if (spd > -0x96) {
                spd -= 0x1E;
            }
        store:
            H(a, 0x44) = spd;
            Parts6E5C(a, ang);
        }
        break;
    }
}

void func_801175B8(void) {
}

typedef struct {
    u32 tag;
    u8 r, g, b, code;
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
typedef struct { s16 vx, vy, vz, pad; } SVec_7dd5;
extern void f_ProjectAndQueueFourVertexPrimitive();
#define B(o) (((u8 *)PP)[o])
void func_801175C0(u8 *a)
{
    SVec_7dd5 *VV = (SVec_7dd5 *)0x1F800028;
    SprFT4 *PP = (SprFT4 *)0x1F800000;
    u8 *g = g_Tomba;
    u8 *o;
    s32 h;
    s32 i;
    s32 nh;
    s32 n;
    u16 u0, u1, u2, u3;
    u16 t0, t1;

    o = *(u8 **)(a + 0xC0);
    h = H(a, 0x6C);
    h = h / 2;
    PP->code = 0x2D;
    nh = -h;
    VV[0].vx = nh;
    VV[1].vx = h;
    VV[2].vx = nh;
    VV[3].vx = h;
    PP->tpage = UH(a, 0x60);
    PP->clut = UH(a, 0x62);
    t0 = UH(a, 0x68);
    t1 = UH(a, 0x6A);
    PP->uv0 = t0;
    PP->uv1 = t1;
    B(0x1C) = B(0xC);
    B(0x24) = B(0x14);
    B(0x1D) = B(0xD) + 10;
    B(0x25) = B(0x15) + 10;
    VV[0].vy = UH(o, 0x3A);
    VV[0].vz = 0;
    VV[1].vy = UH(o, 0x3A);
    VV[1].vz = 0;
    VV[2].vy = UH(o, 0x3A) + 0x32;
    VV[2].vz = 0x14;
    VV[3].vy = UH(o, 0x3A) + 0x32;
    VV[3].vz = 0x14;
    f_ProjectAndQueueFourVertexPrimitive(PP, (void *)0x1F800028, 0);
    do {
        u0 = UH(a, 0x64);
    } while (0);
    u1 = UH(a, 0x66);
    u2 = UH(a, 0x68);
    u3 = UH(a, 0x6A);
    VV[2].vz = 0;
    VV[3].vz = 0;
    VV[0].vy = UH(o, 0x3A) - 0x50;
    VV[1].vy = UH(o, 0x3A) - 0x50;
    VV[2].vy = UH(o, 0x3A);
    VV[3].vy = UH(o, 0x3A);
    n = (u16)(UH(o, 0x3A) / 80);
    PP->uv0 = u0;
    PP->uv1 = u1;
    PP->uv2 = u2;
    PP->uv3 = u3;
    for (i = 0; i <= n + 2; i++) {
        if (H(a, 0x7E) != 0) {
            s32 r, q;
            s32 nh2;
            r = (H(a, 0x7E) * rsin(H(a, 0x7C))) >> 12;
            q = ((s16)r * rsin(((i + 1) << 11) / (n + 1))) >> 12;
            nh2 = -h;
            VV[0].vx = q + nh2;
            VV[1].vx = q + h;
            r = ((s16)r * rsin((i << 11) / (n + 1))) >> 12;
            VV[2].vx = r + nh2;
            VV[3].vx = r + h;
            if (a[0x29] != 0) {
                s32 y = *(s32 *)(o + 0x30);
                s32 py = g_TombaY;
                if (py >= y + VV[0].vy && py < y + VV[2].vy) {
                    if (!(g[0x147] & 1)) {
                        H(g, 0x152) = UH(a, 0x82) - (UH(a, 0x80) + r);
                    } else {
                        H(g, 0x152) = UH(a, 0x80) + r;
                    }
                }
            }
        }
        f_ProjectAndQueueFourVertexPrimitive(PP, VV, 0);
        VV[0].vy -= 0x50;
        VV[1].vy -= 0x50;
        VV[2].vy -= 0x50;
        VV[3].vy -= 0x50;
    }
    f_ProjectAndQueueFourVertexPrimitive(PP, VV, 0);
}

extern AreaSVec g_ScratchVectorA_AreaSVec;
extern AreaScratchD0 g_Camera;
extern AreaMatrix g_ScratchMatrix0;
void func_80117984(u8 *a) {
    g_ScratchVectorA_AreaSVec.x = M2C_FIELD(M2C_FIELD(a, u8 **, 0xC0), s16 *, 0x2C);
    g_ScratchVectorA_AreaSVec.y = M2C_FIELD(M2C_FIELD(a, u8 **, 0xC0), s16 *, 0x30);
    g_ScratchVectorA_AreaSVec.z = M2C_FIELD(M2C_FIELD(a, u8 **, 0xC0), s16 *, 0x34);
    MulMatrix0(&g_Camera.m, M2C_FIELD(a, u8 **, 0xC0) + 0x18, &g_ScratchMatrix0);
    ApplyRotMatrix(&g_ScratchVectorA_AreaSVec, g_ScratchMatrix0.t);
    g_ScratchMatrix0.t[0] += g_Camera.m.t[0];
    g_ScratchMatrix0.t[1] += g_Camera.m.t[1];
    g_ScratchMatrix0.t[2] += g_Camera.m.t[2];
    SetRotMatrix(&g_ScratchMatrix0);
    SetTransMatrix(&g_ScratchMatrix0);
    func_801175C0(a);
}

extern s16 D_80120998;
typedef struct {
    s16 f0, f2, f4, f6, f8, fA, fC, pad0E[2], f12, pad14, f16;
    u8 pad18[0x22];
    s16 f3A;
    u8 pad3C[4];
    s32 f40;
} Sub;
void func_80117A64(u8 *a)
{
    s16 t;
    a[8] = 1;
    if (g_FreeModelPartCount <= 0) {
        a[4] = 3;
        return;
    }
    t = 1;
    a[9] = t;
    a[0] = t;
    a[0xB] = 2;
    H(a, 0x60) = 0xA;
    H(a, 0x62) = 0x3FEB;
    H(a, 0x64) = -0x1C00;
    H(a, 0x66) = -0x1BF1;
    H(a, 0x68) = -0xC00;
    H(a, 0x6A) = -0xBF1;
    a[0x29] = 0;
    a[0x2B] = 0;
    a[0x5E] = 0;
    a[0xBF] = 0;
    H(a, 0x6C) = 0x50;
    H(a, 0x6E) = 0;
    H(a, 0x7C) = 0;
    H(a, 0x7E) = 0;
    H(a, 0x7A) = 0;
    a[4]++;
    *(Sub **)(a + 0xC0) = f_AllocateActorModelPart();
    (*(Sub **)(a + 0xC0))->f6 = -1;
    (*(Sub **)(a + 0xC0))->f0 = 0;
    (*(Sub **)(a + 0xC0))->f4 = 0;
    (*(Sub **)(a + 0xC0))->f8 = 0;
    (*(Sub **)(a + 0xC0))->fA = 0;
    (*(Sub **)(a + 0xC0))->fC = 0;
    (*(Sub **)(a + 0xC0))->f40 = 0;
    H(a, 0x88) = D_80120998;
    H(a, 0x8A) = (&D_80120998)[1];
    H(a, 0x8C) = (&D_80120998)[2];
    H(a, 0x54) = (&D_80120998)[3];
    H(a, 0x56) = (&D_80120998)[4];
    H(a, 0x58) = (&D_80120998)[5];
    (*(Sub **)(a + 0xC0))->f3A = (&D_80120998)[6];
    H(a, 0x80) = (&D_80120998)[7];
    H(a, 0x82) = (&D_80120998)[8];
    H(a, 0x84) = (&D_80120998)[9];
    H(a, 0x86) = (&D_80120998)[10];
    (*(Sub **)(a + 0xC0))->f2 = 0x140;
    H(a, 0x4A) = 0;
    H(a, 0x50) = 0x200;
    (*(Sub **)(a + 0xC0))->f16 = (*(Sub **)(a + 0xC0))->f3A;
    (*(Sub **)(a + 0xC0))->f12 = 0;
    t = (*(Sub **)(a + 0xC0))->f2;
    a[0x47] = 3;
    H(a, 0x78) = t;
    H(a, 0x32) -= (*(Sub **)(a + 0xC0))->f3A;
    H(a, 0x56) = -g_CameraYaw;
    f_UpdateActorUnscaledModelTransforms(a);
}

void func_80117C70(u8 *a)
{
    s32 n;
    s32 x;

    switch (a[4]) {
    case 0:
        func_80117A64(a);
        break;
    case 1:
        if (a[0x2B] != 0) {
            n = (u16)(*(u16 *)(*(u8 **)(a + 0xC0) + 0x3A) / 320);
            if (n == 0) {
                n = 1;
            } else if (n >= 5) {
                n = 4;
            }
            *(s16 *)(a + 0x7C) = 0;
            *(s16 *)(a + 0x7E) = n * 8;
        } else {
            x = (*(u16 *)(a + 0x7C) + 0x1E0) & 0xFFF;
            *(s16 *)(a + 0x7C) = x;
            if (x < 0x1E0 && *(s16 *)(a + 0x7E) != 0) {
                *(s16 *)(a + 0x7E) -= 8;
            }
        }
        switch (a[5]) {
        case 0:
            if (a[0x29] != 0) {
                a[5] = 1;
                n = (u16)(*(u16 *)(*(u8 **)(a + 0xC0) + 0x3A) / 320);
                if (n == 0) {
                    n = 1;
                } else if (n >= 5) {
                    n = 4;
                }
                *(s16 *)(a + 0x7C) = 0;
                *(s16 *)(a + 0x7E) = n * 8;
            }
            break;
        case 1:
            if (a[0x29] == 0) {
                a[5] = 0;
            }
            break;
        }
        *(s16 *)(a + 0x56) = -g_CameraYaw;
        f_UpdateActorUnscaledModelTransforms(a);
        a[1] = 1;
        f_QueueClass4ActorForRender(a);
        a[0x2B] = 0;
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void func_80117E40(void *arg0) {
    M2C_FIELD(arg0, s16 *, 0x56) = (s16) -(s16) *(u16 *)0x1F8000F2;
    f_UpdateActorUnscaledModelTransforms();
}

void func_80117E6C(u8 *a)
{
    s32 n;
    switch (a[5]) {
    case 0:
        if (a[0x29] != 0) {
            a[5] = 1;
            n = (u16)(*(u16 *)(*(u8 **)(a + 0xC0) + 0x3A) / 320);
            if (n == 0) {
                n = 1;
            } else if (n >= 5) {
                n = 4;
            }
            *(s16 *)(a + 0x7C) = 0;
            *(s16 *)(a + 0x7E) = n * 8;
        }
        break;
    case 1:
        if (a[0x29] == 0) {
            a[5] = 0;
        }
        break;
    }
}

void func_80117F08(u8 *a)
{
    s32 n;
    s32 v;
    if (a[0x2B] != 0) {
        n = (u16)(*(u16 *)(*(u8 **)(a + 0xC0) + 0x3A) / 320);
        if (n == 0) {
            n = 1;
        } else if (n >= 5) {
            n = 4;
        }
        *(s16 *)(a + 0x7C) = 0;
        *(s16 *)(a + 0x7E) = n * 8;
    } else {
        v = (*(u16 *)(a + 0x7C) + 0x1E0) & 0xFFF;
        *(s16 *)(a + 0x7C) = v;
        if (v < 0x1E0 && *(s16 *)(a + 0x7E) != 0) {
            *(s16 *)(a + 0x7E) -= 8;
        }
    }
}

extern u8 D_8011F230[];
extern u8 D_80129EC8[];
extern u8 D_801209E0[];
extern u8 g_GameplayPhase;
void func_80117FA4(u8 *a)
{
    u8 *g;
    u8 *p;
    s16 h;
    s32 k;
    u8 *g_f;
    u8 *g_s9;

    switch (a[4]) {
    case 0:
        g_s9 = g_FileTable_u8Array;
        if (f_InitializeMultiPartActorModel(a, 0xF, *(s32 *)(g_s9 + 0x54), D_8011F230) == 0) {
        *(s32 *)(a + 0x3C) = *(s32 *)(g_s9 + 0x58);
        f_InitializeActorScript(a, D_80129EC8, D_801209E0);
        a[0x70] = 2;
        a[0x7B] = 3;
        f_SetActorAnimation(a, 0xA, 0);
        H(a, 0x80) = 0x32;
        H(a, 0x82) = 0x64;
        H(a, 0x84) = 0xA0;
        H(a, 0x86) = 0x140;
        H(a, 0x2E) = 0x1DC0;
        H(a, 0x32) = -0x354D;
        H(a, 0x36) = 0x15E0;
        a[0] = 3;
        a[0x47] = 0;
        H(a, 0x58) = 0;
        H(a, 0x54) = 0;
        H(a, 0x56) = 0x400;
        H(a, 0x40) = 0;
        a[4]++;
        }
        break;
    case 1:
        switch (a[5]) {
        case 0:
            a[1] = 1;
            f_RunActorScriptInterpreter(a);
            if (a[0x70] == 0xFF) {
                a[5]++;
            }
            if (a[0x47] != 0) {
                p = g_CameraState_u8Array;
                H(p, 0x3A) = H(a, 0x4E);
                H(p, 0x3E) = H(a, 0x50);
                H(p, 0x42) = H(a, 0x52);
                switch (a[0x47]) {
                case 1:
                    k = 7;
                    break;
                case 2:
                    k = 0x1F;
                    break;
                default:
                    k = 0;
                    a[0x47] = 0;
                    break;
                }
                h = (s16)k >> 1;
                if ((s16)k != 0) {
                    H(p, 0x3A) += h - (k & rand());
                    H(p, 0x3E) += h - (k & rand());
                    H(p, 0x42) += h - (k & rand());
                }
            }
            break;
        case 1:
            g_GameplayPhase = 7;
            g = g_SceneState_u8Array;
            g[0x31] = 1;
            H(g, 0x32) = 0x1500;
            g_f = (u8 *)&g_GameState;
            H(g_f, 0x2E) = 0;
            g_f[0x1F] = 0;
            a[4] = 3;
            break;
        }
        f_AdvanceActorAnimationAndStoreCompletion(a);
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

s32 func_80118250(void *arg0) {
    M2C_FIELD(arg0, u8 *, 0x47) = (u8) M2C_FIELD(arg0, u8 *, 0x72);
    return 1;
}

typedef struct { u8 pad[0xC0]; u8 *parts[1]; } PartsOwner;
s32 func_80118264(u8 *a)
{
    s32 e;
    s32 i;
    switch (a[0x78]) {
    case 0:
        e = f_SpawnTransientEffectAtFixedPosition(0x1005, a + 0x2C, -10);
        if (e != 0) {
            f_PlaySoundEffect(0x84, 0x18, 0);
            *(s32 *)(a + 0x10) = e;
            *(s16 *)(a + 0x40) = 0;
            a[0x78]++;
        }
        break;
    case 1:
        if (++*(s16 *)(a + 0x40) >= 10) {
            for (i = 0; i < a[9]; i++) {
                f_SetActorPartModel(((PartsOwner *)a)->parts[i], 0x14, i);
            }
            *(s16 *)(a + 0x56) = 0x60E;
            f_SetActorAnimation(a, 6, 0);
            return 1;
        }
        return 0;
    }
    return 0;
}

s32 func_80118378(u8 *a)
{
    void *p = func_80118534(a);
    if (p != 0) {
        D_800BF9EB = 0;
        *(void **)(a + 0x14) = p;
        return 1;
    }
    return 0;
}

extern s8 g_StreamedAudioSeekHold_s8Array[];
s32 func_801183B8(void) {
    *((s8 *)g_StreamedAudioSeekHold_s8Array) = 0;
    return 1;
}

/* extern */
M2C_UNK f_RunActorScriptInterpreter(void *);
/* extern */
M2C_UNK f_SetActorAnimation(void *, M2C_UNK, M2C_UNK);
/* extern */
M2C_UNK f_AdvanceActorAnimationAndStoreCompletion(void *);
/* extern */
M2C_UNK f_UpdateActorScaledOffsetModelTransforms(void *);
/* extern */
s32 f_InitializeMultiPartActorModel(void *, M2C_UNK, s32, M2C_UNK *);
/* extern */
M2C_UNK f_DestroyActor(void *);
/* extern */
extern M2C_UNK D_8001B354;
extern M2C_UNK D_800A43E8;
extern M2C_UNK g_FileTable_unk;
extern M2C_UNK D_80120C20;
void func_801183C8(u8 *a)
{
    u8 *g;

    switch (a[4]) {
    case 0:
        g = (u8 *)&g_FileTable_unk;
        if (f_InitializeMultiPartActorModel(a, 0x12, *(s32 *)(g + 0x14), &D_800A43E8) == 0) {
            *(s32 *)(a + 0x3C) = (s32) *(s32 *)(g + 0x18);
            M2C_FIELD(a, M2C_UNK **, 0x7C) = &D_8001B354;
            *(s8 *)(a + 0x7B) = 0;
            f_SetActorAnimation(a, 0, 0);
            f_InitializeActorScript(a, &D_8001B354, &D_80120C20);
            a[0x70] = 2U;
            *(s16 *)(a + 0x2E) = 0x1AE0;
            *(s16 *)(a + 0x32) = -0x354D;
            *(s16 *)(a + 0x36) = 0x1370;
            *(s16 *)(a + 0x58) = 0;
            *(s16 *)(a + 0x54) = 0;
            *(s16 *)(a + 0x56) = 0xDBC;
            a[4]++;
            return;
        }
        break;
    case 1:
        if (a[5] == 0) {
            a[1] = 1;
            f_RunActorScriptInterpreter(a);
            if (a[0x70] == 0xFF) {
                a[4] = 3U;
            }
        }
        f_AdvanceActorAnimationAndStoreCompletion(a);
        if (a[1] != 0) {
            f_UpdateActorScaledOffsetModelTransforms(a);
            return;
        }
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void func_801183C8();
u8 *func_80118534(void *a)
{
    u8 *p = f_AllocateActor(a, 4, 3, 0x24);
    if (p != 0) {
        *(void **)(p + 0x1C) = func_801183C8;
        p[3] = 1;
        *(void **)(p + 0x10) = a;
    }
    return p;
}

extern s16 D_801289B8[];
/* Copies indexed source vertices into the capture model's triangle-deformation buffer using the fixed A0F
 * vertex map. */
void f_CopyEvilPigCaptureDeformationVertices(u16 *a, s16 *v)
{
    s32 i;
    s32 n = a[0];
    s16 *t;
    s16 *s;
    s16 *d = (s16 *)a;
    if (n == 0) return;
    t = D_801289B8;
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

extern u8 *D_80121BE8[];
extern u8 *D_8012297C[];
extern u8 *D_80124480[];
extern u8 *D_801274C4[];
extern u8 *D_80128860[];
extern u8 *D_801289A0[];
#define EP_FRAME(a) (*(s16 *)((a) + 0x64))
#define EP_MODEL(a) (*(u8 **)(*(u8 **)((a) + 0xC0) + 0x40))
/* Dispatches table-driven capture-model deformation frames for presentation states 1 through 9 and reports
 * sequence completion. */
s32 f_UpdateEvilPigCaptureDeformation(u8 *a)
{
    switch (a[7]) {
    case 0:
        break;
    case 1:
        f_CopyEvilPigCaptureDeformationVertices(EP_MODEL(a), D_80121BE8[EP_FRAME(a)]);
        if (++EP_FRAME(a) >= 8) {
            EP_FRAME(a) = 7;
            return 1;
        }
        break;
    case 2:
        f_CopyEvilPigCaptureDeformationVertices(EP_MODEL(a), D_8012297C[EP_FRAME(a)]);
        if (++EP_FRAME(a) >= 7) {
            EP_FRAME(a) = 0;
            a[7] = 0;
            return 1;
        }
        break;
    case 3:
        f_CopyEvilPigCaptureDeformationVertices(EP_MODEL(a), D_80124480[EP_FRAME(a)]);
        if (++EP_FRAME(a) >= 6) {
            EP_FRAME(a) = 5;
            return 1;
        }
        break;
    case 4:
        f_CopyEvilPigCaptureDeformationVertices(EP_MODEL(a), D_80124480[EP_FRAME(a)]);
        if (++EP_FRAME(a) >= 14) {
            EP_FRAME(a) = 13;
            return 1;
        }
        break;
    case 5:
        f_CopyEvilPigCaptureDeformationVertices(EP_MODEL(a), D_801289A0[EP_FRAME(a)]);
        if (++EP_FRAME(a) >= 6) {
            EP_FRAME(a) = 5;
            return 1;
        }
        break;
    case 6:
    case 7:
    case 8:
        f_CopyEvilPigCaptureDeformationVertices(EP_MODEL(a), D_801274C4[EP_FRAME(a)]);
        if (++EP_FRAME(a) >= 25) {
            if (a[7] == 8) {
                EP_FRAME(a) = 24;
                return 1;
            }
            EP_FRAME(a) = 0;
            a[7]++;
        }
        break;
    case 9:
        f_CopyEvilPigCaptureDeformationVertices(EP_MODEL(a), D_80128860[EP_FRAME(a)]);
        if (++EP_FRAME(a) >= 10) {
            EP_FRAME(a) = 9;
            return 1;
        }
        break;
    }
    return 0;
}

extern LVec g_ScratchVectorOut;
extern u16 g_Tomba_yaw;
extern u8 D_80128D24[];
extern void *g_EvilPigIntroScriptsByArea[];
extern void *g_RepeatEvilPigCaptureScriptsByArea[];
extern void *g_FirstEvilPigCaptureScriptsByArea[];
/* Runs area-indexed capture dialogue and animation scripts before a robe reward, branching on whether an
 * ordinary Evil Pig was already defeated. */
s32 f_RunEvilPigRobeCaptureScripts(u8 *a)
{
    s32 s;
    void *q;
    u8 *pl;
    u16 r;
    s = a[6];
    switch (s) {
    case 0:
        a[6] = 1;
        f_InitializeActorScript(a, 0, D_80128D24);
        a[0x70] = 1;
        break;
    case 1:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] != 0xFF) {
            return 0;
        }
        a[6]++;
        f_InitializeActorScript(a, 0, g_EvilPigIntroScriptsByArea[g_GameState.area - 10]);
        a[0x70] = 1;
        break;
    case 2:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] != 0xFF) {
            return 0;
        }
        a[6]++;
        if (!(g_GameState.pad1[0x1A7] & 0x1F)) {
            f_InitializeActorScript(a, 0, g_FirstEvilPigCaptureScriptsByArea[g_GameState.area - 10]);
        } else {
            f_InitializeActorScript(a, 0, g_RepeatEvilPigCaptureScriptsByArea[g_GameState.area - 10]);
        }
        a[0x70] = 1;
        r = g_Tomba_yaw;
        H(a, 0xB8) = 0x1000;
        H(a, 0xBA) = 0x1000;
        H(a, 0xBC) = 0x1000;
        H(a, 0x56) = r;
        break;
    case 3:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            return 1;
        }
        pl = g_Tomba;
        f_PositionActorFromModelParts(a, 0, W(pl, 0xDC), W(pl, 0xD0), 0);
        g_ScratchVectorA.x = -0x28;
        g_ScratchVectorA.y = -0x30;
        g_ScratchVectorA.z = 0;
        ApplyMatrix(g_Camera_Cam.m, &g_ScratchVectorA, &g_ScratchVectorOut);
        *(u16 *)(a + 0x2E) += g_ScratchVectorOut.x;
        *(u16 *)(a + 0x32) += g_ScratchVectorOut.y;
        *(u16 *)(a + 0x36) += g_ScratchVectorOut.z;
        f_TestAndQueueActorForRender(a);
        f_UpdateActorScaledOffsetModelTransforms(a);
        break;
    default:
        return 0;
    }
    return 0;
}

extern void *g_EvilPigRobePresentationScriptsByArea[];
/* Positions the reward actor from the shared capture transform and runs the area-indexed script used after
 * all five ordinary robes are collected. */
s32 f_RunAllEvilPigRobesPresentationScript(u8 *a)
{
    switch (a[6]) {
    case 0:
        a[6]++;
        g_ScratchVectorA.x = 0;
        g_ScratchVectorA.y = -0x690;
        g_ScratchVectorA.z = 0x3E8;
        ApplyMatrix(g_Camera_Cam.m, &g_ScratchVectorA, &g_ScratchVectorOut);
        *(u16 *)(a + 0x2E) = g_Camera_Cam.pos[0].hi + g_ScratchVectorOut.x;
        *(u16 *)(a + 0x32) = g_Camera_Cam.pos[1].hi + g_ScratchVectorOut.y;
        *(u16 *)(a + 0x36) = g_Camera_Cam.pos[2].hi + g_ScratchVectorOut.z;
        f_InitializeActorScript(a, 0, g_EvilPigRobePresentationScriptsByArea[g_GameState.area - 10]);
        a[0x70] = 1;
        goto end;
    case 1:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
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
extern u8 D_80128978[];
extern u8 D_80017FC0[];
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
    case 0:
        if (f_InitializeMultiPartActorModel(a, 5, g_FileTable[g_EvilPigRobeModelResourcesByArea[g_GameState.area - 10]], D_80128978) == 0) {
            W(a, 0x3C) = g_FileTable[g_EvilPigRobeSecondaryResourcesByArea[g_GameState.area - 10]];
            f_StartActorSkeletalAnimation(a, D_80017FC0, 0);
            H(a, 0x54) = 0;
            H(a, 0x56) = 0;
            H(a, 0x58) = 0;
            a[0] = one;
            H(a, 0x80) = 50;
            H(a, 0x82) = 100;
            H(a, 0x84) = 50;
            H(a, 0x86) = 100;
            a[4]++;
        }
        break;
    case 1:
        U(a, 0x32) += 8;
        U(a, 0x56) += 0x40;
        f_TestAndQueueActorForRender(a);
        f_AdvanceActorAnimationAndStoreCompletion(a);
        f_UpdateActorScaledOffsetModelTransforms(a);
        break;
    case 2:
        switch (a[5]) {
        case 0:
            f_AddItemWithMessage(g_EvilPigRobeItemsByArea[g_GameState.area - 10], 1);
            f_DespawnGrabbedItem(a);
            H(a, 0x40) = 60;
            a[5]++;
            break;
        case 1:
            if (--H(a, 0x40) == 0) {
                a[6] = 0;
                a[5]++;
                f_BeginScriptedInteractionAudio(1, 3);
            }
            break;
        case 2:
            if (f_RunEvilPigRobeCaptureScripts(a) != 0) {
                a[5]++;
            }
            break;
        case 3:
            k = g_GameState.area - 10;
            g = G;
            v = g[0x1A8] | (1 << k);
            g[0x1A8] = v;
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
        case 5:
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
s32 f_MoveEvilPigCaptureActorTowardBoss(u8 *a, u8 *b)
{
    s16 dy, m, dx, dz, ang;
    u16 by;
    s32 ret;
    s32 sx, sz, t;
    dy = H(a, 0x32) - H(b, 0x32);
    m = ((dy >= 0) ? dy : -dy) - 0x30;
    if (m < 0) m = 0;
    if (dy >= 0) H(b, 0x32) += m; else H(b, 0x32) -= m;
    dx = H(a, 0x2E) - H(b, 0x2E);
    dz = H(a, 0x36) - H(b, 0x36);
    ret = 1;
    if (SquareRoot0(dx * dx + dz * dz) >= 0x40) {
        ang = ratan2(-dz, dx);
        sx = (rcos(ang) * 0x30) >> 12;
        sz = rsin(ang);
        H(b, 0x2E) += sx;
        H(b, 0x36) += -(sz * 0x30) >> 12;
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
void f_UpdateEvilPigCaptureActorPresentation(void *arg0) {
    M2C_UNK var_a0;
    void *temp_s1;

    temp_s1 = *((void **)D_1F80024C);
    if (*((u8 *)D_1F800246) == 0) {
        M2C_FIELD(arg0, u8 *, 5) = 0U;
        M2C_FIELD(arg0, s8 *, 6) = 0;
        M2C_FIELD(arg0, s8 *, 7) = 2;
        M2C_FIELD(arg0, s16 *, 0x64) = 0;
        M2C_FIELD(arg0, u16 *, 0x56) = (u16) M2C_FIELD(arg0, u16 *, 0x62);
    } else {
        M2C_FIELD(arg0, u16 *, 0x56) = f_StepWrappedAngleToward((s16) (f_CalculateYawFromPositionToPoint(arg0 + 0x2C, *((s16 *)g_TombaX_s8Array), *((s16 *)g_TombaZ_s8Array)) - 0x400), (s16) M2C_FIELD(arg0, u16 *, 0x56), 0x80);
        M2C_FIELD(M2C_FIELD(arg0, void **, 0xC0), s16 *, 8) = f_StepWrappedAngleToward(0, M2C_FIELD(M2C_FIELD(arg0, void **, 0xC0), s16 *, 8), 0x80);
        f_UpdateEvilPigCaptureDeformation(arg0);
        if (M2C_FIELD(arg0, u8 *, 0x29) != 0) {
            var_a0 = 0x88;
            if (M2C_FIELD(temp_s1, s16 *, 0x6E) == 1) {
                var_a0 = 0x89;
            }
            f_PlaySoundEffect(var_a0, 0, 0);
            M2C_FIELD(arg0, s8 *, 6) = 0;
            M2C_FIELD(arg0, s16 *, 0x64) = 0;
            M2C_FIELD(arg0, s8 *, 7) = 3;
            M2C_FIELD(arg0, u8 *, 5) = (u8) (M2C_FIELD(arg0, u8 *, 5) + 1);
        }
    }
    M2C_FIELD(arg0, s16 *, 0x32) = (s16) (M2C_FIELD(arg0, u16 *, 0x7C) + (rsin(M2C_FIELD(arg0, s16 *, 0x60)) >> 4));
    M2C_FIELD(arg0, s16 *, 0x60) = (s16) (((u16) M2C_FIELD(arg0, s16 *, 0x60) + 0x40) & 0xFFF);
}

#define P(p, o) (*(void **)((u8 *)(p) + (o)))
#define P(p, o) (*(u8 **)((u8 *)(p) + (o)))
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
    case 0:
        f_StartControllerVibration(0, 0, 0x81, 2);
        f_UpdateEvilPigCaptureDeformation(a);
        if (f_MoveEvilPigCaptureActorTowardBoss(a, b) != 0) {
            a[7] = 4;
            a[6]++;
            b[6] = 3;
            H(a, 0x44) = -0x3000;
            U(a, 0x66) = U(a, 0x2E);
            U(a, 0x68) = U(a, 0x32);
            U(a, 0x6A) = U(a, 0x36);
        }
        break;
    case 1:
        r = f_UpdateEvilPigCaptureDeformation(a);
        if (H(a, 0x44) > 0x3000) {
            done = 1;
        } else {
            x = (rcos(H(a, 0x56) + 0x400) * H(a, 0x44)) >> 4;
            z = rsin(H(a, 0x56) + 0x400) * H(a, 0x44);
            W(a, 0x2C) += x;
            t = U(a, 0x44) + 0x500;
            done = (s16)t > 0x3000;
            U(a, 0x44) = t;
            W(a, 0x34) += -z >> 4;
        }
        if (done && r) {
            U(a, 0x2E) = U(a, 0x66);
            U(a, 0x36) = U(a, 0x6A);
            U(b, 0x6E)--;
            a[7] = 6;
            H(a, 0x64) = 0;
            a[6]++;
        }
        break;
    case 2:
        U(a, 0x32) = H(a, 0x68) - 0x20 + (rand() & 0x3F);
        if (f_UpdateEvilPigCaptureDeformation(a) != 0) {
            if (H(b, 0x6E) == 0) {
                D_800BF84C = 1;
                f_QueueBackgroundTrackAfterFade(0xFE);
                D_1F800259 = 1;
                a[5] = 3;
                a[6] = 0;
                a[7] = 9;
                H(a, 0x64) = 0;
                break;
            }
            f_PlaySoundEffect(0x83, 0, 0);
            a[7] = 5;
            H(a, 0x64) = 0;
            a[6]++;
            U(a, 0x2E) = U(a, 0x66);
            U(a, 0x32) = U(a, 0x68);
            U(a, 0x36) = U(a, 0x6A);
        }
        break;
    case 3:
        if (f_UpdateEvilPigCaptureDeformation(a) != 0) {
            k = 1;
            a[6] += k;
            b[6] = 6;
            b[7] = 0;
            if (g_GameState.area == 15) {
                k = 2;
            }
            if (H(b, 0x6E) == k) {
                switch (g_GameState.area) {
                case 10:
                case 11:
                case 15:
                    W(P(b, 0xE0), 0x40) = 0;
                    W(P(b, 0xE4), 0x40) = 0;
                    break;
                case 12:
                    W(P(b, 0xE4), 0x40) = 0;
                    W(P(b, 0xE8), 0x40) = 0;
                    W(P(b, 0xEC), 0x40) = 0;
                    W(P(b, 0xF0), 0x40) = 0;
                    W(P(b, 0xF4), 0x40) = 0;
                    W(P(b, 0xF8), 0x40) = 0;
                    W(P(b, 0xFC), 0x40) = 0;
                    W(P(b, 0x100), 0x40) = 0;
                    break;
                case 13:
                case 14:
                    W(P(b, 0xE0), 0x40) = 0;
                    W(P(b, 0xE4), 0x40) = 0;
                    W(P(b, 0xE8), 0x40) = 0;
                    break;
                }
            }
            U(a, 0x40) = 0x14;
        }
        break;
    case 4:
        if (--H(a, 0x40) == 0) {
            a[0x29] = 0;
            a[5] = 0;
            a[6] = 0;
            a[7] = 2;
            H(a, 0x64) = 0;
        }
        break;
    }
}

extern u8 D_800BF841;
extern s16 *g_WarpSpawnTables[];
extern s32 g_EvilPigDefeatEffectsAByArea[];
extern s32 g_EvilPigDefeatEffectsBByArea[];
extern s16 g_EvilPigDefeatEventSelectorsByArea[];
extern u8 D_80128EB0[];
void func_80117FA4();
void f_UpdateEvilPigRobeRewardActor();
/* Completes capture: runs dissolve effects, updates the indexed defeat event, restores Tomba at the area
 * spawn, and creates the robe reward or Last Pig ending actor.\n\nEvent ownership atlas: completes 0x13
 * Capture Evil Flame Pig!, 0x1B Capture Evil Ice Pig!, 0x22 Capture Evil Ghost Pig!, 0x29 Capture Evil Earth
 * Pig!, 0x30 Capture Evil Water Pig!, 0x37 Capture the Last Evil Pig!. */
void f_UpdateEvilPigDefeatAndRewardSequence(u8 *a)
{
    u8 *e = g_Tomba;
    u8 *p = D_1F80024C_u8Ptr;
    s16 *t;
    u8 *r;
    u16 v;
    u16 w;

    switch (a[6]) {
    case 0:
        if (f_UpdateEvilPigCaptureDeformation(a) != 0) {
            func_8004D298(g_GameState.area - 10);
            p[4] = 3;
            H(a, 0x40) = 0x1E;
            a[6]++;
        }
        break;
    case 1:
        if (--H(a, 0x40) == 0) {
            H(a, 0x40) = 0x3C;
            f_SpawnTransientEffectAtFixedPosition(g_EvilPigDefeatEffectsAByArea[g_GameState.area - 10], a + 0x2C, -0x50);
            a[6]++;
            f_PlaySoundEffect(0x84, 0, 0);
        }
        break;
    case 2:
        if ((H(a, 0xB8) -= 0x80) < 0) {
            H(a, 0xB8) = 0;
        }
        H(a, 0xBA) = H(a, 0xBC) = H(a, 0xB8);
        if (--H(a, 0x40) == 0) {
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
            g_ScriptedInteractionMode = 2;
        }
        break;
    case 3:
        if (f_IsEventPresentationComplete() != 0) {
            D_1F800246_u8 = 0;
            D_800BF841 = 0;
            t = g_WarpSpawnTables[g_GameState.area];
            if (g_GameState.area == 0xE) {
                t += 8;
            }
            MEMBER_AT(s32, e, 0x2C) = t[0] << 16;
            if (MEMBER_AT(s16, e, 0x17E) < 0) {
                MEMBER_AT(s32, e, 0x30) = t[1] << 16;
                MEMBER_AT(s16, e, 0x32) += 0x46;
            } else {
                MEMBER_AT(s32, e, 0x30) = t[1] << 16;
            }
            MEMBER_AT(s32, e, 0x34) = t[2] << 16;
            v = t[3];
            e[4] = 4;
            e[5] = 0x21;
            e[6] = 0;
            e[7] = 0;
            e[0x2A] = v & 0x7F;
            e[0x147] = (v >> 8) & 1;
            f_SetTombaAnimationIfChanged(e, 0xC4, 0, t);
            f_UpdateTombaMovementOrientation(e);
            f_ApplyTombaFacingYaw(e);
            H(a, 0x2E) = MEMBER_AT(u16, e, 0x2E);
            H(a, 0x32) = MEMBER_AT(u16, e, 0x32) - 0x3E8;
            w = MEMBER_AT(u16, e, 0x36);
            H(a, 0x4A) = 0x3000;
            H(a, 0xB8) = 0x800;
            H(a, 0xBC) = 0x800;
            H(a, 0xBA) = 0x800;
            a[6]++;
            H(a, 0x36) = w;
        }
        break;
    case 4:
        if ((H(a, 0x4A) -= 0x200) < 0) {
            H(a, 0x4A) = 0;
            if (g_GameState.area == 0xF) {
                g_ScriptedInteractionMode = 1;
                f_InitializeActorScript(a, 0, D_80128EB0);
                a[0x70] = 2;
                a[6] = 10;
            } else {
                H(a, 0x40) = 0x14;
                a[6]++;
            }
        }
        W(a, 0x30) += H(a, 0x4A) << 8;
        break;
    case 5:
        if (--H(a, 0x40) == 0) {
            f_SpawnTransientEffectAtFixedPosition(g_EvilPigDefeatEffectsBByArea[g_GameState.area - 10], a + 0x2C, -0x1E);
            f_PlaySoundEffect(0x85, 0, 0);
            H(a, 0x40) = 5;
            a[6]++;
        }
        break;
    case 6:
        a[1] = 1;
        if (--H(a, 0x40) == 0) {
            a[6]++;
            if (g_GameState.area != 0xF) {
                r = f_AllocateActor(0, 3, 5, 3);
                if (r != NULL) {
                    W(r, 0x1C) = (s32)f_UpdateEvilPigRobeRewardActor;
                    H(r, 0x2E) = U(a, 0x2E);
                    H(r, 0x32) = U(a, 0x32);
                    H(r, 0x36) = U(a, 0x36);
                }
            } else {
                r = f_AllocateActor(0, 3, 3, 0x24);
                if (r != NULL) {
                    W(r, 0x1C) = (s32)func_80117FA4;
                }
            }
        }
        break;
    case 7:
        a[1] = 1;
        a[4] = 3;
        break;
    case 8:
    case 9:
        break;
    case 10:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            H(a, 0x40) = 0x14;
            a[6] = 5;
        }
        break;
    }
}

/* Tests the capture actor against battle-camera distance and forward-cone limits, queues it for rendering
 * when visible, and returns the result. */
s32 f_TestEvilPigCaptureActorVisible(u8 *a0)
{
    u8 *a = a0;
    Cam *c = &g_Camera_Cam;
    s16 dx, dy, dz;
    s32 d;
    dx = *(u16 *)(a + 0x2E) - c->at[0].hi;
    dy = *(u16 *)(a + 0x32) - c->at[1].hi;
    dz = *(u16 *)(a + 0x36) - c->at[2].hi;
    d = (u16)f_IntegerSquareRootRounded(dx * dx + dy * dy + dz * dz);
    a[1] = 0;
    if (d < 0x200) {
        return 0;
    }
    if (d > 0x2300) {
        return 0;
    }
    if ((c->dir[0] * dx + c->dir[1] * dy + c->dir[2] * dz) / (d * 4) < 0x358) {
        return 0;
    }
    a[1] = 1;
    f_QueueClass4ActorForRender(a);
    return 1;
}

extern s16 D_1F800242;
extern u16 g_Tomba_yInt;
static inline void f9cc0_circle(u8 *a)
{
    H(a, 0x36) = 0x1468;
    H(a, 0x2E) = ((rsin(H(a, 0x76)) * 832) >> 12) + 0x1DC0;
    H(a, 0x76) = (U(a, 0x76) + 0x10) & 0xFFF;
    H(a, 0x62) = (U(a, 0x62) + 8) & 0xFFF;
}
/* Main A0F capture-controller lifecycle. Initializes the model and camera focus, dispatches approach and
 * defeat phases, renders when visible, and publishes its position. */
void f_UpdateEvilPigCaptureControllerActor(u8 *a)
{
    switch (a[4]) {
    case 0:
        switch (a[5]) {
        case 0:
            if (f_InitializeSinglePartActorModel(a, 0xC, 3) != 0) {
                break;
            }
            H(a, 0x80) = 0x190;
            H(a, 0x82) = 0x320;
            H(a, 0x84) = 0x64;
            H(a, 0x86) = 0xC8;
            H(a, 0x62) = 0x400;
            H(a, 0x78) = 0x340;
            H(a, 0x7A) = 0x1DC0;
            H(a, 0x7C) = -0x2454;
            H(a, 0x32) = -0x2454;
            H(a, 0x76) = 0;
            a[0] = 1;
            a[0x29] = 0;
            H(a, 0x60) = 0;
            H(a, 0x64) = 0;
            H(a, 0x54) = 0;
            H(a, 0x58) = 0;
            H(a, 0x7E) = 0x1468;
            H(a, 0x40) = 0;
            D_1F800248 = a;
            H(a, 0x56) = MEMBER_AT(s16, a, 0x62);
            H(a, 0x2E) = ((rsin(MEMBER_AT(s16, a, 0x76)) * 832) >> 12) + 0x1DC0;
            H(a, 0x36) = 0x1468;
            if (D_800BFA1A & 0x20) {
                a[4]++;
            } else {
                a[5]++;
                H(a, 0x32) -= 0x7D0;
            }
            f_SetCameraFocusPosition(a + 0x2C);
            break;
        case 1:
            break;
        case 2:
            H(a, 0x32) += 0x10;
            if (H(a, 0x7C) < H(a, 0x32)) {
                H(a, 0x32) = H(a, 0x7C);
                f_RestorePreviousCameraMode();
                a[5]++;
            } else {
                f_SetCameraFocusPosition(a + 0x2C);
            }
            if (f_TestAndQueueActorForRender(a) != 0) {
                f_UpdateActorUnscaledModelTransforms(a);
            }
            break;
        case 3:
            if (g_ScriptedInteractionMode == 0) {
                a[4] = 1;
                a[5] = 0;
            }
            H(a, 0x32) = U(a, 0x7C) + (rsin(H(a, 0x60)) >> 4);
            H(a, 0x60) = (U(a, 0x60) + 0x40) & 0xFFF;
            if (f_TestAndQueueActorForRender(a) != 0) {
                f_UpdateActorUnscaledModelTransforms(a);
            }
            break;
        }
        break;
    case 1:
        switch (a[5]) {
        case 0:
            f9cc0_circle(a);
            f_UpdateEvilPigCaptureDeformation(a);
            if (D_1F800246_u8 == 0) {
                H(a, 0x56) = H(a, 0x62);
            } else {
                a[7] = 1;
                a[5]++;
                H(a, 0x56) = f_StepWrappedAngleToward((s16)(f_CalculateYawFromPositionToPoint(a + 0x2C, g_TombaX, g_TombaZ) - 0x400), H(a, 0x56), 0x80);
            }
            H(W(a, 0xC0), 8) += 0x40;
            H(W(a, 0xC0), 8) &= 0xFFF;
            H(a, 0x32) = U(a, 0x7C) + (rsin(H(a, 0x60)) >> 4);
            H(a, 0x60) = (U(a, 0x60) + 0x40) & 0xFFF;
            {
                s16 d = g_Tomba_yInt - H(a, 0x7C);
                if ((u16)(d + 0x20) > 0x40) {
                    s16 m = __builtin_abs(d);
                    s16 n;
                    if (m > 0x200) {
                        m = 0x200;
                    }
                    if (d < 0) n = -m; else n = m;
                    H(a, 0x7C) += n >> 4;
                } else {
                    H(a, 0x7C) = g_Tomba_yInt;
                }
            }
            break;
        case 1:
            if (D_800BF841 == 0) {
                f9cc0_circle(a);
            }
            f_UpdateEvilPigCaptureActorPresentation(a);
            break;
        case 2:
            f_UpdateEvilPigCaptureApproachSequence(a);
            break;
        case 3:
            f_UpdateEvilPigDefeatAndRewardSequence(a);
            break;
        }
        if (a[1] == 0 && f_TestAndQueueActorForRender(a) != 0) {
            f_UpdateActorScaledModelTransforms(a);
        }
        D_1F800240 = H(a, 0x2E);
        D_1F800242 = H(a, 0x32);
        D_1F800244 = H(a, 0x36);
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

extern u8 D_800E806E;
s32 func_8011A1EC(u8 *p)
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

extern s16 D_80128F08[];
extern s16 D_800E8046;
s32 func_8011A27C(u8 *p)
{
    s16 y;

    switch (p[0x78]) {
    case 0:
        p[0x78]++;
        *(s32 *)(p + 0x38) = f_SpawnTransientEffectAtFixedPosition(D_80128F08[g_GameState.area - 10], p + 0x2C, -0x32);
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

s32 func_8011A328(void *arg0) {
    M2C_FIELD(M2C_FIELD(arg0, void **, 0x38), s8 *, 4) = 2;
    f_PlaySoundEffect(0x37, 0x16, 0);
    return 1;
}

extern Range D_8012971C[];
extern Range D_80129734[];
extern Range D_8012976C[];
extern u8 *g_AreaVoiceDiscBaseSector;
void func_8011A35C(s16 kind, s16 idx)
{
    Range *t;
    s32 n, base;
    u8 *p;
    switch (kind) {
    case 0:
        t = D_8012971C;
        n = 3;
        base = 0;
        break;
    case 1:
        t = D_80129734;
        n = 0x1F;
        base = 0x1C8;
        break;
    case 3:
        t = D_8012976C;
        n = 10;
        base = 951;
        break;
    default:
        return;
    }
    p = g_AreaVoiceDiscBaseSector + t[idx].a * 32 + base * 32;
    f_StartStreamedAudioRange(n, p, p + (t[idx].b + 1) * 32, 0);
}

extern s16 g_ResidentMusicVabId;
extern M2C_UNK D_80129134;
void func_8011A428(void) {
    f_OpenSequencedMusicSlot(0xA, &D_80129134, 0x10, g_ResidentMusicVabId);
}

s32 func_8011A45C(u8 *a)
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

#define S16(p, o) (*(s16 *)((u8 *)(p) + (o)))
#define U16(p, o) (*(u16 *)((u8 *)(p) + (o)))
s32 func_8011A620(u8 *a)
{
    u8 *g = g_Tomba;
    u8 *o;
    u16 k;
    s16 n;
    s16 h;
    u8 snd;
    s32 vol;

    o = *(u8 **)(a + 0x6C);
    k = U16(o, 0xA);
    switch (a[0x78]) {
    case 0:
        g[5] = 0x21;
        g[6] = 0;
        n = S16(a, 0x64) >> 8;
        if (n == 0) {
            n = 10;
        }
        S16(a, 0x48) = U16(a, 0x74) - U16(g, 0x2E);
        S16(a, 0x4C) = U16(a, 0x76) - U16(g, 0x36);
        S16(a, 0x64) = (s16)SquareRoot0(S16(a, 0x4C) * S16(a, 0x4C) + S16(a, 0x48) * S16(a, 0x48)) / n;
        if (S16(a, 0x64) == 0) {
            S16(a, 0x64) = 1;
        }
        S16(a, 0x64) = 0x1000 / S16(a, 0x64);
        S16(a, 0x44) = 0x1000;
        n = k;
        if (n == -1) {
            S16(g, 0x56) = ratan2(-S16(a, 0x4C), S16(a, 0x48)) & 0xFFF;
        } else if (n == 0) {
            a[0x78] = 2;
            return 0;
        }
        S16(a, 0x66) = ratan2(-S16(a, 0x4C), S16(a, 0x48)) & 0xFFF;
        a[0x78]++;
    case 1:
        if (f_StepActorYawTowardAngle(g, S16(a, 0x66), 0x100) != 0) {
            a[0x78]++;
        }
        if ((s16)k == 1) {
            return 0;
        }
    case 2:
        f_SetTombaAnimationIfChanged(g, U16(a, 0x72) & 0xFFF, 4);
        S16(a, 0x44) -= U16(a, 0x64);
        if (S16(a, 0x44) <= 0) {
            S16(a, 0x44) = 0;
        }
        S16(g, 0x2E) = U16(o, 4) - S16(a, 0x44) * S16(a, 0x48) / 0x1000;
        S16(g, 0x36) = U16(o, 6) - S16(a, 0x44) * S16(a, 0x4C) / 0x1000;
        if (S16(a, 0x44) == 0) {
            if (!(S16(a, 0x72) & 0x8000)) {
                f_SetTombaAnimation(g, 2, 4);
            }
            return 1;
        }
        h = S16(a, 0x68);
        if (h != 0) {
            snd = S16(a, 0x6A);
            vol = (S16(a, 0x6A) & 0xFF00) >> 8;
            if (h & 0x3F) {
                if (!(g_FrameCounter & h)) {
                    f_PlaySoundEffect(snd, 0, (s8)vol);
                }
            } else if (h & 0x80) {
                if ((*(u8 **)(g + 0x38))[4] != 0) {
                    if (!(h & 0x40)) {
                        S16(a, 0x68) = h | 0x40;
                        f_PlaySoundEffect(snd, 0, (s8)vol);
                    }
                } else {
                    S16(a, 0x68) = h & 0xFFBF;
                }
            }
        }
        break;
    }
    return 0;
}
