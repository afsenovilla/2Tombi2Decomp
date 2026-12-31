/* BIN/A03.BIN: the trolley (mine cart) ride. An area overlay: its actors, its terrain and drawing rules, and
 * its scenes. Only one area is in memory at a time, so the same address holds other code in another area. */
#include "common.h"
#include "game.h"
#include "actor.h"
#include "m2c.h"
#include "gte.h"

extern u8 D_8011C0E8[];
extern s8 g_SceneState[];
extern s8 D_800BF80D;
extern u8 g_TombaCutsceneControl;
extern u8 D_800BF81E;
extern s8 D_800BF9FB;
extern s32 g_FileTableEntry19;
extern u8 g_ScriptedInteractionMode;
extern s16 D_800BF9F6;
extern u16 g_TombaX_s8Array;
extern u16 g_TombaY;
extern u16 g_TombaZ_s8Array;
extern u16 D_1F800168;
extern u16 D_1F80016A;
s32 f_HasTrolleyPassedFinishTrackNode(void *arg0);
void f_CollectTrolleySeedsOfStrength(Tomba *a);
s32 f_UpdateTrolleyRetryMenu(void);
/* f_SetTrolleyActorAnimation, inlined */
static inline s32 inl_9C48(Tomba *tomba, s32 anim, s32 blend)
{
    if (tomba->animation == (u8)anim) {
        return 0;
    }
    tomba->animation = anim;
    f_SetTombaHandModels(tomba, anim);
    if ((s16)blend == 0) {
        f_StartActorSkeletalAnimation(tomba, D_8011C0E8, anim);
    } else {
        f_StartActorSkeletalAnimationBlend(tomba, D_8011C0E8, anim, (s16)blend);
    }
    return 1;
}

/* Pipe Area trolley controller for Tomba. Initializes the rider, counts race time, resolves finish and event
 * thresholds, collects Seeds of Strength, and drives post-race transitions. */

/* Tomba during the trolley race. state 1: riding, with the jump when the trolley goes off the rails (step);
 * state 2: the end of the race. timer (+0x40) = the time of the race, 30 a second; +0x10 = the trolley. */

void f_UpdateTombaTrolleyRaceActor(u8 *a) {
    u8 *t;
    u8 *tq;
    s8 *g;
    u16 *rec;
    u8 *gs;
    s32 k;
    s32 r;
    u8 *p;
    u8 *p2;

    switch (a[4]) {
    case 0:
        f_InitializeTombaPlayerActor(a, 0);
        *(s32 *)(a + 0x3C) = g_FileTableEntry19;
        a[1] = 1;
        U16_AT(a, 0x56) = 0;
        U16_AT(a, 0x58) = 0;
        inl_9C48(a, 0xB, 0);
        U16_AT(a, 0x42) = 0x3C;
        U16_AT(a, 0x40) = 0;
        g_TombaCutsceneControl = 0;
        a[6] = 0;
        a[0x2B] = 0;
        *(s32 *)(a + 0x14) = 0;
        f_ConfigureSoundEffectVoicePartitions(0);
        f_SetCommonAudioMixTarget(0x11FFC);
        break;
    case 1:
        /* The clock starts with the race. */
        if (a[5] != 0 && a[5] == a[4]) {
            U16_AT(a, 0x40)++;
        }
        t = *(u8 **)(a + 0x10);
        if (t[4] == 1) {
            tq = t + 0x60;
            /* The steps of his jump inside the trolley: crouch, up, fall, land. */
            if (t[5] >= 6) {
                k = a[6];
                switch (k) {
                case 0:
                    if (!(tq[0x12] & 1) || (S16_AT(*(u8 **)(t + 0x60), 6) & 0x8000)) {
                        goto inc;
                    }
                    inl_9C48(a, 0xB - S16_AT(tq, 0x16), 0);
                    U16_AT(a, 0x84) = 0x60;
                    break;
                case 1:
                    inl_9C48(a, 0xB - S16_AT(tq, 0x16), 0);
                    U16_AT(a, 0x84) = 0x60;
                    if (S16_AT(t, 0x4A) < 0) {
                        break;
                    }
                    U16_AT(a, 0x4A) = 0x1400;
                    a[6]++;
                    inl_9C48(a, 1, 4);
                case 2:
                    U16_AT(a, 0x84) += S16_AT(a, 0x4A) >> 8;
                    U16_AT(a, 0x4A) -= 0xDB;
                    if (S16_AT(a, 0x4A) >= 0) {
                        break;
                    }
                    goto inc;
                case 3:
                    U16_AT(a, 0x84) += S16_AT(a, 0x4A) >> 8;
                    U16_AT(a, 0x4A) -= 0xDB;
                    if (S16_AT(a, 0x84) < 0x60) {
                        inl_9C48(a, 3, 4);
                    inc:
                        a[6]++;
                    }
                    break;
                default:
                    U16_AT(a, 0x84) = 0x60;
                    if ((tq[0x12] & 1) && !(S16_AT(*(u8 **)tq, 6) & 0x8000)) {
                        a[6] = 0;
                    }
                    break;
                }
                f_AdvanceActorSkeletalAnimation(a);
            } else {
                U16_AT(a, 0x84) = 0x60;
            }
        }
        do {
            g = g_SceneState;
        } while (0);
        if (((u8 *)g)[0x31] == 0 && g[5] < 2) {
            /* The race is lost. */
            if (g[5] == 1) {
                g[5] = 2;
                g_SceneState[0] = 0;
                a[4] = 2;
                a[5] = 0;
                t[4] = 2;
                t[5] = 0;
                a[0x2B] = 0;
            } else if ((s16)f_HasTrolleyPassedFinishTrackNode(t) != 0) {
                /* The finish. */
                g[6] = 1;
                g_SceneState[0] = 0;
                a[4] = 2;
                a[5] = 4;
                rec = (u16 *)((u8 *)&g_GameState + 0x146);
                rec[0] = U16_AT(a, 0x40);
                f_CollectTrolleySeedsOfStrength(a);
                gs = (u8 *)&g_GameState;
                /* before the first event ends: the first time under the limit */
                if (gs[0x97] != 0xFF) {
                    if (S16_AT(gs, 0x148) == 0) {
                        rec[1] = U16_AT(a, 0x40);
                    } else if (S16_AT(a, 0x40) < S16_AT(gs, 0x148)) {
                        U16_AT(gs, 0x148) = U16_AT(a, 0x40);
                    }
                    if (S16_AT(a, 0x40) < D_800BF9F6) {
                        D_800BF9F6 = 0x834;
                        *(u8 **)(a + 0x14) = f_SpawnMovementHintActor(0x18, 3);
                        ((u8 *)&D_800BF9F6)[5] = 4;
                    } else {
                        *(u8 **)(a + 0x14) = f_SpawnMovementHintActor(0x28, 3);
                        ((u8 *)&D_800BF9F6)[5] = 3;
                        f_ResetPopupManager();
                    }
                } else if (gs[0x99] != gs[0x97]) {
                    /* beating the time of the second event */
                    /* a new record */
                    if (S16_AT(a, 0x40) < S16_AT(gs, 0x148)) {
                        rec[1] = U16_AT(a, 0x40);
                    }
                    /* under the time asked for */
                    if (S16_AT(a, 0x40) < S16_AT(gs, 0x186)) {
                        *(u8 **)(a + 0x14) = f_SpawnMovementHintActor(0x18, 3);
                        gs[0x18B] = 4;
                    } else {
                        *(u8 **)(a + 0x14) = f_SpawnMovementHintActor(0x28, 3);
                        gs[0x18B] = 3;
                        f_ResetPopupManager();
                    }
                } else {
                    /* nothing else to win: only the record */
                    if (S16_AT(a, 0x40) < S16_AT(gs, 0x148)) {
                        rec[1] = U16_AT(a, 0x40);
                        *(u8 **)(a + 0x14) = f_SpawnMovementHintActor(0x19, 3);
                    }
                    gs[0x18B] = 3;
                }
            } else if (a[5] == 1) {
                /* the last moment of the time to beat */
                p2 = (u8 *)&g_GameState;
                if (p2[0x99] != 0xFF && S16_AT(a, 0x40) == S16_AT(p2, 0x186)) {
                    f_QueueResourceMessage(0x35, 0x41);
                }
                D_800BF81E = 1;
            }
        }
        break;
    case 2: /* the end of the race */
        switch (a[5]) {
        case 0: /* fallen: wait, then the menu to try again */
            U16_AT(a, 0x42) = 0x5A;
            a[5]++;
            break;
        case 1:
            if (--S16_AT(a, 0x42) == 0) {
                a[5]++;
                g_SceneState[0] = 0;
                g_SceneState[7] = 2;
                p = *(u8 **)(a + 0x14);
                g_ScriptedInteractionMode = 2;
                if (p != NULL && p[4] < 2) {
                    p[4] = 2;
                }
            }
            break;
        case 2:
            r = f_UpdateTrolleyRetryMenu();
            /* again */
            if (r == 1) {
                D_800BF80D = 3;
                a[5]++;
            } else if (r == 2) {
                /* leave */
                g_SceneState[0x31] = 3;
                *(s16 *)(g_SceneState + 0x32) = 0x104;
                D_800BF9FB = 3;
                a[5]++;
            }
            break;
        case 4: /* finished: wait, a noise, wait */
            U16_AT(a, 0x42) = 0x5A;
            a[5]++;
            break;
        case 5:
            if (--S16_AT(a, 0x42) == 0) {
                f_PlaySoundEffect(0x8B, 0, 0);
                U16_AT(a, 0x42) = 0x5A;
                if (*(u8 *)&D_800BF9FB == 3) {
                    a[5] = 1;
                } else {
                    a[5]++;
                }
            }
            break;
        case 6: /* to the next scene */
            if (--S16_AT(a, 0x42) == 0) {
                a[5]++;
                g_ScriptedInteractionMode = 2;
                g_SceneState[7] = 2;
                *(s16 *)(g_SceneState + 0x32) = 0x104;
                g_SceneState[0x31] = 3;
            }
            break;
        }
        /* At the end he looks where the trolley leans. */
        if (g_TombaCutsceneControl != 0) {
            t = *(u8 **)(a + 0x10);
            inl_9C48(a, 0xB - S16_AT(t, 0x76), 0);
            f_AdvanceActorSkeletalAnimation(a);
        }
        break;
    }
    g_TombaX_s8Array = U16_AT(a, 0x2E);
    g_TombaY = U16_AT(a, 0x32);
    g_TombaZ_s8Array = U16_AT(a, 0x36);
    D_1F80016A = U16_AT(a, 0x58);
    D_1F800168 = U16_AT(a, 0x56);
}

typedef struct { u8 pad[0xC0]; u8 *parts[64]; } PartOwner;
extern u8 g_ScratchMatrix0[];
extern u8 g_ScratchMatrix1_u8Array[];
extern u8 g_ScratchMatrix2[];
/* Builds the root and per-part transforms for a model attached to the trolley/rider transform. */
void f_UpdateTrolleyAttachedModelTransforms(Tomba *tomba) {
    u8 *o = tomba->linked;
    u8 *s = g_ScratchMatrix0;
    u8 *m;
    s32 i;
    s32 pad[8];

    tomba->matrix[0] = S16_AT(o, 0x98);
    tomba->matrix[3] = S16_AT(o, 0x9E);
    tomba->matrix[6] = S16_AT(o, 0xA4);
    tomba->matrix[1] = S16_AT(o, 0x9A);
    tomba->matrix[4] = S16_AT(o, 0xA0);
    tomba->matrix[7] = S16_AT(o, 0xA6);
    tomba->matrix[2] = S16_AT(o, 0x9C);
    tomba->matrix[5] = S16_AT(o, 0xA2);
    tomba->matrix[8] = S16_AT(o, 0xA8);
    f_SetScaleMatrix(s, tomba->scaleX, tomba->scaleY, tomba->scaleZ);
    m = (u8 *)tomba->matrix;
    MulMatrix2(s, m);
    i = 0;
    tomba->x = S16_AT(o, 0x2E) - ((tomba->matrix[1] * tomba->heightOffset) >> 12);
    tomba->y = S16_AT(o, 0x32) - ((tomba->matrix[4] * tomba->heightOffset) >> 12);
    tomba->z = S16_AT(o, 0x36) - ((tomba->matrix[7] * tomba->heightOffset) >> 12);
    tomba->x += (tomba->matrix[0] * 37) >> 11;
    tomba->y += (tomba->matrix[3] * 37) >> 11;
    tomba->z += (tomba->matrix[6] * 37) >> 11;
    ApplyMatrix(m, (u8 *)&tomba->unk88, (u8 *)&tomba->matrixT[0]);
    tomba->matrixT[0] += tomba->x;
    tomba->matrixT[1] += tomba->y;
    tomba->matrixT[2] += tomba->z;
    if (tomba->partFrame != 0) {
        u8 *s0 = s;
        u8 *s1 = g_ScratchMatrix1_u8Array;
        u8 *s2 = g_ScratchMatrix2;
        do {
            s32 k = S16_AT(((PartOwner *)tomba)->parts[i], 6);
            f_SetScaleMatrix(s0, S16_AT(((PartOwner *)tomba)->parts[i], 0x38), S16_AT(((PartOwner *)tomba)->parts[i], 0x3A), S16_AT(((PartOwner *)tomba)->parts[i], 0x3C));
            RotMatrix_gte(((PartOwner *)tomba)->parts[i] + 8, s1);
            MulMatrix0(s1, s0, s2);
            if (k < 0) {
                MulMatrix0((u8 *)tomba->matrix, s2, ((PartOwner *)tomba)->parts[i] + 0x18);
                ApplyRotMatrix(((PartOwner *)tomba)->parts[i], ((PartOwner *)tomba)->parts[i] + 0x2C);
                S32_AT(((PartOwner *)tomba)->parts[i], 0x2C) += tomba->matrixT[0];
                S32_AT(((PartOwner *)tomba)->parts[i], 0x30) += tomba->matrixT[1];
                S32_AT(((PartOwner *)tomba)->parts[i], 0x34) += tomba->matrixT[2];
            } else {
                MulMatrix0(((PartOwner *)tomba)->parts[k] + 0x18, s2, ((PartOwner *)tomba)->parts[i] + 0x18);
                ApplyRotMatrix(((PartOwner *)tomba)->parts[i], ((PartOwner *)tomba)->parts[i] + 0x2C);
                S32_AT(((PartOwner *)tomba)->parts[i], 0x2C) += S32_AT(((PartOwner *)tomba)->parts[k], 0x2C);
                S32_AT(((PartOwner *)tomba)->parts[i], 0x30) += S32_AT(((PartOwner *)tomba)->parts[k], 0x30);
                S32_AT(((PartOwner *)tomba)->parts[i], 0x34) += S32_AT(((PartOwner *)tomba)->parts[k], 0x34);
            }
            i++;
        } while (i < tomba->partFrame);
    }
}

/* Counts set bits in Tomba field 0x2B, adds that many item 0x36 units without a message, and merges the mask
 * into persistent Seeds of Strength progress. */
void f_CollectTrolleySeedsOfStrength(Tomba *tomba) {
    s32 n = 0;
    s32 i;

    for (i = 0; i < 7; i++) {
        if ((tomba->hitAngle >> i) & 1) {
            n++;
        }
    }
    if (n != 0) {
        f_AddItemWithoutMessage(0x36, n);
        g_GameState.pad1[0x187] |= tomba->hitAngle;
    }
}

typedef struct CdMixAttr {
      u32 mask;
      u8 pad4[0x14];
      s32 mix;
      u8 pad1C[0xC];
} CdMixAttr;
typedef struct SVec { s16 vx, vy, vz, pad; } SVec;
typedef struct { u8 pad0[0xC]; s32 x; s32 y; s32 z; } CameraTarget;
typedef struct Range8b { s32 sector; s32 size; } Range8b;
typedef struct Linked { u8 pad0; u8 active; u8 pad2[0x1A]; void (*callback)(struct Linked *); u8 pad20[4]; struct Linked *next; } Linked;
typedef struct { u8 pad[0x48]; s32 n; } Counter48_808;
typedef struct CameraTarget2 { u8 pad0[2]; u16 x; u8 pad4[2]; u16 y; u8 pad8[2]; u16 z; } CameraTarget2;
typedef struct ChildList {
      u8 pad0[8];
      s16 count;
      u8 padA[2];
      u8 *children[1];
} ChildList;
typedef struct SoundHandle3 { u32 id; u8 pad4[8]; } SoundHandle3;
typedef struct ChildList2 {
      u8 pad0[3];
      u8 active;
      u8 pad4[4];
      s16 count;
      u8 padA[2];
      u8 *children[1];
} ChildList2;
typedef struct EventReward { u8 pad0; u8 ap; u8 pad2[10]; } EventReward;
typedef struct { s32 x, y, z; } Vec3i_74C;
typedef struct { u8 pad[0x1C]; Vec3i_74C v; } ConvTarget_74C;
typedef struct { u8 pad[0x2C]; Vec3i_74C pos; } PosHolder_858;
typedef struct UiRect { s16 x, y, w, h; } UiRect;
typedef struct { s32 sector; s32 size; } FileLoc_1E0;
typedef struct { u8 pad[0xA4]; void *a; void *pad2; void *b; } MenuText_854;
typedef struct { s32 x, y, z; } Vec3i_F08;
typedef struct { u8 pad[0x1C]; Vec3i_F08 v; } ConvTarget_F08;
typedef struct { s16 x, y, z; u8 flags; u8 pad; } SpawnPoint_8824;
typedef struct { u8 b[8]; } Bytes8_EE0;
typedef struct { u32 pos; u32 size; char name[16]; } CdFileLite;
typedef struct { u8 pad[0x48]; s32 bits; } Bits48_808;
typedef struct SoundHandle { u8 volume; u8 pad1[11]; } SoundHandle;
typedef struct Entry8 { u8 pad0[6]; u16 flags; } Entry8;
typedef struct Slot4C { u8 used; u8 pad[0x4B]; } Slot4C;
typedef struct Range8 { s32 sector; s32 size; } Range8;
typedef struct Slot40 { u8 used; u8 pad[0x3F]; } Slot40;
typedef struct SpuAttrLite { u32 mask; s16 mvolL; s16 mvolR; s16 h8; s16 hA; s16 hC; s16 hE; s16 h10; s16 h12; } SpuAttrLite;
typedef struct Slot4Cb { u8 b[0x4C]; } Slot4Cb;
typedef struct { u8 pad[0x18]; u8 isbg; u8 r0, g0, b0; } DrawEnvLite_E80A8;
typedef struct Slot40c { u8 pad0[7]; u8 index; u8 pad8[4]; s16 scale; u8 padE[0x32]; } Slot40c;
typedef struct Entry8w { u8 pad0[6]; u16 flags; } Entry8w;
typedef struct { u8 on; u8 flags; u8 pad[10]; } SpuVoiceSlot_238;
/* Changes a trolley-overlay actor animation only when the requested ID differs; starts directly or with a
 * blend and reports whether it changed. */
s32 f_SetTrolleyActorAnimation(Actor *actor, s32 anim, s32 blend)
{
    if (actor->animation == (u8)anim) {
        return 0;
    }
    actor->animation = anim;
    f_SetTombaHandModels(actor, anim);
    if ((s16)blend == 0) {
        f_StartActorSkeletalAnimation(actor, D_8011C0E8, anim);
    } else {
        f_StartActorSkeletalAnimationBlend(actor, D_8011C0E8, anim, (s16)blend);
    }
    return 1;
}

extern u8 g_Tomba[];
extern u8 D_1F800247;
/* Updates trolley-rider lighting/color state, refreshes attached transforms, and draws the rider model when
 * Tomba rendering is enabled. */
void f_UpdateAndDrawTrolleyRiderModel(void) {
    Tomba *tomba = g_Tomba;

    if (tomba->renderMode & 0xD0) {
        tomba->renderMode |= 2;
        if (!(tomba->renderMode & 0x20)) {
            if (tomba->renderMode & 0x10) {
                u8 p = D_1F800247;
                if (!(p & 0x30) && (p & 3) >= 2) {
                    tomba->tintR = 0xD0;
                    tomba->tintG = 0xD0;
                    tomba->tintB = 0xD0;
                } else if (tomba->renderMode & 0x80) {
                    tomba->tintR = ((s16)rsin((D_1F800247 & 0xF) << 7) >> 6) + 0x30;
                    tomba->tintG = 0x20;
                    tomba->tintB = 0x20;
                } else if (tomba->renderMode & 0x40) {
                    tomba->tintR = 0x20;
                    tomba->tintG = 0x20;
                    tomba->tintB = 0x20;
                } else {
                    tomba->tintR = 0x80;
                    tomba->tintG = 0x80;
                    tomba->tintB = 0x80;
                }
            } else {
                s32 v;
                if (tomba->renderMode & 0x80) {
                    v = ((s16)rsin((D_1F800247 & 0xF) << 7) >> 6) + 0x10;
                } else {
                    v = 0;
                }
                tomba->tintR = v + 0x20;
                tomba->tintG = 0x20;
                tomba->tintB = 0x20;
            }
        }
    } else {
        tomba->renderMode = 0;
    }
    f_UpdateTrolleyAttachedModelTransforms(tomba);
    if (tomba->active != 0) {
        f_DrawActorModelByRenderMode(tomba);
    }
}

extern u8 D_80111AEC[];
/* Sets or clears the visibility bit for one of the eight trolley challenge/progress HUD segments. */
void f_SetTrolleyHudSegmentEnabled(s32 i, s32 on) {
    if (i < 4) {
        if (on) {
            D_80111AEC[i * 8 + 0xA] |= 1;
        } else {
            D_80111AEC[i * 8 + 0xA] &= ~1;
        }
    } else if (i == 4) {
        if (on) {
            D_80111AEC[0x2A] |= 1;
            D_80111AEC[0x32] |= 1;
        } else {
            D_80111AEC[0x2A] &= ~1;
            D_80111AEC[0x32] &= ~1;
        }
    } else {
        if (on) {
            D_80111AEC[i * 8 + 0x12] |= 1;
        } else {
            D_80111AEC[i * 8 + 0x12] &= ~1;
        }
    }
}

typedef struct HudRec {
    s16 u, v, w, h;
    u16 clut;
} HudRec;
extern HudRec D_8011195C[];
extern u8 D_80111B40[];
extern s32 D_80111B44_funcs[] __asm__("D_80111B44");
extern u32 *g_UiPrimitiveCursor_funcs[] __asm__("g_UiPrimitiveCursor");
extern u16 D_800BF9B8_funcs[] __asm__("D_800BF9B8");
extern u32 *g_RenderOrderingTables_func __asm__("g_RenderOrderingTables");
extern u8 D_800BF9F8;
extern u8 D_800E7EAB;
extern u8 *D_1F800208;
extern u8 D_1F800135;
extern s32 g_TombaSupportOrbitRadius;
extern s32 D_1F800080;
extern s32 D_1F800084;
extern s32 D_1F800088;
extern s16 D_1F80008C[];
extern s32 D_1F800090;
extern u16 g_FrameCounter;
#define HUD_PKT g_UiPrimitiveCursor_funcs[0]
#define HUD_BLINK D_80111B44_funcs[0]
#define HUD_BEST D_800BF9B8_funcs[0]
#define HUD_GS ((u8 *)&g_GameState)
#define HUD_T (&D_8011195C[22])
#define HUD_DIG(n) (&D_8011195C[30 + (s16)(n)])
#define HUD_LINK(p, K) \
    do { \
        u32 *ot = g_RenderOrderingTables_func; \
        (p)[0] = ot[3] | (K); \
        ot[3] = (u32)(p); \
    } while (0)
#define HUD_SPR(p, COL, XY, RP) \
    { \
        HudRec *r; \
        s32 c = (COL); \
        s32 xy = (XY); \
        (p)[1] = c; \
        (p)[2] = xy; \
        r = (RP); \
        (p)[3] = ((r)->clut << 16) | ((r)->v << 8) | (r)->u; \
        (p)[4] = ((r)->h << 16) | (r)->w; \
        HUD_LINK(p, 0x04000000); \
        (p) += 5; \
    }
#define HUD_SPRQ(p, COL, XY, RP) \
    { \
        HudRec *r = (RP); \
        u32 *q = (p); \
        q[1] = (COL); \
        q[2] = (XY); \
        q[3] = ((r)->clut << 16) | ((r)->v << 8) | (r)->u; \
        q[4] = ((r)->h << 16) | (r)->w; \
        HUD_LINK(q, 0x04000000); \
        (p) = q + 5; \
    }
#define HUD_NOTES2 \
    { \
        s32 pad; \
    }
#define HUD_NOTES16 \
    HUD_NOTES2 \
    HUD_NOTES2 \
    HUD_NOTES2 \
    HUD_NOTES2 \
    HUD_NOTES2 \
    HUD_NOTES2 \
    HUD_NOTES2 \
    HUD_NOTES2
/* Draws trolley speed/progress indicators, collected Seeds of Strength, current and best times, and the Turbo
 * Trolley target meter. */
void f_DrawTrolleyRaceHud(void) {
    u32 *p;
    u8 *g;
    Tomba *tomba;
    u8 *a;
    s32 spd;
    s32 i;
    s32 j;
    s32 k2;
    s16 val;
    s32 bits;
    s32 n;
    s16 tm;
    s16 best;
    s16 m;
    s16 s;
    s16 d;
    s16 o;
    s16 f;
    s32 k;
    s32 half;
    s32 seg;
    u8 *gs;

    /* speed; below 0x780 it trembles */
    p = HUD_PKT;
    g = D_1F800208;
    a = g + 0x60;
    if (g[4] == 1) {
        s32 v = *(s16 *)(a + 0xC);
        spd = v * 11 / 512;
        if (v < 0x780) {
            s32 rn = rand();
            s32 v2 = spd - 2;
            spd = v2 + (rn >> 14);
            if (spd < 0) {
                spd = 0;
            }
        }
    } else {
        spd = 0;
    }
    val = spd;
    /* three digits */
    for (i = 0; i < 3;) {
        HUD_SPRQ(p, 0x64808080, (s16)(i * 16 + 0xF0) | 0xC80000, &D_8011195C[7 + val / D_80111B40[i]]);
        {
            s32 dv = D_80111B40[i++];
            val = val % dv;
        }
    }
    HUD_SPR(p, 0x64808080, 0xC80120, &D_8011195C[17]);
    SetDrawMode(p, 0, 0, 0xE, 0);
    HUD_LINK(p, 0x02000000);
    p += 3;
    bits = D_800BF9F8;
    /* The five seeds: the ones got in other races and in this one. */
    if (D_1F800135 != 0) {
        bits |= D_800E7EAB;
    }
    for (j = 0; j < 5; j++) {
        /* not got: semi-transparent */
        if (!((bits >> j) & 1)) {
            HUD_SPRQ(p, 0x66808080, (s16)(j * 16 + 16) | 0xC80000, &D_8011195C[HUD_BLINK >> 2]);
        } else {
            HUD_SPRQ(p, 0x64808080, (s16)(j * 16 + 16) | 0xC80000, &D_8011195C[HUD_BLINK >> 2]);
        }
    }
    /* They spin. */
    if (++HUD_BLINK >= 0x58) {
        HUD_BLINK = 0x48;
    }
    SetDrawMode(p, 0, 0, 0x6E, 0);
    HUD_LINK(p, 0x02000000);
    p += 3;
    n = g_TombaSupportOrbitRadius & 7;
    /* the countdown, in the middle */
    if (n != 0) {
        n--;
        if (n >= 3) {
            HUD_SPR(p, 0x66808080, 0x380020, &D_8011195C[n]);
        } else {
            HUD_SPR(p, 0x66808080, (s16)((0x140 - D_8011195C[n].w) / 2) | 0x380000, &D_8011195C[n]);
        }
    }
    HUD_PKT = p;
    SetDrawMode(p, 0, 0, 0x2E, 0);
    HUD_LINK(p, 0x02000000);
    /* the time: minutes, seconds, hundredths, from 30 frames a second */
    HUD_PKT = p + 3;
    tomba = g_Tomba;
    tm = ((u16 *)tomba)[0x20];
    best = HUD_BEST;
    p = HUD_PKT;
    HUD_SPR(p, 0x64808080, 0x200010, &HUD_T[0]);
    HUD_SPR(p, 0x64808080, 0x200018, &HUD_T[1]);
    HUD_SPR(p, 0x64808080, 0x200020, &HUD_T[2]);
    HUD_SPR(p, 0x64808080, 0x200028, &HUD_T[3]);
    m = tm / 1800;
    HUD_SPR(p, 0x64808080, 0x200038, HUD_DIG(m % 10));
    HUD_SPR(p, 0x64808080, 0x200040, &HUD_T[6]);
    s = (s16)(tm / 30) % 60;
    d = s / 10;
    o = s % 10;
    HUD_SPR(p, 0x64808080, 0x200048, HUD_DIG(d % 10));
    HUD_SPR(p, 0x64808080, 0x200050, HUD_DIG(o));
    HUD_SPR(p, 0x64808080, 0x200058, &HUD_T[7]);
    f = tm % 30;
    s = f * 100 / 30;
    d = s / 10;
    o = s % 10;
    HUD_SPR(p, 0x64808080, 0x200060, HUD_DIG(d % 10));
    HUD_SPR(p, 0x64808080, 0x200068, HUD_DIG(o));
    /* the best one, on the right */
    if (best != 0) {
        HUD_NOTES16;
        HUD_NOTES16;
        HUD_NOTES16;
        HUD_NOTES16;
        HUD_SPR(p, 0x64808080, 0x2000D0, &HUD_T[4]);
        HUD_SPR(p, 0x64808080, 0x2000D8, &HUD_T[3]);
        HUD_SPR(p, 0x64808080, 0x2000E0, &HUD_T[5]);
        HUD_SPR(p, 0x64808080, 0x2000E8, &HUD_T[0]);
        m = best / 1800;
        HUD_SPR(p, 0x64808080, 0x2000F8, HUD_DIG(m % 10));
        HUD_SPR(p, 0x64808080, 0x200100, &HUD_T[6]);
        s = (s16)(best / 30) % 60;
        d = s / 10;
        o = s % 10;
        HUD_SPR(p, 0x64808080, 0x200108, HUD_DIG(d % 10));
        HUD_SPR(p, 0x64808080, 0x200110, HUD_DIG(o));
        HUD_SPR(p, 0x64808080, 0x200118, &HUD_T[7]);
        f = best % 30;
        s = f * 100 / 30;
        d = s / 10;
        o = s % 10;
        HUD_SPR(p, 0x64808080, 0x200120, HUD_DIG(d % 10));
        HUD_SPR(p, 0x64808080, 0x200128, HUD_DIG(o));
    }
    HUD_PKT = p;
    SetDrawMode(p, 0, 0, 0x1F, 0);
    HUD_LINK(p, 0x02000000);
    HUD_PKT = p + 3;
    gs = HUD_GS;
    /* Turbo Trolley: a bar of eight pieces that empties with the time to beat; the piece that is ending
     * blinks. */
    if (gs[0x99] != 0xFF) {
        k = tomba->timer;
        k += k << 4;
        k /= *(s16 *)(gs + 0x186);
        half = k ^ 1;
        k >>= 1;
        k = 8 - k;
        half &= 1;
        if (k < 0) {
            k = 0;
            half = 0;
        } else if (k >= 9) {
            k = 8;
            half = 0;
        }
        seg = k;
        D_1F800080 = 3;
        D_1F800084 = 0x10000;
        D_1F800088 = 0x10000;
        D_1F80008C[0] = 0x1C;
        D_1F80008C[1] = 0xC0;
        D_1F800090 = 0;
        for (k2 = 7; k2 >= 0; k2--) {
            if (seg > 0) {
                f_SetTrolleyHudSegmentEnabled(k2, 1);
                seg--;
            } else if (seg == 0) {
                if (half != 0 && (g_FrameCounter & 1)) {
                    f_SetTrolleyHudSegmentEnabled(k2, 1);
                } else {
                    f_SetTrolleyHudSegmentEnabled(k2, 0);
                }
                seg--;
            } else {
                f_SetTrolleyHudSegmentEnabled(k2, 0);
            }
        }
        f_DrawProjectedSpriteDefinitionStream(D_80111AEC + 4, *(s32 *)D_80111AEC);
    }
}

extern M2C_UNK D_800F2418;
/* Top-level trolley overlay draw callback: prepares shared rendering, draws HUD and rider state, renders
 * visible trolley mesh cells, and finalizes the frame. */
void f_DrawTrolleyRaceOverlayFrame(void) {
    f_DrawPopupWindows();
    f_DrawGameplayHud();
    f_DrawTrolleyRaceHud();
    f_UpdateAndDrawTrolleyRiderModel();
    f_DrawClass4ActorRenderQueue();
    f_DrawVisibleTrolleyMeshCells(&D_800F2418);
    f_DrawPresentationActorList();
}

typedef struct { s32 w[8]; } Blk20;
extern u8 g_InteriorTransitionGate;
extern s32 D_8011BAE8;
extern u8 *D_8011BB34;
extern s32 D_8011BB38[];
extern u8 D_8011BB4C[];
void f_InitializeTrolleyModelAndTrackState(Actor *a);
void f_SpawnUncollectedTrolleySeeds(void);
void f_UpdateTrolleyMovementAndCamera(Actor *a);
void f_CollectNearbyTrolleySeeds(void);
u8 *f_AllocateActor();
void f_UpdateDetachedTrolleyActor(Actor *a);
/* Lifecycle controller for the player trolley. Initializes the model and seed effects, advances course
 * markers, handles finish presentation, and spawns the detached trolley actor. */
void f_UpdatePlayerTrolleyActor(Actor *actor) {
    u8 *q = (u8 *)&actor->unk60;
    Actor *b;
    Tomba *tomba;

    switch (actor->state) {
    case 0:
        f_InitializeTrolleyModelAndTrackState(actor);
        f_SpawnUncollectedTrolleySeeds();
        D_8011BAE8 = -400;
        actor->state = 1;
        actor->subState = 0;
    case 1:
        f_UpdateTrolleyMovementAndCamera(actor);
        switch (actor->subState) {
        case 0:
            D_8011BB34 = f_SpawnMovementHintActor(0x17, 3);
            g_TombaSupportOrbitRadius &= ~7;
            actor->step = 0;
            actor->subState++;
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
            if (D_8011BB38[actor->subState - 1] < actor->z) {
                g_TombaSupportOrbitRadius &= ~7;
                if (actor->subState < 5) {
                    if (actor->subState == 4) {
                        D_8011BB34[4] = 2;
                        g_Tomba[5]++;
                    }
                    g_TombaSupportOrbitRadius |= actor->subState;
                    f_PlaySoundEffect(D_8011BB4C[actor->subState - 1], 0, 0xF);
                }
                actor->subState++;
            }
            break;
        case 6:
            f_CollectNearbyTrolleySeeds();
            if (g_TombaCutsceneControl != 0) {
                f_PlaySoundEffect(0x8A, 0, 7);
                g_TombaSupportOrbitRadius = (g_TombaSupportOrbitRadius & ~7) | 5;
                actor->subState++;
            }
            break;
        case 7:
            S16_AT(q, 0xE) = S16_AT(q, 0xE) >> 1;
            S16_AT(q, 0x10) = S16_AT(q, 0x10) >> 1;
            U16_AT(q, 0xC) += (0x3C0 - S16_AT(q, 0xC)) >> 6;
            if (S16_AT(q, 0x16) < 0) {
                U16_AT(q, 0x16)++;
            } else if (S16_AT(q, 0x16) > 0) {
                U16_AT(q, 0x16)--;
            }
            break;
        }
        if (g_ScriptedInteractionMode == 2 && g_InteriorTransitionGate == 0) {
            actor->state = 3;
        }
        break;
    case 2:
        switch (actor->subState) {
        case 0:
            tomba = g_Tomba;
            b = f_AllocateActor(0, 3, 4, 0x26);
            *(void (**)(u8 *))((u8 *)&b->callback) = f_UpdateDetachedTrolleyActor;
            AS_PTR(b->linked) = tomba;
            AS_PTR(tomba->linked) = b;
            b->x = AS_U16(actor->x);
            b->y = AS_U16(actor->y);
            b->z = AS_U16(actor->z);
            b->subtype = actor->subStep;
            *(Blk20 *)((u8 *)b->matrix) = *(Blk20 *)((u8 *)actor->matrix);
            actor->active = 1;
            f_QueueClass4ActorForRender(actor);
            f_UpdateActorUnscaledPartTransforms(actor);
            actor->subState++;
        case 1:
            f_UpdateTrolleyMovementAndCamera(actor);
            if (g_ScriptedInteractionMode == 2 && D_800BF80D == 2) {
                actor->state = 3;
            }
            break;
        }
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

typedef struct TrkNode {
    s16 pos[3];
    s16 flags;
    u8 pad8[8];
    s16 m[3][3];
    u8 pad22[2];
    union { s32 w; struct { s16 lo; s16 len; } h; } u2;
    union { s32 w; struct { s16 lo; s16 len; } h; } u;
    u8 pad2c[4];
} TrkNode;
extern TrkNode D_80111B48[];
typedef struct { s32 obj; s32 idx; u8 pad8[8]; s32 a, b, c; s32 f1C; } TrkSeed_B738;
extern TrkSeed_B738 D_8011BA48[];
/* Spawns the five collectible Seed of Strength effects at track-node-relative positions, omitting seeds
 * already present in the persistent collection mask. */
void f_SpawnUncollectedTrolleySeeds(void) {
    CameraTarget2 c;
    TrkSeed_B738 *e;
    s32 i;

    i = 0;
    e = D_8011BA48;
loop: {
        TrkNode *n = &D_80111B48[e->idx];
        if (!((D_800BF9F8 >> i) & 1)) {
            c.x = n->pos[0];
            c.y = n->pos[1];
            c.z = n->pos[2];
            c.x += (n->m[0][0] * e->a) >> 12;
            c.y += (n->m[1][0] * e->a) >> 12;
            c.z += (n->m[2][0] * e->a) >> 12;
            c.x += (n->m[0][1] * e->b) >> 12;
            c.y += (n->m[1][1] * e->b) >> 12;
            c.z += (n->m[2][1] * e->b) >> 12;
            c.x += (n->m[0][2] * e->c) >> 12;
            c.y += (n->m[1][2] * e->c) >> 12;
            c.z += (n->m[2][2] * e->c) >> 12;
            e->obj = f_SpawnTransientEffectAtFixedPosition(0x401, &c, 0, n);
            e->f1C = 0;
        } else {
            e->obj = 0;
        }
    }
    i++;
    e++;
    if (i < 5) goto loop;
}

extern TrkNode *D_8011BB50;
extern s32 D_8011BB54;
extern s32 D_8011BB58;
extern s32 D_8011BB5C;
typedef struct { s16 x, y, z; } TrkPos_B910;
/* Tests the trolley against the five spawned seeds, queues item 0x36 pickup messages, retires collected
 * effects, and accumulates the run-local seed mask. */
void f_CollectNearbyTrolleySeeds(void) {
    Tomba *tomba = g_Tomba;
    u8 *a = D_1F800208;
    TrkPos_B910 p;
    TrkNode *cur;
    u8 *t;
    s32 i;

    f_UpdateTrolleyAttachedModelTransforms(tomba);
    {
        s16 x = *(s16 *)(((PartOwner *)tomba)->parts[1] + 0x2C);
        cur = *(TrkNode **)(a + 0x60);
        p.x = x;
    }
    p.y = *(s16 *)(((PartOwner *)tomba)->parts[1] + 0x30);
    p.z = *(s16 *)(((PartOwner *)tomba)->parts[1] + 0x34);
    t = a + 0x60;
    p.x -= (cur->m[0][2] * *(s16 *)(t + 0xA)) >> 12;
    p.y -= (cur->m[1][2] * *(s16 *)(t + 0xA)) >> 12;
    p.z -= (cur->m[2][2] * *(s16 *)(t + 0xA)) >> 12;
    if (D_8011BB50 != cur) {
        D_8011BB5C = 0;
    }
    if (!(AS_S16(tomba->appearanceFlags) & 0x8200)) {
        if (++D_8011BB5C < 3) {
            for (i = 0; i < 5; i++) {
                TrkNode *n = &D_80111B48[D_8011BA48[i].idx];
                u8 *o = (u8 *)D_8011BA48[i].obj;
                if (o != NULL) {
                    if (n == cur) {
                        s32 dx = *(s16 *)(o + 0x2C) - p.x;
                        s32 dy = *(s16 *)(o + 0x2E) - p.y;
                        s32 dz = *(s16 *)(o + 0x30) - p.z;
                        s32 d = (u16)f_IntegerSquareRootRounded(dx * dx + dy * dy + dz * dz);
                        if (!(t[0x12] & 1)) {
                            d >>= 2;
                        }
                        if (d < 150) {
                            if (D_8011BA48[i].f1C == 0) {
                                u8 *s = f_SpawnTransientEffect(0x1F, 0);
                                if (s != NULL) {
                                    *(s16 *)(s + 0x2C) = *(s16 *)((u8 *)D_8011BA48[i].obj + 0x2C);
                                    *(s16 *)(s + 0x2E) = *(s16 *)((u8 *)D_8011BA48[i].obj + 0x2E);
                                    *(s16 *)(s + 0x30) = *(s16 *)((u8 *)D_8011BA48[i].obj + 0x30);
                                }
                                D_8011BA48[i].f1C = 1;
                                ((u8 *)D_8011BA48[i].obj)[4] = 2;
                                f_QueueItemMessage(0x36, 2);
                                tomba->hitAngle |= 1 << i;
                            }
                        } else {
                            D_8011BA48[i].f1C = 0;
                        }
                    } else {
                        D_8011BA48[i].f1C = 0;
                    }
                }
            }
        }
    }
    D_8011BB50 = *(TrkNode **)t;
    D_8011BB54 = *(s16 *)(t + 0xE);
    D_8011BB58 = *(s16 *)(t + 0x16);
}

typedef struct TrkMat { s16 m[3][3]; s16 pad; s32 t[3]; } TrkMat;
typedef struct { u8 pad0[0x12]; s16 h; s16 w; } TrkDims_BBB8;
extern TrkDims_BBB8 D_8011BAEC;
/* Offsets a trolley transform around its banking pivot using the current bank angle and trolley body offset. */
void f_ApplyTrolleyBankingTransformAdjustment(Actor *actor, TrkMat *m, s32 ang) {
    TrkDims_BBB8 *d = &D_8011BAEC;
    s32 w = abs(d->w) + 0x1D;
    s32 h = abs(d->h) + 0x17;
    s32 c, s, x, y, z;
    s32 pad[2];

    if (ang < 0) {
        w = -w;
    }
    c = rcos(ang);
    x = (w * c + h * rsin(ang)) >> 12;
    s = rsin(ang);
    y = (-w * s + h * rcos(ang)) >> 12;
    x -= w;
    y -= h;
    m->t[0] += (x * m->m[0][2]) >> 12;
    m->t[1] += (x * m->m[1][2]) >> 12;
    m->t[2] += (x * m->m[2][2]) >> 12;
    m->t[0] += (y * m->m[0][1]) >> 12;
    m->t[1] += (y * m->m[1][1]) >> 12;
    m->t[2] += (y * m->m[2][1]) >> 12;
    z = -(abs(d->h) + 0x17) - actor->unk8A;
    m->t[0] += (z * m->m[0][1]) >> 12;
    m->t[1] += (z * m->m[1][1]) >> 12;
    m->t[2] += (z * m->m[2][1]) >> 12;
}

typedef struct { u16 v[7]; } TrkPartDef;
extern TrkPartDef D_8011BAEC_TrkPartDefArray[];
extern u8 *g_FileTableEntry18;
extern u8 D_80111B48_u8Array[];
typedef struct { s32 a, b; } TrkPair_BDEC;
extern TrkPair_BDEC D_8011BCD8[];
extern s32 D_8011C0D8;
extern s32 D_8011C0DC;
void f_UpdatePlayerTrolleyActor(Actor *a);
/* Allocates five trolley model parts, selects standard or upgraded model resources, initializes track/motion
 * fields, and resets camera history for the player trolley. */
void f_InitializeTrolleyModelAndTrackState(Actor *actor) {
    u8 *t = (u8 *)&actor->unk60;
    TrkPartDef *d = D_8011BAEC_TrkPartDefArray;
    GameState *g = &g_GameState;
    u8 *base;
    s32 *offs;
    u8 *e;
    s32 i;

    actor->partFrame = 5;
    actor->partCount = 5;
    base = g_FileTableEntry18;
    actor->renderMode = 0;
    actor->renderKind = 0;
    offs = (s32 *)(base + 4);
    for (i = 0; i < 5; d++, i++) {
        ((PartOwner *)actor)->parts[i] = f_AllocateActorModelPart();
        *(u16 *)(((PartOwner *)actor)->parts[i] + 6) = d->v[0];
        *(u16 *)(((PartOwner *)actor)->parts[i] + 0) = d->v[1];
        *(u16 *)(((PartOwner *)actor)->parts[i] + 2) = d->v[2];
        *(u16 *)(((PartOwner *)actor)->parts[i] + 4) = d->v[3];
        *(u16 *)(((PartOwner *)actor)->parts[i] + 8) = d->v[4];
        *(u16 *)(((PartOwner *)actor)->parts[i] + 0xA) = d->v[5];
        *(u16 *)(((PartOwner *)actor)->parts[i] + 0xC) = d->v[6];
        if (i == 0) {
            if (g->pad1[0x97] == 0xFF && g->pad1[0x96] == g->pad1[0x97]) {
                *(u8 **)(((PartOwner *)actor)->parts[0] + 0x40) = base + offs[3];
            } else {
                *(u8 **)(((PartOwner *)actor)->parts[i] + 0x40) = base + offs[0];
            }
        } else {
            *(u8 **)(((PartOwner *)actor)->parts[i] + 0x40) = base + offs[1];
        }
    }
    actor->rotX = 0;
    actor->rotY = 0;
    actor->rotZ = 0;
    actor->unk8A = 0;
    *(u8 **)t = D_80111B48_u8Array;
    *(s16 *)(t + 0xC) = 0x8D0;
    t[0x12] = 1;
    *(s16 *)(t + 4) = 0;
    *(s16 *)(t + 6) = 0;
    *(s16 *)(t + 8) = 0;
    *(s16 *)(t + 0xA) = 0;
    *(s16 *)(t + 0x16) = 0;
    actor->velY = 0;
    if (actor->callback == f_UpdatePlayerTrolleyActor) {
        D_1F800208 = actor;
        g_TombaSupportOrbitRadius = 0;
        e = f_SpawnTransientEffect(0x402, -0x3C);
        if (e != NULL) {
            *(s32 *)(e + 0x50) = 2;
            *(s32 *)(e + 0x54) = -0xA0;
            *(u8 **)(e + 0x10) = actor;
        }
        e = f_SpawnTransientEffect(0x402, -0x3C);
        if (e != NULL) {
            *(s32 *)(e + 0x50) = 4;
            *(s32 *)(e + 0x54) = 0xA0;
            *(u8 **)(e + 0x10) = actor;
        }
        {
            s32 *q0;
            s32 *q1;
            s32 *b;
            i = 0;
            b = &D_8011BCD8[0].a;
            q1 = b + 1;
            q0 = b;
            do {
                *q0 = 0;
                *q1 = 0;
                q1 += 2;
                i++;
                q0 += 2;
            } while (i < 0x80);
        }
        D_8011C0D8 = 0;
        D_8011C0DC = 0;
    }
    actor->timer2 = 0;
    *(s16 *)(t + 0x18) = 0;
    *(s16 *)(t + 0x1A) = 0;
    t[0x13] = 0;
}

/* Walks the trolley track with the segment-length field at 0x26 and interpolates position and orientation.
 * This path is used while the trolley is detached from the normal grounded path. */
TrkNode *f_SampleAirborneTrolleyTrack(TrkNode *n0, s32 dist, s16 *sv, TrkMat *m) {
    TrkNode *n = n0;
    s32 d = dist;
    TrkNode *cur;
    TrkNode *base;
    s32 t;
    s16 v;
    s32 dx, dy, dz;

    if (n == NULL) {
restart:
        n = D_80111B48;
    }
again:
    if (d >= 0) {
fwd:
        cur = n;
        n = cur + 1;
        if (n->u2.w == 0) goto found;
        if (d < cur->u2.h.len) goto found;
        do {
            d -= cur->u2.h.len;
        } while (0);
        goto fwd;
    } else {
        base = D_80111B48;
back:
        cur = n;
        n = cur - 1;
        if (n < base) {
            do {
                n++;
            } while (n->u2.w != 0);
            goto again;
        }
        d += n->u2.h.len;
        if (d < 0) goto back;
        {
            TrkNode *tmp = n;
            n = cur;
            cur = tmp;
        }
    }
found:
    if (n->u2.w == 0) goto restart;
    t = (d << 16) / cur->u2.h.len;
    dx = (n->pos[0] - cur->pos[0]) * t;
    dy = (n->pos[1] - cur->pos[1]) * t;
    dz = (n->pos[2] - cur->pos[2]) * t;
    v = cur->pos[0] + (dx >> 16);
    sv[0] = v;
    m->t[0] = v;
    v = cur->pos[1] + (dy >> 16);
    sv[1] = v;
    m->t[1] = v;
    v = cur->pos[2] + (dz >> 16);
    sv[2] = v;
    m->t[2] = v;
    sv[3] = d;
    {
        s16 (*cm)[3] = cur->m;
        if (!(n->flags & 0x8000)) {
            s16 (*nm)[3] = n->m;
            m->m[0][2] = cm[0][0] + (((nm[0][0] - cm[0][0]) * t) >> 16);
            m->m[1][2] = cm[1][0] + (((nm[1][0] - cm[1][0]) * t) >> 16);
            m->m[2][2] = cm[2][0] + (((nm[2][0] - cm[2][0]) * t) >> 16);
            m->m[0][1] = cm[0][1] + (((nm[0][1] - cm[0][1]) * t) >> 16);
            m->m[1][1] = cm[1][1] + (((nm[1][1] - cm[1][1]) * t) >> 16);
            m->m[2][1] = cm[2][1] + (((nm[2][1] - cm[2][1]) * t) >> 16);
            m->m[0][0] = cm[0][2] + (((nm[0][2] - cm[0][2]) * t) >> 16);
            m->m[1][0] = cm[1][2] + (((nm[1][2] - cm[1][2]) * t) >> 16);
            m->m[2][0] = cm[2][2] + (((nm[2][2] - cm[2][2]) * t) >> 16);
        }
    }
    return cur;
}

/* Walks the trolley track with the segment-length field at 0x2A and interpolates position and orientation.
 * This is the normal grounded trolley path. */
TrkNode *f_SampleGroundedTrolleyTrack(TrkNode *n0, s32 dist, s16 *sv, TrkMat *m) {
    TrkNode *n = n0;
    s32 d = dist;
    TrkNode *cur;
    TrkNode *base;
    s32 t;
    s16 v;
    s32 dx, dy, dz;

    if (n == NULL) {
restart:
        n = D_80111B48;
    }
again:
    if (d >= 0) {
fwd:
        cur = n;
        n = cur + 1;
        if (n->u2.w == 0) goto found;
        if (d < cur->u.h.len) goto found;
        do {
            d -= cur->u.h.len;
        } while (0);
        goto fwd;
    } else {
        base = D_80111B48;
back:
        cur = n;
        n = cur - 1;
        if (n < base) {
            do {
                n++;
            } while (n->u.w != 0);
            goto again;
        }
        d += n->u.h.len;
        if (d < 0) goto back;
        {
            TrkNode *tmp = n;
            n = cur;
            cur = tmp;
        }
    }
found:
    if (n->u.w == 0) goto restart;
    t = (d << 16) / cur->u.h.len;
    dx = (n->pos[0] - cur->pos[0]) * t;
    dy = (n->pos[1] - cur->pos[1]) * t;
    dz = (n->pos[2] - cur->pos[2]) * t;
    v = cur->pos[0] + (dx >> 16);
    sv[0] = v;
    m->t[0] = v;
    v = cur->pos[1] + (dy >> 16);
    sv[1] = v;
    m->t[1] = v;
    v = cur->pos[2] + (dz >> 16);
    sv[2] = v;
    m->t[2] = v;
    sv[3] = d;
    {
        s16 (*cm)[3] = cur->m;
        if (!(n->flags & 0x8000)) {
            s16 (*nm)[3] = n->m;
            m->m[0][2] = cm[0][0] + (((nm[0][0] - cm[0][0]) * t) >> 16);
            m->m[1][2] = cm[1][0] + (((nm[1][0] - cm[1][0]) * t) >> 16);
            m->m[2][2] = cm[2][0] + (((nm[2][0] - cm[2][0]) * t) >> 16);
            m->m[0][1] = cm[0][1] + (((nm[0][1] - cm[0][1]) * t) >> 16);
            m->m[1][1] = cm[1][1] + (((nm[1][1] - cm[1][1]) * t) >> 16);
            m->m[2][1] = cm[2][1] + (((nm[2][1] - cm[2][1]) * t) >> 16);
            m->m[0][0] = cm[0][2] + (((nm[0][2] - cm[0][2]) * t) >> 16);
            m->m[1][0] = cm[1][2] + (((nm[1][2] - cm[1][2]) * t) >> 16);
            m->m[2][0] = cm[2][2] + (((nm[2][2] - cm[2][2]) * t) >> 16);
        }
    }
    return cur;
}

u8 *f_SpawnTransientEffect();
/* Spawns a wheel/rail transient effect at a trolley-relative lateral offset and gives it randomized velocity
 * along the trolley transform. */
void f_SpawnTrolleyWheelSpark(Actor *actor, s32 k) {
    s16 *m = (s16 *)((u8 *)actor->matrix);
    s16 *n = (s16 *)(PTR_AT(actor, 0x60) + 0x10);
    u8 *e = f_SpawnTransientEffect(0x400, -0x28);
    s16 *p;
    s32 r;
    s32 s;
    s32 v;
    s32 x;
    s32 y;
    s32 z;

    if (e == NULL || actor->state != 1) {
        return;
    }
    x = actor->x;
    y = actor->y;
    z = actor->z;
    x += (m[2] * k) >> 12;
    y += (m[5] * k) >> 12;
    z += (m[8] * k) >> 12;
    x += -(m[0] * 0x6E) >> 12;
    y += -(m[3] * 0x6E) >> 12;
    z += -(m[6] * 0x6E) >> 12;
    x += (m[1] * 3) >> 6;
    y += (m[4] * 3) >> 6;
    p = (s16 *)(e + 0x2C);
    z += (m[7] * 3) >> 6;
    *(s16 *)(e + 0x2C) = x;
    *(s16 *)(e + 0x2E) = y;
    *(s16 *)(e + 0x30) = z;
    r = (rand() >> 8) + 0x300;
    s = (rand() * rand() >> 16) + 0x3E00;
    if (k < 0) {
        v = 0x40 - (rand() >> 8);
    } else {
        v = (rand() >> 8) - 0x40;
    }
    p[4] = ((n[2] >> 4) * r) >> 12;
    p[5] = ((n[5] >> 4) * r) >> 12;
    p[6] = ((n[8] >> 4) * r) >> 12;
    p[5] -= (s * 13) >> 12;
    p[4] += ((n[0] >> 3) * v) >> 12;
    p[5] += ((n[3] >> 3) * v) >> 12;
    p[6] += ((n[6] >> 3) * v) >> 12;
}

typedef struct { s16 x, y, z, w; } V3;
typedef struct { u8 pad0[0x3A]; s16 x; u8 pad3C[2]; s16 y; u8 pad40[2]; s16 z; } CamS;
typedef struct { u8 pad0[2]; s16 x; u8 pad4[2]; s16 y; u8 pad8[2]; s16 z; } CamT;
#define q dz
#define d dx
#define HIST ((V3 *)D_8011BCD8)[D_8011C0D8]
extern u8 g_Camera[];
extern u8 g_CameraState_u8Array[];
/* Samples ahead/behind the trolley, smooths camera target and history, and updates the shared camera
 * transform for grounded and airborne motion. */
void f_UpdateTrolleyRaceCamera(Actor *actor) {
    V3 sv2;
    TrkMat m2;
    V3 sv;
    TrkMat m;
    register u8 *t __asm__("$23") = (u8 *)&actor->unk60;
    CamS *c;
    s32 dist;
    s32 k;
    s32 x, y, z;
    s32 dx, dy, dz;
    s32 len;
    s32 e;
    TrkNode *n;
    V3 *p;
    register TrkNode *n_f __asm__("$4");

    { register s32 z __asm__("$2"); __asm__("" : "=r"(z)); c = (CamS *)g_CameraState_u8Array; __asm__("" : : "r"(z)); }
    d = (s16)U16_AT(t, 0xC) >> 4;
    dist = S16_AT(t, 0xA) + d;
    /* On the rails: look at the track ahead; the faster, the further. */
    if (t[0x12] & 1) {
        do {
            e = d + 0x3E8;
        } while (0);
        {
            register s32 a1r __asm__("$5");
            register s16 *a2r __asm__("$6");
            register TrkMat *a3r __asm__("$7");
            register TrkNode *a0r __asm__("$4");
            a1r = dist + e;
            a2r = (s16 *)&sv;
            a3r = &m;
            a0r = *(TrkNode **)((u8 *)&actor->unk60);
            __asm__("" : : "r"(a0r), "r"(a1r), "r"(a2r), "r"(a3r));
            f_SampleAirborneTrolleyTrack(a0r, a1r, a2r, a3r);
            d = -d;
            __asm__("" : : "r"(d));
        }
        c->x = sv.x;
        c->y = sv.y + *(u16 *)&D_8011C0DC;
        c->z = sv.z;
        x = actor->x;
        y = actor->y;
        z = actor->z;
        q = -0xC8;
        x += (actor->matrix[0] * q) >> 12;
        z += (actor->matrix[6] * q) >> 12;
        k = d;
        n = *(TrkNode **)((u8 *)&actor->unk60);
        /* Two stretches of the track with a camera nearer to the trolley. */
        if ((n >= &D_80111B48[279] && n <= &D_80111B48[310]) || (n >= &D_80111B48[480] && n <= &D_80111B48[500])) {
            s32 dy2;
            c->x += (x - c->x) >> 2;
            dy2 = actor->y - c->y;
            c->z += (z - c->z) >> 2;
            c->y += dy2 >> 1;
        } else {
            /* behind it, along the line to the point ahead */
            y += (actor->matrix[3] * q) >> 9;
            dx = sv.x - actor->x;
            dy = sv.y - actor->y;
            dz = sv.z - actor->z;
            len = f_IntegerSquareRootRounded(dx * dx + dy * dy + dz * dz) & 0xFFFF;
            {
                s32 tx = dx * -1000 / len;
                s32 ty = dy * -1000 / len;
                s32 tz = dz * -1000 / len;
                dx = tx + actor->x;
                dy = ty + actor->y;
                dz = tz + actor->z;
            }
            /* half and half */
            do {
                x = (x + dx) >> 1;
                y = (y + dy) >> 1;
            } while (0);
            z = (z + dz) >> 1;
        }
        f_SampleAirborneTrolleyTrack(*(TrkNode **)t, dist - 0x5DC, (s16 *)&sv2, &m2);
        {
            CamT *s = (CamT *)g_Camera;
            V3 *hb = (V3 *)D_8011BCD8;
            s32 hi = D_8011C0D8;
            s->x = hb[hi].x;
            s->y = hb[hi].y + *(u16 *)&D_8011BAE8;
            s->z = hb[hi].z;
        }
        n_f = *(TrkNode **)t;
        /* a stretch where it looks from higher up */
        if ((u32)((n_f - D_80111B48) - 0xFD) < 0xB) {
            y -= 0xC8;
        }
        /* Move slowly there, faster on the rest. */
        if ((n_f >= &D_80111B48[279] && n_f <= &D_80111B48[310]) || (n_f >= &D_80111B48[480] && n_f <= &D_80111B48[500])) {
            CamT *s = (CamT *)g_Camera;
            s->x += (x - s->x) >> 4;
            s->y += (y - s->y) >> 4;
            s->z += (z - s->z) >> 4;
        } else {
            CamT *s = (CamT *)g_Camera;
            s->x += (x - s->x) >> 3;
            s->y += (y - s->y) >> 3;
            s->z += (z - s->z) >> 3;
        }
    } else {
        /* In the air: from where the trolley was eight frames ago. */
        CamT *s;
        s32 v;
        V3 *p3;
        f_SampleGroundedTrolleyTrack(*(TrkNode **)((u8 *)&actor->unk60), dist + 0x3E8, (s16 *)&sv, &m);
        s = (CamT *)g_Camera;
        c->x += (sv.x - c->x) >> 2;
        { s32 yy = actor->y + D_8011C0DC;
        c->z += (sv.z - c->z) >> 2;
        c->y += (yy - c->y) >> 2; }
        v = (s16)actor->velY >> 4;
        k = v * 3;
        {
        V3 *hb = (V3 *)D_8011BCD8;
        s32 hi = D_8011C0D8;
        s->x = hb[hi].x;
        /* an eighth of the way each frame */
        s->y = hb[hi].y + *(u16 *)&D_8011BAE8;
        s->z = hb[hi].z;
        }
        s->x += (c->x - s->x) >> 3;
        s->y += (c->y - s->y) >> 3;
        s->z += (c->z - s->z) >> 3;
    }
    __asm__("" : : "m"(D_8011C0DC));
    {
        s32 *pb = (s32 *)D_8011BCD8;
        __asm__("" : : "m"(*pb));
        pb = 0;
    }
    {
        s32 i = D_8011C0D8;
        s32 d = D_8011C0DC;
        V3 *h = &((V3 *)D_8011BCD8)[i];
        h->x = actor->x;
        d += (k - d) / 2;
        /* Remember the last eight places of the trolley. */
        h->y = actor->y;
        h->z = actor->z;
        i++;
        __asm__("" : : "r"(d));
        __asm__("" : : "r"(d));
        __asm__("" : : "r"(d));
        __asm__("" : : "r"(d));
        __asm__("" : : "r"(i));
        D_8011C0D8 = i & 7;
        D_8011C0DC = d;
    }
}

typedef struct {
    u16 type;
    u8 pad2[6];
    u8 mag0;
    u8 mag1;
    u8 x;
    u8 y;
} TrolleyPadAnalog;
extern TrolleyPadAnalog g_ControllerTypeId;
extern u16 g_ButtonsHeld;
extern u16 g_ButtonsPressedThisFrame;
extern u16 g_DashButton;
extern u16 g_JumpButton;
extern u16 g_AttackButton;
/* Converts analog or digital left/right input into bounded trolley steering and sets the braking/spark flag
 * while an action button is held. */
void f_UpdateTrolleySteeringInput(Actor *actor) {
    u8 *b = (u8 *)&actor->unk60;
    u8 k;

    if (actor->state != 1 || (u32)(actor->subState - 5) >= 2) {
        return;
    }
    {
        TrolleyPadAnalog *p = &g_ControllerTypeId;

        if ((p->y | p->x) != 0 && p->type == 7) {
            s16 sx = (s8)p->x;
            s16 h = (s8)p->y / 2;
            s16 d = sx * sx + h * h;
            s16 v = *(s16 *)(b + 0x16);

            if (sx == 0) {
                v = 0;
            } else if (sx < 0) {
                if (d > 10000) {
                    v -= 2;
                } else {
                    v -= 1;
                }
                if (v < -7) {
                    v = -7;
                }
            } else {
                if (d > 10000) {
                    v += 2;
                } else {
                    v += 1;
                }
                if (v >= 8) {
                    v = 7;
                }
            }
            *(s16 *)(b + 0x16) = v;
            b[0x13] = 1;
        } else {
            if (g_ButtonsPressedThisFrame & PAD_LEFT) {
                k = 2;
            } else if (g_ButtonsPressedThisFrame & PAD_RIGHT) {
                k = 3;
            } else if (g_ButtonsHeld & PAD_LEFT) {
                k = 2;
            } else if (g_ButtonsHeld & PAD_RIGHT) {
                k = 3;
            } else {
                k = 1;
            }
            switch (k) {
            case 2:
                if (*(s16 *)(b + 0x16) >= -6) {
                    (*(s16 *)(b + 0x16))--;
                }
                break;
            case 3:
                if (*(s16 *)(b + 0x16) < 7) {
                    (*(s16 *)(b + 0x16))++;
                }
                break;
            case 1:
                if (b[0x13] != k) {
                    actor->timer2 = 3;
                } else if (actor->timer2 > 0) {
                    (actor->timer2)--;
                } else {
                    actor->timer2 = 0;
                    if (*(s16 *)(b + 0x16) > 0) {
                        (*(s16 *)(b + 0x16))--;
                    } else if (*(s16 *)(b + 0x16) < 0) {
                        (*(s16 *)(b + 0x16))++;
                    }
                }
                break;
            case 0:
                break;
            }
            b[0x13] = k;
        }
    }
    if ((b[0x12] & 1) && (g_ButtonsHeld & (g_DashButton | g_JumpButton | g_AttackButton))) {
        b[0x12] |= 8;
    }
}

/* Updates track traversal, banking, speed, sparks, sounds, vibration, and landing for the light-alloy/Quick
 * the Trolley physics variant. */
void f_UpdateUpgradedTrolleyPhysics(Actor *actor) {
    u8 *q = (u8 *)&actor->unk60;
    TrkMat m;
    TrkMat r;
    TrkMat m2;
    s16 sv[8];
    s32 ty;
    s32 ang;
    s32 e;
    u16 e0;
    s16 t;
    s32 d;
    s32 v;
    s32 s;
    s32 k;
    s16 dd;
    s32 e2;
    s32 z;
    TrkNode *n;

    /* The same as the standard one with other numbers: it leans less, slows down less, and brakes less. q
     * +0xA = place on the track, +0xC = speed, +0xE = how much it leans, +0x10 = how fast that changes,
     * +0x16 = which way Tomba leans. */
    if (q[0x12] & 1) {
        m = *(TrkMat *)((u8 *)actor->matrix);
        ty = m.t[1];
        S16_AT(q, 0xA) += S16_AT(q, 0xC) >> 4;
        n = f_SampleAirborneTrolleyTrack(*(TrkNode **)((u8 *)&actor->unk60), S16_AT(q, 0xA), (s16 *)((u8 *)&actor->unk64), &m);
        *(TrkNode **)((u8 *)&actor->unk60) = n;
        e = S16_AT(q, 0xE);
        /* Small angles are softened by a sine. */
        if (e >= 0x2AB) {
            ang = e;
        } else if (e < -0x2AA) {
            ang = e;
        } else {
            ang = (rsin((e << 10) / 0x2AA) * 0x2AA) >> 12;
        }
        f_SetIdentityMatrix(&r);
        RotMatrixX(ang, &r);
        MulMatrix(&m, &r);
        f_ApplyTrolleyBankingTransformAdjustment(actor, &m, ang);
        if (S16_AT(q, 0xE) > 0x1000) {
            S16_AT(q, 0xE) = 0x1000;
        }
        if (S16_AT(q, 0xE) < -0x1000) {
            S16_AT(q, 0xE) = -0x1000;
        }
        e0 = S16_AT(q, 0xE);
        dd = (t = ratan2(m.m[2][0], m.m[0][0])) - U16_AT(q, 0x14);
        /* The curve of the track throws it to the outside; Tomba's weight adds to that. */
        if (dd < -0x800) {
            dd += 0x1000;
        } else if (dd > 0x800) {
            dd -= 0x1000;
        }
        S16_AT(q, 0xE) += S16_AT(q, 0x10) >> 4;
        S16_AT(q, 0x10) += ((((S16_AT(q, 0xC) * dd) >> 6) * 10) / 4) >> 5;
        S16_AT(q, 0x10) += S16_AT(q, 0x16) * 12;
        S16_AT(q, 0x14) = t;
        /* It goes from one side to the other: a bump that takes away part of the swing. */
        if ((s16)(e0 ^ U16_AT(q, 0xE)) < 0) {
            v = (S16_AT(q, 0x10) * 3) >> 3;
            S16_AT(q, 0x10) = v;
            if (actor->state == 1 && __builtin_abs(v) > 0xC8) {
                f_StartControllerVibration(0, 0, 0x90, 1);
            }
        }
        /* back towards the middle */
        if (S16_AT(q, 0xE) > 0) {
            S16_AT(q, 0x10) -= 0x38;
        } else {
            S16_AT(q, 0x10) += 0x38;
        }
        /* friction */
        if (S16_AT(q, 0x10) > 0) {
            S16_AT(q, 0x10) -= 3;
            if (S16_AT(q, 0x10) < 0) {
                S16_AT(q, 0x10) = 0;
            }
        } else {
            S16_AT(q, 0x10) += 3;
            if (S16_AT(q, 0x10) > 0) {
                S16_AT(q, 0x10) = 0;
            }
        }
        if ((s16)(U16_AT(q, 0x10) ^ U16_AT(q, 0xE)) >= 0) {
            S16_AT(q, 0x10) -= S16_AT(q, 0x10) >> 2;
        }
        S16_AT(q, 0xC) += (rsin(m.m[1][0] >> 2) * 41) >> 12;
        e2 = S16_AT(q, 0xE);
        d = __builtin_abs(e2);
        d -= 0x71;
        /* It leans too much: the wheel rubs, with sparks, and it goes slower. */
        if (d > 0) {
            d *= 25;
            S16_AT(q, 0xC) -= d / 569;
            if (S16_AT(q, 0xE) < 0) {
                k = 0xA0;
                q[0x12] |= 4;
            } else {
                k = -0xA0;
                q[0x12] |= 2;
            }
            f_SpawnTrolleyWheelSpark(actor, k);
            if (actor->state == 1) {
                S16_AT(q, 0x1A) += S16_AT(q, 0xC) >> 4;
                if (S16_AT(q, 0x1A) > 0x4E2) {
                    S16_AT(q, 0x1A) -= 0x4E2;
                    f_PlaySoundEffect(0x82, 0, -0x41);
                }
            }
        }
        /* the brake */
        if (q[0x12] & 8) {
            f_SpawnTrolleyWheelSpark(actor, 0xA0);
            f_SpawnTrolleyWheelSpark(actor, -0xA0);
            q[0x12] |= 6;
            if (!(actor->timer & 3)) {
                f_PlaySoundEffect(0x82, 0, -0x41);
            }
            S16_AT(q, 0xC) -= 0x20;
        }
        /* the noise of the rails, by distance */
        if (actor->state == 1) {
            S16_AT(q, 0x18) += S16_AT(q, 0xC) >> 4;
            if (S16_AT(q, 0x18) > 0x8CA) {
                S16_AT(q, 0x18) -= 0x8CA;
                f_PlaySoundEffect(0x80, 0, -0x14);
            }
        }
        /* Too fast over the top: it leaves the rails. */
        if (ty + actor->velY + 0x8D < m.t[1] && m.m[1][0] < 0) {
            S16_AT(q, 0xE) = 0;
            S16_AT(q, 0x10) = 0;
            q[0x12] &= 0xFE;
            actor->velY = m.t[1] - ty;
            f_ApplyTrolleyBankingTransformAdjustment(actor, &m, 0);
            *(TrkMat *)((u8 *)actor->matrix) = m;
            return;
        }
        actor->velY = m.t[1] - ty;
        *(TrkMat *)((u8 *)actor->matrix) = m;
    } else {
        /* In the air: forwards at the same speed, and falling. */
        S16_AT(q, 0xA) += S16_AT(q, 0xC) >> 4;
        *(TrkNode **)((u8 *)&actor->unk60) = f_SampleGroundedTrolleyTrack(*(TrkNode **)((u8 *)&actor->unk60), S16_AT(q, 0xA), sv, &m2);
        actor->matrix[8] = 0x1000;
        actor->matrix[4] = 0x1000;
        actor->matrix[0] = 0x1000;
        actor->matrix[7] = 0;
        actor->matrix[6] = 0;
        actor->matrix[5] = 0;
        actor->matrix[3] = 0;
        actor->matrix[2] = 0;
        actor->matrix[1] = 0;
        RotMatrixY(S16_AT(*(TrkNode **)((u8 *)&actor->unk60), 0xA) - 0x400, (u8 *)actor->matrix);
        actor->matrixT[0] = sv[0];
        actor->matrixT[2] = sv[2];
        S16_AT(q, 0xA) = sv[3];
        actor->matrixT[1] += actor->velY >> 4;
        actor->velY += 0x47;
        /* It lands. */
        if (actor->state == 1 && sv[1] < actor->matrixT[1]) {
            f_StartControllerVibration(0, 0, 0x90, 1);
            f_PlaySoundEffect(0x83, 0, 0);
            S16_AT(q, 0xE) = 0;
            S16_AT(q, 0x10) = 0;
            actor->velY = 0;
            q[0x12] |= 1;
            z = -(abs(D_8011BAEC.h) + 0x17) - actor->unk8A;
            actor->matrixT[0] += (z * actor->matrix[1]) >> 12;
            actor->matrixT[1] += (z * actor->matrix[4]) >> 12;
            actor->matrixT[2] += (z * actor->matrix[7]) >> 12;
        }
    }
}

/* Updates track traversal, banking, speed, sparks, sounds, vibration, and landing for the standard trolley
 * physics variant. */
void f_UpdateStandardTrolleyPhysics(Actor *actor) {
    u8 *q = (u8 *)&actor->unk60;
    TrkMat m;
    TrkMat r;
    TrkMat m2;
    s16 sv[8];
    s32 ty;
    s32 ang;
    s32 e;
    u16 e0;
    s16 t;
    s32 d;
    s32 v;
    s32 s;
    s32 k;
    s16 dd;
    s32 z;
    s32 e2;
    TrkNode *n;

    /* q[0x12]: 1 on the rails, 2 / 4 rubbing on one side, 8 braking. q +0xA = place on the track, +0xC =
     * speed, +0xE = how much it leans, +0x10 = how fast that changes, +0x16 = which way Tomba leans. */
    if (q[0x12] & 1) {
        m = *(TrkMat *)((u8 *)actor->matrix);
        ty = m.t[1];
        S16_AT(q, 0xA) += S16_AT(q, 0xC) >> 4;
        n = f_SampleAirborneTrolleyTrack(*(TrkNode **)((u8 *)&actor->unk60), S16_AT(q, 0xA), (s16 *)((u8 *)&actor->unk64), &m);
        *(TrkNode **)((u8 *)&actor->unk60) = n;
        e = S16_AT(q, 0xE);
        /* Small angles are softened by a sine. */
        if (e >= 0x2AB) {
            ang = e;
        } else if (e < -0x2AA) {
            ang = e;
        } else {
            ang = (rsin((e << 10) / 0x2AA) * 0x2AA) >> 12;
        }
        f_SetIdentityMatrix(&r);
        RotMatrixX(ang, &r);
        MulMatrix(&m, &r);
        f_ApplyTrolleyBankingTransformAdjustment(actor, &m, ang);
        if (S16_AT(q, 0xE) > 0x1000) {
            S16_AT(q, 0xE) = 0x1000;
        }
        if (S16_AT(q, 0xE) < -0x1000) {
            S16_AT(q, 0xE) = -0x1000;
        }
        e0 = S16_AT(q, 0xE);
        dd = (t = ratan2(m.m[2][0], m.m[0][0])) - U16_AT(q, 0x14);
        /* The curve of the track throws it to the outside; Tomba's weight adds to that. */
        if (dd < -0x800) {
            dd += 0x1000;
        } else if (dd > 0x800) {
            dd -= 0x1000;
        }
        S16_AT(q, 0xE) += S16_AT(q, 0x10) >> 4;
        S16_AT(q, 0x10) += (((S16_AT(q, 0xC) * dd) >> 6) * 3) >> 5;
        S16_AT(q, 0x10) += S16_AT(q, 0x16) * 14;
        S16_AT(q, 0x14) = t;
        /* It goes from one side to the other: a bump that takes away part of the swing. */
        if ((s16)(e0 ^ U16_AT(q, 0xE)) < 0) {
            v = (S16_AT(q, 0x10) * 4) >> 3;
            S16_AT(q, 0x10) = v;
            if (actor->state == 1 && __builtin_abs(v) > 0xC8) {
                f_StartControllerVibration(0, 0, 0x90, 1);
            }
        }
        /* back towards the middle */
        if (S16_AT(q, 0xE) > 0) {
            S16_AT(q, 0x10) -= 0x44;
        } else {
            S16_AT(q, 0x10) += 0x44;
        }
        /* friction */
        if (S16_AT(q, 0x10) > 0) {
            S16_AT(q, 0x10) -= 3;
            if (S16_AT(q, 0x10) < 0) {
                S16_AT(q, 0x10) = 0;
            }
        } else {
            S16_AT(q, 0x10) += 3;
            if (S16_AT(q, 0x10) > 0) {
                S16_AT(q, 0x10) = 0;
            }
        }
        if ((s16)(U16_AT(q, 0x10) ^ U16_AT(q, 0xE)) >= 0) {
            S16_AT(q, 0x10) -= (S16_AT(q, 0x10) * 3) >> 3;
        }
        /* Up or down the slope: the speed changes. */
        if (m.m[1][0] < 0) {
            S16_AT(q, 0xC) += (rsin(m.m[1][0] >> 2) * 41) >> 12;
        } else {
            S16_AT(q, 0xC) += (rsin(m.m[1][0] >> 2) * 53) >> 12;
        }
        e2 = S16_AT(q, 0xE);
        d = __builtin_abs(e2);
        d -= 0x71;
        /* It leans too much: the wheel rubs, with sparks, and it goes slower. */
        if (d > 0) {
            S16_AT(q, 0xC) -= (d * 40) / 569;
            if (S16_AT(q, 0xE) < 0) {
                k = 0xA0;
                q[0x12] |= 4;
            } else {
                k = -0xA0;
                q[0x12] |= 2;
            }
            f_SpawnTrolleyWheelSpark(actor, k);
            f_SpawnTrolleyWheelSpark(actor, k);
            if (actor->state == 1) {
                S16_AT(q, 0x1A) += S16_AT(q, 0xC) >> 4;
                if (S16_AT(q, 0x1A) > 0x4E2) {
                    S16_AT(q, 0x1A) -= 0x4E2;
                    f_PlaySoundEffect(0x82, 0, -0x41);
                }
            }
        }
        /* the brake */
        if (q[0x12] & 8) {
            f_SpawnTrolleyWheelSpark(actor, 0xA0);
            f_SpawnTrolleyWheelSpark(actor, -0xA0);
            f_SpawnTrolleyWheelSpark(actor, 0xA0);
            f_SpawnTrolleyWheelSpark(actor, -0xA0);
            q[0x12] |= 6;
            if (!(actor->timer & 3)) {
                f_PlaySoundEffect(0x82, 0, -0x41);
            }
            S16_AT(q, 0xC) -= 0x30;
        }
        /* the noise of the rails, by distance */
        if (actor->state == 1) {
            S16_AT(q, 0x18) += S16_AT(q, 0xC) >> 4;
            if (S16_AT(q, 0x18) > 0x8CA) {
                S16_AT(q, 0x18) -= 0x8CA;
                f_PlaySoundEffect(0x80, 0, -0x14);
            }
        }
        /* Too fast over the top: it leaves the rails. */
        if (ty + actor->velY + 0x8D < m.t[1] && m.m[1][0] < 0) {
            S16_AT(q, 0xE) = 0;
            S16_AT(q, 0x10) = 0;
            q[0x12] &= 0xFE;
            actor->velY = m.t[1] - ty;
            f_ApplyTrolleyBankingTransformAdjustment(actor, &m, 0);
            *(TrkMat *)((u8 *)actor->matrix) = m;
            return;
        }
        actor->velY = m.t[1] - ty;
        *(TrkMat *)((u8 *)actor->matrix) = m;
    } else {
        /* In the air: forwards at the same speed, and falling. */
        S16_AT(q, 0xA) += S16_AT(q, 0xC) >> 4;
        *(TrkNode **)((u8 *)&actor->unk60) = f_SampleGroundedTrolleyTrack(*(TrkNode **)((u8 *)&actor->unk60), S16_AT(q, 0xA), sv, &m2);
        actor->matrix[8] = 0x1000;
        actor->matrix[4] = 0x1000;
        actor->matrix[0] = 0x1000;
        actor->matrix[7] = 0;
        actor->matrix[6] = 0;
        actor->matrix[5] = 0;
        actor->matrix[3] = 0;
        actor->matrix[2] = 0;
        actor->matrix[1] = 0;
        RotMatrixY(S16_AT(*(TrkNode **)((u8 *)&actor->unk60), 0xA) - 0x400, (u8 *)actor->matrix);
        actor->matrixT[0] = sv[0];
        actor->matrixT[2] = sv[2];
        S16_AT(q, 0xA) = sv[3];
        actor->matrixT[1] += actor->velY >> 4;
        actor->velY += 0x47;
        /* It lands. */
        if (actor->state == 1 && sv[1] < actor->matrixT[1]) {
            f_StartControllerVibration(0, 0, 0x90, 1);
            f_PlaySoundEffect(0x83, 0, 0);
            S16_AT(q, 0xE) = 0;
            S16_AT(q, 0x10) = 0;
            actor->velY = 0;
            q[0x12] |= 1;
            z = -(abs(D_8011BAEC.h) + 0x17) - actor->unk8A;
            actor->matrixT[0] += (z * actor->matrix[1]) >> 12;
            actor->matrixT[1] += (z * actor->matrix[4]) >> 12;
            actor->matrixT[2] += (z * actor->matrix[7]) >> 12;
        }
    }
}

extern u8 D_80111BA8[];
/* f_DetectTrolleyFinishRegion, inlined */
static inline void inl_8010E834(Actor *actor) {
    s8 *g = g_SceneState;
    u8 *q = (u8 *)&actor->unk60;
    u8 b1[0x20];
    u8 b2[8];

    if (g[5] != 0) {
        return;
    }
    if ((u16)(U16_AT(q, 0xE) + 0x2AA) >= 0x555) {
        actor->subStep = 0;
        g[5] = 1;
        return;
    }
    if (!(q[0x12] & 1)) {
        return;
    }
    if (!(S16_AT(PTR_AT(actor, 0x60), 6) & 0x8000)) {
        return;
    }
    if (S16_AT(f_SampleAirborneTrolleyTrack(PTR_AT(actor, 0x60), S16_AT(q, 0xA) - 0x3E8, b2, b1), 6) & 0x8000) {
        actor->subStep = 1;
        g[5] = 1;
    }
}
/* Shared trolley movement wrapper: reads steering, chooses standard or upgraded physics from event state,
 * detects the finish region, rotates model parts, and updates the camera. */
void f_UpdateTrolleyMovementAndCamera(Actor *actor) {
    u8 *q = (u8 *)&actor->unk60;
    u8 *r;
    s32 d;

    q[0x12] &= 0xF1;
    actor->timer++;
    if (PTR_AT(actor, 0x60) <= D_80111BA8) {
        S16_AT(q, 0xC) = 0x8D0;
        S16_AT(q, 0xE) = 0;
        S16_AT(q, 0x10) = 0;
        S16_AT(q, 0x16) = 0;
        q[0x12] |= 1;
    }
    if (actor->state == 1) {
        f_UpdateTrolleySteeringInput(actor);
    } else {
        S16_AT(q, 0xE) = S16_AT(q, 0xE) >> 1;
        S16_AT(q, 0x10) = S16_AT(q, 0x10) >> 1;
        S16_AT(q, 0xC) += (0x3C0 - S16_AT(q, 0xC)) >> 6;
        if (S16_AT(q, 0x16) < 0) {
            S16_AT(q, 0x16)++;
        } else if (S16_AT(q, 0x16) > 0) {
            S16_AT(q, 0x16)--;
        }
    }
    if (g_GameState.pad1[0x97] == 0xFF && g_GameState.pad1[0x96] == g_GameState.pad1[0x97]) {
        f_UpdateStandardTrolleyPhysics(actor);
        r = (u8 *)&actor->unk60;
        if (S16_AT(r, 0xC) < 0x8D0) {
            S16_AT(r, 0xC) = 0x8D0;
        } else if (S16_AT(r, 0xC) > 0x3510) {
            S16_AT(r, 0xC) = 0x3510;
        }
    } else {
        f_UpdateUpgradedTrolleyPhysics(actor);
        r = (u8 *)&actor->unk60;
        if (S16_AT(r, 0xC) < 0x8D0) {
            S16_AT(r, 0xC) = 0x8D0;
        } else if (S16_AT(r, 0xC) > 0x1A80) {
            S16_AT(r, 0xC) = 0x1A80;
        }
    }
    inl_8010E834(actor);
    actor->x = U16_AT(actor, 0xAC);
    actor->y = U16_AT(actor, 0xB0);
    actor->z = U16_AT(actor, 0xB4);
    d = S16_AT(q, 0xC) >> 2;
    S16_AT(actor->parts[1], 0xC) += d;
    S16_AT(actor->parts[2], 0xC) += d;
    S16_AT(actor->parts[3], 0xC) += d;
    S16_AT(actor->parts[4], 0xC) += d;
    if (actor->state == 1) {
        actor->active = 1;
        f_QueueClass4ActorForRender(actor);
    }
    f_UpdateActorUnscaledPartTransforms(actor);
    f_UpdateTrolleyRaceCamera(actor);
}

extern u8 *D_8011BB60;
u8 *f_SpawnMovementHintActor(s32, s32);
/* Updates an alternate trolley course actor and writes the low three HUD/progress bits as it crosses fixed Z
 * thresholds; exact on-screen identity needs runtime confirmation. */
void f_UpdateTrolleyCourseProgressActor(Actor *actor) {
    s32 y;

    switch (actor->step) {
    case 0:
        actor->step = 1;
        D_8011BB60 = f_SpawnMovementHintActor(0x17, 3);
    case 1:
        f_UpdateTrolleyMovementAndCamera(actor);
        y = actor->z;
        g_TombaSupportOrbitRadius &= ~7;
        if (y >= -0x5BA) {
            D_8011BB60[4] = 2;
            actor->step++;
        } else if (y >= -0x1829) {
            g_TombaSupportOrbitRadius |= 3;
        } else if (y >= -0x2960) {
            g_TombaSupportOrbitRadius |= 2;
        } else if (y >= -0x39C8) {
            g_TombaSupportOrbitRadius |= 1;
        }
        break;
    case 2:
        f_UpdateTrolleyMovementAndCamera(actor);
        {
            s32 v = g_TombaSupportOrbitRadius & ~7;
            s32 z = actor->z;
            g_TombaSupportOrbitRadius = v;
            if (z >= 0xA72) {
                actor->step++;
            } else {
                g_TombaSupportOrbitRadius = v | 4;
            }
        }
        break;
    case 3:
        f_UpdateTrolleyMovementAndCamera(actor);
        if (D_800BF80D != 0) {
            actor->state = 2;
        }
        break;
    }
}

extern u8 *g_Tomba_target;
/* Controls the trolley copy spawned for the finish/crash presentation, including initial launch velocity,
 * model updates, and cleanup after the result transition. */
void f_UpdateDetachedTrolleyActor(Actor *actor) {
    u8 *b = (u8 *)&actor->unk60;

    switch (actor->state) {
    case 0:
        f_PlaySoundEffect(0x8C, 0, 0x14);
        g_TombaSupportOrbitRadius |= 7;
        f_InitializeTrolleyModelAndTrackState(actor);
        actor->state = 1;
        actor->subState = 0;
        actor->step = 0;
        switch (actor->subtype) {
        case 0:
            if (S16_AT(b, 0xE) < 0) {
                actor->unk4E = (actor->matrix[2] * 15) >> 11;
                actor->unk50 = (actor->matrix[5] * 15) >> 11;
                actor->unk52 = (actor->matrix[8] * 15) >> 11;
            } else {
                actor->unk4E = (actor->matrix[2] * -30) >> 12;
                actor->unk50 = (actor->matrix[5] * -30) >> 12;
                actor->unk52 = (actor->matrix[8] * -30) >> 12;
            }
            break;
        case 1:
            actor->unk4E = (actor->matrix[1] * 15) >> 11;
            actor->unk50 = (actor->matrix[4] * 15) >> 11;
            actor->unk52 = (actor->matrix[7] * 15) >> 11;
            break;
        }
        g_Tomba_target = actor;
    case 1:
        switch (actor->subState) {
        case 0:
            actor->subState++;
        case 1:
            actor->unk4E += actor->unk4E >> 5;
            actor->unk50 += actor->unk50 >> 5;
            actor->unk52 += actor->unk52 >> 5;
            actor->x += actor->unk4E;
            actor->y += actor->unk50;
            actor->z += actor->unk52;
            actor->active = 1;
            actor->matrixT[0] = actor->x;
            actor->matrixT[1] = actor->y;
            actor->matrixT[2] = actor->z;
            f_QueueClass4ActorForRender(actor);
            f_UpdateActorUnscaledPartTransforms(actor);
            break;
        }
        if (g_ScriptedInteractionMode == 2 && D_800BF80D == 2) {
            actor->state = 3;
        }
        break;
    case 2:
        break;
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

extern M2C_UNK D_8011B748;
/* Returns true when the trolley's current track-node pointer has advanced beyond the finish-node address
 * 0x8011B748. */
s32 f_HasTrolleyPassedFinishTrackNode(void *arg0) {
    return (u32) &D_8011B748 < (u32) U32_AT(arg0, 0x60);
}

/* Sets the trolley finish flag once banking is near center and both the current and look-behind nodes carry
 * the terminal track marker. */
void f_DetectTrolleyFinishRegion(u8 *a) {
    s8 *g = g_SceneState;
    u8 *q = a + 0x60;
    u8 b1[0x20];
    u8 b2[8];

    if (g[5] != 0) {
        return;
    }
    if ((u16)(U16_AT(q, 0xE) + 0x2AA) >= 0x555) {
        a[7] = 0;
        g[5] = 1;
        return;
    }
    if (!(q[0x12] & 1)) {
        return;
    }
    if (!(S16_AT(PTR_AT(a, 0x60), 6) & 0x8000)) {
        return;
    }
    if (S16_AT(f_SampleAirborneTrolleyTrack(PTR_AT(a, 0x60), S16_AT(q, 0xA) - 0x3E8, b2, b1), 6) & 0x8000) {
        a[7] = 1;
        g[5] = 1;
    }
}

void f_ClampTrolleySideShort(s32 arg0) {
    s16 temp_v1;
    void *temp_a0;

    temp_a0 = arg0 + 0x60;
    temp_v1 = S16_AT(temp_a0, 0xC);
    if (temp_v1 < 0x8D0) {
        S16_AT(temp_a0, 0xC) = 0x8D0;
        return;
    }
    if (temp_v1 >= 0x1A81) {
        S16_AT(temp_a0, 0xC) = 0x1A80;
    }
}

void f_ClampTrolleySideLong(s32 arg0) {
    s16 temp_v1;
    void *temp_a0;

    temp_a0 = arg0 + 0x60;
    temp_v1 = S16_AT(temp_a0, 0xC);
    if (temp_v1 < 0x8D0) {
        S16_AT(temp_a0, 0xC) = 0x8D0;
        return;
    }
    if (temp_v1 >= 0x3511) {
        S16_AT(temp_a0, 0xC) = 0x3510;
    }
}

extern s32 D_800A3F90;
extern s32 D_800A3F94;
void f_CollectTrolleyMeshCellsInTriangle(u8 *a, s32 *p0, s32 *p1, s32 *p2);
/* Builds a triangular camera-footprint in the trolley spatial grid and asks the triangle rasterizer to
 * collect visible mesh-cell indices. */
void f_BuildVisibleTrolleyMeshCellList(u8 *a) {
    u8 *s = g_Camera;
    s32 p0[2];
    s32 p1[2];
    s32 p2[2];
    s32 ang;
    s32 r;
    s32 dx;
    s32 dz;

    D_800A3F90 = 0x3E80;
    D_800A3F94 = 0x1C7;
    ang = (-(s16)*(volatile u16 *)(s + 0x22) - D_800A3F94) & 0xFFF;
    p0[0] = *(s16 *)(s + 2);
    p0[1] = *(s16 *)(s + 0xA);
    p1[0] = p0[0] + ((rsin(ang) * D_800A3F90) >> 12);
    p1[1] = p0[1] + ((rcos(ang) * D_800A3F90) >> 12);
    ang = (D_800A3F94 - *(s16 *)(s + 0x22)) & 0xFFF;
    p2[0] = p0[0] + ((rsin(ang) * D_800A3F90) >> 12);
    p2[1] = p0[1] + ((rcos(ang) * D_800A3F90) >> 12);
    r = __builtin_abs(rsin(*(s16 *)(s + 0x20)));
    dx = (rsin(-*(s16 *)(s + 0x22)) * r) >> 12;
    dz = (rcos(-*(s16 *)(s + 0x22)) * r) >> 12;
    dx = (dx * D_800A3F90 * 5) >> 16;
    dz = (dz * D_800A3F90 * 5) >> 16;
    p1[0] -= dx;
    p0[0] -= dx;
    p2[0] -= dx;
    p1[0] += 0x8000;
    p2[0] += 0x8000;
    p1[1] -= dz;
    p2[1] -= dz;
    p0[1] -= dz;
    p0[0] += 0x8000;
    p0[1] += 0x8000;
    p1[1] += 0x8000;
    p2[1] += 0x8000;
    p0[0] /= 1024;
    p0[1] /= 1024;
    p1[0] /= 1024;
    p1[1] /= 1024;
    p2[0] /= 1024;
    p2[1] /= 1024;
    a[6] = 0;
    f_CollectTrolleyMeshCellsInTriangle(a, p0, p1, p2);
}

extern s8 *g_FileTable[];
typedef struct { u8 pad[0x10]; u16 cells[1]; } GridCellList;
static inline void tri_span_e610(u8 *a, s32 y, s32 l, s32 r) {
    s32 x;
    s16 *p;
    s32 off;

    if (y >= 0 && y < S16_AT(a, 0xA)) {
        if (r >= S16_AT(a, 8)) r = S16_AT(a, 8) - 1;
        x = l;
        if (x < 0) x = 0;
        p = (s16 *)g_FileTable[8];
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
/* Rasterizes a 2D triangle over the trolley mesh grid and appends nonempty cell indices, capped at 0xFE
 * entries. */
void f_CollectTrolleyMeshCellsInTriangle(u8 *a, s32 *p0, s32 *p1, s32 *p2) {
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
void f_SelectAreaEnvironmentMesh(u8 *a)
{
    u16 *p = g_FileTableEntry8;
    u16 t;

    *(u16 **)(a + 0xC) = p;
    *(u16 *)(a + 8) = p[0];
    t = p[1];
    a[7] = 0;
    *(u16 *)(a + 0xA) = t;
}

typedef struct {
    s16 x, y, z;
    u8 u, v;
    u8 r, g, b;
    u8 pad[5];
} DqVert;
typedef struct {
    u32 tag;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    u8 u0, v0;
    u16 clut;
    u8 r1, g1, b1, p1;
    s16 x1, y1;
    u8 u1, v1;
    u16 tpage;
    u8 r2, g2, b2, p2;
    s16 x2, y2;
    u8 u2, v2;
    u16 pad2;
    u8 r3, g3, b3, p3;
    s16 x3, y3;
    u8 u3, v3;
    u16 pad3;
} DqGT4;
extern u32 *g_RenderOrderingTables_u32Ptr;
extern s32 D_8011C0E4;
#define AVG(D_, P_, Q_)                                                                                                   \
    (D_).x = ((P_)->x + (Q_)->x) >> 1;                                                                                    \
    (D_).y = ((P_)->y + (Q_)->y) >> 1;                                                                                    \
    (D_).z = ((P_)->z + (Q_)->z) >> 1;                                                                                    \
    (D_).u = ((P_)->u + (Q_)->u) >> 1;                                                                                    \
    (D_).v = ((P_)->v + (Q_)->v) >> 1;                                                                                    \
    (D_).r = ((P_)->r + (Q_)->r) >> 1;                                                                                    \
    (D_).g = ((P_)->g + (Q_)->g) >> 1;                                                                                    \
    (D_).b = ((P_)->b + (Q_)->b) >> 1;
/* Recursively subdivides a textured, Gouraud-shaded trolley mesh quad, projects it, and appends visible
 * POLY_GT4 packets. */
DqGT4 *f_DrawSubdividedTrolleyTexturedQuad(u8 *src, DqGT4 *p, s32 depth, DqVert *v0, DqVert *v1, DqVert *v2,
                                           DqVert *v3)
{
    DqVert m[5];
    s32 pp;
    s32 flag;
    s32 z0, z1, z2, z3;
    s32 a, b, e, otz, d;
    u32 *ot;
    u32 *o;

    /* Divide it in four, depth times. */
    if (depth != 0) {
        AVG(m[0], v0, v1)
        AVG(m[1], v2, v3)
        AVG(m[2], v0, v2)
        AVG(m[3], v1, v3)
        AVG(m[4], &m[1], &m[2])
        d = depth - 1;
        p = f_DrawSubdividedTrolleyTexturedQuad(src, p, d, v0, &m[0], &m[2], &m[4]);
        p = f_DrawSubdividedTrolleyTexturedQuad(src, p, d, &m[0], v1, &m[4], &m[3]);
        p = f_DrawSubdividedTrolleyTexturedQuad(src, p, d, &m[2], &m[4], v2, &m[1]);
        p = f_DrawSubdividedTrolleyTexturedQuad(src, p, d, &m[4], &m[3], &m[1], v3);
    } else {
        D_8011C0E4++;
        RotTransPers4(v0, v1, v2, v3, &p->x0, &p->x1, &p->x2, &p->x3, &pp, &flag);
        /* outside the screen */
        if (!((u16)p->x0 < 320 || (u16)p->x1 < 320 || (u16)p->x2 < 320 || (u16)p->x3 < 320)) {
            return p;
        }
        if (!((u16)p->y0 < 240 || (u16)p->y1 < 240 || (u16)p->y2 < 240 || (u16)p->y3 < 240)) {
            return p;
        }
        ReadSZfifo4(&z0, &z1, &z2, &z3);
        a = z1;
        /* the furthest corner */
        if (a < z0) {
            a = z0;
        }
        b = z3;
        if (b < z2) {
            b = z2;
        }
        if (b < a) {
            b = a;
        }
        otz = b >> 2;
        e = (otz - 0xE9) >> 10;
        otz = (otz >> e) + (e << 9);
        if ((u32)(otz - 4) >= 0x7FC) {
            otz = -1;
        }
        if (flag >= 0) {
            if (otz < 6) {
                return p;
            }
            /* near enough: make the primitive */
            if (otz < 0x7D0) {
                ot = g_RenderOrderingTables_u32Ptr;
                if (otz < 5) {
                    otz = 5;
                }
                p->clut = *(u16 *)(src + 0xA);
                p->tpage = *(u16 *)(src + 0xE);
                p->code = 0x3C;
                p->r0 = v0->r;
                p->g0 = v0->g;
                p->b0 = v0->b;
                p->u0 = v0->u;
                p->v0 = v0->v;
                p->r1 = v1->r;
                p->g1 = v1->g;
                p->b1 = v1->b;
                p->u1 = v1->u;
                p->v1 = v1->v;
                p->r2 = v2->r;
                p->g2 = v2->g;
                p->b2 = v2->b;
                p->u2 = v2->u;
                p->v2 = v2->v;
                p->r3 = v3->r;
                p->g3 = v3->g;
                p->b3 = v3->b;
                p->u3 = v3->u;
                p->v3 = v3->v;
                /* The corners that are too near are black. */
                if (z0 < 0x514) {
                    p->r0 = p->g0 = p->b0 = 0;
                }
                if (z1 < 0x514) {
                    p->r1 = p->g1 = p->b1 = 0;
                }
                if (z2 < 0x514) {
                    p->r2 = p->g2 = p->b2 = 0;
                }
                if (z3 < 0x514) {
                    p->r3 = p->g3 = p->b3 = 0;
                }
                o = ot + otz;
                p->tag = *o | 0x0C000000;
                *o = (u32)p;
                p++;
            }
        }
    }
    return p;
}

typedef struct {
    u8 u, v;
} SubUV;
typedef struct {
    s16 x, y;
    s32 pad;
} SubXY;
typedef struct {
    u32 tag;
    u32 rgb0;
    s16 x0, y0;
    u8 u0, v0;
    u16 clut;
    u32 rgb1;
    s16 x1, y1;
    u8 u1, v1;
    u16 tpage;
    u32 rgb2;
    s16 x2, y2;
    u8 u2, v2;
    u16 pad2;
    u32 rgb3;
    s16 x3, y3;
    u8 u3, v3;
    u16 pad3;
} SubGT4;
#define XY(p, f) (*(s32 *)&(p)->f)
#define UV(p, f) (*(u16 *)&(p)->f)
#define SUB_ldrgb(p, o) __asm__ volatile("lw $12, " #o "( %0 );" "nop;" "mtc2 $12, $6" : : "r"(p) : "$12")
extern s32 D_8011C0E0;
/* Subdivides an already projected trolley quad into four packets, interpolating positions, UVs, colors, and
 * optional depth cueing. */
SubGT4 *f_SubdivideProjectedTrolleyQuad(u8 *src, SubGT4 *p, s32 *z, s32 cue)
{
    SubUV uv[9];
    s32 xy[4];
    u32 rgb[4];
    SubXY mid[5];
    u32 rgbm[5];
    u32 *ot;
    s32 a, b, e;
    u32 *o;

    xy[0] = XY(p, x0);
    xy[1] = XY(p, x1);
    xy[2] = XY(p, x2);
    xy[3] = XY(p, x3);
    *(u16 *)&uv[0] = UV(p, u0);
    *(u16 *)&uv[1] = UV(p, u1);
    *(u16 *)&uv[2] = UV(p, u2);
    *(u16 *)&uv[3] = UV(p, u3);
    ot = g_RenderOrderingTables_u32Ptr;
    /* the depth cue first, in the four corners */
    if (cue != 0) {
        e = 0xDAC - z[0];
        gte_lddp(e);
        SUB_ldrgb(p, 4);
        gte_dpcs();
        gte_strgb(&p->rgb0);
        e = 0xDAC - z[1];
        gte_lddp(e);
        SUB_ldrgb(p, 16);
        gte_dpcs();
        gte_strgb(&p->rgb1);
        e = 0xDAC - z[2];
        gte_lddp(e);
        SUB_ldrgb(p, 28);
        gte_dpcs();
        gte_strgb(&p->rgb2);
        e = 0xDAC - z[3];
        gte_lddp(e);
        SUB_ldrgb(p, 40);
        gte_dpcs();
        gte_strgb(&p->rgb3);
    }
    rgb[0] = p->rgb0;
    /* the middle of each side and of the quad: place, texture and colour */
    rgb[1] = p->rgb1;
    rgb[2] = p->rgb2;
    rgb[3] = p->rgb3;
    mid[0].x = (p->x0 + p->x1) >> 1;
    mid[1].x = (p->x2 + p->x3) >> 1;
    mid[2].x = (p->x0 + p->x2) >> 1;
    mid[3].x = (p->x1 + p->x3) >> 1;
    mid[4].x = (mid[0].x + mid[1].x) >> 1;
    mid[0].y = (p->y0 + p->y1) >> 1;
    mid[1].y = (p->y2 + p->y3) >> 1;
    mid[2].y = (p->y0 + p->y2) >> 1;
    mid[3].y = (p->y1 + p->y3) >> 1;
    mid[4].y = (mid[0].y + mid[1].y) >> 1;
    uv[4].u = (p->u0 + p->u1) >> 1;
    uv[5].u = (p->u2 + p->u3) >> 1;
    uv[6].u = (p->u0 + p->u2) >> 1;
    uv[7].u = (p->u1 + p->u3) >> 1;
    uv[8].u = (uv[4].u + uv[5].u) >> 1;
    uv[4].v = (p->v0 + p->v1) >> 1;
    uv[5].v = (p->v2 + p->v3) >> 1;
    uv[6].v = (p->v0 + p->v2) >> 1;
    uv[7].v = (p->v1 + p->v3) >> 1;
    uv[8].v = (uv[4].v + uv[5].v) >> 1;
    rgbm[0] = ((p->rgb0 & 0xFEFEFE) + (p->rgb1 & 0xFEFEFE)) >> 1;
    rgbm[1] = ((p->rgb2 & 0xFEFEFE) + (p->rgb3 & 0xFEFEFE)) >> 1;
    rgbm[2] = ((p->rgb0 & 0xFEFEFE) + (p->rgb2 & 0xFEFEFE)) >> 1;
    rgbm[3] = ((p->rgb1 & 0xFEFEFE) + (p->rgb3 & 0xFEFEFE)) >> 1;
    rgbm[4] = ((rgbm[0] & 0xFEFEFE) + (rgbm[1] & 0xFEFEFE)) >> 1;
    D_8011C0E0++;
    a = z[1];
    /* the furthest corner */
    if (a < z[0]) {
        a = z[0];
    }
    b = z[3];
    if (b < z[2]) {
        b = z[2];
    }
    if (b < a) {
        b = a;
    }
    b >>= 2;
    e = (b - 0xE9) >> 10;
    b = (b >> e) + (e << 9);
    if ((u32)(b - 4) >= 0x7FC) {
        b = -1;
    }
    if ((u32)(b - 6) < 0x7CA) {
#define EMIT(c, m1, m2, r1, r2)                                                                                        \
    XY(p, x0) = xy[c];                                                                                                 \
    XY(p, x1) = *(s32 *)&mid[m1];                                                                                      \
    XY(p, x2) = *(s32 *)&mid[m2];                                                                                      \
    XY(p, x3) = *(s32 *)&mid[4];                                                                                       \
    UV(p, u0) = *(u16 *)&uv[c];                                                                                        \
    UV(p, u1) = *(u16 *)&uv[4 + m1];                                                                                   \
    UV(p, u2) = *(u16 *)&uv[4 + m2];                                                                                   \
    UV(p, u3) = *(u16 *)&uv[8];                                                                                        \
    p->rgb0 = rgb[c];                                                                                                  \
    p->rgb1 = rgbm[m1];                                                                                                \
    p->rgb2 = rgbm[m2];                                                                                                \
    p->rgb3 = rgbm[4];                                                                                                 \
    p->clut = *(u16 *)(src + 0xA);                                                                                     \
    p->tpage = *(u16 *)(src + 0xE);                                                                                    \
    *((u8 *)p + 7) = 0x3C;                                                                                             \
    do {                                                                                                               \
        o = ot + b;                                                                                                    \
        p->tag = *o | 0x0C000000;                                                                                      \
        *o = (u32)p;                                                                                                   \
        p++;                                                                                                           \
    } while (0);
        EMIT(0, 0, 2, 0, 0)
        EMIT(1, 0, 3, 0, 0)
        EMIT(3, 1, 3, 0, 0)
        EMIT(2, 1, 2, 0, 0)
    }
    return p;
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
/* Projects and emits a stream of trolley mesh triangles with clipping, backface handling, and ordering-table
 * insertion. */
u32 *f_DrawTrolleyMeshTriangles(u32 *f, u32 *ot, s32 n)
{
    s32 *otz = (s32 *)0x1F800004;
    T2PolyGT3 *p = g_UiPrimitiveCursor;
    s32 *flg = (s32 *)0x1F800000;
    u32 c;
    s32 e;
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
            p->rgb1 = c & 0xF0F0F0;
            if (!((c >> 24) & 1)) {
                T2_nclip();
                T2_stopz(flg);
                if (*flg <= 0) {
                    goto next;
                }
            }
            T2_stsxy3_gt3(p);
            if ((p->x0 < 320 || p->x1 < 320 || p->x2 < 320) && (p->y0 < 240 || p->y1 < 240 || p->y2 < 240)) {
                do {
                    T2_avsz3();
                    T2_stotz(otz);
                    e = (*otz - 0xE9) >> 10;
                } while (0);
                *otz = (*otz >> e) + (e << 9);
                if ((u32)(*otz - 4) >= 0x7FC) {
                    *otz = -1;
                }
                if (*otz >= 0) {
                    p->rgb2 = (c << 4) & 0xF0F0F0;
                    p->uv2 = *(u16 *)((u8 *)f + 0x22);
                    do {
                        o = ot + *otz;
                        p->tag = *o | 0x09000000;
                        *o = (u32)p;
                    } while (0);
                    p++;
                }
            }
        }
    next:
        f += 9;
    }
    g_UiPrimitiveCursor = p;
    return f;
}

typedef struct {
    s16 x, y, z;
    u8 u, v;
    u8 r, g, b;
    u8 pad[5];
} MqVert;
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
} MqGT4;
#define MQ_ldv3(r0)                                                                                                    \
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
#define MQ_ldv4(r0)                                                                                                    \
    __asm__ volatile("lw $12, 0x24(%0);"                                                                               \
                     "lwc2 $0, 0x28(%0);"                                                                              \
                     "srl $12, $12, 16;"                                                                               \
                     "mtc2 $12, $1"                                                                                    \
                     :                                                                                                 \
                     : "r"(r0)                                                                                         \
                     : "$12")
#define MQ_rtpt() __asm__ volatile(".word 0x4A280030")
#define MQ_rtps() __asm__ volatile(".word 0x4A180001")
#define MQ_avsz4() __asm__ volatile(".word 0x4B68002E")
#define MQ_stflg(r0) __asm__ volatile("cfc2 $12, $31;" "nop;" "sw $12, 0( %0 )" : : "r"(r0) : "$12", "memory")
#define MQ_stsxy3(r0)                                                                                                  \
    __asm__ volatile("swc2 $12, 8( %0 );" "swc2 $13, 20( %0 );" "swc2 $14, 32( %0 )" : : "r"(r0) : "memory")
#define MQ_st(reg, r0) __asm__ volatile("swc2 $" #reg ", 0( %0 )" : : "r"(r0) : "memory")
#define MQ_ldrgb(v) __asm__ volatile("mtc2 %0, $6" : : "r"(v))
#define MQ_CUE(zz, fld)                                                                                                \
    gte_lddp(zz - 0x1D4C);                                                                                             \
    MQ_ldrgb(p->fld);                                                                                                  \
    gte_dpcs();                                                                                                        \
    MQ_st(22, &p->fld);
#define FB(o) (((u8 *)f)[o])
#define FH(o) (*(s16 *)((u8 *)f + (o)))
/* Projects trolley mesh quads, applies distance cueing, and selects direct, one-level, or recursive
 * subdivision according to depth. */
u32 *f_DrawTrolleyMeshQuads(u32 *f, u32 *ot, s32 n)
{
    s32 z[4];
    MqVert v[4];
    s32 *otz = (s32 *)0x1F800004;
    MqGT4 *p = g_UiPrimitiveCursor;
    s32 *flg = (s32 *)0x1F800000;
    u32 c;
    u32 fl;
    u32 t;
    s32 a, b, e;

    while (n-- != 0) {
        MQ_ldv3(f);
        c = f[0];
        p->rgb0 = c & 0xFFF0F0F0;
        MQ_rtpt();
        c <<= 4;
        c &= 0xF0F0F0;
        p->rgb1 = c;
        c = f[1];
        MQ_stflg(flg);
        fl = c >> 24;
        if (c == 0) {
            e = 1;
        }
        MQ_stsxy3(p);
        p->rgb2 = c & 0xF0F0F0;
        MQ_ldv4(f);
        c <<= 4;
        c &= 0xF0F0F0;
        p->rgb3 = c;
        MQ_rtps();
        p->uv0 = f[2];
        MQ_stflg(flg);
        MQ_st(14, &p->x3);
        /* only if a corner is inside the screen */
        if ((p->x0 < 320 || p->x1 < 320 || p->x2 < 320 || p->x3 < 320) &&
            (p->y0 < 240 || p->y1 < 240 || p->y2 < 240 || p->y3 < 240)) {
            p->uv1 = f[3];
            MQ_st(16, &z[0]);
            MQ_st(17, &z[1]);
            MQ_st(18, &z[2]);
            MQ_st(19, &z[3]);
            t = f[4];
            p->uv2 = t;
            t >>= 16;
            p->uv3 = t;
            { s32 lo, lo2; lo = z[1]; if (z[0] < lo) lo = z[0];
            lo2 = z[3]; if (z[2] < lo2) lo2 = z[2]; if (lo2 < lo) lo = lo2; }
            a = z[1];
            /* b = the furthest corner */
            if (a < z[0]) {
                a = z[0];
            }
            b = z[3];
            if (b < z[2]) {
                b = z[2];
            }
            if (b < a) {
                b = a;
            }
            /* Nearer than 900 it is not drawn. */
            if (b >= 900) {
                /* Large ones on the floor: near ones are divided twice in 3D, middle ones once on the
                 * screen, the rest not at all. */
                if (fl & 1) {
                    if (b < 0xDAC) {
                        v[0].x = FH(0x14);
                        v[0].y = FH(0x16);
                        v[0].z = FH(0x18);
                        v[0].u = FB(8);
                        v[0].v = FB(9);
                        v[0].r = FB(0) & 0xF0;
                        v[0].g = FB(1) & 0xF0;
                        v[0].b = FB(2) & 0xF0;
                        v[1].x = FH(0x1C);
                        v[1].y = FH(0x1E);
                        v[1].z = FH(0x1A);
                        v[1].u = FB(0xC);
                        v[1].v = FB(0xD);
                        v[1].r = FB(0) << 4;
                        v[1].g = FB(1) << 4;
                        v[1].b = FB(2) << 4;
                        v[2].x = FH(0x20);
                        v[2].y = FH(0x22);
                        v[2].z = FH(0x24);
                        v[2].u = FB(0x10);
                        v[2].v = FB(0x11);
                        v[2].r = FB(4) & 0xF0;
                        v[2].g = FB(5) & 0xF0;
                        v[2].b = FB(6) & 0xF0;
                        v[3].x = FH(0x28);
                        v[3].y = FH(0x2A);
                        v[3].z = FH(0x26);
                        v[3].u = FB(0x12);
                        v[3].v = FB(0x13);
                        v[3].r = FB(4) << 4;
                        v[3].g = FB(5) << 4;
                        v[3].b = FB(6) << 4;
                        p = (MqGT4 *)f_DrawSubdividedTrolleyTexturedQuad(f, p, 2, &v[0], &v[1], &v[2], &v[3]);
                    } else if (b < 0x157C) {
                        p = (MqGT4 *)f_SubdivideProjectedTrolleyQuad(f, p, &z[0], 0);
                    } else {
                        MQ_avsz4();
                        MQ_st(7, otz);
                        e = *otz >> 10;
                        *otz = (*otz >> e) + (e << 9);
                        if ((u32)(*otz - 4) >= 0x7FC) {
                            *otz = -1;
                        }
                        /* in the distance, the depth cue */
                        if (*otz < 0x800) {
                            if (*otz >= 0x601) {
                                MQ_CUE(z[0], rgb0)
                                MQ_CUE(z[1], rgb1)
                                MQ_CUE(z[2], rgb2)
                                MQ_CUE(z[3], rgb3)
                            }
                            do { u32 *o2 = ot + *otz; p->tag = *o2 | 0x0C000000; *o2 = (u32)p; } while (0);
 p++;
                        }
                    }
                } else if (b < 0xDAC) {
                    /* The others: divided once when near. */
                    p = (MqGT4 *)f_SubdivideProjectedTrolleyQuad(f, p, &z[0], 1);
                } else {
                    MQ_avsz4();
                    MQ_st(7, otz);
                    e = *otz >> 10;
                    *otz = (*otz >> e) + (e << 9);
                    if ((u32)(*otz - 4) >= 0x7FC) {
                        *otz = -1;
                    }
                    if (*otz < 0x800) {
 /* a little behind the floor */
 if (*otz >= 5) {
                        *otz += 0x5A;
                        if (*otz >= 0x800) {
                            *otz = 0x7FF;
                        }
                        if (*otz >= 0x601) {
                            MQ_CUE(z[0], rgb0)
                            MQ_CUE(z[1], rgb1)
                            MQ_CUE(z[2], rgb2)
                            MQ_CUE(z[3], rgb3)
                        }
                        do { u32 *o2 = ot + *otz; p->tag = *o2 | 0x0C000000; *o2 = (u32)p; } while (0);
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
#define gte_ldfcdir(r0, r1, r2) __asm__ volatile("ctc2	%0, $21;" "ctc2	%1, $22;" "ctc2	%2, $23" : : "r"(r0), "r"(r1), "r"(r2))
extern u8 g_ViewMatrix[];
extern void *g_RenderOrderingTables;
typedef struct {
    u8 pad0[6];
    u8 count;
    u8 pad7[5];
    u32 *tbl;
    u16 list[1];
} TrkPartList;
/* Sets the trolley camera transform and draws triangle and quad streams for every mesh-cell index gathered by
 * the visibility pass. */
void f_DrawVisibleTrolleyMeshCells(TrkPartList *a)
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
    D_8011C0E4 = 0;
    D_8011C0E0 = 0;
    gte_ldfcdir(0, 0, 0);
    p = a->list;
    end = &a->list[a->count];
    tbl = a->tbl;
    ot = g_RenderOrderingTables;
    gte_SetRotMatrix(g_ViewMatrix);
    gte_SetTransMatrix(g_ViewMatrix);
    for (; p < end; p++) {
        e = &tbl[*p];
        v = *e;
        r = f_DrawTrolleyMeshTriangles(e + 1, ot, v & 0xFF);
        v >>= 16;
        f_DrawTrolleyMeshQuads(r, ot, v & 0xFF);
    }
}

typedef struct {
    u32 tag;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    u32 c1;
    s16 x1, y1;
    u32 c2;
    s16 x2, y2;
    u32 c3;
    s16 x3, y3;
} TrG4;
typedef struct {
    u32 c[16];
} TrCols;
extern TrG4 *g_UiPrimitiveCursor_TrG4Ptr;
extern TrCols D_80108FDC;
extern u8 D_800D3E68[];
#define H(k, o) (*(s16 *)((u8 *)&p[k] + (o)))
#define W_0e12(k, o) (*(u32 *)((u8 *)&p[k] + (o)))
/* Builds a shaded screen-space ribbon from the trolley trail point history and appends it to the ordering
 * table. */
void f_DrawTrolleyScreenTrail(s32 arg0, s16 *pts, s32 arg2)
{
    TrCols col;
    u32 k;
    u32 m;
    TrG4 *p;
    TrG4 *q;
    TrG4 *q0;
    TrG4 *r;
    s32 flags;
    s32 pw, ph;
    s32 x0, y0, x1, y1;
    s32 w, h;
    s32 i;
    s32 ang;
    s32 w4, h4, pw4, ph4;
    u32 lim;
    u32 *ot;
    u32 *ot2;
    u32 *ot1;
    u32 *c;

    p = g_UiPrimitiveCursor_TrG4Ptr;
    flags = 0;
    col = D_80108FDC;
    if (D_1F800135 == 0) {
        lim = (u32)D_800D3E68;
    } else {
        lim = (u32)&g_ButtonsPressedThisFrame;
    }
    lim &= 0xFFFFFF;
    /* only if there is room for all of it */
    if ((u32)g_UiPrimitiveCursor_TrG4Ptr < lim - 0x1218) {
        ph = 0;
        pw = 0;
        x0 = pts[0];
        y0 = pts[1];
        q0 = p + 1;
        *(s16 *)((u8 *)q0 + 0x18) = x0;
        H(0, 0x18) = x0;
        *(s16 *)((u8 *)q0 + 0x1A) = y0;
        H(0, 0x1A) = y0;
        c = col.c;
        if (x0 == 0 && y0 == 0) {
            flags = 1;
        }
        /* The 11 points, newest first; col = its colours, darker with the age. */
        for (i = 1, k = 0x08000000; i < 11; i++) {
            flags <<= 1;
            x1 = pts[i * 2];
            y1 = pts[i * 2 + 1];
            flags &= 3;
            /* No point, or the same one twice: no piece. */
            if (x1 == 0 && y1 == 0) {
                flags |= 1;
            }
            /* (w, h) = half its width, across the direction of the piece */
            if (x1 == x0 && y1 == y0) {
                flags |= 1;
            }
            ang = ratan2(y1 - y0, x1 - x0) + 0x400;
            w = (rcos(ang) * 2 + 0x800) >> 12;
            h = (rsin(ang) * 2 + 0x800) >> 12;
            pw4 = pw * 4;
            w4 = w * 4;
            ph4 = ph * 4;
            h4 = h * 4;
            /* Four quads: two bright ones in the middle and two darker ones outside. */
            if (flags == 0) {
                q = p + 1;
                *(u32 *)((u8 *)q + 0xC) = 0;
                *(u32 *)((u8 *)q + 4) = 0;
                W_0e12(0, 0xC) = 0;
                W_0e12(0, 4) = 0;
                W_0e12(0, 0x14) = W_0e12(1, 0x14) = c[i - 1];
                W_0e12(0, 0x1C) = W_0e12(1, 0x1C) = c[i];
                W_0e12(3, 0xC) = 0;
                W_0e12(3, 4) = 0;
                W_0e12(2, 0xC) = 0;
                W_0e12(2, 4) = 0;
                W_0e12(2, 0x14) = W_0e12(3, 0x14) = (c[i - 1] >> 1) & (m = 0xFF7F7F7F);
                __asm__("" : "+r"(m));
                W_0e12(2, 0x1C) = W_0e12(3, 0x1C) = (c[i] >> 1) & m;
                /* the first one has no previous width to join */
                if (i == 1) {
                    H(0, 0x8) = x0 - w;
                    H(0, 0xA) = y0 - h;
                    H(1, 0x8) = x0 + w;
                    H(1, 0xA) = y0 + h;
                    H(2, 0x8) = x0 - w4;
                    H(2, 0xA) = y0 - h4;
                    H(3, 0x8) = x0 + w4;
                    H(3, 0xA) = y0 + h4;
                } else {
                    H(0, 0x8) = x0 - pw;
                    H(0, 0xA) = y0 - ph;
                    H(1, 0x8) = x0 + pw;
                    H(1, 0xA) = y0 + ph;
                    H(2, 0x8) = x0 - pw4;
                    H(2, 0xA) = y0 - ph4;
                    H(3, 0x8) = x0 + pw4;
                    H(3, 0xA) = y0 + ph4;
                }
                do {
                H(0, 0x10) = x1 - w;
                H(0, 0x12) = y1 - h;
                H(1, 0x10) = x1 + w;
                H(1, 0x12) = y1 + h;
                H(2, 0x10) = x1 - w4;
                H(2, 0x12) = y1 - h4;
                H(3, 0x10) = x1 + w4;
                H(3, 0x12) = y1 + h4;
                H(1, 0x18) = x0;
                H(0, 0x18) = x0;
                H(1, 0x1A) = y0;
                H(0, 0x1A) = y0;
                H(1, 0x20) = x1;
                H(0, 0x20) = x1;
                H(1, 0x22) = y1;
                H(0, 0x22) = y1;
                H(3, 0x18) = x0;
                H(2, 0x18) = x0;
                H(3, 0x1A) = y0;
                H(2, 0x1A) = y0;
                H(3, 0x20) = x1;
                H(2, 0x20) = x1;
                H(3, 0x22) = y1;
                H(2, 0x22) = y1;
                ((u8 *)&p[0])[7] = 0x3A;
                ((u8 *)&p[1])[7] = 0x3A;
                ((u8 *)&p[2])[7] = 0x3A;
                ((u8 *)&p[3])[7] = 0x3A;
                } while (0);
                ot1 = g_RenderOrderingTables_u32Ptr;
                *(u32 *)p = ot1[4] | k;
                ot1[4] = (u32)p;
                do {
                ot2 = g_RenderOrderingTables_u32Ptr;
                W_0e12(1, 0) = ot2[4] | k;
                ot2[4] = (u32)&p[1];
                } while (0);
                r = p + 2;
                W_0e12(2, 0) = ot2[4] | k;
                ot2[4] = (u32)r;
                W_0e12(3, 0) = ot2[4] | k;
                ot2[4] = (u32)&p[3];
                __asm__("" : : "r"(k), "r"(k));
                p += 4;
            }
            pw = w;
            x0 = x1;
            y0 = y1;
            ph = h;
        }
        SetDrawMode(p, 0, 1, 0x35, 0);
        ot = g_RenderOrderingTables_u32Ptr;
        *(u32 *)p = ot[4] | 0x02000000;
        ot[4] = (u32)p;
        p = (TrG4 *)((u8 *)p + 0xC);
        g_UiPrimitiveCursor_TrG4Ptr = p;
    }
}

/* Projects a moving trolley-relative world point into a 16-sample screen history used by the trail renderer,
 * then retires after the history countdown. */
void f_UpdateTrolleyTrailActor(u8 *a)
{
    s32 *z = &D_1F800080;
    s32 *flg = z;
    u8 *b = a + 0x2C;
    s32 i;
    s32 t, e;
    u8 *d;
    u8 *q;

    switch (a[4]) {
    case 0:
        a[4] = 1;
        a[5] = 0x10;
    case 1:
        i = 15;
    loop:
        do {
            d = b + i * 4;
            i--;
            q = b + i * 4;
            *(u16 *)(d + 0x10) = *(u16 *)(q + 0x10);
            *(u16 *)(d + 0x12) = *(u16 *)(q + 0x12);
        } while (0);
        if (i > 0) {
            goto loop;
        }
        f_SetEffectProjectionTransform(6);
        gte_ldv0(a + 0x2C);
        gte_rtps();
        gte_stflg(flg);
        if (*flg < 0) {
            goto zero;
        }
        {
            gte_stsz(z);
            t = *z >> 2;
            e = t >> 10;
            do {
                *z = (t >> e) + (e << 9);
            } while (0);
            if ((u32)(*z - 4) >= 0x7FC) {
                *z = -1;
            }
            if (*z <= 0) {
            zero:
                *(s32 *)(b + 0x10) = 0;
            } else {
                gte_stsxy(b + 0x10);
            }
        }
        *(u16 *)(a + 0x2C) += *(u16 *)(b + 8);
        *(u16 *)(a + 0x2E) += *(u16 *)(b + 0xA);
        *(u16 *)(a + 0x30) += *(u16 *)(b + 0xC);
        *(u16 *)(b + 0xA) += 2;
        if (a[5] == 0x10) {
            for (i = 1; i < 0x10; i++) {
                *(s32 *)(b + i * 4 + 0x10) = *(s32 *)(b + 0x10);
            }
        }
        if (--a[5] != 0) {
            a[1] = 1;
        } else {
            a[4] = 2;
        }
        break;
    case 2:
    case 3:
        f_DestroyActor(a);
        break;
    }
}

typedef struct { u16 a, b; } U16Pair_1158;
extern U16Pair_1158 D_8011BC28;
extern u8 D_8011BC2C[];
/* Tracks a trolley-relative offset while selected trolley status bits are active; exact spark/trail visual
 * identity needs runtime confirmation. */
void f_UpdateTrolleyAttachedEffectActor(Actor *actor) {
    u8 *o = actor->linked;
    u8 *t = o + 0x60;
    s32 k;
    u8 *p;

    switch (actor->state) {
    case 0:
        actor->state = 1;
        {
            u16 x = D_8011BC28.a;
            u16 y = D_8011BC28.b;
            actor->sequence = NULL;
            actor->speed = x;
            U16_AT(actor, 0x46) = y;
        }
    case 1:
        if (o[4] >= 2) {
            actor->state = 2;
            break;
        }
        p = actor->sequence;
        AS_PTR(actor->zFrac) = p;
        if (p == NULL) {
            actor->sequence = D_8011BC2C;
            AS_PTR(actor->zFrac) = D_8011BC2C;
        }
        if (t[0x12] & S32_AT(actor, 0x50)) {
            k = S32_AT(actor, 0x54);
            actor->xFrac = *(s16 *)(o + 0x2E);
            actor->x = *(s16 *)(o + 0x32);
            actor->yFrac = *(s16 *)(o + 0x36);
            actor->xFrac += (*(s16 *)(o + 0x9C) * k) >> 12;
            actor->x += (*(s16 *)(o + 0xA2) * k) >> 12;
            actor->yFrac += (*(s16 *)(o + 0xA8) * k) >> 12;
            actor->xFrac += -(*(s16 *)(o + 0x98) * 110) >> 12;
            actor->x += -(*(s16 *)(o + 0x9E) * 110) >> 12;
            actor->yFrac += -(*(s16 *)(o + 0xA4) * 110) >> 12;
            actor->xFrac += (*(s16 *)(o + 0x9A) * 3) >> 6;
            actor->x += (*(s16 *)(o + 0xA0) * 3) >> 6;
            actor->yFrac += (*(s16 *)(o + 0xA6) * 3) >> 6;
            actor->active = 1;
        }
        break;
    case 2:
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

/* Draw callback that passes the actor's screen-point history to the trolley ribbon renderer. */
void f_DrawTrolleyTrailActor(s32 arg0) {
    f_DrawTrolleyScreenTrail(4, arg0 + 0x3C, 0x10);
}

typedef struct {
    s16 x, y;
} Pair16;
extern Pair16 D_8011BB64;
extern u8 D_8011BB68[];
/* Initializes and keeps active a compact trolley course-overlay actor backed by data at 0x8011BB68; exact
 * visual identity needs runtime confirmation. */
void f_UpdateTrolleyCourseOverlayActor(Actor *actor) {
    u8 *p;
    s16 x, y;

    switch (actor->state) {
    case 0:
        actor->state = 1;
        x = D_8011BB64.x;
        y = D_8011BB64.y;
        actor->sequence = NULL;
        actor->y = 0;
        actor->speed = x;
        S16_AT(actor, 0x46) = y;
    case 1:
        p = actor->sequence;
        AS_PTR(actor->zFrac) = p;
        if (p == NULL) {
            actor->sequence = D_8011BB68;
            AS_PTR(actor->zFrac) = D_8011BB68;
        }
        actor->active = 1;
        break;
    case 2:
    case 3:
        f_DestroyActor(actor);
        break;
    }
}

typedef struct { u8 pad[0x104]; u8 *s[6]; } TrolleyMenuText;
extern TrolleyMenuText D_800A2854;
typedef struct { s16 x, y, w, h; } TrolleyMenuRect;
/* Draws and operates the Continue, Restart, and Quit trolley menu. Returns zero while open or a one-based
 * selected result. */
s32 f_UpdateTrolleyFinishMenu(void) {
    u8 *strs[4];
    s32 ys[4];
    s32 xs[4];
    TrolleyMenuRect r;
    s32 i;
    s32 m;
    u8 sel;

    if (g_ButtonsPressedThisFrame & PAD_CROSS) {
        return *(u8 *)g_SceneState + 1;
    }
    if (g_ButtonsPressedThisFrame & PAD_TRIANGLE) {
        return 1;
    }
    if (g_ButtonsPressedThisFrame & PAD_DOWN) {
        if (*(u8 *)g_SceneState < 2) {
            *(u8 *)g_SceneState = *(u8 *)g_SceneState + 1;
            f_PlaySoundEffect(0x15, 0, 0);
        }
    } else if (g_ButtonsPressedThisFrame & PAD_UP) {
        if (*(u8 *)g_SceneState != 0) {
            *(u8 *)g_SceneState = *(u8 *)g_SceneState - 1;
            f_PlaySoundEffect(0x15, 0, 0);
        }
    }
    ys[0] = 0x50;
    ys[1] = 0x64;
    ys[2] = 0x78;
    strs[0] = D_800A2854.s[3];
    strs[1] = D_800A2854.s[4];
    strs[2] = D_800A2854.s[5];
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

        sel = *(u8 *)g_SceneState;
        f_DrawTallMenuText(x, (s16)ys[i], (sel == i) * 2, strs[i], 0);
    }
    f_DrawMenuSelectionCursor(m - 0x10, ys[*(u8 *)g_SceneState] + 4, 0);
    r.x = m - 0x20;
    r.w = (0xA0 - m) * 2 + 0x30;
    r.h = 0x40;
    r.y = ys[0] - 4;
    f_DrawUiFrame(&r, 0, 1, 1);
    return 0;
}

/* Draws and operates the two-choice Try Again trolley prompt. Returns zero while open or a one-based selected
 * result. */
s32 f_UpdateTrolleyRetryMenu(void) {
    u8 *strs[4];
    s32 ys[4];
    s32 xs[4];
    TrolleyMenuRect r;
    s32 i;
    s32 k;
    u8 sel;

    if (g_ButtonsPressedThisFrame & PAD_CROSS) {
        return *(u8 *)g_SceneState + 1;
    }
    if (g_ButtonsPressedThisFrame & PAD_DOWN) {
        if (*(u8 *)g_SceneState == 0) {
            *(u8 *)g_SceneState = *(u8 *)g_SceneState + 1;
            f_PlaySoundEffect(0x15, 0, 0);
        }
    } else if (g_ButtonsPressedThisFrame & PAD_UP) {
        if (*(u8 *)g_SceneState != 0) {
            *(u8 *)g_SceneState = *(u8 *)g_SceneState - 1;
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
        sel = *(u8 *)g_SceneState;
        f_DrawTallMenuText((s16)xs[i], (s16)ys[i], (sel == i) * 2, strs[i], 0);
    } while (0);
    i++;
    if (i < 2) {
        goto loop;
    }
    f_DrawMenuSelectionCursor(k, ys[*(u8 *)g_SceneState] + 4, 0);
    r.h = 0x40;
    f_DrawUiFrame(&r, 0, 1, 1);
    return 0;
}

extern u8 g_SceneState_u8Array[];
extern u8 *g_CurrentCooperativeWorker_s8Array;
extern u8 D_1F800136;
/* Cooperative-worker handler for the finish menu; applies continue/restart/quit state changes and routes
 * quitting to destination 0x0104. */
void f_RunTrolleyFinishMenuWorker(void) {
    u8 *a = g_CurrentCooperativeWorker_s8Array;
    s32 r;
    s32 two;

    switch (*(u16 *)(a + 0x50)) {
    case 0:
        (*(u16 *)(a + 0x50))++;
        D_1F800136 = 1;
        g_SceneState_u8Array[0] = 0;
        break;
    case 1:
        r = ((s32 (*)())f_UpdateTrolleyFinishMenu)(a);
        if (r == 0) {
            break;
        }
        two = 2;
        if (r == two) {
            g_ScriptedInteractionMode = r;
            g_SceneState_u8Array[7] = r;
            g_SceneState_u8Array[5] = 3;
            g_SceneState_u8Array[0x31] = 0;
        } else if (r == 3) {
            u8 *g = g_SceneState_u8Array;
            u16 t;
            do {
                g[7] = two;
            } while (0);
            g[5] = 0;
            g[0x31] = r;
            __asm__ volatile("");
            a = g_CurrentCooperativeWorker_s8Array;
            *(s16 *)(g + 0x32) = 0x104;
            D_800BF9FB = r;
            t = *(u16 *)(a + 0x50);
            g_ScriptedInteractionMode = two;
            *(u16 *)(a + 0x50) = t + (r - two);
        }
        g_CurrentCooperativeWorker_s8Array[0x6B] = 0;
        D_1F800136 = 0;
        *(u16 *)(g_CurrentCooperativeWorker_s8Array + 0x50) = 0;
        break;
    }
}
