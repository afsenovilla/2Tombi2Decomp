/* BIN/OPN.BIN: the opening event of a new game, loaded on top of the first area. */
#include "common.h"
#include "game.h"
#include "actor.h"
#include "m2c.h"

typedef struct { u16 lo; s16 hi; } OpnFix;
typedef struct { OpnFix at[3]; } OpnCam;
extern OpnCam g_Camera;

void f_BlendOpeningCameraToTomba(u8 *a, u8 *b)
{
    if (++S16_AT(a, 0x42) >= 0x17) {
        S16_AT(a, 0x42) = 0x16;
    }
    g_CameraState.focusX = S16_AT(b, 0x60) + (0x8DA - S16_AT(b, 0x60)) * S16_AT(a, 0x42) / 22;
    g_CameraState.focusY = S16_AT(b, 0x62) + (-0x320 - S16_AT(b, 0x62)) * S16_AT(a, 0x42) / 22;
    g_CameraState.focusZ = S16_AT(b, 0x64) + (0x128C - S16_AT(b, 0x64)) * S16_AT(a, 0x42) / 22;
    g_Camera.at[0].hi = S16_AT(b, 0x66) + (0xBEC - S16_AT(b, 0x66)) * S16_AT(a, 0x42) / 22;
    g_Camera.at[1].hi = S16_AT(b, 0x68) + (-0x3E8 - S16_AT(b, 0x68)) * S16_AT(a, 0x42) / 22;
    g_Camera.at[2].hi = S16_AT(b, 0x6A) + (0xC73 - S16_AT(b, 0x6A)) * S16_AT(a, 0x42) / 22;
}

typedef struct { u8 pad0[0x3A]; s16 fx; u8 pad3C[2]; s16 fy; u8 pad40[2]; s16 fz; } OpnCamState;
extern OpnCamState g_CameraState_u8Array;
extern u8 D_80100690[];
extern u8 D_800BF9ED;
extern u8 g_CameraState_mode;
/* Tomba's part of the opening, sub-step by sub-step (a[6]): he is thrown through the air to a fixed place,
 * bounces twice, lands and looks round. D_800BF9ED counts the cues that the actors and the camera of the scene
 * wait for. */
void f_UpdateOpeningTombaJump(u8 *a, s32 arg1)
{
    u8 *buf = D_80100690;
    s32 hit;

    switch (a[6]) {
    case 0: /* 37 frames of flight to +0x7A, with an upward start; remember where the camera is */
        S16_AT(a, 0x42) = 0;
        S16_AT(a, 0x4A) = -0x3800;
        S16_AT(a, 0x48) = 0x20;
        S16_AT(a, 0x40) = 0x25;
        a[6]++;
        S16_AT(a, 0x4E) = (S16_AT(a, 0x7A) - S16_AT(a, 0x2E)) / 37;
        S16_AT(a, 0x50) = (S16_AT(a, 0x7C) - S16_AT(a, 0x32)) / 37;
        S16_AT(a, 0x52) = (S16_AT(a, 0x7E) - S16_AT(a, 0x36)) / 37;
        S16_AT(buf, 0x60) = g_CameraState_u8Array.fx;
        S16_AT(buf, 0x62) = g_CameraState_u8Array.fy;
        S16_AT(buf, 0x64) = g_CameraState_u8Array.fz;
        S16_AT(buf, 0x66) = g_Camera.at[0].hi;
        S16_AT(buf, 0x68) = g_Camera.at[1].hi;
        S16_AT(buf, 0x6A) = g_Camera.at[2].hi;
        f_PlaySoundEffect(7, 0, 0);
        break;
    case 1: /* in the air: turning slowly, then over himself on the way down */
        if (S16_AT(a, 0x40) >= 0xF) {
            S16_AT(a, 0x58) += S16_AT(a, 0x48);
        }
        if (S16_AT(a, 0x40) != 0) {
            S16_AT(a, 0x40)--;
            S16_AT(a, 0x2E) += S16_AT(a, 0x4E);
            S16_AT(a, 0x36) += S16_AT(a, 0x52);
            S16_AT(a, 0x32) += S16_AT(a, 0x50);
            if (S16_AT(a, 0x40) == 0) {
                f_SetTombaAnimationIfChanged(a, 0x14, 4);
            }
        }
        if (S16_AT(a, 0x4A) > 0) {
            f_SetTombaAnimationIfChanged(a, 0x26, 2);
            S16_AT(a, 0x48) += 0x20;
            if (S16_AT(a, 0x48) > 0x200) {
                S16_AT(a, 0x48) = 0x200;
            }
            S16_AT(a, 0x58) += S16_AT(a, 0x48);
            if (S16_AT(a, 0x58) >= 0x1FC0) {
                S16_AT(a, 0x58) = 0x2000;
                f_SetTombaAnimationIfChanged(a, 0x1E, 4);
            }
        }
        S16_AT(a, 0x4A) += 0x220;
        if (S16_AT(a, 0x4A) > 0x2000) {
            S16_AT(a, 0x4A) = 0x2000;
        }
        S32_AT(a, 0x30) += S16_AT(a, 0x4A) << 8;
        if (S16_AT(a, 0x40) < 0x16) {
            f_BlendOpeningCameraToTomba(a, buf);
        }
        /* Within 100 units of the place he counts as arrived. */
        hit = 0;
        if ((u16)(U16_AT(a, 0x2E) - U16_AT(a, 0x7A) + 0x64) < 0xC9 && (u16)(U16_AT(a, 0x32) - U16_AT(a, 0x7C) + 0x64) < 0xC9) {
            f_SetTombaAnimationIfChanged(a, 0x1E, 4);
            f_SpawnFlaggedTransientEffectAtFixedPosition(7, a + 0x2C, -0x14);
            hit = 1;
            S16_AT(a, 0x2E) = S16_AT(a, 0x7A);
            S16_AT(a, 0x36) = S16_AT(a, 0x7E);
            S16_AT(a, 0x32) = S16_AT(a, 0x7C) - 0x50;
        }
        /* Cue 0x14, and cut to a camera down there. */
        if (hit != 0) {
            D_800BF9ED = 0x14;
            S16_AT(a, 0x58) = 0;
            S16_AT(a, 0x40) = 4;
            a[6]++;
            g_CameraState_u8Array.fx = 0x8DA;
            g_CameraState_u8Array.fy = -0x320;
            g_CameraState_u8Array.fz = 0x128C;
            g_Camera.at[0].hi = 0xBEC;
            g_Camera.at[1].hi = -0x3E8;
            g_Camera.at[2].hi = 0xC73;
        }
        break;
    case 3: /* thrown up again */
        f_SpawnLinkedActorShadow(a);
        g_CameraState_mode = 7;
        D_800BF9ED = 0x1E;
        S16_AT(a, 0x4A) = -0x3000;
        a[6]++;
        f_SetTombaAnimationIfChanged(a, 0x5A, 2);
    case 4: /* first bounce, with the camera on him */
        S16_AT(a, 0x4A) += 0x180;
        if (S16_AT(a, 0x4A) > 0x3000) {
            S16_AT(a, 0x4A) = 0x3000;
        }
        S16_AT(a, 0x2E) += 0xA;
        S32_AT(a, 0x30) += S16_AT(a, 0x4A) << 8;
        if (S16_AT(a, 0x4A) > 0 && S16_AT(a, 0x32) >= -0x36F) {
            f_PlaySoundEffect(3, 0, 0);
            S16_AT(a, 0x32) = -0x370;
            S16_AT(a, 0x4A) = -0x2000;
            a[6]++;
        }
        S16_AT(a, 0x58) = (S16_AT(a, 0x58) + 0x200) & 0xFFF;
        f_SetCameraFocusPosition(a + 0x2C);
        break;
    case 5: /* second flight */
        a[6]++;
    case 6:
        S16_AT(a, 0x58) = (S16_AT(a, 0x58) + 0x100) & 0xFFF;
        S16_AT(a, 0x4A) += 0x180;
        if (S16_AT(a, 0x4A) > 0x3000) {
            S16_AT(a, 0x4A) = 0x3000;
        }
        S16_AT(a, 0x2E) += 0xA;
        S32_AT(a, 0x30) += S16_AT(a, 0x4A) << 8;
        if (S16_AT(a, 0x4A) > 0) {
            f_UpdateTombaMovementOrientation(a);
            f_ResolveTombaGroundTerrainContact(a);
            if (a[0x29] != 0) {
                f_PlaySoundEffect(3, 0, 0);
                S16_AT(a, 0x58) = 0;
                S16_AT(a, 0x4A) = -0x1800;
                a[6]++;
                f_SetTombaAnimationIfChanged(a, 0x19, 0);
            }
        }
        f_SetCameraFocusPosition(a + 0x2C);
        break;
    case 7: /* a last small bounce */
        S16_AT(a, 0x4A) += 0x300;
        if (S16_AT(a, 0x4A) > 0x3000) {
            S16_AT(a, 0x4A) = 0x3000;
        }
        S16_AT(a, 0x2E) += 8;
        S32_AT(a, 0x30) += S16_AT(a, 0x4A) << 8;
        f_UpdateTombaMovementOrientation(a);
        f_ResolveTombaGroundTerrainContact(a);
        if (a[0x29] != 0) {
            f_PlaySoundEffect(3, 0, 0);
            S16_AT(a, 0x58) = 0;
            a[6]++;
            f_SetTombaAnimationIfChanged(a, 0x17, 2);
            g_CameraState_mode = 8;
        }
        f_SetCameraFocusPosition(a + 0x2C);
        break;
    case 8: /* standing: wait for the caller's signal while the camera slides sideways */
        if (arg1 == 1) {
            f_SetTombaAnimationIfChanged(a, 0xC8, 2);
            S16_AT(a, 0x40) = 0x14;
            a[6]++;
        }
        g_Camera.at[0].hi += 8;
        if (g_Camera.at[0].hi > 0xD48) {
            g_Camera.at[0].hi = 0xD48;
        }
        break;
    case 9: /* cut to another camera */
        if (--S16_AT(a, 0x40) == 0) {
            a[6]++;
            g_CameraState_u8Array.fx = 0xAA0;
            g_CameraState_u8Array.fy = -0x384;
            g_CameraState_u8Array.fz = 0xF80;
        }
        g_Camera.at[0].hi += 8;
        if (g_Camera.at[0].hi > 0xD48) {
            g_Camera.at[0].hi = 0xD48;
        }
        break;
    case 10: /* end of the slide: cue 0x28 */
        g_Camera.at[0].hi += 8;
        if (g_Camera.at[0].hi > 0xD48) {
            g_Camera.at[0].hi = 0xD48;
            f_SetTombaAnimationIfChanged(a, 2, 0);
            D_800BF9ED = 0x28;
            S16_AT(a, 0x40) = 0xA;
            a[6]++;
        }
        break;
    case 11: /* wait for cue 0x32 */
        a[6]++;
    case 12:
        if (D_800BF9ED == 0x32) {
            f_SetCameraFocusPosition(a + 0x2C);
            S16_AT(a, 0x40) = 0x14;
            a[6]++;
        }
        break;
    case 2: /* pause */
    case 13:
        if (--S16_AT(a, 0x40) == 0) {
            a[6]++;
        }
        break;
    case 14: /* talk */
        f_ConfigureScriptActorConversation(0xA, 1, 0);
        a[6] = 0;
        a[5]++;
        break;
    }
}

/* Turns cur towards target in steps that get shorter as the angles close up. */
s32 f_StepCameraAngleToward(u8 *a, s32 target, s32 cur)
{
    s32 d, r;
    s16 e;
    d = (target - cur) & 0xFFF;
    e = d;
    if (d == 0) {
        return cur & 0xFFF;
    }
    if ((u32)e < 0x800) {
        if (d >= 0x100) {
            r = cur + 0x40;
        } else if (d >= 0x30) {
            r = cur + 0x10;
        } else if (d >= 0x20) {
            r = cur + 8;
        } else {
            r = cur + 1;
            if (d >= 0x10) {
                r = cur + 4;
            }
        }
        if (e >= 0x100) {
            *(u16 *)(a + 0x74) = 2;
        } else {
            *(u16 *)(a + 0x74) |= 1;
        }
    } else {
        r = cur - 0x40;
        if (d > 0xF00) {
            r = cur - 0x10;
            if (d > 0xFD0) {
                r = cur - 8;
                if (d > 0xFE0) {
                    r = cur - 4;
                    if (d > 0xFF0) {
                        r = cur - 1;
                    }
                }
            }
        }
        if (e <= 0xF00) {
            *(u16 *)(a + 0x74) = 2;
        } else {
            *(u16 *)(a + 0x74) |= 1;
        }
    }
    return r & 0xFFF;
}

typedef struct { s16 x, y, z, w; } OpnPoint;
extern OpnPoint D_8018D390[];
/* Turns the camera towards the next path point. Returns 1 when it is within 0x50. */
s32 f_AimCameraAtPathPoint(u8 *a, u8 *b)
{
    OpnPoint *p;
    OpnCam *c;
    s16 dx, dy, dz;
    s32 sq, d;
    p = &D_8018D390[*(s16 *)(b + 0x72)];
    c = &g_Camera;
    dz = p->z - c->at[2].hi;
    dx = p->x - c->at[0].hi;
    *(s16 *)(b + 0x66) = ratan2(dz, dx) - 0x400;
    sq = dx * dx + dz * dz;
    d = SquareRoot0(sq);
    dy = p->y - c->at[1].hi;
    *(s16 *)(b + 0x68) = ratan2(dy, d);
    *(s16 *)(b + 0x7A) = p->w;
    d = SquareRoot0(sq + dy + dy);
    *(s32 *)(a + 0x5C) = d;
    return d < 0x50;
}

/* turn the 16.16 angle at a + off towards tgt */
static inline void opn_steer(u8 *a, s32 off, s32 tgt, s32 sd, s32 su)
{
    u8 *p = a + off;
    s32 d = (tgt - U16_AT(p, 2)) & 0xFFF;
    s16 e = d;

    if (e != 0) {
        if (e > 0x800) {
            if (e > 0xFF0) {
                U16_AT(p, 2) = U16_AT(p, 2) - 1;
            } else {
                S32_AT(a, off) -= ((0x1000 - d) << 16) >> sd;
            }
        } else if (e < 0x10) {
            U16_AT(p, 2) = U16_AT(p, 2) + 1;
        } else {
            S32_AT(a, off) += e << su;
        }
    }
}
/* the same, 1 once the angle is (nearly) there */
static inline s32 opn_steer_done(u8 *a, s32 off, s32 tgt)
{
    u8 *p = a + off;
    s32 d = (tgt - U16_AT(p, 2)) & 0xFFF;
    s16 e = d;

    if (e == 0) {
        return 1;
    }
    if (e > 0x800) {
        if (e > 0xFF0) {
            U16_AT(p, 2) = U16_AT(p, 2) - 1;
            return 1;
        }
        S32_AT(a, off) -= ((0x1000 - d) << 16) >> 4;
    } else {
        if (e < 0x10) {
            U16_AT(p, 2) = U16_AT(p, 2) + 1;
            return 1;
        }
        S32_AT(a, off) += e << 12;
    }
    return 0;
}
/* The flight of the camera through the opening, step by step (a[3]). b holds where it aims: +0x66 / +0x68 the
 * wanted angles, +0x6A / +0x6C the ones it moves along, +0x72 the path point, +0x74 the speed rule of
 * f_UpdateOpeningCamera, +0x76 how far it is pulled back. */
void f_UpdateOpeningCameraPath(u8 *a, u8 *b)
{
    s32 r0;

    switch (a[3]) {
    case 0: /* wait, looking ahead */
        if (--S16_AT(a, 0x68) == 0) {
            a[3]++;
        }
        opn_steer(a, 0x48, U16_AT(b, 0x6A), 5, 11);
        opn_steer(a, 0x44, U16_AT(b, 0x6C), 7, 11);
        break;
    case 1: /* fly from point to point until one is marked as the last (+0x7A) */
        S16_AT(b, 0x74) = 1;
        S16_AT(b, 0x6A) = f_StepCameraAngleToward(b, S16_AT(b, 0x66), S16_AT(b, 0x6A));
        S16_AT(b, 0x6C) = f_StepCameraAngleToward(b, S16_AT(b, 0x68), S16_AT(b, 0x6C));
        if (f_AimCameraAtPathPoint(a, b) != 0) {
            S16_AT(b, 0x72)++;
            if (S16_AT(b, 0x7A) != 0) {
                a[3]++;
                S16_AT(b, 0x74) = 0;
                f_AimCameraAtPathPoint(a, b);
            } else {
                f_AimCameraAtPathPoint(a, b);
            }
        }
        opn_steer(a, 0x48, U16_AT(b, 0x6A), 5, 11);
        opn_steer(a, 0x44, U16_AT(b, 0x6C), 7, 11);
        break;
    case 2: /* nearly stopped: look at the next thing; cue 0x3C */
        if (S16_AT(b, 0x60) < 0x800) {
            r0 = opn_steer_done(a, 0x48, U16_AT(b, 0x66));
            r0 += opn_steer_done(a, 0x44, U16_AT(b, 0x68));
            if (r0 == 2) {
                D_800BF9ED = 0x3C;
                a[3]++;
            }
        }
        break;
    case 3: /* a small push in and out, until cue 0x46 */
        if (S16_AT(b, 0x78) < 0x1000) {
            S16_AT(b, 0x78) += 0x100;
            if (S16_AT(b, 0x78) >= 0x1000) {
                S16_AT(b, 0x78) = 0x1000;
            }
            S16_AT(b, 0x76) = (u32)(rsin(S16_AT(b, 0x78)) * 25) >> 10;
        } else {
            S16_AT(b, 0x76) = 0;
        }
        if (D_800BF9ED == 0x46) {
            a[3]++;
        }
        opn_steer(a, 0x48, U16_AT(b, 0x66), 4, 12);
        opn_steer(a, 0x44, U16_AT(b, 0x68), 4, 12);
        break;
    case 4: /* on to the next stretch */
        S16_AT(a, 0x68) = 1;
        a[3]++;
        S16_AT(b, 0x72)++;
        f_AimCameraAtPathPoint(a, b);
        break;
    case 5: /* fly it, braking hard at the end; cue 0x4B */
        S16_AT(b, 0x74) = 1;
        S16_AT(b, 0x6A) = f_StepCameraAngleToward(b, S16_AT(b, 0x66), S16_AT(b, 0x6A));
        S16_AT(b, 0x6C) = f_StepCameraAngleToward(b, S16_AT(b, 0x68), S16_AT(b, 0x6C));
        if (f_AimCameraAtPathPoint(a, b) != 0) {
            S16_AT(b, 0x72)++;
            if (S16_AT(b, 0x7A) != 0) {
                a[3]++;
                S16_AT(b, 0x74) = 5;
                S16_AT(a, 0x6A) = 0x3C;
                D_800BF9ED = 0x4B;
                f_AimCameraAtPathPoint(a, b);
            } else {
                f_AimCameraAtPathPoint(a, b);
            }
        }
        if (S16_AT(a, 0x68) == 0) {
            opn_steer(a, 0x48, U16_AT(b, 0x66), 5, 11);
            opn_steer(a, 0x44, U16_AT(b, 0x68), 7, 11);
            break;
        }
        r0 = opn_steer_done(a, 0x48, U16_AT(b, 0x6A));
        r0 += opn_steer_done(a, 0x44, U16_AT(b, 0x6C));
        if (r0 == 2) {
            S16_AT(a, 0x68) = 0;
        }
        break;
    case 6: /* a second still, then look at one thing while pulling back */
        if (S16_AT(a, 0x6A) == 0) {
            r0 = opn_steer_done(a, 0x48, U16_AT(b, 0x66));
            r0 += opn_steer_done(a, 0x44, U16_AT(b, 0x68));
            if (S16_AT(b, 0x76) >= -0x18F) {
                S16_AT(b, 0x76) -= 0x20;
            }
            if (r0 == 2) {
                S16_AT(a, 0x6A) = 0x3C;
                a[3]++;
                S16_AT(b, 0x72)++;
                f_AimCameraAtPathPoint(a, b);
            }
        } else {
            S16_AT(a, 0x6A)--;
        }
        break;
    case 7: /* and at another */
        if (S16_AT(a, 0x6A) == 0) {
            r0 = opn_steer_done(a, 0x48, U16_AT(b, 0x66));
            r0 += opn_steer_done(a, 0x44, U16_AT(b, 0x68));
            if (r0 == 2) {
                a[3]++;
                S16_AT(b, 0x74) = 1;
                S16_AT(b, 0x60) = 0x1000;
            }
        } else {
            S16_AT(a, 0x6A)--;
            if (S16_AT(b, 0x76) >= -0x18F) {
                S16_AT(b, 0x76) -= 0x20;
            }
        }
        break;
    case 8: /* last stretch */
        S16_AT(b, 0x6A) = f_StepCameraAngleToward(b, S16_AT(b, 0x66), S16_AT(b, 0x6A));
        S16_AT(b, 0x6C) = f_StepCameraAngleToward(b, S16_AT(b, 0x68), S16_AT(b, 0x6C));
        if (f_AimCameraAtPathPoint(a, b) != 0) {
            S16_AT(b, 0x72)++;
            if (S16_AT(b, 0x7A) != 0) {
                a[3]++;
            } else {
                f_AimCameraAtPathPoint(a, b);
            }
        }
        opn_steer(a, 0x48, U16_AT(b, 0x6A), 5, 11);
        opn_steer(a, 0x44, U16_AT(b, 0x6C), 7, 11);
        break;
    case 9: /* slow down; cue 0x50 gives the camera back to the game */
        S16_AT(b, 0x74) = 0;
        a[3]++;
    case 10:
        if (S16_AT(b, 0x76) < 0) {
            S16_AT(b, 0x76) += 0x20;
        }
        if (S16_AT(b, 0x60) < 0xE00) {
            D_800BF9ED = 0x50;
            a[0x64] = 0xA;
            a[0x67] = 0;
            a[1] = 0;
            a[2] = 0;
            a[3]++;
            *(volatile u8 *)(a + 3) = 0;
        }
        break;
    case 11:
        break;
    }
}

typedef struct { s32 x, y, z; } OpnV;
typedef struct { s32 v; } OpnW;
typedef struct { s16 lo; s16 hi; } OpnF;
typedef struct { s16 x, y, z; } OpnSV;
extern u8 g_Tomba[];
extern OpnSV g_ScratchVectorA;
extern s32 D_1F800080;
extern s32 D_1F800084;
extern s32 D_1F800088;
/* The free-flying camera of the opening: speed b+0x60 along the angles b+0x6A / b+0x6C, with a slight shake
 * that grows with the speed. */
void f_UpdateOpeningCamera(u8 *a) {
    u8 *b = D_80100690;
    Tomba *tomba;
    s32 t;

    switch (a[2]) {
    case 0: /* start above Tomba */
        S16_AT(b, 0x60) = 0;
        S16_AT(b, 0x62) = 0;
        S16_AT(b, 0x64) = 0;
        S16_AT(b, 0x66) = 0;
        S16_AT(b, 0x68) = 0;
        S32_AT(a, 0x48) = 0;
        S32_AT(a, 0x44) = 0;
        S16_AT(b, 0x72) = 0;
        S16_AT(b, 0x74) = 0;
        S16_AT(b, 0x76) = 0;
        S16_AT(b, 0x78) = 0;
        S16_AT(b, 0x7A) = 0;
        S32_AT(b, 0x34) = 0;
        a[3] = 0;
        a[2]++;
        {
            OpnCam *c = &g_Camera;
            tomba = g_Tomba;
            c->at[0].hi = tomba->x;
            c->at[1].hi = tomba->y - 0x118;
            c->at[2].hi = tomba->z;
        }
        S16_AT(a, 0x4A) = 0xC00;
        S16_AT(a, 0x46) = 0;
        f_AimCameraAtPathPoint(a, b);
        S16_AT(b, 0x6A) = S16_AT(b, 0x66);
        S16_AT(b, 0x6C) = S16_AT(b, 0x68);
        S16_AT(a, 0x68) = 0x1E;
        break;
    case 1: /* the path decides where to go */
        f_UpdateOpeningCameraPath(a, b);
        break;
    }
    /* The shake: up and down, and a roll while moving. */
    S16_AT(b, 0x62) += 0x103F;
    t = rsin(S16_AT(b, 0x62));
    {
    u8 *sp = (u8 *)&g_Camera;
    ((OpnV *)sp)->y += t << 5;
    if (S16_AT(b, 0x60) != 0) {
        S16_AT(b, 0x64) += 0x107F;
        S32_AT(b, 0x34) = rsin(S16_AT(b, 0x64)) << 7;
        S16_AT(sp, 0x24) = S16_AT(b, 0x36);
    } else {
        S16_AT(b, 0x64) = 0;
        S16_AT(sp, 0x24) = 0;
    }
    }
    /* The speed: 0 brake, 1 speed up, 2 settle at 0x1000, 4 keep it, 5 brake hard. */
    switch (S16_AT(b, 0x74)) {
    case 0:
        S16_AT(b, 0x60) -= 0x180;
        if (S16_AT(b, 0x60) < 0) {
            S16_AT(b, 0x60) = 0;
        }
        break;
    case 1:
        S16_AT(b, 0x60) += 0x40;
        if (S16_AT(b, 0x60) > 0x2000) {
            S16_AT(b, 0x60) = 0x2000;
        }
        break;
    case 2:
    case 3:
    case 6:
    case 7:
        if (S16_AT(b, 0x60) > 0x1000) {
            S16_AT(b, 0x60) -= 0xE0;
            if (S16_AT(b, 0x60) < 0x1000) {
                S16_AT(b, 0x60) = 0x1000;
            }
        } else {
            S16_AT(b, 0x60) += 0x100;
            if (S16_AT(b, 0x60) > 0x1000) {
                S16_AT(b, 0x60) = 0x1000;
            }
        }
        break;
    case 4:
        break;
    case 5:
        S16_AT(b, 0x60) -= 0x280;
        if (S16_AT(b, 0x60) < 0) {
            S16_AT(b, 0x60) = 0;
        }
        break;
    }
    {
    s32 s2, s1, s0;
    /* Move. */
    s2 = (rsin(S16_AT(b, 0x6C)) * S16_AT(b, 0x60)) >> 4;
    s0 = (rcos(S16_AT(b, 0x6C)) * S16_AT(b, 0x60)) >> 12;
    s1 = (rcos(S16_AT(b, 0x6A)) * s0) >> 4;
    t = rsin(S16_AT(b, 0x6A)) * s0;
    {
    u8 *sp = (u8 *)&g_Camera;
    u8 *m;
    S32_AT(sp, 4) += s2;
    S32_AT(sp, 8) += s1;
    *(s32 *)&g_Camera -= t >> 4;
    S16_AT(sp, 0x22) = S16_AT(a, 0x4A);
    S16_AT(sp, 0x20) = S16_AT(a, 0x46);
    m = sp + 0x28;
    /* Build the view matrix, pulled back by b+0x76. */
    f_SetIdentityMatrix(m);
    RotMatrixZXY(sp + 0x20, m);
    g_ScratchVectorA.x = -S16_AT(sp, 2);
    g_ScratchVectorA.y = -S16_AT(sp, 6);
    g_ScratchVectorA.z = -S16_AT(sp, 0xA);
    ApplyMatrix(m, &g_ScratchVectorA, sp + 0x3C);
    S32_AT(sp, 0x44) -= S16_AT(b, 0x76);
    S16_AT(sp, 0x18) = S16_AT(sp, 0x34);
    S16_AT(sp, 0x1A) = S16_AT(sp, 0x36);
    S16_AT(sp, 0x1C) = S16_AT(sp, 0x38);
    /* The point looked at, one focal distance ahead. */
    D_1F800080 = (S16_AT(sp, 0x18) * -S16_AT(sp, 0x1E)) >> 12;
    D_1F800084 = (S16_AT(sp, 0x1A) * -S16_AT(sp, 0x1E)) >> 12;
    D_1F800088 = (S16_AT(sp, 0x1C) * -S16_AT(sp, 0x1E)) >> 12;
    ((OpnF *)(sp + 0xE - 2))->hi = ((OpnF *)(sp + 2 - 2))->hi + *(s16 *)&D_1F800080;
    ((OpnF *)(sp + 0x12 - 2))->hi = ((OpnF *)(sp + 6 - 2))->hi + *(s16 *)&D_1F800084;
    ((OpnF *)(sp + 0x16 - 2))->hi = ((OpnF *)(sp + 0xA - 2))->hi + *(s16 *)&D_1F800088;
    }
    }
}

extern u16 g_FrameCounter;
void f_UpdateOpeningTombaAction(Tomba *tomba)
{
    u16 t;
    switch (tomba->subState) {
    case 0:
        if (D_800BF9ED != 0) {
            tomba->active = 1;
            tomba->facing = 0;
            tomba->rotY = 0;
            tomba->rotZ = 0;
            tomba->subState++;
        }
        t = g_FrameCounter;
        if ((t & 0x1F) == 0 || ((t & 0xF) == 0 && (rand() & 1))) {
            f_PlaySoundEffect(2, 0, 0);
        }
        break;
    case 1:
        f_UpdateOpeningTombaJump(tomba, f_AdvanceActorSkeletalAnimation(tomba));
        break;
    case 2:
        tomba->unk50 = 0;
        tomba->airState = 0;
        f_ResetTombaControlState(tomba);
        tomba->state = 6;
        tomba->subState = 0;
        tomba->step = 0;
        tomba->subStep = 0;
        break;
    }
}

extern u8 g_TombaCutsceneControl;
extern s32 D_1F800184;
extern u8 g_IntroCutscene;
void f_WaitForOpeningTombaAnimation(Tomba *tomba)
{
    Tomba *t;

    switch (tomba->step) {
    case 0:
        g_TombaCutsceneControl = 0;
        tomba->step++;
    case 1:
        if (f_AdvanceActorSkeletalAnimation(tomba) == 1) {
            g_TombaCutsceneControl = 1;
        }
        if (D_1F800184 == 1) {
            tomba->unk50 = 0;
            tomba->velY = 0;
        } else {
            f_UpdateTombaTransitionTerrainContact(tomba, 1);
        }
        break;
    }
    if (g_IntroCutscene == 3) {
        t = g_Tomba;
        t->state = 7;
        t->subState = 0;
        t->step = 0;
        t->subStep = 0;
    }
}

extern OpnSV g_ScratchVectorB;
extern u8 D_8014E4EC[];
extern u8 D_8018D378[];
extern u8 g_InteriorTransitionGate;
/* The character that carries Tomba in the opening, sub-step by sub-step (a[6]). It moves on when D_800BF9ED,
 * the cue of the scene, reaches the number it waits for. While +0x5F is set Tomba is stuck to one of its model
 * parts (+0xEC). */
void f_UpdateOpeningCharacterScene(Actor *arg) {
    Tomba *tomba = g_Tomba;
    u8 *a = arg;
    s32 r;
    u8 *t;
    u8 *p;
    s32 y;

    switch (a[5]) {
    case 0:
        a[5]++;
        S16_AT(a, 0x56) = 0x800;
        a[0xB] = 1;
        a[0x47] = 2;
        a[0x5F] = 0;
        S16_AT(a, 0x80) = -0x140;
        S16_AT(a, 0x84) = 0;
        f_BeginScriptedInteractionAudio(1, 1);
        t = D_8014E4EC;
        f_StartActorSkeletalAnimationBlend(a, t, 4, 4);
        f_InitializeActorScript(a, t, D_8018D378);
        break;
    case 1:
        r = f_AdvanceActorSkeletalAnimation(a);
        f_RunActorScriptInterpreter(a);
        switch (a[6]) {
        case 0: /* wait for the picture to open */
            if (g_InteriorTransitionGate == 0) {
                S16_AT(a, 0x40) = 0x3C;
                S16_AT(a, 0x42) = 0;
                a[6]++;
            }
            break;
        case 1: /* a second swaying on the spot, then note where Tomba should land */
            S16_AT(a, 0x42) = (S16_AT(a, 0x42) + 0x200) & 0xFFF;
            S16_AT(a, 0x84) = (u32)rsin(S16_AT(a, 0x42)) >> 8;
            S16_AT(a, 0x80) -= 2;
            if (--S16_AT(a, 0x40) == 0) {
                a[6]++;
                S16_AT(tomba, 0x7A) = S16_AT(a, 0x2E) - 0x10;
                tomba->unk7C = S16_AT(a, 0x32) - 0x20;
                tomba->unk7E = S16_AT(a, 0x36);
            }
            break;
        case 2:
            a[6]++;
            f_StartActorSkeletalAnimationBlend(a, D_8014E4EC, 0xB, 4);
            S16_AT(a, 0x40) = 2;
            break;
        case 3: /* swing twice */
            S16_AT(a, 0x42) = (S16_AT(a, 0x42) + 0x80) & 0xFFF;
            S16_AT(a, 0x80) += (rcos(S16_AT(a, 0x42)) << 4) >> 12;
            if (r == 1) {
                if (--S16_AT(a, 0x40) == 0) {
                    a[6]++;
                    f_StartActorSkeletalAnimationBlend(a, D_8014E4EC, 0xC, 4);
                    S16_AT(a, 0x40) = 6;
                    f_PlaySoundEffect(0xF, 0, 0);
                }
            }
            break;
        case 4: /* throw: cue 1, with Tomba at its side */
            if (--S16_AT(a, 0x40) == 0) {
                D_800BF9ED = 1;
                POS_X(tomba) = (S16_AT(a, 0x4E) + S16_AT(a, 0x80)) << 16;
                POS_Y(tomba) = (S16_AT(a, 0x84) + 0x64) << 16;
                POS_Z(tomba) = S16_AT(a, 0x52) << 16;
                a[0x47] = 1;
                S16_AT(a, 0x40) = 5;
                a[6]++;
            } else {
                S16_AT(a, 0x42) = (S16_AT(a, 0x42) + 0x80) & 0xFFF;
                S16_AT(a, 0x80) += (rcos(S16_AT(a, 0x42)) << 4) >> 12;
            }
            break;
        case 5: /* lean over until Tomba is there (cue 0x14) */
            if (--S16_AT(a, 0x40) >= 0) {
                S16_AT(a, 0x58) += 0x40;
            }
            if (D_800BF9ED == 0x14) {
                a[0x70] = 1;
                a[0xB] = 0;
                a[6]++;
                f_StartActorSkeletalAnimationBlend(a, D_8014E4EC, 0xD, 4);
            }
            break;
        /* straighten up, holding him, until cue 0x1E */
        case 6: {
            s32 one = 1;
            if (S16_AT(a, 0x58) != 0) {
                S16_AT(a, 0x58) -= 0x40;
            }
            if (D_800BF9ED == 0x1E) {
                a[0x5F] = 0;
                a[6]++;
            } else {
                if (r != one) {
                    tomba->rotZ += 0x18;
                }
                a[0x5F] = one;
            }
            break;
        }
        case 7: /* talk, then cue 0x28 */
            if (!(a[0x70] & 1)) {
                if (D_800BF9ED == 0x28) {
                    a[6]++;
                    f_StartActorSkeletalAnimationBlend(a, D_8014E4EC, 8, 4);
                }
            }
            break;
        case 8:
            if (r == 1) {
                a[6]++;
                f_StartActorSkeletalAnimationBlend(a, D_8014E4EC, 0, 4);
            }
            break;
        case 9: /* turn half round and talk */
            S16_AT(a, 0x56) = (S16_AT(a, 0x56) + 0x100) & 0xFFF;
            if (S16_AT(a, 0x56) == 0) {
                a[0x70] = 1;
                a[6]++;
                f_StartActorSkeletalAnimationBlend(a, D_8014E4EC, 2, 4);
            }
            break;
        case 10:
            if (!(a[0x70] & 1)) {
                a[6]++;
                f_StartActorSkeletalAnimationBlend(a, D_8014E4EC, 0, 4);
            }
            break;
        case 11: /* turn back */
            S16_AT(a, 0x56) = (S16_AT(a, 0x56) + 0x100) & 0xFFF;
            if (S16_AT(a, 0x56) >= 0x800) {
                S16_AT(a, 0x56) = 0x800;
                if (!(a[0x70] & 1)) {
                    a[6]++;
                    f_StartActorSkeletalAnimationBlend(a, D_8014E4EC, 3, 4);
                    (*(u8 **)(a + 0xC0))[0x3E] = 0;
                }
            }
            break;
        case 12: /* jump, with a sound on its 22nd frame */
            (*(u8 **)(a + 0xC0))[0x3E]++;
            if ((*(u8 **)(a + 0xC0))[0x3E] == 0x16) {
                f_PlaySoundEffect(0x92, 0, 0);
            }
            if (r == 1) {
                a[0x70] = r;
                a[6]++;
                f_StartActorSkeletalAnimationBlend(a, D_8014E4EC, 4, 4);
                a[0xB] = r;
                a[0x47] = 0;
            }
            break;
        case 13: /* gone: cue 0x32 */
            if (a[0x70] == 0xFF) {
                a[6]++;
                D_800BF9ED = 0x32;
            }
            break;
        case 14: /* leave the game */
            if (D_800BF9ED >= 0x3C) {
                a[4] = 3;
            }
            break;
        }
        f_TestAndQueueActorForRender(a);
        f_UpdateActorScaledOffsetModelTransforms(a);
        /* Tomba hangs from the part's own axes. */
        if (a[0x5F] != 0) {
            p = *(u8 **)(a + 0xEC);
            g_ScratchVectorA.x = 0x5C;
            y = -0x80 - U16_AT(p, 2);
            g_ScratchVectorA.y = y;
            g_ScratchVectorA.z = 0;
            ApplyMatrixSV(p + 0x18, &g_ScratchVectorA, &g_ScratchVectorB);
            tomba->x = S16_AT(a, 0x2E) + g_ScratchVectorB.x;
            tomba->y = S16_AT(a, 0x32) + g_ScratchVectorB.y;
            tomba->z = S16_AT(a, 0x36) + g_ScratchVectorB.z;
        }
        break;
    }
}

extern u8 D_8014C808[];
extern s32 g_FileTableEntry10;
/* setdelta3, inlined */
static inline void setdelta3(Actor *actor, s32 x, s32 y, s32 z, s16 n) {
    actor->timer = n;
    actor->velX = (x << 8) / n;
    actor->velY = (y << 8) / actor->timer;
    actor->velZ = (z << 8) / actor->timer;
}
void f_UpdateOpeningItemHandover(u8 *a) {

    Tomba *tomba = g_Tomba;
    u8 *b = *(u8 **)(a + 0x10);
    s32 dx, dy, dz;

    switch (a[5]) {
    case 0:
        a[5] = 1;
        S32_AT(a, 0x3C) = g_FileTableEntry10;
        f_StartActorTimedFrameSequence(a, D_8014C808, 0x10);
        S16_AT(a, 0x60) = 0x20;
        S16_AT(a, 0x62) = -0x30;
        S16_AT(a, 0x64) = 0;
        a[8] -= 8;
    case 1:
        f_PositionActorFromModelParts(a, 1, S32_AT(b, 0xE4), 0, a + 0x60);
        break;
    case 2:
        a[5]++;
        setdelta3(a, tomba->x - S16_AT(a, 0x2E), tomba->y - S16_AT(a, 0x32), tomba->z - S16_AT(a, 0x36), 0x14);
        S16_AT(a, 0x50) = -0xF00;
        S16_AT(a, 0x52) = 0x180;
    case 3:
        S32_AT(a, 0x2C) += S16_AT(a, 0x48) << 8;
        S32_AT(a, 0x30) += S16_AT(a, 0x4A) << 8;
        S32_AT(a, 0x34) += S16_AT(a, 0x4C) << 8;
        S32_AT(a, 0x30) += S16_AT(a, 0x50) << 8;
        U16_AT(a, 0x50) += U16_AT(a, 0x52);
        if (--S16_AT(a, 0x40) == 0) {
            a[4] = 3;
            f_QueueResourceMessage(0x2C, 0x42);
            f_DespawnGrabbedItem(a);
        }
        break;
    }
    a[1] = b[1];
}

extern u8 D_8012DA04[];
u8 *f_SpawnOpeningChildActor(Actor *actor)
{
    Actor *r = f_AllocateActor(actor, 0, 3, 0x10);

    if (r == NULL) {
        return NULL;
    }
    r->subtype = 1;
    r->callback = D_8012DA04;
    return r;
}

extern s32 D_8014A270;
void f_UpdateOpeningModelPartHinge(u8 *a)
{
    switch (a[6]) {
    case 0:
        if (D_800BF9ED < 0x46) {
            break;
        }
        S16_AT(PTR_AT(a, 0xC4), 8) = S16_AT(a, 0x64);
        a[6]++;
        break;
    case 1:
        if (D_800BF9ED < 0x4B) {
            break;
        }
        S16_AT(a, 0x76) = 1;
        D_8014A270 = f_PlaySoundEffect(0x81, 0, 0x2A);
        S16_AT(a, 0x48) = 0x100;
        S16_AT(a, 0x4E) = 0x100;
        S16_AT(a, 0x40) = 0;
        a[6]++;
        break;
    case 2:
        S16_AT(PTR_AT(a, 0xC4), 8) += S16_AT(a, 0x48) >> 8;
        if (S16_AT(PTR_AT(a, 0xC4), 8) >= S16_AT(a, 0x66)) {
            S16_AT(PTR_AT(a, 0xC4), 8) = S16_AT(a, 0x66);
            if (S16_AT(a, 0x40) != 0) {
                S16_AT(a, 0x48) = 0;
                S16_AT(a, 0x4E) = 0;
                a[6]++;
                break;
            }
            f_StopSoundEffectHandle(D_8014A270);
            D_8014A270 = 0;
            f_PlaySoundEffect(0x82, 0, 0);
            S16_AT(a, 0x48) = -0xA00;
            S16_AT(a, 0x4E) = 0x200;
            S16_AT(a, 0x76) = 2;
            S16_AT(a, 0x40) = 1;
        }
        S16_AT(a, 0x48) += S16_AT(a, 0x4E);
        if (S16_AT(a, 0x48) > 0x1600) {
            S16_AT(a, 0x48) = 0x1600;
        }
        break;
    case 3:
        if (g_IntroCutscene == 2) {
            break;
        }
        S16_AT(a, 0x76) = 0;
        S16_AT(PTR_AT(a, 0xC4), 8) = 0xF0;
        func_801314B4(a);
        func_8013892C(a);
        a[5] = 0;
        a[6] = 0;
        break;
    }
}

typedef struct {
    u8 pad0[8];
    u8 count;
    u8 pad9[0xB7];
    u8 *parts[4];
} PartOwner;
extern u8 **D_800E7E74;
extern s16 g_FreeModelPartCount;
extern s16 D_8018D470[];
void f_BreakOpeningModelPart(PartOwner *a, s16 b);
void f_BreakOpeningModelPartsInTurn(u8 *a)
{
    switch (a[6]) {
    case 0:
        S16_AT(a, 0x40) = 3;
        S16_AT(a, 0x42) = 0;
        a[7] = 0;
        a[6]++;
        break;
    case 1:
        if (--S16_AT(a, 0x42) < 0) {
            switch (a[7]) {
            case 0:
                f_BreakOpeningModelPart((PartOwner *)a, 8);
                a[7]++;
                break;
            case 1:
                f_BreakOpeningModelPart((PartOwner *)a, 4);
                break;
            }
            g_FreeModelPartCount++;
            {
                u8 **p = D_800E7E74;
                D_800E7E74 = p - 1;
                p[-1] = ((PartOwner *)a)->parts[a[8] - 1];
            }
            S16_AT(a, 0x42) = 5;
            a[9] = a[8] = a[8] - 1;
            if (--S16_AT(a, 0x40) == 0) {
                a[6]++;
            }
        }
        break;
    case 2:
        if (--S16_AT(a, 0x42) < 0) {
            f_BreakOpeningModelPart((PartOwner *)a, 4);
            S16_AT(((PartOwner *)a)->parts[a[8] - 1], 0) = D_8018D470[0];
            S16_AT(((PartOwner *)a)->parts[a[8] - 1], 2) = D_8018D470[1];
            S16_AT(((PartOwner *)a)->parts[a[8] - 1], 4) = D_8018D470[2];
            S16_AT(((PartOwner *)a)->parts[a[8] - 1], 8) = D_8018D470[3];
            S16_AT(((PartOwner *)a)->parts[a[8] - 1], 0xA) = D_8018D470[4];
            S16_AT(((PartOwner *)a)->parts[a[8] - 1], 0xC) = D_8018D470[5];
            S16_AT(((PartOwner *)a)->parts[a[8] - 1], 0x38) = 0x1000;
            S16_AT(((PartOwner *)a)->parts[a[8] - 1], 0x3A) = 0x1000;
            S16_AT(((PartOwner *)a)->parts[a[8] - 1], 0x3C) = 0x1000;
            a[5] = 0;
            a[6] = 1;
            f_SetActorPartModel(((PartOwner *)a)->parts[a[8] - 1], 0x1C, 0x1C);
        }
        break;
    }
}

typedef struct {
    s16 pad0;
    s16 x;
    s16 pad4;
    s16 y;
    s16 pad8;
    s16 z;
} HiPos;
void f_BreakOpeningModelPart(PartOwner *a, s16 b)
{
    HiPos p;

    p.x = *(s16 *)(a->parts[a->count - 1] + 0x2C);
    p.y = *(s16 *)(a->parts[a->count - 1] + 0x30);
    p.z = *(s16 *)(a->parts[a->count - 1] + 0x34);
    f_SpawnEffectTemplateInstances(*(void **)(a->parts[a->count - 1] + 0x40), &p, 0x800, b);
    f_PlaySoundEffect(0xC, 0, 0);
}

void f_WaitForOpeningModelBreak(u8 *a)
{
    u8 *o;

    switch (a[6]) {
    case 0:
        o = *(u8 **)(a + 0x10);
        if (*(s16 *)(a + 0x6A) == 0) {
            if (*(s16 *)(o + 0x76) == 1) {
                a[6] = 0;
                a[5]++;
            }
        } else {
            a[5] = 2;
            a[6] = 0;
        }
        break;
    case 1:
        if (g_IntroCutscene != 2) {
            a[4] = 3;
        }
        break;
    }
}

typedef struct { u8 pad0[0x3A]; s16 fx; u8 pad3C[2]; s16 fy; u8 pad40[2]; s16 fz; u8 pad44[0x20]; u8 mode; u8 pad65[7]; s16 dist; } OpnCamState2;
extern OpnCamState2 g_CameraState_OpnCamState2;
extern u8 g_UsingItem;
extern u8 D_800BF830;
extern u8 g_PresentationBusyFlags;
extern u8 g_SceneState[];
extern u8 D_8001B860[];
extern u8 *D_80149E50[];
extern u16 g_TombaX_s8Array;
extern u16 g_TombaY;
extern u16 g_TombaZ_s8Array;
/* A talking character of the opening. a[6] is the step; a[0x70] 0 means that its current line of script has
 * ended. */
void f_RunOpeningCharacterTurnScript(u8 *a)
{
    OpnCamState2 *cam;
    u8 *o;

    if (g_UsingItem != 0) {
        return;
    }
    cam = &g_CameraState_OpnCamState2;
    o = *(u8 **)(a + 0x10);
    switch (a[6]) {
    case 0: /* first conversation */
        f_InitializeActorScript(a, D_8001B860, D_80149E50[D_800BF830]);
        a[0x70] = 2;
        a[6]++;
        break;
    case 1: /* then a second of silence */
        if (a[0x70] == 0) {
            S16_AT(a, 0x40) = 0x1E;
            a[6]++;
        }
        break;
    case 2:
        if (S16_AT(a, 0x40) != 0) {
            S16_AT(a, 0x40)--;
        } else {
            f_SetActorAnimationIfChanged(a, 0, 4);
            a[7] = 0;
            a[6]++;
        }
        break;
    case 3: /* look round: four turns with a pause between them */
        switch (a[7]) {
        case 0: /* to one side */
            if (f_StepActorYawTowardAngle(a, 0x200, 0x140) != 0) {
                S16_AT(a, 0x40) = 0x14;
                a[7]++;
            }
            break;
        case 2: /* to the other, and Tomba answers with a gesture */
            if (f_StepActorYawTowardAngle(a, 0xA00, 0x140) != 0) {
                f_StartTombaScriptedAnimation(g_Tomba, 0xB8, 4);
                S16_AT(a, 0x40) = 0x14;
                a[7]++;
            }
            break;
        case 4:
            if (f_StepActorYawTowardAngle(a, 0x400, 0x140) != 0) {
                S16_AT(a, 0x40) = 0x14;
                a[7]++;
            }
            break;
        case 6: /* back to the front */
            if (f_StepActorYawTowardAngle(a, 0xC00, 0x140) != 0) {
                a[7]++;
            }
            break;
        case 7:
            if (f_EndScriptedPresentation(o) != 0) {
                f_StartTombaScriptedAnimation(g_Tomba, 2, 4);
                a[0x70] = 2;
                a[6]++;
            }
            break;
        case 1: /* pauses */
        case 3:
        case 5:
            if (--S16_AT(a, 0x40) == 0) {
                a[7]++;
            }
            break;
        }
        break;
    case 4: /* second conversation */
        if (a[0x70] == 0) {
            a[7] = 0;
            a[6]++;
        }
        break;
    case 5: /* the picture closes on it and the camera goes elsewhere */
        switch (a[7]) {
        case 0: /* camera on it */
            a[7]++;
            cam->fx = S16_AT(a, 0x2E);
            cam->fy = S16_AT(a, 0x32);
            cam->fz = S16_AT(a, 0x36);
            break;
        case 1: /* closing in, then fade */
            cam->dist -= 0x30;
            if (cam->dist < -0x64) {
                g_InteriorTransitionGate = 4;
                a[7]++;
            }
            break;
        case 2:
            cam->dist -= 0x30;
            if (cam->dist < -0xC8) {
                cam->dist = -0xC8;
            }
            if (g_SceneState[7] == 0) {
                g_SceneState[7] = 3;
                a[7]++;
                cam->mode = 9;
            }
            break;
        case 3: /* out of sight: cue 0x3C starts its sound */
            a[1] = 0;
            if (D_800BF9ED == 0x3C) {
                f_PlaySoundEffect(0x74, 0, 0);
                a[0x70] = 1;
                a[7]++;
            }
            break;
        case 4: /* cue 0x46 when the sound script ends */
            a[1] = 0;
            if (a[0x70] == 0) {
                D_800BF9ED = 0x46;
                a[7]++;
            }
            break;
        case 5: /* cue 0x50: seen again, from another camera */
            a[1] = 0;
            if (D_800BF9ED == 0x50) {
                cam->mode = 1;
                cam->dist = 0x400;
                S16_AT(a, 0x40) = 0x3C;
                S16_AT(a, 0x56) = 0x800;
                a[7]++;
                f_SetActorAnimationIfChanged(a, 8, 4);
            }
            break;
        case 6:
            if (--S16_AT(a, 0x40) == 0) {
                cam->fx = g_TombaX_s8Array;
                cam->fy = g_TombaY;
                cam->fz = g_TombaZ_s8Array;
                a[0x70] = 2;
                a[7] = 0;
                a[6]++;
            }
            break;
        }
        break;
    case 6: /* third conversation, with its companion */
        if (a[0x70] == 0) {
            *(u8 **)(a + 0x14) = f_SpawnOpeningChildActor(a);
            a[0x70] = 2;
            a[6]++;
        }
        break;
    case 7:
        if (a[0x70] == 0) {
            f_SetActorAnimationIfChanged(a, 0xB, 4);
            a[6]++;
        }
        break;
    case 8: /* wait for the gesture to end */
        if (a[0x79] == 1) {
            f_SetActorAnimationIfChanged(a, 0, 4);
            (*(u8 **)(a + 0x14))[5]++;
            a[6]++;
        }
        break;
    case 9: /* wait for the message to open, then to close */
        if (g_PresentationBusyFlags & 1) {
            a[6]++;
        }
        break;
    case 10:
        if (g_PresentationBusyFlags == 0) {
            f_SetActorAnimationIfChanged(a, 2, 4);
            a[0x70] = 2;
            a[6]++;
        }
        break;
    case 11: /* last line: the opening is over (g_IntroCutscene 3) */
        if (a[0x70] == 0xFF) {
            g_IntroCutscene = 3;
            f_StartCurrentScriptActorConversation(o);
        }
        break;
    }
    f_RunActorScriptInterpreter(a);
    f_UpdateActorOrbitAroundAnchor(a);
    f_AdvanceActorAnimationAndStoreCompletion(a);
}
