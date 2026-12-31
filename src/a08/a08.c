#include "common.h"
#include "game.h"
#include "m2c.h"
#include "gte.h"
#include "psyq/gtemac.h"

extern s8 D_800BF808_c1f7[];
extern u8 D_1F800137;
extern s32 D_1F80009C;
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

    if (D_1F800137 != 0 || D_800BF808_c1f7[5] != 0) {
        return;
    }
    if (M2C_FIELD(a, s16 *, 0x17E) & 0x8200) {
        if (func_8002300C(a, b, 0x20) != 0) {
            if (!(a[0] & 4)) {
                t = (func_80083F50(D_1F80009C + 0x800) * (M2C_FIELD(a, s16 *, 0x80) + 0x20)) >> 12;
                u = func_80083E80(D_1F80009C + 0x800) * (M2C_FIELD(a, s16 *, 0x80) + 0x20);
                M2C_FIELD(a, s16 *, 0x2E) = M2C_FIELD(b, s16 *, 0x2E) + t;
                M2C_FIELD(a, s16 *, 0x36) = M2C_FIELD(b, s16 *, 0x36) - (u >> 12);
            }
            M2C_FIELD(a, s8 *, 0x5F) = func_80077768((s16)(*(u16 *)&D_1F80009C + 0x800), M2C_FIELD(a, s16 *, 0x140), 1) + 2;
        }
    } else if (func_80022F04(a, b) != 0) {
        b[0x29] = 1;
        D_1F800137 = 2;
        D_800BF808_c1f7[0x39] = 1;
    }
}

#define F16(p, o) M2C_FIELD(p, s16 *, o)
#define FU16(p, o) M2C_FIELD(p, u16 *, o)
extern s8 D_800BF80D;
extern u8 D_1F800182;
#define F16(p, o) M2C_FIELD(p, s16 *, o)
#define FU16(p, o) M2C_FIELD(p, u16 *, o)
extern u8 D_1F800182;
void func_8010A670(u8 *a, u8 *b) {
    u8 *q = a + 0x60;
    u32 k;
    s32 s;
    s32 c;

    if (D_1F800137 != 0) {
        return;
    }
    if (D_800BF80D != 0) {
        return;
    }
    if (func_8002300C(a, b, 0x50) == 0) {
        return;
    }
    if (a[0x5F] == 0x10) {
        if ((u16)(FU16(a, 0x84) + (FU16(a, 0x32) - (FU16(b, 0x32) + (FU16(b, 0x86) - FU16(b, 0x84))) + 20)) <= F16(a, 0x86) + 40) {
            k = a[0x46] >> 1;
            if ((s32)k >= 0) {
                if ((s32)k < 2) {
                    s = (func_80083F50(F16(q, 8) + 0x800) * (F16(a, 0x80) + 0x20)) >> 12;
                    c = func_80083E80(F16(q, 8) + 0x800) * (F16(a, 0x80) + 0x20);
                    F16(a, 0x2E) = FU16(b, 0x2E) + s;
                    F16(a, 0x36) = FU16(b, 0x36) - (c >> 12);
                    F16(a, 0x32) = FU16(b, 0x32) + (FU16(b, 0x86) - FU16(b, 0x84));
                } else if ((s32)k < 4) {
                    F16(a, 0x32) = FU16(b, 0x32) + (FU16(b, 0x86) - FU16(b, 0x84));
                    F16(a, 0x2E) = FU16(b, 0x2E);
                    F16(a, 0x36) = FU16(b, 0x36);
                }
            }
            func_8001E860(a, b, 0, 0x100);
        } else {
            func_8001E860(a, b, 0, 0);
        }
        D_1F800182 = 0;
    } else if (!(func_8001E860(a, b, 0, 0) & 0x80)) {
        D_1F800182 = 0;
    }
}

extern u8 **D_1F800158;
extern u8 D_1F80015E;
static inline s32 cyl_test(u8 *a, u8 *b)
{
    s16 dx = *(u16 *)(a + 0x2E) - *(u16 *)(b + 0x2E);
    s16 dz = *(u16 *)(a + 0x36) - *(u16 *)(b + 0x36);
    s32 d = func_80084080(dx * dx + dz * dz);

    if ((u16)d > *(s16 *)(a + 0x80) + *(s16 *)(b + 0x80)) {
        return 0;
    }
    return (u16)((*(u16 *)(a + 0x32) - *(u16 *)(b + 0x32)) + ((*(u16 *)(b + 0x84) + *(u16 *)(a + 0x86)) - *(u16 *)(a + 0x84))) <= *(s16 *)(a + 0x86) + *(s16 *)(b + 0x86);
}
u8 *f_FindOverlappingActiveType1Class0Actor(u8 *a)
{
    u8 **l = D_1F800158;
    u8 *p;

    D_1F800182 = D_1F80015E;
    while (D_1F800182 != 0) {
        p = *l;
        D_1F800182--;
        l++;
        if ((p[0] & 1) && p[2] == 1 && p[3] == 0 && cyl_test(a, p)) {
            return p;
        }
    }
    return NULL;
}

extern u8 D_1F800137;
extern u8 D_800BF840;
extern u16 D_1F80009C_efeb;
extern s16 D_1F80018C;
extern s16 D_1F80018E;
extern u16 D_1F80008C_7310;
void func_8010A9A8(u8 *a, u8 *b)
{
    s16 ang;
    s32 d;
    s32 k;
    s16 t;

    if (!(*(u16 *)(a + 0x17E) & 0x200) && func_8002300C(a, b, *(s16 *)(b + 0x80) * 4) != 0) {
        ang = D_1F80009C_efeb + 0x800;
        b[0x2B] = 1;
        if (D_1F800137 == 0) {
            k = *(u16 *)(a + 0x140) - 0x400;
            d = func_80085690(-(s16)(*(u16 *)(b + 0x36) - *(u16 *)(a + 0x36)), (s16)(*(u16 *)(b + 0x2E) - *(u16 *)(a + 0x2E))) << 4;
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
        if (*(s16 *)(a + 0x80) + *(s16 *)(b + 0x80) + 0x50 >= D_1F80008C_7310) {
            b[0x2B] = 2;
            if (*(s16 *)(a + 0x80) + *(s16 *)(b + 0x80) >= D_1F80008C_7310) {
                s32 x = (func_80083F50(ang) * (*(s16 *)(a + 0x80) + *(s16 *)(b + 0x80))) >> 12;
                s32 z = func_80083E80(ang) * (*(s16 *)(a + 0x80) + *(s16 *)(b + 0x80));
                *(s16 *)(a + 0x2E) = *(s16 *)(b + 0x2E) + x;
                *(s16 *)(a + 0x36) = *(s16 *)(b + 0x36) - (z >> 12);
            }
        }
    }
}

#define H(p, o) (*(s16 *)((u8 *)(p) + (o)))
extern u8 D_800BF808[];
extern u8 D_800BF839;
extern u8 D_1F800236;
static inline void Snap_abb0(u8 *p, s32 x, s32 z)
{
    H(p, 0x2E) = x;
    H(p, 0x36) = z;
    func_80054198(p);
}
s32 func_8010ABB0(u8 *a)
{
    u8 *e = D_800BF808;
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
        x = H(a, 0x2E);
        if (x < 0x1A67) {
            if (H(a, 0x32) < -0x1450 && f == 0) {
                e[0x31] = 7;
                H(e, 0x32) = 0x815;
            }
            if (H(a, 0x32) < -0x1388) {
                Snap_abb0(a, 0x1A66, 0x293B);
            }
        } else if (x < 0x1B35) {
            if (H(a, 0x32) >= -0xF13 && f == 0) {
                func_80054198(a);
                H(e, 0x32) = 0x703;
                e[0x31] = k;
                D_1F800236 = k;
            }
            if (H(a, 0x32) >= -0x10FF) {
                Snap_abb0(a, 0x1B34, 0x279B);
            }
        }
        break;
    case 5:
        if (H(a, 0x2E) >= 0x3480) {
            if (H(a, 0x32) >= -0xF13 && f == 0) {
                e[0x31] = 7;
                H(e, 0x32) = 0x809;
            }
            if (H(a, 0x32) < -0x4000) {
                H(a, 0x32) = -0x4000;
            }
            Snap_abb0(a, 0x3480, 0x1040);
        }
        break;
    case 0x25:
        if (H(a, 0x2E) < 0x1DBC) {
            if (H(a, 0x32) < -0x1450 && f == 0) {
                e[0x31] = 7;
                H(e, 0x32) = 0x816;
            }
            Snap_abb0(a, 0x1DBB, 0x2ACA);
        }
        break;
    case 0x23:
        if (H(a, 0x2E) >= 0x332D) {
            if (f1 == 0) {
                D_1F800236 = 9;
                e[0x31] = 7;
                H(e, 0x32) = 0x811;
            }
            H(a, 0x182) = 0;
            H(a, 0x44) = 0;
        }
        break;
    }
    return D_800BF839;
}

#define H(p, o) (*(s16 *)((u8 *)(p) + (o)))
u8 func_8010AE10(u8 *a)
{
    u8 *g = D_800BF808;
    s32 f = a[0x17B];

    f |= (s8)g[5];
    f |= g[0x31];
    switch (a[0x2A]) {
    case 4:
    case 5:
        if (H(a, 0x2E) < 0x3472) {
            if (H(a, 0x32) >= -0xF13 && f == 0) {
                g[0x31] = 7;
                H(g, 0x32) = 0x802;
            }
            if (H(a, 0x32) < -0x4000) {
                H(a, 0x32) = -0x4000;
            }
            H(a, 0x2E) = 0x3471;
            H(a, 0x36) = 0x1043;
            func_80054198(a);
        }
        break;
    case 0x14:
        if (H(a, 0x36) >= 0x1153 && H(a, 0x32) >= -0x22CD) {
            if (f == 0) {
                g[0x31] = 7;
                H(g, 0x32) = 0x812;
            }
            H(a, 0x2E) = 0x3680;
            H(a, 0x36) = 0x1167;
            func_80054198(a);
        }
        break;
    }
    return D_800BF839;
}

#define H(p,o) (*(s16 *)((u8 *)(p) + (o)))
s32 func_8010AF38(u8 *a) {
    s8 *g = (s8 *)D_800BF808;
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
        if (H(a,0x2E) >= 0x1A4A) {
            if (H(a,0x32) >= -0x1553 && c == 0) {
                g[0x31] = 7;
                H(g,0x32) = 0x804;
            }
            H(a,0x2E) = 0x1A4A;
            H(a,0x36) = 0x2962;
            func_80054198(a);
        }
        break;
    case 0x14:
        if (H(a,0x36) < 0x11DE) {
            if (H(a,0x32) >= -0x22CD) {
                if (c == 0) {
                    g[0x31] = 7;
                    H(g,0x32) = 0x80D;
                }
                H(a,0x2E) = 0x3680;
                H(a,0x36) = 0x11DD;
                func_80054198(a);
            }
        }
        break;
    case 0x23:
        if (H(a,0x2E) < 0x320E && H(a,0x32) >= -0x1643) {
            if (b == 0) {
                D_1F800236 = 9;
                g[0x31] = 7;
                H(g,0x32) = 0x803;
            }
            H(a,0x182) = 0;
            H(a,0x44) = 0;
        }
        break;
    case 0x25:
        if (H(a,0x2E) >= 0x1D9B) {
            if (H(a,0x32) >= -0x1553 && c == 0) {
                g[0x31] = 7;
                H(g,0x32) = 0x805;
            }
            H(a,0x2E) = 0x1D9B;
            H(a,0x36) = 0x2B08;
            func_80054198(a);
        }
        break;
    }
    return D_800BF839;
}

extern u8 D_800BF871;
u8 func_8010AE10(u8 *a);
void func_8010B104(u8 *a)
{
    u8 *g = D_800BF808;

    if (g[0xE] != 0 || a[0] == 2) {
        return;
    }
    if (D_800BF871 < 9) {
        if (func_8010ABB0(a) != 0) {
            D_1F800137 = 2;
            if (D_1F800236 == 9) {
                g[7] = 4;
            } else {
                g[7] = 2;
            }
        }
    } else if (D_800BF871 < 0x10) {
        if (((s32 (*)(u8 *))func_8010AE10)(a) != 0) {
            D_1F800137 = 2;
            g[7] = 2;
        }
    } else {
        if (func_8010AF38(a) != 0) {
            D_1F800137 = 2;
            if (D_1F800236 == 9) {
                g[7] = 4;
            } else {
                g[7] = 2;
            }
        }
    }
}

typedef struct { u16 x, y, z; } PoolPt;
#define H(p, o) (*(s16 *)((u8 *)(p) + (o)))
#define U(p, o) (*(u16 *)((u8 *)(p) + (o)))
extern u16 D_1F8001A8;
extern u16 D_1F800194;
extern s16 D_1F800196;
extern u16 D_1F8001A0_b0de_1f9a;
extern u16 D_1F8001A2_7766;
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
        dx = U(a, 0x2E) - D_801418BC[i].x;
        dz = U(a, 0x36) - D_801418BC[i].z;
        if ((u16)func_80084080(dx * dx + dz * dz) <= H(a, 0x80) + 0x28 &&
            (u16)(U(a, 0x84) + (U(a, 0x32) - D_801418BC[i].y + 0x50)) <= H(a, 0x86) + 0x50) {
            if (H(a, 0x4A) < 0 && func_80023290(a) != 0) {
                a[0x2B] = func_80085690(-dz, dx) >> 4;
                func_80022C0C(a, 1);
            }
            return;
        }
    }
}

#define H(p, o) (*(s16 *)((u8 *)(p) + (o)))
#define U(p, o) (*(u16 *)((u8 *)(p) + (o)))
extern s16 D_1F80019E_3f3f;
extern s16 D_1F8001A4_f18c;
extern u8 D_800BF873;
extern u8 D_1F80027B;
/* func_8010F110, inlined */
static inline void func_8010F110_inl(u8 *a) {
    if (func_8012DE84(a, H(a, 0x32)) != 0) {
        D_1F80019E_3f3f = D_1F8001A4_f18c;
    }
    if (D_1F800137 == 0) {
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
        H(a, 0x4A) = 0;
    }
    a[0x145] = 0;
}
void func_8010B328(u8 *a) {
    s8 *g;
    s16 v[6]; /* unused: retail's frame has the 16 bytes */
    s32 k;

    if (D_800BF873 != 0) {
        return;
    }
    g = D_800BF808_c1f7;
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
    k = U(a, 0x6A) & 0xF00;
    if (!(U(a, 0x6A) & 0x8000)) {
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
        if (U(a, 0x17E) & 0x100) {
            if (a[0x146] == 4 && D_1F80027B != 0) {
                return;
            }
            if (a[5] == 0x2C) {
                return;
            }
            func_8010F110_inl(a);
            return;
        }
        if (D_1F800137 != 0) {
            return;
        }
        a[0] = 3;
        H(a, 0x6A) = 0;
        a[4] = 2;
        a[5] = 4;
        a[6] = 0;
        a[7] = 0;
    } else if (k == 0x700) {
        if (D_1F800137 != 0) {
            return;
        }
        a[0] = 3;
        a[4] = 2;
        a[5] = 5;
        a[6] = 0;
        a[7] = 0;
    }
}

extern s32 D_1F80009C_baed;
extern s32 D_1F800098;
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
    dx = FU16(a, 0x2E) - (FU16(c, 0x2C) + o);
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
        F16(a, 0x2E) = m + (FU16(c, 0x2C) + o);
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

#define FU(p, o) (*(u16 *)((p) + (o)))
#define FS(p, o) (*(s16 *)((p) + (o)))
#define FW(p, o) (*(s32 *)((p) + (o)))
s32 func_8010B9FC(u8 *a, u8 *b)
{
    s16 dx, dz, dy, e, f;
    u16 h, bh, ah;
    u16 r;
    s16 lim;
    s32 k;

    dx = FU(a, 0x2E) - FU(b, 0x2E);
    dz = FU(a, 0x36) - FU(b, 0x36);
    r = func_80084080(dx * dx + dz * dz);
    if (r > FS(a, 0x80) + FS(b, 0x80)) {
        return -1;
    }
    dy = FU(a, 0x32) - FU(b, 0x32);
    bh = FU(b, 0x84); ah = FU(a, 0x84); h = bh + ah;
    if ((u16)(dy + h) > FS(a, 0x86) + FS(b, 0x86)) {
        return -1;
    }
    if (dy < 0) {
        dy = -dy;
        e = h;
        f = -h;
    } else {
        f = e = FU(b, 0x86) - bh + (FU(a, 0x86) - ah);
    }
    D_1F80009C = func_80085690(-dz, dx);
    if (f < 0 && e - dy < 0x1A) {
        if (a[0x145] & 1) {
            return -1;
        }
        FW(a, 0x30) = (FS(b, 0x32) + f) << 16;
        func_80022C78(a);
        return 2;
    }
    if (FS(a, 0x2E) > FS(b, 0x2E)) {
        dx = 0x50;
    } else {
        dx = 0xA0;
    }
    if (dy < dx) {
        if (FS(a, 0x4A) < 0) {
            FS(a, 0x4A) = 0;
        }
        if ((s16)r < FS(a, 0x80) + FS(b, 0x80) - 0x32 && b[0x29] == 0) {
            FS(a, 0x32) = FU(b, 0x32) - FU(a, 0x84);
            func_80022C78(a);
            if (FS(a, 0x16E) == 0) {
                return 2;
            }
            if (D_1F800137 == 0) {
                D_1F800137 = 2;
                b[0x46] = 2;
            }
            func_80053D90(a);
            a[4] = 4;
            a[0x146] = 0;
            a[5] = 0x21;
            a[6] = 0;
            a[7] = 0;
            func_80054D14(a, 4, 3);
            if (FS(a, 0x2E) > FS(b, 0x2E)) {
                b[0x29] = 3;
            } else {
                b[0x29] = 2;
            }
        }
        return 2;
    }
    if (FS(a, 0x80) + FS(b, 0x80) - (s16)r < (k = e - dy)) {
        if (!(a[0] & 4)) {
            s32 m = (func_80083F50(D_1F80009C) * (FS(a, 0x80) + FS(b, 0x80))) >> 12;
            s32 t = func_80083E80(D_1F80009C) * (FS(a, 0x80) + FS(b, 0x80));
            FS(a, 0x2E) = FU(b, 0x2E) + m;
            FS(a, 0x36) = FU(b, 0x36) - (t >> 12);
        }
        if (k >= 0x92) {
            a[0x60] = 1;
        }
        a[0x5F] = func_80077768((s16)D_1F80009C, FS(a, 0x140), 1) + 2;
        return 1;
    }
    if (a[0x145] & 1) {
        return -1;
    }
    FW(a, 0x30) = (FS(b, 0x32) + f) << 16;
    func_80022C78(a);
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
    d = func_80084080(dx * dx + dz * dz);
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
    D_1F80009C = func_80085690(-dz, dx);
    b[0x29] = 1;
    *(s32 *)(a + 0x30) = (*(s16 *)(b + 0x32) + oy) << 16;
    func_80022C78(a);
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
    if ((u16)func_80084080(dx * dx + dz * dz) > *(s16 *)(a + 0x80) + *(s16 *)(b + 0x80)) {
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
    D_1F80009C = func_80085690(-dz, dx);
    b[0x29] = 1;
    *(s32 *)(a + 0x30) = (*(s16 *)(c + 0x30) + k) << 16;
    func_80022C78(a);
}

void func_8010C0BC(u8 *a, u8 *b)
{
    s16 dx = *(s16 *)(a + 0x2E) - *(s16 *)(b + 0x2E);
    s16 dz = *(s16 *)(a + 0x36) - 0x1040;

    if ((u16)func_80084080(dx * dx + dz * dz) <= *(s16 *)(a + 0x80) + *(s16 *)(b + 0x80)
        && (u16)(*(s16 *)(a + 0x32) - *(s16 *)(b + 0x32) + (*(s16 *)(a + 0x84) + *(s16 *)(b + 0x84))) <= *(s16 *)(a + 0x86) + *(s16 *)(b + 0x86)) {
        D_1F80009C = func_80085690(-dz, dx);
        a[0x5F] = func_80077768((s16)D_1F80009C, *(s16 *)(a + 0x140), 1) + 2;
        if (!(a[0] & 4)) {
            s32 temp_s0 = (s32) (func_80083F50(D_1F80009C) * (M2C_FIELD(a, s16 *, 0x80) + M2C_FIELD(b, s16 *, 0x80))) >> 0xC;
            s32 temp_lo = func_80083E80(D_1F80009C) * (M2C_FIELD(a, s16 *, 0x80) + M2C_FIELD(b, s16 *, 0x80));
            M2C_FIELD(a, s16 *, 0x2E) = (s16) (M2C_FIELD(b, u16 *, 0x2E) + temp_s0);
            M2C_FIELD(a, s16 *, 0x36) = (s16) (0x1040 - (temp_lo >> 0xC));
        }
    }
}

extern u8 D_800E7E80[];
void func_8010C22C(u8 *a, u8 *b)
{
    u8 *g = D_800E7E80;
    s16 dx = *(s16 *)(a + 0x2E) - *(s16 *)(b + 0x2E);
    s16 dz = *(s16 *)(a + 0x36) - 0x1040;
    u16 d = func_80084080(dx * dx + dz * dz);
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
        func_8001DC9C(a, b, 0, 0);
        D_1F800137 = 2;
        D_800E7E80[0] |= 4;
        return;
    }
    func_8001E860(a, b, 0, 0);
}

extern s32 func_80084080();
extern s32 func_80085690();
s32 func_8010C378(u8 *a, u8 *b, u8 *c)
{
    s16 dx = U(a, 0x2E) - U(c, 0x2C);
    s16 dz = U(a, 0x36) - U(c, 0x34);
    s32 d = func_80084080(dx * dx + dz * dz);
    s16 dy;
    s16 h;
    s16 e;
    s16 y0;
    s16 t;
    s32 ang;

    if ((u16)d > H(a, 0x80) + H(b, 0x80)) {
        return -1;
    }
    dy = U(a, 0x32) - U(c, 0x30);
    h = U(b, 0x84) + U(a, 0x84);
    if ((u16)(dy + h) > H(a, 0x86) + H(b, 0x86)) {
        return -1;
    }
    ang = func_80085690(-dz, dx);
    e = U(a, 0x80) + U(b, 0x80) - d;
    y0 = dy;
    D_1F80009C = ang;
    if (dy < 0) {
        dy = -dy;
    } else {
        h = (U(b, 0x86) - U(b, 0x84)) + (U(a, 0x86) - U(a, 0x84));
    }
    t = h - dy;
    if (y0 < -(H(a, 0x84) / 2)) {
        return e >= t;
    }
    if (e < t) {
        return 2;
    }
    return 3;
}

static inline void push_inl(u8 *a, u8 *b) {
    s32 s = (func_80083F50(D_1F80009C) * (H(a, 0x80) + H(b, 0x80))) >> 12;
    s32 c = func_80083E80(D_1F80009C) * (H(a, 0x80) + H(b, 0x80));
    H(a, 0x2E) = U(b, 0x2E) + s;
    H(a, 0x36) = U(b, 0x36) - (c >> 12);
}
static inline s32 near_inl(u8 *a, u8 *p) {
    s16 dx = U(a, 0x2E) - U(p, 0x2C);
    s16 dz = U(a, 0x36) - U(p, 0x34);

    if ((u16)func_80084080(dx * dx + dz * dz) > H(a, 0x80) + 0x64) {
        return 0;
    }
    if ((u16)((U(a, 0x32) - U(p, 0x30)) + (u16)(U(a, 0x84) + 0x32)) > H(a, 0x86) + 0x64) {
        return 0;
    }
    D_1F80009C = func_80085690(-dz, dx);
    return 1;
}
void func_8010C538(u8 *a, u8 *b) {
    s32 r;

    if (H(a, 0x16E) == 0) {
        return;
    }
    if (b[0xBF] != 0) {
        return;
    }
    if (b[3] & 0x80) {
        r = func_8001F40C(a, b, 1);
        if (r < 0) {
            return;
        }
    } else {
        r = func_8010C378(a, b, *(s32 *)(b + 0xC0));
        if (r < 0) {
            if (U(a, 0x17E) & 0x200) {
                return;
            }
            if (D_1F800137 != 0) {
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
            if (b[0x46] == 1 || H(a, 0x16E) == 1) {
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
                func_8001FDB4(b, -0x7FFF, 3, 0x1C);
            } else if (b[0x5E] != 0) {
                func_8001FDB4(b, -0x7FF7, 3, 0x1C);
            }
            return;
        }
        goto def;
    case 2:
        if (!(b[0] & 0xA)) {
            return;
        }
        if (U(a, 0x17E) & 0x200) {
            return;
        }
        if (a[0] & 4) {
            return;
        }
        push_inl(a, b);
        return;
    default:
    def:
        if (U(a, 0x17E) & 0x200) {
            return;
        }
        if (!(a[0] & 4)) {
            push_inl(a, b);
        }
    tail:
        a[0x2B] = D_1F80009C >> 4;
        func_80022D08(a, b, 1, 0);
        break;
    }
}

#define FU(p, o) (*(u16 *)((p) + (o)))
#define FS(p, o) (*(s16 *)((p) + (o)))
#define FW(p, o) (*(s32 *)((p) + (o)))
extern u8 D_1F800253;
static inline s32 c90c_chk(u8 *a, u8 *c)
{
    s16 dx, dz;
    u16 r;

    dx = FU(a, 0x2E) - FU(c, 0x2C);
    dz = FU(a, 0x36) - FU(c, 0x34);
    r = func_80084080(dx * dx + dz * dz);
    if (r > FS(a, 0x80) + 40) {
        return 0;
    }
    {
        s32 dy = FU(a, 0x32) - FU(c, 0x30);
        s32 hh = FU(a, 0x84) + 25;
        if ((u16)(dy + hh) > FS(a, 0x86) + 50) {
            return 0;
        }
    }
    D_1F80009C = func_80085690(-dz, dx);
    return 1;
}
s32 func_8010C90C(u8 *a, u8 *b)
{
    s16 dx, dz, dy, e, f;
    u16 h, bh, ah;
    u16 r;

    if (c90c_chk(a, *(u8 **)(b + 0xCC))) {
        a[0x2B] = D_1F80009C >> 4;
        func_80022D08(a, b, 1, 1);
        return 1;
    }
    dx = FU(a, 0x2E) - FU(b, 0x2E);
    dz = FU(a, 0x36) - FU(b, 0x36);
    r = func_80084080(dx * dx + dz * dz);
    if (r > FS(a, 0x80) + FS(b, 0x80)) {
        return 0;
    }
    dy = FU(a, 0x32) - FU(b, 0x32);
    ah = FU(a, 0x84); bh = FU(b, 0x84); h = ah + bh;
    if ((u16)(dy + h) > FS(a, 0x86) + FS(b, 0x86)) {
        return 0;
    }
    if (dy < 0) {
        dy = -dy;
        e = h;
        f = -h;
    } else {
        f = e = FU(b, 0x86) - bh + (FU(a, 0x86) - ah);
    }
    D_1F80009C = func_80085690(-dz, dx);
    if (f < 0 && e - dy < 0x1A) {
        if (a[0x145] & 1) {
            return 0;
        }
    } else if (FS(a, 0x80) + FS(b, 0x80) - (s16)r < e - dy) {
        if (!(a[0] & 4)) {
            s32 m = (func_80083F50(D_1F80009C) * (FS(a, 0x80) + FS(b, 0x80))) >> 12;
            s32 t = func_80083E80(D_1F80009C) * (FS(a, 0x80) + FS(b, 0x80));
            FS(a, 0x2E) = FU(b, 0x2E) + m;
            FS(a, 0x36) = FU(b, 0x36) - (t >> 12);
        }
        a[0x5F] = func_80077768((s16)D_1F80009C, FS(a, 0x140), 1) + 2;
        a[0x2B] = D_1F80009C >> 4;
        func_80022D08(a, 0, 1, 1);
        return 1;
    }
    if (f <= 0) {
        if (a[0x145] & 1) {
            return 0;
        }
        a[0x29] = 1;
        {
            s32 by = FS(b, 0x32);
            FS(a, 0x4A) = 0;
            FW(a, 0x30) = (by + f) << 16;
        }
        b[0x29] = 1;
        if (a[4] < 2) {
            if (a[5] != 0x18) {
                a[0x29] = 1;
                a[0x145] = 0;
                FS(a, 0x50) = 0;
                a[0x148] = 0;
                a[5] = 0x18;
                a[6] = 0xE;
                a[7] = 0;
            }
        } else {
            func_80022C78(a);
        }
        return 2;
    }
    if (D_1F800098 == 0) {
        {
            s32 by = FS(b, 0x32);
            D_1F800253 = 4;
            FW(a, 0x30) = (by + f) << 16;
        }
        if (a[0x145] == 1) {
            if (FS(a, 0x4A) < 0) {
                FS(a, 0x4A) = 0;
            }
        }
    }
    a[0x2B] = D_1F80009C >> 4;
    func_80022D08(a, 0, 1, 1);
    return 3;
}

void func_8010CD84(u8 *a, u8 *b)
{
    s32 r;

    if (*(u16 *)(a + 0x17E) & 0x200) {
        return;
    }
    r = func_8001F40C(a, b, 0);
    if (r < 0) {
        return;
    }
    if (a[0x144] == 1 && r < 2) {
        if (*(s16 *)(a + 0x17E) & 0x8000) {
            func_8001F830(a, b);
            return;
        }
        func_8001FDB4(b, -0x7FFC, 0x10, 0x1E);
        return;
    }
    if (!(a[0] & 4)) {
        s32 temp_s0 = (s32) (func_80083F50(D_1F80009C) * (M2C_FIELD(a, s16 *, 0x80) + M2C_FIELD(b, s16 *, 0x80))) >> 0xC;
        s32 temp_lo = func_80083E80(D_1F80009C) * (M2C_FIELD(a, s16 *, 0x80) + M2C_FIELD(b, s16 *, 0x80));
        M2C_FIELD(a, s16 *, 0x2E) = (s16) (M2C_FIELD(b, u16 *, 0x2E) + temp_s0);
        M2C_FIELD(a, s16 *, 0x36) = (s16) (M2C_FIELD(b, u16 *, 0x36) - (temp_lo >> 0xC));
    }
    a[0x60] = 1;
    a[0x5F] = func_80077768((s16)D_1F80009C, *(s16 *)(a + 0x140), 1) + 2;
}

#define S8(p, o) (*(s8 *)((u8 *)(p) + (o)))
extern s32 func_80083E80();
extern s32 func_80083F50();
extern void func_80022C78();
extern s32 func_80077768();
extern s32 func_80074590();
extern s32 func_800538E0();
void func_8010CED8(u8 *a, u8 *b)
{
    s16 dx, dz, dy, oy, hh, pen, ady;
    u16 r;
    s32 t;
    s32 v;
    s32 an;
    s32 sa;

    dx = U(a, 0x2E) - U(b, 0x2E);
    dz = U(a, 0x36) - U(b, 0x36);
    r = func_80084080(dx * dx + dz * dz);
    if (r > H(a, 0x80) + H(b, 0x80)) {
        return;
    }
    dy = U(a, 0x32) - U(b, 0x32);
    {
    u16 bh = U(b, 0x84);
    u16 ah = U(a, 0x84);
    do {
        hh = bh + ah;
    } while (0);
    ady = dy;
    { register s32 s __asm__("$4"); s = (u16)(dy + hh);
    if (s > (s16)(U(a, 0x86)) + H(b, 0x86)) { return; } }
    if (0) {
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
    D_1F80009C = func_80085690(-dz, dx);
    if (oy < 0 && pen - ady < 0x28) {
        goto vertical;
    }
    if (H(a, 0x80) + H(b, 0x80) - (s16)r < pen - ady) {
        if (pen - ady >= 0x92) {
            a[0x60] = 1;
        }
        v = func_80077768(*(s16 *)&D_1F80009C, H(a, 0x140), 1) + 2;
        a[0x5F] = v;
        if (a[0] & 4) {
            return;
        }
        if (v & 1) {
            an = U(a, 0x140);
        } else {
            an = U(a, 0x140) + 0x800;
        }
        if (b[3] == 5) {
            sa = an << 16;
            sa >>= 16;
            dx = (u32)(func_80083F50(sa) * (H(a, 0x80) + H(b, 0x80) - 6)) >> 12;
            dz = (u32)(func_80083E80(sa) * (H(a, 0x80) + H(b, 0x80) - 6)) >> 12;
        } else {
            sa = an << 16;
            sa >>= 16;
            dx = (u32)(func_80083F50(sa) * (H(a, 0x80) + H(b, 0x80))) >> 12;
            dz = (u32)(func_80083E80(sa) * (H(a, 0x80) + H(b, 0x80))) >> 12;
        }
        U(a, 0x2E) = U(b, 0x2E) + dx;
        U(a, 0x36) = U(b, 0x36) - dz;
        return;
    }
vertical:
    *(s32 *)(a + 0x30) = (H(b, 0x32) + oy) << 16;
    if (a[0x145] & 1) {
        return;
    }
    H(a, 0x44) = (s16)U(a, 0x44) >> 1;
    if (a[0x46] == 0xE5) {
        if (S8(b, 0x29) < 2) {
            b[0x29] = 2;
            return;
        }
        if (b[0x29] < 2) {
            return;
        }
        if (++S8(b, 0x29) < 4) {
            return;
        }
        func_80022C78(a);
        a[5] = 2;
        a[6] = 1;
        a[7] = 0;
        a[0x145] = 1;
        a[0x144] = 0;
        a[0x29] = 0;
        func_80074590(0x1D, 0, 0);
        H(a, 0x58) = 0;
        func_80054D14(a, 0x13, 2);
        if (a[0x181] == 0) {
            func_800538E0(a, a + 0x2C, 0);
        } else {
            a[0x181] = 0;
        }
        func_80074590(0xD, -6, 0);
        return;
    }
    b[0x29] = 1;
    a[0x29] = 1;
    if (a[4] < 2) {
        if (a[5] == 0x18) {
            return;
        }
        if (a[5] == 0x17 && H(a, 0x4A) < 0) {
            return;
        }
        H(a, 0x4A) = -0x4000;
        a[0x145] = 0;
        H(a, 0x50) = 0;
        a[0x148] = 0;
        a[5] = 0x18;
        a[6] = 0xF;
        a[7] = 0;
        return;
    }
    func_80022C78(a);
}

typedef struct { u8 pad[0x17E]; u16 f17E; } TS;
#define UH(p, o) (*(u16 *)((u8 *)(p) + (o)))
extern s32 func_80022F04();
extern s32 func_8001F830();
#define PUSH(ang) \
    { \
        s32 px = (func_80083F50(ang) * (H(a, 0x80) + H(b, 0x80))) >> 12; \
        s32 pz = func_80083E80(ang) * (H(a, 0x80) + H(b, 0x80)); \
        H(a, 0x2E) = UH(b, 0x2E) + px; \
        H(a, 0x36) = UH(b, 0x36) - (pz >> 12); \
    }
#define LIFTTAIL(top, max, tail) \
    { \
        s32 t = (top); \
        s32 cur; \
        s32 d; \
        s32 y = H(a, 0x32); \
        cur = UH(a, 0x32); \
        if (y < (s16)t) { \
            d = t - cur; \
            t = d; \
            d <<= 16; d >>= 16; \
            if (d > (max)) { \
                t = (max); \
            } \
            H(a, 0x32) = cur + t; \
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
        if (D_800BF873 != 0) {
            func_8001EC3C(a, b);
        }
        break;
    case 1:
        if (D_800BF873 != 0) {
            break;
        }
        dx = UH(a, 0x2E) - UH(b, 0x2E);
        dz = UH(a, 0x36) - UH(b, 0x36);
        if ((func_80084080(dx * dx + dz * dz) & 0xFFFF) > H(a, 0x80) + H(b, 0x80)) {
            break;
        }
        dy = UH(a, 0x32) - UH(b, 0x32);
        if (UH(a, 0x17E) & 0x100) {
            dy += UH(a, 0x84) + UH(b, 0x84);
            if ((dy & 0xFFFF) > H(a, 0x86) + H(b, 0x84)) {
                break;
            }
        } else {
            dy += UH(a, 0x84) + UH(b, 0x84);
            if ((dy & 0xFFFF) > H(a, 0x86) + H(b, 0x86)) {
                break;
            }
        }
        D_1F80009C = func_80085690(-dz, dx);
        if (!(((TS *)a)->f17E & 0x100)) {
            if (!(a[0] & 4)) {
                PUSH(D_1F80009C);
            }
            if (D_1F800137 != 0) {
                break;
            }
            if (a[0] & 6) {
                break;
            }
            k = D_1F80009C;
            a[4] = 2;
            a[5] = 2;
            a[0] = 3;
            a[6] = 0;
            H(a, 0x172) = 0x78;
            k >>= 4;
            a[0x2B] = k;
        } else {
            if (a[0x164] != 0) {
                break;
            }
            H(a, 0x44) = H(a, 0x44) >> 1;
            LIFTTAIL(UH(b, 0x32) + (UH(a, 0x86) - UH(a, 0x84)), 6, H(a, 0x4A) += 0x200);
        }
        break;
    case 2:
        if (D_800BF873 != 0) {
            break;
        }
        if (a[0x181] != 0) {
            break;
        }
        if (func_80022F04(a, b) == 0) {
            break;
        }
        a[0x5F] = 2;
        PUSH(H(a, 0x140) + 0x800);
        if (!(UH(a, 0x17E) & 0x100)) {
            if (D_1F800137 != 0) {
                break;
            }
            if (a[0] & 6) {
                break;
            }
            k = D_1F80009C;
            a[0] = 3;
            a[4] = 2;
            a[5] = 2;
            a[6] = 0;
            H(a, 0x172) = 0x78;
            k >>= 4;
            a[0x2B] = k;
        } else {
            LIFTTAIL(UH(b, 0x32) + (UH(a, 0x86) - UH(a, 0x84)) + (UH(b, 0x86) - UH(b, 0x84)), 0x10, H(a, 0x4A) = 0);
        }
        break;
    case 3:
        if (D_800BF873 != 0) {
            break;
        }
        if (a[0x181] != 0) {
            break;
        }
        if (func_8001F830(a, b) == 0) {
            break;
        }
        if (UH(a, 0x17E) & 0x100) {
            if (a[0x164] != 0) {
                break;
            }
            H(a, 0x44) = H(a, 0x44) >> 1;
            LIFTTAIL(UH(b, 0x32) + (UH(a, 0x86) - UH(a, 0x84)) + (UH(b, 0x86) - UH(b, 0x84)), 0x10, H(a, 0x4A) = 0);
        } else {
            if (D_1F800137 != 0) {
                break;
            }
            if (a[0] & 6) {
                break;
            }
            k = D_1F80009C;
            a[4] = 2;
            a[5] = 2;
            a[0] = 3;
            a[6] = 0;
            H(a, 0x172) = 0x78;
            k >>= 4;
            a[0x2B] = k;
        }
        break;
    case 4:
        if (D_800BF873 != 0) {
            break;
        }
        if (a[0x181] != 0) {
            break;
        }
        if (func_80022F04(a, b) == 0) {
            break;
        }
        if (!(UH(a, 0x17E) & 0x100)) {
            if (!(a[0] & 4)) {
                PUSH(D_1F80009C);
            }
            if (D_1F800137 != 0) {
                break;
            }
            if (a[0] & 6) {
                break;
            }
            k = D_1F80009C;
            a[4] = 2;
            a[5] = 2;
            a[0] = 3;
            a[6] = 0;
            H(a, 0x172) = 0x78;
            k >>= 4;
            a[0x2B] = k;
        } else {
            if (a[0x164] != 0) {
                break;
            }
            H(a, 0x44) = H(a, 0x44) >> 1;
            LIFTTAIL(UH(b, 0x32) + (UH(a, 0x86) - UH(a, 0x84)) + (UH(b, 0x86) - UH(b, 0x84)), 6, H(a, 0x4A) += 0x200);
        }
        break;
    }
}

#define HU(p,o) (*(u16 *)((u8 *)(p) + (o)))
#define W_bd21(p,o) (*(s32 *)((u8 *)(p) + (o)))
extern s32 D_1F800088;
extern s32 D_1F80008C_f832;
extern u8 *D_1F800084_66c9;
extern u8 *D_1F800080_ddd3;
void func_8010D9AC(u8 *a, u8 *b) {
    u8 *c;
    s16 dx;
    s16 dz;
    s32 r;

    c = *(u8 **)(b + 0xC0);
    dx = HU(a,0x14C) - HU(c,0x2C);
    dz = HU(a,0x150) - HU(c,0x34);
    if ((func_80084080(dx * dx + dz * dz) & 0xFFFF) > H(b,0x80) + D_1F800088) {
        r = 0;
    } else if ((u16)(HU(a,0x14E) - HU(c,0x30) + (HU(b,0x84) + HU(a,0x68))) > H(b,0x86) + H(a,0x68) * 2) {
        r = 0;
    } else {
        { s32 v = func_80085690(-dz, dx);
        r = 1;
        D_1F80008C_f832 = v; }
        { u16 p = HU(a,0x32); u16 q = HU(c,0x30);
        D_1F800084_66c9 = c;
        H(a,0x156) = p - q; }
    }
    if (r) {
        u16 t;
        H(a,0x156) = 0;
        t = HU(b,0x80);
        a[0x164] = 2;
        D_1F800080_ddd3 = b;
        D_1F800182 = 0;
        H(a,0x152) = t;
    }
}

void func_8010DAF0(u8 *a, u8 *b)
{
    u8 *t = a + 0x60;
    u16 h = *(u16 *)(b + 0x86);

    *(u16 *)(b + 0x86) = *(s16 *)(b + 0x84) * 2 + 0x46;
    if (func_80022F04(a, b) == 0) {
        *(u16 *)(b + 0x86) = h;
        return;
    }
    *(u16 *)(b + 0x86) = h;
    if (a[0x5F] == 0x10) {
        switch (a[0x46] >> 1) {
        case 0:
        case 1: {
            s32 temp_s0 = (s32) (func_80083F50(*(s16 *)(t + 8) + 0x800) * (M2C_FIELD(a, s16 *, 0x80) + M2C_FIELD(b, s16 *, 0x80))) >> 0xC;
            s32 temp_lo = func_80083E80(*(s16 *)(t + 8) + 0x800) * (M2C_FIELD(a, s16 *, 0x80) + M2C_FIELD(b, s16 *, 0x80));
            M2C_FIELD(a, s16 *, 0x2E) = (s16) (M2C_FIELD(b, u16 *, 0x2E) + temp_s0);
            M2C_FIELD(a, s16 *, 0x36) = (s16) (M2C_FIELD(b, u16 *, 0x36) - (temp_lo >> 0xC));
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
        s32 r = func_8001E860(a, b, 0, 0x200);

        b[0x2B] = 1;
        if (!(r & 0x80)) {
            D_1F800182 = 0;
        }
    }
}

extern u16 D_1F80008C;
#define H(p, o) (*(s16 *)((u8 *)(p) + (o)))
#define U(p, o) (*(u16 *)((u8 *)(p) + (o)))
extern u16 D_1F80018E_f9ee;
extern u16 D_1F80018C_c065;
void func_8010DC80(u8 *a, u8 *b)
{
    s32 k;
    s32 g;
    s32 m;
    s32 c;
    s32 x, y;
    if (H(a, 0x17E) & 0x8200) {
        if (func_8002300C(a, b, H(b, 0x80)) == 0) {
            return;
        }
        k = D_1F80009C_efeb + 0x800;
        goto near;
    }
    if (func_8002300C(a, b, H(b, 0x80) * 4) == 0) {
        return;
    }
    k = D_1F80009C_efeb + 0x800;
    b[0x2B] = 1;
    if (D_1F800137 == 0) {
        m = U(a, 0x140) - 0x400;
        g = func_80085690(-(s16)(U(b, 0x36) - U(a, 0x36)), (s16)(U(b, 0x2E) - U(a, 0x2E))) << 4;
        if (abs((s16)(g - m * 16)) < 0x1000) {
            D_1F80018E_f9ee = 0x4100;
            D_1F80018C_c065 = U(a, 0x140) - 0x400;
            D_800BF840 = 0x42;
        } else {
            c = U(a, 0x140) + 0x400;
            if (abs((s16)(g - c * 16)) < 0x1000) {
                D_1F80018C_c065 = c;
                D_1F80018E_f9ee = 0x4200;
                D_800BF840 = 0x43;
            }
        }
    }
    if (D_1F80008C > H(a, 0x80) + H(b, 0x80) + 0x50) {
        return;
    }
    b[0x2B] = 2;
near:
    if (H(a, 0x80) + H(b, 0x80) < D_1F80008C) {
        return;
    }
    x = (func_80083F50((s16)k) * (H(a, 0x80) + H(b, 0x80))) >> 12;
    y = (func_80083E80((s16)k) * (H(a, 0x80) + H(b, 0x80))) >> 12;
    U(a, 0x2E) = U(b, 0x2E) + x;
    U(a, 0x36) = U(b, 0x36) - y;
}

extern u8 **D_1F800140;
extern u8 D_1F800146;
extern u8 **D_1F80014C;
extern u8 D_1F800152;
u8 *func_8010DEB4(void) {
    u8 **pp;
    u8 **qq;
    u8 *p;
    u8 *e = D_800E7E80;
    pp = D_1F800140;
    D_1F800080_ddd3 = 0;
    for (D_1F800182 = D_1F800146; D_1F800182 != 0;) {
        p = *pp++;
        D_1F800182--;
        if ((p[0] & 1) && p[0xC] == 9 && p[2] == 0x17 &&
            func_8002300C(e, p, *(s16 *)(p + 0x80) * 2) != 0) {
            D_1F800080_ddd3 = p;
            D_1F800182 = 0;
            p[0x2B] = 2;
        }
    }
    if (D_1F800080_ddd3 != 0) {
        return D_1F800080_ddd3;
    }
    {
        qq = D_1F80014C;
        for (D_1F800182 = D_1F800152; D_1F800182 != 0;) {
            p = *qq++;
            D_1F800182--;
            if (p[0] & 1) {
                if (p[2] == 0x32) {
                    if (func_8002300C(e, p, *(s16 *)(p + 0x80)) != 0) {
                        D_1F800182 = 0;
                        D_1F800080_ddd3 = p;
                        p[0x2B] = 2;
                    }
                } else if (p[2] == 0x4E) {
                    if (p[0x5E] == 1) {
                        D_1F800182 = 0;
                        D_1F800080_ddd3 = p;
                    }
                }
            }
        }
    }
    return D_1F800080_ddd3;
}

extern u8 **D_1F800154;
extern u8 D_1F80015C;
extern u8 D_1F800183;
extern u8 D_1F800150;
extern u8 **D_1F80013C;
extern u8 D_1F800144;
#define TOWER_SCAN_LIST(e)                                          \
    {                                                    \
        u8 **m;                                          \
        u8 *o;                                           \
        D_1F800182 = D_1F800150;                         \
        while (D_1F800182 != 0) {                        \
            D_1F800182--;                                \
        }                                                \
        m = D_1F80013C;                                  \
        D_1F800182 = D_1F800144;                         \
        while (D_1F800182 != 0) {                        \
            o = *m;                                      \
            D_1F800182--;                                \
            m++;                                         \
            if ((o[0] & 1) && o[2] == 8) {               \
                func_8002423C(e, o);                     \
            }                                            \
        }                                                \
    }
void func_8010E080(void)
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

extern s16 D_1F800144_138c;
extern s16 D_1F800150_058c;
extern u8 **D_1F800148;
extern s32 func_80023A04();
void func_8010E2A4(void)
{
    u8 **q;
    u8 **p;
    u8 *a;
    u8 *b;
    q = D_1F80013C;
    D_1F800183 = *(u8 *)&D_1F800144_138c;
    if (D_1F800150_058c == 0) {
        return;
    }
    while (D_1F800183 != 0) {
        a = *q;
        D_1F800183--;
        q++;
        if (a[0] != 2 && !(a[0] & 8)) {
            p = D_1F800148;
            D_1F800182 = *(u8 *)&D_1F800150_058c;
            while (D_1F800182 != 0) {
                b = *p;
                D_1F800182--;
                p++;
                if (b[0] & 1) {
                    switch (b[2]) {
                    case 12:
                    case 31:
                        func_8002421C(a, b);
                        break;
                    case 0x54:
                        if (func_80023A04(a, b, 4) == 2) {
                            a[0x29] = 1;
                        }
                        break;
                    }
                }
            }
        }
    }
}

extern u8 D_1F800182;
extern u8 D_1F800182;
extern u8 D_1F800182;
extern u8 D_1F800182;
void func_8010E420(void)
{
    u8 **l;
    u8 n = D_1F800144;
    u8 k;

    D_1F800183 = n;
    if (n < 2) {
        return;
    }
    l = D_1F80013C;
    for (D_1F800183 = n - 1; D_1F800183 != 0; D_1F800183--) {
        k = (*l++)[0];
        if (k != 2 && k != 7) {
            for (D_1F800182 = D_1F800183; D_1F800182 != 0; D_1F800182--) {
            }
        }
    }
}

extern u8 D_800BFAD7;
void func_8010E4CC(u8 *a) {
    u8 *b;
    u8 **p;
    s32 r;
    s32 q;

    p = D_1F80013C;
    for (D_1F800182 = *(u8 *)&D_1F800144_138c; D_1F800182 != 0;) {
        b = *p;
        D_1F800182--;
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
            func_800205CC(a, b);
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
            if (func_80022F04(a, b) == 0) break;
            if (b[3] == 0 || D_800BFAD7 == 0) {
                a[0x2B] = D_1F80009C >> 4;
                func_80022D08(a, b, 1, 0);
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
            r = func_8001F40C(a, b, 1);
            if (r < 0) break;
            if (b[0x5E] != 0) {
                if (HU(a,0x17E) & 0x200) break;
                b[0x5F] = func_80077768((s16)(*(u16 *)&D_1F80009C + 0x800), H(b,0x60), 1) + 2;
                a[0x2B] = D_1F80009C >> 4;
                func_80022D08(a, b, 1, 0);
            } else {
                b[0x5F] = func_80077768((s16)(*(u16 *)&D_1F80009C + 0x800), H(b,0x60), 1) + 2;
                func_8001FF7C(a, b, r, 1);
            }
            break;
        case 92:
            q = func_8001F40C(a, b, 1);
            if (q < 0) break;
            b[0x2B] = (D_1F80009C + 0x800) >> 4;
            if (func_8001FF7C(a, b, q, 1) == 1) break;
            b[0] = 2;
            b[4] = 2;
            b[5] = 2;
            b[6] = 0;
            break;
        case 38:
            func_80020364(a, b, 0);
            break;
        case 80:
        case 86:
            func_80020364(a, b, 0);
            break;
        }
    }
}

void func_8010E7C0(u8 *a) {
    u8 *b;
    u8 **p;
    s16 dx;
    s16 dz;

    p = D_1F800148;
    for (D_1F800182 = *(u8 *)&D_1F800150_058c; D_1F800182 != 0;) {
        b = *p;
        D_1F800182--;
        p++;
        if (!(b[0] & 1)) continue;
        switch (b[2]) {
        case 3:
            f_ResolveTombaInteractiveCylinderContact(a, b, *(s32 *)(b + 0xC0));
            break;
        case 14:
        case 15:
        case 57:
            func_8001FAE0(a, b);
            break;
        case 12:
            func_80020868(a, b);
            break;
        case 80:
            if (func_8002311C(a, b) == 1) {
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
            func_8001FC50(a, b);
            break;
        case 24:
        c24:
            func_80020B08(a, b);
            break;
        case 18:
        case 78:
        case 84:
        case 88:
            func_8002311C(a, b);
            break;
        case 82:
            func_8010BDE4(a, b);
            break;
        case 103:
            dx = HU(a,0x2E) - HU(b,0x2E);
            dz = HU(a,0x36) - HU(b,0x36);
            if ((func_80084080(dx * dx + dz * dz) & 0xFFFF) > H(a,0x80) + 0xC8) break;
            if ((u16)(HU(a,0x84) + (HU(a,0x32) - HU(b,0x32) + 0x140)) > H(a,0x86) + 0x140) break;
            b[0x29] = 1;
            func_8001F830(a, b);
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

extern u8 *D_800F2738;
void func_8010EA88(void) {
    u8 *a;
    u8 *b;
    u8 **p;
    s32 r;
    s32 q;

    if (D_1F800144_138c == 0) return;
    for (a = D_800F2738; a != 0; a = *(u8 **)(a + 0x24)) {
        if (!(a[0] & 1)) continue;
        if (a[0x2B] != 0) continue;
        p = D_1F80013C;
        for (D_1F800182 = *(u8 *)&D_1F800144_138c; D_1F800182 != 0;) {
            b = *p;
            D_1F800182--;
            p++;
            if (!(b[0] & 1)) continue;
            switch (b[2]) {
            case 8:
                func_80021394(a, b, 0x100);
                break;
            case 0x5F:
                if (b[0xBF] != 0) break;
                if (b[3] & 0x80) {
                    if (func_80022F04(a, b) == 0) break;
                    r = func_8001E860(a, b, 0, 0);
                    b[0x47] = 1;
                    if (r & 0x80) break;
                    goto zero;
                } else {
                    if (func_80022E04(a, b, *(s32 *)(b + 0xD4)) != 0) {
                        if (!(func_8001E860(a, b, *(s32 *)(b + 0xD4), 0) & 0x80)) {
                            D_1F800182 = 0;
                        }
                    }
                    if (b[0x5E] == 0) break;
                    if (func_80022E04(a, b, *(s32 *)(b + 0xC0)) == 0) break;
                    if (func_8001DC9C(a, b, *(s32 *)(b + 0xC0), 0) & 0x80) break;
                }
            zero:
                D_1F800182 = 0;
                break;
            case 0x60:
                if (func_80022F04(a, b) == 0) break;
                q = func_8001E860(a, b, 0, 0x400);
                if (q & 0x10) goto zero;
                if (!(q & 0x80)) D_1F800182 = 0;
                b[0x2B] = (a[0x46] & 1) + 2;
                break;
            case 0x5B:
                func_80021F34(a, b);
                break;
            case 0x5E:
                if (b[0x5E] == 0) func_8002192C(a, b, 0);
                break;
            case 0x5C:
                func_8002192C(a, b, 1);
                break;
            case 0x50:
                func_80021DF4(a, b);
                break;
            }
        }
    }
}

#define SP_CNT D_1F800182
void func_8010ED98(void) {
    u8 *a;
    u8 *b;
    u8 **p;

    if (D_1F800150_058c == 0) return;
    for (a = D_800F2738; a != 0; a = *(u8 **)(a + 0x24)) {
        if (!(a[0] & 1)) continue;
        if (a[0x2B] != 0) continue;
        p = D_1F800148;
        for (SP_CNT = *(u8 *)&D_1F800150_058c; SP_CNT != 0;) {
            b = *p;
            SP_CNT--;
            p++;
            if (!(b[0] & 1)) continue;
            switch (b[2]) {
            case 3:
                if (func_8002313C(a, b, *(s32 *)(b + 0xC0)) != 0) {
                    func_8001E860(a, b, *(s32 *)(b + 0xC0), 0x400);
                    { s32 t = D_1F80009C; b[0x2B] = 1; b[0x46] = t >> 4; }
                    if (a[0x5E] != 0) b[0x2B] = 0x81;
                    SP_CNT = 0;
                }
                break;
            case 12:
                func_80023618(a, b);
                break;
            case 87:
                func_8010C22C(a, b);
                break;
            case 90:
                { s32 t = b[3]; if (t < 6) { if (t != 0) func_800216B4(a, b, 0); } }
                break;
            case 101:
                func_8010A670(a, b);
                break;
            case 18:
            case 77:
            case 80:
            case 103:
                func_800216B4(a, b, 0);
                break;
            case 88:
                func_8010DAF0(a, b);
                break;
            }
        }
    }
}

extern u8 D_800BF80F;
/* func_8010F288, inlined */
static inline void func_8010F288_inl(u8 *p)
{
    if (D_800BF808[0xE] != 0 && p[0x16B] == 8) {
        u16 h = *(u16 *)(D_800BF808 + 0xA);

        if (!(p[0x145] & 1) && !(*(s16 *)(p + 0x32) < (s16)h - *(s16 *)(p + 0x62))) {
            *(s16 *)(p + 0x32) = h - *(s16 *)(p + 0x62);
            func_80022C78(p);
            p[0x29] |= 0x80;
        }
    } else {
        func_8010B328(p);
    }
    if (D_1F800137 == 0 && D_800BF80F == 0) {
        func_8010B104(p);
    }
}
void func_8010EF9C(void)
{
    u8 *p = D_800E7E80;

    func_8002288C(p);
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
        func_80022760(p);
        func_8010E4CC(p);
    case 2:
        if (*(u32 *)(p + 0x158) < 2) {
            func_8010E7C0(p);
        }
        break;
    }
    func_80022554();
    func_8010EA88();
    func_8010ED98();
    func_8010E080();
    func_8010E2A4();
    func_8010E420();
    func_8010F288_inl(p);
}

void func_8010F110(u8 *a) {
    if (func_8012DE84(a, H(a, 0x32)) != 0) {
        D_1F80019E_3f3f = D_1F8001A4_f18c;
    }
    if (D_1F800137 == 0) {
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
        H(a, 0x4A) = 0;
    }
    a[0x145] = 0;
}

extern u16 D_800BF812;
void func_8010F214(u8 *p)
{
    u16 h = D_800BF812;

    if (!(p[0x145] & 1) && !(*(s16 *)(p + 0x32) < (s16)h - *(s16 *)(p + 0x62))) {
        *(s16 *)(p + 0x32) = h - *(s16 *)(p + 0x62);
        func_80022C78(p);
        p[0x29] |= 0x80;
    }
}

void func_8010F288(u8 *p)
{
    if (D_800BF808[0xE] != 0 && p[0x16B] == 8) {
        u16 h = *(u16 *)(D_800BF808 + 0xA);

        if (!(p[0x145] & 1) && !(*(s16 *)(p + 0x32) < (s16)h - *(s16 *)(p + 0x62))) {
            *(s16 *)(p + 0x32) = h - *(s16 *)(p + 0x62);
            func_80022C78(p);
            p[0x29] |= 0x80;
        }
    } else {
        func_8010B328(p);
    }
    if (D_1F800137 == 0 && D_800BF80F == 0) {
        func_8010B104(p);
    }
}

void func_8010F35C(u8 *a, u8 *b)
{
    s32 r = func_8001F40C(a, b, 1);

    if (r >= 0) {
        b[0x2B] = (*(s32 *)0x1F80009C + 0x800) >> 4;
        if (func_8001FF7C(a, b, r, 1) != 1) {
            b[0] = 2;
            b[4] = 2;
            b[5] = 2;
            b[6] = 0;
        }
    }
}

s32 func_8010F3D8(s32 arg0, s32 arg1) {
    return f_ResolveTombaInteractiveCylinderContact(arg0, arg1, M2C_FIELD(arg1, s32 *, 0xC0));
}

extern u8 D_1F800182;
extern u8 D_1F800182;
void f_ResolveActorPairImpactContact(u8 *a, u8 *b)
{
    s32 v;

    if (func_8002313C(a, b, *(void **)(b + 0xC0)) != 0) {
        func_8001E860(a, b, *(void **)(b + 0xC0), 0x400);
        v = D_1F80009C;
        b[0x2B] = 1;
        b[0x46] = v >> 4;
        if (a[0x5E] != 0) {
            b[0x2B] = 0x81;
        }
        D_1F800182 = 0;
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
        if (func_80022F04(a) == 0) {
            return;
        }
        r = func_8001E860(a, b, 0, 0);
        b[0x47] = 1;
        if (!(r & 0x80)) {
            D_1F800182 = 0;
        }
    } else {
        if (func_80022E04(a, b, *(s32 *)(b + 0xD4)) != 0) {
            if (!(func_8001E860(a, b, *(s32 *)(b + 0xD4), 0) & 0x80)) {
                D_1F800182 = 0;
            }
        }
        if (b[0x5E] == 0) {
            return;
        }
        if (func_80022E04(a, b, *(s32 *)(b + 0xC0)) == 0) {
            return;
        }
        if (!(func_8001DC9C(a, b, *(s32 *)(b + 0xC0), 0) & 0x80)) {
            D_1F800182 = 0;
        }
    }
}

void func_8010F590(u8 *a, u8 *b)
{
    if (func_80022F04(a, b) != 0) {
        s32 r = func_8001E860(a, b, 0, 0x400);
        if (r & 0x10) {
            D_1F800182 = 0;
            return;
        }
        if (!(r & 0x80)) {
            D_1F800182 = 0;
        }
        b[0x2B] = (a[0x46] & 1) + 2;
    }
}

void func_8010F614(u8 *a, u8 *b)
{
    if (func_80022F04(a, b) != 0) {
        if (b[3] == 0 || D_800BFAD7 == 0) {
            a[0x2B] = *(s32 *)0x1F80009C >> 4;
            func_80022D08(a, b, 1, 0);
        }
        b[0] = 2;
        b[4] = 2;
        b[5] = 2;
        b[6] = 0;
    }
}

#define UH(p, o) (*(u16 *)((u8 *)(p) + (o)))
#define W_d1fb(p, o) (*(s32 *)((u8 *)(p) + (o)))
#define P(p, o) (*(u8 **)((u8 *)(p) + (o)))
extern s32 func_8001F40C();
void func_8010F6A4(u8 *a, u8 *b) {
    s32 r = func_8001F40C(a, b, 1);
    if (r < 0) {
        return;
    }
    if (b[0x5E] != 0) {
        s32 *p;
        if (UH(a, 0x17E) & 0x200) {
            return;
        }
        p = &D_1F80009C;
        b[0x5F] = func_80077768((s16)(*(u16 *)p + 0x800), H(b, 0x60), 1) + 2;
        a[0x2B] = *p >> 4;
        func_80022D08(a, b, 1, 0);
    } else {
        b[0x5F] = func_80077768((s16)(*(u16 *)&D_1F80009C + 0x800), H(b, 0x60), 1) + 2;
        func_8001FF7C(a, b, r, 1);
    }
}

void func_8010F790(void *a0, u8 *a1)
{
    if (a1[0x5E] == 0) {
        func_8002192C(a0, a1, 0);
    }
}

void func_8010F7C0(void *a0, u8 *a1)
{
    s32 v = a1[3];

    if (v < 6) {
        if (v != 0) {
            func_800216B4(a0, a1, 0);
        }
    }
}

extern u8 D_1F800182;
extern u8 **D_1F80013C;
extern u8 D_1F800144;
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

    for (D_1F800182 = D_1F800150; D_1F800182 != 0; D_1F800182--) {
    }
    list = D_1F80013C;
    D_1F800182 = D_1F800144;
    while (D_1F800182 != 0) {
        e = *list++;
        D_1F800182--;
        if ((e[0] & 1) && e[2] == 8) {
            func_8002423C(a0, e);
        }
    }
}

extern s32 D_1F800080;
s32 func_8010F8D4(u8 *a)
{
    u8 **l = D_1F80014C;
    u8 *p;
    D_1F800182 = D_1F800152;
    while (D_1F800182 != 0) {
        p = *l;
        D_1F800182--;
        l++;
        if ((p[0] & 1) && p[2] == 0x58) {
            func_8010D9AC(a, p);
        }
    }
    return D_1F800080;
}

s32 f_TryStartWaterTempleSwimPlaneChange(u8 *a) {
    u16 k;

    if (D_1F800137 != 0) {
        return 0;
    }
    if ((H(a, 0x16C) & 0xC000) != 0xC000) {
        return 0;
    }
    func_8004766C(a);
    if ((*(s32 *)(a + 0x148) & 0xA0000) == 0xA0000) {
        func_80047B5C(a, 1);
        if (D_1F8001A8 & 2) {
            a[0x61] = 0x20;
            D_1F80018E = 0x1100;
            D_1F800194 = D_1F8001A2_7766 & 0xFFF;
            D_1F800196 = D_1F8001A0_b0de_1f9a & 0xFFF;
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
        D_1F800194 = D_1F8001A2_7766 & 0xFFF;
        D_1F800196 = D_1F8001A0_b0de_1f9a & 0xFFF;
        if (a[5] != 0x2B) {
            a[5] = 0x2B;
            a[6] = 0;
        }
        return 2;
    }
    if ((*(s32 *)(a + 0x148) & 0x60000) == 0x60000 && (k & 4)) {
        a[0x61] = 0x10;
        D_1F80018E = 0x1000;
        D_1F800194 = D_1F8001A2_7766 & 0xFFF;
        D_1F800196 = D_1F8001A0_b0de_1f9a & 0xFFF;
        if (a[5] != 0x2A) {
            a[5] = 0x2A;
            a[6] = 0;
        }
        return 1;
    }
    return 0;
}

#define W_d1fb(p, o) (*(s32 *)((u8 *)(p) + (o)))
extern u16 D_1F80017C_0fe7;
void f_UpdateWaterTempleTombaWaterSurfaceMotion(u8 *a, s32 b) {
    s32 d;
    s16 t;
    s16 v[6];

    if (a[0x145] & 1) {
        return;
    }
    if (a[0x78] != 0) {
        d = 0x64 - U(a, 0x84);
    } else if (H(a, 0x17E) < 0) {
        d = -0xA;
    } else {
        d = -0x14;
    }
    switch (a[7]) {
    case 0:
        func_80058304(a, 2);
        H(a, 0x182) = 0;
        if (func_8012DE84(a, H(a, 0x32)) != 0) {
            D_1F80019E_3f3f = D_1F8001A4_f18c;
        }
        if ((U(a, 0x6A) & 0xF00) == 0x200) {
            {
                s32 k = 0x1400;
                H(a, 0x50) = k;
                a[7] = 2;
                W_d1fb(a, 0x30) -= k << 8;
            }
            break;
        }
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
        W_d1fb(a, 0x30) += H(a, 0x50) << 8;
        if ((s16)(H(a, 0x50) -= 0x180) <= 0) {
            a[7]++;
        }
        break;
    case 2:
        if (a[0x78] == 0) {
            func_800312D4(0x903, a + 0x2C, -0xA);
        }
        a[7]++;
    case 3:
    case 4:
        W_d1fb(a, 0x30) -= H(a, 0x50) << 8;
        if (a[7] == 3) {
            H(a, 0x50) = U(a, 0x50) + 0x180;
        } else {
            H(a, 0x50) = U(a, 0x50) + 0x80;
        }
        if (H(a, 0x50) >= 0x1000) {
            H(a, 0x50) = 0x1000;
        }
        if (D_1F80019E_3f3f + (s16)d >= H(a, 0x32)) {
            H(a, 0x32) = D_1F80019E_3f3f;
            func_800312D4(0x909, a + 0x2C, -0xA);
            H(a, 0x32) += d;
            if (a[0x146] == 0 && a[0x78] == 0 && !(a[0x14A] & 2)) {
                a[7] = 6;
            } else {
                a[7] = 5;
            }
            H(a, 0x50) = 0;
        }
        break;
    case 5:
        W_d1fb(a, 0x30) += H(a, 0x50) << 8;
        if ((s16)(H(a, 0x50) += 0x80) >= 0x600) {
            H(a, 0x50) = 0;
            a[7]--;
        }
        break;
    case 6:
        if (b != 0) {
            b = 3;
        } else {
            b = 7;
        }
        if (D_1F80019E_3f3f + (s16)d < H(a, 0x32)) {
            W_d1fb(a, 0x30) -= H(a, 0x50) << 8;
            if ((s16)(H(a, 0x50) += 0x100) >= 0x1000) {
                H(a, 0x50) = 0x1000;
            }
        } else if (a[0x146] != 0 || (a[0x14A] & 2)) {
            a[7] = 5;
        }
        if (!(D_1F80017C_0fe7 & b)) {
            v[1] = U(a, 0x2E) + ((func_80083F50(H(a, 0x56) + 0x800) * 200) >> 12);
            v[3] = D_1F80019E_3f3f + 0x1E;
            v[5] = U(a, 0x36) - ((func_80083E80(H(a, 0x56) + 0x800) * 200) >> 12);
            func_800312D4(8, v, -0x50);
        }
        break;
    }
    if (D_1F80019E_3f3f + H(a, 0x62) / 2 < H(a, 0x32)) {
        a[0x148] = 1;
    } else {
        a[0x148] = 0;
    }
}

extern u16 D_800BFE56;
void f_UpdateWaterTempleTombaSwimDepthVelocity(u8 *a) {
    s32 m;
    s32 n;
    s32 k;
    s16 v;

    if (!(D_800BFE56 & 0x100)) {
        m = 0x1000;
        n = 0x1800;
    } else {
        m = 0x800;
        n = 0xC00;
    }
    k = (U(a, 0x6A) >> 12) & 7;
    if (k >= 6) {
        if (H(a, 0x142) == 0) {
            if (H(a, 0x182) == 0) {
                if (k == 6) {
                    H(a, 0x182) = 0x200;
                } else {
                    H(a, 0x182) = -0x200;
                }
            } else if (k == 6) {
                H(a, 0x182) = U(a, 0x182) + 0x40;
            } else {
                H(a, 0x182) = U(a, 0x182) - 0x40;
            }
            {
                s16 t = m;
                if (H(a, 0x182) > t) {
                    H(a, 0x182) = m;
                } else if (H(a, 0x182) < -t) {
                    H(a, 0x182) = -m;
                }
            }
        } else {
            if (k == 6) {
                H(a, 0x182) = U(a, 0x182) + (H(a, 0x142) >> 1);
            } else {
                H(a, 0x182) = U(a, 0x182) - (H(a, 0x142) >> 1);
            }
            {
                s16 t = n;
                if (H(a, 0x182) > t) {
                    H(a, 0x182) = n;
                } else if (H(a, 0x182) < -t) {
                    H(a, 0x182) = -n;
                }
            }
        }
    } else {
        v = abs(H(a, 0x182)) - 0x100;
        if (v <= 0) {
            H(a, 0x182) = 0;
        } else if (H(a, 0x182) < 0) {
            H(a, 0x182) = -v;
        } else {
            H(a, 0x182) = v;
        }
    }
}

#define W_d1fb(p, o) (*(s32 *)((u8 *)(p) + (o)))
extern u16 D_1F8001A6;
extern u16 D_800E7E68;
extern u16 D_1F800170;
static inline s32 snap_inl(u8 *a) {
    s32 r;
    u16 t, p, q;

    H(a, 0x16C) = 0;
    H(a, 0x6A) = 0;
    if (func_8012DE84(a, H(a, 0x32)) != 0) {
        if (D_1F80019E_3f3f < D_1F8001A4_f18c - 0x1F4) {
            r = 0;
        } else {
            t = D_1F8001A4_f18c;
            p = D_1F8001A6;
            q = D_1F8001A8;
            D_1F80019E_3f3f = t;
            H(a, 0x6A) = p;
            H(a, 0x16C) = q;
            func_80049674(a);
            r = 1;
            H(a, 0x142) = D_1F8001A2_7766;
        }
    } else {
        r = 0;
    }
    return r;
}
static inline void swim_inl(u8 *a, s32 b) {
    s32 k;
    s16 v;

    func_80056B48(a, 0);
    f_UpdateWaterTempleTombaSwimDepthVelocity(a);
    W_d1fb(a, 0x2C) += H(a, 0x48) * H(a, 0x182);
    W_d1fb(a, 0x34) += H(a, 0x4C) * H(a, 0x182);
    W_d1fb(a, 0x30) += H(a, 0x4A) * H(a, 0x182);
    if (a[0x16B] == 0 && a[0x61] == 0) {
        func_80054650(a, 0);
    } else {
        a[0x5F] &= 0xFB;
    }
    f_UpdateWaterTempleTombaWaterSurfaceMotion(a, b);
    func_80055D5C(a);
    func_80055284(a);
    if (snap_inl(a) == 0) {
        func_80056D44(a, 0);
    } else if (func_80055390(a) == 0) {
        k = 1;
        if (U(a, 0x6A) & 0x10) {
            a[5] = 0x2B;
            a[6] = 0;
        } else {
            k = 0;
        }
        if (k == 0) {
            f_TryStartWaterTempleSwimPlaneChange(a);
        }
    } else if (a[5] == 6 || a[5] == 2) {
        v = U(a, 0x44) + U(a, 0x182);
        if (v < 0) {
            if (v < -H(a, 0x15E)) {
                v = -U(a, 0x15E);
            }
        } else if (H(a, 0x15E) < v) {
            v = U(a, 0x15E);
        }
        H(a, 0x44) = v;
    }
}
void f_UpdateWaterTempleTombaSwimming(u8 *a) {
    func_80076D68(a);
    switch (a[6]) {
    case 0:
        a[0x16A] = 0;
        H(a, 0x182) = 0;
        H(a, 0x50) = 0;
        a[0x17B] = 1;
        H(a, 0x58) = 0;
        a[0x145] = 0;
        func_80053D90(a);
        a[0x181] = 1;
        a[0x146] = 0;
        a[7] = 0;
        a[6]++;
        f_UpdateWaterTempleTombaWaterSurfaceMotion(a, 0);
        func_80054D14(a, 0xDC, 4);
        H(a, 0x4A) = 0;
    case 1:
        H(a, 0x58) = 0;
        func_80055E28(a, 1);
        if (!(a[0x14A] & 2)) {
            a[6]++;
        } else if (a[0x149] & 2) {
            func_80054D14(a, 0xDD, 6);
        }
        func_80056878(a, a[0x14A], 0);
        swim_inl(a, 0);
        break;
    case 2:
        func_80055E28(a, 1);
        if (a[0x14A] & 2) {
            func_80054D14(a, 0xDC, 6);
            a[6]--;
            func_80056878(a, a[0x14A], 0);
        } else {
            func_80054D14(a, 0xDB, 6);
            if (D_800E7E68 & D_1F800170) {
                H(a, 0x40) = 8;
                H(a, 0x42) = 1;
                a[6]++;
                func_80056878(a, a[0x14A], 1);
            } else {
                func_80056878(a, a[0x14A], 0);
            }
        }
        swim_inl(a, 0);
        if ((u16)(D_1F80017C_0fe7 % 15) == 0) {
            func_80074590(0x33, 0, 0);
        }
        func_800552B8(a);
        break;
    case 3:
        func_80076D68(a);
        func_80055E28(a, 1);
        if (a[0x14A] & 2) {
            func_80054D14(a, 0xDC, 6);
            a[6] = 1;
            func_80056878(a, a[0x14A], 0);
        } else {
            if (D_800E7E68 & D_1F800170) {
                H(a, 0x40) = 8;
                H(a, 0x42)++;
                func_80056878(a, a[0x14A], H(a, 0x42));
            } else {
                func_80056878(a, a[0x14A], 0);
            }
            if (--H(a, 0x40) == 0) {
                a[6]--;
            }
        }
        swim_inl(a, 1);
        if ((u16)(D_1F80017C_0fe7 % 7) == 0) {
            func_80074590(0x33, 0, 0);
        }
        func_800552B8(a);
        break;
    }
}

extern s32 D_1F800084;
extern u16 D_800ECF54;
s32 func_8012DE84(u8 *a, s16 y);
void f_UpdateWaterTempleTombaSwimPlaneSwitcherAction(u8 *arg)
{
    u8 *a = arg;
    s32 s;
    s32 k;

    switch (a[6]) {
    case 0:
        H(a, 0x58) = 0;
        func_80054198(a);
        a[6]++;
        func_80054D14(a, 0xDD, 6);
    case 1:
    case 3:
        {
            s32 t = D_1F800194;
            t &= 0xFFF;
            if ((H(a, 0x56) = func_800776F8(t, H(a, 0x56), 0x100)) == t) {
                a[6]++;
            }
        }
        func_80076D68(a);
        snap_inl(a);
        break;
    case 2:
        func_80055E28(a, 0);
        s = f_TryStartWaterTempleSwimPlaneChange(a);
        if (!(s & 1)) {
            a[0x61] = 0;
            a[6]++;
            a[0x147] = a[0x14A] & 1;
            func_80054198(a);
            if (a[0x147] != 0) {
                D_1F800194 = (U(a, 0x140) - 0x800) & 0xFFF;
            } else {
                D_1F800194 = U(a, 0x140);
            }
        } else {
            a[0] |= 4;
            if (D_1F800196 == (s16)D_1F800194) {
                a[0x147] = 0;
            } else {
                a[0x147] = 1;
            }
            func_80054198(a);
            func_8004766C(a);
            k = D_1F80018E_f9ee & 0x100;
            func_8004960C(a, k != 0);
            if (s == 1) {
                a[0x61] = 0x11;
                s = a[0x16C] >> 4;
                D_800BF840 = 0x80;
            } else {
                a[0x61] = 0x21;
                s = (U(a, 0x16C) & 0xF00) >> 8;
                D_800BF840 = 0x81;
            }
            if (s & 8) {
                a[6] = 9;
                H(a, 0x40) = 0xA;
            } else {
                if (s & 4) {
                    H(a, 0x40) = -0x3800;
                } else {
                    H(a, 0x40) = -0x2800;
                }
                a[6] = 6;
            }
            H(a, 0x140) = D_1F800196;
        }
        func_80076D68(a);
        snap_inl(a);
        break;
    case 4:
        H(a, 0x172) = 0x1E;
        a[5] = 0x1D;
        a[0x61] = 0;
        a[6] = 1;
        a[0] &= 3;
        func_80076D68(a);
        f_UpdateWaterTempleTombaWaterSurfaceMotion(a, 0);
        snap_inl(a);
        break;
    case 5:
        break;
    case 6:
        {
            s32 t = U(a, 0x40);
            s32 c = a[0x147];
            a[7] = 0;
            H(a, 0x6A) = 0;
            a[0x181] = 0;
            H(a, 0x182) = 0;
            H(a, 0x58) = 0;
            H(a, 0x4A) = t;
            if (c == 0) {
                H(a, 0x44) = 0x1400;
            } else {
                H(a, 0x44) = -0x1400;
            }
        }
        func_80054D14(a, 0x63, 0);
        a[0x29] = 0;
        a[6]++;
    case 7:
        func_80076D68(a);
        func_80056B48(a, 1);
        func_80054650(a, 1);
        func_80055D5C(a);
        func_800574E0(a, 0x11);
        if (a[0x144] == 1) {
            a[0x144] = 2;
        }
        if (a[0x145] == 2) {
            func_80054D14(a, 0x64, 3);
        }
        if (H(a, 0x4A) >= -0x13FF) {
            W_d1fb(a, 0x158) = func_80024548(a, 1);
        }
        if (W_d1fb(a, 0x158) != 0) {
            W_d1fb(a, 0x10) = D_1F800084;
            a[0x145] = 0;
            a[0x144] = 0;
            a[0x14A] = a[0x147] | 2;
            func_80074590(5, 0, 0);
            a[6] = 0xB;
            func_80054D14(a, 0x40, 2);
            H(a, 0x40) = 3;
            break;
        }
        if (a[0x29] != 0) {
            a[0x144] = 0;
            func_80054D14(a, 0x65, 2);
            H(a, 0x44) = 0;
            a[5] = 0xA;
            a[6]++;
            break;
        }
        if (a[0x181] != 0) {
            a[0x144] = 0;
            func_80054D14(a, 0xDC, 6);
            H(a, 0x44) = 0;
            a[7] = 0;
            H(a, 0x40) = 6;
            a[6]++;
            snap_inl(a);
        }
        break;
    case 8:
        func_80076D68(a);
        if (--H(a, 0x40) == 0) {
            H(a, 0x40) = 3;
            a[6]++;
        }
        f_UpdateWaterTempleTombaWaterSurfaceMotion(a, 0);
        snap_inl(a);
        break;
    case 9:
        if (a[0x147] & 1) {
            H(a, 0x44) = -0x1000;
        } else {
            H(a, 0x44) = 0x1000;
        }
        a[6]++;
        func_80054D14(a, 0xDB, 6);
        snap_inl(a);
    case 10:
        func_80076D68(a);
        func_80056B48(a, 0);
        f_UpdateWaterTempleTombaWaterSurfaceMotion(a, 0);
        func_80055D5C(a);
        snap_inl(a);
        if ((u16)(D_1F80017C_0fe7 % 7) == 0) {
            func_80074590(0x33, 0, 0);
        }
        if (H(a, 0x40) == 0) {
            if ((H(a, 0x16C) & 0xC000) == 0xC000) {
                a[0x61] = 0x21;
                a[5] = 0x2B;
                a[6] = 1;
                break;
            }
        } else {
            H(a, 0x40)--;
        }
        if (!(U(a, 0x6A) & 0x10)) {
            a[6] = 4;
            func_80054D14(a, 0xDC, 8);
        }
        break;
    case 11:
        func_80076D68(a);
        if (--H(a, 0x40) != 0) {
            break;
        }
        func_80054198(a);
        H(a, 0x6A) = 0;
        func_80054D14(a, 0x41, 0);
        a[6]++;
        break;
    case 12:
        W_d1fb(a, 0x2C) += H(a, 0x48) << 12;
        W_d1fb(a, 0x34) += H(a, 0x4C) << 12;
        W_d1fb(a, 0x30) += H(a, 0x4A) << 12;
        U(a, 0x2E) += (func_80083F50(H(a, 0x56)) * 2) >> 12;
        U(a, 0x36) -= (func_80083E80(H(a, 0x56)) * 2) >> 12;
        func_80076D68(a);
        if (H(a, 0x17E) >= 0) {
            k = 0x4A;
        } else {
            k = 0x25;
        }
        s = func_80046A44(a, k, (s16)-U(a, 0x68), k);
        if (s == 0) {
            break;
        }
        func_80048654(a);
        {
            s32 p = D_1F8001A0_b0de_1f9a;
            s32 q = D_1F8001A2_7766;
            H(a, 0x140) = p;
            H(a, 0x58) = q + 0x400;
            if ((u32)(s - 2) < 2) {
                func_80074590(4, 0, 0);
                a[7] = 0;
                a[6]++;
            } else {
                if (!(D_1F80017C_0fe7 & 3)) {
                    func_80074590(5, 3, -0x3C);
                }
            }
        }
        break;
    case 13:
        func_8006483C(a, 1);
        func_80054650(a);
        if (a[0x29] != 0) {
            H(a, 0x4A) = 0;
            a[5] = 0xA;
            a[0x144] = 0;
            W_d1fb(a, 0x158) = 0;
            a[0x164] = 0;
            a[7] = 0;
            H(a, 0x44) = 0;
            a[0x145] = 0;
            a[6]++;
            func_8005314C(a);
            func_80054D14(a, 0x16, 6);
        } else if (a[0x181] != 0) {
            H(a, 0x4A) = 0;
            a[0x144] = 0;
            W_d1fb(a, 0x158) = 0;
            a[0x164] = 0;
            a[7] = 0;
            H(a, 0x44) = 0;
            a[0x145] = 0;
            a[6]++;
            func_8005314C(a);
            func_80054D14(a, 0xDC, 6);
            snap_inl(a);
        }
        break;
    case 14:
        if ((D_800ECF54 & 0xA0) || func_80076D68(a) != 2) {
            a[6] = 9;
        }
        f_UpdateWaterTempleTombaWaterSurfaceMotion(a, 0);
        snap_inl(a);
        break;
    }
}

void f_UpdateWaterTempleTombaSwimPlaneTransitionAction(u8 *a) {
    s32 s;

    switch (a[6]) {
    case 0:
        if (U(a, 0x6A) & 0x20) {
            a[0x147] = 0;
        } else {
            a[0x147] = 1;
        }
        H(a, 0x58) = 0;
        func_80054198(a);
        a[0x61] = 0x21;
        a[0] |= 4;
        if (!(U(a, 0x6A) & 0x40)) {
            if (a[0x147] != 0) {
                H(a, 0x44) = -0x1000;
            } else {
                H(a, 0x44) = 0x1000;
            }
            H(a, 0x40) = 2;
            a[6]++;
            func_80054D14(a, 0xDB, 6);
            snap_inl(a);
        } else {
            a[6] = 6;
            func_80054D14(a, 0x63, 2);
        }
        func_800551C4(a);
        break;
    case 1:
        if ((u16)(D_1F80017C_0fe7 % 7) == 0) {
            func_80074590(0x33, 0, 0);
        }
        func_80076D68(a);
        func_80056B48(a, 0);
        f_UpdateWaterTempleTombaWaterSurfaceMotion(a, 0);
        func_80055D5C(a);
        snap_inl(a);
        if ((H(a, 0x16C) & 0xC000) == 0xC000) {
            if (H(a, 0x40) != 0) {
                H(a, 0x40)--;
            } else {
                func_80047B5C(a, 0);
                if (D_1F8001A8 & 8) {
                    D_1F80018E = 0x2000;
                    D_1F800194 = D_1F8001A2_7766 & 0xFFF;
                    D_1F800196 = D_1F8001A0_b0de_1f9a & 0xFFF;
                    a[6]++;
                }
            }
        }
        break;
    case 2:
        a[6]++;
        func_80054D14(a, 0xDC, 6);
        func_80055C9C(a, D_1F800196);
        if (a[0x147] = func_80055E28(a, 0) & 1) {
            D_1F800194 = (D_1F800196 - 0x800) & 0xFFF;
        } else {
            D_1F800194 = D_1F800196;
        }
        func_80054198(a);
        f_UpdateWaterTempleTombaWaterSurfaceMotion(a, 0);
        snap_inl(a);
        break;
    case 3:
        func_80076D68(a);
        s = D_1F800194;
        s &= 0xFFF;
        if ((H(a, 0x56) = func_800776F8(s, H(a, 0x56), 0x100)) == s) {
            a[6]++;
        }
        f_UpdateWaterTempleTombaWaterSurfaceMotion(a, 0);
        snap_inl(a);
        break;
    case 4:
        func_8004766C(a);
        func_8004960C(a, 0);
        H(a, 0x140) = D_1F800196;
        snap_inl(a);
        func_80076D68(a);
        a[0x61] = 0x20;
        if (U(a, 0x6A) & 0x10) {
            a[6] = 0xC;
        } else {
            if (D_1F800196 == (s16)D_1F800194) {
                a[0x147] = 0;
            } else {
                a[0x147] = 1;
            }
            func_80054198(a);
            a[6]++;
        }
        f_UpdateWaterTempleTombaWaterSurfaceMotion(a, 0);
        snap_inl(a);
        break;
    case 11:
        func_80054D14(a, 0xDC, 6);
    case 5:
        func_80076D68(a);
        H(a, 0x172) = 0x1E;
        a[5] = 0x1D;
        a[0x61] = 0;
        a[6] = 1;
        a[0] &= 3;
        f_UpdateWaterTempleTombaWaterSurfaceMotion(a, 0);
        snap_inl(a);
        break;
    case 12:
        snap_inl(a);
        if (U(a, 0x6A) & 0x20) {
            a[0x147] = 0;
        } else {
            a[0x147] = 1;
        }
        H(a, 0x58) = 0;
        func_80054198(a);
        if (a[0x147] != 0) {
            H(a, 0x44) = -0x1000;
        } else {
            H(a, 0x44) = 0x1000;
        }
        a[6]++;
        func_80054D14(a, 0xDB, 6);
        func_800551C4(a);
        break;
    case 13:
        if ((u16)(D_1F80017C_0fe7 % 7) == 0) {
            func_80074590(0x33, 0, 0);
        }
        func_80076D68(a);
        func_80056B48(a, 0);
        f_UpdateWaterTempleTombaWaterSurfaceMotion(a, 0);
        func_80055D5C(a);
        snap_inl(a);
        if (!(U(a, 0x6A) & 0x10)) {
            func_80054198(a);
            a[6] = 0xB;
        }
        break;
    case 6:
        H(a, 0x6A) = 0;
        a[0x181] = 0;
        a[7] = 0;
        H(a, 0x58) = 0;
        if (a[0x147] == 0) {
            H(a, 0x44) = 0x1000;
        } else {
            H(a, 0x44) = -0x1000;
        }
        H(a, 0x4A) = -0x3000;
        a[0x29] = 0;
        a[6]++;
    case 7:
        func_80076D68(a);
        func_80056B48(a, 1);
        func_80055D5C(a);
        func_800574E0(a, 0x11);
        if (a[0x144] == 1) {
            a[0x144] = 2;
        }
        if (a[0x145] == 2) {
            func_80054D14(a, 0x67, 8);
        }
        if (a[0x29] != 0) {
            a[0x144] = 0;
            a[5] = 0xB;
            func_80054D14(a, 0x17, 2);
            H(a, 0x44) = 0;
            a[6]++;
            if ((H(a, 0x16C) & 0xC000) == 0xC000) {
                func_80047B5C(a, 0);
                if (D_1F8001A8 & 8) {
                    D_1F80018E = 0x2000;
                    D_1F800194 = D_1F8001A2_7766 & 0xFFF;
                    D_1F800196 = D_1F8001A0_b0de_1f9a & 0xFFF;
                    func_8004960C(a, 0);
                    a[0x61] = 0x20;
                    H(a, 0x140) = D_1F800196;
                    H(a, 0x40) = 2;
                }
            } else {
                if (a[0x147] != 0) {
                    H(a, 0x44) = -0x1000;
                } else {
                    H(a, 0x44) = 0x1000;
                }
                a[6] = 1;
                H(a, 0x40) = 2;
                func_80054D14(a, 4, 4);
            }
        } else if (a[0x181] != 0) {
            func_80054D14(a, 0xDC, 6);
            H(a, 0x44) = 0;
            a[7] = 0;
            if ((H(a, 0x16C) & 0xC000) == 0xC000) {
                a[6]++;
                func_80047B5C(a, 0);
                if (D_1F8001A8 & 8) {
                    D_1F80018E = 0x2000;
                    D_1F800194 = D_1F8001A2_7766 & 0xFFF;
                    D_1F800196 = D_1F8001A0_b0de_1f9a & 0xFFF;
                    func_8004960C(a, 0);
                    a[0x61] = 0x20;
                    H(a, 0x140) = D_1F800196;
                    H(a, 0x40) = 2;
                }
            } else {
                if (a[0x147] != 0) {
                    H(a, 0x44) = -0x1000;
                } else {
                    H(a, 0x44) = 0x1000;
                }
                a[6] = 1;
                H(a, 0x40) = 2;
                func_80054D14(a, 0xDB, 6);
            }
            snap_inl(a);
        }
        break;
    case 8:
        func_80076D68(a);
        if (--H(a, 0x40) == 0) {
            a[6]++;
            func_80055C9C(a, D_1F800196);
            a[0x147] = func_80055E28(a, 0) & 1;
            func_80054198(a);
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
        func_80076D68(a);
        s = D_1F800194;
        s &= 0xFFF;
        if ((H(a, 0x56) = func_800776F8(s, H(a, 0x56), 0x100)) == s) {
            a[6]++;
        }
        f_UpdateWaterTempleTombaWaterSurfaceMotion(a, 0);
        snap_inl(a);
        break;
    case 10:
        a[0x61] = 0x20;
        func_80076D68(a);
        if (D_1F800196 == (s16)D_1F800194) {
            a[0x147] = 0;
        } else {
            a[0x147] = 1;
        }
        func_80054198(a);
        a[6]++;
        f_UpdateWaterTempleTombaWaterSurfaceMotion(a, 0);
        snap_inl(a);
        break;
    }
}

#define W_d1fb(p, o) (*(s32 *)((u8 *)(p) + (o)))
void f_UpdateWaterTempleTombaAirborneWaterMotion(u8 *a, s32 b) {
    s32 r;
    u16 t, p, q;

    func_80055284();
    func_80056B48(a, 1);
    f_UpdateWaterTempleTombaSwimDepthVelocity(a);
    W_d1fb(a, 0x2C) += H(a, 0x48) * H(a, 0x182);
    W_d1fb(a, 0x34) += H(a, 0x4C) * H(a, 0x182);
    W_d1fb(a, 0x30) += H(a, 0x4A) * H(a, 0x182);

    if (a[0x16B] == 0 && a[0x61] == 0) {
        func_80054650(a, 0);
    } else {
        a[0x5F] &= 0xFB;
    }
    f_UpdateWaterTempleTombaWaterSurfaceMotion(a, b);
    func_80055D5C(a);
    H(a, 0x16C) = 0;
    H(a, 0x6A) = 0;
    if (func_8012DE84(a, H(a, 0x32)) != 0) {
        if (D_1F80019E_3f3f < D_1F8001A4_f18c - 0x1F4) {
            r = 0;
        } else {
            t = D_1F8001A4_f18c;
            p = D_1F8001A6;
            q = D_1F8001A8;
            D_1F80019E_3f3f = t;
            H(a, 0x6A) = p;
            H(a, 0x16C) = q;
            func_80049674(a);
            r = 1;
            H(a, 0x142) = D_1F8001A2_7766;
        }
    } else {
        r = 0;
    }
    if (r == 0) {
        func_80056D44(a, 0);
    }
}

extern s32 D_1F800248;
extern u8 *D_1F800138_p;
void f_InitializeWaterTempleTombaAfterSceneLoad(u8 *a) {
    u8 *g;
    s32 k;

    D_1F800248 = 0;
    func_8006F0E4();
    a[1] = 1;
    H(a, 0x142) = 0;
    H(a, 0x58) = 0;
    func_80054198(a);
    func_80055284(a);
    func_80055D5C(a);
    func_8003315C(a);
    g = (u8 *)&D_800BF870;
    k = g[1];
    if (k == 3 || k == 0x11) {
        if (k == 0x11 && g[3] != 0) {
            H(a, 0x32) = -0x140C;
            return;
        }
        a[0x181] = 1;
        a[5] = 0x1D;
        a[6] = 1;
        a[7] = 2;
        H(a, 0x50) = 0;
        H(a, 0x4A) = 0;
        if (snap_inl(a) != 0) {
            H(a, 0x32) = D_1F80019E_3f3f;
        }
        func_80054D14(a, 0xDC, 0);
    } else {
        if (k == 0xC || k == 0x10 || k == 0x13) {
            D_800BF808[0x17] = a[0x147] << 4;
            H(D_1F800138_p, 0x4C) = 3;
            H(D_1F800138_p, 0x4E) = 1;
            func_80054D14(a, 2, 0);
            func_8001CF2C();
            f_ApplyWaterTempleInteriorEntryState();
            D_800BF808[0x10] = 2;
        }
        func_80054D14(a, 2, 0);
    }
}

extern u16 D_1F800192_4f46;
extern u8 D_800BF80E;
void f_UpdateWaterTempleTombaPostScriptSwimResumeAction(u8 *a) {
    s32 s;

    switch (a[6]) {
    case 0:
        a[0x181] = 1;
        func_80054D14(a, 0xDD, 6);
        H(a, 0x50) = 0;
        H(a, 0x4A) = 0;
        a[6]++;
        a[0x147] = func_80055E28(a, 0) & 1;
        func_80054198(a);
        if (a[0x147] != 0) {
            D_1F800192_4f46 = (U(a, 0x140) - 0x800) & 0xFFF;
        } else {
            D_1F800192_4f46 = U(a, 0x140);
        }
    case 1:
        s = D_1F800192_4f46;
        s &= 0xFFF;
        if ((H(a, 0x56) = func_800776F8(s, H(a, 0x56), 0x100)) == s) {
            a[6]++;
        }
        break;
    case 2:
        D_800BF80E = 0;
        a[0] = 3;
        H(a, 0x172) = 0x1E;
        a[4] = 1;
        a[5] = 0x1D;
        a[6] = 1;
        func_80055D5C(a);
        a[0x180] = 6;
        break;
    }
    func_80076D68(a);
    f_UpdateWaterTempleTombaWaterSurfaceMotion(a, 0);
    snap_inl(a);
}

extern u8 D_800BF81F_4c28;
void f_UpdateWaterTempleTombaSceneEntrySwimAction(u8 *a) {
    s32 k;

    switch (a[6]) {
    case 0:
        D_800BF80E = 0;
        func_80053D90(a);
        if (D_1F800137 == 1) {
            H(a, 0x40) = 0xE;
        } else {
            H(a, 0x40) = 0x1C;
        }
        a[0x146] = 0;
        a[0x145] = 0;
        a[0x147] = D_800BF81F_4c28 >> 4;
        a[6]++;
        func_80054198(a);
        H(a, 0x50) = 0;
        H(a, 0x4A) = 0;
        func_80054D14(a, 0xDB, 0);
        if (a[0x147] != 0) {
            H(a, 0x44) = -0x1000;
        } else {
            H(a, 0x44) = 0x1000;
        }
        a[7] = 3;
        func_800551C4(a);
        a[0x181] = 1;
        if (snap_inl(a) != 0) {
            H(a, 0x32) = D_1F80019E_3f3f;
        }
        break;
    case 1:
        a[0x14A] = a[0x147];
        func_80076D68(a);
        func_80056B48(a, 1);
        func_80055D5C(a);
        f_UpdateWaterTempleTombaWaterSurfaceMotion(a, 0);
        k = 1;
        if (U(a, 0x6A) & 0x10) {
            a[5] = 0x2B;
            a[6] = 0;
        } else {
            k = 0;
        }
        if (k == 0) {
            if (--H(a, 0x40) == 0) {
                a[6]++;
            }
        }
        func_800551C4(a);
        if ((s16)(H(a, 0x40) % 7) == 0) {
            func_80074590(0x33, 0, 0);
        }
        snap_inl(a);
        break;
    case 2:
        snap_inl(a);
        a[0] = 3;
        H(a, 0x172) = 0x1E;
        a[5] = 0x1D;
        a[6] = 1;
        func_80054198(a);
        func_80054D14(a, 0xDD, 6);
        D_800BF80E = 1;
        func_800551C4(a);
        break;
    }
}

#define P(p, o) (*(u8 **)((u8 *)(p) + (o)))
extern s16 D_800ED098;
extern u8 D_80068FBC[];
u8 *func_8007AB20();
u8 *func_8007AAE8();
u8 *func_80112970(u8 *a, u8 *b, s32 c) {
    u8 *p;
    u8 *r;
    s32 i;

    p = func_8007AB20();
    if (p == NULL) {
        return NULL;
    }
    p[0x46] = a[0x14A];
    H(p, 0x54) = 0;
    H(p, 0x56) = H(a, 0x56);
    H(p, 0x58) = 0;
    P(p, 0x1C) = D_80068FBC;
    p[0x2A] = a[0x2A];
    p[2] = 0;
    p[3] = c;
    p[0x5E] = 0;
    p[0xB] = b[0xB];
    if (b[3] == 0) {
        if (D_800ED098 < 6) {
        fail:
            p[4] = 3;
            goto ret0;
        }
        p[8] = p[9] = 5;
    } else {
        if (D_800ED098 < 7) {
            goto fail;
        }
        p[8] = p[9] = 6;
    }
    H(p, 0x5C) = H(b, 0x5C);
    p[0xD] = b[0xD];
    p[0x18] = b[0x18];
    p[0x19] = b[0x19];
    p[0x1A] = b[0x1A];
    W_d1fb(p, 0x3C) = W_d1fb(b, 0x3C);
    for (i = 0; i < p[9]; i++) {
        r = func_8007AAE8();
        ((u8 **)(p + 0xC0))[i] = r;
        H(r, 6) = H(((u8 **)(b + 0xC0))[i], 6);
        H(r, 0) = H(((u8 **)(b + 0xC0))[i], 0);
        H(r, 2) = H(((u8 **)(b + 0xC0))[i], 2);
        H(r, 4) = H(((u8 **)(b + 0xC0))[i], 4);
        H(r, 0x38) = H(((u8 **)(b + 0xC0))[i], 0x38);
        H(r, 0x3A) = H(((u8 **)(b + 0xC0))[i], 0x3A);
        H(r, 0x3C) = H(((u8 **)(b + 0xC0))[i], 0x3C);
        H(r, 8) = H(((u8 **)(b + 0xC0))[i], 8);
        H(r, 0xA) = H(((u8 **)(b + 0xC0))[i], 0xA);
        H(r, 0xC) = H(((u8 **)(b + 0xC0))[i], 0xC);
        W_d1fb(r, 0x40) = W_d1fb(((u8 **)(b + 0xC0))[i], 0x40);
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
        func_80054198(a);
        func_80053D90(a);
        func_80054D14(a, 0x71, 4);
        func_8006625C(a);
        H(a, 0x172) = 0x5A;
        a[0xD] |= 0x82;
        break;
    case 1:
        func_80076D68(a);
        break;
    case 2:
        func_80054198(a);
        func_800551C4(a);
        H(a, 0x44) = 0x3000;
        H(a, 0x4A) = 0x1000;
        a[0x145] = 2;
        a[6]++;
    case 3:
        func_80076D68(a);
        s = (func_80083F50(H(a, 0x56)) * H(a, 0x44)) >> 4;
        c = func_80083E80(H(a, 0x56)) * H(a, 0x44);
        W_d1fb(a, 0x2C) += s;
        W_d1fb(a, 0x30) += H(a, 0x4A) << 8;
        W_d1fb(a, 0x34) -= c >> 4;
        func_80055D5C(a);
        func_800551C4(a);
        func_8005444C(a);
        if (((H(a, 0x6A) & 0x8000) && ((U(a, 0x6A) & 0xF00) == 0x100 || (U(a, 0x6A) & 0xF00) == 0x200)) || a[0x29] != 0) {
            a[4] = 2;
            a[5] = 2;
            a[0] = 3;
            a[6] = 0;
            a[7] = 0;
            a[0x145] = 0;
            H(a, 0x172) = 0x1E;
            a[0x2B] = U(a, 0x56) >> 4;
        }
        break;
    case 4:
        a[0x61] = 0;
        a[0x146] = 0;
        func_80053D90(a);
        a[0x145] = 0;
        H(a, 0x58) = 0;
        func_80054DAC(a, 2, 0);
        a[0] = 3;
        H(a, 0x172) = 0x1E;
        a[5] = 0;
        a[6] = 0;
        a[7] = 0;
        func_800551C4(a);
        break;
    case 14:
        func_80055F48(a, 0);
        a[0x146] = 0;
        func_80053D90(a);
        a[5] = 0x17;
        H(a, 0x58) = 0;
        a[6] = 1;
        a[7] = 0;
        a[0x145] = 1;
        H(a, 0x50) = 0;
        if (func_80055844() != 0) {
            if (a[0x165] != 0) {
                H(a, 0x4A) = U(a, 0x4A) - 0xA00;
            } else {
                H(a, 0x4A) = U(a, 0x4A) - 0x100;
            }
        }
        func_80074590(0xF, 0, 0);
        func_80074590(0x25, 0, 0);
        func_80054D14(a, 0x12, 4);
        func_800538E0(a, a + 0x2C, 0);
        func_800551C4(a);
        break;
    case 15:
        func_80055E28(a, 1);
        func_80055D5C(a);
        a[0x146] = 0;
        func_80053D90(a);
        H(a, 0x58) = 0;
        func_80054D14(a, 0x16, 3);
        func_800551C4(a);
        func_80056C00(a, 1);
        a[6]++;
        break;
    case 16:
        func_80055E28(a, 1);
        func_80055D5C(a);
        func_80056C00(a, 1);
        if ((v = func_80076D68(a)) == 1) {
            a[5] = 0x17;
            a[6] = v;
            a[7] = 0;
            a[0x145] = v;
            H(a, 0x50) = 0;
            func_80074590(0xF, 0, 0);
            func_80074590(0x25, 0, 0);
            func_80054D14(a, 0x12, 4);
            func_800538E0(a, a + 0x2C, 0);
        }
        func_800551C4(a);
        break;
    }
}

#define H(p, o) (*(s16 *)((u8 *)(p) + (o)))
extern u16 D_1F800172;
s32 func_80112F84(u8 *a, u8 *b)
{
    u8 *p = *(u8 **)(a + 0x10);
    s32 t, u;
    s16 r;
    s32 t2;

    b[0x29] = 2;
    func_800635D4(a, 3);
    func_80076D68(a);
    if (a[0x169] == 0 && (D_800ECF54 & (D_1F800172 | 0x50))) {
        t = (func_80083F50(H(a, 0x56)) * (H(a, 0x152) + H(a, 0x80) + 0x10)) >> 12;
        u = func_80083E80(H(a, 0x56)) * (H(a, 0x152) + H(a, 0x80) + 0x10);
        H(a, 0x2E) = H(p, 0x2C) - t;
        H(a, 0x36) = H(p, 0x34) + (u >> 12);
        H(a, 0x32) = H(a, 0x64) + (H(p, 0x30) + H(a, 0x156)) + 0x14;
        return D_800ECF54;
    }
    t = (func_80083F50(H(a, 0x56)) * H(a, 0x152)) >> 12;
    u = func_80083E80(H(a, 0x56)) * H(a, 0x152);
    H(a, 0x2E) = H(p, 0x2C) - t;
    H(a, 0x36) = H(p, 0x34) + (u >> 12);
    r = (func_80083E80(H(a, 0x58)) * H(a, 0x64)) >> 12;
    t2 = (func_80083F50(H(a, 0x56)) * r) >> 12;
    u = func_80083E80(H(a, 0x56)) * r;
    H(a, 0x2E) -= t2;
    H(a, 0x36) += u >> 12;
    H(a, 0x32) = H(p, 0x30) + H(a, 0x156);
    H(a, 0x32) += (func_80083F50(H(a, 0x58)) * H(a, 0x64)) >> 12;
    return 0;
}

extern u16 D_1F80019E;
s32 f_ClassifyWaterTempleTombaSurfaceContactEffect(u8 *a, u8 *b) {
    s16 v[8];

    switch ((U(b, 0x6A) >> 8) & 0xF) {
    case 1:
        v[1] = U(a, 0x2E);
        v[3] = D_1F80019E;
        v[5] = U(a, 0x36);
        if (b[0x145] != 0) {
            func_800312D4(0x909, v, -0xA);
            v[3] += 0x50;
            func_800312D4(0x90A, v, -0xA);
            func_80074590(7, 0, 0);
            return 2;
        }
        func_800312D4(8, v, -0x50);
        return 1;
    case 2:
        if (func_800489E4(a, H(a, 0x32)) == 0) {
            return 0;
        }
        if (H(b, 0x32) + H(b, 0x84) - D_1F8001A4_f18c < 0x15) {
            return 4;
        }
        v[1] = U(a, 0x2E);
        v[3] = D_1F8001A4_f18c;
        v[5] = U(a, 0x36);
        func_800312D4(0x909, v, -0xA);
        if ((s16)abs(H(b, 0x44)) > 0x1000) {
            v[1] = U(a, 0x2E);
            v[3] = D_1F8001A4_f18c;
            v[5] = U(a, 0x36);
            func_800312D4(8, v, -0x50);
        }
        return 3;
    }
    return 0;
}

extern u8 D_801418D0[];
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
            H(a, 0xE) = 10;
            break;
        }
        d = __builtin_abs(H(t, 0x44));
        if (d > 0x3800) {
            d = 0x3800;
        }
        H(a, 0xE) = D_801418D0[d >> 11];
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
        if (__builtin_abs(H(t, 0x44)) > 0x800) {
            goto zero;
        }
        if (t[0x145] == 0) {
            break;
        }
        goto zero;
    case 2:
        if (--H(a, 0xE) != 0) {
            break;
        }
    case 4:
    zero:
        a[5] = 0;
        break;
    case 5:
        d = __builtin_abs(H(t, 0x44) + H(t, 0x182));
        if (d > 0x3800) {
            d = 0x3800;
        }
        H(a, 0xE) = D_801418D0[d >> 11];
        a[5]++;
    case 6:
        if (t[0x181] == 0) {
            goto zero;
        }
        if (--H(a, 0xE) != 0) {
            break;
        }
        d = __builtin_abs(H(t, 0x44) + H(t, 0x182));
        if (d > 0x3800) {
            d = 0x3800;
        }
        H(a, 0xE) = D_801418D0[d >> 11] + 0x10;
        r = *(u16 *)(t + 0x2E);
        pos[3] = D_1F80019E;
        pos[1] = r;
        pos[5] = H(t, 0x36);
        func_800312D4(0x909, pos, -10);
        break;
    }
}

void f_HandleWaterTempleTombaSwimmingState(void) {
    ((void (*)())f_UpdateWaterTempleTombaSwimming)();
}

void f_HandleWaterTempleTombaSwimPlaneSwitcherState(void) {
    ((void (*)())f_UpdateWaterTempleTombaSwimPlaneSwitcherAction)();
}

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
    func_80054D14(a, 0x26, 0);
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

extern u16 D_1F8001A4;
void f_SpawnWaterTempleWaterEntryEffectsAtActor(u8 *a)
{
    s16 v[8];

    v[1] = *(u16 *)(a + 0x2E);
    v[3] = D_1F8001A4;
    v[5] = *(u16 *)(a + 0x36);
    func_800312D4(0x909, v, -0xA);
    v[3] += 0x50;
    func_800312D4(0x90A, v, -0xA);
    func_80074590(7, 0, 0);
}

extern u8 D_800E806C;
extern u8 D_800E8001;
extern u8 D_800BF8AF;
extern s32 D_1F800184;
extern u8 D_1F80019C;
extern u16 D_1F800210;
void func_80114C78(void);
#define PH(o) (*(s16 *)(p + (o)))
void f_ApplyWaterTempleInteriorEntryState(void) {
    u8 *p;
    u8 *g;
    u8 *gs;

    D_800E806C = 0x80;
    p = D_800E7E80;
    if (p[0x181] != 0) {
        func_80054198(p);
        D_800E7E80[0] = 7;
        p[0x181] = 1;
        p[5] = 0x2C;
        D_800BF80E = 0;
    } else {
        func_80054198(p);
        p[5] = 0x24;
    }
    g = D_800BF808;
    p[6] = 0;
    g[0xE] = 1;
    D_1F800184 = 0;
    p[0x16B] = 0;
    D_1F800210 = MEMBER_AT(u16, p, 0x140);
    switch (g[0xF]) {
    case 0:
        PH(0x2E) = 0x1FFB;
        PH(0x36) = 0x2E3E;
        break;
    case 1:
        p[0x16B] = 8;
        PH(0x2E) = 0x1A5A;
        PH(0x36) = 0x294E;
        break;
    case 2:
        if (D_800E8001 == 0) {
            PH(0x2E) = 0x2C0D;
            PH(0x36) = 0x159B;
        }
        break;
    case 4:
        if (D_800BF8AF != 0) {
            D_1F80019C = 3;
            func_80044BD4(func_80114C78, 0x1C, 0, 3);
            D_1F80019C = 0;
        }
        break;
    case 6:
        D_1F80019C = 3;
        func_80044BD4(func_80114C78, 0x20, 0, 3);
        D_1F80019C = 0;
        break;
    case 5:
        p[6] = 5;
        p[0x16B] = 8;
        D_1F80019C = 3;
        func_80044BD4(func_80114C78, 0x18, 0, 3);
        D_1F80019C = 0;
        break;
    case 7:
        if (D_800BF870.pad1[0] != 0x10) {
            PH(0x2E) = 0x3680;
            PH(0x36) = 0x15E4;
        }
        D_1F80019C = 3;
        func_80044BD4(func_80114C78, 0x18, 0, 3);
        D_1F80019C = 0;
        break;
    case 9:
        gs = (u8 *)&D_800BF870;
        if (gs[1] != 0x13) {
            PH(0x2E) = 0x3328;
            PH(0x36) = 0x1CD0;
        } else {
            gs[1] = 0x12;
        }
        D_1F80019C = 3;
        func_80044BD4(func_80114C78, 0x1E, 0, 3);
        D_1F80019C = 0;
        break;
    }
    func_80074F24(*(u8 *)&D_800BF870);
}

extern u8 D_800BF808_399c[];
extern u8 D_800BF817_399c;
extern u8 D_800E8008_399c[];
extern u8 D_800E7E80_399c[];
extern s32 D_1F800184_399c;
extern s16 D_1F8000D0_399c[];
void func_8011399C(void)
{
    u8 *g = D_800BF808_399c;
    u8 *cam = D_800E8008_399c;
    u8 *t = D_800E7E80_399c;
    s32 k;

    g[0xE] = 0;
    cam[0x64] = 0;
    cam[3] = 0;
    D_1F800184_399c = 0;
    if (t[0x181] == 0) {
        t[5] = 0x24;
        t[6] = 0;
        t[7] = 0;
        func_80054198(t);
    } else {
        t[0] = 7;
        t[0x181] = 1;
        g[6] = 0;
        t[5] = 0x2C;
        t[6] = 0;
        func_80054198(t);
    }
    k = D_800BF817_399c;
    if (k == 0) {
        H(t, 0x2E) = 0x1E5B;
        H(t, 0x36) = 0x2D6E;
    } else if (k == 1) {
        H(t, 0x2E) = 0x1AA7;
        H(t, 0x36) = 0x28B1;
    } else if (k == 5) {
        t[6] = 5;
    } else if (k == 7) {
        H(t, 0x2E) = 0x3680;
        H(t, 0x36) = 0x14BD;
    } else if (k == 8) {
        s16 *c = D_1F8000D0_399c;

        c[1] = 0x3AE2;
        c[3] = -0x2943;
        c[5] = 0x9E4;
    } else if (k == 9) {
        H(t, 0x2E) = 0x31BE;
        H(t, 0x36) = 0x19FC;
    }
    t[0x16B] = 0;
}

typedef struct { s16 xl, x, yl, y, zl, z; } Pos3AD8;
typedef struct { s16 x, y, z; } Ent3AD8;
extern u8 D_800BF817;
extern s16 D_80141914[];
extern Ent3AD8 D_801418D8[];
extern u8 D_1F8000D0_3ad8[];
#define TAIL3AD8() \
    { \
        s16 *v = (s16 *)&D_801418D8[D_800BF817]; \
        s16 *c = (s16 *)D_1F8000D0_3ad8; \
        c[1] = v[0]; \
        c[3] = v[1]; \
        c[5] = v[2]; \
    }
s32 func_80113AD8(u8 *a, u8 *b)
{
    Pos3AD8 pos;
    s32 i;
    s16 *w;

    switch (D_800BF817) {
    case 2:
        a[0x64] |= 0x80;
        pos.x = U(b, 0x2E);
        pos.z = U(b, 0x36);
        if (H(b, 0x32) >= -0xE73) {
            pos.y = -0xE74;
        } else {
            pos.y = H(b, 0x32);
        }
        func_8006E3F4(a, &pos);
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
        func_8006CEC4(D_1F8000D0_3ad8, &pos, 0);
        a[0x66] = 3;
        return 1;
    case 6:
        a[0x64] |= 0x80;
        pos.x = U(b, 0x2E);
        pos.z = U(b, 0x36);
        if (H(b, 0x32) >= -0xECD) {
            pos.y = -0xECE;
        } else {
            pos.y = H(b, 0x32);
        }
        func_8006E3F4(a, &pos);
        TAIL3AD8()
        a[0x66] = 3;
        return 1;
    case 7:
        a[0x64] |= 0x80;
        pos.x = U(b, 0x2E);
        pos.z = U(b, 0x36);
        if (H(b, 0x32) >= -0x232D) {
            pos.y = -0x232E;
        } else {
            pos.y = H(b, 0x32);
        }
        func_8006E3F4(a, &pos);
        {
            Ent3AD8 *v = &D_801418D8[D_800BF817];
            pos.x = v->x;
            pos.y = v->y;
            pos.z = v->z;
        }
        func_8006CEC4(D_1F8000D0_3ad8, &pos, 0);
        a[0x66] = 3;
        return 1;
    case 5:
        a[0x64] |= 0x80;
        if (H(b, 0x2E) >= 0x4723) {
            H(b, 0x2E) = 0x4722;
        }
        pos.x = U(b, 0x2E);
        pos.y = U(b, 0x32);
        pos.z = U(b, 0x36);
        func_8006E3F4(a, &pos);
        TAIL3AD8()
        a[0x66] = 3;
        return 1;
    case 1:
        if (H(b, 0x2E) < 0x17AB) {
            H(b, 0x2E) = 0x17AB;
            H(b, 0x36) = 0x2EB3;
        }
    case 0:
    case 3:
    case 4:
    case 8:
        a[0x64] |= 0x80;
        func_8006E3F4(a, b + 0x2C);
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
extern s16 D_1F8000D0_3ddc[];
#define COPY3DDC() \
    a[0x64] |= 0x80; \
    H(a, 0xA) = U(b, 0x2E); \
    H(a, 0xE) = U(b, 0x32); \
    H(a, 0x12) = U(b, 0x36); \
    func_8006E3F4(a, a + 8)
void func_80113DDC(u8 *a, u8 *b)
{
    Pos3DDC pos;

    switch (a[3]) {
    case 0:
        a[3]++;
        if (b[0x2A] == 1) {
            s16 *c = D_1F8000D0_3ddc;

            c[1] = 0x167F;
            c[3] = U(b, 0x32) - 0x258;
            c[5] = 0x2219;
        } else if (b[0x2A] == 5) {
            s16 *c = D_1F8000D0_3ddc;

            c[1] = 0x2EFF;
            c[3] = U(b, 0x32) - 0x258;
            c[5] = 0xB1C;
        } else if (b[0x2A] == 0x25) {
            s16 *c = D_1F8000D0_3ddc;

            c[1] = 0x18BF;
            c[3] = -0x16D2;
            c[5] = 0x253D;
        }
    case 1:
        a[0x72] = 0;
        a[0x64] &= 0x7F;
        switch (b[0x2A]) {
        case 1:
            if (H(b, 0x2E) < 0x1C29) {
                COPY3DDC();
                pos.x = 0x167F;
                pos.y = U(b, 0x32) - 0x258;
                pos.z = 0x2219;
                if (func_8006CEC4(D_1F8000D0_3ddc, &pos, 0xE0) != 0) {
                    a[0x66] = 3;
                }
            }
            break;
        case 3:
        case 4:
        case 5:
            if (H(b, 0x2E) >= 0x3201) {
                COPY3DDC();
                pos.x = 0x2EFF;
                pos.y = U(b, 0x32);
                pos.z = 0xB1C;
                if (func_8006CEC4(D_1F8000D0_3ddc, &pos, 0xE0) != 0) {
                    a[0x66] = 3;
                }
            }
            break;
        case 7:
            a[0x72] = 0x40;
            H(a, 0x8C) = 0x6D2;
            break;
        case 8:
        case 9:
        case 10:
            a[0x72] = 0x40;
            H(a, 0x8C) = 0x580;
            break;
        case 0x25:
            if (H(b, 0x2E) < 0x1E54) {
                COPY3DDC();
                pos.x = 0x18BF;
                pos.y = -0x16D2;
                pos.z = 0x253D;
                if (func_8006CEC4(D_1F8000D0_3ddc, &pos, 0xE0) != 0) {
                    a[0x66] = 3;
                }
            } else if (H(b, 0x2E) < 0x1FC2) {
                COPY3DDC();
                pos.x = 0x1A93;
                pos.y = -0x1699;
                pos.z = 0x2182;
                if (func_8006CEC4(D_1F8000D0_3ddc, &pos, 0xE0) != 0) {
                    a[0x66] = 3;
                }
            } else if (H(b, 0x2E) >= 0x2261) {
                H(a, 0x26) = -0x2BC;
            }
            break;
        case 0x23:
        case 0x24:
            H(a, 0x26) = -0x2BC;
            break;
        }
        break;
    }
}

typedef struct { s16 xl, x, yl, y, zl, z; } Pos4118;
extern s16 D_1F8000D0_4118[];
#define COPY4118() \
    a[0x64] |= 0x80; \
    H(a, 0xA) = U(b, 0x2E); \
    H(a, 0xE) = U(b, 0x32); \
    H(a, 0x12) = U(b, 0x36); \
    func_8006E3F4(a, a + 8)
#define AIM4118(X, Y, Z) \
    pos.x = X; \
    pos.y = Y; \
    pos.z = Z; \
    if (func_8006CEC4(D_1F8000D0_4118, &pos, 0xE0) != 0) { \
        a[0x66] = 3; \
    }
void func_80114118(u8 *a, u8 *b)
{
    Pos4118 pos;

    switch (a[3]) {
    case 0:
        a[3]++;
        if (b[0x2A] < 6) {
            s16 *c = D_1F8000D0_4118;

            c[1] = 0x3860;
            c[3] = U(b, 0x32) - 0x258;
            c[5] = 0x9B5;
        } else if (b[0x2A] == 0xF) {
            s16 *c = D_1F8000D0_4118;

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
            H(a, 0xA) = U(b, 0x2E);
            if (H(a, 0xA) < 0x3542) {
                H(a, 0xA) = 0x3542;
            }
            H(a, 0xE) = U(b, 0x32);
            H(a, 0x12) = U(b, 0x36);
            func_8006E3F4(a, a + 8);
            AIM4118(0x3860, -0x11DC, 0x9B5)
            break;
        case 11:
            a[0x72] = 0x40;
            H(a, 0x8C) = 0x400;
            break;
        case 12:
            a[0x72] = 0x40;
            H(a, 0x8C) = 0x480;
            break;
        case 15:
            a[0x72] = 0x40;
            H(a, 0x8C) = 0x540;
            break;
        case 6:
        case 32:
        case 40:
        case 41:
            if (H(b, 0x32) < -0x206C) {
                if (H(b, 0x2E) >= 0x4269) {
                    a[0x64] |= 0x80;
                    H(a, 0xA) = U(b, 0x2E);
                    if (H(a, 0xA) >= 0x4593) {
                        H(a, 0xA) = 0x4592;
                    }
                    H(a, 0xE) = U(b, 0x32);
                    H(a, 0x12) = U(b, 0x36);
                    func_8006E3F4(a, a + 8);
                    AIM4118(0x430F, U(b, 0x32) - 0x2D0, 0x965)
                }
            } else if (H(b, 0x32) >= -0x1900) {
                if (H(b, 0x32) < -0x11F8) {
                    if (H(b, 0x2E) >= 0x434D) {
                        COPY4118();
                        AIM4118(0x41FF, -0x16DC, 0x93C)
                    }
                }
            }
            break;
        case 18:
        case 19:
            if (H(b, 0x2E) < 0x3778) {
                COPY4118();
                AIM4118(0x36B2, -0x25DC, 0x975)
            }
            break;
        case 20:
            H(a, 0xA) = 0x3680;
            H(a, 0xE) = -0x230C;
            H(a, 0x12) = 0x1105;
            a[0x64] |= 0x80;
            func_8006E3F4(a, a + 8);
            AIM4118(0x3310, -0x25A4, 0xEA1)
            break;
        }
        break;
    }
}

typedef struct { s16 xl, x, yl, y, zl, z; } Pos44D4;
extern s16 D_1F8000D0_44d4[];
extern u8 D_800BF816;
extern u8 D_800BF8E3;
#define COPY44D4() \
    a[0x64] |= 0x80; \
    H(a, 0xA) = U(b, 0x2E); \
    H(a, 0xE) = U(b, 0x32); \
    H(a, 0x12) = U(b, 0x36); \
    func_8006E3F4(a, a + 8)
#define AIM44D4(X, Y, Z) \
    pos.x = X; \
    pos.y = Y; \
    pos.z = Z; \
    if (func_8006CEC4(D_1F8000D0_44d4, &pos, 0xE0) != 0) { \
        a[0x66] = 3; \
    }
#define SET44D4(X, Y, Z) \
    { \
        s16 *c = D_1F8000D0_44d4; \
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
            if (H(b, 0x2E) >= 0x1952) {
                H(a, 0xA) = 0x1951;
                H(a, 0xE) = -0x15C4;
                H(a, 0x12) = 0x2BC2;
            } else {
                if (H(b, 0x2E) < 0x170C) {
                    H(a, 0xA) = 0x170C;
                    H(a, 0x12) = 0x2FE7;
                } else {
                    H(a, 0xA) = U(b, 0x2E);
                    H(a, 0x12) = U(b, 0x36);
                }
                if (H(b, 0x32) >= -0x15C3) {
                    H(a, 0xE) = -0x15C4;
                } else {
                    H(a, 0xE) = U(b, 0x32);
                }
            }
            func_8006E3F4(a, a + 8);
            AIM44D4(0x12DC, -0x17C3, 0x2A2A)
            break;
        case 21:
            if (D_800BF816 == 0) {
                COPY44D4();
                AIM44D4(0x2945, -0x2447, 0x145F)
                if (D_800BF873 != 0 && H(b, 0x2E) >= 0x30E7) {
                    H(b, 0x2E) = 0x30E6;
                    H(b, 0x36) = 0x184C;
                }
            }
            break;
        case 26:
        case 27:
            a[0x72] = 0x40;
            H(a, 0x8C) = 0x52E;
            break;
        case 30:
            a[0x72] = 0x40;
            H(a, 0x8C) = 0x380;
            break;
        case 31:
            a[0x72] = 0x40;
            H(a, 0x8C) = 0x840;
            H(a, 0x26) = 0;
            break;
        case 33:
            if (H(b, 0x2E) >= 0x35AA) {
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
            if (H(b, 0x36) < 0x2BF0) {
                H(a, 0xA) = 0x1B5F;
                H(a, 0xE) = -0x154C;
                H(a, 0x12) = 0x2BF0;
            } else {
                H(a, 0xA) = U(b, 0x2E);
                H(a, 0xE) = U(b, 0x32);
                H(a, 0x12) = U(b, 0x36);
            }
            func_8006E3F4(a, a + 8);
            AIM44D4(0x1C70, -0x1A98, 0x25DA)
            break;
        case 39:
            a[0x64] |= 0x80;
            if (H(b, 0x36) < 0x3167) {
                H(a, 0xA) = 0x17DE;
                H(a, 0xE) = U(b, 0x32);
                H(a, 0x12) = 0x3167;
            } else {
                H(a, 0xA) = U(b, 0x2E);
                H(a, 0xE) = U(b, 0x32);
                H(a, 0x12) = U(b, 0x36);
            }
            func_8006E3F4(a, a + 8);
            pos.x = 0x16F3;
            pos.z = 0x2986;
            if (H(a, 0xE) >= -0x1A8F) {
                pos.y = U(b, 0x32) - 0x12C;
            } else {
                pos.y = -0x2375;
            }
            if (func_8006CEC4(D_1F8000D0_44d4, &pos, 0xE0) != 0) {
                a[0x66] = 3;
            }
            break;
        case 44:
            if (D_800BF8E3 != 0xFF) {
                COPY44D4();
                AIM44D4(0x3594, -0x25DC, 0x1B52)
            }
            break;
        }
        break;
    }
}

extern u8 D_800E7E80_4a70[];
extern u8 D_800BF808_4a70[];
extern u8 D_800BF871_4a70;
extern s16 D_1F8000D0_4a70[];
#define FLOOR4A70() \
    if (g[0xE] == 0) { \
        s16 *c = D_1F8000D0_4a70; \
        if (c[3] >= -0x1130) { \
            a[0x74] = 2; \
            c[3] = -0x1130; \
            H(a, 0x4A) = -0x1130; \
        } else { \
            a[0x74] = 0; \
        } \
    } else { \
        a[0x74] = 0; \
    }
void func_80114A70(u8 *a)
{
    u8 *b = D_800E7E80_4a70;
    u8 *g = D_800BF808_4a70;

    if (g[0xE] != 0 && func_80113AD8(a, b) != 0) {
        return;
    }
    H(a, 0x26) = -0x190;
    H(a, 0x56) = 0;
    if (D_800BF871_4a70 < 9) {
        func_80113DDC(a, b);
        FLOOR4A70()
    } else if (D_800BF871_4a70 < 0x10) {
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
    u32 s = D_800BF871;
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
    g = (u8 *)&D_800BF870;
    if (g[0x5F0] != v) {
        g[0x5F0] = v;
        D_1F80019C = 3;
        func_80044BD4(func_80114CB8, v, 0, 3);
        D_1F80019C = 0;
    }
}

s32 func_8007778C();
s32 func_80114C1C(void *a, s32 k)
{
    s32 v;
    u32 s = D_800BF871;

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
        return ((s32 (*)(void *, s32, u32))func_8007778C)(a, k, s);
    }
    return 0;
}

extern s8 D_1F800138[];
extern s8 D_1F80019B[];
void func_80114C78(void) {
    func_80045258(M2C_FIELD(*((volatile void **)D_1F800138), u8 *, 0x6E), 0xF);
    *((volatile s8 *)D_1F80019B) = 1;
    func_80051FB4();
}

extern s8 D_1F800138[];
extern s8 D_1F80019B[];
void func_80114CB8(void) {
    func_80045258(M2C_FIELD(*((volatile void **)D_1F800138), u8 *, 0x6E), 8);
    *((volatile s8 *)D_1F80019B) = 1;
    func_80051FB4();
}

extern u8 D_800BF808_s08[];
extern u8 D_800BF871_s08;
extern u8 D_80141928[];
extern u8 D_801419C8[];
extern u8 D_80141A28[];
extern u8 D_80141AD8[];
extern u8 *D_80141E68[];
u8 *f_SpawnLastEvilPigAccessActorFromTable(u8 *a, s32 i);
static inline u8 *GS08(void)
{
    return (u8 *)&D_800BF870;
}
static inline u8 *GB08(void)
{
    return D_800BF808_s08;
}
void f_SpawnWaterTempleSceneActorsFromPlacementTable(u8 *a, s32 mode)
{
    u8 *e;
    u8 *p;

    if (mode == 0) {
        if (D_800BF871_s08 < 9) {
            e = D_80141928;
        } else if (D_800BF871_s08 < 0x10) {
            e = D_801419C8;
        } else if (D_800BF871_s08 < 0x15) {
            e = D_80141A28;
        } else {
            e = D_80141AD8;
        }
    } else {
        e = D_80141E68[mode];
    }
    H(a, 8) = 0;
    if (e[0] == 0xFF) {
        return;
    }
    do {
        if (e[0xB] == 1 && ((U(GS08(), 0x5E6) >> D_800BF870.unk0) & 1)) {
            goto next;
        }
        if (e[0xB] == 2 && GS08()[3] != 0) {
            goto next;
        }
        if (mode != 0 && H(a, 8) >= 0xF) {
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
            U(GB08(), 8) = U(e, 4);
            U(GB08(), 0xA) = U(e, 6);
            U(GB08(), 0xC) = U(e, 8);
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
                H(p, 0x2E) = 0x3425;
                H(p, 0x32) = -0x15FE;
                H(p, 0x36) = 0x1033;
                H(p, 0x56) = 0x114;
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

extern ClutCycle D_80142EA8[];
extern s8 D_801485CC[];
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
    if (D_800BF873) {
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
            func_80081218(&r, data);
            e->ptr += 2;
        }
    }
}

extern u8 D_800BF8E2;
extern s16 D_1F800160;
extern s16 D_1F800164;
void f_UpdateWaterTempleSceneController(u8 *a) {
    u8 *g;
    u8 *h;
    s32 k;
    s32 n;
    switch (a[4]) {
    case 0:
        a[4] = 1;
        f_SpawnWaterTempleSceneActorsFromPlacementTable(a, 0);
        if (D_800BF871 < 9) {
            k = 0x17;
        } else if (D_800BF871 < 0x10) {
            k = 0x1A;
        } else {
            k = 0x1C;
        }
        func_8004D8D8(k, 0);
        g = D_800BF808;
        if (g[0xE] != 0 && (n = g[0xF], (u32)(n - 7) < 3)) {
            a[3] = n + 1;
            f_SpawnWaterTempleSceneActorsFromPlacementTable(a, a[3]);
            a[5] = 3;
        }
        func_8012AADC();
        func_800310F4(0x901, 0);
        f_StreamWaterTempleAnimatedVramTiles(0);
        func_8011B900();
        break;
    case 1:
        if (func_80026AD0(a) != 0) {
            f_SpawnWaterTempleSceneActorsFromPlacementTable(a, a[3]);
        }
        if (D_800BF8E2 != 0xFF) {
            h = D_800E7E80;
            if (h[0x2A] == 0x15 && D_1F800160 >= 0x313D && D_1F800164 >= 0x18F8) {
                *(s16 *)(h + 0x2E) = 0x313C;
                *(s16 *)(h + 0x36) = 0x18F7;
            }
        }
        f_StreamWaterTempleAnimatedVramTiles(1);
        func_80026A68(a);
        break;
    case 2:
        break;
    case 3:
        func_8007ADD0(a);
        break;
    }
}

typedef struct { u16 x, y, z; s16 range, shift, base, mul; u8 state; u8 b1; s32 h; u8 lo; u8 hi; } AmbZone8;
extern AmbZone8 D_80142FD4[];
extern u8 D_800E7EAA;
extern u16 D_1F800160_3621;
extern u16 D_1F800162_b816;
extern u16 D_1F800164_7d8c;
void func_801155D4(u8 *a) {
    s32 vol = 0x7FFC;
    u8 zone = D_800E7EAA;
    s16 i;
    AmbZone8 *s;
    u32 w;
    u32 d;
    s32 v;
    s16 dx, dy, dz;
    u8 *g;

    switch (a[4]) {
    case 0:
        func_800752B4(6);
        for (i = 0; (u16)i < 5; i++) {
            D_80142FD4[i].state = 0;
            D_80142FD4[i].b1 = 0;
        }
        a[4] = 1;
    case 1:
        for (i = 0, g = D_800BF808; (u16)i < 5; i++) {
            s = &D_80142FD4[i];
            w = 0;
            if (zone >= s->lo && zone <= s->hi && g[0xE] == 0 && D_800BF873 == 0) {
                dx = s->x - D_1F800160_3621;
                dy = s->y - D_1F800162_b816;
                dz = s->z - D_1F800164_7d8c;
                if (i != 3) {
                    d = func_80078240(dx, dy, dz);
                } else {
                    d = func_800781E0(dx, dz);
                }
                w = 0;
                if (d < s->range) {
                    v = s->base - (d >> s->shift);
                    if (v >= 0) {
                        if (v >= 0x80) v = 0x7F;
                        w = func_80074A60(v, func_80085690(dz, dx));
                    }
                    vol -= (s->mul * v) >> 7;
                }
                if (i == 4 && *(s32 *)(g + 0x48) == 0) w = 0;
            }
            if (D_1F800137 == 1) { w >>= 1; w &= 0x3FFF3FFF; }
            switch (s->state) {
            case 0:
                s->state = 1;
                if (s->h != 0) func_80074AF0(s->h);
                switch (i) {
                case 0: s->h = func_80074590(0x82, 0, -0x7F); break;
                case 1: s->h = func_80074590(0x81, 0, -0x7F); break;
                case 2: s->h = func_80074590(0x81, 0, -0x7F); break;
                case 3: s->h = func_80074590(0x82, 0, -0x7F); break;
                case 4: s->h = func_80074590(0x80, 0, -0x7F); break;
                }
                break;
            case 1:
                if (func_8007496C(s->h, w >> 16, w & 0xFFFF) == 0) {
                    s->state = 0;
                } else {
                    func_80074A38(s->h);
                }
                break;
            }
        }
        vol >>= 2;
        if (vol < 0) vol = 0;
        func_80075D24(vol);
        break;
    case 2:
    case 3:
        func_8007ADD0(a);
        break;
    }
}

extern u8 D_800BF922;
extern s16 D_1F800190;
void func_8011597C(u8 *a) {
    u8 *e = D_800E7E80;

    switch (a[4]) {
    case 0:
        a[4] = 1;
        break;
    case 1:
        if (D_800BF922 == 0xFF) {
            a[4] = 3;
            break;
        }
        switch (a[5]) {
        case 0:
            {
                u8 *g0 = D_800BF808;

                if (g0[0xE] != 0 && g0[0xF] == 3 && W_d1fb(g0, 0x4C) != 0) {
                    a[5] = 1;
                    D_1F800190 = 0x20;
                    e[5] = 0;
                    e[6] = 0;
                    e[7] = 0;
                }
            }
            break;
        case 1:
            {
                u8 *g1 = D_800BF808;

                if (g1[7] == 2) {
                    a[5] = 2;
                    W_d1fb(g1, 0x4C) = 0;
                }
            }
            break;
        case 2:
            {
                u8 *g2 = D_800BF808;

                if (g2[0xE] == 0 && g2[7] == 0) {
                    a[5] = 0;
                    D_1F800137 = 0;
                }
            }
            break;
        }
        break;
    case 2:
        break;
    case 3:
        func_8007ADD0(a);
        break;
    }
}

extern s32 func_80040C00();
void f_CompleteOpenWaterGateInstrumentSet(u8 *a) {
    u8 *g = (u8 *)&D_800BF870;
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
        if (func_80040C00(0x2C) < 0) {
            return;
        }
        func_8004D4C4(H(a, 0x68), 1);
        func_8004D650(0xA0, 1);
        func_8004D650(0xA1, 1);
        func_8004D650(0xA2, 1);
        func_8004D650(0xA3, 1);
        func_8004D4F4(0xA4, 1);
        func_8004ED94(0x71, 0x41);
    } else {
        func_8004D4C4(H(a, 0x68), 1);
    }
}

#define UH(p, o) (*(u16 *)((u8 *)(p) + (o)))
void f_UpdateCrystalClawPickupMovement(u8 *a)
{
    if (func_8007778C(a) != 0) {
        func_800517F8(a);
        func_8004B374(a, 1);
    }
    if (a[5] == 1) {
        switch (a[6]) {
        case 0:
            H(a, 0x50) = -0x20;
            H(a, 0x40) = 0x20;
            H(a, 0x48) = (0x30C6 - H(a, 0x2E)) >> 5;
            H(a, 0x4A) = (-0xEA8 - H(a, 0x32)) >> 5;
            H(a, 0x4C) = (0x11DC - H(a, 0x36)) >> 5;
            a[6]++;
            break;
        case 1:
            UH(a, 0x2E) += UH(a, 0x48);
            UH(a, 0x36) += UH(a, 0x4C);
            UH(a, 0x32) += UH(a, 0x4A);
            UH(a, 0x50) += 2;
            UH(a, 0x32) += UH(a, 0x50);
            if (--H(a, 0x40) == 0) {
                a[0] = 1;
                a[5] = 0;
            }
            break;
        }
    }
}

extern s32 D_800ECFB8;
extern s8 D_800BFA33;
extern s32 D_800ECF80;
extern u8 D_801486EC[];
extern u8 D_1F800207;
extern u8 D_800BFA54;
/* func_801161C4, inlined */
static inline void func_801161C4_inl(u8 *a)
{
    if (func_80051B70(a, 0x17, 5) == 0) {
        s16 *p = *(s16 **)(a + 0xC0);
        *(s32 *)(a + 0x3C) = D_800ECFB8;
        *p -= 0x64;
        if (a[5] == 0) {
            a[0] = 1;
        }
        *(s16 *)(a + 0x80) = 0x64;
        *(s16 *)(a + 0x82) = 0xC8;
        *(s16 *)(a + 0x84) = 0x14;
        *(s16 *)(a + 0x86) = 0x32;
        func_8004B354(a, 1);
    }
}
/* func_80116330, inlined */
static inline void func_80116330_inl(u8 *a) {
    a[0xB] = 0x10;
    a[0x47] = 0;
    M2C_FIELD(a, s16 *, 0x5A) = 0;
    M2C_FIELD(a, s16 *, 0x5C) = 0;
    a[0xD] = 0;
    M2C_FIELD(a, s32 *, 0x3C) = D_800ECF80;
    func_80077B38(a, D_801486EC, 16);
    a[0] = 1;
    M2C_FIELD(a, s16 *, 0x80) = 0x14;
    M2C_FIELD(a, s16 *, 0x82) = 0x28;
    M2C_FIELD(a, s16 *, 0x84) = 0x14;
    M2C_FIELD(a, s16 *, 0x86) = 0x28;
    func_8004B354(a, 0);
}
/* func_80116430, inlined */
static inline void func_80116430_inl(u8 *a) {
    a[0xB] = 0x10;
    a[0x47] = 0;
    M2C_FIELD(a, s16 *, 0x5A) = 0;
    M2C_FIELD(a, s16 *, 0x5C) = 0;
    a[0xD] = 0;
    M2C_FIELD(a, s32 *, 0x3C) = D_800ECF80;
    func_80077B38(a, D_801486EC, 1);
    M2C_FIELD(a, s16 *, 0x68) = 0xA1;
    a[0] = 1;
    M2C_FIELD(a, s16 *, 0x80) = 0x28;
    M2C_FIELD(a, s16 *, 0x82) = 0x50;
    M2C_FIELD(a, s16 *, 0x84) = 0x28;
    M2C_FIELD(a, s16 *, 0x86) = 0x50;
    M2C_FIELD(a, s16 *, 0x60) = M2C_FIELD(a, s16 *, 0x32);
    func_8004B354(a, 0);
}
/* func_8011655C, inlined */
static inline void func_8011655C_inl(u8 *a) {
    a[0xB] = 0x10;
    a[0x47] = 0;
    M2C_FIELD(a, s16 *, 0x5A) = 0;
    M2C_FIELD(a, s16 *, 0x5C) = 0;
    a[0xD] = 0;
    M2C_FIELD(a, s32 *, 0x3C) = D_800ECF80;
    func_80077B38(a, D_801486EC, 7);
    M2C_FIELD(a, s16 *, 0x68) = 0xA5;
    a[0] = 1;
    M2C_FIELD(a, s16 *, 0x80) = 0x28;
    M2C_FIELD(a, s16 *, 0x82) = 0x50;
    M2C_FIELD(a, s16 *, 0x84) = 0xA;
    M2C_FIELD(a, s16 *, 0x86) = 0x14;
    func_8004B354(a, 0);
}
/* func_80116674, inlined */
static inline void func_80116674_inl(u8 *a) {
    a[0xB] = 0x10;
    a[0x47] = 0;
    M2C_FIELD(a, s16 *, 0x5A) = 0;
    M2C_FIELD(a, s16 *, 0x5C) = 0;
    a[0xD] = 0;
    M2C_FIELD(a, s32 *, 0x3C) = D_800ECF80;
    func_80077B38(a, D_801486EC, 3);
    M2C_FIELD(a, s16 *, 0x68) = 0xA3;
    a[0x2A] = 0x1A;
    M2C_FIELD(a, s16 *, 0x80) = 0x64;
    M2C_FIELD(a, s16 *, 0x82) = 0xC8;
    M2C_FIELD(a, s16 *, 0x84) = 0x28;
    M2C_FIELD(a, s16 *, 0x86) = 0x50;
    func_8004B354(a, 0);
}
/* func_80116704, inlined */
static inline void func_80116704_inl(u8 *p)
{
    func_8007778C(p);
    if (D_1F800207 == 0x1A) {
        p[0] = 1;
    } else {
        p[0] = 2;
    }
    func_8004B374(p, 0);
}
/* f_CollectRoundCogPickup, inlined */
static inline void func_801163E4_inl(void *arg0) {
    if (func_80040B48(0x2B) >= 0) {
        func_8004D4C4(0x27, 1);
        func_8004B0D8(arg0);
    }
    M2C_FIELD(arg0, s8 *, 4) = 3;
}
/* f_Collect100YearAmuletPickup, inlined */
static inline void func_8011661C_inl(void *arg0) {
    if (func_80040B48(0x89) >= 0) {
        func_8004A3D4(arg0);
        D_800BF870.pad1[0xCC] |= 0x80;
    }
    M2C_FIELD(arg0, s8 *, 4) = 3;
}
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
            if (func_8007778C(a) != 0) {
                func_8004B374(a, 0);
            }
            break;
        case 2:
            func_8007778C(a);
            t = (*(u16 *)(a + 0x40) + 0x40) & 0xFFF;
            *(u16 *)(a + 0x40) = t;
            *(s16 *)(a + 0x32) = *(u16 *)(a + 0x60) + (func_80083E80(t) >> 8);
            func_8004B374(a, 0);
            break;
        case 3:
            func_8007778C(a);
            func_8004B374(a, 0);
            break;
        case 4:
            func_80116704_inl(a);
            break;
        }
        break;
    case 2:
        switch (a[3]) {
        case 0:
            func_8004D4C4(0x9E, 1);
            func_8004B0D8(a);
            D_800BFA33 = 2;
            a[4] = 3;
            break;
        case 1:
            func_801163E4_inl(a);
            break;
        case 2:
            func_8004A3D4(a);
            D_800BF870.pad1[0x1CE] |= 0x40;
            a[4] = 3;
            break;
        case 3:
            func_8011661C_inl(a);
            break;
        case 4:
            func_8004A3D4(a);
            D_800BFA54 = 1;
            a[4] = 3;
            break;
        }
        break;
    case 3:
        func_8007A624(a);
        break;
    }
}

void func_801161C4(u8 *a)
{
    if (func_80051B70(a, 0x17, 5) == 0) {
        s16 *p = *(s16 **)(a + 0xC0);
        *(s32 *)(a + 0x3C) = D_800ECFB8;
        *p -= 0x64;
        if (a[5] == 0) {
            a[0] = 1;
        }
        *(s16 *)(a + 0x80) = 0x64;
        *(s16 *)(a + 0x82) = 0xC8;
        *(s16 *)(a + 0x84) = 0x14;
        *(s16 *)(a + 0x86) = 0x32;
        func_8004B354(a, 1);
    }
}

void func_80116254(void *arg0) {
    func_8004D4C4(0x9E, 1);
    func_8004B0D8(arg0);
    D_800BFA33 = 2;
    M2C_FIELD(arg0, s8 *, 4) = 3;
}

void f_UpdateWaterTempleQuestItemPickupActor();
s32 func_8011629C(u8 *a)
{
    u8 *p = func_80072DDC(a, 1, 5, 3);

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
    M2C_FIELD(a, s16 *, 0x5A) = 0;
    M2C_FIELD(a, s16 *, 0x5C) = 0;
    a[0xD] = 0;
    M2C_FIELD(a, s32 *, 0x3C) = D_800ECF80;
    func_80077B38(a, D_801486EC, 16);
    a[0] = 1;
    M2C_FIELD(a, s16 *, 0x80) = 0x14;
    M2C_FIELD(a, s16 *, 0x82) = 0x28;
    M2C_FIELD(a, s16 *, 0x84) = 0x14;
    M2C_FIELD(a, s16 *, 0x86) = 0x28;
    func_8004B354(a, 0);
}

void func_801163B0(s32 arg0) {
    if (func_8007778C() != 0) {
        func_8004B374(arg0, 0);
    }
}

void f_CollectRoundCogPickup(void *arg0) {
    if (func_80040B48(0x2B) >= 0) {
        func_8004D4C4(0x27, 1);
        func_8004B0D8(arg0);
    }
    M2C_FIELD(arg0, s8 *, 4) = 3;
}

void func_80116430(u8 *a) {
    a[0xB] = 0x10;
    a[0x47] = 0;
    M2C_FIELD(a, s16 *, 0x5A) = 0;
    M2C_FIELD(a, s16 *, 0x5C) = 0;
    a[0xD] = 0;
    M2C_FIELD(a, s32 *, 0x3C) = D_800ECF80;
    func_80077B38(a, D_801486EC, 1);
    M2C_FIELD(a, s16 *, 0x68) = 0xA1;
    a[0] = 1;
    M2C_FIELD(a, s16 *, 0x80) = 0x28;
    M2C_FIELD(a, s16 *, 0x82) = 0x50;
    M2C_FIELD(a, s16 *, 0x84) = 0x28;
    M2C_FIELD(a, s16 *, 0x86) = 0x50;
    M2C_FIELD(a, s16 *, 0x60) = M2C_FIELD(a, s16 *, 0x32);
    func_8004B354(a, 0);
}

void func_801164C0(void *arg0) {
    u16 temp_a0;

    func_8007778C();
    temp_a0 = (M2C_FIELD(arg0, u16 *, 0x40) + 0x40) & 0xFFF;
    M2C_FIELD(arg0, u16 *, 0x40) = temp_a0;
    M2C_FIELD(arg0, s16 *, 0x32) = (s16) (M2C_FIELD(arg0, u16 *, 0x60) + (func_80083E80(temp_a0) >> 8));
    func_8004B374(arg0, 0);
}

void func_80116518(void *arg0) {
    func_8004A3D4();
    D_800BF870.pad1[0x1CE] |= 0x40;
    M2C_FIELD(arg0, s8 *, 4) = 3;
}

void func_8011655C(u8 *a) {
    a[0xB] = 0x10;
    a[0x47] = 0;
    M2C_FIELD(a, s16 *, 0x5A) = 0;
    M2C_FIELD(a, s16 *, 0x5C) = 0;
    a[0xD] = 0;
    M2C_FIELD(a, s32 *, 0x3C) = D_800ECF80;
    func_80077B38(a, D_801486EC, 7);
    M2C_FIELD(a, s16 *, 0x68) = 0xA5;
    a[0] = 1;
    M2C_FIELD(a, s16 *, 0x80) = 0x28;
    M2C_FIELD(a, s16 *, 0x82) = 0x50;
    M2C_FIELD(a, s16 *, 0x84) = 0xA;
    M2C_FIELD(a, s16 *, 0x86) = 0x14;
    func_8004B354(a, 0);
}

void func_801165EC(s32 arg0) {
    func_8007778C();
    func_8004B374(arg0, 0);
}

void f_Collect100YearAmuletPickup(void *arg0) {
    if (func_80040B48(0x89) >= 0) {
        func_8004A3D4(arg0);
        D_800BF870.pad1[0xCC] |= 0x80;
    }
    M2C_FIELD(arg0, s8 *, 4) = 3;
}

void func_80116674(u8 *a) {
    a[0xB] = 0x10;
    a[0x47] = 0;
    M2C_FIELD(a, s16 *, 0x5A) = 0;
    M2C_FIELD(a, s16 *, 0x5C) = 0;
    a[0xD] = 0;
    M2C_FIELD(a, s32 *, 0x3C) = D_800ECF80;
    func_80077B38(a, D_801486EC, 3);
    M2C_FIELD(a, s16 *, 0x68) = 0xA3;
    a[0x2A] = 0x1A;
    M2C_FIELD(a, s16 *, 0x80) = 0x64;
    M2C_FIELD(a, s16 *, 0x82) = 0xC8;
    M2C_FIELD(a, s16 *, 0x84) = 0x28;
    M2C_FIELD(a, s16 *, 0x86) = 0x50;
    func_8004B354(a, 0);
}

void func_8012485C();
extern u8 D_800BF8DF;
void func_80116704(u8 *p)
{
    func_8007778C(p);
    if (D_1F800207 == 0x1A) {
        p[0] = 1;
    } else {
        p[0] = 2;
    }
    func_8004B374(p, 0);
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
        func_8004766C(a);
        func_80049760(a);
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
            func_8004766C(a);
        }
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

typedef struct { s16 x, y, z, pad; } SVec3;
typedef struct { s16 m[3][3]; s32 t[3]; } Mat;
typedef struct { s16 x, y; } XY69;
#define G69_ldv0(r0) __asm__ volatile("lwc2	$0, 0( %0 );" "lwc2	$1, 4( %0 )" : : "r"(r0))
#define G69_rtps() __asm__ volatile(".word 0x4A180001")
#define G69_stflg(r0) __asm__ volatile("cfc2 $12, $31;" "nop;" "sw $12, 0( %0 )" : : "r"(r0) : "$12", "memory")
#define G69_stsxy2(r0) __asm__ volatile("swc2 $14, 0( %0 )" : : "r"(r0) : "memory")
#define G69_stsz3(r0) __asm__ volatile("swc2 $19, 0( %0 )" : : "r"(r0) : "memory")
extern s32 D_1F800080_ddd3_ff25;
extern s32 D_801485E8[];
extern SVec3 D_1F8000C0;
extern u32 *D_800ED8C8;
extern void *D_800BF544;
extern Mat D_1F800000_c2ec;
extern u16 D_1F8000D0[];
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

    zp = &D_1F800080_ddd3_ff25;
    px = (s16 *)D_801485E8;
    cam = (u8 *)D_1F8000D0;
    p = D_800BF544;
    seed = W_d1fb(a, 0x50);
    dx = H(cam, 0x34);
    dy = H(cam, 0x36);
    dz = H(cam, 0x38);
    dx <<= 11;
    dy <<= 11;
    dz <<= 11;
    dx >>= 12;
    dy >>= 12;
    dz >>= 12;
    v.x = UH(cam, 2) - 0x400;
    v.y = UH(cam, 6) - 0x400;
    v.z = UH(cam, 0xA) - 0x400;
    v.x += dx;
    v.z += dz;
    v.y += dy;
    dx = H(a, 0x2C) - v.x;
    dy = H(a, 0x2E) - v.y;
    dz = H(a, 0x30) - v.z;
    ox = H(a, 0x48);
    oy = H(a, 0x4A);
    oz = H(a, 0x4C);
    func_80084660(cam + 0x28);
    func_80084220(&v, D_1F800000_c2ec.t);
    D_1F800000_c2ec.t[0] += W_d1fb(cam, 0x3C);
    D_1F800000_c2ec.t[1] += W_d1fb(cam, 0x40);
    D_1F800000_c2ec.t[2] += W_d1fb(cam, 0x44);
    func_80084690(&D_1F800000_c2ec);
    __asm__("" : "+r"(zp));
    for (i = 32; i > 0; i--, px += 2) {
        rx = seed >> 16;
        D_1F8000C0.x = (x = rx + dx) & 0x7FF;
        seed = seed * D_801450D8 + 1;
        ry = seed >> 16;
        y = ry + dy;
        D_1F8000C0.y = y & 0x7FF;
        seed = seed * D_801450D8 + 1;
        rz = seed >> 16;
        z = rz + dz;
        D_1F8000C0.z = z & 0x7FF;
        G69_ldv0(&D_1F8000C0);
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
            W_d1fb(p, 4) = 0x52FFFFFF;
            W_d1fb(p, 0xC) = 0x808080;
            {
                s32 d0 = *px - H(p, 8);
                s32 d1 = px[1] - H(p, 0xA);
                d0 <<= 1;
                d1 <<= 1;
                UH(p, 0x10) = UH(p, 8) + d0;
                UH(p, 0x12) = UH(p, 0xA) + d1;
            }
            do {
            {
                s32 zi = *zp; u32 *o1 = D_800ED8C8 + zi;
                W_d1fb(p, 0) = *o1 | 0x04000000;
                *o1 = (u32)p;
            }
            } while (0);
            *px = UH(p, 8);
            px[1] = UH(p, 0xA);
            p += 0x14;
            __asm__("" : "+r"(p));
            func_80083DE0(p, 0, 1, 0x15, 0);
            do {
            {
                s32 zi = *zp; u32 *o2 = D_800ED8C8 + zi;
                W_d1fb(p, 0) = *o2 | 0x02000000;
                *o2 = (u32)p;
            }
            } while (0);
            p += 0xC;
        } else {
            *px = UH(p, 8);
            px[1] = UH(p, 0xA);
        }
    }
    D_800BF544 = p;
    H(a, 0x48) = dx;
    H(a, 0x4A) = dy;
    H(a, 0x4C) = dz;
}

#define HU(p,o) (*(u16 *)((u8 *)(p) + (o)))
#define W_bd21(p,o) (*(s32 *)((u8 *)(p) + (o)))
extern u8 D_80144BEC[];
void func_80116D3C(u8 *a) {
    u8 *t = D_800E7E80;
    s32 v, n, w, k;

    switch (a[4]) {
    case 0:
        a[4] = 1;
        a[5] = 0;
        a[0x29] = 0;
        W_bd21(a, 0x58) = t[0x147];
        H(a, 0x4E) = 0;
        W_bd21(a, 0x3C) = (s32)D_80144BEC;
        H(a, 0x32) = -0x14;
    case 1:
        if (t[0x181] == 0) {
            a[4] = 2;
        }
        if (++a[5] == 3) {
            a[5] = 0;
            a[0x29] += 0x20;
        }
        {
            u16 x = D_1F800160_3621;
            u16 z = D_1F800164_7d8c;
            u16 y;
            H(a, 0x2C) = x;
            y = D_1F800162_b816;
            H(a, 0x30) = z;
            H(a, 0x2E) = y + 0x14;
        }
        H(a, 0x2C) += (H(t, 0x98) * 15) >> 11;
        H(a, 0x2E) += (H(t, 0x9E) * 15) >> 11;
        H(a, 0x30) += (H(t, 0xA4) * 15) >> 11;
        H(a, 0x48) = 0;
        H(a, 0x4A) = HU(t, 0x56);
        H(a, 0x4C) = HU(t, 0x58);
        if (W_bd21(a, 0x58) != t[0x147]) {
            W_bd21(a, 0x58) = t[0x147];
            H(a, 0x4E) = 0;
        }
        H(a, 0x4E) += (__builtin_abs((s16)HU(t, 0x44) >> 1) - H(a, 0x4E)) >> 3;
        n = H(a, 0x4E) >> 9;
        n += 5;
        if (n >= 0x10) {
            n = 0xF;
        }
        v = (n + 0x10) << 16;
        __asm__ volatile("");
        w = n | 0x1000;
        W_bd21(a, 0x50) = v | w;
        w = __builtin_abs(H(t, 0x44));
        w -= 0x28;
        if (w > 0x1000) {
            w = 0;
        } else if (w < 0) {
            w = 0x1000;
        } else {
            w = 0x1000 - w;
        }
        W_bd21(a, 0x54) = w;
        a[1] = t[1];
        break;
    case 2:
    case 3:
        func_8007A624(a);
        break;
    }
}

typedef struct { u16 a, b; } Pair6F70;
#define WU(p,o) (*(u32 *)((u8 *)(p) + (o)))
extern u16 D_80143CF8[];
extern u8 D_80143CFC[];
void func_80116F70(u8 *a) {
    u8 *o = *(u8 **)(a + 0x10);
    s32 p; u8 t; s32 y; s32 x;
    switch (a[4]) {
    case 0:
        H(a, 0x32) = -0x28;
        y = (s32)D_80143CF8;
        x = *(u16 *)y;
        W_bd21(a, 0x38) = 0;
        y = ((u16 *)y)[1];
        a[4] = 1;
        a[6] = 0x32;
        a[5] = 0;
        W_bd21(a, 0x50) = 0;
        W_bd21(a, 0x58) = 0x1000;
        H(a, 0x44) = x;
        H(a, 0x46) = y;
    case 1:
    case 2:
        p = W_bd21(a, 0x38);
        W_bd21(a, 0x34) = p;
        if (p == 0) {
            p = (s32)D_80143CFC;
            W_bd21(a, 0x38) = p;
            W_bd21(a, 0x34) = p;
        }
        if (a[4] == 1) {
            switch (a[5]) {
            case 0:
                W_bd21(a, 0x50) += 0x22;
                WU(a, 0x58) >>= 1;
                if (WU(a, 0x50) >= 0x400) {
                    W_bd21(a, 0x54) = 0;
                    a[5]++;
                }
                break;
            case 1:
                x = W_bd21(a, 0x54);
                W_bd21(a, 0x50) = ((func_80083E80(x) << 9) >> 12) + 0x400;
                W_bd21(a, 0x54) += 0x199;
                break;
            }
            if (o[4] >= 2 || (t = a[6]--, t == 0)) {
                a[4] = 2;
            } else {
                H(a, 0x2E) = HU(o, 0x32) - 0x6E;
                H(a, 0x2C) = HU(o, 0x2E) - ((H(o, 0x98) * 5) >> 9);
                H(a, 0x30) = HU(o, 0x36) - ((H(o, 0xA4) * 5) >> 9);
            }
        } else {
            W_bd21(a, 0x58) += 0x200;
            y = W_bd21(a, 0x50);
            if ((u32)y < 0x81) {
                a[4] = 3;
                return;
            }
            W_bd21(a, 0x50) = y - 0x66;
        }
        a[1] = o[1];
        break;
    case 3:
        func_8007A624(a);
        break;
    }
}

#define SH(o) (*(s16 *)(a + (o)))
#define UH_1ff1(o) (*(u16 *)(a + (o)))
#define SW(o) (*(s32 *)(a + (o)))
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
        SH(0x4E) = 0;
        SH(0x32) = -0x14;
        do {
            st = a[4];
        } while (0);
    case 1:
    case 2:
        a[1] = 1;
        if (st == 1) {
            SH(0x4E) += (0x100 - SH(0x4E)) >> 3;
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
            SH(0x4E) += -SH(0x4E) >> 3;
            if (SH(0x4E) <= 0x20) {
                a[4] = 3;
            }
        }
        { s32 w = SH(0x4E) * 3; st = w >> 5;
        st += 3;
        w = (st + 0x10) << 16;
        st |= 0x1000;
        SW(0x50) = w | st; }
        SW(0x54) = (0x100 - SH(0x4E)) << 2;
        a[0x29] += 3;
        if (a[0x29] >= 0x38) {
            a[0x29] -= 0x38;
        }
        break;
    case 3:
        func_8007A624(a);
        break;
    }
}

typedef struct { s16 vx, vy, vz, pad; } SV_7a9b;
extern u8 *D_800BF544_37fb;
extern s32 D_1F800090_3460;
void func_8011731C(u8 *s, s32 dv, s16 dz, s32 du)
{
    SV_7a9b v[4];
    s32 flag;
    s32 otz;
    u8 *t = D_800BF544_37fb;
    s32 *dq = &D_1F800090_3460;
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
            { u32 *b = D_800ED8C8; ot = b + otz; }
            *(u32 *)t = *ot | 0xC000000;
            *ot = (u32)t;
        } while (0);
        t += 0x34;
    } while (s += 0x24, n > 0);
    D_800BF544_37fb = t;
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
    s32 *dq = &D_1F800090_3460;
    s32 i;
    s32 k;
    u8 m;

    col = D_801098D4;
    ta = D_801098D8;
    tb = D_801098F0;
    pos.vx = UH(a, 0x2E);
    pos.vy = UH(a, 0x32);
    pos.vz = UH(a, 0x36);
    col.g = (q[2] << 6) / 312;
    gte_ldfcdir(0, 0, 0);
    i = 0;
    k = q[4];
    H(a, 0x58) = 0;
    *dq = k;
    for (; i < 4; i++) {
        func_80031F84(&pos, &col, a + 0x54);
        func_8011731C(D_80145000, ((u8 *)q)[1], 0, ((u8 *)q)[0]);
        UH(a, 0x5A) += 0x400;
    }
    gte_ldfcdir(0, 0, 0x1000 - q[4]);
    i = 0;
    *dq = (q[4] >> 2) + 0xC00;
    H(a, 0x58) = 0x800;
    m = 0x80;
    col.g = m;
    for (; i < 4; i++) {
        func_80031F84(&pos, &col, a + 0x54);
        func_8011731C(D_80145000, m - ((u8 *)q)[1], 0, m - ((u8 *)q)[0]);
        UH(a, 0x5A) += 0x400;
    }
    *dq = q[4];
    func_800318A0(&pos, D_800A1CD4, D_800A1CCC);
    func_80027768(ta.w[((u8 *)q)[2]], 0, 0, 0);
    rot.vx = 0;
    rot.vz = 0;
    rot.vy = func_80085690(pos.vx - D_1F8000D0_399c[1], pos.vz - D_1F8000D0_399c[5]);
    { s16 c = 0x22; pos.vy = pos.vy + c - (u16)q[2]; }
    func_800318A0(&pos, D_800A1CD4, &rot);
    func_80027768(tb.w[((u8 *)q)[3]], 0, 0, 0);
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
    s32 *p90 = &D_1F800090_3460;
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
    c = (u16)(D_1F80017C_0fe7 % 6u);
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
        func_800318A0(&u, D_800A1CD4, a + 0x48);
        LDV0(&u);
        if (func_800317CC(*(s16 *)(a + 0x32)) == 0) {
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
        c = (u16)(D_1F80017C_0fe7 % 6u);
        for (j = 0; j < 8; j++) {
            u.x = 0x2DC2;
            u.y = (j * -0x677) / 8 - 0x21FF;
            u.z = 0x2134;
            func_800318A0(&u, D_800A1CD4, a + 0x48);
            LDV0(&u);
            if (func_800317CC(*(s16 *)(a + 0x32)) == 0) {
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
        t = seed + (D_1F80017C_0fe7 << 8);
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
        v.x = w.x + ((func_80083F50(ang) * m) >> 12);
        v.z = w.z + ((func_80083E80(ang) * m) >> 12);
        v.y = w.y + (h + k * 3) * k;
        {
            SVecL *pv = &v;

            func_800318A0(pv, D_800A1CD4, a + 0x48);
            LDV0(pv);
            if (func_800317CC(*(s16 *)(a + 0x32)) == 0) {
                *p90 = 0;
                *p88 = *p84;
                func_80027A4C(tbl + k * 16, D_8009D5F8);
            }
        }
    }
}

typedef struct { u8 pad[0x3C]; s32 x, y, z; } CamT;
extern Mat D_1F8000F8_c2ec;
extern s32 D_1F800014_c2ec[];
extern CamT D_1F8000D0_c2ec;
extern RingVec D_80148668[];
#define T2_avsz3() __asm__ volatile(".word 0x4B58002D")
#define T2_rtpt4() __asm__ volatile("nop;nop;nop;nop;.word 0x4A280030;nop;nop;nop;nop")
#define T2_stotz(r0) __asm__ volatile("swc2 $7, 0( %0 )" : : "r"(r0) : "memory")
#define T2_stsxy3_f3(r0) __asm__ volatile("addu $12,%0,$0;" "swc2 $12,8($12);" "swc2 $13,12($12);" "swc2 $14,16($12)" : : "r"(r0) : "$12", "$13", "$14", "$15", "memory")
void func_80117E84(u8 *arg0)
{
    u8 *a = arg0;
    Mat *m = &D_1F800000_c2ec;
    s32 s = H(a, 0x50);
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

    dq = ((s - 0x14) << 7) / H(a, 0x54);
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
    gte_MulMatrix0(&D_1F8000F8_c2ec, &D_1F800000_c2ec, &D_1F800000_c2ec);
    gte_ldv0(a + 0x2C);
    gte_rtv0();
    gte_stlvnl(D_1F800014_c2ec);
    m->t[0] += D_1F8000D0_c2ec.x;
    m->t[1] += D_1F8000D0_c2ec.y;
    m->t[2] += D_1F8000D0_c2ec.z;
    gte_SetRotMatrix(m);
    gte_SetTransMatrix(m);
    v = D_80148668;
    p = D_800BF544;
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
        ot = &D_800ED8C8[otz];
        do {
            p[0] = *ot | 0x05000000;
        } while (0);
        *ot = (u32)p;
        p += 6;
        q = p;
        func_80083DE0(q, 0, 1, 0x35, 0);
        ot = &D_800ED8C8[otz];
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
        ot = &D_800ED8C8[otz];
        do {
            p[0] = *ot | 0x05000000;
        } while (0);
        *ot = (u32)p;
        p += 6;
        q = p;
        func_80083DE0(q, 0, 1, 0x55, 0);
        ot = &D_800ED8C8[otz];
        do {
            q[0] = *ot | 0x02000000;
        } while (0);
        *ot = (u32)q;
        q += 3;
        p = q;
    }
    D_800BF544 = p;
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
            func_8002B278(a);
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
            e = func_8003116C(8, sp, 0);
            if (e != NULL) {
                e[0x28] = a[0x28];
            }
            a[5]++;
            break;
        }
        break;
    case 2:
    case 3:
        func_8007A624(a);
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
        W_bd21(a, 0x48) = 0;
        W_bd21(a, 0x4C) = 0;
        W_bd21(a, 4) = 1;
    case 1:
        if (D_800E7EAA != 0x27) {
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
                    p->arr[i] = ~(func_8009A450() & 0x3FF);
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
                        p->arr[i] = ~(func_8009A450() & 0x1F);
                    } else {
                        p->arr[i] = 0;
                    }
                }
            }
        }
        H(a, 0x4A) += 0xD;
        p->h8 -= 0x3A;
        a[1] = 1;
        break;
    case 3:
        func_8007A624(a);
        break;
    }
}

typedef struct { u8 b[4]; } C4;
typedef struct { s32 w[4]; } X4;
typedef struct { s32 n; u8 d[4]; } SD;
#define LDV0(r0) __asm__ volatile("lwc2	$0, 0( %0 );" "lwc2	$1, 4( %0 )" : : "r"(r0))
extern C4 D_80109A10;
extern X4 D_80109A14;
extern C4 D_80109A24;
extern u8 D_80109980[];
extern u8 D_80109914[];
extern SD D_801099EC;
void func_801187F4(u8 *a)
{
    u8 *s = a + 0x50;
    s32 *p90 = &D_1F800090_3460;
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
        *p90 = H(s, 6);
        for (; i < 4; i++) {
            do {
                func_800318A0(a + 0x2C, &col, a + 0x48);
            func_80027768(D_80109980, 0, H(a, 0x32), 0);
            } while (0);
            UH(a, 0x4A) += 0x400;
        }
    }
    r = func_8009A450();
    i = 0;
    u = H(s, 2) + (r & 0x1FF);
    col.b[0] = col.b[2] = 0x20;
    *p90 = u;
    col.b[1] = s[1];
    for (; i < 4; i++) {
        do {
            func_800318A0(a + 0x2C, &col, a + 0x48);
        func_80027768(D_80109914, 0, H(a, 0x32), 0);
        } while (0);
        UH(a, 0x4A) += 0x400;
    }
    ang = H(s, 8);
    for (i = 0; i < 0x24; i++, ang += 0x155) {
        pts[i].vx = UH(a, 0x2C) + ((func_80083F50(ang) * 400) >> 12);
        pts[i].vz = UH(a, 0x30) + ((func_80083E80(ang) * 400) >> 12);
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
        X4 x = D_80109A14;
        C4 c = D_80109A24;

        { s16 *hp = (s16 *)(s + 0xC); h = hp[i]; }
        if (h < 0) {
            pts[0].vx = UH(a, 0x2C) + ((func_80083F50(ang) * 400) >> 12);
            pts[0].vz = UH(a, 0x30) + ((func_80083E80(ang) * 400) >> 12);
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
                func_80027A4C(D_801099EC.d, D_801099EC.n);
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
        H(b, 2) = 0x1000;
        H(b, 0xC) = 0;
        H(b, 0x18) = 0;
        b[7] = 0;
        b[0x13] = 0;
        if (D_800BF8E3 == 0xFF) {
            a[4] = 2;
        }
        break;
    case 1:
        if (D_800BF816 == 0) {
            a[4] = 3;
            break;
        }
        switch (a[5]) {
        case 0:
            a[5] = 1;
        case 1:
            if (H(b, 2) > 0) {
                H(b, 2) -= 0x44;
            } else {
                a[5]++;
            }
            break;
        case 2:
            r = func_80083E80(D_1F80017C_0fe7);
            H(b, 2) = (r >> 4) + (func_8009A450() & 0x1FF);
            if (a[6] >= 3 && a[7] >= 3) {
                a[5]++;
            }
            break;
        case 3:
            if (H(b, 2) < 0x1000) {
                H(b, 2) += 0x199;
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
            t = 0x1000 - H(b, 2);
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
            H(b, 0xC) += 0x2D;
            if (H(b, 0xC) >= 0x1000) {
                H(b, 0xC) = 0x1000;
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
            b[8] = func_8009A450() | 0x80;
            if (a[5] >= 3) {
                a[6]++;
            }
            break;
        case 4:
            break;
        }
        switch (a[7]) {
        case 0:
            t = 0x1000 - H(b, 2);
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
            H(b, 0x18) += 0x2D;
            if (H(b, 0x18) >= 0x1000) {
                H(b, 0x18) = 0x1000;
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
            b[0x14] = func_8009A450() | 0x80;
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
        if (D_800BF816 == 0) {
            a[4] = 3;
            break;
        }
        if (D_1F8000D2 >= 0x394F) {
            a[1] = 0;
            break;
        }
        switch (a[5]) {
        case 0:
            W_d1fb(b, 4) = 0;
            W_d1fb(b, 0x10) = 0;
            W_d1fb(b, 8) = 0;
            W_d1fb(b, 0x14) = 0;
            H(b, 0xC) = 0x1000;
            H(b, 0x18) = 0x1000;
            a[5] = 1;
        case 1:
            b[8] = b[0x14] = (func_8009A450() & 0x7F) - 0x80;
            break;
        }
        a[1] = 1;
        break;
    case 3:
        func_8007A624(a);
        break;
    }
}

typedef struct { SV_7a9b v[4]; } V4;
typedef struct { s32 w[3]; } X3;
#define LDV0(r0) __asm__ volatile("lwc2	$0, 0( %0 );" "lwc2	$1, 4( %0 )" : : "r"(r0))
extern C4 D_80109A70;
extern V4 D_80109A74;
extern X3 D_80109A94;
extern C3 D_80109AA0;
extern u8 D_8014464C[];
void func_8011920C(u8 *a)
{
    u8 *s = a + 0x50;
    s32 *p90 = &D_1F800090_3460;
    s32 *p84 = &D_1F800084;
    s32 *p88 = &D_1F800088;
    C4 col = D_80109A70;
    V4 v = D_80109A74;
    SV_7a9b w[3];

    gte_ldfcdir(0, 0, 0);
    *p90 = H(s, 2);
    func_800321D8(&v.v[0], &col, &v.v[1]);
    func_80027768(D_8014464C, 0, -0x64, 0);
    func_800321D8(&v.v[2], &col, &v.v[3]);
    func_80027768(D_8014464C, 0, -0x64, 0);
    {
        X3 x = D_80109A94;
        C3 c = D_80109AA0;
        s32 t;

        x.w[0] = x.w[1] = W_d1fb(s, 4);
        t = H(s, 0xC);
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
        func_800329E0(6);
        LDV0(w);
        if (func_800317CC(0) == 0) {
            { s32 u = W_d1fb(s, 8); *p88 = *p84; func_8002E680(0, 0xF, u, 0x28); }
        }
        x.w[0] = x.w[1] = W_d1fb(s, 0x10);
        t = H(s, 0x18);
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
        func_800329E0(6);
        LDV0(w);
        if (func_800317CC(0) == 0) {
            { s32 u = W_d1fb(s, 0x14); *p88 = *p84; func_8002E680(0, 0xF, u, 0x28); }
        }
    }
}

#define LDV0(r0) __asm__ volatile("lwc2	$0, 0( %0 );" "lwc2	$1, 4( %0 )" : : "r"(r0))
void func_80119578(u8 *a)
{
    u8 *a_p = a;
    SVecL v;
    s16 *b = (s16 *)(a_p + 0x50);
    s32 *p84 = &D_1F800084;
    s32 *p90 = &D_1F800090_3460;
    s32 *p88 = &D_1F800088;
    u8 *tbl = D_8009D5FC;
    s32 i;
    s32 dx;
    s32 dz;
    s32 dy;
    s32 r;
    s32 s;

    gte_ldfcdir(0, 0, 0);
    func_800329E0(6);
    i = 0;
    dx = b[0] - *(s16 *)(a_p + 0x2C);
    dz = b[2] - *(s16 *)(a_p + 0x30);
    dy = *(s16 *)(a_p + 0x2E) - b[1];
    for (; i < *(s16 *)(a_p + 0x4E) << 9; i += 0x200) {
        r = func_8009A450() & 0xFF;
        r = i - -r;
        r += D_1F80017C_0fe7 << 6;
        r &= 0x3FF;
        s = func_80083E80(r | 0x400);
        v.x = *(u16 *)(a_p + 0x2C) + ((dx * r) >> 10);
        v.z = *(u16 *)(a_p + 0x30) + ((dz * r) >> 10);
        v.y = (u16)b[1] + ((s * dy) >> 12);
        __asm__ volatile("");
        r = (r * 13) >> 10;
        LDV0(&v);
        if (func_800317CC(-10) == 0) {
            *p90 = 0;
            *p88 = *p84;
            func_80027A4C(tbl + r * 8, D_8009D5F8);
        }
    }
}

extern u8 D_80144200[];
extern s32 D_801441FC;
#define LDV0(r0) __asm__ volatile("lwc2	$0, 0( %0 );" "lwc2	$1, 4( %0 )" : : "r"(r0))
void func_8011973C(u8 *a)
{
    SVecL v;
    s32 *p84 = &D_1F800084;
    s32 *p88 = &D_1F800088;
    s32 *p90 = &D_1F800090_3460;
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
    func_800329E0(6);
    i = 0;
    do {
        v.x = *(u16 *)(a + 0x2E);
        ang = (i + (D_1F80017C_0fe7 << 6)) & 0x3FF;
        v.z = *(u16 *)(a + 0x36);
        v.y = *(u16 *)(a + 0x32) + ((ang * 25) >> 7);
        n = ang >> 6;
        LDV0(&v);
        if (func_800317CC(3) == 0) {
            *p90 = k;
            *p88 = *p84;
            *p84 = (*p84 * s) >> 8;
            func_80027A4C(tbl + n * 8, D_801441FC);
        }
        i += 0x155;
    } while (i < 0x400);
}

extern u8 D_1F8000D0_b839[];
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
        M2C_FIELD(a, u8 **, 0x40) = D_8014511C;
        M2C_FIELD(a, u8 **, 0x3C) = D_8014511C;
        M2C_FIELD(a, u8 **, 0x50) = D_801450B4;
        a[4] = 1;
        a[5] = 0;
        a[0x29] = 0;
    case 1:
        switch (a[5]) {
        case 0:
            if (M2C_FIELD(a, s16 *, 0x2E) < q[1]) {
                a[5] = 1;
            } else {
                M2C_FIELD(a, s16 *, 0x2E) -= 0x1A;
                M2C_FIELD(a, s16 *, 0x2C) += -0x10 + (func_8009A450() >> 11);
                M2C_FIELD(a, s16 *, 0x30) += -0x10 + (func_8009A450() >> 11);
            }
            break;
        case 1:
            p = M2C_FIELD(a, u8 **, 0x40);
            M2C_FIELD(a, u8 **, 0x3C) = p;
            if (p == NULL) {
                a[4] = 2;
            }
            break;
        }
        if (func_8002B278(a) == 0) {
            func_80031708(a);
            break;
        }
        s = D_1F8000D0_b839;
        M2C_FIELD(a, s16 *, 0x48) = -M2C_FIELD(s, s16 *, 0x20);
        M2C_FIELD(a, s16 *, 0x4A) = -M2C_FIELD(s, s16 *, 0x22);
        M2C_FIELD(a, s16 *, 0x4C) = -M2C_FIELD(s, s16 *, 0x24);
        break;
    case 2:
    case 3:
        func_8007A624(a);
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
    s32 *p90 = &D_1F800090_3460;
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
        t = seed + (D_1F80017C_0fe7 << 8);
        seed = seed * 5 + 1;
        t &= 0xFFF;
        w.x = i * 286 / 80;
        k = (t * 13) >> 12;
        w.z = i * 573 / 80;
        m = (r + 0x20) * k;
        h = 0x28 - n;
        w.x += 0x25AC;
        w.z += 0x1600;
        v.x = w.x + ((func_80083F50(ang) * m) >> 12);
        v.z = w.z + ((func_80083E80(ang) * m) >> 12);
        v.y = w.y + (h + k) * k;
        pv = &v;
        func_800318A0(pv, D_800A1CD4, a + 0x48);
        LDV0(pv);
        if (func_800317CC(-0x28) == 0) {
            *p88 = *p84;
            func_80027A4C(tbl + k * 16, D_8009D5F8);
        }
    }
}

extern s16 D_1F800162;
typedef struct { s16 v[9]; } FxParam914;
typedef struct { FxParam914 e[10]; } FxTable914;
extern FxTable914 D_80109AA4;
/* func_8011BD98, inlined (its parameters in another order) */
static inline void Spawn914(s16 *pos, s32 k, s32 life)
{
    FxTable914 t;
    u8 *e;
    u8 *q;

    e = (u8 *)func_80031220(0x914, pos, -0x1E);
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
        *(s16 *)(a + 0x48) = func_8009A450() | 1;
        *(s16 *)(a + 0x4A) = func_8009A450() | 1;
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
        func_8007A624(a);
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
        *(s16 *)(a + 0x48) = func_8009A450() | 1;
        *(s16 *)(a + 0x4A) = func_8009A450() | 1;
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
        func_8007A624(a);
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
        *(s16 *)(a + 0x48) = func_8009A450() | 1;
        *(s16 *)(a + 0x4A) = func_8009A450() | 1;
        *(s16 *)(a + 0x4E) = 0;
        a[4] = 1;
    case 1:
        t = ++*(s16 *)(a + 0x4E);
        if ((u32)(t - 0x30) < 0x6A && (t - 0x30) % 14 == 0) {
            func_80074590(0x33, -7, 0xF);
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
            p[1] = D_1F800162 - 0x320;
            p[0] = D_1F800160 + (func_8009A450() & 0x1FF) - 0x100;
            p[2] = D_1F800164 + (func_8009A450() & 0x1FF) + 0x200;
            Spawn914(p, 0, 0xF);
        }
        if (t >= 0xD2) {
            a[4] = 2;
        }
        break;
    case 2:
    case 3:
        func_8007A624(a);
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
        *(s16 *)(a + 0x48) = func_8009A450() | 1;
        *(s16 *)(a + 0x4A) = func_8009A450() | 1;
        *(s16 *)(a + 0x4E) = 0;
        a[4] = 1;
    case 1:
        t = ++*(s16 *)(a + 0x4E);
        if (t == 0xBD || t == 0xCC) {
            FxPos914 p = D_80109B58;
            Spawn914(p.v, 3, 0x40);
        }
        if (t == 0xC2) {
            *(void **)(a + 0x10) = (void *)func_800310F4(0x908, -0x14);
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
            p[1] = D_1F800162 - 0x4B0;
            p[0] = D_1F800160 + (func_8009A450() & 0x1FF) - 0x180;
            p[2] = D_1F800164 + (func_8009A450() & 0x1FF) - 0x180;
            Spawn914(p, 0, 0xF);
        }
        if (*(s16 *)(a + 0x4E) >= 0x1AE) {
            a[4] = 2;
        }
        break;
    case 2:
    case 3:
        func_8007A624(a);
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
    s32 yaw = H(a, 0x48);
    s32 seed;
    s32 *dq = &D_1F800090_3460;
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

    h = H(a, 0x4E);
    sc = (h * 5) >> 9;
    sq = sc * sc;
    seed = W_d1fb(a, 0x48);
    if (UH(s, 0) & 1) {
        kt = h * 13; __asm__("" : "+r"(kt)); k = kt >> 13;
    } else {
        kt = h * 13; __asm__("" : "+r"(kt)); k = kt >> 12;
    }
    if (UH(s, 0) & 2) {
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
    func_800329E0(6);
    for (n = H(s, 0xA); n > 0; n--) {
        r = seed >> 8;
        seed = seed * 5 + 1;
        x = seed >> 8;
        seed = seed * 5 + 1;
        z = seed >> 8;
        seed = seed * 5 + 1;
        { s16 m = UH(s, 0xE); r &= m; r -= m >> 1; }
        { s16 m = UH(s, 0xC); x &= m; x -= m >> 1; __asm__("" : "=r"(y) : "0"(r) : "memory"); }
        { s16 m = UH(s, 0x10); z &= m; z -= m >> 1; }
        c = func_80083F50(0xED2);
        rx = x * c - z * func_80083E80(0xED2);
        sn = func_80083E80(0xED2);
        c = func_80083F50(0xED2);
        rz = x * sn + z * c;
        r = seed >> 26;
        seed = seed * 5 + 1;
        r2 = seed >> 8;
        seed = seed * 5 + 1;
        {
            s32 rs_t = (seed >> 8) & 0xF;
            sp = rs_t;
        }
        d = r - H(s, 8);
        { s16 m = UH(s, 4); yaw += H(s, 2) + (r2 & m) - (m >> 1); }
        sp += H(s, 6);

        px = (func_80083E80(yaw) * sp) >> 12;
        pz = (func_80083F50(yaw) * sp) >> 12;
        rx >>= 12;
        rz >>= 12;
        if (UH(s, 0) & 2) {
            pz = 0;
            d = 0;
            px = 0;
        }
        pos.vx = UH(a, 0x2C) + rx + px * sc;
        pos.vy = UH(a, 0x2E) + y + d * sc + sq;
        pos.vz = UH(a, 0x30) + rz + pz * sc;
        LDV0(&pos);
        if (func_800317CC(-0x50) == 0) {
            *p84 = (*p84 * H(s, 0x12)) >> 8;
            *p88 = *p84;
            func_80027A4C(tbl, D_8009D5F8);
        }
    }
}

#define W(p, o) M2C_FIELD(p, u32 *, o)
typedef struct {
    u8 b[6][4];
} FlickerTbl;
extern FlickerTbl D_80109B60;
void func_8011B124(u8 *a) {
    FlickerTbl t = D_80109B60;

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
        func_8007A624(a);
        break;
    }
}

s32 func_8011B344(s32 arg0, s32 arg1, s32 arg2, s32 arg3) {
    void *temp_v0;

    temp_v0 = func_8003116C(0x917, arg0, (s16) arg1);
    if (temp_v0 != NULL) {
        M2C_FIELD(temp_v0, s16 *, 0x50) = (s16) arg2;
        M2C_FIELD(temp_v0, s16 *, 0x54) = (s16) arg3;
    }
    return (s32) temp_v0;
}

extern void func_8007A624();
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
        if (D_800BFE56 & 0x100) {
            a[1] = 0;
        } else if (D_800BF816 != 0) {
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
        func_8007A624(a);
        break;
    }
}

#define gte_ldfcdir(r0, r1, r2) __asm__ volatile("ctc2	%0, $21;" "ctc2	%1, $22;" "ctc2	%2, $23" : : "r"(r0), "r"(r1), "r"(r2))
extern s32 D_1F800090[];
void f_UpdateWaterTempleQuestPropActor();
void func_8011B4A8(u8 *p)
{
    u8 buf[0x30];
    s32 *d;
    s32 v, a, b;

    func_800318A0(p + 0x2C, p + 0x50, p + 0x48);
    d = D_1F800090;
    gte_ldfcdir(0, 0, 0);
    v = *(s32 *)(p + 0x54);
    a = *(s32 *)(p + 0x3C);
    b = *(s16 *)(p + 0x32);
    *d = v;
    func_80027768(a, 0, b, p[0x29]);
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
    if (W_bd21(a, 0x34) == 0) return;
    func_800329E0(6);
    t = W_bd21(a, 0x34);
    AREA_gte_ldv0(a + 0x2C);
    if (func_800317CC(H(a, 0x32)) == 0) {
        r = func_80083E80(W_bd21(a, 0x50));
        {
        register s32 k __asm__("$4");
        s32 y;
        x = (k = *p84) * r; //P
        w = W_bd21(a, 0x58); //P
        y = k * (0x1000 - w); //P
        D_1F800090_3460 = w; //P
        *p88 = (x << 1) >> 12; //P
        *p84 = (u32)y >> 12; //P
        }
        t = func_800328BC(a, t);
    }
    W_bd21(b, 0x38) = t;
}

void func_8011B5EC(u8 *p)
{
    u8 buf[0x30];
    s32 *d;
    s32 v, a, b;

    func_800318A0(p + 0x2C, p + 0x50, p + 0x48);
    d = D_1F800090;
    gte_ldfcdir(0, 0, 0);
    v = *(s32 *)(p + 0x54);
    a = *(s32 *)(p + 0x3C);
    b = *(s16 *)(p + 0x32);
    *d = v;
    func_80027768(a, 0, b, p[0x29]);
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
    func_800318A0(&v, D_800A1CD4, p + 0x54);
    D_1F800090_3460 = 0;
    func_80027768(D_80144C10, 0, -0xA, p[0x60]);
}

typedef struct { s32 a, b; } Pair9F44;
typedef struct { Pair9F44 e[14]; } Tbl9F44;
extern Tbl9F44 D_80109864;
void func_8011B6C0(u8 *a)
{
    Tbl9F44 t = D_80109864;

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
        func_8002B278(a);
        break;
    case 2:
    case 3:
        func_8007A624(a);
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
        func_80027768(M2C_FIELD(p, s32 *, 0x3C), 0, M2C_FIELD(p, s16 *, 0x32), 0);
        M2C_FIELD(p, s16 *, 0x4E) += 0x400;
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
        func_8007A624(a);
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
        p->x = func_80083F50(ang) >> 4;
        p->y = 0;
        p->z = func_80083E80(ang) >> 4;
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
        M2C_FIELD(m, s16 *, 4) = 200;
    case 1:
        func_8002B278(a);
        m->pos += m->vel;
        if (m->pos > 0xC8) {
            a[4] = 2;
        }
        break;
    case 2:
    case 3:
        func_8007A624(a);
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
        func_8002B278(a);
        m->pos += m->vel;
        if (m->pos > m->max) {
            a[4] = 2;
        }
        break;
    case 2:
    case 3:
        func_8007A624(a);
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
        if (*(s16 *)(a + 0x4E) < 8 && (D_1F80017C_0fe7 & 1)) {
            *(s16 *)(a + 0x4E) += 1;
        }
        a[1] = 1;
        break;
    case 2:
        if (*(s16 *)(a + 0x4E) <= 0) {
            goto kill;
        }
        if (D_1F80017C_0fe7 & 1) {
            *(s16 *)(a + 0x4E) -= 1;
        }
        a[1] = 1;
        break;
    case 3:
    kill:
        func_8007A624(a);
        break;
    }
}

#define AREA_gte_ldv0(r0) __asm__ volatile("lwc2	$0, 0( %0 );" "lwc2	$1, 4( %0 )" : : "r"(r0))
typedef struct { s16 x, y, z, pad; } AreaSVec;
extern u8 D_80143D48[];
extern s32 D_80143D44;
void func_8011BC14(u8 *a) {
    AreaSVec v;
    u8 *p;
    s32 r, k;

    p = M2C_FIELD(a, u8 **, 0x78);
    if (p == NULL) {
        p = D_80143D48;
    }
    func_800329E0(6);
    v.x = M2C_FIELD(a, s16 *, 0x2E);
    v.y = M2C_FIELD(a, s16 *, 0x32);
    v.z = M2C_FIELD(a, s16 *, 0x36);
    AREA_gte_ldv0(&v);
    if (func_800317CC(-10) == 0) {
        D_1F800088 = D_1F800084;
        r = func_8009A450();
        k = D_80143D44;
        r &= 0x7FF;
        D_1F800090_3460 = r;
        M2C_FIELD(a, u8 **, 0x78) = func_80027A4C(p, k);
    }
}

#define W_bd21(p,o) (*(s32 *)((u8 *)(p) + (o)))
void func_8011BCC8(u8 *arg) {
    u8 *a = arg;
    u8 *o = arg = *(u8 **)(a + 0x10);
    u8 *p = *(u8 **)(o + 0x10);

    switch (a[4]) {
    case 0:
        H(a, 0x32) = -0x5A;
        a[4] = 1;
    case 1:
        H(a, 0x2C) = 0x2687;
        H(a, 0x2E) = -0xE14;
        H(a, 0x30) = 0x16FC;
        if (o[5] >= 4) {
            a[4] = 2;
        } else {
            s32 t = H(p, 0x32);
            a[1] = 1;
            W_bd21(a, 0x50) = (0x140 - t) * 13;
        }
        break;
    case 2:
    case 3:
        func_8007A624(a);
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
        func_80031220(0x914, a + 0x2C, -0x1E);
        break;
    case 2:
    case 3:
        func_8007A624(a);
        break;
    }
}

#define UH(p, o) (*(u16 *)((u8 *)(p) + (o)))
void func_8011BFA8(u8 *a)
{
    u16 *f = (u16 *)(a + 0x50);
    s32 c;

    switch (a[4]) {
    case 0:
        H(a, 0x32) = -0x5A;
        H(a, 0x48) = func_8009A450() | 1;
        H(a, 0x4A) = func_8009A450() | 1;
        H(a, 0x4E) = 0;
        a[4] = 1;
    case 1:
        if (*f & 4) {
            UH(a, 0x4E) += 0x199;
        } else {
            UH(a, 0x4E) += 0x88;
        }
        if (*f & 1) {
            c = H(a, 0x4E) < 0x2000;
        } else {
            c = H(a, 0x4E) < 0x1000;
        }
        if (!c) {
            a[4] = 2;
        } else {
            func_8002B278(a);
        }
        break;
    case 2:
    case 3:
        func_8007A624(a);
        break;
    }
}

void func_8011C0C0(void *a, void *b, s32 x, s32 y)
{
    u8 *e;
    u8 *q;

    e = func_80031220(0x914, b, -0x1E);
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
extern s8 D_1F80017C[];
typedef struct { s16 x, y, z; } AreaVec3s;
extern AreaVec3s D_8014527C[];
void func_8011C148(u8 *a) {
    s16 i;

    switch (a[6]) {
    case 0:
        if (--M2C_FIELD(a, s16 *, 0x40) <= 0) {
            a[6]++;
        }
        break;
    case 1:
        if (!(*(u16 *)D_1F80017C & 0xF)) {
            M2C_FIELD(a, s16 *, 0xB8) = D_8014527C[M2C_FIELD(a, s16 *, 0x7A)].x;
            M2C_FIELD(a, s16 *, 0xBA) = D_8014527C[M2C_FIELD(a, s16 *, 0x7A)].y;
            M2C_FIELD(a, s16 *, 0xBC) = D_8014527C[M2C_FIELD(a, s16 *, 0x7A)].z;
            M2C_FIELD(a, s16 *, 0x7A) = (M2C_FIELD(a, s16 *, 0x7A) + 1) & 7;
        }
        break;
    }
    if ((s16)func_8011CC48(a)) {
        f_ConfigureAquaticPlantMotion(a, 0);
        a[5] = 3;
        a[6] = 0;
        M2C_FIELD(a, s16 *, 0x6C) = 0;
    }
}

#define F16(p, o) M2C_FIELD(p, s16 *, o)
#define C0(p) M2C_FIELD(p, u8 **, 0xC0)
#define F16(p, o) M2C_FIELD(p, s16 *, o)
#define C0(p) M2C_FIELD(p, u8 **, 0xC0)
void func_8011C260(u8 *a)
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
            g = D_800BF808;
            if (M2C_FIELD(g, s32 *, 0x50) == 0) {
                func_8004CBD8(a, 0);
                M2C_FIELD(g, s32 *, 0x50) = s;
            }
        } else {
            F16(a, 0x48) = F16(a, 0x4C) = 0x180;
        }
        F16(a, 0x52) = -8;
        if (func_80077768(a[0x46] << 4, F16(a, 0x56), 1)) {
            F16(a, 0x4C) = -F16(a, 0x4C);
            F16(a, 0x52) = -F16(a, 0x52);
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

void func_8011C4BC(u8 *a)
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
    } else if ((s16)func_8011CC48(a)) {
        M2C_FIELD(*(u8 **)(a + 0xC0), u16 *, 0x38) = M2C_FIELD(a, s16 *, 0x64);
        M2C_FIELD(*(u8 **)(a + 0xC0), u16 *, 0x3A) = M2C_FIELD(a, s16 *, 0x66);
        f_ConfigureAquaticPlantMotion(a, 0);
        a[6] = 0;
        M2C_FIELD(a, s16 *, 0x6C) = 0;
    }
    if (M2C_FIELD(a, s16 *, 0x50) > 0x20) {
        M2C_FIELD(a, s16 *, 0x50)--;
    }
    func_8011CCAC(a);
}

void f_UpdateWaterTempleAquaticPlantActor(void *arg0) {
    u8 temp_v1;
    u8 temp_v1_2;

    temp_v1 = M2C_FIELD(arg0, u8 *, 4);
    switch (temp_v1) {                              /* switch 1; irregular */
    case 0:                                         /* switch 1 */
        func_8011C890(arg0);
        return;
    case 1:                                         /* switch 1 */
        func_8007778C(arg0);
        if (D_800BF873 == 0) {
            temp_v1_2 = M2C_FIELD(arg0, u8 *, 5);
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
            M2C_FIELD(arg0, s8 *, 0x29) = 0;
        }
        if (M2C_FIELD(arg0, u8 *, 1) != 0) {
            func_800518FC(arg0);
            return;
        }
        return;
    case 2:                                         /* switch 1 */
        f_DestroyWaterTempleAquaticPlant(arg0);
        return;
    case 3:                                         /* switch 1 */
        func_8007A624(arg0);
        break;
    }
}

void func_8011C890(u8 *a)
{
    if (func_80051B70(a, 0xC, 0x67) == 0) {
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
        func_8011CCAC(a);
        if (func_80048750(a) != 0) {
            u16 x = D_1F8001A0_b0de_1f9a;
            u16 y = D_1F8001A2_7766;
            H(a, 0x56) = x;
            H(a, 0x58) = y & 0xFFF;
        }
        func_800518FC(a);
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

void f_DestroyWaterTempleAquaticPlant(u8 *a) {
    func_80027144(M2C_FIELD(M2C_FIELD(a, u8 **, 0xC0), s32 *, 0x40), a + 0x2C, 0xA00, -0x7FDC);
    func_80074590(0xC, 0, 0);
    M2C_FIELD(a, s16 *, 0x32) -= 0x96;
    func_80027144(M2C_FIELD(M2C_FIELD(a, u8 **, 0xC0), s32 *, 0x40), a + 0x2C, 0xA00, 0x2C);
    func_80074590(0xC, 0, 0);
    if (func_80040B48(0x7F) >= 0) {
        D_800BF870.pad1[0x15C] |= 2;
        if (++D_800BF870.pad1[0x1C0] >= 10) {
            func_8004ED94(0x6E, 0x41);
        }
    }
    a[4] = 3;
}

void func_8011CA98(u8 *a)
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

    temp_v0 = (u16) M2C_FIELD(M2C_FIELD(arg0, void **, 0xC0), u16 *, 0x38) >> 5;
    M2C_FIELD(arg0, s16 *, 0x80) = (s16) temp_v0;
    M2C_FIELD(arg0, s16 *, 0x82) = (s16) (temp_v0 * 2);
    temp_v0_2 = (s32) (M2C_FIELD(M2C_FIELD(arg0, void **, 0xC0), u16 *, 0x3A) * 0x113) >> 0xC;
    M2C_FIELD(arg0, s16 *, 0x84) = (s16) temp_v0_2;
    M2C_FIELD(arg0, s16 *, 0x86) = (s16) (temp_v0_2 * 2);
}

extern u8 D_800BFA3A;
extern s32 D_800BF860;
void func_8011CD00(u8 *a)
{
    u8 *g;
    u8 *p;

    func_8007778C(a);
    switch (a[5]) {
    case 0:
        g = (u8 *)&D_800BF870;
        if (g[0x6F] == 0xFF) {
            if (g[0x6E] != 0xFF) {
                func_80051B04(*(u8 **)(a + 0xC0), 0xC, 0x2C);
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
            func_80074590(0x1A, 0x1B, 0);
            D_800BF860 = 0;
            func_80051B04(*(u8 **)(a + 0xC0), 0xC, 0x2C);
            a[5]++;
        }
        break;
    case 2:
        p = D_800BF808;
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
        } else if (!(D_1F80017C_0fe7 & 7)) {
            func_80074590(0x1A, 0xE, -0x1E);
        }
        break;
    case 10:
        if (D_800BF870.pad1[0x6D] == 0xFF) {
            func_80051B04(*(u8 **)(a + 0xC0), 0xC, 0x2F);
            a[5]++;
        }
        break;
    }
}

extern u8 D_800BFA46;
extern u8 *D_800BF860_c64f;
static inline s32 Chk_cea4(u8 *a, s32 off, s32 i, s32 id)
{
    if ((D_800BFA46 >> i) & 1) {
        func_80051B04(P(a, off), 0xC, id);
        return 1;
    }
    return 0;
}
void func_8011CEA4(u8 *a) {
    s32 n;
    u8 *q;
    u8 *p;
    u8 *g;

    func_800779D0(a, 0x15E, 0x3C, 0x14);
    switch (a[5]) {
    case 0:
        g = (u8 *)&D_800BF870;
        if (g[0x1D6] & 0x10) {
            break;
        }
        if (*(volatile u8 *)(g + 0x1D6) & 1) {
            func_80051B04(P(a, 0xD0), 0xC, 0x34);
            n = 1;
        } else {
            n = 0;
        }
        n += Chk_cea4(a, 0xCC, 1, 0x33);
        n += Chk_cea4(a, 0xC8, 2, 0x32);
        n += Chk_cea4(a, 0xC4, 3, 0x31);
        D_800BF870.pad1[0x1D5] |= 0x10;
        if (n == 4) {
            D_800BF860_c64f = 0;
            a[5]++;
        }
        break;
    case 1:
        q = D_800BF808;
        if (W_d1fb(q, 0x58) != 0) {
            W_d1fb(a, 0x10) = W_d1fb(q, 0x58);
            W_d1fb(q, 0x58) = 0;
            H(a, 0x60) = 0;
            a[5]++;
        }
        break;
    case 2:
        p = P(a, 0x10);
        H(P(a, 0xD8), 8) = (0xA00 - (UH(P(p, 0x38), 2) << 9)) & 0xFFF;
        H(P(a, 0xD4), 8) = H(P(a, 0xD8), 8) >> 1;
        if (D_800BFA46 & 0x20) {
            H(P(a, 0xD8), 8) = 0;
            a[5] = 10;
            break;
        }
        if (H(a, 0x60) == 0 && UH(P(p, 0x38), 2) >= 2) {
            H(a, 0x60) = 1;
        }
        if (!(D_1F80017C_0fe7 & 7) && H(a, 0x60) != 0) {
            func_80074590(0x1A, 0xE, -0x1E);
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
        if (D_800ED098 < a[8]) {
            a[4] = 3;
            break;
        }
        a[9] = a[8];
        a[4]++;
        a[0xD] = 0;
        a[0xB] = 0;
        d = D_8014531C[a[3]];
        for (i = 0; i < a[8]; i++) {
            PT_e2d4(a, i) = func_8007AAE8();
            H(PT_e2d4(a, i), 6) = *d++;
            H(PT_e2d4(a, i), 0) = *d++;
            H(PT_e2d4(a, i), 2) = *d++;
            H(PT_e2d4(a, i), 4) = *d++;
            H(PT_e2d4(a, i), 8) = 0;
            H(PT_e2d4(a, i), 0xA) = 0;
            H(PT_e2d4(a, i), 0xC) = 0;
            func_80051B04(PT_e2d4(a, i), 0xC, *d++);
        }
        if (a[3] == 1) {
            g = (u8 *)&D_800BF870;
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
            func_800517F8(a);
        }
        break;
    case 2:
        break;
    case 3:
        func_8007A624(a);
        break;
    }
}

extern void func_80051B04();
s32 func_8011D3A0(u8 *a, s32 i)
{
    if ((D_800BFA46 >> i) & 1) {
        switch (i) {
        case 0:
            func_80051B04(*(u8 **)(a + 0xD0), 0xC, 0x34);
            break;
        case 1:
            func_80051B04(*(u8 **)(a + 0xCC), 0xC, 0x33);
            break;
        case 2:
            func_80051B04(*(u8 **)(a + 0xC8), 0xC, 0x32);
            break;
        case 3:
            func_80051B04(*(u8 **)(a + 0xC4), 0xC, 0x31);
            break;
        }
        return 1;
    }
    return 0;
}

s32 func_8011D458(u8 *a)
{
    u8 *p = D_800E7E80;
    u8 *e;
    u8 *e0;
    u8 *e2;
    u8 *e4;

    switch (a[6]) {
    case 0:
        if (a[0x29] != 0 && p[0x17B] == 0) {
            if (p[0x29] != 0) {
                a[6]++;
                func_800732C0(a);
                if (D_1F800137 == 0) {
                    D_1F800137 = 2;
                }
            } else if (p[0x181] != 0) {
                a[0] = 2;
                a[6]++;
                if (a[0xBF] != 0) {
                    func_80074590(0x17, 0, 0xF);
                }
                func_80054198(p);
                e0 = D_800BF808;
                e0[0x10] = 1;
                e0[0xF] = a[3];
                if (D_1F800137 == 0) {
                    D_1F800137 = 2;
                }
            }
        }
        break;
    case 1:
        if (func_80072E60(a) != 0 && D_800BF816 != 0) {
            a[6]++;
            func_80072EFC(a);
        }
        break;
    case 2:
        e2 = D_800BF808;
        if (e2[0x10] == 2 && e2[7] == 0) {
            a[0] = 1;
            a[6]++;
            a[0x5F] = 1 - a[0x5F];
            H(a, 0x84) += 0x320;
            H(a, 0x86) += 0x320;
        }
        break;
    case 3:
        if (a[0x29] != 0 && p[0x17B] == 0) {
            if (p[0x29] != 0) {
                if (D_800BF80F == 0) {
                    a[6]++;
                    func_80073300(a);
                    if (D_1F800137 == 0) {
                        D_1F800137 = 2;
                    }
                }
            } else if (p[0x181] != 0) {
                e = D_800BF808;
                if (e[7] == 0) {
                    a[0] = 2;
                    a[6]++;
                    if (a[0xBF] != 0) {
                        func_80074590(0x17, 0, 0xF);
                    }
                    func_80054198(p);
                    e[0x10] = 3;
                    if (D_1F800137 == 0) {
                        D_1F800137 = 2;
                    }
                }
            }
        }
        break;
    case 4:
        e4 = D_800BF808;
        if (e4[0x10] == 4 && e4[7] == 0) {
            a[6]++;
            e4[0x10] = 0;
        }
        break;
    case 5:
        if (func_80072F14(a) != 0) {
            a[0] = 1;
            a[6] = 0;
            a[0x5F] = 1 - a[0x5F];
            H(a, 0x84) -= 0x320;
            H(a, 0x86) -= 0x320;
            return 1;
        }
        break;
    }
    return 0;
}

s32 f_RunWaterTempleMaskedInteriorTransition(u8 *a)
{
    u8 *p = D_800E7E80;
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
            func_80054198(p);
            h = D_800BF808;
            sp = &D_1F800137;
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
            if (*(volatile u8 *)&D_800BF816 == 0) {
                return 0;
            }
            a[6]++;
        } else {
            if (D_800BF816 == 0) {
                return 0;
            }
            a[6]++;
        }
        break;
    case 2:
        g = D_800BF808;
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
            q = D_800BF808;
            if (q[7] != 0) {
                return 0;
            }
            a[0] = 2;
            a[6]++;
            func_80054198(p);
            q[0x10] = 3;
            if (D_1F800137 == 0) {
                D_1F800137 = 2;
            }
            *(s32 *)(q + 0x48) = 1;
            *(s16 *)(a + 0x68) = 1;
        }
        break;
    common:
        c = D_800BF808;
        if (*(s32 *)(c + 0x48) == 0) {
            return 0;
        }
        a[6]++;
        *(s32 *)(c + 0x48) = 0;
        break;
    case 4:
        g = D_800BF808;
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

s32 f_RunWaterTempleAnimatedInteriorDoorTransition(u8 *a)
{
    u8 *p = D_800E7E80;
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
            D_1F800137 = 2;
            h = D_800BF808;
            one = 1;
            m = a[0x5F];
            h[0x10] = 5;
            h[0x17] = (one - m) * 16;
            h[0xF] = a[3];
            func_800732C0(a);
            *(s32 *)(h + 0x48) = one;
            a[0x29] = *(s16 *)(a + 0x68) = one;
        }
        break;
    case 1:
        if (*(s16 *)(a + 0x68) != 0) {
            if (func_80072E60(a) != 0 && D_800BF816 != 0) {
                a[6]++;
                func_80072EFC(a);
            }
        } else if (D_800BF816 != 0) {
            *(s16 *)(a + 0x50) = 0x400;
            a[6]++;
            func_80072EFC(a);
        }
        break;
    case 2:
        g = D_800BF808;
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
            q = D_800BF808;
            if (q[7] != 0) {
                return 0;
            }
            a[6]++;
            func_80073300(a);
            if (D_1F800137 == 0) {
                D_1F800137 = 2;
            }
            *(s32 *)(q + 0x48) = 1;
            *(s16 *)(a + 0x68) = 1;
        }
        break;
    common:
        c = D_800BF808;
        if (*(s32 *)(c + 0x48) == 0) {
            return 0;
        }
        a[6]++;
        *(s32 *)(c + 0x48) = 0;
        break;
    case 4:
        g = D_800BF808;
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
            if (func_80072F14(a) != 0) {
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
        while (func_80072F14(a) == 0) {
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

extern s32 func_8009A450();
void f_RunRoundCogBarrierBreakEffect(u8 *a) {
    u8 *p;
    u8 *q;
    s32 r;
    switch (a[5]) {
    case 0:
        if (D_800BFA3A >= 5) {
            a[5] = 1;
            H(a, 0x42) = 0x10;
        }
        break;
    case 1:
        if (--H(a, 0x42) == -1) {
            a[5]++;
        }
        H(P(a, 0xC0), 2) = (D_1F80017C_0fe7 & 1) * 6;
        r = ((func_8009A450() & 3) - 2) * 6;
        q = P(a, 0xC0);
        H(q, 4) = r;
        H(q, 0) = r;
        break;
    case 2:
        p = a + 0x2C;
        func_80027144(W_d1fb(P(a, 0xC0), 0x40), p, 0xA00, 8);
        func_80074590(0xC, 0, 0);
        func_80027144(W_d1fb(P(a, 0xC0), 0x40), p, 0x800, 0x18);
        func_80074590(0xC, 0, 0);
        W_d1fb(P(a, 0xC0), 0x40) = 0;
        a[0xBF] = 0;
        a[5]++;
        break;
    }
}

void f_RunWaterTempleCryingDoorTransition(u8 *a) {
    u8 *e = D_800E7E80;
    switch (a[5]) {
    case 0:
        if (e[0x2A] != a[0x2A]) break;
        if (e[5] != 0) break;
        a[5]++;
        D_1F800137 = 2;
        func_80040B48(0x57);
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
        D_800BF81F_4c28 = (1 - a[0x5F]) << 4;
        func_8004ED94(0x50, 0x41);
        func_80074590(0x91, 0, 0);
    case 4:
        if (func_80073328(a) != 0) {
            a[5] = 7;
        }
        break;
    case 2:
    case 5:
        if (D_800BF80E == 0) break;
        a[5]++;
        break;
    case 6:
        if (D_800BF873 == 0) {
            func_8004ED94(0x51, 0x41);
            func_80074590(0x19, 0, 0);
        }
        a[5]++;
        e[4] = 4;
        e[5] = 0x24;
        e[6] = 0;
        {
        u8 t = a[0x5F];
        D_1F800137 = 0;
        D_800BF81F_4c28 = t << 4;
        }
        break;
    case 7:
        if (e[0x2A] != a[0x2A]) {
            a[5] = 0;
        }
        break;
    }
}

void f_RunWaterTempleMode6InteriorTransition(u8 *a)
{
    u8 *p = D_800E7E80;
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
            func_80054198(p);
            h = D_800BF808;
            sp = &D_1F800137;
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
        if (D_800BF816 != 0) {
            a[6]++;
        }
        break;
    case 2:
        g = D_800BF808;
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
            u8 *h = D_800BF808;
            if (h[7] == 0) {
                a[0] = 2;
                a[6]++;
                func_80054198(p);
                h[0x10] = 3;
                if (D_1F800137 == 0) {
                    D_1F800137 = 2;
                }
            }
        }
        break;
    case 4:
        g = D_800BF808;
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
extern s8 D_800BF81F;
#define U(p,o) (*(u16 *)((u8 *)(p) + (o)))
void f_RunWaterTempleDustEntranceTransition(u8 *a) {
    V175 v;
    u8 *e = D_800E7E80;
    u8 *g = D_800BF808;
    if (g[0xE] != 0 && g[0xF] == a[3]) {
        U(a,0x36) = U(a,0x8C) - 0x48;
    } else {
        U(a,0x36) = U(a,0x8C);
    }
    switch (a[5]) {
    case 0:
        if (e[0x2A] != a[0x2A]) break;
        if (e[5] != 0) break;
        a[5] = 1;
        D_1F800137 = 2;
        v.a = U(e,0x2E);
        if (e[0x174] & 4) {
            v.b = U(e,0x32) - 0x50;
        } else {
            v.b = U(e,0x32) - 0x8C;
        }
        v.c = U(e,0x36);
        func_8003116C(8, &v, -0x1E);
        v.b = U(e,0x32);
        v.a = U(e,0x2E) - 0x3C;
        func_8003116C(8, &v, -0x1E);
        v.a = U(e,0x2E) + 0x3C;
        func_8003116C(8, &v, -0x1E);
        break;
    case 1:
        a[5] = 2;
        a[0x29] = 1;
        D_800BF81F = (1 - a[0x5F]) << 4;
    case 2:
        if (func_80073328(a) != 0) {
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

extern u8 D_800E7FC7;
#define H_d43e(o) (*(s16 *)(a + (o)))
static inline s32 DoorReject_e608(u8 *a)
{
    switch (a[6]) {
    case 0:
        a[6]++;
        D_1F800137 = 0;
        func_8004ED94(0x2B, 0x41);
        func_80074590(0x19, 0, 0xF);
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
void f_RunWaterTemplePurificationWarpDoor(u8 *a)
{
    u8 *t = D_800E7E80;
    u8 *g;
    s8 *q;
    s32 v;

    switch (a[5]) {
    case 0:
        if (D_800BF870.pad1[0] == 0x14) {
            a[0] = 2;
            H_d43e(0x50) = 0x400;
            a[5]++;
            func_80072EFC(a);
            H_d43e(0x42) = 8;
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
            D_800BF870.pad1[0] = 0x12;
        }
        break;
    case 3:
        if (a[0x29] != 0 && t[0x29] != 0 && t[0x17B] == 0) {
            if (!(D_800BFE56 & 2)) {
                a[5]++;
            } else {
                q = (s8 *)D_800BF808;
                if (q[5] == 0 && ((u8 *)q)[0x31] == 0) {
                    a[5] = 5;
                    D_1F800137 = 2;
                    func_80054198(t);
                    a[0] = 2;
                    func_80074590(0x17, 0, 0xF);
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
        if (func_80072E60(a) != 0) {
            a[5]++;
            D_1F800236 = 1;
            g = D_800BF808;
            g[7] = 2;
            g[0x31] = 1;
            *(s16 *)(g + 0x32) = 0x11E;
        }
        break;
    }
}

extern u8 D_800E8008[];
extern u8 D_800BFA32;
extern s16 D_801003F8;
void f_RunPigNosePanelTowerOpeningSequence(u8 *a) {
    u8 *t = D_800E7E80;
    u8 *c = D_800E8008;

    switch (a[5]) {
    case 0:
        if (!(D_800BFA32 & 0x80)) break;
        a[0] = 2;
        a[5]++;
        func_8006E1C0(1);
        H(c,0x6E) = 0x100;
        H(c,0x70) = 0x400;
        H(c,0x6C) = D_801003F8 * 5;
        H(c,0x3A) = HU(a,0x2E);
        H(c,0x3E) = HU(a,0x32) - 0xC8;
        H(c,0x42) = HU(a,0x36);
        break;
    case 1:
        if (c[0x66] != 3) break;
        a[5]++;
        c[0x76] = 1;
        H(a,0x42) = 0x1E;
        H(a,0x7E) = 0;
        break;
    case 2:
        if (--H(a,0x42) == -1) {
            H(a,0x42) = 0x46;
            a[5]++;
            c[0x76] = 0;
        }
        goto tick;
    case 3:
        if (--H(a,0x42) == -1) {
            H(a,0x42) = 0x1E;
            a[5]++;
            H(t,0x2E) = 0x4340;
            H(t,0x32) = -0x230C;
            H(t,0x36) = 0x1100;
            t[0x2A] = 0xF;
            func_80054D14(t, 0xC4, 8);
        } else {
            *(*(u16 **)(a + 0xC0)) -= 9;
            *(*(u16 **)(a + 0xC4)) += 9;
        }
        H(c,0x6E) -= 8;
        H(c,0x3E) -= 0xA;
    tick:
        if (!(HU(a,0x7E) & 0xF)) func_80074590(0xD, -0x1D, -0x14);
        H(a,0x7E)++;
        break;
    case 4:
        if (--H(a,0x42) == -1) {
            H(a,0x42) = 0x10;
            a[5]++;
            c[0x64] = 2;
            H(c,0x6E) = 0x100;
            H(c,0x70) = 0x400;
            func_8006CBA8(t + 0x2C);
        }
        break;
    case 5:
        if (--H(a,0x42) == -1) {
            a[5]++;
            func_8006E1E4();
            func_80054D14(t, 2, 4);
        }
        break;
    case 6:
        if (c[0x66] != 3) break;
        a[5]++;
        D_1F800190 = 0;
        t[5] = 0;
        t[6] = 0;
        t[7] = 0;
        break;
    case 7:
        D_1F800190 = 0x80;
        break;
    }
}

extern void func_80054198(e);
void f_RunWaterTempleMode12WarpTrigger(u8 *a) {
    u8 *e = D_800E7E80;
    u8 *g;

    switch (a[5]) {
    case 0:
        a[5] = 1;
        a[0] = 2;
    case 1:
        if (D_800BF80F == 0) {
            a[0] = 1;
            a[5]++;
        }
        break;
    case 2:
        if (a[0x29] != 0 && e[0x29] != 0 && e[0x17B] == 0) {
            g = D_800BF808;
            if (*(s8 *)(g + 5) == 0 && g[0x31] == 0) {
                a[5] = 3;
                if (D_1F800137 == 0) {
                    D_1F800137 = 2;
                }
                func_80054198(e);
                a[0] = 2;
                D_1F800236 = 1;
                g[7] = 2;
                g[0x31] = 1;
                *(s16 *)(g + 0x32) = 0x1300;
            }
        }
        break;
    }
}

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
    ang2 = SH(0x56) + 0x400;
    for (; j < 4; j++) {
        for (i = 0; i < 2; i++) {
            r = (func_8009A450() & 0x3F) + 0xC8;
            if (i != 0) {
                r = -r;
            }
            dx = (func_80083F50(SH(0x56)) * r) >> 12;
            dz = (-func_80083E80(SH(0x56)) * r) >> 12;
            h = func_8009A450() & 0x1FF;
            v[1] = UH_1ff1(0x2E) + dx;
            v[5] = UH_1ff1(0x36) + dz;
            if (mode == 0) {
                v[3] = UH_1ff1(0x32) - h;
            } else {
                t = (func_80083F50(ang2) * h) >> 12;
                {
                    s32 u = (-func_80083E80(ang2) * h) >> 12;
                    v[1] -= t;
                    v[5] -= u;
                }
                v[3] = UH_1ff1(0x32) - (h >> 4);
            }
            if (i != 0) {
                r = -0xA;
            } else {
                r = -0x1E;
            }
            func_800312D4(0, v, r);
        }
    }
}

extern u8 D_800BFA44;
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
        if (!(D_1F80017C_0fe7 & 7)) {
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
        if (!(D_1F80017C_0fe7 & 3)) {
            f_SpawnWaterTempleRaftDebrisEffects(a, 1);
            if (--*(s16 *)(a + 0x40) <= 0) {
                D_800BF870.pad1[0x1D3] |= 0x40;
                a[5]++;
            }
        }
        break;
    case 4:
        if (D_1F800137 == 0) {
            *(s32 *)(*(u8 **)(a + 0xC0) + 0x40) = 0;
            a[0x5E] = 1;
            a[5] = 0;
            a[2] = 0x18;
            a[8] = 0;
        }
        break;
    }
}

void f_RunWaterTempleRaftTravelWarp(u8 *a) {
    u8 *e = D_800E7E80;
    u8 *g;

    switch (a[5]) {
    case 0:
        a[5] = 1;
        a[0] = 2;
    case 1:
        if (D_800BF80F == 0) {
            a[0] = 1;
            a[5]++;
        }
        break;
    case 2:
        if (a[0x29] != 0 && e[0x29] != 0 && e[0x17B] == 0) {
            g = D_800BF808;
            if (*(s8 *)(g + 5) == 0 && g[0x31] == 0) {
                a[5] = 3;
                func_80054198(e);
                D_1F800137 = 2;
                a[0] = 2;
                D_1F800236 = 1;
                g[7] = 2;
                g[0x31] = 1;
                *(s16 *)(g + 0x32) = 0xA;
                {
                    u8 *h = (u8 *)&D_800BF870;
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
extern u8 D_800E7FF4;
extern u8 D_801453F8[];
void func_80122544();
void f_UpdateWaterTempleEntranceAndDoorActor(u8 *a) {
    u8 k;

    switch (a[4]) {
    case 0:
        if (a[3] == 2) {
            H(a, 0x66) = 0;
        } else if (a[3] == 0x66) {
            a[3] = 2;
            H(a, 0x66) = 0x63;
        }
        if (func_80051B70(a, 0xC, D_80145328[a[3]]) != 0) {
            break;
        }
        a[4]++;
        a[0x28] |= 0x80;
        k = D_80145338[a[3]];
        if (k != 0) {
            a[0x2A] = k;
            if (D_80145348[a[3]].x != 0) {
                H(a, 0x60) = (u16)D_80145348[a[3]].x - U(a, 0x2E);
            } else {
                H(a, 0x60) = D_80145348[a[3]].x;
            }
            if (D_80145348[a[3]].z != 0) {
                H(a, 0x64) = (u16)D_80145348[a[3]].z - U(a, 0x36);
            } else {
                H(a, 0x64) = D_80145348[a[3]].z;
            }
            H(a, 0x62) = D_80145348[a[3]].y;
            a[0x5F] = D_80145348[a[3]].b6;
            H(a, 0x82) = D_80145348[a[3]].w;
            H(a, 0x80) = H(a, 0x82) / 2;
            {
                u16 hh = D_80145348[a[3]].h;
                a[0] = 1;
                H(a, 0x86) = hh;
            }
            H(a, 0x84) = H(a, 0x86) / 2;
        }
        H(a, 0x50) = 0;
        a[0xBF] = 1;
        H(a, 0x5A) = U(a, 0x56);
        switch (a[3]) {
        case 0:
        case 1:
            a[0x46] = 1;
            H(a, 0x88) = U(a, 0x2E);
            H(a, 0x8C) = U(a, 0x36);
            break;
        case 2:
            a[0x46] = 1;
            H(a, 0x68) = 0;
            if (H(a, 0x66) == 0x63) {
                H(a, 0x62) = -0xC0;
                a[0x2A] = 9;
                H(a, 0x60) = 0x2C77 - U(a, 0x2E);
                a[0x5F] = 0;
                H(a, 0x64) = 0x166D - U(a, 0x36);
                func_80051B04(P(a, 0xC0), 0xC, 0x19);
            } else if (D_800BFA3A >= 5) {
                W_d1fb(P(a, 0xC0), 0x40) = 0;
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
            if (D_800BF873 != 0) {
                func_80051B04(P(a, 0xC0), 0xC, 0x71);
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
                u8 *g = D_800BF808;
                if (g[0xE] != 0 && g[0xF] == a[3]) {
                    a[4] = 1;
                    a[5] = 0;
                    a[6] = 2;
                    func_80072EFC(a);
                }
            }
            H(a, 0x88) = U(a, 0x2E);
            H(a, 0x8C) = U(a, 0x36);
            break;
        case 8:
            a[0x46] = 1;
            a[0xBF] = 0;
            a[8] = 0;
            {
                u8 *g = D_800BF808;
                if (g[0xE] != 0 && g[0xF] == a[3]) {
                    a[4] = 1;
                    a[5] = 2;
                    a[6] = 2;
                    func_80072EFC(a);
                }
            }
            H(a, 0x8C) = U(a, 0x36);
            break;
        case 9:
            a[0x46] = 1;
            a[0xBF] = 0;
            a[8] = 0;
            if (D_800BF8E2 != 0xFF) {
                a[0] = 2;
                a[0x5E] = 0;
            } else {
                a[0x5E] = 1;
                {
                    u8 *g = D_800BF808;
                    if (g[0xE] != 0 && g[0xF] == a[3]) {
                        a[4] = 1;
                        a[5] = 0;
                        a[6] = 2;
                        func_80072EFC(a);
                        }
                    }
            }
            break;
        case 10:
            a[0x46] = 1;
            a[0xBF] = 1;
            if (D_800BF873 != 0) {
                func_80051B04(P(a, 0xC0), 0xC, 0x70);
            }
            break;
        case 11:
            if (D_800ED098 < 2) {
                a[4] = 3;
                break;
            }
            func_80051B70(a, 0xC, 0x3C);
            f_AppendWaterTempleActorModelPart(a, D_801453F8, 4, 0xC, 0x3D);
            H(a, 0x54) = 0;
            H(a, 0x56) = 0;
            H(a, 0x58) = 0;
            if (D_800BFA32 & 0x80) {
                a[5] = 0x63;
                a[0] = 2;
                U(P(a, 0xC0), 0) -= 0x276;
                U(P(a, 0xC4), 0) += 0x276;
            }
            a[0xD] |= 4;
            P(a, 0xC0)[0x3F] = 0x28;
            P(a, 0xC4)[0x3F] = 0x28;
            {
                u8 *o = func_80072DDC(P(a, 0xC0), 1, 4, 0x4F);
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
            P(a, 0xC0)[0x3F] = 0x10;
            H(a, 0x56) = 0x127;
            H(a, 0x80) = 0x30;
            H(a, 0x82) = 0x60;
            H(a, 0x84) = 0x240;
            H(a, 0x86) = 0x240;
            break;
        }
        break;
    case 1:
        {
            u8 *g = D_800BF808;
            if (g[0xE] != 0) {
                if (g[0xF] == a[3]) {
                    func_80077EBC(a);
                }
            } else {
                func_8007778C(a);
            }
        }
        switch (a[3]) {
        case 0:
            {
                u8 *g = D_800BF808;
                if (g[0xE] != 0 && g[0xF] == a[3]) {
                    H(a, 0x2E) = U(a, 0x88) + 0x163;
                    H(a, 0x36) = U(a, 0x8C) + 0xB2;
                } else {
                    H(a, 0x2E) = U(a, 0x88);
                    H(a, 0x36) = U(a, 0x8C);
                }
            }
            func_80073328(a);
            break;
        case 1:
            {
                u8 *g = D_800BF808;
                if (g[0xE] != 0 && g[0xF] == a[3]) {
                    H(a, 0x2E) = U(a, 0x88) - 0x54;
                    H(a, 0x36) = U(a, 0x8C) + 0xAB;
                } else {
                    H(a, 0x2E) = U(a, 0x88);
                    H(a, 0x36) = U(a, 0x8C);
                }
            }
            func_80073328(a);
            func_800735F4(a, 0x7D);
            break;
        case 2:
            if (H(a, 0x66) == 0) {
                f_RunRoundCogBarrierBreakEffect(a);
                f_RunWaterTempleMaskedInteriorTransition(a);
            } else {
                f_RunWaterTempleAnimatedInteriorDoorTransition(a);
            }
            func_800735F4(a, 0x7E);
            break;
        case 3:
            {
                u8 *t = D_800E7E80;
                switch (a[5]) {
                case 0:
                    if (t[0x2A] == a[0x2A] && t[5] == 0) {
                        a[5] = 1;
                        D_1F800137 = 2;
                    }
                    break;
                case 1:
                    a[5] = 2;
                    D_800BF81F_4c28 = (1 - a[0x5F]) << 4;
                    a[0x29] = 1;
                case 2:
                    if (func_80073328(a) != 0) {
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
            if (D_800E7FF4 & 4) {
                func_80073328(a);
            }
            func_800735F4(a, 0x67);
            break;
        case 6:
            f_RunWaterTempleMode6InteriorTransition(a);
            break;
        case 7:
            {
                u8 *g = D_800BF808;
                s32 z;
                if (g[0xE] != 0 && g[0xF] == a[3]) {
                    z = U(a, 0x8C) + 0x100;
                } else {
                    z = U(a, 0x8C);
                }
                H(a, 0x36) = z;
            }
            if (D_800E7FF4 & 4) {
                func_80073328(a);
            }
            func_800735F4(a, 0x84);
            break;
        case 8:
            f_RunWaterTempleDustEntranceTransition(a);
            break;
        case 9:
            switch (a[0x5E]) {
            case 0:
                {
                    u8 *gs = (u8 *)&D_800BF870;
                    if (gs[0x72] == 0xFF && gs[3] == 0) {
                        a[0] = 1;
                        a[0x5E] = 1;
                    }
                }
                break;
            case 1:
                {
                    u8 *g = D_800BF808;
                    if (g[0xE] != 0 && g[0xF] == a[3]) {
                        H(a, 0x2E) = 0x3312;
                        H(a, 0x36) = 0x1CA4;
                    } else {
                        H(a, 0x2E) = 0x31E0;
                        H(a, 0x36) = 0x1A36;
                    }
                }
                func_80073328(a);
                func_800735F4(a, 0x82);
                break;
            }
            break;
        case 10:
            f_RunWaterTemplePurificationWarpDoor(a);
            break;
        case 11:
            if (a[1] == 0 && (D_1F800207 == 6 || D_1F800207 == 0xC)) {
                a[1] = 1;
                func_80077EBC(a);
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
            func_80077EBC(a);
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

void func_8011FC88(u8 *p)
{
    u8 *s = D_800BF808;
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
    func_80073328(p);
}

void func_8011FCF4(u8 *a)
{
    u8 *g = D_800BF808;

    if (g[0xE] != 0 && g[0xF] == a[3]) {
        *(s16 *)(a + 0x2E) = *(s16 *)(a + 0x88) - 0x54;
        *(s16 *)(a + 0x36) = *(s16 *)(a + 0x8C) + 0xAB;
    } else {
        *(s16 *)(a + 0x2E) = *(s16 *)(a + 0x88);
        *(s16 *)(a + 0x36) = *(s16 *)(a + 0x8C);
    }
    func_80073328(a);
    func_800735F4(a, 0x7D);
}

void func_8011FD74(void *arg0) {
    if (M2C_FIELD(arg0, s16 *, 0x66) == 0) {
        ((void (*)())f_RunRoundCogBarrierBreakEffect)();
        f_RunWaterTempleMaskedInteriorTransition(arg0);
    } else {
        f_RunWaterTempleAnimatedInteriorDoorTransition(arg0);
    }
    func_800735F4(arg0, 0x7E);
}

extern u8 D_800E7E80[];
void func_8011FDD0(u8 *a) {
    u8 *e = D_800E7E80;
    s32 k = a[5];

    switch (k) {
    case 0:
        if (e[0x2A] == a[0x2A] && e[5] == 0) {
            a[5] = 1;
            D_1F800137 = 2;
        }
        break;
    case 1:
        a[5] = 2;
        D_800BF81F = (k - a[0x5F]) * 16;
        a[0x29] = k;
    case 2:
        if (func_80073328(a, e) != 0) {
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
    if (D_800E7FF4 & 4) {
        func_80073328();
    }
    func_800735F4(arg0, 0x67);
}

void func_8011FF10(u8 *a)
{
    u8 *g = D_800BF808;

    if (g[0xE] != 0 && g[0xF] == a[3]) {
        *(s16 *)(a + 0x36) = *(s16 *)(a + 0x8C) + 0x100;
    } else {
        *(s16 *)(a + 0x36) = *(s16 *)(a + 0x8C);
    }
    if (D_800E7FF4 & 4) {
        func_80073328(a);
    }
    func_800735F4(a, 0x84);
}

void func_8011FF9C(u8 *a) {
    u8 *g;
    u8 *g2;
    switch (a[0x5E]) {
    case 0:
        g = (u8 *)&D_800BF870;
        if (g[0x72] == 0xFF && g[3] == 0) {
            a[0] = 1;
            a[0x5E] = 1;
        }
        break;
    case 1:
        g2 = D_800BF808;
        if (g2[0xE] != 0 && g2[0xF] == a[3]) {
            H(a, 0x2E) = 0x3312;
            H(a, 0x36) = 0x1CA4;
        } else {
            H(a, 0x2E) = 0x31E0;
            H(a, 0x36) = 0x1A36;
        }
        func_80073328(a);
        func_800735F4(a, 0x82);
        break;
    }
}

void func_80122544();
void func_80120068(void *a0)
{
    u8 *r = func_80072DDC(a0, 1, 4, 0x4F);

    if (r) {
        *(void **)(r + 0x1C) = func_80122544;
        r[3] = 2;
    }
}

/* func_80120068, inlined */
static inline void func_80120068_inl(void *a0)
{
    u8 *r = func_80072DDC(a0, 1, 4, 0x4F);

    if (r) {
        *(void **)(r + 0x1C) = func_80122544;
        r[3] = 2;
    }
}
void func_801200AC(u8 *a)
{
    if (D_800ED098 < 2) {
        a[4] = 3;
        return;
    }
    func_80051B70(a, 0xC, 0x3C);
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

    temp_v1 = M2C_FIELD(arg0, u8 *, 0x5E);
    switch (temp_v1) {                              /* irregular */
    case 0:
        f_RunWaterTempleRaftDeploymentSequence(arg0);
        break;
    case 1:
        f_RunWaterTempleRaftTravelWarp(arg0);
        break;
    }
    M2C_FIELD(arg0, s8 *, 1) = 1;
    func_80077EBC(arg0);
}

extern PartPose D_80145400[3];
extern PartPose D_80145418[3];
void func_8012022C(PosedActor *a, s32 b, s32 c) {
    s32 i;

    for (i = 0; i < 3; i++) {
        if (b == 0) {
            func_80051B04(a->parts[i], c, i);
            a->parts[i][0] = D_80145400[i].x;
            a->parts[i][1] = D_80145400[i].y;
            a->parts[i][2] = D_80145400[i].z;
        } else {
            func_80051B04(a->parts[i], c, i + 3);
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

extern u8 D_800ECF58[];
extern u8 D_800BF809;
extern u8 D_80145400_5c5f[];
void func_801205F8(u8 *a)
{
    s32 s = a[4];
    u8 *g;

    switch (s) {
    case 0:
        g = D_800ECF58;
        if (func_800519E0(a, 3, *(s32 *)(g + 0x7C), D_80145400_5c5f) == 0) {
            *(s32 *)(a + 0x3C) = *(s32 *)(g + 0x80);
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
                    func_8012022C(a, 1, 0x1F);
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
            func_80120338(a, 0x1F);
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
    func_80079374(r.x, 0x3C, 0, s, 0);
    func_80079374(0x80, (s16)(r.y + h + 4), 0, D_800A2854[4], 0);
    func_80079374(0x80, (s16)(r.y + h + 0x18), 0, D_800A2854[5], 0);
    func_80033AFC(0x4000, 0xBC, r.y + h + 0xC, 0);
    func_80033AFC(0x2000, 0xBC, r.y + h + 0x20, 0);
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
        H(a,0x42) = 4;
    case 1:
        s = H(a,0x42);
        if (s == 4) {
            if (D_800BFA4F & 1) {
                a[6]++;
                func_80040CDC(a, 0, D_80145430);
                a[0x70] = 1;
                if (D_1F800137 == 0) {
                    func_80042354(1, 3);
                }
            }
        } else if (s == 3) {
            if (D_800BFA4F & 2) {
                a[6]++;
                func_80040CDC(a, 0, D_80145448);
                a[0x70] = 1;
                if (D_1F800137 == 0) {
                    func_80042354(1, 3);
                }
            }
        } else if (s == 2) {
            if (D_800BFA4F & 4) {
                a[6]++;
                func_80040CDC(a, 0, D_80145460);
                a[0x70] = 1;
                if (D_1F800137 == 0) {
                    func_80042354(1, 3);
                }
            }
        } else if (s == 1) {
            if (D_800BFA4F & 8) {
                a[6] += 2;
                func_80040CDC(a, 0, D_80145478);
                a[0x70] = s;
                if (D_1F800137 == 0) {
                    func_80042354(1, 3);
                }
            }
        } else {
            a[6] = 0;
            return 1;
        }
        H(a,0x42)--;
        break;
    case 2:
        func_80041098(a);
        if (a[0x70] != 0xFF) return 0;
        a[6]--;
        break;
    case 3:
        func_80041098(a);
        if (a[0x70] != 0xFF) return 0;
        a[6] = 0;
        func_80042310();
        return 1;
    }
    return 0;
}

extern u8 D_8014005C[];
extern u8 D_800BF938;
extern u8 D_800BFA4E;
extern u8 D_800E807E_77d6;
extern u8 *D_800A29B4;
extern u8 D_1F800136;
extern u8 *D_1F800138_5432;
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
    func_80079374((s16)x, 0x50, 0, (s32)name, 0);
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
            if (func_80051B70(a, 0xC, 0x29) != 0) {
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
            if (D_800BF938 == 0xFF) {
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
                p = func_8003116C(0, a + 0x2C, -0x32);
                p[0x28] |= 0x80;
                func_80074590(0x32, -0xE, 0);
                *(s16 *)(a + 0x40) = 0xF;
                a[5]++;
                D_800E807E_77d6 = 1;
            }
            func_800517F8(a);
            a[1] = 1;
            func_80077EBC(a);
            break;
        case 3:
            if (--*(s16 *)(a + 0x40) == -1) {
                a[4] = 1;
                a[5] = 0;
                a[0] = 1;
                D_800BFA4E = 0x14;
                D_800E807E_77d6 = 0;
            }
            func_800517F8(a);
            a[1] = 1;
            func_80077EBC(a);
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
                st = (u8 *)&D_800BF870;
                if (st[0x1DE] < 0x28) {
                    st[0x1DE] = 0x28;
                }
            }
            break;
        case 1:
            draw_name(D_800A29B4);
            if (D_800E7E68 & 0x2000) {
                a[5]++;
                func_80074590(0x11, 0, 0);
            }
            break;
        case 2:
            func_80120848();
            if (D_800E7E68 & 0x4000) {
                a[5]++;
                D_1F800136 = 2;
                D_1F800138_5432[0x6B] = 10;
                *(s16 *)(D_1F800138_5432 + 0x50) = 0;
                D_800BFA4F = 0;
            } else if (D_800E7E68 & 0x2000) {
                a[5] += 2;
                func_80074BF8(1);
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
        func_800517F8(a);
        a[1] = 1;
        func_80077EBC(a);
        break;
    case 2:
        break;
    case 3:
        func_8007A624(a);
        break;
    }
}

void func_80140834(void);
void func_8014095C(void);
void func_80121040(void)
{
    switch (M2C_FIELD(D_1F800138_5432, u16 *, 0x50)) {
    case 0:
        func_80140834();
        break;
    case 1:
        func_8014095C();
        break;
    case 2:
        func_80074590(0x11, 0, 0);
        D_1F800138_5432[0x6B] = 0xB;
        M2C_FIELD(D_1F800138_5432, s16 *, 0x50) = 0;
        break;
    case 3:
        func_80074590(0x11, 0, 0);
        D_1F800138_5432[0x6B] = 2;
        M2C_FIELD(D_1F800138_5432, s16 *, 0x50) = 0;
        break;
    }
}

s32 func_80121110(void *arg0) {
    if (M2C_FIELD(arg0, u8 *, 0x452) == 0xFF) {
        D_800BF870.pad1[0x3B] = 1;
        D_800BF870.pad1[0x1DE] |= 1;
    }
    if (M2C_FIELD(arg0, u8 *, 0x4FA) == 0xFF) {
        D_800BF870.pad1[0x3C] = 1;
        D_800BF870.pad1[0x1DE] |= 2;
    }
    if (M2C_FIELD(arg0, u8 *, 0x449) == 0xFF) {
        D_800BF870.pad1[0x3D] = 1;
        D_800BF870.pad1[0x1DE] |= 4;
    }
    if (M2C_FIELD(arg0, u8 *, 0x44E) == 0xFF) {
        D_800BF870.pad1[0x3E] = 1;
        D_800BF870.pad1[0x1DE] |= 8;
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
            H(a, 0x40) = 0x1E;
        }
        break;
    case 1:
        if (--H(a, 0x40) == 0) {
            func_80051B04(W_d1fb(a, 0xC0), 0xC, 0x3A);
            H(a, 0x64) = 0;
            H(a, 0x60) = U(a, 0x32);
            H(a, 0x62) = U(a, 0x2E);
            a[6]++;
        }
        break;
    case 2:
        if (!(D_1F80017C_0fe7 & 7)) {
            func_80074590(0xC, -0x1E, 0);
            for (i = 0, y = -0x1AF0, zo = -0xC8, xo = -0x140; i < 10; i++, xo += 0x40) {
                switch ((H(a, 0x64) + i) & 3) {
                case 0:
                    v[1] = U(a, 0x2E) + xo;
                    v[3] = y;
                    v[5] = U(a, 0x36) - 0xC8;
                    func_8003116C(0, v, -0x14);
                    break;
                case 1:
                    v[1] = U(a, 0x2E) + xo;
                    v[3] = y;
                    v[5] = U(a, 0x36) + 0xC8;
                    func_8003116C(0, v, -0x14);
                    break;
                case 2:
                    if (i < 5) {
                        v[1] = U(a, 0x2E) - 0x140;
                        v[3] = y;
                        v[5] = U(a, 0x36) + zo;
                        func_8003116C(0, v, -0x14);
                    }
                    break;
                case 3:
                    if (i < 5) {
                        v[1] = U(a, 0x2E) + 0x140;
                        v[3] = y;
                        v[5] = U(a, 0x36) + zo;
                        func_8003116C(0, v, -0x14);
                    }
                    break;
                }
                zo += 0x40;
            }
            H(a, 0x64)++;
        }
        H(a, 0x60) -= 2;
        if (H(a, 0x60) < -0x1B00) {
            H(a, 0x60) = -0x1B00;
            a[6]++;
        }
        H(a, 0x32) = H(a, 0x60) - (4 - (func_8009A450() & 7));
        H(a, 0x2E) = H(a, 0x62) - (4 - (func_8009A450() & 7));
        func_800521F4(0, 0, 0x81, 2);
        func_800517F8(a);
        break;
    case 3:
        ((u8 *)W_d1fb(a, 0xC0))[0x3F] = 0x1E;
        D_800BFA35 = 2;
        a[0] = 1;
        a[6] = 0;
        H(a, 0x32) = U(a, 0x60);
        H(a, 0x2E) = U(a, 0x62);
        a[5]++;
        func_800517F8(a);
        break;
    }
}

extern u8 D_800BF841;
extern u16 D_801FE0E0;
extern s32 D_800ED014;
extern u32 D_800FB170[];
extern u8 D_1F80019B_e707;
void func_801214FC(u8 *a)
{
    u8 *p = D_800E7E80;
    u8 *g;
    s32 i;

    switch (a[4]) {
    case 0:
        H(a, 0x80) = 0x140;
        H(a, 0x82) = 0x280;
        H(a, 0x84) = 0x1A0;
        H(a, 0x86) = 0x1A0;
        a[4] = 1;
        if (D_800BFA35 == 0) {
            H(a, 0x32) = -0x1960;
            a[0] = 2;
            func_80051B70(a, 0xC, 0x39);
        } else {
            a[0] = 1;
            H(a, 0x32) = -0x1B00;
            func_80051B70(a, 0xC, 0x3A);
            a[5] = 1;
        }
        a[0xD] |= 4;
        ((u8 *)W_d1fb(a, 0xC0))[0x3F] = 0x3C;
        a[0x29] = 0;
        a[0x46] = 0;
        func_800517F8(a);
        break;
    case 1:
        if (D_1F800207 == 6) {
            func_8007703C(a);
        } else {
            func_8007778C(a);
        }
        switch (a[5]) {
        case 0:
            func_80121208(a);
            break;
        case 1:
            if (a[0x29] != 0) {
                a[5]++;
                ((u8 *)W_d1fb(a, 0xC0))[0x3F] = 0xF6;
                D_800BFA35 = 3;
                H(a, 0x40) = 0;
                if (a[0x29] & 1) {
                    p[0x147] = 1;
                } else {
                    p[0x147] = 0;
                }
                func_800551C4(p);
            }
            break;
        case 2:
            if (a[0x29] & 1) {
                if (H(a, 0x40) < 7) {
                    H(a, 0x40)++;
                    if (H(a, 0x40) >= 7) {
                        func_80074590(0x89, 0, 0);
                    }
                }
                H(p, 0x2E) -= 0xC;
                if (H(p, 0x2E) < H(a, 0x2E)) {
                    a[5]++;
                    func_80058304(p, 7);
                }
            } else {
                if (H(a, 0x40) < 7) {
                    H(a, 0x40)++;
                    if (H(a, 0x40) >= 7) {
                        func_80074590(0x8A, 0, 0);
                    }
                }
                H(p, 0x2E) += 0xC;
                if (H(a, 0x2E) < H(p, 0x2E)) {
                    if (p[0x174] & 4) {
                        a[5]++;
                    } else {
                        a[5] = 6;
                        a[6] = 0;
                        func_80058304(p, 6);
                    }
                }
            }
            break;
        case 3:
            if (a[0x29] & 1) {
                H(p, 0x2E) -= 0xC;
                if (H(p, 0x2E) < H(a, 0x2E) - H(a, 0x80) - H(p, 0x80) - 0x32) {
                    a[5]++;
                }
            } else {
                H(p, 0x2E) += 0xC;
                if (H(a, 0x2E) + H(a, 0x80) + H(p, 0x80) + 0x32 < H(p, 0x2E)) {
                    a[5]++;
                }
            }
            break;
        case 4:
            H(a, 0x40) = 0x14;
            func_80054D14(p, 2, 6);
            a[5]++;
            break;
        case 5:
            if (--H(a, 0x40) == 0) {
                if (a[0x46] != 0) {
                    D_1F800137 = 0;
                }
                D_800BFA35 = 2;
                a[5] = 1;
                a[0x46] = 0;
                a[0x29] = 0;
                ((u8 *)W_d1fb(a, 0xC0))[0x3F] = 0x1E;
            }
            break;
        case 6:
            if (H(a, 0x40) < 7) {
                H(a, 0x40)++;
                if (H(a, 0x40) >= 7) {
                    func_80074590(0x8A, 0, 0);
                }
            }
            switch (a[6]) {
            case 0:
                if (p[0x6E] != 0) {
                    func_8004BEC4();
                }
                g = (u8 *)&D_800BF870;
                g[0x5E5] = 0;
                if (!(U(p, 0x17E) & 0x2210)) {
                    D_800BF841 = 1;
                    func_8001CF2C();
                    p[1] = 0;
                    p[0x6F] = 0;
                    g[0x1F] = 0;
                    func_80067EF4(p);
                    a[6]++;
                } else {
                    a[5] = 3;
                }
                break;
            case 2:
                if (D_801FE0E0 != 0) {
                    func_8001CF2C();
                    break;
                }
            case 1:
                a[6]++;
                break;
            case 3:
                i = U(p, 0x17E) & 0xF;
                if (func_80044CD4(D_800ED014, D_800FB170[i * 2] >> 11, D_800FB170[i * 2 + 1] - D_800FB170[i * 2])) {
                    a[6]++;
                }
                break;
            case 4:
                if (D_1F80019B_e707 != 0) {
                    if (D_1F800137 != 1) {
                        func_80074F24(*(u8 *)&D_800BF870);
                    }
                    func_80057FD4(p);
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
        func_8007A624(a);
        break;
    }
}

extern u8 D_800BF80A;
extern u8 g_HolyPedestalCompleteEventScript[];
s32 f_RunHolyPedestalIceStatuePlacementSequence(u8 *a) {
    u8 *e = D_800E7E80;
    u8 *g;

    switch (a[6]) {
    case 0:
        if (D_800BF80A != 0) {
            return 0;
        }
        e[4] = 4;
        e[5] = 0x21;
        e[6] = 0;
        a[6]++;
        break;
    case 1:
        if (func_80041438(e, -0x400, 0x100) != 0) {
            H(a, 0x40) = 0x10;
            a[6]++;
        }
        break;
    case 2:
        if (--H(a, 0x40) != -1) {
            return 0;
        }
        a[6]++;
        g = (u8 *)&D_800BF870;
        g[0x1C0] |= 1;
        func_80040CDC(a, 0, g_HolyPedestalCompleteEventScript);
        a[0x70] = 1;
        break;
    case 3:
        func_80041098(a);
        if (a[0x70] != 0xFF) {
            return 0;
        }
        a[6] = 0;
        func_80042310();
        return 1;
    }
    return 0;
}

extern u8 D_800BF928;
extern s32 D_800BF850;
extern u8 D_8014549C[];
u8 *func_80072DDC();
void f_UpdateHolyPedestalActivationEffectActor();
static inline s32 wt_step0(u8 *a)
{
    u8 *e;

    switch (a[6]) {
    case 0:
        if (a[0x29] != 0) {
            e = D_800E7E80;
            a[6] = 1;
            func_80054198(e);
            *(s16 *)(e + 0x2E) = *(s16 *)(a + 0x2E);
            *(s16 *)(e + 0x36) = *(s16 *)(a + 0x36);
            D_800BF850 = 1;
            func_80042354(1, 2);
        }
        break;
    case 1:
        a[6] = 2;
        func_80040CDC(a, 0, D_8014549C);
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
void f_UpdateHolyPedestalActor(u8 *a)
{
    u8 *p;
    u8 *st;
    u8 *st2;

    switch (a[4]) {
    case 0:
        if (func_80051B70(a, 0xC, 0x3B) != 0) {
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
        p = func_80072DDC(0, 1, 2, 0xCE);
        if (p != NULL) {
            *(void **)(p + 0x1C) = f_UpdateHolyPedestalActivationEffectActor;
            *(s16 *)(p + 0x2E) = 0x445C;
            *(s16 *)(p + 0x32) = -0x1529;
            *(s16 *)(p + 0x36) = 0x1040;
        }
        if (D_800BF928 == 0xFF) {
            a[5] = 3;
            *(s16 *)(a + 0x32) = -0xEC0;
            D_800BF850 = 1;
            p = func_80072DDC(0, 1, 3, 0x10);
            if (p != NULL) {
                *(void **)(p + 0x1C) = f_UpdateWaterTempleQuestPropActor;
                p[3] = 0x11;
            }
        } else if (D_800BF928 != 0) {
            *(s16 *)(a + 0x32) = -0xF60;
            a[5] = 1;
        } else {
            *(s16 *)(a + 0x32) = -0xF60;
            a[5] = 0;
        }
        break;
    case 1:
        st = D_800BF808;
        if (st[2] != 0 && st[3] != 0x88) {
            func_8007778C(a);
            func_800517F8(a);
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
                        func_80074590(0x1A, -8, 0);
                    }
                }
                st2 = D_800BF808;
                *(s32 *)(st2 + 0x48) = 1;
                if (st2[2] != 0 && st2[3] == 0x88) {
                    func_80042354(1, 2);
                    a[5]++;
                    p = func_80072DDC(0, 1, 3, 0x10);
                    if (p != NULL) {
                        *(void **)(p + 0x1C) = f_UpdateWaterTempleQuestPropActor;
                        p[3] = 0x11;
                    }
                }
            } else if (wt_lower(a)) {
                D_800BF850 = 0;
            }
            break;
        case 2:
            if (f_RunHolyPedestalIceStatuePlacementSequence(a)) {
                a[5]++;
            }
            break;
        }
        if (func_8007778C(a) != 0) {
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

void f_UpdateHolyPedestalActivationEffectActor();
void f_SpawnHolyPedestalActivationEffectActor(void)
{
    u8 *r = func_80072DDC(0, 1, 2, 0xCE);

    if (r) {
        *(void **)(r + 0x1C) = f_UpdateHolyPedestalActivationEffectActor;
        *(s16 *)(r + 0x2E) = 0x445C;
        *(s16 *)(r + 0x32) = -0x1529;
        *(s16 *)(r + 0x36) = 0x1040;
    }
}

void f_UpdateWaterTempleQuestPropActor();
extern s16 D_801459AC[];
extern u8 *D_800BF844;
void f_SpawnHolyPedestalIceStatueActor(void)
{
    u8 *r = func_80072DDC(0, 1, 3, 0x10);

    if (r) {
        *(void **)(r + 0x1C) = f_UpdateWaterTempleQuestPropActor;
        r[3] = 0x11;
    }
}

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
        func_80074590(0x1A, -8, 0);
    }
    return 1;
}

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
        g = D_800E7E80;
        func_80054198(g);
        *(s16 *)(g + 0x2E) = *(u16 *)(p + 0x2E);
        *(s16 *)(g + 0x36) = *(u16 *)(p + 0x36);
        D_800BF850 = 1;
        func_80042354(1, 2);
        return 0;
    case 1:
        p[6] = 2;
        func_80040CDC(p, 0, D_8014549C);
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

extern u8 D_800BFAE9;
extern void func_80042354(s32, s32);
extern void func_80054D14(u8 *, s32, s32);
extern void func_80040B48(s32);
void func_801294B4(s16 a0);
extern void func_8004D604(s32, s32);
extern void func_8004ED94(s32, s32);
extern void func_80051B04(void *, s32, s32);
extern void func_80042310();
s32 f_InsertPigNosePanelIntoTempleTower(u8 *a)
{
    u8 *e = D_800E7E80;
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
            H(a, 0x40) = 0x2D;
            a[6]++;
            func_80042354(1, 2);
            e[4] = 4;
            e[5] = 0x21;
            e[6] = 0;
            e[0x61] = 0;
            func_80054D14(e, 0x72, 0);
            func_80040B48(0x3B);
            func_801294B4(a[3]);
            func_8004D604(0x35, 1);
            return 0;
        }
        H(a, 0x40) = 0x1E;
        func_8004ED94(0x72, 0x41);
        a[6] = 4;
        break;
    case 1:
        if (--H(a, 0x40) == -1) {
            H(a, 0x40) = 0x1E;
            a[6]++;
            func_80054D14(e, 0x73, 0);
        }
        break;
    case 2:
        if (--H(a, 0x40) == -1) {
            a[6]++;
            if (a[3] == 2) {
                func_80051B04(*(void **)(a + 0xC0), 0xC, 0x40);
            } else {
                func_80051B04(*(void **)(a + 0xC0), 0xC, 0x3F);
            }
            D_800BF870.pad1[0x1C1] |= 1 << a[3];
            func_80074590(0x1A, 0xA, 0, &D_800BF870);
        }
        break;
    case 3:
        {
            u32 v = D_800BF870.pad1[0x1C1];
            if ((v & 0x1F) == 0x1F) {
                D_800BF870.pad1[0x1C1] = v | 0x80;
                a[6] = 0;
                return 1;
            }
            a[6] = 0;
            a[0] = 2;
            func_80042310(v, &D_800BF870);
        }
        return 1;
    case 4:
        if (--H(a, 0x40) == 0) {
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

extern u16 D_800BF89E;
void func_80122544(u8 *a)
{
    u8 *p;
    u8 *t;

    switch (a[4]) {
    case 0:
        if (a[3] == 2) {
            if (func_80051B70(a, 0xC, 0x40) != 0) {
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
            if (func_80051B70(a, 0xC, 0x3E) != 0) {
                break;
            }
            *(s16 *)(a + 0x80) = 0xC8;
            *(s16 *)(a + 0x82) = 0x190;
            a[0] = 1;
            *(s16 *)(a + 0x84) = 0x100;
            *(s16 *)(a + 0x86) = 0x100;
            a[5] = 0;
        } else {
            if (func_80051B70(a, 0xC, 0x3F) != 0) {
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
                t = D_800E7E80;
                if (t[0x29] != 0 && !(t[0x174] & 4) && !(D_800BF89E & 0x200) && func_8005308C() != 0) {
                    a[0x2B] = 3;
                    t[0x147] = func_80077768((s16)func_800782B0(t + 0x2C, *(s16 *)(a + 0x2E), *(s16 *)(a + 0x36)), *(s16 *)(t + 0x140), 0);
                    func_80055284(t);
                }
            }
        }
        if (a[5] == 0 && f_InsertPigNosePanelIntoTempleTower(a) != 0) {
            a[5]++;
        }
        if (D_1F800207 == 6 || D_1F800207 == 0xF) {
            a[1] = 1;
            func_80077EBC(a);
        } else {
            func_8007778C(a);
        }
        if (a[1] != 0) {
            func_800517F8(a);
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

extern u8 D_800BFA3F;
/* func_80122938, inlined */
static inline void func_80122938_inl(void *arg0) {
    M2C_FIELD(arg0, s8 *, 1) = 1;
    func_80077EBC(arg0);
    if (D_800BFA3F & 0x20) {
        func_80027144(M2C_FIELD(M2C_FIELD(arg0, void **, 0xC0), s32 *, 0x40), arg0 + 0x2C, 0x800, 8);
        M2C_FIELD(arg0, s8 *, 4) = 3;
    }
}
void f_UpdateWaterTankRoomPropActor(u8 *a)
{
    switch (a[4]) {
    case 0:
        *(s16 *)(a + 0x80) = 0xA0;
        *(s16 *)(a + 0x82) = 0x140;
        *(s16 *)(a + 0x84) = 0x20;
        a[0] = 1;
        *(s16 *)(a + 0x86) = 0x40;
        func_80051B70(a, 0xC, 0x24);
        *(s16 *)(a + 0x58) = 0;
        *(s16 *)(a + 0x54) = 0;
        *(s16 *)(a + 0x56) = 0x11E;
        a[4]++;
        break;
    case 1:
        func_80122938_inl(a);
        func_800517F8(a);
        break;
    case 2:
        break;
    case 3:
        func_8007A624(a);
        break;
    }
}

void func_80122938(void *arg0) {
    M2C_FIELD(arg0, s8 *, 1) = 1;
    func_80077EBC();
    if (D_800BFA3F & 0x20) {
        func_80027144(M2C_FIELD(M2C_FIELD(arg0, void **, 0xC0), s32 *, 0x40), arg0 + 0x2C, 0x800, 8);
        M2C_FIELD(arg0, s8 *, 4) = 3;
    }
}

extern u8 D_800BFA42;
void func_80122998(u8 *a)
{
    u8 *p = *(u8 **)(a + 0x10);

    switch (a[4]) {
    case 0:
        if (a[3] < 3) {
            func_80051B70(a, 0xC, 0x12);
        } else {
            func_80051B70(a, 0xC, 0x5D);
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
        *(s16 *)(*(u8 **)(a + 0xC0) + 0xC) = func_80083E80(((a[3] << 3) + D_1F80017C_0fe7) << 7) >> 7;
        if (p[1] != 0) {
            a[1] = 1;
            func_80077EBC(a);
            func_800517F8(a);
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
                D_1F8001A4_f18c = -0x137E;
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
        if (func_8007778C(a) != 0) {
            func_800517F8(a);
        }
        break;
    case 3:
        func_8007A624(a);
        break;
    }
}

void func_80122998();
void func_80122C70(u8 *a0)
{
    u8 *r = func_80072DDC(a0, 1, 4, 0x53);

    if (r) {
        *(void **)(r + 0x1C) = func_80122998;
        r[3] = a0[3];
    }
}

u8 *f_SpawnRoundCogGateLinkedProp(void *a0);
void f_RunRoundCogWaterGateSequence(u8 *a) {
    u8 *p;
    u8 *q;

    func_80077870(a);
    if (func_8007778C(a) == 0) {
        if (a[0x2A] == 9 || (u32)(D_1F800160_3621 - 0x2328) < 0xBB9) func_8007703C(a);
    }
    switch (a[5]) {
    case 0:
        if (D_800BFA3A == 4) {
            a[5] = 1;
            q = func_80031220(0x912, 0, -0x1E);
            if (q != 0) W_bd21(q,0x10) = (s32)a;
        }
        break;
    case 1:
        W_bd21(a,0x30) += 0x48000;
        if (H(a,0x32) >= -0xDC0) {
            p = f_SpawnRoundCogGateLinkedProp(a);
            if (p != 0) {
                H(a,0x60) = 7;
                W_bd21(a,0x10) = (s32)p;
                a[5]++;
            } else {
                H(a,0x32) = -0xDC0;
            }
        }
        goto tick;
    case 2:
        p = (u8 *)W_bd21(a,0x10);
        W_bd21(p,0x30) += 0xFFFA0000;
        if (H(p,0x32) < 0xA1) {
            D_800BFA3A = 5;
            a[5]++;
        }
        { s32 w = W_bd21(a,0x30) + 0x48000; s32 t = D_1F80017C_0fe7 & 7; W_bd21(a,0x30) = w;
        if (!t) func_80074590(3, -0x1E, -0x28); }
        if (D_1F80017C_0fe7 % H(a,0x60) == 0) {
            if (++H(a,0x60) >= 10) H(a,0x60) = 7;
            func_80074590(0x88, 7, 0);
        }
        break;
    case 3:
        p = (u8 *)W_bd21(a,0x10);
        W_bd21(p,0x30) += 0xFFFA0000;
        if (H(p,0x32) < 0) {
            H(p,0x32) = 0;
        } else if (D_1F80017C_0fe7 % H(a,0x60) == 0) {
            if (++H(a,0x60) >= 10) H(a,0x60) = 7;
            func_80074590(0x88, 7, 0);
        }
        W_bd21(a,0x30) += 0x48000;
        if (H(a,0x32) >= -0xCC0) {
            a[0] = 2;
            D_800BFA3A = 10;
            func_80051B04(W_bd21(a,0xC0), 0xC, 0x59);
            H(a,0x32) = -0xCC0;
            a[0xD] |= 4;
            ((u8 *)W_bd21(a,0xC0))[0x3F] = 0xF6;
            a[5] = 10;
            break;
        }
    tick:
        if (!(D_1F80017C_0fe7 & 7)) func_80074590(3, -0x1E, -0x28);
        break;
    }
}

extern u8 D_800BF8E4;
extern u8 D_801455C0[];
void f_RunWaterPigBagMechanismSequence(u8 *a)
{
    u8 *c = D_800E8008;
    u8 *g; s32 r; s32 t;

    func_8007778C(a);
    switch (a[5]) {
    case 0:
        if (D_800BF8E4 != 0) {
            a[0] = 2;
            H(a, 0xBA) = 0;
            a[5] = 0xA;
        } else {
            a[5] = 1;
        }
        break;
    case 1:
        if (D_800BFA44 & 2) {
            a[0] = 2;
            H(a, 0x40) = 0xC8;
            a[5]++;
        }
        break;
    case 2:
        g = D_800E7E80;
        H(g, 0x2E) = 0x3F01;
        H(g, 0x36) = 0x1E3F;
        if (g[4] == 4 || --H(a, 0x40) < 0) {
            func_80040CDC(a, 0, D_801455C0);
            a[0x70] = 2;
            a[0x47] = 0;
            a[5]++;
        }
        break;
    case 3:
        func_80041098(a);
        if (a[0x70] == 0xFF) {
            a[5] = 0xA;
        }
        if (a[0x47] != 0) {
            if ((u16)((u32)*(u16 *)D_1F80017C % 45) == 0) {
                func_80074590(0x33, -0x28, 0);
            }
            func_800521F4(0, 0, 0xC1, 2);
            UH(c, 0x3A) = UH(a, 0x4E);
            UH(c, 0x3E) = UH(a, 0x50);
            UH(c, 0x42) = UH(a, 0x52);
            if (a[0x47] != 0x5A) {
                r = func_8009A450(); UH(c, 0x3A) += 7; UH(c, 0x3A) -= r & 0xF;
                r = func_8009A450(); UH(c, 0x3E) += 7; UH(c, 0x3E) -= r & 0xF;
                r = func_8009A450(); UH(c, 0x42) += 7; UH(c, 0x42) -= r & 0xF;
            } else {
                a[0x47] = 0;
            }
        }
        break;
    }
}

extern u8 D_800BFA43;
extern s32 D_800E7F5C;
extern s16 D_1F8000C0_65b0[];
void f_UpdateWaterTempleMechanismActor(u8 *a) {
    s32 s;

    switch (a[4]) {
    case 0:
        a[0] = 1;
        H(a, 0x58) = 0;
        H(a, 0x54) = 0;
        switch (a[3]) {
        case 0:
            H(a, 0x80) = 0x1C0;
            H(a, 0x82) = 0x380;
            H(a, 0x84) = 0x40;
            H(a, 0x86) = 0x240;
            if (D_800BF8DF == 0xFF) {
                func_80051B70(a, 0xC, 0x59);
                a[0] = 2;
                H(a, 0x32) = -0xCC0;
                a[5] = 0xA;
                a[0xD] |= 4;
                P(a, 0xC0)[0x3F] = 0xEC;
            } else {
                func_80051B70(a, 0xC, 0x1E);
            }
            break;
        case 1:
        case 6:
        case 7:
            H(a, 0x80) = 0x40;
            H(a, 0x56) = 0;
            H(a, 0x82) = 0x80;
            H(a, 0x84) = 0x80;
            H(a, 0x86) = 0x80;
            func_80051B70(a, 0xC, 0x26);
            break;
        case 4:
        case 5:
            a[0] = 2;
        case 2:
        case 3:
            H(a, 0x80) = 0x20;
            H(a, 0x82) = 0x40;
            H(a, 0x56) = 0;
            H(a, 0x84) = 0x80;
            H(a, 0x86) = 0x80;
            func_80051B70(a, 0xC, 0x4B);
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
            func_8007778C(a);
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
                        H(a, 0x56) = U(a, 0x56) - 0x10;
                    } else {
                        H(a, 0x56) = U(a, 0x56) + 0x10;
                    }
                    H(a, 0x56) = U(a, 0x56) & 0xFFF;
                }
                break;
            }
            break;
        case 7:
            f_RunWaterPigBagMechanismSequence(a);
            break;
        case 2:
        case 3:
            if (D_800BF816 == 0) {
                a[4] = 3;
                break;
            }
            func_8007778C(a);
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
                        H(a, 0x56) = U(a, 0x56) - 0x10;
                    } else {
                        H(a, 0x56) = U(a, 0x56) + 0x10;
                    }
                    H(a, 0x56) = U(a, 0x56) & 0xFFF;
                }
                break;
            }
            break;
        case 4:
            a[1] = 1;
            func_80077EBC(a);
            switch (a[5]) {
            case 0:
                {
                    u8 *t = D_800E7E80;
                    func_8004BD64(a, 0, W_d1fb(t, 0xDC), W_d1fb(t, 0xD0), 0);
                }
                break;
            case 1:
                {
                    s16 *v = D_1F8000C0_65b0;
                    v[0] = 0;
                    v[1] = 0;
                    v[2] = 0;
                    func_8004BD64(a, 1, D_800E7F5C, 0, v);
                }
                break;
            case 2:
                break;
            }
            break;
        case 5:
            a[1] = 1;
            func_80077EBC(a);
            s = a[5];
            switch (s) {
            case 0:
                H(a, 0x2E) = 0x3A4C;
                H(a, 0x32) = -0x22F1;
                H(a, 0x36) = 0x23FA;
                H(a, 0x4A) = -0x2800;
                a[5]++;
                break;
            case 1:
                H(a, 0x4A) += 0x380;
                if (H(a, 0x4A) > 0x2800) {
                    H(a, 0x4A) = 0x2800;
                }
                W_d1fb(a, 0x30) += H(a, 0x4A) << 8;
                if (H(a, 0x4A) >= 0 && H(a, 0x32) >= -0x22F1) {
                    func_80074590(0x38, 0x16, 0);
                    func_80074590(0x2A, 0x14, 0);
                    H(a, 0x32) = -0x22F1;
                    a[0] = s;
                    a[3] = 3;
                }
                break;
            }
            break;
        }
        if (a[1] != 0) {
            if (a[3] != 7) {
                func_800517F8(a);
            } else {
                func_80051844(a);
            }
        }
        break;
    case 2:
        break;
    case 3:
        func_8007A624(a);
        break;
    }
}

void func_801237A0(u8 *a) {
    func_8007778C(a);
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
            H(a, 0x56) = UH(a, 0x56) - 0x10;
        } else {
            H(a, 0x56) = UH(a, 0x56) + 0x10;
        }
        H(a, 0x56) = UH(a, 0x56) & 0xFFF;
        break;
    }
}

s32 func_8012388C(void *arg0) {
    M2C_FIELD(arg0, u8 *, 0x47) = (u8) M2C_FIELD(arg0, u8 *, 0x72);
    return 1;
}

s32 func_801238A0(void *arg0) {
    u16 temp_v0;

    temp_v0 = M2C_FIELD(arg0, u16 *, 0xBA) - 0x60;
    M2C_FIELD(arg0, u16 *, 0xBA) = temp_v0;
    if ((temp_v0 << 0x10) <= 0) {
        M2C_FIELD(arg0, u16 *, 0xBA) = 0U;
        return 1;
    }
    return 0;
}

void f_UpdateWaterTempleMechanismActor();
u8 *func_801238D0(void *a0, u8 a1)
{
    u8 *r = func_8007A980(1, 4, 0);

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

#define UH(p, o) (*(u16 *)((u8 *)(p) + (o)))
void func_80123940(u8 *a)
{
    if (D_800BF816 == 0) {
        a[4] = 3;
        return;
    }
    func_8007778C(a);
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
                UH(a, 0x56) -= 0x10;
            } else {
                UH(a, 0x56) += 0x10;
            }
            UH(a, 0x56) &= 0xFFF;
        }
        break;
    }
}

void func_80123A48(u8 *a)
{
    u8 *t;
    SVec3 *v;
    a[1] = 1;
    func_80077EBC(a);
    switch (a[5]) {
    case 0:
        t = D_800E7E80;
        func_8004BD64(a, 0, *(s32 *)(t + 0xDC), *(s32 *)(t + 0xD0), 0);
        break;
    case 1:
        D_1F8000C0.x = 0;
        v = &D_1F8000C0;
        v->y = 0;
        v->z = 0;
        func_8004BD64(a, 1, D_800E7F5C, 0, v);
        break;
    case 2:
        break;
    }
}

void func_80123AE4(u8 *a)
{
    a[1] = 1;
    func_80077EBC(a);
    switch (a[5]) {
    case 0:
        H(a, 0x2E) = 0x3A4C;
        H(a, 0x32) = -0x22F1;
        H(a, 0x36) = 0x23FA;
        H(a, 0x4A) = -0x2800;
        a[5]++;
        break;
    case 1:
        H(a, 0x4A) += 0x380;
        if (H(a, 0x4A) > 0x2800) {
            H(a, 0x4A) = 0x2800;
        }
        W_d1fb(a, 0x30) += H(a, 0x4A) << 8;
        if (H(a, 0x4A) >= 0 && H(a, 0x32) >= -0x22F1) {
            func_80074590(0x38, 0x16, 0);
            func_80074590(0x2A, 0x14, 0);
            H(a, 0x32) = -0x22F1;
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

    if (D_800ED098 < 3) {
        a[4] = 3;
        return;
    }
    if (D_800BF8DF != 0xFF) {
        func_80051B70(a, 0xC, 0x61);
    } else {
        func_80051B70(a, 0xC, 0x72);
    }
    f_AppendWaterTempleActorModelPart(a, D_80145658, 4, 0xC, 0x62);
    f_AppendWaterTempleActorModelPart(a, D_80145658 + 4, 4, 0xC, 0x63);
    H(a, 0x54) = 0;
    H(a, 0x58) = 0;
    H(a, 0x56) = 0x127;
    a[0] = 1;
    H(a, 0x80) = 0xC0;
    H(a, 0x82) = 0x180;
    H(a, 0x86) = 0x100;
    g = (u8 *)&D_800BF870;
    H(a, 0x84) = 0;
    H(a, 0x40) = 0;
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

    if (H(a, 0x40) == 0) {
        return;
    }
    t = (s16 *)D_80145650;
    p = (s16 *)W_d1fb(a, 0xC4);
    p[0] = t[5];
    p[1] = t[6];
    p[2] = t[7];
    if (--H(a, 0x40) == 0) {
        u8 *g2 = (u8 *)&D_800BF870;
        g2[0x1CF] &= 0x7F;
        return;
    }
    p[0] += 7 - (func_8009A450() & 0xF);
    p[1] += 7 - (func_8009A450() & 0xF);
    p[2] += 7 - (func_8009A450() & 0xF);
    g = (u8 *)&D_800BF870;
    if (g[0x6F] != 0xFF) {
        if ((D_1F80017C_0fe7 & 7) == 0) {
            func_80074590(8, -0xE, 0);
        }
    } else {
        if ((D_1F80017C_0fe7 & 7) == 0) {
            func_80074590(0x88, 7, -0x28);
        }
        if (!(g[0x1CF] & 0x80)) {
            g[0x1CF] |= 0x80;
        }
    }
}

#define W_498a(p,o) (*(u8 **)((u8 *)(p) + (o)))
/* func_80124128, inlined */
static inline s32 func_80124128_inl(u8 *a) {
    u8 *p;
    if (a[0x29] != 0) {
        p = W_498a(a,0xC8);
        if (H(p,2) < -0x1C0) {
            H(p,2) += 8;
            if (H(p,2) >= -0x1C0) {
                func_80074590(0x1A, 0xA, 0);
                H(W_498a(a,0xC8),2) = -0x1C0;
            }
        } else {
            H(a,0x40) = 0xF;
        }
        return 1;
    }
    p = W_498a(a,0xC8);
    if (H(p,2) >= -0x1FF) {
        H(p,2) -= 8;
        if (H(p,2) < -0x1FF) {
            func_80074590(0x1A, 0x10, -0x1E);
            H(W_498a(a,0xC8),2) = -0x200;
        }
    }
    return 0;
}
void func_80123E60(u8 *a) {
    switch (a[5]) {
    case 0:
        if (func_80124128_inl(a) != 0) {
            u8 *g = (u8 *)&D_800BF870;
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
        func_80077EBC(a);
        if (D_1F80027A == 0) {
            func_80123E60(a);
            func_800517F8(a);
            a[0x29] = 0;
        }
        break;
    case 2:
        break;
    case 3:
        func_8007A624(a);
        break;
    }
}

s32 func_80124128(void *arg0) {
    s16 temp_v0;
    s16 temp_v0_2;
    s32 var_v0;
    void *temp_a0;
    void *temp_a0_2;

    if (M2C_FIELD(arg0, u8 *, 0x29) != 0) {
        temp_a0 = M2C_FIELD(arg0, void **, 0xC8);
        if (M2C_FIELD(temp_a0, s16 *, 2) < -0x1C0) {
            temp_v0 = (u16) M2C_FIELD(temp_a0, s16 *, 2) + 8;
            M2C_FIELD(temp_a0, s16 *, 2) = temp_v0;
            var_v0 = 1;
            if (temp_v0 >= -0x1C0) {
                func_80074590(0x1A, 0xA, 0);
                M2C_FIELD(M2C_FIELD(arg0, void **, 0xC8), s16 *, 2) = -0x1C0;
                goto block_5;
            }
            /* Duplicate return node #10. Try simplifying control flow for better match */
            return var_v0;
        }
        M2C_FIELD(arg0, s16 *, 0x40) = 0xF;
block_5:
        return 1;
    }
    temp_a0_2 = M2C_FIELD(arg0, void **, 0xC8);
    var_v0 = 0;
    if (M2C_FIELD(temp_a0_2, s16 *, 2) >= -0x1FF) {
        temp_v0_2 = (u16) M2C_FIELD(temp_a0_2, s16 *, 2) - 8;
        M2C_FIELD(temp_a0_2, s16 *, 2) = temp_v0_2;
        if (temp_v0_2 < -0x1FF) {
            func_80074590(0x1A, 0x10, -0x1E);
            M2C_FIELD(M2C_FIELD(arg0, void **, 0xC8), s16 *, 2) = -0x200;
        }
        var_v0 = 0;
    }
    return var_v0;
}

extern u8 D_1F8000DC[];
extern u8 D_80145668[];
extern u16 D_800E7FC0;
static inline void cam_setup(void)
{
    u8 *e = D_800E8008;

    e[0x64] = 1;
    *(s16 *)(e + 0x6E) = 0x130;
    *(s16 *)(e + 0x6C) = 0x480;
    e[0x66] = 0;
    *(s32 *)(e + 0x38) = D_1F800160 << 16;
    *(s32 *)(e + 0x3C) = (D_1F800162 - 0x8C) << 16;
    *(s32 *)(e + 0x40) = D_1F800164 << 16;
    *(s16 *)(e + 0x70) = D_800E7FC0 + *(u16 *)(e + 0x52) + 0x180;
}
void func_80124210(u8 *a)
{
    s32 dx;
    s32 dz;

    switch (a[4]) {
    case 0:
        func_80051B70(a, 0xC, 0x44);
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
        if (func_8007778C(a) != 0) {
            func_800517F8(a);
        }
        if (a[0x2B] != 0) {
            a[4] = 2;
            a[5] = 0;
            a[6] = 0;
        }
        if (a[1] != 0) {
            dx = D_1F800160 - *(s16 *)(a + 0x2E);
            dz = D_1F800164 - *(s16 *)(a + 0x36);
            if (func_80084080(dx * dx + dz * dz) < 0x44D) {
                a[0] = 1;
                break;
            }
        }
        a[0] = 3;
        break;
    case 2:
        if (func_8007778C(a) != 0) {
            func_800517F8(a);
        }
        switch (a[6]) {
        case 0:
            D_800BF841 = 1;
            func_80042354(1, 1);
            a[0] = 2;
            *(s16 *)(a + 0x56) = 0x1000;
            a[6]++;
            break;
        case 1:
            *(s16 *)(a + 0x56) -= 0xA0;
            if (*(s16 *)(a + 0x56) < 0xC00) {
                func_80074590(0x2F, -0xC, 0);
                *(s16 *)(a + 0x56) = 0xC00;
                func_8006E1C0(7);
                func_8006CBA8(D_1F8000DC);
                func_8006CC1C(D_800E8008, D_80145668, 0x30);
                a[6]++;
            }
            break;
        case 2:
            if (func_8006CDCC(D_800E8008) == 1) {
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
        func_8007A624(a);
        break;
    }
}

void func_80124600(u8 *a)
{
    func_80051B70(a, 0xC, 0x44);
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
    s32 dx = D_1F800160 - *(s16 *)(p + 0x2E);
    s32 dz = D_1F800164 - *(s16 *)(p + 0x36);

    return func_80084080(dx * dx + dz * dz);
}

void func_801246F0(u8 *a) {
    switch (a[4]) {
    case 0:
        func_80051B70(a, 0xC, 0x68);
        M2C_FIELD(a, s16 *, 0x80) = 0x40;
        M2C_FIELD(a, s16 *, 0x82) = 0x80;
        M2C_FIELD(a, s16 *, 0x86) = 0x40;
        a[0] = 1;
        M2C_FIELD(a, s16 *, 0x84) = 0;
        M2C_FIELD(a, s16 *, 0xBA) = 0x800;
        a[4]++;
        break;
    case 1:
        if (func_8013900C(a)) {
            func_80051844(a);
        }
        break;
    case 2:
        break;
    case 3:
        func_8007A624(a);
        break;
    }
}

void func_801246F0();
s32 func_801247C4(u8 *a)
{
    u8 *p = func_80072DDC(a, 1, 4, 0x58);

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

extern u8 D_800BF8F8;
void func_8012485C(u8 *a)
{
    u8 *e;

    switch (a[4]) {
    case 0:
        func_80051B70(a, 0xC, 0x23);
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
        if (D_800BF8F8 == 0xFF) {
            a[5] = 2;
            *(s16 *)(a + 0x54) = -0x400;
        } else {
            a[0] = 1;
            *(s16 *)(a + 0x54) = 0;
        }
        break;
    case 1:
        if (D_800BF816 == 0) {
            a[4] = 3;
            break;
        }
        switch (a[5]) {
        case 2:
            break;
        case 0:
            if (a[0x2B] == 3) {
                e = D_800E7E80;
                e[4] = 4;
                e[5] = 0x21;
                e[6] = 0;
                e[0x61] = 0;
                func_80042354(1, 2);
                a[0x5E] = 1;
                a[5]++;
            }
            break;
        case 1:
            if (a[0x5E] == 0) {
                if (D_800BF8F8 == 0xFF) {
                    a[0] = 2;
                    a[5] = 2;
                } else {
                    a[5] = 0;
                }
            }
            break;
        }
        a[1] = 1;
        func_80077EBC(a);
        func_80051C8C(a);
        a[0x2B] = 0;
        break;
    case 2:
        break;
    case 3:
        func_8007A624(a);
        break;
    }
}

u8 *f_SpawnClosedClamshellLinkedActor(void *a0)
{
    u8 *r = func_80072DDC(a0, 1, 4, 0x59);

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
#define SH(o) (*(s16 *)(a + (o)))
#define UH_1ff1(o) (*(u16 *)(a + (o)))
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
        UH_1ff1(0x80) = D_80145674[a[3]].v[0];
        UH_1ff1(0x82) = D_80145674[a[3]].v[1];
        UH_1ff1(0x84) = D_80145674[a[3]].v[2];
        UH_1ff1(0x86) = D_80145674[a[3]].v[3];
        a[0x2A] = D_801456A4[a[3]];
        a[0x2B] = 0;
        if (func_8004766C(a) != 0) {
            func_80049674(a);
            UH_1ff1(0x60) = D_1F8001A0_b0de_1f9a;
            UH_1ff1(0x56) = D_1F8001A0_b0de_1f9a;
        }
        UH_1ff1(0x7C) = 0;
        UH_1ff1(0x7E) = 0;
        break;
    case 1:
        if (D_800BF873 != 0) {
            func_800779D0(a, 0, (s16)(D_1F800162_b816 - UH_1ff1(0x32)), 0);
        } else {
            func_8007778C(a);
        }
        break;
    case 2:
    case 3:
        func_8007A624(a);
        break;
    }
}

typedef union {
    u8 b[0xC0];
    s16 h[0x60];
} ActorH;
extern s16 D_1F8001A0_b0de;
extern s16 D_1F8001A2;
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
    if (D_800ED098 < 3) {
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
        a->parts[i] = func_8007AAE8();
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
        func_80051B04(a->parts[i], 0xC, *d++);
    }
    a->parts[0][0x3F] = 0x20;
    a->parts[1][0x3F] = 0xF0;
    a->parts[2][0x3F] = 0xF0;
    a->b[0x29] = 0;
    a->b[0x2B] = 0;
    func_8004766C(a->b);
    func_80048750(a->b);
    x = D_1F8001A0_b0de;
    y = D_1F8001A2;
    a->h60 = x;
    a->h62 = y;
    a->h56 = x;
    M2C_FIELD(a->parts[0], s16 *, 0xA) = M2C_FIELD(a->b, s16 *, 0x7C);
    return 0;
}

void f_InitializeWaterfallEvilPigDoorState(u8 *a, s32 b) {
    s32 i;
    s32 found;

    for (i = 0; i < D_800BF870.pad1[0x12]; i++) {
        if ((D_800BF870.pad1[0x13 + i] & 0x7F) == M2C_FIELD(a, s16 *, 0x7E)) {
            found = 1;
            goto done;
        }
    }
    found = 0;
done:
    if (found == 0) {
        goto dead;
    }
    if ((D_800BF870.pad1[0x1A8] >> a[3]) & 1) {
        a[4] = 3;
        return;
    }
    if (func_80124C14(a, b) != 0) {
    dead:
        a[4] = 3;
        return;
    }
    if (D_800BF870.pad1[0] == M2C_FIELD(a, s16 *, 0x7A)) {
        M2C_FIELD(M2C_FIELD(a, u8 **, 0xC4), s16 *, 0xA) = 0x800;
        M2C_FIELD(M2C_FIELD(a, u8 **, 0xC8), s16 *, 0xA) = 0x800;
        a[4] = 1;
        a[5] = 0;
        a[0x5E] = 2;
    } else if ((D_800BF870.pad1[0x1A6] >> a[3]) & 1) {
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

#define FU16(p, o) M2C_FIELD(p, u16 *, o)
#define FU16(p, o) M2C_FIELD(p, u16 *, o)
extern u8 D_800E806E;
extern u16 D_1F8000D6;
void f_RunWaterfallEvilPigDoorOpeningSequence(u8 *a) {
    u8 *t;

    switch (a[5]) {
    case 0:
        D_1F800137 = 2;
        D_800BF841 = 1;
        func_8006E1C0(8);
        func_8006CBA8(a + 0x2C);
        D_1F8000D6 = FU16(a, 0x32);
        a[5]++;
        break;
    case 1:
        if ((D_800E806E & 3) == 3) {
            t = D_800E7E80;
            a[5]++;
            a[0x46] = func_80077768((s16)func_80085690(-(s16)(FU16(a, 0x36) - FU16(t, 0x36)), (s16)(FU16(a, 0x2E) - FU16(t, 0x2E))), F16(a, 0x60), 0);
            func_80074590(0x17, -0x12, 0x1E);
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
            D_1F800137 = 0;
            D_800BF841 = 0;
            func_8006E1E4();
            D_800BF870.pad1[0x1A6] |= 1 << a[3];
            a[0x5E] = 1;
            a[0] = 1;
            a[5] = 0;
        }
        break;
    }
}

void f_RunWaterfallDoorTransitionWarp(u8 *a) {
    u8 *t = D_800E7E80;
    u8 v;

    switch (a[5]) {
    case 0:
        if (a[0x29] != 0) {
            a[5] = 1;
            v = func_80077768((s16)func_80085690(-(s16)(FU16(a, 0x36) - FU16(t, 0x36)), (s16)(FU16(a, 0x2E) - FU16(t, 0x2E))), F16(a, 0x60), 0);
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
        func_8004766C(t);
        func_80048750(t);
        F16(t, 0xB8) -= 0x80;
        F16(t, 0xBA) -= 0x80;
        F16(t, 0xBC) -= 0x80;
        if (FU16(t, 0xB8) < 0x101) {
            a[5]++;
        }
        break;
    case 2:
        a[5] = 3;
        D_1F800236 = 7;
        D_800BF808[0x31] = 1;
        F16(D_800BF808, 0x32) = a[0xBF] << 4;
        break;
    }
}

#define P(p, o) (*(u8 **)((u8 *)(p) + (o)))
extern u16 D_800E8008_d0cf[];
void f_RunWaterfallEvilPigDoorDestructionSequence(u8 *a, u16 *b) {
    s16 v[8];
    u8 *p;
    u8 *q;
    u16 t;

    switch (a[5]) {
    case 0:
        H(a, 0x40) = 0x3C;
        a[5]++;
    case 1:
        if (D_800BF80F == 0) {
            a[5]++;
            D_1F800137 = 2;
            D_800BF870.pad1[0x1A8] |= 1 << a[3];
            func_8006E1C0(8);
            D_1F8000D0[1] = b[0];
            D_1F8000D0[3] = b[1];
            D_1F8000D0[5] = b[2];
            D_800E8008_d0cf[0x1D] = b[3];
            D_800E8008_d0cf[0x1F] = b[4];
            t = b[5];
            D_800E7E80[4] = 4;
            D_800E7E80[5] = 0x21;
            D_800E7E80[6] = 0;
            D_800E8008_d0cf[0x21] = t;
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
            p = func_8003116C(0x15, v, -0x32);
            p[0x28] |= 0x80;
            p = func_8003116C(0x24, v, -0x32);
            p[0x28] |= 0x80;
            func_80027144(*(s32 *)(P(a, 0xC0) + 0x40), v, 0x800, 8);
            func_80074590(0xC, 0, 0);
            q = a + 0x2C;
            func_80027144(*(s32 *)(P(a, 0xC0) + 0x40), q, 0x600, 0x18);
            func_80074590(0xC, 0, 0);
            v[1] = U(P(a, 0xC4), 0x2C);
            v[1] = U(P(a, 0xC4), 0x30) + 0x80;
            v[1] = U(P(a, 0xC4), 0x34);
            p = func_8003116C(0x24, v, -0x32);
            p[0x28] |= 0x80;
            func_80027144(*(s32 *)(P(a, 0xC4) + 0x40), q, 0x800, 8);
            func_80074590(0xC, 0, 0);
            func_80027144(*(s32 *)(P(a, 0xC4) + 0x40), q, 0x600, 0x18);
            func_80074590(0xC, 0, 0);
            v[1] = U(P(a, 0xC8), 0x2C);
            v[1] = U(P(a, 0xC8), 0x30) + 0x80;
            v[1] = U(P(a, 0xCC), 0x34);
            p = func_8003116C(0x24, v, -0x32);
            p[0x28] |= 0x80;
            func_80027144(*(s32 *)(P(a, 0xC8) + 0x40), q, 0x800, 8);
            func_80074590(0xC, 0, 0);
            func_80027144(*(s32 *)(P(a, 0xC8) + 0x40), q, 0x600, 0x18);
            func_80074590(0xC, 0, 0);
        } else {
            H(P(a, 0xC0), 2) = (D_1F80017C_0fe7 & 1) * 6;
            H(P(a, 0xC0), 0) = ((func_8009A450() & 3) - 2) * 6;
        }
        break;
    case 4:
        if (--H(a, 0x40) == -1) {
            a[4] = 3;
            D_1F800137 = 0;
            func_8006E1E4();
        }
        a[1] = 0;
        break;
    }
}

extern ClutCycle D_8014579C[];
extern s8 D_801486E8[];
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
            func_80081218(&r, data);
            e->ptr += 2;
        }
    }
}

extern s8 D_800BF80D;
extern u8 D_800BF8F5;
extern u8 D_800E7E80_d97c;
extern u8 D_801457A8[];
extern u8 D_801457C8[];
extern s16 D_1F800160_71b4;
extern s16 D_1F800162_a8d4;
extern s16 D_1F800164_d75f;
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
            if (D_800BF8F5 == 0xFF && D_1F800137 == 0) {
                a[5] = 3;
            }
            break;
        case 3:
            if (func_80078240(D_1F800160_71b4 - *(s16 *)(a + 0x2E), D_1F800162_a8d4 - *(s16 *)(a + 0x32), D_1F800164_d75f - *(s16 *)(a + 0x36)) <= 1000
                && D_1F80027A == 0 && D_800E7E80_d97c != 6 && D_800BF80D == 0) {
                a[4] = 1;
                a[5] = 0;
                a[0x5E] = 0;
            }
            break;
        }
        break;
    case 1:
        if (func_8007778C(a) != 0) {
            f_StreamWaterfallDoorAnimatedVramStrip(1);
            func_80051844(a);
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
        func_8007A624(a);
        break;
    }
}

extern u8 D_800BF8EA;
extern u8 D_800E7EEF;
void f_UpdateEvilWaterPigPlateActor(u8 *a)
{
    s16 sp[8];

    switch (a[4]) {
    case 0:
        if (func_80051B70(a, 0xC, 0x6F) == 0) {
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
        if (a[0x29] != 0 && D_800BF8EA == 0) {
            func_80040B48(0x36);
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
            if (D_800E7EEF != 0x16) {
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
                func_80040C00(0x36);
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

extern u8 D_800BF818;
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
        func_80072FE0(a, b);
        break;
    case 1:
        if (D_800BF818 == 2) {
            *(s16 *)(a + 0x40) = 0;
            a[5]++;
        }
        break;
    case 2:
        if (++*(s16 *)(a + 0x40) >= 0x19) {
            if (func_80073194(a, b) != 0) {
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
        if (func_8007302C(a, b) != 0) {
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
        U(*(u8 **)(a + 0xC4), 2) -= 4;
        U(*(u8 **)(a + 0xC8), 2) += 4;
        if (H(*(u8 **)(a + 0xC8), 2) < 0xC8) {
            break;
        }
        D_800BFA43 = 6;
        H(*(u8 **)(a + 0xC4), 2) = -0x188;
        H(*(u8 **)(a + 0xC8), 2) = 0xC8;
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
            H(p, 0xE) = H(p, 0xA); \
            func_80072FE0(a); \
            break; \
        case 1: \
            if (D_800BF818 == 2) { \
                H(a, 0x40) = 0; \
                (a)[5]++; \
            } \
            break; \
        case 2: \
            H(a, 0x40)++; \
            if (H(a, 0x40) >= 0x19) { \
                if (func_80073194(a) != 0) { \
                    (a)[5]++; \
                } \
            } \
            break; \
        case 3: \
            if (D_800BF818 == 3) { \
                (a)[5]++; \
            } \
            break; \
        case 4: \
            if (func_8007302C(a) != 0) { \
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
        if (D_800BF80F == 0) {
            a[6] = 1;
            func_80042354(1, 2);
            func_80040CDC(a, 0, D_8014597C);
            a[0x70] = 1;
        }
        break;
    case 1:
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
void f_UpdateWaterTempleInteriorEnvironmentActor(u8 *a)
{
    s16 *d;
    s32 i;
    u8 *g;

    switch (a[4]) {
    case 0:
        a[8] = D_8014595C[a[3]][0];
        if (D_800ED098 < a[8]) {
            a[4] = 3;
            break;
        }
        a[9] = a[8];
        a[4]++;
        a[0xD] = 0;
        a[0xB] = 0;
        H(a, 0x54) = 0;
        H(a, 0x58) = 0;
        d = D_80145934[a[3]];
        for (i = 0; i < a[8]; i++) {
            PT(a, i) = func_8007AAE8();
            H(PT(a, i), 6) = *d++;
            H(PT(a, i), 0) = *d++;
            H(PT(a, i), 2) = *d++;
            H(PT(a, i), 4) = *d++;
            H(PT(a, i), 8) = *d++;
            H(PT(a, i), 0xA) = *d++;
            H(PT(a, i), 0xC) = *d++;
            func_80051B04(PT(a, i), 0xC, *d++);
        }
        a[0xBF] = 1;
        switch (a[3]) {
        case 0:
            H(a, 0x56) = 0x2CC;
            a[0x46] = 1;
            break;
        case 1:
            H(a, 0x56) = -0x127;
            a[0x46] = 1;
            break;
        case 2:
            g = (u8 *)&D_800BF870;
            if (g[0x6F] != 0xFF) {
                func_80051B04(PT(a, 3), 0xC, 0x74);
            }
            if (g[0x1CA] >= 5) {
                W_d1fb(PT(a, 2), 0x40) = 0;
            }
            if (g[0x1CF] & 0x10) {
                H(PT(a, 4), 2) = -0x2DC;
                a[6] = 0xA;
            }
            H(a, 0x56) = 0x127;
            a[0x46] = 1;
            break;
        case 3:
        case 4:
            a[0x46] = 1;
            H(a, 0x56) = 0;
            break;
        case 5:
            a[0x46] = 0;
            H(a, 0x56) = 0x400;
            break;
        case 6:
            H(a, 0x56) = -0x2D8;
            a[0xBF] = 0;
            break;
        case 7:
        case 8:
            H(a, 0x56) = 0;
            a[0xBF] = 0;
            break;
        case 9:
            H(a, 0x56) = 0x127;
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
            if (D_800BF922 == 0xFF) {
                a[1] = 1;
                func_800517F8(a);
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
                if (D_800BF8F5 == 0xFF) {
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
        func_800517F8(a);
        break;
    case 2:
        break;
    case 3:
        func_8007A624(a);
        break;
    }
}

void func_801267D4(u8 *a)
{
    s32 s = a[5];
    s32 r;

    switch (s) {
    case 0:
        if (D_800BF8F5 == 0xFF) {
            a[5] = 2;
        } else {
            a[5] = 1;
        }
        break;
    case 1:
        switch (a[6]) {
        case 0:
            if (D_800BF80F != 0) {
                r = 0;
                goto done;
            }
            a[6] = s;
            func_80042354(1, 2);
            func_80040CDC(a, 0, D_8014597C);
            a[0x70] = s;
            break;
        case 1:
            func_80041098(a);
            if (a[0x70] != 0xFF) {
                r = 0;
                goto done;
            }
            a[6] = 0;
            func_80042310();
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
s32 f_AppendWaterTempleActorModelPart(u8 *a0, u16 *src, s32 n, s32 d, s32 e)
{
    s16 buf[7];
    u8 *a = a0;
    s32 i;

    if (D_800ED098 <= 0) {
        return 1;
    }
    for (i = 0; i < 7; i++) {
        if (i < n) {
            buf[i] = *src++;
        } else {
            buf[i] = 0;
        }
    }
    PART(a) = func_8007AAE8();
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
    func_80051B04(PART(a), d, e);
    a[8]++;
    a[9]++;
    return 0;
}

extern u8 D_800BFA3B;
extern s32 D_1F800214;
void f_RunGiantFishCutsceneMode6Motion(u8 *a)
{
    switch (a[5]) {
    case 0:
        if (D_800BFA3B == 0x10) {
            *(s16 *)(a + 0x48) = func_80083F50(0x52E) >> 4;
            *(s16 *)(a + 0x4C) = func_80083E80(-0x52E) >> 4;
            *(s16 *)(a + 0x44) = 0xC00;
            a[5]++;
        }
        break;
    case 1:
        if (*(s16 *)(a + 0x36) < 0x640) {
            func_80041718(D_1F800214, 4, 4);
            func_800440E4(D_800E7E80, 0xB4, 4);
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
        func_800517F8(a);
    }
}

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
    if (a[5] != 0 && (*(u16 *)D_1F80017C & 7) == 0) {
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
    func_800517F8(a);
}

#define B(p, o) (*(u8 *)((u8 *)(p) + (o)))
extern s32 D_800BF880;
extern u8 D_800BFB22;
void f_RunTabooFruitPedestalSequence(u8 *a)
{
    u8 *g = D_800E7E80;
    s16 v[6];
    u8 *e;

    switch (a[5]) {
    case 0:
        if (!(D_800BF880 & 0x3000)) {
            u8 *g2 = D_800E7E80;
            switch (a[6]) {
            case 0:
                if (g2[0x29] != 0 && a[0x5F] != 0) {
                    func_8004ED94(0x51, 0x41);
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
            D_1F800137 = 2;
            g[4] = 4;
            g[5] = 0x21;
            g[6] = 0;
            func_80054D14(g, 2, 4);
        }
        break;
    case 1:
        v[1] = UH(W_d1fb(a, 0xC4), 0x2C);
        v[3] = UH(W_d1fb(a, 0xC4), 0x30);
        v[5] = UH(W_d1fb(a, 0xC4), 0x34);
        func_80027144(W_d1fb(W_d1fb(a, 0xC4), 0x40), v, 0x400, 1);
        func_80074590(0xC, 0, 0);
        func_80027144(W_d1fb(W_d1fb(a, 0xC4), 0x40), v, 0x800, 1);
        func_80074590(0xC, 0, 0);
        func_80027144(W_d1fb(W_d1fb(a, 0xC4), 0x40), v, 0x600, 1);
        func_80074590(0xC, 0, 0);
        func_80027144(W_d1fb(W_d1fb(a, 0xC4), 0x40), v, 0x800, 1);
        func_80074590(0xC, 0, 0);
        func_80027144(W_d1fb(W_d1fb(a, 0xC4), 0x40), v, 0x400, 1);
        func_80074590(0xC, 0, 0);
        func_80027144(W_d1fb(W_d1fb(a, 0xC4), 0x40), v, 0x800, 1);
        func_80074590(0xC, 0, 0);
        func_80027144(W_d1fb(W_d1fb(a, 0xC4), 0x40), v, 0x600, 1);
        func_80074590(0xC, 0, 0);
        func_80027144(W_d1fb(W_d1fb(a, 0xC4), 0x40), v, 0x800, 1);
        func_80074590(0xC, 0, 0);
        W_d1fb(W_d1fb(a, 0xC4), 0x40) = 0;
        H(a, 0x40) = 0x18;
        H(a, 0x44) = 0;
        a[5]++;
        break;
    case 2:
        if (--H(a, 0x40) == -1) {
            H(a, 0x40) = 8;
            a[5]++;
        }
        W_d1fb(g, 0x2C) += H(g, 0x48) * H(a, 0x44);
        W_d1fb(g, 0x34) += H(g, 0x4C) * H(a, 0x44);
        if (H(a, 0x44) < 0x1000) {
            H(a, 0x44) += 0xF0;
        }
        break;
    case 3:
        if (--H(a, 0x40) == -1) {
            H(a, 0x40) = 8;
            a[5]++;
            func_80027144(W_d1fb(W_d1fb(a, 0xC0), 0x40), a + 0x2C, 0x600, 8);
            func_80074590(0xC, 0, 0);
            func_80027144(W_d1fb(W_d1fb(a, 0xC0), 0x40), a + 0x2C, 0x800, 8);
            func_80074590(0xC, 0, 0);
            func_80027144(W_d1fb(W_d1fb(a, 0xC0), 0x40), a + 0x2C, 0xA00, 8);
            func_80074590(0xC, 0, 0);
        }
        break;
    case 4:
        if (--H(a, 0x40) == -1) {
            H(a, 0x40) = 4;
            a[5]++;
            W_d1fb(W_d1fb(a, 0xC0), 0x40) = 0;
            B(W_d1fb(a, 0x10), 4) = 2;
            B(W_d1fb(a, 0x10), 5) = 0;
        }
        break;
    case 5:
        if (--H(a, 0x40) == -1) {
            H(a, 0x40) = 8;
            a[5]++;
            e = func_80072DDC(a, 0, 5, 4);
            if (e != 0) {
                W_d1fb(e, 0x1C) = (s32)D_8004C930;
                H(e, 0x2E) = H(a, 0x2E);
                H(e, 0x32) = H(a, 0x32) - H(a, 0x84) / 2;
                H(e, 0x36) = H(a, 0x36);
                e[3] = 0x27;
            }
        }
        break;
    case 6:
        if (D_800BFB22 != 0) {
            a[5]++;
            func_80040C00(0x72);
            B(W_d1fb(a, 0x10), 4) = 3;
        }
        break;
    case 7:
        if (func_80042728() != 0) {
            D_1F800137 = 0;
            a[4] = 3;
        }
        break;
    }
    func_8007778C(a);
    a[0x29] = 0;
    a[0x5F] = 0;
}

static inline u8 *f39_t(void) {
    return D_800E7E80;
}
void f_RunCrystalPanelWaterTankInstallation(u8 *a) {
    u8 *g;
    u8 *p;
    s16 *q;
    u8 *p1;
    u8 *g2;
    u8 *t;

    if (D_800BF816 == 0) {
        a[4] = 3;
        return;
    }
    switch (a[5]) {
    case 0:
        g = (u8 *)&D_800BF870;
        if (g[0x1CF] & 1) {
            p1 = (u8 *)W_bd21(a,0x10);
            if (p1 != 0) p1[4] = 2;
            a[5]++;
            break;
        }
        if (H(a,0x40) != 0) H(a,0x40)--;
        switch (a[6]) {
        case 0:
            if (!(g[0x1CF] & 0x80)) break;
            if (H(a,0x40) == 0) {
                func_8004ED94(0x6C, 0x41);
                H(a,0x40) = 0x5A;
            }
            p = func_800312D4(0x90D, a + 0x2C, -0x14);
            if (p == 0) break;
            q = (s16 *)(p + 0x50);
            q[0] = HU(a,0x2E);
            q[1] = HU(a,0x32) + 0x96;
            q[2] = HU(a,0x36);
            W_bd21(a,0x10) = (s32)p;
            a[6]++;
            break;
        case 1:
            if (g[0x1CF] & 0x80) break;
            p = (u8 *)W_bd21(a,0x10); p[4] = 2;
            W_bd21(a,0x10) = 0;
            a[6] = 0;
            break;
        }
        break;
    case 1:
        a[1] = 1;
        if (D_800BFA3F & 2) {
            func_800440E4(D_800E7E80, 0x8098, 4);
            a[0xD] |= 4;
            ((u8 *)W_bd21(a,0xC0))[0x3F] = 0xF6;
            func_8004D604(0x9F, 1);
            H(a,0x40) = 0xF;
            a[5]++;
        }
        func_8004BD64(a, 0, W_bd21(f39_t(),0xDC), W_bd21(f39_t(),0xD0), 0);
        break;
    case 2:
        a[1] = 1;
        if (--H(a,0x40) == 0) a[5]++;
        func_8004BD64(a, 0, W_bd21(f39_t(),0xDC), W_bd21(f39_t(),0xD0), 0);
        H(a,0x2E) -= 0x23;
        H(a,0x32) -= 0x1E;
        break;
    case 3:
        a[1] = 1;
        H(a,0x40) = 0x1E;
        H(a,0x50) = -0x3000;
        H(a,0x48) = ((0x2E6D - H(a,0x2E)) << 8) / 30;
        H(a,0x4A) = ((-0xEC0 - H(a,0x32)) << 8) / 30;
        H(a,0x4C) = ((0x168E - H(a,0x36)) << 8) / 30;
        a[5]++;
        break;
    case 4:
        a[1] = 1;
        W_bd21(a,0x2C) += H(a,0x48) << 8;
        W_bd21(a,0x30) += H(a,0x4A) << 8;
        W_bd21(a,0x34) += H(a,0x4C) << 8;
        W_bd21(a,0x30) += H(a,0x50) << 8;
        H(a,0x50) += 0x340;
        if (--H(a,0x40) == 0) {
            func_80074590(0x2C, 0xE, 0);
            g2 = (u8 *)&D_800BF870;
            g2[0x1CF] |= 4;
            H(a,0x2E) = 0x2E6D;
            H(a,0x32) = -0xEC0;
            H(a,0x36) = 0x168E;
            a[5] = 10;
        }
        break;
    case 10:
        func_8007778C(a);
        break;
    }
    if (a[1] != 0) func_800517F8(a);
}

void f_RunRaftGuyCutscenePropDeparture(u8 *a) {
    s16 ang;

    switch (a[5]) {
    case 0:
        func_8007778C(a);
        if (D_800BFA42 != 0x81) break;
        H(a, 0x2E) = 0x3280;
        H(a, 0x32) = -0x1380;
        H(a, 0x36) = 0x1100;
        H(a, 0x58) = 0;
        H(a, 0x54) = 0;
        H(a, 0x56) = 0x51C;
        a[5]++;
        break;
    case 1:
        a[1] = 1;
        if (D_800BFA42 == 0x84) {
            a[5]++;
        }
        if ((D_1F80017C_0fe7 & 7) == 0) {
            H(a, 0x32) -= 0x1E;
            func_8003116C(0x90A, a + 0x2C, -0x14);
            H(a, 0x32) += 0x1E;
        }
        break;
    case 2:
        a[1] = 1;
        ang = -func_80085690((s16)(0x11D7 - HU(a, 0x36)), (s16)(0x30D4 - HU(a, 0x2E)));
        H(a, 0x48) = func_80083F50(ang) >> 4;
        H(a, 0x4C) = -func_80083E80(ang) >> 4;
        H(a, 0x44) = 0x800;
        a[5]++;
        break;
    case 3:
        a[1] = 1;
        W_bd21(a, 0x2C) += H(a, 0x48) * H(a, 0x44);
        W_bd21(a, 0x34) += H(a, 0x4C) * H(a, 0x44);
        if (H(a, 0x2E) <= 0x30D4) {
            a[4] = 3;
        }
        break;
    }
    if (a[1] != 0) {
        func_800517F8(a);
    }
}

typedef struct { u8 pad[0xC0]; u8 *parts[1]; } PartsOwner;
typedef struct { s16 v[4]; } PartInit;
extern PartInit D_801459C4[];
void f_InitializeTooDarkToSeeBarrierProp(PartsOwner *a)
{
    s32 i;
    u8 *q;

    a->pad[8] = 2;
    if (D_800ED098 < a->pad[8]) {
        a->pad[4] = 3;
        return;
    }
    a->pad[9] = 2;
    a->pad[0xD] = 4;
    a->pad[0xB] = 0;
    for (i = 0; i < a->pad[8]; i++) {
        q = func_8007AAE8();
        a->parts[i] = q;
        *(s16 *)(q + 6) = D_801459C4[i].v[0];
        *(s16 *)(a->parts[i] + 0) = D_801459C4[i].v[1];
        *(s16 *)(a->parts[i] + 2) = D_801459C4[i].v[2];
        *(s16 *)(a->parts[i] + 4) = D_801459C4[i].v[3];
        *(s16 *)(a->parts[i] + 8) = 0;
        *(s16 *)(a->parts[i] + 0xA) = 0;
        *(s16 *)(a->parts[i] + 0xC) = 0;
        func_80051B04(a->parts[i], 0xC, i + 0x55);
        a->parts[i][0x3F] = 8;
    }
    *(s16 *)(a->pad + 0x56) = 0x400;
    *(s16 *)(a->pad + 0x54) = 0;
    *(s16 *)(a->pad + 0x58) = 0;
    if (D_800BF922 == 0xFF) {
        a->pad[5] = 2;
        *(s16 *)(a->parts[1] + 8) = -0x700;
    }
}

extern PartInit D_801459D4[];
void f_InitializeTooDarkToSeeRevealProp(PartsOwner *a)
{
    s32 i;
    u8 *q;

    a->pad[8] = 2;
    if (D_800ED098 < a->pad[8]) {
        a->pad[4] = 3;
        return;
    }
    a->pad[9] = 2;
    a->pad[0xD] = 0;
    a->pad[0xB] = 0;
    for (i = 0; i < a->pad[8]; i++) {
        q = func_8007AAE8();
        a->parts[i] = q;
        *(s16 *)(q + 6) = D_801459D4[i].v[0];
        *(s16 *)(a->parts[i] + 0) = D_801459D4[i].v[1];
        *(s16 *)(a->parts[i] + 2) = D_801459D4[i].v[2];
        *(s16 *)(a->parts[i] + 4) = D_801459D4[i].v[3];
        *(s16 *)(a->parts[i] + 8) = 0;
        *(s16 *)(a->parts[i] + 0xA) = 0;
        *(s16 *)(a->parts[i] + 0xC) = 0;
        func_80051B04(a->parts[i], 0xC, i + 0x64);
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
        H(a,0x40) += 8;
        if (H(a,0x40) >= 0x100) {
            H(a,0x40) = 0xFF;
            a[6]++;
        }
        break;
    case 1:
        if (D_800BFA50 == 0x15) a[6] = 2;
        break;
    case 2:
        H(a,0x40) -= 8;
        if (H(a,0x40) <= 0) return 1;
        break;
    }
    c = a[0x40];
    func_8007E9C8((c << 16) | (c << 8) | c, 1, 4);
    return 0;
}
void f_RunTooDarkToSeeRevealSequence(u8 *a) {
    u8 *t = D_800E7E80;
    Rect40 r;
    s32 i;
    s32 v;

    switch (a[5]) {
    case 0:
        H(a,0x40) = 0xC;
        H(a,0x42) = 0;
        a[5]++;
    case 1:
        if (--H(a,0x40) == -1) {
            H(a,0x40) = 0x3C;
            a[5]++;
        }
        return;
    case 2:
        func_8004BD64(a, 0, W_bd21(t,0xDC), W_bd21(t,0xD0), 0);
        H(a,0x36) += 0x14;
        if (--H(a,0x40) == -1) a[5]++;
        break;
    case 3:
        func_8004BD64(a, 0, W_bd21(t,0xDC), W_bd21(t,0xD0), 0);
        H(a,0x36) += 0x14;
        HU(W_bd21(a,0xC4),8) -= 0x40;
        if (H(W_bd21(a,0xC4),8) < -0x6FF) {
            a[5]++;
            f_SpawnTooDarkToSeeCutsceneEffect(a + 0x2C, 0);
            H(a,0x40) = 8;
        }
        break;
    case 4:
        if (--H(a,0x40) == -1) {
            a[5]++;
            f_SpawnTooDarkToSeeCutsceneEffect(a + 0x2C, 1);
            f_SpawnTooDarkToSeeCutsceneEffect(a + 0x2C, 2);
            H(a,0x40) = 8;
        }
        break;
    case 5:
        if (--H(a,0x40) == -1) {
            a[5]++;
            f_SpawnTooDarkToSeeCutsceneEffect(a + 0x2C, 3);
            f_SpawnTooDarkToSeeCutsceneEffect(a + 0x2C, 4);
            f_SpawnTooDarkToSeeCutsceneEffect(a + 0x2C, 5);
            f_SpawnTooDarkToSeeCutsceneEffect(a + 0x2C, 6);
            H(a,0x40) = 8;
        }
        break;
    case 6:
        if (--H(a,0x40) == -1) {
            a[5]++;
            for (i = 7; i < 0x14; i++) f_SpawnTooDarkToSeeCutsceneEffect(a + 0x2C, i);
            H(a,0x40) = 0x5A;
        }
        break;
    case 7:
        if (--H(a,0x40) == -1) {
            a[5]++;
            D_800BFA50 = 0xA;
        }
        break;
    case 8:
        if (D_800BFA50 == 0x14) {
            H(a,0x40) = 0;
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
    func_800517F8(a);
    if (!(D_1F80017C_0fe7 & 3)) {
        if (a[5] < 7) {
            if (++H(a,0x42) >= 6) H(a,0x42) = 0;
        } else {
            H(a,0x42) = 0;
        }
        v = D_80145A64[H(a,0x42)];
        r.w = 0x10;
        r.h = 1;
        r.x = 0x3F0;
        r.y = 0xE7;
        func_80081218(&r, D_801459E4 + v * 32);
    }
}

extern u8 D_800BFA31;
extern M2C_UNK D_801459BC;
extern s8 D_800BF93E;
void func_8011973C();
extern u16 D_1F8000E2;
extern u8 D_800BFA30;
static inline void func_80128C78_inl(u8 *p)
{
    u8 v = D_800BFA31;

    if (v < 4) {
        func_80051B70(p, 0xC, 0x13);
    } else if (v < 7) {
        func_80051B70(p, 0xC, 0x14);
    } else {
        func_80051B70(p, 0xC, 0x15);
    }
    func_800517F8(p);
}
static inline void func_80128D60_inl(u8 *p)
{
    *(s32 *)(p + 0x3C) = D_800ECF80;
    func_80077B38(p, D_801486EC, 0x9);
    p[0xB] = 0x10;
    *(s16 *)(p + 0x5C) = 0;
    *(s16 *)(p + 0x5A) = 0;
    p[0x47] = 0;
    p[8] = 0xF0;
}
static inline void func_80128E30_inl(u8 *p)
{
    func_80051B70(p, 0xC, 0x20);
    if (D_800BF8E2 == 0xFF) {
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
    func_800517F8(a);
}
static inline void func_80128FA4_inl(u8 *p)
{
    func_80051B70(p, 0xC, 0x1F);
    func_800517F8(p);
    if (D_800BF8DF == 0xFF) {
        p[5] = 1;
    }
}
static inline void func_801290DC_inl(void *arg0) {
    if ((D_800BFB22 != 0) || (D_800ED098 < 2)) {
        M2C_FIELD(arg0, s8 *, 4) = 3;
        return;
    }
    func_80051B70(arg0, 0xC, 0x4D);
    f_AppendWaterTempleActorModelPart(arg0, &D_801459BC, 4, 0xC, 0x4E);
    M2C_FIELD(arg0, s8 *, 0) = 1;
    M2C_FIELD(arg0, s16 *, 0x80) = 0xF8;
    M2C_FIELD(arg0, s16 *, 0x82) = 0x1F0;
    M2C_FIELD(arg0, s16 *, 0x84) = 0x220;
    M2C_FIELD(arg0, s16 *, 0x86) = 0x220;
    M2C_FIELD(arg0, s8 *, 0x29) = 0;
    M2C_FIELD(arg0, s8 *, 0x5F) = 0;
    func_8004766C(arg0);
    func_80048750(arg0);
    M2C_FIELD(arg0, u16 *, 0x60) = D_1F8001A0_b0de_1f9a;
    func_800517F8(arg0);
    M2C_FIELD(arg0, s32 *, 0x10) = func_8003116C(0x90B, arg0 + 0x2C, -0x20);
}
static inline void func_8012920C_inl(u8 *p)
{
    if (func_80051B70(p, 0xC, 0x6C) == 0) {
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
    if (func_80051B70(p, 0xC, 0x58) == 0) {
        p[0xD] |= 4;
        (*(u8 **)(p + 0xC0))[0x3F] = 0x1E;
        p[0] = 1;
        *(s16 *)(p + 0x80) = 0x78;
        *(s16 *)(p + 0x82) = 0xF0;
        *(s16 *)(p + 0x84) = 0x1C0;
        *(s16 *)(p + 0x86) = 0x1C0;
        func_800517F8(p);
    }
}
static inline void func_801293B0_inl(u8 *p)
{
    if (func_80051B70(p, 0xC, 0x57) == 0) {
        if (D_800BF928 == 0xFF) {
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
    u8 *t = D_800E7E80;

    if (a[5] == 0) {
        func_8004BD64(a, 0, *(s32 *)(t + 0xDC), *(s32 *)(t + 0xD0), 0);
        if (D_800BFA30 & 1) {
            *(s16 *)(a + 0x2E) = 0x40C9;
            *(s16 *)(a + 0x32) = -0xEB8;
            *(s16 *)(a + 0x36) = 0x10ED;
            a[5]++;
        }
    }
    func_800517F8(a);
    func_8007778C(a);
}
static inline void func_801295C4_inl(u8 *a) {
    if (func_80051B70(a, 0xC, 0x6B) == 0) {
        M2C_FIELD(a, s16 *, 0x56) = 0x4FC;
        M2C_FIELD(a, s16 *, 0x58) = 0;
        M2C_FIELD(a, s16 *, 0x54) = 0;
        M2C_FIELD(a, s16 *, 0x40) = 0;
        M2C_FIELD(a, s32 *, 0x10) = 0;
        if (*(u8 *)&D_800BF93E == 0xFF) {
            a[5] = 10;
            a[0xD] |= 4;
            M2C_FIELD(a, u8 **, 0xC0)[0x3F] = 0xF6;
        }
    }
}
static inline void func_801297E8_inl(u8 *p, s32 k)
{
    *(s32 *)(p + 0x3C) = D_800ECF80;
    func_80077B38(p, D_801486EC, k);
    p[0xD] = 0;
    *(s16 *)(p + 0x5C) = 0;
    p[0xB] = 0x10;
    *(s16 *)(p + 0x5A) = 0;
    p[0x47] = 0;
}
static inline void func_80129960_inl(void *arg0) {
    M2C_FIELD(arg0, s8 *, 0xB) = 0x20;
    M2C_FIELD(arg0, M2C_UNK **, 0x18) = &func_8011973C;
    M2C_FIELD(arg0, s16 *, 0x2E) = 0x3053;
    M2C_FIELD(arg0, s16 *, 0x32) = -0x1116;
    M2C_FIELD(arg0, s16 *, 0x36) = 0x17C3;
    M2C_FIELD(arg0, s16 *, 0x84) = 0xC8;
    M2C_FIELD(arg0, s16 *, 0x80) = 0;
    M2C_FIELD(arg0, s16 *, 0x82) = 0;
    M2C_FIELD(arg0, s16 *, 0x86) = 0x190;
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
    M2C_FIELD(arg0, s8 *, 0) = 1;
    M2C_FIELD(arg0, s16 *, 0x80) = 0x40;
    M2C_FIELD(arg0, s16 *, 0x82) = 0x80;
    M2C_FIELD(arg0, s16 *, 0x84) = 0x190;
    M2C_FIELD(arg0, s16 *, 0x86) = 0x320;
}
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
            func_80051B70(a, 0xC, D_801459AC[a[3]]);
            func_800517F8(a);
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
            if (D_800BF8E2 == 0xFF) {
                a[4] = 3;
            } else {
                func_80051B70(a, 0xC, 0x21);
            }
            break;
        case 8:
            if (D_800BF8E2 == 0xFF) {
                a[4] = 3;
            } else {
                func_80051B70(a, 0xC, 0x22);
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
            if (func_80051B70(a, 0xC, 0x2B) == 0) {
                func_800517F8(a);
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
            if (func_80051B70(a, 0xC, 0x6E) == 0) {
                H(a, 0x58) = 0;
                H(a, 0x56) = 0;
                H(a, 0x54) = 0;
            }
            break;
        case 21:
            if (func_80051B70(a, 0xC, 0x6D) == 0) {
                H(a, 0x58) = 0;
                H(a, 0x56) = 0;
                H(a, 0x54) = 0;
            }
            break;
        case 22:
            func_801297E8_inl(a, 5);
            break;
        case 23:
            if (D_800BFA42 != 0) {
                a[4] = 3;
            } else {
                func_80051B70(a, 0xC, 0x6C);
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
            func_800778E4(a, (s16)(D_1F8000E2 - H(a, 0x32)));
            break;
        case 5:
            {
                u8 d = D_800BFA4E;
                s32 one = 1;
                u8 *r = *(u8 **)(a + 0x10);
                if (d == one) {
                    func_8004D4C4(0x54, one);
                    func_8004B0D8(a);
                    a[4] = 3;
                } else {
                    func_8004BD64(a, 0, *(s32 *)(r + 0xD8), *(s32 *)(r + 0xCC), 0);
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
                func_800517F8(a);
                break;
            }
            break;
        case 11:
            if (D_800BF816 == 0) {
                a[4] = 3;
            } else if (func_8007778C(a) != 0) {
                func_800517F8(a);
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
            func_8007778C(a);
            break;
        case 17:
            func_80129424_inl(a);
            break;
        case 18:
            if ((D_800BFA32 >> H(a, 0x60)) & 1) {
                a[4] = 3;
            } else {
                a[1] = 1;
                func_8004DAEC(a);
                H(a, 0x2E) += 0x20;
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
                func_800517F8(a);
            }
            break;
        case 21:
            a[1] = 1;
            func_800517F8(a);
            break;
        case 22:
            s = a[5];
            a[1] = 1;
            switch (s) {
            case 0:
                {
                    u8 *t = D_800E7E80;
                    func_8004BD64(a, 0, *(s32 *)(t + 0xDC), *(s32 *)(t + 0xD0), 0);
                }
                break;
            case 1:
                {
                    u8 *q = *(u8 **)(a + 0x10);
                    H(a, 0x2E) = (*(s32 *)(*(u8 **)(q + 0xD0) + 0x2C) + *(s32 *)(*(u8 **)(q + 0xDC) + 0x2C)) / 2;
                    H(a, 0x32) = (*(s32 *)(*(u8 **)(q + 0xD0) + 0x30) + *(s32 *)(*(u8 **)(q + 0xDC) + 0x30)) / 2 - 0x28;
                    H(a, 0x36) = (*(s32 *)(*(u8 **)(q + 0xD0) + 0x34) + *(s32 *)(*(u8 **)(q + 0xDC) + 0x34)) / 2;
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
            g = (u8 *)&D_800BF870;
            if (g[0xB2] == 0xFF) {
                switch (a[5]) {
                case 0:
                    if (g[0x1E0] >= 0x1E) {
                        a[5] = 1;
                        func_80074590(0x1A, 0x1B, 0);
                    }
                    break;
                case 1:
                    H(*(u8 **)(a + 0xC4), 8) -= 0x40;
                    if (H(*(u8 **)(a + 0xC4), 8) < -0x6FF) {
                        a[5]++;
                        g[0x1E0] = 0x1F;
                    }
                    break;
                case 2:
                    break;
                }
                a[1] = 1;
                func_800517F8(a);
            }
            break;
        case 26:
            f_RunTooDarkToSeeRevealSequence(a);
            break;
        case 27:
            if (D_800BF8E3 == 0xFF) {
                a[4] = 3;
            } else {
                a[1] = 1;
                func_80077EBC(a);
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

void func_80128BF8(u8 *p)
{
    func_80051B70(p, 0xC, D_801459AC[p[3]]);
    func_800517F8(p);
}

s32 func_800778E4(void *, s16);
s32 func_80128C40(u8 *a0)
{
    return func_800778E4(a0, D_1F8000E2 - *(u16 *)(a0 + 0x32));
}

void func_80128C78(u8 *p)
{
    u8 v = D_800BFA31;

    if (v < 4) {
        func_80051B70(p, 0xC, 0x13);
    } else if (v < 7) {
        func_80051B70(p, 0xC, 0x14);
    } else {
        func_80051B70(p, 0xC, 0x15);
    }
    func_800517F8(p);
}

s32 func_80128CE4(u8 *a0)
{
    return func_800778E4(a0, D_1F8000E2 - *(u16 *)(a0 + 0x32));
}

void f_UpdateWaterTempleQuestPropActor();
u8 *func_80128D1C(void *a0)
{
    u8 *r = func_80072DDC(a0, 0x80, 3, 0x10);

    if (r) {
        *(void **)(r + 0x1C) = f_UpdateWaterTempleQuestPropActor;
        r[3] = 5;
    }
    return r;
}

void func_80128D60(u8 *p)
{
    *(s32 *)(p + 0x3C) = D_800ECF80;
    func_80077B38(p, D_801486EC, 0x9);
    p[0xB] = 0x10;
    *(s16 *)(p + 0x5C) = 0;
    *(s16 *)(p + 0x5A) = 0;
    p[0x47] = 0;
    p[8] = 0xF0;
}

void func_80128DB8(void *arg0) {
    void *temp_v1;

    temp_v1 = M2C_FIELD(arg0, void **, 0x10);
    if (D_800BFA4E == 1) {
        func_8004D4C4(0x54, 1);
        func_8004B0D8(arg0);
        M2C_FIELD(arg0, s8 *, 4) = 3;
        return;
    }
    func_8004BD64(arg0, 0, M2C_FIELD(temp_v1, s32 *, 0xD8), M2C_FIELD(temp_v1, s32 *, 0xCC), 0);
    M2C_FIELD(arg0, s8 *, 1) = 1;
}

void func_80128E30(u8 *p)
{
    func_80051B70(p, 0xC, 0x20);
    if (D_800BF8E2 == 0xFF) {
        p[5] = 10;
    } else {
        *(s16 *)(p + 0x2E) = 0x3FC;
        *(s16 *)(p + 0x36) = 0x7F0;
    }
}

void func_80128E88(u8 *p)
{
    if (D_800BF8E2 == 0xFF) {
        p[4] = 3;
    } else {
        func_80051B70(p, 0xC, 0x21);
    }
}

void func_80128EC8(u8 *p)
{
    if (D_800BF8E2 == 0xFF) {
        p[4] = 3;
    } else {
        func_80051B70(p, 0xC, 0x22);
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
    func_800517F8(a);
}

void func_80128FA4(u8 *p)
{
    func_80051B70(p, 0xC, 0x1F);
    func_800517F8(p);
    if (D_800BF8DF == 0xFF) {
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
        func_800517F8(p);
        break;
    }
}

void D_8004C930();
u8 *func_80129050(u8 *a) {
    u8 *p = func_80072DDC(a, 0, 5, 4);

    if (p != NULL) {
        M2C_FIELD(p, void **, 0x1C) = D_8004C930;
        M2C_FIELD(p, s16 *, 0x2E) = M2C_FIELD(a, u16 *, 0x2E);
        M2C_FIELD(p, s16 *, 0x32) = M2C_FIELD(a, u16 *, 0x32) - M2C_FIELD(a, s16 *, 0x84) / 2;
        M2C_FIELD(p, s16 *, 0x36) = M2C_FIELD(a, u16 *, 0x36);
        p[3] = 39;
    }
    return p;
}

void func_801290DC(void *arg0) {
    if ((D_800BFB22 != 0) || (D_800ED098 < 2)) {
        M2C_FIELD(arg0, s8 *, 4) = 3;
        return;
    }
    func_80051B70(arg0, 0xC, 0x4D);
    f_AppendWaterTempleActorModelPart(arg0, &D_801459BC, 4, 0xC, 0x4E);
    M2C_FIELD(arg0, s8 *, 0) = 1;
    M2C_FIELD(arg0, s16 *, 0x80) = 0xF8;
    M2C_FIELD(arg0, s16 *, 0x82) = 0x1F0;
    M2C_FIELD(arg0, s16 *, 0x84) = 0x220;
    M2C_FIELD(arg0, s16 *, 0x86) = 0x220;
    M2C_FIELD(arg0, s8 *, 0x29) = 0;
    M2C_FIELD(arg0, s8 *, 0x5F) = 0;
    func_8004766C(arg0);
    func_80048750(arg0);
    M2C_FIELD(arg0, u16 *, 0x60) = (u16) *(u16 *)0x1F8001A0;
    func_800517F8(arg0);
    M2C_FIELD(arg0, s32 *, 0x10) = func_8003116C(0x90B, arg0 + 0x2C, -0x20);
}

u8 *func_801291BC(void *a0)
{
    u8 *r = func_80072DDC(a0, 1, 3, 0x10);

    if (r) {
        *(void **)(r + 0x1C) = f_UpdateWaterTempleQuestPropActor;
        r[3] = 0xB;
        r[0x28] |= 0x80;
    }
    return r;
}

void func_8012920C(u8 *p)
{
    if (func_80051B70(p, 0xC, 0x6C) == 0) {
        *(s16 *)(p + 0x56) = 0xACD;
        *(s16 *)(p + 0x58) = 0xC5C;
        *(s16 *)(p + 0x2E) = 0x224D;
        *(s16 *)(p + 0x32) = -0x1580;
        *(s16 *)(p + 0x54) = 0;
        *(s16 *)(p + 0x36) = 0x325E;
    }
}

void func_80129268(void *arg0) {
    if (D_800BF816 == 0) {
        M2C_FIELD(arg0, s8 *, 4) = 3;
        return;
    }
    if (func_8007778C(arg0) != 0) {
        func_800517F8(arg0);
    }
}

void func_801292B8(void *a)
{
    if (func_80051B70(a, 0xC, 0x2B) == 0) {
        func_800517F8(a);
    }
}

void func_801292F4(void *arg0) {
    M2C_FIELD(arg0, s8 *, 1) = 1;
}

void func_80129300(u8 *p)
{
    if (func_80051B70(p, 0xC, 0x58) == 0) {
        p[0xD] |= 4;
        (*(u8 **)(p + 0xC0))[0x3F] = 0x1E;
        p[0] = 1;
        *(s16 *)(p + 0x80) = 0x78;
        *(s16 *)(p + 0x82) = 0xF0;
        *(s16 *)(p + 0x84) = 0x1C0;
        *(s16 *)(p + 0x86) = 0x1C0;
        func_800517F8(p);
    }
}

void func_80129374(void) {
    func_8007778C();
}

void func_80129394(void *arg0) {
    M2C_FIELD(arg0, s16 *, 0x2E) = 0x40C9;
    M2C_FIELD(arg0, s16 *, 0x32) = -0xEB8;
    M2C_FIELD(arg0, s16 *, 0x36) = 0x10ED;
}

void func_801293B0(u8 *p)
{
    if (func_80051B70(p, 0xC, 0x57) == 0) {
        if (D_800BF928 == 0xFF) {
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
    u8 *t = D_800E7E80;

    if (a[5] == 0) {
        func_8004BD64(a, 0, *(s32 *)(t + 0xDC), *(s32 *)(t + 0xD0), 0);
        if (D_800BFA30 & 1) {
            *(s16 *)(a + 0x2E) = 0x40C9;
            *(s16 *)(a + 0x32) = -0xEB8;
            *(s16 *)(a + 0x36) = 0x10ED;
            a[5]++;
        }
    }
    func_800517F8(a);
    func_8007778C(a);
}

void func_801294B4(s16 a0)
{
    u8 *r = func_80072DDC(0, 0, 3, 0x10);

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
    *(s32 *)(p + 0x3C) = D_800ECF80;
    func_80077B38(p, D_801486EC, 0xC);
    p[0xD] = 0;
    *(s16 *)(p + 0x5C) = 0;
    p[0xB] = 0x10;
    *(s16 *)(p + 0x5A) = 0;
    p[0x47] = 0;
}

void func_8012955C(void *arg0) {
    if (((s32) D_800BFA32 >> M2C_FIELD(arg0, s16 *, 0x60)) & 1) {
        M2C_FIELD(arg0, s8 *, 4) = 3;
        return;
    }
    M2C_FIELD(arg0, s8 *, 1) = 1;
    func_8004DAEC(arg0);
    M2C_FIELD(arg0, u16 *, 0x2E) = (u16) (M2C_FIELD(arg0, u16 *, 0x2E) + 0x20);
}

void func_801295C4(u8 *a) {
    if (func_80051B70(a, 0xC, 0x6B) == 0) {
        M2C_FIELD(a, s16 *, 0x56) = 0x4FC;
        M2C_FIELD(a, s16 *, 0x58) = 0;
        M2C_FIELD(a, s16 *, 0x54) = 0;
        M2C_FIELD(a, s16 *, 0x40) = 0;
        M2C_FIELD(a, s32 *, 0x10) = 0;
        if (*(u8 *)&D_800BF93E == 0xFF) {
            a[5] = 10;
            a[0xD] |= 4;
            M2C_FIELD(a, u8 **, 0xC0)[0x3F] = 0xF6;
        }
    }
}

u8 *f_SpawnRoundCogGateLinkedProp(void *a0)
{
    u8 *r = func_80072DDC(a0, 1, 3, 0x10);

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
    if (func_80051B70(p, 0xC, 0x6E) == 0) {
        *(s16 *)(p + 0x58) = 0;
        *(s16 *)(p + 0x56) = 0;
        *(s16 *)(p + 0x54) = 0;
    }
}

void func_801296E0(void *arg0) {
    if (D_800BFA3A == 0xB) {
        M2C_FIELD(arg0, s8 *, 4) = 3;
        return;
    }
    M2C_FIELD(arg0, s8 *, 1) = 1;
    func_800517F8();
}

void func_80129720(u8 *a)
{
    if (func_80051B70(a, 0xC, 0x6D) == 0) {
        *(s16 *)(a + 0x58) = 0;
        *(s16 *)(a + 0x56) = 0;
        *(s16 *)(a + 0x54) = 0;
    }
}

void func_80129760(void *arg0) {
    M2C_FIELD(arg0, s8 *, 1) = 1;
    func_800517F8();
}

u8 *func_80129784(void *a0)
{
    u8 *r = func_80072DDC(0, 0, 3, 0x10);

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
    *(s32 *)(p + 0x3C) = D_800ECF80;
    func_80077B38(p, D_801486EC, 5);
    p[0xD] = 0;
    *(s16 *)(p + 0x5C) = 0;
    p[0xB] = 0x10;
    *(s16 *)(p + 0x5A) = 0;
    p[0x47] = 0;
}

#define F32(p, o) M2C_FIELD(p, s32 *, o)
#define FP(p, o) (*(u8 **)((u8 *)(p) + (o)))
void func_8012983C(u8 *a) {
    u8 *e;
    u8 *g;

    a[1] = 1;
    switch (a[5]) {
    case 0:
        g = D_800E7E80;
        func_8004BD64(a, 0, FP(g, 0xDC), FP(g, 0xD0), 0);
        break;
    case 1:
        e = FP(a, 0x10);
        F16(a, 0x2E) = (F32(FP(e, 0xD0), 0x2C) + F32(FP(e, 0xDC), 0x2C)) / 2;
        F16(a, 0x32) = (F32(FP(e, 0xD0), 0x30) + F32(FP(e, 0xDC), 0x30)) / 2 - 0x28;
        F16(a, 0x36) = (F32(FP(e, 0xD0), 0x34) + F32(FP(e, 0xDC), 0x34)) / 2;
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
        func_80051B70(p, 0xC, 0x6C);
    }
}

void func_80129960(void *arg0) {
    M2C_FIELD(arg0, s8 *, 0xB) = 0x20;
    M2C_FIELD(arg0, M2C_UNK **, 0x18) = &func_8011973C;
    M2C_FIELD(arg0, s16 *, 0x2E) = 0x3053;
    M2C_FIELD(arg0, s16 *, 0x32) = -0x1116;
    M2C_FIELD(arg0, s16 *, 0x36) = 0x17C3;
    M2C_FIELD(arg0, s16 *, 0x84) = 0xC8;
    M2C_FIELD(arg0, s16 *, 0x80) = 0;
    M2C_FIELD(arg0, s16 *, 0x82) = 0;
    M2C_FIELD(arg0, s16 *, 0x86) = 0x190;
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
    u8 *g = (u8 *)&D_800BF870;

    if (g[0xB2] != 0xFF) {
        return;
    }
    switch (a[5]) {
    case 0:
        if (g[0x1E0] >= 0x1E) {
            a[5] = 1;
            func_80074590(0x1A, 0x1B, 0);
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
    func_800517F8(a);
}

void func_80129B40(void *arg0) {
    M2C_FIELD(arg0, s8 *, 0) = 1;
    M2C_FIELD(arg0, s16 *, 0x80) = 0x40;
    M2C_FIELD(arg0, s16 *, 0x82) = 0x80;
    M2C_FIELD(arg0, s16 *, 0x84) = 0x190;
    M2C_FIELD(arg0, s16 *, 0x86) = 0x320;
}

void func_80129B6C(void *arg0) {
    if (D_800BF8E3 == 0xFF) {
        M2C_FIELD(arg0, s8 *, 4) = 3;
        return;
    }
    M2C_FIELD(arg0, s8 *, 1) = 1;
    func_80077EBC();
}

extern s16 D_1F800164_6889_91dd;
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
#define T2_lddp(r0) __asm__ volatile("mtc2 %0, $8" : : "r"(r0))
#define T2_ldrgb(r0) __asm__ volatile("mtc2 %0, $6" : : "r"(r0))
#define T2_dpcs() __asm__ volatile("nop; nop; .word 0x4A780010")
#define T2_strgb(r0) __asm__ volatile("swc2 $22, 0( %0 )" : : "r"(r0) : "memory")
u32 *func_80129BAC(u32 *f, u32 *ot, s32 n, s32 dp)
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
                    T2_stsz3(&D_1F80008C_f832);
                    mode = (c >> 24) & 3;
                    switch (mode) {
                    case 1:
                    case 3:
                        if (D_1F800084 > D_1F800088) {
                            b = D_1F80008C_f832;
                            if (b < D_1F800084) {
                                b = D_1F800084;
                            }
                            *otz = b >> 2;
                        } else {
                            b = D_1F80008C_f832;
                            if (b < D_1F800088) {
                                b = D_1F800088;
                            }
                            *otz = b >> 2;
                        }
                        break;
                    case 2:
                        if (D_1F800084 < D_1F800088) {
                            b = D_1F80008C_f832;
                            if (D_1F800084 < b) {
                                b = D_1F800084;
                            }
                            *otz = b >> 2;
                        } else {
                            b = D_1F80008C_f832;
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
                            d0 = func_80078240(((s16 *)f)[8] - D_1F800160_71b4, ((s16 *)f)[9] - D_1F800162, ((s16 *)f)[10] - D_1F800164_6889_91dd) * 2;
                            d1 = func_80078240(((s16 *)f)[12] - D_1F800160_71b4, ((s16 *)f)[13] - D_1F800162, ((s16 *)f)[11] - D_1F800164_6889_91dd) * 2;
                            d2 = func_80078240(((s16 *)f)[14] - D_1F800160_71b4, ((s16 *)f)[15] - D_1F800162, ((s16 *)f)[16] - D_1F800164_6889_91dd) * 2;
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
extern void *D_800BF544_ff0c;
extern void *D_800BF544_ff0c;
extern void *D_800BF544_ff0c;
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
u32 *func_8012A06C(u32 *f, u32 *ot, s32 n, s32 dp)
{
    s32 rgb;
    T2PolyGT4 *p = D_800BF544_ff0c;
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
                        T2_stsz2(&D_1F80008C_f832);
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
                            if (b < D_1F80008C_f832) {
                                b = D_1F80008C_f832;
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
                            if (D_1F80008C_f832 < b) {
                                b = D_1F80008C_f832;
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
    D_800BF544_ff0c = p;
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

extern u8 D_800BF918;
extern u8 D_80145A6C;
extern u8 D_80145A6D;
extern u16 D_80145A6E;
extern Mat D_1F8000F8;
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
    gte_SetRotMatrix(&D_1F8000F8);
    gte_SetTransMatrix(&D_1F8000F8);
    i = (u16 *)(a + 0x10);
    if (D_800BF873) {
        end = (u16 *)(a + 0x10 + a[6] * 2);
        tbl = *(u32 **)(a + 0xC);
        ot = D_800ED8C8;
        gte_ldfcdir(0, 0, 0);
        for (; i < end; i++) {
            m = tbl + *i;
            w = *m;
            func_8012A06C(func_80129BAC(m + 1, ot, w & 0xFFFF, 0), ot, w >> 16, 0);
        }
    } else {
        end = (u16 *)(a + 0x10 + a[6] * 2);
        tbl = *(u32 **)(a + 0xC);
        ot_f = D_800ED8C8;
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

extern s16 D_1F800160_d288_1b66;
extern s16 *D_1F80028C;
void func_8012A9DC(u32 *a0, void *a1)
{
    u32 *s1;
    s32 s0;
    u32 w;
    s16 *o;

    s1 = a0;
    a0 += 4;

    if (D_800BF873) {
        o = (s16 *)D_1F80028C;
        { s32 x = o[0x17]; s32 y = o[0x19]; s32 z = o[0x1B]; s0 = func_80078240(x - D_1F800160_d288_1b66, y - D_1F800162, z - D_1F800164_6889_91dd) << 1; }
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

    if (D_800BF873) {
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
extern T2CamD0 D_1F8000D0_3bb0;
extern s32 D_800A3F90;
extern s32 D_800A3F94;
extern u16 *D_800ECFA4_f863;
extern u16 *D_800ECF78;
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

    if (D_800BF871 < 9) {
        k = 0;
    } else if (D_800BF871 < 18) {
        k = 1;
    } else {
        k = 2;
    }
    switch (k) {
    case 0:
        *(u16 **)(a + 0xC) = D_800ECF78;
        break;
    case 1:
        *(u16 **)(a + 0xC) = D_800ECF78;
        break;
    case 2:
        *(u16 **)(a + 0xC) = D_800ECF78;
        break;
    }
    c = &D_1F8000D0_3bb0;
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
    r = func_80083E80(ang);
    v1.vx = v0.vx + ((r * D_800A3F90) >> 12);
    v1.vy = v0.vy + ((func_80083F50(ang) * D_800A3F90) >> 12);
    ang = (D_800A3F94 - (s16)c->ry) & 0xFFF;
    v2.vx = v0.vx + ((func_80083E80(ang) * D_800A3F90) >> 12);
    v2.vy = v0.vy + ((func_80083F50(ang) * D_800A3F90) >> 12);
    v0.vx -= (func_80083E80(-(s16)c->ry) * 1600) >> 12;
    v0.vy -= (func_80083F50(-(s16)c->ry) * 1600) >> 12;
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
    func_8012AEC0(a, &v0, &v1, &v2);
}

#define GH(p, o) (*(s16 *)((u8 *)(p) + (o)))
typedef struct { u8 pad[0x10]; u16 cells[1]; } GridCellList;
static inline void tri_span_8012AEC0(u8 *a, s32 y, s32 l, s32 r) {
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
    u16 *p = D_800ECF78;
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
extern u8 D_800BF8F4;
extern u8 D_800BFA47;
void f_UpdateNishikiTempleBirdActor(u8 *a)
{
    u8 *g;
    s16 r;

    switch (a[4]) {
    case 0:
        g = D_800ECF58;
        if (func_800519E0(a, 0xF, *(s32 *)(g + 0x90), D_8014184C) != 0) {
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
            func_80077E20(a, 0x40, 0x80, 0x8A);
        } else {
            func_80077E20(a, 0x8A, 0x60, 0x50);
        }
        *(s16 *)(a + 0x56) = 0x800;
        *(s16 *)(a + 0xBC) = 0x800;
        *(s16 *)(a + 0xBA) = 0x800;
        *(s16 *)(a + 0xB8) = 0x800;
        func_80077C40(a, D_80149D08, 1);
        *(s16 *)(a + 0x54) = 0;
        *(s16 *)(a + 0x58) = 0;
        *(s16 *)(a + 0x40) = a[3] << 4;
        func_800518FC(a);
        if (a[3] == 0 && D_800BF8F4 != 0xFF) {
            a[5] = 1;
        }
        *(s16 *)(a + 0x62) = *(s16 *)(a + 0x32);
        break;
    case 1:
        a[1] = 1;
        func_80077E7C(a);
        r = func_80076D68(a);
        *(s16 *)(a + 0x60) = r;
        switch (a[5]) {
        case 0:
            if (D_800BFA4E == 10) {
                a[5] = 2;
                a[6] = 0;
                *(s16 *)(a + 0x40) = func_8009A450() & 0xF;
                break;
            }
            switch (a[6]) {
            case 0:
                if (--*(s16 *)(a + 0x40) > 0) {
                    break;
                }
                if (func_8009A450() & 1) {
                    func_80077CFC(a, D_80149D08, 2, 2);
                    *(s16 *)(a + 0x40) = ((func_8009A450() >> 3) & 3) + 1;
                    a[6]++;
                } else {
                    *(s16 *)(a + 0x40) = func_8009A450() & 0xFF;
                }
                break;
            case 1:
                if (r == 1) {
                    if (--*(s16 *)(a + 0x40) > 0) {
                        break;
                    }
                    func_80077CFC(a, D_80149D08, 1, 2);
                    *(s16 *)(a + 0x40) = func_8009A450() & 0xFF;
                    a[6] = 0;
                }
                break;
            }
            break;
        case 1:
            if (D_1F800137 == 0) {
                D_800BFA47 = 0x81;
                func_80040C00(0x40);
                a[5] = 0;
            }
            break;
        case 2:
            func_80076D68(a);
            switch (a[6]) {
            case 0:
                if (--*(s16 *)(a + 0x40) > 0) {
                    break;
                }
                func_80077CFC(a, D_80149D08, 0, 4);
                a[6]++;
                break;
            case 1:
                *(s16 *)(a + 0x32) -= 6;
                if (*(s16 *)(a + 0x32) <= *(s16 *)(a + 0x62) - 0x40) {
                    *(s16 *)(a + 0x32) = *(s16 *)(a + 0x62) - 0x40;
                }
                if (D_800BFA4E == 0xF) {
                    *(s16 *)(a + 0x40) = func_8009A450() & 0xF;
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
                    func_80077CFC(a, D_80149D08, 1, 8);
                }
                break;
            }
            break;
        }
        func_800518FC(a);
        break;
    case 2:
        break;
    case 3:
        func_8007A624(a);
        break;
    }
}

typedef struct { s16 x0; s16 id; u8 k; u8 p5; s16 v6; s16 v8; } Entry10;
extern Entry10 D_80145AA0[];
void f_UpdateLastEvilPigAccessActor();
u8 *f_SpawnLastEvilPigAccessActorFromTable(u8 *a, s32 i)
{
    Entry10 *t = D_80145AA0;
    Entry10 *e = &t[i];
    u8 *p;

    if (func_8004D7EC(e->id, 1)) {
        return NULL;
    }
    p = func_80072DDC(a, 2, 2, 8);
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

extern u8 D_800BFAD1;
static inline void EvilTalk(u8 *a)
{
    u8 *g = D_800BF808;

    if (g[0xE] != 0 && g[0xF] == H(a, 0x6A)) {
        if (a[0x28] & 0x80) {
            a[1] = 1;
            func_80077E7C(a);
            func_800517F8(a);
        }
    } else if (!(a[0x28] & 0x80) && func_8007778C(a) != 0) {
        func_800517F8(a);
    }
}
void f_UpdateLastEvilPigAccessActor(u8 *a)
{
    switch (a[4]) {
    case 0:
        if (func_80040410(a, a[3]) != 0) {
            H(a, 0x80) = 0x40;
            H(a, 0x82) = 0x80;
            a[4] = 1;
            a[0] = 1;
            H(a, 0x84) = 0x96;
            H(a, 0x86) = 0x96;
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
            func_8003FFCC(a);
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
            if (a[3] == 0 && D_800BFAD1 == 0) {
                func_80040B48(0x38);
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
        func_8007A624(a);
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
        g = D_800ECF58;
        if (func_800519E0(a, 0xF, *(s32 *)(g + 0x3C), D_80145AAC) != 0) {
            break;
        }
        *(s32 *)(a + 0x3C) = *(s32 *)(g + 0x8C);
        func_80040CDC(a, D_8001B4DC, D_800A3D18);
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
            func_80041718(a, 8, 0);
        } else {
            *(s16 *)(a + 0x56) = 0x400;
            *(s16 *)(a + 0x2E) = 0x4661;
            *(s16 *)(a + 0x32) = -0x1B34;
            *(s16 *)(a + 0x36) = 0x10D0;
            func_80041718(a, 5, 0);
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
                func_8007778C(a);
                if (D_800BFA46 & 0x40) {
                    func_80040D68(a, D_80145B34);
                    a[0x70] = 2;
                    a[5]++;
                }
                break;
            case 1:
                a[1] = 1;
                func_80077E7C(a);
                func_80041098(a);
                if (a[0x70] == 0xFF) {
                    a[3] = 1;
                    a[5] = 0;
                }
                break;
            }
            func_8004190C(a);
            break;
        case 1:
            switch (a[5]) {
            case 0:
                func_8007778C(a);
                if (a[0x2B] == 3) {
                    func_80042354(1, 3);
                    func_80040D68(a, D_800A3CF0);
                    a[0x70] = 2;
                    a[6] = 0;
                    a[5] = 1;
                }
                break;
            case 1:
                a[1] = 1;
                func_80077E7C(a);
                func_80041098(a);
                if (a[0x70] == 0xFF) {
                    switch (a[6]) {
                    case 0:
                        a[0x7A] = 0x13;
                        func_80040D68(a, D_80145B24);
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

s32 func_8012BF5C(u8 *a)
{
    s32 s = a[5];

    switch (s) {
    case 0:
        func_8007778C(a);
        if (D_800BFA46 & 0x40) {
            func_80040D68(a, D_80145B34);
            a[0x70] = 2;
            a[5]++;
        }
        break;
    case 1:
        a[1] = 1;
        func_80077E7C(a);
        func_80041098(a);
        if (a[0x70] == 0xFF) {
            a[3] = 1;
            a[5] = 0;
        }
        break;
    }
    return func_8004190C(a);
}

void func_8012C018(u8 *a) {
    switch (a[5]) {
    case 0:
        func_8007778C(a);
        if (a[0x2B] == 3) {
            func_80042354(1, 3);
            func_80040D68(a, D_800A3CF0);
            a[0x70] = 2;
            a[6] = 0;
            a[5] = 1;
        }
        break;
    case 1:
        a[1] = 1;
        func_80077E7C(a);
        func_80041098(a);
        if (a[0x70] == 0xFF) {
            switch (a[6]) {
            case 0:
                a[0x7A] = 0x13;
                func_80040D68(a, D_80145B24);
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
    func_8004190C(a);
}

extern u8 D_80145BC0[];
extern u8 D_80145C50[];
extern u8 D_80145C88[];
extern u8 D_80145D08[];
extern u8 D_80145D50[];
void f_RunNishikiBirdNestInteraction(u8 *a)
{
    u8 *g;

    switch (a[5]) {
    case 0:
        g = (u8 *)&D_800BF870;
        if (g[0x84] == 0xFF) {
            a[5] = 1;
            g[1] = 0x12;
            break;
        }
        switch (a[6]) {
        case 0:
            if (a[0x2B] == 3) {
                a[6] = 1;
                func_80042354(1, 3);
            }
            break;
        case 1:
            a[6] = 2;
            if (g[0x84] == 0) {
                func_80040CDC(a, D_8001B4DC, D_80145BC0);
            } else {
                func_80040CDC(a, D_8001B4DC, D_80145C50);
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
        break;
    case 1:
        switch (a[6]) {
        case 0:
            if (a[0x2B] == 3) {
                a[6] = 1;
                func_80042354(1, 3);
            }
            break;
        case 1:
            a[6] = 2;
            if (D_800BF938 == 0) {
                func_80040CDC(a, D_8001B4DC, D_80145C88);
            } else {
                func_80040CDC(a, D_8001B4DC, D_80145D08);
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
        break;
    case 2:
        switch (a[6]) {
        case 0:
            if (a[0x2B] == 3) {
                a[6] = 1;
                func_80042354(1, 3);
            }
            break;
        case 1:
            a[6] = 2;
            func_80040CDC(a, D_8001B4DC, D_80145D50);
            a[0x70] = 1;
            break;
        case 2:
            func_80041098(a);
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
s32 f_RunNishikiBirdServantInteraction(u8 *a) {
    u8 *g;
    s32 n;

    switch (a[6]) {
    case 0:
        if (a[0x2B] == 3) {
            a[6]++;
            func_80042354(1, 3);
        }
        break;
    case 1:
        a[6] = 2;
        g = (u8 *)&D_800BF870;
        if (g[0x1DE] < 0x28) {
            func_80040CDC(a, D_8001B4DC, D_80145EC0);
        } else {
            func_80040CDC(a, D_8001B4DC, D_80145EE0);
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
        func_80041098(a);
        if (a[0x70] == 0xFF) {
            func_80042310();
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
        func_80040CDC(a, D_8001B4DC, D_80145E80);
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
void f_UpdateNishikiBirdNestActor(u8 *a)
{
    u8 *g;
    u8 *st;

    switch (a[4]) {
    case 0:
        g = D_800ECF58;
        if (func_800519E0(a, 0xF, *(s32 *)(g + 0x3C), D_80145AAC) != 0) {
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
            st = (u8 *)&D_800BF870;
            if (st[0x1DE] >= 3) {
                a[5] = 2;
                *(s16 *)(a + 0x56) = 0xD00;
                func_80077C40(a, D_8001B4DC, 6);
            } else {
                a[5] = 0;
                if (st[1] == 0x10 || st[0x84] == 0xFF) {
                    *(s16 *)(a + 0x56) = 0xF00;
                } else {
                    *(s16 *)(a + 0x56) = 0x800;
                }
                func_80077C40(a, D_8001B4DC, 5);
            }
        } else {
            if (D_800BFA48 == 0) {
                func_80051B04(*(u8 **)(a + 0xEC), 0xF, 0xF);
                func_80051B04(*(u8 **)(a + 0xF0), 0xF, 0x10);
            } else if (D_800BFA48 == 1) {
                func_80051B04(*(u8 **)(a + 0xEC), 0xF, 0x13);
                func_80051B04(*(u8 **)(a + 0xF0), 0xF, 0x14);
            } else {
                func_80051B04(*(u8 **)(a + 0xEC), 0xF, 0x11);
                func_80051B04(*(u8 **)(a + 0xF0), 0xF, 0x12);
            }
            if (D_800BF938 != 0xFF) {
                a[5] = 0;
            } else {
                a[5] = 1;
                *(s16 *)(a + 0x2E) = 0x373D;
                *(s16 *)(a + 0x32) = -0x22D0;
                *(s16 *)(a + 0x36) = 0x1784;
            }
            *(s16 *)(a + 0x56) = 0x800;
            func_80077C40(a, D_8001B4DC, 5);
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

extern s8 D_800E807E;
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
            func_80040CDC(a, D_8001B4DC, D_80145E80);
            a[0x70] = s;
            break;
        case 2:
            func_80041098(a);
            if (a[0x70] != 0xFF) {
                r = 0;
                goto done;
            }
            a[6] = 0;
            func_80042310();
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
extern u8 D_800A3D90_b2d8[];
extern u8 D_80145EF8[];
void f_AdvanceStarvingTravelerResponseScript(u8 *a);
void f_FinishStarvingTravelerInteraction(u8 *a);
void f_UpdateStarvingTravelerActor(u8 *a)
{
    u8 *g;
    u8 *st;

    switch (a[4]) {
    case 0:
        g = D_800ECF58;
        if (func_800519E0(a, 0xF, *(s32 *)(g + 0x6C), D_8014159C) != 0) {
            break;
        }
        *(s32 *)(a + 0x3C) = *(s32 *)(g + 0x38);
        func_80040CDC(a, D_80148790, D_800A3D90_b2d8);
        st = (u8 *)&D_800BF870;
        if (st[0xA5] == 0xFF) {
            func_80051B04(*(u8 **)(a + 0xC0), 0x1B, 0xF);
            func_80041718(a, 0, 0);
            a[0x5E] = 5;
        } else {
            func_80041718(a, 0xB, 0);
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
        if (D_1F800207 == 0x27) {
            a[5] = 3;
            func_80040D68(a, D_80145EF8);
            a[0x70] = 1;
            a[0] = 2;
        }
        break;
    case 1:
        func_8007778C(a);
        func_80041098(a);
        func_8004190C(a);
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

extern s32 D_800ECF90;
void func_8012CCD4(u8 *a)
{
    u8 *p = *(u8 **)(a + 0x10);
    u8 *t;

    switch (a[4]) {
    case 0:
        if (func_80051B70(a, 0x1B, 0x10) != 0) {
            break;
        }
        *(s32 *)(a + 0x3C) = D_800ECF90;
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
            t = D_800E7E80;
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
            *(s16 *)(a + 0x2E) -= (func_80083F50(*(s16 *)(p + 0x56)) * *(s16 *)(a + 0x40)) >> 12;
            *(s16 *)(a + 0x36) -= (-func_80083E80(*(s16 *)(p + 0x56)) * *(s16 *)(a + 0x40)) >> 12;
            break;
        case 3:
            a[4] = 3;
            return;
        }
        if (p[1] != 0) {
            a[1] = 1;
            func_800517F8(a);
        }
        break;
    case 2:
        break;
    case 3:
        func_8007A624(a);
        break;
    }
}

extern s32 f_TrySelectStarvingTravelerMealItem();
extern u8 *func_8006FB0C();
void f_BeginStarvingTravelerInteraction(u8 *a) {
    u8 *g;
    u8 *s;
    u8 *e;
    switch (a[0x2B]) {
    case 2:
        g = D_800E7E80;
        if (H(g, 0x17E) & 0x8200) {
            return;
        }
        s = D_800BF808;
        if (s[2] != 1) {
            return;
        }
        if (f_TrySelectStarvingTravelerMealItem(a) == 0) {
            return;
        }
        e = func_8006FB0C(a, s[3]);
        P(s, 0x3C) = e;
        if (e != NULL) {
            e[0x5E] = 0;
        }
        H(g, 0x2E) = 0x16C1;
        H(g, 0x36) = 0x307C;
    case 3:
        func_80042354(1, 1);
        func_80040D68(a, D_800A3D90_b2d8);
        a[0x70] = 1;
        a[5] = 1;
        break;
    }
}

extern void *D_801461F0[];
void f_AdvanceStarvingTravelerResponseScript(u8 *a)
{
    if (a[0x71] == 0xFF) {
        func_80040D68(a, D_801461F0[a[0x5E]]);
        a[5] = 2;
        a[6] = 0;
        a[0x70] = 1;
    }
}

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
            H(a, 0x42) = 6;
            a[6]++;
            break;
        case 2:
            if (--H(a, 0x42) <= 0) {
                H(a, 0x42) = 6;
                func_80074590(8, 6, -0x1E);
            }
            break;
        }
    }
}

void f_FinishStarvingTravelerInteraction(u8 *a)
{
    if (a[0x71] == 0xFF) {
        if (a[6] == 0) {
            if (a[0x5E] == 5) {
                func_80041768(a, 0, 4);
            } else {
                func_80041768(a, 0xB, 4);
            }
            func_80074590(3, 0, 0);
        }
        a[5] = 0;
        a[0] = 9;
    }
}

s32 func_8012D1C4(void *arg0) {
    func_80051B04(M2C_FIELD(arg0, s32 *, 0xC0), 0x1B, 0xF);
    return 1;
}

extern u8 D_800BF914;
s32 f_TrySelectStarvingTravelerMealItem(u8 *a)
{
    u8 *g;
    if (D_800BF914 == 0xFF) {
        return 0;
    }
    g = D_800BF808;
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
        func_8004D650(0x52, 1);
        return 1;
    }
    return 0;
}

s32 func_8012D2DC(void *arg0) {
    void *temp_v1;

    if (M2C_FIELD(arg0, s16 *, 0x72) == 0) {
        M2C_FIELD(arg0, u8 *, 6) = (u8) (M2C_FIELD(arg0, u8 *, 6) + 1);
    } else {
        temp_v1 = M2C_FIELD(arg0, void **, 0x14);
        M2C_FIELD(temp_v1, u8 *, 5) = (u8) (M2C_FIELD(temp_v1, u8 *, 5) + 1);
    }
    return 1;
}

s32 func_8012D320(void) {
    func_8004ED0C(0x52, 4);
    return 1;
}

s32 func_8012D344(void)
{
    u8 *e = D_800E7E80;

    if (e[0x29] == 0x81 && D_1F800162 >= -0x157C) {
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
    u8 *r = func_80072DDC(a, 1, 3, 0x26);

    if (r != NULL) {
        *(void **)(r + 0x1C) = func_8012CCD4;
    }
    return r;
}

void func_8012D3D4(u8 *a)
{
    switch (a[4]) {
    case 0:
        if (func_80051B70(a, 0xC, 0x60) != 0) {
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
            if (func_8004766C(a) == 0) {
                return;
            }
            if (a[0x29] != 0 || func_80049250(a, 0, (s16)(*(u16 *)(a + 0x86) - *(u16 *)(a + 0x84)))) {
                func_8012D560(a);
                a[4] = 3;
                return;
            }
            break;
        }
    case 1:
        if (func_8007778C(a)) {
            func_800517F8(a);
        }
        break;
    case 3:
        func_8007A624(a);
        break;
    }
}

void func_8012D560(void *arg0) {
    s32 temp_s1;

    temp_s1 = arg0 + 0x2C;
    func_80027144(M2C_FIELD(M2C_FIELD(arg0, void **, 0xC0), s32 *, 0x40), temp_s1, 0x700, 0x18);
    func_80074590(0xC, 0, 0);
    M2C_FIELD(arg0, u16 *, 0x32) = (u16) (M2C_FIELD(arg0, u16 *, 0x32) + 0x64);
    func_80027144(M2C_FIELD(M2C_FIELD(arg0, void **, 0xC0), s32 *, 0x40), temp_s1, 0x800, -0x7FE8);
    func_80074590(0xC, 0, 0);
    if (func_801238D0(arg0, 5) != 0) {
        D_800BF870.pad1[0x1C7] += 1;
    }
}

void f_UpdateRareCrabPickupActor(u8 *a) {
    s32 x, y, z;
    s16 v;
    s32 t;
    u8 *g;

    switch (a[4]) {
    case 0:
        a[4] = 1;
        W_bd21(a,0x3C) = D_800ECF80;
        func_80077B38(a, D_801486EC, 0xA);
        a[0xB] = 0x10;
        H(a,0x80) = 0x20;
        H(a,0x82) = 0x40;
        H(a,0x84) = 0x30;
        a[0xD] = 0;
        H(a,0x5C) = 0;
        H(a,0x5A) = 0;
        a[0x47] = 0;
        a[0] = 1;
        H(a,0x86) = 0x70;
        func_8004766C(a);
        func_80049674(a);
        break;
    case 1:
        if (func_8007778C(a) == 0) break;
        switch (a[5]) {
        case 0:
            a[5] = 1;
            H(a,0x44) = 0;
            H(a,0x4E) = 0;
        case 1:
            H(a,0x4E) += 0x20;
            H(a,0x44) = (func_80083F50(H(a,0x4E)) * 12) >> 4;
            W_bd21(a,0x2C) += H(a,0x48) * H(a,0x44);
            W_bd21(a,0x30) += H(a,0x4A) * abs(H(a,0x44));
            W_bd21(a,0x34) += H(a,0x4C) * H(a,0x44);
            H(a,0x32) += 8;
            func_8004766C(a);
            func_80049250(a, 0, (s16)(HU(a,0x86) - HU(a,0x84)));
            if (H(a,0x44) == 0) {
                H(a,0x40) = 0x1E;
                a[5]++;
            }
            break;
        case 2:
            if (--H(a,0x40) == -1) {
                a[5]--;
                a[0x47] = 1 - a[0x47];
            }
            break;
        }
        func_80077B5C(a);
        break;
    case 2:
        if (func_8007778C(a) != 0) func_80077B5C(a);
        t = a[5];
        if (t == 1) break;
        if (t == 0) break;
        if (t < 4) {
            func_8004D4C4(0x3C, 1);
            func_8004B0D8(a);
            g = (u8 *)&D_800BF870;
            g[0x1D9] |= 4;
            a[4] = 3;
        }
        break;
        func_8007A624(a);
        break;
    case 3:
        func_8007A624(a);
        break;
    }
}

void func_8012D8F4(void *arg0) {
    u16 temp_v0;
    u16 temp_v0_2;
    u8 temp_s1;

    func_8004766C();
    temp_s1 = M2C_FIELD(arg0, u8 *, 5);
    switch (temp_s1) {                              /* irregular */
    case 0:
        temp_v0 = M2C_FIELD(arg0, u16 *, 0x32) - 0xA;
        M2C_FIELD(arg0, u16 *, 0x32) = temp_v0;
        if (M2C_FIELD(arg0, s16 *, 0x64) >= (s16) temp_v0) {
            M2C_FIELD(arg0, u16 *, 0x32) = (u16) M2C_FIELD(arg0, s16 *, 0x64);
            M2C_FIELD(arg0, u8 *, 5) = 2U;
            return;
        }
        return;
    case 1:
        temp_v0_2 = M2C_FIELD(arg0, u16 *, 0x32) + 0xA;
        M2C_FIELD(arg0, u16 *, 0x32) = temp_v0_2;
        if ((s16) temp_v0_2 >= M2C_FIELD(arg0, s16 *, 0x64)) {
            M2C_FIELD(arg0, u16 *, 0x32) = (u16) M2C_FIELD(arg0, s16 *, 0x64);
            M2C_FIELD(arg0, u8 *, 5) = 2U;
            return;
        }
        if ((M2C_FIELD(arg0, u8 *, 0x29) != 0) || (func_80049250(arg0, 0, 0x1E) == temp_s1)) {
            M2C_FIELD(arg0, u8 *, 5) = 3U;
            return;
        }
        break;
    case 2:
        if (M2C_FIELD(arg0, s16 *, 0x4A) == 0) {
            func_8011B344(arg0 + 0x2C, -0xA, 0x14, 0x64);
        }
        M2C_FIELD(arg0, u16 *, 0x32) = (u16) ((u16) M2C_FIELD(arg0, s16 *, 0x64) + (func_80083E80(M2C_FIELD(arg0, s16 *, 0x4A)) >> 7));
        M2C_FIELD(arg0, s16 *, 0x4A) = (s16) (((u16) M2C_FIELD(arg0, s16 *, 0x4A) + 0x40) & 0xFFF);
        break;
    }
}

extern u8 D_800BF9D4;
void func_8012DA44(u8 *a) {
    s32 s = a[4];
    switch (s) {
    case 0:
        a[4] = 1;
        *(s32 *)(a + 0x3C) = D_800ECF80;
        a[0xD] = 0;
        a[0xB] = 0x10;
        H(a,0x5A) = 0;
        a[8] = 0;
        H(a,0x5C) = 0;
        a[0x5E] = 1;
        a[3] = 5;
        func_80077B38(a, D_801486EC, 0);
        a[0x47] = 0;
        func_8004766C(a);
        H(a,0x80) = 0x1E;
        H(a,0x82) = 0x3C;
        H(a,0x84) = 0x3C;
        a[0] = 1;
        H(a,0x86) = 0x5A;
        H(a,0x4A) = 0;
        H(a,0x60) = 0;
        func_8012DE84(a, H(a,0x32));
        H(a,0x64) = D_1F8001A4;
        if (H(a,0x32) < H(a,0x64)) {
            a[5] = 1;
        }
        break;
    case 1:
        func_80077B5C(a);
        func_8012D8F4(a);
        func_8007778C(a);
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
                D_800BF9D4 = 0;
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
            u8 *g = (u8 *)&D_800BF870;
            g[0x164] = 0;
            g[0xC6] |= 0x20;
            func_8004D4C4(0x44, 1);
            func_8004B0D8(a);
            a[4] = 3;
            break;
        }
        }
        func_8007778C(a);
        break;
    case 3:
        func_8007A624(a);
        break;
    }
}

extern s32 func_80048360();
extern u16 *D_1F8001E0_e03e;
extern s16 *D_1F8001EC;
extern s16 *D_1F8001D8;
extern u8 *D_1F8001DC;
extern u8 *D_1F8001E8;
extern s16 D_1F8001BE;
extern s16 D_1F8001C2;
s32 func_8012DC6C(void)
{
    s32 none = 1;
    s16 k = func_80048360();
    s32 i;
    u16 n;
    u16 save;

    D_1F8001EC = D_1F8001D8 + D_1F8001E0_e03e[1] * 4;
    n = D_1F8001E0_e03e[2];
    for (i = 0; i < n; i++) {
        if ((D_1F8001EC[0] & 1) && (D_1F8001EC[0] & 0xF00) == 0x100) {
            if (*D_1F8001E0_e03e & 8) {
                D_1F8001A4 = D_1F8001EC[1] + ((D_1F8001EC[2] * D_1F8001C2) >> 6);
            } else {
                D_1F8001A4 = D_1F8001EC[1] + (D_1F8001EC[2] * (D_1F8001C2 - k)) / (s16)(k ^ 0x3F);
            }
            if ((s16)D_1F8001A4 + 300 < D_1F8001BE) {
                if (none) {
                    D_1F8001A6 = D_1F8001EC[0];
                    D_1F8001E8 = D_1F8001DC + (u16)D_1F8001EC[3] * 3;
                    return 1;
                }
                D_1F8001A4 = save;
                return 1;
            }
            save = D_1F8001A4;
            none = 0;
            D_1F8001A6 = D_1F8001EC[0];
            D_1F8001E8 = D_1F8001DC + (u16)D_1F8001EC[3] * 3;
        }
        D_1F8001EC += 4;
    }
    if (none) {
        D_1F8001A6 = 0;
        D_1F8001A4 = 0;
        return 0;
    }
    return 1;
}

extern s16 D_1F8001BC;
extern s16 D_1F8001BE_s;
extern s16 D_1F8001C0;
extern u8 *D_1F8001E0;
s32 func_8012DE84(u8 *a, s16 y) {
    u8 *p;
    s8 h;
    s32 x;
    s32 z;

    if (D_800BF873 != 0) {
        return 0;
    }
    D_1F8001BC = H(a, 0x2E);
    D_1F8001BE_s = y;
    D_1F8001C0 = H(a, 0x36);
    do {
        func_80047778(a);
        func_80049968(a[0x2A]);
        if (func_80047CBC() == 0) {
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
        D_1F8001A0_b0de_1f9a = -func_80085690(z, x) & 0xFFF;
        D_1F8001A2_7766 = func_80085690(hh, (s16)func_80084080(x * x + z * z));
    }
    return 1;
}

s32 func_8012DFDC(u8 c)
{
    s32 r;
    s32 t;

    if (D_800BF871 < 9) {
        r = 0;
    } else if (D_800BF871 < 0x10) {
        return 1;
    } else if (D_800BF871 < 0x15) {
        r = 2;
    } else {
        return 1;
    }
    switch (r) {
    case 0:
        if (c == 7) {
            if (D_1F800160 < 0x1D4C) {
                goto zero;
            }
            t = D_1F800160 < 0x2AF9;
        chk1:
            if (t) {
                goto one;
            }
        zero:
            return 0;
        }
        if (c < 0xB) {
            t = D_1F800207 < 0xB;
            goto chk1;
        }
        if (D_1F800207 >= 0xB) {
            goto one;
        }
        if (D_1F800207 == 7) {
            goto one;
        }
        goto zero;
    case 2:
        switch (c) {
        case 0x14:
        case 0x16:
        case 0x17:
            t = D_1F800160 < 0x32C8;
        chk0:
            if (!t) {
                goto one;
            }
            goto zero;
        case 0x15:
        case 0x18:
        case 0x19:
            t = D_1F800162 < -0x1C1F;
            goto chk1;
        case 0x1A:
        case 0x1B:
            t = D_1F800207 < 0x1A;
            goto chk0;
        case 0x1C:
        case 0x1D:
            t = D_1F800162 < -0x18FF;
            goto chk1;
        case 0x1F:
            if ((u32)(D_1F800207 - 0x1C) < 2) {
                goto one;
            }
            if (D_1F800207 == 0x23) {
                goto one;
            }
            goto zero;
        case 0x1E:
        case 0x21:
        case 0x22:
        case 0x23:
            if (D_1F800207 < 0x1C) {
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
    return func_8007778C(p);
}

void func_8012DA44();
s32 func_8012E1A4(u8 *a) {
    u8 *g = (u8 *)&D_800BF870;
    u8 *e;

    if (g[0xC6] & 0x20) {
        goto fail;
    }
    if (g[0x164] != 0) {
        return 0;
    }
    e = func_80072DDC(a, 0, 2, 0x56);
    if (e == NULL) {
    fail:
        return 0;
    }
    M2C_FIELD(e, void **, 0x1C) = func_8012DA44;
    M2C_FIELD(e, s16 *, 0x2E) = M2C_FIELD(a, s16 *, 0x2E);
    M2C_FIELD(e, s16 *, 0x32) = M2C_FIELD(a, s16 *, 0x32);
    M2C_FIELD(e, s16 *, 0x36) = M2C_FIELD(a, s16 *, 0x36);
    e[0x2A] = a[0x2A];
    g[0x164] = 1;
    func_8003116C(0x30, e + 0x2C, -0xA);
    func_80074590(0x37, 0x20, 0);
    return 1;
}

extern s32 D_800ECFB0;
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
            if (func_80051B70(a, 0x15, 3) != 0) {
                break;
            }
            *(s32 *)(a + 0x3C) = D_800ECFB0;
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
        *(s16 *)(a + 0x48) = func_80083F50(*(s16 *)(a + 0x56)) >> 4;
        *(s16 *)(a + 0x4C) = -func_80083E80(*(s16 *)(a + 0x56)) >> 4;
        a[0x2B] = 0;
        a[4] = 1;
    case 1:
        if (D_1F800137 != 0) {
            func_8007778C(a);
            break;
        }
        if (a[0x2B] != 0) {
            a[0x2B]--;
            func_8007778C(a);
            break;
        }
        if (a[3] != 0) {
            *(s16 *)(a + 0x4A) += *(s16 *)(a + 0x50);
            *(s16 *)(a + 0x32) += *(s16 *)(a + 0x4A) >> 4;
            *(s16 *)(a + 0x58) = *(s16 *)(a + 0x4A) >> 1;
        }
        *(s32 *)(a + 0x2C) += *(s16 *)(a + 0x44) * *(s16 *)(a + 0x48);
        *(s32 *)(a + 0x34) += *(s16 *)(a + 0x44) * *(s16 *)(a + 0x4C);
        if (func_8007778C(a) == 0) {
            a[0] = 2;
            a[4] = 3;
            break;
        }
        func_8004766C(a);
        if (func_800495DC(a, 0, 0) != 0) {
            a[0] = 2;
            a[4] = 3;
            if (a[3] != 0) {
                func_800313A0(0x906, a + 0x2C, -0x1E, a + 0x54);
                func_80074590(0x88, 0x19, -0x32);
            }
            break;
        }
        if (a[3] != 0) {
            c[0] += 0x28;
            if (c[0] >= 0xF0) {
                c[0] = 0;
            }
        } else {
            func_800517F8(a);
        }
        break;
    case 2:
        a[0] = 2;
        a[4] = 3;
        if (a[3] != 0) {
            func_800313A0(0x906, a + 0x2C, -0x1E, a + 0x54);
            func_80074590(0x88, 0x19, -0x32);
        }
    case 3:
        func_8007A624(a);
        break;
    }
}

extern u8 *func_8007A980(s32, s32, s32);
void func_8012E274(u8 *a);
u8 *func_8012E61C(s16 kind, u8 *owner, u16 *pos)
{
    u8 *p = func_8007A980(1, 2, 0);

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

extern u16 D_1F80017C_u16;
extern u16 D_1F8000F2_e6cc;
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
    if (D_1F80017C_u16 & 1) {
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
        U(s, 4) += (H(s, 6) - H(s, 4)) >> 3;
    } else if ((s8)a[0x29] >= 2) {
        U(s, 4) += (H(s, 6) - H(s, 4)) >> 3;
    } else {
        U(s, 4) += (H(s, 6) - H(s, 4)) >> 4;
    }
    H(a, 0x84) = U(s, 4) + 0x40;
    H(a, 0x86) = U(s, 4) + 0x1D0;
    H(a, 0x54) = 0;
    H(a, 0x56) = -D_1F8000F2_e6cc;
    H(a, 0x58) = 0;
}

extern s32 func_80084080(s32);
#define UH(p, o) (*(u16 *)((u8 *)(p) + (o)))
void func_8012E82C(u8 *a)
{
    u8 *s = a + 0x60;
    u8 *p;
    s16 dx, dz;

    switch (a[7]) {
    case 0:
        p = D_800E7E80;
        dx = UH(p, 0x2E) - UH(a, 0x2E);
        dz = UH(p, 0x36) - UH(a, 0x36);
        if ((u16)func_80084080(dx * dx + dz * dz) <= H(p, 0x80) &&
            (u16)(UH(p, 0x32) - UH(a, 0x32) + 600 + (UH(p, 0x84) + UH(a, 0x84))) <= H(p, 0x86) + H(a, 0x86) + 600) {
            a[0x29] = 0x80;
        }
        if (a[0x29] != 0) {
            H(a, 0x40) = 30;
            a[7]++;
            if (a[0x29] & 0x80) {
                if (a[3] < 3) {
                    H(s, 6) = 600;
                } else {
                    H(s, 6) = 700;
                }
            } else if (a[0x29] == 1) {
                H(s, 6) = 300;
            } else {
                H(s, 6) = 0;
            }
        } else if ((D_1F80017C_0fe7 + a[3] * 4) & 0x10) {
            H(s, 6) = 150;
        } else {
            H(s, 6) = 200;
        }
        break;
    case 1:
        if ((s8)a[0x29] >= 2) {
            H(s, 6) = 0;
            H(a, 0x40) = 40;
            a[7]++;
        } else if (--H(a, 0x40) == 0) {
            a[0x29] = 0;
            a[7]--;
        }
        break;
    case 2:
        if (--H(a, 0x40) == 0) {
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
        H(w, 4) = 0xC8;
        H(w, 6) = 0xC8;
        w[0] = 0;
        w[1] = 0;
        w[2] = 0;
        w[3] = 0;
        H(w, 8) = 0;
        H(a, 0x80) = 0x46;
        H(a, 0x82) = 0x8C;
        H(a, 0x84) = UH(w, 4) + 0x40;
        H(a, 0x86) = UH(w, 4) + 0x1D0;
        a[0] = 1;
        a[4] = 1;
        a[0x29] = 0;
        H(a, 0x44) = 0;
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
            H(w, 8) += 0x199;
            if (H(w, 8) >= 0x1000) {
                H(a, 0x40) = 0x14;
                a[5]++;
            }
            break;
        case 1:
            if (--H(a, 0x40) == 0) {
                D_800BFA42 = a[3] * 2 + 4;
                if (a[3] == 2) {
                    H(a, 0x40) = 0x14;
                    a[5]++;
                } else {
                    a[4] = 3;
                }
            }
            break;
        case 2:
            if (--H(a, 0x40) == 0) {
                D_800BFA42 = 0x80;
                a[4] = 3;
            }
            break;
        }
        func_8007778C(a);
        break;
    case 3:
        func_8007A624(a);
        break;
    }
}

s32 func_8012ED44(u8 *a)
{
    u8 *p = D_800E7E80;
    s16 dx, dz;
    dx = H(p, 0x2E) - H(a, 0x2E);
    dz = H(p, 0x36) - H(a, 0x36);
    if ((u16)func_80084080(dx * dx + dz * dz) > H(p, 0x80)) {
        return 0;
    }
    if ((u16)(H(p, 0x32) - H(a, 0x32) + 0x258 + (H(p, 0x84) + H(a, 0x84))) > H(p, 0x86) + H(a, 0x86) + 0x258) {
        return 0;
    }
    a[0x29] = 0x80;
    return 1;
}

void func_8012EE20(void *arg0) {
    u8 temp_v1;

    temp_v1 = M2C_FIELD(arg0, u8 *, 5);
    switch (temp_v1) {                              /* irregular */
    case 0:
        if (D_800BFA42 != 0) {
            M2C_FIELD(arg0, s8 *, 0x29) = 0;
            M2C_FIELD(arg0, u8 *, 5) = (u8) (M2C_FIELD(arg0, u8 *, 5) + 1);
            return;
        }
        func_8012E82C(arg0);
        return;
    case 1:
        func_8012E82C(arg0);
        if (((M2C_FIELD(arg0, u8 *, 3) + 1) * 2) == D_800BFA42) {
            M2C_FIELD(arg0, s8 *, 4) = 2;
            M2C_FIELD(arg0, u8 *, 5) = 0U;
            M2C_FIELD(arg0, s8 *, 0x29) = 2;
        }
        return;
    }
}

typedef struct { s32 pad[3]; s32 ch[8]; } Par_eec8;
#define H_ee(p, o) (*(s16 *)((u8 *)(p) + (o)))
#define U_ee(p, o) (*(u16 *)((u8 *)(p) + (o)))
#define W_ee(p, o) (*(s32 *)((u8 *)(p) + (o)))
#define P_ee(p, o) (*(u8 **)((u8 *)(p) + (o)))
extern u8 D_800E7FC5;
void func_8012EEC8(u8 *a) {
    s32 t;
    s32 r;
    u16 tt;

    switch (a[4]) {
    case 0:
        func_80051B70(a, 0xC, 0x6A);
        U_ee(P_ee(a, 0xC0), 2) -= 0x46;
        H_ee(a, 0x80) = 0x96;
        H_ee(a, 0x82) = 0x12C;
        H_ee(a, 0x84) = 0x46;
        H_ee(a, 0x86) = 0x8C;
        a[4]++;
        if (a[3] == 0) {
            a[0xD] |= 4;
            P_ee(a, 0xC0)[0x3F] = 5;
            H_ee(a, 0x2E) = 0x24BA;
            H_ee(a, 0x32) = -0x24C4;
            H_ee(a, 0x36) = 0x22A4;
            a[0x2A] = 0x1C;
            H_ee(a, 0x56) = 0x2D2;
            if (a[0x47] == 0) {
                H_ee(a, 0x44) = 0xE00;
            } else {
                s32 k = 0x1800;
                H_ee(a, 0x44) = k;
            }
            H_ee(a, 0x7C) = -0x1C40;
            H_ee(a, 0x7E) = 0x25EC;
            a[0x46] = 1;
            a[0xBE] = 0;
            a[0] = 2;
        } else {
            H_ee(a, 0x2E) = 0x3318;
            H_ee(a, 0x32) = -0x1380;
            H_ee(a, 0x36) = 0x10B4;
            a[0x2A] = 0x23;
            H_ee(a, 0x56) = 0x12E;
            if (a[0x47] == 0) {
                H_ee(a, 0x44) = -0xE00;
            } else {
                s32 k = -0x1800;
                H_ee(a, 0x44) = k;
            }
            a[0xBE] = 1;
            H_ee(a, 0x7C) = -0xC00;
            H_ee(a, 0x7E) = 0x1F54;
            a[0x46] = 0;
            a[0] = 1;
        }
        a[0x2B] = 0;
        a[0x29] = 0;
        H_ee(a, 0x54) = 0;
        H_ee(a, 0x58) = 0;
        H_ee(a, 0x48) = func_80083F50(H_ee(a, 0x56)) >> 4;
        H_ee(a, 0x4A) = 0;
        H_ee(a, 0x4C) = -func_80083E80(H_ee(a, 0x56)) >> 4;
        H_ee(a, 0x50) = 0;
        H_ee(a, 0x7A) = U_ee(a, 0x32);
        break;
    case 1:
        func_8012FB28(a);
        if (D_800BF809 != 0) {
            return;
        }
        if (D_1F800137 != 0) {
            return;
        }
        switch (a[5]) {
        case 0:
            func_8012FBB4(a, 0x32, 0xC8);
            W_ee(a, 0x2C) += H_ee(a, 0x48) * H_ee(a, 0x44);
            W_ee(a, 0x30) += H_ee(a, 0x4A) * H_ee(a, 0x44);
            W_ee(a, 0x34) += H_ee(a, 0x4C) * H_ee(a, 0x44);
            H_ee(a, 0x32) += 8;
            if (a[3] == 0) {
                if (H_ee(a, 0x2E) >= H_ee(a, 0x7E)) {
                    H_ee(a, 0x2E) = U_ee(a, 0x7E);
                    H_ee(a, 0x4A) = 0;
                    H_ee(a, 0x52) = 0x40;
                    a[5]++;
                    break;
                }
            } else {
                if (H_ee(a, 0x2E) <= H_ee(a, 0x7E)) {
                    H_ee(a, 0x2E) = U_ee(a, 0x7E);
                    H_ee(a, 0x4A) = 0;
                    H_ee(a, 0x52) = -0x40;
                    a[5]++;
                    break;
                }
            }
            if (a[0x46] != 0) {
                break;
            }
            func_8004766C(a);
            func_8012DE84(a, H_ee(a, 0x32));
            if (H_ee(a, 0x7A) >= D_1F8001A4_f18c - 0x1F4) {
                H_ee(a, 0x7A) = D_1F8001A4_f18c;
                func_80049674(a);
                {
                    u16 x = D_1F8001A0_b0de_1f9a;
                    u16 y = D_1F8001A2;
                    H_ee(a, 0x60) = x;
                    H_ee(a, 0x56) = x;
                    H_ee(a, 0x62) = y;
                }
            }
            if (H_ee(a, 0x58) < D_1F8001A2) {
                H_ee(a, 0x58) += 0x20;
                if (H_ee(a, 0x58) >= D_1F8001A2) {
                    H_ee(a, 0x58) = D_1F8001A2;
                }
            } else if (D_1F8001A2 < H_ee(a, 0x58)) {
                H_ee(a, 0x58) -= 0x20;
                if (D_1F8001A2 >= H_ee(a, 0x58)) {
                    H_ee(a, 0x58) = D_1F8001A2;
                }
            }
            break;
        case 1:
            H_ee(a, 0x58) += H_ee(a, 0x52);
            if (a[3] == 0) {
                if (H_ee(a, 0x58) >= 0x400) {
                    H_ee(a, 0x58) = 0x400;
                    a[0] = 2;
                    a[5]++;
                    break;
                }
            } else {
                if (H_ee(a, 0x58) < -0x3FF) {
                    H_ee(a, 0x58) = -0x400;
                    a[0] = 2;
                    a[5]++;
                    break;
                }
            }
        case 2:
            H_ee(a, 0x4A) += 0x200;
            if (H_ee(a, 0x4A) >= 0x2800) {
                H_ee(a, 0x4A) = 0x2800;
            }
            H_ee(a, 0x32) += H_ee(a, 0x4A) >> 8;
            if (H_ee(a, 0x32) >= H_ee(a, 0x7C) - 0x96) {
                if (a[3] == 0) {
                    func_8012FC74(a, 0xA);
                    if (a[0x46] == 0) {
                        H_ee(a, 0x7C) += 0x140;
                    }
                }
                a[5] = 3;
            }
            break;
        case 3:
            H_ee(a, 0x32) += H_ee(a, 0x4A) >> 8;
            if (H_ee(a, 0x32) >= H_ee(a, 0x7C)) {
                if (a[0x46] != 0) {
                    a[0x46] = 0;
                    a[5]++;
                } else {
                    a[4] = 3;
                }
            }
            break;
        case 4:
            if (H_ee(a, 0x4A) <= 0) {
                a[0] = 1;
                a[0xD] = 0;
                a[5]++;
                P_ee(a, 0xC0)[0x3F] = 0;
            }
        case 5:
            H_ee(a, 0x4A) -= 0x200;
            if (H_ee(a, 0x4A) < -0x1FFF) {
                H_ee(a, 0x4A) = -0x2000;
            }
            H_ee(a, 0x58) -= H_ee(a, 0x52);
            if (H_ee(a, 0x58) < -0xFF) {
                H_ee(a, 0x58) = -0x100;
            }
            H_ee(a, 0x32) += H_ee(a, 0x4A) >> 8;
            W_ee(a, 0x2C) += (H_ee(a, 0x48) * H_ee(a, 0x44)) >> 1;
            W_ee(a, 0x34) += (H_ee(a, 0x4C) * H_ee(a, 0x44)) >> 1;
            func_8004766C(a);
            if (H_ee(a, 0x32) <= H_ee(a, 0x7C)) {
                H_ee(a, 0x32) = U_ee(a, 0x7C);
                tt = U_ee(a, 0x7C);
                do {
                H_ee(a, 0x7C) = -0x1380;
                H_ee(a, 0x7E) = 0x32C8;
                H_ee(a, 0x4A) = 0;
                H_ee(a, 0x50) = 0;
                a[5] = 0;
                } while (0);
                H_ee(a, 0x7A) = tt;
            }
            break;
        }
        if (a[1] != 0) {
            func_800517F8(a);
        }
        break;
    case 2:
        func_8007778C(a);
        if (a[5] == 1) {
            if (a[6] == 0 && D_800E7FC5 != 0) {
                func_80051B04(P_ee(a, 0xC0), 0xC, 0x69);
                a[6]++;
            }
        } else {
            func_8012F5F0(a);
        }
        a[0x29] = 0;
        a[0x5F] = 0;
        if (a[1] != 0) {
            func_800517F8(a);
        }
        break;
    case 3:
        ((Par_eec8 *)P_ee(a, 0x10))->ch[a[0x5E]] = 0;
        func_8007A624(a);
        break;
    }
}

#define UH(p,o) (*(u16 *)((u8 *)(p) + (o)))
#define W_bd21(p,o) (*(s32 *)((u8 *)(p) + (o)))
void func_8012F5F0(u8 *a) {
    s32 g;
    s32 r;
    s32 t;
    switch (a[6]) {
    case 0:
        func_80051B04(W_bd21(a,0xC0), 0xC, 0x69);
        if (a[0xBE] == 0) {
            t = UH(a,0x60);
        } else {
            t = UH(a,0x60) + 0x800;
        }
        g = (s16)t;
        if (func_80077768(a[0x2B] << 4, g, 0) != 0) {
            H(a,0x48) = -func_80083F50(g) >> 4;
            H(a,0x4C) = func_80083E80(g) >> 4;
        } else {
            H(a,0x48) = func_80083F50(g) >> 4;
            H(a,0x4C) = -func_80083E80(g) >> 4;
        }
        H(a,0x4A) = -0x200;
        H(a,0x44) = 0x1000;
        H(a,0x40) = 0x14;
        a[0] = 2;
        a[6]++;
        break;
    case 1:
        W_bd21(a,0x2C) += H(a,0x48) * H(a,0x44);
        W_bd21(a,0x34) += H(a,0x4C) * H(a,0x44);
        W_bd21(a,0x30) += H(a,0x4A) * H(a,0x44);
        H(a,0x58) += 0x180;
        func_8004766C(a);
        if (H(a,0x40) != 0) {
            H(a,0x40)--;
        } else {
            r = (s16)func_800495DC(a, 0x5A, 0x5A);
            if (r != 0) {
                if (r != -1 || (D_1F8001A6 & 0xF00) != 0x700) {
                    if (a[1] != 0) {
                        func_80074590(0x1B, 0, 0);
                        func_800315D4(a + 0x2C);
                    }
                }
                a[4] = 3;
                break;
            }
        }
        H(a,0x4A) += 0x30;
        if (H(a,0x4A) > 0x1000) {
            H(a,0x4A) = 0x1000;
        }
        break;
    }
}

extern u8 D_800BF8E1;
extern u8 D_80146210[];
/* func_8012FCD8, inlined */
static inline u8 *fcd8_inl(u8 *a0, u8 a1)
{
    extern void func_8012EEC8();
    u8 *r = func_80072DDC(a0, 1, 2, 0x5C);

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
        if (D_1F800207 < 0x18) {
            return 0;
        }
    } else if (D_1F800207 < 11 && D_1F800207 != 7) {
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
    if (a[3] != 0 && D_1F800160 >= 0x2C61) {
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
        g = (u8 *)&D_800BF870;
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
        H(a, 0xA) = func_8009A450() & 0xF;
        a[4]++;
        break;
    case 1:
        if (a[3] == 2) {
            break;
        }
        e = D_800BF808;
        if (e[1] != 0) {
            break;
        }
        if (D_1F800137 != 0) {
            break;
        }
        if (e[0xE] == 1) {
            break;
        }
        if (D_800BF8E1 != 0xFF) {
            break;
        }
        switch (a[5]) {
        case 0:
            for (i = 4; i >= 0; i--) {
                W_d1fb(a, 0xC + i * 4) = 0;
            }
            H(a, 8) = 0;
            a[5]++;
            break;
        case 1:
            if (--H(a, 8) > 0) {
                break;
            }
            i = fd38_inl(a);
            if (i >= 0) {
                r = fcd8_inl(a, i);
                ((struct { s32 pad[3]; u8 *s[5]; } *)a)->s[i] = r;
                if (r != 0) {
                    r[0x47] = D_80146210[H(a, 0xA)];
                    H(a, 0xA) = (U(a, 0xA) + 1) & 0xF;
                    if (r[0x47] == D_80146210[H(a, 0xA)]) {
                        H(a, 8) = 0x78;
                    } else if (r[0x47] == 0) {
                        H(a, 8) = 0xF0;
                    } else {
                        H(a, 8) = 0x5A;
                    }
                    break;
                }
            }
            H(a, 8) = 0x96;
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

s32 func_8012FB28(u8 *p)
{
    if (func_8012FB64(p[3]) == 0) {
        return 0;
    }
    return func_8007778C(p);
}

s32 func_8012FB64(u8 a)
{
    u8 v;

    if (a == 0) {
        if (D_1F800207 < 0x18) {
            return 0;
        }
    } else {
        v = D_1F800207;
        if (v < 11 && v != 7) {
            return 0;
        }
    }
    return 1;
}

extern s32 func_8011B344();
extern s32 func_80083E80(s32);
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
    *(u16 *)(a + 0x32) = *(u16 *)(a + 0x7A) + (func_80083E80(t) >> 7);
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
        func_80074590(7, 7, -0x28);
    }
}

void func_8012EEC8();
u8 *func_8012FCD8(u8 *a0, u8 a1)
{
    u8 *r = func_80072DDC(a0, 1, 2, 0x5C);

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
        if (D_1F800207 < 0x18) {
            return 0;
        }
    } else if (D_1F800207 < 11 && D_1F800207 != 7) {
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
    if (a[3] != 0 && D_1F800160 >= 0x2C61) {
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
void f_InitializeClosedClamshellMainActor(u8 *a)
{
    u8 *g;
    u8 c;

    func_80040CDC(a, D_80148E68, D_800A3D40);
    *(s16 *)(a + 0x56) = 0x800;
    g = (u8 *)&D_800BF870;
    c = g[0xC3];
    if (c == 0xFF) {
        if (g[0x88] == c) {
            a[0x5E] = 4;
        } else {
            a[0x5E] = 3;
        }
        func_80041718(a, 1, 0);
    } else if (g[0x1C1] >= 10) {
        a[0x5E] = 2;
        func_80041718(a, 1, 0);
    } else {
        if (c & 0x80) {
            a[0x5E] = 1;
        } else {
            a[0x5E] = 0;
        }
        func_80041718(a, 0, 0);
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
extern SV_4634 D_1F8000C0_d117;
s32 func_8012FF00(u8 *a) {
    u8 *o = P(a, 0x14);
    switch (a[0x78]) {
    case 0:
        switch (UH(a, 0x72) & 0xF) {
        case 0:
            a[0x78] = 1;
            break;
        case 1:
            a[0x78] = 2;
            H(o, 0x4E) = -8;
            H(o, 0x50) = -0x30;
            func_80074590(0x17, 0xD, 0);
            break;
        case 2:
            a[0x78] = 2;
            H(o, 0x4E) = -0x10;
            H(o, 0x50) = -0x2AA;
            break;
        }
        break;
    case 1:
        H(o, 0x54) += 0xC;
        if (H(o, 0x54) >= 0) {
            H(o, 0x54) = 0;
            func_80074590(0x18, 0x1A, 0);
                if (UH(a, 0x72) & 0x80) {
                    return 3;
                }
                return 1;
        }
        break;
    case 2:
        H(o, 0x54) += UH(o, 0x4E);
        if (H(o, 0x50) >= H(o, 0x54)) {
            H(o, 0x54) = UH(o, 0x50);
            if (UH(a, 0x72) & 0x80) {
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

extern u8 D_80148E68[];
extern s32 D_800ECF94;
extern s32 D_800ECFA4;
extern s32 D_800ECFA8;
extern M2C_UNK D_8014168C;
extern s32 D_800ECFA4;
extern s32 D_800ECF94;
extern s32 D_800ECFA8;
/* func_8013073C, inlined */
static inline void inl_8013073C(u8 *a)
{
    u8 *g;

    *(s32 *)(a + 0x14) = f_SpawnClosedClamshellLinkedActor(a);
    func_80040CDC(a, D_80148E68, D_800A3D40);
    func_80041718(a, 1, 0);
    *(s16 *)(a + 0x56) = 0x140;
    g = (u8 *)&D_800BF870;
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

    func_8007778C(arg0);
    func_80041098(arg0);
    func_8004190C(arg0);
    temp_v1 = M2C_FIELD(arg0, u8 *, 5);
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
    if (M2C_FIELD(arg0, u8 *, 1) != 0) {
        func_800518FC(arg0);
    }
}
/* func_8013080C, inlined */
static inline void inl_8013080C(void *arg0) {
    u8 temp_v1;

    M2C_FIELD(arg0, s8 *, 1) = 1;
    func_80077E7C(arg0);
    func_80041098(arg0);
    func_8004190C(arg0);
    temp_v1 = M2C_FIELD(arg0, u8 *, 5);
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
    func_800518FC(arg0);
}
void f_UpdateClosedClamshellQuestActor(u8 *a)
{
    s32 v;
    s32 k;
    s32 m;
    s32 v_f;

    switch (a[4]) {
    case 0:
        if (a[3] == 0) {
            v = func_800519E0(a, 0xB, D_800ECFA4, &D_8014168C);
        } else {
            v = func_800519E0(a, 0xB, D_800ECF94, &D_8014168C);
        }
        if (v == 0) {
            v_f = D_800ECFA8;
            a[0] = 9;
            k = a[3];
            a[0x2B] = 0;
            a[0x29] = 0;
            M2C_FIELD(a, s16 *, 0x54) = 0;
            M2C_FIELD(a, s16 *, 0x58) = 0;
            M2C_FIELD(a, s32 *, 0x3C) = v_f;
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
        func_8007A624(a);
        break;
    }
}

extern u8 D_801463C4[];
extern void func_80042354();
extern void func_80040D68();
void f_UpdateClosedClamshellApproachInteraction(u8 *a)
{
    switch (a[6]) {
    case 0:
        if (a[0x2B] == 3) {
            func_80042354(1, 2);
            func_80040D68(a, D_801463C4);
            a[0x70] = 1;
            a[5] = 1;
        } else if (D_1F800207 != 1) {
            a[0] = 2;
            a[6]++;
        }
        break;
    case 1:
        if (D_1F800207 == 1) {
            a[0] = 9;
            a[6] = 0;
        }
        break;
    }
}

extern void *D_801463B0[];
void f_LoadClosedClamshellStateScript(u8 *a)
{
    if (a[0x71] == 0xFF) {
        func_80040D68(a, D_801463B0[a[0x5E]]);
        a[5] = 2;
        a[6] = 0;
        a[0x70] = 1;
    }
}

void f_AdvanceClosedClamshellStateAfterScript(u8 *a)
{
    u8 k = a[0x71];

    if (k == 0xFF) {
        switch (a[0x5E]) {
        case 0:
            D_800BF870.pad1[0xC2] |= 0x80;
            a[0x5E]++;
            break;
        case 2:
            if (D_800BF8F8 == k) {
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

    func_8007778C();
    func_80041098(arg0);
    func_8004190C(arg0);
    temp_v1 = M2C_FIELD(arg0, u8 *, 5);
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
    if (M2C_FIELD(arg0, u8 *, 1) != 0) {
        func_800518FC(arg0);
    }
}

extern u8 D_80146604[];
extern u8 D_8014661C[];
void f_BeginClosedClamshellLinkedInteraction(u8 *a)
{
    u8 s = a[0x5E];

    if (s == 3) {
        if (a[0x2B] != s) {
            return;
        }
        func_80042354(1, 2);
        func_80040D68(a, D_80146604);
    } else {
        if ((*(u8 **)(a + 0x14))[0x5E] == 0) {
            return;
        }
        if (s == 0) {
            func_80040D68(a, D_8014661C);
        } else {
            func_80040D68(a, D_80146604);
        }
    }
    a[0x70] = 1;
    a[5] = 1;
}

extern void *D_801465F4[];
void f_LoadClosedClamshellLinkedStateScript(u8 *a)
{
    if (a[0x71] == 0xFF) {
        func_80040D68(a, D_801465F4[a[0x5E]]);
        a[5] = 2;
        a[6] = 0;
        a[0x70] = 1;
    }
}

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
            D_800BF809 = 0;
            break;
        }
        p[5] = 0;
    }
}

s32 func_80130714(u8 *a)
{
    if (D_800BFAD7 != 0) {
        a[0x5E] = 0x2;
        return 3;
    }
    return 2;
}

void func_8013073C(u8 *a)
{
    u8 *g;

    *(s32 *)(a + 0x14) = f_SpawnClosedClamshellLinkedActor(a);
    func_80040CDC(a, D_80148E68, D_800A3D40);
    func_80041718(a, 1, 0);
    *(s16 *)(a + 0x56) = 0x140;
    g = (u8 *)&D_800BF870;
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

    M2C_FIELD(arg0, s8 *, 1) = 1;
    func_80077E7C();
    func_80041098(arg0);
    func_8004190C(arg0);
    temp_v1 = M2C_FIELD(arg0, u8 *, 5);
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
    func_800518FC(arg0);
}

#define HU(p,o) (*(u16 *)((u8 *)(p) + (o)))
s32 func_801308B0(u8 *a) {
    u8 *g;

    switch (a[0x78]) {
    case 0:
        g = (u8 *)&D_800BF870;
        a[0x47] = 0;
        g[0x1CF] |= 0x10;
    case 1:
        H(a, 0x32) -= 4;
        if (H(a, 0x32) < -0xFEF) {
            H(a, 0x56) = -func_80085690((s16)(0x1768 - HU(a, 0x36)), (s16)(0x2E6B - HU(a, 0x2E)));
            H(a, 0x48) = func_80083F50(H(a, 0x56)) >> 4;
            H(a, 0x4C) = -func_80083E80(H(a, 0x56)) >> 4;
            H(a, 0x4A) = -0x2800;
            H(a, 0x50) = 0x1A0;
            H(a, 0x44) = 0xC00;
            H(a, 0x32) = -0xFF0;
            func_80041718(a, 0xB, 8);
            func_80074590(2, 3, 0);
            H(a, 0x32) += 0x46;
            func_800312D4(0x90A, a + 0x2C, -10);
            H(a, 0x32) -= 0x46;
            a[0x78]++;
        }
        break;
    case 2:
        if (H(a, 0x32) >= -0xE54) {
            func_80074590(7, 2, 0);
            H(a, 0x32) += 0x46;
            func_800312D4(0x90A, a + 0x2C, -10);
            H(a, 0x32) -= 0x46;
            a[0x78]++;
        }
    case 3:
        W_bd21(a, 0x2C) += H(a, 0x48) * H(a, 0x44);
        W_bd21(a, 0x34) += H(a, 0x4C) * H(a, 0x44);
        if (H(a, 0x2E) <= 0x2E6B) {
            H(a, 0x2E) = 0x2E6B;
            H(a, 0x36) = 0x1768;
        }
        H(a, 0x4A) += H(a, 0x50);
        if (H(a, 0x4A) >= 0x2800) {
            H(a, 0x4A) = 0x2800;
        }
        W_bd21(a, 0x30) += H(a, 0x4A) << 8;
        if (H(a, 0x32) < -0xD8C) break;
        H(a, 0x2E) = 0x2E6B;
        H(a, 0x32) = -0xD8C;
        H(a, 0x36) = 0x1768;
        func_80041718(a, 0, 8);
        a[0x78]++;
        break;
    case 4:
        {
        s16 k = -0xE54;
        s16 e;
        s32 d;
        d = (s16)(k - HU(a, 0x32)) >> 4;
        e = d;
        if (d >= -0xF) {
            e = -0x10;
        }
        H(a, 0x32) += e;
        if (H(a, 0x32) < -0xE53) {
            H(a, 0x32) = k;
            return 1;
        }
        }
        break;
    }
    return 0;
}

extern u8 D_800BF822;
s32 func_80130BA0(u8 *a)
{
    u8 *p = D_800E7E80;
    u8 *b;

    switch (a[0x78]) {
    case 0:
        b = func_80129784(a);
        if (b != 0) {
            *(u8 **)(a + 0x14) = b;
            func_800440E4(p, 0xCF, 2);
            func_8004ED0C(0x10, 4);
            func_8004D650(0x10, 1);
            a[0x78]++;
        }
        break;
    case 1:
        if (D_800BF80E != 0) {
            func_80041718(a, 7, 4);
            a[0x78]++;
        }
        break;
    case 2:
        if ((*(u8 **)(a + 0x38))[4] != 0) {
            (*(u8 **)(a + 0x14))[5] = 1;
            func_800440E4(p, 2, 4);
            a[0x78]++;
        }
        break;
    case 3:
        if (a[0x79] != 1) {
            return 0;
        }
        func_80041718(a, 9, 4);
        a[0x78]++;
        break;
    case 4:
        if (!(D_800BF822 & 1)) {
            return 1;
        }
        break;
    }
    return 0;
}

typedef struct { s32 x, y, z; } V3_0ce0;
u8 *func_8006FF10();
s32 func_80130CE0(u8 *a) {
    u8 *t;
    u8 *p;
    s32 v;
    u8 *g;
    u8 *e;
    u8 *n;

    t = D_800E7E80;
    p = *(u8 **)(a + 0x14);
    switch (a[0x78]) {
    case 0:
        if (a[0x79] == 1) {
            v = UH(p, 0x32);
            p[5] = 2;
            H(a, 0x40) = 0;
            H(a, 0x60) = v - 0x78;
            a[0x78]++;
        }
        break;
    case 1:
        H(p, 0x32) -= 4;
        if (H(a, 0x60) >= H(p, 0x32)) {
            H(p, 0x32) = H(a, 0x60);
            H(a, 0x40) = 0;
            a[0x78]++;
        }
        break;
    case 2:
        if (++H(a, 0x40) < 0x15) {
            return 0;
        }
        n = func_8003116C(0x91A, p + 0x2C, -10);
        if (n != 0) {
            func_80074590(0x90, 0x11, 0);
            func_80077B38(p, D_801486EC, 6);
            n[0x28] |= 0x80;
            H(a, 0x40) = 0;
        }
        a[0x78]++;
        break;
    case 3:
        if (++H(a, 0x40) < 0x15) {
            return 0;
        }
        H(a, 0x60) = UH(a, 0x60) + 0x78;
        a[0x78]++;
        break;
    case 4:
        H(p, 0x32) += 4;
        if (H(p, 0x32) < H(a, 0x60)) {
            return 0;
        }
        H(p, 0x32) = H(a, 0x60);
        p[5] = 1;
        func_80041718(a, 7, 4);
        a[0x78]++;
        break;
    case 5:
        if (a[0x79] != 1) {
            return 0;
        }
        func_800440E4(t, 0xCF, 2);
        a[0x78]++;
        break;
    case 6:
        g = D_800BF808;
        if (g[6] != 0) {
            p[5] = 0;
            func_800440E4(t, 2, 4);
            p[4] = 3;
            func_80041718(a, 0, 4);
            e = func_8006FF10(a, 0x11);
            if (e != 0) {
                *(V3_0ce0 *)(e + 0x2C) = *(V3_0ce0 *)(t + 0x2C);
            }
            *(u8 **)(g + 0x3C) = e;
            a[0x78]++;
        }
        break;
    case 7:
        if (!(D_800BF822 & 1)) {
            return 1;
        }
        break;
    }
    return 0;
}

s32 func_80130F84(u8 *a) {
    u8 *e = D_800E7E80;
    u8 *g;

    switch (a[0x78]) {
    case 0:
        func_800440E4(e, 0xBE, 4);
        a[0x78]++;
    case 1:
        if (((u8 *)W_d1fb(e, 0x38))[4] != 2) {
            return 0;
        }
        func_80074810(3, 0);
        func_80074590(0x2D, -0x12, 0);
        g = (u8 *)&D_800BF870;
        g[0x1CF] |= 0x20;
        a[0x78]++;
        break;
    case 2:
        H(a, 0x40) = 0;
        H(e, 0x2E) = 0x2D3B;
        e[5] = 0;
        e[7] = 0;
        e[6] = 0;
        H(e, 0x36) = 0x17F6;
        a[0x78]++;
        break;
    case 3:
        if (++H(a, 0x40) < 9) {
            return 0;
        }
        func_80074590(7, 0, 0);
        return 1;
    }
    return 0;
}

extern u8 D_800BF8E0;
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
void f_UpdateWaterTankGiantFishInteraction(u8 *a) {
    s32 d;
    s32 t;
    u8 *r;

    a[1] = 1;
    func_80077E7C(a);
    switch (a[5]) {
    case 0: {
        u8 *g = (u8 *)&D_800BF870;
        a[0x47] = 1;
        if (g[0xCE] != 0xFF) {
            a[5] = 1;
            break;
        }
        if (!(g[0x1CF] & 0x20)) {
            if (!(g[0x1CF] & 0x10)) {
                a[5] = 3;
            } else {
                H(a, 0x2E) = 0x2E6B;
                H(a, 0x32) = -0xE54;
                H(a, 0x36) = 0x1768;
                a[5] = 6;
            }
        } else {
            H(a, 0x2E) = 0x2DBB;
            H(a, 0x32) = -0xE54;
            H(a, 0x36) = 0x1698;
            a[5] = 8;
        }
        break;
    }
    case 1:
        if (a[0x2B] == 3) {
            func_80042354(1, 2);
            func_80040D68(a, D_800A3D70);
            a[0x70] = 2;
            a[6] = 0;
            a[5] = 2;
        }
        break;
    case 2:
        func_80041098(a);
        if (a[0x70] != 0xFF) {
            break;
        }
        switch (t = a[6]) {
        case 0: {
            u8 *g = (u8 *)&D_800BF870;
            if (g[0x6E] == 0) {
                func_80040D68(a, D_80146694);
                if (g[0x2E3] == 0) {
                    a[6] = 1;
                } else {
                    a[6] = 2;
                }
            } else if (g[0x2E3] == 0) {
                a[0x7A] = 0xC;
                func_80040D68(a, D_80146654);
                a[6] = 1;
            } else {
                func_80040D68(a, D_801467FC);
                a[6] = 2;
            }
            a[0x70] = 2;
            break;
        }
        case 2:
            if (D_800BF8DF == 0xFF) {
                a[0x7A] = 0xF;
            } else {
                a[0x7A] = 0xE;
            }
            func_80040D68(a, D_80146644);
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
        u8 *g = (u8 *)&D_800BF870;
        if (g[0x1CF] & 8) {
            if (g[0xCE] != 0xFF) {
                break;
            }
            func_80054198(D_800E7E80);
            func_80042354(1, 2);
            func_80040D68(a, D_801468F4);
            a[0x70] = 2;
            a[6] = 0;
            a[5] = 5;
        } else if (a[0x2B] == 3) {
            func_80042354(1, 2);
            func_80040D68(a, D_800A3D70);
            a[0x70] = 2;
            a[6] = 0;
            a[5] = 4;
        }
        break;
    }
    case 4:
        func_80041098(a);
        if (a[0x70] != 0xFF) {
            break;
        }
        switch (a[6]) {
        case 0:
            if (D_800BF8DF == 0xFF) {
                a[0x7A] = 0xF;
            } else {
                a[0x7A] = 0xE;
            }
            func_80040D68(a, D_80146644);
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
            func_80041098(a);
            if (a[0x70] == 0xFF) {
                a[0x47] = 1;
                a[5] = 6;
            }
        }
        break;
    case 6:
        if (a[0x2B] == 3) {
            func_80042354(1, 2);
            func_80040D68(a, D_800A3D70);
            a[0x70] = 2;
            a[6] = 0;
            a[5] = 7;
        }
        break;
    case 7:
        func_80041098(a);
        if (a[0x70] != 0xFF) {
            break;
        }
        switch (a[6]) {
        case 0:
            func_80040D68(a, D_80146954);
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
            func_80042354(1, 2);
            func_80040D68(a, D_800A3D70);
            a[0x70] = 2;
            a[6] = 0;
            a[5] = 9;
        }
        break;
    case 9:
        func_80041098(a);
        if (a[0x70] != 0xFF) {
            break;
        }
        switch (a[6]) {
        case 0:
            if (D_800BF8E0 == 0) {
                func_80040D68(a, D_8014682C);
                a[6] = 1;
            } else {
                a[0x7A] = 9;
                func_80040D68(a, D_80146674);
                a[6] = 2;
            }
            a[0x70] = 2;
            break;
        case 1:
            func_80040D68(a, D_8014683C);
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
        if (!(D_1F80017C_0fe7 & 0x1F) && a[0x47] != 0) {
            if (a[5] < 6) {
                d = -0x3C;
            } else {
                d = 0x64;
            }
            H(a, 0x32) += d;
            r = (u8 *)func_8011B344(a + 0x2C, -0xA, 0x14, 0xC8);
            H(a, 0x32) -= d;
            if (r != 0) {
                r[0x28] |= 0x80;
            }
        }
        break;
    }
    func_8004190C(a);
}

#define HU(p,o) (*(u16 *)((u8 *)(p) + (o)))
s32 func_8013169C(u8 *a) {
    u8 *o;

    switch (a[0x78]) {
    case 0:
        o = func_80031220(0x916, 0, -0x1E);
        if (o != NULL) {
            W_bd21(o, 0x10) = (s32)a;
        }
        a[0x78]++;
        break;
    case 1:
        H(a, 0x32) += 0x10;
        if (H(a, 0x32) < -0x2104) break;
        H(a, 0x32) = -0x2104;
        H(a, 0x40) = 0;
        a[0x78]++;
        break;
    case 2:
        if (++H(a, 0x40) < 0x1E) break;
        H(a, 0x2E) = 0x35B1;
        H(a, 0x36) = 0x164C;
        a[0x78]++;
        break;
    case 3:
        {
        s16 k = -0x21CC;
        s16 e;
        s32 d;
        d = (s16)(k - HU(a, 0x32)) >> 4;
        e = d;
        if (d >= -0xF) {
            e = -0x10;
        }
        H(a, 0x32) += e;
        if (H(a, 0x32) < -0x21CB) {
            H(a, 0x56) = -func_80085690((s16)(0x169C - HU(a, 0x36)), (s16)(0x3481 - HU(a, 0x2E)));
            H(a, 0x48) = func_80083F50(H(a, 0x56)) >> 4;
            H(a, 0x4C) = -func_80083E80(H(a, 0x56)) >> 4;
            H(a, 0x4A) = -0x2800;
            H(a, 0x50) = 0x1A0;
            H(a, 0x44) = 0xC00;
            H(a, 0x32) = k;
            func_80074590(7, 2, 0);
            func_80041718(a, 0xB, 8);
            a[0x78]++;
        }
        }
        break;
    case 4:
        W_bd21(a, 0x2C) += H(a, 0x48) * H(a, 0x44);
        W_bd21(a, 0x34) += H(a, 0x4C) * H(a, 0x44);
        if (H(a, 0x2E) <= 0x3481) {
            H(a, 0x2E) = 0x3481;
            H(a, 0x36) = 0x169C;
        }
        H(a, 0x4A) += H(a, 0x50);
        if (H(a, 0x4A) >= 0x3800) {
            H(a, 0x4A) = 0x3800;
        }
        W_bd21(a, 0x30) += H(a, 0x4A) << 8;
        if (H(a, 0x4A) >= 0 && H(a, 0x32) >= -0x22C2) {
            H(a, 0x2E) = 0x3481;
            H(a, 0x32) = -0x22C2;
            H(a, 0x36) = 0x169C;
            func_80041718(a, 1, 8);
            return 1;
        }
        break;
    }
    return 0;
}

#define HU(p,o) (*(u16 *)((u8 *)(p) + (o)))
s32 func_80131964(u8 *a) {
    s32 d;

    switch (a[0x78]) {
    case 0:
        H(a, 0x56) = -func_80085690((s16)(0x1750 - HU(a, 0x36)), (s16)(0x3332 - HU(a, 0x2E)));
        H(a, 0x48) = func_80083F50(H(a, 0x56)) >> 4;
        H(a, 0x4C) = -func_80083E80(H(a, 0x56)) >> 4;
        H(a, 0x4A) = -0x1800;
        H(a, 0x50) = 0x1A0;
        H(a, 0x44) = 0xC00;
        func_80041718(a, 0xB, 8);
        a[0x78]++;
        break;
    case 1:
        W_bd21(a, 0x2C) += H(a, 0x48) * H(a, 0x44);
        W_bd21(a, 0x34) += H(a, 0x4C) * H(a, 0x44);
        if (H(a, 0x2E) <= 0x3332) {
            H(a, 0x2E) = 0x3332;
            H(a, 0x36) = 0x1750;
        }
        H(a, 0x4A) += H(a, 0x50);
        if (H(a, 0x4A) >= 0x3800) {
            H(a, 0x4A) = 0x3800;
        }
        W_bd21(a, 0x30) += H(a, 0x4A) << 8;
        if (H(a, 0x32) < -0x2104) break;
        H(a, 0x2E) = 0x3332;
        H(a, 0x32) = -0x2104;
        H(a, 0x36) = 0x1750;
        func_80041718(a, 0, 8);
        func_80074590(7, 2, 0);
        H(a, 0x32) += 0x46;
        func_800312D4(0x90A, a + 0x2C, -10);
        H(a, 0x32) -= 0x46;
        a[0x78]++;
        break;
    case 2:
        {
        s16 k = -0x21CC;
        s16 e;
        d = (s16)(k - HU(a, 0x32)) >> 4;
        e = d;
        if (d >= -0xF) {
            e = -0x10;
        }
        H(a, 0x32) += e;
        if (H(a, 0x32) < -0x21CB) {
            H(a, 0x32) = k;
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
        g = (u8 *)&D_800BF870;
        a[0xBF] = 0;
        if (g[0x72] == 0xFF) {
            H(a, 0x2E) = 0x3481;
            H(a, 0x36) = -0x22C2;
            H(a, 0x32) = 0x169C;
            a[5] = 4;
        } else {
            H(a, 0x2E) = 0x3332;
            H(a, 0x36) = 0x1750;
            if (g[0x72] == 0) {
                H(a, 0x32) = -0x2104;
                a[5] = 1;
            } else {
                H(a, 0x32) = -0x21CC;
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
            func_80077E7C(a);
            k = -0x21CC;
            d = (s16)(k - U(a, 0x32)) >> 4;
            if (d >= -0xF) {
                d = -0x10;
            }
            H(a, 0x32) += d;
            if (H(a, 0x32) < -0x21CB) {
                H(a, 0x32) = k;
                if (D_800BF8E0 == 0) {
                    func_80040D68(a, D_8014683C);
                } else {
                    func_80040D68(a, D_801468DC);
                }
                a[0x70] = 2;
                a[6]++;
            }
            break;
        case 2:
            a[1] = 1;
            func_80077E7C(a);
            func_80041098(a);
            if (a[0x70] == 0xFF) {
                D_800BFA3B = 2;
                a[6] = 0;
                a[5]++;
            }
            break;
        }
        break;
    case 2:
        if (func_8007778C(a)) {
            t = a[0x2B];
            if (t == 3) {
                func_80042354(1, 2);
                func_80040D68(a, D_800A3D90_b2d8);
                a[0x70] = 2;
                a[6] = 0;
                a[5] = t;
                a[0xBF] = 0;
            }
        }
        break;
    case 3:
        func_80041098(a);
        switch (a[6]) {
        case 0:
            n = 1;
            a[1] = n;
            if (a[0x70] == 0xFF) {
                if (D_800BFB58 != 0) {
                    func_80040D68(a, D_80146ACC);
                    a[0x5F] = n;
                    a[6] = 2;
                } else {
                    a[0x7A] = 9;
                    func_80040D68(a, D_80146674);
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
                func_800521F4(0, 1, 0x80, 2);
                break;
            case 12:
            case 13:
            case 14:
            case 15:
                m = 0xF;
                func_800521F4(0, 0, 0xA0, 6);
                break;
            case 16:
            case 17:
            case 18:
            case 19:
                m = 0x1F;
                func_800521F4(0, 0, 0xF0, 4);
                break;
            case 20:
            default:
                m = 0;
                a[6]++;
                break;
            }
            if (D_800BFA3B < 0x15) {
                e = D_800E8008;
                H(e, 0x3A) = U(a, 0x4E);
                H(e, 0x3E) = U(a, 0x50);
                H(e, 0x42) = U(a, 0x52);
                half = m >> 1;
                if (m != 0) {
                    H(e, 0x3A) += half - (m & func_8009A450());
                    H(e, 0x3E) += half - (m & func_8009A450());
                    H(e, 0x42) += half - (m & func_8009A450());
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
            func_80077E7C(a);
        }
        break;
    }
    func_8004190C(a);
    if (a[0xBF] != 0) {
        a[8] = 0xC;
    }
}

extern u8 D_80146684[];
#define UH_09aa(o) (*(s16 *)(a + (o)))
void f_UpdateAwakeGiantFishInteraction(u8 *a) {
    u8 *g;

    switch (a[5]) {
    case 0:
        UH_09aa(0x2E) = 0x3332;
        UH_09aa(0x32) = -0x21CC;
        a[0x7B] = 0;
        UH_09aa(0x36) = 0x1750;
        a[5]++;
    case 1:
        if (func_8007778C(a) != 0 && a[0x2B] == 3) {
            func_80042354(1, 2);
            func_80040D68(a, D_800A3D90_b2d8);
            a[0x70] = 2;
            a[6] = 0;
            a[5] = 2;
        }
        break;
    case 2:
        a[1] = 1;
        func_80077E7C(a);
        func_80041098(a);
        if (a[0x70] == 0xFF) {
            switch (a[6]) {
            case 0:
                g = (u8 *)&D_800BF870;
                if (g[0x73] != 0xFF) {
                    a[0x7A] = 0xB;
                } else if (*(u16 *)(g + 0x5E6) & 0x100) {
                    a[0x7A] = 0xD;
                } else {
                    a[0x7A] = 0xC;
                }
                func_80040D68(a, D_80146684);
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
    func_8004190C(a);
}

extern s32 D_800ECFA0;
extern u8 D_8014168C_4b7c[];
void f_UpdateGiantFishActor(u8 *a)
{
    switch (a[4]) {
    case 0:
        switch (a[3]) {
        case 0:
            if (func_800519E0(a, 0xB, D_800ECFA0, D_8014168C_4b7c) != 0) {
                return;
            }
            *(s16 *)(a + 0x80) = 0xAA;
            *(s16 *)(a + 0x82) = 0x154;
            *(s16 *)(a + 0x84) = 0x154;
            *(s16 *)(a + 0x86) = 0x3AC;
            break;
        case 1:
            if (func_800519E0(a, 0xC, D_800ECFA0, D_8014168C_4b7c) != 0) {
                return;
            }
            func_80051B04(*(u8 **)(a + ((a[9] - 1) << 2) + 0xC0), 0x12, 0xB);
            *(s16 *)(a + 0x80) = 0x96;
            *(s16 *)(a + 0x82) = 0x12C;
            *(s16 *)(a + 0x84) = 0x12C;
            *(s16 *)(a + 0x86) = 0x384;
            break;
        }
        *(s32 *)(a + 0x3C) = D_800ECFA8;
        func_80040CDC(a, D_80148E68, D_800A3D18);
        a[0x7B] = 0;
        func_80041718(a, 0, 0);
        a[0] = 9;
        *(s16 *)(a + 0x56) = 0x92E;
        a[0x2B] = 0;
        a[0x29] = 0;
        *(s16 *)(a + 0x58) = 0;
        *(s16 *)(a + 0x54) = 0;
        if (a[3] == 1) {
            if (D_800BF8E2 != 0xFF) {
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

extern u8 D_800BFB53;
s32 func_80132468(void)
{
    if (D_800BFB53 != 0) {
        return 0x3;
    }
    return 0x2;
}

extern s16 D_1F800192;
s32 func_80132488(u8 *a) {
    u8 *g = D_800E7E80;
    s16 v;
    switch (a[0x78]) {
    case 0:
        func_80054DAC(g, 2, 4);
        D_1F800190 = 0;
        D_1F800192 = 0;
        g[5] = 0x1F;
        g[6] = 0;
        H(a, 0x72) = 0;
        a[0x78]++;
        break;
    case 1:
        if (D_800BFA3F & 0x80) {
            if (++H(a, 0x72) >= 0x10) {
                return 1;
            }
        } else {
            H(a, 0x72) = 0;
        }
        break;
    default:
        return 0;
    }
    return 0;
}

extern u8 D_800E7E80[];
extern u8 D_800BF81E;
extern s32 D_1F80023C;
s32 func_80132564(u8 *a)
{
    u8 *t = D_800E7E80;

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
        func_8004ED0C(t[0x6F], 3);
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

extern u8 D_800E7E80[];
s32 func_8013263C(u8 *a)
{
    u8 *t = D_800E7E80;

    switch (a[0x78]) {
    case 0:
        D_800BF81E = 0;
        t[4] = 4;
        t[5] = 0x21;
        t[6] = 0;
        t[7] = 0;
        D_1F80023C = *(s32 *)(t + 4);
        if (t[0x6F] == 0) {
            func_8004ED0C(0x11, 0);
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
    if (M2C_FIELD(arg0, s16 *, 0x72) != 0) {
        M2C_FIELD(arg0, s8 *, 0xBF) = 1;
    } else {
        M2C_FIELD(arg0, s8 *, 0xBF) = 0;
    }
    return 1;
}

s32 func_80132740(void *arg0) {
    M2C_FIELD(arg0, u8 *, 0x7B) = (u8) M2C_FIELD(arg0, u8 *, 0x72);
    return 1;
}

s32 func_80132754(s32 arg0) {
    void *temp_v0;

    temp_v0 = func_80031220(0x919, 0, -0x1E);
    if (temp_v0 != NULL) {
        M2C_FIELD(temp_v0, s32 *, 0x10) = arg0;
    }
    return 1;
}

s32 func_80132794(void *arg0) {
    M2C_FIELD(arg0, u8 *, 0x5F) = (u8) M2C_FIELD(arg0, u8 *, 0x72);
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
        g = D_800ECF58;
        if (func_800519E0(a, 0xF, *(s32 *)(g + 0x64), D_801416E4) != 0) {
            break;
        }
        *(s32 *)(a + 0x3C) = *(s32 *)(g + 0x68);
        func_80051B04(*(u8 **)(a + 0xC4), 0x19, 0x10);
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
        func_8004766C(a);
        func_8012DE84(a, *(s16 *)(a + 0x32));
        *(s16 *)(a + 0x32) = D_1F8001A4_f18c + 0x28;
        *(s16 *)(a + 0x7A) = D_1F8001A4_f18c;
        *(s16 *)(a + 0x7C) = *(s16 *)(a + 0x2E);
        *(s16 *)(a + 0x7E) = *(s16 *)(a + 0x36);
        func_80049674(a);
        *(s16 *)(a + 0x60) = D_1F8001A0_b0de;
        *(s16 *)(a + 0x56) = D_1F8001A0_b0de;
        a[0xBE] = 0;
        if (func_801352CC(a) != 0) {
            *(s16 *)(a + 0x56) = (D_1F8001A0_b0de + 0x800) & 0xFFF;
            a[0xBE] ^= 1;
        }
        break;
    case 1:
        func_80135354(a);
        if (a[0x2B] != 0) {
            a[0x2B]--;
        } else {
            if (D_800BF809 != 0 || D_1F800137 != 0) {
                break;
            }
            *(s16 *)(a + 0x6A) = func_80076D68(a);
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
            func_800518FC(a);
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
            if (D_800BF809 != 0 || D_1F800137 != 0) {
                break;
            }
            if (*(s16 *)(a + 0x74) == 0) {
                func_80076D68(a);
            }
            func_8013404C(a);
            break;
        case 1:
            func_8007778C(a);
            func_80076D68(a);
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
            if (func_80080750(a, *(u8 **)(a + 0xC0), 2) != 0) {
                a[4] = 3;
                return;
            }
            a[5] = 2;
        case 2:
        case 7:
        case 8:
        c2:
            func_8007778C(a);
            func_801345B4(a);
            break;
        }
        a[0x29] = 0;
        a[0x5F] = 0;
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
        H(a, 0x40) = 0x1E;
        a[6]++;
        break;
    case 1:
        if (--H(a, 0x40) > 0) break;
        func_80135630(a, 1, 2);
        H(a, 0x40) = 0x5A;
        if (func_801352CC(a) != 0) {
            H(a, 0x6E) = 0;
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
            H(a, 0x6E) = 0;
            a[6] = 2;
            break;
        }
        if (r == 0) {
            if (--H(a, 0x40) != 0) break;
            a[5] = 10;
            a[6] = 2;
            H(a, 0x40) = 0x5A;
            break;
        }
        a[6] = 0;
        k = func_8009A450() & 0xF;
        if (a[0x2A] == 0x1C && a[0xBE] == 0 && H(a, 0x32) < -0x1D4B) {
            r = 3;
            k = 0xF;
            a[0x47] = 1;
        }
        a[5] = D_80146DE4[r - 1][k];
        H(a, 0x40) = D_80146E14[r - 1][k];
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
        H(a, 0x44) = 0xC00;
        func_80135630(a, 3, 6);
        a[6]++;
        break;
    case 1:
        if (--H(a, 0x40) < 11) {
            f = 1;
        } else if (a[0x5F] & 2) {
            f = (a[0xBE] ^ (a[0x5F] & 1)) ^ 1;
        }
        f |= (s16)func_801349CC(a);
        if (func_80135424(a, 0, 0, 8) == -1) break;
        func_801354F4(a);
        if (f) {
            H(a, 0x40) = 10;
            func_80135630(a, 1, 10);
            a[6]++;
        }
        break;
    case 2:
        H(a, 0x44) -= 0x100;
        func_801349CC(a);
        if (func_80135424(a, 0, 0, 8) == -1) break;
        func_801354F4(a);
        if (--H(a, 0x40) == 0) {
            a[5] = 10;
            a[6] = 0;
            H(a, 0x40) = 2;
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
        H(a, 0x32) += 0x14;
        if (H(a, 0x32) < H(a, 0x7A) + 0xC8) break;
        H(a, 0x32) = H(a, 0x7A) + 0xC8;
        H(a, 0x44) = 0x1800;
        H(a, 0x42) = 0xF;
        func_80135630(a, 4, 6);
        a[6]++;
        break;
    case 2:
        func_80134904(a);
        if (H(a, 0x70) < 0x259 && --H(a, 0x42) <= 0) {
            func_80135630(a, 1, 6);
            H(a, 0x78) = 0;
            H(a, 0x40) = 0;
            a[5] = 8;
            a[6] = 2;
            break;
        }
        if (--H(a, 0x40) <= 0) {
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

#define HU(p,o) (*(u16 *)((u8 *)(p) + (o)))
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
        H(a, 0x40) = 0x2D;
        a[6]++;
        H(pos, 2) = H(a, 0x2E) + ((func_80083F50(H(a, 0x56)) * 90) >> 12);
        H(pos, 6) = H(a, 0x32) - 0x28;
        H(pos, 10) = H(a, 0x36) + ((-func_80083E80(H(a, 0x56)) * 90) >> 12);
        o = func_800313A0(0x905, pos, -10, a + 0x54);
        if (o != NULL) {
            W_bd21(o, 0x10) = (s32)a;
        }
        break;
    case 1:
        if (--H(a, 0x40) != 0) break;
        H(a, 0x40) = 0xF;
        func_80135194(a);
        a[6]++;
        break;
    case 2:
        if (--H(a, 0x40) != 0) break;
        v[1] = H(a, 0x32) - D_80146E4C[H(a, 0x72)];
        r = D_80146E54[H(a, 0x72)];
        v[0] = H(a, 0x2E) + ((func_80083F50(H(a, 0x56)) * r) >> 12);
        v[2] = H(a, 0x36) + ((-func_80083E80(H(a, 0x56)) * r) >> 12);
        func_8012E61C((s16)(H(a, 0x72) + 1), a, v);
        if (a[1] != 0) {
            func_80074590(0x88, 0x1D, 0x1E);
        }
        a[5] = 10;
        a[6] = 0;
        H(a, 0x40) = 6;
        break;
    case 3:
        if (H(a, 0x6A) != 1) break;
        a[5] = 10;
        a[6] = 0;
        H(a, 0x40) = 6;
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
        H(a, 0x40) = 1;
        a[6]++;
        break;
    case 1:
        if (func_80135158(a) == -1) break;
        if ((s16)func_80135574(a, 0x64, 0x12C) == 0) break;
        if (--H(a, 0x40) > 0) break;
        H(a, 0x44) = 0x1E00;
        H(a, 0x40) = 0x32;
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
            if (--H(a, 0x40) <= 0) {
                f = 1;
            } else if (func_801352CC(a) != 0) {
                func_80134904(a);
                if (H(a, 0x70) >= 0xC8) {
                    f = 1;
                }
            }
            if (f == 0) break;
        }
        func_80135630(a, 0xC, 0xA);
        H(a, 0x6E) = 0;
        a[6]++;
        break;
    case 3:
        func_80134B2C(a, 3, 1);
        H(a, 0x44) -= 0x100;
        func_801349CC(a);
        if (func_80135424(a, 0, 1, 5) == -1) break;
        func_801354F4(a);
        if (func_80134814(a) != 0) {
            H(a, 0x44) = -H(a, 0x44);
            a[6]++;
        }
        break;
    case 4:
        func_80134B2C(a, 3, 2);
        H(a, 0x44) += 0x100;
        if (H(a, 0x44) >= 0) {
            H(a, 0x44) = -0x80;
        }
        func_801349CC(a);
        f = func_80135424(a, 0, 1, 5);
        if (f == -1) break;
        func_801354F4(a);
        if (f != 0) {
            a[5] = 10;
            a[6] = 0;
            H(a, 0x40) = 4;
        }
        break;
    }
}

s32 func_80135158();
s32 func_80134904(u8 *a);
extern s16 D_1F8001A6_46ee;
void func_801336F0(u8 *a) {
    s32 r;

    switch (a[6]) {
    case 0:
        if (func_80135158(a) == -1) break;
        func_80135630(a, 0xD, 6);
        a[0x5E] = 1;
        H(a, 0x40) = 0x2D;
        a[6]++;
        func_80134B2C(a, 0, 3);
        break;
    case 1:
        H(a, 0x40)--;
        H(a, 0x32) += 0x14;
        if (H(a, 0x32) < H(a, 0x7A) + 0xC8) break;
        H(a, 0x32) = H(a, 0x7A) + 0xC8;
        func_80135630(a, 1, 6);
        a[6]++;
        break;
    case 2:
        if (a[0x47] != 0) {
            if (a[0xBE] != 0) {
                a[6] = 5;
                break;
            }
            H(a, 0x6E) = 0;
            a[6] = 4;
            break;
        }
        if (--H(a, 0x40) > 0) break;
        func_80134904(a);
        if (H(a, 0x70) >= 0x12D) {
            a[5] = 9;
            a[6] = 1;
            break;
        }
        a[6]++;
    case 3:
        if (func_801352CC(a) != 0) {
            H(a, 0x6E) = 0;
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
            H(a, 0x58) = func_80135230(a);
        } else {
            H(a, 0x58) = 0x100;
        }
        H(a, 0x4A) = -0x2400;
        H(a, 0x44) = (u32)(func_80083E80(H(a, 0x58)) * 3) >> 1;
        a[0xBF] = 1;
        func_80135630(a, 0xF, 4);
        H(a, 0x40) = 1;
        a[6]++;
    case 6:
        if (H(a, 0x7A) >= H(a, 0x32) - 0x8C) {
            func_80134B2C(a, 0xA, 0);
            a[0x5E] = 0;
            a[6]++;
        }
    case 7:
        func_801349CC(a);
        H(a, 0x4A) += 0x180;
        if (H(a, 0x4A) >= 0) {
            func_80135630(a, 0x10, 4);
            H(a, 0x58) = 0;
            a[6] = 8;
            a[0xBF]++;
        } else if (func_800493E8(a, 0, -0x8C) != 0) {
            func_80135630(a, 0x10, 4);
            H(a, 0x4A) = 0;
            H(a, 0x58) = 0;
            a[6] = 8;
            a[0xBF]++;
        }
        func_801354F4(a);
        break;
    case 8:
        func_801349CC(a);
        H(a, 0x4A) += 0x180;
        if (H(a, 0x4A) >= 0x1000) {
            H(a, 0x4A) = 0x1000;
        }
        r = func_80049250(a, 0, 0x50);
        if (r == 1 || a[0x29] != 0) {
            if (H(a, 0x40) == 0) {
                if (func_80077768((s16)-func_80085690((s16)(HU(a, 0x7C) - HU(a, 0x2E)), (s16)(HU(a, 0x7E) - HU(a, 0x36))), H(a, 0x56), 1) != 0) {
                    a[0xBE] ^= 1;
                    H(a, 0x56) = (H(a, 0x56) + 0x800) & 0xFFF;
                }
                H(a, 0x40)--;
            } else if (H(a, 0x40) > 0) {
                H(a, 0x40)--;
            }
            a[0xBF] = 1;
            H(a, 0x4A) = -0x1400;
            a[6] = 7;
            if (a[1] != 0) {
                func_80074590(0xF, -5, 0);
            }
        } else if (r == 2) {
            if (((*(u16 *)&D_1F8001A6_46ee) & 0xF00) == 0x700) {
                a[4] = 3;
                return;
            }
            func_80134B2C(a, 0xA, 0);
            if (a[0x2A] == 0x1C && H(a, 0x32) < -0x1D4C) {
                func_8012DE84(a, H(a, 0x32));
                a[0x47] = 1;
            } else if (a[3] >= 4 && D_1F8001A4_f18c >= -0x1388) {
                if (a[1] != 0) {
                    func_80074590(0x1B, 0, 0);
                    func_800315D4(a + 0x2C);
                }
                a[4] = 3;
            } else {
                a[0x47] = 0;
            }
            H(a, 0x7A) = (*(u16 *)&D_1F8001A4_f18c);
            a[6]++;
        }
        func_801354F4(a);
        break;
    case 9:
        H(a, 0x44) -= 0x100;
        if (H(a, 0x44) <= 0) {
            H(a, 0x44) = 0;
        }
        func_801349CC(a);
        H(a, 0x4A) -= 0x140;
        if (H(a, 0x4A) > 0) break;
        a[0xBF] = 0;
        func_80135630(a, 1, 6);
        a[6]++;
        break;
    case 10:
        if (func_80135158(a) == -1) break;
        H(a, 0x32) -= 0x14;
        if (H(a, 0x32) > H(a, 0x7A) + 0x28) break;
        H(a, 0x32) = H(a, 0x7A) + 0x28;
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
        if (H(a, 0x7A) >= H(a, 0x32) - 0x8C) {
            func_80134B2C(a, 0, 3);
            a[6]++;
        }
    case 2:
        H(a, 0x32) -= 0x14;
        if (H(a, 0x32) > H(a, 0x7A) + 0x28) break;
        H(a, 0x32) = H(a, 0x7A) + 0x28;
        func_80135630(a, 5, 6);
        H(a, 0x40) = 0x3C;
        a[0x5E] = 0;
        a[6] = 3;
        break;
    case 3:
        func_80135574(a, 0x14, 0xC8);
        if (HU(W_bd21(a, 0x38), 4) != 1) break;
        o = func_8003116C(0x904, a + 0x2C, -10);
        if (o != NULL) {
            W_bd21(o, 0x10) = (s32)a;
        }
        a[6]++;
        break;
    case 4:
        func_80135574(a, 0x14, 0xC8);
        if (--H(a, 0x40) > 0) break;
        if (H(a, 0x78) == 0) {
            a[5] = 10;
            a[6] = 0;
            H(a, 0x40) = 6;
        } else {
            a[5] = 0;
            a[6] = 0;
            func_80051B04(W_bd21(a, 0xC4), 0x19, 0x10);
            func_80135630(a, 0, 6);
            H(a, 0x78) = 0;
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
        func_80135630(a, 2, H(a, 0x40));
    case 1:
        H(a, 0x40) = 0x5A;
        a[6] = 2;
        break;
    case 2:
        if (func_80134904(a) != 0) goto hit;
        if (--H(a, 0x40) != 0) break;
        dx = HU(a, 0x7C) - HU(a, 0x2E);
        dz = HU(a, 0x7E) - HU(a, 0x36);
        H(a, 0x78) = 1;
        H(a, 0x40) = func_80084080(dx * dx + dz * dz) / 24;
        if (func_80077768((s16)-func_80085690(dx, dz), H(a, 0x56), 0) != 0) {
            a[5] = 3;
            a[6] = 0;
        } else {
            H(a, 0x6E) = 0;
            a[6]++;
        }
        break;
    hit:
        a[5] = 1;
        a[6] = 1;
        H(a, 0x40) = 0x1E;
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

    func_8004766C(a);
    switch (a[6]) {
    case 0:
        if (a[1] != 0) {
            func_80074590(0x84, 0, 0);
        }
        if (!(a[0x1B] & 0x40)) {
            func_800331D8(a, W_bd21(a, 0xC0), -0x64, 0);
            a[0x1B] |= 0x40;
        }
        func_80051B04(W_bd21(a, 0xC4), 0x19, 0xF);
        func_80135630(a, 0x12, 0);
        func_80049760(a);
        if (H(a, 0x6E) != -1) {
            v = (*(u16 *)&D_1F8001A0_b0de);
            H(a, 0x6E) = -1;
            H(a, 0x60) = v;
            if (a[0xBE] != 0) {
                H(a, 0x56) = (v + 0x800) & 0xFFF;
            } else {
                H(a, 0x56) = v;
            }
        }
        H(a, 0x50) = 0x100;
        a[0xBF] = 2;
        H(a, 0x40) = 0x64;
        H(a, 0x58) = 0;
        H(a, 0x4A) = 0;
        H(a, 0x44) = 0;
        a[0x2B] = 0;
        switch (a[5]) {
        case 4:
            func_80077E20(a, 0x60, 0x60, 0x81);
            H(a, 0x74) = 1;
            break;
        case 5:
            func_80077E20(a, 0xFF, 0x40, 0x40);
            H(a, 0x74) = 0;
            break;
        }
        if (H(a, 0x32) >= H(a, 0x7A)) {
            a[6] = 3;
            a[0x46] = 0;
            func_80135630(a, 0x11, 8);
            break;
        }
        a[6]++;
        break;
    case 1:
        H(a, 0x4A) += H(a, 0x50);
        if (H(a, 0x4A) >= 0x1800) {
            H(a, 0x4A) = 0x1800;
        }
        H(a, 0x32) += H(a, 0x4A) >> 7;
        r = func_80049250(a, 0, 0x50);
        if (r == 1 || a[0x29] != 0) {
            a[0x46] = 1;
            a[6] = 4;
        } else if (r == 2) {
            if (((*(u16 *)&D_1F8001A6_46ee) & 0xF00) == 0x700) {
                a[4] = 3;
                return;
            }
            if (a[3] >= 4 && D_1F8001A4_f18c >= -0x1388) {
                if (a[1] != 0) {
                    func_80074590(0x1B, 0, 0);
                    func_800315D4(a + 0x2C);
                }
                a[4] = 3;
                return;
            }
            func_80134B2C(a, 0, 3);
            if (a[0x2A] == 0x1C && H(a, 0x32) < -0x1D4C) {
                a[0x47] = 1;
            } else {
                a[0x47] = 0;
            }
            a[0x46] = 0;
            H(a, 0x7A) = (*(u16 *)&D_1F8001A4_f18c);
            func_80135630(a, 0x11, 8);
            H(a, 0x50) = 0x180;
            a[6]++;
        }
        func_801354F4(a);
        break;
    case 2:
        H(a, 0x4A) -= H(a, 0x50);
        H(a, 0x32) += H(a, 0x4A) >> 7;
        if (H(a, 0x4A) > 0) break;
        a[6]++;
        break;
    case 3:
        H(a, 0x32) -= 0x14;
        if (H(a, 0x32) > H(a, 0x7A) + 0x28) break;
        H(a, 0x32) = H(a, 0x7A) + 0x28;
        a[6]++;
        break;
    case 4:
        if (a[0x46] == 0) {
            func_8012DE84(a, H(a, 0x32));
            if ((u16)(HU(a, 0x7A) - (*(u16 *)&D_1F8001A4_f18c) + 0x140) < 0x281) {
                H(a, 0x7A) = (*(u16 *)&D_1F8001A4_f18c);
                func_80135574(a, 0x64, 0x12C);
            } else {
                H(a, 0x4A) = 0;
                a[6] = 1;
                func_80135630(a, 0x12, 4);
            }
        } else {
            H(a, 0x32) += 8;
            if (func_80049250(a, 0, 0x50) == 2 && D_1F8001A4_f18c <= H(a, 0x32) && ((*(u16 *)&D_1F8001A6_46ee) & 0xF00) == 0x100) {
                a[0x46] = 0;
                H(a, 0x7A) = (*(u16 *)&D_1F8001A4_f18c);
            }
        }
        if (--H(a, 0x40) != 0) break;
        a[0] = 1;
        a[4] = 1;
        func_80051B04(W_bd21(a, 0xC4), 0x19, 1);
        if (a[0x46] == 0) {
            if (a[0x47] == 0) {
                a[5] = 1;
                a[6] = 1;
                func_80135630(a, 1, 6);
                H(a, 0x40) = 0x1E;
            } else {
                a[5] = 8;
                a[6] = 0;
            }
        } else {
            a[5] = 8;
            a[6] = 8;
            func_80135630(a, 0x10, 8);
            H(a, 0x44) = 0x800;
            H(a, 0x40) = 0;
            a[0xBF] = 2;
        }
        a[7] = 0;
        a[0xD] = 0;
        H(a, 0x74) = 0;
        a[0x1B] &= 0xBF;
        break;
    }
}

void func_801345B4(u8 *a) {
    s32 dx, dy, dz;

    switch (a[6]) {
    case 0:
        a[0x2A] = D_1F800207;
        a[0x1B] &= 0xBF;
        func_80051B04(W_bd21(a, 0xC4), 0x19, 0xF);
        func_80135630(a, 0x14, 0);
        if (func_80077768(a[0x2B] << 4, H(a, 0x56), 0) != 0) {
            H(a, 0x48) = -func_80083F50(H(a, 0x56)) >> 4;
            H(a, 0x4C) = func_80083E80(H(a, 0x56)) >> 4;
        } else {
            H(a, 0x48) = func_80083F50(H(a, 0x56)) >> 4;
            H(a, 0x4C) = -func_80083E80(H(a, 0x56)) >> 4;
        }
        H(a, 0x4A) = -0x200;
        H(a, 0x44) = 0x1000;
        switch (a[5]) {
        case 7:
            func_80077E20(a, 0x60, 0x60, 0x81);
            break;
        case 8:
            func_80077E20(a, 0xFF, 0x40, 0x40);
            break;
        }
        if (a[1] != 0) {
            func_80074590(0x86, 0, 0);
        }
        H(a, 0x40) = 0x14;
        a[6]++;
        break;
    case 1:
        W_bd21(a, 0x2C) += H(a, 0x48) * H(a, 0x44);
        W_bd21(a, 0x34) += H(a, 0x4C) * H(a, 0x44);
        W_bd21(a, 0x30) += H(a, 0x4A) * H(a, 0x44);
        H(a, 0x58) += 0x180;
        func_8004766C(a);
        if (H(a, 0x40) != 0) {
            H(a, 0x40)--;
        } else if (func_800495DC(a, 0x5A, 0x5A) != 0) {
            if (a[1] != 0) {
                func_80074590(0x1B, 0, 0);
                func_800315D4(a + 0x2C);
            }
            a[4] = 3;
            break;
        }
        H(a, 0x4A) += 0x30;
        if (H(a, 0x4A) > 0x1000) {
            H(a, 0x4A) = 0x1000;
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

extern s16 D_800E7FFE;
extern s32 func_80135388();
s32 func_80134904(u8 *a)
{
    s16 dx, dz;
    s16 d;

    if (D_800E7FFE & 0x8200) {
        return 0;
    }
    if (!func_80135388(a)) {
        return 0;
    }
    dx = D_1F800160_3621 - *(u16 *)(a + 0x2E);
    dz = D_1F800164_7d8c - *(u16 *)(a + 0x36);
    d = func_80084080(dx * dx + dz * dz);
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
    func_8004766C(a);
    if (func_80045CAC(a, 0x64, 0, ang)) {
        return 1;
    }
    if (func_800468AC(a, 0x12C, 0, ang)) {
        return 1;
    }
    func_800492B0(a, 0x1F4, 0x8C, ang);
    return *(s16 *)(a + 0x32) < D_1F8001A4_f18c - 0x1F4;
}

#define U_b590(o) (*(u16 *)(a + (o)))
void func_80134B2C(u8 *a, s32 k, s32 mode) {
    s16 w[6];
    s16 v[3];
    s16 ang;
    if (a[1] == 0) {
        return;
    }
    switch (mode) {
    case 0:
        v[0] = U_b590(0x2E);
        v[2] = U_b590(0x36);
        v[1] = U_b590(0x7A);
        func_8011BD98(9, v, k);
        func_80074590(7, 7, -0x28);
        break;
    case 1:
    case 2:
        if (*(u16 *)D_1F80017C & 1) {
            if (mode & 2) {
                mode = 0;
            }
            if (a[0xBE] == 0) {
                mode ^= 1;
            }
            if (mode != 0) {
                ang = U_b590(0x60) + 0x800;
            } else {
                ang = U_b590(0x60);
            }
            v[0] = U_b590(0x2E) + ((func_80083F50(ang) << 6) >> 12);
            v[2] = U_b590(0x36) - ((func_80083E80(ang) << 6) >> 12);
            v[1] = U_b590(0x7A);
            func_8011C0C0(0xA, v, k, ang);
        }
        if ((*(u16 *)D_1F80017C & 3) == 0) {
            func_80074590(7, 5, -0x4B);
        }
        break;
    case 3:
        w[1] = U_b590(0x2E);
        w[5] = U_b590(0x36);
        w[3] = U_b590(0x7A);
        func_8011B344(w, -0xA, 0x14, 0x64);
        func_80074590(0x88, 8, -0x32);
        break;
    }
}

extern u8 D_80149190[];
extern s16 D_80146E7C;
extern s16 D_80146E88[][3];
s32 func_80134CEC(u8 *a) {
    s16 *t;

    func_8012DE84(a, H(a, 0x32));
    if (H(a, 0x7A) < D_1F8001A4_f18c - 0x1F4) {
        a[5] = 8;
        a[6] = 8;
        H(a, 0x40) = 0;
        func_80077CFC(a, D_80149190, 0x10, 4);
        {
            s32 i = D_80146E7C;
            s16 (*tbl)[3] = D_80146E88;

            t = tbl[i];
        }
        UH(a, 0x80) = t[0];
        H(a, 0x82) = t[0] * 2;
        UH(a, 0x84) = t[1];
        UH(a, 0x86) = t[2];
        if (H(a, 0x6E) != -1) {
            H(a, 0x6E) = -1;
        }
        if (H(a, 0x7A) < -0x1B57) {
            a[0xBE] = 1;
        } else if (H(a, 0x7A) < -0x157C) {
            a[0xBE] = 0;
        } else {
            a[0xBE] = 1;
        }
        if (a[0xBE] != 0) {
            UH(a, 0x56) = (UH(a, 0x60) + 0x800) & 0xFFF;
        } else {
            UH(a, 0x56) = UH(a, 0x60);
        }
        H(a, 0x44) = 0x1000;
        H(a, 0x4A) = 0;
        a[0xBF] = 2;
        return 1;
    }
    H(a, 0x7A) = D_1F8001A4_f18c;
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
            H(a, 0x40) = 0x4B;
        }
        break;
    case 1:
        if (r <= 0) {
            a[6] = 0;
            break;
        }
        if (--H(a, 0x40) == 0) {
            H(a, 0x40) = 6;
            func_80051B04(*(s32 *)(a + 0xC4), 0x19, 1);
            func_80135630(a, 1, 6);
            a[6]++;
        }
        break;
    case 2:
        if (--H(a, 0x40) == 0) {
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
        temp_v1 = M2C_FIELD(arg0, u8 *, 6);
        switch (temp_v1) {                          /* irregular */
        case 0:
            func_80051B04(M2C_FIELD(arg0, s32 *, 0xC4), 0x19, 0x10);
            func_80135630(arg0, 0, 6);
            M2C_FIELD(arg0, u8 *, 6) = (u8) (M2C_FIELD(arg0, u8 *, 6) + 1);
            return;
        case 1:
            temp_v0 = M2C_FIELD(arg0, u16 *, 0x40) - 1;
            M2C_FIELD(arg0, u16 *, 0x40) = temp_v0;
            if ((temp_v0 << 0x10) == 0) {
                func_80051B04(M2C_FIELD(arg0, s32 *, 0xC4), 0x19, 1);
                M2C_FIELD(arg0, s8 *, 5) = 0xA;
                M2C_FIELD(arg0, u8 *, 6) = 0U;
                M2C_FIELD(arg0, u16 *, 0x40) = 6U;
            }
            break;
        }
    }
}

void func_801350D8(void *arg0) {
    if (M2C_FIELD(arg0, u8 *, 6) == 0) {
        M2C_FIELD(arg0, u8 *, 0x1B) = (u8) (M2C_FIELD(arg0, u8 *, 0x1B) & 0xBF);
        func_80051B04(M2C_FIELD(arg0, s32 *, 0xC4), 0x19, 0xF);
        func_80135630(arg0, 0x12, 4);
        func_80026100(8);
        func_80074590(0x85, 0, 0);
        M2C_FIELD(arg0, u8 *, 6) = (u8) (M2C_FIELD(arg0, u8 *, 6) + 1);
    }
}

s32 func_80135158(void *a0)
{
    func_8004766C(a0);
    if (func_80134CEC(a0) != 0) {
        return -1;
    }
    return 0;
}

void func_80135194(void *arg0) {
    s16 temp_v0;

    if (((s32 (*)())func_80134904)() < 2) {
        if (M2C_FIELD(arg0, s16 *, 0x70) < 0x47F) {
            M2C_FIELD(arg0, s16 *, 0x72) = 1;
        } else {
            goto block_4;
        }
    } else {
        temp_v0 = func_80135230(arg0);
        if (temp_v0 < 0x1FE) {
block_4:
            M2C_FIELD(arg0, s16 *, 0x72) = 2;
        } else if (temp_v0 < 0x352) {
            M2C_FIELD(arg0, s16 *, 0x72) = 1;
        } else {
            M2C_FIELD(arg0, s16 *, 0x72) = 0;
        }
    }
    func_80135630(arg0, M2C_FIELD(arg0, s16 *, 0x72) + 8, 4);
}

s32 func_80135230(u8 *a)
{
    s16 dx = D_1F800160 - *(s16 *)(a + 0x2E);
    s16 dz = D_1F800164 - *(s16 *)(a + 0x36);
    s16 dy = D_1F800162 - *(s16 *)(a + 0x32);
    return (func_80085690((s16)dy, (s16)func_80084080(dx * dx + dz * dz)) + 0x400) & 0xFFF;
}

extern s8 D_1F800164_6889[];
extern s8 D_1F800164_6889[];
extern s8 D_1F800160_d288[];
s32 func_801352CC(u8 *a) {
    s16 dz, dx;

    if (D_800E7FFE & 0x8200) {
        return 0;
    }
    dx = *(u16 *)D_1F800160_d288 - M2C_FIELD(a, u16 *, 0x2E);
    dz = *(u16 *)D_1F800164_6889 - M2C_FIELD(a, u16 *, 0x36);
    return func_80077768((s16)-func_80085690(dz, dx), M2C_FIELD(a, s16 *, 0x56), 0) != 0;
}

extern u16 D_1F8000E2;
s32 func_80135354(void *a0)
{
    if (func_80135388(a0) == 0) {
        return 0;
    }
    return func_8007778C(a0);
}

s32 func_80135388(u8 *a)
{
    u8 s;
    switch (a[3]) {
    case 0:
    case 1:
        if (D_1F800207 < 11) {
            break;
        }
        return 0;
    case 2:
    case 3:
        s = D_1F800207;
        if (s < 11) {
            if (s != 7) {
                return 0;
            }
        }
        break;
    case 4:
    case 5:
        if (D_1F800207 < 25) {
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
    m = *(u16 *)D_1F80017C;
    MEMBER_AT(u16, a, 0x32) = D_1F8001A4 + (x + 0x28);
    v = m & D_80146E44[(s16)k];
    w = v << (s16)k;
    *(u16 *)(a + 0x32) += func_80083E80(v << (k + 6)) >> sh;
    if (v == 0 || w == 0x20) {
        return 1;
    }
    return 0;
}

extern s8 D_1F8001A0[];
void func_801354F4(void *arg0) {
    u16 temp_a0;

    if (M2C_FIELD(arg0, u8 *, 0xBF) != 0) {
        func_80049760();
    } else {
        func_80049674(arg0);
    }
    temp_a0 = *((u16 *)D_1F8001A0);
    M2C_FIELD(arg0, u16 *, 0x60) = temp_a0;
    if (M2C_FIELD(arg0, s16 *, 0x6E) == -1) {
        if (M2C_FIELD(arg0, u8 *, 0xBE) == 0) {
            M2C_FIELD(arg0, u16 *, 0x56) = temp_a0;
            return;
        }
        M2C_FIELD(arg0, u16 *, 0x56) = (u16) ((temp_a0 + 0x800) & 0xFFF);
    }
}

s32 func_80135574(u8 *a, s32 x, s32 y)
{
    u8 *q;
    s16 t = D_1F80017C_0fe7 & 0x3F;

    if (a[1] != 0) {
        if (t == 0 || t == 0x20) {
            q = (u8 *)func_8011B344(a + 0x2C, -10, (s16)x, (s16)y);
            if (q != NULL) {
                *(u16 *)(q + 0x2E) = *(u16 *)(a + 0x7A);
            }
        }
    }
    *(u16 *)(a + 0x32) = *(u16 *)(a + 0x7A) + ((func_80083E80(t << 6) >> 7) + 0x28);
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
        func_80077C40(a, D_80149190, k);
    } else {
        func_80077CFC(a, D_80149190, k, (s16)i);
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

extern u8 D_800BFA33_bece;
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
        g = D_800ECF58;
        if (func_800519E0(a, 0x12, W_bd21(g, 0x5C), D_8014175C) != 0) break;
        W_bd21(a, 0x3C) = W_bd21(g, 0x60);
        if (a[3] == 0) {
            if (D_800BFA33_bece != 0) {
                a[3] = 1;
            }
        }
        if (a[3] != 0) {
            func_80051B04(W_bd21(a, 0xCC), 0x17, 0x13);
            func_80051B04(W_bd21(a, 0xD0), 0x17, 0x14);
            func_80051B04(W_bd21(a, 0xD4), 0x17, 0x15);
        }
        a[4]++;
        func_80077C40(a, D_80149588, 0);
        H(a, 0x80) = 0x78;
        H(a, 0x82) = 0xF0;
        H(a, 0x84) = 0x64;
        H(a, 0x86) = 0x78;
        a[0x47] = 0;
        a[0x2B] = 0;
        a[0x29] = 0;
        H(a, 0x54) = 0;
        H(a, 0x58) = 0;
        H(a, 0x68) = 0;
        H(a, 0x74) = 0;
        a[0x2A] = D_80146E9C[a[3]];
        func_8004766C(a);
        func_80049250(a, 0, 0x212);
        func_80049674(a);
        {
        u16 ang = *(u16 *)&D_1F8001A0_b0de;
        a[0xBE] = 0;
        H(a, 0x60) = ang;
        H(a, 0x56) = ang;
        }
        if (func_80137898(a) != 0) {
            H(a, 0x56) = (D_1F8001A0_b0de + 0x800) & 0xFFF;
            a[0xBE] ^= 1;
        }
        a[0x46] = 1;
        a[0xBF] = 1;
        o = func_80138398(a);
        W_bd21(a, 0x10) = (s32)o;
        if (o != NULL) {
            a[0x5E] = 0;
        } else {
            a[0x5E] = 1;
        }
        func_8012DE84(a, H(a, 0x32));
        H(a, 0x7A) = D_1F8001A4_f18c;
        H(a, 0x7C) = HU(a, 0x2E);
        H(a, 0x7E) = HU(a, 0x36);
        break;
    case 1:
        func_80137920(a);
        if (a[0x2B] != 0) {
            a[0x2B]--;
        } else {
            if (D_800BF809 != 0) break;
            if (D_1F800137 != 0) break;
            if (a[5] != 0 && D_1F800207 == 0xA) {
                t = H(a, 0x6E);
                a[0] = 2;
                a[6] = 3;
                a[5] = 0;
                a[0x46] = 1;
                if (t == -1) {
                    a[0xBF] = 1;
                    func_80077CFC(a, D_80149588, 0, 0x10);
                    func_8012DE84(a, H(a, 0x32));
                    H(a, 0x7A) = D_1F8001A4_f18c;
                }
            }
            H(a, 0x6A) = func_80076D68(a);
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
            func_800518FC(a);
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
            if (D_800BF809 != 0) break;
            if (D_1F800137 != 0) break;
            if (H(a, 0x74) == 0) {
                func_80076D68(a);
            }
            func_80136DE0(a);
            break;
        case 1:
            func_80137920(a);
            func_80076D68(a);
            func_80137780(a);
            break;
        case 0xB:
            if (func_80080750(a, W_bd21(a, 0xC0), 2) != 0) {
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
                if (--H(a, 0x40) == 0) {
                    a[6]++;
                }
                break;
            case 1:
                H(a, 0x32) += 0xA;
                if (func_80076D68(a) == 1) {
                    func_80137B18(a, 6, 0);
                    a[4] = 3;
                }
                break;
            }
            break;
        case 9:
            func_801371CC(a);
            if (a[3] == 0 && func_8011629C(a) != 0) {
                W_bd21(W_bd21(a, 0xD4), 0x40) = 0;
                D_800BFA33_bece = 1;
            }
            a[4] = 3;
            return;
        }
        a[0x29] = 0;
        a[0x5F] = 0;
        if (a[1] != 0) {
            func_800518FC(a);
        }
        break;
    case 3:
        if (a[0x1B] & 0x40) {
            a[0x1B] &= 0xBF;
        } else {
            func_8007A624(a);
        }
        break;
    }
}

s32 func_80137500(u8 *a);
void func_801379BC(u8 *a);
void func_80137B18(u8 *a, s32 idx, s32 kind);
s32 func_80137898(u8 *a);
s32 func_80137410(T4814 *a);
#define W_bd21(p,o) (*(s32 *)((u8 *)(p) + (o)))
void func_80135CB8(u8 *a) {
    s32 d = 0;
    s32 r = func_80137500(a);
    func_801379BC(a);
    switch (a[6]) {
    case 0:
        if (r > 0) {
            a[6] = 1;
            H(a,0x40) = 1;
        }
        break;
    case 1:
        if (r > 0) {
            if (--H(a,0x40) == 0) {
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
            if (H(a,0x6E) != -1) break;
            H(a,0x40) = 6;
            func_80077CFC(a, D_80149588, 1, 6);
            a[7]++;
        case 1:
            if (H(a,0x7A) >= W_bd21(W_bd21(a,0xC0),0x30) - 0x8C) {
                a[0] = 1;
                func_80137B18(a, 0, 1);
                a[7]++;
            }
        case 2:
            d = 1;
            if (--H(a,0x40) == 0) {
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
        if (D_1F800207 == 0xA) {
            H(a,0x40) = 0x3C;
        } else if (--H(a,0x40) == 0) {
            a[6] = 0;
        }
        break;
    }
    if (d == 0) {
        if (H(a,0x6E) == -1) {
            if (func_80137898(a) != 0) {
                H(a,0x6E) = 0;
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
            if (func_8009A450() & 1) {
                func_80077CFC(a, D_80149588, 3, 4);
                H(a, 0x40) = 0x1E;
            } else {
                H(a, 0x40) = 0;
            }
            a[7]++;
            break;
        case 1:
            if (func_80137A90(a) != 0) {
                a[6] = 3;
                a[7] = 0;
                break;
            }
            if (--H(a, 0x40) > 0) break;
            func_80077CFC(a, D_80149588, 1, 8);
            H(a, 0x40) = 0x96;
            a[7]++;
            break;
        case 2:
            if (func_80137898(a) != 0) {
                func_8012DE84(a, H(a, 0x32));
                v = *(u16 *)&D_1F8001A4_f18c;
                H(a, 0x40) = 6;
                H(a, 0x7A) = v;
                func_80077CFC(a, D_80149588, 0, 6);
                a[7]++;
                break;
            }
            if (r < 0) {
                if (--H(a, 0x40) != 0) break;
                a[0] = 2;
                a[0xBF] = 1;
                func_8012DE84(a, H(a, 0x32));
                {
                    u16 y = *(u16 *)&D_1F8001A4_f18c;
                    a[5] = 0;
                    a[6] = 0;
                    H(a, 0x7A) = y;
                }
                func_80077CFC(a, D_80149588, 0, 8);
                break;
            }
            if (r < 2) {
                H(a, 0x68) = 1;
                k = func_8009A450() & 0xF;
                if (k < 2) {
                    a[6] = 1;
                    a[7] = 0;
                    H(a, 0x40) = 0x5A;
                } else if (k < 6) {
                    a[6] = 1;
                    a[7] = 0;
                    H(a, 0x40) = 0x3C;
                } else if (k < 0xB) {
                    a[6] = 2;
                    H(a, 0x40) = 0x5A;
                    func_80077CFC(a, D_80149588, 1, 8);
                } else {
                    a[6] = 2;
                    H(a, 0x40) = 0x5A;
                    func_80077CFC(a, D_80149588, 2, 8);
                }
            } else {
                k = func_8009A450() & 0xF;
                H(a, 0x68) = 0;
                if (k < 2) {
                    a[6] = 1;
                    a[7] = 0;
                    H(a, 0x40) = 0x1E;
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
            if (W_bd21(W_bd21(a, 0xC0), 0x30) + 0x14 >= H(a, 0x7A)) {
                a[0] = 2;
                func_80137B18(a, 0, 2);
                a[7]++;
            }
        case 4:
            if (--H(a, 0x40) != 0) break;
            a[0] = 2;
            a[0xBF] = 1;
            H(a, 0x6E) = 0;
            a[7] = 5;
            break;
        case 5:
            func_801379BC(a);
            if (func_80137410(a) == 0) break;
            func_80077CFC(a, D_80149588, 1, 6);
            a[0] = 1;
            a[0xBF] = 0;
            H(a, 0x40) = 6;
            a[7]++;
            break;
        case 6:
            if (H(a, 0x7A) >= W_bd21(W_bd21(a, 0xC0), 0x30) - 0x8C) {
                a[0] = 1;
                func_80137B18(a, 0, 1);
                a[7]++;
            }
        case 7:
            if (--H(a, 0x40) != 0) break;
            H(a, 0x40) = 0x96;
            a[7] = 2;
            break;
        }
        break;
    case 1:
        switch (a[7]) {
        case 0:
            H(a, 0x44) = 0x1200;
            func_80077CFC(a, D_80149588, 4, 4);
            a[7]++;
        case 1:
            if ((s16)func_801375D4(a) != 0) {
                H(a, 0x44) = -H(a, 0x44);
                if (H(a, 0x44) > 0) {
                    func_80077CFC(a, D_80149588, 4, 4);
                } else {
                    func_80077CFC(a, D_80149588, 5, 4);
                }
            }
            break;
        }
    case 2:
        if (H(a, 0x68) != 0 && r == 2) {
            H(a, 0x40) = 0x1E;
            a[6] = 0;
            a[7] = r;
            break;
        }
        if (func_80137A90(a) != 0) {
            a[6] = 3;
            a[7] = 0;
            break;
        }
        if (--H(a, 0x40) != 0) break;
        a[6] = 0;
        a[7] = 0;
        break;
    case 3:
        switch (a[7]) {
        case 0:
            func_80077CFC(a, D_80149588, 0x15, 2);
            a[7]++;
            break;
        case 1:
            if (a[0x47] != 0) {
                H(a, 0x40) = 8;
                a[7] = 2;
                H(a, 0x44) = -0x1000;
                break;
            }
            if (H(a, 0x6A) != 1) break;
            H(a, 0x40) = 0x96;
            a[6] = 0;
            a[7] = 2;
            break;
        case 2:
            if ((s16)func_801375D4(a) != 0) {
                H(a, 0x44) = 0;
                a[7]++;
            }
        case 3:
            if (--H(a, 0x40) != 0) break;
            H(a, 0x40) = 0x96;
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
        func_80077CFC(a, D_80149588, 6, 4);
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
                func_80074590(0x8E, 0, 0);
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
                func_80077CFC(a, D_80149588, 6, 4);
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
        H(a, 0x40) = 0x14;
        func_80077CFC(a, D_80149588, 0xC, 4);
        a[6]++;
        break;
    case 1:
        if (--H(a, 0x40) == 0) {
            if (D_800E8001 != 0) {
                H(a, 0x72) = 1;
                func_80077CFC(a, D_80149588, 0xD, 4);
            } else {
                H(a, 0x72) = 0;
                func_80077CFC(a, D_80149588, 0xE, 4);
            }
            a[6]++;
        }
        break;
    case 2:
        if (U(W_d1fb(a, 0x38), 4) == 1) {
            a[0x46] = 2;
            a[6]++;
        }
        break;
    case 3:
        if (a[0x46] == 3) {
            a[0x46] = 4;
            a[6] = 6;
        } else if (H(a, 0x6A) == 1) {
            H(a, 0x40) = 0x2D;
            if (H(a, 0x72) != 0) {
                func_80077CFC(a, D_80149588, 0xF, 4);
            } else {
                func_80077CFC(a, D_80149588, 0x10, 4);
            }
            if (a[1] != 0) {
                func_80074590(0x8E, 0, 0);
            }
            a[6]++;
        }
        break;
    case 4:
        if (a[0x46] == 3) {
            a[0x46] = 4;
            a[6] = 5;
        } else if (--H(a, 0x40) == 0) {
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
        if (H(a, 0x6A) == 1) {
            H(a, 0x40) = 0x1A;
            if (H(a, 0x72) != 0) {
                func_80077CFC(a, D_80149588, 0x11, 4);
            } else {
                func_80077CFC(a, D_80149588, 0x12, 4);
            }
            if (a[1] != 0) {
                func_80074590(0x8E, 0, 0);
            }
            a[6]++;
        }
        break;
    case 7:
        if (--H(a, 0x40) == 0) {
            a[0x46] = 1;
            p = D_800E7E80;
            p[6] = 2;
            p[0x147] = a[0xBE];
            a[0] = 1;
            a[6]++;
        }
        break;
    case 8:
        v = H(a, 0x6A);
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
    m = (u8 *)W_bd21(a, 0xD4);
    func_800844C0(m + 0x18, &in, &out);
    out.x += HU(m, 0x2C);
    out.y += HU(m, 0x30);
    out.z += HU(m, 0x34);
    if (a[0x46] == 4) {
        t = D_800E7E80;
        dz = out.x - HU(a, 0x2E);
        dx = out.x - HU(t, 0x2E);
        if (dz * dx >= 0 || dx + 0x32 < 0x65) {
            a[0x46] = 5;
            H(t, 0x2E) = out.x;
            H(t, 0x32) = out.y;
            H(t, 0x36) = out.z;
        } else {
            out.y -= HU(t, 0x32);
            out.z -= HU(t, 0x36);
            d = func_80084080(dx * dx + out.y * out.y + out.z * out.z);
            qx = dx * 30 / d;
            qy = out.y * 30 / d;
            qz = out.z * 30 / d;
            H(t, 0x2E) += qx;
            H(t, 0x32) += qy;
            H(t, 0x36) += qz;
        }
    } else {
        dx = out.x - HU(a, 0x2E);
        dz = out.z - HU(a, 0x36);
        d = func_80084080(dx * dx + dz * dz);
        rr = func_80085690((s16)(out.y - HU(a, 0x32)), d) & 0xFFF;
        ang = rr;
        if (a[0xBE] == 0) {
            ang = 0x1000 - rr;
        }
        t2 = D_800E7E80;
        if (t2[0x147] != 1) {
            ang = 0x1000 - ang;
        }
        H(t2, 0x58) = ang;
        H(t2, 0x2E) = out.x;
        H(t2, 0x32) = out.y;
        H(t2, 0x36) = out.z;
    }
}

void func_80136C94(u8 *a) {
    switch (a[6]) {
    case 0:
        func_80077CFC(a, D_80149588, 0x14, 4);
        a[6]++;
        break;
    case 1:
        if (UH(P(a, 0x38), 4) == 1) {
            H(a, 0x44) = 0x800;
            a[6]++;
        }
        break;
    case 2:
        if (W_d1fb(P(a, 0xD4), 0x30) >= H(a, 0x7A)) {
            func_80137B18(a, 5, 3);
            a[6]++;
        }
    case 3:
        if ((s16)func_801375D4(a) != 0) {
            H(a, 0x44) = 0;
        }
        if (UH(P(a, 0x38), 4) == 2) {
            if (a[1] != 0) {
                func_80074590(0x8E, 0, 0);
            }
            a[6] = 4;
        }
        break;
    case 4:
        if (H(a, 0x6A) == 1) {
            a[5] = 1;
            a[6] = 0;
            a[7] = 0;
        }
        break;
    }
}

#define SH(o) (*(s16 *)(a + (o)))
#define SW(o) (*(s32 *)(a + (o)))
void func_80136DE0(u8 *a) {
    func_8004766C(a);
    switch (a[6]) {
    case 0:
        if (!(a[0x1B] & 0x40)) {
            func_800331D8(a, SW(0xC0), -0x64, 0);
            a[0x1B] |= 0x40;
        }
        func_80077C40(a, D_80149588, 0x17);
        SH(0x40) = 0x64;
        a[0x46] = 1;
        a[0x2B] = 0;
        switch (a[5]) {
        case 4:
            func_80077E20(a, 0x40, 0x70, 0xA0);
            SH(0x74) = 1;
            break;
        case 5:
            func_80077E20(a, 0x90, 0x80, 0x81);
            SH(0x74) = 0;
            break;
        }
        if (a[1] != 0) {
            func_80074590(0x8F, 0, 0);
        }
        a[6]++;
        break;
    case 1:
        if (--SH(0x40) == 0) {
            a[0] = 1;
            a[4] = 1;
            a[5] = 1;
            a[6] = 0;
            a[7] = 0;
            a[0xD] = 0;
            a[0x1B] &= 0xBF;
            func_80077CFC(a, D_80149588, 1, 4);
            SH(0x74) = 0;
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
        func_80077C40(a, D_80149588, 0x18);
        for (i = 6; i < 0x12; i++) {
            W_d1fb(P(a, 0xC0 + i * 4), 0x40) = 0;
        }
        if (func_80077768(a[0x2B] << 4, H(a, 0x56), 0) != 0) {
            H(a, 0x48) = -func_80083F50(H(a, 0x56)) >> 4;
            H(a, 0x4C) = func_80083E80(H(a, 0x56)) >> 4;
        } else {
            H(a, 0x48) = func_80083F50(H(a, 0x56)) >> 4;
            H(a, 0x4C) = -func_80083E80(H(a, 0x56)) >> 4;
        }
        H(a, 0x4A) = -0x200;
        H(a, 0x44) = 0x1000;
        switch (a[5]) {
        case 7:
            func_80077E20(a, 0x40, 0x70, 0xA0);
            break;
        case 8:
            func_80077E20(a, 0x90, 0x80, 0x81);
            break;
        }
        func_801371CC(a);
        if (a[3] == 0 && func_8011629C(a) != 0) {
            W_d1fb(P(a, 0xD4), 0x40) = 0;
            D_800BFA33 = 1;
        }
        if (a[1] != 0) {
            func_80074590(0x8F, 0, 0);
        }
        a[6]++;
        break;
    case 1:
        H(a, 0x58) += 0x180;
        W_d1fb(a, 0x2C) += H(a, 0x48) * H(a, 0x44);
        W_d1fb(a, 0x34) += H(a, 0x4C) * H(a, 0x44);
        W_d1fb(a, 0x30) += H(a, 0x4A) * H(a, 0x44);
        func_8004766C(a);
        if (func_800495DC(a, 0x5A, 0x5A) != 0) {
            func_80137B18(a, 0, 0);
            a[4] = 3;
        } else {
            H(a, 0x4A) += 0x30;
            if (H(a, 0x4A) > 0x1000) {
                H(a, 0x4A) = 0x1000;
            }
        }
        break;
    }
}

extern void func_801356F8();
extern u8 *func_80072DDC();
extern s32 func_800519E0();
s32 func_801371CC(u8 *a) {
    u8 *e = func_80072DDC(a, 3, 2, 0x5F);
    u8 *t;
    s32 i;
    if (e == NULL) {
        goto ret0;
    }
    *(void (**)())(e + 0x1C) = func_801356F8;
    t = D_800ECF58;
    if (func_800519E0(e, 0x12, W_d1fb(t, 0x5C), D_8014175C) != 0) {
        e[4] = 3;
        goto ret0;
    }
    e[4] = 2;
    e[5] = 0xFF;
    H(e, 0x40) = 0xF;
    W_d1fb(e, 0x3C) = W_d1fb(t, 0x60);
    func_80077C40(e, D_80149588, 0x19);
    e[0xD] = a[0xD];
    e[0x18] = a[0x18];
    e[0x19] = a[0x19];
    e[0x1A] = a[0x1A];
    for (i = 0; i < 6; i++) {
        W_d1fb(((u8 **)(e + 0xC0))[i], 0x40) = 0;
    }
    UH(e, 0x2E) = UH(a, 0x2E);
    UH(e, 0x32) = UH(a, 0x32);
    UH(e, 0x36) = UH(a, 0x36);
    H(e, 0x54) = 0;
    UH(e, 0x56) = UH(a, 0x56);
    H(e, 0x58) = 0;
    e[0x2A] = a[0x2A];
    e[3] = a[3];
    return 1;
ret0:
    return 0;
}

void func_8013731C(u8 *a)
{
    s16 dx = D_1F800160 - *(s16 *)(a + 0x2E);
    s16 dz = D_1F800164 - *(s16 *)(a + 0x36);
    s16 dy = D_1F800162 - *(s16 *)(a + 0x32);
    s32 ang;
    s32 k;

    ang = (func_80085690((s16)dy, (s16)func_80084080(dx * dx + dz * dz)) + 0x400) & 0xFFF;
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
    func_80077C40(a, D_80149588, k + 7);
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

    if (D_800E7FFE & 0x8200) {
        return 0;
    }
    if (D_1F800207 != a[0x2A]) {
        return 0;
    }
    dx = D_1F800160_3621 - *(u16 *)(a + 0x2E);
    dz = D_1F800164_7d8c - *(u16 *)(a + 0x36);
    d = func_80084080(dx * dx + dz * dz);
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
        v = UH_1ff1(0x44);
    } else {
        v = -UH_1ff1(0x44);
    }
    SW(0x2C) += SH(0x48) * v;
    SW(0x30) += SH(0x4A) * v;
    SW(0x34) += SH(0x4C) * v;
    SH(0x32) += 8;
    func_8004766C(a);
    if (a[3] != 3) {
        {
            s16 k;
            if (SH(0x44) > 0) {
                k = 0x12C;
            } else {
                k = -0x12C;
            }
            v = func_8004954C(a, k, 0x12C);
        }
    } else {
        dx = UH_1ff1(0x7C) - UH_1ff1(0x2E);
        dz = UH_1ff1(0x7E) - UH_1ff1(0x36);
        if (dx * dx + dz * dz > 0x40000) {
            v = (u32)(v * dx) >> 31;
        } else {
            v = 0;
        }
    }
    func_80049250(a, 0, 0x212);
    func_80049674(a);
    t = *(u16 *)D_1F8001A0;
    SH(0x60) = t;
    if (a[0xBE] == 0) {
        SH(0x56) = t;
    } else {
        SH(0x56) = (t + 0x800) & 0xFFF;
    }
    return v;
}

void func_80137780(u8 *a)
{
    switch (a[6]) {
    case 0:
        a[0x1B] &= 0xBF;
        func_80026100(0xC);
    case 0x80:
        func_80074590(0x8F, 0, 0);
        a[0x46] = 1;
        func_80077CFC(a, D_80149588, 0x16, 4);
        a[6]++;
        break;
    case 0x81:
        if (a[0x5E] != 0) {
            a[0xBF] = 1;
            func_80077CFC(a, D_80149588, 0, 8);
            func_8012DE84(a, H(a, 0x32));
            {
            u16 y = D_1F8001A4;
            a[6] = 3;
            a[4] = 1;
            a[5] = 0;
            H(a, 0x40) = 0x3C;
            H(a, 0x7A) = y;
            }
        }
        break;
    }
}

s32 func_80137898(u8 *a) {
    s16 dz, dx;

    if (D_800E7FFE & 0x8200) {
        return 0;
    }
    dx = *(u16 *)D_1F800160_d288 - M2C_FIELD(a, u16 *, 0x2E);
    dz = *(u16 *)D_1F800164_6889 - M2C_FIELD(a, u16 *, 0x36);
    return func_80077768((s16)-func_80085690(dz, dx), M2C_FIELD(a, s16 *, 0x56), 0) != 0;
}

s32 func_80137920(u8 *a)
{
    switch (a[3]) {
    case 0:
    case 1:
        if (D_1F800207 >= 11) {
            return 0;
        }
        if (D_1F800160 < 0x23F0) {
            return 0;
        }
        break;
    case 2:
        if (D_1F800162 < -0x157C) {
            return 0;
        }
        break;
    case 3:
        if (D_1F800207 < 7) {
            return 0;
        }
        break;
    }
    return func_8007778C(a);
}

extern u8 *func_8003116C();
extern s32 func_80083F50(s32);
void func_801379BC(u8 *a)
{
    u8 *q;

    if (a[1] != 0 && !(D_1F80017C_0fe7 & 7)) {
        q = func_8003116C(0x90F, a + 0x2C, -10);
        if (q != NULL) {
            *(u16 *)(q + 0x2E) = *(u16 *)(*(u8 **)(a + 0xC0) + 0x30);
            *(u16 *)(q + 0x2C) += (func_80083F50(*(s16 *)(a + 0x56)) * 120) >> 12;
            *(u16 *)(q + 0x30) += (-func_80083E80(*(s16 *)(a + 0x56)) * 120) >> 12;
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
    t = D_800E7E80;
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
        UH(pos, 2) = UH(a, 0x2E);
        UH(pos, 10) = UH(a, 0x36);
        UH(pos, 6) = UH(W_d1fb(&a[idx << 2], 0xC0), 0x30);
        func_80074590(0x1B, 0, 0);
        func_800315D4(pos);
        break;
    case 1:
        v[0] = UH(a, 0x2E);
        v[2] = UH(a, 0x36);
        v[1] = UH(a, 0x7A);
        func_8011BD98(8, v, 0xA);
        func_80074590(7, 7, -0x28);
        break;
    case 2:
        v[0] = UH(a, 0x2E);
        v[2] = UH(a, 0x36);
        v[1] = UH(a, 0x7A);
        func_8011BD98(8, v, 0xA);
        func_80074590(7, 7, -0x28);
        break;
    case 3:
        v[0] = UH(W_d1fb(&a[idx << 2], 0xC0), 0x2C);
        v[2] = UH(W_d1fb(&a[idx << 2], 0xC0), 0x34);
        v[1] = UH(a, 0x7A);
        func_8011BD98(8, v, 0x10);
        func_80074590(7, 7, -0x28);
        break;
    }
}

#define P0(p) (*(u8 **)((u8 *)(p) + 0xC0))
#define FOLLOW(a, o)                       \
    U(a, 0x2E) = U(P0(o), 0x2C);           \
    U(a, 0x32) = U(P0(o), 0x30);           \
    U(a, 0x36) = U(P0(o), 0x34);           \
    U(a, 0x56) = U(o, 0x56);               \
    U(P0(a), 0xC) = U(P0(o), 0xC);         \
    U(a, 0x60) = U(o, 0x60);               \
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
        if (func_80051B70(a, 0x17, 0x12) != 0) {
            break;
        }
        W_d1fb(a, 0x3C) = D_800ECFB8;
        a[0xD] |= 4;
        P0(a)[0x3F] = 0xFD;
        o = (u8 *)W_d1fb(a, 0x10);
        H(a, 0x80) = 0x78;
        H(a, 0x82) = 0xF0;
        H(a, 0x84) = 0x8C;
        a[0] = 1;
        H(a, 0x86) = 0xA0;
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
        o = (u8 *)W_d1fb(a, 0x10);
        if (o != NULL) {
            FOLLOW(a, o);
            if (o[1] != 0) {
                a[1] = 1;
                func_80077E7C(a);
                func_800517F8(a);
            }
        }
        a[0x47] = 0;
        break;
    case 2:
        q = (u8 *)W_d1fb(a, 0x10);
        switch (a[5]) {
        case 1:
            switch (a[6]) {
            case 0:
                q[6] = 0x80;
                q[4] = 2;
                q[5] = 1;
                q[0] = 2;
                H(a, 0x84) = 0xA0;
                H(a, 0x86) = 0xB4;
                a[0xD] |= 4;
                P0(a)[0x3F] = 3;
                a[6]++;
            case 1:
                o = (u8 *)W_d1fb(a, 0x10);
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
                W_d1fb(q, 0x10) = 0;
                q[0x5E] = 1;
                a[0x2A] = q[0x2A];
                U(a, 0x56) = U(q, 0x56);
                W_d1fb(a, 0x10) = 0;
                a[6]++;
            case 3:
                if (func_8007778C(a) != 0) {
                die:
                    func_80077E7C(a);
                    func_800517F8(a);
                }
                break;
            }
            break;
        case 0:
        case 2:
            if (func_8007778C(a) != 0) {
                func_80077E7C(a);
                func_800517F8(a);
            }
            switch (a[6]) {
            case 0:
                W_d1fb(q, 0x10) = 0;
                q[0x5E] = 1;
                a[0x2A] = q[0x2A];
                U(a, 0x56) = U(q, 0x56);
                W_d1fb(a, 0x10) = 0;
                if (func_80077768(a[0x2B] << 4, H(a, 0x56), 0) != 0) {
                    H(a, 0x48) = -func_80083F50(H(a, 0x56)) >> 4;
                    H(a, 0x4C) = func_80083E80(H(a, 0x56)) >> 4;
                } else {
                    H(a, 0x48) = func_80083F50(H(a, 0x56)) >> 4;
                    H(a, 0x4C) = -func_80083E80(H(a, 0x56)) >> 4;
                }
                H(a, 0x4A) = -0x200;
                H(a, 0x44) = 0x1000;
                H(a, 0x40) = 0x14;
                a[6]++;
                break;
            case 1:
                U(a, 0x58) += 0x180;
                W_d1fb(a, 0x2C) += H(a, 0x48) * H(a, 0x44);
                W_d1fb(a, 0x34) += H(a, 0x4C) * H(a, 0x44);
                W_d1fb(a, 0x30) += H(a, 0x4A) * H(a, 0x44);
                func_8004766C(a);
                if (H(a, 0x40) != 0) {
                    H(a, 0x40)--;
                } else if (func_800495DC(a, 0x5A, 0x5A) != 0) {
                    if (a[1] != 0) {
                        func_80074590(0x1B, 0, 0);
                        func_800315D4(a + 0x2C);
                    }
                set3:
                    a[4] = 3;
                    break;
                }
                H(a, 0x4A) += 0x30;
                if (H(a, 0x4A) > 0x1000) {
                    H(a, 0x4A) = 0x1000;
                }
                break;
            }
            break;
        case 0xB:
            goto set3;
        }
        break;
    case 3:
        func_8007A624(a);
        break;
    }
}

void func_8013829C(s32 arg0) {
    void *temp_a0;

    temp_a0 = M2C_FIELD(arg0, void **, 0x10);
    if (temp_a0 != NULL) {
        M2C_FIELD(arg0, u16 *, 0x2E) = (u16) M2C_FIELD(M2C_FIELD(temp_a0, void **, 0xC0), u16 *, 0x2C);
        M2C_FIELD(arg0, u16 *, 0x32) = (u16) M2C_FIELD(M2C_FIELD(temp_a0, void **, 0xC0), u16 *, 0x30);
        M2C_FIELD(arg0, u16 *, 0x36) = (u16) M2C_FIELD(M2C_FIELD(temp_a0, void **, 0xC0), u16 *, 0x34);
        M2C_FIELD(arg0, u16 *, 0x56) = (u16) M2C_FIELD(temp_a0, u16 *, 0x56);
        M2C_FIELD(M2C_FIELD(arg0, void **, 0xC0), u16 *, 0xC) = (u16) M2C_FIELD(M2C_FIELD(temp_a0, void **, 0xC0), u16 *, 0xC);
        M2C_FIELD(arg0, u16 *, 0x60) = (u16) M2C_FIELD(temp_a0, u16 *, 0x60);
        M2C_FIELD(arg0, u8 *, 0xBE) = (u8) M2C_FIELD(temp_a0, u8 *, 0xBE);
        M2C_FIELD(arg0, u8 *, 0xBF) = (u8) M2C_FIELD(temp_a0, u8 *, 0xBF);
        if (M2C_FIELD(arg0, u8 *, 4) == 1) {
            M2C_FIELD(temp_a0, u8 *, 0x47) = (u8) M2C_FIELD(arg0, u8 *, 0x47);
            M2C_FIELD(temp_a0, u8 *, 0x2B) = (u8) M2C_FIELD(arg0, u8 *, 0x2B);
        }
        if (M2C_FIELD(temp_a0, u8 *, 1) != 0) {
            M2C_FIELD(arg0, s8 *, 1) = 1;
            func_80077E7C(arg0);
            func_800517F8(arg0);
        }
    }
}

u8 *func_80138398(u8 *a0)
{
    u8 *r = func_80072DDC(a0, 1, 2, 0x5F);

    if (r) {
        *(void **)(r + 0x1C) = func_80137C5C;
        r[3] = a0[3] | 0x80;
    }
    return r;
}

extern u8 D_801417EC[];
extern u8 D_80149A50_096b[];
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
        g = D_800ECF58;
        if (func_800519E0(a, 5, *(s32 *)(g + 0x54), D_801417EC) != 0) {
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
        func_80077C40(a, D_80149A50_096b, 0);
        a[0x2A] = D_80146EA0[a[3]];
        func_8004766C(a);
        func_80049760(a);
        *(s16 *)(a + 0x60) = D_1F8001A0_b0de;
        *(s16 *)(a + 0x56) = D_1F8001A0_b0de;
        a[0xBE] = 0;
        if (func_801391C4(a) != 0) {
            *(s16 *)(a + 0x56) = (D_1F8001A0_b0de + 0x800) & 0xFFF;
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
        *(s16 *)(a + 0x6A) = func_80076D68(a);
        if (D_800BF809 != 0 || D_1F800137 != 0) {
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
            *(s32 *)(a + 0x30) += func_80083E80(*(s16 *)(a + 0x4A)) << 6;
            *(s16 *)(a + 0x4E) += 0x18;
            f = func_80083F50(*(s16 *)(a + 0x4E)) >> 3;
            *(s32 *)(a + 0x2C) += *(s16 *)(a + 0x48) * f;
            *(s32 *)(a + 0x34) += *(s16 *)(a + 0x4C) * f;
        }
        a[0x2B] = 0;
        a[0x29] = 0;
        if (a[1] != 0) {
            func_800518FC(a);
        }
        break;
    case 2:
        func_8013900C(a);
        if (a[5] == 0xB && func_80080750(a, *(u8 **)(a + 0xC0), 0) != 0) {
            a[4] = 3;
            break;
        }
        if (a[1] != 0) {
            func_80074590(0x8C, 0, 0);
            func_800315D4(a + 0x2C);
        }
        func_801247C4(a);
        a[4] = 3;
        if (a[1] != 0) {
            func_800518FC(a);
        }
        break;
    case 3:
        func_8007A624(a);
        break;
    }
}

void func_80138784(u8 *a) {
    s32 k;
    s32 d;

    switch (a[6]) {
    case 0:
        a[7] = 0;
        H(a, 0x40) = 0x3C;
        a[6]++;
    case 1:
        if (func_80139040(a) == 0) {
            H(a, 0x40) = 0x3C;
            break;
        }
        if (--H(a, 0x40) != 0) break;
        if (H(a, 0x6E) == -1) {
            a[5] = 1;
            a[6] = 0;
            return;
        }
        a[6]++;
        break;
    case 2:
        if (H(a, 0x6E) != -1) break;
        a[5] = 1;
        a[6] = 0;
        return;
    case 3:
        a[7] = 0;
        H(a, 0x40) = 0x5A;
        a[6]++;
    case 4:
        if (func_80139040(a) != 0 || --H(a, 0x40) == 0) {
            a[6] = 1;
            H(a, 0x40) = 0x3C;
        }
        break;
    }
    switch (a[7]) {
    case 0:
        k = func_8009A450() & 0xF;
        if (k < 7) {
            H(a, 0x42) = 0x4B;
            a[7]++;
            if (func_8009A450() & 1) {
                H(a, 0x44) = 0x1800;
            } else {
                H(a, 0x44) = 0x1000;
            }
            d = H(a, 0x32) - H(a, 0x7A);
            if (d > 0xA0 || (d >= -0xA0 && (func_8009A450() & 1))) {
                H(a, 0x44) = -H(a, 0x44);
            }
        } else if (k < 0xB) {
            a[7] = 2;
            func_80077C40(a, D_80149A50_096b, 2);
        } else {
            a[7] = 3;
            H(a, 0x42) = 0x5A;
            func_80077CFC(a, D_80149A50_096b, 1, 2);
        }
        break;
    case 1:
        W_bd21(a, 0x30) += H(a, 0x44) << 7;
        if (H(a, 0x32) >= H(a, 0x7A) + 0x140) {
            H(a, 0x32) = H(a, 0x7A) + 0x140;
            H(a, 0x44) = -H(a, 0x44);
        } else if (H(a, 0x32) <= H(a, 0x7A) - 0x140) {
            H(a, 0x32) = H(a, 0x7A) - 0x140;
            H(a, 0x44) = -H(a, 0x44);
        }
        if (--H(a, 0x42) != 0) break;
        H(a, 0x42) = 0xF;
        a[7] = 5;
        break;
    case 2:
        if (H(a, 0x6A) != 1) break;
        a[7] = 0;
        func_80077CFC(a, D_80149A50_096b, 0, 2);
        break;
    case 3:
        if (--H(a, 0x42) != 0) break;
        func_80077CFC(a, D_80149A50_096b, 0, 4);
        if ((func_8009A450() & 0xF) < 0xA) {
            H(a, 0x6E) = 0;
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
        if (--H(a, 0x42) != 0) break;
        a[7] = 0;
        break;
    }
}

typedef struct { s16 x, y, z; } Vec_8b08;
#define H_d43e(o) (*(s16 *)(a + (o)))
void func_80138B08(u8 *a)
{
    Vec_8b08 v;

    switch (a[6]) {
    case 0:
        if (func_801391C4(a) != 0) {
            H_d43e(0x6E) = 0;
            a[6]++;
        } else {
            a[6] = 2;
        }
        func_80077CFC(a, D_80149A50_096b, 0, 2);
        break;
    case 1:
        if (func_80138E10(a) == 0) {
            break;
        }
        a[6]++;
    case 2:
        func_80077C40(a, D_80149A50_096b, 3);
        H_d43e(0x40) = 0x3C;
        a[6]++;
    case 3:
        if (--H_d43e(0x40) == 0) {
            H_d43e(0x40) = 2;
            a[6]++;
            func_80077C40(a, D_80149A50_096b, 5);
        }
        break;
    case 4:
        if (--H_d43e(0x40) == 0) {
            v.x = *(u16 *)(*(u8 **)(a + 0xCC) + 0x2C);
            v.y = *(u16 *)(*(u8 **)(a + 0xCC) + 0x30);
            v.z = *(u16 *)(*(u8 **)(a + 0xCC) + 0x34);
            func_8012E61C(0, a, &v);
            if (a[1] != 0) {
                func_80074590(0x8D, 0, 0);
            }
            H_d43e(0x40) = 0x1E;
            a[6]++;
        }
        break;
    case 5:
        if (--H_d43e(0x40) == 0) {
            func_80077C40(a, D_80149A50_096b, 7);
            a[5] = 0;
            a[6] = 3;
            a[7] = 0;
        }
        break;
    }
}

void func_80138CFC(u8 *a)
{
    if (H(a, 0x6E) != -1) {
        func_80138E10(a);
    }
    switch (a[6]) {
    case 0:
        func_80077C40(a, D_80149A50_096b, 8);
        H(a, 0x44) = 0x1800;
        a[6]++;
        break;
    case 1:
        H(a, 0x44) -= 0x80;
        if (H(a, 0x44) >= 0) {
            W_d1fb(a, 0x30) += H(a, 0x44) << 7;
            if (H(a, 0x32) < H(a, 0x7A) + 0x140) {
                goto check;
            }
            H(a, 0x32) = UH(a, 0x7A) + 0x140;
        }
        H(a, 0x44) = 0;
        a[6] = 2;
    case 2:
    check:
        if (H(a, 0x6A) == 1) {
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

    temp_v1 = M2C_FIELD(arg0, u8 *, 6);
    switch (temp_v1) {                              /* irregular */
    case 0:
        M2C_FIELD(arg0, u16 *, 0x40) = 0x1EU;
        func_80077C40(arg0, &D_80149A50, 9);
        M2C_FIELD(M2C_FIELD(arg0, void **, 0xD0), s16 *, 0x38) = 0x1000;
        M2C_FIELD(M2C_FIELD(arg0, void **, 0xD0), s16 *, 0x3A) = 0x1000;
        M2C_FIELD(M2C_FIELD(arg0, void **, 0xD0), s16 *, 0x3C) = 0x1000;
        temp_v0 = (M2C_FIELD(arg0, u8 *, 0x2B) & 1) ^ 1;
        M2C_FIELD(arg0, s8 *, 0xBE) = temp_v0;
        if (temp_v0 != 0) {
            var_v0 = (M2C_FIELD(arg0, u16 *, 0x60) + 0x800) & 0xFFF;
        } else {
            var_v0 = M2C_FIELD(arg0, u16 *, 0x60);
        }
        M2C_FIELD(arg0, u16 *, 0x56) = var_v0;
        M2C_FIELD(arg0, s16 *, 0x6E) = -1;
        M2C_FIELD(arg0, u8 *, 6) = (u8) (M2C_FIELD(arg0, u8 *, 6) + 1);
        /* fallthrough */
    case 1:
        temp_v0_2 = M2C_FIELD(arg0, u16 *, 0x40) - 1;
        M2C_FIELD(arg0, u16 *, 0x40) = temp_v0_2;
        if ((temp_v0_2 << 0x10) == 0) {
            M2C_FIELD(arg0, s8 *, 5) = 0;
            M2C_FIELD(arg0, u8 *, 6) = 3U;
            M2C_FIELD(arg0, s8 *, 7) = 0;
            func_80077CFC(arg0, &D_80149A50, 0, 4);
        }
        return;
    }
}

s32 func_8013900C(void *a0)
{
    if (func_8013910C(a0) == 0) {
        return 0;
    }
    return func_8007778C(a0);
}

extern s32 func_8013910C();
s32 func_80139040(u8 *a)
{
    s16 dx, dz;
    s32 d;

    if (D_800E7FFE & 0x8200) {
        return 0;
    }
    if (func_8013910C(a) && (u16)(D_1F800162_b816 - *(u16 *)(a + 0x32) + 0xC8) < 0x191) {
        dx = D_1F800160_3621 - *(u16 *)(a + 0x2E);
        dz = D_1F800164_7d8c - *(u16 *)(a + 0x36);
        d = func_80084080(dx * dx + dz * dz);
        *(s16 *)(a + 0x70) = d;
        return (s16)d < 0x5DD;
    }
    return 0;
}

s32 func_8013910C(u8 *a)
{
    switch (a[3]) {
    case 0:
        if (D_1F800207 >= 4) {
            return 0;
        }
        break;
    case 1:
        if (D_1F800207 < 11 && D_1F800207 != 7) {
            return 0;
        }
        break;
    case 3:
        if (D_1F800160 >= 0x2EE1) {
            return 0;
        }
        break;
    case 4:
        if (D_1F800207 < 0x19) {
            return 0;
        }
        break;
    }
    return 1;
}

s32 func_801391C4(u8 *a) {
    s16 dz, dx;

    if (D_800E7FFE & 0x8200) {
        return 0;
    }
    dx = *(u16 *)D_1F800160_d288 - M2C_FIELD(a, u16 *, 0x2E);
    dz = *(u16 *)D_1F800164_6889 - M2C_FIELD(a, u16 *, 0x36);
    return func_80077768((s16)-func_80085690(dz, dx), M2C_FIELD(a, s16 *, 0x56), 0) != 0;
}

extern u8 D_800A3E38[];
extern u8 D_80146EA8[];
extern u8 D_80146EB8[];
extern u8 D_80146EE0[];
extern u8 D_80146F78[];
void f_RunWaterTempleMermaidInteraction(u8 *a) {
    u8 *g = (u8 *)&D_800BF870;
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
            func_80042354(1, 2);
            func_80040D68(a, D_800A3D90_b2d8);
            a[0x70] = 2;
            a[6] = 0;
            a[5] = 1;
        }
        break;
    case 1:
        a[1] = s;
        func_80077E7C(a);
        func_80041098(a);
        if (a[0x70] == 0xFF) {
            switch (a[6]) {
            case 0:
                func_80040D68(a, D_80146EA8);
                a[0x70] = 2;
                a[6]++;
                break;
            case 1:
                if (g[0x6F] == 0xFF) goto c;
                if (g[0x1CA] == 0) {
                    func_80040D68(a, D_80146EE0);
                    a[6] = 2;
                } else {
                    if (g[0x26B] != 0) {
                        func_80040D68(a, D_80146F78);
                    } else {
                        a[0x7A] = 6;
                        func_80040D68(a, D_80146EB8);
                    }
                    a[6] = 3;
                }
                a[0x70] = 2;
                break;
            c:
                a[0x7A] = 0xC;
                func_80040D68(a, D_80146EB8);
                a[6] = 3;
                a[0x70] = 2;
                break;
            case 2:
                if (g[0x26B] != 0) {
                    func_80040D68(a, D_80146F78);
                } else {
                    func_80040D68(a, D_800A3E38);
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
    func_8004190C(a);
}

extern u8 D_800BF937;
extern u8 D_80147108[];
extern u8 D_80146ED8[];
extern u8 D_80146EC8[];
extern u8 D_801471D0[];
extern u8 D_80147210[];
extern u8 D_80147250[];
extern u8 D_80147290[];
extern u8 D_801472A8[];
void f_RunTinyTombaMinaTombaGearInteraction(u8 *a)
{
    u8 *g;
    s32 r;
    s32 v;

    switch (a[5]) {
    case 0:
        if (D_800BF816 != 0) {
            return;
        }
        func_8007778C(a);
        if (a[0x2B] == 3) {
            func_80042354(1, 2);
            func_80040D68(a, D_800A3D70);
            a[0x70] = 2;
            a[6] = 0;
            a[5] = 1;
        }
        break;
    case 1:
        if (D_800BF816 == 0) {
            a[1] = 1;
            func_80077E7C(a);
        }
        func_80041098(a);
        if (a[0x46] == 0x17 && !(*(u16 *)D_1F80017C & 0xF)) {
            func_80074590(0x35, 0x14, 0);
        }
        if (a[0x70] == 0xFF) {
            switch (a[6]) {
            case 0:
                func_80040D68(a, D_80146EA8);
                a[0x70] = 2;
                a[6] = 1;
                break;
            case 1:
                v = D_800BF937;
                if (v == 0) {
                    func_80040D68(a, D_80147108);
                    a[0x70] = 2;
                    a[6] = 3;
                } else if (v != 0xFF) {
                    a[0x7A] = 7;
                    func_80040D68(a, D_80146ED8);
                    a[0x70] = 2;
                    a[6] = 2;
                } else {
                    a[0x7A] = 0x14;
                    func_80040D68(a, D_80146EC8);
                    a[0x70] = 2;
                    a[6] = 3;
                }
                break;
            case 2:
                g = (u8 *)&D_800BF870;
                if (g[0x268] != 0) {
                    a[0x47] = 0;
                    func_80040D68(a, D_801471D0);
                    r = 0;
                } else if (g[0x269] != 0) {
                    a[0x47] = 1;
                    func_80040D68(a, D_80147210);
                    r = 0;
                } else if (g[0x26A] != 0) {
                    a[0x47] = 2;
                    func_80040D68(a, D_80147250);
                    r = 0;
                } else if ((g[0x1D6] & 0xF) != 0xF) {
                    func_80040D68(a, D_80147290);
                    r = 1;
                } else {
                    func_80040D68(a, D_801472A8);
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
    func_8004190C(a);
}

extern u8 D_80141434[];
void f_UpdateWaterTempleMermaidAndGearNpcActor(u8 *a)
{
    u8 *g;

    switch (a[4]) {
    case 0:
        g = D_800ECF58;
        if (func_800519E0(a, 0xF, *(s32 *)(g + 0x70), D_80141434) != 0) {
            break;
        }
        *(s32 *)(a + 0x3C) = *(s32 *)(g + 0x38);
        func_80040CDC(a, D_80148790, D_800A3D18);
        a[0x7B] = 1;
        func_80041718(a, 1, 0);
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

s32 func_801398C0(s32 arg0) {
    D_800BF860 = arg0;
    return 1;
}

extern s32 D_800BF860;
s32 func_801398D0(void) {
    return D_800BF860 == 0;
}

s32 func_801398E0(void *arg0) {
    D_800BF870.pad1[0x1D5] = (D_800BF870.pad1[0x1D5] | (1 << M2C_FIELD(arg0, u8 *, 0x47))) & 0xEF;
    func_80074590(0x1A, 0x1B, 0);
    return 1;
}

extern s16 D_1F80016C;
s32 func_8013992C(u8 *a)
{
    u8 *t;
    switch (a[0x78]) {
    case 0:
        D_1F800190 = 0;
        D_1F800192 = 0;
        t = D_800E7E80;
        t[5] = 0x1F;
        t[6] = 0;
        a[0x78]++;
        break;
    case 1:
        D_1F800190 = D_1F80016C;
        if (D_800BFA35 == 3) {
            return 1;
        }
        break;
    }
    return 0;
}

extern u16 D_1F80016C_4910;
s32 func_801399B4(u8 *a) {
    u8 *g = D_800E7E80;
    switch (a[0x78]) {
    case 0:
        D_1F800190 = 0;
        D_1F800192 = 0;
        g[5] = 0x1F;
        g[6] = 0;
        a[0x78] = 1;
        break;
    case 1:
        if (D_800BF80F == 0) {
            D_1F800190 = D_1F80016C_4910;
        } else {
            D_1F800190 = 0;
            a[0x78]++;
        }
        break;
    case 2:
        if (D_800BF80F == 0) {
            return 1;
        }
        H(g, 0x2E) = 0x45BA;
        H(g, 0x32) = -0x1B3F;
        H(g, 0x36) = 0x1040;
        g[0x2A] = 6;
        break;
    default:
        return 0;
    }
    return 0;
}

extern s32 D_800ECF68;
extern u8 D_80017FE8[];
s32 func_80139A9C(u8 *a) {
    switch (a[0x78]) {
    case 0:
        a[0xB] &= 0x3F;
        D_800E806C = 8;
        H(a, 0x56) = -func_80085690((s16)(0x10F3 - HU(a, 0x36)), (s16)(0x3275 - HU(a, 0x2E)));
        H(a, 0x48) = func_80083F50(H(a, 0x56)) >> 4;
        H(a, 0x4C) = -func_80083E80(H(a, 0x56)) >> 4;
        H(a, 0x4A) = -0x1800;
        H(a, 0x50) = 0x1A0;
        H(a, 0x44) = 0xC00;
        {
            s32 t = D_800ECF68;
            W_bd21(a, 0x7C) = (s32)D_80017FE8;
            W_bd21(a, 0x3C) = t;
        }
        func_80041718(a, 0x66, 0);
        a[0x78]++;
        break;
    case 1:
        if (H(a, 0x4A) > 0) {
            func_80041718(a, 0x67, 8);
            a[0x78]++;
        }
    case 2:
        W_bd21(a, 0x2C) += H(a, 0x48) * H(a, 0x44);
        W_bd21(a, 0x34) += H(a, 0x4C) * H(a, 0x44);
        if (H(a, 0x2E) <= 0x3275) {
            H(a, 0x2E) = 0x3275;
            H(a, 0x36) = 0x10F3;
        }
        H(a, 0x4A) += H(a, 0x50);
        if (H(a, 0x4A) >= 0x3800) {
            H(a, 0x4A) = 0x3800;
        }
        W_bd21(a, 0x30) += H(a, 0x4A) << 8;
        if (H(a, 0x32) >= -0x1410) {
            func_80074590(0x17, -8, 0);
            H(a, 0x2E) = 0x3275;
            H(a, 0x32) = -0x1410;
            H(a, 0x36) = 0x10F3;
            a[0xB] = (a[0xB] & 0xC0) | 0x80;
            func_80041718(a, 0x68, 8);
            return 1;
        }
        break;
    }
    func_8006CBA8(a + 0x2C);
    return 0;
}

s32 func_80139CEC(u8 *a)
{
    switch (a[0x78]) {
    case 0:
        D_800BFA42 = 0x84;
        *(s16 *)(a + 0x56) = -func_80085690((s16)(0x11D7 - *(u16 *)(a + 0x36)), (s16)(0x30D4 - *(u16 *)(a + 0x2E)));
        *(s16 *)(a + 0x48) = func_80083F50(*(s16 *)(a + 0x56)) >> 4;
        *(s16 *)(a + 0x4C) = -func_80083E80(*(s16 *)(a + 0x56)) >> 4;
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
void f_RunRaftGuySinkWhitePlatformInteraction(u8 *a)
{
    u8 *b;
    u8 *t;

    b = P(a, 0x14);
    switch (a[5]) {
    case 0:
        func_8007778C(a);
        if (D_800BFA42 == 0x80) {
            D_800BF841 = 0;
            t = D_800E7E80;
            H(t, 0x2E) = 0x3545;
            H(t, 0x32) = -0x168C;
            H(t, 0x36) = 0x1040;
            t[0x2A] = 0x21;
            t[4] = 4;
            t[5] = 0x18;
            t[6] = 4;
            func_80040D68(a, D_801474AC);
            a[0x70] = 2;
            a[6] = 2;
            a[5] = 1;
        } else if (a[0x2B] == 3) {
            func_80042354(1, 2);
            func_80040D68(a, D_800A3D70);
            a[0x70] = 2;
            a[6] = 0;
            a[5]++;
        }
        break;
    case 1:
        a[1] = 1;
        func_80077E7C(a);
        func_80041098(a);
        if (a[0x70] == 0xFF) {
            switch (a[6]) {
            case 0:
                if (D_800BF8E1 == 0) {
                    func_80040D68(a, D_8014744C);
                } else {
                    a[0x7A] = 1;
                    func_80040D68(a, D_80147434);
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
        H(b, 0x2E) = H(a, 0x2E);
        H(b, 0x32) = H(a, 0x32) + 0x12C;
        H(b, 0x36) = H(a, 0x36);
        break;
    case 1:
        H(b, 0x2E) = (W_d1fb(P(a, 0xD0), 0x2C) + W_d1fb(P(a, 0xDC), 0x2C)) / 2;
        H(b, 0x32) = (W_d1fb(P(a, 0xD0), 0x30) + W_d1fb(P(a, 0xDC), 0x30)) / 2;
        H(b, 0x36) = (W_d1fb(P(a, 0xD0), 0x34) + W_d1fb(P(a, 0xDC), 0x34)) / 2;
        H(b, 0x56) = (H(a, 0x56) - 0x400) & 0xFFF;
        H(b, 0x2E) += (func_80083F50(H(a, 0x56)) * 40) >> 12;
        H(b, 0x36) += (-func_80083E80(H(a, 0x56)) * 40) >> 12;
        H(b, 0x2E) += 3 - (func_8009A450() & 7);
        H(b, 0x32) += 7 - (func_8009A450() & 0xF);
        H(b, 0x36) += 3 - (func_8009A450() & 7);
        break;
    case 2:
        H(b, 0x2E) = 0x3425;
        H(b, 0x36) = 0x1033;
        H(b, 0x32) += 0x10;
        if (H(b, 0x32) >= -0x15FE) {
            func_80074590(0xE, -0x10, 0);
            D_800BFA42 = 0x83;
            H(b, 0x32) = -0x15FE;
            a[0x5F] = 3;
        }
        break;
    }
    func_8004190C(a);
}

extern u8 D_801475E4[];
void f_RunWaterTempleRaftProgressInteraction(u8 *a) {
    u8 *g;

    switch (a[5]) {
    case 0:
        if (func_8007778C(a) != 0 && a[0x2B] == 3) {
            func_80042354(1, 2);
            func_80040D68(a, D_800A3D70);
            a[0x70] = 2;
            a[6] = 0;
            a[5] = 1;
        }
        break;
    case 1:
        a[1] = 1;
        func_80077E7C(a);
        func_80041098(a);
        if (a[0x70] == 0xFF) {
            switch (a[6]) {
            case 0:
                g = (u8 *)&D_800BF870;
                if (!(g[0x1D4] & 1)) {
                    g[0x1D4] |= 1;
                    func_80040D68(a, D_801475E4);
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
                    func_80040D68(a, D_80147434);
                }
                a[6] = 1;
                a[0x70] = 2;
                break;
            case 1:
                if (func_80041438(a, 0x2A8, 0x100) != 0) {
                    a[5] = 0;
                }
                break;
            }
        }
        break;
    }
    func_8004190C(a);
}

extern u8 D_80141524[];
void func_8013A398(u8 *a)
{
    u8 *g;

    switch (a[4]) {
    case 0:
        g = D_800ECF58;
        if (func_800519E0(a, 0xF, *(s32 *)(g + 0x78), D_80141524) != 0) {
            break;
        }
        func_80051B04(*(u8 **)(a + 0xC0), 0x1E, 0xF);
        func_80051B04(*(u8 **)(a + 0xE0), 0x1E, 0x10);
        *(s32 *)(a + 0x3C) = *(s32 *)(g + 0x38);
        func_80040CDC(a, D_80148790, D_800A3D18);
        a[0x7B] = 0;
        func_80041718(a, 0, 0);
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

extern void func_80041718();
s32 func_8013A578(u8 *a)
{
    switch (a[0x78]) {
    case 0:
        func_80041718(a, 0xA, 0);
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
            func_80041718(a, 0, 0);
            return 1;
        }
        return 0;
    }
    return 0;
}

s32 f_RunTooDarkToSeeNpcArrivalMotion(u8 *a)
{
    switch (a[0x78]) {
    case 0:
        a[0x78] = 1;
        func_80041768(a, 0x63, 0);
        H(a, 0x4A) = -0x1800;
        H(a, 0x50) = 0x200;
        break;
    case 1:
        W_d1fb(a, 0x30) += H(a, 0x4A) << 8;
        UH(a, 0x36) -= 8;
        UH(a, 0x4A) += UH(a, 0x50);
        if (H(a, 0x4A) > 0) {
            a[0x78]++;
            func_80041768(a, 0x64, 8);
        }
        break;
    case 2:
        W_d1fb(a, 0x30) += H(a, 0x4A) << 8;
        UH(a, 0x36) -= 8;
        UH(a, 0x4A) += UH(a, 0x50);
        if (H(a, 0x32) >= -0xF1E) {
            H(a, 0x32) = -0xF1E;
            return 1;
        }
        break;
    }
    return 0;
}

extern s32 D_800BF854;
extern u8 D_800BFB04;
extern u8 D_80147604[];
extern u8 D_80147644[];
extern u8 D_80147664[];
extern u8 D_8014766C[];
extern u8 D_801476AC[];
s32 f_RunTooDarkToSeeQuestStartAndBoxTurnIn(u8 *a)
{
    u8 *g;

    switch (a[6]) {
    case 0:
        if (D_800BF80F == 0) {
            a[6]++;
            func_80042354(1, 2);
            func_80040CDC(a, D_80148790, D_80147604);
            a[0x70] = 1;
        }
        break;
    case 1:
        func_80041098(a);
        if (a[0x70] == 0xFF) {
            a[6]++;
            g = (u8 *)&D_800BF870;
            if ((*(u16 *)(g + 0x2E) & 0x200) || (g[0x11] & 4)) {
                func_80040CDC(a, D_80148790, D_80147664);
                a[0xBF] = 1;
            } else {
                func_80040CDC(a, D_80148790, D_80147644);
                a[0xBF] = 0;
            }
            a[0x70] = 1;
        }
        break;
    case 2:
        func_80041098(a);
        if (a[0x70] == 0xFF) {
            if (D_800BFB04 != 0 && a[0xBF] == 0) {
                a[6] = 0;
                func_80040CDC(a, D_80148790, D_801476AC);
                a[0x70] = 1;
                return 2;
            }
            a[6]++;
            func_80040CDC(a, D_80148790, D_8014766C);
            a[0x70] = 1;
        }
        break;
    case 3:
        func_80041098(a);
        if (a[0x70] == 0xFF) {
            a[6]++;
            func_80042310();
            D_1F800137 = 2;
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

extern u8 D_80147694[];
extern u8 D_8014767C[];
extern u8 D_801478E4[];
extern u8 D_80147924[];
extern u8 D_8014791C[];
/* f_RunTooDarkToSeeInProgressDialogue, inlined */
static inline void func_8013AF48_inl(u8 *a)
{
    s32 s = a[6];
    u8 *g;

    switch (s) {
    case 0:
        if (D_800BF80F == 0) {
            {
                s32 one = 1;
                a[6] = one;
                func_80042354(one, 2);
            }
            g = (u8 *)&D_800BF870;
            if ((*(u16 *)(g + 0x2E) & 0x200) || (g[0x11] & 4)) {
                func_80040CDC(a, D_80148790, D_80147694);
            } else {
                func_80040CDC(a, D_80148790, D_8014767C);
            }
            a[0x70] = 1;
        }
        break;
    case 1:
        func_80041098(a);
        if (a[0x70] == 0xFF) {
            a[6]++;
            func_80042310();
            D_1F800137 = 2;
            D_800BF854 = s;
        }
        break;
    }
}
/* f_RunTooDarkToSeeBoxTurnInEntryScript, inlined */
static inline s32 func_8013B058_inl(u8 *a)
{
    switch (a[6]) {
    case 0:
        if (D_800BF80F != 0) {
            return 0;
        }
        {
            s32 one = 1;
            a[6] = one;
            func_80042354(one, 2);
        }
        func_80040CDC(a, D_80148790, D_801478E4);
        a[0x70] = 1;
        break;
    case 1:
        func_80041098(a);
        if (a[0x70] != 0xFF) {
            return 0;
        }
        a[6] = 0;
        func_80042310();
        return 1;
    }
    return 0;
}
/* f_RunTooDarkToSeePostQuestDialogue, inlined */
static inline void func_8013B110_inl(u8 *a)
{
    switch (a[6]) {
    case 0:
        if (a[0x2B] == 3) {
            {
                s32 one = 1;
                a[6] = one;
                func_80042354(one, 2);
            }
            if (D_800BF928 == 0xFF) {
                func_80040CDC(a, D_80148790, D_80147924);
            } else {
                func_80040CDC(a, D_80148790, D_8014791C);
            }
            a[0x70] = 1;
        }
        break;
    case 1:
        func_80041098(a);
        if (a[0x70] == 0xFF) {
            a[6] = 0;
            func_80042310();
        }
        break;
    }
}
void f_UpdateTooDarkToSeeQuestNpcActor(u8 *a)
{
    s32 one = 1;
    u8 *g;
    u8 *h;

    switch (a[4]) {
    case 0:
        g = D_800ECF58;
        if (func_800519E0(a, 0xF, *(s32 *)(g + 0x78), D_80141524) != 0) {
            break;
        }
        *(s32 *)(a + 0x3C) = *(s32 *)(g + 0x38);
        func_80077C40(a, D_80148790, 0);
        a[0] = 9;
        *(s16 *)(a + 0x80) = 0x50;
        *(s16 *)(a + 0x82) = 0xA0;
        *(s16 *)(a + 0x84) = 0xC0;
        *(s16 *)(a + 0x86) = 0x156;
        *(s16 *)(a + 0x56) = 0x800;
        h = (u8 *)&D_800BF870;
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
        func_8007778C(a);
        func_8004190C(a);
        switch (a[5]) {
        case 0:
            if (f_RunTooDarkToSeeQuestStartAndBoxTurnIn(a) == 2) {
                a[5] = 2;
                a[6] = 1;
            }
            break;
        case 1:
            func_8013AF48_inl(a);
            break;
        case 2:
            if (func_8013B058_inl(a) != 0) {
                a[5]++;
            }
            break;
        case 3:
            func_8013B110_inl(a);
            break;
        }
        func_800518FC(a);
        a[0x2B] = 0;
        if (D_800BF922 != 0xFF) {
            a[1] = 0;
        }
        break;
    case 2:
        break;
    case 3:
        func_8007A624(a);
        break;
    }
}

extern u8 D_800BFB28;
s32 f_SelectWisdomHalfRewardPresentationVariant(u8 *p)
{
    if (D_800BFB28 == 0) {
        p[0x7A] = 0xA;
    } else {
        p[0x7A] = 0xF;
    }
    return 1;
}

s32 f_SpawnTooDarkToSeeRevealPropAndConsumeSnowFireflyBox(void *a0)
{
    u8 *r = func_80072DDC(a0, 2, 3, 0x10);

    if (r != 0) {
        *(void **)(r + 0x1C) = f_UpdateWaterTempleQuestPropActor;
        r[3] = 0x1A;
        r[0x28] |= 0x80;
        func_8004D604(0x50, 1);
        return 1;
    }
    return 0;
}

s32 f_ConfigureTooDarkToSeeRewardInteractionPosition(void *a0)
{
    S13AE38 v;
    u8 *e;

    e = D_800E7E80;
    v.a = *(s16 *)(e + 0x2E);
    v.b = *(s16 *)(e + 0x32) - 0xC8;
    v.c = 0x15ED;
    func_80070F00(a0, 1, &v);
    func_800708B4(3);
    return 1;
}

s32 f_IsCurrentScriptActorControlModeIdle(void) {
    return M2C_FIELD(*(void **)0x1F800214, u8 *, 3) == 0;
}

void f_RunTooDarkToSeeInProgressDialogue(u8 *a)
{
    s32 s = a[6];
    u8 *g;

    switch (s) {
    case 0:
        if (D_800BF80F == 0) {
            {
                s32 one = 1;
                a[6] = one;
                func_80042354(one, 2);
            }
            g = (u8 *)&D_800BF870;
            if ((*(u16 *)(g + 0x2E) & 0x200) || (g[0x11] & 4)) {
                func_80040CDC(a, D_80148790, D_80147694);
            } else {
                func_80040CDC(a, D_80148790, D_8014767C);
            }
            a[0x70] = 1;
        }
        break;
    case 1:
        func_80041098(a);
        if (a[0x70] == 0xFF) {
            a[6]++;
            func_80042310();
            D_1F800137 = 2;
            D_800BF854 = s;
        }
        break;
    }
}

s32 f_RunTooDarkToSeeBoxTurnInEntryScript(u8 *a)
{
    switch (a[6]) {
    case 0:
        if (D_800BF80F != 0) {
            return 0;
        }
        {
            s32 one = 1;
            a[6] = one;
            func_80042354(one, 2);
        }
        func_80040CDC(a, D_80148790, D_801478E4);
        a[0x70] = 1;
        break;
    case 1:
        func_80041098(a);
        if (a[0x70] != 0xFF) {
            return 0;
        }
        a[6] = 0;
        func_80042310();
        return 1;
    }
    return 0;
}

void f_RunTooDarkToSeePostQuestDialogue(u8 *a)
{
    switch (a[6]) {
    case 0:
        if (a[0x2B] == 3) {
            {
                s32 one = 1;
                a[6] = one;
                func_80042354(one, 2);
            }
            if (D_800BF928 == 0xFF) {
                func_80040CDC(a, D_80148790, D_80147924);
            } else {
                func_80040CDC(a, D_80148790, D_8014791C);
            }
            a[0x70] = 1;
        }
        break;
    case 1:
        func_80041098(a);
        if (a[0x70] == 0xFF) {
            a[6] = 0;
            func_80042310();
        }
        break;
    }
}

extern u8 D_8014796C[];
void func_8013B1DC(u8 *a) {
    if (D_1F800207 == 0x2B) {
        a[0] = 3;
    } else {
        a[0] = 2;
    }
    func_8007778C(a);
    switch (a[5]) {
    case 0:
        if (!(D_800E7FFE & 0x8200) && D_1F800207 == 0x2B && D_1F800160 >= 0x37AA) {
            a[5] = 1;
        }
        break;
    case 1:
        if (func_8005308C() != 0) {
            func_80042354(1, 2);
            func_80040D68(a, D_8014796C);
            a[0x70] = 2;
            a[5]++;
        }
        break;
    case 2:
        func_80041098(a);
        if (a[0x70] == 0xFF) {
            D_800BFA43 = 1;
            a[0] = 9;
            H(a, 0x84) = 0xC0;
            H(a, 0x86) = 0x180;
            a[6] = 0;
            a[5] = 0;
            a[0x5E] = 1;
        }
        break;
    }
    func_8004190C(a);
}

extern u8 D_800BFA38;
extern u8 D_80147A3C[];
extern u8 D_8014795C[];
void func_8013B32C(u8 *a) {
    if (D_1F800207 == 0x2B) {
        a[0] = 9;
    } else {
        a[0] = 2;
    }
    switch (a[5]) {
    case 0:
        if (func_8007778C(a) != 0 && a[0x2B] == 3) {
            func_80042354(1, 2);
            func_80040D68(a, D_800A3D70);
            a[0x70] = 2;
            a[6] = 0;
            a[5] = 1;
        }
        break;
    case 1:
        a[1] = 1;
        func_80077E7C(a);
        func_80041098(a);
        if (a[0x70] == 0xFF) {
            switch (a[6]) {
            case 0:
                if (D_800BFA38 != 0) {
                    func_80040D68(a, D_80147A3C);
                    a[6] = 2;
                } else {
                    a[0x7A] = 4;
                    func_80040D68(a, D_8014795C);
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
    func_8004190C(a);
}

s32 func_8013B49C(u8 *a)
{
    u8 *o = *(u8 **)(a + 0x14);

    s32 dx, dy, dz;

    switch (a[0x78]) {
    case 0:
        o[5] = 0;
        func_800440E4(D_800E7E80, 0x8098, 4);
        H(a, 0x40) = 0xF;
        a[0x78]++;
        break;
    case 1:
        if (--H(a, 0x40) != 0) {
            return 0;
        }
        func_8004ED0C(0x9D, 1);
        func_8004D650(0x9D, 1);
        o[5] = 2;
        a[0x78]++;
        break;
    case 2:
        dx = (0x37A9 - H(o, 0x2E)) << 8;
        dy = (-0x22F1 - H(o, 0x32)) << 8;
        dz = (0x1E92 - H(o, 0x36)) << 8;
        H(a, 0x40) = 0x1E;
        H(a, 0x50) = -0x3000;
        a[0x78]++;
        H(a, 0x48) = dx / 30;
        H(a, 0x4A) = dy / 30;
        H(a, 0x4C) = dz / 30;
        break;
    case 3:
        W_d1fb(o, 0x2C) += H(a, 0x48) << 8;
        W_d1fb(o, 0x30) += H(a, 0x4A) << 8;
        W_d1fb(o, 0x34) += H(a, 0x4C) << 8;
        W_d1fb(o, 0x30) += H(a, 0x50) << 8;
        H(a, 0x50) += 0x340;
        if (--H(a, 0x40) == 0) {
            func_80074590(0x38, 0x16, 0);
            func_80074590(0x2A, 0x14, 0);
            H(o, 0x2E) = 0x37A9;
            H(o, 0x32) = -0x22F1;
            H(o, 0x36) = 0x1E92;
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
    u8 *c = D_800E8008;
    s32 m;
    s32 h;

    if (H(a, 0x42) != 0) {
        H(a, 0x42)++;
    }
    switch (a[0x78]) {
    case 0:
        m = func_800312D4(0x90C, a + 0x2C, -0xA);
        if (m != 0) {
            H(a, 0x42) = 1;
            a[0x78]++;
        }
        break;
    case 1:
        if (H(a, 0x42) < 0x2E) {
            if (!(H(a, 0x42) & 7)) {
                func_80074590(0x31, -0x14, 0);
            }
        } else {
            D_800BFA43 = 3;
            a[0x78]++;
        }
        break;
    case 2:
        if (H(a, 0x42) == 0x73) {
            func_8006CBA8(D_1F8000DC);
            func_8006CC1C(c, D_80147944, 0x1E);
            a[0x78]++;
        } else if (!(H(a, 0x42) & 0xF)) {
            func_80074590(0x1C, -0x12, 0);
        }
        break;
    case 3:
        if (func_8006CDCC(c) != 0) {
            H(a, 0x4E) = U(c, 0x3A);
            H(a, 0x50) = U(c, 0x3E);
            H(a, 0x52) = U(c, 0x42);
            a[0x78]++;
        }
    case 4:
        if (H(a, 0x42) == 0xA0) {
            func_80074590(0x2F, -0xA, 0);
            D_800BFA43 = 4;
            a[0x78] = 5;
        } else if (!(H(a, 0x42) & 0xF)) {
            func_80074590(0x1C, -0x12, 0);
        }
        break;
    case 5:
        switch (H(a, 0x42)) {
        case 0xAF:
            a[0x78]++;
        case 0xA5:
            func_80074590(0x30, -0xF, 0);
            break;
        }
        break;
    case 6:
        if (H(a, 0x42) >= 0xDC) {
            D_800BFA43 = 5;
            a[0x78]++;
        }
        break;
    case 7:
        if (H(a, 0x42) >= 0x136) {
            return 1;
        }
        break;
    }
    if ((u16)(U(a, 0x42) - 0xC8) < 0x6F) {
        func_800521F4(0, 0, 0x81, 2);
        if (!(H(a, 0x42) & 7) && H(a, 0x42) < 0x128) {
            func_80074590(0x2F, -0xA, 0);
        }
        m = 3;
        if (H(a, 0x42) < 0x100) {
            m = 7;
        }
        h = (s16)m >> 1;
        if ((s16)m != 0) {
            H(c, 0x3A) = U(a, 0x4E) + (h - (m & func_8009A450()));
            H(c, 0x3E) = U(a, 0x50) + (h - (m & func_8009A450()));
            H(c, 0x42) = U(a, 0x52) + (h - (m & func_8009A450()));
        }
    }
    return 0;
}

extern u8 D_800BFB51;
extern u8 D_80147AF4[];
void func_8013B9F8(u8 *a) {
    if (D_1F800207 == 0x2D) {
        a[0] = 9;
    } else {
        a[0] = 2;
    }
    switch (a[5]) {
    case 0:
        if (func_8007778C(a) != 0 && a[0x2B] == 3) {
            func_80042354(1, 2);
            func_80040D68(a, D_800A3D70);
            a[0x70] = 2;
            a[6] = 0;
            a[5] = 1;
        }
        break;
    case 1:
        a[1] = 1;
        func_80077E7C(a);
        func_80041098(a);
        if (a[0x70] == 0xFF) {
            switch (a[6]) {
            case 0:
                if (D_800BFB51 != 0) {
                    func_80040D68(a, D_80147AF4);
                    a[6] = 2;
                } else {
                    a[0x7A] = 0xC;
                    func_80040D68(a, D_8014795C);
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
    func_8004190C(a);
}

void func_8013BB64(u8 *a) {
    if (D_1F800207 == 0x2D) {
        a[0] = 9;
    } else {
        a[0] = 2;
    }
    switch (a[5]) {
    case 0:
        if (func_8007778C(a) != 0 && a[0x2B] == 3) {
            func_80042354(1, 2);
            func_80040D68(a, D_800A3D70);
            a[0x70] = 2;
            a[6] = 0;
            a[5] = 1;
        }
        break;
    case 1:
        a[1] = 1;
        func_80077E7C(a);
        func_80041098(a);
        if (a[0x70] == 0xFF) {
            switch (a[6]) {
            case 0:
                if (D_800BFE56 & 0x100) {
                    a[0x7A] = 0x11;
                } else {
                    a[0x7A] = 0x10;
                }
                func_80040D68(a, D_8014795C);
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
    func_8004190C(a);
}

extern u8 D_801414AC[];
void func_8013BCAC(u8 *a)
{
    u8 *g;

    switch (a[4]) {
    case 0:
        g = D_800ECF58;
        if (func_800519E0(a, 0xF, *(s32 *)(g + 0x3C), D_801414AC) != 0) {
            break;
        }
        *(s32 *)(a + 0x3C) = *(s32 *)(g + 0x38);
        func_80040CDC(a, D_80148790, D_800A3D18);
        a[0x7B] = 0;
        func_80041718(a, 0, 0);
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
                func_800312D4(0x90C, a + 0x2C, -0xA);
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
            func_800440E4(D_800E7E80, 0xCF, 2);
            a[0x78]++;
        }
        break;
    case 1:
        if (D_800BF80E != 0) {
            return 1;
        }
        break;
    }
    return 0;
}

s32 func_8013BFD0(void *arg0) {
    M2C_FIELD(M2C_FIELD(arg0, void **, 0x14), s8 *, 5) = 1;
    return 1;
}

s32 func_8013BFE4(u8 *a) {
    u8 *c = D_800BF844;
    s32 r;

    switch (a[0x78]) {
    case 0:
        func_80041718(a, 0x11, 4);
        func_800440E4(D_800E7E80, 0x80B4, 4);
        a[0x78]++;
        break;
    case 1:
        if (*(u16 *)(*(u8 **)(a + 0x38) + 4) != 0) {
            func_800521F4(0, 0, 0xA0, 4);
            if (SH(0x72) == 0) {
                func_80074590(0x31, 8, 0);
            } else {
                func_80074590(0xF, 5, 0);
            }
            a[0x78] = 2;
        }
        break;
    case 2:
        r = func_8009A450() & 0xF;
        *(s16 *)(c + 0x2E) = UH_1ff1(0x48) + 7 - r;
        r = func_8009A450() & 0xF;
        *(s16 *)(c + 0x32) = UH_1ff1(0x4A) + 7 - r;
        r = func_8009A450() & 0xF;
        *(s16 *)(c + 0x36) = UH_1ff1(0x4C) + 7 - r;
        if (a[0x79] == 1) {
            *(s16 *)(c + 0x2E) = UH_1ff1(0x48);
            *(s16 *)(c + 0x32) = UH_1ff1(0x4A);
            *(s16 *)(c + 0x36) = UH_1ff1(0x4C);
            return 1;
        }
        break;
    }
    return 0;
}

s32 func_8013C170(u8 *a) {
    u8 *b = D_800BF844;
    switch (a[0x78]) {
    case 0:
        func_80041718(a, 0x12, 4);
        func_800440E4(D_800E7E80, 0x80B4, 4);
        a[0x78]++;
        break;
    case 1:
        if (U(*(u8 **)(a + 0x38), 4) != 0) {
            func_800521F4(0, 0, 0xF0, 8);
            H(a,0x72) = 0;
            a[0x78]++;
        }
        break;
    case 2:
        if ((U(a,0x72) & 3) == 0) {
            func_80074590(0x31, 6, 0);
        }
        if (++H(a,0x72) >= 7) {
            a[0x78]++;
        }
        break;
    case 3:
        if (a[0x79] == 1) {
            func_800312D4(0x91A, b + 0x2C, -0xA);
            func_80051B04(*(s32 *)(b + 0xC0), 0xC, 0x6B);
            H(b,0x2E) = U(a,0x48) + 0x32;
            H(b,0x32) = U(a,0x4A);
            H(b,0x36) = U(a,0x4C);
            H(b,0x54) = 0xBB8;
            return 1;
        }
        break;
    }
    if (a[0x78] >= 2) {
        H(b,0x2E) = U(a,0x48) + 7 - (func_8009A450() & 0xF);
        H(b,0x32) = U(a,0x4A) + 7 - (func_8009A450() & 0xF);
        H(b,0x36) = U(a,0x4C) + 7 - (func_8009A450() & 0xF);
    }
    return 0;
}

extern u8 D_800BFA36;
extern u8 D_80147C3C[];
extern u8 D_800A3E58[];
extern u8 D_80147C2C[];
extern u8 D_80147C64[];
void f_RunCrystalPanelMakerCraftingInteraction(u8 *a) {
    u8 *g;
    s32 n;
    s32 st = a[5];
    switch (st) {
    case 0:
        if (func_8007778C(a) != 0 && a[0x2B] == 3) {
            func_80042354(1, 2);
            func_80040D68(a, D_800A3D90_b2d8);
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
        func_80077E7C(a);
        func_80041098(a);
        if (a[0x70] != 0xFF) break;
        n = a[6];
        switch (n) {
        case 0:
            func_80040D68(a, D_80147C3C);
            a[0x70] = 2;
            a[6] = 1;
            break;
        case 1:
            g = (u8 *)&D_800BF870;
            if (g[0x2E2] == 0) {
                if (g[0x1C6] == 0) {
                    g[0x1C6] = 1;
                    func_80040D68(a, D_800A3E58);
                } else {
                    a[0x7A] = 3;
                    func_80040D68(a, D_80147C2C);
                }
            } else {
                g[0x1C6] = 2;
                func_80040D68(a, D_80147C64);
            }
            a[6] = 2;
            a[0x70] = 2;
            break;
        case 2:
            if (func_80041438(a, 0x6D2, 0x100) != 0) {
                if (D_800BFA36 == 2) {
                    a[0x5E] = 1;
                }
                a[5] = 0;
            }
            break;
        }
        break;
    }
    func_8004190C(a);
}

void f_RunCrystalPanelMakerPostCraftInteraction(u8 *a) {
    u8 *g;

    switch (a[5]) {
    case 0:
        if (func_8007778C(a) != 0 && a[0x2B] == 3) {
            func_80042354(1, 2);
            func_80040D68(a, D_800A3D90_b2d8);
            a[0x70] = 2;
            a[6] = 0;
            a[5] = 1;
        }
        break;
    case 1:
        a[1] = 1;
        func_80077E7C(a);
        func_80041098(a);
        if (a[0x70] == 0xFF) {
            switch (a[6]) {
            case 0:
                g = (u8 *)&D_800BF870;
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
                func_80040D68(a, D_80147C2C);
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
    func_8004190C(a);
}

void f_UpdateCrystalPanelMakerNpcActor(u8 *a)
{
    u8 *g;
    s32 k;

    switch (a[4]) {
    case 0:
        g = D_800ECF58;
        if (func_800519E0(a, 0xF, *(s32 *)(g + 0x78), D_80141524) != 0) {
            break;
        }
        func_80051B04(*(u8 **)(a + 0xC4), 0x1E, 0x11);
        *(s32 *)(a + 0x3C) = *(s32 *)(g + 0x38);
        func_80040CDC(a, D_80148790, D_800A3D18);
        a[0x7B] = 2;
        func_80041718(a, 2, 0);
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

s32 func_8013C860(u8 *p)
{
    u8 *a = D_800BF844;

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
void f_Update100YearOldManActor(u8 *a)
{
    u8 *g;
    u8 *st;
    u8 v;

    switch (a[4]) {
    case 0:
        g = D_800ECF58;
        if (func_800519E0(a, 0xF, *(s32 *)(g + 0x3C), D_80141614) != 0) {
            break;
        }
        *(s32 *)(a + 0x3C) = *(s32 *)(g + 0x38);
        func_80040CDC(a, D_80148790, D_800A3D90_b2d8);
        func_80041718(a, 0xB, 0);
        *(s16 *)(a + 0x56) = 0x140;
        st = (u8 *)&D_800BF870;
        v = st[0xCD];
        if (v == 0xFF) {
            a[0x5E] = 3;
            func_80041768(a, 0, 0);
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
        func_80077E7C(a);
        func_80041098(a);
        func_8004190C(a);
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
        func_800518FC(a);
        break;
    case 2:
        break;
    case 3:
        func_8007A624(a);
        break;
    }
}

extern M2C_UNK D_800A3D90;
void func_8013CAC0(void *arg0) {
    if (M2C_FIELD(arg0, u8 *, 0x2B) == 3) {
        func_80042354(1, 1);
        func_80040D68(arg0, &D_800A3D90);
        M2C_FIELD(arg0, s8 *, 0x70) = 1;
        M2C_FIELD(arg0, s8 *, 5) = 1;
    }
}

extern void *D_80147E24[];
void func_8013CB14(u8 *a)
{
    if (a[0x71] == 0xFF) {
        func_80040D68(a, D_80147E24[a[0x5E]]);
        a[5] = 2;
        a[0x70] = 1;
    }
}

void f_Advance100YearOldManScriptState(u8 *p)
{
    u8 *g;

    if (p[0x71] == 0xFF) {
        switch (p[0x5E]) {
        case 0:
            g = (u8 *)&D_800BF870;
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
    s16 *t = D_80147E98[H(a, 0x72)];
    u8 *r;
    u8 *q;
    s32 hy, tx, ty, tz, tw;

    switch (a[0x78]) {
    case 0:
        if (H(a, 0x72) == 1) {
            D_800E806C = 8;
            func_8006CBA8(a + 0x2C);
            r = func_80031220(0x913, 0, -0x1E);
            if (r != 0) {
                *(u8 **)(r + 0x10) = a;
            }
            *(u8 **)(a + 0x10) = r;
        } else {
            func_80074590(2, -7, 0);
            W_d1fb(a, 0x10) = 0;
        }
        func_80041718(a, 2, 4);
        ty = t[1];
        hy = H(a, 0x32);
        tz = t[2];
        tw = t[3];
        H(a, 0x4E) = ((t[0] - H(a, 0x2E)) << 8) / t[4];
        H(a, 0x50) = ((ty - hy) << 8) / t[4];
        H(a, 0x52) = ((tz - H(a, 0x36)) << 8) / t[4];
        H(a, 0x4C) = ((tw - H(a, 0x58)) << 8) / t[4];
        H(a, 0x40) = t[4];
        a[0x78]++;
    case 1:
        if (H(a, 0x72) == 0 && H(a, 0x40) == t[4] - 7) {
            v[0] = U(W_d1fb(a, 0xD8), 0x2C);
            v[1] = -0x2208;
            v[2] = U(W_d1fb(a, 0xD8), 0x34);
            func_8011BD98(7, v, 0x10);
        }
        if (H(a, 0x40) == 0) {
            func_80041718(a, 0, 4);
            H(a, 0x2E) = t[0];
            H(a, 0x32) = t[1];
            H(a, 0x36) = t[2];
            H(a, 0x58) = t[3];
            q = (u8 *)W_d1fb(a, 0x10);
            if (q != 0) {
                q[4] = 2;
            }
            return 1;
        }
        if (H(a, 0x72) == 1 && H(a, 0x32) >= -0x2AF8) {
            func_8006CBA8(a + 0x2C);
        }
        H(a, 0x40)--;
        W_d1fb(a, 0x2C) += H(a, 0x4E) << 8;
        W_d1fb(a, 0x30) += H(a, 0x50) << 8;
        W_d1fb(a, 0x34) += H(a, 0x52) << 8;
        H(a, 0x58) += H(a, 0x4C) >> 8;
        break;
    }
    return 0;
}

s32 func_8013CF34(u8 *a) {
    u8 *o;
    s32 dx, dy, dz, dw;
    switch (a[0x78]) {
    case 0:
        o = func_80031220(0x918, 0, -0x1E);
        if (o != 0) {
            *(u8 **)(o + 0x10) = a;
        }
        func_80074590(7, 0xF, 0);
        func_80041718(a, 2, 4);
        dx = 0x3335 - H(a,0x2E);
        dy = -0x21BC - H(a,0x32);
        dz = 0x1D15 - H(a,0x36);
        dw = 0xD20 - H(a,0x56);
        H(a,0x4E) = (dx << 8) / 32;
        H(a,0x50) = (dy << 8) / 32;
        H(a,0x52) = (dz << 8) / 32;
        H(a,0x4C) = (dw << 8) / 32;
        H(a,0x4A) = -0x2C00;
        H(a,0x40) = 0x20;
        a[0x78]++;
    case 1:
        if (H(a,0x40) == 0) {
            func_80041718(a, 0, 4);
            H(a,0x2E) = 0x3335;
            H(a,0x32) = -0x21BC;
            H(a,0x36) = 0x1D15;
            H(a,0x58) = 0xD20;
            func_80074590(7, 2, 0);
            return 1;
        }
        H(a,0x40)--;
        W_bd21(a,0x2C) += H(a,0x4E) << 8;
        W_bd21(a,0x30) += H(a,0x50) << 8;
        W_bd21(a,0x34) += H(a,0x52) << 8;
        H(a,0x56) += H(a,0x4C) >> 8;
        W_bd21(a,0x30) += H(a,0x4A) << 8;
        H(a,0x4A) += 0x380;
        if (H(a,0x32) >= -0x21BB) {
            H(a,0x32) = -0x21BC;
        }
        if (H(a,0x4A) >= 0) {
            H(a,0x58) += 0x18;
            if (H(a,0x58) > 0x1000) {
                H(a,0x58) = 0x1000;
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
        if (D_800BF8E2 == 0) {
            a[5] = 1;
        } else {
            a[5] = 2;
        }
        a[6] = 0;
        break;
    case 1:
        func_8007778C(a);
        switch (a[6]) {
        case 0:
            if (D_800E7FFE & 0x8200) break;
            if (D_1F800207 != 0x15) break;
            if (D_1F800164 < 0x16A8) break;
            a[6] = 1;
            break;
        case 1:
            if (func_8005308C() != 0) {
                func_80042354(1, 2);
                func_80040D68(a, D_80147E40);
                a[0x70] = 2;
                a[6]++;
            }
            break;
        case 2:
            func_80041098(a);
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
            if (D_1F800207 == 0x15) {
                a[1] = 1;
                func_80077E7C(a);
            } else {
                func_8007778C(a);
            }
            if (D_800BFA3B == 3) {
                o = func_80031220(0x915, 0, -0x1E);
                if (o != 0) {
                    *(u8 **)(o + 0x10) = a;
                }
                func_80040D68(a, D_80147EAC);
                a[0x70] = 2;
                func_80051B04(*(s32 *)(a + 0xD8), 0x21, 6);
                a[6]++;
            }
            break;
        case 1:
            a[1] = s;
            func_80077E7C(a);
            func_80041098(a);
            if (a[0x70] == 0xFF) {
                a[4] = 3;
            }
            break;
        }
        break;
    }
    func_8004190C(a);
}

extern u8 D_80141814[];
extern u8 D_80149E30[];
void f_UpdateGiantFishWakeupActor(u8 *a)
{
    u8 *g;

    switch (a[4]) {
    case 0:
        g = D_800ECF58;
        if (func_800519E0(a, 7, *(s32 *)(g + 0x84), D_80141814) != 0) {
            break;
        }
        *(s32 *)(a + 0x3C) = *(s32 *)(g + 0x88);
        func_80051B04(*(u8 **)(a + 0xD8), 0x21, 7);
        func_80040CDC(a, D_80149E30, D_800A3D18);
        func_80041718(a, 0, 0);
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

s32 func_8013D4EC(void *arg0) {
    u16 temp_v0;

    if ((D_800BF80E != 0) || (temp_v0 = M2C_FIELD(arg0, u16 *, 0x72), M2C_FIELD(arg0, u16 *, 0x72) = (u16) (temp_v0 - 1), ((temp_v0 << 0x10) <= 0))) {
        return 1;
    }
    return 0;
}

s32 func_8013D528(u8 *a) {
    s32 k = 0x66;
    s32 t;
    if (H(a, 0x72) == 0) {
        k = 0x2C;
    }
    switch (a[0x78]) {
    case 0:
        func_80074590(7, -6, 0);
        H(a, 0x64) = UH(a, 0x56) + 0x800;
        if (H(a, 0x72) == 0) {
            func_80041718(a, 1, 4);
        } else {
            func_80041718(a, 2, 4);
        }
        a[0x78]++;
        break;
    case 1:
        t = UH(a, 0x56) + k;
        UH(a, 0x56) = t;
        if ((s16)t >= H(a, 0x64)) {
            UH(a, 0x56) = t & 0xFFF;
            func_80041718(a, 0, 4);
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
    M2C_FIELD(arg0, u16 *, 0x58) = (u16) M2C_FIELD(arg0, u16 *, 0x72);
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
extern u8 *D_1F80021C;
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
    p = D_1F80021C + t[idx].a * 32 + base * 32;
    func_8001D2A8(n, p, p + (t[idx].b + 1) * 32, 0);
}

extern u16 D_8014853C[];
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
        a[3] = func_8009A450() & 7;
    case 1:
        if (--*(s16 *)(a + 0x40) == -1) {
            *(s16 *)(a + 0x50) = 0;
            a[5]++;
            *(s16 *)(a + 0x40) = a[3] * 10;
        } else {
            *(s16 *)(a + 0x32) -= 4;
            *(s32 *)(a + 0x30) -= func_80083E80(*(s16 *)(a + 0x50)) * 0xC0;
            *(s16 *)(a + 0x50) += 0x80;
            *(s16 *)(a + 0x36) += D_8014853C[a[3]];
        }
        break;
    case 2:
        if (*(s16 *)(a + 0x40) != 0) {
            *(s32 *)(a + 0x30) -= func_80083E80(*(s16 *)(a + 0x50)) << 7;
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
        MEMBER_AT(s16, a, 0x4A) = ((D_1F800162 - *(s16 *)(a + 0x32) - 0xFA) * 16) / *(s16 *)(a + 0x40);
        MEMBER_AT(s16, a, 0x4C) = ((D_1F800164 - *(s16 *)(a + 0x36)) * 16) / *(s16 *)(a + 0x40);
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
        if (func_8009A450() & 1) {
            *(s16 *)(a + 0x52) = 0;
        } else {
            *(s16 *)(a + 0x52) = 0x800;
        }
        *(s16 *)(a + 0x50) = 0;
        break;
    case 6:
        x = *(u16 *)&D_1F800162;
        z = *(u16 *)&D_1F800164;
        *(s16 *)(a + 0x32) = x - 0xFA;
        *(s16 *)(a + 0x36) = z;
        *(s32 *)(a + 0x30) += func_80083E80(*(s16 *)(a + 0x50)) << 11;
        if (a[3] & 1) {
            *(s16 *)(a + 0x44) = (func_80083E80(*(s16 *)(a + 0x52)) * 0xC0) >> 4;
        } else {
            *(s16 *)(a + 0x44) = (func_80083E80(*(s16 *)(a + 0x52)) * 0xA0) >> 4;
        }
        *(s16 *)(a + 0x50) += 0x28;
        *(s16 *)(a + 0x52) += 0x18;
        *(s32 *)(a + 0x34) += *(s16 *)(a + 0x4C) * *(s16 *)(a + 0x44);
        break;
    }
}

void func_8011BC14();
void f_UpdateTooDarkToSeeCutsceneEffectActor(u8 *a) {
    switch (a[4]) {
    case 0:
        a[0xB] = 0x16;
        a[0xD] = 1;
        W_d1fb(a, 0x78) = 0;
        W_d1fb(a, 0x7C) = (s32)func_8011BC14;
        H(a, 0x60) = 0;
        H(a, 0x42) = 0;
        a[4]++;
        break;
    case 1:
        f_UpdateTooDarkToSeeCutsceneEffectMotion(a);
        a[1] = 1;
        func_80077E7C(a);
        if (D_800BFA50 >= 0x14) {
            if (a[3] == 0 && H(a, 0x60) < 7) {
                if ((++UH(a, 0x42) & 3) == 0) {
                    func_80074590(0x38, (s8)(H(a, 0x60) * 2 + 0xA), 0);
                    H(a, 0x60)++;
                }
            } else {
                a[4] = 3;
            }
        }
        break;
    case 2:
    case 3:
        func_8007A624(a);
        break;
    }
}

void f_UpdateTooDarkToSeeCutsceneEffectActor();
u8 *f_SpawnTooDarkToSeeCutsceneEffect(u8 *a, s32 b) {
    u8 *p = func_80072DDC(0, 0, 2, 71);

    if (p != NULL) {
        M2C_FIELD(p, void **, 0x1C) = f_UpdateTooDarkToSeeCutsceneEffectActor;
        p[0x3] = b;
        p[0x28] = (p[0x28] | 0x80);
        M2C_FIELD(p, s16 *, 0x2E) = M2C_FIELD(a, u16 *, 0x2);
        M2C_FIELD(p, s16 *, 0x32) = M2C_FIELD(a, u16 *, 0x6);
        M2C_FIELD(p, s16 *, 0x36) = M2C_FIELD(a, u16 *, 0xA);
    }
    return p;
}

void f_UpdateHolyPedestalActivationEffectActor(u8 *a)
{
    u8 *o;

    switch (a[4]) {
    case 0:
        a[0xB] = 0x20;
        *(void **)(a + 0x18) = func_8011973C;
        H(a, 0x86) = 0x1A4;
        H(a, 0x84) = 0;
        H(a, 0x40) = 0;
        if (D_800BF850 != 0) {
            H(a, 0x60) = 0x100;
            a[4] = 1;
            H(a, 0x80) = 0x32;
            a[0] = 1;
        } else {
            a[4] = 2;
            H(a, 0x80) = 0;
            H(a, 0x60) = 0;
            a[0] = 2;
        }
        H(a, 0x82) = UH(a, 0x80) * 2;
        break;
    case 1:
        if (D_800BF850 == 0) {
            a[4] = 2;
            a[0] = 2;
        }
        if (H(a, 0x60) < 0x100) {
            H(a, 0x60) += ((0x100 - H(a, 0x60)) >> 2) + 1;
        }
        if (H(a, 0x80) < 0x32) {
            H(a, 0x80) += ((0x32 - H(a, 0x80)) >> 2) + 1;
        }
        if (func_8007778C(a) != 0 && !(*(u16 *)D_1F80017C & 0xF)) {
            func_8003116C(0x907, a + 0x2C, -0x14);
        }
        if (a[1] != 0 && H(a, 0x80) >= 0xB && (o = f_FindOverlappingActiveType1Class0Actor(a)) != 0) {
            H(a, 0x40)++;
            if (H(a, 0x40) >= 0x1F) {
                o[0] = 2;
                o[4] = 2;
                o[5] = 3;
                o[6] = 0;
            }
        } else {
            H(a, 0x40) = 0;
        }
        break;
    case 2:
        H(a, 0x40) = 0;
        if (D_800BF850 != 0) {
            a[4] = 1;
        }
        if (H(a, 0x60) != 0) {
            H(a, 0x60) -= (H(a, 0x60) >> 2) + 1;
        }
        if (H(a, 0x80) != 0) {
            H(a, 0x80) -= (H(a, 0x80) >> 2) + 1;
        }
        func_8007778C(a);
        break;
    case 3:
        func_8007A624(a);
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
    if (func_80080840(D_800BF498.x1C) == 1) {
        return 1;
    }
    if (func_80080840(D_800BF498.x20) == 1) {
        return 2;
    }
    if (func_80080840(D_800BF498.x24) == 1) {
        return 3;
    }
    if (func_80080840(D_800BF498.x28) == 1) {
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
        func_8009BA90(port);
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
            func_80080840(D_800BF498.x2C);
            func_80080840(D_800BF498.x30);
            func_80080840(D_800BF498.x34);
            func_80080840(D_800BF498.x38);
            func_8009BAB0(port);
            while (1) {
                if (func_80080840(D_800BF498.x2C) == 1) {
                    break;
                }
                if (func_80080840(D_800BF498.x30) == 1) {
                    break;
                }
                if (func_80080840(D_800BF498.x34) == 1) {
                    break;
                }
                if (func_80080840(D_800BF498.x38) == 1) {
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
            a->x4 = func_800808B0(n, 0x8001);
            if (a->x4 != -1) {
                if (func_800808C0(a->x4, 0x200, 0) != -1) {
                    func_80080840(D_800BF498.x1C);
                    func_80080840(D_800BF498.x20);
                    func_80080840(D_800BF498.x24);
                    func_80080840(D_800BF498.x28);
                    func_800808D0(a->x4, dst, 0xA00);
                    ok = 1;
                    goto done;
                }
                func_800808F0(a->x4);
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
    if (func_80080840(D_800BF498.x1C) == 1) {
        return 1;
    }
    if (func_80080840(D_800BF498.x20) == 1) {
        return 2;
    }
    if (func_80080840(D_800BF498.x24) == 1) {
        return 3;
    }
    if (func_80080840(D_800BF498.x28) == 1) {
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
    func_800808F0(a->x4);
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
        func_80080840(D_800BF498.x2C);
        func_80080840(D_800BF498.x30);
        func_80080840(D_800BF498.x34);
        func_80080840(D_800BF498.x38);
        func_8009BAB0(port);
        while (1) {
            if (func_80080840(D_800BF498.x2C) == 1) {
                break;
            }
            if (func_80080840(D_800BF498.x30) == 1) {
                break;
            }
            if (func_80080840(D_800BF498.x34) == 1) {
                break;
            }
            if (func_80080840(D_800BF498.x38) == 1) {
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
            func_8009A420(tbl, 0, 0x3C);
            tbl = (u8 *)ent;
            e = tbl + i * 0x3C;
            func_8009A420(e, 0, 0x3C);
            ((CrdEnt *)e)->idx = i;
            ((CrdEnt *)e)->used = 0;
        }
        func_8009B0C0(path, D_8010A480, (u8)port);
        n = 0x12;
        if (func_80080940(path, &dir) != 0) {
            nm = (char *)&dir;
            do {
                if (func_8009A640(D_8010A48C, nm, 0x12) == 0) {
                    func_8009B0C0(path, D_8010A4A0, (u8)port, nm);
                    pp = path;
                    for (i = 0; i < 7; i++) {
                        fd = func_800808B0(pp, 1);
                        if (fd != -1) {
                            if (func_800808C0(fd, 0x200, 0) != -1) {
                                if (func_800808D0(fd, hdr, 0x80) != -1) {
                                    func_800808F0(fd);
                                    ok = 1;
                                    goto done;
                                }
                            }
                            func_800808F0(fd);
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
                        e = tbl + func_8009A1F0(&nm[n + 1]) * 0x3C;
                    } else {
                        e = tbl + func_8009A1F0(&nm[n]) * 0x3C;
                    }
                    ((CrdEnt *)e)->used = 1;
                    ((CrdEnt *)e)->x2 = 1;
                    func_8009A5B0(e + 3, path);
                    ((CrdEnt *)e)->x24 = h[0x13];
                    ((CrdEnt *)e)->x34 = *(u32 *)(h + 8);
                    ((CrdEnt *)e)->x38 = *(u32 *)(h + 0xC);
                }
            } while (func_80080900(&dir) != 0);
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
        func_8009BA90((u8)port);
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
            func_8009A5B0(s->xC, msg);       \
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
        func_8009BA90((u8)port);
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
            func_80080840(D_800BF498.x2C);
            func_80080840(D_800BF498.x30);
            func_80080840(D_800BF498.x34);
            func_80080840(D_800BF498.x38);
            func_8009BAB0((u8)port);
            while (1) {
                if (func_80080840(D_800BF498.x2C) == 1) {
                    break;
                }
                if (func_80080840(D_800BF498.x30) == 1) {
                    break;
                }
                if (func_80080840(D_800BF498.x34) == 1) {
                    break;
                }
                if (func_80080840(D_800BF498.x38) == 1) {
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
        func_80080840(D_800BF498.x1C);
        func_80080840(D_800BF498.x20);
        func_80080840(D_800BF498.x24);
        func_80080840(D_800BF498.x28);
        func_8009BAA0((u8)port);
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
                func_8009BA90((u8)port);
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
            func_8009A5B0(s->xC, msg);       \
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
extern void *D_800A2854_e47c[];
extern void *D_800A3A4C[];
extern void *D_80017334[];
extern void *D_800ECF58_cc92[];
void func_8013F150(u8 *a)
{
    QHud q;
    RHud r;
    u8 *p;
    u32 *p2;
    s32 i, j;

    func_80079374(0x14, 0x12, 0, D_8010A4AC, 5);
    func_8005019C(D_8010A4B4, 0x40, 0, 5);
    func_80033AFC(0x4000, 0x14, 0x3C, 5);
    func_80033AFC(0x8000, 0x60, 0x3C, 5);
    func_80033AFC(0x2000, 0xAC, 0x3C, 5);
    func_80033AFC(0x1000, 0xF8, 0x3C, 5);
    func_80079324(0x1C, 0x38, 0x12, D_800A2854_e47c[42], 5);
    func_80079324(0x68, 0x38, 0x12, D_800A3A4C[6], 5);
    if (a[0] == 0x6B) {
        func_80079324(0xB4, 0x38, 0x12, D_800A3A4C[6], 5);
    } else {
        func_80079324(0xB4, 0x38, 0x12, D_800A2854_e47c[41], 5);
    }
    if (a[0] == 0x65) {
        func_80079324(0x100, 0x38, 0x12, D_800A2854_e47c[43], 5);
    } else {
        func_80079324(0x100, 0x38, 0x12, D_800A3A4C[6], 5);
    }
    p = (u8 *)(*(P16 **)&D_800BF544_37fb)++;
    p[3] = 3;
    *(u32 *)(p + 4) = 0x10101;
    p[7] = 0x62;
    *(u16 *)(p + 8) = D_8010A4BC[0];
    *(u16 *)(p + 0xA) = D_8010A4BC[1];
    *(u16 *)(p + 0xC) = D_8010A4BC[2];
    *(u16 *)(p + 0xE) = D_8010A4BC[3];
    do {
        u32 *ot = D_800ED8C8;
        *(u32 *)p = ot[5] | 0x03000000;
        ot[5] = (u32)p;
    } while (0);
    p2 = (u32 *)(*(P12 **)&D_800BF544_37fb)++;
    func_80083DE0(p2, 0, 0, 0, 0);
    do {
        u32 *ot = D_800ED8C8;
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
            func_8007E6DC(&r, D_80017334[0xF0], D_800ECF58_cc92[0], &q);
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
        func_80079374(0x64, 8, 0, a->x10, 4);
        func_8005019C(D_8010A4C4, 0x40, 0, 4);
    }
    s = a->xC;
    if (*s != 0) {
        crd_measure(s, &w, &n);
        r.x = 0xA0 - w * 4;
        r.y = 0x52;
        r.w = w * 8;
        r.h = n * 16;
        func_80079374(r.x, 0x52, 0, D_800BF498.xC, 4);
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
        r.x = 0x50 - func_8009A600(str) * 4;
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
        func_80079374((s16)(r.x + r.w), r.y, col, str, 3);
        r.w *= 2;
        r.w += func_8009A600(str) << 3;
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
    func_80079374((s16)(r->x + r->w), r->y, col, str, 3);
    r->w *= 2;
    r->w += func_8009A600(str) << 3;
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
    if (D_800E7E68 & 0x2000) {
        func_8001CBA8(a, 0);
        func_8001CBA8(a, 1);
        H(D_1F800138_5432, 0x50) = 2;
    }
    if (D_800E7E68 & 0x1000) {
        func_8001CBA8(a, 0);
        func_8001CBA8(a, 1);
        H(D_1F800138_5432, 0x50) = 3;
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
            func_8009A5B0(s->xC, msg);       \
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
            func_8009A5B0(s->x10, msg);      \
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
        if ((D_800E7E68 & 0x80) && (mask & 1) && a[0x44] != 1) {
            func_80074590(0x15, 0, 0);
            a[0x44] = 1;
        }
        if ((D_800E7E68 & 0x20) && (mask & 2) && a[0x44] != 2) {
            func_80074590(0x15, 0, 0);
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
    if (D_800E7E68 & 0x2000) {
        func_8001CBA8(a, 0);
        func_8001CBA8(a, 1);
        *(u16 *)(D_1F800138_5432 + 0x50) = 2;
    }
    p = D_800E7E68;
    if (p & 0x1000) {
        func_8001CBA8(a, 0);
        func_8001CBA8(a, 1);
        *(u16 *)(D_1F800138_5432 + 0x50) = 3;
        return;
    }
    if ((p & 0x4000) && a[0x44] != 0) {
        func_80074590(0x11, 0, 0);
        a[0x45] = a[0x44];
        a[0x46] = a[0x44] - 1;
        CRD_MSG(0x30, D_800A2914);
        a[0] = 0x66;
        a[1] = 0;
        a[0x3F] = 0x6A;
    }
}

extern s32 D_800A291C;
extern s32 D_800A2928;
#define MSG_8013FCD4(id, msg)                \
    {                                        \
        CrdMenu *s;                          \
        s32 w, m;                            \
        w = id;                              \
        s = &D_800BF498;                     \
        m = -1;                              \
        if (s->x18 != w) {                   \
            func_8009A5B0(s->xC, msg);       \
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
    if (D_800E7E68 & 0x80) {
        if (a[0x53] != 0) {
            func_80074590(0x15, 0, 0);
            a[0x53] = 0;
        }
    }
    if (D_800E7E68 & 0x20) {
        if (a[0x53] == 0) {
            func_80074590(0x15, 0, 0);
            a[0x53] = 1;
        }
    }
    p = D_800E7E68;
    r = -1;
    if (p & 0x4000) {
        r = a[0x53];
    } else if (p & 0x2000) {
        r = 1;
    }
    switch (r) {
    case 0:
        func_80074590(0x11, 0, 0);
        CRD_MSG(0x53, D_800A29A0);
        a[0] = 0x6A;
        a[0x3F] = 0x65;
        break;
    case 1:
        func_80074590(0x14, 0, 0);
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
        func_80074590(0x90, 0, 0);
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
/* func_8009A5B0(p++, " ") in the original: the string is D_8010A4CC in the rodata */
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
    func_8009A5B0((char *)W_d1fb(a, 0xC), D_800A29AC);
    H(a, 0x18) = 0x56;
    ((char *)W_d1fb(a, 0xC))[2] = 0x20;
    o = CrdNum((char *)W_d1fb(a, 0xC) + 3, W_d1fb(e, 0x38), 0);
    *o++ = 0xA;
    func_8009A5B0(o, D_800A29B0);
    CrdNum(o + 0x11, U(e, 0x30), 3);
    CrdNum(o + 0x15, U(e, 0x32), 3);
    H(a, 0x1A) = -1;
    *(char *)W_d1fb(a, 0x10) = 0;
}

#define H(p, o) (*(s16 *)((u8 *)(p) + (o)))
#define H(p, o) (*(s16 *)((u8 *)(p) + (o)))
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
            func_8009A5B0(s->xC, D_800A2914);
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
    } else if (D_800E7E68 & 0x6000) {
        func_80074590(0x11, 0, 0);
        a[1] = 0;
        a[0] = a[3];
    }
}

#define H(p, o) (*(s16 *)((u8 *)(p) + (o)))
#define H(p, o) (*(s16 *)((u8 *)(p) + (o)))
extern s32 D_800A2914;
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
            func_8009A5B0(s->xC, D_800A2914);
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
            func_8009A5B0(s->xC, msg);       \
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
    *(s16 *)(D_1F800138_5432 + 0x50) = 1;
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
            if (D_800E7E68 & 0x4000) {
                func_8001CBA8(a, 0);
                func_8001CBA8(a, 1);
                H(D_1F800138_p, 0x50) = 3;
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

void f_UpdateWaterPigBagPickupActor(u8 *a)
{
    u8 *e;
    u8 *g;

    switch (a[4]) {
    case 0:
        if (func_80051B70(a, 0xC, 0x41) != 0) {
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
        func_800517F8(a);
        a[4]++;
        break;
    case 1:
        func_8007778C(a);
        func_800517F8(a);
        break;
    case 2:
        a[1] = 1;
        func_80077E7C(a);
        func_800517F8(a);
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
            func_80042354(1, 1);
            e = D_800E7E80;
            g = (u8 *)&D_800BF870;
            *(s16 *)(e + 0x2E) = 0x3F01;
            *(s16 *)(e + 0x36) = 0x1E3F;
            g[0x1D4] |= 2;
            func_8004D4C4(0x1B, 1);
            func_8004B0D8(a);
            func_80040B48(0x30);
            a[4] = 3;
            break;
        }
        break;
    case 3:
        func_8007A624(a);
        break;
    }
}

// ASM by design: hand-written GTE routine (no stack frame, trapping add / addi / sub, `or rd, $zero, rs` moves: never emitted by gcc 2.8.1).
INCLUDE_ASM("asm/a08/nonmatchings/a08", func_80140FBC);

// ASM by design: hand-written GTE routine (no stack frame, trapping add / addi / sub, `or rd, $zero, rs` moves: never emitted by gcc 2.8.1).
INCLUDE_ASM("asm/a08/nonmatchings/a08", f_UpdateWaterTempleRaftNpcActor);
