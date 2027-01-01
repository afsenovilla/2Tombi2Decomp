/* --texture-pack DIR and --dump-textures DIR (docs/PORT.md 0.2.6), part of gpu.c.
 *
 * What a texture is and how it gets its name follow Tombi-Decomp's port2/shims/texpack.c (MIT, same author): every write
 * to texture memory is remembered with the hash of its words; a drawing command samples a box of its texture page, and
 * the smallest write that holds the box is its texture.  The name is a hash of that write, the part of it inside the page
 * and the CLUT, so the same texture has the same name in every area and at every place in VRAM, and each palette is an
 * image of its own.  A box no single write holds is a texture by itself ("sub_").
 *
 * Here the pictures are drawn by the CPU and the address space is 32 bits wide, so an image is not kept whole: it is
 * taken in tiles of 8 x 8 texels, and only the tiles that something was drawn with are kept (at up to twice the internal
 * resolution, with half-size copies for what is far away).  The PNGs are read a slice at a time in the time the pacing has
 * left over; until a tile is there, the original is drawn.  The dump holds only what was drawn too; the rest of an image is
 * empty, and an empty tile of a pack means the original.  The replacements only show in --internal-res 2 and more. */
typedef unsigned long long u64;
const char *port_texpack_dir, *port_texdump_dir;
#define tx_on (port_texpack_dir || port_texdump_dir)
int port_dir(const char *path, char *buf, int cap);    /* sys_*.c: names, a '/' behind a folder's, each ended by 0; bytes */
#ifdef __wasm__
u32 port_host_pages(u32 n);
#define tx_pages(n) ((void *)port_host_pages(n))
#else
void *port_pages(u32 n);
#define tx_pages(n) port_pages(n)
#endif
static int tx_len(const char *s) { int n = 0; while (s[n]) n++; return n; }
static u8 *tx_mem, *tx_mem_end;                        /* what lives until the end: tables, names */
static void *tx_alloc(u32 n) {
    n = (n + 15) & ~15u;
    if (!tx_mem || tx_mem + n > tx_mem_end) {
        u32 m = n > 1u << 20 ? n : 1u << 20;
        if (!(tx_mem = tx_pages(m))) { tx_mem_end = 0; return 0; }
        tx_mem_end = tx_mem + m;
    }
    void *p = tx_mem; tx_mem += n;
    return p;
}
#define TX_FNV 0xCBF29CE484222325ull
static u64 tx_hash(u64 h, const u16 *p, int n) { while (n-- > 0) h = (h ^ *p++) * 0x100000001B3ull; return h; }
static u64 tx_hash32(u64 h, u32 v) { h = (h ^ (v & 0xFFFF)) * 0x100000001B3ull; return (h ^ (v >> 16)) * 0x100000001B3ull; }

/* ------------------------------------------------------------------ the writes to texture memory */
#define TX_UPS 1024
#define TX_HOLES 12
typedef struct { s16 x, y, w, h; u64 hash; s16 hole[TX_HOLES][4]; u8 live, holes; } TxUp;
static TxUp tx_up[TX_UPS];
static int tx_nup;
static u32 tx_epoch = 1;                               /* changes with every write: what the caches below go by */
static int tx_over(int ax, int ay, int aw, int ah, int bx, int by, int bw, int bh) { return ax < bx + bw && bx < ax + aw && ay < by + bh && by < ay + ah; }
static int tx_in(int ax, int ay, int aw, int ah, int bx, int by, int bw, int bh) { return ax >= bx && ay >= by && ax + aw <= bx + bw && ay + ah <= by + bh; }
/* VRAM (x, y, w, h) has new contents, already there; known: pixels worth a name (not a fill, nor a piece of the screen) */
static void tx_wrote(int x, int y, int w, int h, int known) {
    if (!tx_on || w <= 0 || h <= 0 || (x >= 0 && x + w <= 320)) return;
    tx_epoch++;
    if (x < 320 || x + w > 1024 || y + h > 512) known = 0;
    TxUp *to = 0;
    for (int i = 0; i < tx_nup; i++) {
        TxUp *u = &tx_up[i];
        if (u->live && tx_over(x, y, w, h, u->x, u->y, u->w, u->h)) {
            if (tx_in(u->x, u->y, u->w, u->h, x, y, w, h)) u->live = 0;
            else {
                int k = 0;
                while (k < u->holes && !tx_in(x, y, w, h, u->hole[k][0], u->hole[k][1], u->hole[k][2], u->hole[k][3])) k++;
                if (k == TX_HOLES) u->live = 0;
                else if (k == u->holes) { s16 *q = u->hole[u->holes++]; q[0] = x; q[1] = y; q[2] = w; q[3] = h; }
            }
        }
        if (!u->live && !to) to = u;
    }
    if (!known) return;
    if (!to) { if (tx_nup == TX_UPS) return; to = &tx_up[tx_nup++]; }
    to->x = x; to->y = y; to->w = w; to->h = h; to->live = 1; to->holes = 0; to->hash = TX_FNV;
    for (int j = 0; j < h; j++) to->hash = tx_hash(to->hash, &vram[y + j][x], w);
}
static u64 tx_clut(int n) {
    static struct { u32 at, epoch; u64 h; } cache[256];
    u32 at = clut_y << 12 | clut_x << 1 | (n > 16), s = (clut_y * 31 + (clut_x >> 4)) & 255;
    if (cache[s].epoch != tx_epoch || cache[s].at != at) {
        u64 h = TX_FNV;
        for (int i = 0; i < n; i++) h = tx_hash(h, &vram[clut_y][(clut_x + i) & 1023], 1);
        cache[s].at = at; cache[s].epoch = tx_epoch; cache[s].h = h;
    }
    return cache[s].h;
}

/* ------------------------------------------------------------------ the files of a folder: key -> path */
typedef struct { u64 key; const char *path; } TxFile;
typedef struct { TxFile *e; u32 cap, n; } TxDir;
static TxDir tx_pack, tx_old;                          /* the pack; what the dump folder had already */
static const char *tx_file(const TxDir *d, u64 key) {
    if (d->cap) for (u32 i = (u32)(key ^ key >> 32) & (d->cap - 1); d->e[i].path; i = (i + 1) & (d->cap - 1)) if (d->e[i].key == key) return d->e[i].path;
    return 0;
}
static void tx_file_add(TxDir *d, u64 key, const char *path) {
    if (d->n * 2 >= d->cap) {
        TxDir g = { 0, d->cap ? d->cap * 4 : 4096, 0 };
        if (!(g.e = tx_alloc(g.cap * sizeof *g.e))) return;
        for (u32 i = 0; i < d->cap; i++) if (d->e[i].path) tx_file_add(&g, d->e[i].key, d->e[i].path);
        *d = g;
    }
    u32 i = (u32)(key ^ key >> 32) & (d->cap - 1);
    for (; d->e[i].path; i = (i + 1) & (d->cap - 1)) if (d->e[i].key == key) return;      /* the first one counts */
    d->e[i].key = key; d->e[i].path = path; d->n++;
}
#define TX_SUB 0x5355425355425355ull                   /* the "sub_" names are another set */
/* "<16 hex>.png", "sub_<16 hex>.png", also behind a text of one's own that ends in "__" */
static int tx_name(const char *n, u64 *key) {
    for (const char *s = n; ; ) {
        const char *q = s; u64 v = 0; int sub = 0, i = 0;
        if (q[0] == 's' && q[1] == 'u' && q[2] == 'b' && q[3] == '_') { sub = 1; q += 4; }
        for (; i < 16; i++) {
            int c = q[i], x = c >= '0' && c <= '9' ? c - '0' : (c | 32) >= 'a' && (c | 32) <= 'f' ? (c | 32) - 'a' + 10 : -1;
            if (x < 0) break;
            v = v << 4 | (u32)x;
        }
        if (i == 16 && q[16] == '.' && (q[17] | 32) == 'p' && (q[18] | 32) == 'n' && (q[19] | 32) == 'g' && !q[20]) { *key = sub ? v ^ TX_SUB : v; return 1; }
        while (*s && !(s[0] == '_' && s[1] == '_')) s++;
        if (!*s) return 0;
        while (*s == '_') s++;
    }
}
static void tx_scan(TxDir *d, const char *dir, int depth) {
    int cap = 1 << 21, n;
    char *names = tx_pages(cap);                       /* (kept: the paths below are made of them; asked for once a folder) */
    if (!names) return;
    n = port_dir(dir, names, cap);
    if (n < 0) { if (!depth) port_printf("[texpack] cannot open %s\n", dir); return; }
    int dl = tx_len(dir);
    for (char *p = names, *next; p < names + n; p = next) {
        int l = tx_len(p); u64 key;
        next = p + l + 1;
        int folder = l && p[l - 1] == '/';
        if (*p == '.' || (folder && depth >= 8) || (!folder && !tx_name(p, &key))) continue;
        char *path = tx_alloc(dl + l + 2);
        if (!path) return;
        memcpy(path, dir, dl); path[dl] = '/'; memcpy(path + dl + 1, p, l + 1);
        if (folder) { path[dl + l] = 0; tx_scan(d, path, depth + 1); }
        else tx_file_add(d, key, path);
    }
}

/* ------------------------------------------------------------------ PNG in, a slice at a time */
typedef struct { u16 fast[1024]; u16 count[16], first[16], index[16]; u16 sym[288]; } TxHuff;     /* fast: symbol << 4 | length */
#define TX_WIN 32768
typedef struct {
    int fd, w, h, type, depth, chan, stride;           /* fd < 0: none open */
    u8 in[32768]; int ip, in_n; u32 left; int over;    /* the file; bytes left of this IDAT */
    u32 bits; int nb, eof;
    int block, last; u32 stored;                       /* 0: a block's header is next; 1 stored, 2 codes */
    TxHuff lit, dist;
    u8 out[TX_WIN * 4]; int op, rp;                    /* the window; rp: where the row being made starts */
    u8 pal[256][4];
    u8 rows[2][2048 * 4 + 8]; int y;                   /* this row and the one above, unfiltered */
} TxPng;
static int tx_in_byte(TxPng *g) {
    if (g->ip == g->in_n) { g->in_n = port_read(g->fd, g->in, sizeof g->in); g->ip = 0; if (g->in_n <= 0) { g->in_n = 0; g->eof++; return 0; } }
    return g->in[g->ip++];
}
static u32 tx_in32(TxPng *g) { u32 v = 0; for (int i = 0; i < 4; i++) v = v << 8 | tx_in_byte(g); return v; }
static int tx_data(TxPng *g) {                         /* the next byte of the IDATs */
    while (!g->left) {
        if (g->over || g->eof) { g->eof++; return 0; }
        tx_in32(g);                                    /* the CRC of the one before */
        u32 n = tx_in32(g), t = tx_in32(g);
        if (t != 0x49444154) { g->over = 1; continue; }
        g->left = n;
    }
    g->left--;
    return tx_in_byte(g);
}
static inline void tx_need(TxPng *g, int n) { while (g->nb < n) { g->bits |= (u32)tx_data(g) << g->nb; g->nb += 8; } }
static u32 tx_bits(TxPng *g, int n) { if (!n) return 0; tx_need(g, n); u32 v = g->bits & ((1u << n) - 1); g->bits >>= n; g->nb -= n; return v; }
static void tx_huff(TxHuff *h, const u8 *len, int n) {
    u16 at[16]; u32 code = 0; int k = 0;
    for (int i = 0; i < 16; i++) h->count[i] = 0;
    for (int i = 0; i < n; i++) h->count[len[i]]++;
    h->count[0] = 0;
    for (int l = 1; l < 16; l++) { code <<= 1; h->first[l] = code; h->index[l] = at[l] = k; code += h->count[l]; k += h->count[l]; }
    for (int i = 0; i < n; i++) if (len[i]) h->sym[at[len[i]]++] = i;
    for (int i = 0; i < 1024; i++) h->fast[i] = 0;
    for (int l = 1; l <= 10; l++) for (int i = 0; i < h->count[l]; i++) {
        u32 c = h->first[l] + i, r = 0;
        for (int b = 0; b < l; b++) r |= (c >> b & 1) << (l - 1 - b);
        for (; r < 1024; r += 1u << l) h->fast[r] = h->sym[h->index[l] + i] << 4 | l;
    }
}
static int tx_sym(TxPng *g, const TxHuff *h) {
    tx_need(g, 15);
    int f = h->fast[g->bits & 1023];
    if (f) { g->bits >>= f & 15; g->nb -= f & 15; return f >> 4; }
    u32 c = 0;
    for (int l = 1; l < 16; l++) {
        c = c << 1 | (g->bits >> (l - 1) & 1);
        if (c - h->first[l] < h->count[l]) { g->bits >>= l; g->nb -= l; return h->sym[h->index[l] + c - h->first[l]]; }
    }
    g->eof = 9;
    return 256;
}
static void tx_codes(TxPng *g, int fixed) {            /* a block's two codes */
    static const u8 ord[19] = { 16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15 };
    u8 len[320];
    if (fixed) {
        for (int i = 0; i < 288; i++) len[i] = i < 144 ? 8 : i < 256 ? 9 : i < 280 ? 7 : 8;
        tx_huff(&g->lit, len, 288);
        for (int i = 0; i < 30; i++) len[i] = 5;
        tx_huff(&g->dist, len, 30);
        return;
    }
    int nl = tx_bits(g, 5) + 257, nd = tx_bits(g, 5) + 1, nc = tx_bits(g, 4) + 4, i = 0;
    for (int k = 0; k < 19; k++) len[k] = 0;
    for (int k = 0; k < nc; k++) len[ord[k]] = tx_bits(g, 3);
    tx_huff(&g->lit, len, 19);
    if (nl > 286) { g->eof = 9; return; }
    while (i < nl + nd && g->eof < 8) {
        int s = tx_sym(g, &g->lit), rep = 1, v = s;
        if (s == 16) { v = i ? len[i - 1] : 0; rep = 3 + tx_bits(g, 2); }
        else if (s == 17) { v = 0; rep = 3 + tx_bits(g, 3); }
        else if (s == 18) { v = 0; rep = 11 + tx_bits(g, 7); }
        else if (s > 15) { g->eof = 9; return; }
        if (i + rep > nl + nd) { g->eof = 9; return; }
        while (rep--) len[i++] = v;
    }
    tx_huff(&g->dist, len + nl, nd); tx_huff(&g->lit, len, nl);
}
/* inflates until a row more is there: 1; 0: at the end or broken */
static int tx_inflate(TxPng *g, int want) {
    static const u16 lb[29] = { 3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,35,43,51,59,67,83,99,115,131,163,195,227,258 };
    static const u8 le[29] = { 0,0,0,0,0,0,0,0,1,1,1,1,2,2,2,2,3,3,3,3,4,4,4,4,5,5,5,5,0 };
    static const u16 db[30] = { 1,2,3,4,5,7,9,13,17,25,33,49,65,97,129,193,257,385,513,769,1025,1537,2049,3073,4097,6145,8193,12289,16385,24577 };
    static const u8 de[30] = { 0,0,0,0,1,1,2,2,3,3,4,4,5,5,6,6,7,7,8,8,9,9,10,10,11,11,12,12,13,13 };
    while (g->op - g->rp < want) {
        if (g->eof > 7) return 0;                      /* (a few zero bytes past the end are the decoder looking ahead) */
        if (g->op > (int)sizeof g->out - 300) {        /* room again: the last 32 KB stay */
            int from = g->op - TX_WIN < g->rp ? g->op - TX_WIN : g->rp;
            for (int i = from; i < g->op; i++) g->out[i - from] = g->out[i];
            g->op -= from; g->rp -= from;
        }
        if (!g->block) {
            if (g->last) return 0;
            g->last = tx_bits(g, 1);
            int t = tx_bits(g, 2);
            if (t == 0) { tx_bits(g, g->nb & 7); g->stored = tx_bits(g, 16); tx_bits(g, 16); g->block = 1; }
            else if (t < 3) { tx_codes(g, t == 1); g->block = 2; }
            else return 0;
        }
        if (g->block == 1) {
            if (!g->stored) g->block = 0;
            else { g->out[g->op++] = tx_bits(g, 8); g->stored--; }
            continue;
        }
        int s = tx_sym(g, &g->lit);
        if (s < 256) { g->out[g->op++] = s; continue; }
        if (s == 256) { g->block = 0; continue; }
        if ((s -= 257) > 28) return 0;
        int n = lb[s] + tx_bits(g, le[s]), d = tx_sym(g, &g->dist);
        if (d > 29) return 0;
        d = db[d] + tx_bits(g, de[d]);
        if (d > g->op) return 0;
        for (u8 *o = g->out + g->op, *e = o + n; o < e; o++) *o = o[-d];
        g->op += n;
    }
    return 1;
}
static int tx_open(TxPng *g, const char *path) {
    static const u8 sig[8] = { 137, 'P', 'N', 'G', 13, 10, 26, 10 };
    u8 *z = (u8 *)&g->w;
    for (u32 i = 0; i < (u32)((u8 *)&g->in - z); i++) z[i] = 0;
    g->ip = g->in_n = 0; g->left = 0; g->over = g->eof = 0; g->bits = 0; g->nb = 0; g->block = g->last = 0; g->op = g->rp = g->y = 0;
    for (int i = 0; i < 256; i++) { g->pal[i][0] = g->pal[i][1] = g->pal[i][2] = 0; g->pal[i][3] = 255; }
    for (int i = 0; i < 2; i++) for (u32 k = 0; k < sizeof g->rows[0]; k++) g->rows[i][k] = 0;
    if ((g->fd = port_open(path)) < 0) return 0;
    int ok = 1;
    for (int i = 0; i < 8; i++) if (tx_in_byte(g) != sig[i]) ok = 0;
    while (ok && !g->eof) {
        u32 n = tx_in32(g), t = tx_in32(g), i = 0;
        if (t == 0x49444154) { g->left = n; break; }
        if (t == 0x49484452) {
            g->w = tx_in32(g); g->h = tx_in32(g); g->depth = tx_in_byte(g); g->type = tx_in_byte(g);
            tx_in_byte(g); tx_in_byte(g); if (tx_in_byte(g)) ok = 0;
            i = 13;
        }
        for (; i < n && !g->eof; i++) {
            int b = tx_in_byte(g);
            if (t == 0x504C5445 && i < 768) g->pal[i / 3][i % 3] = b;
            if (t == 0x74524E53 && i < 256) g->pal[i][3] = b;
        }
        tx_in32(g);
    }
    g->chan = g->type == 0 || g->type == 3 ? 1 : g->type == 2 ? 3 : g->type == 4 ? 2 : g->type == 6 ? 4 : 0;
    if (!ok || g->eof || !g->left || !g->chan || g->w < 1 || g->h < 1 || g->w > 2048 || g->h > 2048
        || !(g->depth == 8 || (g->type == 3 && (g->depth == 1 || g->depth == 2 || g->depth == 4)))) {
        port_printf("[texpack] %s: not a PNG of 8 bits a channel, without interlace, at most 2048 x 2048\n", path);
        port_close(g->fd); g->fd = -1;
        return 0;
    }
    g->stride = (g->w * g->chan * g->depth + 7) / 8;
    tx_bits(g, 16);                                    /* zlib's header */
    return 1;
}
static void tx_close(TxPng *g) { if (g->fd >= 0) port_close(g->fd); g->fd = -1; }
/* the next row as RGBA; 0: broken */
static int tx_row(TxPng *g, u8 *o) {
    if (!tx_inflate(g, g->stride + 1)) return 0;
    const u8 *s = g->out + g->rp + 1; int f = s[-1], n = g->stride, bpp = g->depth == 8 ? g->chan : 1;
    u8 *c = g->rows[g->y & 1] + 4, *p = g->rows[~g->y & 1] + 4;      /* 4 zero bytes in front */
    for (int i = 0; i < n; i++) {
        int a = i < bpp ? 0 : c[i - bpp], b = p[i], q = i < bpp ? 0 : p[i - bpp], v = s[i];
        if (f == 1) v += a; else if (f == 2) v += b; else if (f == 3) v += (a + b) >> 1;
        else if (f == 4) {
            int pa = b - q, pb = a - q, pc = pa + pb;
            pa = pa < 0 ? -pa : pa; pb = pb < 0 ? -pb : pb; pc = pc < 0 ? -pc : pc;
            v += pa <= pb && pa <= pc ? a : pb <= pc ? b : q;
        }
        c[i] = v;
    }
    g->rp += n + 1; g->y++;
    for (int x = 0; x < g->w; x++, o += 4) switch (g->type) {
        case 0: o[0] = o[1] = o[2] = c[x]; o[3] = 255; break;
        case 2: o[0] = c[x * 3]; o[1] = c[x * 3 + 1]; o[2] = c[x * 3 + 2]; o[3] = 255; break;
        case 3: { int i = g->depth == 8 ? c[x] : c[x * g->depth >> 3] >> (8 - g->depth - (x * g->depth & 7)) & ((1 << g->depth) - 1); memcpy(o, g->pal[i], 4); break; }
        case 4: o[0] = o[1] = o[2] = c[x * 2]; o[3] = c[x * 2 + 1]; break;
        default: memcpy(o, c + x * 4, 4);
    }
    return 1;
}

/* ------------------------------------------------------------------ the pack's images */
#define TX_SEEN 0x40000000u                            /* a texel that is there; bit 31: a semi-transparent one */
typedef struct {
    u64 key; const char *path;
    int w, h;                                          /* the original's size */
    int s, first, bytes, bad;                          /* the scale kept, times smaller than the file, bytes a tile */
    int since;                                         /* the vblank it was first missed */
    u32 want[32], have[32];                            /* a bit a tile, a word a row of tiles */
    u32 *tile[32 * 32];
} TxImage;
#define TX_IMAGES 4096
static TxImage *tx_img[TX_IMAGES]; static int tx_nimg;
static u8 *tx_tiles; static u32 tx_tiles_cap, tx_tiles_n;
static int tx_loaded, tx_emptied;
/* what the command being drawn samples: set by tx_use(); hd_* take it from here */
static TxImage *tx_cur; static int tx_ou, tx_ov;

static TxImage *tx_image(u64 key, int w, int h) {
    u32 i = (u32)(key ^ key >> 32) & (TX_IMAGES - 1);
    for (; tx_img[i]; i = (i + 1) & (TX_IMAGES - 1)) if (tx_img[i]->key == key) return tx_img[i];
    const char *path = tx_file(&tx_pack, key);
    if (!path || tx_nimg > TX_IMAGES * 3 / 4) return 0;
    TxImage *m = tx_alloc(sizeof *m);
    if (!m) return 0;
    m->key = key; m->path = path; m->w = w; m->h = h; m->since = -1;
    tx_img[i] = m; tx_nimg++;
    return m;
}
/* one tile from the picture's pixels: the kept scale, then half, half ... */
static u32 *tx_tile(TxImage *m, const u8 *px, int line) {
    if (tx_tiles_n + m->bytes > tx_tiles_cap) return 0;
    u32 *t = (u32 *)(tx_tiles + tx_tiles_n), *lev = t; int n = 8 * m->s, f = m->first, any = 0;
    for (int y = 0; y < n; y++) for (int x = 0; x < n; x++) {
        int r = 0, g = 0, b = 0, seen = 0, stp = 0;
        for (int j = 0; j < f; j++) for (int i = 0; i < f; i++) {
            const u8 *p = px + (y * f + j) * line + (x * f + i) * 4;
            if (p[3] < 64) continue;
            r += p[0]; g += p[1]; b += p[2]; seen++; stp += p[3] < 192;
        }
        u32 v = 0;
        if (seen * 2 >= f * f) { v = TX_SEEN | r / seen | g / seen << 8 | b / seen << 16 | (stp * 2 > seen ? 0x80000000u : 0); any = 1; }
        t[y * n + x] = v;
    }
    if (!any) return 0;                                /* empty: the original */
    for (int s = m->s; s > 1 && !(s & 1); s /= 2) {
        u32 *d = lev + n * n;
        for (int y = 0; y < n / 2; y++) for (int x = 0; x < n / 2; x++) {
            u32 q[4] = { lev[2 * y * n + 2 * x], lev[2 * y * n + 2 * x + 1], lev[(2 * y + 1) * n + 2 * x], lev[(2 * y + 1) * n + 2 * x + 1] };
            int r = 0, g = 0, b = 0, seen = 0, stp = 0;
            for (int k = 0; k < 4; k++) if (q[k]) { r += q[k] & 255; g += q[k] >> 8 & 255; b += q[k] >> 16 & 255; seen++; stp += q[k] >> 31; }
            d[y * n / 2 + x] = seen < 2 ? 0 : TX_SEEN | r / seen | g / seen << 8 | b / seen << 16 | (stp * 2 > seen ? 0x80000000u : 0);
        }
        lev = d; n /= 2;
    }
    tx_tiles_n += m->bytes;
    return t;
}
static TxPng tx_png; static TxImage *tx_job; static u32 tx_job_want[32]; static u8 *tx_band;
static void tx_empty(void) {                           /* the memory is full: from the beginning */
    for (int i = 0; i < TX_IMAGES; i++) if (tx_img[i]) {
        TxImage *m = tx_img[i];
        for (int k = 0; k < 32; k++) m->want[k] = m->have[k] = 0;
        for (int k = 0; k < 32 * 32; k++) m->tile[k] = 0;
        m->since = -1;
    }
    tx_tiles_n = 0; tx_emptied++;
}
/* reads on for about that long (us; 0: until nothing is missing) */
static void tx_load(int us) {
    static int next;
    unsigned long long end = us ? port_time_us() + us : 0;
    if (!tx_tiles) return;
    do {
        if (!tx_job) {
            int k = 0;
            for (; k < TX_IMAGES; k++) {
                TxImage *m = tx_img[(next + k) & (TX_IMAGES - 1)];
                if (m && !m->bad && m->since >= 0 && port_frame - m->since >= 4) { tx_job = m; next = (next + k + 1) & (TX_IMAGES - 1); break; }
            }
            if (!tx_job) return;
            TxImage *m = tx_job;
            m->since = -1;
            m->bad = 1;
            if (!tx_open(&tx_png, m->path)) { tx_job = 0; continue; }
            int s = tx_png.w / m->w;
            if (s < 1 || s > 8 || tx_png.w != s * m->w || tx_png.h != s * m->h) {
                port_printf("[texpack] %s: %dx%d is not 1 to 8 times the original's %dx%d\n", m->path, tx_png.w, tx_png.h, m->w, m->h);
                tx_close(&tx_png); tx_job = 0; continue;
            }
            m->bad = 0;
            m->first = 1;
            while (s > 2 * HN && !(s & 1)) { s /= 2; m->first *= 2; }
            m->s = s; m->bytes = 0;
            for (;; s /= 2) { m->bytes += 64 * s * s * 4; if (s == 1 || s & 1) break; }
            for (int i = 0; i < 32; i++) { tx_job_want[i] = m->want[i] & ~m->have[i]; m->have[i] |= tx_job_want[i]; }
            tx_loaded++;
        }
        TxImage *m = tx_job;
        int fs = m->s * m->first, y = tx_png.y, line = 2048 * 4, in = y % (8 * fs), row = y / (8 * fs);
        int ok = tx_row(&tx_png, tx_band + in * line), done = !ok || tx_png.y == tx_png.h;
        if (!ok) port_printf("[texpack] %s: damaged after %d lines\n", m->path, y);
        if (ok && (in == 8 * fs - 1 || done) && tx_job_want[row])
            for (int k = 0; k < 32; k++) if (tx_job_want[row] >> k & 1 && k * 8 < m->w) {
                if (k * 8 + 8 > m->w) for (int j = 0; j <= in; j++)            /* a tile cut by the image's edge */
                    for (int x = m->w * fs; x < (k + 1) * 8 * fs; x++) for (int c = 0; c < 4; c++) tx_band[j * line + x * 4 + c] = 0;
                for (int j = in + 1; j < 8 * fs; j++) for (int x = 0; x < 8 * fs * 4; x++) tx_band[j * line + k * 8 * fs * 4 + x] = 0;
                m->tile[row * 32 + k] = tx_tile(m, tx_band + k * 8 * fs * 4, line);
                if (tx_tiles_n + m->bytes > tx_tiles_cap) { tx_empty(); done = 1; break; }
            }
        if (done) { tx_close(&tx_png); tx_job = 0; }
    } while (!us || port_time_us() < end);
}

/* ------------------------------------------------------------------ the dump */
typedef struct { u64 key; int w, h, area, last, dirty, asked; const char *path; u32 got[32]; u16 *px; } TxShot;
#define TX_SHOTS 16384
#define TX_BUFS 128
static TxShot *tx_shot[TX_SHOTS]; static int tx_nshot, tx_written;
static u16 *tx_buf[TX_BUFS]; static TxShot *tx_buf_of[TX_BUFS];
static u32 tx_adler_a, tx_adler_b;
typedef struct { u8 *p; u32 bits; int nb, n; } TxOut;
static void tx_put(TxOut *o, u32 v, int n) { o->bits |= v << o->nb; o->nb += n; while (o->nb >= 8) { o->p[o->n++] = o->bits; o->bits >>= 8; o->nb -= 8; } }
static void tx_put_code(TxOut *o, u32 c, int n) { u32 r = 0; for (int i = 0; i < n; i++) r |= (c >> i & 1) << (n - 1 - i); tx_put(o, r, n); }
static void tx_put_sym(TxOut *o, int s) {
    if (s < 144) tx_put_code(o, 0x30 + s, 8); else if (s < 256) tx_put_code(o, 0x190 + s - 144, 9);
    else if (s < 280) tx_put_code(o, s - 256, 7); else tx_put_code(o, 0xC0 + s - 280, 8);
}
static u32 crc32(u32 c, const u8 *p, int n);
static void chunk(int fd, const char *type, const u8 *data, u32 n);
static void be32(u8 *p, u32 v);
/* RGBA, one block of the fixed code; the only matches looked for are the pixel before and the row above */
static int tx_write_png(const char *path, const u16 *px, int w, int h) {
    static u8 raw[256 * (256 * 4 + 1)], z[sizeof raw + sizeof raw / 8 + 64];
    int st = w * 4 + 1, n = st * h;
    u8 *r = raw;
    for (int y = 0; y < h; y++) {
        *r++ = 0;
        for (int x = 0; x < w; x++, r += 4) {
            u32 c = px[y * 256 + x], a = c & 31, b = c >> 5 & 31, d = c >> 10 & 31;
            r[0] = a << 3 | a >> 2; r[1] = b << 3 | b >> 2; r[2] = d << 3 | d >> 2; r[3] = !c ? 0 : c & 0x8000 ? 128 : 255;
        }
    }
    TxOut o = { z, 0, 0, 2 };
    z[0] = 0x78; z[1] = 1; tx_put(&o, 1, 1); tx_put(&o, 1, 2);
    for (int i = 0; i < n; ) {
        int best = 0, dist = 0;
        for (int k = 0; k < 2; k++) {
            int d = k ? st : 4, m = 0;
            if (i < d) continue;
            while (m < 258 && i + m < n && raw[i + m] == raw[i + m - d]) m++;
            if (m > best) { best = m; dist = d; }
        }
        if (best < 4) { tx_put_sym(&o, raw[i++]); continue; }
        static const u16 lb[29] = { 3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,35,43,51,59,67,83,99,115,131,163,195,227,258 };
        static const u8 le[29] = { 0,0,0,0,0,0,0,0,1,1,1,1,2,2,2,2,3,3,3,3,4,4,4,4,5,5,5,5,0 };
        int c = 28; while (lb[c] > best) c--;
        tx_put_sym(&o, 257 + c); tx_put(&o, best - lb[c], le[c]);
        c = 0; int base = 1, ex = 0;
        for (;;) { int e = c < 2 ? 0 : (c >> 1) - 1; if (dist < base + (1 << e)) { ex = e; break; } base += 1 << e; c++; }
        tx_put_code(&o, c, 5); tx_put(&o, dist - base, ex);
        i += best;
    }
    tx_put_sym(&o, 256); if (o.nb) tx_put(&o, 0, 8 - o.nb);
    tx_adler_a = 1; tx_adler_b = 0;
    for (int i = 0; i < n; i++) { tx_adler_a = (tx_adler_a + raw[i]) % 65521; tx_adler_b = (tx_adler_b + tx_adler_a) % 65521; }
    be32(z + o.n, tx_adler_b << 16 | tx_adler_a); o.n += 4;
    int fd = port_create(path);
    if (fd < 0) return 0;
    static const u8 sig[8] = { 137, 'P', 'N', 'G', 13, 10, 26, 10 };
    u8 hd[13]; be32(hd, w); be32(hd + 4, h); hd[8] = 8; hd[9] = 6; hd[10] = hd[11] = hd[12] = 0;
    port_write(fd, sig, 8); chunk(fd, "IHDR", hd, 13); chunk(fd, "IDAT", z, o.n); chunk(fd, "IEND", 0, 0);
    port_close(fd);
    return 1;
}
static char *tx_str(char *o, const char *s) { while (*s) *o++ = *s++; *o = 0; return o; }
static void tx_flush(int b) {                          /* writes buffer b's image and frees it */
    static TxPng png; static u8 row[2048 * 4];
    TxShot *q = tx_buf_of[b];
    u16 *px = tx_buf[b];
    tx_buf_of[b] = 0; q->px = 0; q->dirty = 0;
    if (!q->path) {
        static char path[1200]; char *o = tx_str(path, port_texdump_dir), hex[2] = { 0, 0 };
        *o++ = '/'; *o++ = 'a'; *o++ = '0'; *o++ = "0123456789abcdefghijklmnopqrstuv"[q->area & 31]; *o = 0;      /* the program's name: a00 .. a0l */
        port_mkdir(path);
        *o++ = '/';
        u64 k = q->asked ? q->key ^ TX_SUB : q->key;
        if (q->asked) o = tx_str(o, "sub_");
        for (int i = 60; i >= 0; i -= 4) { hex[0] = "0123456789abcdef"[k >> i & 15]; o = tx_str(o, hex); }
        o = tx_str(o, ".png");
        char *keep = tx_alloc(o - path + 1);
        if (!keep) return;
        memcpy(keep, path, o - path + 1); q->path = keep;
    } else {                                           /* there already: what it shows stays (it may have been painted over) */
        if (tx_open(&png, q->path)) {
            int same = png.w == q->w && png.h == q->h;
            for (int y = 0; same && y < png.h && tx_row(&png, row); y++) for (int x = 0; x < q->w; x++) {
                const u8 *p = row + x * 4;
                if (p[3] >= 64) px[y * 256 + x] = p[0] >> 3 | p[1] >> 3 << 5 | p[2] >> 3 << 10 | (p[3] < 192 ? 0x8000 : 0);
            }
            tx_close(&png);
            if (!same) return;                         /* a larger one: somebody's work */
        }
    }
    if (tx_write_png(q->path, px, q->w, q->h)) tx_written++;
}
static void tx_dump(u64 key, int sub, int w, int h, int u0, int v0, int u1, int v1, int ou, int ov) {
    u32 i = (u32)(key ^ key >> 32) & (TX_SHOTS - 1);
    while (tx_shot[i] && tx_shot[i]->key != key) i = (i + 1) & (TX_SHOTS - 1);
    TxShot *q = tx_shot[i];
    if (!q) {
        if (tx_nshot > TX_SHOTS * 3 / 4 || !(q = tx_alloc(sizeof *q))) return;
        q->key = key; q->w = w; q->h = h; q->asked = sub; q->area = *(u8 *)PORT_VA(0x800BF870u); q->path = tx_file(&tx_old, key);
        tx_shot[i] = q; tx_nshot++;
    }
    for (int ty = v0 >> 3; ty <= v1 >> 3; ty++) for (int tx = u0 >> 3; tx <= u1 >> 3; tx++) {
        if (q->got[ty] >> tx & 1) continue;
        if (!q->px) {
            int b = 0, old = 0;
            for (; b < TX_BUFS && tx_buf_of[b]; b++) if (tx_buf_of[b]->last < tx_buf_of[old]->last) old = b;
            if (b == TX_BUFS) tx_flush(b = old);
            if (!tx_buf[b] && !(tx_buf[b] = tx_alloc(256 * 256 * 2))) return;
            for (int k = 0; k < 256 * 256; k++) tx_buf[b][k] = 0;
            tx_buf_of[b] = q; q->px = tx_buf[b];
        }
        q->got[ty] |= 1u << tx; q->last = port_frame; q->dirty = 1;
        for (int y = ty * 8; y < ty * 8 + 8 && y < h; y++) for (int x = tx * 8; x < tx * 8 + 8 && x < w; x++) {
            int u = ou + x, v = ov + y, c;
            const u16 *r = vram[(tp_y + v) & 511];
            if (tp_depth == 0) c = vram[clut_y][(clut_x + (r[(tp_x + (u >> 2)) & 1023] >> ((u & 3) * 4) & 15)) & 1023];
            else if (tp_depth == 1) c = vram[clut_y][(clut_x + (r[(tp_x + (u >> 1)) & 1023] >> ((u & 1) * 8) & 255)) & 1023];
            else c = r[(tp_x + u) & 1023];
            q->px[y * 256 + x] = c;
        }
    }
}

/* ------------------------------------------------------------------ a drawing command's texture */
static void tx_window(int *lo, int *hi, int mask, int off) {                 /* the texels lo..hi behind the texture window */
    int m = mask * 8, base = (off & mask) * 8, rest = ~m & 255;
    if (!m) return;
    if (*hi - *lo >= rest || (*lo & ~rest) != (*hi & ~rest)) { *lo = base; *hi = base | rest; }
    else { *lo = (*lo & rest) | base; *hi = (*hi & rest) | base; }
}
static void tx_start(void) {
    static int done;
    if (done) return;
    done = 1;
    if (port_texpack_dir) {
        tx_scan(&tx_pack, port_texpack_dir, 0);
        for (tx_tiles_cap = 192u << 20; tx_tiles_cap >= 24u << 20 && !(tx_tiles = tx_pages(tx_tiles_cap)); tx_tiles_cap /= 2) {}
        tx_band = tx_alloc(64 * 2048 * 4);
        if (!tx_band) tx_tiles = 0;
        port_printf("[texpack] %s: %d images, %d MB for them\n", port_texpack_dir, tx_pack.n, tx_tiles ? tx_tiles_cap >> 20 : 0);
    }
    if (port_texdump_dir) { port_mkdir(port_texdump_dir); tx_scan(&tx_old, port_texdump_dir, 0); port_printf("[texpack] dumping to %s (%d images there)\n", port_texdump_dir, tx_old.n); }
}
/* the box of texels (u0, v0) - (u1, v1) of the page use_texture() set */
static void tx_use(int u0, int v0, int u1, int v1) {
    typedef struct { u32 epoch, page, clut, box, win; TxImage *m; int ou, ov; } Seen;
    static Seen seen[4096];
    tx_cur = 0;
    if (!tx_on) return;
    tx_start();
    if (u1 < u0) { u0 = 0; u1 = 255; } if (v1 < v0) { v0 = 0; v1 = 255; }
    if (f60_mid && !port_texpack_dir) return;
    u32 page = tp_x | tp_y << 12 | tp_depth << 24, clut = clut_x | clut_y << 16, box = u0 | v0 << 8 | u1 << 16 | (u32)v1 << 24,
        win = gs.twmx | gs.twmy << 8 | gs.twox << 16 | gs.twoy << 24;
    Seen *c = &seen[((page * 0x9E3779B1u ^ clut * 0x85EBCA6Bu ^ box * 0xC2B2AE35u) >> 20) & 4095];
    int hit = c->epoch == tx_epoch && c->page == page && c->clut == clut && c->box == box && c->win == win;
    tx_window(&u0, &u1, gs.twmx, gs.twox); tx_window(&v0, &v1, gs.twmy, gs.twoy);
    if (!hit) {
        c->epoch = tx_epoch; c->page = page; c->clut = clut; c->box = box; c->win = win; c->m = 0;
        int sh = 2 - tp_depth, x = tp_x + (u0 >> sh), y = tp_y + v0, w = tp_x + (u1 >> sh) - x + 1, h = v1 - v0 + 1, np = tp_depth == 0 ? 16 : tp_depth == 1 ? 256 : 0;
        if (x < 320 || x + w > 1024 || y + h > 512) return;
        TxUp *best = 0; int covered = 0;
        for (int i = 0; i < tx_nup; i++) {
            TxUp *u = &tx_up[i]; int k = 0;
            if (!u->live || !tx_over(x, y, w, h, u->x, u->y, u->w, u->h)) continue;
            int l = u->x > x ? u->x : x, t = u->y > y ? u->y : y, r = u->x + u->w < x + w ? u->x + u->w : x + w, b = u->y + u->h < y + h ? u->y + u->h : y + h;
            covered += (r - l) * (b - t);
            if (!tx_in(x, y, w, h, u->x, u->y, u->w, u->h) || (best && u->w * u->h >= best->w * best->h)) continue;
            while (k < u->holes && !tx_over(x, y, w, h, u->hole[k][0], u->hole[k][1], u->hole[k][2], u->hole[k][3])) k++;
            if (k == u->holes) best = u;
        }
        u64 key = TX_FNV; int ou, ov, W, H, sub = !best;
        if (best) {                                    /* the write's part inside this page */
            int l = best->x > tp_x ? best->x : tp_x, t = best->y > tp_y ? best->y : tp_y;
            int r = best->x + best->w < tp_x + (256 >> sh) ? best->x + best->w : tp_x + (256 >> sh), b = best->y + best->h < tp_y + 256 ? best->y + best->h : tp_y + 256;
            key = tx_hash32(tx_hash32(key, (u32)best->hash), (u32)(best->hash >> 32));
            key = tx_hash32(tx_hash32(tx_hash32(key, tp_depth), (l - best->x) | (t - best->y) << 16), (r - l) | (b - t) << 16);
            ou = (l - tp_x) << sh; ov = t - tp_y; W = (r - l) << sh; H = b - t;
        } else {
            if (covered < w * h) return;               /* partly something else */
            ou = u0; ov = v0; W = u1 - u0 + 1; H = h;
            key = tx_hash32(tx_hash32(key, tp_depth), W | H << 16);
            for (int j = 0; j < H; j++) for (int i = 0; i < W; i++) {
                int u = u0 + i; u16 t = vram[y + j][tp_x + (u >> sh)];
                if (sh) t = t >> ((u & ((1 << sh) - 1)) << (4 - sh)) & (np - 1);
                key = tx_hash(key, &t, 1);
            }
        }
        if (np) { u64 k = tx_clut(np); key = tx_hash32(tx_hash32(key, (u32)k), (u32)(k >> 32)); }
        if (sub) key ^= TX_SUB;
        if (port_texdump_dir && !f60_mid) tx_dump(key, sub, W, H, u0 - ou, v0 - ov, u1 - ou, v1 - ov, ou, ov);
        if (HN > 1 && tx_tiles) c->m = tx_image(key, W, H);
        c->ou = ou; c->ov = ov;
    }
    TxImage *m = c->m;
    if (!m || m->bad) return;
    tx_cur = m; tx_ou = c->ou; tx_ov = c->ov;
    u32 a = (u0 - tx_ou) >> 3, b = (u1 - tx_ou) >> 3, bits = (b >= 31 ? ~0u : (2u << b) - 1) & ~((1u << a) - 1), miss = 0;
    for (int r = (v0 - tx_ov) >> 3; r <= (v1 - tx_ov) >> 3; r++) { m->want[r] |= bits; miss |= bits & ~m->have[r]; }
    if (miss && m->since < 0) m->since = port_frame;
}
static void tx_use_poly(const Vtx *v, int n) {
    int u0 = 255, u1 = 0, v0 = 255, v1 = 0;
    for (int i = 0; i < n; i++) {
        if (v[i].u < u0) u0 = v[i].u; if (v[i].u > u1) u1 = v[i].u;
        if (v[i].v < v0) v0 = v[i].v; if (v[i].v > v1) v1 = v[i].v;
    }
    tx_use(u0, v0, u1 > u0 ? u1 - 1 : u1, v1 > v0 ? v1 - 1 : v1);            /* the last column and line are the edge */
}
/* the pacing's spare time (runtime/main_port.c); us 0: no pacing */
void port_texpack_idle(int us) { if (tx_on && port_texpack_dir) tx_load(us); }
static void tx_vblank(void) {
    if (!port_texdump_dir) return;
    for (int b = 0, n = 0; b < TX_BUFS && n < 2; b++) if (tx_buf_of[b] && port_frame - tx_buf_of[b]->last > 60) { tx_flush(b); n++; }
}
void port_texpack_quit(void) {
    if (!tx_on) return;
    for (int b = 0; b < TX_BUFS; b++) if (tx_buf_of[b]) tx_flush(b);
    if (port_texdump_dir) port_printf("[texpack] %d textures seen, %d files written\n", tx_nshot, tx_written);
    if (port_texpack_dir) port_printf("[texpack] %d images used, %d read, %d KB of tiles, emptied %d times\n", tx_nimg, tx_loaded, tx_tiles_n >> 10, tx_emptied);
}
