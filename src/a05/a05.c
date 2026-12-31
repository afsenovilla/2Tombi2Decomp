/* BIN/A05.BIN: Kujara Ranch Summit. An area overlay: its actors, its terrain and drawing rules, and its scenes.
 * Only one area is in memory at a time, so the same address holds other code in another area. */
#include "common.h"
#include "game.h"
#include "actor.h"
#include "m2c.h"
#include "gte.h"
#include "psyq/gtemac.h"

extern s8 g_SceneState_s8Array[];
extern u16 g_ButtonsPressedThisFrame;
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

    if (g_ButtonsPressedThisFrame & PAD_CROSS) {
        return *(u8 *)g_SceneState_s8Array + 1;
    }
    if (g_ButtonsPressedThisFrame & PAD_TRIANGLE) {
        return 1;
    }
    if (g_ButtonsPressedThisFrame & PAD_DOWN) {
        if (*(u8 *)g_SceneState_s8Array < 2) {
            *(u8 *)g_SceneState_s8Array = *(u8 *)g_SceneState_s8Array + 1;
            f_PlaySoundEffect(0x15, 0, 0);
        }
    } else if (g_ButtonsPressedThisFrame & PAD_UP) {
        if (*(u8 *)g_SceneState_s8Array != 0) {
            *(u8 *)g_SceneState_s8Array = *(u8 *)g_SceneState_s8Array - 1;
            f_PlaySoundEffect(0x15, 0, 0);
        }
    }
    ys[0] = 0x70;
    ys[1] = 0x84;
    ys[2] = 0x98;
    strs[0] = D_800A2854.s[12];
    strs[1] = D_800A2854.s[13];
    strs[2] = D_800A2854.s[14];
    f_CalculateCenteredTextPositions(strs, 3, xs);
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

        sel = *(u8 *)g_SceneState_s8Array;
        f_DrawTallMenuText(x, (s16)ys[i], (sel == i) * 2, strs[i], 0);
    }
    f_DrawMenuSelectionCursor(m - 0x10, ys[*(u8 *)g_SceneState_s8Array] + 4, 0);
    r.x = m - 0x20;
    r.w = (0xA0 - m) * 2 + 0x30;
    r.h = 0x40;
    r.y = ys[0] - 4;
    f_DrawUiFrame(&r, 0, 1, 1);
    return 0;
}

/* Draws and updates the two-choice Kujara Washing retry menu. Confirm returns one for retry or two for exit;
 * zero means the menu remains active. */
s32 f_UpdateKujaraWashingRetryMenu(void) {
    u8 *strs[4];
    s32 ys[4];
    s32 xs[4];
    TrolleyMenuRect r;
    s32 i;
    s32 k;
    u8 sel;

    if (g_ButtonsPressedThisFrame & PAD_CROSS) {
        return *(u8 *)g_SceneState_s8Array + 1;
    }
    if (g_ButtonsPressedThisFrame & PAD_DOWN) {
        if (*(u8 *)g_SceneState_s8Array == 0) {
            *(u8 *)g_SceneState_s8Array = *(u8 *)g_SceneState_s8Array + 1;
            f_PlaySoundEffect(0x15, 0, 0);
        }
    } else if (g_ButtonsPressedThisFrame & PAD_UP) {
        if (*(u8 *)g_SceneState_s8Array != 0) {
            *(u8 *)g_SceneState_s8Array = *(u8 *)g_SceneState_s8Array - 1;
            f_PlaySoundEffect(0x15, 0, 0);
        }
    }
    strs[0] = D_800A2854.s[0];
    f_CalculateCenteredTextPositions(strs, 1, xs);
    i = 0;
    f_DrawTallMenuText((s16)xs[0], 0x70, i, strs[0], 0);
    r.y = 0x6C;
    ys[0] = 0x84;
    ys[1] = 0x98;
    r.x = xs[0] - 0x10;
    r.w = (0xA0 - xs[0]) * 2 + 0x20;
    strs[0] = D_800A2854.s[1];
    strs[1] = D_800A2854.s[2];
    k = f_CalculateCenteredTextPositions(strs, 2, xs);
loop:
    do {
        sel = *(u8 *)g_SceneState_s8Array;
        f_DrawTallMenuText((s16)xs[i], (s16)ys[i], (sel == i) * 2, strs[i], 0);
    } while (0);
    i++;
    if (i < 2) {
        goto loop;
    }
    f_DrawMenuSelectionCursor(k, ys[*(u8 *)g_SceneState_s8Array] + 4, 0);
    r.h = 0x40;
    f_DrawUiFrame(&r, 0, 1, 1);
    return 0;
}

extern u8 *g_CurrentCooperativeWorker;
extern u8 D_1F800136;
extern u8 g_ScriptedInteractionMode;
extern u8 g_SceneState[];
extern u8 g_KujaraWashingTargetStateMask;
void f_RunKujaraWashingPauseMenu(void)
{
    u8 *a = g_CurrentCooperativeWorker;
    s32 r;
    u8 *g;
    u8 *st;

    switch (*(u16 *)(a + 0x50)) {
    case 0:
        (*(u16 *)(a + 0x50))++;
        D_1F800136 = 1;
        g_SceneState[0] = 0;
        break;
    case 1:
        r = func_0x8010a32c();
        if (r == 0) {
            break;
        }
        if (r == 2) {
            g_ScriptedInteractionMode = 2;
            g_SceneState[7] = 2;
            g_SceneState[5] = 3;
            g_SceneState[0x31] = 0;
            g_KujaraWashingTargetStateMask = 0;
        } else if (r == 3) {
            g_ScriptedInteractionMode = 2;
            g_SceneState[0x31] = 3;
            g_SceneState[7] = 2;
            g_SceneState[5] = 0;
            *(s16 *)(g_SceneState + 0x32) = 0x502;
            st = (u8 *)&g_GameState;
            st[0x153] = 2;
            st[0x159] = 0;
        }
        g_CurrentCooperativeWorker[0x6B] = 0;
        D_1F800136 = 0;
        *(u16 *)(g_CurrentCooperativeWorker + 0x50) = 0;
        break;
    }
}

/* Restores the letterbox and transition globals used to restart the Kujara Washing minigame without leaving
 * the area. */
void f_RestartKujaraWashingMinigame(void)
{
    u8 *s;

    g_ScriptedInteractionMode = 2;
    s = g_SceneState;
    s[7] = 2;
    s[5] = 3;
    s[0x31] = 0;
}

/* Requests the Kujara Washing exit transition through warp destination 0x0502 and restores the associated
 * menu and letterbox state. */
void f_ExitKujaraWashingMinigame(void)
{
    u8 *s;

    g_ScriptedInteractionMode = 2;
    s = g_SceneState;
    s[7] = 2;
    s[0x31] = 3;
    s[5] = 0;
    *(s16 *)(s + 0x32) = 0x502;
}

extern u8 g_EventStaticExplosion;
void f_HandleSummitFloorAndEdges(Tomba *tomba) {
    u8 *e = g_SceneState;
    u8 *g;
    u16 y;
    if (e[0xE] != 0) {
        if (tomba->flags == 2) {
            return;
        }
        y = U16_AT(e, 0xA);
        if (e[0xF] != 0) {
            if (e[0xF] != 2) {
                return;
            }
            if (g_EventStaticExplosion != 0xFF) {
                if (tomba->x <= 0x2D2B) {
                    tomba->x = 0x2D2B;
                }
                if (tomba->z >= 0x4B34) {
                    tomba->z = 0x4B34;
                }
            }
        }
        if (tomba->airState & 1) {
            return;
        }
        if (tomba->y < (s16)y - tomba->bodyHeight) {
            return;
        }
        tomba->y = y - tomba->bodyHeight;
        f_ApplyTombaSupportedContactState(tomba);
    } else {
        g = (u8 *)&g_GameState;
        if ((u8)(g[1] - 1) < 3) {
            return;
        }
        if (g_ScriptedInteractionMode != 0) {
            return;
        }
        if (((s8 *)e)[5] != 0) {
            return;
        }
        if (tomba->groundFlags & 0x8000) {
            e[0x16] = 0;
            if ((tomba->groundFlags & 0xF00) == 0x700) {
                tomba->flags = 3;
                tomba->state = 2;
                tomba->groundFlags = 0;
                tomba->subState = 5;
                tomba->step = 0;
                tomba->subStep = 0;
            }
            return;
        }
        if (U16_AT(g, 0x5E6) & 0x20) {
            return;
        }
        if (tomba->appearanceFlags & 0x640) {
            return;
        }
        if (tomba->z < 0x1929) {
            return;
        }
        if (tomba->unk177 & 2) {
            return;
        }
        if (g[0x265] == 0 && f_TryApplyTombaActorDamage(tomba, 0, 1, 1) != 0) {
            tomba->subStep = 0;
        } else {
            tomba->subStep = 1;
        }
        tomba->state = 2;
        tomba->subState = 6;
        tomba->step = 0;
        tomba->flags |= 8;
    }
}

extern s32 g_ContactAngle_s32;
s32 f_HandleTombaWashingKujaraContact(Tomba *tomba, Actor *actor)
{
    s32 r = f_ClassifyTombaActorCylinderContact(tomba, actor, 1);
    s32 x, z;

    if (r < 0) {
        return 0;
    }
    f_ResolveTombaActorImpactResponse(tomba, actor, r, 1);
    if (tomba->appearanceFlags & 0x200) {
        return 0;
    }
    x = (rcos(g_ContactAngle_s32) * (tomba->radius + actor->radius)) >> 0xC;
    z = (rsin(g_ContactAngle_s32) * (tomba->radius + actor->radius)) >> 0xC;
    if (actor->contactSide == 0) {
        actor->x = tomba->x - x;
        actor->z = tomba->z + z;
    } else if (!(tomba->flags & 4)) {
        tomba->x = actor->x + x;
        tomba->z = actor->z - z;
    }
    tomba->hitAngle = g_ContactAngle_s32 >> 4;
    return 1;
}

extern s8 g_ContactAngle[];
void f_HandleTombaToradakoContact(Tomba *tomba, Actor *actor) {
    s32 r;

    if (g_ScriptedInteractionMode != 0) {
        return;
    }
    if (tomba->appearanceFlags & 0x200) {
        return;
    }
    if (tomba->appearanceFlags & 0x8000) {
        f_ResolveTombaRadialContactAndSide(tomba, actor);
        return;
    }
    r = f_ClassifyTombaActorCylinderContact(tomba, actor, 1);
    if (r < 0) {
        return;
    }
    if (tomba->unk144 == 1) {
        if (tomba->unk61 & 1) {
            if (actor->flags & 2) {
                return;
            }
            r = (*(s32 *)g_ContactAngle);
            actor->flags = 3;
            actor->state = 2;
            actor->subState = 0;
            actor->step = 0;
            r >>= 4;
            actor->hitAngle = r;
            return;
        }
        if (r < 2) {
            f_StartActorImpactOrTombaRebound(actor, -0x7FFB, 3, 0x20);
            return;
        }
    } else if (tomba->unk144 == 2) {
        if (actor->flags & 2) {
            return;
        }
        r = (*(s32 *)g_ContactAngle);
        actor->flags = 3;
        actor->state = 2;
        actor->subState = 0;
        actor->step = 0;
        r >>= 4;
            actor->hitAngle = r;
        return;
    }
    if (g_ScriptedInteractionMode != 0) {
        return;
    }
    if (tomba->flags & 6) {
        return;
    }
    if (actor->flags & 2) {
        return;
    }
    if (f_TestWrappedAngleSide(tomba->rotY, (s16)(*(s32 *)g_ContactAngle), 0) != 0) {
        tomba->hitAngle = (*(s32 *)g_ContactAngle) >> 4;
    } else {
        tomba->hitAngle = ((*(s32 *)g_ContactAngle) + 0x800) >> 4;
    }
    tomba->state = 2;
    tomba->subState = 2;
    tomba->flags = 3;
    tomba->step = 0;
    tomba->recoveryTimer = 0x78;
}

extern s8 g_ActorLoopCount_u8[];
extern void *D_1F800080;
extern u8 **g_ActorListAPrevious;
extern u8 g_ActorListAPreviousCount;
extern u8 **g_ActorListBPrevious;
extern u8 g_ActorListBPreviousCount;
extern u8 g_Tomba[];
#define CNT (*(u8 *)g_ActorLoopCount_u8)
void *f_FindConfiguredItemUseTargetInArea(void) {
    u8 **m = g_ActorListAPrevious;
    u8 **m2;
    Actor *o;
    Tomba *tomba = g_Tomba;
    void *r;
    u8 k;
    D_1F800080 = 0;
    CNT = g_ActorListAPreviousCount;
    while (CNT != 0) {
        o = *m;
        CNT--;
        m++;
        if ((o->flags & 1) && o->allocClass == 9) {
            k = o->variant;
            if ((u8)(k - 0x23) < 3) {
                if (f_TestActorCylinderOverlapWithRadius(tomba, o, o->radius * 3) != 0) {
                    do {
                        do {
                            CNT = 0;
                            D_1F800080 = o;
                            o->hitAngle = 2;
                        } while (0);
                    } while (0);
                }
            } else if (k == 6) {
                if (f_TestActorCylinderOverlapWithRadius(tomba, o, (o->radius * 35) / 10) != 0) {
                    CNT = 0;
                    D_1F800080 = o;
                    o->hitAngle = 2;
                }
            } else if (k == 1 || k == 0x17) {
                if (f_TestActorCylinderOverlapWithRadius(tomba, o, o->radius * 3) != 0) {
                    CNT = 0;
                    D_1F800080 = o;
                    o->hitAngle = 2;
                }
            }
        }
    }
    r = D_1F800080;
    if (r == 0) {
        m2 = g_ActorListBPrevious;
        CNT = g_ActorListBPreviousCount;
        while (CNT != 0) {
            o = *m2;
            CNT--;
            m2++;
            if ((o->flags & 1) && o->variant == 0x32) {
                if (f_TestActorCylinderOverlapWithRadius(tomba, o, o->radius) != 0) {
                    D_1F800080 = o;
                    CNT = 0;
                    o->hitAngle = 2;
                }
            }
        }
        r = D_1F800080;
    }
    return r;
}

static inline void land_inl(Tomba *tomba, s32 y)
{
    POS_Y(tomba) = y << 16;
    f_ApplyTombaSupportedContactState(tomba);
}
s32 f_TestObjectCylinderContact(Tomba *tomba, Actor *actor) {
    s16 dx, dz, dy, e, f;
    u16 h, bh, ah;
    u16 r;
    s32 ang, s, k, m1, t1, m2, t2, m3, t3;

    dx = tomba->x - actor->x;
    dz = tomba->z - actor->z;
    r = SquareRoot0(dx * dx + dz * dz);
    if (r > tomba->radius + actor->radius) {
        return -1;
    }
    dy = tomba->y - actor->y;
    bh = actor->heightOffset; ah = tomba->heightOffset; h = bh + ah;
    if ((u16)(dy + h) > tomba->height + actor->height) {
    fail:
        return -1;
    }
    if (dy < 0) {
        dy = -dy;
        e = h;
        f = -h;
    } else {
        f = e = (actor->height - bh) + (tomba->height - ah);
    }
    ang = ratan2(-dz, dx);
    g_ContactAngle_s32 = ang;
    if (actor->onGround & 1) {
        if (!(tomba->flags & 4)) {
            m1 = (rcos(ang) * (tomba->radius + actor->radius)) >> 12;
            t1 = rsin(g_ContactAngle_s32) * (tomba->radius + actor->radius);
            tomba->x = actor->x + m1;
            tomba->z = actor->z - (t1 >> 12);
        }
        if (e - dy >= 0x92) {
            tomba->unk60 = 1;
        }
        tomba->contactSide = f_TestWrappedAngleSide((s16)g_ContactAngle_s32, tomba->planeYaw, 1) + 2;
        return 1;
    }
    if (f < 0 && e - dy < 0x18) {
        if (tomba->airState & 1) {
            goto fail;
        }
        actor->onGround |= 1;
        land_inl(tomba, actor->y + f);
        return 2;
    }
    s = tomba->radius + actor->radius - (s16)r;
    k = e - dy;
    if (s < k) {
        if (!(tomba->flags & 4)) {
            m2 = (rcos(g_ContactAngle_s32) * (tomba->radius + actor->radius)) >> 12;
            t2 = rsin(g_ContactAngle_s32) * (tomba->radius + actor->radius);
            tomba->x = actor->x + m2;
            tomba->z = actor->z - (t2 >> 12);
        }
        if (k >= 0x92) {
            tomba->unk60 = 1;
        }
        tomba->contactSide = f_TestWrappedAngleSide((s16)g_ContactAngle_s32, tomba->planeYaw, 1) + 2;
        return 1;
    }
    if (f <= 0) {
        if (tomba->airState & 1) {
            goto fail;
        }
        if (actor->onGround & 1) {
            goto fail;
        }
        actor->onGround |= 1;
        land_inl(tomba, actor->y + f);
        return 2;
    }
    if (!(actor->onGround & 0x80) && tomba->interaction == 0 && tomba->supportKind == 0 && tomba->speed != 0) {
        if (tomba->speed >= 0) {
            g_ContactAngle_s32 = tomba->planeYaw + 0x800;
        } else {
            g_ContactAngle_s32 = tomba->planeYaw;
        }
    }
    if (!(tomba->flags & 4)) {
        m3 = (rcos(g_ContactAngle_s32) * (tomba->radius + actor->radius)) >> 12;
        t3 = rsin(g_ContactAngle_s32) * (tomba->radius + actor->radius);
        tomba->x = actor->x + m3;
        tomba->z = actor->z - (t3 >> 12);
    }
    return 3;
}

extern u8 g_Tomba_statusFlags;
extern u8 D_800BFAD6;
extern s32 D_1F80008C;
static inline s32 b424_near(Tomba *tomba, Actor *actor) {
    s16 dx = actor->x - tomba->x;
    s16 dz = actor->z - tomba->z;
    s16 k = 0x6E;
    s32 d = SquareRoot0(dx * dx + dz * dz);
    if ((u16)d > tomba->radius + 0xDC) {
        return 0;
    }
    if ((u16)(tomba->y - actor->y + (tomba->heightOffset + k)) > tomba->height + 0xDC) {
        return 0;
    }
    D_1F80008C = (s16)d;
    g_ContactAngle_s32 = ratan2(-dz, dx);
    return 1;
}
void f_HandleTombaElectricObjectContact(Tomba *tomba, Actor *actor) {
    if (actor->behaviour != 0) {
        if (g_Tomba_statusFlags & 8) {
            if (!b424_near(tomba, actor)) {
                return;
            }
            f_ApplyTombaStatusCommand(tomba, 1);
            if (D_800BFAD6 == 0) {
                tomba->hitAngle = (g_ContactAngle_s32 + 0x800) >> 4;
                f_TryApplyTombaActorDamage(tomba, actor, 1, 0);
            }
        } else {
            if (f_ResolveTombaRadialContactAndSide(tomba, actor)) {
                if (D_800BFAD6 == 0) {
                    tomba->hitAngle = g_ContactAngle_s32 >> 4;
                    f_TryApplyTombaActorDamage(tomba, actor, 1, 0);
                }
            }
            return;
        }
    }
    f_ResolveTombaRadialContactAndSide(tomba, actor);
}

void f_ResolveObjectContact(Tomba *tomba, Actor *actor)
{
    s32 temp_lo;
    s32 temp_s1;
    s32 temp_v0;
    u16 temp_v1;

    temp_v1 = tomba->appearanceFlags;
    if (!(temp_v1 & 0x200)) {
        if (temp_v1 & 0x8000) {
            f_ResolveTombaActorCylinderSupport(tomba, actor);
            return;
        }
        temp_v0 = f_ClassifyTombaActorCylinderContact(tomba, actor, 0);
        if (temp_v0 >= 0) {
            if ((tomba->unk144 == 1) && (temp_v0 < 2)) {
                f_StartActorImpactOrTombaRebound(actor, -0x7FFC, 0x10, 0x1E);
                return;
            }
            temp_s1 = (s32) (rcos(g_ContactAngle_s32) * (tomba->radius + actor->radius)) >> 0xC;
            temp_lo = rsin(g_ContactAngle_s32) * (tomba->radius + actor->radius);
            tomba->x = (s16) (actor->x + temp_s1);
            tomba->z = (s16) (actor->z - (temp_lo >> 0xC));
            tomba->unk60 = 1;
            tomba->contactSide = f_TestWrappedAngleSide((s16)g_ContactAngle_s32, tomba->planeYaw, 1) + 2;
        }
    }
}

extern u8 D_800BF840;
extern u16 g_ContactAngle_u16_2;
extern s16 D_1F80018C;
extern s16 D_1F80018E;
extern u16 D_1F80008C_u16;
void f_HandleTombaPushableContact(Tomba *tomba, Actor *actor)
{
    s16 ang;
    s32 d;
    s32 k;
    s16 t;

    if (f_TestActorCylinderOverlapWithRadius(tomba, actor, actor->radius * 4) != 0) {
        ang = g_ContactAngle_u16_2 + 0x800;
        actor->hitAngle = 1;
        if (g_ScriptedInteractionMode == 0) {
            k = AS_U16(tomba->planeYaw) - 0x400;
            d = ratan2(-(s16)(AS_U16(actor->z) - AS_U16(tomba->z)), (s16)(AS_U16(actor->x) - AS_U16(tomba->x))) << 4;
            t = d - k * 16;
            if (abs(t) < 0x1000) {
                D_1F80018E = 0x4100;
                D_1F80018C = AS_U16(tomba->planeYaw) - 0x400;
                D_800BF840 = 0x42;
            } else {
                s32 m = AS_U16(tomba->planeYaw) + 0x400;
                t = d - m * 16;
                if (abs(t) < 0x1000) {
                    D_1F80018C = m;
                    D_1F80018E = 0x4200;
                    D_800BF840 = 0x43;
                }
            }
        }
        if (tomba->radius + actor->radius + 0x50 >= D_1F80008C_u16) {
            actor->hitAngle = 2;
            if (tomba->radius + actor->radius >= D_1F80008C_u16 && !(tomba->flags & 4)) {
                s32 x = (rcos(ang) * (tomba->radius + actor->radius)) >> 12;
                s32 z = rsin(ang) * (tomba->radius + actor->radius);
                tomba->x = actor->x + x;
                tomba->z = actor->z - (z >> 12);
            }
        }
    }
}

extern u8 **g_ActorListC;
extern u8 g_ActorListCCount;
extern u8 g_ActorLoopCount2;
extern u8 g_ActorLoopCount;
extern u8 g_ActorListBCount;
extern u8 **g_ActorListA;
extern u8 g_ActorListACount;
#define TOWER_SCAN_LIST(e)                                          \
    {                                                    \
        u8 **m;                                          \
        u8 *o;                                           \
        g_ActorLoopCount = g_ActorListBCount;                         \
        while (g_ActorLoopCount != 0) {                        \
            g_ActorLoopCount--;                                \
        }                                                \
        m = g_ActorListA;                                  \
        g_ActorLoopCount = g_ActorListACount;                         \
        while (g_ActorLoopCount != 0) {                        \
            o = *m;                                      \
            g_ActorLoopCount--;                                \
            m++;                                         \
            if ((o[0] & 1) && o[2] == 8) {               \
                f_SnapActorOntoCylinderTop(e, o);                     \
            }                                            \
        }                                                \
    }
/* Puts the list C actors that stand on a list A cylinder on top of it. */
void f_SnapListCActorsOntoCylinders(void)
{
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

void f_PushKujaraOutOfObject(Actor *actor, Actor *other)
{
    s16 dx = actor->x - other->x;
    s16 dz = actor->z - other->z;
    s32 d = SquareRoot0(dx * dx + dz * dz);
    s32 ang;

    if ((u16)d > actor->radius + other->radius) {
        return;
    }
    if ((u16)((actor->y - other->y) + (other->heightOffset + (actor->height - actor->heightOffset))) > actor->height + other->height) {
        return;
    }
    actor->hitAngle = 1;
    ang = ratan2(-dz, dx);
    g_ContactAngle_s32 = ang;
    {
        s32 temp_s0 = (s32) (rcos(ang) * (actor->radius + other->radius)) >> 0xC;
        s32 temp_lo = rsin(g_ContactAngle_s32) * (actor->radius + other->radius);
        u16 x = other->x;

        g_ActorLoopCount = 0;
        actor->x = (s16) (x + temp_s0);
        actor->z = (s16) (other->z - (temp_lo >> 0xC));
    }
}

void f_TestModelPartCylinderContact(Actor *actor, Actor *other, u8 *c)
{
    s16 dx = actor->x - *(u16 *)(c + 0x2C);
    s16 dz = actor->z - *(u16 *)(c + 0x34);
    s32 d = SquareRoot0(dx * dx + dz * dz);
    s32 ang;

    if ((u16)d > actor->radius + other->radius) {
        return;
    }
    if ((u16)((actor->y - *(u16 *)(c + 0x30)) + (other->heightOffset + (actor->height - actor->heightOffset))) > actor->height + other->height) {
        return;
    }
    ang = ratan2(-dz, dx);
    g_ContactAngle_s32 = ang;
    if (other->behaviour == 0) {
        s32 temp_s0 = (s32) (rcos(ang) * (actor->radius + other->radius)) >> 0xC;
        s32 temp_lo = rsin(g_ContactAngle_s32) * (actor->radius + other->radius);
        u16 z;

        actor->x = (s16) (U16_AT(c, 0x2C) + temp_s0);
        z = U16_AT(c, 0x34);
        actor->hitAngle = 1;
        actor->z = (s16) (z - (temp_lo >> 0xC));
    } else {
        actor->hitAngle = 0x80;
        other->hitAngle = 1;
        AS_PTR(other->linked) = actor;
    }
    g_ActorLoopCount = 0;
}

/* Tests the actor against last frame's lists A and B. */
u8 f_ResolveActorPreviousListContacts(Actor *actor, s32 f)
{
    u8 **l;
    Actor *p;

    if (f != 0) {
        l = g_ActorListBPrevious;
        g_ActorLoopCount = g_ActorListBPreviousCount;
        while (g_ActorLoopCount != 0) {
            p = *l;
            g_ActorLoopCount--;
            l++;
            if (p->flags & 1) {
                if (p->variant == 0x3F) {
                    f_TestModelPartCylinderContact(actor, p, p->parts[2]);
                } else if (p->variant == 0x18) {
                    f_PushKujaraOutOfObject(actor, p);
                }
            }
        }
    }
    l = g_ActorListAPrevious;
    g_ActorLoopCount = g_ActorListAPreviousCount;
    while (g_ActorLoopCount != 0) {
        p = *l;
        g_ActorLoopCount--;
        l++;
        if ((p->flags & 1) && p->allocClass == 9 && f_ResolveActorPairCylinderContactClass(actor, p, 0) >= 0) {
            actor->hitAngle |= 1;
        }
    }
    return actor->hitAngle;
}

extern s32 D_1F800098;
s32 f_ResolveTombaBlockContact(Tomba *tomba, Actor *actor, u8 *c) {
    s16 dx, dz, dy, e, f, v;
    u16 h, bh, ah;
    u16 r;
    s32 ang, s, t, m;

    if (actor->unk62 == 0) {
        return f_ResolveTombaSolidCylinderContact(tomba, actor);
    }
    dx = tomba->x - U16_AT(c, 0x2C);
    dz = tomba->z - U16_AT(c, 0x34);
    r = SquareRoot0(dx * dx + dz * dz);
    /* Inside the circle? And within the height? */
    if (r > tomba->radius + actor->radius) {
        return 0;
    }
    dy = tomba->y - U16_AT(c, 0x30);
    ah = tomba->heightOffset; bh = actor->heightOffset; h = ah + bh;
    if ((u16)(dy + h) > tomba->height + actor->height) {
        return 0;
    }
    if (dy < 0) {
        dy = -dy;
        e = h;
        f = -h;
    } else {
        /* s = how deep from the side, e - dy = how deep from above or below: the smaller one decides. */
        f = e = (actor->height - bh) + (tomba->height - ah);
    }
    ang = ratan2(-dz, dx);
    s = tomba->radius + actor->radius - (s16)r;
    g_ContactAngle_s32 = ang;
    /* From the side: push him out. */
    if (s < e - dy || s < 3) {
        m = (rcos(ang) * (tomba->radius + actor->radius)) >> 12;
        t = rsin(g_ContactAngle_s32) * (tomba->radius + actor->radius);
        tomba->x = U16_AT(c, 0x2C) + m;
        tomba->z = U16_AT(c, 0x34) - (t >> 12);
        tomba->unk60 = 1;
        tomba->contactSide = f_TestWrappedAngleSide((s16)g_ContactAngle_s32, tomba->planeYaw, 1) + 2;
        if (f_TestWrappedAngleSide(tomba->rotY, (s16)g_ContactAngle_s32, 0) != 0) {
            /* This thing hits him (action 0x13). */
            if (actor->contactSide == 1) {
                if (tomba->state == 1 && tomba->subState != 0x13) {
                    s32 d = g_ContactAngle_s32;
                    tomba->subState = 0x13;
                    tomba->step = 0;
                    tomba->subStep = 0;
                    tomba->hitAngle = d >> 4;
                }
            } else if (tomba->dashing != 0) {
                /* He ran into it fast: he bounces off, and it learns from which side. */
                if (D_1F800098 != 1) {
                    goto ret1;
                }
                if (tomba->speed < 0) {
                    dx = -tomba->speed;
                } else {
                    dx = tomba->speed;
                }
                if (dx <= 0x1A00) {
                    goto ret1;
                }
                if (tomba->state != 1) {
                    goto ret1;
                }
                if (tomba->subState != 0x13) {
                    s32 d2 = g_ContactAngle_s32;
                    tomba->subState = 0x13;
                    tomba->step = 0;
                    tomba->subStep = 0;
                    tomba->hitAngle = d2 >> 4;
                    g_ContactAngle_s32 = (g_ContactAngle_s32 - 0x400) & 0xFFF;
                    if (g_ContactAngle_s32 < 0x800) {
                        actor->hitAngle = 2;
                    } else {
                        actor->hitAngle = 3;
                    }
                }
            }
        }
    ret1:
        return 1;
    }
    /* From above: he stands on it. */
    if (tomba->airState & 1) {
        return 0;
    }
    tomba->onGround = 1;
    POS_Y(tomba) = (S32_AT(c, 0x30) + f) << 16;
    actor->speed = tomba->speed;
    actor->onGround = 1;
    /* It throws him up (action 0x17); with the jump button held, higher. */
    if (actor->unk62 != 0 && !(tomba->flags & 4) && tomba->airState == 2 && tomba->state < 2) {
        if (f_IsJumpButtonHeld() != 0) {
            tomba->airState = 0;
            actor->behaviour = 2;
            tomba->unk148 = 0;
            tomba->unk50 = 0;
            tomba->subState = 0x17;
            tomba->step = 0;
            tomba->subStep = 0;
            goto done;
        }
        if (tomba->subState != 0x17 || tomba->velY > 0x2C00) {
            tomba->airState = 0;
            actor->behaviour = 1;
            tomba->unk148 = 0;
            tomba->unk50 = 0;
            tomba->subState = 0x17;
            tomba->step = 0;
            tomba->subStep = 0;
            goto done;
        }
    }
    f_ApplyTombaSupportedContactState(tomba);
    actor->behaviour = 0;
done:
    return 2;
}

extern u8 D_1F800253;
s32 f_PushTombaAboveOrBelowObject(Tomba *tomba, Actor *actor)
{
    s16 dx = AS_U16(tomba->x) - AS_U16(actor->x);
    s16 dz = AS_U16(tomba->z) - AS_U16(actor->z);
    s32 dy;
    s32 h;
    s16 r;

    if ((u16)SquareRoot0(dx * dx + dz * dz) > tomba->radius + actor->radius) {
        return -1;
    }
    dy = AS_U16(tomba->y) - AS_U16(actor->y);
    h = AS_U16(actor->heightOffset) + AS_U16(tomba->heightOffset);
    if ((u16)(dy + h) > tomba->height + actor->height) {
        return -1;
    }
    if ((s16)dy < 0) {
        r = -h;
    } else {
        r = (AS_U16(actor->height) - AS_U16(actor->heightOffset)) + (AS_U16(tomba->height) - AS_U16(tomba->heightOffset));
    }
    dy = r;
    if (dy >= 0) {
        {
            s32 y = actor->y;
            D_1F800253 = 4;
            POS_Y(tomba) = (y + dy) << 16;
        }
        if (tomba->airState == 1 && tomba->velY < 0) {
            tomba->velY = 0;
        }
        return 3;
    }
}

static inline s32 e814_hit(Actor *actor, Actor *other)
{
    s16 dx = actor->x - (other->x + other->unk60);
    s16 dz = actor->z - (other->z + other->unk64);

    u16 d = SquareRoot0(dx * dx + dz * dz);
    u16 h;

    if (actor->radius + other->radius < d) {
        return 0;
    }
    h = actor->height;
    return (u16)((actor->y - (other->y + other->unk62)) + (other->heightOffset + (h - actor->heightOffset))) <= (s16)h + other->height;
}
/* Moves the actor out of the other one, to the side that was touched. */
void f_PushActorToContactSide(Actor *actor, Actor *other)
{
    if (e814_hit(actor, other)) {
        s16 ang;
        s32 t, u;
        if (other->contactSide == 0) {
            ang = actor->unk60;
        } else {
            ang = actor->unk60 + 0x800;
        }
        t = (rcos(ang) * (actor->radius + other->radius)) >> 12;
        u = rsin(ang) * (actor->radius + other->radius);
        actor->x = t + (other->x + other->unk60);
        { s32 w = u >> 12; actor->z = (other->z + other->unk64) - w; }
    }
}

extern s16 g_ActorListBCount_s16;
extern u8 **g_ActorListB;
void f_DispatchTombaObjectContacts(void) {
    u8 **l = g_ActorListA;
    Actor *e;
    u8 **m;
    Actor *o;

    g_ActorLoopCount2 = g_ActorListACount;
    if (g_ActorListBCount_s16 == 0) {
        return;
    }
    while (g_ActorLoopCount2 != 0) {
        e = *l;
        g_ActorLoopCount2--;
        l++;
        if (e->variant != 0x2E && e->flags != 2 && !(e->flags & 8)) {
            m = g_ActorListB;
            g_ActorLoopCount = g_ActorListBCount;
            while (g_ActorLoopCount != 0) {
                o = *m;
                g_ActorLoopCount--;
                m++;
                if (o->flags & 1) {
                    switch (o->variant) {
                    case 12:
                        f_PushActorToContactSide(e, o);
                        break;
                    case 3:
                    case 31:
                        f_ResolveActorPairContactMode1(e, o);
                        break;
                    case 47:
                    case 48:
                        if (e->variant == 0x2D) {
                            break;
                        }
                        if (e->variant == 8) {
                            break;
                        }
                        if (e->variant == 0x21) {
                            if (f_ResolveActorPairCylinderContactClass(e, o, 0) >= 0) {
                                e->flags = 2;
                                e->state = 2;
                                e->subState = 1;
                                e->step = 0;
                            }
                        } else if (f_ResolveActorPairContactMode1(e, o) == 2) {
                            e->onGround = 1;
                        }
                        break;
                    case 65:
                        if (e->variant == 0x21 && f_TestActorPairCylinderOverlap(e, o) != 0) {
                            e->flags = 2;
                            e->state = 2;
                            e->step = 0;
                            if (o->behaviour == 0) {
                                e->subState = 1;
                            } else {
                                e->subState = 2;
                            }
                        }
                        break;
                    case 68:
                        if (f_TestActorPairCylinderOverlap(e, o) != 0) {
                            if (g_Tomba[0x78] == 0 || e != *(u8 **)(g_Tomba + 0x10)) {
                                if (e->state < 3) {
                                    e->flags = 2;
                                    e->state = 3;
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

/* Two bodies that touch: which one is pushed and to where. Returns -1 nothing, 0 side by side, 2 a on b, 3 b
 * on a. */
s32 f_ResolveBlockToBlockContact(u8 *a, u8 *b, s32 flags)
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

    /* the distance on the ground */
    dx = U16_AT(a, 0x2E) - U16_AT(b, 0x2E);
    dz = U16_AT(a, 0x36) - U16_AT(b, 0x36);
    mask = 0;
    r = SquareRoot0(dx * dx + dz * dz);
    ar = U16_AT(a, 0x80);
    br = U16_AT(b, 0x80);
    /* dy, h: the overlap in height */
    if (r > S16_AT(a, 0x80) + S16_AT(b, 0x80)) {
        return -1;
    }
    dy = U16_AT(a, 0x32) - U16_AT(b, 0x32);
    bh = U16_AT(b, 0x84); ah = U16_AT(a, 0x84); h = bh + U16_AT(a, 0x86) - ah;
    if ((u16)(dy + h) > S16_AT(a, 0x86) + S16_AT(b, 0x86)) {
        goto retm1;
    }
    s = ar + br - r;
    /* which one is above */
    if (dy < 0) {
        dy = -dy;
        e = h;
        f = -h;
    } else {
        f = e = ah + (U16_AT(b, 0x86) - bh);
    }
    k = e - dy;
    ang = ratan2(-dz, dx);
    {
        s32 q = S16_AT(a, 0x44);
        g_ContactAngle_s32 = ang;
        /* mask: 1 = a moves, 2 = b moves */
        if (q != 0) {
            mask = 1;
        }
    }
    if (S16_AT(b, 0x44) != 0) {
        mask |= 2;
    }
    /* only one edge touches: nothing */
    if (k < 0x14) {
        if (s < 0x61) {
        retm1:
            return -1;
        }
    } else if (s < k) {
        /* side by side: the one that moves is put next to the other */
        if (mask != 2) {
            {
                s32 m2 = (rcos(ang) * (S16_AT(a, 0x80) + S16_AT(b, 0x80))) >> 12;
                s32 t2 = rsin(g_ContactAngle_s32) * (S16_AT(a, 0x80) + S16_AT(b, 0x80));
                S16_AT(a, 0x2E) = U16_AT(b, 0x2E) + m2;
                S16_AT(a, 0x36) = U16_AT(b, 0x36) - (t2 >> 12);
            }
        } else {
            {
                s32 m2 = (rcos(ang) * (S16_AT(a, 0x80) + S16_AT(b, 0x80))) >> 12;
                s32 t2 = rsin(g_ContactAngle_s32) * (S16_AT(a, 0x80) + S16_AT(b, 0x80));
                S16_AT(b, 0x2E) = U16_AT(a, 0x2E) - m2;
                S16_AT(b, 0x36) = U16_AT(a, 0x36) + (t2 >> 12);
            }
        }
        /* which side it is on: 2 or 3 */
        if (a[2] == 8) {
            a[0x5F] = f_TestWrappedAngleSide((s16)g_ContactAngle_s32, S16_AT(a, 0x56), 1) + 2;
        } else {
            if (flags & 2) {
                v = f_TestWrappedAngleSide((s16)g_ContactAngle_s32, S16_AT(a, 0x60), 1) + 2;
                if (S16_AT(a, 0x44) != 0) {
                    if (S16_AT(a, 0x44) >= 0) {
                        w = 2;
                    } else {
                        w = 3;
                    }
                    if (v == w) {
                        a[0x5F] = v;
                    }
                } else {
                    a[0x5F] = f_TestWrappedAngleSide((s16)g_ContactAngle_s32, S16_AT(a, 0x60), 1) + 2;
                }
            } else {
                a[0x5F] = f_TestWrappedAngleSide((s16)g_ContactAngle_s32, S16_AT(a, 0x60), 1) + 2;
            }
        }
        /* the same for b */
        if (flags & 2) {
            v = 3 - (a[0x5F] & 1);
            if (S16_AT(b, 0x44) == 0) {
                b[0x5F] = v;
            } else if (S16_AT(b, 0x44) >= 0) {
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
        /* the ice block (0x2F) and kind 0x30 stop each other */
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
    /* one on top of the other */
    if (f <= 0) {
        S16_AT(a, 0x32) = U16_AT(b, 0x32) + f;
        a[0x29] |= 0x80;
        if (!(flags & 1)) {
            b[0x29] |= 1;
        }
        return 2;
    }
    S16_AT(b, 0x32) = U16_AT(a, 0x32) - f;
    a[0x29] |= 1;
    b[0x29] |= 0x80;
    return 3;
}

#define BLK(a, ang) \
    (a)[0x2B] = (ang) >> 4; \
    (a)[0] = 2; \
    (a)[4] = 2; \
    (a)[5] = 2; \
    (a)[6] = 0
s32 f_ClassifyBlockContactSide(u8 *a, u8 *b)
{
    s16 dx, dz, dy, e, f;
    u16 h, bh, ah;
    u16 r;
    s16 s, k;
    s32 m, t;
    s32 ang;

    dx = U16_AT(a, 0x2E) - U16_AT(b, 0x2E);
    dz = U16_AT(a, 0x36) - U16_AT(b, 0x36);
    r = SquareRoot0(dx * dx + dz * dz);
    if (r > S16_AT(a, 0x80) + S16_AT(b, 0x80)) {
        return -1;
    }
    dy = U16_AT(a, 0x32) - U16_AT(b, 0x32);
    bh = U16_AT(b, 0x84); ah = U16_AT(a, 0x84); h = bh + U16_AT(a, 0x86) - ah;
    if ((u16)(dy + h) > S16_AT(a, 0x86) + S16_AT(b, 0x86)) {
        return -1;
    }
    s = U16_AT(a, 0x80) + U16_AT(b, 0x80) - r;
    if (dy < 0) {
        dy = -dy;
        e = h;
        f = -h;
    } else {
        f = e = ah + (U16_AT(b, 0x86) - bh);
    }
    k = e - dy;
    ang = ratan2(-dz, dx);
    g_ContactAngle_s32 = ang;
    if (s < k) {
        if (s >= 0x29) {
            BLK(a, ang);
        } else {
            s32 d;
            m = (rcos(ang) * (S16_AT(a, 0x80) + S16_AT(b, 0x80))) >> 12;
            t = rsin(g_ContactAngle_s32) * (S16_AT(a, 0x80) + S16_AT(b, 0x80));
            d = (s16)g_ContactAngle_s32;
            S16_AT(a, 0x2E) = U16_AT(b, 0x2E) + m;
            S16_AT(a, 0x36) = U16_AT(b, 0x36) - (t >> 12);
            a[0x5F] = f_TestWrappedAngleSide(d, S16_AT(a, 0x60), 1) + 2;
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
            S16_AT(a, 0x32) = U16_AT(b, 0x32) + f;
            a[0x29] = 1;
        }
        return 2;
    }
    if (k >= 0x29) {
        BLK(a, ang);
    } else {
        S16_AT(a, 0x32) = U16_AT(b, 0x32) + f;
    }
    return 3;
}

extern u8 D_80140E38_u8;
extern u8 **D_80140E3C_u8PtrPtr;
void f_DispatchBlockToBlockContacts(void)
{
    u8 **l;
    u8 **m;
    u8 *x;
    u8 *y;
    u8 n = D_80140E38_u8;

    g_ActorLoopCount2 = n;
    if (n < 2) {
        return;
    }
    l = D_80140E3C_u8PtrPtr;
    for (g_ActorLoopCount2 = n - 1; g_ActorLoopCount2 != 0; g_ActorLoopCount2--) {
        x = *l++;
        if (x[0] & 1) {
            m = l;
            for (g_ActorLoopCount = g_ActorLoopCount2; g_ActorLoopCount != 0;) {
                y = *m;
                g_ActorLoopCount--;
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
                        f_ClassifyBlockContactSide(x, y);
                        break;
                    }
                    break;
                case 8:
                case 0x2E:
                    switch (y[2]) {
                    case 8:
                    case 0x2E:
                        f_ResolveBlockToBlockContact(x, y, 0);
                        break;
                    case 0x2F:
                    case 0x30:
                        f_ResolveBlockToBlockContact(x, y, 1);
                        break;
                    case 0x2D:
                        f_ClassifyBlockContactSide(y, x);
                        break;
                    }
                    break;
                case 0x2F:
                case 0x30:
                    switch (y[2]) {
                    case 0x2D:
                        f_ClassifyBlockContactSide(y, x);
                        break;
                    case 8:
                    case 0x2E:
                        f_ResolveBlockToBlockContact(y, x, 1);
                        break;
                    case 0x2F:
                    case 0x30:
                        f_ResolveBlockToBlockContact(x, y, 2);
                        break;
                    }
                    break;
                }
            }
        }
    }
}

void f_DispatchToradakoPairContacts(void)
{
    u8 **l;
    u8 **m;
    Actor *a;
    Actor *b;

    u8 n = g_ActorListACount;
    g_ActorLoopCount2 = n;
    if (n >= 2) {
        l = g_ActorListA;
        for (g_ActorLoopCount2 = n - 1; g_ActorLoopCount2 != 0; g_ActorLoopCount2--) {
            a = *l++;
            if (a->flags != 2 && a->flags != 7) {
                g_ActorLoopCount = g_ActorLoopCount2;
                m = l;
                while (g_ActorLoopCount != 0) {
                    b = *m;
                    g_ActorLoopCount--;
                    m++;
                    if (b->flags != 2 && b->flags != 7) {
                        if (a->variant != 8) {
                            if (a->variant == 0x2D && b->variant == 8) {
                                f_ResolveActorPairCylinderContactClass(a, b, 2);
                            }
                        } else if (b->variant == 0x2D) {
                            f_ResolveActorPairCylinderContactClass(b, a, 2);
                        }
                    }
                }
            }
        }
    }
}

extern u16 g_PurifiedAreas;
/* f_HurtTombaAndRetireProjectile, inlined */
static inline void f_HurtTombaAndRetireProjectile_inl(Tomba *tomba, Actor *actor) {
    if (!(tomba->appearanceFlags & 0x200) && (f_TestActorCylinderOverlap(tomba, actor) != 0) && !(tomba->flags & 6)) {
        tomba->hitAngle = (s8) (g_ContactAngle_s32 >> 4);
        f_TryApplyTombaActorDamage(tomba, 0, 1, 1);
        f_ApplyTombaStatusCommand(tomba, 0);
        actor->flags = 2;
        actor->state = 2;
        actor->subState = 0;
        actor->step = 0;
    }
}
void f_DispatchTombaEnemyContacts(Tomba *tomba)
{
    u8 **l = g_ActorListA;
    Actor *b;
    u16 f;

    g_ActorLoopCount = g_ActorListACount;
    while (g_ActorLoopCount != 0) {
        b = *l;
        g_ActorLoopCount--;
        l++;
        if (!(b->flags & 1)) {
            continue;
        }
        if (b->allocClass == 9) {
            if (!(AS_S16(tomba->appearanceFlags) & 0x8200)) {
                f_HandleTombaPushableContact(tomba, b);
            }
            continue;
        }
        switch (b->variant) {
        case 1:
            f = tomba->appearanceFlags;
            if (f & 0x200) {
                break;
            }
            if (f & 0x8000) {
                f_ResolveTombaRadialContactAndSide(tomba, b);
            } else if (f_ResolveTombaConfiguredActorContact(tomba, b, 0x80) == 3) {
                b->contactSide = f_TestWrappedAngleSide((s16)g_ContactAngle_s32, tomba->planeYaw, 1) + 2;
            }
            break;
        case 8:
            f_ResolveTombaType8ActorContact(tomba, b);
            break;
        case 0x2E:
            if (g_PurifiedAreas & 0x20) {
                f_ResolveTombaConfiguredActorContact(tomba, b, 0x40);
            } else if (b->flags & 2) {
                f_ResolveTombaConfiguredActorContact(tomba, b, 1);
            } else {
                f_ResolveTombaConfiguredActorContact(tomba, b, 2);
            }
            break;
        case 0x2D:
            f_HandleTombaWashingKujaraContact(tomba, b);
            break;
        case 0x21:
            f_HurtTombaAndRetireProjectile_inl(tomba, b);
            break;
        case 0x42:
            f_HandleTombaToradakoContact(tomba, b);
            break;
        case 0x32:
            f_ResolveObjectContact(tomba, b);
            break;
        case 0x50:
            f_ResolveTombaConfiguredActorContact(tomba, b, 0);
            break;
        }
    }
}

extern u8 *D_1F800184;
extern s32 f_TestObjectCylinderContact();
/* Contacts of Tomba with the objects of the area, by their kind (b->variant). */
void f_DispatchTombaSceneryContacts(Tomba *tomba)
{
    u8 **l;
    Actor *b;

    l = g_ActorListB;
    g_ActorLoopCount = g_ActorListBCount;
    while (g_ActorLoopCount != 0) {
        b = *l;
        g_ActorLoopCount--;
        l++;
        if (!(b->flags & 1)) {
            continue;
        }
        switch (b->variant) {
        case 3:
            f_ResolveTombaBlockContact(tomba, b, AS_S32(b->parts[0]));
            break;
        case 0xE:
        case 0xF:
            f_ArmTombaFacingInteraction44(tomba, b);
            break;
        case 0xC:
            f_ResolveTombaPlaneTransitionActorContact(tomba, b);
            break;
        case 0x12:
            f_ResolveTombaType12ActorContact(tomba, b);
            break;
        case 0x44: /* marks that he is in it, or in an interior puts him down at its height */
            if (!(b->flags & 2) && f_TestActorCylinderOverlap(tomba, b) != 0) {
                if (g_SceneState[0xE] == 0 || tomba->supportKind == 4) {
                    do { b->onGround = 1; } while (0);
                } else if (b->y > tomba->y) {
                    tomba->y = b->y;
                }
            }
            break;
        case 0x18:
            f_TestAndMarkTombaActorCylinderOverlap(tomba, b);
            break;
        case 0x1F:
            f_MarkActorOnTombaRadialContact(tomba, b);
            break;
        case 0x2F: /* the ice block and kind 0x30: he pushes them when he runs into them with animation 0xC6 */
        case 0x30:
            {
                u8 s = b->onGround;
                if (f_TestObjectCylinderContact(tomba, b) == 1) {
                    if (AS_S32(tomba->supportTarget) != 0) {
                        break;
                    }
                    if (b->variant == 0x30) {
                        break;
                    }
                    if (b->onGround & 1) {
                        break;
                    }
                    if ((tomba->contactSide & 1) == tomba->facing && tomba->animation == 0xC6) {
                        tomba->contactSide |= 8;
                        b->contactSide = b->contactSide | ((3 - (tomba->contactSide & 1)) << 4) | 0x80;
                        g_SceneState[0x16] = 0;
                    }
                }
                b->onGround |= s;
            }
            break;
        case 0x38: /* the place that heals him: go in by himself (f_UpdateTombaRestUntilHealed) */
            {
                u16 t;
                if ((u16)(tomba->z - b->z + (tomba->radius + b->radius)) > tomba->width + b->width) {
                    break;
                }
                if ((u16)(tomba->x - b->x + 0x258) >= 0x4B1) {
                    break;
                }
                if ((u16)(tomba->y - b->y + (tomba->heightOffset + b->heightOffset)) > tomba->height + b->height) {
                    break;
                }
                b->hitAngle = 1;
                if (g_ScriptedInteractionMode != 0) {
                    break;
                }
                D_1F80018E = -0x3F00;
                t = tomba->planeYaw;
                D_1F800184 = b;
                g_SceneState[0x38] = 0x4A;
                D_1F80018C = t - 0x400;
            }
            break;
        case 0x41: /* platforms */
            f_HandleTombaElectricObjectContact(tomba, b);
            break;
        case 9:
        case 0x32:
            f_ArmTombaFacingInteraction45(tomba, b);
            break;
        case 0x67: /* a round object: standing on it, or stopped by it */
            {
                s16 dx = tomba->x - b->x;
                s16 dz = tomba->z - b->z;
                u16 d = SquareRoot0(dx * dx + dz * dz);
                if (d > tomba->radius + 0xC8) {
                    break;
                }
                if ((u16)(tomba->heightOffset + (tomba->y - b->y + 0x140)) > tomba->height + 0x140) {
                    break;
                }
                {
                    u8 one = 1;
                    {
                        Actor *q = b;
                        do { q->onGround = one; } while (0);
                    }
                }
                f_ResolveTombaRadialContactAndSide(tomba, b);
            }
            break;
        case 0x5B:
            f_PushTombaAboveOrBelowObject(tomba, b);
            break;
        }
    }
}

extern u8 *g_ActiveWorldActors;
/* f_HandleAttackOnShieldedObject, inlined */
static inline void f_HandleAttackOnShieldedObject_inl(Actor *actor, Actor *other) {
    s32 var_v0;

    if (f_TestActorCylinderOverlap(actor, other) != 0) {
        if (other->flags & 0xA) {
            var_v0 = f_ApplyActiveColliderImpactResponse(actor, other, 0, 0);
        } else {
            var_v0 = f_ApplyActiveColliderBlockingResponse(actor, other, 0, 1);
        }
        if (!(var_v0 & 0x80)) {
            g_ActorLoopCount = 0;
        }
    }
}
/* f_HandleAttackOnStunnableObject, inlined */
static inline void f_HandleAttackOnStunnableObject_inl(Actor *actor, Actor *other)
{
    if (f_TestActorCylinderOverlap(actor, other) != 0) {
        if (!(f_ApplyActiveColliderBlockingResponse(actor, other, 0, 4) & 4)) {
            other->hitAngle = 10;
        }
        g_ActorLoopCount = 0;
    }
}
void f_DispatchAttackObjectContacts(void)
{
    Actor *a;
    u8 **p;
    Actor *b;
    if (*(s16 *)&g_ActorListACount == 0) {
        return;
    }
    for (a = g_ActiveWorldActors; a != NULL; a = a->next) {
        if ((a->flags & 1) && a->hitAngle == 0) {
            p = g_ActorListA;
            g_ActorLoopCount = g_ActorListACount;
            while (g_ActorLoopCount != 0) {
                b = *p;
                g_ActorLoopCount--;
                p++;
                if (b->flags & 1) {
                    switch (b->variant) {
                    case 8:
                        f_ResolveActiveColliderConfiguredActorContact(a, b, 0x100);
                        break;
                    case 0x2D:
                        f_HandleAttackOnStunnableObject_inl(a, b);
                        break;
                    case 0x42:
                        f_HandleAttackOnShieldedObject_inl((s32)a, b);
                        break;
                    case 0x2E:
                        if (g_PurifiedAreas & 0x20) {
                            f_HandleAttackOnShieldedObject_inl((s32)a, b);
                        } else {
                            f_ResolveActiveColliderActorContact(a, b, 0);
                        }
                        break;
                    case 0x50:
                        f_ApplyActiveColliderImpactIfVulnerable(a, b);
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
    return (u8 *)&g_GameState;
}
/* Contacts of the creatures with the objects of the area, by the kind of the object (b->variant). */
void f_DispatchAttackSceneryContacts(void)
{
    Actor *a;
    u8 **l;
    Actor *b;
    s32 r;
    s32 t;
    s32 q;

    if (g_ActorListBCount_s16 == 0) {
        return;
    }
    /* every creature that can be touched */
    for (a = g_ActiveWorldActors; a != 0; a = a->next) {
        if ((a->flags & 1) && a->hitAngle == 0) {
            l = g_ActorListB;
            g_ActorLoopCount = *(u8 *)&g_ActorListBCount_s16;
            while (g_ActorLoopCount != 0) {
                b = *l;
                g_ActorLoopCount--;
                l++;
                if (b->flags & 1) {
                    switch (b->variant) {
                    case 3: /* a part that swings: pushes it, or throws it away if it moves */
                        if (f_TestActorAgainstPartCylinderBounds(a, b, AS_S32(b->parts[0])) != 0) {
                            if (b->unk62 == 0) {
                                f_ApplyActiveColliderBlockingResponse(a, b, 0, 5);
                            } else {
                                f_ApplyActiveColliderImpactResponse(a, b, AS_S32(b->parts[0]), 0x400);
                                t = g_ContactAngle_s32;
                                b->hitAngle = 1;
                                b->animation = t >> 4;
                                if (a->behaviour != 0) {
                                    b->hitAngle = 0x81;
                                }
                            }
                            g_ActorLoopCount = 0;
                        }
                        break;
                    case 0xC: /* a plane change */
                        f_ResolveActiveColliderOffsetActorContact(a, b);
                        break;
                    case 0x2F: /* the ice block, by the kind of the other one */
                        if (f_TestActorCylinderOverlap(a, b) != 0) {
                            switch (a->variant) {
                            case 1: /* stopped by it */
                            case 7:
                                f_ApplyActiveColliderBlockingResponse(a, b, 0, 0);
                                if (a->behaviour == 0) {
                                    b->subStep = 1;
                                } else {
                                    b->subStep = 2;
                                }
                                a->hitAngle = 2;
                                g_ActorLoopCount = 0;
                                break;
                            case 0:
                            case 3:
                                f_ApplyActiveColliderBlockingResponse(a, b, 0, 0);
                                b->subStep = 2;
                                g_ActorLoopCount = 0;
                                break;
                            case 2: /* thrown away */
                            case 4:
                            case 5:
                            case 6:
                            case 0xA:
                                f_ApplyActiveColliderImpactResponse(a, b, 0, 0);
                                g_ActorLoopCount = 0;
                                break;
                            case 8:
                                f_ApplyActiveColliderBlockingResponse(a, b, 0, 0);
                                b->subStep = 2;
                                a->hitAngle = 2;
                                g_ActorLoopCount = 0;
                                break;
                            case 9:
                                f_ApplyActiveColliderBlockingResponse(a, b, 0, 0);
                                b->subStep = 2;
                                break;
                            }
                        }
                        break;
                    case 0x30: /* kind 0x30 */
                        if (f_TestActorCylinderOverlap(a, b) != 0) {
                            if (GS()[3] != 0) {
                                r = f_ApplyActiveColliderImpactResponse(a, b, 0, 0);
                            } else if (a->variant == 3 || a->variant == 9) {
                                r = f_ApplyActiveColliderBlockingResponse(a, b, 0, 0);
                            } else {
                                r = f_ApplyActiveColliderImpactResponse(a, b, 0, 0);
                                b->hitAngle = 1;
                            }
                            if (!(r & 0x80)) {
                                g_ActorLoopCount = 0;
                            }
                        }
                        break;
                    case 0x41: /* a platform */
                        if (a->variant == 0 || b != D_800E7FD8) {
                            if (f_TestActorCylinderOverlap(a, b) != 0) {
                                if (GS()[3] != 0) {
                                    q = f_ApplyActiveColliderImpactResponse(a, b, 0, 0) & 0x80;
                                } else if (b->behaviour != 0) {
                                    q = f_ApplyActiveColliderBlockingResponse(a, b, 0, 1) & 0x80;
                                } else {
                                    /* contactSide 0x10: put on top of it */
                                    if (a->contactSide == 0x10) {
                                        a->x = b->x;
                                        a->z = b->z;
                                        a->y = a->heightOffset + (b->y + (b->height - b->heightOffset));
                                    }
                                    q = f_ApplyActiveColliderBlockingResponse(a, b, 0, 0x1101) & 0x80;
                                }
                                if (!q) {
                                    g_ActorLoopCount = 0;
                                }
                            }
                        }
                        break;
                    case 0x12: /* others */
                    case 0x67:
                        f_ResolveActiveColliderActorContact(a, b, 0);
                        break;
                    }
                }
            }
        }
    }
}

extern u8 *D_1F800080_u8Ptr;
s32 f_TryHangTombaOnSlopedSupport(Tomba *tomba, u8 *b)
{
    s32 k;

    if (!f_TestTombaSupportPointAgainstActorBounds(tomba, b)) {
        return 0;
    }
    if (tomba->facing == 0) {
        if (b[0x5F] && (b[0x5F] & 1)) {
            return 0;
        }
    } else {
        if (b[0x5F] && !(b[0x5F] & 1)) {
            return 0;
        }
    }
    k = 0x28;
    if (AS_S16(tomba->appearanceFlags) < 0) {
        k = 0x14;
    }
    if (k - *(s16 *)(b + 0x84) >= tomba->supportOffsetY && !(b[0x29] & 1)) {
        tomba->unk15C = 2;
        tomba->supportOffsetY = k - *(u16 *)(b + 0x84);
    } else {
        tomba->unk15C = 1;
    }
    tomba->supportKind = 10;
    D_1F800080_u8Ptr = b;
    if (tomba->facing) {
        tomba->rotZ = (0x1000 - *(volatile u16 *)&(*(u16 *)(b + 0x58))) & 0xFFF;
    } else {
        tomba->rotZ = *(u16 *)(b + 0x58);
    }
    g_ActorLoopCount = 0;
    return 1;
}

/* Looks for an actor that Tomba can hold on to or stand on. */
u8 *f_FindTombaSupportActor(Tomba *tomba)
{
    u8 **l = g_ActorListBPrevious;
    u8 *p;

    g_ActorLoopCount = g_ActorListBPreviousCount;
    while (g_ActorLoopCount != 0) {
        p = *l;
        g_ActorLoopCount--;
        l++;
        if (p[0] & 1) {
            s32 t = p[2];

            if (t >= 0x2F) {
                if (t >= 0x31) {
                    if (t == 0x41 && p[0x5E] == 0 && f_TestTombaSupportPointAgainstActorBounds(tomba, p) != 0) {
                        s32 v = D_1F80008C;

                        p[0x29] = 1;
                        p[0x2B] = (v + 0x800) >> 4;
                        tomba->supportOffsetY = -0x1B;
                        {
                            s16 r = *(s16 *)(p + 0x80) + tomba->radius - 0xC;

                            tomba->supportKind = 1;
                            tomba->unk15C = 0;
                            D_1F800080 = p;
                            g_ActorLoopCount = 0;
                            tomba->supportDistance = r;
                        }
                    }
                } else {
                    f_TryHangTombaOnSlopedSupport(tomba, p);
                }
            }
        }
    }
    return D_1F800080;
}

extern s32 D_80140D38[];
extern s16 D_80140E38;
extern void *D_80140E3C;
/* The contact tests of this area: Tomba and the actor lists against each other. */
void f_RunAreaActorContacts(void) {
    Tomba *tomba = g_Tomba;

    f_PrepareTombaCollisionFrame(tomba);
    f_DispatchBlockToBlockContacts();
    switch (g_Tomba[0]) {
    default:
    case 1:
    case 3:
    case 4:
    case 5:
    case 7:
        f_ResolveTombaClass5ActorContacts(tomba);
        f_DispatchTombaEnemyContacts(tomba);
    case 2:
        if (AS_U32(tomba->supportTarget) < 2 || tomba->supportKind == 10) {
            f_DispatchTombaSceneryContacts(tomba);
        }
    case 0:
    case 6:
        break;
    }
    f_ResolveFlag40ActorClass5Contacts();
    f_DispatchAttackObjectContacts();
    f_DispatchAttackSceneryContacts();
    f_SnapListCActorsOntoCylinders();
    f_DispatchTombaObjectContacts();
    f_DispatchToradakoPairContacts();
    f_HandleSummitFloorAndEdges(tomba);
    D_80140E3C = &D_80140D38[0x40];
    D_80140E38 = 0;
}

void f_ResetBlockContactList(void)
{
    D_80140E3C = &D_80140D38[0x40];
    D_80140E38 = 0;
}

void f_AddActorToContactList(Actor *actor) {
    void *temp_a0;

    if (D_80140E38 < 0x40) {
        temp_a0 = D_80140E3C;
        D_80140E3C = temp_a0 - 4;
        S32_AT(temp_a0, -4) = actor;
        D_80140E38 = (u16) D_80140E38 + 1;
    }
}

extern u8 g_InsideWeaponlessInterior;
void f_LowerTombaUnderObject(u8 *a0, u8 *a1)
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

void f_ClampTombaInInterior(Tomba *tomba)
{
    u8 *g;
    s32 h;

    if (tomba->flags == 2) {
        return;
    }
    g = g_SceneState;
    h = *(u16 *)(g + 0xA);
    if (g[0xF] != 0) {
        if (g[0xF] != 2) {
            return;
        }
        if (g_EventStaticExplosion != 0xFF) {
            if (tomba->x < 0x2D2C) {
                tomba->x = 0x2D2B;
            }
            if (tomba->z >= 0x4B34) {
                tomba->z = 0x4B34;
            }
        }
    }
    if (!(tomba->airState & 1) && tomba->y >= (s16)h - tomba->bodyHeight) {
        tomba->y = h - tomba->bodyHeight;
        f_ApplyTombaSupportedContactState(tomba, tomba, h);
    }
}

extern s16 g_ContactAngle_s16;
void f_HandleTombaSpikedObjectContact(Tomba *tomba, Actor *actor)
{
    u16 f = tomba->appearanceFlags;

    if (!(f & 0x200)) {
        if (f & 0x8000) {
            f_ResolveTombaRadialContactAndSide(tomba, actor);
            return;
        }
        if (f_ResolveTombaConfiguredActorContact(tomba, actor, 0x80) == 3) {
            actor->contactSide = f_TestWrappedAngleSide(g_ContactAngle_s16, tomba->planeYaw, 1) + 2;
        }
    }
}

void f_HurtTombaAndRetireProjectile(Tomba *tomba, void *arg1) {
    if (!(tomba->appearanceFlags & 0x200) && (f_TestActorCylinderOverlap() != 0) && !(tomba->flags & 6)) {
        tomba->hitAngle = (s8) ((s32) *((s32 *)g_ContactAngle) >> 4);
        f_TryApplyTombaActorDamage(tomba, 0, 1, 1);
        f_ApplyTombaStatusCommand(tomba, 0);
        S8_AT(arg1, 0) = 2;
        S8_AT(arg1, 4) = 2;
        S8_AT(arg1, 5) = 0;
        S8_AT(arg1, 6) = 0;
    }
}

void f_ShowPushHintNearObject(u8 *a, u8 *b) {
    u16 t;
    if ((u16)(U16_AT(a, 0x36) - U16_AT(b, 0x36) + (U16_AT(a, 0x80) + U16_AT(b, 0x80))) > S16_AT(a, 0x82) + S16_AT(b, 0x82)) {
        return;
    }
    if ((u16)(U16_AT(a, 0x2E) - U16_AT(b, 0x2E) + 0x258) >= 0x4B1) {
        return;
    }
    if ((u16)(U16_AT(a, 0x32) - U16_AT(b, 0x32) + (U16_AT(a, 0x84) + U16_AT(b, 0x84))) > S16_AT(a, 0x86) + S16_AT(b, 0x86)) {
        return;
    }
    b[0x2B] = 1;
    if (g_ScriptedInteractionMode != 0) {
        return;
    }
    D_1F80018E = -0x3F00;
    t = U16_AT(a, 0x140);
    D_1F800184 = b;
    D_800BF840 = 0x4A;
    D_1F80018C = t - 0x400;
}

extern u8 D_800BF81E;
void f_HandleTombaIceBlockPush(Tomba *tomba, Actor *actor) {
    u8 s = actor->onGround;
    if (f_TestObjectCylinderContact(tomba, actor) == 1) {
        if (AS_S32(tomba->supportTarget) != 0) {
            return;
        }
        if (actor->variant == 0x30) {
            return;
        }
        if (actor->onGround & 1) {
            return;
        }
        if ((tomba->contactSide & 1) == tomba->facing && tomba->animation == 0xC6) {
            tomba->contactSide |= 8;
            actor->contactSide = actor->contactSide | ((3 - (tomba->contactSide & 1)) << 4) | 0x80;
            D_800BF81E = 0;
        }
    }
    actor->onGround |= s;
}

extern s32 g_FileTableEntry10;
extern u8 D_80140E40_u8Array[];
extern u8 D_800BFA49;
void f_UpdateKujaraSummitRareShrimpActor();
extern u16 g_GroundYaw;
extern u16 g_GroundPitch;
void f_HandleAttackOnStunnableObject(Actor *actor, Actor *other)
{
    if (f_TestActorCylinderOverlap(actor, other) != 0) {
        if (!(f_ApplyActiveColliderBlockingResponse(actor, other, 0, 4) & 4)) {
            other->hitAngle = 10;
        }
        *((s8 *)g_ActorLoopCount_u8) = 0;
    }
}

extern u8 g_TimeStopped;
void f_HandleAttackOnIceBlock(Actor *actor, Actor *other)
{
    s32 r;

    if (f_TestActorCylinderOverlap() == 0) {
        return;
    }
    if (g_TimeStopped != 0) {
        r = f_ApplyActiveColliderImpactResponse(actor, other, 0, 0);
    } else if (other->behaviour != 0) {
        r = f_ApplyActiveColliderBlockingResponse(actor, other, 0, 1);
    } else {
        if (actor->contactSide == 0x10) {
            actor->x = other->x;
            actor->z = other->z;
            actor->y = actor->heightOffset + (other->y + (other->height - other->heightOffset));
        }
        r = f_ApplyActiveColliderBlockingResponse(actor, other, 0, 0x1101);
    }
    if (!(r & 0x80)) {
        g_ActorLoopCount = 0;
    }
}

/* Puts the actor on top of any list A cylinder it stands on. */
void f_SnapActorOntoListACylinders(Actor *a0)
{
    u8 **list;
    Actor *e;

    for (g_ActorLoopCount = g_ActorListBCount; g_ActorLoopCount != 0; g_ActorLoopCount--) {
    }
    list = g_ActorListA;
    g_ActorLoopCount = g_ActorListACount;
    while (g_ActorLoopCount != 0) {
        e = *list++;
        g_ActorLoopCount--;
        if ((e->flags & 1) && e->variant == 8) {
            f_SnapActorOntoCylinderTop(a0, e);
        }
    }
}

void f_HandleAttackOnShieldedObject(Actor *actor, Actor *other) {
    s32 var_v0;

    if (f_TestActorCylinderOverlap() != 0) {
        if (other->flags & 0xA) {
            var_v0 = f_ApplyActiveColliderImpactResponse(actor, other, 0, 0) & 0x80;
        } else {
            var_v0 = f_ApplyActiveColliderBlockingResponse(actor, other, 0, 1) & 0x80;
        }
        if (var_v0 == 0) {
            *((s8 *)g_ActorLoopCount_u8) = 0;
        }
    }
}

void f_HandleAttackOnWashingTarget(Actor *actor, Actor *other)
{
    if (f_TestActorAgainstPartCylinderBounds(actor, other, other->parts[0]) != 0) {
        if (other->unk62 == 0) {
            f_ApplyActiveColliderBlockingResponse(actor, other, 0, 5);
            g_ActorLoopCount = 0;
        } else {
            s32 v;
            f_ApplyActiveColliderImpactResponse(actor, other, other->parts[0], 0x400);
            v = g_ContactAngle_s32;
            other->hitAngle = 1;
            other->animation = v >> 4;
            if (actor->behaviour != 0) {
                other->hitAngle = 0x81;
            }
            g_ActorLoopCount = 0;
        }
    }
}

void f_RetireActorOnObjectTouch(void *arg0, void *arg1) {
    if (f_TestActorPairCylinderOverlap() != 0) {
        S8_AT(arg0, 0) = 2;
        S8_AT(arg0, 4) = 2;
        S8_AT(arg0, 6) = 0;
        if (U8_AT(arg1, 0x5E) == 0) {
            S8_AT(arg0, 5) = 1;
            return;
        }
        S8_AT(arg0, 5) = 2;
    }
}

void f_HandleAttackOnKujaraByWeapon(Actor *actor, Actor *other)
{
    if (f_TestActorCylinderOverlap() == 0) {
        return;
    }
    switch (actor->variant) {
    case 1:
    case 7:
        f_ApplyActiveColliderBlockingResponse(actor, other, 0, 0);
        if (actor->behaviour != 0) {
            other->subStep = 2;
        } else {
            other->subStep = 1;
        }
        actor->hitAngle = 2;
        g_ActorLoopCount = 0;
        break;
    case 0:
    case 3:
        f_ApplyActiveColliderBlockingResponse(actor, other, 0, 0);
        other->subStep = 2;
        g_ActorLoopCount = 0;
        break;
    case 2:
    case 4:
    case 5:
    case 6:
    case 10:
        f_ApplyActiveColliderImpactResponse(actor, other, 0, 0);
        g_ActorLoopCount = 0;
        break;
    case 8:
        f_ApplyActiveColliderBlockingResponse(actor, other, 0, 0);
        other->subStep = 2;
        actor->hitAngle = 2;
        g_ActorLoopCount = 0;
        break;
    case 9:
        f_ApplyActiveColliderBlockingResponse(actor, other, 0, 0);
        other->subStep = 2;
        break;
    }
}

void f_UpdateReturnedKujaraActor();
extern u8 g_TombaZone;
void f_UpdateKujaraSummitMechanismActor();
void f_RemoveObjectTouchedByTomba(Actor *actor)
{
    Tomba *tomba;

    if (f_TestActorPairCylinderOverlap(actor)) {
        tomba = g_Tomba;
        if ((tomba->interaction == 0 || actor != tomba->linked) && actor->state < 3) {
            actor->flags = 2;
            actor->state = 3;
        }
    }
}

void f_AttachTombaToSupportTop(Tomba *tomba, u8 *b)
{
    if (b[0x5E] == 0 && f_TestTombaSupportPointAgainstActorBounds(tomba, b) != 0) {
        s16 h;
        b[0x2B] = (D_1F80008C + 0x800) >> 4;
        b[0x29] = 1;
        tomba->supportOffsetY = -0x1B;
        h = *(s16 *)(b + 0x80) + tomba->radius;
        tomba->supportKind = 1;
        tomba->unk15C = 0;
        D_1F800080 = b;
        g_ActorLoopCount = 0;
        tomba->supportDistance = h - 0xC;
    }
}

s32 f_FindSlopedSupportForTomba(Tomba *tomba)
{
    u8 **l = g_ActorListBPrevious;
    u8 *e;

    g_ActorLoopCount = g_ActorListBPreviousCount;
    while (g_ActorLoopCount != 0) {
        e = *l;
        g_ActorLoopCount--;
        l++;
        if (e[0] & 1) {
            s32 k = e[2];
            if (k < 0x31) {
                if (k >= 0x2F) {
                    if (f_TryHangTombaOnSlopedSupport(tomba, e)) {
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
extern s32 D_1F800184_s32;
extern u8 D_1F80019C;
extern u16 D_1F800210;
extern u8 g_GameState_u8Array_2[];
void f_LoadAreaExtraDataTask(void);
void f_InitializeSummitTomba(Tomba *tomba) {
    u8 *g;
    u8 *g2;
    u8 *p;
    s32 t;
    s32 v;

    f_SpawnTombaMovementHintController();
    tomba->active = 1;
    f_ResetBlockContactList();
    g = g_SceneState;
    if (g[0xE] != 0 && (t = g[0xF]) == 2) {
        g_ScriptedInteractionMode = t;
        D_1F800184_s32 = 0;
        tomba->forcedOrientation = 8; //P
        { register s32 k = 0xA81; D_1F800210 = k; tomba->planeYaw = k; }
        SH_3f39((u8 *)tomba, 0x142) = 0; //P
        SH_3f39((u8 *)tomba, 0x58) = 0; //P
        p = g_CurrentCooperativeWorker; //P
        S16_AT(p, 0x4C) = 3; //P
        S16_AT(p, 0x4E) = 1; //P
        g[0x10] = t; //P
        f_ResetTombaControlState(tomba);
        f_ApplyTombaFacingYaw(tomba);
        f_SetTombaAnimationIfChanged(tomba, 2, 0);
        tomba->state = 4;
        tomba->subState = 0x21;
        tomba->step = 0;
        D_1F80019C = 3;
        f_StopVoicePlayback();
        f_StartCooperativeWorker(f_LoadAreaExtraDataTask, 0x1E, 0, 3);
        D_1F80019C = 0;
        f_PlayAreaBackgroundTrack(g_GameState_u8Array_2[0]);
    } else {
        f_UpdateTombaMovementOrientation(tomba);
        tomba->targetYaw = 0;
        tomba->rotZ = 0;
        f_ResetTombaControlState(tomba);
        f_ApplyTombaFacingYaw(tomba);
        g2 = g_GameState_u8Array_2;
        v = g2[1];
        if (v == 0) {
            g_ScriptedInteractionMode = 2;
            tomba->state = 4;
            tomba->subState = 0x21;
            tomba->step = 0;
        } else if (v == 3) {
            g_ScriptedInteractionMode = 2;
            tomba->state = 4;
            tomba->subState = 0x29;
            tomba->step = 1;
        } else if (v == 4) {
            g_ScriptedInteractionMode = 2;
        } else if ((u32)(g2[0x153] - 1) < 2) {
            g_ScriptedInteractionMode = 2;
            tomba->subState = 0x21;
            tomba->state = 4;
            tomba->step = 0;
            tomba->rotY = 0x800;
        }
        f_SetTombaAnimationIfChanged(tomba, 2, 0);
    }
    f_SpawnLinkedActorShadow(tomba);
}

extern u16 g_FrameCounter_u16;
extern s16 D_800E802E;
extern u8 g_MaxHp;
extern u8 g_InteriorTransitionGate;
/* Tomba goes by himself into the place held in D_1F800184 (actor kind 0x38), waits there until his health is
 * full and status bit 8 is gone, and comes back out. */
void f_UpdateTombaRestUntilHealed(u8 *a) {
    s32 k;
    u16 r;
    s32 n;
    u8 *t;

    switch (k = a[6]) {
    case 0:
        t = D_1F800184;
        a[0x29] = 1;
        f_AdvanceActorSkeletalAnimation(a);
        switch (a[7]) {
        case 0: /* walk to the edge */
            S16_AT(a, 0x7A) = U16_AT(a, 0x2E);
            S16_AT(a, 0x7C) = U16_AT(a, 0x32) + 0x64;
            f_SetTombaAnimationIfChanged(a, 4, 6);
            a[7]++;
            D_800E802E = -0x190;
            break;
        case 1: /* a step every 7 frames */
            r = g_FrameCounter_u16 % 7;
            S16_AT(a, 0x2E) -= 0xA;
            if ((u16)(g_FrameCounter_u16 % 7) == 0) {
                f_PlaySoundEffect(0, 5, 0);
            }
            if (S16_AT(a, 0x2E) < S16_AT(t, 0x2E) - 0x32) {
                S16_AT(a, 0x2E) = U16_AT(t, 0x2E) - 0x32;
                f_SetTombaAnimationIfChanged(a, 2, 6);
                S16_AT(a, 0x50) = 0;
                a[7]++;
            }
            break;
        case 2: /* down */
            if ((s16)(S16_AT(a, 0x50) += 0x100) > 0x3000) {
                S16_AT(a, 0x50) = 0x3000;
            }
            S32_AT(a, 0x30) += S16_AT(a, 0x50) << 8;
            if (S16_AT(a, 0x32) > S16_AT(a, 0x7C)) {
                f_PlaySoundEffect(7, 0, 0);
                S16_AT(a, 0x50) = 0;
                S16_AT(a, 0x32) = U16_AT(a, 0x7C);
                a[7]++;
                f_SetTombaAnimationIfChanged(a, 4, 6);
            }
            break;
        case 3: /* to the middle */
            r = g_FrameCounter_u16 % 7;
            S16_AT(a, 0x2E) -= 0xA;
            if ((u16)(g_FrameCounter_u16 % 7) == 0) {
                f_PlaySoundEffect(2, 0, 0);
            }
            if (S16_AT(a, 0x2E) < 0x3B52) {
                S16_AT(a, 0x2E) = 0x3B52;
                f_SetTombaAnimationIfChanged(a, 2, 6);
                a[7]++;
            }
            break;
        case 4: /* turn to the front */
            k = U16_AT(a, 0x140);
            k += 0x400;
            k &= 0xFFF;
            if ((S16_AT(a, 0x56) = f_StepWrappedAngleToward(k, S16_AT(a, 0x56), 0x100)) == k) {
                a[7]++;
                t[5]++;
                /* His colour comes back little by little. */
                if (a[0x174] & 8) {
                    a[0x18] = 0x20;
                    a[0x1A] = 0x20;
                    a[0x19] = 0x20;
                    a[0xD] |= 0x20;
                }
            }
            break;
        case 5: /* until his health is full and status bit 8 is off */
            n = g_MaxHp == S16_AT(a, 0x16E);
            k = n;
            if (a[0x174] & 8) {
                if ((s8)(a[0x18] += 8) < 0) {
                    a[0xD] &= 0xDF;
                    f_ApplyTombaStatusCommand(a, 2);
                    k |= 2;
                    a[0x18] = 0x80;
                }
                a[0x19] = a[0x1A] = a[0x18];
                if (g_FrameCounter_u16 & 1) {
                    f_SpawnTransientEffectAtFixedPosition(0x604, a + 0x2C, -0x32);
                }
            } else {
                k |= 2;
            }
            if (k == 3) {
                S16_AT(a, 0x40) = 0x1E;
                a[7]++;
            }
            break;
        case 6: /* back to the edge */
            if (S16_AT(a, 0x40) == 0) {
                f_SetTombaAnimationIfChanged(a, 4, 6);
                r = g_FrameCounter_u16 % 7;
                S16_AT(a, 0x2E) += 0xA;
                if ((u16)(g_FrameCounter_u16 % 7) == 0) {
                    f_PlaySoundEffect(2, 0, 0);
                }
                if (S16_AT(t, 0x2E) - 0x32 < S16_AT(a, 0x2E)) {
                    S16_AT(a, 0x2E) = U16_AT(t, 0x2E) - 0x32;
                    f_SetTombaAnimationIfChanged(a, 2, 6);
                    S16_AT(a, 0x50) = -0x2600;
                    a[7]++;
                }
            } else {
                S16_AT(a, 0x40)--;
            }
            break;
        case 7: /* up */
            if ((s16)(S16_AT(a, 0x50) += 0x200) > -0x300) {
                S16_AT(a, 0x50) = -0x300;
            }
            S32_AT(a, 0x30) += S16_AT(a, 0x50) << 8;
            if (S16_AT(a, 0x32) < S16_AT(a, 0x7C) - 0x64) {
                f_PlaySoundEffect(7, 0, 0);
                S16_AT(a, 0x50) = 0;
                S16_AT(a, 0x32) = U16_AT(a, 0x7C) - 0x64;
                a[7]++;
                f_SetTombaAnimationIfChanged(a, 4, 6);
                D_800E802E = 0;
            }
            break;
        case 8: /* and out; the player has control again */
            r = g_FrameCounter_u16 % 7;
            S16_AT(a, 0x2E) += 0xA;
            if ((u16)(g_FrameCounter_u16 % 7) == 0) {
                f_PlaySoundEffect(0, 5, 0);
            }
            if (S16_AT(a, 0x2E) > S16_AT(a, 0x7A)) {
                S16_AT(a, 0x2E) = U16_AT(a, 0x7A);
                a[5] = 0x20;
                a[6] = 0;
                g_ScriptedInteractionMode = 0;
            }
            break;
        }
        break;
    case 1: /* the other way: he only waits */
        f_AdvanceActorSkeletalAnimation(a);
        switch (a[7]) {
        case 0:
            if (g_InteriorTransitionGate == 0) {
                a[7] = 1;
                S16_AT(a, 0x40) = 0x78;
            }
            break;
        case 1:
            if (--S16_AT(a, 0x40) == 0) {
                g_ScriptedInteractionMode = 0;
                a[5] = 0x20;
                a[6] = 0;
            }
            break;
        }
        f_UpdateTombaTransitionTerrainContact(a, 0);
        break;
    }
}

void f_UpdateTombaFrozenSlideAction(Actor *actor) {
    Tomba *tomba = actor;
    s16 v;
    s16 t;
    s16 r;
    s16 s;
    u32 k;

    switch (tomba->step) {
    case 0: /* start, with a push to the side of the slope or the one he looks to */
        tomba->airState = 0;
        tomba->supportState = 0;
        f_ClearTombaInteractionState(tomba);
        f_SelectTombaContactAnimation6AOr6C(tomba, 0, 0);
        tomba->velY = 0;
        tomba->unk50 = 0;
        tomba->unk148 = 0;
        tomba->y += 8;
        f_ResolveTombaGroundTerrainContact(tomba);
        tomba->onGround = 0;
        if (tomba->targetYaw == 0) {
            if (tomba->speed == 0) {
                if (tomba->facing != 0) {
                    tomba->speed = -0x1400;
                } else {
                    tomba->speed = 0x1400;
                }
            } else if (tomba->speed > 0) {
                tomba->speed = tomba->speed + 0x200;
            } else {
                tomba->speed = tomba->speed - 0x200;
            }
        } else if (tomba->targetYaw > 0) {
            tomba->speed = 0x1400;
        } else {
            tomba->speed = -0x1400;
        }
        if (tomba->facing == 0) {
            tomba->supportX = 0x40;
            tomba->supportY = 0x40;
        } else {
            tomba->supportX = 0x7C0;
            tomba->supportY = -0x40;
        }
        tomba->timer = 0;
        tomba->moveSide = tomba->directionInput = tomba->facing + 2;
        tomba->step++;
    case 1: /* rolling */
        if (tomba->timer++ >= 0xC) {
            tomba->timer = 0;
        }
        f_AdvanceTombaAlongMovementVector(tomba, 0);
        f_UpdateTombaMovementOrientation(tomba);
        f_AdvanceActorSkeletalAnimation(tomba);
        /* The faster, the harder he is pressed to the ground. */
        tomba->y += 8;
        POS_Y(tomba) += (abs(tomba->speed) / 2) << 8;
        f_ResolveTombaGroundTerrainContact(tomba);
        f_UpdateTombaLostGroundSupportMotion(tomba, 1);
        t = tomba->speed + (tomba->targetYaw >> 1);
        /* The slope pulls him; he turns when he starts to go the other way. */
        tomba->speed = t;
        k = (u32)(t << 16) >> 31;
        s = 0x7C0;
        if (tomba->facing != k) {
            tomba->unk177 |= 1;
            if (k == 0) {
                s = 0x40;
            }
            r = f_StepWrappedAngleToward(s, tomba->supportX, 0x40);
            tomba->supportX = r;
            if (r == s) {
                tomba->unk177 = 0;
                tomba->supportY = 0;
                tomba->facing = 1 - tomba->facing;
            } else if (tomba->facing != 0) {
                tomba->supportY = r - 0x800;
            } else {
                tomba->supportY = r;
            }
        }
        /* at most 0x4000 */
        if (tomba->speed > 0x4000) {
            tomba->speed = 0x4000;
        } else if (tomba->speed < -0x4000) {
            tomba->speed = -0x4000;
        }
        /* on the ground */
        if (tomba->onGround != 0) {
            tomba->contactAction = 0;
            if (f_IsJumpButtonPressed() != 0) {
                tomba->subState = 2;
                tomba->step = 0;
                tomba->subStep = 0;
            } else if (f_TryStartTombaContactAction(tomba) == 0 || tomba->speed == 0) {
                /* Something in the way: if he is fast he is knocked back, else he just stops. */
                v = tomba->speed;
                if (abs(v) < 0x1500) {
                    tomba->step = 4;
                    tomba->subStep = 0;
                } else {
                    if (v < 0) {
                        tomba->speed = -0x2000;
                        tomba->facing = 1;
                    } else {
                        tomba->speed = 0x2000;
                        tomba->facing = 0;
                    }
                    tomba->flags = 3;
                    tomba->recoveryTimer = 0x1E;
                    tomba->contactAction = 0;
                    tomba->subStep = 0;
                    tomba->velY = -0x2000;
                    tomba->step++;
                    f_SetTombaAnimationIfChanged(tomba, 0x69, 6);
                }
            }
        } else {
            /* no ground: falls */
            f_DetachTombaFromSupport(tomba, 0);
        }
        break;
    case 2: /* knocked back, in the air */
        if ((s16)(tomba->speed += 0xE0) >= 0) {
            tomba->speed = 0;
        }
        f_AdvanceTombaAlongMovementVector(tomba, 1);
        f_UpdateTombaMovementOrientation(tomba);
        f_AdvanceActorSkeletalAnimation(tomba);
        if ((s16)(tomba->velY += 0x200) > 0x3E00) {
            tomba->velY = 0x3E00;
        }
        POS_Y(tomba) += tomba->velY << 8;
        f_ResolveTombaOverheadTerrainContact(tomba);
        if (tomba->velY > 0) {
            if (tomba->subStep == 0) {
                tomba->unk144 = 1;
                tomba->subStep = 1;
            }
            f_ResolveTombaGroundTerrainContact(tomba);
            /* landing */
            if (tomba->onGround != 0) {
                f_PlayTombaTerrainContactSound(tomba);
                if (tomba->unk144 < 2) {
                    tomba->unk144 = 0;
                }
                tomba->step++;
                f_ResetTombaControlState(tomba);
                f_SetTombaAnimationIfChanged(tomba, 0x66, 4);
            }
        }
        break;
    case 3: /* get up */
        if (f_AdvanceActorSkeletalAnimation(tomba) != 2) {
            tomba->contactAction = 0;
            tomba->subState = 0;
            tomba->step = 0;
            tomba->subStep = 0;
        }
        break;
    case 4: /* slowing down to a stop */
        f_AdvanceTombaAlongMovementVector(tomba, 0);
        f_UpdateTombaMovementOrientation(tomba);
        f_AdvanceActorSkeletalAnimation(tomba);
        tomba->y += 8;
        f_ResolveTombaGroundTerrainContact(tomba);
        v = tomba->speed;
        t = abs(v) - 0xA0;
        if (t < 0) {
            t = 0;
        }
        if (v < 0) {
            tomba->speed = -t;
        } else {
            tomba->speed = t;
        }
        if (tomba->speed > 0x2400) {
            tomba->speed = 0x2400;
        } else if (tomba->speed < -0x2400) {
            tomba->speed = -0x2400;
        }
        f_UpdateTombaLostGroundSupportMotion(tomba, 0);
        /* jump, or stop when he is slow enough */
        if (tomba->onGround != 0) {
            if (f_IsJumpButtonPressed() != 0) {
                tomba->contactAction = 0;
                tomba->subState = 2;
                tomba->step = 0;
                tomba->subStep = 0;
            } else if (abs(tomba->speed) < 0xA00) {
                if (f_TryStartTombaContactAction(tomba) == 0) {
                    tomba->contactAction = 0;
                    tomba->subState = 0;
                    tomba->step = 0;
                    tomba->subStep = 0;
                    f_ResetTombaControlState(tomba);
                } else {
                    tomba->step = 1;
                }
            }
        }
        break;
    }
    f_UpdateTombaModelOrientationFromFacing(tomba);
}

extern u16 g_ButtonsHeld;
extern s16 g_ForwardButton;
extern s16 g_BackwardButton;
void f_UpdateTombaClingOrientation1Input(u8 *a)
{
    if (++*(s16 *)(a + 0x42) >= 0x6) {
        if ((g_ButtonsHeld & g_ForwardButton) && a[0x147] == 0) {
            a[7] = 0;
            *(s16 *)(a + 0x154) = 0;
            *(s16 *)(a + 0x42) = 0;
            a[0] |= 4;
            f_SetTombaAnimationIfChanged(a, 0x37, 0);
            return;
        } else if ((g_ButtonsHeld & g_BackwardButton) && a[0x147] == 1) {
            a[7] = 0;
            *(s16 *)(a + 0x154) = 0;
            *(s16 *)(a + 0x42) = 0;
            a[0] |= 4;
            f_SetTombaAnimationIfChanged(a, 0x37, 0);
            return;
        }
    }
    if ((g_ButtonsHeld & g_ForwardButton) && a[0x147] == 1) {
        a[7] = 0x5;
        f_SetTombaAnimationIfChanged(a, 0xA8, 0);
    } else if ((g_ButtonsHeld & g_BackwardButton) && a[0x147] == 0) {
        a[7] = 0x5;
        f_SetTombaAnimationIfChanged(a, 0xA8, 0);
    } else if (*(s16 *)(a + 0x42) >= 0x97) {
        D_800BF840 = 0x48;
    }
}

void f_UpdateTombaClingToHangingObject(u8 *a, u8 *b, s32 c) {
    s16 ang;
    s32 v;
    a[0x160] = 0;
    if (c == 0) {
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
            S16_AT(a, 0x42) = 0;
            f_SetTombaAnimationIfChanged(a, 0x29, 4);
            S16_AT(a, 0x40) = 0x5A;
            a[7]++;
        case 3:
            if (--S16_AT(a, 0x40) == 0) {
                S16_AT(a, 0x40) = 0x5A;
                a[7]++;
                if (!(rand() & 1)) {
                    f_SetTombaAnimationIfChanged(a, 0x28, 0);
                } else {
                    f_SetTombaAnimationIfChanged(a, 0x27, 0);
                }
            }
            ((void (*)())f_UpdateTombaClingOrientation1Input)(a, b);
            f_AdvanceActorSkeletalAnimation(a);
            break;
        case 4:
            if (--S16_AT(a, 0x40) == 0) {
                a[7]--;
                if (S16_AT(a, 0x42) < 8) {
                    S16_AT(a, 0x42) = 8;
                }
                f_SetTombaAnimationIfChanged(a, 0x29, 4);
                S16_AT(a, 0x40) = ((rand() & 3) + 3) * 30;
            }
            ((void (*)())f_UpdateTombaClingOrientation1Input)(a, b);
            f_AdvanceActorSkeletalAnimation(a);
            break;
        case 5:
            if (g_ButtonsHeld & (PAD_RIGHT | PAD_LEFT)) {
                if ((g_ButtonsHeld & g_ForwardButton) && a[0x147] == 0) {
                    a[7] = 0;
                    S16_AT(a, 0x154) = 0;
                    S16_AT(a, 0x42) = 0;
                    a[0] |= 4;
                    f_SetTombaAnimationIfChanged(a, 0x37, 0);
                    break;
                } else if ((g_ButtonsHeld & g_BackwardButton) && a[0x147] == 1) {
                    a[7] = 0;
                    S16_AT(a, 0x154) = 0;
                    S16_AT(a, 0x42) = 0;
                    a[0] |= 4;
                    f_SetTombaAnimationIfChanged(a, 0x37, 0);
                    break;
                }
                f_AdvanceActorSkeletalAnimation(a);
                break;
            }
            S16_AT(a, 0x40) = 0x5A;
            S16_AT(a, 0x42) = 8;
            a[7] = 3;
            f_SetTombaAnimationIfChanged(a, 0xA9, 0);
            break;
        }
    }
out:
    if (*(s32 *)(a + 0x158) != 0) {
        ang = U16_AT(a, 0x56) + 0x800;
        U16_AT(a, 0x2E) = U16_AT(b, 0x2E) + ((rcos(ang) * S16_AT(a, 0x152)) >> 12);
        U16_AT(a, 0x36) = U16_AT(b, 0x36) - ((rsin(ang) * S16_AT(a, 0x152)) >> 12);
    }
    U16_AT(a, 0x32) = U16_AT(b, 0x32) + U16_AT(a, 0x156);
}

extern u16 g_DashButton;
extern u16 g_JumpButton;
extern u16 g_AttackButton;
void f_UpdateTombaFrozenStruggle(Tomba *tomba) {
    s16 lo;
    s32 m;
    s32 t;
    s32 s;
    s16 v;

    tomba->unk177 |= 2;
    switch (tomba->step) {
    case 0:
        tomba->unk7E = AS_U16(tomba->rotZ);
        tomba->timer = 0;
        tomba->step++;
    case 1:
        t = AS_U16(tomba->timer) + 1;
        lo = t & 0xFF;
        tomba->timer = t;
        if (lo >= 0x80) {
            lo = 0x80;
        }
        tomba->timer &= ~0xFF; tomba->timer |= lo;
        f_AdvanceTombaAlongMovementVector(tomba, 1);
        f_UpdateTombaMovementOrientation(tomba);
        AS_U16(tomba->y) += 8;
        f_ResolveTombaGroundTerrainContact(tomba);
        if (tomba->zone == 1 && tomba->onGround != 0 && tomba->z < 0x1DB1) {
            AS_U16(tomba->speed) -= 0xE0;
            if (tomba->speed < -0x1400) {
                tomba->speed = -0x1400;
            }
        } else {
            s = tomba->speed;
            v = __builtin_abs(s) - 0xE0;
            if ((s16)v <= 0) {
                v = 0;
            }
            if (s >= 0) {
                tomba->speed = v;
            } else {
                tomba->speed = -v;
            }
        }
        if ((tomba->onGround & 0x80) && tomba->z < 0x1771) {
            goto finish;
        }
        if (g_ButtonsPressedThisFrame & (((g_DashButton | 0xF0) | g_JumpButton) | g_AttackButton)) {
            tomba->rotZ = AS_U16(tomba->unk7E) + ((rand() & 0x1F) - 0x10) * 4;
            if ((tomba->timer & 0xFF) < 0xA) {
                tomba->timer = (tomba->timer + 0x100) & ~0xFF;
                if (tomba->timer >= 0x500) {
finish:
                    tomba->flags = 1;
                    tomba->unk177 &= 2;
                    f_ResetTombaControlState(tomba);
                    tomba->state = 1;
                    tomba->subState = 0;
                    tomba->step = 0;
                    tomba->subStep = 0;
                }
            } else {
                tomba->timer = 0;
            }
        } else {
            tomba->rotZ = AS_U16(tomba->unk7E);
        }
        f_UpdateTombaLostGroundSupportMotion(tomba, 1);
        if (tomba->onGround != 0) {
            D_800BF81E = 1;
        }
        break;
    }
}

extern u8 g_UsingItem;
u8 *f_AllocateActorRecordByType();
void f_UpdateFreezingTombaIceActor();
/* Tomba is frozen: goes on in the air until he lands, then slides (f_UpdateTombaFrozenSlideAction). */
void f_UpdateTombaFrozen(Tomba *tomba) {
    u8 *p;
    s16 v;
    s16 t;

    tomba->unk177 |= 2;
    f_AdvanceActorSkeletalAnimation(tomba);
    switch (tomba->step) {
    case 0: /* start: a sound, a puff and the ice (f_UpdateFreezingTombaIceActor) */
        if (tomba->subStep == 0) {
            f_PlaySoundEffect(0x23, 0, 0);
            f_SpawnFlaggedTransientEffectAtFixedPosition(6, POS(tomba), -0x50);
        }
        g_UsingItem = 0;
        tomba->subStep = 0;
        tomba->unk61 = 0;
        tomba->supportState = 0;
        tomba->rotZ = 0;
        f_ClearTombaInteractionState(tomba);
        tomba->moveSide = tomba->directionInput = tomba->facing + 2;
        f_SetTombaAnimationIfChanged(tomba, 2, 4);
        p = f_AllocateActorRecordByType(2, 3, 1);
        if (p != NULL) {
            *(void (**)())(p + 0x1C) = f_UpdateFreezingTombaIceActor;
            p[2] = 0;
            p[0x28] |= 0x80;
        }
        f_UpdateTombaModelOrientationFromFacing(tomba);
        /* from the air or from the ground */
        if (tomba->airState == 1) {
            tomba->step = 1;
        } else if (tomba->airState == 2) {
            tomba->step = 2;
        } else {
            tomba->airState = 0;
            tomba->state = 1;
            tomba->subState = 0x1A;
            tomba->step = 0;
        }
        break;
    case 1: /* still going up */
        /* on this part of plane 1 he is pushed back */
        if (tomba->zone == 1 && tomba->onGround != 0 && tomba->z < 0x1DB1) {
            if ((s16)(tomba->speed -= 0xE0) < -0x1400) {
                tomba->speed = -0x1400;
            }
        } else {
            v = tomba->speed;
            t = abs(v) - 0xE0;
            if (t <= 0) {
                t = 0;
            }
            if (v >= 0) {
                tomba->speed = t;
            } else {
                tomba->speed = -t;
            }
        }
        f_AdvanceTombaAlongMovementVector(tomba, 1);
        f_UpdateTombaMovementOrientation(tomba);
        if ((s16)(tomba->velY += 0x400) > 0) {
            tomba->airState = 2;
            tomba->step++;
        }
        POS_Y(tomba) += tomba->velY << 8;
        f_UpdateTombaModelOrientationFromFacing(tomba);
        break;
    case 2: /* down */
        if (tomba->zone == 1 && tomba->onGround != 0 && tomba->z < 0x1DB1) {
            if ((s16)(tomba->speed -= 0xE0) < -0x1400) {
                tomba->speed = -0x1400;
            }
        } else {
            v = tomba->speed;
            t = abs(v) - 0xE0;
            if (t <= 0) {
                t = 0;
            }
            if (v >= 0) {
                tomba->speed = t;
            } else {
                tomba->speed = -t;
            }
        }
        f_AdvanceTombaAlongMovementVector(tomba, 1);
        f_UpdateTombaMovementOrientation(tomba);
        if ((s16)(tomba->velY += 0x400) > 0x3E00) {
            tomba->velY = 0x3E00;
        }
        POS_Y(tomba) += tomba->velY << 8;
        f_ResolveTombaGroundTerrainContact(tomba);
        /* landing */
        if (tomba->onGround != 0) {
            f_PlayTombaTerrainContactSound(tomba);
            f_UpdateTombaModelOrientationFromFacing(tomba);
            tomba->state = 1;
            tomba->unk148 = 0;
            tomba->unk50 = 0;
            tomba->airState = 0;
            tomba->subState = 0x1A;
            tomba->step = 0;
            tomba->subStep = 0;
        }
        break;
    }
}

extern u8 D_800A4700[];
static inline void setpos(Tomba *tomba, u8 *p, s16 ang, s16 r) {
    tomba->x = S16_AT(p, 0x2E) + ((rcos(ang) * (r + S16_AT(p, 0x80))) >> 12);
    tomba->z = S16_AT(p, 0x36) - ((rsin(ang) * (r + S16_AT(p, 0x80))) >> 12);
}
static inline void reset(Tomba *tomba) {
    tomba->supportKind = 0;
    AS_S32(tomba->supportTarget) = 0;
    tomba->subState = 0;
    tomba->step = 0;
    f_SetTombaAnimationIfChanged(tomba, 2, 3);
}
s32 f_MoveTombaOnClimbableSupport(Tomba *tomba, s32 m) {
    u8 *p;
    s32 r;
    s32 lim;
    s16 ang;
    s32 i;
    s16 d;

    if (tomba->onGround != 0) {
        reset(tomba);
        return 0;
    }
    p = (u8 *)AS_S32(tomba->supportTarget);
    if (AS_S16(tomba->appearanceFlags) >= 0) {
        r = 0x40;
        lim = 0x28;
    } else {
        r = 0x20;
        lim = 0x14;
    }
    ang = AS_U16(tomba->rotY) + 0x800;
    setpos(tomba, p, ang, r);
    i = m;
    if (tomba->dashing != 0) {
        i = m + 3;
    }
    d = (s8)D_800A4700[i];
    switch (m) {
    case 0:
        tomba->supportOffsetY += d;
        if (!(lim - S16_AT(p, 0x84) < tomba->supportOffsetY) && !(p[0x29] & 1)) {
            tomba->supportOffsetY = lim - S16_AT(p, 0x84);
        }
        tomba->y = S16_AT(p, 0x32) + tomba->supportOffsetY;
        f_ResolveTombaOverheadTerrainContact(tomba, 1);
        break;
    case 1:
        tomba->supportOffsetY += d;
        tomba->y = S16_AT(p, 0x32) + tomba->supportOffsetY;
        break;
    }
    f_UpdateTombaForwardContactProbe(tomba);
    if (f_FindSlopedSupportForTomba(tomba) != 0) {
        p = D_1F800080_u8Ptr;
        setpos(tomba, p, ang, r);
        tomba->y = S16_AT(p, 0x32) + tomba->supportOffsetY;
        AS_S32(tomba->supportTarget) = (s32)p;
        if (m > 0 && (f_ResolveTombaGroundTerrainContact(tomba) & 1)) {
            reset(tomba);
            return 0;
        }
        if (tomba->unk15C & 2) {
            if (tomba->step != 2) {
                f_PlaySoundEffect(4, 0, 0);
                tomba->step = 2;
            }
            f_SetTombaAnimationIfChanged(tomba, 0x18, 3);
        }
        return 1;
    }
    tomba->supportKind = 0;
    AS_S32(tomba->supportTarget) = 0;
    f_DetachTombaFromSupport(tomba, 0);
    return 0;
}

/* Updates Tomba climbing in this area. */
void f_UpdateTombaVerticalClimb(Tomba *tomba) {
    u16 t;
    switch (tomba->step) {
    case 0:
        f_ResetTombaControlState(tomba);
        tomba->groundFlags = 0;
        if (tomba->unk15C & 2) {
            f_SetTombaAnimationIfChanged(tomba, 0x18, 3);
            tomba->step = 2;
            f_MoveTombaOnClimbableSupport(tomba, 2);
            break;
        }
        f_SetTombaAnimationIfChanged(tomba, 0x40, 3);
        tomba->step++;
    case 1:
        f_AdvanceActorSkeletalAnimation(tomba);
        t = g_ButtonsHeld;
        if (t & 0x10) {
            f_SetTombaAnimationIfChanged(tomba, 0x41, 0);
            f_MoveTombaOnClimbableSupport(tomba, 0);
            if (!(g_FrameCounter_u16 & 3)) {
                f_PlaySoundEffect(5, 3, -0x3C);
            }
        } else if (t & 0x40) {
            f_SetTombaAnimationIfChanged(tomba, 0x43, 0);
            f_MoveTombaOnClimbableSupport(tomba, 1);
            if (!(g_FrameCounter_u16 & 3)) {
                f_PlaySoundEffect(5, -2, -0x3C);
            }
        } else {
            f_SetTombaAnimationIfChanged(tomba, 0x40, 4);
            f_MoveTombaOnClimbableSupport(tomba, 2);
        }
        if (f_IsJumpButtonPressed()) {
            tomba->subState = 4;
            tomba->step = 2;
            tomba->supportKind = 0;
            tomba->subStep = 0;
            AS_S32(tomba->supportTarget) = 0;
            tomba->rotZ = 0;
            tomba->timer = 8;
            f_PlaySoundEffect(0x1D, 0, 0);
            f_ReadTombaDirectionalInput(tomba, 0);
            tomba->moveSide = (tomba->directionInput & 1) + 2;
            f_SetTombaAnimationIfChanged(tomba, 0x14, 0);
        }
        break;
    case 2:
        f_AdvanceActorSkeletalAnimation(tomba);
        if ((g_ButtonsPressedThisFrame & PAD_UP) || f_IsJumpButtonPressed()) {
            tomba->subState = 7;
            tomba->step = 2;
            tomba->subStep = 0;
        } else if (g_ButtonsHeld & PAD_DOWN) {
            tomba->y += 0x10;
            f_MoveTombaOnClimbableSupport(tomba, 1);
            tomba->step = 1;
        } else {
            f_MoveTombaOnClimbableSupport(tomba, 2);
        }
        break;
    }
}

extern s8 g_CurrentCooperativeWorker_s8Array[];
extern s8 g_DiscReadPending_s8Array[];
void f_LoadAreaExtraDataTask(void) {
    f_LoadResourceChunkIntoGroup(U8_AT(*((volatile void **)g_CurrentCooperativeWorker_s8Array), 0x6E), 0xF);
    *((volatile s8 *)g_DiscReadPending_s8Array) = 1;
    f_TerminateCurrentCooperativeWorker();
}

/* Updates Tomba hanging on an actor of this area. */
s32 f_UpdateTombaClingAttachment(Tomba *tomba, s32 arg1) {
    void *temp_a1;

    temp_a1 = tomba->supportTarget;
    if (U8_AT(temp_a1, 2) == 0x41) {
        f_UpdateTombaClingToHangingObject(tomba, (s32) temp_a1, arg1);
    }
    return 0;
}

void f_SlowTombaOnIceSlope(u8 *a)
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

void f_UpdateFreezingTombaIceActor();
u8 *f_SpawnFreezingTombaIceActor(void) {
    u8 *p = f_AllocateActorRecordByType(2, 3, 1);
    if (p != NULL) {
    VOIDP_AT(p, 0x1C) = f_UpdateFreezingTombaIceActor;
    p[2] = 0;
    p[0x28] |= 0x80;
    return p;
    }
}

extern u8 D_800BF841_u8;
void f_LoadAreaExtraDataTask_80111A74(void);
/* Runs when Tomba goes into an interior of this area. */
void f_EnterWeaponlessInterior(void) {
    Tomba *tomba = g_Tomba;
    u8 *g;

    f_ResetTombaControlState(tomba);
    g = g_SceneState;
    g[0xE] = 1;
    D_1F800184_s32 = 0;
    switch (g[0xF]) {
    case 0:
        tomba->forcedOrientation = 8;
        tomba->subState = 0x24;
        tomba->step = 0;
        D_1F80019C = 3;
        D_1F800210 = tomba->planeYaw;
        f_StartCooperativeWorker(f_LoadAreaExtraDataTask_80111A74, 0x1A, 0, 3);
        D_1F80019C = 0;
        break;
    case 1:
        tomba->zone = 0xB;
        tomba->forcedOrientation = 0;
        tomba->supportState = 0;
        tomba->y = -0x21C0;
        f_DetachTombaFromSupport(tomba, 0);
        D_800BF841_u8 = 0;
        D_1F80019C = 3;
        f_StartCooperativeWorker(f_LoadAreaExtraDataTask_80111A74, 0x1C, 0, 3);
        D_1F80019C = 0;
        break;
    case 2:
        tomba->x = 0x35BD;
        tomba->z = 0x3E49;
        tomba->forcedOrientation = 8;
        tomba->subState = 0x24;
        tomba->step = 0;
        D_1F80019C = 3;
        D_1F800210 = tomba->planeYaw;
        f_StartCooperativeWorker(f_LoadAreaExtraDataTask_80111A74, 0x1E, 0, 3);
        D_1F80019C = 0;
        break;
    case 3:
        tomba->forcedOrientation = 0;
        tomba->supportState = 0;
        tomba->y = -0x1E14;
        f_DetachTombaFromSupport(tomba, 0);
        D_800BF841_u8 = 0;
        D_1F80019C = 3;
        f_StartCooperativeWorker(f_LoadAreaExtraDataTask_80111A74, 0x20, 0, 3);
        D_1F80019C = 0;
        break;
    case 7:
        D_1F80019C = 3;
        f_StartCooperativeWorker(f_LoadAreaExtraDataTask_80111A74, 0x16, 0, 3);
        D_1F80019C = 0;
    case 6:
        tomba->subState = 0x24;
        tomba->forcedOrientation = 0;
        tomba->supportState = 0;
        tomba->step = 0;
        tomba->z = 0x1964;
        break;
    default:
        tomba->forcedOrientation = 8;
        tomba->subState = 0x24;
        tomba->step = 0;
        D_1F800210 = tomba->planeYaw;
        break;
    }
    f_PlayAreaBackgroundTrack(*(u8 *)&g_GameState);
}

extern u8 g_SceneState_u8Array_12[];
extern u8 g_CameraState_u8Array_5[];
extern u8 g_Tomba_u8Array_5[];
extern s32 D_1F8000E0_s32;
extern s16 g_Camera_s16Array_13[];
#define TAIL12B4() \
    S16_AT(t, 0x6A) = 0; \
    t[0x164] = 4; \
    t[0x147] = 0; \
    f_ApplyTombaFacingYaw(t); \
    f_SetTombaAnimationIfChanged(t, 0x1A, 0); \
    S32_AT(cam, 0x18) = 0; \
    S16_AT(cam, 0xE) = U16_AT(t, 0x32); \
    D_1F8000E0_s32 = S32_AT(cam, 0xC); \
    f_SetCameraPositionVertical(cam, cam + 8); \
    f_UpdateFollowCamera(cam); \
    f_SetCameraPositionBehindTomba(cam)
/* Runs when Tomba comes out of an interior of this area. */
void f_LeaveWeaponlessInterior(void)
{
    u8 *g = g_SceneState_u8Array_12;
    u8 *cam = g_CameraState_u8Array_5;
    u8 *t;
    s32 k;

    g[0xE] = 0;
    cam[0x64] = 0;
    D_1F800184_s32 = 0;
    t = g_Tomba_u8Array_5;
    k = g[0xF];
    t[5] = 0x24;
    t[7] = 0;
    if (k == 0) {
        s16 *c = g_Camera_s16Array_13;

        t[6] = 0;
        c[1] = 0x43D0;
        c[5] = 0x22A0;
    } else if (k == 1) {
        g[0x39] = 0;
        t[6] = 3;
        f_ClearTombaInteractionState(t);
        S16_AT(t, 0x2E) = 0x3D80;
        S16_AT(t, 0x32) = -0x2404;
        S16_AT(t, 0x36) = 0x2C81;
        t[0x2A] = 1;
        TAIL12B4();
    } else if (k == 2) {
        s16 *c;

        S16_AT(t, 0x2E) = 0x3897;
        S16_AT(t, 0x36) = 0x39FE;
        c = g_Camera_s16Array_13;
        t[6] = 0;
        c[1] = 0x401B;
        c[3] = -0x310C;
        c[5] = 0x3A1A;
    } else if (k == 3) {
        g[0x39] = 0;
        t[6] = 3;
        t[7] = 1;
        f_ClearTombaInteractionState(t);
        S16_AT(t, 0x2E) = 0x3A80;
        S16_AT(t, 0x32) = -0x2108;
        S16_AT(t, 0x36) = 0x1C71;
        TAIL12B4();
    } else if (k == 6) {
        t[6] = 0;
        S16_AT(t, 0x36) = 0x1A5E;
    } else {
        t[6] = 0;
    }
    f_ResetTombaControlState(t);
    t[0x16B] = 0;
}

typedef struct { s16 xl, x, yl, y, zl, z; } Pos1480;
extern s16 g_Camera_s16Array_3[];
extern s16 g_CameraDistance_s16_3;
extern u8 g_AreaSection_u8_2;
#define COPY1480() \
    a[0x64] |= 0x80; \
    S16_AT(a, 0xA) = U16_AT(b, 0x2E); \
    S16_AT(a, 0xE) = U16_AT(b, 0x32); \
    S16_AT(a, 0x12) = U16_AT(b, 0x36); \
    f_ApproachCameraPositionAndRebuildView(a, a + 8)
/* Camera rules of this area, run after the normal camera update. */
void f_UpdateAreaCamera(u8 *a)
{
    Pos1480 pos;
    /* b = Tomba, a[3] = the camera zone he is in; b[0x2A] = his plane */
    u8 *b = g_Tomba;

    switch (a[3]) {
    case 0: /* start */
        if (g_AreaSection_u8_2 == 6) {
            s16 *c = g_Camera_s16Array_3;

            c[1] = 0x33A7;
            c[3] = -0x31F8;
            c[5] = 0x4C17;
            a[3] = 4;
        } else {
            a[3]++;
        }
    case 1: /* zone 1: the foot, planes 1 and 2 */
        a[0x72] = 0;
        if (b[0x2A] == 1) {
            /* limits along Z; other ones inside */
            if (g_InsideWeaponlessInterior != 0) {
                s16 *c = g_Camera_s16Array_3;

                if (c[5] < 0x29F9) {
                    a[0x66] |= 1;
                    c[5] = 0x29F8;
                } else if (c[5] >= 0x2F9E) {
                    a[0x66] |= 1;
                    c[5] = 0x2F9E;
                }
            } else {
                s16 *c = g_Camera_s16Array_3;

                if (c[5] < 0x12FD) {
                    a[0x66] |= 1;
                    c[5] = 0x12FC;
                } else if (U16_AT(b, 0x36) >= 0x2440 && U16_AT(b, 0x36) < 0x2710 && S16_AT(b, 0x32) >= -0x2327) {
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
    case 2: /* zone 2: plane 0xB */
        if (b[0x2A] == 1) {
            a[3]--;
        }
        {
            s16 *c = g_Camera_s16Array_3;

            if (c[5] < 0x2761) {
                a[0x66] |= 1;
                c[5] = 0x2760;
            } else if (c[5] >= 0x29E8) {
                a[0x66] |= 1;
                c[5] = 0x29E8;
            }
        }
        break;
    case 3: /* zone 3: planes 3 to 5, and the big interior */
        {
            s16 *c = g_Camera_s16Array_3;

            c[0xF] = -0x6D6;
            a[0x72] = 0;
            /* the big interior: nearer camera, with limits in Z and in height */
            if (g_AreaSection_u8_2 >= 1 && g_AreaSection_u8_2 <= 3) {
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
                    s16 *c2 = g_Camera_s16Array_3;

                    if (c2[3] < -0x3CF0) {
                        a[0x74] = 2;
                        a[0x66] |= 2;
                        c2[3] = -0x3CF0;
                        S16_AT(a, 0x4A) = -0x3CF0;
                    } else {
                        a[0x74] = 0;
                    }
                }
            } else {
                /* by plane */
                if (b[0x2A] < 3) {
                    a[3] = 1;
                } else if (b[0x2A] == 3) {
                    if (S16_AT(b, 0x36) >= 0x3BC4) {
                        a[0x72] = 2;
                    }
                } else if (b[0x2A] >= 4) {
                    a[3]++;
                }
            }
        }
        break;
    case 4: /* zone 4: from plane 6 up, each plane with its own distance and limits */
        a[0x72] = 0;
        S16_AT(a, 0x56) = 0x100;
        a[0x64] &= 0x7F;
        g_CameraDistance_s16_3 = -0x6D6;
        S16_AT(a, 0x26) = 0;
        switch (b[0x2A]) {
        case 1:
            a[3] = 1;
            break;
        case 3:
            a[3] = 3;
            break;
        case 6:
            if (g_InsideWeaponlessInterior != 0) {
                s16 *c = g_Camera_s16Array_3;

                if (c[5] < 0x174E) {
                    a[0x66] |= 1;
                    c[5] = 0x174E;
                }
            } else {
                if (S16_AT(b, 0x36) >= 0x2710) {
                    S16_AT(a, 0x56) = 0x280;
                    g_CameraDistance_s16_3 = -0x73A;
                    break;
                }
                if (S16_AT(b, 0x36) < 0x1CA6) {
                    S16_AT(a, 0x26) = -0x190;
                    g_CameraDistance_s16_3 = -0x5AA;
                }
                {
                    s16 *c = g_Camera_s16Array_3;

                    if (c[5] < 0x1C85) {
                        a[0x66] |= 1;
                        c[5] = 0x1C84;
                    }
                }
            }
            break;
        case 7:
            S16_AT(a, 0x26) = -0x3E8;
            g_CameraDistance_s16_3 = -0x546;
            break;
        case 8:
            {
                s16 *c = g_Camera_s16Array_3;

                if (c[5] < 0x142A) {
                    a[0x66] |= 1;
                    c[5] = 0x142A;
                }
            }
            break;
        case 9:
            a[0x72] = 3;
            break;
        case 10: /* the top: one fixed point outside, another at the end inside */
            if (g_InsideWeaponlessInterior != 0) {
                if (S16_AT(b, 0x36) < 0x3E79) {
                    a[0x72] = 3;
                } else if (S16_AT(b, 0x36) >= 0x49F4) {
                    if (S16_AT(b, 0x36) >= 0x4A43) {
                        COPY1480();
                        pos.x = 0x33A7;
                        pos.y = -0x31F8;
                        pos.z = 0x4C17;
                        f_ApproachFixedPosition3D(g_Camera_s16Array_3, &pos, 0xE0);
                    } else {
                        a[0x72] = 2;
                    }
                }
            } else {
                COPY1480();
                pos.x = 0x401B;
                pos.y = -0x310C;
                pos.z = 0x3A1A;
                f_ApproachFixedPosition3D(g_Camera_s16Array_3, &pos, 0x200);
            }
            break;
        }
        break;
    }
}

void f_LoadAreaExtraDataTask_80111A74(void) {
    f_LoadResourceChunkIntoGroup(U8_AT(*((volatile void **)g_CurrentCooperativeWorker_s8Array), 0x6E), 0xF);
    *((volatile s8 *)g_DiscReadPending_s8Array) = 1;
    f_TerminateCurrentCooperativeWorker();
}

extern u8 g_Camera[];
void f_UpdateSummitCameraClamped(u8 *a)
{
    u8 *p = a + 0x38;

    f_SetCameraPositionHorizontal(a, p);
    f_SetCameraPositionVertical(a, p);
    if (a[0x76] == 0) {
        u8 *c;
        f_ApproachCameraOrbitPosition(a);
        f_ApproachCameraHeight(a);
        c = g_Camera;
        if (*(s16 *)(c + 0xA) < 0x447F) {
            *(s16 *)(c + 0xA) = 0x447E;
        } else if (*(s16 *)(c + 0xA) >= 0x4C14) {
            *(s16 *)(c + 0xA) = 0x4C14;
        }
    }
    f_RebuildCameraViewTransform(a);
}

extern u8 g_SceneState_u8Array_13[];
extern u8 g_AreaSection_u8_4;
extern u8 g_KujaraSummitInteriorPlacements[];
extern u8 *g_KujaraSummitPlacementTablesByScene[];
u8 *f_AllocateActor();
u8 *f_SpawnKujaraSummitRareShrimpActor(Actor *a0, s32 a1);
/* Walks a sentinel-terminated 16-byte A05 placement table, applies area and persistent-event gates, allocates
 * surviving actors, and copies position, mode, and lifecycle callback fields. */
void f_SpawnKujaraSummitSceneActorsFromPlacementTable(Actor *actor, s32 mode)
{
    u8 *e;
    u8 *g;
    u8 *h;
    Actor *p;

    /* sections 1 to 3 = the interior */
    if (g_AreaSection_u8_4 >= 1 && g_AreaSection_u8_4 <= 3) {
        e = g_KujaraSummitInteriorPlacements;
    } else {
        e = g_KujaraSummitPlacementTablesByScene[mode];
    }
    S16_AT(actor, 0x8) = 0;
    if (e[0] == 0xFF) {
        return;
    }
    /* One entry: 0-2 type, 3 subtype, 4-9 position, 0xA condition, 0xB gate, 0xC update function. */
    do {
        h = (u8 *)&g_GameState;
        g = g_SceneState_u8Array_13;
        /* gate 1: only before the area is purified; gate 2: not while time is stopped */
        if (e[0xB] == 1 && ((U16_AT(h, 0x5E6) >> g_GameState.area) & 1)) {
            goto next;
        }
        if (e[0xB] == 2 && h[3] != 0) {
            goto next;
        }
        /* There is room for fifteen linked actors. */
        if (mode != 0 && S16_AT(actor, 0x8) >= 0xF) {
            goto next;
        }
        /* the condition of the entry */
        switch (e[0xA]) {
        case 0:
            break;
        case 1: /* not an actor: a position to keep */
            U16_AT(g, 8) = U16_AT(e, 4);
            U16_AT(g, 0xA) = U16_AT(e, 6);
            U16_AT(g, 0xC) = U16_AT(e, 8);
            break;
        case 2: /* by whether event byte 0x5D is done */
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
        case 3: /* until event byte 0xB9 / 0xB4 is done */
            if (h[0xB9] == 0xFF) {
                break;
            }
            goto next;
        case 4:
            if (h[0xB4] != 0xFF) {
                break;
            }
            goto next;
        case 7: /* the Kujaras, by subtype */
            /* 0-2: the ones to deliver, until they are delivered */
            switch (e[3]) {
            case 0:
            case 1:
            case 2:
                if (!((h[0x154] >> e[3]) & 1)) {
                    break;
                }
                goto next;
            case 6: /* 6-8: the delivered ones, as many as there are */
            case 7:
            case 8:
                if ((h[0x154] >> 4) <= e[3] - 6) {
                    goto next;
                }
            case 4: /* 4, 5: only before the area is purified */
            case 5:
                if (!(U16_AT(h, 0x5E6) & 0x20)) {
                    break;
                }
                goto next;
            case 10: /* 10-12: the ones that appear after event 0xBB starts, until taken back */
            case 11:
            case 12:
                if (h[0xBB] == 0) {
                    goto next;
                }
                if (!((h[0x1DD] >> (e[3] - 10)) & 1)) {
                    break;
                }
                goto next;
            case 50: /* the ones inside once it is purified */
            case 51:
                if (!(U16_AT(h, 0x5E6) & 0x20)) {
                    goto next;
                }
                break;
            case 52: /* 0x34-0x36: the ones taken back */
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
        case 11: /* bits of the state byte 0x150 */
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
        case 15: /* the ice block, by the step of its quest */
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
        case 17: /* the rare shrimp */
            if (!(h[0x15C] & 0x80)) {
                break;
            }
            f_SpawnKujaraSummitRareShrimpActor(0, 1);
            goto next;
        case 18:
            f_SpawnTransientEffect(0x600, 0);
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
        p = f_AllocateActor(actor, e[0], e[1], e[2]);
        /* Position, subtype and function go into the new actor. */
        if (p != NULL) {
            POS_X(p) = S16_AT(e, 4) << 16;
            POS_Y(p) = S16_AT(e, 6) << 16;
            POS_Z(p) = S16_AT(e, 8) << 16;
            p->subtype = e[3];
            p->rotX = 0;
            p->rotY = 0;
            p->rotZ = 0;
            AS_S32(p->callback) = *(s32 *)(e + 0xC);
            /* Remember it, so the interior can free it. */
            if (mode != 0) {
                *(u8 **)((u8 *)actor + (S16_AT(actor, 0x8) << 2) + 0xC) = p;
                S16_AT(actor, 0x8)++;
            }
        }
    next:
        e += 0x10;
    } while (e[0] != 0xFF);
}

extern u8 g_WarpRequested;
/* Spawns Kujara Summit scene placements and persistent pickups, manages exterior/interior handoff,
 * initializes area render helpers, and retires the controller during scene teardown. */
void f_UpdateKujaraSummitSceneController(Actor *actor) {
    u8 *g;
    Tomba *tomba;
    u8 *h;

    switch (actor->state) {
    case 0:
        actor->state = 1;
        f_SpawnKujaraSummitSceneActorsFromPlacementTable(actor, 0);
        f_SpawnPersistentPickupPlacementTable(8, 0);
        f_TintSummitPalettesForFog();
        f_GrayOutAreaPalettesWhileTimeStopped();
        f_ConfigureSoundEffectVoicePartitions(0);
        {
            u8 *g0 = g_SceneState;
            if (g0[0xE] != 0 && g0[0xF] == 2) {
                actor->subtype = g0[0xF] + 1;
                f_SpawnKujaraSummitSceneActorsFromPlacementTable(actor, 3);
                actor->subState = 3;
            }
        }
        f_SetCommonAudioMixTarget(0x1FFF);
        break;
    case 1:
        if (f_UpdateInteriorSceneHandoff(actor) != 0) {
            f_SpawnKujaraSummitSceneActorsFromPlacementTable(actor, actor->subtype);
        }
        tomba = g_Tomba;
        g = g_SceneState;
        if (g[0xE] != 0 && g[0xF] == 0 && tomba->z >= 0x3297) {
            tomba->z = 0x3296;
        }
        h = (u8 *)&g_GameState;
        if (h[0x155] == 3 && g_WarpRequested != 0) {
            h[0x155] = 4;
        }
        f_PruneRetiredInteriorSceneChildren(actor);
        break;
    case 2:
        break;
    case 3:
        f_RetireSceneController(actor);
        break;
    }
}

typedef struct { u8 a; u8 b; s16 c; s32 pad; } QHud;
typedef struct { s16 x; s16 y; s32 z; s32 pad[8]; } RHud;
typedef struct { u8 pad[0x54]; u32 f54; } G808;
extern s32 D_800BF858;
extern s8 *g_FileTable_s8PtrArray[];
extern void *D_80017334_voidPtrArray[];
extern void *D_80017768[];
extern u16 D_8013C3A4[];
extern u8 D_8013C3B4[];
extern u16 D_8013C398[];
extern u32 *D_80140E44;
extern G808 g_SceneState_G808;
void f_DrawKujaraWashingTimer(void) {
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
        f_DrawPackedUiSpriteFrame(&r, D_80017334_voidPtrArray[k], g_FileTable_s8PtrArray[0], &q);
    }
    q.c = 0;
    r.x = D_8013C3A4[5];
    f_DrawPackedUiSpriteFrame(&r, D_80017768[0], g_FileTable_s8PtrArray[0], &q);
    r.x = D_8013C3A4[6];
    f_DrawPackedUiSpriteFrame(&r, D_80017768[-1], g_FileTable_s8PtrArray[0], &q);
    q.b = 0;
    q.a = 0;
    r.z = 0;
    r.y = 0xD0;
    n = g_FrameCounter_u16 % 10;
    {
    register u32 *spr __asm__("$16");
    spr = D_80140E44;
    k = n / 5;
    spr += k;
    for (i = 0; i < 6;) {
        if (i < g_SceneState_G808.f54) {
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
            f_DrawPackedUiSpriteFrame(a0r, a1r, g_FileTable_s8PtrArray[10], a3r);
        }
    }
}

}

extern u8 g_KujaraWashingLevel;
extern char D_801097F0[];
/* Formats the persistent washing level as LEVEL n+1 and draws it at the fixed minigame HUD position. */
void f_DrawKujaraWashingLevelLabel(Actor *unused)
{
    char buf[0x20];
    s32 n = g_KujaraWashingLevel + 1;

    sprintf(buf, D_801097F0, n);
    f_DrawTallMenuText(0x80, 0x70, 0, buf, 4);
}

extern u8 D_800BF9BF;
void f_UpdateWashingExpertItemHandover(Actor *actor) {
    Tomba *tomba = g_Tomba;
    switch (actor->subState) {
    case 0:
        if (tomba->subState != 0x12) return;
        actor->subState++;
        f_BeginScriptedInteractionAudio(1, 1);
        f_ResetTombaControlState(tomba);
        D_800BF9BF = 1;
        actor->unk60 = 0x3AEE;
        actor->unk62 = -0x1B3F;
        actor->unk64 = 0x1425;
        return;
    case 1:
        if (f_StepActorYawTowardAngle(tomba, 0x800, 0x100) != 0) {
            { u8 *g = (u8 *)&g_GameState; g[0x14F] |= 0x80; }
            actor->subState++;
        }
        actor->rotY = tomba->rotY;
        break;
    case 2:
        if (D_800BF9BF & 0x80) break;
        actor->subState++;
        break;
    case 3:
        if (f_IsEventPresentationComplete() == 0) break;
        actor->subState++;
        break;
    case 4:
        if (f_UpdateItemHandoverSequence(actor, 0) != 1) break;
        actor->subState++;
        f_QueueResourceMessage(0x36, 0x41);
        D_800BF9BF = 2;
        break;
    case 5:
        if (f_UpdateItemHandoverSequence(actor, 0) != 2) break;
        actor->state = 3;
        break;
    }
    f_PositionActorFromModelParts(actor, 0, AS_S32(tomba->parts[7]), AS_S32(tomba->parts[4]), 0);
    actor->active = 1;
    f_QueueClass5ActorForRender(actor);
}

void f_UpdateItemHandoverProxyActor(Actor *actor) {
    u8 temp_v1;

    temp_v1 = actor->state;
    switch (temp_v1) {                              /* irregular */
    case 0:
        if (actor->subtype == 0) {
            f_InitializeBackEquipmentProxyModel(actor);
        }
        actor->state = (u8) (actor->state + 1);
        return;
    case 1:
        if (actor->subtype == 0) {
            f_UpdateWashingExpertItemHandover(actor);
            return;
        }
    case 2:
        return;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

typedef struct {
    s16 x, y, z, p;
} SV;
extern SV g_ScratchVectorA_SV;
extern u8 D_8013C4D0[];
/* Runs the presentation shared by Kujara Summit quest pickups: locks interaction, waits for the grab state,
 * runs the pickup script, then grants the object's non-gem reward and retires it. */
void f_RunKujaraQuestPickupAcquisition(u8 *a) {
    Tomba *tomba = g_Tomba;
    SV *v;
    switch (a[5]) {
    case 0:
        f_BeginScriptedInteractionAudio(1, 1);
        if (tomba->supportKind == 0) {
            f_ResetTombaControlState(tomba);
        }
        S16_AT(a, 0x40) = 0;
        a[5]++;
        break;
    case 1:
        if (++S16_AT(a, 0x40) >= 3) {
            a[5]++;
        }
        break;
    case 2:
        if (tomba->onGround != 0 || tomba->supportKind != 0) {
            a[0x7A] = 0;
            f_InitializeActorScript(a, 0, D_8013C4D0);
            a[0x70] = 2;
            a[5]++;
        }
        break;
    case 3:
        f_TestAndQueueActorForRender(a);
        if (a[0x70] == 0xFF) {
            f_GrantNonGemPickupReward(a);
            a[4] = 3;
        } else {
            g_ScratchVectorA_SV.x = 0;
            v = &g_ScratchVectorA_SV;
            v->y = 0;
            v->z = 0;
            f_PositionActorFromModelParts(a, 0, AS_S32(tomba->parts[7]), AS_S32(tomba->parts[4]), v);
            f_RunActorScriptInterpreter(a);
        }
        break;
    }
}

static inline void f_PlacePickupAboveOwner_inl(Actor *actor)
{
    actor->x = *(s16 *)(AS_PTR(actor->linked) + 0x2E);
    actor->y = *(s16 *)(AS_PTR(actor->linked) + 0x32) - 0x64;
    actor->z = *(s16 *)(AS_PTR(actor->linked) + 0x36);
}
static inline void f_PlacePickupOnGround_inl(Actor *actor)
{
    if (actor->subState == 0) {
        actor->subState = 1;
        actor->flags = 1;
        actor->radius = 0x20;
        actor->width = 0x40;
        actor->heightOffset = 0x40;
        actor->height = 0x80;
        f_PlaceActorOnTerrainSurface(actor, (s16)(actor->width - actor->radius), 0, 0);
        actor->unk5A = 0x400;
    }
}
/* f_InitializeKujaraSummitQuestPickupActor, inlined */
static inline void inl_80112D28(Actor *actor)
{
    AS_S32(actor->resource) = g_FileTableEntry10;
    f_StartActorTimedFrameSequence(actor, D_80140E40_u8Array, 0);
    actor->renderMode = 0;
    actor->spriteClut = 0;
    actor->renderKind = 0x10;
    actor->unk5A = 0;
    actor->unk47 = 0;
    actor->partFrame = 0;
    f_SetPickupWhiteTintEnabled(actor, 0);
}
/* f_UpdateKujaraSummitQuestPickupState1, inlined */
static inline void inl_80112E38(Actor *actor)
{
    if (g_InsideWeaponlessInterior == 0) {
        actor->state = 3;
        return;
    }
    switch (actor->behaviour) {
    case 0:
        f_PlacePickupAboveOwner_inl(actor);
        break;
    case 1:
        f_PlacePickupOnGround_inl(actor);
        break;
    }
    f_TestAndQueueActorForRender(actor);
    f_UpdatePickupBlinkRenderFlag(actor, 0);
}
/* f_CollectLargeFusePickup, inlined */
static inline void inl_80112F30(Actor *actor) {
    f_AddItemWithMessage(0x4E, 1);
    f_DespawnGrabbedItem(actor);
    g_GameState.pad1[0x149] |= 2;
    f_StartEvent(0x7A);
    actor->state = 3;
}
static inline u8 *follow_parent(Actor *actor)
{
    u8 *p = actor->unk14;

    if (p != NULL) {
        actor->zone = p[0x2A];
        actor->x = *(s16 *)(p + 0x2E);
        actor->y = *(s16 *)(p + 0x32);
        actor->z = *(s16 *)(p + 0x36);
    }
    return p;
}
/* Shared lifecycle for the Large Fuse, Hexagon Gear, Itching Salve, and related Kujara Summit quest-pickup
 * modes. Proven branches grant item 0x4E, start Raise the Ladder, or route through the normal pickup reward
 * helper.\n\nEvent ownership atlas: starts 0x1A Raise the Ladder!, 0x7A The Washing Machine Fuse. */
void f_UpdateKujaraSummitQuestPickupActor(Actor *actor)
{
    u8 *p;
    u8 *g;
    s16 r;
    s16 h;

    switch (actor->state) {
    case 0:
        /* by kind */
        switch (actor->subtype) {
        case 0: /* one that is thrown out of its place (three functions) */
            inl_80112D28(actor);
            break;
        case 1: /* the Large Fuse, the Hexagon Gear and the Itching Salve, with their icons */
            r = 0x28;
            h = 0x50;
            actor->width = h;
            actor->height = h;
            h = 0x56;
            actor->flags = 1;
            actor->unk47 = 0;
            actor->unk5A = 0;
            actor->spriteClut = 0;
            actor->radius = r;
            actor->heightOffset = r;
            actor->unk68 = h;
            break;
        case 2:
            r = 0x28;
            h = 0x50;
            actor->width = h;
            actor->height = h;
            h = 0x25;
            actor->flags = 1;
            actor->unk47 = 0;
            actor->unk5A = 0;
            actor->spriteClut = 0;
            actor->radius = r;
            actor->heightOffset = r;
            actor->unk68 = h;
            break;
        case 3:
            r = 0x28;
            h = 0x50;
            actor->width = h;
            actor->height = h;
            h = 0x86;
            actor->flags = 1;
            actor->unk47 = 0;
            actor->unk5A = 0;
            actor->spriteClut = 0;
            actor->radius = r;
            actor->heightOffset = r;
            actor->unk68 = h;
            break;
        }
        actor->state++;
        break;
    case 1:
        /* waiting to be taken */
        switch (actor->subtype) {
        case 0:
            inl_80112E38(actor);
            break;
        case 1:
            /* It appears when the actor that holds it is gone. */
            if (actor->subState == 0) {
                p = follow_parent(actor);
                if (p == NULL || p[4] >= 2) {
                    actor->subState++;
                }
            }
            f_TestAndQueueActorForRender(actor);
            break;
        case 2:
            f_TestAndQueueActorForRender(actor);
            break;
        case 3:
            f_TestAndQueueActorForRender(actor);
            break;
        }
        break;
    case 2: /* taken */
        switch (actor->subtype) {
        case 0:
            inl_80112F30(actor);
            break;
        case 1:
            f_RunKujaraQuestPickupAcquisition(actor);
            break;
        case 2: /* starts Raise the Ladder! */
            if (f_StartEvent(0x1A) >= 0) {
                g_GameState.pad1[0x197] |= 4;
                f_GrantNonGemPickupReward(actor);
            }
            actor->state = 3;
            break;
        case 3: /* bit 3 of the pickup mask */
            g_GameState.pad1[0x197] |= 8;
            f_GrantNonGemPickupReward(actor);
            actor->state = 3;
            break;
        }
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

void f_UpdateKujaraSummitQuestPickupActor();
u8 *f_SpawnKujaraSummitQuestPickupActor(Actor *a0, s32 a1)
{
    Actor *r = f_AllocateActor(a0, 0x80, 5, 3);

    if (r == 0) {
        return 0;
    }
    r->subtype = 0;
    r->behaviour = a1;
    r->callback = f_UpdateKujaraSummitQuestPickupActor;
    return r;
}

void f_InitializeKujaraSummitQuestPickupActor(Actor *actor)
{
    AS_S32(actor->resource) = g_FileTableEntry10;
    f_StartActorTimedFrameSequence(actor, D_80140E40_u8Array, 0);
    actor->renderMode = 0;
    actor->spriteClut = 0;
    actor->renderKind = 0x10;
    actor->unk5A = 0;
    actor->unk47 = 0;
    actor->partFrame = 0;
    f_SetPickupWhiteTintEnabled(actor, 0);
}

void f_PlacePickupAboveOwner(u8 *p)
{
    *(s16 *)(p + 0x2E) = *(s16 *)(*(u8 **)(p + 0x10) + 0x2E);
    *(s16 *)(p + 0x32) = *(s16 *)(*(u8 **)(p + 0x10) + 0x32) - 0x64;
    *(s16 *)(p + 0x36) = *(s16 *)(*(u8 **)(p + 0x10) + 0x36);
}

void f_PlacePickupOnGround(Actor *actor)
{
    if (actor->subState == 0) {
        actor->subState = 1;
        actor->flags = 1;
        actor->radius = 0x20;
        actor->width = 0x40;
        actor->heightOffset = 0x40;
        actor->height = 0x80;
        f_PlaceActorOnTerrainSurface(actor, (s16)(actor->width - actor->radius), 0, 0);
        actor->unk5A = 0x400;
    }
}

void f_UpdateKujaraSummitQuestPickupState1(Actor *actor)
{
    if (g_InsideWeaponlessInterior == 0) {
        actor->state = 3;
        return;
    }
    switch (actor->behaviour) {
    case 0:
        f_PlacePickupAboveOwner_inl(actor);
        break;
    case 1:
        f_PlacePickupOnGround_inl(actor);
        break;
    }
    f_TestAndQueueActorForRender(actor);
    f_UpdatePickupBlinkRenderFlag(actor, 0);
}

/* Grants Large Fuse item 0x4E, despawns the grabbed pickup, records LargeFuseProgress bit 1, starts The
 * Washing Machine Fuse (event 0x7A), and retires the actor.\n\nEvent ownership atlas: starts 0x7A The Washing
 * Machine Fuse. */
void f_CollectLargeFusePickup(Actor *actor) {
    f_AddItemWithMessage(0x4E, 1);
    f_DespawnGrabbedItem(actor);
    g_GameState.pad1[0x149] |= 2;
    f_StartEvent(0x7A);
    actor->state = 3;
}

void f_UpdatePickupTossedFromOwner(Actor *actor)
{
    u8 *p = actor->linked;
    s16 k;

    switch (actor->subState) {
    case 0:
        actor->x = *(s16 *)(p + 0x2E);
        actor->y = *(s16 *)(p + 0x32) - 0xA0;
        actor->z = *(s16 *)(p + 0x36);
        f_ResolveActorAreaPlanePosition(actor);
        f_ApplyAreaPlaneDirectionToActor(actor);
        actor->speed = 0x1000;
        actor->velY = -0x200;
        actor->onGround = 0;
        actor->subState++;
        break;
    case 1:
        if (actor->velY >= 0) {
            actor->flags = 1;
            actor->subState++;
        }
    case 2:
    case 3:
        if (S16_AT(actor, 0x78) > 0) {
            POS_X(actor) += actor->speed * actor->velX;
            POS_Z(actor) += actor->speed * actor->velZ;
        } else {
            POS_X(actor) -= actor->speed * actor->velX;
            POS_Z(actor) -= actor->speed * actor->velZ;
        }
        POS_Y(actor) += actor->speed * actor->velY;
        f_ResolveActorAreaPlanePosition(actor);
        if (f_ProbeActorTerrainAlongFacing(actor, 0, 0x32) == 1) {
            actor->velY = -0x100;
            actor->subState++;
            actor->speed = actor->speed >> 1;
        } else {
            actor->velY += 0x30;
            if (actor->velY > 0x1000) {
                actor->velY = 0x1000;
            }
        }
        break;
    }
    if (f_TestAndQueueActorForRender(actor) != 0) {
        f_AdvanceActorTimedFrameSequence(actor);
    }
}

typedef struct {
    u8 x0;
    u8 pad1;
    s16 x2;
} S4;
extern S4 g_A05IndexedPersistentPickupDefinitions_Area05[];
void f_IsBlockPickupCollected(s32 i)
{
    S4 *e = &g_A05IndexedPersistentPickupDefinitions_Area05[i];
    s32 v = e->x2;

    if (!(e->x0 & 0x80)) {
        f_TestWorldOrOtherPickupCollectedBit(v, 1);
    } else {
        f_TestAppleCollectedBit(v, 1);
    }
}

extern u8 D_8004C238[];
extern s32 D_800BF85C;
s32 f_InitializeBlockPickup(Actor *actor, s32 i)
{
    S4 *e;
    s32 r;

    actor->allocClass = 5;
    actor->variant = 4;
    actor->callback = D_8004C238;
    e = &g_A05IndexedPersistentPickupDefinitions_Area05[i];
    actor->subtype = e->pad1;
    actor->behaviour = e->x0 & 0x7F;
    actor->unk60 = 1;
    actor->unk62 = e->x2;
    actor->unk64 = 2;
    if (e->x0 & 0x80) {
        actor->unk64 = 6;
    }
    r = f_InitializeSpriteGroundPickupFromRewardSelector(actor, e);
    actor->state = 1;
    actor->subState = 0;
    actor->step = 0;
    actor->subStep = 0;
    return r;
}

void f_UpdateStoneState2(Actor *actor, s32 a1)
{
    u8 *r = f_SpawnAreaIndexedPersistentPickup(actor, a1 + 6, 0);

    if (r) {
        *(s16 *)(r + 0x2E) = actor->x;
        *(s16 *)(r + 0x32) = actor->y;
        *(s16 *)(r + 0x36) = actor->z;
    }
}

void f_UpdateIdleSprite(Actor *actor)
{
    switch (actor->subState) {
    case 0:
        actor->subState++;
        actor->flags = 1;
    case 1:
        f_TestAndQueueActorForRender(actor);
        f_AdvanceActorTimedFrameSequence(actor);
        break;
    }
}

extern u8 g_FileTable[];
extern u8 D_8013B634[];
extern u8 D_80140F7C_u8Array[];
extern u8 D_800A3D18[];
s32 f_InitializeCharlesActor(Actor *actor)
{
    u8 *s = g_FileTable;
    s32 k;

    if (f_InitializeMultiPartActorModel(actor, 0xF, *(s32 *)(s + 0x3C), D_8013B634) != 0) {
        return 0;
    }
    AS_S32(actor->resource) = *(s32 *)(s + 0x38);
    f_InitializeActorScript(actor, D_80140F7C_u8Array, D_800A3D18);

    actor->restAnimation = 0x1D;
    actor->renderKind = 0;
    actor->flags = 1;
    actor->radius = 0x50;
    actor->width = 0xA0;
    actor->heightOffset = 0x80;
    actor->height = 0xE0;
    actor->hitAngle = 0;
    actor->onGround = 0;
    actor->rotX = 0;
    actor->animation = 0x1D;
    actor->renderKind = (actor->renderKind & 0xC0) | 0x80;
    f_SetActorAnimation(actor, actor->restAnimation, 1);
    actor->zone = 0x2B;
    POS_X(actor) = 0x3A800000;
    POS_Y(actor) = 0xD6FC0000;
    POS_Z(actor) = 0x12F00000;
    actor->mirrored = 1;
    f_PlaceActorOnTerrainSurface(actor, 0x60, 1, 0);
    f_ApplyActorOrientationToRotation(actor, 1);
    actor->speed = 0;
    actor->unk52 = 0;
    return 1;
}

typedef struct { s16 pad0, a, pad1, b, pad2, c; } V254;
s32 f_UpdateCharlesState1_2_1(Actor *actor, s16 f) {
    V254 v;
    s32 d = 0;
    u8 *o;
    if (actor->mirrored == 0) {
        if (actor->z > 0x1643) {
            actor->z = 0x1644;
        }
        if (actor->z > 0x1517) {
            d = 1;
        }
    } else {
        if (actor->z < 0x128F) {
            actor->z = 0x128E;
        }
        if (actor->z < 0x13BB) {
            d = 1;
        }
    }
    if (d != 0 || f == 0) {
        actor->unk52 -= 0x280;
        if (actor->unk52 <= 0) {
            if (actor->velY == 0) {
                actor->renderKind = (actor->renderKind & 0xC0) | 0x80;
                if (f == 0) {
                    return 1;
                }
                actor->unk52 = 0x1A00;
                actor->mirrored = 1 - actor->mirrored;
                if (actor->animation != 0x1E) {
                    f_SetActorModelResources(actor, 0xE, D_80140F7C_u8Array);
                    f_SetActorAnimation(actor, 0x1E, 4);
                }
            } else {
                actor->unk52 = 0;
            }
        } else {
            if (actor->velY == 0) {
                actor->renderKind = (actor->renderKind & 0xC0) | 0x80;
                if ((g_FrameCounter_u16 & 3) == 0) {
                    v.a = actor->x;
                    v.b = actor->y + (actor->height - actor->heightOffset);
                    v.c = actor->z;
                    o = f_SpawnTransientEffectAtFixedPosition(0, &v, -0x5A);
                    if (o != 0) {
                        o[0x28] |= 0x80;
                    }
                }
                if (actor->animation != 0x1F) {
                    f_SetActorModelResources(actor, 0xE, D_80140F7C_u8Array);
                    f_SetActorAnimation(actor, 0x1F, 8);
                }
            }
        }
    } else {
        actor->unk52 += 0x60;
        if (actor->unk52 >= 0x1E00) {
            actor->unk52 = 0x1E00;
        }
    }
    return 0;
}

/* Itchy Charles runs from side to side: speeds up, brakes at the ends, sometimes jumps, until he meets a
 * wall or Tomba. */
void f_UpdateCharlesState1_2(u8 *a)
{
    s32 t;
    s32 q;
    s32 r;

    if (g_ScriptedInteractionMode != 0) {
        return;
    }
    if (g_UsingItem != 0) {
        return;
    }
    switch (a[6]) {
    case 0:
        /* at the ends he goes back, else at random */
        if (S16_AT(a, 0x36) < 0x13BB) {
            a[0xBE] = 0;
        } else {
            s32 v;

            if (S16_AT(a, 0x36) >= 0x1518) {
                v = 1;
            } else {
                v = rand() & 1;
            }
            a[0xBE] = v;
        }
        S16_AT(a, 0x52) = 0x1A00;
        if (a[0xBE] == 0) {
            S16_AT(a, 0x44) = S16_AT(a, 0x52);
        } else {
            S16_AT(a, 0x44) = -S16_AT(a, 0x52);
        }
        f_ApplyActorOrientationToRotation(a, 0);
        /* the running animation, for 30 to 75 frames */
        if (a[0x46] != 0x1E) {
            f_SetActorModelResources(a, 0xE, D_80140F7C_u8Array);
            f_SetActorAnimation(a, 0x1E, 4);
        }
        r = rand();
        t = rand();
        r &= 1;
        r *= 30;
        t = (t & 0xF) + 0x1E;
        S16_AT(a, 0x40) = r + t;
        /* a jump on the way, most times */
        if ((rand() & 7) >= 3) {
            S16_AT(a, 0x42) = S16_AT(a, 0x40) / 4;
        } else {
            S16_AT(a, 0x42) = 0;
        }
        S16_AT(a, 0x4A) = 0;
        a[6]++;
        break;
    case 1: /* running */
        if (S16_AT(a, 0x40) != 0) {
            S16_AT(a, 0x40)--;
        }
        /* the jump */
        if (S16_AT(a, 0x42) != 0 && --S16_AT(a, 0x42) == 0) {
            S16_AT(a, 0x4A) = -0x4080;
            S16_AT(a, 0x50) = 0x380;
            if (a[0x46] != 0x14) {
                f_SetActorModelResources(a, -1, 0);
                f_SetActorAnimation(a, 0x14, 4);
            }
            a[0xB] &= 0x3F;
        }
        f_ResolveActorAreaPlanePosition(a);
        S32_AT(a, 0x30) += S16_AT(a, 0x4A) << 8;
        f_AdvanceActorAlongVelocity(a, 1);
        f_SettleActorOnTerrain(a, 0, (s16)(U16_AT(a, 0x86) - U16_AT(a, 0x84)));
        /* in the air */
        if (S16_AT(a, 0x4A) != 0) {
            if (a[0x29] != 0 && S16_AT(a, 0x4A) > 0) {
                S16_AT(a, 0x4A) = 0;
                a[0xB] = (a[0xB] & 0xC0) | 0x80;
                if (a[0x46] != 0x1E) {
                    f_SetActorModelResources(a, 0xE, D_80140F7C_u8Array);
                    f_SetActorAnimation(a, 0x1E, 0);
                }
            } else {
                S16_AT(a, 0x4A) += S16_AT(a, 0x50);
                if (S16_AT(a, 0x4A) == 0) {
                    S16_AT(a, 0x4A) = 1;
                } else if (S16_AT(a, 0x4A) > 0x3A80) {
                    S16_AT(a, 0x4A) = 0x3A80;
                }
            }
        }
        {
        s32 n;

        q = a[0x5F] & 3;
        n = q;
        /* what is in his way */
        if (q != 0) {
            q = S16_AT(a, 0x44);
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
        /* nothing: go on, and at the end rest */
        if (q == 0) {
            if (f_UpdateCharlesState1_2_1(a, S16_AT(a, 0x40)) != 0) {
                a[5] = 0;
            } else {
                {
                    s32 be = a[0xBE];
                    s32 v = U16_AT(a, 0x52);

                    if (be == 0) {
                        S16_AT(a, 0x44) = v;
                    } else {
                        S16_AT(a, 0x44) = -v;
                    }
                }
                f_ApplyActorOrientationToRotation(a, 0);
            }
        } else {
            /* stopped by something: scared for a moment */
            S16_AT(a, 0x44) = 0;
            S16_AT(a, 0x52) = 0;
            S16_AT(a, 0x40) = 0;
            if (S16_AT(a, 0x4A) == 0) {
                if (a[0x46] != 0x24) {
                    f_SetActorModelResources(a, 0xE, D_80140F7C_u8Array);
                    f_SetActorAnimation(a, 0x24, 4);
                }
                a[5] = 1;
                a[6] = 1;
                S16_AT(a, 0x40) = 0x10;
            }
        }
        break;
    }
}

extern s32 g_SceneState_s32;
extern u8 g_EventItchyCharles;
extern u8 g_Tomba_onGround;
extern u8 D_8013C548[];
extern u8 D_8013C570[];
extern u8 D_8013C5C8[];
extern u16 g_TombaZ_u16;
extern u16 g_TombaY_u16;
void f_UpdateCharlesState1_3(u8 *a)
{
    switch (a[6]) {
    case 0:
        f_ResolveActorAreaPlanePosition(a);
        *(s16 *)(a + 0x4A) += *(s16 *)(a + 0x50);
        *(s32 *)(a + 0x30) += *(s16 *)(a + 0x4A) << 8;
        f_SettleActorOnTerrain(a, 0, (s16)(*(s16 *)(a + 0x86) - *(s16 *)(a + 0x84)));
        if (a[0x29] != 0) {
            *(s16 *)(a + 0x4A) = 0;
            a[0xB] = (a[0xB] & 0xC0) | 0x80;
            if (a[0x46] != 0x24) {
                f_SetActorModelResources(a, 0xE, D_80140F7C_u8Array);
                f_SetActorAnimation(a, 0x24, 0);
            }
            a[6]++;
        }
        break;
    case 1:
        if (g_Tomba_onGround != 0) {
            f_LoadActorScript(a, D_8013C548);
            a[0x70] = 2;
            a[6]++;
        }
        break;
    case 2:
        if (a[0x70] == 0xFF) {
            if (g_EventItchyCharles == 0) {
                f_LoadActorScript(a, D_8013C570);
            } else {
                f_LoadActorScript(a, D_8013C5C8);
            }
            a[0x70] = 2;
            a[6]++;
        }
        break;
    case 3:
        if (a[0x70] == 0xFF) {
            a[0xC] = 9;
            *(s16 *)(a + 0x4E) = g_TombaZ_u16 + g_TombaY_u16;
            if (a[0x46] != 0x24) {
                f_SetActorModelResources(a, 0xE, D_80140F7C_u8Array);
                f_SetActorAnimation(a, 0x24, 4);
            }
            *(s16 *)(a + 0x40) = 0x5A;
            g_GameState.pad1[0x196] |= 0x20;
            a[6]++;
        }
        break;
    case 4:
        if ((g_SceneState_s32 & 0xFFFF0000) == 0x86010000) {
            f_BeginScriptedInteractionAudio(1, 3);
            a[0xC] = 9;
            *(s16 *)(a + 0x4E) = 0;
            a[6] = 0;
            a[5] = 4;
            g_GameState.pad1[0x196] &= 0xDF;
        } else if (--*(s16 *)(a + 0x40) <= 0 || *(s16 *)(a + 0x4E) != (s16)(g_TombaZ_u16 + g_TombaY_u16)) {
            *(s16 *)(a + 0x4E) = 0;
            a[0xC] = 2;
            a[6] = 0;
            a[5] = 2;
            g_GameState.pad1[0x196] &= 0xDF;
        }
        break;
    }
}

extern u8 g_ItemUseState;
extern s16 g_TombaZ;
extern u8 D_8013C5E0[];
void f_UpdateCharlesState1_1_0(Actor *a, s32 k, s32 m, s32 flag);
/* Lifecycle of the character of the Itchy Charles event: runs away from Tomba, who has to grab him to talk
 * and give him the salve. */
void f_UpdateCharlesActor(Actor *actor)
{
    Tomba *tomba;
    Actor *e;
    s32 k;

    switch (actor->state) {
    case 0:
        if (f_InitializeCharlesActor(actor) != 0) {
            actor->unk4E = 0;
            actor->subState = 1;
            actor->step = 0;
            actor->state++;
        }
        break;
    case 1: /* free */
        f_TestAndQueueActorForRender(actor);
        switch (actor->subState) {
        case 0: /* choose: rest or run */
            if (g_ScriptedInteractionMode != 0) {
                break;
            }
            if (g_UsingItem != 0) {
                break;
            }
            if ((u32)(rand() & 0xF) < 3) {
                actor->subState = 1;
            } else {
                actor->subState = 2;
            }
            actor->step = 0;
            break;
        case 1: /* rest */
            if (g_ScriptedInteractionMode != 0) {
                break;
            }
            if (g_UsingItem != 0) {
                break;
            }
            switch (actor->step) {
            case 0:
                f_UpdateCharlesState1_1_0(actor, 0x24, 4, 0);
                actor->timer = 0x14;
                actor->step++;
                break;
            case 1:
                if (actor->timer != 0) {
                    actor->timer--;
                } else {
                    actor->subState = 0;
                }
                break;
            }
            break;
        case 2: /* run */
            f_UpdateCharlesState1_2(actor);
            break;
        case 3: /* caught: he talks and waits for the item */
            f_UpdateCharlesState1_3(actor);
            break;
        case 4: /* the item is being given */
            switch (actor->step) {
            case 0:
                tomba = g_SceneState;
                e = f_SpawnAreaLinkedItemPickupActor(actor, tomba->subtype);
                if (e != 0) {
                    AS_PTR(tomba->resource) = e;
                    e->behaviour = 0;
                    e->rotY = 0x400;
                    actor->step++;
                }
                break;
            case 1: /* used: he thanks and goes away */
                if (g_ItemUseState == 0) {
                    f_LoadActorScript(actor, D_8013C5E0);
                    actor->scriptStatus = 2;
                    actor->step++;
                }
                break;
            case 2:
                if (actor->scriptStatus == 0xFF) {
                    actor->state = 3;
                }
                break;
            }
            break;
        }
        f_RunActorScriptInterpreter(actor);
        f_AdvanceActorAnimationAndStoreCompletion(actor);
        if (actor->active != 0) {
            f_UpdateActorScaledOffsetModelTransforms(actor);
        }
        actor->hitAngle = 0;
        actor->contactSide = 0;
        actor->onGround = 0;
        break;
    case 2: /* grabbed by Tomba */
        tomba = g_Tomba;
        actor->active = tomba->active;
        if (actor->active != 0) {
            f_QueueClass2Or9ActorForRender(actor);
        }
        switch (actor->subState) {
        case 2: /* He lets go: they face each other. */
        case 3:
            actor->flags = 1;
            actor->renderKind &= 0x3F;
            f_BeginScriptedInteractionAudio(1, 3);
            {
                s32 u = *(u16 *)&g_TombaZ;
                if (g_TombaZ >= 0x251C) {
                    actor->z = u - 0x64;
                    actor->mirrored = 0;
                    tomba->z = tomba->z + 0x64;
                } else {
                    actor->z = u + 0x64;
                    actor->mirrored = 1;
                    tomba->z = tomba->z - 0x64;
                }
            }
            actor->heightOffset = 0x80;
            actor->height = 0xE0;
            actor->velY = 0;
            actor->unk50 = 0x380;
            f_ApplyActorOrientationToRotation(actor, 0);
            if (actor->animation != 0x19) {
                f_SetActorModelResources(actor, -1, 0);
                f_SetActorAnimation(actor, 0x19, 0);
            }
            actor->state = 1;
            actor->subState = 3;
            actor->step = 0;
            break;
        default: /* held */
            if (actor->step == 0) {
                actor->height = 0x60;
                actor->renderKind &= 0x3F;
                actor->heightOffset = 0;
                actor->speed = 0;
                actor->velY = 0;
                if (actor->animation != 0x23) {
                    f_SetActorModelResources(actor, 0xE, D_80140F7C_u8Array);
                    f_SetActorAnimation(actor, 0x23, 0);
                }
                actor->step++;
            }
            break;
        }
        f_AdvanceActorAnimationAndStoreCompletion(actor);
        f_UpdateActorScaledOffsetModelTransforms(actor);
        actor->contactSide = 0;
        actor->onGround = 0;
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

void f_UpdateCharlesState1_1_0(Actor *actor, s32 k, s32 m, s32 flag)
{
    s16 mm = m;
    if (actor->animation != (u8)k) {
        if (flag) {
            f_SetActorModelResources(actor, -1, 0);
        } else {
            f_SetActorModelResources(actor, 0xE, D_80140F7C_u8Array);
        }
        f_SetActorAnimation(actor, k, mm);
    }
}

extern u8 D_80141AF8[];
extern u8 D_8013C748[];
extern u8 D_8013C768[];
extern u8 D_8013C7C0[];
extern u8 D_8013C810[];
/* Runs the Hot Spring actor's interactive dialogue before completion. Script selection distinguishes an
 * inactive Fatigue Curing Spa event, a missing Hot Water Bucket, and the bucket-owned branch; returns nonzero
 * when the sequence finishes. */
s32 f_RunKujaraHotSpringInteraction(Actor *actor) {
    u8 *g;

    switch (actor->step) {
    case 0:
        if (actor->hitAngle == 3) {
            actor->step = 1;
            f_BeginScriptedInteractionAudio(1, 1);
            f_InitializeActorScript(actor, D_80141AF8, D_8013C748);
            actor->scriptStatus = 1;
        }
        break;
    case 1:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            g = (u8 *)&g_GameState;
            if (g[0xB4] == 0) {
                f_InitializeActorScript(actor, D_80141AF8, D_8013C768);
            } else if (g[0x2A8] == 0) {
                f_InitializeActorScript(actor, D_80141AF8, D_8013C7C0);
            } else {
                f_InitializeActorScript(actor, D_80141AF8, D_8013C810);
            }
            actor->scriptStatus = 1;
            actor->step++;
        }
        break;
    case 2:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            actor->step = 0;
            return 1;
        }
        break;
    }
    return 0;
}

extern u8 D_8014005C[];
extern u8 D_8013BA8C[];
extern u8 D_8013C83C[];
static inline s32 hot_step(Actor *actor)
{
    switch (actor->step) {
    case 0:
        actor->step = 1;
        f_InitializeActorScript(actor, D_80141AF8, D_8013C748);
        actor->scriptStatus = 1;
        break;
    case 1:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            f_InitializeActorScript(actor, D_80141AF8, D_8013C83C);
            actor->scriptStatus = 1;
            actor->step++;
        }
        break;
    case 2:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            actor->step = 0;
            return 1;
        }
        break;
    }
    return 0;
}
/* Lifecycle for the Kujara hot-spring quest actor, selecting scripted behavior from HotSpringProgress bit
 * 0x80 and maintaining multipart animation, rendering, and cleanup. */
void f_UpdateKujaraHotSpringActor(Actor *actor)
{
    u8 *g;

    switch (actor->state) {
    case 0:
        g = g_FileTable;
        if (f_InitializeMultiPartActorModel(actor, 0xD, *(s32 *)(g + 0x88), D_8013BA8C) != 0) {
            break;
        }
        AS_S32(actor->resource) = *(s32 *)(g + 0x8C);
        f_StartActorSkeletalAnimation(actor, D_80141AF8, 0);
        actor->flags = 9;
        actor->radius = 0x96;
        actor->width = 0x12C;
        actor->heightOffset = 0x80;
        actor->height = 0x100;
        actor->hitAngle = 0;
        actor->onGround = 0;
        actor->behaviour = 0;
        actor->renderKind = 0xF;
        actor->state++;
        break;
    case 1:
        switch (actor->subState) {
        case 0:
            if (D_800BF9BF & 0x80) {
                actor->subState = 1;
            } else {
                f_RunKujaraHotSpringInteraction(actor);
            }
            break;
        case 1:
            if (hot_step(actor)) {
                actor->state = 3;
            }
            break;
        }
        if (f_TestAndQueueActorForRender(actor) != 0) {
            f_AdvanceActorAnimationAndStoreCompletion(actor);
            f_UpdateActorScaledOffsetModelTransforms(actor);
        }
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

s32 f_SetKainenPartsScriptStep(void *arg0) {
    s32 temp_a0;
    s32 temp_a2;
    s32 var_s0;
    void *var_s1;

    var_s0 = 0;
    var_s1 = arg0;
    do {
        temp_a0 = S32_AT(var_s1, 0xC0);
        var_s1 += 4;
        temp_a2 = var_s0;
        var_s0 += 1;
        f_SetActorPartModel(temp_a0, 0x21, temp_a2);
    } while (var_s0 < 0xD);
    return 1;
}

s32 f_UpdateKainenConversation(Actor *actor)
{
    s32 s = actor->step;

    switch (s) {
    case 0:
        actor->step = 1;
        f_InitializeActorScript(actor, D_80141AF8, D_8013C748);
        actor->scriptStatus = 1;
        break;
    case 1:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus != 0xFF) {
            return 0;
        }
        f_InitializeActorScript(actor, D_80141AF8, D_8013C83C);
        actor->scriptStatus = s;
        actor->step++;
        break;
    case 2:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus != 0xFF) {
            return 0;
        }
        actor->step = 0;
        return 1;
    }
    return 0;
}

s32 f_QueueActorWhenInTombaZone();
s32 f_UpdateFallingPropPhysics(Actor *actor)
{
    u8 *g;

    f_TestAndQueueActorForRender(actor);
    g = g_GameState_u8Array_2;
    if ((*(u16 *)(g + 0x5E6) >> g_GameState_u8Array_2[0]) & 1) {
        f_AddActorToContactList(actor);
    } else if (!f_QueueActorWhenInTombaZone(actor)) {
        return 0;
    }
    switch (actor->step) {
    case 0:
        actor->step++;
        f_ResolveActorAreaPlanePosition(actor);
        f_ResolveActorTerrainSurfaceOrientation(actor);
        {
            u16 x = g_GroundYaw;
            actor->velY = 0;
            actor->unk50 = 0x800;
            actor->rotY = x;
        }
    case 1:
        POS_Y(actor) += actor->velY << 8;
        actor->velY += actor->unk50;
        if (actor->velY > 0x3000) {
            actor->velY = 0x3000;
        }
        break;
    }
    f_UpdateActorUnscaledModelTransforms(actor);
    f_ResolveActorAreaPlanePosition(actor);
    if (!f_ProbeActorTerrainAlongFacing(actor, 0, (s16)(actor->height - actor->heightOffset))) {
        return 0;
    }
    f_ResolveActorTerrainSurfaceOrientation(actor);
    {
        u16 x = g_GroundYaw;
        u16 y = g_GroundPitch;
        actor->step = 0;
        actor->rotY = x;
        actor->rotZ = y;
    }
    return 1;
}

typedef struct {
    s16 x0;
    s16 x2;
    u8 pad4[6];
} S10;
extern S10 D_8013C9D4[];
void f_IsBlockChestCollected(s32 i)
{
    f_TestWorldOrOtherPickupCollectedBit(D_8013C9D4[i].x2, 1);
}

typedef struct {
    s16 x0;
    s16 x2;
    s16 x4;
    s16 x6;
    s16 x8;
} S10b;
extern S10b D_8013C9D4_S10bArray[];
extern u8 D_80040558[];
void f_InitializeBlockChest(Actor *actor, s32 i)
{
    S10b *e;
    S10b *t = D_8013C9D4_S10bArray;
    e = &t[i];

    actor->unk0E = e->x2;
    actor->unk68 = e->x6;
    actor->unk60 = e->x8;
    if (actor->unk68 == 0) {
        actor->unk62 = 1;
    } else {
        __asm__ volatile("");
        actor->unk62 = 4;
    }
    actor->unk64 = 2;
    actor->allocClass = 2;
    actor->variant = 8;
    actor->behaviour = 7;
    AS_PTR(actor->callback) = D_80040558;
    actor->subState = 1;
    actor->flags = 1;
    actor->radius = 0x40;
    actor->width = 0x80;
    actor->state = 0;
    actor->step = 0;
    actor->subStep = 0;
    actor->onGround = 0;
    actor->hitAngle = 0;
    actor->heightOffset = 0x96;
    actor->height = 0x96;
    actor->animation = 0;
}

void f_BreakObjectInsideBlock(void *arg0) {
    u8 temp_v1;

    if ((U8_AT(arg0, 0x5F) != 0) || ((temp_v1 = U8_AT(arg0, 0x29), (temp_v1 != 0)) && (temp_v1 != 0x80))) {
        f_SpawnEffectTemplateInstances(S32_AT(VOIDP_AT(arg0, 0xC0), 0x40), arg0 + 0x2C, 0x700, 8);
        f_PlaySoundEffect(0xC, 0, 0);
        S8_AT(arg0, 4) = 3;
    }
}

extern u8 D_800BF9C0;
extern u8 g_CameraState_mode;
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
    if (g_GameState.pad1[0x27D]) {
        return 1;
    }
    if (g_GameState.pad1[0x280]) {
        return 2;
    }
    if (g_GameState.pad1[0x27E]) {
        return 3;
    }
    if (g_GameState.pad1[0x27F]) {
        return 4;
    }
    return 0;
}
/* Selects the first owned Rare Fish, Shrimp, Squid, or Crab, runs its item-specific hand-in scripts, focuses
 * the camera, and chooses the all-four completion branch. Returns nonzero after no deliverable rare creature
 * remains. */
s32 f_RunRareCollectionItemTurnInSequence(Actor *actor)
{
    u8 k;

    switch (actor->step) {
    case 0:
        if (actor->hitAngle == 3) {
            s32 one = 1;
            actor->step += one;
            f_BeginScriptedInteractionAudio(one, one);
        }
        break;
    case 1:
        actor->step++;
        if (g_GameState.pad1[0x27D]) {
            f_InitializeActorScript(actor, D_80140F7C_u8Array, D_8013CB18);
            actor->unkBF = 0;
        } else if (g_GameState.pad1[0x280]) {
            f_InitializeActorScript(actor, D_80140F7C_u8Array, D_8013CB70);
            actor->unkBF = 1;
        } else if (g_GameState.pad1[0x27E]) {
            f_InitializeActorScript(actor, D_80140F7C_u8Array, D_8013CBC8);
            actor->unkBF = 2;
        } else if (g_GameState.pad1[0x27F]) {
            f_InitializeActorScript(actor, D_80140F7C_u8Array, D_8013CC20);
            actor->unkBF = 3;
        }
        actor->scriptStatus = 1;
        break;
    case 2:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            k = actor->unkBF;
            if (k == 0) {
                f_InitializeActorScript(actor, D_80140F7C_u8Array, D_8013CB50);
            } else if (k == 1) {
                f_InitializeActorScript(actor, D_80140F7C_u8Array, D_8013CBA8);
            } else if (k == 2) {
                f_InitializeActorScript(actor, D_80140F7C_u8Array, D_8013CC00);
            } else if (k == 3) {
                f_InitializeActorScript(actor, D_80140F7C_u8Array, D_8013CC58);
            }
            actor->scriptStatus = 1;
            actor->step++;
            g_CameraState_mode = 8;
            f_SetCameraFocusPosition(POS(actor));
        }
        break;
    case 3:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            if ((D_800BF9C0 & 0xF) == 0xF) {
                f_InitializeActorScript(actor, D_80140F7C_u8Array, D_8013CCA4);
            } else {
                f_InitializeActorScript(actor, D_80140F7C_u8Array, D_8013CC78);
            }
            actor->scriptStatus = 1;
            actor->step++;
        } else {
            f_SetCameraFocusPosition(POS(actor));
        }
        break;
    case 4:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            if (func_801149A8_flag() != 0) {
                actor->step = 1;
            } else {
                f_EndScriptedInteractionAudio();
                actor->step = 0;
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
extern u8 g_EventARareCollection;
/* f_UpdateRareCollectionUnstartedInteractionState0, inlined */
static inline s32 f_UpdateRareCollectionUnstartedInteractionState0_inl(Actor *actor) {
    switch (actor->step) {
    case 0:
        if (actor->hitAngle == 3) {
            actor->step = 1;
            f_BeginScriptedInteractionAudio(1, 1);
        }
        break;
    case 1:
        actor->step = 2;
        f_InitializeActorScript(actor, D_80140F7C_u8Array, D_8013CA08);
        actor->scriptStatus = 1;
        break;
    case 2:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            actor->step = 0;
            return 1;
        }
        break;
    }
    return 0;
}
/* f_FindCarriedRareItem, inlined */
static inline s32 f_FindCarriedRareItem_inl(void)
{
    u8 *g = (u8 *)&g_GameState;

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
/* f_RunWashingExpertScriptA, inlined */
static inline void f_RunWashingExpertScriptA_inl(Actor *actor)
{
    switch (actor->step) {
    case 0:
        if (actor->hitAngle == 3) {
            actor->step++;
            f_BeginScriptedInteractionAudio(1, 1);
        }
        break;
    case 1:
        actor->step = 2;
        f_InitializeActorScript(actor, D_80140F7C_u8Array, D_8013CA80);
        actor->scriptStatus = 1;
        break;
    case 2:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            actor->step = 0;
            f_EndScriptedInteractionAudio();
        }
        break;
    }
}
/* f_RunWashingExpertScriptB, inlined */
static inline void f_RunWashingExpertScriptB_inl(Actor *actor)
{
    switch (actor->step) {
    case 0:
        if (actor->hitAngle == 3) {
            actor->step++;
            f_BeginScriptedInteractionAudio(1, 1);
        }
        break;
    case 1:
        actor->step = 2;
        f_InitializeActorScript(actor, D_80140F7C_u8Array, D_8013CAB0);
        actor->scriptStatus = 1;
        break;
    case 2:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            actor->step = 0;
            f_EndScriptedInteractionAudio();
        }
        break;
    }
}
/* Handles the A Rare Collection NPC while the event is unstarted, including introductory dialogue, detection
 * of an owned rare creature, delayed entry into the turn-in loop, and the completion dialogue transition. */
void f_RunRareCollectionUnstartedInteraction(u8 *a)
{
    switch (a[5]) {
    case 0:
        if (f_UpdateRareCollectionUnstartedInteractionState0_inl(a) != 0) {
            if (f_FindCarriedRareItem_inl() != 0) {
                a[5] = 2;
                *(u16 *)(a + 0x40) = 0x1E;
            } else {
                f_EndScriptedInteractionAudio();
                a[5] = 1;
            }
        }
        break;
    case 1:
        f_RunWashingExpertScriptA_inl(a);
        break;
    case 2:
        if (--*(s16 *)(a + 0x40) == 0) {
            a[6] = 1;
            a[5]++;
        }
        break;
    case 3:
        if (f_RunRareCollectionItemTurnInSequence(a) != 0) {
            if (g_EventARareCollection == 0xFF) {
                a[5] = 4;
            } else {
                a[5] = 1;
            }
        }
        break;
    case 4:
        f_RunWashingExpertScriptB_inl(a);
        break;
    }
}

/* f_RunWashingExpertScriptA inlined, its table as a macro argument (a parameter gets the address loaded early) */
#define SUB_TALK(p, T) switch ((p)[6]) { \
    case 0:                                                                                                            \
        if ((p)[0x2B] == 3) {                                                                                          \
            (p)[6]++;                                                                                                  \
            f_BeginScriptedInteractionAudio(1, 1);                                                                                       \
        }                                                                                                              \
        break;                                                                                                         \
    case 1:                                                                                                            \
        (p)[6] = 2;                                                                                                    \
        f_InitializeActorScript(p, D_80140F7C_u8Array, T);                                                                               \
        (p)[0x70] = 1;                                                                                                 \
        break;                                                                                                         \
    case 2:                                                                                                            \
        f_RunActorScriptInterpreter(p);                                                                                              \
        if ((p)[0x70] == 0xFF) {                                                                                       \
            (p)[6] = 0;                                                                                                \
            f_EndScriptedInteractionAudio();                                                                                           \
        }                                                                                                              \
        break;                                                                                                         \
    } /* end of SUB_TALK */
/* Handles the A Rare Collection NPC while the event is active, routing owned creatures through the turn-in
 * loop and switching to completed-event dialogue when the event reaches its terminal state. */
void f_RunRareCollectionActiveInteraction(Actor *actor)
{
    switch (actor->subState) {
    case 0:
        if (f_FindCarriedRareItem_inl() != 0) {
            actor->subState = 2;
        } else {
            actor->subState = 1;
        }
        break;
    case 1:
        SUB_TALK((u8 *)actor, D_8013CA80);
        break;
    case 2:
        if (f_RunRareCollectionItemTurnInSequence(actor) != 0) {
            if (g_EventARareCollection == 0xFF) {
                actor->subState = 3;
            } else {
                actor->subState = 1;
            }
        }
        break;
    case 3:
        SUB_TALK((u8 *)actor, D_8013CAB0);
        break;
    }
}

extern s32 g_FileTableEntry15;
extern s32 g_FileTableEntry14;
extern u8 D_8013B42C[];
extern u8 D_8013B81C[];
/* Lifecycle for the A Rare Collection interaction actor, including purified-area model selection, scripted
 * dialogue branches, animation, rendering, and cleanup. */
void f_UpdateRareCollectionQuestActor(Actor *actor)
{
    s32 r;

    switch (actor->state) {
    case 0:
        if (!(g_PurifiedAreas & 0x20)) {
            r = f_InitializeMultiPartActorModel(actor, 0xF, g_FileTableEntry15, D_8013B42C);
        } else {
            r = f_InitializeMultiPartActorModel(actor, 0xF, g_FileTableEntry15, D_8013B81C);
        }
        if (r != 0) {
            break;
        }
        AS_S32(actor->resource) = g_FileTableEntry14;
        actor->renderKind = 0;
        actor->flags = 9;
        actor->radius = 0x8C;
        actor->width = 0x118;
        actor->heightOffset = 0x80;
        actor->height = 0x100;
        actor->hitAngle = 0;
        actor->onGround = 0;
        actor->rotX = 0;
        actor->rotZ = 0;
        actor->rotY = -0x500;
        actor->state++;
        f_StartActorSkeletalAnimation(actor, D_80140F7C_u8Array, 0x10);
        if (g_EventARareCollection == 0) {
            actor->subtype = 0;
        } else if (g_EventARareCollection != 0xFF) {
            actor->subtype = 1;
        } else {
            actor->subtype = 2;
        }
        break;
    case 1:
        switch (actor->subtype) {
        case 0:
            f_RunRareCollectionUnstartedInteraction(actor);
            break;
        case 1:
            f_RunRareCollectionActiveInteraction(actor);
            break;
        case 2:
            switch (actor->step) {
            case 0:
                if (actor->hitAngle == 3) {
                    actor->step = 1;
                    f_BeginScriptedInteractionAudio(1, 1);
                }
                break;
            case 1:
                actor->step = 2;
                f_InitializeActorScript(actor, D_80140F7C_u8Array, D_8013CAB0);
                actor->scriptStatus = 1;
                break;
            case 2:
                f_RunActorScriptInterpreter(actor);
                if (actor->scriptStatus == 0xFF) {
                    actor->step = 0;
                    f_EndScriptedInteractionAudio();
                }
                break;
            }
            break;
        }
        f_TestAndQueueActorForRender(actor);
        f_AdvanceActorAnimationAndStoreCompletion(actor);
        f_UpdateActorScaledOffsetModelTransforms(actor);
        actor->hitAngle = 0;
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

s32 f_FindCarriedRareItem(void)
{
    u8 *g = (u8 *)&g_GameState;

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

s32 f_PlaceRareItem0ScriptStep(void *a0)
{
    f_SpawnPlacedRareItem(a0, 0);
    return 1;
}

s32 f_PlaceRareItem1ScriptStep(void *a0)
{
    f_SpawnPlacedRareItem(a0, 1);
    return 1;
}

s32 f_PlaceRareItem2ScriptStep(void *a0)
{
    f_SpawnPlacedRareItem(a0, 0x2);
    return 1;
}

s32 f_PlaceRareItem3ScriptStep(void *a0)
{
    f_SpawnPlacedRareItem(a0, 0x3);
    return 1;
}

extern u8 g_CameraState_u8Array[];
extern s16 D_801003F8;
s32 f_ShowRareCollectionCameraScriptStep(u8 *a)
{
    u8 *e = g_CameraState_u8Array;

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
extern G868 D_800BF868_G868;
s32 f_SpawnRareCollectionBeamScriptStep(u8 *a) {
    u8 *n;
    s16 *p;
    n = f_SpawnTransientEffect(0x615, 0);
    if (n != 0) {
        n[3] = 1;
        n[0x28] |= 0x80;
        S16_AT(n, 0x50) = U16_AT(*(u8 **)(a + 0xDC), 0x2C);
        p = (s16 *)(n + 0x50);
        p[1] = U16_AT(*(u8 **)(a + 0xDC), 0x30);
        p[2] = U16_AT(*(u8 **)(a + 0xDC), 0x34);
        p[4] = 0x3D80;
        p[5] = -0x1EE8;
        p[6] = 0x2882;
        D_800BF868_G868.p = n;
        f_PlaySoundEffect(0x38, 0xD, 0);
    }
    return 1;
}

extern void *D_800BF868;
s32 f_EndRareCollectionBeamScriptStep(void) {
    S8_AT(D_800BF868, 4) = 3;
    return 1;
}

s32 f_UpdateRareCollectionUnstartedInteractionState0(Actor *actor) {
    switch (actor->step) {
    case 0:
        if (actor->hitAngle == 3) {
            actor->step = 1;
            f_BeginScriptedInteractionAudio(1, 1);
        }
        break;
    case 1:
        actor->step = 2;
        f_InitializeActorScript(actor, D_80140F7C_u8Array, D_8013CA08);
        actor->scriptStatus = 1;
        break;
    case 2:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            actor->step = 0;
            return 1;
        }
        break;
    }
    return 0;
}

void f_RunWashingExpertScriptA(Actor *actor)
{
    switch (actor->step) {
    case 0:
        if (actor->hitAngle == 3) {
            actor->step++;
            f_BeginScriptedInteractionAudio(1, 1);
        }
        break;
    case 1:
        actor->step = 2;
        f_InitializeActorScript(actor, D_80140F7C_u8Array, D_8013CA80);
        actor->scriptStatus = 1;
        break;
    case 2:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            actor->step = 0;
            f_EndScriptedInteractionAudio();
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
void f_RunWashingExpertScriptB(Actor *actor)
{
    switch (actor->step) {
    case 0:
        if (actor->hitAngle == 3) {
            actor->step++;
            f_BeginScriptedInteractionAudio(1, 1);
        }
        break;
    case 1:
        actor->step = 2;
        f_InitializeActorScript(actor, D_80140F7C_u8Array, D_8013CAB0);
        actor->scriptStatus = 1;
        break;
    case 2:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            actor->step = 0;
            f_EndScriptedInteractionAudio();
        }
        break;
    }
}

void f_RunWashingExpertScriptB_801158E0(Actor *actor)
{
    switch (actor->step) {
    case 0:
        if (actor->hitAngle == 3) {
            actor->step++;
            f_BeginScriptedInteractionAudio(1, 1);
        }
        break;
    case 1:
        actor->step = 2;
        f_InitializeActorScript(actor, D_80140F7C_u8Array, D_8013CAB0);
        actor->scriptStatus = 1;
        break;
    case 2:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            actor->step = 0;
            f_EndScriptedInteractionAudio();
        }
        break;
    }
}

extern u8 *g_SpawnedPickup_u8Ptr;
s32 f_WashOilyTravelerScriptStep(Actor *actor) {
    u8 *c;

    switch (actor->interaction) {
    case 0:
        f_SetActorModelResources(actor, 0xE, D_80140F7C_u8Array);
        f_SetActorAnimation(actor, 0x11, 0);
        actor->interaction++;
    case 1:
        if ((u16)(g_FrameCounter_u16 % 6U) == 0) {
            f_PlaySoundEffect(8, 6, -0x1E);
        }
        actor->tintR = actor->tintG = actor->tintB = actor->tintR + 1;
        if (actor->tintR >= 0x7F) {
            c = g_SpawnedPickup_u8Ptr;
            if (c != 0) {
                c[4] = 2;
                c[5] = 0;
                *(s16 *)(c + 0x60) = 0;
            }
            actor->renderMode &= 0xFD;
            f_SetActorModelResources(actor, -1, 0);
            f_SetActorAnimation(actor, 0xAC, 0);
            actor->interaction++;
        }
        break;
    case 2:
        if (actor->animationDone == 1) {
            f_SetActorModelResources(actor, 0xE, D_80140F7C_u8Array);
            f_SetActorAnimation(actor, 4, 0);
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
extern u16 g_Tomba_zInt;
u8 *f_SpawnAreaLinkedItemPickupActor();
/* Runs the Oil-Smeared Traveler item-use interaction. It accepts the relevant item ranges, spawns the
 * held-item presentation actor, selects the item-specific response, and returns non-consumed alternatives to
 * inventory without a message. */
void f_RunOilSmearedTravelerItemExchange(Actor *actor)
{
    s32 r;
    u8 *e;
    Actor *q;

    switch (actor->subState) {
    case 0:
        if (f_TestAndQueueActorForRender(actor) == 0) {
            break;
        }
        r = actor->hitAngle;
        /* a talk */
        if (r == 3) {
            f_BeginScriptedInteractionAudio(1, 1);
            f_LoadActorScript(actor, D_800A3D70);
            actor->scriptStatus = 2;
            actor->step = 0;
            actor->subState++;
        } else {
            e = g_SceneState;
            /* the item used on him */
            if (e[2] == 1 && r == 2) {
                switch (actor->contactSide = e[3]) {
                case 0x59: /* only these items */
                case 0x5A:
                case 0x5B:
                case 0x5C:
                case 0x66:
                case 0x67:
                case 0x68:
                    f_BeginScriptedInteractionAudio(1, 1);
                    q = f_SpawnAreaLinkedItemPickupActor(actor, e[3]);
                    *(u8 **)(e + 0x3C) = q;
                    if (q != 0) {
                        q->behaviour = 0;
                    }
                    f_LoadActorScript(actor, D_8013CE04);
                    g_Tomba_zInt = actor->z;
                    actor->step = 0;
                    actor->subState = r;
                    break;
                }
            }
        }
        break;
    case 1: /* the talk */
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        if (actor->scriptStatus == 0xFF) {
            switch (actor->step) {
            case 0:
                f_LoadActorScript(actor, D_8013CDD4);
                actor->scriptStatus = 2;
                actor->step++;
                break;
            case 1:
                actor->subState = 0;
                break;
            }
        }
        f_RunActorScriptInterpreter(actor);
        break;
    case 2: /* the item */
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        switch (actor->step) {
        case 0:
            if (g_ItemUseState == 0) {
                actor->scriptStatus = 2;
                actor->subStep = 0;
                actor->step++;
            }
            break;
        case 1:
            if (actor->scriptStatus == 0xFF) {
                /* 0x66 is the one he wants */
                switch (actor->subStep) {
                case 0:
                    if (actor->contactSide == 0x66) {
                        f_LoadActorScript(actor, D_8013CE1C);
                        actor->subStep = 1;
                    } else {
                        f_LoadActorScript(actor, D_8013CEA4);
                        actor->subStep = 2;
                    }
                    actor->scriptStatus = 2;
                    break;
                case 1:
                    actor->behaviour = 1;
                    actor->subState = 0;
                    break;
                case 2: /* any other goes back to the inventory */
                    f_AddItemWithoutMessage(actor->contactSide, 1);
                    actor->subState = 0;
                    break;
                }
            }
            break;
        }
        f_RunActorScriptInterpreter(actor);
        break;
    }
    f_AdvanceActorAnimationAndStoreCompletion(actor);
}

extern u8 D_8013B6AC[];
extern u8 g_EventOilSmearedTraveler;
extern u8 D_8013CEDC[];
/* Lifecycle for the Oil-Smeared Traveler quest actor, dispatching normal and scripted interaction modes from
 * the persistent event state. */
void f_UpdateOilSmearedTravelerActor(Actor *actor)
{
    u8 *g;

    switch (actor->state) {
    case 0:
        g = g_FileTable;
        if (f_InitializeMultiPartActorModel(actor, 0xF, *(s32 *)(g + 0x3C), D_8013B6AC) != 0) {
            break;
        }
        AS_S32(actor->resource) = *(s32 *)(g + 0x38);
        f_InitializeActorScript(actor, D_80140F7C_u8Array, D_800A3D18);
        actor->renderKind = 0x80;
        actor->flags = 9;
        actor->radius = 0x60;
        actor->width = 0xC0;
        actor->heightOffset = 0xC0;
        actor->height = 0x158;
        actor->restAnimation = 4;
        actor->hitAngle = 0;
        actor->onGround = 0;
        S16_AT(actor, 0x58) = 0;
        S16_AT(actor, 0x56) = 0;
        S16_AT(actor, 0x54) = 0;
        if (g_EventOilSmearedTraveler != 0xFF) {
            f_SetActorModelResources(actor, -1, 0);
            f_SetActorAnimation(actor, 0xDF, 0);
            actor->tintB = 0x30;
            actor->tintG = 0x30;
            actor->tintR = 0x30;
            actor->behaviour = 0;
            actor->renderMode |= 2;
        } else {
            f_SetActorAnimation(actor, 4, 0);
            actor->behaviour = 1;
        }
        actor->state++;
        break;
    case 1:
        switch (actor->behaviour) {
        case 0:
            f_RunOilSmearedTravelerItemExchange(actor);
            break;
        case 1:
            switch (actor->subState) {
            case 0:
                if (f_TestAndQueueActorForRender(actor) != 0 && actor->hitAngle == 3) {
                    f_SetActorAnimationIfChanged(actor, actor->restAnimation, 4);
                    f_BeginScriptedInteractionAudio(1, 1);
                    f_LoadActorScript(actor, D_800A3D70);
                    actor->scriptStatus = 2;
                    actor->step = 0;
                    actor->subState++;
                }
                break;
            case 1:
                actor->active = 1;
                f_QueueClass2Or9ActorForRender(actor);
                if (actor->scriptStatus == 0xFF) {
                    switch (actor->step) {
                    case 0:
                        actor->dialogue = 4;
                        f_LoadActorScript(actor, D_8013CEDC);
                        actor->scriptStatus = 2;
                        actor->step++;
                        break;
                    case 1:
                        actor->subState = 0;
                        break;
                    }
                }
                f_RunActorScriptInterpreter(actor);
                break;
            }
            f_AdvanceActorAnimationAndStoreCompletion(actor);
            break;
        }
        if (actor->active != 0) {
            f_UpdateActorScaledOffsetModelTransforms(actor);
        }
        actor->hitAngle = 0;
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

extern s32 D_8013F60C[];
void f_DrawToradakoShot();
void f_UpdateToradakoShotState2_0(Actor *arg0);
void f_UpdateToradakoShotState2_1(Actor *a);
void f_UpdateToradakoShotState2_2(Actor *arg0);
void f_UpdateToradakoShotActor(Actor *actor) {
    s32 s = actor->state;
    u8 *p = (u8 *)&actor->unk60;
    Actor *b;
    s32 n;
    u8 c;
    switch (s) {
    case 0:
        actor->renderKind = 0x20;
        *(void (**)())((u8 *)&actor->tintR) = f_DrawToradakoShot;
        actor->flags = 1;
        n = D_8013F60C[-1];
        S32_AT(p, 4) = (s32)D_8013F60C;
        S32_AT(p, 8) = n;
        actor->radius = 0x28;
        actor->width = 0x50;
        actor->height = 0x50;
        actor->heightOffset = 0x28;
        actor->state = 1;
        actor->subState = 0;
        actor->step = 0x3C;
        actor->contactSide = 0;
        break;
    case 1:
        if (g_ScriptedInteractionMode != 0) {
            if (f_TestAndQueueActorForRender(actor) != 0) {
                f_UpdateActorScaledOffsetModelTransforms(actor);
            }
            break;
        }
        if ((S32_AT(actor, 0x60) = S32_AT(p, 4)) == 0) {
            S32_AT(actor, 0x60) = (s32)D_8013F60C;
        }
        if (actor->contactSide != 0) {
            b = actor;
            b->state = 2;
            b->subState = s;
            f_QueueClass2Or9ActorForRender(b);
            break;
        }
        c = actor->step;
        actor->step = c + 0xFF;
        if (c == 0) {
            goto three;
        }
        f_TestActorVisibilityWithXYZOffset(actor, 0, 0, 0);
        if (actor->active == 0) {
        three:
            actor->state = 3;
            break;
        }
        POS_X(actor) += actor->unk4E << 8;
        POS_Y(actor) += actor->unk50 << 8;
        POS_Z(actor) += actor->unk52 << 8;
        f_ResolveActorAreaPlanePosition(actor);
        if (f_ClassifyActorDirectionalTerrainAlongFacing(actor, actor->radius, 0) != 0) {
            actor->state = 2;
            actor->subState = s;
        }
        f_QueueClass2Or9ActorForRender(actor);
        break;
    case 2:
        switch (actor->subState) {
        case 0:
            f_UpdateToradakoShotState2_0(actor);
            break;
        case 1:
            f_UpdateToradakoShotState2_1(actor);
            break;
        case 2:
            f_UpdateToradakoShotState2_2(actor);
            break;
        }
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

extern void f_UpdateToradakoShotActor();
u8 *f_SpawnToradakoShot(Actor *actor, s32 ang, s32 k) {
    u8 *p;
    s32 m, x, y, z;
    s16 c;
    s32 t;
    s16 v;
    s32 q;
    s32 rs_cb = k;
    p = (u8 *)f_AllocateActorRecordByType(2, 2, 0);
    if (p == 0) {
        return 0;
    }
    *(void **)(p + 0x1C) = f_UpdateToradakoShotActor;
    *(u8 **)(p + 0x10) = actor;
    p[2] = 0x21;
    S16_AT(p, 0x54) = 0;
    S16_AT(p, 0x56) = actor->rotY;
    S16_AT(p, 0x2E) = *(u16 *)(actor->parts[1] + 0x2C);
    S16_AT(p, 0x32) = *(u16 *)(actor->parts[1] + 0x30);
    S16_AT(p, 0x36) = *(u16 *)(actor->parts[1] + 0x34);
    t = (ang + 0x80) & 0xF00;
    v = t;
    if (actor->unkBF == 0 && t < 0x800) {
        v = 0;
    }
    q = v;
    S16_AT(p, 0x58) = v;
    S16_AT(p, 0x50) = rsin(q) >> 4;
    c = rcos(q) >> 8;
    S16_AT(p, 0x4E) = (rcos(actor->rotY) * c) >> 8;
    m = -rsin(actor->rotY) * c;
    x = U16_AT(p, 0x50) * rs_cb;
    y = U16_AT(p, 0x4E) * rs_cb;
    z = m >> 8;
    S16_AT(p, 0x52) = z;
    S16_AT(p, 0x50) = x;
    S16_AT(p, 0x4E) = y;
    k = rs_cb;
    S16_AT(p, 0x52) = z * k;
    if (actor->active != 0) {
        f_PlaySoundEffect(0x8D, 0, 0);
    }
    return p;
}

void f_UpdateToradakoShotState2_0(Actor *actor) {
    s32 temp_s0;

    temp_s0 = POS(actor);
    f_SpawnMovingTransientEffectAtFixedPosition(0x606, temp_s0, -0xA, (u8 *)&actor->rotX);
    f_SpawnTransientEffectAtFixedPosition(0x607, temp_s0, -0xA);
}

void f_UpdateToradakoShotState2_1(Actor *actor)
{
    u8 *p = POS(actor);

    POS_X(actor) += actor->unk4E << 8;
    POS_Y(actor) += actor->unk50 << 8;
    POS_Z(actor) += actor->unk52 << 8;
    actor->rotZ += 0x800;
    f_SpawnMovingTransientEffectAtFixedPosition(0x606, p, -0xA, (u8 *)&actor->rotX);
    actor->rotZ -= 0x800;
    f_SpawnTransientEffectAtFixedPosition(0x607, p, -0xA);
}

void f_UpdateToradakoShotState2_2(Actor *actor) {
    M2C_UNK var_a0;

    var_a0 = 0x612;
    if (actor->unk52 >= 0) {
        var_a0 = 0x60F;
    }
    f_SpawnTransientEffectAtFixedPosition(var_a0, POS(actor), -0xA);
}

extern u8 D_800BF9BC;
extern s16 D_8013CF24[];
extern s16 D_8013CEFC[];
/* Selects the scenario-0 response value shared by all three Who's the Liar sisters. It combines the current
 * low two-bit answer index with the sister index, distinguishes the sister selected by the high scenario
 * nibble, and chooses a table entry with bounded random variation. */
s32 f_SelectWhosTheLiarScenario0Response(Actor *a0, s32 k)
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
            i = j | (rand() & 1);
        }
        return D_8013CF24[i];
    }
    i = i * 5;
    r = rand();
    t = i;
    if (t == 0xF) {
        c = r % 4 + 0xF;
    } else {
        c = t + r % 5;
    }
    return D_8013CEFC[c];
}

extern u8 D_800BFA15;
extern s32 rand();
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
/* Selects the scenario-2 response value shared by all three sisters. It decodes four packed two-bit choices
 * from ThreeSistersCutsceneStuff, groups them relative to the requested sister, and returns response value
 * 0x32 through 0x36 according to the resulting distribution and liar selection. */
s32 f_SelectWhosTheLiarScenario2Response(Actor *actor, s32 who)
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

        bits = g_GameState.pad1[0x1A4];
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
            i = (rand() & 1) * 2;
            bits = conv_sc2(oth[i + 1]);
            r = bits;
        } else if (n == 1) {
            if ((rand() & 3) == 0) {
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
/* Coordinates the common Three Sisters conversation. It selects a script from sister subtype 0x23-0x25,
 * advances the shared cutscene byte, and returns each sister actor to its caller-selected phase. */
void f_RunThreeSistersSharedConversation(Actor *actor) {
    s32 s = actor->step;
    switch (s) {
    case 0:
        if (actor->hitAngle == 3) {
            f_BeginScriptedInteractionAudio(1, 1);
            f_LoadActorScript(actor, D_8013CF84);
            actor->scriptStatus = 2;
            actor->subStep = 0;
            actor->step = 1;
        } else if (D_800BFA15 == 1) {
            switch (actor->variant) {
            case 0x23:
                f_LoadActorScript(actor, D_8013CFB4);
                break;
            case 0x24:
                f_LoadActorScript(actor, D_8013CFDC);
                break;
            case 0x25:
                f_LoadActorScript(actor, D_8013D004);
                break;
            }
            actor->scriptStatus = 2;
            actor->subStep = 1;
            actor->step = 1;
        }
        break;
    case 1:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            switch (actor->subStep) {
            case 0:
                D_800BFA15 = s;
                switch (actor->variant) {
                case 0x23:
                    f_LoadActorScript(actor, D_8013CFB4);
                    break;
                case 0x24:
                    f_LoadActorScript(actor, D_8013CFDC);
                    break;
                case 0x25:
                    f_LoadActorScript(actor, D_8013D004);
                    break;
                }
                actor->scriptStatus = 2;
                actor->subStep++;
                break;
            case 1: {
                u8 *g = (u8 *)&g_GameState;
                g[0x1A5]++;
                actor->subStep = 0;
                actor->step = 0;
                actor->subState++;
                break;
            }
            }
        }
        break;
    }
    f_AdvanceActorAnimationAndStoreCompletion(actor);
}

extern u8 g_BadgeOfLiarsUseable;
extern u8 D_800BF9EB;
extern u8 D_800A3D40[];
extern u8 D_800A3E58[];
extern u8 D_8013D034[];
extern u8 D_8013D0AC[];
extern u8 D_8013D0DC[];
extern u8 D_8013D0FC[];
extern u8 D_8013D12C[];
extern u8 *f_SpawnAreaLinkedItemPickupActor();
extern void f_RunActorScriptInterpreter(Actor *);
extern void f_LoadActorScript(Actor *, u8 *);
extern void f_AdvanceActorAnimationAndStoreCompletion(Actor *);
/* Shared Badge of Liars interaction for all three Who's the Liar actors. It enables item use, evaluates the
 * selected sister against Three Sisters progress, drives correct/incorrect scripts, and returns completion or
 * failure to the caller. */
s32 f_RunWhosTheLiarBadgeInteraction(Actor *actor, s32 flags, u8 *m0, u8 *m1)
{
    u8 *p = 0;
    s32 ret = 0;
    u8 who = flags & 0xF;
    u32 hi = flags & 0xF0;
    Actor *v;
    s32 n;
    s32 t;

    /* A>step: 0 start, 1 wait, 2 talk, 3 the badge is shown, 4 watching another sister's answer */
    switch (actor->step) {
    case 0:
        g_BadgeOfLiarsUseable = 1;
        actor->step++;
    case 1:
        /* He talks to her without the badge. */
        if (actor->hitAngle == 3) {
            f_BeginScriptedInteractionAudio(1, 1);
            f_LoadActorScript(actor, D_800A3D40);
            actor->scriptStatus = 2;
            actor->subStep = 0;
            actor->step++;
        } else if ((g_SceneState_s32 & 0xFFFF0000) == 0x87010000) {
            /* He uses the Badge of Liars: only on the one in front. */
            g_GameState.pad1[0x17A] = 0;
            g_GameState.pad1[0x14C] = 0;
            if (actor->hitAngle == 2) {
                g_Tomba_zInt = actor->z;
                f_BeginScriptedInteractionAudio(1, 1);
                v = f_SpawnAreaLinkedItemPickupActor(actor, ((u8 *)&g_SceneState_s32)[3]);
                *(u8 **)((u8 *)&g_SceneState_s32 + 0x3C) = v;
                if (v != 0) {
                    v->behaviour = 0;
                }
                actor->step = 3;
            } else {
                actor->step = 4;
            }
            actor->unk60 = 0;
            actor->subStep = 0;
        }
        break;
    case 2: /* the lines of the talk, then wait again */
        if (actor->scriptStatus == 0xFF) {
            switch (actor->subStep) {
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
                f_LoadActorScript(actor, p);
                actor->scriptStatus = 2;
                actor->subStep++;
            } else {
                actor->step = 1;
            }
        }
        f_RunActorScriptInterpreter(actor);
        break;
    case 3:
        switch (actor->subStep) {
        case 0:
            /* The badge is in place. */
            if (g_ItemUseState == 0) {
                f_LoadActorScript(actor, D_8013D034);
                actor->scriptStatus = 2;
                actor->subStep++;
            }
            break;
        case 1:
            if (actor->scriptStatus == 0xFF) {
                u8 *g = (u8 *)&g_GameState;

                /* Is she the one who lies? */
                if ((g[0x14C] & 0x30) == hi) {
                    g[0x17B] = 1;
                    switch (who) {
                    case 0: /* which sister: her own line */
                        p = D_8013D0AC;
                        break;
                    case 1:
                        p = D_8013D0DC;
                        break;
                    case 2:
                        p = D_8013D0FC;
                        break;
                    }
                    actor->subStep = 2;
                } else {
                    /* the wrong one */
                    p = D_8013D12C;
                    g[0x17B] = 2;
                    actor->subStep = 3;
                }
                f_LoadActorScript(actor, p);
                actor->scriptStatus = 2;
            }
            break;
        case 2: /* right: the next part of the quest */
            if (actor->scriptStatus == 0xFF) {
                f_SetActorAnimationIfChanged(actor, actor->restAnimation, 4);
                actor->subStep = 0;
                actor->step = 0;
                switch (who) {
                case 0:
                    actor->subState = 4;
                    break;
                case 1:
                    actor->subState = 6;
                    break;
                case 2:
                    actor->subState = 9;
                    break;
                }
                ret = 1;
            }
            break;
        case 3: /* wrong: start over */
            if (actor->scriptStatus == 0xFF) {
                ret = -1;
                actor->subStep = 0;
                actor->step = 0;
                actor->subState = 2;
            }
            break;
        }
        f_RunActorScriptInterpreter(actor);
        break;
    case 4:
        /* The other two react to the result. */
        switch (actor->subStep) {
        case 0: {
            u8 *g = (u8 *)&g_GameState;

            if (g[0x17B] != 0) {
                n = g[0x17B];
                switch (n) {
                case 1:
                    do {
                        t = hi >> 4;
                    } while (0);
                    f_SetActorAnimationIfChanged(actor, 0x28, t + 6);
                case 2:
                    actor->subStep = n;
                    break;
                }
            }
            break;
        }
        case 1: /* glad */
            if (D_800BF9EB == 0) {
                f_SetActorAnimationIfChanged(actor, actor->restAnimation, 4);
                actor->subStep = 0;
                actor->step = 0;
                switch (who) {
                case 0:
                    actor->subState = 4;
                    break;
                case 1:
                    actor->subState = 6;
                    break;
                case 2:
                    actor->subState = 9;
                    break;
                }
                ret = 1;
            } else if (U16_AT(actor->sequence, 4) == 1) {
                if (actor->unk60 == 0) {
                    actor->unk60 = 1;
                    f_PlaySoundEffect(5, 7, -0x14);
                }
            } else {
                actor->unk60 = 0;
            }
            break;
        case 2: /* wrong */
            if (D_800BF9EB == 0) {
                ret = -1;
                actor->subStep = 0;
                actor->step = 0;
                actor->subState = 2;
            }
            break;
        }
        break;
    }
    f_AdvanceActorAnimationAndStoreCompletion(actor);
    return ret;
}

extern S16x3 D_8013CF34[];
/* Selects the scenario-1 response value from a three-column table indexed by the low two bits of
 * ThreeSistersProgress and the requested sister index. */
s32 f_SelectWhosTheLiarScenario1Response(Actor *a0, s32 a1)
{
    s16 *row = D_8013CF34[D_800BF9BC & 0xF].v;

    return row[a1];
}

void f_UpdateWashingShedMechanismActor();
s32 f_GetLiarResponseLine(s16 a)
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
    u8 *g = g_FileTable;

    if (f_InitializeMultiPartActorModel(a, 0xF, *(s32 *)(g + 0x50), D_8013B24C) != 0) {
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
/* First of three coordinated Three Sisters scene actors. Runs the Ready Or Not/Mystery branch selected by
 * shared ThreeSistersCutsceneStuff state. */
void f_UpdateThreeSistersCutsceneActorA(u8 *a)
{
    u8 *st;
    u8 *st2;

    switch (a[4]) {
    case 0:
        if (init_171bc(a)) {
            st = (u8 *)&g_GameState;
            st[0x17B] = 0;
            f_InitializeActorScript(a, D_80140F7C_u8Array, D_800A3D18);
            a[0x7B] = 5;
            f_SetActorAnimation(a, 5, 0);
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
        f_TestAndQueueActorForRender(a);
        switch (a[5]) {
        case 0:
            f_RunThreeSistersSharedConversation(a);
            break;
        case 1:
            switch (a[6]) {
            case 0:
                st2 = (u8 *)&g_GameState;
                if (st2[0x1A5] == 4) {
                    st2[0x17B] = 0;
                    f_LoadActorScript(a, D_8013D174);
                    a[7] = 0;
                    a[0x70] = 2;
                    a[6]++;
                }
                break;
            case 1:
                f_RunActorScriptInterpreter(a);
                if (a[0x70] == 0xFF) {
                    a[4] = 3;
                }
                break;
            }
            f_AdvanceActorAnimationAndStoreCompletion(a);
            break;
        }
        if (f_TestAndQueueActorForRender(a) != 0) {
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

/* Initializes the multipart model, collision bounds, actor class, and transform state shared by Who's the
 * Liar sister actor A. Returns true once its resources are ready. */
s32 f_InitializeWhosTheLiarSisterActorA(Actor *actor)
{
    u8 *s = g_FileTable;

    if (f_InitializeMultiPartActorModel(actor, 0xF, *(s32 *)(s + 0x50), D_8013B24C) != 0) {
        return 0;
    }
    actor->renderKind = 0;
    actor->flags = 9;
    S16_AT(actor, 0x80) = 0x55;
    S16_AT(actor, 0x82) = 0xAA;
    S16_AT(actor, 0x84) = 0x80;
    S16_AT(actor, 0x86) = 0x100;
    actor->hitAngle = 0;
    actor->onGround = 0;
    S16_AT(actor, 0x54) = 0;
    S16_AT(actor, 0x56) = 0;
    S16_AT(actor, 0x58) = 0;
    actor->renderKind = (actor->renderKind & 0xC0) | 0x80;
    AS_S32(actor->resource) = *(s32 *)(s + 0x38);
    return 1;
}

extern u8 D_8013B2C4[];
extern u8 g_EventReadyOrNotHereICome;
extern u8 D_8013D254[];
extern u8 D_8013D2B4[];
static inline s32 init_174ac(u8 *a)
{
    u8 *g = g_FileTable;

    if (f_InitializeMultiPartActorModel(a, 0xF, *(s32 *)(g + 0x54), D_8013B2C4) != 0) {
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
/* Second coordinated Three Sisters scene actor, including scripted interaction and shared cutscene-state
 * advancement. */
void f_UpdateThreeSistersCutsceneActorB(u8 *a)
{
    u8 *st;

    switch (a[4]) {
    case 0:
        if (init_174ac(a)) {
            f_InitializeActorScript(a, D_80140F7C_u8Array, D_800A3D18);
            a[0x7B] = 1;
            f_SetActorAnimation(a, 1, 0);
            *(s16 *)(a + 0x56) = 0xA00;
            if (g_EventReadyOrNotHereICome == 0) {
                a[5] = 0;
            } else {
                a[5] = 2;
            }
            a[6] = 0;
            a[4]++;
        }
        break;
    case 1:
        f_TestAndQueueActorForRender(a);
        switch (a[5]) {
        case 0:
            f_RunThreeSistersSharedConversation(a);
            break;
        case 1:
            switch (a[6]) {
            case 0:
                if (D_800BFA15 == 4) {
                    f_LoadActorScript(a, D_8013D254);
                    a[0x70] = 2;
                    a[6]++;
                }
                break;
            case 1:
                f_RunActorScriptInterpreter(a);
                if (a[0x70] == 0xFF) {
                    st = (u8 *)&g_GameState;
                    st[0x1A5]++;
                    a[4] = 3;
                }
                break;
            }
            f_AdvanceActorAnimationAndStoreCompletion(a);
            break;
        case 2:
            switch (a[6]) {
            case 0:
                if (a[0x2B] == 3) {
                    f_BeginScriptedInteractionAudio(1, 1);
                    f_LoadActorScript(a, D_800A3D40);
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
                        f_LoadActorScript(a, D_8013D2B4);
                        a[0x70] = 2;
                        a[7]++;
                        break;
                    case 1:
                        a[6] = 0;
                        break;
                    }
                }
                f_RunActorScriptInterpreter(a);
                break;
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

/* Initializes the multipart model, collision bounds, actor class, and transform state shared by Who's the
 * Liar sister actor B. Returns true once its resources are ready. */
s32 f_InitializeWhosTheLiarSisterActorB(Actor *actor)
{
    u8 *s = g_FileTable;

    if (f_InitializeMultiPartActorModel(actor, 0xF, *(s32 *)(s + 0x54), D_8013B2C4) != 0) {
        return 0;
    }
    actor->renderKind = 0;
    actor->flags = 9;
    S16_AT(actor, 0x80) = 0x55;
    S16_AT(actor, 0x82) = 0xAA;
    S16_AT(actor, 0x84) = 0x80;
    S16_AT(actor, 0x86) = 0xE0;
    actor->hitAngle = 0;
    actor->onGround = 0;
    S16_AT(actor, 0x54) = 0;
    S16_AT(actor, 0x56) = 0;
    S16_AT(actor, 0x58) = 0;
    actor->renderKind = (actor->renderKind & 0xC0) | 0x80;
    AS_S32(actor->resource) = *(s32 *)(s + 0x38);
    return 1;
}

void f_RunThreeSistersConversation(Actor *actor) {
    switch (actor->step) {
    case 0:
        if (actor->hitAngle == 3) {
            f_BeginScriptedInteractionAudio(1, 1);
            f_LoadActorScript(actor, D_800A3D40);
            actor->scriptStatus = 2;
            actor->subStep = 0;
            actor->step++;
        }
        return;
    case 1:
        if (actor->scriptStatus == 0xFF) {
            switch (actor->subStep) {
            case 0:
                actor->dialogue = 0xC;
                f_LoadActorScript(actor, D_8013D2B4);
                actor->scriptStatus = 2;
                actor->subStep++;
                break;
            case 1:
                actor->step = 0;
                break;
            }
        }
        f_RunActorScriptInterpreter(actor);
        break;
    }
}

extern u8 D_8013B33C[];
extern u8 D_8013D2D4[];
extern u8 D_8013D35C[];
static inline s32 init_17984(u8 *a)
{
    u8 *g = g_FileTable;

    if (f_InitializeMultiPartActorModel(a, 0xF, *(s32 *)(g + 0x58), D_8013B33C) != 0) {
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
/* Third coordinated Three Sisters scene actor, including scripted interaction and shared cutscene-state
 * advancement. */
void f_UpdateThreeSistersCutsceneActorC(u8 *a)
{
    u8 *st;

    switch (a[4]) {
    case 0:
        if (init_17984(a)) {
            f_InitializeActorScript(a, D_80140F7C_u8Array, D_800A3D18);
            a[0x7B] = 0;
            f_SetActorAnimation(a, 0, 0);
            *(s16 *)(a + 0x56) = 0x600;
            if (g_EventReadyOrNotHereICome == 0) {
                a[5] = 0;
            } else {
                a[5] = 2;
            }
            a[6] = 0;
            a[4]++;
        }
        break;
    case 1:
        f_TestAndQueueActorForRender(a);
        switch (a[5]) {
        case 0:
            f_RunThreeSistersSharedConversation(a);
            break;
        case 1:
            switch (a[6]) {
            case 0:
                if (D_800BFA15 == 4) {
                    f_LoadActorScript(a, D_8013D2D4);
                    a[0x70] = 2;
                    a[6]++;
                }
                break;
            case 1:
                f_RunActorScriptInterpreter(a);
                if (a[0x70] == 0xFF) {
                    st = (u8 *)&g_GameState;
                    st[0x1A5]++;
                    a[4] = 3;
                }
                break;
            }
            f_AdvanceActorAnimationAndStoreCompletion(a);
            break;
        case 2:
            switch (a[6]) {
            case 0:
                if (a[0x2B] == 3) {
                    f_BeginScriptedInteractionAudio(1, 1);
                    f_LoadActorScript(a, D_800A3D40);
                    a[0x70] = 2;
                    a[7] = 0;
                    a[6]++;
                }
                break;
            case 1:
                f_RunActorScriptInterpreter(a);
                if (a[0x70] == 0xFF) {
                    switch (a[7]) {
                    case 0:
                        a[0x7A] = 0xD;
                        f_LoadActorScript(a, D_8013D35C);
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

/* Initializes the multipart model, collision bounds, actor class, and transform state shared by Who's the
 * Liar sister actor C. Returns true once its resources are ready. */
s32 f_InitializeWhosTheLiarSisterActorC(Actor *actor)
{
    u8 *s = g_FileTable;

    if (f_InitializeMultiPartActorModel(actor, 0xF, *(s32 *)(s + 0x58), D_8013B33C) != 0) {
        return 0;
    }
    actor->renderKind = 0;
    actor->flags = 9;
    S16_AT(actor, 0x80) = 0x55;
    S16_AT(actor, 0x82) = 0xAA;
    S16_AT(actor, 0x84) = 0x80;
    S16_AT(actor, 0x86) = 0xD0;
    actor->hitAngle = 0;
    actor->onGround = 0;
    S16_AT(actor, 0x54) = 0;
    S16_AT(actor, 0x56) = 0;
    S16_AT(actor, 0x58) = 0;
    actor->renderKind = (actor->renderKind & 0xC0) | 0x80;
    AS_S32(actor->resource) = *(s32 *)(s + 0x38);
    return 1;
}

extern u8 g_EventWhosTheLiar;
extern u8 D_8013D37C[];
extern u8 D_8013D39C[];
extern u8 D_8013D424[];
/* Runs the shared puzzle setup from sister A after ThreeSistersCutsceneStuff reaches 4. It randomizes the low
 * answer index and high scenario nibble in ThreeSistersProgress, selects the event-state script, then
 * advances all sisters to their response phase. */
void f_RunWhosTheLiarPuzzleSetupSequence(Actor *actor) {
    u8 *g;

    switch (actor->step) {
    case 0:
        g = (u8 *)&g_GameState;
        if (g[0x1A5] == 4) {
            g[0x14C] = rand() & 3;
            g[0x14C] |= (rand() % 3) << 4;
            g[0x17B] = 0;
            f_LoadActorScript(actor, D_8013D37C);
            actor->subStep = 0;
            actor->scriptStatus = 2;
            actor->step++;
        }
        break;
    case 1:
        if (actor->scriptStatus == 0xFF) {
            switch (actor->subStep) {
            case 0:
                if (g_EventWhosTheLiar == 0) {
                    f_LoadActorScript(actor, D_8013D39C);
                } else {
                    f_LoadActorScript(actor, D_8013D424);
                }
                actor->scriptStatus = 2;
                actor->subStep++;
                break;
            case 1:
                actor->subStep = 0;
                actor->step = 0;
                actor->subState++;
                break;
            }
        }
        f_AdvanceActorAnimationAndStoreCompletion(actor);
        f_RunActorScriptInterpreter(actor);
        break;
    }
}

extern u8 D_8013D454[];
extern u8 D_8013D494[];
/* Runs sister A's response for scenario indices 0 through 2, selects the portrait/expression through the
 * corresponding shared helper, and synchronizes its phase through MysteryProgress values 1, 3, and 0x5A. */
void f_RunWhosTheLiarSisterAResponseSequence(Actor *actor, s32 sc)
{
    switch (actor->step) {
    case 0:
        if (D_800BF9EB == 1) {
            f_LoadActorScript(actor, D_8013D454);
            actor->scriptStatus = 2;
            actor->subStep = 0;
            actor->step++;
        }
        break;
    case 1:
        if (actor->scriptStatus == 0xFF) {
            switch (actor->subStep) {
            case 0:
                switch (sc) {
                case 0:
                    actor->dialogue = f_SelectWhosTheLiarScenario0Response(actor, 0);
                    break;
                case 1:
                    actor->dialogue = f_SelectWhosTheLiarScenario1Response(actor, 0);
                    break;
                case 2:
                    actor->dialogue = f_SelectWhosTheLiarScenario2Response(actor, 0);
                    break;
                }
                f_LoadActorScript(actor, D_8013D494);
                actor->scriptStatus = 2;
                actor->subStep++;
                break;
            case 1:
                D_800BF9EB = 3;
                actor->step++;
                break;
            }
        }
        f_RunActorScriptInterpreter(actor);
        break;
    case 2:
        if (D_800BF9EB == 0x5A) {
            actor->subStep = 0;
            actor->step = 0;
            actor->subState++;
        }
        break;
    }
    f_AdvanceActorAnimationAndStoreCompletion(actor);
}

/* Generates the next packed four-choice pattern for a Who's the Liar puzzle round. It counts the current
 * two-bit symbols, randomizes the ambiguous two-occurrence mappings, remaps all four positions, and stores
 * the new packed pattern in sister A's linked_reward_flags byte. */
void f_GenerateWhosTheLiarRoundChoicePattern(Actor *actor) {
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
            cnt[i] = (rand() & 1) + 1;
        } else {
            cnt[i] = 0xFF;
        }
    }
    actor->contactSide = 0;
    i = 0;
    g = (u8 *)&g_GameState;
    for (; i < 4; i++) {
        k = (g[0x1A5] >> ((3 - i) * 2)) & 3;
        v = cnt[(u8)k];
        j = k;
        if (v == 0xFF) {
            v = k + ((rand() & 1) + 1);
        } else {
            p = &cnt[j];
            (*p)++;
            v += k;
            if (*p >= 3) {
                *p = 1;
            }
        }
        v %= 3;
        actor->contactSide <<= 2;
        actor->contactSide |= v;
    }
}

extern u8 D_8013D4B4[];
extern u8 D_8013D50C[];
/* Coordinates the animated puzzle rounds from sister A. It randomizes and distributes four packed choices,
 * pulses MysteryProgress so the other sisters react, advances ThreeSistersCutsceneStuff, and runs the
 * round-completion scripts. */
void f_RunWhosTheLiarSharedPuzzleRoundSequence(u8 *a)
{
    s32 r;
    u8 i;
    u8 m, n;

    switch (a[6]) {
    case 0:
        f_LoadActorScript(a, D_8013D4B4);
        a[0x70] = 2;
        a[6]++;
        break;
    case 1:
        if (a[0x70] == 0xFF) {
            {
                u8 *g;
                s32 q = rand();
                g = (u8 *)&g_GameState;
                g[0x1A5] = 6;
                g[0x14C] = (q % 3) << 4;
            }
            a[0x5F] = 0;
            S16_AT(a, 0x40) = 0x1E;
            {
                s32 q = rand();
                a[6]++;
                S16_AT(a, 0x42) = q % 3 + 8;
            }
        }
        f_RunActorScriptInterpreter(a);
        break;
    case 2:
        if (--S16_AT(a, 0x40) <= 0) {
            a[0xBF] = 0;
            f_GenerateWhosTheLiarRoundChoicePattern(a);
            m = D_800BFA15;
            n = a[0x5F];
            for (i = 0; i < 4; i++) {
                f_SpawnWhosTheLiarRoundMarkerActor(a, 1 << i, m & 3, n & 3);
                m >>= 2;
                n >>= 2;
            }
            f_SetActorAnimationIfChanged(a, 0x2A, 4);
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
                f_SetActorAnimationIfChanged(a, 0x2B, 4);
                D_800BF9EB = 2;
            }
        } else {
            if (--S16_AT(a, 0x42) == 0) {
                a[6]++;
            } else {
                D_800BF9EB = 3;
                a[6] = 2;
                S16_AT(a, 0x40) = U16_AT(a, 0x42) * 2 + 8;
            }
            D_800BFA15 = a[0x5F];
        }
        break;
    case 5:
        if (a[0x79] == 1) {
            D_800BF9EB = 0x5A;
            f_LoadActorScript(a, D_8013CFB4);
            a[0x70] = 2;
            a[7] = 0;
            a[6]++;
        }
        break;
    case 6:
        if (a[0x70] == 0xFF) {
            switch (a[7]) {
            case 0:
                f_LoadActorScript(a, D_8013D50C);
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
        f_RunActorScriptInterpreter(a);
        break;
    }
    f_AdvanceActorAnimationAndStoreCompletion(a);
}

typedef struct {
    u8 b[5];
} SisTbl5;
extern u8 D_801003B8[];
extern u8 D_801098A4[];
extern u8 D_801098B0[];
extern u8 D_8013D52C[];
extern u8 D_8013D564[];
extern SisTbl5 D_8010989C_SisTbl5;
extern s32 f_TestAndQueueActorForRender();
extern s32 f_RunWhosTheLiarBadgeInteraction(Actor *, s32, u8 *, u8 *);
static inline void SisA_Advance(void)
{
    u8 *g = (u8 *)&g_GameState;
    s32 n = (g[0x14C] + 1) & 3;

    g[0x14C] = ((rand() % 3) << 4) | n;
}
/* First Who's the Liar sister actor. Initializes the Badge of Liars interaction branch and coordinates
 * MysteryProgress and ThreeSistersCutsceneStuff. */
void f_UpdateWhosTheLiarSisterActorA(Actor *actor)
{
    u8 *g;
    s32 r;
    u8 k;

    switch (actor->state) {
    case 0:
        if (f_InitializeWhosTheLiarSisterActorA(actor) == 0) {
            break;
        }
        g = (u8 *)&g_GameState;
        g[0x17B] = 0;
        g[0x14D] = 0;
        f_InitializeActorScript(actor, D_80140F7C_u8Array, D_800A3D18);
        actor->restAnimation = 5;
        f_SetActorAnimation(actor, 5, 0);
        /* The quest is not finished: next to the others; if it is, on her own place. */
        if (g[0xBA] != 0xFF) {
            actor->rotY = 0;
            actor->subState = 0;
        } else {
            actor->x = 0x3C8C;
            actor->y = -0x1FB4;
            actor->z = 0x2D0A;
            actor->rotY = 0;
            actor->subState = 10;
        }
        actor->state++;
        break;
    case 1:
        {
            u8 *buf = D_801003B8;
            u8 *g2 = (u8 *)&g_GameState;

            sprintf(buf, D_801098A4, g2[0x14C]);
            sprintf(buf, D_801098B0, g2[0x1A5]);
        }
        f_TestAndQueueActorForRender(actor);
        switch (actor->subState) {
        case 0: /* the talk of the three */
            f_RunThreeSistersSharedConversation(actor);
            break;
        case 1: /* She sets the puzzle. */
            f_RunWhosTheLiarPuzzleSetupSequence(actor);
            break;
        case 2: /* Three rounds: her answer, then Tomba can use the badge on her. */
            f_RunWhosTheLiarSisterAResponseSequence(actor, 0);
            break;
        case 3:
            r = f_RunWhosTheLiarBadgeInteraction(actor, 0, D_8013D454, D_8013D494);
            if (r != 0) {
                /* wrong: again; right: choose at random the next liar */
                if (r == -1) {
                    SisA_Advance();
                } else {
                    u8 tbl[5];

                    do {
                        *(SisTbl5 *)tbl = D_8010989C_SisTbl5;
                    } while (0);
                    k = rand() % 5;
                    D_800BF9BC = tbl[k] | k;
                }
            }
            break;
        case 4:
            f_RunWhosTheLiarSisterAResponseSequence(actor, 1);
            break;
        case 5:
            if (f_RunWhosTheLiarBadgeInteraction(actor, 1, D_8013D454, D_8013D494) == -1) {
                SisA_Advance();
            }
            break;
        case 6: /* the round of all three */
            f_RunWhosTheLiarSharedPuzzleRoundSequence(actor);
            break;
        case 7:
            f_RunWhosTheLiarSisterAResponseSequence(actor, 2);
            break;
        case 8:
            if (f_RunWhosTheLiarBadgeInteraction(actor, 2, D_8013D454, D_8013D494) == -1) {
                SisA_Advance();
            }
            break;
        case 9: /* what she says at the end */
            switch (actor->step) {
            case 0:
                f_LoadActorScript(actor, D_8013D52C);
                actor->scriptStatus = 2;
                actor->step++;
                break;
            case 1:
                if (actor->scriptStatus == 0xFF) {
                    actor->subStep = 0;
                    actor->step = 0;
                    actor->subState = 10;
                }
                f_RunActorScriptInterpreter(actor);
                break;
            }
            f_AdvanceActorAnimationAndStoreCompletion(actor);
            break;
        case 10: /* after the quest: one line */
            switch (actor->step) {
            case 0:
                if (f_TestAndQueueActorForRender(actor) == 0) {
                    goto tail;
                }
                if (actor->hitAngle == 3) {
                    f_BeginScriptedInteractionAudio(1, 1);
                    actor->dialogue = 0x40;
                    f_LoadActorScript(actor, D_8013D564);
                    actor->scriptStatus = 2;
                    actor->step++;
                }
                break;
            case 1:
                actor->active = 1;
                f_QueueClass2Or9ActorForRender(actor);
                if (actor->scriptStatus == 0xFF) {
                    actor->step = 0;
                }
                break;
            }
            f_RunActorScriptInterpreter(actor);
            f_AdvanceActorAnimationAndStoreCompletion(actor);
            break;
        }
    tail:
        if (actor->active != 0) {
            f_UpdateActorScaledOffsetModelTransforms(actor);
        }
        actor->hitAngle = 0;
        break;
    case 2:
        break;
    case 3: /* The badge can't be used any more. */
        g_BadgeOfLiarsUseable = 0;
        f_DestroyActor(actor);
        break;
    }
}

typedef struct { u8 b[5]; } Liar5;
extern Liar5 D_8010989C;
void f_PickLiarScenario(u8 *a, s32 r)
{
    u8 *st;
    s32 k;
    Liar5 t;
    u8 w;

    if (r == -1) {
        st = (u8 *)&g_GameState;
        k = (st[0x14C] + 1) & 3;
        st[0x14C] = ((rand() % 3) << 4) | k;
        return;
    }
    t = D_8010989C;
    w = rand() % 5;
    D_800BF9BC = t.b[w] | w;
}

extern u8 D_8013D634[];
extern u8 D_8013D674[];
/* Runs sister B's response for scenario indices 0 through 2, selects its portrait/expression through the
 * shared helpers, and waits for the shared 0x5A completion state before advancing. */
void f_RunWhosTheLiarSisterBResponseSequence(Actor *actor, s32 sc)
{
    switch (actor->step) {
    case 0:
        f_LoadActorScript(actor, D_8013D634);
        actor->scriptStatus = 2;
        actor->subStep = 0;
        actor->step++;
        break;
    case 1:
        if (actor->scriptStatus == 0xFF) {
            switch (actor->subStep) {
            case 0:
                switch (sc) {
                case 0:
                    actor->dialogue = f_SelectWhosTheLiarScenario0Response(actor, 1);
                    break;
                case 1:
                    actor->dialogue = f_SelectWhosTheLiarScenario1Response(actor, 1);
                    break;
                case 2:
                    actor->dialogue = f_SelectWhosTheLiarScenario2Response(actor, 1);
                    break;
                }
                f_LoadActorScript(actor, D_8013D674);
                actor->scriptStatus = 2;
                actor->subStep++;
                break;
            case 1:
                D_800BF9EB = 1;
                actor->step++;
                break;
            }
        }
        f_RunActorScriptInterpreter(actor);
        break;
    case 2:
        if (D_800BF9EB == 0x5A) {
            actor->subStep = 0;
            actor->step = 0;
            actor->subState++;
        }
        break;
    }
    f_AdvanceActorAnimationAndStoreCompletion(actor);
}

extern u8 D_8013D694[];
extern u8 D_8013D6B4[];
/* Synchronizes sister B's puzzle-round animations and scripts with MysteryProgress states 1, 2, 3, and 0x5A,
 * then advances her actor phase after the shared round ends. */
void f_RunWhosTheLiarSisterBReactionSequence(Actor *actor)
{
    switch (actor->step) {
    case 0:
        f_LoadActorScript(actor, D_8013D694);
        actor->scriptStatus = 2;
        actor->step++;
        break;
    case 1:
        if (actor->scriptStatus == 0xFF) {
            actor->step++;
        }
        f_RunActorScriptInterpreter(actor);
        break;
    case 2:
        if (D_800BF9EB == 1) {
            f_SetActorAnimationIfChanged(actor, 0x2A, 4);
            actor->step++;
        }
        break;
    case 3:
        if (D_800BF9EB == 2) {
            f_SetActorAnimationIfChanged(actor, 0x2B, 4);
            actor->step++;
        }
        break;
    case 4:
        if (D_800BF9EB == 0x5A) {
            actor->step++;
        } else if (D_800BF9EB == 3) {
            f_SetActorAnimationIfChanged(actor, actor->restAnimation, 4);
            actor->step = 2;
        }
        break;
    case 5:
        if (actor->animationDone == 1) {
            f_SetActorAnimationIfChanged(actor, actor->restAnimation, 4);
            f_LoadActorScript(actor, D_8013D6B4);
            actor->scriptStatus = 2;
            actor->step++;
        }
        break;
    case 6:
        if (actor->scriptStatus == 0xFF) {
            actor->subStep = 0;
            actor->step = 0;
            actor->subState++;
        }
        f_RunActorScriptInterpreter(actor);
        break;
    }
    f_AdvanceActorAnimationAndStoreCompletion(actor);
}

extern u8 D_8013D58C[];
extern u8 D_8013D5DC[];
extern u8 D_8013D6C4[];
extern u8 D_8013D704[];
/* Second Who's the Liar sister actor, with event-dependent placement, scripts, animation, and coordinated
 * cutscene progress. */
void f_UpdateWhosTheLiarSisterActorB(Actor *actor)
{
    u8 *st;

    switch (actor->state) {
    case 0:
        if (f_InitializeWhosTheLiarSisterActorB(actor) == 0) {
            break;
        }
        f_InitializeActorScript(actor, D_80140F7C_u8Array, D_800A3D18);
        actor->restAnimation = 1;
        f_SetActorAnimation(actor, 1, 0);
        /* The quest is not finished: next to the others; if it is, on her own place. */
        if (g_EventWhosTheLiar != 0xFF) {
            actor->rotY = 0xA00;
            actor->subState = 0;
        } else {
            actor->x = 0x3C8C;
            actor->y = -0x1F8C;
            actor->z = 0x2BDE;
            actor->rotY = 0;
            actor->subState = 10;
        }
        actor->state++;
        break;
    case 1:
        f_TestAndQueueActorForRender(actor);
        switch (actor->subState) {
        case 0: /* the talk of the three */
            f_RunThreeSistersSharedConversation(actor);
            break;
        case 1: /* her part of the story */
            switch (actor->step) {
            case 0:
                st = (u8 *)&g_GameState;
                if (st[0x1A5] == 4) {
                    st[0x17B] = 0;
                    if (st[0xBA] == 0) {
                        f_LoadActorScript(actor, D_8013D58C);
                    } else {
                        f_LoadActorScript(actor, D_8013D5DC);
                    }
                    actor->subStep = 0;
                    actor->scriptStatus = 2;
                    actor->step++;
                }
                break;
            case 1:
                if (actor->scriptStatus == 0xFF) {
                    actor->step = 0;
                    actor->subState++;
                }
                f_AdvanceActorAnimationAndStoreCompletion(actor);
                f_RunActorScriptInterpreter(actor);
                break;
            }
            break;
        case 2: /* Three rounds: her answer, then Tomba can use the badge on her. */
            f_RunWhosTheLiarSisterBResponseSequence(actor, 0);
            break;
        case 3:
            f_RunWhosTheLiarBadgeInteraction(actor, 0x10, D_8013D634, D_8013D674);
            break;
        case 4:
            f_RunWhosTheLiarSisterBResponseSequence(actor, 1);
            break;
        case 5:
            f_RunWhosTheLiarBadgeInteraction(actor, 0x11, D_8013D634, D_8013D674);
            break;
        case 6: /* what she does when the liar is found */
            f_RunWhosTheLiarSisterBReactionSequence(actor);
            break;
        case 7:
            f_RunWhosTheLiarSisterBResponseSequence(actor, 2);
            break;
        case 8:
            f_RunWhosTheLiarBadgeInteraction(actor, 0x12, D_8013D634, D_8013D674);
            break;
        case 9: /* what she says at the end */
            switch (actor->step) {
            case 0:
                f_LoadActorScript(actor, D_8013D6C4);
                actor->scriptStatus = 2;
                actor->step++;
                break;
            case 1:
                if (actor->scriptStatus == 0xFF) {
                    actor->subStep = 0;
                    actor->step = 0;
                    actor->subState = 10;
                }
                f_RunActorScriptInterpreter(actor);
                break;
            }
            f_AdvanceActorAnimationAndStoreCompletion(actor);
            break;
        case 10: /* after the quest: one line */
            switch (actor->step) {
            case 0:
                if (f_TestAndQueueActorForRender(actor) == 0) {
                    goto tail;
                }
                if (actor->hitAngle == 3) {
                    f_BeginScriptedInteractionAudio(1, 1);
                    actor->dialogue = 0x41;
                    f_LoadActorScript(actor, D_8013D704);
                    actor->scriptStatus = 2;
                    actor->step++;
                }
                break;
            case 1:
                actor->active = 1;
                f_QueueClass2Or9ActorForRender(actor);
                if (actor->scriptStatus == 0xFF) {
                    actor->step = 0;
                }
                break;
            }
            f_RunActorScriptInterpreter(actor);
            f_AdvanceActorAnimationAndStoreCompletion(actor);
            break;
        }
    tail:
        if (actor->active != 0) {
            f_UpdateActorScaledOffsetModelTransforms(actor);
        }
        actor->hitAngle = 0;
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

extern u8 D_8013D78C[];
extern u8 D_8013D7CC[];
extern u8 D_800A3E38[];
/* Runs sister C's response for scenario indices 0 through 2 after MysteryProgress reaches 3, selects its
 * portrait/expression, and publishes the shared 0x5A completion state after its scripts finish. */
void f_RunWhosTheLiarSisterCResponseSequence(Actor *actor, s32 sc)
{
    switch (actor->step) {
    case 0:
        if (D_800BF9EB == 3) {
            f_LoadActorScript(actor, D_8013D78C);
            actor->scriptStatus = 2;
            actor->subStep = 0;
            actor->step++;
        }
        break;
    case 1:
        if (actor->scriptStatus == 0xFF) {
            switch (actor->subStep) {
            case 0:
                switch (sc) {
                case 0:
                    actor->dialogue = f_SelectWhosTheLiarScenario0Response(actor, 2);
                    break;
                case 1:
                    actor->dialogue = f_SelectWhosTheLiarScenario1Response(actor, 2);
                    break;
                case 2:
                    actor->dialogue = f_SelectWhosTheLiarScenario2Response(actor, 2);
                    break;
                }
                f_LoadActorScript(actor, D_8013D7CC);
                actor->scriptStatus = 2;
                actor->subStep++;
                break;
            case 1:
                f_LoadActorScript(actor, D_800A3E38);
                actor->scriptStatus = 2;
                actor->subStep++;
                break;
            case 2:
                D_800BF9EB = 0x5A;
                actor->subStep = 0;
                actor->step = 0;
                actor->subState++;
                break;
            }
        }
        f_RunActorScriptInterpreter(actor);
        break;
    }
    f_AdvanceActorAnimationAndStoreCompletion(actor);
}

extern u8 D_8013D7EC[];
extern u8 D_8013D80C[];
/* Synchronizes sister C's puzzle-round animations and scripts with MysteryProgress states 1, 2, 3, and 0x5A,
 * then advances her actor phase after the shared round ends. */
void f_RunWhosTheLiarSisterCReactionSequence(Actor *actor)
{
    switch (actor->step) {
    case 0:
        f_LoadActorScript(actor, D_8013D7EC);
        actor->scriptStatus = 2;
        actor->step++;
        break;
    case 1:
        if (actor->scriptStatus == 0xFF) {
            actor->step++;
        }
        f_RunActorScriptInterpreter(actor);
        break;
    case 2:
        if (D_800BF9EB == 1) {
            f_SetActorAnimationIfChanged(actor, 0x2A, 4);
            actor->step++;
        }
        break;
    case 3:
        if (D_800BF9EB == 2) {
            f_SetActorAnimationIfChanged(actor, 0x2B, 4);
            actor->step++;
        }
        break;
    case 4:
        if (D_800BF9EB == 0x5A) {
            f_SetActorAnimationIfChanged(actor, actor->restAnimation, 4);
            f_LoadActorScript(actor, D_8013D80C);
            actor->scriptStatus = 2;
            actor->step++;
        } else if (D_800BF9EB == 3) {
            f_SetActorAnimationIfChanged(actor, actor->restAnimation, 4);
            actor->step = 2;
        }
        break;
    case 5:
        if (actor->scriptStatus == 0xFF) {
            actor->subStep = 0;
            actor->step = 0;
            actor->subState++;
        }
        f_RunActorScriptInterpreter(actor);
        break;
    }
    f_AdvanceActorAnimationAndStoreCompletion(actor);
}

extern u8 D_8013D72C[];
extern u8 D_8013D75C[];
extern u8 D_8013D81C[];
extern u8 D_8013D84C[];
extern u8 g_HalfSpellOfStrengthItem;
extern u8 D_8013D884[];
/* Third Who's the Liar sister actor, including the Half Spell of Strength branch and coordinated cutscene
 * progress. */
void f_UpdateWhosTheLiarSisterActorC(Actor *actor)
{
    u8 *st;

    switch (actor->state) {
    case 0:
        if (f_InitializeWhosTheLiarSisterActorC(actor) == 0) {
            break;
        }
        f_InitializeActorScript(actor, D_80140F7C_u8Array, D_800A3D18);
        actor->restAnimation = 0;
        f_SetActorAnimation(actor, 0, 0);
        /* The quest is not finished: next to the others; if it is, on her own place. */
        if (g_EventWhosTheLiar != 0xFF) {
            actor->rotY = 0x600;
            actor->subState = 0;
        } else {
            actor->x = 0x3C8C;
            actor->y = -0x1F8C;
            actor->z = 0x2E36;
            actor->rotY = 0;
            actor->subState = 10;
        }
        actor->state++;
        break;
    case 1:
        f_TestAndQueueActorForRender(actor);
        switch (actor->subState) {
        case 0: /* the talk of the three */
            f_RunThreeSistersSharedConversation(actor);
            break;
        case 1: /* her part of the story */
            switch (actor->step) {
            case 0:
                st = (u8 *)&g_GameState;
                if (st[0x1A5] == 4) {
                    st[0x17B] = 0;
                    if (st[0xBA] == 0) {
                        f_LoadActorScript(actor, D_8013D72C);
                    } else {
                        f_LoadActorScript(actor, D_8013D75C);
                    }
                    actor->subStep = 0;
                    actor->scriptStatus = 2;
                    actor->step++;
                }
                break;
            case 1:
                if (actor->scriptStatus == 0xFF) {
                    actor->step = 0;
                    actor->subState++;
                }
                f_AdvanceActorAnimationAndStoreCompletion(actor);
                f_RunActorScriptInterpreter(actor);
                break;
            }
            break;
        case 2: /* Three rounds: her answer, then Tomba can use the badge on her. */
            f_RunWhosTheLiarSisterCResponseSequence(actor, 0);
            break;
        case 3:
            f_RunWhosTheLiarBadgeInteraction(actor, 0x20, D_8013D78C, D_8013D7CC);
            break;
        case 4:
            f_RunWhosTheLiarSisterCResponseSequence(actor, 1);
            break;
        case 5:
            f_RunWhosTheLiarBadgeInteraction(actor, 0x21, D_8013D78C, D_8013D7CC);
            break;
        case 6: /* what she does when the liar is found */
            f_RunWhosTheLiarSisterCReactionSequence(actor);
            break;
        case 7:
            f_RunWhosTheLiarSisterCResponseSequence(actor, 2);
            break;
        case 8:
            f_RunWhosTheLiarBadgeInteraction(actor, 0x22, D_8013D78C, D_8013D7CC);
            break;
        case 9: /* the reward: the half of the spell */
            switch (actor->step) {
            case 0:
                f_LoadActorScript(actor, D_8013D81C);
                actor->scriptStatus = 2;
                actor->subStep = 0;
                actor->step++;
                break;
            case 1:
                if (actor->scriptStatus == 0xFF) {
                    switch (actor->subStep) {
                    case 0: /* whether he has the other half already */
                        if (g_HalfSpellOfStrengthItem == 0) {
                            actor->dialogue = 0x46;
                        } else {
                            actor->dialogue = 0x47;
                        }
                        f_LoadActorScript(actor, D_8013D84C);
                        actor->scriptStatus = 2;
                        actor->subStep++;
                        break;
                    case 1:
                        D_800BF9EB = 0;
                        actor->subStep = 0;
                        actor->step = 0;
                        actor->subState = 10;
                        break;
                    }
                }
                f_RunActorScriptInterpreter(actor);
                break;
            }
            f_AdvanceActorAnimationAndStoreCompletion(actor);
            break;
        case 10: /* after the quest: one line */
            switch (actor->step) {
            case 0:
                if (f_TestAndQueueActorForRender(actor) == 0) {
                    goto tail;
                }
                if (actor->hitAngle == 3) {
                    f_BeginScriptedInteractionAudio(1, 1);
                    actor->dialogue = 0x42;
                    f_LoadActorScript(actor, D_8013D884);
                    actor->scriptStatus = 2;
                    actor->step++;
                }
                break;
            case 1:
                actor->active = 1;
                f_QueueClass2Or9ActorForRender(actor);
                if (actor->scriptStatus == 0xFF) {
                    actor->step = 0;
                }
                break;
            }
            f_RunActorScriptInterpreter(actor);
            f_AdvanceActorAnimationAndStoreCompletion(actor);
            break;
        }
    tail:
        if (actor->active != 0) {
            f_UpdateActorScaledOffsetModelTransforms(actor);
        }
        actor->hitAngle = 0;
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(actor);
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
extern u8 *g_CurrentScriptActor_s8Array;
/* Runs the mode-0 Static Explosion actor's late scripted phases. It sequences scripts and auxiliary actors,
 * clears or sets bits in Area0SpawnedIndexedPickupMask, starts Tomba/actor animations, writes
 * KujaraSummitPhamProgress = 0x15 when the 0x3C-frame countdown starts, and drives vibration and positional
 * effects. */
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

    /* a[6]: the steps */
    switch (a[6]) {
    case 0: /* he asks for what is needed */
        f_LoadActorScript(a, D_8013DB64);
        a[0x70] = 2;
        a[6]++;
        break;
    case 1: /* wait for Tomba to bring it (bit 4 of the mask, answered in bit 7) */
        if (a[0x70] == 0xFF) {
            g = g_SceneState;
            *(s32 *)(g + 0x48) |= 0x10;
            a[6]++;
        }
        break;
    case 2:
        g2 = g_SceneState;
        v = *(s32 *)(g2 + 0x48);
        /* brought: another one, or the last talk when there are three */
        if (v & 0x80) {
            w = v & ~0xF0;
            *(s32 *)(g2 + 0x48) = w;
            if (v & 0xF) {
                *(s32 *)(g2 + 0x48) = w | 0x10;
            } else if ((D_800BF9C4 >> 4) == 3) {
                f_LoadActorScript(a, D_8013DC40);
                a[0x70] = 2;
                a[6]++;
            } else {
                f_LoadActorScript(a, D_8013DFA8);
                a[0x70] = 2;
                a[6] = 2;
                a[5] = 1;
            }
        }
        break;
    case 3:
        break;
    case 4: /* the start */
        k = a[0x70];
        if (k == 0xFF) {
            *(s16 *)(a + 0x40) = 0;
            f_SpawnSignalWaitActor(a + 0x60);
            *(s16 *)(a + 0x60) = k;
            a[6]++;
        }
        break;
    case 5: /* an effect grows */
        if (++*(s16 *)(a + 0x40) >= 4) {
            *(s16 *)(a + 0x60) = -1;
            f_LoadActorScript(a, D_8013DE00);
            a[0x70] = 2;
            a[6]++;
        }
        break;
    case 6: /* the countdown */
        k2 = a[0x70];
        if (k2 == 0xFF) {
            *(s16 *)(a + 0x60) = k2;
            *(s16 *)(a + 0x40) = 0x3C;
            a[6]++;
        }
        break;
    case 7:
        /* One second: Tomba and the others take their poses and the pham goes to its last step. */
        if (*(s16 *)(a + 0x40) != 0) {
            if (*(s16 *)(a + 0x40) == 0x3C) {
                f_StartTombaScriptedAnimation(g_Tomba, 0xE2, 0);
                f_SetActorAnimationIfChanged(g_CurrentScriptActor_s8Array, 0xE, 0);
                f_SetActorAnimationIfChanged(a, 0x22, 0);
                D_800BF9C6 = 0x15;
            }
            *(s16 *)(a + 0x40) -= 1;
        } else {
            /* Smoke comes out of the pham. */
            if (!(g_FrameCounter_u16 & 0xF)) {
                f_SpawnKujaraSummitMechanismActorType6(a, (rand() & 1) + 1);
            }
            /* down to the end: the last script */
            if ((*(s16 *)(a + 0x60) -= 4) < 0xC9) {
                *(s16 *)(a + 0x60) = -2;
                f_LoadActorScript(a, D_8013DE28);
                a[0x70] = 2;
                a[7] = 0;
                a[6]++;
            }
        }
        break;
    case 8: /* what is left */
        if (a[0x70] == 0xFF) {
            switch (a[7]) {
            case 0:
                *(u8 **)(a + 0x14) = f_SpawnKujaraSummitMechanismActorType6(a, 0);
                a[7]++;
                break;
            case 1:
                e = *(u8 **)(a + 0x14);
                /* The effect is over. */
                if (e == NULL || e[5] != 0) {
                    *(u8 **)(a + 0x14) = NULL;
                    f_LoadActorScript(a, D_8013DEA0);
                    a[0x70] = 2;
                    a[7]++;
                }
                break;
            case 2:
                a[5] = 5;
                break;
            }
        } else if (D_800BF9C6 == 0x15) {
            /* smoke and sparks at random */
            if (!(g_FrameCounter_u16 & 0xF)) {
                f_SpawnKujaraSummitMechanismActorType6(a, 2);
            }
            if (*(s16 *)(a + 0x40) != 0) {
                *(s16 *)(a + 0x40) -= 1;
            } else {
                *(s16 *)(a + 0x40) = (rand() & 7) + 0x10;
                f_SpawnKujaraSummitMechanismActorType6(a, 1);
            }
        }
        break;
    }
    /* a+0x42 counts the explosion: vibration, shaking of the camera, and the pieces */
    if (a[6] >= 4) {
        u16 t;

        q = g_CameraState_u8Array;
        t = *(u16 *)(a + 0x42);
        if (t >= 0x37A && t < 0x44D) {
            if ((s16)t < 0x3B7) {
                f_StartControllerVibration(0, 1, 0x81, 3);
            } else if ((s16)t < 0x3E9) {
                f_StartControllerVibration(0, 0, 0xF0, 4);
            } else {
                f_StartControllerVibration(0, 0, 0xA0, 6);
            }
        }
        /* the camera shakes round its place, more at the end */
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
                *(s16 *)(q + 0x3A) += h - (m & rand());
                *(s16 *)(q + 0x3E) += h - (m & rand());
                *(s16 *)(q + 0x42) += h - (m & rand());
            }
        }
        /* two bursts */
        if (*(s16 *)(a + 0x42) == 0x366 || *(s16 *)(a + 0x42) == 0x36B) {
            f_StartControllerVibration(0, 1, 0x80, 5);
            for (i = 0; i < 3; i++) {
                f_SpawnExplosionEffect(0, 0x608);
            }
        }
        if (*(s16 *)(a + 0x42) < 0xBB8) {
            *(s16 *)(a + 0x42) += 1;
        }
    }
}

extern s32 g_Area0SpawnedIndexedPickupMask;
extern u8 D_8013D90C[];
extern u8 D_8013D8C4[];
extern u8 D_8013D8AC[];
/* Updates placement mode 0 of the Static Explosion quest actor. It starts the initial script outside
 * letterbox mode, selects follow-up scripts from Static Explosion event state and low mask bits, then enters
 * phase 10 and delegates the late cinematic to 801198B8. */
void f_UpdateStaticExplosionActorMode0(Actor *actor) {
    switch (actor->subState) {
    case 0:
        f_TestAndQueueActorForRender(actor);
        if (g_ScriptedInteractionMode != 0) break;
        f_BeginScriptedInteractionAudio(1, 1);
        f_LoadActorScript(actor, D_8013D90C);
        actor->scriptStatus = 2;
        actor->step = 0;
        actor->subState++;
        break;
    case 1:
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        if (actor->scriptStatus != 0xFF) break;
        switch (actor->step) {
        case 0:
            if (g_Area0SpawnedIndexedPickupMask & 0xF) {
                actor->step = 0;
                actor->subState = 10;
            } else {
                f_LoadActorScript(actor, D_8013DFA8);
                actor->step = 2;
                actor->scriptStatus = 2;
            }
            break;
        case 1:
            if (g_EventStaticExplosion == 0xFF) {
                actor->dialogue = 0x18;
            } else {
                actor->dialogue = 0x10;
            }
            f_LoadActorScript(actor, D_8013D8C4);
            actor->step = 2;
            actor->scriptStatus = 2;
            break;
        case 2:
            actor->subState = 5;
            break;
        }
        break;
    case 5:
        if (f_TestAndQueueActorForRender(actor) == 0) return;
        if (actor->hitAngle != 3) break;
        f_BeginScriptedInteractionAudio(1, 1);
        f_LoadActorScript(actor, D_8013D8AC);
        actor->scriptStatus = 2;
        actor->step = 1;
        actor->subState = 1;
        break;
    case 9:
        if (g_ScriptedInteractionMode != 0) break;
        f_BeginScriptedInteractionAudio(1, 1);
        actor->subState++;
        break;
    case 10:
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        f_RunStaticExplosionMode0Cinematic(actor);
        break;
    }
    f_RunActorScriptInterpreter(actor);
    f_AdvanceActorAnimationAndStoreCompletion(actor);
}

extern u8 g_EventEscapedKujara;
extern u8 D_800BFA4D;
extern u8 D_8013DFB8[];
extern u8 D_8013E000[];
extern u8 D_8013E028[];
extern u8 D_8013E038[];
extern u8 D_8013E0B0[];
extern u8 D_8013E130[];
extern u8 D_8013E1B0[];
/* Updates placement mode 2 of the Static Explosion quest actor, selected after area purification. It handles
 * contact dialogue and selects scripts from Escaped Kujara, returned/sheared Kujara state, and low
 * indexed-mask bits; one branch clears MysteryProgress and sets mask bit 0x10. */
void f_UpdateStaticExplosionActorMode2(Actor *actor) {
    s32 s = actor->subState;
    switch (s) {
    case 0:
        if (f_TestAndQueueActorForRender(actor) == 0) return;
        if (actor->hitAngle != 3) break;
        f_BeginScriptedInteractionAudio(1, 3);
        {
        u8 *g = (u8 *)g_SceneState_s8Array;
        if (S32_AT(g, 0x48) & 7) {
            S32_AT(g, 0x48) &= 0x7FFFFFFF;
            f_LoadActorScript(actor, D_8013DFB8);
            actor->step = 2;
        } else {
            f_LoadActorScript(actor, D_8013E000);
            actor->step = 0;
        }
        }
        actor->scriptStatus = 2;
        actor->subState++;
        break;
    case 1:
        actor->active = s;
        f_QueueClass2Or9ActorForRender(actor);
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus != 0xFF) break;
        switch (actor->step) {
        case 0:
            if (g_EventEscapedKujara == 0xFF) {
                actor->dialogue = 0x11;
                f_LoadActorScript(actor, D_8013E028);
                actor->step = s;
            } else {
                if (g_EventEscapedKujara == 0) {
                    f_LoadActorScript(actor, D_8013E038);
                } else {
                    actor->dialogue = 6;
                    f_LoadActorScript(actor, D_8013E028);
                }
                actor->step = 1;
            }
            actor->scriptStatus = 2;
            break;
        case 1:
            actor->subState = 0;
            break;
        case 2:
            {
            u8 *g = (u8 *)g_SceneState_s8Array;
            if (S32_AT(g, 0x48) & 7) {
                S32_AT(g, 0x48) |= 0x10;
                D_800BF9EB = 0;
                f_LoadActorScript(actor, D_8013E0B0);
            } else {
                if ((D_800BFA4D & 7) == 7) {
                    f_LoadActorScript(actor, D_8013E130);
                } else {
                    f_LoadActorScript(actor, D_8013E1B0);
                }
                actor->step = 1;
            }
            actor->scriptStatus = 2;
            }
            break;
        }
        break;
    }
    f_AdvanceActorAnimationAndStoreCompletion(actor);
}

extern u8 D_8013B3B4[];
extern u8 D_8013B7A4[];
/* Multipart quest actor whose two placement modes are selected by Static Explosion state; dispatches scripted
 * interaction and persistent indexed-pickup behavior. */
void f_UpdateStaticExplosionQuestActor(Actor *actor)
{
    u8 *g;
    u8 *st;
    u8 *tbl;

    switch (actor->state) {
    case 0:
        st = (u8 *)&g_GameState;
        /* before or after purifying the area */
        if (!((*(u16 *)(st + 0x5E6) >> st[0]) & 1)) {
            tbl = D_8013B3B4;
        } else {
            tbl = D_8013B7A4;
            actor->subtype = 2;
        }
        g = g_FileTable;
        if (f_InitializeMultiPartActorModel(actor, 0xF, *(s32 *)(g + 0x3C), tbl) != 0) {
            break;
        }
        AS_S32(actor->resource) = *(s32 *)(g + 0x38);
        f_InitializeActorScript(actor, D_80140F7C_u8Array, D_800A3D18);
        actor->radius = 0x78;
        actor->width = 0xF0;
        actor->heightOffset = 0x90;
        actor->renderKind = 0;
        actor->height = 0x154;
        *(volatile s16 *)((u8 *)&actor->rotY) = 0;
        actor->flags = 9;
        actor->hitAngle = 0;
        actor->onGround = 0;
        actor->rotZ = 0;
        actor->rotY = 0xE88;
        actor->rotX = 0;
        actor->renderKind = (actor->renderKind & 0xC0) | 0x80;
        /* his place, by subtype and by the step of the event */
        switch (actor->subtype) {
        case 0:
            if (g_EventStaticExplosion != 0) {
                POS_X(actor) = 0x31FC0000;
                POS_Z(actor) = 0x40CB0000;
                if (g_Area0SpawnedIndexedPickupMask & 0xF) {
                    actor->subState = 9;
                } else {
                    actor->subState = 5;
                }
            } else {
                POS_X(actor) = 0x32890000;
                POS_Z(actor) = 0x40350000;
            }
            POS_Y(actor) = 0xD0300000;
            break;
        case 1: /* another one */
            POS_X(actor) = 0x2CFD0000;
            POS_Y(actor) = 0xD0300000;
            POS_Z(actor) = 0x484F0000;
            break;
        case 2:
            POS_X(actor) = 0x31FC0000;
            POS_Z(actor) = 0x40CB0000;
            POS_Y(actor) = 0xD0300000;
            break;
        }
        actor->restAnimation = 2;
        f_SetActorAnimation(actor, 2, 0);
        actor->state++;
        break;
    case 1:
        /* the first one: the whole quest */
        switch (actor->subtype) {
        case 0:
            f_UpdateStaticExplosionActorMode0(actor);
            break;
        case 1: /* the second one: one talk */
            switch (actor->subState) {
            case 0:
                if (f_TestAndQueueActorForRender(actor) == 0) {
                    goto tail;
                }
                if (actor->hitAngle == 3) {
                    f_BeginScriptedInteractionAudio(1, 1);
                    f_LoadActorScript(actor, D_8013D8AC);
                    actor->scriptStatus = 2;
                    actor->step = 0;
                    actor->subState++;
                }
                break;
            case 1:
                actor->active = 1;
                f_QueueClass2Or9ActorForRender(actor);
                if (actor->scriptStatus == 0xFF) {
                    /* its second line */
                    switch (actor->step) {
                    case 0:
                        actor->dialogue = 0x18;
                        f_LoadActorScript(actor, D_8013D8C4);
                        actor->scriptStatus = 2;
                        actor->step++;
                        break;
                    case 1:
                        actor->subState = 0;
                        break;
                    }
                }
                break;
            }
            f_RunActorScriptInterpreter(actor);
            f_AdvanceActorAnimationAndStoreCompletion(actor);
            break;
        case 2: /* after the area is purified */
            f_UpdateStaticExplosionActorMode2(actor);
            break;
        }
    tail:
        if (actor->active != 0) {
            f_UpdateActorScaledOffsetModelTransforms(actor);
        }
        actor->hitAngle = 0;
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

/* Waits until Area0SpawnedIndexedPickupMask bits 0x1F00 are all set, then starts a 30-tick timer. When the
 * timer expires it writes KujaraSummitPhamProgress = 8 and returns 1; otherwise returns 0. The direct
 * callback owner is not identified.\n\nThe 0x1F00 wait is satisfied by five A05 scene-3 Kujara arrival actors
 * (placements 8013BDA4-BDE4; f_UpdateKujaraPhamArrivalBehavior at 8011CD30). Each sets one bit on completed
 * scripted movement. After all five bits, this callback waits 30 ticks and advances Pham progress to 8. The
 * callback's direct owner and mask persistence remain unverified. */
s32 f_WaitForSummitPhamMaskAndSetStage8(u8 *a)
{
    switch (a[0x78]) {
    case 0:
        if ((g_Area0SpawnedIndexedPickupMask & 0x1F00) == 0x1F00) {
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

s32 f_ExplosionFlashesScriptStep(u8 *a) {
    s32 i;
    u8 *p;

    switch (a[0x78]) {
    case 0:
        S16_AT(a, 0x72) = 0;
        a[0x78]++;
    case 1:
        if (!(S16_AT(a, 0x72) & 1)) {
            for (i = 0; i < (S16_AT(a, 0x72) >> 2) + 1; i++) {
                p = f_SpawnTransientEffect(0x608, -0x14);
                if (p != 0) {
                    p[0x28] |= 0x80;
                }
            }
        }
        S16_AT(a, 0x72)++;
        if (S16_AT(a, 0x72) >= 0x23) {
            S16_AT(a, 0x72) = 0;
            a[0x78]++;
        }
        break;
    case 2:
        S16_AT(a, 0x72)++;
        if (S16_AT(a, 0x72) >= 0x3D) {
            return 1;
        }
        break;
    }
    return 0;
}

extern s8 g_StreamedAudioSeekHold_s8Array[];
s32 f_EndExplosionScriptStep(void *arg0) {
    *((s8 *)g_StreamedAudioSeekHold_s8Array) = 0;
    S16_AT(arg0, 0x42) = 0;
    U8_AT(arg0, 6) = (u8) (U8_AT(arg0, 6) + 1);
    return 1;
}

extern s8 g_CameraYaw[];
extern void *g_SpawnedPickup;
s32 f_HoldUpItem18ScriptStep(Actor *actor) {
    u8 temp_v1;
    void *temp_a0;
    Actor *temp_v0;

    temp_v1 = actor->interaction;
    switch (temp_v1) {                              /* irregular */
    case 0:
        temp_v0 = f_SpawnAreaLinkedItemPickupActor(actor, 0x18);
        AS_VOIDP(actor->unk14) = temp_v0;
        g_SpawnedPickup = temp_v0;
        temp_a0 = AS_VOIDP(actor->unk14);
        if (temp_a0 != NULL) {
            S16_AT(temp_a0, 0x60) = 0x60;
            S16_AT(temp_a0, 0x62) = 0x30;
            S8_AT(temp_a0, 0x5E) = 1;
            U8_AT(temp_a0, 0x5F) = (u8) (U8_AT(temp_a0, 0x5F) | 1);
            actor->interaction = (u8) (actor->interaction + 1);
        }
        return 0;
    case 1:
        S16_AT(AS_VOIDP(actor->unk14), 0x56) = (s16) (-(s32) *((u16 *)g_CameraYaw) & 0xFFF);
        return 1;
    default:
        return 0;
    }
}

s32 f_SpawnThreeKujaraScriptStep(s32 arg0) {
    f_SpawnReturnedKujaraActor(arg0, 0xA);
    f_SpawnReturnedKujaraActor(arg0, 0xB);
    f_SpawnReturnedKujaraActor(arg0, 0xC);
    return 1;
}

s32 f_ToggleSummitMechanismScriptStep(s32 arg0) {
    s32 temp_a0;

    if (S16_AT(arg0, 0x72) == 0) {
        S32_AT(arg0, 0x14) = f_SpawnKujaraSummitMechanismActorType11(arg0);
    } else {
        temp_a0 = S32_AT(arg0, 0x14);
        if (temp_a0 != 0) {
            S8_AT(temp_a0, 4) = 3;
        }
    }
    return 1;
}

extern u8 g_HalfSpellOfWisdomItem;
s32 f_SelectExplosionDialogueScriptStep(u8 *p)
{
    if (g_HalfSpellOfWisdomItem == 0) {
        p[0x7A] = 0xD;
    } else {
        p[0x7A] = 0x10;
    }
    return 1;
}

extern u8 D_8013B984[];
extern u8 D_80141E14_u8Array[];
extern s16 g_GroundYaw_s16;
s32 f_QueueActorWhenInTombaZone(Actor *p);
void f_UpdateToradakoGrabbedByTomba(Actor *arg0);
/* Lifecycle of the creature of the summit that throws things: subState 0 rests, 1 has lost Tomba, 2 watches
 * him, 3 attacks. */
void f_UpdateToradakoActor(Actor *actor)
{
    u8 *g;
    u8 *p;
    s16 r;
    s16 x;
    s16 z;

    switch (actor->state) {
    case 0:
        g = g_FileTable;
        /* set up */
        if (f_InitializeMultiPartActorModel(actor, 8, *(s32 *)(g + 0x64), D_8013B984) != 0) {
            break;
        }
        AS_S32(actor->resource) = *(s32 *)(g + 0x68);
        f_StartActorSkeletalAnimation(actor, D_80141E14_u8Array, 0);
        actor->subtype = 0;
        actor->flags = 1;
        actor->radius = 0x60;
        actor->width = 0xC0;
        actor->heightOffset = 0x60;
        actor->height = 0xC0;
        actor->state++;
        f_ResolveActorAreaPlanePosition(actor);
        f_ResolveAreaPlaneSurfaceAngles(actor);
        r = g_GroundYaw_s16;
        x = actor->x;
        z = actor->z;
        S16_AT(actor, 0x70) = 0xFF;
        actor->rotX = 0;
        actor->rotZ = 0;
        actor->mirrored = 0;
        actor->hitAngle = 0;
        actor->onGround = 0;
        actor->contactSide = 0;
        actor->unkBF = 0;
        actor->speed = 0;
        actor->timer = 1;
        actor->unk68 = 0;
        actor->scriptCommand = -1;
        actor->rotY = r;
        actor->unk6C = r;
        actor->unk62 = x;
        actor->unk64 = z;
        break;
    case 1: /* free */
        f_TestAndQueueActorForRender(actor);
        actor->unk7C = f_QueueActorWhenInTombaZone(actor);
        /* still for a few frames after a hit */
        if (actor->hitAngle != 0) {
            if (actor->hitAngle == 10) {
                p = f_SpawnTransientEffectAtFixedPosition(0x602, POS(actor), -0x32);
                if (p != NULL) {
                    *(u8 **)(p + 0x10) = actor;
                }
            }
            actor->hitAngle--;
        } else {
            if (g_UsingItem != 0 || g_ScriptedInteractionMode != 0) {
                break;
            }
            actor->unk6A = f_AdvanceActorSkeletalAnimation(actor);
            /* what it is doing */
            switch (actor->subState) {
            case 0:
                f_UpdateToradakoState1_0(actor);
                break;
            case 1:
                f_UpdateToradakoState1_1(actor);
                break;
            case 2:
                f_UpdateToradakoState1_2(actor);
                break;
            case 3:
                f_UpdateToradakoShoots(actor);
                break;
            }
        }
        actor->onGround = 0;
        actor->contactSide = 0;
        if (actor->active != 0) {
            f_UpdateActorScaledOffsetModelTransforms(actor);
        }
        break;
    case 2: /* what Tomba has done to it */
        f_TestAndQueueActorForRender(actor);
        actor->unk7C = f_QueueActorWhenInTombaZone(actor);
        switch (actor->subState) {
        case 0: /* hit */
        case 5:
            if (g_UsingItem == 0 && g_ScriptedInteractionMode == 0) {
                f_AdvanceActorSkeletalAnimation(actor);
                f_UpdateToradakoState2_5(actor);
            }
            break;
        case 1: /* held */
            f_AdvanceActorSkeletalAnimation(actor);
            f_UpdateToradakoGrabbedByTomba(actor);
            break;
        case 11: /* turned into ice candy */
            if (f_SpawnIceCandyPickup(actor, 0, 0) != 0) {
                actor->state = 3;
                return;
            }
            actor->subState = 2;
        case 2: /* thrown */
        case 8:
            f_UpdateToradakoState2_8(actor);
            break;
        }
        actor->onGround = 0;
        actor->contactSide = 0;
        actor->hitAngle = 0;
        if (actor->active != 0) {
            f_UpdateActorScaledOffsetModelTransforms(actor);
        }
        break;
    case 3:
        if (actor->tintCode & 0x40) {
            actor->tintCode &= 0xBF;
            break;
        }
        f_DestroyActor(actor);
        break;
    }
}

extern s32 f_MoveToradako();
extern s32 f_TurnActorAround();
void f_UpdateToradakoState1_0(u8 *a) {
    s32 r;
    if (S16_AT(a, 0x68) == 0) {
        if ((s16)f_CanToradakoSeeTomba(a)) {
            S16_AT(a, 0x66) = 0;
            a[5] = 1;
            a[6] = 0;
            return;
        }
        if (f_StartToradakoFallAtEdge(a, 0)) {
            return;
        }
    }
    f_MoveToradako(a, 0);
    switch (a[6]) {
    case 0:
        if (--S16_AT(a, 0x40) == 0) {
            r = rand();
            S16_AT(a, 0x40) = (r & 0x3F) + 0x1E;
            if (!(r & 3)) {
                a[6] = 2;
                S16_AT(a, 0x72) = 0;
            } else if (r & 4) {
                f_StartActorSkeletalAnimationBlend(a, D_80141E14_u8Array, 0x1E, 2);
                a[6]++;
            }
        }
        break;
    case 1:
        if (--S16_AT(a, 0x40) == 0) {
            f_StartActorSkeletalAnimationBlend(a, D_80141E14_u8Array, 0, 4);
            S16_AT(a, 0x40) = 0x3C;
            a[6] = 0;
        }
        break;
    case 2:
        if ((s16)f_TurnActorAround(a)) {
            S16_AT(a, 0x40) = 0x3C;
            a[6] = 0;
            a[0xBE] ^= 1;
        }
        break;
    }
}

/* This creature has lost sight of Tomba (unk66: 0 looks for him, 1 goes home, 2 has got there); unk68 = in a
 * jump. */
void f_UpdateToradakoState1_1(u8 *a) {
    s32 f;
    s32 r;
    /* Tomba is near again: watch him or attack. */
    if (S16_AT(a, 0x66) != 1 && S16_AT(a, 0x68) == 0) {
        f = f_CanToradakoSeeTomba(a);
        if ((s16)f == 0) {
            /* He is far: go home. */
            if (S16_AT(a, 0x66) == 0) {
                f_StartActorSkeletalAnimationBlend(a, D_80141E14_u8Array, 0, 4);
                S16_AT(a, 0x42) = 3;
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
            if (f_StartToradakoFallAtEdge(a, 0)) {
                return;
            }
        }
    }
    /* look at him, or wait */
    switch (a[6]) {
    case 0:
        if (f_IsToradakoFacingAwayFromTomba(a)) {
            S16_AT(a, 0x72) = 0;
            a[6]++;
        } else {
            a[6] = 2;
            S16_AT(a, 0x40) = 1;
        }
        break;
    case 1: /* turn round */
        f_MoveToradako(a, 0);
        if ((s16)f_TurnActorAround(a)) {
            S16_AT(a, 0x40) = 1;
            a[0xBE] ^= 1;
            a[6]++;
        }
        break;
    case 2: /* wait, then choose */
        f_MoveToradako(a, 0);
        if (--S16_AT(a, 0x40) == 0) {
            if (S16_AT(a, 0x66) == 1) {
                if (--S16_AT(a, 0x42) == 0) {
                    S16_AT(a, 0x66) = 2;
                }
            }
            r = rand() & 0xF;
            /* jump */
            if (r < 10) {
                S16_AT(a, 0x68) = 1;
                a[0xBF] = 0;
                a[6] = 4;
                a[7] = 0;
                U16_AT(a, 0x74) = U16_AT(a, 0x2E);
                U16_AT(a, 0x76) = U16_AT(a, 0x32);
                U16_AT(a, 0x78) = U16_AT(a, 0x36);
                break;
            }
            /* scratch */
            if (r < 13) {
                f_StartActorSkeletalAnimationBlend(a, D_80141E14_u8Array, 0x1E, 2);
                a[6]++;
            }
            S16_AT(a, 0x40) = 0x1E;
        }
        break;
    case 3:
        f_MoveToradako(a, 0);
        if (--S16_AT(a, 0x40) == 0) {
            f_StartActorSkeletalAnimationBlend(a, D_80141E14_u8Array, 0, 4);
            if (S16_AT(a, 0x66) == 0) {
                a[6] = 0;
            } else {
                a[6] = 7;
            }
        }
        break;
    case 4: /* the jump */
        if (f_UpdateToradakoState1_1_4(a)) {
            S16_AT(a, 0x68) = 0;
            f_StartActorSkeletalAnimationBlend(a, D_80141E14_u8Array, 0, 4);
            S16_AT(a, 0x40) = 0x1E;
            a[6]++;
        }
        break;
    case 5: /* It is back at the same place: it can't go on. */
        if (S16_AT(a, 0x2E) == S16_AT(a, 0x74) && S16_AT(a, 0x36) == S16_AT(a, 0x78)) {
            if (S16_AT(a, 0x66) != 0) {
                S16_AT(a, 0x40) = 1;
                a[5] = 0;
                a[6] = 0;
            } else {
                S16_AT(a, 0x42) = 3;
                a[6] = 7;
            }
            break;
        }
        a[6]++;
    case 6: /* wait */
        f_MoveToradako(a, 0);
        if (--S16_AT(a, 0x40) == 0) {
            if (S16_AT(a, 0x66) == 0) {
                a[6] = 0;
            } else {
                a[6] = 7;
            }
        }
        break;
    case 7: /* home is behind: turn round */
        f_MoveToradako(a, 0);
        if (f_UpdateToradakoState1_1_7(a)) {
            if (S16_AT(a, 0x66) == 0) {
                S16_AT(a, 0x66) = 1;
                a[6] = 1;
                S16_AT(a, 0x72) = 0;
            } else {
                S16_AT(a, 0x40) = 1;
                a[5] = 0;
                a[6] = 0;
            }
        } else {
            if (S16_AT(a, 0x66) == 0) {
                S16_AT(a, 0x66) = 1;
            }
            a[6] = 2;
            S16_AT(a, 0x40) = 1;
        }
        break;
    }
}

void f_UpdateToradakoState1_2(u8 *a) {
    s32 f;
    s32 st;
    s32 k;
    f_MoveToradako(a, 0);
    f = f_CanToradakoSeeTomba(a);
    if (S16_AT(a, 0x68) == 0) {
        if ((s16)f < 2) {
            f_StartActorSkeletalAnimationBlend(a, D_80141E14_u8Array, 0, 4);
            S16_AT(a, 0x66) = 0;
            a[5] = 1;
            a[6] = 0;
            return;
        }
        if (f_StartToradakoFallAtEdge(a, 1)) {
            return;
        }
    }
    f_AimAndShootToradako(a, 0);
    st = a[6];
    switch (st) {
    case 0:
        if (f_IsToradakoFacingAwayFromTomba(a)) {
            S16_AT(a, 0x72) = 0;
            a[6]++;
        } else {
            a[6] = 2;
            S16_AT(a, 0x40) = 1;
        }
        break;
    case 1:
        if ((s16)f_TurnActorAround(a)) {
            S16_AT(a, 0x40) = st;
            a[0xBE] ^= 1;
            a[6]++;
        }
        break;
    case 2:
        if (--S16_AT(a, 0x40) == 0) {
            k = 10;
            if (!(f & 1)) {
                k = 0;
                if (f & 2) {
                    k = 14;
                }
            }
            if ((rand() & 0xF) < k) {
                a[5] = 3;
                a[6] = 0;
                return;
            }
            S16_AT(a, 0x40) = 0x3C;
            a[6]++;
        }
        break;
    case 3:
        if (--S16_AT(a, 0x40) == 0) {
            a[6] = 0;
        }
        break;
    }
}

extern u16 g_TombaX_u16;
/* The attack of this creature: from the ground, throws one to three things at Tomba, or jumps and throws in
 * the air. a[0xBF] = in the air (1 up, 2 down), a.s1_72 != -1 = turning round. */
void f_UpdateToradakoShoots(u8 *a) {
    s32 f;
    s16 d;
    s16 dx;
    s16 dz;
    s32 n;
    if (f_StartToradakoFallAtEdge(a, 2)) {
        return;
    }
    switch (a[6]) {
    case 0: /* f = where Tomba is (f_CanToradakoSeeTomba) */
        a[0xBF] = 0;
        f = f_CanToradakoSeeTomba(a);
        if (!(f & 2)) {
            return;
        }
        /* d = the difference of height */
        if (S16_AT(a, 0x6E) >= 0) {
            d = U16_AT(a, 0x6E);
        } else {
            d = -U16_AT(a, 0x6E);
        }
        /* about the same height: from the ground */
        if (d < 0x79) {
            f_AimAndShootToradako(a, 2);
            S16_AT(a, 0x40) = 0x1E;
            a[6]++;
        } else {
            /* higher or lower: jump first */
            if (d < 0x141) {
                f_UpdateToradakoState1_3_0(a, 0x500, -0x2000, 0x180);
            } else if (f & 0x81) {
                f_UpdateToradakoState1_3_0(a, 0x780, -0x2800, 0x180);
            } else {
                f_UpdateToradakoState1_3_0(a, 0, -0x2800, 0x180);
            }
            a[6] = 3;
        }
        a[7] = 0;
        dx = g_TombaX_u16 - U16_AT(a, 0x2E);
        dz = g_TombaZ_u16 - U16_AT(a, 0x36);
        n = dx * dx + d * d + dz * dz;
        /* The nearer he is, the more and the faster it throws. */
        if (n <= 0x27100) {
            S16_AT(a, 0x42) = 3;
            S16_AT(a, 0x7A) = 0x2F;
        } else if (n <= 0x77A10) {
            S16_AT(a, 0x42) = 2;
            S16_AT(a, 0x7A) = 0x2B;
        } else {
            S16_AT(a, 0x42) = 1;
            S16_AT(a, 0x7A) = 0x27;
        }
        break;
    case 1: /* on the ground: get ready */
        f_MoveToradako(a, 0);
        switch (a[7]) {
        case 0:
            if (S16_AT(a, 0x6A) == 1) {
                a[7] = 1;
            }
            break;
        case 1: /* wait */
            f_AimAndShootToradako(a, 3);
            if (--S16_AT(a, 0x40) == 0) {
                a[7]++;
            }
            break;
        case 2:
            if (S16_AT(a, 0x72) != -1) {
                goto bb94;
            }
            f_AimAndShootToradako(a, 4);
            a[7] = 0;
            a[6]++;
            break;
        }
        if (S16_AT(a, 0x72) == -1) {
            goto cb08;
        }
        goto bb94;
    case 2: /* throw; one less left */
        f_MoveToradako(a, 0);
        if (a[7] != 0) {
            return;
        }
        if (S16_AT(a, 0x6A) != 1) {
            return;
        }
        f_AimAndShootToradako(a, -1);
        /* no more: back to watching */
        if (--S16_AT(a, 0x42) == 0) {
            f_AimAndShootToradako(a, 0);
            a[5] = 2;
            a[6] = 3;
            a[3] = 0;
            S16_AT(a, 0x40) = 0x3C;
            return;
        }
        f_AimAndShootToradako(a, 2);
        if (S16_AT(a, 0x7A) != 0x2F) {
            S16_AT(a, 0x40) = 0x10;
        } else {
            S16_AT(a, 0x40) = 8;
        }
        a[6] = 1;
        a[7] = 0;
        break;
    case 3: /* in the air */
        if (a[0xBF] != 0) {
            f_UpdateActorFallVelocity(a);
            if (f_MoveToradako(a, 0)) {
                S16_AT(a, 0x44) = 0;
                a[0xBF] = 0;
            }
        }
        switch (a[7]) {
        case 0:
            /* the same steps as on the ground */
            if (S16_AT(a, 0x6A) == 1) {
                f_AimAndShootToradako(a, 5);
                a[7]++;
            }
            break;
        case 1:
            if (S16_AT(a, 0x6A) == 1) {
                a[7] = 2;
            }
            break;
        case 2:
            f_AimAndShootToradako(a, 6);
            if (a[0xBF] != 1) {
                if (S16_AT(a, 0x72) != -1) {
                    goto bb94;
                }
                f_AimAndShootToradako(a, 7);
                a[7] = 0;
                a[6]++;
            }
            break;
        case 3:
            f_AimAndShootToradako(a, 6);
            if (--S16_AT(a, 0x40) == 0) {
                a[7] = 2;
            }
            break;
        }
        /* It turns to face him. */
        if (S16_AT(a, 0x72) != -1) {
            goto bb94;
        }
    cb08:
        if (f_IsToradakoFacingAwayFromTomba(a)) {
            S16_AT(a, 0x72) = 0;
        }
        return;
    bb94:
        if ((s16)f_TurnActorAround(a)) {
            a[0xBE] ^= 1;
        }
        return;
    case 4: /* thrown from the air */
        switch (a[7]) {
        case 0:
            f_ResolveActorAreaPlanePosition(a);
            f_ResolveActorFacingTerrainContact(a, S16_AT(a, 0x80), 0);
            if (S16_AT(a, 0x6A) != 1) {
                return;
            }
            f_AimAndShootToradako(a, -1);
            /* no more: wait to land, then back to watching */
            if (--S16_AT(a, 0x42) == 0) {
                if (a[0xBF] == 0) {
                    goto final;
                }
                f_AimAndShootToradako(a, 1);
                a[7]++;
                return;
            }
            f_AimAndShootToradako(a, 5);
            if (S16_AT(a, 0x7A) != 0x2F) {
                S16_AT(a, 0x40) = 0x10;
            } else {
                S16_AT(a, 0x40) = 8;
            }
            if (a[0xBF] != 0) {
                a[6] = 3;
                a[7] = 3;
                return;
            }
            a[6] = 1;
            a[7] = 0;
            return;
        case 1: /* landing */
            if (a[0xBF] == 0) {
                goto final;
            }
            f_UpdateActorFallVelocity(a);
            if (a[0x29] != 0 || f_MoveToradako(a, 0)) {
                S16_AT(a, 0x44) = 0;
                a[0xBF] = 0;
            }
            if (a[0xBF] == 0) {
            final:
                f_AimAndShootToradako(a, 0);
                a[5] = 2;
                a[6] = 3;
                a[3] = 0;
                S16_AT(a, 0x40) = 0x3C;
            } else {
                f_AimAndShootToradako(a, 1);
            }
            return;
        }
        break;
    }
}

extern u8 D_8013E1D0[];
s32 f_AimAndShootToradako(Actor *actor, s32 n) {
    s32 ang;
    if (actor->unk7C == 0) {
        return 0;
    }
    if (actor->subtype == 0) {
        Tomba *tomba = g_Tomba;
        s16 dx = tomba->x - actor->x;
        s16 dz = tomba->z - actor->z;
        s16 dy = tomba->y - actor->y;
        ang = ratan2(dy, (s16)SquareRoot0(dx * dx + dz * dz));
    } else {
        ang = ((s16)(S16_AT(actor, 0x70) % 5) << 9) - 0x400;
    }
    if (n == -1) {
        f_SpawnToradakoShot(actor, (s16)ang, S16_AT(actor, 0x7A));
        return 0;
    }
    ang = (ang + 0x500) & 0xFFF;
    ang >>= 9;
    ang += n * 5;
    if (S16_AT(actor, 0x70) == ang) {
        return 0;
    }
    S16_AT(actor, 0x70) = ang;
    f_StartActorSkeletalAnimationBlend(actor, D_80141E14_u8Array, D_8013E1D0[(s16)ang], 8);
    S16_AT(AS_S32(actor->parts[1]), 0x38) = 0x1000;
    S16_AT(AS_S32(actor->parts[1]), 0x3A) = 0x1000;
    S16_AT(AS_S32(actor->parts[1]), 0x3C) = 0x1000;
    return 1;
}

/* Turns the actor half a circle, 0x100 a frame. */
s32 f_TurnActorAround(Actor *actor)
{
    switch (actor->scriptCommand) {
    case 0:
        f_TestWrappedAngleSide(actor->unk6C, actor->rotY, 1);
        if (actor->mirrored != 0) {
            actor->unk4E = -0x100;
            actor->unk6C = actor->rotY - 0x800;
        } else {
            actor->unk4E = 0x100;
            actor->unk6C = actor->rotY + 0x800;
        }
        actor->unk68 = 1;
        actor->scriptCommand++;
    case 1:
        actor->rotY += actor->unk4E;
        if (actor->mirrored != 0) {
            if (actor->unk6C >= actor->rotY) {
                actor->rotY = actor->unk6C;
                actor->scriptCommand = -1;
                actor->unk68 = 0;
                actor->rotZ = 0x1000 - actor->rotZ;
                return 1;
            }
        } else {
            if (actor->rotY >= actor->unk6C) {
                actor->rotY = actor->unk6C;
                actor->scriptCommand = -1;
                actor->unk68 = 0;
                actor->rotZ = 0x1000 - actor->rotZ;
                return 1;
            }
        }
        break;
    }
    return 0;
}

extern s16 g_Tomba_appearanceFlags;
s32 f_CanToradakoSeeTomba(Actor *actor) {
    s32 d;
    s32 r;
    s32 dy;
    s32 z;
    if (g_Tomba_appearanceFlags & 0x8200) {
        return 0;
    }
    switch (actor->zone) {
    case 1:
    case 2:
    case 3:
        if (g_TombaZone >= 4) {
            return 0;
        }
        z = g_TombaZ;
        if (z <= 0x1900) {
            return 0;
        }
        if (z >= 0x3D54) {
            return 0;
        }
        break;
    case 6:
    case 8:
        if (g_TombaZone != actor->zone) {
            return 0;
        }
        if (g_TombaZ <= 0x1A00) {
            return 0;
        }
        break;
    default:
        return 0;
    }
    r = (s16)(g_TombaX_u16 - AS_U16(actor->x)) * (s16)(g_TombaX_u16 - AS_U16(actor->x));
    d = r + (s16)((u16)g_TombaZ - AS_U16(actor->z)) * (s16)((u16)g_TombaZ - AS_U16(actor->z));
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
    dy = g_TombaY_u16 - AS_U16(actor->y);
    actor->unk6E = dy;
    if ((u16)(dy + 0x240) >= 0x3C1) {
        return 0x80;
    }
    __asm__("" : : "r"(dy));
    return r;
}

extern s32 f_UpdateActorFallVelocity();
s32 f_UpdateToradakoState1_1_4(Actor *actor) {
    s32 c = actor->subStep;
    s32 v;
    switch (c) {
    case 0:
        f_StartActorSkeletalAnimationBlend(actor, D_80141E14_u8Array, 6, 6);
        goto inc;
    case 1:
        f_MoveToradako(actor, 0);
        v = actor->unk6A;
        if (v == c) {
            actor->unkBF = v;
            actor->speed = rand() & 0x780;
            if (actor->speed < 0x280) {
                actor->speed = 0x280;
            }
            if (actor->mirrored != 0) {
                actor->speed = -actor->speed;
            }
            if (rand() & 1) {
                actor->velY = -0x2800;
            } else {
                actor->velY = -0x2000;
            }
            actor->unk50 = 0x180;
        inc:
            actor->subStep++;
        }
        break;
    case 2:
        if (f_UpdateActorFallVelocity(actor) != 0) {
            actor->subStep++;
        }
    case 3:
        if (f_MoveToradako(actor, 0) != 0) {
            actor->unkBF = 0;
            actor->speed = 0;
            return 1;
        }
        break;
    default:
        goto ret;
    }
ret:
    return 0;
}

extern s16 g_GroundPitch_s16;
extern u16 g_GroundFlags;
s32 f_MoveToradako(Actor *actor, s32 f) {
    s32 r = 0;
    if (actor->unk7C != 0) {
        POS_X(actor) += actor->speed * actor->velX;
        POS_Z(actor) += actor->speed * actor->velZ;
        if (actor->unkBF != 0) {
            actor->y += actor->velY >> 8;
        } else {
            actor->y += 8;
        }
        f_ResolveActorAreaPlanePosition(actor);
        f_ResolveActorFacingTerrainContact(actor, actor->radius, 0);
        if (actor->unkBF == 1) {
            if ((actor->onGround & 0x80) || f_SnapActorToTerrainAlongFacing(actor, 0, (s16)-actor->heightOffset) != 0) {
                actor->velY = 0;
                actor->unkBF++;
            }
        } else {
            r = f_ProbeActorTerrainAlongFacing(actor, 0, actor->heightOffset);
            if (actor->onGround == 1) {
                r++;
            } else if (r == 2 && ((g_GroundFlags >> 8) & 0xF) == 7) {
                actor->state = 3;
                return 0;
            }
        }
        if (r != 0) {
            f_ApplyTerrainProfileOrientationToActor(actor);
            actor->speed = 0;
            actor->velY = 0x100;
        } else {
            f_ApplyAreaPlaneDirectionToActor(actor);
        }
        if (actor->scriptCommand == -1) {
            if (f == 0) {
                actor->rotZ = g_GroundPitch_s16 >> 2;
            }
            if (actor->mirrored != 0) {
                actor->rotY = (g_GroundYaw + 0x800) & 0xFFF;
                if (f == 0) {
                    actor->rotZ = 0x1000 - actor->rotZ;
                }
            } else {
                actor->rotY = g_GroundYaw;
            }
            actor->unk60 = g_GroundYaw;
            actor->unk6C = actor->rotY;
        }
    }
    return r;
}

s32 f_StartToradakoFallAtEdge(Actor *actor, s32 m) {
    s32 one;
    s32 v;
    s32 n;
    if (actor->unk7C == 0) goto fail;
    one = 1;
    if (actor->unkBF == 0) goto ok;
fail:
    return 0;
ok:
    if (actor->onGround == one) {
        goto fail;
    }
    actor->y += 8;
    f_ResolveActorAreaPlanePosition(actor);
    if (f_ProbeActorTerrainAlongFacing(actor, 0, actor->heightOffset) == one) {
        goto fail;
    }
    actor->unkBF = 2;
    actor->unk50 = 0x180;
    if (m == 0) {
        __asm__("" : "+r"(one));
        actor->subState = 1;
        actor->unk66 = 0;
        actor->unk68 = one;
        actor->step = 4;
        actor->subStep = 2;
    } else if (m == one) {
        actor->subState = 3;
        actor->step = 4;
        actor->subStep = one;
    } else {
        if (actor->step == one) {
            actor->step = 3;
        } else if (actor->step == 2) {
            actor->step = 4;
        } else {
            goto fail;
        }
        actor->subStep = 0;
    }
    return 1;
}

/* This creature hit by a weapon: flies back turning, bounces three times and lies there for a while, then
 * gets up. */
void f_UpdateToradakoState2_5(u8 *a) {
    s32 ang;
    s32 k;
    switch (a[6]) {
    case 0:
        if (!(a[0x1B] & 0x40)) {
            f_SpawnLinkedActorSpriteRingEffect(a, S32_AT(a, 0xC0), -0x64, 0);
            a[0x1B] |= 0x40;
        }
        f_SetActorPartModel(S32_AT(a, 0xC0), 0x19, 8);
        f_StartActorSkeletalAnimation(a, D_80141E14_u8Array, 0x1B);
        f_ResolveActorAreaPlanePosition(a);
        f_ApplyAreaPlaneDirectionToActor(a);
        /* back to its normal yaw */
        if (S16_AT(a, 0x72) != -1) {
            S16_AT(a, 0x72) = -1;
            if (a[0xBE] != 0) {
                S16_AT(a, 0x56) = (g_GroundYaw + 0x800) & 0xFFF;
            } else {
                S16_AT(a, 0x56) = g_GroundYaw;
            }
        }
        a[0xBF] = 1;
        ang = *(s16 *)&g_GroundYaw;
        k = a[0x2B];
        S16_AT(a, 0x4A) = -0x2000;
        S16_AT(a, 0x50) = 0x300;
        /* which way it flies and turns */
        if (f_TestWrappedAngleSide(k << 4, ang, 1)) {
            S16_AT(a, 0x44) = 0x900;
        } else {
            S16_AT(a, 0x44) = -0x900;
        }
        /* the side of the hit */
        if (f_TestWrappedAngleSide(a[0x2B] << 4, S16_AT(a, 0x56), 1)) {
            S16_AT(a, 0x52) = -0x100;
        } else {
            S16_AT(a, 0x52) = 0x100;
        }
        S16_AT(a, 0x40) = 3;
        a[0x2B] = 0;
        a[3] = 0;
        f_SetActorRenderTint(a, 0xF0, 0x50, 0x50);
        a[6]++;
        break;
    case 1:
        U16_AT(a, 0x58) -= U16_AT(a, 0x52);
        /* its height: up, then down */
        if (a[0xBF] != 0) {
            switch (a[0xBF]) {
            case 1:
                if (S16_AT(a, 0x4A) >= 0) {
                    a[0xBF] = 2;
                }
            case 2:
                S16_AT(a, 0x4A) += S16_AT(a, 0x50);
                if (S16_AT(a, 0x4A) > 0x2800) {
                    S16_AT(a, 0x4A) = 0x2800;
                }
                break;
            }
        }
        /* It touches the ground. */
        if (f_MoveToradako(a, 1)) {
            if (--S16_AT(a, 0x40) == 0) {
                a[0xBF] = 0;
                /* the last bounce: how much is left of the turn */
                if (S16_AT(a, 0x52) > 0) {
                    S16_AT(a, 0x40) = U16_AT(a, 0x58) & 0xFFF;
                    S16_AT(a, 0x42) = U16_AT(a, 0x52);
                } else {
                    S16_AT(a, 0x40) = 0x1000 - (U16_AT(a, 0x58) & 0xFFF);
                    S16_AT(a, 0x42) = -U16_AT(a, 0x52);
                }
                a[6]++;
            } else {
                a[0xBF] = 1;
                S16_AT(a, 0x4A) = -0x1800;
            }
        }
        break;
    case 2: /* It finishes the turn. */
        f_MoveToradako(a, 1);
        U16_AT(a, 0x58) -= U16_AT(a, 0x52);
        S16_AT(a, 0x40) -= S16_AT(a, 0x42);
        if (S16_AT(a, 0x40) <= 0) {
            S16_AT(a, 0x40) = 0x64;
            S16_AT(a, 0x44) = 0;
            S16_AT(a, 0x58) = 0;
            S16_AT(a, 0x42) = 10;
            a[7] = 0;
            a[6]++;
        }
        break;
    case 3: /* lying */
        if (--S16_AT(a, 0x40) == 0) {
            a[0] = 1;
            a[4] = 1;
            /* Get up: attack if Tomba is near, else look for him. */
            if ((s16)f_CanToradakoSeeTomba(a)) {
                a[5] = 0;
                a[6] = 0;
            } else {
                S16_AT(a, 0x66) = 0;
                a[5] = 1;
                a[6] = 0;
            }
            S16_AT(a, 0x70) = 0xFF;
            S16_AT(a, 0x72) = -1;
            a[7] = 0;
            a[0xD] = 0;
            S16_AT(a, 0x68) = 0;
            a[0xBF] = 0;
            S16_AT(a, 0x40) = 1;
            a[0x1B] &= 0xBF;
            f_SetActorPartModel(S32_AT(a, 0xC0), 0x19, 0);
            f_StartActorSkeletalAnimation(a, D_80141E14_u8Array, 0);
            S16_AT(S32_AT(a, 0xC4), 0x38) = 0x1000;
            S16_AT(S32_AT(a, 0xC4), 0x3A) = 0x1000;
            S16_AT(S32_AT(a, 0xC4), 0x3C) = 0x1000;
            break;
        }
        f_ResolveActorAreaPlanePosition(a);
        /* It falls if there is no ground under it. */
        switch (a[7]) {
        case 0:
            if (!f_MoveToradako(a, 1)) {
                if (--S16_AT(a, 0x42) <= 0) {
                    a[0xBF] = 2;
                    S16_AT(a, 0x4A) = 0x800;
                    a[7]++;
                }
            } else {
                S16_AT(a, 0x42) = 10;
            }
            break;
        case 1:
            S16_AT(a, 0x4A) += 0x100;
            if (S16_AT(a, 0x4A) >= 0x2000) {
                S16_AT(a, 0x4A) = 0x2000;
            }
            if (f_MoveToradako(a, 1)) {
                a[0xBF] = 0;
                S16_AT(a, 0x42) = 10;
                a[7] = 0;
            }
            break;
        }
        break;
    }
}

void f_UpdateToradakoState2_8(Actor *actor) {
    switch (actor->step) {
    case 0:
        actor->tintCode &= 0xBF;
        f_SetActorPartModel(AS_S32(actor->parts[0]), 0x19, 8);
        f_StartActorSkeletalAnimation(actor, D_80141E14_u8Array, 0x1D);
        if (f_TestWrappedAngleSide(actor->hitAngle << 4, actor->rotY, 0) != 0) {
            actor->velX = -rcos(actor->rotY) >> 4;
            actor->velZ = rsin(actor->rotY) >> 4;
        } else {
            actor->velX = rcos(actor->rotY) >> 4;
            actor->velZ = -rsin(actor->rotY) >> 4;
        }
        actor->velY = -0x200;
        actor->speed = 0x1000;
        if (actor->subState == 8) {
            f_SetActorRenderTint(actor, 0xF0, 0x50, 0x50);
        }
        actor->step++;
        break;
    case 1:
        POS_X(actor) += actor->velX * actor->speed;
        POS_Z(actor) += actor->velZ * actor->speed;
        POS_Y(actor) += actor->velY * actor->speed;
        actor->rotZ += 0x180;
        f_ResolveActorAreaPlanePosition(actor);
        if (f_ClassifyActorDirectionalTerrainAlongFacing(actor, 0x5A, 0x5A) != 0) {
            if (actor->active != 0) {
                f_PlaySoundEffect(0x1B, 0, 0);
                f_SpawnActorImpactEffectPair(POS(actor));
            }
            actor->state = 3;
        } else {
            actor->velY += 0x30;
            if (actor->velY > 0x1000) {
                actor->velY = 0x1000;
            }
        }
        break;
    }
}

extern void f_UpdateToradakoActor();
void f_ReleaseToradakoFromBlock(Actor *actor) {
    AS_S32(actor->callback) = (s32)f_UpdateToradakoActor;
    actor->variant = 0x2D;
    actor->state = 1;
    actor->subState = 3;
    actor->step = 4;
    actor->unkBF = 2;
    actor->unk50 = 0x180;
    actor->timer2 = 3;
    actor->subStep = 0;
    actor->speed = 0;
    actor->velY = 0;
    S16_AT(actor, 0x7A) = 0x2F;
    f_UpdateActorScaledOffsetModelTransforms();
    f_AimAndShootToradako(actor, 7);
    actor->subtype = 1;
    actor->flags = 1;
    actor->radius = 0x60;
    actor->width = 0xC0;
    actor->heightOffset = 0x60;
    actor->height = 0xC0;
    actor->unk6C = actor->rotY;
    if (actor->mirrored != 0) {
        actor->unk60 = actor->rotY + 0x800;
    } else {
        actor->unk60 = actor->rotY;
    }
    actor->hitAngle = 0;
    actor->onGround = 0;
    actor->contactSide = 0;
    actor->unk68 = 0;
    actor->scriptCommand = -1;
    actor->unk62 = actor->x;
    actor->unk64 = actor->z;
    if (actor->active != 0) {
        f_PlaySoundEffect(0x8C, 0, 0);
    }
}

s32 f_UpdateToradakoState1_1_7(Actor *actor) {
    return f_TestWrappedAngleSide((s16) (ratan2((s16) (actor->unk64 - actor->z), (s16) (actor->unk62 - actor->x)) * -1), actor->rotY, 0) != 0;
}

extern s8 g_TombaZ_s8Array[];
extern s8 g_TombaX_s8Array[];
s32 f_IsToradakoFacingAwayFromTomba(Actor *actor) {
    s16 dz, dx;

    if (!(g_Tomba_appearanceFlags & 0x8200) && !actor->subtype) {
        dx = *(u16 *)g_TombaX_s8Array - actor->x;
        dz = *(u16 *)g_TombaZ_s8Array - actor->z;
        return f_TestWrappedAngleSide((s16)-ratan2(dz, dx), actor->rotY, 0) != 0;
    }
    return 0;
}

void f_UpdateToradakoState1_3_0(Actor *actor, s16 x, s16 y, s16 z)
{
    f_StartActorSkeletalAnimationBlend(actor, D_80141E14_u8Array, 6, 6);
    actor->unkBF = 1;
    if (actor->mirrored != 0) {
        actor->speed = -x;
    } else {
        actor->speed = x;
    }
    actor->velY = y;
    actor->unk50 = z;
}

extern M2C_UNK D_80141E14;
void f_UpdateToradakoGrabbedByTomba(Actor *actor) {
    if (actor->step == 0) {
        actor->tintCode = (u8) (actor->tintCode & 0xBF);
        f_SetActorPartModel(AS_S32(actor->parts[0]), 0x19, 8);
        f_StartActorSkeletalAnimation(actor, &D_80141E14, 0x1C);
        S16_AT(actor->parts[1], 0x38) = 0x1000;
        S16_AT(actor->parts[1], 0x3A) = 0x1000;
        S16_AT(actor->parts[1], 0x3C) = 0x1000;
        f_AddEvilPigRobePower(4);
        actor->heightOffset = 0x32;
        actor->height = 0x92;
        actor->step = (u8) (actor->step + 1);
    }
}

/* Adds gravity (+0x50) to the actor's fall. Returns 1 at full speed (0x2800). */
s32 f_UpdateActorFallVelocity(Actor *actor)
{
    switch (actor->unkBF) {
    case 1:
        if (actor->velY >= 0) {
            actor->unkBF = 2;
        }
    case 2:
        actor->velY += actor->unk50;
        if (actor->velY > 0x2800) {
            actor->velY = 0x2800;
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
extern u8 D_8013E1F8[];
extern s32 g_SceneState_s32Array[];
extern u8 D_80142108[];
extern u8 D_8013BA3C[];
extern s16 D_8013E240[];
extern u8 *f_SpawnTransientEffect();
extern s32 f_SpawnTransientEffectAtFixedPosition();
extern s32 rsin(s32);
extern s32 rcos(s32);
static inline PhamPtr PhamSpawn(s32 id, u8 *pos, s32 z)
{
    if (pos == 0) {
        return f_SpawnTransientEffect(id, z);
    }
    return (u8 *)f_SpawnTransientEffectAtFixedPosition(id, pos, z);
}
static inline void PhamJump(Actor *actor, s32 base, s32 mask)
{
    s32 r;

    r = base - (rand() & mask);
    f_PlaySoundEffect(0x8A, 0, -0x14);
    f_StartActorSkeletalAnimation(actor, D_80142108, 3);
    actor->velY = r;
    actor->unk50 = 0x380;
    actor->subStep = 0;
}
static inline s32 PhamFall(Actor *actor)
{
    s32 v = actor->velY;

    if (v != 0) {
        POS_Y(actor) += v << 8;
        actor->velY += actor->unk50;
        if (actor->velY == 0) {
            actor->velY++;
        }
        switch (actor->subStep) {
        case 0:
            if (actor->velY >= 0) {
                actor->unk50 /= 4;
                actor->subStep++;
            }
            break;
        case 1:
            if (actor->y >= -0x2FEE) {
                actor->unk50 = 0;
                actor->velY = 0;
                POS_Y(actor) = 0xD0120000;
                return 1;
            }
            break;
        }
    }
    return 0;
}
static inline void PhamLoad(Actor *actor)
{
    u8 *e = g_FileTable;

    if (f_InitializeMultiPartActorModel(actor, 5, S32_AT(e, 0x78), D_8013BA3C) == 0) {
        AS_S32(actor->resource) = S32_AT(e, 0x80);
    }
}
static inline void PhamTurn(Actor *actor)
{
    s32 t;
    u8 v;

    actor->mirrored = v = 1 - actor->mirrored;
    t = 0x281;
    if (v == 0) {
        t = 0xA81;
    }
    actor->rotY = t;
}
static inline void PhamWobble(Actor *actor)
{
    if (!(g_FrameCounter_u16 & 3)) {
        actor->rotY += (rand() & 0x1FF) - 0x100;
    }
}
/* Runs the interior Kujara behavior around Pham progress stages 7 through 0x15: scripted approach, staggered
 * landing effects, post-arrival movement, and transition to the ordinary interior idle behavior.\n\nIn phase
 * 1, completion of f_RunScriptedActorInterpolatedMovementCommand sets bit (reward_type + 4) in
 * g_Area0SpawnedIndexedPickupMask. A05 scene-3 placements 8013BDA4/BDB4/BDC4/BDD4/BDE4 supply reward_type
 * 4/5/6/7/8, producing bits 8-12 (mask 0x1F00). These five bits record scripted Kujara arrivals, not
 * collected inventory items. */
void f_UpdateKujaraPhamArrivalBehavior(u8 *a)
{
    s32 r;
    s32 flip;
    s32 n;
    u8 *g;
    u8 *e;

    f_TestAndQueueActorForRender(a);
    /* a[5]: the phase; D_800BF9C6 = how far the pham has got */
    switch (a[5]) {
    case 0: /* wait for step 7, then walk to its place at a random speed */
        if (D_800BF9C6 == 7) {
            r = a[3] * 8;
            n = rand();
            e = D_8013E1F8 + r;
            r = (n & 0x1FF) + 0x800;
            f_LoadActorScript(a, e);
            S16_AT(a, 0x66) = 2;
            S16_AT(a, 0x64) = r;
            S16_AT(a, 0x68) = 0;
            S16_AT(a, 0x6A) = 0x89;
            a[6] = 0;
            a[5]++;
        }
        break;
    case 1:
        /* It has arrived: tell the others. */
        if (f_RunScriptedActorInterpolatedMovementCommand(a) != 0) {
            g_SceneState_s32Array[0x12] |= 1 << (a[3] + 4);
            a[5]++;
        }
        break;
    case 2: /* wait for step 8 */
        PhamWobble(a);
        if (D_800BF9C6 == 8) {
            S16_AT(a, 0x40) = a[3] * 2 + (rand() & 7);
            a[6] = 0;
            a[5]++;
        }
        break;
    case 3: /* each one a moment later: a jump, with puffs */
        switch (a[6]) {
        case 0:
            PhamWobble(a);
            if (S16_AT(a, 0x40) != 0) {
                S16_AT(a, 0x40)--;
                break;
            }
            PhamJump(a, -0x2000, 0x3FF);
            n = (rand() & 1) + 1;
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
        case 1: /* It lands: start running in the wheel, one way or the other. */
            if (PhamFall(a)) {
                f_StartActorSkeletalAnimation(a, D_80142108, 1);
                S16_AT(a, 0x48) = rcos(0xA81);
                S16_AT(a, 0x4C) = -rsin(0xA81);
                {
                    s32 v = rand() & 1;
                    s32 t = 0x281;

                    a[0xBE] = v;
                    if (v == 0) {
                        t = 0xA81;
                    }
                    S16_AT(a, 0x56) = t;
                }
                S16_AT(a, 0x40) = 0;
                S16_AT(a, 0x42) = a[3] * 4 + (rand() & 0x1F);
                S16_AT(a, 0x60) = D_800BF9C6;
                S16_AT(a, 0x62) = 0x140;
                a[6] = 0;
                a[5]++;
            }
            break;
        }
        break;
    case 4:
        g = (u8 *)&g_GameState;
        /* step 0x15: done, back to its normal self in its own place */
        if (g[0x156] >= 0x15) {
            f_ReleaseActorModelParts(a);
            PhamLoad(a);
            f_StartActorSkeletalAnimation(a, D_80142108, 4);
            a[0x46] = rand();
            S16_AT(a, 0x58) = 0;
            S16_AT(a, 0x54) = 0;
            S16_AT(a, 0x56) = a[0x46] << 4;
            S16_AT(a, 0x2E) = D_8013E240[(a[3] - 4) * 3];
            S16_AT(a, 0x32) = D_8013E240[(a[3] - 4) * 3 + 1];
            S16_AT(a, 0x36) = D_8013E240[(a[3] - 4) * 3 + 2];
            a[0x5E] = 1;
            a[5] = 0;
            break;
        }
        /* Each step of the pham makes it faster. */
        if (S16_AT(a, 0x60) != g[0x156]) {
            S16_AT(a, 0x60) = g[0x156];
            S16_AT(a, 0x62) += 0x20;
        }
        if (a[0xBE] != 0) {
            S16_AT(a, 0x44) = -S16_AT(a, 0x62);
        } else {
            S16_AT(a, 0x44) = S16_AT(a, 0x62);
        }
        /* run and jump */
        switch (a[6]) {
        case 0: /* on the ground */
            f_AdvanceActorAlongVelocity(a, 1);
            if (--S16_AT(a, 0x42) == 0) {
                if (S16_AT(a, 0x4A) == 0) {
                    PhamJump(a, -0x1E00, 0x5FF);
                    a[6]++;
                } else {
                    a[6] = 2;
                }
            }
            break;
        case 1: /* It turns in the air, half of them each way. */
            {
                s32 w = S16_AT(a, 0x58);
                s32 t;

                if (a[3] & 1) {
                    t = w - 0xC0;
                } else {
                    t = w + 0x100;
                }
                S16_AT(a, 0x58) = t;
            }
        case 2: /* landed */
            if (S16_AT(a, 0x4A) == 0) {
                S16_AT(a, 0x58) = 0;
                S16_AT(a, 0x42) = a[3] * 16 + (rand() & 0x1F);
                a[6] = 0;
            }
            break;
        }
        if (PhamFall(a)) {
            f_StartActorSkeletalAnimationBlend(a, D_80142108, 1, 4);
        }
        flip = 0;
        /* the ends of the room: turn round */
        if (a[0xBE] == 0) {
            if (S16_AT(a, 0x36) >= 0x45ED) {
                flip = S16_AT(a, 0x36) = 0x45D8;
                S16_AT(a, 0x2E) = 0x2DAC;
            }
        } else {
            if (S16_AT(a, 0x36) < 0x4330) {
                flip = S16_AT(a, 0x36) = 0x4362;
                S16_AT(a, 0x2E) = 0x2F51;
            }
        }
        if (flip != 0) {
            PhamTurn(a);
        }
        {
        u8 *g2 = (u8 *)&g_GameState;

        /* until step 0x12: puffs, turns and jumps at random */
        if (g2[0x156] < 0x12) {
            if (--S16_AT(a, 0x40) <= 0) {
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
                S16_AT(a, 0x40) = (rand() & 7) + 0x10;
                if ((rand() & 3) == 0 && flip == 0) {
                    PhamTurn(a);
                }
                if (S16_AT(a, 0x4A) == 0 && (rand() & 2) == 0) {
                    PhamJump(a, -0x1E00, 0x5FF);
                }
            }
        }
        }
        break;
    }
}

typedef struct { s32 x, y, z; } Pos8011D70C;
static inline s32 Fall8011D70C(Actor *actor, u16 y)
{
    if (actor->velY != 0) {
        POS_Y(actor) += actor->velY << 8;
        actor->velY += actor->unk50;
        if (actor->velY == 0) {
            actor->velY++;
        }
        switch (actor->subStep) {
        case 0:
            if (actor->velY >= 0) {
                actor->unk50 /= 4;
                actor->subStep++;
            }
            break;
        case 1:
            if ((s16)y <= actor->y) {
                actor->unk50 = 0;
                actor->velY = 0;
                POS_Y(actor) = (s16)y << 16;
                return 1;
            }
            break;
        }
    }
    return 0;
}
/* Updates a delivered interior Kujara's idle behavior, choosing pauses, random yaw changes, hop effects,
 * vertical motion, and a return to its table-defined resting height. */
void f_UpdateInteriorKujaraIdleBehavior(u8 *a)
{
    Pos8011D70C pos;
    u8 *e;
    s32 v;

    if (f_TestAndQueueActorForRender(a) == 0) {
        return;
    }
    switch (a[5]) {
    case 0:
        if (!(rand() & 1)) {
            if (rand() & 0xE) {
                f_StartActorSkeletalAnimation(a, D_80142108, 4);
                a[0x46] = rand();
                a[0x47] = (rand() & 0x3F) + 0x40;
                a[5] = 2;
            } else {
                v = -0x2000 - (rand() & 0x3FF);
                f_PlaySoundEffect(0x8A, 0, -0x14);
                f_StartActorSkeletalAnimation(a, D_80142108, 3);
                S16_AT(a, 0x50) = 0x380;
                S16_AT(a, 0x4A) = v;
                a[7] = 0;
                a[5] = 3;
            }
        } else {
            pos = *(Pos8011D70C *)(a + 0x2C);
            ((u16 *)&pos)[3] -= 0x20;
            e = f_SpawnTransientEffectAtFixedPosition(0x60A, &pos, -0x14);
            if (e != 0) {
                e[0x28] |= 0x80;
            }
            f_StartActorSkeletalAnimation(a, D_80142108, 4);
            S16_AT(a, 0x40) = (rand() & 0x1F) + 0x20;
            a[5]++;
        }
        break;
    case 1:
        if (--S16_AT(a, 0x40) < 0) {
            a[5] = 0;
        }
        break;
    case 2:
        if (f_StepActorYawTowardAngle(a, a[0x46] << 4, a[0x47]) != 0) {
            a[5] = 0;
        }
        break;
    case 3:
        if (Fall8011D70C(a, D_8013E240[(a[3] - 4) * 3 + 1]) != 0) {
            f_StartActorSkeletalAnimation(a, D_80142108, 4);
            S16_AT(a, 0x32) = D_8013E240[(a[3] - 4) * 3 + 1];
            a[5] = 0;
        }
        break;
    }
}

extern u8 D_8013E210[];
/* Moves one delivered Kujara through the interior arrival path, updates its visual state, increments the
 * delivered count and indexed delivery bit, then returns the actor to its ordinary behavior. */
void f_RunKujaraDeliveryArrivalSequence(Actor *actor) {
    s32 i;
    s32 m;
    s32 t;
    u8 *g;
    u8 *w;
    u8 *q;
    f_TestAndQueueActorForRender(actor);
    switch (actor->subState) {
    case 0: /* jumps into the machine */
        S16_AT(actor, 0x56) = 0x690;
        actor->rotZ = 0;
        actor->rotX = 0;
        actor->velX = rcos(0x690);
        actor->velZ = -rsin(0x690);
        actor->speed = 0x58;
        actor->velY = -0x800;
        actor->unk50 = 0xE0;
        f_PlaySoundEffect(0x8A, 0, -0x14);
        f_StartActorSkeletalAnimationBlend(actor, D_80142108, 3, 4);
        actor->subState++;
    case 1:
        f_AdvanceActorAlongVelocity(actor, 1);
        if (actor->z < 0x4289) {
            actor->x = 0x3193;
            actor->z = 0x4288;
            actor->subState = 2;
        }
    case 2: /* lands */
        POS_Y(actor) += actor->velY << 8;
        AS_U16(actor->velY) += AS_U16(actor->unk50);
        if (actor->y < -0x2F8E) {
            break;
        }
        for (i = 0; i < actor->partCount; i++) {
            PTR_AT((u8 *)actor + i * 4, 0xC0)[0x3F] = 5;
        }
        actor->renderMode = 4;
        actor->y = -0x2F8E;
        actor->velY = -0x1300;
        actor->unk50 = 0xE0;
        f_PlaySoundEffect(0x8A, 0, -0x14);
        actor->subState = 3;
        break;
    case 3: /* the second jump */
        f_AdvanceActorAlongVelocity(actor, 1);
        if (actor->z < 0x4223) {
            actor->x = 0x30CC;
            actor->z = 0x4222;
            actor->subState = 4;
        }
    case 4: /* in; then walks to its place */
        POS_Y(actor) += actor->velY << 8;
        AS_U16(actor->velY) += AS_U16(actor->unk50);
        if (actor->velY < 0) {
            break;
        }
        if (actor->y < -0x2FEE) {
            break;
        }
        f_StartActorSkeletalAnimationBlend(actor, D_80142108, 1, 4);
        actor->y = -0x2FEE;
        f_LoadActorScript(actor, D_8013E210);
        actor->unk64 = 0x1800;
        actor->unk66 = 2;
        actor->unk6A = 0x89;
        actor->unk68 = 0;
        actor->subState = 5;
        break;
    case 5: /* to the middle, then to its own wheel */
    case 6:
        if (!(g_FrameCounter_u16 & 7)) {
            f_PlaySoundEffect(0x89, 0, -0x14);
        }
        if (f_RunScriptedActorInterpolatedMovementCommand(actor) != 0) {
            if (actor->subState == 5) {
                S16_AT(actor, 0x56) = 0xA81;
                f_LoadActorScript(actor, D_8013E1F8 + (D_800BF9C4 >> 4) * 8);
                actor->unk64 = 0x1800;
                actor->unk66 = 2;
                actor->unk68 = 0;
                actor->unk6A = 0x89;
            }
            actor->subState++;
        }
        break;
    case 7: /* turn round and stay */
        if (f_StepActorYawTowardAngle(actor, 0xE83, 0xC0) != 0) {
            actor->renderMode = 0;
            f_StartActorSkeletalAnimationBlend(actor, D_80142108, 0, 4);
            g = (u8 *)&g_GameState;
            t = actor->subtype;
            /* one more delivered: its bit and the number in the high half */
            actor->subtype = (g[0x154] >> 4) + 6;
            g[0x154] = (g[0x154] + 0x10) | (1 << t);
            w = g_SceneState;
            *(s32 *)(w + 0x48) = (*(s32 *)(w + 0x48) & ~(1 << t)) | 0x40;
            actor->behaviour = 0;
            actor->subState = 0;
        }
        break;
    }
}

s32 f_InitializeKujaraActor(Actor *p, s32 f);
/* Lifecycle shared by the five Kujara actors placed in the interior delivery scene. Dispatches mode-specific
 * behavior while inside and retires them after leaving the interior. */
void f_UpdateInteriorKujaraActor(Actor *actor)
{
    u8 *g;

    switch (actor->state) {
    case 0:
        if (f_InitializeKujaraActor(actor, 0) == 0) {
            break;
        }
        if (g_EventStaticExplosion == 0xFF) {
            f_ReleaseActorModelParts(actor);
            g = g_FileTable;
            if (f_InitializeMultiPartActorModel(actor, 5, *(s32 *)(g + 0x78), D_8013BA3C) == 0) {
                AS_S32(actor->resource) = *(s32 *)(g + 0x80);
            }
            f_StartActorSkeletalAnimation(actor, D_80142108, 4);
            actor->animation = rand();
            actor->rotZ = 0;
            actor->rotX = 0;
            actor->rotY = actor->animation << 4;
            actor->x = D_8013E240[(actor->subtype - 4) * 3];
            actor->y = D_8013E240[(actor->subtype - 4) * 3 + 1];
            actor->z = D_8013E240[(actor->subtype - 4) * 3 + 2];
            actor->behaviour = 1;
        } else {
            actor->behaviour = 0;
            actor->rotY = 0xE83;
        }
        actor->state++;
        break;
    case 1:
        if (g_InsideWeaponlessInterior == 0) {
            actor->state = 3;
            break;
        }
        switch (actor->behaviour) {
        case 0:
            f_UpdateKujaraPhamArrivalBehavior(actor);
            break;
        case 1:
            f_UpdateInteriorKujaraIdleBehavior(actor);
            break;
        case 2:
            f_RunKujaraDeliveryArrivalSequence(actor);
            break;
        }
        if (actor->active != 0) {
            f_AdvanceActorSkeletalAnimation(actor);
            f_UpdateActorScaledOffsetModelTransforms(actor);
        }
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

extern s16 g_ScratchVectorA[];
extern s16 g_ScratchVectorB[];
extern u8 *D_800E7F44;
static inline s32 e000_appr(Actor *actor, s32 target, s16 *p, s32 lim, s32 sh)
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
            f_AdvanceActorSkeletalAnimation(actor);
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
s32 f_PullKujaraToHoldPoint(Actor *actor) {
    s16 *q = g_ScratchVectorA;
    s16 *v;
    s16 *w;
    u8 *p;
    s32 n;
    q[2] = 0;
    g_ScratchVectorA[0] = 0;
    if (actor->unkBF == 0) {
        p = D_800E7F44;
        q[1] = -0x78;
    } else {
        p = *(u8 **)(AS_S32(actor->linked) + 0xC0);
        q[1] = -0x32;
    }
    f_CopyMatrixRotation(D_800E7F44 + 0x18, (u8 *)actor->matrix);
    v = g_ScratchVectorA;
    w = g_ScratchVectorB;
    f_TransformPointByModelPart(p, v, w);
    g_ScratchVectorB[0] = (S32_AT(p, 0x2C) + g_ScratchVectorB[0]) >> 1;
    w[1] = (S32_AT(p, 0x30) + w[1] + v[1]) >> 1;
    w[2] = (S32_AT(p, 0x34) + w[2]) >> 1;
    if (w[1] < actor->y) {
        actor->y = w[1];
    }
    do {
        n = e000_appr(actor, (u16)g_ScratchVectorB[0], (s16 *)((u8 *)&actor->x), 0x28, 2);
        n += e000_appr(actor, (u16)g_ScratchVectorB[1], (s16 *)((u8 *)&actor->y), 0x18, 3);
        n += e000_appr(actor, (u16)g_ScratchVectorB[2], (s16 *)((u8 *)&actor->z), 0x28, 2);
    } while (0);
    if (n / 3 == 0) {
        f_SetActorAnimationIfChanged(actor, 3, 4);
    } else {
        f_SetActorAnimationIfChanged(actor, 0, 4);
    }
    ApplyMatrix((u8 *)actor->matrix, (u8 *)&actor->unk88, (u8 *)&actor->matrixT[0]);
    actor->matrixT[0] += actor->x;
    actor->matrixT[1] += actor->y;
    actor->matrixT[2] += actor->z;
    f_UpdateActorScaledPartTransforms(actor);
    return n;
}

extern u8 g_Tomba_active;
void f_UpdateInteriorKujaraActor();
void f_PullKujaraFromBlockWithTomba(Actor *actor)
{
    u8 *g;
    u32 w;
    s32 n;
    s32 i;

    if ((actor->active = g_Tomba_active)) {
        f_QueueClass2Or9ActorForRender();
    }
    f_PullKujaraToHoldPoint(actor);
    g = g_SceneState;
    if (g[0x31] != 0 || *(s8 *)(g + 5) != 0) {
        u8 v;
        actor->flags = 3;
        v = g_TombaZone;
        actor->behaviour = 2;
        actor->subState = 0;
        actor->zone = v;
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
        if (actor->unkBF == n) {
            u8 *h = g_SceneState;
            *(u32 *)(h + 0x48) = (*(u32 *)(h + 0x48) & ~0x10) | 0x20;
            VOIDP_AT(actor, 0x1C) = f_UpdateInteriorKujaraActor;
            actor->state = 1;
            actor->subState = 0;
            actor->behaviour = 2;
        }
    }
}

extern u8 g_Tomba_facing;
/* f_SetKujaraForwardSpeed, inlined */
static inline void f_SetKujaraForwardSpeed_inl(Actor *actor, s16 arg1) {
    if (actor->mirrored == 0) {
        actor->speed = arg1;
        return;
    }
    actor->speed = (s16) -arg1;
}
/* f_AlignKujaraToGround, inlined */
static inline void f_AlignKujaraToGround_inl(Actor *actor, s32 a1)
{
    if (actor->mirrored == 0) {
        actor->rotY = g_GroundYaw;
        if (a1) {
            actor->rotZ = g_GroundPitch;
        }
    } else {
        actor->rotY = (g_GroundYaw + 0x800) & 0xFFF;
        if (a1) {
            actor->rotZ = (0x1000 - g_GroundPitch) & 0xFFF;
        }
    }
}
static inline void e4c4_face(Actor *actor)
{
    if (actor->mirrored == 0) {
        u16 x = g_GroundYaw;
        u16 y = g_GroundPitch;
        actor->rotY = x;
        actor->rotZ = y;
    } else {
        actor->rotY = (g_GroundYaw + 0x800) & 0xFFF;
        actor->rotZ = (0x1000 - g_GroundPitch) & 0xFFF;
    }
}
void f_UpdateReturnedKujaraFall(Actor *actor) {
    s32 st;
    if (actor->onGround & 1) {
        actor->onGround = (actor->onGround & 0xFE) | 0x80;
    }
    f_TestAndQueueActorForRender(actor);
    st = actor->subState;
    switch (st) {
    case 0:
        actor->zone = g_TombaZone;
        if (g_WarpRequested != 0) {
            actor->mirrored = 1 - g_Tomba_facing;
        } else {
            actor->mirrored = (actor->subtype + rand()) & 1;
        }
        f_ResolveActorAreaPlanePositionAndDirection(actor);
        f_AlignKujaraToGround_inl(actor, 0);
        actor->rotZ = 0;
        f_SetKujaraForwardSpeed_inl(actor, actor->subtype * 0x480 + 0x980);
        actor->unk50 = 0x380;
        actor->timer = 0;
        actor->velY = (actor->subtype << 10) - 0x2400;
        f_PlaySoundEffect(0x8A, 0, -0x14);
        f_SetActorAnimationIfChanged(actor, 3, 4);
        actor->onGround = 0;
        actor->contactSide = 0;
        actor->subState++;
        break;
    case 1:
        actor->timer += 2;
        if (actor->timer >= 0x258) {
            actor->state = 3;
        }
        actor->velY += actor->unk50;
        if (actor->velY >= 0x2800) {
            actor->velY = 0x2800;
        }
        POS_Y(actor) += actor->velY << 8;
        f_AddActorToContactList(actor);
        if (!(actor->onGround & 0x80)) {
            f_ResolveActorAreaPlanePosition(actor);
            if (f_ProbeActorTerrainAlongFacing(actor, 0, (s16)(actor->height - actor->heightOffset)) == st) {
                actor->onGround |= 0x40;
            }
        }
        if ((S32_AT(actor, 0x28) & 0xC000) && actor->velY > 0) {
            f_ApplyTerrainProfileOrientationToActor(actor);
            e4c4_face(actor);
            f_SetKujaraForwardSpeed_inl(actor, abs(actor->speed));
            actor->velY = -0x3400 - (rand() & 0x4FF);
        }
        if ((actor->contactSide & 3) || f_ResolveActorFacingTerrainContact(actor, (s16)(actor->radius + 0x1E), 0)) {
            actor->mirrored = 1 - actor->mirrored;
            f_AlignKujaraToGround_inl(actor, 0);
            actor->rotZ = 0;
            f_SetKujaraForwardSpeed_inl(actor, abs(actor->speed));
        }
        f_AdvanceActorAlongVelocity(actor, 1);
        break;
    }
    f_UpdateActorScaledOffsetModelTransforms(actor);
    actor->onGround = 0;
    actor->contactSide = 0;
}

/* Lifecycle of a Kujara to be delivered: waits for Tomba, joins the line he carries, and is given in. */
void f_UpdateKujaraFromBlockActor(Actor *actor) {
    s32 one = 1;
    s32 t;
    switch (actor->state) {
    case 0:
        S32_AT(actor, 0x7C) = (s32)D_80142108;
        actor->radius = 0x60;
        actor->width = 0xC0;
        actor->heightOffset = 0x40;
        actor->flags = one;
        actor->height = 0xA0;
        actor->state++;
        break;
    case 1: /* free */
        switch (actor->behaviour) {
        case 0:
            if (g_InsideWeaponlessInterior == 0) {
                f_TestAndQueueActorForRender(actor);
                /* It falls to the ground. */
                if (f_QueueActorWhenInTombaZone(actor) != 0) {
                    if (!(actor->onGround & 0x80)) {
                        actor->y += 0x10;
                        f_ResolveActorAreaPlanePosition(actor);
                        if (f_ProbeActorTerrainAlongFacing(actor, 0, (s16)(actor->height - actor->heightOffset)) == one) {
                            actor->onGround |= 0x40;
                        }
                    }
                    if (actor->onGround == 0) {
                        f_SetActorAnimationIfChanged(actor, 3, 4);
                    } else {
                        f_SetActorAnimationIfChanged(actor, 0, 4);
                    }
                }
            }
            f_UpdateActorScaledOffsetModelTransforms(actor);
            actor->onGround = 0;
            actor->contactSide = 0;
            break;
        case 1: /* carried */
            f_PullKujaraFromBlockWithTomba(actor);
            break;
        case 2: /* being given */
            f_UpdateReturnedKujaraFall(actor);
            break;
        }
        if (actor->active != 0) {
            f_AdvanceActorSkeletalAnimation(actor);
        }
        break;
    case 2: /* grabbed */
        t = actor->subState;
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
            g = g_SceneState;
            actor->renderKind = 0xF;
            AS_S32(actor->linked) = S32_AT(g, 0x5C);
            S32_AT(g, 0x5C) = (s32)actor;
            actor->unkBF = 0;
            g3 = g_SceneState;
            /* how many are before it */
            for (b = 1; i < 3; i++) {
                if (S32_AT(g3, 0x48) & (b << i)) {
                    actor->unkBF++;
                }
            }
            g2 = g_SceneState;
            k = 1;
            S32_AT(g2, 0x48) |= k << actor->subtype;
            S32_AT(actor, 0x7C) = (s32)D_80142108;
            f_SetActorAnimation(actor, 0, 0);
            actor->behaviour = k;
            actor->subState = 0;
            actor->state = k;
            f_QueueResourceMessage(0x39, 0x42);
        }
        goto l3;
    l1: /* thrown */
        if (actor->step == 0) {
            actor->step = t;
            f_PlaySoundEffect(0x8B, 0, -0x28);
        }
    l2:
        f_UpdateActorScaledOffsetModelTransforms(actor);
    l3:
        actor->active = g_Tomba_active;
        if (actor->active != 0) {
            f_AdvanceActorSkeletalAnimation(actor);
            f_QueueClass2Or9ActorForRender(actor);
        }
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

extern u8 D_8013B9EC[];
/* Initializes the shared multipart Kujara model, animation resources, collision bounds, facing, and runtime
 * flags. The optional mode applies the area transform used by returned outdoor Kujaras. */
s32 f_InitializeKujaraActor(Actor *actor, s32 f)
{
    u8 *s = g_FileTable;

    if (f_InitializeMultiPartActorModel(actor, 5, *(s32 *)(s + 0x70), D_8013B9EC) != 0) {
        return 0;
    }
    AS_S32(actor->resource) = *(s32 *)(s + 0x80);
    PTR_AT(actor, 0x7C) = D_80142108;
    f_SetActorAnimation(actor, 0, 0);
    if (f) {
        f_ResolveActorAreaPlanePositionAndDirection(actor);
    }
    actor->flags = 1;
    actor->radius = 0x60;
    actor->width = 0xC0;
    actor->heightOffset = 0x40;
    actor->rotZ = 0;
    actor->rotX = 0;
    actor->height = 0xA0;
    actor->mirrored = 0;
    actor->onGround = 0;
    actor->contactSide = 0;
    actor->rotY = actor->unk60;
    return 1;
}

u8 f_DropKujaraToGround(Actor *actor, s32 k)
{
    if (!(actor->onGround & 0x80)) {
        if (k) {
            actor->y += 0x10;
        }
        f_ResolveActorAreaPlanePosition(actor);
        if (f_ProbeActorTerrainAlongFacing(actor, 0, (s16)(actor->height - actor->heightOffset)) != 1) {
            return 0;
        }
        actor->onGround |= 0x40;
    }
    return actor->onGround;
}

extern s32 f_QueueActorWhenInTombaZone();
extern s32 f_ProbeActorTerrainAlongFacing();
void f_UpdateKujaraWaiting(Actor *actor) {
    if (g_InsideWeaponlessInterior == 0) {
        f_TestAndQueueActorForRender(actor);
        if (f_QueueActorWhenInTombaZone(actor) != 0) {
            if (!(actor->onGround & 0x80)) {
                actor->y += 0x10;
                f_ResolveActorAreaPlanePosition(actor);
                if (f_ProbeActorTerrainAlongFacing(actor, 0, (s16)(actor->height - actor->heightOffset)) == 1) {
                    actor->onGround |= 0x40;
                }
            }
            if (actor->onGround == 0) {
                f_SetActorAnimationIfChanged(actor, 3, 4);
            } else {
                f_SetActorAnimationIfChanged(actor, 0, 4);
            }
        }
    }
    f_UpdateActorScaledOffsetModelTransforms(actor);
    actor->onGround = 0;
    actor->contactSide = 0;
}

s32 f_ApproachKujaraCoordinate(Actor *actor, s32 target, s16 *p, s32 fast)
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
            f_AdvanceActorSkeletalAnimation(actor);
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

void f_SetKujaraForwardSpeed(void *arg0, s16 arg1) {
    if (U8_AT(arg0, 0xBE) == 0) {
        S16_AT(arg0, 0x44) = arg1;
        return;
    }
    S16_AT(arg0, 0x44) = (s16) -arg1;
}

void f_AlignKujaraToGround(u8 *p, s32 a1)
{
    if (p[0xBE] == 0) {
        *(s16 *)(p + 0x56) = g_GroundYaw;
        if (a1) {
            *(s16 *)(p + 0x58) = g_GroundPitch;
        }
    } else {
        *(s16 *)(p + 0x56) = (g_GroundYaw + 0x800) & 0xFFF;
        if (a1) {
            *(s16 *)(p + 0x58) = (0x1000 - g_GroundPitch) & 0xFFF;
        }
    }
}

void f_UpdateKujaraBeforeWashing(Actor *actor) {
    u8 *g = g_SceneState;
    s32 z;
    s32 t;
    if (g[0xE] != 0) {
        return;
    }
    f_TestAndQueueActorForRender(actor);
    if (f_QueueActorWhenInTombaZone(actor) && actor->active != 0 && g[1] == 0 && g_ScriptedInteractionMode == 0) {
        switch (actor->subState) {
        case 0:
            actor->unk64 = 0;
            f_UpdateWashingKujaraDash(actor);
            break;
        case 1:
            actor->unk64 = 1;
            f_UpdateWashingKujaraDash(actor);
            break;
        case 2:
            actor->unk64 = 0;
            f_UpdateWashingKujaraSpinJump(actor);
            break;
        case 3:
            actor->unk64 = 1;
            f_UpdateWashingKujaraSpinJump(actor);
            break;
        case 4:
            actor->unk64 = 0;
            f_UpdateWashingKujaraLongJump(actor);
            break;
        case 5:
            actor->unk64 = 1;
            f_UpdateWashingKujaraLongJump(actor);
            break;
        case 6:
            actor->unk64 = 0;
            f_UpdateWashingKujaraHoverJump(actor);
            break;
        case 7:
            actor->unk64 = 1;
            f_UpdateWashingKujaraHoverJump(actor);
            break;
        case 8:
            f_UpdateWashingKujaraHighJump(actor);
            break;
        case 9:
            f_UpdateWashingKujaraAnimation9(actor);
            break;
        case 10:
            f_UpdateWashingKujaraWait(actor);
            break;
        case 11:
            f_DoNothing(actor);
            break;
        }
    }
    t = actor->zone;
    if (t == 1) {
        if (actor->z < 0x2D6E) {
            actor->z = 0x2D6E;
            actor->unk66 = 1;
        }
    } else if (t == 8) {
        z = actor->z;
        if (z > 0x2630) {
            actor->z = 0x2630;
            actor->unk66 = 1;
        } else if (z < 0x1D5F) {
            actor->z = 0x1D5F;
            actor->unk66 = 1;
        }
    } else if (t == 6) {
        z = actor->z;
        if (z > 0x2760) {
            actor->z = 0x2760;
            actor->unk66 = 1;
        } else if (z < 0x1E91) {
            actor->z = 0x1E91;
            actor->unk66 = 1;
        }
    }
    f_SnapActorToTerrainAlongFacing(actor, 0, (s16)-actor->heightOffset);
    if (actor->active != 0) {
        f_AdvanceActorSkeletalAnimation(actor);
        f_UpdateActorScaledOffsetModelTransforms(actor);
        if (U16_AT(AS_S32(actor->sequence), 2) == 1 && !(g_FrameCounter_u16 & 7)) {
            f_PlaySoundEffect(6, 0x1E, -0x28);
        }
    }
    actor->onGround = 0;
    actor->contactSide = 0;
}

void f_UpdateKujaraHeldByTomba(Actor *actor) {
    u8 *g;
    u8 *g2;
    s32 i, n, m, one;
    u8 t;
    actor->active = g_Tomba_active;
    if (actor->active != 0) {
        f_AdvanceActorSkeletalAnimation(actor);
        f_QueueClass2Or9ActorForRender(actor);
    }
    f_PullKujaraToHoldPoint(actor);
    g = g_SceneState;
    if (g[0x31] != 0 || ((s8 *)g)[5] != 0) {
        S32_AT(g, 0x48) = 0;
        actor->flags = 3;
        t = g_TombaZone;
        actor->behaviour = 2;
        actor->subState = 0;
        actor->zone = t;
        return;
    }
    switch (actor->step) {
    case 0:
        m = S32_AT(g, 0x48);
        if (m & 0x10) {
            n = 0;
            for (i = 0, one = 1; i < 3; i++) {
                if (m & (one << i)) {
                    n++;
                }
            }
            n--;
            if (actor->unkBF == n) {
                u8 *g2 = g_SceneState;
                S32_AT(g2, 0x48) &= ~0x10;
                S32_AT(g2, 0x48) &= ~(1 << actor->subtype);
                g_GameState_u8Array_2[0x1DD] |= 1 << actor->subtype;
                f_StartTombaScriptedAnimation(g_Tomba, 0x72, 4);
                actor->step++;
            }
            {
                s32 k = 0x7FFFFFFF;
                u8 *g3 = g_SceneState;
                S32_AT(g3, 0x48) &= k;
            }
        }
        break;
    case 1:
        if (g[6] != 0) {
            actor->subState = 0;
            actor->step = 0;
            actor->behaviour = 3;
        }
        break;
    }
}

extern u8 g_TombaCutsceneControl;
void f_UpdateKujaraWashingScene(u8 *a) {
    s32 st;
    s32 v;
    Tomba *tomba;
    a[1] = 1;
    f_QueueClass2Or9ActorForRender(a);
    f_AdvanceActorSkeletalAnimation(a);
    st = a[5];
    switch (st) {
    case 0:
        S16_AT(a, 0x56) = 0xA82;
        S16_AT(a, 0x58) = 0;
        f_StartTombaScriptedAnimation(g_Tomba, 0x73, 4);
        a[5]++;
    case 1:
        if (g_TombaCutsceneControl != 0) {
            D_800BF9EB = 1;
            a[5]++;
        }
        goto tail;
    case 2:
        switch (D_800BF9EB) {
        case 2:
            f_SetActorAnimation(a, 2, 0);
            D_800BF9EB = 3;
        case 3:
            if (!(g_FrameCounter_u16 & 7)) {
                f_PlaySoundEffect(0x16, -8, 0);
            }
            if (!(g_FrameCounter_u16 & 0x1F)) {
                f_SpawnFlaggedTransientEffectAtFixedPosition(0x616, a + 0x2C, -0xA);
            }
            break;
        case 4:
            f_SetActorAnimation(a, 3, 0);
            D_800BF9EB = 5;
            S16_AT(a, 0x40) = 0;
            a[0x47] = 4;
        case 5:
            if (!(g_FrameCounter_u16 & 7)) {
                f_PlaySoundEffect(0x16, -8, 0);
            }
            if (++S16_AT(a, 0x40) >= 0x10) {
                if ((s8)a[0x47] < 0) {
                    D_800BF9EB = 6;
                } else {
                    {
                        s32 i = a[0x47];
                        u8 *q = a + i * 4;
                        f_SetActorPartModel(S32_AT(q, 0xC0), 0x1D, i);
                    }
                    S16_AT(a, 0x40) = 0;
                    a[0x47]--;
                }
            }
        case 6:
            if (!(g_FrameCounter_u16 & 0xF)) {
                f_SpawnFlaggedTransientEffectAtFixedPosition(0x616, a + 0x2C, -0xA);
            }
            f_AdvanceActorSkeletalAnimation(a);
            break;
        case 7:
            S16_AT(a, 0x56) = ratan2(-(s16)(0x48FD - U16_AT(a, 0x36)), (s16)(0x2E9D - U16_AT(a, 0x2E)));
            S16_AT(a, 0x48) = rcos(S16_AT(a, 0x56)) >> 4;
            S16_AT(a, 0x4C) = -rsin(S16_AT(a, 0x56)) >> 4;
            S16_AT(a, 0x4A) = -0x1800;
            S16_AT(a, 0x44) = 0x1400;
            f_PlaySoundEffect(0x8A, 0, -0x14);
            a[6] = 0;
            a[5] = 3;
            break;
        }
    tail:
        tomba = g_Tomba;
        f_PositionActorFromModelParts(a, 0, AS_S32(tomba->parts[7]), AS_S32(tomba->parts[4]), 0);
        U16_AT(a, 0x2E) += rcos(tomba->rotY) >> 5;
        U16_AT(a, 0x36) += -rsin(tomba->rotY) >> 5;
        U16_AT(a, 0x32) -= 0x20;
        break;
    case 3:
        S32_AT(a, 0x30) += S16_AT(a, 0x4A) << 8;
        S32_AT(a, 0x2C) += S16_AT(a, 0x48) * S16_AT(a, 0x44);
        S32_AT(a, 0x34) += S16_AT(a, 0x4C) * S16_AT(a, 0x44);
        S16_AT(a, 0x4A) += 0x380;
        if (S16_AT(a, 0x4A) > 0x1800) {
            S16_AT(a, 0x4A) = 0x1800;
        }
        if (S16_AT(a, 0x32) >= -0x2F8E) {
            S16_AT(a, 0x32) = -0x2F8E;
            S16_AT(a, 0x4A) = (rand() & 0x1FFF) - 0x3800;
            f_PlaySoundEffect(0x8A, 0, -0x14);
        }
        if (S16_AT(a, 0x2E) < 0x2E9E) {
            f_SpawnReturnedKujaraInteriorActor(a, a[3] + 0x34);
            D_800BF9EB = 8;
            a[4] = st;
        }
        break;
    }
    f_UpdateActorScaledOffsetModelTransforms(a);
}

/* Lifecycle shared by the three returned/sheared Kujara placements, dispatching behavior modes, animations,
 * interaction messages, and pickup-related state transitions. */
void f_UpdateReturnedKujaraActor(Actor *actor) {
    s32 r;

    switch (actor->state) {
    case 0:
        if (f_InitializeKujaraActor(actor, 1) == 0) {
            break;
        }
        actor->subtype -= 10;
        /* which one of the three */
        switch (actor->subtype) {
        case 0:
            actor->x = 0x3D80;
            actor->y = -0x250C;
            actor->z = 0x304C;
            actor->zone = 1;
            break;
        case 1:
            actor->x = 0x3A80;
            actor->y = -0x244C;
            actor->z = 0x238D;
            actor->zone = 8;
            break;
        case 2:
            actor->x = 0x33C0;
            actor->y = -0x2F8C;
            actor->z = 0x24EB;
            actor->zone = 6;
            break;
        }
        S32_AT(actor, 0x7C) = (s32)D_80142108;
        actor->flags = 1;
        actor->radius = 0x60;
        actor->width = 0xC0;
        actor->heightOffset = 0x40;
        actor->height = 0xA0;
        actor->behaviour = 0;
        actor->tintCode = 3;
        actor->state++;
        actor->subState = f_PickWashingKujaraAction(actor);
        actor->unk66 = 0;
        actor->unk68 = 0;
        actor->unk6A = 0;
        break;
    case 1: /* free: walks, follows Tomba, or is given back */
        switch (actor->behaviour) {
        case 0:
            f_UpdateKujaraBeforeWashing(actor);
            break;
        case 1:
            f_UpdateKujaraHeldByTomba(actor);
            break;
        case 2:
            f_UpdateReturnedKujaraFall(actor);
            f_AdvanceActorSkeletalAnimation(actor);
            break;
        case 3:
            f_UpdateKujaraWashingScene(actor);
            break;
        }
        break;
    case 2: /* grabbed or hit */
        switch (actor->subState) {
        case 0:
        case 4:
        case 5:
        case 6:
            f_UpdateWashingKujaraKnockback(actor);
            r = 1;
            break;
        case 2: /* It joins the line of the ones Tomba carries. */
        case 3:
            {
            s32 i = 0;
            u8 *g;
            u8 *g2;
            u8 *g3;
            s32 b;
            s32 k;
            g = g_SceneState;
            AS_S32(actor->linked) = S32_AT(g, 0x5C);
            S32_AT(g, 0x5C) = (s32)actor;
            actor->unkBF = 0;
            g3 = g_SceneState;
            /* how many are before it */
            for (b = 1; i < 3; i++) {
                if (S32_AT(g3, 0x48) & (b << i)) {
                    actor->unkBF++;
                }
            }
            g2 = g_SceneState;
            k = 1;
            S32_AT(g2, 0x48) = S32_AT(g2, 0x48) | (k << actor->subtype) | 0x80000000;
            S32_AT(actor, 0x7C) = (s32)D_80142108;
            f_SetActorAnimation(actor, 0, 0);
            actor->behaviour = k;
            actor->subState = 0;
            actor->step = 0;
            actor->state = k;
            }
            f_QueueResourceMessage(0x39, 0x42);
            r = 1;
            break;
        case 1: /* grabbed */
            if (actor->step != 0) {
                r = 1;
                break;
            }
            actor->step = 1;
            f_PlaySoundEffect(0x8B, 0, -0x28);
            f_StartActorSkeletalAnimation(actor, D_80142108, 2);
        default:
            r = 1;
            break;
        }
        actor->active = r;
        f_QueueClass2Or9ActorForRender(actor);
        f_UpdateActorScaledOffsetModelTransforms(actor);
        f_AdvanceActorSkeletalAnimation(actor);
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

u8 *f_SpawnReturnedKujaraActor(void *a0, u8 a1)
{
    u8 *r = f_AllocateActorRecordByType(3, 2, 0);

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
void f_UpdateRanchHandWarpDialogue(Actor *actor) {
    u8 *g;
    u8 *p;
    s32 v;

    switch (actor->subState) {
    case 0:
        if (!f_TestAndQueueActorForRender(actor)) {
            return;
        }
        if (actor->hitAngle == 3) {
            f_BeginScriptedInteractionAudio(1, 1);
            f_LoadActorScript(actor, D_8013E26C);
            actor->scriptStatus = 2;
            actor->step = 0;
            actor->subState++;
        }
        break;
    case 1:
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        if (actor->scriptStatus == 0xFF) {
            switch (actor->step) {
            case 0:
                g = (u8 *)&g_GameState;
                if (g[0x5E] != 0xFF) {
                    if (!(g[0x14E] & 1)) {
                        f_UnlockWarpDestinationAndAreaDoor(5, 7);
                        g[0x14E] |= 1;
                        f_LoadActorScript(actor, D_8013E2AC);
                        actor->step = 2;
                    } else if (g[0x269] == 0) {
                        actor->dialogue = 1;
                        f_LoadActorScript(actor, D_8013E294);
                        actor->step++;
                    } else {
                        f_LoadActorScript(actor, D_8013E2DC);
                        actor->step = 3;
                    }
                } else {
                    if ((s8)g[0xC7] <= 0) {
                        if (g[0x5D] == 0xFF) {
                            if (!((*(u16 *)(g + 0x5E6) >> g_GameState.area) & 1)) {
                                actor->dialogue = 4;
                            } else {
                                actor->dialogue = 5;
                            }
                        } else {
                            actor->dialogue = 3;
                        }
                        f_LoadActorScript(actor, D_8013E294);
                    } else {
                        actor->dialogue = 5;
                        f_LoadActorScript(actor, D_8013E2C4);
                    }
                    actor->step++;
                }
                actor->scriptStatus = 2;
                break;
            case 2:
                if (D_800BFAD9 == 0) {
                    f_LoadActorScript(actor, D_800A3E38);
                    actor->step = 1;
                } else {
                    f_LoadActorScript(actor, D_8013E2DC);
                    actor->step = 3;
                }
                actor->scriptStatus = 2;
                break;
            case 3:
                p = actor->unk14;
                if (p != 0) {
                    p[4] = 3;
                }
                D_800BF860 = actor;
                f_LoadActorScript(actor, D_8013E384);
                actor->scriptStatus = 2;
                actor->step++;
                break;
            case 1:
            case 4:
                actor->subState = 0;
                break;
            }
        }
        break;
    }
    f_RunActorScriptInterpreter(actor);
    f_AdvanceActorAnimationAndStoreCompletion(actor);
}

extern u8 D_8013E40C[];
void f_UpdateRanchHandSummitDialogue(Actor *actor) {
    u8 *g;

    if (f_TestAndQueueActorForRender()) {
        f_AdvanceActorAnimationAndStoreCompletion(actor);
    }
    switch (actor->step) {
    case 0:
        if (actor->hitAngle == 3) {
            actor->step = 1;
            f_BeginScriptedInteractionAudio(1, 1);
        }
        break;
    case 1:
        actor->step = 2;
        f_InitializeActorScript(actor, D_80140F7C_u8Array, D_8013E40C);
        g = (u8 *)&g_GameState;
        if ((U16_AT(g, 0x5E6) >> g[0]) & 1) {
            actor->dialogue = 0x1D;
        } else if (g[0x2AF] != 0) {
            actor->dialogue = 0x1C;
        } else if (g[0x11] & 2) {
            actor->dialogue = 0x1B;
        } else if (g[0x11] & 1) {
            actor->dialogue = 0x1B;
        } else {
            actor->dialogue = 0x1A;
        }
        actor->scriptStatus = 1;
        break;
    case 2:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            actor->step = 0;
            f_EndScriptedInteractionAudio();
        }
        break;
    }
}

extern u8 D_8013B90C[];
extern u8 D_8013B4BC[];
extern u8 g_EventRaiseTheLadder;
u8 *f_SpawnRanchHandHeldPropActor(Actor *a0, u8 a1);
void f_UpdateRanchHandActor(Actor *actor)
{
    u8 *st;
    u8 *tbl;
    u8 *g;

    switch (actor->state) {
    case 0:
        st = (u8 *)&g_GameState;
        if (!((*(u16 *)(st + 0x5E6) >> st[0]) & 1)) {
            tbl = D_8013B4BC;
        } else {
            tbl = D_8013B90C;
        }
        g = g_FileTable;
        if (f_InitializeMultiPartActorModel(actor, 0xF, *(s32 *)(g + 0x5C), tbl) != 0) {
            break;
        }
        AS_S32(actor->resource) = *(s32 *)(g + 0x38);
        actor->flags = 9;
        actor->radius = 0x5A;
        actor->width = 0xB4;
        actor->heightOffset = 0x90;
        actor->height = 0x120;
        actor->renderKind = 0;
        actor->hitAngle = 0;
        actor->onGround = 0;
        actor->rotZ = 0;
        actor->rotY = 0;
        actor->rotX = 0;
        actor->state++;
        actor->renderKind = (actor->renderKind & 0xC0) | 0x80;
        switch (actor->subtype) {
        case 0:
            f_InitializeActorScript(actor, D_80140F7C_u8Array, D_800A3D18);
            POS_X(actor) = 0x36060000;
            POS_Y(actor) = 0xD0350000;
            POS_Z(actor) = 0x38180000;
            actor->rotY = 0x280;
            actor->restAnimation = 0;
            if (g_EventRaiseTheLadder != 0xFF) {
                AS_VOIDP(actor->unk14) = f_SpawnRanchHandHeldPropActor(actor, 0);
            }
            f_SetActorAnimation(actor, actor->restAnimation, 0);
            break;
        case 1:
            f_StartActorSkeletalAnimation(actor, D_80140F7C_u8Array, 0);
            break;
        }
        break;
    case 1:
        switch (actor->subtype) {
        case 0:
            f_UpdateRanchHandWarpDialogue(actor);
            break;
        case 1:
            f_UpdateRanchHandSummitDialogue(actor);
            break;
        }
        if (actor->active != 0) {
            f_UpdateActorScaledOffsetModelTransforms(actor);
        }
        actor->hitAngle = 0;
        break;
    case 2:
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

extern u8 D_800BF9BA;
void f_UpdateBreakableWithQuestPickupActor(Actor *actor)
{
    u8 v;
    u8 *e;
    u8 *g;

    switch (actor->state) {
    case 0:
        v = D_800BF9BA;
        if (!(v & 1)) {
            PTR_AT(actor, 0x10) = f_SpawnKujaraSummitQuestPickupActor(actor, 0);
        } else {
            if (!(v & 2)) {
                e = f_SpawnKujaraSummitQuestPickupActor(actor, 1);
                *(s16 *)(e + 0x2E) = actor->x;
                *(s16 *)(e + 0x32) = actor->y;
                *(s16 *)(e + 0x36) = actor->z;
            }
            actor->state = 3;
            break;
        }
        if (f_InitializeSinglePartActorModel(actor, 0xC, 0x5B) != 0) {
            break;
        }
        actor->flags = 1;
        actor->radius = 0x40;
        actor->height = 0x80;
        actor->heightOffset = 0x80;
        actor->width = 0x80;
        actor->onGround = 0;
        actor->rotX = 0;
        actor->rotZ = 0;
        actor->state++;
        f_PlaceActorOnTerrainSurface(actor, actor->height - actor->heightOffset, 0, 0);
        break;
    case 2:
        switch (actor->subState) {
        case 2:
        case 3:
            actor->rotZ += 0x200;
            actor->y += 0x20;
            f_ResolveActorAreaPlanePosition(actor);
            if (f_ProbeActorTerrainAlongFacing(actor, 0, (s16)(AS_U16(actor->height) - AS_U16(actor->heightOffset)))) {
                (PTR_AT(actor, 0x10))[0x5E]++;
                f_SpawnEffectTemplateInstances(*(s32 *)(actor->parts[0] + 0x40), POS(actor), 0x800, 0x18);
                actor->state = 3;
                g = (u8 *)&g_GameState;
                g[0x14A] |= 1;
                f_PlaySoundEffect(0x83, 8, 0);
            }
            break;
        }
    case 1:
        f_TestAndQueueActorForRender(actor);
        f_UpdateActorUnscaledModelTransforms(actor);
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

extern u8 g_EventHolyPedestal;
extern u8 D_8013E530[];
extern u8 D_8013E5F0[];
extern u8 D_8013E638[];
s32 f_UpdateIceBlockAndSculptureQuestState1_3(Actor *actor)
{
    switch (actor->step) {
    case 0:
        actor->step++;
        f_StartActorSkeletalAnimation(actor, D_80140F7C_u8Array, 0x17);
        actor->rotY = -0x200;
        break;
    case 1:
        if (actor->hitAngle == 3) {
            actor->step++;
            f_BeginScriptedInteractionAudio(1, 1);
        }
        break;
    case 2:
        actor->step++;
        f_InitializeActorScript(actor, D_80140F7C_u8Array, D_8013E530);
        actor->scriptStatus = 1;
        break;
    case 3:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            actor->step++;
            if (g_EventHolyPedestal == 0) {
                f_InitializeActorScript(actor, D_80140F7C_u8Array, D_8013E5F0);
            } else {
                f_InitializeActorScript(actor, D_80140F7C_u8Array, D_8013E638);
            }
            actor->scriptStatus = 1;
        }
        break;
    case 4:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            actor->step = 0;
            f_EndScriptedInteractionAudio();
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
static inline s32 IceSeqA(Actor *actor)
{
    switch (actor->step) {
    case 0:
        actor->step++;
        break;
    case 1:
        if (actor->hitAngle == 3) {
            actor->step++;
            f_BeginScriptedInteractionAudio(1, 1);
        }
        break;
    case 2:
        actor->step++;
        f_InitializeActorScript(actor, D_80140F7C_u8Array, D_8013E474);
        actor->scriptStatus = 1;
        break;
    case 3:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            actor->step = 0;
            f_EndScriptedInteractionAudio();
            return 1;
        }
        break;
    }
    return 0;
}
static inline s32 IceSeqB(Actor *actor)
{
    switch (actor->step) {
    case 0:
        if (actor->hitAngle == 3) {
            actor->step++;
            f_BeginScriptedInteractionAudio(1, 1);
        }
        break;
    case 1:
        actor->step++;
        f_InitializeActorScript(actor, D_80140F7C_u8Array, D_8013E6F8);
        actor->scriptStatus = 1;
        break;
    case 2:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            actor->step = 0;
            f_EndScriptedInteractionAudio();
            return 1;
        }
        break;
    }
    return 0;
}
/* Large multipart quest actor selected by Kujara purification and IceBlockAndSculptureProgress, with Holy
 * Pedestal script branches, presentation audio, and cleanup. */
void f_UpdateIceBlockAndSculptureQuestActor(Actor *actor)
{
    u8 *g;
    s32 r;
    u32 n;

    switch (actor->state) {
    case 0: /* the model: before or after purifying the area */
        if (!(g_PurifiedAreas & 0x20)) {
            r = f_InitializeMultiPartActorModel(actor, 0x10, g_FileTableEntry15, D_8013B5B4);
        } else {
            r = f_InitializeMultiPartActorModel(actor, 0x10, g_FileTableEntry15, D_8013B724);
        }
        if (r != 0) {
            break;
        }
        AS_S32(actor->resource) = g_FileTableEntry14;
        actor->flags = 9;
        actor->radius = 0xAA;
        actor->width = 0x154;
        actor->heightOffset = 0x80;
        actor->height = 0x100;
        actor->hitAngle = 0;
        actor->onGround = 0;
        /* g[0x155] = the step of the quest decides where it starts */
        actor->rotX = 0;
        actor->rotZ = 0;
        actor->state++;
        g = (u8 *)&g_GameState;
        n = g[0x155];
        /* finished */
        if (n >= 7) {
            if (g[0xB8] == 0xFF) {
                actor->subState = 7;
            } else {
                actor->subState = 6;
            }
            actor->rotY = 0;
            f_StartActorSkeletalAnimation(actor, D_80140F7C_u8Array, 3);
        } else if (n == 5) {
            /* the sculpture is done */
            if (g[0xB8] == 0) {
                actor->subState = 4;
            } else {
                actor->subState = 5;
            }
            actor->rotY = 0;
            f_StartActorSkeletalAnimation(actor, D_80140F7C_u8Array, 3);
        } else if (n == 4) {
            /* the ice is in its place */
            actor->subState = 3;
            actor->rotY = -0x200;
            f_StartActorSkeletalAnimation(actor, D_80140F7C_u8Array, 0x17);
        } else if (n == 3) {
            actor->subState = 2;
            actor->rotY = -0x200;
            f_StartActorSkeletalAnimation(actor, D_80140F7C_u8Array, 0x17);
        } else if (n == 2) {
            actor->subState = 1;
            actor->rotY = -0x200;
            f_StartActorSkeletalAnimation(actor, D_80140F7C_u8Array, 0x19);
        } else {
            /* not started */
            actor->subState = 0;
            actor->rotY = 0;
            f_StartActorSkeletalAnimation(actor, D_80140F7C_u8Array, 3);
        }
        break;
    case 1:
        switch (actor->subState) {
        case 0: /* first talk; the quest starts when its step is 2 */
            switch (actor->step) {
            case 0:
                if (actor->hitAngle == 3) {
                    actor->step++;
                    f_BeginScriptedInteractionAudio(1, 1);
                } else if (D_800BF9C5 == 2) {
                    actor->rotY = -0x200;
                    actor->subState++;
                    f_StartActorSkeletalAnimation(actor, D_80140F7C_u8Array, 0x19);
                }
                break;
            case 1:
                actor->step++;
                f_InitializeActorScript(actor, D_80140F7C_u8Array, D_8013E454);
                actor->scriptStatus = 1;
                break;
            case 2:
                f_RunActorScriptInterpreter(actor);
                if (actor->scriptStatus == 0xFF) {
                    actor->step = 0;
                    f_EndScriptedInteractionAudio();
                }
                break;
            }
            break;
        case 1: /* he sees the ice arrive */
            if (IceSeqA(actor)) {
                actor->subState++;
            }
            break;
        case 2: /* what to do with the ice */
            switch (actor->step) {
            case 0:
                actor->step++;
                f_StartActorSkeletalAnimation(actor, D_80140F7C_u8Array, 0x17);
                actor->rotY = -0xC8;
                break;
            case 1:
                if (actor->hitAngle == 3) {
                    actor->step++;
                    f_BeginScriptedInteractionAudio(1, 1);
                }
                break;
            case 2:
                actor->step++;
                f_InitializeActorScript(actor, D_80140F7C_u8Array, D_8013E51C);
                actor->scriptStatus = 1;
                break;
            case 3:
                f_RunActorScriptInterpreter(actor);
                if (actor->scriptStatus == 0xFF) {
                    actor->step = 0;
                    f_EndScriptedInteractionAudio();
                }
                break;
            }
            break;
        case 3: /* working on it; then the Holy Pedestal, if its event is running */
            if (f_UpdateIceBlockAndSculptureQuestState1_3(actor) != 0) {
                if (g_EventHolyPedestal == 0) {
                    actor->subState = 4;
                } else {
                    actor->subState = 6;
                }
            }
            break;
        case 4: /* while the pedestal has no sculpture */
            switch (actor->step) {
            case 0:
                if (actor->hitAngle == 3) {
                    actor->step++;
                    f_BeginScriptedInteractionAudio(1, 1);
                }
                break;
            case 1:
                actor->step++;
                f_InitializeActorScript(actor, D_80140F7C_u8Array, D_8013E618);
                actor->scriptStatus = 1;
                break;
            case 2:
                f_RunActorScriptInterpreter(actor);
                if (actor->scriptStatus == 0xFF) {
                    actor->step = 0;
                    f_EndScriptedInteractionAudio();
                }
                break;
            }
            break;
        case 5: /* he sees the sculpture */
            if (IceSeqB(actor)) {
                actor->subState++;
            }
            break;
        case 6: /* after that: two last talks */
            switch (actor->step) {
            case 0:
                if (actor->hitAngle == 3) {
                    actor->step++;
                    f_BeginScriptedInteractionAudio(1, 1);
                }
                break;
            case 1:
                actor->step++;
                f_InitializeActorScript(actor, D_80140F7C_u8Array, D_8013E738);
                actor->scriptStatus = 1;
                break;
            case 2:
                f_RunActorScriptInterpreter(actor);
                if (actor->scriptStatus == 0xFF) {
                    actor->step = 0;
                    f_EndScriptedInteractionAudio();
                }
                break;
            }
            break;
        case 7:
            switch (actor->step) {
            case 0:
                if (actor->hitAngle == 3) {
                    actor->step++;
                    f_BeginScriptedInteractionAudio(1, 1);
                }
                break;
            case 1:
                actor->step++;
                f_InitializeActorScript(actor, D_80140F7C_u8Array, D_8013E778);
                actor->scriptStatus = 1;
                break;
            case 2:
                f_RunActorScriptInterpreter(actor);
                if (actor->scriptStatus == 0xFF) {
                    actor->step = 0;
                    f_EndScriptedInteractionAudio();
                }
                break;
            }
            break;
        }
        actor->active = 1;
        f_QueueClass2Or9ActorForRender(actor);
        f_AdvanceActorAnimationAndStoreCompletion(actor);
        f_UpdateActorScaledOffsetModelTransforms(actor);
        /* small pieces fly while he works */
        if (S16_AT(actor->sequence, 2) != 0 && (g_FrameCounter_u16 & 0x1F) == 0) {
            f_SpawnWashingShedMechanismActorType1(actor);
        }
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

s32 f_RunIceSculptureConversation0(Actor *actor)
{
    s32 s = actor->step;

    switch (s) {
    case 0:
        if (actor->hitAngle == 3) {
            actor->step = 1;
            f_BeginScriptedInteractionAudio(1, 1);
            return 0;
        }
        if (D_800BF9C5 != 2) {
            return 0;
        }
        actor->rotY = -0x200;
        actor->subState++;
        f_StartActorSkeletalAnimation(actor, D_80140F7C_u8Array, 0x19);
        return 0;
    case 1:
        actor->step = 2;
        f_InitializeActorScript(actor, D_80140F7C_u8Array, D_8013E454);
        actor->scriptStatus = s;
        break;
    case 2:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus != 0xFF) {
            return 0;
        }
        actor->step = 0;
        f_EndScriptedInteractionAudio();
        return 1;
    }
    return 0;
}

s32 f_RunIceSculptureConversation1(Actor *actor)
{
    switch (actor->step) {
    case 0:
        actor->step = 1;
        break;
    case 1:
        if (actor->hitAngle != 3) {
            return 0;
        }
        actor->step = 2;
        f_BeginScriptedInteractionAudio(1, 1);
        return 0;
    case 2:
        actor->step++;
        f_InitializeActorScript(actor, D_80140F7C_u8Array, D_8013E474);
        actor->scriptStatus = 1;
        break;
    case 3:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus != 0xFF) {
            return 0;
        }
        actor->step = 0;
        f_EndScriptedInteractionAudio();
        return 1;
    }
    return 0;
}

s32 f_RunIceSculptureConversation2(Actor *actor)
{
    switch (actor->step) {
    case 0:
        actor->step = 1;
        f_StartActorSkeletalAnimation(actor, D_80140F7C_u8Array, 0x17);
        actor->rotY = -0xC8;
        break;
    case 1:
        if (actor->hitAngle != 3) {
            return 0;
        }
        actor->step = 2;
        f_BeginScriptedInteractionAudio(1, 1);
        return 0;
    case 2:
        actor->step++;
        f_InitializeActorScript(actor, D_80140F7C_u8Array, D_8013E51C);
        actor->scriptStatus = 1;
        break;
    case 3:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus != 0xFF) {
            return 0;
        }
        actor->step = 0;
        f_EndScriptedInteractionAudio();
        return 1;
    }
    return 0;
}

/* When Tomba talks to the actor: runs its dialogue script once. Returns 1 when it ends. */
s32 f_RunActorDialogueOnTalk(Actor *actor)
{
    switch (actor->step) {
    case 0:
        if (actor->hitAngle == 3) {
            actor->step++;
            f_BeginScriptedInteractionAudio(1, 1);
        }
        return 0;
    case 1:
        actor->step = 2;
        f_InitializeActorScript(actor, D_80140F7C_u8Array, D_8013E618);
        actor->scriptStatus = 1;
        break;
    case 2:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            actor->step = 0;
            f_EndScriptedInteractionAudio();
            return 1;
        }
        return 0;
    default:
        return 0;
    }
    return 0;
}

typedef struct { s16 x, y, w, h; } ClutRect;
typedef struct { s16 m[3][3]; s16 pad; s32 t[3]; } AreaMatrix;
typedef struct { s16 x, y, z, pad; } AreaSVec;
typedef struct { u8 pad[0x28]; AreaMatrix m; } AreaScratchD0;
/* When Tomba talks to the actor: runs its dialogue script once. Returns 1 when it ends. */
s32 f_RunActorDialogueOnTalk2(Actor *actor) {
    switch (actor->step) {
    case 0:
        if (actor->hitAngle == 3) {
            actor->step = 1;
            f_BeginScriptedInteractionAudio(1, 1);
        }
        break;
    case 1:
        actor->step = 2;
        f_InitializeActorScript(actor, D_80140F7C_u8Array, D_8013E6F8);
        actor->scriptStatus = 1;
        break;
    case 2:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            actor->step = 0;
            f_EndScriptedInteractionAudio();
            return 1;
        }
        break;
    }
    return 0;
}

/* When Tomba talks to the actor: runs its dialogue script once. Returns 1 when it ends. */
s32 f_RunActorDialogueOnTalk3(Actor *actor) {
    switch (actor->step) {
    case 0:
        if (actor->hitAngle == 3) {
            actor->step = 1;
            f_BeginScriptedInteractionAudio(1, 1);
        }
        break;
    case 1:
        actor->step = 2;
        f_InitializeActorScript(actor, D_80140F7C_u8Array, D_8013E738);
        actor->scriptStatus = 1;
        break;
    case 2:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            actor->step = 0;
            f_EndScriptedInteractionAudio();
            return 1;
        }
        break;
    }
    return 0;
}

/* When Tomba talks to the actor: runs its dialogue script once. Returns 1 when it ends. */
s32 f_RunActorDialogueOnTalk4(Actor *actor) {
    switch (actor->step) {
    case 0:
        if (actor->hitAngle == 3) {
            actor->step = 1;
            f_BeginScriptedInteractionAudio(1, 1);
        }
        break;
    case 1:
        actor->step = 2;
        f_InitializeActorScript(actor, D_80140F7C_u8Array, D_8013E778);
        actor->scriptStatus = 1;
        break;
    case 2:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            actor->step = 0;
            f_EndScriptedInteractionAudio();
            return 1;
        }
        break;
    }
    return 0;
}

extern u8 g_MinigameMenu;
extern s32 f_SpawnMovementHintActor();
extern u8 *f_SpawnWashingShedMinigameMechanismActor(Actor *a0, u8 a1);
extern s32 f_UpdateKujaraWashingRetryMenu(void);
/* Runs the timed Kujara washing minigame sequence: spawns and retires hint/mechanism actors, handles the
 * countdown and sound cadence, opens the minigame menu, and records completion or restart state. */
s32 f_RunKujaraWashingMinigameSequence(Tomba *tomba)
{
    Actor *a = tomba;
    u8 *g;
    u8 *w;
    u8 *w2;
    u8 *va;
    u8 *vb;
    u8 *vc;
    u32 tm;
    s32 q;
    s32 r;

    tomba = g_Tomba;
    /* Tomba can't leave the room by this side. */
    if (tomba->zone == 0xC && tomba->z < 0x4298) {
        tomba->z = 0x4298;
    }
    switch (a->subStep) {
    case 0: /* the sign that explains it */
        a->unk14 = (u8 *)f_SpawnMovementHintActor(0x1F, 2);
        if (a->unk14 == 0) {
            break;
        }
        a->timer = 0x5A;
        a->subStep++;
        break;
    case 1: /* a second and a half */
        a->timer--;
        if (a->timer != 0) {
            break;
        }
        va = a->unk14;
        if (va[4] < 2) {
            va[4] = 2;
        }
        a->subStep++;
        a->unk14 = f_SpawnWashingShedMinigameMechanismActor(a, 2);
        break;
    case 2: /* when he is ready: the next sign */
        if (tomba->state != 1) {
            break;
        }
        a->timer = 0x1E;
        a->subStep++;
        vb = a->unk14;
        if (vb != 0) {
            vb[4] = 3;
        }
        a->unk14 = f_SpawnWashingShedMinigameMechanismActor(a, 3);
        break;
    case 3:
        if (a->timer != 0) {
            a->timer--;
            if (a->timer == 0) {
                vc = a->unk14;
                if (vc != 0) {
                    vc[4] = 3;
                }
                a->subStep++;
            }
        }
    case 4: /* g[0x159] = the Kujaras washed; the time left is at scene + 0x50 */
        g = (u8 *)&g_GameState;
        /* all: finished */
        if (g[0x159] == 0xFF) {
            g[0x153] = 1;
            f_SpawnWashingShedMinigameMechanismActor(a, 0);
            a->timer = 0x78;
            a->subStep++;
            break;
        }
        w = g_SceneState;
        /* stopped in menus and cutscenes */
        if (w[0x39] != 0) {
            break;
        }
        if (tomba->unk61 != 0) {
            break;
        }
        if (g_ScriptedInteractionMode != 0) {
            break;
        }
        tm = *(u32 *)(w + 0x50);
        /* the last ten seconds: a sound each half second, another one for the last ones */
        if (tm <= 300) {
            if (tm % 30 == 0) {
                q = tm / 30;
                if (q == 0) {
                    /* no time left */
                    if (tm == 0) {
                        f_PlaySoundEffect(0x92, 0, 0);
                        g[0x153] = 2;
                        f_SpawnWashingShedMinigameMechanismActor(a, 1);
                        g_ScriptedInteractionMode = 2;
                        a->timer = 0x5A;
                        a->subStep++;
                        break;
                    }
                } else if (q < 4) {
                    f_PlaySoundEffect(0x12, 0x1E, 0x1E);
                } else {
                    f_PlaySoundEffect(0x12, 0x14, 0x1E);
                }
            }
        }
        w2 = g_SceneState;
        (*(s32 *)(w2 + 0x50))--;
        break;
    case 5: /* a moment */
        a->timer--;
        if (a->timer != 0) {
            break;
        }
        /* 1 = won */
        if (g_MinigameMenu == 1) {
            a->subStep++;
        } else {
            a->subStep = 8;
            g_SceneState[0] = 0;
            g_SceneState[7] = 2;
            a->timer = 0x1C;
        }
        break;
    case 6: /* out */
        a->subStep++;
        f_ExitKujaraWashingMinigame();
        break;
    case 8: /* lost: fade out, then ask to try again */
        a->timer--;
        if (a->timer != 0) {
            break;
        }
        a->subStep++;
        g_SceneState[7] |= 0x80;
        break;
    case 9:
        r = f_UpdateKujaraWashingRetryMenu();
        if (r == 0) {
            break;
        }
        a->subStep++;
        /* again */
        if (r == 1) {
            f_RestartKujaraWashingMinigame();
            g_GameState.pad1[0x152] = 0x80;
            g_GameState.pad1[0x158] = 0;
        } else {
            f_ExitKujaraWashingMinigame();
            g_GameState.pad1[0x152] = 2;
            g_GameState.pad1[0x158] = 0;
        }
        break;
    case 7:
    case 10:
        break;
    }
}

extern u8 g_KujaraWashingCameraMovementScript[];
extern u8 g_KujaraWashingLowLevelAdvanceIntroScript[];
extern u8 g_KujaraWashingLowLevelAdvanceFollowupScript[];
extern u8 g_KujaraWashingHighLevelAdvanceIntroScript[];
extern u8 g_KujaraWashingHighLevelAdvanceFollowupScript[];
/* Advances the washing level up to nine, selects low- or high-level expert scripts, focuses the camera, and
 * runs the corresponding level-progress dialogue. */
void f_RunKujaraWashingLevelAdvanceDialogue(Tomba *tomba)
{
    switch (tomba->step) {
    case 0:
        if (g_InteriorTransitionGate == 0) {
            tomba->step++;
            f_BeginScriptedInteractionAudio(1, 1);
            if (g_GameState.pad1[0x159] < 9) {
                g_GameState.pad1[0x159]++;
            }
        }
        break;
    case 1:
        tomba->step++;
        if (g_KujaraWashingLevel < 3) {
            f_InitializeActorScript(tomba, D_80140F7C_u8Array, g_KujaraWashingLowLevelAdvanceIntroScript);
        } else {
            f_InitializeActorScript(tomba, D_80140F7C_u8Array, g_KujaraWashingHighLevelAdvanceIntroScript);
        }
        tomba->scriptStatus = 1;
        break;
    case 2:
        f_RunActorScriptInterpreter(tomba);
        if (tomba->scriptStatus == 0xFF) {
            g_CameraState_mode = 8;
            f_SetCameraFocusPosition(POS(tomba));
            tomba->step++;
            f_InitializeActorScript(tomba, D_80140F7C_u8Array, g_KujaraWashingCameraMovementScript);
            tomba->scriptStatus = 1;
        }
        break;
    case 3:
        f_SetCameraFocusPosition(POS(tomba));
        f_RunActorScriptInterpreter(tomba);
        if (tomba->scriptStatus == 0xFF) {
            tomba->step++;
            if (g_GameState.pad1[0x159] < 3) {
                f_InitializeActorScript(tomba, D_80140F7C_u8Array, g_KujaraWashingLowLevelAdvanceFollowupScript);
                if (g_GameState.pad1[0x159] == 1) {
                    tomba->dialogue = 4;
                } else {
                    tomba->dialogue = 5;
                }
            } else {
                f_InitializeActorScript(tomba, D_80140F7C_u8Array, g_KujaraWashingHighLevelAdvanceFollowupScript);
                if (g_GameState.pad1[0x159] < 9) {
                    tomba->dialogue = 4;
                } else {
                    tomba->dialogue = 5;
                }
            }
            tomba->scriptStatus = 1;
        }
        break;
    case 4:
        f_RunActorScriptInterpreter(tomba);
        if (tomba->scriptStatus == 0xFF) {
            tomba->step++;
            f_EndScriptedInteractionAudio();
        }
        break;
    }
}

extern u8 g_EventAKujaraWashingExpert;
extern u8 g_KujaraWashingLowLevelResultIntroScript[];
extern u8 g_KujaraWashingLowLevelResultFollowupScript[];
extern u8 g_KujaraWashingHighLevelResultIntroScript[];
extern u8 g_KujaraWashingHighLevelResultFollowupScript[];
/* Runs the post-round washing result dialogue. Script and presentation variants depend on the current level;
 * completion routes either to ordinary expert state or event-complete state. */
void f_RunKujaraWashingResultDialogue(Tomba *tomba)
{

    switch (tomba->step) {
    case 0:
        if (g_InteriorTransitionGate == 0) {
            s32 one = 1;
            tomba->step += one;
            f_BeginScriptedInteractionAudio(one, one);
        }
        break;
    case 1:
        tomba->step++;
        if (g_GameState.pad1[0x159] < 3) {
            f_InitializeActorScript(tomba, D_80140F7C_u8Array, g_KujaraWashingLowLevelResultIntroScript);
            if (g_GameState.pad1[0x159] < 2) {
                tomba->dialogue = 0xB;
            } else {
                tomba->dialogue = 0xD;
            }
        } else {
            f_InitializeActorScript(tomba, D_80140F7C_u8Array, g_KujaraWashingHighLevelResultIntroScript);
            if (g_GameState.pad1[0x159] < 9) {
                tomba->dialogue = 0xA;
            } else {
                tomba->dialogue = 0xC;
            }
        }
        tomba->scriptStatus = 1;
        break;
    case 2:
        f_RunActorScriptInterpreter(tomba);
        if (tomba->scriptStatus == 0xFF) {
            g_CameraState_mode = 8;
            f_SetCameraFocusPosition(POS(tomba));
            tomba->step++;
            f_InitializeActorScript(tomba, D_80140F7C_u8Array, g_KujaraWashingCameraMovementScript);
            tomba->scriptStatus = 1;
        }
        break;
    case 3:
        f_RunActorScriptInterpreter(tomba);
        if (tomba->scriptStatus == 0xFF) {
            tomba->step++;
            if (g_GameState.pad1[0x159] < 3) {
                f_InitializeActorScript(tomba, D_80140F7C_u8Array, g_KujaraWashingLowLevelResultFollowupScript);
                if (g_GameState.pad1[0x159] < 2) {
                    tomba->dialogue = 0xC;
                } else {
                    tomba->dialogue = 0xE;
                }
            } else {
                f_InitializeActorScript(tomba, D_80140F7C_u8Array, g_KujaraWashingHighLevelResultFollowupScript);
                if (g_GameState.pad1[0x159] < 9) {
                    tomba->dialogue = 0xB;
                } else {
                    tomba->dialogue = 0xD;
                }
            }
            tomba->scriptStatus = 1;
        } else {
            f_SetCameraFocusPosition(POS(tomba));
        }
        break;
    case 4:
        f_RunActorScriptInterpreter(tomba);
        if (tomba->scriptStatus == 0xFF) {
            f_EndScriptedInteractionAudio();
            if (g_EventAKujaraWashingExpert == 0xFF) {
                tomba->subState = 9;
            } else {
                tomba->subState = 3;
            }
            tomba->step = 0;
        }
        break;
    }
}

extern u8 D_800BFB02;
extern M2C_UNK D_8013EAC0;
extern M2C_UNK D_80140F7C;
/* Runs the washing expert's Large Fuse prompt. It advances the wash-progress counter, selects the
 * missing/present fuse branch, and delays before routing into The Washing Machine Fuse dialogue. */
void f_RunKujaraWashingExpertFusePrompt(Tomba *tomba) {
    u16 temp_v0;
    u8 temp_v1;

    temp_v1 = tomba->step;
    switch (temp_v1) {                              /* irregular */
    case 0:
        if (g_InteriorTransitionGate == 0) {
            tomba->step = 1U;
            f_BeginScriptedInteractionAudio(1, 1);
            if ((u8) g_GameState.pad1[0x159] < 9U) {
                g_GameState.pad1[0x159] += 1;
            }
            g_GameState.pad1[0x152] = 0;
            return;
        }
        return;
    case 1:
        tomba->step = 2U;
        f_InitializeActorScript(tomba, &D_80140F7C, &D_8013EAC0);
        tomba->scriptStatus = 1U;
        return;
    case 2:
        f_RunActorScriptInterpreter(tomba);
        if (tomba->scriptStatus == 0xFF) {
            if (D_800BFB02 == 0) {
                tomba->subState = 6;
                tomba->step = 0U;
                f_EndScriptedInteractionAudio();
                return;
            }
            tomba->timer = 0x3CU;
            tomba->step = (u8) (tomba->step + 1);
            return;
        }
        break;
    case 3:
        temp_v0 = tomba->timer - 1;
        tomba->timer = temp_v0;
        if ((temp_v0 << 0x10) == 0) {
            tomba->subState = 6;
            tomba->step = 1U;
        }
        break;
    }
}

extern u8 g_EventTheWashingMachineFuse;
extern u8 g_WashTheKujaraStartScript[];
extern u8 g_KujaraWashingPreMinigameScript[];
extern u8 g_KujaraWashingFuseInstallScript[];
extern u8 g_KujaraWashingMissingFuseScript[];
extern u8 g_KujaraWashingExpertStartScript[];
extern u8 g_KujaraWashingExpertCompletionRewardScript[];
extern u8 g_KujaraWashingExpertCompletedDialogueScript[];
extern u8 g_KujaraWashingExpertPostRewardDialogueScript[];
extern u8 g_KujaraWashingExpertFinalDialogueScript[];
/* Routes the washing expert's interaction phases across ordinary dialogue, wash-progress scripts, the washing
 * minigame, Large Fuse checks, and completed-event dialogue. */
void f_RunKujaraWashingExpertInteraction(Tomba *tomba)
{
    /* Each talk is the same: wait for Tomba, start the script, run it, end. */
    switch (tomba->subState) {
    case 0: /* Wash the Kujara! starts */
        switch (tomba->step) {
        case 0:
            if (tomba->hitAngle == 3) {
                tomba->step++;
                f_BeginScriptedInteractionAudio(1, 1);
            }
            break;
        case 1:
            tomba->step++;
            f_InitializeActorScript(tomba, D_80140F7C_u8Array, g_WashTheKujaraStartScript);
            tomba->scriptStatus = 1;
            break;
        case 2:
            f_RunActorScriptInterpreter(tomba);
            if (tomba->scriptStatus == 0xFF) {
                tomba->step++;
            }
            break;
        }
        break;
    case 1: /* between two levels */
        f_RunKujaraWashingLevelAdvanceDialogue(tomba);
        break;
    case 2: /* after a round */
        f_RunKujaraWashingResultDialogue(tomba);
        break;
    case 3: /* before playing */
        switch (tomba->step) {
        case 0:
            if (tomba->hitAngle == 3) {
                tomba->step++;
                f_BeginScriptedInteractionAudio(1, 1);
            }
            break;
        case 1:
            tomba->step++;
            f_InitializeActorScript(tomba, D_80140F7C_u8Array, g_KujaraWashingPreMinigameScript);
            tomba->scriptStatus = 1;
            break;
        case 2:
            f_RunActorScriptInterpreter(tomba);
            if (tomba->scriptStatus == 0xFF) {
                tomba->step++;
                f_EndScriptedInteractionAudio();
            }
            break;
        }
        break;
    case 4: /* the minigame */
        f_RunKujaraWashingMinigameSequence(tomba);
        break;
    case 5: /* the machine has blown its fuse */
        f_RunKujaraWashingExpertFusePrompt(tomba);
        break;
    case 6: /* waiting for the fuse */
        switch (tomba->step) {
        case 0:
            if (tomba->hitAngle == 3) {
                tomba->step++;
                f_BeginScriptedInteractionAudio(1, 1);
            }
            break;
        case 1:
            tomba->step++;
            /* D_800BFB02 = Tomba has the fuse */
            if (D_800BFB02 != 0) {
                f_InitializeActorScript(tomba, D_80140F7C_u8Array, g_KujaraWashingFuseInstallScript);
            } else {
                f_InitializeActorScript(tomba, D_80140F7C_u8Array, g_KujaraWashingMissingFuseScript);
            }
            tomba->scriptStatus = 1;
            break;
        case 2:
            f_RunActorScriptInterpreter(tomba);
            if (tomba->scriptStatus == 0xFF) {
                if (g_EventTheWashingMachineFuse == 0xFF) {
                    tomba->subState = 7;
                }
                tomba->step = 0;
                f_EndScriptedInteractionAudio();
            }
            break;
        }
        break;
    case 7: /* the fuse is in */
        switch (tomba->step) {
        case 0:
            if (tomba->hitAngle == 3) {
                tomba->step++;
                f_BeginScriptedInteractionAudio(1, 1);
            }
            break;
        case 1:
            tomba->step++;
            f_InitializeActorScript(tomba, D_80140F7C_u8Array, g_KujaraWashingExpertStartScript);
            tomba->scriptStatus = 1;
            break;
        case 2:
            f_RunActorScriptInterpreter(tomba);
            if (tomba->scriptStatus == 0xFF) {
                tomba->step++;
            }
            break;
        }
        break;
    case 8: /* a level finished: the next one */
        switch (tomba->step) {
        case 0:
            if (g_InteriorTransitionGate == 0) {
                tomba->step++;
                f_BeginScriptedInteractionAudio(1, 1);
                if (g_GameState.pad1[0x159] < 9) {
                    g_GameState.pad1[0x159]++;
                }
                g_GameState.pad1[0x152] = 0;
            }
            break;
        case 1:
            tomba->step++;
            f_InitializeActorScript(tomba, D_80140F7C_u8Array, g_KujaraWashingExpertCompletionRewardScript);
            tomba->scriptStatus = 1;
            break;
        case 2:
            f_RunActorScriptInterpreter(tomba);
            if (tomba->scriptStatus == 0xFF) {
                tomba->subState = 9;
                tomba->step = 0;
                f_EndScriptedInteractionAudio();
            }
            break;
        }
        break;
    case 9: /* all done */
        switch (tomba->step) {
        case 0:
            if (tomba->hitAngle == 3) {
                tomba->step++;
                f_BeginScriptedInteractionAudio(1, 1);
            }
            break;
        case 1:
            tomba->step++;
            f_InitializeActorScript(tomba, D_80140F7C_u8Array, g_KujaraWashingExpertCompletedDialogueScript);
            tomba->scriptStatus = 1;
            break;
        case 2:
            f_RunActorScriptInterpreter(tomba);
            if (tomba->scriptStatus == 0xFF) {
                tomba->step = 0;
                f_EndScriptedInteractionAudio();
            }
            break;
        }
        break;
    case 10: /* after the reward */
        switch (tomba->step) {
        case 0:
            if (g_InteriorTransitionGate == 0) {
                tomba->step++;
                f_BeginScriptedInteractionAudio(1, 1);
                g_MinigameMenu = 0;
            }
            break;
        case 1:
            tomba->step++;
            f_InitializeActorScript(tomba, D_80140F7C_u8Array, g_KujaraWashingExpertPostRewardDialogueScript);
            tomba->scriptStatus = 1;
            break;
        case 2:
            f_RunActorScriptInterpreter(tomba);
            if (tomba->scriptStatus == 0xFF) {
                tomba->subState = 9;
                tomba->step = 0;
                f_EndScriptedInteractionAudio();
            }
            break;
        }
        break;
    case 11: /* the last talk */
        switch (tomba->step) {
        case 0:
            if (g_InteriorTransitionGate == 0) {
                tomba->step++;
                f_BeginScriptedInteractionAudio(1, 1);
                g_MinigameMenu = 0;
            }
            break;
        case 1:
            tomba->step++;
            f_InitializeActorScript(tomba, D_80140F7C_u8Array, g_KujaraWashingExpertFinalDialogueScript);
            tomba->scriptStatus = 1;
            break;
        case 2:
            f_RunActorScriptInterpreter(tomba);
            if (tomba->scriptStatus == 0xFF) {
                tomba->subState = 9;
                tomba->step = 0;
                f_EndScriptedInteractionAudio();
            }
            break;
        }
        break;
    }
}

extern s32 g_FileTableEntry24;
extern u8 D_800BFA11;
extern u8 D_8013B534[];
extern u8 D_8013B894[];
extern u8 g_KujaraWashingShedIntroScript[];
/* Lifecycle for the washing-shed expert interaction, coordinating Wash the Kujara, The Washing Machine Fuse,
 * expert progress, minigame state, and shed-unlock cutscene state. */
void f_UpdateKujaraWashingExpertActor(Tomba *tomba)
{
    u8 *g;
    s32 r;
    s32 n;
    u8 v;

    switch (tomba->state) {
    case 0:
        /* the model: before or after purifying the area */
        if (!(g_PurifiedAreas & 0x20)) {
            r = f_InitializeMultiPartActorModel(tomba, 0xF, g_FileTableEntry24, D_8013B534);
        } else {
            r = f_InitializeMultiPartActorModel(tomba, 0xF, g_FileTableEntry24, D_8013B894);
        }
        if (r != 0) {
            break;
        }
        AS_S32(tomba->resource) = g_FileTableEntry14;
        tomba->flags = 9;
        tomba->heightOffset = 0x80;
        tomba->height = 0x100;
        tomba->renderKind = 0xF;
        tomba->hitAngle = 0;
        tomba->onGround = 0;
        tomba->state++;
        switch (tomba->subtype) {
        case 0: /* the one who waits at the shed */
            f_StartActorSkeletalAnimation(tomba, D_80140F7C_u8Array, 6);
            tomba->radius = 0x64;
            tomba->width = 0xC8;
            break;
        case 1: /* the one inside: what he says depends on the minigame (0x153) and on the events */
            g = (u8 *)&g_GameState;
            v = g[0x153];
            /* coming back from the minigame to play again */
            if (v & 0x80) {
                D_800BF858 = 0xA8C;
                tomba->subState = 4;
                tomba->x = 0x3A80;
                tomba->y = -0x2C8C;
                tomba->z = 0x41D0;
                tomba->zone = 0;
                f_PlaceActorOnTerrainSurface(tomba, (s16)(AS_U16(tomba->height) - AS_U16(tomba->heightOffset)), 0, 0);
                tomba->radius = 0x40;
                tomba->width = 0x80;
                f_StartActorSkeletalAnimation(tomba, D_80140F7C_u8Array, 1);
                break;
            }
            /* not playing */
            if (v == 0) {
                /* the washing is done: about the fuse */
                if (g[0xBE] == 0xFF) {
                    if (g[0xBF] == 0) {
                        tomba->subState = 7;
                    } else if (g[0xBF] == 0xFF) {
                        tomba->subState = 9;
                    } else {
                        tomba->subState = 3;
                    }
                } else if (g[0xBD] == 0xFF) {
                    /* the machine is without its fuse: he is somewhere else */
                    tomba->subState = 6;
                    f_StartActorSkeletalAnimation(tomba, D_80140F7C_u8Array, 0x14);
                    tomba->x = 0x3B60;
                    tomba->y = -0x2C72;
                    tomba->z = 0x46D2;
                    tomba->radius = 0x64;
                    tomba->width = 0xC8;
                    break;
                } else if (g[0xBD] == 0) {
                    tomba->subState = 0;
                } else {
                    tomba->subState = 3;
                }
                f_StartActorSkeletalAnimation(tomba, D_80140F7C_u8Array, 1);
                tomba->radius = 0x64;
                tomba->width = 0xC8;
            } else if (v == 1) {
                n = g[0x15A];
                /* level 2: the fuse blows; level 9: the last one */
                if (n == 2) {
                    tomba->subState = 5;
                } else if (n == 9) {
                    if (g[0xBF] == 0xFF) {
                        tomba->subState = 0xA;
                    } else {
                        tomba->subState = 8;
                    }
                } else {
                    tomba->subState = 1;
                }
                f_StartActorSkeletalAnimation(tomba, D_80140F7C_u8Array, 1);
                tomba->radius = 0x64;
                tomba->width = 0xC8;
            } else {
                /* after a lost round */
                if (g[0xBF] == 0xFF) {
                    tomba->subState = 0xB;
                } else {
                    tomba->subState = 2;
                }
                f_StartActorSkeletalAnimation(tomba, D_80140F7C_u8Array, 1);
                tomba->radius = 0x64;
                tomba->width = 0xC8;
            }
            break;
        }
        break;
    case 1:
        f_TestAndQueueActorForRender(tomba);
        /* the one at the shed talks once and goes in */
        switch (tomba->subtype) {
        case 0:
            switch (tomba->step) {
            case 0:
                if (tomba->hitAngle == 3) {
                    tomba->step++;
                    D_800BFA11 = 1;
                    f_BeginScriptedInteractionAudio(1, 3);
                }
                break;
            case 1:
                tomba->step++;
                f_InitializeActorScript(tomba, D_80140F7C_u8Array, g_KujaraWashingShedIntroScript);
                tomba->scriptStatus = 1;
                break;
            case 2:
                f_RunActorScriptInterpreter(tomba);
                if (tomba->scriptStatus == 0xFF) {
                    tomba->step++;
                    f_EndScriptedInteractionAudio();
                    tomba->state = 3;
                }
                break;
            }
            break;
        case 1:
            f_RunKujaraWashingExpertInteraction(tomba);
            break;
        }
        if (tomba->active != 0) {
            f_AdvanceActorAnimationAndStoreCompletion(tomba);
            f_UpdateActorScaledOffsetModelTransforms(tomba);
        }
        tomba->hitAngle = 0;
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(tomba);
        break;
    }
}

/* Standalone washing-expert phase handler for the shed intro script. It starts event 0x78, marks the
 * shed-unlock cutscene active, then retires the actor after the scripted movement. */
void f_RunKujaraWashingShedUnlockDialogue(Actor *actor)
{
    s32 s = actor->step;

    switch (s) {
    case 0:
        if (actor->hitAngle == 3) {
            actor->step = 1;
            D_800BFA11 = 1;
            f_BeginScriptedInteractionAudio(1, 3);
        }
        break;
    case 1:
        actor->step = 2;
        f_InitializeActorScript(actor, D_80140F7C_u8Array, g_KujaraWashingShedIntroScript);
        actor->scriptStatus = s;
        break;
    case 2:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            actor->step++;
            f_EndScriptedInteractionAudio();
            actor->state = 3;
        }
        break;
    }
}

extern s16 g_ScriptedButtonsHeld;
extern u16 D_1F800194;
/* Actor-script callback that closes expert dialogue, waits for the transition latch, saves HP, enters
 * minigame travel state 0x80, clears the washing target-state mask, and returns true when ready. */
s32 f_BeginKujaraWashingMinigameTravel(u8 *a) {
    Tomba *tomba = g_Tomba;
    u8 *q;
    u8 *s;
    switch (a[7]) {
    case 0:
        a[7] = 1;
        f_EndScriptedInteractionAudio();
        g_ScriptedInteractionMode = 2;
        g_InteriorTransitionGate = 2;
        g_ScriptedButtonsHeld = 0;
        tomba->subState = 0;
        tomba->step = 0;
        tomba->subStep = 0;
        break;
    case 1:
        g_ScriptedButtonsHeld = 0x20;
        if (g_InteriorTransitionGate == 0) {
            a[6]++;
            q = g_CurrentCooperativeWorker;
            S16_AT(q, 0x4C) = 6;
            S16_AT(q, 0x4E) = 0;
            s = (u8 *)&g_GameState;
            s[0x10] = 1;
            s[0x153] = 0x80;
            s[0x159] = 0;
            D_1F800194 = tomba->health;
            return 1;
        }
        break;
    default:
        return 0;
    }
    return 0;
}

/* Standalone washing-expert phase handler for the dialogue script that starts Wash the Kujara event 0x79. */
void f_RunWashTheKujaraEventStartDialogue(Actor *actor)
{
    switch (actor->step) {
    case 0:
        if (actor->hitAngle == 3) {
            actor->step++;
            f_BeginScriptedInteractionAudio(1, 1);
        }
        break;
    case 1:
        actor->step = 2;
        f_InitializeActorScript(actor, D_80140F7C_u8Array, g_WashTheKujaraStartScript);
        actor->scriptStatus = 1;
        break;
    case 2:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            actor->step++;
        }
        break;
    }
}

/* Standalone washing-expert phase handler for the pre-minigame prompt and its transition callback. */
void f_RunKujaraWashingPreMinigameDialogue(Actor *actor)
{
    switch (actor->step) {
    case 0:
        if (actor->hitAngle == 3) {
            actor->step++;
            f_BeginScriptedInteractionAudio(1, 1);
        }
        break;
    case 1:
        actor->step = 2;
        f_InitializeActorScript(actor, D_80140F7C_u8Array, g_KujaraWashingPreMinigameScript);
        actor->scriptStatus = 1;
        break;
    case 2:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            actor->step++;
            f_EndScriptedInteractionAudio();
        }
        break;
    }
}

/* Runs the missing/present Large Fuse interaction. The installed-fuse script consumes item 0x4E and completes
 * The Washing Machine Fuse event 0x7A. */
void f_RunWashingMachineFuseInteraction(Actor *actor)
{
    switch (actor->step) {
    case 0:
        if (actor->hitAngle == 3) {
            actor->step = 1;
            f_BeginScriptedInteractionAudio(1, 1);
        }
        break;
    case 1:
        actor->step = 2;
        if (D_800BFB02) {
            f_InitializeActorScript(actor, D_80140F7C_u8Array, g_KujaraWashingFuseInstallScript);
        } else {
            f_InitializeActorScript(actor, D_80140F7C_u8Array, g_KujaraWashingMissingFuseScript);
        }
        actor->scriptStatus = 1;
        break;
    case 2:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            if (g_EventTheWashingMachineFuse == 0xFF) {
                actor->subState = 7;
            }
            actor->step = 0;
            f_EndScriptedInteractionAudio();
        }
        break;
    }
}

/* Standalone washing-expert phase handler for the dialogue script that starts A Kujara Washing Expert event
 * 0x7B. */
void f_RunKujaraWashingExpertEventStartDialogue(Actor *actor)
{
    switch (actor->step) {
    case 0:
        if (actor->hitAngle == 3) {
            actor->step++;
            f_BeginScriptedInteractionAudio(1, 1);
        }
        break;
    case 1:
        actor->step = 2;
        f_InitializeActorScript(actor, D_80140F7C_u8Array, g_KujaraWashingExpertStartScript);
        actor->scriptStatus = 1;
        break;
    case 2:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            actor->step++;
        }
        break;
    }
}

/* Advances the washing level and runs the level-cap reward script. That script completes event 0x7B and
 * creates linked reward selector 0x9B before returning to completed dialogue. */
void f_RunKujaraWashingExpertCompletionReward(Actor *actor)
{
    s32 s = actor->step;
    u8 *g;

    switch (s) {
    case 0:
        if (g_InteriorTransitionGate == 0) {
            actor->step = 1;
            f_BeginScriptedInteractionAudio(1, 1);
            g = (u8 *)&g_GameState;
            if (g[0x15A] < 9) {
                g[0x15A]++;
            }
            g[0x153] = 0;
        }
        break;
    case 1:
        actor->step = 2;
        f_InitializeActorScript(actor, D_80140F7C_u8Array, g_KujaraWashingExpertCompletionRewardScript);
        actor->scriptStatus = s;
        break;
    case 2:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            actor->subState = 9;
            actor->step = 0;
            f_EndScriptedInteractionAudio();
        }
        break;
    }
}

/* Standalone washing-expert phase handler for ordinary dialogue after A Kujara Washing Expert is complete. */
void f_RunKujaraWashingExpertCompletedDialogue(Actor *actor)
{
    switch (actor->step) {
    case 0:
        if (actor->hitAngle == 3) {
            actor->step++;
            f_BeginScriptedInteractionAudio(1, 1);
        }
        break;
    case 1:
        actor->step = 2;
        f_InitializeActorScript(actor, D_80140F7C_u8Array, g_KujaraWashingExpertCompletedDialogueScript);
        actor->scriptStatus = 1;
        break;
    case 2:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            actor->step = 0;
            f_EndScriptedInteractionAudio();
        }
        break;
    }
}

/* Runs the first post-reward expert dialogue and returns the actor to the common completed-dialogue phase. */
void f_RunKujaraWashingExpertPostRewardDialogue(Actor *actor)
{
    s32 s = actor->step;

    switch (s) {
    case 0:
        if (g_InteriorTransitionGate == 0) {
            actor->step = 1;
            f_BeginScriptedInteractionAudio(1, 1);
            g_MinigameMenu = 0;
        }
        break;
    case 1:
        actor->step = 2;
        f_InitializeActorScript(actor, D_80140F7C_u8Array, g_KujaraWashingExpertPostRewardDialogueScript);
        actor->scriptStatus = s;
        break;
    case 2:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            actor->subState = 9;
            actor->step = 0;
            f_EndScriptedInteractionAudio();
        }
        break;
    }
}

/* Runs the final expert dialogue variant, clears the minigame menu state, and returns the actor to the common
 * completed-dialogue phase. */
void f_RunKujaraWashingExpertFinalDialogue(Actor *actor)
{
    s32 s = actor->step;

    switch (s) {
    case 0:
        if (g_InteriorTransitionGate == 0) {
            actor->step = 1;
            f_BeginScriptedInteractionAudio(1, 1);
            g_MinigameMenu = 0;
        }
        break;
    case 1:
        actor->step = 2;
        f_InitializeActorScript(actor, D_80140F7C_u8Array, g_KujaraWashingExpertFinalDialogueScript);
        actor->scriptStatus = s;
        break;
    case 2:
        f_RunActorScriptInterpreter(actor);
        if (actor->scriptStatus == 0xFF) {
            actor->subState = 9;
            actor->step = 0;
            f_EndScriptedInteractionAudio();
        }
        break;
    }
}

extern s32 f_ResolveActorFacingTerrainContact();
/* Moves the actor by velocity * speed, backwards when it is mirrored. */
s32 f_AdvanceActorInFacingDirection(Actor *actor, s32 n) {
    if (actor->variant == 0x2E) {
        if ((actor->contactSide & 7) == 2) {
            if (actor->mirrored != 0) {
                goto sub;
            }
            return 1;
        }
        if ((actor->contactSide & 7) == 3 && actor->mirrored == 1) {
            return 1;
        }
    }
    if (actor->mirrored == 0) {
        POS_X(actor) += actor->velX * actor->speed;
        POS_Z(actor) += actor->velZ * actor->speed;
    } else {
    sub:
        POS_X(actor) -= actor->velX * actor->speed;
        POS_Z(actor) -= actor->velZ * actor->speed;
    }
    if (n == 0) {
        POS_Y(actor) += actor->velY * abs(actor->speed);
    }
    return f_ResolveActorFacingTerrainContact(actor, (s16)(actor->radius + 0x20), 0);
}

static inline s32 chanceLow(Actor *actor) {
    s32 r = rand();
    u8 k = actor->tintCode;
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
static inline s32 chanceHigh(Actor *actor) {
    s32 r = rand();
    u8 k = actor->tintCode;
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
void f_ReplaceWashingKujaraAction(Actor *actor, u32 b, s32 c) {
    switch (c) {
    case 8:
        if (chanceLow(actor)) {
            if (b >= 2) {
                actor->unk6C = 0;
            } else {
                actor->unk6C = 1;
            }
        }
        break;
    case 9:
        if (chanceLow(actor)) {
            if (b >= 2) {
                actor->unk6C = 4;
            } else {
                actor->unk6C = 5;
            }
        }
        break;
    case 6:
        if (chanceHigh(actor)) {
            actor->unk6C = 4;
        }
        break;
    case 7:
        if (chanceHigh(actor)) {
            actor->unk6C = 5;
        }
        break;
    }
}

extern u8 D_8013EE98[];
s32 f_PickWashingKujaraAction(Actor *actor) {
    s32 k;
    s32 d;
    s32 t;
    if (actor->unk66 != 0 || actor->contactSide != 0) {
        t = actor->unk6C;
        if (t == 0 || t == 2 || t == 4 || t == 6) {
            actor->unk6C = (rand() % 4) * 2 + 1;
        } else if (t == 1 || t == 3 || t == 5 || t == 7) {
            actor->unk6C = (rand() % 4) * 2;
        } else {
            actor->unk6C = 0;
        }
        k = 2;
    } else {
        Tomba *tomba = g_Tomba;
        s16 dx = actor->x - tomba->x;
        s16 dz = actor->z - tomba->z;
        s16 dy = actor->y - tomba->y;
        d = SquareRoot0(dx * dx + dz * dz + dy * dy);
        if (d >= 0x3C1) {
            k = 3;
        } else if (d >= 0x281) {
            k = 2;
        } else if (d >= 0x141) {
            k = 1;
            if (actor->tintCode >= 0x1B) {
                k = 2;
            }
        } else {
            k = 3;
            if (actor->tintCode >= 0x1C) {
                k = 0;
            }
        }
        actor->unk6C = D_8013EE98[(rand() & 0xF) + k * 16] - 1;
    }
    f_ReplaceWashingKujaraAction(actor, k, actor->unk6C);
    return actor->unk6C;
}

extern u8 g_Tomba_zone;
/* f_FaceWashingKujaraToActor, inlined */
static inline void f_FaceWashingKujaraToActor_inl(Actor *actor, u8 *b, s32 k)
{
    s16 dx, dz;

    if (k == 0) {
        dx = *(u16 *)(b + 0x2E) - actor->x;
        dz = *(u16 *)(b + 0x36) - actor->z;
    } else {
        dx = actor->x - *(u16 *)(b + 0x2E);
        dz = actor->z - *(u16 *)(b + 0x36);
    }
    actor->mirrored = f_TestWrappedAngleSide((s16)ratan2(-dz, dx), actor->unk60, 0);
    f_ApplyActorOrientationToRotation(actor, 0);
    actor->animation = actor->mirrored;
}
/* A Kujara of the minigame runs along the ground; the higher its level (tintCode), the faster. unk64: 0 =
 * away from Tomba, 1 = towards him. */
void f_UpdateWashingKujaraDash(Actor *actor)
{
    s32 n, d, v;
    s16 m;

    switch (actor->step) {
    case 0:
        actor->step++;
        f_FaceWashingKujaraToActor_inl(actor, g_Tomba, actor->unk64);
        f_StartActorSkeletalAnimation(actor, D_80142108, 2);
        n = actor->tintCode + 1;
        /* speed and braking, by the level and the mode */
        if (n >= 0x14) {
            n = 0x13;
        }
        d = 0x22;
        d -= D_800BF85C;
        d -= n;
        v = 0x50000 / d;
        actor->speed = v;
        actor->unk4E = -(v / d);
        break;
    case 1:
        /* a puff each 8 frames */
        if (!(g_FrameCounter_u16 & 7)) {
            if (actor->zone == g_Tomba_zone) {
                f_PlaySoundEffect(0x89, 0, -0x14);
            }
            f_SpawnTransientEffectAtFixedPosition(0, POS(actor), -0x32);
        }
        m = actor->speed + actor->unk4E;
        actor->speed = m;
        /* stopped */
        if (m <= 0) {
            actor->step = 4;
            break;
        }
        /* a wall: jumps on it */
        if (f_AdvanceActorInFacingDirection(actor, 0)) {
            actor->step = 2;
            f_StartActorSkeletalAnimation(actor, D_80142108, 3);
            actor->speed = 0x400;
            actor->velY = -0x1100;
            actor->unk50 = 0x60;
        } else {
            /* still on the ground */
            actor->y += 8;
        f_ResolveActorAreaPlanePosition(actor);
        actor->onGround |= f_ProbeActorTerrainAlongFacing(actor, 0, (s16)(actor->height - actor->heightOffset));
        if (actor->onGround != 0) {
            f_ApplyTerrainProfileOrientationToActor(actor);
            if (actor->animation & 1) {
                actor->rotY = (g_GroundYaw - 0x800) & 0xFFF;
            } else {
                actor->rotY = g_GroundYaw;
            }
            {
                u16 y = g_GroundPitch;
                u16 x = g_GroundYaw;
                actor->rotZ = y;
                actor->unk60 = x;
                actor->unk62 = y;
            }
        } else {
            /* no ground: falls */
            f_ApplyAreaPlaneDirectionToActor(actor);
        }
            if (actor->onGround != 0) {
                break;
            }
            actor->step = 3;
            f_StartActorSkeletalAnimation(actor, D_80142108, 3);
            actor->speed = 0x200;
            actor->velY = -0x800;
            actor->unk50 = 0x180;
        }
        if (actor->zone == g_Tomba_zone) {
            f_PlaySoundEffect(0x8A, 0, -0x14);
        }
        break;
    case 2: /* against the wall */
        actor->unk66 = f_AdvanceActorInFacingDirection(actor, 1);
        POS_Y(actor) += actor->velY << 8;
        m = actor->velY + actor->unk50;
        actor->velY = m;
        if (m <= 0) {
            break;
        }
        actor->unk50 = 0x180;
        f_ResolveActorAreaPlanePosition(actor);
        actor->onGround |= f_ProbeActorTerrainAlongFacing(actor, 0, (s16)(actor->height - actor->heightOffset));
        if (actor->onGround != 0) {
            f_ApplyTerrainProfileOrientationToActor(actor);
            if (actor->animation & 1) {
                actor->rotY = (g_GroundYaw - 0x800) & 0xFFF;
            } else {
                actor->rotY = g_GroundYaw;
            }
            {
                u16 y = g_GroundPitch;
                u16 x = g_GroundYaw;
                actor->rotZ = y;
                actor->unk60 = x;
                actor->unk62 = y;
            }
        } else {
            f_ApplyAreaPlaneDirectionToActor(actor);
        }
        if (actor->onGround != 0) {
            actor->step = 4;
            /* down */
            if (actor->zone == g_Tomba_zone) {
                f_PlaySoundEffect(0x89, 0, -0x14);
            }
            f_SpawnTransientEffectAtFixedPosition(0, POS(actor), -0x32);
        }
        break;
    case 3: /* falling */
        actor->unk66 = f_AdvanceActorInFacingDirection(actor, 1);
        POS_Y(actor) += actor->velY << 8;
        actor->velY += actor->unk50;
        f_ResolveActorAreaPlanePosition(actor);
        actor->onGround |= f_ProbeActorTerrainAlongFacing(actor, 0, (s16)(actor->height - actor->heightOffset));
        if (actor->onGround != 0) {
            f_ApplyTerrainProfileOrientationToActor(actor);
            if (actor->animation & 1) {
                actor->rotY = (g_GroundYaw - 0x800) & 0xFFF;
            } else {
                actor->rotY = g_GroundYaw;
            }
            {
                u16 y = g_GroundPitch;
                u16 x = g_GroundYaw;
                actor->rotZ = y;
                actor->unk60 = x;
                actor->unk62 = y;
            }
        } else {
            f_ApplyAreaPlaneDirectionToActor(actor);
        }
        if (actor->onGround != 0) {
            actor->step = 4;
            if (actor->zone == g_Tomba_zone) {
                f_PlaySoundEffect(0x89, 0, -0x14);
            }
            f_SpawnTransientEffectAtFixedPosition(0, POS(actor), -0x32);
        }
        break;
    case 4: /* rest */
        actor->subState = 10;
        actor->step = 0;
        actor->speed = 0;
        break;
    }
}

void f_UpdateWashingKujaraSpinJump(Actor *actor)
{
    s32 n, d, v, t;
    s16 m;
    s32 st = actor->step;
    s32 one = 1;

    switch (st) {
    case 0:
        actor->step = one;
        f_FaceWashingKujaraToActor_inl(actor, g_Tomba, actor->unk64);
        f_StartActorSkeletalAnimation(actor, D_80142108, 3);
        n = actor->tintCode * 3 + 1;
        if (n >= 0x14) {
            n = 0x13;
        }
        v = 0x44400;
        d = 0x20;
        d -= D_800BF85C;
        d -= n;
        v = v / d;
        actor->unk6A = d;
        S16_AT(actor, 0x4A) = -v;
        m = 0x3200 / actor->unk6A;
        S16_AT(actor, 0x44) = m;
        S16_AT(actor, 0x4E) = m;
        S16_AT(actor, 0x44) = 0;
        S16_AT(actor, 0x50) = v / d;
        if (actor->zone == g_Tomba_zone) {
            f_PlaySoundEffect(0x8A, 0, -0x14);
        }
        break;
    case 1:
        POS_Y(actor) += S16_AT(actor, 0x4A) << 8;
        m = S16_AT(actor, 0x4A) + S16_AT(actor, 0x50);
        S16_AT(actor, 0x4A) = m;
        if (m >= 0) {
            actor->step++;
            S16_AT(actor, 0x50) = S16_AT(actor, 0x50) * 3;
            f_StartActorSkeletalAnimation(actor, D_80142108, 5);
            actor->timer = 0;
            actor->unkBF = 0;
        }
        break;
    case 2:
        if (!(g_FrameCounter_u16 & 3)) {
            actor->timer = (actor->timer + 1) & 3;
            f_StartActorSkeletalAnimation(actor, D_80142108, actor->timer + 5);
        }
        S16_AT(actor, 0x44) += S16_AT(actor, 0x4E);
        if (S16_AT(actor, 0x44) > S16_AT(actor, 0x4E) * 16) {
            S16_AT(actor, 0x44) = S16_AT(actor, 0x4E) * 16;
        }
        actor->unk66 = f_AdvanceActorInFacingDirection(actor, 1);
        POS_Y(actor) += S16_AT(actor, 0x4A) << 8;
        {
        u8 bf = actor->unkBF;
        if (bf == 0) {
            m = S16_AT(actor, 0x4A) + S16_AT(actor, 0x50);
            S16_AT(actor, 0x4A) = m;
            if (m > 0x1800) {
                actor->unkBF = one;
            }
        } else if (bf == one) {
            m = S16_AT(actor, 0x4A) - 0x100;
            S16_AT(actor, 0x4A) = m;
            if (m < 0x1000) {
                actor->unkBF = st;
            }
        }
        }
        f_ResolveActorAreaPlanePosition(actor);
        actor->onGround |= f_ProbeActorTerrainAlongFacing(actor, 0, (s16)(actor->height - actor->heightOffset));
        if (actor->onGround != 0) {
            f_ApplyTerrainProfileOrientationToActor(actor);
            if (actor->animation & 1) {
                actor->rotY = (g_GroundYaw - 0x800) & 0xFFF;
            } else {
                actor->rotY = g_GroundYaw;
            }
            {
                u16 y = g_GroundPitch;
                u16 x = g_GroundYaw;
                actor->rotZ = y;
                actor->unk60 = x;
                actor->unk62 = y;
            }
        } else {
            f_ApplyAreaPlaneDirectionToActor(actor);
        }
        if (actor->onGround != 0) {
            actor->subState = 10;
            actor->step = 0;
            if (actor->zone == g_Tomba_zone) {
                f_PlaySoundEffect(0x89, 0, -0x14);
            }
            f_SpawnTransientEffectAtFixedPosition(0, POS(actor), -0x32);
        }
        break;
    }
}

void f_UpdateWashingKujaraLongJump(u8 *a)
{
    s32 n, d, v, t;
    s16 m;

    switch (a[6]) {
    case 0:
        a[6] = 1;
        f_FaceWashingKujaraToActor_inl(a, g_Tomba, S16_AT(a, 0x64));
        f_StartActorSkeletalAnimation(a, D_80142108, 3);
        S16_AT(a, 0x40) = 0;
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
        S16_AT(a, 0x6A) = d;
        S16_AT(a, 0x4A) = -v;
        S16_AT(a, 0x44) = 0x15400 / S16_AT(a, 0x6A);
        S16_AT(a, 0x50) = v / d;
        if (a[0x2A] == g_Tomba_zone) {
            f_PlaySoundEffect(0x8A, 0, -0x14);
        }
        break;
    case 2:
        S16_AT(a, 0x66) = f_AdvanceActorInFacingDirection(a, 1);
        *(s32 *)(a + 0x30) += S16_AT(a, 0x4A) << 8;
        m = S16_AT(a, 0x4A) + S16_AT(a, 0x50);
        S16_AT(a, 0x4A) = m;
        if (S16_AT(a, 0x50) < m) {
            a[6]++;
            S16_AT(a, 0x50) = S16_AT(a, 0x50) * 2;
        }
        break;
    case 3:
        S16_AT(a, 0x66) = f_AdvanceActorInFacingDirection(a, 1);
        *(s32 *)(a + 0x30) += S16_AT(a, 0x4A) << 8;
        m = S16_AT(a, 0x4A) + S16_AT(a, 0x50);
        S16_AT(a, 0x4A) = m;
        if (m <= 0) {
            S16_AT(a, 0x4A) = 0x7FFF;
        }
        f_ResolveActorAreaPlanePosition(a);
        a[0x29] |= f_ProbeActorTerrainAlongFacing(a, 0, (s16)(S16_AT(a, 0x86) - S16_AT(a, 0x84)));
        if (a[0x29] != 0) {
            f_ApplyTerrainProfileOrientationToActor(a);
            if (a[0x46] & 1) {
                S16_AT(a, 0x56) = (g_GroundYaw - 0x800) & 0xFFF;
            } else {
                S16_AT(a, 0x56) = g_GroundYaw;
            }
            {
                u16 y = g_GroundPitch;
                u16 x = g_GroundYaw;
                S16_AT(a, 0x58) = y;
                S16_AT(a, 0x60) = x;
                S16_AT(a, 0x62) = y;
            }
        } else {
            f_ApplyAreaPlaneDirectionToActor(a);
        }
        if (a[0x29] != 0) {
            if (++S16_AT(a, 0x40) >= 3 || S16_AT(a, 0x66) != 0) {
                a[5] = 10;
                a[6] = 0;
            } else {
                a[6] = 1;
            }
            if (a[0x2A] == g_Tomba_zone) {
                f_PlaySoundEffect(0x89, 0, -0x14);
            }
            f_SpawnTransientEffectAtFixedPosition(0, a + 0x2C, -0x32);
        }
        break;
    }
}

void f_UpdateWashingKujaraHoverJump(u8 *a)
{
    s32 n, d, v, t;
    s16 m;

    switch (a[6]) {
    case 0:
        a[6] = 1;
        f_FaceWashingKujaraToActor_inl(a, g_Tomba, S16_AT(a, 0x64));
        f_StartActorSkeletalAnimation(a, D_80142108, 3);
        n = a[0x1B] * 3 + 1;
        if (n >= 0x14) {
            n = 0x13;
        }
        v = 0x34800;
        d = 0x20;
        d -= D_800BF85C;
        d -= n;
        v = v / d;
        S16_AT(a, 0x6A) = d;
        S16_AT(a, 0x4A) = -v;
        S16_AT(a, 0x44) = 0x19000 / S16_AT(a, 0x6A);
        S16_AT(a, 0x50) = v / d;
        if (a[0x2A] == g_Tomba_zone) {
            f_PlaySoundEffect(0x8A, 0, -0x14);
        }
        break;
    case 1:
        S16_AT(a, 0x66) = f_AdvanceActorInFacingDirection(a, 1);
        *(s32 *)(a + 0x30) += S16_AT(a, 0x4A) << 8;
        m = S16_AT(a, 0x4A) + S16_AT(a, 0x50);
        S16_AT(a, 0x4A) = m;
        if (S16_AT(a, 0x50) < m) {
            S16_AT(a, 0x40) = 0x3C;
            S16_AT(a, 0x42) = 0;
            a[6]++;
        }
        break;
    case 2:
        S16_AT(a, 0x42) += 0x80;
        *(s32 *)(a + 0x30) += rsin(S16_AT(a, 0x42)) << 7;
        if (--S16_AT(a, 0x40) == 0) {
            a[6]++;
            S16_AT(a, 0x50) = S16_AT(a, 0x50) * 2;
        }
        break;
    case 3:
        *(s32 *)(a + 0x30) += S16_AT(a, 0x4A) << 8;
        m = S16_AT(a, 0x4A) + S16_AT(a, 0x50);
        S16_AT(a, 0x4A) = m;
        if (m <= 0) {
            S16_AT(a, 0x4A) = 0x7FFF;
        }
        f_ResolveActorAreaPlanePosition(a);
        a[0x29] |= f_ProbeActorTerrainAlongFacing(a, 0, (s16)(S16_AT(a, 0x86) - S16_AT(a, 0x84)));
        if (a[0x29] != 0) {
            f_ApplyTerrainProfileOrientationToActor(a);
            if (a[0x46] & 1) {
                S16_AT(a, 0x56) = (g_GroundYaw - 0x800) & 0xFFF;
            } else {
                S16_AT(a, 0x56) = g_GroundYaw;
            }
            {
                u16 y = g_GroundPitch;
                u16 x = g_GroundYaw;
                S16_AT(a, 0x58) = y;
                S16_AT(a, 0x60) = x;
                S16_AT(a, 0x62) = y;
            }
        } else {
            f_ApplyAreaPlaneDirectionToActor(a);
        }
        if (a[0x29] != 0) {
            a[5] = 10;
            a[6] = 0;
            if (a[0x2A] == g_Tomba_zone) {
                f_PlaySoundEffect(0x89, 0, -0x14);
            }
            f_SpawnTransientEffectAtFixedPosition(0, a + 0x2C, -0x32);
        }
        break;
    }
}

void f_UpdateWashingKujaraHighJump(Actor *actor)
{
    s32 n, d, v, t;
    s16 m;

    switch (actor->step) {
    case 0:
        actor->step = 1;
        f_FaceWashingKujaraToActor_inl(actor, g_Tomba, actor->unk64);
        f_StartActorSkeletalAnimation(actor, D_80142108, 3);
        n = actor->tintCode * 3 + 1;
        if (n >= 0x14) {
            n = 0x13;
        }
        v = 0x34800;
        d = 0x20;
        d -= D_800BF85C;
        d -= n;
        v = v / d;
        S16_AT(actor, 0x6A) = d;
        S16_AT(actor, 0x4A) = -v;
        S16_AT(actor, 0x50) = v / d;
        if (actor->zone == g_Tomba_zone) {
            f_PlaySoundEffect(0x8A, 0, -0x14);
        }
        break;
    case 1:
        POS_Y(actor) += S16_AT(actor, 0x4A) << 8;
        m = S16_AT(actor, 0x4A) + S16_AT(actor, 0x50);
        S16_AT(actor, 0x4A) = m;
        if (S16_AT(actor, 0x50) < m) {
            actor->step++;
            S16_AT(actor, 0x50) = S16_AT(actor, 0x50) * 2;
        }
        break;
    case 2:
        POS_Y(actor) += S16_AT(actor, 0x4A) << 8;
        m = S16_AT(actor, 0x4A) + S16_AT(actor, 0x50);
        S16_AT(actor, 0x4A) = m;
        if (m <= 0) {
            S16_AT(actor, 0x4A) = 0x7FFF;
        }
        f_ResolveActorAreaPlanePosition(actor);
        actor->onGround |= f_ProbeActorTerrainAlongFacing(actor, 0, (s16)(actor->height - actor->heightOffset));
        if (actor->onGround != 0) {
            f_ApplyTerrainProfileOrientationToActor(actor);
            if (actor->animation & 1) {
                actor->rotY = (g_GroundYaw - 0x800) & 0xFFF;
            } else {
                actor->rotY = g_GroundYaw;
            }
            {
                u16 y = g_GroundPitch;
                u16 x = g_GroundYaw;
                actor->rotZ = y;
                actor->unk60 = x;
                actor->unk62 = y;
            }
        } else {
            f_ApplyAreaPlaneDirectionToActor(actor);
        }
        if (actor->onGround != 0) {
            actor->subState = 10;
            actor->step = 0;
            if (actor->zone == g_Tomba_zone) {
                f_PlaySoundEffect(0x89, 0, -0x14);
            }
            f_SpawnTransientEffectAtFixedPosition(0, POS(actor), -0x32);
        }
        break;
    }
}

void f_UpdateWashingKujaraKnockback(Actor *actor) {
    s16 m;
    switch (actor->step) {
    case 0:
        actor->step = 1;
        actor->velY = -0x2600;
        actor->unk50 = 0x200;
        actor->mirrored = f_TestWrappedAngleSide(actor->hitAngle << 4, actor->unk60, 0);
        if (actor->variant == 0x42) {
            actor->speed = 0x6C0;
        } else {
            actor->speed = 0;
        }
        f_PlaySoundEffect(0x8B, 0, -0x28);
        break;
    case 1:
        f_AdvanceActorInFacingDirection(actor, 1);
        actor->rotZ += 0x200;
        POS_Y(actor) += actor->velY << 8;
        m = actor->velY + actor->unk50;
        actor->velY = m;
        if (m > 0) {
            actor->step++;
        }
        break;
    case 2:
        f_AdvanceActorInFacingDirection(actor, 1);
        actor->rotZ += 0x200;
        POS_Y(actor) += actor->velY << 8;
        actor->velY += actor->unk50;
        f_ResolveActorAreaPlanePosition(actor);
        actor->onGround |= f_ProbeActorTerrainAlongFacing(actor, 0, (s16)(actor->height - actor->heightOffset));
        if (actor->onGround != 0) {
            f_ApplyTerrainProfileOrientationToActor(actor);
            if (actor->animation & 1) {
                actor->rotY = (g_GroundYaw - 0x800) & 0xFFF;
            } else {
                actor->rotY = g_GroundYaw;
            }
            {
                u16 y = g_GroundPitch;
                u16 x = g_GroundYaw;
                actor->rotZ = y;
                actor->unk60 = x;
                actor->unk62 = y;
            }
        } else {
            f_ApplyAreaPlaneDirectionToActor(actor);
        }
        if (actor->onGround != 0) {
            actor->flags = 1;
            actor->state = 1;
            actor->subState = f_PickWashingKujaraAction(actor);
            actor->step = 0;
            actor->subStep = 0;
            f_PlaySoundEffect(0x89, 0, -0x14);
            f_SpawnTransientEffectAtFixedPosition(0, POS(actor), -0x32);
        }
        break;
    }
}

typedef struct { s16 h0, h2; } A64V;
static inline s32 a64_chk(Actor *actor) {
    if (((s32 (*)())f_ResolveActorPreviousListContacts)(actor, 1)) {
        return 1;
    }
    if (actor->animation == 8) {
        if (f_ProbeActorTerrainAlongFacing(actor, 0, (s16)(actor->height - actor->heightOffset))) {
            actor->hitAngle = 1;
        }
        f_ResolveActorFacingTerrainContact(actor, (s16)(actor->radius + 0x20), 0);
    } else {
        if (f_ResolveActorDirectionalTerrainAlongFacing(actor, 0, 0)) {
            actor->hitAngle = 1;
        }
    }
    return actor->hitAngle;
}
/* A Kujara of the minigame thrown by Tomba: it flies the way he presses (8 up, 1 back, or straight on); if
 * it goes into the machine it is washed, else it bounces and runs away. */
void f_UpdateKujaraWashingMinigameKujaraState2_3(u8 *a)
{
    Tomba *tomba = g_Tomba;
    A64V v;
    s16 m;

    switch (a[6]) {
    case 0: {
        /* which way */
        s32 t = tomba->directionInput;
        if (t & 8) {
            S16_AT(a, 0x52) = 0x400;
            a[0x46] = 8;
        } else if (t & 1) {
            S16_AT(a, 0x52) = 0x800;
            a[0x46] = 1;
        } else {
            S16_AT(a, 0x52) = 0;
            a[0x46] = 0;
        }
        S16_AT(a, 0x44) = 0x6E;
        a[6]++;
        f_StartActorSkeletalAnimation(a, D_80142108, 3);
        g_ScriptedInteractionMode = 2;
        g_CameraState_mode = 8;
        f_SetCameraFocusPosition(a + 0x2C);
        break;
    }
    case 1: /* in the air, with the camera on it */
        a[6]++;
        D_800BF841_u8 = 1;
    case 2:
        f_SetCameraFocusPosition(a + 0x2C);
        U16_AT(a, 0x58) += 0x200;
        S32_AT(a, 0x30) += (rsin(S16_AT(a, 0x52)) * S16_AT(a, 0x44)) << 4;
        {
        s32 r, x, z;
        r = (rcos(S16_AT(a, 0x52)) * S16_AT(a, 0x44)) >> 4;
        x = S16_AT(a, 0x48) * r;
        S32_AT(a, 0x2C) += x;
        z = S16_AT(a, 0x4C) * r;
        S32_AT(a, 0x34) += z;
        if (!(a[0x46] & 8)) {
            S16_AT(a, 0x56) = ratan2(-z, x);
        }
        }
        f_ResolveActorAreaPlanePosition(a);
        f_ApplyAreaPlaneDirectionToActor(a);
        /* It has hit something. */
        if (a64_chk(a)) {
            /* the machine */
            if (a[0x2B] & 0x80) {
                a[4] = 4;
                a[5] = 0;
                a[6] = 0;
                a[7] = 0;
            } else {
                /* a wall: bounces back */
                f_PlaySoundEffect(0xE, 0, 0);
                v.h0 = U16_AT(a, 0x56);
                if (a[0x46] == 8) {
                    v.h2 = 0x400;
                } else {
                    v.h2 = 0;
                }
                f_SpawnImpactTransientEffect(2, a + 0x2C, 0, &v);
                a[6]++;
            }
            f_PlaySoundEffect(0x8B, 0, -0x28);
        }
        break;
    case 3: /* away from the wall */
        S16_AT(a, 0x40) = 6;
        a[0] = 3;
        S16_AT(a, 0x44) = 8;
        a[6]++;
        {
        s32 t = a[0x46];
        if (!(t & 8)) {
            if (t & 1) {
                a[0x46] = 0;
                S16_AT(a, 0x52) = 0;
            } else {
                a[0x46] = 1;
                S16_AT(a, 0x52) = 0x800;
            }
        }
        }
        S16_AT(a, 0x4A) = -0x2600;
        S16_AT(a, 0x50) = 0x200;
    case 4:
        /* The camera goes back to Tomba. */
        if (--S16_AT(a, 0x40) == 0) {
            s32 t;
            a[6]++;
            t = g_MinigameMenu;
            g_CameraState_mode = 0;
            if ((t & 0x80) || t == 0) {
                g_ScriptedInteractionMode = 0;
            }
            D_800BF841_u8 = 0;
        }
    case 5: /* falling */
        U16_AT(a, 0x58) += 0x200;
        {
        s32 r, x, z;
        r = (rcos(S16_AT(a, 0x52)) * S16_AT(a, 0x44)) >> 4;
        x = S16_AT(a, 0x48) * r;
        S32_AT(a, 0x2C) += x;
        z = S16_AT(a, 0x4C) * r;
        S32_AT(a, 0x34) += z;
        if (!(a[0x46] & 8)) {
            S16_AT(a, 0x56) = ratan2(-z, x);
        }
        }
        f_ResolveActorFacingTerrainContact(a, (s16)(U16_AT(a, 0x80) + 0x20), 0);
        S32_AT(a, 0x30) += S16_AT(a, 0x4A) << 8;
        m = S16_AT(a, 0x4A) + S16_AT(a, 0x50);
        S16_AT(a, 0x4A) = m;
        if (m <= 0) {
            break;
        }
        if (m > 0x3000) {
            S16_AT(a, 0x4A) = 0x3000;
        }
        f_ResolveActorAreaPlanePosition(a);
        a[0x29] |= f_ProbeActorTerrainAlongFacing(a, 0, (s16)(S16_AT(a, 0x86) - S16_AT(a, 0x84)));
        /* on the ground */
        if (a[0x29] != 0) {
            f_ApplyTerrainProfileOrientationToActor(a);
            if (a[0x46] & 1) {
                S16_AT(a, 0x56) = (g_GroundYaw - 0x800) & 0xFFF;
            } else {
                S16_AT(a, 0x56) = g_GroundYaw;
            }
            {
                u16 y = g_GroundPitch;
                u16 x = g_GroundYaw;
                S16_AT(a, 0x58) = y;
                S16_AT(a, 0x60) = x;
                S16_AT(a, 0x62) = y;
            }
        } else {
            f_ApplyAreaPlaneDirectionToActor(a);
        }
        /* It runs again. */
        if (a[0x29] != 0) {
            a[4] = 1;
            a[5] = f_PickWashingKujaraAction(a);
            a[6] = 0;
            a[0] = 1;
            S16_AT(a, 0x58) = 0;
            f_PlaySoundEffect(0x89, 0, -0x14);
            f_SpawnTransientEffectAtFixedPosition(0, a + 0x2C, -0x32);
        }
        break;
    }
}

void f_UpdateKujaraWashingMinigameKujaraState2_2(Actor *actor) {
    Tomba *tomba = g_Tomba;
    s16 m;
    switch (actor->step) {
    case 0:
        actor->velY = -0x2000;
        actor->step = 1;
        actor->unk50 = 0x200;
        m = tomba->facing;
        actor->speed = 0x800;
        actor->mirrored = m & 1;
        break;
    case 1:
        f_AdvanceActorInFacingDirection(actor, 1);
        actor->rotZ += 0x200;
        POS_Y(actor) += actor->velY << 8;
        m = actor->velY + actor->unk50;
        actor->velY = m;
        if (m > 0) {
            actor->step++;
        }
        break;
    case 2:
        f_AdvanceActorInFacingDirection(actor, 1);
        actor->rotZ += 0x200;
        POS_Y(actor) += actor->velY << 8;
        actor->velY += actor->unk50;
        f_ResolveActorAreaPlanePosition(actor);
        actor->onGround |= f_ProbeActorTerrainAlongFacing(actor, 0, (s16)(actor->height - actor->heightOffset));
        if (actor->onGround != 0) {
            f_ApplyTerrainProfileOrientationToActor(actor);
            if (actor->animation & 1) {
                actor->rotY = (g_GroundYaw - 0x800) & 0xFFF;
            } else {
                actor->rotY = g_GroundYaw;
            }
            {
                u16 y = g_GroundPitch;
                u16 x = g_GroundYaw;
                actor->rotZ = y;
                actor->unk60 = x;
                actor->unk62 = y;
            }
        } else {
            f_ApplyAreaPlaneDirectionToActor(actor);
        }
        if (actor->onGround != 0) {
            actor->flags = 1;
            actor->state = 1;
            actor->subState = f_PickWashingKujaraAction(actor);
            actor->step = 0;
            actor->subStep = 0;
            f_PlaySoundEffect(0x89, 0, -0x14);
            f_SpawnTransientEffectAtFixedPosition(0, POS(actor), -0x32);
        }
        break;
    }
}

extern s32 D_800BF854;
extern u16 g_CameraDistance;
static inline void launch_cam(Actor *actor) {
    u8 *c = g_CameraState_u8Array;
    actor->active = 0;
    U16_AT(c, 0x3A) = AS_U16(actor->x);
    U16_AT(c, 0x3E) = AS_U16(actor->y);
    U16_AT(c, 0x42) = AS_U16(actor->z);
    S16_AT(c, 0x6C) = -g_CameraDistance;
    S16_AT(c, 0x6E) = 0x120;
    if (D_800BF854 < 3) {
        S16_AT(c, 0x70) = 0x200;
    } else {
        S16_AT(c, 0x70) = -0x200;
    }
}
/* Updates the Kujara launch-motion phase. Bit 0x80 in the washing target-state mask starts a ten-step move
 * toward the configured target; the bit is consumed when the move finishes. */
void f_UpdateKujaraWashingLaunchMotion(u8 *a) {
    switch (a[6]) {
    case 0:
        a[6] = 1;
        U16_AT(a, 0x58) += 0x200;
        S32_AT(a, 0x30) += (rsin(S16_AT(a, 0x52)) * S16_AT(a, 0x44)) << 4;
        {
            s32 r, x, z;
            r = (rcos(S16_AT(a, 0x52)) * S16_AT(a, 0x44)) >> 4;
            x = S16_AT(a, 0x48) * r;
            S32_AT(a, 0x2C) += x;
            z = S16_AT(a, 0x4C) * r;
            S32_AT(a, 0x34) += z;
            if (!(a[0x46] & 8)) {
                S16_AT(a, 0x56) = ratan2(-z, x);
            }
        }
        break;
    case 1:
        if (g_KujaraWashingTargetStateMask & 0x80) {
            a[6] = 2;
            g_CameraState_mode = 0x11;
            S16_AT(a, 0x40) = 10;
            S16_AT(a, 0x4E) = ((S16_AT(a, 0x6E) - S16_AT(a, 0x2E)) << 4) / S16_AT(a, 0x40);
            S16_AT(a, 0x50) = ((S16_AT(a, 0x70) - S16_AT(a, 0x32)) << 4) / S16_AT(a, 0x40);
            S16_AT(a, 0x52) = ((S16_AT(a, 0x72) - S16_AT(a, 0x36)) << 4) / S16_AT(a, 0x40);
        }
        launch_cam(a);
        break;
    case 2:
        if (--S16_AT(a, 0x40) == 0) {
            a[6] = 0;
            a[5]++;
            g_GameState_u8Array_2[0x159] &= 0x7F;
        }
        S32_AT(a, 0x2C) += S16_AT(a, 0x4E) << 12;
        S32_AT(a, 0x30) += S16_AT(a, 0x50) << 12;
        S32_AT(a, 0x34) += S16_AT(a, 0x52) << 12;
        launch_cam(a);
        if (!(g_FrameCounter_u16 & 7)) {
            f_PlaySoundEffect(0x93, 0, 0);
        }
        break;
    }
}

#define E16(o) MEMBER_AT(u16, g_CameraState_u8Array, o)
extern u16 D_8013EE74[][3];
void f_UpdateKujaraWashingMinigameKujaraState4_1(u8 *a)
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
        S16_AT(a, 0x7A) = p[0] - 0x1C2;
        S16_AT(a, 0x7C) = p[1] - 0xE1;
        S16_AT(a, 0x7E) = p[2];
        S16_AT(a, 0x40) = 0x2D;
        S16_AT(a, 0x4E) = ((S16_AT(a, 0x7A) - S16_AT(a, 0x2E)) << 4) / S16_AT(a, 0x40);
        S16_AT(a, 0x50) = ((S16_AT(a, 0x7C) - S16_AT(a, 0x32)) << 4) / S16_AT(a, 0x40);
        S16_AT(a, 0x52) = ((S16_AT(a, 0x7E) - S16_AT(a, 0x36)) << 4) / S16_AT(a, 0x40);
        break;
    case 1:
        if (--S16_AT(a, 0x40) == 0) {
            S16_AT(a, 0x40) = 0xA;
            a[6]++;
        }
        S32_AT(a, 0x2C) += S16_AT(a, 0x4E) << 12;
        S32_AT(a, 0x30) += S16_AT(a, 0x50) << 12;
        S32_AT(a, 0x34) += S16_AT(a, 0x52) << 12;
        break;
    case 2:
        if (--S16_AT(a, 0x40) == 0) {
            a[6] = 0;
            a[5]++;
        }
        break;
    }
    if ((g_FrameCounter_u16 & 7) == 0) {
        f_PlaySoundEffect(0x93, 0, 0);
    }
    E16(0x3A) = U16_AT(a, 0x2E);
    E16(0x3E) = U16_AT(a, 0x32);
    E16(0x42) = U16_AT(a, 0x36);
    E16(0x6C) = -g_CameraDistance;
    E16(0x6E) = 0x80;
    E16(0x70) = 0;
    a[1] = 0;
}

#define PC(a,i) (((u8 **)((a) + 0xC0))[i])
void f_UpdateKujaraWashingMinigameKujaraState4_2(u8 *a) {
    s32 i;
    s32 j;
    u8 *e;
    switch (a[6]) {
    case 0:
        for (i = 0; i < 5; i++) {
            f_SetActorPartModel(PC(a,i), 0x1C, i);
        }
        a[0] = 2;
        S16_AT(a, 0x40) = 0xF;
        S16_AT(a, 0x50) = 0x200;
        S16_AT(a, 0x4A) = 0;
        a[6]++;
        S16_AT(a, 0x2E) = S16_AT(a, 0x7A);
        S16_AT(a, 0x32) = S16_AT(a, 0x7C);
        S16_AT(a, 0x36) = S16_AT(a, 0x7E);
        S16_AT(a, 0x56) = U16_AT(a, 0x60) + 0x400;
        S16_AT(a, 0x58) = (rand() & 0xF) << 8;
        break;
    case 1:
        if (U16_AT(a, 0x40) & 1) {
            f_SpawnTransientEffectAtFixedPosition(0x60C, a + 0x2C, -0x32);
        }
        if (--S16_AT(a, 0x40) == 0) {
            a[6]++;
        }
        S16_AT(a, 0x2E) += 0x1E;
        S32_AT(a, 0x30) += S16_AT(a, 0x4A) << 8;
        S16_AT(a, 0x4A) += S16_AT(a, 0x50);
        S16_AT(a, 0x58) += 0x100;
        break;
    case 2:
        a[0xD] = 4;
        PC(a,0)[0x3F] = 0x48;
        for (j = 1; j < a[9]; j++) {
            PC(a,j)[0x3F] = 0x30;
        }
        a[6] = 0;
        a[5]++;
        f_PlaySoundEffect(0x10, 3, 0);
        f_SpawnTransientEffectAtFixedPosition(0, a + 0x2C, -0x32);
        break;
    }
    e = g_CameraState_u8Array;
    S16_AT(e, 0x3A) = S16_AT(a, 0x2E);
    S16_AT(e, 0x3E) = S16_AT(a, 0x32);
    S16_AT(e, 0x42) = S16_AT(a, 0x36);
    S16_AT(e, 0x6C) = -g_CameraDistance;
    S16_AT(e, 0x70) = 0;
    S16_AT(e, 0x6E) = 0x80;
}

extern u8 D_80142108_u8Array[];
extern u8 g_SceneState_u8Array_14[];
extern u8 g_CameraState_u8Array_6[];
extern u16 g_CameraDistance_u16;
extern u8 g_CameraState_mode_u8_2;
extern u8 g_ScriptedInteractionMode_u8_3;
/* Finishes the Kujara actor's round-end motion. A six-target mask of 0x3F is promoted to 0xFF, the completion
 * sentinel consumed by the expert sequence, before presentation locks are released. */
void f_FinishKujaraWashingRoundActorMotion(Actor *actor)
{
    u8 *cam;

    switch (actor->step) {
    case 0:
        actor->step = 1;
        f_StartActorSkeletalAnimation(actor, D_80142108_u8Array, 0);
        actor->rotZ = 0;
        actor->timer = 0x14;
    case 1:
        actor->timer--;
        if (actor->timer == 0) {
            u8 *g = g_SceneState_u8Array_14;

            actor->step++;
            S32_AT(g, 0x54)++;
            {
                u8 *gs = g_GameState_u8Array_2;

                if (gs[0x159] == 0x3F) {
                    gs[0x159] = 0xFF;
                }
            }
        } else if (actor->timer == 0x10) {
            f_PlaySoundEffect(0x10, 3, 0);
        }
        cam = g_CameraState_u8Array_6;
        S16_AT(cam, 0x3A) = AS_U16(actor->x);
        S16_AT(cam, 0x3E) = AS_U16(actor->y);
        S16_AT(cam, 0x42) = AS_U16(actor->z);
        S16_AT(cam, 0x6C) = -g_CameraDistance_u16;
        S16_AT(cam, 0x70) = 0;
        S16_AT(cam, 0x6E) = 0x80;
        break;
    case 2:
        actor->step = 3;
        g_CameraState_mode_u8_2 = 0;
        {
            u8 *gs = g_GameState_u8Array_2;

            if (gs[0x159] != 0xFF) {
                D_800BF841_u8 = 0;
                if ((gs[0x153] & 0x80) || gs[0x153] == 0) {
                    g_ScriptedInteractionMode_u8_3 = 0;
                }
            }
        }
        break;
    }
}

extern s32 g_FileTableEntry28;
extern s32 g_FileTableEntry27;
extern s32 g_FileTableEntry32;
extern u8 D_8013B9C4[];
extern u16 D_8013EE50[][3];
u8 f_ResolveActorPreviousListContacts(Actor *a, s32 b);
/* f_UpdateWashingKujaraAnimation9, inlined */
static inline void f_UpdateWashingKujaraAnimation9_inl(u8 *a)
{
    switch (a[6]) {
    case 0:
        a[6]++;
        *(s16 *)(a + 0x40) = 0x5A;
        f_StartActorSkeletalAnimation(a, D_80142108, 9);
        break;
    case 1:
        if (--*(s16 *)(a + 0x40) == 0) {
            a[5] = f_PickWashingKujaraAction(a);
            a[6] = 0;
        }
        break;
    }
}
/* f_UpdateWashingKujaraWait, inlined */
static inline void f_UpdateWashingKujaraWait_inl(u8 *a)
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
        f_StartActorSkeletalAnimation(a, D_80142108, 0);
        break;
    case 1:
        if (--*(s16 *)(a + 0x40) == 0) {
            a[6]++;
        }
        break;
    case 2:
        a[5] = f_PickWashingKujaraAction(a);
        a[6] = 0;
        break;
    }
}
/* Lifecycle for the Kujara Washing minigame's multipart Kujara actors. It selects ordinary or minigame
 * placement tables, captures the current level, dispatches movement phases, and handles the target-triggered
 * launch and round-end path. */
void f_UpdateKujaraWashingMinigameKujaraActor(Actor *actor) {
    switch (actor->state) {
    case 0:
        switch (actor->subState) {
        case 0: {
            /* set up: in the shed or in the minigame */
            u8 *g = g_GameState_u8Array_2;
            s32 one = 1;
            s32 i;
            /* waiting in the menu of the minigame: other model and place */
            if (g[0x153] == one) {
                if (f_InitializeMultiPartActorModel(actor, 5, g_FileTableEntry28, D_8013B9EC)) {
                    return;
                }
                actor->x = D_8013EE74[actor->subtype][0];
                actor->y = D_8013EE74[actor->subtype][1];
                actor->z = D_8013EE74[actor->subtype][2];
                actor->rotY = 0;
                actor->subState++;
                actor->renderMode = 4;
                *(u8 *)(AS_S32(actor->parts[0]) + 0x3F) = 0x48;
                for (i = one; i < actor->partCount; i++) {
                    u8 *q = (u8 *)actor + i * 4;
                    *(u8 *)(S32_AT(q, 0xC0) + 0x3F) = 0x30;
                }
            } else {
                /* playing: tintCode = the level, which makes them faster */
                if (f_InitializeMultiPartActorModel(actor, 5, g_FileTableEntry27, D_8013B9C4)) {
                    return;
                }
                actor->tintCode = g[0x15A];
                actor->x = D_8013EE50[actor->subtype][0];
                actor->y = D_8013EE50[actor->subtype][1];
                actor->z = D_8013EE50[actor->subtype][2];
                actor->zone = 0;
                f_PlaceActorOnTerrainSurface(actor, actor->height - actor->heightOffset, 0, 0);
                actor->state = one;
                actor->subState = f_PickWashingKujaraAction(actor);
                actor->flags = one;
            }
            AS_S32(actor->resource) = g_FileTableEntry32;
            f_StartActorSkeletalAnimation(actor, D_80142108, 1);
            actor->radius = 0x48;
            actor->width = 0x90;
            actor->heightOffset = 0x50;
            actor->height = 0x90;
            actor->renderKind = 0xF;
            actor->hitAngle = 0;
            actor->onGround = 0;
            actor->contactSide = 0;
            actor->unk66 = 0;
            actor->unk68 = 0;
            actor->unk6A = 0;
            actor->tintR = 0x40;
            actor->tintG = 0x40;
            actor->tintB = 0x40;
            break;
        }
        case 1:
            f_TestAndQueueActorForRender(actor);
            f_AdvanceActorSkeletalAnimation(actor);
            f_UpdateActorScaledOffsetModelTransforms(actor);
            break;
        }
        break;
    case 1: /* free: it runs and jumps away from Tomba */
        f_TestAndQueueActorForRender(actor);
        actor->onGround = ((s32 (*)())f_ResolveActorPreviousListContacts)(actor, 0);
        /* Stopped in cutscenes; only its animation goes on. */
        if (g_ScriptedInteractionMode != 0 || g_InteriorTransitionGate != 0) {
            f_AdvanceActorSkeletalAnimation(actor);
            f_UpdateActorScaledOffsetModelTransforms(actor);
            break;
        }
        /* its moves: even = away from Tomba, odd = towards him */
        switch (actor->subState) {
        case 0: /* run */
            actor->unk64 = 0;
            f_UpdateWashingKujaraDash(actor);
            break;
        case 1:
            actor->unk64 = 1;
            f_UpdateWashingKujaraDash(actor);
            break;
        case 2: /* a high jump and a glide down */
            actor->unk64 = 0;
            f_UpdateWashingKujaraSpinJump(actor);
            break;
        case 3:
            actor->unk64 = 1;
            f_UpdateWashingKujaraSpinJump(actor);
            break;
        case 4: /* hops */
            actor->unk64 = 0;
            f_UpdateWashingKujaraLongJump(actor);
            break;
        case 5:
            actor->unk64 = 1;
            f_UpdateWashingKujaraLongJump(actor);
            break;
        case 6: /* a jump that hangs in the air */
            actor->unk64 = 0;
            f_UpdateWashingKujaraHoverJump(actor);
            break;
        case 7:
            actor->unk64 = 1;
            f_UpdateWashingKujaraHoverJump(actor);
            break;
        case 8: /* a jump on the spot */
            f_UpdateWashingKujaraHighJump(actor);
            break;
        case 9: /* rest, then choose again */
            f_UpdateWashingKujaraAnimation9_inl(actor);
            break;
        case 10:
            f_UpdateWashingKujaraWait_inl(actor);
            break;
        case 11:
            break;
        }
        f_SnapActorToTerrainAlongFacing(actor, 0, (s16)-actor->heightOffset);
        /* It can't leave the washing room. */
        if (actor->zone == 0xC) {
            if (actor->z - actor->radius < 0x41B4) {
                actor->z = actor->radius + 0x41B4;
                actor->unk66 = 1;
            }
        }
        if (actor->active != 0) {
            f_AdvanceActorSkeletalAnimation(actor);
            f_UpdateActorScaledOffsetModelTransforms(actor);
            /* its steps, while it runs */
            if (actor->zone == g_Tomba_zone) {
                if (U16_AT(AS_S32(actor->sequence), 2) == 1 && !(g_FrameCounter_u16 & 7)) {
                    f_PlaySoundEffect(6, 0x1E, -0x28);
                }
            }
        }
        actor->hitAngle = 0;
        actor->onGround = 0;
        /* behind or in front of Tomba by its plane */
        if (actor->zone < g_Tomba_zone) {
            actor->renderMode |= 2;
        } else {
            actor->renderMode &= ~2;
        }
        break;
    case 2: /* what Tomba is doing to it */
        f_TestAndQueueActorForRender(actor);
        switch (actor->subState) {
        case 0: /* grabbed */
        case 4:
        case 5:
        case 6:
            if (g_ScriptedInteractionMode == 0 || g_InteriorTransitionGate == 0) {
                actor->onGround = ((s32 (*)())f_ResolveActorPreviousListContacts)(actor, 0);
                f_UpdateWashingKujaraKnockback(actor);
            }
            break;
        case 1: /* caught: the camera goes back */
            if (actor->step == 0) {
                actor->step = 1;
                f_PlaySoundEffect(0x8B, 0, -0x28);
                if (D_800BF841_u8 != 0) {
                    s32 t = g_MinigameMenu;
                    g_CameraState_mode = 0;
                    if ((t & 0x80) || t == 0) {
                        g_ScriptedInteractionMode = 0;
                    }
                    D_800BF841_u8 = 0;
                }
            }
            break;
        case 2: /* thrown */
            actor->onGround = ((s32 (*)())f_ResolveActorPreviousListContacts)(actor, 0);
            f_UpdateKujaraWashingMinigameKujaraState2_2(actor);
            break;
        case 3:
            if (g_ScriptedInteractionMode == 0 || g_InteriorTransitionGate == 0) {
                f_UpdateKujaraWashingMinigameKujaraState2_3(actor);
            }
            break;
        }
        /* same limit of the room */
        if (actor->subState != 1) {
            f_SnapActorToTerrainAlongFacing(actor, 0, (s16)-actor->heightOffset);
            if (actor->zone == 0xC) {
                if (actor->z - actor->radius < 0x4182) {
                    actor->z = actor->radius + 0x4182;
                }
            }
        }
        f_AdvanceActorSkeletalAnimation(actor);
        f_UpdateActorScaledOffsetModelTransforms(actor);
        actor->hitAngle = 0;
        actor->onGround = 0;
        if (actor->zone < g_Tomba_zone) {
            actor->renderMode |= 2;
        } else {
            actor->renderMode &= ~2;
        }
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    case 4: /* the end of the round: it is washed */
        f_TestAndQueueActorForRender(actor);
        switch (actor->subState) {
        case 0: /* thrown into the machine */
            f_UpdateKujaraWashingLaunchMotion(actor);
            break;
        case 1: /* it goes to its place */
            f_UpdateKujaraWashingMinigameKujaraState4_1(actor);
            break;
        case 2: /* it comes out */
            f_UpdateKujaraWashingMinigameKujaraState4_2(actor);
            break;
        case 3: /* the round ends */
            f_FinishKujaraWashingRoundActorMotion(actor);
            break;
        }
        f_AdvanceActorSkeletalAnimation(actor);
        f_UpdateActorScaledOffsetModelTransforms(actor);
        break;
    }
}

u8 f_ResolveActorPreviousListContacts(Actor *a, s32 b);
u8 f_TestLaunchedKujaraCollision(Actor *actor, s32 b)
{
    f_ResolveActorAreaPlanePosition(actor);
    f_ApplyAreaPlaneDirectionToActor(actor);
    if (((s32 (*)(u8 *, s32))f_ResolveActorPreviousListContacts)(actor, b) != 0) {
        return 1;
    }
    if (actor->animation == 8) {
        if (f_ProbeActorTerrainAlongFacing(actor, 0, (s16)(actor->height - actor->heightOffset)) != 0) {
            actor->hitAngle = 1;
        }
        f_ResolveActorFacingTerrainContact(actor, (s16)(actor->radius + 0x20), 0);
    } else if (f_ResolveActorDirectionalTerrainAlongFacing(actor, 0, 0) != 0) {
        actor->hitAngle = 1;
    }
    return actor->hitAngle;
}

u8 f_AlignWashingKujaraToGround(Actor *actor) {
    u16 x, y;
    f_ResolveActorAreaPlanePosition(actor);
    actor->onGround |= f_ProbeActorTerrainAlongFacing(actor, 0, (s16)(actor->height - actor->heightOffset));
    if (actor->onGround != 0) {
        f_ApplyTerrainProfileOrientationToActor(actor);
        if (actor->animation & 1) {
            actor->rotY = (g_GroundYaw - 0x800) & 0xFFF;
        } else {
            actor->rotY = g_GroundYaw;
        }
        y = g_GroundPitch;
        x = g_GroundYaw;
        actor->rotZ = y;
        actor->unk60 = x;
        actor->unk62 = y;
    } else {
        f_ApplyAreaPlaneDirectionToActor(actor);
    }
    return actor->onGround;
}

void f_MoveLaunchedKujara(void *arg0, s32 arg1) {
    s32 temp_lo;
    s32 temp_lo_2;
    s32 temp_v1;

    U16_AT(arg0, 0x58) = (u16) (U16_AT(arg0, 0x58) + 0x200);
    if (arg1 == 0) {
        S32_AT(arg0, 0x30) = (s32) (S32_AT(arg0, 0x30) + (rsin(S16_AT(arg0, 0x52)) * S16_AT(arg0, 0x44) * 0x10));
    }
    temp_v1 = (s32) (rcos(S16_AT(arg0, 0x52)) * S16_AT(arg0, 0x44)) >> 4;
    temp_lo = S16_AT(arg0, 0x48) * temp_v1;
    temp_lo_2 = S16_AT(arg0, 0x4C) * temp_v1;
    S32_AT(arg0, 0x2C) = (s32) (S32_AT(arg0, 0x2C) + temp_lo);
    S32_AT(arg0, 0x34) = (s32) (S32_AT(arg0, 0x34) + temp_lo_2);
    if (!(U8_AT(arg0, 0x46) & 8)) {
        S16_AT(arg0, 0x56) = ratan2(-temp_lo_2, temp_lo);
    }
}

/* Distance between two actors, height included. */
s32 f_CalculateActorDistance3D(u8 *a, u8 *b)
{
    s16 dx = *(s16 *)(a + 0x2E) - *(s16 *)(b + 0x2E);
    s16 dz = *(s16 *)(a + 0x36) - *(s16 *)(b + 0x36);
    s16 dy = *(s16 *)(a + 0x32) - *(s16 *)(b + 0x32);
    return SquareRoot0(dx * dx + dz * dz + dy * dy);
}

void f_FaceWashingKujaraToActor(Actor *actor, u8 *b, s32 k)
{
    s16 dx, dz;

    if (k == 0) {
        dx = *(u16 *)(b + 0x2E) - actor->x;
        dz = *(u16 *)(b + 0x36) - actor->z;
    } else {
        dx = actor->x - *(u16 *)(b + 0x2E);
        dz = actor->z - *(u16 *)(b + 0x36);
    }
    actor->mirrored = f_TestWrappedAngleSide((s16)ratan2(-dz, dx), actor->unk60, 0);
    f_ApplyActorOrientationToRotation(actor, 0);
    actor->animation = actor->mirrored;
}

void f_SetWashingKujaraJumpSpeed(u8 *a, s32 b)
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

void f_SetWashingKujaraForwardSpeed(void *arg0, s32 arg1) {
    S16_AT(arg0, 0x44) = (s16) ((s32) (arg1 << 8) / (s16) S16_AT(arg0, 0x6A));
}

void f_SetWashingKujaraDashSpeed(u8 *p, s32 a1)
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

void f_UpdateWashingKujaraAnimation9(u8 *a)
{
    switch (a[6]) {
    case 0:
        a[6]++;
        *(s16 *)(a + 0x40) = 0x5A;
        f_StartActorSkeletalAnimation(a, D_80142108, 9);
        break;
    case 1:
        if (--*(s16 *)(a + 0x40) == 0) {
            a[5] = f_PickWashingKujaraAction(a);
            a[6] = 0;
        }
        break;
    }
}

void f_UpdateWashingKujaraWait(u8 *a)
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
        f_StartActorSkeletalAnimation(a, D_80142108, 0);
        break;
    case 1:
        if (--*(s16 *)(a + 0x40) == 0) {
            a[6]++;
        }
        break;
    case 2:
        a[5] = f_PickWashingKujaraAction(a);
        a[6] = 0;
        break;
    }
}

void f_DoNothing(void) {
}

void f_FocusCameraOnLaunchedKujara(u8 *a, s32 k)
{
    u8 *e = g_CameraState_u8Array;
    s32 n;

    *(s16 *)(e + 0x3A) = *(s16 *)(a + 0x2E);
    *(s16 *)(e + 0x3E) = *(s16 *)(a + 0x32);
    *(s16 *)(e + 0x42) = *(s16 *)(a + 0x36);
    *(s16 *)(e + 0x6C) = -g_CameraDistance;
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

extern u8 D_800BF9CC;
void f_UpdateRareSquidOnGear(Actor *actor, u8 *b) {
    s32 m = *(s32 *)(b + 0xC0);
    if (D_800BF9CC & 0x80) {
        actor->behaviour = 2;
        actor->subState = 0;
        actor->step = 0;
        actor->flags = 1;
        return;
    }
    switch (actor->subState) {
    case 0:
        actor->unk50 = 0x2000;
        actor->subState = 1;
        actor->timer = 0;
        actor->unk52 = -0x800;
        actor->unk6C = 0;
        break;
    case 1:
        if (b[0x5F] != 0) {
            actor->unk6C += actor->unk50;
            actor->unk50 += actor->unk52;
            if (actor->unk50 < -0x2000) {
                actor->unk50 = 0x2000;
                actor->unk52 = -0x800;
            }
        } else {
            actor->subState = 2;
        }
        break;
    case 2:
        actor->unk6C += actor->unk50;
        actor->unk50 += actor->unk52;
        if (actor->unk50 < -0x2000) {
            actor->behaviour = 0;
            actor->subState = 0;
            actor->step = 0;
        }
        break;
    }
    f_TransformPointByModelPart(m, (u8 *)&actor->unk60, g_ScratchVectorA);
    actor->x = g_ScratchVectorA[0];
    actor->y = g_ScratchVectorA[1];
    actor->z = g_ScratchVectorA[2];
    POS_Y(actor) += actor->unk6C << 8;
}

/* Updates the detached Rare Shrimp's vertical launch and fall. A randomized initial velocity advances through
 * airborne phases until terrain contact, when the actor resets to its collectable presentation. */
void f_UpdateKujaraSummitRareShrimpFallingMotion(Actor *actor) {
    s16 v[6];

    switch (actor->subState) {
    case 0:
        actor->subState++;
        if (rand() % 3 == 0) {
            actor->velY = -0x1400;
            actor->unk50 = 0x180;
        } else {
            actor->velY = -0xC00;
            actor->unk50 = 0x200;
        }
        break;
    case 1:
        POS_Y(actor) += actor->velY << 8;
        actor->velY += actor->unk50;
        if (actor->velY > 0) {
            actor->subState++;
        }
        break;
    case 2:
        POS_Y(actor) += actor->velY << 8;
        actor->velY += actor->unk50;
        f_ResolveActorAreaPlanePosition(actor);
        if (f_ProbeActorTerrainAlongFacing(actor, 0, (s16)(actor->height - actor->heightOffset)) != 0) {
            v[1] = actor->x;
            v[3] = actor->y + actor->height - actor->heightOffset;
            v[5] = actor->z;
            f_SpawnTransientEffectAtFixedPosition(8, v, -0xA);
            actor->subState = 0;
        }
        break;
    }
}

/* Runs the linked or detached Rare Shrimp actor lifecycle. The linked form follows the aquatic plant until
 * its destruction state advances; the collectable phase grants item 0x3B with a message and sets
 * RareShrimpCrabSquidProgress bit 0. */
void f_UpdateKujaraSummitRareShrimpActor(Actor *actor) {
    u8 *o;
    u8 *p;
    u8 *g;
    s32 st;
    st = actor->state;
    switch (st) {
    case 0:
        actor->state = 1;
        AS_S32(actor->resource) = g_FileTableEntry10;
        f_StartActorTimedFrameSequence(actor, D_80140E40_u8Array, 5);
        actor->renderMode = 0;
        actor->spriteClut = 0;
        actor->renderKind = 0x10;
        actor->unk5A = 0;
        actor->unk47 = 0;
        actor->partFrame = 0;
        /* on its plant, or already on the ground */
        if (actor->subtype == 0) {
            p = actor->linked;
            actor->unk60 = 0;
            actor->unk62 = -(S16_AT(p, 0x84) / 2);
            actor->unk64 = 0;
            actor->x = U16_AT(p, 0x2E);
            actor->y = U16_AT(p, 0x32) + actor->unk62;
            actor->z = U16_AT(p, 0x36);
        } else {
            actor->x = 0x3A80;
            actor->y = -0x2C56;
            actor->flags = 1;
            actor->z = 0x2936;
        }
        actor->radius = 0x20;
        actor->width = 0x40;
        actor->heightOffset = 0x40;
        actor->height = 0x80;
        break;
    case 1:
        switch (actor->subtype) {
        case 0: /* on the plant */
            o = actor->linked;
            switch (actor->behaviour) {
            case 0:
                /* The plant is broken: falls. */
                if (D_800BF9CC & 0x80) {
                    actor->behaviour = 2;
                    actor->subState = 0;
                    actor->step = 0;
                    actor->flags = 1;
                } else if (o[0x5F] != 0 && S16_AT(o, 0x62) != 0) {
                    /* The plant moves: the shrimp bounces on it. */
                    actor->behaviour = 1;
                    actor->subState = 0;
                    actor->step = 0;
                }
                break;
            case 1:
                f_UpdateRareSquidOnGear(actor, o);
                break;
            case 2: /* falling */
                actor->y += 0x10;
                f_ResolveActorAreaPlanePosition(actor);
                if (f_ProbeActorTerrainAlongFacing(actor, 0, (s16)(actor->height - actor->heightOffset)) != 0) {
                    f_SpawnTransientEffectAtFixedPosition(8, POS(actor), -0xA);
                    actor->subtype = 1;
                    actor->flags = 1;
                    actor->behaviour = 0;
                    actor->subState = 0;
                    actor->step = 0;
                }
                break;
            }
            break;
        case 1: /* on the ground */
            f_UpdateKujaraSummitRareShrimpFallingMotion(actor);
            break;
        }
        f_TestAndQueueActorForRender(actor);
        f_AdvanceActorTimedFrameSequence(actor);
        break;
    case 2: /* grabbed: item 0x3B */
        if (f_TestAndQueueActorForRender(actor) != 0) {
            f_AdvanceActorTimedFrameSequence(actor);
        }
        switch (actor->subState) {
        case 0:
        case 1:
        case 4:
        case 5:
        case 6:
            break;
        case 2:
            actor->subState++;
            break;
        case 3:
            f_AddItemWithMessage(0x3B, 1);
            f_DespawnGrabbedItem(actor);
            actor->state = 3;
            g = (u8 *)&g_GameState;
            g[0x1D9] |= 1;
            break;
        }
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

/* Allocates the Rare Shrimp actor only while progress bit 0 is clear. Spawn mode 0 links it to the parent
 * plant; mode 1 is used by the area placement loader after the plant-destruction bit is set. */
u8 *f_SpawnKujaraSummitRareShrimpActor(Actor *a0, s32 a1)
{
    Actor *r;

    if (D_800BFA49 & 1) {
        return 0;
    }
    r = f_AllocateActor(a0, 0, 2, 0x50);
    if (r) {
        r->callback = f_UpdateKujaraSummitRareShrimpActor;
        r->subtype = a1;
    }
    return r;
}

void f_UpdateRareSquidStates(Actor *actor, u8 *b) {
    switch (actor->behaviour) {
    case 0:
        if (D_800BF9CC & 0x80) {
            actor->behaviour = 2;
            actor->subState = 0;
            actor->step = 0;
            actor->flags = 1;
        } else if (b[0x5F] != 0 && S16_AT(b, 0x62) != 0) {
            actor->behaviour = 1;
            actor->subState = 0;
            actor->step = 0;
        }
        break;
    case 1:
        ((void (*)())f_UpdateRareSquidOnGear)(actor);
        break;
    case 2:
        actor->y += 0x10;
        f_ResolveActorAreaPlanePosition(actor);
        if (f_ProbeActorTerrainAlongFacing(actor, 0, (s16)(actor->height - actor->heightOffset)) != 0) {
            f_SpawnTransientEffectAtFixedPosition(8, POS(actor), -0xA);
            actor->subtype = 1;
            actor->flags = 1;
            actor->behaviour = 0;
            actor->subState = 0;
            actor->step = 0;
        }
        break;
    }
}

void f_CollectRareSquid(Actor *actor) {
    f_AddItemWithMessage(0x3B, 1);
    f_DespawnGrabbedItem(actor);
    actor->state = 3;
    g_GameState.pad1[0x1D8] |= 1;
}

/* Main lifecycle for the destructible aquatic plant used by Secret of the Aquatic Plant, dispatching idle,
 * hit, destruction, effects, rendering, and cleanup phases. */
void f_UpdateAquaticPlantActor(Actor *actor) {
    s32 st = actor->state;
    s32 r = 0;
    switch (st) {
    case 0:
        f_InitializeAquaticPlantActor(actor);
        break;
    case 1:
        f_TestAndQueueActorForRender(actor);
        if (actor->unk62 != 0 && g_TimeStopped == 0) {
            switch (actor->subState) {
            case 0:
                r = f_UpdateAquaticPlantState1_0(actor);
                if (r != st) {
                    f_UpdateAquaticPlantIdle(actor);
                }
                break;
            case 3:
                f_UpdateAquaticPlantGrabMotion(actor);
                break;
            case 4:
                f_ReleaseAquaticPlantGrab(actor);
                break;
            }
            if (r == 0) {
                f_UpdateAquaticPlantRotationKick(actor);
                f_UpdateAquaticPlantHitWobbleAndDrop(actor);
            }
        }
        actor->onGround = 0;
        if (actor->active != 0) {
            f_UpdateActorScaledOffsetModelTransforms(actor);
        }
        break;
    case 2:
        switch (actor->subState) {
        case 0:
        case 1:
        case 3:
        case 4:
        case 6:
        case 7:
            break;
        case 5:
        case 8:
            f_ResetAquaticPlantToActiveState(actor);
            break;
        case 2:
            f_CompleteAquaticPlantDestruction(actor);
            break;
        }
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

typedef struct { u8 f0, f1, f2, f3, f4; } TA;
void f_InitializeAquaticPlantActor(Actor *actor) {
    s32 x, y; u8 st;
    if (g_PurifiedAreas & 0x20) {
        if (f_InitializeSinglePartActorModel(actor, 0xC, 0x52) != 0) return;
        actor->unk62 = 1;
    } else {
        if (f_InitializeSinglePartActorModel(actor, 0xC, 0x51) != 0) return;
        actor->unk62 = 0;
    }
    S16_AT(actor->parts[0], 0x38) = 0x1000;
    S16_AT(actor->parts[0], 0x3A) = 0x1000;
    st = actor->state;
    actor->unk64 = 0x1000;
    actor->unk66 = 0x1000;
    actor->scaleZ = 0x1000;
    actor->scaleY = 0x1000;
    actor->scaleX = 0x1000;
    actor->timer = 0x14;
    { register s32 one __asm__("$3") = 1; actor->flags = one; }
    actor->unk6C = 0;
    actor->scriptArg2 = 0;
    S16_AT(actor, 0x78) = 0;
    S16_AT(actor, 0x7A) = 0;
    actor->onGround = 0;
    actor->hitAngle = 0;
    actor->behaviour = 0;
    actor->contactSide = 0;
    actor->state = st + 1;
    U16_AT(actor->parts[0], 0x3C) = U16_AT(actor->parts[0], 0x38);
    f_UpdateAquaticPlantCollisionBounds(actor);
    if (f_ResolveActorTerrainSurfaceOrientation(actor) != 0) {
        x = g_GroundYaw;
        y = g_GroundPitch;
        actor->rotY = x;
        actor->rotZ = y & 0xFFF;
    }
    f_UpdateActorScaledOffsetModelTransforms(actor);
    f_SpawnKujaraSummitRareShrimpActor(actor, 0);
}

typedef struct { u8 pad[0x48]; s32 unk48; } AreaState808;
extern s8 g_FrameCounter[];
typedef struct { s16 x, y, z; } AreaVec3s;
extern AreaVec3s D_8013EED8[];
/* Advances the plant's idle scale pattern every 16 frames after its initial delay, classifies current
 * contact, and starts the grabbed-motion phase when contact is present. */
void f_UpdateAquaticPlantIdle(u8 *a) {
    s16 i;

    switch (a[6]) {
    case 0:
        if (--S16_AT(a, 0x40) <= 0) {
            a[6]++;
        }
        break;
    case 1:
        if (!(*(u16 *)g_FrameCounter & 0xF)) {
            S16_AT(a, 0xB8) = D_8013EED8[S16_AT(a, 0x7A)].x;
            S16_AT(a, 0xBA) = D_8013EED8[S16_AT(a, 0x7A)].y;
            S16_AT(a, 0xBC) = D_8013EED8[S16_AT(a, 0x7A)].z;
            S16_AT(a, 0x7A) = (S16_AT(a, 0x7A) + 1) & 7;
        }
        break;
    }
    if ((s16)f_ClassifyAquaticPlantContact(a)) {
        f_ConfigureAquaticPlantMotion(a, 0);
        a[5] = 3;
        a[6] = 0;
        S16_AT(a, 0x6C) = 0;
    }
}

extern u8 g_SceneState_u8Array[];
#define C0(p) PTR_AT(p, 0xC0)
/* Consumes hit input and applies damped alternating rotation. A hit with bit 7 set can spawn area-indexed
 * persistent pickup selector 0x0D once, transferring the wobble direction to the spawned object. */
void f_UpdateAquaticPlantHitWobbleAndDrop(Actor *actor)
{
    s16 s = actor->scriptArg2;
    u8 *g;
    u8 *e = NULL;

    switch (s) {
    case 0:
        if (actor->hitAngle == 0) {
            return;
        }
        actor->scriptArg2++;
        break;
    case 1:
        if (actor->hitAngle & 0x80) {
            S16_AT(actor, 0x48) = S16_AT(actor, 0x4C) = 0x200;
            g = g_SceneState_u8Array;
            if (S32_AT(g, 0x64) == 0) {
                e = (u8 *)f_SpawnAreaIndexedPersistentPickupOnce(actor, 0xD);
                S32_AT(g, 0x64) = s;
            }
        } else {
            S16_AT(actor, 0x48) = S16_AT(actor, 0x4C) = 0x180;
        }
        actor->unk52 = -8;
        if (f_TestWrappedAngleSide(actor->animation << 4, actor->rotY, 1)) {
            S16_AT(actor, 0x4C) = -S16_AT(actor, 0x4C);
            actor->unk52 = -actor->unk52;
        }
        if (e != NULL) {
            S16_AT(e, 0x78) = S16_AT(actor, 0x4C);
        }
        actor->hitAngle = 0;
        actor->contactSide = 1;
        if (actor->active) {
            f_PlaySoundEffect(0xF, -5, 0);
        }
        actor->scriptArg2++;
        break;
    case 2:
        S16_AT(C0((u8 *)actor), 0xC) += S16_AT(actor, 0x4C);
        if (S16_AT(C0((u8 *)actor), 0xC) < -S16_AT(actor, 0x48) || S16_AT(actor, 0x48) < S16_AT(C0((u8 *)actor), 0xC)) {
            if (S16_AT(actor, 0x4C) > 0) {
                S16_AT(C0((u8 *)actor), 0xC) = S16_AT(actor, 0x48);
            } else {
                S16_AT(C0((u8 *)actor), 0xC) = -S16_AT(actor, 0x48);
            }
            S16_AT(actor, 0x48) -= 0x18;
            if (S16_AT(actor, 0x48) <= 0) {
                S16_AT(C0((u8 *)actor), 0xC) = 0;
                actor->scriptArg2 = 0;
                break;
            }
            if (S16_AT(actor, 0x48) <= 0xA0) {
                actor->contactSide = 0;
            }
            S16_AT(actor, 0x4C) = -S16_AT(actor, 0x4C);
            actor->unk52 = -actor->unk52;
        }
        S16_AT(actor, 0x4C) += actor->unk52;
        if (S16_AT(actor, 0x4C) > 0 && S16_AT(actor, 0x4C) < 0x60) {
            S16_AT(actor, 0x4C) = 0x60;
        } else if (S16_AT(actor, 0x4C) < 0) {
            if (S16_AT(actor, 0x4C) > -0x60) {
                S16_AT(actor, 0x4C) = -0x60;
            }
        }
        break;
    }
    if (actor->hitAngle) {
        actor->scriptArg2 = 1;
    }
}

/* Oscillates the child model's scale during the plant's grab phase, adjusts Tomba's depth on active contact,
 * and transitions either back to idle or toward the release phase. */
void f_UpdateAquaticPlantGrabMotion(Actor *actor)
{
    s32 r = 0;
    s32 t;
    Tomba *tomba;

    switch (actor->step) {
    case 0:
        U16_AT(actor->parts[0], 0x38) += actor->unk4E;
        U16_AT(actor->parts[0], 0x3A) -= actor->unk50;
        if (U16_AT(actor->parts[0], 0x3A) < actor->scriptArg1 - actor->timer) {
            U16_AT(actor->parts[0], 0x3A) = actor->scriptArg1 - actor->timer;
            r = 1;
        }
        t = r;
        break;
    case 1:
        U16_AT(actor->parts[0], 0x38) -= actor->unk4E;
        U16_AT(actor->parts[0], 0x3A) += actor->unk50;
        if (actor->scriptArg1 + actor->timer < U16_AT(actor->parts[0], 0x3A)) {
            U16_AT(actor->parts[0], 0x3A) = actor->scriptArg1 + actor->timer;
            r = 1;
        }
        t = r;
        break;
    default:
        t = r;
    }
    if (t) {
        actor->timer -= actor->velY;
        if (actor->timer <= 0) {
            U16_AT(actor->parts[0], 0x3A) = actor->scriptArg1;
            if (actor->unk6C != 0) {
                U16_AT(actor->parts[0], 0x38) = actor->unk64;
                U16_AT(actor->parts[0], 0x3A) = actor->unk66;
                actor->subState = 0;
                actor->step = 0;
                actor->timer = 0x14;
            } else {
                actor->subState = 4;
            }
            return;
        }
        actor->step = 1 - actor->step;
    }
    if (actor->unk6C == 0) {
        if (actor->behaviour == 0) {
            if (actor->onGround != 0 && actor->step == 0) {
                tomba = g_Tomba;
                if (!(tomba->airState & 1) && tomba->supportKind == 0) {
                    tomba->y += 5;
                }
            }
        } else {
            f_ConfigureAquaticPlantMotion(actor, actor->behaviour);
            actor->step = 1;
            actor->unk6C = 1;
        }
    } else if ((s16)f_ClassifyAquaticPlantContact(actor)) {
        U16_AT(actor->parts[0], 0x38) = actor->unk64;
        U16_AT(actor->parts[0], 0x3A) = actor->unk66;
        f_ConfigureAquaticPlantMotion(actor, 0);
        actor->step = 0;
        actor->unk6C = 0;
    }
    if (actor->unk50 > 0x20) {
        actor->unk50--;
    }
    f_UpdateAquaticPlantCollisionBounds(actor);
}

/* When the plant's active contact flag clears, configures return motion and re-enters the grabbed-motion
 * phase in release mode. */
void f_ReleaseAquaticPlantGrab(Actor *actor)
{
    if (actor->onGround == 0) {
        f_ConfigureAquaticPlantMotion(actor, 1);
        actor->subState = 3;
        actor->step = 1;
        actor->unk6C = 1;
    }
}

/* Spawns plant-break effects, starts Secret of the Aquatic Plant (event 0x7F), records the final plant bit,
 * increments the destruction count, and queues the ten-plant message.\n\nEvent ownership atlas: starts 0x7F
 * Secret of the Aquatic Plant. */
void f_CompleteAquaticPlantDestruction(Actor *actor) {
    f_SpawnEffectTemplateInstances(S32_AT(actor->parts[0], 0x40), POS(actor), 0xA00, 0x24);
    f_PlaySoundEffect(0xC, 0, 0);
    actor->y -= 0x96;
    f_SpawnEffectTemplateInstances(S32_AT(actor->parts[0], 0x40), POS(actor), 0xA00, 0x2C);
    f_PlaySoundEffect(0xC, 0, 0);
    if (f_StartEvent(0x7F) >= 0) {
        g_GameState.pad1[0x15B] |= 0x80;
        if (++g_GameState.pad1[0x1C0] >= 10) {
            f_QueueResourceMessage(0x6E, 0x41);
        }
    }
    actor->state = 3;
}

/* Applies a direction-dependent rotation kick to the child model, damps its angular velocity by eight each
 * update, and resets the kick when a fresh hit arrives. */
void f_UpdateAquaticPlantRotationKick(Actor *actor)
{
    switch (S16_AT(actor, 0x78)) {
    case 1:
        S16_AT(C0((u8 *)actor), 0xC) += S16_AT(C0((u8 *)actor), 0x14);
        S16_AT(C0((u8 *)actor), 0x14) -= 8;
        if (S16_AT(C0((u8 *)actor), 0x14) < -0x20) {
            S16_AT(actor, 0x78) = 0;
            S16_AT(C0((u8 *)actor), 0xC) = 0;
        }
        break;
    case 2:
        S16_AT(C0((u8 *)actor), 0xC) -= S16_AT(C0((u8 *)actor), 0x14);
        S16_AT(C0((u8 *)actor), 0x14) -= 8;
        if (S16_AT(C0((u8 *)actor), 0x14) < -0x20) {
            S16_AT(actor, 0x78) = 0;
            S16_AT(C0((u8 *)actor), 0xC) = 0;
        }
        break;
    }
    if (actor->hitAngle) {
        S16_AT(actor, 0x78) = 0;
        S16_AT(C0((u8 *)actor), 0xC) = 0;
    }
}

/* Selects one of three scale-motion profiles by setting velocity, amplitude, center, and step size for idle
 * contact, release, or fast-return motion. */
void f_ConfigureAquaticPlantMotion(Actor *actor, s16 b)
{
    s32 v = 0x50;

    actor->unk4E = v;
    actor->unk50 = v;
    switch (b) {
    case 0:
        actor->velY = 0x10;
        actor->scriptArg1 = actor->unk66 - (actor->unk66 >> 4);
        actor->timer = actor->unk66 >> 5;
        break;
    case 1:
        actor->scriptArg1 = actor->unk66;
        actor->timer = actor->unk66 >> 5;
        actor->timer += actor->unk66 >> 6;
        actor->velY = 0x20;
        break;
    case 2:
        actor->scriptArg1 = actor->unk66;
        actor->timer = actor->unk66 >> 3;
        actor->unk4E += 0x70;
        actor->unk50 += 0x70;
        actor->velY = 0x40;
        break;
    }
}

/* Returns zero with no active contact; otherwise classifies the contact direction into rotation-kick state 1
 * or 2 and initializes the child model's angular velocity. */
s32 f_ClassifyAquaticPlantContact(Actor *actor)
{
    s16 v;

    if (actor->onGround != 0) {
    if (S16_AT(actor, 0x78) == 0) {
        v = actor->speed;
        if (v > 0) {
            S16_AT(actor, 0x78) = 1;
            *(s16 *)(actor->parts[0] + 0x14) = 0x20;
        } else if (v < 0) {
            S16_AT(actor, 0x78) = 2;
            *(s16 *)(actor->parts[0] + 0x14) = 0x20;
        }
    }
    return 1;
    }
    return 0;
}

/* Recomputes the plant's horizontal and vertical contact bounds from the child model's current X/Y scale. */
void f_UpdateAquaticPlantCollisionBounds(Actor *actor) {
    s32 temp_v0_2;
    u32 temp_v0;

    temp_v0 = (u16) U16_AT(actor->parts[0], 0x38) >> 5;
    actor->radius = (s16) temp_v0;
    actor->width = (s16) (temp_v0 * 2);
    temp_v0_2 = (s32) (U16_AT(actor->parts[0], 0x3A) * 0x113) >> 0xC;
    actor->heightOffset = (s16) temp_v0_2;
    actor->height = (s16) (temp_v0_2 + 0x32);
}

/* Restores lifecycle state 1 after a later plant phase. On its first invocation it switches the child model
 * to variant 0x52, emits effect 0x24, then clears hit and motion phases. */
void f_ResetAquaticPlantToActiveState(Actor *actor) {
    if (actor->unk62 == 0) {
        actor->unk62 = 1;
        f_SetActorPartModel(AS_S32(actor->parts[0]), 0xC, 0x52);
        f_SpawnTransientEffectAtFixedPosition(0x24, POS(actor), -0xA);
    }
    actor->hitAngle = 0;
    actor->flags = 1;
    actor->state = 1;
    actor->subState = 0;
    actor->step = 0;
}

extern s8 g_TombaZone_s8Array[];
s32 f_UpdateAquaticPlantState1_0(Actor *actor) {
    if ((g_PurifiedAreas & 0x20) || (actor->zone == *((u8 *)g_TombaZone_s8Array))) {
        return 0;
    }
    actor->unk62 = 0;
    f_SetActorPartModel(AS_S32(actor->parts[0]), 0xC, 0x51);
    return 1;
}

typedef struct { s16 v0, v1, v2, v3, v4; } Gear8012809C;
extern s16 g_FreeModelPartCount;
extern Gear8012809C D_8013EF08[];
#define PART(a, i) (((u8 **)((a) + 0xC0))[i])
extern u8 D_8013EF30[];
extern u8 D_800BF9BE;
/* Runs the four-part Kujara Summit mechanism linked to the Hexagon Gear and Raise the Ladder. It tracks
 * gear/ladder progress bits 1-3, enables an interaction when the cog has not been removed, starts a script,
 * and changes its model while setting RemovedCogs bit 1 once the Hexagon Gear is present. */
void f_UpdateKujaraSummitHexagonGearMechanismActor(Actor *actor)
{
    s32 i;
    s16 n;
    u8 *q;
    Tomba *tomba;

    switch (actor->state) {
    case 0:
        n = 4;
        actor->partFrame = n;
        /* no room for its four pieces */
        if (g_FreeModelPartCount < 4) {
            actor->state = 3;
            break;
        }
        actor->partCount = 4;
        actor->renderMode = 0;
        actor->renderKind = 0;
        actor->state++;
        /* the pieces, from a table */
        for (i = 0; i < actor->partFrame; i++) {
            q = (u8 *)f_AllocateActorModelPart();
            PART((u8 *)actor, i) = q;
            S16_AT(q, 6) = D_8013EF08[i].v0;
            S16_AT(PART((u8 *)actor, i), 0) = D_8013EF08[i].v1;
            S16_AT(PART((u8 *)actor, i), 2) = D_8013EF08[i].v2;
            S16_AT(PART((u8 *)actor, i), 4) = D_8013EF08[i].v3;
            S16_AT(PART((u8 *)actor, i), 8) = 0;
            S16_AT(PART((u8 *)actor, i), 0xA) = 0;
            S16_AT(PART((u8 *)actor, i), 0xC) = 0;
            f_SetActorPartModel(PART((u8 *)actor, i), 0xC, D_8013EF08[i].v4);
        }
        break;
    case 1:
        if (f_TestAndQueueActorForRender(actor) != 0) {
            f_UpdateActorUnscaledModelTransforms(actor);
        }
        switch (actor->subState) {
        case 0: {
            /* event byte 0x5E done: the gear can be taken */
            u8 *g = (u8 *)&g_GameState;
            if (g[0x5E] == 0xFF) {
                if (g[0xC7] == 0) {
                    f_SetActorPartModel(actor->parts[0], 0xC, 0xF);
                    actor->subState = 0xA;
                } else if (!(g[0x1DB] & 2)) {
                    /* not taken yet: Tomba can touch it */
                    actor->radius = 0x226;
                    actor->width = 0x44C;
                    actor->heightOffset = 0xC8;
                    actor->flags = 1;
                    actor->height = 0x190;
                    f_SetActorPartModel(actor->parts[0], 0xC, 0xF);
                    actor->subState = 4;
                } else {
                    actor->subState = 0xA;
                }
            } else {
                actor->subState = 1;
            }
            break;
        }
        case 1: /* waiting for the gear to be put in */
            if (D_800BF9BE & 2) {
                f_PlaySoundEffect(0x1A, 0x1B, 0);
                f_SetActorPartModel(actor->parts[0], 0xC, 0xF);
                actor->subState++;
            }
            break;
        case 2: {
            /* The two wheels turn with the ladder until it stops. */
            u8 *g = (u8 *)&g_GameState;
            if (g[0x14E] & 4) {
                if (D_800BF860 != 0) {
                    S16_AT(actor->parts[1], 8) = (0xA00 - (U16_AT(PTR_AT(D_800BF860, 0x38), 2) << 9)) & 0xFFF;
                    U16_AT(actor->parts[2], 8) += 0x60;
                }
                if (g[0x14E] & 8) {
                    u8 *p8 = actor->parts[2];
                    u8 *p4 = actor->parts[1];
                    S16_AT(p8, 8) = 0;
                    S16_AT(p4, 8) = 0;
                    actor->subState = 0xA;
                }
            }
            break;
        }
        case 4: /* the gear is there */
            switch (actor->step) {
            case 0:
                /* Tomba comes: he goes to it and takes it. */
                if (actor->hitAngle == 3) {
                    tomba = g_Tomba;
                    tomba->state = 4;
                    tomba->subState = 0x21;
                    tomba->step = 0;
                    tomba->unk61 = 0;
                    actor->flags = 2;
                    f_BeginScriptedInteractionAudio(1, 1);
                    f_InitializeActorScript(actor, 0, D_8013EF30);
                    actor->scriptStatus = 2;
                    actor->step = 1;
                }
                actor->hitAngle = 0;
                break;
            case 1: {
                /* He has it: the mechanism without the gear. */
                u8 *g = (u8 *)&g_GameState;
                if (g[0x269] != 0) {
                    f_SetActorPartModel(actor->parts[0], 0xC, 0x13);
                    g[0x1DB] |= 2;
                    actor->step++;
                }
            }
            case 2:
                f_RunActorScriptInterpreter(actor);
                if (actor->scriptStatus == 0xFF) {
                    f_EndScriptedInteractionAudio();
                    actor->subState = 0xA;
                    actor->step = 0;
                }
                break;
            }
            break;
        }
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

extern u8 g_InteriorTransition;
s32 f_UpdateDropInEntranceSequence(Actor *actor)
{
    Tomba *tomba = g_Tomba;

    switch (actor->step) {
    case 0:
        if (actor->onGround != 0 && (s8)g_SceneState[5] == 0) {
            actor->step++;
            g_SceneState[0x39] = 1;
            g_SceneState[0x10] = 1;
            g_SceneState[0xF] = actor->subtype;
        }
        break;
    case 1:
        if (g_InsideWeaponlessInterior != 0) {
            actor->step++;
        }
        break;
    case 2:
        if (g_SceneState[0x10] == 2 && g_SceneState[7] == 0) {
            actor->step++;
        }
        break;
    case 3:
        if (actor->y + actor->heightOffset + 200 < tomba->y) {
            actor->step++;
        }
        break;
    case 4:
        if (actor->onGround != 0 && g_SceneState[7] == 0) {
            actor->step++;
            g_SceneState[0x39] = 1;
            g_SceneState[0x10] = 3;
        }
        break;
    case 5:
        if (g_InteriorTransition == 4) {
            actor->step++;
        }
        break;
    case 6:
        if (g_InteriorTransitionGate == 0) {
            actor->step = 0;
            return 1;
        }
        break;
    }
    if (actor->step >= 4) {
        actor->onGround = 0;
    }
    return 0;
}

extern u8 g_GameplayPhase;
static inline s32 DoorReject_8694(Actor *actor)
{
    switch (actor->step) {
    case 0:
        actor->step++;
        f_QueueResourceMessage(0x2B, 0x41);
        f_PlaySoundEffect(0x19, 0, 0xF);
        g_ScriptedInteractionMode = 0;
        break;
    case 1:
        if (actor->onGround == 0 && (g_Tomba_facing & 1) == actor->contactSide) {
            actor->step = 0;
            return 1;
        }
        break;
    }
    return 0;
}
/* Runs the washing-shed entrance interaction and door phases, starts Kujara Washing Shed (event 0x78), and
 * requests interior warp 0x0501 after the shed is unlocked.\n\nEvent ownership atlas: starts 0x78 Kujara
 * Washing Shed. */
void f_UpdateKujaraWashingShedEntrance(u8 *a)
{
    Tomba *tomba = g_Tomba;
    u8 *g;
    s8 *q;

    switch (a[5]) {
    case 0:
        if (g_GameState.pad1[0] == 4) {
            a[5] = 1;
            a[0] = 2;
            S16_AT(a, 0x50) = 0x400;
            f_ApplyInteriorEntranceDoorMirroredYaw(a);
            S16_AT(a, 0x42) = 0xF;
        } else {
            a[5] = 3;
        }
        break;
    case 1:
        if (--S16_AT(a, 0x42) == -1) {
            a[5]++;
        }
        break;
    case 2:
        if (f_CloseInteriorEntranceDoor(a) != 0) {
            a[0] = 1;
            a[5]++;
            g_GameState.pad1[0] = 7;
        }
        break;
    case 3:
        if (a[0x29] != 0 && tomba->onGround != 0 && tomba->forceUpdate == 0) {
            f_StartEvent(0x78);
            if (g_GameState.pad1[0x1A0] == 0) {
                a[5]++;
            } else {
                q = (s8 *)g_SceneState;
                if (q[5] == 0 && ((u8 *)q)[0x31] == 0) {
                    a[5] = 5;
                    g_ScriptedInteractionMode = 2;
                    q[0x16] = 0;
                    f_PrepareInteriorTransition(a);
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
        if (f_OpenInteriorEntranceDoor(a) != 0) {
            a[5]++;
            g = g_SceneState;
            g[7] = 2;
            g[0x31] = 3;
            *(s16 *)(g + 0x32) = 0x501;
        }
        break;
    }
    f_UpdateEntranceContactIndicator(a, 0x57);
}

void f_UpdateWashingShedEntranceDoor(u8 *a)
{
    Tomba *tomba = g_Tomba;
    u8 *g;

    switch (a[5]) {
    case 0:
        if (g_MinigameMenu != 0) {
            a[5] = 3;
            break;
        }
        a[5] = 1;
        *(s16 *)(a + 0x50) = -0x400;
        f_ApplyInteriorEntranceDoorMirroredYaw(a);
        *(s16 *)(a + 0x40) = 0xF;
        break;
    case 1:
        if (--*(s16 *)(a + 0x40) == -1) {
            a[5]++;
        }
        break;
    case 2:
        if (f_CloseInteriorEntranceDoor(a) != 0) {
            a[5]++;
        }
        break;
    case 3:
        if (a[0x29] != 0 && tomba->onGround != 0 && tomba->forceUpdate == 0) {
            g = g_SceneState;
            if (*(s8 *)(g + 5) == 0 && g[0x31] == 0) {
                a[5]++;
                f_PrepareInteriorTransition(a);
                g[7] = 2;
                g[0x31] = 3;
                *(s16 *)(g + 0x32) = 0x504;
            }
        }
        break;
    case 4:
        if (f_OpenInteriorEntranceDoor(a) != 0) {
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
extern s32 (*g_ScriptCommandCallbacks[])(u8 *);
extern int rand(void);
extern u8 *(*D_800A2444[])(void);
extern void SetDrawMode(void *, s32, s32, s32, s32);
static inline s32 step_47c8(Actor *actor)
{
    switch (actor->step) {
    case 0:
        actor->step++;
        f_QueueResourceMessage(0x51, 0x41);
        f_PlaySoundEffect(0x19, 0, 0xF);
        g_ScriptedInteractionMode = 0;
        break;
    case 1:
        if (actor->onGround == 0 && (g_Tomba_facing & 1) == actor->contactSide) {
            actor->step = 0;
            return 1;
        }
        break;
    }
    return 0;
}
/* Runs The Crying Door (event 0x57) interaction, status-dependent messages, camera/door transition phases,
 * and interior-entry state.\n\nEvent ownership atlas: starts 0x57 The Crying Door . */
void f_UpdateCryingDoorEntrance(Actor *actor)
{
    Tomba *tomba = g_Tomba;
    u8 *g = g_SceneState_u8Array;
    u8 f;

    if (g[0xE] != 0 && g[0xF] == actor->subtype) {
        actor->z = actor->unk8C - 0x100;
    } else {
        actor->z = actor->unk8C;
    }
    switch (actor->subState) {
    case 0:
        if (actor->onGround != 0 && (tomba->onGround & 0x80) && tomba->forceUpdate == 0) {
            f_StartEvent(0x57);
            g_ScriptedInteractionMode = 2;
            f = tomba->statusFlags;
            if (f & 2) {
                actor->subState = 1;
                tomba->subState = 0x39;
                tomba->step = 2;
            } else if (f & 1) {
                actor->subState = 4;
                tomba->subState = 0x38;
                tomba->step = 2;
            } else {
                actor->subState = 5;
            }
        }
        break;
    case 2:
        actor->onGround = 1;
        actor->subState++;
        f_PlaySoundEffect(0x94, 0, 0);
        f_QueueResourceMessage(0x50, 0x41);
    case 3:
        if (f_UpdateInteriorEntranceDoorTransition(actor) != 0) {
            actor->subState = 0;
        }
        break;
    case 1:
    case 4:
        if (g_TombaCutsceneControl != 0) {
            actor->subState++;
        }
        break;
    case 5:
        if (step_47c8(actor) != 0) {
            actor->subState = 0;
        } else if ((tomba->statusFlags & 2) && (tomba->onGround & 0x80) && tomba->forceUpdate == 0) {
            D_800BF81E = 0;
            g_ScriptedInteractionMode = 2;
            actor->subState = 2;
            actor->step = 0;
        }
        break;
    }
}

static inline s32 DoorReject_8cf0(Actor *actor)
{
    switch (actor->step) {
    case 0:
        actor->step++;
        f_QueueResourceMessage(0x2B, 0x41);
        f_PlaySoundEffect(0x19, 0, 0xF);
        g_ScriptedInteractionMode = 0;
        break;
    case 1:
        if (actor->onGround == 0 && (g_Tomba_facing & 1) == actor->contactSide) {
            actor->step = 0;
            return 1;
        }
        break;
    }
    return 0;
}
void f_UpdateLockedSummitEntranceDoor(u8 *a)
{
    Tomba *tomba = g_Tomba;
    u8 *g;
    s8 *q;

    switch (a[5]) {
    case 0:
        if (g_GameState.pad1[0] == 8) {
            a[5] = 1;
            a[0] = 2;
            S16_AT(a, 0x50) = 0x400;
            f_ApplyInteriorEntranceDoorMirroredYaw(a);
            S16_AT(a, 0x42) = 0xF;
        } else {
            a[5] = 3;
        }
        break;
    case 1:
        if (--S16_AT(a, 0x42) == -1) {
            a[5]++;
        }
        break;
    case 2:
        if (f_CloseInteriorEntranceDoor(a) != 0) {
            a[0] = 1;
            a[5]++;
            g_GameState.pad1[0] = 5;
        }
        break;
    case 3:
        if (a[0x29] != 0 && tomba->onGround != 0 && tomba->forceUpdate == 0) {
            g_ScriptedInteractionMode = 2;
            if (!(g_PurifiedAreas & 2)) {
                a[5]++;
            } else {
                q = (s8 *)g_SceneState;
                if (q[5] == 0 && ((u8 *)q)[0x31] == 0) {
                    a[5] = 5;
                    a[0] = 2;
                    f_PlaySoundEffect(0x17, 0, 0xF);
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
        if (f_OpenInteriorEntranceDoor(a) != 0) {
            a[5]++;
            g_GameplayPhase = 1;
            g = g_SceneState;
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
extern u8 g_CurrentInterior;
/* Shared A05 interior-entrance lifecycle. Initializes table-selected door models and routes modes to the
 * washing shed, Crying Door, ordinary doors, and related transition handlers.\n\nEvent ownership atlas:
 * completes 0x78 Kujara Washing Shed. */
void f_UpdateKujaraInteriorEntranceActor(Actor *actor) {
    u8 k;

    switch (actor->state) {
    case 0: /* set up; the tables by subtype: model, plane, and the box in front of the door */
        if (f_InitializeSinglePartActorModel(actor, 0xC, D_8013EF58[actor->subtype]) != 0) {
            break;
        }
        actor->state++;
        actor->poolFlags |= 0x80;
        k = D_8013EF64[actor->subtype];
        if (k != 0) {
            actor->zone = k;
            if (D_8013EF70[actor->subtype].x != 0) {
                actor->unk60 = (u16)D_8013EF70[actor->subtype].x - actor->x;
            } else {
                actor->unk60 = D_8013EF70[actor->subtype].x;
            }
            if (D_8013EF70[actor->subtype].z != 0) {
                actor->unk64 = (u16)D_8013EF70[actor->subtype].z - actor->z;
            } else {
                actor->unk64 = D_8013EF70[actor->subtype].z;
            }
            actor->unk62 = D_8013EF70[actor->subtype].y;
            actor->contactSide = D_8013EF70[actor->subtype].b6;
            actor->width = D_8013EF70[actor->subtype].w;
            actor->radius = actor->width / 2;
            {
                u16 hh = D_8013EF70[actor->subtype].h;
                actor->flags = 1;
                actor->height = hh;
            }
            actor->heightOffset = actor->height / 2;
        }
        actor->unk50 = 0;
        actor->onGround = 0;
        actor->unk5A = actor->rotY;
        /* its state: contents, sound, whether it starts open */
        switch (actor->subtype) {
        case 0:
        case 1:
            actor->unkBF = 0;
            actor->partFrame = 0;
            S32_AT(actor->parts[0], 0x40) = 0;
            break;
        case 2:
            actor->animation = 1;
            actor->unkBF = 1;
            actor->unk88 = actor->x;
            actor->unk8A = actor->y;
            actor->unk8C = actor->z;
            {
                u8 *g = g_SceneState;
                /* Tomba has just come out of this door. */
                if (g[0xE] != 0 && g[0xF] == 2) {
                    actor->state = 1;
                    actor->subState = 0;
                    actor->step = 2;
                    f_ApplyInteriorEntranceDoorMirroredYaw(actor);
                }
            }
            break;
        case 3: /* The Kujara Washing Shed is found. */
            S32_AT(actor->parts[0], 0x40) = 0;
            actor->unkBF = 0;
            break;
        case 5:
            actor->animation = 0;
            actor->unkBF = 1;
            f_UpdateEvent(0x78);
            break;
        case 6:
            actor->animation = 1;
            actor->unkBF = 1;
            actor->unk88 = actor->x;
            actor->unk8A = actor->y;
            actor->unk8C = actor->z;
            break;
        case 4:
        case 7:
            actor->animation = 1;
            actor->unkBF = 1;
            break;
        case 8: /* with time stopped, another model */
            actor->animation = 1;
            actor->unkBF = 1;
            if (g_TimeStopped != 0) {
                f_SetActorPartModel(actor->parts[0], 0xC, 0x5E);
            }
            break;
        }
        actor->unk7E = 0;
        actor->unk7C = 0;
        break;
    case 1: /* A>unk7C: is another door in use? */
        switch (actor->unk7C) {
        case 0:
            {
                u8 *g = g_SceneState;
                if (g[0xE] == 0) {
                    goto idle;
                }
                /* Tomba is going through another one: this one can't be used. */
                if (g[0xF] != actor->subtype) {
                    actor->flags = 3;
                    actor->unk7C++;
                }
            }
            break;
        case 1:
            if (g_InsideWeaponlessInterior != 0) {
                goto busy;
            }
            actor->flags = 1;
            actor->unk7C = 0;
            break;
        }
        /* While he is inside, only the door of that interior is drawn. */
        if (g_InsideWeaponlessInterior != 0) {
        busy:
            if (g_CurrentInterior == actor->subtype) {
                f_QueueClass4ActorForRender(actor);
            }
        } else {
        idle:
            f_TestAndQueueActorForRender(actor);
        }
        /* its own update, then the sign over it */
        switch (actor->subtype) {
        case 0:
            f_UpdateInteriorEntranceDoorTransition(actor);
            f_UpdateEntranceContactIndicator(actor, 0x5C);
            break;
        case 1:
            f_UpdateDropInEntranceSequence(actor);
            break;
        case 2: /* This one is drawn somewhere else while he is inside. */
            {
                u8 *g = g_SceneState;
                if (g[0xE] != 0 && g[0xF] == actor->subtype) {
                    actor->x = actor->unk88 - 0x26D;
                    actor->y = actor->unk8A;
                    actor->z = actor->unk8C + 0x394;
                } else {
                    actor->x = actor->unk88;
                    actor->y = actor->unk8A;
                    actor->z = actor->unk8C;
                }
            }
            f_UpdateInteriorEntranceDoorTransition(actor);
            f_UpdateEntranceContactIndicator(actor, 0x58);
            break;
        case 3:
            f_UpdateDropInEntranceSequence(actor);
            f_UpdateEntranceContactIndicator(actor, 0x5A);
            break;
        case 4:
            f_UpdateKujaraWashingShedEntrance(actor);
            break;
        case 5:
            f_UpdateWashingShedEntranceDoor(actor);
            break;
        case 6:
            f_UpdateCryingDoorEntrance(actor);
            break;
        case 7:
            f_UpdateInteriorEntranceDoorTransition(actor);
            f_UpdateEntranceContactIndicator(actor, 0x6E);
            break;
        case 8:
            f_UpdateLockedSummitEntranceDoor(actor);
            break;
        }
        if (actor->active != 0) {
            f_UpdateActorUnscaledModelTransforms(actor);
        }
        actor->onGround = 0;
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

void f_UpdateDoorTransitionWithMarker5C(Actor *actor) {
    f_UpdateInteriorEntranceDoorTransition();
    f_UpdateEntranceContactIndicator(actor, 0x5C);
}

void f_UpdateDropInEntranceSequenceWrapper(void) {
    ((s32 (*)())f_UpdateDropInEntranceSequence)();
}

void f_UpdateMovedDoorTransition(Actor *actor)
{
    u8 *g = g_SceneState;

    if (g[0xE] != 0 && g[0xF] == actor->subtype) {
        actor->x = actor->unk88 - 0x26D;
        actor->y = actor->unk8A;
        actor->z = actor->unk8C + 0x394;
    } else {
        actor->x = actor->unk88;
        actor->y = actor->unk8A;
        actor->z = actor->unk8C;
    }
    f_UpdateInteriorEntranceDoorTransition(actor);
    f_UpdateEntranceContactIndicator(actor, 0x58);
}

void f_UpdateDropInEntranceWithMarker(Actor *actor) {
    ((s32 (*)())f_UpdateDropInEntranceSequence)();
    f_UpdateEntranceContactIndicator(actor, 0x5A);
}

void f_UpdateDoorTransitionWithMarker6E(Actor *actor) {
    f_UpdateInteriorEntranceDoorTransition();
    f_UpdateEntranceContactIndicator(actor, 0x6E);
}

void f_UpdateKujaraEntrancePropActor(Actor *actor) {
    u8 temp_v1;

    temp_v1 = actor->state;
    switch (temp_v1) {                              /* irregular */
    case 0:
        if (f_InitializeSinglePartActorModel(actor, 0xC, 0x21) == 0) {
            actor->renderMode = (u8) (actor->renderMode | 4);
            S8_AT(actor->parts[0], 0x3F) = 0x3C;
            actor->flags = 1;
            actor->radius = 0xA0;
            actor->width = 0x140;
            actor->heightOffset = 0xA0;
            actor->height = 0x140;
            actor->rotZ = 0;
            actor->rotY = 0;
            actor->rotX = 0;
            if (f_ResolveActorAreaPlanePosition(actor) != 0) {
                actor->state = (u8) (actor->state + 1);
                return;
            }
        }
    case 2:
        return;
    case 1:
        if (f_TestAndQueueActorForRender(actor) != 0) {
            f_UpdateActorUnscaledModelTransforms(actor);
            return;
        }
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

void f_UpdateLedgeActor(Actor *actor) {
    u8 temp_v1;

    temp_v1 = actor->state;
    switch (temp_v1) {                              /* irregular */
    case 0:
        actor->radius = 0x40;
        actor->width = 0x80;
        actor->heightOffset = 0x1F4;
        actor->partFrame = 0;
        actor->partCount = 0;
        actor->flags = 1;
        actor->renderKind = 0;
        actor->onGround = 0;
        actor->height = 0x2BC;
        actor->state = (u8) (actor->state + 1);
        return;
    case 1:
        f_TestAndQueueActorForRender(actor);
        actor->onGround = 0;
        return;
    case 3:
        f_DestroyActor(actor);
        /* fallthrough */
    case 2:
        return;
    }
}

/* f_PlaceRanchHandZone, inlined */
static inline void Init_97EC(Actor *actor) {
    actor->radius = 0x8C;
    actor->width = 0x118;
    actor->heightOffset = 0x1F4;
    actor->height = 0x3E8;
    actor->zone = 4;
    POS_X(actor) = 0x35200000;
    POS_Y(actor) = 0xCEC80000;
    POS_Z(actor) = 0x35E80000;
}
void f_UpdateRanchHandHeldPropActor(Actor *actor)
{
    switch (actor->state) {
    case 0:
        actor->partFrame = 0;
        actor->partCount = 0;
        actor->flags = 1;
        actor->renderKind = 0;
        actor->behaviour = 0;
        actor->onGround = 0;
        actor->state++;
        if (actor->subtype == 0) {
            Init_97EC(actor);
        }
        actor->unk60 = actor->subtype;
        actor->subtype = 2;
        f_UpdateActorUnscaledModelTransforms(actor);
        break;
    case 1:
        f_TestAndQueueActorForRender(actor);
        break;
    case 2:
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

void f_PlaceRanchHandZone(void *arg0) {
    S16_AT(arg0, 0x80) = 0x8C;
    S16_AT(arg0, 0x82) = 0x118;
    S16_AT(arg0, 0x84) = 0x1F4;
    S16_AT(arg0, 0x86) = 0x3E8;
    S8_AT(arg0, 0x2A) = 4;
    S32_AT(arg0, 0x2C) = 0x35200000;
    S32_AT(arg0, 0x30) = 0xCEC80000;
    S32_AT(arg0, 0x34) = 0x35E80000;
}

void f_UpdateRanchHandHeldPropActor();
u8 *f_SpawnRanchHandHeldPropActor(Actor *a0, u8 a1)
{
    Actor *r = f_AllocateActor(0, 1, 4, 0x1F);

    if (r == 0) {
        return 0;
    }
    r->callback = f_UpdateRanchHandHeldPropActor;
    r->subtype = a1;
    r->rotZ = 0;
    r->rotY = 0;
    r->rotX = 0;
    AS_VOIDP(r->linked) = a0;
    r->poolFlags |= 0x80;
    return r;
}

typedef struct { s16 pad0, a, pad1, b, pad2, c; } V264;
extern u8 g_AreaSection;
s32 f_UpdateSummitLiftState0_1(u8 *a) {
    V264 v;
    Tomba *tomba = g_Tomba;
    u16 x, z;
    switch (a[6]) {
    case 0:
        if (g_AreaSection != 0) {
            return 1;
        }
        a[6] = 1;
        S16_AT(a, 0x40) = 8;
        S16_AT(PTR_AT(a, 0xC0), 2) += 0x190;
        x = U16_AT(a, 0x2E);
        tomba->x = x;
        tomba->y = U16_AT(a, 0x32) + U16_AT(PTR_AT(a, 0xC0), 2) - tomba->heightOffset;
        z = U16_AT(a, 0x36);
        v.a = x;
        v.b = -0x1BF8;
        tomba->z = z;
        v.c = z;
        f_SetCameraFocusPosition(&v);
        {
        u8 *c = g_CameraState_u8Array;
        S16_AT(c, 0x6C) = 0x6D6;
        S16_AT(c, 0x6E) = 0x40;
        c[0x64] = 1;
        S16_AT(c, 0x70) = 0xC00;
        f_MoveCameraPositionAndRebuildView(c, c + 0x38);
        }
        break;
    case 1:
        if (--S16_AT(a, 0x40) == -1) {
            S16_AT(a, 0x40) = 0x28;
            a[6]++;
        }
        break;
    case 2:
        S16_AT(PTR_AT(a, 0xC0), 2) -= 0xA;
        tomba->y -= 0xA;
        if (--S16_AT(a, 0x40) == 0) {
            u8 *c;
            a[6]++;
            c = g_CameraState_u8Array;
            c[0x64] = 0;
            S16_AT(c, 0xA) = tomba->x;
            S16_AT(c, 0xE) = tomba->y;
            S16_AT(c, 0x12) = tomba->z;
        }
        break;
    case 3:
        tomba->state = 4;
        tomba->subState = 0x24;
        tomba->step = 4;
        tomba->subStep = 0;
        g_ScriptedInteractionMode = 0;
        a[0x29] = 0;
        f_PlaySoundEffect(0x10, 0xE, -0x14);
        return 1;
    }
    if (a[6] != 0 && (u16)(g_FrameCounter_u16 % 10) == 0) {
        f_PlaySoundEffect(0x36, -9, -0x3C);
    }
    return 0;
}

#define E8(o) MEMBER_AT(u8, g_CameraState_u8Array, o)
s32 f_UpdateSummitLiftState1(u8 *a)
{
    Tomba *tomba = g_Tomba;
    u8 *m;
    u8 *g;
    u8 *h;
    s32 st;

    st = a[6];
    switch (st) {
    case 0:
        if (tomba->zone == 1 && tomba->z < S16_AT(a, 0x36)) {
            tomba->z = U16_AT(a, 0x36);
            if (g_TimeStopped == 0 && tomba->onGround != 0 && tomba->forceUpdate == 0) {
                g = g_SceneState;
                if (*(s8 *)(g + 5) == 0 && g[0x31] == 0) {
                    g_ScriptedInteractionMode = 2;
                    a[6]++;
                    f_SetCameraFocusPosition(POS(tomba));
                    E16(0x6C) = 0x6D6;
                    E8(0x64) = 1;
                    E16(0x6E) = 0x40;
                    E16(0x70) = 0xC00;
                    S16_AT(a, 0x40) = 0xF;
                    f_SetTombaAnimationIfChanged(tomba, 2, 6);
                    tomba->state = 4;
                    tomba->subState = 0x21;
                    tomba->step = 0;
                    tomba->rotY = 0xC00;
                }
            }
        }
        break;
    case 1:
        m = *(u8 **)(a + 0xC0);
        U16_AT(m, 2) += 0xA;
        tomba->y += 0xA;
        if (--S16_AT(a, 0x40) == -1) {
            a[6]++;
        }
        break;
    case 2:
        g_GameplayPhase = 4;
        h = g_SceneState;
        h[7] = st;
        h[0x31] = 1;
        U16_AT(h, 0x32) = 0x406;
        a[6]++;
        break;
    case 3:
        U16_AT(*(u8 **)(a + 0xC0), 2) += 0xA;
        tomba->y += 0xA;
        break;
    }
    if (a[6] != 0) {
        if (g_FrameCounter_u16 % 10 == 0) {
            f_PlaySoundEffect(0x36, -9, -0x3C);
        }
    }
}

typedef struct { s16 v0, v1, v2, v3, v4; } G5;
extern G5 D_8013EFDC[];
void f_UpdateSummitLiftActor(Actor *actor) {
    s32 i;
    u8 *q;
    s16 n;

    switch (actor->state) {
    case 0:
        switch (actor->subState) {
        case 0:
            n = 2;
            actor->partFrame = n;
            if (g_FreeModelPartCount < 2) {
                actor->state = 3;
                break;
            }
            actor->partCount = 2;
            actor->renderMode = 4;
            actor->renderKind = 0xF;
            actor->scaleX = 0xE00;
            actor->scaleY = 0x1000;
            actor->scaleZ = 0x1000;
            actor->subState++;
            for (i = 0; i < actor->partFrame; i++) {
                q = (u8 *)f_AllocateActorModelPart();
                PART((u8 *)actor, i) = q;
                S16_AT(q, 6) = D_8013EFDC[i].v0;
                S16_AT(PART((u8 *)actor, i), 0) = D_8013EFDC[i].v1;
                S16_AT(PART((u8 *)actor, i), 2) = D_8013EFDC[i].v2;
                S16_AT(PART((u8 *)actor, i), 4) = D_8013EFDC[i].v3;
                S16_AT(PART((u8 *)actor, i), 8) = 0;
                S16_AT(PART((u8 *)actor, i), 0xA) = 0;
                S16_AT(PART((u8 *)actor, i), 0xC) = 0;
                S16_AT(PART((u8 *)actor, i), 0x38) = 0x1000;
                S16_AT(PART((u8 *)actor, i), 0x3A) = 0x1000;
                S16_AT(PART((u8 *)actor, i), 0x3C) = 0x1000;
                f_SetActorPartModel(PART((u8 *)actor, i), 0xC, D_8013EFDC[i].v4);
            }
            PART((u8 *)actor, 0)[0x3F] = 0x30;
            PART((u8 *)actor, 1)[0x3F] = 0;
            S16_AT(PART((u8 *)actor, 1), 0x38) = 0x400;
            break;
        case 1:
            if (f_UpdateSummitLiftState0_1(actor) != 0) {
                actor->state = 1;
                actor->subState = 0;
                actor->step = 0;
            }
            f_TestAndQueueActorForRender(actor);
            f_UpdateActorScaledModelTransforms(actor);
            break;
        }
        break;
    case 1:
        f_UpdateSummitLiftState1(actor);
        if (f_TestAndQueueActorForRender(actor) != 0) {
            f_UpdateActorScaledModelTransforms(actor);
        }
        actor->onGround = 0;
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

void f_InitializeIceActor(Actor *actor) {
    s32 n;
    s32 r;
    u8 t = actor->subtype & 0x1F;
    do {
        n = t;
    } while (0);
    AS_S32(actor->linked) = 0;
    if (t > 0 && t < 0x20) {
        r = f_SpawnBlockContents(actor, n);
        AS_S32(actor->linked) = r;
        if (r == 0) {
            n = 0;
            actor->subtype &= 0xE0;
        }
    }
    if (n == 0x18) {
        r = f_InitializeSinglePartActorModel(actor, 0xC, 0x22);
    } else {
        r = f_InitializeSinglePartActorModel(actor, 0xC, 0x24);
    }
    if (r) {
        return;
    }
    actor->flags = 1;
    actor->radius = 0xA0;
    actor->width = 0x140;
    actor->heightOffset = 0xA0;
    actor->height = 0x140;
    actor->rotZ = 0;
    actor->rotX = 0;
    actor->speed = 0;
    if (!f_ResolveActorAreaPlanePosition(actor)) {
        return;
    }
    f_ApplyAreaPlaneDirectionToActor(actor);
    r = g_GroundYaw;
    actor->unk62 = 0;
    actor->mirrored = 0;
    actor->unk60 = r;
    f_ApplyActorOrientationToRotation(actor, 0);
    actor->onGround = 0;
    if (f_DropIceBlockToGround(actor)) {
        actor->unk62 = g_GroundPitch;
        actor->rotZ = g_GroundPitch;
    }
    f_UpdateActorUnscaledModelTransforms(actor);
    S16_AT(actor, 0x50) = 0;
    actor->contactSide = 0;
    actor->onGround = 0;
    S16_AT(actor, 0x64) = 0;
    S16_AT(actor, 0x66) = 0;
    if (!(g_PurifiedAreas & 0x20)) {
        actor->state = 1;
        return;
    }
    if (n == 0x18) {
        actor->state = 1;
        S16_AT(actor, 0x66) = 1;
    } else {
        actor->state = 4;
    }
}

#define ABS(x) ((x) < 0 ? -(x) : (x))
/* The ground under the ice block: it tests three points of its base and leans to the side with no ground
 * under it. */
s32 f_DropIceBlockToGround(Actor *actor)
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

    /* on another body: nothing to do */
    if (actor->onGround & 0x80) {
        goto end;
    }
    actor->y = AS_U16(actor->y) + 0x10 + (actor->unk50 >> 4);
    /* a step of plane 1 */
    if (actor->zone == 1 && actor->z >= 0x2AF9 && actor->z < 0x2D50 && actor->y >= -0x23E0) {
        actor->y = -0x23E0;
        return actor->onGround |= 0x40;
    }
    {
        register s32 t __asm__("$4") = actor->unk62;
        s32 u;
        w = AS_U16(actor->radius);
        h = AS_U16(actor->height);
        u = AS_U16(actor->heightOffset);
        w -= 0x46;
        __asm__("" : : "r"(w));
        h -= u;
        rcos(t);
    }
    x = -((s16)h * rsin(actor->unk62)) >> 12;
    c = rsin(actor->unk62);
    /* flags: 1 the middle, 2 the front, 4 the back touch */
    s = rcos(actor->unk62);
    r0 = f_ClassifyActorTerrainAtOffset(actor, (s16)x, (s16)((((s16)h * s) << 4) >> 16), actor->unk60);
    flags = r0 == 1;
    if (f_ClassifyActorTerrainAtOffset(actor, (s16)((((s16)w * s - ((s16)h * c)) << 4) >> 16), (s16)((((s16)w * c + ((s16)h * s)) << 4) >> 16), actor->unk60) == 1) {
        flags |= 2;
    }
    x = (-(s16)w * s - ((s16)h * c)) >> 12;
    z = (-(s16)w * c + ((s16)h * s)) >> 12;
    if (f_ClassifyActorTerrainAtOffset(actor, (s16)x, (s16)z, actor->unk60) == 1) {
        flags |= 4;
    }
    /* the point to stand on */
    switch (flags) {
    case 0: /* none; r0 == 2 = falls off for good */
        if (r0 == 2) {
            actor->state = r0;
            actor->subState = 0;
            actor->step = 0;
            actor->subStep = r0;
            actor->flags = r0;
        }
        return 0;
    case 1: /* the front */
    case 2:
    case 3:
        v = w << 16;
        __asm__("" : "+r"(v));
        v >>= 16;
        goto calc;
    case 6: /* both ends: by the way it goes */
        if (actor->speed >= 0) {
            v = w << 16;
            v >>= 16;
            goto calc;
        }
    case 4: /* the back */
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
    case 7: /* flat */
        {
            s32 hh = (s16)h;
            x = (u32)-(hh * c) >> 12;
            z = (u32)(hh * s) >> 12;
        }
        break;
    }
    __asm__("" : : "r"(w), "r"(h));
    /* It lies on the ground there; on ground with flags 0xF00 clear it is lost. */
    if (f_ProbeActorTerrainAtOffset(actor, (s16)x, (s16)z, actor->unk60) != 0) {
        actor->onGround |= 0x40;
        f_ApplyTerrainProfileOrientationToActor(actor);
        actor->unk60 = g_GroundYaw;
        {
            s32 t = __builtin_abs(actor->speed);
            if (t >= 0x300) {
                actor->unk62 = g_GroundPitch;
            }
        }
        if (!(g_GroundFlags & 0xF00)) {
            if (!(actor->subtype & 0x40) && (actor->subtype & 0x1F) != 0x18) {
                actor->state = 2;
                actor->subState = 0;
                actor->step = 0;
                actor->subStep = 2;
                actor->flags = 2;
            }
        }
    }
end:
    return actor->onGround;
}

typedef union { s32 w; struct { u16 lo; s16 hi; } h; } Fx12;
typedef struct { Fx12 x, y, z; } V12;
/* The block of ice pushed by Tomba (a[0x5F]: 0x80 pushing, 0x10 / 0x20 from which side, 1-3 something in the
 * way, 8 against a wall): waits, slides, stops. */
void f_UpdateIceBlockPushMotion(u8 *a)
{
    V12 v;
    s16 oz;
    s16 w;

    switch (a[5]) {
    case 0: /* nobody pushes */
        if (a[0x5F] & 0x80) {
            S16_AT(a, 0x40) = 0x14;
            a[6] = 0;
            a[5]++;
        }
        break;
    case 1: /* pushed for 20 frames before it moves */
        if (!(a[0x5F] & 0x80)) {
            goto clr;
        }
        if (S16_AT(a, 0x40) != 0) {
            S16_AT(a, 0x40)--;
            break;
        }
        if ((a[0x5F] & 0xF0) == 0xA0) {
            S16_AT(a, 0x44) = -0x600;
            S16_AT(a, 0x4E) = -0x80;
        } else {
            S16_AT(a, 0x44) = 0x600;
            S16_AT(a, 0x4E) = 0x80;
        }
        S16_AT(a, 0x40) = 5;
        a[5] = 2;
        break;
    case 2: /* sliding, up to 0x1400 */
        S16_AT(a, 0x44) += S16_AT(a, 0x4E);
        if (S16_AT(a, 0x4E) > 0) {
            if (S16_AT(a, 0x44) > 0x1400) {
                S16_AT(a, 0x44) = 0x1400;
            }
        } else if (S16_AT(a, 0x44) < -0x1400) {
            S16_AT(a, 0x44) = -0x1400;
        }
        if (S16_AT(a, 0x40) != 0) {
            if (--S16_AT(a, 0x40) == 0) {
                f_PlaySoundEffect(0x81, 0, 0);
            }
        }
        /* Something is in the way. */
        if (a[0x5F] & 3) {
            if (S16_AT(a, 0x44) >= 0) {
                if (!(a[0x5F] & 1)) {
                    S16_AT(a, 0x44) = 0;
                    a[5] = 0;
                }
            } else if (a[0x5F] & 1) {
                S16_AT(a, 0x44) = 0;
                a[5] = 0;
            }
        }
        if (S16_AT(a, 0x44) == 0) {
            break;
        }
        oz = U16_AT(a, 0x36);
        f_AdvanceActorAlongVelocity(a, 1);
        f_ResolveActorAreaPlanePosition(a);
        /* It has not moved: a wall. */
        if (oz == S16_AT(a, 0x36)) {
            a[0x5F] |= 8;
        } else {
            if (S16_AT(a, 0x44) != 0) {
                if (S16_AT(a, 0x44) >= 0) {
                    w = U16_AT(a, 0x80);
                } else {
                    w = -U16_AT(a, 0x80);
                }
                a[0x5F] |= f_ResolveActorRadialTerrainContact(a, w, (s16)(U16_AT(a, 0x86) - U16_AT(a, 0x84) - 0x18), S16_AT(a, 0x60)) << 3;
            }
            /* only in some parts of planes 2, 6 and 8 can it hit the wall and break free */
            switch (a[0x2A]) {
            case 2:
                if (S16_AT(a, 0x36) < 0x3585) {
                    goto chk;
                }
                break;
            case 6:
                if (S16_AT(a, 0x36) >= 0x1AF4) {
                    goto chk;
                }
                break;
            case 8:
                if ((u16)(U16_AT(a, 0x36) - 0x1A90) < 0xF3D) {
                    goto chk;
                }
                break;
            default:
                goto chk;
            }
            S16_AT(a, 0x44) = 0x1000;
            a[0x5F] |= 8;
        }
    chk:
        /* a hard hit: over */
        if (a[0x5F] & 8) {
            s32 t = S16_AT(a, 0x44);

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
    f_DropIceBlockToGround(a);
    /* its fall */
    if (a[0x29] & 0xC0) {
        /* landing: puff and noise */
        if (S16_AT(a, 0x50) != 0) {
            if (S16_AT(a, 0x50) >= 0x100) {
                v = *(V12 *)(a + 0x2C);
                v.y.h.hi += 0xA0;
                f_SpawnTransientEffectAtFixedPosition(0xD, &v, -100);
                if (a[2] == 0x2F) {
                    if (S16_AT(a, 0x66) != 0) {
                        S16_AT(a, 0x66) = 0;
                        goto skip;
                    }
                    f_PlaySoundEffect(0x32, -5, 0);
                } else {
                    f_PlaySoundEffect(0x32, -8, 0);
                }
            }
        skip:
            S16_AT(a, 0x50) = 0;
        }
        /* The pitch follows the ground. */
        if (a[0x29] & 0x80) {
            S16_AT(a, 0x62) = 0;
        }
        f_StepAngleTowardTarget(a + 0x58, S16_AT(a, 0x62), 0x40);
    } else {
        S16_AT(a, 0x50) += 0x20;
        if (S16_AT(a, 0x50) >= 0x1000) {
            S16_AT(a, 0x50) = 0x1000;
        }
    }
}

void f_UpdateIceState2_7(Actor *actor) {
    u8 *c;
    s32 v;

    switch (actor->step) {
    case 0:
        actor->unk64 += actor->subStep;
        if (actor->unk64 < 2) {
            if ((actor->subtype & 0x1F) == 0x18) {
                f_SetActorPartModel(actor->parts[0], 0xC, 0x23);
            } else {
                f_SetActorPartModel(actor->parts[0], 0xC, 0x25);
            }
            actor->state = 1;
            if (actor->speed != 0) {
                actor->subState = 2;
            } else {
                actor->subState = 0;
            }
            f_PlaySoundEffect(0x82, 0, 0);
            actor->flags = 1;
        } else {
            if (actor->active != 0) {
                f_SpawnWashingShedMechanismActor(actor, 0);
                f_SpawnWashingShedMechanismActor(actor, 1);
                f_SpawnWashingShedMechanismActor(actor, 2);
                f_PlaySoundEffect(0x83, 0, 0);
            }
            actor->timer = 4;
            actor->step++;
        }
        break;
    case 1:
        actor->timer--;
        if (actor->timer == 0) {
            c = actor->linked;
            if (c != 0) {
                c[5] = 0;
                c[4] = 2;
            }
            actor->state = 3;
        } else {
            if (actor->timer >= 2) {
                v = 0x3C;
            } else {
                v = 0x1E;
            }
            actor->rotZ = v;
            if (actor->timer & 1) {
                actor->rotZ = -v;
            }
        }
        break;
    }
}

extern u8 D_1F80027A;
/* f_QueueActorWhenInTombaZone, inlined */
static inline s32 Chk8012B118(Actor *actor)
{
    s32 v = g_TombaZone;

    if (v < 4 && v != 0) {
        if (actor->zone < 4) {
            f_AddActorToContactList(actor);
            return 1;
        }
    } else if (actor->zone == g_TombaZone) {
        f_AddActorToContactList(actor);
        return 1;
    }
    return 0;
}
void f_UpdateIceActor(Actor *actor)
{
    u8 *q;

    switch (actor->state) {
    case 0:
        f_InitializeIceActor(actor);
        break;
    case 1:
        if (actor->unkBF == 0 || g_TombaZone >= 4) {
            f_TestAndQueueActorForRender(actor);
        }
        if (Chk8012B118(actor)) {
            if (!(actor->subtype & 0x80) && D_1F80027A == 0) {
                f_UpdateIceBlockPushMotion(actor);
            }
            f_UpdateActorUnscaledModelTransforms(actor);
        }
        actor->contactSide = 0;
        actor->onGround = 0;
        break;
    case 2:
        f_TestAndQueueActorForRender(actor);
        f_UpdateActorScaledOffsetModelTransforms(actor);
        switch (actor->subState) {
        case 0:
        case 1:
        case 2:
        case 3:
        case 4:
        case 6:
        case 7:
            f_UpdateIceState2_7(actor);
            break;
        case 5:
        case 8:
            switch (actor->step) {
            case 0:
                f_SpawnWashingShedMechanismActor(actor, 0);
                f_SpawnWashingShedMechanismActor(actor, 1);
                f_SpawnWashingShedMechanismActor(actor, 2);
                f_SpawnTransientEffectAtFixedPosition(0x24, POS(actor), -0x14);
                f_PlaySoundEffect(0x83, 0, 0);
                actor->step++;
                break;
            case 1:
                AS_U16(actor->scaleX) += 0x100;
                if (AS_U16(actor->scaleX) >= 0x1400) {
                    q = actor->linked;
                    if (q != NULL) {
                        q[5] = 0;
                        q[4] = 2;
                    }
                    actor->state = 3;
                }
                break;
            }
            actor->scaleY = AS_U16(actor->scaleZ) = AS_U16(actor->scaleX);
            break;
        }
        Chk8012B118(actor);
        actor->contactSide = 0;
        actor->onGround = 0;
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    case 4:
        switch (actor->subState) {
        case 0:
            actor->subState++;
            break;
        case 1:
            q = actor->linked;
            if (q != NULL) {
                q[5] = 0;
                q[4] = 2;
            }
            actor->state = 3;
            break;
        }
        break;
    }
}

typedef struct { s16 x, y, z; u8 kind, flags; } T233;
extern T233 D_8013EFF0[];
extern T233 D_8013F138[];
extern u8 *f_AllocateActorRecordByType();
/* spawns one actor of a placement table, inlined */
static inline u8 *f_SpawnSummitIceAndStoneBlocks_spawn2F(s32 kind, T233 *t)
{
    void f_UpdateIceActor();
    u8 *n = f_AllocateActorRecordByType(1, 4, 0);
    if (n == 0) {
        return 0;
    }
    *(void (**)())(n + 0x1C) = f_UpdateIceActor;
    n[2] = 0x2F;
    n[3] = kind;
    S16_AT(n, 0x2E) = t->x;
    S16_AT(n, 0x32) = t->y - 0xA0;
    S16_AT(n, 0x36) = t->z;
    n[0x5E] = t->flags & 0xF;
    n[0xBF] = t->flags & 0xF0;
    return n;
}
/* spawns one actor of a placement table, inlined */
static inline u8 *f_SpawnSummitIceAndStoneBlocks_spawn30(s32 kind, T233 *t)
{
    void f_UpdateStoneActor();
    u8 *n = f_AllocateActorRecordByType(1, 4, 0);
    if (n == 0) {
        return 0;
    }
    *(void (**)())(n + 0x1C) = f_UpdateStoneActor;
    n[2] = 0x30;
    n[3] = kind;
    S16_AT(n, 0x2E) = t->x;
    S16_AT(n, 0x32) = t->y - 0xA0;
    S16_AT(n, 0x36) = t->z;
    n[0x5E] = t->flags & 0xF;
    n[0xBF] = t->flags & 0xF0;
    return n;
}
void f_SpawnSummitIceAndStoneBlocks(u8 *a) {
    u8 *g;
    T233 *t;
    s32 i;
    switch (a[4]) {
    case 0:
        g = (u8 *)&g_GameState;
        if ((u8)(g[1] - 1) < 3) {
            a[4] = 3;
            break;
        }
        a[4] = 1;
        if (g[3] == 0) {
            for (t = D_8013EFF0, i = 0; i < 0x29; i++, t++) {
                if (f_SpawnSummitIceAndStoneBlocks_spawn2F(t->kind, t) == 0) {
                    return;
                }
            }
        }
        for (t = D_8013F138, i = 0; i < 7; i++, t++) {
            if (f_SpawnSummitIceAndStoneBlocks_spawn30(t->kind, t) == 0) {
                return;
            }
        }
        break;
    case 1:
        a[4] = 3;
        break;
    case 2:
    case 3:
        f_RetireSceneController();
        break;
    }
}

/* Queues the actor for drawing when it is in Tomba's zone. Zones 1 to 3 count as one. */
s32 f_QueueActorWhenInTombaZone(Actor *actor)
{
    s32 v = g_TombaZone;

    if (v < 4 && v != 0) {
        if (actor->zone < 4) {
            f_AddActorToContactList(actor);
            return 1;
        }
    } else if (actor->zone == g_TombaZone) {
        f_AddActorToContactList(actor);
        return 1;
    }
    return 0;
}

typedef struct { s32 x, y, z; } V3;
void f_UpdateStoneState1(Actor *actor)
{
    V3 v = *(V3 *)(POS(actor));

    ((s16 *)&v)[3] += 0xA0;
    f_SpawnTransientEffectAtFixedPosition(0xD, &v, -0x64);
    if (actor->variant == 0x2F) {
        if (actor->unk66 != 0) {
            actor->unk66 = 0;
            return;
        }
        f_PlaySoundEffect(0x32, -5, 0);
    } else {
        f_PlaySoundEffect(0x32, -8, 0);
    }
}

typedef struct { u16 x, y, z; } IcePos;
extern IcePos D_8013F170[];
extern s16 D_8013F188[];
extern u16 D_8013F1A0[];
static inline void IceSetPos(Actor *actor, s32 i)
{
    actor->x = D_8013F170[i].x;
    actor->y = D_8013F170[i].y;
    actor->z = D_8013F170[i].z;
}
static inline void IceFace(Actor *actor, s32 v)
{
    actor->rotX = 0;
    actor->rotZ = v;
    (actor->parts[0])[0x3F] = 0x32;
}
static inline void IceAnim(Actor *actor)
{
    if (actor->unk0E == 0) {
        actor->timer2++;
        if (actor->timer2 >= 0xC) {
            actor->timer2 = 0;
        }
        actor->spriteClut = ((D_8013F188[actor->timer2] + 0xBD) * 64) | 0x2F;
        actor->unk0E = D_8013F1A0[actor->timer2];
    } else {
        actor->unk0E--;
    }
}
/* Lifecycle for the carryable ice block and completed sculpture states, including progress-selected models,
 * terrain placement, item grant, camera focus, and cleanup. */
void f_UpdateIceBlockAndSculptureActor(Actor *actor)
{
    u8 s;
    u16 x, y;

    switch (actor->state) {
    case 0:
        /* step 4 on: the finished sculpture; before, the block of ice */
        if (D_800BF9C5 >= 4) {
            if (f_InitializeSinglePartActorModel(actor, 0xC, 0x31) != 0) {
                break;
            }
            S16_AT(actor->parts[0], 0xA) = 0x800;
        } else {
            if (f_InitializeSinglePartActorModel(actor, 0xC, 0x3A) != 0) {
                break;
            }
            actor->renderMode |= 8;
        }
        actor->flags = 1;
        actor->zone = 8;
        actor->state++;
        actor->subtype |= 0x40;
        s = D_800BF9C5;
        /* on the way, by the step of the quest */
        if (s == 0) {
            actor->behaviour = 0;
            actor->poolFlags &= 0x7F;
            IceSetPos(actor, 0);
            actor->radius = 0x9F;
            actor->width = 0x13E;
            actor->heightOffset = 0xA0;
            actor->height = 0x140;
        } else if (s == 1) {
            actor->behaviour = 2;
            IceSetPos(actor, 1);
            actor->radius = 0x9F;
            actor->width = 0x13E;
            actor->heightOffset = 0xA0;
            actor->height = 0x140;
        } else if ((u8)(s - 2) < 2) {
            actor->behaviour = 3;
            IceSetPos(actor, 2);
            actor->radius = 0x9F;
            actor->width = 0x13E;
            actor->heightOffset = 0xA0;
            actor->height = 0x140;
        } else {
            /* the sculpture, small, to be taken */
            actor->behaviour = 4;
            actor->variant = 0x1F;
            IceSetPos(actor, 3);
            actor->radius = 0x38;
            actor->width = 0x70;
            actor->heightOffset = 0x140;
            actor->height = 0x140;
        }
        actor->unk50 = 0;
        actor->contactSide = 0;
        actor->onGround = 0;
        actor->speed = 0;
        actor->timer = 0;
        actor->timer2 = 0;
        actor->unk0E = 0;
        f_ResolveActorAreaPlanePosition(actor);
        f_ApplyAreaPlaneDirectionToActor(actor);
        x = g_GroundYaw;
        y = g_GroundPitch;
        actor->mirrored = 0;
        actor->unk60 = x;
        actor->unk62 = y;
        f_ApplyActorOrientationToRotation(actor, 0);
        IceFace(actor, AS_U16(actor->unk62));
        f_UpdateActorUnscaledModelTransforms(actor);
        break;
    case 1:
        switch (actor->behaviour) {
        case 0: /* It is pushed by Tomba. */
            f_TestAndQueueActorForRender(actor);
            if (f_QueueActorWhenInTombaZone(actor) == 0) {
                break;
            }
            f_UpdateIceBlockPushMotion(actor);
            /* It falls off the edge: the camera follows it. */
            if (actor->subState == 2) {
                g_ScriptedInteractionMode = actor->subState;
                D_800BF841_u8 = 1;
                g_CameraState_mode = 8;
                f_SetCameraFocusPosition(POS(actor));
                actor->behaviour = 1;
            }
            break;
        case 1: /* falling */
            f_TestAndQueueActorForRender(actor);
            f_QueueActorWhenInTombaZone(actor);
            f_UpdateIceBlockPushMotion(actor);
            f_SetCameraFocusPosition(POS(actor));
            if (actor->z < 0x1CE8) {
                actor->renderMode = 4;
            }
            /* down in the next plane: this one goes away */
            if (actor->y >= -0x1FA4) {
                D_800BF9C5 = 1;
                g_ScriptedInteractionMode = 0;
                D_800BF841_u8 = 0;
                g_CameraState_mode = 0;
                actor->state = 3;
            }
            break;
        case 2: /* pushed again there, until it reaches its last place */
            actor->active = 1;
            f_QueueClass4ActorForRender(actor);
            f_UpdateIceBlockPushMotion(actor);
            if (actor->y >= -0x18CD) {
                D_800BF9C5 = 2;
                actor->behaviour = 3;
                actor->x = D_8013F170[2].x;
                actor->y = D_8013F170[2].y;
                actor->z = D_8013F170[2].z;
                f_PlaySoundEffect(0x32, -5, 0);
            }
            break;
        case 3: /* in its place */
            actor->active = 1;
            f_QueueClass4ActorForRender(actor);
            break;
        case 4: /* taken when the step is 6: item 0x88 */
            actor->active = 1;
            f_QueueClass4ActorForRender(actor);
            if (D_800BF9C5 == 6) {
                f_AddItemWithMessage(0x88, 1);
                f_DespawnGrabbedItem(actor);
                actor->state = 3;
            }
            break;
        }
        if (actor->active != 0) {
            f_UpdateActorUnscaledModelTransforms(actor);
            IceAnim(actor);
        }
        actor->contactSide = 0;
        actor->onGround = 0;
        break;
    case 2: /* It hits something: stops. */
        actor->flags = 1;
        actor->state = 1;
        actor->subState = 0;
        actor->step = 0;
        f_TestAndQueueActorForRender(actor);
        f_QueueActorWhenInTombaZone(actor);
        f_UpdateActorUnscaledModelTransforms(actor);
        actor->contactSide = 0;
        actor->onGround = 0;
        actor->speed = 0;
        IceAnim(actor);
        f_PlaySoundEffect(0x32, -5, 0);
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

void f_SpawnWashingShedMechanismActor(Actor *a0, s32 a1);
/* Lifecycle of a big object that falls to the ground when nothing holds it (the ice block falls the same
 * way): when it breaks it leaves a pickup and three pieces. */
void f_UpdateStoneActor(Actor *actor)
{
    switch (actor->state) {
    case 0:
        if (f_InitializeSinglePartActorModel(actor, 0xC, 0x21) != 0) {
            break;
        }
        actor->flags = 1;
        actor->radius = 0xA0;
        actor->width = 0x140;
        actor->heightOffset = 0xA0;
        actor->height = 0x140;
        actor->rotZ = 0;
        actor->rotY = 0;
        actor->rotX = 0;
        if (f_ResolveActorAreaPlanePosition(actor) == 0) {
            break;
        }
        f_ApplyAreaPlaneDirectionToActor(actor);
        actor->unk60 = g_GroundYaw_s16;
        actor->unk62 = 0;
        actor->mirrored = 0;
        f_ApplyActorOrientationToRotation(actor, 0);
        f_UpdateActorUnscaledModelTransforms(actor);
        S16_AT(actor, 0x44) = 0;
        S16_AT(actor, 0x4A) = 0;
        actor->contactSide = 0;
        actor->onGround = 0;
        /* purified: only put on the ground */
        if (!(g_PurifiedAreas & 0x20)) {
            actor->state++;
        } else {
            actor->state = 4;
        }
        break;
    case 1: /* waiting */
        if (actor->unkBF == 0 || g_TombaZone >= 3) {
            f_TestAndQueueActorForRender(actor);
        }
        if (f_QueueActorWhenInTombaZone(actor) != 0) {
            f_ResolveActorAreaPlanePosition(actor);
            /* no body under it: falls */
            if (!(actor->onGround & 0x80)) {
                actor->y = (s16)(actor->y + 0x10) + (actor->unk50 >> 4);
                if (f_ProbeActorTerrainAtOffset(actor, 0, (s16)(actor->height - actor->heightOffset), actor->unk60) == 1) {
                    f_ApplyTerrainProfileOrientationToActor(actor);
                    actor->unk60 = g_GroundYaw_s16;
                    actor->onGround |= 0x40;
                }
            }
            /* landed: puff and noise */
            if (actor->onGround & 0xC0) {
                if (actor->unk50 != 0) {
                    if (actor->unk50 >= 0x100) {
                        f_UpdateStoneState1(actor);
                    }
                    actor->unk50 = 0;
                }
            } else {
                actor->unk50 += 0x20;
                if (actor->unk50 >= 0x1000) {
                    actor->unk50 = 0x1000;
                }
            }
            f_UpdateActorUnscaledModelTransforms(actor);
        }
        actor->contactSide = 0;
        actor->onGround = 0;
        break;
    case 2: /* broken */
        f_UpdateStoneState2(actor, actor->behaviour);
        f_PlaySoundEffect(0x88, 0, 0);
        f_SpawnWashingShedMechanismActor(actor, 3);
        f_SpawnWashingShedMechanismActor(actor, 4);
        f_SpawnWashingShedMechanismActor(actor, 5);
        actor->state = 3;
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    case 4: /* put on the ground once */
        switch (actor->subState) {
        case 0:
            actor->subState++;
            break;
        case 1:
            f_QueueActorWhenInTombaZone(actor);
            f_ResolveActorAreaPlanePosition(actor);
            if (!(actor->onGround & 0x80)) {
                actor->y = (s16)(actor->y + 0x10) + (actor->unk50 >> 4);
                if (f_ProbeActorTerrainAtOffset(actor, 0, (s16)(actor->height - actor->heightOffset), actor->unk60) == 1) {
                    f_ApplyTerrainProfileOrientationToActor(actor);
                    actor->unk60 = g_GroundYaw_s16;
                    actor->onGround |= 0x40;
                }
            }
            if (actor->onGround & 0xC0) {
                actor->unk50 = 0;
                f_UpdateActorUnscaledModelTransforms(actor);
                actor->state = 1;
            } else {
                actor->unk50 += 0x20;
                if (actor->unk50 >= 0x1000) {
                    actor->unk50 = 0x1000;
                }
            }
            break;
        }
        actor->onGround = 0;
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
/* Configures the Magic Flower's three model parts from one of two coordinate/model-index tables and records
 * whether the watered model state is active. */
void f_SetMagicFlowerModelState(PosedActor *a, s32 b, s32 c) {
    s32 i;

    for (i = 0; i < 3; i++) {
        if (b == 0) {
            f_SetActorPartModel(a->parts[i], c, i);
            a->parts[i][0] = D_8013F1B8[i].x;
            a->parts[i][1] = D_8013F1B8[i].y;
            a->parts[i][2] = D_8013F1B8[i].z;
        } else {
            f_SetActorPartModel(a->parts[i], c, i + 3);
            a->parts[i][0] = D_8013F1D0[i].x;
            a->parts[i][1] = D_8013F1D0[i].y;
            a->parts[i][2] = D_8013F1D0[i].z;
        }
    }
    a->pose = b;
}

extern u8 D_8001B7B0[];
void D_8004C930();
/* Runs a Magic Flower watering and bloom sequence. It records the flower bit in g_MagicFlowersWatered, shows
 * message 0x5B, changes the three-part model, spawns water/bloom effects, and handles the later contact
 * animation. */
void f_UpdateMagicFlowerWateringSequence(Actor *actor, s32 b) {
    u16 v;
    Actor *p;

    switch (actor->subState) {
    case 0:
        if (actor->onGround == 1) {
            actor->subState++;
            f_SetMagicFlowerModelState(actor, 0, b);
            f_StartActorSkeletalAnimation(actor, D_8001B7B0, 0);
            g_GameState.pad1[0x1A2] |= 1 << actor->subtype;
            f_QueueResourceMessage(0x5B, 0x41);
        }
        break;
    case 1:
        if (actor->onGround == 2) {
            actor->unk50 = 0;
            actor->subState++;
            f_SpawnTransientEffectAtFixedPosition(8, POS(actor), -0x20);
        }
        break;
    case 2:
        v = (actor->unk50 + 0x100) & 0xFFF;
        actor->unk50 = v;
        if (v == 0) {
            actor->scaleY = 0x1000;
            actor->subState++;
            break;
        }
        if (v == 0xC00) {
            p = f_AllocateActor(actor, 0, 5, 4);
            if (p != NULL) {
                p->callback = D_8004C930;
                p->x = actor->x;
                p->y = actor->y - 0x78;
                p->z = actor->z;
                p->subtype = 0xC;
            }
            AS_PTR(actor->linked) = p;
        }
        actor->scaleY += (rsin(actor->unk50) << 8) >> 12;
        break;
    case 3:
        if (actor->linked->state == 3) {
            g_ScriptedInteractionMode = 0;
            actor->subState++;
        }
        break;
    case 4:
        if (actor->onGround == 1) {
            actor->unk52 = 0;
            actor->speed = 0x200;
            actor->subState++;
        }
        break;
    case 5:
        actor->unk52 = (actor->unk52 + 0x200) & 0xFFF;
        actor->rotZ = (rsin(actor->unk52) * actor->speed) >> 12;
        if (actor->unk52 == 0) {
            actor->subState++;
            actor->speed -= 0x80;
            f_SpawnTransientEffectAtFixedPosition(8, POS(actor), -0x20);
        }
        break;
    case 6:
        actor->unk52 = (actor->unk52 + 0x200) & 0xFFF;
        actor->rotZ = (rsin(actor->unk52) * actor->speed) >> 12;
        if (actor->unk52 == 0) {
            actor->subState++;
        }
        break;
    case 7:
        if (actor->onGround == 2) {
            g_ScriptedInteractionMode = 0;
            actor->subState = 4;
        }
        break;
    }
}

extern u8 D_8013F1B8_u8Array[];
/* Full Magic Flower lifecycle callback. It projects watered-state bits into model state, handles Tomba
 * interaction and custom messages 0x61/0x62, runs the watering sequence, and refreshes collision and model
 * state. */
void f_HandleMagicFlowerActor(u8 *a)
{
    s32 s = a[4];
    u8 *g;

    switch (s) {
    case 0:
        g = g_FileTable;
        if (f_InitializeMultiPartActorModel(a, 3, *(s32 *)(g + 0x90), D_8013F1B8_u8Array) == 0) {
            *(s32 *)(a + 0x3C) = *(s32 *)(g + 0x94);
            {
                u8 *st = (u8 *)&g_GameState;
                if (st[3] != 0) {
                    a[4] = 3;
                    break;
                }
                if ((st[0x1A3] >> a[3]) & 1) {
                    a[0x5E] = 0;
                    f_StartActorSkeletalAnimation(a, D_8001B7B0, 0);
                } else {
                    f_SetMagicFlowerModelState(a, 1, 0x24);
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
        }
        break;
    case 1:
        if (f_TestAndQueueActorForRender(a) != 0) {
            f_AdvanceActorSkeletalAnimation(a);
            switch (a[6]) {
            case 2:
                a[0] = s;
                a[6] = 0;
                g_UsingItem = 0;
            case 0:
                if (a[0x2B] == 3) {
                    *(s16 *)(a + 0x40) = 0x1E;
                    a[6]++;
                    if (a[0x5E] == 0) {
                        f_QueueResourceMessage(0x62, 0x41);
                    } else {
                        f_QueueResourceMessage(0x61, 0x41);
                    }
                    g_UsingItem = 1;
                }
                break;
            case 1:
                if (--*(s16 *)(a + 0x40) == 0) {
                    a[0] = 2;
                    a[6]++;
                }
                break;
            }
            f_UpdateMagicFlowerWateringSequence(a, 0x24);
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

extern u8 g_EventFatigueCuringSpa;
extern s16 g_Tomba_health;
extern u8 D_800ED058[];
void f_UpdateHotSpringSignActor(u8 *a)
{
    s16 n;

    switch (a[4]) {
    case 0:
        if (g_EventFatigueCuringSpa == 0xFF && f_InitializeSinglePartActorModel(a, 0xC, 0xD) == 0) {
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
            f_UpdateActorUnscaledModelTransforms(a);
        }
        break;
    case 1:
        switch (a[5]) {
        case 0:
            break;
        case 1:
            n = (g_MaxHp - g_Tomba_health) * 16;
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
            if (f_GrantPickupHealth(a, 1) != 0) {
                if (--*(s16 *)(a + 0x42) == 0 || g_Tomba_health == g_MaxHp) {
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
        f_TestAndQueueActorForRender(a);
        a[0x2B] = 0;
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

s32 f_UpdateSwingState0_1(u8 *a) {
    Tomba *tomba = g_Tomba;
    switch (a[6]) {
    case 0:
        if (g_AreaSection != 6) return 1;
        a[6] = 1;
        *(s16 *)(a + 0x40) = 8;
        *(s16 *)(a + 0x32) += 0x190;
        tomba->x = 0x2B7A;
        tomba->y = *(u16 *)(a + 0x32) - tomba->heightOffset;
        tomba->z = 0x4DC0;
        g_Tomba[0] = 2;
        break;
    case 1:
        if (--*(s16 *)(a + 0x40) == -1) {
            *(s16 *)(a + 0x40) = 0x28;
            a[6]++;
        }
        break;
    case 2:
        *(s16 *)(a + 0x32) -= 0xA;
        tomba->y -= 0xA;
        if (--*(s16 *)(a + 0x40) == 0) {
            a[6]++;
        }
        break;
    case 3:
        tomba->state = 4;
        tomba->subState = 0x24;
        tomba->step = 4;
        tomba->subStep = 0;
        g_ScriptedInteractionMode = 0;
        g_Tomba[0] |= 1;
        a[0x29] = 0;
        g_AreaSection = 5;
        f_PlaySoundEffect(0x31, -0x10, -0x28);
        return 1;
    }
    if (a[6] != 0 && *(u16 *)g_FrameCounter % 10 == 0) {
        f_PlaySoundEffect(0x27, -0x10, -0x28);
    }
    return 0;
}

s32 f_UpdateSwingState1(u8 *a) {
    Tomba *tomba = g_Tomba;
    switch (a[6]) {
    case 0:
        if (tomba->zone != 0xA) break;
        if (tomba->z <= 0x4DC0) break;
        tomba->x = 0x2B7A;
        tomba->z = 0x4DC0;
        if (tomba->onGround == 0) break;
        if (tomba->forceUpdate != 0) break;
        {
        s8 *g = g_SceneState_s8Array;
        if (g[5] != 0) break;
        if (((u8 *)g)[0x31] != 0) break;
        }
        g_ScriptedInteractionMode = 2;
        S16_AT(a, 0x40) = 0xF;
        a[6]++;
        f_SetTombaAnimationIfChanged(tomba, 2, 6);
        tomba->state = 4;
        tomba->subState = 0x21;
        tomba->step = 0;
        g_Tomba[0] = 2;
        tomba->rotY = 0x281;
        break;
    case 1:
        S16_AT(a, 0x32) += 0xA;
        tomba->y += 0xA;
        if (--S16_AT(a, 0x40) == -1) {
            a[6]++;
        }
        break;
    case 2:
        g_GameplayPhase = 4;
        {
        s8 *g = g_SceneState_s8Array;
        g[0x31] = 1;
        g[7] = 2;
        S16_AT(g, 0x32) = 0x600;
        }
        a[6]++;
        break;
    case 3:
        S16_AT(a, 0x32) += 0xA;
        tomba->y += 0xA;
        break;
    }
    if (a[6] != 0 && (u16)(g_FrameCounter_u16 % 10) == 0) {
        f_PlaySoundEffect(0x27, -0x10, -0x28);
    }
}

void f_UpdateSwingActor(Actor *actor)
{
    switch (actor->state) {
    case 0:
        switch (actor->subState) {
        case 0:
            if (f_InitializeSinglePartActorModel(actor, 0xC, 0x2B) != 0) {
                break;
            }
            actor->renderMode |= 4;
            (actor->parts[0])[0x3F] = 0x60;
            actor->rotX = 0;
            actor->rotY = -0x177;
            actor->rotZ = 0;
            actor->subState++;
            break;
        case 1:
            if (f_UpdateSwingState0_1(actor)) {
                actor->state = 1;
                actor->subState = 0;
                actor->step = 0;
            }
            goto common;
        }
        break;
    case 1:
        f_UpdateSwingState1(actor);
    common:
        f_TestAndQueueActorForRender(actor);
        f_UpdateActorUnscaledModelTransforms(actor);
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

/* Moves one washing target back and forth along its configured axis. Low washing levels suppress selected
 * target variants after their first cycle. */
void f_UpdateKujaraWashingTargetOscillation(u8 *a)
{
    switch (a[6]) {
    case 0:
        if (a[0x47] == 1) {
            S32_AT(a, 0x30) -= S16_AT(a, 0x4A) << 8;
            if (++S16_AT(a, 0x42) >= S16_AT(a, 0x64)) {
                s32 f = 0;

                a[0x47] = 0;
                S16_AT(a, 0x42) = 0;
                if ((u32)(a[3] - 1) < 2) {
                    f = g_KujaraWashingLevel & 1;
                }
                if (f) {
                    a[6]++;
                }
            }
        } else {
            S32_AT(a, 0x30) += S16_AT(a, 0x4A) << 8;
            if (++S16_AT(a, 0x42) >= S16_AT(a, 0x64)) {
                a[0x47] = 1;
                S16_AT(a, 0x42) = 0;
            }
        }
        break;
    case 1:
        a[6] = 0;
        break;
    }
}

extern s32 D_800BF9C8;
extern u32 D_800BF858_u32;
extern u16 D_8013F218[][2];
extern s16 D_8013F208[];
extern s16 D_8013F210[];
static inline s32 anim_vis(Actor *actor) {
    s32 r = 0;
    s32 t = actor->subtype;
    if (t == 2) {
        r = 1;
    } else if (t == 3) {
        if (g_KujaraWashingTargetStateMask & 4) r = 1;
    } else if (t == 5) {
        if ((D_800BF9C8 & 0xC00) == 0xC00) r = 1;
    }
    return r && g_InteriorTransitionGate == 0;
}
/* Runs the washing target's level-scaled idle and activation animation, including part-model frames, sounds,
 * target-type gates, and timer-pressure behavior. */
void f_UpdateKujaraWashingTargetAnimation(u8 *a) {
    s32 n;
    s32 r;

    if (a[3] < 2 || a[3] == 4) return;
    n = g_KujaraWashingLevel;
    if (n >= 6) n = 5;
    switch (a[7]) {
    case 0:
        if (D_800BF858_u32 < 0x5A) {
            a[7] = 5;
            break;
        }
        if (--S16_AT(a, 0x40) == 0) {
            S16_AT(a, 0x66) = 4;
            S16_AT(a, 0xE) = 0;
            a[7]++;
            if (anim_vis(a)) f_PlaySoundEffect(0x87, 0, 0);
        }
        break;
    case 1:
        if (--S16_AT(a, 0x66) == 0) {
            f_SetActorPartModel(S32_AT(a, 0xC8), 0xC, D_8013F208[S16_AT(a, 0xE)]);
            if (++S16_AT(a, 0xE) == 3) {
                S16_AT(a, 0xE) = 0;
                a[7]++;
                S16_AT(a, 0x40) = D_8013F218[n][1] * U16_AT(a, 0x64);
                a[0x5E] = 0;
            } else {
                S16_AT(a, 0x66) = 4;
            }
        }
        break;
    case 2:
        if (--S16_AT(a, 0x40) == 0 || D_800BF858_u32 < 0x5A) {
            S16_AT(a, 0x66) = 4;
            a[7]++;
            if (anim_vis(a)) f_PlaySoundEffect(0x86, 0, 0);
        }
        break;
    case 3:
        if (--S16_AT(a, 0x66) == 0) {
            f_SetActorPartModel(S32_AT(a, 0xC8), 0xC, D_8013F210[S16_AT(a, 0xE)]);
            S16_AT(a, 0xE)++;
            if (S16_AT(a, 0xE) == 3) {
                S16_AT(a, 0xE) = 0;
                S16_AT(a, 0x40) = D_8013F218[n][0] * U16_AT(a, 0x64);
                r = 0;
                if ((u32)(a[3] - 1) < 2) r = g_KujaraWashingLevel & 1;
                if (r == 0) goto c5;
                a[7]++;
            } else if (S16_AT(a, 0xE) == 1) {
                a[0x5E] = 1;
                S16_AT(a, 0x66) = 4;
            } else {
                S16_AT(a, 0x66) = 4;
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

/* Runs the target-hit squash, effects, and recovery sequence. Its terminal phase sets the indexed low bit in
 * the six-target washing state mask. */
void f_RunKujaraWashingTargetCompletionSequence(u8 *a) {
    s16 pos[6];
    u8 *g;

    switch (a[6]) {
    case 0:
        S16_AT(a, 0x50) = 0;
        a[6]++;
    case 1:
        S16_AT(a, 0x50) = (U16_AT(a, 0x50) + 0x80) & 0xFFF;
        S16_AT(a, 0xBA) = (rcos(S16_AT(a, 0x50)) >> 2) + 0x1000;
        if (S16_AT(a, 0x50) == 0xC00) {
            S16_AT(a, 0x40) = 8;
            S16_AT(a, 0x42) = 0;
            a[6]++;
            f_PlaySoundEffect(0x85, 0, 0);
            S16_AT(*(u8 **)(a + 0x10), 0x6E) = S16_AT(a, 0x2E);
            S16_AT(*(u8 **)(a + 0x10), 0x70) = S16_AT(a, 0x32) - 0xC8;
            S16_AT(*(u8 **)(a + 0x10), 0x72) = S16_AT(a, 0x36);
        }
        break;
    case 2:
        if (--S16_AT(a, 0x40) == 0) {
            S16_AT(a, 0x40) = 8;
            a[6]++;
            pos[1] = S16_AT(*(u8 **)(a + 0xC8), 0x2C);
            pos[3] = S16_AT(*(u8 **)(a + 0xC8), 0x30);
            pos[5] = S16_AT(*(u8 **)(a + 0xC8), 0x34);
            f_SpawnTransientEffectAtFixedPosition(0x60C, pos, -0x32);
            f_PlaySoundEffect(0x85, 0, 0);
        }
        S16_AT(a, 0xBA) -= 0x80;
        break;
    case 3:
        if (--S16_AT(a, 0x40) == 0) {
            if (++S16_AT(a, 0x42) >= 2) {
                S16_AT(a, 0x40) = 0x10;
                g = (u8 *)&g_GameState;
                a[6]++;
                g[0x159] |= 1 << a[3];
            } else if (S16_AT(a, 0x42) == 1) {
                S16_AT(a, 0x40) = 8;
                a[6]--;
            }
            pos[1] = S16_AT(*(u8 **)(a + 0xC8), 0x2C);
            pos[3] = S16_AT(*(u8 **)(a + 0xC8), 0x30);
            pos[5] = S16_AT(*(u8 **)(a + 0xC8), 0x34);
            f_SpawnTransientEffectAtFixedPosition(0x60C, pos, -0x32);
        }
        S16_AT(a, 0xBA) += 0x80;
        break;
    case 4:
        if (--S16_AT(a, 0x40) == 0) {
            a[6]++;
        }
        S16_AT(a, 0x32) += 0x28;
        break;
    case 5:
        break;
    }
}

/* Coordinates one active washing target: derives level-scaled movement timing, runs oscillation and animation
 * until contact, then dispatches the completion sequence and hit frames. */
void f_UpdateKujaraWashingTargetBehavior(u8 *a) {
    s32 one = 1;
    s32 st = a[5];
    s32 n = g_KujaraWashingLevel;
    s32 t;
    switch (st) {
    case 0:
        a[5] = one;
        if (n != 0) {
            if (a[3] < 2 || a[3] == 3) {
                { s32 x = (n + 3) << 8; S16_AT(a, 0x4A) = (((n + 3) << 9) + x) >> 1; }
                S16_AT(a, 0x62) = 0x168;
            } else {
                S16_AT(a, 0x4A) = (n + 3) << 9;
                S16_AT(a, 0x62) = 0x1E0;
            }
            S16_AT(a, 0x64) = (S16_AT(a, 0x62) << 8) / S16_AT(a, 0x4A);
            S16_AT(a, 0x42) = 0;
            S16_AT(a, 0xE) = 0;
            a[0x47] = 1;
            if (n >= 6) {
                n = 5;
            }
            S16_AT(a, 0x40) = D_8013F218[n][0] * U16_AT(a, 0x64);
        }
        a[0x5E] = 1;
        f_SetActorPartModel(S32_AT(a, 0xC8), 0xC, 6);
        break;
    case 1:
        if (a[0x2B] != 0) {
            a[5] = 2;
            a[0] = 2;
            a[6] = 0;
            a[7] = 0;
            D_800BF854 = a[3];
            f_PlaySoundEffect(0x85, 0, 0);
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
            S16_AT(a, 0x40) = st;
            a[0x5E] = 0;
            break;
        case 1:
            if (--S16_AT(a, 0x40) == 0) {
                f_SetActorPartModel(S32_AT(a, 0xC8), 0xC, D_8013F208[S16_AT(a, 0xE)]);
                if (++S16_AT(a, 0xE) == 3) {
                    S16_AT(a, 0xE) = 0;
                    a[7]++;
                } else {
                    S16_AT(a, 0x40) = st;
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
/* Lifecycle for a three-part Kujara Washing target actor. Minigame instances enable target behavior and
 * retire when the shared countdown reaches zero; decorative instances remain inert. */
void f_UpdateKujaraWashingTargetActor(Actor *actor) {
    s32 i;
    u8 *q;
    s32 st = actor->state;

    switch (st) {
    case 0:
        if (g_FreeModelPartCount < 3) {
            actor->state = 3;
            break;
        }
        actor->partFrame = 3;
        actor->partCount = 3;
        actor->renderMode = 4;
        actor->scaleX = 0x1000;
        actor->scaleY = 0x1000;
        actor->scaleZ = 0x1000;
        actor->renderKind = 0;
        actor->state++;
        for (i = st; i < actor->partFrame; i++) {
            q = (u8 *)f_AllocateActorModelPart();
            PART((u8 *)actor, i) = q;
            S16_AT(q, 6) = D_8013F1E8[i].v0;
            S16_AT(PART((u8 *)actor, i), 0) = D_8013F1E8[i].v1;
            S16_AT(PART((u8 *)actor, i), 2) = D_8013F1E8[i].v2;
            S16_AT(PART((u8 *)actor, i), 4) = D_8013F1E8[i].v3;
            S16_AT(PART((u8 *)actor, i), 8) = 0;
            S16_AT(PART((u8 *)actor, i), 0xA) = 0;
            S16_AT(PART((u8 *)actor, i), 0xC) = 0;
            S16_AT(PART((u8 *)actor, i), 0x38) = 0x1000;
            S16_AT(PART((u8 *)actor, i), 0x3A) = 0x1000;
            S16_AT(PART((u8 *)actor, i), 0x3C) = 0x1000;
            f_SetActorPartModel(PART((u8 *)actor, i), 0xC, D_8013F1E8[i].v4);
            PART((u8 *)actor, i)[0x3F] = 0x18;
        }
        S16_AT(actor, 0x80) = 0x20;
        S16_AT(actor, 0x82) = 0x40;
        S16_AT(actor, 0x84) = 0x78;
        S16_AT(actor, 0x86) = 0xF0;
        actor->hitAngle = 0;
        if (!(g_MinigameMenu & 0x80)) {
            actor->unk60 = 0;
            AS_U16(actor->y) += 0x280;
        } else {
            actor->flags = 1;
            actor->unk60 = 1;
            actor->unk62 = 0;
            actor->unk64 = 0;
        }
        break;
    case 1:
        if (D_800BF858 == 0) {
            actor->flags = 2;
        }
        if (actor->unk60 != 0 && actor->unk60 == st) {
            f_UpdateKujaraWashingTargetBehavior(actor);
        }
        actor->active = 1;
        f_QueueClass4ActorForRender(actor);
        f_UpdateActorScaledModelTransforms(actor);
        actor->hitAngle = 0;
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

void f_UpdateWashingTargetHitFrames(u8 *a)
{
    switch (a[7]) {
    case 2:
        break;
    case 0:
        a[7] = 1;
        S16_AT(a, 0x40) = 2;
        a[0x5E] = 0;
        break;
    case 1:
        S16_AT(a, 0x40)--;
        if (S16_AT(a, 0x40) != 0) {
            break;
        }
        f_SetActorPartModel(*(u8 **)(a + 0xC8), 0xC, D_8013F208[S16_AT(a, 0xE)]);
        S16_AT(a, 0xE)++;
        if (S16_AT(a, 0xE) == 3) {
            S16_AT(a, 0xE) = 0;
            a[7]++;
        } else {
            S16_AT(a, 0x40) = 2;
        }
        break;
    }
}

extern u8 D_8013F81C[];
extern u16 D_8013F230[];
extern u16 g_GroundYaw_funcs[] __asm__("g_GroundYaw");
void f_DrawBundleGlow(u8 *a);
u8 *f_SpawnBundleRope(Actor *parent);
s32 f_IsBundleInTombaSection(Actor *a);
void f_UpdateBundleWeightState(Actor *a);
void f_StartBundleSwingFromHit(Actor *arg);
void f_UpdateBundleRopeStretch(Actor *a);
void f_PlaceBundleAtRopeEnd(Actor *a);
void f_UpdateBundleState2_4(Actor *a);
void f_UpdateBundleState2_5(Actor *p);
void f_UpdateBundleState2_6(Actor *arg0);
static inline void d67c_set(Actor *actor, s16 t, u16 z)
{
    actor->velZ = 0;
    actor->velX = 0;
    actor->unk52 = 0;
    actor->unk66 = t;
    actor->unk64 = z;
    actor->scriptArg1 = -1;
    actor->scriptArg2 = -1;
    actor->unk68 = t;
    actor->unk62 = actor->y - actor->unk66;
    f_SpawnBundleRope(actor);
}
void f_UpdateBundleActor(Actor *actor)
{
    switch (actor->state) {
    case 0:
        actor->state = 1;
        AS_S32(actor->resource) = g_FileTableEntry10;
        if (g_TimeStopped != 0) {
            actor->behaviour = 0;
            f_StartActorTimedFrameSequence(actor, D_80140E40_u8Array, 0xC);
            actor->renderKind = 0x10;
            actor->heightOffset = 0x28;
            actor->renderMode = 0;
            actor->height = 0x50;
        } else {
            actor->behaviour = 1;
            f_StartActorTimedFrameSequence(actor, D_80140E40_u8Array, 8);
            actor->renderKind = 0x15;
            actor->heightOffset = 0x64;
            actor->height = 0x8C;
            S32_AT(actor, 0x78) = (s32)D_8013F81C;
            actor->renderMode = 1;
            S32_AT(actor, 0x7C) = (s32)f_DrawBundleGlow;
        }
        actor->radius = 0x28;
        actor->width = 0x50;
        actor->partFrame = 0xF0;
        actor->spriteClut = 0;
        actor->unk47 = 0;
        actor->unk5A = 0;
        actor->flags = 1;
        actor->onGround = 0;
        actor->hitAngle = 0;
        f_ResolveActorTerrainSurfaceOrientation(actor);
        actor->rotY = g_GroundYaw_funcs[0];
        actor->unk60 = actor->x;
        d67c_set(actor, D_8013F230[actor->subtype], actor->z);
        break;
    case 1:
        if (f_IsBundleInTombaSection(actor) != 0) {
            f_TestAndQueueActorForRender(actor);
            f_AdvanceActorTimedFrameSequence(actor);
        }
        if (g_TimeStopped == 0) {
            f_UpdateBundleWeightState(actor);
            f_StartBundleSwingFromHit(actor);
            f_UpdateBundleRopeStretch(actor);
            f_PlaceBundleAtRopeEnd(actor);
            actor->hitAngle = 0;
        }
        break;
    case 2:
        f_TestAndQueueActorForRender(actor);
        switch (actor->subState) {
        case 4:
            f_UpdateBundleState2_4(actor);
            break;
        case 5:
            f_UpdateBundleState2_5(actor);
            break;
        case 0:
        case 6:
            f_UpdateBundleState2_6(actor);
            break;
        case 1:
        case 2:
        case 3:
            break;
        }
        f_AdvanceActorTimedFrameSequence(actor);
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

#define STEP() S16_AT(a, 0x58) += S16_AT(a, 0x4C); S16_AT(a, 0x4C) += S16_AT(a, 0x52)
#define SWAP(st) \
        S16_AT(a, 0x74) = st; \
        S16_AT(a, 0x4C) = S16_AT(a, 0x48); \
        S16_AT(a, 0x48) = -S16_AT(a, 0x48); \
        S16_AT(a, 0x52) = -S16_AT(a, 0x52); \
        S16_AT(a, 0x48) -= S16_AT(a, 0x52);
void f_StartBundleSwingFromHit(Actor *arg)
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

    switch (S16_AT(a, 0x74)) {
    case 0:
        c1 = f_TestWrappedAngleSide(a[0x2B] << 4, S16_AT(a, 0x56), 0) != 0;
        h = S16_AT(a, 0x58);
        c2 = h >= 0;
        if (S16_AT(a, 0x58) >= 0) v = S16_AT(a, 0x58); else v = -S16_AT(a, 0x58);
        if (c1 != c2) {
            v += 0x9C;
        } else {
            v = 0x9C - v;
            if (v < 0) {
                v = 0;
            }
        }
        d = v >> 3;
        if (f_TestWrappedAngleSide(a[0x2B] << 4, S16_AT(a, 0x56), 0) != 0) {
            S16_AT(a, 0x48) = -0x18;
            S16_AT(a, 0x4C) = d;
            S16_AT(a, 0x52) = -2;
            if (c1 != c2) {
                S16_AT(a, 0x74) = 3;
            } else {
                S16_AT(a, 0x74) = 1;
            }
        } else {
            S16_AT(a, 0x4C) = -d;
            S16_AT(a, 0x48) = 0x18;
            S16_AT(a, 0x52) = 2;
            if (c1 != c2) {
                S16_AT(a, 0x74) = 4;
            } else {
                S16_AT(a, 0x74) = 2;
            }
        }
        if (a[0x29] != 0) {
            S16_AT(a, 0x52) <<= 1;
        }
        break;
    case 3:
        STEP();
        if (S16_AT(a, 0x58) >= 0) {
            S16_AT(a, 0x74) = 1;
        }
        break;
    case 1:
        STEP();
        if (S16_AT(a, 0x58) <= 0) {
            SWAP(2)
        }
        break;
    case 4:
        STEP();
        if (S16_AT(a, 0x58) <= 0) {
            S16_AT(a, 0x74) = 2;
        }
        break;
    case 2:
        STEP();
        if (S16_AT(a, 0x58) >= 0) {
            SWAP(1)
        }
        break;
    }
    if (S16_AT(a, 0x74) > 0 && S16_AT(a, 0x48) * S16_AT(a, 0x52) <= 0) {
        S16_AT(a, 0x58) = 0;
        S16_AT(a, 0x4C) = 0;
        S16_AT(a, 0x48) = 0;
        S16_AT(a, 0x52) = 0;
        S16_AT(a, 0x74) = -1;
    }
}

void f_UpdateBundleRopeStretch(Actor *actor)
{
    switch (actor->scriptArg2) {
    case 0:
    case 4:
        actor->velY = 8;
        actor->unk4E = -8;
        actor->unk50 = -2;
        if (actor->scriptArg2 == 0) {
            actor->scriptArg2 = 1;
            actor->unk6A = actor->unk66 + 30;
        } else {
            actor->scriptArg2 = 2;
            actor->unk6A = actor->unk66;
        }
        break;
    case 1:
        actor->unk68 += actor->velY;
        if (actor->unk68 >= actor->unk6A) {
            actor->scriptArg2++;
        }
        break;
    case 2:
        actor->unk68 += actor->velY;
        actor->velY += actor->unk50;
        if (actor->unk68 <= actor->unk6A) {
            actor->scriptArg2 = 3;
            actor->velY = actor->unk4E;
            actor->unk4E = -actor->unk4E;
            actor->unk50 = -actor->unk50;
            actor->unk4E -= actor->unk50;
        }
        break;
    case 3:
        actor->unk68 += actor->velY;
        actor->velY += actor->unk50;
        if (actor->unk68 >= actor->unk6A) {
            actor->scriptArg2 = 2;
            actor->velY = actor->unk4E;
            actor->unk4E = -actor->unk4E;
            actor->unk50 = -actor->unk50;
            actor->unk4E -= actor->unk50;
        }
        break;
    }
    if (actor->scriptArg2 > 0 && actor->unk4E * actor->unk50 <= 0) {
        actor->velY = 0;
        actor->unk4E = 0;
        actor->unk50 = 0;
        actor->scriptArg2 = -1;
        actor->unk68 = actor->unk6A;
    }
}

void f_PlaceBundleAtRopeEnd(Actor *actor)
{
    s32 ang = actor->rotZ;
    s32 c = rsin(ang);
    s32 d = rcos(ang);
    s16 k;

    actor->y = actor->unk62 + ((d * actor->unk68) >> 12);
    k = (-c * actor->unk68) >> 12;
    actor->z = actor->unk64 + ((-rsin(actor->rotY) * k) >> 12);
    actor->x = actor->unk60 + ((-rcos(actor->rotY) * k) >> 12);
}

void f_UpdateBundleWeightState(Actor *actor)
{
    switch (actor->step) {
    case 0:
        if (actor->onGround != 0) {
            actor->partFrame = 0;
            actor->scriptArg1 = 0;
            actor->scriptArg2 = 0;
            actor->step++;
        } else if (actor->hitAngle != 0) {
            actor->scriptArg1 = 0;
        }
        break;
    case 1:
        if (actor->onGround == 0) {
            actor->partFrame = 0xF0;
            actor->scriptArg2 = 4;
            actor->step = 0;
        }
        break;
    }
}

void f_UpdateBundleRopeActor();
void f_UpdateBundleState2_4(Actor *actor)
{
    if (actor->behaviour == 1) {
        actor->behaviour = 0;
        AS_S32(actor->resource) = g_FileTableEntry10;
        f_StartActorTimedFrameSequence(actor, D_80140E40_u8Array, 12);
        f_SpawnTransientEffectAtFixedPosition(0x24, POS(actor), -10);
        actor->heightOffset = 0x28;
        actor->renderMode = 0;
        actor->height = 0x50;
    }
    actor->flags = 1;
    actor->state = 1;
    actor->subState = 0;
}

void f_UpdateBundleState2_5(Actor *actor)
{
    actor->flags = 1;
    actor->state = 1;
    actor->subState = 0;
    if (actor->behaviour == 0) {
        actor->behaviour = 1;
        AS_S32(actor->resource) = g_FileTableEntry10;
        f_StartActorTimedFrameSequence(actor, D_80140E40_u8Array, 8);
        actor->heightOffset = 100;
        actor->renderMode = 1;
        actor->height = 0x8C;
    }
}

void f_UpdateBundleState2_6(Actor *actor) {
    actor->flags = 1;
    actor->state = 1;
    actor->subState = 0;
}

s32 f_IsBundleInTombaSection(Actor *actor)
{
    if (g_TombaZone >= 10) {
        goto ret0;
    }
    switch (g_TombaZone) {
    case 8:
        if (actor->zone < 6) {
            goto ret0;
        }
        break;
    case 4:
    case 5:
    case 7:
    ret0:
        return 0;
    case 6:
        if (actor->zone != 6) {
            return 0;
        }
        break;
    }
    return 1;
}

void f_UpdateContactBoxActor(Actor *actor) {
    switch (actor->state) {
    case 0:
        actor->radius = 290;
        actor->width = 580;
        actor->heightOffset = 300;
        actor->state = 1;
        actor->flags = 1;
        actor->height = 600;
        f_UpdateActorUnscaledModelTransforms(actor);
        break;
    case 1:
        f_TestAndQueueActorForRender(actor);
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

extern u8 g_EventTheEvilIcePigPlate;
extern u8 g_Tomba_clothes;
/* Lifecycle for the Evil Ice Pig plate. Contact starts event 0x33; using the required clothes updates the
 * event, records the indexed destroyed-statue bit, focuses the camera, and destroys the plate.\n\nEvent
 * ownership atlas: starts 0x33 The Evil Ice Pig Plate!; completes 0x33 The Evil Ice Pig Plate!. */
void f_UpdateEvilIcePigPlateActor(Actor *actor)
{
    s16 sp[8];

    switch (actor->state) {
    case 0:
        if (f_InitializeSinglePartActorModel(actor, 0xC, 0x5D) == 0) {
            actor->radius = 0x50;
            actor->width = 0xA0;
            actor->heightOffset = 0x140;
            actor->height = 0x140;
            actor->flags = 1;
            actor->hitAngle = 0;
            actor->onGround = 0;
            actor->rotX = 0;
            actor->rotY = 0x800;
            actor->rotZ = 0;
            actor->state++;
        }
        break;
    case 1:
        if (actor->onGround != 0 && g_EventTheEvilIcePigPlate == 0) {
            f_StartEvent(0x33);
        }
        if (f_TestAndQueueActorForRender(actor) != 0) {
            f_UpdateActorUnscaledModelTransforms(actor);
        }
        actor->hitAngle = 0;
        actor->onGround = 0;
        break;
    case 2:
        switch (actor->step) {
        case 0:
            if (g_Tomba_clothes != 0x13) {
                actor->flags = 1;
                actor->state = 1;
                actor->subState = 0;
                actor->step = 0;
                actor->onGround = 0;
                if (f_TestAndQueueActorForRender(actor) != 0) {
                    f_UpdateActorUnscaledModelTransforms(actor);
                }
            } else {
                actor->step = 1;
                f_UpdateEvent(0x33);
                g_GameState.pad1[0x1CC] |= 1 << actor->subtype;
                f_SetCameraMode(8, &g_GameState);
                sp[1] = actor->x;
                sp[3] = actor->y - actor->heightOffset / 2;
                sp[5] = actor->z;
                f_SetCameraFocusPosition(sp);
                f_SpawnTransientEffectAtFixedPosition(0x37, sp, -0x20);
                f_SpawnEffectTemplateInstances(*(s32 *)(actor->parts[0] + 0x40), sp, 0x700, 8);
                f_PlaySoundEffect(0xC, 0, 0);
                f_SpawnEffectTemplateInstances(*(s32 *)(actor->parts[0] + 0x40), POS(actor), 0x700, 8);
                f_PlaySoundEffect(0xC, 0, 0);
            }
            break;
        case 1:
            if (g_UsingItem == 0) {
                actor->state = 3;
                f_RestorePreviousCameraMode();
            }
            break;
        }
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

typedef struct { s16 h[7]; } E8013F238;
extern E8013F238 D_8013F238[];
/* Allocates model part i and fills it from the table row i. */
void f_AddActorModelPartFromTable(Actor *actor, s32 i)
{
    u8 **slot;
    u8 *e = f_AllocateActorModelPart();

    slot = (u8 **)((u8 *)actor + i * 4);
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
        f_SetActorPartModel(slot[0x30], 0x12, i);
        actor->partCount = i;
        actor->partFrame = i;
        f_PlaySoundEffect(0x80, 0, 0);
    } else {
        actor->state = 3;
    }
}

typedef struct {
    u8 pad[0xC0];
    u8 *part[8];
} A4608;
extern s32 *D_800E7E74;
static inline u8 *f4608_part(Actor *actor, s32 k)
{
    return ((A4608 *)actor)->part[k];
}
/* The ice round Tomba while he is frozen (f_UpdateTombaFrozenSlideAction): its pieces grow one after another, and
 * break one by one when he stops. */
void f_UpdateFreezingTombaIceActor(u8 *a)
{
    Tomba *tomba = g_Tomba;
    s32 i;
    s32 k;
    s32 n;
    u8 *q;
    u8 *p;

    switch (a[4]) {
    case 0:
        /* only while he does it */
        if (tomba->z < 6441 || g_ScriptedInteractionMode != 0 || !(tomba->unk177 & 2) || (tomba->appearanceFlags & 0x640)) {
            a[4] = 3;
            break;
        }
        a[4] = 1;
        a[0xB] = 0;
        a[0xD] = 0;
        f_AddActorModelPartFromTable(a, 0);
        /* the first piece */
        a[0x46] = 1;
        S16_AT(a, 0xBC) = 0x1000;
        S16_AT(a, 0xBA) = 0x1000;
        S16_AT(a, 0xB8) = 0x1000;
        S16_AT(a, 0x42) = 0;
        break;
    case 1:
        switch (a[5]) {
        case 0: /* The last piece grows; two frames each, up to four. */
            p = f4608_part(a, a[0x46] - 1);
            S16_AT(p, 0x3A) += 0x800;
            p = f4608_part(a, a[0x46] - 1);
            if (U16_AT(p, 0x3A) >= 0x1000) {
                S16_AT(p, 0x3A) = 0x1000;
            }
            S16_AT(a, 0x42)++;
            if (S16_AT(a, 0x42) >= a[0x46] * 2) {
                S16_AT(f4608_part(a, a[0x46] - 1), 0x3A) = 0x1000;
                f_AddActorModelPartFromTable(a, a[0x46]);
                a[0x46]++;
                if (a[0x46] >= 4) {
                    a[5]++;
                }
            }
            break;
        case 1:
            p = f4608_part(a, a[0x46] - 1);
            S16_AT(p, 0x3A) += 0x800;
            p = f4608_part(a, a[0x46] - 1);
            if (U16_AT(p, 0x3A) >= 0x1000) {
                S16_AT(p, 0x3A) = 0x1000;
                a[5]++;
            }
            break;
        case 2: /* all out */
            break;
        }
        if (tomba->z < 6441 || g_ScriptedInteractionMode != 0 || !(tomba->unk177 & 2) || (tomba->appearanceFlags & 0x640)) {
            a[4] = 2;
            a[5] = 0;
        }
        goto tail;
    case 2: /* break the last one: six pieces fly */
        switch (a[5]) {
        case 0:
            f_PlaySoundEffect(0x2D, 0xB, -0x32);
            k = a[0x46] - 1;
            n = f_CountEffectTemplates(S32_AT(f4608_part(a, k), 0x40));
            for (i = 0; i < 6; i++) {
                if (i >= n) {
                    break;
                }
                q = f_AllocateTemplateEffectSlot();
                if (q != 0) {
                    q[1] = 1;
                    S16_AT(q, 0xC) = 0x800;
                    q[2] = i;
                    S16_AT(q, 0x1E) = U16_AT(f4608_part(a, k), 0x2C);
                    S16_AT(q, 0x22) = U16_AT(f4608_part(a, k), 0x30);
                    S16_AT(q, 0x26) = U16_AT(f4608_part(a, k), 0x34);
                    f_InitializeEffectSlotFromTemplateIndex(q, S32_AT(f4608_part(a, k), 0x40), i);
                }
            }
            g_FreeModelPartCount++;
            *--D_800E7E74 = (s32)((A4608 *)a)->part[k];
            a[9]--;
            a[0x46]--;
            /* the next one, three frames later */
            if (a[0x46] == 0) {
                a[4] = 3;
            } else {
                S16_AT(a, 0x40) = 3;
                a[5]++;
            }
            break;
        case 1:
            if (--S16_AT(a, 0x40) == 0) {
                a[5]--;
            }
            break;
        }
    tail: /* It stays on Tomba. */
        do {
            S16_AT(a, 0x2E) = tomba->x;
            S16_AT(a, 0x32) = tomba->y;
            S16_AT(a, 0x36) = tomba->z;
        } while (0);
        S16_AT(a, 0x54) = tomba->rotX;
        S16_AT(a, 0x56) = tomba->rotY;
        S16_AT(a, 0x58) = tomba->rotZ;
        f_UpdateActorScaledModelTransforms(a);
        a[1] = tomba->active;
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

typedef struct { u8 pad[0xC0]; u8 *parts[1]; } AP;
extern u8 D_8013F300[];
extern u16 *D_8013F2E0[];
/* Pieces of scenery of this area, by kind (a[3]), each one built from a table; kind 6 is a door that opens
 * and closes with the interior. */
void f_UpdateInteriorRoomActor(u8 *a) {
    u16 *p;
    s32 i;
    AP *q;
    u8 *n;
    u8 *e;
    switch (a[4]) {
    case 0:
        a[8] = D_8013F300[a[3] * 2];
        /* no room for its pieces */
        if (g_FreeModelPartCount < a[8]) {
            a[4] = 3;
            break;
        }
        a[9] = a[8];
        a[4]++;
        a[0xD] = 0;
        a[0xB] = 0;
        p = D_8013F2E0[a[3]];
        /* the pieces */
        for (i = 0; i < a[8]; i++) {
            q = (AP *)(a + i * 4);
            n = f_AllocateActorModelPart();
            q->parts[0] = n;
            U16_AT(n, 6) = *p++;
            U16_AT(q->parts[0], 0) = *p++;
            U16_AT(q->parts[0], 2) = *p++;
            U16_AT(q->parts[0], 4) = *p++;
            U16_AT(q->parts[0], 8) = *p++;
            U16_AT(q->parts[0], 0xA) = *p++;
            U16_AT(q->parts[0], 0xC) = *p++;
            f_SetActorPartModel(q->parts[0], 0xC, (s16)*p++);
        }
        a[0xBF] = 0;
        S16_AT(a, 0x54) = 0;
        S16_AT(a, 0x56) = 0;
        S16_AT(a, 0x58) = 0;
        /* what each kind needs */
        switch (a[3]) {
        case 0: /* a sound that goes on */
            *(s32 *)(a + 0x60) = f_PlaySoundEffect(0x84, 0, 0);
            break;
        case 1:
        case 3:
        case 4:
        case 5:
        case 7:
            break;
        case 2:
            S16_AT(a, 0x56) = -0x177;
            break;
        case 6: /* the door */
            a[0x46] = 1;
            a[0xBF] = 1;
            S16_AT(PTR_AT(a, 0xC4), 0) = 0x3340 - S16_AT(a, 0x2E);
            S16_AT(PTR_AT(a, 0xC4), 2) = -0x2FC0 - S16_AT(a, 0x32);
            S16_AT(PTR_AT(a, 0xC4), 4) = 0x1900 - S16_AT(a, 0x36);
            f_UpdateEvent(0x57);
            break;
        }
        break;
    case 1:
        /* the door: shuts after Tomba and opens again */
        if (a[3] == 6) {
            e = PTR_AT(a, 0xC4);
            switch (a[5]) {
            case 0:
                a[5]++;
                U16_AT(e, 0xE) = U16_AT(e, 0xA);
                f_InitializeInteriorDoorPartOpenYaw(a);
                break;
            case 1:
                if (g_InteriorTransition == 2) {
                    S16_AT(a, 0x40) = 0;
                    a[5]++;
                }
                break;
            case 2:
                if (++S16_AT(a, 0x40) >= 0x19) {
                    if (f_CloseMirroredInteriorDoorPart(a) != 0) {
                        a[5]++;
                    }
                }
                break;
            case 3:
                if (g_InteriorTransition == 3) {
                    a[5]++;
                }
                break;
            case 4:
                if (f_OpenInteriorDoorPart(a) != 0) {
                    a[5]++;
                }
                break;
            case 5:
                break;
            }
        }
        a[1] = 1;
        f_UpdateActorUnscaledModelTransforms(a);
        break;
    case 2:
        break;
    case 3:
        /* stop the sound */
        if (a[3] == 0) {
            f_StopSoundEffectHandle(*(s32 *)(a + 0x60));
        }
        f_DestroyActor(a);
        break;
    }
}

typedef struct { u8 pad[0xC0]; u8 *parts[1]; } PartsOwner;
typedef struct { s16 v[4]; } PartInit;
typedef struct { s16 v[6]; } PartInit6;
extern PartInit6 D_8013F310[];
void f_InitializeFivePartMechanism(PartsOwner *a)
{
    s32 i;
    u8 *q;

    if (g_FreeModelPartCount < 5) {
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
        q = f_AllocateActorModelPart();
        a->parts[i] = q;
        *(s16 *)(q + 6) = -1;
        *(s16 *)(a->parts[i] + 0) = D_8013F310[i].v[0];
        *(s16 *)(a->parts[i] + 2) = D_8013F310[i].v[1];
        *(s16 *)(a->parts[i] + 4) = D_8013F310[i].v[2];
        *(s16 *)(a->parts[i] + 8) = D_8013F310[i].v[3];
        *(s16 *)(a->parts[i] + 0xA) = D_8013F310[i].v[4];
        *(s16 *)(a->parts[i] + 0xC) = D_8013F310[i].v[5];
        f_SetActorPartModel(a->parts[i], 0xC, 0xE);
    }
    f_UpdateActorUnscaledModelTransforms(a);
}

extern u8 g_EventTabooFruit;
void f_SpawnMechanismBeamsWhenSolved(Actor *actor) {
    s32 i;
    u8 *p;
    s16 *q;

    switch (actor->subState) {
    case 0:
        if (g_EventTabooFruit != 0) {
            actor->subState = 0x63;
        } else {
            actor->subState++;
        }
        break;
    case 1:
        if (D_800BF9C0 & 0x80) {
            for (i = 0; i < actor->partFrame; i++) {
                p = f_SpawnTransientEffect(0x615, 0);
                if (p != 0) {
                    p[3] = 0;
                    p[0x28] |= 0x80;
                    S16_AT(p, 0x50) = U16_AT(S32_AT((u8 *)actor + i * 4, 0xC0), 0x2C);
                    q = (s16 *)(p + 0x50);
                    q[1] = U16_AT(S32_AT((u8 *)actor + i * 4, 0xC0), 0x30) - 0x64;
                    q[2] = U16_AT(S32_AT((u8 *)actor + i * 4, 0xC0), 0x34);
                    q[4] = 0x3D80;
                    q[5] = -0x1EE8;
                    q[6] = 0x2882;
                    f_PlaySoundEffect(0x38, 0xD, 0);
                }
            }
            actor->subState = 0x63;
        }
        break;
    case 0x63:
        break;
    }
    f_UpdateActorUnscaledModelTransforms(actor);
    actor->active = 1;
}

typedef struct { s16 pad0, a, pad1, b, pad2, c; } V191;
extern u8 D_800E807E;
void f_UpdateFallingBoulderLanding(u8 *a) {
    V191 v;
    u8 *p;
    switch (a[5]) {
    case 0:
        S16_AT(a, 0x50) += 4;
        S16_AT(a, 0x32) += S16_AT(a, 0x50);
        if (S16_AT(a, 0x32) >= -0x2F94) {
            S16_AT(a, 0x32) = -0x2F94;
            S16_AT(a, 0x40) = 0;
            D_800E807E = 1;
            f_PlaySoundEffect(0x32, -8, 0);
            f_StartControllerVibration(0, 0, 0xF0, 8);
            a[5]++;
        }
        break;
    case 1:
        S16_AT(a, 0x58) = 0x20 - (rand() & 0x3F);
        if (++S16_AT(a, 0x40) >= 8) {
            D_800E807E = 0;
            S16_AT(a, 0x58) = 0;
            a[5]++;
            break;
        }
        v.a = (((0x40 - (rand() & 0x7F)) * rcos(0xA81)) >> 12) + 0x32AA;
        v.b = (rand() & 0x3F) - 0x2FA8;
        v.c = (((0x40 - (rand() & 0x7F)) * -rsin(0xA81)) >> 12) + 0x4650;
        p = (u8 *)f_SpawnTransientEffectAtFixedPosition(0, &v, -0x64);
        if (p != 0) {
            p[0x28] |= 0x80;
        }
        break;
    case 2:
        if (g_InsideWeaponlessInterior == 0) {
            a[4] = 3;
        }
        break;
    }
    f_UpdateActorScaledOffsetModelTransforms(a);
    a[1] = 1;
}

void f_InitializeFallingRock(Actor *actor) {
    s32 n;

    if (actor->behaviour == 0) {
        n = 0x2F;
    } else if (rand() & 1) {
        n = 0x2F;
    } else {
        n = 0x30;
    }
    if (f_InitializeSinglePartActorModel(actor, 0xC, n) == 0) {
        switch (actor->behaviour) {
        case 0:
            actor->y = -0x334F;
            {
                s32 x = g_TombaX_u16;
                s32 z = g_TombaZ_u16;
                actor->x = x - 0x3E;
                actor->z = z + 0x52;
            }
            break;
        case 1:
            actor->x = 0x313F;
            actor->y = (rand() & 0xFF) - 0x30D4;
            actor->z = 0x40EE;
            actor->speed = 0x2000 - (rand() & 3) * 0x120;
            break;
        default:
            if (rand() & 1) {
                actor->x = 0x33B8;
                actor->y = -0x319C;
                actor->z = 0x415D;
            } else {
                actor->x = 0x3228;
                actor->y = -0x3070;
                actor->z = 0x41A0;
            }
            actor->y += rand() & 0x7F;
            actor->speed = (rand() & 0x3FF) + 0x2000;
            break;
        }
        if (actor->behaviour != 0) {
            actor->velX = rcos(0x281) >> 4;
            actor->velZ = -rsin(0x281) >> 4;
            actor->velY = -0x1800;
            actor->unk50 = 0x380;
        }
    }
}

void f_UpdateFirstFallingRock(Actor *actor) {
    switch (actor->subState) {
    case 0:
        actor->rotZ += 0x38;
        actor->y += 0x28;
        if (actor->y >= -0x3045) {
            actor->velY = -0x2000;
            actor->unk50 = 0x380;
            actor->velX = rcos(0x834);
            actor->velZ = -rsin(0x834);
            actor->speed = 0x28;
            f_StartControllerVibration(0, 0, 0xC0, 4);
            actor->subState++;
        }
        break;
    case 1:
    case 2:
        actor->rotZ -= 0xA8;
        actor->rotY += 0x20;
        f_AdvanceActorAlongVelocity(actor, 1);
        POS_Y(actor) += actor->velY << 8;
        actor->velY += actor->unk50;
        if (actor->velY >= 0x2800) {
            actor->velY = 0x2800;
        }
        if (actor->y >= -0x2F3A) {
            actor->y = -0x2F3A;
            actor->rotY = 0;
            actor->rotZ = 0;
            actor->velY = -0x1C00;
            actor->subState++;
        }
        break;
    case 3:
        if (g_InsideWeaponlessInterior == 0) {
            actor->state = 3;
        }
        break;
    }
}

void f_UpdateBouncingRock(Actor *actor) {
    if (actor->behaviour == 1 && actor->speed >= 0 && actor->z < 0x3F35) {
        actor->speed = -actor->speed;
    }
    switch (actor->subState) {
    case 0:
    case 1:
    case 2:
        actor->rotZ -= 0xA8;
        actor->rotY += 0x20;
        f_AdvanceActorAlongVelocity(actor, 1);
        POS_Y(actor) += actor->velY << 8;
        actor->velY += actor->unk50;
        if (actor->velY >= 0x2800) {
            actor->velY = 0x2800;
        }
        if (actor->y >= -0x2F3A) {
            actor->y = -0x2F3A;
            actor->subState++;
            actor->rotY = 0;
            actor->rotZ = 0;
            actor->speed = actor->speed >> 1;
            actor->velY = actor->subState * 200 - 0x1C00;
        }
        break;
    case 3:
        actor->state = 3;
        break;
    }
}

typedef struct { s16 x, y, z; } V8012F548;
typedef struct { u8 pad[0xC0]; u8 *parts[13]; } A8012F548;
extern V8012F548 D_8013F354[];
extern V8012F548 D_8013F36C[];
extern V8012F548 D_8013F38C[];
extern s16 D_8013F384[];
u8 *f_AllocateActorModelPart();
#define PT(a, i) (((A8012F548 *)(a))->parts[i])
/* Initializes mode-7 Summit mechanism geometry when g_FreeModelPartCount is at least 13; otherwise retires
 * the actor. It allocates 13 part records, fills four groups from A05 coordinate/model tables, and positions
 * a final part at +0xF0. Initial part heights depend on the delivered-Kujara count. */
void f_InitializeSummitPhamAssemblyParts(Actor *actor)
{
    s32 i;

    if (g_FreeModelPartCount < 0xD) {
        actor->state = 3;
        return;
    }
    actor->partFrame = 0xD;
    actor->partCount = 0xD;
    actor->renderMode = 0;
    actor->renderKind = 0;
    actor->rotX = 0;
    actor->rotY = -0x177;
    actor->rotZ = 0;
    for (i = 0; i < 0xD; i++) {
        PT((u8 *)actor, i) = f_AllocateActorModelPart();
        S16_AT(PT((u8 *)actor, i), 6) = -1;
        S16_AT(PT((u8 *)actor, i), 8) = 0;
        S16_AT(PT((u8 *)actor, i), 0xA) = 0;
        S16_AT(PT((u8 *)actor, i), 0xC) = 0;
    }
    for (i = 0; i < 4; i++) {
        S16_AT(PT((u8 *)actor, i), 0) = D_8013F354[i].x;
        S16_AT(PT((u8 *)actor, i), 2) = D_8013F354[i].y;
        S16_AT(PT((u8 *)actor, i), 4) = D_8013F354[i].z;
        f_SetActorPartModel(PT((u8 *)actor, i), 0xC, 0x1C);
        S16_AT(PT((u8 *)actor, i + 4), 0) = D_8013F36C[i].x;
        if (3 - i < (D_800BF9C4 >> 4) + 2) {
            S16_AT(PT((u8 *)actor, i + 4), 2) = D_8013F36C[i].y;
        } else {
            S16_AT(PT((u8 *)actor, i + 4), 2) = 0x38;
        }
        S16_AT(PT((u8 *)actor, i + 4), 4) = D_8013F36C[i].z;
        f_SetActorPartModel(PT((u8 *)actor, i + 4), 0xC, 0x16);
        S16_AT(PT((u8 *)actor, i + 8), 0) = D_8013F38C[i].x;
        S16_AT(PT((u8 *)actor, i + 8), 2) = D_8013F38C[i].y;
        S16_AT(PT((u8 *)actor, i + 8), 4) = D_8013F38C[i].z;
        S16_AT(PT((u8 *)actor, i + 8), 0xC) = 0x1000;
        f_SetActorPartModel(PT((u8 *)actor, i + 8), 0xC, D_8013F384[i]);
    }
    S16_AT(PT((u8 *)actor, 12), 0) = -0x280;
    S16_AT(PT((u8 *)actor, 12), 2) = -0x3E0;
    S16_AT(PT((u8 *)actor, 12), 4) = 0x60;
    f_SetActorPartModel(PT((u8 *)actor, 12), 0xC, 0x1B);
    actor->unk7E = 0;
}

/* Animates the mode-7 assembly's final part with a sine-based offset, jitters the actor position near fixed
 * scene coordinates, and conditionally spawns transient effects 0x601, 0x609, and 0x60B while Pham progress
 * is below 0x12. */
void f_UpdateSummitPhamAssemblyAmbientEffects(Actor *actor)
{
    u8 *e;
    s16 unused[8];

    AS_U16(actor->unk7C) += rand() & 0x7FF;
    S16_AT(actor->parts[12], 8) = (rsin(actor->unk7C) * S16_AT(actor, 0x7A)) >> 12;
    S16_AT(actor, 0x2E) = f_RandomCenteredOffset(8) + 0x3080;
    actor->y = f_RandomCenteredOffset(8) - 0x2F40;
    S16_AT(actor, 0x36) = f_RandomCenteredOffset(8) + 0x4580;
    if (D_800BF9C6 < 0x12 && !(g_FrameCounter_u16 & actor->unk7E)) {
        e = f_SpawnTransientEffect(0x601, -0x14);
        if (e != 0) {
            e[0x28] |= 0x80;
        }
        e = f_SpawnTransientEffect(0x609, -0x14);
        if (e != 0) {
            e[0x28] |= 0x80;
        }
        e = f_SpawnTransientEffect(0x60B, -0x14);
        if (e != 0) {
            e[0x28] |= 0x80;
        }
    }
}

#define W48 (*(s32 *)(g + 0x48))
extern s16 D_8013F34C[];
/* Updates Summit mechanism mode 7. A transient mask bit starts the delivered-Kujara part motion; Pham
 * progress 1 begins four sequential part drops, 6 raises another group, 0x0E starts the transition effects,
 * and progress beyond 0x14 retires the actor. Writes successive KujaraSummitPhamProgress stages and invokes
 * ambient effects while enabled. */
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
    case 0: /* A delivered Kujara: its place opens, a little each frame. */
        g = g_SceneState;
        if (W48 & 0x40) {
            f_PlaySoundEffect(0x93, 0x14, 0);
            n = (D_800BF9C4 >> 4) + 2;
            /* the third one: all are there */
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
                i = (s32)PTR_AT(q, 0xC0);
                if (S16_AT(i, 2) != -0x60) {
                    S16_AT(i, 2) = U16_AT(i, 2) - 4;
                    if (S16_AT(i, 2) < -0x5F) {
                        f_PlaySoundEffect(0x91, 0x21, 0);
                        S16_AT(PTR_AT(q, 0xC0), 2) = -0x60;
                        W48 = (W48 & ~0x40) | 0x80;
                    }
                }
            }
        }
        break;
    case 1: /* a[6]: what the pham does; D_800BF9C6 = its step */
        switch (a[6]) {
        case 0:
            if (D_800BF9C6 == 1) {
                S16_AT(a, 0x60) = 0;
                a[6]++;
            }
            break;
        case 1: /* four pieces come down, one after another */
            e = ((AP *)a)->parts[S16_AT(a, 0x60) + 8];
            U16_AT(e, 0xC) -= 0x3C;
            if (S16_AT(e, 0xC) < 0x8F9) {
                f_SetActorPartModel(((AP *)a)->parts[S16_AT(a, 0x60)], 0xC, D_8013F34C[S16_AT(a, 0x60)]);
                S16_AT(((AP *)a)->parts[S16_AT(a, 0x60) + 8], 0xC) = 0x8F8;
                if (++S16_AT(a, 0x60) >= 4) {
                    a[6]++;
                }
                D_800BF9C6 = a[0x60] + 1;
            }
            break;
        case 2: /* they go up */
            if (D_800BF9C6 == 6) {
                for (i = 0, j = 0x10; i < 4; j += 4, i++) {
                    U16_AT(PTR_AT(a + j, 0xC0), 2) += 9;
                }
                if (S16_AT(PTR_AT(a, 0xD0), 2) >= 0x38) {
                    for (i = 0, m = 0x38, k = 0x10; i < 4; k += 4, i++) {
                        S16_AT(PTR_AT(a + k, 0xC0), 2) = m;
                    }
                    D_800BF9C6 = 7;
                    a[6]++;
                }
            }
            break;
        case 3: /* It starts: seven steps, each one with a faster shake. */
            if (D_800BF9C6 == 0xE) {
                f_SpawnSummitPhamProgressEffect60D();
                S16_AT(a, 0x7E) = 0x3F;
                S16_AT(a, 0x7C) = 0;
                S16_AT(a, 0x7A) = 0xAA;
                S16_AT(a, 0x42) = 0;
                S16_AT(a, 0x40) = 0;
                a[6]++;
            }
            break;
        case 4:
            if (S16_AT(a, 0x40) != 0) {
                S16_AT(a, 0x40)--;
            } else {
                t = U16_AT(a, 0x7E);
                if (t == 3) {
                    a[6]++;
                } else {
                S16_AT(a, 0x7E) = t >> 1;
                S16_AT(a, 0x40) = 0x80;
                U16_AT(a, 0x7A) += 0xAA;
                h = (u8 *)&g_GameState;
                h[0x156]++;
                }
            }
            break;
        case 5: /* done */
            if (D_800BF9C6 >= 0x15) {
                a[4] = 2;
            }
            break;
        }
        if (S16_AT(a, 0x7E) != 0) {
            f_UpdateSummitPhamAssemblyAmbientEffects(a);
        }
        break;
    }
    f_UpdateActorUnscaledModelTransforms(a);
    a[1] = 1;
}

extern u8 D_8013F3A4[];
extern s16 g_TombaX;
/* Runs Summit mechanism mode 8. MysteryProgress 1 starts a script and enables the effect; after Pham progress
 * 0x0D it pulses color and jitters position. Beyond progress 0x14 it swaps its part model and, once Tomba
 * crosses the X threshold, spawns a linked mode-5 actor. */
void f_UpdateSummitPhamMode8ScriptAndEffect(Actor *actor)
{
    u8 *g;
    Actor *q;
    s32 c;

    switch (actor->subState) {
    case 0:
        g = g_GameState_u8Array_2;
        if (g[0x17B] != 1) {
            break;
        }
        switch (actor->step) {
        case 0:
            f_InitializeActorScript(actor, 0, D_8013F3A4);
            actor->scriptStatus = 2;
            actor->step++;
            break;
        case 1:
            f_RunActorScriptInterpreter(actor);
            if (actor->scriptStatus == 0xFF) {
                actor->tintR = actor->tintG = actor->tintB = 0x7F;
                actor->unk60 = 0;
                actor->renderMode |= 2;
                g[0x17B] = 0;
                actor->subState++;
            }
            break;
        }
        break;
    case 1:
        if (D_800BF9C6 >= 0xE) {
            actor->unk60 += 2;
            if (actor->unk60 >= 0x60) {
                actor->unk60 = 0;
            }
            if (actor->unk60 == 0x30) {
                actor->tintR = actor->tintG = 0x7F;
                actor->tintB = 0x60;
            } else {
                if (actor->unk60 < 0x30) {
                    c = -0x80 - U8_AT(actor, 0x60);
                } else {
                    c = U8_AT(actor, 0x60) + 0x20;
                }
                actor->tintR = actor->tintG = actor->tintB = c;
            }
            actor->x = f_RandomCenteredOffset(8) + 0x3080;
            actor->y = f_RandomCenteredOffset(8) - 0x2F40;
            actor->z = f_RandomCenteredOffset(8) + 0x4580;
        }
        if (D_800BF9C6 >= 0x15) {
            f_SetActorPartModel(actor->parts[0], 0xC, 0x2C);
            actor->renderMode &= 0xFD;
            actor->subState++;
        }
        break;
    case 2:
        if (g_TombaX < 0x31D9) {
            q = f_AllocateActor(0, 1, 3, 0x10);
            if (q != 0) {
                q->callback = f_UpdateKujaraSummitMechanismActor;
                q->subtype = 5;
                q->behaviour = 0;
                AS_PTR(q->linked) = actor;
                q->poolFlags |= 0x80;
            }
            actor->subState++;
        }
        break;
    }
    f_UpdateActorUnscaledModelTransforms(actor);
    actor->active = 1;
}

void f_UpdateRewardThrownByOwner(u8 *a) {
    s16 v[6];
    u8 *p = *(u8 **)(a + 0x10);
    switch (a[6]) {
    case 0:
        a[6] = 1;
        S16_AT(a, 0x40) = 0x10;
    case 1:
        if (--S16_AT(a, 0x40) == 0) {
            S16_AT(a, 0x4A) = -0x2000;
            S16_AT(a, 0x50) = 0x280;
            S16_AT(a, 0x48) = -0x900;
            a[6]++;
            f_PlaySoundEffect(9, 6, 0);
        }
        f_PositionActorFromModelParts(a, 0, *(s32 *)(p + 0xDC), *(s32 *)(p + 0xD0), 0);
        break;
    case 2:
        S32_AT(a, 0x2C) += S16_AT(a, 0x48) << 8;
        S32_AT(a, 0x30) += S16_AT(a, 0x4A) << 8;
        U16_AT(a, 0x4A) += U16_AT(a, 0x50);
        if (S16_AT(a, 0x32) >= -0x1F38) {
            S16_AT(a, 0x32) = -0x1F38;
            v[1] = U16_AT(a, 0x2E);
            v[3] = U16_AT(a, 0x32) - 0x78;
            v[5] = U16_AT(a, 0x36);
            p = (u8 *)f_SpawnTransientEffectAtFixedPosition(8, v, 0x1E);
            p[0x28] |= 0x80;
            f_PlaySoundEffect(7, 0, 0);
            a[6]++;
        }
        break;
    }
    if (g_InsideWeaponlessInterior == 0) {
        a[4] = 3;
    }
}

extern s8 *g_FileTableEntry10_s8PtrArray[];
extern void *g_FileTableEntry10_voidPtr;
/* f_SpawnKujaraSummitMechanismActorType5, inlined */
static inline u8 *Spawn_0AFC(Actor *a0, u8 a1)
{
    Actor *r = f_AllocateActor(0, 1, 3, 0x10);

    if (r) {
        r->callback = f_UpdateKujaraSummitMechanismActor;
        r->subtype = 5;
        r->behaviour = a1;
        AS_VOIDP(r->linked) = a0;
        r->poolFlags |= 0x80;
    }
    return r;
}
/* f_InitializeSummitMechanismModel14, inlined */
static inline void f_InitializeSummitMechanismModel14_inl(Actor *actor)
{
    u8 *g = (u8 *)&g_GameState;

    if (*(u16 *)(g + 0x5E6) & 0x20) {
        actor->state = 3;
        return;
    }
    if (g[0x5E] != 0xFF) {
        actor->y = -0x2B5C;
    } else {
        actor->subState = 2;
    }
    f_InitializeSinglePartActorModel(actor, 0xC, 0x14);
}
/* f_InitializeSummitMechanismLid, inlined */
static inline void f_InitializeSummitMechanismLid_inl(Actor *actor)
{
    u8 *g = (u8 *)&g_GameState;
    s32 k;

    if (*(u16 *)(g + 0x5E6) & 0x20) {
        actor->state = 3;
        return;
    }
    if (g[0x5D] == 0xFF) {
        Spawn_0AFC(actor, 1);
        actor->subState = 3;
        k = 0x2C;
    } else {
        k = 0x27;
        actor->step = 0;
        g[0x17B] = 0;
    }
    if (f_InitializeSinglePartActorModel(actor, 0xC, k) == 0) {
        actor->rotY = -0x177;
    }
}
static inline void flag_inl(Actor *actor, s32 k, s32 m)
{
    u8 *g;

    AS_S32(actor->resource) = (s32)g_FileTableEntry10_s8PtrArray[0];
    f_StartActorTimedFrameSequence(actor, D_80140E40_u8Array, k);
    actor->renderKind = 0x10;
    actor->renderMode = 0;
    actor->spriteClut = 0;
    actor->unk5A = 0;
    actor->unk47 = 0;
    actor->partFrame = 0;
    g = (u8 *)&g_GameState;
    if (!(g[0x150] & m)) {
        g[0x150] |= m;
        actor->behaviour = 0;
    } else {
        actor->behaviour = 1;
    }
}
/* f_InitializeSummitMechanismSprite, inlined */
static inline void f_InitializeSummitMechanismSprite_inl(Actor *actor)
{
    u8 *g;

    AS_S32(actor->resource) = (s32)g_FileTableEntry10_s8PtrArray[0];
    f_StartActorTimedFrameSequence(actor, D_80140E40_u8Array, 0xB);
    actor->renderKind = 0x10;
    actor->unk5A = -0x400;
    actor->renderMode = 0;
    actor->spriteClut = 0;
    actor->unk47 = 1;
    actor->partFrame = 0;
    g = (u8 *)&g_GameState;
    if (!(g[0x150] & 1)) {
        g[0x150] |= 1;
        actor->behaviour = 0;
    } else {
        actor->behaviour = 1;
    }
}
/* Shared lifecycle for eleven table-driven summit mechanism placements, routing ladder, Pham, rare-fish,
 * purification, and Static Explosion modes to their specialized helpers. */
void f_UpdateKujaraSummitMechanismActor(Actor *actor)
{
    u8 *p;

    switch (actor->state) {
    case 0: /* set up, by kind (subtype) */
        actor->state = 1;
        switch (actor->subtype) {
        case 0: /* five pieces */
            f_InitializeFivePartMechanism(actor);
            break;
        case 1:
            AS_S32(actor->resource) = g_FileTableEntry10;
            f_StartActorTimedFrameSequence(actor, D_80140E40_u8Array, 0xD);
            actor->renderMode = 1;
            actor->renderKind = 0x11;
            actor->spriteClut = 0;
            S16_AT(actor, 0x7A) = 0x1800;
            actor->unk7C = 0x1800;
            actor->unk7E = 0x1800;
            actor->unk5A = 0;
            actor->unk47 = 0;
            actor->partFrame = 0;
            break;
        case 2: /* the ladder */
            f_InitializeSummitMechanismModel14_inl(actor);
            break;
        case 3:
        case 4:
            break;
        case 5: /* a sprite that falls or is already down (behaviour) */
            actor->x = 0x3243;
            if (actor->behaviour != 0) {
                actor->y = -0x2FA8;
                actor->rotZ = 0;
                actor->subState = 2;
            } else {
                actor->y = -0x3390;
                actor->rotZ = 0x200;
            }
            actor->z = 0x463C;
            if (f_InitializeSinglePartActorModel(actor, 0xC, 0x54) == 0) {
                actor->scaleZ = 0x800;
                actor->scaleY = 0x800;
                actor->scaleX = 0x800;
                actor->rotY = 0;
                actor->rotX = 0;
                actor->unk50 = 0x38;
            }
            break;
        case 6:
            f_InitializeFallingRock(actor);
            break;
        case 7: /* the pham and its parts */
            f_InitializeSummitPhamAssemblyParts(actor);
            break;
        case 8:
            f_InitializeSummitMechanismLid_inl(actor);
            break;
        case 9:
            if (f_InitializeSinglePartActorModel(actor, 0xC, 0x28) == 0) {
                actor->rotY = -0x177;
            }
            break;
        case 10:
            if (f_InitializeSinglePartActorModel(actor, 0xC, 0x29) == 0) {
                actor->rotY = -0x177;
            }
            break;
        case 11:
            break;
        case 12:
            actor->resource = g_FileTableEntry10_voidPtr;
            f_StartActorTimedFrameSequence(actor, D_80140E40_u8Array, 0x12);
            actor->renderMode = 0;
            actor->spriteClut = 0;
            actor->renderKind = 0x10;
            actor->unk5A = 0;
            actor->unk47 = 0;
            actor->partFrame = 0;
            break;
        case 13: /* four flags */
            f_InitializeSummitMechanismSprite_inl(actor);
            break;
        case 14:
            flag_inl(actor, 3, 2);
            break;
        case 15:
            flag_inl(actor, 5, 4);
            break;
        case 16:
            flag_inl(actor, 4, 8);
            break;
        case 17: /* something held by another actor */
            if (f_InitializeSinglePartActorModel(actor, 0xC, 0x2A) == 0) {
                actor->rotY = 0x800;
                actor->rotZ = 0x400;
                actor->rotX = 0;
                S16_AT(actor->parts[0], 2) = 0x40;
                S16_AT(actor->parts[0], 4) = -0x40;
            }
            break;
        }
        break;
    case 1: /* every frame */
        switch (actor->subtype) {
        case 0:
            f_SpawnMechanismBeamsWhenSolved(actor);
            break;
        case 1:
        case 12:
            actor->active = 1;
            f_AdvanceActorTimedFrameSequence(actor);
            break;
        case 2: /* the ladder comes up when bit 2 of the step of its quest is set */
            switch (actor->subState) {
            case 0:
                if (D_800BF9BE & 4) {
                    actor->y -= 8;
                    if (actor->y < -0x2F0D) {
                        actor->subState++;
                    } else if (!(*(u16 *)g_FrameCounter & 3)) {
                        f_PlaySoundEffect(0x8F, 0, 0);
                    }
                }
                break;
            case 1: /* up */
                actor->y = -0x2F00;
                g_GameState.pad1[0x14D] |= 8;
                actor->subState++;
                break;
            }
            f_UpdateActorUnscaledModelTransforms(actor);
            actor->active = 1;
            break;
        case 3:
        case 4:
            break;
        case 5:
            f_UpdateFallingBoulderLanding(actor);
            break;
        case 6: /* the effects of the explosion */
            switch (actor->behaviour) {
            case 0:
                f_UpdateFirstFallingRock(actor);
                break;
            case 1:
            case 2:
                f_UpdateBouncingRock(actor);
                break;
            }
            f_UpdateActorUnscaledModelTransforms(actor);
            actor->active = 1;
            break;
        case 7:
            f_UpdateSummitPhamAssemblyProgress(actor);
            break;
        case 8:
            f_UpdateSummitPhamMode8ScriptAndEffect(actor);
            break;
        case 9: /* until the pham is running */
        case 10:
            if (D_800BF9C6 >= 0x15) {
                actor->state = 2;
            }
            f_UpdateActorUnscaledModelTransforms(actor);
            actor->active = 1;
            break;
        case 11:
            break;
        case 13:
        case 14:
        case 15:
        case 16:
            if (actor->behaviour == 0) {
                f_UpdateRewardThrownByOwner(actor);
            }
            actor->active = 1;
            f_AdvanceActorTimedFrameSequence(actor);
            break;
        case 17: /* It follows part 7 of the actor that holds it. */
            p = actor->linked;
            actor->active = 1;
            actor->x = S16_AT(*(u8 **)(p + 0xDC), 0x2C);
            actor->y = S16_AT(*(u8 **)(p + 0xDC), 0x30);
            actor->z = S16_AT(*(u8 **)(p + 0xDC), 0x34);
            f_UpdateActorScaledOffsetModelTransforms(actor);
            break;
        }
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

void f_UpdateReturnedKujaraInteriorActor();
void f_InitializeSummitGlintSprite(Actor *actor)
{
    AS_S32(actor->resource) = g_FileTableEntry10;
    f_StartActorTimedFrameSequence(actor, D_80140E40_u8Array, 0xD);
    actor->renderMode = 1;
    actor->renderKind = 0x11;
    actor->spriteClut = 0;
    S16_AT(actor, 0x7A) = 0x1800;
    actor->unk7C = 0x1800;
    actor->unk7E = 0x1800;
    actor->unk5A = 0;
    actor->unk47 = 0;
    actor->partFrame = 0;
}

void f_ShowTimedFrameSprite(void *arg0) {
    S8_AT(arg0, 1) = 1;
    f_AdvanceActorTimedFrameSequence();
}

void f_InitializeSummitMechanismModel14(Actor *actor)
{
    u8 *g = (u8 *)&g_GameState;

    if (*(u16 *)(g + 0x5E6) & 0x20) {
        actor->state = 3;
        return;
    }
    if (g[0x5E] != 0xFF) {
        actor->y = -0x2B5C;
    } else {
        actor->subState = 2;
    }
    f_InitializeSinglePartActorModel(actor, 0xC, 0x14);
}

void f_UpdateSummitMechanismRise(Actor *actor) {
    u8 *g;
    switch (actor->subState) {
    case 0:
        if (D_800BF9BE & 4) {
            actor->y -= 8;
            if (actor->y < -0x2F0D) {
                actor->subState++;
            } else if (!(g_FrameCounter_u16 & 3)) {
                f_PlaySoundEffect(0x8F, 0, 0);
            }
        }
        break;
    case 1:
        g = (u8 *)&g_GameState;
        actor->y = -0x2F00;
        g[0x14E] |= 8;
        actor->subState++;
        break;
    }
    f_UpdateActorUnscaledModelTransforms(actor);
    actor->active = 1;
}

u8 *f_SpawnKujaraSummitMechanismActorType5(void *a0, u8 a1)
{
    Actor *r = f_AllocateActor(0, 1, 3, 0x10);

    if (r) {
        r->callback = f_UpdateKujaraSummitMechanismActor;
        r->subtype = 5;
        r->behaviour = a1;
        AS_VOIDP(r->linked) = a0;
        r->poolFlags |= 0x80;
    }
    return r;
}

u8 *f_SpawnKujaraSummitMechanismActorType6(Actor *a0, u8 a1)
{
    Actor *r = f_AllocateActor(0, 1, 3, 0x10);

    if (r) {
        r->callback = f_UpdateKujaraSummitMechanismActor;
        r->subtype = 0x6;
        r->behaviour = a1;
        AS_VOIDP(r->linked) = a0;
        r->poolFlags |= 0x80;
    }
    return r;
}

s32 f_SpawnExplosionEffect(s32 arg0, s32 arg1) {
    void *var_v0;
    void *var_v1;

    if (arg0 == 0) {
        var_v0 = f_SpawnTransientEffect(arg1, -0x14);
        var_v1 = var_v0;
    } else {
        var_v0 = f_SpawnTransientEffectAtFixedPosition(arg1, arg0, -0x14);
        var_v1 = var_v0;
    }
    if (var_v1 != NULL) {
        var_v0 = (void *) (U8_AT(var_v1, 0x28) | 0x80);
        U8_AT(var_v1, 0x28) = (u8) var_v0;
    }
    return (s32) var_v0;
}

void f_InitializeSummitMechanismLid(Actor *actor)
{
    u8 *g = (u8 *)&g_GameState;
    s32 k;

    if (*(u16 *)(g + 0x5E6) & 0x20) {
        actor->state = 3;
        return;
    }
    if (g[0x5D] == 0xFF) {
        Spawn_0AFC(actor, 1);
        actor->subState = 3;
        k = 0x2C;
    } else {
        k = 0x27;
        actor->step = 0;
        g[0x17B] = 0;
    }
    if (f_InitializeSinglePartActorModel(actor, 0xC, k) == 0) {
        actor->rotY = -0x177;
    }
}

/* Gives the actor its one-part model, turned by a fixed angle. */
void f_InitializeStaticModelActor(Actor *actor)
{
    if (f_InitializeSinglePartActorModel(actor, 0xC, 0x28) == 0) {
        actor->rotY = -0x177;
    }
}

void f_UpdateSummitMechanismUntilStep15(Actor *actor) {
    if ((u8) D_800BF9C6 >= 0x15U) {
        actor->state = 2;
    }
    f_UpdateActorUnscaledModelTransforms(actor);
    actor->active = 1;
}

/* Gives the actor its one-part model, turned by a fixed angle. */
void f_InitializeStaticModelActor2(Actor *actor)
{
    if (f_InitializeSinglePartActorModel(actor, 0xC, 0x29) == 0) {
        actor->rotY = -0x177;
    }
}

void f_UpdateSummitMechanismUntilStep15_80130C80(Actor *actor) {
    if ((u8) D_800BF9C6 >= 0x15U) {
        actor->state = 2;
    }
    f_UpdateActorUnscaledModelTransforms(actor);
    actor->active = 1;
}

/* Sets the actor up as a sprite with a timed frame sequence. */
void f_InitializeTimedSpriteActor(Actor *actor)
{
    actor->resource = g_FileTableEntry10_voidPtr;
    f_StartActorTimedFrameSequence(actor, D_80140E40_u8Array, 0x12);
    actor->renderMode = 0;
    actor->spriteClut = 0;
    actor->renderKind = 0x10;
    actor->unk5A = 0;
    actor->unk47 = 0;
    actor->partFrame = 0;
}

void f_ShowTimedFrameSprite_80130D20(void *arg0) {
    S8_AT(arg0, 1) = 1;
    f_AdvanceActorTimedFrameSequence();
}

u8 *f_SpawnPlacedRareItem(void *a0, s32 a1)
{
    Actor *r = f_AllocateActor(0, 0, 3, 0x10);

    if (r) {
        r->callback = f_UpdateKujaraSummitMechanismActor;
        r->subtype = a1 + 0xD;
        AS_VOIDP(r->linked) = a0;
        r->poolFlags |= 0x80;
    }
    return r;
}

void f_InitializeSummitMechanismSprite(Actor *actor)
{
    u8 *g;

    AS_S32(actor->resource) = (s32)g_FileTableEntry10_s8PtrArray[0];
    f_StartActorTimedFrameSequence(actor, D_80140E40_u8Array, 0xB);
    actor->renderKind = 0x10;
    actor->unk5A = -0x400;
    actor->renderMode = 0;
    actor->spriteClut = 0;
    actor->unk47 = 1;
    actor->partFrame = 0;
    g = (u8 *)&g_GameState;
    if (!(g[0x150] & 1)) {
        g[0x150] |= 1;
        actor->behaviour = 0;
    } else {
        actor->behaviour = 1;
    }
}

void f_UpdateThrownSummitReward(void *arg0) {
    if (U8_AT(arg0, 0x5E) == 0) {
        ((void (*)())f_UpdateRewardThrownByOwner)();
    }
    S8_AT(arg0, 1) = 1;
    f_AdvanceActorTimedFrameSequence(arg0);
}

void f_InitializeThrownRewardA(Actor *actor)
{
    u8 *g;

    AS_S32(actor->resource) = (s32)g_FileTableEntry10_s8PtrArray[0];
    f_StartActorTimedFrameSequence(actor, D_80140E40_u8Array, 3);
    actor->renderKind = 0x10;
    actor->renderMode = 0;
    actor->spriteClut = 0;
    actor->unk5A = 0;
    actor->unk47 = 0;
    actor->partFrame = 0;
    g = (u8 *)&g_GameState;
    if (!(g[0x150] & 2)) {
        g[0x150] |= 2;
        actor->behaviour = 0;
    } else {
        actor->behaviour = 1;
    }
}

void f_UpdateThrownSummitReward_80130F10(void *arg0) {
    if (U8_AT(arg0, 0x5E) == 0) {
        ((void (*)())f_UpdateRewardThrownByOwner)();
    }
    S8_AT(arg0, 1) = 1;
    f_AdvanceActorTimedFrameSequence(arg0);
}

void f_InitializeThrownRewardB(Actor *actor)
{
    u8 *g;

    AS_S32(actor->resource) = (s32)g_FileTableEntry10_s8PtrArray[0];
    f_StartActorTimedFrameSequence(actor, D_80140E40_u8Array, 5);
    actor->renderKind = 0x10;
    actor->renderMode = 0;
    actor->spriteClut = 0;
    actor->unk5A = 0;
    actor->unk47 = 0;
    actor->partFrame = 0;
    g = (u8 *)&g_GameState;
    if (!(g[0x150] & 4)) {
        g[0x150] |= 4;
        actor->behaviour = 0;
    } else {
        actor->behaviour = 1;
    }
}

void f_UpdateThrownSummitReward_80130FE0(void *arg0) {
    if (U8_AT(arg0, 0x5E) == 0) {
        ((void (*)())f_UpdateRewardThrownByOwner)();
    }
    S8_AT(arg0, 1) = 1;
    f_AdvanceActorTimedFrameSequence(arg0);
}

void f_InitializeThrownRewardC(Actor *actor)
{
    u8 *g;

    AS_S32(actor->resource) = (s32)g_FileTableEntry10_s8PtrArray[0];
    f_StartActorTimedFrameSequence(actor, D_80140E40_u8Array, 4);
    actor->renderKind = 0x10;
    actor->renderMode = 0;
    actor->spriteClut = 0;
    actor->unk5A = 0;
    actor->unk47 = 0;
    actor->partFrame = 0;
    g = (u8 *)&g_GameState;
    if (!(g[0x150] & 8)) {
        g[0x150] |= 8;
        actor->behaviour = 0;
    } else {
        actor->behaviour = 1;
    }
}

void f_UpdateThrownSummitReward_801310B0(void *arg0) {
    if (U8_AT(arg0, 0x5E) == 0) {
        ((void (*)())f_UpdateRewardThrownByOwner)();
    }
    S8_AT(arg0, 1) = 1;
    f_AdvanceActorTimedFrameSequence(arg0);
}

void f_UpdateKujaraSummitMechanismActor();
void f_UpdateWashingShedMechanismActor();
u8 *f_SpawnKujaraSummitMechanismActorType11(void *a0)
{
    Actor *r = f_AllocateActor(0, 1, 3, 0x10);

    if (r) {
        r->callback = f_UpdateKujaraSummitMechanismActor;
        r->subtype = 0x11;
        AS_VOIDP(r->linked) = a0;
        r->poolFlags |= 0x80;
    }
    return r;
}

extern PartInit D_8013F3BC[];
void f_InitializeThreePartWasherMechanism(PartsOwner *a)
{
    s32 i;
    u8 *q;
    PartInit *t;

    if (g_FreeModelPartCount < 3) {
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
        q = f_AllocateActorModelPart();
        a->parts[i] = q;
        *(s16 *)(q + 6) = -1;
        *(s16 *)(a->parts[i] + 0) = D_8013F3BC[i].v[0];
        *(s16 *)(a->parts[i] + 2) = D_8013F3BC[i].v[1];
        *(s16 *)(a->parts[i] + 4) = D_8013F3BC[i].v[2];
        *(s16 *)(a->parts[i] + 8) = 0;
        *(s16 *)(a->parts[i] + 0xA) = 0;
        *(s16 *)(a->parts[i] + 0xC) = 0;
        f_SetActorPartModel(a->parts[i], 0xC, D_8013F3BC[i].v[3]);
    }
}

void f_InitializeWasherDebris(PartsOwner *a)
{
    s32 i;
    u8 *q;
    s32 r;

    if (g_FreeModelPartCount < 3) {
        a->pad[4] = 3;
        return;
    }
    a->pad[8] = 3;
    a->pad[9] = 3;
    a->pad[0xD] = 0;
    a->pad[0xB] = 0;
    *(s16 *)(a->pad + 0x54) = 0;
    *(s16 *)(a->pad + 0x56) = 0;
    r = rand() & 3;
    if (r == 3) {
        r = 1;
    }
    *(s16 *)(a->pad + 0x58) = (r - 1) << 9;
    *(s16 *)(a->pad + 0x2E) = 0x3A7F;
    *(s16 *)(a->pad + 0x32) = -0x1910;
    *(s16 *)(a->pad + 0x36) = 0x20E1;
    for (i = 0; i < a->pad[8]; i++) {
        q = f_AllocateActorModelPart();
        a->parts[i] = q;
        *(s16 *)(q + 6) = -1;
        *(s16 *)(a->parts[i] + 0) = 0;
        *(s16 *)(a->parts[i] + 2) = 0;
        *(s16 *)(a->parts[i] + 4) = 0;
        *(s16 *)(a->parts[i] + 8) = 0x800;
        *(s16 *)(a->parts[i] + 0xA) = 0;
        *(s16 *)(a->parts[i] + 0xC) = 0;
        f_SetActorPartModel(a->parts[i], 0xC, D_8013F3BC[i].v[3]);
    }
}

#define C(p, o) ((u8 *)S32_AT(p, o))
void f_UpdateWasherDebris(Actor *actor) {
    switch (actor->subState) {
    case 0:
        actor->subState++;
        actor->timer = 0x2D;
        actor->velY = -0x2000;
        actor->unk50 = 0x200;
        actor->velX = 8;
        break;
    case 1:
        POS_Y(actor) += actor->velY << 8;
        actor->velY += actor->unk50;
        U16_AT(C((u8 *)actor, 0xC0), 4) -= actor->velX;
        U16_AT(C((u8 *)actor, 0xC0), 0xC) += 0x40;
        U16_AT(C((u8 *)actor, 0xC8), 4) += actor->velX;
        U16_AT(C((u8 *)actor, 0xC8), 0xC) -= 0x40;
        U16_AT(C((u8 *)actor, 0xC4), 0xA) -= 0x20;
        U16_AT(C((u8 *)actor, 0xC4), 0xC) -= 0x40;
        actor->timer--;
        if (actor->timer == 0) {
            actor->state = 3;
        } else if (actor->timer == 0x28) {
            f_PlaySoundEffect(0x2D, 8, 0);
        }
        break;
    }
    f_UpdateActorUnscaledModelTransforms(actor);
    actor->active = 1;
}

void f_InitializeBlockDebris(PartsOwner *a, s32 b)
{
    s32 i;
    u8 *q;
    u8 *o;

    if (g_FreeModelPartCount < 3) {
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
        q = f_AllocateActorModelPart();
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
        f_SetActorPartModel(a->parts[i], 0xC, D_8013F3BC[i + b].v[3]);
    }
}

void f_UpdateBlockDebris(Actor *actor) {
    register s32 one __asm__("$4"); u8 t;
    switch (actor->subState) {
    case 0:
        one = 1;
        actor->timer = 0x20;
        actor->subState = one;
        actor->velY = -0x3000;
        t = actor->behaviour;
        if (t == 0) { S16_AT(actor, 0x50) = 0x380; } else { S16_AT(actor, 0x50) = 0x480; }
        actor->velX = 0x10;
        break;
    case 1:
        POS_Y(actor) += actor->velY << 8;
        AS_U16(actor->velY) += U16_AT(actor, 0x50);
        U16_AT(actor->parts[0], 4) -= AS_U16(actor->velX);
        U16_AT(actor->parts[0], 0xC) += 0x40;
        U16_AT(actor->parts[2], 4) += AS_U16(actor->velX);
        U16_AT(actor->parts[2], 0xC) -= 0x40;
        U16_AT(actor->parts[1], 0xA) -= 0x20;
        U16_AT(actor->parts[1], 0xC) -= 0x40;
        actor->timer--;
        if (actor->timer == -1) {
            actor->state = 3;
        }
        break;
    }
    f_UpdateActorScaledOffsetModelTransforms(actor);
    actor->active = 1;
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
extern u16 D_801003F8_u16;
extern s16 *D_8013F49C[];
extern u8 D_8013F4AC[][2];
/* Initializes the variant-selected multipart presentation actor used by the Kujara Washing intro, timeout,
 * success, and retry states. */
void f_InitializeKujaraWashingPresentationActor(PartActor *a)
{
    s16 *src;
    s32 i;
    s32 n;
    s32 d;

    a->partFrame = D_8013F4AC[a->pickupBehaviour][0];
    d = g_FreeModelPartCount;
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
    a->z = D_801003F8_u16;
    src = D_8013F49C[a->pickupBehaviour];
    for (i = 0; i < a->partFrame; i++) {
        a->parts[i] = f_AllocateActorModelPart();
        S16_AT(a->parts[i], 6) = -1;
        S16_AT(a->parts[i], 0) = *src++;
        S16_AT(a->parts[i], 2) = *src++;
        S16_AT(a->parts[i], 4) = *src++;
        S16_AT(a->parts[i], 8) = 0;
        S16_AT(a->parts[i], 0xA) = 0;
        S16_AT(a->parts[i], 0xC) = 0;
        f_SetActorPartModel(a->parts[i], 0xC, *src++);
    }
}

extern s8 D_800BF841;
/* Runs the washing start presentation: sequence 0x0B, repeated effect 0x613, Tomba animations 0xBD through
 * 0xBF, then the persistent level HUD. */
void f_RunKujaraWashingStartPresentation(u8 *a)
{
    Tomba *tomba = g_Tomba;

    switch (a[5]) {
    case 0:
        a[5]++;
        D_800BF841 = 0;
        f_PlaySequencedMusic(0xB);
        f_SpawnTransientEffect(0x613, -0x32);
    case 1:
        if (tomba->subState == 0) {
            *(s16 *)(a + 0x40) = 0x10;
            a[5]++;
            f_SetTombaAnimationIfChanged(tomba, 0xBD, 4);
            tomba->state = 4;
            tomba->subState = 0x21;
            tomba->step = 0;
            tomba->rotZ = 0;
        }
        break;
    case 2:
        if (--*(s16 *)(a + 0x40) == 0) {
            f_SetTombaAnimationIfChanged(tomba, 0xBE, 4);
            tomba->step = 0;
            *(s16 *)(a + 0x40) = 0xC;
            a[5]++;
        }
        break;
    case 3:
        if (--*(s16 *)(a + 0x40) == 0) {
            f_SetTombaAnimationIfChanged(tomba, 0xBF, 4);
            tomba->step = 0;
            a[5]++;
        }
        break;
    case 4:
        f_DrawKujaraWashingLevelLabel(a);
        f_UpdateActorUnscaledModelTransforms(a);
        a[1] = 1;
        break;
    }
    if (!(g_FrameCounter_u16 & 0xF)) {
        f_SpawnTransientEffect(0x613, -0x32);
    }
}

/* Dispatches Kujara Washing presentation modes. Mode zero runs the start sequence, mode one runs timeout
 * animation 0xE2 with sequence 0x0C, and modes two/three show result feedback and the level HUD. */
void f_UpdateKujaraWashingPresentationActor(Actor *actor) {
    Tomba *tomba;

    switch (actor->behaviour) {
    case 0:
        f_RunKujaraWashingStartPresentation(actor);
        break;
    case 1:
        tomba = g_Tomba;
        switch (actor->subState) {
        case 0:
            actor->subState = 1;
            D_800BF841_u8 = 0;
            f_PlaySequencedMusic(0xC);
        case 1:
            if (tomba->subState == 0) {
                actor->timer = 0x10;
                actor->subState++;
                f_SetTombaAnimationIfChanged(tomba, 0xE2, 4);
                tomba->state = 4;
                tomba->subState = 0x21;
                tomba->step = 0;
                tomba->rotZ = 0;
            } else if (tomba->interaction != 0) {
                actor->timer = 0x10;
                actor->subState++;
            }
            break;
        case 2:
            break;
        }
        f_DrawKujaraWashingLevelLabel(actor);
        f_UpdateActorUnscaledModelTransforms(actor);
        actor->active = 1;
        break;
    case 2:
        f_DrawKujaraWashingLevelLabel(actor);
        f_UpdateActorUnscaledModelTransforms(actor);
        actor->active = 1;
        break;
    case 3:
        if (actor->subState == 0) {
            actor->subState = 1;
            f_PlaySoundEffect(0x92, 0, 0);
        }
        f_DrawKujaraWashingLevelLabel(actor);
        f_UpdateActorUnscaledModelTransforms(actor);
        actor->active = 1;
        break;
    }
}

#define PH(o, f) (*(s16 *)(*(u8 **)(a + (o)) + (f)))
void f_UpdateFallingBlockDebris(u8 *a) {
    s32 r;

    switch (a[5]) {
    case 0:
        a[5]++;
        S16_AT(a, 0x40) = 0x14;
        S16_AT(a, 0x4A) = -0x600;
        r = U16_AT(a, 0x32) + 0x28;
        S16_AT(a, 0x32) = r - a[0x5E] * 140;
        S16_AT(a, 0x50) = a[0x5E] * 128 + 0x280;
        PH(0xC0, 4) -= (rand() & 0x1F) + 0xAA;
        PH(0xC8, 4) += (rand() & 0x1F) + 0xAA;
        break;
    case 1:
        S32_AT(a, 0x30) += S16_AT(a, 0x4A) << 8;
        S16_AT(a, 0x4A) += U16_AT(a, 0x50);
        PH(0xC0, 0xC) += 0x38;
        PH(0xC4, 0xC) -= 0x28;
        PH(0xC8, 0xC) -= 0x40;
        PH(0xC4, 0xA) -= 0x10;
        if (--S16_AT(a, 0x40) == -1) {
            a[4] = 3;
        }
        break;
    }
    f_UpdateActorScaledOffsetModelTransforms(a);
    a[1] = 1;
}

void f_UpdateMachineBreakdownCutscene(u8 *a) {
    s32 pos[3];

    switch (a[6]) {
    case 0:
        if (D_800BFA11 == 2) {
            a[6] = 1;
            g_CameraState_mode = 8;
            f_SetCameraFocusPosition(a + 0x2C);
            S16_AT(a, 0x40) = 0x3C;
        }
        break;
    case 1:
        if ((U16_AT(a, 0x40) & 7) == 0) {
            U16_AT(pos, 2) = U16_AT(a, 0x2E);
            U16_AT(pos, 6) = U16_AT(a, 0x32) - 0xC8;
            U16_AT(pos, 10) = U16_AT(a, 0x36);
            f_SpawnTransientEffectAtFixedPosition(0x60A, pos, -0x3C);
        }
        if ((g_FrameCounter_u16 & 3) == 0) {
            f_SpawnWashingShedMechanismActorType8(a);
            U16_AT(pos, 2) = U16_AT(a, 0x2E);
            U16_AT(pos, 6) = U16_AT(a, 0x32) - 0x64;
            U16_AT(pos, 10) = U16_AT(a, 0x36);
            f_SpawnTransientEffectAtFixedPosition(3, pos, -0x3C);
        }
        if (--S16_AT(a, 0x40) == 0) {
            D_800BFA11 = 3;
            a[0x5E] = 1;
            a[6] = 0;
            f_SpawnTransientEffectAtFixedPosition(0x15, a + 0x2C, -0x3C);
            f_SetActorPartModel(S32_AT(a, 0xC0), 0xC, 0x56);
            f_PlaySoundEffect(0xC, -0xF, 0);
        } else {
            f_SetCameraFocusPosition(a + 0x2C);
        }
        break;
    case 2:
        break;
    }
}

typedef struct { s16 pad0, a, pad1, b, pad2, c; } V178;
void f_UpdateWashingMachineSmoke(Actor *actor) {
    V178 v;
    switch (actor->behaviour) {
    case 0:
        f_UpdateMachineBreakdownCutscene(actor);
        break;
    case 1:
        if (actor->step == 0 && D_800BFA11 >= 4) {
            f_SetActorPartModel(AS_S32(actor->parts[0]), 0xC, 0x55);
            actor->step++;
        }
        break;
    }
    switch (actor->subStep) {
    case 0:
        if ((g_MinigameMenu & 0x80) && D_800BF858 != 0) {
            if ((*(u16 *)g_FrameCounter & 7) == 0) {
                v.a = actor->x;
                v.b = actor->y - 0x64;
                v.c = actor->z;
                f_SpawnTransientEffectAtFixedPosition(3, &v, -0x3C);
            }
        } else {
            if (g_MinigameMenu == 2) goto inc;
            if (g_MinigameMenu == 1) {
            inc:
                actor->subStep++;
            }
        }
        break;
    case 1:
        if (g_MinigameMenu == 0) {
            actor->subStep = 2;
        } else if ((*(u16 *)g_FrameCounter & 3) == 0) {
            v.a = actor->x;
            v.b = actor->y - 0x64;
            v.c = actor->z;
            f_SpawnTransientEffectAtFixedPosition(3, &v, -0x3C);
            v.b = actor->y - 0xC8;
            f_SpawnTransientEffectAtFixedPosition(0x60A, &v, -0x3C);
        }
        break;
    }
    f_UpdateActorUnscaledModelTransforms(actor);
    actor->active = 1;
}

extern s32 g_Travelling;
void f_UpdateWasherSparkHazard(Actor *actor) {
    u8 *g;
    u8 *e;
    Tomba *tomba;

    switch (actor->subState) {
    case 0:
        g = (u8 *)&g_GameState;
        if (g[0xB6] != 0) {
            if (g[0x150] == 0xFF) {
                actor->subState = 0x63;
                e = (u8 *)f_SpawnTransientEffectAtFixedPosition(0x614, POS(actor), -0x20);
                e[0x28] |= 0x80;
                AS_PTR(actor->linked) = e;
            } else {
                actor->subState = 1;
            }
        } else {
            actor->subState = 1;
        }
        break;
    case 1:
        if (D_800BF9C0 == 0xFF) {
            actor->subState = 0x63;
            e = (u8 *)f_SpawnTransientEffectAtFixedPosition(0x614, POS(actor), -0x20);
            e[0x28] |= 0x80;
            AS_PTR(actor->linked) = e;
            f_PlaySoundEffect(0x2E, -0x1E, 0x32);
        }
        break;
    case 0x63:
        tomba = g_Tomba;
        switch (actor->step) {
        case 0:
            if ((u16)(tomba->z - 0x2810) < 0x90 && !(g_Travelling & 0x3000)) {
                f_ApplyTombaStatusCommand(tomba, 3);
                actor->step++;
            }
            break;
        case 1:
            if (!(g_Travelling & 0x3000)) {
                actor->step = 0;
            }
            break;
        }
        break;
    }
}

void f_UpdateFlyingDropletSprite(u8 *a)
{
    switch (a[6]) {
    case 0:
        if (a[0x5E] == 0) {
            S16_AT(a, 0x4A) = -0x1000;
            S16_AT(a, 0x50) = 0x200;
            S16_AT(a, 0x48) = 0;
        } else if (a[0x5E] == 1) {
            S16_AT(a, 0x4A) = -0x1000;
            S16_AT(a, 0x50) = 0x200;
            S16_AT(a, 0x48) = -0x800;
        } else if (a[0x5E] == 2) {
            S16_AT(a, 0x4A) = -0x1000;
            S16_AT(a, 0x50) = 0x200;
            S16_AT(a, 0x48) = 0x800;
        } else {
            S16_AT(a, 0x4A) = -0x2000;
            S16_AT(a, 0x50) = 0x200;
            S16_AT(a, 0x48) = 0;
        }
        S16_AT(a, 0x40) = 0x14;
        a[6]++;
        break;
    case 1:
        if (--S16_AT(a, 0x40) == 0) {
            a[4] = 3;
        }
        U16_AT(a, 0x2E) += 8;
        S32_AT(a, 0x34) += S16_AT(a, 0x48) << 8;
        S32_AT(a, 0x30) += S16_AT(a, 0x4A) << 8;
        U16_AT(a, 0x4A) += U16_AT(a, 0x50);
        break;
    }
    a[1] = 1;
    f_AdvanceActorTimedFrameSequence(a);
}

extern M2C_UNK D_80140E40;
/* f_InitializeWashingMachineModel, inlined */
static inline void f_InitializeWashingMachineModel_inl(Actor *actor)
{
    u8 *g = (u8 *)&g_GameState;

    if (g[0x1A1] < 2 || g[0xBE] == 0xFF) {
        f_InitializeSinglePartActorModel(actor, 0xC, 0x55);
        actor->behaviour = 0;
    } else {
        f_InitializeSinglePartActorModel(actor, 0xC, 0x56);
        actor->behaviour = 1;
    }
    actor->renderMode |= 4;
    (actor->parts[0])[0x3F] = 0xE0;
}
/* f_InitializeDropletSprite, inlined */
static inline void f_InitializeDropletSprite_inl(Actor *actor) {
    AS_S32(actor->resource) = (s32) g_FileTableEntry10;
    f_StartActorTimedFrameSequence(actor, &D_80140E40, (rand() & 3) + 0xE);
    actor->renderMode = 0;
    actor->spriteClut = 0;
    actor->renderKind = 0x10;
    actor->unk5A = 0;
    actor->unk47 = 0;
    actor->partFrame = 0;
    actor->behaviour = (s8) (rand() & 3);
    actor->x = 0x3A41;
    actor->y = -0x2D37;
    actor->z = 0x46BE;
}
/* Shared lifecycle for washing-shed machinery and interior props, dispatching model and behavior modes from
 * Washing Machine Fuse and shed-unlock progression. */
void f_UpdateWashingShedMechanismActor(Actor *actor)
{
    u8 *o;

    switch (actor->state) {
    case 0:
        actor->state = 1;
        switch (actor->subtype) {
        case 0:
            f_InitializeThreePartWasherMechanism(actor);
            break;
        case 1:
            f_InitializeWasherDebris(actor);
            break;
        case 2:
            break;
        case 3:
            f_InitializeBlockDebris(actor, 0);
            break;
        case 4:
            f_InitializeKujaraWashingPresentationActor(actor);
            break;
        case 5:
            f_InitializeBlockDebris(actor, 3);
            break;
        case 6:
            f_InitializeWashingMachineModel_inl(actor);
            break;
        case 7:
            AS_S32(actor->linked) = 0;
            break;
        case 8:
            f_InitializeDropletSprite_inl(actor);
            break;
        }
        break;
    case 1:
        switch (actor->subtype) {
        case 0:
            if (g_SceneState[0xE] != 0 && g_SceneState[0xF] == 3) {
                f_UpdateActorUnscaledModelTransforms(actor);
                actor->active = 1;
            }
            break;
        case 1:
            f_UpdateWasherDebris(actor);
            break;
        case 2:
            break;
        case 3:
            f_UpdateBlockDebris(actor);
            break;
        case 4:
            f_UpdateKujaraWashingPresentationActor(actor);
            break;
        case 5:
            f_UpdateFallingBlockDebris(actor);
            break;
        case 6:
            f_UpdateWashingMachineSmoke(actor);
            break;
        case 7:
            f_UpdateWasherSparkHazard(actor);
            break;
        case 8:
            f_UpdateFlyingDropletSprite(actor);
            break;
        }
        break;
    case 2:
        break;
    case 3:
        if (actor->subtype == 7) {
            o = actor->linked;
            if (o != NULL) {
                o[4] = 3;
            }
        }
        f_DestroyActor(actor);
        break;
    }
}

void f_UpdateWashingShedMechanismActor();
void f_SpawnWashingShedMechanismActorType0(void)
{
    Actor *r = f_AllocateActor(0, 0x82, 3, 0x10);

    if (r) {
        r->callback = f_UpdateWashingShedMechanismActor;
        r->x = 0x39E0;
        r->y = -0x184C;
        r->subtype = 0;
        r->z = 0x1F00;
    }
}

void f_ShowModelInInterior3(Actor *actor)
{
    u8 *s = g_SceneState;

    if (s[0xE] && s[0xF] == 3) {
        f_UpdateActorUnscaledModelTransforms(actor);
        actor->active = 1;
    }
}

void f_UpdateWashingShedMechanismActor();
extern S8 D_8013F530[];
void f_SpawnWashingShedMechanismActorType1(Actor *a0)
{
    Actor *r = f_AllocateActor(0, 0x82, 3, 0x10);

    if (r) {
        r->callback = f_UpdateWashingShedMechanismActor;
        r->subtype = 1;
        AS_VOIDP(r->linked) = a0;
    }
}

void f_SpawnWashingShedMechanismActor(Actor *a0, s32 a1)
{
    Actor *r = f_AllocateActor(0, 2, 3, 0x10);

    if (r) {
        r->callback = f_UpdateWashingShedMechanismActor;
        if (a1 < 3) {
            r->subtype = 3;
        } else {
            r->subtype = 5;
            a1 -= 3;
        }
        r->behaviour = a1;
        AS_VOIDP(r->linked) = a0;
    }
}

/* Allocates a washing-shed mechanism actor, assigns the reviewed washing mechanism lifecycle, selects
 * mechanism mode 4, and links it back to the washing expert. */
u8 *f_SpawnWashingShedMinigameMechanismActor(Actor *a0, u8 a1)
{
    Actor *r = f_AllocateActor(0, 3, 3, 0x10);

    if (r) {
        r->callback = f_UpdateWashingShedMechanismActor;
        r->subtype = 4;
        r->behaviour = a1;
        AS_VOIDP(r->linked) = a0;
    }
    return r;
}

void f_UpdateWashingStartPresentation(Actor *actor) {
    Tomba *tomba = g_Tomba;
    switch (actor->subState) {
    case 0:
        actor->subState = 1;
        D_800BF841_u8 = 0;
        f_PlaySequencedMusic(0xC);
    case 1:
        if (tomba->subState == 0) {
            actor->timer = 0x10;
            actor->subState++;
            f_SetTombaAnimationIfChanged(tomba, 0xE2, 4);
            tomba->state = 4;
            tomba->subState = 0x21;
            tomba->step = 0;
            tomba->rotZ = 0;
        } else if (tomba->interaction != 0) {
            actor->timer = 0x10;
            actor->subState++;
        }
        break;
    case 2:
        break;
    }
    f_DrawKujaraWashingLevelLabel(actor);
    f_UpdateActorUnscaledModelTransforms(actor);
    actor->active = 1;
}

void f_UpdateWashingLevelLabelProp(Actor *actor) {
    if (actor->subState == 0) {
        actor->subState = 1U;
        f_PlaySoundEffect(0x92, 0, 0);
    }
    f_DrawKujaraWashingLevelLabel(actor);
    f_UpdateActorUnscaledModelTransforms(actor);
    actor->active = 1;
}

void f_SpawnWashingShedMechanismActorType5(void *a0, u8 a1)
{
    Actor *r = f_AllocateActor(0, 2, 3, 0x10);

    if (r) {
        r->callback = f_UpdateWashingShedMechanismActor;
        r->subtype = 5;
        r->behaviour = a1;
        AS_VOIDP(r->linked) = a0;
    }
}

void f_UpdateWashingShedMechanismActor();
u8 *f_SpawnWashingShedMechanismActorType8(void)
{
    Actor *r = f_AllocateActor(0, 0, 3, 0x10);

    if (r) {
        r->callback = f_UpdateWashingShedMechanismActor;
        r->subtype = 8;
    }
    return r;
}

void f_InitializeWashingMachineModel(Actor *actor)
{
    u8 *g = (u8 *)&g_GameState;

    if (g[0x1A1] < 2 || g[0xBE] == 0xFF) {
        f_InitializeSinglePartActorModel(actor, 0xC, 0x55);
        actor->behaviour = 0;
    } else {
        f_InitializeSinglePartActorModel(actor, 0xC, 0x56);
        actor->behaviour = 1;
    }
    actor->renderMode |= 4;
    (actor->parts[0])[0x3F] = 0xE0;
}

void f_ClearWashingShedLink(void *arg0) {
    S32_AT(arg0, 0x10) = 0;
}

void f_InitializeDropletSprite(Actor *actor) {
    AS_S32(actor->resource) = (s32) g_FileTableEntry10;
    f_StartActorTimedFrameSequence(actor, &D_80140E40, (rand() & 3) + 0xE);
    actor->renderMode = 0;
    actor->spriteClut = 0;
    actor->renderKind = 0x10;
    actor->unk5A = 0;
    actor->unk47 = 0;
    actor->partFrame = 0;
    actor->behaviour = (s8) (rand() & 3);
    actor->x = 0x3A41;
    actor->y = -0x2D37;
    actor->z = 0x46BE;
}

extern s16 D_8013F4B4[][3];
void f_UpdateRoomKujaraIdle(u8 *a) {
    s16 *t;
    switch (a[5]) {
    case 0:
        if ((rand() & 1) == 0) {
            if ((rand() & 0xE) != 0) {
                f_StartActorSkeletalAnimation(a, D_80142108, 4);
                a[0x46] = rand();
                a[0x47] = (rand() & 0x3F) + 0x40;
                a[5] = 2;
            } else {
                f_PlaySoundEffect(0x8A, 0, -0x14);
                f_StartActorSkeletalAnimation(a, D_80142108, 3);
                S16_AT(a, 0x4A) = -0x2000 - (rand() & 0x3FF);
                S16_AT(a, 0x50) = 0x380;
                a[5] = 3;
            }
        } else {
            f_StartActorSkeletalAnimation(a, D_80142108, 4);
            S16_AT(a, 0x40) = (rand() & 0x1F) + 0x20;
            a[5]++;
        }
        break;
    case 1:
        if (--S16_AT(a, 0x40) < 0) {
            a[5] = 0;
        }
        break;
    case 2:
        if (f_StepActorYawTowardAngle(a, a[0x46] << 4, a[0x47]) != 0) {
            a[5] = 0;
        }
        break;
    case 3:
        S32_AT(a, 0x30) += S16_AT(a, 0x4A) << 8;
        S16_AT(a, 0x4A) += S16_AT(a, 0x50);
        t = D_8013F4B4[a[3]];
        if (t[1] <= S16_AT(a, 0x32)) {
            S16_AT(a, 0x32) = t[1];
            f_StartActorSkeletalAnimation(a, D_80142108, 4);
            a[5] = 0;
        }
        break;
    }
}

s32 f_MoveRoomKujaraToPoint(Actor *actor, s16 x, s16 z, s32 flags)
{
    s32 done;

    switch (actor->step) {
    case 0:
        if (!(flags & 0x80) && !(rand() & 3)) {
            f_PlaySoundEffect(0x8A, 0, -0x14);
            actor->velY = -0x2800;
            actor->unk50 = 0x380;
            f_StartActorSkeletalAnimation(actor, D_80142108, 3);
            actor->step = 1;
        } else {
            actor->step = 2;
        }
        break;
    case 1:
        POS_Y(actor) += actor->velY << 8;
        actor->velY += actor->unk50;
        if (actor->y >= -0x2F8E) {
            actor->y = -0x2F8E;
            actor->step++;
        }
        break;
    case 2:
        actor->unk60 = ratan2(actor->z - z, x - actor->x) & 0xFFF;
        f_StartActorSkeletalAnimation(actor, D_80142108, 1);
        actor->step++;
        break;
    case 3:
        if (f_StepActorYawTowardAngle(actor, actor->unk60, 0x100)) {
            f_StartActorSkeletalAnimation(actor, D_80142108, 2);
            actor->velX = rcos(actor->unk60) >> 4;
            actor->velZ = -rsin(actor->unk60) >> 4;
            actor->speed = 0x1800;
            actor->step++;
        }
        break;
    case 4:
        if (!(g_FrameCounter_u16 & 7)) {
            f_PlaySoundEffect(0x89, 0, -0x14);
        }
        POS_X(actor) += actor->velX * actor->speed;
        POS_Z(actor) += actor->velZ * actor->speed;
        done = 0;
        if (!(flags & 2)) {
            if (!(flags & 1)) {
                done = actor->x >= x;
            } else {
                if (actor->x <= x) {
                    done = 1;
                }
            }
        } else {
            if (!(flags & 1)) {
                if (actor->z >= z) {
                    done = 1;
                }
            } else {
                if (actor->z <= z) {
                    done = 1;
                }
            }
        }
        if (done) {
            actor->x = x;
            actor->z = z;
            f_StartActorSkeletalAnimation(actor, D_80142108, 1);
            actor->unk60 = ratan2(actor->z - g_TombaZ, g_TombaX - actor->x) & 0xFFF;
            actor->step++;
        }
        break;
    case 5:
        if (f_StepActorYawTowardAngle(actor, actor->unk60, 0x100)) {
            f_StartActorSkeletalAnimation(actor, D_80142108, 0);
            return 1;
        }
        break;
    }
    return 0;
}

void f_UpdateRoomKujaraMakesWay(u8 *a) {
    switch (a[5]) {
    case 0:
        if ((u32)(g_TombaX_u16 - 0x2E7C) < 0x15F) {
            if (!(g_Tomba_appearanceFlags & 0x200)) {
                a[6] = 0;
                a[5]++;
            }
        }
        break;
    case 1:
        if (f_MoveRoomKujaraToPoint(a, 0x2BCD, 0x4619, 3)) {
            S16_AT(a, 0x40) = 0;
            a[5]++;
        }
        break;
    case 2:
        f_StepActorYawTowardAngle(a, ratan2(S16_AT(a, 0x36) - *(s16 *)&g_TombaZ_u16, *(s16 *)&g_TombaX_u16 - S16_AT(a, 0x2E)) & 0xFFF, 0x100);
        if ((u32)(g_TombaX_u16 - 0x2E7C) >= 0x15F) {
            if (++S16_AT(a, 0x40) >= 0x5A) {
                a[6] = 0;
                a[5]++;
            }
        } else {
            S16_AT(a, 0x40) = 0;
        }
        break;
    case 3:
        if ((u32)(g_TombaX_u16 - 0x2E7C) < 0x15F) {
            a[6] = 0;
            a[5] = 1;
        } else if (f_MoveRoomKujaraToPoint(a, 0x2DAD, 0x4749, 0x82)) {
            a[5] = 0;
        }
        break;
    }
}

void f_UpdateRoomKujaraSwapsPlace(Actor *actor)
{
    s16 x;

    switch (actor->subState) {
    case 0:
        if (g_Tomba_appearanceFlags & 0x200) {
            break;
        }
        x = g_TombaX;
        if (x >= 0x3070) {
            if (x >= 0x3139) {
                break;
            }
        } else if (x < 0x300C) {
            break;
        }
        actor->step = 0;
        actor->subState++;
        break;
    case 1:
        if (f_MoveRoomKujaraToPoint(actor, 0x301D, 0x49D9, 1)) {
            actor->subState++;
        }
        break;
    case 2:
        if (g_Tomba_appearanceFlags & 0x200) {
            break;
        }
        x = g_TombaX;
        if (x >= 0x2E7C) {
            if (x >= 0x2F45) {
                break;
            }
        } else if (x < 0x2E2C) {
            break;
        }
        actor->step = 0;
        actor->subState++;
        break;
    case 3:
        if (f_MoveRoomKujaraToPoint(actor, 0x31C8, 0x46CF, 0)) {
            actor->subState = 0;
        }
        break;
    }
}

extern u8 D_8013BA14[];
/* Lifecycle for the five interior Kujara placements encoded as modes 0x32 through 0x36, normalizing the mode
 * and dispatching animation behavior while inside. */
void f_UpdateReturnedKujaraInteriorActor(Actor *actor)
{
    u8 *g;
    s16 *t;

    switch (actor->state) {
    case 0:
        g = g_FileTable;
        if (f_InitializeMultiPartActorModel(actor, 5, *(s32 *)(g + 0x74), D_8013BA14) == 0) {
            AS_S32(actor->resource) = *(s32 *)(g + 0x80);
        }
        actor->subtype -= 0x32;
        t = D_8013F4B4[actor->subtype];
        actor->x = t[0];
        actor->y = t[1];
        actor->z = t[2];
        f_StartActorSkeletalAnimation(actor, D_80142108, 4);
        actor->rotZ = 0;
        actor->rotY = 0;
        actor->rotX = 0;
        actor->state++;
        break;
    case 1:
        if (g_InsideWeaponlessInterior == 0) {
            actor->state = 3;
            break;
        }
        if (f_TestAndQueueActorForRender(actor) == 0) {
            break;
        }
        switch (actor->subtype) {
        case 0:
        case 1:
        case 2:
            f_UpdateRoomKujaraIdle(actor);
            break;
        case 3:
            f_UpdateRoomKujaraMakesWay(actor);
            break;
        case 4:
            f_UpdateRoomKujaraSwapsPlace(actor);
            break;
        }
        f_AdvanceActorSkeletalAnimation(actor);
        f_UpdateActorScaledOffsetModelTransforms(actor);
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

u8 *f_SpawnReturnedKujaraInteriorActor(Actor *a0, u8 a1)
{
    Actor *r = f_AllocateActor(0, 3, 3, 0x10);

    if (r) {
        r->callback = f_UpdateReturnedKujaraInteriorActor;
        r->subtype = a1;
        AS_VOIDP(r->linked) = a0;
        r->poolFlags |= 0x80;
    }
    return r;
}

/* Lifecycle for an indexed washing launch trigger. Once its low completion bit is set it moves to the
 * configured height, raises shared command bit 0x80, and plays sound 0x91 for the Kujara launch actor. */
void f_UpdateKujaraWashingLaunchTriggerActor(Actor *actor)
{
    u8 *g;

    switch (actor->state) {
    case 0:
        if (f_InitializeSinglePartActorModel(actor, 0xC, 7) != 0) {
            break;
        }
        actor->state++;
        if (!(g_MinigameMenu & 0x80)) {
            actor->behaviour = 0;
            break;
        }
        actor->behaviour = 1;
        actor->unk60 = actor->y;
        actor->unk62 = actor->y = actor->y - 0x3E8;
        break;
    case 1:
        actor->active = 1;
        switch (actor->behaviour) {
        case 0:
            break;
        case 1:
            switch (actor->subState) {
            case 2:
                break;
            case 0:
                if ((g_KujaraWashingTargetStateMask >> actor->subtype) & 1) {
                    actor->subState = 1;
                    actor->velY = 0x6000;
                } else {
                    actor->active = 0;
                }
                break;
            case 1:
                POS_Y(actor) += actor->velY << 8;
                if (actor->y > actor->unk60) {
                    actor->y = actor->unk60;
                    actor->subState++;
                    g = (u8 *)&g_GameState;
                    g[0x159] |= 0x80;
                    f_PlaySoundEffect(0x91, 0, 0);
                }
                break;
            }
            break;
        }
        f_UpdateActorUnscaledModelTransforms(actor);
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

void f_UpdateKujaraWashingTunnelsActor(Actor *actor) {
    switch (actor->state) {
    case 0:
        if (f_InitializeSinglePartActorModel(actor, 0xC, 0) == 0) {
            actor->state++;
            actor->renderMode |= 4;
            actor->parts[0][0x3F] = 0x10;
        }
        break;
    case 1:
        actor->active = 1;
        f_UpdateActorUnscaledModelTransforms(actor);
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

void f_UpdateBundleRopeActor(Actor *actor)
{
    u8 *o = actor->linked;

    switch (actor->state) {
    case 0:
        actor->state = 1;
        actor->renderKind = 0x14;
        break;
    case 1:
        if ((actor->active = o[1]) != 0) {
            actor->unk60 = U16_AT(o, 0x2E);
            actor->unk62 = U16_AT(o, 0x32);
            actor->unk64 = U16_AT(o, 0x36) - 8;
            actor->unk66 = U16_AT(o, 0x2E);
            actor->unk68 = U16_AT(o, 0x32);
            actor->unk6A = U16_AT(o, 0x36) + 8;
            actor->unk6C = U16_AT(o, 0x60);
            actor->unk6E = U16_AT(o, 0x62);
            S16_AT(actor, 0x70) = U16_AT(o, 0x64) - 8;
            actor->scriptCommand = U16_AT(o, 0x60);
            actor->scriptArg1 = U16_AT(o, 0x62);
            actor->scriptArg2 = U16_AT(o, 0x64) + 8;
        }
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

u8 *f_SpawnBundleRope(Actor *parent)
{
    Actor *p = f_AllocateActor(0, 0, 3, 0x18);

    if (p != NULL) {
    VOIDP_AT(p, 0x1C) = f_UpdateBundleRopeActor;
    p->subtype = 0;
    VOIDP_AT(p, 0x10) = parent;
    AS_S32(p->resource) = g_FileTableEntry10;
    f_StartActorTimedFrameSequence(p, D_80140E40_u8Array, 9);
    p->renderMode = 0;
    p->spriteClut = 0;
    p->unk5A = 0;
    p->unk47 = 0;
    p->partFrame = 0;
        return p;
    }
    return NULL;
}

typedef struct { u16 x, y, z; } PtMarker;
extern PtMarker D_8013F4D4[];
/* Moves one temporary Who's the Liar round marker from its source table index at +0x80 to its destination
 * index at +0x82. It derives a planar direction and speed, adds a sine-shaped vertical arc, renders during
 * flight, and retires when the owning sister's round timer reaches zero. */
void f_UpdateWhosTheLiarRoundMarkerMotion(Actor *actor)
{
    PtMarker *p;
    PtMarker *q;
    u8 *o;
    s16 dx;
    s16 dz;
    s32 ang;
    s16 d;

    p = &D_8013F4D4[actor->radius];
    q = &D_8013F4D4[actor->width];
    o = actor->linked;
    switch (actor->subState) {
    case 0:
        if (o[0xBF] != 0) {
            actor->x = p->x;
            actor->y = p->y;
            actor->z = p->z;
            dz = q->z - p->z;
            dx = q->x - p->x;
            ang = ratan2(dz, dx) & 0xFFF;
            actor->velX = rcos(ang) >> 4;
            actor->velZ = rsin(ang) >> 4;
            actor->velY = SquareRoot0(dx * dx + dz * dz);
            actor->speed = (actor->velY << 8) / o[0xBF];
            actor->subState++;
        }
        break;
    case 1:
        f_TestAndQueueActorForRender(actor);
        POS_X(actor) += actor->velX * actor->speed;
        POS_Z(actor) += actor->velZ * actor->speed;
        dx = q->x - actor->x;
        dz = q->z - actor->z;
        d = SquareRoot0(dx * dx + dz * dz);
        actor->y = q->y - (rsin((0x800 / actor->velY) * (actor->velY - d)) >> 4);
        if (o[0xBF] == 0) {
            actor->state = 3;
        }
        break;
    }
}

/* Lifecycle for a temporary Who's the Liar round marker. It selects timed-frame presentation 0x14 through
 * 0x17 from the marker variant, initializes its render state, delegates active movement to the table-indexed
 * arc helper, and destroys the actor after retirement. */
void f_UpdateWhosTheLiarRoundMarkerActor(Actor *actor) {
    u8 temp_v1;

    temp_v1 = actor->state;
    switch (temp_v1) {                              /* irregular */
    case 0:
        AS_S32(actor->resource) = (s32) g_FileTableEntry10;
        f_StartActorTimedFrameSequence(actor, &D_80140E40, actor->subtype + 0x14);
        actor->renderKind = 0x11;
        actor->unk7E = 0x1800;
        actor->unk7C = 0x1800;
        S16_AT(actor, 0x7A) = 0x1800;
        actor->renderMode = 0;
        actor->spriteClut = 0;
        actor->unk47 = 0;
        actor->unk5A = 0;
        actor->partFrame = 0xA;
        actor->state = (u8) (actor->state + 1);
        return;
    case 1:
        f_UpdateWhosTheLiarRoundMarkerMotion(actor);
        return;
    case 3:
        f_DestroyActor(actor);
        /* fallthrough */
    case 2:
        return;
    }
}

extern void f_UpdateWhosTheLiarRoundMarkerActor();
/* Allocates one temporary marker for the four-position Who's the Liar round display. The one-hot position bit
 * selects marker variant 0 through 3, the source and destination two-bit choices are stored as table indices,
 * and the marker is linked to sister A for timing and retirement. */
u8 *f_SpawnWhosTheLiarRoundMarkerActor(Actor *actor, u8 k, u8 x, u8 y) {
    u8 *e = f_AllocateActorRecordByType(0, 3, 1);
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
        S16_AT(e, 0x80) = x;
        S16_AT(e, 0x82) = y;
        *(void (**)())(e + 0x1C) = f_UpdateWhosTheLiarRoundMarkerActor;
        PTR_AT(e, 0x10) = actor;
        e[0x28] |= 0x80;
    }
    return e;
}

extern u8 D_800BFA08;
void f_UpdateObjectInsideBlockActor(Actor *arg0);
void f_IsBlockPickupCollected(s32 i);
void f_IsBlockChestCollected(s32 i);
u8 *f_SpawnBlockContents(Actor *actor, s16 k)
{
    u8 *e = NULL;
    s32 f = 0;

    switch (k) {
    case 4 ... 6:
        if (!((D_800BF9C4 >> (k - 4)) & 1)) {
            e = f_AllocateActorRecordByType(3, 2, 0);
            f = 0x80;
        }
        break;
    case 12 ... 15:
        if (((s32 (*)(s32))f_IsBlockChestCollected)(actor->behaviour) != 0) {
            break;
        }
    case 8 ... 11:
        e = f_AllocateActorRecordByType(3, 2, 0);
        f = 0x80;
        break;
    case 16 ... 20:
        if (((s32 (*)(s32))f_IsBlockPickupCollected)(actor->behaviour) == 0) {
            e = f_AllocateActorRecordByType(0, 2, 0);
        }
        break;
    case 24:
        if (g_GameState.pad1[0x3C] == 1) {
            if (!(g_GameState.pad1[0x197] & 2)) {
                e = f_AllocateActorRecordByType(0, 2, 0);
            }
        }
        break;
    case 25:
        if (!(D_800BFA08 & 4)) {
            e = f_AllocateActorRecordByType(0, 2, 0);
        }
        break;
    case 26:
        if (!(D_800BFA08 & 8)) {
            e = f_AllocateActorRecordByType(0, 2, 0);
        }
        break;
    }
    if (e != NULL) {
        e[2] = 0x37;
        e[3] = k | f;
        *(void **)(e + 0x1C) = f_UpdateObjectInsideBlockActor;
        e[0x5E] = actor->behaviour;
        *(u8 **)(e + 0x10) = actor;
    }
    return e;
}

typedef struct { s32 x, y, z; } Pos4000;
typedef struct { s16 a, b, c, d; } Ent4000;
extern s32 D_8013F4E8[];
extern s32 D_8013F4F8[];
extern s32 g_FileTable_s32Array[];
extern u8 D_80017334[];
extern Ent4000 g_GroundPickupRewardDefinitions[];
#define COPYPOS(a, b) \
    (a)[0x2A] = (b)[0x2A]; \
    *(Pos4000 *)((a) + 0x2C) = *(Pos4000 *)((b) + 0x2C); \
    f_ResolveActorAreaPlanePosition(a); \
    f_ApplyAreaPlaneDirectionToActor(a); \
    if ((a)[3] & 0x80) { \
        s16 t_ = g_GroundYaw; \
        S16_AT(a, 0x58) = 0; \
        S16_AT(a, 0x54) = 0; \
        S16_AT(a, 0x56) = t_; \
    } else { \
        S16_AT(a, 0x5A) = 0; \
        S16_AT(a, 0x58) = 0; \
        S16_AT(a, 0x56) = 0; \
        S16_AT(a, 0x54) = 0; \
    }
/* Set up what is drawn inside a held or caged actor, by its kind (subtype & 0x1F). */
void f_InitializeObjectInsideBlockActor(Actor *actor, u8 *b)
{
    u8 k;
    s32 *def;

    actor->unk64 = 0;
    actor->unk62 = 0;
    actor->unk60 = 0;
    actor->mirrored = 0;
    switch (k = actor->subtype & 0x1F) {
    case 4: /* a Kujara */
    case 5:
    case 6:
        def = D_8013F4E8;
        if (f_InitializeMultiPartActorModel(actor, def[0], g_FileTable_s32Array[def[1]], def[2]) != 0) {
            actor->state = 3;
        } else {
            AS_S32(actor->resource) = g_FileTable_s32Array[def[3]];
            COPYPOS((u8 *)actor, b)
        }
        f_StartActorSkeletalAnimation(actor, D_80142108, 0);
        break;
    case 8: /* the creature of the summit, two animations and two sides */
    case 9:
    case 10:
    case 11:
        def = D_8013F4F8;
        if (f_InitializeMultiPartActorModel(actor, def[0], g_FileTable_s32Array[def[1]], def[2]) != 0) {
            actor->state = 3;
        } else {
            AS_S32(actor->resource) = g_FileTable_s32Array[def[3]];
            COPYPOS((u8 *)actor, b)
        }
        if (k < 10) {
            S16_AT(actor, 0x70) = 0;
            f_StartActorSkeletalAnimation(actor, D_80141E14_u8Array, 2);
        } else {
            S16_AT(actor, 0x70) = 2;
            f_StartActorSkeletalAnimation(actor, D_80141E14_u8Array, 0);
        }
        if (k & 1) {
            actor->mirrored = 1;
            actor->rotY = (actor->rotY + 0x800) & 0xFFF;
        }
        break;
    case 12: /* a chest */
    case 13:
    case 14:
    case 15:
        actor->unk62 = 0x50;
        if (f_InitializeChestModel(actor, k - 0xC) == 0) {
            actor->state = 3;
            break;
        }
        COPYPOS((u8 *)actor, b)
        break;
    case 16: /* the pickups from the ground */
    case 17:
    case 18:
    case 19:
        AS_S32(actor->resource) = g_FileTable_s32Array[0];
        f_StartActorTimedFrameSequence(actor, D_80017334, 0);
        actor->renderMode = 0;
        actor->renderKind = 0x10;
        actor->unk5A = 0;
        COPYPOS((u8 *)actor, b)
        actor->renderKind = 0x11;
        S16_AT(actor, 0x7A) = actor->unk7C = actor->unk7E = 0x1300;
        actor->renderMode |= 1;
        actor->spriteClut = g_GroundPickupRewardDefinitions[k - 0x10].b;
        break;
    case 20: /* a fixed sprite */
        AS_S32(actor->resource) = g_FileTable_s32Array[0];
        f_StartActorTimedFrameSequence(actor, D_80017334, 0xBD);
        actor->renderMode = 0;
        actor->renderKind = 0x10;
        actor->unk5A = 0;
        COPYPOS((u8 *)actor, b)
        break;
    case 24: /* sprites of this area */
        AS_S32(actor->resource) = g_FileTableEntry10;
        f_StartActorTimedFrameSequence(actor, D_80140E40_u8Array, 7);
        actor->renderMode = 0;
        actor->renderKind = 0x10;
        actor->unk5A = 0;
        COPYPOS((u8 *)actor, b)
        break;
    case 25:
        AS_S32(actor->resource) = g_FileTableEntry10;
        f_StartActorTimedFrameSequence(actor, D_80140E40_u8Array, 2);
        actor->renderMode = 0;
        actor->renderKind = 0x10;
        actor->unk5A = 0;
        COPYPOS((u8 *)actor, b)
        break;
    case 26:
        AS_S32(actor->resource) = g_FileTableEntry10;
        f_StartActorTimedFrameSequence(actor, D_80140E40_u8Array, 6);
        actor->renderMode = 0;
        actor->renderKind = 0x10;
        actor->unk5A = 0;
        COPYPOS((u8 *)actor, b)
        break;
    }
}

extern void f_UpdateKujaraFromBlockActor();
extern void f_UpdateKujaraSummitQuestPickupActor();
void f_UpdateObjectInsideBlockState2(Actor *actor) {
    u8 *p;
    actor->subtype &= 0x1F;
    if (actor->subtype == 0) {
        return;
    }
    p = actor->linked;
    S32_AT(actor, 0x4) = 0;
    actor->x = U16_AT(p, 0x2E) + actor->unk60;
    actor->y = U16_AT(p, 0x32) + actor->unk62;
    actor->z = U16_AT(p, 0x36) + actor->unk64;
    actor->zone = p[0x2A];
    actor->rotZ = 0;
    switch (actor->subtype) {
    case 4:
    case 5:
    case 6:
        actor->variant = 0x2E;
        actor->allocClass = 2;
        AS_S32(actor->callback) = (s32)f_UpdateKujaraFromBlockActor;
        actor->subtype -= 4;
        actor->poolFlags |= 0x80;
        break;
    case 8:
    case 9:
    case 10:
    case 11:
        f_ReleaseToradakoFromBlock(actor);
        break;
    case 12:
    case 13:
    case 14:
    case 15:
        actor->subtype -= 0xC;
        f_InitializeBlockChest(actor, actor->behaviour);
        break;
    case 16:
    case 17:
    case 18:
    case 19:
    case 20:
        f_InitializeBlockPickup(actor, actor->behaviour);
        break;
    case 24:
        actor->variant = 3;
        actor->subtype = 1;
        actor->allocClass = 5;
        AS_S32(actor->callback) = (s32)f_UpdateKujaraSummitQuestPickupActor;
        break;
    case 25:
        actor->variant = 3;
        actor->subtype = 2;
        actor->allocClass = 5;
        AS_S32(actor->callback) = (s32)f_UpdateKujaraSummitQuestPickupActor;
        break;
    case 26:
        actor->variant = 3;
        actor->subtype = 3;
        actor->allocClass = 5;
        AS_S32(actor->callback) = (s32)f_UpdateKujaraSummitQuestPickupActor;
        break;
    default:
        actor->state = 3;
        break;
    }
}

void f_UpdateObjectInsideBlockActor(Actor *actor) {
    u8 temp_v1;
    void *temp_s1;

    temp_v1 = actor->state;
    temp_s1 = actor->linked;
    switch (temp_v1) {                              /* irregular */
    case 0:
        f_InitializeObjectInsideBlockActor(actor, temp_s1);
        actor->state = (u8) (actor->state + 1);
        return;
    case 1:
        actor->x = (s16) (U16_AT(temp_s1, 0x2E) + actor->unk60);
        actor->y = (s16) (U16_AT(temp_s1, 0x32) + actor->unk62);
        actor->z = (s16) (U16_AT(temp_s1, 0x36) + actor->unk64);
        if (f_TestAndQueueActorForRenderMode2(actor) != 0) {
            if (actor->subtype & 0x80) {
                if (actor->mirrored == 0) {
                    actor->rotZ = (u16) U16_AT(temp_s1, 0x58);
                } else {
                    actor->rotZ = (u16) (-(s32) U16_AT(temp_s1, 0x58) & 0xFFF);
                }
                f_UpdateActorUnscaledModelTransforms(actor);
                return;
            }
            actor->unk5A = (u16) U16_AT(temp_s1, 0x58);
            return;
        }
        return;
    case 2:
        f_TestAndQueueActorForRenderMode2(actor);
        f_UpdateObjectInsideBlockState2(actor);
        return;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

void f_PlaceObjectInsideBlock(Actor *actor, u8 *b)
{
    actor->zone = b[0x2A];
    *(V3 *)(POS(actor)) = *(V3 *)(b + 0x2C);
    f_ResolveActorAreaPlanePosition(actor, b);
    f_ApplyAreaPlaneDirectionToActor(actor);
    if (actor->subtype & 0x80) {
        s16 v = g_GroundYaw;
        actor->rotZ = 0;
        actor->rotX = 0;
        actor->rotY = v;
    } else {
        actor->unk5A = 0;
        actor->rotZ = 0;
        actor->rotY = 0;
        actor->rotX = 0;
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
extern void *g_UiPrimitiveCursor;
u32 *f_DrawOverlayGt3Batch(u32 *f, u32 *ot, s32 n)
{
    s32 sz[3];
    s32 *otz = (s32 *)0x1F800004;
    T2PolyGT3 *p = g_UiPrimitiveCursor;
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
extern s32 D_80143D2C;
extern s32 D_1F800080_s32;
extern s32 D_1F800084;
extern s32 D_1F800088;
/* GT4 batch of this area: like the normal one, but some far quads come to the front (0x28) and bit 2 of the
 * mode brings a quad 10 nearer. */
u32 *f_DrawOverlayGt4Batch(u32 *f, u32 *ot, s32 n)
{
    s32 sz[4];
    u32 k;
    s32 *otz = (s32 *)0x1F800004;
    T2PolyGT4 *p = g_UiPrimitiveCursor;
    s32 *flg = (s32 *)0x1F800000;
    u32 c;
    u32 w;
    u32 mode;
    s32 b, a, v, e;
    u32 *o;

    /* One quad = 11 words. */
    while (n-- != 0) {
        T2_ldv3p(f);
        w = f[0];
        p->rgb0 = w & 0xFFF0F0F0;
        T2_rtpt();
        p->rgb1 = (w << 4) & 0xF0F0F0;
        c = f[1];
        T2_stflg(flg);
        /* behind the camera or facing away: skip */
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
                    /* off the screen: skip */
                    if ((p->x0 < 320 || p->x1 < 320 || p->x2 < 320 || p->x3 < 320) &&
                        (p->y0 < 240 || p->y1 < 240 || p->y2 < 240 || p->y3 < 240)) {
                        T2_stsz0(&sz[0]);
                        T2_stsz1(&sz[1]);
                        T2_stsz2(&sz[2]);
                        T2_stsz3(&sz[3]);
                        k = c >> 24;
                        /* depth by the furthest corner, the nearest (these are left out), or the average */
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
                        /* very near: a fixed depth */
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
                        /* link it */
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
s32 f_TintPaletteTowardColor(s32 x, s32 y, s32 dx, s32 dy, s32 s) {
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
    LoadImage(&rect, buf);
    return DrawSync(0);
}

extern u8 D_8013F510[];
void f_TintSummitPalettesForFog(void)
{
    s32 i;
    s32 j;
    s16 k;
    s16 x;
    u8 c;
    s16 k_f;

    if (g_PurifiedAreas & 0x20) {
        return;
    }
    for (i = 0; i < 16; i++) {
        k = 0x100;
        j = 0xB2;
        x = ((i & 0xF) << 4) + 0x280;
        c = D_8013F510[i];
        for (; j < 0x100; j++, k++) {
            f_TintPaletteTowardColor(0x2F0, j, x, k, c);
        }
    }
    for (i = 0; i < 16; i++) {
        k_f = 0x180;
        j = 0x1B4;
        x = ((i & 0xF) << 4) + 0x280;
        c = D_8013F510[i];
        for (; j < 0x200; j++, k_f++) {
            f_TintPaletteTowardColor(0x230, j, x, k_f, c);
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
extern Move51DC *g_UiPrimitiveCursor_Move51DCPtr;
extern u32 *g_RenderOrderingTables_u32Ptr;
#define setaddr_(p, _addr) (((PTag51DC *)(p))->addr = (u32)(_addr))
#define getaddr_(p) (u32)(((PTag51DC *)(p))->addr)
#define ADDPRIM(ot, p) setaddr_(p, getaddr_(ot)), setaddr_(ot, p)
void f_CopySkyStripsInVram(void)
{
    Rect51DC r;
    Move51DC *p;
    Move51DC *q;
    s32 i;
    s32 j;

    for (i = 0; i < 0x10; i++) {
        r.x = (((i * 3) / 4) & 0xF) * 16 + 0x280;
        p = g_UiPrimitiveCursor_Move51DCPtr;
        r.y = 0x100;
        r.w = 0x10;
        r.h = 0x4E;
        SetDrawMove(p, &r, 0x2F0, 0xB2);
        g_UiPrimitiveCursor_Move51DCPtr = p + 1;
        j = i * 0x30 + 0x100;
        ADDPRIM(&g_RenderOrderingTables_u32Ptr[j], p);
        r.x = (((i * 3) / 4) & 0xF) * 16 + 0x280;
        r.y = 0x180;
        r.w = 0x10;
        r.h = 0x4C;
        SetDrawMove(p + 1, &r, 0x230, 0x1B4);
        g_UiPrimitiveCursor_Move51DCPtr = p + 2;
        ADDPRIM(&g_RenderOrderingTables_u32Ptr[j], p + 1);
    }
    q = g_UiPrimitiveCursor_Move51DCPtr;
    r.x = 0x370;
    r.y = 0x100;
    r.w = 0x10;
    r.h = 0x4E;
    SetDrawMove(q, &r, 0x2F0, 0xB2);
    g_UiPrimitiveCursor_Move51DCPtr = q + 1;
    ADDPRIM(&g_RenderOrderingTables_u32Ptr[0x7FF], q);
    r.x = 0x370;
    r.y = 0x180;
    r.w = 0x10;
    r.h = 0x4C;
    SetDrawMove(q + 1, &r, 0x230, 0x1B4);
    g_UiPrimitiveCursor_Move51DCPtr = q + 2;
    ADDPRIM(&g_RenderOrderingTables_u32Ptr[0x7FF], q + 1);
}

extern s16 g_TombaY;
/* GT3 batch with every vertex colour faded towards the far colour by dp. */
u32 *f_DrawDepthCuedGt3Batch(u32 *f, u32 *ot, s32 n, s32 dp)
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
    /* One triangle = 9 words. */
    while (n-- != 0) {
        T2_ldv3t(f);
        p->rgb0 = f[0];
        T2_rtpt();
        p->uv0 = f[2];
        p->uv1 = f[3];
        c = f[1];
        T2_stflg((s32 *)0x1F800000);
        /* behind the camera or facing away: skip */
        if (*(s32 *)0x1F800000 >= 0) {
            T2_nclip();
            p->rgb1 = c & 0xF0F0F0;
            T2_stopz((s32 *)0x1F800000);
            if (*(s32 *)0x1F800000 > 0) {
                T2_stsxy3_gt3(p);
                /* off the screen: skip */
                if ((p->x0 < 320 || p->x1 < 320 || p->x2 < 320) && (p->y0 < 240 || p->y1 < 240 || p->y2 < 240)) {
                    __asm__ volatile("nop");
                    p->rgb2 = (c << 4) & 0xF0F0F0;
                    T2_stsz1(&D_1F800084);
                    T2_stsz2(&D_1F800088);
                    T2_stsz3(&D_1F80008C);
                    mode = (c >> 24) & 3;
                    /* depth by the furthest corner, the nearest, or the average */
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
                    /* on the ordering table */
                    if ((u32)(*otz - 4) >= 0x7FC) {
                        *otz = -1;
                    }
                    if (*otz >= 0) {
                        p->uv2 = ((u16 *)f)[0x11];
                        /* how far each corner fades: the same for all (dp), or by its distance to Tomba */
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
                        /* link it */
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

extern s32 D_1F800090_s32;
/* GT4 batch with every vertex colour faded towards the far colour by dp. */
u32 *f_DrawDepthCuedGt4Batch(u32 *f, u32 *ot, s32 n, s32 dp)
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
    /* One quad = 11 words: two colours, four texture words, vertices. */
    while (n-- != 0) {
        T2_ldv3p(f);
        w = f[0];
        p->rgb0 = w & 0xFFF0F0F0;
        T2_rtpt();
        p->rgb1 = (w << 4) & 0xF0F0F0;
        c = f[1];
        T2_stflg((s32 *)0x1F800000);
        /* behind the camera or facing away: skip */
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
                    /* off the screen: skip */
                    if ((p->x0 < 320 || p->x1 < 320 || p->x2 < 320 || p->x3 < 320) &&
                        (p->y0 < 240 || p->y1 < 240 || p->y2 < 240 || p->y3 < 240)) {
                        mode = c >> 24;
                        T2_stsz0(&D_1F800084);
                        /* bits 0-1 of the top byte of the second colour: depth by the furthest corner, the
                         * nearest, or the average */
                        T2_stsz1(&D_1F800088);
                        T2_stsz2(&D_1F80008C);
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
                            b = D_1F800090_s32;
                            if (D_1F80008C < b) {
                                b = D_1F80008C;
                            }
                            if (a < b) {
                                b = a;
                            }
                            *otz = b >> 2;
                            break;
                        default: /* further away: coarser steps */
                            T2_avsz4();
                            T2_stotz(otz);
                            break;
                        }
                        b = *otz >> 10;
                        *otz = (*otz >> b) + (b << 9);
                        if ((u32)(*otz - 4) >= 0x7FC) {
                            *otz = -1;
                        }
                        /* on the ordering table */
                        if (*otz >= 0) {
                            v = f[4];
                            p->uv2 = v;
                            p->uv3 = (u32)v >> 16;
                            /* how far each corner fades: the same for all (dp), or by its distance to Tomba */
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
                            /* link it */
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
/* Turns the palettes in a VRAM rectangle grey, 16 colours at a time. */
void f_ConvertVramRectToGrayscale(RECT16 *a) {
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
u32 *f_DrawOverlayGt4Batch();
#define gte_ldfcdir(r0, r1, r2) __asm__ volatile("ctc2	%0, $21;" "ctc2	%1, $22;" "ctc2	%2, $23" : : "r"(r0), "r"(r1), "r"(r2))
/* Draws the mesh cells of this area that the camera sees. */
void f_DrawAreaEnvironment(u8 *a)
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
    gte_SetRotMatrix(&g_ViewMatrix);
    gte_SetTransMatrix(&g_ViewMatrix);
    g = (u8 *)&g_GameState;
    if (g[3]) {
        i = (u16 *)(a + 0x10);
        end = (u16 *)(a + 0x10 + a[6] * 2);
        tbl = *(u32 **)(a + 0xC);
        ot = g_RenderOrderingTables_u32Ptr;
        gte_ldfcdir(0, 0, 0);
        for (; i < end; i++) {
            m = tbl + *i;
            w = *m;
            f_DrawDepthCuedGt4Batch(f_DrawDepthCuedGt3Batch(m + 1, ot, w & 0xFFFF, 0), ot, w >> 16, 0);
        }
    } else {
        gte_ldfcdir(0x800, 0x800, 0x800);
        i = (u16 *)(a + 0x10);
        if ((*(u16 *)(g + 0x5E6) & 0x20) || g_Tomba_zone >= 12) {
            end = (u16 *)(a + 0x10 + a[6] * 2);
            tbl = *(u32 **)(a + 0xC);
            ot_f = g_RenderOrderingTables_u32Ptr;
            for (; i < end; i++) {
                m_f = tbl + *i;
                w_f = *m_f;
                m_f = f_DrawOverlayGt3Batch(m_f + 1, ot_f, w_f & 0xFF);
                w_f >>= 16;
                f_DrawOverlayGt4Batch(m_f, ot_f, w_f & 0xFF);
            }
        } else {
            end = (u16 *)(a + 0x10 + a[6] * 2);
            tbl = *(u32 **)(a + 0xC);
            ot_g = g_RenderOrderingTables_u32Ptr;
            for (; i < end; i++) {
                m_g = tbl + *i;
                w_g = *m_g;
                m_g = f_DrawDepthCuedOverlayGt3Batch(m_g + 1, ot_g, w_g & 0xFF);
                w_g >>= 16;
                f_DrawDepthCuedOverlayGt4Batch(m_g, ot_g, w_g & 0xFF);
            }
            f_CopySkyStripsInVram();
        }
    }
}

extern s16 *D_1F80028C;
u32 *f_DrawModelGt3Batch();
u32 *f_DrawModelGt4Batch();
u32 *f_DrawDepthCuedOverlayGt3Batch();
u32 *f_DrawDepthCuedOverlayGt4Batch();
/* Draws a model with the drawing routines of this area. */
void f_DrawAreaModelBatches(u32 *a0, void *a1)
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
        f_DrawDepthCuedGt4Batch(f_DrawDepthCuedGt3Batch(a0, a1, w & 0xFFFF, s0), a1, w >> 16, s0);
    } else if (g_Tomba_zone >= 12 || g_InsideWeaponlessInterior != 0) {
        w = *s1;
        f_DrawModelGt4Batch(f_DrawModelGt3Batch(a0, a1, w & 0xFFFF), a1, w >> 16);
    } else {
        gte_ldfcdir(0x800, 0x800, 0x800);
        w = *s1;
        f_DrawDepthCuedOverlayGt4Batch(f_DrawDepthCuedOverlayGt3Batch(a0, a1, w & 0xFFFF), a1, w >> 16);
    }
}

/* Turns the area's palettes grey while time is stopped. */
void f_GrayOutAreaPalettesWhileTimeStopped(void)
{
    u32 i;

    if (g_TimeStopped) {
        for (i = 0; i < 7; i++) {
            f_ConvertVramRectToGrayscale(&D_8013F530[i]);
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
extern T2CamD0 g_Camera_T2CamD0;
extern s32 D_800A3F90;
extern s32 D_800A3F94;
extern u16 *g_FileTableEntry19;
extern u16 *g_FileTableEntry8;
void f_CollectMeshCellsInTriangle(u8 *a, s32 *p0, s32 *p1, s32 *p2);
/* Builds the camera's view triangle on the ground and lists the mesh cells inside it. */
void f_CollectVisibleMeshCells(u8 *a)
{
    T2Pt32 v0, v1, v2;
    T2CamD0 *c;
    u16 *tb;
    u16 x;
    s32 ang, r, dx, dz;
    u16 t;

    if ((u8)(g_AreaSection - 1) < 3) {
        *(u16 **)(a + 0xC) = g_FileTableEntry19;
    } else {
        *(u16 **)(a + 0xC) = g_FileTableEntry8;
    }
    c = &g_Camera_T2CamD0;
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
    f_CollectMeshCellsInTriangle(a, &v0, &v1, &v2);
}

typedef struct { u8 pad[0x10]; u16 cells[1]; } GridCellList;
static inline void tri_span_80136788(u8 *a, s32 y, s32 l, s32 r) {
    s32 x;
    s16 *p;
    s32 off;

    if (y >= 0 && y < S16_AT(a, 0xA)) {
        if (r >= S16_AT(a, 8)) r = S16_AT(a, 8) - 1;
        x = l;
        if (x < 0) x = 0;
        p = *(s16 **)(a + 0xC);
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
/* Lists the mesh cells inside a triangle, row by row (used for the area the camera sees). */
void f_CollectMeshCellsInTriangle(u8 *a, s32 *p0, s32 *p1, s32 *p2) {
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

/* Reads the size of the area's mesh grid from its header. */
void f_InitializeMeshCellGrid(u8 *a)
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
extern s16 D_1F8000F0;
extern s16 g_CameraYaw_s16;
/* Reads the backdrop layer header, then scrolls the layer with the camera. */
void f_UpdateTilemapLayerScroll(u8 *a)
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
extern void f_ResetTombaControlState();
extern void SetTexWindow();
extern void f_PlaySoundEffect();
extern s32 f_OpenInteriorEntranceDoor();
extern void f_ApplyInteriorEntranceDoorMirroredYaw();
extern s32 f_CloseInteriorEntranceDoor();
extern s32 f_TestAndQueueActorForRender(u8 *);
extern void f_QueueClass2Or9ActorForRender(Actor *);
extern s32 f_StepActorYawTowardAngle(Actor *, s32, s32);
extern T2Sprt16b *g_UiPrimitiveCursor_T2Sprt16bPtr;
/* Draws the scrolling backdrop: a screen of 16x16 tiles from a map that wraps round. */
void f_DrawWrappedTilemapLayer(u8 *a)
{
    s32 w2 = a[0x10] * 2;
    s32 size = w2 * a[0x11];
    u16 sx = U16_AT(a, 0x28);
    u16 sy = U16_AT(a, 0x2A);
    s16 x0, y0;
    s16 row, col, x, y, c;
    T2Sprt16b *p, *start;
    s16 t;
    s16 yy;

    if ((u32)(g_AreaSection - 1) < 3) {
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
    p[-1].tag = g_RenderOrderingTables_u32Ptr[0x7FF] | 0x03000000;
    SetDrawMode(p, 0, 0, U16_AT(a, 4), 0);
    p->tag = (u32)start | 0x02000000;
    *(T2Sprt16b **)&g_RenderOrderingTables_u32Ptr[0x7FF] = p;
    { u32 *q = (u32 *)p + 3; g_UiPrimitiveCursor_T2Sprt16bPtr = (T2Sprt16b *)q; }
}

extern u8 D_8013FC14[];
void f_UpdateAreaEffect00(Actor *actor)
{
    s16 sv[4];
    u8 *q = (u8 *)&actor->unk50;
    s16 n;
    s32 sh;
    s32 k;

    switch (actor->state) {
    case 0:
        PTR_AT(actor, 0x40) = (u8 *)&actor->rotX;
        AS_PTR(actor->resource) = (u8 *)&actor->rotX;
        PTR_AT(actor, 0x50) = D_8013FC14;
        S32_AT(q, 4) = 0x10101010;
        actor->xFrac = 0x3AB8;
        actor->x = -0x1AC2;
        actor->yFrac = 0x13E4;
        actor->y = -0xA;
        actor->state = 1;
        actor->subState = 0;
        actor->onGround = 0;
        S32_AT(actor, 0x48) = 0;
        actor->velZ = 0;
        S16_AT(q, 8) = 0;
        if (g_EventFatigueCuringSpa == 0xFF) {
            actor->x = -0x1B6A;
        }
    case 1:
        if (g_EventFatigueCuringSpa != 0xFF && (D_800BF9BF & 0x7F) < 2) {
            break;
        }
        f_TestEffectVisibility(actor);
        if (g_TimeStopped != 0) {
            break;
        }
        if (actor->active == 0) {
            break;
        }
        U16_AT(q, 8) -= rand() >> 8;
        actor->x += (-0x1B6A - actor->x) >> 3;
        actor->velX = rsin(S16_AT(q, 0xA)) >> 8;
        U16_AT(q, 0xA) += rand() >> 9;
        actor->velZ = rsin(S16_AT(q, 0xC)) >> 8;
        U16_AT(q, 0xC) += rand() >> 8;
        if (actor->subState == 0) {
            actor->subState = 1;
            n = 0xE;
            sh = 5;
        } else {
            n = 1;
            sh = 6;
        }
        if (S16_AT(q, 8) < 0) {
            if (n-- > 0) {
                k = sh;
                do {
                    sv[0] = actor->xFrac + ((rand() - 0x4000) >> k);
                    sv[1] = actor->x;
                    sv[2] = actor->yFrac + ((rand() - 0x4000) >> k);
                    f_SpawnTransientEffectAtShortPosition(0xD, sv, -5);
                } while (n-- > 0);
            }
            U16_AT(q, 8) += 0x100;
        }
        break;
    case 2:
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

extern u8 D_8013FD34[];
extern s16 D_8014001C[][8];
void f_UpdateAreaEffect01(Actor *actor) {
    s16 *t;
    s32 s;
    s32 r;
    s32 q;
    u8 c;
    Actor *b;

    switch (actor->state) {
    case 0:
        actor->subtype = rand() & 3;
        AS_PTR(actor->resource) = D_8013FD34;
        t = D_8014001C[actor->subtype];
        actor->velX = t[3];
        actor->velY = 0x177;
        actor->velZ = 0;
        actor->unk4E = 0;
        actor->speed = 0;
        S32_AT(actor, 0x54) = 0;
        S32_AT(actor, 0x5C) = 0;
        actor->xFrac = t[4];
        actor->x = t[5];
        actor->yFrac = t[6];
        actor->state = 1;
        actor->subState = 0x10;
    case 1:
        t = D_8014001C[actor->subtype];
        c = actor->subState;
        actor->subState += 0xFF;
        if (c == 0 || D_800BF9C6 >= 0x12) {
            actor->state = 2;
            break;
        }
        actor->xFrac += (t[0] - t[4]) >> 4;
        actor->x += (t[1] - t[5]) >> 4;
        actor->yFrac += (t[2] - t[6]) >> 4;
        if ((u32)++S32_AT(actor, 0x54) >= 0x12) {
            S32_AT(actor, 0x54) = 0;
        }
        actor->onGround = D_8014005C[S32_AT(actor, 0x54)];
        s = (rcos(S32_AT(actor, 0x58)) >> 10) + 0x10;
        r = rand();
        b = actor;
        q = (s << 16) | 0x1000;
        S32_AT(b, 0x50) = (s | q) + 0xFFFEFEFF;
        S32_AT(b, 0x58) += 0x100;
        S32_AT(b, 0x58) += r >> 7;
        f_TestEffectVisibility(b);
        break;
    case 2:
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

extern u8 D_8013FDC4[];
/* moves the sprite by its decaying speed and draws it, inlined */
static inline void f_UpdateAreaEffect03_step(Actor *actor)
{
    actor->unk4E += 0x100;
    actor->yFrac += S32_AT(actor, 0x60);
    actor->x += S32_AT(actor, 0x64);
    S32_AT(actor, 0x60) -= S32_AT(actor, 0x60) >> 3;
    S32_AT(actor, 0x64) -= S32_AT(actor, 0x64) >> 3;
    S32_AT(actor, 0x5C) += 0x100;
    f_TestEffectVisibility(actor);
}
void f_UpdateAreaEffect03(Actor *actor) {
    s32 s;
    u8 c;

    switch (actor->state) {
    case 0:
        AS_PTR(actor->resource) = D_8013FDC4;
        actor->velX = 0;
        actor->velY = 0x400;
        actor->unk4E = rand();
        actor->speed = 0;
        S32_AT(actor, 0x50) = 0x101010;
        S32_AT(actor, 0x54) = 0;
        actor->onGround = 0;
        actor->y = -0x3C;
        s = (rand() & 0x3FF) + 0xA00;
        S32_AT(actor, 0x5C) = 0;
        S32_AT(actor, 0x60) = rcos(s) >> 6;
        S32_AT(actor, 0x64) = rsin(s) >> 6;
        actor->velZ = 0x400 - s;
        actor->state = 1;
        actor->subState = 0x10;
    case 1:
        c = actor->subState;
        actor->subState += 0xFF;
        if (c == 0 || D_800BF9C6 >= 0x12) {
            actor->state = 2;
            break;
        }
        f_UpdateAreaEffect03_step(actor);
        break;
    case 2:
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

typedef struct { s32 b[3]; } Tab_788c;
typedef struct { s16 x, y, z, pad; } SVec_788c;
extern Tab_788c D_8010A110;
#define LDV0(r0) __asm__ volatile("lwc2	$0, 0( %0 );" "lwc2	$1, 4( %0 )" : : "r"(r0))
void f_DrawToradakoShot(u8 *a)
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
        f_SetEffectProjectionTransform(6);
        gte_ldfcdir(0, 0, 0);
        i = 0;
        D_1F800090_s32 = 0;
        for (; i < 3; i++) {
            LDV0(&v);
            if (f_ProjectEffectPointToScreenAndDepth(-0x32) == 0) {
                w = (*p84 * t.b[i]) >> 8;
                *p84 = w;
                *p88 = w;
                q[1] = f_DrawProjectedSpriteDefinitionStream(m, q[2]);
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
static inline void f_UpdateAreaEffect04_draw(Actor *actor, s32 v)
{
    s32 w = v << 16;
    v |= 0x1000;
    S32_AT(actor, 0x50) = w | v;
    f_TestEffectVisibility(actor);
}
void f_UpdateAreaEffect04(Actor *actor) {
    s16 *p = (s16 *)((u8 *)&actor->unk50);
    s32 r;
    s16 ang;
    s16 v;
    u8 c;

    switch (actor->state) {
    case 0:
        AS_PTR(actor->resource) = D_8013FA1C;
        S32_AT(actor, 0x48) = 0;
        S32_AT(actor, 0x4C) = 0;
        actor->speed = 0;
        S32_AT(actor, 0x54) = 0;
        actor->onGround = 0;
        actor->y = -4;
        r = rand();
        ang = r;
        r = (rand() & 3) + 1;
        p[5] = (rcos(ang) * r) >> 12;
        p[6] = (rsin(ang) * r) >> 12;
        actor->state = 1;
        actor->subState = 0x40;
    case 1:
        c = actor->subState;
        actor->subState += 0xFF;
        if (c == 0) {
            actor->state = 2;
            break;
        }
        actor->xFrac += p[5];
        actor->yFrac += p[6];
        S32_AT(actor, 0x54) += 0x40;
        f_UpdateAreaEffect04_draw(actor, (s16)((rsin((u32)S32_AT(actor, 0x54) >> 2) >> 8) + 1));
        break;
    case 2:
    case 3:
        f_DestroyActor(actor);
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
extern u8 *g_UiPrimitiveCursor_u8Ptr;
void f_DrawLightBeamSegment(QSV *p0, QSV *p1, s32 unused, u32 col) {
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
    p = g_UiPrimitiveCursor_u8Ptr;
    fp = &D_1F800080_s32;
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
    if (D_1F800080_s32 < 0) return;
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
    if (D_1F800080_s32 < 0) return;
    Q_stsxy(p + 0x2C);
    p[7] = 0x3E;
    Q_avsz4();
    Q_stotz(zp);
    e = D_1F800080_s32 >> 10;
    D_1F800080_s32 = (D_1F800080_s32 >> e) + (e << 9);
    if ((u32)(D_1F800080_s32 - 4) >= 0x7FC) {
        D_1F800080_s32 = -1;
    }
    if (D_1F800080_s32 < 0) return;
    o = g_RenderOrderingTables_u32Ptr + D_1F800080_s32;
    *(u32 *)p = *o | 0x0C000000;
    *o = (u32)p;
    p += 0x34;
    g_UiPrimitiveCursor_u8Ptr = p;
}

typedef struct { s16 x, y, z, w; } V226;
extern V226 D_80140070[][16];
void f_UpdateAreaEffect08(Actor *actor) {
    V226 *p = (V226 *)((u8 *)&actor->unk50);
    V226 *e;
    V226 *q;
    V226 *t;
    s32 i;
    s32 n;
    u8 c;

    switch (actor->state) {
    case 0:
        actor->subtype = rand() & 3;
        for (i = 0; i < 7; i++) {
            p[i].z = 0;
            p[i].y = 0;
            p[i].x = 0;
        }
        actor->state = 1;
        actor->subState = rand() & 1;
        actor->subStep = 0;
    case 1:
        n = actor->subStep;
        e = &p[n];
        n++;
        if (n >= 7) {
            n = 0;
        }
        actor->subStep = n;
        actor->subState += 2;
        c = actor->subState;
        if (c >= 0x17) {
            actor->state = 2;
            break;
        }
        if (c >= 0x10) {
            e->x = 0;
            e->y = 0;
            e->z = 0;
        } else {
            t = &D_80140070[actor->subtype][actor->subState];
            e->x = t->x;
            e->y = t->y + (rand() & 0xFF) - 0xB2;
            e->z = t->z;
            e->w = 0x80;
            q = &p[n]; q->x = 0;
        }
        actor->active = 1;
        break;
    case 2:
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

typedef struct { s16 v[16]; } T187;
extern T187 D_8010A18C;
void f_UpdateAreaEffect09(u8 *a) {
    T187 t = D_8010A18C;
    s16 *p;
    switch (a[4]) {
    case 0:
        a[3] = rand() & 3;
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
        f_TestEffectVisibility(a);
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void f_UpdateAreaEffect10(Actor *actor)
{
    s16 r;

    switch (actor->state) {
    case 0:
        actor->state = 1;
        actor->subStep = 0;
        POS_Z(actor) = AS_S32(actor->sequence);
        actor->step = (rand() >> 11) + 8;
    case 1:
        actor->x -= 3;
        AS_S16(actor->xFrac) += (rand() & 7) - 3;
        AS_S16(actor->yFrac) += (rand() & 7) - 3;
        actor->subStep += rand() >> 9;
        r = f_TestEffectVisibility(actor);
        if ((s8)actor->subStep < 0) {
            actor->subStep += 0x80;
            break;
        }
        if ((POS_Z(actor) = AS_S32(actor->sequence)) == 0) {
            actor->state = 2;
            break;
        }
        if (r == 0) {
            f_ResolveEffectEightByteStreamPayload(actor);
        }
        break;
    case 2:
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

extern u8 D_8013FE54[];
extern s16 D_80140278[][4];
void f_UpdateAreaEffect11(u8 *a) {
    u8 *p = a + 0x50;
    s16 *t;
    switch (a[4]) {
    case 0:
        a[3] = rand() & 3;
        *(u8 **)(a + 0x3C) = D_8013FE54;
        S16_AT(a, 0x48) = 0;
        S16_AT(a, 0x4A) = 0;
        S16_AT(a, 0x4C) = 0;
        S16_AT(a, 0x4E) = 0;
        S16_AT(a, 0x44) = 0;
        S32_AT(a, 0x50) = 0x101010;
        S32_AT(p, 0xC) = 0;
        t = D_80140278[a[3]];
        S16_AT(a, 0x2C) = t[0];
        S16_AT(a, 0x2E) = t[1];
        S16_AT(a, 0x30) = t[2];
        a[4] = 1;
        a[5] = 0xFF;
    case 1:
        if (++a[5] >= 0x10) {
            a[4] = 2;
        }
        S16_AT(p, 0x10) = (rand() & 0x3F) - 0x20;
        S16_AT(p, 0x12) = (rand() & 0x3F) - 0x20;
        S16_AT(p, 0x14) = (rand() & 0x3F) - 0x20;
        S16_AT(p, 0x16) = (rand() & 0x3F) - 0x20;
        a[0x29] += 0x28;
        if (a[0x29] > 0x78) {
            a[0x29] = 0;
        }
        f_TestEffectVisibility(a);
        break;
    case 2:
        if (++a[5] >= 0x18) {
            a[4] = 3;
            break;
        }
        S32_AT(p, 0xC) += 0x200;
        f_TestEffectVisibility(a);
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

typedef struct { u8 b[4]; } C4;
#define gte_ldfc3(r0, r1, r2) __asm__ volatile("ctc2	%0, $21;" "ctc2	%1, $22;" "ctc2	%2, $23" : : "r"(r0), "r"(r1), "r"(r2))
extern C4 D_8010A1AC_C4;
void f_DrawAreaEffect11(u8 *a)
{
    C4 c = D_8010A1AC_C4;
    u8 *p = a + 0x50;
    volatile u8 *d;
    u8 *sc = (u8 *)0x1F800000;
    register u8 *a0 __asm__("$4");
    register u8 *a2 __asm__("$6");
    s32 v, w, x, y, t;

    v = S16_AT(p, 0x10);
    w = S16_AT(p, 0x12);
    x = S16_AT(p, 0x14);
    y = S16_AT(p, 0x16);
    gte_ldfc3(0, 0, 0);
    a0 = a + 0x2C;
    a2 = a + 0x48;
    d = D_8013FE54;
    t = S32_AT(p, 0xC);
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
    S32_AT(sc, 0x90) = t;
    d[0x87] = v;
    d[0x7F] = w;
    d[0xA3] = x;
    __asm__ volatile("");
    ((u8 *)d)[0x9F] = y;
    f_SetEffectRenderTransform(a0, p, a2);
    f_DrawPackedGouraudQuadStream((u8 *)d, 0, -0x14, a[0x29]);
}

typedef struct { s16 x, y, z, w; } Q8;
typedef struct { u16 *t[8]; } Tbl;
#define A ((Q8 *)(a + 0x50))
#define B ((Q8 *)(a + 0x68))
extern Tbl D_8010A1B0;
void f_UpdateAreaEffect12(Actor *actor) {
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

    p = (Q8 *)((u8 *)&actor->unk50);
    tbl = D_8010A1B0;
    switch (actor->state) {
    case 0:
        q = tbl.t[rand() & 7];
        x = actor->xFrac;
        y = actor->x;
        z = actor->yFrac;
        actor->speed = q[0];
        U16_AT(actor, 0x46) = q[1];
        *(u16 **)((u8 *)&actor->zFrac) = q + 2;
        for (i = 0; i < 3; i++) {
            dx = (rand() & 0xF) + 7;
            dy = (rand() & 0x1F) - 0xF;
            dz = (rand() & 0x1F) - 0xF;
            p->x = x + dx;
            p[0].y = y + dy;
            p[0].z = z + dz;
            p[0].w = (rand() >> 7) + 0x80;
            p[3].x = dx;
            p[3].y = dy;
            p[3].z = dz;
            p++;
        }
        p = (Q8 *)((u8 *)&actor->unk50);
        actor->state = 1;
        actor->unk4E = 0;
        actor->subStep = 0x1E;
    case 1:
        t = actor->subStep;
        actor->subStep = t + 0xFF;
        if (t == 0) {
            actor->state = 2;
            break;
        }
        actor->active = 1;
        for (i = 0; i < 3; i++) {
            p[0].x += p[3].x;
            yy = p[0].y;
            vy = p[3].y;
            vz = p[3].z;
            p[0].y = yy + vy;
            p[3].y = vy - 1;
            p[0].z += vz;
            p[3].w += 0xCC + (rand() >> 7);
            p++;
        }
        break;
    case 2:
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

typedef struct { s16 x, y, z, pad; s16 u, v, w, pad2; } Ent16;
extern Ent16 D_80140298[];
void f_UpdateAreaEffect13(u8 *a)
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
            e = f_SpawnTransientEffect(0x610, -0x1E);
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
        f_DestroyActor();
        break;
    }
}

static inline void f_UpdateAreaEffect16_spawn(Actor *actor, s32 id) {
    u8 *o = f_SpawnTransientEffect(id, -0x1E);
    if (o != 0) {
        S16_AT(o, 0x32) = -0x12C;
        S16_AT(o, 0x2C) = actor->xFrac;
        S16_AT(o, 0x2E) = actor->x;
        S16_AT(o, 0x30) = actor->yFrac;
        S16_AT(o, 0x48) = actor->velX;
        S16_AT(o, 0x4A) = actor->velY;
        S16_AT(o, 0x4C) = actor->velZ;
        o[0x28] |= 0x80;
    }
}
void f_UpdateAreaEffect16(u8 *a) {
    s32 i;
    s32 c;
    u8 v;
    switch (a[4]) {
    case 0:
        a[4] = 1;
        a[5] = 0;
        S32_AT(a, 0x54) = 0;
    case 1:
        a[1] = 1;
        c = U16_AT(a, 0x50) & 0xFF00;
        c += (0x7800 - (s16)c) >> 1;
        c &= 0xFF00;
        S32_AT(a, 0x50) = c | 0x100010;
        v = ++a[5];
        if (v == 3 || (v & 0xF) == 7) {
            f_UpdateAreaEffect16_spawn(a, 0x60E);
            for (i = 0; i < 8; i++) {
                f_UpdateAreaEffect16_spawn(a, 0x611);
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
            S32_AT(a, 0x54) += 0x2AA;
        }
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

extern u8 g_ScratchMatrix0[];
extern u8 D_8013FAF4[];
void f_DrawAreaEffect14(u8 *a)
{
    u8 *p;
    u32 k;
    s32 i;
    u8 *m;

    if (a[5] == 0) {
        RotMatrix_gte(a + 0x48, g_ScratchMatrix0);
        a[5] = 1;
        return;
    }
    gte_ldfcdir(0, 0, 0);
    D_1F800090_s32 = *(s32 *)(a + 0x5C);
    f_SetEffectRenderTransformZYX(a + 0x2C, a + 0x50, a + 0x48);
    f_DrawPackedGouraudQuadStream(D_8013FAF4, 0, 0, 0);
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
        f_SetEffectRenderTransformZYXSpinY(a + 0x2C, a + 0x50, a + 0x48);
        f_DrawPackedGouraudQuadStream(m, 0, 0, 0);
        *(s16 *)(a + 0x4E) += 0x400;
    }
}

extern u8 *g_FileTableEntry12;
void f_UpdateAreaEffect17(u8 *a) {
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
        t = g_FileTableEntry12;
        u = t + 4;
        S32_AT(a, 0x3C) = (s32)(t + S32_AT(u, 0x14C));
        S32_AT(a, 0x34) = (s32)(t + S32_AT(u, 0x150));
        for (i = 0; i < 3; i++, q += 8) {
            q[0] = S16_AT(a, 0x2C);
            q[1] = S16_AT(a, 0x2E);
            q[2] = S16_AT(a, 0x30);
            q[4] = (S16_AT(a, 0x2C) - 0x2C02) >> 4;
            q[6] = (S16_AT(a, 0x2E) + 0x3140) >> 4;
            q[5] = (S16_AT(a, 0x30) - 0x4C6B) >> 4;
            q[4] += (rand() - 0x4000) >> 8;
            q[6] += (rand() - 0x4000) >> 8;
            q[5] += (rand() - 0x4000) >> 8;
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
        S16_AT(a, 0x48) += rand() >> 8;
        {
        s32 r = rand();
        a[1] = 1;
        S16_AT(a, 0x4A) += r >> 8;
        }
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

typedef struct { u8 b[36]; } C36;
typedef struct { u8 ang, pad, sh1, sh2; s16 a, b; } E;
extern C36 D_8010A2A8;
extern C4 D_8010A2CC;
extern s16 D_1F8000D2;
extern u8 D_8013FA40[];
void f_DrawAreaEffect19(u8 *a)
{
    E *e = (E *)(a + 0x2C);
    C36 col = D_8010A2A8;
    s32 *p90 = &D_1F800090_s32;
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
        x = rcos(ang) >> e->sh1;
        y = rsin(ang) >> e->sh2;
        ea = e->a;
        eb = e->b;
        v.x = base;
        y = __builtin_abs(y) >> 4;
        x += ea;
        y += eb;
        v.y = y;
        v.z = x;
        r.x = (rcos(ang) >> 3) + 0x400;
        r.y = 0;
        r.z = 0;
        r.p = ang;
        {
            u8 *c = col.b + i * 3;
            gte_ldfc3(c[0] << 4, c[1] << 4, c[2] << 4);
        }
        *p90 = 0xC00;
        f_SetEffectRenderTransformSpinY(&v, &c4, &r);
        f_DrawPackedGouraudQuadStream(D_8013FA40, 0, 0, 0);
    }
}

typedef struct { u8 b0, b1, b2, b3; s16 x, y; } P90B8;
extern s16 g_Camera_s16Array_16[];
void f_UpdateAreaEffect19(Actor *actor)
{
    P90B8 *v;
    s32 i;
    s32 x0;
    s32 y0;

    v = (P90B8 *)(POS(actor));
    switch (actor->state) {
    case 0:
        {
            s16 *c;

            actor->subStep = 0xFF;
            c = g_Camera_s16Array_16;
            x0 = c[5] + ((c[0x1C] * 75) >> 8);
            y0 = c[3];
        }
        for (i = 0; i < 0xB; i++, v++) {
            v->b0 = rand();
            v->b1 = (rand() & 7) + 6;
            v->b2 = (rand() & 3) + 6;
            v->b3 = 3;
            v->x = x0 + (rand() & 0x3FF) - 0x200;
            v->y = y0 - 0x1F4;
        }
        v = (P90B8 *)(POS(actor));
        actor->state = 1;
    case 1:
        actor->subStep--;
        if (actor->subStep == 0) {
            actor->state = 2;
            break;
        }
        for (i = 0; i < 0xB; i++, v++) {
            v->b0 += v->b1;
            v->y += v->b1;
        }
        actor->active = 1;
        break;
    case 2:
    case 3:
        f_DestroyActor(actor);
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
void f_UpdateAreaEffect20(Actor *actor)
{
    W9260 *w = (W9260 *)((u8 *)&actor->unk50);
    s16 *p;
    s32 i;

    switch (actor->state) {
    case 0:
        S32_AT(actor, 0x48) = 0;
        S32_AT(actor, 0x4C) = 0;
        S32_AT(actor, 0x4) = 1;
    case 1:
    case 2:
        if (actor->state == 2) {
            switch (actor->subState) {
            case 0:
                actor->subState++;
            case 1:
                w->h2 += (0x800 - w->h2) >> 3;
                w->b1 += (0x10 - w->b1) >> 3;
                break;
            }
        } else {
            switch (actor->subState) {
            case 0:
                w->b0 = 0;
                for (i = 0, p = (s16 *)w; i < 12; i++, p++) {
                    p[6] = ~(rand() & 0x3FF);
                }
                actor->subState++;
            case 1:
                if (w->b1 >= 0x31) {
                    actor->subState++;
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
                    if (actor->state == 1) {
                        p[6] = ~(rand() & 0x1F);
                    } else {
                        p[6] = 0;
                    }
                }
            }
        }
        actor->velY += 0xD;
        w->h8 -= 0x3A;
        actor->active = 1;
        break;
    case 3:
        f_DestroyActor(actor);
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
/* Draw a column of light: two cones, a spiral ribbon round it, and up to 12 trails that rise. */
void f_DrawAreaEffect20(u8 *a)
{
    u8 *s = a + 0x50;
    s32 *p90 = &D_1F800090_s32;
    s32 *p84 = &D_1F800084;
    s32 *p88 = &D_1F800088;
    C4 col = D_8010A1AC_C4;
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
        *p90 = S16_AT(s, 6);
        /* the upper cone, four quarters */
        for (; i < 4; i++) {
            do {
                f_SetEffectRenderTransform(a + 0x2C, &col, a + 0x48);
            f_DrawPackedGouraudQuadStream(D_8013FF74, 0, S16_AT(a, 0x32), 0);
            } while (0);
            U16_AT(a, 0x4A) += 0x400;
        }
    }
    r = rand();
    i = 0;
    u = S16_AT(s, 2) + (r & 0x1FF);
    col.b[0] = col.b[2] = 0x10;
    *p90 = u;
    col.b[1] = s[1];
    /* the lower one */
    for (; i < 4; i++) {
        do {
            f_SetEffectRenderTransform(a + 0x2C, &col, a + 0x48);
        f_DrawPackedGouraudQuadStream(D_8013FF08, 0, S16_AT(a, 0x32), 0);
        } while (0);
        U16_AT(a, 0x4A) += 0x400;
    }
    ang = S16_AT(s, 8);
    /* the ribbon */
    for (i = 0; i < 0x24; i++, ang += 0x155) {
        pts[i].vx = U16_AT(a, 0x2C) + ((rcos(ang) * 200) >> 12);
        pts[i].vz = U16_AT(a, 0x30) + ((rsin(ang) * 200) >> 12);
        pts[i].vy = U16_AT(a, 0x2E) - i * (((s8)s[1] * 5) >> 4);
        if (i < 2) {
            cols[i] = 0;
        } else {
            u = ((0x24 - i) * 148) / 36;
            u = (u32)(u * (0x1000 - *p90)) >> 12;
            cols[i] = (u << 16) | (u << 8) | u;
        }
        flags[i] = 5;
    }
    f_DrawTaperedRibbon(pts, 0x24, cols, flags);
    f_SetEffectProjectionTransform(6);
    ang = S16_AT(a, 0x4A);
    /* the trails that are on (height below 0) */
    for (i = 0; i < 12; i++) {
        X4 x = D_8010A2D0;
        C4 c = D_8010A2E0;

        { s16 *hp = (s16 *)(s + 0xC); h = hp[i]; }
        if (h < 0) {
            pts[0].vx = U16_AT(a, 0x2C) + ((rcos(ang) * 200) >> 12);
            pts[0].vz = U16_AT(a, 0x30) + ((rsin(ang) * 200) >> 12);
            y = U16_AT(a, 0x2E);
            pts[1].vx = pts[0].vx;
            pts[1].vz = pts[0].vz;
            pts[2].vx = pts[0].vx;
            pts[2].vz = pts[0].vz;
            y += h;
            pts[0].vy = y;
            pts[1].vy = y + 0x12C;
            pts[2].vy = y + 0x258;
            LDV0(pts);
            /* a sprite at its head, and the tail */
            if (f_ProjectEffectPointToScreenAndDepth(-0x32) == 0) {
                *p90 = (rand() & 0x1FF) - h * 8;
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
                f_DrawProjectedSpriteDefinitionStream(D_8013FFE0.d, D_8013FFE0.n);
                f_DrawTaperedRibbon(pts, 3, &x, &c);
            }
        }
        ang += 0x155;
    }
}

void f_UpdateAreaEffect21(Actor *actor) {
    s16 *p = (s16 *)((u8 *)&actor->unk50);
    switch (actor->state) {
    case 0:
        p[3] = 0;
        p[7] = 0;
        p[8] = rand();
        actor->state = 1;
    case 1:
        p[3] += 0x44;
        p[8] += 0x199;
        if (p[3] >= 0x800) {
            if (actor->subtype == 0) {
                actor->state = 2;
            }
            p[3] = 0x800;
            actor->xFrac = p[4];
            actor->x = p[5];
            actor->yFrac = p[6];
        } else {
            actor->xFrac = p[0] + (((p[4] - p[0]) * p[3]) >> 11);
            actor->x = p[1] + (((p[5] - p[1]) * p[3]) >> 11);
            actor->yFrac = p[2] + (((p[6] - p[2]) * p[3]) >> 11);
            actor->x += -rsin(p[3]) >> 5;
        }
        if (actor->subtype == 0) {
            p[9] = (rsin(p[8]) >> 6) + 0x100;
        } else {
            p[9] = (rsin(p[8]) >> 5) + 0x200;
        }
        p[7] = (rand() & 0x3FF) - 0x1FF;
        actor->active = 1;
        break;
    case 2:
        p[7] += 0x88;
        if (p[7] >= 0x1000) {
            actor->state = 3;
        } else {
            actor->active = 1;
        }
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

typedef struct { s16 x, y, z, pad; } SVec_9c0c;
extern s32 D_80140010[];
extern s32 D_80140004[];
void f_DrawAreaEffect22(u8 *a)
{
    u8 *a_p = a;
    SVec_9c0c u0;
    SVec_9c0c v;
    SVec_9c0c u1;
    s32 vals[2];
    s32 *ptrs[2];
    s32 *p84 = &D_1F800084;
    s32 *p88 = &D_1F800088;
    s32 *p90 = &D_1F800090_s32;
    s32 seed;
    s32 i;
    s32 yy, r, y, ang, c1, c2, w, d;

    seed = *(s32 *)(a_p + 0x54);
    vals[0] = D_80140010[0];
    vals[1] = D_80140004[0];
    ptrs[0] = &D_80140010[1];
    ptrs[1] = &D_80140004[1];
    f_SetEffectProjectionTransform(6);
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
        v.x = *(u16 *)(a_p + 0x2C) + ((rcos(ang) * r) >> 12);
        v.z = *(u16 *)(a_p + 0x30) + ((rsin(ang) * r) >> 12);
        v.y = *(u16 *)(a_p + 0x2E) + (yy = y + d, yy * d);
        LDV0(&v);
        if (f_ProjectEffectPointToScreenAndDepth(*(s16 *)(a_p + 0x32)) == 0) {
            *p90 = w;
            *p88 = (*p84 * c2) >> 8;
            *p84 = (*p84 * c1) >> 8;
            f_DrawProjectedSpriteDefinitionStream(ptrs[i & 1], vals[i & 1]);
        }
    }
}

/* Spawns transient effect 0x60D and marks it with object flag 0x80 when allocation succeeds. Called by mode 7
 * when KujaraSummitPhamProgress reaches 0x0E. */
void f_SpawnSummitPhamProgressEffect60D(void)
{
    u8 *r = f_SpawnTransientEffect(0x60D, 0);

    if (r) {
        r[0x28] |= 0x80;
    }
}

extern s32 D_1F800090[];
/* Draws the effect's current quads at its place, rotation and scale. */
void f_DrawEffectGouraudQuadStream(u8 *p)
{
    s32 *d = D_1F800090;

    gte_ldfcdir(0, 0, 0);
    *d = *(s32 *)(p + 0x5C);
    f_SetEffectRenderTransformSpinY(p + 0x2C, p + 0x50, p + 0x48);
    f_DrawPackedGouraudQuadStream(*(s32 *)(p + 0x3C), *(u16 *)(p + 0x44), *(s16 *)(p + 0x32), p[0x29]);
}

/* Draws the effect's current quads at its place, rotation and scale. */
void f_DrawEffectGouraudQuadStream2(u8 *p)
{
    s32 *d = D_1F800090;

    gte_ldfcdir(0, 0, 0);
    *d = *(s32 *)(p + 0x54);
    f_SetEffectRenderTransform(p + 0x2C, p + 0x50, p + 0x48);
    f_DrawPackedGouraudQuadStream(*(s32 *)(p + 0x3C), *(u16 *)(p + 0x44), *(s16 *)(p + 0x32), p[0x29]);
}

typedef struct { s32 a, b; } Pair9F44;
typedef struct { Pair9F44 e[14]; } Tbl9F44;
extern Tbl9F44 D_8010A11C;
void f_UpdateAreaEffect06(u8 *a)
{
    Tbl9F44 t = D_8010A11C;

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

void f_DrawFourfoldRotatedEffect(u8 *p) {
    s32 *d = D_1F800090;
    s32 i;

    gte_ldfcdir(0, 0, 0);
    *d = 0;
    for (i = 0; i < 4; i++) {
        f_SetEffectRenderTransformSpinX(p + 0x2C, p + 0x50, p + 0x48);
        f_DrawPackedGouraudQuadStream(S32_AT(p, 0x3C), 0, S16_AT(p, 0x32), 0);
        S16_AT(p, 0x4E) += 0x400;
    }
}

typedef struct { s16 x, y, z, w; } P8_a104;
void f_DrawAreaEffect08(u8 *a)
{
    P8_a104 *b = (P8_a104 *)(a + 0x50);
    s32 i;
    s32 j;
    s32 c;
    P8_a104 *n;
    s16 pad[8]; /* unused: retail frame has 16 bytes of locals */

    gte_ldfcdir(0, 0, 0);
    f_SetEffectProjectionTransform(6);
    for (i = 0; i < 7; i++) {
        j = i + 1;
        if (j >= 7) {
            j = 0;
        }
        n = &b[j];
        if (b[i].x != 0 && n->x != 0) {
            c = b[i].w;
            f_DrawLightBeamSegment(&b[i], n, 0, (c << 16) | (c << 8) | c);
            b[i].w -= 0x15;
        }
    }
}

typedef struct { u8 b[4]; } C4_a1d0;
extern C4_a1d0 D_8010A1AC;
extern u8 D_8013FDE8[];
void f_DrawAreaEffect09(u8 *a)
{
    C4_a1d0 c = D_8010A1AC;
    s32 r1;
    s32 r2;
    s32 x1;
    s32 x2;
    s32 w;
    s32 *g;

    r1 = rand() & 0x3F;
    g = &D_1F800090_s32;
    x1 = r1 - 0x20;
    r2 = rand() & 0x3F;
    x2 = r2 - 0x20;
    gte_ldfcdir(0, 0, 0);
    w = *(s32 *)(a + 0x54);
    D_8013FDE8[0x13] = D_8013FDE8[0x57] = x1;
    D_8013FDE8[0x0F] = D_8013FDE8[0x5B] = r1 - 0x40;
    D_8013FDE8[0x33] = D_8013FDE8[0x5F] = x2;
    D_8013FDE8[0x37] = D_8013FDE8[0x63] = r2 - 0x40;
    *g = w;
    f_SetEffectRenderTransform(a + 0x2C, a + 0x50, a + 0x48);
    f_DrawPackedGouraudQuadStream(D_8013FDE8, 0, -0x14, a[0x29]);
}

typedef struct {
    s16 s, x, y, z;
} Part8013A2AC;
typedef struct { u8 pad[0x34]; s32 f34; } Act8013A2AC;
#define LDV0_8013A2AC(r0) __asm__ volatile("lwc2	$0, 0( %0 );" "lwc2	$1, 4( %0 )" : : "r"(r0))
void f_DrawAreaEffect12(Actor *a0)
{
    Actor *a = a0;
    s32 *p84 = &D_1F800084;
    s32 *p88 = &D_1F800088;
    s32 i;
    u8 *v;
    Part8013A2AC *q;

    do {
    if (((Act8013A2AC *)a)->f34 != 0) {
        f_SetEffectProjectionTransform(6);
        v = (u8 *)&a->unk50;
        D_1F800090_s32 = 0;
        for (i = 0, q = (Part8013A2AC *)((u8 *)&a->unk6E); i < 3; i++, q++, v += 8) {
            LDV0_8013A2AC(v);
            if (f_ProjectEffectPointToScreenAndDepth(a->y) == 0) {
                *p84 = (*p84 * q[-3].s) >> 9;
                *p88 = *p84 + rsin(q->s) * 2;
                *p84 = *p84 + rcos(q->s) * 2;
                f_DrawActorSpriteStream(a, ((Act8013A2AC *)a)->f34);
            }
        }
    }
    } while (0);
}

void f_UpdateAreaEffect02(void *arg0) {
    if ((u8) U8_AT(VOIDP_AT(arg0, 0x10), 4) >= 2U) {
        S8_AT(arg0, 4) = 3;
    }
    f_UpdateOneShotEffectSprite();
}

extern u8 D_8013FA88[];
void f_DrawAreaEffect16(u8 *p)
{
    s32 *d = D_1F800090;

    gte_ldfcdir(0, 0, 0);
    *d = *(s32 *)(p + 0x54);
    f_SetEffectRenderTransformZYX(p + 0x2C, p + 0x50, p + 0x48);
    f_DrawPackedGouraudQuadStream(D_8013FA88, 0, 0, 0);
}

extern u8 D_80140328[];
extern u8 D_80140340[];
void f_UpdateAreaEffect14(u8 *a) {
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
        f_DestroyActor(a);
        break;
    }
}

typedef struct { u8 b[4]; } B4;
extern B4 D_8010A2A4;
extern void *g_RenderOrderingTables;
void f_DrawAreaEffect17(u8 *a)
{
    u8 *p = a + 0x50;
    B4 v = D_8010A2A4;
    s32 i = 0;

    do {
        f_SetEffectRenderTransform(p, &v, a + 0x48);
        if (i & 1) {
            f_DrawModelPrimitiveStreamForCurrentArea(*(void **)(a + 0x34), g_RenderOrderingTables, 0);
        } else {
            f_DrawModelPrimitiveStreamForCurrentArea(*(void **)(a + 0x3C), g_RenderOrderingTables, 0);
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
void f_DrawBundleGlow(u8 *a)
{
    SVec8013A5F0 v;
    s32 *p84 = &D_1F800084;
    u16 lo = D_8013F818[0];
    u16 hi = D_8013F818[1];
    s32 m = S32_AT(a, 0x78);

    if (a[0x5E] != 0) {
        v.x = U16_AT(a, 0x2E);
        v.y = U16_AT(a, 0x32);
        v.z = U16_AT(a, 0x36);
        f_SetEffectProjectionTransform(6);
        __asm__ volatile("ctc2 %0, $21; ctc2 %1, $22; ctc2 %2, $23" : : "r"(0), "r"(0), "r"(0));
        {
            s32 x = (rand() >> 6) + 0x200;
            D_1F800090_s32 = x;
        }
        LDV0_8013A5F0(&v);
        if (f_ProjectEffectPointToScreenAndDepth(-0x32) == 0) {
            *p84 <<= 1;
            D_1F800088 = *p84;
            S32_AT(a, 0x78) = f_DrawProjectedSpriteDefinitionStream(m, (hi << 16) | lo);
            if (S32_AT(a, 0x78) == 0) {
                S32_AT(a, 0x78) = (s32)&D_8013F818[2];
            }
        }
    }
}

extern s32 D_8013FFE4[];
void f_DrawAreaEffect21(u8 *a)
{
    s16 *b = (s16 *)(a + 0x50);
    s32 *p84 = &D_1F800084;

    gte_ldfcdir(0, 0, 0);
    f_SetEffectProjectionTransform(6);
    LDV0(a + 0x2C);
    if (f_ProjectEffectPointToScreenAndDepth(-0x32) == 0) {
        D_1F800090_s32 = b[7];
        {
            s32 rs_t = (*p84 * b[9]) >> 8;
            D_1F800088 = rs_t;
        }
        *p84 = (*p84 * b[9]) >> 8;
        f_DrawProjectedSpriteDefinitionStream(D_8013FFE4, *(volatile s32 *)&(D_8013FFE4[-1]));
    }
}

void f_UpdateAreaEffect22(Actor *actor)
{
    switch (actor->state) {
    case 0:
        actor->y = -0x5A;
        actor->state = 1;
        actor->subState = 0x1E;
        S32_AT(actor, 0x50) = 0;
        {
            s32 h = rand();
            S32_AT(actor, 0x54) = (h << 16) | rand() | 1;
        }
    case 1:
        { u8 c = actor->subState; actor->subState = c + 0xFF; if (c == 0) {
            actor->state = 2;
        } }
        actor->active = 1;
        S32_AT(actor, 0x50) += 2;
        break;
    case 2:
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

extern u8 D_1F8000DC[];
/* Moves the camera to a scripted transform, at once or over some frames. Returns 1 when done. */
s32 f_RunScriptedCameraMove(u8 *a)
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
extern u8 *g_AreaVoiceDiscBaseSector;
/* Starts line idx of streamed-audio table kind: turns its table entry into a disc sector range. */
void f_PlayAreaStreamedAudioSegment(s16 kind, s16 idx)
{
    Range *t;
    s32 n, base;
    u8 *p;
    /* t = the lines, n = the channel, base = the first sector / 32 */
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
    p = g_AreaVoiceDiscBaseSector + t[idx].a * 32 + base * 32;
    f_StartStreamedAudioRange(n, p, p + (t[idx].b + 1) * 32, 0);
}

extern s16 g_ResidentMusicVabId;
extern M2C_UNK D_80140508;
extern M2C_UNK D_801406AC;
void f_OpenAreaSequencedMusic(void) {
    f_OpenSequencedMusicSlot(0xB, &D_801406AC, 0x10, g_ResidentMusicVabId);
    f_OpenSequencedMusicSlot(0xC, &D_80140508, 0x10, g_ResidentMusicVabId);
}

// ASM by design: hand-written GTE routine (no stack frame, trapping add / addi / sub: never emitted by gcc 2.8.1).
INCLUDE_ASM("asm/a05/nonmatchings/a05", f_DrawDepthCuedOverlayGt3Batch);

// ASM by design: hand-written GTE routine (no stack frame, trapping add / addi / sub: never emitted by gcc 2.8.1).
INCLUDE_ASM("asm/a05/nonmatchings/a05", f_DrawDepthCuedOverlayGt4Batch);
