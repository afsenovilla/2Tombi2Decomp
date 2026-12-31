#include "common.h"
#include "game.h"
#include "m2c.h"
#include "gte.h"
#include "psyq/gtemac.h"
typedef struct { s16 x, y, w, h; } ClutRect;

extern u8 D_1F800246_u8;
#define H(p, o) (*(s16 *)((u8 *)(p) + (o)))

void func_80109314(u8 *a, u8 *b)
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
void func_8010944C(u8 *a, u8 *b)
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
s32 func_80109688(u8 *a, u8 *b) {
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
s32 func_801097FC(u8 *a, u8 *b, u8 *c) {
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

extern u8 g_ScriptedInteractionMode;
extern u8 g_SceneState_u8Array[];
extern u16 D_80118E68[];
extern u16 D_80118E78[];
static inline u16 Get(u16 *t, s32 n)
{
    return t[n];
}
void func_80109AE0(u8 *a)
{
    u8 *g;
    u16 v;
    register u16 *t __asm__("$4");
    s32 i;

    if (g_ScriptedInteractionMode != 0) {
        return;
    }
    g = g_SceneState_u8Array;
    if (((s8 *)g)[5] != 0) {
        return;
    }
    if (!(*(s16 *)(a + 0x6A) & 0x8000)) {
        return;
    }
    g[0x16] = 0;
    a[4] = 2;
    a[5] = 3;
    a[0] |= 4;
    *(s16 *)(a + 0x6A) = 0;
    a[6] = 0;
    a[7] = 0;
    if (a[0x2A] == 3) {
        t = D_80118E68;
        i = *(s16 *)(a + 0x2E) < 0xEC0;
    } else {
        t = D_80118E78;
        i = (*(s16 *)(a + 0x2E) < 0x19DE) ^ 1;
    }
    *(u16 *)(a + 0x7A) = Get(t, i * 4);
    *(u16 *)(a + 0x7C) = Get(t, i * 4 + 1);
    *(u16 *)(a + 0x7E) = Get(t, i * 4 + 2);
    i = Get(t, i * 4 + 3);
    do {
        a[0x2A] = (u32)i >> 8;
    } while (0);
    do {
        a[0x147] = i & 1;
    } while (0);
    f_ApplyTombaStatusCommand(a, 1);
}

#define W(p, o) (*(s32 *)((u8 *)(p) + (o)))
extern s32 rsin();
extern s32 ratan2();
extern s32 rcos();
void func_80109C00(u8 *a, u8 *b, u8 *c)
{
    s16 dx, dz, dy, e, f;
    u16 h, bh, ah;
    u16 r;
    s32 ang, s, t, k;
    s32 m;
    s32 y;

    dx = U(a, 0x2E) - U(c, 0x2C);
    dz = U(a, 0x36) - U(c, 0x34);
    r = SquareRoot0(dx * dx + dz * dz);
    if (r > H(a, 0x80) + H(b, 0x80)) {
        return;
    }
    if (a[5] == 0xF) {
        m = 0;
    } else if (H(a, 0x17E) >= 0) {
        m = 0x48;
    } else {
        m = 0x24;
    }
    dy = U(a, 0x32) - U(c, 0x30);
    bh = U(b, 0x84); ah = U(a, 0x84); h = bh + (ah - m);
    if ((u16)(dy + h) > H(a, 0x86) - m * 2 + H(b, 0x86)) {
        return;
    }
    if (dy < 0) {
        dy = -dy;
        e = h;
        f = -h;
    } else {
        f = e = (U(b, 0x86) - bh) + (U(a, 0x86) - ah) - m;
    }
    ang = ratan2(-dz, dx);
    s = H(b, 0x80) + H(a, 0x80) - (s16)r;
    k = e - dy;
    if (s < k) {
        e = (rcos((s16)ang) * (H(a, 0x80) + H(b, 0x80))) >> 12;
        t = rsin((s16)ang) * (H(a, 0x80) + H(b, 0x80));
        H(a, 0x2E) = U(c, 0x2C) + e;
        H(a, 0x36) = U(c, 0x34) - (t >> 12);
        return;
    }
    if (f <= 0) {
        if (a[0x145] & 1) {
            return;
        }
        f_ApplyTombaSupportedContactState(a);
        if (a[0x78] == 0) {
            if (f_TestWrappedAngleSide((s16)ang, H(b, 0x56), 0) != 0) {
                a[0x16A] = 3;
            } else {
                a[0x16A] = 2;
            }
            f_SelectTombaContactAnimation6AOr6C(a, 0, 0);
        }
        W(a, 0x30) = (W(c, 0x30) + f - m) << 16;
        return;
    }
    y = W(c, 0x30) + f;
    D_1F800253 = 4;
    W(a, 0x30) = y << 16;
    if (a[0x145] == 1 && H(a, 0x4A) < 0) {
        H(a, 0x4A) = 0;
    }
}

extern u8 **g_ActorListA;
extern u8 g_ActorListACount;
extern s16 g_ActorListBCount_s16;
extern u8 g_ActorListBCount;
extern u8 g_ActorLoopCount2;
extern u8 g_ActorLoopCount_u8;
extern u8 **g_ActorListB;
void func_80109F08(void)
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
                        if (o[0x47] != 2) {
                            f_PushActorOutsidePartCylinder(e, o, *(u8 **)(o + 0xC0));
                        }
                        break;
                    case 0x18:
                        if (e[0] == 4 && func_800240FC(e) != 0) {
                            e[0x5E] = 1;
                            e[0] = 10;
                        }
                        break;
                    case 0x64:
                        if (e[2] == 0x65) {
                            func_80109314(e, o);
                        }
                        break;
                    }
                }
            }
        }
    }
}

void func_8010A0C8(u8 *a)
{
    u8 **l = g_ActorListA;
    u8 *e;

    g_ActorLoopCount_u8 = g_ActorListACount;
    while (g_ActorLoopCount_u8 != 0) {
        e = *l;
        g_ActorLoopCount_u8--;
        l++;
        if (e[0] & 1) {
            switch (e[2]) {
            case 0x49:
                if (f_TestActorCylinderOverlap(a, e) != 0) {
                    f_ApplyTombaStatusCommand(a, 1);
                    if (g_GameState.pad1[0x265] == 0) {
                        a[0x2B] = g_ContactAngle >> 4;
                        f_TryApplyTombaActorDamage(a, e, 1, 0);
                    }
                }
                break;
            case 0x4B:
                if (f_TestActorCylinderOverlap(a, e) != 0) {
                    a[0x2B] = g_ContactAngle >> 4;
                    f_TryApplyTombaActorDamage(a, e, 1, 0);
                }
                break;
            case 0x65:
                func_8010944C(a, e);
                break;
            }
        }
    }
}

extern u8 *g_ActiveWorldActors;
void func_8010A234(void)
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
            if (e[0] & 1) {
                switch (e[2]) {
                case 0x4B:
                    f_ResolveActiveColliderActorContact(p, e, 0);
                    break;
                case 0x65:
                    if (f_TestActorCylinderOverlap(p, e) != 0) {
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
                    break;
                }
            }
        }
    }
}

typedef struct { u8 pad[0x158]; u8 *f158; } St7E80_158;
extern St7E80_158 g_Tomba_St7E80_158;
void func_8010A3D8(void)
{
    u8 *a;
    u8 **p;
    u8 *b;
    u8 k;
    if (g_ActorListBCount_s16 == 0) {
        return;
    }
    a = g_ActiveWorldActors;
    if (a == NULL) {
        return;
    }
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
                        if ((k == 0 || b != g_Tomba_St7E80_158.f158) && b[0x47] != 2 && (k != 0 || b != g_Tomba_St7E80_158.f158)) {
                            f_ResolveActiveColliderPartContact(a, b, *(s32 *)(b + 0xC0), 0x1200);
                        }
                        break;
                    }
                }
            }
        }
    }
}

extern u8 g_Tomba[];
static inline void inl_list_8010A554(u8 *a)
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
            if (b[2] != 0x13) {
                if (b[2] == 0x17) {
                    if (b[0x47] == 2) {
                        func_801097FC(a, b, *(s32 *)(b + 0xC0));
                    } else {
                        f_ResolveActorAgainstPartCylinderContact(a, b, *(s32 *)(b + 0xC0));
                    }
                }
            } else {
                func_80109C00(a, b, *(s32 *)(b + 0xC4));
            }
        }
    }
}
void func_8010A554(void)
{
    u8 *g = g_Tomba;

    f_PrepareTombaCollisionFrame(g);
    switch (g[0]) {
    case 0:
    case 6:
        break;
    case 2:
        if (*(u32 *)(g + 0x158) < 2) {
            inl_list_8010A554(g);
        }
        break;
    case 1:
    case 3:
    case 4:
    case 5:
    case 7:
    default:
        f_ResolveTombaClass5ActorContacts(g);
        func_8010A0C8(g);
        if (*(u32 *)(g + 0x158) < 2) {
            inl_list_8010A554(g);
        }
        break;
    }
    func_8010A234();
    func_8010A3D8();
    func_80109F08();
    func_80109AE0(g);
}

void func_8010A788(void *a, u8 *b)
{
    if (b[0x47] == 2) {
        func_801097FC(a, b, *(void **)(b + 0xC0));
    } else {
        f_ResolveActorAgainstPartCylinderContact(a, b, *(void **)(b + 0xC0));
    }
}

extern u8 *D_800E7FD8;
void func_8010A7D0(u8 *a, u8 *b)
{
    if (b[0x47] != 2 && (a[2] != 0 || b != D_800E7FD8)) {
        f_ResolveActiveColliderPartContact(a, b, *(void **)(b + 0xC0), 0x1200);
    }
}

extern void *D_1F800080;
void func_8010A824(u8 *a, u8 *b)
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

void func_8010A8A0(u8 *a)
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
            case 0x17:
                if (e[0x47] == 2) {
                    func_801097FC(a, e, *(void **)(e + 0xC0));
                } else {
                    f_ResolveActorAgainstPartCylinderContact(a, e, *(void **)(e + 0xC0));
                }
                break;
            case 0x13:
                func_80109C00(a, e, *(void **)(e + 0xC4));
                break;
            }
        }
    }
}

extern u8 **g_ActorListBPrevious;
extern u8 g_ActorListBPreviousCount;
void *func_8010A988(u8 *a)
{
    u8 **l = g_ActorListBPrevious;
    u8 *p;

    g_ActorLoopCount_u8 = g_ActorListBPreviousCount;
    while (g_ActorLoopCount_u8 != 0) {
        p = *l;
        g_ActorLoopCount_u8--;
        l++;
        if ((p[0] & 1) && p[2] == 0x17 && p[0x47] != 2 && f_TestTombaSupportPointAgainstPartBounds(a, p, *(void **)(p + 0xC0)) != 0) {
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
    }
    return D_1F800080;
}

extern u8 D_800BF840;
extern u16 g_ButtonsHeld;
extern s16 g_ForwardButton;
extern s16 g_BackwardButton;
void func_8010AA94(u8 *a, u8 *b) {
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
extern u16 g_PurifiedAreas;
s32 func_8010AC84(u8 *a, u8 *b, s32 skip) {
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
            func_8010AA94(a, b);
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
            func_8010AA94(a, b);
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

extern u16 g_JumpButton;
s32 func_8010B0FC(u8 *a, u8 *b)
{
    u8 *e = *(u8 **)(a + 0x10);

    b[0x29] = 2;
    f_UpdateTombaSupportSwingMotion(a, 1);
    f_AdvanceActorSkeletalAnimation(a);
    if (f_ResolveTombaGroundTerrainContact(a) & 1) {
        H(a, 0x4A) = 0;
        H(a, 0x50) = 0;
        a[0x148] = 0;
        b[0x29] = 0;
        a[0x164] = 0;
        *(s32 *)(a + 0x158) = 0;
        a[5] = 0;
        a[6] = 0;
        f_SetTombaAnimationIfChanged(a, 2, 3);
        return 0;
    }
    if (a[0x169] == 0 && (g_ButtonsHeld & (g_JumpButton | 0x50))) {
        s32 s = (rcos(H(a, 0x56)) * H(a, 0x152)) >> 12;
        s32 c = rsin(H(a, 0x56)) * H(a, 0x152);
        H(a, 0x2E) = U(e, 0x2C) - s;
        H(a, 0x36) = U(e, 0x34) + (c >> 12);
        H(a, 0x32) = U(a, 0x64) + (U(e, 0x30) + U(a, 0x156));
        return g_ButtonsHeld;
    } else {
        s32 s = (rcos(H(a, 0x56)) * H(a, 0x152)) >> 12;
        s32 c = rsin(H(a, 0x56)) * H(a, 0x152);
        s16 r;
        s32 s2, c2;
        H(a, 0x2E) = U(e, 0x2C) - s;
        H(a, 0x36) = U(e, 0x34) + (c >> 12);
        r = (rsin(H(a, 0x58)) * H(a, 0x64)) >> 12;
        s2 = (rcos(H(a, 0x56)) * r) >> 12;
        c2 = rsin(H(a, 0x56)) * r;
        H(a, 0x2E) = U(a, 0x2E) - s2;
        H(a, 0x36) = U(a, 0x36) + (c2 >> 12);
        H(a, 0x32) = U(e, 0x30) + U(a, 0x156);
        H(a, 0x32) = U(a, 0x32) + ((rcos(H(a, 0x58)) * H(a, 0x64)) >> 12);
    }
    return 0;
}

extern s8 g_ScriptedAudioMixBoost_s8Array[];
extern u8 D_800BFA1A;
void func_8010B338(void *arg0) {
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
    if (!(D_800BFA1A & 1)) {
        f_BeginScriptedInteractionAudio(1, 5);
        f_StopVoicePlayback();
        M2C_FIELD(arg0, s8 *, 4) = 4;
    }
}

s32 func_8010B3DC(s32 arg0, s32 arg1) {
    s32 var_a3;
    void *temp_a1;

    temp_a1 = M2C_FIELD(arg0, void **, 0x158);
    var_a3 = 0;
    if ((M2C_FIELD(temp_a1, u8 *, 0xC) == 4) && (M2C_FIELD(temp_a1, u8 *, 2) == 0x17)) {
        var_a3 = func_8010AC84(arg0, (s32) temp_a1, arg1);
    }
    return var_a3;
}

s32 func_8010B42C(u8 *a)
{
    u8 *b = *(u8 **)(a + 0x158);

    if (b[0xC] != 4) {
        return 0;
    }
    if (b[2] != 0x16) {
        return 0;
    }
    return func_8010B0FC(a, b);
}

typedef struct { u16 lo; u16 hi; } Fix;
typedef struct {
    Fix at[3];
    Fix pos[3];
    s16 dir[3];
    u8 pad1E[0x2A];
    u8 m[0x20];
} Cam;
extern Cam g_Camera;
extern u16 g_CameraDistance;
#define U(p, o) (*(u16 *)((u8 *)(p) + (o)))
#define W(p, o) (*(s32 *)((u8 *)(p) + (o)))
void func_8010B474(u8 *a, u8 *b, s32 ang)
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
    c = &g_Camera;
    d = c->at[1].hi + h - c->pos[1].hi;
    if ((u16)(d + 10) >= 0x15) {
        W(c, 4) -= (d << 16) >> 3;
    } else {
        c->at[1].hi = c->pos[1].hi - h;
        a[0x66] |= 2;
    }
    x = U(b, 0x2E) + ((rcos(t) * dist) >> 12);
    z = U(b, 0x36) - ((rsin(t) * dist) >> 12) - g_Camera.at[2].hi;
    x = x - g_Camera.at[0].hi;
    t = ratan2(-z, x);
    dist = SquareRoot0(x * x + z * z);
    W(&g_Camera, 0) += rcos(t) * dist;
    W(&g_Camera, 8) -= rsin(t) * dist;
    if (dist < 0x191) {
        a[0x66] |= 1;
    }
}

extern u8 g_CameraUp;
extern s16 g_CameraDistance_s16_2;
extern u8 g_Camera_u8Array[];
void func_8010B698(u8 *a)
{
    u8 *g;
    u8 *m;

    switch (a[3]) {
    case 0:
        g_CameraUp = 2;
        H(a, 0x56) = 0;
        g_CameraDistance_s16_2 = -0x8CA;
        a[3]++;
        break;
    case 1:
        if (D_1F800246_u8 != 0) {
            a[0x64] |= 0x80;
            a[3]++;
            func_8010B474(a, g_Tomba, 0);
            f_ApproachCameraPositionAndRebuildView(a, a + 0x38);
        }
        break;
    case 2:
        if (D_1F800246_u8 == 0) {
            a[0x64] &= 0x7F;
            a[3]++;
            g_CameraUp = 2;
            H(a, 0x56) = 0;
            g_CameraDistance_s16_2 = -0x8CA;
            f_UpdateCameraFollowTomba();
            H(a, 0x68) = 0xC;
        } else {
            if (D_1F800246_u8 == 1) {
                func_8010B474(a, g_Tomba, 0);
            }
            f_ApproachCameraPositionAndRebuildView(a, a + 0x38);
        }
        break;
    case 3:
        if (--H(a, 0x68) == 0) {
            g = g_SceneState_u8Array;
            if (g[0x39] != 0) {
                g[1] = 0;
                g[0x39] = 0;
            }
            a[3] = 1;
        }
        break;
    }
    m = g_Camera_u8Array;
    if (H(m, 6) >= -0x7D0) {
    }
}

void func_8010B824(void) {
}

void func_8010B82C(void) {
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
extern Pos g_SceneState;
/* Walks one sentinel-terminated A0A placement table, allocates each actor, and copies its position, mode, and
 * lifecycle callback. The active table contains only the resident area-script actor; the alternate table is
 * empty. */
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
                g_SceneState.x = e->x;
                g_SceneState.y = e->y;
                g_SceneState.z = e->z;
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
extern ClutCycle D_8011937C[];
extern s8 D_801278CC[];
extern u8 g_TimeStopped;
/* Resets or advances five independent frame streams and uploads their selected 16-by-1 texture strips to VRAM
 * for the A0A battle scene. */
void f_UpdateEvilPigBattleTextureAnimation(s32 arg0) {
    ClutRect r;
    s32 i;
    ClutCycle *e;
    u8 *data;

    if (arg0 == 0) {
        s8 *p;
        i = 4;
        p = &D_801278CC[i];
        do {
            *p-- = 0;
        } while (--i >= 0);
        return;
    }
    e = D_8011937C;
    for (i = 0; i < 5; i++, e++) {
        if (--D_801278CC[i] <= 0) {
            if (e->ptr[0] == 0xFF) {
                e->ptr -= e->ptr[1];
            }
            data = e->clut + e->ptr[0] * 32;
            D_801278CC[i] = e->ptr[1];
            r.x = e->x;
            r.y = e->y;
            r.w = 16;
            r.h = 1;
            LoadImage(&r, data);
            e->ptr += 2;
        }
    }
}

/* Initializes the A0A Evil Pig battle scene, audio mix, texture animation, and intro effect; handles scene
 * handoff and child pruning; retires the controller during teardown. */
void f_UpdateEvilPigBattleSceneController(void *arg0) {
    u8 temp_v1;

    temp_v1 = M2C_FIELD(arg0, u8 *, 4);
    switch (temp_v1) {                              /* irregular */
    case 0:
        M2C_FIELD(arg0, u8 *, 4) = 1U;
        f_SpawnEvilPigBattleSceneActorsFromPlacementTable(arg0, 0U);
        f_UpdateEvilPigBattleTextureAnimation(0);
        f_ResetEvilPigBattleIntroEffects();
        f_ConfigureSoundEffectVoicePartitions(0);
        f_SetCommonAudioMixTarget(0x1FFF);
        return;
    case 1:
        if (f_UpdateInteriorSceneHandoff(arg0) != 0) {
            f_SpawnEvilPigBattleSceneActorsFromPlacementTable(arg0, M2C_FIELD(arg0, u8 *, 3));
        }
        f_PruneRetiredInteriorSceneChildren(arg0);
        f_StartEvilPigBattleIntroEffect();
        f_UpdateEvilPigBattleTextureAnimation(1);
        return;
    case 3:
        f_RetireSceneController(arg0);
        /* fallthrough */
    case 2:
        return;
    }
}

void func_8010BBB4(u8 *a, u8 *b, s32 ang)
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
    c = &g_Camera;
    d = c->at[1].hi + h - c->pos[1].hi;
    if ((u16)(d + 10) >= 0x15) {
        W(c, 4) -= (d << 16) >> 3;
    } else {
        c->at[1].hi = c->pos[1].hi - h;
        a[0x66] |= 2;
    }
    x = U(b, 0x2E) + ((rcos(t) * dist) >> 12);
    z = U(b, 0x36) - ((rsin(t) * dist) >> 12) - g_Camera.at[2].hi;
    x = x - g_Camera.at[0].hi;
    t = ratan2(-z, x);
    dist = SquareRoot0(x * x + z * z);
    W(&g_Camera, 0) += rcos(t) * dist;
    W(&g_Camera, 8) -= rsin(t) * dist;
    if (dist < 0x191) {
        a[0x66] |= 1;
    }
}

extern void *g_EvilPigIntroPickupModelsByArea[];
extern u8 *D_1F800248;
#define W(p, o) (*(s32 *)((u8 *)(p) + (o)))
/* Initializes the current area's indexed Pig Bag display model, keeps it positioned relative to Tomba during
 * the offering sequence, then launches and retires it when the bag is consumed. */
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
            H(a, 0x56) = f_CalculateYawFromPositionToPoint(a + 0x2C, (s16)g_Camera.at[0].hi, (s16)g_Camera.at[2].hi) - 0x400;
            H(a, 0x58) = 0;
            H(a, 0x4A) = 0;
            **(s16 **)(a + 0xC0) = 0x28;
        }
        break;
    case 1:
        H(a, 0x56) = f_CalculateYawFromPositionToPoint(a + 0x2C, (s16)g_Camera.at[0].hi, (s16)g_Camera.at[2].hi) - 0x400;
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

#define H(p, o) (*(s16 *)((u8 *)(p) + (o)))
/* Tests Tomba's active collision volume against the Evil Pig's horizontal radius and vertical bounds. Returns
 * true when the two actor volumes overlap. */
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
/* Consumes the current area's 16-byte attack-selector stream, chooses its health-band row, and initializes
 * the selected A0A attack state. */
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
extern SelPt D_8011BA78_SelPtArray[];
extern u8 g_Tomba_zone;
extern u8 D_1F80025C[];
extern u16 g_TombaX_u16;
extern u16 g_TombaY_u16;
extern u16 g_TombaZ_u16;
/* Scans 41 A0A arena target points, applies area-specific planar or 3D filtering, retains the four nearest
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
        for (i = 0; i < 0x29; i++) {
            if (fl) {
                if (g_Tomba_zone == 1) {
                    if (D_8011BA78_SelPtArray[i].f != 1) {
                        continue;
                    }
                } else if (D_8011BA78_SelPtArray[i].f == 1) {
                    continue;
                }
            }
            dx = g_TombaX_u16 - D_8011BA78_SelPtArray[i].x;
            dz = g_TombaZ_u16 - D_8011BA78_SelPtArray[i].z;
            d = SquareRoot0(dx * dx + dz * dz);
            dy = g_TombaY_u16 - 0x190;
            if (d < 0x640 && dy < D_8011BA78_SelPtArray[i].y) {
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
        for (i = 0; i < 0x29; i++) {
            if (fl) {
                if (g_Tomba_zone == 1) {
                    if (D_8011BA78_SelPtArray[i].f != 1) {
                        continue;
                    }
                } else if (D_8011BA78_SelPtArray[i].f == 1) {
                    continue;
                }
            }
            dx = g_TombaX_u16 - D_8011BA78_SelPtArray[i].x;
            dy = g_TombaY_u16 - D_8011BA78_SelPtArray[i].y;
            dz = g_TombaZ_u16 - D_8011BA78_SelPtArray[i].z;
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
extern ArenaPt D_8011BA78[];
extern s16 g_TombaX;
extern s16 g_TombaZ;
extern s16 g_TombaY;
extern s16 g_GroundHeight;
extern u8 D_1F80025B;
/* Runs the Evil Pig relocation attack: fades or launches the Pig out, selects an arena target, repositions it
 * with area-specific height correction, restores visibility, and routes the next attack state. */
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
            t = D_8011BA78; e = &t[k];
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
            t2 = D_8011BA78; e2 = &t2[k];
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
            t3 = D_8011BA78; e3 = &t3[k];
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
                g = (u8 *)&g_SceneState;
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
extern s32 D_8011BCE0[];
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
/* Runs the directional Evil Pig rush state, including facing selection, launch animation/effect, terrain
 * contact, deceleration, Tomba overlap response, and next-attack routing. */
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
            f_SpawnTransientEffect(D_8011BCE0[g_GameState.area - 10], 0);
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

/* Runs a timed Evil Pig animation and sound state that faces Tomba, interrupts on overlap near its endpoint,
 * and otherwise returns to attack selection. */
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
extern u8 g_CameraState_u8Array[];
/* Handles the Evil Pig's hit/capture lifecycle with Tomba: collision damage, camera focus, scripted movement,
 * model scaling, control locks, Water Pig handling, and transition into the capture controller. */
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
                u8 *g = (u8 *)&g_SceneState;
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
            /* fallthrough */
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
            /* fallthrough */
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
                u8 *g = (u8 *)&g_SceneState;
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
                func_8010BBB4(g_CameraState_u8Array, a, H(a, 0x6A));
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
            func_8010BBB4(g_CameraState_u8Array, a, H(a, 0x6A));
            break;
        }
        case 3:
            a[1] = 2;
            H(a, 0xB8) = 0x1000;
            H(a, 0xBA) = 0x1000;
            H(a, 0xBC) = 0x1000;
            func_8010BBB4(g_CameraState_u8Array, a, H(a, 0x6A));
            break;
        case 4:
        case 6:
            if (a[6] == 6) {
                func_8010BBB4(g_CameraState_u8Array, a, H(a, 0x6A));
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

extern u8 *D_1F80024C_u8Ptr;
extern u8 *D_1F800260;
extern u16 g_GroundYaw;
extern u16 g_GroundPitch;
/* Tracks the linked Evil Pig, queries the arena floor, derives shadow position and scale from height, and
 * retires when the owning Pig is no longer active. */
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

#define P(p, o) (*(u8 **)((u8 *)(p) + (o)))
extern u8 g_TombaCutsceneControl;
extern u8 g_InteriorTransitionGate;
extern u8 D_801193B8[];
extern s16 D_8011AD8C[];
extern s32 g_EvilPigBagItemsByArea[];
void f_UpdateEvilPigBagDisplayActor(u8 *a);
/* Runs the pre-fight Tomba presentation that raises the area-indexed Pig Bag, removes item 0x17..0x1C with
 * its native message, animates the bag actor, and advances the scripted battle camera. */
void func_8010E7A4(u8 *a)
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
            f_SetCameraTransform(g_CameraState_u8Array, D_801193B8);
            t = &D_8011AD8C[H(a, 0x6A) * 3];
            U(a, 0x2E) = t[0];
            U(a, 0x32) = t[1];
            U(a, 0x36) = t[2];
            H(a, 0x6A)++;
            f_SetCameraMode(7);
        }
        break;
    }
}

typedef struct {
    s16 x, y, z;
} V3;
/* Runs A0A attack state 5: turns toward the arena center, plays animation 0x0C, emits transient effect 0xB06
 * at an actor-relative point, then faces Tomba and returns to the attack router or capture state. */
void f_UpdateEvilPigCenterEffectAttack(u8 *a)
{
    s16 t;
    s16 k;
    V3 v;

    if (g_UsingItem != 0) {
        return;
    }
    switch (a[6]) {
    case 0:
        if (f_TestTombaOverlapsEvilPig(a) != 0) {
            goto hit;
        }
        k = f_CalculateYawFromPositionToPoint(a + 0x2C, 0x12C0, 0x1162) & 0xFFF;
        t = f_StepWrappedAngleToward(k, H(a, 0x56), 0x80);
        H(a, 0x56) = t;
        if (t == k) {
            a[6]++;
            f_SetActorAnimationIfChanged(a, 0xC, 6);
        }
        break;
    case 1:
        if (U(*(u8 **)(a + 0x38), 2) == 0xA) {
            a[6]++;
            f_PlaySoundEffect(0x86, 0, 0);
            v.x = U(*(u8 **)(a + 0xDC), 0x2C);
            v.y = U(*(u8 **)(a + 0xDC), 0x30);
            v.z = U(*(u8 **)(a + 0xDC), 0x34);
            f_SpawnTransientEffectAtShortPosition(0xB06, &v, 0);
        }
        break;
    case 2:
        if (a[0x79] == 1) {
            a[6]++;
            f_SetActorAnimationIfChanged(a, 0, 6);
            H(a, 0x40) = 6;
        }
        break;
    case 3:
        if (--H(a, 0x40) == 0) {
            H(a, 0x40) = 0x46;
            a[6]++;
        }
        H(a, 0x56) = f_StepWrappedAngleToward((s16)f_CalculateYawFromPositionToPoint(a + 0x2C, g_TombaX, g_TombaZ), H(a, 0x56), 0x80);
        break;
    case 4:
        if (f_TestTombaOverlapsEvilPig(a) != 0) {
        hit:
            a[0] = 2;
            f_SetActorAnimationIfChanged(a, 3, 4);
            f_SelectNextEvilPigAttack(a);
            a[5] = 1;
            a[6] = 1;
            a[7] = 0;
            break;
        }
        if (--H(a, 0x40) == 0) {
            if (H(a, 0x64) != 2) {
                a[5] = 0;
            }
            a[6] = 0;
            H(a, 0x64) = 0;
        }
        H(a, 0x56) = f_StepWrappedAngleToward((s16)f_CalculateYawFromPositionToPoint(a + 0x2C, g_TombaX, g_TombaZ), H(a, 0x56), 0x80);
        break;
    }
}

static inline s16 leap_pitch(u8 *a, s16 x, s16 y, s16 z)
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
/* Runs A0A attack state 6: chooses a side relative to Tomba, computes a bounded launch angle, performs an
 * arcing terrain-aware movement, emits its linked effect, then returns to the attack router or capture state. */
void f_UpdateEvilPigLeapingAttack(u8 *a)
{
    s32 k;
    s32 g;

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
        if (a[0xBE] == 0) {
            k = U(a, 0x60) & 0xFFF;
        } else {
            k = (U(a, 0x60) + 0x800) & 0xFFF;
        }
        H(a, 0x56) = f_StepWrappedAngleToward(k, H(a, 0x56), 0x100);
        if (H(a, 0x56) == k) {
            f_SetActorAnimationIfChanged(a, 0xD, 4);
            a[6]++;
            H(a, 0x44) = 0;
            {
                s16 t = leap_pitch(a, g_TombaX, *(u16 *)&g_TombaY_s16 + 0xC8, g_TombaZ);
                s16 m = t;
                if (t < 0x200) {
                    m = 0x200;
                } else if (t > 0x400) {
                    m = 0x400;
                }
                H(a, 0x70) = m;
                H(a, 0x62) = m >> 1;
            }
        }
        break;
    case 2:
        H(a, 0x58) = f_StepWrappedAngleToward(H(a, 0x62), H(a, 0x58), 0x80);
        if (a[0xBE] == 0) {
            k = U(a, 0x60) & 0xFFF;
        } else {
            k = (U(a, 0x60) + 0x800) & 0xFFF;
        }
        H(a, 0x44) -= 0x80;
        if (H(a, 0x44) < -0x1600) {
            H(a, 0x44) = -0x1600;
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
        if (a[0x79] == 1) {
            func_801185FC(a, 0);
            a[6]++;
            H(a, 0x44) = 0;
            f_SetActorAnimationIfChanged(a, 0xE, 4);
            H(a, 0x40) = 0x28;
        }
        break;
    case 3:
        if (H(a, 0x40) % 10 == 0) {
            f_PlaySoundEffect(0x30, -0xC, 0);
        }
        if (H(a, 0x40) < 0x14 && f_TestTombaOverlapsEvilPig(a) != 0) {
            a[0] = 2;
            f_SetActorAnimationIfChanged(a, 3, 4);
            f_SelectNextEvilPigAttack(a);
            a[5] = 1;
            a[6] = 1;
            a[7] = 0;
            break;
        }
        if (H(a, 0x40) == 0) {
            H(a, 0x58) = f_StepWrappedAngleToward(0, H(a, 0x58), 0x80);
            if (a[0x79] == 1) {
                if (H(a, 0x64) != 2) {
                    a[5] = 0;
                    a[6] = 0;
                } else {
                    a[6] = 0;
                }
                H(a, 0x64) = 0;
                f_SetActorAnimationIfChanged(a, 0, 3);
                H(a, 0x58) = 0;
            }
        } else {
            H(a, 0x40)--;
        }
        break;
    }
}

extern u8 g_FileTable_u8Array[];
extern u8 D_8011BDD8[];
extern u8 D_8011BCF8[];
extern u8 D_80127A84[];
extern u8 D_8002AB5C[];
void f_UpdateEvilPigShadowActor();
void f_UpdateEvilPigBattleIntroduction();
static inline void set_state(u8 *a, void *fn)
{
    a[0x7B] = 0;
    *(void **)(a + 0x1C) = fn;
    a[5] = 0;
    f_SetActorAnimation(a, 0, 0);
}
/* Main A0A Evil Pig lifecycle. Initializes the Pig and shadow, runs the first-fight introduction when
 * required, selects area/health-indexed attacks, dispatches its six combat states, and hands collision to the
 * hit/capture state machine. */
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
            if (f_InitializeMultiPartActorModel(a, 0x11, *(void **)(t + 0x48), D_8011BDD8) != 0) {
                break;
            }
            H(a, 0x80) = 0x5A;
            H(a, 0x82) = 0xB4;
            H(a, 0x84) = 0xAA;
            H(a, 0x86) = 0x10E;
            a[0x1B] = 0;
            H(a, 0x58) = 0;
            H(a, 0x56) = 0;
            H(a, 0x54) = 0;
            a[0x47] = 0;
            H(a, 0x40) = 0;
            a[0x29] = 0;
            a[0x5E] = 0;
            a[1] = 0;
            a[0x1A] = 0x80;
            a[0x19] = 0x80;
            a[0x18] = 0x80;
            a[0xD] |= 1;
            {
                u8 *e = f_SpawnTransientEffect(0xB01, -0x1E);
                if (e != NULL) {
                    *(u8 **)(e + 0x10) = a;
                }
            }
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
            if (D_800BFA1A & 1) {
                *(void **)(a + 0x7C) = D_80127A84;
                a[5]++;
                break;
            }
            a[0] = 8;
            a[0xBE] = 0;
            f_InitializeActorScript(a, D_80127A84, D_8011BCF8);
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
            H(a, 0x6E) = 3;
            a[0x2A] = 0;
            f_SetActorAnimation(a, 0, 0);
            a[0] = 2;
            H(a, 0x56) = f_CalculateYawFromPositionToPoint(a + 0x2C, g_TombaX, g_TombaZ);
            break;
        }
        break;
    case 1:
        a[1] = 1;
        H(a, 0x80) = 0x5A;
        H(a, 0x82) = 0xB4;
        H(a, 0x84) = 0xAA;
        H(a, 0x86) = 0x10E;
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
                f_UpdateEvilPigCenterEffectAttack(a);
                break;
            case 6:
                f_UpdateEvilPigLeapingAttack(a);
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
        f_UpdateEvilPigHitAndCaptureState(a, pl);
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void f_UpdateEvilPigBattleActor();
/* Runs the first-entry camera path and Pig Bag offering, advances the Pig into its starting state, restores
 * the normal battle callback, and records EvilPigFightsStarted bit 1. */
void f_UpdateEvilPigBattleIntroduction(u8 *a)
{
    s16 *t;

    switch (a[5]) {
    case 0:
        func_8010E7A4(a);
        break;
    case 1:
        if (H(a, 0x6A) != -1) {
            f_SetCameraTransform(g_CameraState_u8Array, D_801193B8 + H(a, 0x6A) * 12);
            t = &D_8011AD8C[H(a, 0x6A) * 3];
            U(a, 0x2E) = t[0];
            U(a, 0x32) = t[1];
            U(a, 0x36) = t[2];
            H(a, 0x6A)++;
            if (*(s16 *)(D_801193B8 + H(a, 0x6A) * 12) == 0) {
                H(a, 0x6A) = -1;
            }
        }
        switch (a[6]) {
        case 0:
            a[1] = 1;
            if (H(a, 0x6A) >= 0xFB) {
                f_SpawnTransientEffect(0xB03, 0);
                f_SpawnTransientEffect(0xB04, 0);
                a[6]++;
            }
            break;
        case 1:
            H(a, 0x56) += 0x100;
            if (H(a, 0x6A) >= 0x12C) {
                a[6]++;
            }
            break;
        case 2:
            H(a, 0x56) = f_StepWrappedAngleToward((s16)f_CalculateYawFromPositionToPoint(a + 0x2C, g_TombaX, g_TombaZ), H(a, 0x56), 0x80);
            if (H(a, 0x6A) == -1) {
                a[0x70] = 2;
                a[6]++;
            }
            break;
        case 3:
            f_RunActorScriptInterpreter(a);
            if ((s8)a[0x70] <= 0) {
                a[6]++;
            }
            break;
        case 4:
        {
            u8 *g;
            *(void **)(a + 0x1C) = f_UpdateEvilPigBattleActor;
            a[5] = 1;
            f_RestorePreviousCameraMode();
            f_EndScriptedInteractionAudio();
            g = (u8 *)&g_GameState;
            H(a, 0x58) = 0;
            g[0x1AA] |= 1;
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
extern u8 D_8011BF14_u8;
extern u8 D_8011BF16_u8;
extern u8 D_8011BF1A_u8;
u32 *func_8010F97C(u32 *f, u32 *ot, s32 n)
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
                            ((u8 *)&p->uv0)[0] += D_8011BF14_u8;
                            ((u8 *)&p->uv1)[0] += D_8011BF14_u8;
                            ((u8 *)&p->uv2)[0] += D_8011BF14_u8;
                            ((u8 *)&p->uv0)[1] += D_8011BF16_u8;
                            ((u8 *)&p->uv1)[1] += D_8011BF16_u8;
                            ((u8 *)&p->uv2)[1] += D_8011BF16_u8;
                        }
                        if (mode & 8) {
                            ((u8 *)&p->uv0)[0] += D_8011BF1A_u8;
                            ((u8 *)&p->uv1)[0] += D_8011BF1A_u8;
                            ((u8 *)&p->uv2)[0] += D_8011BF1A_u8;
                            ((u8 *)&p->uv0)[1] += D_8011BF16_u8;
                            ((u8 *)&p->uv1)[1] += D_8011BF16_u8;
                            ((u8 *)&p->uv2)[1] += D_8011BF16_u8;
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
u32 *func_8010FD74(u32 *f, u32 *ot, s32 n)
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
                                ((u8 *)&p->uv0)[0] += D_8011BF14_u8;
                                ((u8 *)&p->uv1)[0] += D_8011BF14_u8;
                                ((u8 *)&p->uv2)[0] += D_8011BF14_u8;
                                ((u8 *)&p->uv3)[0] += D_8011BF14_u8;
                                ((u8 *)&p->uv0)[1] += D_8011BF16_u8;
                                ((u8 *)&p->uv1)[1] += D_8011BF16_u8;
                                ((u8 *)&p->uv2)[1] += D_8011BF16_u8;
                                ((u8 *)&p->uv3)[1] += D_8011BF16_u8;
                            }
                            if (mode & 8) {
                                ((u8 *)&p->uv0)[0] += D_8011BF1A_u8;
                                ((u8 *)&p->uv1)[0] += D_8011BF1A_u8;
                                ((u8 *)&p->uv2)[0] += D_8011BF1A_u8;
                                ((u8 *)&p->uv3)[0] += D_8011BF1A_u8;
                                ((u8 *)&p->uv0)[1] += D_8011BF16_u8;
                                ((u8 *)&p->uv1)[1] += D_8011BF16_u8;
                                ((u8 *)&p->uv2)[1] += D_8011BF16_u8;
                                ((u8 *)&p->uv3)[1] += D_8011BF16_u8;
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
typedef struct { u8 a, b; } T2BytePair;
extern s16 D_8011BF1C;
extern s16 D_8011BF1E;
extern T2BytePair D_8011BF20[];
extern s16 D_8011BF14;
extern s16 D_8011BF16;
extern u16 D_8011BF18;
extern s16 D_8011BF1A;
void func_8011024C(PartList *a)
{
    u16 *p = a->list;
    u16 *end;
    void *ot;
    u32 *tbl;
    u32 *e;
    u32 v;
    void *r;
    T2BytePair *q;
    T2BytePair *base;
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
        r = func_8010F97C(e + 1, ot, v & 0xFF);
        v >>= 16;
        func_8010FD74(r, ot, v & 0xFF);
    }
    D_8011BF18 = (D_8011BF18 - 1) & 0x3F;
    if (--D_8011BF1C < 0) {
        D_8011BF1E++;
        if (D_8011BF1E >= 6) {
            D_8011BF1E = 0;
        }
        D_8011BF1C = 3;
    }
    base = D_8011BF20;
    q = &base[D_8011BF1E];
    D_8011BF14 = q->a + D_8011BF18;
    D_8011BF1A = q->a;
    D_8011BF16 = q->b;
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
#define T2_ldv1p(r0)                                                                                                   \
    __asm__ volatile("lw $12, 0x24(%0);"                                                                               \
                     "lwc2 $0, 0x28(%0);"                                                                              \
                     "srl $12, $12, 16;"                                                                               \
                     "mtc2 $12, $1"                                                                                    \
                     :                                                                                                 \
                     : "r"(r0)                                                                                         \
                     : "$12")
#define T2_rtpt() __asm__ volatile(".word 0x4A280030")
#define T2_rtps() __asm__ volatile(".word 0x4A180001")
#define T2_nclip() __asm__ volatile(".word 0x4B400006")
#define T2_avsz3() __asm__ volatile(".word 0x4B58002D")
#define T2_avsz4() __asm__ volatile(".word 0x4B68002E")
#define T2_stflg(r0) __asm__ volatile("cfc2 $12, $31;" "nop;" "sw $12, 0( %0 )" : : "r"(r0) : "$12", "memory")
#define T2_stopz(r0) __asm__ volatile("swc2 $24, 0( %0 )" : : "r"(r0) : "memory")
#define T2_stotz(r0) __asm__ volatile("swc2 $7, 0( %0 )" : : "r"(r0) : "memory")
#define T2_stsxy(r0) __asm__ volatile("swc2 $14, 0( %0 )" : : "r"(r0) : "memory")
#define T2_stsxy3_gt4(r0)                                                                                              \
    __asm__ volatile("swc2 $12, 8( %0 );" "swc2 $13, 20( %0 );" "swc2 $14, 32( %0 )" : : "r"(r0) : "memory")
#define T2_stsxy3_gt3(r0)                                                                                              \
    __asm__ volatile("swc2 $12, 8( %0 );" "swc2 $13, 20( %0 );" "swc2 $14, 32( %0 )" : : "r"(r0) : "memory")
#define T2_stsz0(r0) __asm__ volatile("swc2 $16, 0( %0 )" : : "r"(r0) : "memory")
#define T2_stsz1(r0) __asm__ volatile("swc2 $17, 0( %0 )" : : "r"(r0) : "memory")
#define T2_stsz2(r0) __asm__ volatile("swc2 $18, 0( %0 )" : : "r"(r0) : "memory")
#define T2_stsz3(r0) __asm__ volatile("swc2 $19, 0( %0 )" : : "r"(r0) : "memory")
u32 *func_801103F4(u32 *f, u32 *ot, s32 n)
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

u32 *func_80110698(u32 *f, u32 *ot, s32 n)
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

void func_801109CC(u32 *p, void *b)
{
    u32 lo = *p;
    u32 packed;

    packed = lo;
    lo = packed & 0xFFFF;
    p += 4;
    func_80110698(func_801103F4(p, b, lo), b, packed >> 16);
}

typedef struct {
    s16 vx, vy, vz, pad;
} T2SVec;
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
void func_80110A14(u8 *a)
{
    T2SVec v0, v1, v2;
    T2CamD0 *c = &g_Camera_T2CamD0;
    s32 ang, r, dx, dz;
    u16 t;

    D_800A3F90 = 0x5000;
    t = c->ry;
    D_800A3F94 = 0x25E;
    ang = (-(s16)t - D_800A3F94) & 0xFFF;
    v0.vx = c->x;
    v0.vy = c->y;
    v1.vx = v0.vx + ((rsin(ang) * D_800A3F90) >> 12);
    v1.vy = v0.vy + ((rcos(ang) * D_800A3F90) >> 12);
    ang = (D_800A3F94 - (s16)c->ry) & 0xFFF;
    v2.vx = v0.vx + ((rsin(ang) * D_800A3F90) >> 12);
    v2.vy = v0.vy + ((rcos(ang) * D_800A3F90) >> 12);
    r = abs(rsin(c->rx));
    dx = (rsin(-(s16)c->ry) * r) >> 12;
    dz = (rcos(-(s16)c->ry) * r) >> 12;
    dx = (dx * D_800A3F90 * 5) >> 16;
    dz = (dz * D_800A3F90 * 5) >> 16;
    v1.vx -= dx;
    v0.vx -= dx;
    v1.vy -= dz;
    v0.vy -= dz;
    v2.vx -= dx;
    v2.vy -= dz;
    v0.vx /= 640;
    v0.vy /= 640;
    v1.vx /= 640;
    v1.vy /= 640;
    v2.vx /= 640;
    v2.vy /= 640;
    a[6] = 0;
    func_80110CF8(a, &v0, &v1, &v2);
}

typedef struct {
    s16 vx, vy;
} T2Pt16;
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
void func_80110CF8(u8 *g, T2Pt16 *p0, T2Pt16 *p1, T2Pt16 *p2)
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
void func_80111238(u8 *a)
{
    u16 *p = g_FileTableEntry8;
    u16 t;

    *(u16 **)(a + 0xC) = p;
    *(u16 *)(a + 8) = p[0];
    t = p[1];
    a[7] = 0;
    *(u16 *)(a + 0xA) = t;
}

extern u8 D_8011BF30[];
void func_80111264(u8 *a)
{
    u8 *o = *(u8 **)(a + 0x10);
    s32 w;

    switch (a[4]) {
    case 0:
        H(a, 0x48) = 0xC0;
        H(a, 0x4A) = 0xC0;
        H(a, 0x32) = -0xA;
        a[4] = 1;
    case 1:
        w = W(a, 0x38);
        W(a, 0x34) = w;
        if (w == 0) {
            W(a, 0x38) = (s32)D_8011BF30;
            W(a, 0x34) = (s32)D_8011BF30;
        }
        H(a, 0x2C) = U(o, 0x2E) + ((H(W(o, 0xC0), 0x1A) * 5) >> 8);
        H(a, 0x2E) = U(o, 0x32) + ((H(W(o, 0xC0), 0x20) * 5) >> 8);
        H(a, 0x30) = U(o, 0x36) + ((H(W(o, 0xC0), 0x26) * 5) >> 8);
        a[7] = 0x80 - o[0x18];
        if (o[4] < 2) {
            a[1] = o[1];
        }
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

typedef struct {
    u8 v[0x30];
} T113A0;
extern T113A0 D_80109198;
void func_801113A0(u8 *a)
{
    T113A0 tbl = D_80109198;
    s32 s;
    s32 c;

    switch (a[4]) {
    case 0:
        a[4] = 1;
        a[7] = 0;
        H(a, 0x4C) = -0x200;
        s = rcos(H(a, 0x4A));
        c = rsin(H(a, 0x4A));
        s = (s * 200) >> 12;
        c = (c * 200) >> 12;
        H(a, 0x2C) += s;
        H(a, 0x30) += c;
        H(a, 0x2E) -= 0x50;
    case 1:
        W(a, 0x50) = *(s32 *)&tbl.v[a[7] * 4];
        a[7]++;
        if (a[7] >= 0xC) {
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

#define gte_ldfcdir(r0, r1, r2) __asm__ volatile("ctc2	%0, $21;" "ctc2	%1, $22;" "ctc2	%2, $23" : : "r"(r0), "r"(r1), "r"(r2))
typedef struct {
    u8 b[4];
} T2Bytes4;
extern T2Bytes4 D_801091C8;
extern s32 D_1F800090[];
void func_80111564(u8 *a)
{
    T2Bytes4 c;
    s32 *d;
    u8 *s;
    s32 k;
    u8 *m;
    u8 *cam;

    c = D_801091C8;
    d = D_1F800090;
    s = *(u8 **)(a + 0x3C);
    if (s == NULL) {
        return;
    }
    k = s[0];
    if (k & 0x80) {
        W(a, 0x40) = 0;
        k &= 0x7F;
    } else {
        *(u8 **)(a + 0x40) = s + 1;
    }
    m = (*(u8 ***)(a + 0x50))[k];
    gte_ldfcdir(0, 0, 0);
    *d = 0;
    c.b[0] = a[0x54];
    c.b[1] = a[0x58];
    cam = g_Camera_u8Array;
    H(a, 0x4A) = ratan2(H(a, 0x2C) - H(cam, 2), H(a, 0x30) - H(cam, 0xA));
    f_SetEffectRenderTransform(a + 0x2C, &c, a + 0x48);
    f_DrawPackedGouraudQuadStream(m, 0, H(a, 0x32), 0);
}

typedef struct { u8 a, b, c, d; } Ent;
void func_80111670(u8 *a)
{
    Ent *e;
    s32 i;
    u8 *base = a + 0x34;

    switch (a[4]) {
    case 0:
        e = (Ent *)base;
        *(s16 *)(a + 0x2C) = 0x12E0;
        *(s16 *)(a + 0x2E) = -0x4A5;
        *(s16 *)(a + 0x30) = 0x11A0;
        for (i = 0; i < 0x15; i++) {
            e[i].a = (rand() & 0x7F) + 0x20;
            e[i].b = rand();
            e[i].c = 0;
            e[i].d = 0xFF;
        }
        a[4] = 1;
        a[7] = 0x32;
    case 1:
        if (--a[7] == 0xFF) {
            a[4] = 2;
            break;
        }
        e = (Ent *)base;
        for (i = 0; i < 0x15; i++) {
            e[i].c += 2;
            e[i].d -= ((rand() >> 10) & 3) + 2;
        }
        a[1] = 1;
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

#define gte_ldv0m(p) __asm__ volatile("lwc2	$0, %0;" "lwc2	$1, %1" : : "m"(((s32 *)(p))[0]), "m"(((s32 *)(p))[1]))
extern u32 *g_UiPrimitiveCursor_u32Ptr_2;
extern u32 *g_RenderOrderingTables;
extern s32 D_1F800080_s32;
void func_801117C8(u8 *a0)
{
    u8 *a = a0;
    u32 *p = g_UiPrimitiveCursor_u32Ptr_2;
    s32 *sz = &D_1F800080_s32;
    s16 v[4];
    Ent *e;
    s32 i;
    s32 ang;
    s32 r, s, c;
    u32 *ot;
    u8 *base;

    f_SetEffectProjectionTransform(6);
    base = a + 0x34;
    gte_ldv0m(a + 0x2C);
    if (f_ProjectEffectPointToScreenAndDepth(-0x14) == 0) {
        e = (Ent *)base;
        for (i = 0; i < 0x15; i++) {
            r = e[i].c << 4;
            s = rcos(i * 0xC3) * e[i].b;
            c = rsin(i * 0xC3) * e[i].b;
            v[0] = H(a, 0x2C) + ((s * r) >> 19);
            v[2] = H(a, 0x30) + ((c * r) >> 19);
            v[1] = H(a, 0x2E) - ((rsin(r) * e[i].a) >> 8);
            gte_ldv0(v);
            gte_rtps();
            gte_stsxy(p + 2);
            do {
                p[1] = e[i].d | 0x68000000;
            } while (0);
            ot = &g_RenderOrderingTables[*sz];
            do {
                p[0] = *ot | 0x02000000;
            } while (0);
            do {
                do {
                    *ot = (u32)p;
                } while (0);
            } while (0);
            p += 3;
        }
        g_UiPrimitiveCursor_u32Ptr_2 = p;
    }
}

extern u8 *g_FileTableEntry12;
void func_80111980(u8 *a)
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
            e[i].b = rand();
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
        *(u8 **)(a + 0x3C) = b + h[4];
        *(u8 **)(a + 0x34) = b + h[6];
        *(u8 **)(a + 0x38) = b + h[5];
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
    s16 x, y, z;
} T2Vec3s;
extern s32 g_RenderOrderingTables_s32;
void func_80111B68(u8 *a)
{
    T2Bytes4 c;
    T2Vec3s pos, rot;
    s32 i = 0;
    u8 *e = a + 0x50;
    s32 ang;
    s32 r, sx, sz, k, o;

    c = D_801091C8;
    ang = H(a, 0x4C);
    do {
        r = e[i * 4 + 2] * 16;
        sx = rcos(ang) * e[i * 4 + 1];
        sz = rsin(ang) * e[i * 4 + 1];
        pos.x = U(a, 0x2C) + ((sx * r) >> 22);
        pos.z = U(a, 0x30) + ((sz * r) >> 22);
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
            f_DrawModelPrimitiveStreamForCurrentArea(W(a, 0x3C), g_RenderOrderingTables_s32, 0);
        } else if (k == 1) {
            f_DrawModelPrimitiveStreamForCurrentArea(W(a, 0x34), g_RenderOrderingTables_s32, 0);
        } else {
            f_DrawModelPrimitiveStreamForCurrentArea(W(a, 0x38), g_RenderOrderingTables_s32, 0);
        }
        i++;
        ang += 0x124;
    } while (i < 14);
}

typedef struct { s16 x, y, z, pad; } SVecD3C;
extern u8 D_8011C198[];
void func_80111D3C(u8 *a)
{
    u8 *b = a + 0x50;
    u8 *p;
    s32 r;
    u8 t7;

    switch (a[4]) {
    case 0:
        H(b, 0) = U(a, 0x2C);
        H(b, 2) = U(a, 0x2E);
        H(b, 4) = U(a, 0x30);
        H(b, 6) = -0x8FC - (H(a, 0x2E) + 0x29D) / 2;
        if (H(b, 6) > -0x190) {
            H(b, 6) = -0x190;
        }
        H(b, 8) = 0;
        H(b, 0xA) = 0x66;
        H(b, 0xC) = 0;
        H(a, 0x48) = 0;
        H(a, 0x4A) = 0;
        H(a, 0x4C) = 0;
        H(a, 0x4A) = -ratan2(0x11A0 - H(b, 4), 0x12E0 - H(b, 0));
        p = (u8 *)f_SpawnTransientEffectAtShortPosition(0xB02, a + 0x2C, 0);
        if (p != 0) {
            H(p, 0x48) = 0x200;
            H(p, 0x4A) = U(a, 0x4A);
            H(p, 0x4C) = 0;
        }
        a[4] = 1;
    case 1:
        if ((W(a, 0x34) = W(a, 0x38)) == 0) {
            W(a, 0x34) = W(a, 0x38) = (s32)D_8011C198;
        }
        H(a, 0x2C) = U(b, 0) + ((H(b, 8) * (0x12E0 - H(b, 0))) >> 11);
        H(a, 0x2E) = U(b, 2) + ((H(b, 8) * (-0x29D - H(b, 2))) >> 11);
        H(a, 0x30) = U(b, 4) + ((H(b, 8) * (0x11A0 - H(b, 4))) >> 11);
        U(a, 0x2E) += (H(b, 6) * rsin(H(b, 8))) >> 12;
        H(a, 0x4C) = -ratan2(rcos(H(b, 8)), 0x1000);
        H(b, 0xC) += 8;
        if (H(b, 0xC) >= 0x28) {
            H(b, 0xC) -= 0x28;
        }
        U(b, 8) += U(b, 0xA);
        U(b, 0xA) -= (H(b, 0xA) - 0x33) >> 3;
        if (H(b, 8) >= 0x800) {
            SVecD3C v;
            v.x = 0x12E0;
            v.y = -0x29D;
            v.z = 0x11A0;
            f_SpawnTransientEffectAtShortPosition(0xB03, &v, 0);
            f_SpawnTransientEffectAtShortPosition(0xB04, &v, 0);
            v.x += (rand() & 0x1FF) - 0x100;
            v.z += (rand() & 0x1FF) - 0x100;
            f_SpawnTransientEffectAtShortPosition(0xB07, &v, 0);
            func_80118C8C(0);
            func_80118C8C(1);
            func_80118C8C(2);
            a[4] = 2;
            a[7] = 4;
        } else {
            a[1] = 1;
        }
        break;
    case 2:
        t7 = a[7];
        a[7] = t7 + 0xFF;
        if (t7 != 0) {
            SVecD3C w;
            SVecD3C *q = &w;
            w.x = 0x12E0;
            w.y = -0x29D;
            w.z = 0x11A0;
            f_SpawnTransientEffectAtShortPosition(0xB04, q, 0);
            w.x += (rand() & 0x1FF) - 0x100;
            w.z += (rand() & 0x1FF) - 0x100;
            f_SpawnTransientEffectAtShortPosition(0xB07, q, -0x1E);
        } else {
            f_PlaySoundEffect(0x8B, 0, 0);
            a[4] = 3;
        }
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

#define gte_ldv0m(p) __asm__ volatile("lwc2	$0, %0;" "lwc2	$1, %1" : : "m"(((s32 *)(p))[0]), "m"(((s32 *)(p))[1]))
extern s32 D_1F800084[];
extern s32 D_1F800088;
extern T2Bytes4 D_801091CC;
extern void *D_8011C194;
extern u8 D_8011D724[];
void func_8011212C(u8 *a)
{
    T2Bytes4 c;
    u8 *e = a + 0x50;
    s32 *p = D_1F800084;
    s32 *d;
    u8 *m;
    u8 *m_f;

    d = D_1F800090;
    m = *(u8 **)(a + 0x34);
    if (m == NULL) {
        return;
    }
    f_SetEffectProjectionTransform(6);
    gte_ldv0m(a + 0x2C);
    if (f_ProjectEffectPointToScreenAndDepth(*(s16 *)(a + 0x32)) != 0) {
        f_ResolveEffectEightByteStreamPayload(a);
        return;
    }
    D_1F800088 = *p = *p >> 1;
    *d = -(rand() & 0x1FF);
    *(s32 *)(a + 0x38) = f_DrawProjectedSpriteDefinitionStream(m, D_8011C194);
    c = D_801091CC;
    m_f = D_8011D724;
    *d = rand() & 0x3FF;
    f_SetEffectRenderTransform(a + 0x2C, &c, a + 0x48);
    f_DrawPackedGouraudQuadStream(m_f, 0, *(s16 *)(a + 0x32), *(s16 *)(e + 0xC));
}

void func_80112244(u8 *a)
{
    Ent *e;
    s32 i;
    u8 *base = a + 0x34;

    switch (a[4]) {
    case 0:
        e = (Ent *)base;
        for (i = 0; i < 0x15; i++) {
            e[i].a = (rand() & 0x7F) + 0x20;
            e[i].b = rand();
            e[i].c = 0;
            e[i].d = 0xFF;
        }
        a[4] = 1;
        a[7] = 0x32;
    case 1:
        if (--a[7] == 0xFF) {
            a[4] = 2;
            break;
        }
        e = (Ent *)base;
        for (i = 0; i < 0x15; i++) {
            e[i].c += 2;
            e[i].d -= ((rand() >> 10) & 3) + 2;
        }
        a[1] = 1;
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void func_80112384(u8 *a0)
{
    u8 *a = a0;
    u32 *p = g_UiPrimitiveCursor_u32Ptr_2;
    s32 *sz = &D_1F800080_s32;
    s16 v[4];
    Ent *e;
    s32 i;
    s32 ang;
    s32 r, s, c;
    u32 *ot;
    u8 *base;

    f_SetEffectProjectionTransform(6);
    base = a + 0x34;
    gte_ldv0m(a + 0x2C);
    if (f_ProjectEffectPointToScreenAndDepth(-0x14) == 0) {
        e = (Ent *)base;
        for (i = 0; i < 0x15; i++) {
            r = e[i].c << 4;
            s = rcos(i * 0xC3) * e[i].b;
            c = rsin(i * 0xC3) * e[i].b;
            v[0] = H(a, 0x2C) + ((s * r) >> 21);
            v[2] = H(a, 0x30) + ((c * r) >> 21);
            v[1] = H(a, 0x2E) - ((rsin(r) * e[i].a) >> 9);
            gte_ldv0(v);
            gte_rtps();
            gte_stsxy(p + 2);
            do {
                p[1] = e[i].d | 0x68000000;
            } while (0);
            ot = &g_RenderOrderingTables[*sz];
            do {
                p[0] = *ot | 0x02000000;
            } while (0);
            do {
                do {
                    *ot = (u32)p;
                } while (0);
            } while (0);
            p += 3;
        }
        g_UiPrimitiveCursor_u32Ptr_2 = p;
    }
}

typedef struct { u8 b[4]; } B4;
typedef struct { B4 c[9]; } B36;
typedef struct { u8 *p[6]; } M6;
extern B36 D_801091D0;
extern s32 D_1F800090_s32;
extern B4 D_801091F4;
extern M6 D_801091F8;
extern u8 D_8011DF94[];
void func_8011253C(u8 *a)
{

    s32 *g = &D_1F800090_s32;
    B36 s = D_801091D0;
    s32 i;
    u8 *m;

    gte_ldfcdir(0, 0, 0);
    m = D_8011DF94;
    *g = 0;
    for (i = 0; i < 4; i++) {
        f_SetEffectRenderTransform(a + 0x2C, &s.c[a[7]], a + 0x48);
        f_DrawPackedGouraudQuadStream(m, s.c[a[7]].b[3], *(s16 *)(a + 0x32), 0);
        *(s16 *)(a + 0x4A) += 0x400;
    }
    if (a[7] < 6) {
        B4 c2 = D_801091F4;
        M6 t = D_801091F8;
        s32 j;
        m = t.p[a[7]];
        for (j = 0; j < 4; j++) {
            f_SetEffectRenderTransform(a + 0x2C, &c2, a + 0x48);
            f_DrawPackedGouraudQuadStream(m, 0, *(s16 *)(a + 0x32), 0);
            *(s16 *)(a + 0x4A) += 0x400;
        }
    }
}

typedef struct { u8 x, y, z; s8 t; } Spark;
void func_80112764(u8 *a)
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
extern u8 D_8011E9FC[];
extern u8 D_8011E9B4[];
extern u8 D_8011EB2C[];
void func_80112990(u8 *a)
{
    s32 s;
    u8 *b = a;
    s32 *p = D_1F800084;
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
        func_8002847C(D_8011E9FC, D_8011EB2C[b[5] >> 1], 0);
        func_8002847C(D_8011E9B4, D_8011EB2C[b[6] >> 1], 0);
    }
}

typedef struct { u8 *v[6]; } PtrTab6;
typedef struct { u8 b[8][4]; } ByteTab8;
extern PtrTab6 D_80109210;
extern ByteTab8 D_80109228;
extern u8 D_8011E8B8[];
void func_80112AA4(u8 *a)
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
        f_DrawPackedGouraudQuadStream(D_8011E8B8, e[3], 0, 0);
    }
}

typedef struct { s16 a, b, c, d; } S8;
extern S8 D_80127984[];
void func_80112C50(u8 *a)
{
    u8 *t = D_1F80024C_u8Ptr;
    s32 i;
    H(a, 0x2C) = H(t, 0x2E);
    H(a, 0x2E) = H(t, 0x32);
    H(a, 0x30) = H(t, 0x36);
    switch (a[4]) {
    case 0:
        for (i = 0; i < 0x20; i++) {
            D_80127984[i].a = H(a, 0x2C);
            D_80127984[i].b = H(a, 0x2E);
            D_80127984[i].c = H(a, 0x30);
            D_80127984[i].d = 0;
        }
        a[4] = 1;
        a[5] = 0;
    case 1:
        if (D_1F800250 == 0) {
            a[4] = 2;
        }
        for (i = 0x1F; i > 0; i--) {
            D_80127984[i].a = D_80127984[i - 1].a;
            D_80127984[i].b = D_80127984[i - 1].b;
            D_80127984[i].c = D_80127984[i - 1].c;
            D_80127984[i].d = D_80127984[i - 1].d;
        }
        D_80127984[0].a = H(a, 0x2C);
        D_80127984[0].b = H(a, 0x2E);
        D_80127984[0].c = H(a, 0x30);
        D_80127984[0].d = 1;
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

extern s32 D_801278D4[];
extern u8 D_80127954[];
void func_80112DF4(u8 *a)
{
    s32 i;
    s32 c, g, b;
    for (i = 0; i < 0x20; i++) {
        c = ((0x20 - i) * a[5]) / 32 + 1;
        g = c - (c >> 4);
        b = c - (c >> 3);
        if (D_80127984[i].d == 0) {
            D_801278D4[i] = 0;
            if (i != 0) {
                D_801278D4[i - 1] = 0;
            }
            if (i != 0x1F) {
                D_801278D4[i + 1] = 0;
            }
            break;
        }
        if (i < 2) {
            D_801278D4[i] = 0;
            D_80127954[i] = 0x10;
        } else {
            D_801278D4[i] = (b << 16) | (g << 8) | c;
            D_80127954[i] = 0x21 - i;
        }
    }
    func_80029664(D_80127984, i, D_801278D4, D_80127954);
}

extern u8 D_8011EB40[];
typedef struct { u8 pad[0x48]; s16 r[3]; } RotAct;
void func_80112F0C(u8 *a)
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
            *(u8 **)(a + 0x34) = D_8011EB40;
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

typedef struct { s16 x, y, z, pad; } AreaSVec;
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
AreaPolyFT4 *func_801130A0(AreaPolyFT4 *p, s32 x, s32 y, s32 w, s32 h, s16 c, s16 cy) {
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
extern u8 *D_8011EB74[];
void func_801131DC(u8 *a)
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
        pp = func_801130A0(pp, (s16)ax, (s16)ay, 12, 12, (s16)(acc + 0x30), 6);
        ax = ((dx * 3) >> 3) + sxy.x;
        ay = ((dy * 3) >> 3) + sxy.y;
        pp = func_801130A0(pp, (s16)ax, (s16)ay, 0x20, 0x20, (s16)(acc + 0x30), 6);
        ax = ((dx * 3) >> 1) + sxy.x;
        ay = ((dy * 3) >> 1) + sxy.y;
        pp = func_801130A0(pp, (s16)ax, (s16)ay, 0x30, 0x30, (s16)(acc + 0x28), 7);
        g_UiPrimitiveCursor = pp;
    }
    b = a;
    p84 = D_1F800084;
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
                f_DrawProjectedSpriteDefinitionStream(D_8011EB74, D_8011EB74[-1]);
            }
        }
    }
}

void func_801136F8(void) {
}

void func_80113700(void) {
}

extern M2C_UNK D_80127974;
/* Clears the four-byte A0A intro-effect state before the battle scene begins. */
void f_ResetEvilPigBattleIntroEffects(void) {
    M2C_FIELD(&D_80127974, s8 *, 0) = 0;
    M2C_FIELD(&D_80127974, s8 *, 1) = 0;
    M2C_FIELD(&D_80127974, s8 *, 2) = 0;
    M2C_FIELD(&D_80127974, s8 *, 3) = 0;
}

extern M2C_UNK D_80127974;
/* Spawns transient effect 0xB00 once and records that the A0A battle intro effect has started. */
void f_StartEvilPigBattleIntroEffect(void) {
    if (M2C_FIELD(&D_80127974, u8 *, 0) == 0) {
        M2C_FIELD(&D_80127974, s16 *, 4) = 0;
        f_SpawnTransientEffect(0xB00, 0);
        M2C_FIELD(&D_80127974, u8 *, 0) = 1U;
    }
}

void func_80113768(u8 *a)
{
    u8 *b = a;
    void *m = *(void **)(a + 0x34);
    s32 *p = D_1F800084;
    s32 k, x, y;
    if (m != 0) {
        f_SetEffectProjectionTransform(6);
        gte_ldv0m(b + 0x2C);
        if (f_ProjectEffectPointToScreenAndDepth(*(s16 *)(a + 0x32)) != 0) {
            f_ResolveEffectEightByteStreamPayload(a);
        } else {
            k = *p >> 8;
            x = k * *(s16 *)(b + 0x4A);
            y = k * *(s16 *)(b + 0x48);
            D_1F800088 = x;
            *p = y;
            D_1F800090_s32 = b[7] << 5;
            gte_ldfcdir(0, 0, 0);
            *(void **)(b + 0x38) = func_800328BC(b, m);
        }
    }
}

extern u8 D_8011E870[];
void func_8011384C(u8 *a)
{
    s32 i;
    s32 hi, lo;
    s32 *d = D_1F800090;
    u8 *t = D_8011E870;
    gte_ldfcdir(0, 0, 0);
    *d = 0;
    hi = a[0x53] & 0xE0;
    lo = a[0x53] & 1;
    for (i = 0; i < 4; i++) {
        func_8003265C(a + 0x2C, a + 0x50, a + 0x48);
        f_DrawPackedGouraudQuadStream(t, lo, *(s16 *)(a + 0x32), hi);
        *(s16 *)(a + 0x4E) += 0x400;
    }
}

extern u8 D_8011EABC[];
extern u8 D_8011EA8C[];
extern u8 D_8011EAE0[][2];
void func_80113904(u8 *a)
{
    switch (a[4]) {
    case 0:
        *(void **)(a + 0x40) = D_8011EABC;
        *(void **)(a + 0x50) = D_8011EA8C;
        *(s16 *)(a + 0x2C) = 0x12E0;
        *(s16 *)(a + 0x2E) = -0x3EC;
        a[4] = 1;
        *(s16 *)(a + 0x30) = 0x11A0;
        *(s32 *)(a + 0x48) = 0;
        *(s32 *)(a + 0x4C) = 0;
        a[7] = 0;
        f_PlaySoundEffect(0x8B, 0, 0);
    case 1:
        *(void **)(a + 0x3C) = *(void **)(a + 0x40);
        a[7]++;
        *(s32 *)(a + 0x54) = D_8011EAE0[a[7]][0];
        *(s32 *)(a + 0x58) = D_8011EAE0[a[7]][1];
        if (*(void **)(a + 0x3C) == NULL) {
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

extern s32 D_1F800084_s32;
extern s32 D_8011C110;
#define LDV0_5024(r0) __asm__ volatile("lwc2	$0, 44( %0 );" "lwc2	$1, 48( %0 )" : : "r"(r0))
void func_80113A20(u8 *a)
{
    s32 m = *(s32 *)(a + 0x34);

    if (m != 0) {
        f_SetEffectProjectionTransform(6);
        LDV0_5024(a);
        if (f_ProjectEffectPointToScreenAndDepth(*(s16 *)(a + 0x32)) != 0) {
            f_ResolveEffectEightByteStreamPayload(a);
        } else {
            do {
                D_1F800088 = D_1F800084_s32;
                {
                    s32 rs_t = rand() & 0x1FF;
                    s32 *pd = &D_8011C110;
                    s32 n = -rs_t;
                    D_1F800090_s32 = n;
                    *(s32 *)(a + 0x38) = f_DrawProjectedSpriteDefinitionStream(m, *pd);
                }
            } while (0);
        }
    }
}

extern u8 D_8011C114[];
#define P(p, o) (*(void **)((u8 *)(p) + (o)))
void func_80113AC0(u8 *a)
{
    u8 c;
    switch (a[4]) {
    case 0:
        a[4] = 1;
        a[7] = 0x28;
    case 1:
        if ((P(a, 0x34) = P(a, 0x38)) == 0) {
            P(a, 0x34) = P(a, 0x38) = D_8011C114;
        }
        *(s16 *)(a + 0x2E) -= 0x82;
        c = a[7];
        a[7] = c + 0xFF;
        if (c == 0) {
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

typedef struct { s16 x, y, z, pad; } SVecL;
extern s32 D_8011BFB0;
#define LDV0(r0) __asm__ volatile("lwc2	$0, 0( %0 );" "lwc2	$1, 4( %0 )" : : "r"(r0))
void func_80113B78(u8 *a)
{
    SVecL v;
    s32 m = *(s32 *)(a + 0x78);
    s32 *p84 = &D_1F800084_s32;
    s32 t;

    if (m != 0) {
        f_SetEffectProjectionTransform(6);
        v.x = *(u16 *)(a + 0x2E);
        v.y = *(u16 *)(a + 0x32);
        v.z = *(u16 *)(a + 0x36);
        LDV0(&v);
        if (f_ProjectEffectPointToScreenAndDepth(-0x14) == 0) {
            s32 x;
            s32 y;
            s32 h;
            s32 x2;
            s32 r;
            h = *(s16 *)(a + 0x56);
            t = *p84;
            x = h * t;
            y = *(s16 *)(a + 0x54) * t;
            x2 = x >> 8;
            D_1F800088 = x2;
            *p84 = y >> 8;
            r = rand();
            {
                s32 *pd = &D_8011BFB0;
                r &= 0x1FF;
                D_1F800090_s32 = r;
                m = f_DrawProjectedSpriteDefinitionStream(m, *pd);
            }
            if (g_UsingItem == 0) {
                *(s32 *)(a + 0x78) = m;
            }
        }
    }
}

#define gte_ldv0(r0) __asm__ volatile("lwc2	$0, 0( %0 );" "lwc2	$1, 4( %0 )" : : "r"(r0))
typedef struct { s16 x, y, z, pad; } SV;
extern void *D_8011C08C[];
void func_80113C70(u8 *a)
{
    SV v;
    void *m;
    s32 k;
    if (a[0x5E] == 0 && (m = *(void **)(a + 0x78)) != 0) {
        f_SetEffectProjectionTransform(6);
        v.x = *(s16 *)(a + 0x2E);
        v.y = *(s16 *)(a + 0x32);
        v.z = *(s16 *)(a + 0x36);
        gte_ldv0(&v);
        if (f_ProjectEffectPointToScreenAndDepth(-0x14) == 0) {
            D_1F800088 = D_1F800084_s32;
            k = rand() & 0x1FF;
            D_1F800090_s32 = k;
            m = f_DrawProjectedSpriteDefinitionStream(m, D_8011C08C[0]);
            *(void **)(a + 0x78) = m;
            if (m == 0) {
                *(void **)(a + 0x78) = &D_8011C08C[1];
            }
        }
    }
}

void func_80113D4C(u8 *a)
{
    switch (a[4]) {
    case 0:
        a[4] = 1;
        a[7] = 0;
        *(s16 *)(a + 0x48) = 0x180;
        *(s16 *)(a + 0x4A) = 0x180;
    case 1:
        if ((*(void **)(a + 0x34) = *(void **)(a + 0x38)) == 0) {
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

void func_80113DDC(u8 *a)
{
    u8 *p = *(u8 **)(a + 0x10);
    s16 *q = (s16 *)(a + 0x50);
    s16 y, z;
    switch (a[4]) {
    case 0:
        a[4] = 1;
        H(a, 0x50) = 0x1000;
        H(a, 0x2C) = H(p, 0x2E);
        y = H(a, 0x4E);
        z = H(p, 0x36);
        H(a, 0x2E) = y;
        H(a, 0x30) = z;
    case 1:
        if (p[4] >= 2) {
            a[4] = 3;
            break;
        }
        if (*q >= -0xFFE) {
            *q -= 0x199;
        }
        a[1] = 1;
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

extern u8 D_8011EB28[];
extern u8 D_8011D700[];
extern u8 D_8011D6DC[];
void func_80113EA4(u8 *a)
{
    SV v;
    u8 *p;
    u8 *t;
    s32 k;
    s32 *d = D_1F800090;
    gte_ldfcdir(0, 0, 0);
    p = a + 0x2C;
    t = D_8011EB28;
    k = *(s16 *)(a + 0x50);
    v.x = *(s16 *)(a + 0x48);
    v.y = *(s16 *)(a + 0x4A);
    v.z = *(s16 *)(a + 0x32);
    *d = k;
    f_SetEffectRenderTransform(p, t, &v);
    f_DrawPackedGouraudQuadStream(D_8011D700, 0, -0x14, 0);
    v.x = *(s16 *)(a + 0x48);
    v.y = *(s16 *)(a + 0x4A);
    v.z = *(s16 *)(a + 0x4C);
    f_SetEffectRenderTransform(p, t, &v);
    f_DrawPackedGouraudQuadStream(D_8011D6DC, 0, -0x14, 0);
}

void func_80113F84(u8 *a)
{
    switch (a[4]) {
    case 0:
        *(s32 *)(a + 0x48) = 0;
        *(s32 *)(a + 0x4C) = 0;
        a[4] = 1;
        a[7] = 0xFF;
    case 1:
        if (++a[7] >= 8) {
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

void func_80114020(u8 *a)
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

extern u8 *g_FileTableEntry11;
extern s16 g_CameraYaw_s16;
extern s16 D_1F8000F0_s16;
void func_801140D0(u8 *a)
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
        y = ((D_1F8000F0_s16 * *(u16 *)(a + 0x2E)) >> 12) + a[0x11] * 8 - 0x50;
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
void func_801142EC(u8 *a)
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

#define F(p, o) (*(void (**)())((u8 *)(p) + (o)))
u8 *f_AllocateActorRecordByType();
void func_80114B38(u8 *a);
void func_80115DF0(u8 *a);
void func_80114630(u8 *a)
{
    u8 *b;
    u8 *c;
    u8 *d;
    u8 *e;

    b = f_AllocateActorRecordByType(2, 4, 0);
    if (b == 0) {
        return;
    }
    F(b, 0x1C) = func_80114B38;
    b[2] = a[2];
    b[3] = a[3];
    b[0x47] = 1;
    c = f_AllocateActorRecordByType(1, 4, 0);
    if (c == 0) {
        return;
    }
    F(c, 0x1C) = func_80115DF0;
    c[2] = 0x17;
    c[3] = a[3];
    c[0x47] = 0;
    d = f_AllocateActorRecordByType(1, 4, 0);
    if (d == 0) {
        return;
    }
    F(d, 0x1C) = func_80115DF0;
    d[2] = 0x17;
    d[3] = a[3];
    d[0x47] = 1;
    e = f_AllocateActorRecordByType(1, 4, 0);
    if (e == 0) {
        return;
    }
    F(e, 0x1C) = func_80115DF0;
    e[2] = 0x17;
    e[3] = a[3];
    e[0x47] = 2;
    P(a, 0x10) = b;
    P(b, 0x10) = a;
    P(a, 0x14) = c;
    P(b, 0x14) = d;
    P(c, 0x10) = a;
    P(d, 0x10) = b;
    P(e, 0x10) = d;
    P(e, 0x14) = c;
    P(e, 0x3C) = b;
    P(c, 0x14) = d;
    P(c, 0x3C) = e;
    P(d, 0x14) = c;
    P(d, 0x3C) = e;
}

void func_80114784(u8 *a)
{
    s16 h;

    h = *(s16 *)(*(u8 **)(a + 0x14) + 0x4A);
    *(s16 *)(a + 0x4A) = h;
    switch (a[5]) {
    case 0:
        if (h != 0) {
            (*(u8 **)(a + 0x10))[0x5E] = 2;
            (*(u8 **)(a + 0x10))[0x46] = a[0x46];
            a[5] = 1;
        } else if (a[0x5E] == 2) {
            a[5] = 2;
        }
        break;
    case 1:
        if (a[0x46] == 0) {
            *(s16 *)(*(u8 **)(a + 0xC4) + 0xC) += h / 62;
        } else {
            *(s16 *)(*(u8 **)(a + 0xC4) + 0xC) -= h / 62;
        }
        if (*(s16 *)(a + 0x4A) == 0) {
            a[5] = 0;
            (*(u8 **)(a + 0x10))[0x5E] = 0;
        } else {
            if (*(s16 *)(a + 0x4A) >= 0x1F00) {
                (*(s16 *)(a + 0x60))++;
                if (*(s16 *)(a + 0x60) < 7) break;
            } else {
                (*(s16 *)(a + 0x60))++;
                if (*(s16 *)(a + 0x60) < ((0x1F00 - *(s16 *)(a + 0x4A)) >> 7) + 7) break;
            }
            f_PlaySoundEffect(0x8E, 0, 0);
            *(s16 *)(a + 0x60) = 0;
        }
        break;
    case 2:
        if (a[0x46] == 0) {
            *(s16 *)(*(u8 **)(a + 0xC4) + 0xC) += h / 62;
        } else {
            *(s16 *)(*(u8 **)(a + 0xC4) + 0xC) -= h / 62;
        }
        if (a[0x5E] == 0) {
            a[5] = 0;
        }
        break;
    }
    if (f_TestAndQueueActorForRender(a) != 0) {
        f_UpdateActorUnscaledModelTransforms(a);
    }
    a[0x29] = 0;
}

typedef struct { s16 v[4]; s16 k; } PartDef49D8;
typedef struct { u8 pad[0xC0]; u8 *parts[4]; } PartsOwner49D8;
extern PartDef49D8 D_8011EC54[];
extern s16 g_FreeModelPartCount;
void func_801149D8(PartsOwner49D8 *a)
{
    s32 i;
    u8 *q;

    a->pad[8] = 2;
    if (g_FreeModelPartCount < a->pad[8]) {
        a->pad[4] = 3;
        return;
    }
    a->pad[9] = 2;
    a->pad[0] = 1;
    *(s16 *)(a->pad + 0x80) = 0x50;
    *(s16 *)(a->pad + 0x82) = 0xA0;
    *(s16 *)(a->pad + 0x84) = 0x5A;
    *(s16 *)(a->pad + 0x86) = 0xB4;
    a->pad[0xD] = 0;
    a->pad[0xB] = 0;
    a->pad[0x29] = 0;
    a->pad[0x2B] = 0;
    a->pad[0x5E] = 0;
    a->pad[0x46] = 0;
    a->pad[4]++;
    for (i = 0; i < a->pad[8]; i++) {
        q = f_AllocateActorModelPart();
        a->parts[i] = q;
        *(s16 *)(q + 6) = D_8011EC54[i].v[0];
        *(s16 *)(a->parts[i] + 0) = D_8011EC54[i].v[1];
        *(s16 *)(a->parts[i] + 2) = D_8011EC54[i].v[2];
        *(s16 *)(a->parts[i] + 4) = D_8011EC54[i].v[3];
        *(s16 *)(a->parts[i] + 8) = 0;
        *(s16 *)(a->parts[i] + 0xA) = 0;
        *(s16 *)(a->parts[i] + 0xC) = 0;
        f_SetActorPartModel(a->parts[i], 0xC, D_8011EC54[i].k);
    }
    *(s16 *)(a->pad + 0x60) = 0;
}

extern V3 D_8011EC68[];
void func_80114B38(u8 *a)
{
    switch (a[4]) {
    case 0:
        func_801149D8(a);
        *(s16 *)(a + 0x2E) = D_8011EC68[a[3]].x;
        *(s16 *)(a + 0x32) = D_8011EC68[a[3]].y;
        *(s16 *)(a + 0x36) = D_8011EC68[a[3]].z;
        f_ResolveActorAreaPlanePosition(a);
        f_ResolveActorTerrainSurfaceOrientation(a);
        *(u16 *)(a + 0x56) = g_GroundYaw;
        if (a[3] == 0) {
            *(u16 *)(a + 0x56) -= 0xD8;
        } else {
            *(u16 *)(a + 0x56) -= 0x200;
        }
        *(u16 *)(a + 0x32) += 0xAF;
        f_UpdateActorUnscaledModelTransforms(a);
        break;
    case 1:
        func_80114784(a);
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void func_80114C6C(u8 *a)
{
    u16 t;
    switch (a[4]) {
    case 0:
        func_801149D8(a);
        f_ResolveActorAreaPlanePosition(a);
        f_ResolveActorTerrainSurfaceOrientation(a);
        t = g_GroundYaw;
        *(u16 *)(a + 0x56) = t;
        if (a[3] == 0) {
            *(u16 *)(a + 0x56) = t + 0xD8;
        } else {
            *(u16 *)(a + 0x56) = t + 0x200;
        }
        a[0x47] = 0;
        func_80114630(a);
        *(u16 *)(a + 0x32) += 0xAF;
        f_UpdateActorUnscaledModelTransforms(a);
        break;
    case 1:
        func_80114784(a);
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void func_80114D50(u8 *a)
{
    f_ResolveActorAreaPlanePosition(a);
    f_ResolveActorTerrainSurfaceOrientation(a);
    *(u16 *)(a + 0x56) = g_GroundYaw;
    if (a[3] == 0) {
        *(u16 *)(a + 0x56) += 0xD8;
    } else {
        *(u16 *)(a + 0x56) += 0x200;
    }
    a[0x47] = 0;
    func_80114630(a);
}

void func_80114DB0(u8 *a)
{
    *(s16 *)(a + 0x2E) = D_8011EC68[a[3]].x;
    *(s16 *)(a + 0x32) = D_8011EC68[a[3]].y;
    *(s16 *)(a + 0x36) = D_8011EC68[a[3]].z;
    f_ResolveActorAreaPlanePosition(a);
    f_ResolveActorTerrainSurfaceOrientation(a);
    *(u16 *)(a + 0x56) = g_GroundYaw;
    if (a[3] == 0) {
        *(u16 *)(a + 0x56) -= 0xD8;
    } else {
        *(u16 *)(a + 0x56) -= 0x200;
    }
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
void func_80114E64(u8 *a)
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

    h = H(a, 0x6C);
    h = h / 2;
    o = *(u8 **)(a + 0xC0);
    nh = -h;
    VV[0].vx = nh;
    VV[1].vx = h;
    VV[2].vx = nh;
    VV[3].vx = h;
    if (a[0x47] != 2) {
        PP->code = 0x2D;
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
        u0 = UH(a, 0x64);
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
    } else {
        s32 t, t2; s32 r1, r2;
        u16 w0, w1, w2, w3;
        PP->code = 0x2D;
        PP->tpage = UH(a, 0x60);
        PP->clut = UH(a, 0x62);
        w0 = UH(a, 0x64);
        w1 = UH(a, 0x66);
        w2 = UH(a, 0x68);
        w3 = UH(a, 0x6A);
        r1 = UH(o, 0x3A);
        VV[0].vz = 0;
        t = (u32)r1 >> 1;
        VV[0].vy = t - 0x50;
        r2 = UH(o, 0x3A);
        VV[1].vz = 0;
        VV[2].vy = t;
        VV[2].vz = 0;
        VV[3].vz = 0;
        t2 = (u32)r2 >> 1;
        VV[1].vy = t2 - 0x50;
        VV[3].vy = t2;
        n = (u16)(UH(o, 0x3A) / 80);
        PP->uv0 = w0;
        PP->uv1 = w1;
        PP->uv2 = w2;
        PP->uv3 = w3;
        for (i = 0; i < n; i++) {
            f_ProjectAndQueueFourVertexPrimitive(PP, VV, 0);
            VV[0].vy -= 0x50;
            VV[1].vy -= 0x50;
            VV[2].vy -= 0x50;
            VV[3].vy -= 0x50;
        }
    }
}

typedef struct { s16 m[3][3]; s16 pad; s32 t[3]; } AreaMatrix;
extern AreaSVec g_ScratchVectorA_AreaSVec;
typedef struct { u8 pad[0x28]; AreaMatrix m; } AreaScratchD0;
extern AreaScratchD0 g_Camera_AreaScratchD0;
extern AreaMatrix g_ScratchMatrix0;
void func_80115338(u8 *a) {
    g_ScratchVectorA_AreaSVec.x = M2C_FIELD(M2C_FIELD(a, u8 **, 0xC0), s16 *, 0x2C);
    g_ScratchVectorA_AreaSVec.y = M2C_FIELD(M2C_FIELD(a, u8 **, 0xC0), s16 *, 0x30);
    g_ScratchVectorA_AreaSVec.z = M2C_FIELD(M2C_FIELD(a, u8 **, 0xC0), s16 *, 0x34);
    MulMatrix0(&g_Camera_AreaScratchD0.m, M2C_FIELD(a, u8 **, 0xC0) + 0x18, &g_ScratchMatrix0);
    ApplyRotMatrix(&g_ScratchVectorA_AreaSVec, g_ScratchMatrix0.t);
    g_ScratchMatrix0.t[0] += g_Camera_AreaScratchD0.m.t[0];
    g_ScratchMatrix0.t[1] += g_Camera_AreaScratchD0.m.t[1];
    g_ScratchMatrix0.t[2] += g_Camera_AreaScratchD0.m.t[2];
    SetRotMatrix(&g_ScratchMatrix0);
    SetTransMatrix(&g_ScratchMatrix0);
    func_80114E64(a);
}

typedef struct { s16 v[11]; } Def5418;
extern Def5418 *D_8011ECFC[];
extern u16 D_1F8000F0;
extern u8 *f_AllocateActorModelPart();
extern void RotMatrix_gte();
extern void func_80051D20();
extern void MulMatrix2();
extern void f_UpdateActorUnscaledPartTransforms();
void func_80115418(u8 *a)
{
    Def5418 *d;
    u8 *o;
    u8 *q;

    a[8] = 1;
    if (g_FreeModelPartCount < a[8]) {
        a[4] = 3;
        return;
    }
    a[9] = 1;
    a[0] = 1;
    a[0xB] = 2;
    H(a, 0x60) = 9;
    H(a, 0x62) = 0x39F3;
    H(a, 0x64) = 0x64A0;
    H(a, 0x66) = 0x64AF;
    H(a, 0x68) = 0x74A0;
    H(a, 0x6A) = 0x74AF;
    H(a, 0x6C) = 0x50;
    a[0x29] = 0;
    a[0x2B] = 0;
    a[0x5E] = 0;
    H(a, 0x6E) = 0;
    H(a, 0x7C) = 0;
    H(a, 0x7E) = 0;
    H(a, 0x7A) = 0;
    a[4]++;
    d = D_8011ECFC[a[3]];
    d += a[0x47];
    q = f_AllocateActorModelPart();
    P(a, 0xC0) = q;
    H(q, 6) = -1;
    H(P(a, 0xC0), 0) = 0;
    H(P(a, 0xC0), 4) = 0;
    H(P(a, 0xC0), 8) = 0;
    H(P(a, 0xC0), 0xA) = 0;
    H(P(a, 0xC0), 0xC) = 0;
    W(P(a, 0xC0), 0x40) = 0;
    H(a, 0x88) = d->v[0];
    H(a, 0x8A) = d->v[1];
    H(a, 0x8C) = d->v[2];
    H(a, 0x54) = d->v[3];
    H(a, 0x56) = d->v[4];
    H(a, 0x58) = d->v[5];
    H(P(a, 0xC0), 0x3A) = d->v[6];
    H(a, 0x80) = d->v[7];
    H(a, 0x82) = d->v[8];
    H(a, 0x84) = d->v[9];
    H(a, 0x86) = d->v[10];
    if (a[0x47] == 2) {
        UH(P(a, 0xC0), 2) = UH(P(a, 0xC0), 0x3A) >> 1;
        a[0] = 2;
    } else {
        H(P(a, 0xC0), 2) = 0x140;
    }
    H(a, 0x4A) = 0;
    H(a, 0x50) = 0x200;
    H(P(a, 0xC0), 0x16) = H(P(a, 0xC0), 0x3A);
    H(P(a, 0xC0), 0x12) = 0;
    H(a, 0x78) = H(P(a, 0xC0), 2);
    if (a[0x47] == 2) {
        o = P(a, 0x3C);
        H(a, 0x54) = -D_1F8000F0;
        RotMatrix_gte(a + 0x54, a + 0x98);
    } else {
        o = P(a, 0x10);
        H(a, 0x56) = -UH(o, 0x56) - g_CameraYaw;
        RotMatrix_gte(a + 0x54, a + 0x98);
    }
    func_80051D20(o, a + 0x88, a + 0x90);
    H(a, 0x2E) = H(a, 0x90);
    H(a, 0x32) = H(a, 0x92);
    H(a, 0x36) = H(a, 0x94);
    W(a, 0xAC) = H(a, 0x2E);
    W(a, 0xB0) = H(a, 0x32);
    W(a, 0xB4) = H(a, 0x36);
    MulMatrix2(o + 0x98, a + 0x98);
    f_UpdateActorUnscaledPartTransforms(a);
}

extern s16 D_8011ED04[][2];
#define PB700(p, o) (*(u8 **)((u8 *)(p) + (o)))
#define HI(p) ((s32)(UH(p, 0x4A) << 16) >> 24)
void func_80115700(u8 *a)
{
    u8 *g = g_Tomba;

    switch (a[0x46]) {
    case 0:
        switch (a[0x47]) {
        case 0:
        {
            u8 *q = PB700(a, 0xC0);
            u16 v = UH(q, 0x3A);
            if (v >= D_8011ED04[a[3]][0]) {
                a[0x5E] = 2;
                PB700(a, 0x10)[0x5E] = 0;
                PB700(a, 0x14)[0x5E] = 2;
                PB700(a, 0x3C)[0x5E] = 2;
            } else {
                UH(q, 0x3A) = v + HI(a);
                H(a, 0x86) = UH(PB700(a, 0xC0), 0x3A) + UH(a, 0x84);
                if (a[0x29] != 0) {
                    UH(g, 0x156) += HI(a);
                }
            }
            break;
        }
        case 1:
            UH(PB700(a, 0xC0), 0x3A) -= HI(a);
            H(a, 0x86) = UH(PB700(a, 0xC0), 0x3A) + UH(a, 0x84);
            break;
        case 2:
            UH(PB700(a, 0xC0), 0x12) += HI(a);
            if (H(PB700(a, 0xC0), 0x12) >= 0x50) {
                UH(PB700(a, 0xC0), 0x12) -= 0x50;
            }
            UH(PB700(a, 0xC0), 0x3A) = UH(PB700(a, 0xC0), 0x12) + UH(PB700(a, 0xC0), 0x16);
            break;
        }
        break;
    case 1:
        switch (a[0x47]) {
        case 1:
        {
            u8 *q = PB700(a, 0xC0);
            u16 v = UH(q, 0x3A);
            if (v >= D_8011ED04[a[3]][1]) {
                a[0x5E] = 2;
                PB700(a, 0x10)[0x5E] = 0;
                PB700(a, 0x14)[0x5E] = 2;
                PB700(a, 0x3C)[0x5E] = 2;
            } else {
                UH(q, 0x3A) = v + HI(a);
                H(a, 0x86) = UH(PB700(a, 0xC0), 0x3A) + UH(a, 0x84);
                if (a[0x29] != 0) {
                    UH(g, 0x156) += HI(a);
                }
            }
            break;
        }
        case 0:
            UH(PB700(a, 0xC0), 0x3A) -= HI(a);
            H(a, 0x86) = UH(PB700(a, 0xC0), 0x3A) + UH(a, 0x84);
            break;
        case 2:
            UH(PB700(a, 0xC0), 0x12) -= HI(a);
            if (H(PB700(a, 0xC0), 0x12) <= 0x50) {
                UH(PB700(a, 0xC0), 0x12) += 0x50;
            }
            UH(PB700(a, 0xC0), 0x3A) = UH(PB700(a, 0xC0), 0x12) + UH(PB700(a, 0xC0), 0x16);
            break;
        }
        break;
    }
}

#define S_c10a(p, o) (*(s16 *)((u8 *)(p) + (o)))
#define P0(a) (*(u8 **)((a) + 0xC0))
void func_80115958(u8 *a) {
    s32 n;
    if (a[0x5E] == 2) {
        if (S_c10a(a, 0x4A) >= 0xF80) {
            a[7] = 1;
        }
        if (S_c10a(a, 0x4A) > S_c10a(a, 0x50)) {
            f_PlaySoundEffect(0x8F, 0, 0);
        }
        S_c10a(a, 0x4A) = 0;
        a[0x5E] = 0;
        a[6] = 0;
        return;
    }
    switch (a[6]) {
    case 0:
        switch (a[7]) {
        case 0:
            break;
        case 1:
            a[7] = 2;
            S_c10a(a, 0x7A) = 8;
            n = (u16)(U(P0(a), 0x3A) / 320);
            if (n == 0) {
                n = 1;
            } else if (n >= 5) {
                n = 4;
            }
            S_c10a(a, 0x7C) = 0;
            S_c10a(a, 0x7E) = n * 8;
            if (S_c10a(a, 0x7E) != 0) {
                S_c10a(a, 0x7E) -= 8;
            }
        case 2:
            U(P0(a), 2) = U(a, 0x78) + (g_FrameCounter & 1) * 20;
            if (--S_c10a(a, 0x7A) == 0) {
                a[7] = 0;
            }
            break;
        }
        if (a[0x5E] == 1) {
            U(P0(a), 2) = U(a, 0x78);
            a[6]++;
        }
        break;
    case 1:
        S_c10a(a, 0x4A) = 4;
        a[6]++;
    case 2:
        S_c10a(a, 0x4A) *= 2;
        if (S_c10a(a, 0x4A) >= S_c10a(a, 0x50)) {
            a[6]++;
        }
        break;
    case 3:
        U(a, 0x4A) += U(a, 0x50);
        if (S_c10a(a, 0x4A) >= 0x1F00) {
            S_c10a(a, 0x4A) = 0x1F00;
            a[6]++;
        }
        if (a[0x5E] == 0) {
            a[6] = 5;
        }
        break;
    case 4:
        if (a[0x5E] == 0) {
            a[6]++;
        }
        break;
    case 5:
        U(a, 0x4A) -= S_c10a(a, 0x50) / 2;
        if (S_c10a(a, 0x4A) <= 0) {
            S_c10a(a, 0x4A) = 0;
            a[6] = 0;
        }
        if (a[0x5E] == 1) {
            a[6] = 3;
        }
        break;
    }
    if (S_c10a(a, 0x4A) != 0) {
        func_80115700(a);
    }
}

#define L(a, o) (*(u8 **)((a) + (o)))
void func_80115C24(u8 *a) {
    s32 n;
    s32 k = a[5];
    switch (k) {
    case 0:
        if (a[0x29] != 0) {
            a[5] = 1;
            n = (u16)(U(P0(a), 0x3A) / 320);
            if (n == 0) {
                n = 1;
            } else if (n >= 5) {
                n = 4;
            }
            S_c10a(a, 0x7C) = 0;
            S_c10a(a, 0x7E) = n * 8;
            switch (a[0x47]) {
            case 0:
                a[0x5E] = 1;
                a[0x46] = 0;
                L(a, 0x10)[0x5E] = 1;
                L(a, 0x10)[0x46] = 0;
                L(a, 0x14)[0x5E] = 1;
                L(a, 0x14)[0x46] = 0;
                L(a, 0x3C)[0x5E] = 1;
                L(a, 0x3C)[0x46] = 0;
                break;
            case 1:
                a[0x5E] = 1;
                a[0x46] = 1;
                L(a, 0x10)[0x5E] = 1;
                L(a, 0x10)[0x46] = 1;
                L(a, 0x14)[0x5E] = 1;
                L(a, 0x14)[0x46] = 1;
                L(a, 0x3C)[0x5E] = 1;
                L(a, 0x3C)[0x46] = 1;
                break;
            case 2:
                break;
            }
            f_PlaySoundEffect(0x8D, 0, 0);
        }
        break;
    case 1:
        if (a[0x29] == 0) {
            a[5] = 0;
            switch (a[0x47]) {
            case 0:
                a[0x5E] = 0;
                L(a, 0x10)[0x5E] = 0;
                L(a, 0x14)[0x5E] = 0;
                L(a, 0x3C)[0x5E] = 0;
                break;
            case 1:
                a[0x5E] = 0;
                L(a, 0x10)[0x5E] = 0;
                L(a, 0x14)[0x5E] = 0;
                L(a, 0x3C)[0x5E] = 0;
                break;
            case 2:
                break;
            }
        }
        break;
    }
    func_80115958(a);
}

/* func_80115FF4, inlined */
static inline void inl_80115FF4(u8 *a)
{
    u8 *m;
    s16 x, y, z;
    if (a[0x47] == 2) {
        H(a, 0x54) = -D_1F8000F0;
        m = *(u8 **)(a + 0x3C);
        RotMatrix_gte(a + 0x54, a + 0x98);
    } else {
        m = *(u8 **)(a + 0x10);
        H(a, 0x56) = -U(m, 0x56) - g_CameraYaw;
        RotMatrix_gte(a + 0x54, a + 0x98);
    }
    func_80051D20(m, a + 0x88, a + 0x90);
    x = H(a, 0x90);
    y = H(a, 0x92);
    z = H(a, 0x94);
    H(a, 0x2E) = x;
    H(a, 0x32) = y;
    H(a, 0x36) = z;
    *(s32 *)(a + 0xAC) = H(a, 0x2E);
    *(s32 *)(a + 0xB0) = H(a, 0x32);
    *(s32 *)(a + 0xB4) = H(a, 0x36);
    MulMatrix2(m + 0x98, a + 0x98);
    f_UpdateActorUnscaledPartTransforms(a);
}
void func_80115DF0(u8 *a)
{
    s32 n;
    s32 t;

    switch (a[4]) {
    case 0:
        func_80115418(a);
        break;
    case 1:
        if (a[0x47] != 2) {
            if (a[0x2B] != 0) {
                n = (u16)(U(*(u8 **)(a + 0xC0), 0x3A) / 320);
                if (n == 0) {
                    n = 1;
                } else if (n >= 5) {
                    n = 4;
                }
                U(a, 0x7C) = 0;
                H(a, 0x7E) = n * 8;
                f_PlaySoundEffect(0x8D, 0, 0);
            } else {
                t = (U(a, 0x7C) + 0x1E0) & 0xFFF;
                U(a, 0x7C) = t;
                if ((s32)t < 0x1E0 && H(a, 0x7E) != 0) {
                    H(a, 0x7E) -= 8;
                }
            }
        }
        func_80115C24(a);
        inl_80115FF4(a);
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

void func_80115FF4(u8 *a)
{
    u8 *m;
    s16 x, y, z;
    if (a[0x47] == 2) {
        H(a, 0x54) = -D_1F8000F0;
        m = *(u8 **)(a + 0x3C);
        RotMatrix_gte(a + 0x54, a + 0x98);
    } else {
        m = *(u8 **)(a + 0x10);
        H(a, 0x56) = -U(m, 0x56) - g_CameraYaw;
        RotMatrix_gte(a + 0x54, a + 0x98);
    }
    func_80051D20(m, a + 0x88, a + 0x90);
    x = H(a, 0x90);
    y = H(a, 0x92);
    z = H(a, 0x94);
    H(a, 0x2E) = x;
    H(a, 0x32) = y;
    H(a, 0x36) = z;
    *(s32 *)(a + 0xAC) = H(a, 0x2E);
    *(s32 *)(a + 0xB0) = H(a, 0x32);
    *(s32 *)(a + 0xB4) = H(a, 0x36);
    MulMatrix2(m + 0x98, a + 0x98);
    f_UpdateActorUnscaledPartTransforms(a);
}

void func_801160C4(u8 *a) {
    s32 n;
    s32 x;

    if (a[0x47] == 2) {
        return;
    }
    if (a[0x2B] != 0) {
        n = (u16)(M2C_FIELD(M2C_FIELD(a, u8 **, 0xC0), u16 *, 0x3A) / 320);
        if (n == 0) {
            n = 1;
        } else if (n >= 5) {
            n = 4;
        }
        M2C_FIELD(a, s16 *, 0x7C) = 0;
        M2C_FIELD(a, s16 *, 0x7E) = n * 8;
        f_PlaySoundEffect(0x8D, 0, 0);
        return;
    }
    x = (M2C_FIELD(a, u16 *, 0x7C) + 0x1E0) & 0xFFF;
    M2C_FIELD(a, s16 *, 0x7C) = x;
    if (x < 0x1E0 && M2C_FIELD(a, s16 *, 0x7E) != 0) {
        M2C_FIELD(a, s16 *, 0x7E) -= 8;
    }
}

typedef struct { u16 a, b, c, d; } Box4;
extern Box4 D_8011ED0C[];
void func_80116194(u8 *a)
{
    switch (a[4]) {
    case 0:
        *(u16 *)(a + 0x80) = D_8011ED0C[a[3]].a;
        *(u16 *)(a + 0x82) = D_8011ED0C[a[3]].b;
        *(u16 *)(a + 0x84) = D_8011ED0C[a[3]].c;
        *(u16 *)(a + 0x86) = D_8011ED0C[a[3]].d;
        a[8] = 0;
        a[9] = 0;
        a[0] = 1;
        a[0xB] = 0;
        a[0x2B] = 0;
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

extern s16 D_80126A5C[];
/* Copies indexed source vertices into the capture model's triangle deformation buffer using the fixed A0A
 * vertex-index map. */
void f_CopyEvilPigCaptureDeformationVertices(u16 *a, s16 *v)
{
    s32 i;
    s32 n = a[0];
    s16 *t;
    s16 *s;
    s16 *d = (s16 *)a;
    if (n == 0) return;
    t = D_80126A5C;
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

extern u8 *D_8011FC8C[];
extern u8 *D_80120A20[];
extern u8 *D_80122524[];
extern u8 *D_80125568[];
extern u8 *D_80126904[];
extern u8 *D_80126A44[];
#define EP_FRAME(a) (*(s16 *)((a) + 0x64))
#define EP_MODEL(a) (*(u8 **)(*(u8 **)((a) + 0xC0) + 0x40))
/* Dispatches the capture actor's table-driven vertex-deformation frames for presentation states 1 through 9
 * and reports completion of each sequence. */
s32 f_UpdateEvilPigCaptureDeformation(u8 *a)
{
    switch (a[7]) {
    case 0:
        break;
    case 1:
        f_CopyEvilPigCaptureDeformationVertices(EP_MODEL(a), D_8011FC8C[EP_FRAME(a)]);
        if (++EP_FRAME(a) >= 8) {
            EP_FRAME(a) = 7;
            return 1;
        }
        break;
    case 2:
        f_CopyEvilPigCaptureDeformationVertices(EP_MODEL(a), D_80120A20[EP_FRAME(a)]);
        if (++EP_FRAME(a) >= 7) {
            EP_FRAME(a) = 0;
            a[7] = 0;
            return 1;
        }
        break;
    case 3:
        f_CopyEvilPigCaptureDeformationVertices(EP_MODEL(a), D_80122524[EP_FRAME(a)]);
        if (++EP_FRAME(a) >= 6) {
            EP_FRAME(a) = 5;
            return 1;
        }
        break;
    case 4:
        f_CopyEvilPigCaptureDeformationVertices(EP_MODEL(a), D_80122524[EP_FRAME(a)]);
        if (++EP_FRAME(a) >= 14) {
            EP_FRAME(a) = 13;
            return 1;
        }
        break;
    case 5:
        f_CopyEvilPigCaptureDeformationVertices(EP_MODEL(a), D_80126A44[EP_FRAME(a)]);
        if (++EP_FRAME(a) >= 6) {
            EP_FRAME(a) = 5;
            return 1;
        }
        break;
    case 6:
    case 7:
    case 8:
        f_CopyEvilPigCaptureDeformationVertices(EP_MODEL(a), D_80125568[EP_FRAME(a)]);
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
        f_CopyEvilPigCaptureDeformationVertices(EP_MODEL(a), D_80126904[EP_FRAME(a)]);
        if (++EP_FRAME(a) >= 10) {
            EP_FRAME(a) = 9;
            return 1;
        }
        break;
    }
    return 0;
}

typedef struct { s16 x, y, z, pad; } SVec;
typedef struct { u16 x, p0, y, p1, z, p2; } LVec;
extern SVec g_ScratchVectorA;
extern LVec g_ScratchVectorOut;
extern u16 g_Tomba_yaw;
extern u8 D_80126DC8[];
extern void *g_EvilPigIntroScriptsByArea[];
extern void *g_FirstEvilPigCaptureScriptsByArea[];
extern void *g_RepeatEvilPigCaptureScriptsByArea[];
/* Runs the area-indexed capture dialogue and animation scripts before a robe reward, with a final branch
 * based on whether an ordinary Evil Pig was already defeated. */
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
        f_InitializeActorScript(a, 0, D_80126DC8);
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
            f_InitializeActorScript(a, 0, g_RepeatEvilPigCaptureScriptsByArea[g_GameState.area - 10]);
        } else {
            f_InitializeActorScript(a, 0, g_FirstEvilPigCaptureScriptsByArea[g_GameState.area - 10]);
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
        ApplyMatrix(g_Camera.m, &g_ScratchVectorA, &g_ScratchVectorOut);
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
/* Positions the reward actor relative to the shared capture transform and runs the area-indexed script used
 * when all five ordinary Evil Pig robes have been collected. */
s32 f_RunAllEvilPigRobesPresentationScript(u8 *a)
{
    switch (a[6]) {
    case 0:
        a[6]++;
        g_ScratchVectorA.x = 0;
        g_ScratchVectorA.y = -0x690;
        g_ScratchVectorA.z = 0x3E8;
        ApplyMatrix(g_Camera.m, &g_ScratchVectorA, &g_ScratchVectorOut);
        *(u16 *)(a + 0x2E) = g_Camera.pos[0].hi + g_ScratchVectorOut.x;
        *(u16 *)(a + 0x32) = g_Camera.pos[1].hi + g_ScratchVectorOut.y;
        *(u16 *)(a + 0x36) = g_Camera.pos[2].hi + g_ScratchVectorOut.z;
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
extern u8 D_80126A1C[];
extern u8 D_80017FC0[];
extern u8 g_GameplayPhase;
typedef struct { u8 pad[0x5E6]; u16 f5E6; } GameState5E6;
#define G ((u8 *)&g_GameState)
/* Initializes and presents the area-indexed robe reward, grants item 0x12..0x16 with its native message,
 * records the EvilPigsDefeated bit, runs capture scripts, and warps out while marking the area purified. */
void f_UpdateEvilPigRobeRewardActor(u8 *a)
{
    s32 one = 1;
    u8 v;
    u8 *g;
    u8 *q;
    s32 k;

    switch (a[4]) {
    case 0:
        if (f_InitializeMultiPartActorModel(a, 5, g_FileTable[g_EvilPigRobeModelResourcesByArea[g_GameState.area - 10]], D_80126A1C) == 0) {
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
            q = (u8 *)&g_SceneState;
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

#define U(p, o) (*(u16 *)((u8 *)(p) + (o)))
/* Approaches the target Evil Pig in vertical and horizontal axes at a bounded rate and returns true when the
 * capture actor is within 0x40 units. */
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
/* Updates capture-actor deformation, facing, hover motion, and sound/state handoff while the shared capture
 * presentation flag is active. */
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

#define P(p, o) (*(u8 **)((u8 *)(p) + (o)))
extern u8 D_1F800259;
extern u8 D_800BF84C;
/* Moves the capture actor into the Evil Pig, drives linked Pig and model states through capture, starts
 * defeat presentation at zero remaining hits, and otherwise resets for another attempt. */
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
extern u8 D_80126F54[];
extern u8 D_80117FA4[];
void f_UpdateEvilPigRobeRewardActor(u8 *a);
/* Completes an Evil Pig capture: runs dissolve effects, updates the area-indexed defeat event, applies
 * Flame/Earth progress, restores Tomba at the area spawn, then creates the robe reward actor or enters the
 * Last Pig ending branch.\n\nEvent ownership atlas: completes 0x13 Capture Evil Flame Pig!, 0x1B Capture Evil
 * Ice Pig!, 0x22 Capture Evil Ghost Pig!, 0x29 Capture Evil Earth Pig!, 0x30 Capture Evil Water Pig!, 0x37
 * Capture the Last Evil Pig!. */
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
                f_InitializeActorScript(a, 0, D_80126F54);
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
                    W(r, 0x1C) = (s32)D_80117FA4;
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

/* Tests whether the capture actor lies within the battle camera's distance and forward-view cone, queues it
 * for class-4 rendering when visible, and returns the result. */
s32 f_TestEvilPigCaptureActorVisible(u8 *a0)
{
    u8 *a = a0;
    Cam *c = &g_Camera;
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
static inline void epc_circle(u8 *a)
{
    H(a, 0x2E) = ((rcos(H(a, 0x62)) * 1200) >> 12) + 0x12C0;
    H(a, 0x36) = 0x1162 - ((rsin(H(a, 0x62)) * 1200) >> 12);
}
/* Main A0A capture-controller lifecycle. Initializes the capture model and camera focus, tracks hover/facing
 * state, dispatches approach and defeat phases, renders when visible, and publishes its position. */
void f_UpdateEvilPigCaptureControllerActor(u8 *a)
{
    switch (a[4]) {
    case 0:
        switch (a[5]) {
        case 0:
            if (f_InitializeSinglePartActorModel(a, 0xC, 3) != 0) {
                break;
            }
            H(a, 0x62) = 0x400;
            H(a, 0x7C) = -0x4D8;
            H(a, 0x80) = 0x190;
            H(a, 0x82) = 0x320;
            H(a, 0x84) = 0x64;
            H(a, 0x86) = 0xC8;
            H(a, 0x78) = 0x4B0;
            H(a, 0x7A) = 0x12C0;
            H(a, 0x7E) = 0x1162;
            H(a, 0x32) = -0x4D8;
            a[0] = 1;
            a[0x29] = 0;
            H(a, 0x60) = 0;
            H(a, 0x64) = 0;
            H(a, 0x54) = 0;
            H(a, 0x58) = 0;
            H(a, 0x40) = 0;
            D_1F800248 = a;
            H(a, 0x56) = MEMBER_AT(s16, a, 0x62);
            H(a, 0x2E) = ((rcos(MEMBER_AT(s16, a, 0x62)) * 1200) >> 12) + 0x12C0;
            H(a, 0x36) = 0x1162 - ((rsin(H(a, 0x62)) * 1200) >> 12);
            if (D_800BFA1A & 1) {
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
            }
            f_SetCameraFocusPosition(a + 0x2C);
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
            epc_circle(a);
            H(a, 0x62) = (U(a, 0x62) + 8) & 0xFFF;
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
            break;
        case 1:
            if (D_800BF841 == 0) {
                epc_circle(a);
                H(a, 0x62) = (U(a, 0x62) + 8) & 0xFFF;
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
        if (a[1] == 0 && f_TestEvilPigCaptureActorVisible(a) != 0) {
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
s32 func_80117EC8(u8 *p)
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

extern s16 D_80126FAC[];
extern s16 D_800E8046;
s32 func_80117F58(u8 *p)
{
    s16 y;

    switch (p[0x78]) {
    case 0:
        p[0x78]++;
        *(s32 *)(p + 0x38) = f_SpawnTransientEffectAtFixedPosition(D_80126FAC[g_GameState.area - 10], p + 0x2C, -0x32);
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

s32 func_80118004(void *arg0) {
    M2C_FIELD(M2C_FIELD(arg0, void **, 0x38), s8 *, 4) = 2;
    f_PlaySoundEffect(0x37, 0x16, 0);
    return 1;
}

#define S(o) (*(s16 *)(a + (o)))
#define U_b590(o) (*(u16 *)(a + (o)))
extern u8 D_8011BFB4[];
void func_80113B78();
void func_80118038(u8 *a) {
    s32 n;
    s16 k;
    if (a[3] == 0) {
        a[4] = 1;
        S(0x66) = 0;
        S(0x44) = 0x2000;
        func_80041AC0(a);
        S(0x40) = 1;
        S(0x42) = 1;
        S(0x84) = 0x28;
        S(0x86) = 0x78;
    } else {
        n = a[3];
        if (n > 0x10) n = 0x10;
        S(0x42) = n * 2;
        S(0x40) = 0;
        a[0] = 1;
        S(0x80) = n * 8 + 0x28;
        S(0x82) = S(0x80) * 2;
        S(0x84) = 0x28;
        S(0x86) = 0x50;
        S(0x64) = n * 32 + 0x28;
        k = a[3] * 20 + 0x100;
        U_b590(0x62) = U_b590(0x84);
        if (k > 0x200) k = 0x200;
        a[0xB] = 0x16;
        *(void **)(a + 0x7C) = func_80113B78;
        S(0x54) = k;
        S(0x56) = k;
        a[4] = 1;
        a[0xD] = 1;
        *(u8 **)(a + 0x78) = D_8011BFB4;
    }
}

extern u16 g_GroundHeight_u16;
/* func_80118754, inlined */
static inline s32 inl_80118754(u8 *a)
{
    s16 ang;
    s32 r;
    a[0x29] = 0;
    if (a[0x46] == 0) {
        ang = *(u16 *)(a + 0x60);
    } else {
        ang = *(u16 *)(a + 0x60) + 0x800;
    }
    r = f_ProbeActorTerrainAtOffset(a, 0, (s16)(*(u16 *)(a + 0x86) - *(u16 *)(a + 0x84)), ang);
    a[0x29] = r;
    if (a[0x29] == 0) {
        return a[0x29];
    }
    a[0x29] = r & 1;
    return a[0x29];
}
/* func_801187E8, inlined */
static inline s32 inl_801187E8(u8 *a)
{
    s16 h = *(u16 *)(a + 0x86) - *(u16 *)(a + 0x84);
    s16 ang;
    s16 d = 0x3C;
    a[0x5F] = 0;
    if (a[0x46] == 0) {
        ang = *(u16 *)(a + 0x60);
    } else {
        ang = *(u16 *)(a + 0x60) + 0x800;
    }
    if (f_ResolveActorRadialTerrainContact(a, d, h, ang) == 0 && f_ResolveActorRadialTerrainContact(a, d, (s16)-(h + 0x28), ang) == 0) {
        return 0;
    }
    a[0x5F] = 1;
    return 1;
}
void func_80118158(u8 *a)
{
    s32 s, c;
    s16 t;

    switch (a[4]) {
    case 0:
        func_80118038(a);
        break;
    case 1:
        if (a[3] == 0) {
            if (*(u16 *)(D_1F80024C_u8Ptr + 4) == 0x102) {
                a[4] = 3;
                break;
            }
            if (g_UsingItem != 0) {
                break;
            }
            if (--*(s16 *)(a + 0x40) == 0) {
                *(s16 *)(a + 0x40) = 5;
                func_801185FC(a, *(s16 *)(a + 0x42));
                if (++*(s16 *)(a + 0x42) >= 0x15) {
                    a[4] = 2;
                    break;
                }
            }
            s = (rcos(*(s16 *)(a + 0x64)) * *(s16 *)(a + 0x44)) >> 12;
            c = (rsin(*(s16 *)(a + 0x64)) * *(s16 *)(a + 0x44)) >> 12;
            if (a[0x46] != 0) {
                s = -s;
            }
            *(s32 *)(a + 0x30) += c << 8;
            *(s32 *)(a + 0x2C) += *(s16 *)(a + 0x48) * s;
            *(s32 *)(a + 0x34) += *(s16 *)(a + 0x4C) * s;
            func_80041AC0(a);
            if (a[6] == 0) {
                inl_801187E8(a);
                if (inl_80118754(a) != 0) {
                    *(s16 *)(a + 0x64) = 0;
                    a[6]++;
                }
            } else {
                if (inl_801187E8(a) != 0 && ++*(s16 *)(a + 0x66) >= 6) {
                    a[4] = 2;
                    break;
                }
                func_80048894(a);
                *(s16 *)(a + 0x32) = g_GroundHeight_u16 - (*(s16 *)(a + 0x86) - *(s16 *)(a + 0x84));
            }
        } else {
            if (D_1F800259 != 0) {
                a[4] = 3;
                break;
            }
            if (g_UsingItem == 0) {
                if (*(s16 *)(a + 0x78) == 0) {
                    a[4] = 2;
                    break;
                }
                if (++*(s16 *)(a + 0x40) >= 0x13) {
                    a[0] = 2;
                }
                *(s16 *)(a + 0x62) += *(s16 *)(a + 0x42);
                if (*(s16 *)(a + 0x64) < *(s16 *)(a + 0x62)) {
                    *(s16 *)(a + 0x62) = *(s16 *)(a + 0x64);
                }
                t = *(s16 *)(a + 0x62);
                *(s16 *)(a + 0x84) = t;
                *(s16 *)(a + 0x86) = t + 0x28;
            }
            a[1] = 1;
            f_QueueClass2Or9ActorForRender(a);
        }
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

typedef struct {
    s16 x, y, z, p;
} SV_4634;
extern SV_4634 g_ScratchVectorA_SV;
extern SV_4634 g_ScratchVectorB;
extern void func_80118158();
extern u8 *f_AllocateActorRecordByType();
u8 *func_801185FC(u8 *a, s32 n) {
    u8 *e = f_AllocateActorRecordByType(0, 2, 0);
    SV_4634 *v;
    SV_4634 *o;
    if (e == NULL) {
        return NULL;
    }
    *(void (**)())(e + 0x1C) = func_80118158;
    P(e, 0x10) = a;
    e[2] = 0x49;
    e[3] = n;
    if (n == 0) {
        UH(e, 0x64) = UH(a, 0x70);
        e[0x2A] = a[0x2A];
        UH(e, 0x60) = UH(a, 0x60);
        e[0x46] = a[0xBE];
        g_ScratchVectorA_SV.x = 0x96;
        v = &g_ScratchVectorA_SV;
        o = &g_ScratchVectorB;
        v->y = -0x14;
        v->z = 0;
        ApplyMatrixSV(P(a, 0xC4) + 0x18, v, o);
        UH(e, 0x2E) = UH(P(a, 0xC4), 0x2C) + (u16)g_ScratchVectorB.x;
        UH(e, 0x32) = UH(P(a, 0xC4), 0x30) + (u16)o->y;
        UH(e, 0x36) = UH(P(a, 0xC4), 0x34) + (u16)o->z;
    } else {
        UH(e, 0x2E) = UH(a, 0x2E);
        UH(e, 0x32) = UH(a, 0x32);
        UH(e, 0x36) = UH(a, 0x36);
        e[0x2A] = a[0x2A];
        UH(e, 0x60) = UH(a, 0x60);
    }
    return e;
}

u8 func_80118754(u8 *a)
{
    s16 ang;
    s32 r;
    a[0x29] = 0;
    if (a[0x46] == 0) {
        ang = *(u16 *)(a + 0x60);
    } else {
        ang = *(u16 *)(a + 0x60) + 0x800;
    }
    r = f_ProbeActorTerrainAtOffset(a, 0, (s16)(*(u16 *)(a + 0x86) - *(u16 *)(a + 0x84)), ang);
    a[0x29] = r;
    if (a[0x29] == 0) {
        return a[0x29];
    }
    a[0x29] = r & 1;
    return a[0x29];
}

s32 func_801187E8(u8 *a)
{
    s16 h = *(u16 *)(a + 0x86) - *(u16 *)(a + 0x84);
    s16 ang;
    s16 d = 0x3C;
    a[0x5F] = 0;
    if (a[0x46] == 0) {
        ang = *(u16 *)(a + 0x60);
    } else {
        ang = *(u16 *)(a + 0x60) + 0x800;
    }
    if (f_ResolveActorRadialTerrainContact(a, d, h, ang) == 0 && f_ResolveActorRadialTerrainContact(a, d, (s16)-(h + 0x28), ang) == 0) {
        return 0;
    }
    a[0x5F] = 1;
    return 1;
}

typedef struct { u8 pad0[0x10]; u8 *f10; u8 pad14[0x34]; s16 f48; u16 f4A; u16 f4C; u16 f4E; } Act88C0;
typedef struct { u16 xl, xh, yl, yh, zl, zh; } Pos6;
#define S_c10a(p, o) (*(s16 *)((u8 *)(p) + (o)))
void func_801188C0(u8 *a) {
    u8 *g;
    u8 *b;
    s32 dx, dz;
    s32 pos[3];
    a[0] = 1;
    S_c10a(a, 0x40) = 0x32;
    a[5]++;
    g = g_Tomba;
    U(a, 0x2E) = U(g, 0x2E);
    U(a, 0x32) = U(g, 0x32) - 0xA28;
    U(a, 0x36) = U(g, 0x36);
    a[0x2A] = g[0x2A];
    func_80048894(a);
    S_c10a(a, 0x76) = g_GroundHeight_u16 - 0x32;
    b = (u8 *)f_SpawnTransientEffect(0xB0A, 0);
    *(u8 **)(a + 0x10) = b;
    if (b != 0) {
        ((Act88C0 *)b)->f10 = a;
        ((Act88C0 *)b)->f48 = 0;
        ((Act88C0 *)b)->f4E = g_GroundHeight_u16;
        ((Act88C0 *)b)->f4A = g_GroundYaw;
        b[0x2A] = a[0x2A];
        dx = (rcos((s16)g_GroundYaw) << 7) >> 12;
        dz = -(rsin((s16)g_GroundYaw) << 7) >> 12;
        pos[0] = W(a, 0x2C);
        pos[1] = W(a, 0x30);
        pos[2] = W(a, 0x34);
        U(a, 0x2E) = ((Pos6 *)pos)->xh + dx;
        U(a, 0x36) = ((Pos6 *)pos)->zh + dz;
        func_80048894(a);
        U(b, 0x4C) = g_GroundPitch;
        U(a, 0x2E) = ((Pos6 *)pos)->xh - dx;
        U(a, 0x36) = ((Pos6 *)pos)->zh - dz;
        func_80048894(a);
        U(b, 0x32) = g_GroundPitch;
        U(a, 0x2E) = ((Pos6 *)pos)->xh;
        U(a, 0x36) = ((Pos6 *)pos)->zh;
    }
}

extern u8 D_80127170[];
extern u8 D_8011C090[];
void func_80113C70();
void func_80118A5C(u8 *a) {
    s32 k;
    switch (a[4]) {
    case 0:
        S_c10a(a, 0x80) = 0x78;
        S_c10a(a, 0x82) = 0xF0;
        S_c10a(a, 0x84) = 0xC8;
        S_c10a(a, 0x86) = 0x154;
        a[4] = 1;
        a[0x5E] = 0;
        S_c10a(a, 0x40) = D_80127170[a[3]];
        a[0xB] = 0x16;
        *(void **)(a + 0x7C) = func_80113C70;
        a[0xD] = 1;
        *(u8 **)(a + 0x78) = D_8011C090;
        break;
    case 1:
        k = a[5];
        switch (k) {
        case 0:
            if (g_UsingItem == 0) {
                if (--S_c10a(a, 0x40) == 0) {
                    func_801188C0(a);
                    f_PlaySoundEffect(6, 0x16, 0);
                }
            }
            break;
        case 1:
            f_TestAndQueueActorForRender(a);
            if (g_UsingItem == 0) {
                U(a, 0x32) += 0x82;
                if (--S_c10a(a, 0x40) <= 0 || S_c10a(a, 0x32) >= S_c10a(a, 0x76)) {
                    f_PlaySoundEffect(0x8C, (s8)((1 - a[3]) * 2), 0);
                    func_80118CE0(a);
                    S_c10a(a, 0x40) = 7;
                    a[0x5E] = 1;
                    a[5]++;
                }
            }
            break;
        case 2:
            f_TestAndQueueActorForRender(a);
            if (--S_c10a(a, 0x40) == 0) {
                a[0] = 2;
                a[4] = 2;
            }
            break;
        }
        break;
    case 2:
        a[4] = 3;
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void func_80118A5C();
u8 *func_80118C8C(s32 a)
{
    u8 *p = f_AllocateActorRecordByType(0, 2, 0);
    if (p == 0) {
        return 0;
    }
    *(void **)(p + 0x1C) = func_80118A5C;
    p[2] = 0x4B;
    p[3] = a;
    return p;
}

void func_80118CE0(s32 arg0) {
    s32 temp_s0;

    temp_s0 = arg0 + 0x2C;
    f_SpawnTransientEffectAtFixedPosition(0xB05, temp_s0, -0x1E);
    f_SpawnTransientEffectAtFixedPosition(0xB05, temp_s0, -0x1E);
    f_SpawnTransientEffectAtFixedPosition(0xB09, temp_s0, -0x28);
    f_SpawnTransientEffectAtFixedPosition(0xB0B, temp_s0, 0);
}

typedef struct { u16 a, b; } Range;
extern Range D_801277DC[];
extern Range D_801277F4[];
extern Range D_8012781C[];
extern Range D_80127854[];
extern u8 *g_AreaVoiceDiscBaseSector;
void func_80118D40(s16 kind, s16 idx)
{
    Range *t;
    s32 n, base;
    u8 *p;
    switch (kind) {
    case 0:
        t = D_801277DC;
        n = 3;
        base = 0;
        break;
    case 1:
        t = D_801277F4;
        n = 0x1D;
        base = 0x1C4;
        break;
    case 2:
        t = D_8012781C;
        n = 0x1F;
        base = 0x1C8;
        break;
    case 3:
        t = D_80127854;
        n = 9;
        base = 0x272;
        break;
    default:
        return;
    }
    p = g_AreaVoiceDiscBaseSector + t[idx].a * 32 + base * 32;
    f_StartStreamedAudioRange(n, p, p + (t[idx].b + 1) * 32, 0);
}

extern s16 g_ResidentMusicVabId;
extern M2C_UNK D_801271F4;
void f_UpdateEvilPigBagOfferingSequence(void) {
    f_OpenSequencedMusicSlot(0xA, &D_801271F4, 0x10, g_ResidentMusicVabId);
}
