#include "common.h"
#include "game.h"
#include "m2c.h"
#include "gte.h"
#include "psyq/gtemac.h"

extern u8 D_1F800246_u8;
#define H(p, o) (*(s16 *)((u8 *)(p) + (o)))

void func_80109308(u8 *a, u8 *b)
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
void func_80109440(u8 *a, u8 *b)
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

#define UH(p, o) (*(u16 *)((u8 *)(p) + (o)))
extern u8 *D_1F800260;
extern s8 g_TombaSupportTransitionClass_s8Array[];
extern u8 g_SceneState_u8Array[];
extern u8 D_800BF81E;
/* func_8010A448, inlined */
static inline s32 inl_8010A448(u8 *a)
{
    u8 *o = D_1F800260;
    if (o == NULL) {
        return 0;
    }
    if (H(o, 0x2C) + H(a, 0x80) < H(a, 0x2E)) {
        return 0;
    }
    UH(a, 0x2E) = UH(o, 0x2C) + UH(a, 0x80);
    return 1;
}
void func_8010967C(a)
u8 *a;
{
    u8 *g = g_SceneState_u8Array;
    u16 v;
    s32 s;

    if (((s8 *)g)[5] != 0) {
        return;
    }
    if (*(s32 *)(g + 0x48) == 0x80 && inl_8010A448(a)) {
        if (a[0x2A] < 0xF) {
            a[0x2B] = (H(a, 0x140) + 0x800) >> 4;
        } else {
            a[0x2B] = UH(a, 0x140) >> 4;
        }
        f_TryApplyTombaActorDamage(a, 0, 1, 1);
    }
    v = UH(a, 0x6A);
    s = v & 0xF00;
    if (!(v & 0x8000)) {
        return;
    }
    D_800BF81E = 0;
    if (s == 0x100 || s == 0x200) {
        if (a[4] >= 2) {
            return;
        }
        if (UH(a, 0x17E) & 0x100) {
            if (((a[0x146] != 4) || (*((u8 *)g_TombaSupportTransitionClass_s8Array) == 0)) && (a[0x181] == 0)) {
                if (a[5] == 6) {
                    H(a, 0x6A) = 0;
                    a[5] = 0x32;
                    a[0x149] = (a[0x149] & 1) | 2;
                } else {
                    a[5] = 0x1D;
                    a[6] = 0;
                }
                a[4] = 1;
                a[7] = 0;
                if (a[0x144] == 1) {
                    a[0x144] = 0;
                }
            }
        } else {
            a[0] = 3;
            a[4] = 2;
            a[5] = 4;
            a[6] = 0;
            a[7] = 0;
        }
    } else if (s == 0x700) {
        a[0] = 3;
        a[4] = 2;
        H(a, 0x6A) = 0;
        a[5] = 5;
        a[6] = 0;
        a[7] = 0;
    }
}

#define FU(p, o) (*(u16 *)((p) + (o)))
#define FS(p, o) (*(s16 *)((p) + (o)))
void func_80109870(u8 *a, u8 *b)
{
    s16 dx, dz, dy, e, f;
    u16 h, bh, ah;
    u16 r;
    s16 rs;
    s32 s, k;
    s32 m, t;
    s32 ang;

    dx = FU(a, 0x2E) - FU(b, 0x2E);
    dz = FU(a, 0x36) - FU(b, 0x36);
    r = SquareRoot0(dx * dx + dz * dz);
    if (r > FS(a, 0x80) + FS(b, 0x80)) {
        return;
    }
    dy = FU(a, 0x32) - FU(b, 0x32);
    bh = FU(b, 0x84); ah = FU(a, 0x84); h = bh + ah;
    if ((u16)(dy + h) > FS(a, 0x86) + FS(b, 0x86)) {
        return;
    }
    if (dy < 0) {
        dy = -dy;
        e = h;
        f = -h;
    } else {
        f = e = FU(b, 0x86) - bh + (FU(a, 0x86) - ah);
    }
    rs = r;
    s = FS(a, 0x80) + FS(b, 0x80) - rs;
    k = e - dy;
    if (s < k) {
        s32 d;
        ang = ratan2(-dz, dx);
        g_ContactAngle = ang;
        m = (rcos(ang) * (FS(a, 0x80) + FS(b, 0x80))) >> 12;
        t = rsin(g_ContactAngle) * (FS(a, 0x80) + FS(b, 0x80));
        d = (s16)g_ContactAngle;
        FS(a, 0x2E) = FU(b, 0x2E) + m;
        FS(a, 0x36) = FU(b, 0x36) - (t >> 12);
        a[0x5F] = f_TestWrappedAngleSide(d, FS(a, 0x140), 1) + 2;
        return;
    }
    if (a[0x145] & 1) {
        return;
    }
    *(s32 *)(a + 0x30) = (FS(b, 0x32) + f) << 16;
    if (rs < FS(a, 0x80) + FS(b, 0x80) - 100) {
        if (a[0x145] == 0) {
            b[0x29] = 1;
            if (a[5] == 0x18) {
                a[0x29] = 1;
                return;
            }
        } else {
            b[0x29] = 2;
            if (a[4] < 2) {
                s32 v;
                if (a[5] == 0x18) {
                    return;
                }
                v = FU(a, 0x4A);
                a[0x29] = 1;
                a[0x145] = 0;
                FU(a, 0x4A) = 0;
                a[0x148] = 0;
                a[5] = 0x18;
                a[6] = 0xE;
                a[7] = 0;
                FS(a, 0x50) = -v;
                return;
            }
        }
    }
    f_ApplyTombaSupportedContactState(a);
}

extern u8 **g_ActorListA;
extern u8 g_ActorListACount;
extern s16 g_ActorListBCount_s16;
extern u8 g_ActorListBCount;
extern u8 g_ActorLoopCount2;
extern u8 g_ActorLoopCount_u8;
extern u8 **g_ActorListB;
void func_80109B30(void)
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
                    case 0x48:
                        if (func_8002421C(e) == 2) {
                            e[0x29] = 1;
                        }
                        break;
                    case 0x18:
                        if (e[0] == 4 && func_800240FC(e) != 0) {
                            e[0x5E] = 1;
                            e[0] = 10;
                        }
                        break;
                    case 0x64:
                        if (e[2] == 0x69) {
                            func_80109308(e, o);
                        }
                        break;
                    }
                }
            }
        }
    }
}

void func_80109CEC(void)
{
    u8 **l = g_ActorListA;
    u8 *p;
    u8 *t;
    s32 r;
    u32 w;
    g_ActorLoopCount2 = g_ActorListACount;
    while (g_ActorLoopCount2 != 0) {
        p = *l++;
        w = *(u32 *)p;
        g_ActorLoopCount2--;
        if ((w & 0xFF00FF) == 0x690004) {
            t = D_1F800260;
            if (t == 0) {
                r = 0;
            } else if (*(s16 *)(t + 0x2C) + *(s16 *)(p + 0x80) < *(s16 *)(p + 0x2E)) {
                r = 0;
            } else {
                *(s16 *)(p + 0x2E) = *(s16 *)(t + 0x2C) + *(s16 *)(p + 0x80);
                r = 1;
            }
            if (r != 0) {
                p[0x5E] = 1;
                p[0] = 0xA;
            }
        }
    }
}

void func_80109DB8(u8 *a)
{
    u8 **l;
    u8 *e;

    l = g_ActorListA;
    g_ActorLoopCount_u8 = g_ActorListACount;
    while (g_ActorLoopCount_u8 != 0) {
        e = *l;
        g_ActorLoopCount_u8--;
        l++;
        if (e[0] & 1) {
            switch (e[2]) {
            case 0xD0:
                if (f_TestActorCylinderOverlap(a, e) != 0) {
                    a[0x2B] = g_ContactAngle >> 4;
                    f_TryApplyTombaActorDamage(a, e, 1, 1);
                }
                break;
            case 0xD2:
                if (f_TestActorCylinderOverlap(a, e) != 0) {
                    if (g_GameState.pad1[0x266] == 0) {
                        a[0x2B] = g_ContactAngle >> 4;
                        f_TryApplyTombaActorDamage(a, e, 1, 1);
                    }
                    e[0] = 2;
                    e[0x5F] = 1;
                }
                break;
            case 0x69:
                func_80109440(a, e);
                break;
            }
        }
    }
}

extern u8 *g_ActiveWorldActors;
void func_80109F44(void)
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
            if ((e[0] & 1) && e[2] == 0x69 && f_TestActorCylinderOverlap(p, e) != 0) {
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

extern s16 g_ActorListBCount_s16_2;
void func_8010A0C0(void)
{
    u8 *a;
    u8 **p;
    u8 *b;
    s32 k1, k2;
    if (g_ActorListBCount_s16_2 == 0) {
        return;
    }
    for (a = g_ActiveWorldActors; a != NULL; a = *(u8 **)(a + 0x24)) {
        if ((a[0] & 1) && a[0x2B] == 0) {
            p = g_ActorListB;
            g_ActorLoopCount_u8 = *(u8 *)&g_ActorListBCount_s16_2;
            while (g_ActorLoopCount_u8 != 0) {
                b = *p;
                g_ActorLoopCount_u8--;
                p++;
                if (b[0] & 1) {
                    switch (b[2]) {
                    case 0x12:
                    case 0x48:
                        f_ResolveActiveColliderActorContact(a, b, 0);
                        break;
                    }
                }
            }
        }
    }
}

extern u8 g_ScriptedInteractionMode;
extern u8 g_Tomba[];
/* func_8010A59C, inlined */
static inline void inl_8010A59C(u8 *a)
{
    u8 **l = g_ActorListB;
    u8 *p;
    g_ActorLoopCount_u8 = g_ActorListBCount;
    while (g_ActorLoopCount_u8 != 0) {
        p = *l;
        g_ActorLoopCount_u8--;
        l++;
        if (p[0] & 1) {
            switch (p[2]) {
            case 0x12:
                f_ResolveTombaType12ActorContact(a, p);
                break;
            case 0x48:
                func_80109870(a, p);
                break;
            }
        }
    }
}
void func_8010A1D4(void)
{
    u8 *g = g_Tomba;

    f_PrepareTombaCollisionFrame(g);
    switch (g[0]) {
    case 0:
    case 6:
        break;
    case 2:
        if (*(u32 *)(g + 0x158) < 2) {
            inl_8010A59C(g);
        }
        break;
    case 1:
    case 3:
    case 4:
    case 5:
    case 7:
    default:
        f_ResolveTombaClass5ActorContacts(g);
        func_80109DB8(g);
        if (*(u32 *)(g + 0x158) < 2) {
            inl_8010A59C(g);
        }
        break;
    }
    func_80109F44();
    func_8010A0C0();
    func_80109CEC();
    func_80109B30();
    if (g_ScriptedInteractionMode == 0) {
        func_8010967C(g);
    }
}

void func_8010A3DC(void *arg0) {
    if (M2C_FIELD(arg0, u8 *, 0x181) == 0) {
        if (M2C_FIELD(arg0, u8 *, 5) == 6) {
            M2C_FIELD(arg0, s16 *, 0x6A) = 0;
            M2C_FIELD(arg0, u8 *, 5) = 0x32U;
            M2C_FIELD(arg0, u8 *, 0x149) = (u8) ((M2C_FIELD(arg0, u8 *, 0x149) & 1) | 2);
        } else {
            M2C_FIELD(arg0, u8 *, 5) = 0x1DU;
            M2C_FIELD(arg0, s8 *, 6) = 0;
        }
        M2C_FIELD(arg0, s8 *, 4) = 1;
        M2C_FIELD(arg0, s8 *, 7) = 0;
        if (M2C_FIELD(arg0, u8 *, 0x144) == 1) {
            M2C_FIELD(arg0, u8 *, 0x144) = 0U;
        }
    }
}

#define UH(p, o) (*(u16 *)((u8 *)(p) + (o)))
s32 func_8010A448(u8 *a)
{
    u8 *o = D_1F800260;
    u16 y;
    if (o == NULL) {
        return 0;
    }
    if (H(o, 0x2C) + H(a, 0x80) < H(a, 0x2E)) {
        return 0;
    }
    UH(a, 0x2E) = UH(o, 0x2C) + UH(a, 0x80);
    return 1;
}

void func_8010A49C(void) {
    if (*(u8 *)0x1F800137 == 0) {
        func_8010967C();
    }
}

void func_8010A4C8(u8 *a, void *b)
{
    if (f_TestActorCylinderOverlap(a, b) != 0) {
        a[0x2B] = g_ContactAngle >> 4;
        f_TryApplyTombaActorDamage(a, b, 1, 1);
    }
}

extern u8 g_MermaidScaleItem;
void func_8010A520(u8 *a, u8 *b)
{
    if (f_TestActorCylinderOverlap(a, b) != 0) {
        if (g_MermaidScaleItem == 0) {
            a[0x2B] = g_ContactAngle >> 4;
            f_TryApplyTombaActorDamage(a, b, 1, 1);
        }
        b[0] = 2;
        b[0x5F] = 1;
    }
}

void func_8010A59C(u8 *a)
{
    u8 **l = g_ActorListB;
    u8 *p;
    g_ActorLoopCount_u8 = g_ActorListBCount;
    while (g_ActorLoopCount_u8 != 0) {
        p = *l;
        g_ActorLoopCount_u8--;
        l++;
        if (p[0] & 1) {
            switch (p[2]) {
            case 0x12:
                f_ResolveTombaType12ActorContact(a, p);
                break;
            case 0x48:
                func_80109870(a, p);
                break;
            }
        }
    }
}

s32 func_8010A660(void) {
    return 0;
}

#define W(p, o) (*(s32 *)((u8 *)(p) + (o)))
extern s16 g_WaterHeight;
extern u16 g_FrameCounter;
void func_8010A668(u8 *a, s32 arg1)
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
        if (!(g_FrameCounter & arg1)) {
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
void func_8010AB24(u8 *a) {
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
        func_8010A668(a, 0);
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
        func_8010A668(a, 0);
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
        if ((u16)(g_FrameCounter % 15) == 0) {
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
        func_8010A668(a, 1);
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
        if ((u16)(g_FrameCounter % 7) == 0) {
            f_PlaySoundEffect(0x33, 0, 0);
        }
        break;
    }
}

void func_8010AF4C(u8 *a) {
    s32 r;
    switch (a[6]) {
    case 0xE:
        f_ReadTombaDirectionalInput(a, 1);
        f_UpdateTombaMovementOrientation(a);
        f_SetTombaJumpLaunchVelocity(a, 0);
        a[0x146] = 0;
        a[6]++;
        f_ClearTombaInteractionState(a);
        H(a, 0x58) = 0;
        f_SetTombaAnimationIfChanged(a, 0x16, 3);
        break;
    case 0xF:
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
                    UH(a, 0x4A) -= 0x800;
                } else {
                    UH(a, 0x4A) -= 0x400;
                }
            }
            f_PlaySoundEffect(0xF, 0, 0);
            f_PlaySoundEffect(0x25, 0, 0);
            f_SetTombaAnimationIfChanged(a, 0x12, 4);
            f_SpawnTombaTerrainContactEffect(a, a + 0x2C, 0);
        }
        break;
    default:
        return;
    }
    f_UpdateTombaModelOrientationFromFacing(a);
}

extern u16 g_WaterHeight_u16;
extern s16 g_GroundHeight_s16;
s32 func_8010B09C(u8 *a, u8 *b) {
    s16 v[8];

    switch ((U(b, 0x6A) >> 8) & 0xF) {
    case 1:
        v[1] = U(a, 0x2E);
        v[3] = g_WaterHeight_u16;
        v[5] = U(a, 0x36);
        if (b[0x145] != 0) {
            f_SpawnFlaggedTransientEffectAtFixedPosition(0xF06, v, -0xA);
            v[3] += 0x50;
            f_SpawnFlaggedTransientEffectAtFixedPosition(0xF0C, v, -0xA);
            f_PlaySoundEffect(7, 0, 0);
            return 2;
        }
        f_SpawnFlaggedTransientEffectAtFixedPosition(8, v, -0x50);
        return 1;
    case 2:
        if (f_QueryActorTerrainSurface(a, H(a, 0x32)) == 0) {
            return 0;
        }
        if (H(b, 0x32) + H(b, 0x84) - g_GroundHeight_s16 < 0x15) {
            return 4;
        }
        v[1] = U(a, 0x2E);
        v[3] = g_GroundHeight_s16;
        v[5] = U(a, 0x36);
        f_SpawnFlaggedTransientEffectAtFixedPosition(0xF06, v, -0xA);
        if ((s16)abs(H(b, 0x44)) > 0x1000) {
            v[1] = U(a, 0x2E);
            v[3] = g_GroundHeight_s16;
            v[5] = U(a, 0x36);
            f_SpawnFlaggedTransientEffectAtFixedPosition(8, v, -0x50);
        }
        return 3;
    }
    return 0;
}

#define H_f12c(p, o) (*(s16 *)((u8 *)(p) + (o)))
extern u8 D_80118034[];
#define H_f12c(p, o) (*(s16 *)((u8 *)(p) + (o)))
void func_8010B238(u8 *a, u8 *b) {
    u8 k;
    s32 r;
    s32 v;
    s16 w;
    s32 pad[4];

    switch (a[5]) {
    case 0:
        k = b[0x181];
        if (k == 0 || a[0x5F] == 0) {
            a[0x5F] = k;
            r = func_8010B09C(a, b);
            if (r != 0) {
                a[5] = r;
                if (r == 2) {
                    H_f12c(a, 0xE) = 10;
                    return;
                }
                w = abs(H_f12c(b, 0x44));
                if (w > 0x3800) {
                    w = 0x3800;
                }
                H_f12c(a, 0xE) = D_80118034[w >> 11];
                if (w > 0x800) {
                    a[6] = 0;
                    return;
                }
                a[6] = 1;
                return;
            }
        }
        break;
    case 1:
    case 3:
        if (--H_f12c(a, 0xE) == 0) {
            goto reset;
        }
        if (a[6] != 0) {
            v = H_f12c(b, 0x44);
            if (v < 0) {
                v = -v;
            }
            if (v > 0x800) {
                goto reset;
            }
            if (b[0x145] != 0) {
                a[5] = 0;
            }
        }
        break;
    case 4:
    reset:
        a[5] = 0;
        break;
    case 2:
        if (--H_f12c(a, 0xE) == 0) {
            a[5] = 0;
        }
        break;
    case 5:
        if (--a[0x2B] == 0) {
            a[5] = 0;
        }
        break;
    }
}

void func_8010B3E8(void) {
    ((void (*)())func_8010AB24)();
}

void func_8010B408(void *a, void *b)
{
    f_AdvanceTombaAlongMovementVector(a, 1);
    func_8010A668(a, b);
    f_UpdateTombaMovementOrientation(a);
}

extern s8 g_ScriptedAudioMixBoost_s8Array[];
extern u8 D_800BFA1A;
void func_8010B450(void *arg0) {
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
    if (!(D_800BFA1A & 0x10)) {
        f_BeginScriptedInteractionAudio(1, 5);
        f_StopVoicePlayback();
        M2C_FIELD(arg0, s8 *, 4) = 4;
    }
}

extern u16 g_GroundHeight;
void func_8010B4F4(u8 *a)
{
    s16 v[8];

    v[1] = *(u16 *)(a + 0x2E);
    v[3] = g_GroundHeight;
    v[5] = *(u16 *)(a + 0x36);
    f_SpawnFlaggedTransientEffectAtFixedPosition(0xF06, v, -0xA);
    v[3] += 0x50;
    f_SpawnFlaggedTransientEffectAtFixedPosition(0xF0C, v, -0xA);
    f_PlaySoundEffect(7, 0, 0);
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
void func_8010B568(u8 *a, u8 *b, s32 ang)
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

typedef struct {
    u8 pad[8];
    s16 x, y, z;
} Pos;
typedef struct { u16 lo; s16 hi; } Half;
extern Pos g_SceneState;
extern s16 g_CameraDistance_s16_2;
extern u8 g_Camera_u8Array_3[];
extern s32 g_Area0SpawnedIndexedPickupMask;
extern u8 g_CameraUp;
extern u8 D_800BFA5B;
extern s16 *g_WarpSpawnTables[];
static inline void chk(u8 *a, u8 *p)
{
    u8 k;
    if (g_Area0SpawnedIndexedPickupMask != 0x80) {
        return;
    }
    k = p[0x2A];
    if (k >= 7) {
        if (k < 0x13) {
            return;
        }
    }
    {
        u8 *d = g_Camera_u8Array_3;
        if (H(d, 2) < 0x3138) {
            H(d, 2) = 0x3138;
            a[0x66] |= 1;
        }
    }
}
void func_8010B78C(u8 *a)
{
    u8 *pl = g_Tomba;
    Half v[3];

    switch (a[3]) {
    case 0:
        g_CameraUp = 2;
        H(a, 0x56) = 0;
        g_CameraDistance_s16_2 = -0x8CA;
        a[3]++;
        break;
    case 1:
        if (D_1F800246_u8 == 0) {
            chk(a, g_Tomba);
            break;
        }
        {
            u8 *p = g_Tomba;
            a[0x64] |= 0x80;
            a[3]++;
            func_8010B568(a, p, 0);
            chk(a, p);
        }
        f_ApproachCameraPositionAndRebuildView(a, a + 0x38);
        break;
    case 2:
    {
        u8 s = D_1F800246_u8;
        if (s == 0) {
            u8 *d = g_Camera_u8Array_3;
            u8 *g;
            H(a, 0x56) = 0;
            H(d, 0x1E) = -0x8CA;
            g = (u8 *)&g_SceneState;
            g[0x19] = 2;
            if (W(g, 0x48) == 1) {
                u8 *q;
                s16 *t;
                a[3] = 4;
                H(d, 2) = 0x2F3F;
                H(d, 6) = -0xE54;
                q = D_1F800260;
                H(d, 0xA) = 0x25CA;
                H(a, 0x3A) = U(q, 0x2C);
                H(a, 0x3E) = U(q, 0x2E) - 0x1F4;
                H(a, 0x42) = U(q, 0x30);
                H(a, 0x68) = 0xF;
                t = g_WarpSpawnTables[g_GameState.area];
                t += 8;
                W(pl, 0x2C) = t[0] << 16;
                if (H(pl, 0x17E) < 0) {
                    W(pl, 0x30) = t[1] << 16;
                    H(pl, 0x32) += 0x46;
                } else {
                    W(pl, 0x30) = t[1] << 16;
                }
                W(pl, 0x34) = t[2] << 16;
                pl[0x2A] = ((u8 *)t)[6] & 0x7F;
                pl[4] = 4;
                pl[5] = 0x21;
                pl[6] = 0;
                pl[7] = 0;
                f_SetTombaAnimationIfChanged(pl, 2, 0);
                H(pl, 0x56) = 0x800;
                pl[0x145] = 0;
                f_ClearTombaInteractionState(pl);
                f_ResetTombaControlState(pl);
                {
                    u8 *g2 = (u8 *)&g_SceneState;
                    if (g2[0x39] != 0) {
                        g2[1] = 0;
                        g2[0x39] = 0;
                    }
                }
            } else {
                a[0x64] &= 0x7F;
                a[3]++;
                f_UpdateCameraFollowTomba();
                H(a, 0x68) = 0xC;
            }
            break;
        }
        if (s == 1) {
            func_8010B568(a, g_Tomba, 0);
        }
        chk(a, g_Tomba);
        f_ApproachCameraPositionAndRebuildView(a, a + 0x38);
        break;
    }
    case 3:
        if (--H(a, 0x68) == 0) {
            u8 *g = (u8 *)&g_SceneState;
            if (g[0x39] != 0) {
                g[1] = 0;
                g[0x39] = 0;
            }
            a[3] = 1;
        }
        chk(a, g_Tomba);
        break;
    case 4:
        f_SnapCameraPositionAndRebuildView(a, a + 0x38);
        v[0].hi = 0x3DEB;
        v[1].hi = -0x10DA;
        v[2].hi = 0x2B96;
        f_ApproachFixedPosition3D(g_Camera_u8Array_3, v, 0xF0);
        if (H(a, 0x68) == 0) {
            if (D_800BFA5B != 0 && (g_ButtonsPressedThisFrame & 0x4000)) {
                g_Area0SpawnedIndexedPickupMask = 2;
            }
            if (g_Area0SpawnedIndexedPickupMask == 2) {
                H(a, 0x68) = 0xC;
                a[3]++;
            }
        } else {
            H(a, 0x68)--;
        }
        break;
    case 5:
    {
        u8 *d = g_Camera_u8Array_3;
        u8 *q;
        H(d, 2) = 0x3DEB;
        H(d, 6) = -0x10DA;
        q = D_1F800260;
        H(d, 0xA) = 0x2B96;
        H(a, 0x3A) = U(q, 0x2C);
        H(a, 0x3E) = U(q, 0x2E) - 0x1F4;
        H(a, 0x42) = U(q, 0x30);
        f_SnapCameraPositionAndRebuildView(a, a + 0x38);
        if (--H(a, 0x68) == 0) {
            D_800BFA5B = 1;
            g_Area0SpawnedIndexedPickupMask = 0x80;
            g_ScriptedInteractionMode = 0;
            a[3] = 1;
            a[0x64] &= 0x7F;
        }
        break;
    }
    }
}

void func_8010BCB8(void) {
}

void func_8010BCC0(void) {
}

void func_8010BCC8(u8 *a)
{
    u8 *pl = g_Tomba;
    Cam *c;
    if (g_Area0SpawnedIndexedPickupMask != 0x80) {
        return;
    }
    if (pl[0x2A] >= 7) {
        if (pl[0x2A] < 0x13) {
            return;
        }
    }
    {
        c = &g_Camera;
        if ((s16)c->at[0].hi < 0x3138) {
            c->at[0].hi = 0x3138;
            a[0x66] |= 1;
        }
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
    s16 count;
    u8 padA[2];
    u8 *list[15];
} Owner;
extern Spawn *g_EvilPigBattlePlacementTablesByScene[];
typedef struct { u8 x, y, z; s8 t; } Spark;
typedef struct { s16 a, b, c, d; } S8;
typedef struct { s16 x, y, z, pad; } SV;
typedef struct { s16 x, y, z; } V3;
typedef struct { s16 x, y, z, pad; } SVec;
typedef struct { u16 x, p0, y, p1, z, p2; } LVec;
typedef struct { u16 a, b; } Range;
/* Walks one sentinel-terminated A0E placement table, allocates its actors, and copies position, mode, and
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
extern ClutCycle D_801181EC[];
extern s8 D_80125B48[];
typedef struct { s16 x, y, z, pad; } RingVec;
typedef struct { s16 pos; s16 vel; } RiseMotion;
/* Resets or advances the A0E frame streams and uploads the selected texture strips to VRAM for the Water
 * battle scene. */
void f_UpdateEvilPigBattleTextureAnimation(s32 arg0) {
    ClutRect r;
    s32 i;
    ClutCycle *e;
    u8 *data;

    if (arg0 == 0) {
        for (i = 0; i < 1; i++) {
            D_80125B48[i] = 0;
        }
        return;
    }
    e = D_801181EC;
    for (i = 0; i < 1; i++, e++) {
        if (--D_80125B48[i] <= 0) {
            if (e->ptr[0] == 0xFF) {
                e->ptr -= e->ptr[1];
            }
            data = e->clut + e->ptr[0] * 32;
            D_80125B48[i] = e->ptr[1];
            r.x = e->x;
            r.y = e->y;
            r.w = 16;
            r.h = 1;
            LoadImage(&r, data);
            e->ptr += 2;
        }
    }
}

/* Initializes the A0E battle scene and audio, spawns the resident script actor, handles scene handoff, prunes
 * retired children, and retires during teardown. */
void f_UpdateEvilPigBattleSceneController(void *arg0) {
    u8 temp_v1;

    temp_v1 = M2C_FIELD(arg0, u8 *, 4);
    switch (temp_v1) {                              /* irregular */
    case 0:
        M2C_FIELD(arg0, u8 *, 4) = 1U;
        f_SpawnEvilPigBattleSceneActorsFromPlacementTable(arg0, 0U);
        f_UpdateEvilPigBattleTextureAnimation(0);
        func_8011382C();
        f_SpawnTransientEffectAtShortPosition(0xF03, 0, 0);
        f_ConfigureSoundEffectVoicePartitions(0);
        f_SetCommonAudioMixTarget(0x1FFF);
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

void func_8010C0B8(u8 *a, u8 *b, s32 ang)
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
extern SelPt g_WaterEvilPigArenaTargets[];
extern u8 g_Tomba_zone;
extern u8 D_1F80025C[];
extern u16 g_TombaX_u16_2;
extern u16 g_TombaY_u16;
extern u16 g_TombaZ_u16_2;
/* Scans 47 A0E arena target records, applies area-specific planar or 3D filtering, retains four nearby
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
        for (i = 0; i < 0x2F; i++) {
            if (fl) {
                if (g_Tomba_zone == 1) {
                    if (g_WaterEvilPigArenaTargets[i].f != 1) {
                        continue;
                    }
                } else if (g_WaterEvilPigArenaTargets[i].f == 1) {
                    continue;
                }
            }
            dx = g_TombaX_u16_2 - g_WaterEvilPigArenaTargets[i].x;
            dz = g_TombaZ_u16_2 - g_WaterEvilPigArenaTargets[i].z;
            d = SquareRoot0(dx * dx + dz * dz);
            dy = g_TombaY_u16 - 0x190;
            if (d < 0x640 && dy < g_WaterEvilPigArenaTargets[i].y) {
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
        for (i = 0; i < 0x2F; i++) {
            if (fl) {
                if (g_Tomba_zone == 1) {
                    if (g_WaterEvilPigArenaTargets[i].f != 1) {
                        continue;
                    }
                } else if (g_WaterEvilPigArenaTargets[i].f == 1) {
                    continue;
                }
            }
            dx = g_TombaX_u16_2 - g_WaterEvilPigArenaTargets[i].x;
            dy = g_TombaY_u16 - g_WaterEvilPigArenaTargets[i].y;
            dz = g_TombaZ_u16_2 - g_WaterEvilPigArenaTargets[i].z;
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
extern ArenaPt g_WaterEvilPigArenaTargets_ArenaPtArray[];
extern s16 g_TombaX;
extern s16 g_TombaZ;
extern s16 g_TombaY;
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
            t = g_WaterEvilPigArenaTargets_ArenaPtArray; e = &t[k];
            H(a, 0x2E) = e->x;
            H(a, 0x32) = e->y;
            H(a, 0x36) = e->z;
            a[0x2A] = e->k;
            if (D_800E7FC5 == 0 && H(a, 0x32) > g_TombaY) {
                U(a, 0x32) = *(u16 *)&g_TombaY;
            }
            func_80048894(a);
            if (H(a, 0x32) > g_GroundHeight_s16) {
                U(a, 0x32) = *(u16 *)&g_GroundHeight_s16;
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
            t2 = g_WaterEvilPigArenaTargets_ArenaPtArray; e2 = &t2[k];
            H(a, 0x2E) = e2->x;
            H(a, 0x32) = e2->y;
            H(a, 0x36) = e2->z;
            a[0x2A] = e2->k;
            func_80048894(a);
            if (H(a, 0x32) > g_GroundHeight_s16) {
                U(a, 0x32) = *(u16 *)&g_GroundHeight_s16;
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
            t3 = g_WaterEvilPigArenaTargets_ArenaPtArray; e3 = &t3[k];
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
extern s32 D_8011ADC0[];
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
            f_SpawnTransientEffect(D_8011ADC0[g_GameState.area - 10], 0);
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

extern s16 D_1F800240;
extern s16 D_1F800244;
extern u16 g_CameraYaw;
extern u8 g_CameraState_u8Array[];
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
                func_8010C0B8(g_CameraState_u8Array, a, H(a, 0x6A));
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
            func_8010C0B8(g_CameraState_u8Array, a, H(a, 0x6A));
            break;
        }
        case 3:
            a[1] = 2;
            H(a, 0xB8) = 0x1000;
            H(a, 0xBA) = 0x1000;
            H(a, 0xBC) = 0x1000;
            func_8010C0B8(g_CameraState_u8Array, a, H(a, 0x6A));
            break;
        case 4:
        case 6:
            if (a[6] == 6) {
                func_8010C0B8(g_CameraState_u8Array, a, H(a, 0x6A));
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
        if (r == 1 && H(a, 0x32) <= g_GroundHeight_s16) {
            s16 y = g_GroundHeight_s16;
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
extern u8 D_801181F8[];
extern s16 D_80119D70[];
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
            f_SetCameraTransform(g_CameraState_u8Array, D_801181F8);
            t = &D_80119D70[H(a, 0x6A) * 3];
            U(a, 0x2E) = t[0];
            U(a, 0x32) = t[1];
            U(a, 0x36) = t[2];
            H(a, 0x6A)++;
            f_SetCameraMode(7);
        }
        break;
    }
}

extern u8 D_1F80025A;
/* Runs A0E attack state 5: faces the selected side, plays animation 0x0C, creates one terrain-following Water
 * projectile at animation marker 0x12, waits for it to retire, and returns to attack selection. */
void f_UpdateWaterEvilPigProjectileAttack(u8 *a)
{
    s16 t;
    s16 k;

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
        if (D_1F80025A != 0) {
            a[6] = 3;
            H(a, 0x40) = 1;
            break;
        }
        a[6]++;
    case 1:
        if (f_TestTombaOverlapsEvilPig(a) != 0) {
            goto hit;
        }
        if (a[0xBE] == 0) {
            k = U(a, 0x60);
        } else {
            k = U(a, 0x60) + 0x800;
        }
        k &= 0xFFF;
        t = f_StepWrappedAngleToward(k, H(a, 0x56), 0x100);
        H(a, 0x56) = t;
        if (t == k) {
            f_SetActorAnimationIfChanged(a, 0xC, 5);
            a[6]++;
        }
        break;
    case 2:
        if (U(*(u8 **)(a + 0x38), 2) == 0x12) {
            a[6]++;
            f_PlaySoundEffect(0x86, 0, 0);
            f_SpawnWaterEvilPigProjectileActor(a, 0, a[0xBE]);
            H(a, 0x40) = 0x28;
        }
        break;
    case 3:
        if (--H(a, 0x40) == 0) {
            a[6]++;
            f_SetActorAnimationIfChanged(a, 0, 6);
            H(a, 0x40) = 0x3C;
        }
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
            a[5] = 0;
            a[6] = 0;
            H(a, 0x64) = 0;
        }
        break;
    }
}

typedef struct {
    u16 lo;
    s16 hi;
} SpinHalf;
static inline void spin_launch(u8 *p)
{
    H(p, 0x4A) = -0x4000;
    p[6]++;
    func_80041AC0(p);
}
/* Runs A0E attack state 6: accelerates a spin, emits paired spray actors, launches with terrain collision,
 * repeats up to six contact cycles, emits F04 on impact, then decelerates into recovery. */
void f_UpdateWaterEvilPigSpinningLeapAttack(u8 *a)
{
    SpinHalf v[3];
    s32 g;
    s32 k1;
    s32 res;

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
        a[7] = 0;
        a[0xBF] = 0;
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
            f_SetActorAnimationIfChanged(a, 0xD, 5);
            H(a, 0x50) = 0;
            a[6]++;
        }
        break;
    case 2:
        H(a, 0x50) += 0x10;
        if (H(a, 0x50) > 0x300) {
            H(a, 0x50) = 0x300;
            a[0xBF] = 1;
            a[6]++;
        }
        H(a, 0x40) = 0x1E;
        H(a, 0x42) = 0x20;
        U(a, 0x56) += U(a, 0x50);
        break;
    case 3:
        if (--H(a, 0x40) == 0) {
            f_SpawnWaterEvilPigSprayActor(a, 0);
            H(a, 0x40) = 0x1E;
        }
        if (--H(a, 0x42) == 0) {
            f_SpawnWaterEvilPigSprayActor(a, 1);
            H(a, 0x42) = 0x20;
        }
        MEMBER_AT(u16, a, 0x56) += U(a, 0x50);
        if (f_TestWrappedAngleSide((s16)f_CalculateYawFromPositionToPoint(a + 0x2C, g_TombaX, g_TombaZ), H(a, 0x60), 0) != 0) {
            a[0xBE] = 1;
            H(a, 0x44) = -0x1400;
        } else {
            a[0xBE] = 0;
            H(a, 0x44) = 0x1400;
        }
        spin_launch(a);
        f_PlaySoundEffect(0xF, 0xC, -0x14);
        break;
    case 4:
        if (--H(a, 0x40) == 0) {
            f_SpawnWaterEvilPigSprayActor(a, 0);
            H(a, 0x40) = 0x1E;
        }
        if (--H(a, 0x42) == 0) {
            f_SpawnWaterEvilPigSprayActor(a, 1);
            H(a, 0x42) = 0x20;
        }
        U(a, 0x56) += U(a, 0x50);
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
        H(a, 0x4A) += 0x360;
        if (H(a, 0x4A) > 0) {
            a[6]++;
            f_PlaySoundEffect(9, 5, -0xF);
        }
        W(a, 0x30) += H(a, 0x4A) << 8;
        break;
    case 5:
        if (--H(a, 0x40) == 0) {
            f_SpawnWaterEvilPigSprayActor(a, 0);
            H(a, 0x40) = 0x1E;
        }
        if (--H(a, 0x42) == 0) {
            f_SpawnWaterEvilPigSprayActor(a, 1);
            H(a, 0x42) = 0x20;
        }
        U(a, 0x56) += U(a, 0x50);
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
        H(a, 0x4A) += 0x360;
        if (H(a, 0x4A) > 0x4000) {
            H(a, 0x4A) = 0x4000;
        }
        W(a, 0x30) += H(a, 0x4A) << 8;
        if (a[0x29] == 0) {
            s16 ang;
            s32 hh;
            u8 r;
            if (a[0xBE] == 0) {
                ang = U(a, 0x60);
            } else {
                ang = U(a, 0x60) + 0x800;
            }
            hh = U(a, 0x86) - U(a, 0x84) + 0x50;
            a[0x29] = f_ProbeActorTerrainAtOffset(a, 0, (s16)hh, ang);
            r = a[0x29];
            if (r == 0) {
                res = a[0x29];
                goto test;
            }
            {
                if (r == 2) {
                    v[0].hi = U(a, 0x2E);
                    v[1].hi = U(a, 0x32) + hh;
                    v[2].hi = U(a, 0x36);
                    f_PlaySoundEffect(7, -3, 0);
                    f_SpawnTransientEffectAtFixedPosition(0xF04, v, -0x1E);
                }
                a[0x29] |= 0x80;
            }
        }
        res = a[0x29];
    test:
        if (res != 0) {
            a[6]++;
        }
        break;
    case 6:
        if (--H(a, 0x40) == 0) {
            f_SpawnWaterEvilPigSprayActor(a, 0);
            H(a, 0x40) = 0x1E;
        }
        if (--H(a, 0x42) == 0) {
            f_SpawnWaterEvilPigSprayActor(a, 1);
            H(a, 0x42) = 0x20;
        }
        U(a, 0x56) += U(a, 0x50);
        if (++a[7] < 6) {
            a[6] = 3;
        } else {
            a[7] = 0;
            a[0xBF] = 0;
            a[6]++;
        }
        break;
    case 7:
        U(a, 0x56) += U(a, 0x50);
        H(a, 0x50) -= 0x20;
        if (H(a, 0x50) < 0) {
            H(a, 0x50) = 0;
            a[6]++;
            f_SetActorAnimationIfChanged(a, 0xA, 6);
            H(a, 0x40) = 0x3C;
        }
        break;
    case 8:
        if (--H(a, 0x40) == 0) {
            if (H(a, 0x64) != 2) {
                a[5] = 0;
                a[6] = 0;
            } else {
                a[6] = 0;
            }
            H(a, 0x64) = 0;
        }
        break;
    }
}

extern u8 g_FileTable_u8Array[];
extern u8 D_8011AEB8[];
extern u8 D_8011ADD8[];
extern u8 D_8012708C[];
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
/* Main A0E Water Evil Pig lifecycle. Initializes the Pig and shadow, runs first-entry presentation,
 * dispatches shared and Water-specific attacks, and routes collision into capture logic. */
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
            if (f_InitializeMultiPartActorModel(a, 0x13, *(void **)(t + 0x48), D_8011AEB8) != 0) {
                break;
            }
            H(a, 0x80) = 0x5F;
            H(a, 0x82) = 0xBE;
            H(a, 0x84) = 0xBE;
            H(a, 0x86) = 0x154;
            a[0x1B] = 0;
            H(a, 0x58) = 0;
            H(a, 0x56) = 0;
            H(a, 0x54) = 0;
            H(a, 0x40) = 0;
            a[0x29] = 0;
            a[0x5E] = 0;
            a[0xBF] = 0;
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
            if (D_800BFA1A & 0x10) {
                *(void **)(a + 0x7C) = D_8012708C;
                a[5]++;
                break;
            }
            a[0] = 8;
            a[0xBE] = 0;
            f_InitializeActorScript(a, D_8012708C, D_8011ADD8);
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
        H(a, 0x80) = 0x5F;
        H(a, 0x82) = 0xBE;
        H(a, 0x84) = 0xBE;
        H(a, 0x86) = 0x154;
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
                f_UpdateWaterEvilPigProjectileAttack(a);
                break;
            case 6:
                f_UpdateWaterEvilPigSpinningLeapAttack(a);
                break;
            case 7:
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
/* Runs the first-entry camera path and Pig Bag offering, restores the combat callback, and records Water
 * battle-started bit 0x10. */
void f_UpdateEvilPigBattleIntroduction(u8 *a)
{
    s16 *t;
    s32 pad[4];

    switch (a[5]) {
    case 0:
        f_UpdateEvilPigBagOfferingSequence(a);
        break;
    case 1:
        if (H(a, 0x6A) != -1) {
            f_SetCameraTransform(g_CameraState_u8Array, D_801181F8 + H(a, 0x6A) * 12);
            t = &D_80119D70[H(a, 0x6A) * 3];
            U(a, 0x2E) = t[0];
            U(a, 0x32) = t[1];
            U(a, 0x36) = t[2];
            H(a, 0x6A)++;
            if (*(s16 *)(D_801181F8 + H(a, 0x6A) * 12) == 0) {
                H(a, 0x6A) = -1;
            }
        }
        switch (a[6]) {
        case 0:
            a[6]++;
            break;
        case 1:
            H(a, 0x56) = f_CalculateYawFromPositionToPoint(a + 0x2C, g_TombaX, g_TombaZ);
            if (H(a, 0x6A) >= 0x1D7) {
                a[6]++;
            }
            break;
        case 2:
            H(a, 0x56) = f_CalculateYawFromPositionToPoint(a + 0x2C, g_TombaX, g_TombaZ);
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
            a[0] = 1;
            *(void **)(a + 0x1C) = f_UpdateEvilPigBattleActor;
            a[5] = 1;
            a[6] = 0;
            f_RestorePreviousCameraMode();
            f_EndScriptedInteractionAudio();
            g = (u8 *)&g_GameState;
            H(a, 0x58) = 0;
            g[0x1AA] |= 0x10;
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

void func_801100B0(u8 *a)
{
    if (--*(s16 *)(a + 0x40) == 0) {
        f_SpawnWaterEvilPigSprayActor(a, 0);
        *(s16 *)(a + 0x40) = 0x1E;
    }
    if (--*(s16 *)(a + 0x42) == 0) {
        f_SpawnWaterEvilPigSprayActor(a, 1);
        *(s16 *)(a + 0x42) = 0x20;
    }
}

void func_80110128(void) {
}

typedef struct { u8 b[4]; } B4;
#define gte_ldfcdir(r0, r1, r2) __asm__ volatile("ctc2	%0, $21;" "ctc2	%1, $22;" "ctc2	%2, $23" : : "r"(r0), "r"(r1), "r"(r2))
extern B4 D_801091F4;
extern B4 D_801091F8;
extern B4 D_801091FC;
extern s32 D_1F800090;
void func_80110130(u8 *a)
{
    B4 s0 = D_801091F4;
    B4 s1 = D_801091F8;
    B4 s2 = D_801091FC;
    s32 *g = &D_1F800090;
    B4 *q = &s2;
    u8 *p;
    u32 k;
    u8 *m;
    s32 i;

    p = *(u8 **)(a + 0x3C);
    if (p == 0) {
        return;
    }
    k = p[0];
    if (k & 0x80) {
        *(s32 *)(a + 0x40) = 0;
        k &= 0x7F;
    } else {
        *(u8 **)(a + 0x40) = p + 1;
    }
    m = (*(u8 ***)(a + 0x50))[k];
    gte_ldfcdir(0, 0, 0);
    *g = 0;
    for (i = 0; i < 4; i++) {
        func_80031AC4(a + 0x2C, q, a + 0x48);
        f_DrawPackedGouraudQuadStream(m, 0, *(s16 *)(a + 0x32), 0);
        *(s16 *)(a + 0x4E) += 0x400;
    }
}

extern s32 D_8012686C[];
extern s8 g_SceneState_s8Array[];
void func_80110268(u8 *a)
{
    s32 i;
    u8 *g;
    Fix v[3];

    switch (a[4]) {
    case 0:
        for (i = 199; i >= 0; i--) {
            D_8012686C[i] = 0;
        }
        H(a, 0x4A) = 0x400;
        H(a, 0x2C) = 0x8F2;
        H(a, 0x2E) = -0xAC9;
        H(a, 0x30) = 0x2400;
        D_1F800260 = a;
        H(a, 0x48) = 0;
        H(a, 0x4C) = 0;
        a[4] = 1;
    case 1:
        switch (a[5]) {
        case 0:
            if (D_800BFA1A & 0x10) {
                a[5]++;
            }
            break;
        case 1:
            H(a, 0x2C) += 10;
            if (g_Area0SpawnedIndexedPickupMask == 1) {
                H(a, 0x2C) = 0x193C;
                a[5] = 3;
            } else if (H(a, 0x2C) >= 0x193C) {
                H(a, 0x2C) = 0x193C;
                a[5]++;
            }
            break;
        case 2:
            if (g_Area0SpawnedIndexedPickupMask == 1) {
                a[5]++;
            }
            break;
        case 3:
            if (g_FrameCounter % 20 == 0) {
                f_PlaySoundEffect(0x8B, 0, 0);
            }
            H(a, 0x2C) += 8;
            g = (u8 *)g_SceneState_s8Array;
            if (W(g, 0x48) == 2) {
                H(a, 0x2C) = 0x2382;
                a[5]++;
            } else if (H(a, 0x2C) >= 0x2382) {
                H(a, 0x2C) = 0x2382;
                a[5]++;
                W(g, 0x48) = 2;
            }
            v[0].hi = U(a, 0x2C);
            v[1].hi = U(a, 0x2E) - 0x1F4;
            v[2].hi = U(a, 0x30);
            f_SetCameraFocusPosition(v);
            break;
        case 4:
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

typedef struct {
    s16 x, y, z, w;
} E4Vec;
extern s32 D_1F800084_s32;
extern s32 D_1F800088;
extern E4Vec D_80125BEC[];
extern E4Vec D_8012622C[];
extern u8 D_8011B228[];
extern s32 D_8011B224;
extern u32 D_8011CE58;
extern u32 D_8011CE5C;
extern s32 rand();
extern s32 rsin(s32);
extern s32 rcos(s32);
void func_801104D0(u8 *a) {
    s32 *op = &D_1F800084_s32;
    s32 *op2 = &D_1F800088;
    s32 *z90 = &D_1F800090;
    s16 i;
    s32 n;
    s32 *slot;
    E4Vec *pos;
    E4Vec *vel;
    u32 k;
    u8 *mark;
    f_SetEffectProjectionTransform(6);
    n = 4;
    {
        s32 cnd = (*(s16 *)((u8 *)(a) + (0x2C))) < 0x234F;
        D_1F800090 = 0;
        if (cnd) {
            n = 8;
        }
    }
    i = 0;
    mark = D_8011B228;
    for (; i < 0xC8; i++) {
        u8 *prim;
        slot = &D_8012686C[i];
        pos = &D_80125BEC[i];
        vel = &D_8012622C[i];
        prim = (u8 *)*slot;
        if (prim != 0) {
            pos->x += vel->x;
            pos->y += vel->y;
            pos->z += vel->z;
            vel->y += 0x19;
            gte_ldv0(pos);
            if (f_ProjectEffectPointToScreenAndDepth(-0x32) == 0) {
                *z90 = 0;
                *op2 = *op;
                *slot = (s32)f_DrawProjectedSpriteDefinitionStream(prim, D_8011B224);
            } else {
                *slot = 0;
            }
        } else if ((*(s16 *)((u8 *)(a) + (0x2C))) < 0x234F) {
            if (n > 0) {
                if (++D_8011CE58 >= 10) {
                    D_8011CE58 = 0;
                }
                n--;
                k = D_8011CE58;
                if (k == 0) {
                    s32 spd;
                    s32 ang;
                    s32 sp2;
                    spd = 0x64;
                    ang = (rand() & 0x7FF) - 0x400;
                    sp2 = (rand() & 0x1F) + 9;
                    do {
                    } while (0);
                    if (((u16)((*(u16 *)((u8 *)(a) + (0x2C))) - (0x1E79)) >= (0x1F3))) {
                        continue;
                    }
                    pos->y = -0xD76;
                    pos->x = (*(s16 *)((u8 *)(a) + (0x2C)));
                    pos->z = 0x26A3;
                    vel->y = -(rand() & 0x1F);
                    {
                        s32 c = rcos(ang);
                        s32 s = rsin(ang);
                        pos->x += (c * spd) >> 12;
                        pos->z += (s * spd) >> 12;
                        vel->x = (c * sp2) >> 12;
                        vel->z = (s * sp2) >> 12;
                    };
                    *slot = (s32)mark;
                } else if (k == 1) {
                    s32 spd;
                    s32 ang;
                    s32 sp2;
                    spd = 0x64;
                    ang = (rand() & 0x7FF) - 0x400;
                    sp2 = (rand() & 0x1F) + 9;
                    do {
                    } while (0);
                    if (((u16)((*(u16 *)((u8 *)(a) + (0x2C))) - (0x1E79)) >= (0x1F3))) {
                        continue;
                    }
                    pos->y = -0xCF6;
                    pos->x = (*(s16 *)((u8 *)(a) + (0x2C)));
                    pos->z = 0x23BA;
                    vel->y = -(rand() & 0x1F);
                    {
                        s32 c = rcos(ang);
                        s32 s = rsin(ang);
                        pos->x += (c * spd) >> 12;
                        pos->z += (s * spd) >> 12;
                        vel->x = (c * sp2) >> 12;
                        vel->z = (s * sp2) >> 12;
                    };
                    *slot = (s32)mark;
                } else if (k == 2) {
                    s32 spd;
                    s32 ang;
                    s32 sp2;
                    spd = 0x64;
                    ang = (rand() & 0x7FF) + 0x800;
                    sp2 = (rand() & 0x3F) + 0xF;
                    do {
                    } while (0);
                    if (((u16)((*(u16 *)((u8 *)(a) + (0x2C))) - (0x1D4D)) >= (0x6A3))) {
                        continue;
                    }
                    pos->y = -0xB76;
                    pos->x = (*(s16 *)((u8 *)(a) + (0x2C)));
                    pos->z = 0x29F0;
                    vel->y = -(rand() & 0x1F);
                    {
                        s32 c = rcos(ang);
                        s32 s = rsin(ang);
                        pos->x += (c * spd) >> 12;
                        pos->z += (s * spd) >> 12;
                        vel->x = (c * sp2) >> 12;
                        vel->z = (s * sp2) >> 12;
                    };
                    *slot = (s32)mark;
                } else if (k == 3) {
                    s32 spd;
                    s32 ang;
                    s32 sp2;
                    spd = 0x64;
                    ang = (rand() & 0x7FF) + 0x800;
                    sp2 = (rand() & 0x3F) + 0xF;
                    do {
                    } while (0);
                    if (((u16)((*(u16 *)((u8 *)(a) + (0x2C))) - (0x1D4D)) >= (0x6A3))) {
                        continue;
                    }
                    pos->y = -0xD36;
                    pos->x = (*(s16 *)((u8 *)(a) + (0x2C)));
                    pos->z = 0x2AE9;
                    vel->y = -(rand() & 0x1F);
                    {
                        s32 c = rcos(ang);
                        s32 s = rsin(ang);
                        pos->x += (c * spd) >> 12;
                        pos->z += (s * spd) >> 12;
                        vel->x = (c * sp2) >> 12;
                        vel->z = (s * sp2) >> 12;
                    };
                    *slot = (s32)mark;
                } else if (k == 4) {
                    s32 spd;
                    s32 ang;
                    s32 sp2;
                    spd = 0x64;
                    ang = rand() & 0x7FF;
                    sp2 = (rand() & 0x1F) + 9;
                    do {
                    } while (0);
                    if (((u16)((*(u16 *)((u8 *)(a) + (0x2C))) - (0x1D4D)) >= (0x6A3))) {
                        continue;
                    }
                    pos->y = -0xBF6;
                    pos->x = (*(s16 *)((u8 *)(a) + (0x2C)));
                    pos->z = 0x2190;
                    vel->y = -(rand() & 0x1F);
                    {
                        s32 c = rcos(ang);
                        s32 s = rsin(ang);
                        pos->x += (c * spd) >> 12;
                        pos->z += (s * spd) >> 12;
                        vel->x = (c * sp2) >> 12;
                        vel->z = (s * sp2) >> 12;
                    };
                    *slot = (s32)mark;
                } else if (k == 5) {
                    s32 spd;
                    s32 ang;
                    s32 sp2;
                    spd = 0x64;
                    ang = rand() & 0x7FF;
                    sp2 = (rand() & 0x1F) + 9;
                    do {
                    } while (0);
                    if (((u16)((*(u16 *)((u8 *)(a) + (0x2C))) - (0x1D4D)) >= (0x6A3))) {
                        continue;
                    }
                    pos->y = -0xD36;
                    pos->x = (*(s16 *)((u8 *)(a) + (0x2C)));
                    pos->z = 0x203F;
                    vel->y = -(rand() & 0x1F);
                    {
                        s32 c = rcos(ang);
                        s32 s = rsin(ang);
                        pos->x += (c * spd) >> 12;
                        pos->z += (s * spd) >> 12;
                        vel->x = (c * sp2) >> 12;
                        vel->z = (s * sp2) >> 12;
                    };
                    *slot = (s32)mark;
                } else if (k >= 7) {
                    s32 spd;
                    s32 ang;
                    s32 sp2;
                    do {
                        spd = 0x64;
                        ang = (rand() & 0x7FF) + 0x800;
                        sp2 = (rand() & 0x1F) + 9;
                    } while (0);
                    if ((*(s16 *)((u8 *)(a) + (0x2C))) < 0x1D4D) {
                        continue;
                    }
                    pos->y = -0xD36;
                    pos->x = (*(s16 *)((u8 *)(a) + (0x2C)));
                    pos->z = (rand() & 0x3FF) + 0x2B03;
                    vel->y = -(rand() & 0x3F) - 0x30;
                    pos->y -= vel->y;
                    {
                        s32 c = rcos(ang);
                        s32 s = rsin(ang);
                        pos->x += (c * spd) >> 12;
                        pos->z += (s * spd) >> 12;
                        vel->x = (c * sp2) >> 12;
                        vel->z = (s * sp2) >> 12;
                    };
                    *slot = (s32)mark;
                } else if (k == 6) {
                    s32 spd;
                    s32 ang;
                    s32 sp2;
                    do {
                        spd = 0x64;
                        ang = (rand() & 0x7FF) - 0x400;
                        sp2 = (rand() & 0x1F) + 9;
                    } while (0);
                    if (((u16)((*(u16 *)((u8 *)(a) + (0x2C))) - (0x1D4D)) >= (0x6A3))) {
                        continue;
                    }
                    pos->y = -0xD36;
                    pos->x = (*(s16 *)((u8 *)(a) + (0x2C)));
                    pos->z = (rand() & 0x3FF) + 0x1B23;
                    vel->y = -(rand() & 0x1F) - 0x20;
                    {
                        s32 c = rcos(ang);
                        s32 s = rsin(ang);
                        pos->x += (c * spd) >> 12;
                        pos->z += (s * spd) >> 12;
                        vel->x = (c * sp2) >> 12;
                        vel->z = (s * sp2) >> 12;
                    };
                    D_8012686C[i] = (s32)mark;
                }
            }
        } else {
            if (n > 0) {
                s32 y, z, c, s, m, ang;
                if (++D_8011CE5C >= 4) {
                    D_8011CE5C = 0;
                }
                n--;
                k = D_8011CE5C;
                if (k == 0) {
                    ang = rand() & 0x7FF;
                    z = 0x1B28;
                } else if (k == 1) {
                    ang = (rand() & 0x7FF) + 0x800;
                    z = 0x1DA8;
                } else if (k == 2) {
                    ang = (rand() & 0x7FF) - 0x400;
                    z = (rand() & 0x1FF) + 0x1B28;
                } else {
                    if (((u16)((*(u16 *)((u8 *)(a) + (0x2C))) - (0x2613)) >= (0xFE))) {
                        continue;
                    }
                    ang = (rand() & 0x7FF) - 0x400;
                    z = (rand() & 0xFF) + 0x2DD6;
                }
                y = -0xBAE;
                if (D_8011CE5C < 3) {
                    s32 x = (*(s16 *)((u8 *)(a) + (0x2C)));
                    y = -0xBF6;
                    if (x >= 0x24DD) {
                        y = -0xD36;
                        if (x >= 0x25F8) {
                            y = -0xFB6;
                            if (x < 0x27FD) {
                                y = -0xE76;
                            }
                        }
                    }
                }
                pos->y = y;
                pos->x = (*(s16 *)((u8 *)(a) + (0x2C)));
                pos->z = z;
                vel->y = -(rand() & 0x1F);
                c = rcos(ang);
                s = rsin(ang);
                m = (rand() & 0x1F) + 9;
                vel->x = (c * m) >> 12;
                vel->z = (s * m) >> 12;
                D_8012686C[i] = (s32)mark;
            }
        }
    }
}

typedef struct {
    s16 vx, vy, vz, pad;
} SV_ca4;
typedef struct {
    s32 m[5];
    s32 t[3];
} MX_ca4;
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
} GT4_ca4;
#define gte_rtps_nb() __asm__ volatile(".word 0x4A180001")
#define gte_avsz4_nb() __asm__ volatile(".word 0x4B68002E")
extern MX_ca4 g_ScratchMatrix0;
extern u8 g_ViewMatrix[];
extern void *g_UiPrimitiveCursor;
extern u32 *g_RenderOrderingTables;
void func_80110CA4(u8 *a) {
    SV_ca4 v0;
    SV_ca4 v1;
    SV_ca4 v2;
    SV_ca4 v3;
    s32 flag;
    s32 otz;
    MX_ca4 *m = &g_ScratchMatrix0;
    GT4_ca4 *p;
    s32 t;
    s32 fr;
    s32 *z90;
    s32 uo, vo;
    s32 x, z;
    s32 cnt;
    u8 *g;
    u8 *gs;
    u8 *gs2;
    s32 cnt2;
    u8 *w;

    fr = g_FrameCounter >> 1;
    p = (GT4_ca4 *)g_UiPrimitiveCursor;
    uo = (fr & 3) << 6;
    vo = ((fr >> 2) & 3) << 6;
    RotMatrix_gte(a + 0x48, m);
    w = g_ViewMatrix;
    MulMatrix0(w, m, m);
    ApplyRotMatrix(a + 0x2C, m->t);
    g = w - 0x28;
    m->t[0] += *(s32 *)(g + 0x3C);
    m->t[1] += *(s32 *)(g + 0x40);
    m->t[2] += *(s32 *)(g + 0x44);
    z90 = &D_1F800090;
    gte_SetRotMatrix(m);
    gte_SetTransMatrix(m);
    gte_ldfcdir(0, 0, 0);
    *z90 = 0;
    for (z = -0x1C20; z < 0x1C21; z += 0x960) {
        cnt = 0;
        for (x = -0x1770; x < 0x1770; x += 0x4B0, cnt++) {
            v1.vx = v3.vx = x + 0x4B0;
            v0.vy = v1.vy = z - 0x960;
            v0.vx = v2.vx = x;
            v2.vy = v3.vy = z;
            v0.vz = v1.vz = v2.vz = v3.vz = 0;
            gte_ldv3(&v0, &v1, &v2);
            gte_rtpt();
            gte_stflg(&flag);
            gs = (u8 *)&g_SceneState;
            if (flag < 0) {
                continue;
            }
            gte_stsxy3_gt4(p);
            gte_ldv0(&v3);
            p->tpage = 0x2D;
            gte_rtps_nb();
            gte_stflg(&flag);
            if (flag < 0) {
                continue;
            }
            gte_stsxy(&p->x3);
            if (p->x0 > 0x140 && p->x1 > 0x140 && p->x2 > 0x140 && p->x3 > 0x140) {
                continue;
            }
            if (p->y0 > 0xF0 && p->y1 > 0xF0 && p->y2 > 0xF0 && p->y3 > 0xF0) {
                continue;
            }
            p->clut = 0x3F3E;
            gte_avsz4_nb();
            gte_stotz(&otz);
            if (*(u32 *)(gs + 0x48) >= 2) {
                otz += 0x78;
            } else {
                otz -= 0x50;
            }
            if ((u32)(otz + 0x27) < 0x2B) {
                otz = 5;
            }
            t = otz >> 10;
            otz = (otz >> t) + (t << 9);
            if (otz < 4) {
                otz = -1;
            }
            if (otz >= 0x800) {
                otz = 0x7FF;
            }
            if (otz < 0) {
                continue;
            }
            if (z > 0) {
                otz += 0x28;
            } else {
                otz += 0x1E;
            }
            if (otz >= 0x7FD) {
                otz = 0x7FD;
            }
            if (cnt & 1) {
                p->u2 = uo;
                p->u0 = uo;
                p->u3 = uo + 0x20;
                p->u1 = uo + 0x20;
            } else {
                p->u2 = uo + 0x20;
                p->u0 = uo + 0x20;
                p->u3 = uo + 0x3F;
                p->u1 = uo + 0x3F;
            }
            if (z <= 0) {
                p->v1 = vo;
                p->v0 = vo;
                p->v3 = vo + 0x3E;
                p->v2 = vo + 0x3E;
                p->rgb0 = 0x808080;
                p->rgb1 = 0x808080;
                if (z == 0) {
                    p->rgb2 = 0xDFDFDF;
                    p->rgb3 = 0xDFDFDF;
                } else {
                    p->rgb2 = 0x808080;
                    p->rgb3 = 0x808080;
                }
            } else {
                p->v3 = vo;
                p->v2 = vo;
                p->v1 = vo + 0x3E;
                p->v0 = vo + 0x3E;
                if (z == 0x960) {
                    p->rgb0 = 0x808080;
                    p->rgb1 = 0x808080;
                } else {
                    p->rgb0 = 0x201000;
                    p->rgb1 = 0x201000;
                }
                p->rgb2 = 0x201000;
                p->rgb3 = 0x201000;
            }
            ((u8 *)p)[7] = 0x3C;
            do { u32 *o2 = g_RenderOrderingTables + otz; p->tag = *o2 | 0x0C000000; *o2 = (u32)p; } while (0); p++;
        }
    }
    cnt2 = 0;
    z = 0;
    for (x = -0x1770; x < 0x1770; x += 0x4B0, cnt2++) {
        v1.vx = v3.vx = x + 0x4B0;
        v2.vz = v3.vz = 0x4B0;
        v0.vx = v2.vx = x;
        v0.vy = v1.vy = z;
        v2.vy = v3.vy = z;
        v0.vz = v1.vz = 0;
        gte_ldv3(&v0, &v1, &v2);
        gte_rtpt();
        gte_stflg(&flag);
        gs2 = (u8 *)&g_SceneState;
        if (flag < 0) {
            continue;
        }
        gte_stsxy3_gt4(p);
        gte_ldv0(&v3);
        p->tpage = 0x2D;
        gte_rtps_nb();
        gte_stflg(&flag);
        if (flag < 0) {
            continue;
        }
        gte_stsxy(&p->x3);
        if (p->x0 > 0x140 && p->x1 > 0x140 && p->x2 > 0x140 && p->x3 > 0x140) {
            continue;
        }
        if (p->y0 > 0xF0 && p->y1 > 0xF0 && p->y2 > 0xF0 && p->y3 > 0xF0) {
            continue;
        }
        p->clut = 0x3F3E;
        gte_avsz4_nb();
        gte_stotz(&otz);
        if (*(u32 *)(gs2 + 0x48) >= 2) {
            otz += 0x78;
        } else {
            otz -= 0x50;
        }
        t = otz >> 10;
        otz = (otz >> t) + (t << 9);
        if ((u32)(otz - 4) >= 0x7FC) {
            otz = -1;
        }
        if (otz < 0) {
            continue;
        }
        if (cnt2 & 1) {
            p->u2 = uo;
            p->u0 = uo;
            p->u3 = uo + 0x20;
            p->u1 = uo + 0x20;
        } else {
            p->u2 = uo + 0x20;
            p->u0 = uo + 0x20;
            p->u3 = uo + 0x3F;
            p->u1 = uo + 0x3F;
        }
        p->v3 = vo + 0x3E;
        p->v2 = vo + 0x3E;
        p->v1 = vo;
        p->v0 = vo;
        p->rgb0 = 0x808080;
        p->rgb1 = 0x808080;
        p->rgb2 = 0;
        p->rgb3 = 0;
        ((u8 *)p)[7] = 0x3E;
        do { u32 *o2 = g_RenderOrderingTables + otz; p->tag = *o2 | 0x0C000000; *o2 = (u32)p; } while (0); p++;
    }
    g_UiPrimitiveCursor = p;
    func_801104D0(a);
}

extern B4 D_80109218;
extern s16 g_Camera_s16Array_5[];
extern u8 D_8011B894[];
void func_8011141C(u8 *a)
{
    B4 s = D_80109218;
    s32 *g = &D_1F800090;
    s32 t;
    s32 v;

    t = a[7];
    t -= 15;
    t = t * t;
    t = 225 - t;
    t = (t * 3) >> 5;
    s.b[1] = t;
    s.b[0] = (a[7] >> 2) + 6;
    s.b[1] = s.b[1] * 2; s.b[0] = s.b[0] * 2;
    gte_ldfcdir(0, 0, 0);
    if (a[7] >= 16) {
        *g = (a[7] - 16) << 8;
    } else {
        *g = 0;
    }
    *(s16 *)(a + 0x4A) = ratan2(*(s16 *)(a + 0x2C) - g_Camera_s16Array_5[1], *(s16 *)(a + 0x30) - g_Camera_s16Array_5[5]);
    f_SetEffectRenderTransform(a + 0x2C, &s, a + 0x48);
    f_DrawPackedGouraudQuadStream(D_8011B894, 0, *(s16 *)(a + 0x32), 0);
}

typedef struct { s16 x, y, z, w; } Drop8;
void func_80111548(u8 *a)
{
    Drop8 *p = (Drop8 *)(a + 0x50);
    s16 i;
    u16 x0, y0, z0;
    s16 dx, dy, dz;
    s16 r;

    switch (a[4]) {
    case 0:
        x0 = U(a, 0x2C);
        y0 = U(a, 0x2E);
        z0 = U(a, 0x30);
        H(a, 0x4E) = 3;
        i = 0;
        do {
            dx = (rand() & 0x3F) - 0x20;
            dy = (rand() & 0x3F) - 0x20;
            dz = (rand() & 0x3F) - 0x20;
            p->x = x0 + dx;
            p->y = y0 + dy;
            p->z = z0 + dz;
            if (a[3] == 0x2C) {
                p->w = (rand() & 0x3F) + 0x20;
            } else {
                p->w = (rand() & 0xFF) + 0x80;
            }
            i++;
            p[3].x = dx >> 2;
            p[3].y = dy >> 2;
            p[3].z = dz >> 2;
            p++;
        } while (i < 3);
        p = (Drop8 *)(a + 0x50);
        a[4] = 1;
        a[6] = 0;
        a[7] = 0;
        W(a, 0x34) = W(a, 0x38);
    case 1:
        r = f_TestEffectVisibility(a);
        a[7] += (rand() >> 11) + 0x20;
        if ((s8)a[7] < 0) {
            if ((W(a, 0x34) = W(a, 0x38)) == 0) {
                a[4] = 2;
                break;
            }
            if (r == 0) {
                f_ResolveEffectEightByteStreamPayload(a);
            } else {
                a[7] += 0x80;
            }
        }
        i = 0;
        do {
            i++;
            p->x += p[3].x;
            p->y += p[3].y;
            p->z += p[3].z;
            p[3].y++;
            p++;
        } while (i < 3);
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

typedef struct { s16 m[3][3]; s32 t[3]; } Mat;
typedef struct { u8 pad[0x3C]; s32 x, y, z; } CamT;
extern Mat g_ScratchMatrix0_Mat;
extern Mat g_ViewMatrix_Mat;
extern s32 D_1F800014_s32Array[];
extern CamT g_Camera_CamT_2;
extern RingVec D_80126B8C[];
#define T2_avsz3() __asm__ volatile(".word 0x4B58002D")
#define T2_rtpt4() __asm__ volatile("nop;nop;nop;nop;.word 0x4A280030;nop;nop;nop;nop")
#define T2_stotz(r0) __asm__ volatile("swc2 $7, 0( %0 )" : : "r"(r0) : "memory")
#define T2_stsxy3_f3(r0) __asm__ volatile("addu $12,%0,$0;" "swc2 $12,8($12);" "swc2 $13,12($12);" "swc2 $14,16($12)" : : "r"(r0) : "$12", "$13", "$14", "$15", "memory")
#define T2_avsz3() __asm__ volatile(".word 0x4B58002D")
#define T2_stotz(r0) __asm__ volatile("swc2 $7, 0( %0 )" : : "r"(r0) : "memory")
void func_801117CC(u8 *a)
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
    c = 0x80 - ((s - 0x14) << 7) / 500;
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
    v = D_80126B8C;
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

extern s16 D_80126C0C_s16Array[];
extern s32 D_80126E04[];
extern s32 D_80126E0C_s32Array[];
extern u8 D_80126F0C_u8Array[];
void func_80111CA8(u8 *a) {
    u8 *o = D_1F80024C_u8Ptr;
    s32 i;
    s32 r, g, b;
    s32 n;
    s32 *p;
    s16 *q;
    switch (a[4]) {
    case 0:
        for (i = 0; i < 0x40; i++) {
            r = (u8)(i * 5);
            b = (u8)(0x7D - i * 2);
            g = b;
            n = ((0x40 - i) >> 3) + 2;
            if ((u32)(i - 2) >= 0x3C) {
                r = g = b = 0;
            }
            D_80126E0C_s32Array[i] = r | (g << 8) | (b << 16);
            D_80126F0C_u8Array[i] = n;
        }
        a[4] = 1;
    case 1:
        p = D_80126E04;
        for (i = 0x3F; i > 0; i--) {
            p[0] = p[-2];
            p[1] = p[-1];
            p -= 2;
        }
        D_80126C0C_s16Array[0] = UH(o, 0x2E);
        p = D_80126E04 - 0x7E;
        ((s16 *)p)[1] = UH(o, 0x32);
        ((s16 *)p)[2] = UH(o, 0x36);
        a[1] = o[1];
        if (UH(o, 4) != 0x601) {
            a[4] = 2;
        }
        break;
    case 2:
    case 3:
        f_DestroyActor();
        break;
    }
}

typedef struct { s16 x, y, z, w; } E5Vec;
extern E5Vec D_80126F4C[];
extern s32 D_8011CE60;
extern u8 D_8011B8EC[];
extern s32 D_1F800080;
extern s32 D_1F80008C;
void *f_DrawProjectedSpriteDefinitionStream();
void func_80111E14(void)
{
    s32 seed = 0xFEDCB7;
    s32 *sz = &D_1F800080;
    s32 *fl = &D_1F800080;
    s32 *op = &D_1F800084_s32;
    s32 *op2 = &D_1F800088;
    s32 *xy = &D_1F80008C;
    s32 *z90 = &D_1F800090;
    u32 i;
    E5Vec *v;
    u8 *t;

    if (D_8011CE60 != 0) {
        for (i = 0; (s32)i < 8; i++) {
            s32 x, y, z, w;
            x = seed >> 15;
            seed = seed * 5 + 1;
            z = seed >> 15;
            seed = seed * 5 + 1;
            y = (seed >> 15) & 0x7FF;
            seed = seed * 5 + 1;
            y += 0x7D0;
            w = seed >> 14;
            seed = seed * 5 + 1;
            D_80126F4C[i].x = x & 0x7FFF;
            D_80126F4C[i].y = y;
            D_80126F4C[i].z = z & 0x7FFF;
            D_80126F4C[i].w = w;
        }
        D_8011CE60 = 0;
    }
    f_SetEffectProjectionTransform(6);
    for (i = 0; i < 8; i++) {
        do {
            gte_ldv0(&D_80126F4C[i]);
        } while (0);
        gte_rtps();
        gte_stflg(fl);
        if (*fl >= 0) {
            gte_stsz(sz);
            if (*sz > 0) {
                do { gte_stsxy(xy); } while (0);
                gte_stopz(op);
                do {
                    *sz = 0x7FE;
                    *z90 = 0;
                } while (0);
                *op <<= 4;
                do {
                    *op2 = *op;
                } while (0);
                f_DrawProjectedSpriteDefinitionStream(D_8011B8EC, ((s32 *)D_8011B8EC)[-1]);
            }
        }
    }
}

typedef struct {
    s16 vx, vy, vz, pad;
} SV_fd8;
extern s32 D_1F800084[];
void func_80111FD8(u8 *a) {
    u8 *b = a;
    SV_fd8 pad[4];
    SV_fd8 v;
    u8 *p;
    s32 uo;
    s32 sn, cs;
    s32 i;
    u16 *sxy;
    s32 *z90;
    s32 *q84;
    s32 *q88;
    s32 *q80;

    uo = (*(s16 *)(b + 0x5A) * 9) >> 12;
    p = (u8 *)g_UiPrimitiveCursor;
    uo <<= 4;
    q84 = D_1F800084;
    q88 = &D_1F800088;
    q80 = &D_1F800080;
    sxy = (u16 *)&D_1F80008C;
    z90 = &D_1F800090;
    gte_ldfcdir(0, 0, 0);
    *z90 = 0;
    f_SetEffectProjectionTransform(1);
    cs = rcos(*(s16 *)(b + 0x56));
    sn = rsin(*(s16 *)(b + 0x56));
    for (i = -0xC0; i < 0xC0; i += 0x80) {
        v.vy = *(u16 *)(b + 0x32);
        v.vx = *(u16 *)(b + 0x2E) + ((sn * i) >> 12);
        v.vz = *(u16 *)(b + 0x36) + ((cs * i) >> 12);
        gte_ldv0(&v);
        if (f_ProjectEffectPointToScreenAndDepth(-0x1E) == 0) {
            s32 h;
            s32 w;
            s32 t84;
            s32 m;
            h = *(s16 *)(b + 0x84);
            *(u16 *)(p + 0x1A) = 0x2A;
            w = (*q84 * 80) >> 16;
            *(u16 *)(p + 0xE) = 0x34F3;
            t84 = *q84;
            m = h * t84;
            *(u16 *)(p + 0x8) = *(u16 *)(p + 0x20) = sxy[0] + w + 1;
            *q88 = t84;
            *(u16 *)(p + 0x14) = *(u16 *)(p + 0x2C) = sxy[0] - w - 1;
            h = m >> 16;
            h = (h * 5) >> 2;
            *(u16 *)(p + 0xA) = *(u16 *)(p + 0x16) = sxy[1] - h;
            *(u16 *)(p + 0x22) = *(u16 *)(p + 0x2E) = sxy[1];
            *(u8 *)(p + 0xC) = *(u8 *)(p + 0x24) = uo + 1;
            *(u8 *)(p + 0x18) = *(u8 *)(p + 0x30) = uo + 0xE;
            *(u8 *)(p + 0xD) = *(u8 *)(p + 0x19) = 0xD0;
            *(u8 *)(p + 0x25) = *(u8 *)(p + 0x31) = 0xFE;
            *(u32 *)(p + 0x28) = 0xA0A0A0;
            *(u32 *)(p + 0x1C) = 0xA0A0A0;
            *(u32 *)(p + 0x10) = 0xA0A0A0;
            *(u32 *)(p + 0x4) = 0xA0A0A0;
            p[7] = 0x3E;
            do {
                u32 *o2 = g_RenderOrderingTables + *q80;
                *(u32 *)(p + 0x0) = *o2 | 0x0C000000;
                *o2 = (u32)p;
            } while (0);
            p += 0x34;
        }
    }
    g_UiPrimitiveCursor = p;
}

extern u8 D_800A0B38[];
extern u8 D_8011CE64[];
extern u8 D_8011CE98[];
void func_80112260(u8 *a)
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
        *(u8 **)(a + 0x3C) = D_8011CE64 + s[4] * 4;
        a[0x29] = D_8011CE98[s[4]];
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

extern u8 D_8011B870[];
#define P(p, o) (*(u8 **)((u8 *)(p) + (o)))
void func_80112400(u8 *a)
{
    u8 *t = g_Tomba;
    s32 v;

    switch (a[4]) {
    case 0:
        a[4] = 1;
        a[5] = 0;
        a[0x29] = 0;
        {
            s32 n = t[0x147];
            H(a, 0x4E) = 0;
            P(a, 0x3C) = D_8011B870;
            H(a, 0x32) = -0x14;
            W(a, 0x58) = n;
        }
    case 1:
        if (t[0x181] == 0) {
            a[4] = 2;
        }
        a[5]++;
        if (a[5] == 3) {
            a[5] = 0;
            a[0x29] += 0x20;
        }
        {
            u16 x = g_TombaX_u16_2;
            u16 z = g_TombaZ_u16_2;
            u16 y;
            H(a, 0x2C) = x;
            y = g_TombaY_u16;
            H(a, 0x30) = z;
            H(a, 0x2E) = y + 0x14;
        }
        H(a, 0x2C) += (H(t, 0x98) * 15) >> 11;
        H(a, 0x2E) += (H(t, 0x9E) * 15) >> 11;
        H(a, 0x30) += (H(t, 0xA4) * 15) >> 11;
        H(a, 0x48) = 0;
        H(a, 0x4A) = U(t, 0x56);
        H(a, 0x4C) = 0;
        if (W(a, 0x58) != t[0x147]) {
            W(a, 0x58) = t[0x147];
            H(a, 0x4E) = 0;
        }
        {
            s32 k;
            s32 n = U(a, 0x4E) + ((__builtin_abs(H(t, 0x44)) - H(a, 0x4E)) >> 3);
            k = (s16)n >> 9;
            k += 5;
            H(a, 0x4E) = n;
            n = k + 0x10;
            n <<= 16;
            k |= 0x1000;
            n |= k;
            W(a, 0x50) = n;
        }
        v = __builtin_abs(H(t, 0x44));
        if (v > 0x1000) {
            v = 0;
        } else {
            v = 0x1000 - v;
        }
        W(a, 0x54) = v;
        a[1] = t[1];
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void func_80112600(u8 *a)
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
extern s32 D_1F800090_s32Array[];
extern u8 D_8011CDA0[];
extern u8 D_8011CD58[];
extern u8 D_8011CEA4[];
void func_8011282C(u8 *a)
{
    s32 s;
    u8 *b = a;
    s32 *p = D_1F800084;
    s32 *d = D_1F800090_s32Array;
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
        func_8002847C(D_8011CDA0, D_8011CEA4[b[5] >> 1], 0);
        func_8002847C(D_8011CD58, D_8011CEA4[b[6] >> 1], 0);
    }
}

typedef struct { u8 *v[6]; } PtrTab6;
typedef struct { u8 b[8][4]; } ByteTab8;
extern PtrTab6 D_8010921C;
extern ByteTab8 D_80109234;
extern u8 D_8011CD34[];
void func_80112940(u8 *a)
{
    PtrTab6 p;
    ByteTab8 t;
    u8 *q;
    s32 *d;
    u8 **pp;
    u8 (*tt)[4];
    u8 *e;
    q = a;
    d = D_1F800090_s32Array;
    p = D_8010921C;
    t = D_80109234;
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
        f_DrawPackedGouraudQuadStream(D_8011CD34, e[3], 0, 0);
    }
}

extern S8 D_80126F8C[];
void func_80112AEC(u8 *a)
{
    u8 *t = D_1F80024C_u8Ptr;
    s32 i;
    H(a, 0x2C) = H(t, 0x2E);
    H(a, 0x2E) = H(t, 0x32);
    H(a, 0x30) = H(t, 0x36);
    switch (a[4]) {
    case 0:
        for (i = 0; i < 0x20; i++) {
            D_80126F8C[i].a = H(a, 0x2C);
            D_80126F8C[i].b = H(a, 0x2E);
            D_80126F8C[i].c = H(a, 0x30);
            D_80126F8C[i].d = 0;
        }
        a[4] = 1;
        a[5] = 0;
    case 1:
        if (D_1F800250 == 0) {
            a[4] = 2;
        }
        for (i = 0x1F; i > 0; i--) {
            D_80126F8C[i].a = D_80126F8C[i - 1].a;
            D_80126F8C[i].b = D_80126F8C[i - 1].b;
            D_80126F8C[i].c = D_80126F8C[i - 1].c;
            D_80126F8C[i].d = D_80126F8C[i - 1].d;
        }
        D_80126F8C[0].a = H(a, 0x2C);
        D_80126F8C[0].b = H(a, 0x2E);
        D_80126F8C[0].c = H(a, 0x30);
        D_80126F8C[0].d = 1;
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

extern s32 D_80125B4C[];
extern u8 D_80125BCC[];
void func_80112C90(u8 *a)
{
    s32 i;
    s32 c, g, b;
    for (i = 0; i < 0x20; i++) {
        c = ((0x20 - i) * a[5]) / 32 + 1;
        g = c - (c >> 4);
        b = c - (c >> 3);
        if (D_80126F8C[i].d == 0) {
            D_80125B4C[i] = 0;
            if (i != 0) {
                D_80125B4C[i - 1] = 0;
            }
            if (i != 0x1F) {
                D_80125B4C[i + 1] = 0;
            }
            break;
        }
        if (i < 2) {
            D_80125B4C[i] = 0;
            D_80125BCC[i] = 0x10;
        } else {
            D_80125B4C[i] = (b << 16) | (g << 8) | c;
            D_80125BCC[i] = 0x21 - i;
        }
    }
    func_80029664(D_80126F8C, i, D_80125B4C, D_80125BCC);
}

extern u8 D_8011CEB8[];
typedef struct { u8 pad[0x48]; s16 r[3]; } RotAct;
void func_80112DA8(u8 *a)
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
            *(u8 **)(a + 0x34) = D_8011CEB8;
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
AreaPolyFT4 *func_80112F3C(AreaPolyFT4 *p, s32 x, s32 y, s32 w, s32 h, s16 c, s16 cy) {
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

extern u8 *D_8011CEEC[];
#define gte_ldv0(r0) __asm__ volatile("lwc2	$0, 0( %0 );" "lwc2	$1, 4( %0 )" : : "r"(r0))
void func_80113078(u8 *a)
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
    d = D_1F800090_s32Array;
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
        pp = func_80112F3C(pp, (s16)ax, (s16)ay, 12, 12, (s16)(acc + 0x30), 6);
        ax = ((dx * 3) >> 3) + sxy.x;
        ay = ((dy * 3) >> 3) + sxy.y;
        pp = func_80112F3C(pp, (s16)ax, (s16)ay, 0x20, 0x20, (s16)(acc + 0x30), 6);
        ax = ((dx * 3) >> 1) + sxy.x;
        ay = ((dy * 3) >> 1) + sxy.y;
        pp = func_80112F3C(pp, (s16)ax, (s16)ay, 0x30, 0x30, (s16)(acc + 0x28), 7);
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
                f_DrawProjectedSpriteDefinitionStream(D_8011CEEC, D_8011CEEC[-1]);
            }
        }
    }
}

extern u8 D_8011B030[];
void func_80113594(u8 *a)
{
    u8 *o = *(u8 **)(a + 0x10);
    void *p;

    switch (a[4]) {
    case 0:
        *(s16 *)(a + 0x48) = 0xB0;
        *(s16 *)(a + 0x4A) = 0xB0;
        a[4] = 1;
        a[5] = 10;
    case 1:
        p = *(void **)(a + 0x38);
        *(void **)(a + 0x34) = p;
        if (p == NULL) {
            *(void **)(a + 0x38) = D_8011B030;
            *(void **)(a + 0x34) = D_8011B030;
        }
        if (o != NULL) {
            if (o[4] >= 2) {
                a[4] = 2;
                break;
            }
            *(s16 *)(a + 0x2C) = *(s16 *)(o + 0x2E);
            *(s16 *)(a + 0x2E) = *(s16 *)(o + 0x32);
            *(s16 *)(a + 0x30) = *(s16 *)(o + 0x36);
        } else {
            u8 c = a[5]--;
            if (c == 0) {
                a[4] = 2;
                break;
            }
        }
        f_TestEffectVisibility(a);
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

extern u8 D_8011CE48[];
extern u8 D_8011CE30[];
#define P(p, o) (*(void **)((u8 *)(p) + (o)))
void func_8011369C(u8 *a)
{
    switch (a[4]) {
    case 0:
        P(a, 0x40) = D_8011CE48;
        P(a, 0x50) = D_8011CE30;
        a[4] = 1;
    case 1:
        if ((P(a, 0x3C) = P(a, 0x40)) == 0) {
            a[4] = 2;
        } else if (f_TestEffectVisibility(a) == 0) {
            f_ResolveEffectByteStreamPayload(a);
        }
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void func_80113754(u8 *a)
{
    switch (a[4]) {
    case 0:
        *(s32 *)(a + 0x48) = 0;
        *(s32 *)(a + 0x4C) = 0;
        f_SpawnTransientEffectAtShortPosition(0xF05, a + 0x2C, 0);
        f_SpawnTransientEffectAtShortPosition(0xF06, a + 0x2C, 0);
        a[4] = 1;
        a[7] = 0;
    case 1:
        if (++a[7] >= 30) {
            a[4] = 2;
        }
        a[1] = 1;
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void func_8011382C(void) {
    s32 i;
    s32 ang;
    RingVec *p;

    p = D_80126B8C;
    for (i = 0; i < 15; i++, p++) {
        ang = (i << 12) / 15;
        p->x = rcos(ang) >> 4;
        p->y = 0;
        p->z = rsin(ang) >> 4;
    }
    p->x = D_80126B8C[0].x;
    p->y = D_80126B8C[0].y;
    p->z = D_80126B8C[0].z;
}

void func_801138FC(u8 *a)
{
    s16 *v = (s16 *)(a + 0x50);
    switch (a[4]) {
    case 0:
        *(s16 *)(a + 0x50) = 0x32;
        a[4] = 1;
        v[1] = 0xA;
    case 1:
        f_TestEffectVisibility(a);
        v[0] += v[1];
        if (v[0] >= 0x1F5) {
            a[4] = 2;
        }
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

extern M2C_UNK D_80126C0C;
extern M2C_UNK D_80126E0C;
extern M2C_UNK D_80126F0C;
void func_801139B4(void) {
    func_80029664(&D_80126C0C, 0x3E, &D_80126E0C, &D_80126F0C);
}

void func_801139EC(u8 *a)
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

void func_80113A3C(u8 *a)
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
u32 *func_80113AEC(u32 *f, u32 *ot, s32 n)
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
        if (g_ContactAngle != 0 && ((s16 *)f)[0xE] < 9451) {
            goto next;
        }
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
#define T2_rtpt() __asm__ volatile(".word 0x4A280030")
#define T2_rtps() __asm__ volatile(".word 0x4A180001")
#define T2_nclip() __asm__ volatile(".word 0x4B400006")
#define T2_avsz4() __asm__ volatile(".word 0x4B68002E")
#define T2_stflg(r0) __asm__ volatile("cfc2 $12, $31;" "nop;" "sw $12, 0( %0 )" : : "r"(r0) : "$12", "memory")
#define T2_stopz(r0) __asm__ volatile("swc2 $24, 0( %0 )" : : "r"(r0) : "memory")
#define T2_stotz(r0) __asm__ volatile("swc2 $7, 0( %0 )" : : "r"(r0) : "memory")
#define T2_stsxy(r0) __asm__ volatile("swc2 $14, 0( %0 )" : : "r"(r0) : "memory")
#define T2_stsxy3_gt4(r0)                                                                                              \
    __asm__ volatile("swc2 $12, 8( %0 );" "swc2 $13, 20( %0 );" "swc2 $14, 32( %0 )" : : "r"(r0) : "memory")
#define T2_stsz0(r0) __asm__ volatile("swc2 $16, 0( %0 )" : : "r"(r0) : "memory")
#define T2_stsz1(r0) __asm__ volatile("swc2 $17, 0( %0 )" : : "r"(r0) : "memory")
#define T2_stsz2(r0) __asm__ volatile("swc2 $18, 0( %0 )" : : "r"(r0) : "memory")
#define T2_stsz3(r0) __asm__ volatile("swc2 $19, 0( %0 )" : : "r"(r0) : "memory")
extern void *g_UiPrimitiveCursor;
u32 *func_80113DE0(u32 *f, u32 *ot, s32 n)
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
        if (g_ContactAngle != 0 && ((s16 *)f)[0xA] < 9481 && ((s16 *)f)[0xE] < 9481) {
            goto next;
        }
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
                            do {
                                T2_stotz(otz);
                            } while (0);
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
    g_UiPrimitiveCursor = p;
    return f;
}

typedef struct { u32 tag; u32 c0; s16 x0, y0; u32 c1; s16 x1, y1; u32 c2; s16 x2, y2; u32 c3; s16 x3, y3; } E10G4;
extern u8 *g_UiPrimitiveCursor_u8Ptr;
extern s16 D_1F8000F0;
void func_80114178(void)
{
    E10G4 *p;
    E10G4 *q;
    u32 *m;
    s32 i;
    s32 y;

    p = (E10G4 *)g_UiPrimitiveCursor_u8Ptr;
    y = ((D_1F8000F0 * -2280) >> 12) + 0x78;
    __asm__("" : "+r"(y));
    p[0].y0 = y - 0xF0;
    p[0].y1 = y - 0xF0;
    p[0].y2 = y - 0x3C;
    p[0].y3 = y - 0x3C;
    p[1].y0 = y - 0x3C;
    p[1].y1 = y - 0x3C;
    p[1].y2 = y;
    p[1].y3 = y;
    p[2].y0 = y;
    p[2].y1 = y;
    p[0].c1 = 0xAC0606;
    p[0].c0 = 0xAC0606;
    p[0].c3 = 0xAC0606;
    p[0].c2 = 0xAC0606;
    p[1].c1 = 0xAC0606;
    p[1].c0 = 0xAC0606;
    p[1].c3 = 0xEA9898;
    p[1].c2 = 0xEA9898;
    p[2].y2 = y + 0x3C;
    p[2].y3 = y + 0x3C;
    p[2].c1 = 0xEA9898;
    p[2].c0 = 0xEA9898;
    p[2].c3 = 0x390000;
    p[2].c2 = 0x390000;
    p[3].y0 = y + 0x3C;
    p[3].y1 = y + 0x3C;
    p[3].y2 = y + 0x1E0;
    p[3].y3 = y + 0x1E0;
    p[3].c1 = 0x390000;
    p[3].c0 = 0x390000;
    p[3].c3 = 0x390000;
    p[3].c2 = 0x390000;
    for (i = 0; i < 4; i++) {
        q = &p[i];
        ((u8 *)q)[7] = 0x38;
        q->x0 = 0;
        q->x1 = 0x140;
        q->x2 = 0;
        q->x3 = 0x140;
        do {
            q->tag = g_RenderOrderingTables[0x7FF] | 0x08000000;
            g_RenderOrderingTables[0x7FF] = (u32)q;
        } while (0);
    }
    p += 4;
    g_UiPrimitiveCursor_u8Ptr = (u8 *)p;
    SetDrawMode(p, 0, 1, 0, 0);
    do {
        p->tag = g_RenderOrderingTables[0x7FF] | 0x02000000;
        g_RenderOrderingTables[0x7FF] = (u32)p;
    } while (0);
    g_UiPrimitiveCursor_u8Ptr = (u8 *)p + 0xC;
    func_80111E14();
}

#define gte_SetRotMatrix(r0) __asm__ volatile("lw	$12, 0( %0 );" "lw	$13, 4( %0 );" "ctc2	$12, $0;" "ctc2	$13, $1;" "lw	$12, 8( %0 );" "lw	$13, 12( %0 );" "lw	$14, 16( %0 );" "ctc2	$12, $2;" "ctc2	$13, $3;" "ctc2	$14, $4" : : "r"(r0) : "$12", "$13", "$14")
#define gte_SetTransMatrix(r0) __asm__ volatile("lw	$12, 20( %0 );" "lw	$13, 24( %0 );" "ctc2	$12, $5;" "lw	$14, 28( %0 );" "ctc2	$13, $6;" "ctc2	$14, $7" : : "r"(r0) : "$12", "$13", "$14")
extern void *g_RenderOrderingTables_voidPtr;
typedef struct {
    u8 pad0[6];
    u8 count;
    u8 pad7[5];
    u32 *tbl;
    u16 list[1];
} PartList;
void func_80114320(PartList *a)
{
    u16 *p;
    u16 *end;
    void *ot;
    u32 *tbl;
    u32 *e;
    u32 v;
    void *r;
    if (a->count == 0) {
        return;
    }
    if ((u32)g_Area0SpawnedIndexedPickupMask >= 2) {
        g_ContactAngle = 1;
    } else {
        g_ContactAngle = 0;
    }
    p = a->list;
    end = &a->list[a->count];
    ot = g_RenderOrderingTables_voidPtr;
    tbl = a->tbl;
    gte_SetRotMatrix(g_ViewMatrix);
    gte_SetTransMatrix(g_ViewMatrix);
    for (; p < end; p++) {
        e = &tbl[*p];
        v = *e;
        r = func_80113AEC(e + 1, ot, v & 0xFF);
        v >>= 16;
        func_80113DE0(r, ot, v & 0xFF);
    }
    func_80114178();
}

u32 *func_80114458(u32 *f, u32 *ot, s32 n)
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

u32 *func_801146FC(u32 *f, u32 *ot, s32 n)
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

void func_80114A30(u32 *p, void *b)
{
    u32 lo = *p;
    u32 packed;

    packed = lo;
    lo = packed & 0xFFFF;
    p += 4;
    func_801146FC(func_80114458(p, b, lo), b, packed >> 16);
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
void func_80114A78(u8 *a)
{
    T2Pt32 v0, v1, v2;
    T2CamD0 *c = &g_Camera_T2CamD0;
    s32 ang, r, dx, dz;
    u16 t;

    D_800A3F90 = 0x6400;
    t = c->ry;
    D_800A3F94 = 455;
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
    func_80114D30(a, &v0, &v1, &v2);
}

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
void func_80114D30(u8 *g, T2Pt32 *p0, T2Pt32 *p1, T2Pt32 *p2)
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
void func_80115270(u8 *a)
{
    u16 *p = g_FileTableEntry8;
    u16 t;

    *(u16 **)(a + 0xC) = p;
    *(u16 *)(a + 8) = p[0];
    t = p[1];
    a[7] = 0;
    *(u16 *)(a + 0xA) = t;
}

typedef struct { s16 f0, f1, f2, f3, f4; } Part529C;
extern Part529C D_8011CFB4[];
extern s16 g_FreeModelPartCount;
extern u32 g_Area0SpawnedIndexedPickupMask_u32;
void func_8011529C(u8 *a)
{
    s32 st;
    s32 i;
    u8 *q;
    u8 *p;
    s32 g;

    st = a[4];
    switch (st) {
    case 0:
        a[8] = 2;
        if (g_FreeModelPartCount < 2) {
            a[4] = 3;
            break;
        }
        a[0] = 1;
        a[9] = st + 2;
        H(a, 0x80) = 0x72;
        H(a, 0x82) = 0xE4;
        H(a, 0x84) = 0x100;
        H(a, 0x86) = 0x420;
        H(a, 0xB8) = 0x1000;
        H(a, 0xBA) = 0x1000;
        H(a, 0xBC) = 0x1000;
        a[0xD] = 0;
        a[0xB] = 0;
        a[0x29] = 0;
        a[4]++;
        U(a, 0x32) -= 0x100;
        for (i = st; i < a[8]; i++) {
            q = a + i * 4;
            P(q, 0xC0) = (u8 *)f_AllocateActorModelPart();
            H(P(q, 0xC0), 6) = D_8011CFB4[i].f0;
            H(P(q, 0xC0), 0) = D_8011CFB4[i].f1;
            H(P(q, 0xC0), 2) = D_8011CFB4[i].f2 + 0x100;
            H(P(q, 0xC0), 4) = D_8011CFB4[i].f3;
            H(P(q, 0xC0), 8) = 0;
            H(P(q, 0xC0), 0xA) = 0;
            H(P(q, 0xC0), 0xC) = 0;
            H(P(q, 0xC0), 0x38) = 0x1000;
            H(P(q, 0xC0), 0x3A) = 0x1000;
            H(P(q, 0xC0), 0x3C) = 0x1000;
            f_SetActorPartModel(P(q, 0xC0), 0xC, D_8011CFB4[i].f4);
        }
        f_ResolveActorAreaPlanePosition(a);
        f_ResolveActorTerrainSurfaceOrientation(a);
        H(a, 0x56) = g_GroundYaw + 0x800;
        break;
    case 1:
        switch (a[5]) {
        case 0:
            if (a[0x29] != 0) {
                a[5] = 1;
            }
            H(a, 0x84) = 0;
            break;
        case 1:
            U(P(a, 0xC0), 0x3A) -= 0x200;
            if (U(P(a, 0xC0), 0x3A) < 0x200) {
                a[5]++;
            }
            if (a[0x29] == 1) {
                g = U(P(a, 0xC0), 0x3A) >> 4;
                H(a, 0x84) = (0x100 - g) / 6;
            }
            break;
        case 2:
            U(P(a, 0xC0), 0x3A) += 0x200;
            p = P(a, 0xC0);
            if (U(p, 0x3A) >= 0x1000) {
                U(p, 0x3A) = 0x1000;
                a[5] = 0;
                a[0x29] = 0;
            }
            if (a[0x29] == 1) {
                g = U(P(a, 0xC0), 0x3A) >> 4;
                H(a, 0x84) = (0x100 - g) / 6;
            }
            break;
        }
        if (a[3] != 7 || g_Area0SpawnedIndexedPickupMask_u32 < 2) {
            f_MarkAndQueueActorForRenderByClass(a);
            if (a[1] != 0) {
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

extern s16 D_80124CF8[];
/* Copies indexed source vertices into the capture model's triangle-deformation buffer using the fixed A0E
 * vertex map. */
void f_CopyEvilPigCaptureDeformationVertices(u16 *a, s16 *v)
{
    s32 i;
    s32 n = a[0];
    s16 *t;
    s16 *s;
    s16 *d = (s16 *)a;
    if (n == 0) return;
    t = D_80124CF8;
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

extern u8 *D_8011DF28[];
extern u8 *D_8011ECBC[];
extern u8 *D_801207C0[];
extern u8 *D_80123804[];
extern u8 *D_80124BA0[];
extern u8 *D_80124CE0[];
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
        f_CopyEvilPigCaptureDeformationVertices(EP_MODEL(a), D_8011DF28[EP_FRAME(a)]);
        if (++EP_FRAME(a) >= 8) {
            EP_FRAME(a) = 7;
            return 1;
        }
        break;
    case 2:
        f_CopyEvilPigCaptureDeformationVertices(EP_MODEL(a), D_8011ECBC[EP_FRAME(a)]);
        if (++EP_FRAME(a) >= 7) {
            EP_FRAME(a) = 0;
            a[7] = 0;
            return 1;
        }
        break;
    case 3:
        f_CopyEvilPigCaptureDeformationVertices(EP_MODEL(a), D_801207C0[EP_FRAME(a)]);
        if (++EP_FRAME(a) >= 6) {
            EP_FRAME(a) = 5;
            return 1;
        }
        break;
    case 4:
        f_CopyEvilPigCaptureDeformationVertices(EP_MODEL(a), D_801207C0[EP_FRAME(a)]);
        if (++EP_FRAME(a) >= 14) {
            EP_FRAME(a) = 13;
            return 1;
        }
        break;
    case 5:
        f_CopyEvilPigCaptureDeformationVertices(EP_MODEL(a), D_80124CE0[EP_FRAME(a)]);
        if (++EP_FRAME(a) >= 6) {
            EP_FRAME(a) = 5;
            return 1;
        }
        break;
    case 6:
    case 7:
    case 8:
        f_CopyEvilPigCaptureDeformationVertices(EP_MODEL(a), D_80123804[EP_FRAME(a)]);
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
        f_CopyEvilPigCaptureDeformationVertices(EP_MODEL(a), D_80124BA0[EP_FRAME(a)]);
        if (++EP_FRAME(a) >= 10) {
            EP_FRAME(a) = 9;
            return 1;
        }
        break;
    }
    return 0;
}

extern SVec g_ScratchVectorA;
extern LVec g_ScratchVectorOut;
extern u16 g_Tomba_yaw;
extern u8 D_80125064[];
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
        f_InitializeActorScript(a, 0, D_80125064);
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
extern u8 D_80124CB8[];
extern u8 D_80017FC0[];
extern u8 g_GameplayPhase;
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
        if (f_InitializeMultiPartActorModel(a, 5, g_FileTable[g_EvilPigRobeModelResourcesByArea[g_GameState.area - 10]], D_80124CB8) == 0) {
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
extern s32 g_EvilPigDefeatEffectsAByArea[];
extern s32 g_EvilPigDefeatEffectsBByArea[];
extern s16 g_EvilPigDefeatEventSelectorsByArea[];
extern u8 D_801251F0[];
extern u8 D_80117FA4[];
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
                f_InitializeActorScript(a, 0, D_801251F0);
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

/* Tests the capture actor against battle-camera distance and forward-cone limits, queues it for rendering
 * when visible, and returns the result. */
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
    H(a, 0x2E) = ((rcos(H(a, 0x62)) * 600) >> 12) + 0x2880;
    H(a, 0x36) = 0x2600 - ((rsin(H(a, 0x62)) * 600) >> 12);
}
/* Main A0E capture-controller lifecycle. Initializes the model and camera focus, dispatches approach and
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
            H(a, 0x62) = 0x400;
            H(a, 0x7C) = -0xED8;
            H(a, 0x80) = 0x190;
            H(a, 0x82) = 0x320;
            H(a, 0x84) = 0x64;
            H(a, 0x86) = 0xC8;
            H(a, 0x78) = 0x258;
            H(a, 0x7A) = 0x2880;
            H(a, 0x7E) = 0x2600;
            H(a, 0x32) = -0xED8;
            a[0] = 1;
            a[0x29] = 0;
            H(a, 0x60) = 0;
            H(a, 0x64) = 0;
            H(a, 0x54) = 0;
            H(a, 0x58) = 0;
            H(a, 0x40) = 0;
            D_1F800248 = a;
            H(a, 0x56) = MEMBER_AT(s16, a, 0x62);
            H(a, 0x2E) = ((rcos(MEMBER_AT(s16, a, 0x62)) * 0x258) >> 12) + 0x2880;
            H(a, 0x36) = 0x2600 - ((rsin(H(a, 0x62)) * 0x258) >> 12);
            if (D_800BFA1A & 0x10) {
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
s32 func_80117254(u8 *p)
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

extern s16 D_80125248[];
extern s16 D_800E8046;
s32 func_801172E4(u8 *p)
{
    s16 y;

    switch (p[0x78]) {
    case 0:
        p[0x78]++;
        *(s32 *)(p + 0x38) = f_SpawnTransientEffectAtFixedPosition(D_80125248[g_GameState.area - 10], p + 0x2C, -0x32);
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

s32 func_80117390(void *arg0) {
    M2C_FIELD(M2C_FIELD(arg0, void **, 0x38), s8 *, 4) = 2;
    f_PlaySoundEffect(0x37, 0x16, 0);
    return 1;
}

extern Range D_80125A5C[];
extern Range D_80125A74[];
extern Range D_80125AAC[];
extern Range D_80125AD0[];
extern u8 *g_AreaVoiceDiscBaseSector;
void func_801173C4(s16 kind, s16 idx)
{
    Range *t;
    s32 n, base;
    u8 *p;
    switch (kind) {
    case 0:
        t = D_80125A5C;
        n = 3;
        base = 0;
        break;
    case 1:
        t = D_80125A74;
        n = 0x1F;
        base = 0x1C8;
        break;
    case 2:
        t = D_80125AAC;
        n = 0xB;
        base = 0x2EC;
        break;
    case 3:
        t = D_80125AD0;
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
extern M2C_UNK D_80125474;
void func_801174AC(void) {
    f_OpenSequencedMusicSlot(0xA, &D_80125474, 0x10, g_ResidentMusicVabId);
}

/* Probes terrain along the Water projectile, adopts the resolved surface orientation, adjusts horizontal and
 * vertical motion, and reports the resulting contact class. */
u8 f_UpdateWaterProjectileTerrainContact(u8 *a)
{
    s16 *p = (s16 *)(a + 0x60);
    s32 d;
    s32 v;

    if (a[0x29] == 0) {
        a[0x29] = f_ProbeActorTerrainAlongFacing(a, 0, (s16)(*(u16 *)(a + 0x86) - *(u16 *)(a + 0x84)));
        if (a[0x29] != 0) {
            u16 x, y;
            f_ApplyTerrainProfileOrientationToActor(a);
            x = g_GroundYaw;
            y = g_GroundPitch;
            *(s16 *)(a + 0x60) = x;
            p[1] = y;
        }
        if (a[0x29] == 2) {
            p[2] = 0;
            return 1;
        }
        if (a[0x29] == 0) {
            *(s16 *)(a + 0x4A) += 0x30;
            if (*(s16 *)(a + 0x4A) >= 0x301) {
                *(s16 *)(a + 0x4A) = 0x300;
            }
            goto end;
        }
    }
    d = (rsin(p[1]) * 4) >> 12;
    v = *(s16 *)(a + 0x44);
    if (v > 0) {
        d = -d;
    }
    v += d;
    if (abs(v) > 0x80 && abs(v) < 0x400) {
        *(s16 *)(a + 0x44) = v;
    }
    *(s16 *)(a + 0x4A) = 0x100;
end:
    return a[0x29];
}

void func_80111FD8();
/* Initializes and advances the A0E Water projectile or its renderable spray child. The primary actor follows
 * terrain, emits child actors and sound, and clears the attack-active latch when retired. */
void f_UpdateWaterEvilPigProjectileActor(u8 *a)
{
    u8 *b = a + 0x60;
    s32 d;

    switch (a[4]) {
    case 0:
        {
            u8 *m = b;
            if (a[3] == 0) {
                a[0] = 2;
                a[0xB] = 0xFF;
                a[0xD] = 1;
            } else {
                a[0xB] = 0x16;
                a[0] = 1;
                *(void **)(a + 0x7C) = func_80111FD8;
                a[0xD] = 1;
            }
            a[0x29] = 0;
            a[0x5F] = 0;
            a[0x2B] = 0;
            a[0x5E] = 0;
            a[0xBF] = 0;
            H(a, 0x54) = 0;
            H(a, 0x56) = 0;
            H(a, 0x58) = 0;
            H(a, 0x4A) = 0;
            if (f_ResolveActorAreaPlanePosition(a) == 0) {
                a[4] = 3;
                break;
            }
            a[4] = 1;
            f_ApplyAreaPlaneDirectionToActor(a);
            H(a, 0x56) = g_GroundYaw;
            H(m, 0) = H(a, 0x56);
            H(m, 2) = 0;
            H(m, 4) = 0x12C;
            H(m, 6) = 0;
            H(a, 0x80) = 0x46;
            H(a, 0x82) = 0x8C;
            H(a, 0x84) = 0x14;
            H(a, 0x86) = 0x28;
        }
        break;
    case 1:
        if (a[3] == 0) {
            if (a[0x5F] == 0) {
                s32 ang = H(a, 0x60);
                s32 dx = rcos(ang) * H(a, 0x44);
                s32 dz = -rsin(ang) * H(a, 0x44);
                W(a, 0x2C) += dx;
                W(a, 0x34) += dz;
            }
            W(a, 0x30) += H(a, 0x4A) << 12;
            {
                u8 *m = b;
                if (a[0x5F] == 0) {
                    if (H(a, 0x44) >= 0) {
                        d = U(a, 0x80);
                    } else {
                        d = -U(a, 0x80);
                    }
                    if (f_TestActorRadialTerrainContact(a, (s16)d, 0, H(m, 0)) != 0) {
                        a[0x5F] = a[0xBE] | 1;
                        H(m, 4) = 0;
                    }
                }
            }
            f_UpdateWaterProjectileTerrainContact(a);
            f_ResolveActorAreaPlanePosition(a);
            MEMBER_AT(s16, a, 0x56) = U(b, 0);
            if ((g_FrameCounter & 1) == 0) {
                f_SpawnWaterEvilPigProjectileActor(a, 1, 0);
            }
            if (H(b, 6)-- <= 0) {
                H(b, 6) = 0x14;
                f_PlaySoundEffect(0x8B, 0, 0);
            }
        } else {
            s32 t;
            H(a, 0x5A) += 0x88;
            t = H(a, 0x5A);
            if (t >= 0x1000) {
                a[0] = 2;
                a[4] = 2;
                break;
            }
            if (t >= 0x400) {
                t >>= 2;
                t += 0x400;
            }
            d = (rsin(t) * 800) >> 12;
            H(a, 0x86) = d;
            H(a, 0x84) = d + 0x14;
            f_TestAndQueueActorForRender(a);
        }
        if (--H(b, 4) <= 0) {
            a[0] = 2;
            a[4] = 2;
        }
        a[0x29] = 0;
        break;
    case 2:
    case 3:
        if (a[3] == 0) {
            D_1F80025A = 0;
        }
        f_DestroyActor(a);
        break;
    }
}

#define S(p, o) (*(s16 *)((u8 *)(p) + (o)))
extern s16 g_ScratchVectorA_s16Array[];
extern u16 g_ScratchVectorB_u16Array[];
void f_UpdateWaterEvilPigProjectileActor();
/* Allocates an A0E Water projectile actor. Mode 0 starts from the Pig model marker and owns the attack latch;
 * mode 1 starts from an existing projectile and acts as its spray child. */
u8 *f_SpawnWaterEvilPigProjectileActor(u8 *src, s32 kind, s32 dir) {
    u8 *b;
    b = (u8 *)f_AllocateActorRecordByType(1, 2, 0);
    if (b == 0) return 0;
    *(void **)(b + 0x1C) = f_UpdateWaterEvilPigProjectileActor;
    b[2] = 0xD0;
    b[3] = kind;
    U(b, 0x54) = U(src, 0x54);
    U(b, 0x56) = U(src, 0x56);
    U(b, 0x58) = U(src, 0x58);
    S(b, 0x5A) = 0;
    if (b[3] == 0) {
        g_ScratchVectorA_s16Array[0] = 0;
        g_ScratchVectorA_s16Array[1] = -0x70;
        g_ScratchVectorA_s16Array[2] = 0;
        ApplyMatrixSV(*(u8 **)(src + 0xE4) + 0x18, g_ScratchVectorA_s16Array, g_ScratchVectorB_u16Array);
        U(b, 0x2E) = U(*(u8 **)(src + 0xE4), 0x2C) + g_ScratchVectorB_u16Array[0];
        U(b, 0x32) = U(*(u8 **)(src + 0xE4), 0x30) + g_ScratchVectorB_u16Array[1];
        U(b, 0x36) = U(*(u8 **)(src + 0xE4), 0x34) + g_ScratchVectorB_u16Array[2];
        b[0x2A] = src[0x2A];
        D_1F80025A = 1;
    } else {
        U(b, 0x2E) = U(src, 0x2E);
        U(b, 0x32) = U(src, 0x32);
        U(b, 0x36) = U(src, 0x36);
        b[0x2A] = src[0x2A];
    }
    if (dir == 0) {
        S(b, 0x44) = 0x300;
    } else {
        S(b, 0x44) = -0x300;
    }
    return b;
}

void func_80111FD8();
void func_80117ADC(u8 *a)
{
    s16 *p = (s16 *)(a + 0x60);
    u16 t;

    if (a[3] == 0) {
        a[0] = 2;
        a[0xB] = 0xFF;
        a[0xD] = 1;
    } else {
        a[0] = 1;
        a[0xB] = 0x16;
        *(void **)(a + 0x7C) = func_80111FD8;
        a[0xD] = 1;
    }
    a[0x29] = 0;
    a[0x5F] = 0;
    a[0x2B] = 0;
    a[0x5E] = 0;
    a[0xBF] = 0;
    *(s16 *)(a + 0x54) = 0;
    *(u16 *)(a + 0x56) = 0;
    *(s16 *)(a + 0x58) = 0;
    *(s16 *)(a + 0x4A) = 0;
    if (f_ResolveActorAreaPlanePosition(a) == 0) {
        a[4] = 3;
        return;
    }
    a[4] = 1;
    f_ApplyAreaPlaneDirectionToActor(a);
    t = g_GroundYaw;
    *(u16 *)(a + 0x56) = t;
    p[0] = t;
    p[2] = 0x12C;
    p[1] = 0;
    p[3] = 0;
    *(s16 *)(a + 0x80) = 0x46;
    *(s16 *)(a + 0x82) = 0x8C;
    *(s16 *)(a + 0x84) = 0x14;
    *(s16 *)(a + 0x86) = 0x28;
}

u8 func_80117BE0(u8 *a)
{
    s16 *p = (s16 *)(a + 0x60);
    s16 v;
    if (a[0x5F] == 0) {
        if (*(s16 *)(a + 0x44) >= 0) {
            v = *(s16 *)(a + 0x80);
        } else {
            v = -*(s16 *)(a + 0x80);
        }
        if (f_TestActorRadialTerrainContact(a, v, 0, *p) != 0) {
            a[0x5F] = a[0xBE] | 1;
            p[2] = 0;
        }
    }
    return a[0x5F];
}

u8 func_80117C78(void *arg0) {
    s16 temp_s0;
    s32 temp_lo;
    s32 temp_s2;

    if (M2C_FIELD(arg0, u8 *, 0x5F) == 0) {
        temp_s0 = M2C_FIELD(arg0, s16 *, 0x60);
        temp_s2 = rcos(temp_s0) * M2C_FIELD(arg0, s16 *, 0x44);
        temp_lo = -rsin(temp_s0) * M2C_FIELD(arg0, s16 *, 0x44);
        M2C_FIELD(arg0, s32 *, 0x2C) = (s32) (M2C_FIELD(arg0, s32 *, 0x2C) + temp_s2);
        M2C_FIELD(arg0, s32 *, 0x34) = (s32) (M2C_FIELD(arg0, s32 *, 0x34) + temp_lo);
    }
    M2C_FIELD(arg0, s32 *, 0x30) = (s32) (M2C_FIELD(arg0, s32 *, 0x30) + (M2C_FIELD(arg0, s16 *, 0x4A) << 0xC));
    return M2C_FIELD(arg0, u8 *, 0x29);
}

u8 *f_SpawnTransientEffect();
/* Runs a short-lived Water spray actor with linked F00 and moving F01 effects, directional movement, terrain
 * classification, and an impact or timeout retirement state. */
void f_UpdateWaterEvilPigSprayActor(u8 *a)
{
    u8 *e;

    switch (a[4]) {
    case 0:
        a[0] = 1;
        H(a, 0x54) = 0;
        H(a, 0x58) = 0;
        H(a, 0x80) = 0x32;
        H(a, 0x82) = 0x64;
        H(a, 0x84) = 0x32;
        H(a, 0x86) = 0x64;
        a[0xB] = 0xFF;
        e = f_SpawnTransientEffect(0xF00, -0x14);
        if (e != NULL) {
            P(e, 0x10) = a;
        }
        P(a, 0x10) = e;
        H(a, 0x42) = 0x5A;
        func_80041AC0(a);
        if (a[0xBE] != 0) {
            H(a, 0x44) = -0x2800;
            H(a, 0x56) = U(a, 0x60) + 0x800;
        } else {
            H(a, 0x44) = 0x2800;
            H(a, 0x56) = U(a, 0x60);
        }
        a[0x5F] = 0;
        a[4] = 1;
    case 1:
        func_80041A1C(a, 1);
        func_80041AC0(a);
        if (f_TestAndQueueActorForRender(a) != 0 && !(g_FrameCounter & 3)) {
            f_SpawnMovingTransientEffectAtFixedPosition(0xF01, a + 0x2C, -0x1E, a + 0x54);
        }
        if (a[0x5F] != 0 || f_ClassifyActorDirectionalTerrainAlongFacing(a, 0, 0) != 0) {
            a[0] = 2;
            a[4] = 2;
            a[5] = 0;
        } else if (--H(a, 0x42) == 0) {
            a[0] = 2;
            a[4] = 2;
            a[5] = 1;
        }
        break;
    case 2:
        a[4] = 3;
        if (a[5] == 0) {
            if (a[0xBE] != 0) {
                H(a, 0x56) = U(a, 0x60) + 0x800;
            } else {
                H(a, 0x56) = U(a, 0x60);
            }
            f_SpawnMovingTransientEffectAtFixedPosition(0xF01, a + 0x2C, -0x1E, a + 0x54);
            f_PlaySoundEffect(2, 0xF, 0x1E);
        }
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

extern SVec g_ScratchVectorB;
void f_UpdateWaterEvilPigSprayActor(u8 *a);
/* Creates one Water spray actor from the Pig model marker, records its side selector, and starts sound 0x8C. */
u8 *f_SpawnWaterEvilPigSprayActor(u8 *a, s32 k)
{
    u8 *p = f_AllocateActorRecordByType(1, 2, 0);
    SVec *v;
    SVec *w;

    if (p == NULL) {
        return NULL;
    }
    v = &g_ScratchVectorA;
    *(void **)(p + 0x1C) = f_UpdateWaterEvilPigSprayActor;
    w = &g_ScratchVectorB;
    p[2] = 0xD2;
    p[3] = 0;
    g_ScratchVectorA.x = 0;
    v->y = 0;
    v->z = 0;
    ApplyMatrixSV(*(u8 **)(a + 0xC4) + 0x18, v, w);
    *(u16 *)(p + 0x2E) = *(u16 *)(*(u8 **)(a + 0xC4) + 0x2C) + g_ScratchVectorB.x;
    *(u16 *)(p + 0x32) = *(u16 *)(*(u8 **)(a + 0xC4) + 0x30) + w->y;
    *(u16 *)(p + 0x36) = *(u16 *)(*(u8 **)(a + 0xC4) + 0x34) + w->z;
    p[0x2A] = a[0x2A];
    p[0xBE] = k;
    f_PlaySoundEffect(0x8C, 0, 0);
    return p;
}
