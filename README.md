<p align="center"><img src="docs/logo.png" alt="Tombi! 2" width="350">&nbsp;<img src="docs/logo_us.png" alt="Tomba! 2: The Evil Swine Return" width="350"></p>

# Tombi! 2 / Tomba! 2: The Evil Swine Return decomp

[![Platform](https://img.shields.io/badge/platform-PlayStation-003791)](#building)
[![Compiler](https://img.shields.io/badge/compiler-GCC%202.8.1%20%2B%20maspsx-orange)](docs/COMPILER.md)
[![Matching](https://img.shields.io/badge/build-byte--identical-brightgreen)](#building)

A work-in-progress **matching decompilation** of *Tombi! 2* (*Tomba! 2: The Evil Swine Return* in North America,
*Tombi! 2: Contra los cerdiablos* in Spain), Whoopee Camp, PlayStation, 1999: the game's code rewritten as C that
compiles, with the original compiler, into exactly the machine code on the disc.

It follows the method and the tools of [Tombi-Decomp](https://github.com/afsenovilla/Tombi-Decomp), the first
game, fully matched and ported to PC and Android. A native port of the second game is the long-term goal; the
decompilation comes first and stays byte for byte.

> This repository contains no game data, executables, disc images or Sony SDK files.
> You need your own legally obtained copy of the game; the build reads it from `game/`.

## Progress

Reference version: USA, *Tomba! 2* (SCUS-94454). A function counts as done when its C compiles to exactly the
bytes of the disc; everything else is still built from the original assembly, so the whole game rebuilds
byte-identical at every step.

<!-- progress:start -->
**Whole game: 80.2 % of the code matches byte for byte** (2266748 of 2827992 bytes, 6443 of 7011 functions; 2026-12-22).

| Part | Functions | Bytes | Matching (bytes) |
|---|---:|---:|---|
| 1. Psy-Q library (MAIN + boot) | 756 / 873 | 98136 / 174272 | 🟩🟩🟩🟩🟩🟩⬜⬜⬜⬜ 56.3 % |
| 2. MAIN.EXE engine | 1109 / 1169 | 337672 / 409140 | 🟩🟩🟩🟩🟩🟩🟩🟩⬜⬜ 82.5 % |
| 3. boot + game/demo/opn/sop/crd | 136 / 153 | 53220 / 70648 | 🟩🟩🟩🟩🟩🟩🟩🟩⬜⬜ 75.3 % |
| 4a. small areas a0g-a0j | 156 / 158 | 59872 / 61632 | 🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩 97.1 % |
| 4b. medium areas + bosses | 946 / 1020 | 422584 / 502332 | 🟩🟩🟩🟩🟩🟩🟩🟩⬜⬜ 84.1 % |
| 4c. big areas a00-a08 | 3340 / 3638 | 1295264 / 1609968 | 🟩🟩🟩🟩🟩🟩🟩🟩⬜⬜ 80.5 % |

<details>
<summary><b>Per program</b> (game code, without the Psy-Q library)</summary>

| Program | Functions | Bytes | Matching (bytes) |
|---|---:|---:|---|
| SCUS_944.54: boot | 9 / 13 | 996 / 3300 | 🟩🟩🟩⬜⬜⬜⬜⬜⬜⬜ 30.2 % |
| MAIN.EXE: engine | 1109 / 1169 | 337672 / 409140 | 🟩🟩🟩🟩🟩🟩🟩🟩⬜⬜ 82.5 % |
| GAME.BIN | 29 / 33 | 7008 / 11236 | 🟩🟩🟩🟩🟩🟩⬜⬜⬜⬜ 62.4 % |
| DEMO.BIN | 14 / 15 | 4212 / 5152 | 🟩🟩🟩🟩🟩🟩🟩🟩⬜⬜ 81.8 % |
| OPN.BIN: opening | 13 / 16 | 9568 / 12860 | 🟩🟩🟩🟩🟩🟩🟩⬜⬜⬜ 74.4 % |
| SOP.BIN | 41 / 41 | 14328 / 14328 | 🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩 100.0 % |
| CRD.BIN: credits | 30 / 35 | 17108 / 23772 | 🟩🟩🟩🟩🟩🟩🟩⬜⬜⬜ 72.0 % |
| A00.BIN: area overlay | 498 / 511 | 226848 / 247424 | 🟩🟩🟩🟩🟩🟩🟩🟩🟩⬜ 91.7 % |
| A01.BIN: area overlay | 398 / 406 | 159180 / 173892 | 🟩🟩🟩🟩🟩🟩🟩🟩🟩⬜ 91.5 % |
| A02.BIN: area overlay | 304 / 306 | 120788 / 122524 | 🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩 98.6 % |
| A03.BIN: area overlay | 37 / 43 | 21568 / 35128 | 🟩🟩🟩🟩🟩🟩⬜⬜⬜⬜ 61.4 % |
| A04.BIN: area overlay | 409 / 474 | 153340 / 218464 | 🟩🟩🟩🟩🟩🟩🟩⬜⬜⬜ 70.2 % |
| A05.BIN: area overlay | 391 / 470 | 135140 / 200480 | 🟩🟩🟩🟩🟩🟩🟩⬜⬜⬜ 67.4 % |
| A06.BIN: area overlay | 455 / 519 | 164240 / 227456 | 🟩🟩🟩🟩🟩🟩🟩⬜⬜⬜ 72.2 % |
| A07.BIN: area overlay | 337 / 373 | 118056 / 159552 | 🟩🟩🟩🟩🟩🟩🟩⬜⬜⬜ 74.0 % |
| A08.BIN: area overlay | 511 / 536 | 196104 / 225048 | 🟩🟩🟩🟩🟩🟩🟩🟩🟩⬜ 87.1 % |
| A09.BIN: area overlay | 49 / 51 | 18416 / 20364 | 🟩🟩🟩🟩🟩🟩🟩🟩🟩⬜ 90.4 % |
| A0A.BIN: area overlay | 127 / 133 | 58204 / 64328 | 🟩🟩🟩🟩🟩🟩🟩🟩🟩⬜ 90.5 % |
| A0B.BIN: area overlay | 98 / 107 | 53216 / 61368 | 🟩🟩🟩🟩🟩🟩🟩🟩🟩⬜ 86.7 % |
| A0C.BIN: area overlay | 112 / 121 | 55164 / 63832 | 🟩🟩🟩🟩🟩🟩🟩🟩🟩⬜ 86.4 % |
| A0D.BIN: area overlay | 99 / 106 | 48920 / 57812 | 🟩🟩🟩🟩🟩🟩🟩🟩⬜⬜ 84.6 % |
| A0E.BIN: area overlay | 105 / 114 | 49260 / 60716 | 🟩🟩🟩🟩🟩🟩🟩🟩⬜⬜ 81.1 % |
| A0F.BIN: area overlay | 134 / 140 | 61096 / 71340 | 🟩🟩🟩🟩🟩🟩🟩🟩🟩⬜ 85.6 % |
| A0G.BIN: area overlay | 36 / 38 | 14924 / 16684 | 🟩🟩🟩🟩🟩🟩🟩🟩🟩⬜ 89.5 % |
| A0H.BIN: area overlay | 35 / 35 | 13488 / 13488 | 🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩 100.0 % |
| A0I.BIN: area overlay | 33 / 33 | 14624 / 14624 | 🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩 100.0 % |
| A0J.BIN: area overlay | 52 / 52 | 16836 / 16836 | 🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩 100.0 % |
| A0K.BIN: area overlay | 122 / 139 | 45468 / 61688 | 🟩🟩🟩🟩🟩🟩🟩⬜⬜⬜ 73.7 % |
| A0L.BIN: area overlay | 100 / 109 | 32840 / 40884 | 🟩🟩🟩🟩🟩🟩🟩🟩⬜⬜ 80.3 % |

</details>
<!-- progress:end -->

The library part is Sony's Psy-Q 4.4 code linked into the game (`src/<prog>/psyq/`), counted together with the
library functions kept as assembly on purpose (they were written in assembly). Updated with
`python3 -I tools/readme_progress.py`.

## Releases

| Release | Serial | Status |
|---|---|---|
| USA, *Tomba! 2: The Evil Swine Return* (reference) | SCUS-94454 | all 29 programs rebuild byte-identical; C in progress (above) |
| Europe, *Tombi! 2* | SCES-02147 | all 29 programs rebuild byte-identical (`--version eu`); ~96 % of the USA functions found in it |
| Spain, *Tombi! 2: Contra los cerdiablos* | SCES-02687 | ~96 % of the USA functions found in it |

The 29 programs: the boot executable, `MAIN.EXE` (the engine), the area overlays `A00`..`A0L` and the `GAME`,
`DEMO`, `OPN`, `SOP` and `CRD` overlays ([docs/DISCS.md](docs/DISCS.md)).

## Building

```bash
bash tools/session_bootstrap.sh
```

or by hand: install `binutils-mipsel-linux-gnu`, `pip install -r tools/requirements.txt` and
`pip install --no-deps splat64==0.35.2`, put the disc's files in `game/usa/` (`bash tools/disc_fetch.sh USA` with
`GAME_FILES_URL_T2_USA` set to a link to your copy), then

```bash
python3 tools/build.py
```

Every program prints `OK` when its rebuilt file is byte-identical to the original.

## How the work is done

- `tools/build.py`: splat split, C compiled with the game's compiler (GCC 2.8.1 + ASPSX 2.79 through maspsx),
  link, SHA-1 compared with the disc's file. C `switch` statements reuse the disc's jump tables (`tools/jtbl.py`).
- `tools/ccheck.py`: compile one scratch C file and compare each function with the retail bytes (`--sbs`, or
  `tools/sbs.py`: side-by-side diff of ours and retail); `tools/install_c.py` puts matched functions in place
  (linked-build checked, symbols renamed to the program's names from the relocations).
- `tools/sweep.py` (m2c drafts that match as they are; m2c gets the jump tables), `tools/hillclimb.py` (small
  source transforms that bring drafts closer), `tools/permute.py` (decomp-permuter), `tools/permlines.py`
  (statement-order search over lines marked `//P`), `tools/variants.py` (several variants of one function in a file),
  `tools/magicdiv.py` (the divisor behind a magic-number multiply).
- `tools/dupsweep.py`: the area overlays share many functions; one matched copy is installed in every other copy,
  also when they differ only in constants. `tools/nearcopy.py` does the same for near copies (a few differing
  words, patched constants and offsets) and lists the closest C for hand matching.
- `tools/libsweep.py` and friends: the Psy-Q library, by signature.

## Documents

- [docs/ROADMAP.md](docs/ROADMAP.md): the phases, step by step.
- [docs/STATUS.md](docs/STATUS.md): current state, recipes for hand matching, next steps.
- [docs/DISCS.md](docs/DISCS.md): the three discs, executables, overlays, load addresses, library version.
- [docs/COMPILER.md](docs/COMPILER.md): how the compiler was identified.
- [docs/TOMBA2EDIT.md](docs/TOMBA2EDIT.md): what [Tomba2Edit](https://github.com/SiergiejW/Tomba2Edit) contributed
  (names, formats).
- [docs/GHIDRA_RESEARCH.md](docs/GHIDRA_RESEARCH.md): the names, types and comments of the Tomba! 2 research
  Ghidra database (Tramontane, RiSNFoX and team).
- [docs/PLAN.md](docs/PLAN.md): function counts and the order of work.

## Thanks

[Tomba2Edit](https://github.com/SiergiejW/Tomba2Edit) by SiergiejW for the function names and file formats;
Tramontane, RiSNFoX and their Ghidra server team for the Tomba! 2 research Ghidra database (function and data names,
structs, comments: docs/GHIDRA_RESEARCH.md);
[splat](https://github.com/ethteck/splat), [maspsx](https://github.com/mkst/maspsx),
[m2c](https://github.com/matt-kempster/m2c) and [decomp-permuter](https://github.com/simonlindholm/decomp-permuter).
See [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
