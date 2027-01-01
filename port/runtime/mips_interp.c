/* Fallback for game code that has no C yet: a small R3000 interpreter that runs the retail machine code where it
 * lies in PS1 RAM (MAIN from the EXE image, overlays as the game itself loaded them).  From Tombi-Decomp's port/
 * (MIT, same author).
 *
 * The address space is the same for native and interpreted code, so loads and stores are plain host memory
 * accesses.  A jal/jalr to a function the port has natively (port_lookup / port_libmap: game C, shims) calls it
 * with cdecl, passing $a0-$a3 and the first four stack arguments, and takes $v0/$v1 from eax/edx.  A native
 * caller enters through port_mips_entry (call thunks, the SIGSEGV trampoline), which hands over its eight
 * argument words.  COP2 goes to the software GTE (runtime/gte.c).  Load delay slots are not modelled
 * (compiled code does not depend on them); branch delay slots are. */
#include "port_runtime.h"

typedef unsigned int u32; typedef int s32; typedef unsigned short u16; typedef short s16;
typedef unsigned char u8; typedef signed char s8; typedef unsigned long long u64; typedef long long s64;
/* A KUSEG RAM address (0x10000-0x1FFFFF: the game's own 0xFFFFFF masks, e.g. in the overlay code it draws with)
   is served from the KSEG0 view, which is always mapped.  The KUSEG mirror is not (Windows keeps its own memory
   there), so an interpreted access there must never touch host memory; the count shows in port_low_report. */
unsigned long port_interp_kuseg;
/* (and RAM is mirrored four times in the first 8 MB of KUSEG / KSEG0 / KSEG1, as on the console: an access at
   0x80200000 reads 0x80000000) */
static inline u32 ma(u32 a) {
    if (a < 0x200000u) {   /* KUSEG RAM, page 0 too (the kernel area: a store through a null pointer + 0xA in attract
                              mode, frame 5771, went to the host's page 0, emulated on Windows) */
        port_interp_kuseg++;
        return a | 0x80000000u;
    }
    if (a - 0x800000u < 2 * PORT_WS_PACKETS_HALF && port_ws_pad) return a | 0x80000000u;    /* a masked --widescreen packet */
    if ((a & 0x1FFFFFFFu) - 0x200000u < 0x600000u && (a >> 29 == 0 || a >> 29 == 4 || a >> 29 == 5))
        return 0x80000000u | (a & 0x1FFFFFu);
    return a;
}
#define MA(a) ma(a)
/* KUSEG pointer cells: the game keeps its primitive buffer pointer masked with 0xFFFFFF (main() = func_80050B08,
   kept interpreted by gen_t2.py STAY_RETAIL: `D_800BF544 = (D_800BFE68 + i * 0x14000) & 0xFFFFFF` every frame) and the native C draws through
   it.  The port stores the KSEG0 view of the same byte instead, so native code never touches 0x10000-0x1FFFFF (on
   Windows the host has its own memory there); the 24-bit OT links the native C stores are masked by gen_t2.py
   (kuseg_link_stores) and DrawOTag ignores the 0x80 an interpreted link store can leave in a tag's length byte. */
static inline u32 kcell(u32 a, u32 v) {
    if (a != port_va_packet_cell) return v;
    if (port_ws_pad) {      /* the start of a buffer: ours, with room for the wider frame (port_runtime.h) */
        if ((v & 0x1FFFFFFFu) == (port_va_packets & 0x1FFFFFFFu)) return PORT_WS_PACKETS;
        if ((v & 0x1FFFFFFFu) == (port_va_packets & 0x1FFFFFFFu) + 0x14000) return PORT_WS_PACKETS + PORT_WS_PACKETS_HALF;
    }
    return v - 0x10000u < 0x1F0000u ? v | 0x80000000u : v;
}
/* `cursor < end - N` with the end of the buffer masked with 0xFFFFFF: A03's trolley trail and A04's f_DrawFallingSnow draw
   only while there is room.  The cursor is a KSEG0 address here, so as it stands the test always failed */
static inline u32 room_test(u32 a, u32 b) {
    if (b - 0xC0000u < 0x28000u && a >= 0x80000000u && a == *(u32 *)port_va_packet_cell) return port_ws_pad || (a & 0xFFFFFFu) < b;
    return a < b;
}

void port_gte_op(unsigned long op);
void port_gte_mtc2(int reg, unsigned long v);
unsigned long port_gte_mfc2(int reg);
void port_gte_ctc2(int reg, unsigned long v);
unsigned long port_gte_cfc2(int reg);

#define RA_SENTINEL 0xFFFFFFF0u
#define MIPS_STACK_WORDS 4096

int port_interp = 1;
typedef u64 (*NativeFn)(u32, u32, u32, u32, u32, u32, u32, u32);
int port_mips_trace;             /* --trace-interp: log every interpreted entry */
static int calls_interp;

/* native code for a retail address: game C (funcmap) or a shim (libmap), both behind port_lookup */
static void *native_for(u32 a) { return port_lookup(a); }
/* a Psy-Q function that touches hardware and has no shim: never interpreted, a logged stub */
static int is_lib_without_shim(u32 a) { return port_is_lib_addr(a) && !native_for(a); }

static u32 lwl(u32 a, u32 rt) {
    u32 w = *(u32 *)MA(a & ~3u); int s = a & 3;
    return (rt & (0x00FFFFFFu >> (s * 8))) | (w << (24 - s * 8));
}
static u32 lwr(u32 a, u32 rt) {
    u32 w = *(u32 *)MA(a & ~3u); int s = a & 3;
    return (rt & (0xFFFFFF00u << (24 - s * 8))) | (w >> (s * 8));
}
static void swl(u32 a, u32 rt) {
    u32 *p = (u32 *)MA(a & ~3u); int s = a & 3;
    *p = (*p & (0xFFFFFF00u << (s * 8))) | (rt >> (24 - s * 8));
}
static void swr(u32 a, u32 rt) {
    u32 *p = (u32 *)MA(a & ~3u); int s = a & 3;
    *p = (*p & (0x00FFFFFFu >> (24 - s * 8))) | (rt << (s * 8));
}

/* A busy-wait: a short backward loop that only reads memory through base registers the loop does not change and
   stores nothing (the game's frame pacing `while (vblank_count < wanted) ;` in main(), CD / GPU status polls).  On the
   console an interrupt ends it; here each pass of such a loop is one emulated vblank (port_vblank). */
static u32 spin_cache[64][2];   /* (branch address, 1 + verdict) */
static int is_spin(u32 top, u32 br) {
    u32 slot = (br >> 2) & 63;
    if (spin_cache[slot][0] == br) return spin_cache[slot][1] - 1;
    int loads = 0, ok = 1;
    u32 written = 0, bases = 0;
    for (u32 a = top; a <= br + 4; a += 4) {
        u32 i = *(u32 *)a, op = i >> 26, rs = (i >> 21) & 31, rt = (i >> 16) & 31, rd = (i >> 11) & 31;
        if (op >= 0x20 && op <= 0x26) { loads++; bases |= 1u << rs; written |= 1u << rt; }
        else if (op >= 0x28 && op <= 0x2E) ok = 0;                 /* a store: real work */
        else if (op == 0x03 || op == 0x02 || (op == 0 && ((i & 63) == 8 || (i & 63) == 9))) ok = 0;   /* calls / jumps */
        else if (op == 0 && i) written |= 1u << rd;
        else if (op >= 0x08 && op <= 0x0F) written |= 1u << rt;
    }
    int v = ok && loads && !(bases & written);
    spin_cache[slot][0] = br; spin_cache[slot][1] = 1 + v;
    return v;
}
unsigned long port_spin_vblanks;


/* --interp-profile FILE (docs/PORT.md 0.6): per interpreted pc, the instructions executed and the calls entered
   there, keyed by the program resident at that address (0 = MAIN, else an index into port_ovls); written as CSV at
   exit (port_interp_profile_write), mapped to functions offline by tools/port_hot.py.  Inert without the flag. */
const char *port_interp_profile;
#define PROF_BITS 19
typedef struct { u32 pc; u32 prog; u32 calls; u32 pad; u64 insns; } ProfEnt;
static ProfEnt prof[1u << PROF_BITS];
static int prof_full;
int port_ovl_index_at(u32 pc);   /* sys_lookup.c */
static int port_snprintf(char *b, int n, const char *f, ...) {
    __builtin_va_list ap; __builtin_va_start(ap, f); int r = port_vsnprintf(b, n, f, ap); __builtin_va_end(ap); return r;
}
static ProfEnt *prof_at(u32 pc) {
    u32 prog = (u32)port_ovl_index_at(pc) + 1;   /* +1: 0 marks an empty slot */
    u32 h = ((pc >> 2) * 0x9E3779B1u ^ prog * 0x85EBCA6Bu) >> (32 - PROF_BITS);
    for (u32 n = 0; n < (1u << PROF_BITS); n++, h = (h + 1) & ((1u << PROF_BITS) - 1)) {
        ProfEnt *e = &prof[h];
        if (e->pc == pc && e->prog == prog) return e;
        if (!e->prog) { e->pc = pc; e->prog = prog; return e; }
    }
    prof_full = 1; return &prof[0];
}
void port_interp_profile_write(void) {
    if (!port_interp_profile) return;
    int fd = port_create(port_interp_profile);
    if (fd < 0) { port_printf("[port] --interp-profile: cannot create %s\n", port_interp_profile); return; }
    static char buf[1 << 16]; int k = 0;
    k += port_snprintf(buf + k, (int)sizeof buf - k, "pc,prog,calls,insns\n");
    for (u32 i = 0; i < (1u << PROF_BITS); i++) {
        ProfEnt *e = &prof[i];
        if (!e->prog) continue;
        const char *pn = e->prog - 1 < (u32)port_ovls_count ? port_ovls[e->prog - 1].name : "?";
        k += port_snprintf(buf + k, (int)sizeof buf - k, "%08x,%s,%u,%llu\n", e->pc, pn, e->calls, e->insns);
        if (k > (int)sizeof buf - 128) { port_write(fd, buf, k); k = 0; }
    }
    if (k) port_write(fd, buf, k);
    port_close(fd);
    port_printf("[port] interpreter profile written to %s%s\n", port_interp_profile, prof_full ? " (table full: incomplete)" : "");
}
u32 port_mips_cur_pc, port_mips_cur_entry;   /* for the fault report */
u32 port_watch_pc;                         /* --watch-pc ADDR: print the registers each time the interpreter reaches ADDR */
/* --widescreen: is this `sltiu rt, rs, 320` a screen-X cull?  All of them test a halfword of a packet; the three loops
   over the screen's columns (`(u16)x < 320`: area transitions, the ending pictures) have an andi right before. */
static int ws_cull(u32 pc, u32 rs) {
    u32 p = *(u32 *)(pc - 4);
    return !(p >> 26 == 0x0C && ((p >> 16) & 31) == rs);
}

/* ... and the drawers written in assembly test `x << 16 < 320 << 16` (and the same with 240 for y) */
static inline u32 ws_cull_high(u32 x, u32 limit) { return limit == 320u << 16 && !(x & 0xFFFF) ? x + ((u32)port_ws_pad << 16) < (320u + 2 * port_ws_pad) << 16 : x < limit; }
/* --widescreen: a drawer of model faces, `f(faces, ot, n [, depth])`, about to run here: 3 or 4 corners, else 0.  It loads the
   first corner from +0x10 or +0x14 of a face, and has an RTPT and an NCLIP. */
static int ws_drawer(u32 entry) {
    static u32 seen[64][3];
    const u32 *w = (const u32 *)entry, key = w[0] ^ w[1] * 3 ^ w[5] * 5 ^ w[9] * 7;
    u32 *c = seen[(entry >> 2) & 63];
    if (c[0] != entry || c[1] != key) {
        u32 k = 0, rtpt = 0, nclip = 0;
        for (int i = 0; i < 600 && w[i] != 0x03E00008u; i++) {
            if (!k && (w[i] & 0xFC1FFFFFu) == 0xC8000010u) k = 3;
            if (!k && (w[i] & 0xFC1FFFFFu) == 0xC8000014u) k = 4;
            rtpt |= w[i] == 0x4A280030u; nclip |= w[i] == 0x4B400006u;
        }
        c[0] = entry; c[1] = key; c[2] = rtpt && nclip ? k : 0;
    }
    return (int)c[2];
}
u32 port_mips_call(u32 entry, const u32 *args);
/* the pieces of its faces next to the camera (widescreen.c), in a call of their own before it */
static void ws_near(u32 entry, const u32 *a) {
    static int busy;
    int k, n;
    u32 *f;
    if (busy || !(k = ws_drawer(entry))) return;
    port_ws_near((const u32 *)MA(a[0]), (int)a[2], k);
    if (!port_ws_pieces(&f, &n)) return;
    u32 args[8] = { (u32)f, a[1], (u32)n, a[3], 0, 0, 0, 0 };
    busy = 1; port_mips_call(entry, args); busy = 0;
}

int port_args_9[2];                    /* arguments 9 and 10 (RotTransPers4 has ten: the trolley race's track) */
u32 port_mips_call(u32 entry, const u32 *args) {
    u32 saved_pc = port_mips_cur_pc, saved_entry = port_mips_cur_entry;
    u32 stack[MIPS_STACK_WORDS];
    u32 r[32], hi = 0, lo = 0, pc = entry, npc = entry + 4;
    for (int i = 0; i < 32; i++) r[i] = 0;
    r[29] = (u32)&stack[MIPS_STACK_WORDS - 16];
    for (int i = 0; i < 4; i++) { r[4 + i] = args[i]; ((u32 *)r[29])[i] = args[i]; }
    for (int i = 4; i < 10; i++) ((u32 *)r[29])[i] = i < 8 ? args[i] : (u32)port_args_9[i - 8];
    r[31] = RA_SENTINEL;
    calls_interp++;
    if (port_interp_profile) prof_at(entry)->calls++;
    if (port_mips_trace) port_printf("[mips] enter %08x (%08x %08x %08x %08x)\n", entry, args[0], args[1], args[2], args[3]);
    u32 fresh = port_ws_pad ? entry : 0;       /* a function starts there */
    for (;;) {
        if (pc == RA_SENTINEL) break;
        if (pc == fresh && fresh) { fresh = 0; ws_near(pc, &r[4]); }
        u32 ins = *(u32 *)pc;
        u32 cur = pc;
        port_mips_cur_pc = cur; port_mips_cur_entry = entry;
        if (port_interp_profile) prof_at(cur)->insns++;
        if (cur == port_watch_pc && port_watch_pc)
            port_printf("[watch] %08x frame %d: v0 %08x v1 %08x a0 %08x a1 %08x a2 %08x a3 %08x t0 %08x s0 %08x s1 %08x s2 %08x sp %08x ra %08x\n",
                        cur, port_frame, r[2], r[3], r[4], r[5], r[6], r[7], r[8], r[16], r[17], r[18], r[29], r[31]);
        pc = npc; npc += 4;
        u32 op = ins >> 26, rs = (ins >> 21) & 31, rt = (ins >> 16) & 31, rd = (ins >> 11) & 31;
        u32 sh = (ins >> 6) & 31, fn = ins & 63;
        s32 imm = (s16)ins; u32 uimm = ins & 0xFFFF;
        u32 target = 0; int link = 0, jump = 0;
        switch (op) {
        case 0x00:
            switch (fn) {
            case 0x00: r[rd] = r[rt] << sh; break;
            case 0x02: r[rd] = r[rt] >> sh; break;
            case 0x03: r[rd] = (u32)((s32)r[rt] >> sh); break;
            case 0x04: r[rd] = r[rt] << (r[rs] & 31); break;
            case 0x06: r[rd] = r[rt] >> (r[rs] & 31); break;
            case 0x07: r[rd] = (u32)((s32)r[rt] >> (r[rs] & 31)); break;
            case 0x08: target = r[rs]; jump = 1; break;                         /* jr */
            case 0x09: target = r[rs]; jump = 1; link = rd ? (int)rd : 31; break; /* jalr */
            case 0x0C: port_printf("[mips] syscall at %08x\n", cur); break;
            case 0x0D: break;                                                   /* break: division traps */
            case 0x10: r[rd] = hi; break;
            case 0x11: hi = r[rs]; break;
            case 0x12: r[rd] = lo; break;
            case 0x13: lo = r[rs]; break;
            case 0x18: { s64 m = (s64)(s32)r[rs] * (s32)r[rt]; lo = (u32)m; hi = (u32)(m >> 32); break; }
            case 0x19: { u64 m = (u64)r[rs] * r[rt]; lo = (u32)m; hi = (u32)(m >> 32); break; }
            case 0x1A: {
                s32 n = r[rs], d = r[rt];
                if (d == 0) { hi = n; lo = n < 0 ? 1 : 0xFFFFFFFFu; }
                else if (n == (s32)0x80000000 && d == -1) { hi = 0; lo = 0x80000000u; }
                else { lo = n / d; hi = n % d; }
                break;
            }
            case 0x1B:
                if (r[rt] == 0) { hi = r[rs]; lo = 0xFFFFFFFFu; } else { lo = r[rs] / r[rt]; hi = r[rs] % r[rt]; }
                break;
            case 0x20: case 0x21: r[rd] = r[rs] + r[rt]; break;
            case 0x22: case 0x23: r[rd] = r[rs] - r[rt]; break;
            case 0x24: r[rd] = r[rs] & r[rt]; break;
            case 0x25: r[rd] = r[rs] | r[rt]; break;
            case 0x26: r[rd] = r[rs] ^ r[rt]; break;
            case 0x27: r[rd] = ~(r[rs] | r[rt]); break;
            case 0x2A: r[rd] = (s32)r[rs] < (s32)r[rt]; break;
            case 0x2B: r[rd] = port_ws_pad && r[rt] == 320u << 16 ? ws_cull_high(r[rs], r[rt]) : room_test(r[rs], r[rt]); break;
            default: port_fatal("[mips] unknown SPECIAL %08x at %08x", ins, cur);
            }
            break;
        case 0x01: {                                    /* bltz bgez bltzal bgezal */
            int take = (rt & 1) ? (s32)r[rs] >= 0 : (s32)r[rs] < 0;
            if (rt & 0x10) r[31] = cur + 8;
            if (take) npc = pc + (imm << 2);
            break;
        }
        case 0x02: target = (pc & 0xF0000000u) | ((ins & 0x03FFFFFFu) << 2); jump = 1; break;
        case 0x03: target = (pc & 0xF0000000u) | ((ins & 0x03FFFFFFu) << 2); jump = 1; link = 31; break;
        case 0x04: if (r[rs] == r[rt]) npc = pc + (imm << 2); break;
        case 0x05: if (r[rs] != r[rt]) npc = pc + (imm << 2); break;
        case 0x06: if ((s32)r[rs] <= 0) npc = pc + (imm << 2); break;
        case 0x07: if ((s32)r[rs] > 0) npc = pc + (imm << 2); break;
        case 0x08: case 0x09: r[rt] = r[rs] + imm; break;
        case 0x0A: r[rt] = (s32)r[rs] < imm; break;
        case 0x0B:
            if (imm == 320 && port_ws_pad && ws_cull(cur, rs)) r[rt] = ((r[rs] + port_ws_pad) & 0xFFFF) < 320u + 2 * port_ws_pad;
            else r[rt] = r[rs] < (u32)imm;
            break;
        case 0x0C: r[rt] = r[rs] & uimm; break;
        case 0x0D: r[rt] = r[rs] | uimm; break;
        case 0x0E: r[rt] = r[rs] ^ uimm; break;
        case 0x0F: r[rt] = uimm << 16; break;
        case 0x10: break;                               /* COP0: interrupts etc., nothing to do */
        case 0x12:                                      /* COP2 */
            if (ins & (1u << 25)) port_gte_op(ins & 0x1FFFFFFu);
            else switch (rs) {
                case 0x00: r[rt] = port_gte_mfc2(rd); break;
                case 0x02: r[rt] = port_gte_cfc2(rd); break;
                case 0x04: port_gte_mtc2(rd, r[rt]); break;
                case 0x06: port_gte_ctc2(rd, r[rt]); break;
                default: port_fatal("[mips] unknown COP2 %08x at %08x", ins, cur);
            }
            break;
        case 0x20: r[rt] = (u32)(s32)*(s8 *)MA(r[rs] + imm); break;
        case 0x21: r[rt] = (u32)(s32)*(s16 *)MA(r[rs] + imm); break;
        case 0x22: r[rt] = lwl(r[rs] + imm, r[rt]); break;
        case 0x23: r[rt] = *(u32 *)MA(r[rs] + imm); break;
        case 0x24: r[rt] = *(u8 *)MA(r[rs] + imm); break;
        case 0x25: r[rt] = *(u16 *)MA(r[rs] + imm); break;
        case 0x26: r[rt] = lwr(r[rs] + imm, r[rt]); break;
        case 0x28: *(u8 *)MA(r[rs] + imm) = (u8)r[rt]; break;
        case 0x29: *(u16 *)MA(r[rs] + imm) = (u16)r[rt]; break;
        case 0x2A: swl(r[rs] + imm, r[rt]); break;
        case 0x2B: { u32 a = MA(r[rs] + imm); *(u32 *)a = kcell(a, r[rt]); } break;
        case 0x2E: swr(r[rs] + imm, r[rt]); break;
        case 0x32: port_gte_mtc2(rt, *(u32 *)MA(r[rs] + imm)); break;   /* lwc2 */
        case 0x3A: *(u32 *)MA(r[rs] + imm) = port_gte_mfc2(rt); break;  /* swc2 */
        default: port_fatal("[mips] unknown opcode %08x at %08x", ins, cur);
        }
        r[0] = 0;
        if (!jump) {
            if (npc != pc + 4 && npc <= cur && cur - npc <= 32 && is_spin(npc, cur)) { port_spin_vblanks++; port_vblank(); }
            continue;
        }
        /* the delay slot runs first */
        {
            u32 save_pc = pc;
            if (link) r[link] = cur + 8;
            u32 tgt = target;
            /* execute the delay slot instruction by stepping once with npc forced to the target */
            pc = save_pc; npc = tgt;
            /* a call to native code (or a stub) completes right here: run the delay slot, then call */
            if (tgt != RA_SENTINEL && (link || (op == 2) || (op == 0 && (native_for(tgt) || is_lib_without_shim(tgt) ||
                                                                     tgt < 0x80000000u || tgt >= 0x80200000u)))) {
                /* (a plain `j` / `jr` to native code or a stubbed library function is a tail call: call it, then
                   return to $ra) */
                void *f = 0;
                int native = (tgt < 0x80000000u || tgt >= 0x80200000u) ? 1 : 0;   /* host function pointer */
                if (!native) { f = native_for(tgt); native = f != 0 || is_lib_without_shim(tgt); }
                else f = (void *)tgt;
                if (native) {
                    /* step the delay slot alone: re-enter the loop for one instruction */
                    u32 dins = *(u32 *)save_pc;
                    if (dins != 0) {
                        /* simple, common delay-slot forms: ALU / loads / stores; reuse the decoder by a tiny
                           recursion on a one-instruction "program" ending in the sentinel would need a frame,
                           so decode here the subset compilers put in jal delay slots */
                        u32 o2 = dins >> 26, s2 = (dins >> 21) & 31, t2 = (dins >> 16) & 31, d2 = (dins >> 11) & 31;
                        s32 i2 = (s16)dins; u32 u2 = dins & 0xFFFF;
                        switch (o2) {
                        case 0x00:
                            switch (dins & 63) {
                            case 0x00: r[d2] = r[t2] << ((dins >> 6) & 31); break;
                            case 0x02: r[d2] = r[t2] >> ((dins >> 6) & 31); break;
                            case 0x03: r[d2] = (u32)((s32)r[t2] >> ((dins >> 6) & 31)); break;
                            case 0x21: case 0x20: r[d2] = r[s2] + r[t2]; break;
                            case 0x23: case 0x22: r[d2] = r[s2] - r[t2]; break;
                            case 0x24: r[d2] = r[s2] & r[t2]; break;
                            case 0x25: r[d2] = r[s2] | r[t2]; break;
                            case 0x26: r[d2] = r[s2] ^ r[t2]; break;
                            case 0x27: r[d2] = ~(r[s2] | r[t2]); break;
                            case 0x2A: r[d2] = (s32)r[s2] < (s32)r[t2]; break;
                            case 0x2B: r[d2] = r[s2] < r[t2]; break;
                            case 0x10: r[d2] = hi; break;
                            case 0x12: r[d2] = lo; break;
                            default: port_fatal("[mips] delay slot %08x at %08x", dins, save_pc);
                            }
                            break;
                        case 0x08: case 0x09: r[t2] = r[s2] + i2; break;
                        case 0x0A: r[t2] = (s32)r[s2] < i2; break;
                        case 0x0B: r[t2] = r[s2] < (u32)i2; break;
                        case 0x0C: r[t2] = r[s2] & u2; break;
                        case 0x0D: r[t2] = r[s2] | u2; break;
                        case 0x0E: r[t2] = r[s2] ^ u2; break;
                        case 0x0F: r[t2] = u2 << 16; break;
                        case 0x20: r[t2] = (u32)(s32)*(s8 *)MA(r[s2] + i2); break;
                        case 0x21: r[t2] = (u32)(s32)*(s16 *)MA(r[s2] + i2); break;
                        case 0x23: r[t2] = *(u32 *)MA(r[s2] + i2); break;
                        case 0x24: r[t2] = *(u8 *)MA(r[s2] + i2); break;
                        case 0x25: r[t2] = *(u16 *)MA(r[s2] + i2); break;
                        case 0x28: *(u8 *)MA(r[s2] + i2) = (u8)r[t2]; break;
                        case 0x29: *(u16 *)MA(r[s2] + i2) = (u16)r[t2]; break;
                        case 0x2B: { u32 a = MA(r[s2] + i2); *(u32 *)a = kcell(a, r[t2]); } break;
                        default: port_fatal("[mips] delay slot %08x at %08x", dins, save_pc);
                        }
                        r[0] = 0;
                    }
                    if (f) {
                        u32 *sp = (u32 *)r[29], st[4] = {0, 0, 0, 0};
                        /* stack arguments 5..8 (the crt0's stack starts 8 bytes below the end of RAM: read only
                           what is mapped) */
                        for (int k = 0; k < 4; k++)
                            if (r[29] < 0x80000000u || r[29] + 16 + 4 * k < 0x80200000u) st[k] = sp[4 + k];
                        u64 v = ((NativeFn)f)(r[4], r[5], r[6], r[7], st[0], st[1], st[2], st[3]);
                        r[2] = (u32)v; r[3] = (u32)(v >> 32);
                        /* a char / short result: the i386 callee leaves eax's upper bits undefined, the R3000
                           code extended it (gen_t2.py ret_kind) */
                        switch (tgt >= 0x80000000u && tgt < 0x80200000u ? port_lookup_ret(tgt) : 0) {
                        case 1: r[2] = (u8)r[2]; break;
                        case 2: r[2] = (u32)(s32)(s8)r[2]; break;
                        case 3: r[2] = (u16)r[2]; break;
                        case 4: r[2] = (u32)(s32)(s16)r[2]; break;
                        }
                    } else {
                        { const PortLibAddr *l = port_lib_info(tgt); port_stub(l ? l->name : "<library call from interpreted code>", tgt); }
                        r[2] = 0;
                    }
                    pc = link ? cur + 8 : r[31]; npc = pc + 4;
                    continue;
                }
            }
            /* interpreted target (or a plain jump / return): the delay slot executes on the next iteration,
               then control continues at the target */
            if (tgt != RA_SENTINEL && (tgt < 0x80010000u || tgt >= 0x80200000u || (tgt & 3)))
                port_fatal("[mips] jump from %08x (in %08x) to %08x: not RAM code (ra %08x sp %08x a0 %08x v0 %08x)",
                           cur, entry, tgt, r[31], r[29], r[4], r[2]);
            pc = save_pc; npc = tgt;
            if (link && port_ws_pad) fresh = tgt;
            if (link && port_interp_profile) prof_at(tgt)->calls++;   /* an interpreted call */
        }
    }
    port_mips_cur_pc = saved_pc; port_mips_cur_entry = saved_entry;
    return r[2] | 0;   /* v0 (v1 is lost for native callers: no game C reads a 64-bit result from here) */
}

/* entry from native code: the call thunk / SIGSEGV path stores the retail address in port_mips_pending and jumps
   here with the caller's return address and arguments on the stack (cdecl) */
u32 port_mips_pending;
u32 port_mips_entry(u32 a0, u32 a1, u32 a2, u32 a3, u32 a4, u32 a5, u32 a6, u32 a7) {
    u32 args[8] = {a0, a1, a2, a3, a4, a5, a6, a7};
#ifndef __wasm__
    { u32 *sp = __builtin_frame_address(0); port_args_9[0] = (int)sp[10]; port_args_9[1] = (int)sp[11]; }      /* cdecl: after the return address and eight */
#endif
    u32 pc = port_mips_pending;
    return port_mips_call(pc, args);
}
int port_mips_calls(void) { return calls_interp; }
