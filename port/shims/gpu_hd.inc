/* --internal-res N (docs/PORT.md 0.2.3), part of gpu.c: the two frame buffers (VRAM x 0..319 and, with --widescreen,
 * their side columns) kept a second time at N x N pixels per VRAM pixel.  Everything drawn into them is drawn here too,
 * at the finer grid: polygons get their edges and texture steps at N x, sprites and lines are the same pixels N times
 * larger.  VRAM itself stays the console's, pixel for pixel: textures, CLUTs, read-backs and the plain frame dumps come
 * from it, and what the game puts there without drawing (LoadImage, a copy from elsewhere) is taken over enlarged.
 * The idea of a separate target with 1x texture reads is Tombi-Decomp's --internal-res (OpenGL there). */
#define HD_MAX 4
int port_internal_res = 1;
static u16 hd[(320 + 2 * PORT_WS_MAX) * HD_MAX * 512 * HD_MAX];
static u16 f60_hd[sizeof hd / 2], *hdp = hd;          /* --fps60 (gpu_60.inc) draws its pictures into the second one */
#define HN port_internal_res
#define HD_STRIDE ((320 + 2 * port_ws_pad) * HN)
static inline u16 *hd_row(int Y) { return hdp + Y * HD_STRIDE + port_ws_pad * HN; }    /* [x * N]: VRAM column x, -port_ws_pad.. */

/* the VRAM rows written since the last frame went to the window: the game shows each picture for two vblanks or more,
   and an unchanged one of this size is not worth converting and sending again */
static int hd_lo, hd_hi = 512;
static void hd_wrote(int y0, int y1) { if (y0 < hd_lo) hd_lo = y0; if (y1 > hd_hi) hd_hi = y1; }

static void hd_block(int x, int y, u16 c) {
    for (int j = 0; j < HN; j++) { u16 *d = hd_row(y * HN + j) + x * HN; for (int i = 0; i < HN; i++) d[i] = c; }
}
/* VRAM (or the side columns) was written without drawing: take it over */
static void hd_sync(int x, int y, int w, int h) {
    if (HN == 1 || (x >= 320 && x + w <= 1024)) return;
    if (y + h > 512) hd_wrote(0, 512); else hd_wrote(y, y + h);
    for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) {
        int px = (x + i) & 1023, py = (y + j) & 511;
        if (px < 320) hd_block(px, py, fbv[py][px]);
    }
}
static void hd_sync_side(int y, int h) {
    if (HN == 1) return;
    if (y + h > 512) hd_wrote(0, 512); else hd_wrote(y, y + h);
    for (int j = 0; j < h; j++) for (int i = 0; i < port_ws_pad; i++) {
        int py = (y + j) & 511;
        hd_block(-1 - i, py, *side_at(-1 - i, py)); hd_block(320 + i, py, *side_at(320 + i, py));
    }
}
/* a copy inside VRAM, already done there */
static void hd_copy(int sx, int sy, int dx, int dy, int w, int h) {
    if (HN == 1 || dx >= 320) return;
    if (sx + w > 320 || dx + w > 320 || sy + h > 512 || dy + h > 512) { hd_sync(dx, dy, w, h); return; }
    hd_wrote(dy, dy + h);
    int sides = port_ws_pad && !sx && !dx && w == 320, pad = sides ? port_ws_pad * HN : 0;
    for (int J = 0; J < h * HN; J++)
        memcpy(hd_row(dy * HN + J) + dx * HN - pad, hd_row(sy * HN + J) + sx * HN - pad, (w * HN + 2 * pad) * 2);
}

/* the drawing area in this buffer; 0: it lies elsewhere in VRAM */
static int hd_clip(int *x1, int *y1, int *x2, int *y2) {
    if (HN == 1 || gs.x1 > 319) return 0;
    hd_wrote(gs.y1, gs.y2 + 1);
    int r = !ws && cx2 > 319 ? 319 : cx2;
    *x1 = cx1 * HN; *x2 = r * HN + HN - 1; *y1 = gs.y1 * HN; *y2 = gs.y2 * HN + HN - 1;
    return *x1 <= *x2 && *y1 <= *y2;
}
static inline void hd_put(u16 *d, u16 c, int semi) {
    if (gs.check_mask && (*d & 0x8000)) return;
    if (semi) c = blend(*d, c, gs.abr);
    *d = c | (gs.set_mask ? 0x8000 : 0);
}
static int hd_fix(float f) { return (int)((f > 30000 ? 30000 : f < -30000 ? -30000 : f) * 65536.0f); }
static inline int hd_lim(u32 v, int lo, int hi) { int i = (s32)v >> 16; return i < lo ? lo : i > hi ? hi : i; }
static int hd_div(int a, int b) { int q = a / b; return q * b > a ? q - 1 : q; }      /* floor, b > 0 */

/* a colour channel lit as modulate() does, and one row's textured pixels: one copy of the loop per texture depth and
   kind of light, because this is where the time goes */
static u8 hd_lit[256][32];
typedef struct {
    u32 val[5], step[5]; int min[5], max[5];      /* r g b u v */
    int mu, ou, mv, ov, semi;                     /* the texture window */
    const u8 *lr, *lg, *lb;
} HdSpan;
static inline __attribute__((always_inline)) void hd_textured(HdSpan *q, u16 *d, u16 *end, int depth, int light, int simple, int in) {
    u32 u = q->val[3], v = q->val[4], us = q->step[3], vs = q->step[4], r = q->val[0], g = q->val[1], b = q->val[2];
    const u8 *lr = q->lr, *lg = q->lg, *lb = q->lb;
    const u16 *clut = &vram[clut_y][clut_x], *page = &vram[tp_y][tp_x];      /* 256 rows of a page never leave VRAM */
    #define LIM(v, k) (in ? (int)((v) >> 16) : hd_lim(v, q->min[k], q->max[k]))
    const int set = gs.set_mask ? 0x8000 : 0;
    for (; d <= end; d++, u += us, v += vs) {
        int U = (LIM(u, 3) & q->mu) | q->ou, V = (LIM(v, 4) & q->mv) | q->ov;
        const u16 *row = page + V * 1024;
        u32 t = depth == 0 ? clut[(row[U >> 2] >> ((U & 3) * 4)) & 15]
              : depth == 1 ? vram[clut_y][(clut_x + ((vram[tp_y + V][(tp_x + (U >> 1)) & 1023] >> ((U & 1) * 8)) & 255)) & 1023]
              : vram[tp_y + V][(tp_x + U) & 1023];
        if (light == 2) {
            lr = hd_lit[LIM(r, 0)]; lg = hd_lit[LIM(g, 1)]; lb = hd_lit[LIM(b, 2)];
            r += q->step[0]; g += q->step[1]; b += q->step[2];
        }
        if (!t) continue;
        if (light) t = lr[t & 31] | lg[(t >> 5) & 31] << 5 | lb[(t >> 10) & 31] << 10 | (t & 0x8000);
        if (simple) *d = t | set; else hd_put(d, t, q->semi && (t & 0x8000));
    }
    #undef LIM
}
static void hd_span(HdSpan *q, u16 *d, u16 *end, int light) {
    #define KIND(D, L) case D * 3 + L: if (simple && in) hd_textured(q, d, end, D, L, 1, 1); \
                                    else if (simple) hd_textured(q, d, end, D, L, 1, 0); else hd_textured(q, d, end, D, L, 0, 0); break;
    int simple = !q->semi && !gs.check_mask, in = 1;
    for (int k = light == 2 ? 0 : 3; k < 5 && in; k++) {          /* both ends within the corners' values: so is all between */
        s32 a = q->val[k], b = a + (s32)q->step[k] * (int)(end - d);
        in = (a >> 16) >= q->min[k] && (a >> 16) <= q->max[k] && (b >> 16) >= q->min[k] && (b >> 16) <= q->max[k]
          && (s32)q->step[k] < 0x1000000 && (s32)q->step[k] > -0x1000000;
    }
    switch (tp_depth * 3 + light) { KIND(0, 0) KIND(0, 1) KIND(0, 2) KIND(1, 0) KIND(1, 1) KIND(1, 2) KIND(2, 0) KIND(2, 1) KIND(2, 2) }
    #undef KIND
}
static void hd_span_init(HdSpan *q, int r, int g, int b, int semi) {
    if (!hd_lit[255][31]) for (int l = 0; l < 256; l++) for (int c = 0; c < 32; c++) hd_lit[l][c] = (c * l) >> 7 > 31 ? 31 : (c * l) >> 7;
    q->mu = 255 & ~(gs.twmx * 8); q->ou = (gs.twox & gs.twmx) * 8; q->mv = 255 & ~(gs.twmy * 8); q->ov = (gs.twoy & gs.twmy) * 8;
    q->semi = semi; q->lr = hd_lit[r & 255]; q->lg = hd_lit[g & 255]; q->lb = hd_lit[b & 255];
}

/* the vertices as tri() ordered them (positive area); its fill rule at N x the coordinates */
static void hd_tri(const Vtx *a, const Vtx *b, const Vtx *c, float inv, int shade, int tex, int semi, int raw) {
    int X1, Y1, X2, Y2, n = HN;
    if (!hd_clip(&X1, &Y1, &X2, &Y2)) return;
    int lo = a->y, hi = a->y;
    if (b->y < lo) lo = b->y; if (b->y > hi) hi = b->y; if (c->y < lo) lo = c->y; if (c->y > hi) hi = c->y;
    hi = hi * n + (a->hy | b->hy | c->hy ? n / 2 : 0);
    if (lo * n > Y1) Y1 = lo * n; if (hi < Y2) Y2 = hi;
    /* values (r g b u v): start, steps per pixel in 16.16, and the range the corners span: a value is taken at the
       middle of its VRAM pixel, so that a sprite drawn 1:1 shows whole texels, and never leaves the polygon's own
       part of the texture page */
    int av[5] = { a->r, a->g, a->b, a->u, a->v }, bv[5] = { b->r, b->g, b->b, b->u, b->v }, cv[5] = { c->r, c->g, c->b, c->u, c->v };
    float dx[5], dy[5]; HdSpan q;
    int *min = q.min, *max = q.max; u32 *step = q.step, *val = q.val;
    if (tex) hd_span_init(&q, a->r, a->g, a->b, semi);
    val[0] = val[1] = val[2] = 0;
    int k0 = shade ? 0 : 3, k1 = tex ? 5 : 3;
    for (int k = k0; k < k1; k++) {
        dx[k] = ((float)(bv[k] - av[k]) * (c->y - a->y) - (float)(cv[k] - av[k]) * (b->y - a->y)) * inv;
        dy[k] = ((float)(cv[k] - av[k]) * (b->x - a->x) - (float)(bv[k] - av[k]) * (c->x - a->x)) * inv;
        min[k] = max[k] = av[k];
        if (bv[k] < min[k]) min[k] = bv[k]; if (bv[k] > max[k]) max[k] = bv[k];
        if (cv[k] < min[k]) min[k] = cv[k]; if (cv[k] > max[k]) max[k] = cv[k];
        step[k] = (u32)hd_fix(dx[k] / n);
    }
    /* the corners at N x (half VRAM pixels only from gpu_60.inc) */
    const int ax = a->x * n + a->hx * n / 2, ay = a->y * n + a->hy * n / 2, bx = b->x * n + b->hx * n / 2, by = b->y * n + b->hy * n / 2,
              cx = c->x * n + c->hx * n / 2, cy = c->y * n + c->hy * n / 2;
    const int E[3][4] = { { bx, by, cx, cy }, { cx, cy, ax, ay }, { ax, ay, bx, by } };
    u16 flat = rgb24to15((u32)a->r | ((u32)a->g << 8) | ((u32)a->b << 16));
    float mid = (n - 1) * 0.5f;
    for (int Y = Y1; Y <= Y2; Y++) {
        int l = X1, r = X2;
        for (int k = 0; k < 3; k++) {
            int ex = E[k][2] - E[k][0], ey = E[k][3] - E[k][1];
            int e = ex * (Y - E[k][1]) + ey * E[k][0] - (ey < 0 || (ey == 0 && ex > 0) ? 0 : 1);   /* e - ey * X >= 0 */
            if (ey > 0) { int q = hd_div(e, ey); if (q < r) r = q; }
            else if (ey < 0) { int q = -hd_div(e, -ey); if (q > l) l = q; }
            else if (e < 0) r = l - 1;
        }
        if (l > r) continue;
        float fx = (l - mid) / n - (a->x + a->hx * 0.5f), fy = (Y - mid) / n - (a->y + a->hy * 0.5f);
        for (int k = k0; k < k1; k++) val[k] = (u32)hd_fix(av[k] + dx[k] * fx + dy[k] * fy + 0.5f);
        u16 *d = hd_row(Y) + l, *end = hd_row(Y) + r;
        if (!tex && !shade) { for (; d <= end; d++) hd_put(d, flat, semi); continue; }
        if (tex) { hd_span(&q, d, end, raw ? 0 : shade ? 2 : 1); continue; }
        for (; d <= end; d++) {
            u32 R = hd_lim(val[0], min[0], max[0]), G = hd_lim(val[1], min[1], max[1]), B = hd_lim(val[2], min[2], max[2]);
            val[0] += step[0]; val[1] += step[1]; val[2] += step[2];
            hd_put(d, rgb24to15(R | G << 8 | B << 16), semi);
        }
    }
}
/* one VRAM pixel of a line */
static void hd_plot(int x, int y, u16 c, int semi) {
    if (HN == 1 || x < (ws ? cx1 : 0) || x > (ws ? cx2 : 319)) return;
    hd_wrote(y, y + 1);
    for (int j = 0; j < HN; j++) { u16 *d = hd_row(y * HN + j) + x * HN; for (int i = 0; i < HN; i++) hd_put(d + i, c, semi); }
}

/* a box or a sprite: rect()'s pixels, one source row at a time */
static void hd_rect(int x0, int y0, int w, int h, u16 flat, int r, int g, int b, int tex, int u0, int v0, int semi, int raw) {
    int X1, Y1, X2, Y2;
    if (!hd_clip(&X1, &Y1, &X2, &Y2)) return;
    int x1 = X1 / HN, x2 = (X2 + 1) / HN - 1;      /* X1 is a multiple of HN, X2 + 1 too */
    int i0 = x0 < x1 ? x1 - x0 : 0, i1 = x0 + w - 1 > x2 ? x2 - x0 : w - 1;
    if (i0 > i1) return;
    static u32 row[1024];                          /* 0x10000: transparent */
    for (int j = 0; j < h; j++) {
        int y = y0 + j;
        if (y < gs.y1 || y > gs.y2) continue;
        if (tex) for (int i = i0; i <= i1; i++) {
            u16 t = texel(u0 + i, v0 + j);
            row[i] = !t ? 0x10000 : raw ? t : modulate(t, r, g, b);
        }
        for (int J = 0; J < HN; J++) {
            u16 *d = hd_row(y * HN + J) + (x0 + i0) * HN;
            for (int i = i0; i <= i1; i++, d += HN) {
                u32 t = tex ? row[i] : flat;
                if (t & 0x10000) continue;
                for (int I = 0; I < HN; I++) hd_put(d + I, t, tex ? semi && (t & 0x8000) : semi);
            }
        }
    }
}

/* the displayed frame at N x; 0: this one is only in VRAM (a movie, a 640-column screen), the plain frame is shown */
static int hd_frame(u8 *rgb, int *w, int *h) {
    RECT *d = (RECT *)cur_dispenv;
    int H = d->h > 0 ? d->h : 240, y0 = d->y;
    if (HN == 1 || !disp_mask || cur_dispenv[0x11] || d->x || d->w != 320 || y0 < 0 || y0 + H > 512) return 0;
    if (H > 256) return 0;
    int W = HD_STRIDE;
    for (int Y = 0; Y < H * HN; Y++) {
        const u16 *s = hdp + (y0 * HN + Y) * W;
        for (int x = 0; x < W; x++, rgb += 3) {
            u32 c = s[x], r = c & 31, g = (c >> 5) & 31, b = (c >> 10) & 31;
            rgb[0] = r << 3 | r >> 2; rgb[1] = g << 3 | g >> 2; rgb[2] = b << 3 | b >> 2;
        }
    }
    *w = W; *h = H * HN;
    return 1;
}
/* nothing to send: the window has this very frame already */
static int hd_unchanged(void) {
    static u8 env[0x14]; static int mask = -1;
    s16 *d = (s16 *)cur_dispenv;
    int same = HN > 1 && mask == disp_mask && (hd_hi <= d[1] || hd_lo >= d[1] + d[3]);
    for (int i = 0; i < 0x14; i++) { same &= env[i] == cur_dispenv[i]; env[i] = cur_dispenv[i]; }
    mask = disp_mask; hd_lo = 512; hd_hi = 0;
    return same;
}
