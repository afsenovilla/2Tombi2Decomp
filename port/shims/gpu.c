/* From Tombi-Decomp's port/shims/gpu.c (MIT, same author); the Psy-Q 4.4 names are at the end.
 * libgpu replacement and a software PS1 GPU (port milestone M2, step 1).
 *
 * DrawOTag walks the ordering table exactly like GPU DMA channel 2 in linked-list mode and feeds every packet
 * word to a GP0 command decoder.  The decoder rasterises into an emulated 1024x512 16-bit VRAM: flat/gouraud/
 * textured triangles and quads, rectangles and sprites, lines and polylines, fills and VRAM copies, with
 * 4/8/15-bit texture pages, CLUTs, texture windows, the four semi-transparency modes, texture modulation,
 * the drawing area and offset, and the mask bit.  The displayed frame is whatever the current DISPENV points at;
 * port_gpu_vblank() converts it to RGB and, with --dump-frames, writes it as PNG (a minimal stored-deflate
 * writer below, because the prototype has no libc/zlib).  A windowed SDL/GL front end only has to show the same
 * RGB buffer (docs/PORT.md).
 *
 * Written for this project from the public GPU documentation (psx-spx); no emulator code is copied. */
#include "port_runtime.h"

typedef unsigned char u8; typedef unsigned short u16; typedef short s16; typedef int s32; typedef unsigned int u32;
typedef struct { s16 x, y, w, h; } RECT;
void *memcpy(void *d, const void *s, unsigned int n);

static u16 vram[512][1024];
/* --widescreen: the columns left of 0 and right of 319 of the two frame buffers (VRAM x 0..319), by VRAM line: port_ws_pad
   columns of the left side, then as many of the right one.  VRAM itself holds the 4:3 picture, as on the console */
static u16 side[512][2 * PORT_WS_MAX];
/* where drawing goes: VRAM and its side columns, or --fps60's own copy of them (gpu_60.inc, while f60_mid is set) */
static u16 (*fbv)[1024] = vram, (*fbs)[2 * PORT_WS_MAX] = side;
static u16 f60_vram[512][1024], f60_side[512][2 * PORT_WS_MAX];
static int f60_mid;
static void f60_textures(void);         /* before a command of the picture in between writes to texture memory */
static u16 (*into(int x))[1024] { if (!f60_mid || x < 320) return fbv; f60_textures(); return vram; }
static int ws;             /* the drawing area is a whole frame buffer's width: draw into the side columns too */
static inline u16 *side_at(int x, int y) { return &fbs[y & 511][x < 0 ? x + port_ws_pad : x - 320 + port_ws_pad]; }
static void hd_sync_side(int y, int h);
static void side_fill(int y, int h, u16 c) {
    for (int j = 0; j < h; j++) for (int i = 0; i < 2 * port_ws_pad; i++) fbs[(y + j) & 511][i] = c;
    hd_sync_side(y, h);
}
static int gpu_prims, gpu_lists;
int port_gpu_packets(void) { return gpu_prims; }
int port_gpu_lists(void) { return gpu_lists; }
u16 *port_vram(void) { return &vram[0][0]; }

/* ------------------------------------------------------------------ GPU drawing state (GP0 E1..E6) */
static struct {
    int tx, ty;            /* texture page base in VRAM (x multiple of 64, y 0/256) */
    int abr;               /* semi-transparency mode 0..3 */
    int tp;                /* texture depth: 0 = 4-bit CLUT, 1 = 8-bit CLUT, 2 = 15-bit direct */
    int dither, dfe;
    int twmx, twmy, twox, twoy;   /* texture window mask/offset in 8-pixel units */
    int x1, y1, x2, y2;    /* drawing area, inclusive */
    int ox, oy;            /* drawing offset */
    int set_mask, check_mask;
} gs = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1023, 511, 0, 0, 0, 0 };

static int cx1, cx2 = 1023;    /* the drawing area's columns, side columns included */
static void area_changed(void) {
    ws = port_ws_pad && gs.x1 == 0 && gs.x2 == 319;
    cx1 = ws ? -port_ws_pad : gs.x1; cx2 = ws ? 319 + port_ws_pad : gs.x2;
}

static void set_drawmode(u32 w) {
    gs.tx = (w & 15) * 64; gs.ty = ((w >> 4) & 1) * 256;
    gs.abr = (w >> 5) & 3; gs.tp = (w >> 7) & 3; if (gs.tp == 3) gs.tp = 2;
    gs.dither = (w >> 9) & 1; gs.dfe = (w >> 10) & 1;
}
static void set_texpage16(u32 t) { set_drawmode((gs.dither << 9) | (gs.dfe << 10) | (t & 0x1FF)); }

/* ------------------------------------------------------------------ pixel pipeline */
static inline u16 blend(u16 bg, u16 fg, int mode) {
    int br = bg & 31, bgc = (bg >> 5) & 31, bb = (bg >> 10) & 31;
    int fr = fg & 31, fgc = (fg >> 5) & 31, fb = (fg >> 10) & 31, r, g, b;
    switch (mode) {
    case 0: r = (br + fr) >> 1; g = (bgc + fgc) >> 1; b = (bb + fb) >> 1; break;
    case 1: r = br + fr; g = bgc + fgc; b = bb + fb; break;
    case 2: r = br - fr; g = bgc - fgc; b = bb - fb; break;
    default: r = br + (fr >> 2); g = bgc + (fgc >> 2); b = bb + (fb >> 2); break;
    }
    r = r < 0 ? 0 : r > 31 ? 31 : r; g = g < 0 ? 0 : g > 31 ? 31 : g; b = b < 0 ? 0 : b > 31 ? 31 : b;
    return (u16)(r | (g << 5) | (b << 10) | (fg & 0x8000));
}
/* write one pixel; semi = the primitive is semi-transparent (for textured pixels: only if texel bit 15) */
static inline void plot(int x, int y, u16 c, int semi) {
    u16 *d = ws && (unsigned)x > 319 ? side_at(x, y) : &fbv[y][x];
    if (gs.check_mask && (*d & 0x8000)) return;
    if (semi) c = blend(*d, c, gs.abr);
    *d = c | (gs.set_mask ? 0x8000 : 0);
}
static inline u16 rgb24to15(u32 c) { return (u16)(((c >> 3) & 31) | (((c >> 11) & 31) << 5) | (((c >> 19) & 31) << 10)); }

/* texel fetch for the current primitive's page/CLUT; returns 0 for "transparent" (raw 0x0000) */
static int tp_x, tp_y, tp_depth, clut_x, clut_y;
static inline u16 texel(int u, int v) {
    u &= 255; v &= 255;
    u = (u & ~(gs.twmx * 8)) | ((gs.twox & gs.twmx) * 8);
    v = (v & ~(gs.twmy * 8)) | ((gs.twoy & gs.twmy) * 8);
    if (tp_depth == 0) {
        u16 w = vram[(tp_y + v) & 511][(tp_x + (u >> 2)) & 1023];
        int i = (w >> ((u & 3) * 4)) & 15;
        return vram[clut_y][(clut_x + i) & 1023];
    } else if (tp_depth == 1) {
        u16 w = vram[(tp_y + v) & 511][(tp_x + (u >> 1)) & 1023];
        int i = (w >> ((u & 1) * 8)) & 255;
        return vram[clut_y][(clut_x + i) & 1023];
    }
    return vram[(tp_y + v) & 511][(tp_x + u) & 1023];
}
static inline u16 modulate(u16 t, int r, int g, int b) {
    int tr = ((t & 31) * r) >> 7, tg = (((t >> 5) & 31) * g) >> 7, tb = (((t >> 10) & 31) * b) >> 7;
    if (tr > 31) tr = 31; if (tg > 31) tg = 31; if (tb > 31) tb = 31;
    return (u16)(tr | (tg << 5) | (tb << 10) | (t & 0x8000));
}
static void use_texture(u32 clut, u32 tpage) {
    clut_x = (clut & 0x3F) * 16; clut_y = (clut >> 6) & 511;
    set_texpage16(tpage);
    tp_x = gs.tx; tp_y = gs.ty; tp_depth = gs.tp;
}

/* ------------------------------------------------------------------ triangles */
typedef struct { int x, y, r, g, b, u, v, hx, hy; } Vtx;     /* hx, hy: half a pixel more (gpu_60.inc; --internal-res draws it) */
/* what is displayed (PutDispEnv, SetDispMask) */
static u8 cur_drawenv[0x5C], cur_dispenv[0x14];
static int disp_mask;
int port_internal_res = 1;
#define HN port_internal_res
#include "texpack.inc"
#include "gpu_hd.inc"

/* one row of a triangle, columns x..end: a copy of the loop per kind of polygon */
typedef struct { const Vtx *a; float drdx, dgdx, dbdx, dudx, dvdx; u16 flat; float r, g, b, u, v; } TriSpan;     /* r..v: the row's part of the values */
static inline __attribute__((always_inline)) void tri_row(const TriSpan *q, int y, int x, int end, int shade, int tex, int raw, int semi) {
    const Vtx *a = q->a;
    for (; x <= end; x++) {
        float fx = (float)(x - a->x);
        int r = a->r, g = a->g, b = a->b;
        if (shade) {
            r = (int)(a->r + q->drdx * fx + q->r + 0.5f); g = (int)(a->g + q->dgdx * fx + q->g + 0.5f);
            b = (int)(a->b + q->dbdx * fx + q->b + 0.5f);
            if (r < 0) r = 0; if (r > 255) r = 255; if (g < 0) g = 0; if (g > 255) g = 255;
            if (b < 0) b = 0; if (b > 255) b = 255;
        }
        if (tex) {
            int u = (int)(a->u + q->dudx * fx + q->u + 0.5f), v = (int)(a->v + q->dvdx * fx + q->v + 0.5f);
            u16 t = texel(u, v);
            if (!t) continue;
            if (!raw) t = modulate(t, r, g, b);
            plot(x, y, t, semi && (t & 0x8000));
        } else plot(x, y, shade ? rgb24to15((u32)r | ((u32)g << 8) | ((u32)b << 16)) : q->flat, semi);
    }
}
static void tri(const Vtx *a, const Vtx *b, const Vtx *c, int shade, int tex, int semi, int raw) {
    /* edge functions on integer pixel centres, top-left fill rule */
    long long area = (long long)(b->x - a->x) * (c->y - a->y) - (long long)(c->x - a->x) * (b->y - a->y);
    if (area == 0) return;
    if (area < 0) { const Vtx *t = b; b = c; c = t; area = -area; }
    /* the GPU drops primitives larger than 1023x511 */
    int minx = a->x, maxx = a->x, miny = a->y, maxy = a->y;
    if (b->x < minx) minx = b->x; if (b->x > maxx) maxx = b->x; if (c->x < minx) minx = c->x; if (c->x > maxx) maxx = c->x;
    if (b->y < miny) miny = b->y; if (b->y > maxy) maxy = b->y; if (c->y < miny) miny = c->y; if (c->y > maxy) maxy = c->y;
    if (maxx - minx > 1023 || maxy - miny > 511) return;
    if (minx < cx1) minx = cx1; if (maxx > cx2) maxx = cx2;
    if (miny < gs.y1) miny = gs.y1; if (maxy > gs.y2) maxy = gs.y2;
    if (minx > maxx || miny > maxy) return;
    /* attribute gradients (float: exact enough for 8-bit colours/UVs) */
    float inv = 1.0f / (float)area;
    #define GRAD(f, dx, dy) \
        float dx = ((float)(b->f - a->f) * (c->y - a->y) - (float)(c->f - a->f) * (b->y - a->y)) * inv; \
        float dy = ((float)(c->f - a->f) * (b->x - a->x) - (float)(b->f - a->f) * (c->x - a->x)) * inv;
    GRAD(r, drdx, drdy) GRAD(g, dgdx, dgdy) GRAD(b, dbdx, dbdy) GRAD(u, dudx, dudy) GRAD(v, dvdx, dvdy)
    #undef GRAD
    hd_tri(a, b, c, inv, shade, tex, semi, raw);
    /* edge e(p) = (q1-q0) x (p-q0); inside when e > 0, or e == 0 on a top/left edge.  With area > 0 every edge function
       is positive inside (cyclic cross products): along a row each one bounds the columns from one side */
    const Vtx *E[3][2] = { { b, c }, { c, a }, { a, b } };
    hd_wrote(miny, maxy + 1);
    TriSpan q = { a, drdx, dgdx, dbdx, dudx, dvdx, shade ? 0 : rgb24to15((u32)a->r | ((u32)a->g << 8) | ((u32)a->b << 16)) };
    for (int y = miny; y <= maxy; y++) {
        int l = minx, r = maxx;
        for (int k = 0; k < 3; k++) {
            int ex = E[k][1]->x - E[k][0]->x, ey = E[k][1]->y - E[k][0]->y;
            int e = ex * (y - E[k][0]->y) + ey * E[k][0]->x - (ey < 0 || (ey == 0 && ex > 0) ? 0 : 1);     /* e - ey * x >= 0 */
            if (ey > 0) { int t = hd_div(e, ey); if (t < r) r = t; }
            else if (ey < 0) { int t = -hd_div(e, -ey); if (t > l) l = t; }
            else if (e < 0) r = l - 1;
        }
        if (l > r) continue;
        float fy = (float)(y - a->y);
        q.r = drdy * fy; q.g = dgdy * fy; q.b = dbdy * fy; q.u = dudy * fy; q.v = dvdy * fy;
        switch (tex ? 1 + (raw ? 0 : shade ? 2 : 1) : shade ? 4 : 0) {
        case 0: tri_row(&q, y, l, r, 0, 0, 0, semi); break;
        case 1: tri_row(&q, y, l, r, 0, 1, 1, semi); break;
        case 2: tri_row(&q, y, l, r, 0, 1, 0, semi); break;
        case 3: tri_row(&q, y, l, r, 1, 1, 0, semi); break;
        case 4: tri_row(&q, y, l, r, 1, 0, 0, semi); break;
        }
    }
}

/* ------------------------------------------------------------------ rectangles, lines, fill, copy */
static void rect(int x0, int y0, int w, int h, u32 col, int tex, int u0, int v0, int semi, int raw) {
    if (ws && !tex && x0 <= 0 && x0 + w >= 320) { x0 = cx1; w = cx2 + 1 - cx1; }   /* a fade, a bar: the whole width */
    u16 flat = rgb24to15(col);
    int r = col & 255, g = (col >> 8) & 255, b = (col >> 16) & 255;
    hd_rect(x0, y0, w, h, col & 0xFFFFFF, tex, u0, v0, semi, raw);
    hd_wrote(gs.y1, gs.y2 + 1);
    for (int j = 0; j < h; j++) {
        int y = y0 + j;
        if (y < gs.y1 || y > gs.y2) continue;
        for (int i = 0; i < w; i++) {
            int x = x0 + i;
            if (x < cx1 || x > cx2) continue;
            if (tex) {
                u16 t = texel(u0 + i, v0 + j);
                if (!t) continue;
                if (!raw) t = modulate(t, r, g, b);
                plot(x, y, t, semi && (t & 0x8000));
            } else plot(x, y, flat, semi);
        }
    }
}
static void line(int x0, int y0, u32 c0, int x1, int y1, u32 c1, int shade, int semi) {
    int dx = x1 - x0, dy = y1 - y0, adx = dx < 0 ? -dx : dx, ady = dy < 0 ? -dy : dy;
    if (adx > 1023 || ady > 511) return;
    if (gs.x2 > 319) hd_flush();
    int n = adx > ady ? adx : ady;
    for (int i = 0; i <= n; i++) {
        int x = n ? x0 + (dx * i + (dx >= 0 ? n / 2 : -n / 2)) / n : x0;
        int y = n ? y0 + (dy * i + (dy >= 0 ? n / 2 : -n / 2)) / n : y0;
        if (x < cx1 || x > cx2 || y < gs.y1 || y > gs.y2) continue;
        u32 c = c0;
        if (shade && n) {
            int r = (c0 & 255) + (((int)(c1 & 255) - (int)(c0 & 255)) * i) / n;
            int g = ((c0 >> 8) & 255) + (((int)((c1 >> 8) & 255) - (int)((c0 >> 8) & 255)) * i) / n;
            int b = ((c0 >> 16) & 255) + (((int)((c1 >> 16) & 255) - (int)((c0 >> 16) & 255)) * i) / n;
            c = r | (g << 8) | (b << 16);
        }
        plot(x, y, rgb24to15(c), semi); hd_plot(x, y, c & 0xFFFFFF, semi);
    }
}
static void fill(u32 col, u32 xy, u32 wh) {
    int x = xy & 0x3F0, y = (xy >> 16) & 0x1FF, w = ((wh & 0x3FF) + 15) & ~15, h = (wh >> 16) & 0x1FF;
    u16 c = rgb24to15(col);
    hd_flush();
    u16 (*to)[1024] = into(x);
    for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) to[(y + j) & 511][(x + i) & 1023] = c;
    hd_sync(x, y, w, h); if (!f60_mid) tx_wrote(x, y, w, h, 0);
    if (port_ws_pad && x == 0 && w == 320) side_fill(y, h, c);
}
static void side_copy(int sx, int sy, int dx, int dy, int w, int h) {     /* a frame buffer copied whole takes its sides along */
    if (!port_ws_pad || sx || dx || w != 320) return;
    for (int j = 0; j < h; j++) memcpy(fbs[(dy + j) & 511], fbs[(sy + j) & 511], sizeof side[0]);
}
static void copy(u32 s, u32 d, u32 wh) {
    int sx = s & 1023, sy = (s >> 16) & 511, dx = d & 1023, dy = (d >> 16) & 511;
    int w = ((wh & 0xFFFF) - 1) & 1023, h = (((wh >> 16) - 1) & 511); w++; h++;
    hd_flush();
    u16 (*to)[1024] = into(dx), (*from)[1024] = sx < 320 ? fbv : vram;
    for (int j = 0; j < h; j++) for (int i = 0; i < w; i++)
        to[(dy + j) & 511][(dx + i) & 1023] = from[(sy + j) & 511][(sx + i) & 1023];
    side_copy(sx, sy, dx, dy, w, h); hd_copy(sx, sy, dx, dy, w, h); if (!f60_mid) tx_wrote(dx, dy, w, h, sx >= 320);
}

/* ------------------------------------------------------------------ GP0 decoder */
static inline int sx11(u32 v) { return ((s32)(v << 21)) >> 21; }
static void vertex(Vtx *o, u32 w) {
    o->x = sx11(w) + gs.ox; o->y = sx11(w >> 16) + gs.oy;
    o->hx = f60_mid ? w >> 15 & 1 : 0; o->hy = f60_mid ? w >> 31 : 0;
}
static void color(Vtx *o, u32 c) { o->r = c & 255; o->g = (c >> 8) & 255; o->b = (c >> 16) & 255; }

static int unknown_cmds;
/* executes one command; returns the number of words it used (0 = ignore the rest of the packet) */
static int gp0(const u32 *p, int n) {
    u32 cmd = p[0] >> 24;
    if (cmd >= 0x20 && cmd < 0x40) {                         /* polygon */
        int shade = cmd & 0x10, quad = cmd & 8, tex = cmd & 4, semi = cmd & 2, raw = cmd & 1;
        int nv = quad ? 4 : 3, per = 1 + (tex ? 1 : 0) + (shade ? 1 : 0);
        int need = 1 + nv * per - (shade ? 1 : 0);
        if (n < need) return 0;
        Vtx v[4]; int k = 1; u32 clut = 0, tpage = 0;
        for (int i = 0; i < nv; i++) {
            if (i == 0 || !shade) color(&v[i], p[0]); else color(&v[i], p[k++]);
            vertex(&v[i], p[k++]);
            if (tex) {
                u32 uv = p[k++];
                v[i].u = uv & 255; v[i].v = (uv >> 8) & 255;
                if (i == 0) clut = uv >> 16;
                if (i == 1) tpage = uv >> 16;
            } else v[i].u = v[i].v = 0;
        }
        if (tex) { use_texture(clut, tpage); tx_use_poly(v, nv); } else tx_cur = 0;
        if (tex && raw) shade = 0;
        if (ws && quad && !tex && v[0].y == v[1].y && v[2].y == v[3].y && v[0].x == v[2].x && v[1].x == v[3].x) {
            int l = v[0].x < v[1].x ? 0 : 1;             /* a flat box over the whole width (a fade): the sides too */
            if (v[l].x <= 0 && v[!l].x >= 319) { v[l].x = v[l + 2].x = cx1; v[!l].x = v[!l + 2].x = cx2 + 1; }
        }
        tri(&v[0], &v[1], &v[2], shade, tex, semi, raw);
        if (quad) tri(&v[1], &v[2], &v[3], shade, tex, semi, raw);
        return need;
    }
    if (cmd >= 0x40 && cmd < 0x60) {                         /* line / polyline */
        int shade = cmd & 0x10, poly = cmd & 8, semi = cmd & 2;
        int k = 1; u32 c0 = p[0] & 0xFFFFFF; Vtx a;
        if (n < 3) return 0;
        vertex(&a, p[k++]);
        for (;;) {
            u32 c1 = c0; Vtx b;
            if (shade) { if (k >= n) break; c1 = p[k] & 0xFFFFFF; if (poly && (p[k] & 0xF000F000u) == 0x50005000u) break; k++; }
            if (k >= n) break;
            if (poly && (p[k] & 0xF000F000u) == 0x50005000u) break;
            vertex(&b, p[k++]);
            line(a.x, a.y, c0, b.x, b.y, c1, shade, semi);
            a = b; c0 = c1;
            if (!poly) break;
        }
        return poly ? n : k;
    }
    if (cmd >= 0x60 && cmd < 0x80) {                         /* rectangle / sprite */
        int size = (cmd >> 3) & 3, tex = cmd & 4, semi = cmd & 2, raw = cmd & 1;
        int need = 2 + (tex ? 1 : 0) + (size == 0 ? 1 : 0);
        if (n < need) return 0;
        Vtx a; vertex(&a, p[1]);
        int k = 2, u = 0, v = 0, w, h;
        if (tex) {
            u32 uv = p[k++]; u = uv & 255; v = (uv >> 8) & 255;
            clut_x = ((uv >> 16) & 0x3F) * 16; clut_y = (uv >> 22) & 511;
            tp_x = gs.tx; tp_y = gs.ty; tp_depth = gs.tp;
        }
        if (size == 0) { w = p[k] & 0x3FF; h = (p[k] >> 16) & 0x1FF; k++; }
        else { w = h = size == 1 ? 1 : size == 2 ? 8 : 16; }
        if (tex && w && h) tx_use(u, v, w > 255 ? 255 : (u + w - 1) & 255, h > 255 ? 255 : (v + h - 1) & 255); else tx_cur = 0;
        rect(a.x, a.y, w, h, p[0] & 0xFFFFFF, tex, u, v, semi, raw);
        return need;
    }
    switch (cmd) {
    case 0x00: case 0x01: return 1;                          /* nop, cache clear */
    case 0x02: if (n < 3) return 0; fill(p[0] & 0xFFFFFF, p[1], p[2]); return 3;
    case 0xE1: set_drawmode(p[0]); return 1;
    case 0xE2: gs.twmx = p[0] & 31; gs.twmy = (p[0] >> 5) & 31; gs.twox = (p[0] >> 10) & 31; gs.twoy = (p[0] >> 15) & 31; return 1;
    case 0xE3: gs.x1 = p[0] & 1023; gs.y1 = (p[0] >> 10) & 511; area_changed(); return 1;
    case 0xE4: gs.x2 = p[0] & 1023; gs.y2 = (p[0] >> 10) & 511; area_changed(); return 1;
    case 0xE5: gs.ox = sx11(p[0]); gs.oy = sx11(p[0] >> 11); return 1;
    case 0xE6: gs.set_mask = p[0] & 1; gs.check_mask = (p[0] >> 1) & 1; return 1;
    }
    if (cmd >= 0x80 && cmd < 0xA0) { if (n < 4) return 0; copy(p[1], p[2], p[3]); return 4; }
    if (cmd >= 0xA0 && cmd < 0xC0) {                         /* CPU -> VRAM inside a packet */
        if (n < 3) return 0;
        int x = p[1] & 1023, y = (p[1] >> 16) & 511, w = p[2] & 0xFFFF, h = p[2] >> 16, i = 0;
        hd_flush();
        u16 (*to)[1024] = into(x);
        const u16 *s = (const u16 *)(p + 3); int avail = (n - 3) * 2;
        for (int j = 0; j < h; j++) for (int q = 0; q < w; q++, i++) if (i < avail) to[(y + j) & 511][(x + q) & 1023] = s[i];
        hd_sync(x, y, w, h); if (!f60_mid) tx_wrote(x, y, w, h, 1);
        return n;
    }
    if (cmd >= 0xC0 && cmd < 0xE0) return n;                 /* VRAM -> CPU: nothing to do */
    if (cmd >= 0xE7 || (cmd >= 0x03 && cmd < 0x1F)) return 1; /* E7-FF, 03-1E: the GPU ignores them (one word) */
    if (unknown_cmds++ < 20) port_printf("[gpu] unknown GP0 command %02x (frame %d)\n", cmd, port_frame);
    return 0;                                                 /* the rest of the packet is dropped, no state is touched */
}

#include "gpu_60.inc"
#include "gpu_pace.inc"

static void packet(const u32 *p, int n) {
    while (n > 0) {
        int used = gp0(p, n);
        if (used <= 0) break;
        if (port_fps60) f60_add(p, used);
        p += used; n -= used;
    }
}

/* ------------------------------------------------------------------ libgpu API */
int GetGraphType(void) { return 0; }          /* retail consoles: 1 MB VRAM GPU */
int GetGraphDebug(void) { return 0; }
int SetGraphDebug(int l) { return 0; }
int ResetGraph(int mode) { return 0; }
void SetDispMask(int m) { disp_mask = m; }
int DrawSync(int mode) { return 0; }
void *DrawSyncCallback(void *f) { return 0; }

/* DRAWENV: RECT clip; s16 ofs[2]; RECT tw; u16 tpage; u8 dtd, dfe, isbg, r0, g0, b0; DR_ENV dr_env */
void *PutDrawEnv(void *env) {
    u8 *e = env; RECT *clip = (RECT *)e, *tw = (RECT *)(e + 12); s16 *ofs = (s16 *)(e + 8);
    memcpy(cur_drawenv, env, sizeof cur_drawenv);
    gs.x1 = clip->x < 0 ? 0 : clip->x; gs.y1 = clip->y < 0 ? 0 : clip->y;
    gs.x2 = clip->x + clip->w - 1; gs.y2 = clip->y + clip->h - 1;
    if (gs.x2 > 1023) gs.x2 = 1023; if (gs.y2 > 511) gs.y2 = 511;
    gs.ox = ofs[0]; gs.oy = ofs[1];
    area_changed();
    gs.twmx = (-tw->w & 0xFF) >> 3; gs.twmy = (-tw->h & 0xFF) >> 3; gs.twox = (tw->x >> 3) & 31; gs.twoy = (tw->y >> 3) & 31;
    if (!tw->w) gs.twmx = 0; if (!tw->h) gs.twmy = 0;
    set_drawmode((*(u16 *)(e + 20) & 0x9FF) | (e[22] ? 0x200 : 0) | (e[23] ? 0x400 : 0));
    if (e[24]) {                                         /* isbg: clear the drawing area */
        u16 c = rgb24to15((u32)e[25] | ((u32)e[26] << 8) | ((u32)e[27] << 16));
        for (int y = gs.y1; y <= gs.y2; y++) for (int x = gs.x1; x <= gs.x2; x++) fbv[y][x] = c;
        hd_sync(gs.x1, gs.y1, gs.x2 + 1 - gs.x1, gs.y2 + 1 - gs.y1);
        if (ws) side_fill(gs.y1, gs.y2 + 1 - gs.y1, c);
    }
    f60_begin(env);
    return env;
}
void *GetDrawEnv(void *env) { memcpy(env, cur_drawenv, sizeof cur_drawenv); return env; }
void *PutDispEnv(void *env) {
    /* DISPENV: RECT disp (VRAM area), RECT screen (the TV window: 0 = the default 256 x 240), isinter, isrgb24 */
    static s16 last[6] = { -1 };
    s16 *d = (s16 *)env;
    if (d[2] != last[0] || d[3] != last[1] || d[4] != last[2] || d[5] != last[3] || d[6] != last[4] || d[7] != last[5]) {
        static int n;
        if (n++ < 16 || port_verbose)
            port_printf("[gpu] display %dx%d, screen %d,%d %dx%d, inter %d, 24-bit %d (frame %d)\n", d[2], d[3], d[4], d[5],
                        d[6], d[7], ((u8 *)env)[16], ((u8 *)env)[17], port_frame);
        for (int i = 0; i < 6; i++) last[i] = d[2 + i];
    }
    memcpy(cur_dispenv, env, sizeof cur_dispenv); return env;
}
void *GetDispEnv(void *env) { memcpy(env, cur_dispenv, sizeof cur_dispenv); return env; }

/* --patch-tex FILE (mods: button prompts, docs/PORT.md "Mods"): VRAM rects re-applied after every LoadImage that
   overlaps them, so a texture the game uploads (a font/HUD page) shows our pixels instead.  File: "TBTX", u32 count,
   then per entry u16 x, y, w, h (VRAM words) followed by w*h u16 words. */
const char *port_patch_tex_path;
static struct { u16 x, y, w, h; const u16 *data; } tex_patches[64];
static int n_tex_patches, tex_patch_loaded;
static u8 tex_patch_buf[256 * 1024];
static void tex_patch_load(void) {
    tex_patch_loaded = 1;
    int fd = port_open(port_patch_tex_path);
    if (fd < 0) { port_printf("[gpu] cannot open %s\n", port_patch_tex_path); return; }
    int n = port_read(fd, tex_patch_buf, sizeof tex_patch_buf);
    port_close(fd);
    if (n < 8 || tex_patch_buf[0] != 'T' || tex_patch_buf[1] != 'B' || tex_patch_buf[2] != 'T' || tex_patch_buf[3] != 'X') { port_printf("[gpu] %s: not a TBTX file\n", port_patch_tex_path); return; }
    u32 count = *(u32 *)(tex_patch_buf + 4), off = 8;
    for (u32 i = 0; i < count && n_tex_patches < 64; i++) {
        if (off + 8 > (u32)n) break;
        u16 *h = (u16 *)(tex_patch_buf + off);
        u32 bytes = (u32)h[2] * h[3] * 2;
        if (off + 8 + bytes > (u32)n) break;
        tex_patches[n_tex_patches].x = h[0]; tex_patches[n_tex_patches].y = h[1];
        tex_patches[n_tex_patches].w = h[2]; tex_patches[n_tex_patches].h = h[3];
        tex_patches[n_tex_patches].data = (const u16 *)(tex_patch_buf + off + 8);
        n_tex_patches++;
        off += 8 + bytes;
    }
    port_printf("[gpu] %s: %d texture patches\n", port_patch_tex_path, n_tex_patches);
}
static void tex_patch_apply(int x, int y, int w, int h) {
    if (!port_patch_tex_path) return;
    if (!tex_patch_loaded) tex_patch_load();
    for (int i = 0; i < n_tex_patches; i++) {
        int px = tex_patches[i].x, py = tex_patches[i].y, pw = tex_patches[i].w, ph = tex_patches[i].h;
        if (px >= x + w || px + pw <= x || py >= y + h || py + ph <= y) continue;
        const u16 *d = tex_patches[i].data;
        for (int j = 0; j < ph; j++) for (int k = 0; k < pw; k++) vram[(py + j) & 511][(px + k) & 1023] = *d++;
        hd_sync(px, py, pw, ph);
    }
}
/* the game passes some buffers as KUSEG addresses (masked with 0xFFFFFF): read them through KSEG0, always mapped */
#define KSEG0(p) ((void *)((u32)(p) - 0x10000u < 0x1F0000u || (port_ws_pad && PORT_IS_WS_PACKET((u32)(p))) ? (u32)(p) | 0x80000000u : (u32)(p)))
int LoadImage(RECT *r, u32 *p) {
    u16 *s = (u16 *)KSEG0(p);
    for (int j = 0; j < r->h; j++) for (int i = 0; i < r->w; i++) vram[(r->y + j) & 511][(r->x + i) & 1023] = *s++;
    hd_sync(r->x, r->y, r->w, r->h); f60_wrote(r->x, r->y, r->w, r->h); tx_wrote(r->x, r->y, r->w, r->h, 1);
    tex_patch_apply(r->x, r->y, r->w, r->h);
    if (port_ws_pad && r->x == 0 && r->w >= 320) side_fill(r->y, r->h, 0);
    return 0;
}
int StoreImage(RECT *r, u32 *p) {
    u16 *d = (u16 *)KSEG0(p);
    for (int j = 0; j < r->h; j++) for (int i = 0; i < r->w; i++) *d++ = vram[(r->y + j) & 511][(r->x + i) & 1023];
    return 0;
}
/* libgpu LoadClut / LoadClut2: upload a 256- / 16-entry CLUT row and return its CLUT id (GetClut) */
u16 LoadClut(u32 *clut, int x, int y) {
    RECT r; r.x = x; r.y = y; r.w = 256; r.h = 1;
    LoadImage(&r, clut);
    return (u16)((y << 6) | ((x >> 4) & 0x3F));
}
u16 LoadClut2(u32 *clut, int x, int y) {
    RECT r; r.x = x; r.y = y; r.w = 16; r.h = 1;
    LoadImage(&r, clut);
    return (u16)((y << 6) | ((x >> 4) & 0x3F));
}
int MoveImage(RECT *r, int x, int y) {
    for (int j = 0; j < r->h; j++) for (int i = 0; i < r->w; i++)
        vram[(y + j) & 511][(x + i) & 1023] = vram[(r->y + j) & 511][(r->x + i) & 1023];
    side_copy(r->x, r->y, x, y, r->w, r->h); hd_copy(r->x, r->y, x, y, r->w, r->h); f60_wrote(x, y, r->w, r->h); tx_wrote(x, y, r->w, r->h, r->x >= 320);
    return 0;
}
int ClearImage(RECT *r, u8 R, u8 G, u8 B) {
    u16 c = (R >> 3) | ((G >> 3) << 5) | ((B >> 3) << 10);
    for (int j = 0; j < r->h; j++) for (int i = 0; i < r->w; i++) vram[(r->y + j) & 511][(r->x + i) & 1023] = c;
    hd_sync(r->x, r->y, r->w, r->h); f60_wrote(r->x, r->y, r->w, r->h); tx_wrote(r->x, r->y, r->w, r->h, 0);
    if (port_ws_pad && r->x == 0 && r->w >= 320) side_fill(r->y, r->h, c);
    return 0;
}
int ClearImage2(RECT *r, u8 R, u8 G, u8 B) { return ClearImage(r, R, G, B); }
u32 *ClearOTagR(u32 *ot, int n) {
    ot = KSEG0(ot);
    for (int i = n - 1; i > 0; i--) ot[i] = (u32)&ot[i - 1] & 0xFFFFFF;
    ot[0] = 0xFFFFFF;
    return ot;
}
u32 *ClearOTag(u32 *ot, int n) {
    ot = KSEG0(ot);
    for (int i = 0; i < n - 1; i++) ot[i] = (u32)&ot[i + 1] & 0xFFFFFF;
    ot[n - 1] = 0xFFFFFF;
    return ot;
}
u32 port_packet_peak;
int port_dump_packets;   /* --dump-packets FRAME: print every GP0 packet drawn in that vblank */
/* GPU DMA linked-list walk: every node is (len << 24 | next), followed by len GP0 words */
void DrawOTag(u32 *ot) {
    u32 *p = KSEG0(ot); int n = 0;
    gpu_lists++;
    {   /* what the frame used of its half of the game's packet buffer (2 x 0x14000 at 0x800BFE68; no code checks it) */
        u32 c = *(u32 *)port_va_packet_cell & 0xFFFFFF, b = port_va_packets & 0xFFFFFF, n = c < b ? 0 : (c - b) % 0x14000;
        if (port_ws_pad) n = c < 0x800000 ? 0 : (c - 0x800000) % PORT_WS_PACKETS_HALF;
        if (n > port_packet_peak && n < PORT_WS_PACKETS_HALF) port_packet_peak = n;
    }
    while (n < 200000) {
        u32 tag = *p, next = tag & 0xFFFFFF, len = tag >> 24 & 0x7F;   /* 0x80: a KSEG0 link (mips_interp.c kcell) */
        n++;
        if (len) {
            if (port_dump_packets && port_frame == port_dump_packets) {
                port_printf("PK@%08x", (u32)p);
                for (u32 k = 1; k <= len; k++) port_printf(" %08x", p[k]);
                port_printf("\n");
            }
            packet(p + 1, len);
        }
        if (next == 0xFFFFFF) break;
        p = (u32 *)(0x80000000u | next);
    }
    gpu_prims += n;
    hd_flush();
    if (port_verbose > 1) port_printf("[port] DrawOTag %p: %d packets\n", ot, n);
}
void DrawOTagEnv(u32 *ot, void *env) { PutDrawEnv(env); DrawOTag(ot); }
void DrawPrim(void *p) { u32 *w = KSEG0(p); if (w[0] >> 24) packet(w + 1, w[0] >> 24); hd_flush(); }

/* libgpu helpers that are not in LIB_KEEP (their Psy-Q C ports clash with the shared headers) */
u32 get_mode(int dfe, int dtd, u16 tpage) {
    return 0xE1000000u | (dtd ? 0x200 : 0) | (dfe ? 0x400 : 0) | (tpage & 0x9FF);
}
u32 get_cs(s16 x, s16 y) { x = x < 0 ? 0 : x > 1023 ? 1023 : x; y = y < 0 ? 0 : y > 1023 ? 1023 : y; return 0xE3000000u | ((y & 0x3FF) << 10) | (x & 0x3FF); }
u32 get_ce(s16 x, s16 y) { x = x < 0 ? 0 : x > 1023 ? 1023 : x; y = y < 0 ? 0 : y > 1023 ? 1023 : y; return 0xE4000000u | ((y & 0x3FF) << 10) | (x & 0x3FF); }
u32 get_ofs(s16 x, s16 y) { return 0xE5000000u | ((y & 0x7FF) << 11) | (x & 0x7FF); }
u32 get_tw(RECT *r) {
    if (!r) return 0;
    u32 a = (-r->w & 0xFF) >> 3, b = (-r->h & 0xFF) >> 3, c = (r->x >> 3) & 0x1F, d = (r->y >> 3) & 0x1F;
    return 0xE2000000u | (d << 15) | (c << 10) | (b << 5) | a;
}
typedef struct { u32 tag; u32 code[2]; } DR_MODE;
void SetDrawMode(DR_MODE *p, int dfe, int dtd, int tpage, RECT *tw) {
    p = KSEG0(p);
    p->tag = (p->tag & 0xFFFFFF) | (2u << 24);
    p->code[0] = get_mode(dfe, dtd, tpage);
    p->code[1] = get_tw(tw);
}
typedef struct { u32 tag; u32 code[1]; } DR_AREA;
/* SetDrawArea: E3 (top left) and E4 (bottom right) as the retail code (src/main/psyq/libgpu/SetDrawArea.c); the shim
   wrote only E3 and left the second word stale, so the drawing area's bottom right was never set by the game's
   DR_AREA packets (a stale word such as 0x05202020 is a GP0 no-op): HUD and effect clipping went wrong */
typedef struct { u32 tag; u32 code[2]; } DR_AREA2;
void SetDrawArea(DR_AREA *p0, RECT *r) {
    DR_AREA2 *p = KSEG0(p0);
    p->tag = (p->tag & 0xFFFFFF) | (2u << 24);
    p->code[0] = get_cs(r->x, r->y);
    p->code[1] = get_ce((s16)((u16)r->x + (u16)r->w - 1), (s16)((u16)r->y + (u16)r->h - 1));
}
/* T2's names (config/symbol_addrs_main.txt) of the libgpu encoders: without these the retail callers (SetDrawEnv
   runs as retail code) would reach logged stubs returning 0 */
u32 f_EncodeGpuDrawAreaTopLeftCommand(s16 x, s16 y) { return get_cs(x, y); }
u32 f_EncodeGpuDrawAreaBottomRightCommand(s16 x, s16 y) { return get_ce(x, y); }
u32 func_80082220(int dfe, int dtd, u16 tpage) { return get_mode(dfe, dtd, tpage); }
u32 func_80082370(s16 x, s16 y) { return get_ofs(x, y); }
u32 func_8008238C(RECT *r) { return get_tw(KSEG0(r)); }
void SetDrawOffset(DR_AREA *p, u16 *ofs) { p = KSEG0(p); p->tag = (p->tag & 0xFFFFFF) | (1u << 24); p->code[0] = get_ofs(ofs[0], ofs[1]); }
void SetTexWindow(DR_AREA *p, RECT *tw) { p = KSEG0(p); p->tag = (p->tag & 0xFFFFFF) | (1u << 24); p->code[0] = get_tw(tw); }

/* ------------------------------------------------------------------ display + PNG frame dumps */
const char *port_dump_dir;
int port_dump_every = 10;
int port_dump_vram;

static u32 crc_tab[256];
static u32 crc32(u32 c, const u8 *p, int n) {
    if (!crc_tab[1]) for (u32 i = 0; i < 256; i++) { u32 k = i; for (int j = 0; j < 8; j++) k = k & 1 ? 0xEDB88320u ^ (k >> 1) : k >> 1; crc_tab[i] = k; }
    c = ~c; while (n--) c = crc_tab[(c ^ *p++) & 255] ^ (c >> 8); return ~c;
}
static void be32(u8 *p, u32 v) { p[0] = v >> 24; p[1] = v >> 16; p[2] = v >> 8; p[3] = v; }
static void chunk(int fd, const char *type, const u8 *data, u32 n) {
    u8 h[8]; be32(h, n); memcpy(h + 4, type, 4);
    port_write(fd, h, 8);
    u32 c = crc32(0, h + 4, 4);
    if (n) { port_write(fd, data, n); c = crc32(c, data, n); }
    be32(h, c); port_write(fd, h, 4);
}
/* RGB8 PNG with stored (uncompressed) deflate blocks: no zlib needed */
#define FRAME_W (1024 + 4 * PORT_WS_MAX)      /* the widest frame: 640 columns with their sides */
#define HD_FRAME ((320 + 2 * PORT_WS_MAX) * HD_MAX * 256 * HD_MAX * 3)     /* bytes of the largest --internal-res frame */
#define FRAME_BYTES (HD_FRAME > FRAME_W * 512 * 3 ? HD_FRAME : FRAME_W * 512 * 3)
static u8 png_buf[FRAME_BYTES + 131072];
static u8 raw_rows[FRAME_BYTES + 2048];
static int write_png(const char *path, const u8 *rgb, int w, int h) {
    int fd = port_create(path);
    if (fd < 0) return -1;
    static const u8 sig[8] = { 137, 'P', 'N', 'G', 13, 10, 26, 10 };
    port_write(fd, sig, 8);
    u8 ihdr[13]; be32(ihdr, w); be32(ihdr + 4, h); ihdr[8] = 8; ihdr[9] = 2; ihdr[10] = ihdr[11] = ihdr[12] = 0;
    chunk(fd, "IHDR", ihdr, 13);
    int stride = w * 3 + 1, total = stride * h;
    for (int y = 0; y < h; y++) { raw_rows[y * stride] = 0; memcpy(raw_rows + y * stride + 1, rgb + y * w * 3, w * 3); }
    u8 *o = png_buf; *o++ = 0x78; *o++ = 0x01;
    u32 a = 1, b = 0;
    for (int i = 0; i < total; i++) { a = (a + raw_rows[i]) % 65521; b = (b + a) % 65521; }
    for (int off = 0; off < total || off == 0;) {
        int n = total - off > 65535 ? 65535 : total - off;
        *o++ = off + n >= total; *o++ = n & 255; *o++ = n >> 8; *o++ = ~n & 255; *o++ = (~n >> 8) & 255;
        memcpy(o, raw_rows + off, n); o += n; off += n;
        if (!n) break;
    }
    be32(o, (b << 16) | a); o += 4;
    chunk(fd, "IDAT", png_buf, (u32)(o - png_buf));
    chunk(fd, "IEND", 0, 0);
    port_close(fd);
    return 0;
}
static u8 frame_rgb[FRAME_BYTES];
/* converts the displayed area (DISPENV.disp, 15-bit or 24-bit mode) to RGB8; returns its size */
int port_gpu_frame(u8 *rgb, int *w, int *h) {
    RECT *d = (RECT *)cur_dispenv;
    int rgb24 = cur_dispenv[0x11];
    int W = d->w > 0 ? d->w : 320, H = d->h > 0 ? d->h : 240;
    if (W > 1024) W = 1024; if (H > 512) H = 512;
    /* --widescreen: the side columns; black ones, as wide as the shape needs, beside a picture of another width */
    int pad = port_ws_pad * W / 320, sides = pad && W == 320 && d->x == 0 && !rgb24, F = W + 2 * pad;
    for (int y = 0; y < H; y++) for (int x = -pad; x < W + pad; x++) {
        u8 *o = rgb + (y * F + x + pad) * 3;
        if (x < 0 || x >= W) {
            u16 c = sides && disp_mask ? *side_at(x, d->y + y) : 0;
            o[0] = (c & 31) << 3 | (c & 31) >> 2; o[1] = ((c >> 5) & 31) << 3 | ((c >> 5) & 31) >> 2;
            o[2] = ((c >> 10) & 31) << 3 | ((c >> 10) & 31) >> 2;
            continue;
        }
        if (!disp_mask) { o[0] = o[1] = o[2] = 0; continue; }
        if (rgb24) {
            const u8 *row = (const u8 *)&vram[(d->y + y) & 511][0];
            int bx = (d->x * 2 + x * 3) & 2047;
            o[0] = row[bx]; o[1] = row[(bx + 1) & 2047]; o[2] = row[(bx + 2) & 2047];
        } else {
            u16 c = fbv[(d->y + y) & 511][(d->x + x) & 1023];
            o[0] = (c & 31) << 3 | (c & 31) >> 2; o[1] = ((c >> 5) & 31) << 3 | ((c >> 5) & 31) >> 2;
            o[2] = ((c >> 10) & 31) << 3 | ((c >> 10) & 31) >> 2;
        }
    }
    *w = F; *h = H;
    return 0;
}
static void path_for(char *buf, const char *kind) {
    char num[16]; int f = port_frame, i = 0;
    for (int k = 0; k < 6; k++) { num[5 - k] = '0' + f % 10; f /= 10; } num[6] = 0;
    for (const char *s = port_dump_dir; *s; s++) buf[i++] = *s;
    buf[i++] = '/';
    for (const char *s = kind; *s; s++) buf[i++] = *s;
    for (int k = 0; num[k]; k++) buf[i++] = num[k];
    buf[i++] = '.'; buf[i++] = 'p'; buf[i++] = 'n'; buf[i++] = 'g'; buf[i] = 0;
}
/* --pipe-frames PATH: every vblank, the displayed frame as raw RGB24 on a fixed 320x256 canvas (wider modes are
   halved, the rest is cropped / padded), for a live view without a GUI toolkit in this binary:
     mkfifo /tmp/tombi.rgb && ffplay -f rawvideo -pixel_format rgb24 -video_size 320x256 -framerate 50 /tmp/tombi.rgb &
     build/port/tombi --realtime --pipe-frames /tmp/tombi.rgb */
const char *port_pipe_path;
static int pipe_fd = -1;
static u8 pipe_rgb[320 * 256 * 3];
void port_pipe_video_open(void) {          /* also called before the audio pipe is opened (FIFO open order) */
    if (port_pipe_path && pipe_fd < 0) {
        pipe_fd = port_open_pipe(port_pipe_path);
        if (pipe_fd < 0) { port_printf("[gpu] cannot open %s\n", port_pipe_path); port_pipe_path = 0; }
    }
}
static void pipe_frame(void) {
    int w, h;
    if (pipe_fd < 0) {
        pipe_fd = port_open_pipe(port_pipe_path);
        if (pipe_fd < 0) { port_printf("[gpu] cannot open %s\n", port_pipe_path); port_pipe_path = 0; return; }
    }
    port_gpu_frame(frame_rgb, &w, &h);
    int step = w >= 512 ? 2 : 1;
    for (int y = 0; y < 256; y++) for (int x = 0; x < 320; x++) {
        u8 *o = pipe_rgb + (y * 320 + x) * 3;
        int sx = x * step;
        if (y < h && sx < w) { const u8 *i = frame_rgb + (y * w + sx) * 3; o[0] = i[0]; o[1] = i[1]; o[2] = i[2]; }
        else o[0] = o[1] = o[2] = 0;
    }
    if (port_write(pipe_fd, pipe_rgb, sizeof pipe_rgb) != (int)sizeof pipe_rgb) {
        port_printf("[gpu] frame pipe closed\n"); port_pipe_path = 0;
    }
}
/* The TV window (DISPENV.screen): Tomba! 2 sets screen 0,8 256x224 on a 320x240 display, so a television shows
   the display's first 224 lines 8 lines down, between black borders, and never its last 16 lines (the cutscene
   letterbox has the old picture under it there).  The window and --dump-tv frames are made that way: 240 lines,
   rows [screen.y, screen.y + screen.h) = the display's lines from 0, black outside (screen.h 0 = 240).  The plain
   --dump-frames dumps stay the whole DISPENV area (what tools/emu_compare.py compares). */
int port_dump_tv;
static u8 tv_rgb[FRAME_BYTES];
static const u8 *tv_frame(const u8 *rgb, int w, int h, int n) {     /* n: the frame's --internal-res */
    s16 *d = (s16 *)cur_dispenv;
    int sy = d[5], sh = d[7] ? d[7] : 240;
    if (port_version == PORT_VERSION_ES) sy -= 16;       /* PAL: a television starts 16 lines further down, screen 0,16 256x256 fills it */
    if (sy < 0) sy = 0;
    sy *= n; sh *= n;
    if (sy == 0 && sh >= h) return rgb;
    for (int y = 0; y < h; y++) {
        u8 *o = tv_rgb + y * w * 3;
        int src = y - sy;
        if (src >= 0 && src < sh && src < h) memcpy(o, rgb + src * w * 3, w * 3);
        else for (int i = 0; i < w * 3; i++) o[i] = 0;
    }
    return tv_rgb;
}
static int window_fd = -1;
void port_pipe_video_fd(int fd) { window_fd = fd; }
void port_gpu_fds_get(int *win, int *pipe) { *win = window_fd; *pipe = pipe_fd; }   /* save states keep this run's fds */
void port_gpu_fds_set(int win, int pipe) { window_fd = win; pipe_fd = pipe; }
/* --debug-menu: the overlay drawn into the RGB copy of the displayed frame (runtime/debugmenu.c) */
extern int port_debug_menu;
extern void port_debug_draw(u8 *rgb, int w, int h, int n);
/* the picture in between is converted like any other, from its own memory and place */
static int f60_y0;
static void f60_look(int on, int y) {
    s16 *d = (s16 *)cur_dispenv;
    if (on) { f60_y0 = d[1]; d[1] = y; fbv = f60_vram; fbs = f60_side; hdp = f60_hd; }
    else { d[1] = f60_y0; fbv = vram; fbs = side; hdp = hd; }
}
void port_gpu_vblank(void) {
    if (tx_on) tx_vblank();
    static int was_mid;
    int mid_y = 0, mid = f60_ready(&mid_y);
    if (port_pipe_path) pipe_frame();
    if (window_fd >= 0) {
        extern void port_window_frame(const u8 *rgb, int w, int h);
        int w, h;
        int same = hd_unchanged() && mid == was_mid;
        was_mid = mid;
        if (!port_debug_menu && same) { port_window_frame(0, 0, 0); goto shown; }
        if (mid) f60_look(1, mid_y);
        int n = hd_frame(frame_rgb, &w, &h) ? HN : 1;
        if (n == 1) port_gpu_frame(frame_rgb, &w, &h);
        if (mid) f60_look(0, 0);
        if (port_debug_menu) port_debug_draw(frame_rgb, w, h, n);
        port_window_frame(tv_frame(frame_rgb, w, h, n), w, h);
    }
shown:
    if (!port_dump_dir || port_dump_every <= 0 || port_frame % port_dump_every) return;
    port_mkdir(port_dump_dir);       /* every time (cheap): a "made" flag would be restored by --load */
    char path[512]; int w, h;
    port_gpu_frame(frame_rgb, &w, &h);
    if (port_debug_menu && window_fd < 0) port_debug_draw(frame_rgb, w, h, 1);
    path_for(path, "frame_");
    if (write_png(path, port_dump_tv ? tv_frame(frame_rgb, w, h, 1) : frame_rgb, w, h)) port_printf("[gpu] cannot write %s\n", path);
    if (hd_frame(frame_rgb, &w, &h)) {        /* --internal-res: the same frame as the window gets it, beside the plain one */
        path_for(path, "hd_");
        write_png(path, frame_rgb, w, h);
    }
    if (mid) {                                /* --fps60: what the window shows at this vblank */
        f60_look(1, mid_y);
        if (!hd_frame(frame_rgb, &w, &h)) port_gpu_frame(frame_rgb, &w, &h);
        f60_look(0, 0);
        path_for(path, "mid_");
        write_png(path, frame_rgb, w, h);
    }
    if (port_dump_vram) {
        for (int y = 0; y < 512; y++) for (int x = 0; x < 1024; x++) {
            u16 c = vram[y][x]; u8 *o = frame_rgb + (y * 1024 + x) * 3;
            o[0] = (c & 31) << 3; o[1] = ((c >> 5) & 31) << 3; o[2] = ((c >> 10) & 31) << 3;
        }
        path_for(path, "vram_");
        write_png(path, frame_rgb, 1024, 512);
    }
}

/* Psy-Q 4.4 names of the same calls (Tomba! 2's library) */
int LoadImage2(RECT *r, u32 *p) { return LoadImage(r, p); }
int StoreImage2(RECT *r, u32 *p) { return StoreImage(r, p); }
int MoveImage2(RECT *r, int x, int y) { return MoveImage(r, x, y); }
void DrawOTag2(u32 *ot) { DrawOTag(ot); }
int SetGraphQueue(int m) { return 0; }
void *GetODE(void) { return 0; }
void _GPU_ResetCallback(void) {}
int GPU_cw(u32 w) { u32 c = w; packet(&c, 1); hd_flush(); return 0; }

/* --rewind-mb (runtime/rewind.c) */
void port_gpu_rw(void) {
    PORT_RW(gs); PORT_RW(ws); PORT_RW(cx1); PORT_RW(cx2); PORT_RW(tp_x); PORT_RW(tp_y); PORT_RW(tp_depth); PORT_RW(clut_x); PORT_RW(clut_y);
    PORT_RW(cur_drawenv); PORT_RW(cur_dispenv); PORT_RW(disp_mask);
    port_rw_add(vram, sizeof vram, PORT_RW_VRAM, 0);
    if (tx_on) { PORT_RW(tx_up); PORT_RW(tx_nup); }
    if (port_ws_pad) port_rw_add(side, sizeof side, PORT_RW_VRAM, 1);
}
/* bytes [off, off + n) of VRAM / the side columns are another moment's: the --internal-res buffer follows (it keeps no
   history of its own, so the picture is the console's until the game draws it again) */
void port_gpu_rw_restored(int s, u32 off, u32 n) {
    f60_drop(); tx_epoch++;
    if (s) { hd_sync_side(off / sizeof side[0], (off + n - 1) / sizeof side[0] - off / sizeof side[0] + 1); return; }
    hd_sync(off / 2 % 1024, off / 2048, n / 2, 1);
}
