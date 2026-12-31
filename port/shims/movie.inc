/* Movies (docs/PORT.md 0.2.8), part of psyq.c after cd_virtual.inc: libcd's streaming calls (St*, CdRead2) over the
 * virtual disc.  After Tombi-Decomp's port2/shims/psyq.c (MIT, same author); the decoder is mdec.c.
 *
 * The ring of StSetRing(addr, n) has the real library's layout, so the game's own readers work on it: n 32-byte sector
 * headers at addr, then n slots of 2016 bytes (a video sector's user data without its header).  A header's id: 0 free,
 * 1 "the ring goes on at 0", 3 a sector of the frame being put together, 2 a whole frame (its first sector), 4 handed to
 * the game by StGetNext (StFreeRing clears it).
 *
 * There is no CD interrupt: every vblank delivers the sectors a double-speed drive reads in that time (150 a second) from
 * the disc image; the audio sectors among them (one in eight) go to audio.c.  StGetNext, with no whole frame yet, lets
 * vblanks pass until there is one.  The end of the file, or --skip-movies (what a run without a window does unless --movies
 * asks for them): a frame number past the end of every movie, and the players take their "movie finished" path. */
typedef struct { u16 id, type, chunk, chunks; u32 frame, bytes; u16 w, h; u32 pad[2]; } StHead;
enum { ST_SLOT = 2016 };
int port_movies = -1;                                    /* --movies 1, --skip-movies 0; -1: only with a window */
static StHead *st_ring;
static int st_n, st_wr, st_first, st_rd, st_on, st_over, st_lba, st_budget, st_none, st_handed, st_vb0;
static u8 *st_last;                                      /* the frame StGetNext handed out, for DecDCTvlc */
static int st_last_w, st_last_h, st_last_bytes;
static StHead st_end_head;
static u32 st_end_frame[16];
static u8 st_sec[2352];
static int st_have;                                      /* st_sec waits for room in the ring */

void port_call_game(void *fn) { cd_call(fn, 0, 0); }
static u8 *st_slot(int i) { return (u8 *)(st_ring + st_n) + i * ST_SLOT; }
static int st_skip(void) { extern int port_window; return port_movies < 0 ? !port_window : !port_movies; }
void StClearRing(void) {
    if (st_ring) for (int i = 0; i < st_n; i++) st_ring[i].id = 0;
    st_wr = st_first = st_rd = st_over = st_budget = st_have = 0;
    st_last = 0;
}
void StSetRing(void *a, int n) { st_ring = a; st_n = n; StClearRing(); }
void StUnSetRing(void) {
    if (st_on) port_printf("[port] movie: %d frames in %d vblanks (frame %d)\n", st_handed, port_frame - st_vb0, port_frame);
    st_on = 0; st_ring = 0;
}
void StSetStream(int mode, int start, int end, void *ready, void *finished) {}
void StSetMask(int a, int b, int c) {}
int CdRead2(int mode) {
    u8 m = (u8)mode;
    CdControl(14 /* Setmode */, &m, 0);
    if (cd_target_pending) { cd_pos = cd_target; cd_target_pending = 0; }
    cd_reading = 0;
    st_lba = cd_pos; st_on = 1; st_over = st_budget = st_have = st_none = st_handed = 0; st_vb0 = port_frame;
    { extern void port_xa_reset(void); port_xa_reset(); }
    port_printf("[port] movie at lba %d%s (frame %d)\n", st_lba, st_skip() ? ": skipped" : "", port_frame);
    return 1;
}
/* one sector on; 0: the ring is full */
static int st_sector(void) {
    if (!st_have) {
        CdFile *f = cd_find_lba(st_lba);
        int raw = f && f->img_lba >= 0 && img_ssize == 2352 && img_read(f->img_lba + st_lba - f->lba, st_sec);
        if (!f || (!raw && port_cd_read_sectors(st_lba, 1, st_sec + 24, 2048))) { st_over = 1; return 1; }
        st_lba++;
        cd_pos = st_lba;
        if (raw && img_doff == 24 && (st_sec[18] & 0x24) == 0x24) {
            extern void port_xa_sector(const u8 *raw);
            port_xa_sector(st_sec);
            return 1;
        }
        if (raw && img_doff != 24) for (int i = 0; i < 2048; i++) st_sec[24 + i] = st_sec[img_doff + i];
        st_have = 1;
    }
    const StHead *h = (const StHead *)(st_sec + 24);
    if (h->id != 0x0160 || h->type != 0x8001 || !h->chunks || h->chunks >= st_n) {      /* not video: the audio of an .iso */
        st_have = 0;
        if (++st_none > 64) st_over = 1;
        return 1;
    }
    st_none = 0;
    if (h->chunk == 0) {                                 /* room for the whole frame, in one piece? */
        int at = st_wr = st_first;
        if (st_n - at - 1 < h->chunks) {
            if (at < st_n && st_ring[at].id) return 0;
            at = 0;
        }
        for (int i = 0; i < h->chunks; i++) if (st_ring[at + i].id) return 0;
        if (at != st_wr && st_wr < st_n) st_ring[st_wr].id = 1;
        st_wr = st_first = at;
    } else if (h->chunk != st_wr - st_first || st_wr == st_first || h->frame != st_ring[st_first].frame) {     /* a damaged frame */
        for (int i = st_first; i < st_wr; i++) st_ring[i].id = 0;
        st_wr = st_first; st_have = 0;
        return 1;
    }
    st_ring[st_wr] = *h;
    st_ring[st_wr].id = 3;
    u32 *d = (u32 *)st_slot(st_wr); const u32 *s = (const u32 *)(st_sec + 24 + 32);
    for (int i = 0; i < ST_SLOT / 4; i++) d[i] = s[i];
    st_wr++;
    st_have = 0;
    if (h->chunk == h->chunks - 1) { st_ring[st_first].id = 2; st_first = st_wr; }
    return 1;
}
static void st_vblank(void) {
    if (!st_on || !st_ring || st_over || st_skip()) return;
    int hz = port_hz > 0 ? port_hz : 60;
    st_budget += (cd_mode & 0x80) ? 150 : 75;
    if (st_budget > hz * st_n) st_budget = hz * st_n;
    for (; st_budget >= hz && !st_over && st_sector(); ) st_budget -= hz;
}
int StGetNext(void **a, void **b) {
    while (st_on && st_ring && !st_skip()) {
        if (st_rd >= st_n) st_rd = 0;
        if (st_ring[st_rd].id == 1) { st_ring[st_rd].id = 0; st_rd = 0; }
        StHead *h = &st_ring[st_rd];
        if (h->id == 2) {
            h->id = 4;
            *a = st_last = st_slot(st_rd); *b = h;
            st_last_w = h->w; st_last_h = h->h; st_last_bytes = h->chunks * ST_SLOT;
            if ((int)h->bytes > 0 && (int)h->bytes < st_last_bytes) st_last_bytes = (int)h->bytes;
            st_handed++;
            return 0;
        }
        if (st_over) break;
        port_vblank();                                   /* the drive goes on while the game waits */
    }
    st_end_head.frame = 0x7FFFFFFF;
    st_end_head.w = 320; st_end_head.h = 240;
    *a = st_end_frame; *b = &st_end_head;
    return 0;
}
int StFreeRing(void *base) {
    if (!st_ring || base == (void *)st_end_frame) return 0;
    int i = (int)((u8 *)base - st_slot(0)) / ST_SLOT;
    if (i < 0 || i >= st_n || st_ring[i].id != 4) return 1;
    int n = st_ring[i].chunks;
    for (int k = 0; k < n && i + k < st_n; k++) st_ring[i + k].id = 0;
    st_rd = i + n;
    return 0;
}
/* the picture DecDCTvlc is asked to decode; 0: not one of StGetNext's */
int port_st_frame_dims(const void *bs, int *w, int *h, int *bytes) {
    if (bs == (const void *)st_end_frame) { *w = *h = 0; *bytes = sizeof st_end_frame; return 1; }
    if (!st_last || bs != (const void *)st_last) return 0;
    *w = st_last_w; *h = st_last_h; *bytes = st_last_bytes;
    return 1;
}
static void st_rw(void) {
    PORT_RW(st_ring); PORT_RW(st_n); PORT_RW(st_wr); PORT_RW(st_first); PORT_RW(st_rd); PORT_RW(st_on); PORT_RW(st_over); PORT_RW(st_lba);
    PORT_RW(st_budget); PORT_RW(st_none); PORT_RW(st_handed); PORT_RW(st_last); PORT_RW(st_last_w); PORT_RW(st_last_h); PORT_RW(st_last_bytes);
    PORT_RW(st_sec); PORT_RW(st_have);
}

/* MOVIE/LOGO.STR, which the boot executable plays before it loads MAIN.EXE (src/boot/boot.c f_PlayBootMovie); the port starts
 * with MAIN.EXE, so it plays it itself, in memory MAIN.EXE does not use yet.  Start or Cross skips it. */
static u16 *logo_px;
static int logo_x, logo_y, logo_w, logo_h;
static void logo_column(void) {
    s16 r[4] = { (s16)logo_x, (s16)logo_y, 16, (s16)logo_h };
    extern int LoadImage(void *r, u32 *p);
    extern void DecDCTout(u32 *buf, int words);
    LoadImage(r, (u32 *)logo_px);
    if ((logo_x += 16) < logo_w) DecDCTout((u32 *)logo_px, 8 * logo_h);
}
void port_logo_movie(void) {
    extern u16 port_pad_buttons[2];
    extern void DecDCTvlc(u32 *bs, u32 *buf), DecDCTin(u32 *buf, int mode), DecDCTout(u32 *buf, int words), SetDispMask(int m);
    extern void *PutDispEnv(void *env);
    u8 *mem = (u8 *)0x80180000u;
    CdlFILE file; u32 *bs; StHead *h; u8 speed = 0x80;
    int page = 0, n = 0;
    if (st_skip() || !CdSearchFile(&file, "\\MOVIE\\LOGO.STR;1")) return;
    if (port_disc_read_file("SCUS_944.54", mem, 0x30000) > 0x1AC0 && *(u32 *)(mem + 0x1ABC) == 0x24020001u) return;    /* Tomba2Edit's
                                                            "boot straight to the title": the call to the logo is gone */
    for (int i = 0; i < 0x30000; i++) mem[i] = 0;
    logo_px = (u16 *)(mem + 0x30000);
    StSetRing(mem, 32);
    CdControl(2, file.pos, 0);
    CdControl(14, &speed, 0);
    CdRead2(0x1C0);
    { extern void *DecDCToutCallback(void *f); DecDCToutCallback((void *)logo_column); }
    while (!StGetNext((void **)&bs, (void **)&h) && h->frame < 250 && !(port_pad_buttons[0] & 0x4008)) {
        logo_x = 0; logo_y = page ? 256 : 0; logo_w = h->w; logo_h = h->h;
        DecDCTvlc(bs, (u32 *)(mem + 0x20000));
        StFreeRing(bs);
        DecDCTin((u32 *)(mem + 0x20000), 0);
        DecDCTout((u32 *)logo_px, 8 * logo_h);
        VSync(0);
        s16 env[10] = { 0, (s16)logo_y, 320, 240, 0, 8, 256, 224, 0, 0 };
        PutDispEnv(env);
        if (++n == 2) SetDispMask(1);
        page ^= 1;
    }
    { extern void *DecDCToutCallback(void *f); DecDCToutCallback(0); }
    SetDispMask(0);
    { extern int ClearImage(void *r, u8 a, u8 b, u8 c); s16 all[4] = { 0, 0, 320, 512 }; ClearImage(all, 0, 0, 0); }
    StUnSetRing();
    CdControl(9, 0, 0);
    { extern void port_xa_reset(void); port_xa_reset(); }
    for (int i = 0; i < 0x40000; i++) mem[i] = 0;
}
