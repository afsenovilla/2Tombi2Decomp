#include "common.h"
#include "game.h"
#include "m2c.h"
#include "gte.h"
#include "psyq/gtemac.h"

extern u8 D_1F800246_u8;
#define H(p, o) (*(s16 *)((u8 *)(p) + (o)))

void func_801092BC(u8 *a, u8 *b)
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
void func_801093F4(u8 *a, u8 *b)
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

extern s32 rsin();
extern s32 rcos();
extern void f_ApplyTombaSupportedContactState();
extern u8 D_1F800253;
#define UH(p, o) (*(u16 *)((u8 *)(p) + (o)))
void func_80109630(u8 *a, u8 *b, u8 *c)
{
    volatile s32 off[2];
    s32 dx, dy;
    s32 s, cs;
    s16 as, ac;
    s32 mode;
    s16 v;
    s32 t, t2, ts, tc, lim, r;

    if (a[0x2A] != 1) {
        return;
    }
    if ((u16)(UH(a, 0x36) - UH(c, 0x34) + 0x258) > 0x258) {
        return;
    }
    t = UH(a, 0x2E) - UH(c, 0x2C);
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
        if (ay - 0x40 < cy - off[0]) {
            s32 k = off[0] + 0x40;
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
            H(a, 0x48) = rcos(H(c, 0xC)) >> 4;
            H(a, 0x4C) = 0;
            H(a, 0x4A) = rsin(H(c, 0xC)) >> 4;
            H(a, 0x142) = UH(c, 0xC);
            b[0x29] = 1;
        } else {
            s32 k = off[0] - 0x40;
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
        s32 cx = H(c, 0x2C);
        s32 ax = H(a, 0x2E);
        u16 ucx = UH(c, 0x2C);
        if (cx + off[1] < ax) {
            s32 k = off[1] + 0x60;
            u16 ug = UH(a, 0x82);
            u16 uh = UH(a, 0x80);
            s32 k2;
            if (cx + k < ax - (H(a, 0x82) - H(a, 0x80))) {
                return;
            }
            k2 = off[1] + 0x60;
            H(a, 0x2E) = ucx + k2 + (ug - uh);
        } else {
            s32 k = off[1] - 0x60;
            u16 uh = UH(a, 0x80);
            s32 k2;
            if (cx + k > ax + H(a, 0x80)) {
                return;
            }
            k2 = off[1] - 0x60;
            H(a, 0x2E) = ucx + k2 - uh;
        }
    }
}

extern u8 g_Tomba_zone;
extern u8 g_ActorLoopCount_u8;
extern u8 D_80118274[];
void func_80109ACC(u8 *a, u8 *b, u8 *c)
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

    if (g_Tomba_zone != 1) {
        return;
    }
    if ((u16)(UH(a, 0x36) - UH(c, 0x34) + 0x258) > 0x258) {
        return;
    }
    d = UH(a, 0x2E);
    v = UH(c, 0x2C);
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
            s32 cy, py, r, e, uf;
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
            e = py - (cy - q) + 0x40;
            g = r + e;
            uf = (u16)g;
            g = UH(a, 0x86);
            if ((s16)g + 0x80 < uf) {
                return;
            }
            if (a[0x5F] == 0x10) {
                if ((s16)py > (s16)cy - (s16)q) {
                    H(a, 0x32) = cy - (q - 0x40) + (g - r);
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
            e = UH(a, 0x2E) - (UH(c, 0x2C) - q) + 0x40;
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
                    e = g - r + 0x40;
                    H(a, 0x32) = cy + e;
                    flag = 1;
                }
            }
        }
        break;
    case 3:
        {
            s32 e;
            e = UH(a, 0x2E) - UH(c, 0x2C) + 0x40;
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
        v = D_80118274[a[0x46] & 7];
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
        f_ApplyActiveColliderImpactResponse(a, b, c, 0x1200);
    } else {
        f_ApplyActiveColliderImpactResponse(a, b, c, 0);
    }
    g_ActorLoopCount_u8 = 0;
}

extern u8 *D_1F800080_u8Ptr;
extern u8 *D_1F800084_u8Ptr;
s32 func_80109F7C(u8 *a, u8 *b, u8 *c)
{
    volatile u16 w[3];
    s32 dx, dy;
    s32 s, cs;
    s16 as, ac;
    s16 mode;
    s32 t, t2, ts, tc, lim, r;

    if (a[0x2A] != 1) {
        goto ret0;
    }
    if ((u16)(UH(a, 0x150) - UH(c, 0x34) + 0x258) > 0x258) {
        return 0;
    }
    t = UH(a, 0x14C) - UH(c, 0x2C);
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
            w[1] = -dx;
        } else {
            w[1] = dx;
        }
        if ((s16)w[1] > (s16)as) {
            return 0;
        }
        w[2] = ((s16)dx * (s16)cs) / (s16)s;
        break;
    case 1:
        if ((s16)dy < 0) {
            w[1] = -dy;
        } else {
            w[1] = dy;
        }
        if ((s16)w[1] > (s16)ac) {
            return 0;
        }
        w[0] = ((s16)dy * (s16)s) / -(s16)cs;
        break;
    case 2:
        if ((s16)dx < 0) {
            w[1] = -dx;
        } else {
            w[1] = dx;
        }
        if ((s16)w[1] > (s16)as) {
            return 0;
        }
        w[2] = 0;
        break;
    case 3:
        t = ts;
        t = tc;
        if ((s16)dy < 0) {
            w[1] = -dy;
        } else {
            w[1] = dy;
        }
        if ((s16)w[1] > (s16)ac) {
            return 0;
        }
        w[0] = 0;
        break;
    }
    if (mode & 1) {
        return 0;
    }
    ac = UH(a, 0x14E) - (UH(c, 0x30) - w[2]) + 0x40;
    if ((u16)ac > 0x80) {
        return 0;
    }
    w[1] = as - w[1];
    if (w[1] >= 0x55) {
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
    H(a, 0x156) = 0;
    if ((s16)dx > 0) {
        H(a, 0x152) = 0x1E - UH(b, 0x80);
    } else {
        H(a, 0x152) = UH(b, 0x80) - 0x1E;
    }
    D_1F800084_u8Ptr = c;
    D_1F800080_u8Ptr = b;
    a[0x164] = 8;
    g_ActorLoopCount_u8 = 0;
    return 1;
ret0:
    return 0;
}

#define W(p, o) (*(s32 *)((u8 *)(p) + (o)))
extern s32 f_TestActorCylinderOverlap();
extern s32 f_TestWrappedAngleSide();
void func_8010A3D0(u8 *a, u8 *b) {
    s32 x;
    s32 r;
    s32 n;
    s32 m, g;
    if (f_TestActorCylinderOverlap() == 0) {
        return;
    }
    x = (rcos(g_ContactAngle) * (H(a, 0x80) + H(b, 0x80))) >> 12;
    r = rsin(g_ContactAngle) * (H(a, 0x80) + H(b, 0x80));
    g = *(s16 *)&g_ContactAngle;
    H(a, 0x2E) = UH(b, 0x2E) + x;
    H(a, 0x36) = UH(b, 0x36) - (r >> 12);
    a[0x5F] = f_TestWrappedAngleSide(g, H(a, 0x140), 1) + 2;
    a[0x2B] = g_ContactAngle >> 4;
    f_TryApplyTombaActorDamage(a, b, 1, 0);
    if (b[0] != 1) {
        return;
    }
    b[4] = 1;
    b[6] = 0;
    if (b[0x5E] != 0 && --b[0x5E] != 0) {
        func_80117720(b);
        b[5] = 1;
        b[0] = 3;
    } else {
        b[4] = 2;
        b[5] = 0;
        b[0] = 2;
    }
    n = f_TestWrappedAngleSide((s16)(*(u16 *)&g_ContactAngle + 0x800), H(b, 0x60), 1);
    if (n == b[0xBE]) {
        b[0x2B] = 1;
        b[0x5F] = n + 2;
    } else {
        b[0x2B] = 0;
    }
}

extern u16 g_ContactAngle_u16;
void func_80117720(u8 *a);
void func_8010A550(u8 *a, u8 *b)
{
    if (!f_TestActorCylinderOverlap(a, b)) {
        return;
    }
    if (b[0] & 2) {
        f_ApplyActiveColliderImpactResponse(a, b, 0, 0);
        return;
    }
    f_ApplyActiveColliderBlockingResponse(a, b, 0, 0);
    b[4] = 1;
    b[6] = 0;
    if (a[0x5E] != 0 || a[2] != 2) {
        switch (b[5]) {
        case 0:
        case 4:
        case 5:
        case 6:
            if (b[0x5E] == 0) {
                goto dead;
            }
            b[0x5E]--;
            break;
        case 2:
        case 3:
        case 7:
        case 8:
        case 11:
            if (b[0x5E] == 0) {
                goto dead;
            }
            if (b[0x5E] >= 2) {
                b[0x5E] -= 2;
            } else {
                b[0x5E] = 0;
            }
            break;
        }
        if (b[0x5E] != 0) {
            func_80117720(b);
            b[5] = 1;
        } else {
        dead:
            b[4] = 2;
            b[5] = 0;
        }
        b[0] = 3;
    } else {
        b[5] = 1;
        b[0] = 1;
    }
    if (f_TestWrappedAngleSide((s16)(g_ContactAngle_u16 + 0x800), *(s16 *)(b + 0x60), 1) == b[0xBE]) {
        b[0x2B] = 1;
    } else {
        b[0x2B] = 0;
    }
}

void func_8010A6E0(u8 *a, u8 *b, u8 *c)
{
    volatile s32 q;
    s16 dx;
    s16 vx, vy;
    s16 t, ay;
    s32 d;
    s32 g, lim;
    s32 cy, py, ucy;

    if ((u16)(UH(a, 0x36) - UH(c, 0x34) + 0x258) > 0x258) {
        return;
    }
    d = UH(a, 0x2E) - UH(c, 0x2C);
    g = UH(b, 0x80);
    lim = H(b, 0x82);
    t = g + d;
    dx = d;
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
        q = (-dx * vy) / vx;
    }
    cy = H(c, 0x30);
    py = H(a, 0x32);
    ucy = UH(c, 0x30);
    if (py < cy + q) {
        s32 w, r, e, f, cmp;

        e = q - 0x40;
        f = cy + e;
        cmp = py + (H(a, 0x86) - H(a, 0x84)) < f;
        w = UH(a, 0x86);
        r = UH(a, 0x84);
        if (cmp) {
            return;
        }
        {
            s32 qq = q;
            a[0x29] = 1;
            H(a, 0x32) = ucy + (qq - 0x40) - (w - r);
        }
    } else {
        s32 r, cmp;

        cmp = cy + q < py - H(a, 0x84);
        r = UH(a, 0x84);
        if (cmp) {
            return;
        }
        {
            s32 qq = q;
            a[0x29] = 1;
            H(a, 0x32) = r + (ucy + qq);
        }
    }
}

#define W(p, o) (*(s32 *)((u8 *)(p) + (o)))
extern s8 g_SceneState[];
extern u8 D_1F800259;
extern s32 D_1F800090;
extern s32 D_1F800094;
extern u8 D_800BF848;
extern u8 D_800BFAD5;
extern u8 g_ScriptedInteractionMode;
void func_8010A93C(u8 *a, u8 *b)
{
    s8 *g = g_SceneState;
    s32 d;
    u16 w;
    u16 h;
    s32 v;
    u8 c;
    u16 x;
    s32 f;

    if (g[5] != 0 || D_1F800259 != 0 || ((u8 *)g)[1] != 0 || ((u8 *)g)[2] != 0 || (a[0] & 0xC)) {
        return;
    }
    w = U(b, 0x84);
    h = U(b, 0x86);
    if (U(a, 0x17E) & 0x40) {
        H(b, 0x84) = w + 0x190;
        H(b, 0x86) += 0x190;
    } else {
        H(b, 0x84) = w + 0xC8;
        H(b, 0x86) += 0xC8;
    }
    if (f_TestActorCylinderOverlap(a, b) != 0) {
        u8 *g2 = (u8 *)g_SceneState;
        g2[0x16] = 0;
        { s32 q = U(a, 0x84) + U(b, 0x84) + 0x12C; s32 r = U(b, 0x32) - U(a, 0x32); d = q - r; }
        if (D_1F800090 != 0) {
            g2[0x40] = *(u8 *)&D_1F800090;
        } else {
            g2[0x40] = 1;
            if (a[0x78] == 0) {
                f_PlaySoundEffect(0x25, 0, 0);
            }
        }
        { s32 t = H(a, 0x44) >> 2; f = D_1F800094; H(a, 0x44) -= t; }
        if (f != 0) {
            H(a, 0x50) = 0;
            H(a, 0x4A) = 0;
            W(a, 0x30) -= (s16)d << 12;
        } else {
            H(a, 0x4A) -= d * 2;
            v = H(a, 0x4A);
            if (v > 0x280) {
                H(a, 0x4A) = 0x280;
            } else if ((s16)d < 0x1F4) {
                if (v < -0x3E00) {
                    H(a, 0x4A) = -0x3E00;
                }
            } else if (v < -0x2800) {
                H(a, 0x4A) = -0x2800;
            }
            c = a[0x46];
            if ((u8)(c - 0x13) < 3 || c == 0xCA || c == 0xE5 || c == 0xE6) {
                if (D_1F800090 == 0 || a[0x145] != 1) {
                    f_SetTombaAnimationIfChanged(a, 0x12, 4);
                } else {
                    D_800BF848 = 4;
                }
            }
        }
        H(b, 0x64)++;
        if (H(b, 0x64) >= 0x3D && H(a, 0x16E) != 0 && g_ScriptedInteractionMode == 0 && !(a[0x177] & 2) && a[0x78] == 0
            && !(U(a, 0x17E) & 0x400)) {
            if (D_800BFAD5 == 0 && f_TryApplyTombaActorDamage(a, 0, 1, 1) != 0) {
                a[7] = 0;
            } else {
                a[7] = 1;
            }
            a[4] = 2;
            a[5] = 6;
            a[6] = 0;
            a[0] |= 0xC;
            b[0] = 2;
            H(b, 0x40) = 0;
        }
        b[0x5E] = 1;
        H(b, 0x84) = w;
        H(b, 0x86) = h;
    } else {
        H(b, 0x64) = 0;
    }
}

extern u8 **g_ActorListA;
extern u8 g_ActorListACount;
extern s16 g_ActorListBCount_s16;
extern u8 g_ActorListBCount;
extern u8 g_ActorLoopCount2;
extern u8 **g_ActorListB;
void func_8010ACA8(void)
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
                    case 8:
                        func_8010A6E0(e, o, *(u8 **)(o + 0xC0));
                        break;
                    case 0x18:
                        if (e[0] == 4 && func_800240FC(e) != 0) {
                            e[0x5E] = 1;
                            e[0] = 10;
                        }
                        break;
                    case 0x64:
                        if (e[2] == 0x66) {
                            func_801092BC(e, o);
                        }
                        break;
                    }
                }
            }
        }
    }
}

extern u8 *g_ActiveWorldActors;
void func_8010AE50(void)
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
                case 0x55:
                    break;
                case 0x4F:
                    func_8010A550(p, e);
                    break;
                case 0x66:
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

void func_8010B010(void)
{
    u8 *p;
    u8 **l;
    u8 *e;

    if (*(s16 *)&g_ActorListBCount == 0) {
        return;
    }
    for (p = g_ActiveWorldActors; p != NULL; p = *(u8 **)(p + 0x24)) {
        if (!(p[0] & 1) || p[0x2B] != 0) {
            continue;
        }
        l = g_ActorListB;
        g_ActorLoopCount_u8 = g_ActorListBCount;
        while (g_ActorLoopCount_u8 != 0) {
            e = *l;
            g_ActorLoopCount_u8--;
            l++;
            if (e[0] & 1) {
                switch (e[2]) {
                case 0x12:
                    f_ResolveActiveColliderActorContact(p, e, 0);
                case 8:
                    func_80109ACC(p, e, *(void **)(e + 0xC0));
                    break;
                }
            }
        }
    }
}

extern u8 g_Tomba[];
/* func_8010B680, inlined */
static inline void inl_8010B680(u8 *a)
{
    u8 **l = g_ActorListB;
    u8 *p;
    g_ActorLoopCount_u8 = g_ActorListBCount;
    while (g_ActorLoopCount_u8 != 0) {
        p = *l;
        g_ActorLoopCount_u8--;
        l++;
        if ((p[0] & 1) && p[2] == 8) {
            func_80109630(a, p, *(void **)(p + 0xC0));
        }
    }
}
static inline void inl_list13C_8010B128(u8 *a)
{
    u8 **l = g_ActorListA;
    u8 *p;
    g_ActorLoopCount_u8 = g_ActorListACount;
    while (g_ActorLoopCount_u8 != 0) {
        p = *l;
        g_ActorLoopCount_u8--;
        l++;
        if (p[0] & 1) {
            switch (p[2]) {
            case 0x4F:
                func_8010A3D0(a, p);
                break;
            case 0x55:
                func_8010A93C(a, p);
                break;
            case 0x66:
                func_801093F4(a, p);
                break;
            }
        }
    }
}
void func_8010B128(void)
{
    u8 *g = g_Tomba;
    u16 v;
    s32 m;

    f_PrepareTombaCollisionFrame(g);
    switch (g[0]) {
    case 0:
    case 6:
        break;
    case 2:
        if (*(u32 *)(g + 0x158) < 2) {
            inl_8010B680(g);
        }
        break;
    case 1:
    case 3:
    case 4:
    case 5:
    case 7:
    default:
        f_ResolveTombaClass5ActorContacts(g);
        inl_list13C_8010B128(g);
        if (*(u32 *)(g + 0x158) < 2) {
            inl_8010B680(g);
        }
        break;
    }
    func_8010AE50();
    func_8010B010();
    func_8010ACA8();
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
            } else if (m == 0x900) {
                g[0x2B] = (*(s16 *)(g + 0x56) + 0x800) >> 4;
                f_TryApplyTombaActorDamage(g, 0, 1, 1);
            }
        }
    }
}

void func_8010B444(u8 *a)
{
    u16 v;
    s32 m;
    if (g_SceneState[5] == 0) {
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
            } else if (m == 0x900) {
                a[0x2B] = (*(s16 *)(a + 0x56) + 0x800) >> 4;
                f_TryApplyTombaActorDamage(a, 0, 1, 1);
            }
        }
    }
}

void func_8010B4E4(u8 *a)
{
    u16 v;
    s32 m;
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
            } else if (m == 0x900) {
                a[0x2B] = (*(s16 *)(a + 0x56) + 0x800) >> 4;
                f_TryApplyTombaActorDamage(a, 0, 1, 1);
            }
        }
    }
}

void func_8010B590(u8 *a)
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
            case 0x4F:
                func_8010A3D0(a, e);
                break;
            case 0x55:
                func_8010A93C(a, e);
                break;
            case 0x66:
                func_801093F4(a, e);
                break;
            }
        }
    }
}

void func_8010B680(u8 *a)
{
    u8 **l = g_ActorListB;
    u8 *p;
    g_ActorLoopCount_u8 = g_ActorListBCount;
    while (g_ActorLoopCount_u8 != 0) {
        p = *l;
        g_ActorLoopCount_u8--;
        l++;
        if ((p[0] & 1) && p[2] == 8) {
            func_80109630(a, p, *(void **)(p + 0xC0));
        }
    }
}

s32 func_8010B734(void) {
    return 0;
}

#define S(p, o) (*(s16 *)((u8 *)(p) + (o)))
extern u16 g_ButtonsPressedThisFrame;
extern u8 D_800BF81E;
extern u16 g_DashButton;
extern u16 g_JumpButton;
extern u16 g_AttackButton;
void func_8010B73C(u8 *a) {
    s16 hh;
    s32 x;
    s32 v;
    s16 w;
    s32 t;
    s16 m;
    s32 n;
    s32 r;
    a[0x177] |= 2;
    switch (a[6]) {
    case 0:
        a[0] = 1;
        S(a, 0x40) = 0;
        U(a, 0x7E) = U(a, 0x58);
        a[6]++;
    case 1:
        t = U(a, 0x40) + 1;
        U(a, 0x40) = t;
        m = t & 0xFF;
        if (m >= 0x80) {
            m = 0x80;
        }
        hh = t & ~0xFF;
        U(a, 0x40) = hh | m;
        f_AdvanceTombaAlongMovementVector(a, 1);
        f_UpdateTombaMovementOrientation(a);
        U(a, 0x32) += 8;
        f_ResolveTombaGroundTerrainContact(a);
        x = S(a, 0x44);
        w = ((x < 0) ? -x : x) - 0xE0;
        if (w <= 0) {
            w = 0;
        }
        if (x >= 0) {
            S(a, 0x44) = w;
        } else {
            S(a, 0x44) = -w;
        }
        if (g_ButtonsPressedThisFrame & (g_DashButton | 0xF0 | g_JumpButton | g_AttackButton)) {
            r = rand();
            U(a, 0x58) = U(a, 0x7E) + ((r & 0x1F) - 0x10) * 4;
            n = U(a, 0x40);
            if ((n & 0xFF) < 0xA) {
                U(a, 0x40) = (n + 0x100) & ~0xFF;
                if (S(a, 0x40) >= 0x500) {
                    a[0] = 1;
                    a[0x177] &= 2;
                    f_ResetTombaControlState(a);
                    a[4] = 1;
                    a[5] = 0;
                    a[6] = 0;
                    a[7] = 0;
                }
            } else {
                S(a, 0x40) = 0;
            }
        } else {
            U(a, 0x58) = U(a, 0x7E);
        }
        f_UpdateTombaLostGroundSupportMotion(a, 1);
        if (a[0x29] != 0) {
            D_800BF81E = 1;
        }
        break;
    }
}

extern u8 g_UsingItem;
void func_80114608();
/* func_8010BDF4, inlined */
static inline void inl_8010BDF4(void *arg0) {
    s16 temp_a1;
    s16 temp_v0;
    s16 var_v0;
    s16 var_v1;

    temp_a1 = M2C_FIELD(arg0, s16 *, 0x44);
    var_v0 = temp_a1;
    if (temp_a1 < 0) {
        var_v0 = -var_v0;
    }
    temp_v0 = var_v0 - 0xE0;
    var_v1 = temp_v0;
    if ((temp_v0 << 0x10) <= 0) {
        var_v1 = 0;
    }
    if (temp_a1 >= 0) {
        M2C_FIELD(arg0, s16 *, 0x44) = var_v1;
        return;
    }
    M2C_FIELD(arg0, s16 *, 0x44) = (s16) -var_v1;
}
void func_8010B938(u8 *a)
{
    s8 k;
    u8 *e;
    s32 s;

    a[0x177] |= 2;
    f_AdvanceActorSkeletalAnimation();
    switch (a[6]) {
    case 0:
        if (a[7] == 0) {
            f_PlaySoundEffect(0x23, 0, 0);
            f_SpawnFlaggedTransientEffectAtFixedPosition(6, a + 0x2C, -0x50);
        }
        g_UsingItem = 0;
        a[7] = 0;
        a[0x61] = 0;
        a[0x146] = 0;
        *(s16 *)(a + 0x58) = 0;
        f_ClearTombaInteractionState(a);
        k = a[0x147] + 2;
        a[0x14A] = k;
        a[0x149] = k;
        f_SetTombaAnimationIfChanged(a, 2, 4);
        e = f_AllocateActorRecordByType(2, 3, 1);
        if (e != NULL) {
            *(void **)(e + 0x1C) = func_80114608;
            e[2] = 0;
            e[0x28] |= 0x80;
        }
        f_UpdateTombaModelOrientationFromFacing(a);
        s = a[0x145];
        if (s == 1) {
            a[6] = 1;
            break;
        }
        if (s == 2) {
            a[6] = s;
            break;
        }
        a[0x145] = 0;
        a[4] = 1;
        a[5] = 0x1A;
        a[6] = 0;
        a[7] = 0;
        break;
    case 1:
        inl_8010BDF4(a);
        f_AdvanceTombaAlongMovementVector(a, 1);
        f_UpdateTombaMovementOrientation(a);
        *(s16 *)(a + 0x4A) += 0x400;
        if (*(s16 *)(a + 0x4A) > 0) {
            a[0x145] = 2;
            a[6]++;
        }
        *(s32 *)(a + 0x30) += *(s16 *)(a + 0x4A) << 8;
        f_UpdateTombaModelOrientationFromFacing(a);
        break;
    case 2:
        inl_8010BDF4(a);
        f_AdvanceTombaAlongMovementVector(a, 1);
        f_UpdateTombaMovementOrientation(a);
        *(s16 *)(a + 0x4A) += 0x400;
        if (*(s16 *)(a + 0x4A) > 0x3E00) {
            *(s16 *)(a + 0x4A) = 0x3E00;
        }
        *(s32 *)(a + 0x30) += *(s16 *)(a + 0x4A) << 8;
        f_ResolveTombaGroundTerrainContact(a);
        if (a[0x29] != 0) {
            f_PlayTombaTerrainContactSound(a);
            f_UpdateTombaModelOrientationFromFacing(a);
            a[4] = 1;
            a[0x148] = 0;
            *(s16 *)(a + 0x50) = 0;
            a[0x145] = 0;
            a[5] = 0x1A;
            a[6] = 0;
            a[7] = 0;
        }
        break;
    }
}

extern u8 D_8011827C[];
static inline s32 inl_spawn(u8 *a, u8 *b)
{
    s16 pad[8];
    extern s16 g_GroundHeight;
    s16 v[8];

    if (((*(u16 *)(b + 0x6A) >> 8) & 0xF) == 10) {
        if (f_QueryActorTerrainSurface(a, *(s16 *)(a + 0x32))) {
            v[1] = *(u16 *)(a + 0x2E);
            v[3] = g_GroundHeight;
            v[5] = *(u16 *)(a + 0x36);
            f_SpawnTransientEffectAtFixedPosition(0xD, v, -0x32);
            return 1;
        }
        return 0;
    }
    return 0;
}
void func_8010BC10(u8 *a, u8 *b)
{
    s16 s;

    switch (a[5]) {
    case 0:
        s = (*(s16 *)(b + 0x44) < 0) ? -*(s16 *)(b + 0x44) : *(s16 *)(b + 0x44);
        if (b[0x145] == 0 && s < 0x800) {
            break;
        }
        if (inl_spawn(a, b)) {
            a[5] = 1;
            if (s > 0x3800) {
                s = 0x3800;
            }
            *(s16 *)(a + 0xE) = D_8011827C[s >> 11];
        }
        break;
    case 1:
        if (--*(s16 *)(a + 0xE) == 0) {
            a[5] = 0;
        }
        break;
    }
}

extern s8 g_ScriptedAudioMixBoost_s8Array[];
extern u8 D_800BFA1A;
void func_8010BD50(void *arg0) {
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
    if (!(D_800BFA1A & 2)) {
        f_BeginScriptedInteractionAudio(1, 5);
        f_StopVoicePlayback();
        M2C_FIELD(arg0, s8 *, 4) = 4;
    }
}

void func_8010BDF4(void *arg0) {
    s16 temp_a1;
    s16 temp_v0;
    s16 var_v0;
    s16 var_v1;

    temp_a1 = M2C_FIELD(arg0, s16 *, 0x44);
    var_v0 = temp_a1;
    if (temp_a1 < 0) {
        var_v0 = -var_v0;
    }
    temp_v0 = var_v0 - 0xE0;
    var_v1 = temp_v0;
    if ((temp_v0 << 0x10) <= 0) {
        var_v1 = 0;
    }
    if (temp_a1 >= 0) {
        M2C_FIELD(arg0, s16 *, 0x44) = var_v1;
        return;
    }
    M2C_FIELD(arg0, s16 *, 0x44) = (s16) -var_v1;
}

u8 *func_8010BE38(void) {
    u8 *p = f_AllocateActorRecordByType(2, 3, 1);
    if (p != NULL) {
    M2C_FIELD(p, void **, 0x1C) = func_80114608;
    p[2] = 0;
    p[0x28] |= 0x80;
    return p;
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
#define U(p, o) (*(u16 *)((u8 *)(p) + (o)))
#define W(p, o) (*(s32 *)((u8 *)(p) + (o)))
void func_8010BE80(u8 *a, u8 *b, s32 ang)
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
static inline void cam_inl(u8 *a)
{
    if ((u8)(g_Tomba_zone - 0xE) < 7) {
        g_CameraUp = 0;
        *(s16 *)&g_CameraDistance = -0x514;
        H(a, 0x26) = -0x100;
    } else {
        g_CameraUp = 2;
        *(s16 *)&g_CameraDistance = -0x79E;
        H(a, 0x26) = -0x320;
    }
}
void func_8010C0A4(u8 *a)
{
    u8 *g;

    switch (a[3]) {
    case 0:
        g_CameraUp = 2;
        H(a, 0x56) = 0;
        *(s16 *)&g_CameraDistance = -0x79E;
        H(a, 0x26) = -0x320;
        a[3]++;
        break;
    case 1:
        if (D_1F800246_u8 != 0) {
            a[0x64] |= 0x80;
            a[3]++;
            func_8010BE80(a, g_Tomba, 0);
            f_ApproachCameraPositionAndRebuildView(a, a + 0x38);
            break;
        }
        cam_inl(a);
        break;
    case 2:
        if (D_1F800246_u8 == 0) {
            H(a, 0x56) = 0;
            a[0x64] &= 0x7F;
            a[3]++;
            cam_inl(a);
            H(a, 0x26) = -0x320;
            f_UpdateCameraFollowTomba();
            H(a, 0x68) = 0xC;
            break;
        }
        if (D_1F800246_u8 == 1) {
            func_8010BE80(a, g_Tomba, 0);
        }
        f_ApproachCameraPositionAndRebuildView(a, a + 0x38);
        break;
    case 3:
        if (--H(a, 0x68) == 0) {
            g = (u8 *)g_SceneState;
            if (g[0x39] != 0) {
                g[1] = 0;
                g[0x39] = 0;
            }
            a[3] = 1;
        }
        cam_inl(a);
        break;
    }
}

void func_8010C300(void) {
}

void func_8010C308(void) {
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
/* Walks one sentinel-terminated A0B placement table, allocates each actor, and copies its position, mode, and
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

/* Initializes the Evil Pig battle scene actor, audio mix, and transient effect; handles interior-scene
 * handoff and child pruning; retires the controller during teardown. */
void f_UpdateEvilPigBattleSceneController(void *arg0) {
    u8 temp_v1;

    temp_v1 = M2C_FIELD(arg0, u8 *, 4);
    switch (temp_v1) {                              /* irregular */
    case 0:
        M2C_FIELD(arg0, u8 *, 4) = 1U;
        f_SpawnEvilPigBattleSceneActorsFromPlacementTable(arg0, 0U);
        f_SpawnTransientEffect(0xC05, 0);
        f_ConfigureSoundEffectVoicePartitions(1);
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

/* Moves the shared battle camera toward an offset behind the Evil Pig, with area-specific planar/3D behavior
 * and completion flags used by capture and attack presentations. */
void f_UpdateEvilPigBattleCameraTracking(u8 *a, u8 *b, s32 ang)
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
void func_8010C778(u8 *a)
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
/* Consumes the current area's 16-byte attack-selector stream, choosing its higher- or lower-health row from
 * the Pig's remaining-hit count, then initializes the selected attack state. */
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
extern SelPt D_8011A26C_SelPtArray[];
extern u8 D_1F80025C[];
extern u16 g_TombaX_u16_2;
extern u16 g_TombaY_u16;
extern u16 g_TombaZ_u16_2;
/* Scans 58 arena target points, filters them for the current area's planar or 3D geometry, retains the four
 * nearest candidates, and selects one according to the requested attack mode. */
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
        for (i = 0; i < 0x3A; i++) {
            if (fl) {
                if (g_Tomba_zone == 1) {
                    if (D_8011A26C_SelPtArray[i].f != 1) {
                        continue;
                    }
                } else if (D_8011A26C_SelPtArray[i].f == 1) {
                    continue;
                }
            }
            dx = g_TombaX_u16_2 - D_8011A26C_SelPtArray[i].x;
            dz = g_TombaZ_u16_2 - D_8011A26C_SelPtArray[i].z;
            d = SquareRoot0(dx * dx + dz * dz);
            dy = g_TombaY_u16 - 0x190;
            if (d < 0x640 && dy < D_8011A26C_SelPtArray[i].y) {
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
        for (i = 0; i < 0x3A; i++) {
            if (fl) {
                if (g_Tomba_zone == 1) {
                    if (D_8011A26C_SelPtArray[i].f != 1) {
                        continue;
                    }
                } else if (D_8011A26C_SelPtArray[i].f == 1) {
                    continue;
                }
            }
            dx = g_TombaX_u16_2 - D_8011A26C_SelPtArray[i].x;
            dy = g_TombaY_u16 - D_8011A26C_SelPtArray[i].y;
            dz = g_TombaZ_u16_2 - D_8011A26C_SelPtArray[i].z;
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
extern u8 D_800E7FC5;
extern ArenaPt D_8011A26C[];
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
            t = D_8011A26C; e = &t[k];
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
            t2 = D_8011A26C; e2 = &t2[k];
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
            t3 = D_8011A26C; e3 = &t3[k];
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
extern s32 D_8011A55C[];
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
            f_SpawnTransientEffect(D_8011A55C[g_GameState.area - 10], 0);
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
 * model scaling, control locks, special Water Pig pickup-mask handling, and transition into the capture
 * controller. */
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
                f_UpdateEvilPigBattleCameraTracking(g_CameraState_u8Array, a, H(a, 0x6A));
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
            f_UpdateEvilPigBattleCameraTracking(g_CameraState_u8Array, a, H(a, 0x6A));
            break;
        }
        case 3:
            a[1] = 2;
            H(a, 0xB8) = 0x1000;
            H(a, 0xBA) = 0x1000;
            H(a, 0xBC) = 0x1000;
            f_UpdateEvilPigBattleCameraTracking(g_CameraState_u8Array, a, H(a, 0x6A));
            break;
        case 4:
        case 6:
            if (a[6] == 6) {
                f_UpdateEvilPigBattleCameraTracking(g_CameraState_u8Array, a, H(a, 0x6A));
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

extern u8 g_TombaCutsceneControl;
extern u8 g_InteriorTransitionGate;
extern u8 D_801182BC[];
extern s16 D_801197E0[];
extern s32 g_EvilPigBagItemsByArea[];
void func_8010C778();
/* Runs the pre-fight Tomba presentation that raises the area-indexed Pig Bag, removes item 0x17..0x1C with
 * its native message, animates the bag actor, and advances the scripted battle camera. */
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
            *(void **)(e + 0x1C) = func_8010C778;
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
            f_SetCameraTransform(g_CameraState_u8Array, D_801182BC);
            t = &D_801197E0[H(a, 0x6A) * 3];
            U(a, 0x2E) = t[0];
            U(a, 0x32) = t[1];
            U(a, 0x36) = t[2];
            H(a, 0x6A)++;
            f_SetCameraMode(7);
        }
        break;
    }
}

extern u8 *g_CurrentScriptActor_s8Array;
s32 func_8010F43C(u8 *a)
{
    u16 v = *(u16 *)(a + 0x72);
    u16 spd = v & 0xFFFE;
    u8 *o;
    u8 *t;
    s32 ang;

    if (!(v & 1)) {
        o = a;
    } else {
        o = g_CurrentScriptActor_s8Array;
    }
    t = D_1F800248;
    switch (a[0x78]) {
    case 0:
        ang = ratan2(*(s16 *)(o + 0x36) - *(s16 *)(t + 0x36), *(s16 *)(t + 0x2E) - *(s16 *)(o + 0x2E)) & 0xFFF;
        *(s16 *)(a + 0x64) = ang;
        if (((ang - *(s16 *)(o + 0x56)) & 0xFFF) < (s16)spd || (s16)spd <= 0) {
            *(s16 *)(o + 0x56) = ang;
            return 1;
        }
        a[0x78]++;
        break;
    case 1:
        return f_StepActorYawTowardAngle(o, *(s16 *)(a + 0x64), (s16)spd);
    }
    return 0;
}

extern u8 D_1F80025A;
extern u8 *f_SpawnEvilPigBattleProjectile(u8 *a, s32 kind, s32 dir);
/* Runs the shared projectile-producing Evil Pig attack, including side selection, launch motion, terrain
 * response, projectile creation, and return to the attack router. */
void f_UpdateEvilPigProjectileAttack(u8 *a)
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
        if (D_1F80025A >= 2) {
            H(a, 0x40) = 1;
            a[6] = 3;
            break;
        }
        a[6]++;
    case 1:
        if (a[0xBE] == 0) {
            g = U(a, 0x60);
        } else {
            g = U(a, 0x60) + 0x800;
        }
        k1 = g & 0xFFF;
        H(a, 0x56) = f_StepWrappedAngleToward(k1, H(a, 0x56), 0x100);
        if (H(a, 0x56) == k1) {
            f_SetActorAnimationIfChanged(a, 0xC, 5);
            H(a, 0x44) = -0x2000;
            a[6]++;
        }
        break;
    case 2:
        if (a[0xBE] == 0) {
            k = U(a, 0x60) & 0xFFF;
        } else {
            k = (U(a, 0x60) + 0x800) & 0xFFF;
        }
        H(a, 0x44) += 0x80;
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
        if (a[0xBE] == 0) {
            g = U(a, 0x60);
        } else {
            g = U(a, 0x60) + 0x800;
        }
        H(a, 0x56) = f_StepWrappedAngleToward(g & 0xFFF, H(a, 0x56), 0x100);
        if (U(*(u8 **)(a + 0x38), 2) == 9) {
            a[6]++;
            f_PlaySoundEffect(0x86, 0, 0);
            f_SpawnEvilPigBattleProjectile(a, 0, a[0xBE]);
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
        if (H(a, 0x40) < 0xA && f_TestTombaOverlapsEvilPig(a) != 0) {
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
                a[6] = 0;
            } else {
                a[6] = 0;
            }
            H(a, 0x64) = 0;
        }
        break;
    }
}

/* Runs the Last Pig-specific projectile attack, spawning its distinct projectile actor at the animation
 * marker and returning to the shared attack router. */
void f_UpdateLastEvilPigProjectileAttack(u8 *a)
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
            H(a, 0x64) = 3;
            a[5] = 2;
            a[6] = 0;
            a[7] = 0;
            break;
        }
        a[6]++;
        break;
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
            f_SetActorAnimationIfChanged(a, 0xD, 5);
            a[6]++;
        }
        break;
    case 2:
        if (a[0x79] == 1) {
            a[6]++;
            f_PlaySoundEffect(0x8C, 0, 0);
            f_SpawnLastEvilPigBattleProjectile(a);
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
            a[5] = 0;
            a[6] = 0;
            H(a, 0x64) = 0;
        }
        break;
    }
}

extern u8 g_SceneState_u8Array[];
extern u8 g_FileTable_u8Array[];
extern u8 D_8011A634[];
extern u8 D_8011A574[];
extern u8 D_80124F20[];
extern u8 D_8002AB5C[];
void f_UpdateEvilPigShadowActor();
void f_UpdateEvilPigBattleIntroduction();
extern s32 D_1F800254;
static inline s32 set_pos(u8 *a, s16 *v)
{
    H(a, 0x2E) = v[0];
    H(a, 0x32) = v[1];
    H(a, 0x36) = v[2];
    return f_SpawnEvilPigBattleProjectile(a, 1, 0);
}
/* Main shared Evil Pig lifecycle. Initializes the multipart Pig and shadow, runs the first-fight introduction
 * when required, selects area/health-indexed attacks, dispatches six combat states, and hands hit/capture
 * behavior to the capture state machine. */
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
            if (f_InitializeMultiPartActorModel(a, 0x11, *(void **)(t + 0x48), D_8011A634) != 0) {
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
            if (D_800BFA1A & 2) {
                *(void **)(a + 0x7C) = D_80124F20;
                a[5]++;
                break;
            }
            a[0] = 8;
            a[0xBE] = 0;
            f_InitializeActorScript(a, D_80124F20, D_8011A574);
            a[0x7B] = 0;
            *(void **)(a + 0x1C) = f_UpdateEvilPigBattleIntroduction;
            a[5] = 0;
            f_SetActorAnimation(a, 0, 0);
            D_1F800254 = set_pos(a, D_801197E0);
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
                f_UpdateEvilPigProjectileAttack(a);
                break;
            case 6:
                f_UpdateLastEvilPigProjectileAttack(a);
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

typedef struct { s32 x, y, z; } Vec3;
void f_UpdateEvilPigBattleActor();
extern u8 *D_1F800254_u8Ptr;
/* Runs the first-entry battle camera path and Pig Bag offering, moves the Pig into its starting position,
 * restores the normal battle lifecycle, and records EvilPigFightsStarted bit 1. */
void f_UpdateEvilPigBattleIntroduction(u8 *a)
{
    s16 *t;
    u8 *p;
    Half v[3];
    s32 s0;
    s32 s;

    switch (a[5]) {
    case 0:
        f_UpdateEvilPigBagOfferingSequence(a);
        break;
    case 1:
        if (H(a, 0x6A) != -1) {
            f_SetCameraTransform(g_CameraState_u8Array, D_801182BC + H(a, 0x6A) * 12);
            t = &D_801197E0[H(a, 0x6A) * 3];
            U(a, 0x2E) = t[0];
            U(a, 0x32) = t[1];
            U(a, 0x36) = t[2];
            H(a, 0x6A)++;
            if (*(s16 *)(D_801182BC + H(a, 0x6A) * 12) == 0) {
                H(a, 0x6A) = -1;
            }
        }
        p = D_1F800254_u8Ptr;
        switch (a[6]) {
        case 0:
            a[1] = 2;
            *(Vec3 *)(p + 0x2C) = *(Vec3 *)(a + 0x2C);
            if (H(a, 0x6A) >= 0x168) {
                a[6]++;
                p[4] = 2;
            }
            break;
        case 1:
            H(a, 0x4A) = -0x4000;
            H(a, 0x44) = 0x3000;
            a[6]++;
            H(a, 0x64) = H(a, 0x2E);
            H(a, 0x66) = H(a, 0x32);
            H(a, 0x68) = H(a, 0x36);
        case 2:
        {
            s16 ang;
            MEMBER_AT(s16, a, 0x2E) = H(a, 0x64);
            MEMBER_AT(s16, a, 0x32) = H(a, 0x66);
            MEMBER_AT(s16, a, 0x36) = H(a, 0x68);
            ang = f_CalculateYawFromPositionToPoint(a + 0x2C, g_TombaX, g_TombaZ);
            H(a, 0x56) = ang;
            s0 = (rcos(ang) * H(a, 0x44)) >> 4;
            s = rsin(H(a, 0x56)) * H(a, 0x44);
            *(s32 *)(a + 0x2C) += s0;
            *(s32 *)(a + 0x30) += H(a, 0x4A) << 8;
            *(s32 *)(a + 0x34) -= s >> 4;
            if ((H(a, 0x4A) += 0x200) > 0) {
                a[6]++;
            }
            H(a, 0x44) -= 0x80;
            if (H(a, 0x44) < 0) {
                H(a, 0x44) = 0;
            }
            H(a, 0x64) = H(a, 0x2E);
            H(a, 0x66) = H(a, 0x32);
            H(a, 0x68) = H(a, 0x36);
            break;
        }
        case 3:
            H(a, 0x2E) = H(a, 0x64);
            H(a, 0x32) = H(a, 0x66);
            H(a, 0x36) = H(a, 0x68);
            v[0].hi = 0x2C7E;
            v[1].hi = -0x2101;
            v[2].hi = 0x2011;
            if (f_ApproachFixedPosition3D(a + 0x2C, v, 0xE0) != 0) {
                a[6]++;
            }
            MEMBER_AT(s16, a, 0x64) = H(a, 0x2E);
            MEMBER_AT(s16, a, 0x66) = H(a, 0x32);
            MEMBER_AT(s16, a, 0x68) = H(a, 0x36);
            H(a, 0x56) = f_CalculateYawFromPositionToPoint(a + 0x2C, g_TombaX, g_TombaZ);
            break;
        case 4:
            H(a, 0x2E) = H(a, 0x64);
            H(a, 0x32) = H(a, 0x66);
            H(a, 0x36) = H(a, 0x68);
            if (H(a, 0x6A) == -1) {
                a[0x70] = 2;
                a[6]++;
            }
            break;
        case 5:
            f_RunActorScriptInterpreter(a);
            if ((s8)a[0x70] <= 0) {
                a[6]++;
            }
            break;
        case 6:
        {
            u8 *g;
            a[0] = 1;
            *(void **)(a + 0x1C) = f_UpdateEvilPigBattleActor;
            a[5] = 1;
            a[6] = 0;
            f_RestorePreviousCameraMode();
            f_EndScriptedInteractionAudio();
            H(a, 0x2E) = 0x9C0;
            H(a, 0x32) = -0x578;
            H(a, 0x36) = 0xEED;
            g = (u8 *)&g_GameState;
            H(a, 0x58) = 0;
            g[0x1AA] |= 2;
            break;
        }
        }
        if (a[1] == 0) {
            f_TestAndQueueActorForRender(a);
            f_AdvanceActorAnimationAndStoreCompletion(a);
            f_UpdateActorScaledOffsetModelTransforms(a);
        }
        break;
    }
}

typedef struct {
    u8 a, b, c;
    s8 d;
} E0540;
void func_80110540(u8 *a)
{
    s32 alive = 0;
    E0540 *q = (E0540 *)(a + 0x50);
    s32 i;

    switch (a[4]) {
    case 0:
        for (i = 0; i < 0xE; i++) {
            q[i].a = rand();
            q[i].b = rand();
            q[i].c = rand();
            q[i].d = 0;
        }
        a[4] = 1;
    case 1:
        for (i = 0; i < 0xE; i++) {
            if (q[i].d >= 0) {
                alive = 1;
                if (rand() & 0x400) {
                    q[i].d += alive;
                }
                q[i].d++;
                if (q[i].d >= 0x16) {
                    q[i].d = -1;
                }
            }
        }
        if (alive == 0) {
            a[4] = 2;
            break;
        }
        f_TestEffectVisibility(a);
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

typedef struct { s16 x, y, z, pad; } SVec06a4;
typedef struct { u8 x, y, z; s8 t; } Pt06a4;
extern s32 D_1F800084_s32;
extern s32 D_1F800088;
extern u8 D_8011A8DC[];
#define LDV0(r0) __asm__ volatile("lwc2	$0, 0( %0 );" "lwc2	$1, 4( %0 )" : : "r"(r0))
void func_801106A4(u8 *a)
{
    SVec06a4 v;
    s32 *p84 = &D_1F800084_s32;
    s32 *p88 = &D_1F800088;
    u8 *tbl = D_8011A8DC;
    s32 i;
    s32 k;
    Pt06a4 *b;
    s32 t;
    s32 *p90;

    f_SetEffectProjectionTransform(6);
    p90 = &D_1F800090;
    b = (Pt06a4 *)(a + 0x50);
    gte_ldfcdir(0, 0, 0);
    i = 0;
    k = 0x80;
    *p90 = 0;
    for (; i < 14; i++) {
        if (b[i].t >= 0) {
            v.x = *(u16 *)(a + 0x2C) + ((s8)b[i].x << 1);
            v.y = *(u16 *)(a + 0x2E) + ((s8)b[i].y << 1);
            v.z = *(u16 *)(a + 0x30) + ((s8)b[i].z << 1);
            LDV0(&v);
            if (f_ProjectEffectPointToScreenAndDepth(*(s16 *)(a + 0x32)) == 0) {
                t = (*p84 * k) >> 8;
                *p88 = t;
                *p84 = t;
                func_800328BC(a, tbl + (b[i].t << 3));
            }
        }
        k += 0x10;
    }
}

typedef struct { u8 t; s8 st; u8 pad[2]; s32 w; } RingSlot;
typedef struct { s16 x, y, z, pad; } SV4;
void func_80110800(u8 *a)
{
    u8 *p = *(u8 **)(a + 0x10);
    RingSlot *e = (RingSlot *)(a + 0x50);
    s32 i;
    SV4 v;

    switch (a[4]) {
    case 0:
        for (i = 0; i < 4; i++) {
            e[i].t = i * 0x22;
            e[i].st = 0;
            e[i].w = 0;
        }
        a[4] = 1;
        a[5] = 0;
        a[6] = 0;
        a[7] = 10;
        H(a, 0x4E) = 0;
        break;
    case 2:
        a[5] -= 2;
        a[6] -= 5;
        if (a[6] < 10) {
            a[6] = 10;
        }
        if (a[5] < 3) {
            a[4] = 3;
            break;
        }
    case 1:
        for (i = 0; i < 4; i++) {
            e[i].t += 4;
            if ((s8)e[i].t < 0) {
                switch (e[i].st) {
                case 0:
                    e[i].st++;
                    break;
                case 1:
                case 2:
                    break;
                default:
                    if (a[4] == 1) {
                        e[i].st = 0;
                        e[i].w = 0;
                        e[i].t += 0x80;
                    } else {
                        e[i].t = 0;
                    }
                    break;
                }
            }
        }
        H(a, 0x4E) -= 0x2D;
        if (a[4] == 1) {
            u8 c = a[7]--;
            if (c == 0) {
                v.x = U(a, 0x2C) + (rand() & 0x1FF) - 0x100;
                v.z = U(a, 0x30) + (rand() & 0x1FF) - 0x100;
                v.y = U(a, 0x2E) - (rand() & 0x1FF) - 0xC8;
                f_SpawnTransientEffectAtShortPosition(0xC03, &v, -0x1E);
                a[7] = (rand() & 3) + 3;
            }
            if ((s8)a[6] >= 0) {
                a[6] += 12;
            }
            a[5] = U(p, 0xB8) >> 6;
            U(a, 0x2C) = U(p, 0x2E);
            U(a, 0x2E) = U(p, 0x32);
            U(a, 0x30) = U(p, 0x36);
        }
        a[1] = 1;
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

typedef struct { s16 x, y, z, pad; } SV98;
typedef struct { u32 tag; u32 code; s32 xy; } Tile98;
typedef struct { u8 t; s8 st; u8 pad[2]; s32 w; } Ring98;
extern s32 D_1F800080;
extern u32 *g_RenderOrderingTables_u32Ptr;
extern Tile98 *g_UiPrimitiveCursor_Tile98Ptr;
extern u8 D_8011AA44[];
extern u8 D_8011A9E4[];
extern s32 D_8011AA40;
#define gte_ldfcdir(r0, r1, r2) __asm__ volatile("ctc2	%0, $21;" "ctc2	%1, $22;" "ctc2	%2, $23" : : "r"(r0), "r"(r1), "r"(r2))
#define gte_ldv0m(p) __asm__ volatile("lwc2	$0, %0;" "lwc2	$1, %1" : : "m"(((s32 *)(p))[0]), "m"(((s32 *)(p))[1]))
#define gte_ldv0(r0) __asm__ volatile("lwc2	$0, 0( %0 );" "lwc2	$1, 4( %0 )" : : "r"(r0))
#define T2_rtps_b648() __asm__ volatile("nop;nop;.word 0x4A180001")
#define gte_stsxy(r0) __asm__ volatile("swc2	$14, 0( %0 )" : : "r"(r0) : "memory")
void func_80110A98(u8 *a)
{
    SV98 v;
    SV98 pts[12];
    s32 cols[12];
    u8 wd[12];
    s32 *p84 = &D_1F800084_s32;
    s32 *p90 = &D_1F800090;
    s32 *p88 = &D_1F800088;
    s32 *sz = &D_1F800080;
    Ring98 *b = (Ring98 *)(a + 0x50);
    s32 ys, as, hk, rk;
    s32 i, ang, acc, ang2;
    s32 *c;
    Tile98 *pp;
    s16 sa, sb;
    s32 n;

    if (a[4] == 1) {
        s32 k = a[5];
        ys = k * 8;
        as = (k * 800) / 64;
        hk = (k * 600) / 64;
        rk = k * 4;
    } else {
        ys = 0x200;
        as = 0x320;
        hk = 0x258;
        rk = a[5] * 4;
    }
    f_SetEffectProjectionTransform(6);
    gte_ldfcdir(0, 0, 0);
    for (i = 0; i < 4; i++) {
        u8 *t;
        s32 q, x;
        ang = b[i].t;
        if (ang == 0) {
            continue;
        }
        ang *= 48;
        ang += H(a, 0x4E);
        t = (u8 *)b[i].w;
        if (t == 0) {
            s32 m = b[i].st;
            if (m == 0) {
                t = D_8011AA44;
            } else if (m == 1) {
                t = D_8011A9E4;
                b[i].st = 2;
            } else {
                b[i].st = 0x40;
                continue;
            }
        }
        v.x = UH(a, 0x2C) + ((rcos(ang) << 5) >> 12);
        v.z = UH(a, 0x30) + ((rsin(ang) << 5) >> 12);
        v.y = UH(a, 0x2E) - ((b[i].t * ys) >> 7);
        gte_ldv0(&v);
        if (f_ProjectEffectPointToScreenAndDepth(H(a, 0x32)) != 0) {
            continue;
        }
        x = b[i].t * b[i].t;
        q = (x >> 7) * 2 + 0x40;
        if (a[4] == 2) {
            *p90 = q + ((0x40 - a[5]) << 6);
        } else {
            *p90 = q;
        }
        x = (*p84 * q) >> 8;
        *p88 = x;
        *p84 = x;
        b[i].w = f_DrawProjectedSpriteDefinitionStream(t, D_8011AA40);
    }
    c = cols;
    ang2 = H(a, 0x4E);
    i = 0;
    acc = 0;
    for (; i < 12; i++) {
        s32 sn = rcos(ang2);
        pts[i].x = UH(a, 0x2C) + ((sn << 5) >> 12);
        pts[i].z = UH(a, 0x30) + ((rsin(ang2) << 5) >> 12);
        pts[i].y = UH(a, 0x2E) - acc / 12;
        if (i == 0 || i == 11) {
            *c = 0;
        } else if (i == 1 || i == 10) {
            *c = 0x303030;
        } else if (i == 2 || i == 9) {
            *c = 0x606060;
        } else {
            s32 g = ((rcos(ang2) >> 4) & 0x7F) + 0x80;
            *c = (g << 16) | (g << 8) | g;
        }
        wd[i] = (((i * i) / 8 + 6) * a[6]) >> 7;
        c++;
        acc += as;
        ang2 += 0x200;
    }
    func_80029664(pts, 12, cols, wd);
    pp = g_UiPrimitiveCursor_Tile98Ptr;
    f_SetEffectProjectionTransform(6);
    gte_ldv0m(a + 0x2C);
    if (f_ProjectEffectPointToScreenAndDepth(-0x14) != 0) {
        return;
    }
    sa = 0;
    sb = 0;
    acc = (a[6] * 75) >> 6;
    UH(a, 0x48) += 0x14;
    UH(a, 0x4A) += 1;
    while (acc-- > 0) {
        s32 r, x, z, an2;
        sa = sa * 5 + 1;
        r = (sa + H(a, 0x48)) & 0x3FF;
        sb = sb * 123 + 1;
        i = r * r * rk;
        if (i < 0) {
            i += 0xFFFFF;
        }
        i >>= 20;
        i += 0x3C;
        ang = H(a, 0x4E);
        ang += r;
        ang *= 4;
        ang += sb;
        x = (rcos(ang) * i) >> 12;
        z = (rsin(ang) * i) >> 12;
        v.x = UH(a, 0x2C) + x;
        v.z = UH(a, 0x30) + z;
        v.y = UH(a, 0x2E) - ((r * hk) >> 10);
        an2 = (r * 0x1800) / 600;
        an2 += H(a, 0x4E);
        v.x += (rcos(an2) << 5) >> 12;
        v.z += (rsin(an2) << 5) >> 12;
        gte_ldv0(&v);
        T2_rtps_b648();
        gte_stsxy(&pp->xy);
        pp->code = 0x68FFFFFF;
        do {
            u32 *o = g_RenderOrderingTables_u32Ptr;
            o += *sz;
            pp->tag = *o | 0x02000000;
            *o = (u32)pp;
        } while (0);
        pp++;
    }
    g_UiPrimitiveCursor_Tile98Ptr = pp;
}

typedef struct { s16 vx, vy, vz, pad; } T2SVec;
typedef struct { u32 tag; u32 code; u16 x, y; u32 wh; } T2Tile;
extern u8 g_Camera_u8Array[];
extern T2SVec g_ScratchVectorA_T2SVec;
extern s32 D_1F800014[];
extern s32 D_8011C030;
extern void *g_UiPrimitiveCursor;
#define T2_stflg_cad7(r) __asm__ volatile("cfc2	$12, $31;" "nop;" "sw	$12, %0" : "=m"(*(r)) : : "$12")
void func_801110BC(u8 *a)
{
    s16 v[4];
    u8 *c = g_Camera_u8Array;
    T2Tile *p = g_UiPrimitiveCursor;
    s32 seed = *(s32 *)(a + 0x50);
    s32 dx, dy, dz;
    s32 *sz;
    s32 *m;
    s32 i;
    s32 *fl;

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
    sz = &D_1F800080;
    SetRotMatrix(c + 0x28);
    ApplyRotMatrix(v, D_1F800014);
    m = D_1F800014;
    m -= 5;
    m[5] += *(s32 *)(c + 0x3C);
    m[6] += *(s32 *)(c + 0x40);
    m[7] += *(s32 *)(c + 0x44);
    fl = sz;
    SetTransMatrix(m);
    {
        T2SVec *sv0 = &g_ScratchVectorA_T2SVec;

        g_ScratchVectorA_T2SVec.vx = ((seed >> 16) + dx) & 0x7FF;
        seed = seed * D_8011C030 + 1;
        sv0->vy = ((seed >> 16) + dy) & 0x7FF;
        seed = seed * D_8011C030 + 1;
        sv0->vz = ((seed >> 16) + dz) & 0x7FF;
        seed = seed * D_8011C030 + 1;
        for (i = 0x200; i >= 0; i--) {
            gte_ldv0(&g_ScratchVectorA_T2SVec);
            seed = seed * D_8011C030 + 1;
            __asm__ volatile(".word 0x4A180001;" "nop");
            {
                T2SVec *sv = &g_ScratchVectorA_T2SVec;

                g_ScratchVectorA_T2SVec.vx = ((seed >> 16) + dx) & 0x7FF;
                seed = seed * D_8011C030 + 1;
                sv->vy = ((seed >> 16) + dy) & 0x7FF;
                seed = seed * D_8011C030 + 1;
                sv->vz = ((seed >> 16) + dz) & 0x7FF;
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
                        p->tag = g_RenderOrderingTables_u32Ptr[0x100] | 0x03000000;
                        g_RenderOrderingTables_u32Ptr[0x100] = (u32)p;
                    } while (0);
                    p++;
                }
            }
        }
    }
    g_UiPrimitiveCursor = p;
}

extern u8 *g_FileTableEntry12;
typedef struct { u8 a, b, c, d; } Ent;
void func_801113B4(u8 *a)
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
        a[7] = 0x19;
        *(s16 *)(a + 0x48) = rand();
        *(s16 *)(a + 0x4A) = rand();
        *(s16 *)(a + 0x4C) = rand();
        b = g_FileTableEntry12;
        h = (s32 *)(b + 4);
        *(u8 **)(a + 0x3C) = b + h[4];
        *(u8 **)(a + 0x34) = b + h[5];
        *(u8 **)(a + 0x38) = b + h[6];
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
    u8 b[4];
} T2Bytes4;
typedef struct {
    s16 x, y, z;
} T2Vec3s;
extern T2Bytes4 D_801091CC;
extern s32 g_RenderOrderingTables_s32;
void func_8011159C(u8 *a)
{
    T2Bytes4 c;
    T2Vec3s pos, rot;
    s32 i = 0;
    u8 *e = a + 0x50;
    s32 ang;
    s32 r, sx, sz, k, o;

    c = D_801091CC;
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

void func_80111770(u8 *a)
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
extern s32 D_1F800090_s32Array[];
extern u8 D_8011BFA0[];
extern u8 D_8011BF58[];
extern u8 D_8011C034[];
void func_8011199C(u8 *a)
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
        func_8002847C(D_8011BFA0, D_8011C034[b[5] >> 1], 0);
        func_8002847C(D_8011BF58, D_8011C034[b[6] >> 1], 0);
    }
}

typedef struct { u8 *v[6]; } PtrTab6;
typedef struct { u8 b[8][4]; } ByteTab8;
extern PtrTab6 D_801091D0;
extern ByteTab8 D_801091E8;
extern u8 D_8011BF34[];
void func_80111AB0(u8 *a)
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
    p = D_801091D0;
    t = D_801091E8;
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
        f_DrawPackedGouraudQuadStream(D_8011BF34, e[3], 0, 0);
    }
}

extern S8 D_80124E20[];
void func_80111C5C(u8 *a)
{
    u8 *t = D_1F80024C_u8Ptr;
    s32 i;
    H(a, 0x2C) = H(t, 0x2E);
    H(a, 0x2E) = H(t, 0x32);
    H(a, 0x30) = H(t, 0x36);
    switch (a[4]) {
    case 0:
        for (i = 0; i < 0x20; i++) {
            D_80124E20[i].a = H(a, 0x2C);
            D_80124E20[i].b = H(a, 0x2E);
            D_80124E20[i].c = H(a, 0x30);
            D_80124E20[i].d = 0;
        }
        a[4] = 1;
        a[5] = 0;
    case 1:
        if (D_1F800250 == 0) {
            a[4] = 2;
        }
        for (i = 0x1F; i > 0; i--) {
            D_80124E20[i].a = D_80124E20[i - 1].a;
            D_80124E20[i].b = D_80124E20[i - 1].b;
            D_80124E20[i].c = D_80124E20[i - 1].c;
            D_80124E20[i].d = D_80124E20[i - 1].d;
        }
        D_80124E20[0].a = H(a, 0x2C);
        D_80124E20[0].b = H(a, 0x2E);
        D_80124E20[0].c = H(a, 0x30);
        D_80124E20[0].d = 1;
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

extern s32 D_80124D80[];
extern u8 D_80124E00[];
void func_80111E00(u8 *a)
{
    s32 i;
    s32 c, g, b;
    for (i = 0; i < 0x20; i++) {
        c = ((0x20 - i) * a[5]) / 32 + 1;
        g = c - (c >> 4);
        b = c - (c >> 3);
        if (D_80124E20[i].d == 0) {
            D_80124D80[i] = 0;
            if (i != 0) {
                D_80124D80[i - 1] = 0;
            }
            if (i != 0x1F) {
                D_80124D80[i + 1] = 0;
            }
            break;
        }
        if (i < 2) {
            D_80124D80[i] = 0;
            D_80124E00[i] = 0x10;
        } else {
            D_80124D80[i] = (b << 16) | (g << 8) | c;
            D_80124E00[i] = 0x21 - i;
        }
    }
    func_80029664(D_80124E20, i, D_80124D80, D_80124E00);
}

extern u16 g_FrameCounter;
extern u8 D_8011C048[];
typedef struct { u8 pad[0x48]; s16 r[3]; } RotAct;
void func_80111F18(u8 *a)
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
            *(u8 **)(a + 0x34) = D_8011C048;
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
AreaPolyFT4 *func_801120AC(AreaPolyFT4 *p, s32 x, s32 y, s32 w, s32 h, s16 c, s16 cy) {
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
        p->tag = g_RenderOrderingTables_u32Ptr[4] | 0x09000000;
        g_RenderOrderingTables_u32Ptr[4] = (u32)p;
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
        p->tag = g_RenderOrderingTables_u32Ptr[4] | 0x09000000;
        g_RenderOrderingTables_u32Ptr[4] = (u32)p;
        return p + 1;
    }

}

#define UH(p, o) (*(u16 *)((u8 *)(p) + (o)))
extern u8 *D_8011C07C[];
#define gte_ldv0(r0) __asm__ volatile("lwc2	$0, 0( %0 );" "lwc2	$1, 4( %0 )" : : "r"(r0))
void func_801121E8(u8 *a)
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
        pp = func_801120AC(pp, (s16)ax, (s16)ay, 12, 12, (s16)(acc + 0x30), 6);
        ax = ((dx * 3) >> 3) + sxy.x;
        ay = ((dy * 3) >> 3) + sxy.y;
        pp = func_801120AC(pp, (s16)ax, (s16)ay, 0x20, 0x20, (s16)(acc + 0x30), 6);
        ax = ((dx * 3) >> 1) + sxy.x;
        ay = ((dy * 3) >> 1) + sxy.y;
        pp = func_801120AC(pp, (s16)ax, (s16)ay, 0x30, 0x30, (s16)(acc + 0x28), 7);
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
                f_DrawProjectedSpriteDefinitionStream(D_8011C07C, D_8011C07C[-1]);
            }
        }
    }
}

#define P(p, o) (*(void **)((u8 *)(p) + (o)))
void func_80112704(u8 *a)
{
    s16 v;
    switch (a[4]) {
    case 0:
        a[4] = 1;
        v = (rand() & 0x1FF) + 0x180;
        *(s16 *)(a + 0x4A) = v;
        *(s16 *)(a + 0x48) = v;
    case 1:
        if ((P(a, 0x34) = P(a, 0x38)) == 0) {
            a[4] = 2;
        } else if (f_TestEffectVisibility(a) == 0) {
            f_ResolveEffectEightByteStreamPayload(a);
        }
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void func_801127BC(u8 *a)
{
    u8 *b = a;
    register s32 t __asm__("$17") = W(a, 0x34);
    s32 *p = D_1F800084;

    if (t == 0) {
        return;
    }
    f_SetEffectProjectionTransform(6);
    gte_ldv0m(b + 0x2C);
    if (f_ProjectEffectPointToScreenAndDepth(H(a, 0x32)) != 0) {
        f_ResolveEffectEightByteStreamPayload(a);
        return;
    }
    {
        s32 kk = *p >> 8;
        s32 xx = kk * H(b, 0x4A);
        s32 yy = kk * H(b, 0x48);
        D_1F800090 = 0;
        D_1F800088 = xx;
        *p = yy;
    }
    W(b, 0x38) = func_800328BC(b, t);
}

#define P(p, o) (*(u8 **)((u8 *)(p) + (o)))
extern s32 rand();
void func_80112880(u8 *a) {
    s32 r;
    s32 t;
    s32 old;
    switch (a[4]) {
    case 0:
        a[4] = 1;
        W(a, 0x50) = 0xFEDCBA7;
        W(a, 0x54) = 1;
    case 1:
        t = W(a, 0x54);
        a[1] = 1;
        UH(a, 0x2E) += 8;
        old = t--;
        W(a, 0x54) = t;
        if (old == 0) {
            r = (rand() >> 10) & 0xF;
            if (r < 4) {
                W(a, 0x54) = 0x3C;
            } else if (r < 10) {
                W(a, 0x54) = 0x78;
            } else {
                W(a, 0x54) = 0xB4;
            }
            f_PlaySoundEffect(0x8B, (s8)((rand() & 0xF) - 7), -0xA);
        }
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void func_80112974(u8 *a)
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
    u32 uv2;
    u32 rgb3;
    u16 x3, y3;
    u32 uv3;
} T2PolyGT4;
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
u32 *func_80112A24(u32 *f, u32 *ot, s32 n)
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

u32 *func_80112CF0(u32 *f, u32 *ot, s32 n)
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
extern void *g_RenderOrderingTables;
typedef struct {
    u8 pad0[6];
    u8 count;
    u8 pad7[5];
    u32 *tbl;
    u16 list[1];
} PartList;
void func_80113050(PartList *a)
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
    ot = g_RenderOrderingTables;
    tbl = a->tbl;
    gte_SetRotMatrix(g_ViewMatrix);
    gte_SetTransMatrix(g_ViewMatrix);
    for (; p < end; p++) {
        e = &tbl[*p];
        v = *e;
        r = func_80112A24(e + 1, ot, v & 0xFF);
        v >>= 16;
        func_80112CF0(r, ot, v & 0xFF);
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
u32 *func_80113150(u32 *f, u32 *ot, s32 n)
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
u32 *func_801133F4(u32 *f, u32 *ot, s32 n)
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

void func_80113728(u32 *p, void *b)
{
    u32 lo = *p;
    u32 packed;

    packed = lo;
    lo = packed & 0xFFFF;
    p += 4;
    func_801133F4(func_80113150(p, b, lo), b, packed >> 16);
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
void func_80113770(u8 *a)
{
    T2Pt32 v0, v1, v2;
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
    func_80113A28(a, &v0, &v1, &v2);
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
void func_80113A28(u8 *g, T2Pt32 *p0, T2Pt32 *p1, T2Pt32 *p2)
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
void func_80113F68(u8 *a)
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
extern s16 D_1F8000F0;
void func_80113F94(u8 *a)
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
        y = ((D_1F8000F0 * *(u16 *)(a + 0x2E)) >> 12) + a[0x11] * 8 -0x20;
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
void func_801141B0(u8 *a)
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
    last->tag = (last->tag & 0xFF000000) | g_RenderOrderingTables_u32Ptr[0x7FF];
    SetDrawMode(p, 0, 0, U(a, 4), 0);
    p->tag = (u32)start | 0x02000000;
    q = p;
    p = (T2Sprt16 *)((u32 *)p + 3);
    *(T2Sprt16 **)&g_RenderOrderingTables_u32Ptr[0x7FF] = q;
    g_UiPrimitiveCursor_T2Sprt16Ptr = p;
}

typedef struct { s16 h[7]; } E8013F238;
extern E8013F238 D_8011C120[];
void func_801144F4(u8 *a, s32 i)
{
    u8 **slot;
    u8 *e = f_AllocateActorModelPart();

    slot = (u8 **)(a + i * 4);
    if ((slot[0x30] = e) != NULL) {
        E8013F238 *tb = D_8011C120; s16 *t = tb[i].h;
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
        f_SetActorPartModel(slot[0x30], 0x16, i);
        a[9] = i;
        a[8] = i;
        f_PlaySoundEffect(0x91, 0, 0);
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
u8 *f_AllocateTemplateEffectSlot();
static inline u8 *f4608_part(u8 *a, s32 k)
{
    return ((A4608 *)a)->part[k];
}
void func_80114608(u8 *a)
{
    u8 *t = g_Tomba;
    s32 i;
    s32 k;
    s32 n;
    u8 *q;
    u8 *p;

    switch (a[4]) {
    case 0:
        if (g_ScriptedInteractionMode != 0 || !(t[0x177] & 2) || (U(t, 0x17E) & 0x400)) {
            a[4] = 3;
            break;
        }
        a[4] = 1;
        a[0xB] = 0;
        a[0xD] = 0;
        func_801144F4(a, 0);
        a[0x46] = 1;
        H(a, 0xBC) = 0x1000;
        H(a, 0xBA) = 0x1000;
        H(a, 0xB8) = 0x1000;
        H(a, 0x42) = 0;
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
                func_801144F4(a, a[0x46]);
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
        if (g_ScriptedInteractionMode != 0 || !(t[0x177] & 2) || (U(t, 0x17E) & 0x400)) {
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

#define M(a) (*(u8 **)((a) + 0xC0))
void func_80114AA8(u8 *a)
{
    s32 d = 0;

    switch (a[4]) {
    case 0:
        if (f_InitializeSinglePartActorModel(a, 0xC, 1) != 0) {
            break;
        }
        H(a, 0x80) = 0x2E9;
        H(a, 0x82) = 0x5D2;
        a[0] = 1;
        H(a, 0x84) = 0;
        H(a, 0x86) = 0x96;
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

typedef struct { u16 a, b, c, d; } Box4;
extern Box4 D_8011C158[];
void func_80114CEC(u8 *a)
{
    switch (a[4]) {
    case 0:
        *(u16 *)(a + 0x80) = D_8011C158[a[3]].a;
        *(u16 *)(a + 0x82) = D_8011C158[a[3]].b;
        *(u16 *)(a + 0x84) = D_8011C158[a[3]].c;
        *(u16 *)(a + 0x86) = D_8011C158[a[3]].d;
        a[8] = 0;
        a[9] = 0;
        a[0] = 1;
        a[0xB] = 0;
        a[0x2B] = 0;
        *(s16 *)(a + 0x7C) = 0;
        *(s16 *)(a + 0x7E) = 0;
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

extern s16 D_80123EF8[];
void func_80114DE8(u16 *a, s16 *v)
{
    s32 i;
    s32 n = a[0];
    s16 *t;
    s16 *s;
    s16 *d = (s16 *)a;
    if (n == 0) return;
    t = D_80123EF8;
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

extern u8 *D_8011D128[];
extern u8 *D_8011DEBC[];
extern u8 *D_8011F9C0[];
extern u8 *D_80122A04[];
extern u8 *D_80123DA0[];
extern u8 *D_80123EE0[];
#define EP_FRAME(a) (*(s16 *)((a) + 0x64))
#define EP_MODEL(a) (*(u8 **)(*(u8 **)((a) + 0xC0) + 0x40))
s32 func_80114ECC(u8 *a)
{
    switch (a[7]) {
    case 0:
        break;
    case 1:
        func_80114DE8(EP_MODEL(a), D_8011D128[EP_FRAME(a)]);
        if (++EP_FRAME(a) >= 8) {
            EP_FRAME(a) = 7;
            return 1;
        }
        break;
    case 2:
        func_80114DE8(EP_MODEL(a), D_8011DEBC[EP_FRAME(a)]);
        if (++EP_FRAME(a) >= 7) {
            EP_FRAME(a) = 0;
            a[7] = 0;
            return 1;
        }
        break;
    case 3:
        func_80114DE8(EP_MODEL(a), D_8011F9C0[EP_FRAME(a)]);
        if (++EP_FRAME(a) >= 6) {
            EP_FRAME(a) = 5;
            return 1;
        }
        break;
    case 4:
        func_80114DE8(EP_MODEL(a), D_8011F9C0[EP_FRAME(a)]);
        if (++EP_FRAME(a) >= 14) {
            EP_FRAME(a) = 13;
            return 1;
        }
        break;
    case 5:
        func_80114DE8(EP_MODEL(a), D_80123EE0[EP_FRAME(a)]);
        if (++EP_FRAME(a) >= 6) {
            EP_FRAME(a) = 5;
            return 1;
        }
        break;
    case 6:
    case 7:
    case 8:
        func_80114DE8(EP_MODEL(a), D_80122A04[EP_FRAME(a)]);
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
        func_80114DE8(EP_MODEL(a), D_80123DA0[EP_FRAME(a)]);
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
extern u8 D_80124264[];
extern void *g_EvilPigIntroScriptsByArea[];
extern void *g_FirstEvilPigCaptureScriptsByArea[];
extern void *g_RepeatEvilPigCaptureScriptsByArea[];
/* Runs the area-indexed capture dialogue/animation scripts before a robe reward. Its final branch differs
 * depending on whether any of the first five Evil Pigs had already been defeated. */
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
        f_InitializeActorScript(a, 0, D_80124264);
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
extern u8 D_80123EB8[];
extern u8 D_80017FC0[];
extern u8 g_GameplayPhase;
typedef struct { u8 pad[0x5E6]; u16 f5E6; } GameState5E6;
#define G ((u8 *)&g_GameState)
/* Initializes and presents the area-indexed robe reward, grants item 0x12..0x16 with its native message,
 * records the corresponding EvilPigsDefeated bit, runs capture scripts, and warps out while marking the
 * matching area purified. */
void f_UpdateEvilPigRobeRewardActor(u8 *a)
{
    s32 one = 1;
    u8 v;
    u8 *g;
    u8 *q;
    s32 k;

    switch (a[4]) {
    case 0:
        if (f_InitializeMultiPartActorModel(a, 5, g_FileTable[g_EvilPigRobeModelResourcesByArea[g_GameState.area - 10]], D_80123EB8) == 0) {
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
        func_80114ECC(arg0);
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
extern u8 D_800BF84C;
/* Moves the capture actor into the Evil Pig, drives the linked Pig and model-part states through capture,
 * starts the defeat presentation when the remaining-hit counter reaches zero, and resets for another attempt
 * otherwise. */
void f_UpdateEvilPigCaptureApproachSequence(u8 *a)
{
    u8 *b = D_1F80024C_u8Ptr;
    s32 r, done, x, z, k;
    u16 t;

    switch (a[6]) {
    case 0:
        f_StartControllerVibration(0, 0, 0x81, 2);
        func_80114ECC(a);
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
        r = func_80114ECC(a);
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
        if (func_80114ECC(a) != 0) {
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
        if (func_80114ECC(a) != 0) {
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
extern u8 D_801243F0[];
extern u8 D_80117FA4[];
void f_UpdateEvilPigRobeRewardActor();
/* Completes an Evil Pig capture: runs dissolve effects, updates the area-indexed defeat event selector,
 * applies special Flame/Earth progress, restores Tomba at the area spawn, then creates the robe reward actor
 * or enters the Last Pig ending branch.\n\nEvent ownership atlas: completes 0x13 Capture Evil Flame Pig!,
 * 0x1B Capture Evil Ice Pig!, 0x22 Capture Evil Ghost Pig!, 0x29 Capture Evil Earth Pig!, 0x30 Capture Evil
 * Water Pig!, 0x37 Capture the Last Evil Pig!. */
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
        if (func_80114ECC(a) != 0) {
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
                f_InitializeActorScript(a, 0, D_801243F0);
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
extern u16 g_Tomba_yInt;
static inline void f6520_circle(u8 *a)
{
    H(a, 0x2E) = 0x238C;
    H(a, 0x36) = 0x2F00;
    H(a, 0x76) = (U(a, 0x76) + 0x10) & 0xFFF;
    H(a, 0x62) = (U(a, 0x62) + 8) & 0xFFF;
}
/* Main capture-controller lifecycle. Initializes the capture model and camera focus, tracks its hover/facing
 * state, dispatches approach and defeat phases, renders when visible, and publishes its position for the
 * shared battle presentation. */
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
            H(a, 0x78) = 0x2BC;
            a[0] = 1;
            a[0x29] = 0;
            H(a, 0x60) = 0;
            H(a, 0x64) = 0;
            H(a, 0x54) = 0;
            H(a, 0x58) = 0;
            H(a, 0x76) = 0;
            H(a, 0x7A) = 0x238C;
            H(a, 0x7C) = -0x1E78;
            H(a, 0x7E) = 0x2F00;
            H(a, 0x40) = 0;
            H(a, 0x56) = H(a, 0x62);
            H(a, 0x32) = -0x1E78;
            H(a, 0x2E) = 0x238C;
            H(a, 0x36) = 0x2F00;
            D_1F800248 = a;
            if (D_800BFA1A & 2) {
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
            f6520_circle(a);
            func_80114ECC(a);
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
                f6520_circle(a);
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
s32 func_801169E0(u8 *p)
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

extern s16 D_80124448[];
extern s16 D_800E8046;
s32 func_80116A70(u8 *p)
{
    s16 y;

    switch (p[0x78]) {
    case 0:
        p[0x78]++;
        *(s32 *)(p + 0x38) = f_SpawnTransientEffectAtFixedPosition(D_80124448[g_GameState.area - 10], p + 0x2C, -0x32);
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

s32 func_80116B1C(void *arg0) {
    M2C_FIELD(M2C_FIELD(arg0, void **, 0x38), s8 *, 4) = 2;
    f_PlaySoundEffect(0x37, 0x16, 0);
    return 1;
}

#define S_1781(o) (*(s16 *)(a + (o)))
#define U_b590(o) (*(u16 *)(a + (o)))
void func_80116B50(u8 *a) {
    s16 *p = (s16 *)(a + 0x60);
    s32 v;
    s32 w;
    if (f_InitializeSinglePartActorModel(a, 0xC, 7) != 0) return;
    a[0x29] = 0;
    a[0x5F] = 0;
    a[0x2B] = 0;
    a[0x5E] = 4;
    S_1781(0x40) = 0;
    a[0xBF] = 0;
    S_1781(0x54) = 0;
    S_1781(0x56) = 0;
    S_1781(0x58) = 0;
    S_1781(0x50) = 0;
    p[6] = 0;
    if (a[3] == 0) {
        if (f_ResolveActorAreaPlanePosition(a) == 0) {
            a[4] = 3;
        } else {
            a[0] = 1;
            a[4] = 1;
            f_ApplyAreaPlaneDirectionToActor(a);
            U_b590(0x56) = g_GroundYaw;
            U_b590(0x60) = g_GroundYaw;
            p[2] = 0x12C;
            p[1] = 0;
            S_1781(0x84) = 0x8D;
            S_1781(0x80) = 0x8D;
            S_1781(0x82) = 0x11A;
            S_1781(0x86) = 0x11A;
            p[7] = U_b590(0x84);
        }
    } else {
        S_1781(0x80) = 0x15E;
        a[4] = 1;
        S_1781(0x84) = 0x15E;
        S_1781(0x82) = 0x2BC;
        v = S_1781(0x84);
        S_1781(0x86) = 0x2BC;
        S_1781(0x56) = 0x400;
        w = v * 29;
        S_1781(0xBC) = w;
        S_1781(0xBA) = w;
        S_1781(0xB8) = w;
        f_UpdateActorScaledOffsetModelTransforms(a);
        p[8] = 0;
    }
    p[3] = U_b590(0x2E);
    p[4] = U_b590(0x32);
    p[5] = U_b590(0x36);
}

typedef struct { s16 x, y, z; } SV3b;
extern s16 g_GroundFlags;
u8 func_80116CB0(u8 *a)
{
    u8 *q = a + 0x60;
    s32 k;
    s32 n;
    s16 ang;
    SV3b v;

    if (a[0x29] == 0) {
        a[0x29] = f_ProbeActorTerrainAtOffset(a, 0, (s16)(U(a, 0x86) - U(a, 0x84)), H(a, 0x60));
        if (a[0x29] != 0) {
            u16 c0, c1;
            s32 c2;
            f_ApplyTerrainProfileOrientationToActor(a);
            c0 = g_GroundYaw;
            c1 = g_GroundPitch;
            c2 = g_GroundFlags;
            U(a, 0x60) = c0;
            U(q, 2) = c1;
            if (c2 & 0x8000) {
                H(q, 4) = 0;
            }
        }
        if (*(volatile u8 *)(a + 0x29) == 0) {
            H(a, 0x50) += 0x30;
            if (H(a, 0x50) > 0x300) {
                H(a, 0x50) = 0x300;
            }
            goto end;
        }
    }
    k = rsin(H(q, 2)) >> 7;
    if (__builtin_abs(k) > 0x10) {
        if (k >= 0) {
            k = 0x10;
        } else {
            k = -0x10;
        }
    }
    if (k == 0) {
        if (a[0xBE] == 0) {
            k = 4;
        } else {
            k = -4;
        }
    }
    if (a[0xBE] == 0) {
        n = H(a, 0x44) + k;
        if (n < 0x200) {
            H(a, 0x44) = U(a, 0x44) + 4;
        } else {
            H(a, 0x44) = n;
            if ((s16)n > 0x300) {
                H(a, 0x44) = 0x300;
            }
        }
    } else {
        n = H(a, 0x44) + k;
        if (n >= -0x1FF) {
            H(a, 0x44) = U(a, 0x44) - 4;
        } else {
            H(a, 0x44) = n;
            if ((s16)n < -0x300) {
                H(a, 0x44) = -0x300;
            }
        }
    }
    MEMBER_AT(s16, a, 0x50) = 0x200;
    if ((g_FrameCounter & 3) == 0) {
        v.x = U(a, 0x2E);
        v.y = U(a, 0x32) + U(a, 0x84);
        v.z = U(a, 0x36);
        ang = H(q, 0);
        {
            s32 px = (rcos(ang) * H(a, 0x80)) >> 14;
            s32 pz = (-rsin(ang) * H(a, 0x80)) >> 14;
            v.x += px;
            v.z += pz;
        }
        f_SpawnTransientEffectAtShortPosition(0xC00, &v, -0x50);
    }
end:
    return a[0x29];
}

extern s16 g_Tomba_health;
/* Lifecycle for the shared Evil Pig attack projectile spawned by the projectile attack; initializes its model
 * and motion, resolves terrain contact, renders it, and retires it on completion. */
void f_UpdateEvilPigBattleProjectile(u8 *a)
{
    u8 *q = a + 0x60;
    s32 k;
    s32 k2;
    s16 ang;
    s32 m, n;
    u8 *r;
    u8 *p;
    Fix v[3];

    switch (a[4]) {
    case 0:
        func_80116B50(a);
        break;
    case 1:
        if (a[3] == 0) {
        if (g_UsingItem != 0 || g_Tomba_health == 0) {
            goto done;
        }
        switch (a[5]) {
        case 2:
            if (--H(a, 0x40) == 0) {
                a[0] = 1;
                a[5] = 0;
                if (a[0x46] != 0) {
                    if (a[0xBE] == 0) {
                        H(a, 0x44) += 0x80;
                    } else {
                        H(a, 0x44) -= 0x80;
                    }
                }
            }
        case 0:
            if (H(q, 0xE) < 0x15E) {
                H(q, 0xE) += 2;
            }
            if (H(a, 0x84) < 0x118) {
                H(a, 0x80) = H(a, 0x84) += 2;
            }
            if (H(a, 0x80) < 0xC8) {
                H(a, 0x80) += 1;
            }
            H(a, 0x82) = U(a, 0x80) << 1;
            H(a, 0x86) = U(a, 0x84) << 1;
            H(a, 0xB8) = H(a, 0xBA) = H(a, 0xBC) = H(q, 0xE) * 29;
            U(q, 6) = U(a, 0x2E);
            U(q, 8) = U(a, 0x32);
            U(q, 0xA) = U(a, 0x36);
            r = a + 0x60;
            if (a[0x5F] == 0) {
                ang = H(a, 0x60);
                m = rcos(ang) * H(a, 0x44);
                n = -rsin(ang) * H(a, 0x44);
                W(a, 0x2C) += m;
                W(a, 0x34) += n;
            }
            W(a, 0x30) += H(a, 0x50) << 12;
            p = r;
            if (a[0x5F] == 0) {
                s16 w;
                if (H(a, 0x44) >= 0) {
                    w = U(a, 0x80);
                } else {
                    w = -U(a, 0x80);
                }
                if (f_ResolveActorRadialTerrainContact(a, w, 0, H(p, 0)) != 0) {
                    a[0x5F] = a[0xBE] | 4;
                }
            }
            func_80116CB0(a);
            if (f_ResolveActorAreaPlanePosition(a) < 0) {
                H(q, 4) = 0;
            }
            H(a, 0x56) = f_StepWrappedAngleToward(H(q, 0), H(a, 0x56), 0x20);
            k = ((u16)f_IntegerSquareRootRounded((H(q, 6) - H(a, 0x2E)) * (H(q, 6) - H(a, 0x2E)) +
                                    (H(q, 8) - H(a, 0x32)) * (H(q, 8) - H(a, 0x32)) +
                                    (H(q, 0xA) - H(a, 0x36)) * (H(q, 0xA) - H(a, 0x36))) << 10) / H(a, 0x84);
            if (a[0xBE] != 0) {
                H(a, 0x58) -= k;
            } else {
                H(a, 0x58) += k;
            }
            if (k != 0) {
                H(q, 0xC) += k;
                if (H(q, 0xC) > 0xC00) {
                    f_PlaySoundEffect(0x8E, 0, 0);
                    H(q, 0xC) = 0;
                }
            }
            if ((a[0x5F] & 4) || H(q, 4) == 0) {
                a[0] = 2;
                a[4] = 2;
                a[6] = 0;
            } else {
                H(q, 4)--;
            }
            break;
        case 1:
            H(a, 0x40) = 0x14;
            a[5]++;
            if (a[0x2B] != 0) {
                H(a, 0x44) = 0;
            }
            a[0x46] = a[0x2B];
            goto done;
        }
    done:
        a[0x29] = 0;
        a[0x5F] = 0;
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        f_UpdateActorScaledOffsetModelTransforms(a);
            break;
        }
            a[1] = 1;
            f_QueueClass2Or9ActorForRender(a);
            f_UpdateActorScaledOffsetModelTransforms(a);
            k2 = ((u16)f_IntegerSquareRootRounded((H(q, 6) - H(a, 0x2E)) * (H(q, 6) - H(a, 0x2E)) +
                                    (H(q, 8) - H(a, 0x32)) * (H(q, 8) - H(a, 0x32)) +
                                    (H(q, 0xA) - H(a, 0x36)) * (H(q, 0xA) - H(a, 0x36))) << 10) / H(a, 0x84);
            H(a, 0x58) -= k2;
            if (k2 != 0) {
                H(q, 0xC) += k2;
                H(q, 0x10) += k2;
                if (H(q, 0xC) > 0xC00) {
                    f_PlaySoundEffect(0x8E, 0, 0);
                    H(q, 0xC) = 0;
                }
                if (H(q, 0x10) > 0x400) {
                    H(q, 0x10) = 0;
                    v[0].hi = U(a, 0x2E);
                    v[1].hi = U(a, 0x32) + U(a, 0x84);
                    v[2].hi = U(a, 0x36);
                    f_SpawnTransientEffectAtFixedPosition(0xC00, v, -0x50);
                }
                H(a, 0x56) = f_CalculateYawFromPositionToPoint(a + 0x2C, H(q, 6), H(q, 0xA));
            }
            U(q, 6) = U(a, 0x2E);
            U(q, 8) = U(a, 0x32);
            U(q, 0xA) = U(a, 0x36);
        break;
    case 2:
        switch (a[6]) {
        case 0:
            f_SpawnTransientEffectAtFixedPosition(0xC01, a + 0x2C, -0x50);
            f_SpawnTransientEffectAtFixedPosition(0xC06, a + 0x2C, -0x50);
            f_PlaySoundEffect(0x8D, 0, 0);
            a[6]++;
            break;
        case 1:
        case 2:
            a[6]++;
            break;
        case 3:
            a[4] = 3;
            break;
        }
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        f_UpdateActorScaledOffsetModelTransforms(a);
        break;
    case 3:
        if (a[3] == 0) {
            D_1F80025A--;
        }
        f_DestroyActor(a);
        break;
    }
}

typedef struct { s16 x, y, z; } SVecS;
extern SVecS g_ScratchVectorA_SVecS;
extern SVecS g_ScratchVectorB_SVecS;
void f_UpdateEvilPigBattleProjectile(u8 *a);
/* Allocates the shared Evil Pig projectile, selects its mode and direction, seeds its position from the Pig
 * model or actor origin, and returns the new actor. */
u8 *f_SpawnEvilPigBattleProjectile(u8 *a, s32 kind, s32 dir)
{
    u8 *p = f_AllocateActorRecordByType(1, 2, 0);
    SVecS *v;
    SVecS *w;

    if (p == NULL) {
        return NULL;
    }
    *(void **)(p + 0x1C) = f_UpdateEvilPigBattleProjectile;
    p[2] = 0x4F;
    p[3] = kind;
    if ((kind & 0xFF) == 0) {
        v = &g_ScratchVectorA_SVecS;
        w = &g_ScratchVectorB_SVecS;
        g_ScratchVectorA_SVecS.x = -0x1F4;
        v->y = 0;
        v->z = 0;
        ApplyMatrixSV(*(u8 **)(a + 0xE4) + 0x18, v, w);
        *(u16 *)(p + 0x2E) = *(u16 *)(*(u8 **)(a + 0xE4) + 0x2C) + g_ScratchVectorB_SVecS.x;
        *(u16 *)(p + 0x32) = *(u16 *)(*(u8 **)(a + 0xE4) + 0x30) + w->y;
        *(u16 *)(p + 0x36) = *(u16 *)(*(u8 **)(a + 0xE4) + 0x34) + w->z;
        if (dir != 0) {
            *(s16 *)(p + 0x44) = -0x100;
            p[0xBE] = 1;
        } else {
            *(s16 *)(p + 0x44) = 0x100;
            p[0xBE] = 0;
        }
        D_1F80025A++;
    } else {
        *(u16 *)(p + 0x2E) = *(u16 *)(a + 0x2E);
        *(u16 *)(p + 0x32) = *(u16 *)(a + 0x32);
        *(u16 *)(p + 0x36) = *(u16 *)(a + 0x36);
    }
    p[0x2A] = a[0x2A];
    return p;
}

extern s32 D_8012460C[];
void func_80117720(u8 *a)
{
    f_SetActorPartModel(*(void **)(a + 0xC0), 0xC, D_8012460C[a[0x5E] - 1]);
    f_PlaySoundEffect(0x8D, 0, 0);
}

u8 func_80117774(u8 *a)
{
    s16 *p = (s16 *)(a + 0x60);
    s16 v;
    if (a[0x5F] == 0) {
        if (*(s16 *)(a + 0x44) >= 0) {
            v = *(s16 *)(a + 0x80);
        } else {
            v = -*(s16 *)(a + 0x80);
        }
        if (f_ResolveActorRadialTerrainContact(a, v, 0, *p) != 0) {
            a[0x5F] = a[0xBE] | 4;
        }
    }
    return a[0x5F];
}

void func_80117800(void *arg0) {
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
    M2C_FIELD(arg0, s32 *, 0x30) = (s32) (M2C_FIELD(arg0, s32 *, 0x30) + (M2C_FIELD(arg0, s16 *, 0x50) << 0xC));
}

extern Range D_80124C94[];
extern Range D_80124CAC[];
extern Range D_80124CD0[];
extern Range D_80124D08[];
extern u8 *g_AreaVoiceDiscBaseSector;
void func_801178A0(s16 kind, s16 idx)
{
    Range *t;
    s32 n, base;
    u8 *p;
    switch (kind) {
    case 0:
        t = D_80124C94;
        n = 3;
        base = 0;
        break;
    case 1:
        t = D_80124CAC;
        n = 0x1B;
        base = 0x300;
        break;
    case 2:
        t = D_80124CD0;
        n = 0x1F;
        base = 0x1C8;
        break;
    case 3:
        t = D_80124D08;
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
extern M2C_UNK D_801246AC;
void func_80117988(void) {
    f_OpenSequencedMusicSlot(0xA, &D_801246AC, 0x10, g_ResidentMusicVabId);
}

/* func_801180E8, inlined */
static inline u8 inl_801180E8(u8 *a)
{
    s16 ang;
    if (a[0x29] == 0) {
        if (a[0xBE] == 0) {
            ang = *(u16 *)(a + 0x60);
        } else {
            ang = *(u16 *)(a + 0x60) + 0x800;
        }
        a[0x29] = f_ProbeActorTerrainAtOffset(a, 0, 0, ang);
        if (a[0x29] != 0) {
            if (g_GroundFlags & 0x8000) {
                *(s16 *)(a + 0x40) = 0;
            }
            a[0x29] &= 1;
            if (a[0x29] != 0) {
                f_ApplyTerrainProfileOrientationToActor(a);
                *(u16 *)(a + 0x60) = g_GroundYaw;
            }
        }
    }
    return a[0x29];
}
/* func_801181AC, inlined */
static inline s32 inl_801181AC(u8 *a)
{
    s16 h = -0x1E;
    s16 ang;
    s16 d = 0x3C;
    if (a[0xBE] == 0) {
        ang = *(u16 *)(a + 0x60);
    } else {
        ang = *(u16 *)(a + 0x60) + 0x800;
    }
    if (f_ResolveActorRadialTerrainContact(a, d, h, ang) == 0 && f_ResolveActorRadialTerrainContact(a, d, (s16)(0x64 - h), ang) == 0) {
        return 0;
    }
    a[0x5F] = 1;
    return 1;
}
/* Lifecycle for the Last Pig-specific projectile, including terrain-aware movement, presentation, and
 * cleanup. */
void f_UpdateLastEvilPigBattleProjectile(u8 *a)
{
    s16 v;
    s32 w;
    s16 t;
    u8 *o;
    u16 b;

    switch (a[4]) {
    case 0:
        a[0xB] = 0xFF;
        *(u16 *)(a + 0xB8) = 0x200;
        *(s16 *)(a + 0x80) = 0xF;
        *(s16 *)(a + 0x82) = 0x1E;
        a[0x29] = 0;
        a[0x5F] = 0;
        a[0x5E] = 0;
        a[0] = 1;
        *(s16 *)(a + 0x64) = 0;
        *(s16 *)(a + 0x66) = 0;
        *(s16 *)(a + 0x40) = 0x140;
        v = (u32)(*(u16 *)(a + 0xB8) * 5) >> 5;
        *(s16 *)(a + 0x86) = v;
        *(s16 *)(a + 0x84) = v;
        func_80041AC0(a);
        *(u16 *)(a + 0x4A) = 0;
        o = f_SpawnTransientEffect(0xC02, 0);
        if (o != NULL) {
            *(u8 **)(o + 0x10) = a;
            *(u8 **)(a + 0x10) = o;
            a[4] = 1;
        } else {
            *(u8 **)(a + 0x10) = NULL;
            a[4] = 3;
        }
        break;
    case 1:
        if (D_1F800259 != 0) {
            a[0] = 2;
            a[4] = 2;
        } else if (g_UsingItem == 0) {
            switch (a[5]) {
            case 0:
                w = *(s16 *)(a + 0x44);
                if (w < 0) {
                    w = -w;
                }
                w += 0x80;
                if ((s16)w >= 0x301) {
                    t = 0x300;
                } else {
                    t = w;
                }
                if (a[0xBE] == 0) {
                    *(s16 *)(a + 0x44) = t;
                } else {
                    *(s16 *)(a + 0x44) = -t;
                }
                *(u16 *)(a + 0x4A) += 0x300;
                if (*(s16 *)(a + 0x4A) >= 0x2001) {
                    *(u16 *)(a + 0x4A) = 0x2000;
                }
                *(s32 *)(a + 0x30) += *(s16 *)(a + 0x4A) << 8;
                inl_801181AC(a);
                if ((a[0x5F] | a[0x5E]) == 0) {
                    func_80041A1C(a, 1);
                }
                if (func_80041AC0(a) < 0) {
                    *(s16 *)(a + 0x40) = 0;
                }
                if (inl_801180E8(a) != 0) {
                    *(u16 *)(a + 0x4A) = 0;
                    a[5]++;
                }
                break;
            case 1:
                w = *(s16 *)(a + 0x44);
                if (w < 0) {
                    w = -w;
                }
                w += 0x200;
                if ((s16)w >= 0x1C01) {
                    t = 0x1C00;
                } else {
                    t = w;
                }
                if (a[0xBE] == 0) {
                    *(s16 *)(a + 0x44) = t;
                } else {
                    *(s16 *)(a + 0x44) = -t;
                }
                inl_801181AC(a);
                if ((a[0x5F] | a[0x5E]) == 0) {
                    func_80041A1C(a, 0);
                }
                if (func_80041AC0(a) < 0) {
                    *(s16 *)(a + 0x40) = 0;
                }
                *(u16 *)(a + 0x32) += 0xA;
                if (inl_801180E8(a) == 0) {
                    *(u16 *)(a + 0x32) += 0x14;
                }
                break;
            }
            if (*(s16 *)(a + 0x40) == 0) {
                a[0] = 2;
                a[4] = 2;
            } else {
                if (!(--*(s16 *)(a + 0x40) & 0x1F)) {
                    f_PlaySoundEffect(0x8C, 0, 0);
                }
                *(u16 *)(a + 0xB8) += 0x20;
                if (*(u16 *)(a + 0xB8) >= 0x1401) {
                    *(u16 *)(a + 0xB8) = 0x1400;
                }
            }
            b = *(u16 *)(a + 0xB8);
            do {
                w = (b * 0xF) >> 9;
                *(s16 *)(a + 0x80) = w;
                *(s16 *)(a + 0x82) = w * 2;
            } while (0);
            w = (u32)(b * 5) >> 5;
            *(s16 *)(a + 0x86) = w;
            *(s16 *)(a + 0x84) = w;
        }
        a[0x29] = 0;
        a[0x5F] = 0;
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        break;
    case 2:
        o = *(u8 **)(a + 0x10);
        if (o != NULL) {
            o[4] = 2;
            *(u8 **)(a + 0x10) = NULL;
            break;
        }
    case 3:
        D_1F80025A--;
        f_DestroyActor(a);
        break;
    }
}

extern SVec g_ScratchVectorB;
void f_UpdateLastEvilPigBattleProjectile(u8 *a);
/* Allocates the Last Pig-specific projectile at model part 1, copies the owning Pig's area-plane state, and
 * returns the new actor. */
u8 *f_SpawnLastEvilPigBattleProjectile(u8 *a)
{
    u8 *p = f_AllocateActorRecordByType(1, 2, 0);
    SVec *v;
    SVec *w;

    if (p == NULL) {
        return NULL;
    }
    v = &g_ScratchVectorA;
    *(void **)(p + 0x1C) = f_UpdateLastEvilPigBattleProjectile;
    p[2] = 0x55;
    w = &g_ScratchVectorB;
    p[3] = 0;
    g_ScratchVectorA.x = 0x12C;
    v->y = 0;
    v->z = 0;
    ApplyMatrixSV(*(u8 **)(a + 0xC4) + 0x18, v, w);
    *(u16 *)(p + 0x2E) = *(u16 *)(*(u8 **)(a + 0xC4) + 0x2C) + g_ScratchVectorB.x;
    *(u16 *)(p + 0x32) = *(u16 *)(*(u8 **)(a + 0xC4) + 0x30) + w->y;
    *(u16 *)(p + 0x36) = *(u16 *)(*(u8 **)(a + 0xC4) + 0x34) + w->z;
    p[0x2A] = a[0x2A];
    p[0xBE] = a[0xBE];
    D_1F80025A++;
    return p;
}

#define gte_ldv0m(p) __asm__ volatile("lwc2	$0, %0;" "lwc2	$1, %1" : : "m"(((s32 *)(p))[0]), "m"(((s32 *)(p))[1]))
u8 func_801180E8(u8 *a)
{
    s16 ang;
    if (a[0x29] == 0) {
        if (a[0xBE] == 0) {
            ang = *(u16 *)(a + 0x60);
        } else {
            ang = *(u16 *)(a + 0x60) + 0x800;
        }
        a[0x29] = f_ProbeActorTerrainAtOffset(a, 0, 0, ang);
        if (a[0x29] != 0) {
            if (g_GroundFlags & 0x8000) {
                *(s16 *)(a + 0x40) = 0;
            }
            a[0x29] &= 1;
            if (a[0x29] != 0) {
                f_ApplyTerrainProfileOrientationToActor(a);
                *(u16 *)(a + 0x60) = g_GroundYaw;
            }
        }
    }
    return a[0x29];
}

s32 func_801181AC(u8 *a)
{
    s16 h = -0x1E;
    s16 ang;
    s16 d = 0x3C;
    if (a[0xBE] == 0) {
        ang = *(u16 *)(a + 0x60);
    } else {
        ang = *(u16 *)(a + 0x60) + 0x800;
    }
    if (f_ResolveActorRadialTerrainContact(a, d, h, ang) == 0 && f_ResolveActorRadialTerrainContact(a, d, (s16)(0x64 - h), ang) == 0) {
        return 0;
    }
    a[0x5F] = 1;
    return 1;
}
