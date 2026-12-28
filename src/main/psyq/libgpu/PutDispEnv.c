// CC gcc-2.8.1-nocse
// FLAGS -O2 -G0 -mno-split-addresses -fno-schedule-insns
// AS gnu
// Source: psx_tomba src/psyq/libgpu/sys.c (MIT) and psyz decomp/src/libgpu/sys.c (MIT), rewritten from the retail asm (Psy-Q 4.4 tables).
#include "pt/common.h"
#include "psyq/libstamp.h"
#include "psyq/libgpu.h"
#define OT_TYPE u_long
#define CLAMP(a, b, c) (a >= b ? (a > c ? c : a) : b)
#define CMPRECT(r1, r2)  (\
    ((volatile RECT*)r1)->x == r2.x && \
    ((volatile RECT*)r1)->y == r2.y && \
    ((volatile RECT*)r1)->w == r2.w && \
    ((volatile RECT*)r1)->h == r2.h\
)
typedef struct {
      const char* ver; 
      void (*addque)();
      int (*addque2)();
      int (*clr)();
      void (*ctl)(unsigned int);
      int (*cwb)(u32* data, s32 n);
      void (*cwc)();
      int (*drs)();
      int (*dws)();
      int (*exeque)();
      int (*getctl)(int);
      void (*otc)(OT_TYPE* ot, s32 n);
      int (*param)(int);
      int (*reset)(int);
      u_long (*status)(void);
      int (*sync)(int mode);
} GPU;
typedef struct {
    
    
    u_char version;
    u_char D_80090C9D;
    u_char level;
    u_char reverse;
    short w;
    short h;
    u8 unk8[4];
    void (*drawSyncCb)();
    DRAWENV draw;
    DISPENV disp;
} DEBUG;
extern GPU* gpu;
extern int (*GPU_printf)();
extern DEBUG GEnv;
typedef struct {
    u16 start;
    u16 end;
} HRange;
extern u8 D_800A5A9C[];
extern char D_8001BFC8[];
extern HRange D_800A5A74[2][5];

DISPENV* PutDispEnv(DISPENV* env)
{
    s32 h_start;
    s32 v_start;
    s32 h_end;
    s32 v_end;
    s32 mode;
    s32 i;
    s32 range;

    mode = 0x08000000;
    if (GEnv.level >= 2) {
        { const char *fmt = D_8001BFC8; __asm__ volatile("" : "=r"(fmt) : "0"(fmt)); GPU_printf(fmt, env); }
    }
    {
        u16 y = env->disp.y;
        u16 x = env->disp.x;
        GPU *g = gpu;
        g->ctl(((y & 0x3FF) << 10) | 0x05000000 | (x & 0x3FF));
    }
    if ((LOWU(GEnv.disp.isinter) != LOWU(env->isinter)) || !CMPRECT(&GEnv.disp, env->disp)) {
        env->pad0 = GetVideoMode();
        if (env->pad0 == 1) {
            mode |= 0x8;
        }
        if (env->isrgb24 != 0) {
            mode |= 0x10;
        }
        if (env->isinter != 0) {
            mode |= 0x20;
        }
        if (GEnv.reverse != 0) {
            mode |= 0x80;
        }
        if (env->disp.w >= 0x119) {
            if (env->disp.w < 0x161) {
                mode |= 1;
            } else if (env->disp.w < 0x191) {
                mode |= 0x40;
            } else if (env->disp.w < 0x231) {
                mode |= 2;
            } else {
                mode |= 3;
            }
        }
        if (env->disp.h <= (env->pad0 ? 0x120 : 0x100)) {
        } else {
            mode |= 0x24;
        }
        gpu->ctl(mode);
        env->pad0 = 8;
    }
    if (!CMPRECT(&GEnv.disp.screen, env->screen) || env->pad0 == 8) {
        env->pad0 = GetVideoMode();
        v_start = env->screen.y + (env->pad0 ? 0x13 : 0x10);
        v_end = v_start + (env->screen.h ? env->screen.h : 0xF0);
        if (env->disp.w < 0x119) {
            i = 0;
        } else if (env->disp.w < 0x161) {
            i = 1;
        } else if (env->disp.w < 0x191) {
            i = 2;
        } else if (env->disp.w < 0x231) {
            i = 3;
        } else {
            i = 4;
        }
        {
        s32 prod = env->screen.x * D_800A5A9C[i];
        s32 st = D_800A5A74[env->pad0][i].start;
        s32 w;
        range = D_800A5A74[env->pad0][i].end;
        w = env->screen.w;
        range -= st;
        h_start = st + prod;
        h_end = h_start + (w ? (range * w) >> 8 : range);
        }
        if (env->pad0) {
            h_start = CLAMP(h_start, 0x21C, 0xC94);
            h_end = CLAMP(h_end, h_start + D_800A5A9C[i] * 4, 0xCBC);
            v_start = CLAMP(v_start, 0x13, 0x12F);
            v_end = CLAMP(v_end, v_start + 2, 0x131);
        } else {
            h_start = CLAMP(h_start, 0x1F4, 0xCB2);
            h_end = CLAMP(h_end, h_start + D_800A5A9C[i] * 4, 0xCDA);
            v_start = CLAMP(v_start, 0x10, 0x101);
            v_end = CLAMP(v_end, v_start + 2, 0x102);
        }
        gpu->ctl((0x06000000 | (h_end & 0xFFF) << 0xC) | ((h_start & 0xFFF)));
        gpu->ctl((0x07000000 | (v_end & 0x3FF) << 0xA) | ((v_start & 0x3FF)));
    }
    __asm__("" : : "r"(env));
    __asm__("" : : "r"(env));
    __asm__("" : : "r"(env));
    memcpy((u8*)&GEnv.disp, (u8*)env, sizeof(DISPENV));
    return env;
}
