#!/usr/bin/env python3
"""Import function and data names from the Tomba! 2 research Ghidra database (Tramontane, RiSNFoX and their Ghidra
server team; used with their permission, credit in docs/GHIDRA_RESEARCH.md) into config/symbol_addrs_<prog>.txt.

The input is a dump directory written by tools/ghidra/T2Dump.java (functions.tsv, data.tsv, comments.tsv, ...).
Their USA database is one program with overlay spaces: an entry `A00::80108A2C` belongs to a00, a bare address to
main. CRD / DEMO / GAME carry Ghidra's default names only, so only main and a00..a0l get names.

  python3 -I tools/import_ghidra.py DUMPDIR [--write] [--conflicts docs/ghidra_conflicts.tsv]
      [--header include/t2research.h] [--comments docs/ghidra_comments.tsv]

--header writes their own structs and enums (the /Tomba2/ category of types.tsv; fields.tsv, types.h) as C with
explicit padding and offset comments. --comments writes their plate / repeatable / function comments that state a
purpose (address, program, name, kind, text) as a tsv. Neither touches the build.

Rules (docs/GHIDRA_RESEARCH.md):
- functions: USER_DEFINED names at an address that starts a function of our split; IMPORTED (Psy-Q) names are
  never taken (our library names stay). A new name -> `name = 0xADDR; // type:func ghidra`.
- an address we already name differently is a conflict: ours stays when it is a Psy-Q name or a hand-made one
  (no tag); a Tomba2Edit name (`// t2e`, an older export of the same research) gives way to theirs, except the
  addresses in KEEP_OURS. Every conflict is listed (--conflicts writes them as a tsv).
- data: USER_DEFINED labels at an address our split already labels D_XXXXXXXX (a dlabel of the program's data /
  rodata, or a bss / outside symbol of build/undefined_syms_auto.<prog>.txt), so no blob is split anew. Scratchpad
  (0x1F8xxxxx) names are left to the docs (config/scratchpad.ld is shared by every program).
  -> `name = 0xADDR; // ghidra`. The old D_ name stays valid for C that uses it, and bss names get their
  definition, in config/aliases_<prog>.ld (plain `name = 0xADDR;` lines, which libsweep keeps).
- a name that is not a C identifier, or that another address of the program (or main, for an overlay) already
  uses, is skipped.
Re-running replaces the earlier `// ghidra` lines. Needs the split (asm/<prog>/) of the current build.
"""
import argparse, collections, glob, os, re, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PROGS = ["main"] + ["a0%s" % c for c in "0123456789abcdefghijkl"]
IDENT = re.compile(r"^[A-Za-z_][A-Za-z0-9_]*$")
# conflicts where our (Tomba2Edit) name is kept although theirs is newer (none in the 2026-12-02 import)
KEEP_OURS = set()
TAG = "ghidra"


def tsv(p):
    f = open(p, encoding="utf-8")
    h = f.readline().rstrip("\n").split("\t")
    return [dict(zip(h, l.rstrip("\n").split("\t"))) for l in f]


def space(e):
    x = e.split("::")
    return (x[0].lower() if len(x) > 1 else "main"), int(x[-1], 16)


def func_starts(prog):
    out = set()
    for f in glob.glob(os.path.join(ROOT, "asm", prog, "*matchings", prog, "*.s")):
        m = re.search(r"/\* \w+ ([0-9A-F]{8}) ", open(f).read())
        if m:
            out.add(int(m.group(1), 16))
    return out


def data_labels(prog):
    out = set()
    for f in glob.glob(os.path.join(ROOT, "asm", prog, "data", "*.s")):
        out |= {int(a, 16) for a in re.findall(r"(?m)^dlabel D_([0-9A-F]{8})$", open(f).read())}
    bss = set()
    p = os.path.join(ROOT, "build", "undefined_syms_auto.%s.txt" % prog)
    if os.path.exists(p):
        bss = {int(a, 16) for a in re.findall(r"(?m)^D_([0-9A-F]{8}) =", open(p).read())}
    return out, bss


def read_syms(prog):
    """[(line, name, addr, tags)] of config/symbol_addrs_<prog>.txt."""
    out = []
    p = os.path.join(ROOT, "config", "symbol_addrs_%s.txt" % prog)
    for l in open(p) if os.path.exists(p) else []:
        m = re.match(r"\s*(\w+)\s*=\s*0x([0-9A-Fa-f]+);\s*(?://(.*))?", l)
        out.append((l, m.group(1) if m else None, int(m.group(2), 16) if m else None,
                    (m.group(3) or "").split() if m else []))
    return out


def used_d_names(prog):
    txt = ""
    for f in glob.glob(os.path.join(ROOT, "src", prog, "**", "*.c"), recursive=True) + \
            glob.glob(os.path.join(ROOT, "include", "**", "*.h"), recursive=True):
        txt += open(f, errors="replace").read()
    return {int(a, 16) for a in re.findall(r"\bD_([0-9A-F]{8})\b", txt)}


def c_idents(prog):
    files = glob.glob(os.path.join(ROOT, "src", prog, "**", "*.c"), recursive=True) + \
        glob.glob(os.path.join(ROOT, "include", "**", "*.h"), recursive=True) + \
        [os.path.join(ROOT, "config", "aliases_%s.ld" % prog)]
    out = set()
    for f in files:
        if os.path.exists(f):
            out |= set(re.findall(r"\b[A-Za-z_]\w*\b", open(f, errors="replace").read()))
    return out


def rename_in_tree(prog, renames):
    """A taken-over name in the program's C (src/<prog>/), all at once (swaps stay swaps)."""
    pat = re.compile(r"\b(%s)\b" % "|".join(map(re.escape, renames)))
    for f in glob.glob(os.path.join(ROOT, "src", prog, "**", "*.c"), recursive=True):
        t = open(f).read()
        t2 = pat.sub(lambda m: renames[m.group(1)], t)
        if t2 != t:
            open(f, "w").write(t2)
            print("  renamed in", os.path.relpath(f, ROOT))


CTYPE = {"uchar": "u8", "u_char": "u8", "char": "s8", "short": "s16", "ushort": "u16", "u_short": "u16",
         "int": "s32", "long": "s32", "uint": "u32", "ulong": "u32", "u_long": "u32"}


def write_header(dump, path):
    types = [t for t in tsv(os.path.join(dump, "types.tsv")) if t["path"].startswith("/Tomba2/")]
    fields = collections.defaultdict(list)
    for f in tsv(os.path.join(dump, "fields.tsv")):
        fields[f["struct"]].append(f)
    th = open(os.path.join(dump, "types.h"), encoding="utf-8").read()
    names = {t["path"].rsplit("/", 1)[1] for t in types}
    enums = [t for t in types if t["kind"] == "EnumDB"]
    o = ["/* Structures and enums of the Tomba! 2 research Ghidra database (USA), by Tramontane, RiSNFoX and their\n",
         " * Ghidra server team, used with their permission (docs/GHIDRA_RESEARCH.md). Generated by\n",
         " * tools/import_ghidra.py --header: names, offsets, sizes and comments as they are in the database; field types\n",
         " * mapped to the project's (enum fields keep the database's storage size). Not used by matched C: a reference\n",
         " * for drafts and hand work (include/actor.h cites the actor fields). */\n",
         "#ifndef T2RESEARCH_H\n#define T2RESEARCH_H\n\n#include \"common.h\"\n\n"]
    esize = {}
    for t in sorted(enums, key=lambda t: t["path"].rsplit("/", 1)[1]):
        n = t["path"].rsplit("/", 1)[1]
        esize[n] = int(t["size"])
        m = re.search(r"typedef enum %s \{(.*?)\n\} %s;" % (n, n), th, re.S)
        if not m:
            continue
        head, _, body = m.group(1).partition("\n")
        hc = re.sub(r"^/\*\s*|\s*\*/$", "", head.strip())
        o.append("/* %s (%s)%s */\n" % (n, t["path"].rsplit("/", 1)[0][1:], ". " + hc if hc else ""))
        o.append("enum %s {\n" % n)
        for l in body.split("\n"):
            mm = re.match(r"\s*(\w+)=(\w+)\s*(/\*.*?\*/)?\s*,?\s*$", l)
            if mm:
                o.append("    %s_%s = %s,%s\n" % (n, mm.group(1), mm.group(2), " " + mm.group(3) if mm.group(3) else ""))
        o.append("};\n\n")
    structs = sorted((t for t in types if t["kind"] == "StructureDB"), key=lambda t: t["path"].rsplit("/", 1)[1])
    for t in structs:
        o.append("struct %s;\n" % t["path"].rsplit("/", 1)[1])
    o.append("\n")
    # by-value members first: a struct used inside another is defined before it
    order, seen = [], set()

    def visit(t):
        n = t["path"].rsplit("/", 1)[1]
        if n in seen:
            return
        seen.add(n)
        for f in fields[n]:
            b = re.match(r"(\w+)", f["type"]).group(1)
            if b in names and "*" not in f["type"] and b not in esize:
                visit(next(x for x in structs if x["path"].endswith("/" + b)))
        order.append(t)
    for t in structs:
        visit(t)
    for t in order:
        n = t["path"].rsplit("/", 1)[1]
        size = int(t["size"])
        m = re.search(r"struct %s \{ /\* (.*?) \*/" % n, th)
        o.append("/* %s (%s), 0x%X bytes%s */\n" % (n, t["path"].rsplit("/", 1)[0][1:], size,
                                                  ". " + m.group(1) if m else ""))
        o.append("typedef struct %s {\n" % n)
        off, k = 0, 0
        for f in sorted(fields[n], key=lambda f: int(f["offset"], 16)):
            fo, fs = int(f["offset"], 16), int(f["size"])
            if fo < off:
                continue
            if fo > off:
                o.append("    /* 0x%02X */ u8 pad_%02X[0x%X];\n" % (off, off, fo - off))
            ty, arr = f["type"], ""
            ma = re.match(r"(.*?)((?:\[\d+\])+)$", ty)
            if ma:
                ty, arr = ma.group(1), ma.group(2)
            if ty.endswith(" *32"):
                b = ty[:-4]
                ct = ("struct %s *" % b) if b in names else ("%s *" % CTYPE.get(b, "void" if b == "void" else "u8"))
            elif ty in esize:
                ct = {1: "u8", 2: "u16", 4: "u32"}[esize[ty]]
                f = dict(f, comment=("enum %s. " % ty) + f["comment"])
            elif ty in names:
                ct = ty
            else:
                ct = CTYPE.get(ty, "u8")
                if ty not in CTYPE:     # a library type (SpuVolume, RECT, ...): kept as bytes of its size
                    f = dict(f, comment="%s. %s" % (ty, f["comment"]))
                    if not arr:
                        arr = "[0x%X]" % fs
            fname = f["name"] if IDENT.match(f["name"]) else "field_%02X" % fo
            com = f["comment"].replace("*/", "* /").strip()
            o.append("    /* 0x%02X */ %s%s%s%s;%s\n" % (fo, ct, "" if ct.endswith("*") else " ", fname, arr,
                                                     "  /* %s */" % com if com else ""))
            off = fo + fs
        if off < size:
            o.append("    /* 0x%02X */ u8 pad_%02X[0x%X];\n" % (off, off, size - off))
        o.append("} %s; /* 0x%X */\n\n" % (n, size))
    o.append("#endif\n")
    open(path, "w").writelines(o)
    print("header: %d structs, %d enums -> %s" % (len(structs), len(enums), os.path.relpath(path, ROOT)))


def write_comments(dump, path):
    fs = tsv(os.path.join(dump, "functions.tsv"))
    ds = tsv(os.path.join(dump, "data.tsv"))
    name = {}
    for f in fs:
        if f["source"] == "USER_DEFINED":
            name[f["entry"]] = f["name"]
    for d in ds:
        if d["source"] == "USER_DEFINED":
            name.setdefault(d["address"], d["name"].split("::")[-1])
    rows = []
    for c in tsv(os.path.join(dump, "comments.tsv")):
        if c["kind"] not in ("PLATE", "REPEATABLE", "FUNCTION") or c["address"] not in name:
            continue
        prog, ad = space(c["address"])
        if prog not in PROGS:
            continue
        rows.append((prog, ad, name[c["address"]], c["kind"].lower(), c["text"].replace("\t", " ").strip()))
    seen, out = set(), []
    for r in sorted(rows, key=lambda r: (PROGS.index(r[0]), r[1])):
        if (r[0], r[1], r[4]) not in seen:
            seen.add((r[0], r[1], r[4])); out.append(r)
    with open(path, "w") as f:
        f.write("prog\taddress\tname\tkind\tcomment\n")
        for r in out:
            f.write("%s\t0x%08X\t%s\t%s\t%s\n" % r)
    print("comments: %d -> %s" % (len(out), os.path.relpath(path, ROOT)))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("dump")
    ap.add_argument("--write", action="store_true")
    ap.add_argument("--conflicts", help="write the conflict list (tsv) here")
    ap.add_argument("--header", help="write their structs / enums as C here")
    ap.add_argument("--comments", help="write their purpose comments (tsv) here")
    a = ap.parse_args()
    if a.header:
        write_header(a.dump, a.header)
    if a.comments:
        write_comments(a.dump, a.comments)
    if a.header or a.comments:
        return
    fs = tsv(os.path.join(a.dump, "functions.tsv"))
    ds = tsv(os.path.join(a.dump, "data.tsv"))
    funcs = collections.defaultdict(dict)
    for f in fs:
        if f["source"] != "USER_DEFINED":
            continue
        prog, ad = space(f["entry"])
        funcs[prog][ad] = f["name"]
    datas = collections.defaultdict(lambda: collections.defaultdict(list))
    for d in ds:
        if d["source"] != "USER_DEFINED":
            continue
        prog, ad = space(d["address"])
        datas[prog][ad].append(d["name"].split("::")[-1])
    main_names = {n for _, n, _, _ in read_syms("main") if n}
    conflicts = []
    stat = collections.Counter()
    for prog in PROGS:
        if not os.path.isdir(os.path.join(ROOT, "asm", prog)):
            sys.exit("no split of %s: run tools/build.py first" % prog)
        allsyms = read_syms(prog)
        lines = [x for x in allsyms if TAG not in x[3]]
        # data an earlier import named: the split no longer calls it D_ (its alias lines stay in aliases_<prog>.ld)
        prev = {ad for _, n, ad, t in allsyms if n and TAG in t and "type:func" not in t}
        ours = {ad: (n, t) for _, n, ad, t in lines if n}
        taken = {n for _, n, _, _ in lines if n}
        # names the program's C, the headers or the alias file already use (library data such as GEnv, StRgb24)
        taken |= c_idents(prog) - {n for _, n, _, t in allsyms if n and TAG in t}
        starts = func_starts(prog)
        dl, bss = data_labels(prog)
        replace = {}          # addr -> new name of a t2e line
        new = []              # (addr, name, kind)
        st = collections.Counter()
        renames = {}          # old (Tomba2Edit) name -> theirs, for the C that uses it

        def free(n):
            if not IDENT.match(n):
                st["not an identifier"] += 1; return False
            if n in taken or (prog != "main" and n in main_names):
                st["name taken"] += 1; return False
            return True
        # names a taken-over Tomba2Edit name frees (swapped pairs: 0x8001FAE0 / 0x80020868, a03 0x8010F1A0 / 0x8010F968)
        for ad, n in funcs.get(prog, {}).items():
            if ad in starts and ad in ours and ours[ad][0] != n and "t2e" in ours[ad][1] \
                    and "psyq" not in ours[ad][1] and ad not in KEEP_OURS:
                taken.discard(ours[ad][0])
        for ad, n in sorted(funcs.get(prog, {}).items()):
            if ad not in starts:
                st["func: not a function start"] += 1; continue
            if ad in ours:
                o, t = ours[ad]
                if o == n:
                    st["func: same name"] += 1; continue
                take = "t2e" in t and "psyq" not in t and ad not in KEEP_OURS
                kind = "psyq" if "psyq" in t else ("t2e" if "t2e" in t else "hand")
                if take and not free(n):
                    take = False
                if not take:
                    taken.add(o)
                conflicts.append((prog, ad, o, kind, n, "theirs" if take else "ours"))
                if take:
                    replace[ad] = n; taken.add(n); renames[o] = n; st["func: renamed (conflict)"] += 1
                continue
            if free(n):
                new.append((ad, n, "func")); taken.add(n); st["func: added"] += 1
        aliases = {}
        used = used_d_names(prog)
        for ad, ns in sorted(datas.get(prog, {}).items()):
            if ad >> 20 == 0x1F8:
                st["data: scratchpad (docs only)"] += 1; continue
            if ad in ours:
                st["data: already named"] += 1; continue
            if ad not in dl and ad not in bss and ad not in prev:
                st["data: no D_ label of ours"] += 1; continue
            n = ns[0]
            if not free(n):
                continue
            new.append((ad, n, "data")); taken.add(n); st["data: added"] += 1
            if ad in bss:
                aliases[n] = ad
            if ad in used:
                aliases["D_%08X" % ad] = ad
        stat.update(st)
        print("%-4s func +%d (renamed %d), data +%d  %s" % (prog, st["func: added"], st["func: renamed (conflict)"],
                                                         st["data: added"], dict(st)))
        if a.write:
            out = []
            for l, n, ad, t in lines:
                if n and ad in replace:
                    continue
                out.append(l if l.endswith("\n") else l + "\n")
            for ad, n in sorted(replace.items()):
                new.append((ad, n, "func"))
            for ad, n, kind in sorted(new):
                out.append("%s = 0x%08X; // %s%s\n" % (n, ad, "type:func " if kind == "func" else "", TAG))
            open(os.path.join(ROOT, "config", "symbol_addrs_%s.txt" % prog), "w").writelines(out)
            if renames:
                rename_in_tree(prog, renames)
            if aliases:
                sys.path.insert(0, os.path.join(ROOT, "tools"))
                import libsweep
                al = libsweep.read_aliases(prog)
                al.update(aliases)
                libsweep.write_aliases(prog, al)
    print("total", dict(stat))
    print("conflicts:", len(conflicts))
    for c in conflicts:
        print("  %-4s 0x%08X ours %s (%s) theirs %s -> %s" % c)
    if a.conflicts:
        with open(a.conflicts, "w") as f:
            f.write("prog\taddress\tours\tour_source\ttheirs\tkept\n")
            for c in conflicts:
                f.write("%s\t0x%08X\t%s\t%s\t%s\t%s\n" % c)


if __name__ == "__main__":
    main()
