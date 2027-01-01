# AGENTS.md: how to work on 2tombi2decomp

The guide for any agent (a coordinator session, a hand-matching subagent, a tools agent, or another tool that reads
AGENTS.md). Read it together with CLAUDE.md (session rules, build cheatsheet) and the newest sections of
docs/STATUS.md (current numbers, near misses, open tool work). **Keep this file, CLAUDE.md and docs/STATUS.md up to
date every time something new is learned or decided**: a recipe, a tool, a compiler fact, a decision, a pitfall.
STATUS.md is the dated log; this file is the distilled, current knowledge.

## The project in five lines

- Matching decompilation of Tombi! 2 / Tomba! 2 (PS1, 1999), reference **USA SCUS-94454**; 29 programs (boot
  SCUS_944.54, MAIN.EXE, the area overlays A00..A0L, GAME, DEMO, OPN, SOP, CRD), each rebuilt byte-identical
  (`python3 tools/build.py`, sha1 against the disc).
- **Byte-matching only** (the user's decision): no NON_MATCHING / equivalent C in src/. A function counts when its C
  compiles to exactly the retail bytes; everything else stays INCLUDE_ASM.
- Game C: `src/<prog>/<prog>.c` (one file per program). Library C (Psy-Q 4.4 and the boot region module): one file
  per function in `src/<prog>/psyq/<lib>/`. Overlay-local names of globals: `config/aliases_<prog>.ld`.
- Never commit game data, binaries, asm/, build/, include/psyq/, dumps or screenshots. English in everything
  generated; the chat with the user is in Spanish.
- Progress: `python3 -I tools/progress.py --phases`; README block: `python3 -I tools/readme_progress.py`.

## Compilers (tools/cc.py; set-up lines at the top of a C file)

- **Game code**: gcc 2.8.1 (old-gcc gcc-2.8.1-psx) `-O2 -G0 -funsigned-char` + maspsx (ASPSX 2.79) + GNU as. The
  default; no header needed.
- **Psy-Q library** (Sony built it with other compilers): try, in this order,
  1. `// CC gcc-2.8.1-psx`, `// FLAGS -O2 -G0 -mno-split-addresses`, `// AS gnu` (libgpu, libcd, libspu, libc2);
  2. the same plus `-fno-delayed-branch`;
  3. `// CC gcc-2.7.2-psx`, `// AS gnu` (libsnd, libpad, libcd/libetc statics; `-O1` once);
  4. any of these with `// CC gcc-2.8.1-nocse` instead of 2.8.1: **Sony's library compiler had no post-reload CSE**
     (no `move a2,a1` for two zero arguments, no `sllv` with a register holding 16, no `and x,v0` with v0 = 1).
     tools/setup_native.sh makes it from the stock cc1 (one byte patched, sha1 checked);
  5. **the library compiler also hoists more loop invariants around loops that contain calls** (constants and
     global loads kept in saved registers: `li s8,-1` in CdControl, the five constants of _SsVmInit). Patching the
     `loop_has_call` multiplier of scan_loop reproduces it (gcc-2.7.2-psx cc1 file offsets 0xC6C66 / 0xC6C6D,
     gcc-2.8.1 0xDC87D / 0xDC884); it is per file (CD_cachefile breaks with it). Set-ups (tools/setup_native.sh,
     sha1 checked): `// CC gcc-2.7.2-loop4` (both multipliers 4; _spu_gcSPU matches as is), `// CC gcc-2.8.1-loop2`
     (call case 2) and `// CC gcc-2.8.1-nocse-loop2`; libsweep / libnear `--loop` / `--only-loop`, pzsweep `--loop`
     and `--cc A,B` (a compiler no set-up names takes its stock family's set-ups). Under loop4 a function can get
     an unused 8-byte frame slot (_SsClose: `vars= 8`, frame 32 for retail's 24, all code equal). Without the
     patched compilers, reach the same code by hand: a constant local assigned at the end of the do/while body is
     hoisted last (`m1 = -1; } while (--count != m1);`), a long-lived local declared before the loop (`int one =
     1;`) gets reload's `li t0,K`, and `one = 1` at the top of the body keeps `x & (one << bit)` as sllv/and.
  gcc 2.7.2 gives a for / while loop with a non-constant bound an unused 8-byte frame slot: write `i = 0; if (n >
  0) do { ...; i++; } while (i < n);` (the guard compares the bound with 0; `continue` -> a goto before the
  increment); a 2.7.2 near miss with a frame 8 / 16 bytes too big is this. `la reg, sym+off` followed by stores from
  that register means gcc 2.8.1 `-mno-split-addresses` (2.7.2 folds a constant pointer into `sw sym+off`).
  The region module in boot is partly gcc 2.7.2: try it first there; CdControlF needs `AS gnu` under 2.7.2.
  Plus the asm rewrites Sony's compiler needs: `// EPILOGUE sony` (nothing in the `j $31` delay slot; ra restore then
  `addiu sp; jr ra; nop`) and `// RETURN sony` (one shared final `jr ra; nop`; `sony first` keeps an early
  `return K;` after its test; `sony thread` sends a branch to a `j ret; li v0,K` block to the return). An empty
  `__asm__ volatile("");` before the closing brace (or `goto end; ... end: __asm__ volatile(""); return r;`)
  reproduces Sony's single exit where RETURN sony is not enough (merged arm tails, early return branching to the exit
  with `move v0,zero` in the delay slot, restores after the last stores).
- Library C sources to adapt (MIT): psx_tomba (/tmp/psx_tomba), psyz (/opt/psyz/decomp/src, Psy-Q 4.0, with the
  4.0 SDK headers in /opt/psyz_inc/og made by setup_native.sh), psy-q-decomp (/opt/psy-q-decomp/src,
  `-DVERSION=40`); `tools/pzsweep.py --install` compiles their files whole and finds any pending function of the
  same bytes, named or not (`-DPERMUTER` keeps their INCLUDE_ASM out). Mark each file `// Source: ...`; keep THIRD_PARTY_NOTICES.md
  current. 4.0 differs from 4.4 in places (libsnd `_svm_voice` is 0x38 bytes in 4.4; SeqStruct `l_count`, `unk21..23`,
  `vab_id` are signed char; `_SsSndStop` has no SsUtReverbOff; the full list is in STATUS 2026-11-22 (8)).
- Jump tables: a C `switch` keeps the retail table (tools/jtbl.py rewrites %hi/%lo and bare `$Lnn` operands).
- GTE: `#include "gte.h"` (real cop2 command words over psyq/inline_c.h's placeholders).
- Functions hand-written in assembly in the original (BIOS stubs, setjmp, libgte RotMatrix*, DecDCTvlc, ...) are
  marked "asm by design" (tools/asm_by_design.py) and count as done. Game code too (`--game`, 2026-11-24): no
  stack frame plus a trapping `add` / `addi` / `sub` or an `or rd, $zero, rs` move (gcc 2.8.1 never emits either;
  none of the matched game code has one): a `// ASM by design: ...` line right above the INCLUDE_ASM line. 12
  marked, the GTE primitive-list builders of a00 / a04 / a05 / a07 / a08 / a0l. splat's `/* Handwritten function */`
  header alone means nothing (GTE macros set it).

## Order of work for a scope

0. **The work queue**: `python3 -I tools/workqueue.py <progs> [--top 30] [--max-size 0x400]` (build/queue_<progs>.csv;
   run `tools/inlined.py <progs>` first for its `inl` column): every pending function with its callees (jal targets
   resolved in its program, then MAIN / boot), how many are still pending, size, jump tables (`jt`), inlined matched
   bodies, family / exact copies; the ones that call no pending function first, then by size x exact copies. Take
   targets from the top; its last line names the pending callees that block the most functions (MAIN's
   f_PlaySoundEffect blocks 521 pending functions over all programs, 2026-11-23).
1. **Families**: `python3 -I tools/families.py --by-scope`: pending functions with exact copies in several programs.
   Match one, then `python3 -I tools/nearcopy.py <progs> --install` fills the copies. Siblings that differ in
   constants, store lists, load signedness or the place of a store around a call (the family template method):
   `python3 -I tools/sibling.py --from PROG:NAME [--src scratch.c] --install` right after the first member
   matches (all programs; the scratch need not be installed yet), or `tools/sibling.py [progs] --install` over all
   matched C (ratio 0.65, about 6 minutes for every program); its near/ files say which edits it made.
2. **Inlined bodies**: `python3 -I tools/inlined.py <progs>` (build/inlined_<progs>.csv): pending functions that
   contain a matched function inlined. Copy the matched C as a `static inline` helper (`/* NAME, inlined */`) and
   call it. Big dispatchers are usually a switch over several such handlers: `python3 -I tools/dispatch.py --list
   <progs>`, then `tools/dispatch.py PROG NAME` writes the scratch (helpers + m2c caller skeleton with the helper
   calls in place; read its notes on shared tails), fix types and the cases, ccheck, install. The same block several
   times in one pending function (an unrolled loop, a helper inlined at each use): `tools/inlined.py <progs>
   --repeats` gives each block's copies and address ranges; write it once as a `static inline` helper.
3. **Actor state machines** (the bulk of the medium / large functions left): `switch (a[4])` with sub-switches
   on a[3] / a[5], whose cases call matched handlers. Write them whole from the plain decomp.py draft: each matched
   body as `static inline`, every case in full, the case table read from the rodata jump tables (dispatch.py drafts
   are poor for these). About 3 minutes each; `python3 -I tools/statemachine.py --list [PROGS]` lists the pending
   functions with jump tables (all calls to matched functions first) and `tools/statemachine.py PROG NAME` writes
   the scratch: a header with each jump table (switch operand a[4] / a[5] / ..., every case's target, its calls
   and the matched bodies inlined there), the helpers, and the closer of the dispatch.py and decomp.py drafts. In a09-a0f, the **list walkers** follow one template:
   `l = LIST; D_1F800182 = COUNT; while (D_1F800182 != 0) { e = *l; D_1F800182--; l++; if (e[0] & 1) switch (e[2])
   {...} }` over the lists 0x1F80013C / 148 / 14C / 154, and the outer `if (*(s16 *)&COUNT == 0) return; for (p =
   D_800F2738; p; p = *(u8 **)(p + 0x24)) { if (!(p[0] & 1) || p[0x2B]) continue; ... }`.
4. **Near misses** listed in STATUS (1-12 words off), with the tools below.
   Sources checked and exhausted: Tombi! 1's C (`tools/t1sweep.py`, 2026-11-23): compiled with this pipeline it
   comes within 4 words of no pending function (the code the two games share is matched already); read T1's C only
   for idioms (T1's AnimAdvance gave f_AdvanceActorTimedFrameSequence with T2's offsets). Credit T1-derived C in
   the file (`adapted from Tombi-Decomp's NAME (src/NAME.c, MIT)`).
5. **Medium and large functions** (0x200+ bytes): the small ones are mostly done; bytes are what is left.
6. After each batch: nearcopy over your programs (copies of your new C); list copies in other scopes for the
   coordinator.

## The loop for one function

- Draft: `python3 -I tools/decomp.py NAME` (m2c, jump tables included); `--actor` types arg0 as `Actor *`
  (include/actor.h, `--actor-args 0,1` for others; also statemachine.py / dispatch.py `--actor`): far fewer casts
  (24 -> 5 on a typical state machine), the same ccheck score on 8 of 10 tries; keep the plain draft too when retail
  keeps a derived base pointer (`s1 = a + 0x60`: the plain draft has it, the struct draft folds it). Scratches get
  `#include "actor.h"`, which install_c carries into the target file; already-matched C keeps its byte-pointer forms. m2c invents constant arguments for calls
  whose register is not set on that path (decomp.py flags them after the draft: `/* decomp.py: F at ADDR: a2 not
  written on every path ... */`), and leaves "uninitialised" locals that are really incoming parameters.
- Check: `python3 -I tools/ccheck.py FILE.c --prog P --func NAME [-v] [--sbs] [--no-protos]`. `--sbs` is the
  side-by-side diff (read it, do not guess from word counts). ccheck masks relocations: only the linked build proves
  two globals are not swapped. `--no-protos` compiles as install_c will (it drops scratch prototypes).
- Search: `tools/variants.py` (several `//--` variants, `--set`, `--alts K=FILE`), `tools/permlines.py` (lines marked
  `//P`; `--exhaustive` for up to 7 lines; check that a result does not use a variable before it is set),
  `tools/regswap.py` (register-choice rewrites: declaration order, `do { } while (0)` wraps, parameter copies,
  loads before stores, cast <-> `MEMBER_AT` member, volatile reads and stores (`vstore`), duplicated tails,
  ternaries, per-path locals, empty cases (`emptycase`), `x++` for `x = K + 1` in `case K` (`caseinc`), one store
  per arm (`perarm`); early constants only with `--hacks`), `tools/sbs.py --real` / `ccheck --sbs --real`
  (relocation-only differences hidden), `tools/prio.py --prog P` (pseudo priorities and registers from the cc1 dumps next to retail's register;
  `--sched` the scheduler priorities when ccheck says `order only`), `tools/hillclimb.py`, `tools/permute.py`
  (decomp-permuter),
  `tools/magicdiv.py` (divisor of a magic-number division). Hand work from a draft beats hillclimb (about 5 minutes
  per function against hours of search); give up on a function after about 10 minutes without progress.
- Install: `python3 -I tools/install_c.py FILE.c --prog P` (game C) or `tools/install_lib.py FILE.c --prog P`
  (library files). Both check the linked build, lock per program, merge alias lines, take K&R definitions and static
  helpers, and end with `NOT INSTALLED: ...` on failure: read the last line. Write scratch C without prototypes and
  cast arguments that need s16 conversions.

## Parallel rounds (coordinator and agents)

- Agents per round follow the user's latest word (round 29: one agent; round 30-31: three Opus; round 32: five
  Fable; round 33's five hit the 5-hour limit in 8 minutes: integrate what they committed; since 2026-12-22
  evening the user's choice is TWO agents per round; from round 38 THREE, from round 43 at most TWO (2026-12-23); round 41 hit the weekly Fable limit: the agents' model then has to change). Always time-boxed, short context, no long regswap / permute loops.

- One coordinator, five hand-matching agents on disjoint scopes (since round 8: main game code; a00-a01; a02-a03;
  a04-a08; a09-a0l + game/demo/opn/sop/crd + boot game code; the library only in tools passes or an occasional
  round), then one tools agent alone (it implements the tool ideas of the
  round; nobody else edits tools/ meanwhile).
- Agents: touch only the scope's files; never edit tools/, never run dupsweep, never `tools/build.py` without
  `--no-split`, never `rm -rf build asm`; `-j 1` (4 CPUs for 5 agents); commit every few functions with a pathspec
  (`git add F && git commit -m MSG -- F`, include the config/aliases_<prog>.ld the C needs, in the same commit);
  never push; scratch only in the session scratchpad. Final report in English: functions per program, copies in
  other scopes, near misses (words off, scratch path), recipes, tool ideas.
- Coordinator at the end of a round: `python3 -I tools/integrate.py --since <the previous integration commit>` does
  the mechanical part in one command (never commits or pushes): clean full build (`rm -rf build asm`, build, build
  again: which src/ files sync_src rewrote and whether only whitespace changed, then commit that normalisation),
  `tools/nearcopy.py --install` and `tools/dupsweep.py --install` over all programs, full build again,
  readme_progress, progress --phases, and every commit of REF..HEAD built in a temporary worktree
  (build/tmp_integrate_wt; the programs each commit touched) with the commits that do not link (`first` = the commit
  that broke a program). About 1 minute per full build; `--only-since REF` for the link check alone. Then:
  commit what it changed, STATUS section + this file + CLAUDE.md, pull, push to master and the session branch.
- Port-driven targets (since 2026-11-28 (6), docs/PORT.md §0.6): before a round the coordinator refreshes
  build/port_hot.csv (`bash tools/port_profile.sh DIR CARD.mcd` then `tools/port_hot.py DIR/*.csv`; keep the csvs in
  the scratchpad) and agents take their queue with `tools/workqueue.py <progs> --hot build/port_hot.csv`: the
  functions the port interprets most first, bottom-up for the rest; a hot function with pending callees: match the
  callees first (`pend` column). The main agent gets most of the gain (74 % of the pending interpreted work).

## Recipe catalogue (gcc 2.8.1 -O2; the dated details are in STATUS)

**Aliasing and load / store order** (gcc 2.8 MEM_IN_STRUCT_P; `MEMBER_AT(T, p, o)` of include/common.h is the
struct-member form of a cast access, regswap `member` toggles every one)
- A scalar global is assumed not to alias a struct-field or array access at a varying address. Retail reloads a
  global after a store: access it as an array element / struct field. Retail hoists a global load above a pointer
  store: make that store a struct field, e.g. `#define S16F(p, o) (((struct { u8 pad[o]; s16 v; } *)(p))->v)`.
- A store through a plain pointer cast (`*(u32 *)((u8 *)p + 4) = v;`) is not moved across a scalar global load.
- Loads first: read globals / scratchpad values / fields into locals at the top, in retail's load order, when retail
  loads them before a run of stores (`s32 v = D_1F80009C;`, `u16 x = b[0x2E]; D = 0; a[0x2E] = x + t;`).
- A store after the copy of a field stays below its load (anti-dependence); write the statement whose value retail
  loads first earlier in source; volatile scratchpad accesses keep source order.
- Retail re-reads a stored field: write the field expression again; `*(T * volatile *)(a + off)` or
  `*(volatile u8 *)(a + off)` for a reload; a union of arrays lets CSE keep a field across stores to other fields.
- lhu + sll/sra instead of lh: the u16 was read before an aliasing store and sign-extended after it.
- A struct-member access (any mode but QImode) never aliases a fixed scalar global; to keep a global's store in
  place after struct-member stores, access the global as a struct member too (`D_800BF870.pad1[0x143]`).

**Constants and CSE**
- `n = 3; a[9] = n;` stops reuse of an older register holding 3; `s32 k = 3;` across a call keeps it in a saved
  register; `one = 1; if (x == one)`; `u8 one = 1` keeps `return 1` its own `li`; constants in saved registers around
  a loop: locals assigned at the top of the loop body; s16 locals for truncated constants (`li -1024`).
- In `case K:` a store of K + 1 is `a[4]++` (reuses the next compare constant); `s32 c = a[5]; if (c == 0) ...
  a[5] = c + 1;` folds to `li 1`; `switch (x) { case 0: x++; }` folds, `if (x == 0)` does not.

**Registers**
- Priority = floor_log2(refs) * refs / live_length (tools/prio.py); `do { } while (0)` around a statement raises
  its refs' weight and stops sched moving increments into load-delay slots.
- Declaration order of temporaries decides mult result registers; a separate C variable per path where retail
  shares a register; reuse the C variable for a derived value when retail reuses the input register
  (`sx = -sx + 0x98;`); reusing a variable (`p = f(p, k);`) moves it to a lower s-register; copy a parameter into a
  local (`u8 *a = a0;`) for s-register swaps.
- An unexplained copy register is a narrower second variable (`s32 k = load; u8 j = k;`); a u8 parameter in its own
  register: declare s32 and `x &= 0xFF`; a u8 flag passed on: s32, test `!(f & 0xFF)`, pass `(u8)f`; `s32 s = a[4]`
  for a switch variable (u8 adds an andi); `abs()` (builtin) on s32 / s16 gives `bgez/negu`.
- Compare order sets registers (`x > sum` vs `sum < x`); `(r & 0xFF) == 0`, `(a ^ b) == 0`.
- Copy the parameter into a local (`void f(u8 *a0) { u8 *a = a0; ...}`) when an argument and a derived pointer
  have swapped saved registers; dead copies in regswap / permuter output hide this.

**Control flow and layout**
- Case order in source is block order; an empty `case 2: break;` gives the `beq 1; slti 2; beqz; bnez` tree; GNU
  case ranges reproduce range tests; `case 0: default:` for a table whose entry 0 is the default; list every in-range
  case to get the table; `default: return 0;` first (or no default) for `beqz; beq 1 (v0=0 in delay); j epilogue`;
  explicit if/goto where gcc will not build retail's tree.
- Cross-jumping merges identical tails: write each case / arm in full and let gcc merge; a global stored in every
  case gives per-case `lui; li` with one shared `sh`; write a store in both branches where retail keeps two blocks.
- Bool returns: `return 1` as the shared exit with early `return 0`s gives `li v0,1` in a delay slot; separate early
  returns and `||` give different return blocks; `if (i >= n) return X;` first; `if (p) { ...; return p; } return
  NULL;` keeps v0.
- Inlined helpers with early returns: `r = 0; goto done;` per exit; `goto fail;` into a later `if (e == NULL) {
  fail: return 0; }`.
- Loops: a goto loop (`loop: ...; if (++i < n) goto loop;`) has no hoisting or strength reduction; `while (c) {}` vs
  `do {} while (c)` decides the re-materialised `lui`; `D[i].lo` inside the loop; `e[i * 4 + k]` for one pointer;
  empty countdown loops are real code; separate loop variables for nested loops.
- `if (x == 0) f(0x62); else f(0x61);`: the arm order picks beqz / bnez; calling in each arm can hoist a `lui`.

**Inlined code**
- Many functions inline already-matched ones (tools/inlined.py): copy them as `static inline` helpers, several per
  function; big dispatchers are switches over such handlers (write each case out instead of a goto into a shared
  tail; a separate pointer local per case for repeated scratchpad loads). A helper returning through a local adds a
  `move`: write that body out. Scratchpad pointers and loads can be locals of a parameterless inline helper, with
  the same dead pointer locals declared in the callers.

- Dispatchers (dispatch.py): write every case in full with its helper call; where retail shares a tail between a
  case and a helper (a branch into the middle of the copy), the same code written out again is merged back by gcc
  (a00 f_HandleTownQuestRewardVisualActor matched at the first compile that way).
- Per-case pointer locals (or one per copy of an inline body) shorten live ranges and fix s-register swaps
  (regswap's fork finds them); an unexplained `move sN,sM` of the actor pointer is `u8 *b = a;` used only in the last
  call; one inline helper per constant address (a helper taking the address as a parameter loads it at the call
  site); pass the caller's pointer to a helper that would re-read a field; one parameterized inline for helpers that
  differ only in a table or argument cross-jumps like retail; a shared tail retail places after the last case is
  written in every case; nested `if (x != c) {...}` instead of an early return inside a helper stops gcc
  cross-jumping one arm between two copies.
- Collision-handler family (a04-a08 func_8010A9A8 / func_8010C8B4 adapt to all variants): a separate temporary per
  multiply, reuse dx for later locals (lim, abs value) so it gets s0, `fail:` / `ret1:` labels with gotos for the
  shared return blocks, the land tail as `static inline land(p, y)`, and the store before `return 2` with plain
  gotos (never a `ret` variable).
- `if (--S16F(a, 0x40) == 0)` (an s16 field) tests with `sll 16`; the u16 field gives `andi 0xFFFF`.

**Calls and prototypes**
- install_c drops scratch prototypes: cast arguments (`(s16)`), give callees their real return types (a void
  prototype for a value-returning callee changes scheduling; a pointer return type changes delay-slot filling).
- Leftover a1/a2 at a call: call with fewer arguments (`T f();`), or pass the extra value through a K&R prototype
  (ratan2 keeps SquareRoot0's result in a2); unused parameters passed on decide delay-slot fill; a K&R definition
  when existing callers pass fewer arguments; call through a cast function pointer when the file's prototype has
  another argument count.

**Globals, scratchpad, structs**
- Scratchpad as extern symbols (`D_1F80xxxx`), not `*(T *)0x1F80xxxx` (`lui at` vs a shared %hi), except where the
  constant address gives the right `lui` placement; base locals `s = D_1F800000;` with call arguments
  `D_1F8000D0 + 0x28` give retail's derived bases; `s32 *sp = &D_1F800084;` keeps the `lui` in a saved register.
- Base + offset of a global: a struct-typed extern (or a struct-typed alias in config/aliases_<prog>.ld) or a local
  pointer; one field through the symbol and the others through `v = &G;`; `&D[0x40]` instead of the next symbol
  re-emits the `lui`; a second buffer is its own extern, not `&buf[10]`.
- addu operand order: `a->arr[i]` / `((T *)p)->arr[i]` / `T *t = D; &t[i]` put the base first; pointer arithmetic,
  `<< 2` instead of `* 4`, or `(u16 *)(idx * 2 + (s32)tbl)` put it second.
- Struct copies from an extern reproduce local array initialisers (a local struct copy of a rodata table for a
  16-byte copy loop); lw/sw copies need an s32 member, byte structs copy with lwl/lwr.
- Locals sit at increasing stack offsets in declaration order; an unused `s32 pad[N]` fixes a frame size.
- Small forms: `if (x) call(); k = 0;` for a value set in a delay slot and again after a call; `move t0,v0` right
  after a test means the field was re-read; a scratchpad pointer set after an early return moves its `lui`; speed
  tables as u16 fields into u32 locals, `(u32)((s16)x * 19) >> 4`; a clamp with a copy `if (u >= 0x80) v = 0x80;
  else v = u;`.
- Primitives: addPrim / setaddr / setlen with `struct { unsigned addr:24; unsigned len:8; }`; `TERM_PRIM` through a
  local pointer.

**Round 8 forms**
- Two tests sharing one body where retail reloads the global in each: `if (A) {body; return;} else if (B) {body;
  return;}` with the body written twice, not `A || B`.
- Keeping the first copy of a cross-jumped call: on the first path `r = a[0x29] = call(...); test: if (r) goto found;
  goto end;`, the last path `r = a[0x29] = call(...); goto test;` (gcc otherwise keeps the later copy).
- A local whose address goes to a call stays live to the end of its block: declare a shared struct / array copy in
  the enclosing scope to reproduce retail's stack-slot reuse.
- Jump table with empty cases: distinct dead stores per case (`case 0: k = 0; break; case 1: k = 1; break;`).
- `sll/sra 16` of an argument register right before a `jal` is a cast at the call (`f((s16)z)`).
- A `u8` return type breaks implicit-int callers that test the result (ccheck OK, link DIFF): keep s32 and `return
  a[0x29];`. Check how other overlays call a callee: a wrong argument count changes scheduling.
- Depth-cued polygon lists: `__asm__ volatile("nop")` before `p->rgb2`, `*otz` stored in each arm of the max / min
  code, `mode = c >> 24; switch (mode & 3) { case 1: case 3: ...}`; the dpcs per vertex as a static inline helper.
- Global's full address hoisted to the outer loop's preheader: `g = D;` as the first statement of the outer body.
- Functions with no frame and `or t0,zero,a0` moves (gcc emits addu) are hand-written assembly: mark them, do not
  try to match them.

**Round 9 forms**
- Three scratchpad globals read in a row, retail loading all `lui`s first: pointer locals in a block `{ s16 *p0 =
  &D_1F800160; s16 *p1 = &D_1F800162; s16 *p2 = &D_1F800164; dx = *p0 - H(a,0x2E); ... }`.
- Strength-reduced pointer registers follow the order of the pointer increments at the end of the loop body and of
  their inits before the loop (not the declaration order): permlines on the init lines.
- A value stored with different constants per path: write the store with its constant in every branch.
- `__asm__ volatile("");` between statements: a scheduler barrier that emits nothing.
- Check callee argument counts against matched callers before blaming registers (m2c invents arguments; a `li a0`
  that moved into a delay slot means the call has none). An s16-returning pending callee: call it through
  `((s16 (*)(u8 *))f)(a)`.
- `u16 spd = (s8)tbl[i];` gives `lbu; sll 24; sra 24` (an s32 local gives `lb`); `s32 y0 = *(s16 *)(a + 0x156);` keeps
  `lh` (an s16 local gives `lhu`); 4-byte records walked with a counter: `e[i].f`, not `e++`; an angle stepping per
  iteration: `i * 0xC3` in the calls; `do { n++; } while (n->w != 0);` for the delay-slot increment loop.
- Nested-switch state machines: write them from the retail asm (statemachine.py drafts are broken for them):
  `tools/statemachine.py PROG NAME --cases` writes build/statemachine/<prog>/<name>.cases.txt, the retail asm cut
  per case block (cases entering it, address range, calls, the branches leaving it and where they land: `case 9`,
  `case 10 +0x1C` = a shared tail inside another case, `head`, `outside`).
- "One extra move" near misses (retail `move a0,v0` our compile folds): a copy of the value in its own local used
  by the later statements (`rr_c = rr;` right after `rr = r;`, then `if (rr_c < 0)`): regswap `keep` / `copy`
  (the rush family went 5 -> 3 words with it). A call result first stored in a local before a shift / abs:
  regswap `callcopy`.
- Loop hoisting: `tools/loophoist.py FILE.c FUNC --prog P` lists gcc's movables (cc1 -dL: insn, reg, life,
  savings, moved / not, the value) and, per loop, the constants / addresses loaded before vs inside it in ours and
  in retail. a04 func_8013C2EC: gcc 2.8.1 hoists the constants 0x55555555 / 0x5000000 / 0x2000000 (move-insn,
  savings 1, life 31-65), retail loads them inside the loop and hoists only the %hi of the three globals.

**Round 10 forms**
- NPC actor state machines (a04-a08 and likely elsewhere): case 0 init (func_800519E0 / func_80051B70 +
  func_80040CDC + a store list), case 1 dispatch on a[0x5E] / a[3] / a[5], case 2 empty, case 3 calls func_8007A624:
  write them straight from the retail asm (2-4 minutes each). Find them: `python3 -I tools/npcsm.py --list
  [PROGS]` (139 pending on 2026-11-24 over 22 programs, all with the `switch (a[4])` at the top; `--all` adds the
  other callers of func_8007A624: 306). `tools/npcsm.py PROG NAME|ALL` drafts them in the skeleton's spelling
  (m2c's draft restructured: case order 0 / 1 / 2 / 3, `break;` ends, `a[4]++`, never-assigned m2c temporaries
  replaced by the case value / the head's constant, `*(T *)0x1F80xxxx` -> the linker's `D_1F80XXXX`, a global
  read at several offsets through a `u8 *g = (u8 *)&D_X;` local) and runs permlines over the case-0 stores of a
  draft within 40 words. The drafts are a start, not matches: 1 of 139 matched (a0f func_801183C8, 6 -> 0 by
  the case-0 store permutation); 21 are within 40 words, most need hand work (retail evaluates a call's first
  argument `a + 0x2C` before the stores that precede it, an `if (init(...) != 0) break;` shape, inner switches).
- Inline flag helper: `static inline s32 f(...)` with early `return 1;` and a final `return 0;`, called as `r = f(A);
  r += f(B); if (r == 2)` (not `f(A) + f(B) == 2`, not separate r0 / r1).
- `bne v0,X; li v0,K1 (delay); li v0,K2; L: sb v0`: one store per arm, never a local assigned per arm.
- One jal reached from two arms that set different arguments: write the whole call in each arm.
- An inline helper taking a global's address hoists the address into a saved register: use a statement-expression
  macro `({ ... })`.
- `__asm__ volatile("");` right after a store retail keeps before a later independent load (wrap it in `do { } while
  (0)` if a later load then stays late).
- OT links: `*(u32 *)(ot + 0x10) = p` through a `u8 *ot` local (one per link), not `D_800ED8C8[4] = p` (an array store
  the next global load is hoisted above).
- A dead store retail keeps: `*(volatile u8 *)(a + 3) = 0;` after `a[3]++`.
- `*(s32 *)(a + (a[9] << 2) + 0xC0)` gives the base-first addu; a pointer result kept in v0 with nothing set on the NULL
  path: `if (p != NULL) { ...; return p; }` and no final return.
- One store shared by two of three values: `if (c1) k = 3; else if (c2) k = 2; else { a[x] = 1; goto done; } a[x] = k;
  done:`.
- A store in a `jal` delay slot is written before the call.

**Round 11 forms**
- Family template method: match one member, diff each sibling's opcode-normalised asm against it, map callees and
  symbols from the jal / %hi lists, substitute constants and store lists (minutes per sibling).
- A store in a jal delay slot that gcc will not move there: `MEMBER_AT(s16, a, off) = K;`.
- A pointer local reused in two places lands in a saved register: give each place its own local.
- A talk-state switch repeated with different script tables: a multi-line `#define` macro, not a static inline.
- Flag helpers: `if (A || B) return 1; return 0;` (branches); `return A || B;` gives scc.
- ccheck masks rodata: when a switch has empty cases, check the case-to-label mapping against the jtbl in
  asm/<prog>/data/*rodata*.s (a wrong one passes ccheck and fails the link).
- Compare orientation (`a > b` vs `b < a`) changes load order and registers: try both; split `x + (y + K)` into a
  local against reassociation; `(s16)(y + K) + z`.
- `n = K; a[8] = n; if (x < n)` stops gcc reusing the constant for a later store; `a[6]++` / `a[5]++` instead of `= 1`
  when retail reuses the compare constant; empty `case 2: break;` moves the decision tree's root.
- `switch ((s32)((u32)sw >> 8))` for srl + slti; a variable shift whose count is also returned: `u32 k = 1; if (x >=
  ((u32)tbl[i] >> k)) return k;`; sra instead of srl on a u8: shift by a local (`n = 2; (x >> n) & 1`).

**Round 12 forms**
- Memory CSE off: a chained assignment `H(a,0x32) = H(a,0x7C) = K;` makes later field reads real loads (retail re-reads
  a field right after storing a constant).
- Early load, late store of a counter: `f = a[4] + 1;` at the top of the block, `a[4] = f;` at its end (the `sb` lands
  in a jal delay slot); `a[4]++` does not.
- An argument saved to a frame slot (`sw a0,0x18(sp)` below the frame size): `void *arg0` + `u8 *a = arg0;`.
- `move v0,sN` with no sll/sra: the return type is s32 even when the value is stored to an s16 field.
- `s32 pad[1];` gives a leaf an 8-byte frame (`pad[2]` 16, a scalar none).
- A real `mult` by a constant: multiply by the field just stored with it (`H(a,0x2E) = 0x8E8; ... H(a,0x2E) * x`);
  a literal gives shift-add.
- Two adjacent s16 globals into fields: read both into locals first (a struct copy gives lwl/lwr); two globals
  loaded before stores into the actor: temporaries first (aliasing).
- Loop-carried `ang += K` set up after the hoisted constants: `ang + i * K`. A pointer set after the loop's entry
  test: `i = 0; if (i < n) { p = a + 0xE; do { ... } while (i < n); }`.
- Identical tails kept apart: `return 0;` in one case, `goto ret0;` in the others, `ret0: return 0;` inside the last
  case; both loops falling through to one final `return -1;` for retail's single `li v0,-1`.
- Primitive fills (POLY_G4) whose stores stay in source order: struct members, not casts; OT-link statements in
  `do { } while (0)`.
- Literal constants inside an index that gcc regroups: put them in locals (`s32 n1 = 1, n2 = 2;`).
- Which register CSE keeps after `if (r == 2)`: add a use of `r` that folds away (`t + r - 2`).
- `case 0: break;` below the lowest label moves gcc's switch pivot.
- A temporary written as one expression (`s = (rand() * rand() >> 16) + K`) gets a higher priority than two
  statements (s0 / s1 swap).
- Compare orientation swaps registers: `S(a,x) > S(c,y) + K` vs `S(c,y) + K < S(a,x)`; `if (D_X <= e)` loads the
  global first; a `li vN,K` in a delay slot may be the other compare's constant (`a[3] == 3`, not 2).
- A load retail puts before a store into a jal delay slot: write that copy statement first.
- Global arrays `D_X[7] = ...` rather than a pointer local (gcc hoists the pointer above the previous store); a
  struct member `D_800BF870.pad1[0x197]` vs a pointer cast choose the `lui` / `addiu` registers.
- An inlined helper taking a table: a `#define` macro keeps the address load in place (a static inline loads it
  early). A repeated null test after a guarded copy: a static inline returning the pointer.
- Case tails merged where retail merges: per-case locals (`r = 0x28; h = 0x50;`) so the tail instructions are equal;
  write each case's tail in full and let gcc cross-jump; a trailing store skipped by early branches goes into each
  arm.
- Loop-hoist threshold in loops with calls (contact dispatchers): gcc moves an invariant when threshold (~26) x
  savings x lifetime >= the loop's insn count; a jump-table address (156) is on the edge. A constant assigned through
  a variable set in two places (`k = 2;` / `k = 1;`) is not movable and keeps the jump table in the loop; a `u16 d`
  temporary per arm changes the insn count (loophoist.py).
- Contact-dispatch loops: `D_1F800182 = n; while (D_1F800182) { b = *l; D_1F800182--; l++; if (b[0] & 1) switch
  (b[2]) ... }`, the case map from statemachine.py plus the table offset; cases equal to matched functions as static
  inline helpers (take regswap's double `do { } while (0)` wraps).
- One parameter masked twice: `(m & 0xFF)` in the test and `(u8)m` as the argument; `if (r[3] == 0)` after
  `r[3] = a1` reproduces the `andi` of the argument register; `parts[a[9] - 1]` keeps `addiu -1` only through a
  struct with `u8 *parts[2]`.
- A random choice of an argument: two full calls in if / else (a ternary gives the delay-slot overwrite form).
- A scratch `extern u8 D_800BF870;` clashes with include/game.h's GameState: include game.h and use its member.
- Writing straight from the retail asm beat the drafts this round (12 of a00's 21 matches first or second try).

**Round 13 forms**
- Write new functions straight from the retail asm (round 13: 79 functions, most first or second compile); run
  regswap early in the background on anything under ~35 words off (it closed two from 33 and 7 words).
- Matched callees work unchanged as `static inline` helpers inside dispatchers (a00's 16-case town-creature
  dispatcher, 0xF28, second try). A helper whose result is tested: early `return 0`s, `break` where the return sits
  after the switch, an explicit `default: return 0;`; a result tested through `sll 16`: cast every call `(s16)`.
- Leftover argument registers: a1 / a2 set before a `jal` whose callee other callers call with fewer arguments are
  leftovers; call it with fewer arguments.
- `__builtin_abs(x)` is one insn (`bgez; move; negu` or `bgez; nop; negu`): loads and stores are scheduled across it;
  `if (x < 0) x = -x;` is a branch that splits the block; `abs()` gives `bgez; nop; negu`.
- Keep retail's `move` copy: a narrow copy (`u16 b = ang;`); gcc coalesces an s32 copy, not a zero-extend.
- `H *= -1` (or via an s32 temporary) loads with `lh`, `H = -H` with `lhu`; `(s16)(U(a,0x40) & 0xFF) < 0xA` gives
  `slti`, without the cast `sltiu`.
- A comparison re-tested in an else-if (no jump threading): swap the operands of the second test.
- Range compares: `!(x >= 0xC && x <= 0x1C)` gives `addiu; sltiu; xori`; range cases first (`case 0x5A ... 0x5C:`)
  for retail's beq / slt / slti tree; falling off the end with no return returns the compare result left in v0.
- A dead store retail keeps (`H50 = 0; ... H50 = -0xE;`): gcc drops the first only when adjacent; put an unrelated
  store between them.
- `u8 r` keeps a separate `move v0,zero` when gcc would merge `return 0` into `return r`.
- Hidden extra local: `if (t != -1) k = t; else ...` gives the `move sN,vN` in a delay slot.
- Shared "deny" tail: write it inside the first if (`deny: if (mode == 1) return 1; return 4;`) and `goto deny`;
  a test reached by `j` with the constant in the delay slot: set the constant per branch and test once.
- Table base before the index arithmetic: `e = (u8 *)TABLE; e += k * 3;` (`TABLE[k]` multiplies first).
- Load-delay nops in retail mean source order: field copies before the constant stores.
- A stack-slot local in a leaf (`sw t2,0(sp)` / `lw`, 8-byte frame) is a `volatile s32`.
- Scratchpad: `u8 *t = (u8 *)0x1F800000;` + offsets gives `lui` with no `ori`; a literal `*(u32 *)0x1F800004 = x`
  the `lui at` macro store; an extern struct `lui` + `addiu`. GTE scratch globals as pointer locals
  (`s32 *otz = &D_1F800080;`); regswap `ptrlocal` `{ s32 *p = &D_1F800088; a = *p; }` for a `lui t0`.
- Narrow types fix registers: u8 colour parameters, a u16 quotient, `u8 k` keys, an `s16` local holding constants
  compared with a call result, `s16 mode` parameter (moves its copy after the zero inits).
- Wraps and scopes steer priorities: `do { } while (0)` around statements using a GTE scratch pointer raises it;
  block-scoped temporaries per arm lower one; one temporary per branch for callee-saved choices; two scratchpad
  globals with both `lui`s first: block-scoped s32 locals.
- gcc 2.8 aliasing: a first store written as a struct member keeps struct-member loads before it (a scalar `*p` /
  `p[0]` store lets them pass); `*t` loads never pass a store.
- Index loop `i = cell; do { k = list[i]; ... } while (list[++i] != 0xFFFF);` gives retail's preheader order (a
  pointer walk puts the giv init before the hoisted invariants); index through the array at the field offset
  (`((u8 **)(p + 0xC0))[i]`); morph loops: a goto loop over a pointer biased to the record's end (`d[-8]`).
- One field set to different values per arm: the store in each arm (gcc merges into one `sh`, value in v0);
  `f(a, 0)` / `f(a, 1)` in both arms for `move a0,s0` in the delay slot; an `or` reusing a call's constant argument
  register: put it after the call; `H(a,0x42)++; f(.., H(a,0x42));` rather than `++H` in the arguments.
- Min / max of three: `e = b;` in each arm and `b = e;` after; write each arm of an offset chain in full.
- A shift operand as a temporary first (`w = pl[3] << 12; y = (a*x + c*z + w) / -pl[1];`) for local-alloc ties.
- Bytes past the end of GameState: `u8 *g = (u8 *)&D_800BF870; g[0x5E5]`.
- Families seen this round: the ColTri collision floor searches (a02 func_801258A4 / func_80125F7C -> a0k, a07; a
  table choice on D_800BF816), the 6-copy func_8010AFB4 / func_801253A8 family, GT3 / GT4 UV-scroll and depth-cued
  list builders; Tomba state handlers (callers of func_80056B48 / func_80055D5C / func_8005444C / func_800551C4) are
  quick from the asm.

**Round 14 forms**
- Big two-table state machines are quick from `statemachine.py PROG NAME --cases` (a0a's 0xD04 evil-pig state machine
  in ~10 compiles), then `nearcopy.py <progs> --install` for its exact copies (5 more, 20 KB).
- Skeleton families copy-edit in 1-2 minutes per member: the evil-pig attack / intro functions of a0a..a0f, the
  streamed-audio range tables (a02 f_UpdateTabbyHouseResidentActor; a jump table whose cases only load a table, n and
  base then jump to a common tail: generated from the asm by a script, 7 copies in a00..a08), the a08 Tomba water code
  (shared `snap_inl` / `swim_inl` / `push_inl` / `near_inl` helpers), the a00 barrel / drying-rack chain. nearcopy
  `--near` "extra block": try deleting that if-block from the source C.
- Cross-jumping runs before sched2: to keep two copies of an identical arm, write one arm's statements in another
  order; for one shared store at the join, end every arm with the same field store; `lui; addiu` of a table in each
  arm means the table use was written in both arms.
- `a[5]++` / `a[6]++` in a case whose value is known reuses the switch tree's compare register (regswap `caseinc`).
- Switch on {0,1} with retail's `beq 1; slti 2; beqz; bnez`: add an empty `case 2: break;`.
- `x < 7 || x >= 0x13` on one byte folds into a range test; nested ifs keep two `sltiu`.
- Unused local arrays size the frame: `s32 pad[4];` -> 0x30, `s32 pad[8];` for a leaf with `addiu sp,-32`, `s16 v[6]`.
- One pointer local per use site of a global (`g`, `g2`, `g3`; not one local assigned twice): retail's repeated
  `lui` / `addiu`, lower priority.
- MEMBER_AT stores let global / scratchpad loads move above them; `MEMBER_AT(u8 *, t, 0xD0)` reloads a pointer field
  after every store through the other pointer; `D[k].field` on an own struct over an alias symbol keeps `lw 4(v1)`
  (a cast folds the +4 into %lo).
- Typed parts struct parameter (`typedef struct { u8 pad[0xC0]; u8 *parts[1]; } AreaPartsOwner;`): `a->parts[i]`
  gives `addu rX, a, idx` (casts give `idx, a`); keep index arithmetic out of the offset (`parts[i + 1]`,
  `j = a[8] - 1; parts[j]`, `k = (i - 1) * 4; k--;`); `q = a; q += i * 4;` for base-first addu.
- Flags tested through a `move v0,sN` copy are s16.
- A constant kept in a register for `mult`: `s = K; s = (x * s) >> 8;`, or a variable later reused for another value.
- Callee-saved order through global-alloc priority: `x = A; x += B;` adds refs.
- `__builtin_abs` + narrow copy for a `move a1,v0`: `s32 m = __builtin_abs(t) + 0x20; s16 k = m;`.
- Boolean argument from a masked bit: `k = x & 0x100; f(a, k != 0);` (`andi; sltu`); direct gives `srl; andi 1`.
- After `bne` proves a register equals a constant, CSE stores that register: write the constant.
- Store-flag conversion (`if (x & bit) return 0; return 1;` -> `sltiu`): `__asm__ volatile("")` before `return 1`
  keeps the branch; a bit test needs `bit = 1 << i` in a variable.
- Shared return blocks: `goto ret1` / `goto ret0` / `goto ret2` to final labels; a tri-state result: `r = 0` in the
  else arm, not as an initial value; a 1/0 flag set in a delay slot and tested after an init block is an inlined
  helper's return.
- A void function whose caller returns its value: keep it void and cast at the caller (s32 changes delay-slot
  filling).
- CD callback flags are volatile (D_800BE0E0 / E6 / E8 / EA), except where a store must follow a volatile load
  (Round 15 forms).
- A loop over a struct table `D[i].x` gives one induction variable (`p++` gives two); keep `(a - b) + (c + K)` with
  casts `(s16)(a - b) + (u16)(c + K)`; `lui; subu`: `k = 0x1400; H50 = k; W30 -= k << 8;`.
- If / else `j` layout: `if (!A && !B && !C) x = 6; else x = 5;`.
- A table byte loaded `lbu; sll; sra`: u8 table, `s16 x = (s8)p[1]`.
- Two retail copies of a block are two source copies (do not share a case).
- A dead store retail keeps on a stack slot: permlines over the statements.

**Round 15 forms**
- Tomba state handlers (MAIN 0x80062000-0x80068000; overlay callers of func_80056B48 / func_80055D5C / func_8005444C /
  func_800551C4) take about 2 minutes each from the asm.
- A pending function can be an exact case body of a matched dispatcher (a04 func_80111260 = case 1 of func_801103F0),
  or a matched function with another divisor (`magicdiv.py`: a0e func_801117CC = a04 func_8013C2EC with /500).
- Loads through another pointer (a table entry, an escaped stack array, a scratchpad global) cannot move above a store
  through the actor pointer: when retail loads early, put the load right after the store it follows, or compute into
  locals before the stores. MEMBER_AT on the one access (regswap `member`) lets global loads pass actor stores; a
  MEMBER_AT store of a function pointer likewise.
- A volatile store cannot pass a volatile load: in MAIN func_8001D7C4 D_800BE0E0 is not volatile (its store follows
  the volatile D_1F8001F4 load) while D_800BE0E6 / E8 / EA are. A volatile second read keeps a reload CSE would merge.
- One value per arm (`if (x == 0) v = A; else if (x == 1) v = B; else v = x;`): an initial `v = A;` is hoisted to the
  function top. Same constant into two fields: the stores in each arm (gcc cross-jumps the shared `sh`).
- Narrow copies keep `move`s: `u16 kk = k;` before two masks of an s32; `s16 b = ...; s16 n = b; if (..) n = b + 1;`.
- `k2 = *(s16 *)(t + 0x58) = h;` folds a field write into an assignment (regswap `chain`); chained stores store the
  rightmost first; `H(b,0xBA) = U(b,0xB8); H(b,0xBC) = U(b,0xB8);` gives `move v1,v0`.
- Testing a field just masked: `U78 &= 0xFFFB; if (H(a,0x78) & 0x8000)` (signed re-read tests the stored value).
- `return;` in a non-void function: a branch straight to the epilogue with garbage in v0; an uninitialised local on a
  default path reads the leftover argument register.
- `or` operand order: a named s16 local declared first (`m = H & ~0xFF; n = m | lo;`); clamp with a move:
  `s16 lo = H & 0xFF; if (lo >= 0x80) lo = 0x80;`; colour words with the constant first.
- Angle wrap with three registers: `s16 dd = t - FU16(q,0x14); if (dd < -0x800) dd += 0x1000; else if (dd > 0x800)
  dd -= 0x1000;` with `dd = (t = f()) - x;`.
- Undo constant folding: `d - K` in a block-scoped temporary, the constant in a local (`o = 0x6E`), `x - (h + 0xC8)`
  for `addu; addiu -200; subu`.
- A derived base (`addiu s0,s2,-0x146`): `rec = (u16 *)((u8 *)&D_800BF870 + 0x146)` for the writes, `gs` assigned
  after it for the reads; GameState byte flags per arm `{ u8 *g = (u8 *)&D_800BF870; g[0x162] |= 1 << n; }`.
- GTE inline stores: one asm string `"addu $12,%0,$0; swc2 $12,8($12); ..."` with clobbers $12-$15 and memory
  (maspsx rejects `move` in a multi-insn string); four nops around rtpt as a custom asm with `.word 0x4A280030`.
- Packet walk around a call: `p += 6; q = p; ...; q += 3; p = q;` (stops a giv); packet constants stay in the loop
  when the OT-link stores are in `do { } while (0)`.
- Scratchpad matrix pointers in loops: assign them inside the loop body (loop.c hoists them as retail did);
  D_1F800020 is its own symbol, not `D_1F800000 + 0x20`. The same scratchpad word read as u8 and written as u16: one
  u16 symbol plus `*(u8 *)&SYM`.
- Grid row loops: a static inline row helper `p = *(s16 **)(a + 0xC); p += 2; p += xs * H + y; for (; xs <= xe;
  xs++) { ...; p += H; }` with no block-scoped local in the loop.
- `bnez` delay slot filled from the target where retail has the fall-through: `__asm__ volatile("");` before the
  target statement; store flag kept as `beq`: `if (x == 3) return 1; __asm__ volatile(""); return 0;`.
- Open pattern (5 spawners, ~5 KB: a05 f_SpawnKujaraSummitSceneActorsFromPlacementTable, a04 f_SpawnKujaraRanch...,
  a07 f_SpawnCircus..., a01 f_SpawnPipeArea...): retail keeps one `lui %hi(D_800BF870)` in a saved register for both
  `h = &D_800BF870` and an in-loop direct `lbu %lo(D_800BF870)(sN)`; ours re-does the lui in the loop.
- Splat can leave a jump table as raw `.word` data (a02 D_801092FC): declare it `jtbl_XXXXXXXX = 0x...; //
  type:jtbl` in config/symbol_addrs_<prog>.txt and re-split; a pending "function" with no prologue that uses saved
  registers is a split-off tail (a02 func_8010CF30 of func_8010C8E4: merge in the config).

**Round 16 forms** (agents on Fable; ~100 KB, the best round)
- Shared-lui spawners (the open pattern of round 15, solved): either assign both base pointers as the first
  statements inside the loop body (`do { h = (u8 *)&D_800BF870; g = D_800BF808; ...`: both are needed, h alone is
  one insn short of loop.c's threshold), or use no h / g variable at all and reach the globals through
  `static inline u8 *GS(void) { return (u8 *)&D_800BF870; }` / `GB()` accessors: each use is a fresh block-local
  pseudo loop.c may move, combine_movables merges them, CSE shares the lui with the direct `D_800BF870.unk0` read.
  A generator from the a04 agent's template is in the session scratchpad r16b/a04/gen.py. Left: a00
  f_SpawnFishermensTownActorsFromPlacementTable, a01 f_SpawnPipeAreaSceneActorsFromPlacementTable, a0k
  f_SpawnTinyMouseVillageActorsFromPlacementTable.
- gcc 2.8.1's scheduler (cc1 `-dS -dR`, x.i.sched2): in a call-free block every insn has priority 1, the ready list
  is taken last-luid-first, a store jumps ahead of a non-memory insn, a load waits one cycle after a store. Floating
  stores (zero, a saved register, a long-lived constant) sink below the `li v0; sh v0` chain in source order; a
  floating `li` lands where its luid falls, so retail's position gives the source position of that constant's
  first use. Local-alloc ties go to the first-born; move floating stores to flip them.
- The 0x500 skeleton fix: the second store of a constant after another constant store (not chained). Two `li` of
  one constant plus a real `mult`: `s32 h = 0x8E8; h = (a[0x11] * h) / 144;`.
- `do { } while (0)` doubles the ref counts inside it (refs weighted by loop depth): wrap only the computation that
  must rank higher; loop notes are scheduling barriers (the first insn after a LOOP_BEG note stays first; a
  division by 16 right after `do {` gets the duplicated `bgez; sra` shape). regswap's wraps work through this.
- Local-alloc gives v0 to the highest refs x log2(refs) / lifetime in the order sched1 left (ties: first born): load
  order through an inline helper with s32 parameters.
- Cross-jumping keeps the last copy: when retail keeps the first and later cases jump back into it, write the code
  once with labels and `goto` from the later cases; an inner switch's last `if (c) break; goto next;` gets inverted:
  write that `break` as a goto.
- Opaque copies (hacks, rank last): `__asm__("" : "=r"(p2) : "0"(a));` for stores through the call's a0 across a
  loop end, `__asm__("" : "=r"(n) : "0"(1));` for a constant barrier; `__asm__ volatile("");` first in an else arm
  keeps an if / else constant from being hoisted (`beqz; j; li v0,A; L: li v0,B`).
- `lh; sra K` of an s16 field: gcc 2.8.1 narrows `H >> K` to `lhu; sll 16; sra 16+K`; retail's `lh; sra 6` is
  `(H * 0x40) >> 12`. `v = (F * 4) >> 3` keeps a reload where `F >> 1` forwards the stored register.
- Byte constant through an s32 local (`n = 4; a[0xD] = n; tbl = base + n;`) for post-reload CSE in SImode.
- A store or call in every arm instead of a join variable (raises the base's refs; gcc cross-jumps them back).
- Camera-zone functions (callers of func_8006E3F4 / func_8006CEC4 with D_1F8000D0, 11 matched): a block-scoped
  `s16 *c = D_1F8000D0;` per arm, `pos` as `struct { s16 xl, x, yl, y, zl, z; }` in x, y, z order, each Pos
  block-scoped per sp slot. Left: a00 f_UpdateA00InteriorCamera, f_UpdateFishermensTownCamera, a01 func_8010AE30,
  func_8010AF6C, a02 func_80115F58, a09 func_80109D04, a0c func_8010D2D8, a0f func_8010BE48.
- Typed post-increment keeps a copy: `p = (u8 *)(*(DrMode12 **)&D_800BF544)++;`.
- GTE depth cue: a macro `{ u32 *q = &p->rgb0; lddp(..); ldrgb(p->rgb0); dpcs(); strgb(q); }` (an inline function
  makes loop.c hoist the pointers); a01's GT3 / GT4 list builders are C (func_80132690 was an ASM-by-design
  candidate).
- `if (!(flag & 0x80000000))` instead of `flag >= 0` lengthens the constant's life (hoisted, re-loaded at uses).
- Shared tails read from a label-stripped listing are often wrong: write the obvious form, then follow ccheck's
  one-word `beq +0xNN` diff to the real target.
- Byte-aligned struct copy from an extern (`typedef struct { u8 v[0x30]; } T; T tbl = D_X;`): the lwl / lwr loop.
- Target prototypes still apply at install: copy the callee's real narrow-parameter prototypes into the scratch.

**Round 21 forms** (2026-12-02, agents on Fable with the Ghidra research names / comments; 69 functions, ~31 KB)
- Read each target's research comment (docs/ghidra_comments.tsv) first: it names the purpose and fields; a00 / a01 went fastest (40 functions).
- Tile-map drawer family (a04 / a05 / a06 / a07 all matched): early-out test first, x0 / y0 assigned after it; `y0 += 16;` after `sy = -sy + 0x70;` keeps the offsets unfolded.
- `do { } while (0)` around groups of scratchpad / global stores keeps retail's source order (loop notes are scheduling barriers); nest one more wrap to double a pseudo's refs.
- Global-alloc ties: shorten or lengthen a value's life by moving its last use (prio.py shows refs / live). One case body per case value adds refs to a hoisted constant.
- Jump threading kept: `c = f(); p = c; if (p) {...} if (c == 0) break;`. Two arms each `if (cond) break;` give `slti; j; slt; bnez`.
- `a[0] = a[5]++;` in door state machines; `if (a || b || c) return 1;` shape; `return 0` sites as `break` to a final return avoid `xori`.
- A call written in both arms puts `li a0` / `move a0,sN` in the delay slot and resets CSE at the join.
- u16 locals are HImode pseudos: where a u16 bound is assigned (before / after a store) decides whether an `andi 0xffff` survives.
- CSE reassociation `k = x + 5; hi = k + 16`: compute in place (`k += 5`).
- `move aN,a0` at entry: a block-local pseudo holds a0 while v0 / v1 are busy; load into a local before the scratchpad store.
- A dead sign-extended load kept: `g = *(s16 *)...; stores; __asm__ volatile("" :: "r"(g));`.
- sibling.py's immediate edits can change a loop step: start from the closest matched sibling by hand. nearcopy / sibling --install fail on prototype clashes: drop the scratch's extern.
- Config: a02 func_8010C8E4 + func_8010CF30 must be merged into one 0x6C8 function (a stray `jal` into its own tail) before it can match.
- Tool ideas: workqueue --hot falls back when the csv is missing; install_c maps old func_ names to research names; regswap kinds casesplit / ifelse / newvar / earlyarg / wrapgroup / botharms; prio.py tie distance; a scratch index over r*/.

**Round 20 forms** (2026-11-30, two agents cut short by the usage limit)
- The palette-fade pair (a05 func_80134F1C, a04 func_80117C58: retail's `mflo t5`) ends in `return DrawSync(0);`: a tail call's result is the function's return.
- a07 func_8012F938 matched: use it as the template for a06 f_UpdatePotatoBugQuestNpcActor and a05 func_80136F28 (`sibling.py --from a07:func_8012F938 a05 a06`).
- When agents stop on a usage limit, their commits still link (each was install_c-checked): integrate them as a round.

**Round 19 forms** (2026-11-28, port-hot targets again; 20 functions, ~13 KB)
- Pitfall (cost a failed integration): a ONE-LINE `static inline T f(...) { return ...; }` right above a C definition makes tools/sync_src.py swallow that definition (its item regex runs from the inline's `{` to the next column-0 `}`), so the clean build re-adds the INCLUDE_ASM and the link fails with `symbol ... is already defined`. Write static inlines with the braces on their own lines. `build.py --no-split` (the agents' check) does not run sync_src, so only the clean full build shows it.
- a01 GTE builders with hard-coded $t4 are C: the file's T2_ldv3t / T2_ldv3p / T2_stflg macros clobber $12; scratchpad pointers in $a3/$s7 are ordinary choices. Do not mark them asm by design (func_8013000C, func_8012F8D8 matched).
- Depth-cue blocks: take the strgb target pointer first (`q = &p->rgb0;`), then the LCG step, lddp, ldrgb, dpcs, T2_strgb(q).
- `lh; sll 11; sra 12` kept unfolded: `dx <<= 11; __asm__("" : "+r"(dx)); dx >>= 12;` (a0b). Base + K folded into each offset: one `__asm__("" : "+r"(y));` before the uses.
- `(u16)(expr) > bound` with the two values in each other's registers: a u16 temporary assigned first, the same one reused for the next compare (a02 func_80111184).
- Pointer array at a large offset: `((struct { u8 pad[0xC0]; u8 *parts[4]; } *)a)->parts[i - 1]`.
- `sllv` by a register holding 1 = `n * 3` with the 1 CSE'd from `a[6]++` or a return 1. Cross-jump into another case's tail with a nop delay slot: that path stores the same value (`else ... = 0;`).
- The base offset of a giv-combined loop pointer is the offset of the last store in the source; `for (i = 6; i > 0; i--, e--)` for counter-before-pointer decrements.
- A second local initialised to the same symbol (`fl = &D_1F800080`) gives retail's `move` copy; `&T[i]` instead of a pointer giv lowers loop.c's hoisting of constants in loops with calls.
- Terrain probe functions: `return` per branch, negated test so the full block comes first.
- Open: f_DrawPackedUiSpriteFrame 23 words (r19/main/ui_b.c, register allocation only: still ~40 % of the port's pending interpreted work), tile-map drawers (~10-17), palette-fade pair a05 func_80134F1C / a04 func_80117C58 (2, `mflo t5`), a02 func_80110E20 (2), demo func_8010696C (1) / func_80106824 (2), a0b func_801110BC (15), a03 f_DrawTrolleyMeshQuads is marked hand-written in the asm.

**Round 18 forms** (2026-11-28, targets ordered by the port's interpreter profile, `workqueue.py --hot`; 56 functions, ~22 KB)
- Stack scratch that retail reloads after stores through a pointer argument: declare it as a union of arrays (`union { s32 w[]; s16 h[]; u8 b[]; } L;`), not a cast `s32 L[]` (a03 trolley quad).
- In-place running sums (`a += b; a >>= 1;`) keep retail's same-register `addu`; `x = (a + b) >> 1` does not. A GTE argument through a local (`e = 0xDAC - z; gte_lddp(e);`) gives retail's register.
- `do { } while (0)` around ordering-table link code reproduces unfilled delay slots; `__asm__ volatile("nop");` before the first statement after a bounds check gives a label starting with a nop (a0f).
- Addressable locals get frame slots in the order their address is taken (inlined helpers' locals after the call's argument addresses); a volatile local always takes the lowest slot. Take `&z` after an inlined helper to get the last slot.
- GT3 / GT4 builders on `mode & 3`: a `switch`, `*otz = b >> 2;` in every arm, one `s32 sa[6]` for both arms (sb = sa + 3).
- Scratchpad pointers at function scope (`s32 *q = &D_1F800088;`) are rematerialised at the use like retail; inside the block they fold to `%lo`. Scratchpad SPRT at 0x1F800004: `(T *)0x1F800000` with a 4-byte pad.
- `addu` operand order: `tbl = D_X;` before the loop then `tbl + idx`; `(u8 *)(i * 4 + (s32)b)`; `((Actor *)a)->parts[i]`.
- Queue push `sw a,-4(p)`: `*--*(u8 ***)D_X = a;`. Masked value reused after a call: an `s16` local. Bool helpers as branches: `if (bad) return 0; ... return 1;`.
- Loop with entry tests on a[8] then a[9]: `if (a[8] != 0) for (i = 0; i < a[9] && i < a[8]; i++)`.
- `0x20 - n - g` (operand order = subu order); `-(f() * 120)` for retail's `v - 16v`; a ternary call argument kept as two branches: the call in each branch.
- Inlined SetTexWindow: a macro on the stack RECT, not an inline taking a pointer.
- Callers read the result of a void-looking function: declare it `s32` with no return.
- Open families (near misses, scratch r18/): the tile-map drawers a07 func_8012F938 / a06 f_UpdatePotatoBugQuestNpcActor / a05 func_80136F28 (~10 words, one floating `sh y` store); f_DrawPackedUiSpriteFrame (30, registers); f_DrawProjectedSpriteDefinitionStream (45); a02 func_80125C5C (8, pseudo tie); a0f func_80115364 (order only); a08 func_80134904 / func_80139040 (1 word, `move a0,s0` in a call's delay slot).
- Possibly hand-written GTE (hard-coded $t3/$t4/$s7 through mtc2/cfc2): a01 func_8013000C, func_8012F8D8, func_80132358, func_801311FC; a08 func_80116904. Check before marking `// ASM by design`.
- Tool ideas: regswap must check liveness on "reuse X for Y" and refuse multi-statement lines; a floating-store mover; ccheck notes for param-reload delay slots and nop vs filled slots; a giv-reduction report in loophoist; workqueue --hot program share.

**Round 17 forms**
- GT3 / GT4 list builders with flg / otz at D_1F800080 / 84 (a04..a08 and a01 families, with their dispatchers
  `gte_SetRotMatrix(&D_1F8000F8)` + one loop per arm): `u32 m = 0xFFF0F0F0;` as a local; `c >>= 24; mode = c & 3;`;
  `*otz = b >> 2;` inside every min / max arm (more refs, cross-jumping merges them); `do { e = *otz >> 10; *otz =
  ...; } while (0);`; UV scroll `if (c & 8) { u32 u = D_8014A450 >> 4; *(u8 *)&p->uvN += u; }`; skip tests with
  `goto next`; own locals per arm in the dispatcher, `w >>= 16;` between the two calls, `m = tbl + *i` with `u32 *tbl`.
- Dispatchers and handler tails (the 60-case Tomba dispatchers): write the shared tails in full in every case
  (cross-jumping after sched1 merges them as retail did); a goto only where retail jumps into the middle of another
  case or onto the call itself.
- CSE forgets an actor field once another byte field is stored (`a[7] = 2; a[6]++;` reloads a[6]); compute a value
  into a local before an intervening store to force a reload. `if (x == K) m = 0; else m = f();` stops CSE carrying K
  into a saved register (`m = 0; if (x != K) m = f();` does).
- A register named by an argument: a value kept in a2 / a3 up to a call is that call's extra argument (pass it; a
  global passed as an extra argument to a K&R callee and read through `D_800BF870.pad1[..]` reuses a3).
- `__builtin_abs(H)` on an `lh` value in the same register gives the always-negating `bgez v0; negu v0`.
- Camera-zone tables: a pointer local declared before the D_800BF808 pointer (lui order = declaration order);
  `V3 *t = &T[g[0xF]]` uses one index, direct `T[..].x/.y/.z` reloads it for z; the `== 2` arm and the else arm each
  get their full func_8006E3F4 / func_8006CEC4 code but share one function-scope `pos`.
- An index scaled after its subtraction (`addiu -5; sll`): pass it through `static inline s32 Idx5(u8 *g) { return
  g[0xF] - 5; }` (RTL inlining hides the PLUS from the tree folder); `static inline s32 Sub250(s32 m) { return m -
  0xFA; }` likewise stops `S30 - (m - 0xFA)` becoming `(S30 + 0xFA) - m`.
- A full scratchpad address kept in a saved register and shared with an inlined helper: assign the pointer as its own
  statement after the call.
- Keeping the parameter out of a0: a block-scoped local loaded early and stored last lands in a0.
- Two-byte table entries: `struct { u8 m, k; } T[]; T[a[3]].k`.
- `case 3: default:` moves gcc's case-tree pivot; an empty `case 2: break;` after `case 0:` falling into `case 1:`
  gives the `beq 1; slti 2; beqz; bnez` tree.
- Spawners without mode (a0k): the GS() / GB() accessors also stop the 0xFF constant being hoisted. All spawners are
  matched now.
- Do-while with a return inside: `continue; ret1: return 1;` at the end of the body puts the return block before the
  loop test.

**Switch and jump-table shapes (more)**
- Duplicate the cases with identical code to get a jump table whose entries share a target (gcc builds the table,
  then cross-jumps the blocks); `case 1: d = X; break; case 2: d = X; break; default: d = X;` gives separate tree
  nodes where `case 1: case 2: default:` merges them into a range; `case 0 ... 1: break; case 2 ... 3:` for the
  `bltz; slti 2; slti 4` tree; an empty `case 0: break;` keeps a `slti 2` tree; a `switch` instead of `x == K1 ||
  x == K2` in an inner loop hoists the compare constants; `break` to the final `return 0` vs an explicit `return 0`
  per case decides where v0 is set; `& 0x80` after the if/else (not in each arm) lets gcc cross-jump call tails;
  retail hoisting `move a0` above an if/else with `li a1` in each arm: the whole call in both arms.

**More forms**
- Division by a field just stored: `a->40 = K; a->4A = (...) / a->40; a->4C = (...) / a->40;` gives `li K; div`
  and the `lh` reloads (MEMBER_AT stores when the expressions read scalar globals).
- A constant from the switch dispatch reused in a shared tail: write the tail in each branch (cross-jumping merges the
  copies); a constant rematerialised after an if: `if (c) x = A; else x = B;` with the store in both arms.
- Each copy of a repeated inner loop in its own block with its own locals; gcc will not merge an arm with another
  case's identical code, so retail's branch into another case's arm is a `goto` to a label inside it; `goto ret0;`
  into `case K: ret0: return 0;` places a shared return-0 block in the middle of the switch; a `common:` label inside
  the switch with its own pointer local for a tail shared by two cases.
- Two identical tests retail keeps apart: read one through `*(volatile u8 *)&D`; nested ifs keep two compares where
  `&&` folds them; an inner switch on `x & 0xF00` gives a balanced tree, retail's linear chain is an if / else if
  chain on `k = x & 0xF00`.
- Shifting when a product is computed (`t = (rsin * k) >> 12`) places the temporary like retail; drop m2c's extra
  call arguments until stray `li`s disappear; a block-scoped table pointer `{ T *tb = D; f(a, &tb[5]); }` keeps a
  separate `addiu +off`; camera-script tables are 12-byte entries (`&T[H(a, 0x6A)++]`).
- `h = *(volatile u16 *)(a + 0x68);` keeps a single lhu with `(s16)h` as sll/sra; `*(volatile s16 *)&G = 1;`
  keeps a store out of a jump delay slot; `u8 c = a[5]--; if (c == 0)` for `addiu v1,v0,255; andi`; a loop counter
  `n = 0x800000; ... if (--n == 0)` (splat names the constant D_7FFFFF); `(s16)(x + K)` stops reassociation; `u32 k`
  for a u8 that is both compared and passed on; a field read twice gives the CSE `move a2,v1` a local does not; a
  store through a pointer local (`p = a->10; p[0] = 1;`) changes the constant's register; `v = 0x34800; d = ...;
  v = v / d;` loads the dividend first; `s16 k = (u32)(f() - 7) < 3` drops a copy; a code label used as a callback
  value needs an alias line (`.L80117FA4 = 0x80117FA4;` in config/aliases_<prog>.ld).
- Load order of `lh 4A; lw 30; lhu 4A; lhu 50`: `*(s32 *)(a + 0x30) += H(a,0x4A) << 8; n = H(a,0x4A) +
  H(a,0x50); H(a,0x4A) = n;`; `h - i * 20` (a giv) instead of a user variable `k += 20` fixes spilled stack-slot
  order; `s32 *z = (s32 *)D_1F800090;` declared at the start of a section gives the early `lui`; accesses sharing
  `lui 0x1F80` come from `u8 *s = (u8 *)0x1F800000;`.
- Library: a pointer to a field with the others at negative offsets (`volatile s32 *t = &G.f; t[-k]`) for a
  hoisted field address; `p -= n` to re-derive the base; a block-scoped `{ volatile T *p = &G; ... }` keeps the base
  in a register across the field stores; 4.4 libcd ReadAttr layout in STATUS 2026-11-23.

**GTE**
- `gte_ldfcdir(0,0,0)` for the "handwritten" functions starting `addu t0,zero,zero; ... ctc2 t0..t2,$21..$23`;
  offset macros `gte_ldv3c` / `gte_stsxy3_g3`; DQA/DQB loads with custom asm (`ctc2 %0,$27`); draw loops with
  private macros (command word without nops, packed vertex loads, one `swc2` per SZ) and scratchpad pointers as
  locals (`s32 *flg = (s32 *)0x1F800000`).
- Reload spill registers (the asm's base pointers in GTE functions) are the call-clobbered registers no pseudo uses,
  in order: make the rest of the function allocate retail's registers and the spill cycle follows (keep a value in
  the call's a0 instead of re-reading it; compute call arguments into locals before a store so it lands in the jal
  delay slot). A pointer local with no register is rematerialised at its use; to stop two pointers to one address
  being CSE'd, give one an alias symbol.

## Tool pitfalls (open ones are listed in STATUS)

- dispatch.py wrote a helper twice when another helper needed it (fixed 2026-11-23: written once, with the
  declarations); a crash on one function no longer stops the others. For state machines use statemachine.py.
- regswap rewrites can produce invalid or semantically wrong C (MEMBER_AT with a variable offset, a reused variable
  read after its reassignment): check every result before installing. Since 2026-11-24 (6) fork never starts at
  an assignment that reads the variable or sits in a block the later uses are outside of, and the `const` kind
  (constants pulled into early locals, a hack) runs only with `--hacks` or an explicit `--only`.
- ccheck compiles a scratch with prototypes a second time with them dropped (as install_c installs it) and warns
  `install_c will produce different code` when the bytes differ (`--skip-protos-check` turns it off). install_c
  turns a scratch prototype with a parameter narrower than int (u8 / s16) into K&R `T f();` when the target calls
  that callee elsewhere (drops it when the target declares it), puts typedefs before prototypes, and on a link
  DIFF prints the first differing address as `FUNC+0xOFF` (from build/<prog>.map).
- permlines never moves a marked line past a `break;` / `return` / `continue;` / `goto` (it used to report dead
  code after a return as an improvement).
- prio.py names pseudos by declaration order even when array locals are not pseudos (names shifted).
- install_c: an existing caller with another argument count after the definition is rewritten as a call through a
  cast, `((RET (*)())f)(...)` (same `jal`, same promotions as the undeclared call it was; since 2026-11-24); alias renames are
  not applied inside moved helpers; a moved helper loses prototypes declared further down (declare them in the
  helper's block). `extern M2C_UNK func_X;` for a function the C calls becomes `s32 func_X();` (dropped when the
  target declares it) since 2026-11-23.
- regswap's member toggle only takes `name + literal` / `a->b + literal` bases (a variable offset never becomes
  MEMBER_AT, 2026-11-23); the reused / forked variable check is still by hand.
- nearcopy `--near` alone implies `--ratio 0.8` (other lengths too).
- ccheck compares jump tables since 2026-11-24 (9): a `DIFF ..., code equal, jump table differs` is a wrong
  case-to-label mapping (an empty case: `case K: break;` vs joined with the next case, or two labels swapped);
  it also warns when a scratch declares a function of the program / main with another return type or as data.
- sibling.py `store+` writes `*(T *)(base + 0xOFF) = K;` with the base of a neighbouring C store; tidy the forms
  by hand (an `a[0xB]` style) before or after install if wanted; nothing it writes is semantically checked beyond
  the bytes.
- statemachine.py's header and m2c's prototypes (`M2C_UNK f(M2C_UNK, ...)`) go into src/ with the install: delete
  the header from the scratch first; use the target's array declarations (`D_800E7E80`, not `&D_800E7E80` with a
  new extern, which makes an alias).
- variants.py writes `//--` separators: never leave them in src/. In `--set` values write `\&` and `\|`.
- permlines keeps `//P` lines in their own block and case segment since 2026-11-24 (4) (it used to move them out
  of their switch case); it prints a progress line per batch and every 15 s, `--max-seconds S` stops it.
- regswap's splits through a narrower temporary than the store's target are left out since 2026-11-24 (`--narrowing`
  tries them, flagged NARROWING); its `__typeof__` locals must not reach src/. New kinds `callres` (a call result
  through a dead local; the dead check is a forward scan, check loops) and `abs` (abs() <-> ternaries); wrap and
  volatile come first in every round, past --max-cands every kind gets its turn; `--max-seconds S` time-boxes it.
- Copy the target file's prototypes into a scratch: a different scratch prototype can pass ccheck and fail the
  link. ccheck `--no-protos` compiles the scratch the way install_c drops prototypes (fixed 2026-11-24: it lost the
  newlines after the `#include` lines and the `// CC` set-up comments).
- install_c renames a scratch macro the target defines with another body (`H` -> `H_xxxx`, with a warning; since
  2026-11-24); unique macro names per function are still clearer. On a failed linked build it prints the compiler's
  or the linker's first error lines (the NOT INSTALLED reason is the first one); it says when it changed
  config/aliases_<prog>.ld (commit it with the C); a type left defined twice by an install keeps its first copy.
- Never `pkill -f`, even with a narrow pattern: kill by PID.
- install_c copies scratch prototypes with parameter types narrower than int into the target, which changes other
  callers' code (link DIFF while ccheck is OK); it drops prototypes of callees the target does not declare (implicit
  int: cast their results, e.g. `(s16)`). Run `ccheck --no-protos` before installing; drop narrow prototypes and cast
  at the call instead.
- Write scratch files containing inline asm (`$24`, `$6`) with a quoted heredoc (`<<'EOF'`): an unquoted one expands
  them.
- `nearcopy.py --near --ratio 0.6` then hand edits of the differing constants / statements was the most productive
  method of round 8. Each near file's `// retail diff:` line (2026-11-24) says what to edit: `constants
  only`, an extra / missing block at +off, register changes, other callees.
- workqueue.py reads the pending set fresh from src/ on every run (under a second): rerun it rather than reading an
  old build/queue_*.csv.
- The container can restart in the middle of a round: commit every function or two (the disk survives, uncommitted
  work and the report do not).
- `register ... asm("reg")` matches are not installed (compiler-specific); they stay near misses.
- A static inline helper must be defined before its first use, or gcc emits it as a function.
- nearcopy refuses or mis-patches some copies (a repeated immediate, constants in helpers, callee names that differ
  per overlay): patch by hand and check the alias lines.
- inlined.py writes build/inlined_<progs>.csv for a scope (build/inlined.csv only for a run over all programs).
- dispatch.py skeletons lose the code at a label inside an inlined span that other code jumps to (gcc cross-jumped
  a tail, or a case enters the copy): the header lists those labels; write that code out in full from the plain
  decomp.py draft (gcc merges the identical tails again).
- regswap `pathsplit` / `fork` / `copy` rename locals: check a result for a variable used before it is set (an
  uninitialised read can happen to get the right register).
- install_c (2026-11-24 (4)): comma-separated externs are split before the clash check; scratch static helpers
  no installed function calls are left out; a scratch prototype of a callee with a non-int return (pointer, s16,
  u8, ...) the target does not declare is kept, K&R (`u8 *f();`); `#include "actor.h"` is carried; calls of a
  function the target defines (or prototypes) earlier with another parameter count go through the
  `((RET (*)())f)(...)` cast. ccheck warns `line N calls F with K argument(s); its definition in src/... has M`
  (the target's and main.c's definitions), and for another length prints `score N` (the aligned count that
  regswap / variants / permlines use) next to the positional count.
- regswap kinds since 2026-11-24 (4): `copy` (one use) / `keep` (every later use, or all but the first) only where
  the copy dominates the use (same block or deeper, no label / case / reassignment between, no loop back edge
  bringing another value); `callcopy` (a call inside an expression into a local, top-level or block-scoped);
  `barrier` (`__asm__ volatile("");` between two statements); `swapif` (`if (!(c)) {B} else {A}`); `perbranch`
  (the use after an if / else put into both arms with each arm's value, the local gone); `ptrlocal` (globals
  through pointer locals in a block, for runs of 1-4 statements or a whole case). Multi-declarator lines
  (`s32 a, b;`) count as locals now (they used to stop the declaration scan, so most kinds saw no locals).
- regswap kinds since 2026-11-26 (the round-12 recipes; clean kinds are tried before the hack kinds `const`,
  `volatile`, `vstore`, `barrier`, `varshift`, `twoset`, `idxlocal`, `copyback`, and win a tie): `cmpflip` (one
  comparison of a condition with its operands swapped, `x < K` <-> `x <= K - 1`), `varshift` (`x >> K` ->
  `n = K; x >> n`), `chain` (two adjacent stores of one value as `A = B = K;`), `latestore` (`x++` of a memory
  lvalue as `t = x + 1;` one to five statements above and `x = t;` in its place), `paramcopy` (a pointer
  parameter received as `void *` and copied into the typed local, a narrow one as s32), `foldeduse` (in `if (V ==
  K) {`, a K written as V, or `E + V - K`), `oneexpr` (`v = E;` merged into its one next use), `blockscope` (a
  local declared in the innermost block holding its uses, or one local per block when the uses sit in disjoint
  blocks), `twoset` (a literal in a loop through a variable set at the top and just before the use: not
  loop-movable), `accum` (`v += K` in a counted loop -> `v + i * K`), `idxlocal` (a literal inside an index as a
  local), `copyback` (a parameter used through a copy up to a later use, then copied back), `retshape` (the
  return structure: a `return X;` as a goto to the final `return X;`, identical returns sharing one label at each
  of them in turn, `if (c) { ...; return X; } REST; return X;` as an if / else falling through), `intoarms` (the
  statement after an if / else copied into both arms: undoes a cross-jump). Over the 41 round-11 / 12 near misses
  (2026-11-26) they closed none alone; `intoarms` took a01 func_8010EFBC from 8 to 4 and cmpflip + varshift a02
  func_8010FFF4 from 15 to 12. tools/loophoist.py prints the move_movables() arithmetic per movable (`s*l`,
  `need T>=X`, `edge +/-N insns`, the lifetime it would need) and the threshold bounds the file's fates imply.
  Example (a04 func_8010FF6C, 2 off: retail's hoisted `lui s4` comes before `li s6,1`): the literal 1 in the
  loop needs T>=30 (s*l 9 against 265 insns, edge -31), so it is not hoisted and the `one = 1;` local before the
  loop stays; placing `one = 1;` inside the loop (top, after the counter store, in the while condition) gives 2 / 5
  / 18: the order of moved insns follows their order in the loop.
- install_c: a prototype the target has for a function used as a value (`void f(void);`) is rewritten to the
  installed definition's header (conflicting types otherwise; a02 func_8010CFAC); a prototype from a definition
  further down is K&R when some call passes fewer arguments.

- Never name a tool after a stdlib module (`tools/queue.py` would shadow `queue`, which concurrent.futures imports,
  for every tool run as `python3 tools/X.py`): the work queue is tools/workqueue.py.

- install_c (round 12): a prototype taken from a definition can land above the typedef it names (parse error: move
  the typedef up; since 2026-11-26 install_c declares it K&R when the type is defined further down); a multi-line `#define` ending with `}` can still be taken for a function (end it with
  `} /* end */`); alias renaming skips macro bodies (use the alias name inside a macro); callee prototypes with a
  narrow return type (`s16 f()`) change every caller in the file (keep s32, narrow at the use).
- sibling.py needs a program list (none = nothing searched); variants.py `--set` needs `\|` / `\&` inside single
  quotes, `--alts` blocks may fail without leading indentation. Never `pkill -f` a background tool (blocked): TaskStop
  or let it time out.

- Round 13: nearcopy `--install` in the background races a parallel install_c (half-edited files); install_c drops a
  scratch `extern` when the target declares the symbol later with another type, then fails "undeclared" (use the
  target's alias names); permlines misses functions returning a pointer; sibling.py misses ports that differ in
  callee names; nearcopy `--near` counts an alias name of the same address as a difference; regswap's narrowing split
  can rank a pointer truncation best (ignore it).

- Round 15: a scratch data extern with another type than the program's declaration passes ccheck and fails
  install_c (use an alias name); an earlier prototype with another return type gives "conflicting types"; a void
  definition whose caller does `return f(x);` needs a cast at the caller; a full scratch prototype breaks m2c's
  zero-argument callers (K&R); regswap `fork` can produce a variant whose uses are not dominated by the fork (check
  it); install_c needs one-line macros. Never `rm -rf build/permute` or other shared build dirs wholesale.

- Round 16: tools/jtbl.py paired same-shape tables that tie on their lowest label wrongly (now in table address
  order); install_c drops a static inline helper reached only through a `#define` (call it directly) and reads a
  macro whose body starts with `if (...) {` as a function; ccheck reports DIFF for a scratch calling a static inline
  defined only in the target file (install_c is fine); `ccheck | tail && install_c` installs even on failure;
  `git add X; git commit -- ... $(git ls-files -m ...)` leaves a staged alias file behind (name it explicitly);
  never `rm -rf build/tmp_regswap_*` while other agents run.

- Round 17: install_c inserts a scratch's narrow prototypes (`s32 f(s16)`) above later functions of the target, whose
  calls then change; the link DIFF shows up far away (a jump table or data pointer). Drop narrow prototypes from
  scratches (K&R or none); `extern void f(u8 *);` breaks callers that use the value; a prototype with fewer
  parameters than an existing call fails "too few arguments".

## Readability work on matched C (2026-12-31)

- Loop: edit src/, `python3 -I tools/samecode.py [PROG ...] --ref HEAD` (compiles the files of both trees and compares
  the assembly per function, symbols as addresses), then the full build (29 / 29) and the port before pushing.
- Names must come from evidence (what the code does, the research database, Tomba2Edit); otherwise keep `func_` / `D_` / `unkXX`.
- An imported name is a claim about an address: compare it with docs/ghidra_comments.tsv (same name at another address = wrong
  place) and with the code (an `Update...Actor` with no `switch (actor->state)` is suspect). Eleven were wrong (STATUS
  2026-12-31 (3)); corrected lines in config/symbol_addrs_*.txt carry no `t2e` tag, so import_names.py leaves them alone.
- A list of names made by opcode shape (Tomba2Edit's function_names.tsv, imported 2026-12-31) goes wrong in the short functions: the
  same few instructions with another callee. Group the functions of a few lines by proposed name and compare their callees; look at
  `Update...StateN` / `Initialize...` that only allocate an actor (they are `f_Spawn...`); a function that only calls another is `f_<Callee>Wrapper`.
- A `func_XXXXXXXX` left in the C of MAIN / GAME is a call to a loaded overlay whose function differs per area: do not rename it.
- Functions without a name: `python3 -I tools/unnamed.py --copies` (copies of a named function: same name, without words of the
  other area; unique within a program and never a name of MAIN's), then `tools/unnamed.py --body 600` (families, most used
  first). After renaming, look for the old `func_` names in port/ and docs/PORT.md.
- Safe names without reading much: the target of a MAIN area table or `switch (g_GameState.area)` (named after the dispatcher),
  the allocator of an actor whose callback has a name (`f_SpawnX` for `f_UpdateX`), the state 0 helper of one actor (`f_InitializeX`).
- Comments (always in English): above a function, what it does and what it returns; inside, one short line per state, step or
  piece of odd arithmetic, saying what happens in the game and not repeating the C. Only what the code shows; numbers of
  unknown meaning stay numbers. `python3 -I tools/add_comments.py SPEC.txt` inserts them by anchor. Button tests: `PAD_*` (common.h).
- A global shared by programs is named once in `config/global_names.ld`; the same address with another C type is an alias
  `g_Name_s16`, `g_Name_u8Ptr`. MAIN's functions are renamed in config/symbol_addrs_main.txt only: build.py hands their
  names to every overlay and sync_src.py renames the references. boot is a separate executable and shares nothing.
- Memory without a struct: `S8_AT U8_AT S16_AT U16_AT S32_AT U32_AT PTR_AT VOIDP_AT(p, offset)` (include/common.h).
- Actors: `Actor *actor`, `Tomba *tomba` (include/actor.h). A field read with another type: `AS_U16(actor->x)`; the 16.16 position:
  `POS_X/Y/Z(actor)`; its address: `POS(actor)`.
- A struct member and a cast are not the same to gcc 2.8.1: `p->x` and `a[K]` are MEM_IN_STRUCT, `*(s16 *)(a + K)` is
  not, so a conversion can reorder loads and stores. When samecode reports a function, put back the `_AT` form of the
  offsets that matter (bisect them) instead of forcing it. gcc 2.8.1 has no anonymous unions / structs.
- port/tools/gen_t2.py edits the C by regular expressions: an edit of the spelling of `sequence` (+0x38), of screen
  culls (`< 0x140`), view cones, sky tiles or `*ot = (u32)p` links must keep them matching. Compare
  build/port/gen/sources_report.txt (functions native, culls, cones) before and after, and the frames of a run.

## Decisions (with dates in STATUS)

- Native port, stage 1 (2026-11-27): `port/` follows Tombi-Decomp's fixed-address `port/` (PS1 RAM at 0x80000000 in
  an i386 process, MIPS interpreter for code without C, Psy-Q shims), not its native-pointer `port2/`, because T2 is
  not fully matched yet. Build: `cmake -S port -B build/port -G Ninja && cmake --build build/port`; run
  `build/port/tomba2 --frames N --dump-frames DIR [--pad-script ...]`. It only reads src/, build/main.elf and
  asm/main/: matching work needs no change for it, and every function matched becomes native at the next port build.
  Port pitfalls (docs/PORT.md): gcc 2.8 accepted conflicting declarations (`int f();` then `u8 *f(...)`), the host
  does not (gen_t2.py renames such definitions); functions with inline asm stay interpreted; calls with fewer
  arguments than the callee reads (`f()` relying on `$a0`, `((s32 (*)())f)()`, `ApplyMatrixSV(p)`) get the caller's
  own arguments forwarded (PORT_ARG) by arity from the asm; a `void` C function whose asm callers read `$v0` relies
  on `eax` surviving.
- Native port, stage 2 (2026-11-27): arities for forwarding come from every program's asm, not only the caller's
  (MAIN C calls overlay functions by name: `func_800633B0(a)` -> A01 `func_8010ACB8` reads `$a1`); narrow native
  results are extended for MIPS callers. A port crash is bisected against the retail code: `--interp-range all`
  first (all MAIN functions interpreted), then `--interp-range LO-HI` on the upper bound with a fixed low bound
  (a native caller hides a native callee from the range), then gdb watchpoints and `--watch-pc`. `--window` runs
  T1's SDL2 viewer process (`build/port/tomba2-view`, needs `libsdl2-dev`). The overlays' C is native with
  `<ovl>_` names and dispatch on the resident overlay; a game function named as a value compiles to its retail
  address. Check any port change by frame diffs against `--no-ovl-native` (pixel-identical expected), and when
  they differ bisect with `--ovl-interp NAME`, `--interp-range` and `--interp ADDR` (only calls from interpreted
  code, thunks and pointers are redirected: test a native caller and its callee together). Matched overlay C
  becomes native at the next port build. Generator rules learnt in stage 2: arities by address for an overlay's
  own names of MAIN functions; `p->fn()` with an empty argument list gets the caller's arguments; block-scope
  prototypes are not calls; a dropped static helper drops its callers; GTE inline asm is translated
  (`translate_asm`). Keep `game/usa.img`: the port reads XA audio from it (the extracted XA files have no
  subheaders). Windows (stage 3, 2026-11-28): the native exe runs; `bash tools/port_win_package.sh OUT.zip`
  builds the player's zip (tomba2.exe, tomba2-view.exe, tomba2-launcher.exe, SDL2.dll, README.txt). Test it under
  Wine: `mkdir -p /run/user/0 && chmod 700 /run/user/0` first (without an XDG runtime dir Wine 9.0 aborts with
  `free(): invalid pointer` before any program runs), `WINEPREFIX=<scratch>/wp WINEARCH=win32 WINEDEBUG=-all wine
  build/port-win/tomba2.exe ...`, and compare its frame dumps with the Linux build's (identical expected). Rules
  learnt: native code must never dereference KUSEG (0x10000-0x1FFFFF: Windows keeps its own memory there, a
  committed block is read silently); the mask sources so far are main()'s primitive pointer D_800BF544
  (mips_interp.c `kcell` stores its KSEG0 view, gen_t2.py `kuseg_link_stores` keeps the 24-bit OT links) and the
  actor animation pointer at +0x38 with its bit-31 flag cleared by func_80075FF8 (gen_t2.py `kuseg_field38`,
  `port_kptr`). A new one shows as a site in `build/port/tomba2 --no-kuseg` (the tally at exit) or as a Wine frame
  differing from Linux; `port_low_emulate` also covers `mov moffs` (page-0 constants such as `*(u8 **)0x110`). The
  exe reads the disc image itself (`--disc .bin/.img/.cue/.iso`, MAIN.EXE by SHA-1) and embeds no game bytes (the
  overlay funcmap holds hashes of the first code bytes, not the words).
  Stage 4 (2026-11-28): BIOS card file calls opened with O_NOWAIT (0x8000) end with the SwCARD I/O-end event and
  CRD.BIN waits for it (the save hung on "Saving game..." without it); script card tests with `--poke
  FRAME:ADDR=BYTE` (CRD's mode byte 0x800BF4D4: 1 = save) and `--trace-pos N` (docs/PORT.md §0.3).
  Never shim a pure Psy-Q math function with "exact" C: the game's results depend on Sony's rounding (ratan2,
  SquareRoot0, RotMatrix, RotTransPers' UNR divide) nor a GTE helper whose retail code leaves registers set
  (MulMatrix0 / ApplyMatrix / ApplyMatrixSV leave their matrix in RT: game code uses it); leave it to the
  interpreter, or check a shim with
  `tools/emu_shimcheck.py` and the GTE with `tools/gte_diff.py` (gte.c vs tools/psxemu/gte.py). The game shows a
  224-line TV window (DISPENV.screen 0,8 256x224): the viewer crops to it, `--dump-frames` does not. Compare with
  the emulator past the first sound-dependent frame with `--port-args=--keys-off` (its SPU reports every voice off).
  GPU shims must write every word of the retail primitive (SetDrawArea left E4 stale: clip windows open) and be
  bound under T2's names too (`f_EncodeGpu*`, `func_80082220` ...): an unbound pure helper becomes a stub returning 0.
  Stage 5 (2026-11-28, docs/PORT.md §0.4): a gameplay bug is found fastest native against interpreted on the same
  scripted input (`--interp-range all` = the retail code; positions with `--trace-pos 5`, frame dumps): they must
  be identical, and a bisection of `--interp-range LO-80200000` (or `LO-80100000`) on LO names the native function
  whose call tree is wrong. Generator rules learnt: (1) a MAIN dispatcher calling an overlay function by its
  address name (`func_8010AECC()`) while the overlay names it otherwise (A00's `f_UpdateA00TombaVerticalClimb`)
  takes its arity by address over every program (the A00 net climb hung: the player in `$a0` was not forwarded);
  (2) every native function with a char / short result is `NAME__def` plus an asm wrapper `NAME` that extends
  al / ax as `$v0` was (native callers read it wider through casts such as `((s16 (*)(s32, u8 *))f)()`, implicit
  ints and other programs' prototypes: the score / AP popups lost their digits); (3) a `void` definition whose
  result some caller reads (asm after the jal, a cast, another prototype) stays retail code (`void_results_used`:
  a byte-matching `void` C may leave the value the callers use in `$v0`). Test hooks: `--demo-takeover F`
  (the attract demo's own place, then the pad script; also in tools/emu_run.py) and `--poke` on the scratchpad.
  The viewer's audio follows its ring's fill (a rate within 2 %) so a game pacing 59.4 vblanks/s no longer drains it.
  Stage 6 (2026-11-28, docs/PORT.md §0.5): `--debug-menu` (runtime/debugmenu.c, T1's menu adapted; Select+L1+R1
  or F1), `--noclip`, `--debug-warp FRAME:AREA:SPAWN` reach every area A00..A0L for tests (the story gates them
  otherwise): sweep a change native vs `--interp-range all` after such a warp. Debug hooks must stay inert without
  their option (byte-identical dumps) and write memory only from the vblank, never call game code there. A hook in
  `port_lookup` sees only calls through `port_resolve_call` (asm / interpreted targets, function pointers), never a
  native-to-native direct call (func_80059D28 -> func_8005950C): use a game flag instead (0x800BF841 skips the
  player update). T2's walls: Tomba's speed is zeroed by the terrain probes and he is kept on the area's 2.5D
  plane (f_ProjectActorOntoAreaPlane); the debug overlay draws into the RGB copy of the frame, never into VRAM.
- Check that the matching build says 29 / 29 before a port or wasm build: with a program missing they use its stale ELF without saying so.
- The port's N x drawing (`--internal-res`) is noted down and drawn later by threads: anything that writes to VRAM inside a
  drawing list calls `hd_flush()` first (docs/PORT.md §0.2.10). Speed on a phone: compare `build/wasm/tomba2w` runs, never the emulator.
- Newly matched functions run native in the port: one that is handed a masked (KUSEG) buffer works on Linux and reads
  garbage on Windows. Run `build/port/tomba2 --frames 6000 --no-kuseg` after a round and read the tally (docs/PORT.md §0.2).
- Port widescreen (2026-12-23, docs/PORT.md §0.7): the game culls on screen X with `(u16)sx < 320` and on cosines of the
  view cone; its packet buffers (0x14000 bytes) have no overflow check and Tomba's actor sits right behind them. Packet
  pointers may be KSEG0 or masked: the interpreter must compare them in one form
  (`room_test`; a03 f_DrawTrolleyScreenTrail and a04 func_8013AD90 run there: if one ever runs as native C it needs the same).
- Port widescreen, holes at the sides (2027-01-02): a face is dropped whole by the drawer (GTE FLAG: corner nearer than H / 2 or over 1024 px off)
  or by the GPU (over 1023 x 511 px), not only by the culls. To find which: `--dump-packets FRAME` and the faces under one pixel. Fix: `port_ws_near`.
- Releases: docs/PORT.md §0.10 (VERSION, packages, `tools/scan_game_data.py`, `.github/workflows/release.yml`); published files never
  hold a picture of the game; a new `VERSION` on master publishes, so it waits for the owner's yes. PyInstaller launchers need the hidden imports of the workflow (HID).
- Launcher features go into both launchers (PC `tools/port_launcher.py`, Android `LauncherActivity`) in English and Spanish
  (docs/PORT.md §0.2.2). The pad word between viewer and game has two bits that are no button: 1 (fast forward) and 2 (rewind).
  A variable of port/ that the game's future depends on goes into its file's `port_*_rw` list, or rewind forgets it (§0.2.3).
  `--fps60` (`shims/gpu_60.inc`, §0.2.4) draws the last list of GP0 commands again: a new way to write into the frame buffers must go through
  `fbv` / `fbs` / `hdp`, and call `f60_wrote` when it is no drawing command. The save format and `--cheats`: §0.2.5.
  Texture packs §0.2.6, shaders §0.2.7 (packs never committed), movies §0.2.8 (off without a window: `--movies`), edited discs §0.2.9 (`runtime/modcheck.c`:
  a changed routine and all its callers are interpreted). A state machine that keeps an uninitialised local between calls needs gen_t2.py `KEPT_LOCALS`;
  retail code that native C calls with nine or ten arguments needs `TEN_ARGS`. New `PORT_RW` regions: check `--rewind-mb` on the wasm build too.
  Large static arrays in port/: the Windows image starts at 0x10000000 and must end below 0x1F800000 (142 MB used); ask `port_pages` instead.
- Launcher fonts (PC and Android): `port/fonts` (Chewy, Grandstander; free, with their licences). New text on a launcher uses
  them (`Look.text` / `Look.fonts` in Java, the app font in Qt); they have no □ △ ○ ✕, those fall back to the system's.
- Port source must hold no run of the disc's instructions, search patterns included: compare a hash (widescreen.c `ins_hash`). Before a release, build the port and run
  `tools/scan_game_data.py` on the packages: it stopped 0.2.2-beta in the workflow.
- PC launcher (2026-12-23, docs/PORT.md §0.2.1): `tools/port_launcher.py` + `tools/launcher_look.py` (Qt, adapted from
  Tombi-Decomp's); tests `QT_QPA_PLATFORM=offscreen python3 tools/test_port_launcher.py`; the exe comes from
  `.github/workflows/launcher-exe.yml` and goes into the zip with `LAUNCHER_EXE=FILE bash tools/port_win_package.sh
  OUT.zip` (never `strip` it: that cuts PyInstaller's archive). A new viewer / tomba2 option for players also gets its
  control there (`build_command`). Look: T2's pause menu painted in code; sprites and icon come from the player's
  disc at run time (`tools/launcher_art.py`), never into the repo or the workflow's exe.
- A matched function that waits in an empty loop for a vblank counter must stay interpreted: gen_t2.py `STAY_RETAIL`
  (main(), 2026-12-23: the port hung at frame 3 from round 40 on). After each round build the port and run 200 frames.
- Byte-matching only; tools/nonmatching.py is kept unused.
- USA is the reference; EU in config/eu/.
- The licensed-region module at the end of boot.c [0x80011A0C, 0x80012D2C) is library-style files in
  src/boot/psyq/region/ (built with the library compiler; not a known Psy-Q library).
- The loop-hoisting compiler patch (2026-11-23) will be per-file set-ups like nocse, never a replacement.
- gcc-2.8.1-nocse is a set-up of the library (made reproducibly by tools/setup_native.sh).
- decomp.dev no longer accepts new projects (checked 2026-11-22).
- The research Ghidra database (Tramontane, RiSNFoX and team; permission given 2026-12-02, docs/GHIDRA_RESEARCH.md)
  is the source of the `// ghidra` names, include/t2research.h and docs/ghidra_comments.tsv. Use them as hints when
  matching (grep the tsv for the function's address: its purpose, field meanings, confidence notes); the retail
  bytes decide. Re-import with `tools/import_ghidra.py DUMPDIR --write`, then a clean full build; names that C or an
  alias file already uses are skipped (library data `GEnv` broke the link otherwise). Their decompiler output is
  never committed.
- Tomba2Edit is a source of names and meanings only (no license, its Ghidra C export not shipped): release 0.5.0
  (2026-11-24) added globals and NPC field meanings (docs/TOMBA2EDIT.md, `T2E` comments in include/actor.h), no
  function names and nothing that matches. Re-check new releases for `decomp/` changes; `import_names.py` takes
  only function starts.
  2026-12-25 review (commit a22ada7): now MIT (SiergiejW); its 5138 symbols are mostly ours already (it bundles a
  snapshot of this repo's C, 283a67e). 8 new MAIN library-internal names imported (libgpu / libcd); renaming a
  library function means renaming its file, its `config/main.yaml` entry and every reference (a symbol line alone
  breaks INCLUDE_ASM paths). Skipped: `main` (a native `main` would clash with the port's host main) and
  `SSSTART_OBJ_0` (a section label). 11 addresses where its names disagree with ours keep ours (one checked:
  0x80074AF0 is the sound-handle stop, not its "directional stereo volume"). import_names.py reads the split asm tree.
- Reference emulator (2026-11-28, docs/EMU.md): `tools/psxemu` is Tombi-Decomp's Python PlayStation adapted to T2
  with the HLE at the native port's shim boundary and the port's semantics (VSync / spin vblanks, the virtual disc
  with its LBAs from 1000, the pad script), so a port vs emulator difference is the port's native code or a shim's
  implementation, never timing. Pure libraries (libc, libgte, libgpu helpers) run as retail MIPS even where the port
  has a shim. Use `tools/emu_compare.py` for any port graphics bug: take the first differing frame, then RAM every
  frame before it from a `--save-state` (both sides: `--ram-at`), the first differing byte, then a store hook in the
  emulator (`cpu.set_store_hook`) and a gdb hardware watchpoint in the port (`port_frame`, `$pc`,
  `port_mips_cur_pc`): the writing pc names the function, its inputs the shim. Math shims can be checked alone with
  `tools/emu_shimcheck.py`. Pitfalls: T1's gpu.py drew polygons' bottom rows (now the top-left rule); a thread that
  CloseTh's itself and then ChangeTh's must not be saved back (it filled the 16 slots); pypy is slower than CPython
  here (exec'd blocks); the emulator's stops are resumable (a stop inside VSync resumes at its return address).

## Round 22 forms (2026-12-08)

- Long rounds pay: three agents for six hours writing pending functions straight from the retail asm, by size from
  the pend==0 queue, matched ~495 functions. A pending callee that is only a library function (ratan2, sprintf) does
  not block: write the caller anyway.
- Narrow locals (s16 / u16 / s8 / u8) when retail keeps "useless" `sll 16; sra 16` or `andi 0xffff` / `0xff`;
  `u16 k` index + `u8 c` value for table lookups in GTE draw loops.
- Load order: block-local temporaries in retail's load order; scratchpad values through their extern symbols
  (`D_1F800160`), not cast constants; GTE scratchpad buffers as struct-typed externs reached by pointer locals set at
  declaration (s-register `lui`s in the prologue); otz as a one-member struct; each OT insert in its own
  `do { } while (0)` (scheduler barrier).
- `rtpt` / `avsz3` without nops: raw `__asm__ volatile(".word 0x4A280030")`; do not include psyq/gtemac.h after
  gte.h (it redefines the commands with nops).
- Separate `j ret; li v0,K` blocks: label + goto, else an empty `__asm__ volatile("");` at the block. An unfilled
  delay slot at the tail or a skipped `move v0,zero`: the function is non-void.
- Nested-function static chain (`addiu v0,sp,K` before a `jal`, callee stores `$v0`): `register u8 *c
  __asm__("$2")` + `__asm__("addiu %0, $sp, K")` before each call.
- `abs()` (builtin) gives `bgez; nop; negu` in place; hand-written abs does not. A separate loop variable per loop
  keeps later loops in caller-saved registers. Per-arm duplicates of a shared tail check reproduce partial
  cross-jumps. Struct-member access instead of casts fixes many order-only near misses (a00 actors used structs).
- Families from one template: scripted-command functions (`switch (a[0x78])`), cylinder-contact classifiers, door
  transitions (a06 / a08), a07 NPC dialogue, inlined script helpers, card checksum (copy from crd func_8018B7E4).
- install_c pitfall: a prototype with a typedef defined later breaks the build (install by hand or make it K&R).

## Round 23 forms (2026-12-08)

- An uninitialised `register T *x __asm__("$4")` passed to a call reproduces retail passing a stale a0; installed
  when nothing else matches (main func_80053E50, a00.c / main.c precedents), an exception to "no register-asm".
- A dead `for (i = 0; i < 0; i++) { p += 4; }` breaks a cse path so a constant is re-materialised (main
  func_8002F230). A kept `andi 0xff` after `lbu`: the local is also set full-width elsewhere plus an if / else-if
  chain with exactly retail's number of arms (func_8006D2AC). `v = (s16)w` copy for `andi a0; move s3,a0`.
- `a[N]++` in case 0 of a two-way switch reuses the compare constant; three-way: `a[N] = 1`. One pointer local per
  case block (a shared one becomes one pseudo). Read call arguments from memory into a local before earlier stores.
- GTE loops: make the primitive pointer an in/out asm operand (`"=r"(p) : "0"(p)`) so loop.c does not
  strength-reduce it; maspsx rejects `move` in inline asm, use `addu $12,%1,$0`.
- `__asm__ volatile("")` after an inner if keeps a fall-through delay-slot fill; between statements it reproduces
  one-by-one scheduling (a nop after a load). Which early `return 0` keeps `beqz` / `j` depends on the next movable
  insn after each branch (reorg).
- Collision-list double loop (D_1F80013C / D_1F800148, counters D_1F800183 / D_1F800182): copy a0g func_8010959C,
  change the inner `switch (b[2])`.

## Round 24 forms (2026-12-08)

- Coordinator: agents stop early when their context fills; relaunch a fresh agent on the scope (with the first one's
  notes.md) until the deadline. The brief asks for notes.md before stopping.
- Register reuse = variable reuse: unrelated short-lived values in one a-register, results not tied to their dying
  operand -> the author reused one local (a01 func_8010E8D8, 39 words -> 0). Cross-jumped tails: write the tail
  twice with block-local temporaries.
- Narrow 0 / 1 flags (`s8`) keep the `move v0,a2; beqz v0` copy. `a[N]++` shares an SImode constant with later
  switch compares; `if (c) r = 1; else r = f();` stops cse reusing a switch value. Only the most recent store is
  forwarded: a reload after a store means another store sat between them in the source.
- Loop movables: gcc behaves as threshold 29 in loops with a call, minus 3 x savings per moved movable; insns that
  vanish later (casts on arguments) still count. Biv elimination needs an index loop over a global array with its
  own counter. A pointer local `e = &p[i]` inside the loop stops strength reduction.
- MEM_IN_STRUCT: struct-member vs cast-scalar accesses decide cse reloads of global pointers and whether zero stores
  float; for order-only diffs around stack stores use real structs, then `permlines.py --exhaustive`.
- Assigning a base pointer early (or at its declaration) lengthens its range and lowers its register priority.
- GTE particle spawners (func_800317CC): declare every scratchpad pointer (`s32 *p84 = &D_1F800084;` ...) and the
  table at the top; their order decides which are rebuilt in the loop. `T *pd = &D;` just before the statement
  before a call puts the argument's `lui` early. Two `mflo` of one product = two source expressions.
- cse merges one symbol's address across an `if` without else; retail rebuilding it per block was reproduced with
  distinct alias symbols of the same address (cause unknown). `d = e - -d` gives `addu d,e,d`.
- A non-void function with bare `return;` keeps v0 live (no `lui v0` hoisted into an early-exit delay slot).
- Pitfalls: ccheck can say OK with a `j` to the wrong label inside the function (only the link catches it);
  typedef names reused across scratches clash at install (use per-function names); m2c's `extern M2C_UNK f;` must
  be rewritten when f gets defined.

## Round 25 notes (2026-12-08)

- Rounds 22-24 on the larger model used up the account's 5-hour window: round 25's agents all stopped within
  minutes. Size a round's agent-hours against the window; integrate whatever was committed.
- Times for the user are in Spain time (CLAUDE.md "How to talk to the user").

## Round 26 forms (2026-12-08)

- Jump-table address rebuilt inside a loop in retail while ours hoists it: write each case's shared tail in full
  (the jump pass cross-jumps them later; the loop was longer when loop.c ran).
- An inline accessor returning a global's address (`static inline u8 *GetInv(void) { return (u8 *)G; }`) is a
  compiler temporary: scan_loop hoists it out of both loops (retail's `move sN,v1` in the preheader); a local
  pointer is a user variable, hoisted from the inner loop only.
- Scheduler: an insn made ready by its last user gets priority 0x7f000001 and lands right before it; an unrelated
  hoisted insn between a value and its users means another, later user (e.g. a pointer derived from another one:
  `L = (T *)(it + 0x1800)`).
- Sign extension position: `(s16)` into an s32 local extends at the assignment; an s16 local extends at its use.
  `t <<= 16; t >>= 16;` gives in-place sll / sra. A pointer increment between a `lhu` and its extension stops
  combine folding it into `lh`.
- `if (x == 0) i = n; else i = x - 1;` blocks store forwarding across the join; if / else instead of
  assign-then-test stops cse at the join. A constant kept in an s-register across calls: `s32 k = 3;` local.
- Shared block that must be the later copy: every user `goto zero;`. Scripted-command functions: `if (cond) {..}
  break;` with one final `return 0` vs `if (x != K) return 0;` (branch to the epilogue) chosen per case.
- A table walked as `&D[i * 4]` (giv of i) gives one reduced pointer; a user pointer biv with offsets gives two.
- Split errors: a "function" whose first insn reads an unset v0 / s-register is a tail (a02 func_8010CF30).
- Pitfall: a scratch prototype of a callee changes later callers relying on implicit declarations; drop them.

## Round 27 forms (2026-12-09)

- sched1 launches (priority 0x7f000001) only insns whose destination is set once in the function (sched.c
  `birthing_insn_p`). A local assigned again loses the boost: give a second value its own local, or, when retail
  does not launch, reuse the variable later (a second set). Loads never fill a branch delay slot (mips.md dslot).
- A constant hoisted out of nested loops while a call argument stays `xori; sltiu`: write the argument as
  `m = 0; if (x == K) m = 1;`.
- Jump-table / address kept in a loop by retail: the loop was a few insns longer at loop time; use natural array
  code (struct array members, re-read bounds) instead of hand pointers. A multi-line `static inline` accessor for a
  global address is hoisted out of both loops.
- `extern u8 D[][4]; D[i][k]` gives one reduced pointer; table index re-read per field keeps the byte in one register.
- A pointer local equal to `sp + K` crossing a call with no s-register left gets a stack slot; declare it in a
  nested block before its first call (slots follow pseudo numbers). Scratchpad globals as extern symbols, never a
  pointer from a numeric 0x1F80xxxx constant.
- Item-exchange NPC template (a05 Oil-Smeared Traveler / a06 Laughing Traveler); unsigned magic 0x6C16C16D, srl 5 = % 45.
- install_c cannot install scratches depending on a typedef / macro already in the target file: install by hand.

## Round 28 forms (2026-12-09)

- A string literal or initialised local array adds .rodata to the C file and shifts the link where the program's
  rodata is a separate asm segment: copy from an extern typed struct instead (`typedef struct { char c[2]; } S2;
  extern S2 D_x; *(S2 *)p = D_x;`, `T4 tb = D;` for lwl / lwr).
- Loop entry `slt v0,<switch reg>,v0` in a case: cse uses the switch local only if its last use is later than the
  loop variable's (a dead later use reproduces it). Block-scoped temporaries get s-registers before the parameter.
- One shared `s = 0` reached by gotos gives the `bne; move s0,zero / j; li s0,1` branch form.
- `s16 n` inline parameter stored to a field and then divisions by the field: the stores in between make cse
  re-read it (`lh` per division); `s32 n` shares one `li`.
- OT link in its own `do { } while (0)` stops loads hoisting above it when the base is a constant address.
  Retry loops as labels + goto (`for (;;)` lets loop.c hoist a volatile symbol's `lui`).
- `(x & 0xFF) == 0` test and `(u8)x` argument are not CSE'd (two `andi`). `ABS()` is not defined in the headers:
  write abs out. A combine tracks nonzero bits of all sets of an s16 (srl vs sra).
- Install pitfalls: scratch prototypes with narrow return types change other functions of the file; scratch
  externs that clash with header / in-file declarations need a suffixed alias in config/aliases_<prog>.ld.

## Round 30 forms (2026-12-14)

Three Opus agents, one hour, 31 functions. Recipes:
- Matrix translation through a struct base (`addiu fp,a3,-0x28`, loads at 0x3C..0x44(fp)): `D_1F8000D0.t[k]` on a
  struct with `pad[0x28]; f28[0x14]; s32 t[3]`, read from the global (a local pointer does not match).
- `addu v0,actor,idx*4` (actor first): `((struct{u8 pad[0xC0]; u8 *parts[4];}*)a)->parts[a[8]]`.
- Retail `bne` to a call then `j` to the same call: `if (X == 1) { if (Y < K) goto skip; f(a); } else f(a); skip:`.
- A constant kept in a register across the function (`li t6,0x13`) is a local initialised to it; a 1 kept in an
  s-register matched as an `s16` local.
- Byte of a struct global at an odd offset: write it as a struct member (`D_800BF870.pad1[0x16E]`), not a cast.
- Shared tail of switch cases: write it once in the first case and `goto` it; keep per-case else blocks separate.
  When retail reloads a global in every case, write the final store in every case (cross-jumping rebuilds it).
- Early exit returning a field: `return a[0x29];` in the branch (not `goto end`) keeps `v0` in the delay slot.
- Per-kind table: `D[k].r` written straight into each condition puts the base `lui` before the index `sll`.
- Unused stack array (`s32 pad[2]`, `s16 pad[8]`) reproduces a larger frame.
- Collider-response callbacks (func_8001DC9C / 8001E860 / 80022E04 / 80022F04 then `D_1F800182 = 0`): write
  from the asm, case bodies in code order, mapping from the jtbl; pass the caller's argument where retail keeps a0.
- GTE far-colour family: an unused 4-byte struct copy to the stack (`C4 c = D_...;`), `gte_ldfcdir(0,0,0)`, pointer
  and values computed before the asm, loads after.
- Long runs of constant stores into a struct: permlines over all marked stores (minutes).
- Callee defined in the file returning `u8` adds an `andi`: call it through `((s32 (*)(u8 *))f)(a)`.
Pitfalls:
- Never `rm -rf build/permute/*` globs: other agents' permuter dirs live there (a running permuter dies silently;
  restart it if its dir vanishes). Delete only your own dirs.
- regswap's "reuse" rewrite can change the meaning; check a lower count for semantics. Strip its hack edits
  (`do {} while (0)`) once the structure changes.
- workqueue can list split fragments (jlabels into another function's jump table) as small targets: check first.

## Round 31 forms (2026-12-14)

Three Opus agents + replacements, 42 functions. Recipes:
- gcc's built-in abs (`move sN,v0` in the delay slot, `bgez`, `negu sN,sN`): `__builtin_abs(expr)`; also
  `(x<0)?-x:x`, never an if. It fixes the register numbering around it.
- `w >>= 1; w &= 0x7FFF7FFF;` as two statements keeps w in its register; one expression moves it.
- Switch cases sharing a function-scope local get one register (block-local copies do not).
- Loop-invariant base rebuilt by reload instead of retail's `lui; addiu` in the loop: assign `g = &D_...;` inside
  the loop body (loophoist.py shows the lifetime x savings that hoisted it).
- Scratchpad global named by a relocation: write it as an extern, not a cast literal, when retail shares one `lui`
  across if / else arms.
- Switch branch sense: an explicit if / goto tree with the `k >= 3` test first; `break` instead of `return 0` to
  reach a shared return; chained `a = b = c` stores in reverse order; 4-byte lwl/lwr copies through a
  `struct {u8 b[4];}` local; a block-local `s32 one = 1` for a separate constant register.
- Callee with other argument counts elsewhere: leave it undeclared in the scratch and call it bare; pending callee
  returning s16: `((s16 (*)())f)(...)`.
- Extra compare word: `c = BC - AA; c = AE < (u16)c;`. Unwanted `move v0,a0` after a store: re-read the field into
  a u16 temp. 4/8 direction pick: `s16 m = t; if (r < 0) m = (t + 0x800) & 0xFFF; if (m >= 0x800) m = 8; else m = 4;`.
- Ordering-table code: the table in its own local `ot`, the primitive-cursor update before the r.y assignment.
- nearcopy.py --near drafts (85 words off) were a good start for a 0x508 function: keep the half that matches,
  rewrite the rest from the asm.
Pitfalls:
- A small queue target reading registers it never sets is a splat split of the previous function's jump-table tail.
- Args loaded before a scratchpad store (func_800317CC -> func_80027A4C tails): no clean C found yet.

## Round 32 forms (2026-12-22)

Five Fable agents (main+boot; a00-a03+a08; a04+a07; a05+a06; a09-a0l+small programs), one hour, 129 functions
(80.2 % of the bytes). Recipes:
- Struct-typed globals / pointers steer the scheduler: a global as a one-member struct keeps its load behind struct
  stores; stores through a struct pointer (`((Act *)b)->f4E = D`) or `((TS *)a)->h86 += K` let scalar-extern loads
  move above them; a loop field read as `D_800E7E80.f158` (no base local) hoists `lui; addiu` after the scratchpad one.
- `do { ... } while (0)` wraps act as scheduling barriers: around SetDrawMode / AddPrim and the cursor update, around
  a struct copy into a local (keeps `addiu sN,sp,16` in a loop), before a call to keep a store ahead of its args.
- Statement order is load order: a load retail hoists above an unrelated store means the statements are swapped in
  the source; the first-stored field of a `sh; lh` re-read comes first; the giv base of a fill loop is the last store.
- One local per use site (per switch case: `g` / `g2`); short-lived pointers and call results in their own locals.
- Constant reloaded twice for byte stores: one store through an `s32` local (QI and SI constants are separate cse
  entries); a constant in a saved register across calls: `s32 one = 1;`.
- `__builtin_abs((s16)(expr)) < K` in the condition; manual `if (t < 0) t = -t` does not give gcc's abs.
- Shared tails: write the tail (or the full call) in every arm, or as a multi-line `static inline`; gcc cross-jumps
  it itself, and a goto swaps delay slots. Inlined 0/1 helpers: `if (!c) return 0; t = f(); if (t) { ...; return 1; }
  return 0;`. A per-case `la SYM` inside call args: a `static inline u8 *get(void) { return SYM; }` in the args.
- Switch shape: an empty `case 2: break;` gives the 3-way compare tree; list empty cases explicitly to force a jump
  table; inner switch block order is source order; `a[6]++` in `case 0` of `switch (a[6])` becomes a constant store.
- `s16 = s16_global * 4` gives `lh`, `<< 2` gives `lhu`; `s16 d = (s8)tbl[i]` extends once; `(u16)i < N` for an s16
  counter gives `andi; sltiu`; nested range ifs keep two `slti`, `&&` folds them.
- Magic divides: `(t % 1800) / 300` and `sec - q * 10` forms; statement order sets the constant-load order.
- Contact dispatchers (a08): `for (D_1F800182 = *(u8 *)&D_1F800150; D_1F800182 != 0;) { b = *p; D_1F800182--; p++;
  if (!(b[0] & 1)) continue; switch (b[2]) {...} }` with scratchpad externs.
- Jump-table `lui` kept inside a loop by retail: the source loop was longer before cross-jumping; write merged case
  bodies out in full (loophoist.py "edge").
- A literal address (`*(u16 *)0x801FE0E0`) for a symbol outside the program whose `lui` is not hoisted from a wait
  loop; a scratchpad extern is `volatile` when `jal f; nop` follows its store.
- ccheck's argument-count warning can be a real hidden argument (a callee taking a live a1 / a3).
Pitfalls:
- Scratch externs must use the file's alias names (`D_1F800137_104c`, ...); `extern u8 D_800BF870[]` clashes with
  game.h: `#include "game.h"` and `(u8 *)&D_800BF870`. A scratch macro named `A` or after a `D_` symbol breaks the
  install; install_c drops a `static inline` helper when a `#define` sits between it and the function, and does not
  alias anonymous-struct externs (typedef the struct). A callee declared `void` whose result is used: cast the call.
- workqueue's csv is not refreshed after installs; its main "pending callees" (ratan2) do not block matching callers.
- ratan2 (main) needs the gcc 2.7.2 + GNU as div expansion `div; bnez; nop; break 7` (a tools idea: a div-macro
  set-up in tools/cc.py).
- Unsplit pairs: a0k func_8010CD70 + func_8010CF30 (jtbl_80109038), a02 func_8010CF30 into func_8010C8E4.

## Round 34 forms (2026-12-22)

Five Fable agents, ~15 minutes each in fact (they believed the clock ran slow: give agents a tool-call or
function budget, not a `date -u` deadline), 22 functions. Recipes:
- Start a scope with `tools/nearcopy.py PROGS --ratio 0.7 --near` (no install): 5 of a06's 8 matches came from its
  drafts; cut a draft's header to the target file's own extern / alias names before install_c.
- s16 constant locals stop gcc's constant reassociation (`s16 k = 50; ... + k` keeps `(b36 + 50) + a80`); flip a
  comparison when two load registers are swapped; one temporary per check unless retail ties two checks.
- Parameter copy after a global's initialiser (`u8 *g = D_...; u8 *a = arg;`) puts the global's `lui` before the
  `move sN,a0`. `-0x80 - UH(p,2)` through an s32 local keeps `li v0,-128`. Struct vs scalar access is chosen per
  access, not per symbol; an `lhu` re-read after an `sw` of a scratchpad global is `*(s16 *)&D`.
- Block-scoped locals per use site share s-registers; function-scope ones cost a saved register and frame.
- A call shared by all cases whose one copy sits in the last case: write it in every case (cross-jump); arms sharing
  only the final `jal`: full call per arm, the arm keeping the `jal` last. `if (!c) f(a,K1,0); else f(a,K2,0);`.
- Parts / child-slot loops keeping the 0xC0 offset: index a struct array member (`((T *)a)->ch[i]`) or assign
  `q = a + i * 4` in the body; a stepped pointer folds the offset into the induction variable.
- A "void" state machine whose exits keep `nop` delay slots and test v0 at the table head returns a value: declare
  it s32, tail `return ((s32 (*)())callee)();`.
- Loop counter from the switch value: `st = a[4]; switch (st) { case 0: for (i = st; ...)`.
- Loop pass: the longer the loop (real insns, loophoist.py), the fewer constants hoisted; a non-hoisted invariant:
  a variable set twice (`tp = base >> 4; tp |= u;`). Two stores to one stack slot survive only with a memory access
  between them. Inlined `func_800329E0(6)`: one asm statement `addiu $10,$0,6; ctc2 $10,$27; addiu $10,$0,0; ctc2
  $10,$28` with a `$10` clobber.
- gcc merges adjacent cases 1-3 into a range node; extra empty cases make a jump table (drop them when retail has the
  compare tree).
Tool ideas: regswap kinds "literal -> s16 local", "comparison flip", "temporary single-set <-> shared".

## Round 35 forms (2026-12-22)

Two Fable agents with a work budget of ~250 tool calls each (no clock deadline): 51 functions, 83.0 %. Recipes:
- One scratch installs into every overlay of a family directly (install_c renames per-overlay data symbols):
  f_UpdateEvilPigRushAttack went into a0a-a0f at once; sibling.py reported 0 for it. Templates across areas work
  (a02 bounded wander -> a07, a08 func_801155D4 -> a07 func_80113D58, a04 BigIcePig spawn -> hit sequence).
- Evil-pig pitch: `static inline s16 pitch(u8 *a, s16 x, s16 y, s16 z)` called with the scratchpad globals, then
  `s16 t = pitch(...); m = __builtin_abs(t); clamp; H6C = t < 0 ? -m : m` as if / else.
- Cross-jumping runs after sched2 and keeps the LAST source copy of a merged tail: order the arms so retail's kept
  copy comes last; a `nop`-slot shared tail means the statement is in both arms.
- Inlined 0/1 helper kept as `bnez; li v0,1; j; move v0,zero`: `goto one; goto zero;` with shared labels.
- Same small constant loaded twice: write one store as an expression of a live variable known to equal it
  (`a[9] = st + 2` with `st == 0` in that case). `two = 2; if (x < two) ...; a[9] = two;` keeps one register.
- `d *= 16;` as its own statement keeps `sll 4; sll 16; sra 16`; `lb` of a global: read through an `s8 *`.
- Register-starved functions spill plain s16 locals (`sh sN,0x10(sp)` + `lhu`): do not model them as stack structs.
- Sparse jump table: extra `case N:` labels falling into the default; `sltiu; xori; beqz`: `c = (u16)(x+K) >= N;`.
Pitfall: a same-file callee `u8 f(void)` called with an argument links DIFF (jtbl off by 4): `((s32 (*)())f)(a)`.

## Round 36 forms (2026-12-22)

Two Fable agents (~200 tool calls each): 50 functions, 84.2 %. a05's Kujara washing-minigame family gave 31. Recipes:
- Mirrored switch tree (`beq 2; slti 3; bnez L; beq 3; j default`): the range body is written in full in `case 0:
  case 1:` and again inside `case 2: if (r == 3) {up} else {body}`, `up` again in `case 3`; a goto gives the other
  block order.
- Loop-hoist edge: a movable at exactly `need T>=26` with a 26-insn loop that retail leaves inside: one
  `__asm__ volatile("");` in the body adds the missing insn. Movable order is first use inside the loop.
- `for (; p < end; p++)` instead of `*p++` in the body moves the argument copy to the loop top; a second loop takes
  its own counter. Contact-dispatcher part loops: index the array; out-of-line hit code is a labelled block after
  the last case.
- Colour-table GTE drawers (a0a / a0d): `s32 *g = &D_1F800090;` before the block-copied local struct; model pointer
  local before the loop.
- `* 0x300 >> 1` unfolded: `{ s32 x = k << 8; H = ((k << 9) + x) >> 1; }`; one constant to two s16 places:
  `{ s16 k = K; G = k; H(a,0x140) = k; }`; first division by a just-stored constant field gives a real `div`.
- abs as `lh; lhu; bgez; move; negu`: `if (H(a,o) >= 0) d = U(a,o); else d = -U(a,o);` with `s16 d`.
- Distance ladders with `bnez; li` slots: assign, then overwrite (`k = 1; if (x >= K) k = 2;`).
- ccheck's jump-table warning gives the case order: relabel from its offsets; `sltiu N+1` means an empty `case N`.
Pitfalls: a scratch macro `FADE();` with a `{ }` body is taken for a function by install_c (use an expression
macro); regswap's `do while (0)` wraps add loop notes that change delay-slot filling.
Tool ideas: loophoist.py "add / remove one loop insn" hint at the threshold; regswap kinds `*p++` -> for increment,
own counter for a second loop.

## Round 37 forms (2026-12-23)

Two Fable agents (relaunched once after a usage-limit stop), 31 functions, 85.5 % (7010 functions in the census:
a02's split fragment merged). Recipes:
- Unsplit pair: a `// type:func size:0x6C8` line in config/symbol_addrs_<prog>.txt merges a fragment that retail
  calls with `jal` into its own middle (a02 func_8010C8E4; build that program with split once). a0k func_8010CD70 +
  func_8010CF30 is likely the same. a02 func_8010C8E4 is the template of the "Tomba transition sequence" family.
- Hoisted global base before a loop: `static inline u8 *GS04(void) { return (u8 *)&D_800BF870; }` used as
  `GS04()[off]`; a plain local is set before the loop test and changes registers.
- Contact dispatchers (a04 func_8010F1CC / EDB0): `while (D_1F800182 != 0) { b = *l; D_1F800182--; l++; ... }`
  (the `for` form steals the `lui`); one shared `jal` from if / else-if / else arms with the plain call last.
- `(u16)(U(e,0x4E) + 1) + k * 2` stops reassociation; `s16 k = CONST` keeps a constant in one register across blocks.
- Unmerged tails: retail keeps the post-switch tail in every case -> write it in every case (a plain macro, not
  `do while (0)`), nothing after the switch. A per-case result local (`r = 1;` in each case) gives duplicated `li`.
- Store order of a run of stores: explicit temporaries for the loads, then `permlines.py --exhaustive` over at most
  7 `//P` lines (worked three times); two stores after an increment: try the orders for the jal delay slot.
- Constant 1 in a saved register across calls comes from the switch compare or a reused state local
  (`n = a[5]; switch (n) ... n = 1; a[1] = n;`), not a `one` local.
- Stack scalars at consecutive words (two copies of one projection block): separate `s32 ox, oy, oz` per block and
  the clamp as `static inline void Clamp(s32 *z)` with `&oz`; arrays / structs get padded to 8.
- Frame 0x28 with only s0 / ra saved: `s32 pad[4];`.
Pitfalls: install_c can report a jump-table link DIFF on a ccheck-OK function (replace the INCLUDE_ASM by hand with
the file's alias names); a caller's existing `s16 f();` sets the installed definition's return type; aliases are
not renamed inside scratch macro bodies (expand them); regswap `fork` rewrites can be semantically invalid.

## Round 38 forms (2026-12-23)

Three Fable agents, 39 functions + a nearcopy install, 86.9 % (7009 functions: a0k's split fragment merged).
Recipes:
- `do { ... } while (0)` wraps: loop.c hoists address `lui`s / constants to the wrap start (f_DrawFullscreenOverlay,
  func_8004FB4C); `do { a[0x1B] &= 0xBF; } while (0);` is a scheduling barrier (retail's unfilled load-delay nop).
- A literal `*(u32 *)0x1F800004 = c;` gives `lui at; sw`; a split `lui` / `lbu` or a `lui` in a delay slot needs an
  `extern u8 D_1F80xxxx;` symbol (a cast address is one insn ASPSX expands and cannot be scheduled apart).
- Prim fill loops with two induction registers: two source pointers (`q` for the field stores, `p` for addPrim).
- `return;` in a non-void function: the path reaching the epilogue with garbage v0.
- Timed-move setup: inline `Set(a, x, y, z, s16 n) { H40 = n; H48 = (x << k) / n; ...; H4A = (y << k) / H40; }`;
  a division by a just-stored field gives `li; div` plus re-reads.
- `gy - (ay + K)` kept as `addiu; subu`: separate locals; `m = x & 0xFFF; r = (s16)m;` keeps the copy.
- Dead-store survival needs another memory access between the two stores (`H50 = 0; a[7]++; H50 = -0x1C;`).
- First `if` tests a local, the second memory (`x = a[0x29]; if (x == 0) ...; if (a[0x29] == 0) ...`) for a branch
  that lands past a reload. Sign extension at a join: `s32 k; k = (s16)f1(a); else k = (s16)f2(a);`.
- Loop accumulators initialised among hoisted invariants are products in the source (`i * d / 8`).
- `__asm__ volatile("" : : "r"(a));` raises a pseudo's priority without code (a hack form); a parameter copy halves
  its live length; spill slots follow declaration order.
- An inline parameter typed `u8` stops cse reusing its constant for SImode uses; a 4-byte `{u8,u8,s16}` struct is
  BLKmode (stack, reloaded after calls); an unused `s32 unused[2];` declared first enlarges the frame.
Pitfalls: the Round 19 one: a one-line `static inline T f(void) { ... }` right above a definition makes sync_src drop
the definition and re-add its INCLUDE_ASM (round 38's a05 / a06: 7 commits did not link; fixed by splitting the
helpers over lines). A leftover unused scratch extern adds a needless alias line. a0e func_80111FD8 is hand-written
GTE (an `// ASM by design` candidate).

## Round 39 forms (2026-12-23)

Three Fable agents, 37 functions (~55 KB, many 0x500-0xF20), 88.9 %. Recipes:
- `nearcopy.py PROGS --ratio 0.5 --near` gives usable templates up to ~110 words off (4 matches); trim the draft's
  header (foreign externs fail the install).
- gcc 2.8 cse: a store through a pointer forgets every pointer-based value but not symbol-addressed globals; a
  retail reload right after an unrelated field store means the stores came first in the source.
- `sh v0,X; lhu v0,X` at a join: the store is written in each arm and cross-jumped later.
- `lhu; sll 16; sra 20` is `(s16)HU(f) >> 4`; `H(b,0x10) = H(a,0x42) * 16` keeps `lh`, `<< 4` gives `lhu`.
- Byte flag ORed across calls: `a[0x29] |= f(...) != 0;` repeated; a u8 local loses the `andi`.
- Countdown on the caller's variable: `while (--n != -1)` in place (an inline parameter folds it).
- A local shared by two switch cases is one multi-block pseudo (later register than block temporaries); an SImode
  `s32 k = 1;` local keeps a constant apart from QImode ones; the same early-exit block written in each `if` stops
  cse across the tests; `switch (t = a[6])` with its own function-level `t` stores the switch value.
- `a[7] += 0xFF` (`addiu 255`); `u8 t = a[7]; a[7] += 0xFF; if (t == 0)` for test-then-decrement.
- 0/1 flag tested later with `move v0,v1` in the delay slot: an `s8` local. `if (Q != 0) { q = Q; ... }` for
  `lw; beqz; move v1,v0`. Odd-size block copy: `__builtin_memcpy(d, D_sym, 0x3B)`; a rodata table copy:
  `typedef struct { u8 *p[10]; } Tbl; Tbl tbl = D_x;`.
- Compare before store to put the store in the delay slot: `s32 c = V < 16; *(s16 *)(m + 0x60) = 0; if (c)`.
- Hidden extra parameters are common (a05 Who's-the-Liar sequences take `(u8 *a, s32 scenario)`).
- regswap at 120 s closed three near misses of <= 10 words (a `do while (0)` wrap around a temporary, a call result
  through a variable).
Pitfalls: install_c drops a helper only referenced inside a `#define` (expand it); scratch prototypes must equal the
target file's; a scratch declaring a callee whose definition names a later typedef fails ("parse error before *").

## Round 40 forms (2026-12-23)

Three Fable agents, 27 functions (~43 KB), 90.4 % of the bytes. Recipes:
- `do { } while (0)` has three effects: local-alloc's copy propagation stops at the loop notes; refs inside count
  double for global-alloc priority (wrapping a switch that uses `x` five times made `x` outrank `y`); it is a
  scheduling barrier. Retail evidently used do-while(0) macros (clamps, effect emitters).
- Cross-jump of a one-statement tail happens only when the store follows a label; the labelled copy is deleted.
  `label: __asm__ volatile(""); a[0x2B] = 0; break;` keeps the labelled copy as the shared one.
- A switch-compare constant is reused by a case store only with `a[6]++`, not `a[6] = 1`.
- A block-local pointer crossing a call takes s0 before global allocation: declare it inside the arm that uses it.
- Hidden empty case: an unbalanced compare tree means an extra `case X: break;` (gcc balances by case count).
- In-place accumulation fixes registers (`y = 0x3200; y *= d*d; y -= 0xC80000; y >>= 16; y += base;`).
- Angle wrap: `s16 ang; sv = H(c,8); raw = UH(c,8); if (sv >= 0x800) ang = raw | 0xF000; else ang = raw;`.
- `d <= 0 || d <= 0x80` folds: nest the ifs for `blez; slti; beqz`; `H << 1` gives `lhu`, `* 2` gives `lh`.
- Struct copy from a global + offset: `typedef struct { u8 pad[0x2C]; V v; } G; v = ((G *)D)->v;`.
- Reload a value cse would keep: end the block with `if (c) goto L; {...; return;} do { } while (0); L:`.
- One `ret` variable and one `return ret;` for `j ret; sltiu v0` / `li v0,4` / `move v0,zero` tails; a function
  whose garbage result a caller returns: `s32` with no return statement.
- Pause-menu tabs: per-section `s16 c = layer` locals, `u8 bx = a[0xE]; s32 x = (s8)bx;`, one `u8 *p =
  src_CurrentArea` per section; f_FormatIntegerText is `s32`.
- splat fixes in main: `jtbl_800100D8 // type:jtbl size:0x30` (a table cut at a false D_80010100) and
  `func_80050DE4 // type:func` (split out of the never-returning `main()` func_80050B08). D_8001005C may be another
  cut table. Test types only after the rest of a function matches (scores mislead before).
Candidates for `// ASM by design`: a0e func_80110CA4, a0e func_80111FD8 (hand-written GTE).

## Round 41 forms (2026-12-23)

Three Fable agents (cut by the weekly limit, then relaunched): 19 functions, 90.4 -> 91.5 % of the bytes.
- `do { stmt; } while (0);` around one statement is a scheduling barrier; loads after it are not hoisted above it
  (a04 func_8012BC40 9 -> 2 words, a00 f_HandleA00InteriorSceneEffectActor 14 -> 5).
- `__builtin_abs(x - y)` ties the result to the minuend's register; `t = x - y; if (t < 0) t = -t;` on a reused local
  ties it to the subtrahend.
- An empty `case 2: break;` (or a hidden `case 0: break;`) explains an unbalanced compare tree; put a case with a
  real body first for `beq X,end; j default`.
- Cross-jump compares modes: QImode `a[5] = 6` and SImode `n = 6; a[5] = n;` do not merge.
- 8-byte rodata local initialiser (`lwl/lwr` x2): `typedef struct { u8 v[8]; } T; extern T D_x; T v = D_x;`.
- Matched helpers defined later in a file appear inlined in earlier functions: copy them as multi-line static inlines.
- A `move aN,aM` before an inlined body means the helper writes that parameter (even in a dead branch); a flag-OR
  before those copies is a second inline level; one stack slot shared by every call site means no inline.
- `lw v0; move a1,v0; addiu v0,v0,16; sw v0` is `p = (*(T **)&D_800BF544)++`.
- crd frame time at 30 fps: `h = t / 108000; sprintf(buf, fmt, h % 1000, t / 1800 - h * 60, t / 30 - (t / 1800) * 60)`.
- Dead re-assignments after the last call (`y = u; x = w;`) keep cse copies (`move a1,t1`).
- Scheduler: a load into a single-set pseudo is launched next to its use; one into a multi-set variable keeps source
  order. Comparison operand order is evaluation order (`(s16)py > cy - q`, not `cy - q < py`).
- `(u32)(f() * k) >> 12` for `srl` after a sine multiply; `e = X + 0x40; g = r + e;` stops reassociation.
- install_c pitfall: scratch externs with types other than the target file's are renamed in the outer function only,
  not inside inline helpers (+8 bytes, a link DIFF although ccheck said OK): use the file's exact types and cast.
  `gte_lddqa` / `gte_lddqb0` are defined in main.c, not gte.h (missing macros compile as calls).
- Family "slope platform push" (a0b func_80109ACC, a0c func_8010A138): template for a0b func_8010A6E0 (5 short).
Near misses: /tmp scratches lost with the container; see STATUS 2026-12-23 (6) for the list.

## Round 42 forms (2026-12-23)

Three Fable agents (cut by the 5-hour limit, relaunched): 20 functions, 91.5 -> 92.1 % of the bytes. From now on at
most TWO agents per round (the user's choice, 2026-12-23 20:12 UTC).
- Narrow locals: real `s16` locals instead of `s32` + `(s16)` casts (radial terrain contact 136 -> ~30 words); a raw
  `move` then an op on the source means a narrow destination from an `s32`; a narrow parameter can be reused as a local.
- `lui` of one symbol at each use in a loop: a hoisted address pseudo with no register (loophoist.py life threshold).
- Two `i * K / 80` divisions in one block: which highpart gets HI depends on live length; splitting a statement moves it.
- The scheduler halves priority per register death: `r += 0x20; r *= k;` schedules early, `m = (r + 0x20) * k` late.
- A pointer to a stack vector kept across a loop: `pv = &v;` inside the loop just before its first use.
- GTE `li t2,6; ctc2 t2,$27; li t2,0; ctc2 t2,$28` is one inline asm block clobbering $10.
- `((T *)b)->parts[idx]` gives `addu v0,a1,v0` and stable s-registers where `P(b + idx*4, 0xC0)` does not.
- u8 post-decrement test: `(c = a[6], a[6] = c + 0xFF, c == 0)` with `u8 c`.
- Buffer-room check: `lim &= 0xFFFFFF; if (!((u32)D_800BF544 < lim - 0x8000)) return;`.
- a0b func_801110BC is the template of the wrap-around particle renderers (a04 func_8013AD90 matched from it).
- addPrim written with OT-tag bitfields (`unsigned addr:24; unsigned len:8;`) gives retail's mask hoist and load order.
- A `u16` loop counter stops cse reusing its zero register for a literal 0 argument.
- sched1 moves `p += K` above a call when p already crosses calls.
- install_c pitfalls: `#define Name(a, b) { \` is taken for a definition (put `{ \` on the next line, upper-case
  name); a reported aliases_<prog>.ld change goes in the same commit (a0k 7e98abf did not link alone); scratch
  externs must use the target file's types, also inside inline helpers.
- ccheck scores swing when allocation flips: rank variants by the last line of `--sbs --real`.

## The port's 64-bit build and matched C (2026-12-23)

The wasm build (docs/PORT.md §0.8) has no registers to leak through: a function declared `void` whose caller uses the
result works only because port/wasm/link_ir.py returns the last call's result. Matched C may stay as it is; a value
that retail leaves in `$v0` by another way than a call is lost there and on i386.
Android (docs/PORT.md §0.9): the same C in an SDL2 app; no `memfd_create` before Android 11 (seccomp), no JNI calls from
a switched stack, and the emulator runs without KVM with `ANDROID_I_WANT_MY_TCG=yes`.
Vibration needs `PadInfoMode(0, 2, 0) != 0`: the game never calls PadSetAct for a pad without an extended id. In the
Android launcher, `setSingleLine` on a view that draws its own frame moves the frame off with the scrolled text: `setMaxLines(1)`.

## Round 43 forms (2026-12-24)

Two Fable agents: 14 functions (~20 KB), 92.1 -> 92.8 % of the bytes. Port check after the round: 700 frames to the
title, KUSEG sites only the allowed ones.
- An OT insert written `do { u32 *o = OT; o += *sz; p->tag = *o | K; *o = (u32)p; } while (0);` stops the loop-tail
  increments being hoisted above it (and fixed the s-register of the primitive pointer against its giv).
- Retail reuses function-level locals across loops: a loop variable in the wrong s-register may be an earlier variable.
- A value built in place in an s-register across calls wants a fresh variable used in one basic block only.
- In-place signed divide by a power of two (`bgez; addu; sra`) is explicit: `if (i < 0) i += 0xFFFFF; i >>= 20;`.
- `slt` between a pointer giv and `base + N` with no entry test: an index loop (`b[i].field`), not a pointer loop.
- `lui; addiu` rematerialised in a loop: a pointer local (`s32 *p88 = &D_1F800088;`) that got no hard register.
- Fixed-point vector copy then `lhu` of its high half: a union `{ s32 w; struct { u16 lo; s16 hi; } h; }`.
- Splitting one GTE asm macro into two `__asm__` statements lengthens a live range (an s4 / s5 tie flips).
- Unfolded inline argument: retail computing `a0 + 0x58` into a saved register means a caller local `p = a0 + 0x58`.
- Inline-instance locals and block-scope aggregates are reused temp stack slots; a nested-inline struct copy can make
  the frame 8 bytes bigger than the same copy written in the block.
- `case N: a[4]++` (cse-folded, no `li` of its own) vs `a[4] = N+1` (cross-jumped with another arm).
- Same small constant loaded twice: route the second store through an `s32` local assigned early (`two = 2;`).
- `lw v0; beqz v0; move v1,v0` is `if (PW(a,0x14) != 0) { h = PW(a,0x14); ... }`.
- `if (A || B) ok = 1; else ok = 0;` for `bnez A -> li v1,1`; `ok = (A || B)` loads 0 first.
- A store through a register base kills cse's equivalences of the other fields: a re-read of a field just stored
  means another store sat between in source order.
- Division by an `s16` inline parameter or a local set to a constant is `li; div`, not a magic multiply.
- install_c pitfalls: a block-scope prototype of the function being installed in the target file gives "parse error
  before `void'" (replace the INCLUDE_ASM by hand); `gte_MulMatrix0` needs `#include "psyq/gtemac.h"` or it compiles
  as a call; scratch macro bodies are not alias-renamed.

## Round 44 forms (2026-12-24)

Two Fable agents: 15 functions (~17 KB), 92.8 -> 93.2 % of the bytes. Port: 200 frames OK, 6000 frames `--no-kuseg`
with only the allowed sites.
- Struct-member stores (`((ActP *)a)->f2E`, a struct with pad arrays) let loads be scheduled above them where
  `*(u16 *)(a + 0x2E)` does not; this closed the three main terrain-contact siblings. A struct-member access also
  forces a re-read of a fixed-address field that the cast form loads once.
- `or a2,v0,a0` vs `or a2,a0,v0`: combine drops the extension of an `s16` operand and puts the SUBREG first, so
  retail's operand was an `s32`.
- Pad mask association: `D_800E7E68 & ((D_1F800170 | 0xF0) | D_1F800172 | D_1F800174)`.
- A mask in a register (`li a0,-64; and`): assign the constant to a variable in separate case arms.
- abs and cse: `if (x < 0) t = -x; else t = x;` stops cse sharing the sign extension (two-predecessor join);
  `t = x; if (x < 0) t = -x;` lets it share.
- Sum into the subtrahend's variable: `d2 = A; v2 = B; d2 -= v2; v2 = g + d2;` gives `addu v1,a2,v0`.
- 0/1 helper form with a single shared `return 0` blocks jump.c's store-flag conversion; inlined it gives `and`/`sllv`.
- Shared `return 0` label inside the first check: `if (!f(a)) { ret0: return 0; }`, `goto ret0` from the second.
- `(u32)(f() & 0xF) < 3` with if / else stores gives `sltiu; bnez; li v0,1; li v0,2`.
- Hoisted `lw` of a global: load it into a local first. A constant set through a local before loads gets its `li`
  hoisted: keep `{ s32 four = 4; D_1F800253 = four; }` after the loads.
- dbr merges identical first insns of both arms (`w + 0x60` in each arm lands in the delay slot).
- A single `sb` tail is not cross-jumped (two identical insns are needed): write that store in each arm.
- Finding which pass changes an insn: `cc1 -da`, follow the insn uid through .cse / .combine / .sched / .lreg.
- Inlined later-defined helpers: a06 func_8012A2B8 / 8012A384 / 8012A410 / 8012A4B0 / 8012A548; a04 func_8012C9E0 /
  8012CA80 / 8012C8AC.
- install_c pitfalls: a callee defined later with narrow parameters needs `((s32 (*)())f)(...)` (its inserted
  prototype changed a word: ccheck OK, link DIFF); no scratch prototype for a callee called elsewhere with another
  argument count; a helper install_c already renamed (`inl_CA80_92e2`) clashes on a second install: give the helper
  a fresh name in the scratch.

## Round 45 forms (2026-12-24)

Two Fable agents: 15 functions (~16 KB), 93.2 -> 93.7 % of the bytes. Port: 200 frames OK, 6000 frames `--no-kuseg`
with only the allowed sites.
- Re-score old near-miss scratches at the start of a round (/tmp/r45/a/scan.py reads build/queue_<progs>.csv and
  scores the newest scratch of each pending function): it gave two of agent a's three matches.
- `permlines.py --exhaustive` over 4-7 independent stores / loads is the quickest fix for a scheduling tie (source
  order breaks ties; func_8012BC40 matched in 1 s; ~5000 orders take ~110 s).
- A variable reused for two things explains a pointer in an unexpected register (a01 pipe: `k = (s32)&D_800BF870;
  ... k = ((u8 *)k)[1];`).
- A reg-reg copy survives only when its source is a pseudo live across blocks: a stray `move` means the source is a
  function-wide (or reused) variable. `move v0,a0; ... move s0,v0` in a prologue: `u8 *a = arg;`.
- `s32 *d = &D_X;` as a declaration initialiser at the top lets cse share the `lui` with a later `D_X = 0`.
- Stack slots: an address-taken block aggregate moves up one scope when an expression statement runs at its level
  (a for-increment), so it is not reused; retail reusing it means an inner block or a do-while. An unused aggregate
  still gets a slot (a probe for free slots).
- loop.c's move threshold starts at 58 without calls (29 with) and drops by 3 per moved movable (loophoist.py's fixed
  52 / 26 model is off).
- `do { } while (0)` wrappers are phony loops: givs inside are not reduced and priorities change.
- A scalar global load scheduled past a `p[n]` store: declare it as an array (`extern s32 X_a[] __asm__("X");`).
- cse flushes its table after 1000 insns of one extended block: a constant reloaded mid-function marks that point.
- `addu v0,s5,v0` for a pointer array at +0xC0 only from `((T *)b)->parts[i]`.
- Division by a field just set to a constant (`li v0,45; div`, then `lh` re-reads): direct stores, no locals.
- Call-argument loads retail puts before preceding stores: read the argument into a block local before the stores.
- `return` of a tested value: `{ s32 v = a[0xBF] & 1; if (v != 0) return v; }` with a fresh block local.
- Pair-collision dispatchers (nested `switch (x[2])` / `switch (y[2])` over D_1F800183 / D_1F800182) match from the
  asm in retail block order; templates a06 func_8010F870, a05 func_8010D0C4.
- install_c `jtbl: no retail table for $L...`: add `jtbl_ADDR = 0xADDR; // type:jtbl` to config/symbol_addrs_<prog>.txt
  and re-split that program (a05 jtbl_80109150).
- Loop givs: step the struct pointer in the for-increment; `u8 *idx = &TBL[i * 3];` inside the body.
- a0l func_801122B4 is the template of the "move Tomba to point" steps; `nearcopy.py --ratio 0.5 --near` gave usable
  templates for a0l / a0k UI functions.

## Round 46 forms (2026-12-24)

Two Fable agents: 18 functions (~22 KB), 93.7 -> 94.5 % of the bytes. Port: 200 frames OK, 6000 frames `--no-kuseg`
with only the allowed sites.
- Pitfall (broke main's build): a scratch copied from a nearcopy template of another program carried that
  program's whole `extern func_...` block into main.c; sync_src renamed those to main's names and they clashed with
  the definitions ("conflicting types"). ccheck and install_c's build passed; only the split build failed. Keep only
  the externs the function uses.
- A parameter copy (`void f(u8 *arg) { u8 *a = arg;`) blocks jump2's preset conversion of `if (c) X = 3; else X = 1;`
  (REG_EQUIV notes on the stores): retail `beq L1; <store>; j X; li v0,3; L1: j X; li v0,1`.
- A shared store in the delay slot of the `beqz` before an if / else: one store before the `if`, right after the loads.
- `lhu` value / `lh` test with the copy in the `bgez` delay slot: `if (H58 >= 0) v = H58; else v = -H58;` (`s16 v`).
- An unfolded `lui; addiu lo; addiu 0x3C`: a pointer local then `e + 5`.
- nearcopy `--ratio 0.5 --near` templates matched three times after edits (a01 func_8012D9E8 <- a0l func_8010C1D8,
  main f_DrawPackedGouraudQuadStream <- a08 func_8011731C, a04 func_8010E2D0 <- a0b func_8010A6E0).
- Packet-emit macro `do { u32 *o2 = ot + *otz; ...; *o2 = p; p++; } while (0);` fixed an s6 / s7 swap.
- Address-taken scalars are laid out after other addressable locals; an array declared first is laid out first.
- Dead `slt; move` pairs in retail: an unused min computed before the max code.
- One function-wide variable reused for two things forces one register: split it (a04 func_80112B50).
- `s32 *sc1 = &D_1F800080;` declared before calls keeps each `lui` in an s-register across them.
- `if (A && B)` range tests merge into one `sltiu`; nested ifs keep two compares.
- A chain assignment forwards the stored value (`H(0x1A) = (H(0xA) += d) + h;`); two statements re-read it.
- `x += (s8)p[i]` gives `lbu; sll 24; sra 24`; `y = x + (s8)p[i]` gives `lb`.
- Macro parameter names must not equal struct field names used in the macro body.
- Compare shape with registers blanked before permuting statements when registers are shifted globally
  (/tmp/r46/a/sc.py); scan.py can report a worse scratch than the best one of a function.
- cc1 dumps: cpp + `cc1 -quiet -w -funsigned-char -O2 -G0 -dJ -dd -dR` from /opt/oldgcc/gcc-2.8.1-psx.
- main f_DrawPackedUiQuadFrame (blocks the three pause-menu tabs) is decoded in part: STATUS 2026-12-24 (4).

## Round 47 forms (2026-12-24)

Two Fable agents: 3 big functions (~7.6 KB), 94.5 -> 94.8 % of the bytes. Port: 200 frames OK, 6000 frames
`--no-kuseg` with only the allowed sites.
- main f_DrawPackedUiQuadFrame (0x524, it blocked the pause-menu tabs) matched: scratch-struct quad code at 0x1F800000
  wants every field op as its own re-read statement, with the order brute-forced per switch case in a mini function
  (cc1 only); the matching order was "x +=, y +=, u / v decrements, then the copies".
- `do { ot = ...; *p = *ot | tag; *ot = (u32)p; p++; } while (0);` around an OT link stops the `lui %hi(cursor)` hoist.
- v0 / v1 swap between an `lbu; +1; sb` pair and an `li; sh` pair is local-alloc priority: `c = a[6];
  __asm__ volatile(""); k = K; __asm__ volatile(""); H(a,0x4A) = k; c++; a[6] = c;` (closed the clown statue).
- Reload vs `move` of a field read twice is reload_cse, steered by the order of the surrounding stores: enumerate.
- Big state machines from a template: a0d f_UpdateEarthEvilPigSplitActor (0xF0C) from a0a f_UpdateEvilPigRushAttack plus
  the init of a0d f_UpdateEvilPigBattleActor, keeping only the externs it uses.
- Params and constants (REG_EQUIV pseudos) get a doubled live length in global alloc: a user copy of a param takes
  another register. A struct-member load lets a stack store sink into the jal delay slot.
- `bnez x; li A (delay); li B` is `c = (x == 0) ? B : A`; a loop ending `beqz exit; j top` is `while (1) { ...; if (i >=
  N) break; }`; read retail branch targets of inner loops (`--sbs --real`) before trusting the diff.
- Loop threshold with a call fits 29 (not 26); a single `(x << 16)` giv in an outer loop is "not worth while": retail
  `lui K; addu sN,sN,v0` at the increment means two un-hoisted `(s16)x` uses reached the outer loop
  (main f_DrawPauseMenuItemsTab 2 words short on this).
- install_c pitfall: a stale `extern M2C_UNK f;` further down fails with "redeclared as different kind of symbol":
  replace it with a K&R prototype first.
- a0c func_80111E1C / func_80111964: splat says "Handwritten function" (t6-t8, lwc2 / ctc2): `// ASM by design`
  candidates.

## Round 48 forms (2026-12-24)

Two Fable agents: 8 functions (~8 KB), 94.8 -> 95.0 % of the bytes. Port: 200 frames OK, 6000 frames `--no-kuseg`
with only the allowed sites.
- The three pause-menu tabs (main f_DrawPauseMenuStatusTab / EventsTab / ItemsTab) matched once f_DrawPackedUiQuadFrame
  was in. Pitfall: their callees have narrow prototypes in main.c (f_DrawSmallMenuText, f_DrawUiSpriteResource,
  f_DrawPauseMenuEquippedMarker, f_DrawPauseMenuItemEntry, the scroll arrows, func_80037894; f_FormatIntegerText
  returns u8): a scratch matched with K&R declarations links DIFF after install although ccheck and `--no-protos` say
  OK. Declare the real prototypes and call through `#define X ((void (*)())f)`.
- Global-alloc priority is `refs * floor_log2(refs) / live`, refs counted at flow with `loop_depth` per reference:
  `do { } while (0)` wraps raise refs selectively; a loop counter shared by four loops reaches 32 refs and wins s1;
  statements duplicated in both arms add refs and are cross-jumped away later.
- cse follows a taken branch only when a BARRIER sits directly before the target label: `do { goto end; } while (0);`
  right before an else label stops the else arm reusing a constant register (no code emitted).
- `move aN,sM` for a constant argument is post-reload CSE; jump2 treats `move a1,s4` and `li a1,1` as equal through
  REG_EQUAL notes and merges tails that look different.
- `lui` of a scratchpad read in a delay slot: `extern s32 D_1F800080;` (separate `high` insn); the cast literal
  `*(s32 *)0x1F800080` gives an adjacent `lui; lw` pair. Both forms coexist between sibling functions.
- Outer-loop shift giv `y << 16`: reduced only when the inner `(s16)y` uses are not hoisted; the giv increment goes
  next to the biv (`for (; i < 7; y += 0x14, i++)`).
- A spilled address re-materialised as `lui t0; addiu t0`: read the first use through a short-lived second pseudo.
- GTE: inline_c.h `_b` macros keep placeholder words; define local macros with the real command words (`.word
  0x4A180001` rtps, `.word 0x4B68002E` avsz4) when retail fills the nop slots. a0e func_80110CA4 / func_80111FD8 are
  compiled C (matched), not ASM by design; a0c func_80111964 / func_80111E1C likely the same.
- Two loops sharing a variable double its loop-movable savings: one variable per loop (or share it, to get retail's).
- Struct-member stores and scalar derefs do not alias in gcc 2.8 (reordered); cast-style accesses keep source order.
- regs_someone_prefers: a higher-priority pseudo avoids hard registers preferred by lower-priority conflicting
  pseudos (`-dg`, x.i.greg).
- tools/prio.py's variable-name column is sometimes shifted by one row: trust the refs / live / register columns.

## Round 49 forms (2026-12-25)

Five Opus agents (the user's trial against the two-Fable rounds): 7 functions (~5.4 KB), 95.0 -> 95.2 % of the bytes
(round 48, two Fable agents: 8 functions, ~8 KB). One agent (crd + a00 + a01 + a03) matched nothing: its 9 pending
functions are all worked near misses. Port: 200 frames OK, 6000 frames `--no-kuseg` with only the allowed sites.
- An element pointer `T *e = &tbl[idx];` for several field reads, with the index re-read in later tests rather than
  kept in a local, fixed registers shifted by one across a whole function (a06 eye insertion).
- `move` instead of `andi 0xffff` after `X = U(src)`: read the source field again, not the field just stored.
- Unreachable `return K;` before a final `label: return K;` (and `default: return K;`) let gcc cross-jump retail's
  separate `li v0,K` tail: drop them (a08 func_8012DFDC).
- A narrow parameter reassigned in place (`b &= 0xFF` on a `u16` parameter) reproduces retail's `move v1,a1 ... move
  a1,v1` copy and keeps per-call `andi` for a `u8` callee parameter (main func_8007AA38).
- Function-level locals used by a macro expanded several times share one pseudo; declare them in the macro's own
  `{ }` for fresh pseudos.
- Retail loading all source values before a run of stores: the source copied them into block locals first.
- getTPage in its full form (`((2&3)<<7)|((0&3)<<5)|(((ty+y)&0x100)>>4)|...`) gives retail's or-order.
- A prio.py near tie between a constant pseudo and a pointer: `permlines --exhaustive` over the constant's stores can
  flip it (a05 func_80137BDC). A GTE-asm address copy's direction follows the variable the asm uses.
- A mid-function `return 0` block reached by later failures: `goto fail` everywhere, one `fail: return 0;`.
- With `s32 one = 1` live, cse puts `(subreg:QI one)` into a byte store of 1 (retail keeps `li`): unsolved.
- `t = a[7]; t -= 15;` puts the load and the subtraction in one register.
- Making externs volatile kept argument loads before an unrelated scratchpad store (a0c func_8011353C 6 -> 2).
- A bare `nop` at a branch-target label in retail: `__asm__ volatile("nop");` at the start of that block.
- Global alloc places LO_REG-preferring pseudos (mult products) after GR_REGS pseudos of similar priority.
- a0k fog drawers (func_8011562C 44 words, func_80114F1C 50): fog as a macro with block locals and a0k func_8011626C's
  formula; read `D_1F8000C0[1]` / `[0]` directly.
- install_c pitfall: when the installed function takes parameters and a later function declares it in a block as
  `extern void F();`, cast_calls rewrites that to `extern void ((void (*)())F)();` ("parse error before `void'"):
  fix that line by hand and build with `--no-split`. permlines.py does not move lines containing `{ ... }` blocks.

## Round 50 forms (2026-12-25)

Five Opus agents again: 9 functions (~3.7 KB), 95.2 -> 95.3 %. Five of them needed empty / register asm forms (an
exception to the no-register-asm rule, as in round 23); gen_t2.py drops an empty asm and keeps a function with asm
outputs or a register binding interpreted, and the port check stayed clean.
- Missing `move a0,sN` before a call (post-reload CSE deletes it because a0 still holds the parameter):
  `__asm__ volatile("" : : : "$4");` just before the call (a0c func_80117AC8).
- Parameter in a1 with a temporary in a0 (`move a1,a0` at entry): `register u16 *t __asm__("$4");` (a0a
  func_80109AE0). Two saved registers swapped: `register s32 t __asm__("$17") = ...;` (a0b func_801127BC).
- A call-argument load that retail puts before another load: `register s32 h __asm__("$4"); h = H(a, 0x52);` first.
- A loop giv start built in v0 and copied (`addiu v0,X,K; move sN,v0`): `__asm__("" : "=r"(base) : "0"(a + 0x34));`.
- `(subreg:QI one)` (round 49) solved: `__asm__("" : "+r"(one));` at the block start hides one == 1 from cse.
- Retail reloading values after an if that skips a block: `__asm__ volatile("" ::: "memory");` at the join.
- A global load scheduled before earlier pointer stores: write those stores as struct members
  (`((S16F *)((u8 *)p + o))->v = x;`): gcc 2.8 lets a struct-member store and a fixed-address global pass each other.
- abs: `t = __builtin_abs(x); if (t >= K)` gives the single bgez / negu form; in-place sign-extend `v = w << 16; v >>=
  16;` stays in one register.
- A store-guarded early return: `if (cond) store; else return;` in each arm, not a flag.
- A temp with two uses: `C2 = expr; sx = C2;` (not `sx = expr; C2 = sx;`); a shared case tail with a reused
  register: write the case in full and let jump2 cross-jump it. Sum operand order: `h = A - B; h = C + h;`.
- u16 locals are HImode pseudos in gcc 2.8.1 MIPS; the zero_extend becomes `andi` unless combine merges it in-block.
- Inline parameters the body assigns get a copy per call (stops a table index being hoisted); an `s16` flag
  parameter let loop.c hoist like retail (crd func_8018D418 117 -> 6).
- A register shifted by one over a whole function can come from global alloc's first pass skipping a register a
  conflicting pseudo prefers: compute that pseudo's sign extension first. Diagnose with cpp + `cc1 -dg -dl -dc`
  (the `.greg` conflicts / preferences lines, the `.combine` dump).
- permlines `--exhaustive` over constant stores around an element-pointer computation fixed a v1 / a0 choice (a06
  func_80134C0C).
- Pitfalls: an old scratch calling an undefined macro (`ABS`) compiles as `jal ABS` and its score means nothing;
  regswap rewrites can change behaviour (a03 tr26.regswap.c reads a stale ot[4]; "reuse row for col"): check them;
  `do { } while (0)` around statements of a0k's fog macro blows the function up.

## Round 51 forms (2026-12-27)

One Fable agent: 8 functions (~7.6 KB), 95.3 -> 95.6 % (round 50, five Opus agents: 9 functions, ~3.7 KB).
- cse keeps the register that outlives the block: after `if (r == ang)` or a copy `t = d` it substitutes one for the
  other, and the winner is the pseudo whose life leaves the extended basic block and ends later (`make_regs_eqv`).
  Make a variable win with a dead set outside the block: `s32 ang = 0;` at the top (a07 func_80110A30) or `d = 0;`
  after the other's last use (a08 func_8010D334); flow deletes it, no code is added.
- `move a0,v1; ...; addiu a0,a0,K`: `s32 q = ang; __asm__("" : "+r"(q)); f(q + K);` with the dead init above.
- A 16-bit clamp `subu v0,a,b; move t,v0; sll; sra`: `d = t - cur; t = d; d <<= 16; d >>= 16; if (d > max) t = max;`
  (the `(s16)d` cast reads the copy); needs the dead `d = 0;` or a `$2` binding on the copy (main func_8006DCF4).
- `sltu v1,v1,v0` with v1 known zero: `n = 0; if (c) n = (u32)n < a[0x147];`.
- An order-only miss can be a register conflict: sched2 cannot hoist a load past `li v0,1; sb v0` when the load
  also targets v0. Bind the constant where retail has it (`register s32 one __asm__("$3") = 1;`, a05 func_801274F8),
  with permlines `--exhaustive` if needed (a05 func_801316C4: 2 words over all 359 orders unbound).
- local-alloc ties `t = k + m` to the operand dying there; when retail has three registers split it (`m = n << 1;
  t = k + m;`) and bind the one that still ties (a04 func_801129C0: `k` in `$4`). A `(u16)(a + b)` sum in the wrong
  register: `{ register s32 s __asm__("$4"); s = (u16)(dy + hh); ... }` (a08 func_8010CED8).
- Diagnosis: cpp + cc1 `-dj -ds -dc -df -dl -dg -dS` under the file's set-up; read `.cse` and `.sched` for one block
  (a tools/ command that prints one block's insns per pass is the tool idea of this round).
- Pitfall: a scratch prototype that clashes with the target's own earlier declaration makes install_c fail
  ("conflicting types"): drop it.

## Round 52 forms (2026-12-27)

One Fable agent, stopped by the weekly Fable limit after 3 functions (round 51's closest near misses).
- Volatile pointer locals to the globals (`volatile s32 *p = &D_8011C6F0;`) plus a register binding and an empty asm
  copy `__asm__("" : "=r"(h) : "0"(t));` fixed a0c func_8011353C's lui-before-move order.
- Register bindings of three temporaries (`$7`, `$4`, `$6`) fixed a06 func_801402B0's order-only miss.
- One empty `__asm__("");` adds an insn to a pseudo's life, so global alloc ranks the other pseudo (the packet
  pointer) first (main f_DrawAreaTransitionGradientScanlines).

## Round 53 forms (2026-12-28)

Five Opus agents: 11 functions (~15.7 KB), 95.6 -> 96.1 %. Almost all use register bindings or empty asm.
- Global-alloc rank by refs: `__asm__("" : : "r"(x));` adds a ref and no code, raising x in global alloc's order
  (floor_log2(refs) x refs / live length); a second set and test (`hit = f(); if (hit)`) does the same (a0k
  func_80114F1C, a0d func_80109C54, a01 func_80128B08). Put it where it cannot block a delay slot.
- REG_EQUIV halves priority: a pseudo set once to a constant / address or an unmodified parameter gets its live
  length doubled. A local copy (`u8 *a = a0;`) is not equiv and ranks normally (main func_80029F6C).
- Binding a second variable to the same hard register keeps it live, so local-alloc cannot tie an unwanted pseudo
  to it (a0k fog: `p1` and the product both in `$9`). Binding a call's argument register (`register s32 a1r
  __asm__("$5") = ex; f(ez, a1r);`) fixes which argument chain comes first (a07 thrown object).
- When retail spills CSE products while variables stay in saved registers, binding those variables reproduces
  global alloc's choice at once (a05 func_8012A244: 207 -> 0 words).
- Hard-register locals: the scheduler moves them across calls (calls do not end a block); `__asm__("" : : "r"(w));`
  right after the set pins it. A hard-register local that dies in a sign extension is extended in place; an asm
  input after its last use forces a temporary. `(s16)` of a bound variable extends in place: do not bind it.
  Binding a loop counter kills strength reduction.
- Cross-jumped twin blocks (`v = w<<16; v >>= 16; goto calc;`): `__asm__("" : "+r"(v));` between the shifts keeps
  them apart with no code.
- A non-volatile store wanted in a jal delay slot after volatile stores: write it non-volatile behind
  `__asm__ volatile("");`, binding the call's argument registers.
- `__asm__("" : : "r"(dy));` after a compare keeps dy live so the compare takes v0 and the store fills the delay slot
  (a05 func_8011BCB0).
- Sign-extension temporary in the wrong register: reuse a variable assigned right after (`kind = az << 16; sz = kind
  >> 16; kind = sx < sz;`, a01 func_8010D568).
- An inline helper's arguments (global loads too) are evaluated before its body's stores: read the global inside the
  helper when retail loads it after a store (a06 func_80122EA0, main func_80029F6C).
- `do { } while (0)` adds loop notes that act as a scheduling barrier and weight refs: removing one can let a load
  move up (a08 func_8011B510) or swap registers over the whole function (a03 camera).
- gcc 2.8's scheduler does not keep a volatile load in order with non-volatile stores.
- `(H(b,o) & 7) < 3` on an s16 field gives lhu + slti (u16: sltiu); retail's lh came from an s32 passed as `(s16)d`.
- Hard-coded registers inside a GTE asm must not be clobbers if retail's reload uses them; reload picks spill
  registers round-robin, so one reload more or less swaps t0 / t1 after it.
- Diagnosis: cc1 `-dR` (sched2: "ready list", "greater potential hazard") explains sched ties; `.lreg` / `.greg` give
  refs and live lengths. Tool ideas: print the sched2 tie-break for the first differing insn, and each allocno's
  refs / live length / priority.
- Pitfalls: a multi-line `#define F(...) { ...` with code on its first line is read by install_c as a function: put
  the `{` on its own line. Scratch externs must use the program's alias names (`D_1F800020_edd9`).

## Round 54 forms (2026-12-28)

Five Opus agents, one on the Psy-Q library: 18 functions (12 library), 96.1 -> 96.3 %. A library agent pays again
(12 functions against 1-2 per game agent; the game queues are nearly empty).
- Too many loop invariants hoisted: empty `__asm__("");` statements in the loop body count as loop insns, and each
  moved invariant raises move_movables' bar by 3 (main func_8004EB94: nine of them).
- Spill-slot order follows pseudo creation order: an induction expression (`y -= i * 0x14`) instead of a carried
  variable gives a later pseudo and a higher slot. sched1 moves arithmetic across calls: `__asm__("" : "+r"(y) :
  "r"(x));` with x set after the call pins it (main func_80030264).
- An asm in a macro expanded into cross-jumped tails keeps its source line: put `#line 9000` before each use.
- A wrong temporary register for an address lui: keep the hard register busy around the init (`{ register s32 z
  __asm__("$2"); __asm__("" : "=r"(z)); c = (T *)D_X; __asm__("" : : "r"(z)); }`).
- A call delay slot filled from after the call / argument order: bind the argument registers in a block before the
  call, one `__asm__("" : : "r"(a0r), "r"(a1r), "r"(a3r));`, then the store (a05 func_801121AC; reorg stops at an asm).
- `__asm__ volatile("" : : : "memory");` at the top of an else arm stops cse carrying field loads into the arm.
- A global's lui placed after the value as in retail: store through a pointer local set at the top (a08 func_8011B510);
  binding a variable whose register a call argument reuses pins the argument move right after its last use.
- sched1 boosts an insn setting a pseudo with one set (birthing, priority 7f000001 in `-dS`): set the variable twice
  to un-boost it. sched2 ties of equal priority go to the higher INSN_LUID; a reload insn takes its user's position.
- Scratch prototypes of functions the target program never declares change register choice: match with them
  dropped (ccheck's `--no-protos` warning).
- Library: an array-indexed global load `D[i]` is moved above the prologue stores under 2.8.1; `*(D + i)` keeps it
  after them (_SsSeqPlay). libsnd voice manager (`_SsVm*`, note2pitch*) = 2.8.1 `-mno-split-addresses`
  (`gcc-2.8.1-loop2` with loops, nocse when `andi` is redone per use); sequence readers (`_SsCont*`,
  `_SsSetPitchBend`) = 2.7.2. `__asm__("" : "+r"(x))` on an s32 copy plus a callee without prototype gives `andi;
  sltiu`. libsweep's default `--source` includes `t1` and crashes without build/t1match_<prog>.csv: pass `--source
  pt,m2c`. 28 psy-q-decomp libsnd files fail to compile in pzsweep (adsr.c held _SsUtBuildADSR).
- Tool ideas: sonyret `thread` for a branch whose delay slot came from the fall-through (_SsVmVSetUp,
  SpuRGetAllKeysStatus); libsweep skipping a missing t1 source; loophoist simulating `threshold -= 3`.

## Round 55 forms (2026-12-28)

Five Opus agents, two on the library: 28 functions, 96.3 -> 96.7 %. The library is where the bytes are now.
- pzsweep compiles psy-q-decomp at `-DVERSION=40`; this game's library is 4.3 / 4.4: three functions matched as they
  stand at 43 (SsPitchFromNote, _spu_note2pitch, _spu_pitch2note) and VSync needed the `>= 41` path. A `--version`
  option for pzsweep is the tool idea. ccheck's `--flags` goes to cc1: put `#define VERSION` in the scratch.
- New library flag axes: `-fno-rerun-cse-after-loop` (setIntr), `-fsigned-char` (libc2; it overrides cc.py's
  `-funsigned-char`). libpad: early functions 2.7.2, those with a `la` base plus stores 2.8.1 -mno-split-addresses.
- Sony's `x++ > K` on a global keeps a copy of the old value: `old = X; cpy = old; __asm__ volatile("" : "=r"(cpy) :
  "0"(cpy)); X = old + 1;` and compare cpy (CD_sync, CD_datasync). gcc 2.7.2 rejects `"+r"`: use `"=r"(x) : "0"(x)`.
  A volatile asm is a full barrier for 2.7.2's scheduler.
- tools/sonyret.py `thread` (`// RETURN sony thread`) now threads branches gcc's reorg predicts taken (bne, bgez,
  bgtz) whose slot came from the fall-through, works on 2.7.2's single-return code, and handles reorg's redundant
  slot insns; `__asm__("#sony taken OP");` at file scope adds OP (SpuRGetAllKeysStatus: bltz).
- Narrow parameter extended in place: declare it s32 and write `x = (s8)x;` first (Snd_SetPlayMode).
- Reload inheritance stops only at labels and calls: retail reloading a spilled local after a test means an if / else
  with duplicated tails that jump2 merges after reload (a0c func_80111964, 219 -> 150 words).
- A spurious strength-reduced base (`s1 = p + 0x24`): one `__asm__("" : "+r"(p));` after the last increment stops p
  being a biv; check with `--flags='-O2 -G0 -funsigned-char -fno-strength-reduce'`.
- `a = b = v` stores the inner target first. The greg dump's ";; N regs to allocate:" line is global alloc's order;
  priorities are floor_log2(n) x n / L from the lreg lines.
- Try the plain compare form first (`if (SH(a, 0x32) > D_1F800162)`): it fixed a load order bindings could not.
- A scalar global load floats above struct-member stores; raw cast stores keep it after them. Read a global the
  second time through `*(u32 *volatile *)&D` to defeat cse across OT links. ~50 empty asms at a big loop's top keep
  low-savings invariants inside.
- install_lib drops whole-line `//` comments (the `// Source:` credit: add it back) and file-scope asms the function
  does not name (install such files by hand).

## Round 56 forms (2026-12-28)

Five Opus agents (four on the library, ~90 tool calls each): 12 functions, 96.7 -> 96.9 %.
- A product in the wrong temporary (`mflo t1` for t0) is often a pseudo global alloc put in LO that reload moved:
  `__asm__("" : "+r"(p2));` keeps it out of LO, then bind it (`register s32 q __asm__("$8"); q = p2;`, main
  func_8006E464). Diagnose with cc1 `-dl -dg`: "Need N reg of class", "Spilling reg R", "Register P now in R".
- install_c pitfall: a scratch extern clashing with a struct-typed declaration in main.c fails ("incompatible types
  in assignment" at main.c:9000): rename it `NAME_xxxx` and add the alias line by hand.
- libcd ReadAttr (4.4: waits on `done` with a VSync timeout of 120, unlike psyz / psy-q-decomp's 4.0): a base
  register at `&D+0x28` with `addiu -40` comes from a block-scoped `volatile CdRd *p = &D; p->done = 0;` (regswap's
  ptrlocal). Out-of-line blocks follow an unconditional jump: put a `timeout:` label inside the switch before `case 0`.
- Under `// AS gnu` GNU as fills the delay slots: where retail leaves one empty, `__asm__ volatile(".set
  noreorder\n.set reorder");` between the store and the jump stops the swap. A return value computed before the
  restores: `s32 ret = f() > 0; __asm__ volatile("" : "=r"(ret) : "0"(ret)); return ret;`.
- A "2.8.1 near miss with only delay-slot differences" can simply be 2.7.2 + `// AS gnu` (libpad func_800867CC).
  libcard is 2.7.2 + GNU as (`_card_format` loop4). libgpu `_dws` / `_drs` / `_addque2` / `_exeque` =
  gcc-2.8.1-nocse `-mno-split-addresses` + GNU as (`_exeque` loop2). A field reached as `anchor-8` then `+8`:
  `((volatile GEnvT *)&g_GpuType)->busy = 0;`.
- reload_cse deletes `move a0,sN` only on a fall-through from the prologue: where a call's move survives shows retail's
  block layout before cross-jumping.
- libsnd `-1` byte stores hoisted as `li t2,-1` want `-fsigned-char`. `x = *p++ << 16 | *p++ << 8 | *p++;` reads one
  byte three times under 2.8.1: three statements. gcc 2.7.2 can leave a frame with no saves after loops (`vars= N`).
- Tool ideas: an `// AS gnu-aspsxdiv` set-up (GNU as macro expansion with ASPSX's `div; bnez; nop; break 7`) for
  _SsGetMetaEvent and ratan2; pzsweep `--near-any-size` (other-length near misses: SsSetTableSize, _SsVmKeyOnNow,
  _SsSetControlChange) and `--version`; pzsweep `--files` takes paths relative to the source root (`gpu`, not `libgpu`).

## Round 57 forms (2026-12-28)

Five Opus agents (four library, ~60 tool calls each): 15 functions, 96.9 -> 97.2 %.
- gcc 2.7.2 frame with no saves after loops: combine folds the first exit test `i < n` (i known 0) and leaves the slt
  pseudo's refs, which get a stack slot. Write loops as `i = 0; if (n > 0) do { ... } while (++i < n);`
  (SsSetTableSize). Retail's `move t1,a1; sh a1,D`: int parameters stored first, then converted into short locals.
- psy-q-decomp `.i` files as scratches: drop the `typedef ... u8 / s16 ...` lines. install_lib's relocation rename
  can leave `_svm_*` names on a re-run: sed them to the `D_` names by hand (map in STATUS round 57 / the agent notes:
  _svm_cur D_80105CF8, _svm_voice D_801054C8, _ss_score D_80104C30, ...). 4.4's SpuVoice is 0x38 bytes (`s16 unk36`).
- Nested `do { } while (0)` wraps add loop depth to a pseudo's ref weight: four of them lifted objid above obj in
  get_tmd_addr. A value in a branch slot after a call: `int d = f(); obj = tmd->obj; if (d == 2)`.
- libgpu queue: `extern volatile QItem g_GpuOperationQueue[]` keeps arg / func / index stores in order; the saved
  mask is not volatile; `volatile s32 *row = &D[idx * 24]; row[i] = param[i];`. `_exeque` calls
  `que[i].func(que[i].param, que[i].arg)` directly (a function-pointer local loads it first).
- libcd: stores off the struct base while loads use hoisted field addresses: a function-scope `T *ip = (T *)&g;` for
  the stores; a block anchored on a field: take the base from a field pointer (`q = (T *)((u8 *)a - 0x20)`). 4.4's
  cb_read / cd_read_retry / CD_newmedia differ from psy-q-decomp's 4.0; psyz iso9660.c is closer for CD_newmedia.
- libpad: the SIO block as a pointer to a struct of volatile members lets the global-pointer loads move above the
  register stores under 2.7.2 (casts block it). `volatile u8` read into s32 gives lbu + andi and copies an empty
  loop's exit test ahead. Cross-jump direction: write each copy of a call in full, end cases with `break`, one return
  after the switch (func_80089194).
- A split-address `la` sharing its lui with a `%lo` load is placed by cc1 right after the lui, ahead of a volatile asm
  written before it; a `register ... __asm__("$2")` local that no asm uses is not a binding.

## Round 58 forms (2026-12-28)

Four Opus library agents (~50 tool calls each): 3 functions, 97.2 -> 97.3 %.
- gcc 2.7.2: a call's constant arguments come before a saved-register `la` only if the pointer local is not set before
  the call: pass the global to that call and assign the local after it (CD_newmedia). libcd ISO code needs `signed
  char` for path / name bytes: `#define char signed char` after the `u_char` typedef.
- libsnd: try gcc-2.7.2-psx + AS gnu with the psy-q-decomp source as written (repeated array indexing) before the
  2.8.1 set-ups (_SsVmSelectToneAndVag). A field retail reads with lbu only to store a byte: declare its low byte as a
  u8 field (2.7.2 keeps lhu through a cast). If 2.8.1 moves the prologue `sw`s into a global load's delay slot and
  retail does not, the compiler is 2.7.2.
- libgpu PutDispEnv is the table-driven 4.4+ version (width classes, `D_800A5A9C` multipliers, `D_800A5A74` ranges):
  write it from the asm; `?:` for the screen.w scaling gives retail's length.
- `tools/ptsrc.py` has no command line: `python3 -c "import ptsrc; ptsrc.cut(NAME)"` from tools/ (`[0]` is the source).

## Round 59 forms (2026-12-28)

Two Fable agents (~150 tool calls each): 9 functions, ~5 KB, 97.3 -> 97.5 %.
- Re-score library near misses under every set-up before hand work: func_800892A4 (11 words under 2.7.2) matched
  unchanged under gcc-2.8.1-nocse `-mno-split-addresses` (/tmp/r59/b/allset.sh: 6 compilers x 4 flag sets, ~40 s;
  tool idea `ccheck --all-setups`).
- 2.7.2 vs 2.8.1 in a switch: only 2.8.1 fills a `beqz` slot with its target's first insn and shares a case constant
  with a store in the case body.
- 2.7.2 reloads a byte field it just tested when a QI store through the same pointer came between (cse drops all
  memory): `i = p[0x44]; p[0x45]++; if (i != 0xFF) buf[p[0x44]] = r;`. A volatile read swaps v0 / v1 instead.
- Shared return tails under 2.7.2: `return c ? x : K;` keeps the earlier case's tail (func_80088DCC, after 50 if /
  return variants failed). The last plain `return 0;` after an explicit `ret0:` label becomes the shared block: make
  later ones `goto ret0;`.
- Under `// AS gnu`, a `li` in a branch slot right after a load-delay nop was set before the test in C.
- trapIntr (2.8.1-nocse): loop invariants hoist in order of appearance; `one = 1; h = env->handlers;` at the top of the
  outer loop orders `li s3,1` before `addiu s4,s1,4`.
- Game: a temporary reused in another basic block is a global-alloc pseudo and gets its register after block-local ones
  (sharing two temporaries fixed a08 func_80116F70); conversely give each loop its own block-scoped temporary (main
  Rebuild). An `i++` at the top of the retail loop body goes in the body, not the `for` increment. `acc2 = acc + e;
  G = acc2;` splits a long pseudo (3-address arithmetic is not tied by local-alloc).
- gcc 2.8.1's schedulers treat a struct-member store through a varying address and a scalar global as independent;
  the cast form `*(s16 *)((u8 *)p + o)` is not struct-flagged and keeps source order.
- regswap's `do { } while (0)` wraps are scheduler barriers: re-test results with the wraps removed.
- Open tool ideas: old-gas div order (`div; bnez; nop; break 7`) under `// AS gnu` (ratan2, _spu_FsetRXXa); sonyret
  `thread` for a branch around the return (ratan2); a post-sched1 insn-order dump (/tmp/r59/a/s1.py).

## Round 60 forms (2026-12-28)

Two Fable agents (~150 tool calls each): 4 library functions, ~3 KB, 97.5 -> 97.6 %.
- Old-gas div order (`div; bnez; nop; break 7; li at,-1; bne; lui at,0x8000; bne; nop; break 6; mflo`) under
  `// AS gnu` needs no tool change: a file-scope `__asm__` that redefines the `div` / `divu` / `rem` / `remu` macros
  (copy the block of src/main/psyq/libsnd/_SsGetMetaEvent.c). install_lib.py drops file-scope asm: install such files
  by hand. Should unblock ratan2, _spu_FsetRXXa, _SsSndTempo, _SsSndCrescendo, _SsInitSoundSeq, SsUtKeyOnV.
- The 2.7.2 unused frame slot is a dead pseudo left by a 3-insn combine (lreg dump: used in one insn, no hard reg):
  compute the address into a pointer local that is assigned again later (`q = &D[i]; n = *q;`, _padInitSioMode), or
  read the `u_char` twin of a signed-char compare through `*(volatile u_char *)p` (CdSearchFile).
- An empty slot after an early return (`beq; move v0,zero / j end; nop`): an `__asm__ volatile("");` at the branch
  target after its first store stops reorg filling the branch slot early (CdSearchFile).
- Static library functions can hide behind `func_` names (_SsStart = func_80090750): `#define` the source name.
- psy-q-decomp headers have CRLF line ends: strip `\r` before preprocessing them outside pzsweep.
- Other old gcc builds (2.7.2-cdk, 2.7.2.3, 2.8.0) do not explain the library: all score worse.
- Game (a0c func_80111E1C): a parameter register reused for a later loop pointer means the source reuses the parameter
  variable as the pointer; sched1 normalises statement order inside a block (only dependences move insns);
  local-alloc ranks tied quantities (sum the chain's refs by hand: prio.py is misleading there); an insn that kills a
  register is scheduled at once (a `k*16` lands before its first user wherever it is written); write `K*16+16`, not
  `(K+1)*16` (cse kills the biv); fold reassociates constants inside one expression: split into temporaries; an
  unused `s32 pad[8];` local makes a 32-byte frame hole. cc1 dump of one function: /tmp/r60/a/ldump.py.

## Round 61 forms (2026-12-28)

Two Fable agents (~150 tool calls each): 13 library functions, ~8.5 KB, 97.6 -> 97.9 %.
- New compilers (tools/setup_native.sh): scan_loop's threshold is `(call ? 1 : 2) * (1 + n_non_fixed_regs)`; Sony's
  library compiler acts as if more registers were non-fixed. `// CC gcc-2.8.1-fp` / `gcc-2.8.1-nocse-fp` (0xDC892 =
  0x21) and `gcc-2.7.2-fp` (0xC6C7B = 0x26). All 710 matched library files still match under 0x26 on all three, so
  they may replace the loop2 / loop4 variants; _SsVmAlloc (nocse-fp, -fsigned-char) and _SsVmInit (2.8.1-fp) match
  only with them. Re-score library near misses that hoist an invariant retail keeps inside, or the reverse.
- New flag axis `-fno-schedule-insns` (sched1 off, sched2 on): PutDispEnv is gcc-2.8.1-nocse -mno-split-addresses
  -fno-schedule-insns + AS gnu. With sched1 off write the source in retail's insn order (operands into locals first,
  products split from sums); a call through a pointer loads the function first: push the argument through
  `__asm__ volatile("" : "=r"(x) : "0"(x));` for the argument-first order.
- Score every variant under every set-up: ratan2 and _spu_FsetRXXa were stuck at 2 words under 2.7.2 and matched under
  2.8.1. psy-q-decomp VERSION 43 libsnd fits with SpuVoice padded to 0x38 and -fsigned-char.
- `__asm__("" : : "r"(p));` adds a reference (raises global-alloc priority with no code; fixed s1 / s2 swaps under 2.7.2
  and 2.8.1). Keep v0 busy around a load that retail puts in v1: `register s32 z __asm__("$2"); __asm__("" : "=r"(z));
  ... __asm__("" : : "r"(z));`. A product into a temporary instead of the sum's saved register: bind it to `$2`.
- An `if` without `else` lets cse carry a field load past the join: write `x + (c ? a : b)` where retail reloads.
- gcc 2.7.2 merges the first `return K` with the last identical one: make the last different RTL (`r = -3; goto ret;`).
  `ret0a: __asm__ volatile(""); ret0: return 0;` keeps `move v0,zero` out of the slots of branches to ret0a only.
- Early `return 0` as `beqz a0,ret; move v0,zero` (2.8.1-nocse): `register long r0 __asm__("$2"); if (dy == 0) { r0 = 0;
  if (dx == 0) return r0; }` (ratan2, under `#ifdef MIPSEL` so the port compiles plain C).
- lh then lhu of one field without cse (2.7.2): read the unsigned twin through `*(volatile unsigned short *)&f`.
  Final global stores before the restores (2.8.1): an empty `__asm__ volatile("");` before the closing brace.
- Library strings are `extern char D_xxxx[]`, never literals (a literal lands in the file's own rodata). File-static
  psy-q-decomp arrays have no symbol: use the retail address (`extern long D_80105DC0[];`).
- libetc main func_800861E0 / boot func_8001872C are 8 bytes of data in .text; SysDeqIntRP.s hides func_80087410
  (needs a main.yaml split).
- Tool ideas: `-fno-schedule-insns` in libsweep / libnear / pzsweep and an all-set-ups score; a sonyret thread rule per
  branch for a `beq` whose target is the `j ret; li v0,K` block (boot func_800123B0).

## Round 62 forms (2026-12-28)

Two Fable agents (one cut by the 5-hour limit): 8 library functions, ~5.6 KB, 97.9 -> 98.1 %.
- Opaque tied copy: `__asm__("" : "=r"(copy) : "0"(orig));` makes a second pseudo that cse and local / global alloc
  cannot merge (only a `move`): retail keeping a parameter in its register for some uses and a copy for others
  (_SsContNrpn2). With `"0"(&GLOBAL.field)` it keeps `la reg` for two stores where 2.7.2 folds the constant pointer
  (_SsVmPBVoice); an extra `"r"(t)` input orders a load before it. Bind the copy with `register short x __asm__("$6");`
  when it must sit in one register (_SsSndTempo).
- An empty asm reading `$4` after a call ends a0's life where Sony's delay-slot liveness follows both branch arms
  (func_800876A0). Single exit through a v0 variable plus inverted flag tests lets jump's if-conversion and
  cross-jumping give Sony's threaded returns without a sonyret rule (boot func_800123B0).
- gcc 2.7.2 global alloc is directional: a pseudo respects another's preferred register only if born while that one
  was live (prio.py does not model it). Signed magic division: 2.7.2 `mult; sra sign; mfhi; addu`, 2.8.1 `mult; mfhi;
  addu; sra; sra sign`.
- `*(array + i)` under 2.8.1 -mno-split-addresses gives the symbol its own `la`, hoisted and strength-reduced into a
  walking pointer (_SsVmFlush). An unsigned 16-bit value used with no `andi` / `sll 16`: copy it once into an int-wide
  local (SsUtKeyOnV).
- Psy-Q 4.4 vs psy-q-decomp VERSION 43: _SsVabOpenHeadWithMode clears D_80105CF0 after the magic and rounds `(size +
  63) & ~63`; SsUtKeyOnV stores `_svm_voice[v].unk36 = _svm_cur.volume` before _SsVmDoAllocate.
- An empty asm as the first statement of an `else if` arm keeps the branch slot's nop. Raising strength_reduce's
  threshold (0xE1595) changes nothing: the -fp scan_loop patch is enough. psy-q-decomp seqread.c does not compile
  against our SeqStruct: rewrite those bodies with our field names.

## Round 63 forms (2026-12-29)

Two Fable agents (~150 tool calls each): 6 library functions, ~12.2 KB, 98.1 -> 98.5 %.
- libcd CD_cw and StCdInterrupt are gcc 2.8.1, not 2.7.2: byte loops kept as `addu v0,s0,a0` with an index compare
  (2.7.2 strength-reduces them to a pointer compare). Score every psx_tomba / psy-q-decomp cut under the 2.8.1 set-ups
  before tuning under 2.7.2 (StCdInterrupt: 465 words under 2.7.2, 11 under 2.8.1-nocse, no source change).
- `func_` library targets can be psx_tomba functions under their own names (boot func_800163F4 = unpack_packet): cut
  with `ptsrc.cut('unpack_packet')`, rename, score. Psy-Q 4.4 unpack_packet takes each mode twice (`case X: case X |
  0x20000:`). Tool idea: libsweep / pzsweep matching by size and score, not by name.
- Tables that are rows of one array: declare one 2-D array (`extern s32 D_800AC100[3][0x40]`) and read `*(T[row] +
  i)`: cse derives the second row's address from the first as retail does. A table used once in a loop is hoisted
  only by the -fp compilers; write `*(T + i)` so the `la` is its own insn.
- `__asm__("" : : : "memory");` makes cse forget memory: a field is reloaded with no store between (with an int
  temporary, `t = q[5]; x == t >> 7` gives `lbu; sra 7`; `(u8) >> 7` and volatile give `srl`).
- gcc 2.7.2 keeps the surviving `v0 = 0; j end` block where the code falls into it: write the bare exits as `goto
  ret0;` to the `return 0;` placed where retail has the lone block. A pointer local reused across blocks goes to
  global alloc: give each case its own local.
- The loop threshold Sony used looks far higher than the -fp variants for loops without calls: the same cc1 byte at
  0x65-0x67 (2.8.1) / 0x66-0x6A (2.7.2) reproduces _SsVmSetVol's hoists, but 9 of 726 matched files fail at 0x68
  (/tmp/r63/a/thchk.txt), and loops with calls want something else. Test compilers x272-*, x281psx-*, x281nocse-* in
  /opt/oldgcc (scratch only, /tmp/r63/a/mkcc.sh), not in setup_native.sh.
- libsnd looks like a hybrid: 2.8.1's combine, parameter copies and delay-slot liveness with 2.7.2-like prologue save
  placement (inferred from _SsVmSetVol, not confirmed). A stack-passed u16 parameter tested and reassigned: `int pan =
  pan_;` under 2.8.1. `(T *)(idx * 2 + (int)base)` puts the index first in `addu`. `la a0,SYM; bnez` means the constant
  arm is the `else` in the source. Score 2.8.1 with retail's offset symbol (`D_80105D40[arg]`), not `_spu_RQ[arg - K]`.
- install_lib.py can say NO MATCH for a ccheck-OK scratch with an `#ifdef` block and a typedef before the function:
  write the file by hand with `nearcopy.fix_names(text, prog)` (callee `D_<addr>` -> `func_<addr>`).
- Not functions: libetc func_800861BC / boot func_80018708 need a yaml split (as SysDeqIntRP); libgte func_80083FF0 is
  8 bytes of data.

## Round 64 forms (2026-12-29)

Two Fable agents (~150 tool calls each): 7 library functions, ~10.7 KB, 98.5 -> 98.9 %.
- "2.7.2 prologue with 2.8.1 code" is plain 2.8.1: `ARRAY[i]` gives `(plus (symbol_ref) (reg))`, which sched sees as
  independent of the stack saves (they sink below the load). Reg-first keeps them above, as retail: `{ int off = i *
  4; p = *(T **)((char *)ARRAY + off); }` under -mno-split-addresses (_SsVmSetVol, _SsInitSoundSeq, _SsGetSeqData).
- cse drops in-struct memory on any struct store at a varying address (QI stores drop everything); a post-increment's
  store is queued to the end of its statement. Where retail reloads `p->ptr`, give each `*p->ptr++` its own statement:
  `t1 = *p->ptr++; t2 = *p->ptr++; p->x = t2 | (t1 << 8);`. 2.8.1 miscompiles several `*p->ptr++` in one expression.
- 2.7.2 reorg cannot fill a slot from the target when the fall-through starts with a conditional branch; 2.8.1 can:
  redo such 2.7.2 near misses under 2.8.1. `register T *p __asm__("$4")` on a local copy gives retail's `move t1,a0`.
  Reference-only asm takes at most 10 operands and is a scheduling barrier: put it at the start or end of an arm.
  gcc 2.7.2 volatile counter: `x += 1`, not `x++` (re-read).
- A state machine with `li v0,-1` before every compare (constants not hoisted) is a `goto top;` loop, not do / while.
  `switch (r) {...} r = N;`: reorg steals `r = N` into each `j end` slot; write `r = N; break;` per case when the
  stolen copy lands wrong. Globals with their own `lui at` under -mno-split-addresses are separate symbols.
- libc2 prnt is 4.3BSD `_doprnt` (`u_char *fmt`, output code inside the switch before `case '\0'`); `isascii` as
  `(v = (c), v = (unsigned)v <= 0177)` with one int per call site gives retail's `lbu; sltiu 128`. Psy-Q 4.4 va_arg
  loads before stepping: `#define va_arg(AP, T) (*((T *)(AP))++)`.
- Sony's compiler gives a small struct copy v0 / v1 / a0 (2.8.1 takes free t registers): one `__asm__` with "=m"
  outputs, a `register T *src __asm__("$5")` source and clobbers "$2","$3","$4".
- A global's `lui` is emitted when the destination is expanded, before the right-hand side (unless it is a call); the
  surviving `lui` of a block is the first emitted. Insn order after combine / sched / sched2 from the cc1 dumps:
  /tmp/r64/b/ord.sh (tool idea: tools/schedorder.py FILE FUNC --match REGEX).
- install_lib.py says NO MATCH for some ccheck-OK scratches (flattened header, `#ifdef`): hand-install with
  `nearcopy.fix_names(text, prog)[0]` and /tmp/r62/a/hinst.sh. include/pt is git-ignored: committed files cannot
  include pt/common.h.
- A higher scan_loop byte (0x65 / 0x66 on 2.8.1) matches _SsVmSetVol only: not adopted until the all-files check passes.

## Round 65 forms (2026-12-29)

Two Fable agents plus the coordinator: 7 functions, ~6.9 KB, 98.9 -> 99.1 %.
- New per-file library compilers (tools/setup_native.sh): `// CC gcc-2.8.1-fp66` (scan_loop byte 0x66: loops without
  calls hoist more, _SsVmSetVol), `gcc-2.8.1-nocse-fp-scr` (local-alloc rewrites a SCRATCH operand in place as gcc
  2.7.2 did; stock 2.8.1 spills hi and re-allocates each highpart pseudo to a GR register: retail's `mfhi t0` instead
  of `mfhi v1`, _SsVmSetSeqVol), `gcc-2.8.1-nocse-scr-nop` (no-op moves kept through sched2: a dead `a2 = a2` argument
  move takes the slot next to a call, _SsGetSeqData). Every matched 2.8.1 library file also matches under -scr; -nop
  breaks 5. /tmp/r65/a/mkscr.py and mknop.py make more twins.
- Hard-register variables: `register s32 d __asm__("$6")` puts a value in an argument register with no move;
  `register u8 d8 __asm__("$6"); d8 = *p++; d = d8;` keeps `lbu; andi 0xff`. `__asm__("" : "=r"(x) : "0"(x));`
  makes x's nonzero bits unknown, so a later `& 0xFF` / `(u16)` is kept. A reference asm naming a variable eight times
  raises its refs enough to swap allocation order.
- A K&R definition (`unsigned char arg2;`) gives retail's parameter copy without an asm. One temporary per case lets
  combine drop adds whose low byte is known zero.
- `MEMBER`-style struct reads (`((SA *)a)->f80`) are independent of a scalar-global store for the schedulers; the cast
  form is not (a06 func_8010CE50). sched1 "birthing": an insn whose destination pseudo is set once and live sinks to its
  first use; multi-set destinations stay in source order. Ties go by insn order; the `lui` order after sched2 is the
  order after sched1.
- `__asm__("" : "=r"(y) : "0"(r) : "memory");` is an opaque copy sched1 cannot sink past the next load (a08).
  `__asm__("" : : "m"(GLOBAL));` emits only the global's `lui`, raises its priority and pins it: it orders `lui`s
  (a03). For a table go through a pointer reset afterwards: `{ s32 *pb = (s32 *)T; __asm__("" : : "m"(*pb)); pb = 0; }`.
  Two `"m"` operands of one global materialise an `addiu`. A second C name for a symbol (`__asm__("X")`) is not cse'd.
- Narrow locals stay HImode pseudos: `u16 r = lo;` stays a real `move` reorg can put in a slot. Block-scope temporaries
  in two arms that should cross-jump lose the merged tail: use function-scope ones.
- Tool ideas: /tmp/r65/b/ordn.sh (insn order after combine / sched / sched2), /tmp/r65/b/rescore.sh PROG NAME (every old
  scratch of a function, in parallel); a `tools/schedorder.py` with the ready-list trace of one block.

## Round 66 forms (2026-12-29)

Two Fable agents: 1 function (a00 f_ResolveActorPairType3Contact), 99.1 -> 99.2 %.
- `sll; sra` on a saved register is `(s16)var` of an `s32` variable: keep locals int and cast at the uses (only true
  16-bit values s16); the join's v0 / v1 / a0 / a1 then come out without register binding.
- `bh = py + bh` expands as `(plus bh py)`; `{ s32 t = bh; bh = py + t; }` gives `addu a0,a1,a0` (cse folds the dead
  copy). `h = bh;` (s16 from s32) then a change of `bh` leaves a real `move`. A pseudo set twice in a block is not
  block-local to local-alloc (no tie to its operands).
- `__asm__ volatile("");` first in a `return 0` arm stops reorg taking `move v0,zero` into the slot; the slot gets the
  target's first insn. An empty asm is one insn with no refs: it lengthens every live pseudo's life and lowers its
  global-alloc priority ("life padding"); `__asm__("" : : "r"(h), "r"(h));` adds two refs in one insn. Ties within 1 %
  move with every hack: count refs / life from prio.py (its name column can be shifted: go by hard register).
- A store through a bare `*(u32 *)p` makes cse forget every global (the next one is reloaded); stores at `p + off` do
  not, and the stored value is forwarded into the next `| K` (OT link chains).
- A hoisted compare nobody reads (`sltiu sN` in a preheader) is an `if` whose arms became identical only after reload
  (`if (a < 0x40) x += t; else x += t;`, _SsContDataEntry); arms equal in the source vanish before the loop pass.
- loop.c with a call: threshold 29 minus 3 per movable already moved; a movable needs `T x savings x life >= loop
  insns`, so insn order decides which of two equal tests is hoisted (loophoist.py lacks the -3 per move: its bounds can
  contradict). `i[arr]` gives `addu idx,base` (index first). `u16 x = p[n]` tested as `(s16)x > 0` gives one `lh` +
  `lhu` pair. gcc 2.8.1 emits divide checks at output time: an arm with a `div` is one basic block for local-alloc.
- `s32 r; __asm__("" : "=r"(r) : "0"(lo));`: an opaque SImode copy (`(u16)r` keeps its `andi`, `return r` is a move);
  it also blocks reorg moving the copy into a later slot.
- Rank short scratches by ccheck's `score N`, not raw words (/tmp/r66/b/top.sh PROG FUNC N files...).

### Round 67 forms

- Duplicated arms as a block boundary: `if (t < 0) { X } else { X' }` (X' the same code under other locals) is merged by
  the post-reload cross-jump with no residue; the pseudos live across it go to global-alloc (retail's `lui t0` / `lh a1`
  in an arm local-alloc fills with v0..a1). Use a sign test (cse learns nothing). Asm statements inside the arms stop
  the cross-jump: put them before the split.
- Clobber-only empty asm `__asm__("" : : "r"(x) : "$2");` makes v0 conflict with everything live there, emits nothing.
- One function-scope temporary for several swaps gives one register (a1) without a register-asm variable.
- `move v0,tN` in a delay slot with a `(u16)r` use elsewhere: `u16 lo; s32 r; r = lo;` (an asm copy cannot fill a
  slot); make r opaque in place only in the arm that needs the `andi`.
- Commutative operand order: expand puts the destination first when it is an operand (`hu = dy + hu` ->
  `addu a0,a0,a1`); for `addu a0,a1,a0` give the sum a new destination tied to the dying operand
  (`dy = d2; hh = (u16)(dy + hu);`).
- In-place accumulation in one multi-set `s32` (`d2 = U(a,0x32); d2 += oy; d2 -= U(c,0x30);`) keeps one register across
  a cross-jumped join; the copy into an `s16` sinks to the branch's delay slot. Tied sum of two u16 loads:
  `u16 hu = U(b,0x84) + (U(a,0x86) - U(a,0x84)); h = hu;` -> `addu a0,a0,v0; move s0,a0`.
- Pitfalls: union locals do not give a subreg store (`or t3,t3,a3`); forced labels `__asm__("" : : "i"(&&L))` upset
  the whole function; a variable re-assigned in several arms is one global pseudo with summed refs (use one per arm
  when retail's registers differ per arm); ccheck `--flags` cannot carry `-D` values with spaces or `;` (write
  variant files).

### Round 68 forms

- A reduced giv spilled to the stack (retail `sw/lw N(sp)` for `p + 1`) = two identical DEST_REG givs: a pointer local
  `q = p + 1` used in the body's first block plus a fresh `(u32)&p[1]` after the join; no pre-loop biv.
- `do { } while (0)` wraps are barriers for both sched passes (they pin a rematerialised `lui`, stop a load rising above
  a store), but a `lui` inside the wrap is hoisted out of the fake loop and becomes a local pseudo.
- Nops after loads show the source order of stores (a chained `W(0,x) = W(1,x) = c[i]` came before the zero stores).
- `for (i = 1, k = K; ...)` puts a constant that looks hoisted after the loop init.
- One local per OT link (`ot1 = D_...; ...` then `ot2 = D_...; ...`, later links share `ot2`) gives a v1 / a0 pair.
- Retail `move v0,a1` = a second read of the same memory made a copy by post-reload cse: `u16 dd = p[2]; if (p[2] > 0)
  { G = p[1]; hi = (u16)p[1] + (u16)p[2]; } else { hi = p[1]; G = hi + dd; }` with `u16 hi` (HImode adds, no `andi`).
- loop.c movables decide the preheader order: threshold 29 with a call (58 under loop2), minus 3 per moved movable,
  savings = uses; it moves if `T * savings * life >= loop insns`. To keep one test inside, pad the loop's insn count
  with `__asm__("");` lines. libsnd _SsContDataEntry is a loop2 + scr file (without scr the call arms do not merge).
- gcc drops a dead duplicated arm with `+=` but not with `-=`; identical `temp = 0` arms merge early.
- Pitfalls: the trolley trail's `__asm__("" : : "r"(k), "r"(k));` and `(m = 0xFF7F7F7F)` + `__asm__("" : "+r"(m));`
  are load-bearing; scripts that call ccheck need absolute scratch paths, and a ranking that cuts the line prefix hides
  an "OK".

### Round 69 / 70 forms

- A dummy asm output pair `{ s32 dm; __asm__("" : "=r"(dm)); __asm__("" : : "r"(dm)); }` keeps a register busy with no
  hard-register clobber (a `"$2"` clobber also denies v0 to the reload of a LO-spilled `mult` product); one dead `"=r"`
  asm alone is deleted.
- A global pointer read into a local as the first statement gives the early `lui; lw` pair. An empty asm use after an
  if / else lengthens a life and lowers its global-alloc priority. Pointer locals for two HImode globals + an asm use of
  the first load put all the `lui`s before the loads.
- A lui's place in a sched2 tie is its sched1 output order: a store's left side expands first, so
  `G = (a, b, ..., v);` emits G's lui before the whole comma chain while the store stays last.
- A non-volatile dummy asm with an output pinned to a free hard register and `"m"(G)` inputs
  (`register s32 dm __asm__("$25"); __asm__("" : "=r"(dm) : "m"(G), "m"(G));` + one `"r"(dm)` use at the end) is a
  late no-code user of G's lui; each `"m"` adds a reference that raises the lui pseudo's priority.
- `x = col = expr;` (s16 col, s32 x) gives two real moves from one temporary; a value reused for a second shift needs
  its own local. A clobber-only `({ __asm__("" : : : "$5"); 0; })` inside a condition, where only the wanted pseudo is
  live, flips an a1 / a2 pair function-wide.
- gcc fact: mult results are LO-preferred pseudos (mflo added by reload), so combine_regs cannot tie a following
  general result to them; retail `mflo rX; subu rX,rX,rY` in one register means a multi-set / multi-use variable there.
- Pitfalls: cast a u16 to an s32 local before an asm input (zero-extension copies); `"lo"` is not a valid clobber;
  tools/prio.py names can be shifted (read the .lreg / .greg dumps); scratch externs typed differently from main.c's
  pass ccheck but fail install_c's link (use main.c's types); any asm insn between a sched1-hoisted `a0 = arg` and its
  call costs a word (dbr's delay-slot search stops at asm); a volatile `"m"` asm is a barrier for both sched passes.

### Round 71 forms

- Loads over stores: a load through a struct pointer is independent (both sched passes) of a store to a scalar stack
  variable, not of one to a stack array / struct; cse invalidates on every store. "All `lh` first, then moves, then
  the stores" = plain `x1 = r->x + r->w; y1 = r->y; x2 = r->x; ...` into address-taken scalar locals.
- Scalars whose address goes to a `static inline` helper with pointer parameters stay on the stack in declaration
  order; `u16 t = x0;` temporaries then give the `lhu N(sp)` reads grouped before the `sh` stores.
- Mult register order: `nx = m0 + m1; ny = m3 - m2; nx >>= 12; ny >>= 12;` (separate statements) gave retail's
  registers where one-expression forms did not. A LO-preferred mult product with an alternate class is left to
  global-alloc; an extra `"r"` asm use makes it GR-preferred and local.
- `p[0x14] = p[0x24] = 0x3F;` emits the right-hand store first: retail's reversed `sb` pairs are chained assignments.
- A `lui tN,%hi(G)` in a reload register right before its `lw`, emitted again after a call, is a HIGH pseudo loop.c
  hoisted from a real loop and left without a register: it needs a real `do { } while` (a goto loop gives it a saved
  register).
- `__asm__("" : "=r"(p) : "0"(p));` after a cursor increment stops `p` being a biv (no reduced giv for `p + 0x24`
  rebasing every offset, frame 8 smaller), no code.
- Unfilled load-delay nops that sched2 could have filled: a `do { } while (0)` around each OT link statement. One
  block-scope pointer per link (`{ u32 *o1 = OT + *z; ... }`) gives the in-place `addu v1,v1,v0`.
- `__asm__("");` between a load and the next statement lengthens only that quantity's life (swapped v0 / v1 in
  `e = *z; a = e >> 2; e >>= 12;`). A local set right after `p` (`s32 *z = &D_1F800080;`) gives an early `lui; addiu`.
- Pitfalls: a scratch extern clashing with main's type gets an alias but a `static inline` helper is compiled with
  main's type (`lb` for `lh`): declare main's type and cast at the use. /tmp/r70/dump.sh-style cc1 dumps do not
  reproduce ccheck's allocation for gte.h files; loophoist.py prints no per-movable lines for do-while(0) variants.

### Round 72 forms

- Loop counter around a `do { } while (0)`: `kn = k + 1;` before the wrap, `k++;` after it, `while (kn < 4)`: cse1
  stops at NOTE_INSN_LOOP_END so k stays a biv, cse2 turns `k++` into `k = kn` (retail's `addiu a1,t8,1` before,
  `sw a1; slti` after). `k = kn` in the source loses the biv.
- The first insn after a phony loop's notes is a barrier for both sched passes: one statement outside and the next as
  the wrap's first statement pins a store order. Phony loops are not scanned for movables: a constant retail loads
  before the barrier is set before the wrap in the source.
- Refs inside a wrap weigh one loop depth more (local-alloc / global priorities change; it also moved reload's spill
  registers t5-t7 -> t6-t8 and gave `mfhi s0`).
- `__asm__("" : : "r"(v), "r"(v));` right after the barrier insn lowers a quantity's local-alloc priority with no code
  (one operand or another place: 2-5 extra words). Plain `__asm__("")` is a sched barrier, an asm with operands is not;
  any insn added inside a real loop moves loop.c's thresholds: pad only inside a phony wrap or outside loops.
- A loop-invariant division's place right before its sibling division is load-bearing (earlier = more of it hoisted).
- Local-alloc ties (equal refs and life) go to the quantity born first: diagnose with a one-insn life change (swap two
  neighbouring statements) before trying other forms.

### Round 73 forms

- sched.c: once `pending_lists_length > 32` a store becomes a memory barrier; phony-loop notes reset the count.
  `schedule_select`: in the top priority group store > load > other, and a load waits one tick after a store (read the
  `-dS` / `-dR` ready lists this way).
- loop.c: `kn = k + 1; k = kn;` is a biv only when the two insns are adjacent. `threshold -= 3` after every moved
  movable (early movables hoist, later ones do not). Identical duplicate arms (`if (f) {A} else {A}`) are matching
  movables and double savings x lifetime; their hoisted flag survives as dead code (arms cross-jumped only after
  reload). A multi-set variable is never a movable.
- Measure a compiler's loop threshold by padding the loop with `__asm__("")`: gcc-2.7.2-psx T0 = 29, gcc-2.7.2-fp 66;
  giv reduction has its own size bound, so the two bounds can rule a compiler out.
- combine folds `(u8)(x + temp)` into a plain store only when every set of temp has a zero low byte and the statement
  is `+=`; an `s32 temp` with a `(u16)` cast at the set keeps the dead computation, a `u16 temp` deletes the case.
- cse `make_regs_eqv`: after `data = arg2`, earlier uses keep arg2 (and `move sX,sY` survives) only if arg2's last use
  is later than data's; a late (even dead) use of arg2 flips it.
- gcc 2.7.2: an `s32` multi-set local for a byte field gives `lbu` compared in place and `sb` of the same register; a
  `u8` local adds `andi`; no local gives `li v0,1; sb v0`.
- reorg.c (2.7.2): a conditional branch takes the insn at the target of a following unconditional jump
  (`fill_simple_delay_slots`) only when that jump goes to the branch's own label; otherwise `fill_eager_delay_slots`,
  target thread first for a not-predicted branch unless the fall-through is owned.

### Round 74 forms

- cc1 variant `gcc-2.8.1-nocse-loop2-scr-blk` (setup_native.sh): block moves (movstrsi_internal) with no function
  unit, as 2.7.2: sched2 no longer puts the block move last as a potential hazard. All matched 2.8.1 library files
  still match with it: try it on library near misses with struct copies. Disabling `potential_hazard` wholesale is
  not safe (prologue scheduling changes everywhere); only the per-insn unit patch is.
- Unaligned struct argument with its first halfword in t3 (retail `lhu t3`, movstrsi scratches v0,t0,t1,t2): 2.7.2's
  expand_call starts that register word with `(clobber R)` (R allocated globally after the scratches); in 2.8.1 set a
  function-scope `s32 w = *(u16 *)&vagAtr` in both arms (a multi-block pseudo cse substitutes for expand_call's load).
- User code after the stack-argument stores: only from a last extra zero-size argument (`struct { } e;` passed as
  `({ w = ...; __asm__(...); e; })` to an unprototyped callee): no code, no stack. Register arguments are precomputed
  before the stack stores.
- `__asm__("" : "=m"(SOME_GLOBAL) : "r"(w))` keeps a single-use load past combine, no code. An asm with an output is
  not volatile and still cross-jumps, but ASM_OPERANDS carry the source line: both arms on one physical line. An asm
  with no output is volatile and never cross-jumps; a tied `"=r"(w) : "0"(w)` makes cse lose w.
- A reference-count asm at a loop exit hides reorg's redundant-insn skip: put it in the preheader
  (`if (n != 0) { __asm__(...); do { ... } while (...); }`).
- An unused extra spill slot (retail frame 160, slot 0x70): `{ s32 pad; __asm__("" : : "g"(pad)); }` as the function's
  last statement (highest pseudo, live across every call uninitialised, priority 0: it takes the last stack slot).
- A callee `(*(void (**)())((char *)TABLE + k))(...)` reads k at the late pointer load: `k = i << 2` can be computed
  inside the last argument. Reg-first table address `{ int off = arg0 * 4; p = *(T **)((char *)TAB + off) + arg1; }`
  gives retail's prologue save order (also Round 64 forms).
- sched2 priorities (2.8.1): priority = max(prev + cost - 1); only a true dependence on a load adds 1; anti / output
  links and asm consumers add nothing, so a store after a BLK move always ties with it.

### Round 75 forms

- `lbu` + `sll 24 / sra 24` before an `sh`, with `lb` for compares: signed char struct fields (`s8`; the tools default
  to unsigned char). Fixed 263 -> 38 words of libsnd _SsVmKeyOn at once.
- A constant reloaded through `t0` at every use (`li t0,1; sb t0` and `li t0,1; sllv`) is one user local set once
  before the loop that lost global allocation (REG_EQUIV constant), not a loop movable: `s32 one; one = 1;`.
- A u16 stack parameter used with no `andi` (`mult s4,..`, `bnez s4`) is an int local copied from the parameter; the
  order of the stack `lhu`s follows the order of those local initialisers.
- Reg-first table addresses again fixed a whole library prologue (`_ss_score`, `score->vol[...]` as
  `int o2 = score->channel * 2; *(s16 *)((char *)score->vol + o2)`).
- Pitfalls: the gcc 2.7.2 variants do not accept `-mno-split-addresses` (ccheck prints neither DIFF nor OK);
  tools/install_lib.py drops a scratch's `// Source:` line (re-add it by hand); a K&R definition changed nothing.

### Round 76 forms

- Block-scoped locals per macro expansion (`{ s32 s = ...; u8 v = s; if (...) v = K; p[o] = v; }` in each clamp macro)
  give each site its own pseudos (function-level ones take the same registers everywhere and let the arms' last stores
  cross-jump): 559 -> 96 words on f_ApplyActorTintToPrimitiveRange.
- `s32 d = p[o] - 0x7F; s32 s = src + d;` keeps `addiu -127` on the loaded byte (`src + (p[o] - 0x7F)` re-associates).
- Copy the pointer parameter to a local (`u8 *p = p0;`): the biv stays in the incoming register and the reduced mem giv
  takes the next one. The reduced giv's base is the last address in the loop text (combine_givs walks in reverse):
  retail's base `p+6` means the source used only `p`.
- A `& 0xFF` retail keeps on an `lbu`-loaded value: combine drops it through reg_nonzero_bits, not tracked for a pseudo
  live at entry; `__asm__ volatile("" : : "r"(t));` after the loop makes t live from entry (before the loop it steals
  the giv's register).
- Stores scheduled between `mult` and `mflo` are in the products' basic block (put them before the following `if`).
- tools/prio.py ties: priority = floor_log2(refs) * refs / live; with equal refs statement order decides; a 16th ref
  jumps the log factor. A parameter reused in one statement (`c1 = (c1 & 0xFFFFFF) | 0x3A000000;`) keeps the `and` in
  the argument register.
- `lui a1,%hi(S); addiu t1,a1,%lo(S); lh x,%lo(S)(a1); lh y,2(t1)` = `s16 *c = D_S; cx = c[0]; cy = c[1];`. A separate
  early local for a table index (`z = D_1F800080;` first) fixes the lui order. `move v0,s0; addiu s0,s0,N; sw v0,0(ot)`
  = `q = p; p += N; *ot = (u32)q;`.
- Last scheduling diffs: a throwaway search over interleavings of a few statement groups (ccheck 4 at a time, 660-2100
  variants in 2-7 minutes) took func_8002E680 from 22 words to 0.

### Round 77 forms

- Retail game code was compiled with `-g`: line-number notes count towards cse's 1000-item flush (cse_basic_block
  counts every chain item, notes included), so a block over ~1000 items matches only with the right note count. Test
  with `// FLAGS -O2 -G0 -g` (each no-op `0;` line adds a note); without `-g` an empty `{ s32 pad; }` block adds two
  (BLOCK_BEG / END), `;` none. The visible flush is cse2's (count on the chain after cse1 and loop, `cc1 -dL`); cse1
  stops at every NOTE_INSN_LOOP_END. Flush signature: mid-block fresh `lui` constants plus one `move tX,sY` copy of a
  `%hi` register.
- An array-style reference (`extern T X_a[] __asm__("X"); X_a[0]`, or `((u16 *)e)[0x20]`) keeps a load / store in
  order with `p[n]` packet stores; a scalar global or `*(u16 *)(e + 0x40)` floats past them.
- `addiu v0,s0,12; move s0,v0; ... sw s0,%lo(G)` = `G = p; f(p, ...); LINK(p); G = p + 3; <loads>; p = G;` written
  straight. An address local `e = D_X;` placed just before its first use is rematerialised per use when unallocated
  (as a top initialiser it leaves a junk `lui` in the prologue).
- Sprite macro order `{ HudRec *r; s32 c = COL; s32 xy = XY; p[1] = c; p[2] = xy; r = RP; ... }` gives colour,
  position, record address; in loops `u32 *q = p; ... p = q + 5` stops loop.c reducing `p + 4..16` to givs.
- Two-digit values: `o = s % 10;` right after `d = s / 10;`. `x*17` in place: `k += k << 4; k /= y;` as separate
  statements. `bne ...; move s1,zero` in the slot with s1's save last in the prologue: the zero is an `else` arm, not an
  initialiser. A `seg--` shared in a jal delay slot: `seg--` in each arm after the if / else call.
- s16 locals loaded from u16 globals and used directly are re-read and re-extended after a cse flush; that pseudo is
  the spilled one.
- install_c pitfall: it renames a clashing extern but not its uses inside scratch macros: give such externs a private
  `__asm__("...")` alias in the scratch.

## Round 78 forms

- Tail order of a do-while: `k++; } while (k < 4);` with a non-volatile `__asm__("" : : "r"(kn));` as the first
  statement of the next wrap. A non-volatile input-only asm survives to the end and is not a barrier; a dead
  `"=r"` dummy asm is deleted too early to matter.
- sched.c never clears LOG_LINKS: sched1 dependences survive into sched2. Local-alloc rewrites `K = A; test A` into
  `test K` after sched1. A store beats a load on potential hazard.
- Statement expressions are expanded at parse time: lower pseudo numbers and UIDs, which flips global-alloc ties.
  One comma statement (products, the stores, then `({ q0 = ...; q1 = ...; ... })` with every division) fixed a
  t2 / t3 tie. loop.c luids count non-line notes; a BLOCK_END lengthens a movable's life (a 0x92492493 magic
  hoisted): keep all its users inside the same statement expression.
- Dead ends: an opaque tied copy (10 words off); moving any division (406-422 words).
- install_c / ptsrc pitfalls: a comment holding `=` between the last preprocessor line and a definition makes
  ptsrc.items skip the function; a one-line `#define M(...) { ... }` is taken for a definition (end it `} (void)0`);
  a failed install leaves its alias line (`git checkout` the aliases file).
- Census: 8-byte data after matched C in a c segment is split as a `textbin` subsegment (not `data`: the build
  differs). The INCLUDE_ASM of a dlabel was never counted; check `progress.py` per address before calling census
  entries data. Splat's "handwritten instruction" on `ctc2` / `mtc2` in a function with a gcc frame is inline GTE,
  not asm by design.
- Tool ideas: a schedorder tool printing sched1 LOG_LINKS vs sched2 order; ptsrc.items should strip comments before
  its `=` test.

## Round 79 forms

- sched2 tie-break: among ready insns of equal priority sched.c takes the largest `potential_hazard`; a load scores
  0 only as the last unscheduled memory insn. Retail `lw; lui; lw` against ours `lui; lw; lw` means a barrier there.
  Fix: wrap the statement in `do { ... } while (0);` (the first insn after the phony loop notes is the barrier). In
  a08 func_80116904, wrapping only each OT link block took 34 -> 2 words; wrapping the call or the stores too is
  worse (refs weigh one loop depth more).
- Priority-1 leaf insns (`li aN,K`, rematerialised `lui`) float to the top of a sched2 block in LUID order; in
  retail's middle of straight-line code they sit right after a barrier.
- A store address `lui` before the `addu` of the stored value = the value is assigned inside the store expression:
  `D.x = (x = rx + dx) & 0x7FF;` (expand_assignment expands the lhs address first).
- A single-set product local used twice (`rr = (rad + 8) * sc;`) is a birthing insn launched late by sched1: the
  mult lands after the spilled value's reload and the reload-register round-robin comes out as retail's (a07
  func_80114ADC 13 -> 2 words). The reload-register sequence (t0 / t1 or t3 / t5 alternating) shows the post-sched1
  order; a LO reload for a mult resets the cycle.
- `mflo` right after `mult` with an adjacent `lui + addiu` argument: a pointer local set before the loop (`pt =
  D_x;`), REG_EQUIV, one `la` from reload.
- `addiu sN,sM,2` set after the hoisted constants and stepped before the biv is loop.c's giv for `px[1]`: write
  `px[1]`, not `py = px + 1`.
- A multi-set hack `__asm__("" : "+r"(zp));` just before the loop (not at the assignment) keeps `lui; addiu` and stops
  zp becoming REG_EQUIV / spilled. `__asm__("");` after a load pads that quantity's life.
- Global-alloc ties among similar locals (dx / dy / dz) follow the dead gaps between `v.k += dk` and `dk = ...`:
  try statement orders. Count retail's loop mults before tuning anything.
- Tools: prio.py names can be shifted (trust the lreg dump's "Register N used" lines); a cc1-only register-signature
  script scans 1000+ statement orders a minute (faster than ccheck per variant).


## Other versions of the game in the port (2027-01-01)

- The port runs another version's disc by interpreting its code with the same shims, not by rebuilding the C: only an address table is needed
  (`tools/port_vermap.py VER --write`, docs/PORT.md 0.11). Functions are found by masked words in link order, data by the lui / lo pairs of matched functions.
  The mask hides numbers: BIOS call stubs and syscalls are compared whole (the Japanese demo's OpenTh came out as ChangeTh). A demo can be linked for 8 MB (`_ramsize`): docs/PORT.md 0.11.1.
- Changes that gen_t2.py makes to the C (widescreen) do not reach that code: change the instructions in RAM (port/runtime/widescreen.c).
