/* --fps60 (docs/PORT.md 0.2.4), part of gpu.c: a picture in between two of the game's.  The game draws 30 pictures a
 * second and shows each for two vblanks; it draws the next one as soon as the last is on the screen.  So at the second
 * vblank both are known, and the window gets a third one there: the newer picture's drawing commands with every vertex
 * half way back to where it was in the older.  Nothing is delayed, the game runs exactly as without it (the picture in
 * between has its own memory) and only the window sees it (and --dump-frames, as mid_NNNNNN.png).
 *
 * Which command of one picture is which of the other: the game writes its packets in the same order every time, so the
 * commands are taken by address and the two rows are laid side by side, as diff does with lines: equal are those with the
 * same texture, CLUT and texture coordinates, and of the ways to do it the one wins where neighbours move alike (a brick
 * wall is many equal commands).  What is left over looks for an equal command near by.  What has no partner moves as the vertices
 * it shares with others, else as its neighbour.  A background of 16 x 16 tiles moves as one: by what fits most of them.  Too few partners (a cut, a new area, a movie): no picture in between. */
#define F60_WORDS 0x20000
#define F60_PRIMS 0x3000
#define F60_HASH 4096
#define F60_FAR 80                     /* pixels a vertex may move between two pictures; more is another object */
#define F60_BENT 14                    /* pixels its corners may move apart from each other, on average */
#define F60_BAND 96                    /* how many commands the two rows may be apart */
#define F60_SKIP 12                    /* a command without partner costs as much as one that moves so many pixels otherwise */
int port_fps60;
typedef struct { u32 at, addr, key, loose, col; s16 x[4], y[4]; u8 pos[4], nv, taken; s16 next; } F60Prim;
typedef struct {
    int y, frame, bad, np, nw;         /* the frame buffer it went to; bad: not only drawing commands made it */
    u8 env[0x5C];
    u32 words[F60_WORDS]; u16 len[F60_WORDS / 2]; int nl;
    F60Prim prim[F60_PRIMS]; s16 order[F60_PRIMS];
} F60List;
static F60List f60_list[2];
static int f60_cur, f60_made, f60_last_y = -1;

void *PutDrawEnv(void *env);
static void f60_drop(void) { f60_list[0].bad = f60_list[1].bad = 1; f60_made = 0; }
/* the game starts a picture: PutDrawEnv on a frame buffer */
static void f60_begin(const void *env) {
    if (!port_fps60 || f60_mid) return;
    if (gs.x1 > 319) return;
    F60List *l = &f60_list[f60_cur];
    if (l->y == gs.y1 && l->frame == port_frame && !l->nl) { memcpy(l->env, env, sizeof l->env); return; }
    f60_cur ^= 1; f60_made = 0;
    l = &f60_list[f60_cur];
    l->y = gs.y1; l->frame = port_frame; l->bad = 0; l->np = l->nw = l->nl = 0;
    memcpy(l->env, env, sizeof l->env);
}
/* pixels put into a frame buffer without a drawing command */
static void f60_wrote(int x, int y, int w, int h) {
    if (!port_fps60 || f60_mid || x > 319) return;
    for (int i = 0; i < 2; i++) if (y < f60_list[i].y + 240 && y + h > f60_list[i].y) f60_list[i].bad = 1;
}
static inline u32 f60_mix(u32 h, u32 v) { h = (h ^ v) * 0x9E3779B1u; return h ^ h >> 15; }
/* one command as gp0() took it (n words at p) */
static void f60_add(const u32 *p, int n) {
    F60List *l = &f60_list[f60_cur];
    u32 cmd = p[0] >> 24;
    if (l->bad) return;
    if (l->nw + n > F60_WORDS || l->nl >= F60_WORDS / 2 || l->np >= F60_PRIMS) { l->bad = 1; return; }
    int nv = 0, step = 1, first = 1;
    if (cmd >= 0x20 && cmd < 0x40) { nv = cmd & 8 ? 4 : 3; step = 1 + !!(cmd & 4) + !!(cmd & 0x10); }
    else if (cmd >= 0x40 && cmd < 0x60 && !(cmd & 8)) { nv = 2; step = 1 + !!(cmd & 0x10); }
    else if (cmd >= 0x60 && cmd < 0x80) nv = 1;
    if (nv) {
        F60Prim *q = &l->prim[l->np];
        u32 k = f60_mix(0x1234567, cmd);
        if ((cmd & 0xE4) == 0x24) k = f60_mix(f60_mix(k, p[2] >> 16), p[2 + step] >> 16);         /* CLUT, texture page */
        if ((cmd & 0xE4) == 0x64) k = f60_mix(k, p[2] >> 16);
        q->loose = k;
        if ((cmd & 0xE4) == 0x24) for (int i = 0; i < nv; i++) k = f60_mix(k, p[2 + i * step] & 0xFFFF);
        if (cmd >= 0x60) for (int i = 2; i < n; i++) k = f60_mix(k, p[i]);
        q->key = k; q->at = l->nw; q->addr = (u32)p; q->col = p[0]; q->nv = nv; q->taken = 0;
        for (int i = 0; i < nv; i++) {
            u32 v = p[first + i * step];
            q->pos[i] = first + i * step; q->x[i] = sx11(v); q->y[i] = sx11(v >> 16);
        }
        l->np++;
    }
    memcpy(l->words + l->nw, p, n * 4); l->nw += n; l->len[l->nl++] = n;
}
static void f60_sort(F60List *l) {                 /* by address; merge sort: the lists are runs already */
    static s16 tmp[F60_PRIMS];
    s16 *a = l->order, *b = tmp;
    for (int i = 0; i < l->np; i++) a[i] = i;
    for (int w = 1; w < l->np; w *= 2) {
        for (int i = 0; i < l->np; i += 2 * w) {
            int p = i, m = i + w < l->np ? i + w : l->np, q = m, e = i + 2 * w < l->np ? i + 2 * w : l->np;
            for (int k = i; k < e; k++)
                b[k] = p < m && (q >= e || l->prim[a[p]].addr <= l->prim[a[q]].addr) ? a[p++] : a[q++];
        }
        s16 *t = a; a = b; b = t;
    }
    if (a != l->order) memcpy(l->order, a, l->np * sizeof *a);
}
static inline int f60_abs(int v) { return v < 0 ? -v : v; }
static int f60_cost(const F60Prim *n, const F60Prim *o, int mx, int my) {
    int c = 0, sx = 0, sy = 0, bent = 0;
    for (int i = 0; i < n->nv; i++) {
        int dx = n->x[i] - o->x[i], dy = n->y[i] - o->y[i];
        if (f60_abs(dx) > F60_FAR || f60_abs(dy) > F60_FAR) return 1 << 30;
        c += f60_abs(dx - mx) + f60_abs(dy - my);
        sx += dx; sy += dy;
    }
    for (int i = 0; i < n->nv; i++)                /* the same thing keeps about the same shape */
        bent += f60_abs((n->x[i] - o->x[i]) * n->nv - sx) + f60_abs((n->y[i] - o->y[i]) * n->nv - sy);
    if (bent > F60_BENT * n->nv * n->nv) return 1 << 30;
    return c;
}
/* where the vertices of matched commands came from, by their new place */
static struct { s16 x, y, ox, oy; int stamp; } f60_vtx[8192];
static int f60_stamp;
static int f60_slot(int x, int y) { return (int)(f60_mix(f60_mix(77, (u32)x), (u32)y) & 8191); }

/* the tiles of a background, line by line from the top: e - b commands of n from place b on.  1: *mx, *my is their motion */
static int f60_tiles(F60List *n, F60List *o, const s16 *head, int b, int e, int *mx, int *my) {
    enum { R = 48 };
    static u16 votes[2 * R + 1][2 * R + 1];
    int best = 0, bx = 0, by = 0;
    for (int y = 0; y <= 2 * R; y++) for (int x = 0; x <= 2 * R; x++) votes[y][x] = 0;
    for (int i = b; i < e; i++) {
        F60Prim *q = &n->prim[n->order[i]];
        for (int j = head[q->key & (F60_HASH - 1)]; j >= 0; j = o->prim[j].next) {
            int dx = q->x[0] - o->prim[j].x[0], dy = q->y[0] - o->prim[j].y[0];
            if (o->prim[j].key == q->key && f60_abs(dx) <= R && f60_abs(dy) <= R) votes[dy + R][dx + R]++;
        }
    }
    for (int y = -R; y <= R; y++) for (int x = -R; x <= R; x++) {
        int v = votes[y + R][x + R];
        if (v > best || (v == best && f60_abs(x) + f60_abs(y) < f60_abs(bx) + f60_abs(by))) { best = v; bx = x; by = y; }
    }
    *mx = bx; *my = by;
    return best * 2 > e - b;
}

#define F60_TILE(l, i) ((l)->prim[(l)->order[i]].col >> 26 == 0x1F)         /* a 16 x 16 sprite */
#define F60_TILE_Y(l, i) (l)->prim[(l)->order[i]].y[0]
static int f60_tiles_end(F60List *l, int b) {
    int e = b + 1;
    if (F60_TILE(l, b)) while (e < l->np && F60_TILE(l, e) && F60_TILE_Y(l, e) >= F60_TILE_Y(l, e - 1)) e++;
    return e;
}
/* the commands of l by address without the backgrounds' tiles */
static int f60_row(F60List *l, s16 *row) {
    int k = 0;
    for (int b = 0, e; b < l->np; b = e) { e = f60_tiles_end(l, b); if (e - b < 40) while (b < e) row[k++] = l->order[b++]; }
    return k;
}
/* lays the two rows side by side: the cheapest way through the table (i commands of n, j of o), near its diagonal */
static void f60_align(F60List *n, F60List *o, s16 *partner) {
    enum { W = 2 * F60_BAND + 1, BIG = 1 << 29 };
    typedef struct { int cost; s16 mx, my; } Cell;
    static u8 way[F60_PRIMS + 1][W];
    static s16 a[F60_PRIMS], b[F60_PRIMS];
    static Cell line[2][W + 2];
    int N = f60_row(n, a), M = f60_row(o, b);
    Cell none = { BIG, 0, 0 };
    if (!N || !M) return;
    #define F60_LEFT(i) ((int)((long long)(i) * M / N) - F60_BAND)             /* the j of the line's first cell */
    for (int i = 0; i <= N; i++) {
        Cell *c = line[i & 1] + 1, *up = line[~i & 1] + 1;
        int left = F60_LEFT(i), d = i ? left - F60_LEFT(i - 1) : 0;
        F60Prim *q = i ? &n->prim[a[i - 1]] : 0;
        c[-1] = none;
        for (int k = 0; k < W; k++) {
            int j = left + k;
            Cell z = none; u8 w = 0;
            if (j < 0 || j > M) { c[k] = none; continue; }
            if (!i && !j) { z.cost = 0; c[k] = z; way[0][k] = 0; continue; }
            if (i && k + d < W && up[k + d].cost < BIG) { z = up[k + d]; z.cost += F60_SKIP; w = 1; }
            if (j && c[k - 1].cost + F60_SKIP < z.cost) { z = c[k - 1]; z.cost += F60_SKIP; w = 2; }
            if (i && j && k + d - 1 >= 0 && k + d - 1 < W && up[k + d - 1].cost < z.cost) {
                F60Prim *r = &o->prim[b[j - 1]];
                Cell *u = &up[k + d - 1];
                if (r->loose == q->loose && r->nv == q->nv) {
                    int cost = f60_cost(q, r, u->mx, u->my);
                    if (cost < 1 << 30) {
                        int mx = 0, my = 0;
                        for (int v = 0; v < q->nv; v++) { mx += q->x[v] - r->x[v]; my += q->y[v] - r->y[v]; }
                        mx /= q->nv; my /= q->nv;
                        cost /= q->nv;
                        if (cost > 40) cost = 40;
                        cost += u->cost + (f60_abs(mx) + f60_abs(my)) / 8 + (r->key == q->key ? 0 : 8);
                        if (cost < z.cost) { z.cost = cost; z.mx = mx; z.my = my; w = 3; }
                    }
                }
            }
            c[k] = z; way[i][k] = w;
        }
    }
    for (int i = N, j = M; i > 0 || j > 0; ) {
        int k = j - F60_LEFT(i), w = k >= 0 && k < W ? way[i][k] : 0;
        if (!w) break;
        if (w == 3) { partner[a[i - 1]] = b[j - 1]; o->prim[b[j - 1]].taken = 1; }
        if (w & 1) i--;
        if (w & 2) j--;
    }
}

/* o: the older picture's partner of every command of the newer one -> its words get the vertices half way; the share
   of partners found, in % */
static int f60_match(F60List *n, F60List *o) {
    static s16 head[F60_HASH]; static s16 partner[F60_PRIMS], tile[F60_PRIMS][2];     /* partner -2: a background's tile, moved by tile[] */
    int found = 0, mx, my;
    f60_sort(n); f60_sort(o);
    f60_stamp++;
    for (int i = 0; i < n->np; i++) partner[i] = -1;
    f60_align(n, o, partner);
    for (int i = 0; i < n->np; i++) found += partner[i] >= 0;
    for (int pass = 0; pass < 2; pass++) {         /* the same texture coordinates; then only the same texture */
        for (int i = 0; i < F60_HASH; i++) head[i] = -1;
        for (int i = o->np - 1; i >= 0; i--) {
            F60Prim *q = &o->prim[o->order[i]];
            if (q->taken) continue;
            u32 h = (pass ? q->loose : q->key) & (F60_HASH - 1);
            q->next = head[h]; head[h] = o->order[i];
        }
        for (int b = 0, e; !pass && b < n->np; b = e) {
            e = f60_tiles_end(n, b);
            if (e - b < 40 || !f60_tiles(n, o, head, b, e, &mx, &my)) continue;
            for (int i = b; i < e; i++) { int id = n->order[i]; partner[id] = -2; tile[id][0] = mx; tile[id][1] = my; found++; }
        }
        mx = my = 0;
        for (int i = 0; i < n->np; i++) {
            int id = n->order[i], best = -1, bc = 1 << 30;
            F60Prim *q = &n->prim[id];
            if (partner[id] == -2) continue;
            if (partner[id] < 0) {
                u32 k = pass ? q->loose : q->key;
                int tries = 0;
                for (int j = head[k & (F60_HASH - 1)]; j >= 0 && tries < 400; j = o->prim[j].next, tries++) {
                    F60Prim *c = &o->prim[j];
                    if (c->taken || (pass ? c->loose : c->key) != k || c->nv != q->nv) continue;
                    int cost = f60_cost(q, c, mx, my);
                    if (cost < bc) { bc = cost; best = j; }
                }
                if (best < 0 || bc > (pass ? 12 : 20) * q->nv) continue;
                partner[id] = best; o->prim[best].taken = 1; found++;
            }
            F60Prim *c = &o->prim[partner[id]];
            mx = my = 0;
            for (int v = 0; v < q->nv; v++) { mx += q->x[v] - c->x[v]; my += q->y[v] - c->y[v]; }
            mx /= q->nv; my /= q->nv;
        }
    }
    for (int i = 0; i < n->np; i++) if (partner[i] >= 0) {
        F60Prim *q = &n->prim[i], *c = &o->prim[partner[i]];
        for (int v = 0; v < q->nv; v++) {
            int s = f60_slot(q->x[v], q->y[v]);
            f60_vtx[s].x = q->x[v]; f60_vtx[s].y = q->y[v]; f60_vtx[s].ox = c->x[v]; f60_vtx[s].oy = c->y[v]; f60_vtx[s].stamp = f60_stamp;
        }
    }
    mx = my = 0;
    for (int i = 0; i < n->np; i++) {
        int id = n->order[i];
        F60Prim *q = &n->prim[id], *c = partner[id] >= 0 ? &o->prim[partner[id]] : 0;
        u32 *w = n->words + q->at;
        if (c) {
            mx = q->x[0] - c->x[0]; my = q->y[0] - c->y[0];
            const u32 *u = o->words + c->at;               /* the colour of the whole command half way too (a fade) */
            w[0] = (w[0] & 0xFF000000u) | (((w[0] & 0xFEFEFE) >> 1) + ((u[0] & 0xFEFEFE) >> 1) + (w[0] & u[0] & 0x010101));
        }
        for (int v = 0; v < q->nv; v++) {
            int ox = q->x[v] - mx, oy = q->y[v] - my, s = f60_slot(q->x[v], q->y[v]);
            if (partner[id] == -2) { ox = q->x[v] - tile[id][0]; oy = q->y[v] - tile[id][1]; }
            else if (c) { ox = c->x[v]; oy = c->y[v]; }
            else if (q->nv > 1 && f60_vtx[s].stamp == f60_stamp && f60_vtx[s].x == q->x[v] && f60_vtx[s].y == q->y[v]) { ox = f60_vtx[s].ox; oy = f60_vtx[s].oy; }
            int X = q->x[v] + ox, Y = q->y[v] + oy;        /* twice the place half way; the odd halves in bits 15 and 31 */
            w[q->pos[v]] = ((X >> 1) & 0x7FF) | (X & 1) << 15 | (u32)((Y >> 1) & 0x7FF) << 16 | (u32)(Y & 1) << 31;
        }
    }
    return n->np ? found * 100 / n->np : 0;
}
/* texture memory (VRAM x 320..1023) while the picture in between is drawn: the game copies tiles there between drawing
   commands, so those copies are made again, and undone afterwards (kept in the unused columns of f60_vram) */
static int f60_tex;
static void f60_textures(void) {
    if (f60_tex) return;
    f60_tex = 1;
    for (int y = 0; y < 512; y++) memcpy(f60_vram[y] + 320, vram[y] + 320, 704 * 2);
}
/* n's words as the game wrote them (the next picture compares with them) */
static void f60_restore(F60List *n) {
    for (int i = 0; i < n->np; i++) {
        F60Prim *q = &n->prim[i];
        n->words[q->at] = q->col;
        for (int v = 0; v < q->nv; v++) n->words[q->at + q->pos[v]] = (q->x[v] & 0x7FF) | (u32)(q->y[v] & 0x7FF) << 16;
    }
}
/* at a vblank: the picture in between, when this one is shown for the second time; 1: it is ready (at the frame buffer
   of the newer picture, *y; drawn into the memory of its own) */
static int f60_ready(int *y) {
    s16 *d = (s16 *)cur_dispenv;
    F60List *n = &f60_list[f60_cur], *o = &f60_list[f60_cur ^ 1];
    if (!port_fps60) return 0;
    int again = d[1] == f60_last_y && disp_mask;
    f60_last_y = d[1];
    if (port_verbose > 1) port_printf("[f60] frame %d: y %d again %d, new list y %d frame %d bad %d np %d, old y %d frame %d bad %d np %d\n", port_frame, d[1], again, n->y, n->frame, n->bad, n->np, o->y, o->frame, o->bad, o->np);
    if (!again || n->bad || o->bad || d[0] || d[2] != 320 || cur_dispenv[0x11] || n->y == o->y || o->y != d[1] || !n->nl || !o->nl
        || n->frame - o->frame > 6 || n->frame - o->frame < 0) return 0;
    *y = n->y;
    if (f60_made) return f60_made > 0;
    f60_made = -1;
    int share = f60_match(n, o);
    if (port_verbose > 1) port_printf("[f60] frame %d: %d %% of %d commands\n", port_frame, share, n->np);
    if (share < 60) { f60_restore(n); return 0; }
    /* draw it: the drawing state, the frame buffers and the textures of the game stay as they are */
    __typeof__(gs) keep = gs; int k[8] = { ws, cx1, cx2, tp_x, tp_y, tp_depth, clut_x, clut_y };
    u8 env[0x5C]; memcpy(env, cur_drawenv, sizeof env);
    if (!n->env[24]) {                             /* not cleared before it is drawn: over the picture that is shown */
        for (int i = 0; i < 240; i++) memcpy(f60_vram[(n->y + i) & 511], vram[(d[1] + i) & 511], 320 * 2);
        if (port_ws_pad) for (int i = 0; i < 240; i++) memcpy(f60_side[(n->y + i) & 511], side[(d[1] + i) & 511], sizeof side[0]);
        if (HN > 1) for (int i = 0; i < 240 && n->y + i < 512 && d[1] + i < 512; i++)
            memcpy(f60_hd + (n->y + i) * HN * HD_STRIDE, hd + (d[1] + i) * HN * HD_STRIDE, HD_STRIDE * HN * 4);
    }
    f60_tex = 0; f60_mid = 1; fbv = f60_vram; fbs = f60_side; hdp = f60_hd;
    int lo = hd_lo, hi = hd_hi;
    PutDrawEnv(n->env);
    const u32 *p = n->words;
    for (int i = 0; i < n->nl; p += n->len[i++]) gp0(p, n->len[i]);
    hd_flush();
    if (f60_tex) for (int y = 0; y < 512; y++) memcpy(vram[y] + 320, f60_vram[y] + 320, 704 * 2);
    f60_mid = 0; fbv = vram; fbs = side; hdp = hd;
    hd_lo = lo; hd_hi = hi;
    gs = keep; ws = k[0]; cx1 = k[1]; cx2 = k[2]; tp_x = k[3]; tp_y = k[4]; tp_depth = k[5]; clut_x = k[6]; clut_y = k[7];
    memcpy(cur_drawenv, env, sizeof env);
    f60_restore(n);
    f60_made = 1;
    return 1;
}
