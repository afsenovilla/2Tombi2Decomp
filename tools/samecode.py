#!/usr/bin/env python3
"""Does an edit of the C change the code? Compiles src/<prog>/<prog>.c of the working tree and of a git revision with
the program's compiler and compares the compiler's assembly function by function, every symbol replaced by its address
(so a rename is no difference). Much faster than a build and it names the functions that changed; for readability work
(names, types, comments) on matched C. The full build (tools/build.py) stays the final check.

  python3 -I tools/samecode.py [PROG ...] [--ref HEAD] [-v]

Exit status 1 when a function differs. The revision's output is kept in build/samecode/<sha>/.
"""
import argparse, concurrent.futures as cf, glob, os, re, subprocess, sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cc

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
IDENT = re.compile(r"[A-Za-z_]\w*")
ADDR = re.compile(r"(?:func|D|jtbl)_([0-9A-F]{8})(?:_\w+)?$")


def progs():
    return sorted(p for p in os.listdir(os.path.join(ROOT, "src")) if os.path.exists(path(ROOT, p)))


def path(root, prog):
    return os.path.join(root, "src", prog, prog + ".c")


def symbols(root, prog):
    """name -> address: the program's names, then main's, then the shared scripts."""
    files = ["config/symbol_addrs_%s.txt" % prog, "config/aliases_%s.ld" % prog, "config/undefined_syms.ld",
             "config/scratchpad.ld"]
    if prog != "boot":
        files += ["config/global_names.ld", "config/symbol_addrs_main.txt"]
    out = {}
    for f in files:
        f = os.path.join(root, f)
        if os.path.exists(f):
            for m in re.finditer(r"^\s*(\w+)\s*=\s*0x([0-9A-Fa-f]+)\s*;", open(f).read(), re.M):
                out.setdefault(m.group(1), int(m.group(2), 16))
    return out


def assembly(root, prog, out):
    src = path(root, prog)
    o = cc.options(src)
    gcc = os.path.join(cc.OLDGCC, o["cc"])
    inc = os.path.join(root, "include")
    for cmd in ([gcc + "/cpp", "-undef", "-D__GNUC__=2", "-DMIPSEL", "-D_LANGUAGE_C", "-I" + inc, "-I" + inc + "/psyq",
                 src, out + ".i"],
                [gcc + "/cc1", "-quiet", "-w", "-funsigned-char"] + o["flags"].split() + [out + ".i", "-o", out + ".s"]):
        r = subprocess.run(cmd, capture_output=True, text=True, cwd=root)
        if r.returncode:
            raise cc.CompileError(r.stdout + r.stderr)
    return open(out + ".s").read()


def functions(asm, sym):
    """[(address or name, normalised text)] of each function, its jump tables and strings included."""
    def name(m):
        n = m.group(0)
        a = ADDR.match(n)
        if n in sym:
            return "@%08X" % sym[n]
        return "@" + a.group(1) if a else n
    out, seen = [], {}
    parts = re.split(r"(?m)^\t\.globl\t(\w+)\n(?=\t\.ent\t)", asm)
    names = parts[1::2]
    for n, body in zip(names, parts[2::2]):
        body = re.sub(r"\$L[CMeb]*\d+", lambda m: seen.setdefault(m.group(0), "L%d" % len(seen)), body)
        body = "\n".join(l for l in IDENT.sub(name, body).split("\n") if not re.match(r"\s*(#(?!nop)|\.(loc|file|stab))", l))
        out.append((name(re.match(r"\w+", n)), n, body))
        seen = {}
    return out


def compare(prog, ref_root, sha):
    """(names that differ, error text or None)"""
    d = os.path.join(ROOT, "build", "samecode")
    os.makedirs(os.path.join(d, sha), exist_ok=True)
    old = os.path.join(d, sha, prog)
    olds = open(old + ".s").read() if os.path.exists(old + ".s") else assembly(ref_root, prog, old)
    try:
        news = assembly(ROOT, prog, os.path.join(d, prog))
    except cc.CompileError as e:
        return [], str(e)
    a = {k: b for k, _, b in functions(olds, symbols(ref_root, prog))}
    b = [(k, n, t) for k, n, t in functions(news, symbols(ROOT, prog))]
    bad = [n for k, n, t in b if a.get(k) != t]
    bad += ["missing %s" % k for k in set(a) - {k for k, _, _ in b}]
    return bad, None


def ref_tree(rev):
    sha = subprocess.run(["git", "rev-parse", "--short=10", rev], cwd=ROOT, capture_output=True, text=True, check=True).stdout.strip()
    d = os.path.join(ROOT, "build", "samecode", sha, "tree")
    if not os.path.isdir(d):
        os.makedirs(d)
        t = subprocess.Popen(["git", "archive", sha, "src", "include", "config"], cwd=ROOT, stdout=subprocess.PIPE)
        subprocess.run(["tar", "x", "-C", d], stdin=t.stdout, check=True)
        os.symlink(os.path.join(ROOT, "include", "psyq"), os.path.join(d, "include", "psyq"))
    return d, sha


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("progs", nargs="*")
    ap.add_argument("--ref", default="HEAD")
    ap.add_argument("-v", action="store_true", help="list the functions of a program that did not change too")
    a = ap.parse_args()
    root, sha = ref_tree(a.ref)
    fail = False
    with cf.ThreadPoolExecutor(os.cpu_count()) as ex:
        todo = a.progs or progs()
        for p, (bad, err) in zip(todo, ex.map(lambda p: compare(p, root, sha), todo)):
            if err:
                print("%-5s does not compile:\n%s" % (p, "\n".join(err.splitlines()[:30])))
            elif bad:
                print("%-5s %d functions differ: %s" % (p, len(bad), " ".join(bad[:60])))
            elif a.v:
                print("%-5s same" % p)
            fail |= bool(err or bad)
    print("DIFFERENT" if fail else "same code")
    sys.exit(1 if fail else 0)


if __name__ == "__main__":
    main()
