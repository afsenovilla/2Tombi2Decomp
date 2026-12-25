/* --internal-res N (docs/PORT.md 0.2.3), part of gpu.c: the two frame buffers (VRAM x 0..319 and, with --widescreen,
 * their side columns) kept a second time at N x N pixels per VRAM pixel.  Everything drawn into them is drawn here too,
 * at the finer grid: polygons get their edges and texture steps at N x, sprites and lines are the same pixels N times
 * larger.  VRAM itself stays the console's, pixel for pixel: textures, CLUTs, read-backs and the plain frame dumps come
 * from it, and what the game puts there without drawing (LoadImage, a copy from elsewhere) is taken over enlarged.
 * This buffer has 8 bits a channel, so light and the replaced textures of texpack.inc are not cut to the console's 5.
 * The idea of a separate target with 1x texture reads is Tombi-Decomp's --internal-res (OpenGL there). */
#define HD_MAX 4
static u32 hd[(320 + 2 * PORT_WS_MAX) * HD_MAX * 512 * HD_MAX];      /* r | g << 8 | b << 16, bit 31: VRAM's bit 15 */
static u32 f60_hd[sizeof hd / 4], *hdp = hd;          /* --fps60 (gpu_60.inc) draws its pictures into the second one */
#define HD_STRIDE ((320 + 2 * port_ws_pad) * HN)
static inline u32 *hd_row(int Y) { return hdp + Y * HD_STRIDE + port_ws_pad * HN; }    /* [x * N]: VRAM column x, -port_ws_pad.. */

/* the VRAM rows written since the last frame went to the window: the game shows each picture for two vblanks or more,
   and an unchanged one of this size is not worth converting and sending again */
static int hd_lo, hd_hi = 512;
static void hd_wrote(int y0, int y1) { if (y0 < hd_lo) hd_lo = y0; if (y1 > hd_hi) hd_hi = y1; }

static inline u32 hd_c(u32 c) {               /* a VRAM pixel in the 8 bits a channel of this buffer, as the window shows it */
    u32 r = c & 31, g = c >> 5 & 31, b = c >> 10 & 31;
    return (r << 3 | r >> 2) | (g << 3 | g >> 2) << 8 | (b << 3 | b >> 2) << 16 | (c & 0x8000) << 16;
}
static void hd_block(int x, int y, u16 v) {
    u32 c = hd_c(v);
    for (int j = 0; j < HN; j++) { u32 *d = hd_row(y * HN + j) + x * HN; for (int i = 0; i < HN; i++) d[i] = c; }
}
/* VRAM (or the side columns) was written without drawing: take it over */
static void hd_sync(int x, int y, int w, int h) {
    if (x >= 320 && x + w <= 1024) return;
    if (y + h > 512) hd_wrote(0, 512); else hd_wrote(y, y + h);
    if (HN == 1) return;
    for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) {
        int px = (x + i) & 1023, py = (y + j) & 511;
        if (px < 320) hd_block(px, py, fbv[py][px]);
    }
}
static void hd_sync_side(int y, int h) {
    if (y + h > 512) hd_wrote(0, 512); else hd_wrote(y, y + h);
    if (HN == 1) return;
    for (int j = 0; j < h; j++) for (int i = 0; i < port_ws_pad; i++) {
        int py = (y + j) & 511;
        hd_block(-1 - i, py, *side_at(-1 - i, py)); hd_block(320 + i, py, *side_at(320 + i, py));
    }
}
/* a copy inside VRAM, already done there */
static void hd_copy(int sx, int sy, int dx, int dy, int w, int h) {
    if (dx >= 320 && dx + w <= 1024) return;
    if (HN == 1 || sx + w > 320 || dx + w > 320 || sy + h > 512 || dy + h > 512) { hd_sync(dx, dy, w, h); return; }
    hd_wrote(dy, dy + h);
    int sides = port_ws_pad && !sx && !dx && w == 320, pad = sides ? port_ws_pad * HN : 0;
    for (int J = 0; J < h * HN; J++)
        memcpy(hd_row(dy * HN + J) + dx * HN - pad, hd_row(sy * HN + J) + sx * HN - pad, (w * HN + 2 * pad) * 4);
}

/* what is drawn is noted down first and drawn by several threads at once, each band of rows by one (hd_flush) */
typedef struct {
    __typeof__(gs) gs; int ws, cx1, cx2, tp_x, tp_y, tp_depth, clut_x, clut_y;      /* the state it was sent in */
    const TxImage *tx_cur; int tx_ou, tx_ov;
    u8 kind, shade, tex, semi, raw;               /* kind: HD_TRI.. */
    float inv; Vtx v[3];
    int x, y, w, h, u, t; u32 col;                /* HD_RECT, HD_DOT */
} HdCmd;
enum { HD_TRI, HD_RECT, HD_DOT };
typedef struct { int y0, y1; } HdBand;            /* VRAM rows, inclusive */
/* the drawing area in this buffer, as much of it as lies in the band */
static int hd_clip(const HdCmd *H, const HdBand *B, int *x1, int *y1, int *x2, int *y2) {
    int r = !H->ws && H->cx2 > 319 ? 319 : H->cx2, a = H->gs.y1 > B->y0 ? H->gs.y1 : B->y0, b = H->gs.y2 < B->y1 ? H->gs.y2 : B->y1;
    *x1 = H->cx1 * HN; *x2 = r * HN + HN - 1; *y1 = a * HN; *y2 = b * HN + HN - 1;
    return *x1 <= *x2 && *y1 <= *y2;
}
/* texel() for a noted command */
static inline u16 hd_texel(const HdCmd *H, int u, int v) {
    u = (u & 255 & ~(H->gs.twmx * 8)) | ((H->gs.twox & H->gs.twmx) * 8);
    v = (v & 255 & ~(H->gs.twmy * 8)) | ((H->gs.twoy & H->gs.twmy) * 8);
    const u16 *row = vram[(H->tp_y + v) & 511];
    if (H->tp_depth == 0) return vram[H->clut_y][(H->clut_x + ((row[(H->tp_x + (u >> 2)) & 1023] >> ((u & 3) * 4)) & 15)) & 1023];
    if (H->tp_depth == 1) return vram[H->clut_y][(H->clut_x + ((row[(H->tp_x + (u >> 1)) & 1023] >> ((u & 1) * 8)) & 255)) & 1023];
    return row[(H->tp_x + u) & 1023];
}
/* blend() with three channels of 8 bits at once */
static inline u32 hd_blend(u32 a, u32 b, int mode) {
    u32 keep = b & 0x80000000u, x, y, m;
    if (mode == 0) return ((a & b & 0xFFFFFF) + (((a ^ b) & 0xFEFEFE) >> 1)) | keep;
    if (mode == 2) {
        x = ((a & 0xFF00FF) | 0x1000100) - (b & 0xFF00FF); m = x & 0x1000100; x &= m - (m >> 8);
        y = ((a & 0xFF00) | 0x10000) - (b & 0xFF00); m = y & 0x10000; y &= m - (m >> 8);
        return (x & 0xFF00FF) | (y & 0xFF00) | keep;
    }
    if (mode == 3) b = (b & 0xFCFCFC) >> 2;
    x = (a & 0xFF00FF) + (b & 0xFF00FF); m = x & 0x1000100; x |= m - (m >> 8);
    y = (a & 0xFF00) + (b & 0xFF00); m = y & 0x10000; y |= m - (m >> 8);
    return (x & 0xFF00FF) | (y & 0xFF00) | keep;
}
static inline void hd_put(const HdCmd *H, u32 *d, u32 c, int semi) {
    if (H->gs.check_mask && (*d >> 31)) return;
    if (semi) c = hd_blend(*d, c, H->gs.abr);
    *d = c | (H->gs.set_mask ? 0x80000000u : 0);
}
static int hd_fix(float f) { return (int)((f > 30000 ? 30000 : f < -30000 ? -30000 : f) * 65536.0f); }
static inline int hd_lim(u32 v, int lo, int hi) { int i = (s32)v >> 16; return i < lo ? lo : i > hi ? hi : i; }
static int hd_div(int a, int b) { int q = a / b; return q * b > a ? q - 1 : q; }      /* floor, b > 0 */

/* a colour channel lit as modulate() does, and one row's textured pixels: one copy of the loop per texture depth and
   kind of light, because this is where the time goes */
static u8 hd_lit[256][32];
typedef struct {
    u32 val[5], step[5]; int min[5], max[5];      /* r g b u v */
    int mu, ou, mv, ov, semi, rgb[3];                     /* the texture window */
    const u8 *lr, *lg, *lb;
} HdSpan;
static inline __attribute__((always_inline)) void hd_textured(const HdCmd *H, HdSpan *q, u32 *d, u32 *end, int depth, int light, int simple, int in) {
    u32 u = q->val[3], v = q->val[4], us = q->step[3], vs = q->step[4], r = q->val[0], g = q->val[1], b = q->val[2];
    const u8 *lr = q->lr, *lg = q->lg, *lb = q->lb;
    const u16 *clut = &vram[H->clut_y][H->clut_x], *page = &vram[H->tp_y][H->tp_x];      /* 256 rows of a page never leave VRAM */
    #define LIM(v, k) (in ? (int)((v) >> 16) : hd_lim(v, q->min[k], q->max[k]))
    const u32 set = H->gs.set_mask ? 0x80000000u : 0;
    for (; d <= end; d++, u += us, v += vs) {
        int U = (LIM(u, 3) & q->mu) | q->ou, V = (LIM(v, 4) & q->mv) | q->ov;
        const u16 *row = page + V * 1024;
        u32 t = depth == 0 ? clut[(row[U >> 2] >> ((U & 3) * 4)) & 15]
              : depth == 1 ? vram[H->clut_y][(H->clut_x + ((vram[H->tp_y + V][(H->tp_x + (U >> 1)) & 1023] >> ((U & 1) * 8)) & 255)) & 1023]
              : vram[H->tp_y + V][(H->tp_x + U) & 1023];
        if (light == 2) {
            lr = hd_lit[LIM(r, 0)]; lg = hd_lit[LIM(g, 1)]; lb = hd_lit[LIM(b, 2)];
            r += q->step[0]; g += q->step[1]; b += q->step[2];
        }
        if (!t) continue;
        t = lr[t & 31] | lg[(t >> 5) & 31] << 8 | lb[(t >> 10) & 31] << 16 | (t & 0x8000) << 16;
        if (simple) *d = t | set; else hd_put(H, d, t, q->semi && (t >> 31));
    }
    #undef LIM
}
/* the same with a replacement (texpack.inc): lev, side: the size that fits this polygon's distance */
static void hd_replaced(const HdCmd *H, HdSpan *q, u32 *d, u32 *end, int light, int raw, int skip, int s) {
    const TxImage *m = H->tx_cur;
    const int n = 8 * s;
    int l[3] = { q->rgb[0], q->rgb[1], q->rgb[2] };
    u32 val[5]; for (int k = 0; k < 5; k++) val[k] = q->val[k];
    for (; d <= end; d++, val[3] += q->step[3], val[4] += q->step[4]) {
        int u = (s32)val[3] >> 16, v = (s32)val[4] >> 16, fu = val[3] & 0xFFFF, fv = val[4] & 0xFFFF;
        if (u < q->min[3]) u = q->min[3], fu = 0; else if (u > q->max[3]) u = q->max[3], fu = 0xFFFF;
        if (v < q->min[4]) v = q->min[4], fv = 0; else if (v > q->max[4]) v = q->max[4], fv = 0xFFFF;
        if (light == 2) for (int k = 0; k < 3; k++) { l[k] = hd_lim(val[k], q->min[k], q->max[k]); val[k] += q->step[k]; }
        int iu = ((u & q->mu) | q->ou) - H->tx_ou, iv = ((v & q->mv) | q->ov) - H->tx_ov;
        const u32 *t = (unsigned)iu < (unsigned)m->w && (unsigned)iv < (unsigned)m->h ? m->tile[(iv >> 3) * 32 + (iu >> 3)] : 0;
        u32 c;
        if (t) {
            c = t[skip + ((iv & 7) * s + (fv * s >> 16)) * n + (iu & 7) * s + (fu * s >> 16)];
            if (!c) continue;
            c &= ~TX_SEEN;
        } else {
            c = hd_texel(H, u, v);
            if (!c) continue;
            c = hd_c(c);
        }
        if (!raw) {
            u32 r = (c & 255) * l[0] >> 7, g = (c >> 8 & 255) * l[1] >> 7, b = (c >> 16 & 255) * l[2] >> 7;
            c = (r > 255 ? 255 : r) | (g > 255 ? 255 : g) << 8 | (b > 255 ? 255 : b) << 16 | (c & 0x80000000u);
        }
        hd_put(H, d, c, q->semi && c >> 31);
    }
}
static void hd_span(const HdCmd *H, HdSpan *q, u32 *d, u32 *end, int light) {
    #define KIND(D, L) case D * 3 + L: if (simple && in) hd_textured(H, q, d, end, D, L, 1, 1); \
                                    else if (simple) hd_textured(H, q, d, end, D, L, 1, 0); else hd_textured(H, q, d, end, D, L, 0, 0); break;
    int simple = !q->semi && !H->gs.check_mask, in = 1;
    for (int k = light == 2 ? 0 : 3; k < 5 && in; k++) {          /* both ends within the corners' values: so is all between */
        s32 a = q->val[k], b = a + (s32)q->step[k] * (int)(end - d);
        in = (a >> 16) >= q->min[k] && (a >> 16) <= q->max[k] && (b >> 16) >= q->min[k] && (b >> 16) <= q->max[k]
          && (s32)q->step[k] < 0x1000000 && (s32)q->step[k] > -0x1000000;
    }
    switch (H->tp_depth * 3 + light) { KIND(0, 0) KIND(0, 1) KIND(0, 2) KIND(1, 0) KIND(1, 1) KIND(1, 2) KIND(2, 0) KIND(2, 1) KIND(2, 2) }
    #undef KIND
}
static void hd_span_init(const HdCmd *H, HdSpan *q, int r, int g, int b, int semi) {
    q->mu = 255 & ~(H->gs.twmx * 8); q->ou = (H->gs.twox & H->gs.twmx) * 8; q->mv = 255 & ~(H->gs.twmy * 8); q->ov = (H->gs.twoy & H->gs.twmy) * 8;
    q->semi = semi; q->lr = hd_lit[r & 255]; q->lg = hd_lit[g & 255]; q->lb = hd_lit[b & 255]; q->rgb[0] = r; q->rgb[1] = g; q->rgb[2] = b;
}

/* the vertices as tri() ordered them (positive area); its fill rule at N x the coordinates */
static void hd_draw_tri(const HdCmd *H, const HdBand *B) {
    const Vtx *a = &H->v[0], *b = &H->v[1], *c = &H->v[2];
    const float inv = H->inv; const int shade = H->shade, tex = H->tex, semi = H->semi, raw = H->raw;
    int X1, Y1, X2, Y2, n = HN;
    if (!hd_clip(H, B, &X1, &Y1, &X2, &Y2)) return;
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
    if (tex) hd_span_init(H, &q, a->r, a->g, a->b, semi);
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
    u32 flat = (u32)a->r | (u32)a->g << 8 | (u32)a->b << 16;
    if (tex && raw) hd_span_init(H, &q, 128, 128, 128, semi);          /* 128: the texture as it is */
    int skip = 0, size = 0;
    if (tex && H->tx_cur && H->tx_cur->s) {                               /* the replacement's size with about a pixel of it a pixel here */
        float most = 0;
        for (int k = 3; k < 5; k++) { float e = dx[k] < 0 ? -dx[k] : dx[k], f = dy[k] < 0 ? -dy[k] : dy[k]; if (e > most) most = e; if (f > most) most = f; }
        for (size = H->tx_cur->s; size > 1 && !(size & 1) && most * size > 1.5f * n; size /= 2) skip += 64 * size * size;
    }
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
        u32 *d = hd_row(Y) + l, *end = hd_row(Y) + r;
        if (!tex && !shade) { for (; d <= end; d++) hd_put(H, d, flat, semi); continue; }
        if (size) { hd_replaced(H, &q, d, end, raw ? 0 : shade ? 2 : 1, raw, skip, size); continue; }
        if (tex) { hd_span(H, &q, d, end, raw ? 0 : shade ? 2 : 1); continue; }
        for (; d <= end; d++) {
            u32 R = hd_lim(val[0], min[0], max[0]), G = hd_lim(val[1], min[1], max[1]), B = hd_lim(val[2], min[2], max[2]);
            val[0] += step[0]; val[1] += step[1]; val[2] += step[2];
            hd_put(H, d, R | G << 8 | B << 16, semi);
        }
    }
}
/* one VRAM pixel of a line */
static void hd_draw_dot(const HdCmd *H, const HdBand *B) {
    if (H->y < B->y0 || H->y > B->y1) return;
    for (int j = 0; j < HN; j++) { u32 *d = hd_row(H->y * HN + j) + H->x * HN; for (int i = 0; i < HN; i++) hd_put(H, d + i, H->col, H->semi); }
}

static inline u32 hd_light(u32 c, int r, int g, int b) {
    u32 x = (c & 255) * r >> 7, y = (c >> 8 & 255) * g >> 7, z = (c >> 16 & 255) * b >> 7;
    return (x > 255 ? 255 : x) | (y > 255 ? 255 : y) << 8 | (z > 255 ? 255 : z) << 16 | (c & 0x80000000u);
}
/* a box or a sprite: rect()'s pixels, one source row at a time */
static void hd_draw_rect(const HdCmd *H, const HdBand *B) {
    const int x0 = H->x, y0 = H->y, w = H->w, h = H->h, u0 = H->u, v0 = H->t, tex = H->tex, semi = H->semi, raw = H->raw;
    const u32 flat = H->col;
    int X1, Y1, X2, Y2, r = flat & 255, g = flat >> 8 & 255, b = flat >> 16 & 255;
    if (!hd_clip(H, B, &X1, &Y1, &X2, &Y2)) return;
    int x1 = X1 / HN, x2 = (X2 + 1) / HN - 1;      /* X1 is a multiple of HN, X2 + 1 too */
    int i0 = x0 < x1 ? x1 - x0 : 0, i1 = x0 + w - 1 > x2 ? x2 - x0 : w - 1;
    if (i0 > i1) return;
    u32 row[1024];                                 /* TX_SEEN: something is there */
    const TxImage *m = tex && H->tx_cur && H->tx_cur->s ? H->tx_cur : 0;
    int s = m ? m->s : 0, skip = 0;
    if (raw) r = g = b = 128;
    for (; s > HN && !(s & 1); s /= 2) skip += 64 * s * s;
    for (int j = 0; j < h; j++) {
        int y = y0 + j;
        if (y * HN < Y1 || y * HN > Y2) continue;
        if (tex) for (int i = i0; i <= i1; i++) {
            u16 t = hd_texel(H, u0 + i, v0 + j);
            row[i] = t ? hd_light(hd_c(t), r, g, b) | TX_SEEN : 0;
        }
        for (int J = 0; J < HN; J++) {
            u32 *d = hd_row(y * HN + J) + (x0 + i0) * HN;
            for (int i = i0; i <= i1; i++, d += HN) {
                u32 t = tex ? row[i] : flat | TX_SEEN;
                if (m) {
                    int iu = (((u0 + i) & 255 & ~(H->gs.twmx * 8)) | (H->gs.twox & H->gs.twmx) * 8) - H->tx_ou, iv = (((v0 + j) & 255 & ~(H->gs.twmy * 8)) | (H->gs.twoy & H->gs.twmy) * 8) - H->tx_ov;
                    const u32 *p = (unsigned)iu < (unsigned)m->w && (unsigned)iv < (unsigned)m->h ? m->tile[(iv >> 3) * 32 + (iu >> 3)] : 0;
                    if (p) {
                        p += skip + ((iv & 7) * s + (2 * J + 1) * s / (2 * HN)) * 8 * s + (iu & 7) * s;
                        for (int I = 0; I < HN; I++) {
                            u32 c = p[(2 * I + 1) * s / (2 * HN)];
                            if (c) hd_put(H, d + I, hd_light(c & ~TX_SEEN, r, g, b), semi && c >> 31);
                        }
                        continue;
                    }
                }
                if (!(t & TX_SEEN)) continue;
                t &= ~TX_SEEN;
                for (int I = 0; I < HN; I++) hd_put(H, d + I, t, tex ? semi && t >> 31 : semi);
            }
        }
    }
}

/* the commands noted down.  They read VRAM's textures when they are drawn, so all are drawn before anything writes there:
   before a fill, a copy, an upload (hd_flush in gpu.c), and at the end of every list */
#define HDQ_MAX 6144
#define HD_BANDS 16
static HdCmd hdq[HDQ_MAX];
static struct { s16 lo, hi; } hdq_y[HDQ_MAX];     /* the rows it touches */
static int hdq_n, hdq_lo, hdq_hi, hdq_step;
static void hd_draw_band(int i) {
    HdBand B = { hdq_lo + i * hdq_step, hdq_lo + (i + 1) * hdq_step - 1 };
    for (int k = 0; k < hdq_n; k++) {
        if (hdq_y[k].lo > B.y1 || hdq_y[k].hi < B.y0) continue;
        const HdCmd *H = &hdq[k];
        if (H->kind == HD_TRI) hd_draw_tri(H, &B); else if (H->kind == HD_RECT) hd_draw_rect(H, &B); else hd_draw_dot(H, &B);
    }
}
#ifdef __wasm__
/* port/wasm/host.c: fn(0) .. fn(n - 1), on several threads; returns when all are done */
void port_host_parallel(void (*fn)(int), int n, void *stacks, int stack_size);
static char hd_stacks[8][32768] __attribute__((aligned(16)));
static void hd_parallel(void (*fn)(int), int n) { port_host_parallel(fn, n, hd_stacks, sizeof hd_stacks[0]); }
#define HD_THREADS 1
#else
static void hd_parallel(void (*fn)(int), int n) { for (int i = 0; i < n; i++) fn(i); }
#define HD_THREADS 0
#endif
static void hd_flush(void) {
    if (!hdq_n) return;
    int rows = hdq_hi - hdq_lo + 1, n = !HD_THREADS || hdq_n < 8 ? 1 : HD_BANDS;
    if (n > rows) n = rows;
    hdq_step = (rows + n - 1) / n;
    if (n == 1) hd_draw_band(0); else hd_parallel(hd_draw_band, n);
    hdq_n = 0;
}
/* a new command for rows y0..y1, 0: nothing of it is in a frame buffer */
static HdCmd *hd_note(int kind, int y0, int y1) {
    if (HN == 1) return 0;
    if (gs.x1 > 319) { hd_flush(); return 0; }    /* drawn into texture memory */
    if (y0 < gs.y1) y0 = gs.y1; if (y1 > gs.y2) y1 = gs.y2;
    if (y0 > y1) return 0;
    if (!hd_lit[255][31]) for (int l = 0; l < 256; l++) for (int c = 0; c < 32; c++) { int v = ((c << 3 | c >> 2) * l) >> 7; hd_lit[l][c] = v > 255 ? 255 : v; }
    if (hdq_n == HDQ_MAX) hd_flush();
    if (!hdq_n) { hdq_lo = y0; hdq_hi = y1; }
    if (y0 < hdq_lo) hdq_lo = y0; if (y1 > hdq_hi) hdq_hi = y1;
    hdq_y[hdq_n].lo = y0; hdq_y[hdq_n].hi = y1;
    HdCmd *H = &hdq[hdq_n++];
    H->gs = gs; H->ws = ws; H->cx1 = cx1; H->cx2 = cx2; H->kind = kind;
    H->tp_x = tp_x; H->tp_y = tp_y; H->tp_depth = tp_depth; H->clut_x = clut_x; H->clut_y = clut_y;
    H->tx_cur = tx_cur; H->tx_ou = tx_ou; H->tx_ov = tx_ov;
    return H;
}
/* a texture that lies in the frame buffers, or drawing that reaches into texture memory: VRAM is right only now */
static void hd_noted(int tex) {
    if (gs.x2 > 319 || (tex && (tp_x < 320 || tp_x + (64 << tp_depth) > 1024 || (tp_depth < 2 && (clut_x < 320 || clut_x + (tp_depth ? 256 : 16) > 1024))))) hd_flush();
}
static void hd_tri(const Vtx *a, const Vtx *b, const Vtx *c, float inv, int shade, int tex, int semi, int raw) {
    int lo = a->y, hi = a->y;
    if (b->y < lo) lo = b->y; if (b->y > hi) hi = b->y; if (c->y < lo) lo = c->y; if (c->y > hi) hi = c->y;
    HdCmd *H = hd_note(HD_TRI, lo, hi);
    if (!H) return;
    H->v[0] = *a; H->v[1] = *b; H->v[2] = *c;
    H->inv = inv; H->shade = shade; H->tex = tex; H->semi = semi; H->raw = raw;
    hd_noted(tex);
}
static void hd_rect(int x, int y, int w, int h, u32 col, int tex, int u, int v, int semi, int raw) {
    HdCmd *H = hd_note(HD_RECT, y, y + h - 1);
    if (!H) return;
    H->x = x; H->y = y; H->w = w; H->h = h; H->u = u; H->t = v; H->col = col; H->tex = tex; H->semi = semi; H->raw = raw;
    hd_noted(tex);
}
static void hd_plot(int x, int y, u32 c, int semi) {
    hd_wrote(y, y + 1);
    if (x < (ws ? cx1 : 0) || x > (ws ? cx2 : 319)) return;
    HdCmd *H = hd_note(HD_DOT, y, y);
    if (!H) return;
    H->x = x; H->y = y; H->col = c; H->semi = semi;
}

static u8 *hd_out; static int hd_out_y, hd_out_h;
static void hd_frame_band(int i) {
    int W = HD_STRIDE, Y = hd_out_h * i / HD_BANDS, end = hd_out_h * (i + 1) / HD_BANDS;
    u8 *rgb = hd_out + Y * W * 3;
    for (; Y < end; Y++) {
        const u32 *s = hdp + (hd_out_y + Y) * W;
        for (int x = 0; x < W; x++, rgb += 3) {
            u32 c = s[x];
            rgb[0] = c; rgb[1] = c >> 8; rgb[2] = c >> 16;
        }
    }
}
/* the displayed frame at N x; 0: this one is only in VRAM (a movie, a 640-column screen), the plain frame is shown */
static int hd_frame(u8 *rgb, int *w, int *h) {
    RECT *d = (RECT *)cur_dispenv;
    int H = d->h > 0 ? d->h : 240, y0 = d->y;
    if (HN == 1 || !disp_mask || cur_dispenv[0x11] || d->x || d->w != 320 || y0 < 0 || y0 + H > 512) return 0;
    if (H > 256) return 0;
    hd_out = rgb; hd_out_y = y0 * HN; hd_out_h = H * HN;
    hd_parallel(hd_frame_band, HD_BANDS);
    *w = HD_STRIDE; *h = H * HN;
    return 1;
}
/* nothing to send: the window has this very frame already */
static int hd_unchanged(void) {
    static u8 env[0x14]; static int mask = -1;
    s16 *d = (s16 *)cur_dispenv;
    int same = !d[0] && d[2] == 320 && !cur_dispenv[0x11] && mask == disp_mask && (hd_hi <= d[1] || hd_lo >= d[1] + d[3]);
    for (int i = 0; i < 0x14; i++) { same &= env[i] == cur_dispenv[i]; env[i] = cur_dispenv[i]; }
    mask = disp_mask; hd_lo = 512; hd_hi = 0;
    return same;
}
