/* --rewind-mb N (docs/PORT.md 0.2.3): while the rewind button is held the game goes back in time, one vblank per vblank;
 * let go and it plays on from there.  After Tombi-Decomp's port2/runtime/rewind.c (MIT, same author): a list of the
 * memory the game's future depends on, a copy of the newest state, and a ring of XOR differences that lead back from it.
 *
 * What a state is: the PS1's RAM, scratchpad and I/O page; the native stacks and saved registers of the game's threads;
 * VRAM and the GPU's drawing state; the GTE registers; the emulated SPU with its memory, banks and sequences; the XA
 * queue; the disc's position and mode; the BIOS events; rand()'s seed; the overlays in memory.  Each file names its own
 * part (port_*_rw -> port_rw_add).  Not part of it: the window, the options, the memory cards (what was saved stays).
 *
 * When: at the start of every vblank, wherever the game waits for it.  The work is done on a stack of its own
 * (threads.c port_rw_run), so every game thread, main() included, is parked with its registers on its stack: Tomba! 2's
 * main() runs in the interpreter, whose registers live there.  Not while a memory card file is open: a save that is cut
 * in two by going back would be left half written. */
#include "port_runtime.h"

typedef unsigned char u8; typedef unsigned int u32;
void *memcpy(void *d, const void *s, unsigned int n);

int port_rewind_mb;               /* 0: off, nothing is kept */
int port_rewind_held;             /* pad.c */
int port_rewind_active;           /* this vblank went back: audio.c is silent */

#define BLK 256
#define MAXREG 192
#define REF_MAX (24u << 20)
#define RING_MAX (64u << 20)
#define MAXREC 16384
static struct { u8 *p; u32 n, off; int kind, arg; } reg[MAXREG];
static int nreg;
static u32 total;
/* the newest state; the records; the record being written.  Asked of the system when the first state is taken: as plain
   arrays they pushed the Windows program's image (it starts at 0x10000000) over the scratchpad's address, 0x1F800000 */
static u8 *ref, *ring, *tmp;
#define TMP_MAX (REF_MAX / 4 * 5)
#ifdef __wasm__
static u8 pages[REF_MAX + RING_MAX + TMP_MAX] __attribute__((aligned(16)));
static void *port_pages(u32 n) { return pages; }
#else
void *port_pages(u32 n);          /* sys_*.c: zeroed memory, 0 when there is none */
#endif
static u32 ring_cap, roff[MAXREC], rlen[MAXREC], kept;
static int rfirst, rcount, have_ref, back = -1;           /* back: vblanks gone back while held, -1 = playing */

void port_rw_add(void *p, u32 n, int kind, int arg) {
    if (nreg == MAXREG || total + n + BLK > REF_MAX) port_fatal("rewind: too much state (%d regions, %u bytes)", nreg, total + n);
    reg[nreg].p = p; reg[nreg].n = n; reg[nreg].kind = kind; reg[nreg].arg = arg; reg[nreg].off = total;
    total += (n + BLK - 1) / BLK * BLK;
    nreg++;
}

static int differ(const u8 *a, const u8 *b, u32 n) {
    u32 i = 0;
    if (!(((unsigned long)a | (unsigned long)b) & 3))
        for (; i + 16 <= n; i += 16) {
            const u32 *x = (const u32 *)(a + i), *y = (const u32 *)(b + i);
            if ((x[0] ^ y[0]) | (x[1] ^ y[1]) | (x[2] ^ y[2]) | (x[3] ^ y[3])) return 1;
        }
    for (; i < n; i++) if (a[i] != b[i]) return 1;
    return 0;
}
/* the XOR of a and b, packed: c < 0x80: c + 1 bytes follow; else c - 0x7F zero bytes */
static u32 pack(const u8 *a, const u8 *b, u32 n, u8 *o) {
    u32 i = 0, k = 0;
    while (i < n) {
        u32 r = 0;
        if (a[i] == b[i]) {
            while (i + r < n && r < 128 && a[i + r] == b[i + r]) r++;
            o[k++] = 0x7F + r;
        } else {
            u32 at = k++;
            while (i + r < n && r < 128 && (a[i + r] != b[i + r] || (i + r + 1 < n && a[i + r + 1] != b[i + r + 1]))) { o[k++] = a[i + r] ^ b[i + r]; r++; }
            o[at] = r - 1;
        }
        i += r;
    }
    return k;
}
static u32 unpack(u8 *d, u32 n, const u8 *s) {
    u32 i = 0, k = 0;
    while (i < n) {
        u32 c = s[k++];
        if (c >= 0x80) i += c - 0x7F; else for (u32 r = 0; r <= c && i < n; r++) d[i++] ^= s[k++];
    }
    return k;
}

static void drop_oldest(void) { kept -= rlen[rfirst]; rfirst = (rfirst + 1) % MAXREC; rcount--; }
/* room for a record after the newest one; the oldest ones in the way go */
static u8 *ring_place(u32 len) {
    u32 at;
    if (len > ring_cap) return 0;
    for (;; drop_oldest()) {
        if (!rcount) { at = 0; break; }
        if (rcount == MAXREC) continue;
        int nw = (rfirst + rcount - 1) % MAXREC;
        u32 o = roff[rfirst], e = roff[nw] + rlen[nw];
        if (o < e) {                                   /* they lie in [o, e) */
            if (e + len <= ring_cap) { at = e; break; }
            if (len <= o) { at = 0; break; }
        } else if (e + len <= o) { at = e; break; }    /* they went round: free between e and o */
    }
    int k = (rfirst + rcount++) % MAXREC;
    roff[k] = at; rlen[k] = len; kept += len;
    return ring + at;
}

extern int port_threads_rw_save(void);
extern void port_threads_rw_load(void);
extern u32 port_threads_rw_low(int which, u32 n);
/* where the used part of a region begins (a stack: at its saved stack pointer; what is below is nobody's) */
static u32 used_from(int r) { return reg[r].kind == PORT_RW_STACK ? port_threads_rw_low(reg[r].arg, reg[r].n) / BLK * BLK : 0; }

static void take(void) {
    u32 k = 0;
    if (!port_threads_rw_save()) {
        static int said;
        if (!said++) port_printf("[rewind] frame %d: a thread's stack is too deep, no state\n", port_frame);
        return;
    }
    for (int r = 0; r < nreg; r++)
        for (u32 i = used_from(r); i < reg[r].n; i += BLK) {
            u32 L = reg[r].n - i < BLK ? reg[r].n - i : BLK, id = (reg[r].off + i) / BLK;
            u8 *live = reg[r].p + i, *old = ref + reg[r].off + i;
            if (have_ref) {
                if (!differ(live, old, L)) continue;
                memcpy(tmp + k, &id, 4); k += 4;
                k += pack(live, old, L, tmp + k);
            }
            memcpy(old, live, L);
        }
    if (!have_ref) { have_ref = 1; return; }
    u8 *d = ring_place(k);
    if (d) memcpy(d, tmp, k); else rcount = 0, kept = 0;      /* more than the ring holds: the history starts again */
}
/* ref goes one record back */
static int undo(void) {
    if (!rcount) return 0;
    int nw = (rfirst + rcount - 1) % MAXREC, r = 0;
    const u8 *s = ring + roff[nw], *end = s + rlen[nw];
    while (s < end) {
        u32 id; memcpy(&id, s, 4); s += 4;
        u32 at = id * BLK;
        while (r + 1 < nreg && reg[r + 1].off <= at) r++;     /* the records are in the regions' order */
        u32 left = reg[r].off + reg[r].n - at;
        s += unpack(ref + at, left < BLK ? left : BLK, s);
    }
    kept -= rlen[nw]; rcount--;
    return 1;
}
static void restore(void) {
    extern void port_gpu_rw_restored(int side, u32 off, u32 n);
    for (int r = 0; r < nreg; r++)                /* the thread table comes first: used_from() reads the restored one */
        for (u32 i = used_from(r); i < reg[r].n; i += BLK) {
            u32 L = reg[r].n - i < BLK ? reg[r].n - i : BLK;
            u8 *live = reg[r].p + i, *old = ref + reg[r].off + i;
            if (!differ(live, old, L)) continue;
            memcpy(live, old, L);
            if (reg[r].kind == PORT_RW_VRAM) port_gpu_rw_restored(reg[r].arg, i, L);
        }
    port_threads_rw_load();
}
static void go_back(void) { restore(); }

static int setup(void) {
    extern void port_threads_rw(void), port_psyq_rw(void), port_gpu_rw(void), port_sound_rw(void), port_audio_rw(void),
        port_card_rw(void), port_gte_rw(void), port_libc_rw(void), port_pad_rw(void), port_lookup_rw(void), port_ws_rw(void);
    port_threads_rw();
    port_rw_add((void *)PSX_RAM_BASE, PSX_RAM_SIZE, 0, 0);
    port_rw_add((void *)PSX_SPAD_BASE, PSX_SPAD_SIZE, 0, 0);
    if (port_ws_pad) port_rw_add((void *)PORT_WS_PACKETS, 2 * PORT_WS_PACKETS_HALF, 0, 0);
    port_psyq_rw(); port_gpu_rw(); port_card_rw(); port_gte_rw(); port_libc_rw(); port_pad_rw(); port_lookup_rw(); port_ws_rw();
    port_audio_rw(); port_sound_rw();
    ring_cap = (u32)port_rewind_mb << 20;
    if (ring_cap > RING_MAX) ring_cap = RING_MAX;
    ref = port_pages(REF_MAX + RING_MAX + TMP_MAX);
    if (!ref) { port_printf("[rewind] no memory for the history: off\n"); port_rewind_mb = 0; return 0; }
    ring = ref + REF_MAX; tmp = ring + RING_MAX;
    port_printf("[rewind] %d regions, %u KB a state, a history of %u MB\n", nreg, total >> 10, ring_cap >> 20);
    return 1;
}

/* psyq.c port_vblank, before anything else of the vblank.  After port_rw_run the caller may be another moment of the
   game: nothing here may count on its locals. */
void port_rewind_vblank(void) {
    extern int port_card_busy(void);
    extern void port_rw_run(void (*fn)(void));
    port_rewind_active = 0;
    if (port_rewind_mb <= 0) return;
    if (!nreg && !setup()) return;
    if (port_card_busy()) { back = -1; return; }
    if (port_rewind_held && have_ref) {
        if (back < 0) port_printf("[rewind] frame %d: going back (%d states, %u KB)\n", port_frame, rcount + 1, kept >> 10);
        if (back < 0) back = 0; else if (undo()) back++;
        port_rewind_active = 1;
        port_rw_run(go_back);
        return;
    }
    if (back >= 0) {
        port_printf("[rewind] frame %d: went back %d vblanks, %d states left\n", port_frame, back, rcount + 1);
        back = -1;
    }
    port_rw_run(take);
}
