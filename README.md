<p align="center"><img src="docs/logo.png" alt="Tombi! 2" width="350">&nbsp;<img src="docs/logo_us.png" alt="Tomba! 2: The Evil Swine Return" width="350"></p>

# Tombi! 2 / Tomba! 2: The Evil Swine Return decomp

[![Platform](https://img.shields.io/badge/platform-PlayStation-003791)](#building)
[![Compiler](https://img.shields.io/badge/compiler-GCC%202.8.1%20%2B%20maspsx-orange)](docs/COMPILER.md)
[![Matching](https://img.shields.io/badge/build-byte--identical-brightgreen)](#building)

A work-in-progress **matching decompilation** of *Tombi! 2* (*Tomba! 2: The Evil Swine Return* in North America,
*Tombi! 2: Contra los cerdiablos* in Spain), Whoopee Camp, PlayStation, 1999: the game's code rewritten as C that
compiles, with the original compiler, into exactly the machine code on the disc.

It follows the method and the tools of [Tombi-Decomp](https://github.com/afsenovilla/Tombi-Decomp), the first
game, fully matched and ported to PC and Android. A native port of the second game is in beta; the
decompilation comes first and stays byte for byte.

> This repository contains no game data, executables, disc images or Sony SDK files.
> You need your own legally obtained copy of the game; the build reads it from `game/`.

## Play the port (beta)

For Windows, Linux and Android: [releases](https://github.com/afsenovilla/2Tombi2Decomp/releases). It needs your own disc image
of the USA version (SCUS-94454) or the Spanish one (SCES-02687). Every option: [docs/PORT.md](docs/PORT.md).

## Progress

Reference version: USA, *Tomba! 2* (SCUS-94454). A function counts as done when its C compiles to exactly the
bytes of the disc; everything else is still built from the original assembly, so the whole game rebuilds
byte-identical at every step.

<!-- progress:start -->
**Whole game: 100.0 % of the code matches byte for byte** (2827992 of 2827992 bytes, 7011 of 7011 functions; 2026-12-31).

| Part | Functions | Bytes | Matching (bytes) |
|---|---:|---:|---|
| 1. Psy-Q library (MAIN + boot) | 877 / 877 | 174528 / 174528 | 🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩 100.0 % |
| 2. MAIN.EXE engine | 1168 / 1168 | 408928 / 408928 | 🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩 100.0 % |
| 3. boot + game/demo/opn/sop/crd | 152 / 152 | 70604 / 70604 | 🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩 100.0 % |
| 4a. small areas a0g-a0j | 158 / 158 | 61632 / 61632 | 🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩 100.0 % |
| 4b. medium areas + bosses | 1019 / 1019 | 502332 / 502332 | 🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩 100.0 % |
| 4c. big areas a00-a08 | 3637 / 3637 | 1609968 / 1609968 | 🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩 100.0 % |

<details>
<summary><b>Per program</b> (game code, without the Psy-Q library)</summary>

| Program | Functions | Bytes | Matching (bytes) |
|---|---:|---:|---|
| SCUS_944.54: boot | 12 / 12 | 3256 / 3256 | 🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩 100.0 % |
| MAIN.EXE: engine | 1168 / 1168 | 408928 / 408928 | 🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩 100.0 % |
| GAME.BIN | 33 / 33 | 11236 / 11236 | 🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩 100.0 % |
| DEMO.BIN | 15 / 15 | 5152 / 5152 | 🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩 100.0 % |
| OPN.BIN: opening | 16 / 16 | 12860 / 12860 | 🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩 100.0 % |
| SOP.BIN | 41 / 41 | 14328 / 14328 | 🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩 100.0 % |
| CRD.BIN: credits | 35 / 35 | 23772 / 23772 | 🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩 100.0 % |
| A00.BIN: area overlay | 511 / 511 | 247424 / 247424 | 🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩 100.0 % |
| A01.BIN: area overlay | 406 / 406 | 173892 / 173892 | 🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩 100.0 % |
| A02.BIN: area overlay | 305 / 305 | 122524 / 122524 | 🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩 100.0 % |
| A03.BIN: area overlay | 43 / 43 | 35128 / 35128 | 🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩 100.0 % |
| A04.BIN: area overlay | 474 / 474 | 218464 / 218464 | 🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩 100.0 % |
| A05.BIN: area overlay | 470 / 470 | 200480 / 200480 | 🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩 100.0 % |
| A06.BIN: area overlay | 519 / 519 | 227456 / 227456 | 🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩 100.0 % |
| A07.BIN: area overlay | 373 / 373 | 159552 / 159552 | 🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩 100.0 % |
| A08.BIN: area overlay | 536 / 536 | 225048 / 225048 | 🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩 100.0 % |
| A09.BIN: area overlay | 51 / 51 | 20364 / 20364 | 🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩 100.0 % |
| A0A.BIN: area overlay | 133 / 133 | 64328 / 64328 | 🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩 100.0 % |
| A0B.BIN: area overlay | 107 / 107 | 61368 / 61368 | 🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩 100.0 % |
| A0C.BIN: area overlay | 121 / 121 | 63832 / 63832 | 🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩 100.0 % |
| A0D.BIN: area overlay | 106 / 106 | 57812 / 57812 | 🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩 100.0 % |
| A0E.BIN: area overlay | 114 / 114 | 60716 / 60716 | 🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩 100.0 % |
| A0F.BIN: area overlay | 140 / 140 | 71340 / 71340 | 🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩 100.0 % |
| A0G.BIN: area overlay | 38 / 38 | 16684 / 16684 | 🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩 100.0 % |
| A0H.BIN: area overlay | 35 / 35 | 13488 / 13488 | 🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩 100.0 % |
| A0I.BIN: area overlay | 33 / 33 | 14624 / 14624 | 🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩 100.0 % |
| A0J.BIN: area overlay | 52 / 52 | 16836 / 16836 | 🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩 100.0 % |
| A0K.BIN: area overlay | 138 / 138 | 61688 / 61688 | 🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩 100.0 % |
| A0L.BIN: area overlay | 109 / 109 | 40884 / 40884 | 🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩 100.0 % |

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
