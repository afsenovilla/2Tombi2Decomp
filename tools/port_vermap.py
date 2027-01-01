#!/usr/bin/env python3
"""Where the USA program's functions and data are in another version of the game: the address table the native port uses
to run that version's disc (port/runtime/version_<ver>.inc, docs/PORT.md 0.11).

Functions: each USA function of MAIN (asm/main, config/main.yaml) as a masked word sequence (funcstats.mask) searched in
the other MAIN.EXE; several hits: the one nearest the shift of its neighbours.  Functions that changed are aligned word
by word inside the gap their neighbours leave.  Data: every lui / lo pair of the matched functions gives (USA address,
other address); the votes must agree.  The output holds addresses and library names only, nothing of the game.

  python3 -I tools/port_vermap.py es [--write] [--func 80050B08,...] [--data 800BF544,...] [--missing]
"""
import argparse, bisect, collections, difflib, glob, os, re, struct, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from funcstats import mask, programs, ROOT, MEMOPS

BASE = 0x80010000
HOOKS = [0x80045CAC, 0x80046E2C,         # runtime/debugmenu.c (noclip)
         0x8007712C, 0x8002B278]         # runtime/widescreen.c (view cones)
# the game variables the port itself reads or writes: PORT_VA() in port/, the packet buffers of main()
DATA = [0x800BF544, 0x800BFE68, 0x800BF870, 0x800E7E80, 0x800BF839, 0x800BF83A, 0x800BF841, 0x800BED88, 0x800BED8C]


def words(b):
    n = len(b) // 4
    return struct.unpack("<%dI" % n, b[:n * 4])


def load(ver):
    """-> (USA words, other words, USA function starts, text end), word 0 at 0x80010000"""
    for prog, b, delta, ts, te, addrs in programs():
        if prog == "main":
            break
    other = open(os.path.join(ROOT, "game", ver, "MAIN.EXE"), "rb").read()
    return words(b[0x800:]), words(other[0x800:]), addrs, te + delta


def match_functions(uw, ow, addrs, end):
    um, om = [mask(w) for w in uw], [mask(w) for w in ow]
    idx = collections.defaultdict(list)
    for i in range(len(om) - 3):
        idx[tuple(om[i:i + 4])].append(i)
    ends = addrs[1:] + [end]
    hits = {}
    for s, e in zip(addrs, ends):
        fm = um[(s - BASE) // 4:(e - BASE) // 4]
        while fm and fm[-1] == 0:
            fm.pop()
        if len(fm) < 4:
            k = [i for i in range(len(om) - len(fm)) if om[i:i + len(fm)] == fm] if fm else []
        else:
            k = [i for i in idx.get(tuple(fm[:4]), []) if om[i:i + len(fm)] == fm]
        u = uw[(s - BASE) // 4:]
        if u[0] in (0x240A00A0, 0x240A00B0, 0x240A00C0):      # a BIOS call: which one is in the numbers the mask hides
            k = [i for i in k if ow[i] == u[0] and ow[i + 2] == u[2]]
        elif u[1] == 0xC:                                     # Enter / ExitCriticalSection: a syscall number
            k = [i for i in k if ow[i] == u[0]]
        hits[s] = [BASE + 4 * i for i in k]
    fmap = {s: h[0] for s, h in hits.items() if len(h) == 1 and ends[addrs.index(s)] - s >= 0x20}
    # drop matches out of order (the two links keep the objects' order)
    for _ in range(3):
        ks = sorted(fmap)
        for a, b, c in zip(ks, ks[1:], ks[2:]):
            if a in fmap and b in fmap and not fmap[a] < fmap[b] < fmap[c] and fmap[a] < fmap[c]:
                fmap.pop(b, None)
    ks = sorted(fmap)
    for s in addrs:
        if s in fmap:
            continue
        i = bisect.bisect(ks, s)
        lo = fmap[ks[i - 1]] if i else BASE
        hi = fmap[ks[i]] if i < len(ks) else BASE + 4 * len(om)
        near = lo - ks[i - 1] if i else 0
        c = [h for h in hits[s] if lo < h < hi]
        if c:
            fmap[s] = min(c, key=lambda h: abs(h - s - near))
    # changed functions: align the gap between mapped neighbours
    ks = sorted(fmap)
    changed = {}
    for s, e in zip(addrs, ends):
        if s in fmap:
            continue
        i = bisect.bisect(ks, s)
        if not i or i >= len(ks):
            continue
        a, b = ks[i - 1], ks[i]
        u = um[(a - BASE) // 4:(b - BASE) // 4]
        o = om[(fmap[a] - BASE) // 4:(fmap[b] - BASE) // 4]
        off = (s - a) // 4
        for blk in difflib.SequenceMatcher(None, u, o, autojunk=False).get_matching_blocks():
            if blk.a <= off < blk.a + blk.size:
                changed[s] = fmap[a] + 4 * (blk.b + off - blk.a)
    return fmap, changed


def match_data(uw, ow, fmap, addrs, end):
    ends = dict(zip(addrs, addrs[1:] + [end]))
    votes = collections.defaultdict(collections.Counter)
    sx = lambda v: (v & 0xFFFF) - ((v & 0x8000) << 1)
    for s, t in fmap.items():
        hu, ho = {}, {}
        for k in range((ends[s] - s) // 4):
            a, b = uw[(s - BASE) // 4 + k], ow[(t - BASE) // 4 + k]
            op, rs, rt = a >> 26, a >> 21 & 31, a >> 16 & 31
            if op == 0x0F:
                hu[rt], ho[rt] = (a & 0xFFFF) << 16, (b & 0xFFFF) << 16
            elif (op in MEMOPS or op == 9) and rs in hu:
                x, y = hu[rs] + sx(a), ho[rs] + sx(b)
                if x >> 24 == 0x80:
                    votes[x][y] += 1
                if op == 9 and rt == rs:
                    del hu[rs]
    return votes


def changed_data(uw, ow, changed, addrs, end):
    """(USA address, other address) pairs of `addiu` / `sw` ... in aligned runs of the functions that changed (main())"""
    ends = dict(zip(addrs, addrs[1:] + [end]))
    sx = lambda v: (v & 0xFFFF) - ((v & 0x8000) << 1)
    for s, t in changed.items():
        n = (ends[s] - s) // 4
        u, o = uw[(s - BASE) // 4:][:n], ow[(t - BASE) // 4:][:n + 64]
        hu, ho = {}, {}
        for blk in difflib.SequenceMatcher(None, [mask(w) for w in u], [mask(w) for w in o], autojunk=False).get_matching_blocks():
            for k in range(blk.size):
                a, b = u[blk.a + k], o[blk.b + k]
                op, rs, rt = a >> 26, a >> 21 & 31, a >> 16 & 31
                if op == 0x0F:
                    hu[rt], ho[rt] = (a & 0xFFFF) << 16, (b & 0xFFFF) << 16
                elif (op in MEMOPS or op == 9) and rs in hu:
                    yield hu[rs] + sx(a), ho[rs] + sx(b)
                    if op == 9 and rt == rs:
                        del hu[rs]


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("ver")
    ap.add_argument("--write", action="store_true")
    ap.add_argument("--func", default="")
    ap.add_argument("--data", default="")
    ap.add_argument("--missing", action="store_true")
    a = ap.parse_args()
    uw, ow, addrs, end = load(a.ver)
    fmap, changed = match_functions(uw, ow, addrs, end)
    votes = match_data(uw, ow, fmap, addrs, end)
    for x, y in changed_data(uw, ow, changed, addrs, end):
        votes[x][y] += 1
    print("%d functions of MAIN: %d the same, %d changed but placed, %d not found; %d data addresses"
          % (len(addrs), len(fmap), len(changed), len(addrs) - len(fmap) - len(changed), len(votes)))
    for x in filter(None, a.func.split(",")):
        x = int(x, 16)
        print("func %08X -> %s" % (x, "%08X same" % fmap[x] if x in fmap else "%08X changed" % changed[x] if x in changed else "?"))
    for x in filter(None, a.data.split(",")):
        x = int(x, 16)
        print("data %08X -> %s" % (x, ", ".join("%08X (%d)" % (y, n) for y, n in votes[x].most_common(3)) or "?"))
    lib = []
    for l in open(os.path.join(ROOT, "build", "port", "gen", "funcmap.c")):
        m = re.match(r'  \{0x(\w+), (\d), "(\w+)", "(\w+)"\},', l)
        if m:
            lib.append((int(m.group(1), 16), m.group(3), m.group(4)))
    gone = [x for x in lib if x[0] not in fmap and x[0] not in changed]
    print("%d library functions, %d changed, not found: %s" % (len(lib), sum(x[0] in changed for x in lib), " ".join("%s@%08X" % (n, x) for x, n, _ in gone)))
    if a.write:
        code = sorted((fmap[x], x) for x in [x for x, _, _ in lib] + HOOKS if x in fmap)
        data = []
        for x in DATA:
            y = votes[x].most_common(1)
            if not y:       # never used by name in a matched function: as far from it as the nearest one that is
                n = min((k for k in votes if votes[k] and abs(k - x) < 0x20), key=lambda k: abs(k - x), default=None)
                if n is not None:
                    y = [(votes[n].most_common(1)[0][0] + x - n, 1)]
                    print("%08X -> %08X (from %08X)" % (x, y[0][0], n))
            if not y or len(votes[x]) > 1 and votes[x].most_common(2)[1][1] * 4 > y[0][1]:
                sys.exit("%08X: no clear address (%s)" % (x, votes[x]))
            data.append((y[0][0], x))
        out = os.path.join(ROOT, "port", "runtime", "version_%s.inc" % a.ver)
        with open(out, "w") as f:
            f.write("/* generated by tools/port_vermap.py %s --write: {address here, USA address} */\n" % a.ver)
            for n, t in (("code", code), ("data", data)):
                f.write("static const PortVerAddr %s_%s[] = {\n" % (a.ver, n))
                for i in range(0, len(t), 4):
                    f.write("    " + " ".join("{0x%08Xu, 0x%08Xu}," % p for p in t[i:i + 4]) + "\n")
                f.write("};\n")
        print("wrote", out)
    print("changed: " + " ".join("%s@%08X->%08X" % (n, x, changed[x]) for x, n, _ in lib if x in changed))


if __name__ == "__main__":
    main()
