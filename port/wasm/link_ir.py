#!/usr/bin/env python3
"""link_ir.py MERGED.ll GENDIR OUT.ll: what the linker script and the assembler do in the i386 build, on the one-module
LLVM IR of the wasm32 build (wasm-ld takes no linker script):
  - syms.ld `NAME = 0x800XXXXX;`: every use of @NAME becomes that constant address;
  - renames.txt `NAME NAME__def`: NAME is the definition NAME__def (gen_t2.py), at every use;
  - narrow parameters: `signext` / `zeroext` go from the definitions' parameters, so a callee extends what it is given
    (the game's callers may pass a whole int where the definition says s16; gcc i386 re-extends too);
  - $v0: a game function that returns nothing by its C (`void`, or an int one that runs off its end) returns the result
    of the last call it made, as in retail and in the i386 build, where the register just keeps it: script commands and
    states called through tables depend on it (Zippo's model in the New Game intro).  build.py compiles the game C
    without LLVM's passes, so no body is inlined before this."""
import os, re, sys
src, gen, dst = sys.argv[1:4]
addr = {m.group(1): int(m.group(2), 16) for m in re.finditer(r"^(\w+) = 0x([0-9A-Fa-f]+);", open(os.path.join(gen, "syms.ld")).read(), re.M)}
ren = dict(l.split() for l in open(os.path.join(gen, "renames.txt")))
NAME = re.compile(r'@("?)([\w.$]+)\1')
def use(m):
    n = m.group(2)
    if n in addr:
        a = addr[n]
        return "inttoptr (i32 %d to ptr)" % (a - (1 << 32) if a >> 31 else a)
    return "@" + ren[n] if n in ren and ren[n] in defs else m.group(0)
lines = open(src).read().split("\n")
defs = {m.group(1) for l in lines if l.startswith("define ") for m in [re.search(r'@"?([\w.$]+)"?\(', l)] if m}
native = {l.split()[1] for l in open(os.path.join(gen, "native.txt")) if l.strip()}
native |= {n + "__def" for n in native}
RET = re.compile(r"^define (?:[\w()]+ )*?(void|i\d+|ptr|float|double|\{[^}]*\}) @")
rets = {}
for l in lines:
    m = RET.match(l)
    if m: rets[re.search(r'@"?([\w.$]+)"?\(', l).group(1)] = m.group(1)
def real(n): return ren[n] if n in ren and ren[n] in defs else n
V0 = {n for n, r in rets.items() if n in native and r == "void"}
CALL = re.compile(r'^  (?:(%[\w.]+) = )?((?:tail |notail )?call )((?:zeroext |signext |noundef |range\([^)]*\) )*)(void|i\d+|ptr) (.*)$')
def v0(ls):
    """the definition's lines with the last call's result kept in %v0. and returned"""
    n = re.search(r'@"?([\w.$]+)"?\(', ls[0]).group(1)
    mine, slot, out, k = n in native, None, [], 0
    if n in V0:
        ls[0] = ls[0].replace(" void @", " i32 @", 1); slot = "%v0."
    elif mine and rets.get(n) == "i32" and any(x.startswith("  %retval = alloca i32") for x in ls): slot = "%retval"
    for l in ls:
        m = CALL.match(l)
        if m:
            res, call, attr, typ, rest = m.groups()
            t = re.match(r'(?:\([^)]*\) )?(?:@"?([\w.$]+)"?|(%[\w.]+))\(', rest)
            if t and typ == "void" and (real(t.group(1)) in V0 or rets.get(real(t.group(1))) == "i32" if t.group(1) else mine):
                k += 1; res, typ = "%%v0.%d" % k, "i32"
                l = "  %s = %s%si32 %s" % (res, call, attr, rest)
            out.append(l)
            if slot and t and res and typ != "void" and not (t.group(1) or "").startswith("llvm."):
                if typ == "ptr": out.append("  %s.x = ptrtoint ptr %s to i32" % (res, res)); res += ".x"
                elif typ in ("i8", "i16"):
                    out.append("  %s.x = %s %s %s to i32" % (res, "sext" if "signext" in attr else "zext", typ, res)); res += ".x"
                elif typ != "i32": continue
                out.append("  store i32 %s, ptr %s, align 4" % (res, slot))
            continue
        if slot == "%v0." and l == "  ret void":
            k += 1; out += ["  %%v0.%d = load i32, ptr %%v0., align 4" % k, "  ret i32 %%v0.%d" % k]; continue
        out.append(l)
        if slot == "%v0." and l == "entry:":
            out += ["  %v0. = alloca i32, align 4", "  store i32 0, ptr %v0., align 4"]
        elif slot == "%retval" and l.startswith("  %retval = alloca"): out.append("  store i32 0, ptr %retval, align 4")
    return out
k = 0
new = []
while k < len(lines):
    if lines[k].startswith("define "):
        e = lines.index("}", k); new += v0(lines[k:e]); k = e
    new.append(lines[k]); k += 1
lines = new
out = []
for l in lines:
    if l.startswith("declare "):
        n = re.search(r'@"?([\w.$]+)"?\(', l).group(1)
        if n in addr or n in ren and ren[n] in defs: continue
    elif l.startswith("@"):
        n = re.match(r'@"?([\w.$]+)"?', l).group(1)
        if n in addr or n in ren and ren[n] in defs: continue
        k = l.index("=")
        l = l[:k] + NAME.sub(use, l[k:])
    elif l.startswith("define "):
        k = l.index("(", l.index("@"))
        l = l[:k] + re.sub(r"\b(signext|zeroext) ", "", l[k:])
    elif "@" in l: l = NAME.sub(use, l)
    out.append(l)
open(dst, "w").write("\n".join(out))
