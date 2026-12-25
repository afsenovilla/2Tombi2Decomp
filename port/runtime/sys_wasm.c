/* The wasm32 host of the port (port/wasm/, docs/PORT.md 0.8): what sys_linux_i386.c is for the i386 build.  Files, time,
 * the coroutine switch and the PS1 memory map are imports served by the native host (port/wasm/host.c); a call through
 * a retail address, a SIGSEGV on i386, comes to port_wasm_target from the patched call_indirect (patch_w2c.py). */
#ifdef __wasm__
#include "port_runtime.h"

int port_verbose, port_kuseg_strict;
int port_low_mem = 0;            /* page 0 is the RAM's, as on the console */
void port_host_map(unsigned ws_packets);

static int slen(const char *s) { int n = 0; while (s[n]) n++; return n; }
void port_puts(const char *s) { port_write(2, s, slen(s)); }

/* The host maps the 2 MB of RAM at 0, 0x80000000 and 0xA0000000 of the linear memory, and the scratchpad + I/O page at
 * 0x1F800000; the module's own data starts at 32 MB (build.py --global-base). */
void port_setup_memory(void) { port_host_map(port_ws_pad ? PORT_WS_PACKETS : 0); }

/* table index of the code for a function pointer that is no table index: a retail address (or a null pointer) */
__attribute__((export_name("port_wasm_target"))) void *port_wasm_target(u32p a) {
    if ((a & 0x5FFFFFFFu) >= 0x00200000u) port_fatal("call to %08x: not code (frame %d)", a, port_frame);
    a = 0x80000000u | (a & 0x1FFFFFu);
    void *f = port_lookup(a);
    if (f) return f;
    if (port_interpretable(a)) { port_mips_pending = a; return (void *)port_mips_entry; }
    port_stub(port_lib_name(a, "<retail address without native code>"), a);
    return (void *)port_stub_ret0;
}

/* a native fault: where the game was (host.c's signal handler) */
__attribute__((export_name("port_wasm_fault"))) void port_wasm_fault(unsigned addr) {
    extern unsigned port_mips_cur_pc, port_mips_cur_entry;
    port_printf("[port] FATAL: bad access at %08x (frame %d); interpreter pc %08x (function %08x), last call thunk %s (%08x)\n", addr,
                port_frame, port_mips_cur_pc, port_mips_cur_entry, port_last_resolve_name ? port_last_resolve_name : "-", port_last_resolve_addr);
}

/* one piece of the work of port_host_parallel (shims/gpu_hd.inc), on a thread of the host's with a stack of its own */
__attribute__((export_name("port_wasm_job"))) void port_wasm_job(void (*fn)(int), int i) { fn(i); }

static char args[65536];
__attribute__((export_name("port_wasm_args"))) char *port_wasm_args(void) { return args; }
extern int port_main(int argc, char **argv);
/* args: ARGC zero-terminated strings */
__attribute__((export_name("port_wasm_start"))) int port_wasm_start(int argc) {
    static char *argv[128];
    char *p = args;
    if (argc > 127) argc = 127;
    for (int i = 0; i < argc; i++) { argv[i] = p; p += slen(p) + 1; }
    return port_main(argc, argv);
}
#endif
