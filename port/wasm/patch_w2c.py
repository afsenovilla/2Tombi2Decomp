#!/usr/bin/env python3
"""patch_w2c.py W2CDIR: what the PS1 code needs from wasm2c's module, as the i386 runtime's fault handlers give it.
Adapted from Tombi-Decomp's port2/wasm/patch_w2c.py (MIT, same author).
  - division by zero (and INT_MIN / -1) gives the R3000 result;
  - call_indirect does not check the function type (the game calls through pointers with other prototypes, which the
    register arguments of x86-64 / AAPCS64 tolerate), and an index that is no table index is a retail address: the
    module's port_wasm_target finds its code;
  - 32-bit hosts (armeabi-v7a): a 512 MB window, every address reduced to the console's physical one (KUSEG, KSEG0 and
    KSEG1 are the same memory, the module's own data lies below the scratchpad), and no bounds checks;
  - LLVM's traps for direct calls of another type go to the function."""
import os, re, sys
d = sys.argv[1]
p = os.path.join(d, "tomba2-impl.h")
s = open(p).read()
def rep(old, new):
    global s
    if old not in s: sys.exit("patch_w2c: pattern not found: " + old[:80])
    s = s.replace(old, new, 1)
i = s.index("#define DO_CALL_INDIRECT("); j = s.index("DO_CALL_INDIRECT(table, t, x, __VA_ARGS__))") + len("DO_CALL_INDIRECT(table, t, x, __VA_ARGS__))")
s = s[:i] + """extern void *port_w2c_func(w2c_tomba2 *instance, u32 x);   /* port/wasm/host.c */
#define CALL_INDIRECT(table, t, ft, x, ...) (((t)port_w2c_func(instance, (x)))(__VA_ARGS__))""" + s[j:]
rep("""       ? TRAP(DIV_BY_ZERO)                                        \\
       : (UNLIKELY((x) == min && (y) == -1)) ? TRAP(INT_OVERFLOW) \\""",
    """       ? (ut)((x) < 0 ? 1 : -1)                                   \\
       : (UNLIKELY((x) == min && (y) == -1)) ? (ut)(min)          \\""")
rep("""  ((UNLIKELY((y) == 0))      \\
       ? TRAP(DIV_BY_ZERO)   \\
       : (UNLIKELY((x) == min && (y) == -1)) ? 0 : (ut)((x) % (y)))""",
    """  ((UNLIKELY((y) == 0))      \\
       ? (ut)(x)             \\
       : (UNLIKELY((x) == min && (y) == -1)) ? 0 : (ut)((x) % (y)))""")
rep("""#define DIV_U(x, y) DIVREM_U(/, x, y)
#define REM_U(x, y) DIVREM_U(%, x, y)""",
    """#define DIV_U(x, y) ((UNLIKELY((y) == 0)) ? (0 * (x) - 1) : ((x) / (y)))
#define REM_U(x, y) ((UNLIKELY((y) == 0)) ? (x) : ((x) % (y)))""")
rep("static inline void load_data(", """#if UINTPTR_MAX == 0xffffffffu
#undef MEM_ADDR
#define MEM_ADDR(mem, addr, n) &(mem)->data[(u32)(addr) & 0x1FFFFFFFu]
#undef RANGE_CHECK
#define RANGE_CHECK(mem, offset, len) ((void)0)
#undef MEMCHECK
#define MEMCHECK(mem, a, t) ((void)0)
#endif
static inline void load_data(""")
open(p, "w").write(s)
stub = re.compile(r"^(\w[\w ]*?) (w2c_tomba2_0x2EL(\w+?)_bitcast_invalid(?:0x2E\d+)?)\(w2c_tomba2\* instance((?:, \w+ var_p\d+)*)\) \{\n  FUNC_PROLOGUE;\n(?:  [^\n]*\n)*?  UNREACHABLE;\n(?:  [^\n]*\n)*?\}", re.M)
defined = set(re.findall(r"\b(w2c_tomba2_\w+)\(w2c_tomba2\*", s)) | set(re.findall(r"\b(w2c_env_\w+)\(struct w2c_env\*", s))
nfix = nind = 0
def fix(m):
    global nfix
    ret, name, target, params = m.groups()
    fn = "w2c_tomba2_" + target
    if fn not in defined: sys.exit("patch_w2c: no function for the stub target " + target)
    ps = [x.split() for x in params.split(",") if x.strip()]
    call = "((%s (*)(w2c_tomba2*%s))&%s)(instance%s)" % (ret.replace("static ", ""), "".join(", " + t for t, n in ps), fn, "".join(", " + n for t, n in ps))
    nfix += 1
    return "%s %s(w2c_tomba2* instance%s) {\n  %s%s;\n}" % (ret, name, params, "" if ret.endswith("void") else "return ", call)
for f in sorted(os.listdir(d)):
    if not f.startswith("tomba2") or not f.endswith(".c"): continue
    fp = os.path.join(d, f); c = open(fp).read()
    c = stub.sub(fix, c)
    c, k = re.subn(r"instance->w2c_T0\.data\[[^\]]+\]\.module_instance", "instance", c)
    nind += k
    if re.search(r"_bitcast_invalid\w*\([^)]*\) \{\n  FUNC_PROLOGUE", c): sys.exit("patch_w2c: a bitcast_invalid stub is left in " + f)
    open(fp, "w").write(c)
print("patch_w2c: %d call stubs forward to their function, %d indirect calls" % (nfix, nind))
