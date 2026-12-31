#!/usr/bin/env python3
"""Functions that still have an address for a name (`func_XXXXXXXX`), for the readability work.

    python3 -I tools/unnamed.py --copies          unnamed copies of a function that already has a name
    python3 -I tools/unnamed.py [--from A --to B] unnamed families (same opcodes in any program), most used first
        [--body N]                                ... with the first N characters of the C of one member

Needs the split asm of a build (tools/build.py).  A copy with `imm 0 calls 0` is the same code: it can take the
name, without the words that belong to the other area.  See AGENTS.md "Readability work on matched C"."""
import argparse
import collections
import glob
import os
import re

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DEF = re.compile(r"(?m)^(?!extern|return|typedef)(?:[A-Za-z_][\w \*]*[ \*])?(\w+)\([^;{}]*\)\s*\{\n[\s\S]*?^\}")


def unnamed(name):
    return name.startswith("func_")


def load_asm():
    out = {}
    for fn in glob.glob(os.path.join(ROOT, "asm", "*", "*matchings", "**", "*.s"), recursive=True):
        prog = os.path.relpath(fn, os.path.join(ROOT, "asm")).split(os.sep)[0]
        if prog == "boot" or "psyq" in fn:
            continue
        ins = []
        for line in open(fn):
            m = re.match(r"\s*/\* \w+ \w+ \w+ \*/\s+([a-z.].*)", line)
            if m:
                ins.append(re.sub(r"\.L\w+", "L", re.sub(r"/\*.*?\*/", "", m[1]).strip()))
        if ins:
            out[prog, os.path.basename(fn)[:-2]] = ins
    return out


def differences(a, b):
    """(immediates that differ, calls that differ) of two functions with the same opcodes."""
    imm = calls = 0
    for x, y in zip(a, b):
        if x.startswith("jal ") and y.startswith("jal "):
            local = [re.search(r"801[0-9A-F]{5}$", s) is not None for s in (x, y)]
            calls += x != y and not all(local)
        else:
            x, y = (re.sub(r"%(hi|lo)\([^)]*\)", "SYM", s) for s in (x, y))
            imm += x != y
    return imm, calls


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--copies", action="store_true")
    ap.add_argument("--min", type=int, default=12, help="shortest function for --copies (instructions)")
    ap.add_argument("--from", dest="lo", type=int, default=0)
    ap.add_argument("--to", dest="hi", type=int, default=40)
    ap.add_argument("--body", type=int, default=0)
    args = ap.parse_args()
    asm = load_asm()
    fams = collections.defaultdict(list)
    for key, ins in asm.items():
        ops = tuple(i.split()[0] for i in ins)
        fams[ops if len(ops) >= 12 else key].append(key)
    print("%d of %d functions have no name" % (sum(unnamed(n) for _, n in asm), len(asm)))
    if args.copies:
        for keys in sorted(fams.values(), key=lambda v: -len(v)):
            named = [k for k in keys if not unnamed(k[1])]
            if not named or len(asm[keys[0]]) < args.min:
                continue
            for k in keys:
                if unnamed(k[1]):
                    best = min(named, key=lambda q: sum(differences(asm[q], asm[k])))
                    print("%s %s: %d insns, imm %d calls %d, like %s %s" %
                          (k + (len(asm[k]),) + differences(asm[best], asm[k]) + best))
        return
    refs, body = collections.Counter(), {}
    for prog in {p for p, _ in asm}:
        path = os.path.join(ROOT, "src", prog, prog + ".c")
        if not os.path.exists(path):
            continue
        text = open(path).read()
        for m in DEF.finditer(text):
            body[prog, m[1]] = m[0]
        for name in re.findall(r"\bfunc_[0-9A-F]{8}\b", text):
            refs[(prog, name) if (prog, name) in asm else ("main", name)] += 1
    todo = [v for v in fams.values() if all(unnamed(n) for _, n in v)]
    todo.sort(key=lambda v: -(sum(refs[k] for k in v) + 3 * (len(v) - 1)))
    for i, v in list(enumerate(todo))[args.lo:args.hi]:
        print("#%d refs %d insns %d: %s" % (i, sum(refs[k] for k in v), len(asm[v[0]]),
                                            " ".join("%s:%s" % (p, n[5:]) for p, n in sorted(v))))
        if args.body:
            print("   ", re.sub(r"\s+", " ", body.get(v[0], "?"))[:args.body])


if __name__ == "__main__":
    main()
