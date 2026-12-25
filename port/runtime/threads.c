/* Psy-Q BIOS threads (OpenTh / ChangeTh / CloseTh) as cooperative coroutines on native stacks.
 * From Tombi-Decomp's port/ (MIT, same author); a thread whose entry has no C runs in the MIPS interpreter.
 * The PS1 stack the game passes to OpenTh is ignored; every coroutine gets its own native stack instead. */
#include "port_runtime.h"

#define MAX_TH 16
#define STACK_WORDS (4 * 1024 * 1024 / 4)   /* 4 MB: every native -> interpreter transition takes 16 KB of it (T1: 256 KB) */

typedef struct { int used; unsigned long *sp; void (*fn)(void); u32p retail; } Th;
static Th th[MAX_TH + 1];                 /* [0] = main thread (handle 0xFF000000) */
static unsigned long stacks[MAX_TH][STACK_WORDS] __attribute__((aligned(16)));
static int cur;
int port_thread_current(void) { return cur; }     /* 0 = main thread (save states are taken there) */

#ifdef __wasm__
/* port/wasm/host.c: native coroutine N (0: the main one); top: the shadow stack of a thread just opened, else 0 */
void port_host_switch(int from, int to, unsigned long *top);
#else
void port_ctx_switch(unsigned long **save, unsigned long *to);
__asm__(".text\n.globl port_ctx_switch\nport_ctx_switch:\n"
        "\tmovl 4(%esp), %eax\n\tmovl 8(%esp), %edx\n"
        "\tpushl %ebp\n\tpushl %ebx\n\tpushl %esi\n\tpushl %edi\n"
        "\tmovl %esp, (%eax)\n\tmovl %edx, %esp\n"
        "\tpopl %edi\n\tpopl %esi\n\tpopl %ebx\n\tpopl %ebp\n\tret\n");
#endif

static void switch_to(int n) {
    int from = cur;
    if (n == from) return;
    cur = n;
#ifdef __wasm__
    unsigned long *top = th[n].sp;
    th[n].sp = 0;
    port_host_switch(from, n, top);
#else
    port_ctx_switch(&th[from].sp, th[n].sp);
#endif
}

/* --rewind-mb: port_rw_run(fn) runs fn on a stack that is no thread of the game's, with every thread parked, the caller
   too; then it goes on with the thread that is current now, which fn may have changed (rewind.c restore) */
#define RW_KEEP 0x80000                  /* the deepest stack that is kept: 512 KB */
static unsigned long rw_stack[16384] __attribute__((aligned(16)));
static unsigned long *rw_sp;
static void (*rw_fn)(void);
static int rw_started;                   /* 1: about to enter it for the first time, 2: it runs */
extern char *port_stack_top;
#ifdef __wasm__
/* the host's native stacks: a copy at the end of each slot; what the host must know to put it back */
int port_host_ctx_save(void *info, void *bufs, int cap);
void port_host_ctx_load(void *info, void *bufs, int cap);
static struct { unsigned long ssp, size, sp_lo, sp_hi; } hctx[MAX_TH + 1];
static char hstack[MAX_TH + 1][RW_KEEP / 2] __attribute__((aligned(16)));
#define SAVED_SP(i) hctx[i].ssp
#else
#define SAVED_SP(i) (unsigned long)th[i].sp
#endif
static void rw_loop(void) {
    for (;;) {
        rw_fn();
#ifdef __wasm__
        port_host_switch(MAX_TH + 1, cur, 0);
#else
        port_ctx_switch(&rw_sp, th[cur].sp);
#endif
    }
}
void port_rw_run(void (*fn)(void)) {
    rw_fn = fn;
    if (!rw_started) {
        rw_sp = rw_stack + 16384 - 4;
#ifndef __wasm__
        *--rw_sp = 0; *--rw_sp = (unsigned long)rw_loop;
        *--rw_sp = 0; *--rw_sp = 0; *--rw_sp = 0; *--rw_sp = 0;
#endif
    }
#ifdef __wasm__
    unsigned long *top = rw_started ? 0 : rw_sp;
    if (!rw_started) rw_started = 1;     /* entry(): the new coroutine is this one */
    port_host_switch(cur, MAX_TH + 1, top);
#else
    rw_started = 2;
    port_ctx_switch(&th[cur].sp, rw_sp);
#endif
}
void port_threads_rw(void) {
    PORT_RW(th); PORT_RW(cur);
#ifdef __wasm__
    PORT_RW(hctx);
    for (int i = 0; i <= MAX_TH; i++) port_rw_add(hstack[i], sizeof hstack[i], PORT_RW_STACK, MAX_TH + 1 + i);
#endif
    extern void port_bios_rw(void); port_bios_rw();
    port_rw_add(port_stack_top - RW_KEEP, RW_KEEP, PORT_RW_STACK, 0);
    for (int i = 1; i <= MAX_TH; i++) port_rw_add((char *)stacks[i] - RW_KEEP, RW_KEEP, PORT_RW_STACK, i);
}
/* where in its region (n bytes, the stack's end) the stack is in use */
u32p port_threads_rw_low(int i, u32p n) {
#ifdef __wasm__
    if (i > MAX_TH) return n - hctx[i - MAX_TH - 1].size;
#endif
    char *top = i ? (char *)stacks[i] : port_stack_top;
    return SAVED_SP(i) ? n - (u32p)((unsigned long)top - SAVED_SP(i)) : n;
}
int port_threads_rw_save(void) {
#ifdef __wasm__
    if (!port_host_ctx_save(hctx, hstack, sizeof hstack[0])) return 0;
#endif
    for (int i = 0; i <= MAX_TH; i++) if (port_threads_rw_low(i, RW_KEEP) > RW_KEEP) return 0;
    return 1;
}
void port_threads_rw_load(void) {
#ifdef __wasm__
    port_host_ctx_load(hctx, hstack, sizeof hstack[0]);
#endif
}

u32p port_mips_call(u32p entry, const u32p *args);
static void entry(void) {
#ifdef __wasm__
    if (rw_started == 1) { rw_started = 2; rw_loop(); }
#endif
    if (th[cur].fn) th[cur].fn();
    else { static const u32p noargs[8]; port_mips_call(th[cur].retail, noargs); }   /* a task without C */
    /* a task function returned: the BIOS would run off the end; treat it as exitTask */
    port_printf("[port] thread %d returned\n", cur);
    th[cur].used = 0;
    switch_to(0);
    port_fatal("dead thread resumed");
}

#ifdef __wasm__
__attribute__((export_name("port_thread_entry"))) void port_thread_entry(void) { entry(); }
#endif

int port_thread_open(void *fn) {
    for (int i = 1; i <= MAX_TH; i++) {
        if (th[i].used) continue;
        unsigned long *sp = stacks[i - 1] + STACK_WORDS - 4;
        void *nat = fn;
        if ((unsigned long)fn >= 0x80000000ul && (unsigned long)fn < 0x80200000ul) {
            nat = port_lookup((u32p)(unsigned long)fn);
            if (!nat && port_verbose) port_printf("[port] OpenTh(%08lx): no C, the task runs in the MIPS interpreter\n", (unsigned long)fn);
        }
        th[i].used = 1;
        th[i].retail = (u32p)(unsigned long)fn;
        th[i].fn = (void (*)(void))nat;
#ifndef __wasm__
        *--sp = 0;                          /* fake return address of entry() */
        *--sp = (unsigned long)entry;       /* ret of port_ctx_switch */
        *--sp = 0; *--sp = 0; *--sp = 0; *--sp = 0;   /* ebp ebx esi edi */
#endif
        th[i].sp = sp;
        return 0xFF000000 | i;
    }
    port_fatal("OpenTh: out of threads");
}

void port_thread_change(int h) {
    int n = h & 0xFF;
    if (n > MAX_TH || (n && !th[n].used)) { port_printf("[port] ChangeTh(%08x): no such thread\n", h); return; }
    switch_to(n);
}

void port_thread_close(int h) {
    int n = h & 0xFF;
    if (n >= 1 && n <= MAX_TH) th[n].used = 0;
}

/* The game writes the status register field of the BIOS TCBs (kernel table pointer at 0x110): keep a dummy
   table; the coroutines above do not need it. */
static unsigned char bios_tcbs[0xC0 * 8];
void port_bios_rw(void) { PORT_RW(bios_tcbs); }
void *port_bios_tcb_table(void) { return bios_tcbs; }
