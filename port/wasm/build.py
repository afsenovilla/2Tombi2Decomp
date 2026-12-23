#!/usr/bin/env python3
"""The port for 64-bit systems (docs/PORT.md 0.8): the game and its runtime compiled for wasm32 with clang, translated to
portable C by WABT's wasm2c, compiled for the host.  After Tombi-Decomp's port2/wasm/build.py (MIT, same author).

  python3 port/wasm/build.py [-j N] [--cc gcc] [--from STEP] [--until STEP]   -> build/wasm/tomba2w (x86-64 Linux)
  python3 port/wasm/build.py --until w2c                                      -> build/wasm/w2c: the C the Android build
                                                                                 compiles for arm64 with host.c
Steps: sources compile link ir w2c native.  Needs clang / llvm / lld 18, cmake, ninja and the matching build (build/*.elf).
WABT is cloned at a pinned tag and built in OUT/wabt-build (or WASM2C= names the tool and WASM2C_RT= its wasm2c/ folder)."""
import argparse, glob, os, re, shutil, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
HERE = os.path.dirname(os.path.abspath(__file__)); PORT = os.path.dirname(HERE); ROOT = os.path.dirname(PORT)
WABT_TAG = "1.0.36"
STEPS = ["sources", "compile", "link", "ir", "w2c", "native"]
ap = argparse.ArgumentParser()
ap.add_argument("--out", default=os.path.join(ROOT, "build", "wasm"))
ap.add_argument("-j", type=int, default=os.cpu_count())
ap.add_argument("--cc", default=os.environ.get("CC", "gcc"))
ap.add_argument("--native-flags", default="-O2")
ap.add_argument("--exe", default="tomba2w")
ap.add_argument("--from", dest="start", default="sources", choices=STEPS)
ap.add_argument("--until", dest="stop", default="native", choices=STEPS)
a = ap.parse_args()
OUT = os.path.abspath(a.out); GEN = os.path.join(OUT, "gen"); OBJ = os.path.join(OUT, "obj")
ENV = dict(os.environ, PORT_ARCH="wasm")
def want(s): return STEPS.index(a.start) <= STEPS.index(s) <= STEPS.index(a.stop)
def sh(cmd, **kw):
    print("+", " ".join(cmd)[:200], flush=True)
    subprocess.run(cmd, check=True, **kw)
def newer(out, ins): return os.path.exists(out) and os.path.getmtime(out) > max(os.path.getmtime(x) for x in ins)
def pool(jobs, deps):
    """jobs: (source, object, command prefix)"""
    def run(j):
        if newer(j[1], [j[0]] + deps): return None
        os.makedirs(os.path.dirname(j[1]), exist_ok=True)
        r = subprocess.run(j[2] + ["-c", j[0], "-o", j[1]], stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
        return j[0] + ":\n" + r.stdout[-3000:] if r.returncode else None
    errs = [e for e in ThreadPoolExecutor(a.j).map(run, jobs) if e]
    if errs: sys.exit("\n".join(errs[:10]))
WCC = ["clang", "--target=wasm32", "-O2", "-w", "-emit-llvm", "-ffreestanding", "-fno-builtin", "-fwrapv", "-fno-strict-aliasing",
       "-fno-delete-null-pointer-checks", "-ffp-contract=off", "-I" + os.path.join(PORT, "include")]
GAME = WCC + ["-std=gnu89", "-funsigned-char", "-fcommon", "-ftrivial-auto-var-init=zero", "-Wno-error=implicit-function-declaration",
              "-Wno-error=int-conversion", "-Wno-error=incompatible-function-pointer-types", "-Wno-error=implicit-int", "-Wno-error=return-type",
              "-Xclang", "-disable-llvm-passes", "-fno-discard-value-names"]   # link_ir.py works on the C as written
HDRS = glob.glob(os.path.join(PORT, "include", "*.h")) + glob.glob(os.path.join(PORT, "shims", "*.inc"))
RT = [f for d in ("runtime", "shims") for f in sorted(glob.glob(os.path.join(PORT, d, "*.c")))
      if os.path.basename(f) not in ("sys_linux_i386.c", "sys_win32_i386.c")]
def rt_obj(f): return os.path.join(OBJ, os.path.basename(os.path.dirname(f)), os.path.basename(f) + ".bc")

if want("sources"):
    m = re.search(r'PORT_PROGS "([^"]+)"', open(os.path.join(PORT, "CMakeLists.txt")).read())
    sh([sys.executable, os.path.join(PORT, "tools", "gen_t2.py"), "sources", GEN] + m.group(1).split(";"), env=ENV)
game = sorted(glob.glob(os.path.join(GEN, "src", "*.c")))
objs = [os.path.join(OBJ, "game", os.path.basename(f) + ".bc") for f in game] + [rt_obj(f) for f in RT]
if want("compile"):
    pool([(f, o, GAME) for f, o in zip(game, objs)] + [(f, rt_obj(f), WCC) for f in RT], HDRS)
    open(os.path.join(OBJ, "objects.txt"), "w").write("\n".join(objs) + "\n")
gen = [os.path.join(OBJ, "gen", f + ".bc") for f in ("thunks.c", "funcmap.c")]
if want("link"):
    sh([sys.executable, os.path.join(PORT, "tools", "gen_t2.py"), "link", GEN, "llvm-nm", os.path.join(OBJ, "objects.txt")], env=ENV)
    pool([(os.path.join(GEN, os.path.basename(o)[:-3]), o, WCC) for o in gen], HDRS)
if want("ir"):
    sh(["llvm-link", "-S", "-o", os.path.join(OUT, "merged.ll")] + objs + gen)
    sh([sys.executable, os.path.join(HERE, "link_ir.py"), os.path.join(OUT, "merged.ll"), GEN, os.path.join(OUT, "game.ll")])
    sh(["clang", "--target=wasm32", "-O2", "-c", os.path.join(OUT, "game.ll"), "-o", os.path.join(OUT, "game.o")])
    # the module's data above the RAM mirror and below the scratchpad (0x1F800000); the imports: port/wasm/host.c
    imports = os.path.join(OUT, "imports.txt")
    open(imports, "w").write("\n".join(sorted(set(re.findall(r"\bw2c_env_(\w+)\(struct w2c_env", open(os.path.join(HERE, "host.c")).read())))) + "\n")
    sh(["wasm-ld", "-o", os.path.join(OUT, "tomba2.wasm"), os.path.join(OUT, "game.o"), "--no-entry", "--no-gc-sections", "--global-base=33554432", "-z",
        "stack-size=16777216", "--max-memory=4294967296", "--allow-undefined-file=" + imports, "--export=__stack_pointer"])
W2 = os.path.join(OUT, "w2c")
if want("w2c"):
    tool, rt = os.environ.get("WASM2C"), os.environ.get("WASM2C_RT")
    if not tool:
        src, tool = os.path.join(OUT, "wabt-src"), os.path.join(OUT, "wabt-build", "wasm2c")
        rt = os.path.join(src, "wasm2c")
        if not os.path.exists(tool):
            if not os.path.exists(src):
                sh(["git", "clone", "-q", "--depth", "1", "--branch", WABT_TAG, "--recurse-submodules", "--shallow-submodules",
                    "https://github.com/WebAssembly/wabt.git", src])
            sh(["cmake", "-S", src, "-B", os.path.dirname(tool), "-G", "Ninja", "-DBUILD_TESTS=OFF", "-DBUILD_LIBWASM=OFF", "-DCMAKE_BUILD_TYPE=Release"])
            sh(["ninja", "-C", os.path.dirname(tool), "wasm2c"])
    shutil.rmtree(W2, ignore_errors=True); os.makedirs(W2)
    sh([tool, os.path.join(OUT, "tomba2.wasm"), "-n", "tomba2", "--num-outputs", "16", "-o", os.path.join(W2, "tomba2.c")])
    sh([sys.executable, os.path.join(HERE, "patch_w2c.py"), W2])
    for f in ("wasm-rt.h", "wasm-rt-impl.h", "wasm-rt-impl.c", "wasm-rt-impl-tableops.inc",
              "wasm-rt-exceptions.h"):
        shutil.copy(os.path.join(rt, f), W2)
if want("native"):
    fl = [a.cc] + a.native_flags.split() + ["-w", "-I" + W2, "-fno-strict-aliasing", "-fwrapv", "-ffp-contract=off",
          "-DWASM_RT_NONCONFORMING_UNCHECKED_STACK_EXHAUSTION=1", "-DWASM_RT_SKIP_SIGNAL_RECOVERY=1", "-DWASM_RT_TRAP_HANDLER=port_w2c_trap"]
    srcs = sorted(glob.glob(os.path.join(W2, "*.c"))) + [os.path.join(HERE, "host.c")]
    nobj = [os.path.join(OUT, "nobj-" + a.exe, os.path.basename(f) + ".o") for f in srcs]
    pool([(f, o, fl) for f, o in zip(srcs, nobj)], glob.glob(os.path.join(W2, "*.h")))
    sh([a.cc] + a.native_flags.split() + ["-o", os.path.join(OUT, a.exe)] + nobj + ["-lm", "-lpthread"])
