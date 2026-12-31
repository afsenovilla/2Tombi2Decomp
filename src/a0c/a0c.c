#include "common.h"
#include "game.h"
#include "m2c.h"
#include "gte.h"
#include "psyq/gtemac.h"

extern u8 D_1F800246_u8;
#define H(p, o) (*(s16 *)((u8 *)(p) + (o)))

void func_801092D4(u8 *a, u8 *b)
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
void func_8010940C(u8 *a, u8 *b)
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
s32 func_80109648(u8 *a, u8 *b) {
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
s32 func_801097BC(u8 *a, u8 *b, u8 *c) {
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

#define H_f12c(p, o) (*(s16 *)((u8 *)(p) + (o)))
extern s32 rsin();
extern s32 rcos();
extern void f_ApplyTombaSupportedContactState();
extern s32 f_TestTombaSupportPointAgainstPartBounds();
extern s32 f_ClassifyTombaActorCylinderContact();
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
extern void SetDrawMode(void *, s32, s32, s32, s32);
extern s32 f_CalculateYawFromPositionToPoint();
extern s32 f_StepActorYawTowardAngle();
extern s32 func_8004B528();
extern u8 *f_AllocateActorModelPart();
extern u8 *f_AllocateActor();
extern void func_8011A564();
extern u8 *f_SpawnAreaIndexedPersistentPickupOnce();
extern void f_HandleLaunchedTownActorChild();
extern void f_SetEffectRenderTransform();
extern s32 f_InitializeSinglePartActorModel(u8 *, s32, s32);
extern s32 f_TestAndQueueActorForRender();
extern void func_8011D100();
extern s32 f_UpdateActorUnscaledModelTransforms();
extern s32 f_DestroyActor();
extern s32 rand();
extern void f_ProjectAndQueueFourVertexPrimitive();
extern void f_SetCameraFocusPosition();
extern void f_PlaySoundEffect();
extern s32 f_TestActorVisibilityWithXYZOffset();
extern s32 f_RunForestEntranceGhostGateCompletionScript();
extern s32 func_8013B738();
extern s32 f_SpawnTransientEffectAtFixedPosition();
extern s32 rcos(s32);
extern s32 rsin(s32);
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
s32 func_80109AA0(u8 *a, u8 *b, u8 *c)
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
    if (a[0x78] != 0 || H_f12c(a, 0x16E) == 0 || (s16)r > H_f12c(b, 0x80) + H_f12c(a, 0x80) - 0x14) {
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

#define UH(p, o) (*(u16 *)((u8 *)(p) + (o)))
void func_80109E04(u8 *a, u8 *b, u8 *c)
{
    volatile u16 off;
    s32 dz;
    s32 t, t2, r, lim;
    u32 s, cs;
    s16 as, ac;
    s16 v;

    if ((u16)(UH(a, 0x2E) - UH(c, 0x2C) + 0x258) > 0x258) {
        return;
    }
    t = UH(a, 0x36) - UH(c, 0x34);
    r = UH(b, 0x80);
    lim = H(b, 0x82);
    as = r + t;
    dz = t;
    if ((u16)as > lim) {
        return;
    }
    t2 = UH(a, 0x32) - UH(c, 0x30);
    ac = r + t2;
    if ((u16)ac > lim) {
        return;
    }
    s = (u32)(rcos(H(c, 0xC)) * H(b, 0x80)) >> 12;
    if (b[3] != 0) {
        cs = (u32)-(rsin(H(c, 0xC)) * H(b, 0x80)) >> 12;
    } else {
        cs = (u32)(rsin(H(c, 0xC)) * H(b, 0x80)) >> 12;
    }
    as = s;
    ac = cs;
    if ((s16)s < 0) {
        as = -s;
    }
    if ((s16)cs < 0) {
        ac = -cs;
    }
    if (ac == 0) {
        off = 0;
    } else {
        if ((s16)dz < 0) {
            v = -dz;
        } else {
            v = dz;
        }
        if (v > as) {
            return;
        }
        off = ((s16)dz * (s16)cs) / (s16)s;
    }
    {
        s32 ay = H(a, 0x32);
        s32 cy = H(c, 0x30);
        u16 ucy = UH(c, 0x30);
        if (ay - 0x20 < cy - (s16)off) {
            s32 k = (s16)off + 0x20;
            u16 uh = UH(a, 0x84);
            s32 k2;
            if (cy - k > ay + H(a, 0x84)) {
                return;
            }
            if (a[0x145] & 1) {
                return;
            }
            k2 = off + 0x20;
            H(a, 0x32) = ucy - k2 - uh;
            f_ApplyTombaSupportedContactState(a);
            H(a, 0x48) = 0;
            if (b[3] != 0) {
                H(b, 0x60) = dz;
                H(a, 0x4C) = (rcos(H(c, 0xC)) >> 4);
            } else {
                H(b, 0x60) = -dz;
                H(a, 0x4C) = (-rcos(H(c, 0xC)) >> 4);
            }
            H(a, 0x4A) = rsin(H(c, 0xC)) >> 4;
            H(a, 0x142) = UH(c, 0xC);
            b[0x29] = 1;
        } else {
            s32 k = (s16)off - 0x20;
            u16 ug = UH(a, 0x86);
            u16 uh = UH(a, 0x84);
            s32 k2;
            if (cy - k < ay - (H(a, 0x86) - H(a, 0x84))) {
                return;
            }
            D_1F800253 = 4;
            k2 = off - 0x20;
            H(a, 0x32) = ucy - k2 + (ug - uh);
            if (H(a, 0x4A) < 0) {
                H(a, 0x4A) = 0;
            }
        }
    }
}

extern u8 g_ActorLoopCount;
extern u8 D_80118C38[];
void func_8010A138(u8 *a, u8 *b, u8 *c)
{
    s16 dz;
    s32 vx, vy;
    s16 ay;
    s32 t;
    s32 flag;
    s32 dir;
    s32 sp;
    s32 v;
    s32 d;
    s32 g, lim;

    if ((u16)(UH(a, 0x2E) - UH(c, 0x2C) + 0x258) > 0x258) {
        return;
    }
    d = UH(a, 0x36);
    v = UH(c, 0x34);
    d -= v;
    g = UH(b, 0x80);
    lim = H(b, 0x82);
    t = g + d;
    dz = d;
    if (lim < (u16)t) {
        return;
    }
    d = UH(a, 0x32);
    v = UH(c, 0x30);
    d -= v;
    v = g + d;
    if (lim < (u16)v) {
        return;
    }
    flag = 0;
    vx = (u32)(rcos(H(c, 0xC)) * H(b, 0x80)) >> 12;
    if (b[3] != 0) {
        vy = (u32)(-(rsin(H(c, 0xC)) * H(b, 0x80))) >> 12;
    } else {
        vy = (u32)(rsin(H(c, 0xC)) * H(b, 0x80)) >> 12;
    }
    t = vx;
    v = vy;
    if ((s16)t < 0) {
        t = -t;
    }
    if ((s16)v < 0) {
        v = -v;
    }
    if ((s16)v == 0) {
        s32 cy, py, r, e, w, f;

        py = UH(a, 0x32);
        cy = UH(c, 0x30);
        r = UH(a, 0x84);
        w = UH(a, 0x86);
        e = py - cy + 0x40;
        v = r + e;
        v = (u16)v;
        if (H(a, 0x86) + 0x80 < v) {
            return;
        }
        if (a[0x5F] == 0x10) {
            switch (a[0x46] >> 1) {
            case 0:
            case 1:
                if ((s16)py > (s16)cy) {
                    e = w - r + 0x40;
                    H(a, 0x32) = cy + e;
                    flag = 1;
                }
                break;
            case 2:
                if ((s16)py > (s16)cy - 0x40) {
                    e = w - r + 0x40;
                    H(a, 0x32) = cy + e;
                    flag = 1;
                }
                break;
            case 3:
                e = w - r + 0x40;
                    H(a, 0x32) = cy + e;
                flag = 1;
                break;
            }
        }
    } else {
        s16 t2 = dz;
        s32 q;
        s32 cy, r, e, w, f;

        if (dz < 0) {
            t2 = -dz;
        }
        if (t2 > (s16)t) {
            return;
        }
        q = (dz * (s16)vy) / (s16)vx;
        cy = UH(c, 0x30);
        t = UH(a, 0x32);
        r = UH(a, 0x84);
        w = UH(a, 0x86);
        e = t - (cy - q) + 0x40;
        v = r + e;
        v = (u16)v;
        if (H(a, 0x86) + 0x80 < v) {
            return;
        }
        if (a[0x5F] == 0x10) {
            switch (a[0x46] >> 1) {
            case 0:
            case 1:
                if ((s16)t > (s16)cy - (s16)q) {
                    H(a, 0x32) = cy - (q - 0x40) + (w - r);
                    flag = 1;
                }
                break;
            case 2:
                if ((s16)t > (s16)cy - (s16)q - 0x40) {
                    H(a, 0x32) = cy - (q - 0x40) + (w - r);
                    flag = 1;
                }
                break;
            case 3:
                H(a, 0x32) = cy - (q - 0x40) + (w - r);
                flag = 1;
                break;
            }
        }
    }
    v = (UH(c, 0xC) >> 4) & 0xFF;
    dir = v;
    if (dz < 0) {
        dir = (v + 0x80) & 0xFF;
    }
    if (a[0x46] & 8) {
        v = 0x40;
    } else {
        v = D_80118C38[a[0x46] & 7];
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
extern u8 *D_1F800080_u8Ptr;
s32 func_8010A55C(u8 *a, u8 *b, u8 *c)
{
    volatile u16 wa[3];
    s16 dz;
    s32 t, r, lim;
    u32 s, cs;
    s32 as, ac;
    s32 n3;

    if ((u16)(UH(a, 0x14C) - UH(c, 0x2C) + 0x258) > 0x258) {
        return 0;
    }
    t = UH(a, 0x150) - UH(c, 0x34);
    r = UH(b, 0x80);
    lim = H(b, 0x82);
    dz = t;
    as = r + t;
    if ((u16)as > lim) {
        goto r23;
    }
    n3 = UH(a, 0x14E) - UH(c, 0x30);
    ac = r + n3;
    if ((u16)ac > lim) {
    r23:
        return 0;
    }
    s = (u32)(rcos(H(c, 0xC)) * H(b, 0x80)) >> 12;
    if (b[3] != 0) {
        cs = (u32)-(rsin(H(c, 0xC)) * H(b, 0x80)) >> 12;
        ac = cs;
    } else {
        cs = (u32)(rsin(H(c, 0xC)) * H(b, 0x80)) >> 12;
        ac = cs;
    }
    as = s;
    if ((s16)as < 0) {
        as = -as;
    }
    if ((s16)ac < 0) {
        ac = -ac;
    }
    if ((s16)ac == 0) {
        if ((s16)dz < 0) {
            wa[0] = -dz;
        } else {
            wa[0] = dz;
        }
        if ((s16)wa[0] > (s16)as) {
            return 0;
        }
        wa[2] = 0;
    } else {
        if ((s16)dz < 0) {
            wa[0] = -dz;
        } else {
            wa[0] = dz;
        }
        if ((s16)wa[0] > (s16)as) {
            return 0;
        }
        wa[2] = ((s16)dz * (s16)cs) / (s16)s;
    }
    ac = UH(a, 0x14E) - (UH(c, 0x30) - wa[2]) + 0x40;
    if ((u16)ac > 0x80) {
        return 0;
    }
    wa[0] = as - wa[0];
    if (b[3] == 0) {
        dz = -dz;
    }
    if (wa[0] >= 0x55) {
        return 0;
    }
    if ((s16)dz < 0) {
        if (a[0x147] & 1) {
            return 0;
        }
    } else {
        if (!(a[0x147] & 1)) {
            return 0;
        }
    }
    b[0x29] = 1;
    H(b, 0x60) = dz;
    H(a, 0x156) = -0x40;
    if ((s16)dz > 0) {
        H(a, 0x152) = 0x1E - UH(b, 0x80);
    } else {
        H(a, 0x152) = UH(b, 0x80) - 0x1E;
    }
    D_1F800084_u8Ptr = c;
    D_1F800080_u8Ptr = b;
    a[0x164] = 8;
    g_ActorLoopCount = 0;
    t = cs; /* dead: keeps cs the canonical register of the copy in cse */
    return 1;
}

extern s32 D_1F800088;
s32 func_8010A870(u8 *a, u8 *b, u8 *c)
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
    D_1F800084_u8Ptr = c;
    {
        u16 w = *(u16 *)(b + 0x80);
        g_ActorLoopCount = 0;
        *(s16 *)(a + 0x152) = w + 0x1E;
    }
    return 1;
}

void func_8010A9A4(u8 *a, u8 *b, u8 *c)
{
    u8 *m = a + 0x60;
    s32 r;
    s32 x, z;
    s32 k;

    r = f_ClassifyActiveColliderPartCylinderContact(a, b, c);
    if (r < 0) {
        return;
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
        *(s16 *)(a + 0x2E) = *(u16 *)(c + 0x2C) + x;
        *(s16 *)(a + 0x36) = *(u16 *)(c + 0x34) - z;
        goto call;
    top:
        *(s16 *)(a + 0x32) = *(u16 *)(a + 0x84) + (*(u16 *)(c + 0x30) + (*(u16 *)(b + 0x86) - *(u16 *)(b + 0x84)));
    call:
        f_ApplyActiveColliderImpactResponse(a, b, c, 0x200);
    } else {
        f_ApplyActiveColliderImpactResponse(a, b, c, 0);
    }
}

void func_8010AB14(u8 *a, u8 *b, u8 *c)
{
    s16 dx;
    s16 vx, vy;
    s16 t, ay;
    volatile s32 q;
    s32 d, v, g, lim;
    s32 py, cy, w, d2, v2;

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
    d2 = UH(a, 0x32);
    v2 = UH(c, 0x30);
    d2 -= v2;
    v2 = g + d2;
    if (lim < (u16)v2) {
        return;
    }
    vx = (u32)(rcos(H(c, 0xC)) * H(b, 0x80)) >> 12;
    if (b[3] != 0) {
        vy = (u32)(-(rsin(H(c, 0xC)) * H(b, 0x80))) >> 12;
    } else {
        vy = (u32)(rsin(H(c, 0xC)) * H(b, 0x80)) >> 12;
    }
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
    if (py - 0x40 < cy - q) {
        s32 e = q + 0x40;
        s32 f = cy - e;
        if (py + (H(a, 0x86) - H(a, 0x84)) < f) {
            return;
        }
        a[0x29] = 1;
    } else {
        s32 e = q - 0x40;
        s32 f = cy - e;
        if (f < py - H(a, 0x84)) {
            return;
        }
        a[0x29] = 1;
    }
}

extern u8 **g_ActorListA;
extern u8 g_ActorListACount;
extern s16 g_ActorListBCount_s16;
extern u8 g_ActorListBCount;
extern u8 g_ActorLoopCount2;
extern u8 **g_ActorListB;
/* func_8010BD2C, inlined */
static inline void inl_8010BD2C(u8 *a, u8 *b, u8 *c)
{
    s16 dx, dz;
    dx = H(a, 0x2E) - H(c, 0x2C);
    dz = H(a, 0x36) - H(c, 0x34);
    if ((u16)SquareRoot0(dx * dx + dz * dz) <= H(a, 0x80) + H(b, 0x80)) {
        if ((u16)(U(a, 0x32) - U(c, 0x30) + (U(b, 0x84) + U(a, 0x86) - U(a, 0x84))) <= H(a, 0x86) + H(b, 0x86)) {
            a[0x29] = 1;
        }
    }
}
void func_8010AD5C(void)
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
            g_ActorLoopCount = g_ActorListBCount;
            while (g_ActorLoopCount != 0) {
                o = *m;
                g_ActorLoopCount--;
                m++;
                if (o[0] & 1) {
                    if (e[2] == 0x58) {
                        switch (o[2]) {
                        case 0x11:
                        case 0x47:
                        case 0x1:
                            inl_8010BD2C(e, o, *(u8 **)(o + 0xC0));
                            break;
                        case 0x8:
                            func_8010AB14(e, o, *(u8 **)(o + 0xC0));
                            break;
                        }
                    } else {
                        switch (o[2]) {
                        case 0x18:
                            if (e[0] == 4 && func_800240FC(e, o) != 0) {
                                e[0x5E] = 1;
                                e[0] = 0xA;
                            }
                            break;
                        case 0x64:
                            if (e[2] == 0x67) {
                                func_801092D4(e, o);
                            }
                            break;
                        }
                    }
                }
            }
        }
    }
}

void func_8010AFF8(u8 *a)
{
    u8 **l = g_ActorListA;
    u8 *e;
    s32 r;

    g_ActorLoopCount = g_ActorListACount;
    while (g_ActorLoopCount != 0) {
        e = *l;
        g_ActorLoopCount--;
        l++;
        if (e[0] & 1) {
            switch (e[2]) {
            case 0x40:
                r = f_ClassifyTombaActorCylinderContact(a, e, 1);
                if (r >= 0) {
                    f_ResolveTombaActorImpactResponse(a, e, r, 1);
                }
                break;
            case 0x58:
                if (f_TestActorCylinderOverlap(a, e) != 0) {
                    a[0x2B] = g_ContactAngle >> 4;
                    f_TryApplyTombaActorDamage(a, e, 1, 0);
                }
                break;
            case 0x67:
                func_8010940C(a, e);
                break;
            case 0xD1:
                if (f_TestActorCylinderOverlap(a, e) != 0) {
                    e[0x2B] = 1;
                }
                break;
            }
        }
    }
}

extern u8 *g_ActiveWorldActors;
void func_8010B174(void)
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
        g_ActorLoopCount = g_ActorListACount;
        while (g_ActorLoopCount != 0) {
            e = *l;
            g_ActorLoopCount--;
            l++;
            if (e[0] & 1) {
                switch (e[2]) {
                case 0x40:
                    if (f_TestActorCylinderOverlap(p, e) != 0) {
                        r = f_ApplyActiveColliderBlockingResponse(p, e, 0, 0);
                        if (!(r & 0x80)) {
                            g_ActorLoopCount = 0;
                        }
                    }
                    break;
                case 0x58:
                    if (f_ResolveActiveColliderStaticActorContact(p, e, 1) != 0) {
                        e[0x5E] = 1;
                    }
                    break;
                case 0x67:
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
                            g_ActorLoopCount = 0;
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
void func_8010B36C(void)
{
    u8 *a;
    u8 **p;
    u8 *b;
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
            g_ActorLoopCount = g_ActorListBCount;
            while (g_ActorLoopCount != 0) {
                b = *p;
                g_ActorLoopCount--;
                p++;
                if (b[0] & 1) {
                    switch (b[2]) {
                    case 18:
                        f_ResolveActiveColliderActorContact(a, b, 0);
                    case 17:
                        f_ResolveActiveColliderConfiguredPartContact(a, b, *(s32 *)(b + 0xC0), 0x200);
                        break;
                    case 8:
                        func_8010A138(a, b, *(s32 *)(b + 0xC0));
                        break;
                    case 1:
                        if (a[2] == 0 || b != g_Tomba_St7E80_158.f158) {
                            f_ResolveActiveColliderPartContact(a, b, *(s32 *)(b + 0xC0), 0x1200);
                        }
                        break;
                    case 0x47:
                        if (a[2] == 0 || b != g_Tomba_St7E80_158.f158) {
                            func_8010A9A4(a, b, *(s32 *)(b + 0xC0));
                        }
                        break;
                    }
                }
            }
        }
    }
}

extern u8 g_ScriptedInteractionMode_u8;
extern s8 g_SceneState[];
extern u8 g_Tomba[];
static inline void inl_list_8010B558(u8 *a)
{
    u8 **p;
    u8 *b;
    p = g_ActorListB;
    g_ActorLoopCount = g_ActorListBCount;
    while (g_ActorLoopCount != 0) {
        b = *p;
        g_ActorLoopCount--;
        p++;
        if (b[0] & 1) {
            switch (b[2]) {
            case 0x12:
                f_ResolveTombaType12ActorContact(a, b);
                break;
            case 0x11:
                func_80109AA0(a, b, *(s32 *)(b + 0xC0));
                break;
            case 0x8:
                func_80109E04(a, b, *(s32 *)(b + 0xC0));
                break;
            case 0x1:
                f_ResolveActorAgainstPartCylinderContact(a, b, *(s32 *)(b + 0xC0));
                break;
            case 0x47:
                func_801097BC(a, b, *(s32 *)(b + 0xC0));
                break;
            }
        }
    }
}
/* func_8010BA30, inlined */
static inline void inl_8010BA30(u8 *a)
{
    u16 v, m;
    if (g_ScriptedInteractionMode_u8 == 0 && g_SceneState[5] == 0) {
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
void func_8010B558(void)
{
    u8 *g = g_Tomba;

    f_PrepareTombaCollisionFrame(g);
    switch (g[0]) {
    case 0:
    case 6:
        break;
    case 2:
        if (*(u32 *)(g + 0x158) < 2) {
            inl_list_8010B558(g);
        }
        break;
    case 1:
    case 3:
    case 4:
    case 5:
    case 7:
    default:
        f_ResolveTombaClass5ActorContacts(g);
        func_8010AFF8(g);
        if (*(u32 *)(g + 0x158) < 2) {
            inl_list_8010B558(g);
        }
        break;
    }
    func_8010B174();
    func_8010B36C();
    func_8010AD5C();
    inl_8010BA30(g);
}

extern u8 **g_ActorListBPrevious;
extern u8 g_ActorListBPreviousCount;
extern void *D_1F800080;
void *func_8010B888(u8 *a)
{
    u8 **l = g_ActorListBPrevious;
    u8 *p;

    g_ActorLoopCount = g_ActorListBPreviousCount;
    while (g_ActorLoopCount != 0) {
        p = *l;
        g_ActorLoopCount--;
        l++;
        if (p[0] & 1) {
            switch (p[2]) {
            case 0x11:
                if (f_TestTombaSupportPointAgainstPartBounds(a, p, *(void **)(p + 0xC0)) != 0) {
                    p[0x29] = 1;
                    a[0x164] = 3;
                    D_1F800080 = p;
                    g_ActorLoopCount = 0;
                }
                break;
            case 8:
                func_8010A55C(a, p, *(void **)(p + 0xC0));
                break;
            case 1:
                if (f_TestTombaSupportPointAgainstPartBounds(a, p, *(void **)(p + 0xC0)) != 0) {
                    u16 x = *(u16 *)(p + 0x80);
                    u16 y;
                    p[0x29] = 1;
                    y = *(u16 *)(a + 0x80);
                    a[0x164] = 1;
                    a[0x15C] = 0;
                    D_1F800080 = p;
                    g_ActorLoopCount = 0;
                    *(s16 *)(a + 0x152) = x + y - 0xC;
                }
                break;
            case 0x47:
                if (func_8010A870(a, p, *(void **)(p + 0xC0)) != 0) {
                    D_1F800080 = p;
                    a[0x15C] = 0;
                    a[0x164] = 1;
                    p[0x29] = 1;
                }
                break;
            }
        }
    }
    return D_1F800080;
}

extern u16 g_TombaZ_u16;
extern u16 g_TombaX_u16;
void func_8010BA30(u8 *a)
{
    u16 v, m;
    if (g_ScriptedInteractionMode_u8 == 0 && g_SceneState[5] == 0) {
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

void func_8010BAA4(u8 *a, u8 *b)
{
    if (f_TestTombaSupportPointAgainstPartBounds(a, b, *(void **)(b + 0xC0)) != 0) {
        b[0x29] = 1;
        a[0x164] = 3;
        D_1F800080 = b;
        g_ActorLoopCount = 0;
    }
}

s32 func_8010BAFC(s32 arg0, s32 arg1) {
    return func_80109AA0(arg0, arg1, M2C_FIELD(arg1, s32 *, 0xC0));
}

s32 func_8010BB20(s32 arg0, s32 arg1) {
    return f_ResolveActorAgainstPartCylinderContact(arg0, arg1, M2C_FIELD(arg1, s32 *, 0xC0));
}

void func_8010BB44(u8 *a, u8 *b)
{
    u16 t, u;
    if (f_TestTombaSupportPointAgainstPartBounds(a, b, *(void **)(b + 0xC0)) != 0) {
        t = *(u16 *)(b + 0x80);
        b[0x29] = 1;
        u = *(u16 *)(a + 0x80);
        a[0x164] = 1;
        a[0x15C] = 0;
        D_1F800080 = b;
        g_ActorLoopCount = 0;
        *(u16 *)(a + 0x152) = t + u - 0xC;
    }
}

void func_8010BBB0(u8 *a, u8 *b)
{
    if (func_8010A870(a, b, *(void **)(b + 0xC0)) != 0) {
        D_1F800080 = b;
        a[0x15C] = 0;
        a[0x164] = 1;
        b[0x29] = 1;
    }
}

void func_8010BC00(u8 *a, void *b)
{
    if (f_TestActorCylinderOverlap(a, b) != 0) {
        a[0x2B] = g_ContactAngle >> 4;
        f_TryApplyTombaActorDamage(a, b, 1, 0);
    }
}

void func_8010BC58(void *a, void *b)
{
    s32 r = f_ClassifyTombaActorCylinderContact(a, b, 1);
    if (r >= 0) {
        f_ResolveTombaActorImpactResponse(a, b, r, 1);
    }
}

extern s8 g_ActorLoopCount_u8[];
void func_8010BCA4(s32 arg0, M2C_UNK arg1) {
    if ((f_TestActorCylinderOverlap() != 0) && !(f_ApplyActiveColliderBlockingResponse(arg0, arg1, 0, 0) & 0x80)) {
        *((s8 *)g_ActorLoopCount_u8) = 0;
    }
}

void func_8010BCFC(s32 arg0, void *arg1) {
    if (f_TestActorCylinderOverlap() != 0) {
        M2C_FIELD(arg1, s8 *, 0x2B) = 1;
    }
}

#define H(p, o) (*(s16 *)((u8 *)(p) + (o)))
#define U(p, o) (*(u16 *)((u8 *)(p) + (o)))
void func_8010BD2C(u8 *a, u8 *b, u8 *c)
{
    s16 dx, dz;
    dx = H(a, 0x2E) - H(c, 0x2C);
    dz = H(a, 0x36) - H(c, 0x34);
    if ((u16)SquareRoot0(dx * dx + dz * dz) <= H(a, 0x80) + H(b, 0x80)) {
        if ((u16)(U(a, 0x32) - U(c, 0x30) + (U(b, 0x84) + U(a, 0x86) - U(a, 0x84))) <= H(a, 0x86) + H(b, 0x86)) {
            a[0x29] = 1;
        }
    }
}

void func_8010BE10(u8 *a)
{
    u8 **l = g_ActorListB;
    u8 *e;

    g_ActorLoopCount = g_ActorListBCount;
    while (g_ActorLoopCount != 0) {
        e = *l;
        g_ActorLoopCount--;
        l++;
        if (e[0] & 1) {
            switch (e[2]) {
            case 0x12:
                f_ResolveTombaType12ActorContact(a, e);
                break;
            case 0x11:
                func_80109AA0(a, e, *(void **)(e + 0xC0));
                break;
            case 8:
                func_80109E04(a, e, *(void **)(e + 0xC0));
                break;
            case 1:
                f_ResolveActorAgainstPartCylinderContact(a, e, *(void **)(e + 0xC0));
                break;
            case 0x47:
                func_801097BC(a, e, *(void **)(e + 0xC0));
                break;
            }
        }
    }
}

void func_8010BF40(u8 *a, u8 *b)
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

extern u16 g_ButtonsHeld;
extern s16 g_ForwardButton;
extern s16 g_BackwardButton;
extern u8 D_800BF840;
void func_8010C114(u8 *a)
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

void func_8010C268(u8 *a, u8 *b, s32 skip)
{
    u8 *p;
    s16 ang;

    a[0x160] = 1;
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
                break;
            }
            ((void (*)())func_8010C114)(a, b);
            f_AdvanceActorSkeletalAnimation(a);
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
            ((void (*)())func_8010C114)(a, b);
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
            ((void (*)())func_8010C114)(a, b);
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
    if (*(s32 *)(a + 0x158) != 0) {
        ang = H(a, 0x56) + 0x800;
        H(a, 0x2E) = H(p, 0x2C) + ((rcos(ang) * H(a, 0x152)) >> 12);
        H(a, 0x36) = H(p, 0x34) - ((rsin(ang) * H(a, 0x152)) >> 12);
    }
    H(a, 0x32) = H(p, 0x30) + H(a, 0x156);
}

void func_8010C628(u8 *a, u8 *b) {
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
    }
}

extern u16 g_FrameCounter;
void func_8010C7EC(u8 *a, u8 *b, s32 skip)
{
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
            func_8010C628(a, b);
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
            func_8010C628(a, b);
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
    p = *(u8 **)(a + 0x10);
    if (*(s32 *)(a + 0x158) != 0) {
        ang = H(a, 0x56) + 0x800;
        H(a, 0x2E) = H(p, 0x2C) + ((rcos(ang) * H(a, 0x152)) >> 12);
        H(a, 0x36) = H(p, 0x34) - ((rsin(ang) * H(a, 0x152)) >> 12);
    }
    H(a, 0x32) = H(p, 0x30) + H(a, 0x156);
}

extern s8 g_ScriptedAudioMixBoost_s8Array[];
extern u8 D_800BFA1A;
void func_8010CC28(void *arg0) {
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
    if (!(D_800BFA1A & 4)) {
        f_BeginScriptedInteractionAudio(1, 5);
        f_StopVoicePlayback();
        M2C_FIELD(arg0, s8 *, 4) = 4;
    }
}

extern u16 g_JumpButton;
s32 func_8010CCCC(u8 *a, u8 *b)
{
    u8 *o = *(u8 **)(a + 0x10);
    s32 d;
    b[0x29] = 1;
    *(s16 *)(b + 0x60) = -*(u16 *)(a + 0x152);
    f_UpdateTombaSupportSwingMotion(a, 1);
    f_AdvanceActorSkeletalAnimation(a);
    if (a[0x169] == 0 && (g_ButtonsHeld & (g_JumpButton | 0x50))) {
        *(s16 *)(a + 0x58) = 0;
        func_8010BF40(a, b);
        return g_ButtonsHeld;
    }
    func_8010BF40(a, b);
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

s32 func_8010CDA4(u8 *a)
{
    u8 *b = *(u8 **)(a + 0x158);
    u8 *o;
    s32 d;
    if (b[2] == 8) {
    o = *(u8 **)(a + 0x10);
    b[0x29] = 1;
    *(s16 *)(b + 0x60) = -*(u16 *)(a + 0x152);
    f_UpdateTombaSupportSwingMotion(a, 1);
    f_AdvanceActorSkeletalAnimation(a);
    if (a[0x169] == 0 && (g_ButtonsHeld & (g_JumpButton | 0x50))) {
        *(s16 *)(a + 0x58) = 0;
        func_8010BF40(a, b);
        return g_ButtonsHeld;
    }
    func_8010BF40(a, b);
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

void func_8010CE90(u8 *a, void *b)
{
    u8 *c = *(u8 **)(a + 0x158);
    if (c[2] == 0x47) {
        func_8010C268(a, c, b);
    } else if (c[2] == 1) {
        func_8010C7EC(a, c, b);
    }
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
#define W(p, o) (*(s32 *)((u8 *)(p) + (o)))
void func_8010CEE4(u8 *a, u8 *b, s32 ang)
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

extern u8 g_Camera_u8Array[];
void func_8010D108(u8 *a, u8 *b)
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
        if (H(p, 0x2E) < H(b, 0x2E)) {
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

typedef struct { s16 xl, x, yl, y, zl, z; } PosD2D8;
extern u8 g_CameraUp;
extern s16 g_CameraDistance_s16_8;
extern u8 D_1F800246_u8_2;
extern u8 *D_1F800248_u8Ptr_2;
extern u8 *D_1F80024C_u8Ptr_3;
extern u8 g_SceneState_u8Array_21[];
extern u8 g_Camera_u8Array_2[];
void func_8010D108(u8 *a, u8 *b);
void func_8010D2D8(u8 *a)
{
    u8 *b;
    u8 *g;
    PosD2D8 pos;

    b = g_Tomba;
    switch (a[3]) {
    case 0:
        H(a, 0x26) = 0xC8;
        g_CameraUp = 2;
        H(a, 0x56) = 0;
        g_CameraDistance_s16_8 = -0x8CA;
        a[3]++;
    case 1:
        {
            u8 *m = g_Camera_u8Array_2;

            H(m, 2) = 0x1600;
            H(m, 0xA) = 0x12C0;
        }
        a[0x64] |= 0x80;
        if (D_1F800246_u8_2 != 0) {
            a[3]++;
        }
        if (f_ApproachCameraPositionHorizontal(a, b + 0x2C) != 0) {
            a[0x66] |= 1;
        }
        func_8006D654(a);
        f_ApproachCameraPositionVertical(a, a + 8);
        func_8006C80C(a);
        if (a[0x76] == 0 && b[0x17A] == 0) {
            func_8006DCF4(a);
        }
        f_RebuildCameraViewTransform(a);
        if (a[0x77] == 0) {
            func_8006E010(a);
        }
        {
            u8 *m = g_Camera_u8Array_2;

            W(m, 0x44) -= W(a, 0x28) + W(a, 0x34);
        }
        break;
    case 2:
        if (D_1F800246_u8_2 == 0) {
            H(a, 0x68) = 0xC;
            a[0x64] &= 0x7F;
            a[3]++;
        } else if (D_1F800246_u8_2 == 1) {
            ((void (*)())func_8010D108)(a, D_1F800248_u8Ptr_2, 0);
            f_ApproachCameraPositionAndRebuildView(a, D_1F80024C_u8Ptr_3 + 0x2C);
        } else if (D_1F800246_u8_2 == 2) {
            f_ApproachCameraPositionAndRebuildView(a, D_1F80024C_u8Ptr_3 + 0x2C);
            pos.x = 0x15C8;
            pos.y = U(D_1F800248_u8Ptr_2, 0x7C) - 0x64;
            pos.z = 0x1701;
            f_ApproachFixedPosition3D(g_Camera_u8Array_2, &pos, 0);
        } else {
            f_ApproachCameraPositionAndRebuildView(a, D_1F800248_u8Ptr_2 + 0x2C);
            pos.x = 0x15C8;
            pos.y = U(D_1F800248_u8Ptr_2, 0x7C) - 0x64;
            pos.z = 0x1701;
            f_ApproachFixedPosition3D(g_Camera_u8Array_2, &pos, 0);
        }
        break;
    case 3:
        if (--H(a, 0x68) == 0) {
            g = g_SceneState_u8Array_21;
            if (g[0x39] != 0) {
                g[1] = 0;
                g[0x39] = 0;
            }
            a[3] = 1;
        }
        break;
    }
    if (D_1F800246_u8_2 == 0) {
        u8 *m = g_Camera_u8Array_2;

        if (H(m, 6) < -0x1370) {
            a[0x74] = 2;
            H(m, 6) = -0x1370;
            H(a, 0x4A) = -0x1370;
        } else {
            a[0x74] = 0;
        }
    }
}

void func_8010D5E4(void) {
}

void func_8010D5EC(void) {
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
typedef struct { s16 x, y, z, pad; } SVec;
typedef struct { u16 x, p0, y, p1, z, p2; } LVec;
typedef struct { u16 a, b; } Range;
/* Walks one sentinel-terminated A0C placement table, allocates its actors, and copies position, mode, and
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

/* Initializes the A0C battle scene and audio, spawns the resident script actor, handles scene handoff, prunes
 * retired children, and retires during teardown. */
void f_UpdateEvilPigBattleSceneController(void *arg0) {
    u8 temp_v1;

    temp_v1 = M2C_FIELD(arg0, u8 *, 4);
    switch (temp_v1) {                              /* irregular */
    case 0:
        M2C_FIELD(arg0, u8 *, 4) = 1U;
        f_SpawnEvilPigBattleSceneActorsFromPlacementTable(arg0, 0U);
        f_ConfigureSoundEffectVoicePartitions(0);
        f_SetCommonAudioMixTarget(0x1FFF);
        return;
    case 1:
        if (f_UpdateInteriorSceneHandoff(arg0) != 0) {
            f_SpawnEvilPigBattleSceneActorsFromPlacementTable(arg0, M2C_FIELD(arg0, u8 *, 3));
        }
        f_PruneRetiredInteriorSceneChildren(arg0);
        return;
    case 3:
        f_RetireSceneController(arg0);
        /* fallthrough */
    case 2:
        return;
    }
}

void func_8010D82C(u8 *a, u8 *b, s32 ang)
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
extern SelPt g_GhostEvilPigArenaTargets[];
extern u8 g_Tomba_zone;
extern u8 D_1F80025C[];
extern u16 g_TombaY_u16;
/* Scans 80 A0C arena target records, applies area-specific planar or 3D filtering, retains four nearby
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
        for (i = 0; i < 0x50; i++) {
            if (fl) {
                if (g_Tomba_zone == 1) {
                    if (g_GhostEvilPigArenaTargets[i].f != 1) {
                        continue;
                    }
                } else if (g_GhostEvilPigArenaTargets[i].f == 1) {
                    continue;
                }
            }
            dx = g_TombaX_u16 - g_GhostEvilPigArenaTargets[i].x;
            dz = g_TombaZ_u16 - g_GhostEvilPigArenaTargets[i].z;
            d = SquareRoot0(dx * dx + dz * dz);
            dy = g_TombaY_u16 - 0x190;
            if (d < 0x640 && dy < g_GhostEvilPigArenaTargets[i].y) {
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
        for (i = 0; i < 0x50; i++) {
            if (fl) {
                if (g_Tomba_zone == 1) {
                    if (g_GhostEvilPigArenaTargets[i].f != 1) {
                        continue;
                    }
                } else if (g_GhostEvilPigArenaTargets[i].f == 1) {
                    continue;
                }
            }
            dx = g_TombaX_u16 - g_GhostEvilPigArenaTargets[i].x;
            dy = g_TombaY_u16 - g_GhostEvilPigArenaTargets[i].y;
            dz = g_TombaZ_u16 - g_GhostEvilPigArenaTargets[i].z;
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
extern ArenaPt g_GhostEvilPigArenaTargets_ArenaPtArray[];
extern s16 g_TombaX;
extern s16 g_TombaZ;
extern s16 g_TombaY_s16_2;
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
            t = g_GhostEvilPigArenaTargets_ArenaPtArray; e = &t[k];
            H(a, 0x2E) = e->x;
            H(a, 0x32) = e->y;
            H(a, 0x36) = e->z;
            a[0x2A] = e->k;
            if (D_800E7FC5 == 0 && H(a, 0x32) > g_TombaY_s16_2) {
                U(a, 0x32) = *(u16 *)&g_TombaY_s16_2;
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
            t2 = g_GhostEvilPigArenaTargets_ArenaPtArray; e2 = &t2[k];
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
            t3 = g_GhostEvilPigArenaTargets_ArenaPtArray; e3 = &t3[k];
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
extern s32 D_8011BF9C[];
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
            f_SpawnTransientEffect(D_8011BF9C[g_GameState.area - 10], 0);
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

typedef struct { s16 x, y, w, h; } ClutRect;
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
                func_8010D82C(g_CameraState_u8Array, a, H(a, 0x6A));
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
            func_8010D82C(g_CameraState_u8Array, a, H(a, 0x6A));
            break;
        }
        case 3:
            a[1] = 2;
            H(a, 0xB8) = 0x1000;
            H(a, 0xBA) = 0x1000;
            H(a, 0xBC) = 0x1000;
            func_8010D82C(g_CameraState_u8Array, a, H(a, 0x6A));
            break;
        case 4:
        case 6:
            if (a[6] == 6) {
                func_8010D82C(g_CameraState_u8Array, a, H(a, 0x6A));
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
                            g_ScriptedInteractionMode_u8 = 2;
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
extern u8 D_80118C78[];
extern s16 D_8011AC28[];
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
            f_SetCameraTransform(g_CameraState_u8Array, D_80118C78);
            t = &D_8011AC28[H(a, 0x6A) * 3];
            U(a, 0x2E) = t[0];
            U(a, 0x32) = t[1];
            U(a, 0x36) = t[2];
            H(a, 0x6A)++;
            f_SetCameraMode(7);
        }
        break;
    }
}

typedef struct { s16 x, y, z, n; } Pt0714;
extern Pt0714 D_8011BFB4[];
s32 func_80110714(u8 *a)
{
    Pt0714 *p = &D_8011BFB4[H(a, 0x72)];

    switch (a[0x78]) {
    case 0:
        H(a, 0x4E) = ((p->x - H(a, 0x2E)) << 8) / p->n;
        H(a, 0x50) = ((p->y - H(a, 0x32)) << 8) / p->n;
        H(a, 0x52) = ((p->z - H(a, 0x36)) << 8) / p->n;
        H(a, 0x40) = p->n;
        a[0x78]++;
        break;
    case 1:
        W(a, 0x2C) += H(a, 0x4E) << 8;
        W(a, 0x30) += H(a, 0x50) << 8;
        W(a, 0x34) += H(a, 0x52) << 8;
        if (--H(a, 0x40) == 0) {
            H(a, 0x2E) = p->x;
            H(a, 0x32) = p->y;
            H(a, 0x36) = p->z;
            return 1;
        }
        break;
    }
    return 0;
}

/* Runs A0C attack state 5: faces to one side, plays animation 0x0C, launches a random one-to-four sequence of
 * mode-0 ricochet projectiles, then returns to the attack router. */
void f_UpdateGhostEvilPigRandomRicochetVolley(u8 *a)
{
    s16 t;
    s16 k;

    if (g_UsingItem != 0) {
        return;
    }
    switch (a[6]) {
    case 0:
        a[6]++;
        a[7] = (rand() & 0x300) >> 8;
    case 1:
        if (f_TestTombaOverlapsEvilPig(a) != 0) {
            goto hit;
        }
        if (f_TestWrappedAngleSide((s16)f_CalculateYawFromPositionToPoint(a + 0x2C, g_TombaX, g_TombaZ), H(a, 0x60), 0) != 0) {
            a[0xBE] = 1;
        } else {
            a[0xBE] = 0;
        }
        a[6]++;
        break;
    case 2:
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
    case 3:
        if (U(*(u8 **)(a + 0x38), 2) == 0x10) {
            a[6]++;
            f_PlaySoundEffect(0xA, 0, 0);
            f_SpawnGhostEvilPigRicochetProjectile(a, 0);
            H(a, 0x40) = 0x28;
        }
        break;
    case 4:
        if (f_TestTombaOverlapsEvilPig(a) != 0) {
            goto hit;
        }
        if (--H(a, 0x40) == 0) {
            a[6]++;
            f_SetActorAnimationIfChanged(a, 0, 6);
            if (a[7] != 0) {
                a[7]--;
                a[6] = 1;
            } else {
                H(a, 0x40) = 0x3C;
            }
        }
        break;
    case 5:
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

/* Runs A0C attack state 6: turns to its selected side, plays animation 0x0E, launches the homing grasp actor,
 * waits for it to retire, and returns to attack selection. */
void f_UpdateGhostEvilPigGraspAttack(u8 *a)
{
    s16 t;
    s16 k;

    if (g_UsingItem != 0) {
        return;
    }
    switch (a[6]) {
    case 0:
        if (D_1F80025B != 0) {
            a[5] = 7;
            break;
        }
        if (f_TestWrappedAngleSide((s16)f_CalculateYawFromPositionToPoint(a + 0x2C, g_TombaX, g_TombaZ), H(a, 0x60), 0) != 0) {
            a[0xBE] = 1;
        } else {
            a[0xBE] = 0;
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
            f_SetActorAnimationIfChanged(a, 0xE, 5);
            a[6]++;
        }
        break;
    case 2:
        if (a[0x79] == 1) {
            a[6]++;
            f_PlaySoundEffect(0x86, 0, 0);
            f_SpawnGhostEvilPigGraspActor(a);
            H(a, 0x40) = 0x28;
        }
        break;
    case 3:
        if (f_TestTombaOverlapsEvilPig(a) != 0) {
            goto hit;
        }
        if (--H(a, 0x40) == 0) {
            a[6]++;
            f_SetActorAnimationIfChanged(a, 0, 6);
            H(a, 0x40) = 0x1E;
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
            if (H(a, 0x64) != 2) {
                a[5] = 0;
            }
            a[6] = 0;
            H(a, 0x64) = 0;
        }
        break;
    }
}

/* Runs A0C attack state 7: faces to one side, plays animation 0x0C, launches three mode-1 ricochet
 * projectiles with short spacing, then returns to the attack router. */
void f_UpdateGhostEvilPigTripleRicochetVolley(u8 *a)
{
    s16 t;
    s16 k;

    if (g_UsingItem != 0) {
        return;
    }
    switch (a[6]) {
    case 0:
        a[7] = 3;
        a[6]++;
    case 1:
        if (f_TestTombaOverlapsEvilPig(a) != 0) {
            goto hit;
        }
        if (f_TestWrappedAngleSide((s16)f_CalculateYawFromPositionToPoint(a + 0x2C, g_TombaX, g_TombaZ), H(a, 0x60), 0) != 0) {
            a[0xBE] = 1;
        } else {
            a[0xBE] = 0;
        }
        a[6]++;
        break;
    case 2:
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
    case 3:
        if (U(*(u8 **)(a + 0x38), 2) == 0x10) {
            a[6]++;
            f_PlaySoundEffect(0xA, 0, 0);
            f_SpawnGhostEvilPigRicochetProjectile(a, 1);
            H(a, 0x40) = 0x14;
        }
        break;
    case 4:
        if (f_TestTombaOverlapsEvilPig(a) != 0) {
            goto hit;
        }
        if (--H(a, 0x40) == 0) {
            a[6]++;
            f_SetActorAnimationIfChanged(a, 0, 6);
            if (a[7] != 0) {
                a[7]--;
                a[6] = 1;
            } else {
                H(a, 0x40) = 0x3C;
            }
        }
        break;
    case 5:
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

extern u8 g_SceneState_u8Array[];
extern u8 g_FileTable_u8Array[];
extern u8 D_8011C0AC[];
extern u8 D_8011BFC4[];
extern u8 D_80126CD8[];
extern u8 D_8002AB5C[];
void f_UpdateEvilPigShadowActor();
void f_UpdateEvilPigBattleIntroduction();
static inline void set_state(u8 *a, void *fn)
{
    *(void **)(a + 0x1C) = fn;
    a[5] = 0;
    f_SetActorAnimation(a, 0, 0);
}
/* Main A0C Ghost Evil Pig lifecycle. Initializes the Pig and shadow, runs first-entry presentation,
 * dispatches shared and Ghost-specific attacks, and routes collision into capture logic. */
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
            if (f_InitializeMultiPartActorModel(a, 0x12, *(void **)(t + 0x48), D_8011C0AC) != 0) {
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
            if (D_800BFA1A & 4) {
                *(void **)(a + 0x7C) = D_80126CD8;
                a[5]++;
                break;
            }
            a[0] = 8;
            a[0xBE] = 0;
            H(a, 0x56) = 0x5B4;
            a[0x7B] = 0;
            f_InitializeActorScript(a, D_80126CD8, D_8011BFC4);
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
                f_UpdateGhostEvilPigRandomRicochetVolley(a);
                break;
            case 6:
                f_UpdateGhostEvilPigGraspAttack(a);
                break;
            case 7:
                f_UpdateGhostEvilPigTripleRicochetVolley(a);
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
/* Runs the first-entry camera path and Pig Bag offering, restores the combat callback, and records Ghost
 * battle-started bit 0x04. */
void f_UpdateEvilPigBattleIntroduction(u8 *a)
{
    s16 *t;

    switch (a[5]) {
    case 0:
        f_UpdateEvilPigBagOfferingSequence(a);
        break;
    case 1:
        if (H(a, 0x6A) != -1) {
            f_SetCameraTransform(g_CameraState_u8Array, D_80118C78 + H(a, 0x6A) * 12);
            t = &D_8011AC28[H(a, 0x6A) * 3];
            U(a, 0x2E) = t[0];
            U(a, 0x32) = t[1];
            U(a, 0x36) = t[2];
            H(a, 0x6A)++;
            if (*(s16 *)(D_80118C78 + H(a, 0x6A) * 12) == 0) {
                H(a, 0x6A) = -1;
            }
        }
        switch (a[6]) {
        case 0:
        case 1:
            a[6]++;
            break;
        case 2:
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
            g[0x1AA] |= 4;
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

typedef struct { s16 x, y, z, pad; } TrailPt;
extern TrailPt D_80126968[];
extern s32 D_80126A68[];
extern u8 D_80126AE8[];
void func_801116A8(u8 *a)
{
    u8 *p = *(u8 **)(a + 0x10);
    s16 *q = (s16 *)(a + 0x50);
    s32 i;

    switch (a[4]) {
    case 0:
        H(a, 0x50) = 0x1000;
        a[4] = 1;
        a[5] = 0;
        q[1] = 0x1E;
        q[2] = 0;
        H(a, 0x32) = -0x32;
        U(a, 0x2C) = U(p, 0x2E);
        U(a, 0x2E) = U(p, 0x32);
        U(a, 0x30) = U(p, 0x36);
        for (i = 0; i < 0x20; i++) {
            D_80126968[i].x = U(a, 0x2C) + (rand() & 0xFF) - 0x80;
            D_80126968[i].y = U(a, 0x2E) + (rand() & 0xFF) - 0x80;
            D_80126968[i].z = U(a, 0x30) + (rand() & 0xFF) - 0x80;
            if (i < 3) {
                D_80126A68[i] = 0;
            } else {
                D_80126A68[i] = 0x206080;
            }
            D_80126AE8[i] = 0x21 - i;
        }
    case 1:
        a[1] = p[1];
        U(a, 0x2C) = U(p, 0x2E);
        U(a, 0x2E) = U(p, 0x32);
        U(a, 0x30) = U(p, 0x36);
        for (i = 0x1F; i > 0; i--) {
            D_80126968[i].x = D_80126968[i - 1].x;
            D_80126968[i].y = D_80126968[i - 1].y;
            D_80126968[i].z = D_80126968[i - 1].z;
        }
        D_80126968[0].x = U(a, 0x2C);
        D_80126968[0].y = U(a, 0x2E);
        D_80126968[0].z = U(a, 0x30);
        if (q[1] < 0xB4) {
            q[1] += 10;
        }
        if (q[0] > 0) {
            q[0] -= 0x200;
        }
        q[2] = (q[2] + 1) & 0x1F;
        q[3] += 0x44;
        break;
    case 2:
        q[1] += 10;
        H(a, 0x50) += 0x100;
        if (H(a, 0x50) >= 0x1000) {
            a[4] = 3;
            break;
        }
        q[2] = (q[2] + 1) & 0x1F;
        a[1] = 1;
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

extern s32 D_1F800080_s32;
extern s32 D_1F800084_s32;
extern s32 D_1F80008C;
extern s32 D_1F800090_s32;
extern u8 *g_UiPrimitiveCursor_u8Ptr;
extern u32 *g_RenderOrderingTables;
void func_80111964(s32 *pts, s32 count, s32 *uvs, u8 *widths)
{
    s32 *otz = &D_1F800080_s32;
    s32 *flg = &D_1F800080_s32;
    s32 *p84 = &D_1F800084_s32;
    s32 *p88 = &D_1F800088;
    s32 *p8C = &D_1F80008C;
    s32 *q8C = &D_1F80008C;
    s32 *r8C = &D_1F80008C;
    u8 *p = g_UiPrimitiveCursor_u8Ptr;
    s32 *p90 = &D_1F800090_s32;
    s32 i;
    s32 *pp;
    s32 fl;
    s32 dx, dy, ex, ey;
    s32 ang;
    s32 v;
    u32 *e;
    u32 *e_f;

    i = 0;
    f_SetEffectProjectionTransform(6);
    fl = 1;
    dy = 0;
    dx = 0;
    ey = 0;
    ex = 0;
    D_1F800084_s32 = 0;
    D_1F800088 = 0;
    pp = pts;
    do {
        do {
            fl <<= 1;
        } while (0);
        if (pp[0] == 0) {
            fl |= 1;
        } else {
            gte_ldv0(pp);
            gte_rtps();
            gte_stflg(flg);
            if (*flg < 0) {
                fl |= 1;
            } else {
                gte_stsz(otz);
                v = *otz;
                { register s32 t __asm__("$2"); t = v >> 2; v >>= 12; *otz = (t >> v) + (v << 9); }
                if ((u32)(*otz - 4) >= 0x7FC) {
                    *otz = -1;
                }
                if (*otz <= 0) {
                    fl |= 1;
                } else {
                    gte_stsxy(p90);
                    gte_stopz(p88);
                }
            }
        }
        if (i != 0) {
            ang = ratan2(H(p90, 2) - H(p8C, 2), H(p90, 0) - H(p8C, 0)) + 0x400;
            dx = (*widths * rcos(ang) + 0x800) >> 12;
            dy = (*widths * rsin(ang) + 0x800) >> 12;
            if (i == 1) {
                ex = (dx * *p84) >> 16;
                ey = (dy * *p84) >> 16;
            }
            dx = (dx * *p88) >> 16;
            dy = (dy * *p88) >> 16;
        }
        fl &= 3;
        if (fl == 0 && *otz > 0 && *otz < 0x800) {
            *(volatile u16 *)(p + 8) = UH(q8C, 0) - ex;
            *(volatile u16 *)(p + 0xA) = UH(q8C, 2) - ey;
            *(volatile u16 *)(p + 0x10) = UH(p90, 0) - dx;
            *(volatile u16 *)(p + 0x12) = UH(p90, 2) - dy;
            W(p, 0x18) = *q8C;
            W(p, 0x20) = *p90;
            *(u16 *)(p + 0x2C) = UH(q8C, 0) + ex;
            *(u16 *)(p + 0x2E) = UH(q8C, 2) + ey;
            *(u16 *)(p + 0x34) = UH(p90, 0) + dx;
            *(u16 *)(p + 0x36) = UH(p90, 2) + dy;
            W(p, 0x3C) = *q8C;
            W(p, 0x44) = *p90;
            W(p, 0x30) = 0;
            W(p, 0x28) = 0;
            W(p, 0xC) = 0;
            W(p, 4) = 0;
            do {
                W(p, 0x14) = W(p, 0x38) = uvs[0];
            } while (0);
            do {
                W(p, 0x1C) = W(p, 0x40) = uvs[1];
            } while (0);
            do {
                p[0x2B] = p[7] = 0x3A;
            } while (0);
            e = g_RenderOrderingTables + *otz;
            do {
                W(p, 0) = *e | 0x08000000;
            } while (0);
            *e = (u32)p;
            e = g_RenderOrderingTables + *otz;
            do {
                W(p, 0x24) = *e | 0x08000000;
            } while (0);
            *e = (u32)(p + 0x24);
            do {
                __asm__ volatile("");
                p += 0x48;
                SetDrawMode(p, 0, 1, 0x75, 0);
            } while (0);
            { s32 z = *otz; e_f = g_RenderOrderingTables + z; }
            W(p, 0) = *e_f | 0x02000000;
            *e_f = (u32)p;
            p += 0xC;
            __asm__("" : "+r"(p));
        }
        ex = dx;
        ey = dy;
        widths++;
        uvs++;
        pp += 2;
        *r8C = *p90;
        *p84 = *p88;
        i++;
    } while (i < count);
    __asm__("" : : "r"(otz));
    __asm__("" : : "r"(otz));
    __asm__("" : : "r"(otz));
    __asm__("" : : "r"(otz));
    __asm__("" : : "r"(otz));
    __asm__("" : : "r"(otz));
    g_UiPrimitiveCursor_u8Ptr = p;
}

#define gte_ldfcdir(r0, r1, r2) __asm__ volatile("ctc2	%0, $21;" "ctc2	%1, $22;" "ctc2	%2, $23" : : "r"(r0), "r"(r1), "r"(r2))
#define gte_ldv0(r0) __asm__ volatile("lwc2	$0, 0( %0 );" "lwc2	$1, 4( %0 )" : : "r"(r0))
extern s32 D_80126B08[];
extern u8 D_80126968_u8Array[];
#define GX0(V, A, J) { s32 b_ = (J) * 16; s32 t_ = ((rcos(A) * ((J) * 2 - 1)) >> 12) - 8; V = b_ + t_; } (void)0
#define GX1(V, A, J) { s32 b_ = (J) * 16 + 16; s32 t_ = ((rcos(A) * ((J) * 2 + 1)) >> 12) - 8; V = b_ + t_; } (void)0
#define GY0(V, A, K) { s32 b_ = (K) * 16; s32 t_ = ((rsin(A) * ((K) * 2 - 1)) >> 12) - 8; V = b_ + t_; } (void)0
#define GY1(V, A, K) { s32 b_ = (K) * 16 + 16; s32 t_ = ((rsin(A) * ((K) * 2 + 1)) >> 12) - 8; V = b_ + t_; } (void)0

/* Load-bearing forms (AGENTS.md "Round 72 forms", "Round 78 forms"): the two do-while(0) wraps (sched barriers)
 * with the kn assignment between them; the empty asm naming y1 twice (local-alloc priority); the empty asm naming kn (kn
 * stays alive while the loop test reads k, so the dependence of the test on the k store that sched1 records is
 * still there in sched2: the k store comes before the slti); one comma statement from the py1 product to the four
 * divisions in a statement expression (the division temporaries are numbered before the py1 product, which breaks
 * the global-alloc tie t2 / t3; all four inside, so the block notes stay out of the magic constant life). */
void func_80111E1C(u8 *a)
{
    u8 *p = g_UiPrimitiveCursor_u8Ptr;
    u8 *s = a + 0x50;
    s32 *otz = &D_1F800080_s32;
    s32 *p84 = &D_1F800084_s32;
    s32 *p8C = &D_1F80008C;
    s32 t, uo, vo;
    s32 i, k, kn; s32 tp;
    s32 n0, n1, n2, n3;
    s32 c;
    s32 a00, a01, a10, a11;
    s32 x0, x1, x2, x3, y0, y1, y2, y3;
    u32 *e;
    s32 pad[8];
    s32 uq0, uq1, vq0, vq1;
    s32 px0, px1, px2, px3, py0, py1, py2;

    t = (s16)UH(s, 4) >> 1;
    uo = (t & 3) << 6;
    vo = (t & 0xC) << 4;
    f_SetEffectProjectionTransform(6);
    gte_ldv0(D_80126968_u8Array);
    if (f_ProjectEffectPointToScreenAndDepth(H(a, 0x32)) != 0) {
        return;
    }
    gte_ldfcdir(0, 0, 0);
    { s32 m = (D_1F800084_s32 * H(s, 2)) >> 8;
    D_1F800090_s32 = H(a, 0x50);
    D_1F800084_s32 = D_1F800088 = m; }
    i = 0;
    a = (u8 *)D_80126B08;
    for (; i < 0x31; i++, a += 4) {
        if (i & 1) { s32 r = rand() >> 9; { s32 v = W(a, 0) + 0x44; W(a, 0) = v + r; } }
        else { s32 r = rand() >> 9; { s32 v = W(a, 0) - 0x44; W(a, 0) = v - r; } }
    }
    c = (0x1000 - H(s, 0)) >> 5;
    for (i = -3; i < 4; i++) {
        k = -3;
        do {
            n0 = (k + 3) * 7 + 3;
            a00 = D_80126B08[n0 + i];
            n1 = (k + 3) * 7 + 4;
            a01 = D_80126B08[n1 + i];
            n2 = (k + 4) * 7 + 3;
            a10 = D_80126B08[n2 + i];
            n3 = (k + 4) * 7 + 4;
            a11 = D_80126B08[n3 + i];
            GX0(x0, a00, i);
            GX0(x2, a10, i);
            GX1(x1, a01, i);
            GX1(x3, a11, i);
            GY0(y0, a00, k);
            GY0(y1, a01, k);
            GY1(y2, a10, k);
            GY1(y3, a11, k);
            px0 = (x0 * *p84) >> 16;
            px1 = (x1 * *p84) >> 16;
            px2 = (x2 * *p84) >> 16;
            px3 = (x3 * *p84) >> 16;
            py0 = (y0 * *p84) >> 16;
            py1 = (y1 * *p84) >> 16,
            py2 = (y2 * *p84) >> 16,
            UH(p, 8) = UH(p8C, 0) + px0,
            UH(p, 0x14) = UH(p8C, 0) + px1,
            UH(p, 0x20) = UH(p8C, 0) + px2,
            UH(p, 0x2C) = UH(p8C, 0) + px3,
            UH(p, 0xA) = UH(p8C, 2) + py0,
            UH(p, 0x16) = UH(p8C, 2) + py1,
            UH(p, 0x22) = UH(p8C, 2) + py2,
            UH(p, 0x2E) = UH(p8C, 2) + ((y3 * *p84) >> 16),
            ({
                uq0 = ((i + 3) * 64) / 7;
                uq1 = ((i + 3) * 64 + 64) / 7 - 1;
                vq0 = ((k + 3) * 64) / 7;
                vq1 = ((k + 3) * 64 + 64) / 7 - 1;
            });
            p[0xC] = p[0x24] = uq0;
            p[0x18] = p[0x30] = uq1;
            p[0xD] = p[0x19] = vq0;
            p[0x25] = p[0x31] = vq1;
            p[0x2A] = c;
            tp = 0x2E;
            do {
            p[0x29] = c;
            __asm__("" : : "r"(y1), "r"(y1));
            p[4] = p[5] = p[6] = p[0x10] = p[0x11] = p[0x12] = p[0x1C] = p[0x1D] = p[0x1E] = p[0x28] = c;
            UH(p, 0x1A) = tp;
            UH(p, 0xE) = 0x3FFE;
            p[7] = 0x3E;
            p[0xC] += uo;
            p[0x18] += uo;
            p[0x24] += uo;
            p[0x30] += uo;
            p[0xD] += vo;
            p[0x19] += vo;
            p[0x25] += vo;
            p[0x31] += vo;
            } while (0);
            kn = k + 1;
            do {
            __asm__("" : : "r"(kn));
            e = g_RenderOrderingTables + *otz;
            W(p, 0) = *e | 0x0C000000;
            *e = (u32)p;
            } while (0);
            p += 0x34;
            k++;
        } while (k < 4);
    }
    g_UiPrimitiveCursor_u8Ptr = p;
    func_80111964(D_80126968_u8Array, 0x20, D_80126A68, D_80126AE8);
}

void func_801125A8(u8 *a)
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
extern s32 D_1F800084[];
extern s32 D_1F800090[];
extern u8 D_8011DBC0[];
extern u8 D_8011DB78[];
extern u8 D_8011DC50[];
void func_801127D4(u8 *a)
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
        func_8002847C(D_8011DBC0, D_8011DC50[b[5] >> 1], 0);
        func_8002847C(D_8011DB78, D_8011DC50[b[6] >> 1], 0);
    }
}

typedef struct { u8 *v[6]; } PtrTab6;
typedef struct { u8 b[8][4]; } ByteTab8;
extern PtrTab6 D_801091E8;
extern ByteTab8 D_80109200;
extern u8 D_8011DB54[];
void func_801128E8(u8 *a)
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
    p = D_801091E8;
    t = D_80109200;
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
        f_DrawPackedGouraudQuadStream(D_8011DB54, e[3], 0, 0);
    }
}

extern S8 D_80126BD8[];
void func_80112A94(u8 *a)
{
    u8 *t = D_1F80024C_u8Ptr;
    s32 i;
    H(a, 0x2C) = H(t, 0x2E);
    H(a, 0x2E) = H(t, 0x32);
    H(a, 0x30) = H(t, 0x36);
    switch (a[4]) {
    case 0:
        for (i = 0; i < 0x20; i++) {
            D_80126BD8[i].a = H(a, 0x2C);
            D_80126BD8[i].b = H(a, 0x2E);
            D_80126BD8[i].c = H(a, 0x30);
            D_80126BD8[i].d = 0;
        }
        a[4] = 1;
        a[5] = 0;
    case 1:
        if (D_1F800250 == 0) {
            a[4] = 2;
        }
        for (i = 0x1F; i > 0; i--) {
            D_80126BD8[i].a = D_80126BD8[i - 1].a;
            D_80126BD8[i].b = D_80126BD8[i - 1].b;
            D_80126BD8[i].c = D_80126BD8[i - 1].c;
            D_80126BD8[i].d = D_80126BD8[i - 1].d;
        }
        D_80126BD8[0].a = H(a, 0x2C);
        D_80126BD8[0].b = H(a, 0x2E);
        D_80126BD8[0].c = H(a, 0x30);
        D_80126BD8[0].d = 1;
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

extern s32 D_801268C8[];
extern u8 D_80126948[];
void func_80112C38(u8 *a)
{
    s32 i;
    s32 c, g, b;
    for (i = 0; i < 0x20; i++) {
        c = ((0x20 - i) * a[5]) / 32 + 1;
        g = c - (c >> 4);
        b = c - (c >> 3);
        if (D_80126BD8[i].d == 0) {
            D_801268C8[i] = 0;
            if (i != 0) {
                D_801268C8[i - 1] = 0;
            }
            if (i != 0x1F) {
                D_801268C8[i + 1] = 0;
            }
            break;
        }
        if (i < 2) {
            D_801268C8[i] = 0;
            D_80126948[i] = 0x10;
        } else {
            D_801268C8[i] = (b << 16) | (g << 8) | c;
            D_80126948[i] = 0x21 - i;
        }
    }
    func_80029664(D_80126BD8, i, D_801268C8, D_80126948);
}

extern u8 D_8011DC64[];
typedef struct { u8 pad[0x48]; s16 r[3]; } RotAct;
void func_80112D50(u8 *a)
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
            *(u8 **)(a + 0x34) = D_8011DC64;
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
AreaPolyFT4 *func_80112EE4(AreaPolyFT4 *p, s32 x, s32 y, s32 w, s32 h, s16 c, s16 cy) {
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

extern void *g_UiPrimitiveCursor;
#define UH(p, o) (*(u16 *)((u8 *)(p) + (o)))
extern u8 *D_8011DC98[];
#define gte_ldv0(r0) __asm__ volatile("lwc2	$0, 0( %0 );" "lwc2	$1, 4( %0 )" : : "r"(r0))
void func_80113020(u8 *a)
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
        pp = func_80112EE4(pp, (s16)ax, (s16)ay, 12, 12, (s16)(acc + 0x30), 6);
        ax = ((dx * 3) >> 3) + sxy.x;
        ay = ((dy * 3) >> 3) + sxy.y;
        pp = func_80112EE4(pp, (s16)ax, (s16)ay, 0x20, 0x20, (s16)(acc + 0x30), 6);
        ax = ((dx * 3) >> 1) + sxy.x;
        ay = ((dy * 3) >> 1) + sxy.y;
        pp = func_80112EE4(pp, (s16)ax, (s16)ay, 0x30, 0x30, (s16)(acc + 0x28), 7);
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
                f_DrawProjectedSpriteDefinitionStream(D_8011DC98, D_8011DC98[-1]);
            }
        }
    }
}

extern s32 D_8011C6F0;
void func_8011353C(u8 *a)
{
    s16 w[4];
    u8 *t = *(u8 **)(a + 0x78);

    if (t == 0) {
        return;
    }
    f_SetEffectProjectionTransform(6);
    w[0] = U(a, 0x2E);
    w[1] = U(a, 0x32);
    w[2] = U(a, 0x36);
    gte_ldv0(w);
    if (f_ProjectEffectPointToScreenAndDepth(-0x14) == 0) {
        volatile s32 *p = &D_8011C6F0;
        volatile s32 *q = D_1F800084;
        register s32 v __asm__("$6");
        s32 k;
        u8 *h;

        /* sched1 keeps the a0 copy after the two address highs only as a birthing set whose source lives on */
        __asm__("" : "=r"(h) : "0"(t));
        __asm__("" : : "r"(t));
        v = *q;
        k = *p;
        *(volatile s32 *)D_1F800090 = 0;
        D_1F800088 = v;
        f_DrawProjectedSpriteDefinitionStream(h, k);
    }
}

#define P(p, o) (*(u8 **)((u8 *)(p) + (o)))
extern s32 f_TestEffectVisibility();
void func_801135E0(u8 *a) {
    s32 r;
    switch (a[4]) {
    case 0:
        a[4] = 1;
        a[7] = 0;
        W(a, 0x34) = W(a, 0x38);
        a[6] = (rand() >> 10) + 0x12;
    case 1:
        a[7] += rand() >> 9;
        r = f_TestEffectVisibility(a);
        if ((s8)a[7] < 0) {
            a[7] += 0x80;
            break;
        }
        if ((W(a, 0x34) = W(a, 0x38)) == 0) {
            a[4] = 2;
            break;
        }
        if ((s16)r == 0) {
            f_ResolveEffectEightByteStreamPayload(a);
        }
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void func_801136D8(u8 *a)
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
u32 *func_80113788(u32 *f, u32 *ot, s32 n)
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
u32 *func_80113A54(u32 *f, u32 *ot, s32 n)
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
void func_80113DB4(PartList *a)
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
        r = func_80113788(e + 1, ot, v & 0xFF);
        v >>= 16;
        func_80113A54(r, ot, v & 0xFF);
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
u32 *func_80113EB4(u32 *f, u32 *ot, s32 n)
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
u32 *func_80114158(u32 *f, u32 *ot, s32 n)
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

void func_8011448C(u32 *p, void *b)
{
    u32 lo = *p;
    u32 packed;

    packed = lo;
    lo = packed & 0xFFFF;
    p += 4;
    func_80114158(func_80113EB4(p, b, lo), b, packed >> 16);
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
void func_801144D4(u8 *a)
{
    T2Pt32 v0, v1, v2;
    T2CamD0 *c = &g_Camera_T2CamD0;
    s32 ang, r, dx, dz;
    u16 t;

    D_800A3F90 = 0x5000;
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
    func_8011478C(a, &v0, &v1, &v2);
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
void func_8011478C(u8 *g, T2Pt32 *p0, T2Pt32 *p1, T2Pt32 *p2)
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
void func_80114CCC(u8 *a)
{
    u16 *p = g_FileTableEntry8;
    u16 t;

    *(u16 **)(a + 0xC) = p;
    *(u16 *)(a + 8) = p[0];
    t = p[1];
    a[7] = 0;
    *(u16 *)(a + 0xA) = t;
}

extern s8 g_ScriptedInteractionMode[];
extern s8 g_TombaY[];
void func_80114CF8(void *arg0) {
    u8 temp_v1;

    temp_v1 = M2C_FIELD(arg0, u8 *, 4);
    switch (temp_v1) {                              /* irregular */
    case 0:
        if (f_InitializeSinglePartActorModel(arg0, 0xC, 1) == 0) {
            M2C_FIELD(arg0, s16 *, 0x80) = 0x20;
            M2C_FIELD(arg0, s16 *, 0x82) = 0x40;
            M2C_FIELD(arg0, s8 *, 0) = 1;
            M2C_FIELD(arg0, s16 *, 0x84) = 0;
            M2C_FIELD(arg0, s16 *, 0x86) = 0x87C;
            M2C_FIELD(arg0, u8 *, 4) = (u8) (M2C_FIELD(arg0, u8 *, 4) + 1);
            f_UpdateActorUnscaledModelTransforms(arg0);
            return;
        }
    case 2:
        return;
    case 1:
        if (*((u8 *)g_ScriptedInteractionMode) != 0) {
            f_TestAndQueueActorForRender(arg0);
            return;
        }
        f_TestAndQueueActorForRenderWithYOffset(arg0, (s16) (*((u16 *)g_TombaY) - M2C_FIELD(arg0, u16 *, 0x32)));
        return;
    case 3:
        f_DestroyActor(arg0);
        break;
    }
}

#define M(a) (*(u8 **)((a) + 0xC0))
void func_80114E00(u8 *a)
{
    s32 d = 0;

    switch (a[4]) {
    case 0:
        if (f_InitializeSinglePartActorModel(a, 0xC, 3) != 0) {
            break;
        }
        H(a, 0x80) = 0x17F;
        H(a, 0x82) = 0x2FE;
        a[0] = 1;
        H(a, 0x84) = 0x50;
        H(a, 0x86) = 0xAA;
        a[0x2B] = 0;
        a[0x29] = 0;
        H(a, 0x60) = 0;
        H(a, 0x96) = 0;
        a[0xBF] = 0;
        a[0x46] = 0;
        a[4]++;
        break;
    case 1:
        a[1] = 1;
        f_QueueClass4ActorForRender(a);
        if (H(a, 0x44) != 0) {
            d = H(a, 0x44) >> 8;
            if (H(a, 0x44) < -0x20) {
                H(a, 0x44) += 0x20;
            } else if (H(a, 0x44) > 0x20) {
                H(a, 0x44) -= 0x20;
            } else {
                H(a, 0x44) = 0;
            }
        }
        if (a[0x29] != 0) {
            d += H(a, 0x60) * 48 / H(a, 0x80);
            d >>= 2;
        }
        if (d != 0) {
            H(M(a), 0xC) += d;
            if (d > 0) {
                if (H(M(a), 0xC) >= 0x200) {
                    H(M(a), 0xC) = 0x1FF;
                }
                if (a[0x46] != 1) {
                    a[0xBF] = 0;
                    a[0x46] = 1;
                }
            } else {
                if (H(M(a), 0xC) < -0x1FF) {
                    H(M(a), 0xC) = -0x1FF;
                }
                if (a[0x46] != 0xFF) {
                    a[0xBF] = 0;
                    a[0x46] = 0xFF;
                }
            }
            if (a[0xBF] == 0) {
                a[0xBF] = 1;
            }
        } else {
            a[0xBF] = 0;
        }
        f_UpdateActorUnscaledModelTransforms(a);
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

#define M(a) (*(u8 **)((a) + 0xC0))
void func_80115048(u8 *a)
{
    u8 *pl;

    switch (a[4]) {
    case 0:
        if (f_InitializeSinglePartActorModel(a, 0xC, 2) != 0) {
            break;
        }
        H(a, 0x80) = 0x1E;
        H(a, 0x82) = 0x3C;
        H(a, 0x84) = 0x32;
        H(a, 0x86) = 0x64;
        H(a, 0x60) = 0xA6;
        a[0] = 1;
        a[0x29] = 0;
        H(a, 0x56) = 0x800;
        a[4]++;
        H(M(a), 0xA) = 0x800;
        break;
    case 1:
        if (f_TestAndQueueActorForRender(a) == 0) {
            break;
        }
        if (a[0x29] != 0) {
            pl = g_Tomba;
            if (!(pl[0x147] & 1)) {
                H(M(a), 0) = -(rsin(H(pl, 0x58)) << 3) >> 12;
                H(M(a), 2) = (u32)rcos(H(pl, 0x58)) >> 9;
            } else {
                H(M(a), 0) = -(rsin(-H(pl, 0x58)) << 3) >> 12;
                H(M(a), 2) = (u32)rcos(-H(pl, 0x58)) >> 9;
            }
            H(M(a), 8) = ratan2(H(M(a), 2), H(a, 0x60));
            H(M(a), 0xA) = -ratan2(H(M(a), 0), H(a, 0x60));
            H(M(a), 0xA) -= 0x800;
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

void func_80115228(void *arg0) {
    u8 temp_v1;

    temp_v1 = M2C_FIELD(arg0, u8 *, 4);
    switch (temp_v1) {                              /* irregular */
    case 0:
        if (f_InitializeSinglePartActorModel(arg0, 0xC, 0) == 0) {
            M2C_FIELD(arg0, s16 *, 0x80) = 0x8C;
            M2C_FIELD(arg0, s16 *, 0x82) = 0x118;
            M2C_FIELD(arg0, s16 *, 0x84) = 0xCB;
            M2C_FIELD(arg0, s8 *, 0) = 1;
            M2C_FIELD(arg0, s16 *, 0x86) = 0x190;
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

extern s16 D_80125A3C[];
/* Copies indexed source vertices into the capture model's triangle-deformation buffer using the fixed A0C
 * vertex map. */
void f_CopyEvilPigCaptureDeformationVertices(u16 *a, s16 *v)
{
    s32 i;
    s32 n = a[0];
    s16 *t;
    s16 *s;
    s16 *d = (s16 *)a;
    if (n == 0) return;
    t = D_80125A3C;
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

extern u8 *D_8011EC6C[];
extern u8 *D_8011FA00[];
extern u8 *D_80121504[];
extern u8 *D_80124548[];
extern u8 *D_801258E4[];
extern u8 *D_80125A24[];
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
        f_CopyEvilPigCaptureDeformationVertices(EP_MODEL(a), D_8011EC6C[EP_FRAME(a)]);
        if (++EP_FRAME(a) >= 8) {
            EP_FRAME(a) = 7;
            return 1;
        }
        break;
    case 2:
        f_CopyEvilPigCaptureDeformationVertices(EP_MODEL(a), D_8011FA00[EP_FRAME(a)]);
        if (++EP_FRAME(a) >= 7) {
            EP_FRAME(a) = 0;
            a[7] = 0;
            return 1;
        }
        break;
    case 3:
        f_CopyEvilPigCaptureDeformationVertices(EP_MODEL(a), D_80121504[EP_FRAME(a)]);
        if (++EP_FRAME(a) >= 6) {
            EP_FRAME(a) = 5;
            return 1;
        }
        break;
    case 4:
        f_CopyEvilPigCaptureDeformationVertices(EP_MODEL(a), D_80121504[EP_FRAME(a)]);
        if (++EP_FRAME(a) >= 14) {
            EP_FRAME(a) = 13;
            return 1;
        }
        break;
    case 5:
        f_CopyEvilPigCaptureDeformationVertices(EP_MODEL(a), D_80125A24[EP_FRAME(a)]);
        if (++EP_FRAME(a) >= 6) {
            EP_FRAME(a) = 5;
            return 1;
        }
        break;
    case 6:
    case 7:
    case 8:
        f_CopyEvilPigCaptureDeformationVertices(EP_MODEL(a), D_80124548[EP_FRAME(a)]);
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
        f_CopyEvilPigCaptureDeformationVertices(EP_MODEL(a), D_801258E4[EP_FRAME(a)]);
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
extern u8 D_80125DA8[];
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
        f_InitializeActorScript(a, 0, D_80125DA8);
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
extern u8 D_801259FC[];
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
        if (f_InitializeMultiPartActorModel(a, 5, g_FileTable[g_EvilPigRobeModelResourcesByArea[g_GameState.area - 10]], D_801259FC) == 0) {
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
extern u8 D_80125F34[];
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
            g_ScriptedInteractionMode_u8 = 2;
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
                g_ScriptedInteractionMode_u8 = 1;
                f_InitializeActorScript(a, 0, D_80125F34);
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
extern u16 g_Tomba_yInt;
static inline void f6a38_circle(u8 *a)
{
    H(a, 0x2E) = ((rcos(H(a, 0x76)) * 1200) >> 12) + 0x1600;
    H(a, 0x36) = 0x12C0 - ((rsin(H(a, 0x76)) * 1200) >> 12);
}
/* Main A0C capture-controller lifecycle. Initializes the model and camera focus, dispatches approach and
 * defeat phases, renders when visible, and publishes its position. */
void f_UpdateEvilPigCaptureControllerActor(u8 *a)
{
    switch (a[4]) {
    case 0:
        switch (a[5]) {
        case 0:
            if (f_InitializeSinglePartActorModel(a, 0xC, 5) != 0) {
                break;
            }
            a[0] = 1;
            a[0x29] = 0;
            H(a, 0x76) = 0x400;
            H(a, 0x80) = 0x190;
            H(a, 0x82) = 0x320;
            H(a, 0x84) = 0x64;
            H(a, 0x86) = 0xC8;
            H(a, 0x7A) = 0x1600;
            H(a, 0x7C) = -0xFA0;
            H(a, 0x7E) = 0x12C0;
            H(a, 0x60) = 0;
            H(a, 0x62) = 0x400;
            H(a, 0x64) = 0;
            H(a, 0x54) = 0;
            H(a, 0x58) = 0;
            H(a, 0x74) = 0;
            H(a, 0x78) = 0x320;
            H(a, 0x40) = 0;
            D_1F800248 = a;
            H(a, 0x2E) = ((rcos(MEMBER_AT(s16, a, 0x76)) * 1200) >> 12) + 0x1600;
            H(a, 0x36) = 0x12C0 - ((rsin(H(a, 0x76)) * 1200) >> 12);
            if (D_800BFA1A & 4) {
                a[4]++;
            } else {
                a[5]++;
                H(a, 0x32) -= 0x7D0;
            }
            H(a, 0x56) = H(a, 0x62);
            break;
        case 1:
            f_SetCameraFocusPosition(a + 0x2C);
            if (f_TestAndQueueActorForRender(a) != 0) {
                f_UpdateActorUnscaledModelTransforms(a);
            }
            break;
        case 2:
            H(a, 0x32) += 0x10;
            if (H(a, 0x7C) < H(a, 0x32)) {
                H(a, 0x32) = H(a, 0x7C);
                f_RestorePreviousCameraMode();
                f_UpdateCameraFollowTomba();
                a[5]++;
            } else {
                f_SetCameraFocusPosition(a + 0x2C);
            }
            if (f_TestAndQueueActorForRender(a) != 0) {
                f_UpdateActorUnscaledModelTransforms(a);
            }
            break;
        case 3:
            if (g_ScriptedInteractionMode_u8 == 0) {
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
            f6a38_circle(a);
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
                s16 t = g_Tomba_yInt + 0x12C;
                s16 d = t - H(a, 0x7C);
                if ((u16)(d + 0x20) > 0x40) {
                    s16 m = __builtin_abs(d);
                    s16 n;
                    if (m > 0x200) {
                        m = 0x200;
                    }
                    if (d < 0) n = -m; else n = m;
                    H(a, 0x7C) += n >> 4;
                } else {
                    H(a, 0x7C) = t;
                }
            }
            break;
        case 1:
            if (D_800BF841 == 0) {
                f6a38_circle(a);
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
s32 func_80116FAC(u8 *p)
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

extern s16 D_80125F8C[];
extern s16 D_800E8046;
s32 func_8011703C(u8 *p)
{
    s16 y;

    switch (p[0x78]) {
    case 0:
        p[0x78]++;
        *(s32 *)(p + 0x38) = f_SpawnTransientEffectAtFixedPosition(D_80125F8C[g_GameState.area - 10], p + 0x2C, -0x32);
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

s32 func_801170E8(void *arg0) {
    M2C_FIELD(M2C_FIELD(arg0, void **, 0x38), s8 *, 4) = 2;
    f_PlaySoundEffect(0x37, 0x16, 0);
    return 1;
}

void func_8011711C(void *arg0) {
    M2C_FIELD(arg0, s16 *, 0x2E) = (s16) (((s32) (rcos(M2C_FIELD(arg0, s16 *, 0x76)) * 0x4B0) >> 0xC) + 0x1600);
    M2C_FIELD(arg0, s16 *, 0x36) = (s16) (0x12C0 - ((s32) (rsin(M2C_FIELD(arg0, s16 *, 0x76)) * 0x4B0) >> 0xC));
}

extern Range D_801267C8[];
extern Range D_801267E0[];
extern Range D_80126800[];
extern Range D_80126838[];
extern u8 *g_AreaVoiceDiscBaseSector;
void func_80117194(s16 kind, s16 idx)
{
    Range *t;
    s32 n, base;
    u8 *p;
    switch (kind) {
    case 0:
        t = D_801267C8;
        n = 3;
        base = 0;
        break;
    case 1:
        t = D_801267E0;
        n = 0x1E;
        base = 0x1C5;
        break;
    case 2:
        t = D_80126800;
        n = 0x1F;
        base = 0x1C8;
        break;
    case 3:
        t = D_80126838;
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
extern M2C_UNK D_801261E0;
void func_8011727C(void) {
    f_OpenSequencedMusicSlot(0xA, &D_801261E0, 0x10, g_ResidentMusicVabId);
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
} T787C;

extern u8 D_8011C13C[];
extern u8 D_801270BC[];
extern u8 D_1F80025A;
void func_80117788(u8 *a);
s32 func_8011787C(T787C *a);
s32 func_80117B84(u8 *a);
void func_801172B0(u8 *a)
{
    u8 *g;
    s32 k;
    s32 t;
    s32 f;

    switch (a[4]) {
    case 0:
        g = (u8 *)g_FileTable;
        if (f_InitializeMultiPartActorModel(a, 7, *(s32 *)(g + 0x58), D_8011C13C) != 0) {
            break;
        }
        t = *(s32 *)(g + 0x5C);
        f = a[4] + 1;
        H(a, 0x80) = 0x50;
        H(a, 0x82) = 0xA0;
        H(a, 0x84) = 0x64;
        H(a, 0x86) = 0xC8;
        a[0x2B] = 0;
        a[0x29] = 0;
        H(a, 0x54) = 0;
        H(a, 0x58) = 0;
        *(s32 *)(a + 0x3C) = t;
        a[4] = f;
        f_StartActorSkeletalAnimation(a, D_801270BC, 0, t);
        f_ResolveActorAreaPlanePosition(a);
        f_ApplyAreaPlaneDirectionToActor(a);
        {
            u16 v = g_GroundYaw;
            a[0xBE] = 0;
            *(u16 *)(a + 0x60) = v;
            *(u16 *)(a + 0x56) = v;
        }
        if (func_80117B84(a) != 0) {
            *(u16 *)(a + 0x56) = (g_GroundYaw + 0x800) & 0xFFF;
            a[0xBE] ^= 1;
        }
        H(a, 0x6E) = -1;
        H(a, 0x40) = 0xF;
        H(a, 0x52) = 0;
        H(a, 0x4E) = 0;
        H(a, 0x42) = 3;
        break;
    case 1:
        switch (a[5]) {
        case 0:
            if (--H(a, 0x40) > 0) {
                return;
            }
            a[0] = 1;
            a[5]++;
        case 1:
            f_TestAndQueueActorForRender(a);
            k = f_AdvanceActorSkeletalAnimation(a);
            f = D_1F800259;
            H(a, 0x6A) = k;
            if (f != 0) {
                a[0] = 2;
                a[4] = 2;
                a[5] = 0;
                a[6] = 0;
            } else if (g_UsingItem == 0 && g_ScriptedInteractionMode_u8 == 0) {
                switch (a[6]) {
                case 0:
                    if (--H(a, 0x40) <= 0) {
                        if (func_80117B84(a) != 0) {
                            H(a, 0x6E) = 0;
                            a[6]++;
                        } else {
                            a[6] = 2;
                            H(a, 0x40) = 0x7F;
                            func_80117788(a);
                        }
                    }
                    func_8011796C(a);
                    break;
                case 1:
                    if (func_8011787C(a) != 0) {
                        H(a, 0x40) = 0x7F;
                        a[6]++;
                        func_80117788(a);
                    }
                    func_8011796C(a);
                    break;
                case 2:
                    if (--H(a, 0x40) == 0) {
                        if (--H(a, 0x42) <= 0) {
                            a[0] = 2;
                            a[4] = 2;
                            a[5] = 0;
                        } else {
                            H(a, 0x40) = 0xF;
                        }
                        a[6] = 0;
                    }
                    *(s32 *)(a + 0x30) += H(a, 0x4A) << 8;
                    *(s32 *)(a + 0x2C) += H(a, 0x48) * H(a, 0x44);
                    *(s32 *)(a + 0x34) += H(a, 0x4C) * H(a, 0x44);
                    func_8011796C(a);
                    break;
                }
            }
            break;
        }
        H(a, 0x52) += 0x40;
        a[0x2B] = 0;
        a[0x29] = 0;
        H(a, 0x4E) += 0x18;
        if (a[1] != 0) {
            f_UpdateActorScaledOffsetModelTransforms(a);
        }
        break;
    case 2:
        f_TestAndQueueActorForRender(a);
        H(a, 0x6A) = f_AdvanceActorSkeletalAnimation(a);
        if (a[5] == 1) {
            if (a[6] == 0) {
                H(a, 0x84) = 0x3C;
                H(a, 0x86) = 0xA0;
                f_StartActorSkeletalAnimationBlend(a, D_801270BC, 3, 4);
                a[6]++;
            }
        } else {
            switch (a[6]) {
            case 0:
                H(a, 0x40) = 0xA;
                a[0] = 2;
                a[6]++;
                if (a[1] != 0) {
                    f_PlaySoundEffect(0x8B, 0, 0);
                    f_SpawnTransientEffectAtFixedPosition(0xD00, a + 0x2C, -0xA);
                } else {
                    a[4] = 3;
                }
            case 1:
                if (--H(a, 0x40) < 0) {
                    a[4] = 3;
                }
                break;
            }
        }
        if (a[1] != 0) {
            f_UpdateActorScaledOffsetModelTransforms(a);
        }
        break;
    case 3:
        D_1F80025A--;
        f_DestroyActor(a);
        break;
    }
}

void func_80117788(u8 *a)
{
    s16 dx, dz, dy;
    s16 ang;
    s16 v;
    dx = g_TombaX_u16 - *(u16 *)(a + 0x2E);
    dz = g_TombaZ_u16 - *(u16 *)(a + 0x36);
    dy = g_TombaY_u16 - *(u16 *)(a + 0x32);
    ang = ratan2(dy, (s16)SquareRoot0(dx * dx + dz * dz)) + 0x400;
    *(s16 *)(a + 0x4A) = -rcos(ang);
    v = rsin(ang);
    if (a[0xBE] != 0) {
        *(s16 *)(a + 0x44) = -v;
    } else {
        *(s16 *)(a + 0x44) = v;
    }
    f_StartActorSkeletalAnimationBlend(a, D_801270BC, 1, 4);
}

s32 func_8011787C(T787C *a)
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

extern u8 D_1F800258;
void func_8011796C(u8 *a) {
    s32 s;
    W(a, 0x30) += rsin(H(a, 0x52)) << 6;
    s = rcos(H(a, 0x4E)) >> 3;
    W(a, 0x2C) += H(a, 0x48) * s;
    W(a, 0x34) += H(a, 0x4C) * s;
    f_ResolveActorAreaPlanePosition(a);
    D_1F800258 = 0;
    f_ResolveActorFacingTerrainContact(a, 0x6C, 0);
    if (D_1F800258 == 0) {
        f_ResolveActorFacingTerrainContact(a, 0x6C, 0x64);
        if (D_1F800258 == 0) {
            f_ResolveActorFacingTerrainContact(a, 0x6C, -0x78);
        }
    }
    if (func_800493E8(a, 0x64, -0x8C) == 0) {
        func_800493E8(a, -0x64, -0x8C);
    }
    if (f_ProbeActorTerrainAlongFacing(a, 0x64, 0x78) == 0) {
        f_ProbeActorTerrainAlongFacing(a, -0x64, 0x78);
    }
    f_ApplyAreaPlaneDirectionToActor(a);
    UH(a, 0x60) = g_GroundYaw;
    if (H(a, 0x6E) == -1) {
        if (a[0xBE] == 0) {
            UH(a, 0x56) = g_GroundYaw;
        } else {
            UH(a, 0x56) = g_GroundYaw + 0x800;
        }
    }
}

void func_801172B0();
s32 func_80117AC8(u8 *a)
{
    u8 *n;

    if (D_1F80025A < 4) {
        __asm__ volatile("" : : : "$4"); /* retail copies a0 from s0 again here */
        n = f_AllocateActor(a, 3, 2, 0x40);
        if (n != 0) {
            goto body;
        }
    }
    return 0;
body:
    *(void **)(n + 0x1C) = func_801172B0;
    U(n, 0x2E) = U(a, 0x2E);
    U(n, 0x32) = U(a, 0x32);
    U(n, 0x36) = U(a, 0x36);
    n[0x2A] = a[0x2A];
    f_SpawnTransientEffectAtFixedPosition(0xD00, n + 0x2C, -0xA);
    f_PlaySoundEffect(0x8B, 0, 0);
    D_1F80025A++;
    return 1;
}

s32 func_80117B84(u8 *a) {
    u16 z = g_TombaZ_u16;
    u16 x = g_TombaX_u16;
    return f_TestWrappedAngleSide((s16)-ratan2((s16)(z - *(u16 *)(a + 0x36)), (s16)(x - *(u16 *)(a + 0x2E))), *(s16 *)(a + 0x56), 0) != 0;
}

typedef struct { s16 a, b; } P4;
extern P4 D_801268B0[];
extern u8 D_8011C6F4[];
void func_8011353C();
void func_80117BF4(u8 *a) {
    s16 *q;
    s32 k;
    s32 r;
    s16 dx, dz;
    s32 t;

    q = (s16 *)(a + 0x60);
    r = rand();
    a[0xB] = 0x16;
    a[0xD] = 1;
    a[0] = 1;
    a[0x29] = 0;
    a[0x5F] = 0;
    a[0x2B] = 0;
    a[0xBF] = 0;
    W(a, 0x7C) = (s32)func_8011353C;
    W(a, 0x78) = (s32)D_8011C6F4;
    H(a, 0x54) = 0;
    H(a, 0x56) = 0;
    H(a, 0x58) = 0;
    H(a, 0x80) = 0x3C;
    H(a, 0x82) = 0x78;
    H(a, 0x84) = 0x3C;
    H(a, 0x86) = 0x78;
    H(a, 0x50) = 0;
    H(a, 0x60) = 0;
    a[0x5E] = a[3];
    q[2] = 0x12C;
    q[1] = 0;
    k = (r * 6) >> 15;
    if (f_ResolveActorAreaPlanePosition(a) == -1) {
        a[4] = 3;
    } else {
        a[4] = 1;
    }
    if (a[3] != 0) {
        dx = g_TombaX_u16 - UH(a, 0x2E);
        dz = g_TombaZ_u16 - UH(a, 0x36);
        r = SquareRoot0(dx * dx + dz * dz);
        H(a, 0x50) = -0x1D5;
        if (a[0xBE] != 0) {
            H(a, 0x4E) = (-(s16)r * 18) / 30;
        } else {
            H(a, 0x4E) = ((s16)r * 18) / 30;
        }
    } else {
        if (a[0xBE] == 0) {
            H(a, 0x4E) = D_801268B0[k].a;
        } else {
            H(a, 0x4E) = -D_801268B0[k].a;
        }
        H(a, 0x50) = D_801268B0[k].b;
    }
}

extern s16 g_GroundFlags;
/* func_801181CC, inlined */
static inline void inl_801181CC(void *arg0) {
    s16 temp_s1;
    s32 temp_lo;
    s32 temp_s2;

    temp_s1 = M2C_FIELD(arg0, s16 *, 0x60);
    temp_s2 = rcos(temp_s1) * M2C_FIELD(arg0, s16 *, 0x4E);
    temp_lo = -rsin(temp_s1) * M2C_FIELD(arg0, s16 *, 0x4E);
    M2C_FIELD(arg0, s32 *, 0x30) = (s32) (M2C_FIELD(arg0, s32 *, 0x30) + (M2C_FIELD(arg0, s16 *, 0x50) << 0xC));
    M2C_FIELD(arg0, s16 *, 0x50) = (s16) ((u16) M2C_FIELD(arg0, s16 *, 0x50) + 0x2D);
    M2C_FIELD(arg0, s32 *, 0x2C) = (s32) (M2C_FIELD(arg0, s32 *, 0x2C) + temp_s2);
    M2C_FIELD(arg0, s32 *, 0x34) = (s32) (M2C_FIELD(arg0, s32 *, 0x34) + temp_lo);
}
static inline void inl_ricochet_move(u8 *a)
{
    u16 t;

    inl_801181CC(a);
    f_ResolveActorAreaPlanePosition(a);
    f_ApplyAreaPlaneDirectionToActor(a);
    t = g_GroundYaw;
    *(s16 *)(a + 0x60) = t;
    *(u16 *)(a + 0x56) = t;
    if (a[0x29] == 0) {
        a[0x29] = f_ClassifyActorDirectionalTerrainAlongFacing(a, 0, 0);
        if (a[0x29] != 0 && (g_GroundFlags & 0x8000)) {
            a[0x5E] = 1;
        }
    }
}
/* Updates a Ghost Pig projectile through gravity and area-plane terrain, emits D00/D02 effects, optionally
 * chains up to four secondary actors, and retires on impact or capture teardown. */
void f_UpdateGhostEvilPigRicochetProjectile(u8 *a)
{
    u8 *p;

    switch (a[4]) {
    case 0:
        func_80117BF4(a);
        break;
    case 1:
        if (D_1F800259 != 0) {
            a[0] = 2;
            a[4] = 2;
            a[0x5E] = 1;
        } else if (g_UsingItem == 0) {
            switch (a[5]) {
            case 0:
                inl_ricochet_move(a);
                if (*(volatile u8 *)(a + 0x29) == 0) {
                    if (*(s16 *)(a + 0x50) > 0x80) {
                        if (a[0x5E] != 0 || D_1F80025A >= 4) {
                            a[0x5E] = 1;
                            a[5]++;
                        } else {
                            goto hit;
                        }
                    }
                } else {
                    goto hit;
                }
                break;
            case 1:
                inl_ricochet_move(a);
                if (*(volatile u8 *)(a + 0x29) != 0) {
                hit:
                    a[0] = 2;
                    a[4] = 2;
                }
                break;
            }
            *(s16 *)(a + 0x58) += 0x111;
        }
        f_TestAndQueueActorForRender(a);
        break;
    case 2:
        if (a[0x5E] == 0 && D_1F80025A < 4) {
            func_80117AC8(a);
        }
        f_SpawnTransientEffectAtFixedPosition(0xD02, a + 0x2C, -0x14);
        a[4]++;
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

u8 func_80118168(u8 *a)
{
    if (a[0x29] == 0) {
        a[0x29] = f_ClassifyActorDirectionalTerrainAlongFacing(a, 0, 0);
        if (a[0x29] != 0 && (g_GroundFlags & 0x8000)) {
            a[0x5E] = 1;
        }
    }
    return a[0x29];
}

void func_801181CC(void *arg0) {
    s16 temp_s1;
    s32 temp_lo;
    s32 temp_s2;

    temp_s1 = M2C_FIELD(arg0, s16 *, 0x60);
    temp_s2 = rcos(temp_s1) * M2C_FIELD(arg0, s16 *, 0x4E);
    temp_lo = -rsin(temp_s1) * M2C_FIELD(arg0, s16 *, 0x4E);
    M2C_FIELD(arg0, s32 *, 0x30) = (s32) (M2C_FIELD(arg0, s32 *, 0x30) + (M2C_FIELD(arg0, s16 *, 0x50) << 0xC));
    M2C_FIELD(arg0, s16 *, 0x50) = (s16) ((u16) M2C_FIELD(arg0, s16 *, 0x50) + 0x2D);
    M2C_FIELD(arg0, s32 *, 0x2C) = (s32) (M2C_FIELD(arg0, s32 *, 0x2C) + temp_s2);
    M2C_FIELD(arg0, s32 *, 0x34) = (s32) (M2C_FIELD(arg0, s32 *, 0x34) + temp_lo);
}

extern SVec g_ScratchVectorB;
void f_UpdateGhostEvilPigRicochetProjectile(u8 *a);
/* Allocates a Ghost Pig ricochet projectile at the combat actor's model part, copies plane and side state,
 * and selects its mode-specific trajectory behavior. */
u8 *f_SpawnGhostEvilPigRicochetProjectile(u8 *a, s32 k)
{
    u8 *p = f_AllocateActorRecordByType(1, 2, 0);
    SVec *v;
    SVec *w;

    if (p == NULL) {
        return NULL;
    }
    v = &g_ScratchVectorA;
    *(void **)(p + 0x1C) = f_UpdateGhostEvilPigRicochetProjectile;
    p[2] = 0x58;
    w = &g_ScratchVectorB;
    p[3] = k;
    g_ScratchVectorA.x = 0x32;
    v->y = 0;
    v->z = 0;
    ApplyMatrixSV(*(u8 **)(a + 0x100) + 0x18, v, w);
    *(u16 *)(p + 0x2E) = *(u16 *)(*(u8 **)(a + 0x100) + 0x2C) + g_ScratchVectorB.x;
    *(u16 *)(p + 0x32) = *(u16 *)(*(u8 **)(a + 0x100) + 0x30) + w->y;
    *(u16 *)(p + 0x36) = *(u16 *)(*(u8 **)(a + 0x100) + 0x34) + w->z;
    p[0x2A] = a[0x2A];
    p[0xBE] = a[0xBE];
    return p;
}

void func_8011836C(u8 *a)
{
    s32 dx, dy, dz, s, c;
    {
        s16 *p0 = &g_TombaX;
        s16 *p1 = &g_TombaY_s16_2;
        s16 *p2 = &g_TombaZ;
        dx = *p0 - H(a, 0x2E);
        dy = *p1 - H(a, 0x32);
        dz = *p2 - H(a, 0x36);
    }
    s = rcos(-H(a, 0x56));
    c = rsin(-H(a, 0x56));

    H(a, 0x64) = f_StepWrappedAngleToward((s16)ratan2(dy, (s * dx + c * dz) >> 12), H(a, 0x64), 0x40);
    H(a, 0x44) += 0xE0;
    if (H(a, 0x44) > 0x1800) {
        H(a, 0x44) = 0x1800;
    }
}

extern u16 g_ButtonsPressedThisFrame;
static inline void gpga_move(u8 *a)
{
    s16 s, y;
    s32 c;

    s = (rcos(H(a, 0x64)) * H(a, 0x44)) >> 12;
    c = rsin(H(a, 0x64));
    y = (c * H(a, 0x44)) >> 12;
    W(a, 0x2C) += H(a, 0x48) * s;
    W(a, 0x34) += H(a, 0x4C) * s;
    W(a, 0x30) += y << 8;

    f_ResolveActorAreaPlanePosition(a);
    f_ApplyAreaPlaneDirectionToActor(a);
}
/* Updates the Ghost Pig homing grasp: follows terrain toward Tomba, applies damage, latches to Tomba, tracks
 * repeated button input for escape, and retires its linked D01 effect. */
void f_UpdateGhostEvilPigGraspActor(u8 *a)
{
    u8 *t = g_Tomba;
    s16 m;
    s8 *g;
    s16 lo;
    s16 lo_f;

    switch (a[4]) {
    case 0:
        a[0xB] = 0xFF;
        a[0xD] = 1;
        a[0x29] = 0;
        a[0x5F] = 0;
        a[0x2B] = 0;
        a[0x5E] = 0;
        a[0xBF] = 0;
        H(a, 0x62) = 300;
        H(a, 0x42) = 0;
        if (f_ResolveActorAreaPlanePosition(a) == 0) {
            a[4] = 3;
            break;
        }
        a[4] = 1;
        f_ApplyAreaPlaneDirectionToActor(a);
        {
            u16 v = g_GroundYaw;
            H(a, 0x44) = 0x100;
            U(a, 0x60) = v;
            U(a, 0x56) = v;
        }
        if (a[0xBE] != 0) {
            H(a, 0x64) = 0x800;
        } else {
            H(a, 0x64) = 0;
        }
        H(a, 0x80) = 0x50;
        H(a, 0x82) = 0xA0;
        H(a, 0x84) = 0x50;
        H(a, 0x86) = 0xA0;
        W(a, 0x10) = f_SpawnTransientEffect(0xD01, 0);
        if (W(a, 0x10) != 0) {
            W(W(a, 0x10), 0x10) = (s32)a;
        }
        break;
    case 1:
        if (D_1F800259 != 0) {
            goto out;
        }
        g = g_SceneState;
        if (g[5] != 0) {
            goto out;
        }
        if (((u8 *)g)[1] != 0) {
            goto done;
        }
        if (--H(a, 0x62) == 0) {
            a[0] = 2;
            a[4] = 2;
            break;
        }
        switch (a[5]) {
        case 0:
            H(a, 0x44) += 0xE0;
            if (H(a, 0x44) > 0x1000) {
                H(a, 0x44) = 0x1000;
                a[0] = 1;
                a[5]++;
            }
            gpga_move(a);
            {
                u16 v = g_GroundYaw;
                U(a, 0x60) = v;
                U(a, 0x56) = v;
            }
            break;
        case 1:
            gpga_move(a);
            {
                u16 v = g_GroundYaw;
                U(a, 0x60) = v;
                U(a, 0x56) = v;
            }
            func_8011836C(a);
            if (a[0x2B] != 0) {
                a[5] = 2;
                H(a, 0x40) = 0x96;
            }
            break;
        case 2:
            if (f_ApproachFixedPosition3D(a + 0x2C, t + 0x2C, 0) != 0) {
                a[5]++;
            }
            if (t[0x164] == 0 && __builtin_abs(H(t, 0x44)) > 0x1400) {
                H(t, 0x44) = H(t, 0x44) >> 1;
            }
            if (--H(a, 0x40) == 0) {
                H(a, 0x40) = 0x96;
                t[0x2B] = U(t, 0x56) >> 4;
                f_TryApplyTombaActorDamage(t, a, 1, 1);
            }
            H(a, 0x42)++;
            lo = H(a, 0x42) & 0xFF;
            if (lo >= 0x80) {
                lo = 0x80;
            }
            {
                s16 n;
                m = H(a, 0x42) & ~0xFF;
                n = m | lo;
                MEMBER_AT(s16, a, 0x42) = n;
                if (g_ButtonsPressedThisFrame & 0xF0) {
                    if ((n & 0xFF) < 0xA) {
                        H(a, 0x42) = (n + 0x100) & ~0xFF;
                    if (H(a, 0x42) >= 0x500) {
                    out:
                        a[0] = 2;
                        a[4] = 2;
                    }
                } else {
                    H(a, 0x42) = 0;
                }
            }
            }
            break;
        case 3:
            if (--H(a, 0x40) == 0) {
                H(a, 0x40) = 0x96;
                t[0x2B] = U(t, 0x56) >> 4;
                f_TryApplyTombaActorDamage(t, a, 1, 1);
            }
            if (t[0x164] == 0) {
                H(t, 0x44) = H(t, 0x44) >> 1;
            }
            {
                u16 px = g_TombaX_u16;
                u16 py = g_TombaY_u16;
                u16 pz = g_TombaZ_u16;
                U(a, 0x2E) = px;
                U(a, 0x32) = py;
                U(a, 0x36) = pz;
            }
            H(a, 0x42)++;
            lo_f = H(a, 0x42) & 0xFF;
            if (lo_f >= 0x80) {
                lo_f = 0x80;
            }
            {
                s16 n;
                m = H(a, 0x42) & ~0xFF;
                n = m | lo_f;
                MEMBER_AT(s16, a, 0x42) = n;
                if (g_ButtonsPressedThisFrame & 0xF0) {
                    if ((n & 0xFF) < 0xA) {
                        H(a, 0x42) = (n + 0x100) & ~0xFF;
                    if (H(a, 0x42) >= 0x500) {
                        a[0] = 2;
                        a[4] = 2;
                    }
                } else {
                    H(a, 0x42) = 0;
                }
            }
            }
            break;
        }
    done:
        f_TestAndQueueActorForRender(a);
        break;
    case 2:
        if (W(a, 0x10) != 0) {
            ((u8 *)W(a, 0x10))[4] = 2;
        }
        a[4] = 3;
        break;
    case 3:
        D_1F80025B--;
        f_DestroyActor(a);
        break;
    }
}

void f_UpdateGhostEvilPigGraspActor(u8 *a);
/* Allocates the Ghost Pig grasp actor at model part 0xC4, copies its plane and side state, and increments the
 * active-grasp counter used by attack selection. */
u8 *f_SpawnGhostEvilPigGraspActor(u8 *a)
{
    u8 *p = f_AllocateActorRecordByType(1, 2, 0);
    SVec *v;
    SVec *w;

    if (p == NULL) {
        return NULL;
    }
    v = &g_ScratchVectorA;
    w = &g_ScratchVectorB;
    *(void **)(p + 0x1C) = f_UpdateGhostEvilPigGraspActor;
    p[2] = 0xD1;
    p[3] = 0;
    g_ScratchVectorA.x = 0xC8;
    v->y = 0;
    v->z = 0;
    {
        u8 *m = *(u8 **)(a + 0xC4);
        D_1F80025B++;
        ApplyMatrixSV(m + 0x18, v, w);
    }
    *(u16 *)(p + 0x2E) = *(u16 *)(*(u8 **)(a + 0xC4) + 0x2C) + g_ScratchVectorB.x;
    *(u16 *)(p + 0x32) = *(u16 *)(*(u8 **)(a + 0xC4) + 0x30) + w->y;
    *(u16 *)(p + 0x36) = *(u16 *)(*(u8 **)(a + 0xC4) + 0x34) + w->z;
    p[0x2A] = a[0x2A];
    p[0xBE] = a[0xBE];
    return p;
}

void func_80118B54(u8 *a)
{
    u8 *e;
    u16 t;
    a[0xB] = 0xFF;
    a[0xD] = 1;
    a[0x29] = 0;
    a[0x5F] = 0;
    a[0x2B] = 0;
    a[0x5E] = 0;
    a[0xBF] = 0;
    *(s16 *)(a + 0x62) = 0x12C;
    *(s16 *)(a + 0x42) = 0;
    if (f_ResolveActorAreaPlanePosition() == 0) {
        a[4] = 3;
        return;
    }
    a[4] = 1;
    f_ApplyAreaPlaneDirectionToActor(a);
    t = g_GroundYaw;
    *(s16 *)(a + 0x44) = 0x100;
    *(u16 *)(a + 0x60) = t;
    *(u16 *)(a + 0x56) = t;
    if (a[0xBE] != 0) {
        *(s16 *)(a + 0x64) = 0x800;
    } else {
        *(s16 *)(a + 0x64) = 0;
    }
    *(s16 *)(a + 0x80) = 0x50;
    *(s16 *)(a + 0x82) = 0xA0;
    *(s16 *)(a + 0x84) = 0x50;
    *(s16 *)(a + 0x86) = 0xA0;
    e = f_SpawnTransientEffect(0xD01, 0);
    *(u8 **)(a + 0x10) = e;
    if (e != NULL) {
        *(u8 **)(e + 0x10) = a;
    }
}
