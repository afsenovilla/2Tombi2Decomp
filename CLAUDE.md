# Working on 2tombi2decomp with Claude Code

Read this first in every session. The current state and the open tasks are in `docs/STATUS.md`; keep that file up to
date as work lands (it is the hand-off between sessions). **AGENTS.md** holds the distilled method: compilers and
set-ups, the order of work, the parallel-round workflow, the recipe catalogue and the decisions. **Always (the
user's standing instruction): every new piece of information — a recipe, a tool, a compiler fact, a decision, a
pitfall — goes into AGENTS.md and CLAUDE.md as well as STATUS.md, in the same commit as the work or the round's
integration.** Agents' briefs point them at AGENTS.md.

**First thing in a new cloud session:** run `bash tools/session_bootstrap.sh`, without being asked. It installs the
packages and the PS1 toolchain, downloads and extracts the discs from the `GAME_FILES_URL_T2_*` environment variables,
fetches the Psy-Q signatures and runs the matching build of every program (a few minutes plus the downloads). It skips
whatever is already there. If a variable is missing, tell the user to add it in the cloud environment's settings and
start a new session.

## The project

A matching decompilation of Tombi! 2 / Tomba! 2: The Evil Swine Return (PS1, 1999), and later a native port, built the
same way as the first game's project, `afsenovilla/Tombi-Decomp` (the reference: clone it read-only next to this repo
when its tools or notes are needed; copy and adapt, do not reinvent). Reference version: **USA SCUS-94454** (since 2026-11-13: Tomba2Edit and the Tomba Club research are on USA
addresses; EU SCES-02147 is kept as a second version in `config/eu/`).
Discs: docs/DISCS.md. Plan and numbers: docs/PLAN.md. **Step-by-step roadmap: docs/ROADMAP.md.**

## How to talk to the user

- Reply in **Spanish**, short and direct, first person. Never claim something works without verifying it; say
  plainly what was tested and what was not.
- **Everything generated is in English**: docs, reports, agents' reports, notes, commit messages, and the labels,
  titles and captions inside generated images. Only the chat replies are in Spanish.
- The user's time zone is Spain (Europe/Madrid: UTC+1 in winter, UTC+2 in summer). Give times to the user in that
  zone (the container clock is UTC); agents' deadlines may stay in UTC.
- Show the user what was found at each step; ask before big decisions (repo layout, reference version, tooling that
  is hard to undo).

## Hard rules

- **Never commit** game/SDK binaries, disc images, extracted assets, game graphics, text dumps, screenshots or saves.
  "Ship scripts, not pixels": everything is rebuilt from the user's disc at build/run time; tables hold addresses,
  offsets and names only. Game URLs live only in secrets / environment variables (`GAME_FILES_URL_T2_EU`,
  `GAME_FILES_URL_T2_ES`, `GAME_FILES_URL_T2_USA`). `game/`, `asm/`, `build/`, `include/psyq/` are git-ignored.
- Never modify `.claude/settings.json`.
- Git: commit explicit paths only (no `git add -A`), no amend, no force push, `git pull --no-rebase origin master`
  before pushing to `master`. Never `pkill -f`. Every commit ends with the trailers the session gives
  (Co-Authored-By / Claude-Session). No model names anywhere in the repo.
- The user does not review PRs: verified work (the matching build still OK) goes straight to master. Open a PR only
  when asked.
- Disk in the cloud container is small: delete builds/dumps when done (`rm -rf build asm` is always safe: the build
  regenerates them); agents in worktrees must clean up. Only the USA disc image is kept (`game/usa.img`).

## How the work is run (since 2026-11-22)

- The user asked not to be asked: take the decision, say what was decided and why, and go on. Agents run on the most capable model with
  high effort, five at a time.
- Cycle: five hand-matching agents on disjoint scopes. Since round 8 (2026-11-23, the user's choice): main; a00-a01;
  a02-a03; a04-a08; a09-a0l + game/demo/opn/sop/crd + boot game code. The library has no fixed agent any more (it
  yielded ~4 KB a round against 14-17 KB for an area agent; 4 % of the bytes left): it is worked in the tools passes
  when a new compiler set-up or recipe unblocks it, or in an occasional round -> the coordinator integrates (clean full build 29 OK, nearcopy + dupsweep over all programs,
  STATUS / AGENTS.md / CLAUDE.md / README, push) -> one tools agent implements the round's tool ideas alone -> next
  round. The agents' rules and the coordinator's checklist are in AGENTS.md ("Parallel rounds").
- The coordinator's end-of-round checklist is one command since 2026-11-23: `python3 -I tools/integrate.py --since
  <previous integration commit>` (clean full build twice with the sync_src report, nearcopy + dupsweep, full build,
  README / phases, and which commits of the round do not link, built in a temporary worktree). It never commits or
  pushes. Agents take their targets from `python3 -I tools/workqueue.py <their progs>` (bottom-up queue).
- Never push a round before the clean full build: agents' intermediate commits have broken the link more than once
  (an alias line committed later, a shared aliases file rewritten).
- Compiler facts that matter: game code is gcc 2.8.1 + ASPSX 2.79 (`-O2 -G0 -funsigned-char`; retail was built with `-g`,
  whose line notes count towards cse's 1000-item flush: AGENTS.md "Round 77 forms"); the library needs the
  set-ups in AGENTS.md ("Compilers"): gcc 2.8.1 `-mno-split-addresses` or gcc 2.7.2 with GNU as, `// EPILOGUE sony`,
  `// RETURN sony`, and `gcc-2.8.1-nocse` (Sony's library compiler had no post-reload CSE; made by
  tools/setup_native.sh from the stock cc1, one byte, sha1 checked).
  The library compiler also hoists more loop invariants around loops with calls (a `loop_has_call` patch of cc1
  reproduces it per file: `// CC gcc-2.7.2-loop4`, `gcc-2.8.1-loop2`, `gcc-2.8.1-nocse-loop2`, made and sha1
  checked by tools/setup_native.sh; AGENTS.md "Compilers" item 5).
  Register-count variants (round 61): `// CC gcc-2.8.1-fp`, `gcc-2.8.1-nocse-fp`, `gcc-2.7.2-fp` (the same threshold
  with more non-fixed registers; every matched library file still matches under them).
  Per-file variants (round 65): `gcc-2.8.1-fp66`, `gcc-2.8.1-nocse-fp-scr` (SCRATCH assigned in place: `mfhi t0`),
  `gcc-2.8.1-nocse-scr-nop` (no-op moves kept through sched2).
  Round 74: `gcc-2.8.1-nocse-loop2-scr-blk` (block moves with no function unit, as 2.7.2; harmless to every matched
  2.8.1 library file, try it on struct-copy near misses).
- What is left (2026-12-31): nothing: 7011 / 7011 functions matched or asm by design, 100 % of the bytes (STATUS 2026-12-31). Before that, the work was: mostly actor state machines (the NPC ones of
  one skeleton are nearly done: `tools/npcsm.py --list`; AGENTS.md "Round 10 / 11 forms") and dispatchers built from matched handlers (AGENTS.md
  "Order of work" item 3), the big areas a00-a08 above all.
- Agents' commits do not always link on their own (alias lines committed later): verify with a clean full build
  before every push; time-box agents (about 70 minutes) when the user gives a time budget.
- The cloud container can restart mid-round (twice on 2026-11-24): the disk survives, running agents do not. After a
  restart: check `git log`, run `tools/integrate.py --only-since <last pushed>` (link check of each commit), push the
  newest commit whose clean full build is 29 / 29 (a temporary worktree build), and relaunch the round's agents with
  a note of what is already committed (their scratch files are still in the scratchpad).
- Library C is adapted from psx_tomba, psyz (/opt/psyz) and psy-q-decomp (/opt/psy-q-decomp), all MIT: say so in the
  file and in THIRD_PARTY_NOTICES.md.

## Build cheatsheet

- `python3 tools/build.py [prog ...] [--no-split]`: splat + assemble + link of each `config/<prog>.yaml`, sha1 compared
  with the retail file (USA; `--version eu` for config/eu). Programs: `boot` (SCUS_944.54), `main` (MAIN.EXE), the overlays `a00`..`a0l`, `crd`, `demo`,
  `game`, `opn`, `sop` (BIN/*.BIN).
- `python3 -I tools/funcstats.py --csv build/funcs.csv`: function census (Psy-Q 4.4 library by signature, code shared
  between programs, game code left).
- `python3 -I tools/progress.py [--phases]`: game / library functions in C per program, or per roadmap phase;
  `python3 -I tools/readme_progress.py` rewrites the progress block of README.md.
- Library: `python3 -I tools/libsweep.py [--prog boot] [--epilogue] [--nocse | --only-nocse] [--names A,B] --install`
  (automatic candidates; `--epilogue` adds the `// EPILOGUE sony` / `// RETURN sony` set-ups, `--nocse` the
  gcc-2.8.1-nocse ones), `tools/libnear.py [--epilogue] [--nocse]`, `tools/libpermute.py`,
  `tools/asm_by_design.py` (`--game [--write]`: game functions hand-written in assembly, a `// ASM by design:` line
  above their INCLUDE_ASM; 12 GTE list builders marked 2026-11-24); one file per library function in `src/<prog>/psyq/<lib>/`. Hand-written library C:
  `python3 -I tools/install_lib.py FILE.c [--prog boot] [--auto] [--dry]` (each function into its own file with the
  scratch's set-up header, or the first libsweep set-up that matches with --auto; build-checked).
- Set-up lines of a C file (tools/cc.py): `// CC`, `// FLAGS`, `// ASPSX`, `// AS gnu`, `// EPILOGUE sony` (Sony's
  library epilogue), `// RETURN sony` (one shared `jr ra; nop`, tools/sonyret.py; `sony first` also keeps an early
  `return K;` after its test, `sony thread` sends a branch to a `j ret; li v0,K` block straight to the return);
  `// CC gcc-2.8.1-nocse`: the library compiler without post-reload CSE; `// CC gcc-2.7.2-loop4` /
  `gcc-2.8.1-loop2` / `gcc-2.8.1-nocse-loop2`: it hoisting more loop invariants around calls (setup_native.sh,
  libsweep / libnear `--loop`, pzsweep `--loop` / `--cc A,B`); ccheck.py and variants.py take
  `--cc --flags --as --aspsx --epilogue --return` overrides.
- C lives in `src/<prog>/*.c` (`INCLUDE_ASM` for what is not decompiled yet, `include/common.h`); see docs/STATUS.md.
- `python3 -I tools/decomp.py NAME [--check] [--write]`: m2c draft of one function; `python3 -I tools/sweep.py
  [--max-size 0x100] --install`: install every draft that matches as is (build-checked).
- Hand-written C: check a scratch file with `tools/ccheck.py FILE.c`, install with `python3 -I tools/install_c.py FILE.c
  [--prog main]` (build-checked; on a failed build it prints the compiler's first error lines; callers with another
  argument count become `((RET (*)())f)(...)`; a clashing scratch macro is renamed; it says when to commit
  config/aliases_<prog>.ld too); recurring fixes are listed in docs/STATUS.md.
- `python3 -I tools/permute.py NAME --src FILE.c`: decomp-permuter with the game's pipeline (near-misses).
- `python3 -I tools/sibling.py [PROG ...] [--ratio 0.65] [--install]` / `tools/sibling.py --from PROG:NAME [--src
  FILE.c] [PROGS]`: the family template method as a tool (2026-11-24 (9)): matched C (or one function, also from a
  scratch not installed yet) put into pending siblings of other lengths too, then edited in rounds from the asm
  alignment: immediates (relocated words excluded), lh / lhu and lb / lbu sign flips of the access at that offset,
  stores retail has (`store+`, or `store=` another value) or does not have (`store-`), adjacent statements swapped
  (a store before / after a call) when within 12 words; build/sibling/<prog>/[near/]<name>.c with the edits made.
  After matching one member of a family: `sibling.py --from PROG:NAME --src scratch.c` for the others.
- `python3 -I tools/nearcopy.py [PROG ...] [--install] [--ratio 0.8 --near]`: matched C from any program put into
  near copies (patched constants / offsets, renamed symbols); `--near` writes the closest C of the rest to
  build/nearcopy/<prog>/near/ for hand work (a `// retail diff:` line: constants only / extra or missing block at
  +off / registers / callees). `tools/dupsweep.py`: exact copies only.
- ccheck (2026-11-24 (9)) compares every jump table the function addresses with retail's jtbl (a wrong case-to-label
  mapping is `DIFF ..., code equal, jump table differs` with the entries, not an OK that fails the link) and warns
  on scratch declarations of a function the program or main defines with another return type or as data
  (`extern u8 f[];`).
- `python3 -I tools/ccheck.py FILE.c --prog P --func F --sbs` (or `tools/sbs.py FILE.c F --prog P`): side-by-side
  diff, ours vs retail. `tools/permlines.py FILE.c F --prog P`: moves the lines marked `//P` until it matches.
  `tools/variants.py FILE.c F --prog P [--set 'k=a|b'] [--alts K=ALTS.txt]`: words off of each `//--` variant in the
  file (`--alts`: `{K}` takes each `@@`-separated block of ALTS.txt). `tools/ccheck.py --no-protos`: compiles a
  scratch with its prototypes dropped as install_c.py does. GTE code: `#include "gte.h"` (real command words).
- `python3 -I tools/families.py [--top 40] [--by-scope]`: pending functions of all programs grouped by opcode
  sequence, copies x size (build/families.csv; `--by-scope` per agent scope, mixed families apart): the hand-work
  targets where one match gives several.
- `python3 -I tools/inlined.py [PROG ...] [--from P,...] [--min-cover 0.8]`: pending functions that contain an
  inlined copy of matched C (registers renamed, prologue / epilogue dropped; build/inlined.csv for all programs,
  build/inlined_<progs>.csv for a scope; `{op:K->K2}`: constants that differ in the copy; `--repeats`: one block
  several times in a pending function, build/repeats*.csv): copy the matched C as a
  `static inline` helper headed `/* NAME, inlined */` and call it (install_c.py dedupes / renames helpers).
- `python3 -I tools/workqueue.py [PROG ...] [--top 30] [--max-size N]`: bottom-up work queue (build/queue_<progs>.csv):
  pending functions with their callees (pending count, MAIN / boot resolved), jump tables, inlined bodies
  (inlined.py csv), family / exact copies, callers; no pending callee first, then size x copies. (Not tools/queue.py:
  that name shadows the stdlib module concurrent.futures imports.)
- `python3 -I tools/integrate.py [--since REF] [--only-since REF] [--skip-clean] [--skip-sweeps]`: the coordinator's
  end-of-round checklist (AGENTS.md "Parallel rounds"); never commits.
- include/actor.h: `typedef struct Actor` (the common actor fields by offset, types from a census of the matched C);
  `tools/decomp.py NAME --actor [--actor-args 0,1]` (also statemachine.py / dispatch.py `--actor`) drafts with arg0
  as `Actor *`: far fewer casts, same scores; matched C is not rewritten to use it.
- `python3 -I tools/npcsm.py --list [PROGS] [--all]` / `tools/npcsm.py PROG NAME|ALL [--install]`: the NPC actor
  state machines (func_8007A624 + an init call, `switch (a[4])` skeleton; 139 pending 2026-11-24): drafts in
  build/npcsm/<prog>/ restructured into the skeleton, ccheck'd, permlines over the case-0 stores of near drafts
  (`--perm-max 40 --perm-seconds 60`, `--no-perm`). A start for hand work (1 of 139 matched as drafted).
- ccheck warns when the scratch compiles differently with its prototypes dropped (install_c's form;
  `--skip-protos-check`); `--sbs --real` / `tools/sbs.py --real` hide relocation-only differences. install_c makes
  narrow-parameter prototypes of callees called elsewhere K&R and prints the first differing `FUNC+0xOFF` on a link
  DIFF. regswap: `--hacks` for the const kind; kinds emptycase / caseinc / vstore / perarm. permlines: nothing moves
  past break / return. integrate.py removes build/tmp_regswap_* older than 2 hours; workqueue csv has size_hex.
- `python3 -I tools/statemachine.py --list [PROGS]` / `tools/statemachine.py PROG NAME`: actor state machines (rodata
  jump tables): build/statemachine/<prog>/<name>.c with every table's cases (operand, target, calls, inlined matched
  bodies), the helpers and the closer of the dispatch.py / decomp.py drafts; write each case in full, drop the header.
- `python3 -I tools/dispatch.py --list [PROGS]` / `tools/dispatch.py PROG NAME`: a pending function holding several
  matched bodies (inlined.py) -> build/dispatch/<prog>/<name>.c, the bodies as `static inline` helpers + an m2c
  caller skeleton with each inlined span replaced by the helper call (read its header notes: shared tails), ccheck'd.
- `python3 -I tools/regswap.py FILE.c F --prog P [--skip K,...]`: greedy register-choice rewrites of a near miss
  (declaration orders, store through a temporary, reuse / fork / copy / per-path split of locals, `do { } while (0)`
  wraps, parameter copies, loads before the previous store, constants as early locals, cast <-> `MEMBER_AT`
  struct member, volatile re-reads, goto -> duplicated tail, ternary <-> if / else, a call result through a dead
  local, abs variants; `--max-seconds S`; narrowing splits only with `--narrowing`).
  New kinds (2026-11-24 (4)): `copy` / `keep` (a copy in its own register, only where it dominates the uses),
  `callcopy`, `barrier` (`__asm__ volatile("");`), `swapif`, `perbranch`, `ptrlocal`; ccheck prints `score N`
  (regswap's aligned count) for another length and warns on calls with another argument count than the target's
  definition. `python3 -I tools/loophoist.py FILE.c F --prog P`: gcc's loop movables (cc1 -dL; moved or not, the
  value) and the constants loaded before vs inside each loop, ours and retail; since 2026-11-26 per movable
  `[s*l, need T>=X, edge +/-N insns]` (gcc's threshold x savings x lifetime >= insn count; `--threshold T`, default
  26 / 52 in loops with / without a call) and the threshold bounds the file implies.
  regswap kinds 2026-11-26: `cmpflip`, `varshift`, `chain`, `latestore`, `paramcopy`, `foldeduse`, `oneexpr`,
  `blockscope`, `twoset`, `accum`, `idxlocal`, `copyback`, `retshape` (return structure: goto the final return,
  shared return labels, fall through), `intoarms` (undo a cross-jump); hack kinds ranked after clean ones
  (AGENTS.md "Tool pitfalls"); install_c declares a definition prototype K&R when it names a type defined further
  down. `tools/statemachine.py PROG NAME
  --cases`: the retail asm per case block (exits, calls) in build/statemachine/<prog>/<name>.cases.txt.
  `python3 -I tools/prio.py FILE.c [F] --prog P [--sched]`: gcc 2.8's pseudo priorities and hard registers from the
  cc1 dumps next to retail's register for each (what priority a pseudo would need); `--sched` the scheduler
  priorities per insn (ccheck says `order only` when only the order differs).
- `python3 -I tools/pzsweep.py [--prog main,boot] [--install]`: psyz / psy-q-decomp files compiled whole under the
  library set-ups, every function compared with every pending library function of the same size (any name).
  `tools/permlines.py ... --exhaustive`: every order of at most 7 marked lines (`//P` lines stay in their block
  and case; `--max-seconds S`). `tools/nearcopy.py --lib`: library
  files between main and boot.
  `tools/magicdiv.py MULT --shift S [--unsigned]`: the divisor behind a magic-number multiply.
- install_c.py renames symbols named after another program's addresses from the relocations (C copied between
  overlays installs as is); libsweep.py maps foreign library names with `#define` and tries the extra set-ups.
- `python3 -I tools/ccheck.py src/main/<file>.c`: compile with the game's compiler (gcc 2.8.1 + ASPSX 2.79,
  docs/COMPILER.md) and compare every function in the file with the retail bytes.
- `python3 -I tools/t1sweep.py [--t1 ../afsenovilla/tombi-decomp] [--matched] [--reuse] [--ratio 0.8]`: Tombi! 1's
  game C (Tombi-Decomp, MIT) compiled with this pipeline and compared with every pending function (build/t1sweep.csv).
  Run 2026-11-23: nothing within 4 words, no ratio >= 0.8; what T2 shares with T1 is already matched. Not worth more
  effort (STATUS "2026-11-23 (4)").
- `python3 -I tools/import_names.py /opt/tomba2edit --write [--eu]`: names from Tomba2Edit (docs/TOMBA2EDIT.md).
  Release 0.5.0 (2026-11-24): no new names, no C export; globals and NPC field meanings in docs/TOMBA2EDIT.md and
  include/actor.h (`T2E` comments). Review 2026-12-25 (now MIT, SiergiejW: keep the notice when copying): 8 library names
  imported; renaming a library function renames its file, main.yaml entry and callers; never import `main`.
- Round 12 (2026-11-25): sibling.py needs a program list (none = nothing searched); Round 12 forms and install_c
  pitfalls in AGENTS.md. Round 13 (2026-11-26): writing new functions straight from the retail asm beats drafts and
  near-miss work (AGENTS.md "Round 13 forms"); near misses left are mostly scheduling / hoist order. Round 14: skeleton
  families copy-edited or generated from the asm (AGENTS.md "Round 14 forms"). Round 15: a jump table splat left
  as raw words is declared `type:jtbl` in config/symbol_addrs_<prog>.txt (AGENTS.md "Round 15 forms"). Round 16
  (the user's choice: agents on Fable, ~100 KB, the best round): AGENTS.md "Round 16 forms" (shared-lui spawners,
  gcc's scheduler model, camera-zone template); tools/jtbl.py orders retail candidates by table address. Round 17
  (back on Opus, the user's choice; ~68 KB): AGENTS.md "Round 17 forms"; drop narrow prototypes from scratches. Round 18 (2026-11-28): targets from the port's
  interpreter profile (`workqueue.py --hot build/port_hot.csv`), AGENTS.md "Round 18 forms"; re-run
  tools/port_profile.sh before each round, the ranking moves as hot functions become native. Round 19: never write a
  one-line `static inline ... { ... }` above a definition (sync_src swallows the definition; AGENTS.md "Round 19 forms"). Round 20 (2026-11-30): two agents; the palette fades end in `return DrawSync(0)`;
  agents can stop on the account's usage limit: integrate what they committed. Round 21 (2026-12-02, Fable, 69
  functions): agents read docs/ghidra_comments.tsv per target first (AGENTS.md "Round 21 forms"). Round 22 (2026-12-08,
  three Fable agents for six hours, ~495 functions, 62.4 -> 71.2 % of the bytes): AGENTS.md "Round 22 forms". Round 23 (one hour, 83
  functions, 72.1 %): AGENTS.md "Round 23 forms". Round 24 (one hour,
  57 functions, 73.1 %; relaunch agents that stop early): AGENTS.md "Round 24 forms". Round 25 (16
  functions, 73.4 %): stopped by the account's usage limit (AGENTS.md "Round 25 notes"). Round 26 (one hour, 53
  functions, 74.4 %): AGENTS.md "Round 26 forms". Round 27 (48
  functions, 75.6 %): AGENTS.md "Round 27 forms". Round 28 (34
  functions, 76.5 %): AGENTS.md "Round 28 forms". Round 29 (2026-12-10, one agent): one function. Round 30 (2026-12-14):
  the user's choice now is THREE Opus agents per round (one hour; replace agents that stop early); 31 functions, 76.8 %:
  AGENTS.md "Round 30 forms" (a00-a03 has no target under 0x280 left; the queue can list split fragments). Round 31
  (2026-12-14, 3 Opus agents + replacements): 42 functions in the census, 77.4 %: AGENTS.md "Round 31 forms". Round 32
  (2026-12-22, the user's choice: five Fable agents, one hour): 129 functions, 80.2 %: AGENTS.md "Round 32 forms". Round 33: five Fable agents
  cut off by the 5-hour limit after 8 minutes, 17 functions, 80.5 % (five agents empty the limit fast). Round 34: 22 functions, 81.2 %: AGENTS.md
  "Round 34 forms" (agents stop early on a `date -u` deadline: give them a work budget). From round 35 on:
  TWO agents per round (the user's choice, 2026-12-22). Round 35 (two Fable agents, ~250
  tool calls each): 51 functions, 83.0 %: AGENTS.md "Round 35 forms". Round 36: 50 functions, 84.2 %:
  AGENTS.md "Round 36 forms". Round 37: 31 functions, 85.5 %: AGENTS.md "Round 37 forms". From round 38: THREE
  agents per round (the user's choice, 2026-12-22 late). Round 38: 39 functions, 86.9 %: AGENTS.md "Round 38 forms"
  (one-line static inline helpers broke the sync again: always split them over lines). Round 39: 37 functions,
  88.9 %: AGENTS.md "Round 39 forms". Round 40: 27 functions, 90.4 % (the user's 90 % goal): AGENTS.md "Round 40 forms". Round 41: 19
  functions, 91.5 % (cut by the weekly Fable limit once, relaunched): AGENTS.md "Round 41 forms". Round 42: 20
  functions, 92.1 %: AGENTS.md "Round 42 forms". From round 43: at most TWO agents per round (the user's choice). Round 43: 14 functions, 92.8 %:
  AGENTS.md "Round 43 forms". Round 44: 15 functions, 93.2 %: AGENTS.md "Round 44 forms". Round 45: 15
  functions, 93.7 %: AGENTS.md "Round 45 forms" (re-score old scratches first; permlines --exhaustive for ties). Round 46: 18 functions,
  94.5 %: AGENTS.md "Round 46 forms" (keep only the externs a function uses: a foreign extern block broke main). Round 47: 3 big
  functions, 94.8 %: AGENTS.md "Round 47 forms". Round 48: 8 functions, 95.0 % (pause-menu tabs): AGENTS.md "Round 48 forms". Round 49
  (five Opus agents, the user's one-round trial): 7 functions, 95.2 %: AGENTS.md "Round 49 forms". Round 50 (five Opus agents
  again): 9 functions, 95.3 %, register / empty asm forms: AGENTS.md "Round 50 forms". Round 51 (one Fable
  agent): 8 functions, ~7.6 KB, 95.6 %; cse / dead-set recipes: AGENTS.md "Round 51 forms". Round 52: one Fable agent cut
  by the weekly Fable limit, 3 functions: AGENTS.md "Round 52 forms". Round 53 (five Opus agents): 11
  functions, ~15.7 KB, 96.1 %; global-alloc rank by refs, REG_EQUIV: AGENTS.md "Round 53 forms". Round 54 (five Opus, one on the
  library): 18 functions (12 library), 96.3 %: AGENTS.md "Round 54 forms"; keep a library agent while game queues are short. Round 55 (two library
  agents): 28 functions, 96.7 %; psy-q-decomp at VERSION 43, sonyret `thread` extended: AGENTS.md "Round 55 forms". Round 56 (four library
  agents, short budget): 12 functions, 96.9 %; libcard done: AGENTS.md "Round 56 forms". Round 57: 15 library
  functions, 97.2 %: AGENTS.md "Round 57 forms". Round 58: 3 functions, 97.3 %: AGENTS.md "Round 58 forms". Round 59 (two Fable agents): 9 functions, 97.5 %: AGENTS.md "Round 59 forms". Round 60: 4 library functions, 97.6 %; old-gas div order by `__asm__` macros: AGENTS.md "Round 60 forms". Round 61: 13 library functions, 97.9 %; register-count compilers `gcc-2.8.1-fp`, `gcc-2.8.1-nocse-fp`, `gcc-2.7.2-fp` (setup_native.sh) and the `-fno-schedule-insns` flag axis: AGENTS.md "Round 61 forms". Round 62: 8 library functions, 98.1 %; opaque tied copies `__asm__("" : "=r"(c) : "0"(x))`: AGENTS.md "Round 62 forms". Round 63: 6 library functions, ~12 KB, 98.5 %; libcd is 2.8.1, psx_tomba names behind `func_` targets: AGENTS.md "Round 63 forms". Round 64: 7 library functions, ~10.7 KB, 98.9 %; reg-first array addresses keep 2.8.1's prologue saves up: AGENTS.md "Round 64 forms". Round 65: 7 functions, 99.1 %; the a03 / a06 / a08 near misses by `"m"` / `"memory"` asm operands, three per-file cc1 variants: AGENTS.md "Round 65 forms". Round 66: 1 function, 99.2 %; int locals cast at the uses, life padding by empty asm: AGENTS.md "Round 66 forms". Round 67 (one Fable agent on the close near misses): 2 functions, 99.2 %; cross-jumped duplicate arms as block boundaries, clobber-only asm: AGENTS.md "Round 67 forms". Round 68 (one Fable agent): 2 functions, 99.3 %; spilled givs, loop-movable arithmetic, cse-made copies: AGENTS.md "Round 68 forms". Rounds 69 / 70 (one Fable agent each, in sequence): 0 + 2 functions, 99.4 %; dummy asm outputs, sched ties by expansion order, LO-preferred mult pseudos: AGENTS.md "Round 69 / 70 forms". Round 71: 2 functions, 99.5 %; loads over scalar stores, biv stopper asm, rematerialised luis from real loops: AGENTS.md "Round 71 forms". Round 72: no match (a0c func_80111E1C 310 -> 8 words: a local-alloc birth-order tie); phony-loop counters and barriers: AGENTS.md "Round 72 forms". Round 73: no match; _SsContDataEntry is likely stock gcc 2.7.2; sched / loop / cse / reorg internals: AGENTS.md "Round 73 forms". Round 74: libsnd _SsContDataEntry under the new `-blk` cc1 variant; zero-size last arguments, pad slots: AGENTS.md "Round 74 forms". Round 75: libsnd _SsVmKeyOn under the same variant (libsnd done); signed char fields, REG_EQUIV constants: AGENTS.md "Round 75 forms". Round 76: 2 functions, 99.7 %; block-scoped macro locals, giv bases, statement-order searches: AGENTS.md "Round 76 forms". Round 77: a03 f_DrawTrolleyRaceHud (0x143C), 99.9 %; retail built with `-g`, note counts and cse flushes: AGENTS.md "Round 77 forms". Round 78: a0c func_80111E1C (comma statements, LOG_LINKS kept into sched2); 8-byte data tails as `textbin` subsegments: AGENTS.md "Round 78 forms". Round 79: a07 func_80114ADC and a08 func_80116904, 7011 / 7011, 100 %; `do { } while (0)` barriers for sched2 hazard ties, assignments inside store expressions: AGENTS.md "Round 79 forms".
- `python3 -I tools/import_ghidra.py DUMPDIR [--write] [--conflicts F] [--header include/t2research.h] [--comments
  docs/ghidra_comments.tsv]` (2026-12-02): names (`// ghidra`, old `D_` kept as aliases), structs and comments of
  the research Ghidra database (Tramontane, RiSNFoX and team, used with permission; dump by tools/ghidra/*.java;
  docs/GHIDRA_RESEARCH.md). Their names and docs/ghidra_comments.tsv are hints for hand work; never commit their
  decompiler output. Then a clean full build.
- Readability work (2026-12-31, the phase after 100 %; AGENTS.md "Readability work on matched C"): `python3 -I
  tools/samecode.py [PROG ...] [--ref HEAD]` says in seconds which functions an edit of src/ changed; shared global names in
  `config/global_names.ld`; MAIN's names reach the overlays through `build/main_names.<prog>.ld` (build.py); `U16_AT(p, off)`
  accessors (common.h), `Actor` / `Tomba` with `AS_*`, `POS_*` (actor.h). Struct accesses change gcc's aliasing: always
  run samecode; the port's gen_t2.py matches source spellings: compare its sources_report.txt and a run's frames.
  Functions still called `func_`: `python3 -I tools/unnamed.py [--copies] [--body N]` (only MAIN's main() left since 2026-12-31, STATUS (10)).
  Comments: `python3 -I tools/add_comments.py SPEC.txt` (rules in AGENTS.md; every function over 100 lines of every program is explained inside).
  Imported names can sit on the wrong address (11 fixed 2026-12-31): check them against docs/ghidra_comments.tsv and the code.
- `python3 -I tools/vermatch.py`: how much USA code is found in the EU / ES builds.
- Native port (docs/PORT.md; stage 1 2026-11-27: title, attract demos, New Game into the A00 opening): `cmake -S
  port -B build/port -G Ninja && cmake --build build/port` (needs `gcc-multilib`, the matching build's
  build/main.elf + asm/main), then from the repo root `build/port/tomba2 --frames N --dump-frames DIR [--dump-every
  100] [--pad-script 400:start,600:cross,...,1400:start,6000:circle:10x15/60] [--trace-cd] [--trace-interp] [-v]`
  (reads game/usa/MAIN.EXE + the extracted files). Fixed-address i386 model of T1's `port/`: MAIN's C native
  (port/tools/gen_t2.py: host cpp + item split, compile-error fix-ups, register-carried arguments forwarded), asm-only
  functions and all overlays in the MIPS interpreter, Psy-Q through port/shims, a virtual disc over game/usa.
  Debug: gdb on build/port/tomba2 with `handle SIGSEGV nostop noprint pass` (SIGSEGV is the call trampoline).
  Stage 2 (2026-11-27, docs/PORT.md §0): `build/port/tomba2 --window` (SDL2 viewer process `build/port/tomba2-view`,
  needs `libsdl2-dev`; keyboard / controller; 60 Hz), free play in A00; crash hunts with `--interp-range LO-HI|all`
  (bisection against the retail code) and `--watch-pc ADDR`. All overlay C is native (`<ovl>_` names, dispatch on
  the resident overlay); `--no-ovl-native` / `--ovl-interp NAME` give the interpreted reference for frame diffs.
  GTE inline asm is translated to C; XA music / voices come from the raw image `game/usa.img` (`--disc`), sound
  effects from a software SPU (`--dump-audio F.wav`); memory cards `tomba2_mc0.mcd` in `--save-dir` (default
  game/usa). Players: `bash port/play.sh` (Linux, or WSL2 on Windows: docs/PORT.md §0.1). Windows (stage 3,
  docs/PORT.md §0.2): `bash tools/port_win_package.sh OUT.zip` -> tomba2.exe, tomba2-view.exe, tomba2-launcher.exe
  (disc dialog, remembered), SDL2.dll, README.txt (never commit the zip / exes / DLLs). The port reads the disc image
  itself: `--disc X.bin|.img|.cue|.iso` (default game/usa.img), MAIN.EXE checked by SHA-1 (`--no-verify`). Test bed:
  `mkdir -p /run/user/0 && chmod 700 /run/user/0` (else Wine 9.0 aborts, `free(): invalid pointer`), then
  `WINEPREFIX=<scratch>/wp WINEARCH=win32 WINEDEBUG=-all wine build/port-win/tomba2.exe ...`; frame dumps must equal
  Linux's. Stage 4 (docs/PORT.md §0.3): saving works (O_NOWAIT card transfers raise SwCARD I/O end); card tests
  scripted with `--poke FRAME:ADDR=BYTE` and `--trace-pos N`; the libgte math shims that rounded differently
  (ratan2, SquareRoot0, RotMatrix, RotTransPers, ...) are gone (retail code interpreted), gte.c divides with UNR
  (`tools/gte_diff.py` vs tools/psxemu/gte.py); the window shows the 224-line TV window (`--dump-tv`); viewer
  `--renderer NAME`, `--linear`, F12 screenshots, its SDL / renderer info in tomba2.log; `--keys-off` (voices
  reported off) + `tools/emu_compare.py --port-args=--keys-off` compare past the emulator's missing SPU. Native code must never dereference KUSEG: `build/port/tomba2 --no-kuseg` tallies any site (0 expected);
  fixes go in gen_t2.py (`kuseg_link_stores`, `kuseg_field38`) or mips_interp.c `kcell`.
  Stage 5 (docs/PORT.md §0.4): gameplay bugs are found by native vs `--interp-range all` on the same script (positions
  `--trace-pos 5`, frames: identical expected) and a bisection of `--interp-range LO-80200000`; test hooks
  `--demo-takeover F` (the attract demo hands Tomba to the pad script at vblank F: A00's net wall at 2550; also in
  tools/emu_run.py, `emu_compare.py --emu-args`) and `--poke FRAME:1F8001xx=B` (scratchpad). Fixed: the A00 net
  climb (an overlay function called by its address name got no forwarded `$a0`: arities by address over every
  program) and char / short results read wider by native callers (asm wrappers that extend al / ax, gen_t2.py
  `narrow_wrapper`); `void` definitions whose result a caller reads stay interpreted (`void_results_used`). Audio: the XA queue starts 70 ms ahead, the viewer's rate follows its ring (within 2 %);
  underruns are logged (`[port] audio: XA queue ran dry`, `tomba2-view: audio underrun #N`).
  Stage 6 (docs/PORT.md §0.5): `--debug-menu` (Select+L1+R1 or F1: noclip, fly, infinite vitality, max AP, warp
  area / spawn, info overlay, speed; launcher `debug_menu=1`), `--noclip`, `--debug-warp FRAME:AREA:SPAWN` (AREA hex:
  every area A00..A0L is reachable headless for tests, e.g. after the Load Game route from the user's card); all
  inert without the option. Warp = 0x800BF83A area << 8 | arrival, 0x800BF839 = 1, 0x1F800236 = 7.
- PC launcher: tools/port_launcher.py (Qt, look = Tomba! 2's pause menu, painted in code; its few sprites and the icon (the Crying Fruit) are read from the player's disc by tools/launcher_art.py, never committed; tests in tools/test_port_launcher.py, exe by .github/workflows/launcher-exe.yml, `LAUNCHER_EXE=` of tools/port_win_package.sh; docs/PORT.md §0.2.1).
- Releases (Windows, Linux, Android): docs/PORT.md §0.10; `.github/workflows/release.yml` publishes when `VERSION` changes on master: only after the owner's yes.
  No run of the disc's instructions in port/, search patterns included (compare a hash): `tools/scan_game_data.py` stops the release.
- 60 pictures a second (`--fps60`, `mid_` dumps): docs/PORT.md §0.2.4. Cheats (`--cheats hp,ap,robe,jump,noclip`), the save format and `tools/tomba2_save.py CARD.mcd [BLOCK ap=N item.ID=N event.ID=0-2 -o OUT.mcd]`: §0.2.5.
- HD textures (`--texture-pack DIR`, `--dump-textures DIR`), RetroArch shaders (`--shader PRESET`), movies (`--movies` / `--skip-movies`; off without a window), discs edited
  with Tomba2Edit (runtime/modcheck.c): docs/PORT.md §0.2.6-0.2.9.
- The picture never slows the game: internal resolution / 60 fps step down by themselves (`shims/gpu_pace.inc`, `--no-auto-res`), N x drawing is threaded in the wasm builds; code that
  writes to VRAM inside a drawing list calls `hd_flush()` first (docs/PORT.md §0.2.10).
- Internal resolution (`--internal-res 1-4`), picture filters (`--filter`), rewind (`--rewind-mb 64`, `--pad-script F:rewind:LEN`): docs/PORT.md §0.2.3. New port state goes
  into its file's `port_*_rw`; no large static arrays (the Windows image must end below 0x1F800000).
- Spanish disc (SCES-02687) in the port: docs/PORT.md §0.11. Its own code is interpreted; `port/runtime/version_es.inc` maps addresses
  (`python3 -I tools/port_vermap.py es --write`). A game address written in port/ must be `PORT_VA(0x...)` and listed in that tool (DATA / HOOKS).
- Japanese demo (PAPX-90096): docs/DEMO_JP.md; in the port docs/PORT.md §0.11.1 (`tools/port_vermap.py jpdemo --write`, `tools/port_kanji.py`; the BIOS font's letters).
- Launcher fonts (PC and Android): `port/fonts`, docs/PORT.md §0.2.1.
- Widescreen (docs/PORT.md §0.7): `--widescreen 16:9` (launcher: Graphics > Shape); faces too close to the camera are cut into pieces (`port_ws_near`); gen_t2.py widens the screen-X culls,
  view cones and sky tiles of native C, mips_interp.c those of retail code; packet buffers move to 0x80800000.
- 64-bit / ARM port (docs/PORT.md §0.8): `python3 port/wasm/build.py [--from STEP] [--until STEP]` -> `build/wasm/tomba2w`
  (gen_t2.py `PORT_ARCH=wasm`, clang wasm32, link_ir.py, wasm2c 1.0.36, patch_w2c.py, host.c). Compare its frames with an
  i386 build whose gpu.c has `-msse2 -mfpmath=sse` (x87 rounds some pixels differently).
- Before a port / wasm / Android build: `tools/build.py` must say 29 OK (else stale ELF files are used silently).
- Android app (docs/PORT.md §0.9): `KEYSTORE=... bash tools/port_android_package.sh OUT.apk [abis]` (port/android; the
  viewer and host.c are shared with the PC and wasm builds: check those after touching them). Never commit the APK, the
  key or the icon. Compressed discs (Android and PC, `tomba2-unpack`): port/tools/unpack/unpack.c; fast forward: bit 1 of the pad word, port/shims/pad.c `port_turbo`; vibration: `--rumble N`, port/shims/pad.c `port_pad_motors`.
- A matched function that waits in an empty loop for a vblank counter must stay interpreted: gen_t2.py `STAY_RETAIL`
  (main(), 2026-12-23: the port hung at frame 3 from round 40 on). After each round build the port and run 200 frames, then 6000 with
  `--no-kuseg`: a new site in its tally is a function that breaks on Windows (gen_t2.py `KUSEG_PARAMS`, STATUS 2026-12-23 (8)).
- Port profile (docs/PORT.md §0.6): `build/port/tomba2 ... --interp-profile F.csv` (per interpreted pc: calls,
  instructions; inert without it), `bash tools/port_profile.sh DIR CARD.mcd [JOBS]` (69 standard runs),
  `python3 -I tools/port_hot.py DIR/*.csv` -> build/port_hot.csv + top per scope; `tools/workqueue.py PROGS --hot
  build/port_hot.csv` puts what the port interprets most first (AGENTS.md "Parallel rounds").
- Reference emulator (docs/EMU.md; Tombi-Decomp's tools/psxemu adapted, HLE at the port's shim boundary with the
  port's timing and virtual disc): `python3 -I tools/emu_run.py --frames N --dump-frames DIR [--dump-every K]
  [--dump-vram] [--ram-at F,...] [--dump-packets all|F,...] [--pad-script ...] [--save-state F | --load-state F]
  [--port-math ratan2,SquareRoot0]` (the port's dump names; RAM dumps = 2 MB RAM + 1 KB scratchpad);
  `python3 -I tools/emu_compare.py --route title|attract|a00 [--ram-at F,...] [--packets-at F,...]` (port vs
  emulator per frame: pixels + diff images, VRAM, first differing GP0 packet, named RAM ranges, BIN/ loads;
  build/emu_compare/<route>/report.txt; RAM / packets from the unchanged port through gdb, tools/emu_portdump.py);
  `python3 -I tools/emu_shimcheck.py` (the port's libgte shims vs retail on random inputs). CPython ~5 M
  instructions/s (gameplay 5-8 frames/s; pypy is 10x slower). Found 2026-11-28: the port's ratan2, SquareRoot0 and
  RotMatrix shims differ from retail (attract frame 1216 onwards).
- `python3 -I tools/gen_configs.py game/usa [--force] [--out config/eu]`: regenerates the first configs (keeps hand-made ones without --force).
