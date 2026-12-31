#include "common.h"
#include "game.h"
#include "m2c.h"
#include "gte.h"
#include "psyq/gtemac.h"

extern u8 g_ScriptedInteractionMode;
extern u16 g_ContactAngle_u16;
extern s16 D_1F80018E;
extern u8 *D_1F800184;
extern u16 D_1F80008C;
extern u8 D_800BF840;

void func_8010A660(u8 *a, u8 *b)
{
    s16 ang;

    if (*(u16 *)(a + 0x17E) & 0x200) {
        return;
    }
    if (f_TestActorCylinderOverlapWithRadius(a, b, *(s16 *)(b + 0x80) * 2) == 0) {
        return;
    }
    b[0x2B] = 1;
    if (D_1F80008C <= *(s16 *)(a + 0x80) + *(s16 *)(b + 0x80) + 0x5A) {
        b[0x2B] = 2;
        ang = g_ContactAngle_u16 & 0xFFF;
        if ((*(s16 *)(a + 0x17E) & 0x8000) && g_ScriptedInteractionMode == 0 && !(b[0] & 2)) {
            if (abs((s16)((ang - *(u16 *)(a + 0x56)) << 4)) < 0x2001) {
                D_1F80018E = 0x4000;
                D_1F800184 = b;
                D_800BF840 = 0x4C;
            }
        }
        if (*(s16 *)(a + 0x80) + *(s16 *)(b + 0x80) >= D_1F80008C) {
            s32 s;
            s32 c;

            ang += 0x800;
            s = (rcos(ang) * (*(s16 *)(a + 0x80) + *(s16 *)(b + 0x80))) >> 12;
            c = rsin(ang) * (*(s16 *)(a + 0x80) + *(s16 *)(b + 0x80));
            *(s16 *)(a + 0x2E) = *(u16 *)(b + 0x2E) + s;
            *(s16 *)(a + 0x36) = *(u16 *)(b + 0x36) - (c >> 12);
        }
    }
}

extern u8 g_SceneState[];
extern u8 g_TimeStopped;
extern u8 g_GameplayPhase;
extern void f_ResetTombaControlState();
void func_8010A7FC(u8 *a)
{
    u8 *g = g_SceneState;

    if (g[0xE] != 0) {
        if (g[0xF] == 0xC) {
            if (*(s16 *)(a + 0x36) >= 0x4269) {
                *(s16 *)(a + 0x36) = 0x4268;
            }
            if (*(s16 *)(a + 0x6A) == 0x200D) {
                f_ResetTombaControlState();
                g_GameplayPhase = 1;
                g_ScriptedInteractionMode = 2;
                g[7] = 2;
                g[0x31] = 1;
                *(s16 *)(g + 0x32) = 0x800;
            }
        }
    } else if (g_TimeStopped == 0 && *(s16 *)(a + 0x6A) == 0x2000 && *(s16 *)(a + 0x2E) < 0x10FB) {
        g_GameplayPhase = 1;
        g_ScriptedInteractionMode = 2;
        g[7] = 2;
        g[0x31] = 1;
        *(s16 *)(g + 0x32) = 0x610;
    }
}

void func_8010A8F0(u8 *a, u8 *b) {
    s32 t;
    if (b[0x5E] == 0) {
        if ((u16)(U16_AT(a, 0x84) + (U16_AT(a, 0x32) - U16_AT(b, 0x32) + 200)) > S16_AT(a, 0x86) + 400) {
            return;
        }
        t = (U16_AT(a, 0x2E) - U16_AT(b, 0x2E)) + (U16_AT(b, 0x80) + U16_AT(a, 0x80));
        if ((u16)t > S16_AT(b, 0x82) + S16_AT(a, 0x82)) {
            return;
        }
        { s16 k = 50;
        if (S16_AT(b, 0x36) + k + S16_AT(a, 0x80) < S16_AT(a, 0x36)) {
            return;
        }
        S16_AT(a, 0x36) = S16_AT(a, 0x80) + (S16_AT(b, 0x36) + k); }
    } else {
        s16 k = 50;
        s16 m = 20;
        s16 z = 0;
        s32 u;
        u16 w;
        u16 y;
        s32 q;
        u = U16_AT(a, 0x2E) - U16_AT(b, 0x2E) + k;
        t = U16_AT(b, 0x80) + u;
        if ((u16)t > S16_AT(b, 0x82) + 100) {
            return;
        }
        q = U16_AT(b, 0x84) + (U16_AT(a, 0x36) - U16_AT(b, 0x36) + k);
        if ((u16)q > S16_AT(b, 0x86) + 100) {
            return;
        }
        w = U16_AT(a, 0x84);
        q = w + (U16_AT(a, 0x32) - U16_AT(b, 0x32));
        if ((u16)q > S16_AT(a, 0x86) + 0x80) {
            return;
        }
        if (S16_AT(a, 0x2E) > S16_AT(b, 0x2E) - m + S16_AT(b, 0x80)) {
            S16_AT(a, 0x2E) = S16_AT(b, 0x80) + (S16_AT(b, 0x2E) - m);
        } else if (S16_AT(a, 0x2E) < S16_AT(b, 0x2E) + m - S16_AT(b, 0x80)) {
            S16_AT(a, 0x2E) = S16_AT(b, 0x2E) + m - S16_AT(b, 0x80);
        }
        S16_AT(a, 0x32) = S16_AT(b, 0x32) - S16_AT(a, 0x84);
        f_ApplyTombaSupportedContactState(a);
    }
}

extern u8 D_800BF81E;
void func_8010AAA8(u8 *a, u8 *b) {
    s16 dx;
    s16 dz;
    u8 k;

    if (a[3] != 0 && a[0] == 5) {
        k = a[0xBF];
        if (k == 1 && !(b[0xBF] & 1)) {
            dx = U16_AT(a, 0x2E) - U16_AT(b, 0x2E);
            dz = U16_AT(a, 0x36) - U16_AT(b, 0x36);
            if ((SquareRoot0(dx * dx + dz * dz) & 0xFFFF) <= S16_AT(a, 0x80) + 0x50) {
                if ((u16)(U16_AT(a, 0x32) - U16_AT(b, 0x32) + (U16_AT(b, 0x86) - (U16_AT(b, 0x84) - 0x32))) <= S16_AT(b, 0x86) + 0x64) {
                    U16_AT(b, 0x32) = U16_AT(a, 0x32) - (U16_AT(b, 0x86) - U16_AT(b, 0x84)) - 0x32;
                    b[0x5F] = k;
                    a[0xBF] = 2;
                    f_BeginScriptedInteractionAudio(1, 3);
                    D_800BF81E = 0;
                }
            }
        }
    }
}

extern s16 g_ScriptedButtonsPressed_s16;
extern s16 g_ScriptedButtonsHeld_s16;
extern u8 g_EventUnmovingBlessedPriest;
static inline s32 chk(u8 *a) {
    u16 t;
    if (a[0x174] != 0) {
        return 1;
    }
    t = U16_AT(a, 0x17E) & 0x200;
    return t != 0;
}
void func_8010ABE4(u8 *a, u8 *b) {
    s16 k; s32 k2;
    s32 v;
    if (*(u8 *)0x1F800137 != 0) {
        return;
    }
    k = 50;
    if (a[0xD] & 0x10) {
        k = 90;
    }
    k2 = k * 2;
    if ((u16)((U16_AT(a, 0x2E) - U16_AT(b, 0x2E)) + (k + U16_AT(b, 0x80))) > S16_AT(b, 0x82) + k2) {
        return;
    }
    if ((u16)((U16_AT(a, 0x36) - U16_AT(b, 0x36)) + (U16_AT(b, 0x84) + k)) > S16_AT(b, 0x86) + k2) {
        return;
    }
    if ((u16)(U16_AT(a, 0x84) + (U16_AT(a, 0x32) - U16_AT(b, 0x32) + 200)) > S16_AT(a, 0x86) + 400) {
        return;
    }
    if (S16_AT(a, 0x2E) < S16_AT(b, 0x2E) + 100) {
        f_ApplyTombaSupportedContactState(a);
        if (g_EventUnmovingBlessedPriest == 0xFF) {
            if (a[4] != 4) {
                if (chk(a)) {
                    g_ScriptedInteractionMode = 2;
                    a[4] = 4;
                    a[5] = 0x29;
                    a[6] = 0;
                    a[7] = 0;
                    g_ScriptedButtonsPressed_s16 = 0;
                    g_ScriptedButtonsHeld_s16 = 0;
                }
            }
            if (S16_AT(a, 0x2E) < 0x22C4) {
                a[0x29] = 3;
            } else {
                a[0x29] = 2;
            }
        } else {
            a[0x29] = 2;
        }
        if (S16_AT(a, 0x36) > S16_AT(b, 0x36) + S16_AT(b, 0x84)) {
            S16_AT(a, 0x36) = S16_AT(b, 0x36) + S16_AT(b, 0x84);
        } else if (S16_AT(a, 0x36) < S16_AT(b, 0x36) - S16_AT(b, 0x84)) {
            S16_AT(a, 0x36) = S16_AT(b, 0x36) - S16_AT(b, 0x84);
        }
        if (S16_AT(a, 0x2E) < S16_AT(b, 0x2E) - S16_AT(b, 0x80)) {
            S16_AT(a, 0x2E) = S16_AT(b, 0x2E) - S16_AT(b, 0x80);
        }
    } else {
        f_ApplyTombaSupportedContactState(a);
        a[0x29] = 2;
    }
    if (S16_AT(a, 0x17E) & 0x8000) {
        S16_AT(a, 0x32) = -0xA46;
    } else {
        S16_AT(a, 0x32) = -0xA8C;
    }
}

extern s32 g_ContactAngle_s32;
s32 func_8010AE18(u8 *a, u8 *b) {
    s16 dx;
    s16 dz;
    s16 rx;
    s16 sx;
    s16 sz;
    s16 rz;
    s16 z;
    s16 x;
    u16 k;
    s16 j;
    k = U16_AT(a, 0x80);
    j = S16_AT(a, 0x82);
    dx = U16_AT(a, 0x2E) - U16_AT(b, 0x2E);
    sx = U16_AT(b, 0x80) + k;
    rx = sx;
    if ((u16)(dx + sx) > S16_AT(b, 0x82) + j) {
        return 0;
    }
    dz = U16_AT(a, 0x36) - U16_AT(b, 0x36);
    sz = U16_AT(b, 0x84) + k;
    rz = sz;
    if ((u16)(dz + sz) > S16_AT(b, 0x86) + j) {
        return 0;
    }
    if ((u16)(U16_AT(a, 0x84) + (U16_AT(a, 0x32) - U16_AT(b, 0x32) + 200)) > S16_AT(a, 0x86) + 400) {
        return 0;
    }
    z = dz;
    x = dx;
    g_ContactAngle_s32 = ratan2(-z, x) & 0xFFF;
    if (x < 0) {
        dx = -dx;
        rx = -sx;
    }
    if (z < 0) {
        dz = -dz;
        rz = -sz;
    }
    if (sx - dx < sz - dz) {
        S16_AT(a, 0x2E) = U16_AT(b, 0x2E) + rx;
        if (rx < 0) {
            return 3;
        }
        return 1;
    }
    S16_AT(a, 0x36) = U16_AT(b, 0x36) + rz;
    if (rz < 0) {
        return 2;
    }
    return 4;
}

extern s16 D_1F80026C;
extern s16 D_1F800270;
void func_8010AFFC(u8 *a, u8 *b) {
    u8 *g;
    s16 dx;
    s16 dz;
    s16 ang;
    func_8010AE18(a, b);
    g = (u8 *)&g_GameState;
    if (g[3] != 0) {
        return;
    }
    if (a[0x174] & 7) {
        return;
    }
    dx = U16_AT(b, 0x2E) - U16_AT(a, 0x2E);
    dz = U16_AT(b, 0x36) - (U16_AT(a, 0x36) - 300);
    if ((SquareRoot0(dx * dx + dz * dz) & 0xFFFF) > S16_AT(a, 0x80) + 200) {
        return;
    }
    if ((u16)(U16_AT(a, 0x32) - U16_AT(b, 0x32) + (U16_AT(a, 0x84) + U16_AT(b, 0x84))) > S16_AT(a, 0x86) + S16_AT(b, 0x86)) {
        return;
    }
    g_ContactAngle_s32 = ratan2(-dz, dx);
    ang = *(u16 *)&g_ContactAngle_s32 & 0xFFF;
    if (D_1F80018E == 0 && g_ScriptedInteractionMode == 0 && !(b[0] & 2) && g[0x24A] != 0) {
        if (abs((s16)((ang - U16_AT(a, 0x56)) << 4)) < 0x4001) {
            if (a[5] == 0x1F && b != *(u8 **)(a + 0x10)) {
                return;
            }
            D_1F80018E = 0x1500;
            D_1F800184 = b;
            D_1F80026C = 0;
            D_1F800270 = -400;
            D_800BF840 = 0x4E;
        }
    }
}

typedef struct { u8 p[6]; u8 f6; u8 q[0x73]; s16 f7A; s16 f7C; s16 f7E; } TS1e0;
extern TS1e0 g_Tomba_TS1e0;
void func_8010B1E0(u8 *a, u8 *b) {
    s16 ex;
    s16 ez;
    s16 dx;
    s16 dz;
    s16 sx;
    s16 sz;
    s16 rx;
    s16 rz;
    s16 ox;
    s16 oz;
    u16 k;
    s16 j;
    if (g_ScriptedInteractionMode != 0) {
        return;
    }
    if ((u16)(U16_AT(a, 0x84) + (U16_AT(a, 0x32) - U16_AT(b, 0x32) + 200)) > S16_AT(a, 0x86) + 400) {
        return;
    }
    k = U16_AT(a, 0x80);
    j = S16_AT(a, 0x82);
    ex = U16_AT(a, 0x2E) - U16_AT(b, 0x2E);
    dx = ex;
    sx = U16_AT(b, 0x80) + k;
    rx = sx;
    if ((u16)(ex + sx) > S16_AT(b, 0x82) + j) {
        return;
    }
    ez = U16_AT(a, 0x36) - U16_AT(b, 0x36);
    dz = ez;
    sz = U16_AT(b, 0x84) + k;
    rz = sz;
    if ((u16)(ez + sz) > S16_AT(b, 0x86) + j) {
        return;
    }
    ox = sx;
    if (ex < 0) {
        dx = -ex;
        rx = -sx;
    }
    oz = sz;
    if (ez < 0) {
        dz = -ez;
        rz = -sz;
    }
    if (a[3] == 0 && sz >= 250 && rz < 0) {
        u8 *g;
        if (a[0xBF] == 0) {
            return;
        }
        *(u8 **)(a + 0x10) = b;
        g_ScriptedInteractionMode = 2;
        g = (u8 *)&g_Tomba_TS1e0;
        S16_AT(g, 0x7A) = U16_AT(b, 0x2E);
        S16_AT(g, 0x7E) = U16_AT(b, 0x36) - 250;
        g[6] = 1;
        return;
    }
    g_ContactAngle_s32 = ratan2(-dz, dx) & 0xFFF;
    if (ox - dx < oz - dz) {
        S16_AT(a, 0x2E) = U16_AT(b, 0x2E) + rx;
    } else {
        S16_AT(a, 0x36) = U16_AT(b, 0x36) + rz;
    }
}

void func_8010B3F8(u8 *a, u8 *b) {
    s32 t;
    s32 r;
    s16 n = 200;
    if (b[0x5E] == 0) {
        t = U16_AT(a, 0x32) - U16_AT(b, 0x32) + n;
        if ((u16)(t + (U16_AT(a, 0x86) - U16_AT(a, 0x84))) > S16_AT(a, 0x86) + 400) {
            return;
        }
        t = (U16_AT(a, 0x2E) - U16_AT(b, 0x2E)) + (U16_AT(b, 0x80) + U16_AT(a, 0x80));
        if ((u16)t > S16_AT(b, 0x82) + S16_AT(a, 0x82)) {
            return;
        }
        { s16 k = 50;
        if (S16_AT(b, 0x36) + k + S16_AT(a, 0x80) < S16_AT(a, 0x36)) {
            return;
        }
        S16_AT(a, 0x36) = S16_AT(a, 0x80) + (S16_AT(b, 0x36) + k); }
    } else {
        s16 m = 20;
        s32 u;
        s32 q;
        u16 k;
        s16 j;
        k = U16_AT(a, 0x80);
        j = S16_AT(a, 0x82);
        u = U16_AT(a, 0x2E) - U16_AT(b, 0x2E);
        t = u + (U16_AT(b, 0x80) + k);
        if ((u16)t > S16_AT(b, 0x82) + j) {
            return;
        }
        q = (U16_AT(a, 0x36) - U16_AT(b, 0x36)) + (U16_AT(b, 0x84) + k);
        if ((u16)q > S16_AT(b, 0x86) + j) {
            return;
        }
        q = (U16_AT(a, 0x32) - U16_AT(b, 0x32)) + (U16_AT(a, 0x86) - U16_AT(a, 0x84));
        if ((u16)q > S16_AT(a, 0x86) + 0x80) {
            return;
        }
        if (S16_AT(a, 0x2E) > S16_AT(b, 0x2E) - m + S16_AT(b, 0x80)) {
            S16_AT(a, 0x2E) = S16_AT(b, 0x80) + (S16_AT(b, 0x2E) - m);
        } else if (S16_AT(a, 0x2E) < S16_AT(b, 0x2E) + m - S16_AT(b, 0x80)) {
            S16_AT(a, 0x2E) = S16_AT(b, 0x2E) + m - S16_AT(b, 0x80);
        }
        S16_AT(a, 0x32) = S16_AT(b, 0x32) - (S16_AT(a, 0x86) - S16_AT(a, 0x84));
    }
}

extern u8 **g_ActorListAPrevious;
extern u8 g_ActorListAPreviousCount;
extern u8 g_ActorLoopCount_u8;
s32 func_8010B5BC(u8 *a)
{
    u8 **list = g_ActorListAPrevious;
    u8 *b;

    for (g_ActorLoopCount_u8 = g_ActorListAPreviousCount; g_ActorLoopCount_u8 != 0;) {
        b = *list++;
        g_ActorLoopCount_u8--;
        if (b[0xC] == 9 && (b[0] & 1) && f_TestActorCylinderOverlap(a, b) != 0) {
            s32 temp_s0 = (s32) (rcos(g_ContactAngle_s32) * (S16_AT(a, 0x80) + S16_AT(b, 0x80))) >> 0xC;
            s32 temp_lo = rsin(g_ContactAngle_s32) * (S16_AT(a, 0x80) + S16_AT(b, 0x80));
            S16_AT(a, 0x2E) = (s16) (U16_AT(b, 0x2E) + temp_s0);
            S16_AT(a, 0x36) = (s16) (U16_AT(b, 0x36) - (temp_lo >> 0xC));
            return 1;
        }
    }
    return 0;
}

extern s16 D_1F800272;
extern s16 D_1F800276;
void func_8010B6F4(u8 *a, u8 *b) {
    s16 dx;
    s16 dz;
    s16 ang;
    if (U16_AT(a, 0x17E) & 0x200) {
        return;
    }
    if (b[0xBF] == 0) {
        dx = U16_AT(a, 0x2E) - U16_AT(b, 0x2E);
        dz = U16_AT(a, 0x36) - U16_AT(b, 0x36);
        if ((SquareRoot0(dx * dx + dz * dz) & 0xFFFF) <= S16_AT(a, 0x80) + S16_AT(b, 0x80)
            && (u16)(U16_AT(a, 0x32) - U16_AT(b, 0x32) + (U16_AT(a, 0x84) + U16_AT(b, 0x84))) <= S16_AT(a, 0x86) + S16_AT(b, 0x86)
            && !(S16_AT(a, 0x17E) & 0x8000)) {
            ang = (ratan2(-dz, dx) + 0x800) & 0xFFF;
            if (D_1F80018E == 0 && g_ScriptedInteractionMode == 0 && b[0] == 1) {
                if (abs((s16)((ang - U16_AT(a, 0x56)) << 4)) < 0x3001) {
                    if (!(a[5] == 0x1F && b != *(u8 **)(a + 0x10))) {
                        D_1F80018E = 0x1000;
                        D_1F800184 = b;
                        D_1F800272 = 0;
                        D_1F800276 = 0;
                        D_800BF840 = 0x49;
                    }
                }
            }
        }
    }
    if (f_TestActorCylinderOverlapWithRadius(a, b, S16_AT(b, 0x80)) != 0) {
        s32 s;
        s32 c;
        s = (rcos(g_ContactAngle_s32 + 0x800) * (S16_AT(a, 0x80) + S16_AT(b, 0x80))) >> 12;
        c = rsin(g_ContactAngle_s32 + 0x800) * (S16_AT(a, 0x80) + S16_AT(b, 0x80));
        S16_AT(a, 0x2E) = U16_AT(b, 0x2E) + s;
        S16_AT(a, 0x36) = U16_AT(b, 0x36) - (c >> 12);
    }
}

extern s16 D_1F80018C;
void func_8010B944(u8 *a, u8 *b)
{
    s32 *ang;
    s32 d;

    if (f_TestActorCylinderOverlapWithRadius(a, b, *(s16 *)(b + 0x80)) == 0) {
        return;
    }
    ang = &g_ContactAngle_s32;
    {
        s32 temp_s0 = (s32) (rcos(*ang + 0x800) * (S16_AT(a, 0x80) + S16_AT(b, 0x80))) >> 0xC;
        s32 temp_lo = rsin(*ang + 0x800) * (S16_AT(a, 0x80) + S16_AT(b, 0x80));
        S16_AT(a, 0x2E) = (s16) (U16_AT(b, 0x2E) + temp_s0);
        S16_AT(a, 0x36) = (s16) (U16_AT(b, 0x36) - (temp_lo >> 0xC));
    }
    if (b[2] == 0xF && g_TimeStopped != 0) {
        return;
    }
    if (g_ScriptedInteractionMode != 0) {
        return;
    }
    {
        u16 w = *(u16 *)(a + 0x56);
        s32 v = *(u16 *)ang & 0xFFF;

        D_1F80018C = v;
        d = abs((s16)((v - w) << 4));
    }
    if (d < 0x4001 && (a[5] != 0x1F || b == *(u8 **)(a + 0x10))) {
        if (b[2] == 0xE) {
            D_1F80018E = 0x4400;
        } else {
            D_1F80018E = 0x4800;
        }
        D_1F800184 = b;
        b[0x2B] = 1;
        if (a[0x61] != 0x80) {
            D_800BF840 = 0x4D;
        }
    }
}

void func_8010BAD0(u8 *a, u8 *b)
{
    s16 ang;

    if (*(u16 *)(a + 0x17E) & 0x200) {
        return;
    }
    if (f_TestActorCylinderOverlapWithRadius(a, b, *(s16 *)(b + 0x80) + 0x96) == 0) {
        return;
    }
    ang = *(u16 *)&g_ContactAngle_s32 & 0xFFF;
    if (!(*(s16 *)(a + 0x17E) & 0x8000) && D_1F80018E == 0 && g_ScriptedInteractionMode == 0 && !(b[0] & 2)) {
        if (abs((s16)((ang - *(u16 *)(a + 0x56)) << 4)) < 0x2001 && (a[5] != 0x1F || b == *(u8 **)(a + 0x10))) {
            D_1F80018E = 0x1400;
            D_1F800184 = b;
            D_800BF840 = 0x4B;
        }
    }
    if (b[0] & 2) {
        if (D_1F80008C <= *(s16 *)(b + 0x80)) {
            b[0x29] = 1;
        }
    } else if (*(s16 *)(a + 0x80) + *(s16 *)(b + 0x80) >= D_1F80008C) {
        s32 temp_s0;
        s32 temp_lo;

        ang += 0x800;
        temp_s0 = (s32) (rcos(ang) * (S16_AT(a, 0x80) + S16_AT(b, 0x80))) >> 0xC;
        temp_lo = rsin(ang) * (S16_AT(a, 0x80) + S16_AT(b, 0x80));
        S16_AT(a, 0x2E) = (s16) (U16_AT(b, 0x2E) + temp_s0);
        S16_AT(a, 0x36) = (s16) (U16_AT(b, 0x36) - (temp_lo >> 0xC));
    }
}

void func_8010BC9C(u8 *a, u8 *b)
{
    s16 ang;

    if (f_TestActorCylinderOverlapWithRadius(a, b, *(s16 *)(b + 0x80) + 0xC8) == 0) {
        return;
    }
    ang = *(u16 *)&g_ContactAngle_s32 & 0xFFF;
    if ((*(u16 *)(a + 0x17E) & 0x7C00) && g_SceneState[1] == 0 && g_ScriptedInteractionMode == 0 && !(b[0] & 2)) {
        if (abs((s16)((ang - *(u16 *)(a + 0x56)) << 4)) < 0x4001) {
            D_1F80018E = 0x1800;
            D_1F800184 = b;
            g_SceneState[0x38] = 0x4B;
        }
    }
    if (*(s16 *)(a + 0x80) + *(s16 *)(b + 0x80) >= D_1F80008C) {
        s32 temp_s0;
        s32 temp_lo;

        ang += 0x800;
        temp_s0 = (s32) (rcos(ang) * (S16_AT(a, 0x80) + S16_AT(b, 0x80))) >> 0xC;
        temp_lo = rsin(ang) * (S16_AT(a, 0x80) + S16_AT(b, 0x80));
        S16_AT(a, 0x2E) = (s16) (U16_AT(b, 0x2E) + temp_s0);
        S16_AT(a, 0x36) = (s16) (U16_AT(b, 0x36) - (temp_lo >> 0xC));
    }
}

void func_8010BE08(u8 *a, u8 *b) {
    s16 d;
    s32 ang;

    if (g_TimeStopped != 0) {
        return;
    }
    if (S16_AT(a, 0x17E) & 0x8200) {
        return;
    }
    if (f_TestActorCylinderOverlapWithRadius(a, b, S16_AT(b, 0x80) + 0xC8) == 0) {
        return;
    }
    ang = g_ContactAngle_u16 & 0xFFF;
    if (D_1F80018E == 0 && g_ScriptedInteractionMode == 0 && !(b[0] & 2) && a[5] != 2) {
        d = (ang - U16_AT(a, 0x56)) << 4;
        if (abs(d) <= 0x2000 && (a[5] != 0x1F || b == PTR_AT(a, 0x10))) {
            D_1F80018E = 0x1200;
            D_1F800184 = b;
            D_800BF840 = 0x4B;
        }
    }
}

void func_8010BF14(u8 *a, u8 *b)
{
    s16 ang;

    if (f_TestActorCylinderOverlapWithRadius(a, b, *(s16 *)(b + 0x80) + 0xC8) == 0) {
        return;
    }
    ang = g_ContactAngle_u16 & 0xFFF;
    if (!(*(s16 *)(a + 0x17E) & 0x8200) && D_1F80018E == 0 && g_ScriptedInteractionMode == 0 && !(b[0] & 2) && g_TimeStopped == 0 && a[5] != 2) {
        if (abs((s16)((ang - *(u16 *)(a + 0x56)) << 4)) < 0x2001 && (a[5] != 0x1F || b == *(u8 **)(a + 0x10))) {
            D_1F80018E = 0x1200;
            D_1F800184 = b;
            D_800BF840 = 0x4B;
        }
    }
    if (*(s16 *)(a + 0x80) + *(s16 *)(b + 0x80) >= D_1F80008C) {
        s32 s;
        s32 c;

        ang += 0x800;
        s = (rcos(ang) * (*(s16 *)(a + 0x80) + *(s16 *)(b + 0x80))) >> 12;
        c = rsin(ang) * (*(s16 *)(a + 0x80) + *(s16 *)(b + 0x80));
        *(s16 *)(a + 0x2E) = *(u16 *)(b + 0x2E) + s;
        *(s16 *)(a + 0x36) = *(u16 *)(b + 0x36) - (c >> 12);
    }
}

void func_8010C0B8(u8 *a, u8 *b)
{
    s16 dx = *(s16 *)(a + 0x2E) - *(s16 *)(b + 0x2E);
    s16 dz = *(s16 *)(a + 0x36) - *(s16 *)(b + 0x36);

    if ((u16)SquareRoot0(dx * dx + dz * dz) <= *(s16 *)(a + 0x80) + *(s16 *)(b + 0x80)) {
        s32 ang = ratan2(-dz, dx) & 0xFFF;
        s32 temp_s0 = (s32) (rcos(ang) * (S16_AT(a, 0x80) + S16_AT(b, 0x80))) >> 0xC;
        s32 temp_lo = rsin(ang) * (S16_AT(a, 0x80) + S16_AT(b, 0x80));
        S16_AT(a, 0x2E) = (s16) (U16_AT(b, 0x2E) + temp_s0);
        S16_AT(a, 0x36) = (s16) (U16_AT(b, 0x36) - (temp_lo >> 0xC));
    }
}

void func_8010C1C8(u8 *a, u8 *b)
{
    s16 ang;
    s32 d;
    s32 t;
    s32 k;

    if (b[2] == 0xB) {
        func_8010A660(a, b);
        return;
    }
    if (*(s16 *)(a + 0x17E) & 0x8200) {
        if (f_TestActorCylinderOverlapWithRadius(a, b, *(s16 *)(b + 0x80)) == 0) {
            return;
        }
        ang = g_ContactAngle_u16 & 0xFFF;
        goto push;
    }
    if (f_TestActorCylinderOverlapWithRadius(a, b, *(s16 *)(b + 0x80) * 2) == 0) {
        return;
    }
    b[0x2B] = 1;
    if (D_1F80008C <= *(s16 *)(a + 0x80) + *(s16 *)(b + 0x80) + 0x5A) {
        b[0x2B] = 2;
        ang = g_ContactAngle_u16 & 0xFFF;
                if (g_ScriptedInteractionMode == 0 && !(b[0] & 2)) {
            k = 0x4C;
            if (b[2] == k) {
                t = *(u16 *)(a + 0x56) & 0xFFF;
                *(u16 *)(a + 0x56) = t;
                if ((u32)(t - 0x600) > 0x400) {
                    goto push;
                }
                d = ang - t;
            } else {
                d = ang - *(u16 *)(a + 0x56);
            }
            if (abs((s16)(d << 4)) < 0x2001) {
                D_1F80018E = 0x4000;
                D_1F800184 = b;
                D_800BF840 = k;
            }
        }
    push:
        if (*(s16 *)(a + 0x80) + *(s16 *)(b + 0x80) >= D_1F80008C) {
            s32 s;
            s32 c;

            ang += 0x800;
            s = (rcos(ang) * (*(s16 *)(a + 0x80) + *(s16 *)(b + 0x80))) >> 12;
            c = rsin(ang) * (*(s16 *)(a + 0x80) + *(s16 *)(b + 0x80));
            *(s16 *)(a + 0x2E) = *(u16 *)(b + 0x2E) + s;
            *(s16 *)(a + 0x36) = *(u16 *)(b + 0x36) - (c >> 12);
        }
    }
}

extern u8 g_Tomba[];
extern u8 *D_1F800080_u8Ptr;
extern u8 **g_ActorListBPrevious;
extern u8 g_ActorListBPreviousCount;
u8 *func_8010C3C4(void) {
    u8 **pp;
    u8 **qq;
    u8 *p;
    u8 *e = g_Tomba;
    pp = g_ActorListAPrevious;
    D_1F800080_u8Ptr = 0;
    for (g_ActorLoopCount_u8 = g_ActorListAPreviousCount; g_ActorLoopCount_u8 != 0;) {
        p = *pp++;
        g_ActorLoopCount_u8--;
        if ((p[0] & 1) && p[0xC] == 9) {
            if (p[2] == 0x17) {
                if (f_TestActorCylinderOverlapWithRadius(e, p, *(s16 *)(p + 0x80) * 2) != 0) {
                    g_ActorLoopCount_u8 = 0;
                    D_1F800080_u8Ptr = p;
                    p[0x2B] = 2;
                }
            } else if (p[2] == 0xCD) {
                if (f_TestActorCylinderOverlapWithRadius(e, p, *(s16 *)(p + 0x80) * 2) != 0) {
                    g_ActorLoopCount_u8 = 0;
                    D_1F800080_u8Ptr = p;
                    p[0x2B] = 2;
                }
            }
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
            if ((p[0] & 1) && p[2] == 0x32 &&
                f_TestActorCylinderOverlapWithRadius(e, p, *(s16 *)(p + 0x80) * 2) != 0) {
                D_1F800080_u8Ptr = p;
                g_ActorLoopCount_u8 = 0;
                p[0x2B] = 2;
            }
        }
    }
    return D_1F800080_u8Ptr;
}

extern u8 **g_ActorListA;
extern u8 g_ActorListACount;
/* Walks Circus dynamic/support actor lists and dispatches contact handling for the supplied actor. */
void f_DispatchCircusMovingActorContacts(u8 *a)
{
    u8 **l = g_ActorListA;
    u8 *b;

    g_ActorLoopCount_u8 = g_ActorListACount;
    while (g_ActorLoopCount_u8 != 0) {
        b = *l;
        g_ActorLoopCount_u8--;
        l++;
        if (b[0] & 1) {
            if (b[0xC] == 9) {
                func_8010C1C8(a, b);
            } else if (b[2] != 8) {
                if (b[2] == 0x54 && f_TestActorCylinderOverlap(a, b) != 0) {
                s32 temp_s0 = (s32) (rcos(g_ContactAngle_s32) * (S16_AT(a, 0x80) + S16_AT(b, 0x80))) >> 0xC;
                s32 temp_lo = rsin(g_ContactAngle_s32) * (S16_AT(a, 0x80) + S16_AT(b, 0x80));
                S16_AT(a, 0x2E) = (s16) (U16_AT(b, 0x2E) + temp_s0);
                S16_AT(a, 0x36) = (s16) (U16_AT(b, 0x36) - (temp_lo >> 0xC));
                }
            } else {
                func_8010BAD0(a, b);
            }
        }
    }
}

extern u8 **g_ActorListB;
extern u8 g_ActorListBCount;
/* Dispatches Circus contact behavior according to the active actor class/type. */
void f_DispatchCircusActorContacts(u8 *a)
{
    u8 **l = g_ActorListB;
    u8 *b;

    g_ActorLoopCount_u8 = g_ActorListBCount;
    while (g_ActorLoopCount_u8 != 0) {
        b = *l;
        g_ActorLoopCount_u8--;
        l++;
        if (b[0] & 1) {
            switch (b[2]) {
            case 14:
            case 15:
                func_8010B944(a, b);
                break;
            case 12:
                f_ResolveTombaPlaneTransitionActorContact(a, b);
                break;
            case 23:
                func_8010C0B8(a, b);
                break;
            case 18:
                f_ResolveTombaType12ActorContact(a, b);
                break;
            case 24:
                f_TestAndMarkTombaActorCylinderOverlap(a, b);
                break;
            case 31:
                func_80023764(a, b);
                break;
            case 74:
                func_8010AFFC(a, b);
                break;
            case 54:
                func_8010BE08(a, b);
                break;
            case 9:
            case 36:
            case 50:
                func_8010BF14(a, b);
                break;
            case 76:
                func_8010A8F0(a, b);
                break;
            case 103:
                {
                    s16 dx = *(u16 *)(a + 0x2E) - *(u16 *)(b + 0x2E);
                    s16 dz = *(u16 *)(a + 0x36) - *(u16 *)(b + 0x36);
                    s32 d = SquareRoot0(dx * dx + dz * dz);

                    if ((u16)d <= *(s16 *)(a + 0x80) + 0xC8
                        && (u16)(*(u16 *)(a + 0x84) + (*(u16 *)(a + 0x32) - *(u16 *)(b + 0x32) + 0x140)) <= *(s16 *)(a + 0x86) + 0x140) {
                        b[0x29] = 1;
                        f_ResolveTombaRadialContactAndSide(a, b);
                    }
                    func_8010BC9C(a, b);
                }
                break;
            case 81:
                func_8010ABE4(a, b);
                break;
            }
        }
    }
}

extern s8 g_ActorLoopCount_s8Array[];
extern int rcos(int a);
extern int rsin(int a);
extern s8 D_800BF80D;
extern s8 g_ActorListC_s8Array[];
extern s8 g_ActorListCCount_s8Array[];
extern void (*D_8009D1D4[])(void);
extern void (*D_8009D22C[])(void);
extern void (*D_8009D314[])(u8 *);
extern void (*D_8009D52C[])(u8 *);
extern void (*D_800A4AF8[])(void);
extern void (*D_800A4B50[])(void);
extern void (*D_800A4AA0[])(u8 *);
extern s32 (*g_ScriptCommandCallbacks[])(u8 *);
/* Dispatches Circus contact cleanup or retirement according to actor class/type. */
void f_DispatchCircusActorContactCleanup(u8 *a)
{
    u8 **list;
    u8 *e;

    if (*(s16 *)(a + 0x16E) == 0 || D_800BF80D != 0 || (*(u16 *)(a + 0x17E) & 0x200)) {
        return;
    }
    list = *(u8 ***)g_ActorListC_s8Array;
    *(u8 *)g_ActorLoopCount_s8Array = *(u8 *)g_ActorListCCount_s8Array;
    while (*(u8 *)g_ActorLoopCount_s8Array != 0) {
        e = *list;
        *(u8 *)g_ActorLoopCount_s8Array = *(u8 *)g_ActorLoopCount_s8Array - 1;
        list++;
        if (e[0] == 1) {
            switch (e[2]) {
            case 0:
            case 1:
            case 2:
            case 3:
            case 4:
                f_RetireActorOnTombaContact(a, e);
                break;
            case 5:
                func_8010B6F4(a, e);
                break;
            }
        } else if (e[0] == 5 && e[2] == 5) {
            func_8010B6F4(a, e);
        }
    }
}

void func_8010CA60(u8 *a, u8 *b)
{
    s16 dx = *(u16 *)(a + 0x2E) - *(u16 *)(b + 0x2E);
    s16 dz = *(u16 *)(a + 0x36) - *(u16 *)(b + 0x36);
    s32 d = SquareRoot0(dx * dx + dz * dz);
    s32 ang;

    if ((u16)d > *(s16 *)(a + 0x80) + *(s16 *)(b + 0x80)) {
        return;
    }
    if ((u16)((*(u16 *)(a + 0x32) - *(u16 *)(b + 0x32)) + ((*(u16 *)(b + 0x84) + *(u16 *)(a + 0x86)) - *(u16 *)(a + 0x84))) > *(s16 *)(a + 0x86) + *(s16 *)(b + 0x86)) {
        return;
    }
    ang = ratan2(-dz, dx);
    g_ContactAngle_s32 = ang;
    {
        s32 temp_s0 = (s32) (rcos(ang) * (S16_AT(a, 0x80) + S16_AT(b, 0x80))) >> 0xC;
        s32 temp_lo = rsin(g_ContactAngle_s32) * (S16_AT(a, 0x80) + S16_AT(b, 0x80));
        S16_AT(a, 0x2E) = (s16) (U16_AT(b, 0x2E) + temp_s0);
        S16_AT(a, 0x36) = (s16) (U16_AT(b, 0x36) - (temp_lo >> 0xC));
    }
}

/* Checks Circus support and dynamic actor lists for support-contact behavior. */
void f_DispatchCircusSupportContacts(u8 *a)
{
    u8 **l = g_ActorListB;
    u8 *p;
    u8 **l2;

    g_ActorLoopCount_u8 = g_ActorListBCount;
    while (g_ActorLoopCount_u8 != 0) {
        p = *l;
        g_ActorLoopCount_u8--;
        l++;
        if (p[0] & 1) {
            switch (p[2]) {
            case 0xE ... 0xF:
            case 0x32:
                func_800241FC(a, p);
                break;
            case 0x4A:
                func_8010B1E0(a, p);
                break;
            case 0x4C:
                func_8010B3F8(a, p);
                break;
            }
        }
    }
    l2 = g_ActorListA;
    g_ActorLoopCount_u8 = g_ActorListACount;
    while (g_ActorLoopCount_u8 != 0) {
        p = *l2;
        g_ActorLoopCount_u8--;
        l2++;
        if (p[0] & 1) {
            if (p[0xC] == 9) {
                func_8010CA60(a, p);
            } else if (p[0xC] == 2) {
                if (p[2] == 0x53) {
                    func_8010AAA8(a, p);
                } else if (p[2] == 8) {
                    if (a[2] != 5) {
                        f_SnapActorOntoCylinderTop(a, p);
                    } else {
                        func_800241FC(a, p);
                    }
                } else if (p[2] == 0x54) {
                    func_800241FC(a, p);
                }
            }
        }
    }
}

extern u8 **g_ActorListC;
extern u8 g_ActorListCCount;
extern u8 g_ActorLoopCount2;
/* func_8010D004, inlined */
static inline void func_8010D004_inl(void) {
    u8 **list = g_ActorListC;
    u8 *a;

    for (g_ActorLoopCount2 = g_ActorListCCount; g_ActorLoopCount2 != 0;) {
        a = *list++;
        g_ActorLoopCount2--;
        if (!(a[0] & 2)) {
            switch (a[2]) {
            case 0:
            case 4:
            case 5:
                f_DispatchCircusSupportContacts(a);
                break;
            }
        }
    }
}
/* func_8010CEDC, inlined */
static inline void func_8010CEDC_inl(u8 *p)
{
    if (p[0x17B] == 0 && (s8)g_SceneState[5] == 0 && g_SceneState[0x31] == 0) {
        func_8010A7FC(p);
    }
}
void func_8010CD8C(void)
{
    u8 *p = g_Tomba;

    f_PrepareTombaCollisionFrame(p);
    switch (p[0]) {
    case 1:
    case 3:
    case 4:
    case 5:
    case 7:
        f_DispatchCircusActorContactCleanup(p);
        f_DispatchCircusMovingActorContacts(p);
        f_DispatchCircusActorContacts(p);
        break;
    case 0:
    case 2:
    case 6:
        break;
    }
    func_8010D004_inl();
    func_8010CEDC_inl(p);
}

void func_80118184();
void func_8010CEDC(u8 *p)
{
    if (p[0x17B] == 0 && (s8)g_SceneState[5] == 0 && g_SceneState[0x31] == 0) {
        ((void (*)())func_8010A7FC)();
    }
}

extern u8 *g_SpawnedPickup;
s32 func_8010CF30(u8 *p)
{
    if (p[0x174]) {
        return 1;
    }
    {
        u32 r = *(u16 *)(p + 0x17E) & 0x200;
        return r != 0;
    }
}

extern s8 g_ContactAngle[];
void func_8010CF5C(void *arg0, void *arg1) {
    s32 temp_lo;
    s32 temp_s0;

    if (f_TestActorCylinderOverlap() != 0) {
        temp_s0 = (s32) (rcos(*((s32 *)g_ContactAngle)) * (S16_AT(arg0, 0x80) + S16_AT(arg1, 0x80))) >> 0xC;
        temp_lo = rsin(*((s32 *)g_ContactAngle)) * (S16_AT(arg0, 0x80) + S16_AT(arg1, 0x80));
        S16_AT(arg0, 0x2E) = (s16) (U16_AT(arg1, 0x2E) + temp_s0);
        S16_AT(arg0, 0x36) = (s16) (U16_AT(arg1, 0x36) - (temp_lo >> 0xC));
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
typedef struct { u8 pad0[7]; u8 unk7; u8 pad8[0x29]; u8 unk31; s16 unk32; } AreaState808_7;
void func_8010D004(void) {
    u8 **list = g_ActorListC;
    u8 *a;

    for (g_ActorLoopCount2 = g_ActorListCCount; g_ActorLoopCount2 != 0;) {
        a = *list++;
        g_ActorLoopCount2--;
        if (!(a[0] & 2)) {
            switch (a[2]) {
            case 0:
            case 4:
            case 5:
                f_DispatchCircusSupportContacts(a);
                break;
            }
        }
    }
}

typedef struct { s16 a, b, c, d; } SpeedRow8010A8D0;
extern SpeedRow8010A8D0 D_800A455C_SpeedRowArray[];
extern SpeedRow8010A8D0 D_800A4574_SpeedRow;
extern u16 g_CameraYaw;
void func_8010D0B4(u8 *a) {
    SpeedRow8010A8D0 *p;
    u32 acc;
    s32 four = 4;
    u16 dec, max;
    s32 t, step, dec2, v, ang;
    u16 ang2;
    u8 f;

    if (U8_AT(a, 0x174) & 0x30) {
        p = &D_800A4574_SpeedRow;
    } else {
        p = &D_800A455C_SpeedRowArray[U8_AT(a, 0x6D)];
    }
    acc = (u32)(p->a * 5) >> 2;
    dec = (u32)(p->b * 5) >> 2;
    max = (u32)(p->c * 5) >> 2;
    t = (p->d * 5) >> 2;
    dec2 = t - 0x240;
    step = t;
    if (g_SceneState[0xE] != 0 && g_SceneState[0x45] != 0) {
        v = 0xC0F;
        S16_AT(a, 0x15E) = v;
        max = v;
    } else if (U8_AT(a, 0x165) != 0) {
        acc = (u32)((s16)acc * 19) >> 4;
        dec = (s16)dec * 3;
        v = ((s16)max * 19) >> 4;
        S16_AT(a, 0x15E) = v;
        max = v;
    } else {
        switch ((s8)U8_AT(a, 0x14B)) {
        case 1:
            v = 0xF13;
            break;
        case 2:
            v = 0x1553;
            break;
        case 0:
        default:
            v = (p->c * 5) >> 2;
            break;
        }
        S16_AT(a, 0x15E) = v;
    }
    f = U8_AT(a, 0x147);
    if (f & 0x80) {
        U16_AT(a, 0x44) -= step;
        if (S16_AT(a, 0x44) <= 0) {
            U16_AT(a, 0x44) = 0;
            if (U8_AT(a, 0x149) == 4) {
                U16_AT(a, 0x56) = U16_AT(a, 0x172);
            }
            U8_AT(a, 0x149) = 2;
        }
        return;
    }
    ang = (((f & 0x7F) << 5) - g_CameraYaw + 0x1000) & 0xFFF;
    ang2 = ang;
    if ((u32)(((ang - U16_AT(a, 0x56)) & 0xFFF) - 0x601) < 0x3FF) {
        acc = four;
        if (U8_AT(a, 0x149) == acc) {
            U16_AT(a, 0x44) -= step;
            if (S16_AT(a, 0x44) <= 0) {
                U16_AT(a, 0x44) = max;
                U8_AT(a, 0x149) = 0;
                U16_AT(a, 0x56) = ang;
            }
            return;
        }
        if (S16_AT(a, 0x44) >= (s16)max * 3 / 4) {
            U16_AT(a, 0x172) = ang;
            U8_AT(a, 0x149) = acc;
            S16_AT(a, 0x96) = abs(S16_AT(a, 0x44)) / (s16)step - 7;
            if (S16_AT(a, 0x96) <= 0) {
                S16_AT(a, 0x96) = 1;
            }
            U16_AT(a, 0x44) -= step;
            return;
        }
        U16_AT(a, 0x44) -= dec;
        if (S16_AT(a, 0x44) < 0) {
            U16_AT(a, 0x44) = 0;
        }
        S16_AT(a, 0x56) = f_StepWrappedAngleToward(ang, S16_AT(a, 0x56), 0x80, acc);
    } else {
        if (U8_AT(a, 0x149) == 2) {
            U8_AT(a, 0x149) = 0;
            U16_AT(a, 0x44) += acc;
        } else if (U8_AT(a, 0x149) == 4) {
            U16_AT(a, 0x44) -= step;
            if (S16_AT(a, 0x44) <= 0) {
                U16_AT(a, 0x44) = max;
                U8_AT(a, 0x149) = 0;
                U16_AT(a, 0x56) = ang;
            }
        } else {
            if (S16_AT(a, 0x44) < (s16)acc) {
                U16_AT(a, 0x44) = acc;
            } else if (S16_AT(a, 0x15E) < S16_AT(a, 0x44)) {
                U16_AT(a, 0x44) -= dec2;
                if (S16_AT(a, 0x44) < S16_AT(a, 0x15E)) {
                    U16_AT(a, 0x44) = S16_AT(a, 0x15E);
                }
            } else {
                U16_AT(a, 0x44) += dec;
                if (S16_AT(a, 0x15E) < S16_AT(a, 0x44)) {
                    U16_AT(a, 0x44) = S16_AT(a, 0x15E);
                }
            }
            U8_AT(a, 0x149) = 0;
        }
        S16_AT(a, 0x56) = f_StepWrappedAngleToward(ang2, S16_AT(a, 0x56), 0x80, acc);
    }
}

typedef struct { u16 acc, inc, max, dec; } SpeedTbl;
extern SpeedTbl D_800A455C[];
extern SpeedTbl D_800A4574;
void func_8010D49C(u8 *a)
{
    SpeedTbl *t;
    u32 acc;
    u32 inc;
    u16 dec;
    u16 dec2;
    u8 c;
    u16 ang;

    if (a[0x174] & 0x30) {
        t = &D_800A4574;
    } else {
        t = &D_800A455C[a[0x6D]];
    }
    acc = t->acc;
    inc = t->inc;
    dec = t->dec;
    dec2 = dec - 0x240;
    if (a[0x165] != 0) {
        do {
            acc = (u32)((s16)acc * 19) >> 4;
        } while (0);
        inc = (u32)((s16)inc * 19) >> 4;
        S16_AT(a, 0x15E) = ((s16)t->max * 19) >> 4;
    } else {
        switch ((s8)a[0x14B]) {
        case 1:
            S16_AT(a, 0x15E) = 0xC0F;
            break;
        case 2:
            S16_AT(a, 0x15E) = 0x110F;
            break;
        case 0:
        default:
            S16_AT(a, 0x15E) = t->max;
            break;
        }
    }
    c = a[0x147];
    if (c & 0x80) {
        U16_AT(a, 0x44) -= dec;
        if (S16_AT(a, 0x44) <= 0) {
            S16_AT(a, 0x44) = 0;
            a[0x149] = 2;
        }
    } else {
    ang = (((c & 0x7F) << 5) - g_CameraYaw + 0x1000) & 0xFFF;
    if (a[0x149] == 2) {
        a[0x149] = 0;
        U16_AT(a, 0x44) += acc;
    } else {
        if (S16_AT(a, 0x44) < (s16)acc) {
            S16_AT(a, 0x44) = acc;
        } else if (S16_AT(a, 0x15E) < S16_AT(a, 0x44)) {
            U16_AT(a, 0x44) -= dec2;
            if (S16_AT(a, 0x44) < S16_AT(a, 0x15E)) {
                S16_AT(a, 0x44) = S16_AT(a, 0x15E);
            }
        } else {
            U16_AT(a, 0x44) += inc;
            if (S16_AT(a, 0x15E) < S16_AT(a, 0x44)) {
                S16_AT(a, 0x44) = S16_AT(a, 0x15E);
            }
        }
        a[0x149] = 0;
    }
    S16_AT(a, 0x56) = f_StepWrappedAngleToward(ang, S16_AT(a, 0x56), 0x40, inc);
    }
}

typedef struct { s16 pad; s16 x; s16 pad2; s16 y; s16 pad3; s16 z; } PosV;
void func_8010D6A8(u8 *a)
{
    PosV v;
    PosV w;
    u8 *e;

    if (--*(s16 *)(a + 0x40) != 0) {
        return;
    }
    if (a[0x29] == 3) {
        v.x = *(s16 *)(a + 0x2E);
        v.y = *(s16 *)(a + 0x32) + *(s16 *)(a + 0x84);
        v.z = *(s16 *)(a + 0x36);
        f_SpawnTransientEffectAtFixedPosition(8, &v, -0x50);
        f_PlaySoundEffect(2, 0, 0);
        if (a[0x46] == 0x10) {
            *(s16 *)(a + 0x40) = 0xB;
        } else {
            *(s16 *)(a + 0x40) = 9;
        }
        return;
    }
    switch (a[0x46]) {
    case 4:
    case 6:
    case 8:
    case 10:
        if (*(s16 *)(a + 0x42) == 0) {
            f_PlaySoundEffect(0, -3, 0);
        } else {
            f_PlaySoundEffect(0, 5, 0);
        }
        *(s16 *)(a + 0x40) = 9;
        *(s16 *)(a + 0x42) = 1 - *(s16 *)(a + 0x42);
        break;
    case 12:
    case 14:
        f_PlaySoundEffect(1, 0, 0);
        *(s16 *)(a + 0x40) = 9;
        break;
    case 16:
        f_PlaySoundEffect(1, 0, 0);
        *(s16 *)(a + 0x40) = 0xB;
        {
            u8 *q = a + 0x2C;

            w.x = *(s16 *)(q + 2);
            w.y = *(s16 *)(q + 6) + *(s16 *)(a + 0x84);
            w.z = *(s16 *)(q + 0xA);
        }
        e = f_SpawnTransientEffectAtFixedPosition(0x35, &w, -0x5A);
        if (e != NULL) {
            e[0x28] |= 0x80;
        }
        break;
    default:
        *(s16 *)(a + 0x40) = 9;
        break;
    }
}

s32 func_8010D84C(u8 *a)
{
    u8 **pp;
    u8 *o;
    u8 *t;
    u8 *t2;
    s16 f;
    u16 x;

    if (a[0x180] != 0) {
        return 0;
    }
    if (D_1F80018E & 0x1000) {
        t = D_1F800184;
        a[5] = 0x1F;
        a[6] = 0;
        f = D_1F80018E;
        *(s16 *)(a + 0x152) = f;
        *(u8 **)(a + 0x10) = t;
        if (f == 0x1000) {
            o = D_1F800184;
            D_800BF840 = 0x89;
            *o = 5;
        } else {
            D_800BF840 = 0x8B;
        }
        return 2;
    }
    if (D_1F80018E == 0x4000) {
        pp = g_ActorListAPrevious;
        g_ActorLoopCount_u8 = g_ActorListAPreviousCount;
        while (g_ActorLoopCount_u8 != 0) {
            o = *pp++;
            g_ActorLoopCount_u8--;
            if (o[0xC] == 9 && (o[0] & 1) && !(o[0] & 2) && o[0x2B] == 2 && o == D_1F800184) {
                o[0x2B] = 3;
                *(u8 **)(a + 0x10) = D_1F800184;
                D_800BF840 = 0x8C;
                return 1;
            }
        }
    }
    if (D_1F80018E == 0x4400 || D_1F80018E == 0x4800) {
        pp = g_ActorListBPrevious;
        g_ActorLoopCount_u8 = g_ActorListBPreviousCount;
        while (g_ActorLoopCount_u8 != 0) {
            o = *pp++;
            g_ActorLoopCount_u8--;
            if (o[0xC] == 4 && (u32)(o[2] - 0xE) < 2 && (o[0] & 1) && o[0x2B] == 1) {
                o[0x2B] = 3;
                D_800BF840 = 0x8D;
                t2 = D_1F800184;
                a[0x61] = 0x80;
                a[5] = 0x1F;
                a[6] = 6;
                x = D_1F80018E;
                *(u8 **)(a + 0x10) = t2;
                *(s16 *)(a + 0x152) = x;
                return 2;
            }
        }
    }
    return 0;
}

extern AreaPadAnalog g_ControllerTypeId;
extern u16 g_ButtonsHeld;
void func_8010DAB4(u8 *a) {
    AreaPadAnalog *p = &g_ControllerTypeId;
    u8 m;

    if (p->y + p->x != 0 && p->type == 7) {
        m = p->mag1;
        if (m < p->mag0) {
            m = p->mag0;
        }
        a[0x14B] = m;
        a[0x147] = ((u32)ratan2((s8)p->y, (s8)p->x) & 0xFFF) >> 5;
        return;
    }
    switch (g_ButtonsHeld & 0xF0) {
    case 0x20:
        a[0x147] = 0;
        break;
    case 0x80:
        a[0x147] = 0x40;
        break;
    case 0x10:
        a[0x147] = 0x60;
        break;
    case 0x40:
        a[0x147] = 0x20;
        break;
    case 0x30:
        a[0x147] = 0x70;
        break;
    case 0x60:
        a[0x147] = 0x10;
        break;
    case 0x90:
        a[0x147] = 0x50;
        break;
    case 0xC0:
        a[0x147] = 0x30;
        break;
    default:
        a[0x147] |= 0x80;
        a[0x14B] = 0;
        return;
    }
    a[0x14B] = 3;
}

void func_8010DC3C(u8 *a)
{
    u8 *t = a + 0x60;
    u8 *p = g_Tomba;
    PosV v;
    u8 *e;

    switch (a[4]) {
    case 0:
        a[0] = 2;
        f_InitializeTombaWeaponAttackActor(a);
        **(s16 **)(a + 0xC0) = -0x96;
        *(s16 *)(a + 0x54) = 0;
        *(s16 *)(a + 0x56) = 0;
        *(s16 *)(a + 0x58) = 0;
        a[4]++;
        f_SpawnLinkedActorTrailEffect(a, a[2] - 1);
        {
            s16 r = *(s16 *)(p + 0x56);

            *(s16 *)(t + 0xA) = 0x400;
            *(s16 *)(t + 8) = r;
        }
    case 1:
        switch (a[5]) {
        case 0:
            f_PlaySoundEffect(0xB, -2, 0);
            f_PlaySoundEffect(0x22, 0, 0);
            a[5]++;
            break;
        case 1:
            if (p[0x146] == 2) {
                v.x = *(s16 *)(a + 0x2E);
                v.y = *(s16 *)(a + 0x32) + 0x5A;
                v.z = *(s16 *)(a + 0x36);
                f_PlaySoundEffect(0x32, 0, 0);
                e = f_SpawnTransientEffectAtFixedPosition(0x13, &v, -0x50);
                if (e != NULL) {
                    e[0x28] |= 0x80;
                }
                f_SpawnImpactTransientEffect(2, &v, 0, t + 8);
                a[5]++;
            }
            break;
        }
        if (p[0x146] == 0) {
            a[4] = 2;
        }
        f_AttachWeaponActorToTombaHand(a, 1);
        a[1] = 1;
        break;
    case 2:
        a[4]++;
        break;
    case 3:
        func_8007AB44(a);
        break;
    }
}

extern u8 g_EventAPigTribeClownStatue;
extern s16 D_80131C88[];
extern s16 D_80131C90[];
s32 func_8010DE18(u8 *a) {
    s16 *t;
    s16 dx;
    s16 dz;
    s32 d;
    s32 w;
    s32 e;
    u8 *g;
    if (g_EventAPigTribeClownStatue != 0xFF) {
        return 0;
    }
    g = g_SceneState;
    if (g[0xE] == 0) {
        t = D_80131C88;
    } else {
        if (g[0xF] != 0xC) {
            return 0;
        }
        t = D_80131C90;
    }
    dx = U16_AT(a, 0x2E) - (u16)t[0];
    dz = U16_AT(a, 0x36) - (u16)t[2];
    if ((u16)SquareRoot0(dx * dx + dz * dz) > S16_AT(a, 0x80) + 0x96) {
        return 0;
    }
    if ((u16)(S16_AT(a, 0x84) + (S16_AT(a, 0x32) - t[1] + 0x32)) > S16_AT(a, 0x86) + 0x64) {
        return 0;
    }
    w = (u16)t[3];
    if (t[3] == 0) {
        e = ratan2(-dz, dx) + 0x800;
        e -= U16_AT(a, 0x56);
        d = (s16)(e << 4);
        if (d < 0) {
            d = -d;
        }
        return (d < 0x2001) << 1;
    }
    return ((w - U16_AT(a, 0x56) + 0x100) & 0xFFF) < 0x201;
}

typedef struct { s16 a, b; u16 c; } T8010DF90;
extern s16 g_WaterHeight;
extern s16 g_GroundHeight;
extern u16 g_GroundFlags;
extern s16 g_ScratchVectorA[];
extern T8010DF90 D_80131C70[];
extern T8010DF90 D_80131C58[];
u8 func_8010DF90(u8 *a) {
    s16 *v;
    u8 *pos;
    s16 r;
    s32 x, z;
    s32 w;
    s32 ang;
    s32 t;
    S16_AT(a, 0x6A) = 0;
    if (a[0x29] == 0) {
        pos = a + 0x2C;
        if (S16_AT(a, 0x17E) >= 0) {
            r = U16_AT(a, 0x80);
        } else {
            r = S16_AT(a, 0x80) / 2;
        }
        v = g_ScratchVectorA;
        v[0] = 0;
        v[1] = S16_AT(a, 0x62);
        v[2] = 0;
        a[0x29] = func_8012F1BC(pos, v, 1);
        if (a[0x29] == 0) {
            z = (-rsin(S16_AT(a, 0x56)) * r) >> 12;
            x = (rcos(S16_AT(a, 0x56)) * r) >> 12;
            v[0] = x;
            v[1] = S16_AT(a, 0x62);
            v[2] = z;
            a[0x29] = func_8012F1BC(pos, v, 1);
            if (a[0x29] == 0) {
                v[0] = -x;
                v[1] = S16_AT(a, 0x62);
                v[2] = -z;
                a[0x29] = func_8012F1BC(pos, v, 1);
                if (a[0x29] == 0) {
                    g_WaterHeight = g_GroundHeight;
                    goto end;
                }
            }
        }
        g_WaterHeight = g_GroundHeight;
        if (g_ScriptedInteractionMode != 1) {
            if (a[5] < 2) {
                w = g_GroundFlags;
                if (w & 0x200) {
                    if (w & 0x10) {
                        ang = D_80131C70[w & 0xF].c + 0x800;
                    } else {
                        ang = D_80131C58[w & 0xF].c;
                    }
                    if (((ang - U16_AT(a, 0x56) + 0x100) & 0xFFF) <= 0x200) {
                        a[5] = 6;
                        a[6] = 0;
                        a[7] = g_GroundFlags;
                        g_GroundFlags = 0;
                    }
                } else {
                    t = func_8010DE18(a);
                    if (t != 0) {
                        a[5] = 7;
                        if (t == 1) {
                            a[6] = 0;
                        } else {
                            a[6] = 9;
                        }
                        a[7] = 0;
                        g_GroundFlags = 0;
                    }
                }
            }
            S16_AT(a, 0x6A) = g_GroundFlags;
        }
        a[0x29] &= 1;
        if (a[0x29] != 0) {
            S16_AT(a, 0x50) = 0;
            a[0x29] |= 0x80;
        }
    }
end:
    return a[0x29];
}

extern u8 g_TombaCutsceneControl;
static inline void fall_step(u8 *a)
{
    func_8010DF90(a);
    if (a[0x29] != 0) {
        if (*(s16 *)(a + 0x50) > 0x1400) {
            f_PlaySoundEffect(3, 0, 0);
        }
        *(s16 *)(a + 0x50) = 0;
    } else {
        *(s16 *)(a + 0x50) += 0x800;
        if (*(s16 *)(a + 0x50) > 0x3000) {
            *(s16 *)(a + 0x50) = 0x3000;
        }
        *(s32 *)(a + 0x30) += *(s16 *)(a + 0x50) << 8;
    }
}
void func_8010E244(u8 *a)
{
    f_AdvanceActorSkeletalAnimation(a);
    switch (a[6]) {
    case 0:
        a[0x146] = 0;
        f_ClearTombaInteractionState(a);
        f_ResetTombaControlState(a);
        f_SetTombaAnimationIfChanged(a, 0xE1, 4);
        f_PlaySoundEffect(0x39, 0, 0);
        *(s16 *)(a + 0x40) = 0x1E;
        a[6]++;
        f_UpdateTombaModelOrientationFromFacing(a);
    case 1:
        f_UpdateTombaMovementOrientation(a);
        *(s16 *)(a + 0x32) += 0xA;
        fall_step(a);
        if (*(s16 *)(a + 0x40) == 0) {
            a[5] = 0;
            a[6] = 0;
        } else {
            (*(s16 *)(a + 0x40))--;
        }
        break;
    case 2:
        g_TombaCutsceneControl = 0;
        a[0x146] = 0;
        f_ClearTombaInteractionState(a);
        f_ResetTombaControlState(a);
        f_SetTombaAnimationIfChanged(a, 0xE1, 4);
        f_PlaySoundEffect(0x39, 0, 0);
        *(s16 *)(a + 0x40) = 0x1E;
        a[6]++;
        break;
    case 3:
        f_UpdateTombaModelOrientationFromFacing(a);
        if (--*(s16 *)(a + 0x40) == 0) {
            g_TombaCutsceneControl = 1;
            a[4] = 4;
            a[5] = 0x20;
            a[6] = 0;
            a[7] = 0;
        }
        break;
    }
}

extern AreaSVec g_ScratchVectorA_AreaSVec;
void func_8010E448(u8 *a) {
    s32 s;
    s32 c;

    switch (a[6]) {
    case 0:
        a[0x146] = 0;
        f_ClearTombaInteractionState(a);
        f_ResetTombaControlState(a);
        f_SetTombaAnimationIfChanged(a, 0xE0, 4);
        f_PlaySoundEffect(0x3A, 0, 0);
        a[0x167] = 0x1E;
        a[7] = 0;
        S16_AT(a, 0x40) = 7;
        S16_AT(a, 0x42) = 0;
        a[6]++;
    case 1:
        a[0x14B] = 3;
        a[0x147] &= 0x7F;
        func_8010D0B4(a);
        f_UpdateTombaGroundMovementAnimation(a, 0);
        s = (rcos(S16_AT(a, 0x56)) * S16_AT(a, 0x44)) >> 4;
        c = rsin(S16_AT(a, 0x56)) * S16_AT(a, 0x44);
        S32_AT(a, 0x2C) += s;
        S32_AT(a, 0x34) -= c >> 4;
        g_ScratchVectorA_AreaSVec.x = 0;
        if ((u32)(a[0x29] - 2) >= 2) {
            g_ScratchVectorA_AreaSVec.y = U16_AT(a, 0x62);
            g_ScratchVectorA_AreaSVec.z = 0;
            func_8012EE08(a + 0x2C, &g_ScratchVectorA_AreaSVec, 0);
        }
        f_AdvanceActorSkeletalAnimation(a);
        S16_AT(a, 0x32) += 0xA;
        func_8010DF90(a);
        if (a[0x29] != 0) {
            func_8010D6A8(a);
            if (a[0x29] != 0) {
                if (S16_AT(a, 0x50) > 0x1400) {
                    f_PlaySoundEffect(3, 0, 0);
                }
                S16_AT(a, 0x50) = 0;
                goto next;
            }
        }
        if ((s16)(S16_AT(a, 0x50) += 0x800) > 0x3000) {
            S16_AT(a, 0x50) = 0x3000;
        }
        S32_AT(a, 0x30) += S16_AT(a, 0x50) << 8;
    next:
        if (a[0x167] == 0) {
            a[5] = 0;
            a[6] = 0;
        } else {
            a[0x167]--;
        }
        break;
    case 2:
        g_TombaCutsceneControl = 0;
        a[0x146] = 0;
        f_ClearTombaInteractionState(a);
        f_ResetTombaControlState(a);
        f_SetTombaAnimationIfChanged(a, 0xDF, 4);
        f_PlaySoundEffect(0x3A, 0, 0);
        S16_AT(a, 0x40) = 0x1E;
        a[6]++;
        break;
    case 3:
        f_AdvanceActorSkeletalAnimation(a);
        f_UpdateTombaModelOrientationFromFacing(a);
        if (--S16_AT(a, 0x40) == 0) {
            g_TombaCutsceneControl = 1;
            a[4] = 4;
            a[5] = 0x20;
            a[6] = 0;
            a[7] = 0;
        }
        break;
    }
}

extern u16 g_TombaTargetYaw;
void func_8010E728(u8 *a)
{
    u16 ang;

    switch (a[6]) {
    case 0:
        *(s16 *)(a + 0x58) = 0;
        g_TombaCutsceneControl = 0;
        a[6]++;
        f_SetTombaAnimationIfChanged(a, 2, 0);
    case 1:
        ang = g_TombaTargetYaw & 0xFFF;
        if ((*(s16 *)(a + 0x56) = f_StepWrappedAngleToward(ang, *(s16 *)(a + 0x56), 0x100)) == ang) {
            a[6]++;
            g_TombaCutsceneControl = 1;
        }
        break;
    case 2:
        break;
    }
    f_AdvanceActorSkeletalAnimation(a);
    func_8010DF90(a);
    if (a[0x29] != 0) {
        if (*(s16 *)(a + 0x50) > 0x1400) {
            f_PlaySoundEffect(3, 0, 0);
        }
        *(s16 *)(a + 0x50) = 0;
        return;
    }
    *(s16 *)(a + 0x50) += 0x800;
    if (*(s16 *)(a + 0x50) > 0x3000) {
        *(s16 *)(a + 0x50) = 0x3000;
    }
    *(s32 *)(a + 0x30) += *(s16 *)(a + 0x50) << 8;
}

extern void SetDrawMode(void *, s32, s32, s32, s32);
static inline s32 bebc_yaw(u8 *a, s32 x, s32 z) {
    return ratan2(S16_AT(a, 0x36) - z, x - S16_AT(a, 0x2E));
}
void func_8010E864(u8 *a) {
    u8 *b = *(u8 **)(a + 0x10);
    s32 dx;
    s32 dz;
    register s32 t asm("$2");
    u8 *p2;

    switch (a[6]) {
    case 0:
        f_ResetTombaControlState(a);
        if (S16_AT(a, 0x152) == 0x1200) {
            f_BeginScriptedInteractionAudio(1, 1);
            f_SetTombaAnimationIfChanged(a, 2, 6);
            S16_AT(a, 0x7C) = bebc_yaw(a, S16_AT(b, 0x2E), S16_AT(b, 0x36)) & 0xFFF;
            a[6] = 5;
        } else if (S16_AT(a, 0x152) == 0x1400) {
            f_SetTombaAnimationIfChanged(a, 2, 6);
            S16_AT(a, 0x7C) = bebc_yaw(a, S16_AT(b, 0x2E), S16_AT(b, 0x36)) & 0xFFF;
            a[6] = 8;
            f_SetCameraMode(1);
        } else if (S16_AT(a, 0x152) == 0x1800) {
            f_SetTombaAnimationIfChanged(a, 2, 6);
            S16_AT(a, 0x7C) = bebc_yaw(a, S16_AT(b, 0x2E), S16_AT(b, 0x36)) & 0xFFF;
            a[6] = 0xA;
        } else if (g_GameState.area == 7 && S16_AT(a, 0x152) == 0x1000) {
            a[6] = 2;
        } else {
            if (S16_AT(a, 0x152) == 0x1500) {
                g_ScriptedInteractionMode = 2;
            }
            if (S16_AT(a, 0x152) == 0x1000) {
                s32 p = *(u16 *)&D_1F800272;
                s32 q = *(u16 *)&D_1F800276;
                S16_AT(a, 0x7A) = p;
                S16_AT(a, 0x7E) = q;
            } else {
                s32 p = *(u16 *)&D_1F80026C;
                s32 q = *(u16 *)&D_1F800270;
                S16_AT(a, 0x7A) = p;
                S16_AT(a, 0x7E) = q;
            }
            do {
                dx = S16_AT(b, 0x2E) + S16_AT(a, 0x7A) - S16_AT(a, 0x2E);
                dz = S16_AT(b, 0x36) - S16_AT(a, 0x7E) - S16_AT(a, 0x36);
                S16_AT(a, 0x7C) = ratan2(-dz, dx) & 0xFFF;
                dx = (dx << 8) / 16;
                dz = (dz << 8) / 16;
            } while (0);
             
            __asm__("" : "=r"(p2) : "0"(a));
            S16_AT(p2, 0x4E) = dx;
            S16_AT(p2, 0x52) = dz;
            S16_AT(p2, 0x40) = 0x10;
            p2[6]++;
            f_SetTombaAnimationIfChanged(p2, 4, 6);
        }
        break;
    case 1:
        f_AdvanceActorSkeletalAnimation(a);
        S32_AT(a, 0x2C) += S16_AT(a, 0x4E) << 8;
        S32_AT(a, 0x34) += S16_AT(a, 0x52) << 8;
        if ((s16)(S16_AT(a, 0x40) % 7) == 0) {
            f_PlaySoundEffect(0, 5, 0);
        }
        if (--S16_AT(a, 0x40) == 0) {
            goto inc;
        }
        break;
    case 2:
        f_AdvanceActorSkeletalAnimation(a);
        if (S16_AT(a, 0x152) == 0x1100) {
            if (b[3] < 0x64 && S16_AT(a, 0x36) > S16_AT(b, 0x36)) {
                t = (U16_AT(b, 0x56) + 0x400) & 0xFFF;
            } else {
                t = (U16_AT(b, 0x56) - 0x400) & 0xFFF;
            }
        } else if (S16_AT(a, 0x152) == 0x1500) {
            t = 0x400;
        } else if (g_GameState.area == 7 && S16_AT(a, 0x152) == 0x1000) {
            t = f_CalculateYawFromPositionToPoint(a + 0x2C, S16_AT(b, 0x2E), S16_AT(b, 0x36)) & 0xFFF;
        } else {
            t = (U16_AT(b, 0x56) - 0x400) & 0xFFF;
        }
        b = (u8 *)t;
        S16_AT(a, 0x56) = f_StepWrappedAngleToward((s32)b, S16_AT(a, 0x56), 0x100);
        if (S16_AT(a, 0x56) == (s32)b) {
            if (S16_AT(a, 0x152) == 0x1000) {
                f_SetTombaAnimationIfChanged(a, 0xCD, 6);
            inc:
                a[6]++;
            } else {
                a[6] = 4;
            }
        }
        break;
    case 3:
        if (f_AdvanceActorSkeletalAnimation(a) == 1) {
            a[6]++;
        }
        break;
    case 4:
        if (S16_AT(a, 0x152) == 0x1000) {
            a[5] = 2;
            a[6] = 0;
            b[0xBF] = 1;
            f_SetTombaAnimationIfChanged(a, 0xCE, 3);
            if (g_GameState.area == 7) {
                break;
            }
        } else {
            a[5] = 3;
            a[6] = 0;
        }
        S16_AT(a, 0x2E) = U16_AT(b, 0x2E) + U16_AT(a, 0x7A);
        S16_AT(a, 0x36) = U16_AT(b, 0x36) - U16_AT(a, 0x7E);
        break;
    case 5:
        f_AdvanceActorSkeletalAnimation(a);
        S16_AT(a, 0x56) = f_StepWrappedAngleToward(S16_AT(a, 0x7C), S16_AT(a, 0x56), 0x100);
        if (S16_AT(a, 0x56) == S16_AT(a, 0x7C)) {
            a[5] = 4;
            a[6] = 0;
        }
        break;
    case 6:
        f_SetTombaAnimationIfChanged(a, 2, 6);
        a[6]++;
        S16_AT(a, 0x7C) = bebc_yaw(a, S16_AT(b, 0x2E), S16_AT(b, 0x36)) & 0xFFF;
    case 7:
        S16_AT(a, 0x56) = f_StepWrappedAngleToward(S16_AT(a, 0x7C), S16_AT(a, 0x56), 0x100);
        f_AdvanceActorSkeletalAnimation(a);
        if (D_1F80018E != 0x4400 && D_1F80018E != 0x4800) {
            a[0x61] = 0;
            f_ResetTombaControlState(a);
            a[5] = 0;
            a[6] = 0;
            a[7] = 0;
        }
        break;
    case 8:
        f_AdvanceActorSkeletalAnimation(a);
        S16_AT(a, 0x56) = f_StepWrappedAngleToward(S16_AT(a, 0x7C), S16_AT(a, 0x56), 0x100);
        if (S16_AT(a, 0x56) == S16_AT(a, 0x7C)) {
            S16_AT(a, 0x40) = 0x3C;
            a[6]++;
            b[0] = 3;
            b[4] = 2;
            b[5] = 2;
            b[6] = 0;
        }
        break;
    case 9:
        f_AdvanceActorSkeletalAnimation(a);
        if (--S16_AT(a, 0x40) == 0) {
            f_RestorePreviousCameraMode();
            f_ResetTombaControlState(a);
            a[5] = 0;
            a[6] = 0;
            a[7] = 0;
        }
        break;
    case 10:
        f_AdvanceActorSkeletalAnimation(a);
        S16_AT(a, 0x56) = f_StepWrappedAngleToward(S16_AT(a, 0x7C), S16_AT(a, 0x56), 0x100);
        if (S16_AT(a, 0x56) == S16_AT(a, 0x7C)) {
            a[5] = 0x1B;
            a[6] = 0;
            a[7] = 0;
        }
        break;
    }
}

void func_8010EEB8(u8 *a)
{
    switch (a[6]) {
    case 0:
        *(s16 *)(a + 0x40) = 0x11;
        *(s16 *)(a + 0x44) = 0x1000;
        a[6]++;
        f_SetTombaAnimationIfChanged(a, 4, 0);
    case 1: {
        s32 x = (rcos(*(s16 *)(a + 0x56)) * *(s16 *)(a + 0x44)) >> 4;
        s32 z = rsin(*(s16 *)(a + 0x56)) * *(s16 *)(a + 0x44);

        *(s32 *)(a + 0x2C) += x;
        *(s32 *)(a + 0x34) -= z >> 4;
        f_AdvanceActorSkeletalAnimation(a);
        if (*(s16 *)(a + 0x40) % 7 == 0) {
            f_PlaySoundEffect(0, 5, 0);
        }
        if (--*(s16 *)(a + 0x40) == 0) {
            a[6]++;
        }
        break;
    }
    case 2:
        a[5] = 0;
        a[6] = 0;
        a[7] = 0;
        f_SetTombaAnimationIfChanged(a, 2, 6);
        if (g_ScriptedInteractionMode == 1) {
            g_TombaCutsceneControl = 1;
        }
        break;
    case 5:
        *(s16 *)(a + 0x40) = 0x11;
        *(s16 *)(a + 0x44) = 0x800;
        a[6] = 1;
        f_SetTombaAnimationIfChanged(a, 4, 0);
        break;
    default:
        return;
    }
    a[0x29] = 0x81;
}

void func_8010F08C(u8 *a)
{
    s32 r = f_AdvanceActorSkeletalAnimation(a);

    switch (a[6]) {
    case 0: {
        u8 *t;

        g_TombaCutsceneControl = 0;
        f_SetTombaAnimationIfChanged(a, 0xC7, 3);
        t = *(u8 **)(a + 0x10);
        *(s16 *)(a + 0x40) = 0;
        a[6]++;
        *(s16 *)(a + 0x7C) = ratan2(-(s16)(*(s16 *)(t + 0x36) - *(s16 *)(a + 0x36)), (s16)(*(s16 *)(t + 0x2E) - *(s16 *)(a + 0x2E))) & 0xFFF;
        break;
    }
    case 1:
        if (*(s16 *)(a + 0x40) == 0xC) {
            f_PlaySoundEffect(0x26, 0, 0);
        }
        (*(s16 *)(a + 0x40))++;
        *(s16 *)(a + 0x56) = f_StepWrappedAngleToward(*(s16 *)(a + 0x7C), *(s16 *)(a + 0x56), 0x100);
        if (r == 1) {
            f_SetTombaAnimationIfChanged(a, 2, 6);
            *(s16 *)(a + 0x40) = 7;
            a[6]++;
        }
        break;
    case 2:
        if (--*(s16 *)(a + 0x40) == 0) {
            if (g_ScriptedInteractionMode == 1) {
                g_TombaCutsceneControl = g_ScriptedInteractionMode;
                a[5] = 0x22;
            } else {
                a[5] = 0x20;
            }
            a[6] = 0;
        }
        break;
    }
    func_8010DF90(a);
    if (a[0x29] != 0) {
        if (*(s16 *)(a + 0x50) > 0x1400) {
            f_PlaySoundEffect(3, 0, 0);
        }
        *(s16 *)(a + 0x50) = 0;
        return;
    }
    *(s16 *)(a + 0x50) += 0x800;
    if (*(s16 *)(a + 0x50) > 0x3000) {
        *(s16 *)(a + 0x50) = 0x3000;
    }
    *(s32 *)(a + 0x30) += *(s16 *)(a + 0x50) << 8;
}

extern u8 g_MaxHp;
extern u8 g_StoredEquippedClothes;
extern u16 D_801FE0E0;
extern u8 g_DiscReadPending_s8Array;
extern s32 D_800ED014;
extern u32 g_CurrentAreaResourceOffsets[];
u8 *f_SpawnTransientEffect();
void func_8010F28C(u8 *a) {
    s32 v[3];
    s16 dx; s16 dz;
    s32 f;
    u8 *e;
    s32 q;

    switch (a[6]) {
    case 0:
        f_AdvanceActorSkeletalAnimation(a);
        g_TombaCutsceneControl = 0;
        if (g_ScriptedInteractionMode == 1) {
            if (func_8010CF30(a) != 0) {
                a[6] = 2;
            } else {
                a[6] = 0xA;
            }
        } else {
            dz = 0x278B - U16_AT(a, 0x36);
            dx = 0x2215 - U16_AT(a, 0x2E);
            S16_AT(a, 0x7C) = ratan2(-dz, dx) & 0xFFF;
            q = dx << 8;
            if (q < 0) {
                q += 15;
            }
            q >>= 4;
            S16_AT(a, 0x52) = (dz << 8) / 16;
            S16_AT(a, 0x4E) = q;
            S16_AT(a, 0x40) = 0x10;
            f_SetTombaAnimationIfChanged(a, 4, 6);
            a[6]++;
        }
        break;
    case 1:
        f_AdvanceActorSkeletalAnimation(a);
        S16_AT(a, 0x56) = f_StepWrappedAngleToward(S16_AT(a, 0x7C), S16_AT(a, 0x56), 0x40);
        S32_AT(a, 0x2C) += S16_AT(a, 0x4E) << 8;
        S32_AT(a, 0x34) += S16_AT(a, 0x52) << 8;
        if (!(U16_AT(a, 0x40) & 3) && S16_AT(a, 0x2E) < 0x22C4) {
            S16_AT(v, 2) = S16_AT(a, 0x2E);
            S16_AT(v, 6) = U16_AT(a, 0x32) + U16_AT(a, 0x84);
            S16_AT(v, 10) = U16_AT(a, 0x36);
            f_SpawnTransientEffectAtFixedPosition(8, v, -0x50);
        }
        if (--S16_AT(a, 0x40) == 0) {
            a[6]++;
            f_SetTombaAnimationIfChanged(a, 2, 6);
        }
        break;
    case 2:
        f_AdvanceActorSkeletalAnimation(a);
        S16_AT(a, 0x56) = f_StepWrappedAngleToward(0, S16_AT(a, 0x56), 0x80);
        if (S16_AT(a, 0x56) == 0) {
            a[7] = 0;
            a[6]++;
            if (a[0x174] & 8) {
                a[0x18] = 0x20;
                a[0x1A] = 0x20;
                a[0x19] = 0x20;
                a[0xD] |= 0x20;
            }
        }
        break;
    case 3:
        f_AdvanceActorSkeletalAnimation(a);
        f = 0;
        if (g_MaxHp == S16_AT(a, 0x16E)) {
            f = 1;
        } else {
            f_GrantPickupHealth(a, 0x10);
            if (!(U16_AT(a, 0x40) & 0xF)) {
                f_PlaySoundEffect(8, 5, 0);
            }
        }
        if (a[0x174] & 8) {
            a[0x18] += 8;
            if ((s8)a[0x18] < 0) {
                a[0xD] &= 0xDF;
                f_ApplyTombaStatusCommand(a, 2);
                f |= 2;
                a[0x18] = 0x80;
            }
            {
                u8 t = a[0x18];
                a[0x1A] = t;
                a[0x19] = t;
            }
        } else {
            f |= 2;
        }
        if (f == 3) {
            a[7] = 0;
            S16_AT(a, 0x40) = 0x14;
            a[6]++;
        }
        break;
    case 4:
        f_AdvanceActorSkeletalAnimation(a);
        if (--S16_AT(a, 0x40) == 0) {
            if (a[0x174] & 3) {
                f_ApplyTombaStatusCommand(a, 0xA);
                S16_AT(a, 0x40) = 0x1E;
            }
            a[6]++;
        }
        break;
    case 5:
        f_AdvanceActorSkeletalAnimation(a);
        if (S16_AT(a, 0x40) == 0) {
            if (a[0x174] & 4) {
                f_ApplyTombaStatusCommand(a, 7);
                S16_AT(a, 0x40) = 0x1E;
            }
            a[6]++;
        } else {
            S16_AT(a, 0x40)--;
        }
        break;
    case 6:
        f_AdvanceActorSkeletalAnimation(a);
        if (S16_AT(a, 0x40) == 0) {
            if (a[0x174] & 0x30) {
                f_ApplyTombaStatusCommand(a, 5);
                S16_AT(a, 0x40) = 0x1E;
            }
            a[6]++;
        } else {
            S16_AT(a, 0x40)--;
        }
        break;
    case 7:
        switch (a[7]) {
        case 0:
            if (S16_AT(a, 0x40) == 0) {
                if (U16_AT(a, 0x17E) & 0x200) {
                    a[0x6F] = 0;
                    a[0] |= 6;
                    g_StoredEquippedClothes = 0;
                    f_ApplyTombaClothesAppearanceAndPhysics(a);
                    f_StopVoicePlayback();
                    a[7]++;
                    f_AdvanceActorSkeletalAnimation(a);
                    e = f_SpawnTransientEffect(0x1E, 0);
                    if (e != NULL) {
                        e[0x28] |= 0x80;
                    }
                    f_PlaySoundEffect(0x37, 0x16, 0x1E);
                    *(u8 **)(a + 0x10) = e;
                    S16_AT(a, 0x40) = 5;
                } else {
                    a[6]++;
                }
            } else {
                S16_AT(a, 0x40)--;
            }
            break;
        case 1:
            f_AdvanceActorSkeletalAnimation(a);
            if (S16_AT(a, 0x40) == 0) {
                a[1] = 0;
                a[7]++;
            } else {
                S16_AT(a, 0x40)--;
            }
            break;
        case 2:
            if (D_801FE0E0 == 0) {
                a[7]++;
            } else {
                f_StopVoicePlayback();
            }
            break;
        case 3:
            {
            s32 i = U16_AT(a, 0x17E) & 0xF;
            if (f_StartCooperativeDiscRead(D_800ED014, g_CurrentAreaResourceOffsets[i * 2] >> 11, g_CurrentAreaResourceOffsets[i * 2 + 1] - g_CurrentAreaResourceOffsets[i * 2])) {
                a[7]++;
            }
            }
            break;
        case 4:
            if (g_DiscReadPending_s8Array != 0) {
                e = *(u8 **)(a + 0x10);
                if (e != NULL) {
                    e[4] = 2;
                    e[5] = 0;
                }
                f_RebuildTombaAppearanceModelParts(a);
                a[1] = 1;
                a[0] = 3;
                if (g_ScriptedInteractionMode != 1) {
                    f_PlayAreaBackgroundTrack(g_GameState.area);
                }
                f_QueueResourceMessage(0x44, 0x41);
                a[7] = 0;
                a[6]++;
            }
            break;
        }
        break;
    case 8:
        f_SetTombaAnimationIfChanged(a, 2, 6);
        if (g_ScriptedInteractionMode == 1) {
            a[6]++;
        } else {
            a[6] = 0xA;
        }
        break;
    case 9:
        f_AdvanceActorSkeletalAnimation(a);
        S16_AT(a, 0x56) = f_StepWrappedAngleToward(0x800, S16_AT(a, 0x56), 0x80);
        if (S16_AT(a, 0x56) == 0x800) {
            a[7] = 0;
            a[6]++;
        }
        break;
    case 10:
        if (g_ScriptedInteractionMode == 1) {
            a[6]++;
        } else {
            g_ScriptedInteractionMode = 0;
        }
        g_TombaCutsceneControl = 1;
    case 11:
        f_AdvanceActorSkeletalAnimation(a);
        break;
    }
}

extern u8 g_GoldenPowder;
extern u16 g_FrameCounter;
extern u16 D_1F800210;
extern u16 D_800BF812;
void func_8010F954(u8 *a)
{
    u8 *t = *(u8 **)(a + 0x10);

    switch (a[4]) {
    case 0:
        g_WaterHeight = 0;
        S16_AT(a, 0x54) = 0;
        a[4]++;
        if (S16_AT(t, 0x17E) >= 0) {
            S16_AT(a, 0x40) = 0x50;
            S16_AT(a, 0x42) = 0x6E;
        } else {
            S16_AT(a, 0x40) = 0x28;
            S16_AT(a, 0x42) = 0x37;
        }
        S16_AT(a, 0xE) = 0;
        break;
    case 1:
        if ((a[1] = t[1]) == 0) {
            break;
        }
        if (g_GoldenPowder != 0 && abs(S16_AT(t, 0x44)) > 0xC00 && !(g_FrameCounter & 7)) {
            f_SpawnFlaggedTransientEffectAtFixedPosition(0x2C, t + 0x2C, -0x14);
        }
        if (S16_AT(t, 0x17E) >= 0) {
            S16_AT(a, 0x40) = 0x50;
            S16_AT(a, 0x42) = 0x6E;
        } else {
            S16_AT(a, 0x40) = 0x28;
            S16_AT(a, 0x42) = 0x37;
        }
        *(s32 *)(a + 0x2C) = *(s32 *)(t + 0x2C);
        *(s32 *)(a + 0x30) = *(s32 *)(t + 0x30);
        *(s32 *)(a + 0x34) = *(s32 *)(t + 0x34);
        if (t[0x29] != 0) {
            S16_AT(a, 0x48) = S16_AT(t, 0x2E);
            S16_AT(a, 0x4A) = S16_AT(t, 0x32) + S16_AT(t, 0x84);
            S16_AT(a, 0x4C) = S16_AT(t, 0x36);
            S16_AT(a, 0x56) = S16_AT(t, 0x140);
            S16_AT(a, 0x58) = S16_AT(t, 0x142);
        } else if (t[0x16B] == 8) {
            u16 x = S16_AT(a, 0x2E);
            u16 z = S16_AT(a, 0x36);
            u16 h;
            u16 g;

            S16_AT(a, 0x48) = x;
            h = D_800BF812;
            g = D_1F800210;
            S16_AT(a, 0x4C) = z;
            S16_AT(a, 0x58) = 0;
            S16_AT(a, 0x56) = g;
            S16_AT(a, 0x4A) = h;
        } else if (g_WaterHeight != 0) {
            S16_AT(a, 0x4A) = g_WaterHeight;
            S16_AT(a, 0x48) = S16_AT(a, 0x2E);
            S16_AT(a, 0x4C) = S16_AT(a, 0x36);
        } else {
            a[1] = 0;
        }
        if (a[1] != 0) {
            S16_AT(a, 0x4E) = 0x80 - ((S16_AT(a, 0x4A) - S16_AT(t, 0x32) - 0x78) >> 2);
            if (S16_AT(a, 0x4E) < 0) {
                S16_AT(a, 0x4E) = 0;
                a[1] = 0;
            } else if (S16_AT(a, 0x4E) > 0x80) {
                S16_AT(a, 0x4E) = 0x80;
            }
            S16_AT(a, 0x50) = 0x100 - ((S16_AT(a, 0x4A) - S16_AT(t, 0x32) - 0x78) >> 2);
            if (S16_AT(a, 0x50) < 0) {
                S16_AT(a, 0x50) = 0;
                a[1] = 0;
            } else if (S16_AT(a, 0x50) > 0x100) {
                S16_AT(a, 0x50) = 0x100;
            }
        }
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

extern u16 g_ButtonsPressedThisFrame;
extern u16 g_ScriptedButtonsPressed;
extern u16 g_ScriptedButtonsHeld;
extern u16 g_AttackButton;
static inline s32 inl_8010FC30(u8 *a) {
    s32 t;
    if (!(g_ButtonsPressedThisFrame & g_AttackButton)) {
        return 0;
    }
    t = func_8010D84C(a);
    if (t != 0) {
        if (t == 1) {
            a[0] = 3;
            a[4] = 4;
            a[5] = 0x25;
            a[6] = 0;
            g_ScriptedButtonsPressed = 0;
            g_ScriptedButtonsHeld = 0;
        }
        return 1;
    }
    return 0;
}
void func_8010FC30(u8 *a) {
    s16 v[6];
    s32 s, c;
    s32 t;
    u8 *p;
    u8 *n;
    switch (a[6]) {
    case 0:
        S16_AT(a, 0x44) = 0;
        if (a[0x165] != 0) {
            f_SetTombaAnimationIfChanged(a, 0x11, 4);
        } else {
            f_SetTombaAnimationIfChanged(a, 2, 4);
        }
        S16_AT(a, 0x14E) = 0;
        a[7] = 0;
        a[6]++;
    case 1:
    case 2:
    case 3:
        func_8010DAB4(a);
        func_8010D0B4(a);
        s = (rcos(S16_AT(a, 0x56)) * S16_AT(a, 0x44)) >> 4;
        c = rsin(S16_AT(a, 0x56)) * S16_AT(a, 0x44);
        S32_AT(a, 0x2C) += s;
        S32_AT(a, 0x34) -= c >> 4;
        g_ScratchVectorA_AreaSVec.x = 0;
        if ((u32)(a[0x29] - 2) >= 2) {
            g_ScratchVectorA_AreaSVec.y = U16_AT(a, 0x62);
            g_ScratchVectorA_AreaSVec.z = 0;
            func_8012EE08(a + 0x2C, &g_ScratchVectorA_AreaSVec, 0);
        }
        if (!inl_8010FC30(a)) {
            if (a[0x147] & 0x80) {
                if (g_ScriptedInteractionMode == 0) {
                    t = f_AdvanceActorSkeletalAnimation(a);
                    if (a[0x165] != 0) {
                        f_SetTombaAnimationIfChanged(a, 0x11, 2);
                    } else {
                        if (a[0x46] == 0x11) {
                            f_SetTombaAnimationIfChanged(a, 2, 2);
                        }
                        f_UpdateTombaIdleAnimationSequence(a, t);
                    }
                } else {
                    f_SetTombaAnimationIfChanged(a, 2, 4);
                    f_AdvanceActorSkeletalAnimation(a);
                }
            } else {
                a[5] = 1;
                a[6] = 0;
                f_UpdateTombaGroundMovementAnimation(a, 1);
                p = a + 0x2C;
                v[1] = S16_AT(p, 2);
                v[3] = S16_AT(p, 6) + U16_AT(a, 0x84);
                v[5] = S16_AT(p, 0xA);
                n = (u8 *)f_SpawnTransientEffectAtFixedPosition(0x35, v, -0x5A);
                if (n != 0) {
                    n[0x28] |= 0x80;
                }
            }
        }
        break;
    }
    func_8010DF90(a);
    if (a[0x29] != 0) {
        if (S16_AT(a, 0x50) > 0x1400) {
            f_PlaySoundEffect(3, 0, 0);
        }
        S16_AT(a, 0x50) = 0;
    } else {
        S16_AT(a, 0x50) += 0x800;
        if (S16_AT(a, 0x50) > 0x3000) {
            S16_AT(a, 0x50) = 0x3000;
        }
        S32_AT(a, 0x30) += S16_AT(a, 0x50) << 8;
    }
    if (a[5] == 0) {
        D_800BF81E = 1;
    }
}

static inline s32 inl_8010FF78(u8 *a) {
    s32 t;
    if (!(g_ButtonsPressedThisFrame & g_AttackButton)) {
        return 0;
    }
    t = func_8010D84C(a);
    if (t != 0) {
        if (t == 1) {
            a[0] = 3;
            a[4] = 4;
            a[5] = 0x25;
            a[6] = 0;
            g_ScriptedButtonsPressed = 0;
            g_ScriptedButtonsHeld = 0;
        }
        return 1;
    }
    return 0;
}
void func_8010FF78(u8 *a) {
    s16 v[6];
    s32 s, c;
    u8 *p;
    u8 *n;
    switch (a[6]) {
    case 0:
        S16_AT(a, 0x40) = 7;
        S16_AT(a, 0x42) = 0;
        a[7] = 0;
        a[6]++;
    case 1:
        func_8010DAB4(a);
        func_8010D0B4(a);
        f_UpdateTombaGroundMovementAnimation(a, 0);
        s = (rcos(S16_AT(a, 0x56)) * S16_AT(a, 0x44)) >> 4;
        c = rsin(S16_AT(a, 0x56)) * S16_AT(a, 0x44);
        S32_AT(a, 0x2C) += s;
        S32_AT(a, 0x34) -= c >> 4;
        g_ScratchVectorA_AreaSVec.x = 0;
        if ((u32)(a[0x29] - 2) >= 2) {
            g_ScratchVectorA_AreaSVec.y = U16_AT(a, 0x62);
            g_ScratchVectorA_AreaSVec.z = 0;
            func_8012EE08(a + 0x2C, &g_ScratchVectorA_AreaSVec, 0);
        }
        f_AdvanceActorSkeletalAnimation(a);
        if (!inl_8010FF78(a)) {
            if (a[0x149] == 2) {
                a[5] = 0;
                a[6] = 0;
                if (a[0x165] != 0) {
                    f_SetTombaAnimationIfChanged(a, 0x11, 4);
                } else {
                    f_SetTombaAnimationIfChanged(a, 2, 8);
                }
            }
        }
        if (a[0x149] == 4 && !(g_FrameCounter & 3)) {
            p = a + 0x2C;
            v[1] = S16_AT(p, 2);
            v[3] = S16_AT(p, 6) + U16_AT(a, 0x84);
            v[5] = S16_AT(p, 0xA);
            n = (u8 *)f_SpawnTransientEffectAtFixedPosition(0x35, v, -0x5A);
            if (n != 0) {
                n[0x28] |= 0x80;
            }
        }
        func_8010D6A8(a);
        func_8010DF90(a);
        if (a[0x29] != 0) {
            if (S16_AT(a, 0x50) > 0x1400) {
                f_PlaySoundEffect(3, 0, 0);
            }
            S16_AT(a, 0x50) = 0;
        } else {
            S16_AT(a, 0x50) += 0x800;
            if (S16_AT(a, 0x50) > 0x3000) {
                S16_AT(a, 0x50) = 0x3000;
            }
            S32_AT(a, 0x30) += S16_AT(a, 0x50) << 8;
        }
        if (a[5] == 1) {
            D_800BF81E = 1;
        }
        break;
    }
}

void func_8010DC3C();
void func_80110258(u8 *a)
{
    u8 *p;
    s32 k;

    k = a[6];
    switch (k) {
    case 0:
        p = func_8007AB20();
        if (p != NULL) {
            *(s16 *)(p + 0x2E) = S16_AT(a, 0x2E);
            *(s16 *)(p + 0x32) = S16_AT(a, 0x32);
            *(s16 *)(p + 0x36) = S16_AT(a, 0x36);
            *(s16 *)(p + 0x56) = S16_AT(a, 0x56);
            *(void **)(p + 0x1C) = func_8010DC3C;
            p[2] = 7;
        }
        a[0x146] = 1;
        a[6]++;
        f_SetTombaAnimationIfChanged(a, 0x99, 5);
        S16_AT(a, 0x40) = 0xD;
        break;
    case 1:
        f_AdvanceActorSkeletalAnimation(a);
        if (--S16_AT(a, 0x40) == 0) {
            a[0x146] = 2;
            S16_AT(a, 0x40) = 3;
            a[6]++;
            (*(u8 **)(a + 0x10))[0x2B] = k;
        }
        break;
    case 2:
        if (--S16_AT(a, 0x40) == 0) {
            if (g_ScriptedInteractionMode == 2) {
                g_ScriptedInteractionMode = 0;
            }
            a[0x146] = 0;
            a[5] = 0;
            a[6] = 0;
            a[7] = 0;
            f_SetTombaAnimationIfChanged(a, 2, 6);
        }
        break;
    }
}

static inline void inl_801103D8_fx(u8 *a) {
    s32 m;
    f_AdvanceActorSkeletalAnimation(a);
    m = g_FrameCounter;
    if (!(m & 7)) {
        if (m & 8) {
            f_PlaySoundEffect(0, -3, 0);
        } else {
            f_PlaySoundEffect(0, 5, 0);
        }
    }
}
static inline void inl_801103D8_go(u8 *a, s32 x, s32 y) {
    a[5] = 0;
    a[6] = 0;
    a[7] = 0;
    f_SetTombaAnimationIfChanged(a, x, y);
}
void func_801103D8(u8 *a) {
    u8 *b = PTR_AT(a, 0x10);
    s32 dx, dz;
    AreaSVec *v;
    switch (a[6]) {
    case 0:
        func_8010DAB4(a);
        func_8010D49C(a);
        if (S16_AT(a, 0x44) != 0) {
            if (b[3] == 0) {
                S16_AT(PTR_AT(b, 0xC0), 0xC) += S16_AT(a, 0x44) >> 5;
            }
            inl_801103D8_fx(a);
        }
        S16_AT(b, 0x56) = S16_AT(a, 0x56);
        dx = (rcos(S16_AT(a, 0x56)) * S16_AT(a, 0x44)) >> 4;
        dz = (rsin(S16_AT(a, 0x56)) * S16_AT(a, 0x44)) >> 4;
        v = &g_ScratchVectorA_AreaSVec;
        S32_AT(b, 0x2C) += dx;
        S32_AT(b, 0x34) -= dz;
        v->x = 0;
        v->y = S16_AT(b, 0x86) - S16_AT(b, 0x84);
        v->z = 0;
        func_8012EE08(b + 0x2C, v, 1);
        dx = (rcos(S16_AT(b, 0x56) + 0x800) * (S16_AT(a, 0x80) + S16_AT(b, 0x80) - 0x1E)) >> 12;
        dz = (rsin(S16_AT(b, 0x56) + 0x800) * (S16_AT(a, 0x80) + S16_AT(b, 0x80) - 0x1E)) >> 12;
        S16_AT(a, 0x2E) = S16_AT(b, 0x2E) + dx;
        S16_AT(a, 0x36) = S16_AT(b, 0x36) - dz;
        v->x = 0;
        if ((u32)(a[0x29] - 2) >= 2) {
            v->y = U16_AT(a, 0x62);
            v->z = 0;
            func_8012EE08(a + 0x2C, v, 0);
        }
        S16_AT(b, 0x2E) = S16_AT(a, 0x2E) - dx;
        S16_AT(b, 0x36) = S16_AT(a, 0x36) + dz;
        if (b[0xBF] == 2) {
            b[0] = 2;
            inl_801103D8_go(a, 2, 6);
        } else if (g_ButtonsPressedThisFrame & g_AttackButton) {
            b[0xBF] = 0;
            b[0] = 1;
            inl_801103D8_go(a, 2, 6);
        }
        break;
    case 1:
        dx = S16_AT(a, 0x7A) - S16_AT(b, 0x2E);
        dz = S16_AT(a, 0x7E) - S16_AT(b, 0x36);
        dx = (dx << 8) / 16;
        dz = (dz << 8) / 16;
        S16_AT(a, 0x4E) = dx;
        S16_AT(a, 0x52) = dz;
        S16_AT(a, 0x40) = 0x10;
        a[6]++;
        break;
    case 2:
        inl_801103D8_fx(a);
        if (b[3] == 0) {
            S16_AT(PTR_AT(b, 0xC0), 0xC) += 0x70;
        }
        S16_AT(b, 0x56) = S16_AT(a, 0x56);
        S32_AT(b, 0x2C) += S16_AT(a, 0x4E) << 8;
        S32_AT(b, 0x34) += S16_AT(a, 0x52) << 8;
        dx = (rcos(S16_AT(b, 0x56) + 0x800) * (S16_AT(a, 0x80) + S16_AT(b, 0x80) - 0x1E)) >> 12;
        dz = (rsin(S16_AT(b, 0x56) + 0x800) * (S16_AT(a, 0x80) + S16_AT(b, 0x80) - 0x1E)) >> 12;
        S16_AT(a, 0x2E) = S16_AT(b, 0x2E) + dx;
        S16_AT(a, 0x36) = S16_AT(b, 0x36) - dz;
        if (--S16_AT(a, 0x40) == 0) {
            b[0] = 5;
            b[0x5E] = 2;
            b[0xBF] = 0;
            b[6] = 0;
            g_ScriptedInteractionMode = 0;
            inl_801103D8_go(a, 2, 6);
        }
        break;
    }
}

extern u8 D_1F80027A;
extern u8 g_ItemUseState;
void func_80110850(u8 *a)
{
    u8 s;

    D_1F80027A = 1;
    a[0x17B] = 1;
    if (g_ItemUseState >= 3 && a[6] != 0) {
        f_UpdateTombaItemUseAndWarpAction();
        return;
    }
    s = a[6];
    switch (s) {
    case 0:
        g_SceneState[6] = 0;
        f_QueueItemMessage(g_SceneState[3], 1);
        if (g_SceneState[2] == 2) {
            a[0] |= 2;
        } else if (g_SceneState[2] == 3) {
            f_ResetTombaControlState(a);
            f_ConfigureTombaItemUsePresentation(a);
            return;
        }
        f_SetTombaAnimationIfChanged(a, 0x72, 0);
        a[6]++;
    case 1:
        if (f_AdvanceActorSkeletalAnimation(a) == 1) {
            a[6]++;
            f_SetTombaAnimationIfChanged(a, 0x73, 2);
        }
        break;
    case 2:
        if (f_AdvanceActorSkeletalAnimation(a) == 1) {
            if (g_ItemUseState == s) {
                a[5] = 0;
                a[6] = 0;
                a[7] = 0;
                a[0] &= 1;
                f_SetTombaAnimationIfChanged(a, 2, 5);
            } else {
                a[6]++;
            }
            g_SceneState[2] = 0;
            g_SceneState[6] = 1;
        }
        break;
    case 3:
        f_AdvanceActorSkeletalAnimation(a);
        break;
    }
}

typedef struct { s16 a, b, c; } T6;
extern s16 g_ScratchVectorA_s16Array[];
extern s32 rsin();
extern T6 D_80131C70_T6Array[];
extern T6 D_80131C58_T6Array[];
static inline s32 e3d8_probe(s32 *pos, u8 *a) {
    s16 *v = g_ScratchVectorA_s16Array;

    v[0] = 0;
    v[1] = S16_AT(a, 0x62);
    v[2] = 0;
    return func_8012F1BC(pos, v, 0);
}
void func_80110A30(u8 *a) {
    s16 *v;
    s32 c;
    s32 sn;
    s16 dx;
    s16 dz;
    T6 *t;
    u8 w;
    s32 ang = 0;

    switch (a[6]) {
    case 0:
        {
            s32 i;
            w = a[7];
            i = w & 0xF;
            if (w & 0x10) {
                t = &D_80131C70_T6Array[i];
            } else {
                t = &D_80131C58_T6Array[i];
            }
        }
        dz = t->b - U16_AT(a, 0x36);
        dx = t->a - U16_AT(a, 0x2E);
        S16_AT(a, 0x7A) = t->c;
        S16_AT(a, 0x7C) = ratan2(-dz, dx) & 0xFFF;
        a[6]++;
        S16_AT(a, 0x40) = 12;
        S16_AT(a, 0x4E) = (dx << 8) / 12;
        S16_AT(a, 0x52) = (dz << 8) / 12;
        f_SetTombaAnimationIfChanged(a, 8, 3);
        break;
    case 1:
        f_AdvanceActorSkeletalAnimation(a);
        S16_AT(a, 0x56) = f_StepWrappedAngleToward(S16_AT(a, 0x7C), S16_AT(a, 0x56), 0x100);
        S32_AT(a, 0x2C) += S16_AT(a, 0x4E) << 8;
        S32_AT(a, 0x34) += S16_AT(a, 0x52) << 8;
        if (--S16_AT(a, 0x40) == 0) {
            a[6]++;
            f_SetTombaAnimationIfChanged(a, 2, 6);
        }
        break;
    case 2:
        f_AdvanceActorSkeletalAnimation(a);
        {
        s16 r;
        r = f_StepWrappedAngleToward(S16_AT(a, 0x7A), S16_AT(a, 0x56), 0x100);
        S16_AT(a, 0x56) = r;
        ang = S16_AT(a, 0x7A);
        if (r == ang) {
            if (a[7] & 0x10) {
                s32 q = ang;
                __asm__("" : "+r"(q));
                a[0x29] = 0;
                g_WaterHeight = 0;
                S16_AT(a, 0x32) += 0x40;
                {
                    s32 cc = (rcos(q + 0x800) * 110) >> 12;
                    s32 ss = rsin(S16_AT(a, 0x7A) + 0x800);
                    S16_AT(a, 0x2E) += cc;
                    S16_AT(a, 0x36) -= (ss * 110) >> 12;
                }
                f_SetTombaAnimationIfChanged(a, 0x42, 4);
            } else {
                f_SetTombaAnimationIfChanged(a, 0x41, 4);
                S16_AT(a, 0x40) = 0x10;
            }
            a[6]++;
        }
        }
        break;
    case 3:
        f_AdvanceActorSkeletalAnimation(a);
        if (a[7] & 0x10) {
            S16_AT(a, 0x32) += 0x14;
            a[0x29] = e3d8_probe((s32 *)(a + 0x2C), a);
            if (a[0x29] != 0) {
                a[6]++;
                f_SetTombaAnimationIfChanged(a, 2, 2);
                g_WaterHeight = g_GroundHeight;
                a[0x29] &= 1;
                if (a[0x29] != 0) {
                    a[0x29] |= 0x80;
                }
            }
        } else {
            S16_AT(a, 0x32) -= 0x14;
            if (S16_AT(a, 0x40) == 0) {
                { s32 q; s32 sn;
                q = (rcos(S16_AT(a, 0x7A)) * 300) >> 12;
                sn = rsin(S16_AT(a, 0x7A));
                v = g_ScratchVectorA_s16Array;
                v[0] = q; 
                v[1] = 0;
                v[2] = -(sn * 300) >> 12;
                if (func_8012F480((s32 *)(a + 0x2C), v) == 0) {
                    a[6] = 6;
                    f_SetTombaAnimationIfChanged(a, 0x19, 2);
                }
                }
            } else {
                S16_AT(a, 0x40)--;
            }
        }
        if (!(g_FrameCounter & 3)) {
            f_PlaySoundEffect(5, 3, -0x3C);
        }
        break;
    case 4:
        f_AdvanceActorSkeletalAnimation(a);
        S16_AT(a, 0x56) = f_StepWrappedAngleToward((s16)(U16_AT(a, 0x7A) + 0x800), S16_AT(a, 0x56), 0x100);
        if (S16_AT(a, 0x56) == ((S16_AT(a, 0x7A) + 0x800) & 0xFFF)) {
            a[4] = 4;
            a[5] = 0x24;
            a[6] = 0;
        }
        break;
    case 6:
        if (S16_AT(a, 0x17E) >= 0) {
            S16_AT(a, 0x32) -= 0x30;
        } else {
            S16_AT(a, 0x32) -= 0x18;
        }
        f_AdvanceActorSkeletalAnimation(a);
        if (U16_AT(*(u8 **)(a + 0x38), 2) >= 2) {
            S16_AT(a, 0x44) = 0x1000;
            a[0x145] = 1;
            S16_AT(a, 0x4A) = 0;
            a[6]++;
        }
        break;
    case 7:
        c = (rcos(S16_AT(a, 0x56)) * S16_AT(a, 0x44)) >> 4;
        sn = (rsin(S16_AT(a, 0x56)) * S16_AT(a, 0x44)) >> 4;
        S32_AT(a, 0x2C) += c;
        S32_AT(a, 0x34) -= sn;
        S16_AT(a, 0x4A) += 0x580;
        if (S16_AT(a, 0x4A) > 0) {
            a[0x145] = 2;
            a[6]++;
        }
        S32_AT(a, 0x30) += S16_AT(a, 0x4A) << 8;
        f_AdvanceActorSkeletalAnimation(a);
        break;
    case 8:
        c = (rcos(S16_AT(a, 0x56)) * S16_AT(a, 0x44)) >> 4;
        sn = (rsin(S16_AT(a, 0x56)) * S16_AT(a, 0x44)) >> 4;
        S32_AT(a, 0x2C) += c;
        S32_AT(a, 0x34) -= sn;
        S16_AT(a, 0x4A) += 0x360;
        if (S16_AT(a, 0x4A) > 0x3000) {
            S16_AT(a, 0x4A) = 0x3000;
        }
        S32_AT(a, 0x30) += S16_AT(a, 0x4A) << 8;
        f_AdvanceActorSkeletalAnimation(a);
        a[0x29] = e3d8_probe((s32 *)(a + 0x2C), a);
        if (a[0x29] != 0) {
            f_PlaySoundEffect(3, 0, 0);
            a[4] = 4;
            a[5] = 0x24;
            a[6] = 0;
            g_WaterHeight = g_GroundHeight;
            a[0x29] &= 1;
            if (a[0x29] != 0) {
                a[0x29] |= 0x80;
            }
        }
        break;
    }
}

static inline s32 probe_10f8(s32 *pos, u8 *a) {
    s16 *v = g_ScratchVectorA;

    v[0] = 0;
    v[1] = S16_AT(a, 0x62);
    v[2] = 0;
    return func_8012F1BC(pos, v, 0);
}
void func_801110F8(u8 *a) {
    s16 dx, dz;
    s32 q;
    s16 *t;

    f_AdvanceActorSkeletalAnimation(a);
    switch (a[6]) {
    case 0:
        t = D_80131C88;
        dz = t[2] - U16_AT(a, 0x36);
        dx = t[0] - U16_AT(a, 0x2E);
        S16_AT(a, 0x7A) = t[3];
        S16_AT(a, 0x7C) = ratan2(-dz, dx) & 0xFFF;
        q = dx << 8;
        if (q < 0) {
            q += 7;
        }
        q >>= 3;
        S16_AT(a, 0x52) = (dz << 8) / 8;
        S16_AT(a, 0x4E) = q;
        S16_AT(a, 0x40) = 8;
        a[6]++;
        f_SetTombaAnimationIfChanged(a, 8, 3);
        break;
    case 1:
        S16_AT(a, 0x56) = f_StepWrappedAngleToward(S16_AT(a, 0x7C), S16_AT(a, 0x56), 0x100);
        S32_AT(a, 0x2C) += S16_AT(a, 0x4E) << 8;
        S32_AT(a, 0x34) += S16_AT(a, 0x52) << 8;
        if (--S16_AT(a, 0x40) == 0) {
            a[6]++;
            f_SetTombaAnimationIfChanged(a, 2, 6);
        }
        break;
    case 2:
    case 10:
        S16_AT(a, 0x56) = f_StepWrappedAngleToward(S16_AT(a, 0x7A), S16_AT(a, 0x56), 0x100);
        if (S16_AT(a, 0x56) == S16_AT(a, 0x7A)) {
            a[6]++;
        }
        break;
    case 3:
        f_SetTombaAnimationIfChanged(a, 0x14, 3);
        S16_AT(a, 0x44) = 0x2000;
        S16_AT(a, 0x4A) = -0x3000;
        a[0x29] = 0;
        a[6]++;
        g_WaterHeight = 0;
        break;
    case 4:
        {
            s32 c = (rcos(S16_AT(a, 0x56)) * S16_AT(a, 0x44)) >> 4;
            s32 sn = (rsin(S16_AT(a, 0x56)) * S16_AT(a, 0x44)) >> 4;
            S32_AT(a, 0x2C) += c;
            S32_AT(a, 0x34) -= sn;
        }
        S16_AT(a, 0x4A) += 0x360;
        if (S16_AT(a, 0x4A) > 0x3000) {
            S16_AT(a, 0x4A) = 0x3000;
        }
        S32_AT(a, 0x30) += S16_AT(a, 0x4A) << 8;
        if (S16_AT(a, 0x36) >= 0x3447) {
            f_SetTombaAnimationIfChanged(a, 0x29, 4);
            f_PlaySoundEffect(5, 0, 0);
            S16_AT(a, 0x40) = 6;
            a[6]++;
        }
        break;
    case 5:
    case 12:
        if (--S16_AT(a, 0x40) == 0) {
            a[6]++;
        }
        break;
    case 6:
        if (!(g_FrameCounter & 3)) {
            f_PlaySoundEffect(0x27, -3, -0x46);
        }
        f_SetTombaAnimationIfChanged(a, 0x3D, 0);
        S16_AT(a, 0x32) += 0x14;
        if (S16_AT(a, 0x32) >= -0xA8B) {
            S16_AT(a, 0x6A) = 0x200C;
            if (S16_AT(a, 0x32) >= -0x7CF) {
                S16_AT(a, 0x32) = -0x7D0;
            }
        }
        break;
    case 7:
        if (!(g_FrameCounter & 3)) {
            f_PlaySoundEffect(0x27, -3, -0x46);
        }
        f_SetTombaAnimationIfChanged(a, 0x3D, 0);
        S16_AT(a, 0x32) += 0x14;
        if (S16_AT(a, 0x32) >= -0x707) {
            a[0x29] = probe_10f8((s32 *)(a + 0x2C), a);
            if (a[0x29] != 0) {
                a[6]++;
                f_SetTombaAnimationIfChanged(a, 2, 2);
                f_PlaySoundEffect(3, 0, 0);
                g_WaterHeight = g_GroundHeight;
                a[0x29] &= 1;
                if (a[0x29] != 0) {
                    a[0x29] |= 0x80;
                }
            }
        }
        break;
    case 8:
        S16_AT(a, 0x56) = f_StepWrappedAngleToward((s16)(U16_AT(a, 0x7A) + 0x800), S16_AT(a, 0x56), 0x100);
        if (S16_AT(a, 0x56) == ((S16_AT(a, 0x7A) + 0x800) & 0xFFF)) {
            a[4] = 4;
            a[5] = 0x24;
            a[6] = 0;
        }
        break;
    case 9:
        t = D_80131C90;
        dz = t[2] - U16_AT(a, 0x36);
        dx = t[0] - U16_AT(a, 0x2E);
        S16_AT(a, 0x7A) = ratan2(-dz, dx) & 0xFFF;
        a[6]++;
        break;
    case 11:
        {
            s32 c = (rcos(S16_AT(a, 0x56)) * 100) >> 12;
            s32 sn = rsin(S16_AT(a, 0x56));
            t = D_80131C90;
            S16_AT(a, 0x2E) = t[0] - c;
            S16_AT(a, 0x36) = t[2] + ((sn * 100) >> 12);
        }
        f_SetTombaAnimationIfChanged(a, 0x29, 4);
        f_PlaySoundEffect(5, 0, 0);
        S16_AT(a, 0x40) = 4;
        a[6]++;
        break;
    case 13:
        if (!(g_FrameCounter & 3)) {
            f_PlaySoundEffect(0x27, -3, -0x46);
        }
        f_SetTombaAnimationIfChanged(a, 0x34, 0);
        S16_AT(a, 0x32) -= 0x14;
        if (S16_AT(a, 0x32) < -0x8FC) {
            S16_AT(a, 0x6A) = 0x200C;
            if (S16_AT(a, 0x32) < -0xB54) {
                S16_AT(a, 0x32) = -0xB54;
            }
        }
        break;
    case 14:
        if (!(g_FrameCounter & 3)) {
            f_PlaySoundEffect(0x27, -3, -0x46);
        }
        f_SetTombaAnimationIfChanged(a, 0x34, 0);
        S16_AT(a, 0x32) -= 0x14;
        if (S16_AT(a, 0x32) < -0x10C7) {
            f_SetTombaAnimationIfChanged(a, 0x14, 3);
            S16_AT(a, 0x44) = 0x2000;
            S16_AT(a, 0x4A) = -0x2000;
            S16_AT(a, 0x56) = 0x400;
            a[6]++;
        }
        break;
    case 15:
        {
            s32 c = (rcos(S16_AT(a, 0x56)) * S16_AT(a, 0x44)) >> 4;
            s32 sn = (rsin(S16_AT(a, 0x56)) * S16_AT(a, 0x44)) >> 4;
            S32_AT(a, 0x2C) += c;
            S32_AT(a, 0x34) -= sn;
        }
        S16_AT(a, 0x4A) += 0x360;
        if (S16_AT(a, 0x4A) > 0x3000) {
            S16_AT(a, 0x4A) = 0x3000;
        }
        S32_AT(a, 0x30) += S16_AT(a, 0x4A) << 8;
        if (S16_AT(a, 0x32) >= -0x1053) {
            a[0x29] = probe_10f8((s32 *)(a + 0x2C), a);
            if (a[0x29] != 0) {
                S16_AT(a, 0x40) = 0xA;
                a[6]++;
                f_SetTombaAnimationIfChanged(a, 0x16, 6);
                f_PlaySoundEffect(3, 0, 0);
                g_WaterHeight = g_GroundHeight;
                a[0x29] &= 1;
                if (a[0x29] != 0) {
                    a[0x29] |= 0x80;
                }
            }
        }
        break;
    case 16:
        if (--S16_AT(a, 0x40) == 0) {
            a[5] = 0;
            a[6] = 0;
            a[7] = 0;
            f_SetTombaAnimationIfChanged(a, 2, 4);
        }
        break;
    }
}

extern u16 g_DashButton;
/* Circus-specific Tomba action router used by restricted/scripted movement states. */
void f_UpdateCircusRestrictedTombaActionState(u8 *a) {
    u8 *o;
    if ((g_ButtonsHeld & g_DashButton) || (a[0x174] & 0x30)) {
        a[0x165] = 1;
    } else {
        a[0x165] = 0;
    }
    switch (a[5]) {
    case 0x0:
        func_8010FC30(a);
        if (g_ScriptedInteractionMode != 0 && a[5] == 0) {
            a[0] = 3;
            g_TombaCutsceneControl = 1;
            a[4] = 4;
            g_ScriptedButtonsPressed_s16 = 0;
            g_ScriptedButtonsHeld_s16 = 0;
        }
        break;
    case 0x1:
        func_8010FF78(a);
        break;
    case 0x2:
        func_801103D8(a);
        if (g_ScriptedInteractionMode != 0 && a[5] == 2) {
            a[0] = 3;
            g_TombaCutsceneControl = 1;
            a[4] = 4;
            g_ScriptedButtonsPressed_s16 = 0;
            g_ScriptedButtonsHeld_s16 = 0;
        }
        break;
    case 0x3:
        func_80110258(a);
        break;
    case 0x4:
        o = *(u8 **)(a + 0x10);
        switch (a[6]) {
        case 0:
            o[0x2B] = 1;
            a[6]++;
            g_TombaCutsceneControl = 1;
        case 1:
            f_AdvanceActorSkeletalAnimation(a);
            if (g_ScriptedInteractionMode == 0) {
                g_TombaCutsceneControl = 0;
                a[0x180] = 0x14;
                a[4] = 1;
                a[5] = 0;
                a[6] = 0;
                a[7] = 0;
                f_SetTombaAnimationIfChanged(a, 2, 6);
            }
            break;
        }
        if (g_ScriptedInteractionMode != 0) {
            a[0] = 3;
            a[4] = 4;
            g_ScriptedButtonsPressed_s16 = 0;
            g_ScriptedButtonsHeld_s16 = 0;
        }
        break;
    case 0x6:
        func_80110A30(a);
        break;
    case 0x7:
        func_801110F8(a);
        break;
    case 0x11:
        f_UpdateTombaEquipmentChangeAction(a);
        break;
    case 0x12:
        func_80110850(a);
        if (g_ScriptedInteractionMode != 0) {
            a[0] = 3;
            a[4] = 4;
            g_ScriptedButtonsPressed_s16 = 0;
            g_ScriptedButtonsHeld_s16 = 0;
        }
        break;
    case 0x38:
        func_8010E244(a);
        break;
    case 0x39:
        func_8010E448(a);
        break;
    case 0x3A:
        f_UpdateTombaClothesTransformationAction(a);
        break;
    case 0x1B:
        f_UpdateTombaEvilPigRobePower(a);
        break;
    case 0x1F:
        func_8010E864(a);
        break;
    case 0x29:
        func_8010F28C(a);
        if (g_ScriptedInteractionMode != 0) {
            a[0] = 3;
            a[4] = 4;
            g_ScriptedButtonsPressed_s16 = 0;
            g_ScriptedButtonsHeld_s16 = 0;
        }
        break;
    }
}

extern u8 g_UsingItem;
extern s16 D_800E7EFE;
#define TAIL if (g_ScriptedInteractionMode == 0) { a[5] = 0x20; a[6] = 0; } return
static inline void inl_8010F948(u8 *a)
{
    u8 *o = *(u8 **)(a + 0x10);

    switch (a[6]) {
    case 0:
        o[0x2B] = 1;
        a[6]++;
        g_TombaCutsceneControl = 1;
    case 1:
        f_AdvanceActorSkeletalAnimation(a);
        if (g_ScriptedInteractionMode == 0) {
            g_TombaCutsceneControl = 0;
            a[0x180] = 0x14;
            a[4] = 1;
            a[5] = 0;
            a[6] = 0;
            a[7] = 0;
            f_SetTombaAnimationIfChanged(a, 2, 6);
        }
        break;
    }
}
/* Main Circus Village Tomba action-state router, including overlay action states 0x20 through 0x28. */
void f_UpdateCircusTombaActionState(u8 *a) {
    s32 k;

    switch (a[5]) {
    case 0x0:
        func_8010FC30(a);
        TAIL;
    case 0x1:
        func_8010FF78(a);
        return;
    case 0x2:
        func_801103D8(a);
        if (g_ScriptedInteractionMode == 0) {
            g_TombaCutsceneControl = 0;
            a[4] = 1;
        }
        return;
    case 0x3:
        func_80110258(a);
        return;
    case 0x4:
        inl_8010F948(a);
        return;
    case 0x6:
        func_80110A30(a);
        return;
    case 0x7:
        func_801110F8(a);
        return;
    case 0x11:
        f_UpdateTombaEquipmentChangeAction(a);
        return;
    case 0x12:
        func_80110850(a);
        TAIL;
    case 0x38:
        func_8010E244(a);
        return;
    case 0x39:
        func_8010E448(a);
        return;
    case 0x3A:
        f_UpdateTombaClothesTransformationAction(a);
        return;
    case 0x1B:
        f_UpdateTombaEvilPigRobePower(a);
        if (g_UsingItem != 0) {
            return;
        }
        g_ScriptedInteractionMode = 0;
        a[5] = 0x20; a[6] = 0; return;
    case 0x1E:
        func_8010E728(a);
        TAIL;
    case 0x1F:
        func_8010E864(a);
        TAIL;
    case 0x20:
        switch (a[6]) {
        case 0:
            f_SetTombaAnimationIfChanged(a, 2, 6);
            a[6]++;
        case 1:
            g_TombaCutsceneControl = 0;
            a[0x180] = 0x14;
            a[0] = 3;
            a[4] = 1;
            a[5] = 0;
            a[6] = 0;
            a[7] = 0;
            break;
        }
        f_AdvanceActorSkeletalAnimation(a);
        fall_step(a);
        return;
    case 0x21:
        switch (a[6]) {
        case 0:
            a[6]++;
        case 1:
            f_AdvanceActorSkeletalAnimation(a);
            g_TombaCutsceneControl = 1;
            break;
        }
        TAIL;
    case 0x22:
        switch (a[6]) {
        case 0:
            g_TombaCutsceneControl = 0;
            a[6]++;
        case 1:
            if (f_AdvanceActorSkeletalAnimation(a) == 1) {
                g_TombaCutsceneControl = 1;
            }
            if ((s32)D_1F800184 == 1) {
                S16_AT(a, 0x50) = 0;
                S16_AT(a, 0x4A) = 0;
            } else {
                fall_step(a);
            }
            break;
        }
        TAIL;
    case 0x23:
        S16_AT(a, 0x58) = 0;
        g_TombaCutsceneControl = 0;
        a[5] = 0x1E;
        a[6]++;
        func_8010E728(a);
        return;
    case 0x24:
        func_8010EEB8(a);
        return;
    case 0x25:
        func_8010F08C(a);
        return;
    case 0x26:
        switch (a[6]) {
        case 0:
            g_TombaCutsceneControl = 0;
            a[6]++;
        case 1:
            if (f_AdvanceActorSkeletalAnimation(a) == 1) {
                f_SetTombaAnimationIfChanged(a, 2, 4);
                g_TombaCutsceneControl = 1;
            }
            if ((s32)D_1F800184 == 1) {
                S16_AT(a, 0x50) = 0;
                S16_AT(a, 0x4A) = 0;
            } else {
                fall_step(a);
            }
        }
        TAIL;
    case 0x27:
        f_AdvanceActorSkeletalAnimation(a);
        if (S16_AT(a, 0x44) == 0) {
            k = 2;
        } else {
            k = 4;
            if ((u16)(g_FrameCounter % 7) == 0) {
                f_PlaySoundEffect(0, 5, 0);
            }
        }
        f_SetTombaAnimationIfChanged(a, k, 2);
        fall_step(a);
        TAIL;
    case 0x28:
        f_AdvanceActorSkeletalAnimation(a);
        if (g_GameplayPhase == 5 && a[6] == 0) {
            if (g_GameState.area == 7) {
                S16_AT(a, 0x32) += 0xA;
            }
            if (((s32 (*)())func_8010DF90)(a) != 0) {
                a[6]++;
                D_800E7EFE = 1;
            }
        }
        TAIL;
    case 0x29:
        func_8010F28C(a);
        TAIL;
    default:
        return;
    }
}

extern u8 g_InteriorTransitionGate;
void func_80112220(u8 *a) {
    u16 held;
    u16 pad;

    switch (a[4]) {
    case 0:
        f_InitializeTombaPlayerActor(a, 0);
        break;
    case 1:
        held = g_ButtonsPressedThisFrame;
        pad = g_ButtonsHeld;
        if (g_InteriorTransitionGate != 0 || g_ScriptedInteractionMode != 0) {
            g_ButtonsPressedThisFrame = 0;
            g_ButtonsHeld = 0;
            if (g_ControllerTypeId.type == 7) {
                g_ControllerTypeId.x = 0;
                g_ControllerTypeId.y = 0;
            }
        }
        f_UpdateCircusRestrictedTombaActionState(a);
        func_800597AC(a);
        g_ButtonsPressedThisFrame = held;
        g_ButtonsHeld = pad;
        break;
    case 2:
    case 3:
        break;
    case 4:
        held = g_ButtonsPressedThisFrame;
        pad = g_ButtonsHeld;
        if (g_ScriptedInteractionMode == 0) {
            g_ButtonsPressedThisFrame = 0;
            g_ButtonsHeld = 0;
        } else {
            g_ButtonsPressedThisFrame = g_ScriptedButtonsPressed;
            g_ButtonsHeld = g_ScriptedButtonsHeld;
        }
        if (g_ControllerTypeId.type == 7) {
            g_ControllerTypeId.x = 0;
            g_ControllerTypeId.y = 0;
        }
        f_UpdateCircusTombaActionState(a);
        func_800597AC(a);
        g_ButtonsPressedThisFrame = held;
        g_ButtonsHeld = pad;
        break;
    }
}

void func_8011237C(u8 *a)
{
    u8 *o = *(u8 **)(a + 0x10);

    switch (a[6]) {
    case 0:
        o[0x2B] = 1;
        a[6]++;
        g_TombaCutsceneControl = 1;
    case 1:
        f_AdvanceActorSkeletalAnimation(a);
        if (g_ScriptedInteractionMode == 0) {
            g_TombaCutsceneControl = 0;
            a[0x180] = 0x14;
            a[4] = 1;
            a[5] = 0;
            a[6] = 0;
            a[7] = 0;
            f_SetTombaAnimationIfChanged(a, 2, 6);
        }
        break;
    }
}

extern u8 g_AreaSection;
extern s16 D_1F8001C6;
extern s32 D_1F800184_s32_2;
extern u8 *g_CurrentCooperativeWorker_s8Array;
u8 *func_80115334(void);
u8 *f_SpawnLinkedActorShadow();
void func_8010F954();
void func_80112428(u8 *a) {
    s32 n;
    u8 *t;
    func_80115334();
    a[1] = 1;
    *(s16 *)(a + 0x6A) = 0;
    n = g_AreaSection;
    D_1F8001C6 = 0;
    if (n == 3) {
        g_SceneState[0xE] = 1;
        D_1F800184_s32_2 = 0;
        D_1F8001C6 = 0;
        f_ResetTombaControlState(a);
        a[4] = 4;
        *(s16 *)(a + 0x56) = 0x400;
        t = g_CurrentCooperativeWorker_s8Array;
        *(s16 *)(t + 0x4C) = 4;
        *(s16 *)(t + 0x4E) = n;
        g_SceneState[0x10] = 2;
    } else {
        *(s16 *)(a + 0x56) = 0;
    }
    *(s16 *)(a + 0x58) = 0;
    *(s16 *)(a + 0x172) = 0;
    f_SetTombaAnimationIfChanged(a, 2, 0);
    t = f_SpawnLinkedActorShadow(a);
    if (t != 0) {
        *(void **)(t + 0x1C) = func_8010F954;
    }
}

typedef struct { s16 a, x, b, y, c, z; } Sc2508;
extern u8 *D_80131D88[];
extern u8 g_CurrentInterior;
extern u8 g_CameraState_u8Array[];
extern Sc2508 g_Camera_Sc2508;
extern u16 D_80131E0C[][3];
extern u16 D_80131E18[];
extern s16 D_80131DBC[][3];
void func_80112508(void)
{
    u8 *t = g_Tomba;
    u8 *e;
    u8 *g;
    u8 *p;
    u32 o;
    u16 v;
    u16 x, y, z, w;

    o = U16_AT(t, 0x6A) & 0xF0;
    p = D_80131D88[g_CurrentInterior];
    p = p + (o >> 1);
    U16_AT(t, 0x2E) = U16_AT(p, 0);
    e = g_CameraState_u8Array;
    if (S16_AT(t, 0x17E) < 0) {
        U16_AT(t, 0x32) = U16_AT(p, 2) + 0x46;
    } else {
        U16_AT(t, 0x32) = U16_AT(p, 2);
    }
    D_1F800184_s32_2 = 0;
    D_1F8001C6 = 0;
    g = g_SceneState;
    v = U16_AT(p, 4);
    U16_AT(t, 0x36) = v;
    v = U16_AT(p, 6);
    MEMBER_AT(u8, g, 0xE) = 1;
    MEMBER_AT(u8, e, 2) = 2;
    MEMBER_AT(u8, e, 3) = 0;
    U16_AT(t, 0x56) = v;
    if (MEMBER_AT(u8, g, 0xF) == 0xA) {
        g_Camera_Sc2508.x = D_80131E0C[t[0x6A] >> 5][0];
        g_Camera_Sc2508.y = D_80131E0C[t[0x6A] >> 5][1];
        g_Camera_Sc2508.z = D_80131E0C[t[0x6A] >> 5][2];
        f_ResetTombaControlState(t);
        t[5] = 0x24;
        t[6] = 0;
    } else if (MEMBER_AT(u8, g, 0xF) == 0xC) {
        t[5] = 7;
        t[6] = 7;
        t[7] = 0;
        t[0x29] = 0;
        g_WaterHeight = 0;
        U16_AT(t, 0x6A) = 0;
        g_Camera_Sc2508.x = D_80131E18[0];
        g_Camera_Sc2508.y = D_80131E18[1];
        g_Camera_Sc2508.z = D_80131E18[2];
        U16_AT(t, 0x7A) = U16_AT(t, 0x56);
    } else {
        if (D_80131DBC[MEMBER_AT(u8, g, 0xF)][0] != 0) {
                g_Camera_Sc2508.x = D_80131DBC[MEMBER_AT(u8, g, 0xF)][0];
            g_Camera_Sc2508.y = D_80131DBC[MEMBER_AT(u8, g, 0xF)][1];
            g_Camera_Sc2508.z = D_80131DBC[MEMBER_AT(u8, g, 0xF)][2];
        }
        f_ResetTombaControlState(t);
        t[5] = 0x24;
        if (MEMBER_AT(u8, g, 0xF) != 9) {
            t[6] = 0;
        } else {
            t[6] = 5;
        }
    }
    f_SnapCameraPositionAndRebuildView(e, t + 0x2C);
}

extern u8 g_SceneState_u8Array[];
extern u16 *D_80131D88_u16PtrArray[];
extern void func_80113394();
void func_80112770(void)
{
    u8 *t = g_Tomba;
    u8 *cam;
    u16 *p;
    u8 *g;
    u16 k;
    s32 r;
    s32 i;
    u16 rs_l6;

    g = g_SceneState_u8Array;
    t[0x16B] = 0;
    g[0xE] = 0;
    D_1F800184 = NULL;
    {u16 *q; u32 j;
    p = D_80131D88_u16PtrArray[g[0xF]];
    j = U16_AT(t, 0x6A) & 0xF0;
    q = p + 4;
    p = (u16 *)((u8 *)q + (j >> 1));}
    U16_AT(t, 0x2E) = p[0];
    cam = g_CameraState_u8Array;
    if (S16_AT(t, 0x17E) < 0) {
        U16_AT(t, 0x32) = p[1] + 0x46;
    } else {
        U16_AT(t, 0x32) = p[1];
    }
    k = p[2];
    D_1F8001C6 = 0;
    U16_AT(t, 0x36) = k;
    __asm__ volatile("");
    rs_l6 = p[3];
    cam[2] = 3;
    cam[3] = 0;
    U16_AT(t, 0x56) = rs_l6;
    if (g_CurrentInterior == 0xC) {
        t[5] = 7;
        t[6] = 0xE;
        t[7] = 0;
        U16_AT(t, 0x6A) = 0;
        t[0x29] = 0;
        g_WaterHeight = 0;
        U16_AT(t, 0x7A) = U16_AT(t, 0x56);
    } else {
        f_ResetTombaControlState(t);
        t[5] = 0x24;
        t[6] = 0;
    }
    U16_AT(cam, 0xA) = 0x178;
    *(s32 *)(cam + 0x58) = 0;
    r = U16_AT(t, 0x56);
    U16_AT(cam, 0x52) = r + 0x800;
    func_80113394(cam, (r + 0x1000) & 0xFFF);
    f_SnapCameraPositionAndRebuildView(cam, t + 0x2C);
}

void func_801128BC(void)
{
    u8 *t = g_Tomba;
    u8 *cam;
    u16 *p;
    u8 *g;
    u16 k;
    s32 r;
    u16 rs_l6;

    g = g_SceneState_u8Array;
    t[0x16B] = 0;
    g[0xE] = 0;
    D_1F800184 = NULL;
    {u16 *q; u32 j;
    p = D_80131D88_u16PtrArray[g[0xF]];
    j = U16_AT(t, 0x6A) & 0xF0;
    q = p + 4;
    p = (u16 *)((u8 *)q + (j >> 1));}
    U16_AT(t, 0x2E) = p[0];
    cam = g_CameraState_u8Array;
    if (S16_AT(t, 0x17E) < 0) {
        U16_AT(t, 0x32) = p[1] + 0x46;
    } else {
        U16_AT(t, 0x32) = p[1];
    }
    U16_AT(t, 0x36) = p[2];
    __asm__ volatile("");
    D_1F8001C6 = 0;
    U16_AT(t, 0x56) = p[3];
    t[1] = 0;
    cam[2] = 1;
    cam[3] = 0;
    f_ResetTombaControlState(t);
    U16_AT(cam, 0xA) = 0x178;
    *(s32 *)(cam + 0x58) = 0;
    r = U16_AT(t, 0x56);
    U16_AT(cam, 0x52) = r + 0x800;
}

s32 func_801129A8(s32 arg0, s32 arg1, s32 arg2) {
    s32 var_v0;
    s16 temp_a0;

    temp_a0 = (arg0 - arg1) & 0xFFF;
    if (temp_a0 == 0) {
        return arg1 & 0xFFF;
    }
    if ((u32)temp_a0 < 0x800) {
        if ((s32) temp_a0 >= 0x100) {
            if (arg2 == 0) {
                var_v0 = arg1 + 0x10;
            } else {
                var_v0 = arg1 + (arg2 << 5);
            }
        } else if ((s32) temp_a0 >= 0x30) {
            if (arg2 == 0) {
                var_v0 = arg1 + 8;
            } else {
                var_v0 = arg1 + (arg2 * 8);
            }
        } else if ((s32) temp_a0 >= 0x20) {
            if (arg2 == 0) {
                var_v0 = arg1 + 4;
            } else {
                var_v0 = arg1 + (arg2 * 4);
            }
        } else if ((s32) temp_a0 >= 0x10) {
            if (arg2 == 0) {
                var_v0 = arg1 + 2;
            } else {
                var_v0 = arg1 + (arg2 * 2);
            }
        } else {
            var_v0 = arg1 + 1;
        }
    } else if ((s32) temp_a0 < 0xF01) {
        if (arg2 == 0) {
            var_v0 = arg1 - 0x10;
        } else {
            var_v0 = arg1 - (arg2 << 5);
        }
    } else if ((s32) temp_a0 < 0xFD1) {
        if (arg2 == 0) {
            var_v0 = arg1 - 8;
        } else {
            var_v0 = arg1 - (arg2 * 8);
        }
    } else if ((s32) temp_a0 < 0xFE1) {
        if (arg2 == 0) {
            var_v0 = arg1 - 4;
        } else {
            var_v0 = arg1 - (arg2 * 4);
        }
    } else if ((s32) temp_a0 < 0xFF1) {
        if (arg2 == 0) {
            var_v0 = arg1 - 2;
        } else {
            var_v0 = arg1 - (arg2 * 2);
        }
    } else {
        var_v0 = arg1 - 1;
    }
    return var_v0 & 0xFFF;
}

extern u8 g_Camera[];
extern s16 g_CameraDistance;
extern u8 g_InsideWeaponlessInterior;
void func_80112B1C(u8 *a, u8 *b, s32 ang) {
    s32 an = ang & 0xFFF;
    s16 r;
    s16 x, z;
    s32 v, w;
    u8 *c;
    s32 a2;
    s16 len;

    if (a[0x64] == 1) {
        if (g_InsideWeaponlessInterior != 0) {
            r = (u32)-(rcos(S16_AT(a, 0x6E)) * -S16_AT(a, 0x6C)) >> 12;
        } else {
            r = (u32)-(rcos(S16_AT(a, 0xA)) * -S16_AT(a, 0x6C)) >> 12;
        }
    } else {
        r = (u32)-(rcos(S16_AT(a, 0xA)) * (g_CameraDistance + S32_AT(a, 0x58))) >> 12;
    }
    x = U16_AT(b, 0x2E) + ((rcos(an) * r) >> 12);
    z = U16_AT(b, 0x36) - ((rsin(an) * r) >> 12);
    c = g_Camera;
    z -= U16_AT(c, 0xA);
    x -= U16_AT(c, 2);
    a2 = ratan2(-z, x);
    len = SquareRoot0(x * x + z * z);
    S32_AT(g_Camera, 0) += rcos((s16)a2) * len;
    S32_AT(c, 8) -= rsin((s16)a2) * len;
    if (len < 0x191) {
        a[0x66] |= 1;
    }
}

void func_80112CE8(u8 *a, s16 b)
{
    s16 v;
    s16 y;
    s16 d;
    u8 *c;

    if (a[0x64] == 1) {
        s32 ang;
        if (g_InsideWeaponlessInterior != 0) {
            ang = *(s16 *)(a + 0x6E);
        } else {
            ang = *(s16 *)(a + 0xA);
        }
        v = -(rsin(ang) * *(s16 *)(a + 0x6C)) >> 12;
    } else {
        v = (rsin(*(s16 *)(a + 0xA)) * (g_CameraDistance + *(s32 *)(a + 0x58))) >> 12;
    }
    y = b + v;
    *(s16 *)(a + 0xE) = y;
    c = g_Camera;
    d = *(s16 *)(c + 6) - y;
    if ((u16)(d + 10) >= 21) {
        *(s32 *)(c + 4) -= d << 13;
    } else {
        *(s16 *)(c + 6) = y;
        a[0x66] |= 2;
    }
}

typedef struct {
    s16 a, x, b, y, c, z;
} Sv2dec;
extern u16 D_80131E18_u16Array[][3];
static inline void snap_2dec(u8 *a, u8 *c)
{
    u8 *t = g_Tomba;
    s32 an = (U16_AT(a, 0x52) + 0x800) & 0xFFF;
    s16 r = -(rcos(S16_AT(a, 0xA)) * (S16_AT(c, 0x1E) + S32_AT(a, 0x58))) >> 12;
    s16 x, z;
    x = U16_AT(t, 0x2E) + ((rcos(an) * r) >> 12);
    z = U16_AT(t, 0x36) - ((rsin(an) * r) >> 12);
    S16_AT(c, 2) = x;
    S16_AT(c, 0xA) = z;
    a[0x66] |= 1;
}
static inline s16 ang_2dec(u8 *t)
{
    s32 neg = 0;
    s16 d = U16_AT(t, 0x36) - 0x2968;
    s16 v = d;
    s32 q;
    if (d < 0) {
        neg = 1;
        v = -d;
    }
    q = v / 4;
    v = q;
    if (q > 0x300) {
        v = 0x300;
    }
    if (!neg) {
        v = 0x800 - v;
    } else {
        v += 0x800;
    }
    return v;
}
void func_80112DEC(u8 *a) {
    u8 *t = g_Tomba;
    Sv2dec sp;

    switch (a[2]) {
    case 0: {
        u8 *e = g_CameraState_u8Array;
        u8 *c;
        S16_AT(e, 0x6C) = 0x500;
        S16_AT(e, 0x6E) = 0x100;
        c = g_Camera;
        a[0x65] = 0;
        S32_AT(a, 0x58) = 0;
        S16_AT(c, 0x1E) = -0xA0A;
        S16_AT(a, 0x68) = 0;
        a[3] = 0;
        S16_AT(a, 0xA) = 0x178;
        S16_AT(a, 0x52) = U16_AT(t, 0x56) + 0x800;
        MEMBER_AT(s16, a, 0xE) = U16_AT(t, 0x32) + ((rsin(S16_AT(a, 0xA)) * S16_AT(c, 0x1E)) >> 12);
        if ((u32)(g_GameplayPhase - 5) < 2) {
            S16_AT(a, 0xA) = 0x160;
            S32_AT(a, 0x58) = 0x320;
            a[2] = 5;
            snap_2dec(a, c);
            func_80112CE8(a, S16_AT(a, 0x3E));
            f_SnapCameraPositionAndRebuildView(a, t + 0x2C);
            break;
        }
        if (g_AreaSection == 3) {
            S16_AT(c, 2) = D_80131E18_u16Array[1][0];
            S16_AT(c, 6) = D_80131E18_u16Array[1][1];
            S16_AT(c, 0xA) = D_80131E18_u16Array[1][2];
            a[2] = 2;
            a[3] = 0;
        } else {
            snap_2dec(a, c);
            a[2] = 3;
        }
        break;
    }
    case 1:
        f_ApproachCameraPositionAndRebuildView(a, t + 0x2C);
        func_80112B1C(a, t, (s16)(U16_AT(a, 0x52) + 0x800));
        func_80112CE8(a, S16_AT(t, 0x32));
        S16_AT(a, 0x52) = ang_2dec(t);
        S16_AT(a, 0xA) = 0x178;
        if (t[0x17A] != 0) {
            S32_AT(a, 0x58) = 0x360;
        } else {
            S32_AT(a, 0x58) = 0;
        }
        break;
    case 2: {
        u8 *g;
        s16 (*tab)[3];
        s32 i;
        f_ApproachCameraPositionAndRebuildView(a, t + 0x2C);
        tab = D_80131DBC;
        g = g_SceneState;
        if (tab[g[0xF]][0] == 0) {
            i = S16_AT(t, 0x36) > 0x36B0;
            sp.x = D_80131E18_u16Array[i][0];
            sp.y = D_80131E18_u16Array[i][1];
            sp.z = D_80131E18_u16Array[i][2];
            f_ApproachFixedPosition3D(g_Camera, &sp, 0xE0);
        } else if (g[0xF] == 0xA) {
            i = S16_AT(t, 0x36) > 0x2710;
            sp.x = D_80131E0C[i][0];
            sp.y = D_80131E0C[i][1];
            sp.z = D_80131E0C[i][2];
            f_ApproachFixedPosition3D(g_Camera, &sp, 0);
        } else {
            sp.x = tab[g[0xF]][0];
            sp.y = tab[g[0xF]][1];
            sp.z = tab[g[0xF]][2];
            f_ApproachFixedPosition3D(g_Camera, &sp, 0);
        }
        break;
    }
    case 3:
        if (g_ScriptedInteractionMode == 0) {
            a[2] = 1;
            a[3] = 0;
        }
        f_ApproachCameraPositionAndRebuildView(a, t + 0x2C);
        func_80112CE8(a, S16_AT(t, 0x32));
        break;
    case 4:
        a[2]++;
        f_SetCameraFocusPosition(t + 0x2C);
        S32_AT(a, 0x58) = 0x320;
        S16_AT(a, 0xA) = 0x160;
    case 5:
        f_ApproachCameraPositionAndRebuildView(a, t + 0x2C);
        func_80112B1C(a, t, (s16)(U16_AT(a, 0x52) + 0x800));
        func_80112CE8(a, S16_AT(a, 0x3E));
        MEMBER_AT(s16, a, 0x52) = ang_2dec(t);
        if (g_ScriptedInteractionMode == 0) {
            a[2] = 1;
            a[3] = 0;
        }
        break;
    }
}

void func_80113394(u8 *a, s32 ang) {
    u8 *t = g_Tomba;
    u8 *sc;
    s16 r;
    s16 x, z;

    r = -(rcos(S16_AT(a, 0xA)) * (S16_AT((sc = g_Camera), 0x1E) + S32_AT(a, 0x58))) >> 12;
    x = S16_AT(t, 0x2E) + ((rcos((s16)ang) * r) >> 12);
    z = S16_AT(t, 0x36) - ((rsin((s16)ang) * r) >> 12);
    S16_AT(sc, 0x2) = x;
    S16_AT(sc, 0xA) = z;
    a[0x66] |= 1;
}

void func_80113470(u8 *t, s32 i)
{
    u8 *p;
    u32 o;

    o = U16_AT(t, 0x6A) & 0xF0;
    p = D_80131D88[g_CurrentInterior];
    p = p + i * 8 + (o >> 1);
    U16_AT(t, 0x2E) = U16_AT(p, 0);
    if (S16_AT(t, 0x17E) < 0) {
        U16_AT(t, 0x32) = U16_AT(p, 2) + 0x46;
    } else {
        U16_AT(t, 0x32) = U16_AT(p, 2);
    }
    U16_AT(t, 0x36) = U16_AT(p, 4);
    U16_AT(t, 0x56) = U16_AT(p, 6);
}

typedef struct {
    s16 a;
    s16 b;
    s16 c;
    s16 d;
} SV;
extern u8 D_800BFA2D;
extern u8 *D_800BF860_u8Ptr;
extern u8 D_800BFA2C;
void f_UpdateCircusClosetKeyActor();
void func_801134E8(u8 *a0, u8 *a1)
{
    s32 neg = 0;
    s16 d = *(u16 *)(a1 + 0x36) - 0x2968;
    s16 m = d;

    if (d < 0) {
        neg = 1;
        m = -d;
    }
    m = m / 4;
    if (m > 0x300) {
        m = 0x300;
    }
    if (!neg) {
        m = 0x800 - m;
    } else {
        m = m + 0x800;
    }
    *(s16 *)(a0 + 0x52) = m;
}

extern s16 g_Camera_s16Array_5[];
void func_80113550(u8 *a, u8 *b, s32 ang)
{
    s32 v;
    s16 r;
    s16 *o; s32 x, z;

    ang &= 0xFFF;
    if (a[0x64] == 1) {
        r = (u32)-(rcos(*(s16 *)(a + 0xA)) * -*(s16 *)(a + 0x6C)) >> 12;
    } else {
        r = (u32)-(rcos(*(s16 *)(a + 0xA)) * (g_CameraDistance + *(s32 *)(a + 0x58))) >> 12;
    }
    x = *(u16 *)(b + 0x2E) + ((rcos(ang) * r) >> 12);
    z = *(u16 *)(b + 0x36) - ((rsin(ang) * r) >> 12);
    o = g_Camera_s16Array_5;
    o[1] = x;
    o[5] = z;
    a[0x66] |= 1;
}

void func_80113644(void)
{
    CameraState *c = &g_CameraState;

    c->unk6C = 0x500;
    c->unk6E = 0x100;
}

void func_80113660(u8 *a) {
    u8 *t = g_Tomba;
    s16 v[6];

    switch (a[4]) {
    case 0:
        S16_AT(a, 0x52) = 0x1400 - g_CameraYaw;
        a[4]++;
        break;
    case 1:
        v[1] = S16_AT(t, 0x2E);
        v[3] = S16_AT(t, 0x32) - 0x80;
        v[5] = S16_AT(t, 0x36);
        f_ApproachCameraPositionAndRebuildView(a, v);
        func_80112B1C(a, t, S16_AT(a, 0x52));
        func_80112CE8(a, (s16)(S16_AT(t, 0x32) - 0x80));
        break;
    }
}

extern u8 g_InteriorTransition_u8;
/* Coordinates interior child retirement/spawn gates with the shared interior-transition state and reports
 * when a new Circus placement table should be spawned. */
s32 f_UpdateCircusInteriorSceneTransition(u8 *a)
{
    u8 *g;
    u8 *h;

    switch (a[5]) {
    case 0:
        if (g_SceneState[0x10] != 1) {
            return 0;
        }
        a[3] = g_SceneState[0xF] + 1;
        f_RequestInteriorTransitionGateMode2(a);
        a[5]++;
        break;
    case 1:
        g = g_SceneState;
        if (g[7] != 0) {
            return 0;
        }
        f_RequestInteriorTransitionGateMode1(a);
        *(s16 *)(g_CurrentCooperativeWorker_s8Array + 0x4E) = 2;
        a[5]++;
        g[0x10] = 2;
        return 1;
    case 2:
        if (g_InteriorTransitionGate != 0) {
            return 0;
        }
        f_ReleaseInteriorTransitionControl(a);
        a[5]++;
        break;
    case 3:
        if (g_InteriorTransition_u8 != 3) {
            return 0;
        }
        f_RequestInteriorTransitionGateMode2(a);
        a[5]++;
        break;
    case 4:
        h = g_SceneState;
        if (h[7] != 0) {
            return 0;
        }
        f_RetireInteriorSceneChildren(a);
        f_RequestInteriorTransitionGateMode1(a);
        if (*(s32 *)(h + 0x48) != 0) {
            *(s16 *)(g_CurrentCooperativeWorker_s8Array + 0x4E) = 5;
        } else {
            *(s16 *)(g_CurrentCooperativeWorker_s8Array + 0x4E) = 4;
        }
        g_InteriorTransition_u8 = 4;
        a[5]++;
        break;
    case 5:
        if (g_InteriorTransitionGate != 0) {
            return 0;
        }
        a[5] = 0;
        f_ReleaseInteriorTransitionControl(a);
        break;
    }
    return 0;
}

extern u8 g_SceneState_u8Array_17[];
extern u8 g_AreaSection_u8_11;
extern u8 *D_801321D4[];
u8 *f_AllocateActor();
static inline u8 *GS07(void)
{
    return (u8 *)&g_GameState;
}
static inline u8 *GB07(void)
{
    return g_SceneState_u8Array_17;
}
/* Walks a 16-byte sentinel-terminated A07 placement table, evaluates progression gates, allocates actors,
 * assigns position/reward fields, and installs each lifecycle callback. */
void f_SpawnCircusSceneActorsFromPlacementTable(u8 *a, s32 mode)
{
    u8 *e;
    u8 *p;

    S16_AT(a, 8) = 0;
    e = D_801321D4[mode];
    if (e[0] == 0xFF) {
        return;
    }
    do {
        if (e[0xB] == 1 && ((U16_AT(GS07(), 0x5E6) >> g_GameState.area) & 1)) {
            goto next;
        }
        if (e[0xB] == 2 && GS07()[3] != 0) {
            goto next;
        }
        if (mode != 0 && S16_AT(a, 8) >= 0xF) {
            goto next;
        }
        switch (e[0xA]) {

        case 0:
            break;
        case 1:
            if (mode == 10) {
                GB07()[0x45] = 1;
            } else {
                GB07()[0x45] = 0;
            }
            U16_AT(GB07(), 8) = U16_AT(e, 4);
            U16_AT(GB07(), 0xA) = U16_AT(e, 6);
            U16_AT(GB07(), 0xC) = U16_AT(e, 8);
            break;
        case 5:
            if (GS07()[0x166] < 8) {
                break;
            }
            goto next;
        case 6:
            if (GS07()[0x166] == 9) {
                break;
            }
            goto next;
        case 8:
            if (GS07()[0x68] == 0) {
                goto next;
            }
            if (GS07()[0x1D5] & 1) {
                goto next;
            }
            break;
        case 10:
            if (GS07()[0x1D5] & 2) {
                goto next;
            }
            break;
        case 16:
            if (GS07()[0x9F] != 0xFF) {
                break;
            }
            goto next;
        case 17:
            if (GS07()[0x1B9] == 10) {
                break;
            }
            goto next;
        case 18:
            if (GS07()[0xA3] != 0xFF) {
                break;
            }
            if (GS07()[0x7F] != 0xFF) {
                break;
            }
            goto next;
        case 20:
            if (GS07()[3] == 0) {
                goto next;
            }
            if ((GS07()[0x1CD] >> e[3]) & 1) {
                goto next;
            }
            break;
        case 22:
            if (GS07()[0x1DE] < 3) {
                break;
            }
            if (GS07()[0x1D8] != 2) {
                break;
            }
            goto next;
        case 23:
            if (GS07()[0x3E] == 0) {
                goto next;
            }
            if (GS07()[0xCC] != 0xFF) {
                break;
            }
            goto next;
        case 24:
            if (GS07()[0x164] != 0) {
                goto next;
            }
            break;
        }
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

typedef struct { s16 x, y, w, h; } ClutRect;
typedef struct {
    u8 *ptr;
    u8 *clut;
    s16 x;
    s16 y;
} ClutCycle;
extern ClutCycle D_80132B14[];
extern s8 D_8013FF40[];
/* Resets or advances five compact frame streams and uploads their next 16-pixel-high Circus texture strips to
 * VRAM. */
void f_StreamCircusAnimatedVramTiles(s32 arg0) {
    ClutRect r;
    s32 i;
    ClutCycle *e;
    u8 *data;

    if (arg0 == 0) {
        s8 *p;
        i = 4;
        p = &D_8013FF40[i];
        do {
            *p-- = 0;
        } while (--i >= 0);
        return;
    }
    if (g_TimeStopped) {
        return;
    }
    e = D_80132B14;
    for (i = 0; i < 5; i++, e++) {
        if (--D_8013FF40[i] <= 0) {
            if (e->ptr[0] == 0xFF) {
                e->ptr -= e->ptr[1];
            }
            data = e->clut + e->ptr[0] * 32;
            D_8013FF40[i] = e->ptr[1];
            r.x = e->x;
            r.y = e->y;
            r.w = 16;
            r.h = 1;
            LoadImage(&r, data);
            e->ptr += 2;
        }
    }
}

typedef struct { u16 x, y, z; s16 range, shift, base, mul; u8 state; u8 b1; s32 h; u8 lo; u8 hi; } AmbZone7;
extern AmbZone7 D_80132B50[];
extern u16 g_TombaX_u16;
extern u16 g_TombaY_u16;
extern u16 g_TombaZ_u16;
void func_80113D58(u8 *a) {
    s32 vol = 0x7FFC;
    s16 i;
    AmbZone7 *s;
    u32 w;
    u32 d;
    s32 v;
    s16 dx, dy, dz;
    u8 *g;
    u8 *f;

    switch (a[4]) {
    case 0:
        f_ConfigureSoundEffectVoicePartitions(2);
        for (i = 0; (u16)i < 2; i++) {
            D_80132B50[i].state = 0;
            D_80132B50[i].b1 = 0;
        }
        a[4] = 1;
    case 1:
        for (i = 0, f = (u8 *)&g_GameState, g = g_SceneState; (u16)i < 2; i++) {
            s = &D_80132B50[i];
            if (f[3] == 0) {
                dx = s->x - g_TombaX_u16;
                dy = s->y - g_TombaY_u16;
                dz = s->z - g_TombaZ_u16;
                d = f_ApproximateVectorLength3D(dx, dy, dz);
                if (d < s->range) {
                    v = s->base - (d >> s->shift);
                    if (v < 0) {
                        w = 0;
                    } else {
                        if (v >= 0x80) v = 0x7F;
                        w = f_ComputeDirectionalStereoVolume(v, ratan2(dz, dx));
                    }
                    vol -= (s->mul * v) >> 7;
                } else {
                    w = 0;
                }
                if (i == 0) {
                    if (g[0xE] == 0) {
                        w = 0;
                    } else if ((u32)(g[0xF] - 0xB) >= 2) {
                        w = 0;
                    }
                } else if (i == 1) {
                    if (f[0x1CC] == 0) w = 0;
                }
            } else {
                w = 0;
            }
            if (g_ScriptedInteractionMode == 1) { w >>= 1; w &= 0x3FFF3FFF; }
            switch (s->state) {
            case 0:
                s->state = 1;
                if (s->h != 0) f_StopSoundEffectHandle(s->h);
                switch (i) {
                case 0: s->h = f_PlaySoundEffect(0x81, 0, -0x7F); break;
                case 1: s->h = f_PlaySoundEffect(0x80, 0, -0x7F); break;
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

extern u8 *g_UiPrimitiveCursor_u8Ptr;
extern u8 *g_RenderOrderingTables_u8Ptr;
#define OT4 (*(u32 *)(ot + 0x10))
extern s16 g_TombaX_s8Array;
extern s16 g_TombaZ_s8Array;
void func_801140A0(void) {
    u8 *p;
    u8 *q;
    u8 *q2;
    u8 *p3;
    u8 *ot;
    u8 *ot1;
    u8 *ot3;
    s32 x;
    s32 y;
    u8 c;
    u8 g;
    u8 b;

    c = 0xFF;
    x = (g_TombaZ_s8Array - 0x1680) / 182;
    y = (g_TombaX_s8Array - 0xA00) / 182;
    p = g_UiPrimitiveCursor_u8Ptr;
    p[7] = 0x64;
    if (g_FrameCounter & 2) {
        c = 0x80;
    }
    p[4] = c;
    g = 0x20;
    if (g_FrameCounter & 2) {
        g = 0x40;
    }
    p[5] = g;
    b = 0x20;
    if (g_FrameCounter & 2) {
        b = 0x40;
    }
    *(s16 *)(p + 8) = x + 0xEC;
    *(s16 *)(p + 0xA) = y + 0xA0;
    *(u16 *)(p + 0xE) = 0x74E7;
    p[6] = b;
    p[0xC] = 0x50;
    p[0xD] = 0x58;
    *(s16 *)(p + 0x10) = 8;
    do {
        *(s16 *)(p + 0x12) = 8;
    } while (0);
    ot1 = g_RenderOrderingTables_u8Ptr;
    do {
        *(u32 *)p = (*(u32 *)(ot1 + 0x10)) | 0x04000000;
    } while (0);
    (*(u32 *)(ot1 + 0x10)) = (u32)p;
    q = g_UiPrimitiveCursor_u8Ptr;
    g_UiPrimitiveCursor_u8Ptr += 0x14;
    p = g_UiPrimitiveCursor_u8Ptr;
    p[7] = 0x65;
    *(s16 *)(p + 8) = 0xF0;
    *(s16 *)(p + 0xA) = 0xA4;
    *(u16 *)(p + 0xE) = 0x7527;
    p[0xC] = 0xC0;
    p[0xD] = 0x50;
    *(s16 *)(p + 0x10) = 0x40;
    *(s16 *)(p + 0x12) = 0x40;
    do {
        ot = g_RenderOrderingTables_u8Ptr;
        *(u32 *)(q + 0x14) = OT4 | 0x04000000;
        OT4 = (u32)p;
    } while (0);
    q2 = g_UiPrimitiveCursor_u8Ptr;
    p3 = q2 + 0x14;
    g_UiPrimitiveCursor_u8Ptr = p3;
    SetDrawMode(p3, 0, 0, 0x19, 0);
    ot3 = g_RenderOrderingTables_u8Ptr;
    *(u32 *)(q2 + 0x14) = (*(u32 *)(ot3 + 0x10)) | 0x02000000;
    do {
        (*(u32 *)(ot3 + 0x10)) = (u32)p3;
    } while (0);
    g_UiPrimitiveCursor_u8Ptr += 0xC;
}

void func_8012E2A0(void);
/* Top-level Circus Village scene controller: spawns outdoor/interior placement tables, prunes retired
 * children, updates animated VRAM tiles, initializes persistent pickups, and configures area audio. */
void f_UpdateCircusSceneController(u8 *a)
{
    u8 *g;

    switch (a[4]) {
    case 0:
        a[4] = 1;
        f_SpawnCircusSceneActorsFromPlacementTable(a, 0);
        f_StreamCircusAnimatedVramTiles(0);
        func_8012E2A0();
        f_SpawnPersistentPickupPlacementTable(0x16, 0);
        g = g_SceneState;
        if (g[0xE] != 0 && g[0xF] == 0xC) {
            a[3] = g[0xF] + 1;
            f_SpawnCircusSceneActorsFromPlacementTable(a, a[3]);
            a[5] = 3;
            a[7] = 2;
        }
        f_ConfigureSoundEffectVoicePartitions(2);
        f_SetCommonAudioMixTarget(0x11FFC);
        break;
    case 1:
        if (f_UpdateCircusInteriorSceneTransition(a) != 0) {
            f_SpawnCircusSceneActorsFromPlacementTable(a, a[3]);
        }
        f_StreamCircusAnimatedVramTiles(1);
        f_PruneRetiredInteriorSceneChildren(a);
        break;
    case 2:
        break;
    case 3:
        f_RetireSceneController(a);
        break;
    }
}

typedef struct {
    u8 b[6][4];
} FlickerTbl;
extern FlickerTbl D_801094E8;
void func_801143C0(u8 *a) {
    FlickerTbl t = D_801094E8;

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

void func_801145E0(u8 *a) {
    s8 *q = (s8 *)(a + 0x50);
    s32 i;
    s8 *e;
    s32 m;

    switch (a[4]) {
    case 0:
        m = -1;
        *(s32 *)(a + 4) = 1;
        q[0] = 0;
        q[1] = 0x3C;
        {
            s8 *p;
            for (i = 29, p = q + 29; i >= 0; i--, p--) {
                p[2] = m;
            }
        }
    case 1:
    case 2:
        for (i = 0; i < 30; i++) {
            e = q + i;
            if (e[2] >= 0) {
                e[2] = e[2] + (e[2] >> 3) + 1;
                if (e[2] >= 0x40) {
                    e[2] = -1;
                }
            } else if (a[4] == 1) {
                if (--q[0] < 0) {
                    q[0] = (rand() & 0xF) + 9;
                    e[2] = 0;
                }
            }
        }
        if (--q[1] <= 0) {
            if (a[4] == 1) {
                q[1] = 0x1E;
                a[4] = 2;
            } else {
                a[4] = 3;
            }
        }
        a[1] = 1;
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

typedef struct { u8 b[4]; } B4;
typedef struct { s16 x, y, z, pad; } SVecL;
extern B4 D_80109500;
extern s32 D_1F800084;
extern s32 D_1F800088;
extern s32 D_1F800090_s32;
extern s32 D_80132DA0[];
#define LDV0(r0) __asm__ volatile("lwc2	$0, 0( %0 );" "lwc2	$1, 4( %0 )" : : "r"(r0))
void func_80114770(u8 *a)
{
    u8 *b = a + 0x50;
    B4 col = D_80109500;
    SVecL v;
    s32 *p84 = &D_1F800084;
    s32 *p88 = &D_1F800088;
    s32 *p90 = &D_1F800090_s32;
    s32 i;
    s32 ang;
    s32 h;
    s32 *t;

    gte_ldfcdir(0, 0, 0);
    f_SetEffectProjectionTransform(6);
    i = 0;
    t = D_80132DA0;
    ang = *(s16 *)(a + 0x4A);
    do {
        h = (s8)(b + i)[2];
        if (h >= 0) {
            v.x = *(u16 *)(a + 0x2C) + ((rcos(ang) * 200) >> 12);
            v.z = *(u16 *)(a + 0x30) + ((rsin(ang) * 200) >> 12);
            h <<= 4;
            v.y = *(u16 *)(a + 0x2E) - h;
            LDV0(&v);
            if (f_ProjectEffectPointToScreenAndDepth(-0x32) == 0) {
                *p88 = *p84 << 1;
                *p90 = h + (rand() & 0x1FF);
                f_DrawProjectedSpriteDefinitionStream(t, t[-1]);
            }
        }
        i++;
        ang += 0x88;
    } while (i < 0x1E);
}

extern u8 D_80132DB0[];
static inline s16 inl_get(u8 *a) {
    return (rsin((u32)S32_AT(a, 0x54) >> 2) >> 8) + 1;
}
void func_8011490C(u8 *a) {
    u8 *q = a + 0x50;
    s32 k;
    s32 ang;
    u8 old;
    s32 w;
    u16 dz;
    u16 m;
    s16 t;
    s32 t2;
    switch (a[4]) {
    case 0:
        S32_AT(a, 0x3C) = (s32)D_80132DB0;
        S16_AT(a, 0x32) = -4;
        S16_AT(a, 0x2C) = 0x222E;
        S16_AT(a, 0x2E) = -0xA00;
        S32_AT(a, 0x48) = 0;
        S32_AT(a, 0x4C) = 0;
        S16_AT(a, 0x44) = 0;
        S32_AT(a, 0x54) = 0;
        a[0x29] = 0;
        S16_AT(a, 0x30) = 0x277E;
        k = rand();
        ang = k;
        k = (rand() & 3) + 1;
        S16_AT(q, 0xA) = (rcos((s16)ang) * k) >> 12;
        S16_AT(q, 0xC) = (rsin((s16)ang) * k) >> 12;
        a[4] = 1;
        a[5] = 0x30;
    case 1:
        old = a[5];
        a[5] = old + 0xFF;
        if (old == 0) {
            a[4] = 2;
            break;
        }
        U16_AT(a, 0x2C) += U16_AT(q, 0xA);
        w = S32_AT(a, 0x54);
        dz = U16_AT(q, 0xC);
        m = g_FrameCounter;
        S32_AT(a, 0x54) = w + 0x40;
        __asm__ volatile("");
        U16_AT(a, 0x30) += dz;
        if ((m & 3) == 0) {
            U16_AT(a, 0x44) = (U16_AT(a, 0x44) + 1) & 0xF;
        }
        t = inl_get(a);
        S32_AT(a, 0x50) = (t << 16) | (t | 0x1000);
        f_TestEffectVisibility(a);
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

typedef struct { s16 x, y, z, p; } SV_ee19;
#define gte_ldv0(r0) __asm__ volatile("lwc2	$0, 0( %0 );" "lwc2	$1, 4( %0 )" : : "r"(r0))
#define gte_dq() __asm__ volatile("addiu	$10, $0, 6;" "ctc2	$10, $27;" "addiu	$10, $0, 0;" "ctc2	$10, $28" : : : "$10")
extern u8 D_800A1CD4[];
extern u8 D_80132DD8[];
extern s32 D_80132DD4;
#define STEP seed = seed * 5 + 1
void func_80114ADC(u8 *a)
{
    SV_ee19 pad;
    SV_ee19 o;
    SV_ee19 v;
    s32 seed;
    s32 i;
    s32 rad, ang, dy, c1, c2, fog, k, sc, t1, t2, rr;
    SV_ee19 *po;
    s32 *p84, *p88, *p90;
    u8 *a_p = a;
    u8 *pt;
    seed = S32_AT(a_p, 0x54);
    gte_dq();
    p84 = &D_1F800084;
    p90 = &D_1F800090_s32;
    p88 = &D_1F800088;
    i = 0;
    pt = D_80132DD8;
    po = &o;
    for (; i < 0x16; i++) {
        rad = seed & 0x1F;
        STEP;
        dy = -(seed & 0x3F);
        STEP;
        ang = seed;
        STEP;
        t1 = seed & 0xFF;
        STEP;
        t2 = seed & 0xFF;
        STEP;
        sc = S32_AT(a_p, 0x50);
        v.x = U16_AT(a_p, 0x2C);
        v.y = U16_AT(a_p, 0x2E);
        v.z = U16_AT(a_p, 0x30);
        rr = (rad + 8) * sc;
        fog = seed & 0x7FF;
        STEP;
        c1 = t1 + 0x80;
        c2 = t2 + 0x80;
        o.x = v.x + ((rcos(ang) * rr) >> 12);
        o.z = v.z + ((rsin(ang) * rr) >> 12);
        o.y = v.y + (dy + sc * 2) * sc;
        f_SetEffectRenderTransform(po, D_800A1CD4, a_p + 0x48);
        gte_ldv0(po);
        if (f_ProjectEffectPointToScreenAndDepth(S16_AT(a_p, 0x32)) == 0) {
            k = *p84;
            *p90 = fog;
            *p88 = (k * c2) >> 8;
            *p84 = (k * c1) >> 8;
            f_DrawProjectedSpriteDefinitionStream(pt, D_80132DD4);
        }
    }
}

typedef struct { u8 v[6][4]; } Tab64;
extern Tab64 D_801094E8_Tab64;
void func_80114CF8(u8 *a)
{
    Tab64 t = D_801094E8_Tab64;
    u32 r, h;

    switch (a[4]) {
    case 0:
        a[4] = 1;
        a[6] = 0xA;
        a[7] = 0;
        *(s16 *)(a + 0x32) = -0xC8;
    case 1:
    case 2:
        if (a[4] == 1) {
            r = rand() & 0x3F;
            h = r >> 1;
            if (--a[6] == 0xFF) {
                a[4] = 2;
            }
            U32_AT(a, 0x60) = h + 0x100;
            U32_AT(a, 0x64) = r + 0x200;
            U32_AT(a, 0x68) = r + 0x200;
            U32_AT(a, 0x6C) = h + 0x100;
            U32_AT(a, 0x60) >>= 1;
            U32_AT(a, 0x64) >>= 1;
            U32_AT(a, 0x68) >>= 1;
            U32_AT(a, 0x6C) >>= 1;
        } else {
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
        }
        U32_AT(a, 0x50) = (U32_AT(a, 0x60) * t.v[a[7]][0]) >> 4;
        U32_AT(a, 0x54) = (U32_AT(a, 0x64) * t.v[a[7]][1]) >> 4;
        U32_AT(a, 0x58) = (U32_AT(a, 0x68) * t.v[a[7]][2]) >> 4;
        U32_AT(a, 0x5C) = (U32_AT(a, 0x6C) * t.v[a[7]][3]) >> 4;
        a[1] = 1;
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

#define gte_ldfcdir(r0, r1, r2) __asm__ volatile("ctc2	%0, $21;" "ctc2	%1, $22;" "ctc2	%2, $23" : : "r"(r0), "r"(r1), "r"(r2))
extern s32 D_1F800090[];
extern u8 D_80133F20[];
extern u8 D_80133F90[];
void func_80114F9C(u8 *p)
{
    s32 *d = D_1F800090;

    gte_ldfcdir(0, 0, 0);
    *d = *(s32 *)(p + 0x54);
    f_SetEffectRenderTransform(p + 0x2C, p + 0x50, p + 0x48);
    f_DrawPackedGouraudQuadStream(*(s32 *)(p + 0x3C), *(u16 *)(p + 0x44), *(s16 *)(p + 0x32), p[0x29]);
}

void func_80115008(u8 *a)
{
    switch (a[4]) {
    case 0:
        *(s16 *)(a + 0x32) = -0x5A;
        a[4] = 1;
        a[5] = 0x1E;
        *(s32 *)(a + 0x50) = 0;
        {
            s32 h = rand();
            *(s32 *)(a + 0x54) = (h << 16) | rand() | 1;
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
        f_DestroyActor(a);
        break;
    }
}

extern u8 D_1F800094[];
extern u8 D_8009FAE8[];
void func_801150DC(u8 *p)
{
    s16 v[4];
    u8 *d = D_1F800094;
    u8 *q = p + 0x54;
    s16 k = *(u16 *)(p + 0x80);
    u8 t;
    u16 z;

    v[0] = *(u16 *)(p + 0x2E);
    v[1] = *(u16 *)(p + 0x32) + *(u16 *)(p + 0x86) - *(u16 *)(p + 0x84);
    z = *(u16 *)(p + 0x36);
    t = (k - (k >> 2)) >> 3;
    D_1F800094[0] = t;
    d[2] = t;
    d[1] = 0x10;
    v[2] = z;
    f_SetEffectRenderTransform(v, d, q);
    f_DrawPackedGouraudQuadStream(D_8009FAE8, 0, -0x14, 0);
}

extern u8 g_Tomba_active;
void func_80115174(u8 *a) {
    u8 *p;
    s32 s;
    s32 k;
    s32 rs_k50;

    switch (a[4]) {
    case 0:
        a[1] = 0;
        *(u8 **)(a + 0x10) = NULL;
        a[0x46] = 0xFF;
        a[4]++;
        break;
    case 1:
        if (g_ScriptedInteractionMode != 0) {
            if (*(u8 **)(a + 0x10) != NULL) {
                p = *(u8 **)(a + 0x10);
                if (p[4] < 2) {
                    p[4] = 3;
                }
                *(u8 **)(a + 0x10) = NULL;
            }
            f_ConsumeMovementHintCompletionRequest();
        } else {
            f_ConsumeMovementHintCompletionRequest();
            if (g_Tomba_active == 0) {
                return;
            }
            k = D_800BF840;
            if ((k & 0x40) && f_IsMovementHintSeen(s = k & 0xF) == 0) {
                if (*(u8 **)(a + 0x10) == NULL) {
                    *(u8 **)(a + 0x10) = f_SpawnMovementHintActor(s, 0);
                    f_UnlockMovementHint(s);
                    a[0x46] = s;
                } else if ((p = *(u8 **)(a + 0x10))[4] >= 2) {
                    *(u8 **)(a + 0x10) = NULL;
                } else if (a[0x46] != s) {
                    p[4] = 3;
                    *(u8 **)(a + 0x10) = NULL;
                }
            } else {
                if (*(u8 **)(a + 0x10) != NULL) {
                    p = *(u8 **)(a + 0x10);
                    if (p[4] < 2) {
                        p[4] = 3;
                    }
                    *(u8 **)(a + 0x10) = NULL;
                }
            }
        }
        break;
    case 2:
        rs_k50 = 3;
        a[4] = rs_k50;
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
    D_800BF840 = 0;
}

void func_80115174();
u8 *func_80115334(void)
{
    u8 *a = f_AllocateActorRecordByType(0, 3, 1);

    if (a == NULL) {
        return NULL;
    }
    *(void **)(a + 0x1C) = func_80115174;
    a[2] = 1;
    a[0x28] |= 0x80;
    return a;
}

extern u8 D_800BF9D5;
extern u8 D_80132E34[];
extern s32 f_UpdateScriptedInteractionApproach();
void func_80115388(u8 *a) {
    s32 r;
    switch (a[6]) {
    case 0:
        if (D_800BF9D5 == 1) {
            f_SetScriptActorInteractionOffset(a, 0, 0);
            f_LoadActorScript(a, D_80132E34);
            a[0x70] = 2;
            a[6]++;
        }
        break;
    case 1:
        r = f_UpdateScriptedInteractionApproach(a, 0);
        f_RunActorScriptInterpreter(a);
        if (r != 0 && a[0x70] == 0xFF) {
            a[6]++;
        }
        break;
    case 2:
        break;
    }
    f_UpdateActorOrbitAroundAnchor(a);
    f_AdvanceActorAnimationAndStoreCompletion(a);
}

void func_8011545C(u8 *a, u8 *b) {
    u8 *t;

    switch (a[5]) {
    case 0:
        a[5]++;
        S16_AT(b, 0xE) = S16_AT(b, 0xA);
        f_InitializeInteriorDoorPartOpenYaw(a);
        a[0x5E] = 1;
        break;
    case 1:
        if (g_InteriorTransition_u8 == 2) {
            S16_AT(a, 0x40) = 0;
            a[5]++;
        }
        break;
    case 2:
        if (++S16_AT(a, 0x40) >= 0x19 && f_CloseMirroredInteriorDoorPart(a) != 0) {
            a[0x5E] = 0;
            a[5]++;
        }
        break;
    case 3:
        t = g_SceneState;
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
            S16_AT(a, 0x40) = 0x18;
            a[5]++;
        }
        break;
    case 7:
        if (--S16_AT(a, 0x40) == 0) {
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

typedef struct { u8 pad[0xC0]; u8 *parts[16]; } A5618;
#define PT(a, i) (((A5618 *)(a))->parts[i])
extern u8 D_80133018[][2];
extern s16 *D_80132FEC[];
extern s16 g_FreeModelPartCount;
u8 *func_801175B8(void *a);
void func_80115618(u8 *a)
{
    s16 *d;
    s32 i;
    u8 *p;

    switch (a[4]) {
    case 0:
        a[8] = D_80133018[a[3]][0];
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
        d = D_80132FEC[a[3]];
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
        a[0xBF] = 0;
        switch (a[3]) {
        case 1:
        case 2:
        case 3:
        case 4:
            S16_AT(a, 0x56) = -0x400;
            break;
        case 5:
            S16_AT(a, 0x56) = -0x1A4;
            break;
        case 6:
            S16_AT(a, 0x56) = -0x400;
            S32_AT(a, 0x60) = f_PlaySoundEffect(0x81, 0, 0);
            break;
        case 7:
            S16_AT(a, 0x56) = 0;
            break;
        case 8:
            S16_AT(a, 0x56) = -0x29F;
            break;
        case 9:
            S16_AT(a, 0x56) = 0x105;
            f_UpdateEvent(0x56);
            a[0xBF] = 1;
            a[0x46] = 1;
            break;
        case 10:
            S16_AT(a, 0x56) = -0x400;
            a[0xBF] = 1;
            a[0x46] = 0;
            break;
        }
        break;
    case 1:
        switch (a[3]) {
        case 1:
            if (a[5] == 0) {
                __asm__ volatile("");
                a[5] = 1;
                f_UpdateActorUnscaledModelTransforms(a);
                for (i = 1; i < 4; i++) {
                    p = func_801175B8(a);
                    if (p != NULL) {
                        p[0x28] |= 0x80;
                        S16_AT(p, 0x2E) = S16_AT(PT(a, i), 0x2C) + 0x8C;
                        S16_AT(p, 0x32) = S16_AT(PT(a, i), 0x30) - 0xC8;
                        S16_AT(p, 0x36) = S16_AT(PT(a, i), 0x34) + 0x40;
                    }
                    p = func_801175B8(a);
                    if (p != NULL) {
                        p[0x28] |= 0x80;
                        S16_AT(p, 0x2E) = S16_AT(PT(a, i), 0x2C) + 0x8C;
                        S16_AT(p, 0x32) = S16_AT(PT(a, i), 0x30) - 0xC8;
                        S16_AT(p, 0x36) = S16_AT(PT(a, i), 0x34) - 0x40;
                    }
                }
            }
            break;
        case 9:
            func_8011545C(a, PT(a, 1));
            S16_AT(PT(a, 2), 0xA) = S16_AT(PT(a, 1), 0xA);
            break;
        case 10:
            func_8011545C(a, PT(a, 1));
            break;
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
        case 8:
            break;
        }
        a[1] = 1;
        f_UpdateActorUnscaledModelTransforms(a);
        break;
    case 2:
        break;
    case 3:
        if (a[3] == 6) {
            f_StopSoundEffectHandle(S32_AT(a, 0x60));
        }
        f_DestroyActor(a);
        break;
    }
}

typedef struct { u8 pad[0xC0]; u8 *parts[1]; } PartsOwner;
typedef struct { s16 v[4]; } PartInit;
extern PartInit D_80133030[];
/* Allocates and initializes the three-part Pig Tribe clown statue, or retires it after the clown-statue event
 * is complete. */
void f_InitializeClownStatueActor(PartsOwner *a)
{
    s32 i;
    u8 *q;
    s32 k;

    a->pad[8] = 3;
    k = 3;
    if (g_FreeModelPartCount < k) {
        a->pad[4] = k;
        return;
    }
    a->pad[9] = k;
    a->pad[0xD] = 0;
    a->pad[0xB] = 0;
    *(s16 *)(a->pad + 0x54) = 0;
    *(s16 *)(a->pad + 0x56) = 0;
    *(s16 *)(a->pad + 0x58) = 0;
    for (i = 0; i < a->pad[8]; i++) {
        q = f_AllocateActorModelPart();
        a->parts[i] = q;
        *(s16 *)(q + 6) = D_80133030[i].v[0];
        *(s16 *)(a->parts[i] + 0) = D_80133030[i].v[1];
        *(s16 *)(a->parts[i] + 2) = D_80133030[i].v[2];
        *(s16 *)(a->parts[i] + 4) = D_80133030[i].v[3];
        *(s16 *)(a->parts[i] + 8) = 0;
        *(s16 *)(a->parts[i] + 0xA) = 0;
        *(s16 *)(a->parts[i] + 0xC) = 0;
        f_SetActorPartModel(a->parts[i], 0xC, i + 0x20);
    }
    a->pad[0x2B] = 0;
    if (g_EventAPigTribeClownStatue == 0xFF) {
        a->pad[4] = 3;
        return;
    }
    *(s16 *)(a->pad + 0x4E) = *(s16 *)(a->pad + 0x2E);
    *(s16 *)(a->pad + 0x50) = *(s16 *)(a->pad + 0x32);
    *(s16 *)(a->pad + 0x52) = *(s16 *)(a->pad + 0x36);
}

typedef struct {
    s16 p0, x, p1, y, p2, z;
} SPos;
#define PARTS(a) (((struct { u8 pad[0xC0]; u8 *parts[16]; } *)(a))->parts)
extern u8 D_800BFA29;
static inline void StatueBurst(u8 *a)
{
    SPos p;

    p.x = U16_AT(PARTS(a)[0], 0x2C);
    p.y = U16_AT(PARTS(a)[0], 0x30);
    p.z = U16_AT(PARTS(a)[0], 0x34);
    f_SpawnEffectTemplateInstances(*(s32 *)(PARTS(a)[0] + 0x40), &p, 0x800, 8);
    p.x = U16_AT(PARTS(a)[1], 0x2C);
    p.y = U16_AT(PARTS(a)[1], 0x30);
    p.z = U16_AT(PARTS(a)[1], 0x34);
    f_SpawnEffectTemplateInstances(*(s32 *)(PARTS(a)[1] + 0x40), &p, 0xC00, 8);
    p.x = U16_AT(PARTS(a)[2], 0x2C);
    p.y = U16_AT(PARTS(a)[2], 0x30);
    p.z = U16_AT(PARTS(a)[2], 0x34);
    f_SpawnEffectTemplateInstances(*(s32 *)(PARTS(a)[2] + 0x40), &p, 0x800, 8);
}
/* Synchronizes staged statue damage, debris effects, part motion, and persistent clown-statue/Earth Pig Bag
 * progress to the linked presentation actor. */
void f_UpdateClownStatueDestructionSequence(u8 *a) {
    SPos p1, p2, p3, p4;
    u8 *o;
    u8 *g;
    u32 m;
    s32 h;

    switch (a[5]) {
    case 0:
        f_TestAndQueueActorForRender(a);
        if (D_800BFA29 != 0) {
            *(u8 **)(a + 0x10) = D_800BF860_u8Ptr;
            S16_AT(a, 0x60) = 0;
            a[6] = 0;
            a[5]++;
        }
        break;
    case 1:
        o = *(u8 **)(a + 0x10);
        a[1] = 1;
        switch (S16_AT(o, 0x40)) {
        case 0x14:
            break;
        case 0x50:
            D_800BFA29 = 2;
        case 0x98:
        case 0xE0:
        case 0x114:
            S16_AT(a, 0x32) += 0xFA;
            f_SpawnTransientEffectAtFixedPosition(0x801, a + 0x2C, -0x14);
            S16_AT(a, 0x32) -= 0xFA;
            break;
        case 0x96:
            D_800BFA29 = 3;
            break;
        case 0x9B:
        case 0xAA:
        case 0xB9:
            p1.x = 0x154A;
            p1.y = -0xF3C;
            p1.z = 0x348C;
            f_SpawnTransientEffectAtFixedPosition(0x804, &p1, -0x14);
            break;
        case 0xCD:
            D_800BFA29 = 4;
            break;
        case 0xC8:
        case 0xDC:
            p2.x = 0x14C8;
            p2.y = -0x10EA;
            p2.z = 0x34A8;
            f_SpawnTransientEffectAtFixedPosition(0x804, &p2, -0x14);
            break;
        case 0xE1:
            D_800BFA29 = 5;
            break;
        case 0xEB:
        case 0xF5:
            p3.x = 0x14C8;
            p3.y = -0x10EA;
            p3.z = 0x34A8;
            f_SpawnTransientEffectAtFixedPosition(0x804, &p3, -0x14);
            do {
            p4.x = 0x14CD;
            p4.y = -0xD1C;
            p4.z = 0x345C;
            f_SpawnTransientEffectAtFixedPosition(0x804, &p4, -0x14);
            } while (0);
            break;
        case 0x121:
            D_800BFA29 = 6;
            break;
        case 0xFA:
        case 0x10E:
        case 0x13B:
        case 0x145:
            StatueBurst(a);
            break;
        case 0x158:
            D_800BFA29 = 7;
            a[6] = 1;
            break;
        }
        if ((u16)(U16_AT(o, 0x40) - 0x14) < 0x182) {
            g = g_CameraState_u8Array;
            S16_AT(g, 0x3A) = U16_AT(o, 0x4E);
            S16_AT(g, 0x3E) = U16_AT(o, 0x50);
            S16_AT(g, 0x42) = U16_AT(o, 0x52);
            if (S16_AT(o, 0x40) != 0x195) {
                if (S16_AT(o, 0x40) < 0xBF) {
                    m = 7;
                } else {
                    m = 0xF;
                }
                do {
                h = m;
                h >>= 1;
                S16_AT(g, 0x3A) += h - (m & rand());
                S16_AT(g, 0x3E) += h - (m & rand());
                S16_AT(g, 0x42) += h - (m & rand());
                switch (a[6]) {
                case 0:
                    S16_AT(a, 0x2E) = U16_AT(a, 0x4E);
                    S16_AT(a, 0x32) = U16_AT(a, 0x50);
                    S16_AT(a, 0x36) = U16_AT(a, 0x52);
                    S16_AT(a, 0x2E) += h - (m & rand());
                    S16_AT(a, 0x32) += h - (m & rand());
                    S16_AT(a, 0x36) += h - (m & rand());
                    break;
                case 1:
                    StatueBurst(a);
                    {
                        u8 c6;
                        s32 k4;
                        c6 = a[6];
                        __asm__ volatile("");
                        k4 = -0x1400;
                        __asm__ volatile("");
                        S16_AT(a, 0x4A) = k4;
                        c6++;
                        a[6] = c6;
                    }
                case 2:
                    S16_AT(a, 0x4A) += 0x180;
                    if (S16_AT(a, 0x4A) >= 0) {
                        StatueBurst(a);
                        a[6]++;
                    }
                    *(s32 *)(a + 0x30) += S16_AT(a, 0x4A) << 8;
                    break;
                case 3:
                    S16_AT(a, 0x4A) += 0xA0;
                    *(s32 *)(a + 0x30) += S16_AT(a, 0x4A) << 8;
                    if (S16_AT(a, 0x32) >= -0xEA6) {
                        StatueBurst(a);
                        StatueBurst(a);
                        a[6]++;
                    }
                    break;
                case 4:
                    a[8] = 0;
                    if (func_8012B44C()) {
                        a[4] = 3;
                    }
                    break;
                }
                } while (0);
            }
        }
        break;
    }
    if (a[1] != 0) {
        f_UpdateActorUnscaledModelTransforms(a);
    }
}

void func_80116538(PartsOwner *a)
{
    s32 i;
    u8 *q;

    s32 k;
    a->pad[8] = 3;
    k = 3;
    if (g_FreeModelPartCount < k) {
        a->pad[4] = k;
        return;
    }
    a->pad[9] = 3;
    a->pad[0xD] = 4;
    a->pad[0xBF] = 0;
    for (i = 0; i < a->pad[8]; i++) {
        q = f_AllocateActorModelPart();
        a->parts[i] = q;
        *(s16 *)(q + 6) = -1;
        *(s16 *)(a->parts[i] + 0) = 0;
        *(s16 *)(a->parts[i] + 2) = 0;
        *(s16 *)(a->parts[i] + 4) = 0;
        *(s16 *)(a->parts[i] + 8) = 0;
        *(s16 *)(a->parts[i] + 0xA) = 0;
        *(s16 *)(a->parts[i] + 0xC) = 0;
        f_SetActorPartModel(a->parts[i], 0xC, i + 0x33);
        a->parts[i][0x3F] = 0;
    }
}

extern PartInit D_80133048[];
void func_80116634(PartsOwner *a)
{
    s32 i;
    u8 *q;
    PartInit *t;

    a->pad[8] = 2;
    if (g_FreeModelPartCount < a->pad[8]) {
        a->pad[4] = 3;
        return;
    }
    a->pad[9] = 2;
    a->pad[0xD] = 0;
    a->pad[0xB] = 0;
    *(s16 *)(a->pad + 0x54) = 0;
    *(s16 *)(a->pad + 0x56) = 0;
    *(s16 *)(a->pad + 0x58) = 0;
    for (i = 0; i < a->pad[8]; i++) {
        q = f_AllocateActorModelPart();
        a->parts[i] = q;
        *(s16 *)(q + 6) = D_80133048[i].v[0];
        *(s16 *)(a->parts[i] + 0) = D_80133048[i].v[1];
        *(s16 *)(a->parts[i] + 2) = D_80133048[i].v[2];
        *(s16 *)(a->parts[i] + 4) = D_80133048[i].v[3];
        *(s16 *)(a->parts[i] + 8) = 0;
        *(s16 *)(a->parts[i] + 0xA) = 0;
        *(s16 *)(a->parts[i] + 0xC) = 0;
        f_SetActorPartModel(a->parts[i], 0xC, i + 0x25);
    }
    *(s16 *)(a->parts[1] + 0xC) = 0x1000;
    a->pad[0x2B] = 0;
}

typedef struct {
    u8 pad[0xD0];
    u8 *d0;
    u8 pad2[8];
    u8 *dc;
} T_6764;
void func_80116764(u8 *a) {
    u8 *p;
    u8 *t;
    u8 *q;

    switch (a[0x5E]) {
    case 0:
        p = PTR_AT(a, 0x10);
        S16_AT(a, 0x2E) = S16_AT(PTR_AT(p, 0xC0), 0x2C) + ((rcos(S16_AT(p, 0x56)) * 50) >> 12);
        S16_AT(a, 0x32) = S16_AT(PTR_AT(p, 0xC0), 0x30);
        S16_AT(a, 0x36) = S16_AT(PTR_AT(p, 0xC0), 0x34) - ((rsin(S16_AT(p, 0x56)) * 50) >> 12);
        S16_AT(a, 0x56) = S16_AT(p, 0x56);
        break;
    case 1:
        t = g_Tomba;
        S16_AT(a, 0x2E) = (S32_AT(((T_6764 *)t)->d0, 0x2C) + S32_AT(((T_6764 *)t)->dc, 0x2C)) / 2;
        S16_AT(a, 0x32) = (S32_AT(((T_6764 *)t)->d0, 0x30) + S32_AT(((T_6764 *)t)->dc, 0x30)) / 2 + 0x20;
        S16_AT(a, 0x36) = (S32_AT(((T_6764 *)t)->d0, 0x34) + S32_AT(((T_6764 *)t)->dc, 0x34)) / 2;
        S16_AT(a, 0x56) = S16_AT(t, 0x56);
        break;
    case 2:
        switch (a[5]) {
        case 1:
            q = PTR_AT(a, 0xC4);
            if (S16_AT(q, 0xC) > 0x800) {
                S16_AT(q, 0xC) -= 0x40;
                if (S16_AT(q, 0xC) <= 0x800) {
                    S16_AT(PTR_AT(a, 0xC4), 0xC) = 0x800;
                    a[5] = 2;
                }
            }
        case 0:
        case 2:
            p = PTR_AT(a, 0x10);
            S16_AT(a, 0x2E) = S16_AT(PTR_AT(p, 0xC0), 0x2C) + ((rcos(S16_AT(p, 0x56)) * 120) >> 12);
            S16_AT(a, 0x32) = S16_AT(PTR_AT(p, 0xD0), 0x30) + 0x14;
            S16_AT(a, 0x36) = S16_AT(PTR_AT(p, 0xC0), 0x34) - ((rsin(S16_AT(p, 0x56)) * 120) >> 12);
            S16_AT(a, 0x56) = (S16_AT(p, 0x56) + 0xC00) & 0xFFF;
            break;
        }
        break;
    }
    f_TestAndQueueActorForRender(a);
    if (a[1] != 0) {
        f_UpdateActorUnscaledModelTransforms(a);
    }
}

void func_80116A0C(u8 *a) {
    s16 v[6];
    u8 *t = g_Tomba;
    switch (a[5]) {
    case 0:
        S16_AT(a, 0x40) = 0xC;
        a[5]++;
    case 1:
        if (--S16_AT(a, 0x40) != -1) {
            return;
        }
        a[5]++;
        break;
    case 2:
        f_PositionActorFromModelParts(a, 0, S32_AT(t, 0xDC), S32_AT(t, 0xD0), 0);
        U16_AT(a, 0x32) -= 0x20;
        if (PTR_AT(a, 0x10)[0xBF] != 0) {
            S16_AT(a, 0x40) = 0x10;
            a[5]++;
        }
        break;
    case 3:
        if (--S16_AT(a, 0x40) == -1) {
            a[5]++;
            f_PlaySoundEffect(2, 0xE, 0);
        }
        U16_AT(a, 0x32) += 0xA;
        break;
    case 4:
        a[4] = 3;
        PTR_AT(a, 0x10)[0xBF] = 0;
        v[1] = 0x222E;
        v[3] = -0xA00;
        v[5] = 0x277E;
        f_SpawnTransientEffectAtFixedPosition(0x802, v, -0x32);
        f_PlaySoundEffect(0x38, 5, 0);
        break;
    }
    a[1] = 1;
}

extern u8 D_800BFA3C;
extern s32 g_FileTableEntry10_s32;
extern void *g_FileTableEntry10;
extern u8 D_8013FF68[];
/* func_80117048, inlined */
static inline void func_80117048_inl(void *arg0) {
    if (D_800BFA2C != 0) {
        S8_AT(arg0, 6) = 0xA;
    } else {
        S8_AT(arg0, 6) = 0;
    }
    f_InitializeSinglePartActorModel(arg0, 0xC, 0x14);
    S16_AT(arg0, 0x56) = -0x400;
}
/* func_801171EC, inlined */
static inline void func_801171EC_inl(u8 *p)
{
    *(s32 *)(p + 0x3C) = g_FileTableEntry10_s32;
    f_StartActorTimedFrameSequence(p, D_8013FF68, 0xC);
    p[0xB] = 0x10;
    *(s16 *)(p + 0x2E) = 0x67E;
    *(s16 *)(p + 0x32) = -0xAF0;
    p[0xD] = 0;
    *(s16 *)(p + 0x5C) = 0;
    *(s16 *)(p + 0x5A) = 0;
    p[0x47] = 0;
    p[8] = 0;
    *(s16 *)(p + 0x36) = 0x1AC2;
}
/* func_801173EC, inlined */
static inline void func_801173EC_inl(u8 *p)
{
    *(s32 *)(p + 0x3C) = g_FileTableEntry10_s32;
    f_StartActorTimedFrameSequence(p, D_8013FF68, 0xD);
    p[0xB] = 0x10;
    *(s16 *)(p + 0x5C) = 0;
    *(s16 *)(p + 0x5A) = 0;
    p[0x47] = 0;
    p[8] = 0xF0;
}
/* func_801174A4, inlined */
static inline void func_801174A4_inl(u8 *a)
{
    *(void **)(a + 0x3C) = g_FileTableEntry10;
    f_StartActorTimedFrameSequence(a, D_8013FF68, 0x7);
    a[0xD] = 0;
    *(s16 *)(a + 0x5C) = 0;
    a[0xB] = 0x10;
    *(s16 *)(a + 0x5A) = 0;
    a[0x47] = 0;
    a[8] = 0;
}
/* func_801175FC, inlined */
static inline void func_801175FC_inl(u8 *p)
{
    *(s32 *)(p + 0x3C) = g_FileTableEntry10_s32;
    f_StartActorTimedFrameSequence(p, D_8013FF68, 0x10);
    p[0xB] = 0x10;
    p[0xD] = 1;
    *(s16 *)(p + 0x5C) = 0;
    *(s16 *)(p + 0x5A) = 0;
    p[0x47] = 0;
    p[8] = 0xF0;
}
/* func_80117294, inlined */
static inline void func_80117294_inl(u8 *p)
{
    switch (p[5]) {
    case 0:
        if (D_800BFA3C) {
            p[5] = 1;
        }
        break;
    case 1:
        p[1] = 1;
        f_UpdateActorUnscaledModelTransforms(p);
        break;
    }
}
/* func_801174FC, inlined */
static inline void func_801174FC_inl(void *arg0) {
    void *temp_s0;

    temp_s0 = VOIDP_AT(arg0, 0x10);
    S16_AT(arg0, 0x2E) = (s16) (U16_AT(VOIDP_AT(temp_s0, 0xC0), 0x2C) + ((s32) (rcos(S16_AT(temp_s0, 0x56)) * 0x32) >> 0xC));
    U16_AT(arg0, 0x32) = (u16) U16_AT(VOIDP_AT(temp_s0, 0xC0), 0x30);
    S16_AT(arg0, 0x36) = (s16) (U16_AT(VOIDP_AT(temp_s0, 0xC0), 0x34) - ((s32) (rsin(S16_AT(temp_s0, 0x56)) * 0x32) >> 0xC));
    U16_AT(arg0, 0x56) = (u16) S16_AT(temp_s0, 0x56);
    f_TestAndQueueActorForRender(arg0);
}
void func_80116B88(u8 *a)
{
    switch (a[4]) {
    case 0:
        a[4] = 1;
        switch (a[3]) {
        case 1:
            func_80117048_inl(a);
            break;
        case 2:
            f_InitializeClownStatueActor(a);
            break;
        case 3:
            func_801171EC_inl(a);
            break;
        case 4:
            func_80116538(a);
            break;
        case 5:
            f_InitializeSinglePartActorModel(a, 0xC, 0x37);
            f_UpdateActorUnscaledModelTransforms(a);
            break;
        case 6:
            func_80116634(a);
            break;
        case 7:
            func_801173EC_inl(a);
            break;
        case 8:
            func_801174A4_inl(a);
            break;
        case 9:
            func_801175FC_inl(a);
            break;
        }
        break;
    case 1:
        switch (a[3]) {
        case 1:
            if (g_SceneState[0xE] == 0 || g_SceneState[0xF] != 6) {
                break;
            }
            f_MarkAndQueueActorForRenderByClass(a);
            switch (a[6]) {
            case 0:
                if (D_800BFA2C == 1) {
                    f_PlaySoundEffect(0x85, 0, 0);
                    a[6]++;
                }
                break;
            case 1:
                *(s16 *)(a + 0x56) -= 0x40;
                if (*(s16 *)(a + 0x56) < -0xA40) {
                    D_800BFA2C = 2;
                    *(s16 *)(a + 0x56) = -0xA00;
                    a[6]++;
                }
                break;
            }
            if (a[1] != 0) {
                f_UpdateActorUnscaledModelTransforms(a);
            }
            break;
        case 2:
            f_UpdateClownStatueDestructionSequence(a);
            break;
        case 3:
            if (g_InsideWeaponlessInterior == 0) {
                a[4] = 3;
                break;
            }
            f_TestAndQueueActorForRender(a);
            break;
        case 4:
            func_80117294_inl(a);
            break;
        case 5:
            f_TestAndQueueActorForRender(a);
            break;
        case 6:
            func_80116764(a);
            break;
        case 7:
            func_80116A0C(a);
            break;
        case 8:
            func_801174FC_inl(a);
            break;
        case 9:
            if (g_InsideWeaponlessInterior == 0) {
                a[4] = 3;
                break;
            }
            a[1] = 1;
            f_AdvanceActorTimedFrameSequence(a);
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

void func_80117048(void *arg0) {
    if (D_800BFA2C != 0) {
        S8_AT(arg0, 6) = 0xA;
    } else {
        S8_AT(arg0, 6) = 0;
    }
    f_InitializeSinglePartActorModel(arg0, 0xC, 0x14);
    S16_AT(arg0, 0x56) = -0x400;
}

void func_8011709C(u8 *a) {
    u8 *s = g_SceneState;
    if (s[0xE] == 0) {
        return;
    }
    if (s[0xF] != 6) {
        return;
    }
    f_MarkAndQueueActorForRenderByClass(a);
    switch (a[6]) {
    case 0:
        if (D_800BFA2C == 1) {
            f_PlaySoundEffect(0x85, 0, 0);
            a[6]++;
        }
        break;
    case 1:
        S16_AT(a, 0x56) -= 0x40;
        if (S16_AT(a, 0x56) < -0xA40) {
            D_800BFA2C = 2;
            S16_AT(a, 0x56) = -0xA00;
            a[6]++;
        }
        break;
    }
    if (a[1] != 0) {
        f_UpdateActorUnscaledModelTransforms(a);
    }
}

void func_80116B88();
u8 *func_8011718C(void *a0)
{
    u8 *r = f_AllocateActor(a0, 0, 3, 0x10);

    if (r == 0) {
        return 0;
    }
    r[3] = 3;
    *(void **)(r + 0x1C) = func_80116B88;
    *(void **)(r + 0x10) = a0;
    r[0x28] |= 0x80;
    return r;
}

void func_801171EC(u8 *p)
{
    *(s32 *)(p + 0x3C) = g_FileTableEntry10_s32;
    f_StartActorTimedFrameSequence(p, D_8013FF68, 0xC);
    p[0xB] = 0x10;
    *(s16 *)(p + 0x2E) = 0x67E;
    *(s16 *)(p + 0x32) = -0xAF0;
    p[0xD] = 0;
    *(s16 *)(p + 0x5C) = 0;
    *(s16 *)(p + 0x5A) = 0;
    p[0x47] = 0;
    p[8] = 0;
    *(s16 *)(p + 0x36) = 0x1AC2;
}

void func_8011725C(void *arg0) {
    if (g_InsideWeaponlessInterior == 0) {
        S8_AT(arg0, 4) = 3;
        return;
    }
    f_TestAndQueueActorForRender();
}

void func_80117294(u8 *p)
{
    switch (p[5]) {
    case 0:
        if (D_800BFA3C) {
            p[5] = 1;
        }
        break;
    case 1:
        p[1] = 1;
        f_UpdateActorUnscaledModelTransforms(p);
        break;
    }
}

void func_801172F0(void *a)
{
    f_InitializeSinglePartActorModel(a, 0xC, 0x37);
    f_UpdateActorUnscaledModelTransforms(a);
}

void func_80117324(void) {
    f_TestAndQueueActorForRender();
}

extern u8 D_80017FE8[];
extern s32 g_FileTableEntry4;
extern u8 D_8014005C_u8Array[];
extern s32 g_FileTableEntry14;
u8 *func_80117344(void *a0, u8 a1)
{
    u8 *r = f_AllocateActor(a0, 2, 3, 0x10);

    if (r == 0) {
        return 0;
    }
    r[3] = 6;
    *(void **)(r + 0x1C) = func_80116B88;
    *(void **)(r + 0x10) = a0;
    r[0x5E] = a1;
    return r;
}

void func_80116B88();
u8 *func_801173A8(void *owner)
{
    u8 *e = f_AllocateActor(owner, 0, 3, 0x10);

    if (e != 0) {
        *(void **)(e + 0x1C) = func_80116B88;
        e[3] = 7;
    }
    return e;
}

extern u16 g_Tomba_appearanceFlags;
extern u16 g_PurifiedAreas;
void func_801173EC(u8 *p)
{
    *(s32 *)(p + 0x3C) = g_FileTableEntry10_s32;
    f_StartActorTimedFrameSequence(p, D_8013FF68, 0xD);
    p[0xB] = 0x10;
    *(s16 *)(p + 0x5C) = 0;
    *(s16 *)(p + 0x5A) = 0;
    p[0x47] = 0;
    p[8] = 0xF0;
}

u8 *func_80117444(void *a0)
{
    u8 *r = f_AllocateActor(a0, 0, 3, 0x10);

    if (r == 0) {
        return 0;
    }
    r[3] = 8;
    *(void **)(r + 0x1C) = func_80116B88;
    *(void **)(r + 0x10) = a0;
    r[0x28] |= 0x80;
    return r;
}

void func_801174A4(u8 *a)
{
    *(void **)(a + 0x3C) = g_FileTableEntry10;
    f_StartActorTimedFrameSequence(a, D_8013FF68, 0x7);
    a[0xD] = 0;
    *(s16 *)(a + 0x5C) = 0;
    a[0xB] = 0x10;
    *(s16 *)(a + 0x5A) = 0;
    a[0x47] = 0;
    a[8] = 0;
}

void func_801174FC(void *arg0) {
    void *temp_s0;

    temp_s0 = VOIDP_AT(arg0, 0x10);
    S16_AT(arg0, 0x2E) = (s16) (U16_AT(VOIDP_AT(temp_s0, 0xC0), 0x2C) + ((s32) (rcos(S16_AT(temp_s0, 0x56)) * 0x32) >> 0xC));
    U16_AT(arg0, 0x32) = (u16) U16_AT(VOIDP_AT(temp_s0, 0xC0), 0x30);
    S16_AT(arg0, 0x36) = (s16) (U16_AT(VOIDP_AT(temp_s0, 0xC0), 0x34) - ((s32) (rsin(S16_AT(temp_s0, 0x56)) * 0x32) >> 0xC));
    U16_AT(arg0, 0x56) = (u16) S16_AT(temp_s0, 0x56);
    f_TestAndQueueActorForRender(arg0);
}

void func_80116B88();
u8 *func_801175B8(void *a)
{
    u8 *r = f_AllocateActor(a, 0, 3, 0x10);

    if (r != NULL) {
        *(void **)(r + 0x1C) = func_80116B88;
        r[3] = 0x9;
    }
    return r;
}

void func_801175FC(u8 *p)
{
    *(s32 *)(p + 0x3C) = g_FileTableEntry10_s32;
    f_StartActorTimedFrameSequence(p, D_8013FF68, 0x10);
    p[0xB] = 0x10;
    p[0xD] = 1;
    *(s16 *)(p + 0x5C) = 0;
    *(s16 *)(p + 0x5A) = 0;
    p[0x47] = 0;
    p[8] = 0xF0;
}

void func_8011765C(void *arg0) {
    S8_AT(arg0, 1) = 1;
    f_AdvanceActorTimedFrameSequence();
}

extern u8 g_Tomba_back;
void func_80117680(u8 *a)
{
    u8 *t;
    u8 *p;

    switch (a[4]) {
    case 0:
        if (g_Tomba_back != 0) {
            f_ClearBackItem();
        }
        if (f_InitializeSinglePartActorModel(a, 0xC, 0xB) != 0) {
            break;
        }
        *(s16 *)(a + 0x88) = -0x5A;
        *(s16 *)(a + 0x8A) = 0;
        *(s16 *)(a + 0x8C) = 0;
        *(s16 *)(a + 0x58) = 0;
        *(s16 *)(a + 0x54) = 0;
        *(s16 *)(a + 0x56) = 0x400;
        f_UpdateActorUnscaledModelTransforms(a);
        D_800BF860_u8Ptr = a;
        a[4]++;
        break;
    case 1:
        switch (a[5]) {
        case 0:
            t = g_Tomba;
            if (*(s16 *)(t + 0x17E) & 0x8200) {
                break;
            }
            a[1] = t[1];
            f_AttachActorToTombaModelPart(a, a + 0x88, 0, 0);
            if (D_800BFA2C == 0xC) {
                *(s16 *)(a + 0x2E) = 0x21FC;
                *(s16 *)(a + 0x32) = -0x9C4;
                *(s16 *)(a + 0x36) = 0x34D2;
                a[4] = 0;
                a[5] = 2;
                f_UpdateActorUnscaledModelTransforms(a);
            }
            break;
        case 3:
            if (D_800BFA2C == 0x10) {
                a[4] = 3;
                break;
            }
        case 1:
            p = *(u8 **)(a + 0x10);
            a[1] = p[1];
            switch (a[6]) {
            case 0:
                *(s16 *)(a + 0x8C) = 0;
                *(s16 *)(a + 0x8A) = 0;
                *(s16 *)(a + 0x88) = 0;
                *(s16 *)(a + 0x58) = 0;
                a[6]++;
                break;
            case 1:
                *(s16 *)(a + 0x2E) = *(s16 *)(*(u8 **)(p + 0xDC) + 0x2C);
                *(s16 *)(a + 0x32) = *(s16 *)(*(u8 **)(p + 0xDC) + 0x30) + 0x32;
                *(s16 *)(a + 0x36) = *(s16 *)(*(u8 **)(p + 0xDC) + 0x34);
                break;
            }
            f_UpdateActorUnscaledModelTransforms(a);
            break;
        case 2:
            if (D_800BFA2C == 0xD) {
                a[5] = 3;
            }
            a[1] = 1;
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

void func_80117680();
u8 *func_801178E4(s32 unused)
{
    u8 *r = f_AllocateActorRecordByType(1, 3, 1);

    if (r == 0) {
        return 0;
    }
    r[2] = 0x12;
    r[3] = 0;
    *(void **)(r + 0x1C) = func_80117680;
    r[0x28] |= 0x80;
    return r;
}

void func_8011793C(u8 *a) {
    s16 *p = (s16 *)(a + 0x60);

    switch (a[5]) {
    case 0:
        if (p[0] == 1) {
            a[5] = 1;
        }
        break;
    case 1:
        if (p[0] == 0) {
            a[6] = 0;
            a[5] = 2;
        }
        break;
    case 2:
        if (p[0] == 0) {
            switch (a[6]) {
            case 0:
                p[4] = 0x400;
                p[3] = -0xC80 - p[2];
                a[6]++;
                break;
            case 1:
                p[4] += 0xF0;
                if (p[4] >= 0x1000) {
                    p[3] >>= 1;
                    if (p[3] == 0) {
                        p[3] = 0;
                        p[4] = 0;
                        a[5] = 0;
                    } else {
                        p[4] &= 0xFFF;
                    }
                }
                p[2] = ((rsin(p[4]) * p[3]) >> 12) - 0xC80;
                break;
            }
} else {
            p[0] = 1;
        }
        break;
    }
    p[0] = 0;
}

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
    u16 pad2;
    s16 x3, y3;
    u8 u3, v3;
    u16 pad3;
} FT4b;
typedef struct { s16 x, y, w, h; } RectB;
typedef struct { s16 x, y; } XY;
extern void SetTexWindow();
extern u32 *g_RenderOrderingTables;
extern u32 *g_UiPrimitiveCursor_u32Ptr_2;
void func_80117AB8(s32 n, XY *pt, s32 *z, u8 *uv)
{
    RectB r;
    RectB r2;
    u32 *p;
    FT4b *q;
    s32 ot = z[8];
    s32 i;
    u32 *e1, *e2, *e3;

    if (ot >= 0) {
        p = g_UiPrimitiveCursor_u32Ptr_2;
        r.x = 0;
        r.y = 0;
        r.w = 0;
        r.h = 0;
        SetTexWindow(p, &r);
        e1 = g_RenderOrderingTables + ot;
        do {
            *p = *e1 | 0x02000000;
        } while (0);
        *e1 = (u32)p;
        p += 3;
        g_UiPrimitiveCursor_u32Ptr_2 = p;
        q = (FT4b *)p;
        for (i = 0; i < n - 1; i++) {
            if (z[i] >= 0 && z[i + 1] >= 0 && (pt[i].x < 0x140 || pt[i + 1].x < 0x140) &&
                (pt[i].y < 0xF0 || pt[i + 1].y < 0xF0)) {
                q->rgbc = 0x2D808080;
                q->clut = 0x3B3F;
                q->tpage = 0xE;
                q->x0 = q->x2 = pt[i].x;
                q->x1 = q->x3 = pt[i + 1].x;
                q->y0 = pt[i].y;
                q->y1 = pt[i + 1].y;
                q->y2 = pt[i].y + 4;
                q->y3 = pt[i + 1].y + 4;
                q->u0 = q->u2 = uv[i];
                q->u1 = q->u3 = uv[i + 1];
                q->v0 = q->v1 = 0x40;
                q->v2 = q->v3 = 0x48;
                do {
                    e2 = g_RenderOrderingTables + ot;
                    q->tag = *e2 | 0x09000000;
                } while (0);
                *e2 = (u32)q;
                q++;
            }
        }
        g_UiPrimitiveCursor_u32Ptr_2 = (u32 *)q;
        r2.y = 0x40;
        r2.w = 0x18;
        r2.x = 0;
        r2.h = 8;
        SetTexWindow(q, &r2);
        e3 = g_RenderOrderingTables + ot;
        do {
            q->tag = *e3 | 0x02000000;
        } while (0);
        *e3 = (u32)q;
        g_UiPrimitiveCursor_u32Ptr_2 = (u32 *)q + 3;
    }
}

extern u8 g_ViewMatrix_u8Array[];
void func_80117D4C(u8 *a) {
    s32 xy[16];
    s32 otz[16];
    u8 col[16];
    s16 v[4];
    s16 *q = (s16 *)(a + 0x60);
    s32 *o;
    s32 i, ang, z1, z2, sh, k;
    s32 h, d1, d2;
    s16 t;
    u8 c;
    SetRotMatrix(g_ViewMatrix_u8Array);
    SetTransMatrix(g_ViewMatrix_u8Array);
    ang = 0;
    i = 0;
    h = q[2] + 0xC80;
    d1 = q[1] - 0x24A0;
    d2 = q[1] - 0x2E9E;
    v[0] = 0x26A0;
    for (; i < 8; i++) {
        v[1] = ((rsin(ang) * h) >> 12) - 0xC80;
        t = i * d1 / 8 + 0x24A0;
        v[2] = t;
        c = (t - 0x24A0) * 216 / 2558;
        col[i] = c;
        otz[i] = func_8003F7A0(v, &xy[i]);
        t = i * d2 / 8 + 0x2E9E;
        v[2] = t;
        k = 15 - i;
        c = (t - 0x24A0) * 216 / 2558;
        col[k] = c;
        otz[k] = func_8003F7A0(v, &xy[k]);
        o = &otz[i];
        sh = *o >> 10;
        *o = (*o >> sh) + (sh << 9);
        if ((u32)(*o - 4) >= 0x7FC) {
            *o = -1;
        }
        o = &otz[k];
        sh = *o >> 10;
        *o = (*o >> sh) + (sh << 9);
        if ((u32)(*o - 4) >= 0x7FC) {
            *o = -1;
        }
        ang += 0x80;
    }
    func_80117AB8(0x10, (XY *)xy, otz, col);
}

void func_80117FE0(u8 *a) {
    s32 xy[16];
    s32 otz[16];
    u8 col[16];
    s16 v[4];
    s16 *q = (s16 *)(a + 0x60);
    s32 *o;
    s32 i, x, y, z, dx, dy, dz, r, sh, tx, ty, tz;
    if (q[0] == 0) {
        return;
    }
    SetRotMatrix(g_ViewMatrix_u8Array);
    SetTransMatrix(g_ViewMatrix_u8Array);
    i = 0;
    z = 0;
    y = 0;
    dx = q[6] - q[2];
    x = 0;
    dy = q[7] - q[3];
    dz = q[8] - q[4];
    for (; i < 16; i++) {
        tx = x / 16;
        ty = y / 16;
        tz = z / 16;
        v[0] = q[2] + tx;
        v[1] = q[3] + ty;
        v[2] = q[4] + tz;
        col[i] = (u32)f_ApproximateVectorLength3D(tx, ty, tz) >> 4;
        r = func_8003F7A0(v, &xy[i]);
        o = &otz[i];
        sh = r >> 10;
        *o = (r >> sh) + (sh << 9);
        if ((u32)(*o - 4) >= 0x7FC) {
            *o = -1;
        }
        z += dz;
        y += dy;
        x += dx;
    }
    func_80117AB8(0x10, xy, otz, col);
}

extern u8 *D_800BF864_u8Ptr;
void func_80118184(u8 *a)
{
    switch (a[4]) {
    case 0:
        if (a[3] == 0) {
            s16 *p = (s16 *)(a + 0x60);
            p[0] = 0;
            p[1] = 0x299F;
            p[2] = -0xC80;
            D_800BF864_u8Ptr = a;
        }
        a[4]++;
        break;
    case 1:
        switch (a[3]) {
        case 0:
            func_8011793C(a);
            func_80117D4C(a);
            break;
        case 1:
            func_80117FE0(a);
            break;
        }
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

extern void *D_800BF864;
void func_80118270(void *arg0) {
    void *temp_v1;

    temp_v1 = arg0 + 0x60;
    S16_AT(arg0, 0x60) = 0;
    S16_AT(temp_v1, 2) = 0x299F;
    S16_AT(temp_v1, 4) = -0xC80;
    D_800BF864 = arg0;
}

/* Allocates a linked actor with class parameters 0, 3, and 0x18, sets its callback to 80118184, stores the
 * well-lid actor as its linked object, and returns the new actor or null. The well-lid controller retains it
 * at field +0x14. */
u8 *f_SpawnWellLidLinkedActor(void *a0)
{
    u8 *r = f_AllocateActor(a0, 0, 3, 0x18);

    if (r == 0) {
        return 0;
    }
    r[3] = 1;
    *(void **)(r + 0x1C) = func_80118184;
    *(void **)(r + 0x10) = a0;
    return r;
}

extern u8 D_800BF9D6;
extern const u16 D_80133058[];
extern const u16 D_8013305E[];
extern const u16 D_80133064[];
extern u8 g_CameraState_mode;
#define SND() \
    if ((g_FrameCounter & 7) == 0) { \
        f_PlaySoundEffect(0x2D, 0x14, -0x50); \
    }
/* Runs the pre-gear Circus bridge/seesaw launch sequence and advances bridge/gear progress through states
 * two, four, and seven. */
void f_UpdateCircusSeesawLaunchedActorSequence(u8 *a)
{
    s16 dx;
    s16 dz;
    s16 d;
    s32 t;
    const u16 *q;
    u8 *m;
    s16 ang;

    if (a[5] != 0) {
        a[1] = 1;
    }
    switch (a[5]) {
    case 0:
        if (D_800BF9D6 != 2) {
            break;
        }
        f_SetCameraMode(8);
        f_SetCameraFocusPosition(a + 0x2C);
        f_SetActorAnimation(a, 1, 4);
        {
            const u16 *p = D_80133058;
            dz = p[2] - U16_AT(a, 0x36);
            dx = D_80133058[0] - U16_AT(a, 0x2E);
            S16_AT(a, 0x56) = -ratan2(dz, dx);
            S16_AT(a, 0x48) = rcos(S16_AT(a, 0x56)) >> 4;
            S16_AT(a, 0x4C) = -rsin(S16_AT(a, 0x56)) >> 4;
            d = SquareRoot0(dx * dx + dz * dz);
            t = p[1] - U16_AT(a, 0x32);
            S16_AT(a, 0x4A) = -rsin(-ratan2((s16)t, d)) >> 4;
        }
        S16_AT(a, 0x44) = 0x1400;
        a[5]++;
        break;
    case 1: {
        f_SetCameraFocusPosition(a + 0x2C);
        S32_AT(a, 0x2C) += S16_AT(a, 0x48) * S16_AT(a, 0x44);
        S32_AT(a, 0x30) += S16_AT(a, 0x4A) * S16_AT(a, 0x44);
        S32_AT(a, 0x34) += S16_AT(a, 0x4C) * S16_AT(a, 0x44);
        q = D_80133058;
        if ((s16)D_80133058[0] > S16_AT(a, 0x2E)) {
            SND();
            break;
        }
        S16_AT(a, 0x50) = 0xA00;
        U16_AT(a, 0x2E) = D_80133058[0];
        U16_AT(a, 0x32) = q[1];
        {
            u16 z;
            s32 n;
            n = a[5];
            z = q[2];
            a[5] = n + 1;
            U16_AT(a, 0x36) = z;
        }
        break;
    }
    case 2: {
        q = D_80133058;
        f_StepActorYawTowardAngle(a, 0x400, 0x50);
        S16_AT(a, 0x50) -= 0x80;
        if (S16_AT(a, 0x50) < 0x400) {
            S16_AT(a, 0x50) = 0x400;
        }
        S32_AT(a, 0x30) += S16_AT(a, 0x50) << 8;
        if (S16_AT(a, 0x32) < (s16)q[1] + 0xC8) {
            SND();
            break;
        }
        f_SetActorAnimation(a, 0, 8);
        S16_AT(a, 0x56) = 0x400;
        U16_AT(a, 0x32) = q[1] + 0xC8;
        a[5]++;
        break;
    }
    case 3:
        if (D_800BF9D6 != 3) {
            break;
        }
        f_SetActorAnimation(a, 1, 4);
        {
            const u16 *p = D_8013305E;
            dz = p[2] - U16_AT(a, 0x36);
            dx = D_8013305E[0] - U16_AT(a, 0x2E);
            S16_AT(a, 0x56) = -ratan2(dz, dx);
            S16_AT(a, 0x48) = rcos(S16_AT(a, 0x56)) >> 4;
            S16_AT(a, 0x4C) = -rsin(S16_AT(a, 0x56)) >> 4;
            d = SquareRoot0(dx * dx + dz * dz);
            t = p[1] - U16_AT(a, 0x32);
            S16_AT(a, 0x4A) = -rsin(-ratan2((s16)t, d)) >> 4;
        }
        S16_AT(a, 0x44) = 0x2000;
        a[5]++;
        break;
    case 4: {
        S32_AT(a, 0x2C) += S16_AT(a, 0x48) * S16_AT(a, 0x44);
        S32_AT(a, 0x30) += S16_AT(a, 0x4A) * S16_AT(a, 0x44);
        S32_AT(a, 0x34) += S16_AT(a, 0x4C) * S16_AT(a, 0x44);
        q = D_8013305E;
        if (S16_AT(a, 0x36) < (s16)q[2]) {
            f_SetActorAnimation(a, 2, 4);
            U16_AT(a, 0x2E) = D_8013305E[0];
            U16_AT(a, 0x32) = q[1];
            U16_AT(a, 0x36) = q[2];
            D_800BF9D6 = 4;
            D_800BF860_u8Ptr = 0;
            a[5]++;
            break;
        }
        SND();
        break;
    }
    case 5:
        m = D_800BF860_u8Ptr;
        if (m == 0) {
            break;
        }
        f_SetActorAnimation(a, 0, 4);
        *(u8 **)(a + 0x10) = m;
        S16_AT(a, 0x64) = U16_AT(m, 0x36) - U16_AT(a, 0x36);
        a[5]++;
        break;
    case 6:
        m = *(u8 **)(a + 0x10);
        if (m[5] == 0) {
            break;
        }
        ang = S16_AT(*(u8 **)(m + 0xC4), 0xC);
        U16_AT(a, 0x32) = U16_AT(m, 0x32) - ((rsin(ang) * S16_AT(a, 0x64) >> 12) + 0x96);
        U16_AT(a, 0x36) = U16_AT(m, 0x36) - (rcos(ang) * S16_AT(a, 0x64) >> 12);
        if (m[5] < 2) {
            break;
        }
        {
            const u16 *p = D_80133064;
            dz = p[2] - U16_AT(a, 0x36);
            dx = D_80133064[0] - U16_AT(a, 0x2E);
            S16_AT(a, 0x56) = -ratan2(dz, dx);
            S16_AT(a, 0x48) = rcos(S16_AT(a, 0x56)) >> 4;
            S16_AT(a, 0x4C) = -rsin(S16_AT(a, 0x56)) >> 4;
            d = SquareRoot0(dx * dx + dz * dz);
            t = p[1] - U16_AT(a, 0x32);
            S16_AT(a, 0x4A) = -rsin(-ratan2((s16)t, d)) >> 4;
        }
        S16_AT(a, 0x60) = -0x3200;
        S16_AT(a, 0x62) = 0x1A0;
        S16_AT(a, 0x44) = 0x1000;
        g_CameraState_mode = 8;
        f_SetCameraFocusPosition(a + 0x2C);
        a[5]++;
        break;
    case 7:
        if (S16_AT(a, 0x60) >= 0) {
            a[5] = 8;
            S16_AT(a, 0x62) = (s16)U16_AT(a, 0x62) >> 2;
        }
    case 8: {
        s32 c;
        f_SetCameraFocusPosition(a + 0x2C);
        S32_AT(a, 0x2C) += S16_AT(a, 0x48) * S16_AT(a, 0x44);
        S32_AT(a, 0x34) += S16_AT(a, 0x4C) * S16_AT(a, 0x44);
        S32_AT(a, 0x30) += S16_AT(a, 0x4A) * S16_AT(a, 0x44);
        q = D_80133064;
        S16_AT(a, 0x60) += U16_AT(a, 0x62);
        if (S16_AT(a, 0x60) > 0x1800) {
            S16_AT(a, 0x60) = 0x1800;
        }
        S32_AT(a, 0x30) += S16_AT(a, 0x60) << 8;
        if (S16_AT(a, 0x2E) > (s16)D_80133064[0]) {
            SND();
            break;
        }
        f_SetActorAnimation(a, 1, 4);
        /* volatile: stops cse keeping the pre-call const read in a saved register */
        U16_AT(a, 0x2E) = *(volatile u16 *)D_80133064;
        {
            u16 z = q[2];
            a[5] = 9;
            U16_AT(a, 0x36) = z;
        }
        break;
    }
    case 9: {
        f_SetCameraFocusPosition(a + 0x2C);
        q = D_80133064;
        f_StepActorYawTowardAngle(a, 0, 0x80);
        S16_AT(a, 0x60) += U16_AT(a, 0x62);
        if (S16_AT(a, 0x60) > 0x1800) {
            S16_AT(a, 0x60) = 0x1800;
        }
        S32_AT(a, 0x30) += S16_AT(a, 0x60) << 8;
        if ((s16)q[1] > S16_AT(a, 0x32)) {
            SND();
            break;
        }
        f_SetActorAnimation(a, 2, 4);
        S16_AT(a, 0x60) = -0x1800;
        S16_AT(a, 0x40) = 0;
        S16_AT(a, 0x56) = 0;
        U16_AT(a, 0x32) = q[1];
        a[5]++;
        break;
    }
    case 10: {
        u16 t;
        q = D_80133064;
        S16_AT(a, 0x60) += U16_AT(a, 0x62);
        if (S16_AT(a, 0x60) > 0x1800) {
            S16_AT(a, 0x60) = 0x1400;
        }
        S32_AT(a, 0x30) += S16_AT(a, 0x60) << 8;
        if (S16_AT(a, 0x60) < 0) {
            goto snd;
        }
        if ((s16)q[1] <= S16_AT(a, 0x32)) {
            U16_AT(a, 0x32) = q[1];
            S16_AT(a, 0x40)++;
            if (S16_AT(a, 0x40) >= 3) {
                D_800BF9D6 = 7;
                f_SetActorAnimation(a, 0, 4);
                a[0x5E] = 1;
                a[5] = 0;
                break;
            }
            S16_AT(a, 0x60) = -0x1800;
            break;
        }
    snd:
        SND();
        break;
        }
    }
}

extern u16 D_8013306A[];
/* Runs the later launch/fall sequence after Circus bridge/gear progress reaches eleven. */
void f_UpdateCircusSeesawLaunchedActorAfterGear(u8 *a) {
    s16 dx;
    s16 dz;
    s16 d;
    s32 t;
    f_TestAndQueueActorForRender(a);
    switch (a[5]) {
    case 0:
        if (D_800BF9D6 == 8) {
            f_PlaySoundEffect(0x82, 0xF, 0);
            f_SpawnTransientEffectAtFixedPosition(1, a + 0x2C, -0x14);
            S16_AT(a, 0x36) = 0x2EB8;
            S16_AT(a, 0x58) = 0x400;
            S16_AT(a, 0x50) = -0x1800;
            a[5]++;
        }
        break;
    case 1:
        S16_AT(a, 0x50) += 0x380;
        if (S16_AT(a, 0x50) > 0x1800) {
            S16_AT(a, 0x50) = 0x1800;
        }
        if (S16_AT(a, 0x2E) < 0x1741) {
            U16_AT(a, 0x2E) += 2;
        }
        S32_AT(a, 0x30) += S16_AT(a, 0x50) << 8;
        U16_AT(a, 0x56) += 0x80;
        if (S16_AT(a, 0x32) >= -0xCD0) {
            PTR_AT(a, 0x14)[5] = 1;
            S16_AT(a, 0x2E) = 0x1740;
            S16_AT(a, 0x32) = -0xCD0;
            S16_AT(a, 0x56) = 0x4B0;
            S16_AT(a, 0x58) = 0;
            S16_AT(a, 0x40) = 0;
            a[5]++;
        }
        f_SetCameraFocusPosition(a + 0x2C);
        break;
    case 2:
        S16_AT(a, 0x40)++;
        if (S16_AT(a, 0x40) >= 0x1E) {
            S16_AT(a, 0x40) = 0x3C;
            dz = D_8013306A[2] - U16_AT(a, 0x36);
            dx = D_8013306A[0] - U16_AT(a, 0x2E);
            S16_AT(a, 0x56) = -ratan2(dz, dx);
            S16_AT(a, 0x48) = rcos(S16_AT(a, 0x56)) >> 4;
            S16_AT(a, 0x4C) = -rsin(S16_AT(a, 0x56)) >> 4;
            d = SquareRoot0(dx * dx + dz * dz);
            t = D_8013306A[1] - U16_AT(a, 0x32);
            S16_AT(a, 0x4A) = -rsin(-ratan2((s16)t, d)) >> 4;
            S16_AT(a, 0x44) = 0x1800;
            f_SetActorAnimation(a, 1, 4);
            a[5]++;
        }
        break;
    case 3:
        S32_AT(a, 0x2C) += S16_AT(a, 0x48) * S16_AT(a, 0x44);
        S32_AT(a, 0x34) += S16_AT(a, 0x4C) * S16_AT(a, 0x44);
        S32_AT(a, 0x30) += S16_AT(a, 0x4A) * S16_AT(a, 0x44);
        if (--S16_AT(a, 0x40) == 0) {
            a[4] = 3;
        } else if ((g_FrameCounter & 7) == 0) {
            f_PlaySoundEffect(0x2D, 0x14, -0x50);
        }
        break;
    }
}

extern u8 g_FileTable[];
extern u8 D_80131C10[];
extern u8 D_8014106C[];
extern u8 D_800A3D18_u8Array[];
u8 *func_8012B3FC(void *a0);
/* Lifecycle wrapper for the actor moved by the Circus seesaw/bridge sequence; exact character or prop
 * identity still needs runtime confirmation. */
void f_UpdateCircusSeesawLaunchedActor(u8 *a)
{
    u8 *g;

    switch (a[4]) {
    case 0:
        g = g_FileTable;
        if (f_InitializeMultiPartActorModel(a, 9, *(s32 *)(g + 0x7C), D_80131C10) != 0) {
            break;
        }
        *(s32 *)(a + 0x3C) = *(s32 *)(g + 0x80);
        f_InitializeActorScript(a, D_8014106C, D_800A3D18_u8Array);
        f_SetActorAnimation(a, 0, 0);
        if (D_800BF9D6 == 0) {
            *(s16 *)(a + 0x2E) = 0x170C;
            *(s16 *)(a + 0x32) = -0xDAC;
            *(s16 *)(a + 0x36) = 0x2D26;
            a[0x5E] = 0;
        } else {
            *(s16 *)(a + 0x2E) = 0x16EE;
            *(s16 *)(a + 0x32) = -0xF8C;
            *(s16 *)(a + 0x36) = 0x2F3A;
            a[0x5E] = 1;
        }
        *(void **)(a + 0x14) = func_8012B3FC(a);
        a[4]++;
        break;
    case 1:
        switch (a[0x5E]) {
        case 0:
            f_UpdateCircusSeesawLaunchedActorSequence(a);
            break;
        case 1:
            f_UpdateCircusSeesawLaunchedActorAfterGear(a);
            break;
        }
        if (a[1] != 0) {
            f_AdvanceActorAnimationAndStoreCompletion(a);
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

void func_80119070(u8 *a) {
    s32 t;
    switch (a[4]) {
    case 0:
        t = g_FileTableEntry10_s32;
        a[0xD] = 0;
        a[0xB] = 0x10;
        S16_AT(a, 0x5A) = 0;
        a[8] = 0;
        *(s32 *)(a + 0x3C) = t;
        f_StartActorTimedFrameSequence(a, D_8013FF68, 9);
        S16_AT(a, 0x2E) = 0x1589;
        S16_AT(a, 0x32) = -0xCC9;
        S16_AT(a, 0x5C) = 0;
        a[0x47] = 0;
        S16_AT(a, 0x54) = 0;
        S16_AT(a, 0x56) = 0;
        S16_AT(a, 0x58) = 0;
        S16_AT(a, 0x36) = 0x275B;
        a[4]++;
    case 1:
        a[1] = 1;
        f_AdvanceActorTimedFrameSequence(a);
        switch (a[5]) {
        case 0:
            switch (a[6]) {
            case 1:
                f_StartActorTimedFrameSequence(a, D_8013FF68, 8);
                a[6]++;
                break;
            case 3:
                f_StartActorTimedFrameSequence(a, D_8013FF68, 9);
                a[6]++;
                break;
            case 5:
                S16_AT(a, 0x40) = 0xF;
                S16_AT(a, 0x42) = 0;
                a[6] = 0;
                a[5]++;
                break;
            }
            break;
        case 2:
            func_801192F0(a);
            if (a[6] == 0) {
                func_801193DC(a);
                a[6]++;
            }
        case 1:
            func_8011926C(a);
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

void func_8011926C(u8 *a)
{
    if (--*(s16 *)(a + 0x40) == 0) {
        *(s16 *)(a + 0x40) = 15;
        if (*(s16 *)(a + 0x42) == 0) {
            f_StartActorTimedFrameSequence(a, D_8013FF68, 8);
        } else {
            f_StartActorTimedFrameSequence(a, D_8013FF68, 9);
        }
        *(s16 *)(a + 0x42) ^= 1;
    }
}

extern s32 rcos();
void func_801192F0(u8 *a) {
    u8 *b = PTR_AT(a, 0x10);
    u8 *p = PTR_AT(b, 0xDC);
    u8 *q = PTR_AT(b, 0xD0);
    s16 ang = U16_AT(b, 0x56);
    s32 k;
    S16_AT(a, 0x2E) = (S32_AT(p, 0x2C) + S32_AT(q, 0x2C)) / 2;
    S16_AT(a, 0x32) = (S32_AT(p, 0x30) + S32_AT(q, 0x30)) / 2 - 0x78;
    S16_AT(a, 0x36) = (S32_AT(p, 0x34) + S32_AT(q, 0x34)) / 2;
    k = -0x3C;
    U16_AT(a, 0x2E) -= (rcos(ang) * k) >> 12;
    U16_AT(a, 0x36) -= (-rsin(ang) * k) >> 12;
}

void func_80119454();
u8 *func_801193DC(void *a)
{
    u8 *r = f_AllocateActor(a, 1, 3, 0x28);

    if (r != NULL) {
        *(void **)(r + 0x1C) = func_80119454;
    }
    return r;
}

void func_80119070();
u8 *func_80119418(void *a0)
{
    u8 *r = f_AllocateActor(a0, 0, 3, 0x27);

    if (r) {
        *(void **)(r + 0x1C) = func_80119070;
    }
    return r;
}

void func_80119454(u8 *a)
{
    u8 *p = *(u8 **)(a + 0x10);

    switch (a[4]) {
    case 0:
        if (f_InitializeSinglePartActorModel(a, 0xC, 0x29) != 0) {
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
        if (p[4] == 3) {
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

typedef struct { s16 v[5]; } PartInit5;
extern PartInit5 D_80133070[];
extern u8 D_80133098[];
/* Updates the four-part Circus gear mechanism, animates linked gears during bridge progress, and handles
 * Triangle Gear insertion/removal state. */
void f_UpdateCircusGearMechanismActor(u8 *a)
{
    s32 i;
    s32 n;
    u8 *q;
    u8 *st;
    u8 *g;
    u8 *st2;

    switch (a[4]) {
    case 0:
        n = 4;
        a[8] = n;
        if (g_FreeModelPartCount < n) {
            a[4] = 3;
            break;
        }
        a[9] = 4;
        a[4]++;
        a[0xD] = 0;
        a[0xB] = 0;
        for (i = 0; i < a[8]; i++) {
            q = f_AllocateActorModelPart();
            ((u8 **)(a + 0xC0))[i] = q;
            *(s16 *)(q + 6) = D_80133070[i].v[0];
            *(s16 *)(((u8 **)(a + 0xC0))[i] + 0) = D_80133070[i].v[1];
            *(s16 *)(((u8 **)(a + 0xC0))[i] + 2) = D_80133070[i].v[2];
            *(s16 *)(((u8 **)(a + 0xC0))[i] + 4) = D_80133070[i].v[3];
            *(s16 *)(((u8 **)(a + 0xC0))[i] + 8) = 0;
            *(s16 *)(((u8 **)(a + 0xC0))[i] + 0xA) = 0;
            *(s16 *)(((u8 **)(a + 0xC0))[i] + 0xC) = 0;
            f_SetActorPartModel(((u8 **)(a + 0xC0))[i], 0xC, D_80133070[i].v[4]);
        }
        *(s16 *)(a + 0x58) = 0;
        *(s16 *)(a + 0x54) = 0;
        *(s16 *)(a + 0x56) = 0x800;
        break;
    case 1:
        if (f_TestAndQueueActorForRender(a) != 0) {
            f_UpdateActorUnscaledModelTransforms(a);
        }
        switch (a[5]) {
        case 0:
            st = (u8 *)&g_GameState;
            if (st[0x166] >= 0xD) {
                if (st[0xC7] == 0) {
                    f_SetActorPartModel(*(u8 **)(a + 0xC0), 0xC, 0x1A);
                    a[5] = 10;
                } else if (!(st[0x1DB] & 4)) {
                    a[0] = 1;
                    *(s16 *)(a + 0x80) = 0x96;
                    *(s16 *)(a + 0x82) = 0x12C;
                    *(s16 *)(a + 0x84) = 0xC8;
                    *(s16 *)(a + 0x86) = 0x190;
                    f_SetActorPartModel(*(u8 **)(a + 0xC0), 0xC, 0x1A);
                    a[5] = 4;
                } else {
                    a[5] = 10;
                }
            } else {
                a[5]++;
            }
            break;
        case 1:
            if (D_800BF9D6 == 0xB) {
                D_800BF860_u8Ptr = 0;
                f_PlaySoundEffect(0x1A, 0x1B, 0);
                f_SetActorPartModel(*(u8 **)(a + 0xC0), 0xC, 0x1A);
                a[5]++;
            }
            break;
        case 2:
            g = g_SceneState;
            if (*(u8 **)(g + 0x58) != 0) {
                if (!(g_FrameCounter & 0xF)) {
                    f_PlaySoundEffect(0x85, 0, 0);
                }
                *(s16 *)(*(u8 **)(a + 0xC4) + 8) = (0xA00 - (*(u16 *)(*(u8 **)(*(u8 **)(g + 0x58) + 0x38) + 2) << 9)) & 0xFFF;
                *(s16 *)(*(u8 **)(a + 0xC8) + 8) += 0x80;
            }
            if (D_800BF9D6 == 0xD) {
                *(s16 *)(*(u8 **)(a + 0xC4) + 8) = *(s16 *)(*(u8 **)(a + 0xC8) + 8) = 0;
                D_800BF860_u8Ptr = 0;
                a[5] = 10;
            }
            break;
        case 4:
            switch (a[6]) {
            case 0:
                if (a[0x2B] == 1) {
                    f_InitializeActorScript(a, 0, D_80133098);
                    a[0x70] = 2;
                    a[0] = 2;
                    a[6]++;
                }
                a[0x2B] = 0;
                break;
            case 1:
                st2 = (u8 *)&g_GameState;
                if (st2[0x26A] != 0) {
                    f_SetActorPartModel(*(u8 **)(a + 0xC0), 0xC, 0x1E);
                    st2[0x1DB] |= 4;
                    a[6]++;
                }
            case 2:
                f_RunActorScriptInterpreter(a);
                if (a[0x70] == 0xFF) {
                    f_EndScriptedInteractionAudio();
                    a[5] = 10;
                    a[6] = 0;
                }
                break;
            }
            break;
        case 10:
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

extern s16 D_801330E0[];
extern void f_PlaySoundEffect();
extern s32 f_SpawnMovementHintActor();
extern s32 f_OpenInteriorEntranceDoor();
extern void f_ApplyInteriorEntranceDoorMirroredYaw();
extern s32 f_CloseInteriorEntranceDoor();
/* Runs the six-phase Circus interior entrance/exit sequence: validates the selected interior, controls Tomba,
 * opens or closes the door, and coordinates transition state. */
s32 f_UpdateCircusInteriorEntranceTransition(u8 *a)
{
    u8 *g = g_Tomba;
    u8 *p;
    s16 idx;

    switch (a[6]) {
    case 0:
        if ((S16_AT(g, 0x6A) & 0xF000) != 0x2000) {
            return 0;
        }
        if ((U16_AT(g, 0x6A) & 0x1F) != a[3]) {
            return 0;
        }
        if (g[0x17B] != 0) {
            return 0;
        }
        a[6]++;
        D_1F8001C6 = 1;
        if (g_SceneState[0x10] != 5) {
            g[0x145] = 0;
            f_ResetTombaControlState(g);
            g[5] = 0;
            g[6] = 0;
            g[7] = 0;
        }
        g_SceneState[0x10] = 1;
        g_SceneState[0xF] = a[3];
        if (a[0xBF] != 0) {
            f_PlaySoundEffect(0x17, 0, 0xF);
        }
        idx = D_801330E0[a[3]];
        if (idx != -1) {
            *(s32 *)(a + 0x14) = f_SpawnMovementHintActor(idx, 2);
        } else {
            *(s32 *)(a + 0x14) = 0;
        }
        break;
    case 1:
        if (f_OpenInteriorEntranceDoor(a) && g_InsideWeaponlessInterior) {
            a[6]++;
            f_ApplyInteriorEntranceDoorMirroredYaw(a);
            return 0;
        }
        break;
    case 2:
        if (g_SceneState[0x10] != 2) {
            return 0;
        }
        if (g_SceneState[7] != 0) {
            return 0;
        }
        a[6]++;
        p = *(u8 **)(a + 0x14);
        if (p != NULL) {
            p[4] = 2;
            *(u8 **)(a + 0x14) = NULL;
        }
        break;
    case 3:
        if ((S16_AT(g, 0x6A) & 0xF000) != 0x2000) {
            return 0;
        }
        if ((U16_AT(g, 0x6A) & 0x1F) != a[3]) {
            return 0;
        }
        if (g[0x17B] != 0) {
            return 0;
        }
        a[6]++;
        if (g_SceneState[0x10] != 6) {
            g[0x145] = 0;
            f_ResetTombaControlState(g);
            g[5] = 0;
            g[6] = 0;
            g[7] = 0;
        }
        g_SceneState[0x10] = 3;
        if (a[0xBF] != 0) {
            f_PlaySoundEffect(0x17, 0, 0xF);
            return 0;
        }
        break;
    case 4:
        if (g_SceneState[0x10] != 4) {
            return 0;
        }
        if (g_SceneState[7] != 0) {
            return 0;
        }
        a[6]++;
        break;
    case 5:
        if (f_CloseInteriorEntranceDoor(a)) {
            a[6] = 0;
            return 1;
        }
        break;
    }
    return 0;
}

void func_80119C84(u8 *a) {
    u8 *g = g_Tomba;
    s32 k;
    u8 *e;
    switch (a[6]) {
    case 0:
        if ((S16_AT(g, 0x6A) & 0xF000) == 0x2000 && (U16_AT(g, 0x6A) & 0x1F) == a[3] && g[0x17B] == 0) {
            a[6] = 1;
            S16_AT(a, 0x40) = 0x3C;
            k = D_801330E0[a[3]];
            if (k != -1) {
                PTR_AT(a, 0x14) = (u8 *)f_SpawnMovementHintActor(k, 2);
            } else {
                PTR_AT(a, 0x14) = 0;
            }
        }
        break;
    case 1:
        if (S16_AT(a, 0x40) != 0) {
            S16_AT(a, 0x40)--;
        }
        if ((S16_AT(g, 0x6A) & 0xF000) != 0x2000 && S16_AT(a, 0x40) == 0) {
            e = PTR_AT(a, 0x14);
            if (e != NULL) {
                e[4] = 2;
                PTR_AT(a, 0x14) = 0;
            }
            a[6] = 0;
        }
        break;
    }
}

void func_80119DA0(u8 *a)
{
    u8 *t = g_Tomba;
    u8 *g;

    switch (a[6]) {
    case 0:
        if (g_AreaSection == 2) {
            *(s16 *)(a + 0x50) = 0x400;
            a[6]++;
            f_ApplyInteriorEntranceDoorMirroredYaw(a);
            *(s16 *)(a + 0x42) = 0xF;
        } else {
            a[6] = 3;
        }
        break;
    case 1:
        if (--*(s16 *)(a + 0x42) == -1) {
            a[6]++;
        }
        break;
    case 2:
        if (f_CloseInteriorEntranceDoor(a) != 0) {
            a[6]++;
            g_AreaSection = 1;
        }
        break;
    case 3:
        if ((*(s16 *)(t + 0x6A) & 0xF000) == 0x2000 && (*(u16 *)(t + 0x6A) & 0x1F) == a[3] && t[0x17B] == 0) {
            a[6]++;
            D_1F8001C6 = 1;
            g_ScriptedInteractionMode = 2;
            t[0x145] = 0;
            f_ResetTombaControlState(t);
            t[5] = 0;
            t[6] = 0;
            t[7] = 0;
            if (a[0xBF] != 0) {
                f_PlaySoundEffect(0x17, 0, 0xF);
            }
        }
        break;
    case 4:
        if (f_OpenInteriorEntranceDoor(a) != 0) {
            a[6]++;
            g_GameplayPhase = 1;
            g = g_SceneState;
            g[7] = 2;
            g[0x31] = 1;
            *(s16 *)(g + 0x32) = 0x11D;
        }
        break;
    }
}

void func_80119F74(u8 *a)
{
    u8 *t = g_Tomba;
    u8 *g;
    s32 v;

    if (g_TimeStopped != 0) {
        return;
    }
    switch (a[5]) {
    case 0:
        if ((*(s16 *)(t + 0x6A) & 0xF000) == 0x2000 && (*(u16 *)(t + 0x6A) & 0x1F) == a[3] && t[0x17B] == 0) {
            f_StartEvent(0x56);
            v = t[0x174];
            if (v & 1) {
                a[5] = 1;
                g_ScriptedInteractionMode = 2;
                t[5] = 0x38;
                t[6] = 2;
            } else if (v & 2) {
                a[5] = 3;
                g_ScriptedInteractionMode = 2;
                t[5] = 0x39;
                t[6] = 2;
            } else {
                a[5] = 4;
                f_PlaySoundEffect(0x19, 0, 0xF);
                f_QueueResourceMessage(0x51, 0x41);
            }
        }
        break;
    case 1:
        if (g_TombaCutsceneControl != 0) {
            a[5]++;
            f_PlaySoundEffect(0x8D, 0, 0);
            f_QueueResourceMessage(0x4F, 0x41);
        }
        break;
    case 2:
        if (f_UpdateCircusInteriorEntranceTransition(a) != 0) {
            a[5] = 0;
        }
        break;
    case 3:
        if (g_TombaCutsceneControl != 0) {
            a[5]++;
            g_ScriptedInteractionMode = 0;
            f_PlaySoundEffect(0x19, 0, 0xF);
            f_QueueResourceMessage(0x51, 0x41);
        }
        break;
    case 4:
        if ((*(s16 *)(t + 0x6A) & 0xF000) != 0x2000) {
            a[5] = 0;
        } else if (t[0x174] & 1) {
            g_ScriptedInteractionMode = 2;
            g = g_SceneState;
            g[0x16] = 0;
            if (g[6] != 0) {
                a[5] = 1;
            }
        }
        break;
    }
}

void func_8011A174(u8 *a) {
    u8 *e = g_Tomba;
    switch (a[6]) {
    case 0:
        if ((S16_AT(e, 0x6A) & 0xF000) != 0x2000) break;
        if ((U16_AT(e, 0x6A) & 0x1F) != a[3]) break;
        if (e[0x17B] != 0) break;
        a[6]++;
        D_1F8001C6 = 1;
        {
        u8 *g = g_SceneState;
        g[0x10] = 1;
        g[0xF] = a[3];
        }
        if (a[0xBF] != 0) {
            f_PlaySoundEffect(0x17, 0, 0xF);
        }
        if (D_801330E0[a[3]] != -1) {
            S32_AT(a, 0x14) = f_SpawnMovementHintActor(D_801330E0[a[3]], 2);
        } else {
            S32_AT(a, 0x14) = 0;
        }
        break;
    case 1:
        if (g_SceneState[0xE] == 0) break;
        a[6]++;
        break;
    case 2:
        {
        u8 *g = g_SceneState;
        if (g[0x10] != 2) break;
        if (g[7] != 0) break;
        a[6]++;
        if (S32_AT(a, 0x14) != 0) {
            (*(u8 **)(a + 0x14))[4] = 2;
            S32_AT(a, 0x14) = 0;
        }
        }
        break;
    case 3:
        if ((S16_AT(e, 0x6A) & 0xF000) != 0x2000) break;
        if ((U16_AT(e, 0x6A) & 0x1F) != a[3]) break;
        if (e[0x17B] != 0) break;
        a[6]++;
        g_SceneState[0x10] = 3;
        if (a[0xBF] != 0) {
            f_PlaySoundEffect(0x17, 0, 0xF);
        }
        break;
    case 4:
        {
        u8 *g = g_SceneState;
        if (g[0x10] != 4) break;
        if (g[7] != 0) break;
        }
        a[6]++;
        break;
    case 5:
        a[6] = 0;
        break;
    }
}

extern u8 g_Tomba_statusFlags;
void func_8011A398(u8 *a) {
    switch (a[4]) {
    case 0:
        if (f_InitializeSinglePartActorModel(a, 0xC, 0) != 0) {
            break;
        }
        {
            a[4]++;
            S32_AT(a, 0x14) = 0;
            a[0xBF] = 0;
            a[0x28] |= 0x80;
            S16_AT(a, 0x5A) = U16_AT(a, 0x56);
            S32_AT(PTR_AT(a, 0xC0), 0x40) = 0;
        }
        switch (a[3]) {
        case 4:
            if (g_TimeStopped != 0) {
                f_SetActorPartModel(PTR_AT(a, 0xC0), 0xC, 0x3A);
            } else {
                f_SetActorPartModel(PTR_AT(a, 0xC0), 0xC, 0xF);
            }
            a[0x46] = 1;
            a[0xBF] = 1;
            if (g_PurifiedAreas & 2) {
                a[5] = 1;
            } else {
                a[5] = 0;
            }
            break;
        case 5:
            a[0x46] = 1;
            a[0xBF] = 1;
            f_SetActorPartModel(PTR_AT(a, 0xC0), 0xC, 0xD);
            break;
        case 9:
            if (g_TimeStopped != 0) {
                f_SetActorPartModel(PTR_AT(a, 0xC0), 0xC, 0x39);
            } else {
                f_SetActorPartModel(PTR_AT(a, 0xC0), 0xC, 0xE);
            }
            a[0xD] |= 4;
            PTR_AT(a, 0xC0)[0x3F] = 0x14;
            a[0x46] = 0;
            a[0xBF] = 1;
            break;
        case 12:
            {
                u8 *g = g_SceneState;
                if (g[0xE] != 0 && g[0xF] == 0xC) {
                    a[4] = 1;
                    a[5] = 0;
                    a[6] = 2;
                }
            }
            break;
        case 1: case 2: case 3: case 6: case 7: case 8: case 10: case 11:
            break;
        }
        f_UpdateActorUnscaledModelTransforms(a);
        break;
    case 1:
        switch (a[3]) {
        case 4:
            switch (a[5]) {
            case 0:
                {
                    u8 *t = g_Tomba;
                    switch (a[6]) {
                    case 0:
                        if ((S16_AT(t, 0x6A) & 0xF000) == 0x2000 && (U16_AT(t, 0x6A) & 0x1F) == a[3] && t[0x17B] == 0) {
                            a[6] = 1;
                            f_QueueResourceMessage(0x2B, 0x41);
                            f_PlaySoundEffect(0x19, 0, 0xF);
                        }
                        break;
                    case 1:
                        if ((S16_AT(t, 0x6A) & 0xF000) != 0x2000) {
                            a[6] = 0;
                        }
                        break;
                    }
                }
                break;
            case 1:
                func_80119DA0(a);
                break;
            }
            if (f_TestAndQueueActorForRender(a) != 0) {
                f_UpdateActorUnscaledModelTransforms(a);
            }
            break;
        case 5:
            func_80119F74(a);
            if (f_TestAndQueueActorForRender(a) != 0) {
                f_UpdateActorUnscaledModelTransforms(a);
            }
            break;
        case 7:
            f_TestAndQueueActorForRender(a);
            {
                u8 *g = (u8 *)&g_GameState;
                if (g[0x68] != 0 || (U16_AT(g, 0x2E) & 0x200)) {
                    f_UpdateCircusInteriorEntranceTransition(a);
                }
            }
            break;
        case 9:
            if (g_TimeStopped == 0) {
                switch (a[5]) {
                case 0:
                    if (g_Tomba_statusFlags & 4) {
                        a[5] = 2;
                    } else {
                        func_80119C84(a);
                    }
                    break;
                case 1:
                    if (!(g_Tomba_statusFlags & 4)) {
                        a[5] = 0;
                    } else {
                        f_UpdateCircusInteriorEntranceTransition(a);
                    }
                    break;
                case 2:
                    if (g_ScriptedInteractionMode == 0) {
                        u8 *o = PTR_AT(a, 0x14);
                        if (o != NULL) {
                            o[4] = 2;
                            S32_AT(a, 0x14) = 0;
                        }
                        a[5] = 1;
                        a[6] = 0;
                        S16_AT(a, 0x40) = 0;
                    }
                    break;
                }
            }
            if (f_TestAndQueueActorForRender(a) != 0) {
                f_UpdateActorUnscaledModelTransforms(a);
            }
            break;
        case 1: case 2: case 3: case 6: case 8: case 10: case 11:
            f_TestAndQueueActorForRender(a);
            f_UpdateCircusInteriorEntranceTransition(a);
            break;
        case 12:
            f_TestAndQueueActorForRender(a);
            func_8011A174(a);
            break;
        }
        a[0x29] = 0;
        if (g_InsideWeaponlessInterior != 0) {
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

void func_8011A83C(void) {
    ((s32 (*)())f_UpdateCircusInteriorEntranceTransition)();
}

void func_8011A85C(void) {
    ((s32 (*)())f_UpdateCircusInteriorEntranceTransition)();
}

void func_8011A87C(void) {
    ((s32 (*)())f_UpdateCircusInteriorEntranceTransition)();
}

void func_8011A89C(u8 *a)
{
    u8 *t;

    switch (a[5]) {
    case 0:
        t = g_Tomba;
        switch (a[6]) {
        case 0:
            if ((*(s16 *)(t + 0x6A) & 0xF000) == 0x2000 && (*(u16 *)(t + 0x6A) & 0x1F) == a[3] && t[0x17B] == 0) {
                a[6] = 1;
                f_QueueResourceMessage(0x2B, 0x41);
                f_PlaySoundEffect(0x19, 0, 0xF);
            }
            break;
        case 1:
            if ((*(s16 *)(t + 0x6A) & 0xF000) != 0x2000) {
                a[6] = 0;
            }
            break;
        }
        break;
    case 1:
        func_80119DA0(a);
        break;
    }
}

void func_8011A980(void) {
    ((s32 (*)())f_UpdateCircusInteriorEntranceTransition)();
}

void func_8011A9A0(void) {
    if ((g_GameState.pad1[0x67] != 0) || (U16_AT(&g_GameState, 0x2E) & 0x200)) {
        ((s32 (*)())f_UpdateCircusInteriorEntranceTransition)();
    }
}

void func_8011A9EC(void) {
    ((s32 (*)())f_UpdateCircusInteriorEntranceTransition)();
}

void func_8011AA0C(u8 *a)
{
    u8 *q;

    if (g_TimeStopped != 0) {
        return;
    }
    switch (a[5]) {
    case 0:
        if (g_Tomba_statusFlags & 4) {
            a[5] = 2;
        } else {
            func_80119C84(a);
        }
        break;
    case 1:
        if (!(g_Tomba_statusFlags & 4)) {
            a[5] = 0;
        } else {
            f_UpdateCircusInteriorEntranceTransition(a);
        }
        break;
    case 2:
        if (g_ScriptedInteractionMode != 0) {
            break;
        }
        q = *(u8 **)(a + 0x14);
        if (q != 0) {
            q[4] = 2;
            *(u8 **)(a + 0x14) = 0;
        }
        a[5] = 1;
        a[6] = 0;
        *(s16 *)(a + 0x40) = 0;
        break;
    }
}

void func_8011AAFC(void) {
    ((s32 (*)())f_UpdateCircusInteriorEntranceTransition)();
}

void func_8011AB1C(void) {
    ((s32 (*)())f_UpdateCircusInteriorEntranceTransition)();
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
void func_8011AB3C(u8 *a)
{
    SVec *VV = (SVec *)0x1F800028;
    SprFT4 *PP = (SprFT4 *)0x1F800000;
    u8 *o = *(u8 **)(a + 0xC0);
    s32 h;
    s32 i;
    u16 n;
    u16 u0, u1, u2, u3;
    u16 t0, t1;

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
    f_ProjectAndQueueFourVertexPrimitive(PP, (void *)0x1F800028, 0);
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
    n = *(u16 *)(o + 0x3A) / 80;
    PP->uv0 = u0;
    PP->uv1 = u1;
    PP->uv2 = u2;
    PP->uv3 = u3;
    for (i = 0; i <= n + 2; i++) {
        f_ProjectAndQueueFourVertexPrimitive(PP, VV, 0);
        VV[0].vy -= 0x50;
        VV[1].vy -= 0x50;
        VV[2].vy -= 0x50;
        VV[3].vy -= 0x50;
    }
    f_ProjectAndQueueFourVertexPrimitive(PP, VV, 0);
}

typedef struct { s16 m[3][3]; s16 pad; s32 t[3]; } AreaMatrix;
typedef struct { u8 pad[0x28]; AreaMatrix m; } AreaScratchD0;
extern AreaScratchD0 g_Camera_AreaScratchD0;
extern AreaMatrix g_ScratchMatrix0;
void func_8011AD44(u8 *a) {
    g_ScratchVectorA_AreaSVec.x = S16_AT(PTR_AT(a, 0xC0), 0x2C);
    g_ScratchVectorA_AreaSVec.y = S16_AT(PTR_AT(a, 0xC0), 0x30);
    g_ScratchVectorA_AreaSVec.z = S16_AT(PTR_AT(a, 0xC0), 0x34);
    MulMatrix0(&g_Camera_AreaScratchD0.m, PTR_AT(a, 0xC0) + 0x18, &g_ScratchMatrix0);
    ApplyRotMatrix(&g_ScratchVectorA_AreaSVec, g_ScratchMatrix0.t);
    g_ScratchMatrix0.t[0] += g_Camera_AreaScratchD0.m.t[0];
    g_ScratchMatrix0.t[1] += g_Camera_AreaScratchD0.m.t[1];
    g_ScratchMatrix0.t[2] += g_Camera_AreaScratchD0.m.t[2];
    SetRotMatrix(&g_ScratchMatrix0);
    SetTransMatrix(&g_ScratchMatrix0);
    func_8011AB3C(a);
}

extern s16 D_801330FC;
typedef struct {
    s16 f0, f2, f4, f6, f8, fA, fC, pad0E[2], f12, pad14, f16;
    u8 pad18[0x22];
    s16 f3A;
    u8 pad3C[4];
    s32 f40;
} Sub;
void func_8011AE24(u8 *a)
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
    S16_AT(a, 0x60) = 0xF;
    S16_AT(a, 0x62) = 0x343F;
    S16_AT(a, 0x64) = -0x1C00;
    S16_AT(a, 0x66) = -0x1BF1;
    S16_AT(a, 0x68) = -0xC00;
    S16_AT(a, 0x6A) = -0xBF1;
    a[0x29] = 0;
    a[0x2B] = 0;
    a[0x5E] = 0;
    a[0xBF] = 0;
    S16_AT(a, 0x6C) = 0x50;
    S16_AT(a, 0x6E) = 0;
    S16_AT(a, 0x7C) = 0;
    S16_AT(a, 0x7E) = 0;
    S16_AT(a, 0x7A) = 0;
    a[4]++;
    *(Sub **)(a + 0xC0) = f_AllocateActorModelPart();
    (*(Sub **)(a + 0xC0))->f6 = -1;
    (*(Sub **)(a + 0xC0))->f0 = 0;
    (*(Sub **)(a + 0xC0))->f4 = 0;
    (*(Sub **)(a + 0xC0))->f8 = 0;
    (*(Sub **)(a + 0xC0))->fA = 0;
    (*(Sub **)(a + 0xC0))->fC = 0;
    (*(Sub **)(a + 0xC0))->f40 = 0;
    S16_AT(a, 0x88) = D_801330FC;
    S16_AT(a, 0x8A) = (&D_801330FC)[1];
    S16_AT(a, 0x8C) = (&D_801330FC)[2];
    S16_AT(a, 0x54) = (&D_801330FC)[3];
    S16_AT(a, 0x56) = (&D_801330FC)[4];
    S16_AT(a, 0x58) = (&D_801330FC)[5];
    (*(Sub **)(a + 0xC0))->f3A = (&D_801330FC)[6];
    S16_AT(a, 0x80) = (&D_801330FC)[7];
    S16_AT(a, 0x82) = (&D_801330FC)[8];
    S16_AT(a, 0x84) = (&D_801330FC)[9];
    S16_AT(a, 0x86) = (&D_801330FC)[10];
    (*(Sub **)(a + 0xC0))->f2 = 0x140;
    S16_AT(a, 0x4A) = 0;
    S16_AT(a, 0x50) = 0x200;
    (*(Sub **)(a + 0xC0))->f16 = (*(Sub **)(a + 0xC0))->f3A;
    (*(Sub **)(a + 0xC0))->f12 = 0;
    t = (*(Sub **)(a + 0xC0))->f2;
    a[0x47] = 3;
    S16_AT(a, 0x78) = t;
    S16_AT(a, 0x32) -= (*(Sub **)(a + 0xC0))->f3A;
    S16_AT(a, 0x56) = -g_CameraYaw;
    f_UpdateActorUnscaledModelTransforms(a);
}

void func_8011B030(u8 *a)
{
    s32 s = a[4];
    switch (s) {
    case 0:
        func_8011AE24(a);
        break;
    case 1:
        *(s16 *)(a + 0x56) = -g_CameraYaw;
        f_UpdateActorUnscaledModelTransforms(a);
        a[1] = s;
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

void func_8011B0E0(void *arg0) {
    S16_AT(arg0, 0x56) = (s16) -(s16) *(u16 *)0x1F8000F2;
    f_UpdateActorUnscaledModelTransforms();
}

extern u16 g_StoredAppearanceAndPhysics;
extern s16 D_801003F8;
extern u8 D_800BFA2B;
void func_8011B10C(u8 *a) {
    u8 *p = g_Tomba;
    u8 *q = g_CameraState_u8Array;
    u8 *g;
    s32 d;
    s32 e;
    switch (a[5]) {
    case 0:
        if (a[0x29] != 0 && p[0x29] != 0 && p[0x17B] == 0) {
            d = (ratan2(-(s16)(U16_AT(a, 0x36) - U16_AT(p, 0x36)), (s16)(U16_AT(a, 0x2E) - U16_AT(p, 0x2E))) & 0xFFF) - U16_AT(p, 0x56);
            d *= 16;
            if ((g_StoredAppearanceAndPhysics & 0x200) && abs((s16)d) < 0x2001) {
                S16_AT(a, 0x60) = 0xFC0;
                a[5]++;
                g_ScriptedInteractionMode = 2;
                f_ResetTombaControlState(p);
                p[4] = 4;
                p[5] = 0x21;
                p[6] = 0;
                f_SetTombaAnimationIfChanged(p, 2, 0);
                S16_AT(p, 0x56) = 0xC00;
            }
            f_StartEvent(0x7C);
        }
        break;
    case 1:
        a[5]++;
        q[0x64] = 1;
        S16_AT(q, 0x6E) = 0x80;
        S16_AT(q, 0x70) = -0x200;
        S16_AT(q, 0x6C) = D_801003F8 * 5;
        f_SetCameraFocusPosition(a + 0x2C);
        break;
    case 2:
        if (q[0x66] == 3) {
            S16_AT(a, 0x40) = 0x18;
            S16_AT(a, 0x44) = 0;
            a[5]++;
        }
        break;
    case 3:
        if (S16_AT(a, 0x40) == 0) {
            if (f_IsEventPresentationComplete() != 0) {
                a[5]++;
                f_SetDoubleBufferedClearColor(0, 0, 0);
                g_GameplayPhase = 0;
                g = g_SceneState;
                g[0x31] = 1;
                g[7] = 2;
                S16_AT(g, 0x32) = 0x602;
                D_800BFA2B = 1;
            }
        } else {
            U16_AT(a, 0x40)--;
            S32_AT(p, 0x2C) += rsin(S16_AT(a, 0x60)) * S16_AT(a, 0x44);
            S32_AT(p, 0x34) += rcos(S16_AT(a, 0x60)) * S16_AT(a, 0x44);
            if (S16_AT(a, 0x44) < 0x200) {
                U16_AT(a, 0x44) += 0x20;
            }
        }
        break;
    case 4:
        break;
    }
}

void func_8011B3B8(u8 *a) {
    switch (a[4]) {
    case 0:
        a[4] = 1;
        a[0] = 1;
        if (a[3] == 0) {
            S16_AT(a, 0x80) = 0x9C;
            S16_AT(a, 0x82) = 0x138;
            S16_AT(a, 0x84) = 0xC8;
            S16_AT(a, 0x86) = 0x12C;
        }
        a[0x29] = 0;
        break;
    case 1:
        if (a[3] == 0) {
            func_8011B10C(a);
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

extern u8 D_80133114[];
void func_8011B480(u8 *a)
{
    u8 *g;

    switch (a[4]) {
    case 0:
        *(s32 *)(a + 0x3C) = g_FileTableEntry10_s32;
        f_StartActorTimedFrameSequence(a, D_8013FF68, 4);
        a[0xB] = 0x10;
        *(s16 *)(a + 0x80) = 0xAA;
        *(s16 *)(a + 0x82) = 0x154;
        *(s16 *)(a + 0x84) = 0x64;
        a[0xD] = 0;
        *(s16 *)(a + 0x5C) = 0;
        *(s16 *)(a + 0x5A) = 0;
        a[0x47] = 0;
        a[8] = 0;
        a[0] = 1;
        *(s16 *)(a + 0x86) = 0xC8;
        a[0x2B] = 0;
        f_SetPickupWhiteTintEnabled(a, 0);
        a[4]++;
        break;
    case 1:
        f_TestAndQueueActorForRender(a);
        switch (a[5]) {
        case 0:
            if (a[0x2B] == 1) {
                f_InitializeActorScript(a, 0, D_80133114);
                a[0x70] = 2;
                a[0] = 2;
                a[0x2B] = 0;
                a[5]++;
            }
            break;
        case 1:
            if (a[0x70] == 0xFF) {
                g = (u8 *)&g_GameState;
                g[0x1D5] |= 2;
                a[4] = 2;
            }
            f_RunActorScriptInterpreter(a);
            break;
        }
        f_UpdatePickupBlinkRenderFlag(a, 0);
        break;
    case 2:
        f_EndScriptedInteractionAudio();
        *(s16 *)(a + 0x68) = 0x33;
        f_GrantNonGemPickupReward(a);
        a[4] = 3;
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

extern PartInit D_8013313C[];
u8 *f_AllocateActorModelPart();
/* Initializes the three-part Circus clothes locker and chooses its closed/open state from persistent locker
 * progress. */
void f_InitializeCircusClothesLockerActor(PartsOwner *a)
{
    s32 i;
    u8 *q;
    s32 k;

    a->pad[8] = 3;
    k = 3;
    if (g_FreeModelPartCount < k) {
        a->pad[4] = k;
        return;
    }
    a->pad[9] = k;
    a->pad[0xD] = 0;
    a->pad[0xB] = 0;
    *(s16 *)(a->pad + 0x54) = 0;
    *(s16 *)(a->pad + 0x56) = 0;
    *(s16 *)(a->pad + 0x58) = 0;
    if (D_800BF9D5 < 3) {
        *(void **)(a->pad + 0x14) = func_8011718C(a);
        a->pad[0] = 1;
    } else {
        a->pad[5] = k;
        a->pad[0] = 2;
    }
    *(s16 *)(a->pad + 0x80) = 0x12C;
    *(s16 *)(a->pad + 0x82) = 0x258;
    *(s16 *)(a->pad + 0x84) = 0x1C2;
    *(s16 *)(a->pad + 0x86) = 0x258;
    for (i = 0; i < a->pad[8]; i++) {
        q = f_AllocateActorModelPart();
        a->parts[i] = q;
        *(s16 *)(q + 6) = D_8013313C[i].v[0];
        *(s16 *)(a->parts[i] + 0) = D_8013313C[i].v[1];
        *(s16 *)(a->parts[i] + 2) = D_8013313C[i].v[2];
        *(s16 *)(a->parts[i] + 4) = D_8013313C[i].v[3];
        *(s16 *)(a->parts[i] + 8) = 0;
        *(s16 *)(a->parts[i] + 0xA) = 0;
        *(s16 *)(a->parts[i] + 0xC) = 0;
        f_SetActorPartModel(a->parts[i], 0xC, i + 0x17);
    }
    a->pad[0x2B] = 0;
    a->pad[4]++;
}

extern u8 D_80133154[];
extern u8 D_80133198[];
extern u8 D_800A3E58[];
extern u8 D_800BFAE7;
extern u8 g_PresentationBusyFlags;
extern void f_RunActorScriptInterpreter(u8 *);
/* Handles locker interaction, Closet Key validation/removal, door animation, and persistent opened state. */
void f_UpdateCircusClothesLockerActor(u8 *a)
{
    s32 t;

    if (f_TestAndQueueActorForRender(a) != 0) {
        f_UpdateActorUnscaledModelTransforms(a);
    }
    switch (a[5]) {
    case 0:
        if (a[0x2B] != 0) {
            a[0] = 2;
            a[0x2B] = 0;
            S16_AT(a, 0x40) = 0;
            a[6] = 0;
            if (D_800BFAE7 == 0) {
                f_QueueResourceMessage(0x2B, 0x41);
                a[5] = 1;
            } else {
                f_InitializeActorScript(a, 0, D_80133154);
                a[0x70] = 2;
                a[5] = 2;
            }
        }
        break;
    case 1:
        if (!(g_PresentationBusyFlags & 1) || ++S16_AT(a, 0x40) >= 0x78) {
            if (D_800BFAE7 != 0) {
                S16_AT(a, 0x60) = 0;
                a[5]++;
            } else {
                a[0] = 1;
                a[5] = 0;
                f_EndScriptedInteractionAudio();
            }
        }
        break;
    case 2:
        switch (a[6]) {
        case 0:
            f_RunActorScriptInterpreter(a);
            if (a[0x70] == 0xFF) {
                f_RemoveItemWithMessage(0x33, 1);
                f_PlaySoundEffect(0x1A, -5, 0);
                (*(u8 **)(a + 0x14))[4] = 3;
                a[6]++;
            }
            break;
        case 1:
            S16_AT(a, 0x60) += 0x10;
            if (S16_AT(a, 0x60) >= 0x400) {
                S16_AT(a, 0x60) = 0x400;
                f_InitializeActorScript(a, 0, D_80133198);
                a[0x70] = 2;
                a[6]++;
            }
            t = rsin(S16_AT(a, 0x60)) >> 2;
            S16_AT(*(u8 **)(a + 0xC4), 0xA) = t;
            S16_AT(*(u8 **)(a + 0xC8), 0xA) = -t;
            break;
        case 2:
            f_RunActorScriptInterpreter(a);
            if (a[0x70] == 0xFF) {
                D_800BF9D5 = 3;
                a[6]++;
            }
            break;
        case 3:
            S16_AT(a, 0x60) -= 0x10;
            if (S16_AT(a, 0x60) <= 0) {
                f_PlaySoundEffect(0x1A, -5, 0);
                f_InitializeActorScript(a, 0, D_800A3E58);
                a[0x70] = 2;
                S16_AT(a, 0x60) = 0;
                a[6]++;
            }
            t = rsin(S16_AT(a, 0x60)) >> 2;
            S16_AT(*(u8 **)(a + 0xC4), 0xA) = t;
            S16_AT(*(u8 **)(a + 0xC8), 0xA) = -t;
            break;
        case 4:
            f_RunActorScriptInterpreter(a);
            if (a[0x70] == 0xFF) {
                a[5] = 3;
            }
            break;
        }
        break;
    }
}

void func_8011BAB4(void *arg0) {
    u8 temp_v1;

    temp_v1 = U8_AT(arg0, 4);
    switch (temp_v1) {                              /* irregular */
    case 0:
        ((void (*)())f_InitializeCircusClothesLockerActor)();
        return;
    case 1:
        ((void (*)())f_UpdateCircusClothesLockerActor)();
        return;
    case 3:
        f_DestroyActor();
        /* fallthrough */
    case 2:
        return;
    }
}

typedef struct { s16 p0, x, p4, y, p8, z; } HV;
extern u8 *g_CurrentScriptActor;
s32 func_8011BB38(u8 *a)
{
    HV v;
    u8 *g = g_CurrentScriptActor;

    switch (a[0x78]) {
    default:
        return 0;
    case 0:
        v.x = 0x63A;
        v.y = -0xAF0;
        v.z = 0x1B5C;
        f_SetScriptActorInteractionOffset(g, 1, &v);
        f_SetCurrentScriptActorMode(3);
        a[0x78]++;
        break;
    case 1:
        if (g[3] == 0) {
            f_SetCurrentScriptActorMode(1);
            *(s16 *)(a + 0x4A) = 0;
            return 1;
        }
        return 0;
    }
    return 0;
}

extern s8 g_CurrentScriptActor_s8Array[];
s32 func_8011BBE4(void *arg0) {
    S32_AT(arg0, 0x14) = func_80117444(*((s32 *)g_CurrentScriptActor_s8Array));
    return 1;
}

s32 func_8011BC1C(void *arg0) {
    f_SetActorAnimation(*((s32 *)g_CurrentScriptActor_s8Array), 0, 4);
    S8_AT(VOIDP_AT(arg0, 0x14), 4) = 3;
    return 1;
}

typedef struct { u8 pad[0x60]; s32 unk60; s32 unk64; } AreaStateF58;
typedef struct { u8 pad0[7]; u8 unk7; u8 pad8[6]; u8 unkE; u8 unkF; u8 pad10[0x21]; u8 unk31; s16 unk32; } AreaState808_E;
typedef struct { u8 pad[0xC0]; u8 *parts[1]; } AreaPartsOwner;
typedef struct { s16 unk0; s16 x, y, z; } PartPose;
extern PartPose D_80133210[3];
extern PartPose D_80133228[3];
typedef struct { u8 pad[0x5E]; u8 pose; u8 pad2[0xC0 - 0x5F]; s16 *parts[3]; } PosedActor;
typedef struct { s16 x, y, z, pad; } RingVec;
typedef struct { s16 pos; s16 vel; } RiseMotion;
void func_8011BC60(PosedActor *a, s32 b, s32 c) {
    s32 i;

    for (i = 0; i < 3; i++) {
        if (b == 0) {
            f_SetActorPartModel(a->parts[i], c, i);
            a->parts[i][0] = D_80133210[i].x;
            a->parts[i][1] = D_80133210[i].y;
            a->parts[i][2] = D_80133210[i].z;
        } else {
            f_SetActorPartModel(a->parts[i], c, i + 3);
            a->parts[i][0] = D_80133228[i].x;
            a->parts[i][1] = D_80133228[i].y;
            a->parts[i][2] = D_80133228[i].z;
        }
    }
    a->pose = b;
}

extern u8 D_8001B7B0[];
void D_8004C930();
void func_8011BD6C(u8 *a, s32 b) {
    u16 v;
    u8 *p;

    switch (a[5]) {
    case 0:
        if (a[0x29] == 1) {
            a[5]++;
            func_8011BC60(a, 0, b);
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

extern u8 g_FileTable_u8Array[];
extern u8 D_80133210_u8Array[];
void func_8011C02C(u8 *a)
{
    s32 s = a[4];
    u8 *g;
    u8 *e;

    switch (s) {
    case 0:
        g = g_FileTable_u8Array;
        if (f_InitializeMultiPartActorModel(a, 3, *(s32 *)(g + 0x48), D_80133210_u8Array) == 0) {
            *(s32 *)(a + 0x3C) = *(s32 *)(g + 0x4C);
            {
                u8 *st = (u8 *)&g_GameState;
                if (st[3] != 0) {
                    a[4] = 3;
                    goto spawn;
                }
                if ((st[0x1A3] >> a[3]) & 1) {
                    a[0x5E] = 0;
                    f_StartActorSkeletalAnimation(a, D_8001B7B0, 0);
                } else {
                    func_8011BC60(a, 1, 0x12);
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
        spawn:
            *(s16 *)(a + 0x80) = 0xF0;
            *(s16 *)(a + 0x82) = 0x1E0;
            e = (u8 *)f_AllocateActor(a, 1, 3, 0x10);
            if (e != NULL) {
                *(void **)(e + 0x1C) = func_80116B88;
                e[3] = 5;
                *(s16 *)(e + 0x2E) = *(s16 *)(a + 0x2E);
                *(s16 *)(e + 0x32) = *(s16 *)(a + 0x32);
                *(s16 *)(e + 0x36) = *(s16 *)(a + 0x36);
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
            case 0:
                if (a[0x2B] == 1) {
                    *(s16 *)(a + 0x40) = 0x1E;
                    a[6]++;
                    if (a[0x5E] == 0) {
                        f_QueueResourceMessage(0x62, 0x41);
                    } else {
                        f_QueueResourceMessage(0x61, 0x41);
                    }
                }
                break;
            case 1:
                if (--*(s16 *)(a + 0x40) == 0) {
                    a[0] = 2;
                    a[6]++;
                    f_EndScriptedInteractionAudio();
                }
                break;
            }
            func_8011BD6C(a, 0x12);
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

void func_8011C2D0(u8 *a0)
{
    u8 *r = f_AllocateActor(a0, 1, 3, 0x10);

    if (r) {
        *(void **)(r + 0x1C) = func_80116B88;
        r[3] = 5;
        *(s16 *)(r + 0x2E) = *(s16 *)(a0 + 0x2E);
        *(s16 *)(r + 0x32) = *(s16 *)(a0 + 0x32);
        *(s16 *)(r + 0x36) = *(s16 *)(a0 + 0x36);
    }
}

/* Places the linked actor's first endpoint at an offset from the well-lid model part, copies it to the second
 * endpoint, then computes per-axis deltas toward the Paon-linked model part over 0x14 ticks. The parent
 * applies the deltas in special phase 1 before advancing PaonCutscene from 0x0F to 0x10. */
void f_InitializeWellLidActorHandoffTrajectory(u8 *a)
{
    u8 *d = (u8 *)S32_AT(a, 0x14) + 0x60;
    u8 *o = (u8 *)S32_AT(a, 0x10);
    u8 *q;
    s32 x0, x1, x2;

    U16_AT(d, 4) = U16_AT(*(u8 **)(a + 0xC0), 0x2C) + ((S16_AT(*(u8 **)(a + 0xC0), 0x1A) * -0xA0) >> 12);
    U16_AT(d, 6) = U16_AT(*(u8 **)(a + 0xC0), 0x30) + ((S16_AT(*(u8 **)(a + 0xC0), 0x20) * -0xA0) >> 12);
    U16_AT(d, 8) = U16_AT(*(u8 **)(a + 0xC0), 0x34) + ((S16_AT(*(u8 **)(a + 0xC0), 0x26) * -0xA0) >> 12);
    U16_AT(d, 0xC) = U16_AT(d, 4);
    U16_AT(d, 0xE) = U16_AT(d, 6);
    U16_AT(d, 0x10) = U16_AT(d, 8);
    q = *(u8 **)(o + 0xC0);
    x0 = (((S16_AT(q, 0x18) * -0xA0) >> 12) + S32_AT(q, 0x2C) - S16_AT(d, 0xC)) / 20;
    x1 = (((S16_AT(q, 0x1E) * -0xA0) >> 12) + S32_AT(q, 0x30) - (S16_AT(d, 0xE) + 0xC8)) / 20;
    x2 = (((S16_AT(q, 0x24) * -0xA0) >> 12) + S32_AT(q, 0x34) - S16_AT(d, 0x10)) / 20;
    S16_AT(a, 0x40) = 0x14;
    S16_AT(a, 0x4E) = x0;
    S16_AT(a, 0x50) = x1;
    S16_AT(a, 0x52) = x2;
}

/* Recomputes the linked actor's two endpoint positions from the current well-lid and Paon-linked model parts.
 * The parent calls this each tick in special phases 2 through 4. */
void f_SyncWellLidActorHandoffEndpoints(void *arg0) {
    void *temp_a0;
    void *temp_a0_2;
    void *temp_a0_3;
    void *temp_a0_4;
    void *temp_a1;
    void *temp_a1_2;
    void *temp_a2;
    void *temp_a3;

    temp_a1 = VOIDP_AT(arg0, 0xC0);
    temp_a3 = VOIDP_AT(arg0, 0x10);
    temp_a2 = S32_AT(arg0, 0x14) + 0x60;
    S16_AT(temp_a2, 4) = (s16) (U16_AT(temp_a1, 0x2C) + ((s32) -(S16_AT(temp_a1, 0x1A) * 0xA0) >> 0xC));
    temp_a1_2 = VOIDP_AT(arg0, 0xC0);
    S16_AT(temp_a2, 6) = (s16) (U16_AT(temp_a1_2, 0x30) + ((s32) -(S16_AT(temp_a1_2, 0x20) * 0xA0) >> 0xC));
    temp_a0 = VOIDP_AT(arg0, 0xC0);
    S16_AT(temp_a2, 8) = (s16) (U16_AT(temp_a0, 0x34) + ((s32) -(S16_AT(temp_a0, 0x26) * 0xA0) >> 0xC));
    temp_a0_2 = VOIDP_AT(temp_a3, 0xC0);
    S16_AT(temp_a2, 0xC) = (s16) (U16_AT(temp_a0_2, 0x2C) + ((s32) -(S16_AT(temp_a0_2, 0x18) * 0xA0) >> 0xC));
    temp_a0_3 = VOIDP_AT(temp_a3, 0xC0);
    S16_AT(temp_a2, 0xE) = (s16) ((U16_AT(temp_a0_3, 0x30) + ((s32) -(S16_AT(temp_a0_3, 0x1E) * 0xA0) >> 0xC)) - 0xC8);
    temp_a0_4 = VOIDP_AT(temp_a3, 0xC0);
    S16_AT(temp_a2, 0x10) = (s16) (U16_AT(temp_a0_4, 0x34) + ((s32) -(S16_AT(temp_a0_4, 0x24) * 0xA0) >> 0xC));
}

extern u8 g_EventLiftTheLidOnTheWell;
static inline s32 StepC5FC(u8 *a, u8 *v)
{
    S16_AT(a, 0x40)--;
    if (S16_AT(a, 0x40) == 0) {
        return 1;
    }
    S16_AT(v, 0xC) += S16_AT(a, 0x4E);
    S16_AT(v, 0xE) += S16_AT(a, 0x50);
    S16_AT(v, 0x10) += S16_AT(a, 0x52);
    return 0;
}
/* Lifecycle and presentation controller for the Circus well lid, including the lift interaction and its later
 * Paon-linked scripted motion.\n\nEvent ownership atlas: starts 0x27 Lift the Lid on the Well!. */
void f_UpdateCircusWellLidActor(u8 *a)
{
    u8 *b;

    switch (a[4]) {
    case 0:
        if (f_InitializeSinglePartActorModel(a, 0xC, 0x36) != 0) {
            break;
        }
        if (g_EventLiftTheLidOnTheWell != 0) {
            if (g_EventLiftTheLidOnTheWell != 0xFF) {
                a[6] = 0;
                a[5] = 0xA;
            } else {
                a[4] = 3;
                break;
            }
        } else {
            S16_AT(a, 0x80) = 0xF0;
            S16_AT(a, 0x82) = 0x1E0;
            S16_AT(a, 0x84) = 0x64;
            a[0] = 1;
            S16_AT(a, 0x86) = 0xC8;
            a[0x2B] = 0;
        }
        a[4]++;
        break;
    case 1:
        f_TestAndQueueActorForRender(a);
        switch (a[5]) {
        case 0:
            if (a[0x2B] != 0) {
                a[0x2B] = 0;
                a[0] = 2;
                f_StartTombaScriptedAnimation(g_Tomba, 0xC1, 4);
                S16_AT(a, 0x40) = 0;
                f_StartEvent(0x27);
                a[5]++;
            } else if (g_EventLiftTheLidOnTheWell != 0) {
                a[0] = 2;
                a[6] = 0;
                a[5] = 0xA;
            }
            break;
        case 1:
            if (f_IsEventPresentationComplete() == 0) {
                S16_AT(a, 0x40)++;
                if (S16_AT(a, 0x40) < 0xC8) {
                    break;
                }
            }
            f_EndScriptedInteractionAudio();
            a[6] = 0;
            a[5] = 0xA;
            break;
        case 10:
            switch (a[6]) {
            case 0:
                if (D_800BFA2C == 0xF) {
                    PTR_AT(a, 0x10) = D_800BF860_u8Ptr;
                    b = f_SpawnWellLidLinkedActor(a);
                    PTR_AT(a, 0x14) = b;
                    if (PTR_AT(a, 0x10) != NULL && b != NULL) {
                        S16_AT(b, 0x60) = 1;
                        ((void (*)())f_InitializeWellLidActorHandoffTrajectory)(a, b);
                        a[6]++;
                    }
                }
                break;
            case 1:
                if (StepC5FC(a, PTR_AT(a, 0x14) + 0x60)) {
                    D_800BFA2C = 0x10;
                    a[6]++;
                }
                break;
            case 2:
                f_SyncWellLidActorHandoffEndpoints(a);
                if (D_800BFA2C == 0x12) {
                    f_PlaySoundEffect(0x8C, 3, 0);
                    f_PlaySoundEffect(0x84, 8, 0);
                    S16_AT(a, 0x56) = 0xC00;
                    S16_AT(a, 0x58) = 0x1000;
                    S16_AT(a, 0x4A) = -0x2800;
                    S16_AT(a, 0x50) = 0x280;
                    a[6]++;
                }
                break;
            case 3:
                f_SyncWellLidActorHandoffEndpoints(a);
                S16_AT(a, 0x36) -= 0x10;
                if (S16_AT(a, 0x36) < 0x37DC) {
                    S16_AT(a, 0x36) = 0x37DC;
                }
                S16_AT(a, 0x58) -= 0x20;
                if (S16_AT(a, 0x58) < 0xC00) {
                    S16_AT(a, 0x58) = 0xC00;
                }
                S16_AT(a, 0x4A) += S16_AT(a, 0x50);
                if (S16_AT(a, 0x4A) >= 0x3800) {
                    S16_AT(a, 0x4A) = 0x3800;
                }
                S32_AT(a, 0x30) += S16_AT(a, 0x4A) << 8;
                if (S16_AT(a, 0x32) >= -0xAEF && S16_AT(a, 0x4A) > 0) {
                    S16_AT(a, 0x40) = 0;
                    f_PlaySoundEffect(0x84, 8, 0);
                    S16_AT(a, 0x4A) = -0x1800;
                    S16_AT(a, 0x58) = 0xC00;
                    S16_AT(a, 0x32) = -0xAF0;
                    S16_AT(a, 0x36) = 0x37DC;
                    a[6]++;
                }
                break;
            case 4:
                f_SyncWellLidActorHandoffEndpoints(a);
                S16_AT(a, 0x56) += 8;
                S16_AT(PTR_AT(a, 0xC0), 0xA) += 0x40;
                S16_AT(a, 0x2E) += 0x10;
                S16_AT(a, 0x4A) += S16_AT(a, 0x50);
                if (S16_AT(a, 0x4A) >= 0x3800) {
                    S16_AT(a, 0x4A) = 0x3800;
                }
                S32_AT(a, 0x30) += S16_AT(a, 0x4A) << 8;
                if (S16_AT(a, 0x40) < 0xF) {
                    S16_AT(a, 0x40)++;
                    if (S16_AT(a, 0x40) == 0xF) {
                        f_PlaySoundEffect(0x84, 8, 0);
                    }
                }
                if (S16_AT(a, 0x32) >= -0x7CF) {
                    b = PTR_AT(a, 0x14);
                    b[4] = 3;
                    a[4] = 3;
                }
                break;
            }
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

typedef struct { u16 v[4]; s16 e; } T5;
extern T5 D_80133240[];
/* Updates the two-part Circus seesaw, including impact wobble and the bridge/gear progress handoff from state
 * five to six. */
void f_UpdateCircusSeesawActor(u8 *a)
{
    s32 i;
    u16 *t;
    u8 *q;
    u8 *g;
    u8 *o;
    u8 k;
    u8 st;
    s32 one;
    u16 v;
    u8 *o_f;

    switch (a[4]) {
    case 0:
        a[8] = a[4] + 2;
        if (g_FreeModelPartCount < 2) {
            a[4] = 3;
            break;
        }
        a[9] = 2;
        S16_AT(a, 0x80) = 0x50;
        S16_AT(a, 0x82) = 0xA0;
        S16_AT(a, 0x84) = 0x12C;
        a[0] = 1;
        S16_AT(a, 0x86) = 0x258;
        a[0xD] = 0;
        a[0xB] = 0;
        for (i = 0; i < a[8]; i++) {
            PTR_AT(a, 0xC0 + i * 4) = f_AllocateActorModelPart();
            U16_AT(PTR_AT(a, 0xC0 + i * 4), 6) = D_80133240[i].v[0];
            U16_AT(PTR_AT(a, 0xC0 + i * 4), 0) = D_80133240[i].v[1];
            U16_AT(PTR_AT(a, 0xC0 + i * 4), 2) = D_80133240[i].v[2];
            U16_AT(PTR_AT(a, 0xC0 + i * 4), 4) = D_80133240[i].v[3];
            S16_AT(PTR_AT(a, 0xC0 + i * 4), 8) = 0;
            S16_AT(PTR_AT(a, 0xC0 + i * 4), 0xA) = 0;
            S16_AT(PTR_AT(a, 0xC0 + i * 4), 0xC) = 0;
            f_SetActorPartModel(PTR_AT(a, 0xC0 + i * 4), 0xC, D_80133240[i].e);
        }
        S16_AT(PTR_AT(a, 0xC4), 0xC) = -0x100;
        a[0x2B] = 0;
        a[4]++;
        break;
    case 1:
        if ((s8)g_EventLiftTheLidOnTheWell > 0 && (g_EventLiftTheLidOnTheWell & 2)) {
            a[0] = 3;
            a[0x2B] = 0;
        } else {
            a[0] = 1;
        }
        if (f_TestAndQueueActorForRender(a) != 0) {
            switch (a[5]) {
            case 0:
                k = a[3];
                do {
                    one = 1;
                } while (0);
                if (k != one || (g = (u8 *)&g_GameState, g[0x166] >= 6)) {
                    a[5] = one;
                } else if (g[0x166] == 5) {
                    g[0x166] = 6;
                    D_800BF860_u8Ptr = a;
                    a[0x2B] = k;
                    a[5] = k;
                }
            case 1:
                if (a[0x2B] != 0) {
                    f_PlaySoundEffect(0x31, 0, 0);
                    a[0] = 3;
                    S16_AT(a, 0x52) = 0x80;
                    a[5] = 2;
                }
                break;
            case 2:
                U16_AT(a, 0x52) += 8;
                o = PTR_AT(a, 0xC4);
                U16_AT(o, 0xC) += U16_AT(a, 0x52);
                if (S16_AT(o, 0xC) > 0x100) {
                    S16_AT(a, 0x40) = 8;
                    a[5]++;
                }
                break;
            case 3:
                if (--S16_AT(a, 0x40) == 0) {
                    S16_AT(PTR_AT(a, 0xC4), 0xC) = 0x100;
                    S16_AT(a, 0x52) = 0;
                    a[5]++;
                } else {
                    S16_AT(PTR_AT(a, 0xC4), 0xC) = (rand() & 0x3F) + 0xE0;
                }
                break;
            case 4:
                U16_AT(a, 0x52) += 8;
                o_f = PTR_AT(a, 0xC4);
                U16_AT(o_f, 0xC) -= U16_AT(a, 0x52);
                if (S16_AT(o_f, 0xC) < -0xFF) {
                    f_PlaySoundEffect(0x18, 0xA, 0);
                    S16_AT(a, 0x40) = 4;
                    a[5]++;
                }
                break;
            case 5:
                if (--S16_AT(a, 0x40) == 0) {
                    a[0] = 1;
                    S16_AT(PTR_AT(a, 0xC4), 0xC) = -0x100;
                    a[5] = 0;
                } else {
                    S16_AT(PTR_AT(a, 0xC4), 0xC) = (rand() & 0x3F) - 0x120;
                }
                break;
            }
        }
        a[0x2B] = 0;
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

typedef struct { u8 pad[0xC0]; u8 *parts[4]; } A196;
extern s16 D_80133254[][4];
extern u8 *f_AllocateActorModelPart();
#define PT_de39(a,i) (((A196 *)(a))->parts[i])
/* Allocates the four-part Circus bridge/gear mechanism using models 0x2C-0x2F. Before BridgeAndGearProgress
 * 13 it initializes opposing part rotations and phase 0; at or after 13 all rotations are neutral and the
 * mechanism begins in settled phase 10. */
void f_InitializeCircusBridgeGearMechanism(u8 *a) {
    s16 i;
    u8 **p;
    u8 **q;
    s32 k;
    a[8] = 4;
    k = 4;
    if (g_FreeModelPartCount < k) {
        a[4] = 3;
        return;
    }
    a[9] = k;
    a[0xD] = k;
    a[0xB] = 0;
    for (i = 0; i < a[8]; i++) {
        PT_de39(a,i) = f_AllocateActorModelPart();
        S16_AT(PT_de39(a,i), 6) = D_80133254[i][0];
        S16_AT(PT_de39(a,i), 0) = D_80133254[i][1];
        S16_AT(PT_de39(a,i), 2) = D_80133254[i][2];
        S16_AT(PT_de39(a,i), 4) = D_80133254[i][3];
        S16_AT(PT_de39(a,i), 8) = 0;
        S16_AT(PT_de39(a,i), 0xA) = 0;
        S16_AT(PT_de39(a,i), 0xC) = 0;
        PT_de39(a,i)[0x3F] = 0x28;
        f_SetActorPartModel(PT_de39(a,i), 0xC, i + 0x2C);
    }
    if (D_800BF9D6 >= 0xD) {
        a[0x5E] = 1;
        p = (u8 **)(a + 0xC0);
        S16_AT(p[0], 0xC) = 0;
        S16_AT(p[1], 0xC) = 0;
        S16_AT(p[2], 0xC) = 0;
        S16_AT(p[3], 0xC) = 0;
        a[5] = 0xA;
    } else {
        a[0x5E] = 0;
        q = (u8 **)(a + 0xC0);
        S16_AT(q[0], 0xC) = 0x400;
        S16_AT(q[1], 0xC) = -0x800;
        S16_AT(q[2], 0xC) = 0x800;
        S16_AT(q[3], 0xC) = -0x800;
        a[5] = 0;
    }
    a[0] = 1;
    S16_AT(a, 0x80) = 0xC0;
    S16_AT(a, 0x82) = 0x180;
    S16_AT(a, 0x84) = 0x4C0;
    S16_AT(a, 0x86) = 0x4C0;
    a[4]++;
}

/* Waits for BridgeAndGearProgress 12, rotates the four mechanism parts through a cosine-driven assembly with
 * repeated sound 0x17, plays completion sound 0x86, jitters for six ticks, then writes progress 13 and
 * settles the actor in phase 10. */
void f_UpdateCircusBridgeGearMechanismHandoff(u8 *a) {
    s32 v;
    s32 n;
    s32 w;
    s32 **p;
    switch (a[5]) {
    case 0:
        if (D_800BF9D6 == 0xC) {
            *(s16 *)(a + 0x60) = 0;
            a[5]++;
        }
        break;
    case 1:
        *(s16 *)(a + 0x60) += 8;
        if (*(s16 *)(a + 0x60) >= 0x400) {
            f_PlaySoundEffect(0x86, 0, 0);
            *(s16 *)(a + 0x60) = 0x400;
            *(s16 *)(a + 0x40) = 0;
            a[5]++;
        } else if ((g_FrameCounter & 7) == 0) {
            f_PlaySoundEffect(0x17, -0xA, 0);
        }
        v = rcos(*(s16 *)(a + 0x60)) >> 2;
        p = (s32 **)(a + 0xC0);
        *(s16 *)((u8 *)p[0] + 0xC) = v;
        v <<= 1;
        n = -v;
        *(s16 *)((u8 *)p[1] + 0xC) = n;
        *(s16 *)((u8 *)p[2] + 0xC) = v;
        *(s16 *)((u8 *)p[3] + 0xC) = n;
        break;
    case 2:
        (*(s16 *)(a + 0x40))++;
        if (*(s16 *)(a + 0x40) >= 6) {
            a[0x5E] = 1;
            D_800BF9D6 = 0xD;
            *(s16 *)(a + 0x60) = 0;
            a[5] = 0xA;
        } else {
            *(s16 *)(a + 0x60) = rand() & 0x3F;
        }
        w = *(u16 *)(a + 0x60);
        p = (s32 **)(a + 0xC0);
        *(s16 *)((u8 *)p[0] + 0xC) = w;
        w <<= 1;
        n = -w;
        *(s16 *)((u8 *)p[1] + 0xC) = n;
        *(s16 *)((u8 *)p[2] + 0xC) = w;
        *(s16 *)((u8 *)p[3] + 0xC) = n;
        break;
    }
    f_TestAndQueueActorForRenderWithXYZOffset(a, 0, 0, -0x260);
    f_UpdateActorUnscaledModelTransforms(a);
}

/* Lifecycle wrapper for the four-part Circus bridge/gear mechanism. It initializes the mechanism, runs the
 * stage-12-to-13 handoff, applies a 1000-unit distance visibility class to every part, and destroys the actor
 * in lifecycle state 3. */
void f_UpdateCircusBridgeGearMechanismActor(u8 *a) {
    s32 i;
    s32 v;
    switch (a[4]) {
    case 0:
        f_InitializeCircusBridgeGearMechanism(a);
        break;
    case 1:
        f_UpdateCircusBridgeGearMechanismHandoff(a);
        if (a[1] != 0) {
            if ((u32)f_ApproximateVectorLength2D(g_TombaX_s8Array - *(s16 *)(a + 0x2E), g_TombaZ_s8Array - *(s16 *)(a + 0x36)) < 0x3E8) {
                for (i = 0; i < a[8]; i++) {
                    (*(u8 **)(a + 0xC0 + i * 4))[0x3F] = 0x28;
                }
            } else {
                for (v = i = 0; i < a[8]; i++) {
                    (*(u8 **)(a + 0xC0 + i * 4))[0x3F] = v;
                }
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

void func_8011D410(u8 *a)
{
    switch (a[4]) {
    case 0:
        *(s16 *)(a + 0x80) = 0x10E;
        *(s16 *)(a + 0x82) = 0x1F4;
        *(s16 *)(a + 0x84) = 0x64;
        a[4] = 1;
        a[0] = 1;
        *(s16 *)(a + 0x86) = 0xC8;
        break;
    case 1:
        f_TestAndQueueActorForRender(a);
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

extern u8 g_EventTheEvilEarthPigPlate;
extern u8 g_Tomba_clothes;
void func_8011D4AC(u8 *a)
{
    s16 sp[8];

    switch (a[4]) {
    case 0:
        if (f_InitializeSinglePartActorModel(a, 0xC, 0x38) == 0) {
            *(s16 *)(a + 0x80) = 0x50;
            *(s16 *)(a + 0x82) = 0xA0;
            *(s16 *)(a + 0x84) = 0x140;
            *(s16 *)(a + 0x86) = 0x140;
            a[0] = 1;
            a[0x2B] = 0;
            a[0x29] = 0;
            *(s16 *)(a + 0x54) = 0;
            *(s16 *)(a + 0x56) = 0x638;
            *(s16 *)(a + 0x58) = 0;
            a[4]++;
        }
        break;
    case 1:
        if (a[0x29] != 0 && g_EventTheEvilEarthPigPlate == 0) {
            f_StartEvent(0x35);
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
            if (g_Tomba_clothes != 0x15) {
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
                f_UpdateEvent(0x35);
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

extern u8 D_80133274[];
extern u8 D_8001B4DC[];
extern u8 D_801332EC[];
extern u8 D_8013339C[];
void func_8011D724(u8 *a)
{
    u8 *g;
    u8 *st;

    switch (a[4]) {
    case 0:
        g = g_FileTable;
        if (f_InitializeMultiPartActorModel(a, 0xF, *(s32 *)(g + 0x90), D_80133274) != 0) {
            break;
        }
        *(s32 *)(a + 0x3C) = *(s32 *)(g + 0x8C);
        f_StartActorSkeletalAnimation(a, D_8001B4DC, 0);
        *(s16 *)(a + 0xB8) = 0x800;
        *(s16 *)(a + 0xBA) = 0x800;
        *(s16 *)(a + 0xBC) = 0x800;
        *(s16 *)(a + 0x56) = 0x800;
        a[0] = 9;
        *(s16 *)(a + 0x80) = 0x64;
        *(s16 *)(a + 0x82) = 0xC8;
        *(s16 *)(a + 0x84) = 0x50;
        *(s16 *)(a + 0x54) = 0;
        *(s16 *)(a + 0x58) = 0;
        *(s16 *)(a + 0x86) = 0x90;
        a[0x2B] = 0;
        a[4]++;
        f_SetActorPartModel(*(u8 **)(a + 0xEC), 0x24, 0x11);
        f_SetActorPartModel(*(u8 **)(a + 0xF0), 0x24, 0x12);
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
            if (st[0x1DE] == 2 && st[0x1D8] == 2) {
                f_InitializeActorScript(a, D_8001B4DC, D_801332EC);
                st[0x1DE] = 3;
                a[6] += 2;
            } else {
                f_InitializeActorScript(a, D_8001B4DC, D_8013339C);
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
s32 func_8011D9A0(void) {
    g_InteriorTransition = 7;
    return 1;
}

extern u8 D_801318E8[];
extern u8 D_801333F0[];
void func_8011DCEC(u8 *a);
void func_8011DD48(u8 *a);
void func_8011D9B4(u8 *a)
{
    u8 *g;
    u8 *st;

    switch (a[4]) {
    case 0:
        g = g_FileTable;
        *(s32 *)(a + 0x3C) = *(s32 *)(g + 0x38);
        st = (u8 *)&g_GameState;
        if (st[0xA3] == 0xFF) {
            if (f_InitializeMultiPartActorModel(a, 0xF, *(s32 *)(g + 0x64), D_801318E8) != 0) {
                break;
            }
            f_InitializeActorScript(a, D_8014005C_u8Array, D_801333F0);
            f_SetActorAnimation(a, 0, 0);
            a[0x5E] = 4;
            a[0xB] = 0x40;
        } else {
            if (f_InitializeMultiPartActorModel(a, 0xF, *(s32 *)(g + 0x68), D_801318E8) != 0) {
                break;
            }
            *(s32 *)(*(u8 **)(a + 0xC8) + 0x40) = 0;
            *(s32 *)(*(u8 **)(a + 0xCC) + 0x40) = 0;
            *(s32 *)(*(u8 **)(a + 0xD4) + 0x40) = 0;
            *(s32 *)(*(u8 **)(a + 0xD8) + 0x40) = 0;
            *(s32 *)(*(u8 **)(a + 0xE0) + 0x40) = 0;
            *(s32 *)(*(u8 **)(a + 0xE4) + 0x40) = 0;
            *(s32 *)(*(u8 **)(a + 0xF0) + 0x40) = 0;
            f_InitializeActorScript(a, D_8014005C_u8Array, D_801333F0);
            if (st[0xA3] == 0) {
                f_SetActorAnimation(a, 0, 0);
                a[0x5E] = 0;
            } else {
                f_SetActorAnimation(a, 0xB, 0);
                a[0x5E] = 1;
            }
        }
        a[0] = 9;
        *(s16 *)(a + 0x80) = 0x8C;
        *(s16 *)(a + 0x82) = 0x118;
        *(s16 *)(a + 0x84) = 0x8C;
        *(s16 *)(a + 0x86) = 0x118;
        a[4]++;
        break;
    case 1:
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        f_RunActorScriptInterpreter(a);
        f_AdvanceActorAnimationAndStoreCompletion(a);
        f_UpdateActorScaledOffsetModelTransforms(a);
        switch (a[5]) {
        case 0:
            func_8011DC14(a);
            break;
        case 1:
            func_8011DCEC(a);
            break;
        case 2:
            func_8011DD48(a);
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

extern s16 g_Tomba_appearanceFlags_s16;
extern u8 D_80133418[];
s32 func_8011DEB8(u8 *a);
void func_8011DC14(u8 *a)
{
    s16 flag = 0;
    u8 *g;
    u8 *p;

    switch (a[0x2B]) {
    case 2:
        if (g_Tomba_appearanceFlags_s16 & 0x8200) {
            return;
        }
        g = g_SceneState;
        if (g[2] != 1) {
            return;
        }
        if (func_8011DEB8(a) == 0) {
            return;
        }
        p = f_SpawnAreaLinkedItemPickupActor(a, g[3]);
        PTR_AT(g, 0x3C) = p;
        if (p != NULL) {
            p[0x5E] = 0;
        }
        flag = 1;
    case 3:
        if (flag) {
            f_LoadActorScript(a, D_80133418);
        } else {
            f_LoadActorScript(a, D_801333F0);
        }
        a[0x70] = 1;
        a[5] = 1;
        break;
    }
}

extern void *D_80133610[];
void func_8011DCEC(u8 *a)
{
    if (a[0x71] == 0xFF) {
        f_LoadActorScript(a, D_80133610[a[0x5E]]);
        a[5] = 2;
        a[0x70] = 1;
    }
}

void func_8011DD48(u8 *a)
{
    if (a[0x71] == 0xFF) {
        switch (a[0x5E]) {
        case 0:
        case 3:
            a[0x5E]++;
            break;
        case 2:
            f_AddItemWithoutMessage(*(s16 *)(a + 0x60), 1);
            a[0x5E] = 1;
            break;
        }
        a[5] = 0;
    }
}

extern s32 g_FileTableEntry25;
extern s32 f_InitializeMultiPartActorModel();
s32 func_8011DDD0(u8 *a) {
    switch (a[0x78]) {
    case 0:
        S16_AT(a, 0x40) = 0xA;
        f_SpawnFlaggedTransientEffectAtFixedPosition(0x805, a + 0x2C, -0x14);
        a[0x78]++;
    case 1:
        if (--S16_AT(a, 0x40) > 0) {
            break;
        }
        f_ReleaseActorModelParts(a);
        a[0x78]++;
    case 2:
        if (f_InitializeMultiPartActorModel(a, 0xF, g_FileTableEntry25, D_801318E8) == 0) {
            a[0xB] = 0x40;
            return 1;
        }
        break;
    default:
        return 0;
    }
    return 0;
}

extern u8 g_EventInvisibleTraveler;
s32 func_8011DEB8(u8 *a)
{
    u8 *g;
    if (g_EventInvisibleTraveler == 0xFF) {
        return 0;
    }
    g = g_SceneState;
    *(s16 *)(a + 0x60) = g[3];
    switch (g[3]) {
    case 0x67:
        a[0x5E] = 3;
        break;
    case 0x59 ... 0x5C:
    case 0x66:
    case 0x68:
        a[0x5E] = 2;
        break;
    default:
        *(s16 *)(a + 0x60) = -1;
        return 0;
    }
    return 1;
}

s32 func_8011DF48(u8 *a)
{
    switch (a[0x78]) {
    default:
        return 0;
    case 0:
        *(s16 *)(a + 0x40) = 0x3C;
        *(s16 *)(a + 0x42) = 6;
        a[0x78]++;
        break;
    case 1:
        if (--*(s16 *)(a + 0x42) <= 0) {
            *(s16 *)(a + 0x42) = 6;
            f_PlaySoundEffect(8, 6, -0x1E);
        }
        if (--*(s16 *)(a + 0x40) <= 0) {
            return 1;
        }
        break;
    }
    return 0;
}

extern u8 D_800BFB05;
extern u8 D_80133630[];
extern u8 D_800A3CC0[];
void func_8011DFF8(u8 *a) {
    if (a[0x2B] == 3) {
        if (D_800BFB05 != 0) {
            f_LoadActorScript(a, D_80133630);
            if (a[0x5E] != 0) {
                a[0x5E] = 2;
            }
        } else {
            f_LoadActorScript(a, D_800A3CC0);
        }
        D_800BFA2D = 1;
        a[0x70] = 1;
        a[5] = 1;
        return;
    }
    switch (a[6]) {
    case 0:
        if (--S16_AT(a, 0x40) < 0) {
            if (rand() & 1) {
                S16_AT(a, 0x50) = 0x40;
            } else {
                S16_AT(a, 0x50) = -0x40;
            }
            S16_AT(a, 0x40) = (rand() & 0xF) + 6;
            a[6]++;
        }
        break;
    case 1:
        U16_AT(a, 0x56) = (U16_AT(a, 0x56) + U16_AT(a, 0x50)) & 0xFFF;
        if (--S16_AT(a, 0x40) < 0) {
            a[6] = 0;
            S16_AT(a, 0x40) = (rand() & 0x3F) + 0x1E;
        }
        break;
    }
}

void func_8011E13C(u8 *a) {
    switch (a[4]) {
    case 0:
        func_8011E248(a);
        break;
    case 1:
        f_TestAndQueueActorForRender(a);
        f_RunActorScriptInterpreter(a);
        f_AdvanceActorAnimationAndStoreCompletion(a);
        switch (a[5]) {
        case 0:
            func_8011DFF8(a);
            break;
        case 1:
            func_8011E310(a);
            break;
        case 2:
            func_8011E36C(a);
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

extern u8 D_80131960[];
extern u8 D_800A3CD0[];
void func_8011E248(u8 *p)
{
    u8 *s = g_FileTable;

    *(s32 *)(p + 0x3C) = *(s32 *)(s + 0x38);
    if (f_InitializeMultiPartActorModel(p, 0xF, *(s32 *)(s + 0x6C), D_80131960) == 0) {
        f_InitializeActorScript(p, D_8014005C_u8Array, D_800A3CD0);
        f_SetActorAnimation(p, 9, 0);
        p[0x5E] = D_800BFA2D;
        *(s16 *)(p + 0x80) = 0x78;
        p[0xB] = 0x40;
        *(s16 *)(p + 0x84) = 0x78;
        p[0] = 9;
        *(s16 *)(p + 0x82) = 0xF0;
        *(s16 *)(p + 0x54) = 0;
        *(s16 *)(p + 0x56) = 0;
        *(s16 *)(p + 0x58) = 0;
        *(s16 *)(p + 0x86) = 0xD2;
        p[0x2B] = 0;
        p[0x29] = 0;
        p[4]++;
    }
}

extern void *D_801337B0[];
void func_8011E310(u8 *p)
{
    if (p[0x71] == 0xFF) {
        f_LoadActorScript(p, D_801337B0[p[0x5E]]);
        p[0x70] = 1;
        p[5] = 2;
    }
}

void func_8011E36C(u8 *p)
{
    if (p[0x71] == 0xFF) {
        switch (p[0x5E]) {
        case 0:
            p[0x5E]++;
            D_800BFA2D = 1;
            break;
        case 2:
            p[4] = 3;
            return;
        }
        p[5] = 0;
        p[6] = 0;
        *(s16 *)(p + 0x40) = 0x1E;
    }
}

s32 func_8011E3D4(u8 *a)
{
    if (D_800BFB05 != 0) {
        a[0x5E] = 2;
        return 3;
    }
    return 2;
}

extern u8 D_801337C8[];
extern u8 D_801337F0[];
extern u8 D_801337E0[];
extern u8 D_800BFAEA;
s32 func_8011E3FC(u8 *a)
{
    switch (a[6]) {
    case 0:
        if (a[0x2B] == 3) {
            a[6] = 1;
            f_BeginScriptedInteractionAudio(1, 3);
            f_InitializeActorScript(a, D_8014005C_u8Array, D_801337C8);
            a[0x70] = 1;
        }
        break;
    case 1:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            a[6]++;
            f_InitializeActorScript(a, D_8014005C_u8Array, D_801337F0);
            a[0x70] = 1;
        }
        break;
    case 2:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            if (D_800BFAEA != 0) {
                return 2;
            }
            a[6]++;
            f_InitializeActorScript(a, D_8014005C_u8Array, D_801337E0);
            a[0x70] = 1;
        }
        break;
    case 3:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            f_EndScriptedInteractionAudio();
            return 1;
        }
        break;
    }
    return 0;
}

extern u8 D_80133850[];
s32 func_8011E554(u8 *a)
{
    switch (a[6]) {
    case 0:
        if (a[0x2B] == 3) {
            a[6] = 1;
            f_BeginScriptedInteractionAudio(1, 3);
            f_InitializeActorScript(a, D_8014005C_u8Array, D_801337C8);
            a[0x70] = 1;
        }
        break;
    case 1:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            a[6]++;
            f_InitializeActorScript(a, D_8014005C_u8Array, D_80133850);
            a[0x70] = 1;
        }
        break;
    case 2:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            a[6]++;
            f_InitializeActorScript(a, D_8014005C_u8Array, D_801337E0);
            a[0x70] = 1;
        }
        break;
    case 3:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            a[6] = 0;
            f_EndScriptedInteractionAudio();
        }
        break;
    }
    return 0;
}

extern u8 D_800BFA37;
extern u8 D_80133860[];
extern u8 D_80133868[];
extern u8 D_801338A8[];
extern u8 D_801338B0[];
extern u8 D_801338B8[];
extern u8 D_801338C0[];
extern u8 D_801338C8[];
extern u8 D_801338D0[];
s32 func_8011E688(u8 *a)
{
    u8 *g;

    switch (a[6]) {
    case 0:
        if (a[0x2B] == 3) {
            a[6]++;
            f_BeginScriptedInteractionAudio(1, 3);
            f_InitializeActorScript(a, D_8014005C_u8Array, D_801337C8);
            a[0x70] = 1;
        }
        break;
    case 1:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            a[6]++;
            f_InitializeActorScript(a, D_8014005C_u8Array, D_80133860);
            a[0x70] = 1;
        }
        break;
    case 2:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            g = (u8 *)&g_GameState;
            if (g[0x27A] != 0) {
                a[6]++;
                f_InitializeActorScript(a, D_8014005C_u8Array, D_80133868);
            } else {
                a[6] += 2;
                if (g[0x1C7] == 5) {
                    f_InitializeActorScript(a, D_8014005C_u8Array, D_801337E0);
                } else {
                    f_InitializeActorScript(a, D_8014005C_u8Array, D_801338D0);
                }
            }
            a[0x70] = 1;
        }
        break;
    case 3:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            if (D_800BFA37 == 1) {
                f_InitializeActorScript(a, D_8014005C_u8Array, D_801338A8);
            } else if (D_800BFA37 == 2) {
                f_InitializeActorScript(a, D_8014005C_u8Array, D_801338B0);
            } else if (D_800BFA37 == 3) {
                f_InitializeActorScript(a, D_8014005C_u8Array, D_801338B8);
            } else if (D_800BFA37 == 4) {
                f_InitializeActorScript(a, D_8014005C_u8Array, D_801338C0);
            } else if (D_800BFA37 == 5) {
                f_InitializeActorScript(a, D_8014005C_u8Array, D_801338C8);
            }
            a[0x70] = 1;
            a[6]--;
        }
        break;
    case 4:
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

s32 func_8011E900(u8 *a) {
    s32 s = a[6];
    switch (s) {
    case 0:
        if (a[0x2B] == 3) {
            a[6] = 1;
            f_BeginScriptedInteractionAudio(1, 3);
            f_InitializeActorScript(a, D_8014005C_u8Array, D_801337C8);
            a[0x70] = 1;
            S16_AT(a, 0x40) = 0;
        }
        break;
    case 1:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            u8 *g = (u8 *)&g_GameState;
            s32 n;
            S16_AT(a, 0x40)++;
            n = S16_AT(a, 0x40);
            if (g[0x1C7] < n) {
                a[6]++;
                if (g[0x1C7] == 5) {
                    f_InitializeActorScript(a, D_8014005C_u8Array, D_801337E0);
                } else {
                    f_InitializeActorScript(a, D_8014005C_u8Array, D_801338D0);
                }
            } else if (n == 1) {
                f_InitializeActorScript(a, D_8014005C_u8Array, D_801338A8);
            } else if (n == 2) {
                f_InitializeActorScript(a, D_8014005C_u8Array, D_801338B0);
            } else if (n == 3) {
                f_InitializeActorScript(a, D_8014005C_u8Array, D_801338B8);
            } else if (n == 4) {
                f_InitializeActorScript(a, D_8014005C_u8Array, D_801338C0);
            } else if (n == 5) {
                f_InitializeActorScript(a, D_8014005C_u8Array, D_801338C8);
            }
            a[0x70] = 1;
        }
        break;
    case 2:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            a[6] = 0;
            f_EndScriptedInteractionAudio();
        }
        break;
    }
    return 0;
}

extern u8 D_801315A0[];
extern u8 D_800BFA13;
void func_8011EB04(u8 *a)
{
    u8 *g;
    u8 *st;
    s32 r;
    s32 k;

    switch (a[4]) {
    case 0:
        g = g_FileTable;
        if (f_InitializeMultiPartActorModel(a, 0xF, *(s32 *)(g + 0x50), D_801315A0) != 0) {
            break;
        }
        *(s32 *)(a + 0x3C) = *(s32 *)(g + 0x38);
        a[0] = 9;
        *(s16 *)(a + 0x80) = 0x8C;
        *(s16 *)(a + 0x82) = 0x118;
        *(s16 *)(a + 0x84) = 0x88;
        *(s16 *)(a + 0x86) = 0x220;
        a[0xBF] = 0;
        a[4]++;
        a[0xB] = (a[0xB] & 0xC0) | 0x40;
        st = (u8 *)&g_GameState;
        if ((st[0x1A3] & 0x1F) != 0x1F) {
            a[5] = 0;
            f_SetActorPartModel(*(u8 **)(a + 0xC0), 0x14, 0xF);
            a[8] = 1;
            a[0] = 2;
            break;
        }
        if (st[0xC4] != 0xFF) {
            a[5] = 1;
        } else {
            if (st[0x27A] != 0) {
                a[5] = 3;
            } else if (st[0x1C7] != 0) {
                a[5] = 4;
            } else {
                a[5] = 2;
            }
        }
        f_StartActorSkeletalAnimation(a, D_8014005C_u8Array, 0x38);
        break;
    case 1:
        switch (a[5]) {
        case 0:
            if ((D_800BFA13 & 0x1F) == 0x1F) {
                a[5]++;
                f_SetActorPartModel(*(u8 **)(a + 0xC0), 0x14, 0);
                f_StartActorSkeletalAnimation(a, D_8014005C_u8Array, 0x38);
                a[0] = 9;
            }
            break;
        case 1:
            r = func_8011E3FC(a);
            if (r == 1) {
                a[5] = 2;
                a[6] = 0;
            } else if (r == 2) {
                a[5] = 3;
                a[6] = 1;
            }
            break;
        case 2:
            func_8011E554(a);
            break;
        case 3:
            if (func_8011E688(a) != 0) {
                a[5]++;
            }
            break;
        case 4:
            func_8011E900(a);
            break;
        }
        if (f_TestAndQueueActorForRender(a) != 0) {
            if (a[5] != 0) {
                f_AdvanceActorAnimationAndStoreCompletion(a);
            }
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

extern s32 f_SpawnTransientEffectAtFixedPosition();
s32 func_8011EDB8(u8 *a)
{
    s16 v[6];

    f_PlaySoundEffect(7, 0, 0);
    v[1] = *(u16 *)(a + 0x2E) + 0x32;
    v[3] = *(u16 *)(a + 0x32) + 0x96;
    v[5] = *(u16 *)(a + 0x36);
    f_SpawnTransientEffectAtFixedPosition(8, v, -0x20);
    v[3] = *(u16 *)(a + 0x32) + 0xFA;
    f_SpawnTransientEffectAtFixedPosition(8, v, -0x20);
    v[5] = *(u16 *)(a + 0x36) - 0x64;
    f_SpawnTransientEffectAtFixedPosition(8, v, -0x20);
    v[5] = *(u16 *)(a + 0x36) + 0x64;
    f_SpawnTransientEffectAtFixedPosition(8, v, -0x20);
    return 1;
}

s32 func_8011EE70(u8 *p)
{
    u8 *e = g_Tomba;

    switch (p[0x78]) {
    case 0:
        p[0x78] = 1;
        g_TombaCutsceneControl = 0;
        e[5] = 0x29;
        e[6] = 0;
        goto end;
    case 1:
        if (g_TombaCutsceneControl) {
            return 1;
        }
    end:
    default:
        return 0;
    }
}

s32 func_8011EED4(void *arg0) {
    func_801173A8(arg0);
    f_RemoveItemWithMessage(0x36, 1);
    g_GameState.pad1[0x1C6] += 1;
    return 1;
}

s32 func_8011EF18(void *arg0) {
    S8_AT(arg0, 0xBF) = 1;
    return 1;
}

s32 func_8011EF28(void *arg0) {
    return U8_AT(arg0, 0xBF) == 0;
}

extern s32 g_FileTableEntry22;
extern s32 g_FileTableEntry23;
extern u8 D_80131618[];
extern u8 D_80131708[];
extern u8 D_80131690[];
extern u8 D_80131780[];
s32 func_8011EF34(u8 *a)
{
    s32 k;


    k = 0xF;
    if (a[3] & 0x20) {
        k = 0x10;
    }
    if (!(g_PurifiedAreas & 0x80)) {
        if (!(a[3] & 0x40)) {
            if (f_InitializeMultiPartActorModel(a, k, g_FileTableEntry22, D_80131618) == 0) {
                goto ret1;
            }
            return 0;
        } else {
            if (f_InitializeMultiPartActorModel(a, k, g_FileTableEntry23, D_80131708) == 0) {
                goto ret1;
            }
            return 0;
        }
    } else if (!(a[3] & 0x40)) {
        if (f_InitializeMultiPartActorModel(a, k, g_FileTableEntry22, D_80131690) == 0) {
            goto ret1;
        }
        return 0;
    }
    if (f_InitializeMultiPartActorModel(a, k, g_FileTableEntry23, D_80131780) != 0) {
        return 0;
    }
ret1:
    return 1;
}

extern u8 D_80133900[];
s32 f_CompleteUseTheSeesawEventIfResolved(void);
s32 func_8011EFF8(u8 *a) {
    u8 *t;

    a[1] = 1;
    f_QueueClass2Or9ActorForRender(a);
    switch (a[6]) {
    case 0:
        a[0] = 3;
        a[0x47] = *(u16 *)(a + 0x56) >> 4;
        f_LoadActorScript(a, D_800A3D18_u8Array);
        a[0x70] = 2;
        a[6]++;
        break;
    case 1:
        if (a[0x70] == 0xFF) {
            if (f_CompleteUseTheSeesawEventIfResolved() == 0) {
                f_LoadActorScript(a, &D_80133900);
            } else {
                t = *(u8 **)(a + 0x14);
                f_LoadActorScript(a, *(void **)(t + 0xC));
                a[0x7A] = t[0x10];
            }
            a[0x70] = 2;
            a[6]++;
        }
        break;
    case 2:
        if (a[0x70] == 0xFF) {
            a[6]++;
        }
        break;
    case 3:
        if (f_StepActorYawTowardAngle(a, a[0x47] << 4, 0x100) != 0) {
            f_RestorePreviousCameraMode();
            f_EndScriptedInteractionAudio();
            *(s16 *)(a + 0x40) = 0x14;
            a[6]++;
        }
        break;
    case 4:
        if (--*(s16 *)(a + 0x40) <= 0) {
            a[0] = 9;
            return 1;
        }
        break;
    }
    f_RunActorScriptInterpreter(a);
    f_AdvanceActorAnimationAndStoreCompletion(a);
    return 0;
}

/* Runs randomized movement within the X/Z bounds referenced by actor field +0x14. It chooses a facing
 * direction, advances until a collision or boundary, and alternates moving and waiting animation phases.
 * Called by multiple Circus actors, including the clown's later mode. */
void f_UpdateCircusNpcBoundedWander(u8 *a) {
    u8 *t = *(u8 **)(a + 0x14);
    s32 r;
    s32 s;
    s16 k;
    s16 spd;
    s32 d;
    s32 v;
    u8 q;

    switch (a[6]) {
    case 0:
        r = rand() & 0x7F;
        S16_AT(a, 0x40) = (rand() & 0x1F) + 0x10;
        if (r & 0x60) {
            a[6] = 3;
            break;
        }
        s = 0;
        spd = S16_AT(t, 0x12);
        k = (spd * 9) / 10;
        if (a[0x5F] & 1) {
            u16 tx = U16_AT(t, 4);
            s16 lim = k;
            s16 ax;

            if (k == 0) {
                lim = spd;
            }
            ax = S16_AT(a, 0x2E);
            if (lim < abs((s16)tx - ax)) {
                if (k == 0) {
                    if ((s16)tx < ax) {
                        S16_AT(a, 0x2E) = tx + spd;
                    } else {
                        S16_AT(a, 0x2E) = tx - spd;
                    }
                }
                v = 1;
            } else {
                v = 0;
            }
            s |= v;
        }
        if (a[0x5F] & 2) {
            u16 tz = U16_AT(t, 8);
            s16 lim = k;
            s16 az;

            if (k == 0) {
                lim = S16_AT(t, 0x12);
            }
            az = S16_AT(a, 0x36);
            if (lim < abs((s16)tz - az)) {
                if (k == 0) {
                    if ((s16)tz < az) {
                        S16_AT(a, 0x36) = tz + U16_AT(t, 0x12);
                    } else {
                        S16_AT(a, 0x36) = tz - U16_AT(t, 0x12);
                    }
                }
                v = 1;
            } else {
                v = 0;
            }
            s |= v;
        }
        if (s == 0) {
            if ((a[0x5F] & 0xF) == 3) {
                a[0x47] = r;
            } else {
                S16_AT(a, 0x40) = S16_AT(a, 0x40) * 2;
                {
                    s32 x = (U16_AT(a, 0x42) & 1) << 4;
                    a[0x47] = x;
                    if (a[0x5F] & 2) {
                        a[0x47] = x + 8;
                    }
                }
            }
        } else {
            d = (ratan2(S16_AT(a, 0x36) - S16_AT(t, 8), S16_AT(t, 4) - S16_AT(a, 0x2E)) & 0xFFF) / 128;
            a[0x47] = d;
            if ((a[0x5F] & 0xF) != 3) {
                S16_AT(a, 0x42) = ((u32)d >> 4) & 1;
            }
        }
        a[6]++;
        break;
    case 1:
        if (f_StepActorYawTowardAngle(a, a[0x47] << 7, 0x100) != 0) {
            {
                s32 n;
                switch (a[0x7B]) {
                case 23:
                    n = 0x18;
                    break;
                case 50:
                    n = 0x33;
                    break;
                case 34:
                    n = 0x23;
                    break;
                case 1: case 10: case 20: case 30: case 40:
                default:
                    n = 4;
                    break;
                }
                f_SetActorAnimationIfChanged(a, n, 8);
            }
            S16_AT(a, 0x44) = 0xC00;
            a[6]++;
        }
        break;
    case 2:
        if (U16_AT(*(u8 **)(a + 0x38), 4) == 0) {
            a[0x5F] &= 0x7F;
        } else if (!(a[0x5F] & 0x80)) {
            f_PlaySoundEffect(0, 0, 0);
            a[0x5F] |= 0x80;
        }
        if (--S16_AT(a, 0x40) <= 0) {
            f_SetActorAnimationIfChanged(a, a[0x7B], 8);
            S16_AT(a, 0x40) = rand() & 0x1F;
            a[6] = 3;
        }
        s = f_MoveCircusActorForwardAndTestCollision(a, 1);
        if (a[0x5F] & 1) {
            if (S16_AT(t, 0x12) < __builtin_abs(S16_AT(t, 4) - S16_AT(a, 0x2E))) {
                if (S16_AT(t, 4) < S16_AT(a, 0x2E)) {
                    S16_AT(a, 0x2E) = U16_AT(t, 4) + U16_AT(t, 0x12);
                } else {
                    S16_AT(a, 0x2E) = U16_AT(t, 4) - U16_AT(t, 0x12);
                }
                v = 1;
            } else {
                v = 0;
            }
            s |= v << 1;
        }
        if (a[0x5F] & 2) {
            if (S16_AT(t, 0x12) < __builtin_abs(S16_AT(t, 8) - S16_AT(a, 0x36))) {
                if (S16_AT(t, 8) < S16_AT(a, 0x36)) {
                    S16_AT(a, 0x36) = U16_AT(t, 8) + U16_AT(t, 0x12);
                } else {
                    S16_AT(a, 0x36) = U16_AT(t, 8) - U16_AT(t, 0x12);
                }
                v = 1;
            } else {
                v = 0;
            }
            s |= v << 2;
        }
        f_TestCircusActorGroundContact(a);
        if (s != 0) {
            f_SetActorAnimationIfChanged(a, a[0x7B], 8);
            S16_AT(a, 0x40) = rand() & 0x3F;
            a[6] = 3;
        }
        break;
    case 3:
        if (--S16_AT(a, 0x40) <= 0) {
            a[6] = 0;
        }
        break;
    }
}

void func_8011F6A4(u8 *a) {
    u8 *g;

    switch (a[5]) {
    case 0:
        if (a[0xBF] == 0xFF) {
            a[5] = 1;
        }
        g = g_SceneState;
        if (g[0xE] != 0 && g[0xF] == a[0xBF]) {
            f_SnapCircusActorToGround(a);
            a[5]++;
        }
        break;
    case 1:
        if (a[0xBF] != 0xFF) {
            g = g_SceneState;
            if (g[0xE] == 0 || g[0xF] != a[0xBF]) {
                break;
            }
        }
        if (f_TestAndQueueActorForRender(a) != 0) {
            f_AdvanceActorSkeletalAnimation(a);
            if (g_ScriptedInteractionMode == 0 && a[0x2B] == 3) {
                f_BeginCircusInteractionForResolvedState(1);
                a[6] = 0;
                a[5]++;
            }
        }
        break;
    case 2:
        if (func_8011EFF8(a) != 0) {
            a[5] = 1;
        }
        break;
    }
}

void func_8011F7F4(u8 *a) {
    s32 one = 1;
    u8 *g;
    switch (a[5]) {
    case 0:
        if (a[0xBF] == 0xFF) {
            a[5] = one;
        }
        g = g_SceneState;
        if (g[0xE] != 0 && g[0xF] == a[0xBF]) {
            f_SnapCircusActorToGround(a);
            a[5]++;
        }
        break;
    case 1:
        if (a[0xBF] != 0xFF) {
            g = g_SceneState;
            if (g[0xE] == 0) {
                break;
            }
            if (g[0xF] != a[0xBF]) {
                break;
            }
        }
        if (f_TestAndQueueActorForRender(a) != 0) {
            f_AdvanceActorSkeletalAnimation(a);
            if (g_ScriptedInteractionMode == 0) {
                if (!(a[0x2B] & 2)) {
                    a[0] = 3;
                    a[6] = 0;
                    a[5] = 3;
                }
                if (a[0x2B] == 3) {
                    f_BeginCircusInteractionForResolvedState(1);
                    a[6] = 0;
                    a[5] = 2;
                }
            }
        }
        break;
    case 2:
        if (func_8011EFF8(a) != 0) {
            a[5] = one;
        }
        break;
    case 3:
        if (a[0xBF] != 0xFF) {
            g = g_SceneState;
            if (g[0xE] == 0) {
                break;
            }
            if (g[0xF] != a[0xBF]) {
                break;
            }
        }
        if (f_TestAndQueueActorForRender(a) != 0) {
            f_AdvanceActorSkeletalAnimation(a);
            if ((a[0x2B] & 2) || g_ScriptedInteractionMode != 0) {
                a[0] = 9;
                f_SetActorAnimationIfChanged(a, a[0x7B], 8);
                a[5] = one;
            } else {
                f_UpdateCircusNpcBoundedWander(a);
            }
        }
        break;
    }
}

/* tools/dispatch.py draft of f_UpdateCircusNpcActor (a07, 0x244 bytes): 2 inlined bodies
 * register maps (body -> here): 
 *   func_80120004_inl (a07:func_80120004, cover 1.00, regs 0.98): a0->s0, a1->a0
 *   func_8012009C_inl (a07:func_8012009C, cover 1.00, regs 1.00): same registers
 * notes:
 *   func_80120004_inl: the copy at 8011FA38 branches out to .L8011FC38 .L8011FB30: a value-returning helper used in a condition (beqz on its result stands in for each exit; check which result goes where)
 *   func_80120004_inl: code inside the copy is also reached from outside (.L8011FA44 8011FA44, .L8011FA5C 8011FA5C: a tail gcc cross-jumped, or a case entering it): that path is missing from the draft; write it out in full (gcc merges the identical tails again), from tools/decomp.py's draft
 *   func_80120004_inl: replaces 8011FA3C-8011FAF4
 *   func_8012009C_inl: the copy at 8011FB98 branches out to .L8011FC18 .L8011FC0C: a value-returning helper used in a condition (beqz on its result stands in for each exit; check which result goes where)
 *   func_8012009C_inl: replaces 8011FB98-8011FBF8
 * next: fix the draft's types and the helper calls' arguments, then
 *   python3 -I tools/ccheck.py THIS.c --prog a07 --func f_UpdateCircusNpcActor --sbs
 *   python3 -I tools/install_c.py THIS.c --prog a07 */

extern void *g_CircusNpcUpdateByType[];
extern u8 D_800BF9D9;
/* func_80120004, inlined */
static inline void func_80120004_inl(u8 *a)
{
    s32 k = 0x80;
    s32 t = g_FileTableEntry14;

    *(s16 *)(a + 0x58) = 0;
    *(s16 *)(a + 0x54) = 0;
    a[0xB] = k;
    a[0] = 9;
    *(s32 *)(a + 0x3C) = t;
    if (!(g_PurifiedAreas & k)) {
        *(s16 *)(a + 0x80) = 0xC0;
        *(s16 *)(a + 0x82) = 0x180;
        *(s16 *)(a + 0x84) = 0xE0;
        *(s16 *)(a + 0x86) = 0x16C;
    } else {
        *(s16 *)(a + 0x82) = 0x100;
        *(s16 *)(a + 0x84) = 0xA0;
        *(s16 *)(a + 0x80) = k;
        *(s16 *)(a + 0x86) = 0x145;
        if (a[3] & 0x40) {
            *(s16 *)(a + 0x86) = 0x140;
        }
    }
    a[0x2B] = 0;
    a[0x29] = 0;
    a[0x5E] = 0;
}
/* func_8012009C, inlined */
static inline void func_8012009C_inl(void *arg0) {
    u8 temp_v1;

    temp_v1 = U8_AT(arg0, 0x5E);
    switch (temp_v1) {                               
    case 0:
        if ((U8_AT(arg0, 1) != 0) && (func_8011EF34(arg0) != 0)) {
            U8_AT(arg0, 0x5E) = 1U;
            return;
        }
        return;
    case 1:
        if (U8_AT(arg0, 1) == 0) {
            f_ReleaseActorModelParts(arg0);
            U8_AT(arg0, 0x5E) = 0U;
        }
        break;
    }
}
/* Generic Circus NPC lifecycle and model-part dispatcher. Actors with reward_type bit 0x80 initialize
 * directly from their linked script data; other actors use reward_type bits 0-4 to select one of eight
 * callbacks from g_CircusNpcUpdateByType. It also streams model parts by visibility and destroys actors when
 * CircusUnknown reaches state 2. */
void f_UpdateCircusNpcActor(u8 *a)
{
    void *f;

    switch (a[4]) {
    case 0:
        func_80120004_inl(a);
        if (!(a[3] & 0x80)) {
            func_8011EF34(a);
            f = g_CircusNpcUpdateByType[a[3] & 0x1F];
            *(void **)(a + 0x1C) = f;
            if (f == NULL) {
                f_DestroyActor(a);
                break;
            }
            *(s16 *)(a + 0x56) = 0;
        } else {
            f_InitializeActorScript(a, D_8014005C_u8Array, *(s32 *)(*(u8 **)(a + 0x14) + 0xC));
            f_SetActorAnimation(a, a[0x7B], 0);
            a[4]++;
        }
        break;
    case 1:
        if (!(a[0x5F] & 0xF)) {
            func_8011F6A4(a);
        } else {
            func_8011F7F4(a);
        }
        func_8012009C_inl(a);
        if (a[1] != 0) {
            f_UpdateActorScaledOffsetModelTransforms(a);
        }
        a[0x29] = 0;
        a[0x2B] = 0;
        if (D_800BF9D9 == 2) {
            a[4] = 3;
        }
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

typedef struct {
    u8 b0, b1, b2, b3;
    s16 x, y, z;
    s16 w;
    u8 pad[8];
} Npc8011FC50;
typedef struct { u8 pad[0xC]; s32 v[16]; } Arr8011FC50;
extern Npc8011FC50 *D_80133B08[];
static inline u8 *GS8011FC50(void)
{
    return (u8 *)&g_GameState;
}
static inline s32 Spawn8011FC50(void)
{
    Npc8011FC50 *t = D_80133B08[GS8011FC50()[0x167]];
    s32 i;
    u8 *e;

    for (i = 0; t->b0 != 0xFF; i++, t++) {
        e = f_AllocateActorRecordByType(3, 9, 0);
        if (e == 0) {
            return 0;
        }
        S32_AT(e, 0x1C) = (s32)f_UpdateCircusNpcActor;
        e[3] = t->b1 + (i - 0x80);
        e[2] = 0x52;
        S16_AT(e, 0x56) = t->w;
        e[0x5F] = t->b0;
        if ((e[0xBF] = t->b2) != 0xFF) {
            e[0x28] |= 0x80;
        }
        S32_AT(e, 0x14) = (s32)t;
        if ((U16_AT(GS8011FC50(), 0x5E6) & 0x80) && t->b1 != 0) {
            e[0x7B] = 1;
        } else {
            e[0x7B] = 0x17;
        }
        S16_AT(e, 0x2E) = t->x;
        S16_AT(e, 0x32) = t->y;
        S16_AT(e, 0x36) = t->z;
    }
    return 1;
}
void func_8011FC50(u8 *a)
{
    s16 i;
    u8 *g;

    switch (a[4]) {
    case 0:
        if (g_TimeStopped != 0) {
            a[4] = 3;
            break;
        }
        for (i = 0; i < 16; i++) {
            ((Arr8011FC50 *)a)->v[i] = 0;
        }
        if (Spawn8011FC50() != 0) {
            a[4]++;
        }
        break;
    case 1:
        g = (u8 *)&g_GameState;
        switch (g[0x169]) {
        case 1:
            if (g_InsideWeaponlessInterior == 0) {
                g[0x169] = 2;
            }
            break;
        case 2:
            g[0x169] = 3;
            break;
        case 3:
            g[0x169] = 0;
            Spawn8011FC50();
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

void func_80120004(u8 *a)
{
    s32 k = 0x80;
    s32 t = g_FileTableEntry14;

    *(s16 *)(a + 0x58) = 0;
    *(s16 *)(a + 0x54) = 0;
    a[0xB] = k;
    a[0] = 9;
    *(s32 *)(a + 0x3C) = t;
    if (!(g_PurifiedAreas & k)) {
        *(s16 *)(a + 0x80) = 0xC0;
        *(s16 *)(a + 0x82) = 0x180;
        *(s16 *)(a + 0x84) = 0xE0;
        *(s16 *)(a + 0x86) = 0x16C;
    } else {
        *(s16 *)(a + 0x82) = 0x100;
        *(s16 *)(a + 0x84) = 0xA0;
        *(s16 *)(a + 0x80) = k;
        *(s16 *)(a + 0x86) = 0x145;
        if (a[3] & 0x40) {
            *(s16 *)(a + 0x86) = 0x140;
        }
    }
    a[0x2B] = 0;
    a[0x29] = 0;
    a[0x5E] = 0;
}

void func_8012009C(void *arg0) {
    u8 temp_v1;

    temp_v1 = U8_AT(arg0, 0x5E);
    switch (temp_v1) {                              /* irregular */
    case 0:
        if ((U8_AT(arg0, 1) != 0) && (func_8011EF34(arg0) != 0)) {
            U8_AT(arg0, 0x5E) = 1U;
            return;
        }
        return;
    case 1:
        if (U8_AT(arg0, 1) == 0) {
            f_ReleaseActorModelParts(arg0);
            U8_AT(arg0, 0x5E) = 0U;
        }
        break;
    }
}

extern s32 *D_800E7E74;
extern u8 D_80133B70[];
extern u8 D_80133C00[];
extern u8 D_80133CF0[];
/* Runs actor-table mode 0's pre-Use-the-Seesaw dialogue chain. Three scripts advance on completed
 * interaction; the final script releases one model-part slot and changes the NPC to the bridge/gear handoff
 * behavior. The NPC's player-facing identity is not encoded by this function. */
void f_UpdateCircusBridgeGearNpcPreSeesawDialogue(u8 *a)
{
    switch (a[5]) {
    case 0:
        *(s16 *)(a + 0x56) = 0x800;
        *(s16 *)(a + 0x2E) = 0x170C;
        *(s16 *)(a + 0x32) = -0xD0C;
        *(s16 *)(a + 0x36) = 0x2D17;
        a[0x7B] = 0x17;
        a[0x28] &= 0x7F;
        f_SetActorAnimation(a, 0x17, 0);
        a[5]++;
    case 1:
        f_TestAndQueueActorForRender(a);
        if (a[0x2B] == 3) {
            a[0x47] = 1;
            f_BeginScriptedInteractionAudio(1, 3);
            f_LoadActorScript(a, D_80133B70);
            a[0x70] = 2;
            a[5]++;
        }
        break;
    case 2:
        if (a[1] = a[0x47]) {
            f_QueueClass2Or9ActorForRender(a);
        }
        if (a[0x70] == 0xFF) {
            f_LoadActorScript(a, D_80133C00);
            a[0x70] = 2;
            a[5]++;
        }
        break;
    case 3:
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        if (a[0x70] == 0xFF) {
            f_LoadActorScript(a, D_80133CF0);
            a[0x70] = 2;
            a[5]++;
        }
        break;
    case 4:
        if (a[0x70] == 0xFF) {
            g_FreeModelPartCount++;
            a[9]--;
            *--D_800E7E74 = *(s32 *)(a + (a[9] << 2) + 0xC0);
            a[0x5E] = 1;
            a[6] = 0;
            a[5] = 0;
            a[8] = a[9];
            a[0x28] |= 0x80;
        }
        break;
    }
    f_RunActorScriptInterpreter(a);
    f_AdvanceActorAnimationAndStoreCompletion(a);
    a[8] = a[9]; if (a[9] == 0x10) {
        *(s16 *)(*(u8 **)(a + 0xFC) + 0xA) = 0x40;
        *(s16 *)(*(u8 **)(a + 0xFC) + 0xC) = 0xE10;
    }
}

extern s16 D_800E7EEA;
extern void *D_800BF860;
extern s32 g_Area0SpawnedIndexedPickupMask;
extern u8 D_1F8000DC[];
extern u8 D_80133D7C[];
extern u8 D_8013F730[];
extern u8 D_80133D64[];
extern u8 D_80133D70[];
extern u8 D_80133E94[];
/* Runs the NPC cutscene that coordinates late Circus bridge/gear progress. On the completed Use-the-Seesaw
 * branch it records ClosetKeyCollected bit 0, hides/repositions Tomba, temporarily writes
 * Area0SpawnedIndexedPickupMask = 1, requests mechanism progress 12, waits for progress 13, finishes the
 * camera/script sequence, writes progress 14, clears that mask back to 0, and switches to post-handoff
 * dialogue. */
void f_RunCircusBridgeGearNpcStage12Handoff(u8 *a) {
    s32 one = 1;
    s32 s;

    switch (a[5]) {
    case 0:
        S16_AT(a, 0x2E) = 0x157C;
        S16_AT(a, 0x32) = -0xD0C;
        S16_AT(a, 0x36) = 0x2EE0;
        S16_AT(a, 0x56) = 0x400;
        a[0x7B] = 0x31;
        f_SetActorAnimation(a, 0x31, 0);
        a[5]++;
    case 1:
        {
            u8 *g = g_SceneState;
            if (g[0xE] == 0) return;
            if (g[0xF] != 7) return;
        }
        if (f_TestAndQueueActorForRender(a) == 0) return;
        s = a[0x2B];
        if (s == 3) {
            f_BeginCircusInteractionForResolvedState(s);
            {
            u8 *g = (u8 *)&g_GameState;
            if (g[0x68] == 0xFF) {
                g[0x1D5] |= 1;
                f_LoadActorScript(a, D_80133D7C);
                a[5] = s;
            } else {
                f_LoadActorScript(a, D_8013F730);
                a[5] = 2;
            }
            }
            a[6] = 0;
            a[0x70] = 2;
        }
        break;
    case 2:
        a[1] = one;
        f_QueueClass2Or9ActorForRender(a);
        switch (a[6]) {
        case 0:
            if (a[0x70] == 0xFF) {
                a[6] = one;
            }
            break;
        case 1:
            if (f_StepActorYawTowardAngle(a, 0x400, 0x100) != 0) {
                a[5] = 0;
            }
            break;
        }
        break;
    case 3:
        switch (a[6]) {
        case 0:
            a[1] = 1;
            f_QueueClass2Or9ActorForRender(a);
            if (a[0x70] == 0xFF) {
                S16_AT(a, 0x40) = 0;
                f_SetActorAnimation(a, 0x30, 4);
                D_800BF860 = a;
                {
                    u8 *g = g_Tomba;
                    g[5] = 0x21;
                    g[6] = 0;
                }
                a[6]++;
            }
            break;
        case 1:
            a[1] = 1;
            f_QueueClass2Or9ActorForRender(a);
            if (++S16_AT(a, 0x40) >= 0x2D) {
                g_Area0SpawnedIndexedPickupMask = 1;
                D_800E7EEA = 0x2007;
                a[7] = 0;
                a[6]++;
            }
            break;
        case 2:
            a[1] = 1;
            f_QueueClass2Or9ActorForRender(a);
            switch (a[7]) {
            case 0:
                if (g_InteriorTransitionGate == 2) {
                    D_800E7EEA = 0;
                    a[7]++;
                }
                break;
            case 1:
                if (g_InteriorTransitionGate == 1) {
                    g_CameraState_u8Array[0x64] = 7;
                    f_SetCameraTransform(g_CameraState_u8Array, D_80133D64);
                    a[6]++;
                }
                break;
            }
            break;
        case 3:
            if (g_InteriorTransitionGate == 0) {
                D_800BF9D6 = 0xC;
                a[6]++;
            }
            break;
        case 4:
            if (D_800BF9D6 == 0xD) {
                S16_AT(a, 0x40) = 0;
                a[6]++;
            }
            break;
        case 5:
            if (++S16_AT(a, 0x40) >= 0x1F) {
                u8 *e = g_CameraState_u8Array;
                e[0x64] = 7;
                f_SetCameraFocusPosition(D_1F8000DC);
                f_StartCameraTransformInterpolation(e, D_80133D70, 0x18);
                a[6]++;
            }
            break;
        case 6:
            if (f_UpdateCameraTransformInterpolation(g_CameraState_u8Array) == 1) {
                {
                    u8 *g = g_Tomba;
                    S16_AT(g, 0x2E) = 0x15E0;
                    S16_AT(g, 0x36) = 0x2D26;
                }
                f_LoadActorScript(a, D_80133E94);
                a[0x70] = 2;
                a[6]++;
            }
            break;
        case 7:
            g_Tomba_active = 1;
            if (a[0x70] == 0xFF) {
                D_800BF9D6 = 0xE;
                g_Area0SpawnedIndexedPickupMask = 0;
                a[0x5E] = 2;
                a[6] = 0;
                a[5] = 0;
            }
            break;
        }
        break;
    }
    f_RunActorScriptInterpreter(a);
    f_AdvanceActorAnimationAndStoreCompletion(a);
}

extern s8 g_SceneState_s8Array[];
extern u8 D_80133EBC[];
extern u8 D_80133ED4[];
/* Runs actor-table mode 0's post-handoff interactions. It can complete Use the Seesaw through the shared
 * resolver, then selects later scripts and dialogue parameters from Tiny Tomba/Mina Tomba and A Pig Tribe
 * Clown Statue event state. The NPC's player-facing identity remains unresolved. */
void f_UpdateCircusBridgeGearNpcPostHandoffDialogue(u8 *a) {
    u8 *e;
    s32 s = a[5];
    switch (s) {
    case 0:
        S16_AT(a, 0x2E) = 0x157C;
        S16_AT(a, 0x36) = 0x2EE0;
        if (!(g_PurifiedAreas & 0x80)) {
            S16_AT(a, 0x32) = -0xD0C;
        } else {
            S16_AT(a, 0x32) = -0xD2C;
        }
        S16_AT(a, 0x56) = 0x400;
        a[0x7B] = 0x17;
        f_SetActorAnimation(a, 0x17, 0);
        a[5]++;
        break;
    case 1:
        e = (u8 *)g_SceneState_s8Array;
        if (e[0xE] == 0) return;
        if (e[0xF] != 7) return;
        if (f_TestAndQueueActorForRender(a) == 0) return;
        if (a[0x2B] == 3) {
            f_BeginCircusInteractionForResolvedState(1);
            if (f_CompleteUseTheSeesawEventIfResolved() == 0) {
                f_LoadActorScript(a, D_8013F730);
                a[5] = 2;
            } else {
                f_LoadActorScript(a, D_800A3D18_u8Array);
                a[5] = 3;
            }
            a[6] = 0;
            a[0x70] = 2;
        }
        break;
    case 2:
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        if (a[0x70] == 0xFF) {
            a[5] = 1;
        }
        break;
    case 3:
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        if (a[0x70] == 0xFF) {
            switch (a[6]) {
            case 0: {
                u8 *g = (u8 *)&g_GameState;
                if ((s8)g[0xC7] <= 0) {
                    if (g[0x6C] != 0xFF) {
                        a[0x7A] = 2;
                    } else {
                        a[0x7A] = s;
                    }
                    f_LoadActorScript(a, D_80133EBC);
                } else {
                    a[0x7A] = 6;
                    f_LoadActorScript(a, D_80133ED4);
                }
                a[0x70] = 2;
                a[6]++;
                break;
            }
            case 1:
                a[5] = 1;
                break;
            }
        }
        break;
    }
    f_RunActorScriptInterpreter(a);
    f_AdvanceActorAnimationAndStoreCompletion(a);
}

/* Lifecycle wrapper for Circus NPC callback-table mode 0. Before Use the Seesaw it uses the pre-event
 * dialogue behavior; afterward it selects the bridge/gear handoff while progress is below 11 and post-handoff
 * dialogue at progress 11 or later. It also initializes script/model state and releases an unused model-part
 * slot for later modes. */
void f_UpdateCircusBridgeGearNpcActor(u8 *a)
{
    u8 *st;
    u8 *p;

    switch (a[4]) {
    case 0:
        f_InitializeActorScript(a, D_8014005C_u8Array, D_800A3D18_u8Array);
        st = (u8 *)&g_GameState;
        *(s16 *)(a + 0x58) = 0;
        *(s16 *)(a + 0x56) = 0;
        *(s16 *)(a + 0x54) = 0;
        if (st[0x68] == 0) {
            f_SetActorPartModel(*(u8 **)(a + ((a[9] - 1) << 2) + 0xC0), 0x21, 0);
            p = *(u8 **)(a + ((a[9] - 1) << 2) + 0xC0);
            *(s16 *)(p + 6) = 7;
            *(s16 *)(p + 0xA) = 0x40;
            *(s16 *)(p + 0xC) = 0xE10;
            *(s16 *)(p + 0) = 0;
            *(s16 *)(p + 2) = 0;
            *(s16 *)(p + 4) = 0;
            *(s16 *)(p + 8) = 0;
            *(s16 *)(p + 0x38) = 0x1000;
            *(s16 *)(p + 0x3A) = 0x1000;
            *(s16 *)(p + 0x3C) = 0x1000;
            a[0x5E] = 0;
        } else {
            g_FreeModelPartCount++;
            a[9]--;
            *--D_800E7E74 = *(s32 *)(a + (a[9] << 2) + 0xC0);
            a[8] = a[9];
            if (st[0x166] < 0xB) {
                a[0x5E] = 1;
            } else {
                a[0x5E] = 2;
            }
        }
        a[4]++;
        break;
    case 1:
        switch (a[0x5E]) {
        case 0:
            f_UpdateCircusBridgeGearNpcPreSeesawDialogue(a);
            break;
        case 1:
            f_RunCircusBridgeGearNpcStage12Handoff(a);
            break;
        case 2:
            f_UpdateCircusBridgeGearNpcPostHandoffDialogue(a);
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

s32 func_80120C30(u8 *p)
{
    switch (p[0x78]) {
    case 0:
        p[0x47] = p[0x72];
        p[0x78]++;
        break;
    case 1:
        return 1;
    }
    return 0;
}

s32 func_80120C7C(u8 *a)
{
    switch (a[0x78]) {
    case 0:
        f_SetActorAnimation(a, 0x2D, 4);
        a[0x78]++;
        break;
    case 1:
        if ((*(u8 **)(a + 0x38))[4] == 2) {
            D_800BF9D6 = 5;
            f_PlaySoundEffect(0x32, 0, 0);
            a[0x78]++;
        }
    case 2:
        if (a[0x79] == 1) {
            f_SetActorAnimation(a, a[0x7B], 4);
            return 1;
        }
        break;
    }
    return 0;
}

void func_80120EC8(void *arg0);
void func_80120F38(u8 *p);
void func_80120FA4(void *arg0);
void func_80120D64(u8 *a)
{
    u8 *g;

    switch (a[4]) {
    case 0:
        f_InitializeActorScript(a, D_8014005C_u8Array, D_800A3CD0);
        g = (u8 *)&g_GameState;
        if (*(u16 *)(g + 0x5E6) & 0x80) {
            *(s16 *)(a + 0x32) -= 0x19;
        }
        f_SetActorAnimation(a, 0x17, 0);
        a[0x5E] = g[0x9F];
        a[4]++;
        break;
    case 1:
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        f_RunActorScriptInterpreter(a);
        f_AdvanceActorAnimationAndStoreCompletion(a);
        switch (a[5]) {
        case 0:
            func_80120EC8(a);
            break;
        case 1:
            func_80120F38(a);
            break;
        case 2:
            func_80120FA4(a);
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

extern M2C_UNK D_80133EF8;
extern M2C_UNK D_80133FB8;
void func_80120EC8(void *arg0) {
    if (U8_AT(arg0, 0x2B) == 3) {
        if (f_CompleteUseTheSeesawEventIfResolved() == 0) {
            f_LoadActorScript(arg0, &D_80133FB8);
            S8_AT(arg0, 0x70) = 1;
            return;
        }
        f_LoadActorScript(arg0, &D_80133EF8);
        S8_AT(arg0, 0x70) = 1;
        S8_AT(arg0, 5) = 1;
    }
}

void func_80120F38(u8 *p)
{
    if (p[0x71] == 0xFF) {
        if (p[0x5E] == 0) {
            f_LoadActorScript(p, D_80133F20);
        } else {
            f_LoadActorScript(p, D_80133F90);
        }
        p[0x70] = 1;
        p[5] = 2;
    }
}

void func_80120FA4(void *arg0) {
    u8 temp_v0;

    if (U8_AT(arg0, 0x71) == 0xFF) {
        temp_v0 = U8_AT(arg0, 0x5E);
        if (temp_v0 == 0) {
            U8_AT(arg0, 0x5E) = (u8) (temp_v0 + 1);
        }
        S8_AT(arg0, 5) = 0;
    }
}

extern u8 D_800BF9D7;
extern u8 D_80134020[];
void func_80120FD4(u8 *a) {
    if (D_800BF9D7 >= 2) {
        a[0x5E] = 1;
        a[5] = 0;
        return;
    }
    switch (a[5]) {
    case 0:
        *(s16 *)(a + 0x56) = 0xC00;
        a[0x28] &= 0x7F;
        a[5]++;
    case 1:
        if (f_TestAndQueueActorForRender(a) == 0) return;
        if (a[0x2B] == 3) {
            f_BeginCircusInteractionForResolvedState(1);
            if (f_CompleteUseTheSeesawEventIfResolved() == 0) {
                f_LoadActorScript(a, D_8013F730);
                a[5] = 2;
            } else {
                f_LoadActorScript(a, D_800A3D18_u8Array);
                a[5] = 3;
            }
            a[6] = 0;
            a[0x70] = 2;
        }
        break;
    case 2:
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        if (a[0x70] == 0xFF && f_StepActorYawTowardAngle(a, 0xC00, 0x100) != 0) {
            a[5] = 1;
        }
        f_RunActorScriptInterpreter(a);
        break;
    case 3:
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        if (a[0x70] == 0xFF) {
            switch (a[6]) {
            case 0:
                a[0x7A] = 0;
                f_LoadActorScript(a, D_80134020);
                a[0x70] = 2;
                a[6]++;
                break;
            case 1:
                if (f_StepActorYawTowardAngle(a, 0xC00, 0x100) != 0) {
                    a[5] = 1;
                }
                break;
            }
        }
        f_RunActorScriptInterpreter(a);
        break;
    }
    f_AdvanceActorAnimationAndStoreCompletion(a);
}

extern u8 D_80134030[];
extern u8 D_801340D4[];
void func_801211B0(u8 *a)
{
    u8 *t;

    switch (a[5]) {
    case 0:
        *(s16 *)(a + 0x2E) = 0x718;
        *(s16 *)(a + 0x32) = -0xA80;
        *(s16 *)(a + 0x36) = 0x1868;
        *(s16 *)(a + 0x56) = 0x400;
        a[0x28] |= 0x80;
        a[5]++;
    case 1:
        if (g_SceneState[0xE] == 0 || g_SceneState[0xF] != 6 || f_TestAndQueueActorForRender(a) == 0) {
            return;
        }
        if (a[0x2B] == 3) {
            f_BeginCircusInteractionForResolvedState(1);
            if (f_CompleteUseTheSeesawEventIfResolved() == 0) {
                f_LoadActorScript(a, D_8013F730);
                a[5] = 2;
            } else {
                f_LoadActorScript(a, D_800A3CD0);
                a[5] = 3;
            }
            a[6] = 0;
            a[0x70] = 2;
        }
        break;
    case 2:
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF && f_StepActorYawTowardAngle(a, 0x400, 0x100) != 0) {
            a[5] = 1;
        }
        break;
    case 3:
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            switch (a[6]) {
            case 0:
                f_LoadActorScript(a, D_80134030);
                a[0x70] = 2;
                a[6]++;
                break;
            case 1:
                g_Tomba[5] = 0x21;
                g_Tomba[6] = 0;
                a[6]++;
                break;
            case 2:
                g_InteriorTransition = 6;
                D_800E7EEA = 0x2006;
                a[6]++;
                break;
            case 3:
                if (g_InteriorTransitionGate == 1) {
                    g_GameState.pad1[0x166] = 3;
                    g_GameState.pad1[0x168] = 1;
                    a[6] = 0;
                    a[5]++;
                }
                break;
            }
        }
        break;
    case 4:
        switch (a[6]) {
        case 0:
            t = g_Tomba;
            {
                s32 f = g_InteriorTransitionGate;
                t[1] = 1;
                if (f != 0) {
                    break;
                }
            }
            if (D_800BF9D9 == 0) {
                *(s16 *)(t + 0x6A) = 0;
                f_LoadActorScript(a, D_801340D4);
                a[0x70] = 2;
                a[6]++;
            }
            break;
        case 1:
            g_Tomba_active = 1;
            f_RunActorScriptInterpreter(a);
            if (a[0x70] == 0xFF) {
                a[0x5E] = 2;
                a[5] = 0;
            }
            break;
        }
        break;
    }
    f_AdvanceActorAnimationAndStoreCompletion(a);
}

typedef struct { s16 p0, x, p1, y, p2, z; } Pos_14ac;
extern u8 *D_800E7EB8;
s32 func_801214AC(u8 *a)
{
    u8 *o = g_CurrentScriptActor;
    Pos_14ac v;

    switch (a[0x78]) {
    case 0:
        *(s16 *)(a + 0x4A) += 0x180;
        *(s32 *)(o + 0x30) += *(s16 *)(a + 0x4A) << 8;
        if (*(s16 *)(o + 0x32) < -0x7D0) {
            return 0;
        }
        *(s32 *)(a + 0x14) = func_80117344(o, 0);
        *(s16 *)(a + 0x40) = 0;
        *(s16 *)(a + 0x4A) = -0x880;
        f_StartTombaScriptedAnimation(g_Tomba, 2, 4);
        f_SetActorAnimationIfChanged(o, 0xA, 4);
        a[0x78]++;
        break;
    case 1:
        if (++*(s16 *)(a + 0x40) < 0x3C) {
            return 0;
        }
        a[0x78]++;
        break;
    case 2:
        *(s32 *)(o + 0x30) += *(s16 *)(a + 0x4A) << 8;
        if (*(s16 *)(o + 0x32) < -0xB21) {
            *(s16 *)(o + 0x32) = -0xB22;
            f_StartTombaScriptedAnimation(g_Tomba, 0x80BE, 4);
            a[0x78]++;
        }
        break;
    case 3:
        if (*(u16 *)(D_800E7EB8 + 4) != 2) {
            return 0;
        }
        f_PlaySoundEffectWithPitchOffset(3, 0);
        v.x = 0x21AC;
        v.y = -0xAF0;
        v.z = 0x3912;
        f_SetScriptActorInteractionOffset(g_CurrentScriptActor, 1, &v);
        f_SetCurrentScriptActorMode(1);
        a[0x78]++;
        break;
    case 4:
        if (f_UpdateScriptedInteractionApproach(o, 2) != 0) {
            o[3] = 0;
            return 1;
        }
        break;
    }
    return 0;
}

extern u8 D_8013413C[];
extern u8 D_8013F780[];
void func_8012168C(u8 *a) {
    s32 s = a[5];
    switch (s) {
    case 0:
        S16_AT(a, 0x56) = 0x400;
        S16_AT(a, 0x2E) = 0x2244;
        S16_AT(a, 0x32) = -0xA80;
        S16_AT(a, 0x36) = 0x3802;
        a[0x28] &= 0x7F;
        a[5]++;
    case 1:
        if (f_TestAndQueueActorForRender(a) == 0) return;
        if (D_800BFA2C == 0xA) {
            f_LoadActorScript(a, D_8013413C);
            a[0x70] = 2;
            a[6] = 0;
            a[5] = 3;
            break;
        }
        if (a[0x2B] == 3) {
            f_BeginCircusInteractionForResolvedState(1);
            f_LoadActorScript(a, D_800A3D18_u8Array);
            a[0] = 3;
            a[0x70] = 2;
            a[6] = 0;
            a[5]++;
        }
        break;
    case 2:
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            switch (a[6]) {
            case 0:
                if (f_CompleteUseTheSeesawEventIfResolved() == 0) {
                    f_LoadActorScript(a, D_8013F780);
                } else {
                    a[0x7A] = 3;
                    f_LoadActorScript(a, D_80134020);
                }
                a[0x70] = 2;
                a[6]++;
                break;
            case 1:
                if (f_StepActorYawTowardAngle(a, 0x400, 0x100) != 0) {
                    a[0] = 9;
                    a[5] = 1;
                }
                break;
            }
        }
        break;
    case 3:
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            a[0x5E] = s;
            a[5] = 0;
            a[0x28] |= 0x80;
        }
        break;
    }
    f_AdvanceActorAnimationAndStoreCompletion(a);
}

extern u8 g_EventWitchsConcoction;
void func_801218B0(u8 *a) {
    u8 *g;
    switch (a[5]) {
    case 0:
        S16_AT(a, 0x2E) = 0x718;
        S16_AT(a, 0x36) = 0x1868;
        if (g_PurifiedAreas & 0x80) {
            S16_AT(a, 0x32) = -0xAA0;
        } else {
            S16_AT(a, 0x32) = -0xA80;
        }
        S16_AT(a, 0x56) = 0x400;
        a[0x28] |= 0x80;
        a[5]++;
    case 1:
        g = g_SceneState;
        if (g[0xE] == 0) return;
        if (g[0xF] != 6) return;
        if (f_TestAndQueueActorForRender(a) == 0) return;
        if (a[0x2B] == 3) {
            f_BeginCircusInteractionForResolvedState(1);
            f_LoadActorScript(a, D_800A3D18_u8Array);
            a[0] = 3;
            a[0x70] = 2;
            a[6] = 0;
            a[5]++;
        }
        break;
    case 2:
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            switch (a[6]) {
            case 0:
                if (f_CompleteUseTheSeesawEventIfResolved() == 0) {
                    f_LoadActorScript(a, D_8013F780);
                } else {
                    if (g_EventWitchsConcoction == 0xFF) {
                        a[0x7A] = 0xA;
                    } else {
                        a[0x7A] = 9;
                    }
                    f_LoadActorScript(a, D_80134020);
                }
                a[0x70] = 2;
                a[6]++;
                break;
            case 1:
                if (f_StepActorYawTowardAngle(a, 0x400, 0x100) != 0) {
                    a[0] = 9;
                    a[5] = 1;
                }
                break;
            }
        }
        break;
    }
    f_AdvanceActorAnimationAndStoreCompletion(a);
}

void func_80121AB4(u8 *a)
{
    switch (a[4]) {
    case 0:
        f_InitializeActorScript(a, D_8014005C_u8Array, D_800A3D18_u8Array);
        a[0x7B] = 0x17;
        f_SetActorAnimation(a, 0x17, 0);
        *(s16 *)(a + 0x58) = 0;
        *(s16 *)(a + 0x56) = 0;
        *(s16 *)(a + 0x54) = 0;
        switch (D_800BF9D7) {
        case 0:
        case 1:
            a[0x5E] = 0;
            break;
        case 3:
            a[0x5E] = 2;
            break;
        case 2:
        default:
            if (g_EventLiftTheLidOnTheWell != 0xFF) {
                a[0x5E] = 1;
            } else {
                a[0x5E] = 3;
            }
            break;
        }
        a[4]++;
        break;
    case 1:
        switch (a[0x5E]) {
        case 0:
            func_80120FD4(a);
            break;
        case 1:
            func_801211B0(a);
            break;
        case 2:
            func_8012168C(a);
            break;
        case 3:
            func_801218B0(a);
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

extern s32 D_1F80023C;
s32 func_80121C64(u8 *a)
{
    u8 *t = g_Tomba;

    switch (a[0x78]) {
    case 0:
        if (*(u16 *)(t + 0x17E) & 0x180) {
            return 1;
        }
        D_800BF81E = 0;
        t[4] = 4;
        t[5] = 0x21;
        t[6] = 0;
        t[7] = 0;
        D_1F80023C = *(s32 *)(t + 4);
        if (t[0x6F] == 0) {
            f_QueueItemMessage(0x10, 0);
        } else {
            func_8004EDDC(t[0x6F], 0x10);
        }
        t[0x6F] = 0x10;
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

s32 func_80121D58(u8 *a)
{
    HV v;
    u8 *g = g_CurrentScriptActor;

    switch (a[0x78]) {
    default:
        return 0;
    case 0:
        v.x = 0x2288;
        v.y = -0xB22;
        v.z = 0x39BC;
        f_SetScriptActorInteractionOffset(g, 1, &v);
        f_SetCurrentScriptActorMode(3);
        a[0x78]++;
        break;
    case 1:
        if (g[3] == 0) {
            f_SetCurrentScriptActorMode(1);
            *(s16 *)(a + 0x4A) = 0;
            return 1;
        }
        return 0;
    }
    return 0;
}

s32 func_80121E04(void *arg0) {
    S8_AT(VOIDP_AT(arg0, 0x14), 4) = 3;
    return 1;
}

s32 func_80121E18(void) {
    f_RemoveItemWithoutMessage(0x32, 1);
    return 1;
}

extern u8 D_80134364[];
extern u8 D_80134354[];
void func_80121E3C(u8 *a) {
    s32 st;
    switch (a[5]) {
    case 0:
        if (f_TestAndQueueActorForRender(a) == 0) {
            return;
        }
        if (a[0x2B] != 3) {
            goto end;
        }
        f_BeginCircusInteractionForResolvedState(1);
        if (f_CompleteUseTheSeesawEventIfResolved() == 0) {
            f_LoadActorScript(a, D_8013F730);
            a[5] = 1;
        } else {
            f_LoadActorScript(a, D_800A3D18_u8Array);
            a[5] = 2;
        }
        a[6] = 0;
        a[0x70] = 2;
        goto end;
    case 1:
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        if (a[0x70] == 0xFF) {
            if (f_StepActorYawTowardAngle(a, 0xC00, 0x100) != 0) {
                a[5] = 0;
            }
        }
        break;
    case 2:
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        if (a[0x70] == 0xFF) {
            st = a[6];
            switch (st) {
            case 0:
                if (g_EventUnmovingBlessedPriest != 0xFF) {
                    f_LoadActorScript(a, D_80134364);
                } else {
                    a[0x7A] = 0xD;
                    f_LoadActorScript(a, D_80134354);
                }
                a[0x70] = 2;
                a[6]++;
                break;
            case 1:
                if (f_StepActorYawTowardAngle(a, 0xC00, 0x100) != 0) {
                    a[5] = st;
                }
                break;
            }
        }
        break;
    default:
        goto end;
    }
    f_RunActorScriptInterpreter(a);
end:
    f_AdvanceActorAnimationAndStoreCompletion(a);
}

extern M2C_UNK D_800A3D18;
extern M2C_UNK D_8014005C;
void func_80121FF8(void *arg0) {
    u8 temp_v1;

    temp_v1 = U8_AT(arg0, 4);
    switch (temp_v1) {                              /* irregular */
    case 0:
        f_InitializeActorScript(arg0, &D_8014005C, &D_800A3D18);
        S8_AT(arg0, 0x7B) = 0x17;
        f_SetActorAnimation(arg0, 0x17, 0);
        S16_AT(arg0, 0x56) = 0xC00;
        S16_AT(arg0, 0x58) = 0;
        S16_AT(arg0, 0x54) = 0;
        if (g_PurifiedAreas & 0x80) {
            S16_AT(arg0, 0x32) = -0xAA0;
        }
        U8_AT(arg0, 4) = (u8) (U8_AT(arg0, 4) + 1);
        return;
    case 1:
        func_80121E3C(arg0);
        if (U8_AT(arg0, 1) != 0) {
            f_UpdateActorScaledOffsetModelTransforms(arg0);
        }
        S8_AT(arg0, 0x2B) = 0;
        return;
    case 3:
        f_DestroyActor(arg0);
        /* fallthrough */
    case 2:
        return;
    }
}

void func_801224E8(void *arg0);
void func_80122558(u8 *a);
void func_801222A4(u8 *a);
void func_801220F8(u8 *a)
{
    u8 *g;

    switch (a[4]) {
    case 0:
        f_InitializeActorScript(a, D_8014005C_u8Array, D_800A3CD0);
        g = (u8 *)&g_GameState;
        if (*(u16 *)(g + 0x5E6) & 0x80) {
            *(s16 *)(a + 0x32) -= 0x14;
        }
        f_SetActorAnimation(a, 0x17, 0);
        if (g[0xC9] & 0x20) {
            a[0x5E] = 2;
        } else if (g[0x2D8] != 0) {
            a[0x5E] = 1;
        } else {
            a[0x5E] = 0;
        }
        a[4]++;
        break;
    case 1:
        f_TestAndQueueActorForRender(a);
        f_RunActorScriptInterpreter(a);
        f_AdvanceActorAnimationAndStoreCompletion(a);
        switch (a[5]) {
        case 0:
            func_801224E8(a);
            break;
        case 1:
            func_80122558(a);
            break;
        case 2:
            func_801222A4(a);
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

void func_801222A4(u8 *a)
{
    u8 *p;
    u8 *q;
    u8 *r;

    if (a[0x71] == 0xFF) {
        if (a[0x5E] == 1) {
            a[0x5E]++;
            g_GameState.pad1[0xC8] |= 0x20;
        }
        a[5] = 0;
        return;
    }
    if (a[0x5E] != 1) {
        return;
    }
    switch (a[6]) {
    case 1:
        *(u8 **)(a + 0x14) = g_SpawnedPickup;
        a[6]++;
        break;
    case 3:
        q = *(u8 **)(a + 0x14);
        S16_AT(a, 0x48) = (0x1589 - S16_AT(q, 0x2E)) >> 5;
        S16_AT(a, 0x4A) = (-0xCC9 - S16_AT(q, 0x32)) >> 5;
        S16_AT(a, 0x4C) = (0x275B - S16_AT(q, 0x36)) >> 5;
        S16_AT(a, 0x50) = -0x10;
        S16_AT(a, 0x40) = 0x22;
        a[6]++;
    case 4:
        q = *(u8 **)(a + 0x14);
        S16_AT(q, 0x2E) += S16_AT(a, 0x48);
        S16_AT(q, 0x36) += S16_AT(a, 0x4C);
        S16_AT(q, 0x32) += S16_AT(a, 0x4A);
        S16_AT(a, 0x50)++;
        S16_AT(q, 0x32) += S16_AT(a, 0x50);
        if (--S16_AT(a, 0x40) <= 0) {
            a[6]++;
        }
        break;
    case 6:
        q = *(u8 **)(a + 0x14);
        f_SpawnTransientEffectAtFixedPosition(0x806, q + 0x2C, -0x14);
        a[6]++;
        break;
    case 7:
        r = func_80119418(a);
        *(u8 **)(a + 0x14) = r;
        if (r != NULL) {
            a[6]++;
        }
        break;
    case 9:
    case 11:
    case 13:
        p = *(u8 **)(a + 0x14);
        p[6]++;
        a[6]++;
        break;
    case 15:
        p = *(u8 **)(a + 0x14);
        p[5] = 2;
        p[6] = 0;
        a[6]++;
        break;
    case 17:
        p = *(u8 **)(a + 0x14);
        f_DespawnGrabbedItem(p);
        f_AddItemWithMessage(0x95, 1);
        p[4] = 2;
        a[6]++;
        break;
    case 2:
    case 5:
    case 8:
    case 10:
    case 12:
    case 14:
    case 16:
        break;
    }
}

extern M2C_UNK D_8013439C;
extern M2C_UNK D_80134664;
void func_801224E8(void *arg0) {
    if (U8_AT(arg0, 0x2B) == 3) {
        if (f_CompleteUseTheSeesawEventIfResolved() == 0) {
            f_LoadActorScript(arg0, &D_80134664);
            S8_AT(arg0, 0x70) = 1;
            return;
        }
        f_LoadActorScript(arg0, &D_8013439C);
        S8_AT(arg0, 0x70) = 1;
        S8_AT(arg0, 5) = 1;
    }
}

extern void *D_801346CC[];
void func_80122558(u8 *a)
{
    if (a[0x71] == 0xFF) {
        f_LoadActorScript(a, D_801346CC[a[0x5E]]);
        a[0x70] = 1;
        a[5] = 2;
    }
}

extern u8 D_800BFB48;
s32 func_801225B4(void)
{
    if (D_800BFB48 != 0) {
        return 2;
    }
    return 3;
}

s32 func_801225D4(void *arg0) {
    U8_AT(arg0, 6) = (u8) (U8_AT(arg0, 6) + 1);
    return 1;
}

extern u8 g_EventUseTheSeesaw;
void func_801225EC(u8 *a)
{
    s16 sp[4];
    u8 n;

    if (g_EventUseTheSeesaw != 0) {
        a[0] = 9;
        a[0x28] |= 0x80;
        f_SetActorAnimation(a, 0x17, 0);
        a[0x5E] = 1;
        a[6] = 0;
        a[5] = 0;
        return;
    }
    if (a[5] != 0 && f_TestAndQueueActorForRender(a) == 0) {
        return;
    }
    switch (a[5]) {
    case 0:
        *(s16 *)(a + 0x2E) = 0x2040;
        *(s16 *)(a + 0x32) = -0xB30;
        *(s16 *)(a + 0x36) = 0x1C69;
        a[0x28] &= 0x7F;
        *(u16 *)(a + 0x86) *= 2;
        *(s32 *)(a + 0x10) = (s32)func_8012C104(a, 1);
        a[0xB] &= 0x3F;
        a[5]++;
    case 1:
        f_SetActorAnimationIfChanged(a, 0x1D, 4);
        *(s16 *)(a + 0x60) = rand() & 0xFFF;
        a[5]++;
    case 2:
        if (f_StepActorYawTowardAngle(a, *(s16 *)(a + 0x60), 0x30) != 0) {
            if ((rand() & 3) == 0) {
                n = 1;
            } else {
                f_SetActorAnimationIfChanged(a, 0x1E, 4);
                *(s16 *)(a + 0x48) = rcos(*(s16 *)(a + 0x56)) >> 4;
                *(s16 *)(a + 0x4C) = -rsin(*(s16 *)(a + 0x56)) >> 4;
                *(s16 *)(a + 0x42) = *(s16 *)(a + 0x40) = (rand() & 0xF) + 0xA;
                if (rand() & 1) {
                    *(s16 *)(a + 0x44) = 0x600;
                } else {
                    *(s16 *)(a + 0x44) = -0x600;
                }
                n = a[5] + 1;
            }
            a[5] = n;
        }
        break;
    case 3:
        func_80041A1C(a, 1);
        if (--*(s16 *)(a + 0x40) == 0) {
            *(s16 *)(a + 0x44) = -*(s16 *)(a + 0x44);
            *(s16 *)(a + 0x40) = *(s16 *)(a + 0x42);
            a[5]++;
        }
        break;
    case 4:
        func_80041A1C(a, 1);
        if (--*(s16 *)(a + 0x40) == 0) {
            *(s16 *)(a + 0x44) = 0;
            a[5] = 1;
        }
        break;
    }
    {
        s16 x = *(s16 *)(a + 0x2E);
        sp[1] = -0xA00;
        sp[0] = x;
    }
    sp[2] = *(s16 *)(a + 0x36);
    func_8002AE0C(sp, *(s16 *)(a + 0x80), 1);
    f_AdvanceActorAnimationAndStoreCompletion(a);
}

extern u8 D_801346D8[];
void func_80122874(u8 *a) {
    u8 *e;
    switch (a[5]) {
    case 0:
        S16_AT(a, 0x56) = 0xC00;
        S16_AT(a, 0x2E) = 0xCAC;
        S16_AT(a, 0x36) = 0x14C6;
        if (g_PurifiedAreas & 0x80) {
            S16_AT(a, 0x32) = -0xAA0;
        } else {
            S16_AT(a, 0x32) = -0xA80;
        }
        a[5]++;
    case 1:
        e = g_SceneState;
        if (e[0xE] == 0) return;
        if (e[0xF] != 6) return;
        if (f_TestAndQueueActorForRender(a) == 0) return;
        if (a[0x2B] == 3) {
            f_BeginCircusInteractionForResolvedState(1);
            if (f_CompleteUseTheSeesawEventIfResolved() == 0) {
                f_LoadActorScript(a, D_8013F730);
                a[5] = 2;
            } else {
                f_LoadActorScript(a, D_800A3D18_u8Array);
                a[5] = 3;
            }
            a[6] = 0;
            a[0x70] = 2;
        }
        break;
    case 2:
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        switch (a[6]) {
        case 0:
            if (a[0x70] == 0xFF) {
                a[6] = 1;
            }
            break;
        case 1:
            if (f_StepActorYawTowardAngle(a, 0xC00, 0x100) != 0) {
                a[5] = 1;
            }
            break;
        }
        f_RunActorScriptInterpreter(a);
        break;
    case 3:
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        if (a[0x70] == 0xFF) {
            switch (a[6]) {
            case 0:
                switch (D_800BF9D7) {
                case 0:
                    a[0x7A] = 7;
                    break;
                case 1:
                case 2:
                case 3:
                case 4:
                    a[0x7A] = 8;
                    break;
                }
                f_LoadActorScript(a, D_801346D8);
                a[0x70] = 2;
                a[6]++;
                break;
            case 1:
                a[5] = 1;
                break;
            }
        }
        f_RunActorScriptInterpreter(a);
        break;
    }
    f_AdvanceActorAnimationAndStoreCompletion(a);
}

void func_80122ABC(u8 *a)
{
    s16 sp[4];
    u8 n;

    if (a[5] != 0 && f_TestAndQueueActorForRender() == 0) {
        return;
    }
    switch (a[5]) {
    case 0:
        *(s16 *)(a + 0x2E) = 0x2040;
        *(s16 *)(a + 0x32) = -0xB59;
        *(s16 *)(a + 0x36) = 0x1C69;
        a[0x28] &= 0x7F;
        *(u16 *)(a + 0x86) *= 2;
        *(s32 *)(a + 0x10) = (s32)func_8012C104(a, 3);
        a[0xB] &= 0x3F;
        a[5]++;
    case 1:
        f_SetActorAnimationIfChanged(a, 0x1D, 4);
        *(s16 *)(a + 0x60) = rand() & 0xFFF;
        a[5]++;
    case 2:
        if (f_StepActorYawTowardAngle(a, *(s16 *)(a + 0x60), 0x30) != 0) {
            if ((rand() & 3) == 0) {
                n = 1;
            } else {
                f_SetActorAnimationIfChanged(a, 0x1E, 4);
                *(s16 *)(a + 0x48) = rcos(*(s16 *)(a + 0x56)) >> 4;
                *(s16 *)(a + 0x4C) = -rsin(*(s16 *)(a + 0x56)) >> 4;
                *(s16 *)(a + 0x42) = *(s16 *)(a + 0x40) = (rand() & 0xF) + 0xA;
                if (rand() & 1) {
                    *(s16 *)(a + 0x44) = 0x600;
                } else {
                    *(s16 *)(a + 0x44) = -0x600;
                }
                n = a[5] + 1;
            }
            a[5] = n;
        }
        break;
    case 3:
        func_80041A1C(a, 1);
        if (--*(s16 *)(a + 0x40) == 0) {
            *(s16 *)(a + 0x44) = -*(s16 *)(a + 0x44);
            *(s16 *)(a + 0x40) = *(s16 *)(a + 0x42);
            a[5]++;
        }
        break;
    case 4:
        func_80041A1C(a, 1);
        if (--*(s16 *)(a + 0x40) == 0) {
            *(s16 *)(a + 0x44) = 0;
            a[5] = 1;
        }
        break;
    }
    {
        s16 x = *(s16 *)(a + 0x2E);
        sp[1] = -0xA00;
        sp[0] = x;
    }
    sp[2] = *(s16 *)(a + 0x36);
    func_8002AE0C(sp, *(s16 *)(a + 0x80), 1);
    f_AdvanceActorAnimationAndStoreCompletion(a);
}

void func_80122D04(u8 *a)
{
    u8 *g;

    switch (a[4]) {
    case 0:
        f_InitializeActorScript(a, D_8014005C_u8Array, D_800A3D18_u8Array);
        a[0x7B] = 0x17;
        f_SetActorAnimation(a, 0x17, 0);
        g = (u8 *)&g_GameState;
        *(s16 *)(a + 0x58) = 0;
        *(s16 *)(a + 0x56) = 0;
        *(s16 *)(a + 0x54) = 0;
        if (!(*(u16 *)(g + 0x5E6) & 0x80)) {
            if (g[0x68] == 0) {
                a[0] = 3;
                a[0x5E] = 0;
            } else {
                a[0x5E] = 1;
            }
        } else {
            a[0] = 3;
            a[0x5E] = 2;
        }
        a[4]++;
        break;
    case 1:
        switch (a[0x5E]) {
        case 0:
            func_801225EC(a);
            break;
        case 1:
            func_80122874(a);
            break;
        case 2:
            func_80122ABC(a);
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

extern u8 g_GameState_u8Array_3[];
u8 func_80122E90(void)
{
    u8 r = 0xFF;
    u8 n = 0;

    if (g_GameState_u8Array_3[0xB5] == 0xFF) {
        return 0xFF;
    }
    {
        if (!(g_GameState_u8Array_3[0x150] & 8) && g_GameState_u8Array_3[0x280] == 0) {
            n = 1;
            r = 3;
        }
        if (!(g_GameState_u8Array_3[0x150] & 2) && g_GameState_u8Array_3[0x281] == 0) {
            n++;
            r = 2;
        }
        if (!(g_GameState_u8Array_3[0x150] & 4) && g_GameState_u8Array_3[0x27F] == 0) {
            n++;
            r = 1;
        }
        if (!(g_GameState_u8Array_3[0x150] & 1) && g_GameState_u8Array_3[0x27E] == 0) {
            n++;
            r = 0;
        }
        if (n >= 2) {
            r |= 0x80;
        }
    }
    return r;
}

extern u8 D_801346F0[];
extern u8 D_801346F8[];
extern u8 D_80134700[];
extern u8 D_80134710[];
extern u8 D_80134720[];
extern u8 D_80134738[];
extern u8 D_80134750[];
void func_80122F88(u8 *a) {
    s32 one;
    s32 st;
    s32 r;
    st = a[5];
    one = 1;
    switch (st) {
    case 0:
        if (f_TestAndQueueActorForRender(a) == 0) {
            return;
        }
        if (a[0x2B] == 3) {
            f_BeginCircusInteractionForResolvedState(1);
            if (f_CompleteUseTheSeesawEventIfResolved() == 0) {
                f_LoadActorScript(a, D_8013F730);
                a[5] = one;
            } else {
                f_LoadActorScript(a, D_800A3D18_u8Array);
                a[5] = 2;
            }
            a[6] = 0;
            a[0x70] = 2;
        }
        break;
    case 1:
        a[1] = st;
        f_QueueClass2Or9ActorForRender(a);
        if (a[0x70] == 0xFF) {
            if (f_StepActorYawTowardAngle(a, 0x578, 0x100) != 0) {
                a[5] = 0;
            }
        }
        f_RunActorScriptInterpreter(a);
        break;
    case 2:
        a[1] = one;
        f_QueueClass2Or9ActorForRender(a);
        if (a[0x70] == 0xFF) {
            switch (a[6]) {
            case 0:
                a[0x7A] = 0;
                if (!(g_PurifiedAreas & 0x80)) {
                    f_LoadActorScript(a, D_801346F0);
                } else {
                    f_LoadActorScript(a, D_801346F8);
                }
                a[0x70] = 2;
                a[6]++;
                break;
            case 1:
                r = ((s32 (*)())func_80122E90)(a);
                if ((r & 0xFF) != 0xFF) {
                    a[0x7A] = D_80134750[(r & 3) * 2];
                    if (!(r & 0x80)) {
                        if (!(g_PurifiedAreas & 0x80)) {
                            f_LoadActorScript(a, D_801346F0);
                        } else {
                            f_LoadActorScript(a, D_801346F8);
                        }
                    } else {
                        if (!(g_PurifiedAreas & 0x80)) {
                            f_LoadActorScript(a, D_80134700);
                        } else {
                            f_LoadActorScript(a, D_80134710);
                        }
                    }
                    a[6] = 2;
                } else {
                    if (!(g_PurifiedAreas & 0x80)) {
                        f_LoadActorScript(a, D_80134720);
                    } else {
                        f_LoadActorScript(a, D_80134738);
                    }
                    a[6] = 3;
                }
                a[0x70] = 2;
                break;
            case 2:
                if (!(g_PurifiedAreas & 0x80)) {
                    f_LoadActorScript(a, D_80134720);
                } else {
                    f_LoadActorScript(a, D_80134738);
                }
                a[0x70] = 2;
                a[6] = 3;
                break;
            case 3:
                a[5] = 0;
                break;
            }
        }
        f_RunActorScriptInterpreter(a);
        break;
    }
    f_AdvanceActorAnimationAndStoreCompletion(a);
}

void func_80123294(void *arg0) {
    u8 temp_v1;

    temp_v1 = U8_AT(arg0, 4);
    switch (temp_v1) {                              /* irregular */
    case 0:
        f_InitializeActorScript(arg0, &D_8014005C, &D_800A3D18);
        if (!(g_PurifiedAreas & 0x80)) {
            U8_AT(arg0, 0x7B) = 0x17U;
        } else {
            U8_AT(arg0, 0x7B) = 1U;
            U16_AT(arg0, 0x32) = (u16) (U16_AT(arg0, 0x32) - 0x20);
        }
        f_SetActorAnimation(arg0, U8_AT(arg0, 0x7B), 0);
        S16_AT(arg0, 0x58) = 0;
        S16_AT(arg0, 0x54) = 0;
        S16_AT(arg0, 0x56) = 0x578;
        U8_AT(arg0, 4) = (u8) (U8_AT(arg0, 4) + 1);
        return;
    case 1:
        func_80122F88(arg0);
        if (U8_AT(arg0, 1) != 0) {
            f_UpdateActorScaledOffsetModelTransforms(arg0);
        }
        S8_AT(arg0, 0x2B) = 0;
        return;
    case 3:
        f_DestroyActor(arg0);
        /* fallthrough */
    case 2:
        return;
    }
}

extern u8 D_801347A8[];
extern u8 D_801347B8[];
extern u8 D_801347C0[];
extern s32 f_TestAndQueueActorForRender(u8 *);
void f_BeginCircusInteractionForResolvedState(u8 a0);
extern void f_LoadActorScript(u8 *, u8 *);
extern void f_QueueClass2Or9ActorForRender(u8 *);
extern s32 f_StepActorYawTowardAngle(u8 *, s32, s32);
extern void f_AdvanceActorAnimationAndStoreCompletion(u8 *);
/* Selects Circus Charles hint dialogue from Starving, Itchy, and Wormy Charles event states, then returns the
 * actor to idle. */
void f_UpdateCircusCharlesHintDialogue(u8 *a)
{
    u8 *g;
    s16 v;

    switch (a[5]) {
    case 0:
        S16_AT(a, 0x2E) = 0x1A9A;
        a[0xB] = (a[0xB] & 0xC0) | 0x80;
        if (g_PurifiedAreas & 0x80) {
            S16_AT(a, 0x32) = -0xAA0;
        } else {
            S16_AT(a, 0x32) = -0xA80;
        }
        S16_AT(a, 0x36) = 0x243A;
        S16_AT(a, 0x56) = 0;
        a[5]++;
    case 1:
        if (f_TestAndQueueActorForRender(a) == 0) {
            return;
        }
        if (a[0x2B] == 3) {
            f_BeginCircusInteractionForResolvedState(1);
            if (f_CompleteUseTheSeesawEventIfResolved() == 0) {
                f_LoadActorScript(a, D_8013F730);
                a[5] = 2;
            } else {
                f_LoadActorScript(a, D_800A3D18_u8Array);
                a[5] = 3;
            }
            a[6] = 0;
            a[0x70] = 2;
        }
        break;
    case 2:
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        if (a[0x70] == 0xFF && f_StepActorYawTowardAngle(a, 0, 0x100) != 0) {
            a[5] = 0;
        }
        f_RunActorScriptInterpreter(a);
        break;
    case 3:
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        if (a[0x70] == 0xFF) {
            switch (a[6]) {
            case 0:
                a[0x7A] = 1;
                a[6] = 1;
                f_LoadActorScript(a, D_801347B8);
                a[0x70] = 2;
                break;
            case 1:
                g = (u8 *)&g_GameState;
                a[0xBF] = 0;
                if (g[0x1C9] & 1) {
                    a[0x7A] = 8;
                } else if (g[0xAC] == 0) {
                    a[0x7A] = 2;
                } else if (g[0xAC] != 0xFF) {
                    a[0x7A] = 3;
                } else if (g[0xAD] == 0) {
                    a[0x7A] = 4;
                } else if (g[0xAD] != 0xFF) {
                    a[0x7A] = 5;
                } else if (g[0xAE] == 0) {
                    a[0x7A] = 6;
                } else if (g[0xAE] != 0xFF) {
                    a[0x7A] = 7;
                } else {
                    g[0x1C9] |= 1;
                    a[0xBF] = 1;
                }
                if (a[0xBF] == 0) {
                    f_LoadActorScript(a, D_801347A8);
                } else {
                    f_LoadActorScript(a, D_801347C0);
                }
                a[6] = 2;
                a[0x70] = 2;
                break;
            case 2:
                if (f_StepActorYawTowardAngle(a, 0, 0x100) != 0) {
                    a[5] = 1;
                }
                break;
            }
        }
        f_RunActorScriptInterpreter(a);
        break;
    }
    f_AdvanceActorAnimationAndStoreCompletion(a);
}

/* Lifecycle wrapper for the Circus NPC that gives Charles quest hints. */
void f_UpdateCircusCharlesHintGiverActor(void *arg0) {
    u8 temp_v1;

    temp_v1 = U8_AT(arg0, 4);
    switch (temp_v1) {                              /* irregular */
    case 0:
        f_InitializeActorScript(arg0, &D_8014005C, &D_800A3D18);
        S8_AT(arg0, 0x7B) = 0x17;
        f_SetActorAnimation(arg0, 0x17, 0);
        S16_AT(arg0, 0x58) = 0;
        S16_AT(arg0, 0x54) = 0;
        S16_AT(arg0, 0x56) = 0;
        U8_AT(arg0, 4) = (u8) (U8_AT(arg0, 4) + 1);
        return;
    case 1:
        f_UpdateCircusCharlesHintDialogue(arg0);
        if (U8_AT(arg0, 1) != 0) {
            f_UpdateActorScaledOffsetModelTransforms(arg0);
        }
        S8_AT(arg0, 0x2B) = 0;
        return;
    case 3:
        f_DestroyActor(arg0);
        /* fallthrough */
    case 2:
        return;
    }
}

extern u8 g_EventLetsSeeTheClownCircus;
extern u8 D_800BFA2E;
extern u8 D_80134838[];
extern u8 D_80134808[];
/* Handles the clown's pre-show interaction and transition into the performance state. */
void f_UpdateCircusClownIntroduction(u8 *a) {
    switch (a[5]) {
    case 0:
        S16_AT(a, 0x56) = 0;
        a[0x7B] = 0x17;
        f_SetActorAnimation(a, 0x17, 0);
        f_SnapCircusActorToGround(a);
        a[5]++;
    case 1:
        if (g_EventLetsSeeTheClownCircus != 0) {
            f_LoadActorScript(a, D_80134838);
            a[0x70] = 2;
            a[6] = 0;
            a[5] = 3;
            break;
        }
        if (f_UpdateCircusNpcIdleAndCanInteract(a) == 0) break;
        if (a[0x2B] == 3) {
            a[0] = 3;
            f_BeginCircusInteractionForResolvedState(3);
            f_LoadActorScript(a, D_800A3D18_u8Array);
            a[0x70] = 2;
            a[6] = 0;
            a[5] = 2;
        }
        break;
    case 2:
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        f_AdvanceActorAnimationAndStoreCompletion(a);
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            switch (a[6]) {
            case 0:
                if (f_CompleteUseTheSeesawEventIfResolved() == 0) {
                    f_LoadActorScript(a, D_8013F780);
                } else {
                    a[0x7A] = 0;
                    f_LoadActorScript(a, D_80134808);
                }
                a[0x70] = 2;
                a[6]++;
                break;
            case 1:
                if (f_StepActorYawTowardAngle(a, 0, 0x100) != 0) {
                    a[0] = 9;
                    a[5] = 1;
                }
                break;
            }
        }
        break;
    case 3:
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        f_AdvanceActorAnimationAndStoreCompletion(a);
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            D_800BFA2E = 1;
            a[6] = 0;
            a[5] = 0;
            a[0x5E] = 1;
        }
        break;
    }
}

typedef struct {
    s16 a;
    s16 b;
    s16 c;
    s16 d;
} ClownSV;
extern u8 g_EventLetsHelpTheClown;
extern u8 D_800BF9EB;
extern u8 D_80134884[];
extern u8 D_8013490C[];
extern u8 D_80134924[];
extern u8 D_80134944[];
extern u8 D_8013499C[];
extern u8 D_801349B4[];
extern u8 D_80134A8C[];
extern u8 D_80134A94[];
static inline void ClownBox(u8 *p, s32 a1)
{
    ClownSV v;

    if ((u16)(U16_AT(p, 0x36) - 0x2560) < 0x87F) {
        if (a1) {
            v.a = S16_AT(p, 0x2E);
        } else {
            v.a = 0x25B2;
        }
        v.b = -0xA00;
        v.c = S16_AT(p, 0x36);
        func_8002AE0C(&v, 0x60, 1);
    }
}
static inline s32 ClownNear(void)
{
    u8 *t = g_Tomba;
    s16 d, e;

    if (t[5] != 2) {
        return 0;
    }
    d = U16_AT(t, 0x2E) - 0x231C;
    if ((u16)(U16_AT(t, 0x80) + d) > S16_AT(t, 0x82) + 0x708) {
        return 0;
    }
    e = U16_AT(t, 0x36) - 0x22FB;
    return S16_AT(t, 0x82) + 0xD48 >= (u16)(U16_AT(t, 0x80) + e);
}
static inline void ClownArc(u8 *a)
{
    u8 *g = D_800BF864_u8Ptr;
    u8 *q;

    func_80041A1C(a, 1);
    q = g + 0x60;
    if ((u16)(U16_AT(a, 0x36) - 0x24A0) < 0x9FF) {
        S16_AT(a, 0x32) = ((rsin(((S16_AT(a, 0x36) - 0x24A0) << 11) / 0x9FE) << 7) >> 12) - 0xD0C;
        S16_AT(g, 0x60) = 1;
        U16_AT(q, 2) = U16_AT(a, 0x36);
        U16_AT(q, 4) = U16_AT(a, 0x32) + 0x8C;
    } else {
        S16_AT(g, 0x60) = 0;
    }
}
static inline void ClownArcG(u8 *a, u8 *g)
{
    u8 *q;

    func_80041A1C(a, 1);
    q = g + 0x60;
    if ((u16)(U16_AT(a, 0x36) - 0x24A0) < 0x9FF) {
        S16_AT(a, 0x32) = ((rsin(((S16_AT(a, 0x36) - 0x24A0) << 11) / 0x9FE) << 7) >> 12) - 0xD0C;
        S16_AT(g, 0x60) = 1;
        U16_AT(q, 2) = U16_AT(a, 0x36);
        U16_AT(q, 4) = U16_AT(a, 0x32) + 0x8C;
    } else {
        S16_AT(g, 0x60) = 0;
    }
}
static inline s32 ClownChance(u8 *tbl)
{
    return tbl[rand() & 7];
}
/* Large state machine for the clown performance/help sequence, including scripted dialogue, movement along
 * the circus arc, camera control, falls, rebounds, and presentation actors. */
void f_UpdateCircusClownPerformanceAndHelpSequence(u8 *a) {
    u8 *g;
    u8 *q;
    u8 *p;
    s32 n;

    switch (a[5]) {
    case 0:
        a[0] = 9;
        S16_AT(a, 0x56) = 0xC00;
        a[0x47] = 0;
        a[0x7B] = 0x17;
        f_SetActorAnimation(a, 0x31, 0);
        if (g_EventLetsHelpTheClown == 1) {
            S32_AT(a, 0x14) = (s32)func_8012C770(a, 0);
        }
        f_SnapCircusActorToGround(a);
        a[6] = 0;
        a[5] = 1;
    case 1:
        f_TestAndQueueActorForRender(a);
        if (a[0x2B] == 3) {
            a[0] = 3;
            f_BeginCircusInteractionForResolvedState(3);
            f_LoadActorScript(a, D_800A3CD0);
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
                if (f_CompleteUseTheSeesawEventIfResolved() == 0) {
                    a[0] = 3;
                    f_LoadActorScript(a, D_8013F730);
                    a[6] = 1;
                } else {
                    if (g_EventLetsHelpTheClown == 0) {
                        f_LoadActorScript(a, D_80134884);
                    } else {
                        if (a[0x47] == 0) {
                            a[0x7A] = 0xB;
                        } else {
                            a[0x7A] = 0xA;
                            a[0x47] = 0;
                        }
                        f_LoadActorScript(a, D_8013490C);
                    }
                    a[6] = 2;
                }
                a[0x70] = 2;
                break;
            case 1:
                if (f_StepActorYawTowardAngle(a, 0xC00, 0x100)) {
                    a[0] = 9;
                    a[5] = 1;
                }
                break;
            case 2:
                a[6] = 0;
                a[5] = 3;
                break;
            }
        }
        break;
    case 3:
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        switch (a[6]) {
        case 0:
            a[0] = 2;
            a[0x5F] = 0;
            f_LoadActorScript(a, D_80134924);
            a[0x70] = 2;
            a[6]++;
        case 1:
            f_RunActorScriptInterpreter(a);
            if (a[0x70] == 0xFF) {
                a[0] = 9;
                a[0xBF] = 1;
                S16_AT(a, 0x4A) = -0x3800;
                S16_AT(a, 0x50) = 0x280;
                a[0xB] &= 0x3F;
                a[6]++;
            }
            break;
        case 2:
            S16_AT(a, 0x4A) += S16_AT(a, 0x50);
            if (S16_AT(a, 0x4A) >= -0x1DFF) {
                S16_AT(a, 0x4A) = -0x1E00;
            }
            S32_AT(a, 0x30) += S16_AT(a, 0x4A) << 8;
            if (S16_AT(a, 0x32) < -0xDAC) {
                f_SetActorModelResources(a, -1, 0);
                f_SetActorAnimation(a, 0x19, 0);
                a[6]++;
            }
            break;
        case 3:
            S16_AT(a, 0x4A) += S16_AT(a, 0x50);
            S32_AT(a, 0x30) += S16_AT(a, 0x4A) << 8;
            S16_AT(a, 0x2E) += 0x18;
            if (S16_AT(a, 0x2E) >= 0x26CA) {
                S16_AT(a, 0x2E) = 0x26CA;
            }
            if (S16_AT(a, 0x32) >= -0xCF8) {
                a[0xB] = (a[0xB] & 0xC0) | 0x80;
                f_SetActorModelResources(a, 0xE, D_8014005C_u8Array);
                f_SetActorAnimation(a, 0x17, 0);
                S16_AT(a, 0x32) = -0xCF8;
                S16_AT(a, 0x2E) = 0x26CA;
                if (g_EventLetsHelpTheClown != 0) {
                    a[6]++;
                } else {
                    f_LoadActorScript(a, D_80134944);
                    a[0x70] = 2;
                    a[6] = 5;
                }
            }
            break;
        case 4:
            if (f_StepActorYawTowardAngle(a, 0, 0x100)) {
                f_RestorePreviousCameraMode();
                f_EndScriptedInteractionAudio();
                a[6] = 0;
                a[5] = 4;
            }
            break;
        case 5:
            f_RunActorScriptInterpreter(a);
            if (a[0x70] == 0xFF) {
                f_RestorePreviousCameraMode();
                f_EndScriptedInteractionAudio();
                a[6] = 0;
                a[5] = 4;
            }
            break;
        }
        break;
    case 4:
        f_TestAndQueueActorForRender(a);
        if ((u16)(U16_AT(a, 0x36) - 0x2560) < 0x87F && ClownNear()) {
            ClownBox(a, 0);
            a[5] = 5;
            a[6] = 0;
            S16_AT(a, 0x60) = 0;
            g = D_800BF864_u8Ptr;
            S16_AT(g, 0x60) = 1;
            break;
        }
        switch (a[6]) {
        case 0:
            a[0] = 1;
            a[0xC] = 2;
            if (S16_AT(a, 0x36) >= 0x2DDF) {
                S16_AT(a, 0x44) = -0xF00;
            } else {
                S16_AT(a, 0x44) = 0xF00;
            }
            S16_AT(a, 0x48) = 0;
            S16_AT(a, 0x4A) = 0;
            S16_AT(a, 0x4C) = 0x100;
            a[0xBF] = 0;
            f_SetActorAnimationIfChanged(a, 0x1D, 4);
            a[6]++;
        case 1:
            ClownArc(a);
            if (S16_AT(a, 0x44) >= 0) {
                ClownBox(a, 0);
                if (S16_AT(a, 0x36) >= 0x2DDE) {
                    S16_AT(a, 0x36) = 0x2DDE;
                    a[6]++;
                }
            } else {
                if (S16_AT(a, 0x36) < 0x2DDF) {
                    S16_AT(a, 0x36) = 0x2DDE;
                    a[0xB] &= 0x3F;
                    a[6]++;
                }
            }
            break;
        case 2:
            ClownBox(a, 0);
            g = D_800BF864_u8Ptr;
            S16_AT(g, 0x64) = U16_AT(a, 0x32) + 0x8C;
            S16_AT(g, 0x60) = 1;
            break;
        }
        break;
    case 5:
        ClownBox(a, 0);
        f_TestAndQueueActorForRender(a);
        if (S16_AT(a, 0x36) >= 0x2D16) {
            S16_AT(a, 0x44) = -0xF00;
            a[5] = 6;
        } else if (S16_AT(a, 0x36) < 0x2629) {
            S16_AT(a, 0x44) = 0xF00;
            a[5] = 6;
        } else {
            if (ClownChance(D_80134A8C) == 0 || S16_AT(a, 0x60) > 0) {
                if (ClownChance(D_80134A94) == 0) {
                    S16_AT(a, 0x44) = -0xF00;
                } else {
                    S16_AT(a, 0x44) = 0xF00;
                }
                n = 6;
                a[5] = n;
            } else {
                a[5] = 7;
            }
        }
        a[6] = 0;
        if (a[5] == 7) {
            S16_AT(a, 0x60)++;
        } else {
            S16_AT(a, 0x60) = 0;
        }
        g = D_800BF864_u8Ptr;
        S16_AT(g, 0x60) = 1;
        break;
    case 6:
        ClownBox(a, 0);
        f_TestAndQueueActorForRender(a);
        if (!ClownNear()) {
            a[5] = 4;
            a[6] = 0;
            g = D_800BF864_u8Ptr;
            S16_AT(g, 0x60) = 1;
            break;
        }
        if (a[6] == 0) {
            S16_AT(a, 0x40) = (rand() & 0x200) / 15 + 0x14;
            f_SetActorAnimationIfChanged(a, 0x1D, 4);
            a[6]++;
        }
        ClownArc(a);
        if ((u16)(U16_AT(a, 0x36) - 0x2561) >= 0x87D) {
            if (S16_AT(a, 0x36) < 0x2561) {
                S16_AT(a, 0x36) = 0x2560;
            } else {
                S16_AT(a, 0x36) = 0x2DDE;
            }
            a[5] = 5;
        } else {
            S16_AT(a, 0x40)--;
            if (S16_AT(a, 0x40) <= 0) {
                a[6] = 0;
                a[5] = 5;
            }
        }
        break;
    case 7:
        ClownBox(a, 0);
        f_TestAndQueueActorForRender(a);
        if (!ClownNear()) {
            a[5] = 4;
            a[6] = 0;
            g = D_800BF864_u8Ptr;
            S16_AT(g, 0x60) = 1;
            break;
        }
        switch (a[6]) {
        case 0:
            S16_AT(a, 0x40) = (rand() & 0xF) + 0x1E;
            S16_AT(a, 0x4E) = 0;
            S16_AT(a, 0x60) = U16_AT(a, 0x32);
            S16_AT(a, 0x62) = 0x3000 / S16_AT(a, 0x40);
            f_SetActorAnimationIfChanged(a, 0x1E, 4);
            a[6]++;
            break;
        case 1:
            S16_AT(a, 0x4E) += S16_AT(a, 0x62);
            S16_AT(a, 0x32) = U16_AT(a, 0x60) + (rsin(S16_AT(a, 0x4E)) >> 6);
            break;
        }
        S16_AT(a, 0x40)--;
        if (S16_AT(a, 0x40) <= 0) {
            S16_AT(a, 0x32) = U16_AT(a, 0x60);
            if (ClownChance(D_80134A94) == 0) {
                n = 5;
            } else {
                f_PlaySoundEffect(0x87, 0, 0);
                n = 8;
            }
            a[5] = n;
            a[6] = 0;
        }
        g = D_800BF864_u8Ptr;
        S16_AT(g, 0x64) = U16_AT(a, 0x32) + 0x8C;
        S16_AT(g, 0x60) = 1;
        break;
    case 8:
        ClownBox(a, 0);
        f_TestAndQueueActorForRender(a);
        if (a[0x5F] != 0) {
            f_PlaySoundEffect(0x89, 0, 0);
            a[0] = 2;
            a[0xBF] = 0;
            a[0xC] = 9;
            a[6] = 0;
            a[5] = 9;
            S32_AT(a, 0x10) = f_SpawnScriptedPresentationActor(5, 0xC, 3);
            break;
        }
        switch (a[6]) {
        case 0:
            S16_AT(a, 0x4A) = -0x1800;
            a[0xBF] = 1;
            S16_AT(a, 0x50) = 0x280;
            f_SetActorAnimationIfChanged(a, 0x1F, 4);
            a[6]++;
            break;
        case 1:
            if (S16_AT(a, 0x4A) > 0) {
                a[0xBF] = 2;
                a[6]++;
            }
        case 2:
            S16_AT(a, 0x2E) -= 0x10;
            if (S16_AT(a, 0x2E) < 0x25B2) {
                S16_AT(a, 0x2E) = 0x25B2;
            }
            S16_AT(a, 0x4A) += S16_AT(a, 0x50);
            if (S16_AT(a, 0x4A) >= 0x2001) {
                S16_AT(a, 0x4A) = 0x2000;
            }
            S32_AT(a, 0x30) += S16_AT(a, 0x4A) << 8;
            if (S16_AT(a, 0x32) >= -0xA90) {
                f_PlaySoundEffect(0x88, 0, 0);
                S16_AT(a, 0x32) = -0xA90;
                S16_AT(a, 0x2E) = 0x25B2;
                a[0] = 9;
                a[0xC] = 9;
                S16_AT(a, 0x4A) = -0x1C00;
                a[0xBF] = 0;
                a[0x47] = 1;
                a[6] = 0;
                a[5] = 1;
                a[0xB] = (a[0xB] & 0xC0) | 0x80;
            }
            break;
        }
        break;
    case 9:
        ClownBox(a, 1);
        f_TestAndQueueActorForRender(a);
        p = *(u8 **)(a + 0x10);
        if (p != 0) {
            if (p[4] == 2) {
                p[4] = 3;
                S32_AT(a, 0x10) = 0;
            }
        }
        g = D_800BF864_u8Ptr;
        q = g + 0x60;
        switch (a[6]) {
        case 0:
            f_SetCameraMode(8);
            f_SetCameraFocusPosition(a + 0x2C);
            a[0xBF] = 1;
            S16_AT(a, 0x4A) = -0x3800;
            S16_AT(a, 0x50) = 0x1C0;
            a[6]++;
            break;
        case 1:
            if (S16_AT(a, 0x4A) >= 0) {
                f_SetActorModelResources(a, -1, 0);
                f_SetActorAnimation(a, 0x61, 0);
                a[0xBF] = 2;
                a[6]++;
            }
        case 2:
            S16_AT(a, 0x58) += 0x18;
            if (S16_AT(a, 0x58) >= 0x400) {
                S16_AT(a, 0x58) = 0x400;
            }
            S16_AT(a, 0x4A) += S16_AT(a, 0x50);
            if (S16_AT(a, 0x4A) >= 0x2001) {
                S16_AT(a, 0x4A) = 0x2000;
            }
            S32_AT(a, 0x30) += S16_AT(a, 0x4A) << 8;
            if (a[0xBF] == 2 && S16_AT(a, 0x32) >= -0xC7F) {
                f_PlaySoundEffect(0xF, 0, 0);
                S16_AT(a, 0x32) = -0xC80;
                S16_AT(a, 0x58) = 0x400;
                S16_AT(a, 0x60) = 0x26A0 - U16_AT(a, 0x2E);
                U16_AT(q, 2) = U16_AT(a, 0x36);
                a[6]++;
            }
            f_SetCameraFocusPosition(a + 0x2C);
            break;
        case 3:
            S16_AT(a, 0x58) -= 0x80;
            if (S16_AT(a, 0x58) < -0x27FF) {
                S16_AT(a, 0x4A) = -0x3800;
                S16_AT(a, 0x50) = 0x280;
                S16_AT(a, 0x58) = 0x800;
                a[6]++;
            } else if ((*(u16 *)0x1F80017C & 0x1F) == 0) {
                f_PlaySoundEffect(6, -2, -0x14);
            }
            S16_AT(q, 4) = (rcos(S16_AT(a, 0x58)) >> 6) - 0xC80;
            S16_AT(q, 0) = 1;
            S16_AT(a, 0x2E) = 0x26A0 - ((rsin(S16_AT(a, 0x58)) * S16_AT(a, 0x60)) >> 12);
            S16_AT(a, 0x32) = U16_AT(q, 4) + ((rcos(S16_AT(a, 0x58)) * S16_AT(a, 0x60)) >> 12);
            break;
        case 4:
            S16_AT(a, 0x58) -= 0x118;
            if (S16_AT(a, 0x58) < -0x2FFF) {
                S16_AT(a, 0x58) = 0x800;
                a[6]++;
            } else if ((*(u16 *)0x1F80017C & 7) == 0) {
                f_PlaySoundEffect(6, -2, -0x14);
            }
        case 5:
            S16_AT(a, 0x4A) += S16_AT(a, 0x50);
            if (S16_AT(a, 0x4A) >= 0x2001) {
                S16_AT(a, 0x4A) = 0x2000;
            }
            S32_AT(a, 0x30) += S16_AT(a, 0x4A) << 8;
            if (S16_AT(a, 0x4A) >= 0 && S16_AT(a, 0x32) >= -0xD0C) {
                f_PlaySoundEffect(0xF, 0, 0);
                S16_AT(a, 0x60) = 0;
                S16_AT(a, 0x32) = -0xD0C;
                S16_AT(a, 0x62) = ((rsin(((S16_AT(a, 0x36) - 0x24A0) << 11) / 0x9FE) << 7) >> 12) - 0xD0C;
                S32_AT(a, 0x3C) = g_FileTableEntry14;
                S32_AT(a, 0x7C) = (s32)D_8014005C_u8Array;
                S16_AT(a, 0x58) = 0;
                f_SetActorAnimation(a, 0x20, 0);
                a[6] = 6;
            }
            f_SetCameraFocusPosition(a + 0x2C);
            break;
        case 6:
            S16_AT(a, 0x60) += 0x100;
            if (S16_AT(a, 0x60) >= 0x3000) {
                S16_AT(a, 0x60) = 0;
                a[6]++;
            }
            S16_AT(a, 0x32) = U16_AT(a, 0x62) + (rsin(S16_AT(a, 0x60)) >> 6);
            S16_AT(q, 4) = S16_AT(a, 0x32) + 0x8C;
            S16_AT(q, 0) = 1;
            break;
        case 7:
            S16_AT(q, 0) = 1;
            if (S32_AT(a, 0x10) == 0) {
                f_PlaySoundEffect(0x8A, 0, 0x3C);
                f_PlaySoundEffect(0x8A, 0, 0x3C);
                f_LoadActorScript(a, D_8013499C);
                a[0x70] = 2;
                a[6] = 0;
                a[5] = 10;
            }
            break;
        }
        break;
    case 10:
        f_TestAndQueueActorForRender(a);
        {
            u8 *gs = g_SceneState;
            s32 st;

            g = *(u8 **)(gs + 0x5C);
            st = a[6];
            switch (st) {
            case 0:
                ClownBox(a, 0);
                S16_AT(g, 0x60) = 1;
                f_RunActorScriptInterpreter(a);
                if (a[0x70] == 0xFF) {
                    D_800BF9EB = 0;
                    f_LoadActorScript(a, D_801349B4);
                    a[0x70] = 2;
                    S16_AT(a, 0x44) = 0xF00;
                    S16_AT(a, 0x48) = 0;
                    S16_AT(a, 0x4A) = 0;
                    S16_AT(a, 0x4C) = 0x100;
                    f_SetActorAnimationIfChanged(a, 0x1D, 4);
                    a[6]++;
                }
                break;
            case 1:
                ClownBox(a, 0);
                f_RunActorScriptInterpreter(a);
                ClownArcG(a, *(u8 **)(gs + 0x5C));
                if (S16_AT(a, 0x36) >= 0x2F9F) {
                    a[0xB] = (a[0xB] & 0xC0) | 0x80;
                    D_800BF9EB = 1;
                    a[6]++;
                }
                break;
            case 2:
                f_RunActorScriptInterpreter(a);
                if (a[0x70] == 0xFF) {
                    D_800BFA2E = 2;
                    a[0x5E] = 2;
                    a[6] = 0;
                    a[5] = 0;
                }
                break;
            }
        }
        break;
    }
    a[0x5F] = 0;
    f_AdvanceActorAnimationAndStoreCompletion(a);
}

extern u8 D_80134ACC[];
/* Handles clown mode 2 after the performance. It checks PigSuitKidProgress and the Use the Seesaw resolution,
 * runs the matching scripts, advances MysteryProgress where applicable, and commits ClownStuff mode 3 after
 * the final response. */
void f_UpdateCircusClownPostShowResponse(u8 *a) {
    s32 s = a[5];
    switch (s) {
    case 0:
        a[0] = 9;
        a[0x7B] = 0x17;
        f_SetActorAnimation(a, 0x17, 0);
        S16_AT(a, 0x2E) = 0x16A8;
        S16_AT(a, 0x32) = -0xCDE;
        S16_AT(a, 0x36) = 0x1EAA;
        S16_AT(a, 0x56) = 0x800;
        f_SnapCircusActorToGround(a);
        a[6] = 0;
        a[5]++;
    case 1: {
        u8 *g;
        f_TestAndQueueActorForRender(a);
        g = (u8 *)&g_GameState;
        if (g[0x168] == 0xA) {
            f_LoadActorScript(a, D_800A3CD0);
            g[0x17B]++;
            a[0x70] = 2;
            a[6] = 1;
            a[5]++;
        } else if (a[0x2B] == 3) {
            f_BeginCircusInteractionForResolvedState(3);
            if (f_CompleteUseTheSeesawEventIfResolved() == 0) {
                a[0] = 3;
                f_LoadActorScript(a, D_8013F730);
                a[6] = 0;
            } else {
                f_LoadActorScript(a, D_800A3CD0);
                g[0x17B] = 0;
                g[0x168] = 0xA;
                a[6] = 1;
            }
            a[0x70] = 2;
            a[5]++;
        }
        break;
    }
    case 2:
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            switch (a[6]) {
            case 0:
                if (f_StepActorYawTowardAngle(a, 0x800, 0x100) != 0) {
                    a[0] = 9;
                    a[5] = 1;
                }
                break;
            case 1:
                f_LoadActorScript(a, D_80134ACC);
                a[0x70] = s;
                a[6] = s;
                break;
            case 2:
                D_800BFA2E = 3;
                a[0x5E] = 3;
                a[6] = 0;
                a[5] = 0;
                break;
            }
        }
        break;
    }
    f_AdvanceActorAnimationAndStoreCompletion(a);
}

extern u8 D_80134CBC[];
extern u8 D_801347D8[];
/* Handles clown mode 3. It responds to interaction in interior 6, chooses follow-up dialogue from Use the
 * Seesaw and Clown Statue state, and advances to ClownStuff mode 4 after the Paon cutscene response finishes. */
void f_UpdateCircusClownInteriorSixDialogue(u8 *a) {
    u8 *e;
    switch (a[5]) {
    case 0:
        a[0] = 9;
        a[0x7B] = 0x17;
        a[0x28] |= 0x80;
        f_SetActorAnimation(a, 0x17, 0);
        S16_AT(a, 0x2E) = 0x8A8;
        S16_AT(a, 0x32) = -0xA88;
        S16_AT(a, 0x36) = 0x1480;
        S16_AT(a, 0x56) = 0x800;
        a[6] = 0;
        a[5]++;
    case 1:
        if (D_800BFA2C != 0) {
            u8 *b;
            f_LoadActorScript(a, D_80134CBC);
            b = a;
            b[0x70] = 2;
            b[6] = 0;
            b[5] = 3;
            f_TestAndQueueActorForRender(b);
            return;
        }
        e = (u8 *)g_SceneState_s8Array;
        if (e[0xE] == 0) return;
        if (e[0xF] != 6) return;
        f_TestAndQueueActorForRender(a);
        if (a[0x2B] == 3) {
            f_BeginCircusInteractionForResolvedState(1);
            f_LoadActorScript(a, D_800A3D18_u8Array);
            a[0] = 3;
            a[0x70] = 2;
            a[6] = 0;
            a[5]++;
        }
        break;
    case 2:
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            switch (a[6]) {
            case 0:
                if (f_CompleteUseTheSeesawEventIfResolved() == 0) {
                    f_LoadActorScript(a, D_8013F780);
                } else {
                    if (g_EventAPigTribeClownStatue != 0) {
                        a[0x7A] = 0x1A;
                    } else {
                        a[0x7A] = 0x18;
                    }
                    f_LoadActorScript(a, D_801347D8);
                }
                a[0x70] = 2;
                a[6]++;
                break;
            case 1:
                if (f_StepActorYawTowardAngle(a, 0x800, 0x100) != 0) {
                    a[0] = 9;
                    a[5] = 1;
                }
                break;
            }
        }
        break;
    case 3:
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            D_800BFA2E = 4;
            a[0x5E] = 4;
            a[5] = 0;
        }
        break;
    }
    f_AdvanceActorAnimationAndStoreCompletion(a);
}

extern u8 D_80134820[];
/* Handles clown mode 4 dialogue and idle presentation. Once Lift the Lid on the Well is complete, it
 * immediately changes ClownStuff and the actor to mode 5; otherwise dialogue depends on Use the Seesaw
 * resolution. */
void f_UpdateCircusClownBeforeWellLidCompletion(u8 *a) {
    u8 *g = (u8 *)&g_GameState;
    if (g[0x6B] == 0xFF) {
        g[0x1BE] = 5;
        S16_AT(a, 0x80) = 0xC0;
        S16_AT(a, 0x82) = 0x180;
        a[5] = 0;
        a[0x5E] = 5;
        return;
    }
    switch (a[5]) {
    case 0:
        a[0xB] = 0x40;
        S16_AT(a, 0x80) = 0x180;
        S16_AT(a, 0x82) = 0x300;
        S16_AT(a, 0x56) = 0;
        a[0x7B] = 0x17;
        a[0x28] &= 0x7F;
        f_SetActorAnimation(a, 0x17, 0);
        S16_AT(a, 0x2E) = 0x1194;
        S16_AT(a, 0x32) = -0xA88;
        S16_AT(a, 0x36) = 0x1A2E;
        S16_AT(a, 0x56) = 0;
        a[5]++;
        break;
    case 1:
        f_TestAndQueueActorForRender(a);
        if (a[0x2B] == 3) {
            f_BeginCircusInteractionForResolvedState(1);
            f_LoadActorScript(a, D_800A3D18_u8Array);
            a[0] = 3;
            a[0x70] = 2;
            a[6] = 0;
            a[5]++;
        }
        break;
    case 2:
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            switch (a[6]) {
            case 0:
                if (f_CompleteUseTheSeesawEventIfResolved() == 0) {
                    f_LoadActorScript(a, D_8013F780);
                } else {
                    a[0x7A] = 4;
                    f_LoadActorScript(a, D_80134820);
                }
                a[0x70] = 2;
                a[6]++;
                break;
            case 1:
                if (f_StepActorYawTowardAngle(a, 0, 0x100) != 0) {
                    a[0] = 9;
                    a[5] = 1;
                }
                break;
            }
        }
        break;
    }
    f_AdvanceActorAnimationAndStoreCompletion(a);
}

extern u8 D_80134CEC[];
extern u8 D_801347F0[];
/* Handles clown mode 5 after the well-lid milestone. It alternates idle interaction and bounded wandering,
 * selects dialogue based on Circus purification and Use the Seesaw resolution, and restores facing after a
 * scripted response. */
void f_UpdateCircusClownAfterWellLidCompletion(u8 *a) {
    s32 one = 1;
    s32 t;
    switch (a[5]) {
    case 0:
        a[0xB] = 0x80;
        *(u8 **)(a + 0x14) = D_80134CEC;
        a[0x5F] = D_80134CEC[0];
        if (g_PurifiedAreas & 0x80) {
            a[0x7B] = 0x32;
        } else {
            a[0x7B] = 0x17;
        }
        f_SetActorAnimation(a, 0x17, 0);
        S16_AT(a, 0x2E) = 0x264F;
        S16_AT(a, 0x32) = -0xA88;
        S16_AT(a, 0x56) = 0;
        S16_AT(a, 0x36) = 0x2E37;
        f_SnapCircusActorToGround(a);
        a[6] = 0;
        a[5]++;
    case 1:
        if (f_TestAndQueueActorForRender(a) != 0) {
            f_AdvanceActorAnimationAndStoreCompletion(a);
            if (g_ScriptedInteractionMode == 0) {
                s32 r = a[0x2B];
                if (!(r & 2)) {
                    a[0] = 3;
                    a[6] = 0;
                    a[5] = 2;
                } else if ((t = r & 0xFF) == 3) {
                    f_BeginScriptedInteractionAudio(1, 1);
                    f_LoadActorScript(a, D_800A3D18_u8Array);
                    a[0] = t;
                    a[0x70] = 2;
                    a[6] = 0;
                    a[5] = t;
                }
            }
        }
        break;
    case 2:
        if (f_TestAndQueueActorForRender(a) != 0) {
            f_AdvanceActorAnimationAndStoreCompletion(a);
            if ((a[0x2B] & 2) || g_ScriptedInteractionMode != 0) {
                a[0] = 9;
                f_SetActorAnimationIfChanged(a, a[0x7B], 8);
                a[5] = one;
            } else {
                f_UpdateCircusNpcBoundedWander(a);
            }
        }
        break;
    case 3:
        a[1] = one;
        f_QueueClass2Or9ActorForRender(a);
        f_RunActorScriptInterpreter(a);
        f_AdvanceActorAnimationAndStoreCompletion(a);
        if (a[0x70] == 0xFF) {
            t = a[6];
            switch (t) {
            case 0:
                a[0x47] = U16_AT(a, 0x56) >> 4;
                if (!(g_PurifiedAreas & 0x80)) {
                    if (f_CompleteUseTheSeesawEventIfResolved() == 0) {
                        f_LoadActorScript(a, D_8013F780);
                    } else {
                        a[0x7A] = 0x1C;
                        f_LoadActorScript(a, D_801347D8);
                    }
                } else {
                    a[0x7A] = 0x1D;
                    f_LoadActorScript(a, D_801347F0);
                }
                a[0x70] = 2;
                a[6]++;
                break;
            case 1:
                if (f_StepActorYawTowardAngle(a, a[0x47] << 4, 0x100) != 0) {
                    a[0] = 9;
                    a[5] = t;
                }
                break;
            }
        }
        break;
    }
}

extern s32 g_FileTableEntry24;
extern u8 D_801317F8[];
extern u8 D_80131870[];
/* Lifecycle wrapper for the Circus clown; dispatches six persistent clown-state modes and updates model
 * transforms. */
void f_UpdateCircusClownActor(u8 *a)
{
    switch (a[4]) {
    case 0:
        if (!(g_PurifiedAreas & 0x80)) {
            if (f_InitializeMultiPartActorModel(a, 0xF, g_FileTableEntry24, D_801317F8) != 0) {
                break;
            }
            *(s16 *)(a + 0x80) = 0xC0;
            *(s16 *)(a + 0x82) = 0x180;
            *(s16 *)(a + 0x84) = 0x100;
            *(s16 *)(a + 0x86) = 0x18C;
        } else {
            if (f_InitializeMultiPartActorModel(a, 0xF, g_FileTableEntry24, D_80131870) != 0) {
                break;
            }
            *(s16 *)(a + 0x80) = 0x80;
            *(s16 *)(a + 0x82) = 0x100;
            *(s16 *)(a + 0x84) = 0xC0;
            *(s16 *)(a + 0x86) = 0x140;
        }
        *(s32 *)(a + 0x3C) = g_FileTableEntry14;
        f_InitializeActorScript(a, D_8014005C_u8Array, D_800A3D18_u8Array);
        a[0xB] = 0x80;
        a[0] = 9;
        *(s16 *)(a + 0x58) = 0;
        *(s16 *)(a + 0x54) = 0;
        a[0x5E] = D_800BFA2E;
        a[4]++;
        break;
    case 1:
        switch (a[0x5E]) {
        case 0:
            f_UpdateCircusClownIntroduction(a);
            break;
        case 1:
            f_UpdateCircusClownPerformanceAndHelpSequence(a);
            break;
        case 2:
            f_UpdateCircusClownPostShowResponse(a);
            break;
        case 3:
            f_UpdateCircusClownInteriorSixDialogue(a);
            break;
        case 4:
            f_UpdateCircusClownBeforeWellLidCompletion(a);
            break;
        case 5:
            f_UpdateCircusClownAfterWellLidCompletion(a);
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

s32 func_80125AE0(u8 *p)
{
    f_SetActorAnimation(p, 0x28, 8);
    *(s32 *)(p + 0x14) = func_8012C770(p, 1);
    return 1;
}

s32 func_80125B20(u8 *a)
{
    switch (a[0x78]) {
    case 0:
        (*(u8 **)(a + 0x14))[5] = 1;
        f_SetActorAnimation(a, 0x19, 4);
        a[0x78]++;
        break;
    case 1:
        if ((*(u8 **)(a + 0x14))[0x5E] == 0) {
            return 1;
        }
        break;
    }
    return 0;
}

s32 func_80125BAC(u8 *a)
{
    u8 *t = g_Tomba;

    switch (a[0x78]) {
    case 0:
        if (*(u16 *)(t + 0x17E) & 0x180) {
            return 1;
        }
        D_800BF81E = 0;
        t[4] = 4;
        t[5] = 0x21;
        t[6] = 0;
        t[7] = 0;
        D_1F80023C = *(s32 *)(t + 4);
        if (t[0x6F] == 0) {
            f_QueueItemMessage(0x10, 0);
        } else {
            func_8004EDDC(t[0x6F], 0x10);
        }
        t[0x6F] = 0x10;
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

void func_80125CA0(u8 *a) {
    u8 *g = D_800BF864_u8Ptr;
    u8 *q;
    func_80041A1C(a, 1);
    q = g + 0x60;
    if ((u16)(U16_AT(a, 0x36) - 0x24A0) < 0x9FF) {
        S16_AT(a, 0x32) = ((rsin(((S16_AT(a, 0x36) - 0x24A0) << 11) / 0x9FE) << 7) >> 12) - 0xD0C;
        S16_AT(g, 0x60) = 1;
        U16_AT(q, 2) = U16_AT(a, 0x36);
        U16_AT(q, 4) = U16_AT(a, 0x32) + 0x8C;
    } else {
        S16_AT(g, 0x60) = 0;
    }
}

s32 func_80125D68(void)
{
    u8 *t = g_Tomba;
    s16 d, e;

    if (t[5] != 2) {
        return 0;
    }
    d = *(u16 *)(t + 0x2E) - 0x231C;
    if ((u16)(*(u16 *)(t + 0x80) + d) > *(s16 *)(t + 0x82) + 0x708) {
        return 0;
    }
    e = *(u16 *)(t + 0x36) - 0x22FB;
    return *(s16 *)(t + 0x82) + 0xD48 >= (u16)(*(u16 *)(t + 0x80) + e);
}

void func_80125DD8(u8 *p, s32 a1)
{
    SV v;

    if ((u16)(*(u16 *)(p + 0x36) - 0x2560) < 0x87F) {
        if (a1) {
            v.a = *(s16 *)(p + 0x2E);
        } else {
            v.a = 0x25B2;
        }
        v.b = -0xA00;
        v.c = *(s16 *)(p + 0x36);
        func_8002AE0C(&v, 0x60, 1);
    }
}

/* func_80126DEC, inlined */
static inline s32 func_80126DEC_inl(u8 *a)
{
    s32 z = (-rsin(*(s16 *)(a + 0x56)) * *(s16 *)(a + 0x80)) >> 12;
    s32 x = rcos(*(s16 *)(a + 0x56)) * *(s16 *)(a + 0x80);
    AreaSVec *v = &g_ScratchVectorA_AreaSVec;
    g_ScratchVectorA_AreaSVec.x = x >> 12;
    v->y = *(s16 *)(a + 0x86) - *(s16 *)(a + 0x84);
    v->z = z;
    return func_8012EE08(a + 0x2C, v, 0) != 0;
}
s32 func_80125E40(u8 *a, s32 f)
{
    s32 x = (rcos(*(s16 *)(a + 0x56)) * *(s16 *)(a + 0x44)) >> 4;
    s32 z = rsin(*(s16 *)(a + 0x56)) * *(s16 *)(a + 0x44);
    *(s32 *)(a + 0x2C) += x;
    *(s32 *)(a + 0x34) -= z >> 4;
    if (f == 0) {
        return 0;
    }
    return func_80126DEC_inl(a);
}

/* Turns and moves the Circus Paon toward Tomba, returning near/mid/far status codes when distance reporting
 * is enabled. */
s32 f_UpdateCircusPaonApproach(u8 *a, s32 b) {
    s16 dx;
    s16 dz;
    s32 ang;
    s32 d;
    s32 c;
    c = (u16)(g_TombaY_u16 + 0xCA8) >= 0x439;
    if (c) {
        return 3;
    }
    dx = g_TombaX_u16 - U16_AT(a, 0x2E);
    dz = g_TombaZ_u16 - U16_AT(a, 0x36);
    ang = ratan2(-dz, dx) & 0xFFF;
    f_StepActorYawTowardAngle(a, ang, 0x40);
    if (abs(S16_AT(a, 0x56) - ang) < 0x80) {
        f_SetActorAnimationIfChanged(a, 1, 4);
        if (U16_AT(*(u8 **)(a + 0x38), 2) == 0) {
            S16_AT(a, 0x48) = rcos(S16_AT(a, 0x56)) >> 4;
            S16_AT(a, 0x4C) = rsin(-S16_AT(a, 0x56)) >> 4;
            S16_AT(a, 0x44) = 0xC00;
            func_8010B5BC(a);
            func_80125E40(a, 1);
        }
        if (f_PlayActorMotionSoundAtFrame(a, a + 0x68, 0x82) != 0) {
            f_StartControllerVibration(0, 0, 0xF1, 2);
        }
        if (b != 0) {
            d = SquareRoot0(dx * dx + dz * dz);
            if (d < 0x1F5) {
                if (U16_AT(*(u8 **)(a + 0x38), 2) == 0) {
                    f_PlaySoundEffect(0x82, 0, 0);
                    f_StartControllerVibration(0, 0, 0xF1, 2);
                    S16_AT(a, 0x68) = 0x80;
                }
                return 1;
            }
            if (d >= 0x384) {
                if (U16_AT(*(u8 **)(a + 0x38), 2) == 0) {
                    f_PlaySoundEffect(0x82, 0, 0);
                    f_StartControllerVibration(0, 0, 0xF1, 2);
                    S16_AT(a, 0x68) = 0x80;
                }
                return 2;
            }
        }
    } else {
        f_SetActorAnimationIfChanged(a, 0, 4);
    }
    return 0;
}

extern u8 g_Tomba_action;
/* Returns true when the Circus Paon is facing and within roughly 0x1F5 units of Tomba. */
s32 f_IsCircusPaonNearTomba(u8 *a)
{
    s16 dz;
    s16 dx;
    s32 d;

    if (g_ScriptedInteractionMode == 0 && g_Tomba_action != 6) {
        {
            s16 *rs_p0 = &g_TombaZ_s8Array;
            s16 *rs_p1 = &g_TombaX_s8Array;
            dz = (*rs_p0) - *(s16 *)(a + 0x36);
            dx = (*rs_p1) - *(s16 *)(a + 0x2E);
        }
        d = *(s16 *)(a + 0x56) - (ratan2(-dz, dx) & 0xFFF);
        d = abs(d);
        if (d < 0x80) {
            f_SetActorAnimationIfChanged(a, 1, 4);
            if (SquareRoot0(dx * dx + dz * dz) < 0x1F5) {
                return 1;
            }
        }
    }
    return 0;
}

extern u8 D_80134D00[];
extern u8 D_80134D28[];
void func_80126270(u8 *a) {
    u8 *g;
    s32 t;
    f_AdvanceActorAnimationAndStoreCompletion(a);
    switch (a[5]) {
    case 0:
        g = g_SceneState;
        if (g[0xE] != 0 && g[0xF] == 6) {
            f_MarkAndQueueActorForRenderByClass(a);
            if ((g_FrameCounter & 0x7F) == 0) {
                if (rand() & 1) {
                    f_PlaySoundEffect(0x83, 0, 0);
                }
            }
            t = D_800BFA2C;
            if (t == 2) {
                f_LoadActorScript(a, D_80134D00);
                a[0x70] = t;
                a[5]++;
            }
        }
        break;
    case 1:
        f_MarkAndQueueActorForRenderByClass(a);
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            a[7] = 0;
            a[5]++;
        }
        break;
    case 2:
        f_MarkAndQueueActorForRenderByClass(a);
        f_UpdateCircusPaonApproach(a, 0);
        if (S16_AT(a, 0x2E) >= 0xCE5) {
            D_800BFA2C = 4;
            a[5]++;
        }
        break;
    case 3:
        f_MarkAndQueueActorForRenderByClass(a);
        f_UpdateCircusPaonApproach(a, 0);
        if (g_InteriorTransitionGate == 1) {
            a[5]++;
        }
        break;
    case 4:
        if (D_800BFA2C == 5) {
            S16_AT(a, 0x2E) = 0xFA0;
            S16_AT(a, 0x36) = 0x1A2C;
            f_LoadActorScript(a, D_80134D28);
            a[0x70] = 2;
            a[5]++;
        } else if ((g_FrameCounter & 0x1F) == 0 && U16_AT(*(u8 **)(a + 0x38), 2) == 0) {
            f_PlaySoundEffect(0x82, 0, 0);
            f_StartControllerVibration(0, 0, 0xF1, 2);
            S16_AT(a, 0x68) = 0x80;
        }
        break;
    case 5:
        f_MarkAndQueueActorForRenderByClass(a);
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            a[0x5E] = 1;
            a[5] = 0;
        }
        break;
    }
}

extern s16 g_TombaY;
extern u8 D_800BFAE6;
extern u8 D_800E7EE1;
extern u8 D_800A3CF0[];
extern u8 D_80134D58[];
extern u8 D_80134D64[];
static inline s32 PaonLure(u8 *a)
{
    s16 dx;
    s16 dz;

    if (!(g_Tomba_appearanceFlags_s16 & 0x8200) && g_TombaY >= -0xABD) {
        dx = g_TombaX_u16 - U16_AT(a, 0x2E);
        dz = g_TombaZ_u16 - U16_AT(a, 0x36);
        if (SquareRoot0(dx * dx + dz * dz) < 0x384) {
            return 1;
        }
    }
    return 0;
}
/* Controls the Paon Grass lure, Paon movement, camera sequence, item removal, and Lift the Lid on the Well
 * event-state bits. */
void f_UpdateCircusPaonAtWellActor(u8 *a)
{
    s32 n;
    u8 *m;
    u8 *q;
    s32 r;

    if (g_InsideWeaponlessInterior != 0) {
        a[5] = 0;
        return;
    }
    f_TestAndQueueActorForRender(a);
    switch (a[5]) {
    case 0:
        S16_AT(a, 0x2E) = 0x143C;
        S16_AT(a, 0x32) = -0xA10;
        S16_AT(a, 0x36) = 0x1AE0;
        S16_AT(a, 0x56) = 0;
        a[5]++;
    case 1:
        if (D_800BFAE6 == 0) {
            break;
        }
        if (!PaonLure(a)) {
            break;
        }
        if (S16_AT(a, 0x2E) == 0x143C && S16_AT(a, 0x36) == 0x1AE0) {
            f_PlaySoundEffect(0x83, 0, 0);
        }
        { u8 *g = (u8 *)&g_GameState; g[0x6B] |= 2; }
        a[6] = 0;
        a[5]++;
        break;
    case 2:
        if (g_ScriptedInteractionMode != 0 || D_800E7EE1 != 0 || D_1F80027A != 0) {
            f_SetActorAnimationIfChanged(a, 0, 4);
            break;
        }
        r = f_UpdateCircusPaonApproach(a, 1);
        if (S16_AT(a, 0x36) >= 0x33F4) {
            *(u8 **)(D_800BF860_u8Ptr + 0x10) = a;
            f_BeginScriptedInteractionAudio(1, 1);
            f_LoadActorScript(a, D_800A3CF0);
            a[0x70] = 2;
            a[6] = 0;
            a[5] = 4;
            break;
        }
        switch (r) {
        case 1:
            f_PlaySoundEffect(0x83, 0, 0);
            f_SetActorAnimationIfChanged(a, 4, 4);
            a[6] = 0;
            a[5] = 3;
            break;
        case 2:
            { u8 *g = (u8 *)&g_GameState; g[0x6B] &= 0xFD; }
            f_SetActorAnimationIfChanged(a, 0, 4);
            a[5] = 1;
            break;
        case 3:
            if (g_ScriptedInteractionMode != 0) {
                break;
            }
            { u8 *g = (u8 *)&g_GameState; g[0x6B] &= 0xFD; }
            f_BeginScriptedInteractionAudio(1, 2);
            f_SetActorAnimationIfChanged(a, 0, 4);
            f_SetCameraMode(8);
            f_SetCameraFocusPosition(a + 0x2C);
            a[6] = 0;
            a[5] = 5;
            break;
        }
        break;
    case 3:
        m = D_800BF860_u8Ptr;
        r = a[6];
        switch (r) {
        case 0:
            n = a[0x79];
            if (n != 1) {
                break;
            }
            if (!f_IsCircusPaonNearTomba(a)) {
                f_SetActorAnimationIfChanged(a, 0, 4);
                a[5] = n;
                break;
            }
            { u8 *g = (u8 *)&g_GameState; g[0x6B] &= 0xFD; }
            f_BeginScriptedInteractionAudio(1, 2);
            f_SetActorAnimationIfChanged(a, 3, 4);
            *(u8 **)(m + 0x10) = a;
            m[6] = 0;
            m[5] = n;
            a[6]++;
            break;
        case 1:
            if (a[0x79] != 1) {
                break;
            }
            if (g_TombaCutsceneControl == 0) {
                break;
            }
            f_RemoveItemWithoutMessage(0x32, 1);
            m[4] = 3;
            f_SetActorAnimationIfChanged(a, 0, 4);
            a[6]++;
            break;
        case 2:
            if (f_StepActorYawTowardAngle(a, ratan2(S16_AT(a, 0x36) - 0x1888, 0x1194 - S16_AT(a, 0x2E)) & 0xFFF, 0x10) == 0) {
                break;
            }
            g_InteriorTransitionGate = 2;
            a[6]++;
            break;
        case 3:
            if (g_InteriorTransitionGate != 0) {
                break;
            }
            if (g_TombaX_s8Array < 0x1770 && g_TombaZ_s8Array < 0x1D4C) {
                u8 *t = g_Tomba;
                S16_AT(t, 0x2E) = 0x1770;
                S16_AT(t, 0x36) = 0x1A2C;
            }
            f_SetCameraMode(7);
            f_SetCameraTransform(g_CameraState_u8Array, D_80134D58);
            S16_AT(a, 0x2E) = 0x143C;
            S16_AT(a, 0x32) = -0xA10;
            S16_AT(a, 0x36) = 0x1AE0;
            S16_AT(a, 0x56) = 0;
            g_InteriorTransitionGate = 1;
            S16_AT(a, 0x40) = 0;
            a[6]++;
            break;
        case 4:
            if (g_InteriorTransitionGate != 0) {
                break;
            }
            S16_AT(a, 0x40)++;
            if (S16_AT(a, 0x40) < 0x1F) {
                break;
            }
            f_RestorePreviousCameraMode();
            f_EndScriptedInteractionAudio();
            a[6] = 0;
            a[5] = 1;
            break;
        }
        break;
    case 4:
        f_RunActorScriptInterpreter(a);
        switch (a[6]) {
        case 0:
            if (a[0x70] != 0xFF) {
                break;
            }
            a[0] = 2;
            f_LoadActorScript(a, D_80134D64);
            a[0x70] = 2;
            a[6]++;
            break;
        case 1:
            if (a[0x70] != 0xFF) {
                break;
            }
            S16_AT(a, 0x2E) = 0x65A;
            S16_AT(a, 0x32) = -0xA00;
            S16_AT(a, 0x36) = 0x14D4;
            S16_AT(a, 0x56) = 0;
            a[5] = 0;
            a[0x5E] = 0;
            a[0x28] |= 0x80;
            break;
        }
        break;
    case 5:
        switch (a[6]) {
        case 0:
            if (f_StepActorYawTowardAngle(a, ratan2(S16_AT(a, 0x36) - 0x1888, 0x1194 - S16_AT(a, 0x2E)) & 0xFFF, 0x10) == 0) {
                break;
            }
            g_InteriorTransitionGate = 2;
            a[6]++;
            break;
        case 1:
            q = g_SceneState;
            if (q[7] != 0) {
                break;
            }
            g_CameraState_u8Array[0x64] = 7;
            f_SetCameraTransform(g_CameraState_u8Array, D_80134D58);
            S16_AT(a, 0x2E) = 0x143C;
            S16_AT(a, 0x32) = -0xA10;
            S16_AT(a, 0x36) = 0x1AE0;
            S16_AT(a, 0x56) = 0;
            S16_AT(a, 0x40) = 0;
            q[7] = 1;
            a[6]++;
            break;
        case 2:
            if (g_InteriorTransitionGate != 0) {
                break;
            }
            S16_AT(a, 0x40)++;
            if (S16_AT(a, 0x40) < 0x1F) {
                break;
            }
            f_RestorePreviousCameraMode();
            f_EndScriptedInteractionAudio();
            a[6] = 0;
            a[5] = 1;
            break;
        }
        break;
    }
    f_AdvanceActorAnimationAndStoreCompletion(a);
}

extern u8 D_80131BC0[];
extern u8 D_80140DC8[];
void func_80126BD8(u8 *a)
{
    u8 *g;

    switch (a[4]) {
    case 0:
        g = g_FileTable;
        if (f_InitializeMultiPartActorModel(a, 0xA, *(s32 *)(g + 0x74), D_80131BC0) != 0) {
            break;
        }
        *(s32 *)(a + 0x3C) = *(s32 *)(g + 0x78);
        f_InitializeActorScript(a, D_80140DC8, D_800A3D18_u8Array);
        a[0x7B] = 0;
        f_SetActorAnimationIfChanged(a, 0, 0);
        a[0] = 3;
        *(s16 *)(a + 0x80) = 0x120;
        *(s16 *)(a + 0x82) = 0x240;
        *(s16 *)(a + 0x84) = 0x180;
        *(s16 *)(a + 0x86) = 0x190;
        a[0xB] = 0;
        if (D_800BF9D7 != 3) {
            a[0x5E] = 0;
        } else {
            a[0x5E] = 1;
        }
        *(s16 *)(a + 0x68) = 0x80;
        a[4]++;
        break;
    case 1:
        switch (a[0x5E]) {
        case 0:
            func_80126270(a);
            break;
        case 1:
            f_UpdateCircusPaonAtWellActor(a);
            break;
        }
        if (a[1] != 0) {
            f_UpdateActorScaledOffsetModelTransforms(a);
            func_801150DC(a);
        }
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void func_80126D6C(void *arg0) {
    if (U16_AT(VOIDP_AT(arg0, 0x38), 2) == 0) {
        f_PlaySoundEffect(0x82, 0, 0);
        f_StartControllerVibration(0, 0, 0xF1, 2);
        S16_AT(arg0, 0x68) = 0x80;
    }
}

s32 func_80126DCC(void) {
    return (u32) ((*(u16 *)0x1F800162 + 0xCA8) & 0xFFFF) >= 0x439U;
}

s32 func_80126DEC(u8 *a)
{
    s32 z = (-rsin(*(s16 *)(a + 0x56)) * *(s16 *)(a + 0x80)) >> 12;
    s32 x = rcos(*(s16 *)(a + 0x56)) * *(s16 *)(a + 0x80);
    AreaSVec *v = &g_ScratchVectorA_AreaSVec;
    g_ScratchVectorA_AreaSVec.x = x >> 12;
    v->y = *(s16 *)(a + 0x86) - *(s16 *)(a + 0x84);
    v->z = z;
    return func_8012EE08(a + 0x2C, v, 0) != 0;
}

s32 func_80126E80(u8 *a)
{
    if (!(g_Tomba_appearanceFlags_s16 & 0x8200)) {
        if (g_TombaY >= -0xABD) {
            s16 dx = g_TombaX_s8Array - *(s16 *)(a + 0x2E);
            s16 dz = g_TombaZ_s8Array - *(s16 *)(a + 0x36);
            if (SquareRoot0(dx * dx + dz * dz) < 0x384) {
                return 1;
            }
        }
    }
    return 0;
}

s32 func_80126F1C(u8 *p)
{
    switch (p[0x78]) {
    case 0:
        D_800BF860_u8Ptr = p;
        D_800BFA2C = 0xF;
        p[0x78]++;
        goto end;
    case 1:
        if (D_800BFA2C == 0x11) {
            return 1;
        }
    end:
    default:
        return 0;
    }
}

extern u8 D_80134DCC[];
void func_80126F84(u8 *a) {
    u8 *b;
    s32 st;
    s32 t;
    st = a[4];
    switch (st) {
    case 0:
        a[4] = 1;
        *(s32 *)(a + 0x3C) = g_FileTableEntry10_s32;
        a[0xD] = 0;
        a[0xB] = 0x10;
        S16_AT(a, 0x5A) = 0;
        a[8] = 0;
        S16_AT(a, 0x5C) = 0;
        f_StartActorTimedFrameSequence(a, D_8013FF68, D_80134DCC[a[3] - 1]);
        a[0x47] = 0;
        a[0] = 2;
        a[0x5E] = a[3] & 1;
        break;
    case 1:
        if (g_InsideWeaponlessInterior == 0) {
            a[4] = 3;
            break;
        }
        f_AdvanceActorTimedFrameSequence(a);
        a[1] = st;
        f_QueueClass2Or9ActorForRender(a);
        b = *(u8 **)(a + 0x10);
        switch (a[5]) {
        case 0:
            func_801273F8(a, 0);
            a[5]++;
        case 1:
            if (func_801271BC(a, 0) != 0) {
                if (b[0xBF] == 3) {
                    a[4] = 2;
                } else {
                    a[5]++;
                }
            }
            break;
        case 2:
            func_801273F8(a, 1);
            if (a[0x5E] != 0) {
                f_PlaySoundEffect(0xF, 0x18, -0x1E);
            } else {
                f_PlaySoundEffect(0xF, 0x11, -0x1E);
            }
            a[0x5E] ^= 1;
            a[5]++;
        case 3:
            if (func_801271BC(a, 1) != 0) {
                if (b[0xBF] == 3) {
                    a[4] = 2;
                } else {
                    a[5] = 0;
                }
            }
            break;
        }
        break;
    case 2:
        b = *(u8 **)(a + 0x10);
        U16_AT(b, 0x40)--;
        a[4] = 3;
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

s32 func_801271BC(u8 *a, s32 mode) {
    S16_AT(a, 0x2E) = U16_AT(a, 0x60);
    S16_AT(a, 0x32) = U16_AT(a, 0x62);
    S16_AT(a, 0x36) = U16_AT(a, 0x64);
    S16_AT(a, 0x4A) += U16_AT(a, 0x50);
    S16_AT(a, 0x40)--;
    if (mode == 0) {
        S16_AT(a, 0x2E) += S16_AT(a, 0x40) * S16_AT(a, 0x66) / 16;
        S16_AT(a, 0x32) += S16_AT(a, 0x40) * S16_AT(a, 0x68) / 16;
        S16_AT(a, 0x36) += S16_AT(a, 0x40) * S16_AT(a, 0x6A) / 16;
        S16_AT(a, 0x32) -= rsin(S16_AT(a, 0x4A)) >> 7;
    } else {
        S16_AT(a, 0x2E) += S16_AT(a, 0x40) * S16_AT(a, 0x66) / 64;
        S16_AT(a, 0x32) += S16_AT(a, 0x40) * S16_AT(a, 0x68) / 64;
        S16_AT(a, 0x36) += S16_AT(a, 0x40) * S16_AT(a, 0x6A) / 64;
        S16_AT(a, 0x32) -= rsin(S16_AT(a, 0x4A)) >> 4;
    }
    return S16_AT(a, 0x40) == 0;
}

void func_80126F84();
s32 func_80127358(u8 *a, s32 b)
{
    u8 *p = f_AllocateActor(a, 0, 2, 0x56);

    if (p != NULL) {
        *(void **)(p + 0x1C) = func_80126F84;
        p[0x28] |= 0x80;
        *(s16 *)(p + 0x2E) = *(s16 *)(*(u8 **)(a + 0xD0) + 0x2C);
        *(s16 *)(p + 0x32) = *(s16 *)(*(u8 **)(a + 0xD0) + 0x30);
        *(s16 *)(p + 0x36) = *(s16 *)(*(u8 **)(a + 0xD0) + 0x34);
        p[3] = b;
        return 1;
    }
    return 0;
}

void func_801273F8(u8 *a, s32 n) {
    u8 *b = PTR_AT(a, 0x10);
    s32 i, j;
    u8 *p;
    u8 *q;
    if (n == 0) {
        j = 4;
        i = 7;
        S16_AT(a, 0x40) = 0x10;
        S16_AT(a, 0x50) = 0x80;
    } else {
        j = 7;
        i = 4;
        S16_AT(a, 0x40) = 0x40;
        S16_AT(a, 0x50) = 0x20;
    }
    p = b + i * 4;
    S16_AT(a, 0x4A) = 0;
    U16_AT(a, 0x60) = U16_AT(PTR_AT(p, 0xC0), 0x2C);
    U16_AT(a, 0x62) = U16_AT(PTR_AT(p, 0xC0), 0x30);
    U16_AT(a, 0x64) = U16_AT(PTR_AT(p, 0xC0), 0x34);
    q = b + j * 4;
    U16_AT(a, 0x66) = U16_AT(PTR_AT(q, 0xC0), 0x2C) - U16_AT(a, 0x60);
    U16_AT(a, 0x68) = U16_AT(PTR_AT(q, 0xC0), 0x30) - U16_AT(a, 0x62);
    U16_AT(a, 0x6A) = U16_AT(PTR_AT(q, 0xC0), 0x34) - U16_AT(a, 0x64);
}

extern u8 D_800A3D08[];
extern u8 D_80134FDC[];
/* Updates the NPC associated with the Circus clothes locker and selects progression-sensitive
 * dialogue.\n\nEvent ownership atlas: script starts 0x88 Yan of the Hidden Village. */
void f_UpdateCircusLockerNpcDialogue(u8 *a) {
    if (a[3] == 1 && D_800BF9D5 == 3) {
        do { *(s16 *)(a + 0x2E) = 0x1D5B; } while (0);
        *(s16 *)(a + 0x32) = -0xABA;
        *(s16 *)(a + 0x36) = 0x39EC;
        a[3] = 0;
    }
    switch (a[5]) {
    case 0:
        if (f_UpdateCircusNpcIdleAndCanInteract(a) == 0) break;
        if (a[0x2B] != 3) break;
        a[0] = 3;
        f_BeginScriptedInteractionAudio(1, 1);
        f_LoadActorScript(a, D_800A3D08);
        a[0x70] = 2;
        a[6] = 0;
        a[5]++;
        break;
    case 1:
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        f_AdvanceActorAnimationAndStoreCompletion(a);
        if (a[0x70] == 0xFF) {
            switch (a[6]) {
            case 0:
                { u8 *g = (u8 *)&g_GameState;
                if (g[0x68] == 0) a[0x7A] = 0xB;
                else if (g[0x68] != 0xFF) a[0x7A] = 0xC;
                else if ((g[0x254] | g[0x255]) == 0) a[0x7A] = 0xD;
                else if (g[0xC4] != 0xFF) a[0x7A] = 0xF;
                else if (g[0x6D] != 0xFF) a[0x7A] = 0x10;
                else a[0x7A] = 0x11; }
                f_LoadActorScript(a, D_80134FDC);
                a[0x70] = 2;
                a[6]++;
                break;
            case 1:
                if (f_StepActorYawTowardAngle(a, 0, 0x100) != 0) {
                    a[0] = 9;
                    a[5] = 0;
                }
                break;
            }
        }
        f_RunActorScriptInterpreter(a);
        break;
    }
}

extern u8 D_80131A50[];
extern u8 D_80134E04[];
s32 f_SnapCircusActorToGround(u8 *a);
s32 f_UpdateCircusNpcIdleAndCanInteract(void *a0);
/* Lifecycle wrapper for the NPC associated with the Circus clothes locker. */
void func_80127690(u8 *a)
{
    u8 *g;

    switch (a[4]) {
    case 0:
        g = g_FileTable;
        if (f_InitializeMultiPartActorModel(a, 0xF, *(s32 *)(g + 0x70), D_80131A50) != 0) {
            break;
        }
        *(s32 *)(a + 0x3C) = *(s32 *)(g + 0x38);
        f_InitializeActorScript(a, D_8014005C_u8Array, D_800A3D18_u8Array);
        a[0xB] = 0x40;
        a[0] = 9;
        *(s16 *)(a + 0x80) = 0x80;
        *(s16 *)(a + 0x82) = 0x100;
        *(s16 *)(a + 0x84) = 0xC0;
        *(s16 *)(a + 0x86) = 0x17A;
        a[3] = 1;
        if (D_800BF9D5 == 0) {
            a[0x5E] = 0;
        } else {
            a[0x5E] = 1;
        }
        f_SnapCircusActorToGround(a);
        *(s16 *)(a + 0x58) = 0;
        *(s16 *)(a + 0x56) = 0;
        *(s16 *)(a + 0x54) = 0;
        a[0x7B] = 0x35;
        f_SetActorAnimation(a, 0x35, 0);
        a[0x2B] = 0;
        a[4]++;
        break;
    case 1:
        switch (a[0x5E]) {
        case 0:
            if (D_800BF9D5 == 3) {
                a[5] = 0;
                a[0x5E] = 1;
                break;
            }
            switch (a[5]) {
            case 0:
                if (f_UpdateCircusNpcIdleAndCanInteract(a) != 0 && a[0x2B] == 3) {
                    f_BeginScriptedInteractionAudio(1, 1);
                    f_LoadActorScript(a, D_80134E04);
                    a[0x70] = 2;
                    a[5]++;
                }
                break;
            case 1:
                a[1] = 1;
                f_QueueClass2Or9ActorForRender(a);
                f_AdvanceActorAnimationAndStoreCompletion(a);
                if (a[0x70] == 0xFF) {
                    a[5] = 0;
                    a[0x5E] = 1;
                    a[3] = 1;
                }
                f_RunActorScriptInterpreter(a);
                break;
            }
            break;
        case 1:
            f_UpdateCircusLockerNpcDialogue(a);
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

extern u8 D_800BFA45;
s32 func_801278F8(void)
{
    if (D_800BFA45 & 2) {
        return 3;
    }
    return 2;
}

extern u8 D_800BF9D8;
extern u8 D_8013501C[];
extern u8 D_8013503C[];
void func_8012791C(u8 *a) {
    s32 s = a[5];
    switch (s) {
    case 0:
        a[0] = 3;
        S16_AT(a, 0x80) = 0xA0;
        S16_AT(a, 0x82) = 0x140;
        S16_AT(a, 0x56) = 0;
        a[0x7B] = 0x2A;
        f_SetActorAnimation(a, 0x2A, 0);
        f_SnapCircusActorToGround(a);
        a[6] = 0;
        if (D_800BF9D8 == 0) {
            a[5] = 1;
        } else {
            a[5] = 2;
        }
        break;
    case 1:
        switch (a[6]) {
        case 0:
            f_TestAndQueueActorForRender(a);
            if (D_800BF9D8 == s) {
                f_LoadActorScript(a, D_8013501C);
                a[0x70] = 2;
                a[6]++;
            }
            break;
        case 1:
            a[1] = s;
            f_QueueClass2Or9ActorForRender(a);
            f_RunActorScriptInterpreter(a);
            if (a[0x70] == 0xFF) {
                a[6] = 0;
                a[5] = 2;
            }
            break;
        }
        break;
    case 2: {
        u8 *g = (u8 *)&g_GameState;
        if (g[0x6A] == 0xFF) {
            a[0x5E] = 1;
            a[6] = 0;
            a[5] = 0;
            return;
        }
        switch (a[6]) {
        case 0:
            f_TestAndQueueActorForRender(a);
            if (g[0x168] == 8) {
                f_LoadActorScript(a, D_8013503C);
                a[0x70] = s;
                a[6]++;
            }
            break;
        case 1:
            a[1] = 1;
            f_QueueClass2Or9ActorForRender(a);
            f_RunActorScriptInterpreter(a);
            if (a[0x70] == 0xFF) {
                a[6] = 0;
            }
            break;
        }
        break;
    }
    }
    f_AdvanceActorAnimationAndStoreCompletion(a);
}

extern u8 D_8013504C[];
void func_80127B20(u8 *a) {
    u8 *g;
    switch (a[5]) {
    case 0:
        f_SetActorPartModel(*(s32 *)(a + 0xC4), 0x22, 0xF);
        a[0] = 3;
        *(s16 *)(a + 0x80) = 0x80;
        *(s16 *)(a + 0x82) = 0x100;
        a[0x7B] = 0x15;
        f_SetActorAnimation(a, 0x15, 0);
        f_SnapCircusActorToGround(a);
        a[5]++;
    case 1:
        f_TestAndQueueActorForRender(a);
        g = (u8 *)&g_GameState;
        if (g[0x168] == 0xA) {
            g[0x17B]++;
            f_LoadActorScript(a, D_8013504C);
            a[0x70] = 2;
            a[0x47] = 0;
            a[6] = 0;
            a[5]++;
        }
        break;
    case 2:
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            a[0x5E] = 2;
            a[6] = 0;
            a[5] = 0;
        } else if (a[0x46] == 0xA) {
            if (*(u16 *)(*(u8 **)(a + 0x38) + 4) == 2) {
                if (a[0x47] == 0) {
                    a[0x47] = 1;
                    f_PlaySoundEffect(0, 0, 0);
                }
            } else {
                a[0x47] = 0;
            }
        }
        break;
    }
    f_AdvanceActorAnimationAndStoreCompletion(a);
}

extern u8 D_8013500C[];
void func_80127CC0(u8 *a) {
    u8 *g;
    if (D_800BF9D7 >= 2) {
        a[0x5E] = 3;
        a[5] = 0;
        return;
    }
    switch (a[5]) {
    case 0:
        f_SetActorPartModel(*(s32 *)(a + 0xC4), 0x22, 0xF);
        a[0] = 9;
        a[0x7B] = 0x15;
        a[0x28] |= 0x80;
        f_SetActorAnimation(a, 0x15, 0);
        S16_AT(a, 0x2E) = 0x8B3;
        S16_AT(a, 0x32) = -0xA70;
        S16_AT(a, 0x36) = 0x165D;
        S16_AT(a, 0x56) = 0x800;
        a[6] = 0;
        a[5]++;
    case 1:
        g = g_SceneState;
        if (g[0xE] == 0 || g[0xF] != 6) return;
        f_TestAndQueueActorForRender(a);
        if (a[0x2B] == 3) {
            f_BeginScriptedInteractionAudio(1, 1);
            f_LoadActorScript(a, D_800A3D18_u8Array);
            a[0] = 3;
            a[0x70] = 2;
            a[6] = 0;
            a[5]++;
        }
        break;
    case 2:
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            switch (a[6]) {
            case 0:
                a[0x7A] = 0x19;
                f_LoadActorScript(a, D_8013500C);
                a[0x70] = 2;
                a[6]++;
                break;
            case 1:
                if (f_StepActorYawTowardAngle(a, 0x800, 0x100) != 0) {
                    a[0] = 9;
                    a[5] = 1;
                }
                break;
            }
        }
        break;
    }
    f_AdvanceActorAnimationAndStoreCompletion(a);
}

extern u8 D_801350EC[];
extern u8 D_80134FF4[];
void func_80127EB8(u8 *a) {
    s32 one = 1;
    s32 t;
    u8 *g;
    switch (a[5]) {
    case 0:
        f_SetActorPartModel(*(s32 *)(a + 0xC4), 0x22, 0xF);
        a[0] = 9;
        *(u8 **)(a + 0x14) = D_801350EC;
        a[0x28] &= 0x7F;
        a[0x5F] = D_801350EC[0];
        a[0x7B] = 0x15;
        f_SetActorAnimation(a, 0x15, 0);
        S16_AT(a, 0x2E) = 0x25A5;
        S16_AT(a, 0x32) = -0xA70;
        S16_AT(a, 0x56) = 0;
        S16_AT(a, 0x36) = 0x2A8F;
        f_SnapCircusActorToGround(a);
        a[6] = 0;
        a[5]++;
    case 1:
        if (D_800BF9D7 == 3) {
            S16_AT(a, 0x2E) = 0x2762;
            S16_AT(a, 0x36) = 0x2ED7;
            a[5] = 0;
            a[0x5E] = 4;
            break;
        }
        if (f_TestAndQueueActorForRender(a) != 0) {
            f_AdvanceActorAnimationAndStoreCompletion(a);
            if (g_ScriptedInteractionMode == 0) {
                s32 r = a[0x2B];
                if (!(r & 2)) {
                    a[0] = 3;
                    a[6] = 0;
                    a[5] = 2;
                } else if ((t = r & 0xFF) == 3) {
                    a[0x47] = U16_AT(a, 0x56) >> 4;
                    f_BeginScriptedInteractionAudio(1, 1);
                    f_LoadActorScript(a, D_800A3D18_u8Array);
                    a[0] = t;
                    a[0x70] = 2;
                    a[6] = 0;
                    a[5] = t;
                }
            }
        }
        break;
    case 2:
        if (D_800BF9D7 == 3) {
            S16_AT(a, 0x2E) = 0x2762;
            S16_AT(a, 0x36) = 0x2ED7;
            a[5] = 0;
            a[0x5E] = 4;
            break;
        }
        if (f_TestAndQueueActorForRender(a) != 0) {
            f_AdvanceActorAnimationAndStoreCompletion(a);
            if ((a[0x2B] & 2) || g_ScriptedInteractionMode != 0) {
                a[0] = 9;
                f_SetActorAnimationIfChanged(a, a[0x7B], 8);
                a[5] = one;
            } else {
                f_UpdateCircusNpcBoundedWander(a);
            }
        }
        break;
    case 3:
        a[1] = one;
        f_QueueClass2Or9ActorForRender(a);
        f_RunActorScriptInterpreter(a);
        f_AdvanceActorAnimationAndStoreCompletion(a);
        if (a[0x70] == 0xFF) {
            t = a[6];
            switch (t) {
            case 0:
                g = (u8 *)&g_GameState;
                if (g[0x3E] == 0 || g[0xCC] == 0xFF) {
                    a[0x7A] = 0x1B;
                    f_LoadActorScript(a, D_8013500C);
                } else {
                    a[0x7A] = 0;
                    f_LoadActorScript(a, D_80134FF4);
                }
                a[0x70] = 2;
                a[6]++;
                break;
            case 1:
                if (f_StepActorYawTowardAngle(a, a[0x47] << 4, 0x100) != 0) {
                    a[0] = 9;
                    a[5] = t;
                }
                break;
            }
        }
        break;
    }
}

void func_801281C4(u8 *a) {
    switch (a[5]) {
    case 0:
        f_SetActorPartModel(*(s32 *)(a + 0xC4), 0x22, 0xF);
        a[0] = 9;
        a[0x7B] = 0x15;
        a[0x28] &= 0x7F;
        f_SetActorAnimation(a, 0x15, 0);
        a[6] = 0;
        S16_AT(a, 0x56) = 0;
        a[5]++;
        f_SnapCircusActorToGround(a);
    case 1:
        if (D_800BF9D7 != 3) {
            S16_AT(a, 0x2E) = 0x25A5;
            S16_AT(a, 0x36) = 0x2A8F;
            a[0x5E] = 3;
            a[5] = 0;
            break;
        }
        if (f_TestAndQueueActorForRender(a) == 0) break;
        f_AdvanceActorAnimationAndStoreCompletion(a);
        if (g_ScriptedInteractionMode != 0) break;
        if (a[0x2B] == 3) {
            a[0] = 3;
            a[0x47] = *(u16 *)(a + 0x56) >> 4;
            f_BeginScriptedInteractionAudio(1, 1);
            f_LoadActorScript(a, D_800A3D18_u8Array);
            a[0x70] = 2;
            a[6] = 0;
            a[5] = 2;
        }
        break;
    case 2:
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        f_RunActorScriptInterpreter(a);
        f_AdvanceActorAnimationAndStoreCompletion(a);
        if (a[0x70] == 0xFF) {
            switch (a[6]) {
            case 0:
                a[0x7A] = 0x1B;
                f_LoadActorScript(a, D_8013500C);
                a[0x70] = 2;
                a[6]++;
                break;
            case 1:
                if (f_StepActorYawTowardAngle(a, a[0x47] << 4, 0x100) != 0) {
                    a[0] = 9;
                    a[5] = 1;
                }
                break;
            }
        }
        break;
    }
}

extern u8 D_801319D8[];
void func_801283C0(u8 *a)
{
    u8 *g;
    u8 *st;

    switch (a[4]) {
    case 0:
        g = g_FileTable;
        if (f_InitializeMultiPartActorModel(a, 0xF, *(s32 *)(g + 0x88), D_801319D8) != 0) {
            break;
        }
        *(s32 *)(a + 0x3C) = *(s32 *)(g + 0x38);
        f_InitializeActorScript(a, D_8014005C_u8Array, D_800A3D18_u8Array);
        a[0xB] = 0x40;
        *(s16 *)(a + 0x80) = 0x80;
        *(s16 *)(a + 0x82) = 0x100;
        *(s16 *)(a + 0x84) = 0xA0;
        *(s16 *)(a + 0x86) = 0x111;
        st = (u8 *)&g_GameState;
        *(s16 *)(a + 0x58) = 0;
        *(s16 *)(a + 0x54) = 0;
        if (st[0x6A] != 0xFF) {
            a[0x5E] = 0;
        } else if (st[0x69] != 0xFF) {
            a[0x5E] = 1;
        } else {
            a[0x5E] = 2;
        }
        a[0x2B] = 0;
        a[4]++;
        break;
    case 1:
        switch (a[0x5E]) {
        case 0:
            func_8012791C(a);
            break;
        case 1:
            func_80127B20(a);
            break;
        case 2:
            func_80127CC0(a);
            break;
        case 3:
            func_80127EB8(a);
            break;
        case 4:
            func_801281C4(a);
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

extern u8 D_80135118[];
extern u8 D_80135198[];
extern u8 D_80135328[];
void func_80128594(u8 *a) {
    s32 s;
    if (g_EventLetsHelpTheClown == 0xFF) {
        a[6] = 0;
        a[5] = 0;
        a[0x5E] = 1;
        return;
    }
    s = a[5];
    switch (s) {
    case 0:
        a[0] = 9;
        S16_AT(a, 0x56) = 0x800;
        f_SnapCircusActorToGround(a);
        a[6] = 0;
        a[5]++;
    case 1:
        if (f_UpdateCircusNpcIdleAndCanInteract(a) == 0) break;
        if (a[0x2B] == 3) {
            f_BeginCircusInteractionForPigSuitState(3);
            if (f_CompleteUseTheSeesawEventIfWearingPigSuit() == 0) {
                f_LoadActorScript(a, D_80135118);
                a[6] = 0;
            } else {
                f_LoadActorScript(a, D_800A3CD0);
                if (D_800BF9D8 == 0) {
                    a[6] = 1;
                } else {
                    a[6] = 3;
                }
            }
            a[0x70] = 2;
            a[5]++;
        }
        break;
    case 2:
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        f_AdvanceActorAnimationAndStoreCompletion(a);
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            switch (a[6]) {
            case 0:
                if (f_StepActorYawTowardAngle(a, 0x800, 0x100) != 0) {
                    a[5] = 1;
                }
                break;
            case 1:
                f_LoadActorScript(a, D_80135198);
                a[0x70] = s;
                a[6] = s;
                break;
            case 2:
                a[6] = 0;
                a[5] = 1;
                break;
            case 3:
                f_LoadActorScript(a, D_80135328);
                a[0x70] = s;
                a[6] = s;
                break;
            }
        }
        break;
    }
}

extern u8 D_8013535C[];
void func_80128798(u8 *a) {
    u8 *g;
    switch (a[5]) {
    case 0:
        a[0] = 9;
        S16_AT(a, 0x2E) = 0x1675;
        S16_AT(a, 0x32) = -0xD0C;
        S16_AT(a, 0x36) = 0x1D78;
        S16_AT(a, 0x56) = 0x8FC;
        f_SnapCircusActorToGround(a);
        a[6] = 0;
        a[5]++;
    case 1:
        f_TestAndQueueActorForRender(a);
        g = (u8 *)&g_GameState;
        if (g[0x168] == 0xA) {
            g[0x17B]++;
            f_LoadActorScript(a, D_8013535C);
            a[0x70] = 2;
            a[6] = 1;
            a[5]++;
        } else if (a[0x2B] == 3) {
            f_BeginCircusInteractionForPigSuitState(3);
            if (f_CompleteUseTheSeesawEventIfWearingPigSuit() == 0) {
                a[0] = 3;
                f_LoadActorScript(a, D_80135118);
                a[6] = 0;
            } else {
                f_LoadActorScript(a, D_8013535C);
                g[0x17B] = 0;
                g[0x168] = 0xA;
                a[6] = 1;
            }
            a[0x70] = 2;
            a[5]++;
        }
        break;
    case 2:
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            switch (a[6]) {
            case 0:
                if (f_StepActorYawTowardAngle(a, 0x8FC, 0x100) != 0) {
                    a[0] = 9;
                    a[5] = 1;
                }
                break;
            case 1:
                a[0x5E] = 2;
                a[6] = 0;
                a[5] = 0;
                break;
            }
        }
        break;
    }
    f_AdvanceActorAnimationAndStoreCompletion(a);
}

extern u8 D_80135168[];
extern u8 D_801353F4[];
void func_80128980(u8 *a) {
    u8 *e;
    s32 v;
    switch (a[5]) {
    case 0:
        a[0] = 9;
        S16_AT(a, 0x2E) = 0xF90;
        S16_AT(a, 0x32) = -0xF54;
        S16_AT(a, 0x36) = 0x2544;
        S16_AT(a, 0x56) = 0;
        a[6] = 0;
        a[0x28] |= 0x80;
        a[5]++;
    case 1:
        e = (u8 *)g_SceneState_s8Array;
        if (e[0xE] == 0) break;
        if (e[0xF] != 0xA) break;
        if (f_UpdateCircusNpcIdleAndCanInteract(a) == 0) break;
        if (a[0x2B] == 3) {
            a[0] = 3;
            f_BeginCircusInteractionForPigSuitState(1);
            f_LoadActorScript(a, D_800A3D18_u8Array);
            a[0x70] = 2;
            a[6] = 0;
            a[5]++;
        }
        break;
    case 2:
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        f_AdvanceActorAnimationAndStoreCompletion(a);
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            switch (a[6]) {
            case 0:
                if (f_CompleteUseTheSeesawEventIfWearingPigSuit() == 0) {
                    f_LoadActorScript(a, D_80135168);
                } else {
                    u8 *g = (u8 *)&g_GameState;
                    if (g[0x6C] != 0xFF) {
                        a[0x7A] = 0;
                    } else {
                        f_GetPauseMenuEquipmentGroupRange(5, &v);
                        if (f_TestWarpDestinationUnlocked(v) == 0) {
                            a[0x7A] = 0x1D;
                        } else if (g[0xC1] == 0xFF) {
                            a[0x7A] = 0x20;
                        } else {
                            a[0x7A] = 0x1E;
                        }
                    }
                    f_LoadActorScript(a, D_801353F4);
                }
                a[0x70] = 2;
                a[6]++;
                break;
            case 1:
                if (f_StepActorYawTowardAngle(a, 0, 0x100) != 0) {
                    a[0] = 9;
                    a[5] = 1;
                }
                break;
            }
        }
        break;
    }
}

extern u8 D_80131AC8[];
void func_80128BAC(u8 *a)
{
    u8 *g;
    u8 *st;

    switch (a[4]) {
    case 0:
        g = g_FileTable;
        if (f_InitializeMultiPartActorModel(a, 0x10, *(s32 *)(g + 0x54), D_80131AC8) != 0) {
            break;
        }
        f_SetActorPartModel(*(u8 **)(a + ((a[9] - 1) << 2) + 0xC0), 0x15, 0xF);
        *(s32 *)(a + 0x3C) = *(s32 *)(g + 0x38);
        f_InitializeActorScript(a, D_8014005C_u8Array, D_800A3D18_u8Array);
        a[0xB] = 0x40;
        *(s16 *)(a + 0x80) = 0x90;
        *(s16 *)(a + 0x82) = 0x120;
        *(s16 *)(a + 0x84) = 0xC0;
        *(s16 *)(a + 0x86) = 0x120;
        *(s16 *)(a + 0x58) = 0;
        *(s16 *)(a + 0x54) = 0;
        a[0x7B] = 0x22;
        f_SetActorAnimation(a, 0x22, 0);
        st = (u8 *)&g_GameState;
        if (st[0x6A] != 0xFF) {
            a[0x5E] = 0;
        } else if (st[0x69] != 0xFF) {
            a[0x5E] = 1;
        } else {
            a[0x5E] = 2;
        }
        a[0x2B] = 0;
        a[4]++;
        break;
    case 1:
        switch (a[0x5E]) {
        case 0:
            func_80128594(a);
            break;
        case 1:
            func_80128798(a);
            break;
        case 2:
            func_80128980(a);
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

s32 func_80128DA0(u8 *p)
{
    if (*(s16 *)(p + 0x72) & 0x8000) {
        *(s32 *)(p + 0x3C) = g_FileTableEntry4;
        *(void **)(p + 0x7C) = D_80017FE8;
    } else {
        *(s32 *)(p + 0x3C) = g_FileTableEntry14;
        *(void **)(p + 0x7C) = D_8014005C_u8Array;
    }
    f_SetActorAnimation(p, *(u16 *)(p + 0x72) & 0x7FFF, 0);
    return 1;
}

/* Gets the first item/index associated with pause-menu equipment group 5 (0x0D) and tail-calls
 * f_TestWarpDestinationUnlocked. Returns unlocked-warp mask bit 13; this helper does not test inventory
 * quantity. */
void f_IsWarpDestination13Unlocked(void) {
    s32 sp10;

    f_GetPauseMenuEquipmentGroupRange(5, &sp10);
    f_TestWarpDestinationUnlocked(sp10);
}

extern u8 D_8013543C[];
extern u8 D_801355D4[];
/* Runs the Pig Tribe resident's mode before A Pig Tribe Clown Statue advances. Interaction is available in
 * interior 10, begins Pig Suit state 1, can complete Use the Seesaw only through the wearing-Pig-Suit
 * resolver, and drives a scripted hide/reveal plus interior-transition-6 sequence before advancing the
 * resident to the next mode. */
void f_UpdatePigTribeResidentBeforeClownStatue(u8 *a)
{
    u8 *e;

    switch (a[5]) {
    case 0:
        S16_AT(a, 0x56) = 0x400;
        S16_AT(a, 0x2E) = 0x1004;
        S16_AT(a, 0x32) = -0xF54;
        S16_AT(a, 0x36) = 0x2B60;
        a[6] = 0;
        a[0x28] |= 0x80;
        a[5]++;
    case 1:
        e = g_SceneState;
        if (e[0xE] != 0 && e[0xF] == 0xA && f_UpdateCircusNpcIdleAndCanInteract(a) != 0 && a[0x2B] == 3) {
            f_BeginCircusInteractionForPigSuitState(1);
            if (f_CompleteUseTheSeesawEventIfWearingPigSuit() == 0) {
                f_LoadActorScript(a, D_80135118);
                a[6] = 0;
            } else {
                f_LoadActorScript(a, D_800A3CF0);
                a[7] = 0;
                a[6] = 1;
            }
            a[0x70] = 2;
            a[5]++;
        }
        break;
    case 2:
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        f_AdvanceActorAnimationAndStoreCompletion(a);
        f_RunActorScriptInterpreter(a);
        switch (a[6]) {
        case 0:
            if (a[0x70] == 0xFF) {
                if (f_StepActorYawTowardAngle(a, 0x400, 0x100) != 0) {
                    a[5] = 1;
                }
            }
            break;
        case 1:
            if (a[0x70] == 0xFF) {
                switch (a[7]) {
                case 0:
                    f_LoadActorScript(a, D_8013543C);
                    a[0x70] = 2;
                    a[7]++;
                    break;
                case 1: {
                    u8 *g = g_Tomba;
                    g[5] = 0x21;
                    g[6] = 0;
                    a[7]++;
                    break;
                }
                case 2:
                    g_InteriorTransition_u8 = 6;
                    D_800E7EEA = 0x202A;
                    a[7] = 0;
                    a[6]++;
                    break;
                }
            }
            break;
        case 2:
            switch (a[7]) {
            case 0:
                if (g_InteriorTransitionGate == 1) {
                    a[7] = 1;
                }
                break;
            case 1: {
                u8 *g = g_Tomba;
                g[1] = 1;
                if (g_InteriorTransitionGate == 0) {
                    S16_AT(g, 0x6A) = 0;
                    f_LoadActorScript(a, D_801355D4);
                    a[0x70] = 2;
                    a[7] = 0;
                    a[6]++;
                } else {
                    u8 *q = g_CurrentScriptActor;
                    u16 x = g_TombaX_u16;
                    u16 z = g_TombaZ_u16;
                    S16_AT(q, 0x4E) = x - 0xC8;
                    S16_AT(q, 0x52) = z;
                }
                break;
            }
            }
            break;
        case 3:
            g_Tomba_active = 1;
            if (a[0x70] == 0xFF) {
                a[5] = 0;
                a[0x5E] = 1;
            }
            break;
        }
        break;
    }
}

extern u8 D_8013577C[];
extern u8 D_80135764[];
/* Runs the resident while the Clown Statue event has advanced but Lift the Lid on the Well is not complete.
 * It immediately switches to the after-well mode once that event reaches -1; otherwise dialogue branches on
 * the Pig-Suit seesaw resolver and Paon Grass ownership. */
void f_UpdatePigTribeResidentBeforeWellLid(u8 *a) {
    u8 *g = (u8 *)&g_GameState;
    if (g[0x6B] == 0xFF) {
        a[0x5E] = 2;
        a[5] = 0;
        return;
    }
    switch (a[5]) {
    case 0:
        S16_AT(a, 0x2E) = 0x13BA;
        S16_AT(a, 0x32) = -0xF54;
        S16_AT(a, 0x36) = 0x3034;
        S16_AT(a, 0x56) = 0;
        a[6] = 0;
        a[0x28] &= 0x7F;
        a[5]++;
    case 1:
        if (f_UpdateCircusNpcIdleAndCanInteract(a) == 0) break;
        if (a[0x2B] == 3) {
            a[0] = 3;
            f_BeginCircusInteractionForPigSuitState(1);
            f_LoadActorScript(a, D_800A3D18_u8Array);
            a[0x70] = 2;
            a[6] = 0;
            a[5]++;
        }
        break;
    case 2:
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        f_AdvanceActorAnimationAndStoreCompletion(a);
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            switch (a[6]) {
            case 0:
                if (f_CompleteUseTheSeesawEventIfWearingPigSuit() == 0) {
                    f_LoadActorScript(a, D_80135168);
                } else if (g[0x276] == 0) {
                    f_LoadActorScript(a, D_8013577C);
                } else {
                    a[0x7A] = 0x17;
                    f_LoadActorScript(a, D_80135764);
                }
                a[0x70] = 2;
                a[6]++;
                break;
            case 1:
                if (f_StepActorYawTowardAngle(a, 0, 0x100) != 0) {
                    a[0] = 9;
                    a[5] = 1;
                }
                break;
            }
        }
        break;
    }
}

s32 func_80129360(u8 *a)
{
    switch (a[0x78]) {
    case 0:
        f_StartTombaScriptedAnimation(g_Tomba, 0xCF, 2);
        *(u8 **)(a + 0x14) = func_80117344(a, 1);
        a[0x78]++;
        break;
    case 1:
        if (g_TombaCutsceneControl != 0) {
            f_SetActorAnimation(a, 0x12, 4);
            a[0x78]++;
        }
        break;
    case 2:
        if ((*(u8 **)(a + 0x38))[4] != 0) {
            f_RemoveItemWithoutMessage(0x34, 1);
            f_QueueItemMessage(0x34, 4);
            (*(u8 **)(a + 0x14))[0x5E] = 2;
            f_StartTombaScriptedAnimation(g_Tomba, 2, 4);
            a[0x78]++;
        }
        break;
    case 3:
        if (a[0x79] != 1) {
            return 0;
        }
        f_SetActorAnimation(a, 0x24, 4);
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

extern u8 D_80135810[];
/* Runs the Pig Tribe resident after Lift the Lid on the Well but before A Pig Tribe Clown Statue completes.
 * It begins Pig Suit state 4, selects scripts through the wearing-Pig-Suit seesaw resolver, and changes the
 * resident to the completed-statue mode after the two-script sequence. */
void f_UpdatePigTribeResidentAfterWellLid(u8 *a) {
    switch (a[5]) {
    case 0:
        S16_AT(a, 0x56) = 0x400;
        S16_AT(a, 0x2E) = 0x1528;
        S16_AT(a, 0x32) = -0xF54;
        S16_AT(a, 0x40) = 0;
        S16_AT(a, 0x36) = 0x3280;
        a[6] = 0;
        a[5]++;
    case 1:
        if (f_UpdateCircusNpcIdleAndCanInteract(a) == 0) break;
        if (a[0x2B] == 3) {
            S16_AT(a, 0x40) = 0;
            f_BeginCircusInteractionForPigSuitState(4);
            if (f_CompleteUseTheSeesawEventIfWearingPigSuit() == 0) {
                f_LoadActorScript(a, D_80135118);
                a[6] = 0;
            } else {
                f_LoadActorScript(a, D_800A3CF0);
                a[7] = 0;
                a[6] = 1;
            }
            a[0x70] = 2;
            a[5]++;
        }
        break;
    case 2:
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        f_AdvanceActorAnimationAndStoreCompletion(a);
        f_RunActorScriptInterpreter(a);
        switch (a[6]) {
        case 0:
            if (a[0x70] == 0xFF && f_StepActorYawTowardAngle(a, 0x400, 0x100) != 0) {
                a[5] = 1;
            }
            break;
        case 1:
            if (a[0x70] == 0xFF) {
                f_LoadActorScript(a, D_80135810);
                a[0x70] = 2;
                a[6]++;
            }
            break;
        case 2:
            if (a[0x70] == 0xFF) {
                a[0x5E] = 3;
                a[5] = 0;
            }
            break;
        }
        if (S16_AT(a, 0x40) != 0) {
            if (++S16_AT(a, 0x40) >= 0x1F4) {
                S16_AT(a, 0x40) = 0;
            }
        }
        break;
    }
}

void f_IsWarpDestination13Unlocked(void);
/* state of the clown statue quest, inlined */
static inline u8 f_GetClownStatueQuestStage(void) {
    u8 *g = (u8 *)&g_GameState;
    u8 x;
    if (g[0x6D] == 0xFF) {
        return 2;
    }
    x = g[0x57];
    x |= g[0x5F];
    x |= g[0x66];
    x |= g[0x74];
    if (x == 0xFF) {
        return 1;
    }
    return 0;
}
/* Runs completed-statue dialogue in interior 10. After resolving Use the Seesaw through Pig Suit state 1, it
 * selects dialogue parameter 0x1C when warp destination 13 is locked; otherwise parameters 0x1F, 0x21, or
 * 0x22 are selected from Evil Earth/Water/Flame/Ice/Ghost Pig event bytes. Exact script meanings remain
 * unresolved. */
void f_UpdatePigTribeResidentAfterClownStatue(u8 *a) {
    u8 *e;
    switch (a[5]) {
    case 0:
        S16_AT(a, 0x56) = 0x400;
        S16_AT(a, 0x2E) = 0x1004;
        S16_AT(a, 0x32) = -0xF54;
        S16_AT(a, 0x36) = 0x2B60;
        a[6] = 0;
        a[0x28] |= 0x80;
        a[5]++;
    case 1:
        e = (u8 *)g_SceneState_s8Array;
        if (e[0xE] == 0) break;
        if (e[0xF] != 0xA) break;
        if (f_UpdateCircusNpcIdleAndCanInteract(a) == 0) break;
        if (a[0x2B] == 3) {
            a[0] = 3;
            f_BeginCircusInteractionForPigSuitState(1);
            f_LoadActorScript(a, D_800A3D18_u8Array);
            a[0x70] = 2;
            a[6] = 0;
            a[5]++;
        }
        break;
    case 2:
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        f_AdvanceActorAnimationAndStoreCompletion(a);
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            switch (a[6]) {
            case 0:
                if (f_CompleteUseTheSeesawEventIfWearingPigSuit() == 0) {
                    f_LoadActorScript(a, D_80135168);
                } else {
                    if (((s32 (*)())f_IsWarpDestination13Unlocked)() == 0) {
                        a[0x7A] = 0x1C;
                    } else {
                        switch (f_GetClownStatueQuestStage()) {
                        case 0:
                            a[0x7A] = 0x1F;
                            break;
                        case 1:
                            a[0x7A] = 0x21;
                            break;
                        default:
                            a[0x7A] = 0x22;
                            break;
                        }
                    }
                    f_LoadActorScript(a, D_80135764);
                }
                a[0x70] = 2;
                a[6]++;
                break;
            case 1:
                if (f_StepActorYawTowardAngle(a, 0x400, 0x100) != 0) {
                    a[0] = 9;
                    a[5] = 1;
                }
                break;
            }
        }
        break;
    }
}

/* Lifecycle wrapper for the Circus Pig Tribe resident. It exists after Let's See the Clown Circus is
 * complete, initializes the multipart model/script, then selects behavior from A Pig Tribe Clown Statue and
 * Lift the Lid on the Well: pre-statue, pre-well, after-well, or completed-statue dialogue. */
void f_UpdateCircusPigTribeResidentActor(u8 *a)
{
    u8 *g;
    u8 *st;
    u8 v;
    s32 k;

    switch (a[4]) {
    case 0:
        st = (u8 *)&g_GameState;
        v = st[0x69];
        if (v != 0xFF) {
            break;
        }
        g = g_FileTable;
        if (f_InitializeMultiPartActorModel(a, 0x10, *(s32 *)(g + 0x54), D_80131AC8) != 0) {
            break;
        }
        f_SetActorPartModel(*(u8 **)(a + ((a[9] - 1) << 2) + 0xC0), 0x15, 0xF);
        *(s32 *)(a + 0x3C) = *(s32 *)(g + 0x38);
        f_InitializeActorScript(a, D_8014005C_u8Array, D_800A3D18_u8Array);
        a[0xB] = 0x40;
        a[0] = 9;
        *(s16 *)(a + 0x80) = 0x90;
        *(s16 *)(a + 0x82) = 0x120;
        *(s16 *)(a + 0x84) = 0xC0;
        *(s16 *)(a + 0x86) = 0x120;
        *(s16 *)(a + 0x58) = 0;
        *(s16 *)(a + 0x54) = 0;
        a[0x7B] = 0x22;
        f_SetActorAnimation(a, 0x22, 0);
        if (st[0x6C] == 0) {
            a[0x5E] = 0;
        } else {
            if (st[0x6C] == v) {
                k = 3;
            } else if (st[0x6B] == v) {
                k = 2;
            } else {
                a[0x5E] = 1;
                goto done;
            }
            a[0x5E] = k;
        }
    done:
        a[0x2B] = 0;
        a[4]++;
        break;
    case 1:
        switch (a[0x5E]) {
        case 0:
            f_UpdatePigTribeResidentBeforeClownStatue(a);
            break;
        case 1:
            f_UpdatePigTribeResidentBeforeWellLid(a);
            break;
        case 2:
            f_UpdatePigTribeResidentAfterWellLid(a);
            break;
        case 3:
            f_UpdatePigTribeResidentAfterClownStatue(a);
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

s32 func_80129B38(void) {
    f_ClearBackItem();
    func_801178E4(*((s32 *)g_CurrentScriptActor_s8Array));
    return 1;
}

s32 func_80129B68(u8 *a) {
    switch (a[0x78]) {
    case 0:
        f_SetActorAnimation(a, 0x2E, 4);
        PTR_AT(a, 0x14)[5] = 1;
        a[0x78]++;
        break;
    case 1:
        if (PTR_AT(a, 0x14)[5] == 2) {
            return 1;
        }
        break;
    }
    return 0;
}

s32 func_80129BF4(void *arg0) {
    S16_AT(arg0, 0x40) = 1;
    D_800BF860 = arg0;
    return 1;
}

s32 func_80129C0C(void *arg0) {
    S8_AT(VOIDP_AT(arg0, 0x14), 4) = 3;
    return 1;
}

extern u8 D_80131B48[];
extern u8 D_801359FC[];
extern u8 D_80135A24[];
extern s16 g_Tomba_yaw;
void func_80129C20(u8 *a)
{
    u8 *g;
    u8 *e = g_CameraState_u8Array;

    switch (a[4]) {
    case 0:
        g = g_FileTable;
        if (f_InitializeMultiPartActorModel(a, 0xF, *(s32 *)(g + 0x94), D_80131B48) != 0) {
            break;
        }
        *(s32 *)(a + 0x3C) = *(s32 *)(g + 0x38);
        f_InitializeActorScript(a, D_8014005C_u8Array, D_801359FC);
        f_SetActorAnimation(a, 0x15, 0);
        *(s16 *)(a + 0x56) = 0x140;
        a[0xB] = 0x40;
        a[0] = 9;
        *(s16 *)(a + 0x80) = 0xBE;
        *(s16 *)(a + 0x82) = 0x17C;
        *(s16 *)(a + 0x84) = 0x8C;
        *(s16 *)(a + 0x86) = 0x104;
        a[0x70] = 1;
        a[0x2B] = 0;
        a[0x5E] = 0;
        *(s16 *)(a + 0x54) = 0;
        *(s16 *)(a + 0x56) = 0x800;
        *(s16 *)(a + 0x58) = 0;
        a[4]++;
        break;
    case 1:
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        f_RunActorScriptInterpreter(a);
        switch (a[5]) {
        case 0:
            if (a[0x2B] == 3) {
                a[0] = 2;
                f_LoadActorScript(a, D_80135A24);
                a[5] = 1;
                a[6] = 0;
                a[0x70] = 1;
            }
            break;
        case 1:
            if (a[0x71] == 0xFF) {
                a[4] = 2;
            }
            if (a[0x5E] != 0) {
                f_AdvanceActorAnimationAndStoreCompletion(a);
            }
            switch (a[6]) {
            case 1:
                e[0x64] = 8;
                a[6]++;
                break;
            case 2:
                f_SetCameraFocusPosition(a + 0x2C);
                g_Tomba_yaw = ratan2(g_TombaZ_s8Array - *(s16 *)(a + 0x36), *(s16 *)(a + 0x2E) - g_TombaX_s8Array) & 0xFFF;
                break;
            }
            break;
        }
        a[0x2B] = 0;
        f_UpdateActorScaledOffsetModelTransforms(a);
        break;
    case 2:
        a[4] = 3;
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

s32 func_80129E88(s32 arg0) {
    s32 var_s0;

    var_s0 = 0;
    do {
        f_AdvanceActorAnimationAndStoreCompletion(arg0);
        var_s0 += 1;
    } while (var_s0 < 4);
    f_UpdateActorScaledOffsetModelTransforms(arg0);
    return 1;
}

s32 func_80129ED8(void *arg0) {
    S8_AT(arg0, 0x5E) = 1;
    return 1;
}

s32 func_80129EE8(void)
{
    u8 *a = g_SpawnedPickup;
    u8 *b = *(u8 **)(a + 0xC0);

    a[0xD] |= 4;
    b[0x3F] = 0xED;
    *(s16 *)(a + 0x62) = 0x10;
    return 1;
}

s32 func_80129F1C(void *arg0) {
    U8_AT(arg0, 6) = (u8) (U8_AT(arg0, 6) + 1);
    return 1;
}

s32 func_80129F34(u8 *a) {
    switch (a[0x78]) {
    case 0:
        S16_AT(a, 0x4A) = 0;
        S16_AT(a, 0x50) = 2;
        a[0x78]++;
    case 1:
        S16_AT(a, 0x4A) += S16_AT(a, 0x50);
        if (S16_AT(a, 0x4A) >= 0x10) {
            S16_AT(a, 0x4A) = 0x10;
            a[0x78] = 2;
        }
    case 2:
        S16_AT(a, 0x32) += S16_AT(a, 0x4A);
        if (S16_AT(a, 0x32) >= -0xA74) {
            S16_AT(a, 0x32) = -0xA74;
            f_PlaySoundEffect(3, 0, 0);
            return 1;
        }
        break;
    default:
        return 0;
    }
    return 0;
}

void f_LoadIceCandyOrTinyPigResponseScript(u8 *a);
void f_FinishIceCandyOrTinyPigResponse(void *arg0);
/* Lifecycle and mode dispatcher for the Circus interaction that accepts Ice Candy and tiny-pig/Pig Ball
 * items. */
void f_UpdateCircusIceCandyAndTinyPigActor(u8 *a)
{
    u8 *st;
    u8 c;
    s32 r;

    switch (a[4]) {
    case 0:
        func_80120004(a);
        if (!(g_PurifiedAreas & 0x80)) {
            r = f_InitializeMultiPartActorModel(a, 0xF, g_FileTableEntry22, D_80131618);
        } else {
            a[0xB] = 0x40;
            *(s16 *)(a + 0x80) = 0xC0;
            *(s16 *)(a + 0x82) = 0x180;
            *(s16 *)(a + 0x32) -= 0x19;
            r = f_InitializeMultiPartActorModel(a, 0xF, g_FileTableEntry22, D_80131690);
        }
        if (r != 0) {
            break;
        }
        *(s16 *)(a + 0x56) = 0xC80;
        f_InitializeActorScript(a, D_8014005C_u8Array, D_800A3CD0);
        f_SetActorAnimation(a, 0x17, 0);
        *(s16 *)(a + 0x60) = -1;
        *(s16 *)(a + 0x62) = 0;
        st = (u8 *)&g_GameState;
        c = st[0xC5];
        if (c == 0xFF) {
            if (st[0x2BA] != 0) {
                a[0x5E] = 4;
                if (st[0x2BA] >= 10) {
                    *(s16 *)(a + 0x62) = 1;
                }
            } else if (st[0xC6] == 0xFF) {
                a[0x5E] = 7;
                *(s16 *)(a + 0x40) = 0;
            } else if (st[0x1BF] == 0) {
                a[0x5E] = 5;
            } else {
                a[0x5E] = 6;
            }
        } else if (c & 2) {
            if (st[0x2BA] != 0) {
                a[0x5E] = 2;
                *(s16 *)(a + 0x62) = 1;
            } else if (st[0x1BA] == 0) {
                a[0x5E] = 1;
            } else {
                a[0x5E] = 3;
            }
        } else {
            a[0x5E] = 0;
            if (st[0x2BA] != 0) {
                *(s16 *)(a + 0x62) = 1;
            }
        }
        a[4]++;
        break;
    case 1:
        a[1] = 1;
        f_QueueClass2Or9ActorForRender(a);
        f_RunActorScriptInterpreter(a);
        f_AdvanceActorAnimationAndStoreCompletion(a);
        switch (a[5]) {
        case 0:
            if (a[0x5E] == 7) {
                f_UpdatePigBallItemInteraction(a);
            } else {
                f_HandlePigBallUsedItem(a);
            }
            break;
        case 1:
            f_LoadIceCandyOrTinyPigResponseScript(a);
            break;
        case 2:
            f_UpdateIceCandyAndTinyPigRewardSequence(a);
            break;
        case 3:
            f_FinishIceCandyOrTinyPigResponse(a);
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

extern u8 D_801360C4[];
extern u8 D_80135C34[];
/* Handles scripted interaction with the Pig Ball item target and selects resolved or unresolved dialogue. */
void f_UpdatePigBallItemInteraction(u8 *a) {
    switch (a[6]) {
    case 0xFF:
        a[0x2B] = 3;
    case 0:
        if (a[0x2B] == 3) {
            if (g_ScriptedInteractionMode == 0) {
                f_BeginScriptedInteractionAudio(1, 1);
            } else {
                f_SetActorAnimationIfChanged(a, 0x17, 4);
            }
            if (f_CompleteUseTheSeesawEventIfResolved() == 0) {
                f_LoadActorScript(a, D_801360C4);
                a[0x70] = 1;
                a[5] = 3;
            } else {
                f_LoadActorScript(a, D_80135C34);
                a[0x70] = 1;
                a[5] = 1;
            }
        } else if (--S16_AT(a, 0x40) <= 0) {
            f_SetActorAnimationIfChanged(a, 0x29, 4);
            S16_AT(a, 0x40) = 5;
            a[7] = 0;
            S16_AT(a, 0x42) = 0;
            a[0xBF] = 1;
            a[6]++;
        }
        break;
    case 1:
        if (a[7] == 0 && --S16_AT(a, 0x42) <= 0) {
            if ((s16)func_80127358(a, a[0x40]) != 0) {
                if (--S16_AT(a, 0x40) == 0) {
                    a[0xBF] = 2;
                    a[7]++;
                } else {
                    S16_AT(a, 0x42) = 0x10;
                }
            } else {
                S16_AT(a, 0x42) = 0;
            }
        }
        if (a[0x2B] == 3) {
            f_BeginScriptedInteractionAudio(1, 1);
            a[0xBF] = 3;
            a[6]++;
            S16_AT(a, 0x40) = 5 - S16_AT(a, 0x40);
        }
        break;
    case 2:
        if (S16_AT(a, 0x40) == 0) {
            a[0xBF] = 0;
            a[6] = 0xFF;
        }
        break;
    }
}

extern u8 D_800BFB2A;
extern u8 g_PigBallMinifiedPig;
/* Advances response states for Ice Candy collection/delivery, tiny-pig delivery, and the final minified-pig
 * result. */
void f_UpdateIceCandyAndTinyPigRewardSequence(u8 *a) {
    u8 *g;
    u8 *q;
    if (a[0x71] == 0xFF) {
        switch (a[0x5E]) {
        case 0:
            { u8 *h = (u8 *)&g_GameState;
            h[0xC5] |= 2; }
        case 2:
            a[0x5E]++;
            break;
        case 8:
            if (D_800BFB2A != 0) {
                a[0x5E] = 4;
                break;
            }
        case 4:
        case 7:
            g = (u8 *)&g_GameState;
            if (g[0xC6] == 0xFF) {
                a[0x5E] = 7;
                S16_AT(a, 0x40) = 0x3C;
                a[6] = 0;
            } else if (g[0x1BF] == 0) {
                a[0x5E] = 5;
            } else {
                a[0x5E] = 6;
            }
            break;
        case 9:
            g_PigBallMinifiedPig = 1;
            a[4] = 3;
            break;
        }
        a[5] = 0;
    }
    if (a[0x5E] == 9) {
        q = g_CameraState_u8Array;
        switch (a[6]) {
        case 1:
            a[0x5F] = 1;
            a[6]++;
            q[0x64] = 8;
            break;
        case 3:
            S16_AT(a, 0x40) = 5;
            S16_AT(a, 0x42) = 0;
            a[0xBF] = 1;
            a[6]++;
        case 4:
            if (--S16_AT(a, 0x42) <= 0) {
                if ((s16)func_80127358(a, a[0x40]) != 0) {
                    if (--S16_AT(a, 0x40) == 0) {
                        a[0xBF] = 2;
                        a[6]++;
                    } else {
                        S16_AT(a, 0x42) = 0x10;
                    }
                } else {
                    S16_AT(a, 0x42) = 0;
                }
            }
            break;
        case 6:
            S16_AT(a, 0x40) = 5;
            a[0xBF] = 3;
            a[6]++;
        case 7:
            if (S16_AT(a, 0x40) == 0) {
                a[0xBF] = 4;
                a[6]++;
            }
            break;
        }
        if (a[0x5F] != 0) {
            f_SetCameraFocusPosition(a + 0x2C);
            g_Tomba_yaw = ratan2(g_TombaZ_s8Array - S16_AT(a, 0x36), S16_AT(a, 0x2E) - g_TombaX_s8Array) & 0xFFF;
        }
    }
}

extern u8 D_801360BC[];
extern u8 D_80135BCC[];
extern u8 D_80135C2C[];
s32 f_AcceptPigBallUsedItem(u8 *p);
u8 *f_SpawnAreaLinkedItemPickupActor();
s32 f_CompleteUseTheSeesawEventIfResolved(void);
/* Validates the currently used Pig Ball item, spawns its linked pickup actor, and selects the next response
 * script. */
void f_HandlePigBallUsedItem(u8 *a)
{
    s8 flag = 0;
    u8 *g;
    u8 *r;

    switch (a[0x2B]) {
    case 2:
        g = g_SceneState;
        if (g[2] != 1) {
            break;
        }
        if (f_AcceptPigBallUsedItem(a) == 0) {
            break;
        }
        r = f_SpawnAreaLinkedItemPickupActor(a, g[3]);
        *(u8 **)(g + 0x3C) = r;
        if (r != 0) {
            r[0x5E] = 0;
        }
        flag = 1;
    case 3:
        if (f_CompleteUseTheSeesawEventIfResolved() == 0) {
            f_LoadActorScript(a, D_801360BC);
            a[0x70] = 1;
            a[5] = 3;
        } else {
            if (flag) {
                f_LoadActorScript(a, D_80135BCC);
            } else {
                f_LoadActorScript(a, D_80135C2C);
            }
            a[0x70] = 1;
            a[5] = 1;
        }
        break;
    }
}

extern void *D_80136154[];
/* Loads the response script indexed by the current Ice Candy/tiny-pig behavior mode. */
void f_LoadIceCandyOrTinyPigResponseScript(u8 *a)
{
    if (a[0x71] == 0xFF) {
        f_LoadActorScript(a, D_80136154[a[0x5E]]);
        a[0x70] = 1;
        a[5] = 2;
    }
}

/* Returns the Ice Candy/tiny-pig interaction actor to its idle phase after a response script. */
void f_FinishIceCandyOrTinyPigResponse(void *arg0) {
    if (U8_AT(arg0, 0x71) == 0xFF) {
        S8_AT(arg0, 5) = 0;
    }
}

s32 func_8012A90C(void *arg0) {
    if (S16_AT(arg0, 0x62) != 0) {
        S16_AT(arg0, 0x62) = 0;
        return 3;
    }
    return 2;
}

/* Marks Collect Ice Candy active when candy is owned and returns the next scripted phase code. */
s32 f_AdvanceIceCandyCollectionState(u8 *p)
{
    u8 *g = (u8 *)&g_GameState;

    if (g[0x2BA] != 0) {
        g[0xC5] |= 2;
        p[0x5E] = 3;
        return 3;
    }
    return 2;
}

/* Adds the held Ice Candy quantity to delivered progress, removes item 0x76 silently, and selects the
 * completion phase at 30 delivered units. */
s32 f_DeliverIceCandyInventory(u8 *a)
{
    u8 *g = (u8 *)&g_GameState;

    g[0x1BA] += 1 + g[0x2BA];
    f_RemoveItemWithoutMessage(0x76, g[0x2BA]);
    if (g[0x1BA] >= 0x1E) {
        a[0x5E] = 4;
        return 3;
    }
    return 2;
}

s32 func_8012A9DC(void)
{
    if (D_800BFB2A < 10) {
        return 3;
    }
    f_RemoveItemWithoutMessage(0x76, 10);
    f_QueueResourceMessage(0x5D, 0x41);
    return 2;
}

/* Increments the tiny-pig delivery count and switches to the final sequence when the fifth pig is delivered. */
s32 f_RecordTinyPigDelivery(u8 *p)
{
    u8 *g = (u8 *)&g_GameState;

    if (++g[0x1BF] == 5) {
        p[0] = 2;
        p[0x5F] = 0;
        p[0x5E] = 9;
        p[6] = 0;
        return 3;
    }
    return 2;
}

void func_8012C60C();
/* Accepts LastUsedItem IDs 0x40 through 0x44 as Pig Ball items and stores the accepted item ID for later
 * restoration. */
s32 f_AcceptPigBallUsedItem(u8 *p)
{
    u8 *s = g_SceneState;
    s32 v = s[3];

    if (v < 0x45) {
        if (v >= 0x40) {
            *(s16 *)(p + 0x60) = s[3];
            if (f_CompleteUseTheSeesawEventIfResolved()) {
                p[0x5E] = 8;
            }
            return 1;
        }
    }
    *(s16 *)(p + 0x60) = -1;
    return 0;
}

/* Returns a previously stored Pig Ball item without a message and clears the stored item ID. */
s32 f_ReturnStoredPigBallItem(void *arg0) {
    s16 temp_a0;
    s32 var_v0;

    temp_a0 = S16_AT(arg0, 0x60);
    var_v0 = 2;
    if (temp_a0 != -1) {
        f_AddItemWithoutMessage(temp_a0, 1);
        S16_AT(arg0, 0x60) = -1;
        var_v0 = 3;
    }
    return var_v0;
}

s32 func_8012AB2C(void *arg0) {
    U8_AT(arg0, 6) = (u8) (U8_AT(arg0, 6) + 1);
    return 1;
}

s32 func_8012AB44(void *arg0) {
    return U8_AT(arg0, 0xBF) == S16_AT(arg0, 0x72);
}

/* Advances the all-five-tiny-pigs state from five to six and returns the scripted phase code. */
s32 f_CompleteTinyPigDeliverySequence(void)
{
    u8 *g = (u8 *)&g_GameState;

    if (g[0x1BF] == 5) {
        g[0x1BF]++;
        return 3;
    }
    return 2;
}

void func_8012AB88(u8 *a, void *b) {
    switch (a[5]) {
    case 0:
        S16_AT(a, 0x4A) = -0x2800;
        a[5] = 1;
        S16_AT(a, 0x50) = 0x200;
        f_SetPickupWhiteTintEnabled(a, b);
        a[0xB] = 0x10;
        break;
    case 1:
        S32_AT(a, 0x30) += S16_AT(a, 0x4A) << 8;
        U16_AT(a, 0x4A) += U16_AT(a, 0x50);
        if (S16_AT(a, 0x4A) > 0) {
            a[0] = 1;
            a[5]++;
        }
        break;
    case 2:
        S32_AT(a, 0x30) += S16_AT(a, 0x4A) << 8;
        if (S16_AT(a, 0x4A) < 0x3000) {
            U16_AT(a, 0x4A) += U16_AT(a, 0x50);
        }
        if (a[0x29] == 0 && f_TestCircusActorGroundContact(a) == 0) {
            break;
        }
        S16_AT(a, 0x4A) = 0;
        a[5]++;
        break;
    }
    f_UpdatePickupBlinkRenderFlag(a, b);
}

/* Initializes item 0x26 as the Circus bridge Triangle Gear reward, attached to its linked mechanism until
 * released. */
void f_InitializeTriangleGearRewardActor(u8 *a)
{
    u8 *o;

    S32_AT(a, 0x3C) = g_FileTableEntry10_s32;
    f_StartActorTimedFrameSequence(a, D_8013FF68, 5);
    a[0xD] = 0;
    S16_AT(a, 0x5C) = 0;
    S16_AT(a, 0x5A) = 0;
    a[0x47] = 0;
    a[8] = 0;
    a[0xB] = 0x10;
    S16_AT(a, 0x80) = 0x28;
    S16_AT(a, 0x82) = 0x50;
    S16_AT(a, 0x86) = 0x50;
    S16_AT(a, 0x84) = 0x28;
    if (D_800BF9D6 >= 8) {
        a[0] = 1;
        S16_AT(a, 0x2E) = 0x1740;
        S16_AT(a, 0x32) = -0xCA8;
        S16_AT(a, 0x36) = 0x2EB8;
        a[5] = 10;
    } else {
        o = PTR_AT(a, 0x10);
        a[0] = 2;
        S16_AT(a, 0x2E) = U16_AT(o, 0xAC) + ((S16_AT(o, 0x98) * 5) >> 8);
        S16_AT(a, 0x32) = U16_AT(o, 0xB0) + ((S16_AT(o, 0x9E) * 5) >> 8);
        S16_AT(a, 0x36) = U16_AT(o, 0xB4) + ((S16_AT(o, 0xA4) * 5) >> 8);
        a[5] = 0;
    }
    S16_AT(a, 0x68) = 0x26;
    f_SetPickupWhiteTintEnabled(a, 0);
}

extern u8 D_801361D8[];
/* Moves the Triangle Gear reward into place, controls its camera presentation, and advances Circus
 * bridge/gear progress to nine. */
void f_UpdateTriangleGearRewardPresentation(u8 *a)
{
    u8 *p;

    switch (a[5]) {
    case 0:
        p = *(u8 **)(a + 0x10);
        a[1] = p[1];
        if (a[1] != 0) {
            f_QueueClass5ActorForRender(a);
            *(s16 *)(a + 0x2E) = *(u16 *)(p + 0xAC) + ((*(s16 *)(p + 0x98) * 5) >> 8);
            *(s16 *)(a + 0x32) = *(u16 *)(p + 0xB0) + ((*(s16 *)(p + 0x9E) * 5) >> 8);
            *(s16 *)(a + 0x36) = *(u16 *)(p + 0xB4) + ((*(s16 *)(p + 0xA4) * 5) >> 8);
        }
        break;
    case 1:
        {
        u8 *q = g_CameraState_u8Array;
        q[0x64] = 7;
        f_SetCameraFocusPosition(D_1F8000DC);
        f_StartCameraTransformInterpolation(q, D_801361D8, 0x40);
        }
        *(s16 *)(a + 0x2E) = 0x1740;
        *(s16 *)(a + 0x32) = -0xCA8;
        *(s16 *)(a + 0x36) = 0x2EB8;
        a[5]++;
        break;
    case 2:
        f_TestAndQueueActorForRender(a);
        if (f_UpdateCameraTransformInterpolation(g_CameraState_u8Array) == 1) {
            *(s16 *)(a + 0x40) = 0x2D;
            a[5]++;
        }
        break;
    case 3:
        f_TestAndQueueActorForRender(a);
        if (--*(s16 *)(a + 0x40) == 0) {
            a[0] = 1;
            f_RestorePreviousCameraMode(a);
            f_EndScriptedInteractionAudio();
            D_800BF9D6 = 9;
            a[5] = 10;
        }
        break;
    case 10:
        f_TestAndQueueActorForRender(a);
        break;
    }
    f_UpdatePickupBlinkRenderFlag(a, 0);
}

/* Animates the Earth Pig Bag reward after clown-statue destruction and advances its persistent progress to
 * ten. */
void f_UpdateEarthPigBagRewardPresentation(u8 *a) {
    u8 *e = g_CameraState_u8Array;
    u8 *g;
    s16 y;
    switch (a[5]) {
    case 0:
        e[0x64] = 8;
        S16_AT(a, 0x50) = 0x140;
        S16_AT(a, 0x4A) = 0;
        a[5]++;
    case 1:
        a[1] = 1;
        f_QueueClass5ActorForRender(a);
        S16_AT(a, 0x4A) += S16_AT(a, 0x50);
        if (S16_AT(a, 0x4A) >= 0x1800) {
            S16_AT(a, 0x4A) = 0x1800;
        }
        S32_AT(a, 0x30) += S16_AT(a, 0x4A) << 8;
        if (S16_AT(a, 0x32) >= -0x9C4) {
            S16_AT(a, 0x40) = 0;
            a[5]++;
        }
        y = S16_AT(a, 0x32);
        if (y < -0xABE) {
            if ((g_FrameCounter & 1) == 0) {
                S16_AT(a, 0x32) = y + 0x64;
                f_SpawnTransientEffectAtFixedPosition(0x2C, a + 0x2C, -0x14);
                S16_AT(a, 0x32) -= 0x64;
            }
            f_SetCameraFocusPosition(a + 0x2C);
        }
        break;
    case 2:
        if (++S16_AT(a, 0x40) >= 0x1E) {
            S16_AT(a, 0x2E) = 0x179F;
            S16_AT(a, 0x32) = -0x5BE;
            S16_AT(a, 0x36) = 0x315B;
            a[0] = 1;
            a[5] = 0xA;
            a[0x28] |= 0x80;
            D_800BFA29 = 0xA;
        }
        break;
    case 0xA:
        g = g_SceneState;
        if (g[0xE] == 0 || g[0xF] != 0xC) return;
        f_TestAndQueueActorForRender(a);
        break;
    }
    if (a[1] != 0) {
        f_UpdateActorUnscaledModelTransforms(a);
    }
}

/* Lifecycle wrapper for the Triangle Gear (reward type 0) and Earth Pig Bag (reward type 1), including grant
 * and event completion.\n\nEvent ownership atlas: starts 0x29 Capture Evil Earth Pig!; completes 0x24 Use the
 * Seesaw!. */
void f_UpdateCircusQuestRewardActor(u8 *a)
{
    switch (a[4]) {
    case 0:
        switch (a[3]) {
        case 0:
            f_InitializeTriangleGearRewardActor(a);
            break;
        case 1:
            if (f_InitializeSinglePartActorModel(a, 0xC, 0x1F) != 0) {
                break;
            }
            *(s16 *)(a + 0x80) = 0x64;
            *(s16 *)(a + 0x82) = 0xC8;
            *(s16 *)(a + 0x86) = 0xC8;
            *(s16 *)(a + 0x84) = 0x64;
            *(s16 *)(a + 0x58) = 0;
            *(s16 *)(a + 0x56) = 0;
            *(s16 *)(a + 0x54) = 0;
            if (D_800BFA29 >= 0xA) {
                a[5] = 0xA;
                a[0] = 1;
                *(s16 *)(a + 0x56) = 0x800;
                a[0x28] |= 0x80;
            } else {
                *(s16 *)(a + 0x56) = 0x9C4;
                a[0] = 2;
                *(s16 *)(a + 0x2E) = 0x1568;
                *(s16 *)(a + 0x32) = -0x101A;
                *(s16 *)(a + 0x36) = 0x34B2;
                a[5] = 0;
            }
            *(s16 *)(a + 0x68) = 0x1A;
            break;
        }
        a[4]++;
        break;
    case 1:
        switch (a[3]) {
        case 0:
            f_UpdateTriangleGearRewardPresentation(a);
            break;
        case 1:
            f_UpdateEarthPigBagRewardPresentation(a);
            break;
        }
        break;
    case 2:
        switch (a[3]) {
        case 0:
            D_800BF9D6 = 0xA;
            f_UpdateEvent(0x24);
            f_GrantNonGemPickupReward(a);
            a[4] = 3;
            break;
        case 1:
            switch (a[6]) {
            case 0:
                a[6] = 1;
                f_StartEvent(0x29);
                D_800BFA29 = 0xB;
                f_GrantNonGemPickupReward(a);
                g_ScriptedInteractionMode = 2;
                break;
            case 1:
                if (f_IsEventPresentationComplete()) {
                    g_ScriptedInteractionMode = 0;
                    a[4] = 3;
                }
                break;
            }
            break;
        }
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void f_UpdateCircusQuestRewardActor();
u8 *func_8012B3FC(void *a0)
{
    u8 *r = f_AllocateActor(a0, 0, 5, 3);

    if (r == 0) {
        return 0;
    }
    r[3] = 0;
    *(void **)(r + 0x1C) = f_UpdateCircusQuestRewardActor;
    *(void **)(r + 0x10) = a0;
    return r;
}

u8 *func_8012B44C(void)
{
    u8 *r = f_AllocateActor(0, 1, 5, 3);

    if (r == 0) {
        return 0;
    }
    r[3] = 1;
    *(void **)(r + 0x1C) = f_UpdateCircusQuestRewardActor;
    *(void **)(r + 0x10) = 0;
    return r;
}

extern const s16 D_801361E4[];
extern const s16 D_801361EA[];
extern const s16 D_801361F0[];
/* Updates a linked Circus quest object as it is released, thrown toward a reward-type target, bounced, and
 * camera-tracked. */
void f_UpdateCircusThrownQuestObject(u8 *a)
{
    s16 dx;
    s16 dz;
    s16 d;
    s32 t;
    s32 i;
    s32 tx, tz;
    s32 ex, ez;
    const s16 *p;
    u8 *m;
    s16 ang;

    m = PTR_AT(a, 0x10);
    switch (a[5]) {
    case 0:
        f_TestAndQueueActorForRender(a);
        switch (a[6]) {
        case 0:
            S16_AT(a, 0x64) = U16_AT(m, 0x36) - U16_AT(a, 0x36);
            a[6]++;
            break;
        case 1:
            if (m[5] == 0) {
                break;
            }
            ang = S16_AT(PTR_AT(m, 0xC4), 0xC);
            U16_AT(a, 0x32) = U16_AT(m, 0x32) - U16_AT(a, 0x86) - (rsin(ang) * S16_AT(a, 0x64) >> 12);
            U16_AT(a, 0x36) = U16_AT(m, 0x36) - (rcos(ang) * S16_AT(a, 0x64) >> 12);
            if (m[5] < 2) {
                break;
            }
            f_PlaySoundEffect(0xF, 0, 0);
            {
                const s16 *q = &D_801361E4[m[3] * 3];
                dz = q[2] - U16_AT(a, 0x36);
                dx = q[0] - U16_AT(a, 0x2E);
                S16_AT(a, 0x56) = -ratan2(dz, dx);
                S16_AT(a, 0x48) = rcos(S16_AT(a, 0x56)) >> 4;
                S16_AT(a, 0x4C) = -rsin(S16_AT(a, 0x56)) >> 4;
                d = SquareRoot0(dx * dx + dz * dz);
                t = (u16)q[1] - U16_AT(a, 0x32);
                S16_AT(a, 0x4A) = -rsin(-ratan2((s16)t, d)) >> 4;
            }
            if (m[3] == 0) {
                S16_AT(a, 0x60) = -0x3A00;
                S16_AT(a, 0x62) = 0x1E0;
                S16_AT(a, 0x52) = 0x60;
                S16_AT(a, 0x44) = 0x740;
                a[5] = 1;
            } else {
                S16_AT(a, 0x60) = -0x2800;
                S16_AT(a, 0x62) = 0x1E0;
                S16_AT(a, 0x52) = 0x60;
                S16_AT(a, 0x44) = 0x1000;
                a[5] = 2;
            }
            f_BeginScriptedInteractionAudio(1, 1);
            f_SetCameraMode(8);
            f_SetCameraFocusPosition(a + 0x2C);
            a[6] = 0;
            break;
        }
        return;
    case 1:
        a[1] = 1;
        f_QueueClass5ActorForRender(a);
        p = D_801361E4;
        switch (a[6]) {
        case 0:
            S32_AT(a, 0x2C) += S16_AT(a, 0x48) * S16_AT(a, 0x44);
            S32_AT(a, 0x34) += S16_AT(a, 0x4C) * S16_AT(a, 0x44);
            if (D_801361E4[0] >= S16_AT(a, 0x2E)) {
                U16_AT(a, 0x2E) = D_801361E4[0];
                U16_AT(a, 0x36) = p[2];
                a[6]++;
            }
        case 1:
            U16_AT(PTR_AT(a, 0xC0), 0xC) += U16_AT(a, 0x52);
            S32_AT(a, 0x30) += S16_AT(a, 0x4A) * S16_AT(a, 0x44);
            S16_AT(a, 0x60) += U16_AT(a, 0x62);
            if (S16_AT(a, 0x60) > 0x2800) {
                S16_AT(a, 0x60) = 0x2800;
            }
            S32_AT(a, 0x30) += S16_AT(a, 0x60) << 8;
            if (S16_AT(a, 0x60) >= 0 && p[1] <= S16_AT(a, 0x32)) {
                S16_AT(a, 0x32) = p[1];
                S16_AT(a, 0x60) = -0x1400;
                S16_AT(a, 0x44) = 0x200;
                a[6] = 2;
            }
            break;
        case 2:
        case 3:
            U16_AT(PTR_AT(a, 0xC0), 0xC) += U16_AT(a, 0x52);
            S32_AT(a, 0x2C) += S16_AT(a, 0x48) * S16_AT(a, 0x44);
            S32_AT(a, 0x34) += S16_AT(a, 0x4C) * S16_AT(a, 0x44);
            S16_AT(a, 0x60) += U16_AT(a, 0x62);
            S32_AT(a, 0x30) += S16_AT(a, 0x60) << 8;
            if (S16_AT(a, 0x60) >= 0 && p[1] <= S16_AT(a, 0x32)) {
                S16_AT(a, 0x32) = p[1];
                S16_AT(a, 0x60) = -0xE00;
                S16_AT(a, 0x52) = S16_AT(a, 0x52) >> 1;
                a[6]++;
                if (a[6] == 4) {
                    f_RestorePreviousCameraMode();
                    f_EndScriptedInteractionAudio();
                    a[0] = 1;
                    a[5] = 0;
                    a[0x5E] = 1;
                }
            }
            break;
        }
        break;
    case 2:
        a[1] = 1;
        f_QueueClass5ActorForRender(a);
        U16_AT(PTR_AT(a, 0xC0), 0xC) += U16_AT(a, 0x52);
        S32_AT(a, 0x2C) += S16_AT(a, 0x48) * S16_AT(a, 0x44);
        S32_AT(a, 0x34) += S16_AT(a, 0x4C) * S16_AT(a, 0x44);
        p = D_801361EA;
        S32_AT(a, 0x30) += S16_AT(a, 0x4A) * S16_AT(a, 0x44);
        S16_AT(a, 0x60) += U16_AT(a, 0x62);
        S32_AT(a, 0x30) += S16_AT(a, 0x60) << 8;
        {
            const s16 *q = p - 3;
            if (S16_AT(a, 0x2E) <= q[m[3] * 3]) {
                u8 *g = (u8 *)&g_GameState;
                if (g[0x166] == 7) {
                    g[0x166] = 8;
                }
                U16_AT(a, 0x2E) = q[m[3] * 3];
                i = m[3] * 3 + 2;
                { s32 ex2, ez2; register u16 z __asm__("$3") = q[i];
                U16_AT(a, 0x36) = z;
                ex2 = (s16)((u16)q[6] - U16_AT(a, 0x2E)); __asm__("" : "+r"(ex2));
                p += 3;
                ez2 = (s16)((u16)p[2] - z);
                { register s32 a1r __asm__("$5") = ex2; S16_AT(a, 0x56) = -ratan2(ez2, a1r); }
                S16_AT(a, 0x48) = rcos(S16_AT(a, 0x56)) >> 4;
                S16_AT(a, 0x4C) = -rsin(S16_AT(a, 0x56)) >> 4;
                d = SquareRoot0(ex2 * ex2 + ez2 * ez2);
                t = (u16)p[1] - U16_AT(a, 0x32);
                S16_AT(a, 0x4A) = -rsin(-ratan2((s16)t, d)) >> 4;
                }
                S16_AT(a, 0x60) = -0x1400;
                S16_AT(a, 0x62) = 0x1E0;
                S16_AT(a, 0x44) = 0x1800;
                a[5]++;
            }
        }
        if (D_800BF9D6 == 8) {
            return;
        }
        break;
    case 3:
        a[1] = 1;
        f_QueueClass5ActorForRender(a);
        p = D_801361F0;
        switch (a[6]) {
        case 0:
            U16_AT(PTR_AT(a, 0xC0), 0xC) += U16_AT(a, 0x52);
            S32_AT(a, 0x2C) += S16_AT(a, 0x48) * S16_AT(a, 0x44);
            S32_AT(a, 0x34) += S16_AT(a, 0x4C) * S16_AT(a, 0x44);
            S32_AT(a, 0x30) += S16_AT(a, 0x4A) * S16_AT(a, 0x44);
            S16_AT(a, 0x60) += U16_AT(a, 0x62);
            if (S16_AT(a, 0x60) > 0x2800) {
                S16_AT(a, 0x60) = 0x2800;
            }
            S32_AT(a, 0x30) += S16_AT(a, 0x60) << 8;
            if (p[1] <= S16_AT(a, 0x32)) {
                S16_AT(a, 0x32) = p[1];
                S16_AT(a, 0x60) = -0x1400;
                S16_AT(a, 0x44) = 0x200;
                a[6] = 1;
            }
            break;
        case 1:
        case 2:
            U16_AT(PTR_AT(a, 0xC0), 0xC) += U16_AT(a, 0x52);
            S32_AT(a, 0x2C) += S16_AT(a, 0x48) * S16_AT(a, 0x44);
            S32_AT(a, 0x34) += S16_AT(a, 0x4C) * S16_AT(a, 0x44);
            S16_AT(a, 0x60) += U16_AT(a, 0x62);
            S32_AT(a, 0x30) += S16_AT(a, 0x60) << 8;
            if (p[1] <= S16_AT(a, 0x32)) {
                S16_AT(a, 0x32) = p[1];
                S16_AT(a, 0x60) = -0xE00;
                S16_AT(a, 0x52) = S16_AT(a, 0x52) >> 1;
                a[6]++;
                if (a[6] == 3) {
                if (D_800BF9D6 != 8) {
                    f_RestorePreviousCameraMode();
                    f_EndScriptedInteractionAudio();
                }
                    a[0] = 1;
                    a[5] = 0;
                    a[0x5E] = 1;
                }
            }
            break;
        }
        if (D_800BF9D6 == 8) {
            return;
        }
        break;
    default:
        return;
    }
    f_SetCameraFocusPosition(a + 0x2C);
}

typedef struct { s32 x, y, z; } V3w;
s32 f_TestCircusActorForwardCollision(u8 *a);
/* Lifecycle controller for the Circus Closet Key prop/pickup across linked, thrown, grounded, and collected
 * states. */
void f_UpdateCircusClosetKeyActor(u8 *a)
{
    u8 *p;
    u8 *p_f;

    switch (a[4]) {
    case 0:
        f_InitializeSinglePartActorModel(a, 0xC, 0x27);
        a[0xD] = 0;
        a[0xB] = 0;
        *(s16 *)(a + 0x80) = 0x64;
        *(s16 *)(a + 0x82) = 0xC8;
        *(s16 *)(a + 0x84) = 0x64;
        *(s16 *)(a + 0x86) = 0xC8;
        *(s16 *)(a + 0x58) = 0;
        *(s16 *)(a + 0x56) = 0;
        *(s16 *)(a + 0x54) = 0;
        switch (a[3]) {
        case 0:
            a[0] = 1;
            a[0x5E] = 1;
            break;
        case 1:
            a[0] = 2;
            a[0x5E] = 0;
            break;
        case 3:
            a[0] = 2;
            a[0x5E] = 3;
            break;
        }
        a[3] = 0;
        a[4]++;
        break;
    case 1:
        if (g_InsideWeaponlessInterior != 0) {
            if (a[0x5E] == 3) {
                break;
            }
            if (D_800BFA45 & 1) {
                a[4] = 3;
                break;
            }
            if (a[0x5E] == 1) {
                *(s16 *)(a + 0x2E) = 0x2040;
                *(s16 *)(a + 0x32) = -0xA64;
                *(s16 *)(a + 0x36) = 0x1C69;
                a[6] = 0;
                a[5] = 0;
            }
            break;
        }
        switch (a[0x5E]) {
        case 0:
            if (g_EventUseTheSeesaw != 0) {
                a[0] = 1;
                *(s16 *)(a + 0x56) = 0;
                *(s16 *)(*(u8 **)(a + 0xC0) + 0xC) = 0;
                a[0x5E] = 1;
                a[6] = 0;
                a[5] = 0;
                break;
            }
            p = *(u8 **)(a + 0x10);
            if ((a[1] = p[1]) != 0) {
                f_QueueClass5ActorForRender(a);
            }
            *(V3w *)(a + 0x2C) = *(V3w *)(p + 0x2C);
            *(s16 *)(a + 0x32) += 0xCC;
            *(s16 *)(a + 0x56) = *(s16 *)(p + 0x56);
            *(s16 *)(*(u8 **)(a + 0xC0) + 0xC) += *(s16 *)(p + 0x44) >> 5;
            break;
        case 1:
            f_TestAndQueueActorForRender(a);
            f_TestCircusActorForwardCollision(a);
            break;
        case 2:
            f_UpdateCircusThrownQuestObject(a);
            break;
        case 3:
            p_f = *(u8 **)(a + 0x10);
            if ((a[1] = p_f[1]) != 0) {
                f_QueueClass5ActorForRender(a);
            }
            *(V3w *)(a + 0x2C) = *(V3w *)(p_f + 0x2C);
            *(s16 *)(a + 0x32) += 0xF5;
            *(s16 *)(a + 0x56) = *(s16 *)(p_f + 0x56);
            *(s16 *)(*(u8 **)(a + 0xC0) + 0xC) += *(s16 *)(p_f + 0x44) >> 5;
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

u8 *func_8012C104(void *a0, u8 a1)
{
    u8 *r = f_AllocateActor(a0, 1, 5, 5);

    if (r == 0) {
        return 0;
    }
    r[3] = a1;
    *(void **)(r + 0x1C) = f_UpdateCircusClosetKeyActor;
    *(void **)(r + 0x10) = a0;
    r[0x28] |= 0x80;
    return r;
}

typedef struct { s16 x, y, z; } Vec_c16c;
extern Vec_c16c D_801361F8[];
void func_8012C16C(u8 *a)
{
    s32 v;

    switch (a[5]) {
    case 0:
        *(s16 *)(a + 0x2E) = 0x23BE;
        *(s16 *)(a + 0x32) = -0x9F6;
        *(s16 *)(a + 0x36) = 0x2C94;
        a[5]++;
    case 1:
        v = a[0xBF];
        if (v == 0) {
            f_TestCircusActorForwardCollision(a);
        } else if (v == 2) {
            a[5]++;
        }
        break;
    case 2:
        f_PlaySoundEffect(0x89, 0, 0);
        a[5]++;
    case 3:
        if (!(g_FrameCounter & 3)) {
            if (++*(s16 *)(a + 0xE) >= 0xD) {
                *(s16 *)(a + 0xE) = 0;
                a[5] = 4;
            }
            *(s16 *)(*(u8 **)(a + 0xC0) + 0x38) = D_801361F8[*(s16 *)(a + 0xE)].x;
            *(s16 *)(*(u8 **)(a + 0xC0) + 0x3A) = D_801361F8[*(s16 *)(a + 0xE)].y;
            *(s16 *)(*(u8 **)(a + 0xC0) + 0x3C) = D_801361F8[*(s16 *)(a + 0xE)].z;
        }
        break;
    case 4:
        if (g_ScriptedInteractionMode == 0) {
            a[0] = 1;
            a[0xBF] = 0;
            a[5]++;
        }
        break;
    case 5:
        if (g_InsideWeaponlessInterior != 0) {
            a[4] = 3;
        }
        break;
    }
}

void func_8012C340(u8 *a) {
    u8 *b = PTR_AT(a, 0x10);
    s16 dx;
    s16 dz;
    s16 d;
    s32 t;
    switch (a[5]) {
    case 0:
        S16_AT(a, 0x2E) = (S32_AT(PTR_AT(b, 0xD0), 0x2C) + S32_AT(PTR_AT(b, 0xDC), 0x2C)) / 2;
        S16_AT(a, 0x32) = (S32_AT(PTR_AT(b, 0xD0), 0x30) + S32_AT(PTR_AT(b, 0xDC), 0x30)) / 2;
        S16_AT(a, 0x36) = (S32_AT(PTR_AT(b, 0xD0), 0x34) + S32_AT(PTR_AT(b, 0xDC), 0x34)) / 2;
        break;
    case 1:
        f_PlaySoundEffect(0xF, 0xA, 0);
        dz = 0x2C94 - U16_AT(a, 0x36);
        dx = 0x23BE - U16_AT(a, 0x2E);
        S16_AT(a, 0x56) = -ratan2(dz, dx);
        S16_AT(a, 0x48) = rcos(S16_AT(a, 0x56)) >> 4;
        S16_AT(a, 0x4C) = -rsin(S16_AT(a, 0x56)) >> 4;
        d = SquareRoot0(dx * dx + dz * dz);
        t = -0x9F6 - U16_AT(a, 0x32);
        S16_AT(a, 0x4A) = -rsin(-ratan2((s16)t, d)) >> 4;
        S16_AT(a, 0x60) = -0x2400;
        S16_AT(a, 0x62) = 0x1E0;
        S16_AT(a, 0x52) = 0x60;
        S16_AT(a, 0x44) = 0x1680;
        a[5]++;
        break;
    case 2:
        S32_AT(a, 0x34) += S16_AT(a, 0x4C) * S16_AT(a, 0x44);
        S32_AT(a, 0x2C) += S16_AT(a, 0x48) * S16_AT(a, 0x44);
        if (S16_AT(a, 0x36) < 0x2C95) {
            S16_AT(a, 0x2E) = 0x23BE;
            S16_AT(a, 0x36) = 0x2C94;
        }
        S32_AT(a, 0x30) += S16_AT(a, 0x4A) * S16_AT(a, 0x44);
        S16_AT(a, 0x60) += U16_AT(a, 0x62);
        if (S16_AT(a, 0x60) > 0x2800) {
            S16_AT(a, 0x60) = 0x2800;
        }
        S32_AT(a, 0x30) += S16_AT(a, 0x60) << 8;
        if (S16_AT(a, 0x32) >= -0x9F6) {
            f_PlaySoundEffect(0x31, -0x14, 0);
            S16_AT(a, 0x32) = -0x9F6;
            a[0x5E] = 0;
            a[5] = 0;
        }
        break;
    }
}

void func_8012C60C(u8 *a)
{
    switch (a[4]) {
    case 0:
        if (f_InitializeSinglePartActorModel(a, 0xC, 0x28) != 0) {
            break;
        }
        *(s16 *)(a + 0x80) = 0x64;
        *(s16 *)(a + 0x82) = 0xC8;
        *(s16 *)(a + 0xE) = 0;
        a[0] = 1;
        *(s16 *)(a + 0x84) = 0x8C;
        *(s16 *)(a + 0x86) = 0x8C;
        *(s16 *)(a + 0x58) = 0;
        *(s16 *)(a + 0x56) = 0;
        *(s16 *)(a + 0x54) = 0;
        *(s16 *)(a + 0xE) = 0;
        a[4]++;
        break;
    case 1:
        if (g_InsideWeaponlessInterior != 0) {
            if (a[0x5E] != 0) {
                break;
            }
            if (g_EventLetsSeeTheClownCircus == 0xFF) {
                a[4] = 3;
            } else {
                a[5] = 0;
            }
            break;
        }
        switch (a[0x5E]) {
        case 0:
            func_8012C16C(a);
            break;
        case 1:
            func_8012C340(a);
            break;
        }
        if (f_TestAndQueueActorForRender(a)) {
            f_UpdateActorScaledModelTransforms(a);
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

u8 *func_8012C770(void *a0, u8 a1)
{
    u8 *r = f_AllocateActor(a0, 1, 5, 5);

    if (r == 0) {
        return 0;
    }
    r[3] = 1;
    r[0x5E] = a1;
    *(void **)(r + 0x1C) = func_8012C60C;
    *(void **)(r + 0x10) = a0;
    r[0x28] |= 0x80;
    return r;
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
extern void *g_UiPrimitiveCursor;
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
u32 *func_8012C7E0(u32 *f, u32 *ot, s32 n)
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
                    p->rgb2 = (c << 4) & 0xF0F0F0;
                    mode = (c >> 24) & 3;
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
                        if (sz[3] > sz[4]) {
                            b = sz[5];
                            if (b < sz[3]) {
                                b = sz[3];
                            }
                            e = b;
                        } else {
                            b = sz[5];
                            if (b < sz[4]) {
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

u32 *func_8012CAA8(u32 *f, u32 *ot, s32 n)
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
                        mode = (c >> 24) & 3;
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
                            if (a < sz[4]) {
                                a = sz[4];
                            }
                            b = sz[7];
                            if (b < sz[6]) {
                                b = sz[6];
                            }
                            if (b < a) {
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

extern s32 D_1F80008C_s32;
u32 *func_8012CDF4(u32 *f, u32 *ot, s32 n, s32 dp)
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
                            d0 = f_ApproximateVectorLength3D(((s16 *)f)[8] - g_TombaX_s8Array, ((s16 *)f)[9] - g_TombaY, ((s16 *)f)[10] - g_TombaZ_s8Array) * 2;
                            d1 = f_ApproximateVectorLength3D(((s16 *)f)[12] - g_TombaX_s8Array, ((s16 *)f)[13] - g_TombaY, ((s16 *)f)[11] - g_TombaZ_s8Array) * 2;
                            d2 = f_ApproximateVectorLength3D(((s16 *)f)[14] - g_TombaX_s8Array, ((s16 *)f)[15] - g_TombaY, ((s16 *)f)[16] - g_TombaZ_s8Array) * 2;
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

u32 *func_8012D2B4(u32 *f, u32 *ot, s32 n, s32 dp)
{
    s32 rgb;
    T2PolyGT4 *p = g_UiPrimitiveCursor;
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
                                d0 = f_ApproximateVectorLength3D(((s16 *)f)[10] - g_TombaX_s8Array, ((s16 *)f)[11] - g_TombaY, ((s16 *)f)[12] - g_TombaZ_s8Array) * 2;
                                d1 = f_ApproximateVectorLength3D(((s16 *)f)[14] - g_TombaX_s8Array, ((s16 *)f)[15] - g_TombaY, ((s16 *)f)[13] - g_TombaZ_s8Array) * 2;
                                d2 = f_ApproximateVectorLength3D(((s16 *)f)[16] - g_TombaX_s8Array, ((s16 *)f)[17] - g_TombaY, ((s16 *)f)[18] - g_TombaZ_s8Array) * 2;
                                d3 = f_ApproximateVectorLength3D(((s16 *)f)[20] - g_TombaX_s8Array, ((s16 *)f)[21] - g_TombaY, ((s16 *)f)[19] - g_TombaZ_s8Array) * 2;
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
    g_UiPrimitiveCursor = p;
    return f;
}

typedef struct {
    s16 x, y, w, h;
} RECT16;
void func_8012D880(RECT16 *a) {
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
extern u8 g_EventMythicalTowerOfWisdom;
extern Mat g_ViewMatrix;
void func_8012DA14(u8 *a)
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
            func_8012D2B4(func_8012CDF4(m + 1, ot, w & 0xFFFF, 0), ot, w >> 16, 0);
        }
    } else {
        end = (u16 *)(a + 0x10 + a[6] * 2);
        tbl = *(u32 **)(a + 0xC);
        ot_f = g_RenderOrderingTables;
        for (; i < end; i++) {
            m_f = tbl + *i;
            w_f = *m_f;
            m_f = func_8012C7E0(m_f + 1, ot_f, w_f & 0xFF);
            w_f >>= 16;
            func_8012CAA8(m_f, ot_f, w_f & 0xFF);
        }
    }
}

extern s32 D_1F800080;
u32 *func_8012DBB4(u32 *f, u32 *ot, s32 n)
{
    s32 sz[3];
    T2PolyGT3 *p = g_UiPrimitiveCursor;
    u32 m = 0xFFF0F0F0;
    s32 *flg = &D_1F800080;
    s32 *otz = &D_1F800084;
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

extern s32 D_80143D2C;
u32 *func_8012DE60(u32 *f, u32 *ot, s32 n)
{
    s32 sz[4];
    T2PolyGT4 *p = g_UiPrimitiveCursor;
    u32 m = 0xFFF0F0F0;
    s32 *flg = &D_1F800080;
    s32 *otz = &D_1F800084;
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

extern s16 *D_1F80028C;
void func_8012E1A0(u32 *a0, void *a1)
{
    u32 *s1;
    s32 s0;
    u32 w;
    s16 *o;

    s1 = a0;
    a0 += 4;

    if (g_TimeStopped) {
        o = (s16 *)D_1F80028C;
        { s32 x = o[0x17]; s32 y = o[0x19]; s32 z = o[0x1B]; s0 = f_ApproximateVectorLength3D(x - g_TombaX_s8Array, y - g_TombaY, z - g_TombaZ_s8Array) << 1; }
        gte_ldfcdir(0, 0, 0);
        w = *s1;
        func_8012D2B4(func_8012CDF4(a0, a1, w & 0xFFFF, s0), a1, w >> 16, s0);
    } else {
        w = *s1;
        f_UpdateCircusLockerNpcActor(func_801311D0(a0, a1, w & 0xFFFF), a1, w >> 16);
    }
}

typedef struct {
    u8 x[8];
} S8;
extern S8 D_80136248[];
void func_8012E2A0(void)
{
    u32 i;

    if (g_TimeStopped) {
        for (i = 0; i < 5; i++) {
            func_8012D880(&D_80136248[i]);
        }
    }
}

typedef struct {
    s16 pad0;
    s16 x;
    s16 pad4[3];
    s16 z;
    s16 padC[10];
    s16 pitch;
    u16 yaw;
} Cam80123E1C;
extern Cam80123E1C g_Camera_Cam_2;
extern s32 D_800A3F90;
extern s32 D_800A3F94;
void func_8012E2F4(u8 *a) {
    s32 p[6];
    s32 ang;
    s32 s;
    s32 dx;
    s32 dz;
    s16 y;

    D_800A3F90 = 0x4B00;
    y = g_Camera_Cam_2.yaw;
    D_800A3F94 = 0x1C7;
    ang = (-y - D_800A3F94) & 0xFFF;

    p[0] = g_Camera_Cam_2.x;
    p[1] = g_Camera_Cam_2.z;
    p[2] = p[0] + ((rsin(ang) * D_800A3F90) >> 12);
    p[3] = p[1] + ((rcos(ang) * D_800A3F90) >> 12);
    ang = (D_800A3F94 - (s16)g_Camera_Cam_2.yaw) & 0xFFF;
    p[4] = p[0] + ((rsin(ang) * D_800A3F90) >> 12);
    p[5] = p[1] + ((rcos(ang) * D_800A3F90) >> 12);
    p[0] -= (rsin(-(s16)g_Camera_Cam_2.yaw) * 1600) >> 12;
    p[1] -= (rcos(-(s16)g_Camera_Cam_2.yaw) * 1600) >> 12;
    s = abs(rsin(g_Camera_Cam_2.pitch));
    dx = (rsin(-(s16)g_Camera_Cam_2.yaw) * s) >> 12;
    dz = (rcos(-(s16)g_Camera_Cam_2.yaw) * s) >> 12;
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
    func_8012E610(a, &p[0], &p[2], &p[4]);
}

extern s8 *g_FileTable_s8PtrArray_2[];
typedef struct { u8 pad[0x10]; u16 cells[1]; } GridCellList;
static inline void tri_span_e610(u8 *a, s32 y, s32 l, s32 r) {
    s32 x;
    s16 *p;
    s32 off;

    if (y >= 0 && y < S16_AT(a, 0xA)) {
        if (r >= S16_AT(a, 8)) r = S16_AT(a, 8) - 1;
        x = l;
        if (x < 0) x = 0;
        p = (s16 *)g_FileTable_s8PtrArray_2[8];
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
void func_8012E610(u8 *a, s32 *p0, s32 *p1, s32 *p2) {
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
        for (y = y0; y < y1; y++) { tri_span_e610(a, y, xl >> 16, xr >> 16); xl += sl1; xr += sl3; }
        for (; y <= y2; y++) { tri_span_e610(a, y, xl >> 16, xr >> 16); xl += sl2; xr += sl3; }
    } else {
        for (y = y0; y < y1; y++) { tri_span_e610(a, y, xl >> 16, xr >> 16); xr += sl1; xl += sl3; }
        for (; y <= y2; y++) { tri_span_e610(a, y, xl >> 16, xr >> 16); xl += sl3; xr += sl2; }
    }
}

extern u16 *g_FileTableEntry8;
void func_8012EB50(u8 *a)
{
    u16 *p = g_FileTableEntry8;
    u16 t;

    *(u16 **)(a + 0xC) = p;
    *(u16 *)(a + 8) = p[0];
    t = p[1];
    a[7] = 0;
    *(u16 *)(a + 0xA) = t;
}

extern s32 D_8013FF48[];
void func_8012EB7C(u8 *a, s32 *b) {
    s32 i;
    s32 j;
    s32 m;
    s32 d;
    s32 *v;
    u8 *p;

    switch (*(s32 *)(a + 4) & 0xF) {
    case 1:
        i = 0;
        break;
    case 2:
        i = 1;
        break;
    case 4:
        i = 2;
        break;
    case 8:
        i = 3;
        break;
    case 3:
        i = D_8013FF48[1] > D_8013FF48[0];
        break;
    case 5:
        i = (D_8013FF48[2] > D_8013FF48[0]) * 2;
        break;
    case 9:
        i = 0;
        if (D_8013FF48[3] > D_8013FF48[0]) {
            i = 3;
        }
        break;
    case 6:
        i = 1;
        if (D_8013FF48[2] > D_8013FF48[1]) {
            i = 2;
        }
        break;
    case 10:
        i = 1;
        if (D_8013FF48[3] > D_8013FF48[1]) {
            i = 3;
        }
        break;
    case 12:
        i = 2;
        if (D_8013FF48[3] > D_8013FF48[2]) {
            i = 3;
        }
        break;
    case 11:
        if (D_8013FF48[3] > D_8013FF48[0]) {
            i = 1;
            if (D_8013FF48[3] > D_8013FF48[1]) {
                i = 3;
            }
        } else {
            i = D_8013FF48[1] > D_8013FF48[0];
        }
        break;
    case 13:
        if (D_8013FF48[3] > D_8013FF48[0]) {
            i = 2;
            if (D_8013FF48[3] > D_8013FF48[2]) {
                i = 3;
            }
        } else {
            i = (D_8013FF48[2] > D_8013FF48[0]) * 2;
        }
        break;
    case 14:
        if (D_8013FF48[3] > D_8013FF48[1]) {
            i = 2;
            if (D_8013FF48[3] > D_8013FF48[2]) {
                i = 3;
            }
        } else {
            i = 1;
            if (D_8013FF48[2] > D_8013FF48[1]) {
                i = 2;
            }
        }
        break;
    case 7:
        if (D_8013FF48[2] > D_8013FF48[0]) {
            i = 1;
            if (D_8013FF48[2] > D_8013FF48[1]) {
                i = 2;
            }
        } else {
            i = D_8013FF48[1] > D_8013FF48[0];
        }
        break;
    case 15:
    default:
        m = D_8013FF48[0];
        i = 0;
        for (j = 1; j < 4; j++) {
            v = &D_8013FF48[j];
            if (m < *v) {
                i = j;
                m = *v;
            }
        }
        break;
    }
    m = D_8013FF48[i];
    p = a + i * 4;
    d = *(s16 *)(p + 0x20) * m;
    j = *(s16 *)(p + 0x22) * m;
    b[0] -= d;
    b[2] -= j;
}

typedef struct {
    u8 pad0[4];
    s32 flags;
    s16 a, b, c, d;
    s16 e[4][2];
    s16 n[4][2];
    u8 pad30[0];
} ColTri;
typedef struct {
    s32 x, y, z;
} V3_9da5;
typedef struct {
    u16 *list;
    u16 *grid;
    ColTri *tris;
} ColTable;
extern ColTable D_8013F718;
extern ColTable D_8013F724;
extern s32 D_8013FF58[];
extern s32 D_1F8001C8[];
s32 func_8012EE08(s32 *pos, s16 *off, s32 flag)
{
    s32 best = 0;
    s32 ret = best;
    s32 iter = 2;
    s32 n = best;
    s32 *v = D_1F8001C8;
    ColTable *t;
    ColTri *found[4];
    u16 *list;
    u16 *grid;
    ColTri *tris;
    ColTri *hit;
    ColTri *tri;
    u16 *q;
    u16 *p;
    u16 k;
    u16 cell;
    s32 m;
    s32 i, j, inside, d, y, x, z;
    s32 *e;
    s16 *pl;
    s32 w;

    if (g_InsideWeaponlessInterior == 0) {
        t = &D_8013F718;
    } else {
        t = &D_8013F724;
    }
    list = t->list;
    grid = t->grid;
    tris = t->tris;
    ((V3_9da5 *)v)->x = pos[0] + (off[0] << 16);
    v[1] = pos[1] + (off[1] << 16);
    v[2] = pos[2] + (off[2] << 16);
    while (iter-- > 0) {
        hit = NULL;
        x = ((s16 *)v)[1];
        z = ((s16 *)v)[5];
        x /= 512;
        z /= 512;
        cell = grid[(z << 6) + x];
        if (cell == 0xFFFF) {
            return 0;
        }
        if (list[cell] != 0xFFFF) {
            m = cell;
            do {
                k = list[m];
                tri = &tris[k];
                if (tri->flags & 0x8000) {
                    if (!(tri->flags & 0x100) || flag != 0) {
                        for (i = 0; i < n; i++) {
                            if (tri == found[i]) {
                                break;
                            }
                        }
                        if (i == n) {
                            j = 0;
                            inside = 0;
                            for (; j < 4; j++) {
                                d = (((s16 *)v)[1] - tri->e[j][0]) * tri->n[j][0] +
                                    (((s16 *)v)[5] - tri->e[j][1]) * tri->n[j][1];
                                D_8013FF58[j] = d;
                                if (d > 0) {
                                    goto out;
                                }
                            }
                            inside = 1;
                        out:
                            if (inside) {
                                s32 c1, c2, c3;

                                pl = &tri->a;
                                w = pl[3] << 12;
                    y = (tri->a * ((s16 *)v)[1] + pl[2] * ((s16 *)v)[5] + w) / -pl[1];
                                c1 = y <= best;
                                c2 = y >= ((s16 *)v)[3];
                                c3 = y <= ((s16 *)v)[3] + 0x80;
                                if (c1 && c2 && c3) {
                                    hit = tri;
                                    best = y;
                                    D_8013FF48[0] = D_8013FF58[0];
                                    D_8013FF48[1] = D_8013FF58[1];
                                    D_8013FF48[2] = D_8013FF58[2];
                                    D_8013FF48[3] = D_8013FF58[3];
                                }
                            }
                        }
                    }
                }
            } while (list[++m] != 0xFFFF);
        }
        if (hit == NULL) {
            break;
        }
        func_8012EB7C(hit, v);
        ret = 1;
        found[n++] = hit;
    }
    pos[0] = v[0] - (off[0] << 16);
    pos[2] = v[2] - (off[2] << 16);
    return ret;
}

s32 func_8012F1BC(s32 *pos, s16 *off, s16 flag)
{
    s32 fl = 0;
    s32 *v = D_1F8001C8;
    ColTable *t;
    u16 *list;
    u16 *grid;
    ColTri *tris;
    ColTri *hit;
    ColTri *tri;
    u32 k;
    u16 cell;
    s32 i;
    s32 j, inside, d, y, x, z, best;
    s16 *pl;
    s32 w;

    if (g_InsideWeaponlessInterior == 0) {
        t = &D_8013F718;
    } else {
        t = &D_8013F724;
    }
    list = t->list;
    grid = t->grid;
    tris = t->tris;
    ((V3_9da5 *)v)->x = pos[0] + (off[0] << 16);
    x = ((s16 *)v)[1];
    v[1] = pos[1] + (off[1] << 16);
    v[2] = pos[2] + (off[2] << 16);
    z = ((s16 *)v)[5];
    x /= 512;
    z /= 512;
    cell = grid[(z << 6) + x];
    if (cell == 0xFFFF) {
        g_GroundHeight = 0;
        return 0xFF;
    }
    best = 0;
    hit = (ColTri *)best;
    if (list[cell] != 0xFFFF) {
        i = cell;
        do {
            k = list[i];
            tri = &tris[k];
            if (!(tri->flags & 0x8800)) {
                j = 0;
                inside = 0;
                for (; j < 4; j++) {
                    d = (((s16 *)v)[1] - tri->e[j][0]) * tri->n[j][0] + (((s16 *)v)[5] - tri->e[j][1]) * tri->n[j][1];
                    D_8013FF58[j] = d;
                    if (d > 0) {
                        goto out;
                    }
                }
                inside = 1;
            out:
                if (inside) {
                    s32 c1, c2, c3;

                    pl = &tri->a;
                    w = pl[3] << 12;
                    y = (tri->a * ((s16 *)v)[1] + pl[2] * ((s16 *)v)[5] + w) / -pl[1];
                    c1 = y <= best;
                    c2 = y <= ((s16 *)v)[3];
                    c3 = ((s16 *)v)[3] - 0x100 < y;
                    if (c1 && c2 && c3 && !(fl & 0x2000)) {
                        hit = tri;
                        fl = tri->flags;
                        best = y;
                    }
                }
            }
        } while (list[++i] != 0xFFFF);
    }
    if (hit != NULL) {
        if (flag) {
            g_GroundFlags = *(u16 *)&hit->flags;
        }
        g_GroundHeight = best;
        ((s16 *)pos)[3] = best - off[1];
        return 1;
    }
    g_GroundHeight = 0;
    return 0;
}

s32 func_8012F480(s32 *pos, s16 *off)
{
    s32 *v = D_1F8001C8;
    ColTable *t;
    u16 *list;
    u16 *grid;
    ColTri *tris;
    ColTri *hit;
    ColTri *tri;
    u32 k;
    u16 cell;
    s32 i;
    s32 j, inside, d, y, x, z, best;
    s16 *pl;
    s32 w;

    if (g_InsideWeaponlessInterior == 0) {
        t = &D_8013F718;
    } else {
        t = &D_8013F724;
    }
    list = t->list;
    grid = t->grid;
    tris = t->tris;
    ((V3_9da5 *)v)->x = pos[0] + (off[0] << 16);
    x = ((s16 *)v)[1];
    v[1] = pos[1] + ((off[1] - 0x28) << 16);
    v[2] = pos[2] + (off[2] << 16);
    z = ((s16 *)v)[5];
    x /= 512;
    z /= 512;
    cell = grid[(z << 6) + x];
    if (cell == 0xFFFF) {
        g_GroundHeight = 0;
        return 0xFF;
    }
    best = 0;
    hit = (ColTri *)best;
    if (list[cell] != 0xFFFF) {
        i = cell;
        do {
            k = list[i];
            tri = &tris[k];
            j = 0;
            inside = 0;
            for (; j < 4; j++) {
                d = (((s16 *)v)[1] - tri->e[j][0]) * tri->n[j][0] + (((s16 *)v)[5] - tri->e[j][1]) * tri->n[j][1];
                D_8013FF58[j] = d;
                if (d > 0) {
                    goto out;
                }
            }
            inside = 1;
        out:
            if (inside) {
                s32 c1, c2, c3;

                pl = &tri->a;
                w = pl[3] << 12;
                y = (tri->a * ((s16 *)v)[1] + pl[2] * ((s16 *)v)[5] + w) / -pl[1];
                c1 = y <= best;
                c2 = y >= ((s16 *)v)[3];
                c3 = y <= ((s16 *)v)[3] + 0x80;
                if (c1 && c2 && c3) {
                    hit = tri;
                    best = y;
                }
            }
        } while (list[++i] != 0xFFFF);
    }
    if (hit == NULL) {
        g_GroundHeight = 0;
        return -1;
    }
    if (!(hit->flags & 0x8000)) {
        return 0;
    }
    g_GroundHeight = 0;
    return 1;
}

extern u8 *g_FileTableEntry11;
extern s16 D_1F8000F0;
extern s16 g_CameraYaw_s16;
void func_8012F6EC(u8 *a)
{
    s32 pad;
    u8 *p = g_FileTableEntry11;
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
        { s32 k = g_CameraYaw_s16; u16 w = *(u16 *)(a + 0x2C); x = ((w + 0x140) >> 1) - ((k * w) >> 12); }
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
extern T2Sprt16b *g_UiPrimitiveCursor_T2Sprt16bPtr;
void func_8012F938(u8 *a)
{
    s32 w2 = a[0x10] * 2;
    s32 size = w2 * a[0x11];
    u16 sx = U16_AT(a, 0x28);
    u16 sy = U16_AT(a, 0x2A);
    s16 x0 = sx - 0xB0;
    s16 y0 = sy - 0x88;
    s16 row, col, x, y, c;
    T2Sprt16b *p, *start;
    s16 t;
    s16 yy;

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
            p->clut = U16_AT(a, 6) + ((t & 0xF00) >> 2);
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
    SetDrawMode(p, 0, 0, U16_AT(a, 4), 0);
    p->tag = (u32)start | 0x02000000;
    *(T2Sprt16b **)&g_RenderOrderingTables[0x7FF] = p;
    { u32 *q = (u32 *)p + 3; g_UiPrimitiveCursor_T2Sprt16bPtr = (T2Sprt16b *)q; }
}

s32 func_8012FC50(u8 *a) {
    u8 *w = *(u8 **)(a + 0x6C);
    s16 m = U16_AT(w, 0xA);
    s16 sp;
    s32 dz;

    switch (a[0x78]) {
    case 0:
        sp = (s16)U16_AT(a, 0x64) >> 8;
        if (sp == 0) {
            sp = 10;
        }
        dz = U16_AT(a, 0x76) - U16_AT(a, 0x36);
        U16_AT(a, 0x48) = U16_AT(a, 0x74) - U16_AT(a, 0x2E);
        U16_AT(a, 0x4C) = dz;
        S16_AT(a, 0x64) = (s16)SquareRoot0((s16)dz * (s16)dz + S16_AT(a, 0x48) * S16_AT(a, 0x48)) / (s16)sp;
        if (S16_AT(a, 0x64) == 0) {
            S16_AT(a, 0x64) = 1;
        }
        S16_AT(a, 0x64) = 0x1000 / S16_AT(a, 0x64);
        S16_AT(a, 0x44) = 0x1000;
        if ((s16)m == -1) {
            S16_AT(a, 0x56) = ratan2(-S16_AT(a, 0x4C), S16_AT(a, 0x48)) & 0xFFF;
        } else if ((s16)m == 0) {
            a[0x78] = 2;
            return 0;
        }
        S16_AT(a, 0x66) = ratan2(-S16_AT(a, 0x4C), S16_AT(a, 0x48)) & 0xFFF;
        a[0x78]++;
    case 1:
        if (f_StepActorYawTowardAngle(a, S16_AT(a, 0x66), 0x100) != 0) {
            a[0x78]++;
        }
        if ((s16)m == 1) {
            return 0;
        }
    case 2:
        f_SetActorAnimationIfChanged(a, U16_AT(a, 0x72) & 0xFFF, 4);
        U16_AT(a, 0x44) -= U16_AT(a, 0x64);
        if (S16_AT(a, 0x44) <= 0) {
            S16_AT(a, 0x44) = 0;
        }
        U16_AT(a, 0x2E) = U16_AT(w, 4) - S16_AT(a, 0x44) * S16_AT(a, 0x48) / 4096;
        U16_AT(a, 0x36) = U16_AT(w, 6) - S16_AT(a, 0x44) * S16_AT(a, 0x4C) / 4096;
        f_MoveCircusActorForwardAndTestCollision(a, 0);
        if (f_TestCircusActorGroundContact(a) != 0) {
            if (S16_AT(a, 0x50) > 0x1400) {
                f_PlaySoundEffect(3, 0, 0);
            }
            S16_AT(a, 0x50) = 0;
        } else {
            U16_AT(a, 0x50) += 0x800;
            if (S16_AT(a, 0x50) > 0x3000) {
                S16_AT(a, 0x50) = 0x3000;
            }
        }
        S32_AT(a, 0x30) += S16_AT(a, 0x50) << 8;
        a[0x29] = 0;
        if (S16_AT(a, 0x44) == 0) {
            if (a[0x7B] != 0xFF && !(S16_AT(a, 0x72) & 0x8000)) {
                f_SetActorAnimationIfChanged(a, a[0x7B], 4);
            }
            return 1;
        }
        f_PlayActorMotionSoundAtFrame(a, a + 0x68, S16_AT(a, 0x6A));
        return 0;
    }
    return 0;
}

s32 func_8012FFD4(u8 *a) {
    u8 *w = *(u8 **)(a + 0x6C);
    s16 m = U16_AT(w, 0xA);
    s16 sp;
    s32 dz;

    switch (a[0x78]) {
    case 0:
        sp = (s16)U16_AT(a, 0x64) >> 8;
        if (sp == 0) {
            sp = 10;
        }
        dz = U16_AT(a, 0x76) - U16_AT(a, 0x36);
        U16_AT(a, 0x48) = U16_AT(a, 0x74) - U16_AT(a, 0x2E);
        U16_AT(a, 0x4C) = dz;
        S16_AT(a, 0x64) = (s16)SquareRoot0((s16)dz * (s16)dz + S16_AT(a, 0x48) * S16_AT(a, 0x48)) / (s16)sp;
        if (S16_AT(a, 0x64) == 0) {
            S16_AT(a, 0x64) = 1;
        }
        S16_AT(a, 0x64) = 0x1000 / S16_AT(a, 0x64);
        S16_AT(a, 0x44) = 0x1000;
        if ((s16)m == -1) {
            S16_AT(a, 0x56) = ratan2(-S16_AT(a, 0x4C), S16_AT(a, 0x48)) & 0xFFF;
        } else if ((s16)m == 0) {
            a[0x78] = 2;
            return 0;
        }
        S16_AT(a, 0x66) = ratan2(-S16_AT(a, 0x4C), S16_AT(a, 0x48)) & 0xFFF;
        a[0x78]++;
    case 1:
        if (f_StepActorYawTowardAngle(a, S16_AT(a, 0x66), 0x100) != 0) {
            a[0x78]++;
        }
        if ((s16)m == 1) {
            return 0;
        }
    case 2:
        f_SetActorAnimationIfChanged(a, U16_AT(a, 0x72) & 0xFFF, 4);
        if (*(u16 *)(*(u8 **)(a + 0x38) + 2) == 0) {
            U16_AT(a, 0x44) -= U16_AT(a, 0x64);
            if (S16_AT(a, 0x44) <= 0) {
                S16_AT(a, 0x44) = 0;
            }
            U16_AT(a, 0x2E) = U16_AT(w, 4) - S16_AT(a, 0x44) * S16_AT(a, 0x48) / 4096;
            U16_AT(a, 0x36) = U16_AT(w, 6) - S16_AT(a, 0x44) * S16_AT(a, 0x4C) / 4096;
            f_MoveCircusActorForwardAndTestCollision(a, 0);
            if (f_TestCircusActorGroundContact(a) != 0) {
                if (S16_AT(a, 0x50) > 0x1400) {
                    f_PlaySoundEffect(3, 0, 0);
                }
                S16_AT(a, 0x50) = 0;
            } else {
                U16_AT(a, 0x50) += 0x800;
                if (S16_AT(a, 0x50) > 0x3000) {
                    S16_AT(a, 0x50) = 0x3000;
                }
            }
            S32_AT(a, 0x30) += S16_AT(a, 0x50) << 8;
        }
        a[0x29] = 0;
        if (S16_AT(a, 0x44) == 0) {
            if (a[0x7B] != 0xFF) {
                f_SetActorAnimationIfChanged(a, a[0x7B], 4);
            }
            return 1;
        }
        if (f_PlayActorMotionSoundAtFrame(a, a + 0x68, S16_AT(a, 0x6A)) != 0) {
            f_StartControllerVibration(0, 0, 0xF1, 2);
        }
        return 0;
    }
    return 0;
}

s32 func_80130374(u8 *a)
{
    u8 *t = g_Tomba;
    u8 *p;
    s32 ang;
    u16 b;

    switch (a[0x78]) {
    case 0: {
        u16 az = U16_AT(a, 0x76);
        u16 tz = U16_AT(t, 0x36);
        u16 ax = U16_AT(a, 0x74);
        u16 tx = U16_AT(t, 0x2E);
        s16 dz = az - tz;
        s16 dx = ax - tx;

        if (dz * dz + dx * dx < S16_AT(a, 0x68) * S16_AT(a, 0x68)) {
            U16_AT(t, 0x2E) = ax;
            U16_AT(t, 0x36) = U16_AT(a, 0x76);
            return 1;
        }
        ang = ratan2((s16)tz - (s16)az, (s16)ax - (s16)tx) & 0xFFF;
        b = ang;
        switch (S16_AT(a, 0x66)) {
        case -1:
            S16_AT(t, 0x56) = ang;
        case 0:
            a[0x78] = 2;
            break;
        case 2:
            b = (ang + 0x800) & 0xFFF;
        default:
            S16_AT(a, 0x66) = b;
            a[0x78]++;
            break;
        }
        if (S16_AT(a, 0x72) == 0) {
            t[5] = 0x27;
            t[6] = 0;
        }
        break;
    }
    case 1:
        if (f_StepActorYawTowardAngle(t, S16_AT(a, 0x66), 0x100) != 0) {
            a[0x78]++;
        }
        break;
    case 2:
        if (S16_AT(a, 0x72) == 1) {
            f_SetTombaAnimationIfChanged(t, 0xCE, 4);
        }
        a[0x78]++;
    case 3:
        if ((S16_AT(t, 0x44) = S16_AT(a, 0x64) >> 8) == 0) {
            S16_AT(t, 0x44) = 10;
        }
        S16_AT(a, 0x64) = SquareRoot0((s16)(U16_AT(a, 0x76) - U16_AT(t, 0x36)) * (s16)(U16_AT(a, 0x76) - U16_AT(t, 0x36)) +
                                   (s16)(U16_AT(a, 0x74) - U16_AT(t, 0x2E)) * (s16)(U16_AT(a, 0x74) - U16_AT(t, 0x2E)));
        if ((S16_AT(a, 0x64) = S16_AT(a, 0x64) / S16_AT(t, 0x44)) == 0) {
            S16_AT(a, 0x64) = 1;
        }
        S16_AT(a, 0x64) = 0x1000 / S16_AT(a, 0x64);
        S16_AT(a, 0x66) = 0x1000;
        S16_AT(a, 0x74) -= U16_AT(t, 0x2E);
        S16_AT(a, 0x76) -= U16_AT(t, 0x36);
        a[0x78]++;
        break;
    case 4:
        p = *(u8 **)(a + 0x6C);
        if ((S16_AT(a, 0x66) -= S16_AT(a, 0x64)) <= 0) {
            S16_AT(a, 0x66) = 0;
        }
        S16_AT(t, 0x2E) = U16_AT(p, 4) - S16_AT(a, 0x66) * S16_AT(a, 0x74) / 4096;
        S16_AT(t, 0x36) = U16_AT(p, 6) - S16_AT(a, 0x66) * S16_AT(a, 0x76) / 4096;
        if (S16_AT(a, 0x66) == 0) {
            S16_AT(t, 0x44) = 0;
            if (S16_AT(a, 0x72) == 1) {
                f_SetTombaAnimationIfChanged(t, 0xCD, 4);
            }
            return 1;
        }
        break;
    }
    return 0;
}

s32 func_80130730(u8 *a)
{
    u8 *t = g_Tomba;
    u16 dx = g_TombaX_u16 - U16_AT(a, 0x2E);
    u16 dz = g_TombaZ_u16 - U16_AT(a, 0x36);
    s16 ang;

    switch (a[0x78]) {
    case 0: {
        s16 sz = dz;
        s16 sx = dx;
        s16 e;

        ang = ratan2(-sz, sx) & 0xFFF;
        S16_AT(a, 0x64) = ang;
        if (ang == S16_AT(a, 0x72)) {
            return 1;
        }
        S16_AT(a, 0x66) = SquareRoot0(sx * sx + sz * sz);
        e = U16_AT(a, 0x72) + U16_AT(a, 0x74);
        if (e > 0x1000 && e - 0x1000 >= S16_AT(a, 0x64)) {
            S16_AT(a, 0x64) += 0x1000;
        }
        if (S16_AT(a, 0x72) < S16_AT(a, 0x64) && S16_AT(a, 0x64) <= e) {
            S16_AT(a, 0x76) *= -1;
        } else if (e < S16_AT(a, 0x64)) {
            S16_AT(a, 0x64) -= 0x1000;
        }
        t[5] = 0x27;
        t[6] = 0;
        S16_AT(t, 0x44) = 10;
        a[0x78]++;
        break;
    }
    case 1:
        S16_AT(a, 0x64) += U16_AT(a, 0x76);
        if (S16_AT(a, 0x76) >= 0) {
            if (S16_AT(a, 0x64) >= S16_AT(a, 0x72)) {
                S16_AT(a, 0x64) = S16_AT(a, 0x72);
                S16_AT(t, 0x44) = 0;
            }
            ang = ratan2(-(s16)dz, (s16)dx) + 0x400;
        } else {
            if (S16_AT(a, 0x72) >= S16_AT(a, 0x64)) {
                S16_AT(a, 0x64) = S16_AT(a, 0x72);
                S16_AT(t, 0x44) = 0;
            }
            ang = ratan2(-(s16)dz, (s16)dx) - 0x400;
        }
        S16_AT(t, 0x56) = ang;
        S16_AT(t, 0x2E) = U16_AT(a, 0x2E) + rcos(-S16_AT(a, 0x64)) * S16_AT(a, 0x66) / 4096;
        S16_AT(t, 0x36) = U16_AT(a, 0x36) + rsin(-S16_AT(a, 0x64)) * S16_AT(a, 0x66) / 4096;
        if (S16_AT(t, 0x44) == 0) {
            return 1;
        }
        break;
    }
    return 0;
}

s32 func_801309E0(u8 *a)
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

/* Searches downward in 0x20-unit steps from actor Y-0x80 and keeps the first valid Circus ground contact. */
s32 f_SnapCircusActorToGround(u8 *a) {
    s16 y = S16_AT(a, 0x32);
    s32 i;

    a[0x29] = 0;
    S16_AT(a, 0x32) = y - 0x80;
    for (i = 0; i < 200; i++) {
        if (f_TestCircusActorGroundContact(a) != 0) {
            a[0x29] = 0;
            return 1;
        }
        S16_AT(a, 0x32) += 0x20;
    }
    S16_AT(a, 0x32) = y;
    return 0;
}

s32 func_80130C20(u8 *a) {
    u16 f;
    s16 g;

    switch (a[0x78]) {
    case 0:
        g_InteriorTransition_u8 = a[0x74];
        g = S16_AT(a, 0x76);
        f = U16_AT(a, 0x74);
        D_1F8001C6 = g;
        if (!(f & 1)) {
            return 1;
        }
        S16_AT(a, 0x72) = 0x10;
        a[0x78]++;
        break;
    case 1:
        if (--S16_AT(a, 0x72) == 0) {
            return 1;
        }
        break;
    }
    return 0;
}

/* Queues a visible Circus NPC, advances animation, and returns true only while no letterbox interaction is
 * active. */
s32 f_UpdateCircusNpcIdleAndCanInteract(void *a0)
{
    if (f_TestAndQueueActorForRender(a0) == 0) {
        return 0;
    }
    f_AdvanceActorAnimationAndStoreCompletion(a0);
    return g_ScriptedInteractionMode == 0;
}

/* Completes event 0x23 (Use the Seesaw!) when Pig Suit clothes-effect bits 0x180 are active or Circus Village
 * is purified.\n\nEvent ownership atlas: completes 0x23 Use Pig Suit to Talk!. */
s32 f_CompleteUseTheSeesawEventIfResolved(void)
{
    s32 a = g_Tomba_appearanceFlags & 0x180;
    s32 b = g_PurifiedAreas & 0x80;

    if (a | b) {
        f_UpdateEvent(0x23);
        return 1;
    }
    return 0;
}

/* Completes event 0x23 (Use the Seesaw!) when clothes-effect bits 0x180 are active; unlike the sibling
 * helper, purification alone is insufficient.\n\nEvent ownership atlas: completes 0x23 Use Pig Suit to Talk!. */
s32 f_CompleteUseTheSeesawEventIfWearingPigSuit(void)
{
    if (g_Tomba_appearanceFlags & 0x180) {
        f_UpdateEvent(0x23);
        return 1;
    }
    return 0;
}

/* Begins scripted interaction audio; forces selector 2 unless Pig Suit effects are active or Circus Village
 * is purified. */
void f_BeginCircusInteractionForResolvedState(u8 a0)
{
    s32 a = g_Tomba_appearanceFlags & 0x180;
    s32 b = g_PurifiedAreas & 0x80;

    if (a | b) {
        f_BeginScriptedInteractionAudio(1, a0);
    } else {
        f_BeginScriptedInteractionAudio(1, 2);
    }
}

/* Begins scripted interaction audio; forces selector 2 unless Pig Suit clothes-effect bits 0x180 are active. */
void f_BeginCircusInteractionForPigSuitState(u8 a0)
{
    if (g_Tomba_appearanceFlags & 0x180) {
        f_BeginScriptedInteractionAudio(1, a0);
    } else {
        f_BeginScriptedInteractionAudio(1, 2);
    }
}

/* Moves an actor in its yaw direction using field 0x44 speed and optionally tests forward collision. */
s32 f_MoveCircusActorForwardAndTestCollision(u8 *a, s32 b) {
    s32 s = (rcos(S16_AT(a, 0x56)) * S16_AT(a, 0x44)) >> 4;
    s32 c = rsin(S16_AT(a, 0x56)) * S16_AT(a, 0x44);

    S32_AT(a, 0x2C) += s;
    S32_AT(a, 0x34) -= c >> 4;
    if (b != 0) {
        return f_TestCircusActorForwardCollision(a);
    }
    return 0;
}

/* Builds a yaw-relative probe from actor collision extents and tests Circus geometry in front of the actor. */
s32 f_TestCircusActorForwardCollision(u8 *a)
{
    s32 z = (-rsin(*(s16 *)(a + 0x56)) * *(s16 *)(a + 0x80)) >> 12;
    s32 x = rcos(*(s16 *)(a + 0x56)) * *(s16 *)(a + 0x80);
    AreaSVec *v = &g_ScratchVectorA_AreaSVec;
    g_ScratchVectorA_AreaSVec.x = x >> 12;
    v->y = *(s16 *)(a + 0x86) - *(s16 *)(a + 0x84);
    v->z = z;
    return func_8012EE08(a + 0x2C, v, 1) != 0;
}

/* Performs the Circus vertical ground probe and caches successful contact in actor field 0x29. */
s32 f_TestCircusActorGroundContact(u8 *p)
{
    if (p[0x29] == 0) {
        g_ScratchVectorA[0] = 0;
        g_ScratchVectorA[1] = *(u16 *)(p + 0x86) - *(u16 *)(p + 0x84);
        g_ScratchVectorA[2] = 0;
        if (func_8012F1BC(p + 0x2C, g_ScratchVectorA, 0) > 0) {
            p[0x29] = 1;
        }
    }
    return p[0x29];
}

typedef struct { u16 a, b; } Range;
extern Range D_8013F8AC[];
extern Range D_8013F8C4[];
extern Range D_8013F924[];
extern Range D_8013F994[];
extern Range D_8013F9AC[];
extern Range D_8013FA3C[];
extern Range D_8013FAA4[];
extern Range D_8013FAEC[];
extern Range D_8013FBBC[];
extern Range D_8013FC38[];
extern Range D_8013FC70[];
extern Range D_8013FCAC[];
extern Range D_8013FCE4[];
extern Range D_8013FD28[];
extern Range D_8013FD40[];
extern Range D_8013FD78[];
extern Range D_8013FDD4[];
extern Range D_8013FDF0[];
extern Range D_8013FE1C[];
extern Range D_8013FE98[];
extern u8 *g_AreaVoiceDiscBaseSector;
void func_80130FB8(s16 kind, s16 idx)
{
    Range *t;
    s32 n, base;
    u8 *p;
    switch (kind) {
    case 0:
        t = D_8013F8AC;
        n = 0x3;
        base = 0;
        break;
    case 1:
        t = D_8013F8C4;
        n = 0x1B;
        base = 0x396;
        break;
    case 2:
        t = D_8013F924;
        n = 0xB;
        base = 0x83;
        break;
    case 3:
        t = D_8013F994;
        n = 0x2;
        base = 0;
        break;
    case 4:
        t = D_8013F9AC;
        n = 0x8;
        base = 0x26E;
        break;
    case 5:
        t = D_8013FA3C;
        n = 0x1C;
        base = 0x21C;
        break;
    case 6:
        t = D_8013FAA4;
        n = 0x18;
        base = 0x94;
        break;
    case 7:
        t = D_8013FAEC;
        n = 0x1;
        base = 0x114;
        break;
    case 8:
        t = D_8013FBBC;
        n = 0x7;
        base = 0x106;
        break;
    case 9:
        t = D_8013FC38;
        n = 0x15;
        base = 0x268;
        break;
    case 10:
        t = D_8013FC70;
        n = 0x1E;
        base = 0x267;
        break;
    case 11:
        t = D_8013FCAC;
        n = 0xF;
        base = 0x438;
        break;
    case 12:
        t = D_8013FCE4;
        n = 0xC;
        base = 0x15D;
        break;
    case 13:
        t = D_8013FD28;
        n = 0xC;
        base = 0x24D;
        break;
    case 14:
        t = D_8013FD40;
        n = 0x1F;
        base = 0x1C8;
        break;
    case 15:
        t = D_8013FD78;
        n = 0xE;
        base = 0x1F8;
        break;
    case 16:
        t = D_8013FDD4;
        n = 0x1F;
        base = 0x2E2;
        break;
    case 17:
        t = D_8013FDF0;
        n = 0x11;
        base = 0x218;
        break;
    case 18:
        t = D_8013FE1C;
        n = 0xA;
        base = 0x143;
        break;
    case 19:
        t = D_8013FE98;
        n = 0x2;
        base = 0x61;
        break;
    default:
        return;
    }
    p = g_AreaVoiceDiscBaseSector + t[idx].a * 32 + base * 32;
    f_StartStreamedAudioRange(n, p, p + (t[idx].b + 1) * 32, 0);
}

// ASM by design: hand-written GTE routine (no stack frame, trapping add / addi / sub, `or rd, $zero, rs` moves: never emitted by gcc 2.8.1).
INCLUDE_ASM("asm/a07/nonmatchings/a07", func_801311D0);

// ASM by design: hand-written GTE routine (no stack frame, trapping add / addi / sub, `or rd, $zero, rs` moves: never emitted by gcc 2.8.1).
INCLUDE_ASM("asm/a07/nonmatchings/a07", f_UpdateCircusLockerNpcActor);
