/* Edited discs (docs/PORT.md 0.2.9): Tomba2Edit and other tools change data, single instructions and whole routines of
 * MAIN.EXE and the overlays.  Data needs nothing (the native C reads the disc's own data in RAM); a routine whose code
 * differs from the retail disc's must run as it is on this disc, in the MIPS interpreter, and so must every routine that
 * calls it directly, since native C calls native C without asking.  port_lookup_func answers "no native code" for them. */
#include "port_runtime.h"

unsigned char *port_func_edited;
static unsigned char checked[64];                        /* per overlay */
static int main_edited;
int port_disc_read_file(const char *rel, void *buf, int max);
extern int port_disc_mode;
#ifdef __wasm__
u32p port_host_pages(u32p n);
#define mc_pages(n) ((void *)port_host_pages(n))
#else
void *port_pages(unsigned n);
#define mc_pages(n) port_pages(n)
#endif

static u32p fnv(const unsigned char *b, int n) { u32p h = 0x811C9DC5u; for (int i = 0; i < n; i++) h = (h ^ b[i]) * 0x01000193u; return h; }
static int first_at(u32p a) {
    int lo = 0, hi = port_funcmap_count;
    while (lo < hi) { int m = (lo + hi) / 2; if (port_funcmap[m].addr < a) lo = m + 1; else hi = m; }
    return lo;
}
static int edited_at(u32p a, int ovl) {                  /* a routine of MAIN or of this overlay */
    for (int i = first_at(a); i < port_funcmap_count && port_funcmap[i].addr == a; i++)
        if (port_func_edited[i] && (port_funcmap[i].ovl == ovl || !port_funcmap[i].ovl)) return 1;
    return 0;
}
/* the program's own routines: edited ones, then their callers, theirs, ...; code: its bytes, loaded at vram */
static int mark(int ovl, const unsigned char *code, int n, u32p vram, int *own) {
    int count = 0, more = 1;
    *own = 0;
    for (int i = 0; i < port_funcmap_count; i++) {
        const PortFunc *f = &port_funcmap[i];
        if (f->ovl != ovl || !f->size) continue;
        u32p off = f->addr - vram;
        if (off + f->size > (u32p)n || fnv(code + off, (int)f->size) != f->hash) { port_func_edited[i] = 1; count++; ++*own; }
    }
    while (more) {
        more = 0;
        for (int i = 0; i < port_funcmap_count; i++) {
            const PortFunc *f = &port_funcmap[i];
            if (f->ovl != ovl || port_func_edited[i]) continue;
            const unsigned char *p = code + (f->addr - vram);
            for (u32p k = 0; k + 4 <= f->size; k += 4) {
                u32p w = p[k] | p[k + 1] << 8 | p[k + 2] << 16 | (u32p)p[k + 3] << 24;
                if (w >> 27 == 1 && edited_at(0x80000000u | (w & 0x3FFFFFFu) << 2, ovl)) { port_func_edited[i] = 1; count++; more = 1; break; }
            }
        }
    }
    return count;
}
static int start(void) { return port_func_edited || (port_func_edited = mc_pages((u32p)port_funcmap_count)) != 0; }

/* MAIN.EXE is not the retail file: 1 when it is an edited USA one (most of its routines are where and what they were) */
int port_modcheck_main(const unsigned char *exe, int n) {
    int total = 0, own = 0, all;
    if (n < 0x800 || *(const u32p *)(exe + 0x18) != port_ovls[0].vram || !start()) return 0;
    for (int i = 0; i < port_funcmap_count; i++) total += !port_funcmap[i].ovl;
    all = mark(0, exe + 0x800, n - 0x800, port_ovls[0].vram, &own);
    if (own * 4 > total) return 0;                       /* another version of the game */
    main_edited = all;
    port_printf("[port] this disc was edited: %d routines of MAIN.EXE differ, %d of %d run from the disc\n", own, all, total);
    return 1;
}
/* an overlay is being read: compare its file with the retail one */
void port_modcheck_ovl(int i) {
    static unsigned char *buf;
    enum { MAX = 0x100000 };
    if (!port_disc_mode || i < 1 || i >= 64 || checked[i]) return;
    checked[i] = 1;
    if (!buf && !(buf = mc_pages(MAX))) return;
    int n = port_disc_read_file(port_ovls[i].file, buf, MAX), own, all;
    if (n <= 0) return;
    int same = n == port_ovls[i].size && fnv(buf, n) == port_ovls[i].hash;
    if ((same && !main_edited) || !start()) return;
    all = mark(i, buf, n, port_ovls[i].vram, &own);
    if (!same) port_printf("[port] %s was edited: %d routines differ, %d run from the disc\n", port_ovls[i].file, own, all);
}
