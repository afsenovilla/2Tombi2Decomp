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
**Whole game: 76.5 % of the code matches byte for byte** (2163344 of 2827992 bytes, 6240 of 7011 functions; 2026-12-09).

| Part | Functions | Bytes | Matching (bytes) |
|---|---:|---:|---|
| 1. Psy-Q library (MAIN + boot) | 756 / 873 | 98136 / 174272 | 🟩🟩🟩🟩🟩🟩⬜⬜⬜⬜ 56.3 % |
| 2. MAIN.EXE engine | 1093 / 1169 | 331788 / 409140 | 🟩🟩🟩🟩🟩🟩🟩🟩⬜⬜ 81.1 % |
| 3. boot + game/demo/opn/sop/crd | 131 / 153 | 51436 / 70648 | 🟩🟩🟩🟩🟩🟩🟩⬜⬜⬜ 72.8 % |
| 4a. small areas a0g-a0j | 155 / 158 | 59500 / 61632 | 🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩 96.5 % |
| 4b. medium areas + bosses | 919 / 1020 | 410928 / 502332 | 🟩🟩🟩🟩🟩🟩🟩🟩⬜⬜ 81.8 % |
| 4c. big areas a00-a08 | 3186 / 3638 | 1211556 / 1609968 | 🟩🟩🟩🟩🟩🟩🟩🟩⬜⬜ 75.3 % |

<details>
<summary><b>Per program</b> (game code, without the Psy-Q library)</summary>

| Program | Functions | Bytes | Matching (bytes) |
|---|---:|---:|---|
| SCUS_944.54: boot | 8 / 13 | 876 / 3300 | 🟩🟩🟩⬜⬜⬜⬜⬜⬜⬜ 26.5 % |
| MAIN.EXE: engine | 1093 / 1169 | 331788 / 409140 | 🟩🟩🟩🟩🟩🟩🟩🟩⬜⬜ 81.1 % |
| GAME.BIN | 28 / 33 | 6636 / 11236 | 🟩🟩🟩🟩🟩🟩⬜⬜⬜⬜ 59.1 % |
| DEMO.BIN | 13 / 15 | 3696 / 5152 | 🟩🟩🟩🟩🟩🟩🟩⬜⬜⬜ 71.7 % |
| OPN.BIN: opening | 13 / 16 | 9568 / 12860 | 🟩🟩🟩🟩🟩🟩🟩⬜⬜⬜ 74.4 % |
| SOP.BIN | 39 / 41 | 13552 / 14328 | 🟩🟩🟩🟩🟩🟩🟩🟩🟩⬜ 94.6 % |
| CRD.BIN: credits | 30 / 35 | 17108 / 23772 | 🟩🟩🟩🟩🟩🟩🟩⬜⬜⬜ 72.0 % |
| A00.BIN: area overlay | 494 / 511 | 224372 / 247424 | 🟩🟩🟩🟩🟩🟩🟩🟩🟩⬜ 90.7 % |
| A01.BIN: area overlay | 397 / 406 | 157708 / 173892 | 🟩🟩🟩🟩🟩🟩🟩🟩🟩⬜ 90.7 % |
| A02.BIN: area overlay | 303 / 306 | 119500 / 122524 | 🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩 97.5 % |
| A03.BIN: area overlay | 37 / 43 | 21568 / 35128 | 🟩🟩🟩🟩🟩🟩⬜⬜⬜⬜ 61.4 % |
| A04.BIN: area overlay | 362 / 474 | 131132 / 218464 | 🟩🟩🟩🟩🟩🟩⬜⬜⬜⬜ 60.0 % |
| A05.BIN: area overlay | 377 / 470 | 130104 / 200480 | 🟩🟩🟩🟩🟩🟩⬜⬜⬜⬜ 64.9 % |
| A06.BIN: area overlay | 421 / 519 | 146808 / 227456 | 🟩🟩🟩🟩🟩🟩⬜⬜⬜⬜ 64.5 % |
| A07.BIN: area overlay | 325 / 373 | 111924 / 159552 | 🟩🟩🟩🟩🟩🟩🟩⬜⬜⬜ 70.1 % |
| A08.BIN: area overlay | 470 / 536 | 168440 / 225048 | 🟩🟩🟩🟩🟩🟩🟩⬜⬜⬜ 74.8 % |
| A09.BIN: area overlay | 48 / 51 | 17908 / 20364 | 🟩🟩🟩🟩🟩🟩🟩🟩🟩⬜ 87.9 % |
| A0A.BIN: area overlay | 121 / 133 | 55388 / 64328 | 🟩🟩🟩🟩🟩🟩🟩🟩🟩⬜ 86.1 % |
| A0B.BIN: area overlay | 97 / 107 | 52896 / 61368 | 🟩🟩🟩🟩🟩🟩🟩🟩🟩⬜ 86.2 % |
| A0C.BIN: area overlay | 110 / 121 | 54304 / 63832 | 🟩🟩🟩🟩🟩🟩🟩🟩🟩⬜ 85.1 % |
| A0D.BIN: area overlay | 98 / 106 | 48460 / 57812 | 🟩🟩🟩🟩🟩🟩🟩🟩⬜⬜ 83.8 % |
| A0E.BIN: area overlay | 103 / 114 | 48568 / 60716 | 🟩🟩🟩🟩🟩🟩🟩🟩⬜⬜ 80.0 % |
| A0F.BIN: area overlay | 129 / 140 | 59500 / 71340 | 🟩🟩🟩🟩🟩🟩🟩🟩⬜⬜ 83.4 % |
| A0G.BIN: area overlay | 36 / 38 | 14924 / 16684 | 🟩🟩🟩🟩🟩🟩🟩🟩🟩⬜ 89.5 % |
| A0H.BIN: area overlay | 35 / 35 | 13488 / 13488 | 🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩 100.0 % |
| A0I.BIN: area overlay | 33 / 33 | 14624 / 14624 | 🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩 100.0 % |
| A0J.BIN: area overlay | 51 / 52 | 16464 / 16836 | 🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩 97.8 % |
| A0K.BIN: area overlay | 114 / 139 | 41580 / 61688 | 🟩🟩🟩🟩🟩🟩🟩⬜⬜⬜ 67.4 % |
| A0L.BIN: area overlay | 99 / 109 | 32324 / 40884 | 🟩🟩🟩🟩🟩🟩🟩🟩⬜⬜ 79.1 % |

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
