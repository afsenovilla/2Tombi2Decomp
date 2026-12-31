#include "common.h"
#include "game.h"
#include "m2c.h"

#define S(p, o) (*(s16 *)((u8 *)(p) + (o)))
#define U(p, o) (*(u16 *)((u8 *)(p) + (o)))
extern u8 g_ScriptedInteractionMode;
extern u16 D_1F80018C;
extern u16 D_1F80018E;
extern u16 D_1F80008C;
extern u8 D_800BF840;

void func_801090C4(u8 *a, u8 *b) {
    s32 t;
    s16 base;
    s32 r;
    s32 w;
    if (S(a, 0x17E) & 0x8200) {
        return;
    }
    if (f_TestActorCylinderOverlapWithRadius(a, b, S(b, 0x80) << 2) == 0) {
        return;
    }
    b[0x2B] = 1;
    if (g_ScriptedInteractionMode == 0) {
        base = U(a, 0x140) - 0x400;
        r = ratan2(-(s16)(U(b, 0x36) - U(a, 0x36)), (s16)(U(b, 0x2E) - U(a, 0x2E))) << 4;
        if (__builtin_abs((s16)(r - (base << 4))) < 0x1000) {
            D_1F80018E = 0x4100;
            D_1F80018C = U(a, 0x140) - 0x400;
            D_800BF840 = 0x42;
        } else {
            w = U(a, 0x140) + 0x400;
            if (__builtin_abs((s16)(r - (w << 4))) < 0x1000) {
                D_1F80018C = w;
                D_1F80018E = 0x4200;
                D_800BF840 = 0x43;
            }
        }
    }
    if (D_1F80008C <= S(a, 0x80) + S(b, 0x80) + 0x50) {
        b[0x2B] = 2;
    }
}

extern u8 **g_ActorListC;
extern u8 g_ActorListCCount;
extern u8 g_ActorLoopCount2;
extern u8 g_ActorLoopCount_u8;
extern u8 g_ActorListBCount;
extern u8 **g_ActorListA;
extern u8 g_ActorListACount;
#define TOWER_SCAN_LIST(e)                                          \
    {                                                    \
        u8 **m;                                          \
        u8 *o;                                           \
        g_ActorLoopCount_u8 = g_ActorListBCount;                         \
        while (g_ActorLoopCount_u8 != 0) {                        \
            g_ActorLoopCount_u8--;                                \
        }                                                \
        m = g_ActorListA;                                  \
        g_ActorLoopCount_u8 = g_ActorListACount;                         \
        while (g_ActorLoopCount_u8 != 0) {                        \
            o = *m;                                      \
            g_ActorLoopCount_u8--;                                \
            m++;                                         \
            if ((o[0] & 1) && o[2] == 8) {               \
                f_SnapActorOntoCylinderTop(e, o);                     \
            }                                            \
        }                                                \
    }
void func_80109238(void)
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

extern s16 g_ActorListACount_s16;
extern s16 g_ActorListBCount_s16;
extern u8 **g_ActorListB;
void func_8010945C(void)
{
    u8 **q;
    u8 **p;
    u8 *a;
    u8 *b;
    q = g_ActorListA;
    g_ActorLoopCount2 = *(u8 *)&g_ActorListACount_s16;
    if (g_ActorListBCount_s16 == 0) {
        return;
    }
    while (g_ActorLoopCount2 != 0) {
        a = *q;
        g_ActorLoopCount2--;
        q++;
        if (a[0] != 2 && !(a[0] & 8)) {
            p = g_ActorListB;
            g_ActorLoopCount_u8 = *(u8 *)&g_ActorListBCount_s16;
            while (g_ActorLoopCount_u8 != 0) {
                b = *p;
                g_ActorLoopCount_u8--;
                p++;
                if ((b[0] & 1) && (b[2] == 12 || b[2] == 31)) {
                    func_8002421C(a, b);
                }
            }
        }
    }
}

extern u8 g_ActorLoopCount_u8;
extern u8 g_ActorLoopCount_u8;
extern u8 g_ActorLoopCount_u8;
extern u8 g_ActorLoopCount_u8;
extern u8 g_ActorLoopCount_u8;
extern u8 *g_ActiveWorldActors;
void func_801095A0(void)
{
    u8 *a;
    u8 **p;
    u8 *b;
    if (g_ActorListBCount_s16 == 0) {
        return;
    }
    for (a = g_ActiveWorldActors; a != NULL; a = *(u8 **)(a + 0x24)) {
        if ((a[0] & 1) && a[0x2B] == 0) {
            p = g_ActorListB;
            g_ActorLoopCount_u8 = *(u8 *)&g_ActorListBCount_s16;
            while (g_ActorLoopCount_u8 != 0) {
                b = *p;
                g_ActorLoopCount_u8--;
                p++;
                if (b[0] & 1) {
                    switch (b[2]) {
                    case 12:
                        f_ResolveActiveColliderOffsetActorContact(a, b);
                        break;
                    case 18:
                        f_ResolveActiveColliderActorContact(a, b, 0);
                        break;
                    }
                }
            }
        }
    }
}

extern u8 g_SceneState[];
extern u8 g_Tomba[];
/* func_80109D28, inlined */
static inline void inl_80109D28(u8 *a)
{
    u8 *s = g_SceneState;
    u16 limit;

    if (s[0xE] != 0) {
        limit = *(u16 *)(s + 0xA);
        if (!(a[0x145] & 1)) {
            if (*(s16 *)(a + 0x32) >= (s16)limit - *(s16 *)(a + 0x62)) {
                *(u16 *)(a + 0x32) = limit - *(u16 *)(a + 0x62);
                f_ApplyTombaSupportedContactState(a);
            }
        }
    }
}
/* func_80109E70, inlined */
static inline void inl_80109E70(void *a)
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
                func_801090C4(a, e);
            } else if (e[2] == 8) {
                f_ResolveTombaType8ActorContact(a, e);
            }
        }
    }
}
/* func_80109F34, inlined */
static inline void inl_80109F34(u8 *a)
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
                f_ArmTombaFacingInteraction44(a, b);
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
            }
        }
    }
}
/* func_8010A034, inlined */
static inline void inl_8010A034(void)
{
    u8 *a;
    u8 **p;
    u8 *b;
    if (g_ActorListACount_s16 == 0) {
        return;
    }
    for (a = g_ActiveWorldActors; a != NULL; a = *(u8 **)(a + 0x24)) {
        if ((a[0] & 1) && a[0x2B] == 0) {
            p = g_ActorListA;
            g_ActorLoopCount_u8 = *(u8 *)&g_ActorListACount_s16;
            while (g_ActorLoopCount_u8 != 0) {
                b = *p;
                g_ActorLoopCount_u8--;
                p++;
                if ((b[0] & 1) && b[2] == 8) {
                    f_ResolveActiveColliderConfiguredActorContact(a, b, 0x100);
                }
            }
        }
    }
}
/* Runs the Golden Tower overlay's Tomba contact dispatch, routing resident contact classes through
 * area-specific cylinder, support, and active-collider adapters. */
void f_DispatchGoldenTowerTombaContacts(void)
{
    u8 *g = g_Tomba;

    f_PrepareTombaCollisionFrame(g);
    switch (g[0]) {
    case 0:
    case 6:
        break;
    case 2:
        if (*(u32 *)(g + 0x158) < 2) {
            inl_80109F34(g);
        }
        break;
    case 1:
    case 3:
    case 4:
    case 5:
    case 7:
    default:
        f_ResolveTombaClass5ActorContacts(g);
        inl_80109E70(g);
        if (*(u32 *)(g + 0x158) < 2) {
            inl_80109F34(g);
        }
        break;
    }
    f_ResolveFlag40ActorClass5Contacts();
    inl_8010A034();
    func_801095A0();
    func_80109238();
    func_8010945C();
    inl_80109D28(g);
}

extern u16 D_800BF812;
void func_80109AD4(u8 *a)
{
    u16 limit = D_800BF812;

    if (!(a[0x145] & 1)) {
        if (*(s16 *)(a + 0x32) >= (s16)limit - *(s16 *)(a + 0x62)) {
            *(u16 *)(a + 0x32) = limit - *(u16 *)(a + 0x62);
            f_ApplyTombaSupportedContactState(a);
        }
    }
}

void func_80109B34(u8 *a)
{
    u8 *s = g_SceneState;
    u16 limit;

    if (s[0xE] != 0) {
        limit = *(u16 *)(s + 0xA);
        if (!(a[0x145] & 1)) {
            if (*(s16 *)(a + 0x32) >= (s16)limit - *(s16 *)(a + 0x62)) {
                *(u16 *)(a + 0x32) = limit - *(u16 *)(a + 0x62);
                f_ApplyTombaSupportedContactState(a);
            }
        }
    }
}

void func_80109BA4(u8 *a)
{
    u8 **l;
    u8 *e;

    for (g_ActorLoopCount_u8 = g_ActorListBCount; g_ActorLoopCount_u8 != 0; g_ActorLoopCount_u8--) {
    }
    l = g_ActorListA;
    g_ActorLoopCount_u8 = g_ActorListACount;
    while (g_ActorLoopCount_u8 != 0) {
        e = *l;
        g_ActorLoopCount_u8--;
        l++;
        if ((e[0] & 1) && e[2] == 8) {
            f_SnapActorOntoCylinderTop(a, e);
        }
    }
}

void func_80109C7C(void *a)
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
                func_801090C4(a, e);
            } else if (e[2] == 8) {
                f_ResolveTombaType8ActorContact(a, e);
            }
        }
    }
}

void func_80109D40(u8 *a)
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
                f_ArmTombaFacingInteraction44(a, b);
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
            }
        }
    }
}

void func_80109E40(void)
{
    u8 *a;
    u8 **p;
    u8 *b;
    if (g_ActorListACount_s16 == 0) {
        return;
    }
    for (a = g_ActiveWorldActors; a != NULL; a = *(u8 **)(a + 0x24)) {
        if ((a[0] & 1) && a[0x2B] == 0) {
            p = g_ActorListA;
            g_ActorLoopCount_u8 = *(u8 *)&g_ActorListACount_s16;
            while (g_ActorLoopCount_u8 != 0) {
                b = *p;
                g_ActorLoopCount_u8--;
                p++;
                if ((b[0] & 1) && b[2] == 8) {
                    f_ResolveActiveColliderConfiguredActorContact(a, b, 0x100);
                }
            }
        }
    }
}

s32 func_80109F40(void) {
    return *(s32 *)0x1F800080;
}

/* Initializes Tomba movement, facing, animation, shadow, and control state for Golden Tower. */
void f_InitializeGoldenTowerTombaState(void *arg0) {
    f_SpawnTombaMovementHintController();
    M2C_FIELD(arg0, s8 *, 1) = 1;
    f_UpdateTombaMovementOrientation(arg0);
    M2C_FIELD(arg0, s16 *, 0x142) = 0;
    M2C_FIELD(arg0, s16 *, 0x58) = 0;
    f_ResetTombaControlState(arg0);
    f_ApplyTombaFacingYaw(arg0);
    f_SetTombaAnimationIfChanged(arg0, 2, 0);
    f_SpawnLinkedActorShadow(arg0);
}

typedef struct {
    s16 pad0;
    s16 x;
    s16 pad4;
    s16 y;
    s16 pad8;
    s16 z;
} HiPos;
extern u8 g_Camera[];
/* Updates the area camera position and bounds from Tomba's location for Golden Tower. */
void f_UpdateGoldenTowerAreaCamera(u8 *a)
{
    u8 *t = g_Tomba;
    HiPos v;
    u8 *c;

    switch (a[2]) {
    case 0:
        c = g_Camera;
        *(s16 *)(a + 0x56) = 0;
        *(s16 *)(c + 0x1E) = -0xABE;
        a[2]++;
        *(s16 *)(c + 0x2) = 0xF05;
        *(s16 *)(c + 0x6) = -0x70C;
        *(s16 *)(c + 0xA) = 0x128C;
    case 1:
        if (g_ScriptedInteractionMode == 1) {
            break;
        }
        a[0x64] &= 0x7F;
        if (t[0x2A] == 9) {
            a[0x64] |= 0x80;
            *(s16 *)(a + 0xA) = *(s16 *)(t + 0x2E);
            *(s16 *)(a + 0xE) = *(s16 *)(t + 0x32);
            *(s16 *)(a + 0x12) = *(s16 *)(t + 0x36);
            f_ApproachCameraPositionAndRebuildView(a, t + 0x2C);
            v.x = 0xF05;
            v.y = -0x70C;
            v.z = 0x128C;
            f_ApproachFixedPosition3D(g_Camera, &v, 0xE0);
        }
        break;
    }
}

extern u8 g_InsideWeaponlessInterior;
extern s32 D_1F800184;
extern u16 D_1F800210;
typedef struct {
    u8 pad0[5];
    u8 x5;
    u8 x6;
    u8 pad7[0x139];
    u16 x140;
    u8 pad142[0x29];
    u8 x16B;
} Area7E80;
extern Area7E80 g_Tomba_Area7E80;
/* Resets Tomba control and marks entry into the weaponless Golden Tower interior. */
void f_EnterGoldenTowerWeaponlessInterior(void)
{
    f_ResetTombaControlState(&g_Tomba_Area7E80);
    g_InsideWeaponlessInterior = 1;
    D_1F800184 = 0;
    g_Tomba_Area7E80.x5 = 0x24;
    g_Tomba_Area7E80.x6 = 0;
    g_Tomba_Area7E80.x16B = 8;
    D_1F800210 = g_Tomba_Area7E80.x140;
}

extern u16 *g_FileTableEntry8;
extern u8 g_CameraState_mode;
extern void *g_FileTableEntry10;
extern u8 D_8010D8AC[];
void f_UpdateGoldenPowderPresentationActor();
/* Clears the weaponless-interior presentation state and restores exterior Tomba control for Golden Tower. */
void f_LeaveGoldenTowerWeaponlessInterior(void)
{
    u8 *p;

    g_InsideWeaponlessInterior = 0;
    g_CameraState_mode = 0;
    D_1F800184 = 0;
    p = g_Tomba;
    p[5] = 0x24;
    p[7] = 0;
    p[6] = 0;
    f_ResetTombaControlState(p);
    p[0x16B] = 0;
}

typedef struct { u16 lo; u16 hi; } Fix;
typedef struct {
    Fix at[3];
    Fix pos[3];
    s16 dir[3];
    u8 pad1E[0x2A];
    u8 m[0x20];
} Cam;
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
extern Spawn *g_GoldenTowerPlacementTablesByScene[];
extern Pos g_SceneState_Pos;
typedef struct { u8 x, y, z; s8 t; } Spark;
typedef struct { s16 a, b, c, d; } S8;
typedef struct { s16 x, y, z, pad; } SV;
typedef struct { s16 x, y, z; } V3;
typedef struct { s16 x, y, z, pad; } SVec;
typedef struct { u16 x, p0, y, p1, z, p2; } LVec;
typedef struct { u16 a, b; } Range;
/* Walks a sentinel-terminated A0J placement table, allocates matching actors, copies position and mode
 * fields, and records interior children on the scene controller. */
void f_SpawnGoldenTowerActorsFromPlacementTable(Owner *a, s32 sel)
{
    Spawn *e;
    u8 *p;
    a->count = 0;
    e = g_GoldenTowerPlacementTablesByScene[sel];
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

/* Owns the Golden Tower scene lifecycle, placement spawning, interior handoff, persistent pickup table, event
 * update, audio setup, child pruning, and teardown. */
void f_UpdateGoldenTowerSceneController(void *arg0) {
    u8 temp_v1;

    temp_v1 = M2C_FIELD(arg0, u8 *, 4);
    switch (temp_v1) {                              /* irregular */
    case 0:
        M2C_FIELD(arg0, u8 *, 4) = 1U;
        f_SpawnGoldenTowerActorsFromPlacementTable(arg0, 0U);
        f_ConfigureSoundEffectVoicePartitions(0);
        f_SetCommonAudioMixTarget(0x1FFF);
        return;
    case 1:
        if (f_UpdateInteriorSceneHandoff(arg0) != 0) {
            f_SpawnGoldenTowerActorsFromPlacementTable(arg0, M2C_FIELD(arg0, u8 *, 3));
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
u32 *func_8010A3AC(u32 *f, u32 *ot, s32 n)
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
                    *otz += 80;
                    if ((u32)(*otz + 399) < 439) {
                        *otz = 40;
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
u32 *func_8010A69C(u32 *f, u32 *ot, s32 n)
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
                        *otz += 80;
                        if ((u32)(*otz + 399) < 439) {
                            *otz = 40;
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
void func_8010AA20(PartList *a)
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
        r = func_8010A3AC(e + 1, ot, v & 0xFF);
        v >>= 16;
        func_8010A69C(r, ot, v & 0xFF);
    }
}

u32 *func_8010AB20(u32 *f, u32 *ot, s32 n)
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

u32 *func_8010ADC4(u32 *f, u32 *ot, s32 n)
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

void func_8010B0F8(u32 *p, void *b)
{
    u32 lo = *p;
    u32 packed;

    packed = lo;
    lo = packed & 0xFFFF;
    p += 4;
    func_8010ADC4(func_8010AB20(p, b, lo), b, packed >> 16);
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
void func_8010B140(u8 *a)
{
    T2SVec v0, v1, v2;
    T2CamD0 *c = &g_Camera_T2CamD0;
    s32 ang, r, dx, dz;
    u16 t;

    t = c->ry;
    D_800A3F90 = 0x2F80;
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
    func_8010B420(a, &v0, &v1, &v2);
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
void func_8010B420(u8 *g, T2Pt16 *p0, T2Pt16 *p1, T2Pt16 *p2)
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

void func_8010B960(u8 *a)
{
    u16 *p = g_FileTableEntry8;
    u16 t;

    *(u16 **)(a + 0xC) = p;
    *(u16 *)(a + 8) = p[0];
    t = p[1];
    a[7] = 0;
    *(u16 *)(a + 0xA) = t;
}

extern s16 g_TombaX_s8Array;
extern s16 g_TombaY;
extern s16 g_TombaZ_s8Array;
#define H(p, o) (*(s16 *)((u8 *)(p) + (o)))
/* Runs a 60-frame Golden Powder reward presentation, creates its linked visual actor, emits timed effects and
 * sounds, then grants item 0x58 with the native acquired message. */
s32 f_GrantGoldenPowderRewardSequence(u8 *a)
{
    HiPos v;
    u8 *c;
    s16 t;
    switch (a[0x78]) {
    case 0:
        a[0x78]++;
        H(a, 0x40) = 0x3C;
        c = f_AllocateActor(a, 0, 3, 0x10);
        if (c != NULL) {
            *(void **)(c + 0x1C) = f_UpdateGoldenPowderPresentationActor;
            c[3] = 3;
        }
    case 1:
        t = --H(a, 0x40);
        if (t == -1) {
            f_AddItemWithMessage(0x58, 1);
            func_8004B2E8();
            return 1;
        }
        if (t & 1) {
            v.x = g_TombaX_s8Array;
            v.y = g_TombaY - 0xC8;
            v.z = g_TombaZ_s8Array;
            f_SpawnTransientEffectAtFixedPosition(0x2C, &v, -0x20);
        }
        if (H(a, 0x40) % 20 == 0) {
            f_PlaySoundEffect(0x38, 0x1E, 0);
        }
        return 0;
    }
    return 0;
}

extern u8 D_8010D904[];
extern u8 D_8010D50C[];
extern u8 D_8010D70C[];
extern u8 D_8010D5AC[];
s32 func_8010BAD8(u8 *a)
{
    u8 *g;
    s32 ok;
    switch (a[6]) {
    case 0:
        if (a[0x2B] != 3) {
            return 0;
        }
        a[6] = 1;
        f_BeginScriptedInteractionAudio(1, 2);
        f_InitializeActorScript(a, D_8010D904, D_8010D50C);
        a[0x70] = 1;
        break;
    case 1:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] != 0xFF) {
            return 0;
        }
        a[6]++;
        g = (u8 *)&g_GameState;
        ok = g[0x246] && g[0x249] && g[0x24C] && g[0x2DF] && g[0x2E0] && g[0x27B];
        if (ok) {
            f_InitializeActorScript(a, D_8010D904, D_8010D70C);
            a[0xBF] = 1;
        } else {
            f_InitializeActorScript(a, D_8010D904, D_8010D5AC);
            a[0xBF] = 0;
        }
        a[0x70] = 1;
        break;
    case 2:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] != 0xFF) {
            return 0;
        }
        a[6] = 0;
        f_EndScriptedInteractionAudio();
        if (a[0xBF] != 0) {
            return 2;
        }
        return 1;
    }
    return 0;
}

extern u8 D_8010D624[];
extern u8 D_8010D694[];
s32 func_8010BC8C(u8 *a)
{
    u8 *g;
    s32 ok;
    switch (a[6]) {
    case 0:
        if (a[0x2B] != 3) {
            return 0;
        }
        a[6] = 1;
        f_BeginScriptedInteractionAudio(1, 2);
        f_InitializeActorScript(a, D_8010D904, D_8010D624);
        a[0x70] = 1;
        break;
    case 1:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] != 0xFF) {
            return 0;
        }
        a[6]++;
        g = (u8 *)&g_GameState;
        ok = g[0x246] && g[0x249] && g[0x24C] && g[0x2DF] && g[0x2E0] && g[0x27B];
        if (ok) {
            f_InitializeActorScript(a, D_8010D904, D_8010D70C);
            a[0xBF] = 1;
        } else {
            f_InitializeActorScript(a, D_8010D904, D_8010D694);
            a[0xBF] = 0;
        }
        a[0x70] = 1;
        break;
    case 2:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] != 0xFF) {
            return 0;
        }
        a[6] = 0;
        f_EndScriptedInteractionAudio();
        if (a[0xBF] != 0) {
            return 2;
        }
        return 1;
    }
    return 0;
}

extern u8 D_8010D288[];
extern u8 D_8010D7E4[];
extern u8 D_8010D5F4[];
extern u8 D_8010D6DC[];
extern u8 D_8010D7B4[];
extern u8 D_800BFA34;
extern s32 D_800E7FFC;

#define TALK(a, script)                                   \
    switch (a[6]) {                                       \
    case 0:                                               \
        if (a[0x2B] == 3) {                               \
            a[6]++;                                       \
            f_BeginScriptedInteractionAudio(1, 2);                          \
            f_InitializeActorScript(a, D_8010D904, script);         \
            a[0x70] = 1;                                  \
        }                                                 \
        break;                                            \
    case 1:                                               \
        f_RunActorScriptInterpreter(a);                                 \
        if (a[0x70] == 0xFF) {                            \
            a[6] = 0;                                     \
            f_EndScriptedInteractionAudio();                              \
        }                                                 \
        break;                                            \
    }
/* Main Pig Elder lifecycle in Golden Tower. It selects dialogue scripts from g_PigElderInGoldenTowerProgress,
 * runs first/repeat interaction branches, updates progress, animates, renders, and retires the actor. */
void f_UpdateGoldenTowerPigElderActor(u8 *a)
{
    u8 *g;
    u8 k;
    s32 r;

    switch (a[4]) {
    case 0:
        g = (u8 *)g_FileTable;
        if (f_InitializeMultiPartActorModel(a, 0x10, *(s32 *)(g + 0x48), D_8010D288) != 0) {
            break;
        }
        *(s32 *)(a + 0x3C) = *(s32 *)(g + 0x38);
        f_StartActorSkeletalAnimation(a, D_8010D904, 0);
        a[0] = 9;
        H(a, 0x80) = 0x8C;
        H(a, 0x82) = 0x118;
        H(a, 0x84) = 0x50;
        H(a, 0x86) = 0x90;
        a[0x2B] = 0;
        a[0x29] = 0;
        a[4]++;
        k = D_800BFA34;
        if (k == 0) {
            a[5] = 0;
        } else if (k == 1) {
            a[5] = 2;
        } else if (k == 0xFF) {
            a[5] = 4;
        }
        break;
    case 1:
        if (!(D_800E7FFC & 0x1800000)) {
            TALK(a, D_8010D7E4);
        } else {
            switch (a[5]) {
            case 0:
                r = func_8010BAD8(a);
                if (r == 1) {
                    a[5]++;
                    D_800BFA34 = r;
                } else if (r == 2) {
                    a[5] = 4;
                    D_800BFA34 = 0xFF;
                }
                break;
            case 1:
                TALK(a, D_8010D5F4);
                break;
            case 2:
                r = func_8010BC8C(a);
                if (r == 1) {
                    a[5]++;
                } else if (r == 2) {
                    a[5] = 4;
                    D_800BFA34 = 0xFF;
                }
                break;
            case 3:
                TALK(a, D_8010D6DC);
                break;
            case 4:
                TALK(a, D_8010D7B4);
                break;
            }
        }
        if (f_TestAndQueueActorForRender(a) != 0) {
            f_AdvanceActorAnimationAndStoreCompletion(a);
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

#undef TALK
s32 func_8010C1D4(void *a)
{
    u8 *r = f_AllocateActor(a, 0, 3, 0x10);

    if (r != NULL) {
        *(void **)(r + 0x1C) = f_UpdateGoldenPowderPresentationActor;
        r[3] = 2;
    }
    return 1;
}

extern s32 g_Area0SpawnedIndexedPickupMask;
void func_8010C218(void) {
    g_Area0SpawnedIndexedPickupMask = 1;
}

extern s32 g_Area0SpawnedIndexedPickupMask;
s32 func_8010C228(void) {
    g_Area0SpawnedIndexedPickupMask = 2;
    return 1;
}

extern u8 g_CameraState_u8Array[];
s32 func_8010C23C(u8 *a)
{
    u8 *c = g_CameraState_u8Array;
    HiPos v;

    switch (a[0x78]) {
    case 0:
        f_SetCameraMode(a[3] | 0x80);
        a[0x78]++;
        goto end;
    case 1:
        *(s16 *)(c + 0xA) = g_TombaX_s8Array;
        *(s16 *)(c + 0xE) = g_TombaY;
        *(s16 *)(c + 0x12) = g_TombaZ_s8Array;
        f_ApproachCameraPositionAndRebuildView(c, c + 8);
        v.x = 0x1103;
        v.y = -0x2203;
        v.z = 0x1137;
        if (f_ApproachFixedPosition3D(g_Camera, &v, 0xE0) != 0) {
            c[0x66] = 3;
            return 1;
        }
    end:
    default:
        return 0;
    }
}

extern u8 D_8010D5F4[];
s32 func_8010C320(u8 *a)
{
    switch (a[6]) {
    case 0:
        if (a[0x2B] != 3) {
            return 0;
        }
        a[6]++;
        f_BeginScriptedInteractionAudio(1, 2);
        f_InitializeActorScript(a, D_8010D904, D_8010D5F4);
        a[0x70] = 1;
        break;
    case 1:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] != 0xFF) {
            return 0;
        }
        a[6] = 0;
        f_EndScriptedInteractionAudio();
        return 1;
    }
    return 0;
}

extern u8 D_8010D6DC[];
s32 func_8010C3D4(u8 *a)
{
    switch (a[6]) {
    case 0:
        if (a[0x2B] != 3) {
            return 0;
        }
        a[6]++;
        f_BeginScriptedInteractionAudio(1, 2);
        f_InitializeActorScript(a, D_8010D904, D_8010D6DC);
        a[0x70] = 1;
        break;
    case 1:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] != 0xFF) {
            return 0;
        }
        a[6] = 0;
        f_EndScriptedInteractionAudio();
        return 1;
    }
    return 0;
}

extern u8 D_8010D7B4[];
s32 func_8010C488(u8 *a)
{
    switch (a[6]) {
    case 0:
        if (a[0x2B] != 3) {
            return 0;
        }
        a[6]++;
        f_BeginScriptedInteractionAudio(1, 2);
        f_InitializeActorScript(a, D_8010D904, D_8010D7B4);
        a[0x70] = 1;
        break;
    case 1:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] != 0xFF) {
            return 0;
        }
        a[6] = 0;
        f_EndScriptedInteractionAudio();
        return 1;
    }
    return 0;
}

extern u8 D_8010D7E4[];
s32 func_8010C53C(u8 *a)
{
    switch (a[6]) {
    case 0:
        if (a[0x2B] != 3) {
            return 0;
        }
        a[6]++;
        f_BeginScriptedInteractionAudio(1, 2);
        f_InitializeActorScript(a, D_8010D904, D_8010D7E4);
        a[0x70] = 1;
        break;
    case 1:
        f_RunActorScriptInterpreter(a);
        if (a[0x70] != 0xFF) {
            return 0;
        }
        a[6] = 0;
        f_EndScriptedInteractionAudio();
        return 1;
    }
    return 0;
}

typedef struct { s16 x, y, z; u8 b6, b7; s16 h8, hA; } DoorEnt;
extern u8 D_8010D81C[];
extern DoorEnt D_8010D820[];
extern u8 g_GameplayPhase;
/* Updates the Golden Tower actor tied to Adventurer's Clue event 0x3B, including location departure
 * detection, movement-hint presentation, model selection, and destination warp 0x080B.\n\nEvent ownership
 * atlas: completes 0x3B Golden Tower. */
void f_UpdateAdventurersClueTowerActor(u8 *a)
{
    u8 *t;
    u8 k;

    switch (a[4]) {
    case 0:
        t = D_8010D81C;
        if (f_InitializeSinglePartActorModel(a, 0xC, t[a[3] * 2]) != 0) {
            break;
        }
        a[0xBF] = 1;
        H(a, 0x50) = 0;
        a[4]++;
        a[0x28] |= 0x80;
        H(a, 0x5A) = H(a, 0x56);
        k = t[a[3] * 2 + 1];
        if (k != 0) {
            a[0x2A] = k;
            H(a, 0x60) = D_8010D820[a[3]].x - H(a, 0x2E);
            H(a, 0x62) = D_8010D820[a[3]].y;
            H(a, 0x64) = D_8010D820[a[3]].z - H(a, 0x36);
            a[0x5F] = D_8010D820[a[3]].b6;
            H(a, 0x82) = D_8010D820[a[3]].h8;
            H(a, 0x80) = H(a, 0x82) / 2;
            H(a, 0x86) = D_8010D820[a[3]].hA;
            H(a, 0x84) = H(a, 0x86) / 2;
            a[0] = 1;
        }
        a[0x29] = 0;
        a[0x5E] = 0;
        if (a[3] == 0) {
            a[0] = 2;
            a[8] = 0;
        }
        break;
    case 1:
        if (a[3] == 0) {
            switch (a[5]) {
            case 0: {
                u8 *pl = g_Tomba;
                if (*(volatile u8 *)&(pl[0x2A]) != a[0x2A]) {
                    a[5] = 1;
                    a[0] = 1;
                    f_UpdateEvent(0x3B);
                    a[7] = 1;
                }
                break;
            }
            case 1: {
                u8 *pl = g_Tomba;
                if (pl[0x2A] == a[0x2A] && pl[5] == 0) {
                    u8 *g;

                    a[5]++;
                    g_ScriptedInteractionMode = 2;
                    g_GameplayPhase = 1;
                    g = g_SceneState;
                    g[7] = 2;
                    g[0x31] = 1;
                    H(g, 0x32) = 0x80B;
                }
                break;
            }
            }
            switch (a[7]) {
            case 0:
                break;
            case 1:
                if ((*(u8 **)(a + 0x14) = f_SpawnMovementHintActor(0x6D, 2)) != NULL) {
                    H(a, 0xE) = 0x5A;
                    a[7]++;
                }
                break;
            case 2:
                if (--H(a, 0xE) == -1) {
                    u8 *p = *(u8 **)(a + 0x14);

                    if (p[4] < 2) {
                        p[4] = 2;
                        *(u8 **)(a + 0x14) = NULL;
                    }
                    a[7] = 0;
                }
                break;
            }
        }
        if (f_TestAndQueueActorForRender(a) != 0) {
            f_UpdateActorUnscaledModelTransforms(a);
        }
        a[0x29] = 0;
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(a);
        break;
    }
}

s32 func_8010C958(u8 *a, s16 id)
{
    u8 *o;

    switch (a[7]) {
    case 0:
        break;
    case 1:
        if ((*(u8 **)(a + 0x14) = (u8 *)f_SpawnMovementHintActor(id, 2)) != NULL) {
            *(s16 *)(a + 0xE) = 0x5A;
            a[7]++;
        }
        break;
    case 2:
        if (--*(s16 *)(a + 0xE) == -1) {
            o = *(u8 **)(a + 0x14);
            if (o[4] < 2) {
                o[4] = 2;
                *(u8 **)(a + 0x14) = NULL;
            }
            a[7] = 0;
        }
        break;
    }
}

#define P(p, o) (*(void **)((u8 *)(p) + (o)))
/* func_8010CDCC, inlined */
static inline void inl_8010CDCC(u8 *a)
{
    u8 *r;

    f_InitializeSinglePartActorModel(a, 0xC, 0);
    a[0xD] |= 4;
    (*(u8 **)(a + 0xC0))[0x3F] = 0xE0;
    f_UpdateActorUnscaledModelTransforms(a);
    r = f_AllocateActor(a, 1, 3, 0x10);
    if (r != NULL) {
        r[3] = 1;
        *(void **)(r + 0x1C) = f_UpdateGoldenPowderPresentationActor;
        *(s16 *)(r + 0x2E) = *(s16 *)(a + 0x2E);
        *(s16 *)(r + 0x32) = *(s16 *)(a + 0x32);
        *(s16 *)(r + 0x36) = *(s16 *)(a + 0x36);
    }
}
/* func_8010CE8C, inlined */
static inline void inl_8010CE8C(u8 *a)
{
    *(void **)(a + 0x3C) = g_FileTableEntry10;
    f_StartActorTimedFrameSequence(a, D_8010D8AC, 5);
    a[0xD] = 1;
    a[0xB] = 0x10;
    *(s16 *)(a + 0x5C) = 0;
    *(s16 *)(a + 0x5A) = 0;
    a[0x47] = 0;
    a[8] = 0xC0;
}
/* func_8010CF3C, inlined */
static inline void inl_8010CF3C(u8 *a)
{
    *(void **)(a + 0x3C) = g_FileTableEntry10;
    f_StartActorTimedFrameSequence(a, D_8010D8AC, 6);
    a[0xD] = 0;
    *(s16 *)(a + 0x5C) = 0;
    a[0xB] = 0x10;
    *(s16 *)(a + 0x5A) = 0;
    a[0x47] = 0;
    a[8] = 0;
}
/* func_8010D094, inlined */
static inline void inl_8010D094(u8 *a)
{
    u8 *o = *(u8 **)(a + 0x10);

    *(void **)(a + 0x3C) = g_FileTableEntry10;
    f_StartActorTimedFrameSequence(a, D_8010D8AC, 4);
    a[0xB] = 0x10;
    a[0xD] = 0;
    *(s16 *)(a + 0x5C) = 0;
    *(s16 *)(a + 0x5A) = 0;
    a[0x47] = 0;
    a[8] = 0xE0;
    *(s16 *)(a + 0x2E) = *(s16 *)(o + 0x2E);
    *(s16 *)(a + 0x32) = *(s16 *)(o + 0x32) - 0x118;
    *(s16 *)(a + 0x36) = *(s16 *)(o + 0x36);
}
/* func_8010CEEC, inlined */
static inline void inl_8010CEEC(void *arg0) {
    u8 temp_v0;

    temp_v0 = M2C_FIELD(M2C_FIELD(arg0, void **, 0x10), u8 *, 1);
    M2C_FIELD(arg0, u8 *, 1) = temp_v0;
    if (temp_v0 & 0xFF) {
        func_8010D1F0(arg0);
    }
    f_AdvanceActorTimedFrameSequence(arg0);
}
/* func_8010CF94, inlined */
static inline void inl_8010CF94(u8 *a)
{
    u8 *t = g_Tomba;
    u8 *o = P(a, 0x10);
    switch (a[5]) {
    case 0:
        if (g_Area0SpawnedIndexedPickupMask == 1) {
            f_QueueResourceMessage(0x6F, 0x42);
            a[5]++;
        }
        f_PositionActorFromModelParts(a, 0, P(t, 0xDC), P(t, 0xD0), 0);
        break;
    case 1:
        if (g_Area0SpawnedIndexedPickupMask == 2) {
            f_QueueResourceMessage(0x2C, 0x42);
            a[4] = 3;
        }
        f_PositionActorFromModelParts(a, 0, P(o, 0xDC), P(o, 0xD0), 0);
        *(s16 *)(a + 0x2E) -= 0x30;
        break;
    }
    a[1] = 1;
}
/* func_8010D124, inlined */
static inline void inl_8010D124(void *arg0) {
    if (g_GameState.pad1[0x29B] != 0) {
        M2C_FIELD(arg0, s8 *, 4) = 3;
        M2C_FIELD(&g_GameState, s8 *, 0x5E5) = 1;
    }
    M2C_FIELD(arg0, s8 *, 1) = 1;
}
/* Mode-selected Golden Powder presentation lifecycle. It creates and animates linked visuals, positions
 * message actors from model parts, queues resource messages, and records active Golden Powder after item 0x58
 * is obtained. */
void f_UpdateGoldenPowderPresentationActor(u8 *a)
{
    switch (a[4]) {
    case 0: {
        s32 one = 1;
        a[4] = one;
        switch (a[3]) {
        case 0:
            inl_8010CDCC(a);
            break;
        case 1:
            inl_8010CE8C(a);
            break;
        case 2:
            inl_8010CF3C(a);
            break;
        case 3:
            inl_8010D094(a);
            break;
        }
        break;
    }
    case 1:
        switch (a[3]) {
        case 0:
            f_TestAndQueueActorForRender(a);
            break;
        case 1:
            inl_8010CEEC(a);
            break;
        case 2:
            inl_8010CF94(a);
            break;
        case 3:
            inl_8010D124(a);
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

void func_8010CDCC(u8 *a)
{
    u8 *r;

    f_InitializeSinglePartActorModel(a, 0xC, 0);
    a[0xD] |= 4;
    (*(u8 **)(a + 0xC0))[0x3F] = 0xE0;
    f_UpdateActorUnscaledModelTransforms(a);
    r = f_AllocateActor(a, 1, 3, 0x10);
    if (r != NULL) {
        r[3] = 1;
        *(void **)(r + 0x1C) = f_UpdateGoldenPowderPresentationActor;
        *(s16 *)(r + 0x2E) = *(s16 *)(a + 0x2E);
        *(s16 *)(r + 0x32) = *(s16 *)(a + 0x32);
        *(s16 *)(r + 0x36) = *(s16 *)(a + 0x36);
    }
}

void func_8010CE6C(void) {
    f_TestAndQueueActorForRender();
}

extern void *g_FileTableEntry10;
extern u8 D_8010D8AC[];
void func_8010CE8C(u8 *a)
{
    *(void **)(a + 0x3C) = g_FileTableEntry10;
    f_StartActorTimedFrameSequence(a, D_8010D8AC, 5);
    a[0xD] = 1;
    a[0xB] = 0x10;
    *(s16 *)(a + 0x5C) = 0;
    *(s16 *)(a + 0x5A) = 0;
    a[0x47] = 0;
    a[8] = 0xC0;
}

void func_8010CEEC(void *arg0) {
    u8 temp_v0;

    temp_v0 = M2C_FIELD(M2C_FIELD(arg0, void **, 0x10), u8 *, 1);
    M2C_FIELD(arg0, u8 *, 1) = temp_v0;
    if (temp_v0 & 0xFF) {
        func_8010D1F0();
    }
    f_AdvanceActorTimedFrameSequence(arg0);
}

void func_8010CF3C(u8 *a)
{
    *(void **)(a + 0x3C) = g_FileTableEntry10;
    f_StartActorTimedFrameSequence(a, D_8010D8AC, 6);
    a[0xD] = 0;
    *(s16 *)(a + 0x5C) = 0;
    a[0xB] = 0x10;
    *(s16 *)(a + 0x5A) = 0;
    a[0x47] = 0;
    a[8] = 0;
}

#define P(p, o) (*(void **)((u8 *)(p) + (o)))
void func_8010CF94(u8 *a)
{
    u8 *t = g_Tomba;
    u8 *o = P(a, 0x10);
    switch (a[5]) {
    case 0:
        if (g_Area0SpawnedIndexedPickupMask == 1) {
            f_QueueResourceMessage(0x6F, 0x42);
            a[5]++;
        }
        f_PositionActorFromModelParts(a, 0, P(t, 0xDC), P(t, 0xD0), 0);
        break;
    case 1:
        if (g_Area0SpawnedIndexedPickupMask == 2) {
            f_QueueResourceMessage(0x2C, 0x42);
            a[4] = 3;
        }
        f_PositionActorFromModelParts(a, 0, P(o, 0xDC), P(o, 0xD0), 0);
        *(s16 *)(a + 0x2E) -= 0x30;
        break;
    }
    a[1] = 1;
}

void func_8010D094(u8 *a)
{
    u8 *o = *(u8 **)(a + 0x10);

    *(void **)(a + 0x3C) = g_FileTableEntry10;
    f_StartActorTimedFrameSequence(a, D_8010D8AC, 4);
    a[0xB] = 0x10;
    a[0xD] = 0;
    *(s16 *)(a + 0x5C) = 0;
    *(s16 *)(a + 0x5A) = 0;
    a[0x47] = 0;
    a[8] = 0xE0;
    *(s16 *)(a + 0x2E) = *(s16 *)(o + 0x2E);
    *(s16 *)(a + 0x32) = *(s16 *)(o + 0x32) - 0x118;
    *(s16 *)(a + 0x36) = *(s16 *)(o + 0x36);
}

void func_8010D124(void *arg0) {
    if (g_GameState.pad1[0x29B] != 0) {
        M2C_FIELD(arg0, s8 *, 4) = 3;
        M2C_FIELD(&g_GameState, s8 *, 0x5E5) = 1;
    }
    M2C_FIELD(arg0, s8 *, 1) = 1;
}

typedef struct { u16 start; u16 len; } AudioSeg;
extern AudioSeg D_8010D83C[];
extern AudioSeg D_8010D854[];
extern s32 g_AreaVoiceDiscBaseSector;
/* Resolves a table-selected streamed-audio sector range for Golden Tower and starts it on the selected
 * channel. */
void f_PlayGoldenTowerStreamedAudioSegment(s16 a, s16 i)
{
    AudioSeg *t;
    s32 ch, off, p;
    switch (a) {
    case 0:
        t = D_8010D83C;
        ch = 3;
        off = 0;
        break;
    case 1:
        t = D_8010D854;
        ch = 0x11;
        off = 0x31C;
        break;
    default:
        return;
    }
    p = g_AreaVoiceDiscBaseSector + t[i].start * 32 + off * 32;
    f_StartStreamedAudioRange(ch, p, p + (t[i].len + 1) * 32, 0);
}

#define gte_ldv0(r0) __asm__ volatile("lwc2	$0, 0( %0 );" "lwc2	$1, 4( %0 )" : : "r"(r0))
extern u8 g_TimeStopped;
extern s32 D_1F800084;
extern s32 D_1F800088;
void func_8010D1F0(u8 *a)
{
    SV v;
    s32 r;
    if (g_TimeStopped == 0) {
        v.x = *(s16 *)(a + 0x2E);
        v.y = *(s16 *)(a + 0x32);
        v.z = *(s16 *)(a + 0x36);
        f_SetEffectProjectionTransform(6);
        gte_ldv0(&v);
        if (f_ProjectEffectPointToScreenAndDepth(-0x20) == 0) {
            D_1F800088 = D_1F800084;
            r = (rand() & 0x3F) + 0x40;
            func_8002E680(0, 0x40, r | (r << 8), 0);
        }
    }
}
