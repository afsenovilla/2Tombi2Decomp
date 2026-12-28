#include "common.h"
#include "game.h"
#include "m2c.h"
#include "gte.h"
#include "psyq/gtemac.h"

extern s8 D_800BF808_c1f7[];
extern u16 D_800E7E68;
typedef struct { u8 pad[0x104]; u8 *s[16]; } TrolleyMenuText;
extern TrolleyMenuText D_800A2854;
typedef struct { s16 x, y, w, h; } TrolleyMenuRect;

s32 func_0x8010a32c(void) {
    u8 *strs[4];
    s32 ys[4];
    s32 xs[4];
    TrolleyMenuRect r;
    s32 i;
    s32 m;
    u8 sel;

    if (D_800E7E68 & 0x4000) {
        return *(u8 *)D_800BF808_c1f7 + 1;
    }
    if (D_800E7E68 & 0x1000) {
        return 1;
    }
    if (D_800E7E68 & 0x40) {
        if (*(u8 *)D_800BF808_c1f7 < 2) {
            *(u8 *)D_800BF808_c1f7 = *(u8 *)D_800BF808_c1f7 + 1;
            func_80074590(0x15, 0, 0);
        }
    } else if (D_800E7E68 & 0x10) {
        if (*(u8 *)D_800BF808_c1f7 != 0) {
            *(u8 *)D_800BF808_c1f7 = *(u8 *)D_800BF808_c1f7 - 1;
            func_80074590(0x15, 0, 0);
        }
    }
    ys[0] = 0x70;
    ys[1] = 0x84;
    ys[2] = 0x98;
    strs[0] = D_800A2854.s[12];
    strs[1] = D_800A2854.s[13];
    strs[2] = D_800A2854.s[14];
    func_800793C4(strs, 3, xs);
    if (xs[0] < xs[1]) {
        m = xs[2];
        if (xs[0] < m) {
            m = xs[0];
        }
    } else {
        m = xs[2];
        if (xs[1] < m) {
            m = xs[1];
        }
    }
    for (i = 0; i < 3; i++) {
        s16 x = m;

        sel = *(u8 *)D_800BF808_c1f7;
        func_80079374(x, (s16)ys[i], (sel == i) * 2, strs[i], 0);
    }
    func_8007E998(m - 0x10, ys[*(u8 *)D_800BF808_c1f7] + 4, 0);
    r.x = m - 0x20;
    r.w = (0xA0 - m) * 2 + 0x30;
    r.h = 0x40;
    r.y = ys[0] - 4;
    func_8005019C(&r, 0, 1, 1);
    return 0;
}

s32 f_UpdateKujaraWashingRetryMenu(void) {
    u8 *strs[4];
    s32 ys[4];
    s32 xs[4];
    TrolleyMenuRect r;
    s32 i;
    s32 k;
    u8 sel;

    if (D_800E7E68 & 0x4000) {
        return *(u8 *)D_800BF808_c1f7 + 1;
    }
    if (D_800E7E68 & 0x40) {
        if (*(u8 *)D_800BF808_c1f7 == 0) {
            *(u8 *)D_800BF808_c1f7 = *(u8 *)D_800BF808_c1f7 + 1;
            func_80074590(0x15, 0, 0);
        }
    } else if (D_800E7E68 & 0x10) {
        if (*(u8 *)D_800BF808_c1f7 != 0) {
            *(u8 *)D_800BF808_c1f7 = *(u8 *)D_800BF808_c1f7 - 1;
            func_80074590(0x15, 0, 0);
        }
    }
    strs[0] = D_800A2854.s[0];
    func_800793C4(strs, 1, xs);
    i = 0;
    func_80079374((s16)xs[0], 0x70, i, strs[0], 0);
    r.y = 0x6C;
    ys[0] = 0x84;
    ys[1] = 0x98;
    r.x = xs[0] - 0x10;
    r.w = (0xA0 - xs[0]) * 2 + 0x20;
    strs[0] = D_800A2854.s[1];
    strs[1] = D_800A2854.s[2];
    k = func_800793C4(strs, 2, xs);
loop:
    do {
        sel = *(u8 *)D_800BF808_c1f7;
        func_80079374((s16)xs[i], (s16)ys[i], (sel == i) * 2, strs[i], 0);
    } while (0);
    i++;
    if (i < 2) {
        goto loop;
    }
    func_8007E998(k, ys[*(u8 *)D_800BF808_c1f7] + 4, 0);
    r.h = 0x40;
    func_8005019C(&r, 0, 1, 1);
    return 0;
}

extern u8 *D_1F800138_5432;
extern u8 D_1F800136;
extern u8 D_1F800137;
extern u8 D_800BF808[];
extern u8 D_800BF9C9;
void func_8010A704(void)
{
    u8 *a = D_1F800138_5432;
    s32 r;
    u8 *g;
    u8 *st;

    switch (*(u16 *)(a + 0x50)) {
    case 0:
        (*(u16 *)(a + 0x50))++;
        D_1F800136 = 1;
        D_800BF808[0] = 0;
        break;
    case 1:
        r = func_0x8010a32c();
        if (r == 0) {
            break;
        }
        if (r == 2) {
            D_1F800137 = 2;
            D_800BF808[7] = 2;
            D_800BF808[5] = 3;
            D_800BF808[0x31] = 0;
            D_800BF9C9 = 0;
        } else if (r == 3) {
            D_1F800137 = 2;
            D_800BF808[0x31] = 3;
            D_800BF808[7] = 2;
            D_800BF808[5] = 0;
            *(s16 *)(D_800BF808 + 0x32) = 0x502;
            st = (u8 *)&D_800BF870;
            st[0x153] = 2;
            st[0x159] = 0;
        }
        D_1F800138_5432[0x6B] = 0;
        D_1F800136 = 0;
        *(u16 *)(D_1F800138_5432 + 0x50) = 0;
        break;
    }
}

void f_RestartKujaraWashingMinigame(void)
{
    u8 *s;

    D_1F800137 = 2;
    s = D_800BF808;
    s[7] = 2;
    s[5] = 3;
    s[0x31] = 0;
}

void f_ExitKujaraWashingMinigame(void)
{
    u8 *s;

    D_1F800137 = 2;
    s = D_800BF808;
    s[7] = 2;
    s[0x31] = 3;
    s[5] = 0;
    *(s16 *)(s + 0x32) = 0x502;
}

extern u8 D_800BF8CD;
#define H(p,o) (*(s16 *)((u8 *)(p) + (o)))
#define U(p,o) (*(u16 *)((u8 *)(p) + (o)))
void func_8010A854(u8 *a) {
    u8 *e = D_800BF808;
    u8 *g;
    u16 y;
    if (e[0xE] != 0) {
        if (a[0] == 2) {
            return;
        }
        y = U(e,0xA);
        if (e[0xF] != 0) {
            if (e[0xF] != 2) {
                return;
            }
            if (D_800BF8CD != 0xFF) {
                if (H(a,0x2E) <= 0x2D2B) {
                    H(a,0x2E) = 0x2D2B;
                }
                if (H(a,0x36) >= 0x4B34) {
                    H(a,0x36) = 0x4B34;
                }
            }
        }
        if (a[0x145] & 1) {
            return;
        }
        if (H(a,0x32) < (s16)y - H(a,0x62)) {
            return;
        }
        H(a,0x32) = y - U(a,0x62);
        func_80022C78(a);
    } else {
        g = (u8 *)&D_800BF870;
        if ((u8)(g[1] - 1) < 3) {
            return;
        }
        if (D_1F800137 != 0) {
            return;
        }
        if (((s8 *)e)[5] != 0) {
            return;
        }
        if (H(a,0x6A) & 0x8000) {
            e[0x16] = 0;
            if ((U(a,0x6A) & 0xF00) == 0x700) {
                a[0] = 3;
                a[4] = 2;
                H(a,0x6A) = 0;
                a[5] = 5;
                a[6] = 0;
                a[7] = 0;
            }
            return;
        }
        if (U(g,0x5E6) & 0x20) {
            return;
        }
        if (U(a,0x17E) & 0x640) {
            return;
        }
        if (H(a,0x36) < 0x1929) {
            return;
        }
        if (a[0x177] & 2) {
            return;
        }
        if (g[0x265] == 0 && func_80022D08(a, 0, 1, 1) != 0) {
            a[7] = 0;
        } else {
            a[7] = 1;
        }
        a[4] = 2;
        a[5] = 6;
        a[6] = 0;
        a[0] |= 8;
    }
}

extern s32 D_1F80009C_baed;
s32 func_8010AA70(u8 *a, u8 *b)
{
    s32 r = func_8001F40C(a, b, 1);
    s32 x, z;

    if (r < 0) {
        return 0;
    }
    func_8001FF7C(a, b, r, 1);
    if (*(u16 *)(a + 0x17E) & 0x200) {
        return 0;
    }
    x = (func_80083F50(D_1F80009C_baed) * (M2C_FIELD(a, s16 *, 0x80) + M2C_FIELD(b, s16 *, 0x80))) >> 0xC;
    z = (func_80083E80(D_1F80009C_baed) * (M2C_FIELD(a, s16 *, 0x80) + M2C_FIELD(b, s16 *, 0x80))) >> 0xC;
    if (b[0x5F] == 0) {
        M2C_FIELD(b, u16 *, 0x2E) = M2C_FIELD(a, u16 *, 0x2E) - x;
        M2C_FIELD(b, u16 *, 0x36) = M2C_FIELD(a, u16 *, 0x36) + z;
    } else if (!(a[0] & 4)) {
        M2C_FIELD(a, u16 *, 0x2E) = M2C_FIELD(b, u16 *, 0x2E) + x;
        M2C_FIELD(a, u16 *, 0x36) = M2C_FIELD(b, u16 *, 0x36) - z;
    }
    a[0x2B] = D_1F80009C_baed >> 4;
    return 1;
}

#define H(p, o) (*(s16 *)((u8 *)(p) + (o)))
#define U(p, o) (*(u16 *)((u8 *)(p) + (o)))
extern s8 D_1F80009C[];
void func_8010ABA0(u8 *a, u8 *b) {
    s32 r;

    if (D_1F800137 != 0) {
        return;
    }
    if (U(a, 0x17E) & 0x200) {
        return;
    }
    if (U(a, 0x17E) & 0x8000) {
        func_8001F830(a, b);
        return;
    }
    r = func_8001F40C(a, b, 1);
    if (r < 0) {
        return;
    }
    if (a[0x144] == 1) {
        if (a[0x61] & 1) {
            if (b[0] & 2) {
                return;
            }
            r = (*(s32 *)D_1F80009C);
            b[0] = 3;
            b[4] = 2;
            b[5] = 0;
            b[6] = 0;
            r >>= 4;
            b[0x2B] = r;
            return;
        }
        if (r < 2) {
            func_8001FDB4(b, -0x7FFB, 3, 0x20);
            return;
        }
    } else if (a[0x144] == 2) {
        if (b[0] & 2) {
            return;
        }
        r = (*(s32 *)D_1F80009C);
        b[0] = 3;
        b[4] = 2;
        b[5] = 0;
        b[6] = 0;
        r >>= 4;
            b[0x2B] = r;
        return;
    }
    if (D_1F800137 != 0) {
        return;
    }
    if (a[0] & 6) {
        return;
    }
    if (b[0] & 2) {
        return;
    }
    if (func_80077768(H(a, 0x56), (s16)(*(s32 *)D_1F80009C), 0) != 0) {
        a[0x2B] = (*(s32 *)D_1F80009C) >> 4;
    } else {
        a[0x2B] = ((*(s32 *)D_1F80009C) + 0x800) >> 4;
    }
    a[4] = 2;
    a[5] = 2;
    a[0] = 3;
    a[6] = 0;
    H(a, 0x172) = 0x78;
}

extern s8 D_1F800182[];
extern void *D_1F800080;
extern u8 **D_1F800140;
extern u8 D_1F800146;
extern u8 **D_1F80014C;
extern u8 D_1F800152;
extern u8 D_800E7E80[];
#define CNT (*(u8 *)D_1F800182)
void *func_8010AD64(void) {
    u8 **m = D_1F800140;
    u8 **m2;
    u8 *o;
    u8 *e = D_800E7E80;
    void *r;
    u8 k;
    D_1F800080 = 0;
    CNT = D_1F800146;
    while (CNT != 0) {
        o = *m;
        CNT--;
        m++;
        if ((o[0] & 1) && o[0xC] == 9) {
            k = o[2];
            if ((u8)(k - 0x23) < 3) {
                if (func_8002300C(e, o, *(s16 *)(o + 0x80) * 3) != 0) {
                    do {
                        do {
                            CNT = 0;
                            D_1F800080 = o;
                            o[0x2B] = 2;
                        } while (0);
                    } while (0);
                }
            } else if (k == 6) {
                if (func_8002300C(e, o, (*(s16 *)(o + 0x80) * 35) / 10) != 0) {
                    CNT = 0;
                    D_1F800080 = o;
                    o[0x2B] = 2;
                }
            } else if (k == 1 || k == 0x17) {
                if (func_8002300C(e, o, *(s16 *)(o + 0x80) * 3) != 0) {
                    CNT = 0;
                    D_1F800080 = o;
                    o[0x2B] = 2;
                }
            }
        }
    }
    r = D_1F800080;
    if (r == 0) {
        m2 = D_1F80014C;
        CNT = D_1F800152;
        while (CNT != 0) {
            o = *m2;
            CNT--;
            m2++;
            if ((o[0] & 1) && o[2] == 0x32) {
                if (func_8002300C(e, o, *(s16 *)(o + 0x80)) != 0) {
                    D_1F800080 = o;
                    CNT = 0;
                    o[0x2B] = 2;
                }
            }
        }
        r = D_1F800080;
    }
    return r;
}

#define F16(p, o) M2C_FIELD(p, s16 *, o)
#define FU16(p, o) M2C_FIELD(p, u16 *, o)
static inline void land_inl(u8 *p, s32 y)
{
    M2C_FIELD(p, s32 *, 0x30) = y << 16;
    func_80022C78(p);
}
s32 func_8010AF84(u8 *a, u8 *b) {
    s16 dx, dz, dy, e, f;
    u16 h, bh, ah;
    u16 r;
    s32 ang, s, k, m1, t1, m2, t2, m3, t3;

    dx = FU16(a, 0x2E) - FU16(b, 0x2E);
    dz = FU16(a, 0x36) - FU16(b, 0x36);
    r = func_80084080(dx * dx + dz * dz);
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
    ang = func_80085690(-dz, dx);
    D_1F80009C_baed = ang;
    if (b[0x29] & 1) {
        if (!(a[0] & 4)) {
            m1 = (func_80083F50(ang) * (F16(a, 0x80) + F16(b, 0x80))) >> 12;
            t1 = func_80083E80(D_1F80009C_baed) * (F16(a, 0x80) + F16(b, 0x80));
            F16(a, 0x2E) = FU16(b, 0x2E) + m1;
            F16(a, 0x36) = FU16(b, 0x36) - (t1 >> 12);
        }
        if (e - dy >= 0x92) {
            a[0x60] = 1;
        }
        a[0x5F] = func_80077768((s16)D_1F80009C_baed, F16(a, 0x140), 1) + 2;
        return 1;
    }
    if (f < 0 && e - dy < 0x18) {
        if (a[0x145] & 1) {
            goto fail;
        }
        b[0x29] |= 1;
        land_inl(a, F16(b, 0x32) + f);
        return 2;
    }
    s = F16(a, 0x80) + F16(b, 0x80) - (s16)r;
    k = e - dy;
    if (s < k) {
        if (!(a[0] & 4)) {
            m2 = (func_80083F50(D_1F80009C_baed) * (F16(a, 0x80) + F16(b, 0x80))) >> 12;
            t2 = func_80083E80(D_1F80009C_baed) * (F16(a, 0x80) + F16(b, 0x80));
            F16(a, 0x2E) = FU16(b, 0x2E) + m2;
            F16(a, 0x36) = FU16(b, 0x36) - (t2 >> 12);
        }
        if (k >= 0x92) {
            a[0x60] = 1;
        }
        a[0x5F] = func_80077768((s16)D_1F80009C_baed, F16(a, 0x140), 1) + 2;
        return 1;
    }
    if (f <= 0) {
        if (a[0x145] & 1) {
            goto fail;
        }
        if (b[0x29] & 1) {
            goto fail;
        }
        b[0x29] |= 1;
        land_inl(a, F16(b, 0x32) + f);
        return 2;
    }
    if (!(b[0x29] & 0x80) && a[0x78] == 0 && a[0x164] == 0 && F16(a, 0x44) != 0) {
        if (F16(a, 0x44) >= 0) {
            D_1F80009C_baed = F16(a, 0x140) + 0x800;
        } else {
            D_1F80009C_baed = F16(a, 0x140);
        }
    }
    if (!(a[0] & 4)) {
        m3 = (func_80083F50(D_1F80009C_baed) * (F16(a, 0x80) + F16(b, 0x80))) >> 12;
        t3 = func_80083E80(D_1F80009C_baed) * (F16(a, 0x80) + F16(b, 0x80));
        F16(a, 0x2E) = FU16(b, 0x2E) + m3;
        F16(a, 0x36) = FU16(b, 0x36) - (t3 >> 12);
    }
    return 3;
}

#define S_c10a(p, o) (*(s16 *)((u8 *)(p) + (o)))
#define W(p, o) (*(s32 *)((u8 *)(p) + (o)))
extern u8 D_800E7FF4;
extern u8 D_800BFAD6;
extern s32 D_1F80008C;
static inline s32 b424_near(u8 *a, u8 *b) {
    s16 dx = U(b, 0x2E) - U(a, 0x2E);
    s16 dz = U(b, 0x36) - U(a, 0x36);
    s16 k = 0x6E;
    s32 d = func_80084080(dx * dx + dz * dz);
    if ((u16)d > S_c10a(a, 0x80) + 0xDC) {
        return 0;
    }
    if ((u16)(U(a, 0x32) - U(b, 0x32) + (U(a, 0x84) + k)) > S_c10a(a, 0x86) + 0xDC) {
        return 0;
    }
    D_1F80008C = (s16)d;
    D_1F80009C_baed = func_80085690(-dz, dx);
    return 1;
}
void func_8010B424(u8 *a, u8 *b) {
    if (b[0x5E] != 0) {
        if (D_800E7FF4 & 8) {
            if (!b424_near(a, b)) {
                return;
            }
            func_80058304(a, 1);
            if (D_800BFAD6 == 0) {
                a[0x2B] = (D_1F80009C_baed + 0x800) >> 4;
                func_80022D08(a, b, 1, 0);
            }
        } else {
            if (func_8001F830(a, b)) {
                if (D_800BFAD6 == 0) {
                    a[0x2B] = D_1F80009C_baed >> 4;
                    func_80022D08(a, b, 1, 0);
                }
            }
            return;
        }
    }
    func_8001F830(a, b);
}

void func_8010B5E8(u8 *a, u8 *b)
{
    s32 temp_lo;
    s32 temp_s1;
    s32 temp_v0;
    u16 temp_v1;

    temp_v1 = *(u16 *)(a + 0x17E);
    if (!(temp_v1 & 0x200)) {
        if (temp_v1 & 0x8000) {
            func_8001F054(a, b);
            return;
        }
        temp_v0 = func_8001F40C(a, b, 0);
        if (temp_v0 >= 0) {
            if ((a[0x144] == 1) && (temp_v0 < 2)) {
                func_8001FDB4(b, -0x7FFC, 0x10, 0x1E);
                return;
            }
            temp_s1 = (s32) (func_80083F50(D_1F80009C_baed) * (M2C_FIELD(a, s16 *, 0x80) + M2C_FIELD(b, s16 *, 0x80))) >> 0xC;
            temp_lo = func_80083E80(D_1F80009C_baed) * (M2C_FIELD(a, s16 *, 0x80) + M2C_FIELD(b, s16 *, 0x80));
            M2C_FIELD(a, s16 *, 0x2E) = (s16) (M2C_FIELD(b, u16 *, 0x2E) + temp_s1);
            MEMBER_AT(s16, a, 0x36) = (s16) (M2C_FIELD(b, u16 *, 0x36) - (temp_lo >> 0xC));
            a[0x60] = 1;
            a[0x5F] = func_80077768((s16)D_1F80009C_baed, *(s16 *)(a + 0x140), 1) + 2;
        }
    }
}

extern u8 D_800BF840;
extern u16 D_1F80009C_baed_759c;
extern s16 D_1F80018C;
extern s16 D_1F80018E;
extern u16 D_1F80008C_7310;
void func_8010B724(u8 *a, u8 *b)
{
    s16 ang;
    s32 d;
    s32 k;
    s16 t;

    if (func_8002300C(a, b, *(s16 *)(b + 0x80) * 4) != 0) {
        ang = D_1F80009C_baed_759c + 0x800;
        b[0x2B] = 1;
        if (D_1F800137 == 0) {
            k = *(u16 *)(a + 0x140) - 0x400;
            d = func_80085690(-(s16)(*(u16 *)(b + 0x36) - *(u16 *)(a + 0x36)), (s16)(*(u16 *)(b + 0x2E) - *(u16 *)(a + 0x2E))) << 4;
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
        if (*(s16 *)(a + 0x80) + *(s16 *)(b + 0x80) + 0x50 >= D_1F80008C_7310) {
            b[0x2B] = 2;
            if (*(s16 *)(a + 0x80) + *(s16 *)(b + 0x80) >= D_1F80008C_7310 && !(a[0] & 4)) {
                s32 x = (func_80083F50(ang) * (*(s16 *)(a + 0x80) + *(s16 *)(b + 0x80))) >> 12;
                s32 z = func_80083E80(ang) * (*(s16 *)(a + 0x80) + *(s16 *)(b + 0x80));
                *(s16 *)(a + 0x2E) = *(s16 *)(b + 0x2E) + x;
                *(s16 *)(a + 0x36) = *(s16 *)(b + 0x36) - (z >> 12);
            }
        }
    }
}

extern u8 **D_1F800154;
extern u8 D_1F80015C;
extern u8 D_1F800183;
extern u8 D_1F800182_5650;
extern u8 D_1F800150;
extern u8 **D_1F80013C;
extern u8 D_1F800144;
#define TOWER_SCAN_LIST(e)                                          \
    {                                                    \
        u8 **m;                                          \
        u8 *o;                                           \
        D_1F800182_5650 = D_1F800150;                         \
        while (D_1F800182_5650 != 0) {                        \
            D_1F800182_5650--;                                \
        }                                                \
        m = D_1F80013C;                                  \
        D_1F800182_5650 = D_1F800144;                         \
        while (D_1F800182_5650 != 0) {                        \
            o = *m;                                      \
            D_1F800182_5650--;                                \
            m++;                                         \
            if ((o[0] & 1) && o[2] == 8) {               \
                func_8002423C(e, o);                     \
            }                                            \
        }                                                \
    }
void func_8010B930(void)
{
    u8 **l = D_1F800154;
    u8 *e;
    D_1F800183 = D_1F80015C;
    while (D_1F800183 != 0) {
        e = *l;
        D_1F800183--;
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

void func_8010BB54(u8 *a, u8 *b)
{
    s16 dx = *(u16 *)(a + 0x2E) - *(u16 *)(b + 0x2E);
    s16 dz = *(u16 *)(a + 0x36) - *(u16 *)(b + 0x36);
    s32 d = func_80084080(dx * dx + dz * dz);
    s32 ang;

    if ((u16)d > *(s16 *)(a + 0x80) + *(s16 *)(b + 0x80)) {
        return;
    }
    if ((u16)((*(u16 *)(a + 0x32) - *(u16 *)(b + 0x32)) + (*(u16 *)(b + 0x84) + (*(u16 *)(a + 0x86) - *(u16 *)(a + 0x84)))) > *(s16 *)(a + 0x86) + *(s16 *)(b + 0x86)) {
        return;
    }
    a[0x2B] = 1;
    ang = func_80085690(-dz, dx);
    D_1F80009C_baed = ang;
    {
        s32 temp_s0 = (s32) (func_80083F50(ang) * (M2C_FIELD(a, s16 *, 0x80) + M2C_FIELD(b, s16 *, 0x80))) >> 0xC;
        s32 temp_lo = func_80083E80(D_1F80009C_baed) * (M2C_FIELD(a, s16 *, 0x80) + M2C_FIELD(b, s16 *, 0x80));
        u16 x = M2C_FIELD(b, u16 *, 0x2E);

        D_1F800182_5650 = 0;
        M2C_FIELD(a, s16 *, 0x2E) = (s16) (x + temp_s0);
        M2C_FIELD(a, s16 *, 0x36) = (s16) (M2C_FIELD(b, u16 *, 0x36) - (temp_lo >> 0xC));
    }
}

void func_8010BCB8(u8 *a, u8 *b, u8 *c)
{
    s16 dx = *(u16 *)(a + 0x2E) - *(u16 *)(c + 0x2C);
    s16 dz = *(u16 *)(a + 0x36) - *(u16 *)(c + 0x34);
    s32 d = func_80084080(dx * dx + dz * dz);
    s32 ang;

    if ((u16)d > *(s16 *)(a + 0x80) + *(s16 *)(b + 0x80)) {
        return;
    }
    if ((u16)((*(u16 *)(a + 0x32) - *(u16 *)(c + 0x30)) + (*(u16 *)(b + 0x84) + (*(u16 *)(a + 0x86) - *(u16 *)(a + 0x84)))) > *(s16 *)(a + 0x86) + *(s16 *)(b + 0x86)) {
        return;
    }
    ang = func_80085690(-dz, dx);
    D_1F80009C_baed = ang;
    if (b[0x5E] == 0) {
        s32 temp_s0 = (s32) (func_80083F50(ang) * (M2C_FIELD(a, s16 *, 0x80) + M2C_FIELD(b, s16 *, 0x80))) >> 0xC;
        s32 temp_lo = func_80083E80(D_1F80009C_baed) * (M2C_FIELD(a, s16 *, 0x80) + M2C_FIELD(b, s16 *, 0x80));
        u16 z;

        M2C_FIELD(a, s16 *, 0x2E) = (s16) (M2C_FIELD(c, u16 *, 0x2C) + temp_s0);
        z = M2C_FIELD(c, u16 *, 0x34);
        a[0x2B] = 1;
        M2C_FIELD(a, s16 *, 0x36) = (s16) (z - (temp_lo >> 0xC));
    } else {
        a[0x2B] = 0x80;
        b[0x2B] = 1;
        *(u8 **)(b + 0x10) = a;
    }
    D_1F800182_5650 = 0;
}

u8 func_8010BE54(u8 *a, s32 f)
{
    u8 **l;
    u8 *p;

    if (f != 0) {
        l = D_1F80014C;
        D_1F800182_5650 = D_1F800152;
        while (D_1F800182_5650 != 0) {
            p = *l;
            D_1F800182_5650--;
            l++;
            if (p[0] & 1) {
                if (p[2] == 0x3F) {
                    func_8010BCB8(a, p, *(u8 **)(p + 0xC8));
                } else if (p[2] == 0x18) {
                    func_8010BB54(a, p);
                }
            }
        }
    }
    l = D_1F800140;
    D_1F800182_5650 = D_1F800146;
    while (D_1F800182_5650 != 0) {
        p = *l;
        D_1F800182_5650--;
        l++;
        if ((p[0] & 1) && p[0xC] == 9 && func_80023A04(a, p, 0) >= 0) {
            a[0x2B] |= 1;
        }
    }
    return a[0x2B];
}

extern s32 D_1F800098;
#define F16(p, o) M2C_FIELD(p, s16 *, o)
#define FU16(p, o) M2C_FIELD(p, u16 *, o)
s32 func_8010BFAC(u8 *a, u8 *b, u8 *c) {
    s16 dx, dz, dy, e, f, v;
    u16 h, bh, ah;
    u16 r;
    s32 ang, s, t, m;

    if (F16(b, 0x62) == 0) {
        return func_8001EC3C(a, b);
    }
    dx = FU16(a, 0x2E) - FU16(c, 0x2C);
    dz = FU16(a, 0x36) - FU16(c, 0x34);
    r = func_80084080(dx * dx + dz * dz);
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
    ang = func_80085690(-dz, dx);
    s = F16(a, 0x80) + F16(b, 0x80) - (s16)r;
    D_1F80009C_baed = ang;
    if (s < e - dy || s < 3) {
        m = (func_80083F50(ang) * (F16(a, 0x80) + F16(b, 0x80))) >> 12;
        t = func_80083E80(D_1F80009C_baed) * (F16(a, 0x80) + F16(b, 0x80));
        F16(a, 0x2E) = FU16(c, 0x2C) + m;
        MEMBER_AT(s16, a, 0x36) = FU16(c, 0x34) - (t >> 12);
        a[0x60] = 1;
        a[0x5F] = func_80077768((s16)D_1F80009C_baed, F16(a, 0x140), 1) + 2;
        if (func_80077768(F16(a, 0x56), (s16)D_1F80009C_baed, 0) != 0) {
            if (b[0x5F] == 1) {
                if (a[4] == 1 && a[5] != 0x13) {
                    s32 d = D_1F80009C_baed;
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
                    s32 d2 = D_1F80009C_baed;
                    a[5] = 0x13;
                    a[6] = 0;
                    a[7] = 0;
                    a[0x2B] = d2 >> 4;
                    D_1F80009C_baed = (D_1F80009C_baed - 0x400) & 0xFFF;
                    if (D_1F80009C_baed < 0x800) {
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
        if (func_80055844() != 0) {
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
    func_80022C78(a);
    b[0x5E] = 0;
done:
    return 2;
}

#define H(p, o) (*(s16 *)((u8 *)(p) + (o)))
#define UH(p, o) (*(u16 *)((u8 *)(p) + (o)))
#define W(p, o) (*(s32 *)((u8 *)(p) + (o)))
extern u8 D_1F800253;
s32 func_8010C410(u8 *t, u8 *b)
{
    s16 dx = UH(t, 0x2E) - UH(b, 0x2E);
    s16 dz = UH(t, 0x36) - UH(b, 0x36);
    s32 dy;
    s32 h;
    s16 r;

    if ((u16)func_80084080(dx * dx + dz * dz) > H(t, 0x80) + H(b, 0x80)) {
        return -1;
    }
    dy = UH(t, 0x32) - UH(b, 0x32);
    h = UH(b, 0x84) + UH(t, 0x84);
    if ((u16)(dy + h) > H(t, 0x86) + H(b, 0x86)) {
        return -1;
    }
    if ((s16)dy < 0) {
        r = -h;
    } else {
        r = (UH(b, 0x86) - UH(b, 0x84)) + (UH(t, 0x86) - UH(t, 0x84));
    }
    dy = r;
    if (dy >= 0) {
        {
            s32 y = H(b, 0x32);
            D_1F800253 = 4;
            W(t, 0x30) = (y + dy) << 16;
        }
        if (t[0x145] == 1 && H(t, 0x4A) < 0) {
            H(t, 0x4A) = 0;
        }
        return 3;
    }
}

#define H(p, o) (*(s16 *)((u8 *)(p) + (o)))
#define U(p, o) (*(u16 *)((u8 *)(p) + (o)))
static inline s32 e814_hit(u8 *a, u8 *b)
{
    s16 dx = U(a, 0x2E) - (U(b, 0x2E) + U(b, 0x60));
    s16 dz = U(a, 0x36) - (U(b, 0x36) + U(b, 0x64));

    u16 d = func_80084080(dx * dx + dz * dz);
    u16 h;

    if (H(a, 0x80) + H(b, 0x80) < d) {
        return 0;
    }
    h = U(a, 0x86);
    return (u16)((U(a, 0x32) - (U(b, 0x32) + U(b, 0x62))) + (U(b, 0x84) + (h - U(a, 0x84)))) <= (s16)h + H(b, 0x86);
}
void func_8010C548(u8 *a, u8 *b)
{
    if (e814_hit(a, b)) {
        s16 ang;
        s32 t, u;
        if (b[0x5F] == 0) {
            ang = U(a, 0x60);
        } else {
            ang = U(a, 0x60) + 0x800;
        }
        t = (func_80083F50(ang) * (H(a, 0x80) + H(b, 0x80))) >> 12;
        u = func_80083E80(ang) * (H(a, 0x80) + H(b, 0x80));
        H(a, 0x2E) = t + (U(b, 0x2E) + U(b, 0x60));
        { s32 w = u >> 12; H(a, 0x36) = (U(b, 0x36) + U(b, 0x64)) - w; }
    }
}

extern s16 D_1F800150_058c;
extern u8 **D_1F800148;
void func_8010C6E0(void) {
    u8 **l = D_1F80013C;
    u8 *e;
    u8 **m;
    u8 *o;

    D_1F800183 = D_1F800144;
    if (D_1F800150_058c == 0) {
        return;
    }
    while (D_1F800183 != 0) {
        e = *l;
        D_1F800183--;
        l++;
        if (e[2] != 0x2E && e[0] != 2 && !(e[0] & 8)) {
            m = D_1F800148;
            D_1F800182_5650 = D_1F800150;
            while (D_1F800182_5650 != 0) {
                o = *m;
                D_1F800182_5650--;
                m++;
                if (o[0] & 1) {
                    switch (o[2]) {
                    case 12:
                        func_8010C548(e, o);
                        break;
                    case 3:
                    case 31:
                        func_8002421C(e, o);
                        break;
                    case 47:
                    case 48:
                        if (e[2] == 0x2D) {
                            break;
                        }
                        if (e[2] == 8) {
                            break;
                        }
                        if (e[2] == 0x21) {
                            if (func_80023A04(e, o, 0) >= 0) {
                                e[0] = 2;
                                e[4] = 2;
                                e[5] = 1;
                                e[6] = 0;
                            }
                        } else if (func_8002421C(e, o) == 2) {
                            e[0x29] = 1;
                        }
                        break;
                    case 65:
                        if (e[2] == 0x21 && func_800240FC(e, o) != 0) {
                            e[0] = 2;
                            e[4] = 2;
                            e[6] = 0;
                            if (o[0x5E] == 0) {
                                e[5] = 1;
                            } else {
                                e[5] = 2;
                            }
                        }
                        break;
                    case 68:
                        if (func_800240FC(e, o) != 0) {
                            if (D_800E7E80[0x78] == 0 || e != *(u8 **)(D_800E7E80 + 0x10)) {
                                if (e[4] < 3) {
                                    e[0] = 2;
                                    e[4] = 3;
                                }
                            }
                        }
                        break;
                    }
                }
            }
        }
    }
}

#define FU(p, o) (*(u16 *)((p) + (o)))
#define FS(p, o) (*(s16 *)((p) + (o)))
s32 func_8010C990(u8 *a, u8 *b, s32 flags)
{
    s16 dx, dz, dy, e, f;
    u16 h, bh, ah;
    u16 r;
    u16 ar, br;
    s16 s, k;
    s32 m, t;
    s32 ang;
    s32 mask;
    s32 v, w;

    dx = FU(a, 0x2E) - FU(b, 0x2E);
    dz = FU(a, 0x36) - FU(b, 0x36);
    mask = 0;
    r = func_80084080(dx * dx + dz * dz);
    ar = FU(a, 0x80);
    br = FU(b, 0x80);
    if (r > FS(a, 0x80) + FS(b, 0x80)) {
        return -1;
    }
    dy = FU(a, 0x32) - FU(b, 0x32);
    bh = FU(b, 0x84); ah = FU(a, 0x84); h = bh + FU(a, 0x86) - ah;
    if ((u16)(dy + h) > FS(a, 0x86) + FS(b, 0x86)) {
        goto retm1;
    }
    s = ar + br - r;
    if (dy < 0) {
        dy = -dy;
        e = h;
        f = -h;
    } else {
        f = e = ah + (FU(b, 0x86) - bh);
    }
    k = e - dy;
    ang = func_80085690(-dz, dx);
    {
        s32 q = FS(a, 0x44);
        D_1F80009C_baed = ang;
        if (q != 0) {
            mask = 1;
        }
    }
    if (FS(b, 0x44) != 0) {
        mask |= 2;
    }
    if (k < 0x14) {
        if (s < 0x61) {
        retm1:
            return -1;
        }
    } else if (s < k) {
        if (mask != 2) {
            {
                s32 m2 = (func_80083F50(ang) * (FS(a, 0x80) + FS(b, 0x80))) >> 12;
                s32 t2 = func_80083E80(D_1F80009C_baed) * (FS(a, 0x80) + FS(b, 0x80));
                FS(a, 0x2E) = FU(b, 0x2E) + m2;
                FS(a, 0x36) = FU(b, 0x36) - (t2 >> 12);
            }
        } else {
            {
                s32 m2 = (func_80083F50(ang) * (FS(a, 0x80) + FS(b, 0x80))) >> 12;
                s32 t2 = func_80083E80(D_1F80009C_baed) * (FS(a, 0x80) + FS(b, 0x80));
                FS(b, 0x2E) = FU(a, 0x2E) - m2;
                FS(b, 0x36) = FU(a, 0x36) + (t2 >> 12);
            }
        }
        if (a[2] == 8) {
            a[0x5F] = func_80077768((s16)D_1F80009C_baed, FS(a, 0x56), 1) + 2;
        } else {
            if (flags & 2) {
                v = func_80077768((s16)D_1F80009C_baed, FS(a, 0x60), 1) + 2;
                if (FS(a, 0x44) != 0) {
                    if (FS(a, 0x44) >= 0) {
                        w = 2;
                    } else {
                        w = 3;
                    }
                    if (v == w) {
                        a[0x5F] = v;
                    }
                } else {
                    a[0x5F] = func_80077768((s16)D_1F80009C_baed, FS(a, 0x60), 1) + 2;
                }
            } else {
                a[0x5F] = func_80077768((s16)D_1F80009C_baed, FS(a, 0x60), 1) + 2;
            }
        }
        if (flags & 2) {
            v = 3 - (a[0x5F] & 1);
            if (FS(b, 0x44) == 0) {
                b[0x5F] = v;
            } else if (FS(b, 0x44) >= 0) {
                if (v == 2) {
                    b[0x5F] = v;
                }
            } else {
                if (v == 3) {
                    b[0x5F] = v;
                }
            }
        } else {
            b[0x5F] = 3 - (a[0x5F] & 1);
        }
        if (a[2] == 0x2F) {
            if (b[2] != 0x30) {
                return 0;
            }
            a[0x5F] = 8;
        } else {
            if (a[2] != 0x30) {
                return 0;
            }
            if (b[2] == 0x2F) {
                b[0x5F] = 8;
            }
        }
        return 0;
    }
    if (f <= 0) {
        FS(a, 0x32) = FU(b, 0x32) + f;
        a[0x29] |= 0x80;
        if (!(flags & 1)) {
            b[0x29] |= 1;
        }
        return 2;
    }
    FS(b, 0x32) = FU(a, 0x32) - f;
    a[0x29] |= 1;
    b[0x29] |= 0x80;
    return 3;
}

#define F16_ea3e(p, o) (*(s16 *)((u8 *)(p) + (o)))
#define FU16_f30b(p, o) (*(u16 *)((u8 *)(p) + (o)))
#define BLK(a, ang) \
    (a)[0x2B] = (ang) >> 4; \
    (a)[0] = 2; \
    (a)[4] = 2; \
    (a)[5] = 2; \
    (a)[6] = 0
s32 func_8010CDEC(u8 *a, u8 *b)
{
    s16 dx, dz, dy, e, f;
    u16 h, bh, ah;
    u16 r;
    s16 s, k;
    s32 m, t;
    s32 ang;

    dx = FU16_f30b(a, 0x2E) - FU16_f30b(b, 0x2E);
    dz = FU16_f30b(a, 0x36) - FU16_f30b(b, 0x36);
    r = func_80084080(dx * dx + dz * dz);
    if (r > F16_ea3e(a, 0x80) + F16_ea3e(b, 0x80)) {
        return -1;
    }
    dy = FU16_f30b(a, 0x32) - FU16_f30b(b, 0x32);
    bh = FU16_f30b(b, 0x84); ah = FU16_f30b(a, 0x84); h = bh + FU16_f30b(a, 0x86) - ah;
    if ((u16)(dy + h) > F16_ea3e(a, 0x86) + F16_ea3e(b, 0x86)) {
        return -1;
    }
    s = FU16_f30b(a, 0x80) + FU16_f30b(b, 0x80) - r;
    if (dy < 0) {
        dy = -dy;
        e = h;
        f = -h;
    } else {
        f = e = ah + (FU16_f30b(b, 0x86) - bh);
    }
    k = e - dy;
    ang = func_80085690(-dz, dx);
    D_1F80009C_baed = ang;
    if (s < k) {
        if (s >= 0x29) {
            BLK(a, ang);
        } else {
            s32 d;
            m = (func_80083F50(ang) * (F16_ea3e(a, 0x80) + F16_ea3e(b, 0x80))) >> 12;
            t = func_80083E80(D_1F80009C_baed) * (F16_ea3e(a, 0x80) + F16_ea3e(b, 0x80));
            d = (s16)D_1F80009C_baed;
            F16_ea3e(a, 0x2E) = FU16_f30b(b, 0x2E) + m;
            F16_ea3e(a, 0x36) = FU16_f30b(b, 0x36) - (t >> 12);
            a[0x5F] = func_80077768(d, F16_ea3e(a, 0x60), 1) + 2;
        }
        return 0;
    }
    if (f <= 0) {
        {
            s32 v = a[0xBF] & 1;
            if (v != 0) {
                return v;
            }
        }
        if (k >= 0x29) {
            BLK(a, ang);
        } else {
            F16_ea3e(a, 0x32) = FU16_f30b(b, 0x32) + f;
            a[0x29] = 1;
        }
        return 2;
    }
    if (k >= 0x29) {
        BLK(a, ang);
    } else {
        F16_ea3e(a, 0x32) = FU16_f30b(b, 0x32) + f;
    }
    return 3;
}

extern u8 D_80140E38_20a1;
extern u8 **D_80140E3C_e8b9;
void func_8010D0C4(void)
{
    u8 **l;
    u8 **m;
    u8 *x;
    u8 *y;
    u8 n = D_80140E38_20a1;

    D_1F800183 = n;
    if (n < 2) {
        return;
    }
    l = D_80140E3C_e8b9;
    for (D_1F800183 = n - 1; D_1F800183 != 0; D_1F800183--) {
        x = *l++;
        if (x[0] & 1) {
            m = l;
            for (D_1F800182_5650 = D_1F800183; D_1F800182_5650 != 0;) {
                y = *m;
                D_1F800182_5650--;
                m++;
                if (!(y[0] & 1)) {
                    continue;
                }
                switch (x[2]) {
                case 0x2D:
                    switch (y[2]) {
                    case 8:
                    case 0x2F:
                    case 0x30:
                        func_8010CDEC(x, y);
                        break;
                    }
                    break;
                case 8:
                case 0x2E:
                    switch (y[2]) {
                    case 8:
                    case 0x2E:
                        func_8010C990(x, y, 0);
                        break;
                    case 0x2F:
                    case 0x30:
                        func_8010C990(x, y, 1);
                        break;
                    case 0x2D:
                        func_8010CDEC(y, x);
                        break;
                    }
                    break;
                case 0x2F:
                case 0x30:
                    switch (y[2]) {
                    case 0x2D:
                        func_8010CDEC(y, x);
                        break;
                    case 8:
                    case 0x2E:
                        func_8010C990(y, x, 1);
                        break;
                    case 0x2F:
                    case 0x30:
                        func_8010C990(x, y, 2);
                        break;
                    }
                    break;
                }
            }
        }
    }
}

void func_8010D308(void)
{
    u8 **l;
    u8 **m;
    u8 *a;
    u8 *b;

    u8 n = D_1F800144;
    D_1F800183 = n;
    if (n >= 2) {
        l = D_1F80013C;
        for (D_1F800183 = n - 1; D_1F800183 != 0; D_1F800183--) {
            a = *l++;
            if (a[0] != 2 && a[0] != 7) {
                D_1F800182_5650 = D_1F800183;
                m = l;
                while (D_1F800182_5650 != 0) {
                    b = *m;
                    D_1F800182_5650--;
                    m++;
                    if (b[0] != 2 && b[0] != 7) {
                        if (a[2] != 8) {
                            if (a[2] == 0x2D && b[2] == 8) {
                                func_80023A04(a, b, 2);
                            }
                        } else if (b[2] == 0x2D) {
                            func_80023A04(b, a, 2);
                        }
                    }
                }
            }
        }
    }
}

extern u16 D_800BFE56;
/* func_8010E7EC, inlined */
static inline void func_8010E7EC_inl(void *arg0, void *arg1) {
    if (!(M2C_FIELD(arg0, u16 *, 0x17E) & 0x200) && (func_80022F04(arg0, arg1) != 0) && !(M2C_FIELD(arg0, u8 *, 0) & 6)) {
        M2C_FIELD(arg0, s8 *, 0x2B) = (s8) (D_1F80009C_baed >> 4);
        func_80022D08(arg0, 0, 1, 1);
        func_80058304(arg0, 0);
        M2C_FIELD(arg1, s8 *, 0) = 2;
        M2C_FIELD(arg1, s8 *, 4) = 2;
        M2C_FIELD(arg1, s8 *, 5) = 0;
        M2C_FIELD(arg1, s8 *, 6) = 0;
    }
}
void func_8010D490(u8 *a)
{
    u8 **l = D_1F80013C;
    u8 *b;
    u16 f;

    D_1F800182_5650 = D_1F800144;
    while (D_1F800182_5650 != 0) {
        b = *l;
        D_1F800182_5650--;
        l++;
        if (!(b[0] & 1)) {
            continue;
        }
        if (b[0xC] == 9) {
            if (!(*(s16 *)(a + 0x17E) & 0x8200)) {
                func_8010B724(a, b);
            }
            continue;
        }
        switch (b[2]) {
        case 1:
            f = *(u16 *)(a + 0x17E);
            if (f & 0x200) {
                break;
            }
            if (f & 0x8000) {
                func_8001F830(a, b);
            } else if (func_80020364(a, b, 0x80) == 3) {
                b[0x5F] = func_80077768((s16)D_1F80009C_baed, *(s16 *)(a + 0x140), 1) + 2;
            }
            break;
        case 8:
            func_800205CC(a, b);
            break;
        case 0x2E:
            if (D_800BFE56 & 0x20) {
                func_80020364(a, b, 0x40);
            } else if (b[0] & 2) {
                func_80020364(a, b, 1);
            } else {
                func_80020364(a, b, 2);
            }
            break;
        case 0x2D:
            func_8010AA70(a, b);
            break;
        case 0x21:
            func_8010E7EC_inl(a, b);
            break;
        case 0x42:
            func_8010ABA0(a, b);
            break;
        case 0x32:
            func_8010B5E8(a, b);
            break;
        case 0x50:
            func_80020364(a, b, 0);
            break;
        }
    }
}

extern u8 *D_1F800184;
extern s32 func_8010AF84();
void func_8010D720(u8 *a)
{
    u8 **l;
    u8 *b;

    l = D_1F800148;
    D_1F800182_5650 = D_1F800150;
    while (D_1F800182_5650 != 0) {
        b = *l;
        D_1F800182_5650--;
        l++;
        if (!(b[0] & 1)) {
            continue;
        }
        switch (b[2]) {
        case 3:
            func_8010BFAC(a, b, W(b, 0xC0));
            break;
        case 0xE:
        case 0xF:
            func_8001FAE0(a, b);
            break;
        case 0xC:
            func_80020868(a, b);
            break;
        case 0x12:
            func_8002311C(a, b);
            break;
        case 0x44:
            if (!(b[0] & 2) && func_80022F04(a, b) != 0) {
                if (D_800BF808[0xE] == 0 || a[0x164] == 4) {
                    do { b[0x29] = 1; } while (0);
                } else if (H(b, 0x32) > H(a, 0x32)) {
                    UH(a, 0x32) = UH(b, 0x32);
                }
            }
            break;
        case 0x18:
            func_80020B08(a, b);
            break;
        case 0x1F:
            func_80023764(a, b);
            break;
        case 0x2F:
        case 0x30:
            {
                u8 s = b[0x29];
                if (func_8010AF84(a, b) == 1) {
                    if (W(a, 0x158) != 0) {
                        break;
                    }
                    if (b[2] == 0x30) {
                        break;
                    }
                    if (b[0x29] & 1) {
                        break;
                    }
                    if ((a[0x5F] & 1) == a[0x147] && a[0x46] == 0xC6) {
                        a[0x5F] |= 8;
                        b[0x5F] = b[0x5F] | ((3 - (a[0x5F] & 1)) << 4) | 0x80;
                        D_800BF808[0x16] = 0;
                    }
                }
                b[0x29] |= s;
            }
            break;
        case 0x38:
            {
                u16 t;
                if ((u16)(UH(a, 0x36) - UH(b, 0x36) + (UH(a, 0x80) + UH(b, 0x80))) > H(a, 0x82) + H(b, 0x82)) {
                    break;
                }
                if ((u16)(UH(a, 0x2E) - UH(b, 0x2E) + 0x258) >= 0x4B1) {
                    break;
                }
                if ((u16)(UH(a, 0x32) - UH(b, 0x32) + (UH(a, 0x84) + UH(b, 0x84))) > H(a, 0x86) + H(b, 0x86)) {
                    break;
                }
                b[0x2B] = 1;
                if (D_1F800137 != 0) {
                    break;
                }
                D_1F80018E = -0x3F00;
                t = UH(a, 0x140);
                D_1F800184 = b;
                D_800BF808[0x38] = 0x4A;
                D_1F80018C = t - 0x400;
            }
            break;
        case 0x41:
            func_8010B424(a, b);
            break;
        case 9:
        case 0x32:
            func_8001FC50(a, b);
            break;
        case 0x67:
            {
                s16 dx = UH(a, 0x2E) - UH(b, 0x2E);
                s16 dz = UH(a, 0x36) - UH(b, 0x36);
                u16 d = func_80084080(dx * dx + dz * dz);
                if (d > H(a, 0x80) + 0xC8) {
                    break;
                }
                if ((u16)(UH(a, 0x84) + (UH(a, 0x32) - UH(b, 0x32) + 0x140)) > H(a, 0x86) + 0x140) {
                    break;
                }
                {
                    u8 one = 1;
                    {
                        u8 *q = b;
                        do { q[0x29] = one; } while (0);
                    }
                }
                func_8001F830(a, b);
            }
            break;
        case 0x5B:
            func_8010C410(a, b);
            break;
        }
    }
}

extern u8 *D_800F2738;
/* func_8010EC7C, inlined */
static inline void func_8010EC7C_inl(s32 arg0, u8 *arg1) {
    s32 var_v0;

    if (func_80022F04(arg0, arg1) != 0) {
        if (*arg1 & 0xA) {
            var_v0 = func_8001E860(arg0, arg1, 0, 0);
        } else {
            var_v0 = func_8001DC9C(arg0, arg1, 0, 1);
        }
        if (!(var_v0 & 0x80)) {
            D_1F800182_5650 = 0;
        }
    }
}
/* func_8010EA50, inlined */
static inline void func_8010EA50_inl(void *arg0, s8 *arg1)
{
    if (func_80022F04(arg0, arg1) != 0) {
        if (!(func_8001DC9C(arg0, arg1, 0, 4) & 4)) {
            arg1[0x2B] = 10;
        }
        D_1F800182_5650 = 0;
    }
}
void func_8010DB50(void)
{
    u8 *a;
    u8 **p;
    u8 *b;
    if (*(s16 *)&D_1F800144 == 0) {
        return;
    }
    for (a = D_800F2738; a != NULL; a = *(u8 **)(a + 0x24)) {
        if ((a[0] & 1) && a[0x2B] == 0) {
            p = D_1F80013C;
            D_1F800182_5650 = D_1F800144;
            while (D_1F800182_5650 != 0) {
                b = *p;
                D_1F800182_5650--;
                p++;
                if (b[0] & 1) {
                    switch (b[2]) {
                    case 8:
                        func_80021394(a, b, 0x100);
                        break;
                    case 0x2D:
                        func_8010EA50_inl(a, b);
                        break;
                    case 0x42:
                        func_8010EC7C_inl((s32)a, b);
                        break;
                    case 0x2E:
                        if (D_800BFE56 & 0x20) {
                            func_8010EC7C_inl((s32)a, b);
                        } else {
                            func_800216B4(a, b, 0);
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

extern u8 *D_800E7FD8;
static inline u8 *GS(void)
{
    return (u8 *)&D_800BF870;
}
void func_8010DDAC(void)
{
    u8 *a;
    u8 **l;
    u8 *b;
    s32 r;
    s32 t;
    s32 q;

    if (D_1F800150_058c == 0) {
        return;
    }
    for (a = D_800F2738; a != 0; a = *(u8 **)(a + 0x24)) {
        if ((a[0] & 1) && a[0x2B] == 0) {
            l = D_1F800148;
            D_1F800182_5650 = *(u8 *)&D_1F800150_058c;
            while (D_1F800182_5650 != 0) {
                b = *l;
                D_1F800182_5650--;
                l++;
                if (b[0] & 1) {
                    switch (b[2]) {
                    case 3:
                        if (func_8002313C(a, b, W(b, 0xC0)) != 0) {
                            if (H(b, 0x62) == 0) {
                                func_8001DC9C(a, b, 0, 5);
                            } else {
                                func_8001E860(a, b, W(b, 0xC0), 0x400);
                                t = D_1F80009C_baed;
                                b[0x2B] = 1;
                                b[0x46] = t >> 4;
                                if (a[0x5E] != 0) {
                                    b[0x2B] = 0x81;
                                }
                            }
                            D_1F800182_5650 = 0;
                        }
                        break;
                    case 0xC:
                        func_80023618(a, b);
                        break;
                    case 0x2F:
                        if (func_80022F04(a, b) != 0) {
                            switch (a[2]) {
                            case 1:
                            case 7:
                                func_8001DC9C(a, b, 0, 0);
                                if (a[0x5E] == 0) {
                                    b[7] = 1;
                                } else {
                                    b[7] = 2;
                                }
                                a[0x2B] = 2;
                                D_1F800182_5650 = 0;
                                break;
                            case 0:
                            case 3:
                                func_8001DC9C(a, b, 0, 0);
                                b[7] = 2;
                                D_1F800182_5650 = 0;
                                break;
                            case 2:
                            case 4:
                            case 5:
                            case 6:
                            case 0xA:
                                func_8001E860(a, b, 0, 0);
                                D_1F800182_5650 = 0;
                                break;
                            case 8:
                                func_8001DC9C(a, b, 0, 0);
                                b[7] = 2;
                                a[0x2B] = 2;
                                D_1F800182_5650 = 0;
                                break;
                            case 9:
                                func_8001DC9C(a, b, 0, 0);
                                b[7] = 2;
                                break;
                            }
                        }
                        break;
                    case 0x30:
                        if (func_80022F04(a, b) != 0) {
                            if (GS()[3] != 0) {
                                r = func_8001E860(a, b, 0, 0);
                            } else if (a[2] == 3 || a[2] == 9) {
                                r = func_8001DC9C(a, b, 0, 0);
                            } else {
                                r = func_8001E860(a, b, 0, 0);
                                b[0x2B] = 1;
                            }
                            if (!(r & 0x80)) {
                                D_1F800182_5650 = 0;
                            }
                        }
                        break;
                    case 0x41:
                        if (a[2] == 0 || b != D_800E7FD8) {
                            if (func_80022F04(a, b) != 0) {
                                if (GS()[3] != 0) {
                                    q = func_8001E860(a, b, 0, 0) & 0x80;
                                } else if (b[0x5E] != 0) {
                                    q = func_8001DC9C(a, b, 0, 1) & 0x80;
                                } else {
                                    if (a[0x5F] == 0x10) {
                                        *(s16 *)(a + 0x2E) = *(s16 *)(b + 0x2E);
                                        *(s16 *)(a + 0x36) = *(s16 *)(b + 0x36);
                                        *(s16 *)(a + 0x32) = *(s16 *)(a + 0x84) + (*(s16 *)(b + 0x32) + (*(s16 *)(b + 0x86) - *(s16 *)(b + 0x84)));
                                    }
                                    q = func_8001DC9C(a, b, 0, 0x1101) & 0x80;
                                }
                                if (!q) {
                                    D_1F800182_5650 = 0;
                                }
                            }
                        }
                        break;
                    case 0x12:
                    case 0x67:
                        func_800216B4(a, b, 0);
                        break;
                    }
                }
            }
        }
    }
}

extern u8 *D_1F800080_ddd3;
s32 func_8010E240(u8 *a, u8 *b)
{
    s32 k;

    if (!func_80024338(a, b)) {
        return 0;
    }
    if (a[0x147] == 0) {
        if (b[0x5F] && (b[0x5F] & 1)) {
            return 0;
        }
    } else {
        if (b[0x5F] && !(b[0x5F] & 1)) {
            return 0;
        }
    }
    k = 0x28;
    if (*(s16 *)(a + 0x17E) < 0) {
        k = 0x14;
    }
    if (k - *(s16 *)(b + 0x84) >= *(s16 *)(a + 0x156) && !(b[0x29] & 1)) {
        a[0x15C] = 2;
        *(s16 *)(a + 0x156) = k - *(u16 *)(b + 0x84);
    } else {
        a[0x15C] = 1;
    }
    a[0x164] = 10;
    D_1F800080_ddd3 = b;
    if (a[0x147]) {
        *(s16 *)(a + 0x58) = (0x1000 - *(volatile u16 *)&(*(u16 *)(b + 0x58))) & 0xFFF;
    } else {
        *(s16 *)(a + 0x58) = *(u16 *)(b + 0x58);
    }
    D_1F800182_5650 = 0;
    return 1;
}

u8 *func_8010E36C(u8 *a)
{
    u8 **l = D_1F80014C;
    u8 *p;

    D_1F800182_5650 = D_1F800152;
    while (D_1F800182_5650 != 0) {
        p = *l;
        D_1F800182_5650--;
        l++;
        if (p[0] & 1) {
            s32 t = p[2];

            if (t >= 0x2F) {
                if (t >= 0x31) {
                    if (t == 0x41 && p[0x5E] == 0 && func_80024338(a, p) != 0) {
                        s32 v = D_1F80008C;

                        p[0x29] = 1;
                        p[0x2B] = (v + 0x800) >> 4;
                        *(s16 *)(a + 0x156) = -0x1B;
                        {
                            s16 r = *(s16 *)(p + 0x80) + *(s16 *)(a + 0x80) - 0xC;

                            a[0x164] = 1;
                            a[0x15C] = 0;
                            D_1F800080 = p;
                            D_1F800182_5650 = 0;
                            *(s16 *)(a + 0x152) = r;
                        }
                    }
                } else {
                    func_8010E240(a, p);
                }
            }
        }
    }
    return D_1F800080;
}

extern s32 D_80140D38[];
extern s16 D_80140E38;
extern void *D_80140E3C;
void func_8010E4B0(void) {
    u8 *g = D_800E7E80;

    func_8002288C(g);
    func_8010D0C4();
    switch (D_800E7E80[0]) {
    default:
    case 1:
    case 3:
    case 4:
    case 5:
    case 7:
        func_80022760(g);
        func_8010D490(g);
    case 2:
        if (*(u32 *)(g + 0x158) < 2 || g[0x164] == 10) {
            func_8010D720(g);
        }
    case 0:
    case 6:
        break;
    }
    func_80022554();
    func_8010DB50();
    func_8010DDAC();
    func_8010B930();
    func_8010C6E0();
    func_8010D308();
    func_8010A854(g);
    D_80140E3C = &D_80140D38[0x40];
    D_80140E38 = 0;
}

void func_8010E5A8(void)
{
    D_80140E3C = &D_80140D38[0x40];
    D_80140E38 = 0;
}

void func_8010E5C4(s32 arg0) {
    void *temp_a0;

    if (D_80140E38 < 0x40) {
        temp_a0 = D_80140E3C;
        D_80140E3C = temp_a0 - 4;
        M2C_FIELD(temp_a0, s32 *, -4) = arg0;
        D_80140E38 = (u16) D_80140E38 + 1;
    }
}

extern u8 D_800BF816;
void func_8010E604(u8 *a0, u8 *a1)
{
    u8 *b = a1;
    u8 *a = a0;
    if (!(b[0] & 2) && func_80022F04() != 0) {
        if (D_800BF816 == 0 || a[0x164] == 4) {
            b[0x29] = 1;
            return;
        }
        if (*(s16 *)(b + 0x32) > *(s16 *)(a + 0x32)) {
            *(s16 *)(a + 0x32) = *(s16 *)(b + 0x32);
        }
    }
}

void func_8010E698(u8 *a)
{
    u8 *g;
    s32 h;

    if (a[0] == 2) {
        return;
    }
    g = D_800BF808;
    h = *(u16 *)(g + 0xA);
    if (g[0xF] != 0) {
        if (g[0xF] != 2) {
            return;
        }
        if (D_800BF8CD != 0xFF) {
            if (*(s16 *)(a + 0x2E) < 0x2D2C) {
                *(s16 *)(a + 0x2E) = 0x2D2B;
            }
            if (*(s16 *)(a + 0x36) >= 0x4B34) {
                *(s16 *)(a + 0x36) = 0x4B34;
            }
        }
    }
    if (!(a[0x145] & 1) && *(s16 *)(a + 0x32) >= (s16)h - *(s16 *)(a + 0x62)) {
        *(s16 *)(a + 0x32) = h - *(s16 *)(a + 0x62);
        func_80022C78(a, a, h);
    }
}

extern s16 D_1F80009C_c31a;
void func_8010E760(u8 *a, u8 *b)
{
    u16 f = *(u16 *)(a + 0x17E);

    if (!(f & 0x200)) {
        if (f & 0x8000) {
            func_8001F830(a, b);
            return;
        }
        if (func_80020364(a, b, 0x80) == 3) {
            b[0x5F] = func_80077768(D_1F80009C_c31a, *(s16 *)(a + 0x140), 1) + 2;
        }
    }
}

void func_8010E7EC(void *arg0, void *arg1) {
    if (!(M2C_FIELD(arg0, u16 *, 0x17E) & 0x200) && (func_80022F04() != 0) && !(M2C_FIELD(arg0, u8 *, 0) & 6)) {
        M2C_FIELD(arg0, s8 *, 0x2B) = (s8) ((s32) *((s32 *)D_1F80009C) >> 4);
        func_80022D08(arg0, 0, 1, 1);
        func_80058304(arg0, 0);
        M2C_FIELD(arg1, s8 *, 0) = 2;
        M2C_FIELD(arg1, s8 *, 4) = 2;
        M2C_FIELD(arg1, s8 *, 5) = 0;
        M2C_FIELD(arg1, s8 *, 6) = 0;
    }
}

#define P(p, o) (*(u8 **)((u8 *)(p) + (o)))
void func_8010E88C(u8 *a, u8 *b) {
    u16 t;
    if ((u16)(UH(a, 0x36) - UH(b, 0x36) + (UH(a, 0x80) + UH(b, 0x80))) > H(a, 0x82) + H(b, 0x82)) {
        return;
    }
    if ((u16)(UH(a, 0x2E) - UH(b, 0x2E) + 0x258) >= 0x4B1) {
        return;
    }
    if ((u16)(UH(a, 0x32) - UH(b, 0x32) + (UH(a, 0x84) + UH(b, 0x84))) > H(a, 0x86) + H(b, 0x86)) {
        return;
    }
    b[0x2B] = 1;
    if (D_1F800137 != 0) {
        return;
    }
    D_1F80018E = -0x3F00;
    t = UH(a, 0x140);
    D_1F800184 = b;
    D_800BF840 = 0x4A;
    D_1F80018C = t - 0x400;
}

#define P(p, o) (*(u8 **)((u8 *)(p) + (o)))
extern u8 D_800BF81E;
void func_8010E974(u8 *a, u8 *b) {
    u8 s = b[0x29];
    if (func_8010AF84(a, b) == 1) {
        if (W(a, 0x158) != 0) {
            return;
        }
        if (b[2] == 0x30) {
            return;
        }
        if (b[0x29] & 1) {
            return;
        }
        if ((a[0x5F] & 1) == a[0x147] && a[0x46] == 0xC6) {
            a[0x5F] |= 8;
            b[0x5F] = b[0x5F] | ((3 - (a[0x5F] & 1)) << 4) | 0x80;
            D_800BF81E = 0;
        }
    }
    b[0x29] |= s;
}

extern s32 D_800ECF80;
extern u8 D_80140E40_ebd8[];
extern u8 D_800BFA49;
void f_UpdateKujaraSummitRareShrimpActor();
extern u16 D_1F8001A0;
extern u16 D_1F8001A2;
void func_8010EA50(void *arg0, s8 *arg1)
{
    if (func_80022F04(arg0, arg1) != 0) {
        if (!(func_8001DC9C(arg0, arg1, 0, 4) & 4)) {
            arg1[0x2B] = 10;
        }
        *((s8 *)D_1F800182) = 0;
    }
}

extern u8 D_800BF873;
void func_8010EAB4(u8 *a, u8 *b)
{
    s32 r;

    if (func_80022F04() == 0) {
        return;
    }
    if (D_800BF873 != 0) {
        r = func_8001E860(a, b, 0, 0);
    } else if (b[0x5E] != 0) {
        r = func_8001DC9C(a, b, 0, 1);
    } else {
        if (a[0x5F] == 0x10) {
            *(s16 *)(a + 0x2E) = *(s16 *)(b + 0x2E);
            *(s16 *)(a + 0x36) = *(s16 *)(b + 0x36);
            *(s16 *)(a + 0x32) = *(s16 *)(a + 0x84) + (*(s16 *)(b + 0x32) + (*(s16 *)(b + 0x86) - *(s16 *)(b + 0x84)));
        }
        r = func_8001DC9C(a, b, 0, 0x1101);
    }
    if (!(r & 0x80)) {
        D_1F800182_5650 = 0;
    }
}

void func_8010EBA4(void *a0)
{
    u8 **list;
    u8 *e;

    for (D_1F800182_5650 = D_1F800150; D_1F800182_5650 != 0; D_1F800182_5650--) {
    }
    list = D_1F80013C;
    D_1F800182_5650 = D_1F800144;
    while (D_1F800182_5650 != 0) {
        e = *list++;
        D_1F800182_5650--;
        if ((e[0] & 1) && e[2] == 8) {
            func_8002423C(a0, e);
        }
    }
}

void func_8010EC7C(s32 arg0, u8 *arg1) {
    s32 var_v0;

    if (func_80022F04() != 0) {
        if (*arg1 & 0xA) {
            var_v0 = func_8001E860(arg0, arg1, 0, 0) & 0x80;
        } else {
            var_v0 = func_8001DC9C(arg0, arg1, 0, 1) & 0x80;
        }
        if (var_v0 == 0) {
            *((s8 *)D_1F800182) = 0;
        }
    }
}

void func_8010ED00(u8 *a, u8 *b)
{
    if (func_8002313C(a, b, *(void **)(b + 0xC0)) != 0) {
        if (*(s16 *)(b + 0x62) == 0) {
            func_8001DC9C(a, b, 0, 5);
            D_1F800182_5650 = 0;
        } else {
            s32 v;
            func_8001E860(a, b, *(void **)(b + 0xC0), 0x400);
            v = D_1F80009C_baed;
            b[0x2B] = 1;
            b[0x46] = v >> 4;
            if (a[0x5E] != 0) {
                b[0x2B] = 0x81;
            }
            D_1F800182_5650 = 0;
        }
    }
}

void func_8010EDA8(void *arg0, void *arg1) {
    if (func_800240FC() != 0) {
        M2C_FIELD(arg0, s8 *, 0) = 2;
        M2C_FIELD(arg0, s8 *, 4) = 2;
        M2C_FIELD(arg0, s8 *, 6) = 0;
        if (M2C_FIELD(arg1, u8 *, 0x5E) == 0) {
            M2C_FIELD(arg0, s8 *, 5) = 1;
            return;
        }
        M2C_FIELD(arg0, s8 *, 5) = 2;
    }
}

void func_8010EE08(u8 *a, u8 *b)
{
    if (func_80022F04() == 0) {
        return;
    }
    switch (a[2]) {
    case 1:
    case 7:
        func_8001DC9C(a, b, 0, 0);
        if (a[0x5E] != 0) {
            b[7] = 2;
        } else {
            b[7] = 1;
        }
        a[0x2B] = 2;
        D_1F800182_5650 = 0;
        break;
    case 0:
    case 3:
        func_8001DC9C(a, b, 0, 0);
        b[7] = 2;
        D_1F800182_5650 = 0;
        break;
    case 2:
    case 4:
    case 5:
    case 6:
    case 10:
        func_8001E860(a, b, 0, 0);
        D_1F800182_5650 = 0;
        break;
    case 8:
        func_8001DC9C(a, b, 0, 0);
        b[7] = 2;
        a[0x2B] = 2;
        D_1F800182_5650 = 0;
        break;
    case 9:
        func_8001DC9C(a, b, 0, 0);
        b[7] = 2;
        break;
    }
}

void f_UpdateReturnedKujaraActor();
extern u8 D_1F800207_9c67;
void f_UpdateKujaraSummitMechanismActor();
void func_8010EF30(u8 *p)
{
    u8 *e;

    if (func_800240FC(p)) {
        e = D_800E7E80;
        if ((e[0x78] == 0 || p != *(u8 **)(e + 0x10)) && p[4] < 3) {
            p[0] = 2;
            p[4] = 3;
        }
    }
}

void func_8010EFA0(u8 *a, u8 *b)
{
    if (b[0x5E] == 0 && func_80024338(a, b) != 0) {
        s16 h;
        b[0x2B] = (D_1F80008C + 0x800) >> 4;
        b[0x29] = 1;
        *(s16 *)(a + 0x156) = -0x1B;
        h = *(s16 *)(b + 0x80) + *(s16 *)(a + 0x80);
        a[0x164] = 1;
        a[0x15C] = 0;
        D_1F800080 = b;
        D_1F800182_5650 = 0;
        *(s16 *)(a + 0x152) = h - 0xC;
    }
}

s32 func_8010F034(void *a)
{
    u8 **l = D_1F80014C;
    u8 *e;

    D_1F800182_5650 = D_1F800152;
    while (D_1F800182_5650 != 0) {
        e = *l;
        D_1F800182_5650--;
        l++;
        if (e[0] & 1) {
            s32 k = e[2];
            if (k < 0x31) {
                if (k >= 0x2F) {
                    if (func_8010E240(a, e)) {
                        return 1;
                    }
                }
            }
        }
    }
    return 0;
}

typedef struct { s16 v; } S16F;
#define SH_3f39(p, o) (((S16F *)((u8 *)(p) + (o)))->v)
extern s32 D_1F800184_12b4;
extern u8 D_1F80019C;
extern u16 D_1F800210;
extern u8 D_800BF870_5a20[];
void func_80110F38(void);
void func_8010F0F8(u8 *a) {
    u8 *g;
    u8 *g2;
    u8 *p;
    s32 t;
    s32 v;

    func_8006F0E4();
    a[1] = 1;
    func_8010E5A8();
    g = D_800BF808;
    if (g[0xE] != 0 && (t = g[0xF]) == 2) {
        D_1F800137 = t;
        D_1F800184_12b4 = 0;
        a[0x16B] = 8; //P
        { register s32 k = 0xA81; D_1F800210 = k; H(a, 0x140) = k; }
        SH_3f39(a, 0x142) = 0; //P
        SH_3f39(a, 0x58) = 0; //P
        p = D_1F800138_5432; //P
        H(p, 0x4C) = 3; //P
        H(p, 0x4E) = 1; //P
        g[0x10] = t; //P
        func_80054198(a);
        func_80055284(a);
        func_80054D14(a, 2, 0);
        a[4] = 4;
        a[5] = 0x21;
        a[6] = 0;
        D_1F80019C = 3;
        func_8001CF2C();
        func_80044BD4(func_80110F38, 0x1E, 0, 3);
        D_1F80019C = 0;
        func_80074F24(D_800BF870_5a20[0]);
    } else {
        func_80055D5C(a);
        H(a, 0x142) = 0;
        H(a, 0x58) = 0;
        func_80054198(a);
        func_80055284(a);
        g2 = D_800BF870_5a20;
        v = g2[1];
        if (v == 0) {
            D_1F800137 = 2;
            a[4] = 4;
            a[5] = 0x21;
            a[6] = 0;
        } else if (v == 3) {
            D_1F800137 = 2;
            a[4] = 4;
            a[5] = 0x29;
            a[6] = 1;
        } else if (v == 4) {
            D_1F800137 = 2;
        } else if ((u32)(g2[0x153] - 1) < 2) {
            D_1F800137 = 2;
            a[5] = 0x21;
            a[4] = 4;
            a[6] = 0;
            H(a, 0x56) = 0x800;
        }
        func_80054D14(a, 2, 0);
    }
    func_8003315C(a);
}

#define W(p, o) (*(s32 *)((u8 *)(p) + (o)))
extern u16 D_1F80017C_0fe7;
extern s16 D_800E802E;
extern u8 D_800BF87D;
extern u8 D_800BF80F;
void func_8010F304(u8 *a) {
    s32 k;
    u16 r;
    s32 n;
    u8 *t;

    switch (k = a[6]) {
    case 0:
        t = D_1F800184;
        a[0x29] = 1;
        func_80076D68(a);
        switch (a[7]) {
        case 0:
            H(a, 0x7A) = U(a, 0x2E);
            H(a, 0x7C) = U(a, 0x32) + 0x64;
            func_80054D14(a, 4, 6);
            a[7]++;
            D_800E802E = -0x190;
            break;
        case 1:
            r = D_1F80017C_0fe7 % 7;
            H(a, 0x2E) -= 0xA;
            if ((u16)(D_1F80017C_0fe7 % 7) == 0) {
                func_80074590(0, 5, 0);
            }
            if (H(a, 0x2E) < H(t, 0x2E) - 0x32) {
                H(a, 0x2E) = U(t, 0x2E) - 0x32;
                func_80054D14(a, 2, 6);
                H(a, 0x50) = 0;
                a[7]++;
            }
            break;
        case 2:
            if ((s16)(H(a, 0x50) += 0x100) > 0x3000) {
                H(a, 0x50) = 0x3000;
            }
            W(a, 0x30) += H(a, 0x50) << 8;
            if (H(a, 0x32) > H(a, 0x7C)) {
                func_80074590(7, 0, 0);
                H(a, 0x50) = 0;
                H(a, 0x32) = U(a, 0x7C);
                a[7]++;
                func_80054D14(a, 4, 6);
            }
            break;
        case 3:
            r = D_1F80017C_0fe7 % 7;
            H(a, 0x2E) -= 0xA;
            if ((u16)(D_1F80017C_0fe7 % 7) == 0) {
                func_80074590(2, 0, 0);
            }
            if (H(a, 0x2E) < 0x3B52) {
                H(a, 0x2E) = 0x3B52;
                func_80054D14(a, 2, 6);
                a[7]++;
            }
            break;
        case 4:
            k = U(a, 0x140);
            k += 0x400;
            k &= 0xFFF;
            if ((H(a, 0x56) = func_800776F8(k, H(a, 0x56), 0x100)) == k) {
                a[7]++;
                t[5]++;
                if (a[0x174] & 8) {
                    a[0x18] = 0x20;
                    a[0x1A] = 0x20;
                    a[0x19] = 0x20;
                    a[0xD] |= 0x20;
                }
            }
            break;
        case 5:
            n = D_800BF87D == H(a, 0x16E);
            k = n;
            if (a[0x174] & 8) {
                if ((s8)(a[0x18] += 8) < 0) {
                    a[0xD] &= 0xDF;
                    func_80058304(a, 2);
                    k |= 2;
                    a[0x18] = 0x80;
                }
                a[0x19] = a[0x1A] = a[0x18];
                if (D_1F80017C_0fe7 & 1) {
                    func_8003116C(0x604, a + 0x2C, -0x32);
                }
            } else {
                k |= 2;
            }
            if (k == 3) {
                H(a, 0x40) = 0x1E;
                a[7]++;
            }
            break;
        case 6:
            if (H(a, 0x40) == 0) {
                func_80054D14(a, 4, 6);
                r = D_1F80017C_0fe7 % 7;
                H(a, 0x2E) += 0xA;
                if ((u16)(D_1F80017C_0fe7 % 7) == 0) {
                    func_80074590(2, 0, 0);
                }
                if (H(t, 0x2E) - 0x32 < H(a, 0x2E)) {
                    H(a, 0x2E) = U(t, 0x2E) - 0x32;
                    func_80054D14(a, 2, 6);
                    H(a, 0x50) = -0x2600;
                    a[7]++;
                }
            } else {
                H(a, 0x40)--;
            }
            break;
        case 7:
            if ((s16)(H(a, 0x50) += 0x200) > -0x300) {
                H(a, 0x50) = -0x300;
            }
            W(a, 0x30) += H(a, 0x50) << 8;
            if (H(a, 0x32) < H(a, 0x7C) - 0x64) {
                func_80074590(7, 0, 0);
                H(a, 0x50) = 0;
                H(a, 0x32) = U(a, 0x7C) - 0x64;
                a[7]++;
                func_80054D14(a, 4, 6);
                D_800E802E = 0;
            }
            break;
        case 8:
            r = D_1F80017C_0fe7 % 7;
            H(a, 0x2E) += 0xA;
            if ((u16)(D_1F80017C_0fe7 % 7) == 0) {
                func_80074590(0, 5, 0);
            }
            if (H(a, 0x2E) > H(a, 0x7A)) {
                H(a, 0x2E) = U(a, 0x7A);
                a[5] = 0x20;
                a[6] = 0;
                D_1F800137 = 0;
            }
            break;
        }
        break;
    case 1:
        func_80076D68(a);
        switch (a[7]) {
        case 0:
            if (D_800BF80F == 0) {
                a[7] = 1;
                H(a, 0x40) = 0x78;
            }
            break;
        case 1:
            if (--H(a, 0x40) == 0) {
                D_1F800137 = 0;
                a[5] = 0x20;
                a[6] = 0;
            }
            break;
        }
        func_80065478(a, 0);
        break;
    }
}

#define W(p, o) (*(s32 *)((u8 *)(p) + (o)))
void func_8010F948(u8 *arg0) {
    u8 *a = arg0;
    s16 v;
    s16 t;
    s16 r;
    s16 s;
    u32 k;

    switch (a[6]) {
    case 0:
        a[0x145] = 0;
        a[0x146] = 0;
        func_80053D90(a);
        func_80054E24(a, 0, 0);
        H(a, 0x4A) = 0;
        H(a, 0x50) = 0;
        a[0x148] = 0;
        H(a, 0x32) += 8;
        func_8005444C(a);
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
        if (a[0x147] == 0) {
            H(a, 0x14C) = 0x40;
            H(a, 0x14E) = 0x40;
        } else {
            H(a, 0x14C) = 0x7C0;
            H(a, 0x14E) = -0x40;
        }
        H(a, 0x40) = 0;
        a[0x149] = a[0x14A] = a[0x147] + 2;
        a[6]++;
    case 1:
        if (H(a, 0x40)++ >= 0xC) {
            H(a, 0x40) = 0;
        }
        func_80056B48(a, 0);
        func_80055D5C(a);
        func_80076D68(a);
        H(a, 0x32) += 8;
        W(a, 0x30) += (abs(H(a, 0x44)) / 2) << 8;
        func_8005444C(a);
        func_80056C00(a, 1);
        t = U(a, 0x44) + (H(a, 0x142) >> 1);
        H(a, 0x44) = t;
        k = (u32)(t << 16) >> 31;
        s = 0x7C0;
        if (a[0x147] != k) {
            a[0x177] |= 1;
            if (k == 0) {
                s = 0x40;
            }
            r = func_800776F8(s, H(a, 0x14C), 0x40);
            H(a, 0x14C) = r;
            if (r == s) {
                a[0x177] = 0;
                H(a, 0x14E) = 0;
                a[0x147] = 1 - a[0x147];
            } else if (a[0x147] != 0) {
                H(a, 0x14E) = r - 0x800;
            } else {
                H(a, 0x14E) = r;
            }
        }
        if (H(a, 0x44) > 0x4000) {
            H(a, 0x44) = 0x4000;
        } else if (H(a, 0x44) < -0x4000) {
            H(a, 0x44) = -0x4000;
        }
        if (a[0x29] != 0) {
            a[0x16A] = 0;
            if (func_80055824() != 0) {
                a[5] = 2;
                a[6] = 0;
                a[7] = 0;
            } else if (func_800532A0(a) == 0 || H(a, 0x44) == 0) {
                v = H(a, 0x44);
                if (abs(v) < 0x1500) {
                    a[6] = 4;
                    a[7] = 0;
                } else {
                    if (v < 0) {
                        H(a, 0x44) = -0x2000;
                        a[0x147] = 1;
                    } else {
                        H(a, 0x44) = 0x2000;
                        a[0x147] = 0;
                    }
                    a[0] = 3;
                    H(a, 0x172) = 0x1E;
                    a[0x16A] = 0;
                    a[7] = 0;
                    H(a, 0x4A) = -0x2000;
                    a[6]++;
                    func_80054D14(a, 0x69, 6);
                }
            }
        } else {
            func_80056D44(a, 0);
        }
        break;
    case 2:
        if ((s16)(H(a, 0x44) += 0xE0) >= 0) {
            H(a, 0x44) = 0;
        }
        func_80056B48(a, 1);
        func_80055D5C(a);
        func_80076D68(a);
        if ((s16)(H(a, 0x4A) += 0x200) > 0x3E00) {
            H(a, 0x4A) = 0x3E00;
        }
        W(a, 0x30) += H(a, 0x4A) << 8;
        func_800541F4(a);
        if (H(a, 0x4A) > 0) {
            if (a[7] == 0) {
                a[0x144] = 1;
                a[7] = 1;
            }
            func_8005444C(a);
            if (a[0x29] != 0) {
                func_8005314C(a);
                if (a[0x144] < 2) {
                    a[0x144] = 0;
                }
                a[6]++;
                func_80054198(a);
                func_80054D14(a, 0x66, 4);
            }
        }
        break;
    case 3:
        if (func_80076D68(a) != 2) {
            a[0x16A] = 0;
            a[5] = 0;
            a[6] = 0;
            a[7] = 0;
        }
        break;
    case 4:
        func_80056B48(a, 0);
        func_80055D5C(a);
        func_80076D68(a);
        H(a, 0x32) += 8;
        func_8005444C(a);
        v = H(a, 0x44);
        t = abs(v) - 0xA0;
        if (t < 0) {
            t = 0;
        }
        if (v < 0) {
            H(a, 0x44) = -t;
        } else {
            H(a, 0x44) = t;
        }
        if (H(a, 0x44) > 0x2400) {
            H(a, 0x44) = 0x2400;
        } else if (H(a, 0x44) < -0x2400) {
            H(a, 0x44) = -0x2400;
        }
        func_80056C00(a, 0);
        if (a[0x29] != 0) {
            if (func_80055824() != 0) {
                a[0x16A] = 0;
                a[5] = 2;
                a[6] = 0;
                a[7] = 0;
            } else if (abs(H(a, 0x44)) < 0xA00) {
                if (func_800532A0(a) == 0) {
                    a[0x16A] = 0;
                    a[5] = 0;
                    a[6] = 0;
                    a[7] = 0;
                    func_80054198(a);
                } else {
                    a[6] = 1;
                }
            }
        }
        break;
    }
    func_800551C4(a);
}

extern u16 D_800ECF54;
extern s16 D_1F80016C;
extern s16 D_1F80016E;
void func_8010FF20(u8 *a)
{
    if (++*(s16 *)(a + 0x42) >= 0x6) {
        if ((D_800ECF54 & D_1F80016C) && a[0x147] == 0) {
            a[7] = 0;
            *(s16 *)(a + 0x154) = 0;
            *(s16 *)(a + 0x42) = 0;
            a[0] |= 4;
            func_80054D14(a, 0x37, 0);
            return;
        } else if ((D_800ECF54 & D_1F80016E) && a[0x147] == 1) {
            a[7] = 0;
            *(s16 *)(a + 0x154) = 0;
            *(s16 *)(a + 0x42) = 0;
            a[0] |= 4;
            func_80054D14(a, 0x37, 0);
            return;
        }
    }
    if ((D_800ECF54 & D_1F80016C) && a[0x147] == 1) {
        a[7] = 0x5;
        func_80054D14(a, 0xA8, 0);
    } else if ((D_800ECF54 & D_1F80016E) && a[0x147] == 0) {
        a[7] = 0x5;
        func_80054D14(a, 0xA8, 0);
    } else if (*(s16 *)(a + 0x42) >= 0x97) {
        D_800BF840 = 0x48;
    }
}

#define S_c10a(p, o) (*(s16 *)((u8 *)(p) + (o)))
void func_80110074(u8 *a, u8 *b, s32 c) {
    s16 ang;
    s32 v;
    a[0x160] = 0;
    if (c == 0) {
        switch (a[7]) {
        case 0:
            func_80063098(a);
            func_80076D68(a);
            break;
        case 1:
            func_80063158(a);
            func_80076D68(a);
            break;
        case 2:
            a[0x5E] = 0;
            S_c10a(a, 0x42) = 0;
            func_80054D14(a, 0x29, 4);
            S_c10a(a, 0x40) = 0x5A;
            a[7]++;
        case 3:
            if (--S_c10a(a, 0x40) == 0) {
                S_c10a(a, 0x40) = 0x5A;
                a[7]++;
                if (!(func_8009A450() & 1)) {
                    func_80054D14(a, 0x28, 0);
                } else {
                    func_80054D14(a, 0x27, 0);
                }
            }
            ((void (*)())func_8010FF20)(a, b);
            func_80076D68(a);
            break;
        case 4:
            if (--S_c10a(a, 0x40) == 0) {
                a[7]--;
                if (S_c10a(a, 0x42) < 8) {
                    S_c10a(a, 0x42) = 8;
                }
                func_80054D14(a, 0x29, 4);
                S_c10a(a, 0x40) = ((func_8009A450() & 3) + 3) * 30;
            }
            ((void (*)())func_8010FF20)(a, b);
            func_80076D68(a);
            break;
        case 5:
            if (D_800ECF54 & 0xA0) {
                if ((D_800ECF54 & D_1F80016C) && a[0x147] == 0) {
                    a[7] = 0;
                    S_c10a(a, 0x154) = 0;
                    S_c10a(a, 0x42) = 0;
                    a[0] |= 4;
                    func_80054D14(a, 0x37, 0);
                    break;
                } else if ((D_800ECF54 & D_1F80016E) && a[0x147] == 1) {
                    a[7] = 0;
                    S_c10a(a, 0x154) = 0;
                    S_c10a(a, 0x42) = 0;
                    a[0] |= 4;
                    func_80054D14(a, 0x37, 0);
                    break;
                }
                func_80076D68(a);
                break;
            }
            S_c10a(a, 0x40) = 0x5A;
            S_c10a(a, 0x42) = 8;
            a[7] = 3;
            func_80054D14(a, 0xA9, 0);
            break;
        }
    }
out:
    if (*(s32 *)(a + 0x158) != 0) {
        ang = U(a, 0x56) + 0x800;
        U(a, 0x2E) = U(b, 0x2E) + ((func_80083F50(ang) * S_c10a(a, 0x152)) >> 12);
        U(a, 0x36) = U(b, 0x36) - ((func_80083E80(ang) * S_c10a(a, 0x152)) >> 12);
    }
    U(a, 0x32) = U(b, 0x32) + U(a, 0x156);
}

extern u16 D_1F800170;
extern u16 D_1F800172;
extern u16 D_1F800174;
void func_80110380(u8 *a) {
    s16 lo;
    s32 m;
    s32 t;
    s32 s;
    s16 v;

    a[0x177] |= 2;
    switch (a[6]) {
    case 0:
        UH(a, 0x7E) = UH(a, 0x58);
        H(a, 0x40) = 0;
        a[6]++;
    case 1:
        t = UH(a, 0x40) + 1;
        lo = t & 0xFF;
        H(a, 0x40) = t;
        if (lo >= 0x80) {
            lo = 0x80;
        }
        H(a, 0x40) &= ~0xFF; H(a, 0x40) |= lo;
        func_80056B48(a, 1);
        func_80055D5C(a);
        UH(a, 0x32) += 8;
        func_8005444C(a);
        if (a[0x2A] == 1 && a[0x29] != 0 && H(a, 0x36) < 0x1DB1) {
            UH(a, 0x44) -= 0xE0;
            if (H(a, 0x44) < -0x1400) {
                H(a, 0x44) = -0x1400;
            }
        } else {
            s = H(a, 0x44);
            v = __builtin_abs(s) - 0xE0;
            if ((s16)v <= 0) {
                v = 0;
            }
            if (s >= 0) {
                H(a, 0x44) = v;
            } else {
                H(a, 0x44) = -v;
            }
        }
        if ((a[0x29] & 0x80) && H(a, 0x36) < 0x1771) {
            goto finish;
        }
        if (D_800E7E68 & (((D_1F800170 | 0xF0) | D_1F800172) | D_1F800174)) {
            UH(a, 0x58) = UH(a, 0x7E) + ((func_8009A450() & 0x1F) - 0x10) * 4;
            if ((H(a, 0x40) & 0xFF) < 0xA) {
                H(a, 0x40) = (H(a, 0x40) + 0x100) & ~0xFF;
                if (H(a, 0x40) >= 0x500) {
finish:
                    a[0] = 1;
                    a[0x177] &= 2;
                    func_80054198(a);
                    a[4] = 1;
                    a[5] = 0;
                    a[6] = 0;
                    a[7] = 0;
                }
            } else {
                H(a, 0x40) = 0;
            }
        } else {
            UH(a, 0x58) = UH(a, 0x7E);
        }
        func_80056C00(a, 1);
        if (a[0x29] != 0) {
            D_800BF81E = 1;
        }
        break;
    }
}

extern u8 D_800BF809;
u8 *func_8007A980();
void func_8012E454();
void func_801105FC(u8 *a) {
    u8 *p;
    s16 v;
    s16 t;

    a[0x177] |= 2;
    func_80076D68(a);
    switch (a[6]) {
    case 0:
        if (a[7] == 0) {
            func_80074590(0x23, 0, 0);
            func_800312D4(6, a + 0x2C, -0x50);
        }
        D_800BF809 = 0;
        a[7] = 0;
        a[0x61] = 0;
        a[0x146] = 0;
        H(a, 0x58) = 0;
        func_80053D90(a);
        a[0x149] = a[0x14A] = a[0x147] + 2;
        func_80054D14(a, 2, 4);
        p = func_8007A980(2, 3, 1);
        if (p != NULL) {
            *(void (**)())(p + 0x1C) = func_8012E454;
            p[2] = 0;
            p[0x28] |= 0x80;
        }
        func_800551C4(a);
        if (a[0x145] == 1) {
            a[6] = 1;
        } else if (a[0x145] == 2) {
            a[6] = 2;
        } else {
            a[0x145] = 0;
            a[4] = 1;
            a[5] = 0x1A;
            a[6] = 0;
        }
        break;
    case 1:
        if (a[0x2A] == 1 && a[0x29] != 0 && H(a, 0x36) < 0x1DB1) {
            if ((s16)(H(a, 0x44) -= 0xE0) < -0x1400) {
                H(a, 0x44) = -0x1400;
            }
        } else {
            v = H(a, 0x44);
            t = abs(v) - 0xE0;
            if (t <= 0) {
                t = 0;
            }
            if (v >= 0) {
                H(a, 0x44) = t;
            } else {
                H(a, 0x44) = -t;
            }
        }
        func_80056B48(a, 1);
        func_80055D5C(a);
        if ((s16)(H(a, 0x4A) += 0x400) > 0) {
            a[0x145] = 2;
            a[6]++;
        }
        W(a, 0x30) += H(a, 0x4A) << 8;
        func_800551C4(a);
        break;
    case 2:
        if (a[0x2A] == 1 && a[0x29] != 0 && H(a, 0x36) < 0x1DB1) {
            if ((s16)(H(a, 0x44) -= 0xE0) < -0x1400) {
                H(a, 0x44) = -0x1400;
            }
        } else {
            v = H(a, 0x44);
            t = abs(v) - 0xE0;
            if (t <= 0) {
                t = 0;
            }
            if (v >= 0) {
                H(a, 0x44) = t;
            } else {
                H(a, 0x44) = -t;
            }
        }
        func_80056B48(a, 1);
        func_80055D5C(a);
        if ((s16)(H(a, 0x4A) += 0x400) > 0x3E00) {
            H(a, 0x4A) = 0x3E00;
        }
        W(a, 0x30) += H(a, 0x4A) << 8;
        func_8005444C(a);
        if (a[0x29] != 0) {
            func_8005314C(a);
            func_800551C4(a);
            a[4] = 1;
            a[0x148] = 0;
            H(a, 0x50) = 0;
            a[0x145] = 0;
            a[5] = 0x1A;
            a[6] = 0;
            a[7] = 0;
        }
        break;
    }
}

extern u8 D_800A4700[];
static inline void setpos(u8 *a, u8 *p, s16 ang, s16 r) {
    H(a, 0x2E) = H(p, 0x2E) + ((func_80083F50(ang) * (r + H(p, 0x80))) >> 12);
    H(a, 0x36) = H(p, 0x36) - ((func_80083E80(ang) * (r + H(p, 0x80))) >> 12);
}
static inline void reset(u8 *a) {
    a[0x164] = 0;
    W(a, 0x158) = 0;
    a[5] = 0;
    a[6] = 0;
    func_80054D14(a, 2, 3);
}
s32 func_8011099C(u8 *a, s32 m) {
    u8 *p;
    s32 r;
    s32 lim;
    s16 ang;
    s32 i;
    s16 d;

    if (a[0x29] != 0) {
        reset(a);
        return 0;
    }
    p = (u8 *)W(a, 0x158);
    if (H(a, 0x17E) >= 0) {
        r = 0x40;
        lim = 0x28;
    } else {
        r = 0x20;
        lim = 0x14;
    }
    ang = UH(a, 0x56) + 0x800;
    setpos(a, p, ang, r);
    i = m;
    if (a[0x165] != 0) {
        i = m + 3;
    }
    d = (s8)D_800A4700[i];
    switch (m) {
    case 0:
        H(a, 0x156) += d;
        if (!(lim - H(p, 0x84) < H(a, 0x156)) && !(p[0x29] & 1)) {
            H(a, 0x156) = lim - H(p, 0x84);
        }
        H(a, 0x32) = H(p, 0x32) + H(a, 0x156);
        func_800541F4(a, 1);
        break;
    case 1:
        H(a, 0x156) += d;
        H(a, 0x32) = H(p, 0x32) + H(a, 0x156);
        break;
    }
    func_80024AF0(a);
    if (func_8010F034(a) != 0) {
        p = D_1F800080_ddd3;
        setpos(a, p, ang, r);
        H(a, 0x32) = H(p, 0x32) + H(a, 0x156);
        W(a, 0x158) = (s32)p;
        if (m > 0 && (func_8005444C(a) & 1)) {
            reset(a);
            return 0;
        }
        if (a[0x15C] & 2) {
            if (a[6] != 2) {
                func_80074590(4, 0, 0);
                a[6] = 2;
            }
            func_80054D14(a, 0x18, 3);
        }
        return 1;
    }
    a[0x164] = 0;
    W(a, 0x158) = 0;
    func_80056D44(a, 0);
    return 0;
}

void func_80110CB8(u8 *a) {
    u16 t;
    switch (a[6]) {
    case 0:
        func_80054198(a);
        H(a, 0x6A) = 0;
        if (a[0x15C] & 2) {
            func_80054D14(a, 0x18, 3);
            a[6] = 2;
            func_8011099C(a, 2);
            break;
        }
        func_80054D14(a, 0x40, 3);
        a[6]++;
    case 1:
        func_80076D68(a);
        t = D_800ECF54;
        if (t & 0x10) {
            func_80054D14(a, 0x41, 0);
            func_8011099C(a, 0);
            if (!(D_1F80017C_0fe7 & 3)) {
                func_80074590(5, 3, -0x3C);
            }
        } else if (t & 0x40) {
            func_80054D14(a, 0x43, 0);
            func_8011099C(a, 1);
            if (!(D_1F80017C_0fe7 & 3)) {
                func_80074590(5, -2, -0x3C);
            }
        } else {
            func_80054D14(a, 0x40, 4);
            func_8011099C(a, 2);
        }
        if (func_80055824()) {
            a[5] = 4;
            a[6] = 2;
            a[0x164] = 0;
            a[7] = 0;
            W(a, 0x158) = 0;
            H(a, 0x58) = 0;
            H(a, 0x40) = 8;
            func_80074590(0x1D, 0, 0);
            func_80055E28(a, 0);
            a[0x149] = (a[0x14A] & 1) + 2;
            func_80054D14(a, 0x14, 0);
        }
        break;
    case 2:
        func_80076D68(a);
        if ((D_800E7E68 & 0x10) || func_80055824()) {
            a[5] = 7;
            a[6] = 2;
            a[7] = 0;
        } else if (D_800ECF54 & 0x40) {
            UH(a, 0x32) += 0x10;
            func_8011099C(a, 1);
            a[6] = 1;
        } else {
            func_8011099C(a, 2);
        }
        break;
    }
}

extern s8 D_1F800138[];
extern s8 D_1F80019B[];
void func_80110F38(void) {
    func_80045258(M2C_FIELD(*((volatile void **)D_1F800138), u8 *, 0x6E), 0xF);
    *((volatile s8 *)D_1F80019B) = 1;
    func_80051FB4();
}

s32 func_80110F78(s32 arg0, s32 arg1) {
    void *temp_a1;

    temp_a1 = M2C_FIELD(arg0, void **, 0x158);
    if (M2C_FIELD(temp_a1, u8 *, 2) == 0x41) {
        func_80110074(arg0, (s32) temp_a1, arg1);
    }
    return 0;
}

void func_80110FB4(u8 *a)
{
    if (a[0x2A] == 1 && a[0x29] != 0 && *(s16 *)(a + 0x36) < 0x1DB1) {
        if ((*(s16 *)(a + 0x44) -= 0xE0) < -0x1400) {
            *(s16 *)(a + 0x44) = -0x1400;
        }
    } else {
        s16 v = *(s16 *)(a + 0x44);
        s32 k = abs(v) - 0xE0;
        s16 m = k;
        if ((s16)k <= 0) {
            m = 0;
        }
        if (v >= 0) {
            *(s16 *)(a + 0x44) = m;
        } else {
            *(s16 *)(a + 0x44) = -m;
        }
    }
}

void func_8012E454();
u8 *func_8011105C(void) {
    u8 *p = func_8007A980(2, 3, 1);
    if (p != NULL) {
    M2C_FIELD(p, void **, 0x1C) = func_8012E454;
    p[2] = 0;
    p[0x28] |= 0x80;
    return p;
    }
}

extern u8 D_800BF841_5a20;
void func_80111A74(void);
#define PH_94d5(o) (*(s16 *)(p + (o)))
void func_801110A4(void) {
    u8 *p = D_800E7E80;
    u8 *g;

    func_80054198(p);
    g = D_800BF808;
    g[0xE] = 1;
    D_1F800184_12b4 = 0;
    switch (g[0xF]) {
    case 0:
        p[0x16B] = 8;
        p[5] = 0x24;
        p[6] = 0;
        D_1F80019C = 3;
        D_1F800210 = MEMBER_AT(u16, p, 0x140);
        func_80044BD4(func_80111A74, 0x1A, 0, 3);
        D_1F80019C = 0;
        break;
    case 1:
        p[0x2A] = 0xB;
        p[0x16B] = 0;
        p[0x146] = 0;
        PH_94d5(0x32) = -0x21C0;
        func_80056D44(p, 0);
        D_800BF841_5a20 = 0;
        D_1F80019C = 3;
        func_80044BD4(func_80111A74, 0x1C, 0, 3);
        D_1F80019C = 0;
        break;
    case 2:
        PH_94d5(0x2E) = 0x35BD;
        PH_94d5(0x36) = 0x3E49;
        p[0x16B] = 8;
        p[5] = 0x24;
        p[6] = 0;
        D_1F80019C = 3;
        D_1F800210 = MEMBER_AT(u16, p, 0x140);
        func_80044BD4(func_80111A74, 0x1E, 0, 3);
        D_1F80019C = 0;
        break;
    case 3:
        p[0x16B] = 0;
        p[0x146] = 0;
        PH_94d5(0x32) = -0x1E14;
        func_80056D44(p, 0);
        D_800BF841_5a20 = 0;
        D_1F80019C = 3;
        func_80044BD4(func_80111A74, 0x20, 0, 3);
        D_1F80019C = 0;
        break;
    case 7:
        D_1F80019C = 3;
        func_80044BD4(func_80111A74, 0x16, 0, 3);
        D_1F80019C = 0;
    case 6:
        p[5] = 0x24;
        p[0x16B] = 0;
        p[0x146] = 0;
        p[6] = 0;
        PH_94d5(0x36) = 0x1964;
        break;
    default:
        p[0x16B] = 8;
        p[5] = 0x24;
        p[6] = 0;
        D_1F800210 = MEMBER_AT(u16, p, 0x140);
        break;
    }
    func_80074F24(*(u8 *)&D_800BF870);
}

extern u8 D_800BF808_12b4[];
extern u8 D_800E8008_12b4[];
extern u8 D_800E7E80_12b4[];
extern s32 D_1F8000E0_12b4;
extern s16 D_1F8000D0_12b4[];
#define TAIL12B4() \
    H(t, 0x6A) = 0; \
    t[0x164] = 4; \
    t[0x147] = 0; \
    func_80055284(t); \
    func_80054D14(t, 0x1A, 0); \
    W(cam, 0x18) = 0; \
    H(cam, 0xE) = U(t, 0x32); \
    D_1F8000E0_12b4 = W(cam, 0xC); \
    func_8006D950(cam, cam + 8); \
    func_8006E0F0(cam); \
    func_8006E918(cam)
void func_801112B4(void)
{
    u8 *g = D_800BF808_12b4;
    u8 *cam = D_800E8008_12b4;
    u8 *t;
    s32 k;

    g[0xE] = 0;
    cam[0x64] = 0;
    D_1F800184_12b4 = 0;
    t = D_800E7E80_12b4;
    k = g[0xF];
    t[5] = 0x24;
    t[7] = 0;
    if (k == 0) {
        s16 *c = D_1F8000D0_12b4;

        t[6] = 0;
        c[1] = 0x43D0;
        c[5] = 0x22A0;
    } else if (k == 1) {
        g[0x39] = 0;
        t[6] = 3;
        func_80053D90(t);
        H(t, 0x2E) = 0x3D80;
        H(t, 0x32) = -0x2404;
        H(t, 0x36) = 0x2C81;
        t[0x2A] = 1;
        TAIL12B4();
    } else if (k == 2) {
        s16 *c;

        H(t, 0x2E) = 0x3897;
        H(t, 0x36) = 0x39FE;
        c = D_1F8000D0_12b4;
        t[6] = 0;
        c[1] = 0x401B;
        c[3] = -0x310C;
        c[5] = 0x3A1A;
    } else if (k == 3) {
        g[0x39] = 0;
        t[6] = 3;
        t[7] = 1;
        func_80053D90(t);
        H(t, 0x2E) = 0x3A80;
        H(t, 0x32) = -0x2108;
        H(t, 0x36) = 0x1C71;
        TAIL12B4();
    } else if (k == 6) {
        t[6] = 0;
        H(t, 0x36) = 0x1A5E;
    } else {
        t[6] = 0;
    }
    func_80054198(t);
    t[0x16B] = 0;
}

typedef struct { s16 xl, x, yl, y, zl, z; } Pos1480;
extern s16 D_1F8000D0_1480[];
extern s16 D_1F8000EE_1480;
extern u8 D_800BF871_1480;
#define COPY1480() \
    a[0x64] |= 0x80; \
    H(a, 0xA) = U(b, 0x2E); \
    H(a, 0xE) = U(b, 0x32); \
    H(a, 0x12) = U(b, 0x36); \
    func_8006E3F4(a, a + 8)
void func_80111480(u8 *a)
{
    Pos1480 pos;
    u8 *b = D_800E7E80;

    switch (a[3]) {
    case 0:
        if (D_800BF871_1480 == 6) {
            s16 *c = D_1F8000D0_1480;

            c[1] = 0x33A7;
            c[3] = -0x31F8;
            c[5] = 0x4C17;
            a[3] = 4;
        } else {
            a[3]++;
        }
    case 1:
        a[0x72] = 0;
        if (b[0x2A] == 1) {
            if (D_800BF816 != 0) {
                s16 *c = D_1F8000D0_1480;

                if (c[5] < 0x29F9) {
                    a[0x66] |= 1;
                    c[5] = 0x29F8;
                } else if (c[5] >= 0x2F9E) {
                    a[0x66] |= 1;
                    c[5] = 0x2F9E;
                }
            } else {
                s16 *c = D_1F8000D0_1480;

                if (c[5] < 0x12FD) {
                    a[0x66] |= 1;
                    c[5] = 0x12FC;
                } else if (U(b, 0x36) >= 0x2440 && U(b, 0x36) < 0x2710 && H(b, 0x32) >= -0x2327) {
                    a[0x72] = 2;
                }
            }
        } else if (b[0x2A] == 9) {
            a[3] = 4;
        } else if (b[0x2A] == 0xB) {
            a[3]++;
        } else if (b[0x2A] >= 3) {
            a[3] = 3;
        }
        break;
    case 2:
        if (b[0x2A] == 1) {
            a[3]--;
        }
        {
            s16 *c = D_1F8000D0_1480;

            if (c[5] < 0x2761) {
                a[0x66] |= 1;
                c[5] = 0x2760;
            } else if (c[5] >= 0x29E8) {
                a[0x66] |= 1;
                c[5] = 0x29E8;
            }
        }
        break;
    case 3:
        {
            s16 *c = D_1F8000D0_1480;

            c[0xF] = -0x6D6;
            a[0x72] = 0;
            if (D_800BF871_1480 >= 1 && D_800BF871_1480 <= 3) {
                c[0xF] = -0x9F6;
                if (b[0x61] != 0) {
                    a[0x72] = 0x40;
                }
                if (c[5] < 0x447F) {
                    a[0x66] |= 1;
                    c[5] = 0x447E;
                } else if (c[5] >= 0x4C14) {
                    a[0x66] |= 1;
                    c[5] = 0x4C14;
                }
                {
                    s16 *c2 = D_1F8000D0_1480;

                    if (c2[3] < -0x3CF0) {
                        a[0x74] = 2;
                        a[0x66] |= 2;
                        c2[3] = -0x3CF0;
                        H(a, 0x4A) = -0x3CF0;
                    } else {
                        a[0x74] = 0;
                    }
                }
            } else {
                if (b[0x2A] < 3) {
                    a[3] = 1;
                } else if (b[0x2A] == 3) {
                    if (H(b, 0x36) >= 0x3BC4) {
                        a[0x72] = 2;
                    }
                } else if (b[0x2A] >= 4) {
                    a[3]++;
                }
            }
        }
        break;
    case 4:
        a[0x72] = 0;
        H(a, 0x56) = 0x100;
        a[0x64] &= 0x7F;
        D_1F8000EE_1480 = -0x6D6;
        H(a, 0x26) = 0;
        switch (b[0x2A]) {
        case 1:
            a[3] = 1;
            break;
        case 3:
            a[3] = 3;
            break;
        case 6:
            if (D_800BF816 != 0) {
                s16 *c = D_1F8000D0_1480;

                if (c[5] < 0x174E) {
                    a[0x66] |= 1;
                    c[5] = 0x174E;
                }
            } else {
                if (H(b, 0x36) >= 0x2710) {
                    H(a, 0x56) = 0x280;
                    D_1F8000EE_1480 = -0x73A;
                    break;
                }
                if (H(b, 0x36) < 0x1CA6) {
                    H(a, 0x26) = -0x190;
                    D_1F8000EE_1480 = -0x5AA;
                }
                {
                    s16 *c = D_1F8000D0_1480;

                    if (c[5] < 0x1C85) {
                        a[0x66] |= 1;
                        c[5] = 0x1C84;
                    }
                }
            }
            break;
        case 7:
            H(a, 0x26) = -0x3E8;
            D_1F8000EE_1480 = -0x546;
            break;
        case 8:
            {
                s16 *c = D_1F8000D0_1480;

                if (c[5] < 0x142A) {
                    a[0x66] |= 1;
                    c[5] = 0x142A;
                }
            }
            break;
        case 9:
            a[0x72] = 3;
            break;
        case 10:
            if (D_800BF816 != 0) {
                if (H(b, 0x36) < 0x3E79) {
                    a[0x72] = 3;
                } else if (H(b, 0x36) >= 0x49F4) {
                    if (H(b, 0x36) >= 0x4A43) {
                        COPY1480();
                        pos.x = 0x33A7;
                        pos.y = -0x31F8;
                        pos.z = 0x4C17;
                        func_8006CEC4(D_1F8000D0_1480, &pos, 0xE0);
                    } else {
                        a[0x72] = 2;
                    }
                }
            } else {
                COPY1480();
                pos.x = 0x401B;
                pos.y = -0x310C;
                pos.z = 0x3A1A;
                func_8006CEC4(D_1F8000D0_1480, &pos, 0x200);
            }
            break;
        }
        break;
    }
}

extern s8 D_1F800138[];
extern s8 D_1F80019B[];
void func_80111A74(void) {
    func_80045258(M2C_FIELD(*((volatile void **)D_1F800138), u8 *, 0x6E), 0xF);
    *((volatile s8 *)D_1F80019B) = 1;
    func_80051FB4();
}

extern u8 D_1F8000D0[];
void func_80111AB4(u8 *a)
{
    u8 *p = a + 0x38;

    func_8006D934(a, p);
    func_8006D950(a, p);
    if (a[0x76] == 0) {
        u8 *c;
        func_8006DAD8(a);
        func_8006DEF0(a);
        c = D_1F8000D0;
        if (*(s16 *)(c + 0xA) < 0x447F) {
            *(s16 *)(c + 0xA) = 0x447E;
        } else if (*(s16 *)(c + 0xA) >= 0x4C14) {
            *(s16 *)(c + 0xA) = 0x4C14;
        }
    }
    func_8006D02C(a);
}

extern u8 D_800BF808_s05[];
extern u8 D_800BF871_s05;
extern u8 D_8013BF18[];
extern u8 *D_8013BEF4[];
u8 *func_80072DDC();
u8 *f_SpawnKujaraSummitRareShrimpActor(void *a0, s32 a1);
void f_SpawnKujaraSummitSceneActorsFromPlacementTable(u8 *a, s32 mode)
{
    u8 *e;
    u8 *g;
    u8 *h;
    u8 *p;

    if (D_800BF871_s05 >= 1 && D_800BF871_s05 <= 3) {
        e = D_8013BF18;
    } else {
        e = D_8013BEF4[mode];
    }
    H(a, 8) = 0;
    if (e[0] == 0xFF) {
        return;
    }
    do {
        h = (u8 *)&D_800BF870;
        g = D_800BF808_s05;
        if (e[0xB] == 1 && ((U(h, 0x5E6) >> D_800BF870.unk0) & 1)) {
            goto next;
        }
        if (e[0xB] == 2 && h[3] != 0) {
            goto next;
        }
        if (mode != 0 && H(a, 8) >= 0xF) {
            goto next;
        }
        switch (e[0xA]) {
        case 0:
            break;
        case 1:
            U(g, 8) = U(e, 4);
            U(g, 0xA) = U(e, 6);
            U(g, 0xC) = U(e, 8);
            break;
        case 2:
            if (e[3] == 0) {
                if (h[0x5D] != 0xFF) {
                    break;
                }
                goto next;
            }
            if (e[3] != 1) {
                break;
            }
            if (h[0x5D] == 0xFF) {
                break;
            }
            goto next;
        case 3:
            if (h[0xB9] == 0xFF) {
                break;
            }
            goto next;
        case 4:
            if (h[0xB4] != 0xFF) {
                break;
            }
            goto next;
        case 7:
            switch (e[3]) {
            case 0:
            case 1:
            case 2:
                if (!((h[0x154] >> e[3]) & 1)) {
                    break;
                }
                goto next;
            case 6:
            case 7:
            case 8:
                if ((h[0x154] >> 4) <= e[3] - 6) {
                    goto next;
                }
            case 4:
            case 5:
                if (!(U(h, 0x5E6) & 0x20)) {
                    break;
                }
                goto next;
            case 10:
            case 11:
            case 12:
                if (h[0xBB] == 0) {
                    goto next;
                }
                if (!((h[0x1DD] >> (e[3] - 10)) & 1)) {
                    break;
                }
                goto next;
            case 50:
            case 51:
                if (!(U(h, 0x5E6) & 0x20)) {
                    goto next;
                }
                break;
            case 52:
            case 53:
            case 54:
                if (!((h[0x1DD] >> (e[3] - 0x34)) & 1)) {
                    goto next;
                }
                if (h[0xBB] == 0) {
                    goto next;
                }
                break;
            }
            break;
        case 8:
            if (h[0x5D] != 0xFF) {
                break;
            }
            goto next;
        case 11:
            if (!(h[0x150] & 1)) {
                goto next;
            }
            break;
        case 12:
            if (!(h[0x150] & 2)) {
                goto next;
            }
            break;
        case 13:
            if (!(h[0x150] & 4)) {
                goto next;
            }
            break;
        case 14:
            if (!(h[0x150] & 8)) {
                goto next;
            }
            break;
        case 15:
            if (h[0x155] == 0) {
                break;
            }
            goto next;
        case 16:
            if (h[0x155] == 0) {
                goto next;
            }
            if (h[0x155] < 6) {
                break;
            }
            goto next;
        case 17:
            if (!(h[0x15C] & 0x80)) {
                break;
            }
            f_SpawnKujaraSummitRareShrimpActor(0, 1);
            goto next;
        case 18:
            func_800310F4(0x600, 0);
            goto next;
        case 19:
            if (h[0xAC] != 0xFF) {
                goto next;
            }
            if (h[0xAD] != 0xFF) {
                break;
            }
            goto next;
        case 21:
            if (h[0x1A1] == 0) {
                break;
            }
            goto next;
        case 22:
            if (h[0xB9] == 0xFF) {
                goto next;
            }
            if (h[0xB9] == 0) {
                break;
            }
            if (h[0xB9] & (4 << e[3])) {
                break;
            }
            goto next;
        case 23:
            if (h[0xA7] != 0xFF) {
                break;
            }
            if (h[0xA1] != 0xFF) {
                break;
            }
            goto next;
        case 24:
            if (h[3] == 0) {
                goto next;
            }
            if (!((h[0x1CD] >> e[3]) & 1)) {
                break;
            }
            goto next;
        case 25:
            if (h[3] == 0) {
                goto next;
            }
            break;
        }
        p = func_80072DDC(a, e[0], e[1], e[2]);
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

extern u8 D_800BF839;
void f_UpdateKujaraSummitSceneController(u8 *a) {
    u8 *g;
    u8 *p;
    u8 *h;

    switch (a[4]) {
    case 0:
        a[4] = 1;
        f_SpawnKujaraSummitSceneActorsFromPlacementTable(a, 0);
        func_8004D8D8(8, 0);
        func_801350B4();
        func_80136434();
        func_800752B4(0);
        {
            u8 *g0 = D_800BF808;
            if (g0[0xE] != 0 && g0[0xF] == 2) {
                a[3] = g0[0xF] + 1;
                f_SpawnKujaraSummitSceneActorsFromPlacementTable(a, 3);
                a[5] = 3;
            }
        }
        func_80075D24(0x1FFF);
        break;
    case 1:
        if (func_80026AD0(a) != 0) {
            f_SpawnKujaraSummitSceneActorsFromPlacementTable(a, a[3]);
        }
        p = D_800E7E80;
        g = D_800BF808;
        if (g[0xE] != 0 && g[0xF] == 0 && *(s16 *)(p + 0x36) >= 0x3297) {
            *(s16 *)(p + 0x36) = 0x3296;
        }
        h = (u8 *)&D_800BF870;
        if (h[0x155] == 3 && D_800BF839 != 0) {
            h[0x155] = 4;
        }
        func_80026A68(a);
        break;
    case 2:
        break;
    case 3:
        func_8007ADD0(a);
        break;
    }
}

typedef struct { u8 a; u8 b; s16 c; s32 pad; } QHud;
typedef struct { s16 x; s16 y; s32 z; s32 pad[8]; } RHud;
typedef struct { u8 pad[0x54]; u32 f54; } G808;
extern s32 D_800BF858;
extern s8 *D_800ECF58_3138[];
extern void *D_80017334_ae99[];
extern void *D_80017768[];
extern u16 D_8013C3A4[];
extern u8 D_8013C3B4[];
extern u16 D_8013C398[];
extern u32 *D_80140E44;
extern G808 D_800BF808_2f96;
void func_801121AC(void) {
    QHud q;
    RHud r;
    s32 d[5];
    s32 i;
    s32 t;
    u16 n;
    s32 k;
    s32 j;

    t = D_800BF858;
    d[0] = t / 1800;
    t %= 1800;
    d[1] = t / 300;
    d[2] = t / 30 - (t / 300) * 10;
    t %= 30;
    d[4] = (t * 100 / 30) % 10;
    d[3] = t / 3;
    q.b = 0;
    q.a = 0;
    r.z = 0;
    q.c = 0x28DE;
    r.y = 0xD0;
    for (i = 0; i < 5; i++) {
        r.x = D_8013C3A4[i];
        k = D_8013C3B4[d[i]];
        func_8007E6DC(&r, D_80017334_ae99[k], D_800ECF58_3138[0], &q);
    }
    q.c = 0;
    r.x = D_8013C3A4[5];
    func_8007E6DC(&r, D_80017768[0], D_800ECF58_3138[0], &q);
    r.x = D_8013C3A4[6];
    func_8007E6DC(&r, D_80017768[-1], D_800ECF58_3138[0], &q);
    q.b = 0;
    q.a = 0;
    r.z = 0;
    r.y = 0xD0;
    n = D_1F80017C_0fe7 % 10;
    {
    register u32 *spr __asm__("$16");
    spr = D_80140E44;
    k = n / 5;
    spr += k;
    for (i = 0; i < 6;) {
        if (i < D_800BF808_2f96.f54) {
            q.c = 0;
        } else {
            q.c = -0x8000;
            __asm__("");
        }
        {
            register RHud *a0r __asm__("$4") = &r;
            register u32 *a1r __asm__("$5") = spr;
            register QHud *a3r __asm__("$7") = &q;
            __asm__("" : : "r"(a0r), "r"(a1r), "r"(a3r));
            r.x = D_8013C398[i];
            i++;
            func_8007E6DC(a0r, a1r, D_800ECF58_3138[10], a3r);
        }
    }
}

}

extern u8 D_800BF9CA;
extern char D_801097F0[];
void f_DrawKujaraWashingLevelLabel(void *unused)
{
    char buf[0x20];
    s32 n = D_800BF9CA + 1;

    func_8009B0C0(buf, D_801097F0, n);
    func_80079374(0x80, 0x70, 0, buf, 4);
}

extern u8 D_800BF9BF;
void func_801124FC(u8 *a) {
    u8 *e = D_800E7E80;
    switch (a[5]) {
    case 0:
        if (e[5] != 0x12) return;
        a[5]++;
        func_80042354(1, 1);
        func_80054198(e);
        D_800BF9BF = 1;
        *(s16 *)(a + 0x60) = 0x3AEE;
        *(s16 *)(a + 0x62) = -0x1B3F;
        *(s16 *)(a + 0x64) = 0x1425;
        return;
    case 1:
        if (func_80041438(e, 0x800, 0x100) != 0) {
            { u8 *g = (u8 *)&D_800BF870; g[0x14F] |= 0x80; }
            a[5]++;
        }
        *(u16 *)(a + 0x56) = *(u16 *)(e + 0x56);
        break;
    case 2:
        if (D_800BF9BF & 0x80) break;
        a[5]++;
        break;
    case 3:
        if (func_80042728() == 0) break;
        a[5]++;
        break;
    case 4:
        if (func_8004B528(a, 0) != 1) break;
        a[5]++;
        func_8004ED94(0x36, 0x41);
        D_800BF9BF = 2;
        break;
    case 5:
        if (func_8004B528(a, 0) != 2) break;
        a[4] = 3;
        break;
    }
    func_8004BD64(a, 0, *(s32 *)(e + 0xDC), *(s32 *)(e + 0xD0), 0);
    a[1] = 1;
    func_80077EFC(a);
}

void func_801126C0(void *arg0) {
    u8 temp_v1;

    temp_v1 = M2C_FIELD(arg0, u8 *, 4);
    switch (temp_v1) {                              /* irregular */
    case 0:
        if (M2C_FIELD(arg0, u8 *, 3) == 0) {
            func_8004BEF4(arg0);
        }
        M2C_FIELD(arg0, u8 *, 4) = (u8) (M2C_FIELD(arg0, u8 *, 4) + 1);
        return;
    case 1:
        if (M2C_FIELD(arg0, u8 *, 3) == 0) {
            func_801124FC(arg0);
            return;
        }
    case 2:
        return;
    case 3:
        func_8007A624(arg0);
        break;
    }
}

typedef struct {
    s16 x, y, z, p;
} SV;
extern SV D_1F8000C0_d117;
extern u8 D_8013C4D0[];
void f_RunKujaraQuestPickupAcquisition(u8 *a) {
    u8 *t = D_800E7E80;
    SV *v;
    switch (a[5]) {
    case 0:
        func_80042354(1, 1);
        if (t[0x164] == 0) {
            func_80054198(t);
        }
        H(a, 0x40) = 0;
        a[5]++;
        break;
    case 1:
        if (++H(a, 0x40) >= 3) {
            a[5]++;
        }
        break;
    case 2:
        if (t[0x29] != 0 || t[0x164] != 0) {
            a[0x7A] = 0;
            func_80040CDC(a, 0, D_8013C4D0);
            a[0x70] = 2;
            a[5]++;
        }
        break;
    case 3:
        func_8007778C(a);
        if (a[0x70] == 0xFF) {
            func_8004A3D4(a);
            a[4] = 3;
        } else {
            D_1F8000C0_d117.x = 0;
            v = &D_1F8000C0_d117;
            v->y = 0;
            v->z = 0;
            func_8004BD64(a, 0, W(t, 0xDC), W(t, 0xD0), v);
            func_80041098(a);
        }
        break;
    }
}

static inline void func_80112D8C_inl(u8 *p)
{
    *(s16 *)(p + 0x2E) = *(s16 *)(*(u8 **)(p + 0x10) + 0x2E);
    *(s16 *)(p + 0x32) = *(s16 *)(*(u8 **)(p + 0x10) + 0x32) - 0x64;
    *(s16 *)(p + 0x36) = *(s16 *)(*(u8 **)(p + 0x10) + 0x36);
}
static inline void func_80112DBC_inl(u8 *a)
{
    if (a[5] == 0) {
        a[5] = 1;
        a[0] = 1;
        *(s16 *)(a + 0x80) = 0x20;
        *(s16 *)(a + 0x82) = 0x40;
        *(s16 *)(a + 0x84) = 0x40;
        *(s16 *)(a + 0x86) = 0x80;
        func_80041194(a, (s16)(*(s16 *)(a + 0x82) - *(s16 *)(a + 0x80)), 0, 0);
        *(s16 *)(a + 0x5A) = 0x400;
    }
}
/* func_80112D28, inlined */
static inline void inl_80112D28(u8 *p)
{
    *(s32 *)(p + 0x3C) = D_800ECF80;
    func_80077B38(p, D_80140E40_ebd8, 0);
    p[0xD] = 0;
    *(s16 *)(p + 0x5C) = 0;
    p[0xB] = 0x10;
    *(s16 *)(p + 0x5A) = 0;
    p[0x47] = 0;
    p[8] = 0;
    func_8004B354(p, 0);
}
/* func_80112E38, inlined */
static inline void inl_80112E38(u8 *a)
{
    if (D_800BF816 == 0) {
        a[4] = 3;
        return;
    }
    switch (a[0x5E]) {
    case 0:
        func_80112D8C_inl(a);
        break;
    case 1:
        func_80112DBC_inl(a);
        break;
    }
    func_8007778C(a);
    func_8004B374(a, 0);
}
/* f_CollectLargeFusePickup, inlined */
static inline void inl_80112F30(void *arg0) {
    func_8004D4C4(0x4E, 1);
    func_8004B0D8(arg0);
    D_800BF870.pad1[0x149] |= 2;
    func_80040B48(0x7A);
    M2C_FIELD(arg0, s8 *, 4) = 3;
}
static inline u8 *follow_parent(u8 *a)
{
    u8 *p = *(u8 **)(a + 0x14);

    if (p != NULL) {
        a[0x2A] = p[0x2A];
        *(s16 *)(a + 0x2E) = *(s16 *)(p + 0x2E);
        *(s16 *)(a + 0x32) = *(s16 *)(p + 0x32);
        *(s16 *)(a + 0x36) = *(s16 *)(p + 0x36);
    }
    return p;
}
void f_UpdateKujaraSummitQuestPickupActor(u8 *a)
{
    u8 *p;
    u8 *g;
    s16 r;
    s16 h;

    switch (a[4]) {
    case 0:
        switch (a[3]) {
        case 0:
            inl_80112D28(a);
            break;
        case 1:
            r = 0x28;
            h = 0x50;
            *(s16 *)(a + 0x82) = h;
            *(s16 *)(a + 0x86) = h;
            h = 0x56;
            a[0] = 1;
            a[0x47] = 0;
            *(s16 *)(a + 0x5A) = 0;
            *(s16 *)(a + 0x5C) = 0;
            *(s16 *)(a + 0x80) = r;
            *(s16 *)(a + 0x84) = r;
            *(s16 *)(a + 0x68) = h;
            break;
        case 2:
            r = 0x28;
            h = 0x50;
            *(s16 *)(a + 0x82) = h;
            *(s16 *)(a + 0x86) = h;
            h = 0x25;
            a[0] = 1;
            a[0x47] = 0;
            *(s16 *)(a + 0x5A) = 0;
            *(s16 *)(a + 0x5C) = 0;
            *(s16 *)(a + 0x80) = r;
            *(s16 *)(a + 0x84) = r;
            *(s16 *)(a + 0x68) = h;
            break;
        case 3:
            r = 0x28;
            h = 0x50;
            *(s16 *)(a + 0x82) = h;
            *(s16 *)(a + 0x86) = h;
            h = 0x86;
            a[0] = 1;
            a[0x47] = 0;
            *(s16 *)(a + 0x5A) = 0;
            *(s16 *)(a + 0x5C) = 0;
            *(s16 *)(a + 0x80) = r;
            *(s16 *)(a + 0x84) = r;
            *(s16 *)(a + 0x68) = h;
            break;
        }
        a[4]++;
        break;
    case 1:
        switch (a[3]) {
        case 0:
            inl_80112E38(a);
            break;
        case 1:
            if (a[5] == 0) {
                p = follow_parent(a);
                if (p == NULL || p[4] >= 2) {
                    a[5]++;
                }
            }
            func_8007778C(a);
            break;
        case 2:
            func_8007778C(a);
            break;
        case 3:
            func_8007778C(a);
            break;
        }
        break;
    case 2:
        switch (a[3]) {
        case 0:
            inl_80112F30(a);
            break;
        case 1:
            f_RunKujaraQuestPickupAcquisition(a);
            break;
        case 2:
            if (func_80040B48(0x1A) >= 0) {
                D_800BF870.pad1[0x197] |= 4;
                func_8004A3D4(a);
            }
            a[4] = 3;
            break;
        case 3:
            D_800BF870.pad1[0x197] |= 8;
            func_8004A3D4(a);
            a[4] = 3;
            break;
        }
        break;
    case 3:
        func_8007A624(a);
        break;
    }
}

void f_UpdateKujaraSummitQuestPickupActor();
u8 *func_80112CD8(void *a0, s32 a1)
{
    u8 *r = func_80072DDC(a0, 0x80, 5, 3);

    if (r == 0) {
        return 0;
    }
    r[3] = 0;
    r[0x5E] = a1;
    *(void **)(r + 0x1C) = f_UpdateKujaraSummitQuestPickupActor;
    return r;
}

void func_80112D28(u8 *p)
{
    *(s32 *)(p + 0x3C) = D_800ECF80;
    func_80077B38(p, D_80140E40_ebd8, 0);
    p[0xD] = 0;
    *(s16 *)(p + 0x5C) = 0;
    p[0xB] = 0x10;
    *(s16 *)(p + 0x5A) = 0;
    p[0x47] = 0;
    p[8] = 0;
    func_8004B354(p, 0);
}

void func_80112D8C(u8 *p)
{
    *(s16 *)(p + 0x2E) = *(s16 *)(*(u8 **)(p + 0x10) + 0x2E);
    *(s16 *)(p + 0x32) = *(s16 *)(*(u8 **)(p + 0x10) + 0x32) - 0x64;
    *(s16 *)(p + 0x36) = *(s16 *)(*(u8 **)(p + 0x10) + 0x36);
}

void func_80112DBC(u8 *a)
{
    if (a[5] == 0) {
        a[5] = 1;
        a[0] = 1;
        *(s16 *)(a + 0x80) = 0x20;
        *(s16 *)(a + 0x82) = 0x40;
        *(s16 *)(a + 0x84) = 0x40;
        *(s16 *)(a + 0x86) = 0x80;
        func_80041194(a, (s16)(*(s16 *)(a + 0x82) - *(s16 *)(a + 0x80)), 0, 0);
        *(s16 *)(a + 0x5A) = 0x400;
    }
}

void func_80112E38(u8 *a)
{
    if (D_800BF816 == 0) {
        a[4] = 3;
        return;
    }
    switch (a[0x5E]) {
    case 0:
        func_80112D8C_inl(a);
        break;
    case 1:
        func_80112DBC_inl(a);
        break;
    }
    func_8007778C(a);
    func_8004B374(a, 0);
}

void f_CollectLargeFusePickup(void *arg0) {
    func_8004D4C4(0x4E, 1);
    func_8004B0D8(arg0);
    D_800BF870.pad1[0x149] |= 2;
    func_80040B48(0x7A);
    M2C_FIELD(arg0, s8 *, 4) = 3;
}

void func_80112F88(u8 *a)
{
    u8 *p = *(u8 **)(a + 0x10);
    s16 k;

    switch (a[5]) {
    case 0:
        *(s16 *)(a + 0x2E) = *(s16 *)(p + 0x2E);
        *(s16 *)(a + 0x32) = *(s16 *)(p + 0x32) - 0xA0;
        *(s16 *)(a + 0x36) = *(s16 *)(p + 0x36);
        func_8004766C(a);
        func_80049760(a);
        *(s16 *)(a + 0x44) = 0x1000;
        *(s16 *)(a + 0x4A) = -0x200;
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
        if (*(s16 *)(a + 0x78) > 0) {
            *(s32 *)(a + 0x2C) += *(s16 *)(a + 0x44) * *(s16 *)(a + 0x48);
            *(s32 *)(a + 0x34) += *(s16 *)(a + 0x44) * *(s16 *)(a + 0x4C);
        } else {
            *(s32 *)(a + 0x2C) -= *(s16 *)(a + 0x44) * *(s16 *)(a + 0x48);
            *(s32 *)(a + 0x34) -= *(s16 *)(a + 0x44) * *(s16 *)(a + 0x4C);
        }
        *(s32 *)(a + 0x30) += *(s16 *)(a + 0x44) * *(s16 *)(a + 0x4A);
        func_8004766C(a);
        if (func_80049250(a, 0, 0x32) == 1) {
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
    if (func_8007778C(a) != 0) {
        func_80077B5C(a);
    }
}

typedef struct {
    u8 x0;
    u8 pad1;
    s16 x2;
} S4;
extern S4 D_8013C510[];
void func_8011318C(s32 i)
{
    S4 *e = &D_8013C510[i];
    s32 v = e->x2;

    if (!(e->x0 & 0x80)) {
        func_8004D7EC(v, 1);
    } else {
        func_8004D868(v, 1);
    }
}

extern u8 D_8004C238[];
extern s32 D_800BF85C;
s32 func_801131E0(u8 *p, s32 i)
{
    S4 *e;
    s32 r;

    p[0xC] = 5;
    p[2] = 4;
    *(void **)(p + 0x1C) = D_8004C238;
    e = &D_8013C510[i];
    p[3] = e->pad1;
    p[0x5E] = e->x0 & 0x7F;
    *(s16 *)(p + 0x60) = 1;
    *(s16 *)(p + 0x62) = e->x2;
    *(s16 *)(p + 0x64) = 2;
    if (e->x0 & 0x80) {
        *(s16 *)(p + 0x64) = 6;
    }
    r = func_8004A828(p, e);
    p[4] = 1;
    p[5] = 0;
    p[6] = 0;
    p[7] = 0;
    return r;
}

void func_80113294(u8 *p, s32 a1)
{
    u8 *r = func_8004C0E4(p, a1 + 6, 0);

    if (r) {
        *(s16 *)(r + 0x2E) = *(s16 *)(p + 0x2E);
        *(s16 *)(r + 0x32) = *(s16 *)(p + 0x32);
        *(s16 *)(r + 0x36) = *(s16 *)(p + 0x36);
    }
}

void func_801132F0(u8 *p)
{
    switch (p[5]) {
    case 0:
        p[5]++;
        p[0] = 1;
    case 1:
        func_8007778C(p);
        func_80077B5C(p);
        break;
    }
}

extern u8 D_800ECF58[];
extern u8 D_8013B634[];
extern u8 D_80140F7C_8010[];
extern u8 D_800A3D18[];
s32 func_80113348(u8 *p)
{
    u8 *s = D_800ECF58;
    s32 k;

    if (func_800519E0(p, 0xF, *(s32 *)(s + 0x3C), D_8013B634) != 0) {
        return 0;
    }
    *(s32 *)(p + 0x3C) = *(s32 *)(s + 0x38);
    func_80040CDC(p, D_80140F7C_8010, D_800A3D18);

    p[0x7B] = 0x1D;
    p[0xB] = 0;
    p[0] = 1;
    *(s16 *)(p + 0x80) = 0x50;
    *(s16 *)(p + 0x82) = 0xA0;
    *(s16 *)(p + 0x84) = 0x80;
    *(s16 *)(p + 0x86) = 0xE0;
    p[0x2B] = 0;
    p[0x29] = 0;
    *(s16 *)(p + 0x54) = 0;
    p[0x46] = 0x1D;
    p[0xB] = (p[0xB] & 0xC0) | 0x80;
    func_80041718(p, p[0x7B], 1);
    p[0x2A] = 0x2B;
    *(s32 *)(p + 0x2C) = 0x3A800000;
    *(s32 *)(p + 0x30) = 0xD6FC0000;
    *(s32 *)(p + 0x34) = 0x12F00000;
    p[0xBE] = 1;
    func_80041194(p, 0x60, 1, 0);
    func_8004130C(p, 1);
    *(s16 *)(p + 0x44) = 0;
    *(s16 *)(p + 0x52) = 0;
    return 1;
}

typedef struct { s16 pad0, a, pad1, b, pad2, c; } V254;
#define UH(p,o) (*(u16 *)((u8 *)(p) + (o)))
s32 func_80113468(u8 *a, s16 f) {
    V254 v;
    s32 d = 0;
    u8 *o;
    if (a[0xBE] == 0) {
        if (H(a,0x36) > 0x1643) {
            H(a,0x36) = 0x1644;
        }
        if (H(a,0x36) > 0x1517) {
            d = 1;
        }
    } else {
        if (H(a,0x36) < 0x128F) {
            H(a,0x36) = 0x128E;
        }
        if (H(a,0x36) < 0x13BB) {
            d = 1;
        }
    }
    if (d != 0 || f == 0) {
        H(a,0x52) -= 0x280;
        if (H(a,0x52) <= 0) {
            if (H(a,0x4A) == 0) {
                a[0xB] = (a[0xB] & 0xC0) | 0x80;
                if (f == 0) {
                    return 1;
                }
                H(a,0x52) = 0x1A00;
                a[0xBE] = 1 - a[0xBE];
                if (a[0x46] != 0x1E) {
                    func_800416A8(a, 0xE, D_80140F7C_8010);
                    func_80041718(a, 0x1E, 4);
                }
            } else {
                H(a,0x52) = 0;
            }
        } else {
            if (H(a,0x4A) == 0) {
                a[0xB] = (a[0xB] & 0xC0) | 0x80;
                if ((D_1F80017C_0fe7 & 3) == 0) {
                    v.a = H(a,0x2E);
                    v.b = UH(a,0x32) + (UH(a,0x86) - UH(a,0x84));
                    v.c = H(a,0x36);
                    o = func_8003116C(0, &v, -0x5A);
                    if (o != 0) {
                        o[0x28] |= 0x80;
                    }
                }
                if (a[0x46] != 0x1F) {
                    func_800416A8(a, 0xE, D_80140F7C_8010);
                    func_80041718(a, 0x1F, 8);
                }
            }
        }
    } else {
        H(a,0x52) += 0x60;
        if (H(a,0x52) >= 0x1E00) {
            H(a,0x52) = 0x1E00;
        }
    }
    return 0;
}

void func_801136A8(u8 *a)
{
    s32 t;
    s32 q;
    s32 r;

    if (D_1F800137 != 0) {
        return;
    }
    if (D_800BF809 != 0) {
        return;
    }
    switch (a[6]) {
    case 0:
        if (H(a, 0x36) < 0x13BB) {
            a[0xBE] = 0;
        } else {
            s32 v;

            if (H(a, 0x36) >= 0x1518) {
                v = 1;
            } else {
                v = func_8009A450() & 1;
            }
            a[0xBE] = v;
        }
        H(a, 0x52) = 0x1A00;
        if (a[0xBE] == 0) {
            H(a, 0x44) = H(a, 0x52);
        } else {
            H(a, 0x44) = -H(a, 0x52);
        }
        func_8004130C(a, 0);
        if (a[0x46] != 0x1E) {
            func_800416A8(a, 0xE, D_80140F7C_8010);
            func_80041718(a, 0x1E, 4);
        }
        r = func_8009A450();
        t = func_8009A450();
        r &= 1;
        r *= 30;
        t = (t & 0xF) + 0x1E;
        H(a, 0x40) = r + t;
        if ((func_8009A450() & 7) >= 3) {
            H(a, 0x42) = H(a, 0x40) / 4;
        } else {
            H(a, 0x42) = 0;
        }
        H(a, 0x4A) = 0;
        a[6]++;
        break;
    case 1:
        if (H(a, 0x40) != 0) {
            H(a, 0x40)--;
        }
        if (H(a, 0x42) != 0 && --H(a, 0x42) == 0) {
            H(a, 0x4A) = -0x4080;
            H(a, 0x50) = 0x380;
            if (a[0x46] != 0x14) {
                func_800416A8(a, -1, 0);
                func_80041718(a, 0x14, 4);
            }
            a[0xB] &= 0x3F;
        }
        func_8004766C(a);
        W(a, 0x30) += H(a, 0x4A) << 8;
        func_80041A1C(a, 1);
        func_80041938(a, 0, (s16)(UH(a, 0x86) - UH(a, 0x84)));
        if (H(a, 0x4A) != 0) {
            if (a[0x29] != 0 && H(a, 0x4A) > 0) {
                H(a, 0x4A) = 0;
                a[0xB] = (a[0xB] & 0xC0) | 0x80;
                if (a[0x46] != 0x1E) {
                    func_800416A8(a, 0xE, D_80140F7C_8010);
                    func_80041718(a, 0x1E, 0);
                }
            } else {
                H(a, 0x4A) += H(a, 0x50);
                if (H(a, 0x4A) == 0) {
                    H(a, 0x4A) = 1;
                } else if (H(a, 0x4A) > 0x3A80) {
                    H(a, 0x4A) = 0x3A80;
                }
            }
        }
        {
        s32 n;

        q = a[0x5F] & 3;
        n = q;
        if (q != 0) {
            q = H(a, 0x44);
            if (q > 0) {
                q = 3;
            } else {
                q = 2;
            }
            if (n != q) {
                n = 0;
            }
        }
        q = n;
        }
        if (q == 0) {
            if (func_80113468(a, H(a, 0x40)) != 0) {
                a[5] = 0;
            } else {
                {
                    s32 be = a[0xBE];
                    s32 v = UH(a, 0x52);

                    if (be == 0) {
                        H(a, 0x44) = v;
                    } else {
                        H(a, 0x44) = -v;
                    }
                }
                func_8004130C(a, 0);
            }
        } else {
            H(a, 0x44) = 0;
            H(a, 0x52) = 0;
            H(a, 0x40) = 0;
            if (H(a, 0x4A) == 0) {
                if (a[0x46] != 0x24) {
                    func_800416A8(a, 0xE, D_80140F7C_8010);
                    func_80041718(a, 0x24, 4);
                }
                a[5] = 1;
                a[6] = 1;
                H(a, 0x40) = 0x10;
            }
        }
        break;
    }
}

extern s32 D_800BF808_387f;
extern u8 D_800BF91D;
extern u8 D_800E7EA9;
extern u8 D_8013C548[];
extern u8 D_8013C570[];
extern u8 D_8013C5C8[];
extern u16 D_1F800164_7d8c;
extern u16 D_1F800162_b816;
void func_80113A6C(u8 *a)
{
    switch (a[6]) {
    case 0:
        func_8004766C(a);
        *(s16 *)(a + 0x4A) += *(s16 *)(a + 0x50);
        *(s32 *)(a + 0x30) += *(s16 *)(a + 0x4A) << 8;
        func_80041938(a, 0, (s16)(*(s16 *)(a + 0x86) - *(s16 *)(a + 0x84)));
        if (a[0x29] != 0) {
            *(s16 *)(a + 0x4A) = 0;
            a[0xB] = (a[0xB] & 0xC0) | 0x80;
            if (a[0x46] != 0x24) {
                func_800416A8(a, 0xE, D_80140F7C_8010);
                func_80041718(a, 0x24, 0);
            }
            a[6]++;
        }
        break;
    case 1:
        if (D_800E7EA9 != 0) {
            func_80040D68(a, D_8013C548);
            a[0x70] = 2;
            a[6]++;
        }
        break;
    case 2:
        if (a[0x70] == 0xFF) {
            if (D_800BF91D == 0) {
                func_80040D68(a, D_8013C570);
            } else {
                func_80040D68(a, D_8013C5C8);
            }
            a[0x70] = 2;
            a[6]++;
        }
        break;
    case 3:
        if (a[0x70] == 0xFF) {
            a[0xC] = 9;
            *(s16 *)(a + 0x4E) = D_1F800164_7d8c + D_1F800162_b816;
            if (a[0x46] != 0x24) {
                func_800416A8(a, 0xE, D_80140F7C_8010);
                func_80041718(a, 0x24, 4);
            }
            *(s16 *)(a + 0x40) = 0x5A;
            D_800BF870.pad1[0x196] |= 0x20;
            a[6]++;
        }
        break;
    case 4:
        if ((D_800BF808_387f & 0xFFFF0000) == 0x86010000) {
            func_80042354(1, 3);
            a[0xC] = 9;
            *(s16 *)(a + 0x4E) = 0;
            a[6] = 0;
            a[5] = 4;
            D_800BF870.pad1[0x196] &= 0xDF;
        } else if (--*(s16 *)(a + 0x40) <= 0 || *(s16 *)(a + 0x4E) != (s16)(D_1F800164_7d8c + D_1F800162_b816)) {
            *(s16 *)(a + 0x4E) = 0;
            a[0xC] = 2;
            a[6] = 0;
            a[5] = 2;
            D_800BF870.pad1[0x196] &= 0xDF;
        }
        break;
    }
}

extern u8 D_800BF80A;
extern s16 D_1F800164_d75f;
extern u8 D_8013C5E0[];
void func_80114178(u8 *a, s32 k, s32 m, s32 flag);
void func_80113D24(u8 *a)
{
    u8 *g;
    u8 *e;
    s32 k;

    switch (a[4]) {
    case 0:
        if (func_80113348(a) != 0) {
            H(a, 0x4E) = 0;
            a[5] = 1;
            a[6] = 0;
            a[4]++;
        }
        break;
    case 1:
        func_8007778C(a);
        switch (a[5]) {
        case 0:
            if (D_1F800137 != 0) {
                break;
            }
            if (D_800BF809 != 0) {
                break;
            }
            if ((u32)(func_8009A450() & 0xF) < 3) {
                a[5] = 1;
            } else {
                a[5] = 2;
            }
            a[6] = 0;
            break;
        case 1:
            if (D_1F800137 != 0) {
                break;
            }
            if (D_800BF809 != 0) {
                break;
            }
            switch (a[6]) {
            case 0:
                func_80114178(a, 0x24, 4, 0);
                H(a, 0x40) = 0x14;
                a[6]++;
                break;
            case 1:
                if (H(a, 0x40) != 0) {
                    H(a, 0x40)--;
                } else {
                    a[5] = 0;
                }
                break;
            }
            break;
        case 2:
            func_801136A8(a);
            break;
        case 3:
            func_80113A6C(a);
            break;
        case 4:
            switch (a[6]) {
            case 0:
                g = D_800BF808;
                e = func_8006FB0C(a, g[3]);
                if (e != 0) {
                    *(u8 **)(g + 0x3C) = e;
                    e[0x5E] = 0;
                    H(e, 0x56) = 0x400;
                    a[6]++;
                }
                break;
            case 1:
                if (D_800BF80A == 0) {
                    func_80040D68(a, D_8013C5E0);
                    a[0x70] = 2;
                    a[6]++;
                }
                break;
            case 2:
                if (a[0x70] == 0xFF) {
                    a[4] = 3;
                }
                break;
            }
            break;
        }
        func_80041098(a);
        func_8004190C(a);
        if (a[1] != 0) {
            func_800518FC(a);
        }
        a[0x2B] = 0;
        a[0x5F] = 0;
        a[0x29] = 0;
        break;
    case 2:
        g = D_800E7E80;
        a[1] = g[1];
        if (a[1] != 0) {
            func_80077E7C(a);
        }
        switch (a[5]) {
        case 2:
        case 3:
            a[0] = 1;
            a[0xB] &= 0x3F;
            func_80042354(1, 3);
            {
                s32 u = *(u16 *)&D_1F800164_d75f;
                if (D_1F800164_d75f >= 0x251C) {
                    H(a, 0x36) = u - 0x64;
                    a[0xBE] = 0;
                    H(g, 0x36) = U(g, 0x36) + 0x64;
                } else {
                    H(a, 0x36) = u + 0x64;
                    a[0xBE] = 1;
                    H(g, 0x36) = U(g, 0x36) - 0x64;
                }
            }
            H(a, 0x84) = 0x80;
            H(a, 0x86) = 0xE0;
            H(a, 0x4A) = 0;
            H(a, 0x50) = 0x380;
            func_8004130C(a, 0);
            if (a[0x46] != 0x19) {
                func_800416A8(a, -1, 0);
                func_80041718(a, 0x19, 0);
            }
            a[4] = 1;
            a[5] = 3;
            a[6] = 0;
            break;
        default:
            if (a[6] == 0) {
                H(a, 0x86) = 0x60;
                a[0xB] &= 0x3F;
                H(a, 0x84) = 0;
                H(a, 0x44) = 0;
                H(a, 0x4A) = 0;
                if (a[0x46] != 0x23) {
                    func_800416A8(a, 0xE, D_80140F7C_8010);
                    func_80041718(a, 0x23, 0);
                }
                a[6]++;
            }
            break;
        }
        func_8004190C(a);
        func_800518FC(a);
        a[0x5F] = 0;
        a[0x29] = 0;
        break;
    case 3:
        func_8007A624(a);
        break;
    }
}

void func_80114178(u8 *a, s32 k, s32 m, s32 flag)
{
    s16 mm = m;
    if (a[0x46] != (u8)k) {
        if (flag) {
            func_800416A8(a, -1, 0);
        } else {
            func_800416A8(a, 0xE, D_80140F7C_8010);
        }
        func_80041718(a, k, mm);
    }
}

extern u8 D_80141AF8[];
extern u8 D_8013C748[];
extern u8 D_8013C768[];
extern u8 D_8013C7C0[];
extern u8 D_8013C810[];
s32 f_RunKujaraHotSpringInteraction(u8 *p) {
    u8 *g;

    switch (p[6]) {
    case 0:
        if (p[0x2B] == 3) {
            p[6] = 1;
            func_80042354(1, 1);
            func_80040CDC(p, D_80141AF8, D_8013C748);
            p[0x70] = 1;
        }
        break;
    case 1:
        func_80041098(p);
        if (p[0x70] == 0xFF) {
            g = (u8 *)&D_800BF870;
            if (g[0xB4] == 0) {
                func_80040CDC(p, D_80141AF8, D_8013C768);
            } else if (g[0x2A8] == 0) {
                func_80040CDC(p, D_80141AF8, D_8013C7C0);
            } else {
                func_80040CDC(p, D_80141AF8, D_8013C810);
            }
            p[0x70] = 1;
            p[6]++;
        }
        break;
    case 2:
        func_80041098(p);
        if (p[0x70] == 0xFF) {
            p[6] = 0;
            return 1;
        }
        break;
    }
    return 0;
}

extern u8 D_8014005C[];
extern u8 D_8013BA8C[];
extern u8 D_8013C83C[];
static inline s32 hot_step(u8 *a)
{
    switch (a[6]) {
    case 0:
        a[6] = 1;
        func_80040CDC(a, D_80141AF8, D_8013C748);
        a[0x70] = 1;
        break;
    case 1:
        func_80041098(a);
        if (a[0x70] == 0xFF) {
            func_80040CDC(a, D_80141AF8, D_8013C83C);
            a[0x70] = 1;
            a[6]++;
        }
        break;
    case 2:
        func_80041098(a);
        if (a[0x70] == 0xFF) {
            a[6] = 0;
            return 1;
        }
        break;
    }
    return 0;
}
void f_UpdateKujaraHotSpringActor(u8 *a)
{
    u8 *g;

    switch (a[4]) {
    case 0:
        g = D_800ECF58;
        if (func_800519E0(a, 0xD, *(s32 *)(g + 0x88), D_8013BA8C) != 0) {
            break;
        }
        *(s32 *)(a + 0x3C) = *(s32 *)(g + 0x8C);
        func_80077C40(a, D_80141AF8, 0);
        a[0] = 9;
        *(s16 *)(a + 0x80) = 0x96;
        *(s16 *)(a + 0x82) = 0x12C;
        *(s16 *)(a + 0x84) = 0x80;
        *(s16 *)(a + 0x86) = 0x100;
        a[0x2B] = 0;
        a[0x29] = 0;
        a[0x5E] = 0;
        a[0xB] = 0xF;
        a[4]++;
        break;
    case 1:
        switch (a[5]) {
        case 0:
            if (D_800BF9BF & 0x80) {
                a[5] = 1;
            } else {
                f_RunKujaraHotSpringInteraction(a);
            }
            break;
        case 1:
            if (hot_step(a)) {
                a[4] = 3;
            }
            break;
        }
        if (func_8007778C(a) != 0) {
            func_8004190C(a);
            func_800518FC(a);
        }
        break;
    case 2:
        break;
    case 3:
        func_8007A624(a);
        break;
    }
}

s32 func_801145A0(void *arg0) {
    s32 temp_a0;
    s32 temp_a2;
    s32 var_s0;
    void *var_s1;

    var_s0 = 0;
    var_s1 = arg0;
    do {
        temp_a0 = M2C_FIELD(var_s1, s32 *, 0xC0);
        var_s1 += 4;
        temp_a2 = var_s0;
        var_s0 += 1;
        func_80051B04(temp_a0, 0x21, temp_a2);
    } while (var_s0 < 0xD);
    return 1;
}

s32 func_801145F0(u8 *p)
{
    s32 s = p[6];

    switch (s) {
    case 0:
        p[6] = 1;
        func_80040CDC(p, D_80141AF8, D_8013C748);
        p[0x70] = 1;
        break;
    case 1:
        func_80041098(p);
        if (p[0x70] != 0xFF) {
            return 0;
        }
        func_80040CDC(p, D_80141AF8, D_8013C83C);
        p[0x70] = s;
        p[6]++;
        break;
    case 2:
        func_80041098(p);
        if (p[0x70] != 0xFF) {
            return 0;
        }
        p[6] = 0;
        return 1;
    }
    return 0;
}

s32 func_8012B118();
s32 func_801146E8(u8 *a)
{
    u8 *g;

    func_8007778C(a);
    g = D_800BF870_5a20;
    if ((*(u16 *)(g + 0x5E6) >> D_800BF870_5a20[0]) & 1) {
        func_8010E5C4(a);
    } else if (!func_8012B118(a)) {
        return 0;
    }
    switch (a[6]) {
    case 0:
        a[6]++;
        func_8004766C(a);
        func_80048750(a);
        {
            u16 x = D_1F8001A0;
            *(s16 *)(a + 0x4A) = 0;
            *(s16 *)(a + 0x50) = 0x800;
            *(s16 *)(a + 0x56) = x;
        }
    case 1:
        *(s32 *)(a + 0x30) += *(s16 *)(a + 0x4A) << 8;
        *(s16 *)(a + 0x4A) += *(u16 *)(a + 0x50);
        if (*(s16 *)(a + 0x4A) > 0x3000) {
            *(s16 *)(a + 0x4A) = 0x3000;
        }
        break;
    }
    func_800517F8(a);
    func_8004766C(a);
    if (!func_80049250(a, 0, (s16)(*(u16 *)(a + 0x86) - *(u16 *)(a + 0x84)))) {
        return 0;
    }
    func_80048750(a);
    {
        u16 x = D_1F8001A0;
        u16 y = D_1F8001A2;
        a[6] = 0;
        *(s16 *)(a + 0x56) = x;
        *(s16 *)(a + 0x58) = y;
    }
    return 1;
}

typedef struct {
    s16 x0;
    s16 x2;
    u8 pad4[6];
} S10;
extern S10 D_8013C9D4[];
void func_80114838(s32 i)
{
    func_8004D7EC(D_8013C9D4[i].x2, 1);
}

typedef struct {
    s16 x0;
    s16 x2;
    s16 x4;
    s16 x6;
    s16 x8;
} S10b;
extern S10b D_8013C9D4_8ac7[];
extern u8 D_80040558[];
void func_80114874(u8 *a, s32 i)
{
    S10b *e;
    S10b *t = D_8013C9D4_8ac7;
    e = &t[i];

    *(s16 *)(a + 0xE) = e->x2;
    *(s16 *)(a + 0x68) = e->x6;
    *(s16 *)(a + 0x60) = e->x8;
    if (*(s16 *)(a + 0x68) == 0) {
        *(s16 *)(a + 0x62) = 1;
    } else {
        __asm__ volatile("");
        *(s16 *)(a + 0x62) = 4;
    }
    *(s16 *)(a + 0x64) = 2;
    a[0xC] = 2;
    a[2] = 8;
    a[0x5E] = 7;
    *(u8 **)(a + 0x1C) = D_80040558;
    a[5] = 1;
    a[0] = 1;
    *(s16 *)(a + 0x80) = 0x40;
    *(s16 *)(a + 0x82) = 0x80;
    a[4] = 0;
    a[6] = 0;
    a[7] = 0;
    a[0x29] = 0;
    a[0x2B] = 0;
    *(s16 *)(a + 0x84) = 0x96;
    *(s16 *)(a + 0x86) = 0x96;
    a[0x46] = 0;
}

void func_80114934(void *arg0) {
    u8 temp_v1;

    if ((M2C_FIELD(arg0, u8 *, 0x5F) != 0) || ((temp_v1 = M2C_FIELD(arg0, u8 *, 0x29), (temp_v1 != 0)) && (temp_v1 != 0x80))) {
        func_80027144(M2C_FIELD(M2C_FIELD(arg0, void **, 0xC0), s32 *, 0x40), arg0 + 0x2C, 0x700, 8);
        func_80074590(0xC, 0, 0);
        M2C_FIELD(arg0, s8 *, 4) = 3;
    }
}

extern u8 D_800BF9C0;
extern u8 D_800E806C;
extern u8 D_8013CB18[];
extern u8 D_8013CB50[];
extern u8 D_8013CB70[];
extern u8 D_8013CBA8[];
extern u8 D_8013CBC8[];
extern u8 D_8013CC00[];
extern u8 D_8013CC20[];
extern u8 D_8013CC58[];
extern u8 D_8013CC78[];
extern u8 D_8013CCA4[];
static inline s32 func_801149A8_flag(void)
{
    if (D_800BF870.pad1[0x27D]) {
        return 1;
    }
    if (D_800BF870.pad1[0x280]) {
        return 2;
    }
    if (D_800BF870.pad1[0x27E]) {
        return 3;
    }
    if (D_800BF870.pad1[0x27F]) {
        return 4;
    }
    return 0;
}
s32 f_RunRareCollectionItemTurnInSequence(u8 *a)
{
    u8 k;

    switch (a[6]) {
    case 0:
        if (a[0x2B] == 3) {
            s32 one = 1;
            a[6] += one;
            func_80042354(one, one);
        }
        break;
    case 1:
        a[6]++;
        if (D_800BF870.pad1[0x27D]) {
            func_80040CDC(a, D_80140F7C_8010, D_8013CB18);
            a[0xBF] = 0;
        } else if (D_800BF870.pad1[0x280]) {
            func_80040CDC(a, D_80140F7C_8010, D_8013CB70);
            a[0xBF] = 1;
        } else if (D_800BF870.pad1[0x27E]) {
            func_80040CDC(a, D_80140F7C_8010, D_8013CBC8);
            a[0xBF] = 2;
        } else if (D_800BF870.pad1[0x27F]) {
            func_80040CDC(a, D_80140F7C_8010, D_8013CC20);
            a[0xBF] = 3;
        }
        a[0x70] = 1;
        break;
    case 2:
        func_80041098(a);
        if (a[0x70] == 0xFF) {
            k = a[0xBF];
            if (k == 0) {
                func_80040CDC(a, D_80140F7C_8010, D_8013CB50);
            } else if (k == 1) {
                func_80040CDC(a, D_80140F7C_8010, D_8013CBA8);
            } else if (k == 2) {
                func_80040CDC(a, D_80140F7C_8010, D_8013CC00);
            } else if (k == 3) {
                func_80040CDC(a, D_80140F7C_8010, D_8013CC58);
            }
            a[0x70] = 1;
            a[6]++;
            D_800E806C = 8;
            func_8006CBA8(a + 0x2C);
        }
        break;
    case 3:
        func_80041098(a);
        if (a[0x70] == 0xFF) {
            if ((D_800BF9C0 & 0xF) == 0xF) {
                func_80040CDC(a, D_80140F7C_8010, D_8013CCA4);
            } else {
                func_80040CDC(a, D_80140F7C_8010, D_8013CC78);
            }
            a[0x70] = 1;
            a[6]++;
        } else {
            func_8006CBA8(a + 0x2C);
        }
        break;
    case 4:
        func_80041098(a);
        if (a[0x70] == 0xFF) {
            if (func_801149A8_flag() != 0) {
                a[6] = 1;
            } else {
                func_80042310();
                a[6] = 0;
                return 1;
            }
        }
        break;
    }
    return 0;
}

extern u8 D_8013CA08[];
extern u8 D_8013CA80[];
extern u8 D_8013CAB0[];
extern u8 D_800BF925;
/* func_80115668, inlined */
static inline s32 func_80115668_inl(u8 *p) {
    switch (p[6]) {
    case 0:
        if (p[0x2B] == 3) {
            p[6] = 1;
            func_80042354(1, 1);
        }
        break;
    case 1:
        p[6] = 2;
        func_80040CDC(p, D_80140F7C_8010, D_8013CA08);
        p[0x70] = 1;
        break;
    case 2:
        func_80041098(p);
        if (p[0x70] == 0xFF) {
            p[6] = 0;
            return 1;
        }
        break;
    }
    return 0;
}
/* func_8011541C, inlined */
static inline s32 func_8011541C_inl(void)
{
    u8 *g = (u8 *)&D_800BF870;

    if (g[0x27E]) {
        return 1;
    }
    if (g[0x281]) {
        return 2;
    }
    if (g[0x27F]) {
        return 3;
    }
    return g[0x280] ? 4 : 0;
}
/* func_80115740, inlined */
static inline void func_80115740_inl(u8 *p)
{
    switch (p[6]) {
    case 0:
        if (p[0x2B] == 3) {
            p[6]++;
            func_80042354(1, 1);
        }
        break;
    case 1:
        p[6] = 2;
        func_80040CDC(p, D_80140F7C_8010, D_8013CA80);
        p[0x70] = 1;
        break;
    case 2:
        func_80041098(p);
        if (p[0x70] == 0xFF) {
            p[6] = 0;
            func_80042310();
        }
        break;
    }
}
/* func_80115810, inlined */
static inline void func_80115810_inl(u8 *p)
{
    switch (p[6]) {
    case 0:
        if (p[0x2B] == 3) {
            p[6]++;
            func_80042354(1, 1);
        }
        break;
    case 1:
        p[6] = 2;
        func_80040CDC(p, D_80140F7C_8010, D_8013CAB0);
        p[0x70] = 1;
        break;
    case 2:
        func_80041098(p);
        if (p[0x70] == 0xFF) {
            p[6] = 0;
            func_80042310();
        }
        break;
    }
}
void f_RunRareCollectionUnstartedInteraction(u8 *a)
{
    switch (a[5]) {
    case 0:
        if (func_80115668_inl(a) != 0) {
            if (func_8011541C_inl() != 0) {
                a[5] = 2;
                *(u16 *)(a + 0x40) = 0x1E;
            } else {
                func_80042310();
                a[5] = 1;
            }
        }
        break;
    case 1:
        func_80115740_inl(a);
        break;
    case 2:
        if (--*(s16 *)(a + 0x40) == 0) {
            a[6] = 1;
            a[5]++;
        }
        break;
    case 3:
        if (f_RunRareCollectionItemTurnInSequence(a) != 0) {
            if (D_800BF925 == 0xFF) {
                a[5] = 4;
            } else {
                a[5] = 1;
            }
        }
        break;
    case 4:
        func_80115810_inl(a);
        break;
    }
}

/* func_80115740 inlined, its table as a macro argument (a parameter gets the address loaded early) */
#define SUB_TALK(p, T) switch ((p)[6]) { \
    case 0:                                                                                                            \
        if ((p)[0x2B] == 3) {                                                                                          \
            (p)[6]++;                                                                                                  \
            func_80042354(1, 1);                                                                                       \
        }                                                                                                              \
        break;                                                                                                         \
    case 1:                                                                                                            \
        (p)[6] = 2;                                                                                                    \
        func_80040CDC(p, D_80140F7C_8010, T);                                                                               \
        (p)[0x70] = 1;                                                                                                 \
        break;                                                                                                         \
    case 2:                                                                                                            \
        func_80041098(p);                                                                                              \
        if ((p)[0x70] == 0xFF) {                                                                                       \
            (p)[6] = 0;                                                                                                \
            func_80042310();                                                                                           \
        }                                                                                                              \
        break;                                                                                                         \
    } /* end of SUB_TALK */
void f_RunRareCollectionActiveInteraction(u8 *a)
{
    switch (a[5]) {
    case 0:
        if (func_8011541C_inl() != 0) {
            a[5] = 2;
        } else {
            a[5] = 1;
        }
        break;
    case 1:
        SUB_TALK(a, D_8013CA80);
        break;
    case 2:
        if (f_RunRareCollectionItemTurnInSequence(a) != 0) {
            if (D_800BF925 == 0xFF) {
                a[5] = 3;
            } else {
                a[5] = 1;
            }
        }
        break;
    case 3:
        SUB_TALK(a, D_8013CAB0);
        break;
    }
}

extern s32 D_800ECF94;
extern s32 D_800ECF90;
extern u8 D_8013B42C[];
extern u8 D_8013B81C[];
void f_UpdateRareCollectionQuestActor(u8 *a)
{
    s32 r;

    switch (a[4]) {
    case 0:
        if (!(D_800BFE56 & 0x20)) {
            r = func_800519E0(a, 0xF, D_800ECF94, D_8013B42C);
        } else {
            r = func_800519E0(a, 0xF, D_800ECF94, D_8013B81C);
        }
        if (r != 0) {
            break;
        }
        *(s32 *)(a + 0x3C) = D_800ECF90;
        a[0xB] = 0;
        a[0] = 9;
        *(s16 *)(a + 0x80) = 0x8C;
        *(s16 *)(a + 0x82) = 0x118;
        *(s16 *)(a + 0x84) = 0x80;
        *(s16 *)(a + 0x86) = 0x100;
        a[0x2B] = 0;
        a[0x29] = 0;
        *(s16 *)(a + 0x54) = 0;
        *(s16 *)(a + 0x58) = 0;
        *(s16 *)(a + 0x56) = -0x500;
        a[4]++;
        func_80077C40(a, D_80140F7C_8010, 0x10);
        if (D_800BF925 == 0) {
            a[3] = 0;
        } else if (D_800BF925 != 0xFF) {
            a[3] = 1;
        } else {
            a[3] = 2;
        }
        break;
    case 1:
        switch (a[3]) {
        case 0:
            f_RunRareCollectionUnstartedInteraction(a);
            break;
        case 1:
            f_RunRareCollectionActiveInteraction(a);
            break;
        case 2:
            switch (a[6]) {
            case 0:
                if (a[0x2B] == 3) {
                    a[6] = 1;
                    func_80042354(1, 1);
                }
                break;
            case 1:
                a[6] = 2;
                func_80040CDC(a, D_80140F7C_8010, D_8013CAB0);
                a[0x70] = 1;
                break;
            case 2:
                func_80041098(a);
                if (a[0x70] == 0xFF) {
                    a[6] = 0;
                    func_80042310();
                }
                break;
            }
            break;
        }
        func_8007778C(a);
        func_8004190C(a);
        func_800518FC(a);
        a[0x2B] = 0;
        break;
    case 2:
        break;
    case 3:
        func_8007A624(a);
        break;
    }
}

s32 func_8011541C(void)
{
    u8 *g = (u8 *)&D_800BF870;

    if (g[0x27E]) {
        return 1;
    }
    if (g[0x281]) {
        return 2;
    }
    if (g[0x27F]) {
        return 3;
    }
    return g[0x280] ? 4 : 0;
}

s32 func_80115478(void *a0)
{
    func_80130D44(a0, 0);
    return 1;
}

s32 func_80115498(void *a0)
{
    func_80130D44(a0, 1);
    return 1;
}

s32 func_801154B8(void *a0)
{
    func_80130D44(a0, 0x2);
    return 1;
}

s32 func_801154D8(void *a0)
{
    func_80130D44(a0, 0x3);
    return 1;
}

extern u8 D_800E8008[];
extern s16 D_801003F8;
s32 func_801154F8(u8 *a)
{
    u8 *e = D_800E8008;

    switch (a[0x78]) {
    case 0:
        a[0x78] = 1;
        e[0x64] = 1;
        *(s16 *)(e + 0x3A) = 0x3AEA;
        *(s16 *)(e + 0x3E) = -0x1F4C;
        *(s16 *)(e + 0x42) = 0x2866;
        *(s16 *)(e + 0x6E) = 0x100;
        *(s16 *)(e + 0x70) = 0x240;
        *(s16 *)(e + 0x6C) = D_801003F8 * 5;
        *(s16 *)(a + 0x40) = 0x3C;
        break;
    case 1:
        if (--*(s16 *)(a + 0x40) == -1) {
            return 1;
        }
        break;
    }
    return 0;
}

typedef struct { u8 *p; } G868;
#define S_c10a(p, o) (*(s16 *)((u8 *)(p) + (o)))
extern G868 D_800BF868_d2b1;
s32 func_801155A4(u8 *a) {
    u8 *n;
    s16 *p;
    n = func_800310F4(0x615, 0);
    if (n != 0) {
        n[3] = 1;
        n[0x28] |= 0x80;
        S_c10a(n, 0x50) = U(*(u8 **)(a + 0xDC), 0x2C);
        p = (s16 *)(n + 0x50);
        p[1] = U(*(u8 **)(a + 0xDC), 0x30);
        p[2] = U(*(u8 **)(a + 0xDC), 0x34);
        p[4] = 0x3D80;
        p[5] = -0x1EE8;
        p[6] = 0x2882;
        D_800BF868_d2b1.p = n;
        func_80074590(0x38, 0xD, 0);
    }
    return 1;
}

extern void *D_800BF868;
s32 func_80115650(void) {
    M2C_FIELD(D_800BF868, s8 *, 4) = 3;
    return 1;
}

s32 func_80115668(u8 *p) {
    switch (p[6]) {
    case 0:
        if (p[0x2B] == 3) {
            p[6] = 1;
            func_80042354(1, 1);
        }
        break;
    case 1:
        p[6] = 2;
        func_80040CDC(p, D_80140F7C_8010, D_8013CA08);
        p[0x70] = 1;
        break;
    case 2:
        func_80041098(p);
        if (p[0x70] == 0xFF) {
            p[6] = 0;
            return 1;
        }
        break;
    }
    return 0;
}

void func_80115740(u8 *p)
{
    switch (p[6]) {
    case 0:
        if (p[0x2B] == 3) {
            p[6]++;
            func_80042354(1, 1);
        }
        break;
    case 1:
        p[6] = 2;
        func_80040CDC(p, D_80140F7C_8010, D_8013CA80);
        p[0x70] = 1;
        break;
    case 2:
        func_80041098(p);
        if (p[0x70] == 0xFF) {
            p[6] = 0;
            func_80042310();
        }
        break;
    }
}

typedef struct {
    s16 v[3];
} S16x3;
typedef struct {
    u8 x[8];
} S8;
void func_80115810(u8 *p)
{
    switch (p[6]) {
    case 0:
        if (p[0x2B] == 3) {
            p[6]++;
            func_80042354(1, 1);
        }
        break;
    case 1:
        p[6] = 2;
        func_80040CDC(p, D_80140F7C_8010, D_8013CAB0);
        p[0x70] = 1;
        break;
    case 2:
        func_80041098(p);
        if (p[0x70] == 0xFF) {
            p[6] = 0;
            func_80042310();
        }
        break;
    }
}

void func_801158E0(u8 *p)
{
    switch (p[6]) {
    case 0:
        if (p[0x2B] == 3) {
            p[6]++;
            func_80042354(1, 1);
        }
        break;
    case 1:
        p[6] = 2;
        func_80040CDC(p, D_80140F7C_8010, D_8013CAB0);
        p[0x70] = 1;
        break;
    case 2:
        func_80041098(p);
        if (p[0x70] == 0xFF) {
            p[6] = 0;
            func_80042310();
        }
        break;
    }
}

extern u8 *D_800BF844_3cf3;
s32 func_801159B0(u8 *a) {
    u8 *c;

    switch (a[0x78]) {
    case 0:
        func_800416A8(a, 0xE, D_80140F7C_8010);
        func_80041718(a, 0x11, 0);
        a[0x78]++;
    case 1:
        if ((u16)(D_1F80017C_0fe7 % 6U) == 0) {
            func_80074590(8, 6, -0x1E);
        }
        a[0x18] = a[0x19] = a[0x1A] = a[0x18] + 1;
        if (a[0x18] >= 0x7F) {
            c = D_800BF844_3cf3;
            if (c != 0) {
                c[4] = 2;
                c[5] = 0;
                *(s16 *)(c + 0x60) = 0;
            }
            a[0xD] &= 0xFD;
            func_800416A8(a, -1, 0);
            func_80041718(a, 0xAC, 0);
            a[0x78]++;
        }
        break;
    case 2:
        if (a[0x79] == 1) {
            func_800416A8(a, 0xE, D_80140F7C_8010);
            func_80041718(a, 4, 0);
            return 1;
        }
        break;
    }
    return 0;
}

extern u8 D_800A3D70[];
extern u8 D_8013CE04[];
extern u8 D_8013CDD4[];
extern u8 D_8013CE1C[];
extern u8 D_8013CEA4[];
extern u16 D_800E7EB6;
u8 *func_8006FB0C();
void f_RunOilSmearedTravelerItemExchange(u8 *a)
{
    s32 r;
    u8 *e;
    u8 *q;

    switch (a[5]) {
    case 0:
        if (func_8007778C(a) == 0) {
            break;
        }
        r = a[0x2B];
        if (r == 3) {
            func_80042354(1, 1);
            func_80040D68(a, D_800A3D70);
            a[0x70] = 2;
            a[6] = 0;
            a[5]++;
        } else {
            e = D_800BF808;
            if (e[2] == 1 && r == 2) {
                switch (a[0x5F] = e[3]) {
                case 0x59:
                case 0x5A:
                case 0x5B:
                case 0x5C:
                case 0x66:
                case 0x67:
                case 0x68:
                    func_80042354(1, 1);
                    q = func_8006FB0C(a, e[3]);
                    *(u8 **)(e + 0x3C) = q;
                    if (q != 0) {
                        q[0x5E] = 0;
                    }
                    func_80040D68(a, D_8013CE04);
                    D_800E7EB6 = *(u16 *)(a + 0x36);
                    a[6] = 0;
                    a[5] = r;
                    break;
                }
            }
        }
        break;
    case 1:
        a[1] = 1;
        func_80077E7C(a);
        if (a[0x70] == 0xFF) {
            switch (a[6]) {
            case 0:
                func_80040D68(a, D_8013CDD4);
                a[0x70] = 2;
                a[6]++;
                break;
            case 1:
                a[5] = 0;
                break;
            }
        }
        func_80041098(a);
        break;
    case 2:
        a[1] = 1;
        func_80077E7C(a);
        switch (a[6]) {
        case 0:
            if (D_800BF80A == 0) {
                a[0x70] = 2;
                a[7] = 0;
                a[6]++;
            }
            break;
        case 1:
            if (a[0x70] == 0xFF) {
                switch (a[7]) {
                case 0:
                    if (a[0x5F] == 0x66) {
                        func_80040D68(a, D_8013CE1C);
                        a[7] = 1;
                    } else {
                        func_80040D68(a, D_8013CEA4);
                        a[7] = 2;
                    }
                    a[0x70] = 2;
                    break;
                case 1:
                    a[0x5E] = 1;
                    a[5] = 0;
                    break;
                case 2:
                    func_8004D4F4(a[0x5F], 1);
                    a[5] = 0;
                    break;
                }
            }
            break;
        }
        func_80041098(a);
        break;
    }
    func_8004190C(a);
}

extern u8 D_8013B6AC[];
extern u8 D_800BF911;
extern u8 D_8013CEDC[];
void f_UpdateOilSmearedTravelerActor(u8 *a)
{
    u8 *g;

    switch (a[4]) {
    case 0:
        g = D_800ECF58;
        if (func_800519E0(a, 0xF, *(s32 *)(g + 0x3C), D_8013B6AC) != 0) {
            break;
        }
        *(s32 *)(a + 0x3C) = *(s32 *)(g + 0x38);
        func_80040CDC(a, D_80140F7C_8010, D_800A3D18);
        a[0xB] = 0x80;
        a[0] = 9;
        *(s16 *)(a + 0x80) = 0x60;
        *(s16 *)(a + 0x82) = 0xC0;
        *(s16 *)(a + 0x84) = 0xC0;
        *(s16 *)(a + 0x86) = 0x158;
        a[0x7B] = 4;
        a[0x2B] = 0;
        a[0x29] = 0;
        *(s16 *)(a + 0x58) = 0;
        *(s16 *)(a + 0x56) = 0;
        *(s16 *)(a + 0x54) = 0;
        if (D_800BF911 != 0xFF) {
            func_800416A8(a, -1, 0);
            func_80041718(a, 0xDF, 0);
            a[0x1A] = 0x30;
            a[0x19] = 0x30;
            a[0x18] = 0x30;
            a[0x5E] = 0;
            a[0xD] |= 2;
        } else {
            func_80041718(a, 4, 0);
            a[0x5E] = 1;
        }
        a[4]++;
        break;
    case 1:
        switch (a[0x5E]) {
        case 0:
            f_RunOilSmearedTravelerItemExchange(a);
            break;
        case 1:
            switch (a[5]) {
            case 0:
                if (func_8007778C(a) != 0 && a[0x2B] == 3) {
                    func_80041768(a, a[0x7B], 4);
                    func_80042354(1, 1);
                    func_80040D68(a, D_800A3D70);
                    a[0x70] = 2;
                    a[6] = 0;
                    a[5]++;
                }
                break;
            case 1:
                a[1] = 1;
                func_80077E7C(a);
                if (a[0x70] == 0xFF) {
                    switch (a[6]) {
                    case 0:
                        a[0x7A] = 4;
                        func_80040D68(a, D_8013CEDC);
                        a[0x70] = 2;
                        a[6]++;
                        break;
                    case 1:
                        a[5] = 0;
                        break;
                    }
                }
                func_80041098(a);
                break;
            }
            func_8004190C(a);
            break;
        }
        if (a[1] != 0) {
            func_800518FC(a);
        }
        a[0x2B] = 0;
        break;
    case 2:
        break;
    case 3:
        func_8007A624(a);
        break;
    }
}

extern s32 D_8013F60C[];
void func_8013788C();
void func_801164D0(s32 arg0);
void func_80116518(u8 *a);
void func_801165BC(void *arg0);
#define W(p,o) (*(s32 *)((u8 *)(p) + (o)))
void func_801160CC(u8 *a) {
    s32 s = a[4];
    u8 *p = a + 0x60;
    u8 *b;
    s32 n;
    u8 c;
    switch (s) {
    case 0:
        a[0xB] = 0x20;
        *(void (**)())(a + 0x18) = func_8013788C;
        a[0] = 1;
        n = D_8013F60C[-1];
        W(p,4) = (s32)D_8013F60C;
        W(p,8) = n;
        H(a,0x80) = 0x28;
        H(a,0x82) = 0x50;
        H(a,0x86) = 0x50;
        H(a,0x84) = 0x28;
        a[4] = 1;
        a[5] = 0;
        a[6] = 0x3C;
        a[0x5F] = 0;
        break;
    case 1:
        if (D_1F800137 != 0) {
            if (func_8007778C(a) != 0) {
                func_800518FC(a);
            }
            break;
        }
        if ((W(a,0x60) = W(p,4)) == 0) {
            W(a,0x60) = (s32)D_8013F60C;
        }
        if (a[0x5F] != 0) {
            b = a;
            b[4] = 2;
            b[5] = s;
            func_80077E7C(b);
            break;
        }
        c = a[6];
        a[6] = c + 0xFF;
        if (c == 0) {
            goto three;
        }
        func_80077A4C(a, 0, 0, 0);
        if (a[1] == 0) {
        three:
            a[4] = 3;
            break;
        }
        W(a,0x2C) += H(a,0x4E) << 8;
        W(a,0x30) += H(a,0x50) << 8;
        W(a,0x34) += H(a,0x52) << 8;
        func_8004766C(a);
        if (func_800495DC(a, H(a,0x80), 0) != 0) {
            a[4] = 2;
            a[5] = s;
        }
        func_80077E7C(a);
        break;
    case 2:
        switch (a[5]) {
        case 0:
            func_801164D0(a);
            break;
        case 1:
            func_80116518(a);
            break;
        case 2:
            func_801165BC(a);
            break;
        }
    case 3:
        func_8007A624(a);
        break;
    }
}

#define PH_94d5(o) (*(s16 *)(p + (o)))
#define UPH(o) (*(u16 *)(p + (o)))
extern void func_801160CC();
u8 *func_8011632C(u8 *a, s32 ang, s32 k) {
    u8 *p;
    s32 m, x, y, z;
    s16 c;
    s32 t;
    s16 v;
    s32 q;
    s32 rs_cb = k;
    p = (u8 *)func_8007A980(2, 2, 0);
    if (p == 0) {
        return 0;
    }
    *(void **)(p + 0x1C) = func_801160CC;
    *(u8 **)(p + 0x10) = a;
    p[2] = 0x21;
    PH_94d5(0x54) = 0;
    PH_94d5(0x56) = *(u16 *)(a + 0x56);
    PH_94d5(0x2E) = *(u16 *)(*(u8 **)(a + 0xC4) + 0x2C);
    PH_94d5(0x32) = *(u16 *)(*(u8 **)(a + 0xC4) + 0x30);
    PH_94d5(0x36) = *(u16 *)(*(u8 **)(a + 0xC4) + 0x34);
    t = (ang + 0x80) & 0xF00;
    v = t;
    if (a[0xBF] == 0 && t < 0x800) {
        v = 0;
    }
    q = v;
    PH_94d5(0x58) = v;
    PH_94d5(0x50) = func_80083E80(q) >> 4;
    c = func_80083F50(q) >> 8;
    PH_94d5(0x4E) = (func_80083F50(*(s16 *)(a + 0x56)) * c) >> 8;
    m = -func_80083E80(*(s16 *)(a + 0x56)) * c;
    x = UPH(0x50) * rs_cb;
    y = UPH(0x4E) * rs_cb;
    z = m >> 8;
    PH_94d5(0x52) = z;
    PH_94d5(0x50) = x;
    PH_94d5(0x4E) = y;
    k = rs_cb;
    PH_94d5(0x52) = z * k;
    if (a[1] != 0) {
        func_80074590(0x8D, 0, 0);
    }
    return p;
}

void func_801164D0(s32 arg0) {
    s32 temp_s0;

    temp_s0 = arg0 + 0x2C;
    func_800313A0(0x606, temp_s0, -0xA, arg0 + 0x54);
    func_8003116C(0x607, temp_s0, -0xA);
}

void func_80116518(u8 *a)
{
    u8 *p = a + 0x2C;

    *(s32 *)(a + 0x2C) += *(s16 *)(a + 0x4E) << 8;
    *(s32 *)(a + 0x30) += *(s16 *)(a + 0x50) << 8;
    *(s32 *)(a + 0x34) += *(s16 *)(a + 0x52) << 8;
    *(s16 *)(a + 0x58) += 0x800;
    func_800313A0(0x606, p, -0xA, a + 0x54);
    *(s16 *)(a + 0x58) -= 0x800;
    func_8003116C(0x607, p, -0xA);
}

void func_801165BC(void *arg0) {
    M2C_UNK var_a0;

    var_a0 = 0x612;
    if (M2C_FIELD(arg0, s16 *, 0x52) >= 0) {
        var_a0 = 0x60F;
    }
    func_8003116C(var_a0, arg0 + 0x2C, -0xA);
}

extern u8 D_800BF9BC;
extern s16 D_8013CF24[];
extern s16 D_8013CEFC[];
s32 f_SelectWhosTheLiarScenario0Response(void *a0, s32 k)
{
    u8 i;
    u8 c;
    s32 v;
    s32 j;
    s32 r;
    s32 t;

    v = (D_800BF9BC + k) & 3;
    do {
        i = v;
    } while (0);
    if ((D_800BF9BC & 0x30) == k << 4) {
        j = v << 1;
        i = j;
        if (j != 6) {
            i = j | (func_8009A450() & 1);
        }
        return D_8013CF24[i];
    }
    i = i * 5;
    r = func_8009A450();
    t = i;
    if (t == 0xF) {
        c = r % 4 + 0xF;
    } else {
        c = t + r % 5;
    }
    return D_8013CEFC[c];
}

extern u8 D_800BFA15;
extern s32 func_8009A450();
static inline s16 conv_sc2(u8 x)
{
    switch (x) {
    case 8:
        return 0x32;
    case 4:
        return 0x34;
    case 2:
        return 0x33;
    case 1:
        return 0x35;
    }
    return 0x36;
}
s32 f_SelectWhosTheLiarScenario2Response(u8 *a, s32 who)
{
    u8 mine[8];
    u8 cnt[2];
    u8 oth[4];
    u8 n = 0;
    s32 i, j;
    u32 bits;
    s16 r;

    cnt[1] = 0;
    cnt[0] = 0;
    for (i = 0; i < 2; i++) {
        mine[i] = 0xFF;
        oth[i] = 0xFF;
        oth[i + 2] = 0xFF;
    }
    bits = D_800BFA15;
    for (i = 0; i < 4; i++) {
        if ((bits & 3) == who) {
            mine[n++] = 1 << i;
        }
        bits >>= 2;
    }
    for (j = 0; j < 2; j++) {
        s32 k = j + 1;
        u8 w;

        bits = D_800BF870.pad1[0x1A4];
        w = (who + k) % 3;
        for (i = 0; i < 4; i++) {
            if ((bits & 3) == w) {
                oth[j * 2 + cnt[j]] = 1 << i;
                cnt[j]++;
            }
            bits >>= 2;
        }
    }
    bits = D_800BF9BC;
    if ((bits & 0x30) == who << 4) {
        if (n == 0) {
            i = (func_8009A450() & 1) * 2;
            bits = conv_sc2(oth[i + 1]);
            r = bits;
        } else if (n == 1) {
            if ((func_8009A450() & 3) == 0) {
                r = 0x36;
            } else if (oth[1] != 0xFF) {
                r = conv_sc2(oth[1]);
            } else {
                r = conv_sc2(oth[3]);
            }
        } else {
            if (cnt[0] == 1 && cnt[1] == 1) {
                r = 0x36;
            } else if (cnt[0] == 2) {
                r = conv_sc2(oth[1]);
            } else {
                r = conv_sc2(oth[3]);
            }
        }
    } else {
        if (n != 0) {
            r = conv_sc2(mine[0]);
        } else {
            r = 0x36;
        }
    }
    return r;
}

extern u8 D_8013CF84[];
extern u8 D_8013CFB4[];
extern u8 D_8013CFDC[];
extern u8 D_8013D004[];
void f_RunThreeSistersSharedConversation(u8 *a) {
    s32 s = a[6];
    switch (s) {
    case 0:
        if (a[0x2B] == 3) {
            func_80042354(1, 1);
            func_80040D68(a, D_8013CF84);
            a[0x70] = 2;
            a[7] = 0;
            a[6] = 1;
        } else if (D_800BFA15 == 1) {
            switch (a[2]) {
            case 0x23:
                func_80040D68(a, D_8013CFB4);
                break;
            case 0x24:
                func_80040D68(a, D_8013CFDC);
                break;
            case 0x25:
                func_80040D68(a, D_8013D004);
                break;
            }
            a[0x70] = 2;
            a[7] = 1;
            a[6] = 1;
        }
        break;
    case 1:
        func_80041098(a);
        if (a[0x70] == 0xFF) {
            switch (a[7]) {
            case 0:
                D_800BFA15 = s;
                switch (a[2]) {
                case 0x23:
                    func_80040D68(a, D_8013CFB4);
                    break;
                case 0x24:
                    func_80040D68(a, D_8013CFDC);
                    break;
                case 0x25:
                    func_80040D68(a, D_8013D004);
                    break;
                }
                a[0x70] = 2;
                a[7]++;
                break;
            case 1: {
                u8 *g = (u8 *)&D_800BF870;
                g[0x1A5]++;
                a[7] = 0;
                a[6] = 0;
                a[5]++;
                break;
            }
            }
        }
        break;
    }
    func_8004190C(a);
}

extern u8 D_800BF9BD;
extern u8 D_800BF9EB;
extern u8 D_800A3D40[];
extern u8 D_800A3E58[];
extern u8 D_8013D034[];
extern u8 D_8013D0AC[];
extern u8 D_8013D0DC[];
extern u8 D_8013D0FC[];
extern u8 D_8013D12C[];
extern u8 *func_8006FB0C();
extern void func_80041098(u8 *);
extern void func_80040D68(u8 *, u8 *);
extern void func_8004190C(u8 *);
s32 f_RunWhosTheLiarBadgeInteraction(u8 *a, s32 flags, u8 *m0, u8 *m1)
{
    u8 *p = 0;
    s32 ret = 0;
    u8 who = flags & 0xF;
    u32 hi = flags & 0xF0;
    u8 *v;
    s32 n;
    s32 t;

    switch (a[6]) {
    case 0:
        D_800BF9BD = 1;
        a[6]++;
    case 1:
        if (a[0x2B] == 3) {
            func_80042354(1, 1);
            func_80040D68(a, D_800A3D40);
            a[0x70] = 2;
            a[7] = 0;
            a[6]++;
        } else if ((D_800BF808_387f & 0xFFFF0000) == 0x87010000) {
            D_800BF870.pad1[0x17A] = 0;
            D_800BF870.pad1[0x14C] = 0;
            if (a[0x2B] == 2) {
                D_800E7EB6 = UH(a, 0x36);
                func_80042354(1, 1);
                v = func_8006FB0C(a, ((u8 *)&D_800BF808_387f)[3]);
                *(u8 **)((u8 *)&D_800BF808_387f + 0x3C) = v;
                if (v != 0) {
                    v[0x5E] = 0;
                }
                a[6] = 3;
            } else {
                a[6] = 4;
            }
            H(a, 0x60) = 0;
            a[7] = 0;
        }
        break;
    case 2:
        if (a[0x70] == 0xFF) {
            switch (a[7]) {
            case 0:
                p = m0;
                break;
            case 1:
                p = m1;
                break;
            case 2:
                p = D_800A3E58;
                break;
            case 3:
                p = 0;
                break;
            }
            if (p != 0) {
                func_80040D68(a, p);
                a[0x70] = 2;
                a[7]++;
            } else {
                a[6] = 1;
            }
        }
        func_80041098(a);
        break;
    case 3:
        switch (a[7]) {
        case 0:
            if (D_800BF80A == 0) {
                func_80040D68(a, D_8013D034);
                a[0x70] = 2;
                a[7]++;
            }
            break;
        case 1:
            if (a[0x70] == 0xFF) {
                u8 *g = (u8 *)&D_800BF870;

                if ((g[0x14C] & 0x30) == hi) {
                    g[0x17B] = 1;
                    switch (who) {
                    case 0:
                        p = D_8013D0AC;
                        break;
                    case 1:
                        p = D_8013D0DC;
                        break;
                    case 2:
                        p = D_8013D0FC;
                        break;
                    }
                    a[7] = 2;
                } else {
                    p = D_8013D12C;
                    g[0x17B] = 2;
                    a[7] = 3;
                }
                func_80040D68(a, p);
                a[0x70] = 2;
            }
            break;
        case 2:
            if (a[0x70] == 0xFF) {
                func_80041768(a, a[0x7B], 4);
                a[7] = 0;
                a[6] = 0;
                switch (who) {
                case 0:
                    a[5] = 4;
                    break;
                case 1:
                    a[5] = 6;
                    break;
                case 2:
                    a[5] = 9;
                    break;
                }
                ret = 1;
            }
            break;
        case 3:
            if (a[0x70] == 0xFF) {
                ret = -1;
                a[7] = 0;
                a[6] = 0;
                a[5] = 2;
            }
            break;
        }
        func_80041098(a);
        break;
    case 4:
        switch (a[7]) {
        case 0: {
            u8 *g = (u8 *)&D_800BF870;

            if (g[0x17B] != 0) {
                n = g[0x17B];
                switch (n) {
                case 1:
                    do {
                        t = hi >> 4;
                    } while (0);
                    func_80041768(a, 0x28, t + 6);
                case 2:
                    a[7] = n;
                    break;
                }
            }
            break;
        }
        case 1:
            if (D_800BF9EB == 0) {
                func_80041768(a, a[0x7B], 4);
                a[7] = 0;
                a[6] = 0;
                switch (who) {
                case 0:
                    a[5] = 4;
                    break;
                case 1:
                    a[5] = 6;
                    break;
                case 2:
                    a[5] = 9;
                    break;
                }
                ret = 1;
            } else if (UH(*(u8 **)(a + 0x38), 4) == 1) {
                if (H(a, 0x60) == 0) {
                    H(a, 0x60) = 1;
                    func_80074590(5, 7, -0x14);
                }
            } else {
                H(a, 0x60) = 0;
            }
            break;
        case 2:
            if (D_800BF9EB == 0) {
                ret = -1;
                a[7] = 0;
                a[6] = 0;
                a[5] = 2;
            }
            break;
        }
        break;
    }
    func_8004190C(a);
    return ret;
}

extern S16x3 D_8013CF34[];
s32 f_SelectWhosTheLiarScenario1Response(void *a0, s32 a1)
{
    s16 *row = D_8013CF34[D_800BF9BC & 0xF].v;

    return row[a1];
}

void f_UpdateWashingShedMechanismActor();
s32 func_80117154(s16 a)
{
    switch (a) {
    case 8:
        return 0x32;
    case 4:
        return 0x34;
    case 2:
        return 0x33;
    case 1:
        return 0x35;
    }
    return 0x36;
}

extern u8 D_8013B24C[];
extern u8 D_8013D174[];
static inline s32 init_171bc(u8 *a)
{
    u8 *g = D_800ECF58;

    if (func_800519E0(a, 0xF, *(s32 *)(g + 0x50), D_8013B24C) != 0) {
        return 0;
    }
    a[0xB] = 0;
    a[0] = 9;
    *(s16 *)(a + 0x80) = 0x55;
    *(s16 *)(a + 0x82) = 0xAA;
    *(s16 *)(a + 0x84) = 0x80;
    *(s16 *)(a + 0x86) = 0x100;
    a[0x2B] = 0;
    a[0x29] = 0;
    *(s16 *)(a + 0x54) = 0;
    *(s16 *)(a + 0x56) = 0;
    *(s16 *)(a + 0x58) = 0;
    a[0xB] = (a[0xB] & 0xC0) | 0x80;
    *(s32 *)(a + 0x3C) = *(s32 *)(g + 0x38);
    return 1;
}
void f_UpdateThreeSistersCutsceneActorA(u8 *a)
{
    u8 *st;
    u8 *st2;

    switch (a[4]) {
    case 0:
        if (init_171bc(a)) {
            st = (u8 *)&D_800BF870;
            st[0x17B] = 0;
            func_80040CDC(a, D_80140F7C_8010, D_800A3D18);
            a[0x7B] = 5;
            func_80041718(a, 5, 0);
            *(s16 *)(a + 0x56) = 0;
            if (st[0xB9] == 0) {
                a[5] = 0;
            } else {
                a[5] = 2;
            }
            a[6] = 0;
            a[4]++;
        }
        break;
    case 1:
        func_8007778C(a);
        switch (a[5]) {
        case 0:
            f_RunThreeSistersSharedConversation(a);
            break;
        case 1:
            switch (a[6]) {
            case 0:
                st2 = (u8 *)&D_800BF870;
                if (st2[0x1A5] == 4) {
                    st2[0x17B] = 0;
                    func_80040D68(a, D_8013D174);
                    a[7] = 0;
                    a[0x70] = 2;
                    a[6]++;
                }
                break;
            case 1:
                func_80041098(a);
                if (a[0x70] == 0xFF) {
                    a[4] = 3;
                }
                break;
            }
            func_8004190C(a);
            break;
        }
        if (func_8007778C(a) != 0) {
            func_800518FC(a);
        }
        a[0x2B] = 0;
        break;
    case 2:
        break;
    case 3:
        func_8007A624(a);
        break;
    }
}

s32 f_InitializeWhosTheLiarSisterActorA(u8 *p)
{
    u8 *s = D_800ECF58;

    if (func_800519E0(p, 0xF, *(s32 *)(s + 0x50), D_8013B24C) != 0) {
        return 0;
    }
    p[0xB] = 0;
    p[0] = 9;
    *(s16 *)(p + 0x80) = 0x55;
    *(s16 *)(p + 0x82) = 0xAA;
    *(s16 *)(p + 0x84) = 0x80;
    *(s16 *)(p + 0x86) = 0x100;
    p[0x2B] = 0;
    p[0x29] = 0;
    *(s16 *)(p + 0x54) = 0;
    *(s16 *)(p + 0x56) = 0;
    *(s16 *)(p + 0x58) = 0;
    p[0xB] = (p[0xB] & 0xC0) | 0x80;
    *(s32 *)(p + 0x3C) = *(s32 *)(s + 0x38);
    return 1;
}

extern u8 D_8013B2C4[];
extern u8 D_800BF929;
extern u8 D_8013D254[];
extern u8 D_8013D2B4[];
static inline s32 init_174ac(u8 *a)
{
    u8 *g = D_800ECF58;

    if (func_800519E0(a, 0xF, *(s32 *)(g + 0x54), D_8013B2C4) != 0) {
        return 0;
    }
    a[0xB] = 0;
    a[0] = 9;
    *(s16 *)(a + 0x80) = 0x55;
    *(s16 *)(a + 0x82) = 0xAA;
    *(s16 *)(a + 0x84) = 0x80;
    *(s16 *)(a + 0x86) = 0xE0;
    a[0x2B] = 0;
    a[0x29] = 0;
    *(s16 *)(a + 0x54) = 0;
    *(s16 *)(a + 0x56) = 0;
    *(s16 *)(a + 0x58) = 0;
    a[0xB] = (a[0xB] & 0xC0) | 0x80;
    *(s32 *)(a + 0x3C) = *(s32 *)(g + 0x38);
    return 1;
}
void f_UpdateThreeSistersCutsceneActorB(u8 *a)
{
    u8 *st;

    switch (a[4]) {
    case 0:
        if (init_174ac(a)) {
            func_80040CDC(a, D_80140F7C_8010, D_800A3D18);
            a[0x7B] = 1;
            func_80041718(a, 1, 0);
            *(s16 *)(a + 0x56) = 0xA00;
            if (D_800BF929 == 0) {
                a[5] = 0;
            } else {
                a[5] = 2;
            }
            a[6] = 0;
            a[4]++;
        }
        break;
    case 1:
        func_8007778C(a);
        switch (a[5]) {
        case 0:
            f_RunThreeSistersSharedConversation(a);
            break;
        case 1:
            switch (a[6]) {
            case 0:
                if (D_800BFA15 == 4) {
                    func_80040D68(a, D_8013D254);
                    a[0x70] = 2;
                    a[6]++;
                }
                break;
            case 1:
                func_80041098(a);
                if (a[0x70] == 0xFF) {
                    st = (u8 *)&D_800BF870;
                    st[0x1A5]++;
                    a[4] = 3;
                }
                break;
            }
            func_8004190C(a);
            break;
        case 2:
            switch (a[6]) {
            case 0:
                if (a[0x2B] == 3) {
                    func_80042354(1, 1);
                    func_80040D68(a, D_800A3D40);
                    a[0x70] = 2;
                    a[7] = 0;
                    a[6]++;
                }
                break;
            case 1:
                if (a[0x70] == 0xFF) {
                    switch (a[7]) {
                    case 0:
                        a[0x7A] = 0xC;
                        func_80040D68(a, D_8013D2B4);
                        a[0x70] = 2;
                        a[7]++;
                        break;
                    case 1:
                        a[6] = 0;
                        break;
                    }
                }
                func_80041098(a);
                break;
            }
            break;
        }
        if (a[1] != 0) {
            func_800518FC(a);
        }
        a[0x2B] = 0;
        break;
    case 2:
        break;
    case 3:
        func_8007A624(a);
        break;
    }
}

s32 f_InitializeWhosTheLiarSisterActorB(u8 *p)
{
    u8 *s = D_800ECF58;

    if (func_800519E0(p, 0xF, *(s32 *)(s + 0x54), D_8013B2C4) != 0) {
        return 0;
    }
    p[0xB] = 0;
    p[0] = 9;
    *(s16 *)(p + 0x80) = 0x55;
    *(s16 *)(p + 0x82) = 0xAA;
    *(s16 *)(p + 0x84) = 0x80;
    *(s16 *)(p + 0x86) = 0xE0;
    p[0x2B] = 0;
    p[0x29] = 0;
    *(s16 *)(p + 0x54) = 0;
    *(s16 *)(p + 0x56) = 0;
    *(s16 *)(p + 0x58) = 0;
    p[0xB] = (p[0xB] & 0xC0) | 0x80;
    *(s32 *)(p + 0x3C) = *(s32 *)(s + 0x38);
    return 1;
}

void func_80117894(u8 *a) {
    switch (a[6]) {
    case 0:
        if (a[0x2B] == 3) {
            func_80042354(1, 1);
            func_80040D68(a, D_800A3D40);
            a[0x70] = 2;
            a[7] = 0;
            a[6]++;
        }
        return;
    case 1:
        if (a[0x70] == 0xFF) {
            switch (a[7]) {
            case 0:
                a[0x7A] = 0xC;
                func_80040D68(a, D_8013D2B4);
                a[0x70] = 2;
                a[7]++;
                break;
            case 1:
                a[6] = 0;
                break;
            }
        }
        func_80041098(a);
        break;
    }
}

extern u8 D_8013B33C[];
extern u8 D_8013D2D4[];
extern u8 D_8013D35C[];
static inline s32 init_17984(u8 *a)
{
    u8 *g = D_800ECF58;

    if (func_800519E0(a, 0xF, *(s32 *)(g + 0x58), D_8013B33C) != 0) {
        return 0;
    }
    a[0xB] = 0;
    a[0] = 9;
    *(s16 *)(a + 0x80) = 0x55;
    *(s16 *)(a + 0x82) = 0xAA;
    *(s16 *)(a + 0x84) = 0x80;
    *(s16 *)(a + 0x86) = 0xD0;
    a[0x2B] = 0;
    a[0x29] = 0;
    *(s16 *)(a + 0x54) = 0;
    *(s16 *)(a + 0x56) = 0;
    *(s16 *)(a + 0x58) = 0;
    a[0xB] = (a[0xB] & 0xC0) | 0x80;
    *(s32 *)(a + 0x3C) = *(s32 *)(g + 0x38);
    return 1;
}
void func_80117984(u8 *a)
{
    u8 *st;

    switch (a[4]) {
    case 0:
        if (init_17984(a)) {
            func_80040CDC(a, D_80140F7C_8010, D_800A3D18);
            a[0x7B] = 0;
            func_80041718(a, 0, 0);
            *(s16 *)(a + 0x56) = 0x600;
            if (D_800BF929 == 0) {
                a[5] = 0;
            } else {
                a[5] = 2;
            }
            a[6] = 0;
            a[4]++;
        }
        break;
    case 1:
        func_8007778C(a);
        switch (a[5]) {
        case 0:
            f_RunThreeSistersSharedConversation(a);
            break;
        case 1:
            switch (a[6]) {
            case 0:
                if (D_800BFA15 == 4) {
                    func_80040D68(a, D_8013D2D4);
                    a[0x70] = 2;
                    a[6]++;
                }
                break;
            case 1:
                func_80041098(a);
                if (a[0x70] == 0xFF) {
                    st = (u8 *)&D_800BF870;
                    st[0x1A5]++;
                    a[4] = 3;
                }
                break;
            }
            func_8004190C(a);
            break;
        case 2:
            switch (a[6]) {
            case 0:
                if (a[0x2B] == 3) {
                    func_80042354(1, 1);
                    func_80040D68(a, D_800A3D40);
                    a[0x70] = 2;
                    a[7] = 0;
                    a[6]++;
                }
                break;
            case 1:
                func_80041098(a);
                if (a[0x70] == 0xFF) {
                    switch (a[7]) {
                    case 0:
                        a[0x7A] = 0xD;
                        func_80040D68(a, D_8013D35C);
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
        }
        if (a[1] != 0) {
            func_800518FC(a);
        }
        a[0x2B] = 0;
        break;
    case 2:
        break;
    case 3:
        func_8007A624(a);
        break;
    }
}

s32 f_InitializeWhosTheLiarSisterActorC(u8 *p)
{
    u8 *s = D_800ECF58;

    if (func_800519E0(p, 0xF, *(s32 *)(s + 0x58), D_8013B33C) != 0) {
        return 0;
    }
    p[0xB] = 0;
    p[0] = 9;
    *(s16 *)(p + 0x80) = 0x55;
    *(s16 *)(p + 0x82) = 0xAA;
    *(s16 *)(p + 0x84) = 0x80;
    *(s16 *)(p + 0x86) = 0xD0;
    p[0x2B] = 0;
    p[0x29] = 0;
    *(s16 *)(p + 0x54) = 0;
    *(s16 *)(p + 0x56) = 0;
    *(s16 *)(p + 0x58) = 0;
    p[0xB] = (p[0xB] & 0xC0) | 0x80;
    *(s32 *)(p + 0x3C) = *(s32 *)(s + 0x38);
    return 1;
}

extern u8 D_800BF92A;
extern u8 D_8013D37C[];
extern u8 D_8013D39C[];
extern u8 D_8013D424[];
void f_RunWhosTheLiarPuzzleSetupSequence(u8 *a) {
    u8 *g;

    switch (a[6]) {
    case 0:
        g = (u8 *)&D_800BF870;
        if (g[0x1A5] == 4) {
            g[0x14C] = func_8009A450() & 3;
            g[0x14C] |= (func_8009A450() % 3) << 4;
            g[0x17B] = 0;
            func_80040D68(a, D_8013D37C);
            a[7] = 0;
            a[0x70] = 2;
            a[6]++;
        }
        break;
    case 1:
        if (a[0x70] == 0xFF) {
            switch (a[7]) {
            case 0:
                if (D_800BF92A == 0) {
                    func_80040D68(a, D_8013D39C);
                } else {
                    func_80040D68(a, D_8013D424);
                }
                a[0x70] = 2;
                a[7]++;
                break;
            case 1:
                a[7] = 0;
                a[6] = 0;
                a[5]++;
                break;
            }
        }
        func_8004190C(a);
        func_80041098(a);
        break;
    }
}

extern u8 D_8013D454[];
extern u8 D_8013D494[];
void f_RunWhosTheLiarSisterAResponseSequence(u8 *a, s32 sc)
{
    switch (a[6]) {
    case 0:
        if (D_800BF9EB == 1) {
            func_80040D68(a, D_8013D454);
            a[0x70] = 2;
            a[7] = 0;
            a[6]++;
        }
        break;
    case 1:
        if (a[0x70] == 0xFF) {
            switch (a[7]) {
            case 0:
                switch (sc) {
                case 0:
                    a[0x7A] = f_SelectWhosTheLiarScenario0Response(a, 0);
                    break;
                case 1:
                    a[0x7A] = f_SelectWhosTheLiarScenario1Response(a, 0);
                    break;
                case 2:
                    a[0x7A] = f_SelectWhosTheLiarScenario2Response(a, 0);
                    break;
                }
                func_80040D68(a, D_8013D494);
                a[0x70] = 2;
                a[7]++;
                break;
            case 1:
                D_800BF9EB = 3;
                a[6]++;
                break;
            }
        }
        func_80041098(a);
        break;
    case 2:
        if (D_800BF9EB == 0x5A) {
            a[7] = 0;
            a[6] = 0;
            a[5]++;
        }
        break;
    }
    func_8004190C(a);
}

void f_GenerateWhosTheLiarRoundChoicePattern(u8 *a) {
    u8 cnt[3];
    u8 i;
    u8 v;
    s32 k;
    u8 j;

    u8 *g;
    u8 *p;
    i = 0;
    v = D_800BFA15;
    cnt[2] = 0;
    cnt[1] = 0;
    cnt[0] = 0;
    for (; i < 4; i++) {
        cnt[v & 3]++;
        v >>= 2;
    }
    for (i = 0; i < 3; i++) {
        if (cnt[i] == 2) {
            cnt[i] = (func_8009A450() & 1) + 1;
        } else {
            cnt[i] = 0xFF;
        }
    }
    a[0x5F] = 0;
    i = 0;
    g = (u8 *)&D_800BF870;
    for (; i < 4; i++) {
        k = (g[0x1A5] >> ((3 - i) * 2)) & 3;
        v = cnt[(u8)k];
        j = k;
        if (v == 0xFF) {
            v = k + ((func_8009A450() & 1) + 1);
        } else {
            p = &cnt[j];
            (*p)++;
            v += k;
            if (*p >= 3) {
                *p = 1;
            }
        }
        v %= 3;
        a[0x5F] <<= 2;
        a[0x5F] |= v;
    }
}

extern u8 D_8013D4B4[];
extern u8 D_8013D50C[];
void f_RunWhosTheLiarSharedPuzzleRoundSequence(u8 *a)
{
    s32 r;
    u8 i;
    u8 m, n;

    switch (a[6]) {
    case 0:
        func_80040D68(a, D_8013D4B4);
        a[0x70] = 2;
        a[6]++;
        break;
    case 1:
        if (a[0x70] == 0xFF) {
            {
                u8 *g;
                s32 q = func_8009A450();
                g = (u8 *)&D_800BF870;
                g[0x1A5] = 6;
                g[0x14C] = (q % 3) << 4;
            }
            a[0x5F] = 0;
            H(a, 0x40) = 0x1E;
            {
                s32 q = func_8009A450();
                a[6]++;
                H(a, 0x42) = q % 3 + 8;
            }
        }
        func_80041098(a);
        break;
    case 2:
        if (--H(a, 0x40) <= 0) {
            a[0xBF] = 0;
            f_GenerateWhosTheLiarRoundChoicePattern(a);
            m = D_800BFA15;
            n = a[0x5F];
            for (i = 0; i < 4; i++) {
                f_SpawnWhosTheLiarRoundMarkerActor(a, 1 << i, m & 3, n & 3);
                m >>= 2;
                n >>= 2;
            }
            func_80041768(a, 0x2A, 4);
            D_800BF9EB = 1;
            a[6]++;
        }
        break;
    case 3:
        if (*(u16 *)(*(u8 **)(a + 0x38) + 4) == 1) {
            a[0xBF] = 0x18;
            a[6]++;
        }
        break;
    case 4:
        a[0xBF]--;
        if (a[0xBF] != 0) {
            if (a[0xBF] == 7) {
                func_80041768(a, 0x2B, 4);
                D_800BF9EB = 2;
            }
        } else {
            if (--H(a, 0x42) == 0) {
                a[6]++;
            } else {
                D_800BF9EB = 3;
                a[6] = 2;
                H(a, 0x40) = U(a, 0x42) * 2 + 8;
            }
            D_800BFA15 = a[0x5F];
        }
        break;
    case 5:
        if (a[0x79] == 1) {
            D_800BF9EB = 0x5A;
            func_80040D68(a, D_8013CFB4);
            a[0x70] = 2;
            a[7] = 0;
            a[6]++;
        }
        break;
    case 6:
        if (a[0x70] == 0xFF) {
            switch (a[7]) {
            case 0:
                func_80040D68(a, D_8013D50C);
                a[0x70] = 2;
                a[7]++;
                break;
            case 1:
                a[7] = 0;
                a[6] = 0;
                a[5]++;
                break;
            }
        }
        func_80041098(a);
        break;
    }
    func_8004190C(a);
}

typedef struct {
    u8 b[5];
} SisTbl5;
extern u8 D_801003B8[];
extern u8 D_801098A4[];
extern u8 D_801098B0[];
extern u8 D_8013D52C[];
extern u8 D_8013D564[];
extern SisTbl5 D_8010989C_4f03;
extern s32 func_8007778C();
extern s32 f_RunWhosTheLiarBadgeInteraction(u8 *, s32, u8 *, u8 *);
static inline void SisA_Advance(void)
{
    u8 *g = (u8 *)&D_800BF870;
    s32 n = (g[0x14C] + 1) & 3;

    g[0x14C] = ((func_8009A450() % 3) << 4) | n;
}
void f_UpdateWhosTheLiarSisterActorA(u8 *a)
{
    u8 *g;
    s32 r;
    u8 k;

    switch (a[4]) {
    case 0:
        if (f_InitializeWhosTheLiarSisterActorA(a) == 0) {
            break;
        }
        g = (u8 *)&D_800BF870;
        g[0x17B] = 0;
        g[0x14D] = 0;
        func_80040CDC(a, D_80140F7C_8010, D_800A3D18);
        a[0x7B] = 5;
        func_80041718(a, 5, 0);
        if (g[0xBA] != 0xFF) {
            *(s16 *)(a + 0x56) = 0;
            a[5] = 0;
        } else {
            *(s16 *)(a + 0x2E) = 0x3C8C;
            *(s16 *)(a + 0x32) = -0x1FB4;
            *(s16 *)(a + 0x36) = 0x2D0A;
            *(s16 *)(a + 0x56) = 0;
            a[5] = 10;
        }
        a[4]++;
        break;
    case 1:
        {
            u8 *buf = D_801003B8;
            u8 *g2 = (u8 *)&D_800BF870;

            func_8009B0C0(buf, D_801098A4, g2[0x14C]);
            func_8009B0C0(buf, D_801098B0, g2[0x1A5]);
        }
        func_8007778C(a);
        switch (a[5]) {
        case 0:
            f_RunThreeSistersSharedConversation(a);
            break;
        case 1:
            f_RunWhosTheLiarPuzzleSetupSequence(a);
            break;
        case 2:
            f_RunWhosTheLiarSisterAResponseSequence(a, 0);
            break;
        case 3:
            r = f_RunWhosTheLiarBadgeInteraction(a, 0, D_8013D454, D_8013D494);
            if (r != 0) {
                if (r == -1) {
                    SisA_Advance();
                } else {
                    u8 tbl[5];

                    do {
                        *(SisTbl5 *)tbl = D_8010989C_4f03;
                    } while (0);
                    k = func_8009A450() % 5;
                    D_800BF9BC = tbl[k] | k;
                }
            }
            break;
        case 4:
            f_RunWhosTheLiarSisterAResponseSequence(a, 1);
            break;
        case 5:
            if (f_RunWhosTheLiarBadgeInteraction(a, 1, D_8013D454, D_8013D494) == -1) {
                SisA_Advance();
            }
            break;
        case 6:
            f_RunWhosTheLiarSharedPuzzleRoundSequence(a);
            break;
        case 7:
            f_RunWhosTheLiarSisterAResponseSequence(a, 2);
            break;
        case 8:
            if (f_RunWhosTheLiarBadgeInteraction(a, 2, D_8013D454, D_8013D494) == -1) {
                SisA_Advance();
            }
            break;
        case 9:
            switch (a[6]) {
            case 0:
                func_80040D68(a, D_8013D52C);
                a[0x70] = 2;
                a[6]++;
                break;
            case 1:
                if (a[0x70] == 0xFF) {
                    a[7] = 0;
                    a[6] = 0;
                    a[5] = 10;
                }
                func_80041098(a);
                break;
            }
            func_8004190C(a);
            break;
        case 10:
            switch (a[6]) {
            case 0:
                if (func_8007778C(a) == 0) {
                    goto tail;
                }
                if (a[0x2B] == 3) {
                    func_80042354(1, 1);
                    a[0x7A] = 0x40;
                    func_80040D68(a, D_8013D564);
                    a[0x70] = 2;
                    a[6]++;
                }
                break;
            case 1:
                a[1] = 1;
                func_80077E7C(a);
                if (a[0x70] == 0xFF) {
                    a[6] = 0;
                }
                break;
            }
            func_80041098(a);
            func_8004190C(a);
            break;
        }
    tail:
        if (a[1] != 0) {
            func_800518FC(a);
        }
        a[0x2B] = 0;
        break;
    case 2:
        break;
    case 3:
        D_800BF9BD = 0;
        func_8007A624(a);
        break;
    }
}

typedef struct { u8 b[5]; } Liar5;
extern Liar5 D_8010989C;
void func_801189B4(u8 *a, s32 r)
{
    u8 *st;
    s32 k;
    Liar5 t;
    u8 w;

    if (r == -1) {
        st = (u8 *)&D_800BF870;
        k = (st[0x14C] + 1) & 3;
        st[0x14C] = ((func_8009A450() % 3) << 4) | k;
        return;
    }
    t = D_8010989C;
    w = func_8009A450() % 5;
    D_800BF9BC = t.b[w] | w;
}

extern u8 D_8013D634[];
extern u8 D_8013D674[];
void f_RunWhosTheLiarSisterBResponseSequence(u8 *a, s32 sc)
{
    switch (a[6]) {
    case 0:
        func_80040D68(a, D_8013D634);
        a[0x70] = 2;
        a[7] = 0;
        a[6]++;
        break;
    case 1:
        if (a[0x70] == 0xFF) {
            switch (a[7]) {
            case 0:
                switch (sc) {
                case 0:
                    a[0x7A] = f_SelectWhosTheLiarScenario0Response(a, 1);
                    break;
                case 1:
                    a[0x7A] = f_SelectWhosTheLiarScenario1Response(a, 1);
                    break;
                case 2:
                    a[0x7A] = f_SelectWhosTheLiarScenario2Response(a, 1);
                    break;
                }
                func_80040D68(a, D_8013D674);
                a[0x70] = 2;
                a[7]++;
                break;
            case 1:
                D_800BF9EB = 1;
                a[6]++;
                break;
            }
        }
        func_80041098(a);
        break;
    case 2:
        if (D_800BF9EB == 0x5A) {
            a[7] = 0;
            a[6] = 0;
            a[5]++;
        }
        break;
    }
    func_8004190C(a);
}

extern u8 D_8013D694[];
extern u8 D_8013D6B4[];
void f_RunWhosTheLiarSisterBReactionSequence(u8 *a)
{
    switch (a[6]) {
    case 0:
        func_80040D68(a, D_8013D694);
        a[0x70] = 2;
        a[6]++;
        break;
    case 1:
        if (a[0x70] == 0xFF) {
            a[6]++;
        }
        func_80041098(a);
        break;
    case 2:
        if (D_800BF9EB == 1) {
            func_80041768(a, 0x2A, 4);
            a[6]++;
        }
        break;
    case 3:
        if (D_800BF9EB == 2) {
            func_80041768(a, 0x2B, 4);
            a[6]++;
        }
        break;
    case 4:
        if (D_800BF9EB == 0x5A) {
            a[6]++;
        } else if (D_800BF9EB == 3) {
            func_80041768(a, a[0x7B], 4);
            a[6] = 2;
        }
        break;
    case 5:
        if (a[0x79] == 1) {
            func_80041768(a, a[0x7B], 4);
            func_80040D68(a, D_8013D6B4);
            a[0x70] = 2;
            a[6]++;
        }
        break;
    case 6:
        if (a[0x70] == 0xFF) {
            a[7] = 0;
            a[6] = 0;
            a[5]++;
        }
        func_80041098(a);
        break;
    }
    func_8004190C(a);
}

extern u8 D_8013D58C[];
extern u8 D_8013D5DC[];
extern u8 D_8013D6C4[];
extern u8 D_8013D704[];
void f_UpdateWhosTheLiarSisterActorB(u8 *a)
{
    u8 *st;

    switch (a[4]) {
    case 0:
        if (f_InitializeWhosTheLiarSisterActorB(a) == 0) {
            break;
        }
        func_80040CDC(a, D_80140F7C_8010, D_800A3D18);
        a[0x7B] = 1;
        func_80041718(a, 1, 0);
        if (D_800BF92A != 0xFF) {
            *(s16 *)(a + 0x56) = 0xA00;
            a[5] = 0;
        } else {
            *(s16 *)(a + 0x2E) = 0x3C8C;
            *(s16 *)(a + 0x32) = -0x1F8C;
            *(s16 *)(a + 0x36) = 0x2BDE;
            *(s16 *)(a + 0x56) = 0;
            a[5] = 10;
        }
        a[4]++;
        break;
    case 1:
        func_8007778C(a);
        switch (a[5]) {
        case 0:
            f_RunThreeSistersSharedConversation(a);
            break;
        case 1:
            switch (a[6]) {
            case 0:
                st = (u8 *)&D_800BF870;
                if (st[0x1A5] == 4) {
                    st[0x17B] = 0;
                    if (st[0xBA] == 0) {
                        func_80040D68(a, D_8013D58C);
                    } else {
                        func_80040D68(a, D_8013D5DC);
                    }
                    a[7] = 0;
                    a[0x70] = 2;
                    a[6]++;
                }
                break;
            case 1:
                if (a[0x70] == 0xFF) {
                    a[6] = 0;
                    a[5]++;
                }
                func_8004190C(a);
                func_80041098(a);
                break;
            }
            break;
        case 2:
            f_RunWhosTheLiarSisterBResponseSequence(a, 0);
            break;
        case 3:
            f_RunWhosTheLiarBadgeInteraction(a, 0x10, D_8013D634, D_8013D674);
            break;
        case 4:
            f_RunWhosTheLiarSisterBResponseSequence(a, 1);
            break;
        case 5:
            f_RunWhosTheLiarBadgeInteraction(a, 0x11, D_8013D634, D_8013D674);
            break;
        case 6:
            f_RunWhosTheLiarSisterBReactionSequence(a);
            break;
        case 7:
            f_RunWhosTheLiarSisterBResponseSequence(a, 2);
            break;
        case 8:
            f_RunWhosTheLiarBadgeInteraction(a, 0x12, D_8013D634, D_8013D674);
            break;
        case 9:
            switch (a[6]) {
            case 0:
                func_80040D68(a, D_8013D6C4);
                a[0x70] = 2;
                a[6]++;
                break;
            case 1:
                if (a[0x70] == 0xFF) {
                    a[7] = 0;
                    a[6] = 0;
                    a[5] = 10;
                }
                func_80041098(a);
                break;
            }
            func_8004190C(a);
            break;
        case 10:
            switch (a[6]) {
            case 0:
                if (func_8007778C(a) == 0) {
                    goto tail;
                }
                if (a[0x2B] == 3) {
                    func_80042354(1, 1);
                    a[0x7A] = 0x41;
                    func_80040D68(a, D_8013D704);
                    a[0x70] = 2;
                    a[6]++;
                }
                break;
            case 1:
                a[1] = 1;
                func_80077E7C(a);
                if (a[0x70] == 0xFF) {
                    a[6] = 0;
                }
                break;
            }
            func_80041098(a);
            func_8004190C(a);
            break;
        }
    tail:
        if (a[1] != 0) {
            func_800518FC(a);
        }
        a[0x2B] = 0;
        break;
    case 2:
        break;
    case 3:
        func_8007A624(a);
        break;
    }
}

extern u8 D_8013D78C[];
extern u8 D_8013D7CC[];
extern u8 D_800A3E38[];
void f_RunWhosTheLiarSisterCResponseSequence(u8 *a, s32 sc)
{
    switch (a[6]) {
    case 0:
        if (D_800BF9EB == 3) {
            func_80040D68(a, D_8013D78C);
            a[0x70] = 2;
            a[7] = 0;
            a[6]++;
        }
        break;
    case 1:
        if (a[0x70] == 0xFF) {
            switch (a[7]) {
            case 0:
                switch (sc) {
                case 0:
                    a[0x7A] = f_SelectWhosTheLiarScenario0Response(a, 2);
                    break;
                case 1:
                    a[0x7A] = f_SelectWhosTheLiarScenario1Response(a, 2);
                    break;
                case 2:
                    a[0x7A] = f_SelectWhosTheLiarScenario2Response(a, 2);
                    break;
                }
                func_80040D68(a, D_8013D7CC);
                a[0x70] = 2;
                a[7]++;
                break;
            case 1:
                func_80040D68(a, D_800A3E38);
                a[0x70] = 2;
                a[7]++;
                break;
            case 2:
                D_800BF9EB = 0x5A;
                a[7] = 0;
                a[6] = 0;
                a[5]++;
                break;
            }
        }
        func_80041098(a);
        break;
    }
    func_8004190C(a);
}

extern u8 D_8013D7EC[];
extern u8 D_8013D80C[];
void f_RunWhosTheLiarSisterCReactionSequence(u8 *a)
{
    switch (a[6]) {
    case 0:
        func_80040D68(a, D_8013D7EC);
        a[0x70] = 2;
        a[6]++;
        break;
    case 1:
        if (a[0x70] == 0xFF) {
            a[6]++;
        }
        func_80041098(a);
        break;
    case 2:
        if (D_800BF9EB == 1) {
            func_80041768(a, 0x2A, 4);
            a[6]++;
        }
        break;
    case 3:
        if (D_800BF9EB == 2) {
            func_80041768(a, 0x2B, 4);
            a[6]++;
        }
        break;
    case 4:
        if (D_800BF9EB == 0x5A) {
            func_80041768(a, a[0x7B], 4);
            func_80040D68(a, D_8013D80C);
            a[0x70] = 2;
            a[6]++;
        } else if (D_800BF9EB == 3) {
            func_80041768(a, a[0x7B], 4);
            a[6] = 2;
        }
        break;
    case 5:
        if (a[0x70] == 0xFF) {
            a[7] = 0;
            a[6] = 0;
            a[5]++;
        }
        func_80041098(a);
        break;
    }
    func_8004190C(a);
}

extern u8 D_8013D72C[];
extern u8 D_8013D75C[];
extern u8 D_8013D81C[];
extern u8 D_8013D84C[];
extern u8 D_800BFB26;
extern u8 D_8013D884[];
void f_UpdateWhosTheLiarSisterActorC(u8 *a)
{
    u8 *st;

    switch (a[4]) {
    case 0:
        if (f_InitializeWhosTheLiarSisterActorC(a) == 0) {
            break;
        }
        func_80040CDC(a, D_80140F7C_8010, D_800A3D18);
        a[0x7B] = 0;
        func_80041718(a, 0, 0);
        if (D_800BF92A != 0xFF) {
            *(s16 *)(a + 0x56) = 0x600;
            a[5] = 0;
        } else {
            *(s16 *)(a + 0x2E) = 0x3C8C;
            *(s16 *)(a + 0x32) = -0x1F8C;
            *(s16 *)(a + 0x36) = 0x2E36;
            *(s16 *)(a + 0x56) = 0;
            a[5] = 10;
        }
        a[4]++;
        break;
    case 1:
        func_8007778C(a);
        switch (a[5]) {
        case 0:
            f_RunThreeSistersSharedConversation(a);
            break;
        case 1:
            switch (a[6]) {
            case 0:
                st = (u8 *)&D_800BF870;
                if (st[0x1A5] == 4) {
                    st[0x17B] = 0;
                    if (st[0xBA] == 0) {
                        func_80040D68(a, D_8013D72C);
                    } else {
                        func_80040D68(a, D_8013D75C);
                    }
                    a[7] = 0;
                    a[0x70] = 2;
                    a[6]++;
                }
                break;
            case 1:
                if (a[0x70] == 0xFF) {
                    a[6] = 0;
                    a[5]++;
                }
                func_8004190C(a);
                func_80041098(a);
                break;
            }
            break;
        case 2:
            f_RunWhosTheLiarSisterCResponseSequence(a, 0);
            break;
        case 3:
            f_RunWhosTheLiarBadgeInteraction(a, 0x20, D_8013D78C, D_8013D7CC);
            break;
        case 4:
            f_RunWhosTheLiarSisterCResponseSequence(a, 1);
            break;
        case 5:
            f_RunWhosTheLiarBadgeInteraction(a, 0x21, D_8013D78C, D_8013D7CC);
            break;
        case 6:
            f_RunWhosTheLiarSisterCReactionSequence(a);
            break;
        case 7:
            f_RunWhosTheLiarSisterCResponseSequence(a, 2);
            break;
        case 8:
            f_RunWhosTheLiarBadgeInteraction(a, 0x22, D_8013D78C, D_8013D7CC);
            break;
        case 9:
            switch (a[6]) {
            case 0:
                func_80040D68(a, D_8013D81C);
                a[0x70] = 2;
                a[7] = 0;
                a[6]++;
                break;
            case 1:
                if (a[0x70] == 0xFF) {
                    switch (a[7]) {
                    case 0:
                        if (D_800BFB26 == 0) {
                            a[0x7A] = 0x46;
                        } else {
                            a[0x7A] = 0x47;
                        }
                        func_80040D68(a, D_8013D84C);
                        a[0x70] = 2;
                        a[7]++;
                        break;
                    case 1:
                        D_800BF9EB = 0;
                        a[7] = 0;
                        a[6] = 0;
                        a[5] = 10;
                        break;
                    }
                }
                func_80041098(a);
                break;
            }
            func_8004190C(a);
            break;
        case 10:
            switch (a[6]) {
            case 0:
                if (func_8007778C(a) == 0) {
                    goto tail;
                }
                if (a[0x2B] == 3) {
                    func_80042354(1, 1);
                    a[0x7A] = 0x42;
                    func_80040D68(a, D_8013D884);
                    a[0x70] = 2;
                    a[6]++;
                }
                break;
            case 1:
                a[1] = 1;
                func_80077E7C(a);
                if (a[0x70] == 0xFF) {
                    a[6] = 0;
                }
                break;
            }
            func_80041098(a);
            func_8004190C(a);
            break;
        }
    tail:
        if (a[1] != 0) {
            func_800518FC(a);
        }
        a[0x2B] = 0;
        break;
    case 2:
        break;
    case 3:
        func_8007A624(a);
        break;
    }
}

extern u8 D_800BF9C4;
extern u8 D_800BF9C6;
extern u8 D_8013DB64[];
extern u8 D_8013DC40[];
extern u8 D_8013DE00[];
extern u8 D_8013DE28[];
extern u8 D_8013DEA0[];
extern u8 D_8013DFA8[];
extern u8 *D_1F800214;
void f_RunStaticExplosionMode0Cinematic(u8 *a)
{
    u8 *g;
    u8 *q;
    u8 *e;
    s32 v;
    s32 w;
    s32 k;
    s32 k2;
    s16 y;
    u32 m;
    u32 h;
    s32 i;
    u8 *g2;

    switch (a[6]) {
    case 0:
        func_80040D68(a, D_8013DB64);
        a[0x70] = 2;
        a[6]++;
        break;
    case 1:
        if (a[0x70] == 0xFF) {
            g = D_800BF808;
            *(s32 *)(g + 0x48) |= 0x10;
            a[6]++;
        }
        break;
    case 2:
        g2 = D_800BF808;
        v = *(s32 *)(g2 + 0x48);
        if (v & 0x80) {
            w = v & ~0xF0;
            *(s32 *)(g2 + 0x48) = w;
            if (v & 0xF) {
                *(s32 *)(g2 + 0x48) = w | 0x10;
            } else if ((D_800BF9C4 >> 4) == 3) {
                func_80040D68(a, D_8013DC40);
                a[0x70] = 2;
                a[6]++;
            } else {
                func_80040D68(a, D_8013DFA8);
                a[0x70] = 2;
                a[6] = 2;
                a[5] = 1;
            }
        }
        break;
    case 3:
        break;
    case 4:
        k = a[0x70];
        if (k == 0xFF) {
            *(s16 *)(a + 0x40) = 0;
            func_800725D4(a + 0x60);
            *(s16 *)(a + 0x60) = k;
            a[6]++;
        }
        break;
    case 5:
        if (++*(s16 *)(a + 0x40) >= 4) {
            *(s16 *)(a + 0x60) = -1;
            func_80040D68(a, D_8013DE00);
            a[0x70] = 2;
            a[6]++;
        }
        break;
    case 6:
        k2 = a[0x70];
        if (k2 == 0xFF) {
            *(s16 *)(a + 0x60) = k2;
            *(s16 *)(a + 0x40) = 0x3C;
            a[6]++;
        }
        break;
    case 7:
        if (*(s16 *)(a + 0x40) != 0) {
            if (*(s16 *)(a + 0x40) == 0x3C) {
                func_800440E4(D_800E7E80, 0xE2, 0);
                func_80041768(D_1F800214, 0xE, 0);
                func_80041768(a, 0x22, 0);
                D_800BF9C6 = 0x15;
            }
            *(s16 *)(a + 0x40) -= 1;
        } else {
            if (!(D_1F80017C_0fe7 & 0xF)) {
                func_80130A2C(a, (func_8009A450() & 1) + 1);
            }
            if ((*(s16 *)(a + 0x60) -= 4) < 0xC9) {
                *(s16 *)(a + 0x60) = -2;
                func_80040D68(a, D_8013DE28);
                a[0x70] = 2;
                a[7] = 0;
                a[6]++;
            }
        }
        break;
    case 8:
        if (a[0x70] == 0xFF) {
            switch (a[7]) {
            case 0:
                *(u8 **)(a + 0x14) = func_80130A2C(a, 0);
                a[7]++;
                break;
            case 1:
                e = *(u8 **)(a + 0x14);
                if (e == NULL || e[5] != 0) {
                    *(u8 **)(a + 0x14) = NULL;
                    func_80040D68(a, D_8013DEA0);
                    a[0x70] = 2;
                    a[7]++;
                }
                break;
            case 2:
                a[5] = 5;
                break;
            }
        } else if (D_800BF9C6 == 0x15) {
            if (!(D_1F80017C_0fe7 & 0xF)) {
                func_80130A2C(a, 2);
            }
            if (*(s16 *)(a + 0x40) != 0) {
                *(s16 *)(a + 0x40) -= 1;
            } else {
                *(s16 *)(a + 0x40) = (func_8009A450() & 7) + 0x10;
                func_80130A2C(a, 1);
            }
        }
        break;
    }
    if (a[6] >= 4) {
        u16 t;

        q = D_800E8008;
        t = *(u16 *)(a + 0x42);
        if (t >= 0x37A && t < 0x44D) {
            if ((s16)t < 0x3B7) {
                func_800521F4(0, 1, 0x81, 3);
            } else if ((s16)t < 0x3E9) {
                func_800521F4(0, 0, 0xF0, 4);
            } else {
                func_800521F4(0, 0, 0xA0, 6);
            }
        }
        if (*(u16 *)(a + 0x42) >= 0x384 && *(u16 *)(a + 0x42) < 0x3E9) {
            *(s16 *)(q + 0x3A) = *(s16 *)(a + 0x4E);
            *(s16 *)(q + 0x3E) = *(s16 *)(a + 0x50);
            *(s16 *)(q + 0x42) = *(s16 *)(a + 0x52);
            y = *(s16 *)(a + 0x42);
            if (y != 0x3E8) {
                m = 0x7F;
                if (y < 0x3A3) {
                    m = 0x3F;
                }
                h = m >> 1;
                *(s16 *)(q + 0x3A) += h - (m & func_8009A450());
                *(s16 *)(q + 0x3E) += h - (m & func_8009A450());
                *(s16 *)(q + 0x42) += h - (m & func_8009A450());
            }
        }
        if (*(s16 *)(a + 0x42) == 0x366 || *(s16 *)(a + 0x42) == 0x36B) {
            func_800521F4(0, 1, 0x80, 5);
            for (i = 0; i < 3; i++) {
                func_80130AA0(0, 0x608);
            }
        }
        if (*(s16 *)(a + 0x42) < 0xBB8) {
            *(s16 *)(a + 0x42) += 1;
        }
    }
}

extern s32 D_800BF850;
extern u8 D_8013D90C[];
extern u8 D_8013D8C4[];
extern u8 D_8013D8AC[];
void f_UpdateStaticExplosionActorMode0(u8 *a) {
    switch (a[5]) {
    case 0:
        func_8007778C(a);
        if (D_1F800137 != 0) break;
        func_80042354(1, 1);
        func_80040D68(a, D_8013D90C);
        a[0x70] = 2;
        a[6] = 0;
        a[5]++;
        break;
    case 1:
        a[1] = 1;
        func_80077E7C(a);
        if (a[0x70] != 0xFF) break;
        switch (a[6]) {
        case 0:
            if (D_800BF850 & 0xF) {
                a[6] = 0;
                a[5] = 10;
            } else {
                func_80040D68(a, D_8013DFA8);
                a[6] = 2;
                a[0x70] = 2;
            }
            break;
        case 1:
            if (D_800BF8CD == 0xFF) {
                a[0x7A] = 0x18;
            } else {
                a[0x7A] = 0x10;
            }
            func_80040D68(a, D_8013D8C4);
            a[6] = 2;
            a[0x70] = 2;
            break;
        case 2:
            a[5] = 5;
            break;
        }
        break;
    case 5:
        if (func_8007778C(a) == 0) return;
        if (a[0x2B] != 3) break;
        func_80042354(1, 1);
        func_80040D68(a, D_8013D8AC);
        a[0x70] = 2;
        a[6] = 1;
        a[5] = 1;
        break;
    case 9:
        if (D_1F800137 != 0) break;
        func_80042354(1, 1);
        a[5]++;
        break;
    case 10:
        a[1] = 1;
        func_80077E7C(a);
        f_RunStaticExplosionMode0Cinematic(a);
        break;
    }
    func_80041098(a);
    func_8004190C(a);
}

extern u8 D_800BF92B;
extern u8 D_800BFA4D;
extern u8 D_8013DFB8[];
extern u8 D_8013E000[];
extern u8 D_8013E028[];
extern u8 D_8013E038[];
extern u8 D_8013E0B0[];
extern u8 D_8013E130[];
extern u8 D_8013E1B0[];
#define W(p,o) (*(s32 *)((u8 *)(p) + (o)))
void f_UpdateStaticExplosionActorMode2(u8 *a) {
    s32 s = a[5];
    switch (s) {
    case 0:
        if (func_8007778C(a) == 0) return;
        if (a[0x2B] != 3) break;
        func_80042354(1, 3);
        {
        u8 *g = (u8 *)D_800BF808_c1f7;
        if (W(g,0x48) & 7) {
            W(g,0x48) &= 0x7FFFFFFF;
            func_80040D68(a, D_8013DFB8);
            a[6] = 2;
        } else {
            func_80040D68(a, D_8013E000);
            a[6] = 0;
        }
        }
        a[0x70] = 2;
        a[5]++;
        break;
    case 1:
        a[1] = s;
        func_80077E7C(a);
        func_80041098(a);
        if (a[0x70] != 0xFF) break;
        switch (a[6]) {
        case 0:
            if (D_800BF92B == 0xFF) {
                a[0x7A] = 0x11;
                func_80040D68(a, D_8013E028);
                a[6] = s;
            } else {
                if (D_800BF92B == 0) {
                    func_80040D68(a, D_8013E038);
                } else {
                    a[0x7A] = 6;
                    func_80040D68(a, D_8013E028);
                }
                a[6] = 1;
            }
            a[0x70] = 2;
            break;
        case 1:
            a[5] = 0;
            break;
        case 2:
            {
            u8 *g = (u8 *)D_800BF808_c1f7;
            if (W(g,0x48) & 7) {
                W(g,0x48) |= 0x10;
                D_800BF9EB = 0;
                func_80040D68(a, D_8013E0B0);
            } else {
                if ((D_800BFA4D & 7) == 7) {
                    func_80040D68(a, D_8013E130);
                } else {
                    func_80040D68(a, D_8013E1B0);
                }
                a[6] = 1;
            }
            a[0x70] = 2;
            }
            break;
        }
        break;
    }
    func_8004190C(a);
}

extern u8 D_8013B3B4[];
extern u8 D_8013B7A4[];
void f_UpdateStaticExplosionQuestActor(u8 *a)
{
    u8 *g;
    u8 *st;
    u8 *tbl;

    switch (a[4]) {
    case 0:
        st = (u8 *)&D_800BF870;
        if (!((*(u16 *)(st + 0x5E6) >> st[0]) & 1)) {
            tbl = D_8013B3B4;
        } else {
            tbl = D_8013B7A4;
            a[3] = 2;
        }
        g = D_800ECF58;
        if (func_800519E0(a, 0xF, *(s32 *)(g + 0x3C), tbl) != 0) {
            break;
        }
        *(s32 *)(a + 0x3C) = *(s32 *)(g + 0x38);
        func_80040CDC(a, D_80140F7C_8010, D_800A3D18);
        *(s16 *)(a + 0x80) = 0x78;
        *(s16 *)(a + 0x82) = 0xF0;
        *(s16 *)(a + 0x84) = 0x90;
        a[0xB] = 0;
        *(s16 *)(a + 0x86) = 0x154;
        *(volatile s16 *)(a + 0x56) = 0;
        a[0] = 9;
        a[0x2B] = 0;
        a[0x29] = 0;
        *(s16 *)(a + 0x58) = 0;
        *(s16 *)(a + 0x56) = 0xE88;
        *(s16 *)(a + 0x54) = 0;
        a[0xB] = (a[0xB] & 0xC0) | 0x80;
        switch (a[3]) {
        case 0:
            if (D_800BF8CD != 0) {
                *(s32 *)(a + 0x2C) = 0x31FC0000;
                *(s32 *)(a + 0x34) = 0x40CB0000;
                if (D_800BF850 & 0xF) {
                    a[5] = 9;
                } else {
                    a[5] = 5;
                }
            } else {
                *(s32 *)(a + 0x2C) = 0x32890000;
                *(s32 *)(a + 0x34) = 0x40350000;
            }
            *(s32 *)(a + 0x30) = 0xD0300000;
            break;
        case 1:
            *(s32 *)(a + 0x2C) = 0x2CFD0000;
            *(s32 *)(a + 0x30) = 0xD0300000;
            *(s32 *)(a + 0x34) = 0x484F0000;
            break;
        case 2:
            *(s32 *)(a + 0x2C) = 0x31FC0000;
            *(s32 *)(a + 0x34) = 0x40CB0000;
            *(s32 *)(a + 0x30) = 0xD0300000;
            break;
        }
        a[0x7B] = 2;
        func_80041718(a, 2, 0);
        a[4]++;
        break;
    case 1:
        switch (a[3]) {
        case 0:
            f_UpdateStaticExplosionActorMode0(a);
            break;
        case 1:
            switch (a[5]) {
            case 0:
                if (func_8007778C(a) == 0) {
                    goto tail;
                }
                if (a[0x2B] == 3) {
                    func_80042354(1, 1);
                    func_80040D68(a, D_8013D8AC);
                    a[0x70] = 2;
                    a[6] = 0;
                    a[5]++;
                }
                break;
            case 1:
                a[1] = 1;
                func_80077E7C(a);
                if (a[0x70] == 0xFF) {
                    switch (a[6]) {
                    case 0:
                        a[0x7A] = 0x18;
                        func_80040D68(a, D_8013D8C4);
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
            func_80041098(a);
            func_8004190C(a);
            break;
        case 2:
            f_UpdateStaticExplosionActorMode2(a);
            break;
        }
    tail:
        if (a[1] != 0) {
            func_800518FC(a);
        }
        a[0x2B] = 0;
        break;
    case 2:
        break;
    case 3:
        func_8007A624(a);
        break;
    }
}

s32 f_WaitForSummitPhamMaskAndSetStage8(u8 *a)
{
    switch (a[0x78]) {
    case 0:
        if ((D_800BF850 & 0x1F00) == 0x1F00) {
            *(s16 *)(a + 0x40) = 0x1E;
            a[0x78]++;
        }
        break;
    case 1:
        if (--*(s16 *)(a + 0x40) == 0) {
            D_800BF9C6 = 8;
            return 1;
        }
        break;
    }
    return 0;
}

s32 func_8011A678(u8 *a) {
    s32 i;
    u8 *p;

    switch (a[0x78]) {
    case 0:
        H(a, 0x72) = 0;
        a[0x78]++;
    case 1:
        if (!(H(a, 0x72) & 1)) {
            for (i = 0; i < (H(a, 0x72) >> 2) + 1; i++) {
                p = func_800310F4(0x608, -0x14);
                if (p != 0) {
                    p[0x28] |= 0x80;
                }
            }
        }
        H(a, 0x72)++;
        if (H(a, 0x72) >= 0x23) {
            H(a, 0x72) = 0;
            a[0x78]++;
        }
        break;
    case 2:
        H(a, 0x72)++;
        if (H(a, 0x72) >= 0x3D) {
            return 1;
        }
        break;
    }
    return 0;
}

extern s8 D_1F800233[];
s32 func_8011A7B4(void *arg0) {
    *((s8 *)D_1F800233) = 0;
    M2C_FIELD(arg0, s16 *, 0x42) = 0;
    M2C_FIELD(arg0, u8 *, 6) = (u8) (M2C_FIELD(arg0, u8 *, 6) + 1);
    return 1;
}

extern s8 D_1F8000F2[];
extern void *D_800BF844;
s32 func_8011A7D4(s32 arg0) {
    u8 temp_v1;
    void *temp_a0;
    void *temp_v0;

    temp_v1 = M2C_FIELD(arg0, u8 *, 0x78);
    switch (temp_v1) {                              /* irregular */
    case 0:
        temp_v0 = func_8006FB0C(arg0, 0x18);
        M2C_FIELD(arg0, void **, 0x14) = temp_v0;
        D_800BF844 = temp_v0;
        temp_a0 = M2C_FIELD(arg0, void **, 0x14);
        if (temp_a0 != NULL) {
            M2C_FIELD(temp_a0, s16 *, 0x60) = 0x60;
            M2C_FIELD(temp_a0, s16 *, 0x62) = 0x30;
            M2C_FIELD(temp_a0, s8 *, 0x5E) = 1;
            M2C_FIELD(temp_a0, u8 *, 0x5F) = (u8) (M2C_FIELD(temp_a0, u8 *, 0x5F) | 1);
            M2C_FIELD(arg0, u8 *, 0x78) = (u8) (M2C_FIELD(arg0, u8 *, 0x78) + 1);
        }
        return 0;
    case 1:
        M2C_FIELD(M2C_FIELD(arg0, void **, 0x14), s16 *, 0x56) = (s16) (-(s32) *((u16 *)D_1F8000F2) & 0xFFF);
        return 1;
    default:
        return 0;
    }
}

s32 func_8011A894(s32 arg0) {
    func_8011FB18(arg0, 0xA);
    func_8011FB18(arg0, 0xB);
    func_8011FB18(arg0, 0xC);
    return 1;
}

s32 func_8011A8D8(s32 arg0) {
    s32 temp_a0;

    if (M2C_FIELD(arg0, s16 *, 0x72) == 0) {
        M2C_FIELD(arg0, s32 *, 0x14) = func_801310F8(arg0);
    } else {
        temp_a0 = M2C_FIELD(arg0, s32 *, 0x14);
        if (temp_a0 != 0) {
            M2C_FIELD(temp_a0, s8 *, 4) = 3;
        }
    }
    return 1;
}

extern u8 D_800BFB28;
s32 func_8011A930(u8 *p)
{
    if (D_800BFB28 == 0) {
        p[0x7A] = 0xD;
    } else {
        p[0x7A] = 0x10;
    }
    return 1;
}

extern u8 D_8013B984[];
extern u8 D_80141E14_7ad9[];
extern s16 D_1F8001A0_b0de;
s32 func_8012B118(u8 *p);
void func_8011CC1C(void *arg0);
void func_8011A95C(u8 *a)
{
    u8 *g;
    u8 *p;
    s16 r;
    s16 x;
    s16 z;

    switch (a[4]) {
    case 0:
        g = D_800ECF58;
        if (func_800519E0(a, 8, *(s32 *)(g + 0x64), D_8013B984) != 0) {
            break;
        }
        *(s32 *)(a + 0x3C) = *(s32 *)(g + 0x68);
        func_80077C40(a, D_80141E14_7ad9, 0);
        a[3] = 0;
        a[0] = 1;
        *(s16 *)(a + 0x80) = 0x60;
        *(s16 *)(a + 0x82) = 0xC0;
        *(s16 *)(a + 0x84) = 0x60;
        *(s16 *)(a + 0x86) = 0xC0;
        a[4]++;
        func_8004766C(a);
        func_80048894(a);
        r = D_1F8001A0_b0de;
        x = *(s16 *)(a + 0x2E);
        z = *(s16 *)(a + 0x36);
        *(s16 *)(a + 0x70) = 0xFF;
        *(s16 *)(a + 0x54) = 0;
        *(s16 *)(a + 0x58) = 0;
        a[0xBE] = 0;
        a[0x2B] = 0;
        a[0x29] = 0;
        a[0x5F] = 0;
        a[0xBF] = 0;
        *(s16 *)(a + 0x44) = 0;
        *(s16 *)(a + 0x40) = 1;
        *(s16 *)(a + 0x68) = 0;
        *(s16 *)(a + 0x72) = -1;
        *(s16 *)(a + 0x56) = r;
        *(s16 *)(a + 0x6C) = r;
        *(s16 *)(a + 0x62) = x;
        *(s16 *)(a + 0x64) = z;
        break;
    case 1:
        func_8007778C(a);
        *(s16 *)(a + 0x7C) = func_8012B118(a);
        if (a[0x2B] != 0) {
            if (a[0x2B] == 10) {
                p = func_8003116C(0x602, a + 0x2C, -0x32);
                if (p != NULL) {
                    *(u8 **)(p + 0x10) = a;
                }
            }
            a[0x2B]--;
        } else {
            if (D_800BF809 != 0 || D_1F800137 != 0) {
                break;
            }
            *(s16 *)(a + 0x6A) = func_80076D68(a);
            switch (a[5]) {
            case 0:
                func_8011ACC4(a);
                break;
            case 1:
                func_8011AE5C(a);
                break;
            case 2:
                func_8011B210(a);
                break;
            case 3:
                func_8011B3E8(a);
                break;
            }
        }
        a[0x29] = 0;
        a[0x5F] = 0;
        if (a[1] != 0) {
            func_800518FC(a);
        }
        break;
    case 2:
        func_8007778C(a);
        *(s16 *)(a + 0x7C) = func_8012B118(a);
        switch (a[5]) {
        case 0:
        case 5:
            if (D_800BF809 == 0 && D_1F800137 == 0) {
                func_80076D68(a);
                func_8011C2E4(a);
            }
            break;
        case 1:
            func_80076D68(a);
            func_8011CC1C(a);
            break;
        case 11:
            if (func_80080750(a, 0, 0) != 0) {
                a[4] = 3;
                return;
            }
            a[5] = 2;
        case 2:
        case 8:
            func_8011C790(a);
            break;
        }
        a[0x29] = 0;
        a[0x5F] = 0;
        a[0x2B] = 0;
        if (a[1] != 0) {
            func_800518FC(a);
        }
        break;
    case 3:
        if (a[0x1B] & 0x40) {
            a[0x1B] &= 0xBF;
            break;
        }
        func_8007A624(a);
        break;
    }
}

extern s32 func_8011BFA4();
extern s32 func_8011BB94();
void func_8011ACC4(u8 *a) {
    s32 r;
    if (S_c10a(a, 0x68) == 0) {
        if ((s16)func_8011BCB0(a)) {
            S_c10a(a, 0x66) = 0;
            a[5] = 1;
            a[6] = 0;
            return;
        }
        if (func_8011C1D4(a, 0)) {
            return;
        }
    }
    func_8011BFA4(a, 0);
    switch (a[6]) {
    case 0:
        if (--S_c10a(a, 0x40) == 0) {
            r = func_8009A450();
            S_c10a(a, 0x40) = (r & 0x3F) + 0x1E;
            if (!(r & 3)) {
                a[6] = 2;
                S_c10a(a, 0x72) = 0;
            } else if (r & 4) {
                func_80077CFC(a, D_80141E14_7ad9, 0x1E, 2);
                a[6]++;
            }
        }
        break;
    case 1:
        if (--S_c10a(a, 0x40) == 0) {
            func_80077CFC(a, D_80141E14_7ad9, 0, 4);
            S_c10a(a, 0x40) = 0x3C;
            a[6] = 0;
        }
        break;
    case 2:
        if ((s16)func_8011BB94(a)) {
            S_c10a(a, 0x40) = 0x3C;
            a[6] = 0;
            a[0xBE] ^= 1;
        }
        break;
    }
}

void func_8011AE5C(u8 *a) {
    s32 f;
    s32 r;
    if (H(a, 0x66) != 1 && H(a, 0x68) == 0) {
        f = func_8011BCB0(a);
        if ((s16)f == 0) {
            if (H(a, 0x66) == 0) {
                func_80077CFC(a, D_80141E14_7ad9, 0, 4);
                H(a, 0x42) = 3;
                a[6] = 7;
            }
        } else {
            if (f & 0x80) {
                a[5] = 2;
                a[6] = 0;
                return;
            }
            if (f & 2) {
                a[5] = 3;
                a[6] = 0;
                return;
            }
            if (func_8011C1D4(a, 0)) {
                return;
            }
        }
    }
    switch (a[6]) {
    case 0:
        if (func_8011CB08(a)) {
            H(a, 0x72) = 0;
            a[6]++;
        } else {
            a[6] = 2;
            H(a, 0x40) = 1;
        }
        break;
    case 1:
        func_8011BFA4(a, 0);
        if ((s16)func_8011BB94(a)) {
            H(a, 0x40) = 1;
            a[0xBE] ^= 1;
            a[6]++;
        }
        break;
    case 2:
        func_8011BFA4(a, 0);
        if (--H(a, 0x40) == 0) {
            if (H(a, 0x66) == 1) {
                if (--H(a, 0x42) == 0) {
                    H(a, 0x66) = 2;
                }
            }
            r = func_8009A450() & 0xF;
            if (r < 10) {
                H(a, 0x68) = 1;
                a[0xBF] = 0;
                a[6] = 4;
                a[7] = 0;
                U(a, 0x74) = U(a, 0x2E);
                U(a, 0x76) = U(a, 0x32);
                U(a, 0x78) = U(a, 0x36);
                break;
            }
            if (r < 13) {
                func_80077CFC(a, D_80141E14_7ad9, 0x1E, 2);
                a[6]++;
            }
            H(a, 0x40) = 0x1E;
        }
        break;
    case 3:
        func_8011BFA4(a, 0);
        if (--H(a, 0x40) == 0) {
            func_80077CFC(a, D_80141E14_7ad9, 0, 4);
            if (H(a, 0x66) == 0) {
                a[6] = 0;
            } else {
                a[6] = 7;
            }
        }
        break;
    case 4:
        if (func_8011BE44(a)) {
            H(a, 0x68) = 0;
            func_80077CFC(a, D_80141E14_7ad9, 0, 4);
            H(a, 0x40) = 0x1E;
            a[6]++;
        }
        break;
    case 5:
        if (H(a, 0x2E) == H(a, 0x74) && H(a, 0x36) == H(a, 0x78)) {
            if (H(a, 0x66) != 0) {
                H(a, 0x40) = 1;
                a[5] = 0;
                a[6] = 0;
            } else {
                H(a, 0x42) = 3;
                a[6] = 7;
            }
            break;
        }
        a[6]++;
    case 6:
        func_8011BFA4(a, 0);
        if (--H(a, 0x40) == 0) {
            if (H(a, 0x66) == 0) {
                a[6] = 0;
            } else {
                a[6] = 7;
            }
        }
        break;
    case 7:
        func_8011BFA4(a, 0);
        if (func_8011CAA0(a)) {
            if (H(a, 0x66) == 0) {
                H(a, 0x66) = 1;
                a[6] = 1;
                H(a, 0x72) = 0;
            } else {
                H(a, 0x40) = 1;
                a[5] = 0;
                a[6] = 0;
            }
        } else {
            if (H(a, 0x66) == 0) {
                H(a, 0x66) = 1;
            }
            a[6] = 2;
            H(a, 0x40) = 1;
        }
        break;
    }
}

void func_8011B210(u8 *a) {
    s32 f;
    s32 st;
    s32 k;
    func_8011BFA4(a, 0);
    f = func_8011BCB0(a);
    if (S_c10a(a, 0x68) == 0) {
        if ((s16)f < 2) {
            func_80077CFC(a, D_80141E14_7ad9, 0, 4);
            S_c10a(a, 0x66) = 0;
            a[5] = 1;
            a[6] = 0;
            return;
        }
        if (func_8011C1D4(a, 1)) {
            return;
        }
    }
    func_8011B9EC(a, 0);
    st = a[6];
    switch (st) {
    case 0:
        if (func_8011CB08(a)) {
            S_c10a(a, 0x72) = 0;
            a[6]++;
        } else {
            a[6] = 2;
            S_c10a(a, 0x40) = 1;
        }
        break;
    case 1:
        if ((s16)func_8011BB94(a)) {
            S_c10a(a, 0x40) = st;
            a[0xBE] ^= 1;
            a[6]++;
        }
        break;
    case 2:
        if (--S_c10a(a, 0x40) == 0) {
            k = 10;
            if (!(f & 1)) {
                k = 0;
                if (f & 2) {
                    k = 14;
                }
            }
            if ((func_8009A450() & 0xF) < k) {
                a[5] = 3;
                a[6] = 0;
                return;
            }
            S_c10a(a, 0x40) = 0x3C;
            a[6]++;
        }
        break;
    case 3:
        if (--S_c10a(a, 0x40) == 0) {
            a[6] = 0;
        }
        break;
    }
}

extern u16 D_1F800160_3621;
void func_8011B3E8(u8 *a) {
    s32 f;
    s16 d;
    s16 dx;
    s16 dz;
    s32 n;
    if (func_8011C1D4(a, 2)) {
        return;
    }
    switch (a[6]) {
    case 0:
        a[0xBF] = 0;
        f = func_8011BCB0(a);
        if (!(f & 2)) {
            return;
        }
        if (H(a, 0x6E) >= 0) {
            d = U(a, 0x6E);
        } else {
            d = -U(a, 0x6E);
        }
        if (d < 0x79) {
            func_8011B9EC(a, 2);
            H(a, 0x40) = 0x1E;
            a[6]++;
        } else {
            if (d < 0x141) {
                func_8011CB9C(a, 0x500, -0x2000, 0x180);
            } else if (f & 0x81) {
                func_8011CB9C(a, 0x780, -0x2800, 0x180);
            } else {
                func_8011CB9C(a, 0, -0x2800, 0x180);
            }
            a[6] = 3;
        }
        a[7] = 0;
        dx = D_1F800160_3621 - U(a, 0x2E);
        dz = D_1F800164_7d8c - U(a, 0x36);
        n = dx * dx + d * d + dz * dz;
        if (n <= 0x27100) {
            H(a, 0x42) = 3;
            H(a, 0x7A) = 0x2F;
        } else if (n <= 0x77A10) {
            H(a, 0x42) = 2;
            H(a, 0x7A) = 0x2B;
        } else {
            H(a, 0x42) = 1;
            H(a, 0x7A) = 0x27;
        }
        break;
    case 1:
        func_8011BFA4(a, 0);
        switch (a[7]) {
        case 0:
            if (H(a, 0x6A) == 1) {
                a[7] = 1;
            }
            break;
        case 1:
            func_8011B9EC(a, 3);
            if (--H(a, 0x40) == 0) {
                a[7]++;
            }
            break;
        case 2:
            if (H(a, 0x72) != -1) {
                goto bb94;
            }
            func_8011B9EC(a, 4);
            a[7] = 0;
            a[6]++;
            break;
        }
        if (H(a, 0x72) == -1) {
            goto cb08;
        }
        goto bb94;
    case 2:
        func_8011BFA4(a, 0);
        if (a[7] != 0) {
            return;
        }
        if (H(a, 0x6A) != 1) {
            return;
        }
        func_8011B9EC(a, -1);
        if (--H(a, 0x42) == 0) {
            func_8011B9EC(a, 0);
            a[5] = 2;
            a[6] = 3;
            a[3] = 0;
            H(a, 0x40) = 0x3C;
            return;
        }
        func_8011B9EC(a, 2);
        if (H(a, 0x7A) != 0x2F) {
            H(a, 0x40) = 0x10;
        } else {
            H(a, 0x40) = 8;
        }
        a[6] = 1;
        a[7] = 0;
        break;
    case 3:
        if (a[0xBF] != 0) {
            func_8011CCBC(a);
            if (func_8011BFA4(a, 0)) {
                H(a, 0x44) = 0;
                a[0xBF] = 0;
            }
        }
        switch (a[7]) {
        case 0:
            if (H(a, 0x6A) == 1) {
                func_8011B9EC(a, 5);
                a[7]++;
            }
            break;
        case 1:
            if (H(a, 0x6A) == 1) {
                a[7] = 2;
            }
            break;
        case 2:
            func_8011B9EC(a, 6);
            if (a[0xBF] != 1) {
                if (H(a, 0x72) != -1) {
                    goto bb94;
                }
                func_8011B9EC(a, 7);
                a[7] = 0;
                a[6]++;
            }
            break;
        case 3:
            func_8011B9EC(a, 6);
            if (--H(a, 0x40) == 0) {
                a[7] = 2;
            }
            break;
        }
        if (H(a, 0x72) != -1) {
            goto bb94;
        }
    cb08:
        if (func_8011CB08(a)) {
            H(a, 0x72) = 0;
        }
        return;
    bb94:
        if ((s16)func_8011BB94(a)) {
            a[0xBE] ^= 1;
        }
        return;
    case 4:
        switch (a[7]) {
        case 0:
            func_8004766C(a);
            func_8004954C(a, H(a, 0x80), 0);
            if (H(a, 0x6A) != 1) {
                return;
            }
            func_8011B9EC(a, -1);
            if (--H(a, 0x42) == 0) {
                if (a[0xBF] == 0) {
                    goto final;
                }
                func_8011B9EC(a, 1);
                a[7]++;
                return;
            }
            func_8011B9EC(a, 5);
            if (H(a, 0x7A) != 0x2F) {
                H(a, 0x40) = 0x10;
            } else {
                H(a, 0x40) = 8;
            }
            if (a[0xBF] != 0) {
                a[6] = 3;
                a[7] = 3;
                return;
            }
            a[6] = 1;
            a[7] = 0;
            return;
        case 1:
            if (a[0xBF] == 0) {
                goto final;
            }
            func_8011CCBC(a);
            if (a[0x29] != 0 || func_8011BFA4(a, 0)) {
                H(a, 0x44) = 0;
                a[0xBF] = 0;
            }
            if (a[0xBF] == 0) {
            final:
                func_8011B9EC(a, 0);
                a[5] = 2;
                a[6] = 3;
                a[3] = 0;
                H(a, 0x40) = 0x3C;
            } else {
                func_8011B9EC(a, 1);
            }
            return;
        }
        break;
    }
}

extern u8 D_8013E1D0[];
s32 func_8011B9EC(u8 *a, s32 n) {
    s32 ang;
    if (S_c10a(a, 0x7C) == 0) {
        return 0;
    }
    if (a[3] == 0) {
        u8 *g = D_800E7E80;
        s16 dx = U(g, 0x2E) - U(a, 0x2E);
        s16 dz = U(g, 0x36) - U(a, 0x36);
        s16 dy = U(g, 0x32) - U(a, 0x32);
        ang = func_80085690(dy, (s16)func_80084080(dx * dx + dz * dz));
    } else {
        ang = ((s16)(S_c10a(a, 0x70) % 5) << 9) - 0x400;
    }
    if (n == -1) {
        func_8011632C(a, (s16)ang, S_c10a(a, 0x7A));
        return 0;
    }
    ang = (ang + 0x500) & 0xFFF;
    ang >>= 9;
    ang += n * 5;
    if (S_c10a(a, 0x70) == ang) {
        return 0;
    }
    S_c10a(a, 0x70) = ang;
    func_80077CFC(a, D_80141E14_7ad9, D_8013E1D0[(s16)ang], 8);
    S_c10a(W(a, 0xC4), 0x38) = 0x1000;
    S_c10a(W(a, 0xC4), 0x3A) = 0x1000;
    S_c10a(W(a, 0xC4), 0x3C) = 0x1000;
    return 1;
}

#define UH(p, o) (*(u16 *)((u8 *)(p) + (o)))
s32 func_8011BB94(u8 *a)
{
    switch (H(a, 0x72)) {
    case 0:
        func_80077768(H(a, 0x6C), H(a, 0x56), 1);
        if (a[0xBE] != 0) {
            H(a, 0x4E) = -0x100;
            H(a, 0x6C) = UH(a, 0x56) - 0x800;
        } else {
            H(a, 0x4E) = 0x100;
            H(a, 0x6C) = UH(a, 0x56) + 0x800;
        }
        H(a, 0x68) = 1;
        UH(a, 0x72)++;
    case 1:
        UH(a, 0x56) += UH(a, 0x4E);
        if (a[0xBE] != 0) {
            if (H(a, 0x6C) >= H(a, 0x56)) {
                H(a, 0x56) = H(a, 0x6C);
                H(a, 0x72) = -1;
                H(a, 0x68) = 0;
                H(a, 0x58) = 0x1000 - UH(a, 0x58);
                return 1;
            }
        } else {
            if (H(a, 0x56) >= H(a, 0x6C)) {
                H(a, 0x56) = H(a, 0x6C);
                H(a, 0x72) = -1;
                H(a, 0x68) = 0;
                H(a, 0x58) = 0x1000 - UH(a, 0x58);
                return 1;
            }
        }
        break;
    }
    return 0;
}

extern s16 D_800E7FFE;
s32 func_8011BCB0(u8 *a) {
    s32 d;
    s32 r;
    s32 dy;
    s32 z;
    if (D_800E7FFE & 0x8200) {
        return 0;
    }
    switch (a[0x2A]) {
    case 1:
    case 2:
    case 3:
        if (D_1F800207_9c67 >= 4) {
            return 0;
        }
        z = D_1F800164_d75f;
        if (z <= 0x1900) {
            return 0;
        }
        if (z >= 0x3D54) {
            return 0;
        }
        break;
    case 6:
    case 8:
        if (D_1F800207_9c67 != a[0x2A]) {
            return 0;
        }
        if (D_1F800164_d75f <= 0x1A00) {
            return 0;
        }
        break;
    default:
        return 0;
    }
    r = (s16)(D_1F800160_3621 - U(a, 0x2E)) * (s16)(D_1F800160_3621 - U(a, 0x2E));
    d = r + (s16)((u16)D_1F800164_d75f - U(a, 0x36)) * (s16)((u16)D_1F800164_d75f - U(a, 0x36));
    if (d > 0x225510) {
        return 0;
    }
    if (d > 0xF4240) {
        return 1;
    }
    if (d > 0xE1000) {
        return 0x80;
    }
    r = 2;
    if (d > 0x51000) {
        r = 3;
    }
    dy = D_1F800162_b816 - U(a, 0x32);
    S_c10a(a, 0x6E) = dy;
    if ((u16)(dy + 0x240) >= 0x3C1) {
        return 0x80;
    }
    __asm__("" : : "r"(dy));
    return r;
}

extern s32 func_8011CCBC();
s32 func_8011BE44(u8 *a) {
    s32 c = a[7];
    s32 v;
    switch (c) {
    case 0:
        func_80077CFC(a, D_80141E14_7ad9, 6, 6);
        goto inc;
    case 1:
        func_8011BFA4(a, 0);
        v = H(a, 0x6A);
        if (v == c) {
            a[0xBF] = v;
            H(a, 0x44) = func_8009A450() & 0x780;
            if (H(a, 0x44) < 0x280) {
                H(a, 0x44) = 0x280;
            }
            if (a[0xBE] != 0) {
                H(a, 0x44) = -H(a, 0x44);
            }
            if (func_8009A450() & 1) {
                H(a, 0x4A) = -0x2800;
            } else {
                H(a, 0x4A) = -0x2000;
            }
            H(a, 0x50) = 0x180;
        inc:
            a[7]++;
        }
        break;
    case 2:
        if (func_8011CCBC(a) != 0) {
            a[7]++;
        }
    case 3:
        if (func_8011BFA4(a, 0) != 0) {
            a[0xBF] = 0;
            H(a, 0x44) = 0;
            return 1;
        }
        break;
    default:
        goto ret;
    }
ret:
    return 0;
}

extern s16 D_1F8001A2_3da0;
extern u16 D_1F8001A6;
#define UH(p,o) (*(u16 *)((u8 *)(p) + (o)))
#define W(p,o) (*(s32 *)((u8 *)(p) + (o)))
s32 func_8011BFA4(u8 *a, s32 f) {
    s32 r = 0;
    if (H(a,0x7C) != 0) {
        W(a,0x2C) += H(a,0x44) * H(a,0x48);
        W(a,0x34) += H(a,0x44) * H(a,0x4C);
        if (a[0xBF] != 0) {
            H(a,0x32) += H(a,0x4A) >> 8;
        } else {
            H(a,0x32) += 8;
        }
        func_8004766C(a);
        func_8004954C(a, H(a,0x80), 0);
        if (a[0xBF] == 1) {
            if ((a[0x29] & 0x80) || func_800493E8(a, 0, (s16)-UH(a,0x84)) != 0) {
                H(a,0x4A) = 0;
                a[0xBF]++;
            }
        } else {
            r = func_80049250(a, 0, H(a,0x84));
            if (a[0x29] == 1) {
                r++;
            } else if (r == 2 && ((D_1F8001A6 >> 8) & 0xF) == 7) {
                a[4] = 3;
                return 0;
            }
        }
        if (r != 0) {
            func_80049674(a);
            H(a,0x44) = 0;
            H(a,0x4A) = 0x100;
        } else {
            func_80049760(a);
        }
        if (H(a,0x72) == -1) {
            if (f == 0) {
                H(a,0x58) = D_1F8001A2_3da0 >> 2;
            }
            if (a[0xBE] != 0) {
                H(a,0x56) = (D_1F8001A0 + 0x800) & 0xFFF;
                if (f == 0) {
                    H(a,0x58) = 0x1000 - UH(a,0x58);
                }
            } else {
                H(a,0x56) = D_1F8001A0;
            }
            H(a,0x60) = D_1F8001A0;
            H(a,0x6C) = H(a,0x56);
        }
    }
    return r;
}

s32 func_8011C1D4(u8 *a, s32 m) {
    s32 one;
    s32 v;
    s32 n;
    if (S_c10a(a, 0x7C) == 0) goto fail;
    one = 1;
    if (a[0xBF] == 0) goto ok;
fail:
    return 0;
ok:
    if (a[0x29] == one) {
        goto fail;
    }
    U(a, 0x32) += 8;
    func_8004766C(a);
    if (func_80049250(a, 0, S_c10a(a, 0x84)) == one) {
        goto fail;
    }
    a[0xBF] = 2;
    S_c10a(a, 0x50) = 0x180;
    if (m == 0) {
        __asm__("" : "+r"(one));
        a[5] = 1;
        S_c10a(a, 0x66) = 0;
        S_c10a(a, 0x68) = one;
        a[6] = 4;
        a[7] = 2;
    } else if (m == one) {
        a[5] = 3;
        a[6] = 4;
        a[7] = one;
    } else {
        if (a[6] == one) {
            a[6] = 3;
        } else if (a[6] == 2) {
            a[6] = 4;
        } else {
            goto fail;
        }
        a[7] = 0;
    }
    return 1;
}

void func_8011C2E4(u8 *a) {
    s32 ang;
    s32 k;
    switch (a[6]) {
    case 0:
        if (!(a[0x1B] & 0x40)) {
            func_800331D8(a, W(a, 0xC0), -0x64, 0);
            a[0x1B] |= 0x40;
        }
        func_80051B04(W(a, 0xC0), 0x19, 8);
        func_80077C40(a, D_80141E14_7ad9, 0x1B);
        func_8004766C(a);
        func_80049760(a);
        if (H(a, 0x72) != -1) {
            H(a, 0x72) = -1;
            if (a[0xBE] != 0) {
                H(a, 0x56) = (D_1F8001A0 + 0x800) & 0xFFF;
            } else {
                H(a, 0x56) = D_1F8001A0;
            }
        }
        a[0xBF] = 1;
        ang = *(s16 *)&D_1F8001A0;
        k = a[0x2B];
        H(a, 0x4A) = -0x2000;
        H(a, 0x50) = 0x300;
        if (func_80077768(k << 4, ang, 1)) {
            H(a, 0x44) = 0x900;
        } else {
            H(a, 0x44) = -0x900;
        }
        if (func_80077768(a[0x2B] << 4, H(a, 0x56), 1)) {
            H(a, 0x52) = -0x100;
        } else {
            H(a, 0x52) = 0x100;
        }
        H(a, 0x40) = 3;
        a[0x2B] = 0;
        a[3] = 0;
        func_80077E20(a, 0xF0, 0x50, 0x50);
        a[6]++;
        break;
    case 1:
        U(a, 0x58) -= U(a, 0x52);
        if (a[0xBF] != 0) {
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
                break;
            }
        }
        if (func_8011BFA4(a, 1)) {
            if (--H(a, 0x40) == 0) {
                a[0xBF] = 0;
                if (H(a, 0x52) > 0) {
                    H(a, 0x40) = U(a, 0x58) & 0xFFF;
                    H(a, 0x42) = U(a, 0x52);
                } else {
                    H(a, 0x40) = 0x1000 - (U(a, 0x58) & 0xFFF);
                    H(a, 0x42) = -U(a, 0x52);
                }
                a[6]++;
            } else {
                a[0xBF] = 1;
                H(a, 0x4A) = -0x1800;
            }
        }
        break;
    case 2:
        func_8011BFA4(a, 1);
        U(a, 0x58) -= U(a, 0x52);
        H(a, 0x40) -= H(a, 0x42);
        if (H(a, 0x40) <= 0) {
            H(a, 0x40) = 0x64;
            H(a, 0x44) = 0;
            H(a, 0x58) = 0;
            H(a, 0x42) = 10;
            a[7] = 0;
            a[6]++;
        }
        break;
    case 3:
        if (--H(a, 0x40) == 0) {
            a[0] = 1;
            a[4] = 1;
            if ((s16)func_8011BCB0(a)) {
                a[5] = 0;
                a[6] = 0;
            } else {
                H(a, 0x66) = 0;
                a[5] = 1;
                a[6] = 0;
            }
            H(a, 0x70) = 0xFF;
            H(a, 0x72) = -1;
            a[7] = 0;
            a[0xD] = 0;
            H(a, 0x68) = 0;
            a[0xBF] = 0;
            H(a, 0x40) = 1;
            a[0x1B] &= 0xBF;
            func_80051B04(W(a, 0xC0), 0x19, 0);
            func_80077C40(a, D_80141E14_7ad9, 0);
            H(W(a, 0xC4), 0x38) = 0x1000;
            H(W(a, 0xC4), 0x3A) = 0x1000;
            H(W(a, 0xC4), 0x3C) = 0x1000;
            break;
        }
        func_8004766C(a);
        switch (a[7]) {
        case 0:
            if (!func_8011BFA4(a, 1)) {
                if (--H(a, 0x42) <= 0) {
                    a[0xBF] = 2;
                    H(a, 0x4A) = 0x800;
                    a[7]++;
                }
            } else {
                H(a, 0x42) = 10;
            }
            break;
        case 1:
            H(a, 0x4A) += 0x100;
            if (H(a, 0x4A) >= 0x2000) {
                H(a, 0x4A) = 0x2000;
            }
            if (func_8011BFA4(a, 1)) {
                a[0xBF] = 0;
                H(a, 0x42) = 10;
                a[7] = 0;
            }
            break;
        }
        break;
    }
}

#define H(p,o) (*(s16 *)((u8 *)(p) + (o)))
#define W(p,o) (*(s32 *)((u8 *)(p) + (o)))
void func_8011C790(u8 *a) {
    switch (a[6]) {
    case 0:
        a[0x1B] &= 0xBF;
        func_80051B04(*(s32 *)(a + 0xC0), 0x19, 8);
        func_80077C40(a, D_80141E14_7ad9, 0x1D);
        if (func_80077768(a[0x2B] << 4, H(a,0x56), 0) != 0) {
            H(a,0x48) = -func_80083F50(H(a,0x56)) >> 4;
            H(a,0x4C) = func_80083E80(H(a,0x56)) >> 4;
        } else {
            H(a,0x48) = func_80083F50(H(a,0x56)) >> 4;
            H(a,0x4C) = -func_80083E80(H(a,0x56)) >> 4;
        }
        H(a,0x4A) = -0x200;
        H(a,0x44) = 0x1000;
        if (a[5] == 8) {
            func_80077E20(a, 0xF0, 0x50, 0x50);
        }
        a[6]++;
        break;
    case 1:
        W(a,0x2C) += H(a,0x48) * H(a,0x44);
        W(a,0x34) += H(a,0x4C) * H(a,0x44);
        W(a,0x30) += H(a,0x4A) * H(a,0x44);
        H(a,0x58) += 0x180;
        func_8004766C(a);
        if (func_800495DC(a, 0x5A, 0x5A) != 0) {
            if (a[1] != 0) {
                func_80074590(0x1B, 0, 0);
                func_800315D4(a + 0x2C);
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

extern void func_8011A95C();
void func_8011C988(u8 *a) {
    W(a, 0x1C) = (s32)func_8011A95C;
    a[2] = 0x2D;
    a[4] = 1;
    a[5] = 3;
    a[6] = 4;
    a[0xBF] = 2;
    S_c10a(a, 0x50) = 0x180;
    S_c10a(a, 0x42) = 3;
    a[7] = 0;
    S_c10a(a, 0x44) = 0;
    S_c10a(a, 0x4A) = 0;
    S_c10a(a, 0x7A) = 0x2F;
    func_800518FC();
    func_8011B9EC(a, 7);
    a[3] = 1;
    a[0] = 1;
    S_c10a(a, 0x80) = 0x60;
    S_c10a(a, 0x82) = 0xC0;
    S_c10a(a, 0x84) = 0x60;
    S_c10a(a, 0x86) = 0xC0;
    U(a, 0x6C) = U(a, 0x56);
    if (a[0xBE] != 0) {
        U(a, 0x60) = U(a, 0x56) + 0x800;
    } else {
        U(a, 0x60) = U(a, 0x56);
    }
    a[0x2B] = 0;
    a[0x29] = 0;
    a[0x5F] = 0;
    S_c10a(a, 0x68) = 0;
    S_c10a(a, 0x72) = -1;
    U(a, 0x62) = U(a, 0x2E);
    U(a, 0x64) = U(a, 0x36);
    if (a[1] != 0) {
        func_80074590(0x8C, 0, 0);
    }
}

s32 func_8011CAA0(void *arg0) {
    return func_80077768((s16) (func_80085690((s16) (M2C_FIELD(arg0, u16 *, 0x64) - M2C_FIELD(arg0, u16 *, 0x36)), (s16) (M2C_FIELD(arg0, u16 *, 0x62) - M2C_FIELD(arg0, u16 *, 0x2E))) * -1), M2C_FIELD(arg0, s16 *, 0x56), 0) != 0;
}

extern s8 D_1F800164[];
extern s8 D_1F800164[];
extern s8 D_1F800160[];
s32 func_8011CB08(u8 *a) {
    s16 dz, dx;

    if (!(D_800E7FFE & 0x8200) && !a[3]) {
        dx = *(u16 *)D_1F800160 - M2C_FIELD(a, u16 *, 0x2E);
        dz = *(u16 *)D_1F800164 - M2C_FIELD(a, u16 *, 0x36);
        return func_80077768((s16)-func_80085690(dz, dx), M2C_FIELD(a, s16 *, 0x56), 0) != 0;
    }
    return 0;
}

void func_8011CB9C(u8 *a, s16 x, s16 y, s16 z)
{
    func_80077CFC(a, D_80141E14_7ad9, 6, 6);
    a[0xBF] = 1;
    if (a[0xBE] != 0) {
        *(s16 *)(a + 0x44) = -x;
    } else {
        *(s16 *)(a + 0x44) = x;
    }
    *(s16 *)(a + 0x4A) = y;
    *(s16 *)(a + 0x50) = z;
}

extern M2C_UNK D_80141E14;
void func_8011CC1C(void *arg0) {
    if (M2C_FIELD(arg0, u8 *, 6) == 0) {
        M2C_FIELD(arg0, u8 *, 0x1B) = (u8) (M2C_FIELD(arg0, u8 *, 0x1B) & 0xBF);
        func_80051B04(M2C_FIELD(arg0, s32 *, 0xC0), 0x19, 8);
        func_80077C40(arg0, &D_80141E14, 0x1C);
        M2C_FIELD(M2C_FIELD(arg0, void **, 0xC4), s16 *, 0x38) = 0x1000;
        M2C_FIELD(M2C_FIELD(arg0, void **, 0xC4), s16 *, 0x3A) = 0x1000;
        M2C_FIELD(M2C_FIELD(arg0, void **, 0xC4), s16 *, 0x3C) = 0x1000;
        func_80026100(4);
        M2C_FIELD(arg0, s16 *, 0x84) = 0x32;
        M2C_FIELD(arg0, s16 *, 0x86) = 0x92;
        M2C_FIELD(arg0, u8 *, 6) = (u8) (M2C_FIELD(arg0, u8 *, 6) + 1);
    }
}

s32 func_8011CCBC(u8 *p)
{
    switch (p[0xBF]) {
    case 1:
        if (*(s16 *)(p + 0x4A) >= 0) {
            p[0xBF] = 2;
        }
    case 2:
        *(s16 *)(p + 0x4A) += *(s16 *)(p + 0x50);
        if (*(s16 *)(p + 0x4A) > 0x2800) {
            *(s16 *)(p + 0x4A) = 0x2800;
            return 1;
        }
    default:
        return 0;
    }
}

typedef struct {
    s16 x, y, z;
} PhamPos;
typedef u8 *PhamPtr;
#define HU(p, o) (*(u16 *)((u8 *)(p) + (o)))
extern u8 D_8013E1F8[];
extern s32 D_800BF808_4426[];
extern u8 D_80142108[];
extern u8 D_8013BA3C[];
extern s16 D_8013E240[];
extern u8 *func_800310F4();
extern s32 func_8003116C();
extern s32 func_80083E80(s32);
extern s32 func_80083F50(s32);
static inline PhamPtr PhamSpawn(s32 id, u8 *pos, s32 z)
{
    if (pos == 0) {
        return func_800310F4(id, z);
    }
    return (u8 *)func_8003116C(id, pos, z);
}
static inline void PhamJump(u8 *a, s32 base, s32 mask)
{
    s32 r;

    r = base - (func_8009A450() & mask);
    func_80074590(0x8A, 0, -0x14);
    func_80077C40(a, D_80142108, 3);
    H(a, 0x4A) = r;
    H(a, 0x50) = 0x380;
    a[7] = 0;
}
static inline s32 PhamFall(u8 *a)
{
    s32 v = H(a, 0x4A);

    if (v != 0) {
        W(a, 0x30) += v << 8;
        H(a, 0x4A) += H(a, 0x50);
        if (H(a, 0x4A) == 0) {
            H(a, 0x4A)++;
        }
        switch (a[7]) {
        case 0:
            if (H(a, 0x4A) >= 0) {
                H(a, 0x50) /= 4;
                a[7]++;
            }
            break;
        case 1:
            if (H(a, 0x32) >= -0x2FEE) {
                H(a, 0x50) = 0;
                H(a, 0x4A) = 0;
                W(a, 0x30) = 0xD0120000;
                return 1;
            }
            break;
        }
    }
    return 0;
}
static inline void PhamLoad(u8 *a)
{
    u8 *e = D_800ECF58;

    if (func_800519E0(a, 5, W(e, 0x78), D_8013BA3C) == 0) {
        W(a, 0x3C) = W(e, 0x80);
    }
}
static inline void PhamTurn(u8 *a)
{
    s32 t;
    u8 v;

    a[0xBE] = v = 1 - a[0xBE];
    t = 0x281;
    if (v == 0) {
        t = 0xA81;
    }
    H(a, 0x56) = t;
}
static inline void PhamWobble(u8 *a)
{
    if (!(D_1F80017C_0fe7 & 3)) {
        H(a, 0x56) += (func_8009A450() & 0x1FF) - 0x100;
    }
}
void f_UpdateKujaraPhamArrivalBehavior(u8 *a)
{
    s32 r;
    s32 flip;
    s32 n;
    u8 *g;
    u8 *e;

    func_8007778C(a);
    switch (a[5]) {
    case 0:
        if (D_800BF9C6 == 7) {
            r = a[3] * 8;
            n = func_8009A450();
            e = D_8013E1F8 + r;
            r = (n & 0x1FF) + 0x800;
            func_80040D68(a, e);
            H(a, 0x66) = 2;
            H(a, 0x64) = r;
            H(a, 0x68) = 0;
            H(a, 0x6A) = 0x89;
            a[6] = 0;
            a[5]++;
        }
        break;
    case 1:
        if (func_80043108(a) != 0) {
            D_800BF808_4426[0x12] |= 1 << (a[3] + 4);
            a[5]++;
        }
        break;
    case 2:
        PhamWobble(a);
        if (D_800BF9C6 == 8) {
            H(a, 0x40) = a[3] * 2 + (func_8009A450() & 7);
            a[6] = 0;
            a[5]++;
        }
        break;
    case 3:
        switch (a[6]) {
        case 0:
            PhamWobble(a);
            if (H(a, 0x40) != 0) {
                H(a, 0x40)--;
                break;
            }
            PhamJump(a, -0x2000, 0x3FF);
            n = (func_8009A450() & 1) + 1;
            while (--n != -1) {
                u8 *p = PhamSpawn(0x603, a + 0x2C, -0x14);

                if (p != 0) {
                    p[0x28] |= 0x80;
                }
            }
            {
                u8 *p = PhamSpawn(0x605, a + 0x2C, -0x14);

                if (p != 0) {
                    p[0x28] |= 0x80;
                }
            }
            a[6]++;
            break;
        case 1:
            if (PhamFall(a)) {
                func_80077C40(a, D_80142108, 1);
                H(a, 0x48) = func_80083F50(0xA81);
                H(a, 0x4C) = -func_80083E80(0xA81);
                {
                    s32 v = func_8009A450() & 1;
                    s32 t = 0x281;

                    a[0xBE] = v;
                    if (v == 0) {
                        t = 0xA81;
                    }
                    H(a, 0x56) = t;
                }
                H(a, 0x40) = 0;
                H(a, 0x42) = a[3] * 4 + (func_8009A450() & 0x1F);
                H(a, 0x60) = D_800BF9C6;
                H(a, 0x62) = 0x140;
                a[6] = 0;
                a[5]++;
            }
            break;
        }
        break;
    case 4:
        g = (u8 *)&D_800BF870;
        if (g[0x156] >= 0x15) {
            func_8007ADDC(a);
            PhamLoad(a);
            func_80077C40(a, D_80142108, 4);
            a[0x46] = func_8009A450();
            H(a, 0x58) = 0;
            H(a, 0x54) = 0;
            H(a, 0x56) = a[0x46] << 4;
            H(a, 0x2E) = D_8013E240[(a[3] - 4) * 3];
            H(a, 0x32) = D_8013E240[(a[3] - 4) * 3 + 1];
            H(a, 0x36) = D_8013E240[(a[3] - 4) * 3 + 2];
            a[0x5E] = 1;
            a[5] = 0;
            break;
        }
        if (H(a, 0x60) != g[0x156]) {
            H(a, 0x60) = g[0x156];
            H(a, 0x62) += 0x20;
        }
        if (a[0xBE] != 0) {
            H(a, 0x44) = -H(a, 0x62);
        } else {
            H(a, 0x44) = H(a, 0x62);
        }
        switch (a[6]) {
        case 0:
            func_80041A1C(a, 1);
            if (--H(a, 0x42) == 0) {
                if (H(a, 0x4A) == 0) {
                    PhamJump(a, -0x1E00, 0x5FF);
                    a[6]++;
                } else {
                    a[6] = 2;
                }
            }
            break;
        case 1:
            {
                s32 w = H(a, 0x58);
                s32 t;

                if (a[3] & 1) {
                    t = w - 0xC0;
                } else {
                    t = w + 0x100;
                }
                H(a, 0x58) = t;
            }
        case 2:
            if (H(a, 0x4A) == 0) {
                H(a, 0x58) = 0;
                H(a, 0x42) = a[3] * 16 + (func_8009A450() & 0x1F);
                a[6] = 0;
            }
            break;
        }
        if (PhamFall(a)) {
            func_80077CFC(a, D_80142108, 1, 4);
        }
        flip = 0;
        if (a[0xBE] == 0) {
            if (H(a, 0x36) >= 0x45ED) {
                flip = H(a, 0x36) = 0x45D8;
                H(a, 0x2E) = 0x2DAC;
            }
        } else {
            if (H(a, 0x36) < 0x4330) {
                flip = H(a, 0x36) = 0x4362;
                H(a, 0x2E) = 0x2F51;
            }
        }
        if (flip != 0) {
            PhamTurn(a);
        }
        {
        u8 *g2 = (u8 *)&D_800BF870;

        if (g2[0x156] < 0x12) {
            if (--H(a, 0x40) <= 0) {
                s32 m = 2;

                if (g2[0x156] < 10) {
                    m = 1;
                }
                while (--m != -1) {
                    u8 *p = PhamSpawn(0x603, a + 0x2C, -0x14);

                    if (p != 0) {
                        p[0x28] |= 0x80;
                    }
                }
                {
                    u8 *p = PhamSpawn(0x605, a + 0x2C, -0x14);

                    if (p != 0) {
                        p[0x28] |= 0x80;
                    }
                }
                H(a, 0x40) = (func_8009A450() & 7) + 0x10;
                if ((func_8009A450() & 3) == 0 && flip == 0) {
                    PhamTurn(a);
                }
                if (H(a, 0x4A) == 0 && (func_8009A450() & 2) == 0) {
                    PhamJump(a, -0x1E00, 0x5FF);
                }
            }
        }
        }
        break;
    }
}

typedef struct { s32 x, y, z; } Pos8011D70C;
#define UH(p, o) (*(u16 *)((u8 *)(p) + (o)))
static inline s32 Fall8011D70C(u8 *a, u16 y)
{
    if (H(a, 0x4A) != 0) {
        W(a, 0x30) += H(a, 0x4A) << 8;
        UH(a, 0x4A) += UH(a, 0x50);
        if (H(a, 0x4A) == 0) {
            H(a, 0x4A)++;
        }
        switch (a[7]) {
        case 0:
            if (H(a, 0x4A) >= 0) {
                H(a, 0x50) /= 4;
                a[7]++;
            }
            break;
        case 1:
            if ((s16)y <= H(a, 0x32)) {
                H(a, 0x50) = 0;
                H(a, 0x4A) = 0;
                W(a, 0x30) = (s16)y << 16;
                return 1;
            }
            break;
        }
    }
    return 0;
}
void f_UpdateInteriorKujaraIdleBehavior(u8 *a)
{
    Pos8011D70C pos;
    u8 *e;
    s32 v;

    if (func_8007778C(a) == 0) {
        return;
    }
    switch (a[5]) {
    case 0:
        if (!(func_8009A450() & 1)) {
            if (func_8009A450() & 0xE) {
                func_80077C40(a, D_80142108, 4);
                a[0x46] = func_8009A450();
                a[0x47] = (func_8009A450() & 0x3F) + 0x40;
                a[5] = 2;
            } else {
                v = -0x2000 - (func_8009A450() & 0x3FF);
                func_80074590(0x8A, 0, -0x14);
                func_80077C40(a, D_80142108, 3);
                H(a, 0x50) = 0x380;
                H(a, 0x4A) = v;
                a[7] = 0;
                a[5] = 3;
            }
        } else {
            pos = *(Pos8011D70C *)(a + 0x2C);
            ((u16 *)&pos)[3] -= 0x20;
            e = func_8003116C(0x60A, &pos, -0x14);
            if (e != 0) {
                e[0x28] |= 0x80;
            }
            func_80077C40(a, D_80142108, 4);
            H(a, 0x40) = (func_8009A450() & 0x1F) + 0x20;
            a[5]++;
        }
        break;
    case 1:
        if (--H(a, 0x40) < 0) {
            a[5] = 0;
        }
        break;
    case 2:
        if (func_80041438(a, a[0x46] << 4, a[0x47]) != 0) {
            a[5] = 0;
        }
        break;
    case 3:
        if (Fall8011D70C(a, D_8013E240[(a[3] - 4) * 3 + 1]) != 0) {
            func_80077C40(a, D_80142108, 4);
            H(a, 0x32) = D_8013E240[(a[3] - 4) * 3 + 1];
            a[5] = 0;
        }
        break;
    }
}

extern u8 D_8013E210[];
void f_RunKujaraDeliveryArrivalSequence(u8 *a) {
    s32 i;
    s32 m;
    s32 t;
    u8 *g;
    u8 *w;
    u8 *q;
    func_8007778C(a);
    switch (a[5]) {
    case 0:
        S_c10a(a, 0x56) = 0x690;
        S_c10a(a, 0x58) = 0;
        S_c10a(a, 0x54) = 0;
        S_c10a(a, 0x48) = func_80083F50(0x690);
        S_c10a(a, 0x4C) = -func_80083E80(0x690);
        S_c10a(a, 0x44) = 0x58;
        S_c10a(a, 0x4A) = -0x800;
        S_c10a(a, 0x50) = 0xE0;
        func_80074590(0x8A, 0, -0x14);
        func_80077CFC(a, D_80142108, 3, 4);
        a[5]++;
    case 1:
        func_80041A1C(a, 1);
        if (S_c10a(a, 0x36) < 0x4289) {
            S_c10a(a, 0x2E) = 0x3193;
            S_c10a(a, 0x36) = 0x4288;
            a[5] = 2;
        }
    case 2:
        *(s32 *)(a + 0x30) += S_c10a(a, 0x4A) << 8;
        U(a, 0x4A) += U(a, 0x50);
        if (S_c10a(a, 0x32) < -0x2F8E) {
            break;
        }
        for (i = 0; i < a[9]; i++) {
            P(a + i * 4, 0xC0)[0x3F] = 5;
        }
        a[0xD] = 4;
        S_c10a(a, 0x32) = -0x2F8E;
        S_c10a(a, 0x4A) = -0x1300;
        S_c10a(a, 0x50) = 0xE0;
        func_80074590(0x8A, 0, -0x14);
        a[5] = 3;
        break;
    case 3:
        func_80041A1C(a, 1);
        if (S_c10a(a, 0x36) < 0x4223) {
            S_c10a(a, 0x2E) = 0x30CC;
            S_c10a(a, 0x36) = 0x4222;
            a[5] = 4;
        }
    case 4:
        *(s32 *)(a + 0x30) += S_c10a(a, 0x4A) << 8;
        U(a, 0x4A) += U(a, 0x50);
        if (S_c10a(a, 0x4A) < 0) {
            break;
        }
        if (S_c10a(a, 0x32) < -0x2FEE) {
            break;
        }
        func_80077CFC(a, D_80142108, 1, 4);
        S_c10a(a, 0x32) = -0x2FEE;
        func_80040D68(a, D_8013E210);
        S_c10a(a, 0x64) = 0x1800;
        S_c10a(a, 0x66) = 2;
        S_c10a(a, 0x6A) = 0x89;
        S_c10a(a, 0x68) = 0;
        a[5] = 5;
        break;
    case 5:
    case 6:
        if (!(D_1F80017C_0fe7 & 7)) {
            func_80074590(0x89, 0, -0x14);
        }
        if (func_80043108(a) != 0) {
            if (a[5] == 5) {
                S_c10a(a, 0x56) = 0xA81;
                func_80040D68(a, D_8013E1F8 + (D_800BF9C4 >> 4) * 8);
                S_c10a(a, 0x64) = 0x1800;
                S_c10a(a, 0x66) = 2;
                S_c10a(a, 0x68) = 0;
                S_c10a(a, 0x6A) = 0x89;
            }
            a[5]++;
        }
        break;
    case 7:
        if (func_80041438(a, 0xE83, 0xC0) != 0) {
            a[0xD] = 0;
            func_80077CFC(a, D_80142108, 0, 4);
            g = (u8 *)&D_800BF870;
            t = a[3];
            a[3] = (g[0x154] >> 4) + 6;
            g[0x154] = (g[0x154] + 0x10) | (1 << t);
            w = D_800BF808;
            *(s32 *)(w + 0x48) = (*(s32 *)(w + 0x48) & ~(1 << t)) | 0x40;
            a[0x5E] = 0;
            a[5] = 0;
        }
        break;
    }
}

s32 f_InitializeKujaraActor(u8 *p, s32 f);
void f_UpdateInteriorKujaraActor(u8 *a)
{
    u8 *g;

    switch (a[4]) {
    case 0:
        if (f_InitializeKujaraActor(a, 0) == 0) {
            break;
        }
        if (D_800BF8CD == 0xFF) {
            func_8007ADDC(a);
            g = D_800ECF58;
            if (func_800519E0(a, 5, *(s32 *)(g + 0x78), D_8013BA3C) == 0) {
                *(s32 *)(a + 0x3C) = *(s32 *)(g + 0x80);
            }
            func_80077C40(a, D_80142108, 4);
            a[0x46] = func_8009A450();
            *(s16 *)(a + 0x58) = 0;
            *(s16 *)(a + 0x54) = 0;
            *(s16 *)(a + 0x56) = a[0x46] << 4;
            *(s16 *)(a + 0x2E) = D_8013E240[(a[3] - 4) * 3];
            *(s16 *)(a + 0x32) = D_8013E240[(a[3] - 4) * 3 + 1];
            *(s16 *)(a + 0x36) = D_8013E240[(a[3] - 4) * 3 + 2];
            a[0x5E] = 1;
        } else {
            a[0x5E] = 0;
            *(s16 *)(a + 0x56) = 0xE83;
        }
        a[4]++;
        break;
    case 1:
        if (D_800BF816 == 0) {
            a[4] = 3;
            break;
        }
        switch (a[0x5E]) {
        case 0:
            f_UpdateKujaraPhamArrivalBehavior(a);
            break;
        case 1:
            f_UpdateInteriorKujaraIdleBehavior(a);
            break;
        case 2:
            f_RunKujaraDeliveryArrivalSequence(a);
            break;
        }
        if (a[1] != 0) {
            func_80076D68(a);
            func_800518FC(a);
        }
        break;
    case 2:
        break;
    case 3:
        func_8007A624(a);
        break;
    }
}

extern s16 D_1F8000C0[];
extern s16 D_1F8000C8[];
extern u8 *D_800E7F44;
static inline s32 e000_appr(u8 *a, s32 target, s16 *p, s32 lim, s32 sh)
{
    s16 d;
    s16 step;
    s32 m;

    d = target - *(u16 *)p;
    m = abs(d);
    if (lim < m + 8) {
        lim /= 2;
        if (m > 0xC8) {
            if (d > 0) {
                *p = target - 0xC0;
            } else {
                *p = target + 0xC0;
            }
            func_80076D68(a);
            return 0;
        }
        step = d >> sh;
        if (abs(step) < lim) {
            if (d > 0) {
                step = lim;
            } else {
                step = -lim;
            }
        }
        *p += step;
    } else {
        *p = target;
        return 1;
    }
    return 0;
}
s32 func_8011E000(u8 *a) {
    s16 *q = D_1F8000C0;
    s16 *v;
    s16 *w;
    u8 *p;
    s32 n;
    q[2] = 0;
    D_1F8000C0[0] = 0;
    if (a[0xBF] == 0) {
        p = D_800E7F44;
        q[1] = -0x78;
    } else {
        p = *(u8 **)(W(a, 0x10) + 0xC0);
        q[1] = -0x32;
    }
    func_80051B34(D_800E7F44 + 0x18, a + 0x98);
    v = D_1F8000C0;
    w = D_1F8000C8;
    func_80051D90(p, v, w);
    D_1F8000C8[0] = (W(p, 0x2C) + D_1F8000C8[0]) >> 1;
    w[1] = (W(p, 0x30) + w[1] + v[1]) >> 1;
    w[2] = (W(p, 0x34) + w[2]) >> 1;
    if (w[1] < H(a, 0x32)) {
        H(a, 0x32) = w[1];
    }
    do {
        n = e000_appr(a, (u16)D_1F8000C8[0], (s16 *)(a + 0x2E), 0x28, 2);
        n += e000_appr(a, (u16)D_1F8000C8[1], (s16 *)(a + 0x32), 0x18, 3);
        n += e000_appr(a, (u16)D_1F8000C8[2], (s16 *)(a + 0x36), 0x28, 2);
    } while (0);
    if (n / 3 == 0) {
        func_80041768(a, 3, 4);
    } else {
        func_80041768(a, 0, 4);
    }
    func_80084470(a + 0x98, a + 0x88, a + 0xAC);
    W(a, 0xAC) += H(a, 0x2E);
    W(a, 0xB0) += H(a, 0x32);
    W(a, 0xB4) += H(a, 0x36);
    func_80051128(a);
    return n;
}

extern u8 D_800E7E81;
void f_UpdateInteriorKujaraActor();
void func_8011E3AC(u8 *a)
{
    u8 *g;
    u32 w;
    s32 n;
    s32 i;

    if ((a[1] = D_800E7E81)) {
        func_80077E7C();
    }
    func_8011E000(a);
    g = D_800BF808;
    if (g[0x31] != 0 || *(s8 *)(g + 5) != 0) {
        u8 v;
        a[0] = 3;
        v = D_1F800207_9c67;
        a[0x5E] = 2;
        a[5] = 0;
        a[0x2A] = v;
        return;
    }
    w = *(u32 *)(g + 0x48);
    if (w & 0x10) {
        n = 0;
        for (i = 0; i < 3; i++) {
            if (w & (1 << i)) {
                n++;
            }
        }
        n--;
        if (a[0xBF] == n) {
            u8 *h = D_800BF808;
            *(u32 *)(h + 0x48) = (*(u32 *)(h + 0x48) & ~0x10) | 0x20;
            *(void **)(a + 0x1C) = f_UpdateInteriorKujaraActor;
            a[4] = 1;
            a[5] = 0;
            a[0x5E] = 2;
        }
    }
}

extern u8 D_800E7FC7;
/* func_8011EEBC, inlined */
static inline void func_8011EEBC_inl(u8 *arg0, s16 arg1) {
    if (arg0[0xBE] == 0) {
        *(s16 *)(arg0 + 0x44) = arg1;
        return;
    }
    *(s16 *)(arg0 + 0x44) = (s16) -arg1;
}
/* func_8011EEDC, inlined */
static inline void func_8011EEDC_inl(u8 *p, s32 a1)
{
    if (p[0xBE] == 0) {
        *(s16 *)(p + 0x56) = D_1F8001A0;
        if (a1) {
            *(s16 *)(p + 0x58) = D_1F8001A2;
        }
    } else {
        *(s16 *)(p + 0x56) = (D_1F8001A0 + 0x800) & 0xFFF;
        if (a1) {
            *(s16 *)(p + 0x58) = (0x1000 - D_1F8001A2) & 0xFFF;
        }
    }
}
static inline void e4c4_face(u8 *p)
{
    if (p[0xBE] == 0) {
        u16 x = D_1F8001A0;
        u16 y = D_1F8001A2;
        *(s16 *)(p + 0x56) = x;
        *(s16 *)(p + 0x58) = y;
    } else {
        *(s16 *)(p + 0x56) = (D_1F8001A0 + 0x800) & 0xFFF;
        *(s16 *)(p + 0x58) = (0x1000 - D_1F8001A2) & 0xFFF;
    }
}
void func_8011E4C4(u8 *a) {
    s32 st;
    if (a[0x29] & 1) {
        a[0x29] = (a[0x29] & 0xFE) | 0x80;
    }
    func_8007778C(a);
    st = a[5];
    switch (st) {
    case 0:
        a[0x2A] = D_1F800207_9c67;
        if (D_800BF839 != 0) {
            a[0xBE] = 1 - D_800E7FC7;
        } else {
            a[0xBE] = (a[3] + func_8009A450()) & 1;
        }
        func_80041AC0(a);
        func_8011EEDC_inl(a, 0);
        H(a, 0x58) = 0;
        func_8011EEBC_inl(a, a[3] * 0x480 + 0x980);
        H(a, 0x50) = 0x380;
        H(a, 0x40) = 0;
        H(a, 0x4A) = (a[3] << 10) - 0x2400;
        func_80074590(0x8A, 0, -0x14);
        func_80041768(a, 3, 4);
        a[0x29] = 0;
        a[0x5F] = 0;
        a[5]++;
        break;
    case 1:
        H(a, 0x40) += 2;
        if (H(a, 0x40) >= 0x258) {
            a[4] = 3;
        }
        H(a, 0x4A) += H(a, 0x50);
        if (H(a, 0x4A) >= 0x2800) {
            H(a, 0x4A) = 0x2800;
        }
        W(a, 0x30) += H(a, 0x4A) << 8;
        func_8010E5C4(a);
        if (!(a[0x29] & 0x80)) {
            func_8004766C(a);
            if (func_80049250(a, 0, (s16)(U(a, 0x86) - U(a, 0x84))) == st) {
                a[0x29] |= 0x40;
            }
        }
        if ((W(a, 0x28) & 0xC000) && H(a, 0x4A) > 0) {
            func_80049674(a);
            e4c4_face(a);
            func_8011EEBC_inl(a, abs(H(a, 0x44)));
            H(a, 0x4A) = -0x3400 - (func_8009A450() & 0x4FF);
        }
        if ((a[0x5F] & 3) || func_8004954C(a, (s16)(U(a, 0x80) + 0x1E), 0)) {
            a[0xBE] = 1 - a[0xBE];
            func_8011EEDC_inl(a, 0);
            H(a, 0x58) = 0;
            func_8011EEBC_inl(a, abs(H(a, 0x44)));
        }
        func_80041A1C(a, 1);
        break;
    }
    func_800518FC(a);
    a[0x29] = 0;
    a[0x5F] = 0;
}

void func_8011E870(u8 *a) {
    s32 one = 1;
    s32 t;
    switch (a[4]) {
    case 0:
        W(a, 0x7C) = (s32)D_80142108;
        H(a, 0x80) = 0x60;
        H(a, 0x82) = 0xC0;
        H(a, 0x84) = 0x40;
        a[0] = one;
        H(a, 0x86) = 0xA0;
        a[4]++;
        break;
    case 1:
        switch (a[0x5E]) {
        case 0:
            if (D_800BF816 == 0) {
                func_8007778C(a);
                if (func_8012B118(a) != 0) {
                    if (!(a[0x29] & 0x80)) {
                        U(a, 0x32) += 0x10;
                        func_8004766C(a);
                        if (func_80049250(a, 0, (s16)(U(a, 0x86) - U(a, 0x84))) == one) {
                            a[0x29] |= 0x40;
                        }
                    }
                    if (a[0x29] == 0) {
                        func_80041768(a, 3, 4);
                    } else {
                        func_80041768(a, 0, 4);
                    }
                }
            }
            func_800518FC(a);
            a[0x29] = 0;
            a[0x5F] = 0;
            break;
        case 1:
            func_8011E3AC(a);
            break;
        case 2:
            func_8011E4C4(a);
            break;
        }
        if (a[1] != 0) {
            func_80076D68(a);
        }
        break;
    case 2:
        t = a[5];
        if (t == one) {
            goto l1;
        }
        if (t == 0 || t >= 4) {
            goto l2;
        }
        {
            s32 i = 0;
            u8 *g;
            u8 *g2;
            u8 *g3;
            s32 b;
            s32 k;
            g = D_800BF808;
            a[0xB] = 0xF;
            W(a, 0x10) = W(g, 0x5C);
            W(g, 0x5C) = (s32)a;
            a[0xBF] = 0;
            g3 = D_800BF808;
            for (b = 1; i < 3; i++) {
                if (W(g3, 0x48) & (b << i)) {
                    a[0xBF]++;
                }
            }
            g2 = D_800BF808;
            k = 1;
            W(g2, 0x48) |= k << a[3];
            W(a, 0x7C) = (s32)D_80142108;
            func_80041718(a, 0, 0);
            a[0x5E] = k;
            a[5] = 0;
            a[4] = k;
            func_8004ED94(0x39, 0x42);
        }
        goto l3;
    l1:
        if (a[6] == 0) {
            a[6] = t;
            func_80074590(0x8B, 0, -0x28);
        }
    l2:
        func_800518FC(a);
    l3:
        a[1] = D_800E7E81;
        if (a[1] != 0) {
            func_80076D68(a);
            func_80077E7C(a);
        }
        break;
    case 3:
        func_8007A624(a);
        break;
    }
}

extern u8 D_8013B9EC[];
s32 f_InitializeKujaraActor(u8 *p, s32 f)
{
    u8 *s = D_800ECF58;

    if (func_800519E0(p, 5, *(s32 *)(s + 0x70), D_8013B9EC) != 0) {
        return 0;
    }
    *(s32 *)(p + 0x3C) = *(s32 *)(s + 0x80);
    *(u8 **)(p + 0x7C) = D_80142108;
    func_80041718(p, 0, 0);
    if (f) {
        func_80041AC0(p);
    }
    p[0] = 1;
    *(s16 *)(p + 0x80) = 0x60;
    *(s16 *)(p + 0x82) = 0xC0;
    *(s16 *)(p + 0x84) = 0x40;
    *(s16 *)(p + 0x58) = 0;
    *(s16 *)(p + 0x54) = 0;
    *(s16 *)(p + 0x86) = 0xA0;
    p[0xBE] = 0;
    p[0x29] = 0;
    p[0x5F] = 0;
    *(s16 *)(p + 0x56) = *(s16 *)(p + 0x60);
    return 1;
}

u8 func_8011EC58(u8 *a, s32 k)
{
    if (!(a[0x29] & 0x80)) {
        if (k) {
            *(s16 *)(a + 0x32) += 0x10;
        }
        func_8004766C(a);
        if (func_80049250(a, 0, (s16)(*(s16 *)(a + 0x86) - *(s16 *)(a + 0x84))) != 1) {
            return 0;
        }
        a[0x29] |= 0x40;
    }
    return a[0x29];
}

#define P(p, o) (*(u8 **)((u8 *)(p) + (o)))
extern s32 func_8012B118();
extern s32 func_80049250();
void func_8011ECEC(u8 *a) {
    if (D_800BF816 == 0) {
        func_8007778C(a);
        if (func_8012B118(a) != 0) {
            if (!(a[0x29] & 0x80)) {
                UH(a, 0x32) += 0x10;
                func_8004766C(a);
                if (func_80049250(a, 0, (s16)(UH(a, 0x86) - UH(a, 0x84))) == 1) {
                    a[0x29] |= 0x40;
                }
            }
            if (a[0x29] == 0) {
                func_80041768(a, 3, 4);
            } else {
                func_80041768(a, 0, 4);
            }
        }
    }
    func_800518FC(a);
    a[0x29] = 0;
    a[0x5F] = 0;
}

s32 func_8011EDCC(u8 *a, s32 target, s16 *p, s32 fast)
{
    s16 lim;
    s16 d;
    s16 step;
    s32 m;

    lim = 0x18;
    if (fast) {
        lim = 0x28;
    }
    d = target - *(u16 *)p;
    m = abs(d);
    if (lim < m + 8) {
        lim /= 2;
        if (m > 0xC8) {
            if (d > 0) {
                *p = target - 0xC0;
            } else {
                *p = target + 0xC0;
            }
            func_80076D68(a);
            return 0;
        }
        if (fast) {
            do {
                step = d >> 2;
            } while (0);
        } else {
            step = d >> 3;
        }
        if (abs(step) < lim) {
            if (d > 0) {
                step = lim;
            } else {
                step = -lim;
            }
        }
        *p += step;
    } else {
        *p = target;
        return 1;
    }
    return 0;
}

void func_8011EEBC(void *arg0, s16 arg1) {
    if (M2C_FIELD(arg0, u8 *, 0xBE) == 0) {
        M2C_FIELD(arg0, s16 *, 0x44) = arg1;
        return;
    }
    M2C_FIELD(arg0, s16 *, 0x44) = (s16) -arg1;
}

void func_8011EEDC(u8 *p, s32 a1)
{
    if (p[0xBE] == 0) {
        *(s16 *)(p + 0x56) = D_1F8001A0;
        if (a1) {
            *(s16 *)(p + 0x58) = D_1F8001A2;
        }
    } else {
        *(s16 *)(p + 0x56) = (D_1F8001A0 + 0x800) & 0xFFF;
        if (a1) {
            *(s16 *)(p + 0x58) = (0x1000 - D_1F8001A2) & 0xFFF;
        }
    }
}

void func_8011EF40(u8 *a) {
    u8 *g = D_800BF808;
    s32 z;
    s32 t;
    if (g[0xE] != 0) {
        return;
    }
    func_8007778C(a);
    if (func_8012B118(a) && a[1] != 0 && g[1] == 0 && D_1F800137 == 0) {
        switch (a[5]) {
        case 0:
            H(a, 0x64) = 0;
            func_80123318(a);
            break;
        case 1:
            H(a, 0x64) = 1;
            func_80123318(a);
            break;
        case 2:
            H(a, 0x64) = 0;
            func_80123880(a);
            break;
        case 3:
            H(a, 0x64) = 1;
            func_80123880(a);
            break;
        case 4:
            H(a, 0x64) = 0;
            func_80123CE8(a);
            break;
        case 5:
            H(a, 0x64) = 1;
            func_80123CE8(a);
            break;
        case 6:
            H(a, 0x64) = 0;
            func_801240E4(a);
            break;
        case 7:
            H(a, 0x64) = 1;
            func_801240E4(a);
            break;
        case 8:
            func_801244DC(a);
            break;
        case 9:
            func_80126924(a);
            break;
        case 10:
            func_801269B8(a);
            break;
        case 11:
            func_80126AB4(a);
            break;
        }
    }
    t = a[0x2A];
    if (t == 1) {
        if (H(a, 0x36) < 0x2D6E) {
            H(a, 0x36) = 0x2D6E;
            H(a, 0x66) = 1;
        }
    } else if (t == 8) {
        z = H(a, 0x36);
        if (z > 0x2630) {
            H(a, 0x36) = 0x2630;
            H(a, 0x66) = 1;
        } else if (z < 0x1D5F) {
            H(a, 0x36) = 0x1D5F;
            H(a, 0x66) = 1;
        }
    } else if (t == 6) {
        z = H(a, 0x36);
        if (z > 0x2760) {
            H(a, 0x36) = 0x2760;
            H(a, 0x66) = 1;
        } else if (z < 0x1E91) {
            H(a, 0x36) = 0x1E91;
            H(a, 0x66) = 1;
        }
    }
    func_800493E8(a, 0, (s16)-U(a, 0x84));
    if (a[1] != 0) {
        func_80076D68(a);
        func_800518FC(a);
        if (U(W(a, 0x38), 2) == 1 && !(D_1F80017C_0fe7 & 7)) {
            func_80074590(6, 0x1E, -0x28);
        }
    }
    a[0x29] = 0;
    a[0x5F] = 0;
}

void func_8011F1BC(u8 *a) {
    u8 *g;
    u8 *g2;
    s32 i, n, m, one;
    u8 t;
    a[1] = D_800E7E81;
    if (a[1] != 0) {
        func_80076D68(a);
        func_80077E7C(a);
    }
    func_8011E000(a);
    g = D_800BF808;
    if (g[0x31] != 0 || ((s8 *)g)[5] != 0) {
        W(g, 0x48) = 0;
        a[0] = 3;
        t = D_1F800207_9c67;
        a[0x5E] = 2;
        a[5] = 0;
        a[0x2A] = t;
        return;
    }
    switch (a[6]) {
    case 0:
        m = W(g, 0x48);
        if (m & 0x10) {
            n = 0;
            for (i = 0, one = 1; i < 3; i++) {
                if (m & (one << i)) {
                    n++;
                }
            }
            n--;
            if (a[0xBF] == n) {
                u8 *g2 = D_800BF808;
                W(g2, 0x48) &= ~0x10;
                W(g2, 0x48) &= ~(1 << a[3]);
                D_800BF870_5a20[0x1DD] |= 1 << a[3];
                func_800440E4(D_800E7E80, 0x72, 4);
                a[6]++;
            }
            {
                s32 k = 0x7FFFFFFF;
                u8 *g3 = D_800BF808;
                W(g3, 0x48) &= k;
            }
        }
        break;
    case 1:
        if (g[6] != 0) {
            a[5] = 0;
            a[6] = 0;
            a[0x5E] = 3;
        }
        break;
    }
}

extern u8 D_800BF80E;
void func_8011F374(u8 *a) {
    s32 st;
    s32 v;
    u8 *g;
    a[1] = 1;
    func_80077E7C(a);
    func_80076D68(a);
    st = a[5];
    switch (st) {
    case 0:
        H(a, 0x56) = 0xA82;
        H(a, 0x58) = 0;
        func_800440E4(D_800E7E80, 0x73, 4);
        a[5]++;
    case 1:
        if (D_800BF80E != 0) {
            D_800BF9EB = 1;
            a[5]++;
        }
        goto tail;
    case 2:
        switch (D_800BF9EB) {
        case 2:
            func_80041718(a, 2, 0);
            D_800BF9EB = 3;
        case 3:
            if (!(D_1F80017C_0fe7 & 7)) {
                func_80074590(0x16, -8, 0);
            }
            if (!(D_1F80017C_0fe7 & 0x1F)) {
                func_800312D4(0x616, a + 0x2C, -0xA);
            }
            break;
        case 4:
            func_80041718(a, 3, 0);
            D_800BF9EB = 5;
            H(a, 0x40) = 0;
            a[0x47] = 4;
        case 5:
            if (!(D_1F80017C_0fe7 & 7)) {
                func_80074590(0x16, -8, 0);
            }
            if (++H(a, 0x40) >= 0x10) {
                if ((s8)a[0x47] < 0) {
                    D_800BF9EB = 6;
                } else {
                    {
                        s32 i = a[0x47];
                        u8 *q = a + i * 4;
                        func_80051B04(W(q, 0xC0), 0x1D, i);
                    }
                    H(a, 0x40) = 0;
                    a[0x47]--;
                }
            }
        case 6:
            if (!(D_1F80017C_0fe7 & 0xF)) {
                func_800312D4(0x616, a + 0x2C, -0xA);
            }
            func_80076D68(a);
            break;
        case 7:
            H(a, 0x56) = func_80085690(-(s16)(0x48FD - U(a, 0x36)), (s16)(0x2E9D - U(a, 0x2E)));
            H(a, 0x48) = func_80083F50(H(a, 0x56)) >> 4;
            H(a, 0x4C) = -func_80083E80(H(a, 0x56)) >> 4;
            H(a, 0x4A) = -0x1800;
            H(a, 0x44) = 0x1400;
            func_80074590(0x8A, 0, -0x14);
            a[6] = 0;
            a[5] = 3;
            break;
        }
    tail:
        g = D_800E7E80;
        func_8004BD64(a, 0, W(g, 0xDC), W(g, 0xD0), 0);
        U(a, 0x2E) += func_80083F50(H(g, 0x56)) >> 5;
        U(a, 0x36) += -func_80083E80(H(g, 0x56)) >> 5;
        U(a, 0x32) -= 0x20;
        break;
    case 3:
        W(a, 0x30) += H(a, 0x4A) << 8;
        W(a, 0x2C) += H(a, 0x48) * H(a, 0x44);
        W(a, 0x34) += H(a, 0x4C) * H(a, 0x44);
        H(a, 0x4A) += 0x380;
        if (H(a, 0x4A) > 0x1800) {
            H(a, 0x4A) = 0x1800;
        }
        if (H(a, 0x32) >= -0x2F8E) {
            H(a, 0x32) = -0x2F8E;
            H(a, 0x4A) = (func_8009A450() & 0x1FFF) - 0x3800;
            func_80074590(0x8A, 0, -0x14);
        }
        if (H(a, 0x2E) < 0x2E9E) {
            func_801335A0(a, a[3] + 0x34);
            D_800BF9EB = 8;
            a[4] = st;
        }
        break;
    }
    func_800518FC(a);
}

void f_UpdateReturnedKujaraActor(u8 *a) {
    s32 r;

    switch (a[4]) {
    case 0:
        if (f_InitializeKujaraActor(a, 1) == 0) {
            break;
        }
        a[3] -= 10;
        switch (a[3]) {
        case 0:
            H(a, 0x2E) = 0x3D80;
            H(a, 0x32) = -0x250C;
            H(a, 0x36) = 0x304C;
            a[0x2A] = 1;
            break;
        case 1:
            H(a, 0x2E) = 0x3A80;
            H(a, 0x32) = -0x244C;
            H(a, 0x36) = 0x238D;
            a[0x2A] = 8;
            break;
        case 2:
            H(a, 0x2E) = 0x33C0;
            H(a, 0x32) = -0x2F8C;
            H(a, 0x36) = 0x24EB;
            a[0x2A] = 6;
            break;
        }
        W(a, 0x7C) = (s32)D_80142108;
        a[0] = 1;
        H(a, 0x80) = 0x60;
        H(a, 0x82) = 0xC0;
        H(a, 0x84) = 0x40;
        H(a, 0x86) = 0xA0;
        a[0x5E] = 0;
        a[0x1B] = 3;
        a[4]++;
        a[5] = func_80123108(a);
        H(a, 0x66) = 0;
        H(a, 0x68) = 0;
        H(a, 0x6A) = 0;
        break;
    case 1:
        switch (a[0x5E]) {
        case 0:
            func_8011EF40(a);
            break;
        case 1:
            func_8011F1BC(a);
            break;
        case 2:
            func_8011E4C4(a);
            func_80076D68(a);
            break;
        case 3:
            func_8011F374(a);
            break;
        }
        break;
    case 2:
        switch (a[5]) {
        case 0:
        case 4:
        case 5:
        case 6:
            func_80124828(a);
            r = 1;
            break;
        case 2:
        case 3:
            {
            s32 i = 0;
            u8 *g;
            u8 *g2;
            u8 *g3;
            s32 b;
            s32 k;
            g = D_800BF808;
            W(a, 0x10) = W(g, 0x5C);
            W(g, 0x5C) = (s32)a;
            a[0xBF] = 0;
            g3 = D_800BF808;
            for (b = 1; i < 3; i++) {
                if (W(g3, 0x48) & (b << i)) {
                    a[0xBF]++;
                }
            }
            g2 = D_800BF808;
            k = 1;
            W(g2, 0x48) = W(g2, 0x48) | (k << a[3]) | 0x80000000;
            W(a, 0x7C) = (s32)D_80142108;
            func_80041718(a, 0, 0);
            a[0x5E] = k;
            a[5] = 0;
            a[6] = 0;
            a[4] = k;
            }
            func_8004ED94(0x39, 0x42);
            r = 1;
            break;
        case 1:
            if (a[6] != 0) {
                r = 1;
                break;
            }
            a[6] = 1;
            func_80074590(0x8B, 0, -0x28);
            func_80077C40(a, D_80142108, 2);
        default:
            r = 1;
            break;
        }
        a[1] = r;
        func_80077E7C(a);
        func_800518FC(a);
        func_80076D68(a);
        break;
    case 3:
        func_8007A624(a);
        break;
    }
}

u8 *func_8011FB18(void *a0, u8 a1)
{
    u8 *r = func_8007A980(3, 2, 0);

    if (r) {
        r[2] = 0x2E;
        r[3] = a1;
        *(void **)(r + 0x1C) = f_UpdateReturnedKujaraActor;
        *(void **)(r + 0x10) = a0;
        r[0x28] |= 0x80;
    }
    return r;
}

extern u8 D_8013E26C[];
extern u8 D_8013E2AC[];
extern u8 D_8013E294[];
extern u8 D_8013E2C4[];
extern u8 D_8013E2DC[];
extern u8 D_8013E384[];
extern u8 D_800BFAD9;
extern u8 *D_800BF860;
void func_8011FB88(u8 *a) {
    u8 *g;
    u8 *p;
    s32 v;

    switch (a[5]) {
    case 0:
        if (!func_8007778C(a)) {
            return;
        }
        if (a[0x2B] == 3) {
            func_80042354(1, 1);
            func_80040D68(a, D_8013E26C);
            a[0x70] = 2;
            a[6] = 0;
            a[5]++;
        }
        break;
    case 1:
        a[1] = 1;
        func_80077E7C(a);
        if (a[0x70] == 0xFF) {
            switch (a[6]) {
            case 0:
                g = (u8 *)&D_800BF870;
                if (g[0x5E] != 0xFF) {
                    if (!(g[0x14E] & 1)) {
                        func_800782F0(5, 7);
                        g[0x14E] |= 1;
                        func_80040D68(a, D_8013E2AC);
                        a[6] = 2;
                    } else if (g[0x269] == 0) {
                        a[0x7A] = 1;
                        func_80040D68(a, D_8013E294);
                        a[6]++;
                    } else {
                        func_80040D68(a, D_8013E2DC);
                        a[6] = 3;
                    }
                } else {
                    if ((s8)g[0xC7] <= 0) {
                        if (g[0x5D] == 0xFF) {
                            if (!((*(u16 *)(g + 0x5E6) >> D_800BF870.unk0) & 1)) {
                                a[0x7A] = 4;
                            } else {
                                a[0x7A] = 5;
                            }
                        } else {
                            a[0x7A] = 3;
                        }
                        func_80040D68(a, D_8013E294);
                    } else {
                        a[0x7A] = 5;
                        func_80040D68(a, D_8013E2C4);
                    }
                    a[6]++;
                }
                a[0x70] = 2;
                break;
            case 2:
                if (D_800BFAD9 == 0) {
                    func_80040D68(a, D_800A3E38);
                    a[6] = 1;
                } else {
                    func_80040D68(a, D_8013E2DC);
                    a[6] = 3;
                }
                a[0x70] = 2;
                break;
            case 3:
                p = *(u8 **)(a + 0x14);
                if (p != 0) {
                    p[4] = 3;
                }
                D_800BF860 = a;
                func_80040D68(a, D_8013E384);
                a[0x70] = 2;
                a[6]++;
                break;
            case 1:
            case 4:
                a[5] = 0;
                break;
            }
        }
        break;
    }
    func_80041098(a);
    func_8004190C(a);
}

extern u8 D_8013E40C[];
void func_8011FE08(u8 *a) {
    u8 *g;

    if (func_8007778C()) {
        func_8004190C(a);
    }
    switch (a[6]) {
    case 0:
        if (a[0x2B] == 3) {
            a[6] = 1;
            func_80042354(1, 1);
        }
        break;
    case 1:
        a[6] = 2;
        func_80040CDC(a, D_80140F7C_8010, D_8013E40C);
        g = (u8 *)&D_800BF870;
        if ((UH(g, 0x5E6) >> g[0]) & 1) {
            a[0x7A] = 0x1D;
        } else if (g[0x2AF] != 0) {
            a[0x7A] = 0x1C;
        } else if (g[0x11] & 2) {
            a[0x7A] = 0x1B;
        } else if (g[0x11] & 1) {
            a[0x7A] = 0x1B;
        } else {
            a[0x7A] = 0x1A;
        }
        a[0x70] = 1;
        break;
    case 2:
        func_80041098(a);
        if (a[0x70] == 0xFF) {
            a[6] = 0;
            func_80042310();
        }
        break;
    }
}

extern u8 D_8013B90C[];
extern u8 D_8013B4BC[];
extern u8 D_800BF8CE;
u8 *func_80129924(void *a0, u8 a1);
void func_8011FF44(u8 *a)
{
    u8 *st;
    u8 *tbl;
    u8 *g;

    switch (a[4]) {
    case 0:
        st = (u8 *)&D_800BF870;
        if (!((*(u16 *)(st + 0x5E6) >> st[0]) & 1)) {
            tbl = D_8013B4BC;
        } else {
            tbl = D_8013B90C;
        }
        g = D_800ECF58;
        if (func_800519E0(a, 0xF, *(s32 *)(g + 0x5C), tbl) != 0) {
            break;
        }
        *(s32 *)(a + 0x3C) = *(s32 *)(g + 0x38);
        a[0] = 9;
        *(s16 *)(a + 0x80) = 0x5A;
        *(s16 *)(a + 0x82) = 0xB4;
        *(s16 *)(a + 0x84) = 0x90;
        *(s16 *)(a + 0x86) = 0x120;
        a[0xB] = 0;
        a[0x2B] = 0;
        a[0x29] = 0;
        *(s16 *)(a + 0x58) = 0;
        *(s16 *)(a + 0x56) = 0;
        *(s16 *)(a + 0x54) = 0;
        a[4]++;
        a[0xB] = (a[0xB] & 0xC0) | 0x80;
        switch (a[3]) {
        case 0:
            func_80040CDC(a, D_80140F7C_8010, D_800A3D18);
            *(s32 *)(a + 0x2C) = 0x36060000;
            *(s32 *)(a + 0x30) = 0xD0350000;
            *(s32 *)(a + 0x34) = 0x38180000;
            *(s16 *)(a + 0x56) = 0x280;
            a[0x7B] = 0;
            if (D_800BF8CE != 0xFF) {
                *(void **)(a + 0x14) = func_80129924(a, 0);
            }
            func_80041718(a, a[0x7B], 0);
            break;
        case 1:
            func_80077C40(a, D_80140F7C_8010, 0);
            break;
        }
        break;
    case 1:
        switch (a[3]) {
        case 0:
            func_8011FB88(a);
            break;
        case 1:
            func_8011FE08(a);
            break;
        }
        if (a[1] != 0) {
            func_800518FC(a);
        }
        a[0x2B] = 0;
        break;
    case 2:
    case 3:
        func_8007A624(a);
        break;
    }
}

extern u8 D_800BF9BA;
void func_80120160(u8 *a)
{
    u8 v;
    u8 *e;
    u8 *g;

    switch (a[4]) {
    case 0:
        v = D_800BF9BA;
        if (!(v & 1)) {
            *(u8 **)(a + 0x10) = func_80112CD8(a, 0);
        } else {
            if (!(v & 2)) {
                e = func_80112CD8(a, 1);
                *(s16 *)(e + 0x2E) = *(s16 *)(a + 0x2E);
                *(s16 *)(e + 0x32) = *(s16 *)(a + 0x32);
                *(s16 *)(e + 0x36) = *(s16 *)(a + 0x36);
            }
            a[4] = 3;
            break;
        }
        if (func_80051B70(a, 0xC, 0x5B) != 0) {
            break;
        }
        a[0] = 1;
        *(s16 *)(a + 0x80) = 0x40;
        *(s16 *)(a + 0x86) = 0x80;
        *(s16 *)(a + 0x84) = 0x80;
        *(s16 *)(a + 0x82) = 0x80;
        a[0x29] = 0;
        *(s16 *)(a + 0x54) = 0;
        *(s16 *)(a + 0x58) = 0;
        a[4]++;
        func_80041194(a, *(s16 *)(a + 0x86) - *(s16 *)(a + 0x84), 0, 0);
        break;
    case 2:
        switch (a[5]) {
        case 2:
        case 3:
            *(s16 *)(a + 0x58) += 0x200;
            *(s16 *)(a + 0x32) += 0x20;
            func_8004766C(a);
            if (func_80049250(a, 0, (s16)(*(u16 *)(a + 0x86) - *(u16 *)(a + 0x84)))) {
                (*(u8 **)(a + 0x10))[0x5E]++;
                func_80027144(*(s32 *)(*(u8 **)(a + 0xC0) + 0x40), a + 0x2C, 0x800, 0x18);
                a[4] = 3;
                g = (u8 *)&D_800BF870;
                g[0x14A] |= 1;
                func_80074590(0x83, 8, 0);
            }
            break;
        }
    case 1:
        func_8007778C(a);
        func_800517F8(a);
        break;
    case 3:
        func_8007A624(a);
        break;
    }
}

extern u8 D_800BF928;
extern u8 D_8013E530[];
extern u8 D_8013E5F0[];
extern u8 D_8013E638[];
s32 func_80120378(u8 *a)
{
    switch (a[6]) {
    case 0:
        a[6]++;
        func_80077C40(a, D_80140F7C_8010, 0x17);
        *(s16 *)(a + 0x56) = -0x200;
        break;
    case 1:
        if (a[0x2B] == 3) {
            a[6]++;
            func_80042354(1, 1);
        }
        break;
    case 2:
        a[6]++;
        func_80040CDC(a, D_80140F7C_8010, D_8013E530);
        a[0x70] = 1;
        break;
    case 3:
        func_80041098(a);
        if (a[0x70] == 0xFF) {
            a[6]++;
            if (D_800BF928 == 0) {
                func_80040CDC(a, D_80140F7C_8010, D_8013E5F0);
            } else {
                func_80040CDC(a, D_80140F7C_8010, D_8013E638);
            }
            a[0x70] = 1;
        }
        break;
    case 4:
        func_80041098(a);
        if (a[0x70] == 0xFF) {
            a[6] = 0;
            func_80042310();
            return 1;
        }
        break;
    }
    return 0;
}

extern u8 D_800BF9C5;
extern u8 D_8013B5B4[];
extern u8 D_8013B724[];
extern u8 D_8013E454[];
extern u8 D_8013E474[];
extern u8 D_8013E51C[];
extern u8 D_8013E618[];
extern u8 D_8013E6F8[];
extern u8 D_8013E738[];
extern u8 D_8013E778[];
static inline s32 IceSeqA(u8 *a)
{
    switch (a[6]) {
    case 0:
        a[6]++;
        break;
    case 1:
        if (a[0x2B] == 3) {
            a[6]++;
            func_80042354(1, 1);
        }
        break;
    case 2:
        a[6]++;
        func_80040CDC(a, D_80140F7C_8010, D_8013E474);
        a[0x70] = 1;
        break;
    case 3:
        func_80041098(a);
        if (a[0x70] == 0xFF) {
            a[6] = 0;
            func_80042310();
            return 1;
        }
        break;
    }
    return 0;
}
static inline s32 IceSeqB(u8 *a)
{
    switch (a[6]) {
    case 0:
        if (a[0x2B] == 3) {
            a[6]++;
            func_80042354(1, 1);
        }
        break;
    case 1:
        a[6]++;
        func_80040CDC(a, D_80140F7C_8010, D_8013E6F8);
        a[0x70] = 1;
        break;
    case 2:
        func_80041098(a);
        if (a[0x70] == 0xFF) {
            a[6] = 0;
            func_80042310();
            return 1;
        }
        break;
    }
    return 0;
}
void f_UpdateIceBlockAndSculptureQuestActor(u8 *a)
{
    u8 *g;
    s32 r;
    u32 n;

    switch (a[4]) {
    case 0:
        if (!(D_800BFE56 & 0x20)) {
            r = func_800519E0(a, 0x10, D_800ECF94, D_8013B5B4);
        } else {
            r = func_800519E0(a, 0x10, D_800ECF94, D_8013B724);
        }
        if (r != 0) {
            break;
        }
        W(a, 0x3C) = D_800ECF90;
        a[0] = 9;
        H(a, 0x80) = 0xAA;
        H(a, 0x82) = 0x154;
        H(a, 0x84) = 0x80;
        H(a, 0x86) = 0x100;
        a[0x2B] = 0;
        a[0x29] = 0;
        H(a, 0x54) = 0;
        H(a, 0x58) = 0;
        a[4]++;
        g = (u8 *)&D_800BF870;
        n = g[0x155];
        if (n >= 7) {
            if (g[0xB8] == 0xFF) {
                a[5] = 7;
            } else {
                a[5] = 6;
            }
            H(a, 0x56) = 0;
            func_80077C40(a, D_80140F7C_8010, 3);
        } else if (n == 5) {
            if (g[0xB8] == 0) {
                a[5] = 4;
            } else {
                a[5] = 5;
            }
            H(a, 0x56) = 0;
            func_80077C40(a, D_80140F7C_8010, 3);
        } else if (n == 4) {
            a[5] = 3;
            H(a, 0x56) = -0x200;
            func_80077C40(a, D_80140F7C_8010, 0x17);
        } else if (n == 3) {
            a[5] = 2;
            H(a, 0x56) = -0x200;
            func_80077C40(a, D_80140F7C_8010, 0x17);
        } else if (n == 2) {
            a[5] = 1;
            H(a, 0x56) = -0x200;
            func_80077C40(a, D_80140F7C_8010, 0x19);
        } else {
            a[5] = 0;
            H(a, 0x56) = 0;
            func_80077C40(a, D_80140F7C_8010, 3);
        }
        break;
    case 1:
        switch (a[5]) {
        case 0:
            switch (a[6]) {
            case 0:
                if (a[0x2B] == 3) {
                    a[6]++;
                    func_80042354(1, 1);
                } else if (D_800BF9C5 == 2) {
                    H(a, 0x56) = -0x200;
                    a[5]++;
                    func_80077C40(a, D_80140F7C_8010, 0x19);
                }
                break;
            case 1:
                a[6]++;
                func_80040CDC(a, D_80140F7C_8010, D_8013E454);
                a[0x70] = 1;
                break;
            case 2:
                func_80041098(a);
                if (a[0x70] == 0xFF) {
                    a[6] = 0;
                    func_80042310();
                }
                break;
            }
            break;
        case 1:
            if (IceSeqA(a)) {
                a[5]++;
            }
            break;
        case 2:
            switch (a[6]) {
            case 0:
                a[6]++;
                func_80077C40(a, D_80140F7C_8010, 0x17);
                H(a, 0x56) = -0xC8;
                break;
            case 1:
                if (a[0x2B] == 3) {
                    a[6]++;
                    func_80042354(1, 1);
                }
                break;
            case 2:
                a[6]++;
                func_80040CDC(a, D_80140F7C_8010, D_8013E51C);
                a[0x70] = 1;
                break;
            case 3:
                func_80041098(a);
                if (a[0x70] == 0xFF) {
                    a[6] = 0;
                    func_80042310();
                }
                break;
            }
            break;
        case 3:
            if (func_80120378(a) != 0) {
                if (D_800BF928 == 0) {
                    a[5] = 4;
                } else {
                    a[5] = 6;
                }
            }
            break;
        case 4:
            switch (a[6]) {
            case 0:
                if (a[0x2B] == 3) {
                    a[6]++;
                    func_80042354(1, 1);
                }
                break;
            case 1:
                a[6]++;
                func_80040CDC(a, D_80140F7C_8010, D_8013E618);
                a[0x70] = 1;
                break;
            case 2:
                func_80041098(a);
                if (a[0x70] == 0xFF) {
                    a[6] = 0;
                    func_80042310();
                }
                break;
            }
            break;
        case 5:
            if (IceSeqB(a)) {
                a[5]++;
            }
            break;
        case 6:
            switch (a[6]) {
            case 0:
                if (a[0x2B] == 3) {
                    a[6]++;
                    func_80042354(1, 1);
                }
                break;
            case 1:
                a[6]++;
                func_80040CDC(a, D_80140F7C_8010, D_8013E738);
                a[0x70] = 1;
                break;
            case 2:
                func_80041098(a);
                if (a[0x70] == 0xFF) {
                    a[6] = 0;
                    func_80042310();
                }
                break;
            }
            break;
        case 7:
            switch (a[6]) {
            case 0:
                if (a[0x2B] == 3) {
                    a[6]++;
                    func_80042354(1, 1);
                }
                break;
            case 1:
                a[6]++;
                func_80040CDC(a, D_80140F7C_8010, D_8013E778);
                a[0x70] = 1;
                break;
            case 2:
                func_80041098(a);
                if (a[0x70] == 0xFF) {
                    a[6] = 0;
                    func_80042310();
                }
                break;
            }
            break;
        }
        a[1] = 1;
        func_80077E7C(a);
        func_8004190C(a);
        func_800518FC(a);
        if (H(P(a, 0x38), 2) != 0 && (D_1F80017C_0fe7 & 0x1F) == 0) {
            func_801327A4(a);
        }
        break;
    case 2:
        break;
    case 3:
        func_8007A624(a);
        break;
    }
}

s32 func_80120B48(u8 *p)
{
    s32 s = p[6];

    switch (s) {
    case 0:
        if (p[0x2B] == 3) {
            p[6] = 1;
            func_80042354(1, 1);
            return 0;
        }
        if (D_800BF9C5 != 2) {
            return 0;
        }
        *(s16 *)(p + 0x56) = -0x200;
        p[5]++;
        func_80077C40(p, D_80140F7C_8010, 0x19);
        return 0;
    case 1:
        p[6] = 2;
        func_80040CDC(p, D_80140F7C_8010, D_8013E454);
        p[0x70] = s;
        break;
    case 2:
        func_80041098(p);
        if (p[0x70] != 0xFF) {
            return 0;
        }
        p[6] = 0;
        func_80042310();
        return 1;
    }
    return 0;
}

s32 func_80120C64(u8 *p)
{
    switch (p[6]) {
    case 0:
        p[6] = 1;
        break;
    case 1:
        if (p[0x2B] != 3) {
            return 0;
        }
        p[6] = 2;
        func_80042354(1, 1);
        return 0;
    case 2:
        p[6]++;
        func_80040CDC(p, D_80140F7C_8010, D_8013E474);
        p[0x70] = 1;
        break;
    case 3:
        func_80041098(p);
        if (p[0x70] != 0xFF) {
            return 0;
        }
        p[6] = 0;
        func_80042310();
        return 1;
    }
    return 0;
}

s32 func_80120D50(u8 *p)
{
    switch (p[6]) {
    case 0:
        p[6] = 1;
        func_80077C40(p, D_80140F7C_8010, 0x17);
        *(s16 *)(p + 0x56) = -0xC8;
        break;
    case 1:
        if (p[0x2B] != 3) {
            return 0;
        }
        p[6] = 2;
        func_80042354(1, 1);
        return 0;
    case 2:
        p[6]++;
        func_80040CDC(p, D_80140F7C_8010, D_8013E51C);
        p[0x70] = 1;
        break;
    case 3:
        func_80041098(p);
        if (p[0x70] != 0xFF) {
            return 0;
        }
        p[6] = 0;
        func_80042310();
        return 1;
    }
    return 0;
}

s32 func_80120E58(u8 *p)
{
    switch (p[6]) {
    case 0:
        if (p[0x2B] == 3) {
            p[6]++;
            func_80042354(1, 1);
        }
        return 0;
    case 1:
        p[6] = 2;
        func_80040CDC(p, D_80140F7C_8010, D_8013E618);
        p[0x70] = 1;
        break;
    case 2:
        func_80041098(p);
        if (p[0x70] == 0xFF) {
            p[6] = 0;
            func_80042310();
            return 1;
        }
        return 0;
    default:
        return 0;
    }
    return 0;
}

typedef struct { s16 x, y, w, h; } ClutRect;
extern u8 D_80140F7C_8010[];
typedef struct { s16 m[3][3]; s16 pad; s32 t[3]; } AreaMatrix;
typedef struct { s16 x, y, z, pad; } AreaSVec;
typedef struct { u8 pad[0x28]; AreaMatrix m; } AreaScratchD0;
s32 func_80120F34(u8 *p) {
    switch (p[6]) {
    case 0:
        if (p[0x2B] == 3) {
            p[6] = 1;
            func_80042354(1, 1);
        }
        break;
    case 1:
        p[6] = 2;
        func_80040CDC(p, D_80140F7C_8010, D_8013E6F8);
        p[0x70] = 1;
        break;
    case 2:
        func_80041098(p);
        if (p[0x70] == 0xFF) {
            p[6] = 0;
            func_80042310();
            return 1;
        }
        break;
    }
    return 0;
}

s32 func_80121010(u8 *p) {
    switch (p[6]) {
    case 0:
        if (p[0x2B] == 3) {
            p[6] = 1;
            func_80042354(1, 1);
        }
        break;
    case 1:
        p[6] = 2;
        func_80040CDC(p, D_80140F7C_8010, D_8013E738);
        p[0x70] = 1;
        break;
    case 2:
        func_80041098(p);
        if (p[0x70] == 0xFF) {
            p[6] = 0;
            func_80042310();
            return 1;
        }
        break;
    }
    return 0;
}

s32 func_801210EC(u8 *p) {
    switch (p[6]) {
    case 0:
        if (p[0x2B] == 3) {
            p[6] = 1;
            func_80042354(1, 1);
        }
        break;
    case 1:
        p[6] = 2;
        func_80040CDC(p, D_80140F7C_8010, D_8013E778);
        p[0x70] = 1;
        break;
    case 2:
        func_80041098(p);
        if (p[0x70] == 0xFF) {
            p[6] = 0;
            func_80042310();
            return 1;
        }
        break;
    }
    return 0;
}

extern u8 D_800BF9C3;
extern s32 func_8007E038();
extern u8 *f_SpawnWashingShedMinigameMechanismActor(void *a0, u8 a1);
extern s32 f_UpdateKujaraWashingRetryMenu(void);
s32 f_RunKujaraWashingMinigameSequence(u8 *t)
{
    u8 *a = t;
    u8 *g;
    u8 *w;
    u8 *w2;
    u8 *va;
    u8 *vb;
    u8 *vc;
    u32 tm;
    s32 q;
    s32 r;

    t = D_800E7E80;
    if (t[0x2A] == 0xC && H(t, 0x36) < 0x4298) {
        H(t, 0x36) = 0x4298;
    }
    switch (a[7]) {
    case 0:
        P(a, 0x14) = (u8 *)func_8007E038(0x1F, 2);
        if (P(a, 0x14) == 0) {
            break;
        }
        H(a, 0x40) = 0x5A;
        a[7]++;
        break;
    case 1:
        H(a, 0x40)--;
        if (H(a, 0x40) != 0) {
            break;
        }
        va = P(a, 0x14);
        if (va[4] < 2) {
            va[4] = 2;
        }
        a[7]++;
        P(a, 0x14) = f_SpawnWashingShedMinigameMechanismActor(a, 2);
        break;
    case 2:
        if (t[4] != 1) {
            break;
        }
        H(a, 0x40) = 0x1E;
        a[7]++;
        vb = P(a, 0x14);
        if (vb != 0) {
            vb[4] = 3;
        }
        P(a, 0x14) = f_SpawnWashingShedMinigameMechanismActor(a, 3);
        break;
    case 3:
        if (H(a, 0x40) != 0) {
            H(a, 0x40)--;
            if (H(a, 0x40) == 0) {
                vc = P(a, 0x14);
                if (vc != 0) {
                    vc[4] = 3;
                }
                a[7]++;
            }
        }
    case 4:
        g = (u8 *)&D_800BF870;
        if (g[0x159] == 0xFF) {
            g[0x153] = 1;
            f_SpawnWashingShedMinigameMechanismActor(a, 0);
            H(a, 0x40) = 0x78;
            a[7]++;
            break;
        }
        w = D_800BF808;
        if (w[0x39] != 0) {
            break;
        }
        if (t[0x61] != 0) {
            break;
        }
        if (D_1F800137 != 0) {
            break;
        }
        tm = *(u32 *)(w + 0x50);
        if (tm <= 300) {
            if (tm % 30 == 0) {
                q = tm / 30;
                if (q == 0) {
                    if (tm == 0) {
                        func_80074590(0x92, 0, 0);
                        g[0x153] = 2;
                        f_SpawnWashingShedMinigameMechanismActor(a, 1);
                        D_1F800137 = 2;
                        H(a, 0x40) = 0x5A;
                        a[7]++;
                        break;
                    }
                } else if (q < 4) {
                    func_80074590(0x12, 0x1E, 0x1E);
                } else {
                    func_80074590(0x12, 0x14, 0x1E);
                }
            }
        }
        w2 = D_800BF808;
        (*(s32 *)(w2 + 0x50))--;
        break;
    case 5:
        H(a, 0x40)--;
        if (H(a, 0x40) != 0) {
            break;
        }
        if (D_800BF9C3 == 1) {
            a[7]++;
        } else {
            a[7] = 8;
            D_800BF808[0] = 0;
            D_800BF808[7] = 2;
            H(a, 0x40) = 0x1C;
        }
        break;
    case 6:
        a[7]++;
        f_ExitKujaraWashingMinigame();
        break;
    case 8:
        H(a, 0x40)--;
        if (H(a, 0x40) != 0) {
            break;
        }
        a[7]++;
        D_800BF808[7] |= 0x80;
        break;
    case 9:
        r = f_UpdateKujaraWashingRetryMenu();
        if (r == 0) {
            break;
        }
        a[7]++;
        if (r == 1) {
            f_RestartKujaraWashingMinigame();
            D_800BF870.pad1[0x152] = 0x80;
            D_800BF870.pad1[0x158] = 0;
        } else {
            f_ExitKujaraWashingMinigame();
            D_800BF870.pad1[0x152] = 2;
            D_800BF870.pad1[0x158] = 0;
        }
        break;
    case 7:
    case 10:
        break;
    }
}

extern u8 D_8013E8E8[];
extern u8 D_8013E970[];
extern u8 D_8013E9B0[];
extern u8 D_8013E9C8[];
extern u8 D_8013EA08[];
void f_RunKujaraWashingLevelAdvanceDialogue(u8 *a)
{
    switch (a[6]) {
    case 0:
        if (D_800BF80F == 0) {
            a[6]++;
            func_80042354(1, 1);
            if (D_800BF870.pad1[0x159] < 9) {
                D_800BF870.pad1[0x159]++;
            }
        }
        break;
    case 1:
        a[6]++;
        if (D_800BF9CA < 3) {
            func_80040CDC(a, D_80140F7C_8010, D_8013E970);
        } else {
            func_80040CDC(a, D_80140F7C_8010, D_8013E9C8);
        }
        a[0x70] = 1;
        break;
    case 2:
        func_80041098(a);
        if (a[0x70] == 0xFF) {
            D_800E806C = 8;
            func_8006CBA8(a + 0x2C);
            a[6]++;
            func_80040CDC(a, D_80140F7C_8010, D_8013E8E8);
            a[0x70] = 1;
        }
        break;
    case 3:
        func_8006CBA8(a + 0x2C);
        func_80041098(a);
        if (a[0x70] == 0xFF) {
            a[6]++;
            if (D_800BF870.pad1[0x159] < 3) {
                func_80040CDC(a, D_80140F7C_8010, D_8013E9B0);
                if (D_800BF870.pad1[0x159] == 1) {
                    a[0x7A] = 4;
                } else {
                    a[0x7A] = 5;
                }
            } else {
                func_80040CDC(a, D_80140F7C_8010, D_8013EA08);
                if (D_800BF870.pad1[0x159] < 9) {
                    a[0x7A] = 4;
                } else {
                    a[0x7A] = 5;
                }
            }
            a[0x70] = 1;
        }
        break;
    case 4:
        func_80041098(a);
        if (a[0x70] == 0xFF) {
            a[6]++;
            func_80042310();
        }
        break;
    }
}

extern u8 D_800BF92F;
extern u8 D_8013EA20[];
extern u8 D_8013EA58[];
extern u8 D_8013EA70[];
extern u8 D_8013EAA8[];
void f_RunKujaraWashingResultDialogue(u8 *a)
{

    switch (a[6]) {
    case 0:
        if (D_800BF80F == 0) {
            s32 one = 1;
            a[6] += one;
            func_80042354(one, one);
        }
        break;
    case 1:
        a[6]++;
        if (D_800BF870.pad1[0x159] < 3) {
            func_80040CDC(a, D_80140F7C_8010, D_8013EA20);
            if (D_800BF870.pad1[0x159] < 2) {
                a[0x7A] = 0xB;
            } else {
                a[0x7A] = 0xD;
            }
        } else {
            func_80040CDC(a, D_80140F7C_8010, D_8013EA70);
            if (D_800BF870.pad1[0x159] < 9) {
                a[0x7A] = 0xA;
            } else {
                a[0x7A] = 0xC;
            }
        }
        a[0x70] = 1;
        break;
    case 2:
        func_80041098(a);
        if (a[0x70] == 0xFF) {
            D_800E806C = 8;
            func_8006CBA8(a + 0x2C);
            a[6]++;
            func_80040CDC(a, D_80140F7C_8010, D_8013E8E8);
            a[0x70] = 1;
        }
        break;
    case 3:
        func_80041098(a);
        if (a[0x70] == 0xFF) {
            a[6]++;
            if (D_800BF870.pad1[0x159] < 3) {
                func_80040CDC(a, D_80140F7C_8010, D_8013EA58);
                if (D_800BF870.pad1[0x159] < 2) {
                    a[0x7A] = 0xC;
                } else {
                    a[0x7A] = 0xE;
                }
            } else {
                func_80040CDC(a, D_80140F7C_8010, D_8013EAA8);
                if (D_800BF870.pad1[0x159] < 9) {
                    a[0x7A] = 0xB;
                } else {
                    a[0x7A] = 0xD;
                }
            }
            a[0x70] = 1;
        } else {
            func_8006CBA8(a + 0x2C);
        }
        break;
    case 4:
        func_80041098(a);
        if (a[0x70] == 0xFF) {
            func_80042310();
            if (D_800BF92F == 0xFF) {
                a[5] = 9;
            } else {
                a[5] = 3;
            }
            a[6] = 0;
        }
        break;
    }
}

extern u8 D_800BFB02;
extern M2C_UNK D_8013EAC0;
extern M2C_UNK D_80140F7C;
void f_RunKujaraWashingExpertFusePrompt(void *arg0) {
    u16 temp_v0;
    u8 temp_v1;

    temp_v1 = M2C_FIELD(arg0, u8 *, 6);
    switch (temp_v1) {                              /* irregular */
    case 0:
        if (D_800BF80F == 0) {
            M2C_FIELD(arg0, u8 *, 6) = 1U;
            func_80042354(1, 1);
            if ((u8) D_800BF870.pad1[0x159] < 9U) {
                D_800BF870.pad1[0x159] += 1;
            }
            D_800BF870.pad1[0x152] = 0;
            return;
        }
        return;
    case 1:
        M2C_FIELD(arg0, u8 *, 6) = 2U;
        func_80040CDC(arg0, &D_80140F7C, &D_8013EAC0);
        M2C_FIELD(arg0, u8 *, 0x70) = 1U;
        return;
    case 2:
        func_80041098(arg0);
        if (M2C_FIELD(arg0, u8 *, 0x70) == 0xFF) {
            if (D_800BFB02 == 0) {
                M2C_FIELD(arg0, s8 *, 5) = 6;
                M2C_FIELD(arg0, u8 *, 6) = 0U;
                func_80042310();
                return;
            }
            M2C_FIELD(arg0, u16 *, 0x40) = 0x3CU;
            M2C_FIELD(arg0, u8 *, 6) = (u8) (M2C_FIELD(arg0, u8 *, 6) + 1);
            return;
        }
        break;
    case 3:
        temp_v0 = M2C_FIELD(arg0, u16 *, 0x40) - 1;
        M2C_FIELD(arg0, u16 *, 0x40) = temp_v0;
        if ((temp_v0 << 0x10) == 0) {
            M2C_FIELD(arg0, s8 *, 5) = 6;
            M2C_FIELD(arg0, u8 *, 6) = 1U;
        }
        break;
    }
}

extern u8 D_800BF92E;
extern u8 g_WashTheKujaraStartScript[];
extern u8 g_KujaraWashingPreMinigameScript[];
extern u8 g_KujaraWashingFuseInstallScript[];
extern u8 g_KujaraWashingMissingFuseScript[];
extern u8 g_KujaraWashingExpertStartScript[];
extern u8 g_KujaraWashingExpertCompletionRewardScript[];
extern u8 g_KujaraWashingExpertCompletedDialogueScript[];
extern u8 g_KujaraWashingExpertPostRewardDialogueScript[];
extern u8 g_KujaraWashingExpertFinalDialogueScript[];
void f_RunKujaraWashingExpertInteraction(u8 *a)
{
    switch (a[5]) {
    case 0:
        switch (a[6]) {
        case 0:
            if (a[0x2B] == 3) {
                a[6]++;
                func_80042354(1, 1);
            }
            break;
        case 1:
            a[6]++;
            func_80040CDC(a, D_80140F7C_8010, g_WashTheKujaraStartScript);
            a[0x70] = 1;
            break;
        case 2:
            func_80041098(a);
            if (a[0x70] == 0xFF) {
                a[6]++;
            }
            break;
        }
        break;
    case 1:
        f_RunKujaraWashingLevelAdvanceDialogue(a);
        break;
    case 2:
        f_RunKujaraWashingResultDialogue(a);
        break;
    case 3:
        switch (a[6]) {
        case 0:
            if (a[0x2B] == 3) {
                a[6]++;
                func_80042354(1, 1);
            }
            break;
        case 1:
            a[6]++;
            func_80040CDC(a, D_80140F7C_8010, g_KujaraWashingPreMinigameScript);
            a[0x70] = 1;
            break;
        case 2:
            func_80041098(a);
            if (a[0x70] == 0xFF) {
                a[6]++;
                func_80042310();
            }
            break;
        }
        break;
    case 4:
        f_RunKujaraWashingMinigameSequence(a);
        break;
    case 5:
        f_RunKujaraWashingExpertFusePrompt(a);
        break;
    case 6:
        switch (a[6]) {
        case 0:
            if (a[0x2B] == 3) {
                a[6]++;
                func_80042354(1, 1);
            }
            break;
        case 1:
            a[6]++;
            if (D_800BFB02 != 0) {
                func_80040CDC(a, D_80140F7C_8010, g_KujaraWashingFuseInstallScript);
            } else {
                func_80040CDC(a, D_80140F7C_8010, g_KujaraWashingMissingFuseScript);
            }
            a[0x70] = 1;
            break;
        case 2:
            func_80041098(a);
            if (a[0x70] == 0xFF) {
                if (D_800BF92E == 0xFF) {
                    a[5] = 7;
                }
                a[6] = 0;
                func_80042310();
            }
            break;
        }
        break;
    case 7:
        switch (a[6]) {
        case 0:
            if (a[0x2B] == 3) {
                a[6]++;
                func_80042354(1, 1);
            }
            break;
        case 1:
            a[6]++;
            func_80040CDC(a, D_80140F7C_8010, g_KujaraWashingExpertStartScript);
            a[0x70] = 1;
            break;
        case 2:
            func_80041098(a);
            if (a[0x70] == 0xFF) {
                a[6]++;
            }
            break;
        }
        break;
    case 8:
        switch (a[6]) {
        case 0:
            if (D_800BF80F == 0) {
                a[6]++;
                func_80042354(1, 1);
                if (D_800BF870.pad1[0x159] < 9) {
                    D_800BF870.pad1[0x159]++;
                }
                D_800BF870.pad1[0x152] = 0;
            }
            break;
        case 1:
            a[6]++;
            func_80040CDC(a, D_80140F7C_8010, g_KujaraWashingExpertCompletionRewardScript);
            a[0x70] = 1;
            break;
        case 2:
            func_80041098(a);
            if (a[0x70] == 0xFF) {
                a[5] = 9;
                a[6] = 0;
                func_80042310();
            }
            break;
        }
        break;
    case 9:
        switch (a[6]) {
        case 0:
            if (a[0x2B] == 3) {
                a[6]++;
                func_80042354(1, 1);
            }
            break;
        case 1:
            a[6]++;
            func_80040CDC(a, D_80140F7C_8010, g_KujaraWashingExpertCompletedDialogueScript);
            a[0x70] = 1;
            break;
        case 2:
            func_80041098(a);
            if (a[0x70] == 0xFF) {
                a[6] = 0;
                func_80042310();
            }
            break;
        }
        break;
    case 10:
        switch (a[6]) {
        case 0:
            if (D_800BF80F == 0) {
                a[6]++;
                func_80042354(1, 1);
                D_800BF9C3 = 0;
            }
            break;
        case 1:
            a[6]++;
            func_80040CDC(a, D_80140F7C_8010, g_KujaraWashingExpertPostRewardDialogueScript);
            a[0x70] = 1;
            break;
        case 2:
            func_80041098(a);
            if (a[0x70] == 0xFF) {
                a[5] = 9;
                a[6] = 0;
                func_80042310();
            }
            break;
        }
        break;
    case 11:
        switch (a[6]) {
        case 0:
            if (D_800BF80F == 0) {
                a[6]++;
                func_80042354(1, 1);
                D_800BF9C3 = 0;
            }
            break;
        case 1:
            a[6]++;
            func_80040CDC(a, D_80140F7C_8010, g_KujaraWashingExpertFinalDialogueScript);
            a[0x70] = 1;
            break;
        case 2:
            func_80041098(a);
            if (a[0x70] == 0xFF) {
                a[5] = 9;
                a[6] = 0;
                func_80042310();
            }
            break;
        }
        break;
    }
}

extern s32 D_800ECFB8;
extern u8 D_800BFA11;
extern u8 D_8013B534[];
extern u8 D_8013B894[];
extern u8 g_KujaraWashingShedIntroScript[];
void f_UpdateKujaraWashingExpertActor(u8 *a)
{
    u8 *g;
    s32 r;
    s32 n;
    u8 v;

    switch (a[4]) {
    case 0:
        if (!(D_800BFE56 & 0x20)) {
            r = func_800519E0(a, 0xF, D_800ECFB8, D_8013B534);
        } else {
            r = func_800519E0(a, 0xF, D_800ECFB8, D_8013B894);
        }
        if (r != 0) {
            break;
        }
        W(a, 0x3C) = D_800ECF90;
        a[0] = 9;
        H(a, 0x84) = 0x80;
        H(a, 0x86) = 0x100;
        a[0xB] = 0xF;
        a[0x2B] = 0;
        a[0x29] = 0;
        a[4]++;
        switch (a[3]) {
        case 0:
            func_80077C40(a, D_80140F7C_8010, 6);
            H(a, 0x80) = 0x64;
            H(a, 0x82) = 0xC8;
            break;
        case 1:
            g = (u8 *)&D_800BF870;
            v = g[0x153];
            if (v & 0x80) {
                D_800BF858 = 0xA8C;
                a[5] = 4;
                H(a, 0x2E) = 0x3A80;
                H(a, 0x32) = -0x2C8C;
                H(a, 0x36) = 0x41D0;
                a[0x2A] = 0;
                func_80041194(a, (s16)(UH(a, 0x86) - UH(a, 0x84)), 0, 0);
                H(a, 0x80) = 0x40;
                H(a, 0x82) = 0x80;
                func_80077C40(a, D_80140F7C_8010, 1);
                break;
            }
            if (v == 0) {
                if (g[0xBE] == 0xFF) {
                    if (g[0xBF] == 0) {
                        a[5] = 7;
                    } else if (g[0xBF] == 0xFF) {
                        a[5] = 9;
                    } else {
                        a[5] = 3;
                    }
                } else if (g[0xBD] == 0xFF) {
                    a[5] = 6;
                    func_80077C40(a, D_80140F7C_8010, 0x14);
                    H(a, 0x2E) = 0x3B60;
                    H(a, 0x32) = -0x2C72;
                    H(a, 0x36) = 0x46D2;
                    H(a, 0x80) = 0x64;
                    H(a, 0x82) = 0xC8;
                    break;
                } else if (g[0xBD] == 0) {
                    a[5] = 0;
                } else {
                    a[5] = 3;
                }
                func_80077C40(a, D_80140F7C_8010, 1);
                H(a, 0x80) = 0x64;
                H(a, 0x82) = 0xC8;
            } else if (v == 1) {
                n = g[0x15A];
                if (n == 2) {
                    a[5] = 5;
                } else if (n == 9) {
                    if (g[0xBF] == 0xFF) {
                        a[5] = 0xA;
                    } else {
                        a[5] = 8;
                    }
                } else {
                    a[5] = 1;
                }
                func_80077C40(a, D_80140F7C_8010, 1);
                H(a, 0x80) = 0x64;
                H(a, 0x82) = 0xC8;
            } else {
                if (g[0xBF] == 0xFF) {
                    a[5] = 0xB;
                } else {
                    a[5] = 2;
                }
                func_80077C40(a, D_80140F7C_8010, 1);
                H(a, 0x80) = 0x64;
                H(a, 0x82) = 0xC8;
            }
            break;
        }
        break;
    case 1:
        func_8007778C(a);
        switch (a[3]) {
        case 0:
            switch (a[6]) {
            case 0:
                if (a[0x2B] == 3) {
                    a[6]++;
                    D_800BFA11 = 1;
                    func_80042354(1, 3);
                }
                break;
            case 1:
                a[6]++;
                func_80040CDC(a, D_80140F7C_8010, g_KujaraWashingShedIntroScript);
                a[0x70] = 1;
                break;
            case 2:
                func_80041098(a);
                if (a[0x70] == 0xFF) {
                    a[6]++;
                    func_80042310();
                    a[4] = 3;
                }
                break;
            }
            break;
        case 1:
            f_RunKujaraWashingExpertInteraction(a);
            break;
        }
        if (a[1] != 0) {
            func_8004190C(a);
            func_800518FC(a);
        }
        a[0x2B] = 0;
        break;
    case 2:
        break;
    case 3:
        func_8007A624(a);
        break;
    }
}

extern u8 D_8013E798[];
extern u8 D_8013EDD0[];
extern u8 D_8013EE10[];
void f_RunKujaraWashingShedUnlockDialogue(u8 *p)
{
    s32 s = p[6];

    switch (s) {
    case 0:
        if (p[0x2B] == 3) {
            p[6] = 1;
            D_800BFA11 = 1;
            func_80042354(1, 3);
        }
        break;
    case 1:
        p[6] = 2;
        func_80040CDC(p, D_80140F7C_8010, D_8013E798);
        p[0x70] = s;
        break;
    case 2:
        func_80041098(p);
        if (p[0x70] == 0xFF) {
            p[6]++;
            func_80042310();
            p[4] = 3;
        }
        break;
    }
}

extern s16 D_1F800190;
extern u16 D_1F800194;
s32 f_BeginKujaraWashingMinigameTravel(u8 *a) {
    u8 *g = D_800E7E80;
    u8 *q;
    u8 *s;
    switch (a[7]) {
    case 0:
        a[7] = 1;
        func_80042310();
        D_1F800137 = 2;
        D_800BF80F = 2;
        D_1F800190 = 0;
        g[5] = 0;
        g[6] = 0;
        g[7] = 0;
        break;
    case 1:
        D_1F800190 = 0x20;
        if (D_800BF80F == 0) {
            a[6]++;
            q = D_1F800138_5432;
            H(q, 0x4C) = 6;
            H(q, 0x4E) = 0;
            s = (u8 *)&D_800BF870;
            s[0x10] = 1;
            s[0x153] = 0x80;
            s[0x159] = 0;
            D_1F800194 = UH(g, 0x16E);
            return 1;
        }
        break;
    default:
        return 0;
    }
    return 0;
}

extern u8 D_8013E820[];
void f_RunWashTheKujaraEventStartDialogue(u8 *p)
{
    switch (p[6]) {
    case 0:
        if (p[0x2B] == 3) {
            p[6]++;
            func_80042354(1, 1);
        }
        break;
    case 1:
        p[6] = 2;
        func_80040CDC(p, D_80140F7C_8010, D_8013E820);
        p[0x70] = 1;
        break;
    case 2:
        func_80041098(p);
        if (p[0x70] == 0xFF) {
            p[6]++;
        }
        break;
    }
}

extern u8 D_8013E8B0[];
void f_RunKujaraWashingPreMinigameDialogue(u8 *p)
{
    switch (p[6]) {
    case 0:
        if (p[0x2B] == 3) {
            p[6]++;
            func_80042354(1, 1);
        }
        break;
    case 1:
        p[6] = 2;
        func_80040CDC(p, D_80140F7C_8010, D_8013E8B0);
        p[0x70] = 1;
        break;
    case 2:
        func_80041098(p);
        if (p[0x70] == 0xFF) {
            p[6]++;
            func_80042310();
        }
        break;
    }
}

extern u8 D_8013EC00[];
extern u8 D_8013EBD0[];
void f_RunWashingMachineFuseInteraction(u8 *p)
{
    switch (p[6]) {
    case 0:
        if (p[0x2B] == 3) {
            p[6] = 1;
            func_80042354(1, 1);
        }
        break;
    case 1:
        p[6] = 2;
        if (D_800BFB02) {
            func_80040CDC(p, D_80140F7C_8010, D_8013EC00);
        } else {
            func_80040CDC(p, D_80140F7C_8010, D_8013EBD0);
        }
        p[0x70] = 1;
        break;
    case 2:
        func_80041098(p);
        if (p[0x70] == 0xFF) {
            if (D_800BF92E == 0xFF) {
                p[5] = 7;
            }
            p[6] = 0;
            func_80042310();
        }
        break;
    }
}

extern u8 D_8013E868[];
void f_RunKujaraWashingExpertEventStartDialogue(u8 *p)
{
    switch (p[6]) {
    case 0:
        if (p[0x2B] == 3) {
            p[6]++;
            func_80042354(1, 1);
        }
        break;
    case 1:
        p[6] = 2;
        func_80040CDC(p, D_80140F7C_8010, D_8013E868);
        p[0x70] = 1;
        break;
    case 2:
        func_80041098(p);
        if (p[0x70] == 0xFF) {
            p[6]++;
        }
        break;
    }
}

extern u8 D_8013ED18[];
void f_RunKujaraWashingExpertCompletionReward(u8 *p)
{
    s32 s = p[6];
    u8 *g;

    switch (s) {
    case 0:
        if (D_800BF80F == 0) {
            p[6] = 1;
            func_80042354(1, 1);
            g = (u8 *)&D_800BF870;
            if (g[0x15A] < 9) {
                g[0x15A]++;
            }
            g[0x153] = 0;
        }
        break;
    case 1:
        p[6] = 2;
        func_80040CDC(p, D_80140F7C_8010, D_8013ED18);
        p[0x70] = s;
        break;
    case 2:
        func_80041098(p);
        if (p[0x70] == 0xFF) {
            p[5] = 9;
            p[6] = 0;
            func_80042310();
        }
        break;
    }
}

extern u8 D_8013ED98[];
void f_RunKujaraWashingExpertCompletedDialogue(u8 *p)
{
    switch (p[6]) {
    case 0:
        if (p[0x2B] == 3) {
            p[6]++;
            func_80042354(1, 1);
        }
        break;
    case 1:
        p[6] = 2;
        func_80040CDC(p, D_80140F7C_8010, D_8013ED98);
        p[0x70] = 1;
        break;
    case 2:
        func_80041098(p);
        if (p[0x70] == 0xFF) {
            p[6] = 0;
            func_80042310();
        }
        break;
    }
}

void f_RunKujaraWashingExpertPostRewardDialogue(u8 *p)
{
    s32 s = p[6];

    switch (s) {
    case 0:
        if (D_800BF80F == 0) {
            p[6] = 1;
            func_80042354(1, 1);
            D_800BF9C3 = 0;
        }
        break;
    case 1:
        p[6] = 2;
        func_80040CDC(p, D_80140F7C_8010, D_8013EDD0);
        p[0x70] = s;
        break;
    case 2:
        func_80041098(p);
        if (p[0x70] == 0xFF) {
            p[5] = 9;
            p[6] = 0;
            func_80042310();
        }
        break;
    }
}

void f_RunKujaraWashingExpertFinalDialogue(u8 *p)
{
    s32 s = p[6];

    switch (s) {
    case 0:
        if (D_800BF80F == 0) {
            p[6] = 1;
            func_80042354(1, 1);
            D_800BF9C3 = 0;
        }
        break;
    case 1:
        p[6] = 2;
        func_80040CDC(p, D_80140F7C_8010, D_8013EE10);
        p[0x70] = s;
        break;
    case 2:
        func_80041098(p);
        if (p[0x70] == 0xFF) {
            p[5] = 9;
            p[6] = 0;
            func_80042310();
        }
        break;
    }
}

extern s32 func_8004954C();
s32 func_80122CD4(u8 *a, s32 n) {
    if (a[2] == 0x2E) {
        if ((a[0x5F] & 7) == 2) {
            if (a[0xBE] != 0) {
                goto sub;
            }
            return 1;
        }
        if ((a[0x5F] & 7) == 3 && a[0xBE] == 1) {
            return 1;
        }
    }
    if (a[0xBE] == 0) {
        W(a, 0x2C) += H(a, 0x48) * H(a, 0x44);
        W(a, 0x34) += H(a, 0x4C) * H(a, 0x44);
    } else {
    sub:
        W(a, 0x2C) -= H(a, 0x48) * H(a, 0x44);
        W(a, 0x34) -= H(a, 0x4C) * H(a, 0x44);
    }
    if (n == 0) {
        W(a, 0x30) += H(a, 0x4A) * abs(H(a, 0x44));
    }
    return func_8004954C(a, (s16)(UH(a, 0x80) + 0x20), 0);
}

#define S_c10a(p, o) (*(s16 *)((u8 *)(p) + (o)))
static inline s32 chanceLow(u8 *a) {
    s32 r = func_8009A450();
    u8 k = a[0x1B];
    s32 m = r & 0xF;

    if (k >= 0x15) {
        return 1;
    }
    if (k >= 0x12) {
        if (m != 0) {
            return 1;
        }
    } else if (k >= 0xF) {
        if (r & 0xE) {
            return 1;
        }
    } else if (k >= 0xC) {
        if (r & 0xC) {
            return 1;
        }
    } else if (k >= 9) {
        if (r & 8) {
            return 1;
        }
    } else if (k >= 6) {
        if (m == 0) {
            return 1;
        }
    }
    return 0;
}
static inline s32 chanceHigh(u8 *a) {
    s32 r = func_8009A450();
    u8 k = a[0x1B];
    s32 m = r & 0xF;

    if (k == 0x15) {
        if (m == 0) {
            return 1;
        }
    } else if (k == 0x16) {
        if (r & 8) {
            return 1;
        }
    } else if (k == 0x17) {
        if (r & 0xC) {
            return 1;
        }
    } else if (k == 0x18) {
        if (r & 0xE) {
            return 1;
        }
    } else if (k == 0x19) {
        if (m != 0) {
            return 1;
        }
    } else {
        if (k >= 0x1A) {
            return 1;
        }
    }
    return 0;
}
void func_80122E10(u8 *a, u32 b, s32 c) {
    switch (c) {
    case 8:
        if (chanceLow(a)) {
            if (b >= 2) {
                S_c10a(a, 0x6C) = 0;
            } else {
                S_c10a(a, 0x6C) = 1;
            }
        }
        break;
    case 9:
        if (chanceLow(a)) {
            if (b >= 2) {
                S_c10a(a, 0x6C) = 4;
            } else {
                S_c10a(a, 0x6C) = 5;
            }
        }
        break;
    case 6:
        if (chanceHigh(a)) {
            S_c10a(a, 0x6C) = 4;
        }
        break;
    case 7:
        if (chanceHigh(a)) {
            S_c10a(a, 0x6C) = 5;
        }
        break;
    }
}

extern u8 D_8013EE98[];
s32 func_80123108(u8 *a) {
    s32 k;
    s32 d;
    s32 t;
    if (S_c10a(a, 0x66) != 0 || a[0x5F] != 0) {
        t = S_c10a(a, 0x6C);
        if (t == 0 || t == 2 || t == 4 || t == 6) {
            S_c10a(a, 0x6C) = (func_8009A450() % 4) * 2 + 1;
        } else if (t == 1 || t == 3 || t == 5 || t == 7) {
            S_c10a(a, 0x6C) = (func_8009A450() % 4) * 2;
        } else {
            S_c10a(a, 0x6C) = 0;
        }
        k = 2;
    } else {
        u8 *g = D_800E7E80;
        s16 dx = U(a, 0x2E) - U(g, 0x2E);
        s16 dz = U(a, 0x36) - U(g, 0x36);
        s16 dy = U(a, 0x32) - U(g, 0x32);
        d = func_80084080(dx * dx + dz * dz + dy * dy);
        if (d >= 0x3C1) {
            k = 3;
        } else if (d >= 0x281) {
            k = 2;
        } else if (d >= 0x141) {
            k = 1;
            if (a[0x1B] >= 0x1B) {
                k = 2;
            }
        } else {
            k = 3;
            if (a[0x1B] >= 0x1C) {
                k = 0;
            }
        }
        S_c10a(a, 0x6C) = D_8013EE98[(func_8009A450() & 0xF) + k * 16] - 1;
    }
    func_80122E10(a, k, S_c10a(a, 0x6C));
    return S_c10a(a, 0x6C);
}

extern u8 D_800E7EAA;
/* func_801266E8, inlined */
static inline void func_801266E8_inl(u8 *a, u8 *b, s32 k)
{
    s16 dx, dz;

    if (k == 0) {
        dx = *(u16 *)(b + 0x2E) - *(u16 *)(a + 0x2E);
        dz = *(u16 *)(b + 0x36) - *(u16 *)(a + 0x36);
    } else {
        dx = *(u16 *)(a + 0x2E) - *(u16 *)(b + 0x2E);
        dz = *(u16 *)(a + 0x36) - *(u16 *)(b + 0x36);
    }
    a[0xBE] = func_80077768((s16)func_80085690(-dz, dx), *(s16 *)(a + 0x60), 0);
    func_8004130C(a, 0);
    a[0x46] = a[0xBE];
}
void func_80123318(u8 *a)
{
    s32 n, d, v;
    s16 m;

    switch (a[6]) {
    case 0:
        a[6]++;
        func_801266E8_inl(a, D_800E7E80, H(a, 0x64));
        func_80077C40(a, D_80142108, 2);
        n = a[0x1B] + 1;
        if (n >= 0x14) {
            n = 0x13;
        }
        d = 0x22;
        d -= D_800BF85C;
        d -= n;
        v = 0x50000 / d;
        H(a, 0x44) = v;
        H(a, 0x4E) = -(v / d);
        break;
    case 1:
        if (!(D_1F80017C_0fe7 & 7)) {
            if (a[0x2A] == D_800E7EAA) {
                func_80074590(0x89, 0, -0x14);
            }
            func_8003116C(0, a + 0x2C, -0x32);
        }
        m = H(a, 0x44) + H(a, 0x4E);
        H(a, 0x44) = m;
        if (m <= 0) {
            a[6] = 4;
            break;
        }
        if (func_80122CD4(a, 0)) {
            a[6] = 2;
            func_80077C40(a, D_80142108, 3);
            H(a, 0x44) = 0x400;
            H(a, 0x4A) = -0x1100;
            H(a, 0x50) = 0x60;
        } else {
            U(a, 0x32) += 8;
        func_8004766C(a);
        a[0x29] |= func_80049250(a, 0, (s16)(H(a, 0x86) - H(a, 0x84)));
        if (a[0x29] != 0) {
            func_80049674(a);
            if (a[0x46] & 1) {
                H(a, 0x56) = (D_1F8001A0 - 0x800) & 0xFFF;
            } else {
                H(a, 0x56) = D_1F8001A0;
            }
            {
                u16 y = D_1F8001A2;
                u16 x = D_1F8001A0;
                H(a, 0x58) = y;
                H(a, 0x60) = x;
                H(a, 0x62) = y;
            }
        } else {
            func_80049760(a);
        }
            if (a[0x29] != 0) {
                break;
            }
            a[6] = 3;
            func_80077C40(a, D_80142108, 3);
            H(a, 0x44) = 0x200;
            H(a, 0x4A) = -0x800;
            H(a, 0x50) = 0x180;
        }
        if (a[0x2A] == D_800E7EAA) {
            func_80074590(0x8A, 0, -0x14);
        }
        break;
    case 2:
        H(a, 0x66) = func_80122CD4(a, 1);
        *(s32 *)(a + 0x30) += H(a, 0x4A) << 8;
        m = H(a, 0x4A) + H(a, 0x50);
        H(a, 0x4A) = m;
        if (m <= 0) {
            break;
        }
        H(a, 0x50) = 0x180;
        func_8004766C(a);
        a[0x29] |= func_80049250(a, 0, (s16)(H(a, 0x86) - H(a, 0x84)));
        if (a[0x29] != 0) {
            func_80049674(a);
            if (a[0x46] & 1) {
                H(a, 0x56) = (D_1F8001A0 - 0x800) & 0xFFF;
            } else {
                H(a, 0x56) = D_1F8001A0;
            }
            {
                u16 y = D_1F8001A2;
                u16 x = D_1F8001A0;
                H(a, 0x58) = y;
                H(a, 0x60) = x;
                H(a, 0x62) = y;
            }
        } else {
            func_80049760(a);
        }
        if (a[0x29] != 0) {
            a[6] = 4;
            if (a[0x2A] == D_800E7EAA) {
                func_80074590(0x89, 0, -0x14);
            }
            func_8003116C(0, a + 0x2C, -0x32);
        }
        break;
    case 3:
        H(a, 0x66) = func_80122CD4(a, 1);
        *(s32 *)(a + 0x30) += H(a, 0x4A) << 8;
        H(a, 0x4A) += H(a, 0x50);
        func_8004766C(a);
        a[0x29] |= func_80049250(a, 0, (s16)(H(a, 0x86) - H(a, 0x84)));
        if (a[0x29] != 0) {
            func_80049674(a);
            if (a[0x46] & 1) {
                H(a, 0x56) = (D_1F8001A0 - 0x800) & 0xFFF;
            } else {
                H(a, 0x56) = D_1F8001A0;
            }
            {
                u16 y = D_1F8001A2;
                u16 x = D_1F8001A0;
                H(a, 0x58) = y;
                H(a, 0x60) = x;
                H(a, 0x62) = y;
            }
        } else {
            func_80049760(a);
        }
        if (a[0x29] != 0) {
            a[6] = 4;
            if (a[0x2A] == D_800E7EAA) {
                func_80074590(0x89, 0, -0x14);
            }
            func_8003116C(0, a + 0x2C, -0x32);
        }
        break;
    case 4:
        a[5] = 10;
        a[6] = 0;
        H(a, 0x44) = 0;
        break;
    }
}

void func_80123880(u8 *a)
{
    s32 n, d, v, t;
    s16 m;
    s32 st = a[6];
    s32 one = 1;

    switch (st) {
    case 0:
        a[6] = one;
        func_801266E8_inl(a, D_800E7E80, H(a, 0x64));
        func_80077C40(a, D_80142108, 3);
        n = a[0x1B] * 3 + 1;
        if (n >= 0x14) {
            n = 0x13;
        }
        v = 0x44400;
        d = 0x20;
        d -= D_800BF85C;
        d -= n;
        v = v / d;
        H(a, 0x6A) = d;
        H(a, 0x4A) = -v;
        m = 0x3200 / H(a, 0x6A);
        H(a, 0x44) = m;
        H(a, 0x4E) = m;
        H(a, 0x44) = 0;
        H(a, 0x50) = v / d;
        if (a[0x2A] == D_800E7EAA) {
            func_80074590(0x8A, 0, -0x14);
        }
        break;
    case 1:
        *(s32 *)(a + 0x30) += H(a, 0x4A) << 8;
        m = H(a, 0x4A) + H(a, 0x50);
        H(a, 0x4A) = m;
        if (m >= 0) {
            a[6]++;
            H(a, 0x50) = H(a, 0x50) * 3;
            func_80077C40(a, D_80142108, 5);
            H(a, 0x40) = 0;
            a[0xBF] = 0;
        }
        break;
    case 2:
        if (!(D_1F80017C_0fe7 & 3)) {
            H(a, 0x40) = (H(a, 0x40) + 1) & 3;
            func_80077C40(a, D_80142108, H(a, 0x40) + 5);
        }
        H(a, 0x44) += H(a, 0x4E);
        if (H(a, 0x44) > H(a, 0x4E) * 16) {
            H(a, 0x44) = H(a, 0x4E) * 16;
        }
        H(a, 0x66) = func_80122CD4(a, 1);
        *(s32 *)(a + 0x30) += H(a, 0x4A) << 8;
        {
        u8 bf = a[0xBF];
        if (bf == 0) {
            m = H(a, 0x4A) + H(a, 0x50);
            H(a, 0x4A) = m;
            if (m > 0x1800) {
                a[0xBF] = one;
            }
        } else if (bf == one) {
            m = H(a, 0x4A) - 0x100;
            H(a, 0x4A) = m;
            if (m < 0x1000) {
                a[0xBF] = st;
            }
        }
        }
        func_8004766C(a);
        a[0x29] |= func_80049250(a, 0, (s16)(H(a, 0x86) - H(a, 0x84)));
        if (a[0x29] != 0) {
            func_80049674(a);
            if (a[0x46] & 1) {
                H(a, 0x56) = (D_1F8001A0 - 0x800) & 0xFFF;
            } else {
                H(a, 0x56) = D_1F8001A0;
            }
            {
                u16 y = D_1F8001A2;
                u16 x = D_1F8001A0;
                H(a, 0x58) = y;
                H(a, 0x60) = x;
                H(a, 0x62) = y;
            }
        } else {
            func_80049760(a);
        }
        if (a[0x29] != 0) {
            a[5] = 10;
            a[6] = 0;
            if (a[0x2A] == D_800E7EAA) {
                func_80074590(0x89, 0, -0x14);
            }
            func_8003116C(0, a + 0x2C, -0x32);
        }
        break;
    }
}

extern u8 D_800E7EAA;
void func_80123CE8(u8 *a)
{
    s32 n, d, v, t;
    s16 m;

    switch (a[6]) {
    case 0:
        a[6] = 1;
        func_801266E8_inl(a, D_800E7E80, H(a, 0x64));
        func_80077C40(a, D_80142108, 3);
        H(a, 0x40) = 0;
    case 1:
        n = a[0x1B] * 3 + 1;
        a[6]++;
        if (n >= 0x14) {
            n = 0x13;
        }
        v = 0x34800;
        d = 0x20;
        d -= D_800BF85C;
        d -= n;
        v = v / d;
        H(a, 0x6A) = d;
        H(a, 0x4A) = -v;
        H(a, 0x44) = 0x15400 / H(a, 0x6A);
        H(a, 0x50) = v / d;
        if (a[0x2A] == D_800E7EAA) {
            func_80074590(0x8A, 0, -0x14);
        }
        break;
    case 2:
        H(a, 0x66) = func_80122CD4(a, 1);
        *(s32 *)(a + 0x30) += H(a, 0x4A) << 8;
        m = H(a, 0x4A) + H(a, 0x50);
        H(a, 0x4A) = m;
        if (H(a, 0x50) < m) {
            a[6]++;
            H(a, 0x50) = H(a, 0x50) * 2;
        }
        break;
    case 3:
        H(a, 0x66) = func_80122CD4(a, 1);
        *(s32 *)(a + 0x30) += H(a, 0x4A) << 8;
        m = H(a, 0x4A) + H(a, 0x50);
        H(a, 0x4A) = m;
        if (m <= 0) {
            H(a, 0x4A) = 0x7FFF;
        }
        func_8004766C(a);
        a[0x29] |= func_80049250(a, 0, (s16)(H(a, 0x86) - H(a, 0x84)));
        if (a[0x29] != 0) {
            func_80049674(a);
            if (a[0x46] & 1) {
                H(a, 0x56) = (D_1F8001A0 - 0x800) & 0xFFF;
            } else {
                H(a, 0x56) = D_1F8001A0;
            }
            {
                u16 y = D_1F8001A2;
                u16 x = D_1F8001A0;
                H(a, 0x58) = y;
                H(a, 0x60) = x;
                H(a, 0x62) = y;
            }
        } else {
            func_80049760(a);
        }
        if (a[0x29] != 0) {
            if (++H(a, 0x40) >= 3 || H(a, 0x66) != 0) {
                a[5] = 10;
                a[6] = 0;
            } else {
                a[6] = 1;
            }
            if (a[0x2A] == D_800E7EAA) {
                func_80074590(0x89, 0, -0x14);
            }
            func_8003116C(0, a + 0x2C, -0x32);
        }
        break;
    }
}

void func_801240E4(u8 *a)
{
    s32 n, d, v, t;
    s16 m;

    switch (a[6]) {
    case 0:
        a[6] = 1;
        func_801266E8_inl(a, D_800E7E80, H(a, 0x64));
        func_80077C40(a, D_80142108, 3);
        n = a[0x1B] * 3 + 1;
        if (n >= 0x14) {
            n = 0x13;
        }
        v = 0x34800;
        d = 0x20;
        d -= D_800BF85C;
        d -= n;
        v = v / d;
        H(a, 0x6A) = d;
        H(a, 0x4A) = -v;
        H(a, 0x44) = 0x19000 / H(a, 0x6A);
        H(a, 0x50) = v / d;
        if (a[0x2A] == D_800E7EAA) {
            func_80074590(0x8A, 0, -0x14);
        }
        break;
    case 1:
        H(a, 0x66) = func_80122CD4(a, 1);
        *(s32 *)(a + 0x30) += H(a, 0x4A) << 8;
        m = H(a, 0x4A) + H(a, 0x50);
        H(a, 0x4A) = m;
        if (H(a, 0x50) < m) {
            H(a, 0x40) = 0x3C;
            H(a, 0x42) = 0;
            a[6]++;
        }
        break;
    case 2:
        H(a, 0x42) += 0x80;
        *(s32 *)(a + 0x30) += func_80083E80(H(a, 0x42)) << 7;
        if (--H(a, 0x40) == 0) {
            a[6]++;
            H(a, 0x50) = H(a, 0x50) * 2;
        }
        break;
    case 3:
        *(s32 *)(a + 0x30) += H(a, 0x4A) << 8;
        m = H(a, 0x4A) + H(a, 0x50);
        H(a, 0x4A) = m;
        if (m <= 0) {
            H(a, 0x4A) = 0x7FFF;
        }
        func_8004766C(a);
        a[0x29] |= func_80049250(a, 0, (s16)(H(a, 0x86) - H(a, 0x84)));
        if (a[0x29] != 0) {
            func_80049674(a);
            if (a[0x46] & 1) {
                H(a, 0x56) = (D_1F8001A0 - 0x800) & 0xFFF;
            } else {
                H(a, 0x56) = D_1F8001A0;
            }
            {
                u16 y = D_1F8001A2;
                u16 x = D_1F8001A0;
                H(a, 0x58) = y;
                H(a, 0x60) = x;
                H(a, 0x62) = y;
            }
        } else {
            func_80049760(a);
        }
        if (a[0x29] != 0) {
            a[5] = 10;
            a[6] = 0;
            if (a[0x2A] == D_800E7EAA) {
                func_80074590(0x89, 0, -0x14);
            }
            func_8003116C(0, a + 0x2C, -0x32);
        }
        break;
    }
}

void func_801244DC(u8 *a)
{
    s32 n, d, v, t;
    s16 m;

    switch (a[6]) {
    case 0:
        a[6] = 1;
        func_801266E8_inl(a, D_800E7E80, H(a, 0x64));
        func_80077C40(a, D_80142108, 3);
        n = a[0x1B] * 3 + 1;
        if (n >= 0x14) {
            n = 0x13;
        }
        v = 0x34800;
        d = 0x20;
        d -= D_800BF85C;
        d -= n;
        v = v / d;
        H(a, 0x6A) = d;
        H(a, 0x4A) = -v;
        H(a, 0x50) = v / d;
        if (a[0x2A] == D_800E7EAA) {
            func_80074590(0x8A, 0, -0x14);
        }
        break;
    case 1:
        *(s32 *)(a + 0x30) += H(a, 0x4A) << 8;
        m = H(a, 0x4A) + H(a, 0x50);
        H(a, 0x4A) = m;
        if (H(a, 0x50) < m) {
            a[6]++;
            H(a, 0x50) = H(a, 0x50) * 2;
        }
        break;
    case 2:
        *(s32 *)(a + 0x30) += H(a, 0x4A) << 8;
        m = H(a, 0x4A) + H(a, 0x50);
        H(a, 0x4A) = m;
        if (m <= 0) {
            H(a, 0x4A) = 0x7FFF;
        }
        func_8004766C(a);
        a[0x29] |= func_80049250(a, 0, (s16)(H(a, 0x86) - H(a, 0x84)));
        if (a[0x29] != 0) {
            func_80049674(a);
            if (a[0x46] & 1) {
                H(a, 0x56) = (D_1F8001A0 - 0x800) & 0xFFF;
            } else {
                H(a, 0x56) = D_1F8001A0;
            }
            {
                u16 y = D_1F8001A2;
                u16 x = D_1F8001A0;
                H(a, 0x58) = y;
                H(a, 0x60) = x;
                H(a, 0x62) = y;
            }
        } else {
            func_80049760(a);
        }
        if (a[0x29] != 0) {
            a[5] = 10;
            a[6] = 0;
            if (a[0x2A] == D_800E7EAA) {
                func_80074590(0x89, 0, -0x14);
            }
            func_8003116C(0, a + 0x2C, -0x32);
        }
        break;
    }
}

void func_80124828(u8 *a) {
    s16 m;
    switch (a[6]) {
    case 0:
        a[6] = 1;
        H(a, 0x4A) = -0x2600;
        H(a, 0x50) = 0x200;
        a[0xBE] = func_80077768(a[0x2B] << 4, H(a, 0x60), 0);
        if (a[2] == 0x42) {
            H(a, 0x44) = 0x6C0;
        } else {
            H(a, 0x44) = 0;
        }
        func_80074590(0x8B, 0, -0x28);
        break;
    case 1:
        func_80122CD4(a, 1);
        U(a, 0x58) += 0x200;
        W(a, 0x30) += H(a, 0x4A) << 8;
        m = H(a, 0x4A) + H(a, 0x50);
        H(a, 0x4A) = m;
        if (m > 0) {
            a[6]++;
        }
        break;
    case 2:
        func_80122CD4(a, 1);
        U(a, 0x58) += 0x200;
        W(a, 0x30) += H(a, 0x4A) << 8;
        H(a, 0x4A) += H(a, 0x50);
        func_8004766C(a);
        a[0x29] |= func_80049250(a, 0, (s16)(H(a, 0x86) - H(a, 0x84)));
        if (a[0x29] != 0) {
            func_80049674(a);
            if (a[0x46] & 1) {
                H(a, 0x56) = (D_1F8001A0 - 0x800) & 0xFFF;
            } else {
                H(a, 0x56) = D_1F8001A0;
            }
            {
                u16 y = D_1F8001A2;
                u16 x = D_1F8001A0;
                H(a, 0x58) = y;
                H(a, 0x60) = x;
                H(a, 0x62) = y;
            }
        } else {
            func_80049760(a);
        }
        if (a[0x29] != 0) {
            a[0] = 1;
            a[4] = 1;
            a[5] = func_80123108(a);
            a[6] = 0;
            a[7] = 0;
            func_80074590(0x89, 0, -0x14);
            func_8003116C(0, a + 0x2C, -0x32);
        }
        break;
    }
}

typedef struct { s16 h0, h2; } A64V;
static inline s32 a64_chk(u8 *a) {
    if (((s32 (*)())func_8010BE54)(a, 1)) {
        return 1;
    }
    if (a[0x46] == 8) {
        if (func_80049250(a, 0, (s16)(H(a, 0x86) - H(a, 0x84)))) {
            a[0x2B] = 1;
        }
        func_8004954C(a, (s16)(U(a, 0x80) + 0x20), 0);
    } else {
        if (func_800495AC(a, 0, 0)) {
            a[0x2B] = 1;
        }
    }
    return a[0x2B];
}
void func_80124A64(u8 *a)
{
    u8 *g = D_800E7E80;
    A64V v;
    s16 m;

    switch (a[6]) {
    case 0: {
        s32 t = g[0x14A];
        if (t & 8) {
            H(a, 0x52) = 0x400;
            a[0x46] = 8;
        } else if (t & 1) {
            H(a, 0x52) = 0x800;
            a[0x46] = 1;
        } else {
            H(a, 0x52) = 0;
            a[0x46] = 0;
        }
        H(a, 0x44) = 0x6E;
        a[6]++;
        func_80077C40(a, D_80142108, 3);
        D_1F800137 = 2;
        D_800E806C = 8;
        func_8006CBA8(a + 0x2C);
        break;
    }
    case 1:
        a[6]++;
        D_800BF841_5a20 = 1;
    case 2:
        func_8006CBA8(a + 0x2C);
        U(a, 0x58) += 0x200;
        W(a, 0x30) += (func_80083E80(H(a, 0x52)) * H(a, 0x44)) << 4;
        {
        s32 r, x, z;
        r = (func_80083F50(H(a, 0x52)) * H(a, 0x44)) >> 4;
        x = H(a, 0x48) * r;
        W(a, 0x2C) += x;
        z = H(a, 0x4C) * r;
        W(a, 0x34) += z;
        if (!(a[0x46] & 8)) {
            H(a, 0x56) = func_80085690(-z, x);
        }
        }
        func_8004766C(a);
        func_80049760(a);
        if (a64_chk(a)) {
            if (a[0x2B] & 0x80) {
                a[4] = 4;
                a[5] = 0;
                a[6] = 0;
                a[7] = 0;
            } else {
                func_80074590(0xE, 0, 0);
                v.h0 = U(a, 0x56);
                if (a[0x46] == 8) {
                    v.h2 = 0x400;
                } else {
                    v.h2 = 0;
                }
                func_80031470(2, a + 0x2C, 0, &v);
                a[6]++;
            }
            func_80074590(0x8B, 0, -0x28);
        }
        break;
    case 3:
        H(a, 0x40) = 6;
        a[0] = 3;
        H(a, 0x44) = 8;
        a[6]++;
        {
        s32 t = a[0x46];
        if (!(t & 8)) {
            if (t & 1) {
                a[0x46] = 0;
                H(a, 0x52) = 0;
            } else {
                a[0x46] = 1;
                H(a, 0x52) = 0x800;
            }
        }
        }
        H(a, 0x4A) = -0x2600;
        H(a, 0x50) = 0x200;
    case 4:
        if (--H(a, 0x40) == 0) {
            s32 t;
            a[6]++;
            t = D_800BF9C3;
            D_800E806C = 0;
            if ((t & 0x80) || t == 0) {
                D_1F800137 = 0;
            }
            D_800BF841_5a20 = 0;
        }
    case 5:
        U(a, 0x58) += 0x200;
        {
        s32 r, x, z;
        r = (func_80083F50(H(a, 0x52)) * H(a, 0x44)) >> 4;
        x = H(a, 0x48) * r;
        W(a, 0x2C) += x;
        z = H(a, 0x4C) * r;
        W(a, 0x34) += z;
        if (!(a[0x46] & 8)) {
            H(a, 0x56) = func_80085690(-z, x);
        }
        }
        func_8004954C(a, (s16)(U(a, 0x80) + 0x20), 0);
        W(a, 0x30) += H(a, 0x4A) << 8;
        m = H(a, 0x4A) + H(a, 0x50);
        H(a, 0x4A) = m;
        if (m <= 0) {
            break;
        }
        if (m > 0x3000) {
            H(a, 0x4A) = 0x3000;
        }
        func_8004766C(a);
        a[0x29] |= func_80049250(a, 0, (s16)(H(a, 0x86) - H(a, 0x84)));
        if (a[0x29] != 0) {
            func_80049674(a);
            if (a[0x46] & 1) {
                H(a, 0x56) = (D_1F8001A0 - 0x800) & 0xFFF;
            } else {
                H(a, 0x56) = D_1F8001A0;
            }
            {
                u16 y = D_1F8001A2;
                u16 x = D_1F8001A0;
                H(a, 0x58) = y;
                H(a, 0x60) = x;
                H(a, 0x62) = y;
            }
        } else {
            func_80049760(a);
        }
        if (a[0x29] != 0) {
            a[4] = 1;
            a[5] = func_80123108(a);
            a[6] = 0;
            a[0] = 1;
            H(a, 0x58) = 0;
            func_80074590(0x89, 0, -0x14);
            func_8003116C(0, a + 0x2C, -0x32);
        }
        break;
    }
}

void func_80124FE4(u8 *a) {
    u8 *g = D_800E7E80;
    s16 m;
    switch (a[6]) {
    case 0:
        H(a, 0x4A) = -0x2000;
        a[6] = 1;
        H(a, 0x50) = 0x200;
        m = g[0x147];
        H(a, 0x44) = 0x800;
        a[0xBE] = m & 1;
        break;
    case 1:
        func_80122CD4(a, 1);
        U(a, 0x58) += 0x200;
        W(a, 0x30) += H(a, 0x4A) << 8;
        m = H(a, 0x4A) + H(a, 0x50);
        H(a, 0x4A) = m;
        if (m > 0) {
            a[6]++;
        }
        break;
    case 2:
        func_80122CD4(a, 1);
        U(a, 0x58) += 0x200;
        W(a, 0x30) += H(a, 0x4A) << 8;
        H(a, 0x4A) += H(a, 0x50);
        func_8004766C(a);
        a[0x29] |= func_80049250(a, 0, (s16)(H(a, 0x86) - H(a, 0x84)));
        if (a[0x29] != 0) {
            func_80049674(a);
            if (a[0x46] & 1) {
                H(a, 0x56) = (D_1F8001A0 - 0x800) & 0xFFF;
            } else {
                H(a, 0x56) = D_1F8001A0;
            }
            {
                u16 y = D_1F8001A2;
                u16 x = D_1F8001A0;
                H(a, 0x58) = y;
                H(a, 0x60) = x;
                H(a, 0x62) = y;
            }
        } else {
            func_80049760(a);
        }
        if (a[0x29] != 0) {
            a[0] = 1;
            a[4] = 1;
            a[5] = func_80123108(a);
            a[6] = 0;
            a[7] = 0;
            func_80074590(0x89, 0, -0x14);
            func_8003116C(0, a + 0x2C, -0x32);
        }
        break;
    }
}

extern s32 D_800BF854;
extern u16 D_1F8000EE;
static inline void launch_cam(u8 *a) {
    u8 *c = D_800E8008;
    a[1] = 0;
    U(c, 0x3A) = U(a, 0x2E);
    U(c, 0x3E) = U(a, 0x32);
    U(c, 0x42) = U(a, 0x36);
    H(c, 0x6C) = -D_1F8000EE;
    H(c, 0x6E) = 0x120;
    if (D_800BF854 < 3) {
        H(c, 0x70) = 0x200;
    } else {
        H(c, 0x70) = -0x200;
    }
}
void f_UpdateKujaraWashingLaunchMotion(u8 *a) {
    switch (a[6]) {
    case 0:
        a[6] = 1;
        U(a, 0x58) += 0x200;
        W(a, 0x30) += (func_80083E80(H(a, 0x52)) * H(a, 0x44)) << 4;
        {
            s32 r, x, z;
            r = (func_80083F50(H(a, 0x52)) * H(a, 0x44)) >> 4;
            x = H(a, 0x48) * r;
            W(a, 0x2C) += x;
            z = H(a, 0x4C) * r;
            W(a, 0x34) += z;
            if (!(a[0x46] & 8)) {
                H(a, 0x56) = func_80085690(-z, x);
            }
        }
        break;
    case 1:
        if (D_800BF9C9 & 0x80) {
            a[6] = 2;
            D_800E806C = 0x11;
            H(a, 0x40) = 10;
            H(a, 0x4E) = ((H(a, 0x6E) - H(a, 0x2E)) << 4) / H(a, 0x40);
            H(a, 0x50) = ((H(a, 0x70) - H(a, 0x32)) << 4) / H(a, 0x40);
            H(a, 0x52) = ((H(a, 0x72) - H(a, 0x36)) << 4) / H(a, 0x40);
        }
        launch_cam(a);
        break;
    case 2:
        if (--H(a, 0x40) == 0) {
            a[6] = 0;
            a[5]++;
            D_800BF870_5a20[0x159] &= 0x7F;
        }
        W(a, 0x2C) += H(a, 0x4E) << 12;
        W(a, 0x30) += H(a, 0x50) << 12;
        W(a, 0x34) += H(a, 0x52) << 12;
        launch_cam(a);
        if (!(D_1F80017C_0fe7 & 7)) {
            func_80074590(0x93, 0, 0);
        }
        break;
    }
}

#define U_0cc7(p, o) (*(u16 *)((p) + (o)))
#define S(p, o) (*(s16 *)((p) + (o)))
#define W_c789(p, o) (*(s32 *)((p) + (o)))
#define E16(o) MEMBER_AT(u16, D_800E8008, o)
extern u16 D_8013EE74[][3];
void func_80125560(u8 *a)
{
    u16 *p;
    s32 dx, dy, dz;
    s32 n; u16 (*tb)[3]; s32 i;
    u16 z;

    switch (a[6]) {
    case 0:
        a[6] = 1;
        i = D_800BF854;
        tb = D_8013EE74;
        p = tb[i];
        S(a, 0x7A) = p[0] - 0x1C2;
        S(a, 0x7C) = p[1] - 0xE1;
        S(a, 0x7E) = p[2];
        S(a, 0x40) = 0x2D;
        S(a, 0x4E) = ((S(a, 0x7A) - S(a, 0x2E)) << 4) / S(a, 0x40);
        S(a, 0x50) = ((S(a, 0x7C) - S(a, 0x32)) << 4) / S(a, 0x40);
        S(a, 0x52) = ((S(a, 0x7E) - S(a, 0x36)) << 4) / S(a, 0x40);
        break;
    case 1:
        if (--S(a, 0x40) == 0) {
            S(a, 0x40) = 0xA;
            a[6]++;
        }
        W_c789(a, 0x2C) += S(a, 0x4E) << 12;
        W_c789(a, 0x30) += S(a, 0x50) << 12;
        W_c789(a, 0x34) += S(a, 0x52) << 12;
        break;
    case 2:
        if (--S(a, 0x40) == 0) {
            a[6] = 0;
            a[5]++;
        }
        break;
    }
    if ((D_1F80017C_0fe7 & 7) == 0) {
        func_80074590(0x93, 0, 0);
    }
    E16(0x3A) = U_0cc7(a, 0x2E);
    E16(0x3E) = U_0cc7(a, 0x32);
    E16(0x42) = U_0cc7(a, 0x36);
    E16(0x6C) = -D_1F8000EE;
    E16(0x6E) = 0x80;
    E16(0x70) = 0;
    a[1] = 0;
}

#define PC(a,i) (((u8 **)((a) + 0xC0))[i])
void func_801257E8(u8 *a) {
    s32 i;
    s32 j;
    u8 *e;
    switch (a[6]) {
    case 0:
        for (i = 0; i < 5; i++) {
            func_80051B04(PC(a,i), 0x1C, i);
        }
        a[0] = 2;
        H(a,0x40) = 0xF;
        H(a,0x50) = 0x200;
        H(a,0x4A) = 0;
        a[6]++;
        H(a,0x2E) = H(a,0x7A);
        H(a,0x32) = H(a,0x7C);
        H(a,0x36) = H(a,0x7E);
        H(a,0x56) = UH(a,0x60) + 0x400;
        H(a,0x58) = (func_8009A450() & 0xF) << 8;
        break;
    case 1:
        if (UH(a,0x40) & 1) {
            func_8003116C(0x60C, a + 0x2C, -0x32);
        }
        if (--H(a,0x40) == 0) {
            a[6]++;
        }
        H(a,0x2E) += 0x1E;
        W(a,0x30) += H(a,0x4A) << 8;
        H(a,0x4A) += H(a,0x50);
        H(a,0x58) += 0x100;
        break;
    case 2:
        a[0xD] = 4;
        PC(a,0)[0x3F] = 0x48;
        for (j = 1; j < a[9]; j++) {
            PC(a,j)[0x3F] = 0x30;
        }
        a[6] = 0;
        a[5]++;
        func_80074590(0x10, 3, 0);
        func_8003116C(0, a + 0x2C, -0x32);
        break;
    }
    e = D_800E8008;
    H(e,0x3A) = H(a,0x2E);
    H(e,0x3E) = H(a,0x32);
    H(e,0x42) = H(a,0x36);
    H(e,0x6C) = -D_1F8000EE;
    H(e,0x70) = 0;
    H(e,0x6E) = 0x80;
}

extern u8 D_80142108_5a20[];
extern u8 D_800BF808_5a20[];
extern u8 D_800E8008_5a20[];
extern u16 D_1F8000EE_5a20;
extern u8 D_800E806C_5a20;
extern u8 D_1F800137_5a20;
void f_FinishKujaraWashingRoundActorMotion(u8 *a)
{
    u8 *cam;

    switch (a[6]) {
    case 0:
        a[6] = 1;
        func_80077C40(a, D_80142108_5a20, 0);
        H(a, 0x58) = 0;
        H(a, 0x40) = 0x14;
    case 1:
        H(a, 0x40)--;
        if (H(a, 0x40) == 0) {
            u8 *g = D_800BF808_5a20;

            a[6]++;
            W(g, 0x54)++;
            {
                u8 *gs = D_800BF870_5a20;

                if (gs[0x159] == 0x3F) {
                    gs[0x159] = 0xFF;
                }
            }
        } else if (H(a, 0x40) == 0x10) {
            func_80074590(0x10, 3, 0);
        }
        cam = D_800E8008_5a20;
        H(cam, 0x3A) = U(a, 0x2E);
        H(cam, 0x3E) = U(a, 0x32);
        H(cam, 0x42) = U(a, 0x36);
        H(cam, 0x6C) = -D_1F8000EE_5a20;
        H(cam, 0x70) = 0;
        H(cam, 0x6E) = 0x80;
        break;
    case 2:
        a[6] = 3;
        D_800E806C_5a20 = 0;
        {
            u8 *gs = D_800BF870_5a20;

            if (gs[0x159] != 0xFF) {
                D_800BF841_5a20 = 0;
                if ((gs[0x153] & 0x80) || gs[0x153] == 0) {
                    D_1F800137_5a20 = 0;
                }
            }
        }
        break;
    }
}

extern s32 D_800ECFC8;
extern s32 D_800ECFC4;
extern s32 D_800ECFD8;
extern u8 D_8013B9C4[];
extern u16 D_8013EE50[][3];
u8 func_8010BE54(u8 *a, s32 b);
/* func_80126924, inlined */
static inline void func_80126924_inl(u8 *a)
{
    switch (a[6]) {
    case 0:
        a[6]++;
        *(s16 *)(a + 0x40) = 0x5A;
        func_80077C40(a, D_80142108, 9);
        break;
    case 1:
        if (--*(s16 *)(a + 0x40) == 0) {
            a[5] = func_80123108(a);
            a[6] = 0;
        }
        break;
    }
}
/* func_801269B8, inlined */
static inline void func_801269B8_inl(u8 *a)
{
    s32 t;

    switch (a[6]) {
    case 0:
        if (a[0x1B] < 7) {
            t = 10;
        } else {
            t = 0x10 - a[0x1B];
            if (t <= 0) {
                a[6] = 2;
                break;
            }
        }
        *(s16 *)(a + 0x40) = t;
        a[6]++;
        func_80077C40(a, D_80142108, 0);
        break;
    case 1:
        if (--*(s16 *)(a + 0x40) == 0) {
            a[6]++;
        }
        break;
    case 2:
        a[5] = func_80123108(a);
        a[6] = 0;
        break;
    }
}
void f_UpdateKujaraWashingMinigameKujaraActor(u8 *a) {
    switch (a[4]) {
    case 0:
        switch (a[5]) {
        case 0: {
            u8 *g = D_800BF870_5a20;
            s32 one = 1;
            s32 i;
            if (g[0x153] == one) {
                if (func_800519E0(a, 5, D_800ECFC8, D_8013B9EC)) {
                    return;
                }
                U(a, 0x2E) = D_8013EE74[a[3]][0];
                U(a, 0x32) = D_8013EE74[a[3]][1];
                U(a, 0x36) = D_8013EE74[a[3]][2];
                H(a, 0x56) = 0;
                a[5]++;
                a[0xD] = 4;
                *(u8 *)(W(a, 0xC0) + 0x3F) = 0x48;
                for (i = one; i < a[9]; i++) {
                    u8 *q = a + i * 4;
                    *(u8 *)(W(q, 0xC0) + 0x3F) = 0x30;
                }
            } else {
                if (func_800519E0(a, 5, D_800ECFC4, D_8013B9C4)) {
                    return;
                }
                a[0x1B] = g[0x15A];
                U(a, 0x2E) = D_8013EE50[a[3]][0];
                U(a, 0x32) = D_8013EE50[a[3]][1];
                U(a, 0x36) = D_8013EE50[a[3]][2];
                a[0x2A] = 0;
                func_80041194(a, H(a, 0x86) - H(a, 0x84), 0, 0);
                a[4] = one;
                a[5] = func_80123108(a);
                a[0] = one;
            }
            W(a, 0x3C) = D_800ECFD8;
            func_80077C40(a, D_80142108, 1);
            H(a, 0x80) = 0x48;
            H(a, 0x82) = 0x90;
            H(a, 0x84) = 0x50;
            H(a, 0x86) = 0x90;
            a[0xB] = 0xF;
            a[0x2B] = 0;
            a[0x29] = 0;
            a[0x5F] = 0;
            H(a, 0x66) = 0;
            H(a, 0x68) = 0;
            H(a, 0x6A) = 0;
            a[0x18] = 0x40;
            a[0x19] = 0x40;
            a[0x1A] = 0x40;
            break;
        }
        case 1:
            func_8007778C(a);
            func_80076D68(a);
            func_800518FC(a);
            break;
        }
        break;
    case 1:
        func_8007778C(a);
        a[0x29] = ((s32 (*)())func_8010BE54)(a, 0);
        if (D_1F800137 != 0 || D_800BF80F != 0) {
            func_80076D68(a);
            func_800518FC(a);
            break;
        }
        switch (a[5]) {
        case 0:
            H(a, 0x64) = 0;
            func_80123318(a);
            break;
        case 1:
            H(a, 0x64) = 1;
            func_80123318(a);
            break;
        case 2:
            H(a, 0x64) = 0;
            func_80123880(a);
            break;
        case 3:
            H(a, 0x64) = 1;
            func_80123880(a);
            break;
        case 4:
            H(a, 0x64) = 0;
            func_80123CE8(a);
            break;
        case 5:
            H(a, 0x64) = 1;
            func_80123CE8(a);
            break;
        case 6:
            H(a, 0x64) = 0;
            func_801240E4(a);
            break;
        case 7:
            H(a, 0x64) = 1;
            func_801240E4(a);
            break;
        case 8:
            func_801244DC(a);
            break;
        case 9:
            func_80126924_inl(a);
            break;
        case 10:
            func_801269B8_inl(a);
            break;
        case 11:
            break;
        }
        func_800493E8(a, 0, (s16)-U(a, 0x84));
        if (a[0x2A] == 0xC) {
            if (H(a, 0x36) - H(a, 0x80) < 0x41B4) {
                H(a, 0x36) = U(a, 0x80) + 0x41B4;
                H(a, 0x66) = 1;
            }
        }
        if (a[1] != 0) {
            func_80076D68(a);
            func_800518FC(a);
            if (a[0x2A] == D_800E7EAA) {
                if (U(W(a, 0x38), 2) == 1 && !(D_1F80017C_0fe7 & 7)) {
                    func_80074590(6, 0x1E, -0x28);
                }
            }
        }
        a[0x2B] = 0;
        a[0x29] = 0;
        if (a[0x2A] < D_800E7EAA) {
            a[0xD] |= 2;
        } else {
            a[0xD] &= ~2;
        }
        break;
    case 2:
        func_8007778C(a);
        switch (a[5]) {
        case 0:
        case 4:
        case 5:
        case 6:
            if (D_1F800137 == 0 || D_800BF80F == 0) {
                a[0x29] = ((s32 (*)())func_8010BE54)(a, 0);
                func_80124828(a);
            }
            break;
        case 1:
            if (a[6] == 0) {
                a[6] = 1;
                func_80074590(0x8B, 0, -0x28);
                if (D_800BF841_5a20 != 0) {
                    s32 t = D_800BF9C3;
                    D_800E806C = 0;
                    if ((t & 0x80) || t == 0) {
                        D_1F800137 = 0;
                    }
                    D_800BF841_5a20 = 0;
                }
            }
            break;
        case 2:
            a[0x29] = ((s32 (*)())func_8010BE54)(a, 0);
            func_80124FE4(a);
            break;
        case 3:
            if (D_1F800137 == 0 || D_800BF80F == 0) {
                func_80124A64(a);
            }
            break;
        }
        if (a[5] != 1) {
            func_800493E8(a, 0, (s16)-U(a, 0x84));
            if (a[0x2A] == 0xC) {
                if (H(a, 0x36) - H(a, 0x80) < 0x4182) {
                    H(a, 0x36) = U(a, 0x80) + 0x4182;
                }
            }
        }
        func_80076D68(a);
        func_800518FC(a);
        a[0x2B] = 0;
        a[0x29] = 0;
        if (a[0x2A] < D_800E7EAA) {
            a[0xD] |= 2;
        } else {
            a[0xD] &= ~2;
        }
        break;
    case 3:
        func_8007A624(a);
        break;
    case 4:
        func_8007778C(a);
        switch (a[5]) {
        case 0:
            f_UpdateKujaraWashingLaunchMotion(a);
            break;
        case 1:
            func_80125560(a);
            break;
        case 2:
            func_801257E8(a);
            break;
        case 3:
            f_FinishKujaraWashingRoundActorMotion(a);
            break;
        }
        func_80076D68(a);
        func_800518FC(a);
        break;
    }
}

u8 func_8010BE54(u8 *a, s32 b);
u8 func_8012640C(u8 *a, s32 b)
{
    func_8004766C(a);
    func_80049760(a);
    if (((s32 (*)(u8 *, s32))func_8010BE54)(a, b) != 0) {
        return 1;
    }
    if (a[0x46] == 8) {
        if (func_80049250(a, 0, (s16)(U(a, 0x86) - U(a, 0x84))) != 0) {
            a[0x2B] = 1;
        }
        func_8004954C(a, (s16)(U(a, 0x80) + 0x20), 0);
    } else if (func_800495AC(a, 0, 0) != 0) {
        a[0x2B] = 1;
    }
    return a[0x2B];
}

#define P(p, o) (*(u8 **)((u8 *)(p) + (o)))
u8 func_801264D0(u8 *a) {
    u16 x, y;
    func_8004766C(a);
    a[0x29] |= func_80049250(a, 0, (s16)(UH(a, 0x86) - UH(a, 0x84)));
    if (a[0x29] != 0) {
        func_80049674(a);
        if (a[0x46] & 1) {
            UH(a, 0x56) = (D_1F8001A0 - 0x800) & 0xFFF;
        } else {
            UH(a, 0x56) = D_1F8001A0;
        }
        y = D_1F8001A2;
        x = D_1F8001A0;
        UH(a, 0x58) = y;
        UH(a, 0x60) = x;
        UH(a, 0x62) = y;
    } else {
        func_80049760(a);
    }
    return a[0x29];
}

void func_80126598(void *arg0, s32 arg1) {
    s32 temp_lo;
    s32 temp_lo_2;
    s32 temp_v1;

    M2C_FIELD(arg0, u16 *, 0x58) = (u16) (M2C_FIELD(arg0, u16 *, 0x58) + 0x200);
    if (arg1 == 0) {
        M2C_FIELD(arg0, s32 *, 0x30) = (s32) (M2C_FIELD(arg0, s32 *, 0x30) + (func_80083E80(M2C_FIELD(arg0, s16 *, 0x52)) * M2C_FIELD(arg0, s16 *, 0x44) * 0x10));
    }
    temp_v1 = (s32) (func_80083F50(M2C_FIELD(arg0, s16 *, 0x52)) * M2C_FIELD(arg0, s16 *, 0x44)) >> 4;
    temp_lo = M2C_FIELD(arg0, s16 *, 0x48) * temp_v1;
    temp_lo_2 = M2C_FIELD(arg0, s16 *, 0x4C) * temp_v1;
    M2C_FIELD(arg0, s32 *, 0x2C) = (s32) (M2C_FIELD(arg0, s32 *, 0x2C) + temp_lo);
    M2C_FIELD(arg0, s32 *, 0x34) = (s32) (M2C_FIELD(arg0, s32 *, 0x34) + temp_lo_2);
    if (!(M2C_FIELD(arg0, u8 *, 0x46) & 8)) {
        M2C_FIELD(arg0, s16 *, 0x56) = func_80085690(-temp_lo_2, temp_lo);
    }
}

s32 func_80126664(u8 *a, u8 *b)
{
    s16 dx = *(s16 *)(a + 0x2E) - *(s16 *)(b + 0x2E);
    s16 dz = *(s16 *)(a + 0x36) - *(s16 *)(b + 0x36);
    s16 dy = *(s16 *)(a + 0x32) - *(s16 *)(b + 0x32);
    return func_80084080(dx * dx + dz * dz + dy * dy);
}

void func_801266E8(u8 *a, u8 *b, s32 k)
{
    s16 dx, dz;

    if (k == 0) {
        dx = *(u16 *)(b + 0x2E) - *(u16 *)(a + 0x2E);
        dz = *(u16 *)(b + 0x36) - *(u16 *)(a + 0x36);
    } else {
        dx = *(u16 *)(a + 0x2E) - *(u16 *)(b + 0x2E);
        dz = *(u16 *)(a + 0x36) - *(u16 *)(b + 0x36);
    }
    a[0xBE] = func_80077768((s16)func_80085690(-dz, dx), *(s16 *)(a + 0x60), 0);
    func_8004130C(a, 0);
    a[0x46] = a[0xBE];
}

void func_80126788(u8 *a, s32 b)
{
    s32 n = a[0x1B] * 3 + 1;
    s32 k;
    s32 d;
    s32 q;
    s32 g;

    if (n >= 0x14) {
        n = 0x13;
    }
    g = D_800BF85C;
    k = 0x222;
    if (b == 0) {
        k = 0x1A4;
    }
    d = 0x20 - n - g;
    q = (k << 9) / d;
    *(s16 *)(a + 0x6A) = d;
    *(s16 *)(a + 0x4A) = -q;
    *(s16 *)(a + 0x50) = q / d;
}

void func_80126844(void *arg0, s32 arg1) {
    M2C_FIELD(arg0, s16 *, 0x44) = (s16) ((s32) (arg1 << 8) / (s16) M2C_FIELD(arg0, s16 *, 0x6A));
}

void func_80126880(u8 *p, s32 a1)
{
    s32 n = p[0x1B] + 1;
    s32 d;
    s32 v;

    if (n >= 0x14) {
        n = 0x13;
    }
    d = 0x22;
    d -= D_800BF85C;
    d -= n;
    v = (a1 << 9) / d;
    *(s16 *)(p + 0x44) = v;
    *(s16 *)(p + 0x4E) = -(v / d);
}

void func_80126924(u8 *a)
{
    switch (a[6]) {
    case 0:
        a[6]++;
        *(s16 *)(a + 0x40) = 0x5A;
        func_80077C40(a, D_80142108, 9);
        break;
    case 1:
        if (--*(s16 *)(a + 0x40) == 0) {
            a[5] = func_80123108(a);
            a[6] = 0;
        }
        break;
    }
}

void func_801269B8(u8 *a)
{
    s32 t;

    switch (a[6]) {
    case 0:
        if (a[0x1B] < 7) {
            t = 10;
        } else {
            t = 0x10 - a[0x1B];
            if (t <= 0) {
                a[6] = 2;
                break;
            }
        }
        *(s16 *)(a + 0x40) = t;
        a[6]++;
        func_80077C40(a, D_80142108, 0);
        break;
    case 1:
        if (--*(s16 *)(a + 0x40) == 0) {
            a[6]++;
        }
        break;
    case 2:
        a[5] = func_80123108(a);
        a[6] = 0;
        break;
    }
}

void func_80126AB4(void) {
}

void func_80126ABC(u8 *a, s32 k)
{
    u8 *e = D_800E8008;
    s32 n;

    *(s16 *)(e + 0x3A) = *(s16 *)(a + 0x2E);
    *(s16 *)(e + 0x3E) = *(s16 *)(a + 0x32);
    *(s16 *)(e + 0x42) = *(s16 *)(a + 0x36);
    *(s16 *)(e + 0x6C) = -D_1F8000EE;
    n = D_800BF854;
    if (k == 0) {
        *(s16 *)(e + 0x6E) = 0x120;
        if (n < 3) {
            *(s16 *)(e + 0x70) = 0x200;
        } else {
            *(s16 *)(e + 0x70) = -0x200;
        }
    } else {
        *(s16 *)(e + 0x6E) = 0x80;
        *(s16 *)(e + 0x70) = 0;
    }
}

#define SH(o) (*(s16 *)(a + (o)))
#define UH_1ff1(o) (*(u16 *)(a + (o)))
#define SW(o) (*(s32 *)(a + (o)))
extern u8 D_800BF9CC;
void func_80126B34(u8 *a, u8 *b) {
    s32 m = *(s32 *)(b + 0xC0);
    if (D_800BF9CC & 0x80) {
        a[0x5E] = 2;
        a[5] = 0;
        a[6] = 0;
        a[0] = 1;
        return;
    }
    switch (a[5]) {
    case 0:
        SH(0x50) = 0x2000;
        a[5] = 1;
        SH(0x40) = 0;
        SH(0x52) = -0x800;
        SH(0x6C) = 0;
        break;
    case 1:
        if (b[0x5F] != 0) {
            UH_1ff1(0x6C) += UH_1ff1(0x50);
            UH_1ff1(0x50) += UH_1ff1(0x52);
            if (SH(0x50) < -0x2000) {
                SH(0x50) = 0x2000;
                SH(0x52) = -0x800;
            }
        } else {
            a[5] = 2;
        }
        break;
    case 2:
        UH_1ff1(0x6C) += UH_1ff1(0x50);
        UH_1ff1(0x50) += UH_1ff1(0x52);
        if (SH(0x50) < -0x2000) {
            a[0x5E] = 0;
            a[5] = 0;
            a[6] = 0;
        }
        break;
    }
    func_80051D90(m, a + 0x60, D_1F8000C0);
    SH(0x2E) = D_1F8000C0[0];
    SH(0x32) = D_1F8000C0[1];
    SH(0x36) = D_1F8000C0[2];
    SW(0x30) += SH(0x6C) << 8;
}

#define SH(o) (*(s16 *)(a + (o)))
#define UH_1ff1(o) (*(u16 *)(a + (o)))
#define SW(o) (*(s32 *)(a + (o)))
void f_UpdateKujaraSummitRareShrimpFallingMotion(u8 *a) {
    s16 v[6];

    switch (a[5]) {
    case 0:
        a[5]++;
        if (func_8009A450() % 3 == 0) {
            SH(0x4A) = -0x1400;
            SH(0x50) = 0x180;
        } else {
            SH(0x4A) = -0xC00;
            SH(0x50) = 0x200;
        }
        break;
    case 1:
        SW(0x30) += SH(0x4A) << 8;
        SH(0x4A) += UH_1ff1(0x50);
        if (SH(0x4A) > 0) {
            a[5]++;
        }
        break;
    case 2:
        SW(0x30) += SH(0x4A) << 8;
        SH(0x4A) += UH_1ff1(0x50);
        func_8004766C(a);
        if (func_80049250(a, 0, (s16)(UH_1ff1(0x86) - UH_1ff1(0x84))) != 0) {
            v[1] = UH_1ff1(0x2E);
            v[3] = UH_1ff1(0x32) + UH_1ff1(0x86) - UH_1ff1(0x84);
            v[5] = UH_1ff1(0x36);
            func_8003116C(8, v, -0xA);
            a[5] = 0;
        }
        break;
    }
}

void f_UpdateKujaraSummitRareShrimpActor(u8 *a) {
    u8 *o;
    u8 *p;
    u8 *g;
    s32 st;
    st = a[4];
    switch (st) {
    case 0:
        a[4] = 1;
        *(s32 *)(a + 0x3C) = D_800ECF80;
        func_80077B38(a, D_80140E40_ebd8, 5);
        a[0xD] = 0;
        S_c10a(a, 0x5C) = 0;
        a[0xB] = 0x10;
        S_c10a(a, 0x5A) = 0;
        a[0x47] = 0;
        a[8] = 0;
        if (a[3] == 0) {
            p = P(a, 0x10);
            S_c10a(a, 0x60) = 0;
            S_c10a(a, 0x62) = -(S_c10a(p, 0x84) / 2);
            S_c10a(a, 0x64) = 0;
            U(a, 0x2E) = U(p, 0x2E);
            U(a, 0x32) = U(p, 0x32) + U(a, 0x62);
            U(a, 0x36) = U(p, 0x36);
        } else {
            S_c10a(a, 0x2E) = 0x3A80;
            S_c10a(a, 0x32) = -0x2C56;
            a[0] = 1;
            S_c10a(a, 0x36) = 0x2936;
        }
        S_c10a(a, 0x80) = 0x20;
        S_c10a(a, 0x82) = 0x40;
        S_c10a(a, 0x84) = 0x40;
        S_c10a(a, 0x86) = 0x80;
        break;
    case 1:
        switch (a[3]) {
        case 0:
            o = P(a, 0x10);
            switch (a[0x5E]) {
            case 0:
                if (D_800BF9CC & 0x80) {
                    a[0x5E] = 2;
                    a[5] = 0;
                    a[6] = 0;
                    a[0] = 1;
                } else if (o[0x5F] != 0 && S_c10a(o, 0x62) != 0) {
                    a[0x5E] = 1;
                    a[5] = 0;
                    a[6] = 0;
                }
                break;
            case 1:
                func_80126B34(a, o);
                break;
            case 2:
                U(a, 0x32) += 0x10;
                func_8004766C(a);
                if (func_80049250(a, 0, (s16)(U(a, 0x86) - U(a, 0x84))) != 0) {
                    func_8003116C(8, a + 0x2C, -0xA);
                    a[3] = 1;
                    a[0] = 1;
                    a[0x5E] = 0;
                    a[5] = 0;
                    a[6] = 0;
                }
                break;
            }
            break;
        case 1:
            f_UpdateKujaraSummitRareShrimpFallingMotion(a);
            break;
        }
        func_8007778C(a);
        func_80077B5C(a);
        break;
    case 2:
        if (func_8007778C(a) != 0) {
            func_80077B5C(a);
        }
        switch (a[5]) {
        case 0:
        case 1:
        case 4:
        case 5:
        case 6:
            break;
        case 2:
            a[5]++;
            break;
        case 3:
            func_8004D4C4(0x3B, 1);
            func_8004B0D8(a);
            a[4] = 3;
            g = (u8 *)&D_800BF870;
            g[0x1D9] |= 1;
            break;
        }
        break;
    case 3:
        func_8007A624(a);
        break;
    }
}

u8 *f_SpawnKujaraSummitRareShrimpActor(void *a0, s32 a1)
{
    u8 *r;

    if (D_800BFA49 & 1) {
        return 0;
    }
    r = func_80072DDC(a0, 0, 2, 0x50);
    if (r) {
        *(void **)(r + 0x1C) = f_UpdateKujaraSummitRareShrimpActor;
        r[3] = a1;
    }
    return r;
}

void func_801271CC(u8 *a, u8 *b) {
    switch (a[0x5E]) {
    case 0:
        if (D_800BF9CC & 0x80) {
            a[0x5E] = 2;
            a[5] = 0;
            a[6] = 0;
            a[0] = 1;
        } else if (b[0x5F] != 0 && H(b, 0x62) != 0) {
            a[0x5E] = 1;
            a[5] = 0;
            a[6] = 0;
        }
        break;
    case 1:
        ((void (*)())func_80126B34)(a);
        break;
    case 2:
        UH(a, 0x32) += 0x10;
        func_8004766C(a);
        if (func_80049250(a, 0, (s16)(UH(a, 0x86) - UH(a, 0x84))) != 0) {
            func_8003116C(8, a + 0x2C, -0xA);
            a[3] = 1;
            a[0] = 1;
            a[0x5E] = 0;
            a[5] = 0;
            a[6] = 0;
        }
        break;
    }
}

void func_801272EC(void *arg0) {
    func_8004D4C4(0x3B, 1);
    func_8004B0D8(arg0);
    M2C_FIELD(arg0, s8 *, 4) = 3;
    D_800BF870.pad1[0x1D8] |= 1;
}

void f_UpdateAquaticPlantActor(u8 *a) {
    s32 st = a[4];
    s32 r = 0;
    switch (st) {
    case 0:
        func_801274F8(a);
        break;
    case 1:
        func_8007778C(a);
        if (S_c10a(a, 0x62) != 0 && D_800BF873 == 0) {
            switch (a[5]) {
            case 0:
                r = func_80128040(a);
                if (r != st) {
                    f_UpdateAquaticPlantIdle(a);
                }
                break;
            case 3:
                f_UpdateAquaticPlantGrabMotion(a);
                break;
            case 4:
                f_ReleaseAquaticPlantGrab(a);
                break;
            }
            if (r == 0) {
                f_UpdateAquaticPlantRotationKick(a);
                f_UpdateAquaticPlantHitWobbleAndDrop(a);
            }
        }
        a[0x29] = 0;
        if (a[1] != 0) {
            func_800518FC(a);
        }
        break;
    case 2:
        switch (a[5]) {
        case 0:
        case 1:
        case 3:
        case 4:
        case 6:
        case 7:
            break;
        case 5:
        case 8:
            f_ResetAquaticPlantToActiveState(a);
            break;
        case 2:
            f_CompleteAquaticPlantDestruction(a);
            break;
        }
        break;
    case 3:
        func_8007A624(a);
        break;
    }
}

typedef struct { u8 f0, f1, f2, f3, f4; } TA;
void func_801274F8(u8 *a) {
    s32 x, y; u8 st;
    if (D_800BFE56 & 0x20) {
        if (func_80051B70(a, 0xC, 0x52) != 0) return;
        S_c10a(a, 0x62) = 1;
    } else {
        if (func_80051B70(a, 0xC, 0x51) != 0) return;
        S_c10a(a, 0x62) = 0;
    }
    S_c10a(P(a, 0xC0), 0x38) = 0x1000;
    S_c10a(P(a, 0xC0), 0x3A) = 0x1000;
    st = a[4];
    S_c10a(a, 0x64) = 0x1000;
    S_c10a(a, 0x66) = 0x1000;
    S_c10a(a, 0xBC) = 0x1000;
    S_c10a(a, 0xBA) = 0x1000;
    S_c10a(a, 0xB8) = 0x1000;
    S_c10a(a, 0x40) = 0x14;
    { register s32 one __asm__("$3") = 1; a[0] = one; }
    S_c10a(a, 0x6C) = 0;
    S_c10a(a, 0x76) = 0;
    S_c10a(a, 0x78) = 0;
    S_c10a(a, 0x7A) = 0;
    a[0x29] = 0;
    a[0x2B] = 0;
    a[0x5E] = 0;
    a[0x5F] = 0;
    a[4] = st + 1;
    U(P(a, 0xC0), 0x3C) = U(P(a, 0xC0), 0x38);
    f_UpdateAquaticPlantCollisionBounds(a);
    if (func_80048750(a) != 0) {
        x = D_1F8001A0;
        y = D_1F8001A2;
        U(a, 0x56) = x;
        U(a, 0x58) = y & 0xFFF;
    }
    func_800518FC(a);
    f_SpawnKujaraSummitRareShrimpActor(a, 0);
}

typedef struct { u8 pad[0x48]; s32 unk48; } AreaState808;
extern s8 D_1F80017C[];
typedef struct { s16 x, y, z; } AreaVec3s;
extern AreaVec3s D_8013EED8[];
void f_UpdateAquaticPlantIdle(u8 *a) {
    s16 i;

    switch (a[6]) {
    case 0:
        if (--M2C_FIELD(a, s16 *, 0x40) <= 0) {
            a[6]++;
        }
        break;
    case 1:
        if (!(*(u16 *)D_1F80017C & 0xF)) {
            M2C_FIELD(a, s16 *, 0xB8) = D_8013EED8[M2C_FIELD(a, s16 *, 0x7A)].x;
            M2C_FIELD(a, s16 *, 0xBA) = D_8013EED8[M2C_FIELD(a, s16 *, 0x7A)].y;
            M2C_FIELD(a, s16 *, 0xBC) = D_8013EED8[M2C_FIELD(a, s16 *, 0x7A)].z;
            M2C_FIELD(a, s16 *, 0x7A) = (M2C_FIELD(a, s16 *, 0x7A) + 1) & 7;
        }
        break;
    }
    if ((s16)f_ClassifyAquaticPlantContact(a)) {
        f_ConfigureAquaticPlantMotion(a, 0);
        a[5] = 3;
        a[6] = 0;
        M2C_FIELD(a, s16 *, 0x6C) = 0;
    }
}

extern u8 D_800BF808_1760[];
#define C0(p) M2C_FIELD(p, u8 **, 0xC0)
#define C0(p) M2C_FIELD(p, u8 **, 0xC0)
void f_UpdateAquaticPlantHitWobbleAndDrop(u8 *a)
{
    s16 s = F16(a, 0x76);
    u8 *g;
    u8 *e = NULL;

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
            g = D_800BF808_1760;
            if (M2C_FIELD(g, s32 *, 0x64) == 0) {
                e = (u8 *)func_8004CBD8(a, 0xD);
                M2C_FIELD(g, s32 *, 0x64) = s;
            }
        } else {
            F16(a, 0x48) = F16(a, 0x4C) = 0x180;
        }
        F16(a, 0x52) = -8;
        if (func_80077768(a[0x46] << 4, F16(a, 0x56), 1)) {
            F16(a, 0x4C) = -F16(a, 0x4C);
            F16(a, 0x52) = -F16(a, 0x52);
        }
        if (e != NULL) {
            F16(e, 0x78) = F16(a, 0x4C);
        }
        a[0x2B] = 0;
        a[0x5F] = 1;
        if (a[1]) {
            func_80074590(0xF, -5, 0);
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

void f_UpdateAquaticPlantGrabMotion(u8 *a)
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
                g = D_800E7E80;
                if (!(g[0x145] & 1) && g[0x164] == 0) {
                    M2C_FIELD(g, u16 *, 0x32) += 5;
                }
            }
        } else {
            f_ConfigureAquaticPlantMotion(a, a[0x5E]);
            a[6] = 1;
            M2C_FIELD(a, s16 *, 0x6C) = 1;
        }
    } else if ((s16)f_ClassifyAquaticPlantContact(a)) {
        M2C_FIELD(*(u8 **)(a + 0xC0), u16 *, 0x38) = M2C_FIELD(a, s16 *, 0x64);
        M2C_FIELD(*(u8 **)(a + 0xC0), u16 *, 0x3A) = M2C_FIELD(a, s16 *, 0x66);
        f_ConfigureAquaticPlantMotion(a, 0);
        a[6] = 0;
        M2C_FIELD(a, s16 *, 0x6C) = 0;
    }
    if (M2C_FIELD(a, s16 *, 0x50) > 0x20) {
        M2C_FIELD(a, s16 *, 0x50)--;
    }
    f_UpdateAquaticPlantCollisionBounds(a);
}

void f_ReleaseAquaticPlantGrab(u8 *a)
{
    if (a[0x29] == 0) {
        f_ConfigureAquaticPlantMotion(a, 1);
        a[5] = 3;
        a[6] = 1;
        *(s16 *)(a + 0x6C) = 1;
    }
}

void f_CompleteAquaticPlantDestruction(u8 *a) {
    func_80027144(M2C_FIELD(M2C_FIELD(a, u8 **, 0xC0), s32 *, 0x40), a + 0x2C, 0xA00, 0x24);
    func_80074590(0xC, 0, 0);
    M2C_FIELD(a, s16 *, 0x32) -= 0x96;
    func_80027144(M2C_FIELD(M2C_FIELD(a, u8 **, 0xC0), s32 *, 0x40), a + 0x2C, 0xA00, 0x2C);
    func_80074590(0xC, 0, 0);
    if (func_80040B48(0x7F) >= 0) {
        D_800BF870.pad1[0x15B] |= 0x80;
        if (++D_800BF870.pad1[0x1C0] >= 10) {
            func_8004ED94(0x6E, 0x41);
        }
    }
    a[4] = 3;
}

#define F16(p, o) M2C_FIELD(p, s16 *, o)
#define C0(p) M2C_FIELD(p, u8 **, 0xC0)
#define F16(p, o) M2C_FIELD(p, s16 *, o)
#define C0(p) M2C_FIELD(p, u8 **, 0xC0)
void f_UpdateAquaticPlantRotationKick(u8 *a)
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

void f_ConfigureAquaticPlantMotion(u8 *a, s16 b)
{
    s32 v = 0x50;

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

s32 f_ClassifyAquaticPlantContact(u8 *a)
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

void f_UpdateAquaticPlantCollisionBounds(void *arg0) {
    s32 temp_v0_2;
    u32 temp_v0;

    temp_v0 = (u16) M2C_FIELD(M2C_FIELD(arg0, void **, 0xC0), u16 *, 0x38) >> 5;
    M2C_FIELD(arg0, s16 *, 0x80) = (s16) temp_v0;
    M2C_FIELD(arg0, s16 *, 0x82) = (s16) (temp_v0 * 2);
    temp_v0_2 = (s32) (M2C_FIELD(M2C_FIELD(arg0, void **, 0xC0), u16 *, 0x3A) * 0x113) >> 0xC;
    M2C_FIELD(arg0, s16 *, 0x84) = (s16) temp_v0_2;
    M2C_FIELD(arg0, s16 *, 0x86) = (s16) (temp_v0_2 + 0x32);
}

void f_ResetAquaticPlantToActiveState(void *arg0) {
    if (M2C_FIELD(arg0, s16 *, 0x62) == 0) {
        M2C_FIELD(arg0, s16 *, 0x62) = 1;
        func_80051B04(M2C_FIELD(arg0, s32 *, 0xC0), 0xC, 0x52);
        func_8003116C(0x24, arg0 + 0x2C, -0xA);
    }
    M2C_FIELD(arg0, s8 *, 0x2B) = 0;
    M2C_FIELD(arg0, s8 *, 0) = 1;
    M2C_FIELD(arg0, s8 *, 4) = 1;
    M2C_FIELD(arg0, s8 *, 5) = 0;
    M2C_FIELD(arg0, s8 *, 6) = 0;
}

extern s8 D_1F800207[];
s32 func_80128040(void *arg0) {
    if ((D_800BFE56 & 0x20) || (M2C_FIELD(arg0, u8 *, 0x2A) == *((u8 *)D_1F800207))) {
        return 0;
    }
    M2C_FIELD(arg0, s16 *, 0x62) = 0;
    func_80051B04(M2C_FIELD(arg0, s32 *, 0xC0), 0xC, 0x51);
    return 1;
}

typedef struct { s16 v0, v1, v2, v3, v4; } Gear8012809C;
extern s16 D_800ED098;
extern Gear8012809C D_8013EF08[];
#define PART(a, i) (((u8 **)((a) + 0xC0))[i])
extern u8 D_8013EF30[];
extern u8 D_800BF9BE;
#define UH(p, o) (*(u16 *)((u8 *)(p) + (o)))
#define PP(p, o) (*(u8 **)((u8 *)(p) + (o)))
void f_UpdateKujaraSummitHexagonGearMechanismActor(u8 *a)
{
    s32 i;
    s16 n;
    u8 *q;
    u8 *e;

    switch (a[4]) {
    case 0:
        n = 4;
        a[8] = n;
        if (D_800ED098 < 4) {
            a[4] = 3;
            break;
        }
        a[9] = 4;
        a[0xD] = 0;
        a[0xB] = 0;
        a[4]++;
        for (i = 0; i < a[8]; i++) {
            q = (u8 *)func_8007AAE8();
            PART(a, i) = q;
            H(q, 6) = D_8013EF08[i].v0;
            H(PART(a, i), 0) = D_8013EF08[i].v1;
            H(PART(a, i), 2) = D_8013EF08[i].v2;
            H(PART(a, i), 4) = D_8013EF08[i].v3;
            H(PART(a, i), 8) = 0;
            H(PART(a, i), 0xA) = 0;
            H(PART(a, i), 0xC) = 0;
            func_80051B04(PART(a, i), 0xC, D_8013EF08[i].v4);
        }
        break;
    case 1:
        if (func_8007778C(a) != 0) {
            func_800517F8(a);
        }
        switch (a[5]) {
        case 0: {
            u8 *g = (u8 *)&D_800BF870;
            if (g[0x5E] == 0xFF) {
                if (g[0xC7] == 0) {
                    func_80051B04(PP(a, 0xC0), 0xC, 0xF);
                    a[5] = 0xA;
                } else if (!(g[0x1DB] & 2)) {
                    H(a, 0x80) = 0x226;
                    H(a, 0x82) = 0x44C;
                    H(a, 0x84) = 0xC8;
                    a[0] = 1;
                    H(a, 0x86) = 0x190;
                    func_80051B04(PP(a, 0xC0), 0xC, 0xF);
                    a[5] = 4;
                } else {
                    a[5] = 0xA;
                }
            } else {
                a[5] = 1;
            }
            break;
        }
        case 1:
            if (D_800BF9BE & 2) {
                func_80074590(0x1A, 0x1B, 0);
                func_80051B04(PP(a, 0xC0), 0xC, 0xF);
                a[5]++;
            }
            break;
        case 2: {
            u8 *g = (u8 *)&D_800BF870;
            if (g[0x14E] & 4) {
                if (D_800BF860 != 0) {
                    H(PP(a, 0xC4), 8) = (0xA00 - (UH(PP(D_800BF860, 0x38), 2) << 9)) & 0xFFF;
                    UH(PP(a, 0xC8), 8) += 0x60;
                }
                if (g[0x14E] & 8) {
                    u8 *p8 = PP(a, 0xC8);
                    u8 *p4 = PP(a, 0xC4);
                    H(p8, 8) = 0;
                    H(p4, 8) = 0;
                    a[5] = 0xA;
                }
            }
            break;
        }
        case 4:
            switch (a[6]) {
            case 0:
                if (a[0x2B] == 3) {
                    e = D_800E7E80;
                    e[4] = 4;
                    e[5] = 0x21;
                    e[6] = 0;
                    e[0x61] = 0;
                    a[0] = 2;
                    func_80042354(1, 1);
                    func_80040CDC(a, 0, D_8013EF30);
                    a[0x70] = 2;
                    a[6] = 1;
                }
                a[0x2B] = 0;
                break;
            case 1: {
                u8 *g = (u8 *)&D_800BF870;
                if (g[0x269] != 0) {
                    func_80051B04(PP(a, 0xC0), 0xC, 0x13);
                    g[0x1DB] |= 2;
                    a[6]++;
                }
            }
            case 2:
                func_80041098(a);
                if (a[0x70] == 0xFF) {
                    func_80042310();
                    a[5] = 0xA;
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
        func_8007A624(a);
        break;
    }
}

extern u8 D_800BF818;
s32 func_801284F0(u8 *a)
{
    u8 *t = D_800E7E80;

    switch (a[6]) {
    case 0:
        if (a[0x29] != 0 && (s8)D_800BF808[5] == 0) {
            a[6]++;
            D_800BF808[0x39] = 1;
            D_800BF808[0x10] = 1;
            D_800BF808[0xF] = a[3];
        }
        break;
    case 1:
        if (D_800BF816 != 0) {
            a[6]++;
        }
        break;
    case 2:
        if (D_800BF808[0x10] == 2 && D_800BF808[7] == 0) {
            a[6]++;
        }
        break;
    case 3:
        if (*(s16 *)(a + 0x32) + *(s16 *)(a + 0x84) + 200 < *(s16 *)(t + 0x32)) {
            a[6]++;
        }
        break;
    case 4:
        if (a[0x29] != 0 && D_800BF808[7] == 0) {
            a[6]++;
            D_800BF808[0x39] = 1;
            D_800BF808[0x10] = 3;
        }
        break;
    case 5:
        if (D_800BF818 == 4) {
            a[6]++;
        }
        break;
    case 6:
        if (D_800BF80F == 0) {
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

extern u8 D_1F800236;
#define H_d43e(o) (*(s16 *)(a + (o)))
static inline s32 DoorReject_8694(u8 *a)
{
    switch (a[6]) {
    case 0:
        a[6]++;
        func_8004ED94(0x2B, 0x41);
        func_80074590(0x19, 0, 0xF);
        D_1F800137 = 0;
        break;
    case 1:
        if (a[0x29] == 0 && (D_800E7FC7 & 1) == a[0x5F]) {
            a[6] = 0;
            return 1;
        }
        break;
    }
    return 0;
}
void f_UpdateKujaraWashingShedEntrance(u8 *a)
{
    u8 *t = D_800E7E80;
    u8 *g;
    s8 *q;

    switch (a[5]) {
    case 0:
        if (D_800BF870.pad1[0] == 4) {
            a[5] = 1;
            a[0] = 2;
            H_d43e(0x50) = 0x400;
            func_80072EFC(a);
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
        if (func_80072F14(a) != 0) {
            a[0] = 1;
            a[5]++;
            D_800BF870.pad1[0] = 7;
        }
        break;
    case 3:
        if (a[0x29] != 0 && t[0x29] != 0 && t[0x17B] == 0) {
            func_80040B48(0x78);
            if (D_800BF870.pad1[0x1A0] == 0) {
                a[5]++;
            } else {
                q = (s8 *)D_800BF808;
                if (q[5] == 0 && ((u8 *)q)[0x31] == 0) {
                    a[5] = 5;
                    D_1F800137 = 2;
                    q[0x16] = 0;
                    func_80073260(a);
                }
            }
        }
        break;
    case 4:
        if (DoorReject_8694(a) != 0) {
            a[5] = 0;
        }
        break;
    case 5:
        if (func_80072E60(a) != 0) {
            a[5]++;
            g = D_800BF808;
            g[7] = 2;
            g[0x31] = 3;
            *(s16 *)(g + 0x32) = 0x501;
        }
        break;
    }
    func_800735F4(a, 0x57);
}

void func_80128904(u8 *a)
{
    u8 *p = D_800E7E80;
    u8 *g;

    switch (a[5]) {
    case 0:
        if (D_800BF9C3 != 0) {
            a[5] = 3;
            break;
        }
        a[5] = 1;
        *(s16 *)(a + 0x50) = -0x400;
        func_80072EFC(a);
        *(s16 *)(a + 0x40) = 0xF;
        break;
    case 1:
        if (--*(s16 *)(a + 0x40) == -1) {
            a[5]++;
        }
        break;
    case 2:
        if (func_80072F14(a) != 0) {
            a[5]++;
        }
        break;
    case 3:
        if (a[0x29] != 0 && p[0x29] != 0 && p[0x17B] == 0) {
            g = D_800BF808;
            if (*(s8 *)(g + 5) == 0 && g[0x31] == 0) {
                a[5]++;
                func_80073260(a);
                g[7] = 2;
                g[0x31] = 3;
                *(s16 *)(g + 0x32) = 0x504;
            }
        }
        break;
    case 4:
        if (func_80072E60(a) != 0) {
            a[5]++;
        }
        break;
    }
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
extern s32 (*D_800A3B78[])(u8 *);
extern int rand(void);
extern u8 *(*D_800A2444[])(void);
extern void func_80083DE0(void *, s32, s32, s32, s32);
static inline s32 step_47c8(u8 *a)
{
    switch (a[6]) {
    case 0:
        a[6]++;
        func_8004ED94(0x51, 0x41);
        func_80074590(0x19, 0, 0xF);
        D_1F800137 = 0;
        break;
    case 1:
        if (a[0x29] == 0 && (D_800E7FC7 & 1) == a[0x5F]) {
            a[6] = 0;
            return 1;
        }
        break;
    }
    return 0;
}
void f_UpdateCryingDoorEntrance(u8 *a)
{
    u8 *e = D_800E7E80;
    u8 *g = D_800BF808_1760;
    u8 f;

    if (g[0xE] != 0 && g[0xF] == a[3]) {
        H(a, 0x36) = H(a, 0x8C) - 0x100;
    } else {
        H(a, 0x36) = H(a, 0x8C);
    }
    switch (a[5]) {
    case 0:
        if (a[0x29] != 0 && (e[0x29] & 0x80) && e[0x17B] == 0) {
            func_80040B48(0x57);
            D_1F800137 = 2;
            f = e[0x174];
            if (f & 2) {
                a[5] = 1;
                e[5] = 0x39;
                e[6] = 2;
            } else if (f & 1) {
                a[5] = 4;
                e[5] = 0x38;
                e[6] = 2;
            } else {
                a[5] = 5;
            }
        }
        break;
    case 2:
        a[0x29] = 1;
        a[5]++;
        func_80074590(0x94, 0, 0);
        func_8004ED94(0x50, 0x41);
    case 3:
        if (func_80073328(a) != 0) {
            a[5] = 0;
        }
        break;
    case 1:
    case 4:
        if (D_800BF80E != 0) {
            a[5]++;
        }
        break;
    case 5:
        if (step_47c8(a) != 0) {
            a[5] = 0;
        } else if ((e[0x174] & 2) && (e[0x29] & 0x80) && e[0x17B] == 0) {
            D_800BF81E = 0;
            D_1F800137 = 2;
            a[5] = 2;
            a[6] = 0;
        }
        break;
    }
}

#define H_d43e(o) (*(s16 *)(a + (o)))
static inline s32 DoorReject_8cf0(u8 *a)
{
    switch (a[6]) {
    case 0:
        a[6]++;
        func_8004ED94(0x2B, 0x41);
        func_80074590(0x19, 0, 0xF);
        D_1F800137 = 0;
        break;
    case 1:
        if (a[0x29] == 0 && (D_800E7FC7 & 1) == a[0x5F]) {
            a[6] = 0;
            return 1;
        }
        break;
    }
    return 0;
}
void func_80128CF0(u8 *a)
{
    u8 *t = D_800E7E80;
    u8 *g;
    s8 *q;

    switch (a[5]) {
    case 0:
        if (D_800BF870.pad1[0] == 8) {
            a[5] = 1;
            a[0] = 2;
            H_d43e(0x50) = 0x400;
            func_80072EFC(a);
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
        if (func_80072F14(a) != 0) {
            a[0] = 1;
            a[5]++;
            D_800BF870.pad1[0] = 5;
        }
        break;
    case 3:
        if (a[0x29] != 0 && t[0x29] != 0 && t[0x17B] == 0) {
            D_1F800137 = 2;
            if (!(D_800BFE56 & 2)) {
                a[5]++;
            } else {
                q = (s8 *)D_800BF808;
                if (q[5] == 0 && ((u8 *)q)[0x31] == 0) {
                    a[5] = 5;
                    a[0] = 2;
                    func_80074590(0x17, 0, 0xF);
                }
            }
        }
        break;
    case 4:
        if (DoorReject_8cf0(a) != 0) {
            a[5] = 0;
        }
        break;
    case 5:
        if (func_80072E60(a) != 0) {
            a[5]++;
            D_1F800236 = 1;
            g = D_800BF808;
            g[7] = 2;
            g[0x31] = 1;
            *(s16 *)(g + 0x32) = 0x11B;
        }
        break;
    }
}

typedef struct { s16 x, y, z; u8 b6; s16 w, h; } TEnt05;
extern u8 D_8013EF58[];
extern u8 D_8013EF64[];
extern TEnt05 D_8013EF70[];
extern u8 D_800BF817;
void f_UpdateKujaraInteriorEntranceActor(u8 *a) {
    u8 k;

    switch (a[4]) {
    case 0:
        if (func_80051B70(a, 0xC, D_8013EF58[a[3]]) != 0) {
            break;
        }
        a[4]++;
        a[0x28] |= 0x80;
        k = D_8013EF64[a[3]];
        if (k != 0) {
            a[0x2A] = k;
            if (D_8013EF70[a[3]].x != 0) {
                H(a, 0x60) = (u16)D_8013EF70[a[3]].x - U(a, 0x2E);
            } else {
                H(a, 0x60) = D_8013EF70[a[3]].x;
            }
            if (D_8013EF70[a[3]].z != 0) {
                H(a, 0x64) = (u16)D_8013EF70[a[3]].z - U(a, 0x36);
            } else {
                H(a, 0x64) = D_8013EF70[a[3]].z;
            }
            H(a, 0x62) = D_8013EF70[a[3]].y;
            a[0x5F] = D_8013EF70[a[3]].b6;
            H(a, 0x82) = D_8013EF70[a[3]].w;
            H(a, 0x80) = H(a, 0x82) / 2;
            {
                u16 hh = D_8013EF70[a[3]].h;
                a[0] = 1;
                H(a, 0x86) = hh;
            }
            H(a, 0x84) = H(a, 0x86) / 2;
        }
        H(a, 0x50) = 0;
        a[0x29] = 0;
        H(a, 0x5A) = U(a, 0x56);
        switch (a[3]) {
        case 0:
        case 1:
            a[0xBF] = 0;
            a[8] = 0;
            W(P(a, 0xC0), 0x40) = 0;
            break;
        case 2:
            a[0x46] = 1;
            a[0xBF] = 1;
            H(a, 0x88) = U(a, 0x2E);
            H(a, 0x8A) = U(a, 0x32);
            H(a, 0x8C) = U(a, 0x36);
            {
                u8 *g = D_800BF808;
                if (g[0xE] != 0 && g[0xF] == 2) {
                    a[4] = 1;
                    a[5] = 0;
                    a[6] = 2;
                    func_80072EFC(a);
                }
            }
            break;
        case 3:
            W(P(a, 0xC0), 0x40) = 0;
            a[0xBF] = 0;
            break;
        case 5:
            a[0x46] = 0;
            a[0xBF] = 1;
            func_80040C00(0x78);
            break;
        case 6:
            a[0x46] = 1;
            a[0xBF] = 1;
            H(a, 0x88) = U(a, 0x2E);
            H(a, 0x8A) = U(a, 0x32);
            H(a, 0x8C) = U(a, 0x36);
            break;
        case 4:
        case 7:
            a[0x46] = 1;
            a[0xBF] = 1;
            break;
        case 8:
            a[0x46] = 1;
            a[0xBF] = 1;
            if (D_800BF873 != 0) {
                func_80051B04(P(a, 0xC0), 0xC, 0x5E);
            }
            break;
        }
        H(a, 0x7E) = 0;
        H(a, 0x7C) = 0;
        break;
    case 1:
        switch (H(a, 0x7C)) {
        case 0:
            {
                u8 *g = D_800BF808;
                if (g[0xE] == 0) {
                    goto idle;
                }
                if (g[0xF] != a[3]) {
                    a[0] = 3;
                    H(a, 0x7C)++;
                }
            }
            break;
        case 1:
            if (D_800BF816 != 0) {
                goto busy;
            }
            a[0] = 1;
            H(a, 0x7C) = 0;
            break;
        }
        if (D_800BF816 != 0) {
        busy:
            if (D_800BF817 == a[3]) {
                func_80077EBC(a);
            }
        } else {
        idle:
            func_8007778C(a);
        }
        switch (a[3]) {
        case 0:
            func_80073328(a);
            func_800735F4(a, 0x5C);
            break;
        case 1:
            func_801284F0(a);
            break;
        case 2:
            {
                u8 *g = D_800BF808;
                if (g[0xE] != 0 && g[0xF] == a[3]) {
                    H(a, 0x2E) = U(a, 0x88) - 0x26D;
                    H(a, 0x32) = U(a, 0x8A);
                    H(a, 0x36) = U(a, 0x8C) + 0x394;
                } else {
                    H(a, 0x2E) = U(a, 0x88);
                    H(a, 0x32) = U(a, 0x8A);
                    H(a, 0x36) = U(a, 0x8C);
                }
            }
            func_80073328(a);
            func_800735F4(a, 0x58);
            break;
        case 3:
            func_801284F0(a);
            func_800735F4(a, 0x5A);
            break;
        case 4:
            f_UpdateKujaraWashingShedEntrance(a);
            break;
        case 5:
            func_80128904(a);
            break;
        case 6:
            f_UpdateCryingDoorEntrance(a);
            break;
        case 7:
            func_80073328(a);
            func_800735F4(a, 0x6E);
            break;
        case 8:
            func_80128CF0(a);
            break;
        }
        if (a[1] != 0) {
            func_800517F8(a);
        }
        a[0x29] = 0;
        break;
    case 2:
        break;
    case 3:
        func_8007A624(a);
        break;
    }
}

void func_801294DC(s32 arg0) {
    func_80073328();
    func_800735F4(arg0, 0x5C);
}

void func_8012950C(void) {
    ((s32 (*)())func_801284F0)();
}

void func_8012952C(u8 *a)
{
    u8 *g = D_800BF808;

    if (g[0xE] != 0 && g[0xF] == a[3]) {
        *(s16 *)(a + 0x2E) = *(s16 *)(a + 0x88) - 0x26D;
        *(s16 *)(a + 0x32) = *(s16 *)(a + 0x8A);
        *(s16 *)(a + 0x36) = *(s16 *)(a + 0x8C) + 0x394;
    } else {
        *(s16 *)(a + 0x2E) = *(s16 *)(a + 0x88);
        *(s16 *)(a + 0x32) = *(s16 *)(a + 0x8A);
        *(s16 *)(a + 0x36) = *(s16 *)(a + 0x8C);
    }
    func_80073328(a);
    func_800735F4(a, 0x58);
}

void func_801295C4(s32 arg0) {
    ((s32 (*)())func_801284F0)();
    func_800735F4(arg0, 0x5A);
}

void func_801295F4(s32 arg0) {
    func_80073328();
    func_800735F4(arg0, 0x6E);
}

void func_80129624(void *arg0) {
    u8 temp_v1;

    temp_v1 = M2C_FIELD(arg0, u8 *, 4);
    switch (temp_v1) {                              /* irregular */
    case 0:
        if (func_80051B70(arg0, 0xC, 0x21) == 0) {
            M2C_FIELD(arg0, u8 *, 0xD) = (u8) (M2C_FIELD(arg0, u8 *, 0xD) | 4);
            M2C_FIELD(M2C_FIELD(arg0, void **, 0xC0), s8 *, 0x3F) = 0x3C;
            M2C_FIELD(arg0, s8 *, 0) = 1;
            M2C_FIELD(arg0, s16 *, 0x80) = 0xA0;
            M2C_FIELD(arg0, s16 *, 0x82) = 0x140;
            M2C_FIELD(arg0, s16 *, 0x84) = 0xA0;
            M2C_FIELD(arg0, s16 *, 0x86) = 0x140;
            M2C_FIELD(arg0, s16 *, 0x58) = 0;
            M2C_FIELD(arg0, s16 *, 0x56) = 0;
            M2C_FIELD(arg0, s16 *, 0x54) = 0;
            if (func_8004766C(arg0) != 0) {
                M2C_FIELD(arg0, u8 *, 4) = (u8) (M2C_FIELD(arg0, u8 *, 4) + 1);
                return;
            }
        }
    case 2:
        return;
    case 1:
        if (func_8007778C(arg0) != 0) {
            func_800517F8(arg0);
            return;
        }
        break;
    case 3:
        func_8007A624(arg0);
        break;
    }
}

void func_80129730(void *arg0) {
    u8 temp_v1;

    temp_v1 = M2C_FIELD(arg0, u8 *, 4);
    switch (temp_v1) {                              /* irregular */
    case 0:
        M2C_FIELD(arg0, s16 *, 0x80) = 0x40;
        M2C_FIELD(arg0, s16 *, 0x82) = 0x80;
        M2C_FIELD(arg0, s16 *, 0x84) = 0x1F4;
        M2C_FIELD(arg0, s8 *, 8) = 0;
        M2C_FIELD(arg0, s8 *, 9) = 0;
        M2C_FIELD(arg0, s8 *, 0) = 1;
        M2C_FIELD(arg0, s8 *, 0xB) = 0;
        M2C_FIELD(arg0, s8 *, 0x29) = 0;
        M2C_FIELD(arg0, s16 *, 0x86) = 0x2BC;
        M2C_FIELD(arg0, u8 *, 4) = (u8) (M2C_FIELD(arg0, u8 *, 4) + 1);
        return;
    case 1:
        func_8007778C(arg0);
        M2C_FIELD(arg0, s8 *, 0x29) = 0;
        return;
    case 3:
        func_8007A624(arg0);
        /* fallthrough */
    case 2:
        return;
    }
}

/* func_801298E0, inlined */
static inline void Init_97EC(void *arg0) {
    M2C_FIELD(arg0, s16 *, 0x80) = 0x8C;
    M2C_FIELD(arg0, s16 *, 0x82) = 0x118;
    M2C_FIELD(arg0, s16 *, 0x84) = 0x1F4;
    M2C_FIELD(arg0, s16 *, 0x86) = 0x3E8;
    M2C_FIELD(arg0, s8 *, 0x2A) = 4;
    M2C_FIELD(arg0, s32 *, 0x2C) = 0x35200000;
    M2C_FIELD(arg0, s32 *, 0x30) = 0xCEC80000;
    M2C_FIELD(arg0, s32 *, 0x34) = 0x35E80000;
}
void func_801297EC(u8 *a)
{
    switch (a[4]) {
    case 0:
        a[8] = 0;
        a[9] = 0;
        a[0] = 1;
        a[0xB] = 0;
        a[0x5E] = 0;
        a[0x29] = 0;
        a[4]++;
        if (a[3] == 0) {
            Init_97EC(a);
        }
        *(s16 *)(a + 0x60) = a[3];
        a[3] = 2;
        func_800517F8(a);
        break;
    case 1:
        func_8007778C(a);
        break;
    case 2:
    case 3:
        func_8007A624(a);
        break;
    }
}

void func_801298E0(void *arg0) {
    M2C_FIELD(arg0, s16 *, 0x80) = 0x8C;
    M2C_FIELD(arg0, s16 *, 0x82) = 0x118;
    M2C_FIELD(arg0, s16 *, 0x84) = 0x1F4;
    M2C_FIELD(arg0, s16 *, 0x86) = 0x3E8;
    M2C_FIELD(arg0, s8 *, 0x2A) = 4;
    M2C_FIELD(arg0, s32 *, 0x2C) = 0x35200000;
    M2C_FIELD(arg0, s32 *, 0x30) = 0xCEC80000;
    M2C_FIELD(arg0, s32 *, 0x34) = 0x35E80000;
}

void func_801297EC();
u8 *func_80129924(void *a0, u8 a1)
{
    u8 *r = func_80072DDC(0, 1, 4, 0x1F);

    if (r == 0) {
        return 0;
    }
    *(void **)(r + 0x1C) = func_801297EC;
    r[3] = a1;
    *(s16 *)(r + 0x58) = 0;
    *(s16 *)(r + 0x56) = 0;
    *(s16 *)(r + 0x54) = 0;
    *(void **)(r + 0x10) = a0;
    r[0x28] |= 0x80;
    return r;
}

typedef struct { s16 pad0, a, pad1, b, pad2, c; } V264;
extern u8 D_800BF871;
#define P(p,o) (*(u8 **)((u8 *)(p) + (o)))
s32 func_8012999C(u8 *a) {
    V264 v;
    u8 *e = D_800E7E80;
    u16 x, z;
    switch (a[6]) {
    case 0:
        if (D_800BF871 != 0) {
            return 1;
        }
        a[6] = 1;
        H(a,0x40) = 8;
        H(P(a,0xC0),2) += 0x190;
        x = UH(a,0x2E);
        H(e,0x2E) = x;
        H(e,0x32) = UH(a,0x32) + UH(P(a,0xC0),2) - UH(e,0x84);
        z = UH(a,0x36);
        v.a = x;
        v.b = -0x1BF8;
        H(e,0x36) = z;
        v.c = z;
        func_8006CBA8(&v);
        {
        u8 *c = D_800E8008;
        H(c,0x6C) = 0x6D6;
        H(c,0x6E) = 0x40;
        c[0x64] = 1;
        H(c,0x70) = 0xC00;
        func_8006E294(c, c + 0x38);
        }
        break;
    case 1:
        if (--H(a,0x40) == -1) {
            H(a,0x40) = 0x28;
            a[6]++;
        }
        break;
    case 2:
        H(P(a,0xC0),2) -= 0xA;
        H(e,0x32) -= 0xA;
        if (--H(a,0x40) == 0) {
            u8 *c;
            a[6]++;
            c = D_800E8008;
            c[0x64] = 0;
            H(c,0xA) = H(e,0x2E);
            H(c,0xE) = H(e,0x32);
            H(c,0x12) = H(e,0x36);
        }
        break;
    case 3:
        e[4] = 4;
        e[5] = 0x24;
        e[6] = 4;
        e[7] = 0;
        D_1F800137 = 0;
        a[0x29] = 0;
        func_80074590(0x10, 0xE, -0x14);
        return 1;
    }
    if (a[6] != 0 && (u16)(D_1F80017C_0fe7 % 10) == 0) {
        func_80074590(0x36, -9, -0x3C);
    }
    return 0;
}

#define U_0cc7(p, o) (*(u16 *)((p) + (o)))
#define S(p, o) (*(s16 *)((p) + (o)))
#define E8(o) MEMBER_AT(u8, D_800E8008, o)
#define E16(o) MEMBER_AT(u16, D_800E8008, o)
s32 func_80129BF8(u8 *a)
{
    u8 *t = D_800E7E80;
    u8 *m;
    u8 *g;
    u8 *h;
    s32 st;

    st = a[6];
    switch (st) {
    case 0:
        if (t[0x2A] == 1 && S(t, 0x36) < S(a, 0x36)) {
            U_0cc7(t, 0x36) = U_0cc7(a, 0x36);
            if (D_800BF873 == 0 && t[0x29] != 0 && t[0x17B] == 0) {
                g = D_800BF808;
                if (*(s8 *)(g + 5) == 0 && g[0x31] == 0) {
                    D_1F800137 = 2;
                    a[6]++;
                    func_8006CBA8(t + 0x2C);
                    E16(0x6C) = 0x6D6;
                    E8(0x64) = 1;
                    E16(0x6E) = 0x40;
                    E16(0x70) = 0xC00;
                    S(a, 0x40) = 0xF;
                    func_80054D14(t, 2, 6);
                    t[4] = 4;
                    t[5] = 0x21;
                    t[6] = 0;
                    U_0cc7(t, 0x56) = 0xC00;
                }
            }
        }
        break;
    case 1:
        m = *(u8 **)(a + 0xC0);
        U_0cc7(m, 2) += 0xA;
        U_0cc7(t, 0x32) += 0xA;
        if (--S(a, 0x40) == -1) {
            a[6]++;
        }
        break;
    case 2:
        D_1F800236 = 4;
        h = D_800BF808;
        h[7] = st;
        h[0x31] = 1;
        U_0cc7(h, 0x32) = 0x406;
        a[6]++;
        break;
    case 3:
        U_0cc7(*(u8 **)(a + 0xC0), 2) += 0xA;
        U_0cc7(t, 0x32) += 0xA;
        break;
    }
    if (a[6] != 0) {
        if (D_1F80017C_0fe7 % 10 == 0) {
            func_80074590(0x36, -9, -0x3C);
        }
    }
}

typedef struct { s16 v0, v1, v2, v3, v4; } G5;
extern G5 D_8013EFDC[];
void func_80129E68(u8 *a) {
    s32 i;
    u8 *q;
    s16 n;

    switch (a[4]) {
    case 0:
        switch (a[5]) {
        case 0:
            n = 2;
            a[8] = n;
            if (D_800ED098 < 2) {
                a[4] = 3;
                break;
            }
            a[9] = 2;
            a[0xD] = 4;
            a[0xB] = 0xF;
            H(a, 0xB8) = 0xE00;
            H(a, 0xBA) = 0x1000;
            H(a, 0xBC) = 0x1000;
            a[5]++;
            for (i = 0; i < a[8]; i++) {
                q = (u8 *)func_8007AAE8();
                PART(a, i) = q;
                H(q, 6) = D_8013EFDC[i].v0;
                H(PART(a, i), 0) = D_8013EFDC[i].v1;
                H(PART(a, i), 2) = D_8013EFDC[i].v2;
                H(PART(a, i), 4) = D_8013EFDC[i].v3;
                H(PART(a, i), 8) = 0;
                H(PART(a, i), 0xA) = 0;
                H(PART(a, i), 0xC) = 0;
                H(PART(a, i), 0x38) = 0x1000;
                H(PART(a, i), 0x3A) = 0x1000;
                H(PART(a, i), 0x3C) = 0x1000;
                func_80051B04(PART(a, i), 0xC, D_8013EFDC[i].v4);
            }
            PART(a, 0)[0x3F] = 0x30;
            PART(a, 1)[0x3F] = 0;
            H(PART(a, 1), 0x38) = 0x400;
            break;
        case 1:
            if (func_8012999C(a) != 0) {
                a[4] = 1;
                a[5] = 0;
                a[6] = 0;
            }
            func_8007778C(a);
            func_80051844(a);
            break;
        }
        break;
    case 1:
        func_80129BF8(a);
        if (func_8007778C(a) != 0) {
            func_80051844(a);
        }
        a[0x29] = 0;
        break;
    case 2:
        break;
    case 3:
        func_8007A624(a);
        break;
    }
}

void func_8012A0C8(u8 *a) {
    s32 n;
    s32 r;
    u8 t = a[3] & 0x1F;
    do {
        n = t;
    } while (0);
    W(a, 0x10) = 0;
    if (t > 0 && t < 0x20) {
        r = func_80133E8C(a, n);
        W(a, 0x10) = r;
        if (r == 0) {
            n = 0;
            a[3] &= 0xE0;
        }
    }
    if (n == 0x18) {
        r = func_80051B70(a, 0xC, 0x22);
    } else {
        r = func_80051B70(a, 0xC, 0x24);
    }
    if (r) {
        return;
    }
    a[0] = 1;
    S_c10a(a, 0x80) = 0xA0;
    S_c10a(a, 0x82) = 0x140;
    S_c10a(a, 0x84) = 0xA0;
    S_c10a(a, 0x86) = 0x140;
    S_c10a(a, 0x58) = 0;
    S_c10a(a, 0x54) = 0;
    S_c10a(a, 0x44) = 0;
    if (!func_8004766C(a)) {
        return;
    }
    func_80049760(a);
    r = D_1F8001A0;
    S_c10a(a, 0x62) = 0;
    a[0xBE] = 0;
    U(a, 0x60) = r;
    func_8004130C(a, 0);
    a[0x29] = 0;
    if (func_8012A244(a)) {
        U(a, 0x62) = D_1F8001A2;
        U(a, 0x58) = D_1F8001A2;
    }
    func_800517F8(a);
    S_c10a(a, 0x50) = 0;
    a[0x5F] = 0;
    a[0x29] = 0;
    S_c10a(a, 0x64) = 0;
    S_c10a(a, 0x66) = 0;
    if (!(D_800BFE56 & 0x20)) {
        a[4] = 1;
        return;
    }
    if (n == 0x18) {
        a[4] = 1;
        S_c10a(a, 0x66) = 1;
    } else {
        a[4] = 4;
    }
}

#define ABS(x) ((x) < 0 ? -(x) : (x))
s32 func_8012A244(u8 *a)
{
    register s32 w __asm__("$18");
    register s32 h __asm__("$19");
    s16 x;
    s16 z;
    register s32 s __asm__("$22");
    register s32 c __asm__("$21");
    s32 r0;
    u8 flags;
    s32 v;

    if (a[0x29] & 0x80) {
        goto end;
    }
    H(a, 0x32) = UH(a, 0x32) + 0x10 + (H(a, 0x50) >> 4);
    if (a[0x2A] == 1 && H(a, 0x36) >= 0x2AF9 && H(a, 0x36) < 0x2D50 && H(a, 0x32) >= -0x23E0) {
        H(a, 0x32) = -0x23E0;
        return a[0x29] |= 0x40;
    }
    {
        register s32 t __asm__("$4") = H(a, 0x62);
        s32 u;
        w = UH(a, 0x80);
        h = UH(a, 0x86);
        u = UH(a, 0x84);
        w -= 0x46;
        __asm__("" : : "r"(w));
        h -= u;
        func_80083F50(t);
    }
    x = -((s16)h * func_80083E80(H(a, 0x62))) >> 12;
    c = func_80083E80(H(a, 0x62));
    s = func_80083F50(H(a, 0x62));
    r0 = func_800492B0(a, (s16)x, (s16)((((s16)h * s) << 4) >> 16), H(a, 0x60));
    flags = r0 == 1;
    if (func_800492B0(a, (s16)((((s16)w * s - ((s16)h * c)) << 4) >> 16), (s16)((((s16)w * c + ((s16)h * s)) << 4) >> 16), H(a, 0x60)) == 1) {
        flags |= 2;
    }
    x = (-(s16)w * s - ((s16)h * c)) >> 12;
    z = (-(s16)w * c + ((s16)h * s)) >> 12;
    if (func_800492B0(a, (s16)x, (s16)z, H(a, 0x60)) == 1) {
        flags |= 4;
    }
    switch (flags) {
    case 0:
        if (r0 == 2) {
            a[4] = r0;
            a[5] = 0;
            a[6] = 0;
            a[7] = r0;
            a[0] = r0;
        }
        return 0;
    case 1:
    case 2:
    case 3:
        v = w << 16;
        __asm__("" : "+r"(v));
        v >>= 16;
        goto calc;
    case 6:
        if (H(a, 0x44) >= 0) {
            v = w << 16;
            v >>= 16;
            goto calc;
        }
    case 4:
    case 5:
        v = w << 16;
        v >>= 16;
        v = -v;
    calc:
        {
            s32 hh = (s16)h;
            x = (u32)(v * s - hh * c) >> 12;
            z = (u32)(v * c + hh * s) >> 12;
        }
        break;
    case 7:
        {
            s32 hh = (s16)h;
            x = (u32)-(hh * c) >> 12;
            z = (u32)(hh * s) >> 12;
        }
        break;
    }
    __asm__("" : : "r"(w), "r"(h));
    if (func_800455C0(a, (s16)x, (s16)z, H(a, 0x60)) != 0) {
        a[0x29] |= 0x40;
        func_80049674(a);
        H(a, 0x60) = D_1F8001A0;
        {
            s32 t = __builtin_abs(H(a, 0x44));
            if (t >= 0x300) {
                H(a, 0x62) = D_1F8001A2;
            }
        }
        if (!(D_1F8001A6 & 0xF00)) {
            if (!(a[3] & 0x40) && (a[3] & 0x1F) != 0x18) {
                a[4] = 2;
                a[5] = 0;
                a[6] = 0;
                a[7] = 2;
                a[0] = 2;
            }
        }
    }
end:
    return a[0x29];
}

typedef union { s32 w; struct { u16 lo; s16 hi; } h; } Fx12;
typedef struct { Fx12 x, y, z; } V12;
void func_8012A634(u8 *a)
{
    V12 v;
    s16 oz;
    s16 w;

    switch (a[5]) {
    case 0:
        if (a[0x5F] & 0x80) {
            H(a, 0x40) = 0x14;
            a[6] = 0;
            a[5]++;
        }
        break;
    case 1:
        if (!(a[0x5F] & 0x80)) {
            goto clr;
        }
        if (H(a, 0x40) != 0) {
            H(a, 0x40)--;
            break;
        }
        if ((a[0x5F] & 0xF0) == 0xA0) {
            H(a, 0x44) = -0x600;
            H(a, 0x4E) = -0x80;
        } else {
            H(a, 0x44) = 0x600;
            H(a, 0x4E) = 0x80;
        }
        H(a, 0x40) = 5;
        a[5] = 2;
        break;
    case 2:
        H(a, 0x44) += H(a, 0x4E);
        if (H(a, 0x4E) > 0) {
            if (H(a, 0x44) > 0x1400) {
                H(a, 0x44) = 0x1400;
            }
        } else if (H(a, 0x44) < -0x1400) {
            H(a, 0x44) = -0x1400;
        }
        if (H(a, 0x40) != 0) {
            if (--H(a, 0x40) == 0) {
                func_80074590(0x81, 0, 0);
            }
        }
        if (a[0x5F] & 3) {
            if (H(a, 0x44) >= 0) {
                if (!(a[0x5F] & 1)) {
                    H(a, 0x44) = 0;
                    a[5] = 0;
                }
            } else if (a[0x5F] & 1) {
                H(a, 0x44) = 0;
                a[5] = 0;
            }
        }
        if (H(a, 0x44) == 0) {
            break;
        }
        oz = UH(a, 0x36);
        func_80041A1C(a, 1);
        func_8004766C(a);
        if (oz == H(a, 0x36)) {
            a[0x5F] |= 8;
        } else {
            if (H(a, 0x44) != 0) {
                if (H(a, 0x44) >= 0) {
                    w = UH(a, 0x80);
                } else {
                    w = -UH(a, 0x80);
                }
                a[0x5F] |= func_80045CAC(a, w, (s16)(UH(a, 0x86) - UH(a, 0x84) - 0x18), H(a, 0x60)) << 3;
            }
            switch (a[0x2A]) {
            case 2:
                if (H(a, 0x36) < 0x3585) {
                    goto chk;
                }
                break;
            case 6:
                if (H(a, 0x36) >= 0x1AF4) {
                    goto chk;
                }
                break;
            case 8:
                if ((u16)(UH(a, 0x36) - 0x1A90) < 0xF3D) {
                    goto chk;
                }
                break;
            default:
                goto chk;
            }
            H(a, 0x44) = 0x1000;
            a[0x5F] |= 8;
        }
    chk:
        if (a[0x5F] & 8) {
            s32 t = H(a, 0x44);

            if (t < 0) {
                t = -t;
            }
            if (t >= 0x1000) {
                a[4] = 2;
                a[5] = 0;
                a[6] = 0;
                a[7] = 2;
                a[0] = 2;
                break;
            }
        clr:
            a[5] = 0;
        }
        break;
    }
    func_8012A244(a);
    if (a[0x29] & 0xC0) {
        if (H(a, 0x50) != 0) {
            if (H(a, 0x50) >= 0x100) {
                v = *(V12 *)(a + 0x2C);
                v.y.h.hi += 0xA0;
                func_8003116C(0xD, &v, -100);
                if (a[2] == 0x2F) {
                    if (H(a, 0x66) != 0) {
                        H(a, 0x66) = 0;
                        goto skip;
                    }
                    func_80074590(0x32, -5, 0);
                } else {
                    func_80074590(0x32, -8, 0);
                }
            }
        skip:
            H(a, 0x50) = 0;
        }
        if (a[0x29] & 0x80) {
            H(a, 0x62) = 0;
        }
        func_8004139C(a + 0x58, H(a, 0x62), 0x40);
    } else {
        H(a, 0x50) += 0x20;
        if (H(a, 0x50) >= 0x1000) {
            H(a, 0x50) = 0x1000;
        }
    }
}

#define PW(o) (*(u8 **)(a + (o)))
void func_8012AA64(u8 *a) {
    u8 *c;
    s32 v;

    switch (a[6]) {
    case 0:
        SH(0x64) += a[7];
        if (SH(0x64) < 2) {
            if ((a[3] & 0x1F) == 0x18) {
                func_80051B04(PW(0xC0), 0xC, 0x23);
            } else {
                func_80051B04(PW(0xC0), 0xC, 0x25);
            }
            a[4] = 1;
            if (SH(0x44) != 0) {
                a[5] = 2;
            } else {
                a[5] = 0;
            }
            func_80074590(0x82, 0, 0);
            a[0] = 1;
        } else {
            if (a[1] != 0) {
                func_801327F8(a, 0);
                func_801327F8(a, 1);
                func_801327F8(a, 2);
                func_80074590(0x83, 0, 0);
            }
            SH(0x40) = 4;
            a[6]++;
        }
        break;
    case 1:
        SH(0x40)--;
        if (SH(0x40) == 0) {
            c = PW(0x10);
            if (c != 0) {
                c[5] = 0;
                c[4] = 2;
            }
            a[4] = 3;
        } else {
            if (SH(0x40) >= 2) {
                v = 0x3C;
            } else {
                v = 0x1E;
            }
            SH(0x58) = v;
            if (UH_1ff1(0x40) & 1) {
                SH(0x58) = -v;
            }
        }
        break;
    }
}

extern u8 D_1F80027A;
/* func_8012B118, inlined */
static inline s32 Chk8012B118(u8 *p)
{
    s32 v = D_1F800207_9c67;

    if (v < 4 && v != 0) {
        if (p[0x2A] < 4) {
            func_8010E5C4(p);
            return 1;
        }
    } else if (p[0x2A] == D_1F800207_9c67) {
        func_8010E5C4(p);
        return 1;
    }
    return 0;
}
void func_8012ABFC(u8 *a)
{
    u8 *q;

    switch (a[4]) {
    case 0:
        func_8012A0C8(a);
        break;
    case 1:
        if (a[0xBF] == 0 || D_1F800207_9c67 >= 4) {
            func_8007778C(a);
        }
        if (Chk8012B118(a)) {
            if (!(a[3] & 0x80) && D_1F80027A == 0) {
                func_8012A634(a);
            }
            func_800517F8(a);
        }
        a[0x5F] = 0;
        a[0x29] = 0;
        break;
    case 2:
        func_8007778C(a);
        func_800518FC(a);
        switch (a[5]) {
        case 0:
        case 1:
        case 2:
        case 3:
        case 4:
        case 6:
        case 7:
            func_8012AA64(a);
            break;
        case 5:
        case 8:
            switch (a[6]) {
            case 0:
                func_801327F8(a, 0);
                func_801327F8(a, 1);
                func_801327F8(a, 2);
                func_8003116C(0x24, a + 0x2C, -0x14);
                func_80074590(0x83, 0, 0);
                a[6]++;
                break;
            case 1:
                UH(a, 0xB8) += 0x100;
                if (UH(a, 0xB8) >= 0x1400) {
                    q = *(u8 **)(a + 0x10);
                    if (q != NULL) {
                        q[5] = 0;
                        q[4] = 2;
                    }
                    a[4] = 3;
                }
                break;
            }
            UH(a, 0xBA) = UH(a, 0xBC) = UH(a, 0xB8);
            break;
        }
        Chk8012B118(a);
        a[0x5F] = 0;
        a[0x29] = 0;
        break;
    case 3:
        func_8007A624(a);
        break;
    case 4:
        switch (a[5]) {
        case 0:
            a[5]++;
            break;
        case 1:
            q = *(u8 **)(a + 0x10);
            if (q != NULL) {
                q[5] = 0;
                q[4] = 2;
            }
            a[4] = 3;
            break;
        }
        break;
    }
}

typedef struct { s16 x, y, z; u8 kind, flags; } T233;
extern T233 D_8013EFF0[];
extern T233 D_8013F138[];
extern u8 *func_8007A980();
/* spawns one actor of a placement table, inlined */
static inline u8 *func_8012AEFC_spawn2F(s32 kind, T233 *t)
{
    void func_8012ABFC();
    u8 *n = func_8007A980(1, 4, 0);
    if (n == 0) {
        return 0;
    }
    *(void (**)())(n + 0x1C) = func_8012ABFC;
    n[2] = 0x2F;
    n[3] = kind;
    H(n,0x2E) = t->x;
    H(n,0x32) = t->y - 0xA0;
    H(n,0x36) = t->z;
    n[0x5E] = t->flags & 0xF;
    n[0xBF] = t->flags & 0xF0;
    return n;
}
/* spawns one actor of a placement table, inlined */
static inline u8 *func_8012AEFC_spawn30(s32 kind, T233 *t)
{
    void func_8012B824();
    u8 *n = func_8007A980(1, 4, 0);
    if (n == 0) {
        return 0;
    }
    *(void (**)())(n + 0x1C) = func_8012B824;
    n[2] = 0x30;
    n[3] = kind;
    H(n,0x2E) = t->x;
    H(n,0x32) = t->y - 0xA0;
    H(n,0x36) = t->z;
    n[0x5E] = t->flags & 0xF;
    n[0xBF] = t->flags & 0xF0;
    return n;
}
void func_8012AEFC(u8 *a) {
    u8 *g;
    T233 *t;
    s32 i;
    switch (a[4]) {
    case 0:
        g = (u8 *)&D_800BF870;
        if ((u8)(g[1] - 1) < 3) {
            a[4] = 3;
            break;
        }
        a[4] = 1;
        if (g[3] == 0) {
            for (t = D_8013EFF0, i = 0; i < 0x29; i++, t++) {
                if (func_8012AEFC_spawn2F(t->kind, t) == 0) {
                    return;
                }
            }
        }
        for (t = D_8013F138, i = 0; i < 7; i++, t++) {
            if (func_8012AEFC_spawn30(t->kind, t) == 0) {
                return;
            }
        }
        break;
    case 1:
        a[4] = 3;
        break;
    case 2:
    case 3:
        func_8007ADD0();
        break;
    }
}

s32 func_8012B118(u8 *p)
{
    s32 v = D_1F800207_9c67;

    if (v < 4 && v != 0) {
        if (p[0x2A] < 4) {
            func_8010E5C4(p);
            return 1;
        }
    } else if (p[0x2A] == D_1F800207_9c67) {
        func_8010E5C4(p);
        return 1;
    }
    return 0;
}

typedef struct { s32 x, y, z; } V3;
void func_8012B188(u8 *a)
{
    V3 v = *(V3 *)(a + 0x2C);

    ((s16 *)&v)[3] += 0xA0;
    func_8003116C(0xD, &v, -0x64);
    if (a[2] == 0x2F) {
        if (*(s16 *)(a + 0x66) != 0) {
            *(s16 *)(a + 0x66) = 0;
            return;
        }
        func_80074590(0x32, -5, 0);
    } else {
        func_80074590(0x32, -8, 0);
    }
}

typedef struct { u16 x, y, z; } IcePos;
extern IcePos D_8013F170[];
extern s16 D_8013F188[];
extern u16 D_8013F1A0[];
static inline void IceSetPos(u8 *a, s32 i)
{
    UH(a, 0x2E) = D_8013F170[i].x;
    UH(a, 0x32) = D_8013F170[i].y;
    UH(a, 0x36) = D_8013F170[i].z;
}
static inline void IceFace(u8 *p, s32 v)
{
    H(p, 0x54) = 0;
    H(p, 0x58) = v;
    (*(u8 **)(p + 0xC0))[0x3F] = 0x32;
}
static inline void IceAnim(u8 *a)
{
    if (H(a, 0xE) == 0) {
        H(a, 0x42)++;
        if (H(a, 0x42) >= 0xC) {
            H(a, 0x42) = 0;
        }
        H(a, 0x5C) = ((D_8013F188[H(a, 0x42)] + 0xBD) * 64) | 0x2F;
        UH(a, 0xE) = D_8013F1A0[H(a, 0x42)];
    } else {
        H(a, 0xE)--;
    }
}
void f_UpdateIceBlockAndSculptureActor(u8 *a)
{
    u8 s;
    u16 x, y;

    switch (a[4]) {
    case 0:
        if (D_800BF9C5 >= 4) {
            if (func_80051B70(a, 0xC, 0x31) != 0) {
                break;
            }
            H(*(u8 **)(a + 0xC0), 0xA) = 0x800;
        } else {
            if (func_80051B70(a, 0xC, 0x3A) != 0) {
                break;
            }
            a[0xD] |= 8;
        }
        a[0] = 1;
        a[0x2A] = 8;
        a[4]++;
        a[3] |= 0x40;
        s = D_800BF9C5;
        if (s == 0) {
            a[0x5E] = 0;
            a[0x28] &= 0x7F;
            IceSetPos(a, 0);
            H(a, 0x80) = 0x9F;
            H(a, 0x82) = 0x13E;
            H(a, 0x84) = 0xA0;
            H(a, 0x86) = 0x140;
        } else if (s == 1) {
            a[0x5E] = 2;
            IceSetPos(a, 1);
            H(a, 0x80) = 0x9F;
            H(a, 0x82) = 0x13E;
            H(a, 0x84) = 0xA0;
            H(a, 0x86) = 0x140;
        } else if ((u8)(s - 2) < 2) {
            a[0x5E] = 3;
            IceSetPos(a, 2);
            H(a, 0x80) = 0x9F;
            H(a, 0x82) = 0x13E;
            H(a, 0x84) = 0xA0;
            H(a, 0x86) = 0x140;
        } else {
            a[0x5E] = 4;
            a[2] = 0x1F;
            IceSetPos(a, 3);
            H(a, 0x80) = 0x38;
            H(a, 0x82) = 0x70;
            H(a, 0x84) = 0x140;
            H(a, 0x86) = 0x140;
        }
        H(a, 0x50) = 0;
        a[0x5F] = 0;
        a[0x29] = 0;
        H(a, 0x44) = 0;
        H(a, 0x40) = 0;
        H(a, 0x42) = 0;
        H(a, 0xE) = 0;
        func_8004766C(a);
        func_80049760(a);
        x = D_1F8001A0;
        y = D_1F8001A2;
        a[0xBE] = 0;
        UH(a, 0x60) = x;
        UH(a, 0x62) = y;
        func_8004130C(a, 0);
        IceFace(a, UH(a, 0x62));
        func_800517F8(a);
        break;
    case 1:
        switch (a[0x5E]) {
        case 0:
            func_8007778C(a);
            if (func_8012B118(a) == 0) {
                break;
            }
            func_8012A634(a);
            if (a[5] == 2) {
                D_1F800137 = a[5];
                D_800BF841_5a20 = 1;
                D_800E806C = 8;
                func_8006CBA8(a + 0x2C);
                a[0x5E] = 1;
            }
            break;
        case 1:
            func_8007778C(a);
            func_8012B118(a);
            func_8012A634(a);
            func_8006CBA8(a + 0x2C);
            if (H(a, 0x36) < 0x1CE8) {
                a[0xD] = 4;
            }
            if (H(a, 0x32) >= -0x1FA4) {
                D_800BF9C5 = 1;
                D_1F800137 = 0;
                D_800BF841_5a20 = 0;
                D_800E806C = 0;
                a[4] = 3;
            }
            break;
        case 2:
            a[1] = 1;
            func_80077EBC(a);
            func_8012A634(a);
            if (H(a, 0x32) >= -0x18CD) {
                D_800BF9C5 = 2;
                a[0x5E] = 3;
                UH(a, 0x2E) = D_8013F170[2].x;
                UH(a, 0x32) = D_8013F170[2].y;
                UH(a, 0x36) = D_8013F170[2].z;
                func_80074590(0x32, -5, 0);
            }
            break;
        case 3:
            a[1] = 1;
            func_80077EBC(a);
            break;
        case 4:
            a[1] = 1;
            func_80077EBC(a);
            if (D_800BF9C5 == 6) {
                func_8004D4C4(0x88, 1);
                func_8004B0D8(a);
                a[4] = 3;
            }
            break;
        }
        if (a[1] != 0) {
            func_800517F8(a);
            IceAnim(a);
        }
        a[0x5F] = 0;
        a[0x29] = 0;
        break;
    case 2:
        a[0] = 1;
        a[4] = 1;
        a[5] = 0;
        a[6] = 0;
        func_8007778C(a);
        func_8012B118(a);
        func_800517F8(a);
        a[0x5F] = 0;
        a[0x29] = 0;
        H(a, 0x44) = 0;
        IceAnim(a);
        func_80074590(0x32, -5, 0);
        break;
    case 3:
        func_8007A624(a);
        break;
    }
}

void func_801327F8(void *a0, s32 a1);
void func_8012B824(u8 *a)
{
    switch (a[4]) {
    case 0:
        if (func_80051B70(a, 0xC, 0x21) != 0) {
            break;
        }
        a[0] = 1;
        *(s16 *)(a + 0x80) = 0xA0;
        *(s16 *)(a + 0x82) = 0x140;
        *(s16 *)(a + 0x84) = 0xA0;
        *(s16 *)(a + 0x86) = 0x140;
        *(s16 *)(a + 0x58) = 0;
        *(s16 *)(a + 0x56) = 0;
        *(s16 *)(a + 0x54) = 0;
        if (func_8004766C(a) == 0) {
            break;
        }
        func_80049760(a);
        *(s16 *)(a + 0x60) = D_1F8001A0_b0de;
        *(s16 *)(a + 0x62) = 0;
        a[0xBE] = 0;
        func_8004130C(a, 0);
        func_800517F8(a);
        *(s16 *)(a + 0x44) = 0;
        *(s16 *)(a + 0x4A) = 0;
        a[0x5F] = 0;
        a[0x29] = 0;
        if (!(D_800BFE56 & 0x20)) {
            a[4]++;
        } else {
            a[4] = 4;
        }
        break;
    case 1:
        if (a[0xBF] == 0 || D_1F800207_9c67 >= 3) {
            func_8007778C(a);
        }
        if (func_8012B118(a) != 0) {
            func_8004766C(a);
            if (!(a[0x29] & 0x80)) {
                *(s16 *)(a + 0x32) = (s16)(*(s16 *)(a + 0x32) + 0x10) + (*(s16 *)(a + 0x50) >> 4);
                if (func_800455C0(a, 0, (s16)(*(s16 *)(a + 0x86) - *(s16 *)(a + 0x84)), *(s16 *)(a + 0x60)) == 1) {
                    func_80049674(a);
                    *(s16 *)(a + 0x60) = D_1F8001A0_b0de;
                    a[0x29] |= 0x40;
                }
            }
            if (a[0x29] & 0xC0) {
                if (*(s16 *)(a + 0x50) != 0) {
                    if (*(s16 *)(a + 0x50) >= 0x100) {
                        func_8012B188(a);
                    }
                    *(s16 *)(a + 0x50) = 0;
                }
            } else {
                *(s16 *)(a + 0x50) += 0x20;
                if (*(s16 *)(a + 0x50) >= 0x1000) {
                    *(s16 *)(a + 0x50) = 0x1000;
                }
            }
            func_800517F8(a);
        }
        a[0x5F] = 0;
        a[0x29] = 0;
        break;
    case 2:
        func_80113294(a, a[0x5E]);
        func_80074590(0x88, 0, 0);
        func_801327F8(a, 3);
        func_801327F8(a, 4);
        func_801327F8(a, 5);
        a[4] = 3;
        break;
    case 3:
        func_8007A624(a);
        break;
    case 4:
        switch (a[5]) {
        case 0:
            a[5]++;
            break;
        case 1:
            func_8012B118(a);
            func_8004766C(a);
            if (!(a[0x29] & 0x80)) {
                *(s16 *)(a + 0x32) = (s16)(*(s16 *)(a + 0x32) + 0x10) + (*(s16 *)(a + 0x50) >> 4);
                if (func_800455C0(a, 0, (s16)(*(s16 *)(a + 0x86) - *(s16 *)(a + 0x84)), *(s16 *)(a + 0x60)) == 1) {
                    func_80049674(a);
                    *(s16 *)(a + 0x60) = D_1F8001A0_b0de;
                    a[0x29] |= 0x40;
                }
            }
            if (a[0x29] & 0xC0) {
                *(s16 *)(a + 0x50) = 0;
                func_800517F8(a);
                a[4] = 1;
            } else {
                *(s16 *)(a + 0x50) += 0x20;
                if (*(s16 *)(a + 0x50) >= 0x1000) {
                    *(s16 *)(a + 0x50) = 0x1000;
                }
            }
            break;
        }
        a[0x29] = 0;
        break;
    }
}

typedef struct { u8 pad[0x60]; s32 unk60; s32 unk64; } AreaStateF58;
typedef struct { u8 pad0[7]; u8 unk7; u8 pad8[6]; u8 unkE; u8 unkF; u8 pad10[0x21]; u8 unk31; s16 unk32; } AreaState808_E;
typedef struct { u8 pad[0xC0]; u8 *parts[1]; } AreaPartsOwner;
typedef struct { s16 unk0; s16 x, y, z; } PartPose;
extern PartPose D_8013F1B8[3];
extern PartPose D_8013F1D0[3];
typedef struct { u8 pad[0x5E]; u8 pose; u8 pad2[0xC0 - 0x5F]; s16 *parts[3]; } PosedActor;
typedef struct {
    u8 *ptr;
    u8 *clut;
    s16 x;
    s16 y;
} ClutCycle;
typedef struct { s16 x, y, z, pad; } RingVec;
typedef struct { s16 pos; s16 vel; } RiseMotion;
void func_8012BBDC(PosedActor *a, s32 b, s32 c) {
    s32 i;

    for (i = 0; i < 3; i++) {
        if (b == 0) {
            func_80051B04(a->parts[i], c, i);
            a->parts[i][0] = D_8013F1B8[i].x;
            a->parts[i][1] = D_8013F1B8[i].y;
            a->parts[i][2] = D_8013F1B8[i].z;
        } else {
            func_80051B04(a->parts[i], c, i + 3);
            a->parts[i][0] = D_8013F1D0[i].x;
            a->parts[i][1] = D_8013F1D0[i].y;
            a->parts[i][2] = D_8013F1D0[i].z;
        }
    }
    a->pose = b;
}

extern u8 D_8001B7B0[];
void D_8004C930();
void func_8012BCE8(u8 *a, s32 b) {
    u16 v;
    u8 *p;

    switch (a[5]) {
    case 0:
        if (a[0x29] == 1) {
            a[5]++;
            func_8012BBDC(a, 0, b);
            func_80077C40(a, D_8001B7B0, 0);
            D_800BF870.pad1[0x1A2] |= 1 << a[3];
            func_8004ED94(0x5B, 0x41);
        }
        break;
    case 1:
        if (a[0x29] == 2) {
            F16(a, 0x50) = 0;
            a[5]++;
            func_8003116C(8, a + 0x2C, -0x20);
        }
        break;
    case 2:
        v = (F16(a, 0x50) + 0x100) & 0xFFF;
        F16(a, 0x50) = v;
        if (v == 0) {
            F16(a, 0xBA) = 0x1000;
            a[5]++;
            break;
        }
        if (v == 0xC00) {
            p = func_80072DDC(a, 0, 5, 4);
            if (p != NULL) {
                M2C_FIELD(p, void **, 0x1C) = D_8004C930;
                F16(p, 0x2E) = F16(a, 0x2E);
                F16(p, 0x32) = F16(a, 0x32) - 0x78;
                F16(p, 0x36) = F16(a, 0x36);
                p[3] = 0xC;
            }
            M2C_FIELD(a, u8 **, 0x10) = p;
        }
        F16(a, 0xBA) += (func_80083E80(F16(a, 0x50)) << 8) >> 12;
        break;
    case 3:
        if (M2C_FIELD(a, u8 **, 0x10)[4] == 3) {
            D_1F800137 = 0;
            a[5]++;
        }
        break;
    case 4:
        if (a[0x29] == 1) {
            F16(a, 0x52) = 0;
            F16(a, 0x44) = 0x200;
            a[5]++;
        }
        break;
    case 5:
        F16(a, 0x52) = (F16(a, 0x52) + 0x200) & 0xFFF;
        F16(a, 0x58) = (func_80083E80(F16(a, 0x52)) * F16(a, 0x44)) >> 12;
        if (F16(a, 0x52) == 0) {
            a[5]++;
            F16(a, 0x44) -= 0x80;
            func_8003116C(8, a + 0x2C, -0x20);
        }
        break;
    case 6:
        F16(a, 0x52) = (F16(a, 0x52) + 0x200) & 0xFFF;
        F16(a, 0x58) = (func_80083E80(F16(a, 0x52)) * F16(a, 0x44)) >> 12;
        if (F16(a, 0x52) == 0) {
            a[5]++;
        }
        break;
    case 7:
        if (a[0x29] == 2) {
            D_1F800137 = 0;
            a[5] = 4;
        }
        break;
    }
}

extern u8 D_8013F1B8_9a3d[];
void func_8012BFA8(u8 *a)
{
    s32 s = a[4];
    u8 *g;

    switch (s) {
    case 0:
        g = D_800ECF58;
        if (func_800519E0(a, 3, *(s32 *)(g + 0x90), D_8013F1B8_9a3d) == 0) {
            *(s32 *)(a + 0x3C) = *(s32 *)(g + 0x94);
            {
                u8 *st = (u8 *)&D_800BF870;
                if (st[3] != 0) {
                    a[4] = 3;
                    break;
                }
                if ((st[0x1A3] >> a[3]) & 1) {
                    a[0x5E] = 0;
                    func_80077C40(a, D_8001B7B0, 0);
                } else {
                    func_8012BBDC(a, 1, 0x24);
                    func_80077C40(a, D_8001B7B0, 1);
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
        if (func_8007778C(a) != 0) {
            func_80076D68(a);
            switch (a[6]) {
            case 2:
                a[0] = s;
                a[6] = 0;
                D_800BF809 = 0;
            case 0:
                if (a[0x2B] == 3) {
                    *(s16 *)(a + 0x40) = 0x1E;
                    a[6]++;
                    if (a[0x5E] == 0) {
                        func_8004ED94(0x62, 0x41);
                    } else {
                        func_8004ED94(0x61, 0x41);
                    }
                    D_800BF809 = 1;
                }
                break;
            case 1:
                if (--*(s16 *)(a + 0x40) == 0) {
                    a[0] = 2;
                    a[6]++;
                }
                break;
            }
            func_8012BCE8(a, 0x24);
            func_800518FC(a);
        }
        a[0x29] = 0;
        a[0x2B] = 0;
        break;
    case 2:
        break;
    case 3:
        func_8007A624(a);
        break;
    }
}

extern u8 D_800BF924;
extern s16 D_800E7FEE;
extern u8 D_800ED058[];
void func_8012C1F8(u8 *a)
{
    s16 n;

    switch (a[4]) {
    case 0:
        if (D_800BF924 == 0xFF && func_80051B70(a, 0xC, 0xD) == 0) {
            *(s16 *)(a + 0x80) = 0x64;
            *(s16 *)(a + 0x82) = 0xC8;
            *(s16 *)(a + 0x84) = 0xC8;
            *(s16 *)(a + 0x86) = 0x148;
            a[8] = 0;
            a[0] = 1;
            a[0x2B] = 0;
            *(s16 *)(a + 0x54) = 0;
            *(s16 *)(a + 0x56) = -0x400;
            *(s16 *)(a + 0x58) = 0;
            a[4]++;
            func_800517F8(a);
        }
        break;
    case 1:
        switch (a[5]) {
        case 0:
            break;
        case 1:
            n = (D_800BF87D - D_800E7FEE) * 16;
            *(s16 *)(a + 0x40) = n;
            if (n < 0x3C) {
                *(s16 *)(a + 0x40) = 0x3C - n;
                a[5]++;
            } else {
                a[5] += 2;
            }
            *(s16 *)(a + 0x42) = 0x10;
            break;
        case 2:
            if (--*(s16 *)(a + 0x40) == 0) {
                a[5]++;
            }
            D_800ED058[9] |= 2;
            break;
        case 3:
            if (func_80049E54(a, 1) != 0) {
                if (--*(s16 *)(a + 0x42) == 0 || D_800E7FEE == D_800BF87D) {
                    a[5]++;
                }
                a[7] = 0;
            }
            D_800ED058[9] |= 2;
            break;
        case 4:
            D_800ED058[9] &= 0xFD;
            a[5] = 0;
            break;
        }
        func_8007778C(a);
        a[0x2B] = 0;
        break;
    case 2:
        break;
    case 3:
        func_8007A624(a);
        break;
    }
}

s32 func_8012C44C(u8 *a) {
    u8 *e = D_800E7E80;
    switch (a[6]) {
    case 0:
        if (D_800BF871 != 6) return 1;
        a[6] = 1;
        *(s16 *)(a + 0x40) = 8;
        *(s16 *)(a + 0x32) += 0x190;
        *(s16 *)(e + 0x2E) = 0x2B7A;
        *(s16 *)(e + 0x32) = *(u16 *)(a + 0x32) - *(u16 *)(e + 0x84);
        *(s16 *)(e + 0x36) = 0x4DC0;
        D_800E7E80[0] = 2;
        break;
    case 1:
        if (--*(s16 *)(a + 0x40) == -1) {
            *(s16 *)(a + 0x40) = 0x28;
            a[6]++;
        }
        break;
    case 2:
        *(s16 *)(a + 0x32) -= 0xA;
        *(s16 *)(e + 0x32) -= 0xA;
        if (--*(s16 *)(a + 0x40) == 0) {
            a[6]++;
        }
        break;
    case 3:
        e[4] = 4;
        e[5] = 0x24;
        e[6] = 4;
        e[7] = 0;
        D_1F800137 = 0;
        D_800E7E80[0] |= 1;
        a[0x29] = 0;
        D_800BF871 = 5;
        func_80074590(0x31, -0x10, -0x28);
        return 1;
    }
    if (a[6] != 0 && *(u16 *)D_1F80017C % 10 == 0) {
        func_80074590(0x27, -0x10, -0x28);
    }
    return 0;
}

s32 func_8012C628(u8 *a) {
    u8 *e = D_800E7E80;
    switch (a[6]) {
    case 0:
        if (e[0x2A] != 0xA) break;
        if (H(e,0x36) <= 0x4DC0) break;
        H(e,0x2E) = 0x2B7A;
        H(e,0x36) = 0x4DC0;
        if (e[0x29] == 0) break;
        if (e[0x17B] != 0) break;
        {
        s8 *g = D_800BF808_c1f7;
        if (g[5] != 0) break;
        if (((u8 *)g)[0x31] != 0) break;
        }
        D_1F800137 = 2;
        H(a,0x40) = 0xF;
        a[6]++;
        func_80054D14(e, 2, 6);
        e[4] = 4;
        e[5] = 0x21;
        e[6] = 0;
        D_800E7E80[0] = 2;
        H(e,0x56) = 0x281;
        break;
    case 1:
        H(a,0x32) += 0xA;
        H(e,0x32) += 0xA;
        if (--H(a,0x40) == -1) {
            a[6]++;
        }
        break;
    case 2:
        D_1F800236 = 4;
        {
        s8 *g = D_800BF808_c1f7;
        g[0x31] = 1;
        g[7] = 2;
        H(g,0x32) = 0x600;
        }
        a[6]++;
        break;
    case 3:
        H(a,0x32) += 0xA;
        H(e,0x32) += 0xA;
        break;
    }
    if (a[6] != 0 && (u16)(D_1F80017C_0fe7 % 10) == 0) {
        func_80074590(0x27, -0x10, -0x28);
    }
}

void func_8012C858(u8 *a)
{
    switch (a[4]) {
    case 0:
        switch (a[5]) {
        case 0:
            if (func_80051B70(a, 0xC, 0x2B) != 0) {
                break;
            }
            a[0xD] |= 4;
            (*(u8 **)(a + 0xC0))[0x3F] = 0x60;
            *(s16 *)(a + 0x54) = 0;
            *(s16 *)(a + 0x56) = -0x177;
            *(s16 *)(a + 0x58) = 0;
            a[5]++;
            break;
        case 1:
            if (func_8012C44C(a)) {
                a[4] = 1;
                a[5] = 0;
                a[6] = 0;
            }
            goto common;
        }
        break;
    case 1:
        func_8012C628(a);
    common:
        func_8007778C(a);
        func_800517F8(a);
        break;
    case 2:
        break;
    case 3:
        func_8007A624(a);
        break;
    }
}

void f_UpdateKujaraWashingTargetOscillation(u8 *a)
{
    switch (a[6]) {
    case 0:
        if (a[0x47] == 1) {
            W(a, 0x30) -= H(a, 0x4A) << 8;
            if (++H(a, 0x42) >= H(a, 0x64)) {
                s32 f = 0;

                a[0x47] = 0;
                H(a, 0x42) = 0;
                if ((u32)(a[3] - 1) < 2) {
                    f = D_800BF9CA & 1;
                }
                if (f) {
                    a[6]++;
                }
            }
        } else {
            W(a, 0x30) += H(a, 0x4A) << 8;
            if (++H(a, 0x42) >= H(a, 0x64)) {
                a[0x47] = 1;
                H(a, 0x42) = 0;
            }
        }
        break;
    case 1:
        a[6] = 0;
        break;
    }
}

extern s32 D_800BF9C8;
extern u32 D_800BF858_4bb0;
extern u16 D_8013F218[][2];
extern s16 D_8013F208[];
extern s16 D_8013F210[];
static inline s32 anim_vis(u8 *a) {
    s32 r = 0;
    s32 t = a[3];
    if (t == 2) {
        r = 1;
    } else if (t == 3) {
        if (D_800BF9C9 & 4) r = 1;
    } else if (t == 5) {
        if ((D_800BF9C8 & 0xC00) == 0xC00) r = 1;
    }
    return r && D_800BF80F == 0;
}
void f_UpdateKujaraWashingTargetAnimation(u8 *a) {
    s32 n;
    s32 r;

    if (a[3] < 2 || a[3] == 4) return;
    n = D_800BF9CA;
    if (n >= 6) n = 5;
    switch (a[7]) {
    case 0:
        if (D_800BF858_4bb0 < 0x5A) {
            a[7] = 5;
            break;
        }
        if (--H(a, 0x40) == 0) {
            H(a, 0x66) = 4;
            H(a, 0xE) = 0;
            a[7]++;
            if (anim_vis(a)) func_80074590(0x87, 0, 0);
        }
        break;
    case 1:
        if (--H(a, 0x66) == 0) {
            func_80051B04(W(a, 0xC8), 0xC, D_8013F208[H(a, 0xE)]);
            if (++H(a, 0xE) == 3) {
                H(a, 0xE) = 0;
                a[7]++;
                H(a, 0x40) = D_8013F218[n][1] * U(a, 0x64);
                a[0x5E] = 0;
            } else {
                H(a, 0x66) = 4;
            }
        }
        break;
    case 2:
        if (--H(a, 0x40) == 0 || D_800BF858_4bb0 < 0x5A) {
            H(a, 0x66) = 4;
            a[7]++;
            if (anim_vis(a)) func_80074590(0x86, 0, 0);
        }
        break;
    case 3:
        if (--H(a, 0x66) == 0) {
            func_80051B04(W(a, 0xC8), 0xC, D_8013F210[H(a, 0xE)]);
            H(a, 0xE)++;
            if (H(a, 0xE) == 3) {
                H(a, 0xE) = 0;
                H(a, 0x40) = D_8013F218[n][0] * U(a, 0x64);
                r = 0;
                if ((u32)(a[3] - 1) < 2) r = D_800BF9CA & 1;
                if (r == 0) goto c5;
                a[7]++;
            } else if (H(a, 0xE) == 1) {
                a[0x5E] = 1;
                H(a, 0x66) = 4;
            } else {
                H(a, 0x66) = 4;
            }
        }
        break;
    case 4:
    c5:
        a[7] = 0;
        break;
    case 5:
        break;
    }
}

void f_RunKujaraWashingTargetCompletionSequence(u8 *a) {
    s16 pos[6];
    u8 *g;

    switch (a[6]) {
    case 0:
        H(a, 0x50) = 0;
        a[6]++;
    case 1:
        H(a, 0x50) = (UH(a, 0x50) + 0x80) & 0xFFF;
        H(a, 0xBA) = (func_80083F50(H(a, 0x50)) >> 2) + 0x1000;
        if (H(a, 0x50) == 0xC00) {
            H(a, 0x40) = 8;
            H(a, 0x42) = 0;
            a[6]++;
            func_80074590(0x85, 0, 0);
            H(*(u8 **)(a + 0x10), 0x6E) = H(a, 0x2E);
            H(*(u8 **)(a + 0x10), 0x70) = H(a, 0x32) - 0xC8;
            H(*(u8 **)(a + 0x10), 0x72) = H(a, 0x36);
        }
        break;
    case 2:
        if (--H(a, 0x40) == 0) {
            H(a, 0x40) = 8;
            a[6]++;
            pos[1] = H(*(u8 **)(a + 0xC8), 0x2C);
            pos[3] = H(*(u8 **)(a + 0xC8), 0x30);
            pos[5] = H(*(u8 **)(a + 0xC8), 0x34);
            func_8003116C(0x60C, pos, -0x32);
            func_80074590(0x85, 0, 0);
        }
        H(a, 0xBA) -= 0x80;
        break;
    case 3:
        if (--H(a, 0x40) == 0) {
            if (++H(a, 0x42) >= 2) {
                H(a, 0x40) = 0x10;
                g = (u8 *)&D_800BF870;
                a[6]++;
                g[0x159] |= 1 << a[3];
            } else if (H(a, 0x42) == 1) {
                H(a, 0x40) = 8;
                a[6]--;
            }
            pos[1] = H(*(u8 **)(a + 0xC8), 0x2C);
            pos[3] = H(*(u8 **)(a + 0xC8), 0x30);
            pos[5] = H(*(u8 **)(a + 0xC8), 0x34);
            func_8003116C(0x60C, pos, -0x32);
        }
        H(a, 0xBA) += 0x80;
        break;
    case 4:
        if (--H(a, 0x40) == 0) {
            a[6]++;
        }
        H(a, 0x32) += 0x28;
        break;
    case 5:
        break;
    }
}

void f_UpdateKujaraWashingTargetBehavior(u8 *a) {
    s32 one = 1;
    s32 st = a[5];
    s32 n = D_800BF9CA;
    s32 t;
    switch (st) {
    case 0:
        a[5] = one;
        if (n != 0) {
            if (a[3] < 2 || a[3] == 3) {
                { s32 x = (n + 3) << 8; H(a, 0x4A) = (((n + 3) << 9) + x) >> 1; }
                H(a, 0x62) = 0x168;
            } else {
                H(a, 0x4A) = (n + 3) << 9;
                H(a, 0x62) = 0x1E0;
            }
            H(a, 0x64) = (H(a, 0x62) << 8) / H(a, 0x4A);
            H(a, 0x42) = 0;
            H(a, 0xE) = 0;
            a[0x47] = 1;
            if (n >= 6) {
                n = 5;
            }
            H(a, 0x40) = D_8013F218[n][0] * U(a, 0x64);
        }
        a[0x5E] = 1;
        func_80051B04(W(a, 0xC8), 0xC, 6);
        break;
    case 1:
        if (a[0x2B] != 0) {
            a[5] = 2;
            a[0] = 2;
            a[6] = 0;
            a[7] = 0;
            D_800BF854 = a[3];
            func_80074590(0x85, 0, 0);
        } else if (n != 0) {
            f_UpdateKujaraWashingTargetOscillation(a);
            f_UpdateKujaraWashingTargetAnimation(a);
        }
        break;
    case 2:
        f_RunKujaraWashingTargetCompletionSequence(a);
        switch (a[7]) {
        case 0:
            a[7] = one;
            H(a, 0x40) = st;
            a[0x5E] = 0;
            break;
        case 1:
            if (--H(a, 0x40) == 0) {
                func_80051B04(W(a, 0xC8), 0xC, D_8013F208[H(a, 0xE)]);
                if (++H(a, 0xE) == 3) {
                    H(a, 0xE) = 0;
                    a[7]++;
                } else {
                    H(a, 0x40) = st;
                }
            }
            break;
        case 2:
            break;
        }
        break;
    }
}

extern G5 D_8013F1E8[];
void f_UpdateKujaraWashingTargetActor(u8 *a) {
    s32 i;
    u8 *q;
    s32 st = a[4];

    switch (st) {
    case 0:
        if (D_800ED098 < 3) {
            a[4] = 3;
            break;
        }
        a[8] = 3;
        a[9] = 3;
        a[0xD] = 4;
        H(a, 0xB8) = 0x1000;
        H(a, 0xBA) = 0x1000;
        H(a, 0xBC) = 0x1000;
        a[0xB] = 0;
        a[4]++;
        for (i = st; i < a[8]; i++) {
            q = (u8 *)func_8007AAE8();
            PART(a, i) = q;
            H(q, 6) = D_8013F1E8[i].v0;
            H(PART(a, i), 0) = D_8013F1E8[i].v1;
            H(PART(a, i), 2) = D_8013F1E8[i].v2;
            H(PART(a, i), 4) = D_8013F1E8[i].v3;
            H(PART(a, i), 8) = 0;
            H(PART(a, i), 0xA) = 0;
            H(PART(a, i), 0xC) = 0;
            H(PART(a, i), 0x38) = 0x1000;
            H(PART(a, i), 0x3A) = 0x1000;
            H(PART(a, i), 0x3C) = 0x1000;
            func_80051B04(PART(a, i), 0xC, D_8013F1E8[i].v4);
            PART(a, i)[0x3F] = 0x18;
        }
        H(a, 0x80) = 0x20;
        H(a, 0x82) = 0x40;
        H(a, 0x84) = 0x78;
        H(a, 0x86) = 0xF0;
        a[0x2B] = 0;
        if (!(D_800BF9C3 & 0x80)) {
            H(a, 0x60) = 0;
            U(a, 0x32) += 0x280;
        } else {
            a[0] = 1;
            H(a, 0x60) = 1;
            H(a, 0x62) = 0;
            H(a, 0x64) = 0;
        }
        break;
    case 1:
        if (D_800BF858 == 0) {
            a[0] = 2;
        }
        if (H(a, 0x60) != 0 && H(a, 0x60) == st) {
            f_UpdateKujaraWashingTargetBehavior(a);
        }
        a[1] = 1;
        func_80077EBC(a);
        func_80051844(a);
        a[0x2B] = 0;
        break;
    case 2:
        break;
    case 3:
        func_8007A624(a);
        break;
    }
}

void func_8012D5B8(u8 *a)
{
    switch (a[7]) {
    case 2:
        break;
    case 0:
        a[7] = 1;
        H(a, 0x40) = 2;
        a[0x5E] = 0;
        break;
    case 1:
        H(a, 0x40)--;
        if (H(a, 0x40) != 0) {
            break;
        }
        func_80051B04(*(u8 **)(a + 0xC8), 0xC, D_8013F208[H(a, 0xE)]);
        H(a, 0xE)++;
        if (H(a, 0xE) == 3) {
            H(a, 0xE) = 0;
            a[7]++;
        } else {
            H(a, 0x40) = 2;
        }
        break;
    }
}

#define FW(p, o) (*(s32 *)((p) + (o)))
extern u8 D_8013F81C[];
extern u16 D_8013F230[];
extern u16 D_1F8001A0_a[] __asm__("D_1F8001A0");
void func_8013A5F0(u8 *a);
u8 *func_801339A4(void *parent);
s32 func_8012DFA0(u8 *a);
void func_8012DE08(u8 *a);
void func_8012D908(u8 *arg);
void func_8012DBA0(u8 *a);
void func_8012DD44(u8 *a);
void func_8012DE94(u8 *a);
void func_8012DF18(u8 *p);
void func_8012DF8C(void *arg0);
static inline void d67c_set(u8 *q, s16 t, u16 z)
{
    FS(q, 0x4C) = 0;
    FS(q, 0x48) = 0;
    FS(q, 0x52) = 0;
    FS(q, 0x66) = t;
    FS(q, 0x64) = z;
    FS(q, 0x74) = -1;
    FS(q, 0x76) = -1;
    FS(q, 0x68) = t;
    FS(q, 0x62) = FU(q, 0x32) - FU(q, 0x66);
    func_801339A4(q);
}
void func_8012D67C(u8 *a)
{
    switch (a[4]) {
    case 0:
        a[4] = 1;
        FW(a, 0x3C) = D_800ECF80;
        if (D_800BF873 != 0) {
            a[0x5E] = 0;
            func_80077B38(a, D_80140E40_ebd8, 0xC);
            a[0xB] = 0x10;
            FS(a, 0x84) = 0x28;
            a[0xD] = 0;
            FS(a, 0x86) = 0x50;
        } else {
            a[0x5E] = 1;
            func_80077B38(a, D_80140E40_ebd8, 8);
            a[0xB] = 0x15;
            FS(a, 0x84) = 0x64;
            FS(a, 0x86) = 0x8C;
            FW(a, 0x78) = (s32)D_8013F81C;
            a[0xD] = 1;
            FW(a, 0x7C) = (s32)func_8013A5F0;
        }
        FS(a, 0x80) = 0x28;
        FS(a, 0x82) = 0x50;
        a[8] = 0xF0;
        FS(a, 0x5C) = 0;
        a[0x47] = 0;
        FS(a, 0x5A) = 0;
        a[0] = 1;
        a[0x29] = 0;
        a[0x2B] = 0;
        func_80048750(a);
        FS(a, 0x56) = D_1F8001A0_a[0];
        FS(a, 0x60) = FU(a, 0x2E);
        d67c_set(a, D_8013F230[a[3]], FU(a, 0x36));
        break;
    case 1:
        if (func_8012DFA0(a) != 0) {
            func_8007778C(a);
            func_80077B5C(a);
        }
        if (D_800BF873 == 0) {
            func_8012DE08(a);
            func_8012D908(a);
            func_8012DBA0(a);
            func_8012DD44(a);
            a[0x2B] = 0;
        }
        break;
    case 2:
        func_8007778C(a);
        switch (a[5]) {
        case 4:
            func_8012DE94(a);
            break;
        case 5:
            func_8012DF18(a);
            break;
        case 0:
        case 6:
            func_8012DF8C(a);
            break;
        case 1:
        case 2:
        case 3:
            break;
        }
        func_80077B5C(a);
        break;
    case 3:
        func_8007A624(a);
        break;
    }
}

#define STEP() H(a, 0x58) += H(a, 0x4C); H(a, 0x4C) += H(a, 0x52)
#define SWAP(st) \
        H(a, 0x74) = st; \
        H(a, 0x4C) = H(a, 0x48); \
        H(a, 0x48) = -H(a, 0x48); \
        H(a, 0x52) = -H(a, 0x52); \
        H(a, 0x48) -= H(a, 0x52);
void func_8012D908(u8 *arg)
{
    u8 *a = arg;
    s32 c1;
    s32 c2;
    s16 v;
    s16 d;
    s32 w;
    s32 n;
    s32 m;
    s32 h;
    s32 t;

    switch (H(a, 0x74)) {
    case 0:
        c1 = func_80077768(a[0x2B] << 4, H(a, 0x56), 0) != 0;
        h = H(a, 0x58);
        c2 = h >= 0;
        if (H(a, 0x58) >= 0) v = H(a, 0x58); else v = -H(a, 0x58);
        if (c1 != c2) {
            v += 0x9C;
        } else {
            v = 0x9C - v;
            if (v < 0) {
                v = 0;
            }
        }
        d = v >> 3;
        if (func_80077768(a[0x2B] << 4, H(a, 0x56), 0) != 0) {
            H(a, 0x48) = -0x18;
            H(a, 0x4C) = d;
            H(a, 0x52) = -2;
            if (c1 != c2) {
                H(a, 0x74) = 3;
            } else {
                H(a, 0x74) = 1;
            }
        } else {
            H(a, 0x4C) = -d;
            H(a, 0x48) = 0x18;
            H(a, 0x52) = 2;
            if (c1 != c2) {
                H(a, 0x74) = 4;
            } else {
                H(a, 0x74) = 2;
            }
        }
        if (a[0x29] != 0) {
            H(a, 0x52) <<= 1;
        }
        break;
    case 3:
        STEP();
        if (H(a, 0x58) >= 0) {
            H(a, 0x74) = 1;
        }
        break;
    case 1:
        STEP();
        if (H(a, 0x58) <= 0) {
            SWAP(2)
        }
        break;
    case 4:
        STEP();
        if (H(a, 0x58) <= 0) {
            H(a, 0x74) = 2;
        }
        break;
    case 2:
        STEP();
        if (H(a, 0x58) >= 0) {
            SWAP(1)
        }
        break;
    }
    if (H(a, 0x74) > 0 && H(a, 0x48) * H(a, 0x52) <= 0) {
        H(a, 0x58) = 0;
        H(a, 0x4C) = 0;
        H(a, 0x48) = 0;
        H(a, 0x52) = 0;
        H(a, 0x74) = -1;
    }
}

#define H_d43e(o) (*(s16 *)(a + (o)))
void func_8012DBA0(u8 *a)
{
    switch (H_d43e(0x76)) {
    case 0:
    case 4:
        H_d43e(0x4A) = 8;
        H_d43e(0x4E) = -8;
        H_d43e(0x50) = -2;
        if (H_d43e(0x76) == 0) {
            H_d43e(0x76) = 1;
            H_d43e(0x6A) = H_d43e(0x66) + 30;
        } else {
            H_d43e(0x76) = 2;
            H_d43e(0x6A) = H_d43e(0x66);
        }
        break;
    case 1:
        H_d43e(0x68) += H_d43e(0x4A);
        if (H_d43e(0x68) >= H_d43e(0x6A)) {
            H_d43e(0x76)++;
        }
        break;
    case 2:
        H_d43e(0x68) += H_d43e(0x4A);
        H_d43e(0x4A) += H_d43e(0x50);
        if (H_d43e(0x68) <= H_d43e(0x6A)) {
            H_d43e(0x76) = 3;
            H_d43e(0x4A) = H_d43e(0x4E);
            H_d43e(0x4E) = -H_d43e(0x4E);
            H_d43e(0x50) = -H_d43e(0x50);
            H_d43e(0x4E) -= H_d43e(0x50);
        }
        break;
    case 3:
        H_d43e(0x68) += H_d43e(0x4A);
        H_d43e(0x4A) += H_d43e(0x50);
        if (H_d43e(0x68) >= H_d43e(0x6A)) {
            H_d43e(0x76) = 2;
            H_d43e(0x4A) = H_d43e(0x4E);
            H_d43e(0x4E) = -H_d43e(0x4E);
            H_d43e(0x50) = -H_d43e(0x50);
            H_d43e(0x4E) -= H_d43e(0x50);
        }
        break;
    }
    if (H_d43e(0x76) > 0 && H_d43e(0x4E) * H_d43e(0x50) <= 0) {
        H_d43e(0x4A) = 0;
        H_d43e(0x4E) = 0;
        H_d43e(0x50) = 0;
        H_d43e(0x76) = -1;
        H_d43e(0x68) = H_d43e(0x6A);
    }
}

void func_8012DD44(u8 *a)
{
    s32 ang = H(a, 0x58);
    s32 c = func_80083E80(ang);
    s32 d = func_80083F50(ang);
    s16 k;

    H(a, 0x32) = U(a, 0x62) + ((d * H(a, 0x68)) >> 12);
    k = (-c * H(a, 0x68)) >> 12;
    H(a, 0x36) = U(a, 0x64) + ((-func_80083E80(H(a, 0x56)) * k) >> 12);
    H(a, 0x2E) = U(a, 0x60) + ((-func_80083F50(H(a, 0x56)) * k) >> 12);
}

void func_8012DE08(u8 *a)
{
    switch (a[6]) {
    case 0:
        if (a[0x29] != 0) {
            a[8] = 0;
            *(s16 *)(a + 0x74) = 0;
            *(s16 *)(a + 0x76) = 0;
            a[6]++;
        } else if (a[0x2B] != 0) {
            *(s16 *)(a + 0x74) = 0;
        }
        break;
    case 1:
        if (a[0x29] == 0) {
            a[8] = 0xF0;
            *(s16 *)(a + 0x76) = 4;
            a[6] = 0;
        }
        break;
    }
}

void func_80133878();
void func_8012DE94(u8 *a)
{
    if (a[0x5E] == 1) {
        a[0x5E] = 0;
        *(s32 *)(a + 0x3C) = D_800ECF80;
        func_80077B38(a, D_80140E40_ebd8, 12);
        func_8003116C(0x24, a + 0x2C, -10);
        *(s16 *)(a + 0x84) = 0x28;
        a[0xD] = 0;
        *(s16 *)(a + 0x86) = 0x50;
    }
    a[0] = 1;
    a[4] = 1;
    a[5] = 0;
}

void func_8012DF18(u8 *p)
{
    p[0] = 1;
    p[4] = 1;
    p[5] = 0;
    if (p[0x5E] == 0) {
        p[0x5E] = 1;
        *(s32 *)(p + 0x3C) = D_800ECF80;
        func_80077B38(p, D_80140E40_ebd8, 8);
        *(s16 *)(p + 0x84) = 100;
        p[0xD] = 1;
        *(s16 *)(p + 0x86) = 0x8C;
    }
}

void func_8012DF8C(void *arg0) {
    M2C_FIELD(arg0, s8 *, 0) = 1;
    M2C_FIELD(arg0, s8 *, 4) = 1;
    M2C_FIELD(arg0, s8 *, 5) = 0;
}

s32 func_8012DFA0(u8 *a)
{
    if (D_1F800207_9c67 >= 10) {
        goto ret0;
    }
    switch (D_1F800207_9c67) {
    case 8:
        if (a[0x2A] < 6) {
            goto ret0;
        }
        break;
    case 4:
    case 5:
    case 7:
    ret0:
        return 0;
    case 6:
        if (a[0x2A] != 6) {
            return 0;
        }
        break;
    }
    return 1;
}

void func_8012E024(u8 *a) {
    switch (a[4]) {
    case 0:
        M2C_FIELD(a, s16 *, 0x80) = 290;
        M2C_FIELD(a, s16 *, 0x82) = 580;
        M2C_FIELD(a, s16 *, 0x84) = 300;
        a[4] = 1;
        a[0] = 1;
        M2C_FIELD(a, s16 *, 0x86) = 600;
        func_800517F8(a);
        break;
    case 1:
        func_8007778C(a);
        break;
    case 2:
        break;
    case 3:
        func_8007A624(a);
        break;
    }
}

extern u8 D_800BF8E7;
extern u8 D_800E7EEF;
void f_UpdateEvilIcePigPlateActor(u8 *a)
{
    s16 sp[8];

    switch (a[4]) {
    case 0:
        if (func_80051B70(a, 0xC, 0x5D) == 0) {
            *(s16 *)(a + 0x80) = 0x50;
            *(s16 *)(a + 0x82) = 0xA0;
            *(s16 *)(a + 0x84) = 0x140;
            *(s16 *)(a + 0x86) = 0x140;
            a[0] = 1;
            a[0x2B] = 0;
            a[0x29] = 0;
            *(s16 *)(a + 0x54) = 0;
            *(s16 *)(a + 0x56) = 0x800;
            *(s16 *)(a + 0x58) = 0;
            a[4]++;
        }
        break;
    case 1:
        if (a[0x29] != 0 && D_800BF8E7 == 0) {
            func_80040B48(0x33);
        }
        if (func_8007778C(a) != 0) {
            func_800517F8(a);
        }
        a[0x2B] = 0;
        a[0x29] = 0;
        break;
    case 2:
        switch (a[6]) {
        case 0:
            if (D_800E7EEF != 0x13) {
                a[0] = 1;
                a[4] = 1;
                a[5] = 0;
                a[6] = 0;
                a[0x29] = 0;
                if (func_8007778C(a) != 0) {
                    func_800517F8(a);
                }
            } else {
                a[6] = 1;
                func_80040C00(0x33);
                D_800BF870.pad1[0x1CC] |= 1 << a[3];
                func_8006E1C0(8, &D_800BF870);
                sp[1] = *(s16 *)(a + 0x2E);
                sp[3] = *(s16 *)(a + 0x32) - *(s16 *)(a + 0x84) / 2;
                sp[5] = *(s16 *)(a + 0x36);
                func_8006CBA8(sp);
                func_8003116C(0x37, sp, -0x20);
                func_80027144(*(s32 *)(*(u8 **)(a + 0xC0) + 0x40), sp, 0x700, 8);
                func_80074590(0xC, 0, 0);
                func_80027144(*(s32 *)(*(u8 **)(a + 0xC0) + 0x40), a + 0x2C, 0x700, 8);
                func_80074590(0xC, 0, 0);
            }
            break;
        case 1:
            if (D_800BF809 == 0) {
                a[4] = 3;
                func_8006E1E4();
            }
            break;
        }
        break;
    case 3:
        func_8007A624(a);
        break;
    }
}

typedef struct { s16 h[7]; } E8013F238;
extern E8013F238 D_8013F238[];
void func_8012E340(u8 *a, s32 i)
{
    u8 **slot;
    u8 *e = func_8007AAE8();

    slot = (u8 **)(a + i * 4);
    if ((slot[0x30] = e) != NULL) {
        E8013F238 *tb = D_8013F238; s16 *t = tb[i].h;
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
        func_80051B04(slot[0x30], 0x12, i);
        a[9] = i;
        a[8] = i;
        func_80074590(0x80, 0, 0);
    } else {
        a[4] = 3;
    }
}

typedef struct {
    u8 pad[0xC0];
    u8 *part[8];
} A4608;
extern s32 *D_800E7E74;
static inline u8 *f4608_part(u8 *a, s32 k)
{
    return ((A4608 *)a)->part[k];
}
void func_8012E454(u8 *a)
{
    u8 *t = D_800E7E80;
    s32 i;
    s32 k;
    s32 n;
    u8 *q;
    u8 *p;

    switch (a[4]) {
    case 0:
        if (H(t, 0x36) < 6441 || D_1F800137 != 0 || !(t[0x177] & 2) || (U(t, 0x17E) & 0x640)) {
            a[4] = 3;
            break;
        }
        a[4] = 1;
        a[0xB] = 0;
        a[0xD] = 0;
        func_8012E340(a, 0);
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
                func_8012E340(a, a[0x46]);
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
        if (H(t, 0x36) < 6441 || D_1F800137 != 0 || !(t[0x177] & 2) || (U(t, 0x17E) & 0x640)) {
            a[4] = 2;
            a[5] = 0;
        }
        goto tail;
    case 2:
        switch (a[5]) {
        case 0:
            func_80074590(0x2D, 0xB, -0x32);
            k = a[0x46] - 1;
            n = func_800270F8(W(f4608_part(a, k), 0x40));
            for (i = 0; i < 6; i++) {
                if (i >= n) {
                    break;
                }
                q = func_8007B26C();
                if (q != 0) {
                    q[1] = 1;
                    H(q, 0xC) = 0x800;
                    q[2] = i;
                    H(q, 0x1E) = U(f4608_part(a, k), 0x2C);
                    H(q, 0x22) = U(f4608_part(a, k), 0x30);
                    H(q, 0x26) = U(f4608_part(a, k), 0x34);
                    func_80027058(q, W(f4608_part(a, k), 0x40), i);
                }
            }
            D_800ED098++;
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
        func_80051844(a);
        a[1] = t[1];
        break;
    case 3:
        func_8007A624(a);
        break;
    }
}

typedef struct { u8 pad[0xC0]; u8 *parts[1]; } AP;
extern u8 D_8013F300[];
extern u16 *D_8013F2E0[];
void func_8012E918(u8 *a) {
    u16 *p;
    s32 i;
    AP *q;
    u8 *n;
    u8 *e;
    switch (a[4]) {
    case 0:
        a[8] = D_8013F300[a[3] * 2];
        if (D_800ED098 < a[8]) {
            a[4] = 3;
            break;
        }
        a[9] = a[8];
        a[4]++;
        a[0xD] = 0;
        a[0xB] = 0;
        p = D_8013F2E0[a[3]];
        for (i = 0; i < a[8]; i++) {
            q = (AP *)(a + i * 4);
            n = func_8007AAE8();
            q->parts[0] = n;
            U(n, 6) = *p++;
            U(q->parts[0], 0) = *p++;
            U(q->parts[0], 2) = *p++;
            U(q->parts[0], 4) = *p++;
            U(q->parts[0], 8) = *p++;
            U(q->parts[0], 0xA) = *p++;
            U(q->parts[0], 0xC) = *p++;
            func_80051B04(q->parts[0], 0xC, (s16)*p++);
        }
        a[0xBF] = 0;
        S_c10a(a, 0x54) = 0;
        S_c10a(a, 0x56) = 0;
        S_c10a(a, 0x58) = 0;
        switch (a[3]) {
        case 0:
            *(s32 *)(a + 0x60) = func_80074590(0x84, 0, 0);
            break;
        case 1:
        case 3:
        case 4:
        case 5:
        case 7:
            break;
        case 2:
            S_c10a(a, 0x56) = -0x177;
            break;
        case 6:
            a[0x46] = 1;
            a[0xBF] = 1;
            S_c10a(P(a, 0xC4), 0) = 0x3340 - S_c10a(a, 0x2E);
            S_c10a(P(a, 0xC4), 2) = -0x2FC0 - S_c10a(a, 0x32);
            S_c10a(P(a, 0xC4), 4) = 0x1900 - S_c10a(a, 0x36);
            func_80040C00(0x57);
            break;
        }
        break;
    case 1:
        if (a[3] == 6) {
            e = P(a, 0xC4);
            switch (a[5]) {
            case 0:
                a[5]++;
                U(e, 0xE) = U(e, 0xA);
                func_80072FE0(a);
                break;
            case 1:
                if (D_800BF818 == 2) {
                    S_c10a(a, 0x40) = 0;
                    a[5]++;
                }
                break;
            case 2:
                if (++S_c10a(a, 0x40) >= 0x19) {
                    if (func_80073194(a) != 0) {
                        a[5]++;
                    }
                }
                break;
            case 3:
                if (D_800BF818 == 3) {
                    a[5]++;
                }
                break;
            case 4:
                if (func_8007302C(a) != 0) {
                    a[5]++;
                }
                break;
            case 5:
                break;
            }
        }
        a[1] = 1;
        func_800517F8(a);
        break;
    case 2:
        break;
    case 3:
        if (a[3] == 0) {
            func_80074AF0(*(s32 *)(a + 0x60));
        }
        func_8007A624(a);
        break;
    }
}

typedef struct { u8 pad[0xC0]; u8 *parts[1]; } PartsOwner;
typedef struct { s16 v[4]; } PartInit;
typedef struct { s16 v[6]; } PartInit6;
extern PartInit6 D_8013F310[];
void func_8012ECA0(PartsOwner *a)
{
    s32 i;
    u8 *q;

    if (D_800ED098 < 5) {
        a->pad[4] = 3;
        return;
    }
    a->pad[8] = 5;
    a->pad[9] = 5;
    a->pad[0xD] = 0;
    a->pad[0xB] = 0;
    *(s16 *)(a->pad + 0x54) = 0;
    *(s16 *)(a->pad + 0x56) = 0;
    *(s16 *)(a->pad + 0x58) = 0;
    for (i = 0; i < a->pad[8]; i++) {
        q = func_8007AAE8();
        a->parts[i] = q;
        *(s16 *)(q + 6) = -1;
        *(s16 *)(a->parts[i] + 0) = D_8013F310[i].v[0];
        *(s16 *)(a->parts[i] + 2) = D_8013F310[i].v[1];
        *(s16 *)(a->parts[i] + 4) = D_8013F310[i].v[2];
        *(s16 *)(a->parts[i] + 8) = D_8013F310[i].v[3];
        *(s16 *)(a->parts[i] + 0xA) = D_8013F310[i].v[4];
        *(s16 *)(a->parts[i] + 0xC) = D_8013F310[i].v[5];
        func_80051B04(a->parts[i], 0xC, 0xE);
    }
    func_800517F8(a);
}

extern u8 D_800BF926;
void func_8012EDC8(u8 *a) {
    s32 i;
    u8 *p;
    s16 *q;

    switch (a[5]) {
    case 0:
        if (D_800BF926 != 0) {
            a[5] = 0x63;
        } else {
            a[5]++;
        }
        break;
    case 1:
        if (D_800BF9C0 & 0x80) {
            for (i = 0; i < a[8]; i++) {
                p = func_800310F4(0x615, 0);
                if (p != 0) {
                    p[3] = 0;
                    p[0x28] |= 0x80;
                    H(p, 0x50) = UH(W(a + i * 4, 0xC0), 0x2C);
                    q = (s16 *)(p + 0x50);
                    q[1] = UH(W(a + i * 4, 0xC0), 0x30) - 0x64;
                    q[2] = UH(W(a + i * 4, 0xC0), 0x34);
                    q[4] = 0x3D80;
                    q[5] = -0x1EE8;
                    q[6] = 0x2882;
                    func_80074590(0x38, 0xD, 0);
                }
            }
            a[5] = 0x63;
        }
        break;
    case 0x63:
        break;
    }
    func_800517F8(a);
    a[1] = 1;
}

typedef struct { s16 pad0, a, pad1, b, pad2, c; } V191;
extern u8 D_800E807E;
#define H(p,o) (*(s16 *)((u8 *)(p) + (o)))
void func_8012EF0C(u8 *a) {
    V191 v;
    u8 *p;
    switch (a[5]) {
    case 0:
        H(a,0x50) += 4;
        H(a,0x32) += H(a,0x50);
        if (H(a,0x32) >= -0x2F94) {
            H(a,0x32) = -0x2F94;
            H(a,0x40) = 0;
            D_800E807E = 1;
            func_80074590(0x32, -8, 0);
            func_800521F4(0, 0, 0xF0, 8);
            a[5]++;
        }
        break;
    case 1:
        H(a,0x58) = 0x20 - (func_8009A450() & 0x3F);
        if (++H(a,0x40) >= 8) {
            D_800E807E = 0;
            H(a,0x58) = 0;
            a[5]++;
            break;
        }
        v.a = (((0x40 - (func_8009A450() & 0x7F)) * func_80083F50(0xA81)) >> 12) + 0x32AA;
        v.b = (func_8009A450() & 0x3F) - 0x2FA8;
        v.c = (((0x40 - (func_8009A450() & 0x7F)) * -func_80083E80(0xA81)) >> 12) + 0x4650;
        p = (u8 *)func_8003116C(0, &v, -0x64);
        if (p != 0) {
            p[0x28] |= 0x80;
        }
        break;
    case 2:
        if (D_800BF816 == 0) {
            a[4] = 3;
        }
        break;
    }
    func_800518FC(a);
    a[1] = 1;
}

void func_8012F0F4(u8 *a) {
    s32 n;

    if (a[0x5E] == 0) {
        n = 0x2F;
    } else if (func_8009A450() & 1) {
        n = 0x2F;
    } else {
        n = 0x30;
    }
    if (func_80051B70(a, 0xC, n) == 0) {
        switch (a[0x5E]) {
        case 0:
            SH(0x32) = -0x334F;
            {
                s32 x = D_1F800160_3621;
                s32 z = D_1F800164_7d8c;
                SH(0x2E) = x - 0x3E;
                SH(0x36) = z + 0x52;
            }
            break;
        case 1:
            SH(0x2E) = 0x313F;
            SH(0x32) = (func_8009A450() & 0xFF) - 0x30D4;
            SH(0x36) = 0x40EE;
            SH(0x44) = 0x2000 - (func_8009A450() & 3) * 0x120;
            break;
        default:
            if (func_8009A450() & 1) {
                SH(0x2E) = 0x33B8;
                SH(0x32) = -0x319C;
                SH(0x36) = 0x415D;
            } else {
                SH(0x2E) = 0x3228;
                SH(0x32) = -0x3070;
                SH(0x36) = 0x41A0;
            }
            SH(0x32) += func_8009A450() & 0x7F;
            SH(0x44) = (func_8009A450() & 0x3FF) + 0x2000;
            break;
        }
        if (a[0x5E] != 0) {
            SH(0x48) = func_80083F50(0x281) >> 4;
            SH(0x4C) = -func_80083E80(0x281) >> 4;
            SH(0x4A) = -0x1800;
            SH(0x50) = 0x380;
        }
    }
}

void func_8012F280(u8 *a) {
    switch (a[5]) {
    case 0:
        SH(0x58) += 0x38;
        SH(0x32) += 0x28;
        if (SH(0x32) >= -0x3045) {
            SH(0x4A) = -0x2000;
            SH(0x50) = 0x380;
            SH(0x48) = func_80083F50(0x834);
            SH(0x4C) = -func_80083E80(0x834);
            SH(0x44) = 0x28;
            func_800521F4(0, 0, 0xC0, 4);
            a[5]++;
        }
        break;
    case 1:
    case 2:
        SH(0x58) -= 0xA8;
        SH(0x56) += 0x20;
        func_80041A1C(a, 1);
        SW(0x30) += SH(0x4A) << 8;
        SH(0x4A) += UH_1ff1(0x50);
        if (SH(0x4A) >= 0x2800) {
            SH(0x4A) = 0x2800;
        }
        if (SH(0x32) >= -0x2F3A) {
            SH(0x32) = -0x2F3A;
            SH(0x56) = 0;
            SH(0x58) = 0;
            SH(0x4A) = -0x1C00;
            a[5]++;
        }
        break;
    case 3:
        if (D_800BF816 == 0) {
            a[4] = 3;
        }
        break;
    }
}

void func_8012F404(u8 *a) {
    if (a[0x5E] == 1 && H(a, 0x44) >= 0 && H(a, 0x36) < 0x3F35) {
        H(a, 0x44) = -H(a, 0x44);
    }
    switch (a[5]) {
    case 0:
    case 1:
    case 2:
        UH(a, 0x58) -= 0xA8;
        UH(a, 0x56) += 0x20;
        func_80041A1C(a, 1);
        W(a, 0x30) += H(a, 0x4A) << 8;
        UH(a, 0x4A) += UH(a, 0x50);
        if (H(a, 0x4A) >= 0x2800) {
            H(a, 0x4A) = 0x2800;
        }
        if (H(a, 0x32) >= -0x2F3A) {
            H(a, 0x32) = -0x2F3A;
            a[5]++;
            H(a, 0x56) = 0;
            H(a, 0x58) = 0;
            H(a, 0x44) = H(a, 0x44) >> 1;
            H(a, 0x4A) = a[5] * 200 - 0x1C00;
        }
        break;
    case 3:
        a[4] = 3;
        break;
    }
}

typedef struct { s16 x, y, z; } V8012F548;
typedef struct { u8 pad[0xC0]; u8 *parts[13]; } A8012F548;
extern V8012F548 D_8013F354[];
extern V8012F548 D_8013F36C[];
extern V8012F548 D_8013F38C[];
extern s16 D_8013F384[];
u8 *func_8007AAE8();
#define PT(a, i) (((A8012F548 *)(a))->parts[i])
void f_InitializeSummitPhamAssemblyParts(u8 *a)
{
    s32 i;

    if (D_800ED098 < 0xD) {
        a[4] = 3;
        return;
    }
    a[8] = 0xD;
    a[9] = 0xD;
    a[0xD] = 0;
    a[0xB] = 0;
    H(a, 0x54) = 0;
    H(a, 0x56) = -0x177;
    H(a, 0x58) = 0;
    for (i = 0; i < 0xD; i++) {
        PT(a, i) = func_8007AAE8();
        H(PT(a, i), 6) = -1;
        H(PT(a, i), 8) = 0;
        H(PT(a, i), 0xA) = 0;
        H(PT(a, i), 0xC) = 0;
    }
    for (i = 0; i < 4; i++) {
        H(PT(a, i), 0) = D_8013F354[i].x;
        H(PT(a, i), 2) = D_8013F354[i].y;
        H(PT(a, i), 4) = D_8013F354[i].z;
        func_80051B04(PT(a, i), 0xC, 0x1C);
        H(PT(a, i + 4), 0) = D_8013F36C[i].x;
        if (3 - i < (D_800BF9C4 >> 4) + 2) {
            H(PT(a, i + 4), 2) = D_8013F36C[i].y;
        } else {
            H(PT(a, i + 4), 2) = 0x38;
        }
        H(PT(a, i + 4), 4) = D_8013F36C[i].z;
        func_80051B04(PT(a, i + 4), 0xC, 0x16);
        H(PT(a, i + 8), 0) = D_8013F38C[i].x;
        H(PT(a, i + 8), 2) = D_8013F38C[i].y;
        H(PT(a, i + 8), 4) = D_8013F38C[i].z;
        H(PT(a, i + 8), 0xC) = 0x1000;
        func_80051B04(PT(a, i + 8), 0xC, D_8013F384[i]);
    }
    H(PT(a, 12), 0) = -0x280;
    H(PT(a, 12), 2) = -0x3E0;
    H(PT(a, 12), 4) = 0x60;
    func_80051B04(PT(a, 12), 0xC, 0x1B);
    H(a, 0x7E) = 0;
}

void f_UpdateSummitPhamAssemblyAmbientEffects(u8 *a)
{
    u8 *e;
    s16 unused[8];

    UH(a, 0x7C) += func_8009A450() & 0x7FF;
    H(PP(a, 0xF0), 8) = (func_80083E80(H(a, 0x7C)) * H(a, 0x7A)) >> 12;
    H(a, 0x2E) = func_80070698(8) + 0x3080;
    H(a, 0x32) = func_80070698(8) - 0x2F40;
    H(a, 0x36) = func_80070698(8) + 0x4580;
    if (D_800BF9C6 < 0x12 && !(D_1F80017C_0fe7 & H(a, 0x7E))) {
        e = func_800310F4(0x601, -0x14);
        if (e != 0) {
            e[0x28] |= 0x80;
        }
        e = func_800310F4(0x609, -0x14);
        if (e != 0) {
            e[0x28] |= 0x80;
        }
        e = func_800310F4(0x60B, -0x14);
        if (e != 0) {
            e[0x28] |= 0x80;
        }
    }
}

#define W48 (*(s32 *)(g + 0x48))
extern s16 D_8013F34C[];
void f_UpdateSummitPhamAssemblyProgress(u8 *a) {
    u8 *g;
    s32 n;
    u8 *q;
    u8 *e;
    s32 i;
    u8 *h;
    s32 j;
    s32 u;
    s32 m;
    s32 k;
    s16 t;
    switch (a[5]) {
    case 0:
        g = D_800BF808;
        if (W48 & 0x40) {
            func_80074590(0x93, 0x14, 0);
            n = (D_800BF9C4 >> 4) + 2;
            if (n >= 5) {
                W48 = (W48 & ~0x40) | 0x80;
                a[6] = 0;
                a[5]++;
            } else {
                if (n == 3) {
                    i = 5;
                } else {
                    i = 4;
                }
                q = a + i * 4;
                i = (s32)P(q, 0xC0);
                if (S_c10a(i, 2) != -0x60) {
                    S_c10a(i, 2) = U(i, 2) - 4;
                    if (S_c10a(i, 2) < -0x5F) {
                        func_80074590(0x91, 0x21, 0);
                        S_c10a(P(q, 0xC0), 2) = -0x60;
                        W48 = (W48 & ~0x40) | 0x80;
                    }
                }
            }
        }
        break;
    case 1:
        switch (a[6]) {
        case 0:
            if (D_800BF9C6 == 1) {
                S_c10a(a, 0x60) = 0;
                a[6]++;
            }
            break;
        case 1:
            e = ((AP *)a)->parts[S_c10a(a, 0x60) + 8];
            U(e, 0xC) -= 0x3C;
            if (S_c10a(e, 0xC) < 0x8F9) {
                func_80051B04(((AP *)a)->parts[S_c10a(a, 0x60)], 0xC, D_8013F34C[S_c10a(a, 0x60)]);
                S_c10a(((AP *)a)->parts[S_c10a(a, 0x60) + 8], 0xC) = 0x8F8;
                if (++S_c10a(a, 0x60) >= 4) {
                    a[6]++;
                }
                D_800BF9C6 = a[0x60] + 1;
            }
            break;
        case 2:
            if (D_800BF9C6 == 6) {
                for (i = 0, j = 0x10; i < 4; j += 4, i++) {
                    U(P(a + j, 0xC0), 2) += 9;
                }
                if (S_c10a(P(a, 0xD0), 2) >= 0x38) {
                    for (i = 0, m = 0x38, k = 0x10; i < 4; k += 4, i++) {
                        S_c10a(P(a + k, 0xC0), 2) = m;
                    }
                    D_800BF9C6 = 7;
                    a[6]++;
                }
            }
            break;
        case 3:
            if (D_800BF9C6 == 0xE) {
                f_SpawnSummitPhamProgressEffect60D();
                S_c10a(a, 0x7E) = 0x3F;
                S_c10a(a, 0x7C) = 0;
                S_c10a(a, 0x7A) = 0xAA;
                S_c10a(a, 0x42) = 0;
                S_c10a(a, 0x40) = 0;
                a[6]++;
            }
            break;
        case 4:
            if (S_c10a(a, 0x40) != 0) {
                S_c10a(a, 0x40)--;
            } else {
                t = U(a, 0x7E);
                if (t == 3) {
                    a[6]++;
                } else {
                S_c10a(a, 0x7E) = t >> 1;
                S_c10a(a, 0x40) = 0x80;
                U(a, 0x7A) += 0xAA;
                h = (u8 *)&D_800BF870;
                h[0x156]++;
                }
            }
            break;
        case 5:
            if (D_800BF9C6 >= 0x15) {
                a[4] = 2;
            }
            break;
        }
        if (S_c10a(a, 0x7E) != 0) {
            f_UpdateSummitPhamAssemblyAmbientEffects(a);
        }
        break;
    }
    func_800517F8(a);
    a[1] = 1;
}

extern u8 D_8013F3A4[];
extern s16 D_1F800160_71b4;
void f_UpdateSummitPhamMode8ScriptAndEffect(u8 *a)
{
    u8 *g;
    u8 *q;
    s32 c;

    switch (a[5]) {
    case 0:
        g = D_800BF870_5a20;
        if (g[0x17B] != 1) {
            break;
        }
        switch (a[6]) {
        case 0:
            func_80040CDC(a, 0, D_8013F3A4);
            a[0x70] = 2;
            a[6]++;
            break;
        case 1:
            func_80041098(a);
            if (a[0x70] == 0xFF) {
                a[0x18] = a[0x19] = a[0x1A] = 0x7F;
                S(a, 0x60) = 0;
                a[0xD] |= 2;
                g[0x17B] = 0;
                a[5]++;
            }
            break;
        }
        break;
    case 1:
        if (D_800BF9C6 >= 0xE) {
            S(a, 0x60) += 2;
            if (S(a, 0x60) >= 0x60) {
                S(a, 0x60) = 0;
            }
            if (S(a, 0x60) == 0x30) {
                a[0x18] = a[0x19] = 0x7F;
                a[0x1A] = 0x60;
            } else {
                if (S(a, 0x60) < 0x30) {
                    c = -0x80 - a[0x60];
                } else {
                    c = a[0x60] + 0x20;
                }
                a[0x18] = a[0x19] = a[0x1A] = c;
            }
            S(a, 0x2E) = func_80070698(8) + 0x3080;
            S(a, 0x32) = func_80070698(8) - 0x2F40;
            S(a, 0x36) = func_80070698(8) + 0x4580;
        }
        if (D_800BF9C6 >= 0x15) {
            func_80051B04(*(u8 **)(a + 0xC0), 0xC, 0x2C);
            a[0xD] &= 0xFD;
            a[5]++;
        }
        break;
    case 2:
        if (D_1F800160_71b4 < 0x31D9) {
            q = func_80072DDC(0, 1, 3, 0x10);
            if (q != 0) {
                *(void **)(q + 0x1C) = f_UpdateKujaraSummitMechanismActor;
                q[3] = 5;
                q[0x5E] = 0;
                *(u8 **)(q + 0x10) = a;
                q[0x28] |= 0x80;
            }
            a[5]++;
        }
        break;
    }
    func_800517F8(a);
    a[1] = 1;
}

void func_8012FF54(u8 *a) {
    s16 v[6];
    u8 *p = *(u8 **)(a + 0x10);
    switch (a[6]) {
    case 0:
        a[6] = 1;
        SH(0x40) = 0x10;
    case 1:
        if (--SH(0x40) == 0) {
            SH(0x4A) = -0x2000;
            SH(0x50) = 0x280;
            SH(0x48) = -0x900;
            a[6]++;
            func_80074590(9, 6, 0);
        }
        func_8004BD64(a, 0, *(s32 *)(p + 0xDC), *(s32 *)(p + 0xD0), 0);
        break;
    case 2:
        SW(0x2C) += SH(0x48) << 8;
        SW(0x30) += SH(0x4A) << 8;
        UH_1ff1(0x4A) += UH_1ff1(0x50);
        if (SH(0x32) >= -0x1F38) {
            SH(0x32) = -0x1F38;
            v[1] = UH_1ff1(0x2E);
            v[3] = UH_1ff1(0x32) - 0x78;
            v[5] = UH_1ff1(0x36);
            p = (u8 *)func_8003116C(8, v, 0x1E);
            p[0x28] |= 0x80;
            func_80074590(7, 0, 0);
            a[6]++;
        }
        break;
    }
    if (D_800BF816 == 0) {
        a[4] = 3;
    }
}

extern s8 *D_800ECF80_5d21[];
extern void *D_800ECF80_1c35;
/* func_801309B8, inlined */
static inline u8 *Spawn_0AFC(void *a0, u8 a1)
{
    u8 *r = func_80072DDC(0, 1, 3, 0x10);

    if (r) {
        *(void **)(r + 0x1C) = f_UpdateKujaraSummitMechanismActor;
        r[3] = 5;
        r[0x5E] = a1;
        *(void **)(r + 0x10) = a0;
        r[0x28] |= 0x80;
    }
    return r;
}
/* func_80130870, inlined */
static inline void func_80130870_inl(u8 *p)
{
    u8 *g = (u8 *)&D_800BF870;

    if (*(u16 *)(g + 0x5E6) & 0x20) {
        p[4] = 3;
        return;
    }
    if (g[0x5E] != 0xFF) {
        *(s16 *)(p + 0x32) = -0x2B5C;
    } else {
        p[5] = 2;
    }
    func_80051B70(p, 0xC, 0x14);
}
/* func_80130AFC, inlined */
static inline void func_80130AFC_inl(u8 *p)
{
    u8 *g = (u8 *)&D_800BF870;
    s32 k;

    if (*(u16 *)(g + 0x5E6) & 0x20) {
        p[4] = 3;
        return;
    }
    if (g[0x5D] == 0xFF) {
        Spawn_0AFC(p, 1);
        p[5] = 3;
        k = 0x2C;
    } else {
        k = 0x27;
        p[6] = 0;
        g[0x17B] = 0;
    }
    if (func_80051B70(p, 0xC, k) == 0) {
        *(s16 *)(p + 0x56) = -0x177;
    }
}
static inline void flag_inl(u8 *p, s32 k, s32 m)
{
    u8 *g;

    *(s32 *)(p + 0x3C) = (s32)D_800ECF80_5d21[0];
    func_80077B38(p, D_80140E40_ebd8, k);
    p[0xB] = 0x10;
    p[0xD] = 0;
    *(s16 *)(p + 0x5C) = 0;
    *(s16 *)(p + 0x5A) = 0;
    p[0x47] = 0;
    p[8] = 0;
    g = (u8 *)&D_800BF870;
    if (!(g[0x150] & m)) {
        g[0x150] |= m;
        p[0x5E] = 0;
    } else {
        p[0x5E] = 1;
    }
}
/* func_80130DB4, inlined */
static inline void func_80130DB4_inl(u8 *p)
{
    u8 *g;

    *(s32 *)(p + 0x3C) = (s32)D_800ECF80_5d21[0];
    func_80077B38(p, D_80140E40_ebd8, 0xB);
    p[0xB] = 0x10;
    *(s16 *)(p + 0x5A) = -0x400;
    p[0xD] = 0;
    *(s16 *)(p + 0x5C) = 0;
    p[0x47] = 1;
    p[8] = 0;
    g = (u8 *)&D_800BF870;
    if (!(g[0x150] & 1)) {
        g[0x150] |= 1;
        p[0x5E] = 0;
    } else {
        p[0x5E] = 1;
    }
}
void f_UpdateKujaraSummitMechanismActor(u8 *a)
{
    u8 *p;

    switch (a[4]) {
    case 0:
        a[4] = 1;
        switch (a[3]) {
        case 0:
            func_8012ECA0(a);
            break;
        case 1:
            *(s32 *)(a + 0x3C) = D_800ECF80;
            func_80077B38(a, D_80140E40_ebd8, 0xD);
            a[0xD] = 1;
            a[0xB] = 0x11;
            H(a, 0x5C) = 0;
            H(a, 0x7A) = 0x1800;
            H(a, 0x7C) = 0x1800;
            H(a, 0x7E) = 0x1800;
            H(a, 0x5A) = 0;
            a[0x47] = 0;
            a[8] = 0;
            break;
        case 2:
            func_80130870_inl(a);
            break;
        case 3:
        case 4:
            break;
        case 5:
            H(a, 0x2E) = 0x3243;
            if (a[0x5E] != 0) {
                H(a, 0x32) = -0x2FA8;
                H(a, 0x58) = 0;
                a[5] = 2;
            } else {
                H(a, 0x32) = -0x3390;
                H(a, 0x58) = 0x200;
            }
            H(a, 0x36) = 0x463C;
            if (func_80051B70(a, 0xC, 0x54) == 0) {
                H(a, 0xBC) = 0x800;
                H(a, 0xBA) = 0x800;
                H(a, 0xB8) = 0x800;
                H(a, 0x56) = 0;
                H(a, 0x54) = 0;
                H(a, 0x50) = 0x38;
            }
            break;
        case 6:
            func_8012F0F4(a);
            break;
        case 7:
            f_InitializeSummitPhamAssemblyParts(a);
            break;
        case 8:
            func_80130AFC_inl(a);
            break;
        case 9:
            if (func_80051B70(a, 0xC, 0x28) == 0) {
                H(a, 0x56) = -0x177;
            }
            break;
        case 10:
            if (func_80051B70(a, 0xC, 0x29) == 0) {
                H(a, 0x56) = -0x177;
            }
            break;
        case 11:
            break;
        case 12:
            *(void **)(a + 0x3C) = D_800ECF80_1c35;
            func_80077B38(a, D_80140E40_ebd8, 0x12);
            a[0xD] = 0;
            H(a, 0x5C) = 0;
            a[0xB] = 0x10;
            H(a, 0x5A) = 0;
            a[0x47] = 0;
            a[8] = 0;
            break;
        case 13:
            func_80130DB4_inl(a);
            break;
        case 14:
            flag_inl(a, 3, 2);
            break;
        case 15:
            flag_inl(a, 5, 4);
            break;
        case 16:
            flag_inl(a, 4, 8);
            break;
        case 17:
            if (func_80051B70(a, 0xC, 0x2A) == 0) {
                H(a, 0x56) = 0x800;
                H(a, 0x58) = 0x400;
                H(a, 0x54) = 0;
                H(*(u8 **)(a + 0xC0), 2) = 0x40;
                H(*(u8 **)(a + 0xC0), 4) = -0x40;
            }
            break;
        }
        break;
    case 1:
        switch (a[3]) {
        case 0:
            func_8012EDC8(a);
            break;
        case 1:
        case 12:
            a[1] = 1;
            func_80077B5C(a);
            break;
        case 2:
            switch (a[5]) {
            case 0:
                if (D_800BF9BE & 4) {
                    H(a, 0x32) -= 8;
                    if (H(a, 0x32) < -0x2F0D) {
                        a[5]++;
                    } else if (!(*(u16 *)D_1F80017C & 3)) {
                        func_80074590(0x8F, 0, 0);
                    }
                }
                break;
            case 1:
                H(a, 0x32) = -0x2F00;
                D_800BF870.pad1[0x14D] |= 8;
                a[5]++;
                break;
            }
            func_800517F8(a);
            a[1] = 1;
            break;
        case 3:
        case 4:
            break;
        case 5:
            func_8012EF0C(a);
            break;
        case 6:
            switch (a[0x5E]) {
            case 0:
                func_8012F280(a);
                break;
            case 1:
            case 2:
                func_8012F404(a);
                break;
            }
            func_800517F8(a);
            a[1] = 1;
            break;
        case 7:
            f_UpdateSummitPhamAssemblyProgress(a);
            break;
        case 8:
            f_UpdateSummitPhamMode8ScriptAndEffect(a);
            break;
        case 9:
        case 10:
            if (D_800BF9C6 >= 0x15) {
                a[4] = 2;
            }
            func_800517F8(a);
            a[1] = 1;
            break;
        case 11:
            break;
        case 13:
        case 14:
        case 15:
        case 16:
            if (a[0x5E] == 0) {
                func_8012FF54(a);
            }
            a[1] = 1;
            func_80077B5C(a);
            break;
        case 17:
            p = *(u8 **)(a + 0x10);
            a[1] = 1;
            H(a, 0x2E) = H(*(u8 **)(p + 0xDC), 0x2C);
            H(a, 0x32) = H(*(u8 **)(p + 0xDC), 0x30);
            H(a, 0x36) = H(*(u8 **)(p + 0xDC), 0x34);
            func_800518FC(a);
            break;
        }
        break;
    case 2:
        break;
    case 3:
        func_8007A624(a);
        break;
    }
}

void f_UpdateReturnedKujaraInteriorActor();
void func_801307E0(u8 *p)
{
    *(s32 *)(p + 0x3C) = D_800ECF80;
    func_80077B38(p, D_80140E40_ebd8, 0xD);
    p[0xD] = 1;
    p[0xB] = 0x11;
    *(s16 *)(p + 0x5C) = 0;
    *(s16 *)(p + 0x7A) = 0x1800;
    *(s16 *)(p + 0x7C) = 0x1800;
    *(s16 *)(p + 0x7E) = 0x1800;
    *(s16 *)(p + 0x5A) = 0;
    p[0x47] = 0;
    p[8] = 0;
}

void func_8013084C(void *arg0) {
    M2C_FIELD(arg0, s8 *, 1) = 1;
    func_80077B5C();
}

void func_80130870(u8 *p)
{
    u8 *g = (u8 *)&D_800BF870;

    if (*(u16 *)(g + 0x5E6) & 0x20) {
        p[4] = 3;
        return;
    }
    if (g[0x5E] != 0xFF) {
        *(s16 *)(p + 0x32) = -0x2B5C;
    } else {
        p[5] = 2;
    }
    func_80051B70(p, 0xC, 0x14);
}

void func_801308D8(u8 *a) {
    u8 *g;
    switch (a[5]) {
    case 0:
        if (D_800BF9BE & 4) {
            H(a, 0x32) -= 8;
            if (H(a, 0x32) < -0x2F0D) {
                a[5]++;
            } else if (!(D_1F80017C_0fe7 & 3)) {
                func_80074590(0x8F, 0, 0);
            }
        }
        break;
    case 1:
        g = (u8 *)&D_800BF870;
        H(a, 0x32) = -0x2F00;
        g[0x14E] |= 8;
        a[5]++;
        break;
    }
    func_800517F8(a);
    a[1] = 1;
}

u8 *func_801309B8(void *a0, u8 a1)
{
    u8 *r = func_80072DDC(0, 1, 3, 0x10);

    if (r) {
        *(void **)(r + 0x1C) = f_UpdateKujaraSummitMechanismActor;
        r[3] = 5;
        r[0x5E] = a1;
        *(void **)(r + 0x10) = a0;
        r[0x28] |= 0x80;
    }
    return r;
}

u8 *func_80130A2C(void *a0, u8 a1)
{
    u8 *r = func_80072DDC(0, 1, 3, 0x10);

    if (r) {
        *(void **)(r + 0x1C) = f_UpdateKujaraSummitMechanismActor;
        r[3] = 0x6;
        r[0x5E] = a1;
        *(void **)(r + 0x10) = a0;
        r[0x28] |= 0x80;
    }
    return r;
}

s32 func_80130AA0(s32 arg0, s32 arg1) {
    void *var_v0;
    void *var_v1;

    if (arg0 == 0) {
        var_v0 = func_800310F4(arg1, -0x14);
        var_v1 = var_v0;
    } else {
        var_v0 = func_8003116C(arg1, arg0, -0x14);
        var_v1 = var_v0;
    }
    if (var_v1 != NULL) {
        var_v0 = (void *) (M2C_FIELD(var_v1, u8 *, 0x28) | 0x80);
        M2C_FIELD(var_v1, u8 *, 0x28) = (u8) var_v0;
    }
    return (s32) var_v0;
}

void func_80130AFC(u8 *p)
{
    u8 *g = (u8 *)&D_800BF870;
    s32 k;

    if (*(u16 *)(g + 0x5E6) & 0x20) {
        p[4] = 3;
        return;
    }
    if (g[0x5D] == 0xFF) {
        Spawn_0AFC(p, 1);
        p[5] = 3;
        k = 0x2C;
    } else {
        k = 0x27;
        p[6] = 0;
        g[0x17B] = 0;
    }
    if (func_80051B70(p, 0xC, k) == 0) {
        *(s16 *)(p + 0x56) = -0x177;
    }
}

void func_80130BC8(u8 *p)
{
    if (func_80051B70(p, 0xC, 0x28) == 0) {
        *(s16 *)(p + 0x56) = -0x177;
    }
}

void func_80130C00(void *arg0) {
    if ((u8) D_800BF9C6 >= 0x15U) {
        M2C_FIELD(arg0, s8 *, 4) = 2;
    }
    func_800517F8(arg0);
    M2C_FIELD(arg0, s8 *, 1) = 1;
}

void func_80130C48(u8 *p)
{
    if (func_80051B70(p, 0xC, 0x29) == 0) {
        *(s16 *)(p + 0x56) = -0x177;
    }
}

extern u8 D_800BF9C6;
void func_80130C80(void *arg0) {
    if ((u8) D_800BF9C6 >= 0x15U) {
        M2C_FIELD(arg0, s8 *, 4) = 2;
    }
    func_800517F8(arg0);
    M2C_FIELD(arg0, s8 *, 1) = 1;
}

void func_80130CC8(u8 *a)
{
    *(void **)(a + 0x3C) = D_800ECF80_1c35;
    func_80077B38(a, D_80140E40_ebd8, 0x12);
    a[0xD] = 0;
    *(s16 *)(a + 0x5C) = 0;
    a[0xB] = 0x10;
    *(s16 *)(a + 0x5A) = 0;
    a[0x47] = 0;
    a[8] = 0;
}

void func_80130D20(void *arg0) {
    M2C_FIELD(arg0, s8 *, 1) = 1;
    func_80077B5C();
}

u8 *func_80130D44(void *a0, s32 a1)
{
    u8 *r = func_80072DDC(0, 0, 3, 0x10);

    if (r) {
        *(void **)(r + 0x1C) = f_UpdateKujaraSummitMechanismActor;
        r[3] = a1 + 0xD;
        *(void **)(r + 0x10) = a0;
        r[0x28] |= 0x80;
    }
    return r;
}

void func_80130DB4(u8 *p)
{
    u8 *g;

    *(s32 *)(p + 0x3C) = (s32)D_800ECF80_5d21[0];
    func_80077B38(p, D_80140E40_ebd8, 0xB);
    p[0xB] = 0x10;
    *(s16 *)(p + 0x5A) = -0x400;
    p[0xD] = 0;
    *(s16 *)(p + 0x5C) = 0;
    p[0x47] = 1;
    p[8] = 0;
    g = (u8 *)&D_800BF870;
    if (!(g[0x150] & 1)) {
        g[0x150] |= 1;
        p[0x5E] = 0;
    } else {
        p[0x5E] = 1;
    }
}

void func_80130E40(void *arg0) {
    if (M2C_FIELD(arg0, u8 *, 0x5E) == 0) {
        ((void (*)())func_8012FF54)();
    }
    M2C_FIELD(arg0, s8 *, 1) = 1;
    func_80077B5C(arg0);
}

void func_80130E88(u8 *p)
{
    u8 *g;

    *(s32 *)(p + 0x3C) = (s32)D_800ECF80_5d21[0];
    func_80077B38(p, D_80140E40_ebd8, 3);
    p[0xB] = 0x10;
    p[0xD] = 0;
    *(s16 *)(p + 0x5C) = 0;
    *(s16 *)(p + 0x5A) = 0;
    p[0x47] = 0;
    p[8] = 0;
    g = (u8 *)&D_800BF870;
    if (!(g[0x150] & 2)) {
        g[0x150] |= 2;
        p[0x5E] = 0;
    } else {
        p[0x5E] = 1;
    }
}

void func_80130F10(void *arg0) {
    if (M2C_FIELD(arg0, u8 *, 0x5E) == 0) {
        ((void (*)())func_8012FF54)();
    }
    M2C_FIELD(arg0, s8 *, 1) = 1;
    func_80077B5C(arg0);
}

void func_80130F58(u8 *p)
{
    u8 *g;

    *(s32 *)(p + 0x3C) = (s32)D_800ECF80_5d21[0];
    func_80077B38(p, D_80140E40_ebd8, 5);
    p[0xB] = 0x10;
    p[0xD] = 0;
    *(s16 *)(p + 0x5C) = 0;
    *(s16 *)(p + 0x5A) = 0;
    p[0x47] = 0;
    p[8] = 0;
    g = (u8 *)&D_800BF870;
    if (!(g[0x150] & 4)) {
        g[0x150] |= 4;
        p[0x5E] = 0;
    } else {
        p[0x5E] = 1;
    }
}

void func_80130FE0(void *arg0) {
    if (M2C_FIELD(arg0, u8 *, 0x5E) == 0) {
        ((void (*)())func_8012FF54)();
    }
    M2C_FIELD(arg0, s8 *, 1) = 1;
    func_80077B5C(arg0);
}

void func_80131028(u8 *p)
{
    u8 *g;

    *(s32 *)(p + 0x3C) = (s32)D_800ECF80_5d21[0];
    func_80077B38(p, D_80140E40_ebd8, 4);
    p[0xB] = 0x10;
    p[0xD] = 0;
    *(s16 *)(p + 0x5C) = 0;
    *(s16 *)(p + 0x5A) = 0;
    p[0x47] = 0;
    p[8] = 0;
    g = (u8 *)&D_800BF870;
    if (!(g[0x150] & 8)) {
        g[0x150] |= 8;
        p[0x5E] = 0;
    } else {
        p[0x5E] = 1;
    }
}

void func_801310B0(void *arg0) {
    if (M2C_FIELD(arg0, u8 *, 0x5E) == 0) {
        ((void (*)())func_8012FF54)();
    }
    M2C_FIELD(arg0, s8 *, 1) = 1;
    func_80077B5C(arg0);
}

void f_UpdateKujaraSummitMechanismActor();
void f_UpdateWashingShedMechanismActor();
u8 *func_801310F8(void *a0)
{
    u8 *r = func_80072DDC(0, 1, 3, 0x10);

    if (r) {
        *(void **)(r + 0x1C) = f_UpdateKujaraSummitMechanismActor;
        r[3] = 0x11;
        *(void **)(r + 0x10) = a0;
        r[0x28] |= 0x80;
    }
    return r;
}

extern PartInit D_8013F3BC[];
void func_8013115C(PartsOwner *a)
{
    s32 i;
    u8 *q;
    PartInit *t;

    if (D_800ED098 < 3) {
        a->pad[4] = 3;
        return;
    }
    a->pad[8] = 3;
    a->pad[9] = 3;
    a->pad[0xD] = 0;
    a->pad[0xB] = 0;
    *(s16 *)(a->pad + 0x54) = 0;
    *(s16 *)(a->pad + 0x56) = 0;
    *(s16 *)(a->pad + 0x58) = 0;
    for (i = 0; i < a->pad[8]; i++) {
        q = func_8007AAE8();
        a->parts[i] = q;
        *(s16 *)(q + 6) = -1;
        *(s16 *)(a->parts[i] + 0) = D_8013F3BC[i].v[0];
        *(s16 *)(a->parts[i] + 2) = D_8013F3BC[i].v[1];
        *(s16 *)(a->parts[i] + 4) = D_8013F3BC[i].v[2];
        *(s16 *)(a->parts[i] + 8) = 0;
        *(s16 *)(a->parts[i] + 0xA) = 0;
        *(s16 *)(a->parts[i] + 0xC) = 0;
        func_80051B04(a->parts[i], 0xC, D_8013F3BC[i].v[3]);
    }
}

void func_80131274(PartsOwner *a)
{
    s32 i;
    u8 *q;
    s32 r;

    if (D_800ED098 < 3) {
        a->pad[4] = 3;
        return;
    }
    a->pad[8] = 3;
    a->pad[9] = 3;
    a->pad[0xD] = 0;
    a->pad[0xB] = 0;
    *(s16 *)(a->pad + 0x54) = 0;
    *(s16 *)(a->pad + 0x56) = 0;
    r = func_8009A450() & 3;
    if (r == 3) {
        r = 1;
    }
    *(s16 *)(a->pad + 0x58) = (r - 1) << 9;
    *(s16 *)(a->pad + 0x2E) = 0x3A7F;
    *(s16 *)(a->pad + 0x32) = -0x1910;
    *(s16 *)(a->pad + 0x36) = 0x20E1;
    for (i = 0; i < a->pad[8]; i++) {
        q = func_8007AAE8();
        a->parts[i] = q;
        *(s16 *)(q + 6) = -1;
        *(s16 *)(a->parts[i] + 0) = 0;
        *(s16 *)(a->parts[i] + 2) = 0;
        *(s16 *)(a->parts[i] + 4) = 0;
        *(s16 *)(a->parts[i] + 8) = 0x800;
        *(s16 *)(a->parts[i] + 0xA) = 0;
        *(s16 *)(a->parts[i] + 0xC) = 0;
        func_80051B04(a->parts[i], 0xC, D_8013F3BC[i].v[3]);
    }
}

#define C(p, o) ((u8 *)W(p, o))
void func_801313B4(u8 *a) {
    switch (a[5]) {
    case 0:
        a[5]++;
        H(a, 0x40) = 0x2D;
        H(a, 0x4A) = -0x2000;
        H(a, 0x50) = 0x200;
        H(a, 0x48) = 8;
        break;
    case 1:
        W(a, 0x30) += H(a, 0x4A) << 8;
        UH(a, 0x4A) += UH(a, 0x50);
        UH(C(a, 0xC0), 4) -= UH(a, 0x48);
        UH(C(a, 0xC0), 0xC) += 0x40;
        UH(C(a, 0xC8), 4) += UH(a, 0x48);
        UH(C(a, 0xC8), 0xC) -= 0x40;
        UH(C(a, 0xC4), 0xA) -= 0x20;
        UH(C(a, 0xC4), 0xC) -= 0x40;
        H(a, 0x40)--;
        if (H(a, 0x40) == 0) {
            a[4] = 3;
        } else if (H(a, 0x40) == 0x28) {
            func_80074590(0x2D, 8, 0);
        }
        break;
    }
    func_800517F8(a);
    a[1] = 1;
}

void func_80131520(PartsOwner *a, s32 b)
{
    s32 i;
    u8 *q;
    u8 *o;

    if (D_800ED098 < 3) {
        a->pad[4] = 3;
        return;
    }
    a->pad[8] = 3;
    a->pad[9] = 3;
    a->pad[0xD] = 0;
    a->pad[0xB] = 0;
    *(s16 *)(a->pad + 0x54) = 0;
    *(s16 *)(a->pad + 0x58) = 0;
    if (a->pad[0x5E] == 0) {
        *(s16 *)(a->pad + 0x56) = 0;
    } else if (a->pad[0x5E] == 1) {
        *(s16 *)(a->pad + 0x56) = 0x200;
    } else {
        *(s16 *)(a->pad + 0x56) = -0x200;
    }
    o = *(u8 **)(a->pad + 0x10);
    *(s16 *)(a->pad + 0xB8) = 0x1000;
    *(s16 *)(a->pad + 0xBA) = 0x1000;
    *(s16 *)(a->pad + 0xBC) = 0x1000;
    *(s16 *)(a->pad + 0x2E) = *(s16 *)(o + 0x2E);
    *(s16 *)(a->pad + 0x32) = *(s16 *)(o + 0x32);
    *(s16 *)(a->pad + 0x36) = *(s16 *)(o + 0x36);
    for (i = 0; i < a->pad[8]; i++) {
        q = func_8007AAE8();
        a->parts[i] = q;
        *(s16 *)(q + 6) = -1;
        *(s16 *)(a->parts[i] + 0) = 0;
        *(s16 *)(a->parts[i] + 2) = 0;
        *(s16 *)(a->parts[i] + 4) = 0;
        *(s16 *)(a->parts[i] + 8) = 0x800;
        *(s16 *)(a->parts[i] + 0xA) = 0;
        *(s16 *)(a->parts[i] + 0xC) = 0;
        *(s16 *)(a->parts[i] + 0x38) = 0x2000;
        *(s16 *)(a->parts[i] + 0x3A) = 0x2000;
        *(s16 *)(a->parts[i] + 0x3C) = 0x2000;
        func_80051B04(a->parts[i], 0xC, D_8013F3BC[i + b].v[3]);
    }
}

#define C_c2b3(p, o) (*(u8 **)((u8 *)(p) + (o)))
void func_801316C4(u8 *a) {
    register s32 one __asm__("$4"); u8 t;
    switch (a[5]) {
    case 0:
        one = 1;
        H(a, 0x40) = 0x20;
        a[5] = one;
        H(a, 0x4A) = -0x3000;
        t = a[0x5E];
        if (t == 0) { H(a, 0x50) = 0x380; } else { H(a, 0x50) = 0x480; }
        H(a, 0x48) = 0x10;
        break;
    case 1:
        W(a, 0x30) += H(a, 0x4A) << 8;
        UH(a, 0x4A) += UH(a, 0x50);
        UH(C_c2b3(a, 0xC0), 4) -= UH(a, 0x48);
        UH(C_c2b3(a, 0xC0), 0xC) += 0x40;
        UH(C_c2b3(a, 0xC8), 4) += UH(a, 0x48);
        UH(C_c2b3(a, 0xC8), 0xC) -= 0x40;
        UH(C_c2b3(a, 0xC4), 0xA) -= 0x20;
        UH(C_c2b3(a, 0xC4), 0xC) -= 0x40;
        H(a, 0x40)--;
        if (H(a, 0x40) == -1) {
            a[4] = 3;
        }
        break;
    }
    func_800518FC(a);
    a[1] = 1;
}

typedef struct {
    u8 pad0[4];
    u8 state;
    u8 pad5[3];
    u8 partFrame, partCount, padA, renderKind, padC, renderMode;
    u8 padE[0x20];
    s16 x, pad30, y, pad34, z;
    u8 pad38[0x1C];
    s16 turn, unk_56, unk_58;
    u8 pad5A[4];
    u8 pickupBehaviour;
    u8 pad5F[0x61];
    u8 *parts[2];
} PartActor;
extern u16 D_801003F8_af64;
extern s16 *D_8013F49C[];
extern u8 D_8013F4AC[][2];
void f_InitializeKujaraWashingPresentationActor(PartActor *a)
{
    s16 *src;
    s32 i;
    s32 n;
    s32 d;

    a->partFrame = D_8013F4AC[a->pickupBehaviour][0];
    d = D_800ED098;
    n = a->partFrame;
    if (d < n) {
        a->state = 3;
        return;
    }
    a->renderKind = 1;
    a->partCount = n;
    a->renderMode = 0;
    a->y = -0x28;
    a->turn = 0;
    a->unk_58 = 0;
    a->unk_56 = 0;
    a->x = 0;
    a->z = D_801003F8_af64;
    src = D_8013F49C[a->pickupBehaviour];
    for (i = 0; i < a->partFrame; i++) {
        a->parts[i] = func_8007AAE8();
        H(a->parts[i], 6) = -1;
        H(a->parts[i], 0) = *src++;
        H(a->parts[i], 2) = *src++;
        H(a->parts[i], 4) = *src++;
        H(a->parts[i], 8) = 0;
        H(a->parts[i], 0xA) = 0;
        H(a->parts[i], 0xC) = 0;
        func_80051B04(a->parts[i], 0xC, *src++);
    }
}

extern s8 D_800BF841;
void f_RunKujaraWashingStartPresentation(u8 *a)
{
    u8 *p = D_800E7E80;

    switch (a[5]) {
    case 0:
        a[5]++;
        D_800BF841 = 0;
        func_80074BF8(0xB);
        func_800310F4(0x613, -0x32);
    case 1:
        if (p[5] == 0) {
            *(s16 *)(a + 0x40) = 0x10;
            a[5]++;
            func_80054D14(p, 0xBD, 4);
            p[4] = 4;
            p[5] = 0x21;
            p[6] = 0;
            *(s16 *)(p + 0x58) = 0;
        }
        break;
    case 2:
        if (--*(s16 *)(a + 0x40) == 0) {
            func_80054D14(p, 0xBE, 4);
            p[6] = 0;
            *(s16 *)(a + 0x40) = 0xC;
            a[5]++;
        }
        break;
    case 3:
        if (--*(s16 *)(a + 0x40) == 0) {
            func_80054D14(p, 0xBF, 4);
            p[6] = 0;
            a[5]++;
        }
        break;
    case 4:
        f_DrawKujaraWashingLevelLabel(a);
        func_800517F8(a);
        a[1] = 1;
        break;
    }
    if (!(D_1F80017C_0fe7 & 0xF)) {
        func_800310F4(0x613, -0x32);
    }
}

void f_UpdateKujaraWashingPresentationActor(u8 *a) {
    u8 *p;

    switch (a[0x5E]) {
    case 0:
        f_RunKujaraWashingStartPresentation(a);
        break;
    case 1:
        p = D_800E7E80;
        switch (a[5]) {
        case 0:
            a[5] = 1;
            D_800BF841_5a20 = 0;
            func_80074BF8(0xC);
        case 1:
            if (p[5] == 0) {
                SH(0x40) = 0x10;
                a[5]++;
                func_80054D14(p, 0xE2, 4);
                p[4] = 4;
                p[5] = 0x21;
                p[6] = 0;
                *(s16 *)(p + 0x58) = 0;
            } else if (p[0x78] != 0) {
                SH(0x40) = 0x10;
                a[5]++;
            }
            break;
        case 2:
            break;
        }
        f_DrawKujaraWashingLevelLabel(a);
        func_800517F8(a);
        a[1] = 1;
        break;
    case 2:
        f_DrawKujaraWashingLevelLabel(a);
        func_800517F8(a);
        a[1] = 1;
        break;
    case 3:
        if (a[5] == 0) {
            a[5] = 1;
            func_80074590(0x92, 0, 0);
        }
        f_DrawKujaraWashingLevelLabel(a);
        func_800517F8(a);
        a[1] = 1;
        break;
    }
}

#define PH(o, f) (*(s16 *)(*(u8 **)(a + (o)) + (f)))
void func_80131C90(u8 *a) {
    s32 r;

    switch (a[5]) {
    case 0:
        a[5]++;
        SH(0x40) = 0x14;
        SH(0x4A) = -0x600;
        r = UH_1ff1(0x32) + 0x28;
        SH(0x32) = r - a[0x5E] * 140;
        SH(0x50) = a[0x5E] * 128 + 0x280;
        PH(0xC0, 4) -= (func_8009A450() & 0x1F) + 0xAA;
        PH(0xC8, 4) += (func_8009A450() & 0x1F) + 0xAA;
        break;
    case 1:
        SW(0x30) += SH(0x4A) << 8;
        SH(0x4A) += UH_1ff1(0x50);
        PH(0xC0, 0xC) += 0x38;
        PH(0xC4, 0xC) -= 0x28;
        PH(0xC8, 0xC) -= 0x40;
        PH(0xC4, 0xA) -= 0x10;
        if (--SH(0x40) == -1) {
            a[4] = 3;
        }
        break;
    }
    func_800518FC(a);
    a[1] = 1;
}

void func_80131E10(u8 *a) {
    s32 pos[3];

    switch (a[6]) {
    case 0:
        if (D_800BFA11 == 2) {
            a[6] = 1;
            D_800E806C = 8;
            func_8006CBA8(a + 0x2C);
            H(a, 0x40) = 0x3C;
        }
        break;
    case 1:
        if ((UH(a, 0x40) & 7) == 0) {
            UH(pos, 2) = UH(a, 0x2E);
            UH(pos, 6) = UH(a, 0x32) - 0xC8;
            UH(pos, 10) = UH(a, 0x36);
            func_8003116C(0x60A, pos, -0x3C);
        }
        if ((D_1F80017C_0fe7 & 3) == 0) {
            func_80132A80(a);
            UH(pos, 2) = UH(a, 0x2E);
            UH(pos, 6) = UH(a, 0x32) - 0x64;
            UH(pos, 10) = UH(a, 0x36);
            func_8003116C(3, pos, -0x3C);
        }
        if (--H(a, 0x40) == 0) {
            D_800BFA11 = 3;
            a[0x5E] = 1;
            a[6] = 0;
            func_8003116C(0x15, a + 0x2C, -0x3C);
            func_80051B04(W(a, 0xC0), 0xC, 0x56);
            func_80074590(0xC, -0xF, 0);
        } else {
            func_8006CBA8(a + 0x2C);
        }
        break;
    case 2:
        break;
    }
}

typedef struct { s16 pad0, a, pad1, b, pad2, c; } V178;
#define U(p,o) (*(u16 *)((u8 *)(p) + (o)))
void func_80131F80(u8 *a) {
    V178 v;
    switch (a[0x5E]) {
    case 0:
        func_80131E10(a);
        break;
    case 1:
        if (a[6] == 0 && D_800BFA11 >= 4) {
            func_80051B04(*(s32 *)(a + 0xC0), 0xC, 0x55);
            a[6]++;
        }
        break;
    }
    switch (a[7]) {
    case 0:
        if ((D_800BF9C3 & 0x80) && D_800BF858 != 0) {
            if ((*(u16 *)D_1F80017C & 7) == 0) {
                v.a = U(a,0x2E);
                v.b = U(a,0x32) - 0x64;
                v.c = U(a,0x36);
                func_8003116C(3, &v, -0x3C);
            }
        } else {
            if (D_800BF9C3 == 2) goto inc;
            if (D_800BF9C3 == 1) {
            inc:
                a[7]++;
            }
        }
        break;
    case 1:
        if (D_800BF9C3 == 0) {
            a[7] = 2;
        } else if ((*(u16 *)D_1F80017C & 3) == 0) {
            v.a = U(a,0x2E);
            v.b = U(a,0x32) - 0x64;
            v.c = U(a,0x36);
            func_8003116C(3, &v, -0x3C);
            v.b = U(a,0x32) - 0xC8;
            func_8003116C(0x60A, &v, -0x3C);
        }
        break;
    }
    func_800517F8(a);
    a[1] = 1;
}

extern s32 D_800BF880;
void func_80132154(u8 *a) {
    u8 *g;
    u8 *e;
    u8 *p;

    switch (a[5]) {
    case 0:
        g = (u8 *)&D_800BF870;
        if (g[0xB6] != 0) {
            if (g[0x150] == 0xFF) {
                a[5] = 0x63;
                e = (u8 *)func_8003116C(0x614, a + 0x2C, -0x20);
                e[0x28] |= 0x80;
                *(u8 **)(a + 0x10) = e;
            } else {
                a[5] = 1;
            }
        } else {
            a[5] = 1;
        }
        break;
    case 1:
        if (D_800BF9C0 == 0xFF) {
            a[5] = 0x63;
            e = (u8 *)func_8003116C(0x614, a + 0x2C, -0x20);
            e[0x28] |= 0x80;
            *(u8 **)(a + 0x10) = e;
            func_80074590(0x2E, -0x1E, 0x32);
        }
        break;
    case 0x63:
        p = D_800E7E80;
        switch (a[6]) {
        case 0:
            if ((u16)(*(u16 *)(p + 0x36) - 0x2810) < 0x90 && !(D_800BF880 & 0x3000)) {
                func_80058304(p, 3);
                a[6]++;
            }
            break;
        case 1:
            if (!(D_800BF880 & 0x3000)) {
                a[6] = 0;
            }
            break;
        }
        break;
    }
}

void func_801322E0(u8 *a)
{
    switch (a[6]) {
    case 0:
        if (a[0x5E] == 0) {
            H(a, 0x4A) = -0x1000;
            H(a, 0x50) = 0x200;
            H(a, 0x48) = 0;
        } else if (a[0x5E] == 1) {
            H(a, 0x4A) = -0x1000;
            H(a, 0x50) = 0x200;
            H(a, 0x48) = -0x800;
        } else if (a[0x5E] == 2) {
            H(a, 0x4A) = -0x1000;
            H(a, 0x50) = 0x200;
            H(a, 0x48) = 0x800;
        } else {
            H(a, 0x4A) = -0x2000;
            H(a, 0x50) = 0x200;
            H(a, 0x48) = 0;
        }
        H(a, 0x40) = 0x14;
        a[6]++;
        break;
    case 1:
        if (--H(a, 0x40) == 0) {
            a[4] = 3;
        }
        UH(a, 0x2E) += 8;
        W(a, 0x34) += H(a, 0x48) << 8;
        W(a, 0x30) += H(a, 0x4A) << 8;
        UH(a, 0x4A) += UH(a, 0x50);
        break;
    }
    a[1] = 1;
    func_80077B5C(a);
}

extern M2C_UNK D_80140E40;
/* func_80132AC8, inlined */
static inline void func_80132AC8_inl(u8 *a)
{
    u8 *g = (u8 *)&D_800BF870;

    if (g[0x1A1] < 2 || g[0xBE] == 0xFF) {
        func_80051B70(a, 0xC, 0x55);
        a[0x5E] = 0;
    } else {
        func_80051B70(a, 0xC, 0x56);
        a[0x5E] = 1;
    }
    a[0xD] |= 4;
    (*(u8 **)(a + 0xC0))[0x3F] = 0xE0;
}
/* func_80132B5C, inlined */
static inline void func_80132B5C_inl(void *arg0) {
    M2C_FIELD(arg0, s32 *, 0x3C) = (s32) D_800ECF80;
    func_80077B38(arg0, &D_80140E40, (func_8009A450() & 3) + 0xE);
    M2C_FIELD(arg0, s8 *, 0xD) = 0;
    M2C_FIELD(arg0, s16 *, 0x5C) = 0;
    M2C_FIELD(arg0, s8 *, 0xB) = 0x10;
    M2C_FIELD(arg0, s16 *, 0x5A) = 0;
    M2C_FIELD(arg0, s8 *, 0x47) = 0;
    M2C_FIELD(arg0, s8 *, 8) = 0;
    M2C_FIELD(arg0, s8 *, 0x5E) = (s8) (func_8009A450() & 3);
    M2C_FIELD(arg0, s16 *, 0x2E) = 0x3A41;
    M2C_FIELD(arg0, s16 *, 0x32) = -0x2D37;
    M2C_FIELD(arg0, s16 *, 0x36) = 0x46BE;
}
void f_UpdateWashingShedMechanismActor(u8 *a)
{
    u8 *o;

    switch (a[4]) {
    case 0:
        a[4] = 1;
        switch (a[3]) {
        case 0:
            func_8013115C(a);
            break;
        case 1:
            func_80131274(a);
            break;
        case 2:
            break;
        case 3:
            func_80131520(a, 0);
            break;
        case 4:
            f_InitializeKujaraWashingPresentationActor(a);
            break;
        case 5:
            func_80131520(a, 3);
            break;
        case 6:
            func_80132AC8_inl(a);
            break;
        case 7:
            *(s32 *)(a + 0x10) = 0;
            break;
        case 8:
            func_80132B5C_inl(a);
            break;
        }
        break;
    case 1:
        switch (a[3]) {
        case 0:
            if (D_800BF808[0xE] != 0 && D_800BF808[0xF] == 3) {
                func_800517F8(a);
                a[1] = 1;
            }
            break;
        case 1:
            func_801313B4(a);
            break;
        case 2:
            break;
        case 3:
            func_801316C4(a);
            break;
        case 4:
            f_UpdateKujaraWashingPresentationActor(a);
            break;
        case 5:
            func_80131C90(a);
            break;
        case 6:
            func_80131F80(a);
            break;
        case 7:
            func_80132154(a);
            break;
        case 8:
            func_801322E0(a);
            break;
        }
        break;
    case 2:
        break;
    case 3:
        if (a[3] == 7) {
            o = *(u8 **)(a + 0x10);
            if (o != NULL) {
                o[4] = 3;
            }
        }
        func_8007A624(a);
        break;
    }
}

void f_UpdateWashingShedMechanismActor();
void func_801326F4(void)
{
    u8 *r = func_80072DDC(0, 0x82, 3, 0x10);

    if (r) {
        *(void **)(r + 0x1C) = f_UpdateWashingShedMechanismActor;
        *(s16 *)(r + 0x2E) = 0x39E0;
        *(s16 *)(r + 0x32) = -0x184C;
        r[3] = 0;
        *(s16 *)(r + 0x36) = 0x1F00;
    }
}

void func_80132750(u8 *p)
{
    u8 *s = D_800BF808;

    if (s[0xE] && s[0xF] == 3) {
        func_800517F8(p);
        p[1] = 1;
    }
}

void f_UpdateWashingShedMechanismActor();
extern S8 D_8013F530[];
void func_801327A4(void *a0)
{
    u8 *r = func_80072DDC(0, 0x82, 3, 0x10);

    if (r) {
        *(void **)(r + 0x1C) = f_UpdateWashingShedMechanismActor;
        r[3] = 1;
        *(void **)(r + 0x10) = a0;
    }
}

void func_801327F8(void *a0, s32 a1)
{
    u8 *r = func_80072DDC(0, 2, 3, 0x10);

    if (r) {
        *(void **)(r + 0x1C) = f_UpdateWashingShedMechanismActor;
        if (a1 < 3) {
            r[3] = 3;
        } else {
            r[3] = 5;
            a1 -= 3;
        }
        r[0x5E] = a1;
        *(void **)(r + 0x10) = a0;
    }
}

u8 *f_SpawnWashingShedMinigameMechanismActor(void *a0, u8 a1)
{
    u8 *r = func_80072DDC(0, 3, 3, 0x10);

    if (r) {
        *(void **)(r + 0x1C) = f_UpdateWashingShedMechanismActor;
        r[3] = 4;
        r[0x5E] = a1;
        *(void **)(r + 0x10) = a0;
    }
    return r;
}

void func_801328DC(u8 *a) {
    u8 *g = D_800E7E80;
    switch (a[5]) {
    case 0:
        a[5] = 1;
        D_800BF841_5a20 = 0;
        func_80074BF8(0xC);
    case 1:
        if (g[5] == 0) {
            H(a, 0x40) = 0x10;
            a[5]++;
            func_80054D14(g, 0xE2, 4);
            g[4] = 4;
            g[5] = 0x21;
            g[6] = 0;
            H(g, 0x58) = 0;
        } else if (g[0x78] != 0) {
            H(a, 0x40) = 0x10;
            a[5]++;
        }
        break;
    case 2:
        break;
    }
    f_DrawKujaraWashingLevelLabel(a);
    func_800517F8(a);
    a[1] = 1;
}

void func_801329C0(void *arg0) {
    if (M2C_FIELD(arg0, u8 *, 5) == 0) {
        M2C_FIELD(arg0, u8 *, 5) = 1U;
        func_80074590(0x92, 0, 0);
    }
    f_DrawKujaraWashingLevelLabel(arg0);
    func_800517F8(arg0);
    M2C_FIELD(arg0, s8 *, 1) = 1;
}

void func_80132A1C(void *a0, u8 a1)
{
    u8 *r = func_80072DDC(0, 2, 3, 0x10);

    if (r) {
        *(void **)(r + 0x1C) = f_UpdateWashingShedMechanismActor;
        r[3] = 5;
        r[0x5E] = a1;
        *(void **)(r + 0x10) = a0;
    }
}

void f_UpdateWashingShedMechanismActor();
u8 *func_80132A80(void)
{
    u8 *r = func_80072DDC(0, 0, 3, 0x10);

    if (r) {
        *(void **)(r + 0x1C) = f_UpdateWashingShedMechanismActor;
        r[3] = 8;
    }
    return r;
}

void func_80132AC8(u8 *a)
{
    u8 *g = (u8 *)&D_800BF870;

    if (g[0x1A1] < 2 || g[0xBE] == 0xFF) {
        func_80051B70(a, 0xC, 0x55);
        a[0x5E] = 0;
    } else {
        func_80051B70(a, 0xC, 0x56);
        a[0x5E] = 1;
    }
    a[0xD] |= 4;
    (*(u8 **)(a + 0xC0))[0x3F] = 0xE0;
}

void func_80132B54(void *arg0) {
    M2C_FIELD(arg0, s32 *, 0x10) = 0;
}

void func_80132B5C(void *arg0) {
    M2C_FIELD(arg0, s32 *, 0x3C) = (s32) D_800ECF80;
    func_80077B38(arg0, &D_80140E40, (func_8009A450() & 3) + 0xE);
    M2C_FIELD(arg0, s8 *, 0xD) = 0;
    M2C_FIELD(arg0, s16 *, 0x5C) = 0;
    M2C_FIELD(arg0, s8 *, 0xB) = 0x10;
    M2C_FIELD(arg0, s16 *, 0x5A) = 0;
    M2C_FIELD(arg0, s8 *, 0x47) = 0;
    M2C_FIELD(arg0, s8 *, 8) = 0;
    M2C_FIELD(arg0, s8 *, 0x5E) = (s8) (func_8009A450() & 3);
    M2C_FIELD(arg0, s16 *, 0x2E) = 0x3A41;
    M2C_FIELD(arg0, s16 *, 0x32) = -0x2D37;
    M2C_FIELD(arg0, s16 *, 0x36) = 0x46BE;
}

extern s16 D_8013F4B4[][3];
void func_80132BE4(u8 *a) {
    s16 *t;
    switch (a[5]) {
    case 0:
        if ((func_8009A450() & 1) == 0) {
            if ((func_8009A450() & 0xE) != 0) {
                func_80077C40(a, D_80142108, 4);
                a[0x46] = func_8009A450();
                a[0x47] = (func_8009A450() & 0x3F) + 0x40;
                a[5] = 2;
            } else {
                func_80074590(0x8A, 0, -0x14);
                func_80077C40(a, D_80142108, 3);
                H(a,0x4A) = -0x2000 - (func_8009A450() & 0x3FF);
                H(a,0x50) = 0x380;
                a[5] = 3;
            }
        } else {
            func_80077C40(a, D_80142108, 4);
            H(a,0x40) = (func_8009A450() & 0x1F) + 0x20;
            a[5]++;
        }
        break;
    case 1:
        if (--H(a,0x40) < 0) {
            a[5] = 0;
        }
        break;
    case 2:
        if (func_80041438(a, a[0x46] << 4, a[0x47]) != 0) {
            a[5] = 0;
        }
        break;
    case 3:
        W(a,0x30) += H(a,0x4A) << 8;
        H(a,0x4A) += H(a,0x50);
        t = D_8013F4B4[a[3]];
        if (t[1] <= H(a,0x32)) {
            H(a,0x32) = t[1];
            func_80077C40(a, D_80142108, 4);
            a[5] = 0;
        }
        break;
    }
}

#define FU(p, o) (*(u16 *)((p) + (o)))
#define FS(p, o) (*(s16 *)((p) + (o)))
#define FW(p, o) (*(s32 *)((p) + (o)))
s32 func_80132DE4(u8 *a, s16 x, s16 z, s32 flags)
{
    s32 done;

    switch (a[6]) {
    case 0:
        if (!(flags & 0x80) && !(func_8009A450() & 3)) {
            func_80074590(0x8A, 0, -0x14);
            FS(a, 0x4A) = -0x2800;
            FS(a, 0x50) = 0x380;
            func_80077C40(a, D_80142108, 3);
            a[6] = 1;
        } else {
            a[6] = 2;
        }
        break;
    case 1:
        FW(a, 0x30) += FS(a, 0x4A) << 8;
        FU(a, 0x4A) += FU(a, 0x50);
        if (FS(a, 0x32) >= -0x2F8E) {
            FS(a, 0x32) = -0x2F8E;
            a[6]++;
        }
        break;
    case 2:
        FS(a, 0x60) = func_80085690(FS(a, 0x36) - z, x - FS(a, 0x2E)) & 0xFFF;
        func_80077C40(a, D_80142108, 1);
        a[6]++;
        break;
    case 3:
        if (func_80041438(a, FS(a, 0x60), 0x100)) {
            func_80077C40(a, D_80142108, 2);
            FS(a, 0x48) = func_80083F50(FS(a, 0x60)) >> 4;
            FS(a, 0x4C) = -func_80083E80(FS(a, 0x60)) >> 4;
            FS(a, 0x44) = 0x1800;
            a[6]++;
        }
        break;
    case 4:
        if (!(D_1F80017C_0fe7 & 7)) {
            func_80074590(0x89, 0, -0x14);
        }
        FW(a, 0x2C) += FS(a, 0x48) * FS(a, 0x44);
        FW(a, 0x34) += FS(a, 0x4C) * FS(a, 0x44);
        done = 0;
        if (!(flags & 2)) {
            if (!(flags & 1)) {
                done = FS(a, 0x2E) >= x;
            } else {
                if (FS(a, 0x2E) <= x) {
                    done = 1;
                }
            }
        } else {
            if (!(flags & 1)) {
                if (FS(a, 0x36) >= z) {
                    done = 1;
                }
            } else {
                if (FS(a, 0x36) <= z) {
                    done = 1;
                }
            }
        }
        if (done) {
            FS(a, 0x2E) = x;
            FS(a, 0x36) = z;
            func_80077C40(a, D_80142108, 1);
            FS(a, 0x60) = func_80085690(FS(a, 0x36) - D_1F800164_d75f, D_1F800160_71b4 - FS(a, 0x2E)) & 0xFFF;
            a[6]++;
        }
        break;
    case 5:
        if (func_80041438(a, FS(a, 0x60), 0x100)) {
            func_80077C40(a, D_80142108, 0);
            return 1;
        }
        break;
    }
    return 0;
}

void func_8013311C(u8 *a) {
    switch (a[5]) {
    case 0:
        if ((u32)(D_1F800160_3621 - 0x2E7C) < 0x15F) {
            if (!(D_800E7FFE & 0x200)) {
                a[6] = 0;
                a[5]++;
            }
        }
        break;
    case 1:
        if (func_80132DE4(a, 0x2BCD, 0x4619, 3)) {
            S_c10a(a, 0x40) = 0;
            a[5]++;
        }
        break;
    case 2:
        func_80041438(a, func_80085690(S_c10a(a, 0x36) - *(s16 *)&D_1F800164_7d8c, *(s16 *)&D_1F800160_3621 - S_c10a(a, 0x2E)) & 0xFFF, 0x100);
        if ((u32)(D_1F800160_3621 - 0x2E7C) >= 0x15F) {
            if (++S_c10a(a, 0x40) >= 0x5A) {
                a[6] = 0;
                a[5]++;
            }
        } else {
            S_c10a(a, 0x40) = 0;
        }
        break;
    case 3:
        if ((u32)(D_1F800160_3621 - 0x2E7C) < 0x15F) {
            a[6] = 0;
            a[5] = 1;
        } else if (func_80132DE4(a, 0x2DAD, 0x4749, 0x82)) {
            a[5] = 0;
        }
        break;
    }
}

void func_801332B0(u8 *a)
{
    s16 x;

    switch (a[5]) {
    case 0:
        if (D_800E7FFE & 0x200) {
            break;
        }
        x = D_1F800160_71b4;
        if (x >= 0x3070) {
            if (x >= 0x3139) {
                break;
            }
        } else if (x < 0x300C) {
            break;
        }
        a[6] = 0;
        a[5]++;
        break;
    case 1:
        if (func_80132DE4(a, 0x301D, 0x49D9, 1)) {
            a[5]++;
        }
        break;
    case 2:
        if (D_800E7FFE & 0x200) {
            break;
        }
        x = D_1F800160_71b4;
        if (x >= 0x2E7C) {
            if (x >= 0x2F45) {
                break;
            }
        } else if (x < 0x2E2C) {
            break;
        }
        a[6] = 0;
        a[5]++;
        break;
    case 3:
        if (func_80132DE4(a, 0x31C8, 0x46CF, 0)) {
            a[5] = 0;
        }
        break;
    }
}

extern u8 D_8013BA14[];
void f_UpdateReturnedKujaraInteriorActor(u8 *a)
{
    u8 *g;
    s16 *t;

    switch (a[4]) {
    case 0:
        g = D_800ECF58;
        if (func_800519E0(a, 5, *(s32 *)(g + 0x74), D_8013BA14) == 0) {
            *(s32 *)(a + 0x3C) = *(s32 *)(g + 0x80);
        }
        a[3] -= 0x32;
        t = D_8013F4B4[a[3]];
        *(s16 *)(a + 0x2E) = t[0];
        *(s16 *)(a + 0x32) = t[1];
        *(s16 *)(a + 0x36) = t[2];
        func_80077C40(a, D_80142108, 4);
        *(s16 *)(a + 0x58) = 0;
        *(s16 *)(a + 0x56) = 0;
        *(s16 *)(a + 0x54) = 0;
        a[4]++;
        break;
    case 1:
        if (D_800BF816 == 0) {
            a[4] = 3;
            break;
        }
        if (func_8007778C(a) == 0) {
            break;
        }
        switch (a[3]) {
        case 0:
        case 1:
        case 2:
            func_80132BE4(a);
            break;
        case 3:
            func_8013311C(a);
            break;
        case 4:
            func_801332B0(a);
            break;
        }
        func_80076D68(a);
        func_800518FC(a);
        break;
    case 2:
        break;
    case 3:
        func_8007A624(a);
        break;
    }
}

u8 *func_801335A0(void *a0, u8 a1)
{
    u8 *r = func_80072DDC(0, 3, 3, 0x10);

    if (r) {
        *(void **)(r + 0x1C) = f_UpdateReturnedKujaraInteriorActor;
        r[3] = a1;
        *(void **)(r + 0x10) = a0;
        r[0x28] |= 0x80;
    }
    return r;
}

void f_UpdateKujaraWashingLaunchTriggerActor(u8 *a)
{
    u8 *g;

    switch (a[4]) {
    case 0:
        if (func_80051B70(a, 0xC, 7) != 0) {
            break;
        }
        a[4]++;
        if (!(D_800BF9C3 & 0x80)) {
            a[0x5E] = 0;
            break;
        }
        a[0x5E] = 1;
        *(s16 *)(a + 0x60) = *(s16 *)(a + 0x32);
        *(s16 *)(a + 0x62) = *(s16 *)(a + 0x32) = *(s16 *)(a + 0x32) - 0x3E8;
        break;
    case 1:
        a[1] = 1;
        switch (a[0x5E]) {
        case 0:
            break;
        case 1:
            switch (a[5]) {
            case 2:
                break;
            case 0:
                if ((D_800BF9C9 >> a[3]) & 1) {
                    a[5] = 1;
                    *(s16 *)(a + 0x4A) = 0x6000;
                } else {
                    a[1] = 0;
                }
                break;
            case 1:
                *(s32 *)(a + 0x30) += *(s16 *)(a + 0x4A) << 8;
                if (*(s16 *)(a + 0x32) > *(s16 *)(a + 0x60)) {
                    *(s16 *)(a + 0x32) = *(s16 *)(a + 0x60);
                    a[5]++;
                    g = (u8 *)&D_800BF870;
                    g[0x159] |= 0x80;
                    func_80074590(0x91, 0, 0);
                }
                break;
            }
            break;
        }
        func_800517F8(a);
        break;
    case 2:
        break;
    case 3:
        func_8007A624(a);
        break;
    }
}

void func_801337BC(u8 *a) {
    switch (a[4]) {
    case 0:
        if (func_80051B70(a, 0xC, 0) == 0) {
            a[4]++;
            a[0xD] |= 4;
            M2C_FIELD(a, u8 **, 0xC0)[0x3F] = 0x10;
        }
        break;
    case 1:
        a[1] = 1;
        func_800517F8(a);
        break;
    case 2:
        break;
    case 3:
        func_8007A624(a);
        break;
    }
}

void func_80133878(u8 *a)
{
    u8 *o = PP(a, 0x10);

    switch (a[4]) {
    case 0:
        a[4] = 1;
        a[0xB] = 0x14;
        break;
    case 1:
        if ((a[1] = o[1]) != 0) {
            H(a, 0x60) = UH(o, 0x2E);
            H(a, 0x62) = UH(o, 0x32);
            H(a, 0x64) = UH(o, 0x36) - 8;
            H(a, 0x66) = UH(o, 0x2E);
            H(a, 0x68) = UH(o, 0x32);
            H(a, 0x6A) = UH(o, 0x36) + 8;
            H(a, 0x6C) = UH(o, 0x60);
            H(a, 0x6E) = UH(o, 0x62);
            H(a, 0x70) = UH(o, 0x64) - 8;
            H(a, 0x72) = UH(o, 0x60);
            H(a, 0x74) = UH(o, 0x62);
            H(a, 0x76) = UH(o, 0x64) + 8;
        }
        break;
    case 2:
        break;
    case 3:
        func_8007A624(a);
        break;
    }
}

u8 *func_801339A4(void *parent)
{
    u8 *p = func_80072DDC(0, 0, 3, 0x18);

    if (p != NULL) {
    *(void **)(p + 0x1C) = func_80133878;
    p[3] = 0;
    *(void **)(p + 0x10) = parent;
    *(s32 *)(p + 0x3C) = D_800ECF80;
    func_80077B38(p, D_80140E40_ebd8, 9);
    p[0xD] = 0;
    *(s16 *)(p + 0x5C) = 0;
    *(s16 *)(p + 0x5A) = 0;
    p[0x47] = 0;
    p[8] = 0;
        return p;
    }
    return NULL;
}

typedef struct { u16 x, y, z; } PtMarker;
extern PtMarker D_8013F4D4[];
void f_UpdateWhosTheLiarRoundMarkerMotion(u8 *a)
{
    PtMarker *p;
    PtMarker *q;
    u8 *o;
    s16 dx;
    s16 dz;
    s32 ang;
    s16 d;

    p = &D_8013F4D4[H(a, 0x80)];
    q = &D_8013F4D4[H(a, 0x82)];
    o = *(u8 **)(a + 0x10);
    switch (a[5]) {
    case 0:
        if (o[0xBF] != 0) {
            UH(a, 0x2E) = p->x;
            UH(a, 0x32) = p->y;
            UH(a, 0x36) = p->z;
            dz = q->z - p->z;
            dx = q->x - p->x;
            ang = func_80085690(dz, dx) & 0xFFF;
            H(a, 0x48) = func_80083F50(ang) >> 4;
            H(a, 0x4C) = func_80083E80(ang) >> 4;
            H(a, 0x4A) = func_80084080(dx * dx + dz * dz);
            H(a, 0x44) = (H(a, 0x4A) << 8) / o[0xBF];
            a[5]++;
        }
        break;
    case 1:
        func_8007778C(a);
        *(s32 *)(a + 0x2C) += H(a, 0x48) * H(a, 0x44);
        *(s32 *)(a + 0x34) += H(a, 0x4C) * H(a, 0x44);
        dx = q->x - UH(a, 0x2E);
        dz = q->z - UH(a, 0x36);
        d = func_80084080(dx * dx + dz * dz);
        UH(a, 0x32) = q->y - (func_80083E80((0x800 / H(a, 0x4A)) * (H(a, 0x4A) - d)) >> 4);
        if (o[0xBF] == 0) {
            a[4] = 3;
        }
        break;
    }
}

extern s32 D_800ECF80;
extern M2C_UNK D_80140E40;
void f_UpdateWhosTheLiarRoundMarkerActor(void *arg0) {
    u8 temp_v1;

    temp_v1 = M2C_FIELD(arg0, u8 *, 4);
    switch (temp_v1) {                              /* irregular */
    case 0:
        M2C_FIELD(arg0, s32 *, 0x3C) = (s32) D_800ECF80;
        func_80077B38(arg0, &D_80140E40, M2C_FIELD(arg0, u8 *, 3) + 0x14);
        M2C_FIELD(arg0, s8 *, 0xB) = 0x11;
        M2C_FIELD(arg0, s16 *, 0x7E) = 0x1800;
        M2C_FIELD(arg0, s16 *, 0x7C) = 0x1800;
        M2C_FIELD(arg0, s16 *, 0x7A) = 0x1800;
        M2C_FIELD(arg0, s8 *, 0xD) = 0;
        M2C_FIELD(arg0, s16 *, 0x5C) = 0;
        M2C_FIELD(arg0, s8 *, 0x47) = 0;
        M2C_FIELD(arg0, s16 *, 0x5A) = 0;
        M2C_FIELD(arg0, s8 *, 8) = 0xA;
        M2C_FIELD(arg0, u8 *, 4) = (u8) (M2C_FIELD(arg0, u8 *, 4) + 1);
        return;
    case 1:
        f_UpdateWhosTheLiarRoundMarkerMotion(arg0);
        return;
    case 3:
        func_8007A624(arg0);
        /* fallthrough */
    case 2:
        return;
    }
}

extern void f_UpdateWhosTheLiarRoundMarkerActor();
u8 *f_SpawnWhosTheLiarRoundMarkerActor(u8 *o, u8 k, u8 x, u8 y) {
    u8 *e = func_8007A980(0, 3, 1);
    if (e != NULL) {
        switch (k) {
        case 8:
            e[3] = 0;
            break;
        case 2:
            e[3] = 1;
            break;
        case 4:
            e[3] = 2;
            break;
        case 1:
            e[3] = 3;
            break;
        }
        H(e, 0x80) = x;
        H(e, 0x82) = y;
        *(void (**)())(e + 0x1C) = f_UpdateWhosTheLiarRoundMarkerActor;
        P(e, 0x10) = o;
        e[0x28] |= 0x80;
    }
    return e;
}

extern u8 D_800BFA08;
void func_8013466C(void *arg0);
void func_8011318C(s32 i);
void func_80114838(s32 i);
u8 *func_80133E8C(u8 *a, s16 k)
{
    u8 *e = NULL;
    s32 f = 0;

    switch (k) {
    case 4 ... 6:
        if (!((D_800BF9C4 >> (k - 4)) & 1)) {
            e = func_8007A980(3, 2, 0);
            f = 0x80;
        }
        break;
    case 12 ... 15:
        if (((s32 (*)(s32))func_80114838)(a[0x5E]) != 0) {
            break;
        }
    case 8 ... 11:
        e = func_8007A980(3, 2, 0);
        f = 0x80;
        break;
    case 16 ... 20:
        if (((s32 (*)(s32))func_8011318C)(a[0x5E]) == 0) {
            e = func_8007A980(0, 2, 0);
        }
        break;
    case 24:
        if (D_800BF870.pad1[0x3C] == 1) {
            if (!(D_800BF870.pad1[0x197] & 2)) {
                e = func_8007A980(0, 2, 0);
            }
        }
        break;
    case 25:
        if (!(D_800BFA08 & 4)) {
            e = func_8007A980(0, 2, 0);
        }
        break;
    case 26:
        if (!(D_800BFA08 & 8)) {
            e = func_8007A980(0, 2, 0);
        }
        break;
    }
    if (e != NULL) {
        e[2] = 0x37;
        e[3] = k | f;
        *(void **)(e + 0x1C) = func_8013466C;
        e[0x5E] = a[0x5E];
        *(u8 **)(e + 0x10) = a;
    }
    return e;
}

typedef struct { s32 x, y, z; } Pos4000;
typedef struct { s16 a, b, c, d; } Ent4000;
extern s32 D_8013F4E8[];
extern s32 D_8013F4F8[];
extern s32 D_800ECF58_a4fb[];
extern u8 D_80017334[];
extern Ent4000 D_800A29CC[];
#define COPYPOS(a, b) \
    (a)[0x2A] = (b)[0x2A]; \
    *(Pos4000 *)((a) + 0x2C) = *(Pos4000 *)((b) + 0x2C); \
    func_8004766C(a); \
    func_80049760(a); \
    if ((a)[3] & 0x80) { \
        s16 t_ = D_1F8001A0; \
        H(a, 0x58) = 0; \
        H(a, 0x54) = 0; \
        H(a, 0x56) = t_; \
    } else { \
        H(a, 0x5A) = 0; \
        H(a, 0x58) = 0; \
        H(a, 0x56) = 0; \
        H(a, 0x54) = 0; \
    }
void func_80134000(u8 *a, u8 *b)
{
    u8 k;
    s32 *def;

    H(a, 0x64) = 0;
    H(a, 0x62) = 0;
    H(a, 0x60) = 0;
    a[0xBE] = 0;
    switch (k = a[3] & 0x1F) {
    case 4:
    case 5:
    case 6:
        def = D_8013F4E8;
        if (func_800519E0(a, def[0], D_800ECF58_a4fb[def[1]], def[2]) != 0) {
            a[4] = 3;
        } else {
            W(a, 0x3C) = D_800ECF58_a4fb[def[3]];
            COPYPOS(a, b)
        }
        func_80077C40(a, D_80142108, 0);
        break;
    case 8:
    case 9:
    case 10:
    case 11:
        def = D_8013F4F8;
        if (func_800519E0(a, def[0], D_800ECF58_a4fb[def[1]], def[2]) != 0) {
            a[4] = 3;
        } else {
            W(a, 0x3C) = D_800ECF58_a4fb[def[3]];
            COPYPOS(a, b)
        }
        if (k < 10) {
            H(a, 0x70) = 0;
            func_80077C40(a, D_80141E14_7ad9, 2);
        } else {
            H(a, 0x70) = 2;
            func_80077C40(a, D_80141E14_7ad9, 0);
        }
        if (k & 1) {
            a[0xBE] = 1;
            H(a, 0x56) = (H(a, 0x56) + 0x800) & 0xFFF;
        }
        break;
    case 12:
    case 13:
    case 14:
    case 15:
        H(a, 0x62) = 0x50;
        if (func_80040410(a, k - 0xC) == 0) {
            a[4] = 3;
            break;
        }
        COPYPOS(a, b)
        break;
    case 16:
    case 17:
    case 18:
    case 19:
        W(a, 0x3C) = D_800ECF58_a4fb[0];
        func_80077B38(a, D_80017334, 0);
        a[0xD] = 0;
        a[0xB] = 0x10;
        H(a, 0x5A) = 0;
        COPYPOS(a, b)
        a[0xB] = 0x11;
        H(a, 0x7A) = H(a, 0x7C) = H(a, 0x7E) = 0x1300;
        a[0xD] |= 1;
        H(a, 0x5C) = D_800A29CC[k - 0x10].b;
        break;
    case 20:
        W(a, 0x3C) = D_800ECF58_a4fb[0];
        func_80077B38(a, D_80017334, 0xBD);
        a[0xD] = 0;
        a[0xB] = 0x10;
        H(a, 0x5A) = 0;
        COPYPOS(a, b)
        break;
    case 24:
        W(a, 0x3C) = D_800ECF80;
        func_80077B38(a, D_80140E40_ebd8, 7);
        a[0xD] = 0;
        a[0xB] = 0x10;
        H(a, 0x5A) = 0;
        COPYPOS(a, b)
        break;
    case 25:
        W(a, 0x3C) = D_800ECF80;
        func_80077B38(a, D_80140E40_ebd8, 2);
        a[0xD] = 0;
        a[0xB] = 0x10;
        H(a, 0x5A) = 0;
        COPYPOS(a, b)
        break;
    case 26:
        W(a, 0x3C) = D_800ECF80;
        func_80077B38(a, D_80140E40_ebd8, 6);
        a[0xD] = 0;
        a[0xB] = 0x10;
        H(a, 0x5A) = 0;
        COPYPOS(a, b)
        break;
    }
}

extern void func_8011E870();
extern void f_UpdateKujaraSummitQuestPickupActor();
void func_801344F4(u8 *a) {
    u8 *p;
    a[3] &= 0x1F;
    if (a[3] == 0) {
        return;
    }
    p = *(u8 **)(a + 0x10);
    W(a, 4) = 0;
    U(a, 0x2E) = U(p, 0x2E) + U(a, 0x60);
    U(a, 0x32) = U(p, 0x32) + U(a, 0x62);
    U(a, 0x36) = U(p, 0x36) + U(a, 0x64);
    a[0x2A] = p[0x2A];
    S_c10a(a, 0x58) = 0;
    switch (a[3]) {
    case 4:
    case 5:
    case 6:
        a[2] = 0x2E;
        a[0xC] = 2;
        W(a, 0x1C) = (s32)func_8011E870;
        a[3] -= 4;
        a[0x28] |= 0x80;
        break;
    case 8:
    case 9:
    case 10:
    case 11:
        func_8011C988(a);
        break;
    case 12:
    case 13:
    case 14:
    case 15:
        a[3] -= 0xC;
        func_80114874(a, a[0x5E]);
        break;
    case 16:
    case 17:
    case 18:
    case 19:
    case 20:
        func_801131E0(a, a[0x5E]);
        break;
    case 24:
        a[2] = 3;
        a[3] = 1;
        a[0xC] = 5;
        W(a, 0x1C) = (s32)f_UpdateKujaraSummitQuestPickupActor;
        break;
    case 25:
        a[2] = 3;
        a[3] = 2;
        a[0xC] = 5;
        W(a, 0x1C) = (s32)f_UpdateKujaraSummitQuestPickupActor;
        break;
    case 26:
        a[2] = 3;
        a[3] = 3;
        a[0xC] = 5;
        W(a, 0x1C) = (s32)f_UpdateKujaraSummitQuestPickupActor;
        break;
    default:
        a[4] = 3;
        break;
    }
}

void func_8013466C(void *arg0) {
    u8 temp_v1;
    void *temp_s1;

    temp_v1 = M2C_FIELD(arg0, u8 *, 4);
    temp_s1 = M2C_FIELD(arg0, void **, 0x10);
    switch (temp_v1) {                              /* irregular */
    case 0:
        func_80134000(arg0, temp_s1);
        M2C_FIELD(arg0, u8 *, 4) = (u8) (M2C_FIELD(arg0, u8 *, 4) + 1);
        return;
    case 1:
        M2C_FIELD(arg0, s16 *, 0x2E) = (s16) (M2C_FIELD(temp_s1, u16 *, 0x2E) + M2C_FIELD(arg0, u16 *, 0x60));
        M2C_FIELD(arg0, s16 *, 0x32) = (s16) (M2C_FIELD(temp_s1, u16 *, 0x32) + M2C_FIELD(arg0, u16 *, 0x62));
        M2C_FIELD(arg0, s16 *, 0x36) = (s16) (M2C_FIELD(temp_s1, u16 *, 0x36) + M2C_FIELD(arg0, u16 *, 0x64));
        if (func_800777FC(arg0) != 0) {
            if (M2C_FIELD(arg0, u8 *, 3) & 0x80) {
                if (M2C_FIELD(arg0, u8 *, 0xBE) == 0) {
                    M2C_FIELD(arg0, u16 *, 0x58) = (u16) M2C_FIELD(temp_s1, u16 *, 0x58);
                } else {
                    M2C_FIELD(arg0, u16 *, 0x58) = (u16) (-(s32) M2C_FIELD(temp_s1, u16 *, 0x58) & 0xFFF);
                }
                func_800517F8(arg0);
                return;
            }
            M2C_FIELD(arg0, u16 *, 0x5A) = (u16) M2C_FIELD(temp_s1, u16 *, 0x58);
            return;
        }
        return;
    case 2:
        func_800777FC(arg0);
        func_801344F4(arg0);
        return;
    case 3:
        func_8007A624(arg0);
        break;
    }
}

void func_801347C0(u8 *a, u8 *b)
{
    a[0x2A] = b[0x2A];
    *(V3 *)(a + 0x2C) = *(V3 *)(b + 0x2C);
    func_8004766C(a, b);
    func_80049760(a);
    if (a[3] & 0x80) {
        s16 v = D_1F8001A0;
        *(s16 *)(a + 0x58) = 0;
        *(s16 *)(a + 0x54) = 0;
        *(s16 *)(a + 0x56) = v;
    } else {
        *(s16 *)(a + 0x5A) = 0;
        *(s16 *)(a + 0x58) = 0;
        *(s16 *)(a + 0x56) = 0;
        *(s16 *)(a + 0x54) = 0;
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
extern void *D_800BF544;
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
extern void *D_800BF544;
#define T2_rtpt() __asm__ volatile(".word 0x4A280030")
#define T2_nclip() __asm__ volatile(".word 0x4B400006")
#define T2_stflg(r0) __asm__ volatile("cfc2 $12, $31;" "nop;" "sw $12, 0( %0 )" : : "r"(r0) : "$12", "memory")
#define T2_stopz(r0) __asm__ volatile("swc2 $24, 0( %0 )" : : "r"(r0) : "memory")
#define T2_stotz(r0) __asm__ volatile("swc2 $7, 0( %0 )" : : "r"(r0) : "memory")
#define T2_stsz1(r0) __asm__ volatile("swc2 $17, 0( %0 )" : : "r"(r0) : "memory")
#define T2_stsz2(r0) __asm__ volatile("swc2 $18, 0( %0 )" : : "r"(r0) : "memory")
#define T2_stsz3(r0) __asm__ volatile("swc2 $19, 0( %0 )" : : "r"(r0) : "memory")
extern void *D_800BF544;
u32 *func_8013484C(u32 *f, u32 *ot, s32 n)
{
    s32 sz[3];
    s32 *otz = (s32 *)0x1F800004;
    T2PolyGT3 *p = D_800BF544;
    s32 *flg = (s32 *)0x1F800000;
    u32 c;
    u32 mode;
    s32 b, e;
    u32 *o;

    for (; n-- != 0; f += 9) {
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
                    T2_stsz1(&sz[0]);
                    T2_stsz2(&sz[1]);
                    T2_stsz3(&sz[2]);
                    switch (mode & 3) {
                    case 1:
                    case 3:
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
                        *otz = e >> 2;
                        break;
                    case 2:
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
                        *otz = e >> 2;
                        continue;
                    default:
                        T2_avsz3();
                        T2_stotz(otz);
                        break;
                    }
                    if ((u32)(*otz + 399) < 439) {
                        *otz = 40;
                    }
                    e = *otz >> 10;
                    *otz = (*otz >> e) + (e << 9);
                    if ((u32)(*otz - 4) >= 0x7FC) {
                        *otz = -1;
                    }
                    __asm__ volatile("");
                    if (mode & 4) {
                        *otz -= 10;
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
    }
    D_800BF544 = p;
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
extern s32 D_80143D2C;
extern s32 D_1F800080_e4a3;
extern s32 D_1F800084;
extern s32 D_1F800088;
u32 *func_80134B74(u32 *f, u32 *ot, s32 n)
{
    s32 sz[4];
    u32 k;
    s32 *otz = (s32 *)0x1F800004;
    T2PolyGT4 *p = D_800BF544;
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
                        T2_stsz0(&sz[0]);
                        T2_stsz1(&sz[1]);
                        T2_stsz2(&sz[2]);
                        T2_stsz3(&sz[3]);
                        k = c >> 24;
                        switch (k & 3) {
                        case 1:
                        case 3:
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
                            break;
                        case 2:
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
                            goto next;
                        default:
                            T2_avsz4();
                            T2_stotz(otz);
                            break;
                        }
                        if ((u32)(*otz + 0x18F) < 0x1B7) {
                            *otz = 0x28;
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
                        if (k & 4) {
                            *otz -= 10;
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
    D_800BF544 = p;
    return f;
}

typedef struct { s16 x, y, w, h; } PalRect;
extern void func_80081278();
extern void func_80081218();
extern s32 func_80080F6C();
s32 func_80134F1C(s32 x, s32 y, s32 dx, s32 dy, s32 s) {
    PalRect rect;
    u16 buf[16];
    s32 i;
    u16 c, r, g, b;
    u16 stp;

    rect.x = x;
    rect.y = y;
    rect.w = 16;
    rect.h = 1;
    func_80081278(&rect, buf);
    func_80080F6C(0);
    for (i = 0; i < 16; i++) {
        c = buf[i];
        stp = c & 0x8000;
        if (c != 0) {
            r = c & 0x1F;
            g = (c >> 5) & 0x1F;
            b = (c >> 10) & 0x1F;
            if (stp) {
                r <<= 5;
                g <<= 5;
                b <<= 5;
            } else {
                r = r * (32 - s) + s * 25;
                g = g * (32 - s) + s * 25;
                { s32 t = b * (32 - s); b = t + s * 25; }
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
    func_80081218(&rect, buf);
    return func_80080F6C(0);
}

extern u8 D_8013F510[];
void func_801350B4(void)
{
    s32 i;
    s32 j;
    s16 k;
    s16 x;
    u8 c;
    s16 k_f;

    if (D_800BFE56 & 0x20) {
        return;
    }
    for (i = 0; i < 16; i++) {
        k = 0x100;
        j = 0xB2;
        x = ((i & 0xF) << 4) + 0x280;
        c = D_8013F510[i];
        for (; j < 0x100; j++, k++) {
            func_80134F1C(0x2F0, j, x, k, c);
        }
    }
    for (i = 0; i < 16; i++) {
        k_f = 0x180;
        j = 0x1B4;
        x = ((i & 0xF) << 4) + 0x280;
        c = D_8013F510[i];
        for (; j < 0x200; j++, k_f++) {
            func_80134F1C(0x230, j, x, k_f, c);
        }
    }
}

typedef struct {
    s16 x, y, w, h;
} Rect51DC;
typedef struct { unsigned addr : 24; unsigned len : 8; } PTag51DC;
typedef struct {
    PTag51DC tag;
    u32 code[5];
} Move51DC;
extern Move51DC *D_800BF544_263a;
extern u32 *D_800ED8C8_065b;
#define setaddr_(p, _addr) (((PTag51DC *)(p))->addr = (u32)(_addr))
#define getaddr_(p) (u32)(((PTag51DC *)(p))->addr)
#define ADDPRIM(ot, p) setaddr_(p, getaddr_(ot)), setaddr_(ot, p)
void func_801351DC(void)
{
    Rect51DC r;
    Move51DC *p;
    Move51DC *q;
    s32 i;
    s32 j;

    for (i = 0; i < 0x10; i++) {
        r.x = (((i * 3) / 4) & 0xF) * 16 + 0x280;
        p = D_800BF544_263a;
        r.y = 0x100;
        r.w = 0x10;
        r.h = 0x4E;
        func_80083CE0(p, &r, 0x2F0, 0xB2);
        D_800BF544_263a = p + 1;
        j = i * 0x30 + 0x100;
        ADDPRIM(&D_800ED8C8_065b[j], p);
        r.x = (((i * 3) / 4) & 0xF) * 16 + 0x280;
        r.y = 0x180;
        r.w = 0x10;
        r.h = 0x4C;
        func_80083CE0(p + 1, &r, 0x230, 0x1B4);
        D_800BF544_263a = p + 2;
        ADDPRIM(&D_800ED8C8_065b[j], p + 1);
    }
    q = D_800BF544_263a;
    r.x = 0x370;
    r.y = 0x100;
    r.w = 0x10;
    r.h = 0x4E;
    func_80083CE0(q, &r, 0x2F0, 0xB2);
    D_800BF544_263a = q + 1;
    ADDPRIM(&D_800ED8C8_065b[0x7FF], q);
    r.x = 0x370;
    r.y = 0x180;
    r.w = 0x10;
    r.h = 0x4C;
    func_80083CE0(q + 1, &r, 0x230, 0x1B4);
    D_800BF544_263a = q + 2;
    ADDPRIM(&D_800ED8C8_065b[0x7FF], q + 1);
}

extern s16 D_1F800162;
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
#define T2_lddp(r0) __asm__ volatile("mtc2 %0, $8" : : "r"(r0))
#define T2_ldrgb(r0) __asm__ volatile("mtc2 %0, $6" : : "r"(r0))
#define T2_dpcs() __asm__ volatile("nop; nop; .word 0x4A780010")
#define T2_strgb(r0) __asm__ volatile("swc2 $22, 0( %0 )" : : "r"(r0) : "memory")
u32 *func_8013544C(u32 *f, u32 *ot, s32 n, s32 dp)
{
    s32 rgb;
    T2PolyGT3 *p = D_800BF544;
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
                    T2_stsz3(&D_1F80008C);
                    mode = (c >> 24) & 3;
                    switch (mode) {
                    case 1:
                    case 3:
                        if (D_1F800084 > D_1F800088) {
                            b = D_1F80008C;
                            if (b < D_1F800084) {
                                b = D_1F800084;
                            }
                            *otz = b >> 2;
                        } else {
                            b = D_1F80008C;
                            if (b < D_1F800088) {
                                b = D_1F800088;
                            }
                            *otz = b >> 2;
                        }
                        break;
                    case 2:
                        if (D_1F800084 < D_1F800088) {
                            b = D_1F80008C;
                            if (D_1F800084 < b) {
                                b = D_1F800084;
                            }
                            *otz = b >> 2;
                        } else {
                            b = D_1F80008C;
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
                            d0 = func_80078240(((s16 *)f)[8] - D_1F800160_71b4, ((s16 *)f)[9] - D_1F800162, ((s16 *)f)[10] - D_1F800164_d75f) * 2;
                            d1 = func_80078240(((s16 *)f)[12] - D_1F800160_71b4, ((s16 *)f)[13] - D_1F800162, ((s16 *)f)[11] - D_1F800164_d75f) * 2;
                            d2 = func_80078240(((s16 *)f)[14] - D_1F800160_71b4, ((s16 *)f)[15] - D_1F800162, ((s16 *)f)[16] - D_1F800164_d75f) * 2;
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
    D_800BF544 = p;
    return f;
}

extern s32 D_1F800090_3460;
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
u32 *func_8013590C(u32 *f, u32 *ot, s32 n, s32 dp)
{
    s32 rgb;
    T2PolyGT4 *p = D_800BF544;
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
                        T2_stsz2(&D_1F80008C);
                        T2_stsz3(&D_1F800090_3460);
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
                            b = D_1F800090_3460;
                            if (b < D_1F80008C) {
                                b = D_1F80008C;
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
                            b = D_1F800090_3460;
                            if (D_1F80008C < b) {
                                b = D_1F80008C;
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
                                d0 = func_80078240(((s16 *)f)[10] - D_1F800160_71b4, ((s16 *)f)[11] - D_1F800162, ((s16 *)f)[12] - D_1F800164_d75f) * 2;
                                d1 = func_80078240(((s16 *)f)[14] - D_1F800160_71b4, ((s16 *)f)[15] - D_1F800162, ((s16 *)f)[13] - D_1F800164_d75f) * 2;
                                d2 = func_80078240(((s16 *)f)[16] - D_1F800160_71b4, ((s16 *)f)[17] - D_1F800162, ((s16 *)f)[18] - D_1F800164_d75f) * 2;
                                d3 = func_80078240(((s16 *)f)[20] - D_1F800160_71b4, ((s16 *)f)[21] - D_1F800162, ((s16 *)f)[19] - D_1F800164_d75f) * 2;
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
    D_800BF544 = p;
    return f;
}

typedef struct {
    s16 x, y, w, h;
} RECT16;
void func_80135ED8(RECT16 *a) {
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
            func_80081278(&r, buf);
            func_80080F6C(0);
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
            func_80081218(&r, buf);
            func_80080F6C(0);
            r.y++;
        }
    }
}

typedef struct { s16 m[3][3]; s32 t[3]; } Mat;
extern u8 D_800BF918;
extern Mat D_1F8000F8;
u32 *func_80134B74();
#define gte_ldfcdir(r0, r1, r2) __asm__ volatile("ctc2	%0, $21;" "ctc2	%1, $22;" "ctc2	%2, $23" : : "r"(r0), "r"(r1), "r"(r2))
void func_8013606C(u8 *a)
{
    u8 *g;
    u16 *i;
    u16 *end;
    u32 *tbl;
    u32 *ot;
    u32 *m;
    u32 w;
    u32 *ot_f;
    u32 *m_f;
    u32 w_f;
    u32 *ot_g;
    u32 *m_g;
    u32 w_g;

    if (a[6] == 0) {
        return;
    }
    gte_SetRotMatrix(&D_1F8000F8);
    gte_SetTransMatrix(&D_1F8000F8);
    g = (u8 *)&D_800BF870;
    if (g[3]) {
        i = (u16 *)(a + 0x10);
        end = (u16 *)(a + 0x10 + a[6] * 2);
        tbl = *(u32 **)(a + 0xC);
        ot = D_800ED8C8_065b;
        gte_ldfcdir(0, 0, 0);
        for (; i < end; i++) {
            m = tbl + *i;
            w = *m;
            func_8013590C(func_8013544C(m + 1, ot, w & 0xFFFF, 0), ot, w >> 16, 0);
        }
    } else {
        gte_ldfcdir(0x800, 0x800, 0x800);
        i = (u16 *)(a + 0x10);
        if ((*(u16 *)(g + 0x5E6) & 0x20) || D_800E7EAA >= 12) {
            end = (u16 *)(a + 0x10 + a[6] * 2);
            tbl = *(u32 **)(a + 0xC);
            ot_f = D_800ED8C8_065b;
            for (; i < end; i++) {
                m_f = tbl + *i;
                w_f = *m_f;
                m_f = func_8013484C(m_f + 1, ot_f, w_f & 0xFF);
                w_f >>= 16;
                func_80134B74(m_f, ot_f, w_f & 0xFF);
            }
        } else {
            end = (u16 *)(a + 0x10 + a[6] * 2);
            tbl = *(u32 **)(a + 0xC);
            ot_g = D_800ED8C8_065b;
            for (; i < end; i++) {
                m_g = tbl + *i;
                w_g = *m_g;
                m_g = func_8013AC90(m_g + 1, ot_g, w_g & 0xFF);
                w_g >>= 16;
                f_UpdateThreeSistersCutsceneActorC(m_g, ot_g, w_g & 0xFF);
            }
            func_801351DC();
        }
    }
}

extern s16 *D_1F80028C;
#define gte_ldfcdir(r0, r1, r2) __asm__ volatile("ctc2	%0, $21;" "ctc2	%1, $22;" "ctc2	%2, $23" : : "r"(r0), "r"(r1), "r"(r2))
u32 *func_8007FDB0();
u32 *func_8008007C();
u32 *func_8013AC90();
u32 *f_UpdateThreeSistersCutsceneActorC();
void func_801362CC(u32 *a0, void *a1)
{
    u32 *s1;
    s32 s0;
    u32 w;
    s16 *o;

    s1 = a0;
    a0 += 4;

    if (D_800BF873) {
        o = (s16 *)D_1F80028C;
        { s32 x = o[0x17]; s32 y = o[0x19]; s32 z = o[0x1B]; s0 = func_80078240(x - D_1F800160_71b4, y - D_1F800162, z - D_1F800164_d75f) << 1; }
        gte_ldfcdir(0, 0, 0);
        w = *s1;
        func_8013590C(func_8013544C(a0, a1, w & 0xFFFF, s0), a1, w >> 16, s0);
    } else if (D_800E7EAA >= 12 || D_800BF816 != 0) {
        w = *s1;
        func_8008007C(func_8007FDB0(a0, a1, w & 0xFFFF), a1, w >> 16);
    } else {
        gte_ldfcdir(0x800, 0x800, 0x800);
        w = *s1;
        f_UpdateThreeSistersCutsceneActorC(func_8013AC90(a0, a1, w & 0xFFFF), a1, w >> 16);
    }
}

void func_80136434(void)
{
    u32 i;

    if (D_800BF873) {
        for (i = 0; i < 7; i++) {
            func_80135ED8(&D_8013F530[i]);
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
extern T2CamD0 D_1F8000D0_3bb0;
extern s32 D_800A3F90;
extern s32 D_800A3F94;
extern u16 *D_800ECFA4;
extern u16 *D_800ECF78;
void func_80136788(u8 *a, s32 *p0, s32 *p1, s32 *p2);
void func_80136488(u8 *a)
{
    T2Pt32 v0, v1, v2;
    T2CamD0 *c;
    u16 *tb;
    u16 x;
    s32 ang, r, dx, dz;
    u16 t;

    if ((u8)(D_800BF871 - 1) < 3) {
        *(u16 **)(a + 0xC) = D_800ECFA4;
    } else {
        *(u16 **)(a + 0xC) = D_800ECF78;
    }
    c = &D_1F8000D0_3bb0;
    tb = *(u16 **)(a + 0xC);
    x = tb[0];
    *(u16 *)(a + 8) = x;
    x = tb[1];
    MEMBER_AT(u16, a, 0xA) = x;
    D_800A3F90 = 0x5780;
    t = c->ry;
    D_800A3F94 = 0x1C7;
    ang = (-(s16)t - D_800A3F94) & 0xFFF;
    v0.vx = c->x;
    v0.vy = c->y;
    v1.vx = v0.vx + ((func_80083E80(ang) * D_800A3F90) >> 12);
    v1.vy = v0.vy + ((func_80083F50(ang) * D_800A3F90) >> 12);
    ang = (D_800A3F94 - (s16)c->ry) & 0xFFF;
    v2.vx = v0.vx + ((func_80083E80(ang) * D_800A3F90) >> 12);
    v2.vy = v0.vy + ((func_80083F50(ang) * D_800A3F90) >> 12);
    r = abs(func_80083E80(c->rx));
    dx = (func_80083E80(-(s16)c->ry) * r) >> 12;
    dz = (func_80083F50(-(s16)c->ry) * r) >> 12;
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
    func_80136788(a, &v0, &v1, &v2);
}

#define GH(p, o) (*(s16 *)((u8 *)(p) + (o)))
typedef struct { u8 pad[0x10]; u16 cells[1]; } GridCellList;
static inline void tri_span_80136788(u8 *a, s32 y, s32 l, s32 r) {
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
void func_80136788(u8 *a, s32 *p0, s32 *p1, s32 *p2) {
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
        for (y = y0; y < y1; y++) { tri_span_80136788(a, y, xl >> 16, xr >> 16); xl += sl1; xr += sl3; }
        for (; y <= y2; y++) { tri_span_80136788(a, y, xl >> 16, xr >> 16); xl += sl2; xr += sl3; }
    } else {
        for (y = y0; y < y1; y++) { tri_span_80136788(a, y, xl >> 16, xr >> 16); xr += sl1; xl += sl3; }
        for (; y <= y2; y++) { tri_span_80136788(a, y, xl >> 16, xr >> 16); xl += sl3; xr += sl2; }
    }
}

void func_80136CB0(u8 *a)
{
    u16 *p = D_800ECF78;
    u16 t;

    *(u16 **)(a + 0xC) = p;
    *(u16 *)(a + 8) = p[0];
    t = p[1];
    a[7] = 0;
    *(u16 *)(a + 0xA) = t;
}

extern u8 *D_800ECF84;
extern s16 D_1F8000F0;
extern s16 D_1F8000F2_a096;
void func_80136CDC(u8 *a)
{
    s32 pad;
    u8 *p = D_800ECF84;
    s32 x, y;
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
        { s32 k = D_1F8000F2_a096; u16 w = *(u16 *)(a + 0x2C); x = ((w + 0x140) >> 1) - ((k * w) >> 12); }
        while (x < 0) {
            x += *(u16 *)(a + 0x30);
        }
        while (x >= *(u16 *)(a + 0x30)) {
            x -= *(u16 *)(a + 0x30);
        }
        y = ((D_1F8000F0 * *(u16 *)(a + 0x2E)) >> 12) + a[0x11] * 8 - 0x20;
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
extern void func_80054198();
#define U_0cc7(p, o) (*(u16 *)((p) + (o)))
extern void func_80083D40();
extern void func_80074590();
extern s32 func_80072E60();
extern void func_80072EFC();
extern s32 func_80072F14();
extern s32 func_8007778C(u8 *);
extern void func_80077E7C(u8 *);
extern s32 func_80041438(u8 *, s32, s32);
extern T2Sprt16b *D_800BF544_5a8b;
void func_80136F28(u8 *a)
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

    if ((u32)(D_800BF871 - 1) < 3) {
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
    p = D_800BF544_5a8b;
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
    p[-1].tag = D_800ED8C8_065b[0x7FF] | 0x03000000;
    func_80083DE0(p, 0, 0, U_0cc7(a, 4), 0);
    p->tag = (u32)start | 0x02000000;
    *(T2Sprt16b **)&D_800ED8C8_065b[0x7FF] = p;
    { u32 *q = (u32 *)p + 3; D_800BF544_5a8b = (T2Sprt16b *)q; }
}

extern u8 D_8013FC14[];
void func_8013725C(u8 *a)
{
    s16 sv[4];
    u8 *q = a + 0x50;
    s16 n;
    s32 sh;
    s32 k;

    switch (a[4]) {
    case 0:
        *(u8 **)(a + 0x40) = a + 0x54;
        *(u8 **)(a + 0x3C) = a + 0x54;
        *(u8 **)(a + 0x50) = D_8013FC14;
        W_c789(q, 4) = 0x10101010;
        S(a, 0x2C) = 0x3AB8;
        S(a, 0x2E) = -0x1AC2;
        S(a, 0x30) = 0x13E4;
        S(a, 0x32) = -0xA;
        a[4] = 1;
        a[5] = 0;
        a[0x29] = 0;
        W_c789(a, 0x48) = 0;
        S(a, 0x4C) = 0;
        S(q, 8) = 0;
        if (D_800BF924 == 0xFF) {
            S(a, 0x2E) = -0x1B6A;
        }
    case 1:
        if (D_800BF924 != 0xFF && (D_800BF9BF & 0x7F) < 2) {
            break;
        }
        func_8002B278(a);
        if (D_800BF873 != 0) {
            break;
        }
        if (a[1] == 0) {
            break;
        }
        U_0cc7(q, 8) -= func_8009A450() >> 8;
        U_0cc7(a, 0x2E) += (-0x1B6A - S(a, 0x2E)) >> 3;
        S(a, 0x48) = func_80083E80(S(q, 0xA)) >> 8;
        U_0cc7(q, 0xA) += func_8009A450() >> 9;
        S(a, 0x4C) = func_80083E80(S(q, 0xC)) >> 8;
        U_0cc7(q, 0xC) += func_8009A450() >> 8;
        if (a[5] == 0) {
            a[5] = 1;
            n = 0xE;
            sh = 5;
        } else {
            n = 1;
            sh = 6;
        }
        if (S(q, 8) < 0) {
            if (n-- > 0) {
                k = sh;
                do {
                    sv[0] = U_0cc7(a, 0x2C) + ((func_8009A450() - 0x4000) >> k);
                    sv[1] = U_0cc7(a, 0x2E);
                    sv[2] = U_0cc7(a, 0x30) + ((func_8009A450() - 0x4000) >> k);
                    func_80031220(0xD, sv, -5);
                } while (n-- > 0);
            }
            U_0cc7(q, 8) += 0x100;
        }
        break;
    case 2:
    case 3:
        func_8007A624(a);
        break;
    }
}

extern u8 D_8013FD34[];
extern s16 D_8014001C[][8];
void func_801374E0(u8 *a) {
    s16 *t;
    s32 s;
    s32 r;
    s32 q;
    u8 c;
    u8 *b;

    switch (a[4]) {
    case 0:
        a[3] = func_8009A450() & 3;
        *(u8 **)(a + 0x3C) = D_8013FD34;
        t = D_8014001C[a[3]];
        SH(0x48) = t[3];
        SH(0x4A) = 0x177;
        SH(0x4C) = 0;
        SH(0x4E) = 0;
        SH(0x44) = 0;
        SW(0x54) = 0;
        SW(0x5C) = 0;
        SH(0x2C) = t[4];
        SH(0x2E) = t[5];
        SH(0x30) = t[6];
        a[4] = 1;
        a[5] = 0x10;
    case 1:
        t = D_8014001C[a[3]];
        c = a[5];
        a[5] += 0xFF;
        if (c == 0 || D_800BF9C6 >= 0x12) {
            a[4] = 2;
            break;
        }
        SH(0x2C) += (t[0] - t[4]) >> 4;
        SH(0x2E) += (t[1] - t[5]) >> 4;
        SH(0x30) += (t[2] - t[6]) >> 4;
        if ((u32)++SW(0x54) >= 0x12) {
            SW(0x54) = 0;
        }
        a[0x29] = D_8014005C[SW(0x54)];
        s = (func_80083F50(SW(0x58)) >> 10) + 0x10;
        r = func_8009A450();
        b = a;
        q = (s << 16) | 0x1000;
        *(s32 *)(b + 0x50) = (s | q) + 0xFFFEFEFF;
        *(s32 *)(b + 0x58) += 0x100;
        *(s32 *)(b + 0x58) += r >> 7;
        func_8002B278(b);
        break;
    case 2:
    case 3:
        func_8007A624(a);
        break;
    }
}

#define BH(o) (*(s16 *)(b + (o)))
#define BW(o) (*(s32 *)(b + (o)))
extern u8 D_8013FDC4[];
/* moves the sprite by its decaying speed and draws it, inlined */
static inline void func_801376F4_step(u8 *b)
{
    BH(0x4E) += 0x100;
    BH(0x30) += BW(0x60);
    BH(0x2E) += BW(0x64);
    BW(0x60) -= BW(0x60) >> 3;
    BW(0x64) -= BW(0x64) >> 3;
    BW(0x5C) += 0x100;
    func_8002B278(b);
}
void func_801376F4(u8 *a) {
    s32 s;
    u8 c;

    switch (a[4]) {
    case 0:
        *(u8 **)(a + 0x3C) = D_8013FDC4;
        SH(0x48) = 0;
        SH(0x4A) = 0x400;
        SH(0x4E) = func_8009A450();
        SH(0x44) = 0;
        SW(0x50) = 0x101010;
        SW(0x54) = 0;
        a[0x29] = 0;
        SH(0x32) = -0x3C;
        s = (func_8009A450() & 0x3FF) + 0xA00;
        SW(0x5C) = 0;
        SW(0x60) = func_80083F50(s) >> 6;
        SW(0x64) = func_80083E80(s) >> 6;
        SH(0x4C) = 0x400 - s;
        a[4] = 1;
        a[5] = 0x10;
    case 1:
        c = a[5];
        a[5] += 0xFF;
        if (c == 0 || D_800BF9C6 >= 0x12) {
            a[4] = 2;
            break;
        }
        func_801376F4_step(a);
        break;
    case 2:
    case 3:
        func_8007A624(a);
        break;
    }
}

typedef struct { s32 b[3]; } Tab_788c;
typedef struct { s16 x, y, z, pad; } SVec_788c;
extern Tab_788c D_8010A110;
#define LDV0(r0) __asm__ volatile("lwc2	$0, 0( %0 );" "lwc2	$1, 4( %0 )" : : "r"(r0))
void func_8013788C(u8 *a)
{
    u8 *a_p = a;
    SVec_788c v;
    Tab_788c t = D_8010A110;
    s32 *p84 = &D_1F800084;
    s32 *p88 = &D_1F800088;
    s32 *q = (s32 *)(a_p + 0x60);
    s32 m = q[0];
    s32 i;
    s32 w;

    if (m != 0) {
        v.x = *(u16 *)(a_p + 0x2E);
        v.y = *(u16 *)(a_p + 0x32);
        v.z = *(u16 *)(a_p + 0x36);
        func_800329E0(6);
        gte_ldfcdir(0, 0, 0);
        i = 0;
        D_1F800090_3460 = 0;
        for (; i < 3; i++) {
            LDV0(&v);
            if (func_800317CC(-0x32) == 0) {
                w = (*p84 * t.b[i]) >> 8;
                *p84 = w;
                *p88 = w;
                q[1] = func_80027A4C(m, q[2]);
                if (i == 0) {
                    v.x -= *(s16 *)(a_p + 0x4E) >> 7;
                    v.y -= *(s16 *)(a_p + 0x50) >> 7;
                    v.z -= *(s16 *)(a_p + 0x52) >> 7;
                } else {
                    v.x -= *(s16 *)(a_p + 0x4E) >> 8;
                    v.y -= *(s16 *)(a_p + 0x50) >> 8;
                    v.z -= *(s16 *)(a_p + 0x52) >> 8;
                }
            }
        }
    }
}

extern u8 D_8013FA1C[];
/* sets the uniform scale of the sprite and draws it, inlined */
static inline void func_80137A50_draw(u8 *b, s32 v)
{
    s32 w = v << 16;
    v |= 0x1000;
    *(s32 *)(b + 0x50) = w | v;
    func_8002B278(b);
}
void func_80137A50(u8 *a) {
    s16 *p = (s16 *)(a + 0x50);
    s32 r;
    s16 ang;
    s16 v;
    u8 c;

    switch (a[4]) {
    case 0:
        *(u8 **)(a + 0x3C) = D_8013FA1C;
        SW(0x48) = 0;
        SW(0x4C) = 0;
        SH(0x44) = 0;
        SW(0x54) = 0;
        a[0x29] = 0;
        SH(0x32) = -4;
        r = func_8009A450();
        ang = r;
        r = (func_8009A450() & 3) + 1;
        p[5] = (func_80083F50(ang) * r) >> 12;
        p[6] = (func_80083E80(ang) * r) >> 12;
        a[4] = 1;
        a[5] = 0x40;
    case 1:
        c = a[5];
        a[5] += 0xFF;
        if (c == 0) {
            a[4] = 2;
            break;
        }
        SH(0x2C) += p[5];
        SH(0x30) += p[6];
        SW(0x54) += 0x40;
        func_80137A50_draw(a, (s16)((func_80083E80((u32)SW(0x54) >> 2) >> 8) + 1));
        break;
    case 2:
    case 3:
        func_8007A624(a);
        break;
    }
}

typedef struct { s16 x, y, z, pad; } QSV;
#define Q_ldv3(r0, r1, r2) __asm__ volatile("lwc2 $0, 0(%0);" "lwc2 $1, 4(%0);" "lwc2 $2, 0(%1);" "lwc2 $3, 4(%1);" "lwc2 $4, 0(%2);" "lwc2 $5, 4(%2)" : : "r"(r0), "r"(r1), "r"(r2))
#define Q_ldv0(r0) __asm__ volatile("lwc2 $0, 0(%0);" "lwc2 $1, 4(%0)" : : "r"(r0))
#define Q_rtpt() __asm__ volatile(".word 0x4A280030")
#define Q_rtps() __asm__ volatile(".word 0x4A180001")
#define Q_avsz4() __asm__ volatile(".word 0x4B68002E")
#define Q_stflg(r0) __asm__ volatile("cfc2 $12, $31;" "nop;" "sw $12, 0(%0)" : : "r"(r0) : "$12", "memory")
#define Q_stsxy3(r0) __asm__ volatile("swc2 $12, 8(%0);" "swc2 $13, 20(%0);" "swc2 $14, 32(%0)" : : "r"(r0) : "memory")
#define Q_stsxy(r0) __asm__ volatile("swc2 $14, 0(%0)" : : "r"(r0) : "memory")
#define Q_stotz(r0) __asm__ volatile("swc2 $7, 0(%0)" : : "r"(r0) : "memory")
extern u8 *D_800BF544_37fb;
void func_80137BDC(QSV *p0, QSV *p1, s32 unused, u32 col) {
    QSV v0, v1;
    u8 *p;
    s32 *fp;
    s32 *zp;
    u32 *o;
    s32 e;

    v0.x = p0->x;
    v0.y = p0->y + 100;
    v0.z = p0->z;
    v1.x = p1->x;
    v1.y = p1->y + 100;
    v1.z = p1->z;
    p = D_800BF544_37fb;
    fp = &D_1F800080_e4a3;
    zp = fp;
    Q_ldv3(p0, &v0, p1);
    *(u32 *)(p + 4) = col;
    p[0x18] = 0;
    p[0x19] = 0xFF;
    Q_rtpt();
    *(u32 *)(p + 0x10) = col;
    p[0x30] = 0x26;
    p[0x31] = 0xFF;
    Q_stflg(fp);
    if (D_1F800080_e4a3 < 0) return;
    Q_stsxy3(p);
    p[0xD] = 0xF0;
    p[0xC] = 0;
    p[0x24] = 0x26;
    p[0x25] = 0xF0;
    Q_ldv0(&v1);
    *(u32 *)(p + 0x1C) = col;
    *(u16 *)(p + 0x1A) = 0x2F;
    Q_rtps();
    *(u32 *)(p + 0x28) = col;
    *(u16 *)(p + 0xE) = 0x3DFF;
    Q_stflg(fp);
    if (D_1F800080_e4a3 < 0) return;
    Q_stsxy(p + 0x2C);
    p[7] = 0x3E;
    Q_avsz4();
    Q_stotz(zp);
    e = D_1F800080_e4a3 >> 10;
    D_1F800080_e4a3 = (D_1F800080_e4a3 >> e) + (e << 9);
    if ((u32)(D_1F800080_e4a3 - 4) >= 0x7FC) {
        D_1F800080_e4a3 = -1;
    }
    if (D_1F800080_e4a3 < 0) return;
    o = D_800ED8C8_065b + D_1F800080_e4a3;
    *(u32 *)p = *o | 0x0C000000;
    *o = (u32)p;
    p += 0x34;
    D_800BF544_37fb = p;
}

typedef struct { s16 x, y, z, w; } V226;
extern V226 D_80140070[][16];
void func_80137D6C(u8 *a) {
    V226 *p = (V226 *)(a + 0x50);
    V226 *e;
    V226 *q;
    V226 *t;
    s32 i;
    s32 n;
    u8 c;

    switch (a[4]) {
    case 0:
        a[3] = func_8009A450() & 3;
        for (i = 0; i < 7; i++) {
            p[i].z = 0;
            p[i].y = 0;
            p[i].x = 0;
        }
        a[4] = 1;
        a[5] = func_8009A450() & 1;
        a[7] = 0;
    case 1:
        n = a[7];
        e = &p[n];
        n++;
        if (n >= 7) {
            n = 0;
        }
        a[7] = n;
        a[5] += 2;
        c = a[5];
        if (c >= 0x17) {
            a[4] = 2;
            break;
        }
        if (c >= 0x10) {
            e->x = 0;
            e->y = 0;
            e->z = 0;
        } else {
            t = &D_80140070[a[3]][a[5]];
            e->x = t->x;
            e->y = t->y + (func_8009A450() & 0xFF) - 0xB2;
            e->z = t->z;
            e->w = 0x80;
            q = &p[n]; q->x = 0;
        }
        a[1] = 1;
        break;
    case 2:
    case 3:
        func_8007A624(a);
        break;
    }
}

typedef struct { s16 v[16]; } T187;
extern T187 D_8010A18C;
void func_80137F0C(u8 *a) {
    T187 t = D_8010A18C;
    s16 *p;
    switch (a[4]) {
    case 0:
        a[3] = func_8009A450() & 3;
        a[0x29] = 0;
        if (a[3] >= 2) {
            *(s32 *)(a + 0x50) = 0x303030;
        } else {
            *(s32 *)(a + 0x50) = 0x202020;
        }
        *(s32 *)(a + 0x54) = 0;
        p = &t.v[a[3] * 4];
        *(s32 *)(a + 0x2C) = *(s32 *)p;
        *(s16 *)(a + 0x30) = p[2];
        *(s16 *)(a + 0x48) = p[3];
        *(s16 *)(a + 0x4A) = 0;
        *(s32 *)(a + 0x4C) = 0;
        a[4] = 1;
        a[5] = 0xA;
    case 1:
        if (--a[5] == 0xFF || D_800BF9C6 >= 0x12) {
            a[4] = 2;
            break;
        }
        a[0x29] += 0x28;
        if (a[0x29] > 0x78) {
            a[0x29] = 0;
        }
        func_8002B278(a);
        break;
    case 2:
    case 3:
        func_8007A624(a);
        break;
    }
}

void func_801380EC(u8 *a)
{
    s16 r;

    switch (a[4]) {
    case 0:
        a[4] = 1;
        a[7] = 0;
        *(s32 *)(a + 0x34) = *(s32 *)(a + 0x38);
        a[6] = (func_8009A450() >> 11) + 8;
    case 1:
        *(s16 *)(a + 0x2E) -= 3;
        *(s16 *)(a + 0x2C) += (func_8009A450() & 7) - 3;
        *(s16 *)(a + 0x30) += (func_8009A450() & 7) - 3;
        a[7] += func_8009A450() >> 9;
        r = func_8002B278(a);
        if ((s8)a[7] < 0) {
            a[7] += 0x80;
            break;
        }
        if ((*(s32 *)(a + 0x34) = *(s32 *)(a + 0x38)) == 0) {
            a[4] = 2;
            break;
        }
        if (r == 0) {
            func_80031780(a);
        }
        break;
    case 2:
    case 3:
        func_8007A624(a);
        break;
    }
}

extern u8 D_8013FE54[];
extern s16 D_80140278[][4];
#define H(p,o) (*(s16 *)((u8 *)(p) + (o)))
#define W(p,o) (*(s32 *)((u8 *)(p) + (o)))
void func_80138220(u8 *a) {
    u8 *p = a + 0x50;
    s16 *t;
    switch (a[4]) {
    case 0:
        a[3] = func_8009A450() & 3;
        *(u8 **)(a + 0x3C) = D_8013FE54;
        H(a,0x48) = 0;
        H(a,0x4A) = 0;
        H(a,0x4C) = 0;
        H(a,0x4E) = 0;
        H(a,0x44) = 0;
        W(a,0x50) = 0x101010;
        W(p,0xC) = 0;
        t = D_80140278[a[3]];
        H(a,0x2C) = t[0];
        H(a,0x2E) = t[1];
        H(a,0x30) = t[2];
        a[4] = 1;
        a[5] = 0xFF;
    case 1:
        if (++a[5] >= 0x10) {
            a[4] = 2;
        }
        H(p,0x10) = (func_8009A450() & 0x3F) - 0x20;
        H(p,0x12) = (func_8009A450() & 0x3F) - 0x20;
        H(p,0x14) = (func_8009A450() & 0x3F) - 0x20;
        H(p,0x16) = (func_8009A450() & 0x3F) - 0x20;
        a[0x29] += 0x28;
        if (a[0x29] > 0x78) {
            a[0x29] = 0;
        }
        func_8002B278(a);
        break;
    case 2:
        if (++a[5] >= 0x18) {
            a[4] = 3;
            break;
        }
        W(p,0xC) += 0x200;
        func_8002B278(a);
        break;
    case 3:
        func_8007A624(a);
        break;
    }
}

typedef struct { u8 b[4]; } C4;
#define gte_ldfc3(r0, r1, r2) __asm__ volatile("ctc2	%0, $21;" "ctc2	%1, $22;" "ctc2	%2, $23" : : "r"(r0), "r"(r1), "r"(r2))
extern C4 D_8010A1AC_ff9d;
void func_80138404(u8 *a)
{
    C4 c = D_8010A1AC_ff9d;
    u8 *p = a + 0x50;
    volatile u8 *d;
    u8 *sc = (u8 *)0x1F800000;
    register u8 *a0 __asm__("$4");
    register u8 *a2 __asm__("$6");
    s32 v, w, x, y, t;

    v = FS(p, 0x10);
    w = FS(p, 0x12);
    x = FS(p, 0x14);
    y = FS(p, 0x16);
    gte_ldfc3(0, 0, 0);
    a0 = a + 0x2C;
    a2 = a + 0x48;
    d = D_8013FE54;
    t = FW(p, 0xC);
    d[0x83] = v - 8;
    d[0x13] = v - 8;
    d[0x7B] = w - 8;
    d[0x5F] = w - 8;
    d[0xAB] = x - 8;
    d[0x57] = x - 8;
    d[0x1B] = v;
    d[0x63] = w;
    d[0x5B] = x;
    d[0x33] = y;
    d[0xA7] = y - 8;
    d[0x37] = y - 8;
    FW(sc, 0x90) = t;
    d[0x87] = v;
    d[0x7F] = w;
    d[0xA3] = x;
    __asm__ volatile("");
    ((u8 *)d)[0x9F] = y;
    func_800318A0(a0, p, a2);
    func_80027768((u8 *)d, 0, -0x14, a[0x29]);
}

typedef struct { s16 x, y, z, w; } Q8;
typedef struct { u16 *t[8]; } Tbl;
#define A ((Q8 *)(a + 0x50))
#define B ((Q8 *)(a + 0x68))
extern Tbl D_8010A1B0;
void func_801384F8(u8 *a) {
    Tbl tbl;
    u16 x;
    u16 y, z;
    s32 i;
    s32 dz, dy, dx;
    u8 t;
    u16 vy, vz, yy;
    u16 *q;
    Q8 *p;
    s16 *v;

    p = (Q8 *)(a + 0x50);
    tbl = D_8010A1B0;
    switch (a[4]) {
    case 0:
        q = tbl.t[func_8009A450() & 7];
        x = *(u16 *)(a + 0x2C);
        y = *(u16 *)(a + 0x2E);
        z = *(u16 *)(a + 0x30);
        *(u16 *)(a + 0x44) = q[0];
        *(u16 *)(a + 0x46) = q[1];
        *(u16 **)(a + 0x34) = q + 2;
        for (i = 0; i < 3; i++) {
            dx = (func_8009A450() & 0xF) + 7;
            dy = (func_8009A450() & 0x1F) - 0xF;
            dz = (func_8009A450() & 0x1F) - 0xF;
            p->x = x + dx;
            p[0].y = y + dy;
            p[0].z = z + dz;
            p[0].w = (func_8009A450() >> 7) + 0x80;
            p[3].x = dx;
            p[3].y = dy;
            p[3].z = dz;
            p++;
        }
        p = (Q8 *)(a + 0x50);
        a[4] = 1;
        *(s16 *)(a + 0x4E) = 0;
        a[7] = 0x1E;
    case 1:
        t = a[7];
        a[7] = t + 0xFF;
        if (t == 0) {
            a[4] = 2;
            break;
        }
        a[1] = 1;
        for (i = 0; i < 3; i++) {
            p[0].x += p[3].x;
            yy = p[0].y;
            vy = p[3].y;
            vz = p[3].z;
            p[0].y = yy + vy;
            p[3].y = vy - 1;
            p[0].z += vz;
            p[3].w += 0xCC + (func_8009A450() >> 7);
            p++;
        }
        break;
    case 2:
    case 3:
        func_8007A624(a);
        break;
    }
}

typedef struct { s16 x, y, z, pad; s16 u, v, w, pad2; } Ent16;
extern Ent16 D_80140298[];
void func_80138758(u8 *a)
{
    u32 n;
    s16 k;
    u8 *e;
    Ent16 *t;
    s16 w;

    switch (a[4]) {
    case 0:
        a[4] = 1;
        a[5] = 0x3C;
        *(s32 *)(a + 0x50) = 0;
        *(u32 *)(a + 0x54) = 0;
        a[6] = 0;
    case 1:
        n = *(u32 *)(a + 0x54) + 1;
        *(u32 *)(a + 0x54) = n;
        if (n < 0x1B8) {
            break;
        }
        if (n >= 0x1D6) {
            if (n >= 0x1F8) {
                a[4] = 2;
            }
        }
        switch (*(u32 *)(a + 0x54)) {
        case 0x1B8:
            k = 0;
            break;
        case 0x1C2:
            k = 1;
            break;
        case 0x1C5:
            k = 2;
            break;
        case 0x1D0:
            k = 3;
            break;
        case 0x1DA:
            k = 4;
            break;
        case 0x1DF:
            k = 5;
            break;
        case 0x1E4:
            k = 6;
            break;
        case 0x1E8:
            k = 7;
            break;
        case 0x1EC:
            k = 8;
            break;
        default:
            k = -1;
            break;
        }
        if (k >= 0) {
            e = func_800310F4(0x610, -0x1E);
            if (e != NULL) {
                t = &D_80140298[k];
                *(s16 *)(e + 0x2C) = t->x;
                *(s16 *)(e + 0x2E) = t->y;
                *(s16 *)(e + 0x30) = t->z;
                *(s16 *)(e + 0x48) = t->u;
                *(s16 *)(e + 0x4A) = t->v;
                w = t->w;
                e[0x28] |= 0x80;
                *(s16 *)(e + 0x32) = -0x12C;
                *(s16 *)(e + 0x4C) = w;
            }
        }
        break;
    case 2:
    case 3:
        func_8007A624();
        break;
    }
}

#define UH(p,o) (*(u16 *)((u8 *)(p) + (o)))
static inline void func_80138904_spawn(u8 *a, s32 id) {
    u8 *o = func_800310F4(id, -0x1E);
    if (o != 0) {
        H(o,0x32) = -0x12C;
        H(o,0x2C) = H(a,0x2C);
        H(o,0x2E) = H(a,0x2E);
        H(o,0x30) = H(a,0x30);
        H(o,0x48) = H(a,0x48);
        H(o,0x4A) = H(a,0x4A);
        H(o,0x4C) = H(a,0x4C);
        o[0x28] |= 0x80;
    }
}
void func_80138904(u8 *a) {
    s32 i;
    s32 c;
    u8 v;
    switch (a[4]) {
    case 0:
        a[4] = 1;
        a[5] = 0;
        W(a,0x54) = 0;
    case 1:
        a[1] = 1;
        c = UH(a,0x50) & 0xFF00;
        c += (0x7800 - (s16)c) >> 1;
        c &= 0xFF00;
        W(a,0x50) = c | 0x100010;
        v = ++a[5];
        if (v == 3 || (v & 0xF) == 7) {
            func_80138904_spawn(a, 0x60E);
            for (i = 0; i < 8; i++) {
                func_80138904_spawn(a, 0x611);
            }
        } else if (v == 0x14) {
            a[4] = 2;
            a[5] = 0;
        }
        break;
    case 2:
        if (++a[5] >= 0xC) {
            a[4] = 3;
        } else {
            a[1] = 1;
            W(a,0x54) += 0x2AA;
        }
        break;
    case 3:
        func_8007A624(a);
        break;
    }
}

extern u8 D_1F800000[];
extern u8 D_8013FAF4[];
void func_80138B38(u8 *a)
{
    u8 *p;
    u32 k;
    s32 i;
    u8 *m;

    if (a[5] == 0) {
        func_80085480(a + 0x48, D_1F800000);
        a[5] = 1;
        return;
    }
    gte_ldfcdir(0, 0, 0);
    D_1F800090_3460 = *(s32 *)(a + 0x5C);
    func_800321D8(a + 0x2C, a + 0x50, a + 0x48);
    func_80027768(D_8013FAF4, 0, 0, 0);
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
    m = (*(u8 ***)(a + 0x54))[k];
    for (i = 0; i < 4; i++) {
        func_800323FC(a + 0x2C, a + 0x50, a + 0x48);
        func_80027768(m, 0, 0, 0);
        *(s16 *)(a + 0x4E) += 0x400;
    }
}

extern u8 *D_800ECF88;
#define UH(p,o) (*(u16 *)((u8 *)(p) + (o)))
void func_80138C64(u8 *a) {
    s16 *q = (s16 *)(a + 0x50);
    s16 *v;
    s32 i;
    u8 *t;
    u8 *u;
    switch (a[4]) {
    case 0:
        a[7] = 0x14;
        a[4] = 1;
        a[5] = 0;
        t = D_800ECF88;
        u = t + 4;
        W(a,0x3C) = (s32)(t + W(u,0x14C));
        W(a,0x34) = (s32)(t + W(u,0x150));
        for (i = 0; i < 3; i++, q += 8) {
            q[0] = H(a,0x2C);
            q[1] = H(a,0x2E);
            q[2] = H(a,0x30);
            q[4] = (H(a,0x2C) - 0x2C02) >> 4;
            q[6] = (H(a,0x2E) + 0x3140) >> 4;
            q[5] = (H(a,0x30) - 0x4C6B) >> 4;
            q[4] += (func_8009A450() - 0x4000) >> 8;
            q[6] += (func_8009A450() - 0x4000) >> 8;
            q[5] += (func_8009A450() - 0x4000) >> 8;
        }
        q = (s16 *)(a + 0x50);
    case 1:
        if (--a[7] == 0) {
            a[4] = 2;
            break;
        }
        for (i = 0; i < 3; i++, q += 8) {
            v = q + 5;
            q[0] += v[-1];
            v[-4] += v[0];
            v[-3] += v[1];
            v[0] += 6;
        }
        H(a,0x48) += func_8009A450() >> 8;
        {
        s32 r = func_8009A450();
        a[1] = 1;
        H(a,0x4A) += r >> 8;
        }
        break;
    case 2:
    case 3:
        func_8007A624(a);
        break;
    }
}

typedef struct { u8 b[36]; } C36;
typedef struct { u8 ang, pad, sh1, sh2; s16 a, b; } E;
#define gte_ldfc3(r0, r1, r2) __asm__ volatile("ctc2	%0, $21;" "ctc2	%1, $22;" "ctc2	%2, $23" : : "r"(r0), "r"(r1), "r"(r2))
extern C36 D_8010A2A8;
extern C4 D_8010A2CC;
extern s16 D_1F8000D2;
extern u8 D_8013FA40[];
void func_80138E88(u8 *a)
{
    E *e = (E *)(a + 0x2C);
    C36 col = D_8010A2A8;
    s32 *p90 = &D_1F800090_3460;
    s32 base = D_1F8000D2 - 0x4B0;
    C4 c4 = D_8010A2CC;
    SV v;
    SV r;
    s32 i, j;
    s32 ang;
    s32 x, y;
    s32 ea, eb;

    for (i = 0; i < 11; i++, e++) {
        ang = e->ang;
        ang <<= 4;
        x = func_80083F50(ang) >> e->sh1;
        y = func_80083E80(ang) >> e->sh2;
        ea = e->a;
        eb = e->b;
        v.x = base;
        y = __builtin_abs(y) >> 4;
        x += ea;
        y += eb;
        v.y = y;
        v.z = x;
        r.x = (func_80083F50(ang) >> 3) + 0x400;
        r.y = 0;
        r.z = 0;
        r.p = ang;
        {
            u8 *c = col.b + i * 3;
            gte_ldfc3(c[0] << 4, c[1] << 4, c[2] << 4);
        }
        *p90 = 0xC00;
        func_80031D24(&v, &c4, &r);
        func_80027768(D_8013FA40, 0, 0, 0);
    }
}

typedef struct { u8 b0, b1, b2, b3; s16 x, y; } P90B8;
extern s16 D_1F8000D0_90b8[];
void func_801390B8(u8 *a)
{
    P90B8 *v;
    s32 i;
    s32 x0;
    s32 y0;

    v = (P90B8 *)(a + 0x2C);
    switch (a[4]) {
    case 0:
        {
            s16 *c;

            a[7] = 0xFF;
            c = D_1F8000D0_90b8;
            x0 = c[5] + ((c[0x1C] * 75) >> 8);
            y0 = c[3];
        }
        for (i = 0; i < 0xB; i++, v++) {
            v->b0 = func_8009A450();
            v->b1 = (func_8009A450() & 7) + 6;
            v->b2 = (func_8009A450() & 3) + 6;
            v->b3 = 3;
            v->x = x0 + (func_8009A450() & 0x3FF) - 0x200;
            v->y = y0 - 0x1F4;
        }
        v = (P90B8 *)(a + 0x2C);
        a[4] = 1;
    case 1:
        a[7]--;
        if (a[7] == 0) {
            a[4] = 2;
            break;
        }
        for (i = 0; i < 0xB; i++, v++) {
            v->b0 += v->b1;
            v->y += v->b1;
        }
        a[1] = 1;
        break;
    case 2:
    case 3:
        func_8007A624(a);
        break;
    }
}

typedef struct {
    s8 b0;
    s8 b1;
    s16 h2;
    u8 b4;
    s8 b5;
    s16 h6;
    s16 h8;
    s16 hA;
    s16 arr[12];
} W9260;
void func_80139260(u8 *a)
{
    W9260 *w = (W9260 *)(a + 0x50);
    s16 *p;
    s32 i;

    switch (a[4]) {
    case 0:
        *(s32 *)(a + 0x48) = 0;
        *(s32 *)(a + 0x4C) = 0;
        *(s32 *)(a + 4) = 1;
    case 1:
    case 2:
        if (a[4] == 2) {
            switch (a[5]) {
            case 0:
                a[5]++;
            case 1:
                w->h2 += (0x800 - w->h2) >> 3;
                w->b1 += (0x10 - w->b1) >> 3;
                break;
            }
        } else {
            switch (a[5]) {
            case 0:
                w->b0 = 0;
                for (i = 0, p = (s16 *)w; i < 12; i++, p++) {
                    p[6] = ~(func_8009A450() & 0x3FF);
                }
                a[5]++;
            case 1:
                if (w->b1 >= 0x31) {
                    a[5]++;
                }
                break;
            case 2:
                if (--w->b0 < 0) {
                    w->b0 = 0x28;
                    w->b4 = 0x10;
                    w->h6 = 0;
                    w->b5 = w->b1;
                }
                break;
            }
            w->h2 -= w->h2 >> 3;
            w->b1 += (0x38 - w->b1) >> 3;
        }
        if (w->b5 > 0) {
            w->b4++;
            w->b5 -= 2;
            w->h6 += 0x88;
        }
        for (i = 0; i < 12; i++) {
            p = &((s16 *)w)[i];
            if (p[6] < 0) {
                p[6] -= 0x1E;
                if (p[6] < -0x384) {
                    if (a[4] == 1) {
                        p[6] = ~(func_8009A450() & 0x1F);
                    } else {
                        p[6] = 0;
                    }
                }
            }
        }
        *(s16 *)(a + 0x4A) += 0xD;
        w->h8 -= 0x3A;
        a[1] = 1;
        break;
    case 3:
        func_8007A624(a);
        break;
    }
}

typedef struct { s16 vx, vy, vz, pad; } SV_7a9b;
typedef struct { s32 w[4]; } X4;
typedef struct { s32 n; u8 d[4]; } SD;
extern X4 D_8010A2D0;
extern C4 D_8010A2E0;
extern u8 D_8013FF74[];
extern u8 D_8013FF08[];
extern SD D_8013FFE0;
void func_8013951C(u8 *a)
{
    u8 *s = a + 0x50;
    s32 *p90 = &D_1F800090_3460;
    s32 *p84 = &D_1F800084;
    s32 *p88 = &D_1F800088;
    C4 col = D_8010A1AC_ff9d;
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
        col.b[0] = col.b[2] = s[4];
        col.b[1] = s[5];
        *p90 = H(s, 6);
        for (; i < 4; i++) {
            do {
                func_800318A0(a + 0x2C, &col, a + 0x48);
            func_80027768(D_8013FF74, 0, H(a, 0x32), 0);
            } while (0);
            UH(a, 0x4A) += 0x400;
        }
    }
    r = func_8009A450();
    i = 0;
    u = H(s, 2) + (r & 0x1FF);
    col.b[0] = col.b[2] = 0x10;
    *p90 = u;
    col.b[1] = s[1];
    for (; i < 4; i++) {
        do {
            func_800318A0(a + 0x2C, &col, a + 0x48);
        func_80027768(D_8013FF08, 0, H(a, 0x32), 0);
        } while (0);
        UH(a, 0x4A) += 0x400;
    }
    ang = H(s, 8);
    for (i = 0; i < 0x24; i++, ang += 0x155) {
        pts[i].vx = UH(a, 0x2C) + ((func_80083F50(ang) * 200) >> 12);
        pts[i].vz = UH(a, 0x30) + ((func_80083E80(ang) * 200) >> 12);
        pts[i].vy = UH(a, 0x2E) - i * (((s8)s[1] * 5) >> 4);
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
    func_800329E0(6);
    ang = H(a, 0x4A);
    for (i = 0; i < 12; i++) {
        X4 x = D_8010A2D0;
        C4 c = D_8010A2E0;

        { s16 *hp = (s16 *)(s + 0xC); h = hp[i]; }
        if (h < 0) {
            pts[0].vx = UH(a, 0x2C) + ((func_80083F50(ang) * 200) >> 12);
            pts[0].vz = UH(a, 0x30) + ((func_80083E80(ang) * 200) >> 12);
            y = UH(a, 0x2E);
            pts[1].vx = pts[0].vx;
            pts[1].vz = pts[0].vz;
            pts[2].vx = pts[0].vx;
            pts[2].vz = pts[0].vz;
            y += h;
            pts[0].vy = y;
            pts[1].vy = y + 0x12C;
            pts[2].vy = y + 0x258;
            LDV0(pts);
            if (func_800317CC(-0x32) == 0) {
                *p90 = (func_8009A450() & 0x1FF) - h * 8;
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
                func_80027A4C(D_8013FFE0.d, D_8013FFE0.n);
                func_80029664(pts, 3, &x, &c);
            }
        }
        ang += 0x155;
    }
}

void func_801399E8(u8 *a) {
    s16 *p = (s16 *)(a + 0x50);
    switch (a[4]) {
    case 0:
        p[3] = 0;
        p[7] = 0;
        p[8] = func_8009A450();
        a[4] = 1;
    case 1:
        p[3] += 0x44;
        p[8] += 0x199;
        if (p[3] >= 0x800) {
            if (a[3] == 0) {
                a[4] = 2;
            }
            p[3] = 0x800;
            H(a,0x2C) = p[4];
            H(a,0x2E) = p[5];
            H(a,0x30) = p[6];
        } else {
            H(a,0x2C) = p[0] + (((p[4] - p[0]) * p[3]) >> 11);
            H(a,0x2E) = p[1] + (((p[5] - p[1]) * p[3]) >> 11);
            H(a,0x30) = p[2] + (((p[6] - p[2]) * p[3]) >> 11);
            H(a,0x2E) += -func_80083E80(p[3]) >> 5;
        }
        if (a[3] == 0) {
            p[9] = (func_80083E80(p[8]) >> 6) + 0x100;
        } else {
            p[9] = (func_80083E80(p[8]) >> 5) + 0x200;
        }
        p[7] = (func_8009A450() & 0x3FF) - 0x1FF;
        a[1] = 1;
        break;
    case 2:
        p[7] += 0x88;
        if (p[7] >= 0x1000) {
            a[4] = 3;
        } else {
            a[1] = 1;
        }
        break;
    case 3:
        func_8007A624(a);
        break;
    }
}

typedef struct { s16 x, y, z, pad; } SVec_9c0c;
extern s32 D_80140010[];
extern s32 D_80140004[];
void func_80139C0C(u8 *a)
{
    u8 *a_p = a;
    SVec_9c0c u0;
    SVec_9c0c v;
    SVec_9c0c u1;
    s32 vals[2];
    s32 *ptrs[2];
    s32 *p84 = &D_1F800084;
    s32 *p88 = &D_1F800088;
    s32 *p90 = &D_1F800090_3460;
    s32 seed;
    s32 i;
    s32 yy, r, y, ang, c1, c2, w, d;

    seed = *(s32 *)(a_p + 0x54);
    vals[0] = D_80140010[0];
    vals[1] = D_80140004[0];
    ptrs[0] = &D_80140010[1];
    ptrs[1] = &D_80140004[1];
    func_800329E0(6);
    for (i = 0; i < 22; i++) {
        r = seed & 3;
        seed = seed * 5 + 1;
        yy = seed & 0x1F;
        seed = seed * 5 + 1;
        ang = seed;
        y = -yy;
        seed = seed * 5 + 1;
        c1 = (seed & 0x7F) + 0x3F;
        seed = seed * 5 + 1;
        c2 = (seed & 0x7F) + 0x3F;
        r += 3;
        d = *(s32 *)(a_p + 0x50);
        r *= d;
        seed = seed * 5 + 1;
        w = (seed & 0x3FF) - 0x200;
        seed = seed * 5 + 1;
        v.x = *(u16 *)(a_p + 0x2C) + ((func_80083F50(ang) * r) >> 12);
        v.z = *(u16 *)(a_p + 0x30) + ((func_80083E80(ang) * r) >> 12);
        v.y = *(u16 *)(a_p + 0x2E) + (yy = y + d, yy * d);
        LDV0(&v);
        if (func_800317CC(*(s16 *)(a_p + 0x32)) == 0) {
            *p90 = w;
            *p88 = (*p84 * c2) >> 8;
            *p84 = (*p84 * c1) >> 8;
            func_80027A4C(ptrs[i & 1], vals[i & 1]);
        }
    }
}

void f_SpawnSummitPhamProgressEffect60D(void)
{
    u8 *r = func_800310F4(0x60D, 0);

    if (r) {
        r[0x28] |= 0x80;
    }
}

#define gte_ldfcdir(r0, r1, r2) __asm__ volatile("ctc2	%0, $21;" "ctc2	%1, $22;" "ctc2	%2, $23" : : "r"(r0), "r"(r1), "r"(r2))
extern s32 D_1F800090[];
void func_80139E6C(u8 *p)
{
    s32 *d = D_1F800090;

    gte_ldfcdir(0, 0, 0);
    *d = *(s32 *)(p + 0x5C);
    func_80031D24(p + 0x2C, p + 0x50, p + 0x48);
    func_80027768(*(s32 *)(p + 0x3C), *(u16 *)(p + 0x44), *(s16 *)(p + 0x32), p[0x29]);
}

void func_80139ED8(u8 *p)
{
    s32 *d = D_1F800090;

    gte_ldfcdir(0, 0, 0);
    *d = *(s32 *)(p + 0x54);
    func_800318A0(p + 0x2C, p + 0x50, p + 0x48);
    func_80027768(*(s32 *)(p + 0x3C), *(u16 *)(p + 0x44), *(s16 *)(p + 0x32), p[0x29]);
}

typedef struct { s32 a, b; } Pair9F44;
typedef struct { Pair9F44 e[14]; } Tbl9F44;
extern Tbl9F44 D_8010A11C;
void func_80139F44(u8 *a)
{
    Tbl9F44 t = D_8010A11C;

    switch (a[4]) {
    case 0:
        *(s16 *)(a + 0x4E) = func_8009A450();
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
        if (func_8002B278(a) == 0) {
            func_80031780(a);
        }
        break;
    case 2:
    case 3:
        func_8007A624(a);
        break;
    }
}

void func_8013A078(u8 *p) {
    s32 *d = D_1F800090;
    s32 i;

    gte_ldfcdir(0, 0, 0);
    *d = 0;
    for (i = 0; i < 4; i++) {
        func_80031AC4(p + 0x2C, p + 0x50, p + 0x48);
        func_80027768(M2C_FIELD(p, s32 *, 0x3C), 0, M2C_FIELD(p, s16 *, 0x32), 0);
        M2C_FIELD(p, s16 *, 0x4E) += 0x400;
    }
}

typedef struct { s16 x, y, z, w; } P8_a104;
void func_8013A104(u8 *a)
{
    P8_a104 *b = (P8_a104 *)(a + 0x50);
    s32 i;
    s32 j;
    s32 c;
    P8_a104 *n;
    s16 pad[8]; /* unused: retail frame has 16 bytes of locals */

    gte_ldfcdir(0, 0, 0);
    func_800329E0(6);
    for (i = 0; i < 7; i++) {
        j = i + 1;
        if (j >= 7) {
            j = 0;
        }
        n = &b[j];
        if (b[i].x != 0 && n->x != 0) {
            c = b[i].w;
            func_80137BDC(&b[i], n, 0, (c << 16) | (c << 8) | c);
            b[i].w -= 0x15;
        }
    }
}

typedef struct { u8 b[4]; } C4_a1d0;
extern C4_a1d0 D_8010A1AC;
extern u8 D_8013FDE8[];
void func_8013A1D0(u8 *a)
{
    C4_a1d0 c = D_8010A1AC;
    s32 r1;
    s32 r2;
    s32 x1;
    s32 x2;
    s32 w;
    s32 *g;

    r1 = func_8009A450() & 0x3F;
    g = &D_1F800090_3460;
    x1 = r1 - 0x20;
    r2 = func_8009A450() & 0x3F;
    x2 = r2 - 0x20;
    gte_ldfcdir(0, 0, 0);
    w = *(s32 *)(a + 0x54);
    D_8013FDE8[0x13] = D_8013FDE8[0x57] = x1;
    D_8013FDE8[0x0F] = D_8013FDE8[0x5B] = r1 - 0x40;
    D_8013FDE8[0x33] = D_8013FDE8[0x5F] = x2;
    D_8013FDE8[0x37] = D_8013FDE8[0x63] = r2 - 0x40;
    *g = w;
    func_800318A0(a + 0x2C, a + 0x50, a + 0x48);
    func_80027768(D_8013FDE8, 0, -0x14, a[0x29]);
}

typedef struct {
    s16 s, x, y, z;
} Part8013A2AC;
typedef struct { u8 pad[0x34]; s32 f34; } Act8013A2AC;
#define LDV0_8013A2AC(r0) __asm__ volatile("lwc2	$0, 0( %0 );" "lwc2	$1, 4( %0 )" : : "r"(r0))
void func_8013A2AC(u8 *a0)
{
    u8 *a = a0;
    s32 *p84 = &D_1F800084;
    s32 *p88 = &D_1F800088;
    s32 i;
    u8 *v;
    Part8013A2AC *q;

    do {
    if (((Act8013A2AC *)a)->f34 != 0) {
        func_800329E0(6);
        v = a + 0x50;
        D_1F800090_3460 = 0;
        for (i = 0, q = (Part8013A2AC *)(a + 0x6E); i < 3; i++, q++, v += 8) {
            LDV0_8013A2AC(v);
            if (func_800317CC(H(a, 0x32)) == 0) {
                *p84 = (*p84 * q[-3].s) >> 9;
                *p88 = *p84 + func_80083E80(q->s) * 2;
                *p84 = *p84 + func_80083F50(q->s) * 2;
                func_800328BC(a, ((Act8013A2AC *)a)->f34);
            }
        }
    }
    } while (0);
}

void func_8013A3B8(void *arg0) {
    if ((u8) M2C_FIELD(M2C_FIELD(arg0, void **, 0x10), u8 *, 4) >= 2U) {
        M2C_FIELD(arg0, s8 *, 4) = 3;
    }
    func_80032918();
}

extern u8 D_8013FA88[];
void func_8013A3F8(u8 *p)
{
    s32 *d = D_1F800090;

    gte_ldfcdir(0, 0, 0);
    *d = *(s32 *)(p + 0x54);
    func_800321D8(p + 0x2C, p + 0x50, p + 0x48);
    func_80027768(D_8013FA88, 0, 0, 0);
}

extern u8 D_80140328[];
extern u8 D_80140340[];
void func_8013A460(u8 *a) {
    switch (a[4]) {
    case 0:
        *(s32 *)(a + 4) = 0x0A000001;
        *(u8 **)(a + 0x54) = D_80140328;
        *(s16 *)(a + 0x4E) = 0;
        *(s32 *)(a + 0x50) = 0x100410;
        *(s32 *)(a + 0x5C) = 0;
        *(u8 **)(a + 0x40) = D_80140340;
    case 1:
        *(u8 **)(a + 0x3C) = *(u8 **)(a + 0x40);
        if (--a[7] == 0) {
            a[4] = 2;
            break;
        }
        a[1] = 1;
        *(s32 *)(a + 0x50) += 0x70607;
        *(s32 *)(a + 0x5C) += 0x199;
        break;
    case 2:
    case 3:
        func_8007A624(a);
        break;
    }
}

typedef struct { u8 b[4]; } B4;
extern B4 D_8010A2A4;
extern void *D_800ED8C8;
void func_8013A548(u8 *a)
{
    u8 *p = a + 0x50;
    B4 v = D_8010A2A4;
    s32 i = 0;

    do {
        func_800318A0(p, &v, a + 0x48);
        if (i & 1) {
            func_8003F698(*(void **)(a + 0x34), D_800ED8C8, 0);
        } else {
            func_8003F698(*(void **)(a + 0x3C), D_800ED8C8, 0);
        }
        i++;
        p += 0x10;
    } while (i < 3);
}

typedef struct {
    s16 x, y, z, pad;
} SVec8013A5F0;
#define LDV0_8013A5F0(r0) __asm__ volatile("lwc2	$0, 0( %0 );" "lwc2	$1, 4( %0 )" : : "r"(r0))
extern u16 D_8013F818[];
void func_8013A5F0(u8 *a)
{
    SVec8013A5F0 v;
    s32 *p84 = &D_1F800084;
    u16 lo = D_8013F818[0];
    u16 hi = D_8013F818[1];
    s32 m = W(a, 0x78);

    if (a[0x5E] != 0) {
        v.x = UH(a, 0x2E);
        v.y = UH(a, 0x32);
        v.z = UH(a, 0x36);
        func_800329E0(6);
        __asm__ volatile("ctc2 %0, $21; ctc2 %1, $22; ctc2 %2, $23" : : "r"(0), "r"(0), "r"(0));
        {
            s32 x = (func_8009A450() >> 6) + 0x200;
            D_1F800090_3460 = x;
        }
        LDV0_8013A5F0(&v);
        if (func_800317CC(-0x32) == 0) {
            *p84 <<= 1;
            D_1F800088 = *p84;
            W(a, 0x78) = func_80027A4C(m, (hi << 16) | lo);
            if (W(a, 0x78) == 0) {
                W(a, 0x78) = (s32)&D_8013F818[2];
            }
        }
    }
}

extern s32 D_8013FFE4[];
#define LDV0(r0) __asm__ volatile("lwc2	$0, 0( %0 );" "lwc2	$1, 4( %0 )" : : "r"(r0))
void func_8013A700(u8 *a)
{
    s16 *b = (s16 *)(a + 0x50);
    s32 *p84 = &D_1F800084;

    gte_ldfcdir(0, 0, 0);
    func_800329E0(6);
    LDV0(a + 0x2C);
    if (func_800317CC(-0x32) == 0) {
        D_1F800090_3460 = b[7];
        {
            s32 rs_t = (*p84 * b[9]) >> 8;
            D_1F800088 = rs_t;
        }
        *p84 = (*p84 * b[9]) >> 8;
        func_80027A4C(D_8013FFE4, *(volatile s32 *)&(D_8013FFE4[-1]));
    }
}

void func_8013A7B8(u8 *a)
{
    switch (a[4]) {
    case 0:
        *(s16 *)(a + 0x32) = -0x5A;
        a[4] = 1;
        a[5] = 0x1E;
        *(s32 *)(a + 0x50) = 0;
        {
            s32 h = func_8009A450();
            *(s32 *)(a + 0x54) = (h << 16) | func_8009A450() | 1;
        }
    case 1:
        { u8 c = a[5]; a[5] = c + 0xFF; if (c == 0) {
            a[4] = 2;
        } }
        a[1] = 1;
        *(s32 *)(a + 0x50) += 2;
        break;
    case 2:
    case 3:
        func_8007A624(a);
        break;
    }
}

extern u8 D_1F8000DC[];
s32 func_8013A88C(u8 *a)
{
    u8 *g = D_800E8008;
    u8 s = a[0x78];
    s32 pad[4];

    switch (s) {
    case 0:
        if (!(*(u16 *)(a + 0x72) & 1)) {
            func_8006E1C0(7);
        } else {
            g[0x64] = 7;
        }
        if (*(s16 *)(a + 0x66) == 0) {
            func_8006CBD0(g, *(s32 *)(a + 0x74));
            if (*(s16 *)(a + 0x64) != 0) {
                *(s16 *)(a + 0x4E) = *(s16 *)(g + 0x3A);
                *(s16 *)(a + 0x50) = *(s16 *)(g + 0x3E);
                *(s16 *)(a + 0x52) = *(s16 *)(g + 0x42);
            }
            return 1;
        }
        func_8006CBA8(D_1F8000DC);
        func_8006CC1C(g, *(s32 *)(a + 0x74), *(s16 *)(a + 0x66));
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
            s32 r = func_8006CDCC(g);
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

typedef struct { u16 a, b; } Range;
extern Range D_801407C0[];
extern Range D_801407D8[];
extern Range D_80140888[];
extern Range D_801408AC[];
extern Range D_801408E4[];
extern Range D_80140920[];
extern Range D_80140958[];
extern Range D_801409A8[];
extern Range D_801409BC[];
extern Range D_80140B08[];
extern Range D_80140B70[];
extern Range D_80140BA8[];
extern Range D_80140BE8[];
extern Range D_80140C38[];
extern Range D_80140C5C[];
extern Range D_80140C68[];
extern Range D_80140C70[];
extern Range D_80140CBC[];
extern u8 *D_1F80021C;
void func_8013AA50(s16 kind, s16 idx)
{
    Range *t;
    s32 n, base;
    u8 *p;
    switch (kind) {
    case 0:
        t = D_801407C0;
        n = 0x3;
        base = 0;
        break;
    case 1:
        t = D_801407D8;
        n = 0x4;
        base = 0x21A;
        break;
    case 2:
        t = D_80140888;
        n = 0x1A;
        base = 0x2B5;
        break;
    case 3:
        t = D_801408AC;
        n = 0x10;
        base = 0x395;
        break;
    case 4:
        t = D_801408E4;
        n = 0x19;
        base = 0x1F3;
        break;
    case 5:
        t = D_80140920;
        n = 0x17;
        base = 0x265;
        break;
    case 6:
        t = D_80140958;
        n = 0x15;
        base = 0x6D;
        break;
    case 7:
        t = D_801409A8;
        n = 0x16;
        base = 0x4A7;
        break;
    case 8:
        t = D_801409BC;
        n = 0x0;
        base = 0;
        break;
    case 9:
        t = D_80140B08;
        n = 0x1A;
        base = 0x342;
        break;
    case 10:
        t = D_80140B70;
        n = 0x3;
        base = 0x405;
        break;
    case 11:
        t = D_80140BA8;
        n = 0xC;
        base = 0;
        break;
    case 12:
        t = D_80140BE8;
        n = 0x17;
        base = 0x385;
        break;
    case 13:
        t = D_80140C38;
        n = 0x10;
        base = 0x49B;
        break;
    case 14:
        t = D_80140C5C;
        n = 0x8;
        base = 0x14C;
        break;
    case 15:
        t = D_80140C68;
        n = 0xB;
        base = 0x63;
        break;
    case 16:
        t = D_80140C70;
        n = 0x1C;
        base = 0;
        break;
    case 17:
        t = D_80140CBC;
        n = 0xA;
        base = 0x143;
        break;
    default:
        return;
    }
    p = D_1F80021C + t[idx].a * 32 + base * 32;
    func_8001D2A8(n, p, p + (t[idx].b + 1) * 32, 0);
}

extern s16 D_800BED82;
extern M2C_UNK D_80140508;
extern M2C_UNK D_801406AC;
void func_8013AC40(void) {
    func_80075448(0xB, &D_801406AC, 0x10, D_800BED82);
    func_80075448(0xC, &D_80140508, 0x10, D_800BED82);
}

// ASM by design: hand-written GTE routine (no stack frame, trapping add / addi / sub: never emitted by gcc 2.8.1).
INCLUDE_ASM("asm/a05/nonmatchings/a05", func_8013AC90);

// ASM by design: hand-written GTE routine (no stack frame, trapping add / addi / sub: never emitted by gcc 2.8.1).
INCLUDE_ASM("asm/a05/nonmatchings/a05", f_UpdateThreeSistersCutsceneActorC);
