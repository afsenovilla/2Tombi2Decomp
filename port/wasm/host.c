/* Native host of the wasm2c-translated port (docs/PORT.md 0.8 "64-bit builds"): the module's linear memory is a reserved
 * 4 GB window in which the PS1's memory sits at its own addresses, so the game's 32-bit pointers are offsets into it on
 * any 64-bit system; 32-bit hosts reserve 512 MB and reduce each address to the physical one.  x86-64 / i386 Linux
 * (build/wasm/tomba2w, headless or with the tomba2-view window) and arm64 / 32-bit ARM Android.
 * The coroutine switch is from Tombi-Decomp's port2/wasm/host.c (MIT, same author). */
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <time.h>
#include <unistd.h>
#include <pthread.h>
#ifdef __ANDROID__
#include <dlfcn.h>
#endif
#include <dirent.h>
#include <sys/stat.h>
#include "tomba2.h"

static w2c_tomba2 inst;
#define MEM (inst.w2c_memory.data)
#if UINTPTR_MAX == 0xffffffffu
#define PHYS(a) ((a) & 0x1FFFFFFFu)      /* a 32-bit host: patch_w2c.py's 512 MB window of physical addresses */
#define WINDOW ((size_t)0x20000000 + 65536)
#else
#define PHYS(a) (a)
#define WINDOW ((size_t)0x200000000)     /* a 32-bit address + a 32-bit offset */
#endif
#define P(a) ((void *)(MEM + PHYS(a)))

static void leave(int code);

void *port_w2c_func(w2c_tomba2 *instance, u32 x) {
    if (__builtin_expect(x - 1 >= 0xFFFF, 0)) x = w2c_tomba2_port_wasm_target(instance, x);
    if (__builtin_expect(x >= instance->w2c_T0.size || !instance->w2c_T0.data[x].func, 0)) wasm_rt_trap(WASM_RT_TRAP_CALL_INDIRECT);
    return (void *)instance->w2c_T0.data[x].func;
}

/* ------------------------------------------------------------------------------------------- coroutines */
/* port_w2c_switch(save, to): callee-saved registers on the old stack, *save = its sp, sp = to, restore, return */
void port_w2c_switch(void **save, void *to);
void port_w2c_call_on_stack(void (*fn)(void *), void *arg, void *sp);
#if defined(__x86_64__)
__asm__(".text\n.globl port_w2c_switch\n.type port_w2c_switch,@function\nport_w2c_switch:\n"
        "\tpushq %rbp\n\tpushq %rbx\n\tpushq %r12\n\tpushq %r13\n\tpushq %r14\n\tpushq %r15\n"
        "\tmovq %rsp, (%rdi)\n\tmovq %rsi, %rsp\n"
        "\tpopq %r15\n\tpopq %r14\n\tpopq %r13\n\tpopq %r12\n\tpopq %rbx\n\tpopq %rbp\n\tret\n"
        ".globl port_w2c_call_on_stack\n.type port_w2c_call_on_stack,@function\nport_w2c_call_on_stack:\n"
        "\tpushq %rbp\n\tmovq %rsp, %rbp\n\tmovq %rdx, %rsp\n\tmovq %rdi, %rax\n\tmovq %rsi, %rdi\n\tcall *%rax\n"
        "\tmovq %rbp, %rsp\n\tpopq %rbp\n\tret\n");
#define CTX_WORDS 8          /* 6 registers, the return address, a fake return address of the entry */
#define CTX_RET 6
#elif defined(__aarch64__)
/* AAPCS64: x19-x29, x30 (lr), d8-d15 are callee-saved: 176 bytes below the saved sp */
__asm__(".text\n.globl port_w2c_switch\n.type port_w2c_switch,%function\nport_w2c_switch:\n"
        "\tsub sp, sp, #176\n"
        "\tstp x19, x20, [sp, #0]\n\tstp x21, x22, [sp, #16]\n\tstp x23, x24, [sp, #32]\n\tstp x25, x26, [sp, #48]\n"
        "\tstp x27, x28, [sp, #64]\n\tstp x29, x30, [sp, #80]\n\tstp d8, d9, [sp, #96]\n\tstp d10, d11, [sp, #112]\n"
        "\tstp d12, d13, [sp, #128]\n\tstp d14, d15, [sp, #144]\n"
        "\tmov x2, sp\n\tstr x2, [x0]\n\tmov sp, x1\n"
        "\tldp x19, x20, [sp, #0]\n\tldp x21, x22, [sp, #16]\n\tldp x23, x24, [sp, #32]\n\tldp x25, x26, [sp, #48]\n"
        "\tldp x27, x28, [sp, #64]\n\tldp x29, x30, [sp, #80]\n\tldp d8, d9, [sp, #96]\n\tldp d10, d11, [sp, #112]\n"
        "\tldp d12, d13, [sp, #128]\n\tldp d14, d15, [sp, #144]\n"
        "\tadd sp, sp, #176\n\tret\n"
        ".globl port_w2c_call_on_stack\n.type port_w2c_call_on_stack,%function\nport_w2c_call_on_stack:\n"
        "\tstp x29, x30, [sp, #-16]!\n\tmov x29, sp\n\tmov sp, x2\n\tmov x3, x0\n\tmov x0, x1\n\tblr x3\n"
        "\tmov sp, x29\n\tldp x29, x30, [sp], #16\n\tret\n");
#define CTX_WORDS 22         /* 176 bytes */
#define CTX_RET 11           /* the x30 slot */
#elif defined(__arm__)
/* AAPCS32: r4-r11, lr, d8-d15 are callee-saved: 104 bytes (r3 fills up to 8-byte alignment) */
__asm__(".syntax unified\n.text\n.arm\n.balign 4\n.globl port_w2c_switch\n.type port_w2c_switch,%function\nport_w2c_switch:\n"
        "\tpush {r3-r11, lr}\n\tvpush {d8-d15}\n\tstr sp, [r0]\n\tmov sp, r1\n\tvpop {d8-d15}\n\tpop {r3-r11, lr}\n\tbx lr\n"
        ".globl port_w2c_call_on_stack\n.type port_w2c_call_on_stack,%function\nport_w2c_call_on_stack:\n"
        "\tpush {r4, lr}\n\tmov r4, sp\n\tmov sp, r2\n\tmov r3, r0\n\tmov r0, r1\n\tblx r3\n\tmov sp, r4\n\tpop {r4, lr}\n\tbx lr\n"
#ifdef __thumb__
        ".thumb\n"
#endif
        );
#define CTX_WORDS 26
#define CTX_RET 25           /* the lr slot */
#elif defined(__i386__)      /* to test the 32-bit window on a PC */
__asm__(".text\n.globl port_w2c_switch\n.type port_w2c_switch,@function\nport_w2c_switch:\n"
        "\tmovl 4(%esp), %eax\n\tmovl 8(%esp), %edx\n\tpushl %ebp\n\tpushl %ebx\n\tpushl %esi\n\tpushl %edi\n"
        "\tmovl %esp, (%eax)\n\tmovl %edx, %esp\n\tpopl %edi\n\tpopl %esi\n\tpopl %ebx\n\tpopl %ebp\n\tret\n"
        ".globl port_w2c_call_on_stack\n.type port_w2c_call_on_stack,@function\nport_w2c_call_on_stack:\n"
        "\tpushl %ebp\n\tmovl %esp, %ebp\n\tmovl 8(%ebp), %eax\n\tmovl 12(%ebp), %ecx\n\tmovl 16(%ebp), %esp\n"
        "\tsubl $16, %esp\n\tmovl %ecx, (%esp)\n\tcall *%eax\n\tmovl %ebp, %esp\n\tpopl %ebp\n\tret\n");
#define CTX_WORDS 12         /* 4 registers, the return address; sp + 4 is a multiple of 16 at the entry */
#define CTX_RET 6
#define CTX_SP 2
#else
#error "port/wasm/host.c: no coroutine switch for this architecture"
#endif
#ifndef CTX_SP
#define CTX_SP 0             /* where in it the saved sp points */
#endif
#define NCTX 18                          /* runtime/threads.c: the main thread + MAX_TH, and rewind's own */
#define NATIVE_STACK ((size_t)8 << 20)
#define MAIN_STACK ((size_t)64 << 20)
static struct { void *sp, *stack; u32 ssp; } ctx[NCTX];
static void *stack_pages(size_t size) {
    void *p = mmap(0, size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
    if (p == MAP_FAILED) { fprintf(stderr, "[port] no memory for a stack\n"); leave(3); }
    return p;
}
static void co_entry(void) { w2c_tomba2_port_thread_entry(&inst); abort(); }
void w2c_env_port_host_switch(struct w2c_env *e, u32 from, u32 to, u32 top) {
    u32 *ssp = w2c_tomba2_0x5F_stack_pointer(&inst);
    ctx[from].ssp = *ssp;
    if (top) {                           /* just opened: runtime/threads.c entry() on a fresh stack */
        if (!ctx[to].stack) ctx[to].stack = stack_pages(NATIVE_STACK);
        uintptr_t *s = (uintptr_t *)((char *)ctx[to].stack + NATIVE_STACK) - CTX_WORDS;
        memset(s, 0, CTX_WORDS * sizeof *s);
        s[CTX_RET] = (uintptr_t)co_entry;
        ctx[to].sp = s + CTX_SP; ctx[to].ssp = top & ~15u;
    }
    *ssp = ctx[to].ssp;
    port_w2c_switch(&ctx[from].sp, ctx[to].sp);
}

/* rewind (runtime/threads.c): the parked threads' native stacks, each copied to the end of its slot of `cap` bytes */
static char *main_top;
static char *stack_top(int i) { return i ? (char *)ctx[i].stack + NATIVE_STACK : main_top; }
u32 w2c_env_port_host_ctx_save(struct w2c_env *e, u32 info, u32 bufs, u32 cap) {
    for (u32 i = 0; i < NCTX - 1; i++) {
        uint64_t sp = (uintptr_t)ctx[i].sp;
        size_t n = !ctx[i].sp || (i && !ctx[i].stack) ? 0 : (size_t)(stack_top((int)i) - (char *)ctx[i].sp);
        if (n > cap) return 0;
        u32 o[4] = { ctx[i].ssp, (u32)n, (u32)sp, (u32)(sp >> 32) };
        memcpy(P(info + i * 16), o, 16);
        if (n) memcpy(P(bufs + (i + 1) * cap - (u32)n), ctx[i].sp, n);
    }
    return 1;
}
void w2c_env_port_host_ctx_load(struct w2c_env *e, u32 info, u32 bufs, u32 cap) {
    for (u32 i = 0; i < NCTX - 1; i++) {
        u32 o[4];
        memcpy(o, P(info + i * 16), 16);
        ctx[i].ssp = o[0]; ctx[i].sp = (void *)(uintptr_t)((uint64_t)o[3] << 32 | o[2]);
        if (o[1]) memcpy(ctx[i].sp, P(bufs + (i + 1) * cap - o[1]), o[1]);
    }
}

/* ------------------------------------------------------------------------------------------- memory */
/* instead of wasm-rt-mem-impl.c: the reserved window; the module never grows its memory */
void wasm_rt_allocate_memory(wasm_rt_memory_t *m, uint64_t pages, uint64_t max, bool is64) {
    uint8_t *p = mmap(0, WINDOW, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
    if (p == MAP_FAILED || mprotect(p, (size_t)pages * 65536, PROT_READ | PROT_WRITE)) {
        fprintf(stderr, "[port] FATAL: no address space for the PS1 memory: %s\n", strerror(errno)); leave(1);
    }
    m->data = p; m->size = pages * 65536; m->pages = pages; m->max_pages = max; m->is64 = is64;
}
uint64_t wasm_rt_grow_memory(wasm_rt_memory_t *m, uint64_t pages) { return (uint64_t)-1; }
void wasm_rt_free_memory(wasm_rt_memory_t *m) { munmap(m->data, WINDOW); }
static void map_at(u32 a, size_t size, int fd) {
    void *r = mmap(P(a), size, PROT_READ | PROT_WRITE, MAP_FIXED | (fd < 0 ? MAP_PRIVATE | MAP_ANONYMOUS : MAP_SHARED), fd, 0);
    if (r == MAP_FAILED) { fprintf(stderr, "[port] FATAL: cannot map the PS1 memory at %08x: %s\n", a, strerror(errno)); leave(1); }
}
void w2c_env_port_host_map(struct w2c_env *e, u32 ws_packets) {
    int fd = -1, sized = 0;
#ifdef __ANDROID__                       /* memfd_create ends the process there before Android 11 (seccomp) */
    int (*shm)(const char *, size_t) = 0;
    void *lib = dlopen("libandroid.so", RTLD_NOW);
    if (lib) *(void **)&shm = dlsym(lib, "ASharedMemory_create");      /* Android 8 */
    if (shm) { fd = shm("psx-ram", 0x200000); sized = fd >= 0; }
#elif defined(SYS_memfd_create)
    fd = (int)syscall(SYS_memfd_create, "psx-ram", 0);
#endif
    if (fd < 0) {                        /* an old kernel: a file nobody else sees */
        char name[] = "psx-ram-XXXXXX";
        fd = mkstemp(name);
        if (fd >= 0) unlink(name);
    }
    if (fd < 0 || (!sized && ftruncate(fd, 0x200000))) { fprintf(stderr, "[port] FATAL: no memory object for the PS1's RAM: %s\n", strerror(errno)); leave(1); }
    map_at(0, 0x200000, fd);
    if (PHYS(0x80000000u)) { map_at(0x80000000u, 0x200000, fd); map_at(0xA0000000u, 0x200000, fd); }
    close(fd);
    map_at(0x1F800000u, 0x4000, -1);
    if (ws_packets) map_at(ws_packets, 0x100000, -1);
}

/* ------------------------------------------------------------------------------------------- files, time */
static int last_error;
u32 w2c_env_port_open(struct w2c_env *e, u32 p) { return open(P(p), O_RDONLY | O_CLOEXEC); }
u32 w2c_env_port_create(struct w2c_env *e, u32 p) { return open(P(p), O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0644); }
u32 w2c_env_port_open_pipe(struct w2c_env *e, u32 p) { return open(P(p), O_RDWR | O_CREAT | O_TRUNC | O_CLOEXEC, 0644); }
void w2c_env_port_close(struct w2c_env *e, u32 fd) { close((int)fd); }
/* the names in a folder (shims/texpack.inc): as in sys_linux_i386.c */
u32 w2c_env_port_dir(struct w2c_env *e, u32 p, u32 buf, u32 cap) {
    DIR *d = opendir(P(p));
    if (!d) return (u32)-1;
    char *b = P(buf); u32 o = 0;
    for (struct dirent *f; (f = readdir(d));) {
        struct stat st;
        size_t l = strlen(f->d_name);
        int dir = fstatat(dirfd(d), f->d_name, &st, 0) == 0 && S_ISDIR(st.st_mode);
        if (o + l + 2 > cap) break;
        memcpy(b + o, f->d_name, l); o += (u32)l;
        if (dir) b[o++] = '/';
        b[o++] = 0;
    }
    closedir(d);
    return o;
}
/* memory for shims/texpack.inc: between the module's own and the scratchpad's address; 0: no more */
u32 w2c_env_port_host_pages(struct w2c_env *e, u32 n) {
    static u32 next;
    if (!next) next = (u32)((inst.w2c_memory.size + 0xFFFFu) & ~(u64)0xFFFF);
    n = (n + 0xFFFFu) & ~0xFFFFu;
    if (next + (u64)n > 0x1F800000u || mprotect(P(next), n, PROT_READ | PROT_WRITE)) return 0;
    next += n;
    return next - n;
}
u32 w2c_env_port_mkdir(struct w2c_env *e, u32 p) { return mkdir(P(p), 0755); }
u32 w2c_env_port_read(struct w2c_env *e, u32 fd, u32 b, u32 n) { return (u32)read((int)fd, P(b), n); }
u32 w2c_env_port_write(struct w2c_env *e, u32 fd, u32 b, u32 n) { return (u32)write((int)fd, P(b), n); }
u32 w2c_env_port_write_all(struct w2c_env *e, u32 fd, u32 b, u32 n) {
    u32 left = n;
    while (left) {
        ssize_t r = write((int)fd, P(b), left);
        if (r < 0 && errno == EINTR) continue;
        if (r <= 0) break;
        b += (u32)r; left -= (u32)r;
    }
    return n - left;
}
u32 w2c_env_port_pread(struct w2c_env *e, u32 fd, u32 b, u32 n, u64 off) {
    ssize_t r = pread64((int)fd, P(b), n, (off64_t)off);
    last_error = r < 0 ? errno : 0;
    return (u32)r;
}
u32 w2c_env_port_pwrite(struct w2c_env *e, u32 fd, u32 b, u32 n, u64 off) { return (u32)pwrite64((int)fd, P(b), n, (off64_t)off); }
u64 w2c_env_port_filesize(struct w2c_env *e, u32 fd) { off64_t r = lseek64((int)fd, 0, SEEK_END); return r < 0 ? 0 : (u64)r; }
u32 w2c_env_port_last_error(struct w2c_env *e) { return (u32)last_error; }
static u64 now_us(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (u64)t.tv_sec * 1000000u + t.tv_nsec / 1000; }
static void sleep_to(u64 us) {
    struct timespec t = { (time_t)(us / 1000000u), (long)(us % 1000000u) * 1000 };
    while (clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &t, 0) == EINTR) ;
}
u64 w2c_env_port_time_us(struct w2c_env *e) { return now_us(); }
void w2c_env_port_sleep_us(struct w2c_env *e, u64 us) { sleep_to(now_us() + us); }
#ifdef __ANDROID__
/* the app goes to the background: the game waits here, at its next vblank (it takes up its pace again by itself) */
static pthread_mutex_t pause_lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t pause_cond = PTHREAD_COND_INITIALIZER;
static int paused;
void port_host_pause(int on) {
    pthread_mutex_lock(&pause_lock);
    paused = on;
    pthread_cond_broadcast(&pause_cond);
    pthread_mutex_unlock(&pause_lock);
}
static void wait_paused(void) {
    pthread_mutex_lock(&pause_lock);
    while (paused) pthread_cond_wait(&pause_cond, &pause_lock);
    pthread_mutex_unlock(&pause_lock);
}
#else
static void wait_paused(void) { }
#endif
void w2c_env_port_sleep_until_us(struct w2c_env *e, u64 deadline) {
    wait_paused();
    if (deadline > now_us() + 300) sleep_to(deadline - 200);
    while (now_us() < deadline) ;
}
static void leave(int code) {
#ifdef __ANDROID__
    extern void port_app_exit(int code);             /* port/android/app_main.c: back to the launcher */
    port_app_exit(code);
#endif
    exit(code);
}
void w2c_env_port_exit(struct w2c_env *e, u32 code) { leave((int)code); }

/* --window (runtime/window.c): fds[0] = the viewer's frames, fds[1] = its audio, fds[2] = its pad */
u32 w2c_env_port_spawn(struct w2c_env *e, u32 path, u32 argv, u32 fds) {
    int v[2], a[2], p[2], out[3];
    char *av[64]; int n = 0;
    for (u32 w; n < 63 && (memcpy(&w, P(argv + 4 * n), 4), w); n++) av[n] = P(w);
    av[n] = 0;
    if (pipe(v) || pipe(a) || pipe(p)) return (u32)-1;
    signal(SIGPIPE, SIG_IGN);
    pid_t pid;
#ifdef __ANDROID__
    extern int port_view_start(int argc, char **argv, int video, int audio, int pad);   /* the app's own view, on its thread */
    pid = port_view_start(n, av, v[0], a[0], p[1]);
#else
    pid = fork();
    if (pid == 0) {
        close(v[1]); close(a[1]); close(p[0]);
        dup2(v[0], 0); dup2(a[0], 3); dup2(p[1], 4);
        execv(P(path), av);
        _exit(127);
    }
    close(v[0]); close(a[0]); close(p[1]);
#endif
    if (pid < 0) return (u32)-1;
#ifdef F_SETPIPE_SZ
    fcntl(v[1], F_SETPIPE_SZ, 1 << 20); fcntl(a[1], F_SETPIPE_SZ, 1 << 20);
#endif
    fcntl(p[0], F_SETFL, O_NONBLOCK);
    out[0] = v[1]; out[1] = a[1]; out[2] = p[0];
    memcpy(P(fds), out, sizeof out);
    return (u32)pid;
}

/* ------------------------------------------------------------------------------------------- threads */
/* fn(0) .. fn(n - 1) by the caller and up to four threads (shims/gpu_hd.inc: the bands of a picture).  Each thread has a
 * copy of the instance: the same memory and table, its own stack pointer (stacks: `size` bytes each, in the module) */
#define MAX_WORKERS 4
static struct { pthread_mutex_t lock; pthread_cond_t work, idle; u32 fn, n, next, done; int workers; } pool =
    { PTHREAD_MUTEX_INITIALIZER, PTHREAD_COND_INITIALIZER, PTHREAD_COND_INITIALIZER, 0, 0, 0, 0, -1 };
static w2c_tomba2 worker_inst[MAX_WORKERS];
/* takes pieces while there are any; the lock is held at the call and at the return */
static void pool_work(w2c_tomba2 *in) {
    while (pool.next < pool.n) {
        u32 i = pool.next++, fn = pool.fn;
        pthread_mutex_unlock(&pool.lock);
        w2c_tomba2_port_wasm_job(in, fn, i);
        pthread_mutex_lock(&pool.lock);
        if (++pool.done == pool.n) pthread_cond_signal(&pool.idle);
    }
}
static void *pool_thread(void *in) {
    pthread_mutex_lock(&pool.lock);
    for (;;) { pool_work(in); pthread_cond_wait(&pool.work, &pool.lock); }
    return NULL;
}
void w2c_env_port_host_parallel(struct w2c_env *e, u32 fn, u32 n, u32 stacks, u32 size) {
    pthread_mutex_lock(&pool.lock);
    if (pool.workers < 0) {              /* the first time: one processor is left to the viewer */
        long want = sysconf(_SC_NPROCESSORS_ONLN) - 2;
        const char *s = getenv("TOMBA2_THREADS");
        if (s) want = atoi(s) - 1;
        for (pool.workers = 0; pool.workers < want && pool.workers < MAX_WORKERS; pool.workers++) {
            w2c_tomba2 *in = &worker_inst[pool.workers];
            pthread_t t;
            *in = inst;
            *w2c_tomba2_0x5F_stack_pointer(in) = (stacks + ((u32)pool.workers + 1) * size) & ~15u;
            if (pthread_create(&t, NULL, pool_thread, in)) break;
            pthread_detach(t);
        }
        fprintf(stderr, "[port] drawing with %d threads\n", pool.workers + 1);
    }
    pool.fn = fn; pool.n = n; pool.next = pool.done = 0;
    if (pool.workers) pthread_cond_broadcast(&pool.work);
    pool_work(&inst);
    while (pool.done < pool.n) pthread_cond_wait(&pool.idle, &pool.lock);
    pthread_mutex_unlock(&pool.lock);
}

/* ------------------------------------------------------------------------------------------- start */
void port_w2c_trap(wasm_rt_trap_t t) {
    fprintf(stderr, "[port] trap: %s\n", wasm_rt_strerror(t));
    w2c_tomba2_port_wasm_fault(&inst, 0);
    leave(1);
}
static void on_fault(int sig, siginfo_t *si, void *uc) {
    static int again;
    signal(sig, SIG_DFL);
    if (again++) return;
    w2c_tomba2_port_wasm_fault(&inst, (u32)((uint8_t *)si->si_addr - MEM));   /* then the instruction faults again: the system's report */
}
static int g_argc, g_result;
static void start_h(void *u) { g_result = (int)w2c_tomba2_port_wasm_start(&inst, (u32)g_argc); }
__attribute__((visibility("default"))) int port_main(int argc, char **argv) {
    static char alt[1 << 16];
    stack_t ss = { .ss_sp = alt, .ss_size = sizeof alt };
    struct sigaction sa = { .sa_sigaction = on_fault, .sa_flags = SA_SIGINFO | SA_ONSTACK | SA_NODEFER };
    wasm_rt_init();
    wasm2c_tomba2_instantiate(&inst, 0);
    sigaltstack(&ss, 0);
    sigaction(SIGSEGV, &sa, 0); sigaction(SIGBUS, &sa, 0);
    char *o = P(w2c_tomba2_port_wasm_args(&inst)), *end = o + 65536;
    for (g_argc = 0; g_argc < argc && g_argc < 127; g_argc++) {
        size_t n = strlen(argv[g_argc]) + 1;
        if (n > (size_t)(end - o)) break;
        memcpy(o, argv[g_argc], n); o += n;
    }
    main_top = (char *)stack_pages(MAIN_STACK) + MAIN_STACK;
    port_w2c_call_on_stack(start_h, 0, main_top);
    return g_result;
}
#ifndef __ANDROID__
int main(int argc, char **argv) { return port_main(argc, argv); }
#endif
