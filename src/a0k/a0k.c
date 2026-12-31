#include "common.h"
#include "game.h"
#include "m2c.h"
#include "gte.h"
#include "psyq/gtemac.h"

extern u8 g_ScriptedInteractionMode;
extern u8 D_800BF840;
extern u8 g_Tomba_active;

void func_801095C8(u8 *a) {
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

void func_801095C8();
u8 *func_80109788(void)
{
    u8 *a = f_AllocateActorRecordByType(0, 3, 1);

    if (a == NULL) {
        return NULL;
    }
    *(void **)(a + 0x1C) = func_801095C8;
    a[2] = 1;
    a[0x28] |= 0x80;
    return a;
}

extern s32 g_ContactAngle_s32;
extern s16 D_1F80018E;
extern u8 *D_1F800184;
extern u16 D_1F80008C;
extern u8 g_ScriptedInteractionMode;
void func_801097DC(u8 *a, u8 *b)
{
    s16 ang;

    if (f_TestActorCylinderOverlapWithRadius(a, b, *(s16 *)(b + 0x80) + 0x96) == 0) {
        return;
    }
    ang = *(u16 *)&g_ContactAngle_s32 & 0xFFF;
    if (!(*(s16 *)(a + 0x17E) & 0x8000) && g_ScriptedInteractionMode == 0 && !(b[0] & 2)) {
        if (abs((s16)((ang - *(u16 *)(a + 0x56)) << 4)) < 0x2001) {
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
        temp_s0 = (s32) (rcos(ang) * (M2C_FIELD(a, s16 *, 0x80) + M2C_FIELD(b, s16 *, 0x80))) >> 0xC;
        temp_lo = rsin(ang) * (M2C_FIELD(a, s16 *, 0x80) + M2C_FIELD(b, s16 *, 0x80));
        M2C_FIELD(a, s16 *, 0x2E) = (s16) (M2C_FIELD(b, u16 *, 0x2E) + temp_s0);
        M2C_FIELD(a, s16 *, 0x36) = (s16) (M2C_FIELD(b, u16 *, 0x36) - (temp_lo >> 0xC));
    }
}

extern u8 g_SceneState[];
void func_8010996C(u8 *a, u8 *b)
{
    s16 ang;

    if (f_TestActorCylinderOverlapWithRadius(a, b, *(s16 *)(b + 0x80) + 0x96) == 0) {
        return;
    }
    ang = *(u16 *)&g_ContactAngle_s32 & 0xFFF;
    if (!(*(u16 *)(a + 0x17E) & 0x200) && g_ScriptedInteractionMode == 0 && !(b[0] & 2)) {
        if (abs((s16)((ang - *(u16 *)(a + 0x56)) << 4)) < 0x2001) {
            D_1F80018E = 0x1200;
            D_1F800184 = b;
            g_SceneState[0x38] = 0x4B;
        }
    }
    if (*(s16 *)(a + 0x80) + *(s16 *)(b + 0x80) >= D_1F80008C) {
        s32 temp_s0;
        s32 temp_lo;

        ang += 0x800;
        temp_s0 = (s32) (rcos(ang) * (M2C_FIELD(a, s16 *, 0x80) + M2C_FIELD(b, s16 *, 0x80))) >> 0xC;
        temp_lo = rsin(ang) * (M2C_FIELD(a, s16 *, 0x80) + M2C_FIELD(b, s16 *, 0x80));
        M2C_FIELD(a, s16 *, 0x2E) = (s16) (M2C_FIELD(b, u16 *, 0x2E) + temp_s0);
        M2C_FIELD(a, s16 *, 0x36) = (s16) (M2C_FIELD(b, u16 *, 0x36) - (temp_lo >> 0xC));
    }
}

extern s16 D_1F80018C;
void func_80109AC8(u8 *a, u8 *b)
{
    s32 *ang;
    s32 d;
    s32 m;

    if (f_TestActorCylinderOverlapWithRadius(a, b, *(s16 *)(b + 0x80)) == 0) {
        return;
    }
    ang = &g_ContactAngle_s32;
    {
        s32 temp_s0 = (s32) (rcos(*ang + 0x800) * (M2C_FIELD(a, s16 *, 0x80) + M2C_FIELD(b, s16 *, 0x80))) >> 0xC;
        s32 temp_lo = rsin(*ang + 0x800) * (M2C_FIELD(a, s16 *, 0x80) + M2C_FIELD(b, s16 *, 0x80));
        m = g_ScriptedInteractionMode;
        MEMBER_AT(s16, a, 0x2E) = (s16) (M2C_FIELD(b, u16 *, 0x2E) + temp_s0);
        M2C_FIELD(a, s16 *, 0x36) = (s16) (M2C_FIELD(b, u16 *, 0x36) - (temp_lo >> 0xC));
    }
    if (m != 0) {
        return;
    }
    {
        u16 w = *(u16 *)(a + 0x56);
        s32 v = *(u16 *)ang & 0xFFF;

        D_1F80018C = v;
        d = abs((s16)((v - w) << 4));
    }
    if (d < 0x4001) {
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

extern u16 g_ContactAngle_u16_2;
extern void SetDrawMode(void *, s32, s32, s32, s32);
void func_80109C0C(u8 *a, u8 *b)
{
    s16 ang;

    if (*(s16 *)(a + 0x17E) & 0x200) {
        if (f_TestActorCylinderOverlapWithRadius(a, b, *(s16 *)(b + 0x80)) == 0) {
            return;
        }
        ang = g_ContactAngle_u16_2 & 0xFFF;
    } else {
        if (f_TestActorCylinderOverlapWithRadius(a, b, *(s16 *)(b + 0x80) * 2) == 0) {
            return;
        }
        b[0x2B] = 1;
        if (D_1F80008C > *(s16 *)(a + 0x80) + *(s16 *)(b + 0x80) + 0x5A) {
            return;
        }
        b[0x2B] = 2;
        ang = g_ContactAngle_u16_2 & 0xFFF;
        if (g_ScriptedInteractionMode == 0 && !(b[0] & 2) && abs((s16)((ang - *(u16 *)(a + 0x56)) << 4)) < 0x2001) {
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

extern u8 **g_ActorListA;
extern u8 g_ActorListACount;
extern u8 g_ActorLoopCount_u8;
extern u8 **g_ActorListB;
extern u8 g_ActorListBCount;
void func_80109DBC(u8 *a)
{
    u8 **l;
    u8 *e;

    l = g_ActorListB;
    g_ActorLoopCount_u8 = g_ActorListBCount;
    while (g_ActorLoopCount_u8 != 0) {
        e = *l;
        g_ActorLoopCount_u8--;
        l++;
        if (e[0] & 1) {
            switch (e[2]) {
            case 14:
            case 15:
            case 0x39:
                func_800241FC(a, e);
                break;
            }
        }
    }
    l = g_ActorListA;
    g_ActorLoopCount_u8 = g_ActorListACount;
    while (g_ActorLoopCount_u8 != 0) {
        e = *l;
        g_ActorLoopCount_u8--;
        l++;
        if (e[0] & 1) {
            if (e[0xC] == 9) {
                func_800241FC(a, e);
            } else if (e[2] == 8) {
                f_SnapActorOntoCylinderTop(a, e);
            }
        }
    }
}

typedef struct { s16 r, h; } BerryExt9F14;
extern BerryExt9F14 D_801186C0[];
u16 SquareRoot0();
/* Tests Tomba against one 16-byte Berry Nuts field entry using per-kind horizontal and vertical extents.
 * Nonzero entry kinds queue resource message 0x67 once and arm a 0x5A-tick feedback state; the return value
 * reports contact. */
s32 f_TestBerryNutsFieldEntryCollision(u8 *a, u8 *e)
{
    s32 k;
    s16 dx = M2C_FIELD(a, u16 *, 0x2E) - M2C_FIELD(e, u16 *, 4);
    s16 dz = M2C_FIELD(a, u16 *, 0x36) - M2C_FIELD(e, u16 *, 8);
    u16 d;
    u16 y;
    s32 k_c9;

    k = e[3];
    k_c9 = k;
    d = SquareRoot0(dx * dx + dz * dz);
    if (M2C_FIELD(a, s16 *, 0x80) + D_801186C0[k].r < d) {
        return 0;
    }
    y = M2C_FIELD(a, u16 *, 0x32) - M2C_FIELD(e, u16 *, 6) + (M2C_FIELD(a, u16 *, 0x84) + (u16)D_801186C0[k].h);
    if (y > M2C_FIELD(a, s16 *, 0x86) + D_801186C0[k].h * 2) {
        return 0;
    }
    if (k_c9 != 0) {
        if (a[0x5E] == 0) {
            f_QueueResourceMessage(0x67, 0x41);
        }
        a[0x5E] = 1;
        M2C_FIELD(a, s16 *, 0x40) = 0x5A;
    }
    return 1;
}

extern u8 **g_ActorListC;
extern u8 g_ActorListCCount;
extern s32 D_800BF85C;
typedef struct {
    u8 pad[0xA];
    s16 count;
    u8 *entries;
    u32 pending;
    u32 done;
} RewardSet;
/* f_CollectFirstCollidingBerryNutsFieldEntry, inlined */
static inline void inl_8010A550(void *a, u8 *b)
{
    RewardSet *r = (RewardSet *)(b + 0x60);
    u8 *e = r->entries;
    s32 i;
    u32 bit;

    for (i = 0; i < r->count; i++, e += 0x10) {
        bit = 1 << i;
        if ((r->pending & bit) && f_TestBerryNutsFieldEntryCollision(a, e)) {
            r->done |= bit;
            r->pending &= ~bit;
            f_ResolveBerryNutsFieldEntryContact(b, e, 0);
            return;
        }
    }
}
/* Processes Tomba's current A0K actor-contact list. Ordinary contact classes use native retirement handling;
 * class 8 walks active Berry Nuts field-entry bits while minigame state is 2, marks the first collided entry
 * collected, clears its active bit, and resolves its score or hazard response. */
void f_ProcessBerryNutsPlayerActorContacts(u8 *a)
{
    u8 **l;
    u8 *e;

    if (*(s16 *)(a + 0x16E) == 0) {
        return;
    }
    if (((s8 *)g_SceneState)[5] != 0) {
        return;
    }
    if (*(u16 *)(a + 0x17E) & 0x200) {
        return;
    }
    l = g_ActorListC;
    g_ActorLoopCount_u8 = g_ActorListCCount;
    while (g_ActorLoopCount_u8 != 0) {
        e = *l;
        g_ActorLoopCount_u8--;
        l++;
        if (e[0] != 1) {
            continue;
        }
        switch (e[2]) {
        case 0:
        case 1:
        case 2:
        case 3:
        case 4:
        case 7:
            f_RetireActorOnTombaContact(a, e);
            break;
        case 5:
        case 6:
            break;
        case 8:
            if (D_800BF85C == 2) {
                inl_8010A550(a, e);
            }
            break;
        }
    }
}

extern u8 g_ActorLoopCount2;
extern u8 g_Tomba[];
/* func_8010A4A0, inlined */
static inline void inl_8010A4A0(void)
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
            case 0:
            case 4:
            case 5:
                func_80109DBC(e);
                break;
            }
        }
    }
}
/* func_8010A62C, inlined */
static inline void inl_8010A62C(void *a)
{
    u8 **l = g_ActorListA;
    u8 *e;

    g_ActorLoopCount_u8 = g_ActorListACount;
    while (g_ActorLoopCount_u8 != 0) {
        e = *l;
        g_ActorLoopCount_u8--;
        l++;
        if (e[0] & 1) {
            if (e[0xC] == 9) {
                func_80109C0C(a, e);
            } else if (e[2] == 8) {
                func_801097DC(a, e);
            }
        }
    }
}
static inline void inl_list148_8010A1F8(u8 *a)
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
            case 14:
            case 15:
                func_80109AC8(a, b);
                break;
            case 12:
                f_ResolveTombaPlaneTransitionActorContact(a, b);
                break;
            case 18:
                f_ResolveTombaType12ActorContact(a, b);
                break;
            case 31:
                func_80023764(a, b);
                break;
            case 0x4B:
                func_8010996C(a, b);
                break;
            }
        }
    }
}
void func_8010A1F8(void)
{
    u8 *g = g_Tomba;

    f_PrepareTombaCollisionFrame(g);
    switch (g[0]) {
    case 1:
    case 3:
    case 4:
    case 5:
    case 7:
        f_ProcessBerryNutsPlayerActorContacts(g);
        inl_8010A62C(g);
        inl_list148_8010A1F8(g);
        break;
    case 0:
    case 2:
    case 6:
        break;
    }
    inl_8010A4A0();
}

void func_8010A498(void) {
}

void func_8010A4A0(void)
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
            case 0:
            case 4:
            case 5:
                func_80109DBC(e);
                break;
            }
        }
    }
}

/* Walks one Berry Nuts field actor's active-entry mask, resolves the first entry colliding with Tomba, moves
 * that bit to the collected mask, and dispatches the entry reward or hazard response. */
void f_CollectFirstCollidingBerryNutsFieldEntry(void *a, u8 *b)
{
    RewardSet *r = (RewardSet *)(b + 0x60);
    u8 *e = r->entries;
    s32 i;
    u32 bit;

    for (i = 0; i < r->count; i++, e += 0x10) {
        bit = 1 << i;
        if ((r->pending & bit) && f_TestBerryNutsFieldEntryCollision(a, e)) {
            r->done |= bit;
            r->pending &= ~bit;
            f_ResolveBerryNutsFieldEntryContact(b, e, 0);
            return;
        }
    }
}

void func_8010A62C(void *a)
{
    u8 **l = g_ActorListA;
    u8 *e;

    g_ActorLoopCount_u8 = g_ActorListACount;
    while (g_ActorLoopCount_u8 != 0) {
        e = *l;
        g_ActorLoopCount_u8--;
        l++;
        if (e[0] & 1) {
            if (e[0xC] == 9) {
                func_80109C0C(a, e);
            } else if (e[2] == 8) {
                func_801097DC(a, e);
            }
        }
    }
}

void func_8010A6F0(u8 *a)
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
            case 14:
            case 15:
                func_80109AC8(a, b);
                break;
            case 12:
                f_ResolveTombaPlaneTransitionActorContact(a, b);
                break;
            case 18:
                f_ResolveTombaType12ActorContact(a, b);
                break;
            case 31:
                func_80023764(a, b);
                break;
            case 0x4B:
                func_8010996C(a, b);
                break;
            }
        }
    }
}

typedef struct { u16 acc, inc, max, dec; } SpeedTbl;
extern SpeedTbl D_800A455C[];
extern SpeedTbl D_800A4574;
extern u16 g_CameraYaw;
#define S16(o) (*(s16 *)(a + (o)))
#define U16(o) (*(u16 *)(a + (o)))
typedef struct { s16 pad; s16 x; s16 pad2; s16 y; s16 pad3; s16 z; } PosV;
extern u8 g_TombaCutsceneControl_u8;
extern u16 g_TombaTargetYaw;
extern u8 D_1F80027A;
extern u8 g_ItemUseState;
static inline void fall_step(u8 *a)
{
    func_8010C4C4(a);
    if (a[0x29] != 0) {
        if (*(s16 *)(a + 0x50) > 0x1400) {
            f_PlaySoundEffect(3, 0, 0);
        }
        *(s16 *)(a + 0x50) = 0;
    } else {
        *(s16 *)(a + 0x50) += 0x360;
        if (*(s16 *)(a + 0x50) > 0x3E00) {
            *(s16 *)(a + 0x50) = 0x3E00;
        }
        *(s32 *)(a + 0x30) += *(s16 *)(a + 0x50) << 8;
    }
}
s32 func_8010A828(s32 arg0, s32 arg1, s32 arg2) {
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

typedef struct { s16 xl, xh; s32 y; s16 zl, zh; } CamA99C;
typedef struct { s32 x, y, z; } CamA99Cw;
#define S(p, o) (*(s16 *)((u8 *)(p) + (o)))
#define U(p, o) (*(u16 *)((u8 *)(p) + (o)))
#define W(p, o) (*(s32 *)((u8 *)(p) + (o)))
extern CamA99C g_Camera_CamA99C;
extern s16 g_CameraDistance;
void func_8010A99C(u8 *c, u8 *t, s32 ang) {
    s32 s;
    s32 m;
    s16 d;
    s16 x;
    s16 z;
    s16 r;
    s16 len;
    ang &= 0xFFF;
    if (c[0x64] == 1) {
        d = (u32)(-(rcos(S(c, 0xA)) * -S(c, 0x6C))) >> 12;
    } else {
        d = (u32)(-(rcos(S(c, 0xA)) * (g_CameraDistance + W(c, 0x58)))) >> 12;
    }
    x = U(t, 0x2E) + ((rcos(ang) * d) >> 12);
    z = U(t, 0x36) - ((rsin(ang) * d) >> 12) - (u16)g_Camera_CamA99C.zh;
    x -= (u16)g_Camera_CamA99C.xh;
    r = ratan2(-z, x);
    len = SquareRoot0(x * x + z * z);
    ((CamA99Cw *)&g_Camera_CamA99C)->x += rcos(r) * len;
    ((CamA99Cw *)&g_Camera_CamA99C)->z -= rsin(r) * len;
    if (len <= 0x190) {
        c[0x66] |= 1;
    }
}

#define H(p, o) (*(s16 *)((u8 *)(p) + (o)))
#define U(p, o) (*(u16 *)((u8 *)(p) + (o)))
#define W(p, o) (*(s32 *)((u8 *)(p) + (o)))
extern u8 g_Camera[];
extern u16 D_1F800240_u16;
void func_8010F7B0(s16 *a, s16 m);
void func_8010AB3C(u8 *a, u8 *b, s32 ang)
{
    s16 v[6];
    u8 *c = g_Camera;
    s32 t = ang & 0xFFF;
    s16 dist = -U(c, 0x1E);
    s32 x;

    x = U(b, 0x2E) + ((rcos(t) * dist) >> 12);
    v[5] = U(b, 0x36) - ((rsin(t) * dist) >> 12);
    v[1] = x;
    func_8010F7B0(v, 0x190);
    H(c, 2) = v[1];
    H(c, 0xA) = v[5];
    switch (a[5]) {
    case 0:
        H(c, 6) = U(W(b, 0x10), 0x32) - 0x1F4;
        a[0x66] = 3;
        break;
    case 1:
        H(a, 0x86) = U(c, 0x12) + D_1F800240_u16;
        H(a, 0x88) = U(c, 6) + D_1F800240_u16;
        H(a, 0x6A) = 0;
        a[5] = 2;
        break;
    case 2:
        H(c, 0x12) = U(a, 0x86) + (rsin(H(a, 0x6A)) >> 7) - D_1F800240_u16;
        H(c, 6) = U(a, 0x88) + (rsin(H(a, 0x6A)) >> 7) - D_1F800240_u16;
        H(a, 0x6A) += 0x100;
        if (H(a, 0x6A) > 0x1000) {
            a[5] = 0;
        }
        f_StartControllerVibration(0, 0, 0x81, 6);
        break;
    }
}

#define S16F(p, o) (((struct { u8 pad[o]; s16 v; } *)(p))->v)
extern u8 g_CameraState_u8Array[];
extern u8 g_GameplayPhase;
/* func_8010B470, inlined */
static inline void inl_8010B470(u8 *a, s16 ang)
{
    u8 *t = g_Tomba;
    u8 *c;
    s16 r;
    s16 x;

    r = -(rcos(*(s16 *)(a + 0xA)) * (*(s16 *)((c = g_Camera) + 0x1E) + *(s32 *)(a + 0x58))) >> 12;
    x = *(s16 *)(t + 0x2E) + ((rcos(ang) * r) >> 12);
    *(s16 *)(c + 0xA) = *(s16 *)(t + 0x36) - ((rsin(ang) * r) >> 12);
    *(s16 *)(c + 0x2) = x;
    a[0x66] |= 1;
}
/* func_8010B54C, inlined */
static inline void inl_8010B54C(u8 *a, u8 *b)
{
    s32 d = ((*(u16 *)(b + 0x56) - *(u16 *)(a + 0x52)) << 20) >> 8;

    if (*(s16 *)(b + 0x44) != 0) {
        *(s16 *)(a + 0x52) += d / ((*(s16 *)(b + 0x15E) << 12) / (*(s16 *)(b + 0x44) >> 3));
    }
}
/* func_8010B5EC, inlined */
static inline void inl_8010B5EC(u8 *a, s16 b)
{
    s16 v;
    s16 y;
    s16 d;
    u8 *c;

    if (a[0x64] == 1) {
        v = -(rsin(*(s16 *)(a + 0xA)) * *(s16 *)(a + 0x6C)) >> 12;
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
/* func_8010B5EC, inlined (base offset form) */
static inline void inl_8010B5EC_c(u8 *a, s16 b)
{
    s16 v;
    s16 y;
    s16 d;
    u8 *c;

    if (a[0x64] == 1) {
        v = -(rsin(*(s16 *)(a + 0xA)) * *(s16 *)(a + 0x6C)) >> 12;
    } else {
        v = (rsin(*(s16 *)(a + 0xA)) * (*(s16 *)(g_Camera + 0x1E) + *(s32 *)(a + 0x58))) >> 12;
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
void func_8010AD0C(u8 *a)
{
    u8 *c;
    u8 *t = g_Tomba;
    u8 *e;
    s16 v[8];

    switch (a[2]) {
    case 0:
        e = g_CameraState_u8Array;
        *(s16 *)(e + 0x6C) = 0x500;
        *(s16 *)(e + 0x6E) = 0xA0;
        c = g_Camera;
        a[0x65] = 0;
        *(s32 *)(a + 0x58) = 0;
        *(s16 *)(c + 0x1E) = -0x7D0;
        *(s16 *)(a + 0x68) = 0;
        *(s16 *)(a + 0x6A) = 0;
        a[5] = 0;
        a[3] = 0;
        *(s16 *)(a + 0xA) = 0x100;
        *(s16 *)(a + 0x52) = *(s16 *)(t + 0x56) + 0x800;
        S16F(a, 0xE) = *(s16 *)(t + 0x32) + ((rsin(*(s16 *)(a + 0xA)) * *(s16 *)(c + 0x1E)) >> 12);
        if ((u32)(g_GameplayPhase - 5) < 2) {
            *(s16 *)(a + 0xA) = 0x160;
            *(s32 *)(a + 0x58) = 0x320;
            a[2] = 5;
            inl_8010B470(a, (*(s16 *)(a + 0x52) + 0x800) & 0xFFF);
            inl_8010B5EC_c(a, *(s16 *)(a + 0x3E));
            f_SnapCameraPositionAndRebuildView(a, t + 0x2C);
            break;
        }
        if (g_GameState.pad1[0] < 4) {
            a[2]++;
            inl_8010B470(a, (*(s16 *)(a + 0x52) + 0x800) & 0xFFF);
        } else {
            *(s16 *)(c + 0x1E) = -0x708;
            *(s16 *)(a + 0xA) = 0;
            a[2] = 2;
            if (g_GameState.pad1[0] == 5) {
                *(s16 *)(a + 0x52) = *(s16 *)(t + 0x56);
            }
            inl_8010B470(a, *(s16 *)(a + 0x52) & 0xFFF);
        }
        break;
    case 1:
        f_ApproachCameraPositionAndRebuildView(a, t + 0x2C);
        v[1] = 0x3DB8;
        v[3] = -0x9B5;
        v[5] = 0x1FBA;
        f_ApproachFixedPosition3D(g_Camera, v, 0);
        break;
    case 2:
    case 3:
        if (D_800BF85C == 0) {
            *(s16 *)(a + 0x52) = func_8010A828(*(s16 *)(t + 0x140), *(s16 *)(a + 0x52), 1);
        } else {
            inl_8010B54C(a, t);
        }
        func_8010AB3C(a, t, (s16)(*(s16 *)(a + 0x52) + 0x800));
        f_RebuildCameraViewTransform(a);
        break;
    case 4:
        a[2]++;
        f_SetCameraFocusPosition(t + 0x2C);
        *(s32 *)(a + 0x58) = 0x320;
        *(s16 *)(a + 0xA) = 0x160;
    case 5:
        f_ApproachCameraPositionAndRebuildView(a, t + 0x2C);
        func_8010A99C(a, t, (s16)(*(s16 *)(a + 0x52) + 0x800));
        inl_8010B5EC(a, *(s16 *)(a + 0x3E));
        if (g_ScriptedInteractionMode == 0) {
            a[2] = 1;
            a[3] = 0;
        }
        break;
    }
}

void func_8010B2F0(u8 *a)
{
    u8 *g = g_Tomba;
    s16 v[8];
    s32 y;
    u32 t;
    s32 h;
    u8 *c;
    s32 d;

    switch (a[4]) {
    case 0:
        *(s16 *)(a + 0x52) = 0x1400 - g_CameraYaw;
        a[4]++;
        break;
    case 1:
        v[1] = *(u16 *)(g + 0x2E);
        v[3] = *(u16 *)(g + 0x32) - 0x80;
        v[5] = *(u16 *)(g + 0x36);
        f_ApproachCameraPositionAndRebuildView(a, v);
        func_8010A99C(a, g, *(s16 *)(a + 0x52));
        y = *(u16 *)(g + 0x32) - 0x80;
        if (a[0x64] == 1) {
            t = (u32)-(rsin(*(s16 *)(a + 0xA)) * *(s16 *)(a + 0x6C)) >> 12;
        } else {
            t = (u32)(rsin(*(s16 *)(a + 0xA)) * (g_CameraDistance + *(s32 *)(a + 0x58))) >> 12;
        }
        h = y + t;
        c = g_Camera;
        *(s16 *)(a + 0xE) = h;
        d = *(u16 *)(c + 6) - h;
        if ((u16)(d + 10) >= 0x15) {
            *(s32 *)(c + 4) -= (d << 16) >> 3;
        } else {
            *(s16 *)(c + 6) = h;
            a[0x66] |= 2;
        }
        break;
    }
}

void func_8010B460(void) {
}

void func_8010B468(void) {
}

void func_8010B470(u8 *a, s16 ang)
{
    u8 *t = g_Tomba;
    u8 *c;
    s16 r;
    s16 x;

    r = -(rcos(*(s16 *)(a + 0xA)) * (*(s16 *)((c = g_Camera) + 0x1E) + *(s32 *)(a + 0x58))) >> 12;
    x = *(s16 *)(t + 0x2E) + ((rcos(ang) * r) >> 12);
    *(s16 *)(c + 0xA) = *(s16 *)(t + 0x36) - ((rsin(ang) * r) >> 12);
    *(s16 *)(c + 0x2) = x;
    a[0x66] |= 1;
}

void func_8010B54C(u8 *a, u8 *b)
{
    s32 d = ((*(u16 *)(b + 0x56) - *(u16 *)(a + 0x52)) << 20) >> 8;

    if (*(s16 *)(b + 0x44) != 0) {
        *(s16 *)(a + 0x52) += d / ((*(s16 *)(b + 0x15E) << 12) / (*(s16 *)(b + 0x44) >> 3));
    }
}

void func_8010B5EC(u8 *a, s16 b)
{
    s16 v;
    s16 y;
    s16 d;
    u8 *c;

    if (a[0x64] == 1) {
        v = -(rsin(*(s16 *)(a + 0xA)) * *(s16 *)(a + 0x6C)) >> 12;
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

extern s16 D_1F8001C6;
extern u8 g_InteriorTransitionGate;
void func_8010B6D0(u8 *a, u8 *b)
{
    if (D_1F8001C6 != 0) {
        *(s16 *)(a + 0x52) = func_8010A828(*(s16 *)(b + 0x56), *(s16 *)(a + 0x52), 2);
    } else if (g_InteriorTransitionGate == 0 && b[0x17A] == 0) {
        *(s16 *)(a + 0x52) = func_8010A828(*(s16 *)(b + 0x56), *(s16 *)(a + 0x52), 1);
    }
}

void func_8010B744(void)
{
    CameraState *c = &g_CameraState;

    c->unk6C = 0x500;
    c->unk6E = 0xA0;
}

typedef struct { s16 a, b, c, d; } SpeedRow8010A8D0;
extern SpeedRow8010A8D0 D_800A455C_SpeedRowArray[];
extern SpeedRow8010A8D0 D_800A4574_SpeedRow;
#define B8(o) (*(u8 *)(a + (o)))
#define I16(o) (*(s16 *)(a + (o)))
#define W16(o) (*(u16 *)(a + (o)))
extern s32 D_8011FC18[];
void func_8010B760(u8 *a) {
    SpeedRow8010A8D0 *p;
    u32 acc;
    s32 four = 4;
    u16 dec, max;
    s32 t, step, dec2, v, ang;
    u16 ang2;
    u8 f;

    if (B8(0x174) & 0x30) {
        p = &D_800A4574_SpeedRow;
    } else {
        p = &D_800A455C_SpeedRowArray[B8(0x6D)];
    }
    acc = (u32)(p->a * 5) >> 2;
    dec = (u32)(p->b * 5) >> 2;
    max = (u32)(p->c * 5) >> 2;
    t = (p->d * 5) >> 2;
    dec2 = t - 0x240;
    step = t;
    if (g_SceneState[0xE] != 0 && g_SceneState[0x45] != 0) {
        v = 0xC0F;
        I16(0x15E) = v;
        max = v;
    } else if (B8(0x165) != 0) {
        acc = (u32)((s16)acc * 19) >> 4;
        dec = (s16)dec * 3;
        v = ((s16)max * 19) >> 4;
        I16(0x15E) = v;
        max = v;
    } else {
        switch ((s8)B8(0x14B)) {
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
        I16(0x15E) = v;
    }
    f = B8(0x147);
    if (f & 0x80) {
        W16(0x44) -= step;
        if (I16(0x44) <= 0) {
            W16(0x44) = 0;
            if (B8(0x149) == 4) {
                W16(0x56) = W16(0x172);
            }
            B8(0x149) = 2;
        }
        return;
    }
    ang = (((f & 0x7F) << 5) - g_CameraYaw + 0x1000) & 0xFFF;
    ang2 = ang;
    if ((u32)(((ang - W16(0x56)) & 0xFFF) - 0x601) < 0x3FF) {
        acc = four;
        if (B8(0x149) == acc) {
            W16(0x44) -= step;
            if (I16(0x44) <= 0) {
                W16(0x44) = max;
                B8(0x149) = 0;
                W16(0x56) = ang;
            }
            return;
        }
        if (I16(0x44) >= (s16)max * 3 / 4) {
            W16(0x172) = ang;
            B8(0x149) = acc;
            I16(0x96) = abs(I16(0x44)) / (s16)step - 7;
            if (I16(0x96) <= 0) {
                I16(0x96) = 1;
            }
            W16(0x44) -= step;
            return;
        }
        W16(0x44) -= dec;
        if (I16(0x44) < 0) {
            W16(0x44) = 0;
        }
        I16(0x56) = f_StepWrappedAngleToward(ang, I16(0x56), 0x80, acc);
    } else {
        if (B8(0x149) == 2) {
            B8(0x149) = 0;
            W16(0x44) += acc;
        } else if (B8(0x149) == 4) {
            W16(0x44) -= step;
            if (I16(0x44) <= 0) {
                W16(0x44) = max;
                B8(0x149) = 0;
                W16(0x56) = ang;
            }
        } else {
            if (I16(0x44) < (s16)acc) {
                W16(0x44) = acc;
            } else if (I16(0x15E) < I16(0x44)) {
                W16(0x44) -= dec2;
                if (I16(0x44) < I16(0x15E)) {
                    W16(0x44) = I16(0x15E);
                }
            } else {
                W16(0x44) += dec;
                if (I16(0x15E) < I16(0x44)) {
                    W16(0x44) = I16(0x15E);
                }
            }
            B8(0x149) = 0;
        }
        I16(0x56) = f_StepWrappedAngleToward(ang2, I16(0x56), 0x80, acc);
    }
}

void func_8010BB48(u8 *a)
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
        S16(0x15E) = ((s16)t->max * 19) >> 4;
    } else {
        switch ((s8)a[0x14B]) {
        case 1:
            S16(0x15E) = 0xC0F;
            break;
        case 2:
            S16(0x15E) = 0x110F;
            break;
        case 0:
        default:
            S16(0x15E) = t->max;
            break;
        }
    }
    c = a[0x147];
    if (c & 0x80) {
        U16(0x44) -= dec;
        if (S16(0x44) <= 0) {
            S16(0x44) = 0;
            a[0x149] = 2;
        }
    } else {
    ang = (((c & 0x7F) << 5) - g_CameraYaw + 0x1000) & 0xFFF;
    if (a[0x149] == 2) {
        a[0x149] = 0;
        U16(0x44) += acc;
    } else {
        if (S16(0x44) < (s16)acc) {
            S16(0x44) = acc;
        } else if (S16(0x15E) < S16(0x44)) {
            U16(0x44) -= dec2;
            if (S16(0x44) < S16(0x15E)) {
                S16(0x44) = S16(0x15E);
            }
        } else {
            U16(0x44) += inc;
            if (S16(0x15E) < S16(0x44)) {
                S16(0x44) = S16(0x15E);
            }
        }
        a[0x149] = 0;
    }
    S16(0x56) = f_StepWrappedAngleToward(ang, S16(0x56), 0x40, inc);
    }
}

void func_8010BD54(u8 *a)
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

extern void f_ResetTombaControlState();
extern u8 **g_ActorListAPrevious;
extern u8 g_ActorListAPreviousCount;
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
extern u8 **g_ActorListBPrevious;
extern u8 g_ActorListBPreviousCount;
extern void func_80113394();
extern void SetTexWindow();
extern s32 f_SpawnMovementHintActor();
extern s32 f_OpenInteriorEntranceDoor();
extern void f_ApplyInteriorEntranceDoorMirroredYaw();
extern s32 f_CloseInteriorEntranceDoor();
extern void f_ProjectAndQueueFourVertexPrimitive();
extern void f_RunActorScriptInterpreter(u8 *);
extern s32 f_SpawnTransientEffectAtFixedPosition();
extern s32 f_TestAndQueueActorForRender(u8 *);
extern void f_LoadActorScript(u8 *, u8 *);
extern void f_QueueClass2Or9ActorForRender(u8 *);
extern s32 f_StepActorYawTowardAngle(u8 *, s32, s32);
extern void f_AdvanceActorAnimationAndStoreCompletion(u8 *);
s32 func_8010BEF8(u8 *a)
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

typedef struct { s16 x, y, z, pad; } AreaSVec;
typedef struct {
    u16 type;
    u8 pad2[6];
    u8 mag0;
    u8 mag1;
    u8 x;
    u8 y;
} AreaPadAnalog;
extern AreaPadAnalog g_ControllerTypeId;
extern u16 g_ButtonsHeld;
typedef struct { u8 pad0[7]; u8 unk7; u8 pad8[0x29]; u8 unk31; s16 unk32; } AreaState808_7;
void func_8010C160(u8 *a) {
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

void func_8010C2E8(u8 *a)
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

extern s32 rsin();
extern s32 rcos();
extern s32 func_80117B24(s32 *pos, s16 *off, s16 flag);
extern s16 g_ScratchVectorA[];
extern s16 g_WaterHeight;
extern s16 g_GroundHeight;
extern s16 g_GroundFlags_s16;
#define UH(p, o) (*(u16 *)((u8 *)(p) + (o)))
s32 func_8010C4C4(u8 *a)
{
    s16 *d;
    u8 *p;
    u16 r;
    s32 x, z;

    H(a, 0x6A) = 0;
    if (a[0x29] == 0) {
        p = a + 0x2C;
        if (H(a, 0x17E) >= 0) {
            r = UH(a, 0x80);
        } else {
            r = H(a, 0x80) / 2;
        }
        d = g_ScratchVectorA;
        g_ScratchVectorA[0] = 0;
        d[1] = UH(a, 0x62);
        d[2] = 0;
        if ((a[0x29] = func_80117B24((s32 *)p, d, 1)) == 0) {
            z = (-rsin(H(a, 0x56)) * (s16)r) >> 12;
            x = (rcos(H(a, 0x56)) * (s16)r) >> 12;
            g_ScratchVectorA[0] = x;
            d[1] = UH(a, 0x62);
            d[2] = z;
            if ((a[0x29] = func_80117B24((s32 *)p, d, 1)) == 0) {
                g_ScratchVectorA[0] = -x;
                d[1] = UH(a, 0x62);
                d[2] = -z;
                if ((a[0x29] = func_80117B24((s32 *)p, d, 1)) == 0) {
                    g_WaterHeight = g_GroundHeight;
                    goto end;
                }
            }
        }
        g_WaterHeight = g_GroundHeight;
        H(a, 0x6A) = g_GroundFlags_s16;
        a[0x29] &= 1;
        if (a[0x29] != 0) {
            H(a, 0x50) = 0;
            a[0x29] |= 0x80;
        }
    }
end:
    return a[0x29];
}

extern s32 func_8011778C();
#define UH(p, o) (*(u16 *)((u8 *)(p) + (o)))
void func_8010C674(u8 *a, s32 mode)
{
    s32 s, t;
    s16 *p;
    s32 k, k2, hi;

    if (mode == 0) {
        s = (rcos(H(a, 0x56)) * H(a, 0x44)) >> 4;
        t = rsin(H(a, 0x56)) * H(a, 0x44);
        p = (s16 *)(a + 0x2C);
        W(a, 0x2C) += s;
        W(a, 0x34) -= t >> 4;
        g_ScratchVectorA[0] = 0;
        g_ScratchVectorA[1] = UH(a, 0x62);
        g_ScratchVectorA[2] = 0;
        func_8011778C(p, g_ScratchVectorA);
    } else {
        s = (rcos(H(a, 0x140)) * H(a, 0x44)) >> 4;
        t = rsin(H(a, 0x140)) * H(a, 0x44);
        p = (s16 *)(a + 0x2C);
        W(a, 0x2C) += s;
        W(a, 0x34) -= t >> 4;
        k = 0xC8;
        if (p[1] < k + 0x16A8) {
            p[1] = k + 0x16A8;
        } else if (p[1] > 0x6658 - k) {
            p[1] = 0x6658 - k;
        }
        k2 = 0xC8;
        if (p[5] < k2 + 0x16A8) {
            p[5] = k + 0x16A8;
        } else if (p[5] > 0x6658 - k2) {
            p[5] = 0x6658 - k;
        }
    }
}

void func_8010C7D4(u8 *a)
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
        g_TombaCutsceneControl_u8 = 0;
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
            g_TombaCutsceneControl_u8 = 1;
            a[4] = 4;
            a[5] = 0x20;
            a[6] = 0;
            a[7] = 0;
        }
        break;
    }
}

extern s8 g_TombaCutsceneControl;
void func_8010C9D8(void *arg0) {
    s16 temp_v0;
    u16 temp_v0_3;
    u8 temp_v0_2;
    u8 temp_v1;

    temp_v1 = M2C_FIELD(arg0, u8 *, 6);
    switch (temp_v1) {                              /* irregular */
    case 0:
        M2C_FIELD(arg0, s8 *, 0x146) = 0;
        f_ClearTombaInteractionState(arg0);
        f_ResetTombaControlState(arg0);
        f_SetTombaAnimationIfChanged(arg0, 0xE0, 4);
        f_PlaySoundEffect(0x3A, 0, 0);
        M2C_FIELD(arg0, u8 *, 0x167) = 0x1EU;
        M2C_FIELD(arg0, s8 *, 7) = 0;
        M2C_FIELD(arg0, u16 *, 0x40) = 7U;
        M2C_FIELD(arg0, s16 *, 0x42) = 0;
        M2C_FIELD(arg0, u8 *, 6) = (u8) (M2C_FIELD(arg0, u8 *, 6) + 1);
        /* fallthrough */
    case 1:
        M2C_FIELD(arg0, s8 *, 0x14B) = 3;
        M2C_FIELD(arg0, u8 *, 0x147) = (u8) (M2C_FIELD(arg0, u8 *, 0x147) & 0x7F);
        func_8010B760(arg0);
        f_UpdateTombaGroundMovementAnimation(arg0, 0);
        func_8010C674(arg0, 0);
        f_AdvanceActorSkeletalAnimation(arg0);
        M2C_FIELD(arg0, u16 *, 0x32) = (u16) (M2C_FIELD(arg0, u16 *, 0x32) + 0xA);
        func_8010C4C4(arg0);
        if ((M2C_FIELD(arg0, u8 *, 0x29) != 0) && (func_8010BD54(arg0), (M2C_FIELD(arg0, u8 *, 0x29) != 0))) {
            if (M2C_FIELD(arg0, s16 *, 0x50) >= 0x1401) {
                f_PlaySoundEffect(3, 0, 0);
            }
            M2C_FIELD(arg0, s16 *, 0x50) = 0;
        } else {
            temp_v0 = (u16) M2C_FIELD(arg0, s16 *, 0x50) + 0x360;
            M2C_FIELD(arg0, s16 *, 0x50) = temp_v0;
            if (temp_v0 >= 0x3E01) {
                M2C_FIELD(arg0, s16 *, 0x50) = 0x3E00;
            }
            M2C_FIELD(arg0, s32 *, 0x30) = (s32) (M2C_FIELD(arg0, s32 *, 0x30) + (M2C_FIELD(arg0, s16 *, 0x50) << 8));
        }
        temp_v0_2 = M2C_FIELD(arg0, u8 *, 0x167);
        if (temp_v0_2 == 0) {
            M2C_FIELD(arg0, s8 *, 5) = 0;
            M2C_FIELD(arg0, u8 *, 6) = 0U;
            return;
        }
        M2C_FIELD(arg0, u8 *, 0x167) = (u8) (temp_v0_2 - 1);
        return;
    case 2:
        g_TombaCutsceneControl = 0;
        M2C_FIELD(arg0, s8 *, 0x146) = 0;
        f_ClearTombaInteractionState(arg0);
        f_ResetTombaControlState(arg0);
        f_SetTombaAnimationIfChanged(arg0, 0xDF, 4);
        f_PlaySoundEffect(0x3A, 0, 0);
        M2C_FIELD(arg0, u16 *, 0x40) = 0x1EU;
        M2C_FIELD(arg0, u8 *, 6) = (u8) (M2C_FIELD(arg0, u8 *, 6) + 1);
        return;
    case 3:
        f_AdvanceActorSkeletalAnimation(arg0);
        f_UpdateTombaModelOrientationFromFacing(arg0);
        temp_v0_3 = M2C_FIELD(arg0, u16 *, 0x40) - 1;
        M2C_FIELD(arg0, u16 *, 0x40) = temp_v0_3;
        if ((temp_v0_3 << 0x10) == 0) {
            g_TombaCutsceneControl = 1;
            M2C_FIELD(arg0, s8 *, 4) = 4;
            M2C_FIELD(arg0, s8 *, 5) = 0x20;
            M2C_FIELD(arg0, u8 *, 6) = 0U;
            M2C_FIELD(arg0, s8 *, 7) = 0;
        }
        return;
    }
}

void func_8010CC34(u8 *a)
{
    u16 ang;

    switch (a[6]) {
    case 0:
        *(s16 *)(a + 0x58) = 0;
        g_TombaCutsceneControl_u8 = 0;
        a[6]++;
        f_SetTombaAnimationIfChanged(a, 2, 0);
    case 1:
        ang = g_TombaTargetYaw & 0xFFF;
        if ((*(s16 *)(a + 0x56) = f_StepWrappedAngleToward(ang, *(s16 *)(a + 0x56), 0x100)) == ang) {
            a[6]++;
            g_TombaCutsceneControl_u8 = 1;
        }
        break;
    case 2:
        break;
    }
    f_AdvanceActorSkeletalAnimation(a);
    func_8010C4C4(a);
    if (a[0x29] != 0) {
        if (*(s16 *)(a + 0x50) > 0x1400) {
            f_PlaySoundEffect(3, 0, 0);
        }
        *(s16 *)(a + 0x50) = 0;
        return;
    }
    *(s16 *)(a + 0x50) += 0x360;
    if (*(s16 *)(a + 0x50) > 0x3E00) {
        *(s16 *)(a + 0x50) = 0x3E00;
    }
    *(s32 *)(a + 0x30) += *(s16 *)(a + 0x50) << 8;
}

#define U_d0c0(p, o) (*(u16 *)((u8 *)(p) + (o)))
extern s16 D_1F80026C_s16;
extern s16 D_1F800270_s16;
extern s16 D_1F800272;
extern s16 D_1F800276;
#define H(p,o) (*(s16 *)((u8 *)(p) + (o)))
static inline s32 bebc_yaw(u8 *a, s32 x, s32 z) {
    return ratan2(H(a, 0x36) - z, x - H(a, 0x2E));
}
void func_8010CD70(u8 *a) {
    u8 *b = *(u8 **)(a + 0x10);
    s32 dx;
    s32 dz;
    register s32 t asm("$2");
    u8 *p2;

    switch (a[6]) {
    case 0:
        f_ResetTombaControlState(a);
        if (H(a, 0x152) == 0x1200) {
            f_BeginScriptedInteractionAudio(1, 1);
            f_SetTombaAnimationIfChanged(a, 2, 6);
            H(a, 0x7C) = bebc_yaw(a, H(b, 0x2E), H(b, 0x36)) & 0xFFF;
            a[6] = 5;
        } else if (H(a, 0x152) == 0x1400) {
            f_SetTombaAnimationIfChanged(a, 2, 6);
            H(a, 0x7C) = bebc_yaw(a, H(b, 0x2E), H(b, 0x36)) & 0xFFF;
            a[6] = 8;
            f_SetCameraMode(1);
        } else if (H(a, 0x152) == 0x1800) {
            f_SetTombaAnimationIfChanged(a, 2, 6);
            H(a, 0x7C) = bebc_yaw(a, H(b, 0x2E), H(b, 0x36)) & 0xFFF;
            a[6] = 0xA;
        } else if (g_GameState.area == 7 && H(a, 0x152) == 0x1000) {
            a[6] = 2;
        } else {
            if (H(a, 0x152) == 0x1500) {
                g_ScriptedInteractionMode = 2;
            }
            if (H(a, 0x152) == 0x1000) {
                s32 p = *(u16 *)&D_1F800272;
                s32 q = *(u16 *)&D_1F800276;
                H(a, 0x7A) = p;
                H(a, 0x7E) = q;
            } else {
                s32 p = *(u16 *)&D_1F80026C_s16;
                s32 q = *(u16 *)&D_1F800270_s16;
                H(a, 0x7A) = p;
                H(a, 0x7E) = q;
            }
            do {
                dx = H(b, 0x2E) + H(a, 0x7A) - H(a, 0x2E);
                dz = H(b, 0x36) - H(a, 0x7E) - H(a, 0x36);
                H(a, 0x7C) = ratan2(-dz, dx) & 0xFFF;
                dx = (dx << 8) / 16;
                dz = (dz << 8) / 16;
            } while (0);
             
            __asm__("" : "=r"(p2) : "0"(a));
            H(p2, 0x4E) = dx;
            H(p2, 0x52) = dz;
            H(p2, 0x40) = 0x10;
            p2[6]++;
            f_SetTombaAnimationIfChanged(p2, 4, 6);
        }
        break;
    case 1:
        f_AdvanceActorSkeletalAnimation(a);
        W(a, 0x2C) += H(a, 0x4E) << 8;
        W(a, 0x34) += H(a, 0x52) << 8;
        if ((s16)(H(a, 0x40) % 7) == 0) {
            f_PlaySoundEffect(0, 5, 0);
        }
        if (--H(a, 0x40) == 0) {
            goto inc;
        }
        break;
    case 2:
        f_AdvanceActorSkeletalAnimation(a);
        if (H(a, 0x152) == 0x1100) {
            if (b[3] < 0x64 && H(a, 0x36) > H(b, 0x36)) {
                t = (U_d0c0(b, 0x56) + 0x400) & 0xFFF;
            } else {
                t = (U_d0c0(b, 0x56) - 0x400) & 0xFFF;
            }
        } else if (H(a, 0x152) == 0x1500) {
            t = 0x400;
        } else if (g_GameState.area == 7 && H(a, 0x152) == 0x1000) {
            t = f_CalculateYawFromPositionToPoint(a + 0x2C, H(b, 0x2E), H(b, 0x36)) & 0xFFF;
        } else {
            t = (U_d0c0(b, 0x56) - 0x400) & 0xFFF;
        }
        b = (u8 *)t;
        H(a, 0x56) = f_StepWrappedAngleToward((s32)b, H(a, 0x56), 0x100);
        if (H(a, 0x56) == (s32)b) {
            if (H(a, 0x152) == 0x1000) {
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
        if (H(a, 0x152) == 0x1000) {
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
        H(a, 0x2E) = U_d0c0(b, 0x2E) + U_d0c0(a, 0x7A);
        H(a, 0x36) = U_d0c0(b, 0x36) - U_d0c0(a, 0x7E);
        break;
    case 5:
        f_AdvanceActorSkeletalAnimation(a);
        H(a, 0x56) = f_StepWrappedAngleToward(H(a, 0x7C), H(a, 0x56), 0x100);
        if (H(a, 0x56) == H(a, 0x7C)) {
            a[5] = 4;
            a[6] = 0;
        }
        break;
    case 6:
        f_SetTombaAnimationIfChanged(a, 2, 6);
        a[6]++;
        H(a, 0x7C) = bebc_yaw(a, H(b, 0x2E), H(b, 0x36)) & 0xFFF;
    case 7:
        H(a, 0x56) = f_StepWrappedAngleToward(H(a, 0x7C), H(a, 0x56), 0x100);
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
        H(a, 0x56) = f_StepWrappedAngleToward(H(a, 0x7C), H(a, 0x56), 0x100);
        if (H(a, 0x56) == H(a, 0x7C)) {
            H(a, 0x40) = 0x3C;
            a[6]++;
            b[0] = 3;
            b[4] = 2;
            b[5] = 2;
            b[6] = 0;
        }
        break;
    case 9:
        f_AdvanceActorSkeletalAnimation(a);
        if (--H(a, 0x40) == 0) {
            f_RestorePreviousCameraMode();
            f_ResetTombaControlState(a);
            a[5] = 0;
            a[6] = 0;
            a[7] = 0;
        }
        break;
    case 10:
        f_AdvanceActorSkeletalAnimation(a);
        H(a, 0x56) = f_StepWrappedAngleToward(H(a, 0x7C), H(a, 0x56), 0x100);
        if (H(a, 0x56) == H(a, 0x7C)) {
            a[5] = 0x1B;
            a[6] = 0;
            a[7] = 0;
        }
        break;
    }
}

void func_8010D3C4(u8 *a) {
    switch (a[6]) {
    case 0:
        H(a, 0x40) = 0x11;
        H(a, 0x44) = 0x1000;
        a[6]++;
        f_SetTombaAnimationIfChanged(a, 4, 0);
    case 1:
        func_8010C674(a, 1);
        f_AdvanceActorSkeletalAnimation(a);
        if (H(a, 0x40) % 7 == 0) {
            f_PlaySoundEffect(0, 5, 0);
        }
        if (--H(a, 0x40) == 0) {
            a[6]++;
        }
        break;
    case 2:
        a[5] = 0;
        a[6] = 0;
        a[7] = 0;
        f_SetTombaAnimationIfChanged(a, 2, 6);
        if (g_ScriptedInteractionMode == 1) {
            g_TombaCutsceneControl_u8 = 1;
        }
        break;
    case 5:
        H(a, 0x40) = 0x11;
        H(a, 0x44) = 0x800;
        a[6] = 1;
        f_SetTombaAnimationIfChanged(a, 4, 0);
        break;
    default:
        return;
    }
    a[0x29] = 0x81;
}

void func_8010D550(u8 *a)
{
    s32 r = f_AdvanceActorSkeletalAnimation(a);

    switch (a[6]) {
    case 0: {
        u8 *t;

        g_TombaCutsceneControl_u8 = 0;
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
                g_TombaCutsceneControl_u8 = g_ScriptedInteractionMode;
                a[5] = 0x22;
            } else {
                a[5] = 0x20;
            }
            a[6] = 0;
        }
        break;
    }
    func_8010C4C4(a);
    if (a[0x29] != 0) {
        if (*(s16 *)(a + 0x50) > 0x1400) {
            f_PlaySoundEffect(3, 0, 0);
        }
        *(s16 *)(a + 0x50) = 0;
        return;
    }
    *(s16 *)(a + 0x50) += 0x360;
    if (*(s16 *)(a + 0x50) > 0x3E00) {
        *(s16 *)(a + 0x50) = 0x3E00;
    }
    *(s32 *)(a + 0x30) += *(s16 *)(a + 0x50) << 8;
}

extern u8 g_MaxHp;
extern u8 g_StoredEquippedClothes;
extern u16 D_801FE0E0;
extern u8 g_DiscReadPending_s8Array;
extern s32 D_800ED014;
extern u32 g_CurrentAreaResourceOffsets[];
void func_8010D750(u8 *a) {
    s32 v[3];
    s16 dx; s16 dz;
    s32 f;
    u8 *e;
    s32 q;

    switch (a[6]) {
    case 0:
        f_AdvanceActorSkeletalAnimation(a);
        g_TombaCutsceneControl_u8 = 0;
        if (g_ScriptedInteractionMode == 1) {
            if (func_8010CF30(a) != 0) {
                a[6] = 2;
            } else {
                a[6] = 0xA;
            }
        } else {
            dz = 0x278B - U(a, 0x36);
            dx = 0x2215 - U(a, 0x2E);
            H(a, 0x7C) = ratan2(-dz, dx) & 0xFFF;
            q = dx << 8;
            if (q < 0) {
                q += 15;
            }
            q >>= 4;
            H(a, 0x52) = (dz << 8) / 16;
            H(a, 0x4E) = q;
            H(a, 0x40) = 0x10;
            f_SetTombaAnimationIfChanged(a, 4, 6);
            a[6]++;
        }
        break;
    case 1:
        f_AdvanceActorSkeletalAnimation(a);
        H(a, 0x56) = f_StepWrappedAngleToward(H(a, 0x7C), H(a, 0x56), 0x40);
        W(a, 0x2C) += H(a, 0x4E) << 8;
        W(a, 0x34) += H(a, 0x52) << 8;
        if (!(U(a, 0x40) & 3) && H(a, 0x2E) < 0x22C4) {
            H(v, 2) = H(a, 0x2E);
            H(v, 6) = U(a, 0x32) + U(a, 0x84);
            H(v, 10) = U(a, 0x36);
            f_SpawnTransientEffectAtFixedPosition(8, v, -0x50);
        }
        if (--H(a, 0x40) == 0) {
            a[6]++;
            f_SetTombaAnimationIfChanged(a, 2, 6);
        }
        break;
    case 2:
        f_AdvanceActorSkeletalAnimation(a);
        H(a, 0x56) = f_StepWrappedAngleToward(0, H(a, 0x56), 0x80);
        if (H(a, 0x56) == 0) {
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
        if (g_MaxHp == H(a, 0x16E)) {
            f = 1;
        } else {
            f_GrantPickupHealth(a, 0x10);
            if (!(U(a, 0x40) & 0xF)) {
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
            H(a, 0x40) = 0x14;
            a[6]++;
        }
        break;
    case 4:
        f_AdvanceActorSkeletalAnimation(a);
        if (--H(a, 0x40) == 0) {
            if (a[0x174] & 3) {
                f_ApplyTombaStatusCommand(a, 0xA);
                H(a, 0x40) = 0x1E;
            }
            a[6]++;
        }
        break;
    case 5:
        f_AdvanceActorSkeletalAnimation(a);
        if (H(a, 0x40) == 0) {
            if (a[0x174] & 4) {
                f_ApplyTombaStatusCommand(a, 7);
                H(a, 0x40) = 0x1E;
            }
            a[6]++;
        } else {
            H(a, 0x40)--;
        }
        break;
    case 6:
        f_AdvanceActorSkeletalAnimation(a);
        if (H(a, 0x40) == 0) {
            if (a[0x174] & 0x30) {
                f_ApplyTombaStatusCommand(a, 5);
                H(a, 0x40) = 0x1E;
            }
            a[6]++;
        } else {
            H(a, 0x40)--;
        }
        break;
    case 7:
        switch (a[7]) {
        case 0:
            if (H(a, 0x40) == 0) {
                if (U(a, 0x17E) & 0x200) {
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
                    H(a, 0x40) = 5;
                } else {
                    a[6]++;
                }
            } else {
                H(a, 0x40)--;
            }
            break;
        case 1:
            f_AdvanceActorSkeletalAnimation(a);
            if (H(a, 0x40) == 0) {
                a[1] = 0;
                a[7]++;
            } else {
                H(a, 0x40)--;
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
            s32 i = U(a, 0x17E) & 0xF;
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
        H(a, 0x56) = f_StepWrappedAngleToward(0x800, H(a, 0x56), 0x80);
        if (H(a, 0x56) == 0x800) {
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
        g_TombaCutsceneControl_u8 = 1;
    case 11:
        f_AdvanceActorSkeletalAnimation(a);
        break;
    }
}

extern u8 g_GoldenPowder;
extern u16 g_FrameCounter;
extern u16 D_1F800210;
extern u16 D_800BF812;
#define S16(p, o) (*(s16 *)((u8 *)(p) + (o)))
void func_8010DE18(u8 *a)
{
    u8 *t = *(u8 **)(a + 0x10);

    switch (a[4]) {
    case 0:
        g_WaterHeight = 0;
        S16(a, 0x54) = 0;
        a[4]++;
        if (S16(t, 0x17E) >= 0) {
            S16(a, 0x40) = 0x50;
            S16(a, 0x42) = 0x6E;
        } else {
            S16(a, 0x40) = 0x28;
            S16(a, 0x42) = 0x37;
        }
        S16(a, 0xE) = 0;
        break;
    case 1:
        if ((a[1] = t[1]) == 0) {
            break;
        }
        if (g_GoldenPowder != 0 && abs(S16(t, 0x44)) > 0xC00 && !(g_FrameCounter & 7)) {
            f_SpawnFlaggedTransientEffectAtFixedPosition(0x2C, t + 0x2C, -0x14);
        }
        if (S16(t, 0x17E) >= 0) {
            S16(a, 0x40) = 0x50;
            S16(a, 0x42) = 0x6E;
        } else {
            S16(a, 0x40) = 0x28;
            S16(a, 0x42) = 0x37;
        }
        *(s32 *)(a + 0x2C) = *(s32 *)(t + 0x2C);
        *(s32 *)(a + 0x30) = *(s32 *)(t + 0x30);
        *(s32 *)(a + 0x34) = *(s32 *)(t + 0x34);
        if (t[0x29] != 0) {
            S16(a, 0x48) = S16(t, 0x2E);
            S16(a, 0x4A) = S16(t, 0x32) + S16(t, 0x84);
            S16(a, 0x4C) = S16(t, 0x36);
            S16(a, 0x56) = S16(t, 0x140);
            S16(a, 0x58) = S16(t, 0x142);
        } else if (t[0x16B] == 8) {
            u16 x = S16(a, 0x2E);
            u16 z = S16(a, 0x36);
            u16 h;
            u16 g;

            S16(a, 0x48) = x;
            h = D_800BF812;
            g = D_1F800210;
            S16(a, 0x4C) = z;
            S16(a, 0x58) = 0;
            S16(a, 0x56) = g;
            S16(a, 0x4A) = h;
        } else if (g_WaterHeight != 0) {
            S16(a, 0x4A) = g_WaterHeight;
            S16(a, 0x48) = S16(a, 0x2E);
            S16(a, 0x4C) = S16(a, 0x36);
        } else {
            a[1] = 0;
        }
        if (a[1] != 0) {
            S16(a, 0x4E) = 0x80 - ((S16(a, 0x4A) - S16(t, 0x32) - 0x78) >> 2);
            if (S16(a, 0x4E) < 0) {
                S16(a, 0x4E) = 0;
                a[1] = 0;
            } else if (S16(a, 0x4E) > 0x80) {
                S16(a, 0x4E) = 0x80;
            }
            S16(a, 0x50) = 0x100 - ((S16(a, 0x4A) - S16(t, 0x32) - 0x78) >> 2);
            if (S16(a, 0x50) < 0) {
                S16(a, 0x50) = 0;
                a[1] = 0;
            } else if (S16(a, 0x50) > 0x100) {
                S16(a, 0x50) = 0x100;
            }
        }
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

typedef struct { u16 xl, xh, yl, yh, zl, zh; } Pos6;
#define S(p, o) (*(s16 *)((u8 *)(p) + (o)))
extern u16 g_ButtonsPressedThisFrame;
extern u16 g_AttackButton;
extern u16 g_ScriptedButtonsPressed;
extern u16 g_ScriptedButtonsHeld;
extern u8 D_800BF81E;
static inline s32 func_8010E3B8_jump(u8 *a) {
    s32 r;
    if (g_ButtonsPressedThisFrame & g_AttackButton) {
        r = func_8010BEF8(a);
        if (r != 0) {
            if (r == 1) {
                a[0] = 3;
                a[4] = 4;
                a[5] = 0x25;
                a[6] = 0;
                g_ScriptedButtonsPressed = 0;
                g_ScriptedButtonsHeld = 0;
            }
            return 1;
        }
    }
    return 0;
}
void func_8010E0F4(u8 *a) {
    Pos6 v;
    u8 *pos;
    u8 *q;
    s32 r;
    switch (a[6]) {
    case 0:
        S(a, 0x44) = 0;
        if (a[0x165] != 0) {
            f_SetTombaAnimationIfChanged(a, 0x11, 4);
        } else {
            f_SetTombaAnimationIfChanged(a, 2, 4);
        }
        S(a, 0x14E) = 0;
        a[7] = 0;
        a[6]++;
    case 1:
    case 2:
    case 3:
        func_8010C160(a);
        func_8010B760(a);
        func_8010C674(a, 0);
        if (!func_8010E3B8_jump(a)) {
            if (a[0x147] & 0x80) {
                if (g_ScriptedInteractionMode == 0) {
                    r = f_AdvanceActorSkeletalAnimation(a);
                    if (a[0x165] != 0) {
                        f_SetTombaAnimationIfChanged(a, 0x11, 2);
                    } else {
                        if (a[0x46] == 0x11) {
                            f_SetTombaAnimationIfChanged(a, 2, 2);
                        }
                        f_UpdateTombaIdleAnimationSequence(a, r);
                    }
                } else {
                    f_SetTombaAnimationIfChanged(a, 2, 4);
                    f_AdvanceActorSkeletalAnimation(a);
                }
            } else {
                a[5] = 1;
                a[6] = 0;
                f_UpdateTombaGroundMovementAnimation(a, 1);
                pos = a + 0x2C;
                v.xh = U(pos, 2);
                v.yh = U(pos, 6) + U(a, 0x84);
                v.zh = U(pos, 0xA);
                q = (u8 *)f_SpawnTransientEffectAtFixedPosition(0x35, &v, -0x5A);
                if (q != 0) {
                    q[0x28] |= 0x80;
                }
            }
        }
        break;
    }
    func_8010C4C4(a);
    if (a[0x29] != 0) {
        if (S(a, 0x50) > 0x1400) {
            f_PlaySoundEffect(3, 0, 0);
        }
        S(a, 0x50) = 0;
    } else {
        S(a, 0x50) += 0x360;
        if (S(a, 0x50) > 0x3E00) {
            S(a, 0x50) = 0x3E00;
        }
        *(s32 *)(a + 0x30) += S(a, 0x50) << 8;
    }
    if (a[5] == 0) {
        D_800BF81E = 1;
    }
}

#define S(p, o) (*(s16 *)((u8 *)(p) + (o)))
void func_8010E3B8(u8 *a) {
    Pos6 v;
    u8 *pos;
    u8 *q;
    switch (a[6]) {
    case 0:
        S(a, 0x40) = 7;
        S(a, 0x42) = 0;
        a[7] = 0;
        a[6]++;
    case 1:
        func_8010C160(a);
        func_8010B760(a);
        f_UpdateTombaGroundMovementAnimation(a, 0);
        func_8010C674(a, 0);
        f_AdvanceActorSkeletalAnimation(a);
        if (!func_8010E3B8_jump(a)) {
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
        if (a[0x149] == 4 && (g_FrameCounter & 3)) {
            pos = a + 0x2C;
            v.xh = U(pos, 2);
            v.yh = U(pos, 6) + U(a, 0x84);
            v.zh = U(pos, 0xA);
            q = (u8 *)f_SpawnTransientEffectAtFixedPosition(0x35, &v, -0x5A);
            if (q != 0) {
                q[0x28] |= 0x80;
            }
        }
        func_8010BD54(a);
        func_8010C4C4(a);
        if (a[0x29] != 0) {
            if (S(a, 0x50) > 0x1400) {
                f_PlaySoundEffect(3, 0, 0);
            }
            S(a, 0x50) = 0;
        } else {
            S(a, 0x50) += 0x360;
            if (S(a, 0x50) > 0x3E00) {
                S(a, 0x50) = 0x3E00;
            }
            *(s32 *)(a + 0x30) += S(a, 0x50) << 8;
        }
        if (a[5] == 1) {
            D_800BF81E = 1;
        }
        break;
    }
}

void func_8010E60C(u8 *a)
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

typedef struct { u16 acc, b, max, dec; } Spd0K;
extern Spd0K D_801186C8[];
extern Spd0K D_801186D8[];
extern u8 g_EventAnnoyingMushroom;
s16 f_StepWrappedAngleToward();
void func_8010E7EC(u8 *a)
{
    Spd0K *e;
    u16 dec, acc, b, max, dec2;
    s32 ang;
    u8 f;
    s32 four;
    u16 ang2;

    if (g_EventAnnoyingMushroom == 0xFF) {
        e = &D_801186C8[B8(0x5E)];
    } else {
        e = &D_801186D8[B8(0x5E)];
    }
    dec = e->dec;
    acc = e->acc;
    b = e->b;
    max = e->max;
    dec2 = dec - 0x240;
    if (B8(0x5E) != 0) {
        B8(0x14B) = 3;
        B8(0x147) &= 0x7F;
        if (--I16(0x40) == 0) {
            B8(0x5E) = 0;
            f_QueueResourceMessage(0x68, 0x41);
            W16(0x44) = D_801186C8[B8(0x5E)].max;
        }
    }
    switch ((s8)B8(0x14B)) {
    case 0:
    case 1:
        I16(0x15E) = 0x1400;
        break;
    case 2:
        I16(0x15E) = 0x2800;
        break;
    case 3:
    default:
        W16(0x15E) = e->max;
        break;
    }
    f = B8(0x147);
    if (f & 0x80) {
        W16(0x44) -= dec;
        if (I16(0x44) <= 0) {
            W16(0x44) = 0;
            B8(0x149) = 2;
        }
        W16(0x140) = W16(0x56);
        return;
    }
    ang = (((f & 0x7F) << 5) - g_CameraYaw + 0x1000) & 0xFFF;
    ang2 = ang;
    if ((u32)(((ang - W16(0x56)) & 0xFFF) - 0x601) < 0x3FF) {
        four = 4;
        if (B8(0x149) == four) {
            W16(0x44) -= dec;
            if (I16(0x44) <= 0) {
                W16(0x44) = max;
                B8(0x149) = 0;
                W16(0x140) = W16(0x56);
                return;
            }
            I16(0x56) = f_StepWrappedAngleToward(ang, I16(0x56), 0x80);
            return;
        }
        if (I16(0x44) >= (s16)max * 3 / 4) {
            f_PlaySoundEffect(0x81, 0, 0);
            B8(0x149) = four;
            W16(0x44) -= dec;
            W16(0x140) = W16(0x56);
            return;
        }
        W16(0x44) -= b;
        if (I16(0x44) < 0) {
            W16(0x44) = 0;
        }
        W16(0x140) = I16(0x56) = f_StepWrappedAngleToward(ang, I16(0x56), 0x30);
    } else {
        if (B8(0x149) == 2) {
            B8(0x149) = 0;
            W16(0x44) += acc;
            W16(0x140) = I16(0x56) = f_StepWrappedAngleToward(ang, I16(0x56), 0x20);
        } else if (B8(0x149) == 4) {
            W16(0x44) -= dec;
            if (I16(0x44) <= 0) {
                W16(0x44) = max;
                B8(0x149) = 0;
                W16(0x140) = W16(0x56);
                return;
            }
            I16(0x56) = f_StepWrappedAngleToward(ang, I16(0x56), 0x80);
        } else {
            if (I16(0x44) < (s16)acc) {
                W16(0x44) = acc;
            } else if (I16(0x15E) < I16(0x44)) {
                W16(0x44) -= dec2;
                if (I16(0x44) < I16(0x15E)) {
                    W16(0x44) = I16(0x15E);
                }
            } else {
                W16(0x44) += b;
                if (I16(0x15E) < I16(0x44)) {
                    W16(0x44) = I16(0x15E);
                }
            }
            B8(0x149) = 0;
            W16(0x140) = I16(0x56) = f_StepWrappedAngleToward(ang2, I16(0x56), 0x30);
        }
    }
}

typedef struct { u8 pad[0x2E]; u16 f2E; u8 pad30[6]; u16 f36; } ActEB6C;
#define S(p, o) (*(s16 *)((u8 *)(p) + (o)))
extern u16 D_1F80026C;
extern u16 D_1F800270;
extern u8 D_800BFA53;
void func_8010EB6C(u8 *a) {
    u8 *g;
    s32 k;
    D_1F80026C = U(a, 0x2E);
    D_1F800270 = U(a, 0x36);
    k = a[6];
    switch (k) {
    case 0:
        a[0x5E] = 0;
        f_SetTombaAnimationIfChanged(a, 0xE7, 4);
        S(a, 0x40) = 0x5A;
        U(a, 0x140) = U(a, 0x56);
        g = (u8 *)&g_GameState;
        if (g[1] == 5) {
            a[6] = 2;
            S(a, 0x44) = 0;
            g[0x1E3] = 1;
        } else {
            a[6]++;
        }
        break;
    case 1:
        f_AdvanceActorSkeletalAnimation(a);
        S(a, 0x44) = 0x1400;
        U(a, 0x36) += 0x14;
        if (--S(a, 0x40) == 0) {
            S(a, 0x44) = 0;
            a[6]++;
            D_800BFA53 = 1;
        }
        break;
    case 2:
        f_AdvanceActorSkeletalAnimation(a);
        if (D_800BF85C != 2) {
            a[0x5E] = 0;
            a[0x14B] = 0;
            a[0x147] |= 0x80;
        } else {
            func_8010C160(a);
        }
        func_8010E7EC(a);
        func_8010C674(a, 1);
        if (S(a, 0x44) > 0x1400) {
            f_SetTombaAnimationIfChanged(a, 0xE8, 4);
        } else {
            f_SetTombaAnimationIfChanged(a, 0xE7, 4);
        }
        if (S(a, 0x44) != 0 && !(g_FrameCounter & 7)) {
            f_PlaySoundEffect(0x80, 0, 0);
        }
        break;
    }
    D_1F80026C = ((ActEB6C *)a)->f2E - D_1F80026C;
    D_1F800270 = ((ActEB6C *)a)->f36 - D_1F800270;
}

extern u16 g_DashButton;
extern s16 g_ScriptedButtonsPressed_s16;
extern s16 g_ScriptedButtonsHeld_s16;
void func_8010ED6C(u8 *a) {
    u8 *o;
    if ((g_ButtonsHeld & g_DashButton) || (a[0x174] & 0x30)) {
        a[0x165] = 1;
    } else {
        a[0x165] = 0;
    }
    switch (a[5]) {
    case 0x0:
        func_8010E0F4(a);
        if (g_ScriptedInteractionMode != 0 && a[5] == 0) {
            a[0] = 3;
            g_TombaCutsceneControl = 1;
            a[4] = 4;
            g_ScriptedButtonsPressed_s16 = 0;
            g_ScriptedButtonsHeld_s16 = 0;
        }
        break;
    case 0x1:
        func_8010E3B8(a);
        break;
    case 0x2:
        func_8010EB6C(a);
        break;
    case 0x4:
        o = *(u8 **)(a + 0x10);
        switch (a[6]) {
        case 0:
            o[0x2B] = 1;
            a[6]++;
        case 1:
            f_AdvanceActorSkeletalAnimation(a);
            if (g_ScriptedInteractionMode == 0) {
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
    case 0x11:
        f_UpdateTombaEquipmentChangeAction(a);
        break;
    case 0x12:
        func_8010E60C(a);
        if (g_ScriptedInteractionMode != 0) {
            a[0] = 3;
            a[4] = 4;
            g_ScriptedButtonsPressed_s16 = 0;
            g_ScriptedButtonsHeld_s16 = 0;
        }
        break;
    case 0x38:
        func_8010C7D4(a);
        break;
    case 0x39:
        func_8010C9D8(a);
        break;
    case 0x3A:
        f_UpdateTombaClothesTransformationAction(a);
        break;
    case 0x1B:
        f_UpdateTombaEvilPigRobePower(a);
        break;
    case 0x1F:
        func_8010CD70(a);
        break;
    case 0x29:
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
static inline void inl_8010F948(u8 *a)
{
    u8 *o = *(u8 **)(a + 0x10);

    switch (a[6]) {
    case 0:
        o[0x2B] = 1;
        a[6]++;
    case 1:
        f_AdvanceActorSkeletalAnimation(a);
        if (g_ScriptedInteractionMode == 0) {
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
void func_8010EF80(u8 *a) {
    s32 k;

    switch (a[5]) {
    case 0x0:
        func_8010E0F4(a);
        break;
    case 0x1:
        func_8010E3B8(a);
        return;
    case 0x2:
        func_8010EB6C(a);
        return;
    case 0x4:
        inl_8010F948(a);
        return;
    case 0x11:
        f_UpdateTombaEquipmentChangeAction(a);
        return;
    case 0x12:
        func_8010E60C(a);
        break;
    case 0x38:
        func_8010C7D4(a);
        return;
    case 0x39:
        func_8010C9D8(a);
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
        goto set20;
    case 0x1E:
        func_8010CC34(a);
        break;
    case 0x1F:
        func_8010CD70(a);
        break;
    case 0x20:
        switch (a[6]) {
        case 0:
            f_SetTombaAnimationIfChanged(a, 2, 6);
            a[6]++;
        case 1:
            g_TombaCutsceneControl_u8 = 0;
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
            g_TombaCutsceneControl_u8 = 1;
            break;
        }
        break;
    case 0x22:
        switch (a[6]) {
        case 0:
            g_TombaCutsceneControl_u8 = 0;
            a[6]++;
        case 1:
            if (f_AdvanceActorSkeletalAnimation(a) == 1) {
                g_TombaCutsceneControl_u8 = 1;
            }
            if ((s32)D_1F800184 == 1) {
            zero:
                H(a, 0x50) = 0;
                H(a, 0x4A) = 0;
            } else {
            fall:
                func_8010C4C4(a);
                if (a[0x29] == 0) {
                    goto add;
                }
            land:
                if (H(a, 0x50) > 0x1400) {
                    f_PlaySoundEffect(3, 0, 0);
                }
                H(a, 0x50) = 0;
            }
            break;
        }
        break;
    case 0x23:
        H(a, 0x58) = 0;
        g_TombaCutsceneControl_u8 = 0;
        a[5] = 0x1E;
        a[6]++;
        func_8010CC34(a);
        return;
    case 0x24:
        func_8010D3C4(a);
        return;
    case 0x25:
        func_8010D550(a);
        return;
    case 0x26:
        switch (a[6]) {
        case 0:
            g_TombaCutsceneControl_u8 = 0;
            a[6]++;
        case 1:
            if (f_AdvanceActorSkeletalAnimation(a) == 1) {
                f_SetTombaAnimationIfChanged(a, 2, 4);
                g_TombaCutsceneControl_u8 = 1;
            }
            if ((s32)D_1F800184 == 1) {
                goto zero;
            }
            func_8010C4C4(a);
            if (a[0x29] == 0) {
                goto add;
            }
            __asm__ volatile("");  
            goto land;
        }
        break;
    case 0x27:
        f_AdvanceActorSkeletalAnimation(a);
        if (H(a, 0x44) == 0) {
            k = 2;
        } else {
            k = 4;
            if ((u16)(g_FrameCounter % 7) == 0) {
                f_PlaySoundEffect(0, 5, 0);
            }
        }
        f_SetTombaAnimationIfChanged(a, k, 2);
        goto fall;
    add:
        H(a, 0x50) += 0x360;
        if (H(a, 0x50) > 0x3E00) {
            H(a, 0x50) = 0x3E00;
        }
        W(a, 0x30) += H(a, 0x50) << 8;
        break;
    case 0x28:
        f_AdvanceActorSkeletalAnimation(a);
        if (g_GameplayPhase == 5 && a[6] == 0) {
            if (g_GameState.area == 7) {
                H(a, 0x32) += 0xA;
            }
            if (func_8010C4C4(a) != 0) {
                a[6]++;
                D_800E7EFE = 1;
            }
        }
        break;
    case 0x29:
        break;
    default:
        return;
    }
    if (g_ScriptedInteractionMode == 0) {
    set20:
        a[5] = 0x20;
        a[6] = 0;
    }
}

extern s16 D_1F800240;
void func_8010DE18(u8 *a);
u8 *func_80109788(void);
/* Initializes the A0K player actor and enables miniature Tomba form. Ordinary village subareas install
 * movement and a linked shadow; minigame subareas initialize the Berry Nuts transition state and spawn the
 * linked miniature-avatar actor. */
void f_InitializeTinyTombaVillagePlayer(u8 *a)
{
    u8 *g;
    u8 *q;
    u8 n;

    a[1] = 1;
    *(s16 *)(a + 0x56) = 0xC00;
    *(s16 *)(a + 0x140) = 0xC00;
    g = (u8 *)&g_GameState;
    *(s16 *)(a + 0x6A) = 0;
    *(s16 *)(a + 0x58) = 0;
    *(s16 *)(a + 0x172) = 0;
    n = g[1];
    if (n < 4) {
        ((void (*)(u8 *))func_80109788)(a);
        q = f_SpawnLinkedActorShadow(a);
        if (q != NULL) {
            *(void **)(q + 0x1C) = func_8010DE18;
        }
        f_SetTombaAnimationIfChanged(a, 2, 0);
    } else {
        g_ScriptedInteractionMode = 2;
        if (n == 4) {
            D_1F800240 = 0x320;
            g[0x1E3] = 0;
        } else {
            D_1F800240 = 0;
            g[0x1E3] = 2;
        }
        *(s16 *)(a + 0x15E) = 0x3C00;
        *(void **)(a + 0x10) = f_SpawnTinyTombaVillageAvatarActor(a);
        a[5] = 2;
        a[6] = 0;
        a[7] = 0;
    }
    D_1F8001C6 = 0;
    f_SetTombaMiniatureForm(a, 0);
    *(s16 *)(a + 0x32) += 0x46;
}

/* A0K player lifecycle wrapper. It preserves the real controller state, suppresses input during menus and
 * letterbox sequences, dispatches ordinary or scripted Tiny Tomba action handling, runs the shared player
 * update, and restores the controller globals. */
void f_UpdateTinyTombaVillagePlayer(u8 *a) {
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
        func_8010ED6C(a);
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
        func_8010EF80(a);
        func_800597AC(a);
        g_ButtonsPressedThisFrame = held;
        g_ButtonsHeld = pad;
        break;
    }
}

void func_8010F7B0(s16 *a, s16 m)
{
    if (a[1] < m + 0x16A8) {
        a[1] = m + 0x16A8;
    } else if (0x6658 - m < a[1]) {
        a[1] = 0x6658 - m;
    }
    if (a[5] < m + 0x16A8) {
        a[5] = m + 0x16A8;
    } else if (0x6658 - m < a[5]) {
        a[5] = 0x6658 - m;
    }
}

void func_8010F830(u8 *a)
{
    u8 *o = *(u8 **)(a + 0x10);

    switch (a[6]) {
    case 0:
        o[0x2B] = 1;
        a[6]++;
    case 1:
        f_AdvanceActorSkeletalAnimation(a);
        if (g_ScriptedInteractionMode == 0) {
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

typedef struct { u8 a; u8 b; s16 c; s32 pad; } QHud;
typedef struct { s16 x; s16 y; s32 z; s32 pad[8]; } RHud;
extern s32 D_800BF858;
extern u16 g_BerryNutsRecentScore;
extern s8 *g_FileTable[];
extern void *D_80017334[];
extern void *D_8011FC44;
extern void *D_80017768[];
extern u16 D_801187B0[];
extern u8 D_801187C0[];
/* Draws the Berry Nuts HUD from the 0x708-tick countdown and the recent score. The timer is rendered as five
 * digits/fields and the score as a zero-suppressed three-digit value. The true function begins at 0x8010F8CC;
 * the previous 0x8010F918 entry omitted 19 setup instructions. */
void f_DrawBerryNutsTimerAndScoreHud(void) {
    QHud q;
    RHud r;
    s32 d[5];
    s32 i;
    s32 t;
    s8 *tex;
    void *spr;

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
        s32 k;
        r.x = D_801187B0[i];
        k = D_801187C0[d[i]];
        f_DrawPackedUiSpriteFrame(&r, D_80017334[k], g_FileTable[0], &q);
    }
    q.c = 0;
    r.x = D_801187B0[5];
    f_DrawPackedUiSpriteFrame(&r, D_80017768[0], g_FileTable[0], &q);
    r.x = D_801187B0[6];
    f_DrawPackedUiSpriteFrame(&r, D_80017768[-1], g_FileTable[0], &q);
    q.b = 0;
    q.a = 0;
    q.c = 0;
    r.z = 0;
    r.y = 0x10;
    spr = D_8011FC44;
    r.x = 0x80;
    f_DrawPackedUiSpriteFrame(&r, spr, g_FileTable[10], &q);
    q.c = 0x289E;
    r.x += 0x10;
    f_DrawPackedUiSpriteFrame(&r, D_80017768[-2], g_FileTable[0], &q);
    t = g_BerryNutsRecentScore;
    d[0] = t / 100;
    t %= 100;
    d[1] = t / 10;
    t %= 10;
    d[2] = t;
    for (i = 0; i < 3; i++) {
        r.x += 0x10;
        if (i == 0) {
            if (d[0] == 0) continue;
        } else if (i == 1 && d[0] == 0 && d[1] == 0) continue;
        f_DrawPackedUiSpriteFrame(&r, (D_80017768 - 269)[D_801187C0[d[i]]], g_FileTable[0], &q);
    }
}

extern u8 D_8011FC38[];
/* Draws every Berry Nuts field entry whose bit is visible and not collected. It copies the entry's XYZ
 * coordinates, selects sprite sequence 2 or 4 from entry byte 0, and renders the sprite with fixed scale and
 * tint state. */
void f_DrawActiveBerryNutsFieldEntries(u8 *a)
{
    u8 *st = a + 0x60;
    u8 *e = *(u8 **)(st + 0xC);
    s32 i;
    s32 bit;
    s8 **g;

    for (i = 0; i < H(st, 0xA); i++, e += 0x10) {
        bit = 1 << i;
        if ((W(st, 0x10) & bit) && !(W(st, 0x14) & bit)) {
            W(a, 0x2C) = H(e, 4) << 16;
            W(a, 0x30) = H(e, 6) << 16;
            W(a, 0x34) = H(e, 8) << 16;
            a[0xB] = 0x11;
            H(a, 0x7A) = 0x1300;
            H(a, 0x7C) = 0x1300;
            H(a, 0x7E) = 0x1300;
            a[0x47] = 0;
            H(a, 0x5A) = 0;
            a[0xD] = 2;
            W(a, 0x18) = 0x2C808080;
            func_801160A4(H(e, 4), H(e, 6), H(e, 8), a + 0x18);
            H(a, 0x5C) = 0;
            g = g_FileTable;
            W(a, 0x3C) = (s32)g[10];
            if (e[3] == 0) {
                f_StartActorTimedFrameSequence(a, D_8011FC38, 2);
            } else {
                f_StartActorTimedFrameSequence(a, D_8011FC38, 4);
            }
            f_DrawActorSpritePartsWithZRotation(a);
        }
    }
}

extern u16 g_ScratchVectorA_u16Array[];
extern s32 g_ScratchVectorOut[];
/* Tests one field-entry coordinate against the cached A0K camera origin and direction. Entries must be
 * between 0x200 and 0x1200 horizontal units away and pass the forward dot-product cone test. */
s32 f_IsBerryNutsFieldEntryInViewCone(u8 *e)
{
    s16 dx, dy, dz;
    s32 d;
    s32 k;
    u16 len;

    dx = U(e, 4) - g_ScratchVectorA_u16Array[0];
    dy = U(e, 6) - g_ScratchVectorA_u16Array[1];
    dz = U(e, 8) - g_ScratchVectorA_u16Array[2];
    d = f_ApproximateVectorLength2D(dx, dz);
    if (d <= 0x1200) {
        if (d >= 0x200) {
            d = f_IntegerSquareRootRounded(dx * dx + dy * dy + dz * dz);
            k = g_ScratchVectorOut[0] * dx + g_ScratchVectorOut[1] * dy + g_ScratchVectorOut[2] * dz;
            d &= 0xFFFF;
            return k >= (d << 2) * 0x368;
        }
    }
    return 0;
}

typedef struct { s16 h[16]; } CamT;
extern u8 *D_801187CC[];
extern CamT g_Camera_CamT;
static inline s32 chk(u8 *e, s32 i, u8 *q)
{
    if (e[0] == 0xFF) {
        return -1;
    }
    {
        s32 m = 1 << i;
        return (*(s32 *)(q + 0x14) & m) == 0;
    }
}
/* Lifecycle for a Berry Nuts field table. It selects the table by actor variant, rebuilds the visible-entry
 * bit mask from camera-cone tests while preserving collected bits, counts records through the 0xFF sentinel,
 * and queues the actor for class-5 rendering when any entry is visible. */
void f_UpdateBerryNutsFieldActor(u8 *a)
{
    u8 *q = a + 0x60;
    u8 *e;
    s32 i;
    s32 r;

    switch (a[4]) {
    case 0:
        a[4] = 1;
        a[0] = 1;
        *(u8 **)(q + 0xC) = D_801187CC[a[3]];
        *(s32 *)(q + 0x14) = 0;
    case 1:
        i = 0;
        g_ScratchVectorA[0] = (u16)g_Camera_CamT.h[1];
        g_ScratchVectorA[1] = (u16)g_Camera_CamT.h[3];
        g_ScratchVectorA[2] = (u16)g_Camera_CamT.h[5];
        g_ScratchVectorOut[0] = g_Camera_CamT.h[12];
        g_ScratchVectorOut[1] = g_Camera_CamT.h[13];
        g_ScratchVectorOut[2] = g_Camera_CamT.h[14];
        e = *(u8 **)(q + 0xC);
        *(s32 *)(q + 0x10) = 0;
        for (;;) {
            u8 *q2 = a + 0x60;
            r = chk(e, i, q2);
            if (r < 0) break;
            if (r != 0 && f_IsBerryNutsFieldEntryInViewCone(e)) {
                *(s32 *)(q + 0x10) |= 1 << i;
            }
            __asm__ volatile("");
            i++;
            e += 0x10;
        }
        *(s16 *)(q + 0xA) = i;
        if (*(s32 *)(q + 0x10) != 0) {
            a[0xB] = 0x1F;
            a[1] = 1;
            f_QueueClass5ActorForRender(a);
        }
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

s32 func_801100B4(u8 *a, u8 *b, s32 bit)
{
    u8 *q = a + 0x60;

    if (b[0] == 0xFF) {
        return -1;
    }
    return (*(u32 *)(q + 0x14) & (1 << bit)) == 0;
}

typedef struct {
    s16 pad0;
    s16 x;
    s16 pad4;
    s16 y;
    s16 pad8;
    s16 z;
} HiPos;
/* Resolves contact with one Berry Nuts field entry. Kind zero forwards the entry coordinates to
 * f_IncrementBerryNutsScore and plays the collection sound; nonzero kinds play the alternate feedback sound
 * without increasing score. */
void f_ResolveBerryNutsFieldEntryContact(void *a, u8 *b)
{
    HiPos p;

    if (b[3] == 0) {
        p.x = *(u16 *)(b + 4);
        p.y = *(u16 *)(b + 6);
        p.z = *(u16 *)(b + 8);
        f_IncrementBerryNutsScore(&p);
        f_PlaySoundEffect(0x11, 0x13, 0);
    } else {
        f_PlaySoundEffect(0x82, 0, 0);
    }
}

#define H(p, o) (*(s16 *)((u8 *)(p) + (o)))
#define M(a) (*(u8 **)((a) + 0xC0))
extern s16 D_8011C758[];
extern s16 D_8011C764[];
extern u32 D_8011C770[];
extern u8 g_EventAdventurersChest;
extern u32 g_TotalAP;
extern u8 D_8004C930[];
static inline void init(u8 *p, s16 v)
{
    H(p, 0x58) = 0;
    H(p, 0x56) = v;
    f_UpdateActorUnscaledModelTransforms(p);
}
void func_8011014C(u8 *a)
{
    PosV v;
    u8 *p;
    u8 *g;

    switch (a[4]) {
    case 0:
        if (f_InitializeSinglePartActorModel(a, 1, 0x18) != 0) {
            break;
        }
        H(a, 0x80) = 0xA0;
        H(a, 0x82) = 0x140;
        H(a, 0x84) = 0x15E;
        H(a, 0x86) = 0x15E;
        a[0] = 1;
        a[0x2B] = 0;
        H(a, 0x54) = 0;
        a[4]++;
        init(a, D_8011C758[a[3]]);
        break;
    case 1:
        f_TestAndQueueActorForRender(a);
        switch (a[5]) {
        case 0x63:
            a[0] = 1;
            a[5] = 0;
        case 0:
            if (a[0x2B] != 1) {
                break;
            }
            if ((*(u8 **)(a + 0x14) = f_SpawnResidentMessageActor(D_8011C764[a[3]], 0)) == NULL) {
                break;
            }
            if (g_EventAdventurersChest == 0) {
                a[5]++;
                f_StartEvent(0x39);
            } else {
                a[5] += 2;
            }
            break;
        case 1:
            if (f_IsEventPresentationComplete() == 0) {
                break;
            }
            goto inc;
        case 2:
            if (g_ButtonsPressedThisFrame & g_AttackButton) {
                a[5] = 3;
            }
            break;
        case 3:
            {
                u8 *q = *(u8 **)(a + 0x14);
                if (q[4] < 2) {
                    q[4] = 2;
                    *(u8 **)(a + 0x14) = NULL;
                }
            }
            if (g_TotalAP < D_8011C770[a[3]]) {
                a[0] = 2;
                a[5] = 0x63;
                f_EndScriptedInteractionAudio();
                break;
            }
            p = f_AllocateActor(a, 0, 5, 4);
            if (p != NULL) {
                *(void **)(p + 0x1C) = D_8004C930;
                H(p, 0x2E) = H(a, 0x2E);
                H(p, 0x32) = H(a, 0x32) - H(a, 0x84) / 2;
                H(p, 0x36) = H(a, 0x36);
                p[3] = a[3] + 0x2B;
                p[0x28] |= 0x80;
            }
            *(u8 **)(a + 0x14) = p;
            if (p == NULL) {
                break;
            }
        inc:
            a[5]++;
            break;
        case 4:
            if ((*(u8 **)(a + 0x14))[4] < 2) {
                break;
            }
            a[0] = 2;
            f_EndScriptedInteractionAudio();
            a[4] = 3;
            v.x = H(a, 0x2E);
            v.y = H(a, 0x32) - H(a, 0x84) / 2;
            v.z = H(a, 0x36);
            f_SpawnEffectTemplateInstances(*(void **)(M(a) + 0x40), &v, 0x800, 0x18);
            f_PlaySoundEffect(0xC, 0, 0);
            f_SpawnEffectTemplateInstances(*(void **)(M(a) + 0x40), &v, 0x800, 8);
            f_PlaySoundEffect(0xC, 0, 0);
            f_UpdateEvent(0x39);
            g = (u8 *)&g_GameState;
            g[0x1B3] |= 1 << a[3];
            if (g[0x7E] == 0) {
                f_StartEvent(0x3A);
                break;
            }
            if (g[0x1B3] == 0x1F) {
                f_UpdateEvent(0x3A);
            }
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

extern s8 g_SceneState_s8Array[];
typedef struct { u8 pad[0x104]; u8 *s[6]; } TrolleyMenuText;
extern TrolleyMenuText D_800A2854;
typedef struct { s16 x, y, w, h; } TrolleyMenuRect;
/* Handles the three-choice Berry Nuts pause menu (Continue, Restart, and exit), including cursor input, text
 * layout, and selection return value. */
s32 f_UpdateBerryNutsPauseMenu(void) {
    u8 *strs[4];
    s32 ys[4];
    s32 xs[4];
    TrolleyMenuRect r;
    s32 i;
    s32 m;
    u8 sel;

    if (g_ButtonsPressedThisFrame & 0x4000) {
        return *(u8 *)g_SceneState_s8Array + 1;
    }
    if (g_ButtonsPressedThisFrame & 0x1000) {
        return 1;
    }
    if (g_ButtonsPressedThisFrame & 0x40) {
        if (*(u8 *)g_SceneState_s8Array < 2) {
            *(u8 *)g_SceneState_s8Array = *(u8 *)g_SceneState_s8Array + 1;
            f_PlaySoundEffect(0x15, 0, 0);
        }
    } else if (g_ButtonsPressedThisFrame & 0x10) {
        if (*(u8 *)g_SceneState_s8Array != 0) {
            *(u8 *)g_SceneState_s8Array = *(u8 *)g_SceneState_s8Array - 1;
            f_PlaySoundEffect(0x15, 0, 0);
        }
    }
    ys[0] = 0x50;
    ys[1] = 0x64;
    ys[2] = 0x78;
    strs[0] = D_800A2854.s[0x19];
    strs[1] = D_800A2854.s[0x1A];
    strs[2] = D_800A2854.s[0x1B];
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
    func_8005019C(&r, 0, 1, 1);
    return 0;
}

/* Handles the two-choice Berry Nuts retry prompt, including cursor input, centered text, and the selected
 * retry/exit result. */
s32 f_UpdateBerryNutsRetryMenu(void) {
    u8 *strs[4];
    s32 ys[4];
    s32 xs[4];
    TrolleyMenuRect r;
    s32 i;
    s32 k;
    u8 sel;

    if (g_ButtonsPressedThisFrame & 0x4000) {
        return *(u8 *)g_SceneState_s8Array + 1;
    }
    if (g_ButtonsPressedThisFrame & 0x40) {
        if (*(u8 *)g_SceneState_s8Array == 0) {
            *(u8 *)g_SceneState_s8Array = *(u8 *)g_SceneState_s8Array + 1;
            f_PlaySoundEffect(0x15, 0, 0);
        }
    } else if (g_ButtonsPressedThisFrame & 0x10) {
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
    func_8005019C(&r, 0, 1, 1);
    return 0;
}

extern u8 *g_CurrentCooperativeWorker;
extern u8 D_1F800136;
extern u8 g_MinigameMenu;
void func_80110938(void)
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
        r = f_UpdateBerryNutsPauseMenu();
        if (r == 0) {
            break;
        }
        if (r == 2) {
            g_ScriptedInteractionMode = 2;
            g_SceneState[7] = 2;
            g_SceneState[5] = 3;
            g_SceneState[0x31] = 0;
            st = (u8 *)&g_GameState;
            st[1] = 5;
            *(s16 *)(st + 0x1B6) = 0;
        } else if (r == 3) {
            g_ScriptedInteractionMode = 2;
            g_SceneState[0x31] = 3;
            g_SceneState[7] = 2;
            g_SceneState[5] = 0;
            *(s16 *)(g_SceneState + 0x32) = 0x1403;
            g_MinigameMenu = 2;
        }
        g_CurrentCooperativeWorker[0x6B] = 0;
        D_1F800136 = 0;
        *(u16 *)(g_CurrentCooperativeWorker + 0x50) = 0;
        break;
    }
}

extern u8 g_AreaSection;
void f_UpdateTinyTombaVillageAvatarActor();
/* Requests the local Berry Nuts minigame restart by restoring the area handoff state without a destination
 * warp. */
void f_RestartBerryNutsMinigame(void)
{
    u8 *s;

    g_ScriptedInteractionMode = 2;
    s = g_SceneState;
    s[7] = 2;
    s[5] = 3;
    s[0x31] = 0;
    g_AreaSection = 5;
}

/* Leaves the Berry Nuts minigame through destination 0x1403. */
void f_ExitBerryNutsMinigame(void)
{
    u8 *s;

    g_ScriptedInteractionMode = 2;
    s = g_SceneState;
    s[7] = 2;
    s[0x31] = 3;
    s[5] = 0;
    *(s16 *)(s + 0x32) = 0x1403;
}

void f_UpdateTinyMouseVillageRewardActor();
extern s32 D_800BF854;
/* Increments the current Berry Nuts score up to 999, updates the persisted top score, marks save data dirty,
 * and requests a ten-point score popup when appropriate. */
void f_IncrementBerryNutsScore(void *a)
{
    u16 *p = &g_BerryNutsRecentScore;
    u16 n;

    if (*p < 999) {
        *(volatile u16 *)p = n = *p + 1;
        if (((volatile u16 *)p)[-1] < n) {
            p[-1] = n;
            D_800BF854 = 1;
        }
    }
    f_SpawnBerryNutsScorePopup(a, g_BerryNutsRecentScore);
}

extern u8 *g_TinyMouseVillagePlacementTablesByArea[];
u8 *f_AllocateActor();
static inline u8 *GS(void)
{
    return (u8 *)&g_GameState;
}
static inline u8 *GB(void)
{
    return g_SceneState;
}
/* Walks one of two sentinel-terminated Tiny Mouse Village placement tables and spawns records gated by
 * adventure-chest and Annoying Mushroom progress. */
void f_SpawnTinyMouseVillageActorsFromPlacementTable(u8 *a, s32 mode)
{
    u8 *e;
    u8 *p;

    e = g_TinyMouseVillagePlacementTablesByArea[mode];
    if (e[0] == 0xFF) {
        return;
    }
    do {
        switch (e[0xA]) {
        case 0:
            break;
        case 1:
            U(GB(), 8) = U(e, 4);
            U(GB(), 0xA) = U(e, 6);
            U(GB(), 0xC) = U(e, 8);
            break;
        case 2:
            if ((GS()[0x1B3] >> e[3]) & 1) {
                goto next;
            }
            break;
        case 3:
            if (GS()[0x8B] == 0xFF) {
                goto next;
            }
            break;
        }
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
        }
    next:
        e += 0x10;
    } while (e[0] != 0xFF);
}

extern u8 g_EventTheTinyMousesHouse;
/* Initializes Tiny Mouse Village actors, configures audio, updates The Tiny Mouse's House event 0x45, and
 * retires the scene controller.\n\nEvent ownership atlas: completes 0x45 The Tiny Mouse's House. */
void f_UpdateTinyMouseVillageSceneController(u8 *a)
{
    switch (a[4]) {
    case 0:
        a[4] = 1;
        if (g_AreaSection < 4) {
            f_SpawnTinyMouseVillageActorsFromPlacementTable(a, 0);
        } else {
            f_SpawnTinyMouseVillageActorsFromPlacementTable(a, 1);
        }
        f_ConfigureSoundEffectVoicePartitions(0);
        f_SetCommonAudioMixTarget(0x1FFF);
        break;
    case 1:
        if (g_EventTheTinyMousesHouse != 0xFF) {
            f_UpdateEvent(0x45);
        }
        break;
    case 2:
        break;
    case 3:
        f_RetireSceneController();
        break;
    }
}

extern u8 D_800BFA28;
extern u8 g_InteriorTransition;
#define H(p,o) (*(s16 *)((u8 *)(p) + (o)))
#define HU(p,o) (*(u16 *)((u8 *)(p) + (o)))
#define W(p,o) (*(s32 *)((u8 *)(p) + (o)))
/* Runs the Tiny Mouse Village interior-door phases, destination 0x0009 handoff, Berry Nuts cutscene gate, and
 * the two event-selected return doors. */
void f_UpdateTinyMouseVillageInteriorDoorSequence(u8 *a) {
    u8 *g = g_Tomba;

    switch (a[5]) {
    case 0:
        if (g_AreaSection == 0) {
            H(a, 0x40) = 0xF;
            a[0x46] = 1;
            a[5]++;
            f_InitializeInteriorDoorPartOpenYaw(a, W(a, 0xC4));
        } else {
            a[5] = 3;
        }
        break;
    case 1:
        if (--H(a, 0x40) == -1) {
            a[5]++;
        }
        break;
    case 2:
        if (f_CloseMirroredInteriorDoorPart(a, W(a, 0xC4)) != 0) {
            a[5]++;
        }
        break;
    case 3:
        if ((H(g, 0x6A) & 0xFF00) == 0x2000 && !(HU(g, 0x6A) & 0x1F) && g[0x17B] == 0) {
            a[0x46] = 1;
            a[5]++;
            g_ScriptedInteractionMode = 2;
            g_GameplayPhase = 1;
            g_SceneState[0x31] = 1;
            g_SceneState[7] = 2;
            H(g_SceneState, 0x32) = 9;
            f_PlaySoundEffect(0x17, 0, 0xF);
        } else if (D_800BFA28 == 2) {
            a[5] = 5;
            H(W(a, 0xC4), 0xA) = -0x300;
        }
        break;
    case 4:
        if (f_OpenInteriorDoorPart(a, W(a, 0xC4)) != 0) {
            a[5]++;
        }
        break;
    case 5:
        if (D_800BFA28 >= 3) {
            H(a, 0x40) = 0x3C;
            a[5]++;
        }
        break;
    case 6:
        if (--H(a, 0x40) == -1) {
            a[5] = 3;
            H(W(a, 0xC4), 0xA) = 0;
        }
        break;
    }
    switch (a[6]) {
    case 0: {
        u8 *b = g_SceneState;
        if (b[0x10] == 1 && W(b, 0x48) == 1) {
            a[6] = 1;
            a[0x46] = 0;
            f_PlaySoundEffect(0x17, 0, 0xF);
        }
        break;
    }
    case 1:
        if (f_OpenInteriorDoorPart(a, W(a, 0xC8)) != 0) {
            a[6]++;
            g_InteriorTransition = 0;
        }
        break;
    }
    switch (a[7]) {
    case 0: {
        u8 *b = g_SceneState;
        if (b[0x10] == 1 && W(b, 0x48) == 2) {
            a[7] = 1;
            a[0x46] = 0;
            f_PlaySoundEffect(0x17, 0, 0xF);
        }
        break;
    }
    case 1:
        if (f_OpenInteriorDoorPart(a, W(a, 0xCC)) != 0) {
            a[7]++;
            g_InteriorTransition = 0;
        }
        break;
    }
}

typedef struct { u8 pad[0xC0]; u8 *ch[8]; } K1;
extern u8 D_8011CA30[];
extern s16 *D_8011CA2C[];
extern s16 g_FreeModelPartCount;
extern u8 g_EventBerryNutsHarvest;
/* Builds the multipart Tiny Mouse Village entrance actor and dispatches its exterior/interior door sequence
 * while reflecting Berry Nuts Harvest state. */
void func_80111074(u8 *a)
{
    s32 st;
    s16 *t;
    s32 i;
    u8 *g;

    st = a[4];
    switch (st) {
    case 0:
        a[8] = D_8011CA30[a[3] * 2];
        if (g_FreeModelPartCount < a[8]) {
            a[4] = 3;
            break;
        }
        a[9] = a[8];
        a[0xD] = 4;
        a[4]++;
        a[0xB] = 0;
        *(s16 *)(a + 0x54) = 0;
        *(s16 *)(a + 0x58) = 0;
        t = D_8011CA2C[a[3]];
        for (i = st; i < a[8]; i++) {
            ((K1 *)a)->ch[i] = (u8 *)f_AllocateActorModelPart();
            *(s16 *)(((K1 *)a)->ch[i] + 6) = *t++;
            *(s16 *)(((K1 *)a)->ch[i] + 0) = *t++;
            *(s16 *)(((K1 *)a)->ch[i] + 2) = *t++;
            *(s16 *)(((K1 *)a)->ch[i] + 4) = *t++;
            *(s16 *)(((K1 *)a)->ch[i] + 8) = *t++;
            *(s16 *)(((K1 *)a)->ch[i] + 0xA) = *t++;
            *(s16 *)(((K1 *)a)->ch[i] + 0xC) = *t++;
            f_SetActorPartModel(((K1 *)a)->ch[i], 0xC, *t++);
            (((K1 *)a)->ch[i])[0x3F] = 0;
        }
        if (a[3] == 0) {
            a[0xBF] = 1;
            *(s16 *)(a + 0x56) = 0;
            (*(u8 **)(a + 0xC4))[0x3F] = 0x10;
            (*(u8 **)(a + 0xC8))[0x3F] = 0x10;
            (*(u8 **)(a + 0xCC))[0x3F] = 0x10;
            if (g_EventBerryNutsHarvest == 0xFF) {
                f_SetActorPartModel(*(u8 **)(a + 0xD4), 0xC, 8);
                f_SetActorPartModel(*(u8 **)(a + 0xD8), 0xC, 8);
                *(s16 *)(a + 0x60) = 1;
            } else {
                *(s16 *)(a + 0x60) = 0;
            }
        }
        break;
    case 1:
        if (a[3] == 0) {
            g = (u8 *)&g_GameState;
            if (g[1] < 4) {
                f_UpdateTinyMouseVillageInteriorDoorSequence(a);
                a[1] = st;
                f_UpdateActorUnscaledModelTransforms(a);
                if (*(s16 *)(a + 0x60) == 0 && g[0x8C] == 0xFF) {
                    f_SetActorPartModel(*(u8 **)(a + 0xD4), 0xC, 8);
                    f_SetActorPartModel(*(u8 **)(a + 0xD8), 0xC, 8);
                    (*(u16 *)(a + 0x60))++;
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
#define H(p, o) (*(s16 *)((u8 *)(p) + (o)))
extern u16 D_801003F8;
extern s16 *D_8011CB1C[];
extern u8 D_8011CB30[][2];
/* Initializes reward actor mode 0 from the variant-indexed descriptor table: selects the part count,
 * allocates each model part, copies its transform descriptor, installs model group 0x0C, and retires the
 * actor when required resources are unavailable. */
void f_InitializeTinyMouseRewardMultipartActor(PartActor *a)
{
    s16 *src;
    s32 i;
    s32 n;
    s32 d;

    a->partFrame = D_8011CB30[a->pickupBehaviour][0];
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
    a->z = D_801003F8;
    src = D_8011CB1C[a->pickupBehaviour];
    for (i = 0; i < a->partFrame; i++) {
        a->parts[i] = f_AllocateActorModelPart();
        H(a->parts[i], 6) = -1;
        H(a->parts[i], 0) = *src++;
        H(a->parts[i], 2) = *src++;
        H(a->parts[i], 4) = *src++;
        H(a->parts[i], 8) = 0;
        H(a->parts[i], 0xA) = 0;
        H(a->parts[i], 0xC) = 0;
        f_SetActorPartModel(a->parts[i], 0xC, *src++);
    }
}

extern s8 D_800BF841;
/* func_80111E70, inlined */
static inline void inl_80111E70(void *arg0) {
    if ((M2C_FIELD(arg0, u8 *, 5) == 0) && (f_SpawnMovementHintActor(0x32, 3) != 0)) {
        M2C_FIELD(arg0, u8 *, 5) = (u8) (M2C_FIELD(arg0, u8 *, 5) + 1);
        D_800BF841 = 0;
        f_PlaySequencedMusic(0xB);
        func_8004FB20();
    }
    f_UpdateActorUnscaledModelTransforms(arg0);
    M2C_FIELD(arg0, s8 *, 1) = 1;
}
/* func_80111EE4, inlined */
static inline void inl_80111EE4(u8 *a)
{
    switch (a[5]) {
    case 0:
        if ((*(u8 **)(a + 0x14) = (u8 *)f_SpawnMovementHintActor(0x33, 3)) != NULL) {
            a[5]++;
            D_800BF841 = 0;
            f_PlaySequencedMusic(0xC);
            func_8004FB20();
        }
        break;
    case 1:
        if (g_InteriorTransitionGate != 0) {
            a[5] = 2;
            (*(u8 **)(a + 0x14))[4] = 3;
        }
        break;
    case 2:
        break;
    }
    f_UpdateActorUnscaledModelTransforms(a);
    a[1] = 1;
}
/* func_80111F94, inlined */
static inline void inl_80111F94(void *arg0) {
    if (M2C_FIELD(arg0, u8 *, 5) == 0) {
        M2C_FIELD(arg0, u8 *, 5) = 1U;
        f_PlaySoundEffect(0x84, 0, 0);
    }
    f_UpdateActorUnscaledModelTransforms(arg0);
    M2C_FIELD(arg0, s8 *, 1) = 1;
}
/* func_80111FE8, inlined */
static inline void inl_80111FE8(u8 *a)
{
    u8 *s;
    

    switch (a[5]) {
    case 0:
        s = g_SceneState;
        if ((*(u8 **)(a + 0x14) = (u8 *)f_SpawnMovementHintActor(*(s32 *)(s + 0x4C) ? 0x35 : 0x34, 3)) != NULL) {
            a[5]++;
            s[0x39] = 0;
            f_PlaySoundEffect(0x84, 0, 0);
            func_8004FB20();
        }
        break;
    case 1:
        if (g_InteriorTransitionGate != 0) {
            a[5] = 2;
            (*(u8 **)(a + 0x14))[4] = 3;
        }
        break;
    case 2:
        break;
    }
    f_UpdateActorUnscaledModelTransforms(a);
    a[1] = 1;
}
/* Updates reward actor mode 0. Presentation variants spawn movement hints 0x32 through 0x35, play sequences
 * 0x0B/0x0C or sound 0x84, wait for the shared presentation latch where required, and retire linked hints
 * before rendering the model. */
void f_UpdateTinyMouseRewardHintPresentation(u8 *a)
{
    switch (a[0x5E]) {
    case 0:
        inl_80111E70(a);
        break;
    case 1:
        inl_80111EE4(a);
        break;
    case 2:
        f_UpdateActorUnscaledModelTransforms(a);
        a[1] = 1;
        break;
    case 3:
        inl_80111F94(a);
        break;
    case 4:
        inl_80111FE8(a);
        break;
    }
}

#define S(p, o) (*(s16 *)((u8 *)(p) + (o)))
/* Updates reward actor mode 6 across Tiny Mouse Village cutscene states 5 through 8. The prop follows linked
 * model parts, changes orientation at state 6, accelerates away after state 7 with sound cues, and despawns
 * after state 8. */
void f_UpdateTinyMouseLinkedCutsceneProp(u8 *a) {
    u8 *t = g_Tomba;
    u8 *l = *(u8 **)(a + 0x10);
    switch (a[5]) {
    case 0:
        f_PositionActorFromModelParts(a, 0, W(t, 0xDC), W(t, 0xD0), 0);
        U(a, 0x32) -= 0x3C;
        if (D_800BFA28 >= 5) {
            a[5]++;
        }
        break;
    case 1:
        f_PositionActorFromModelParts(a, 0, W(l, 0xD8), W(l, 0xCC), 0);
        U(a, 0x32) -= 0x14;
        if (D_800BFA28 >= 6) {
            S(a, 0x56) = -0x400;
            S(a, 0x54) = 0x200;
            a[5]++;
        }
        break;
    case 2:
        f_PositionActorFromModelParts(a, 0, W(l, 0xD8), W(l, 0xCC), 0);
        U(a, 0x32) -= 0x14;
        if (D_800BFA28 >= 7) {
            S(a, 0x4A) = -0x2000;
            S(a, 0x50) = 0x80;
            S(a, 0x60) = 0;
            a[5]++;
        }
        break;
    case 3:
        if (D_800BFA28 >= 8) {
            a[4] = 3;
        }
        U(a, 0x36) -= 0xA;
        U(a, 0x54) += 0x40;
        W(a, 0x30) += S(a, 0x4A) << 8;
        U(a, 0x4A) += U(a, 0x50);
        if (++S(a, 0x60) == 4) {
            f_PlaySoundEffect(0x2A, 0xE, 0);
            f_PlaySoundEffect(0xF, 3, 0);
        }
        break;
    }
    a[1] = 1;
    f_UpdateActorUnscaledModelTransforms(a);
}

extern void *g_FileTableEntry10;
/* func_801120BC, inlined */
static inline void inl_801120BC(void *arg0) {
    if ((u8) g_AreaSection < 4U) {
        M2C_FIELD(arg0, s8 *, 4) = 3;
        return;
    }
    f_InitializeSinglePartActorModel(arg0, 0xC, 0xB);
    M2C_FIELD(arg0, s8 *, 0xBF) = 1;
    M2C_FIELD(arg0, s16 *, 0x50) = 0;
    M2C_FIELD(arg0, s8 *, 0x46) = 1;
    M2C_FIELD(arg0, u16 *, 0x5A) = (u16) M2C_FIELD(arg0, u16 *, 0x56);
}
/* func_80112218, inlined */
static inline void inl_80112218(u8 *a)
{
    f_InitializeSinglePartActorModel(a, 0xC, 0xA);
    a[0] = 1;
    *(s16 *)(a + 0x80) = 0xA0;
    *(s16 *)(a + 0x82) = 0x140;
    *(s16 *)(a + 0x84) = 0x190;
    *(s16 *)(a + 0x86) = 0x190;
}
/* func_80112394, inlined */
static inline void inl_80112394(u8 *a)
{
    *(void **)(a + 0x3C) = g_FileTableEntry10;
    f_StartActorTimedFrameSequence(a, D_8011FC38, 2);
    *(s16 *)(a + 0x5C) = 0;
    a[0xB] = 0x10;
    *(s16 *)(a + 0x5A) = 0;
    a[0x47] = 0;
}
/* func_80112488, inlined */
static inline void inl_80112488(u8 *a)
{
    *(s8 **)(a + 0x3C) = g_FileTable[0];
    f_StartActorTimedFrameSequence(a, D_80017334, 0x164);
    *(s16 *)(a + 0x5C) = 0;
    a[0xB] = 0x10;
    *(s16 *)(a + 0x5A) = 0;
    a[0x47] = 0;
}
/* func_80112598, inlined */
static inline void inl_80112598(u8 *a)
{
    f_InitializeSinglePartActorModel(a, 0xC, 8);
    *(s16 *)(a + 0x2E) = 0x44AD;
    *(s16 *)(a + 0x32) = -0x5C0;
    *(s16 *)(a + 0x36) = 0x1DD9;
    *(s16 *)(a + 0x54) = 0;
    *(s16 *)(a + 0x56) = 0;
    *(s16 *)(a + 0x58) = 0;
    *(s16 *)(a + 0x60) = 0;
    f_PlaySoundEffect(0x1C, -0xF, -0x32);
}
/* func_8011273C, inlined */
static inline void inl_8011273C(u8 *a)
{
    f_InitializeSinglePartActorModel(a, 0xC, 0x29);
    *(s16 *)(a + 0x54) = 0;
    *(s16 *)(a + 0x56) = 0;
    *(s16 *)(a + 0x58) = 0;
}
/* func_801127C0, inlined */
static inline void inl_801127C0(u8 *a)
{
    *(void **)(a + 0x3C) = g_FileTableEntry10;
    f_StartActorTimedFrameSequence(a, D_8011FC38, 0x1);
    *(s16 *)(a + 0x5C) = 0;
    a[0xB] = 0x10;
    *(s16 *)(a + 0x5A) = 0;
    a[0x47] = 0;
}
/* func_80112120, inlined */
static inline void inl_80112120(u8 *a)
{
    switch (a[5]) {
    case 0:
        if (g_AreaSection == 4) {
            *(s16 *)(a + 0x40) = 0xF;
            a[5] = 1;
            *(s16 *)(a + 0x50) = 0x400;
            f_ApplyInteriorEntranceDoorMirroredYaw(a);
        } else {
            a[5] = 3;
        }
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
    }
    a[1] = 1;
    *(s16 *)(a + 0x32) = D_1F800240 - 0x5C0;
    f_UpdateActorUnscaledModelTransforms(a);
}
/* func_80112268, inlined */
static inline void inl_80112268(u8 *a)
{
    switch (a[5]) {
    case 0:
        if (D_800BFA28 >= 7) {
            a[5]++;
            *(s16 *)(a + 0x4A) = -0x3000;
            *(s16 *)(a + 0x50) = 0x180;
        }
        break;
    case 1:
        if (D_800BFA28 >= 8) {
            a[4] = 3;
        } else {
            *(s16 *)(a + 0x36) -= 0xC;
            *(s16 *)(a + 0x54) += 0x80;
            *(s32 *)(a + 0x30) += *(s16 *)(a + 0x4A) << 8;
            *(s16 *)(a + 0x4A) += *(s16 *)(a + 0x50);
        }
        break;
    }
    a[1] = 1;
    f_QueueClass4ActorForRender(a);
    f_UpdateActorUnscaledModelTransforms(a);
}
/* func_801123E4, inlined */
static inline void inl_801123E4(u8 *a)
{
    u8 *o = *(u8 **)(a + 0x10);

    f_PositionActorFromModelParts(a, 0, *(s32 *)(o + 0xD8), *(s32 *)(o + 0xCC), 0);
    a[1] = 1;
    *(s16 *)(a + 0x32) -= 0x10;
    *(s16 *)(a + 0x36) += 0x10;
}
/* func_801124D8, inlined */
static inline void inl_801124D8(void *arg0) {
    void *temp_v1;

    temp_v1 = M2C_FIELD(arg0, void **, 0x10);
    if ((u8) D_800BFA28 >= 4U) {
        f_AddItemWithMessage(0x6D, 1);
        f_DespawnGrabbedItem(arg0);
        M2C_FIELD(arg0, s8 *, 4) = 3;
        return;
    }
    f_PositionActorFromModelParts(arg0, 0, M2C_FIELD(temp_v1, s32 *, 0xD8), M2C_FIELD(temp_v1, s32 *, 0xCC), 0);
    M2C_FIELD(arg0, s8 *, 1) = 1;
}
/* func_801125FC, inlined */
static inline void inl_801125FC(void *arg0) {
    s16 temp_v1_2;
    u16 temp_v0;
    u8 temp_v1;

    temp_v1 = M2C_FIELD(arg0, u8 *, 5);
    switch (temp_v1) {                              /* irregular */
    case 0:
        if ((u8) D_800BFA28 >= 3U) {
            M2C_FIELD(arg0, u8 *, 5) = 1U;
            M2C_FIELD(arg0, u16 *, 0x40) = 0x3CU;
        }
        temp_v1_2 = M2C_FIELD(arg0, s16 *, 0x60);
        if (temp_v1_2 != 0xE) {
            if (temp_v1_2 == 0x28) {
                M2C_FIELD(arg0, s16 *, 0x60) = 0;
                goto block_8;
            }
        } else {
block_8:
            f_PlaySoundEffect(0x1C, -0xF, -0x32);
        }
        M2C_FIELD(arg0, s16 *, 0x60) = (s16) ((u16) M2C_FIELD(arg0, s16 *, 0x60) + 1);
        break;
    case 1:
        temp_v0 = M2C_FIELD(arg0, u16 *, 0x40) - 1;
        M2C_FIELD(arg0, u16 *, 0x40) = temp_v0;
        if ((s16) temp_v0 == -1) {
            M2C_FIELD(arg0, s8 *, 4) = 3;
        }
        break;
    }
    M2C_FIELD(arg0, s8 *, 1) = 1;
    M2C_FIELD(arg0, u16 *, 0x36) = (u16) (M2C_FIELD(arg0, u16 *, 0x36) - 0xA);
    f_UpdateActorUnscaledModelTransforms(arg0);
}
/* func_80112810, inlined */
static inline void inl_80112810(void *arg0) {
    void *temp_v1;

    temp_v1 = M2C_FIELD(arg0, void **, 0x10);
    if ((u8) D_800BFA28 >= 9U) {
        f_AddItemWithMessage(0x9C, 1);
        f_DespawnGrabbedItem(arg0);
        M2C_FIELD(arg0, s8 *, 4) = 3;
        return;
    }
    f_PositionActorFromModelParts(arg0, 0, M2C_FIELD(temp_v1, s32 *, 0xD8), M2C_FIELD(temp_v1, s32 *, 0xCC), 0);
    M2C_FIELD(arg0, s8 *, 1) = 1;
}
/* Mode-selected Tiny Mouse Village reward and presentation lifecycle. Proven reward modes grant Minitta
 * Mushroom 0x6D and Golden Star 0x9C; other modes animate doors, props, and linked presentation actors. */
void f_UpdateTinyMouseVillageRewardActor(u8 *a)
{
    switch (a[4]) {
    case 0:
        a[4] = 1;
        switch (a[3]) {
        case 0:
            f_InitializeTinyMouseRewardMultipartActor(a);
            break;
        case 1:
            inl_801120BC(a);
            break;
        case 2:
            inl_80112218(a);
            break;
        case 3:
            inl_80112394(a);
            break;
        case 4:
            inl_80112488(a);
            break;
        case 5:
            inl_80112598(a);
            break;
        case 6:
            inl_8011273C(a);
            break;
        case 7:
            inl_801127C0(a);
            break;
        }
        break;
    case 1:
        switch (a[3]) {
        case 0:
            f_UpdateTinyMouseRewardHintPresentation(a);
            break;
        case 1:
            inl_80112120(a);
            break;
        case 2:
            inl_80112268(a);
            break;
        case 3:
            inl_801123E4(a);
            break;
        case 4:
            inl_801124D8(a);
            break;
        case 5:
            inl_801125FC(a);
            break;
        case 6:
            f_UpdateTinyMouseLinkedCutsceneProp(a);
            break;
        case 7:
            inl_80112810(a);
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

/* Allocates reward actor mode 0 for the Berry Nuts controller, stores presentation variants 0 through 4, and
 * links it to the minigame owner. These variants cover intro, countdown, success, timeout, and retry/exit
 * feedback. */
u8 *f_SpawnBerryNutsResultPresentationActor(void *a, u8 b)
{
    u8 *r = f_AllocateActor(0, 3, 3, 0x10);

    if (r != NULL) {
        *(void **)(r + 0x1C) = f_UpdateTinyMouseVillageRewardActor;
        r[3] = 0;
        r[0x5E] = b;
        *(void **)(r + 0x10) = a;
    }
    return r;
}

void func_80111E70(void *arg0) {
    if ((M2C_FIELD(arg0, u8 *, 5) == 0) && (f_SpawnMovementHintActor(0x32, 3) != 0)) {
        M2C_FIELD(arg0, u8 *, 5) = (u8) (M2C_FIELD(arg0, u8 *, 5) + 1);
        D_800BF841 = 0;
        f_PlaySequencedMusic(0xB);
        func_8004FB20();
    }
    f_UpdateActorUnscaledModelTransforms(arg0);
    M2C_FIELD(arg0, s8 *, 1) = 1;
}

extern u8 D_800BF841_u8_2;
void func_80111EE4(u8 *a)
{
    switch (a[5]) {
    case 0:
        if ((*(u8 **)(a + 0x14) = (u8 *)f_SpawnMovementHintActor(0x33, 3)) != NULL) {
            a[5]++;
            D_800BF841_u8_2 = 0;
            f_PlaySequencedMusic(0xC);
            func_8004FB20();
        }
        break;
    case 1:
        if (g_InteriorTransitionGate != 0) {
            a[5] = 2;
            (*(u8 **)(a + 0x14))[4] = 3;
        }
        break;
    case 2:
        break;
    }
    f_UpdateActorUnscaledModelTransforms(a);
    a[1] = 1;
}

void func_80111F94(void *arg0) {
    if (M2C_FIELD(arg0, u8 *, 5) == 0) {
        M2C_FIELD(arg0, u8 *, 5) = 1U;
        f_PlaySoundEffect(0x84, 0, 0);
    }
    f_UpdateActorUnscaledModelTransforms(arg0);
    M2C_FIELD(arg0, s8 *, 1) = 1;
}

void func_80111FE8(u8 *a)
{
    u8 *s;
    

    switch (a[5]) {
    case 0:
        s = g_SceneState;
        if ((*(u8 **)(a + 0x14) = (u8 *)f_SpawnMovementHintActor(*(s32 *)(s + 0x4C) ? 0x35 : 0x34, 3)) != NULL) {
            a[5]++;
            s[0x39] = 0;
            f_PlaySoundEffect(0x84, 0, 0);
            func_8004FB20();
        }
        break;
    case 1:
        if (g_InteriorTransitionGate != 0) {
            a[5] = 2;
            (*(u8 **)(a + 0x14))[4] = 3;
        }
        break;
    case 2:
        break;
    }
    f_UpdateActorUnscaledModelTransforms(a);
    a[1] = 1;
}

void func_801120BC(void *arg0) {
    if ((u8) g_AreaSection < 4U) {
        M2C_FIELD(arg0, s8 *, 4) = 3;
        return;
    }
    f_InitializeSinglePartActorModel(arg0, 0xC, 0xB);
    M2C_FIELD(arg0, s8 *, 0xBF) = 1;
    M2C_FIELD(arg0, s16 *, 0x50) = 0;
    M2C_FIELD(arg0, s8 *, 0x46) = 1;
    M2C_FIELD(arg0, u16 *, 0x5A) = (u16) M2C_FIELD(arg0, u16 *, 0x56);
}

void func_80112120(u8 *a)
{
    switch (a[5]) {
    case 0:
        if (g_AreaSection == 4) {
            *(s16 *)(a + 0x40) = 0xF;
            a[5] = 1;
            *(s16 *)(a + 0x50) = 0x400;
            f_ApplyInteriorEntranceDoorMirroredYaw(a);
        } else {
            a[5] = 3;
        }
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
    }
    a[1] = 1;
    *(s16 *)(a + 0x32) = D_1F800240 - 0x5C0;
    f_UpdateActorUnscaledModelTransforms(a);
}

void func_80112218(u8 *a)
{
    f_InitializeSinglePartActorModel(a, 0xC, 0xA);
    a[0] = 1;
    *(s16 *)(a + 0x80) = 0xA0;
    *(s16 *)(a + 0x82) = 0x140;
    *(s16 *)(a + 0x84) = 0x190;
    *(s16 *)(a + 0x86) = 0x190;
}

void func_80112268(u8 *a)
{
    switch (a[5]) {
    case 0:
        if (D_800BFA28 >= 7) {
            a[5]++;
            *(s16 *)(a + 0x4A) = -0x3000;
            *(s16 *)(a + 0x50) = 0x180;
        }
        break;
    case 1:
        if (D_800BFA28 >= 8) {
            a[4] = 3;
        } else {
            *(s16 *)(a + 0x36) -= 0xC;
            *(s16 *)(a + 0x54) += 0x80;
            *(s32 *)(a + 0x30) += *(s16 *)(a + 0x4A) << 8;
            *(s16 *)(a + 0x4A) += *(s16 *)(a + 0x50);
        }
        break;
    }
    a[1] = 1;
    f_QueueClass4ActorForRender(a);
    f_UpdateActorUnscaledModelTransforms(a);
}

void f_UpdateTinyMouseVillageRewardActor();
/* Allocates reward actor mode 3 as a child of the supplied Tiny Mouse NPC. NPC mode 2 creates this prop
 * before entering its interaction dialogue state. */
u8 *f_SpawnTinyMouseNpcLinkedPresentationProp(void *a)
{
    u8 *r = f_AllocateActor(a, 0, 3, 0x10);

    if (r != NULL) {
        *(void **)(r + 0x1C) = f_UpdateTinyMouseVillageRewardActor;
        r[3] = 0x3;
    }
    return r;
}

void func_80112394(u8 *a)
{
    *(void **)(a + 0x3C) = g_FileTableEntry10;
    f_StartActorTimedFrameSequence(a, D_8011FC38, 2);
    *(s16 *)(a + 0x5C) = 0;
    a[0xB] = 0x10;
    *(s16 *)(a + 0x5A) = 0;
    a[0x47] = 0;
}

void func_801123E4(u8 *a)
{
    u8 *o = *(u8 **)(a + 0x10);

    f_PositionActorFromModelParts(a, 0, *(s32 *)(o + 0xD8), *(s32 *)(o + 0xCC), 0);
    a[1] = 1;
    *(s16 *)(a + 0x32) -= 0x10;
    *(s16 *)(a + 0x36) += 0x10;
}

/* Script callback that allocates reward actor mode 4 as a child of the Tiny Mouse NPC. That mode follows the
 * linked actor and grants Minitta Mushroom item 0x6D after the village cutscene reaches state 4. */
s32 f_SpawnMinittaMushroomRewardActor(void *a)
{
    u8 *r = f_AllocateActor(a, 0, 3, 0x10);

    if (r != NULL) {
        *(void **)(r + 0x1C) = f_UpdateTinyMouseVillageRewardActor;
        r[3] = 4;
        return 1;
    }
    return 0;
}

void func_80112488(u8 *a)
{
    *(s8 **)(a + 0x3C) = g_FileTable[0];
    f_StartActorTimedFrameSequence(a, D_80017334, 0x164);
    *(s16 *)(a + 0x5C) = 0;
    a[0xB] = 0x10;
    *(s16 *)(a + 0x5A) = 0;
    a[0x47] = 0;
}

void func_801124D8(void *arg0) {
    void *temp_v1;

    temp_v1 = M2C_FIELD(arg0, void **, 0x10);
    if ((u8) D_800BFA28 >= 4U) {
        f_AddItemWithMessage(0x6D, 1);
        f_DespawnGrabbedItem(arg0);
        M2C_FIELD(arg0, s8 *, 4) = 3;
        return;
    }
    f_PositionActorFromModelParts(arg0, 0, M2C_FIELD(temp_v1, s32 *, 0xD8), M2C_FIELD(temp_v1, s32 *, 0xCC), 0);
    M2C_FIELD(arg0, s8 *, 1) = 1;
}

/* Script callback that allocates reward actor mode 5 in actor pool 1. The mode uses a fixed Tiny Mouse
 * Village position and sound/presentation model; its exact player-facing prop identity remains unresolved. */
s32 f_SpawnTinyMouseFixedCutsceneProp(void *a)
{
    u8 *r = f_AllocateActor(a, 1, 3, 0x10);

    if (r != NULL) {
        *(void **)(r + 0x1C) = f_UpdateTinyMouseVillageRewardActor;
        r[3] = 5;
        return 1;
    }
    return 0;
}

void func_80112598(u8 *a)
{
    f_InitializeSinglePartActorModel(a, 0xC, 8);
    *(s16 *)(a + 0x2E) = 0x44AD;
    *(s16 *)(a + 0x32) = -0x5C0;
    *(s16 *)(a + 0x36) = 0x1DD9;
    *(s16 *)(a + 0x54) = 0;
    *(s16 *)(a + 0x56) = 0;
    *(s16 *)(a + 0x58) = 0;
    *(s16 *)(a + 0x60) = 0;
    f_PlaySoundEffect(0x1C, -0xF, -0x32);
}

extern u8 D_800BFA28;
void func_801125FC(void *arg0) {
    s16 temp_v1_2;
    u16 temp_v0;
    u8 temp_v1;

    temp_v1 = M2C_FIELD(arg0, u8 *, 5);
    switch (temp_v1) {                              /* irregular */
    case 0:
        if ((u8) D_800BFA28 >= 3U) {
            M2C_FIELD(arg0, u8 *, 5) = 1U;
            M2C_FIELD(arg0, u16 *, 0x40) = 0x3CU;
        }
        temp_v1_2 = M2C_FIELD(arg0, s16 *, 0x60);
        if (temp_v1_2 != 0xE) {
            if (temp_v1_2 == 0x28) {
                M2C_FIELD(arg0, s16 *, 0x60) = 0;
                goto block_8;
            }
        } else {
block_8:
            f_PlaySoundEffect(0x1C, -0xF, -0x32);
        }
        M2C_FIELD(arg0, s16 *, 0x60) = (s16) ((u16) M2C_FIELD(arg0, s16 *, 0x60) + 1);
        break;
    case 1:
        temp_v0 = M2C_FIELD(arg0, u16 *, 0x40) - 1;
        M2C_FIELD(arg0, u16 *, 0x40) = temp_v0;
        if ((s16) temp_v0 == -1) {
            M2C_FIELD(arg0, s8 *, 4) = 3;
        }
        break;
    }
    M2C_FIELD(arg0, s8 *, 1) = 1;
    M2C_FIELD(arg0, u16 *, 0x36) = (u16) (M2C_FIELD(arg0, u16 *, 0x36) - 0xA);
    f_UpdateActorUnscaledModelTransforms(arg0);
}

/* Creates Tiny Mouse reward-presentation mode 6 and removes Spoon item 0x53 with the native alternate
 * message. */
s32 f_ConsumeSpoonAndSpawnTinyMousePresentation(void *a)
{
    u8 *r = f_AllocateActor(a, 1, 3, 0x10);

    if (r != NULL) {
        *(void **)(r + 0x1C) = f_UpdateTinyMouseVillageRewardActor;
        r[3] = 6;
        f_RemoveItemWithAltMessage(0x53, 1);
        return 1;
    }
    return 0;
}

void func_8011273C(u8 *a)
{
    f_InitializeSinglePartActorModel(a, 0xC, 0x29);
    *(s16 *)(a + 0x54) = 0;
    *(s16 *)(a + 0x56) = 0;
    *(s16 *)(a + 0x58) = 0;
}

/* Script callback that allocates reward actor mode 7 as a child of the Tiny Mouse NPC. That mode follows the
 * linked actor and grants Golden Star item 0x9C after the village cutscene reaches state 9. */
s32 f_SpawnGoldenStarRewardActor(void *a)
{
    u8 *r = f_AllocateActor(a, 0, 3, 0x10);

    if (r != NULL) {
        *(void **)(r + 0x1C) = f_UpdateTinyMouseVillageRewardActor;
        r[3] = 7;
        return 1;
    }
    return 0;
}

extern void *g_FileTableEntry10;
extern u8 D_8011FC38[];
void func_801127C0(u8 *a)
{
    *(void **)(a + 0x3C) = g_FileTableEntry10;
    f_StartActorTimedFrameSequence(a, D_8011FC38, 0x1);
    *(s16 *)(a + 0x5C) = 0;
    a[0xB] = 0x10;
    *(s16 *)(a + 0x5A) = 0;
    a[0x47] = 0;
}

extern u8 D_800BFA28;
void func_80112810(void *arg0) {
    void *temp_v1;

    temp_v1 = M2C_FIELD(arg0, void **, 0x10);
    if ((u8) D_800BFA28 >= 9U) {
        f_AddItemWithMessage(0x9C, 1);
        f_DespawnGrabbedItem(arg0);
        M2C_FIELD(arg0, s8 *, 4) = 3;
        return;
    }
    f_PositionActorFromModelParts(arg0, 0, M2C_FIELD(temp_v1, s32 *, 0xD8), M2C_FIELD(temp_v1, s32 *, 0xCC), 0);
    M2C_FIELD(arg0, s8 *, 1) = 1;
}

typedef struct {
    s16 x0;
    s16 x;
    s16 x4;
    s16 y;
    s16 x8;
    s16 z;
} V3;
#define UH(p, o) (*(u16 *)((u8 *)(p) + (o)))
extern u8 D_8001B4DC[];
extern u8 D_800E800D;
extern u8 D_8011CB3C[];
void f_UpdateTinyMouseVillageLinkedShadow();
u8 *f_SpawnLinkedActorShadow();
/* Lifecycle for the multipart avatar linked to miniature Tomba in Tiny Mouse Village. It follows Tomba
 * position, rotation, animation, and movement, drives the Berry Nuts intro/exit vertical transition,
 * publishes minigame readiness states, and emits footstep effects. */
void f_UpdateTinyTombaVillageAvatarActor(u8 *a)
{
    u8 *p = g_Tomba;
    u8 *g;
    u8 *q;
    V3 v;

    switch (a[4]) {
    case 0:
        g = (u8 *)g_FileTable;
        if (f_InitializeMultiPartActorModel(a, 0xF, *(s32 *)(g + 0x48), D_8011CB3C) != 0) {
            break;
        }
        a[0xB] = 0xF;
        H(a, 0x60) = -0x64;
        *(s32 *)(a + 0x3C) = *(s32 *)(g + 0x4C);
        *(u8 **)(a + 0x7C) = D_8001B4DC;
        f_SetActorAnimation(a, 0, 0);
        H(a, 0x2E) = H(p, 0x2E);
        H(a, 0x62) = H(a, 0x32) = -0x620;
        H(a, 0x36) = H(p, 0x36);
        H(p, 0x32) = H(a, 0x8A) + (H(a, 0x32) + H(a, 0x60));
        H(a, 0x56) = H(p, 0x56);
        H(a, 0x4A) = 0;
        a[4]++;
        q = f_SpawnLinkedActorShadow(a);
        if (q != NULL) {
            *(void **)(q + 0x1C) = f_UpdateTinyMouseVillageLinkedShadow;
        }
        H(a, 0x84) = 0x5A;
        a[0xBF] = 0;
        if (g_AreaSection == 5) {
            a[5] = 3;
            H(a, 0x40) = 0x5A;
        }
        break;
    case 1:
        a[1] = 1;
        f_AdvanceActorAnimationAndStoreCompletion(a);
        switch (a[5]) {
        case 0:
            if (D_800BFA53 == 1) {
                H(a, 0x4A) = -0x3000;
                a[5]++;
                f_PlaySoundEffect(1, 8, 0);
                f_PlaySoundEffect(0xA, 5, 0);
            }
            break;
        case 1:
            a[0xBF] = 1;
            if ((H(a, 0x4A) += 0x360) > 0x3000) {
                H(a, 0x4A) = 0x3000;
            }
            if ((H(a, 0x62) += H(a, 0x4A) >> 8) >= -0x61F) {
                f_PlaySoundEffect(0xD, -4, 0);
                H(a, 0x62) = -0x620;
                a[5]++;
                D_800E800D = 1;
                f_PlaySoundEffect(0x33, 0xA, 0);
            }
            break;
        case 2:
            if ((D_1F800240 -= 0x50) <= 0) {
                D_1F800240 = 0;
            }
            if (D_800E800D == 0) {
                a[5]++;
            }
            break;
        case 3:
            a[5]++;
            D_800BF85C = 1;
            H(a, 0x40) = 0x5A;
            break;
        case 4:
            if (--H(a, 0x40) == 0) {
                a[5]++;
                D_800BFA53 = 2;
                D_800BF85C = 2;
            }
            break;
        case 5:
            a[0xBF] = 0;
            if (D_800BF858 == 0) {
                a[5]++;
            }
            break;
        case 6:
            if ((D_1F800240 += 0x50) >= 0x320) {
                D_1F800240 = 0x320;
            }
            break;
        }
        H(a, 0x32) = H(a, 0x62) - D_1F800240;
        H(a, 0x2E) = H(p, 0x2E);
        H(p, 0x32) = H(a, 0x8A) + (H(a, 0x32) + H(a, 0x60));
        H(a, 0x36) = H(p, 0x36);
        H(a, 0x56) = H(p, 0x56);
        {
            u8 *c = g_Camera;
            H(c, 0xE) = H(a, 0x2E);
            H(c, 0x12) = H(a, 0x32) - 0xC8;
            H(c, 0x16) = H(a, 0x36);
        }
        f_UpdateActorScaledOffsetModelTransforms(a);
        if (p[0x149] == 4) {
            f_SetActorAnimationIfChanged(a, 4, 5);
            if (H(p, 0x44) == 0) {
                break;
            }
            if (g_FrameCounter & 3) {
                break;
            }
        } else {
            if (H(p, 0x44) == 0) {
                f_SetActorAnimationIfChanged(a, 0, 5);
                break;
            }
            f_SetActorAnimationIfChanged(a, 2, 5);
            if (H(p, 0x44) >= 0x1800) {
                break;
            }
            if (g_FrameCounter & 7) {
                break;
            }
        }
        v.x = (*(s32 *)(*(u8 **)(a + 0xE8) + 0x2C) + *(s32 *)(*(u8 **)(a + 0xF8) + 0x2C)) / 2;
        v.y = H(a, 0x32) + H(a, 0x84);
        v.z = (*(s32 *)(*(u8 **)(a + 0xE8) + 0x34) + *(s32 *)(*(u8 **)(a + 0xF8) + 0x34)) / 2;
        f_SpawnTransientEffectAtFixedPosition(0x35, &v, -0x5A);
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

static inline s32 Sub620(s32 m)
{
    return m - 0x620;
}
/* Updates the custom shadow shared by the miniature-Tomba avatar and Tiny Mouse NPC actors. It follows the
 * linked actor, derives ground height and visibility, and scales two shadow axes from the actor-to-ground
 * separation. */
void f_UpdateTinyMouseVillageLinkedShadow(u8 *a)
{
    u8 *b = *(u8 **)(a + 0x10);
    s16 v;

    switch (a[4]) {
    case 0:
        *(s16 *)(a + 0x40) = 0xC8;
        a[4] = 1;
        *(s16 *)(a + 0x54) = 0;
        *(s16 *)(a + 0x42) = 0x8C;
        *(s16 *)(a + 0xE) = 0;
        break;
    case 1:
        if ((a[1] = b[1]) != 0) {
            *(s32 *)(a + 0x2C) = *(s32 *)(b + 0x2C);
            *(s32 *)(a + 0x30) = *(s32 *)(b + 0x30);
            *(s32 *)(a + 0x34) = *(s32 *)(b + 0x34);
            *(u16 *)(a + 0x48) = *(u16 *)(b + 0x2E);
            *(u16 *)(a + 0x4C) = *(u16 *)(b + 0x36);
            if (b[0xBF] == 0) {
                *(u16 *)(a + 0x4A) = *(u16 *)(b + 0x32) + *(u16 *)(b + 0x84);
            } else {
                *(u16 *)(a + 0x4A) = Sub620(*(u16 *)(b + 0x84)) - D_1F800240_u16;
            }
            *(u16 *)(a + 0x56) = *(u16 *)(b + 0x56);
            *(s16 *)(a + 0x58) = 0;
            v = 0x80 - ((*(s16 *)(a + 0x4A) - *(s16 *)(b + 0x32) + 0x50) >> 2);
            *(s16 *)(a + 0x4E) = v;
            if (v < 0) {
                *(s16 *)(a + 0x4E) = 0;
                a[1] = 0;
            } else if (v > 0x80) {
                *(s16 *)(a + 0x4E) = 0x80;
            }
            v = 0x100 - ((*(s16 *)(a + 0x4A) - *(s16 *)(b + 0x32) - 0x50) >> 2);
            *(s16 *)(a + 0x50) = v;
            if (v < 0) {
                *(s16 *)(a + 0x50) = 0;
                a[1] = 0;
            } else if (v > 0x100) {
                *(s16 *)(a + 0x50) = 0x100;
            }
        }
        break;
    case 2:
    case 3:
        f_DestroyActor();
        break;
    }
}

/* Allocates the pool-3 multipart avatar used by miniature Tomba in village/minigame subareas and links it to
 * the supplied player actor. */
u8 *f_SpawnTinyTombaVillageAvatarActor(void *a)
{
    u8 *r = f_AllocateActor(a, 3, 3, 0x23);

    if (r != NULL) {
        *(void **)(r + 0x1C) = f_UpdateTinyTombaVillageAvatarActor;
    }
    return r;
}

void func_80112F70(void) {
}

void func_80112F78(u8 *a)
{
    s16 v[6];

    v[1] = (*(s32 *)(*(u8 **)(a + 0xE8) + 0x2C) + *(s32 *)(*(u8 **)(a + 0xF8) + 0x2C)) / 2;
    v[3] = *(s16 *)(a + 0x32) + *(s16 *)(a + 0x84);
    v[5] = (*(s32 *)(*(u8 **)(a + 0xE8) + 0x34) + *(s32 *)(*(u8 **)(a + 0xF8) + 0x34)) / 2;
    f_SpawnTransientEffectAtFixedPosition(0x35, v, -0x5A);
}

typedef struct { u8 pad[0x60]; s16 v[16]; } F71D;
typedef struct { u8 pad[0x54]; u16 f54; u16 f56; u16 f58; u16 f5A; } AP;
extern u8 g_ViewMatrix[];
extern void *g_FileTable_voidPtr;
extern s32 func_8003F7A0();
extern s32 atoi();
/* Projects and draws the temporary numeric Berry Nuts score popup attached to a collected nut. */
void f_DrawBerryNutsScorePopup(u8 *a)
{
    char buf[8];
    struct { u8 a, b; s16 h; } q;
    struct { s16 x, y, w, h; } r;
    s16 pos[4];
    void *g;
    s32 c;
    s16 i;
    s32 x, y;
    u8 *s;

    switch (a[5]) {
    case 0:
        a[5]++;
        for (i = 0; i < 0x10; i++) {
            ((F71D *)a)->v[i] = 0;
        }
        *(s16 *)(a + 0x5A) = -0x30;
        *(s16 *)(a + 0x82) = 8;
        *(s16 *)(a + 0x42) = 0;
        a[0x5E] = 0;
        a[0x5F] = *(s16 *)(a + 0xE) / 2;
        if (*(u16 *)(a + 0xE) & 1) {
            c = a[0x5F] << 3;
        } else {
            c = (a[0x5F] << 3) - 4;
        }
        a[0x5F] = c;
    case 1:
        a[0x5E]++;
        if (!(a[0x5E] & 1)) {
            ++*(s16 *)(a + 0x42);
        }
        if (--*(s16 *)(a + 0x40) == 0) {
            a[4] = 3;
            break;
        }
        SetRotMatrix(g_ViewMatrix);
        SetTransMatrix(g_ViewMatrix);
        if (*(s16 *)(a + 0x5A) <= 0) {
            ((AP *)a)->f54 += (u16)D_1F80026C_s16;
            ((AP *)a)->f58 += (u16)D_1F800270_s16;
        } else {
            s32 n = *(s16 *)(a + 0x42);
            s32 dx = D_1F80026C_s16 / n;
            s32 dz = D_1F800270_s16 / n;
            ((AP *)a)->f54 += dx;
            ((AP *)a)->f58 += dz;
        }
        *(u16 *)(a + 0x56) += *(u16 *)(a + 0x5A);
        *(u16 *)(a + 0x5A) += 3;
        c = func_8003F7A0(a + 0x54, pos);
        x = (u16)pos[0] - a[0x5F];
        y = pos[1];
        q.b = c;
        q.a = 0;
        q.h = *(u16 *)(a + 0x5C);
        r.w = 0;
        r.h = 0;
        g = g_FileTable_voidPtr;
        i = 0;
        s = a + 0x44;
        for (; i < *(s16 *)(a + 0xE); i++) {
            if (i == 0) {
                func_80071C48(a, (s16)x, (s16)y);
            } else {
                func_80071CF4(a, (s16)x, (s16)y, i);
            }
            r.x = *(u16 *)(a + 0x2E);
            r.y = *(u16 *)(a + 0x32);
            buf[0] = *s++;
            buf[1] = 0;
            f_DrawPackedUiQuadFrame(&r, D_80017334[(s16)(atoi(buf) + 0x69)], g, &q);
        }
        break;
    }
}

/* Owns the temporary Berry Nuts score-popup actor lifecycle and delegates its projected drawing. */
void f_UpdateBerryNutsScorePopupActor(u8 *a)
{
    s32 s = a[4];

    switch (s) {
    case 0:
        a[4] = 1;
        *(s16 *)(a + 0x40) = 0x20;
        break;
    case 1:
        f_DrawBerryNutsScorePopup(a);
        a[1] = s;
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

void f_UpdateBerryNutsScorePopupActor();
/* Spawns a numeric score popup every ten Berry Nuts points and anchors it to the collection position. */
void f_SpawnBerryNutsScorePopup(u8 *p, s32 n)
{
    u8 *r;

    if (n % 10 == 0) {
        r = f_AllocateActor(0, 0, 3, 0x2A);
        if (r != NULL) {
            *(void **)(r + 0x1C) = f_UpdateBerryNutsScorePopupActor;
            *(s16 *)(r + 0x5C) = 0x7C7E;
            *(s16 *)(r + 0xE) = f_FormatIntegerText(n, r + 0x44);
            *(s16 *)(r + 0x54) = *(s16 *)(p + 2);
            *(s16 *)(r + 0x56) = *(s16 *)(p + 6);
            *(s16 *)(r + 0x58) = *(s16 *)(p + 0xA);
        }
    }
}

#define U(p, o) (*(u16 *)((u8 *)(p) + (o)))
extern u8 g_TinyMouseNpcMode1DialogueScript[];
/* Runs NPC mode 1 dialogue selected from Berry Nuts Harvest and Annoying Mushroom event states. During
 * village cutscene state 2 it temporarily moves the NPC to a fixed arrival position, lowers it until state 3,
 * waits 60 ticks, then restores the original transform. */
void f_RunTinyMouseNpcMode1DialogueAndArrival(u8 *a)
{
    u8 *g;

    switch (a[5]) {
    case 0:
        g = (u8 *)&g_GameState;
        if (g[0x1B8] == 2) {
            a[5] = 1;
            a[6] = 0;
            break;
        }
        switch (a[6]) {
        case 0:
            if (a[0x2B] == 3) {
                a[6] = 1;
                f_BeginScriptedInteractionAudio(1, 3);
            }
            break;
        case 1:
            a[6] = 2;
            f_InitializeActorScript(a, D_8001B4DC, g_TinyMouseNpcMode1DialogueScript);
            if (g[0x8C] == 0xFF) {
                a[0x7A] = 0xB;
            } else if (g[0x8C] != 0 || g[0x8B] != 0) {
                a[0x7A] = 5;
            } else {
                a[0x7A] = 0;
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
        }
        break;
    case 1:
        switch (a[6]) {
        case 0:
            a[6] = 1;
            H(a, 0x60) = H(a, 0x2E);
            H(a, 0x62) = H(a, 0x36);
            H(a, 0x64) = H(a, 0x56);
            H(a, 0x2E) = 0x44A5;
            H(a, 0x36) = 0x1F49;
            H(a, 0x56) = 0x400;
            f_StartActorSkeletalAnimation(a, D_8001B4DC, 0xA);
        case 1:
            H(a, 0x36) -= 0xA;
            if (D_800BFA28 >= 3) {
                H(a, 0x40) = 0x3C;
                a[6]++;
            }
            break;
        case 2:
            if (--H(a, 0x40) == -1) {
                a[5] = 0;
                a[6] = 0;
                H(a, 0x2E) = H(a, 0x60);
                H(a, 0x36) = H(a, 0x62);
                H(a, 0x56) = H(a, 0x64);
                f_StartActorSkeletalAnimation(a, D_8001B4DC, 5);
            }
            break;
        }
        break;
    }
}

extern u8 g_TinyMouseNpcMode2DialogueScript[];
static inline s32 inl_talk(u8 *a)
{
    u8 *g;

    switch (a[6]) {
    case 0:
        a[6] = 1;
        f_InitializeActorScript(a, D_8001B4DC, g_TinyMouseNpcMode2DialogueScript);
        g = (u8 *)&g_GameState;
        if (g[0x8C] == 0xFF) {
            a[0x7A] = 0xC;
        } else if (g[0x8C] != 0) {
            a[0x7A] = 8;
        } else if (g[0x8B] != 0) {
            a[0x7A] = 6;
        } else {
            a[0x7A] = 1;
        }
        a[0x70] = 1;
        return 0;
    case 1:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            a[6] = 0;
            return 1;
        }
        return 0;
    }
    return 0;
}
/* Runs NPC mode 2 interaction dialogue selected from Berry Nuts Harvest and Annoying Mushroom states.
 * Initialization also spawns the linked mode-3 presentation prop; completed dialogue returns to contact-wait
 * state. */
void f_RunTinyMouseNpcMode2Dialogue(u8 *a)
{
    switch (a[5]) {
    case 0:
        a[5] = 1;
        f_SpawnTinyMouseNpcLinkedPresentationProp(a);
    case 1:
        if (a[0x2B] == 3) {
            f_BeginScriptedInteractionAudio(1, 3);
            a[6] = 0;
            a[5]++;
        }
        break;
    case 2:
        if (inl_talk(a)) {
            a[5] = 1;
            f_EndScriptedInteractionAudio();
        }
        break;
    }
}

/* Actor-script callback that moves Tomba toward the Tiny Mouse NPC in 32 fixed steps while applying an arcing
 * vertical offset and facing the correct side. It snaps to the final interaction position, starts animation
 * 0xE7, and returns true on arrival. */
s32 f_MoveTombaToTinyMouseNpcForScript(u8 *a)
{
    u8 *t = g_Tomba;
    s32 ang;

    switch (a[0x78]) {
    case 0:
        a[0x78] = 1;
        f_SetTombaAnimationIfChanged(t, 0x63, 0);
        H(a, 0x4A) = -0x3000;
        H(a, 0x40) = 0x22;
        H(a, 0x4E) = ((H(a, 0x2E) - H(t, 0x2E)) << 8) / 32;
        {
            s32 y = H(a, 0x8A) - 0x64;
            H(a, 0x50) = ((H(a, 0x32) + y - H(t, 0x32)) << 8) / 32;
        }
        H(a, 0x52) = ((H(a, 0x36) - H(t, 0x36)) << 8) / 32;
        break;
    case 1:
        W(t, 0x2C) += H(a, 0x4E) << 8;
        W(t, 0x30) += H(a, 0x50) << 8;
        W(t, 0x34) += H(a, 0x52) << 8;
        if (a[3] == 4) {
            H(t, 0x56) = f_StepWrappedAngleToward(0xC00, H(t, 0x56), 0x40);
        } else {
            H(t, 0x56) = f_StepWrappedAngleToward(0, H(t, 0x56), 0x40);
        }
        W(t, 0x30) += H(a, 0x4A) << 8;
        H(a, 0x4A) += 0x300;
        if (H(a, 0x4A) > 0) {
            s32 y = H(a, 0x8A) - 0x64;
            if (H(t, 0x32) >= H(a, 0x32) + y) {
                H(a, 0x40) = 1;
            }
        }
        if (--H(a, 0x40) != 0) {
            return 0;
        }
        H(t, 0x2E) = H(a, 0x2E);
        {
            s32 y = U(a, 0x8A) - 0x64;
            H(t, 0x32) = U(a, 0x32) + y;
        }
        H(t, 0x36) = H(a, 0x36);
        f_SetTombaAnimationIfChanged(t, 0xE7, 5);
        if (a[3] == 4) {
            H(t, 0x56) = 0xC00;
        } else {
            H(t, 0x56) = 0;
        }
        return 1;
    default:
        return 0;
    }
    return 0;
}

extern u8 g_TinyMouseNpcMode4DialogueScript[];
extern u8 g_TinyMouseNpcMode4SpecialSequenceScript[];
/* Runs NPC mode 4 ordinary dialogue selected from Tiny Mouse's Berry Nuts, Berry Nuts Harvest, and Annoying
 * Mushroom states. While Tiny Mouse's Berry Nuts is active with the village minigame latch set, it switches
 * to the special event sequence. */
void f_RunTinyMouseNpcMode4Dialogue(u8 *a)
{
    u8 *g;


    switch (a[5]) {
    case 0:
        g = (u8 *)&g_GameState;
        if (g[0x8A] != 0xFF && g[0x1E2] != 0) {
            a[5] = 1;
            a[0] = 2;
            break;
        }
        switch (a[6]) {
        case 0:
            if (a[0x2B] == 3) {
                a[6] = 1;
                f_BeginScriptedInteractionAudio(1, 3);
            }
            break;
        case 1:
            a[6] = 2;
            f_InitializeActorScript(a, D_8001B4DC, g_TinyMouseNpcMode4DialogueScript);
            g = (u8 *)&g_GameState;
            if (g[0x8C] == 0xFF) {
                a[0x7A] = 0xD;
            } else if (g[0x8C] != 0) {
                a[0x7A] = 9;
            } else if (g[0x8B] != 0) {
                a[0x7A] = 7;
            } else {
                a[0x7A] = 3;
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
        }
        break;
    case 1:
        switch (a[6]) {
        case 0:
            a[6] = 1;
            f_InitializeActorScript(a, D_8001B4DC, g_TinyMouseNpcMode4SpecialSequenceScript);
            a[0x70] = 1;
            break;
        case 1:
            f_RunActorScriptInterpreter(a);
            if (a[0x70] == 0xFF) {
                a[6]++;
            }
            break;
        case 2:
            break;
        }
        break;
    }
}

extern u8 g_EventTinyMousesBerryNuts;
extern u8 *g_CurrentCooperativeWorker_s8Array;
extern u16 g_Tomba_health;
extern u16 D_1F800194;
/* Performs the staged interior transition into Berry Nuts, resets the score, preserves pre-travel HP, and
 * selects the initial placement mask from Tiny Mouse's Berry Nuts event state. */
s32 f_BeginBerryNutsMinigameTransition(u8 *a)
{
    u8 *g;
    u8 *p;

    switch (a[7]) {
    case 0:
        a[7] = 1;
        f_EndScriptedInteractionAudio();
        g_ScriptedInteractionMode = 2;
        {
            u8 *g0 = g_SceneState;
            g0[0x10] = 1;
            if (g_EventTinyMousesBerryNuts != 0xFF) {
                *(s32 *)(g0 + 0x48) = 1;
            } else {
                *(s32 *)(g0 + 0x48) = 2;
            }
        }
        break;
    case 1:
        g = g_SceneState;
        if (g[0x10] != 0) {
            return 0;
        }
        a[7] = 2;
        g[7] = 2;
        break;
    case 2:
        if (g_InteriorTransitionGate != 0) {
            return 0;
        }
        a[7] = 3;
        {
        u8 *g2 = (u8 *)&g_GameState;
        *(s16 *)(g2 + 0x1B6) = 0;
        p = g_CurrentCooperativeWorker_s8Array;
        *(s16 *)(p + 0x4C) = 6;
        *(s16 *)(p + 0x4E) = 0;
        g2[0x153] = 0x80;
        g2[1] = 4;
        g2[0x10] = 1;
        D_1F800194 = g_Tomba_health;
        return 1;
        }
    }
    return 0;
}

#define P(p,o) (*(u8 **)((u8 *)(p) + (o)))
/* Owns the Berry Nuts countdown, success threshold, result state, retry prompt, pause routing, restart, and
 * exit behavior. */
s32 f_UpdateBerryNutsMinigameController(u8 *a)
{
    u8 *g;
    u8 *gs, *gs2, *gs3;
    s32 v;
    u32 t, n;
    s32 q;
    s32 r;

    switch (a[7]) {
    case 0:
        if (D_800BF85C == 1) {
            P(a, 0x14) = (u8 *)f_SpawnMovementHintActor(0x36, 3);
            if (P(a, 0x14) != 0) {
                a[7]++;
            }
            P(a, 0x10) = (u8 *)f_SpawnBerryNutsResultPresentationActor(a, 2);
        }
        break;
    case 1:
        if (D_800BF85C == 2) {
            H(a, 0x40) = 0x1E;
            a[7]++;
            if (P(a, 0x14) != 0) {
                P(a, 0x14)[4] = 3;
            }
            if (P(a, 0x10) != 0) {
                P(a, 0x10)[4] = 3;
            }
            P(a, 0x10) = (u8 *)f_SpawnBerryNutsResultPresentationActor(a, 3);
            g_ScriptedInteractionMode = 0;
        }
        break;
    case 2:
        if (--H(a, 0x40) == -1) {
            a[7]++;
            if (P(a, 0x10) != 0) {
                P(a, 0x10)[4] = 3;
            }
        }
    case 3:
        g = g_SceneState;
        if (W(g, 0x54) == 0xFF) {
            g_MinigameMenu = 1;
            f_SpawnBerryNutsResultPresentationActor(a, 0);
            H(a, 0x40) = 0x78;
            a[7]++;
            g_ScriptedInteractionMode = 2;
        } else if (W(g, 0x54) == 0x80) {
            g_MinigameMenu = 3;
            f_SpawnBerryNutsResultPresentationActor(a, 4);
            H(a, 0x40) = 0x78;
            a[7]++;
            g_ScriptedInteractionMode = 2;
        } else if (W(g, 0x54) == 0x10) {
            g_MinigameMenu = 2;
            f_SpawnBerryNutsResultPresentationActor(a, 1);
            H(a, 0x40) = 0x5A;
            a[7]++;
            g_ScriptedInteractionMode = 2;
        } else {
            t = W(g, 0x50);
            if (t == 0) {
                if (g_EventTinyMousesBerryNuts != 0xFF) {
                    W(g, 0x54) = 0x10;
                } else {
                    W(g, 0x54) = 0x80;
                }
            } else if (g_ScriptedInteractionMode == 0) {
                n = t - 1;
                W(g, 0x50) = n;
                if (n < 0x97) {
                    q = n / 30;
                    if (n % 30 == 0) {
                        if (q != 0 && q < 6) {
                            f_PlaySoundEffect(0x83, 0, 0);
                        }
                    }
                }
                gs = (u8 *)&g_GameState;
                if (gs[0x8A] != 0xFF && HU(gs, 0x1B6) >= 100) {
                    D_800BF85C = 0xFF;
                }
            }
        }
        break;
    case 4:
        if (--H(a, 0x40) == -1) {
            gs3 = (u8 *)&g_GameState;
            if (gs3[0x153] == 1 || (gs3[0x153] == 3 && gs3[0x8C] != 0xFF)) {
                a[7]++;
            } else {
                a[7] = 7;
                g_SceneState[0] = 0;
                g_SceneState[7] = 2;
                H(a, 0x40) = 0x1C;
            }
        }
        break;
    case 5:
        a[7]++;
        goto do_exit;
    case 7:
        if (--H(a, 0x40) == -1) {
            a[7]++;
            g_SceneState[7] |= 0x80;
        }
        break;
    case 8:
        r = f_UpdateBerryNutsRetryMenu();
        if (r != 0) {
            a[7]++;
            if (r == 1) {
                f_RestartBerryNutsMinigame();
                gs2 = (u8 *)&g_GameState;
                gs2[0x153] = 0x80;
                HU(gs2, 0x1B6) = 0;
            } else {
            do_exit:
                return ((s32 (*)())f_ExitBerryNutsMinigame)();
            }
        }
        break;
    case 6:
    case 9:
        break;
    }
}

extern u8 g_BerryNutsHostIntroAndEventTransitionScript[];
extern u8 g_BerryNutsHostNoSpoonDialogueScript[];
extern u8 D_8011D190[];
extern u8 D_800BFB07;
/* Runs the host's pre-game actor scripts and branches on Spoon ownership. The no-Spoon path uses its own
 * dialogue tail; owning the Spoon enters the shared handoff/minigame script and advances the host to the next
 * interaction phase. */
void f_RunBerryNutsHostPreGameDialogue(u8 *a)
{
    switch (a[6]) {
    case 0:
        if (g_InteriorTransitionGate == 0) {
            a[6] = 1;
            f_BeginScriptedInteractionAudio(1, 3);
        }
        break;
    case 1:
        a[6] = 2;
        f_InitializeActorScript(a, D_8001B4DC, g_BerryNutsHostIntroAndEventTransitionScript);
        a[0x70] = 1;
        break;
    case 2:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            if (D_800BFB07 == 0) {
                a[6]++;
                f_InitializeActorScript(a, D_8001B4DC, g_BerryNutsHostNoSpoonDialogueScript);
                a[0x70] = 1;
            } else {
                a[5] = 4;
                a[6] = 2;
                f_InitializeActorScript(a, D_8001B4DC, D_8011D190);
                a[0x70] = 1;
            }
        }
        break;
    case 3:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            a[5] = 4;
            a[6] = 0;
            f_EndScriptedInteractionAudio();
        }
        break;
    }
}

extern u8 g_BerryNutsHostInteractionWithoutSpoonScript[];
extern u8 g_BerryNutsHostInteractionWithSpoonScript[];
/* Runs the host interaction that tests Spoon ownership. It chooses the no-Spoon or Spoon script, can chain
 * into the shared Spoon handoff sequence if ownership changes while the first script is active, then advances
 * the host to post-handoff phase 5. */
void f_RunBerryNutsHostSpoonHandoffDialogue(u8 *a)
{
    switch (a[6]) {
    case 0:
        if (a[0x2B] == 3) {
            if (D_800BFB07 == 0) {
                f_InitializeActorScript(a, D_8001B4DC, g_BerryNutsHostInteractionWithoutSpoonScript);
            } else {
                f_InitializeActorScript(a, D_8001B4DC, g_BerryNutsHostInteractionWithSpoonScript);
            }
            a[0x70] = 1;
            a[6]++;
            f_BeginScriptedInteractionAudio(1, 3);
        }
        break;
    case 1:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            if (D_800BFB07 != 0) {
                f_InitializeActorScript(a, D_8001B4DC, D_8011D190);
                a[0x70] = 1;
                a[6]++;
            } else {
                a[6] = 0;
                f_EndScriptedInteractionAudio();
            }
        }
        break;
    case 2:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] == 0xFF) {
            a[5] = 5;
            a[6] = 0;
            f_EndScriptedInteractionAudio();
        }
        break;
    }
}

extern u8 D_8011CDC0[];
extern u8 D_8011D0F0[];
extern u8 g_BerryNutsHostFirstVisitSequenceScript[];
extern u8 g_BerryNutsHostReturnSequenceScript[];
extern u8 g_BerryNutsHostPostHarvestDialogueScript[];
extern u8 g_BerryNutsHostHighScoreDialogueScript[];
extern u8 g_BerryNutsHostIncompleteEventDialogueScript[];
extern u8 g_BerryNutsHostCompletedEventDialogueScript[];
/* Routes the Berry Nuts host's dialogue phases, Spoon-dependent branches, minigame controller, and scripted
 * interaction audio. */
void f_UpdateBerryNutsHostDialogue(u8 *a)
{
    switch (a[5]) {
        case 0:
            switch (a[6]) {
            case 0:
                if (a[0x2B] == 3) {
                    a[6] = 1;
                    f_BeginScriptedInteractionAudio(1, 3);
                }
                break;
            case 1:
                a[6] = 2;
                f_InitializeActorScript(a, D_8001B4DC, D_8011CDC0);
                a[0x70] = 1;
                break;
            case 2:
                f_RunActorScriptInterpreter(a);
                if (a[0x70] == 0xFF) {
                    a[5] = 1;
                    a[6] = 0;
                    f_EndScriptedInteractionAudio();
                }
                break;
            }
            break;
        case 1:
            switch (a[6]) {
            case 0:
                if (a[0x2B] == 3) {
                    a[6] = 1;
                    f_BeginScriptedInteractionAudio(1, 3);
                }
                break;
            case 1:
                a[6] = 2;
                if (D_800BFA28 == 0) {
                    f_InitializeActorScript(a, D_8001B4DC, g_BerryNutsHostFirstVisitSequenceScript);
                } else {
                    f_InitializeActorScript(a, D_8001B4DC, g_BerryNutsHostReturnSequenceScript);
                }
                a[0x70] = 1;
                break;
            case 2:
                f_RunActorScriptInterpreter(a);
                break;
            }
            break;
        case 2:
            f_RunBerryNutsHostPreGameDialogue(a);
            break;
        case 3:
            switch (a[6]) {
            case 0:
                if (g_InteriorTransitionGate == 0) {
                    a[6] = 1;
                    f_BeginScriptedInteractionAudio(1, 3);
                }
                break;
            case 1:
                a[6] = 2;
                f_InitializeActorScript(a, D_8001B4DC, D_8011D0F0);
                a[0x70] = 1;
                break;
            case 2:
                f_RunActorScriptInterpreter(a);
                if (a[0x70] == 0xFF) {
                    a[5] = 1;
                    a[6] = 0;
                    f_EndScriptedInteractionAudio();
                }
                break;
            }
            break;
        case 4:
            f_RunBerryNutsHostSpoonHandoffDialogue(a);
            break;
        case 5:
            switch (a[6]) {
            case 0:
                if (a[0x2B] == 3) {
                    a[6] = 1;
                    f_BeginScriptedInteractionAudio(1, 3);
                }
                break;
            case 1:
                a[6] = 2;
                f_InitializeActorScript(a, D_8001B4DC, g_BerryNutsHostPostHarvestDialogueScript);
                a[0x70] = 1;
                break;
            case 2:
                f_RunActorScriptInterpreter(a);
                break;
            }
            break;
        case 6:
            switch (a[6]) {
            case 0:
                if (g_InteriorTransitionGate == 0) {
                    a[6] = 1;
                    f_BeginScriptedInteractionAudio(1, 3);
                }
                break;
            case 1:
                a[6] = 2;
                f_InitializeActorScript(a, D_8001B4DC, g_BerryNutsHostHighScoreDialogueScript);
                a[0x70] = 1;
                break;
            case 2:
                f_RunActorScriptInterpreter(a);
                if (a[0x70] == 0xFF) {
                    a[5] = 5;
                    a[6] = 0;
                    f_EndScriptedInteractionAudio();
                }
                break;
            }
            break;
        case 7:
            switch (a[6]) {
            case 0:
                if (g_InteriorTransitionGate == 0) {
                    a[6] = 1;
                    f_BeginScriptedInteractionAudio(1, 3);
                }
                break;
            case 1:
                a[6] = 2;
                f_InitializeActorScript(a, D_8001B4DC, g_BerryNutsHostIncompleteEventDialogueScript);
                a[0x70] = 1;
                break;
            case 2:
                f_RunActorScriptInterpreter(a);
                if (a[0x70] == 0xFF) {
                    a[5] = 5;
                    a[6] = 0;
                    f_EndScriptedInteractionAudio();
                }
                break;
            }
            break;
        case 8:
            switch (a[6]) {
            case 0:
                if (g_InteriorTransitionGate == 0) {
                    a[6] = 1;
                    f_BeginScriptedInteractionAudio(1, 3);
                }
                break;
            case 1:
                a[6] = 2;
                f_InitializeActorScript(a, D_8001B4DC, g_BerryNutsHostCompletedEventDialogueScript);
                a[0x70] = 1;
                break;
            case 2:
                f_RunActorScriptInterpreter(a);
                if (a[0x70] == 0xFF) {
                    a[5] = 5;
                    a[6] = 0;
                    f_EndScriptedInteractionAudio();
                }
                break;
            }
            break;
        case 99:
            f_UpdateBerryNutsMinigameController(a);
            a[1] = 0;
            break;
    }
}

extern u8 g_TinyMouseNpcMode6DialogueScript[];
extern u8 g_TinyMouseNpcMode6SpecialSequenceScript[];
/* Runs NPC mode 6 dialogue selected from Berry Nuts Harvest state. When Tiny Mouse's Berry Nuts is complete
 * and the village minigame latch is set, it switches to the mode-6 special sequence instead of ordinary
 * dialogue. */
void f_RunTinyMouseNpcMode6Dialogue(u8 *a)
{
    u8 *g;
    switch (a[5]) {
    case 0:
        g = (u8 *)&g_GameState;
        if (g[0x8A] == 0xFF && g[0x1E2] != 0) {
            a[5] = 1;
            a[0] = 2;
            break;
        }
        switch (a[6]) {
        case 0:
            if (a[0x2B] == 3) {
                a[6] = 1;
                f_BeginScriptedInteractionAudio(1, 3);
            }
            break;
        case 1:
            a[6] = 2;
            f_InitializeActorScript(a, D_8001B4DC, g_TinyMouseNpcMode6DialogueScript);
            g = (u8 *)&g_GameState;
            if (g[0x8C] == 0xFF) {
                a[0x7A] = 0xE;
            } else if (g[0x8C] != 0) {
                a[0x7A] = 0xA;
            } else if (g[0x8B] != 0) {
                a[0x7A] = 4;
            } else {
                a[0x7A] = 4;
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
        }
        break;
    case 1:
        switch (a[6]) {
        case 0:
            a[6] = 1;
            f_InitializeActorScript(a, D_8001B4DC, g_TinyMouseNpcMode6SpecialSequenceScript);
            a[0x70] = 1;
            break;
        case 1:
            f_RunActorScriptInterpreter(a);
            if (a[0x70] == 0xFF) {
                a[6]++;
            }
            break;
        case 2:
            break;
        }
        break;
    }
}

extern u8 D_8011CBB4[];
extern u8 g_TinyMouseNpcMode3DialogueScript[];
void f_UpdateTinyMouseVillageLinkedShadow();
/* Main Tiny Mouse Village NPC lifecycle. Selects dialogue and animation by actor mode, event state, minigame
 * result, and Berry Nuts top-score threshold. */
void f_UpdateTinyMouseVillageNpcActor(u8 *a)
{
    s8 **g;
    u8 *p;
    u8 *s;
    u8 v;
    u8 k;

    switch (a[4]) {
    case 0:
        g = g_FileTable;
        if (f_InitializeMultiPartActorModel(a, 0xF, g[0x12], D_8011CBB4) != 0) {
            break;
        }
        *(s8 **)(a + 0x3C) = g[0x13];
        a[0] = 9;
        H(a, 0x80) = 0xB4;
        H(a, 0x82) = 0x168;
        H(a, 0x84) = 0x50;
        H(a, 0x86) = 0x90;
        a[0x2B] = 0;
        a[0x29] = 0;
        a[4]++;
        p = f_SpawnLinkedActorShadow(a);
        if (p != NULL) {
            *(void **)(p + 0x1C) = f_UpdateTinyMouseVillageLinkedShadow;
        }
        switch (a[3]) {
        case 1:
            if (g_MinigameMenu & 0x80) {
                a[4] = 3;
                break;
            }
            f_StartActorSkeletalAnimation(a, D_8001B4DC, 5);
            break;
        case 2:
            if (g_MinigameMenu & 0x80) {
                a[4] = 3;
                break;
            }
            f_StartActorSkeletalAnimation(a, D_8001B4DC, 9);
            break;
        case 3:
            if (g_MinigameMenu & 0x80) {
                a[4] = 3;
                break;
            }
            f_StartActorSkeletalAnimation(a, D_8001B4DC, 8);
            f_SetActorPartModel(*(void **)(a + 0xDC), 0x12, 0x15);
            break;
        case 4:
            if (g_MinigameMenu & 0x80) {
                a[4] = 3;
                break;
            }
            f_StartActorSkeletalAnimation(a, D_8001B4DC, 3);
            break;
        case 5:
            s = (u8 *)&g_GameState;
            v = s[0x153];
            if (v & 0x80) {
                D_800BF858 = 0x708;
                a[5] = 0x63;
            } else {
                s[0x1E2] = 0;
                if (v == 0) {
                    if (s[0x8C] != 0) {
                        a[5] = 5;
                    } else if (s[0x8B] != 0) {
                        a[5] = 4;
                    } else if (s[0x8A] != 0) {
                        a[5] = 1;
                    } else {
                        a[5] = 0;
                    }
                } else if (v == 1 || v == 3) {
                    k = s[0x8C];
                    if (k == 0xFF) {
                        a[5] = 8;
                    } else if (k != 0) {
                        if (*(u16 *)(s + 0x1B4) >= 0xC8) {
                            a[5] = 6;
                        } else {
                            a[5] = 7;
                        }
                    } else {
                        a[5] = 2;
                    }
                } else {
                    k = s[0x8C];
                    if (k == 0xFF) {
                        a[5] = 8;
                    } else if (k != 0) {
                        if (*(u16 *)(s + 0x1B4) >= 0xC8) {
                            a[5] = 6;
                        } else {
                            a[5] = 7;
                        }
                    } else {
                        a[5] = 3;
                    }
                }
                g_MinigameMenu = 0;
            }
            f_StartActorSkeletalAnimation(a, D_8001B4DC, 0);
            H(a, 0x56) = 0x600;
            break;
        case 6:
            if (g_MinigameMenu & 0x80) {
                a[4] = 3;
                break;
            }
            f_StartActorSkeletalAnimation(a, D_8001B4DC, 5);
            break;
        }
        break;
    case 1:
        f_TestAndQueueActorForRender(a);
        switch (a[3]) {
        case 1:
            f_RunTinyMouseNpcMode1DialogueAndArrival(a);
            break;
        case 2:
            f_RunTinyMouseNpcMode2Dialogue(a);
            break;
        case 3:
            switch (a[6]) {
            case 0:
                if (a[0x2B] == 3) {
                    a[6] = 1;
                    f_BeginScriptedInteractionAudio(1, 3);
                }
                break;
            case 1:
                a[6] = 2;
                f_InitializeActorScript(a, D_8001B4DC, g_TinyMouseNpcMode3DialogueScript);
                a[0x70] = 1;
                break;
            case 2:
                f_RunActorScriptInterpreter(a);
                if (a[0x70] == 0xFF) {
                    a[6] = 0;
                    f_EndScriptedInteractionAudio();
                }
                break;
            }
            break;
        case 4:
            f_RunTinyMouseNpcMode4Dialogue(a);
            break;
        case 5:
            f_UpdateBerryNutsHostDialogue(a);
            if (H(a, 0xE) == 1) {
                s16 m = H(*(u8 **)(a + 0x38), 2);
                if (m == 1) {
                    f_PlaySoundEffect(0x10, -3, 0);
                } else if (m == 2) {
                    f_PlaySoundEffect(0x81, 6, 0);
                }
            }
            break;
        case 6:
            f_RunTinyMouseNpcMode6Dialogue(a);
            break;
        }
        f_AdvanceActorAnimationAndStoreCompletion(a);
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

s32 func_80114EAC(u8 *a)
{
    u8 *t;

    if (a[3] == 4) {
        *(s16 *)(a + 0x36) += 0xC;
    } else {
        *(s16 *)(a + 0x2E) += 0xC;
    }
    t = g_Tomba;
    *(s16 *)(t + 0x2E) = *(s16 *)(a + 0x2E);
    *(s16 *)(t + 0x32) = *(s16 *)(a + 0x32) + (s16)(*(s16 *)(a + 0x8A) - 100);
    *(s16 *)(t + 0x36) = *(s16 *)(a + 0x36);
    return 0;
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
#define T2_stflg(r0) __asm__ volatile("cfc2 $12, $31;" "nop;" "sw $12, 0( %0 )" : : "r"(r0) : "$12", "memory")
#define T2_stopz(r0) __asm__ volatile("swc2 $24, 0( %0 )" : : "r"(r0) : "memory")
#define T2_stsxy3_gt3(r0)                                                                                              \
    __asm__ volatile("swc2 $12, 8( %0 );" "swc2 $13, 20( %0 );" "swc2 $14, 32( %0 )" : : "r"(r0) : "memory")
#define T2_stsz1(r0) __asm__ volatile("swc2 $17, 0( %0 )" : : "r"(r0) : "memory")
#define T2_stsz2(r0) __asm__ volatile("swc2 $18, 0( %0 )" : : "r"(r0) : "memory")
#define T2_stsz3(r0) __asm__ volatile("swc2 $19, 0( %0 )" : : "r"(r0) : "memory")
extern void *g_UiPrimitiveCursor;
extern s16 g_TombaX;
extern s16 g_TombaY;
extern s16 g_TombaZ;
#define F_lddp(r0) __asm__ volatile("mtc2 %0, $8" : : "r"(r0))
#define F_ldrgb(r0) __asm__ volatile("mtc2 %0, $6" : : "r"(*(r0)))
#define F_dpcs() __asm__ volatile("nop;" "nop;" ".word 0x4A780010")
#define F_strgb2(r0) __asm__ volatile("swc2 $22, 0( %0 )" : : "r"(r0) : "memory")
#define FOG_4F1C(c, X, Y, Z) \
    { \
    u32 *q = (c); s32 x = (X); s32 y = (Y); s32 z = (Z); \
 \
    s32 s = g_ScratchVectorA[1]; \
    s32 co; \
    register s32 p1 __asm__("$9"); s32 p2; \
    s32 dx, a, b, d, t; \
    dx = x - g_TombaX; \
    z -= g_TombaZ; \
    co = g_ScratchVectorA[0]; \
    { register s32 m __asm__("$9"); m = dx * s; a = m + z * co; } \
    a >>= 12; \
    b = -dx * co + z * s; \
    b >>= 12; \
    a <<= 1; \
    b <<= 1; \
    if (b < 0) { \
        b <<= 1; \
    } \
    p1 = a * s; \
    p2 = b * co; \
    __asm__ volatile(""); \
    dx = p1 - p2; \
    dx >>= 12; \
    z = a * co + b * s; \
    z >>= 12; \
    if (dx < 0) { \
        dx = -dx; \
    } \
    if (z < 0) { \
        z = -z; \
    } \
    if (dx < z) { \
        dx ^= z; \
        z ^= dx; \
        dx ^= z; \
    } \
    t = z + (z >> 1); \
    d = dx - (dx >> 5) - (dx >> 7) + (t >> 2) + (t >> 6); \
    d -= d >> 2; \
    d += abs(y - g_TombaY - 0x100); \
    if (d < 0) { \
        d = 0; \
    } \
    F_lddp(d); \
    F_ldrgb(c); \
    F_dpcs(); \
    F_strgb2(q); \
    }
u32 *func_80114F1C(u32 *f, u32 *ot, s32 n)
{
    s32 sz[3];
    s32 *otz = (s32 *)0x1F800004;
    T2PolyGT3 *p = g_UiPrimitiveCursor;
    s32 *flg = (s32 *)0x1F800000;
    u32 c;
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
                    *otz = e >> 2;
                    if ((u32)(*otz + 0x18F) < 0x1B7) {
                        *otz = 0x28;
                    }
                    do { e = *otz >> 10;
                    *otz = (*otz >> e) + (e << 9);
                    if ((u32)(*otz - 4) >= 0x7FC) {
                        *otz = -1;
                    } } while (0);
                    if (*otz >= 0) {
                        p->uv2 = ((u16 *)f)[0x11];
                        FOG_4F1C(&p->rgb0, ((s16 *)f)[0x8], ((s16 *)f)[0x9], ((s16 *)f)[0xA]);
                        FOG_4F1C(&p->rgb1, ((s16 *)f)[0xC], ((s16 *)f)[0xD], ((s16 *)f)[0xB]);
                        FOG_4F1C(&p->rgb2, ((s16 *)f)[0xE], ((s16 *)f)[0xF], ((s16 *)f)[0x10]);
                        __asm__("" : : "r"(ot));
                        o = ot + *otz;
                        p->tag = *o | 0x09000000;
                        *o = (u32)p;
                        __asm__ volatile("" : : "r"(p));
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
#define T2_rtpt() __asm__ volatile(".word 0x4A280030")
#define T2_nclip() __asm__ volatile(".word 0x4B400006")
#define T2_stflg(r0) __asm__ volatile("cfc2 $12, $31;" "nop;" "sw $12, 0( %0 )" : : "r"(r0) : "$12", "memory")
#define T2_stopz(r0) __asm__ volatile("swc2 $24, 0( %0 )" : : "r"(r0) : "memory")
#define T2_stsxy(r0) __asm__ volatile("swc2 $14, 0( %0 )" : : "r"(r0) : "memory")
#define T2_stsxy3_gt4(r0)                                                                                              \
    __asm__ volatile("swc2 $12, 8( %0 );" "swc2 $13, 20( %0 );" "swc2 $14, 32( %0 )" : : "r"(r0) : "memory")
#define T2_stsz0(r0) __asm__ volatile("swc2 $16, 0( %0 )" : : "r"(r0) : "memory")
#define T2_stsz1(r0) __asm__ volatile("swc2 $17, 0( %0 )" : : "r"(r0) : "memory")
#define T2_stsz2(r0) __asm__ volatile("swc2 $18, 0( %0 )" : : "r"(r0) : "memory")
#define T2_stsz3(r0) __asm__ volatile("swc2 $19, 0( %0 )" : : "r"(r0) : "memory")
#define F_lddp(r0) __asm__ volatile("mtc2 %0, $8" : : "r"(r0))
#define F_ldrgb(r0) __asm__ volatile("mtc2 %0, $6" : : "r"(*(r0)))
#define F_dpcs() __asm__ volatile("nop;" "nop;" ".word 0x4A780010")
#define F_strgb2(r0) __asm__ volatile("swc2 $22, 0( %0 )" : : "r"(r0) : "memory")
#define FOG_562C(c, X, Y, Z) \
    { \
    u32 *q = (c); s32 x = (X); s32 y = (Y); s32 z = (Z); \
 \
    s32 s = g_ScratchVectorA[1]; \
    s32 co; \
    register s32 p1 __asm__("$9"); s32 p2; \
    s32 dx, a, b, d, t; \
    dx = x - g_TombaX; \
    z -= g_TombaZ; \
    co = g_ScratchVectorA[0]; \
    { register s32 m __asm__("$9"); m = dx * s; a = m + z * co; } \
    a >>= 12; \
    b = -dx * co + z * s; \
    b >>= 12; \
    a <<= 1; \
    b <<= 1; \
    if (b < 0) { \
        b <<= 1; \
    } \
    p1 = a * s; \
    p2 = b * co; \
    __asm__ volatile(""); \
    dx = p1 - p2; \
    dx >>= 12; \
    z = a * co + b * s; \
    z >>= 12; \
    if (dx < 0) { \
        dx = -dx; \
    } \
    if (z < 0) { \
        z = -z; \
    } \
    if (dx < z) { \
        dx ^= z; \
        z ^= dx; \
        dx ^= z; \
    } \
    t = z + (z >> 1); \
    d = dx - (dx >> 5) - (dx >> 7) + (t >> 2) + (t >> 6); \
    d -= d >> 2; \
    d += abs(y - g_TombaY - 0x100); \
    if (d < 0) { \
        d = 0; \
    } \
    F_lddp(d); \
    F_ldrgb(c); \
    F_dpcs(); \
    F_strgb2(q); \
    }
u32 *func_8011562C(u32 *f, u32 *ot, s32 n)
{
    s32 sz[4];
    s32 *otz = (s32 *)0x1F800004;
    T2PolyGT4 *p = g_UiPrimitiveCursor;
    s32 *flg = (s32 *)0x1F800000;
    u32 c;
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
                        T2_stsz0(&sz[0]);
                        T2_stsz1(&sz[1]);
                        T2_stsz2(&sz[2]);
                        T2_stsz3(&sz[3]);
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
                        *otz = b >> 2;
                        if ((u32)(*otz + 0x18F) < 0x1B7) {
                            *otz = 0x28;
                        }
do {                         e = *otz >> 10;
                        *otz = (*otz >> e) + (e << 9);
                        if ((u32)(*otz - 4) >= 0x7FC) {
                            *otz = -1;
                        } } while (0);
                        if (*otz >= 0) {
                            v = f[4];
                            p->uv2 = v;
                            p->uv3 = (u32)v >> 16;
                            FOG_562C(&p->rgb0, ((s16 *)f)[0xA], ((s16 *)f)[0xB], ((s16 *)f)[0xC]);
                            FOG_562C(&p->rgb1, ((s16 *)f)[0xE], ((s16 *)f)[0xF], ((s16 *)f)[0xD]);
                            FOG_562C(&p->rgb2, ((s16 *)f)[0x10], ((s16 *)f)[0x11], ((s16 *)f)[0x12]);
                            FOG_562C(&p->rgb3, ((s16 *)f)[0x14], ((s16 *)f)[0x15], ((s16 *)f)[0x13]);
                            o = ot + *otz;
                            p->tag = *o | 0x0C000000;
                            *o = (u32)p;
                            __asm__ volatile("");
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

typedef struct { u8 pad[0x56]; s16 h56; } G7E80;
typedef struct { u8 pad[0x3C]; s32 t[3]; } CamD0;
#define gte_ldfcdir(r0, r1, r2) __asm__ volatile("ctc2	%0, $21;" "ctc2	%1, $22;" "ctc2	%2, $23" : : "r"(r0), "r"(r1), "r"(r2))
extern G7E80 g_Tomba_G7E80;
extern s32 g_RenderOrderingTables;
void func_80115F1C(u8 *a)
{
    u8 *rs_cb = a;
    struct { s16 m[3][3]; s32 t[3]; } m;
    u16 *p;
    u16 *end;
    u8 *c;
    s32 ot;
    u32 w;
    u32 *e;

    if (rs_cb[6] == 0) {
        return;
    }
    gte_ldfcdir(0, 0, 0);
    g_ScratchVectorA[0] = -rcos(g_Tomba_G7E80.h56);
    g_ScratchVectorA[1] = -rsin(g_Tomba_G7E80.h56);
    p = (u16 *)(rs_cb + 0x10);
    c = g_ViewMatrix;
    end = (u16 *)(rs_cb + (rs_cb[6] * 2 + 0x10));
    ot = g_RenderOrderingTables;
    rs_cb = *(u8 **)(rs_cb + 0xC);
    func_80051B34(c, &m);
    do {
        c -= 0x28;
    } while (0);
    m.t[0] = *(s32 *)(c + 0x3C);
    {
        s32 y = *(s32 *)(c + 0x40) - D_1F800240;
        s32 z = *(s32 *)(c + 0x44);
        m.t[1] = y;
        m.t[2] = z;
    }
    gte_SetRotMatrix(&m);
    gte_SetTransMatrix(&m);
    for (; p < end; p++) {
        s32 r;
        a = rs_cb;
        e = (u32 *)(a + *p * 4);
        w = *e++;
        r = func_80114F1C(e, ot, w & 0xFF);
        w >>= 16;
        func_8011562C(r, ot, w & 0xFF);
    }
}

#define Q_lddp(r0) __asm__ volatile("mtc2 %0, $8" : : "r"(r0))
#define Q_ldrgb(r0) __asm__ volatile("mtc2 %0, $6" : : "r"(r0))
#define Q_dpcs() __asm__ volatile("nop;" "nop;" ".word 0x4A780010")
#define Q_strgb2(r0) __asm__ volatile("swc2 $22, 0( %0 )" : : "r"(r0) : "memory")
void func_801160A4(s32 x, s32 y, s32 z, u32 *c)
{
    u8 *g = g_Tomba;
    s32 co = -rcos(*(s16 *)(g + 0x56));
    s32 s = -rsin(*(s16 *)(g + 0x56));
    s32 a, b, d, t;
    s32 p1, p2;
    x -= g_TombaX;
    z -= g_TombaZ;
    a = x * s + z * co;
    a >>= 12;
    b = -x * co + z * s;
    b >>= 12;
    a <<= 1;
    b <<= 1;
    if (b < 0) {
        b <<= 1;
    }
    p1 = a * s;
    p2 = b * co;
    __asm__ volatile("");
    x = p1 - p2;
    x >>= 12;
    z = a * co + b * s;
    z >>= 12;
    if (x < 0) {
        x = -x;
    }
    if (z < 0) {
        z = -z;
    }
    if (x < z) {
        x ^= z;
        z ^= x;
        x ^= z;
    }
    t = z + (z >> 1);
    d = x - (x >> 5) - (x >> 7) + (t >> 2) + (t >> 6);
    d -= d >> 2;
    d += abs(y - g_TombaY - 0x100);
    if (d < 0) {
        d = 0;
    }
    Q_lddp(d);
    Q_ldrgb(*c);
    Q_dpcs();
    Q_strgb2(c);
}

void func_8011626C(s32 x, s32 y, s32 z, u32 *c)
{
    s16 *m = g_ScratchVectorA;
    s32 s = m[1];
    s32 co;
    s32 q; s32 dx, dz, a, b, d, dy, t;
    dx = x - g_TombaX;
    z -= g_TombaZ;
    co = m[0];
    a = dx * s + z * co;
    a >>= 12;
    b = -dx * co + z * s;
    b >>= 12;
    a <<= 1;
    b <<= 1;
    if (b < 0) {
        b <<= 1;
    }
    z = a * s;
    q = b * co;
    __asm__ volatile("");
    dx = z - q;
    dx >>= 12;
    z = a * co + b * s;
    z >>= 12;
    if (dx < 0) {
        dx = -dx;
    }
    if (z < 0) {
        z = -z;
    }
    if (dx < z) {
        dx ^= z;
        z ^= dx;
        dx ^= z;
    }
    t = z + (z >> 1);
    d = dx - (dx >> 5) - (dx >> 7) + (t >> 2) + (t >> 6);
    d -= d >> 2;
    d += abs(y - g_TombaY - 0x100);
    if (d < 0) {
        d = 0;
    }
    Q_lddp(d);
    Q_ldrgb(*c);
    Q_dpcs();
    Q_strgb2(c);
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
#define T2_rtpt() __asm__ volatile(".word 0x4A280030")
#define T2_nclip() __asm__ volatile(".word 0x4B400006")
#define T2_stflg(r0) __asm__ volatile("cfc2 $12, $31;" "nop;" "sw $12, 0( %0 )" : : "r"(r0) : "$12", "memory")
#define T2_stopz(r0) __asm__ volatile("swc2 $24, 0( %0 )" : : "r"(r0) : "memory")
#define T2_stotz(r0) __asm__ volatile("swc2 $7, 0( %0 )" : : "r"(r0) : "memory")
#define T2_stsz1(r0) __asm__ volatile("swc2 $17, 0( %0 )" : : "r"(r0) : "memory")
#define T2_stsz2(r0) __asm__ volatile("swc2 $18, 0( %0 )" : : "r"(r0) : "memory")
#define T2_stsz3(r0) __asm__ volatile("swc2 $19, 0( %0 )" : : "r"(r0) : "memory")
extern void *g_UiPrimitiveCursor;
#define K_lddp(r0) __asm__ volatile("mtc2 %0, $8" : : "r"(r0))
#define K_ldrgb(r0) __asm__ volatile("lw $24, %0;" "nop;" "mtc2 $24, $6" : : "m"(*(r0)) : "$24")
#define K_dpcs() __asm__ volatile("nop;" "nop;" ".word 0x4A780010")
#define K_strgb2(r0) __asm__ volatile("swc2 $22, 0( %0 )" : : "r"(r0) : "memory")
static inline void K_depth(u32 *c, s32 *z)
{
    K_lddp(*z * 2);
    K_ldrgb(c);
    K_dpcs();
    K_strgb2(c);
}
u32 *func_801163E0(u32 *f, u32 *ot, s32 n)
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
                        K_depth(&p->rgb0, otz);
                        K_depth(&p->rgb1, otz);
                        K_depth(&p->rgb2, otz);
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
static inline void K_depth_4647(s32 z, u32 *c)
{
    K_lddp(z * 2);
    K_ldrgb(c);
    K_dpcs();
    K_strgb2(c);
}
u32 *func_80116708(u32 *f, u32 *ot, s32 n)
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
                                K_depth_4647(*otz, &p->rgb0);
                                K_depth_4647(*otz, &p->rgb1);
                                K_depth_4647(*otz, &p->rgb2);
                                K_depth_4647(*otz, &p->rgb3);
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

#define AREA_gte_lddp(r0) __asm__ volatile("mtc2	%0, $8" : : "r"(r0))
#define AREA_gte_ldrgb_r(r0) __asm__ volatile("mtc2	%0, $6" : : "r"(r0))
#define AREA_gte_dpcs() __asm__ volatile("nop;" "nop;" ".word 0x4A780010")
#define AREA_gte_strgb(r0) __asm__ volatile("swc2	$22, 0( %0 )" : : "r"(r0) : "memory")
void func_80116AE8(s32 d, u32 *p) {
    AREA_gte_lddp(d * 2);
    AREA_gte_ldrgb_r(*p);
    AREA_gte_dpcs();
    AREA_gte_strgb(p);
}

void func_80116B14(u32 *a, s32 b)
{
    u8 pad[0x20];
    u32 w;
    u32 *q;

    if (g_AreaSection < 4) {
        func_800803DC();
    } else {
        q = a;
        a += 4;
        gte_ldfcdir(0, 0, 0);
        w = *q;
        func_80116708(func_801163E0(a, b, w & 0xFFFF), b, w >> 16);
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
void func_80116B9C(u8 *a)
{
    T2Pt32 v0, v1, v2;
    T2CamD0 *c;
    s32 ang, r, dx, dz;
    u16 t;

    if (g_AreaSection < 4) {
        a[6] = 0;
        return;
    }
    c = &g_Camera_T2CamD0;
    t = c->ry;
    D_800A3F90 = 0x2800;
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
    func_80116E68(a, &v0, &v1, &v2);
}

#define GH(p, o) (*(s16 *)((u8 *)(p) + (o)))
typedef struct { u8 pad[0x10]; u16 cells[1]; } GridCellList;
static inline void tri_span_e610(u8 *a, s32 y, s32 l, s32 r) {
    s32 x;
    s16 *p;
    s32 off;

    if (y >= 0 && y < GH(a, 0xA)) {
        if (r >= GH(a, 8)) r = GH(a, 8) - 1;
        x = l;
        if (x < 0) x = 0;
        p = (s16 *)g_FileTable[8];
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
void func_80116E68(u8 *a, s32 *p0, s32 *p1, s32 *p2) {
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
void func_801173A8(u8 *a)
{
    u16 *p = g_FileTableEntry8;
    u16 t;

    *(u16 **)(a + 0xC) = p;
    *(u16 *)(a + 8) = p[0];
    t = p[1];
    a[7] = 0;
    *(u16 *)(a + 0xA) = t;
}

typedef struct { u16 a, b; } Range;
extern Range D_8011D888[];
extern Range D_8011D8A0[];
extern Range D_8011D8EC[];
extern Range D_8011D908[];
extern Range D_8011D94C[];
extern u8 *g_AreaVoiceDiscBaseSector;
void func_801173D4(s16 kind, s16 idx)
{
    Range *t;
    s32 n, base;
    u8 *p;
    switch (kind) {
    case 0:
        t = D_8011D888;
        n = 3;
        base = 0;
        break;
    case 1:
        t = D_8011D8A0;
        n = 0x13;
        base = 0;
        break;
    case 2:
        t = D_8011D8EC;
        n = 0x14;
        base = 0;
        break;
    case 3:
        t = D_8011D908;
        n = 0xA;
        base = 0;
        break;
    case 4:
        t = D_8011D94C;
        n = 0x11;
        base = 0;
        break;
    default:
        return;
    }
    p = g_AreaVoiceDiscBaseSector + t[idx].a * 32 + base * 32;
    f_StartStreamedAudioRange(n, p, p + (t[idx].b + 1) * 32, 0);
}

extern s16 g_ResidentMusicVabId;
extern M2C_UNK D_8011D5D0;
extern M2C_UNK D_8011D774;
void func_801174B0(void) {
    f_OpenSequencedMusicSlot(0xC, &D_8011D5D0, 0x10, g_ResidentMusicVabId);
    f_OpenSequencedMusicSlot(0xB, &D_8011D774, 0x10, g_ResidentMusicVabId);
}

void func_80117500(u8 *a, s32 *b) {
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
        i = D_8011FC18[1] > D_8011FC18[0];
        break;
    case 5:
        i = (D_8011FC18[2] > D_8011FC18[0]) * 2;
        break;
    case 9:
        i = 0;
        if (D_8011FC18[3] > D_8011FC18[0]) {
            i = 3;
        }
        break;
    case 6:
        i = 1;
        if (D_8011FC18[2] > D_8011FC18[1]) {
            i = 2;
        }
        break;
    case 10:
        i = 1;
        if (D_8011FC18[3] > D_8011FC18[1]) {
            i = 3;
        }
        break;
    case 12:
        i = 2;
        if (D_8011FC18[3] > D_8011FC18[2]) {
            i = 3;
        }
        break;
    case 11:
        if (D_8011FC18[3] > D_8011FC18[0]) {
            i = 1;
            if (D_8011FC18[3] > D_8011FC18[1]) {
                i = 3;
            }
        } else {
            i = D_8011FC18[1] > D_8011FC18[0];
        }
        break;
    case 13:
        if (D_8011FC18[3] > D_8011FC18[0]) {
            i = 2;
            if (D_8011FC18[3] > D_8011FC18[2]) {
                i = 3;
            }
        } else {
            i = (D_8011FC18[2] > D_8011FC18[0]) * 2;
        }
        break;
    case 14:
        if (D_8011FC18[3] > D_8011FC18[1]) {
            i = 2;
            if (D_8011FC18[3] > D_8011FC18[2]) {
                i = 3;
            }
        } else {
            i = 1;
            if (D_8011FC18[2] > D_8011FC18[1]) {
                i = 2;
            }
        }
        break;
    case 7:
        if (D_8011FC18[2] > D_8011FC18[0]) {
            i = 1;
            if (D_8011FC18[2] > D_8011FC18[1]) {
                i = 2;
            }
        } else {
            i = D_8011FC18[1] > D_8011FC18[0];
        }
        break;
    case 15:
    default:
        m = D_8011FC18[0];
        i = 0;
        for (j = 1; j < 4; j++) {
            v = &D_8011FC18[j];
            if (m < *v) {
                i = j;
                m = *v;
            }
        }
        break;
    }
    m = D_8011FC18[i];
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
extern ColTable D_8011FBF4;
extern ColTable D_8011FC00;
extern s32 D_8011FC28[];
extern u8 g_InsideWeaponlessInterior;
extern s32 D_1F8001C8[];
extern u16 g_GroundFlags;
s32 func_8011778C(s32 *pos, s16 *off)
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
        t = &D_8011FBF4;
    } else {
        t = &D_8011FC00;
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
                            D_8011FC28[j] = d;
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
                                D_8011FC18[0] = D_8011FC28[0];
                                D_8011FC18[1] = D_8011FC28[1];
                                D_8011FC18[2] = D_8011FC28[2];
                                D_8011FC18[3] = D_8011FC28[3];
                            }
                        }
                    }
                }
            } while (list[++m] != 0xFFFF);
        }
        if (hit == NULL) {
            break;
        }
        func_80117500(hit, v);
        ret = 1;
        found[n++] = hit;
    }
    pos[0] = v[0] - (off[0] << 16);
    pos[2] = v[2] - (off[2] << 16);
    return ret;
}

s32 func_80117B24(s32 *pos, s16 *off, s16 flag)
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
        t = &D_8011FBF4;
    } else {
        t = &D_8011FC00;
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
                    D_8011FC28[j] = d;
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

s32 func_80117DE8(s32 *pos, s16 *off)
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
        t = &D_8011FBF4;
    } else {
        t = &D_8011FC00;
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
                D_8011FC28[j] = d;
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

#define U(p, o) (*(u16 *)((u8 *)(p) + (o)))
s32 func_80118054(u8 *a)
{
    u8 *t = g_Tomba;
    u8 *p;
    s32 ang;
    u16 b;

    switch (a[0x78]) {
    case 0: {
        u16 az = U(a, 0x76);
        u16 tz = U(t, 0x36);
        u16 ax = U(a, 0x74);
        u16 tx = U(t, 0x2E);
        s16 dz = az - tz;
        s16 dx = ax - tx;

        if (dz * dz + dx * dx < H(a, 0x68) * H(a, 0x68)) {
            U(t, 0x2E) = ax;
            U(t, 0x36) = U(a, 0x76);
            return 1;
        }
        ang = ratan2((s16)tz - (s16)az, (s16)ax - (s16)tx) & 0xFFF;
        b = ang;
        switch (H(a, 0x66)) {
        case -1:
            H(t, 0x56) = ang;
        case 0:
            a[0x78] = 2;
            break;
        case 2:
            b = (ang + 0x800) & 0xFFF;
        default:
            H(a, 0x66) = b;
            a[0x78]++;
            break;
        }
        if (H(a, 0x72) == 0) {
            t[5] = 0x27;
            t[6] = 0;
        }
        break;
    }
    case 1:
        if (f_StepActorYawTowardAngle(t, H(a, 0x66), 0x100) != 0) {
            a[0x78]++;
        }
        break;
    case 2:
        if (H(a, 0x72) == 1) {
            f_SetTombaAnimationIfChanged(t, 0xCE, 4);
        }
        a[0x78]++;
    case 3:
        if ((H(t, 0x44) = H(a, 0x64) >> 8) == 0) {
            H(t, 0x44) = 10;
        }
        H(a, 0x64) = SquareRoot0((s16)(U(a, 0x76) - U(t, 0x36)) * (s16)(U(a, 0x76) - U(t, 0x36)) +
                                   (s16)(U(a, 0x74) - U(t, 0x2E)) * (s16)(U(a, 0x74) - U(t, 0x2E)));
        if ((H(a, 0x64) = H(a, 0x64) / H(t, 0x44)) == 0) {
            H(a, 0x64) = 1;
        }
        H(a, 0x64) = 0x1000 / H(a, 0x64);
        H(a, 0x66) = 0x1000;
        H(a, 0x74) -= U(t, 0x2E);
        H(a, 0x76) -= U(t, 0x36);
        a[0x78]++;
        break;
    case 4:
        p = *(u8 **)(a + 0x6C);
        if ((H(a, 0x66) -= H(a, 0x64)) <= 0) {
            H(a, 0x66) = 0;
        }
        H(t, 0x2E) = U(p, 4) - H(a, 0x66) * H(a, 0x74) / 4096;
        H(t, 0x36) = U(p, 6) - H(a, 0x66) * H(a, 0x76) / 4096;
        if (H(a, 0x66) == 0) {
            H(t, 0x44) = 0;
            if (H(a, 0x72) == 1) {
                f_SetTombaAnimationIfChanged(t, 0xCD, 4);
            }
            return 1;
        }
        break;
    }
    return 0;
}

extern u16 g_TombaX_s8Array;
extern u16 g_TombaZ_s8Array;
s32 f_UpdateTinyMouseVillageEntranceActor(u8 *a)
{
    u8 *t = g_Tomba;
    u16 dx = g_TombaX_s8Array - U(a, 0x2E);
    u16 dz = g_TombaZ_s8Array - U(a, 0x36);
    s16 ang;

    switch (a[0x78]) {
    case 0: {
        s16 sz = dz;
        s16 sx = dx;
        s16 e;

        ang = ratan2(-sz, sx) & 0xFFF;
        H(a, 0x64) = ang;
        if (ang == H(a, 0x72)) {
            return 1;
        }
        H(a, 0x66) = SquareRoot0(sx * sx + sz * sz);
        e = U(a, 0x72) + U(a, 0x74);
        if (e > 0x1000 && e - 0x1000 >= H(a, 0x64)) {
            H(a, 0x64) += 0x1000;
        }
        if (H(a, 0x72) < H(a, 0x64) && H(a, 0x64) <= e) {
            H(a, 0x76) *= -1;
        } else if (e < H(a, 0x64)) {
            H(a, 0x64) -= 0x1000;
        }
        t[5] = 0x27;
        t[6] = 0;
        H(t, 0x44) = 10;
        a[0x78]++;
        break;
    }
    case 1:
        H(a, 0x64) += U(a, 0x76);
        if (H(a, 0x76) >= 0) {
            if (H(a, 0x64) >= H(a, 0x72)) {
                H(a, 0x64) = H(a, 0x72);
                H(t, 0x44) = 0;
            }
            ang = ratan2(-(s16)dz, (s16)dx) + 0x400;
        } else {
            if (H(a, 0x72) >= H(a, 0x64)) {
                H(a, 0x64) = H(a, 0x72);
                H(t, 0x44) = 0;
            }
            ang = ratan2(-(s16)dz, (s16)dx) - 0x400;
        }
        H(t, 0x56) = ang;
        H(t, 0x2E) = U(a, 0x2E) + rcos(-H(a, 0x64)) * H(a, 0x66) / 4096;
        H(t, 0x36) = U(a, 0x36) + rsin(-H(a, 0x64)) * H(a, 0x66) / 4096;
        if (H(t, 0x44) == 0) {
            return 1;
        }
        break;
    }
    return 0;
}
