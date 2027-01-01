# Third-party notices

- Function names in `config/symbol_addrs_*.txt` marked `// t2e`, and most of the 2817 given on 2026-12-31, come from
  [Tomba2Edit](https://github.com/SiergiejW/Tomba2Edit) by SiergiejW and the
  [Tomba Club](https://tomba.club) community research it builds on (docs/TOMBA2EDIT.md). Tomba2Edit is MIT
  licensed, Copyright (c) 2026 SiergiejW; names and facts are used with credit, no code is copied.
- Names marked `// ghidra` in `config/symbol_addrs_*.txt`, the structs and enums of `include/t2research.h`, the
  `GR:` field comments of `include/actor.h` and `docs/ghidra_comments.tsv` come from the Tomba! 2 research Ghidra
  database by Tramontane, RiSNFoX and their Ghidra server team, used with their permission (2026-12-02) and
  credited here (docs/GHIDRA_RESEARCH.md). Their decompiler output is not part of the repo.
- Psy-Q library identification uses the signatures of
  [lab313ru/psx_psyq_signatures](https://github.com/lab313ru/psx_psyq_signatures) (fetched at build time, not stored).
- Tools adapted from [Tombi-Decomp](https://github.com/afsenovilla/Tombi-Decomp) (MIT, "afsenovilla and
  Tombi-Decomp contributors"). Game C adapted from its matched C says so in a comment above the function
  (`src/main/main.c` f_AdvanceActorTimedFrameSequence, from its src/AnimAdvance.c).
- The native port (`port/`) is adapted from Tombi-Decomp's `port/` and `port2/` (MIT, same author and contributors):
  the runtime (i386 address space, MIPS interpreter, threads, GTE), the software GPU, the Psy-Q shims, the SDL2
  viewer (`port/tools/view/tomba2_view.c`, its RetroArch shader reader `view_*.inc`), the software MDEC and movie streaming (`port/shims/mdec.c`,
  `movie.inc`), the texture packs (`port/shims/texpack.inc`), the window (`port/runtime/window.c`), the memory card (`port/shims/card.c`), the Win32
  runtime (`port/runtime/sys_win32_i386.c`, `port/cmake/mingw-i686.cmake`), the software SPU and libsnd (`port/shims/sound.c`) and the generator design; each file says what it took (docs/PORT.md §3).
- The reference emulator (`tools/psxemu/`: `cpu.py`, `gte.py`, `gpu.py` copied, `machine.py` adapted, and
  `tools/test_psxemu.py`) is Tombi-Decomp's `tools/psxemu` (MIT, same author and contributors); each file says what it
  took (docs/EMU.md).
- The Android app (`port/android`): `TouchPad`, `TouchEditActivity`, `PadMap` and `Immersive` are adapted from
  Tombi-Decomp's app (MIT, same author and contributors). It is built with SDL 2.30.11 (zlib licence), whose source is not
  in this repository, and runs the output of [wabt](https://github.com/WebAssembly/wabt)'s wasm2c 1.0.36 (Apache-2.0).
- The reader of compressed discs of the app and the PC launcher (`port/tools/unpack/unpack.c`) is adapted from Tombi-Decomp's too and uses two vendored
  libraries (each with its `VENDORED.txt`): the [LZMA SDK](https://www.7-zip.org/sdk.html) (`port/third_party/lzma-7z`,
  public domain, Igor Pavlov) and [libchdr](https://github.com/rtissera/libchdr) (`port/third_party/libchdr`,
  BSD-3-Clause, with its copies of miniz (MIT), zstd (BSD-3-Clause), dr_flac and the LZMA SDK (public domain)).
- The Japanese characters of the demo disc (`port/runtime/kanji_font.inc`) are X.Org's `jiskan16` (font-jis-misc: "from JIS X 9051-1984, by permission to use").
- The launchers' fonts (`port/fonts`, from [Google Fonts](https://github.com/google/fonts)): Chewy (Sideshow, Apache-2.0,
  unchanged) and Grandstander (The Grandstander Project Authors, SIL OFL 1.1; two static weights with a taller line). The
  licences are beside them and go into the APK and the launcher executable.
- The Windows release zip (built by `tools/port_win_package.sh`, never committed) carries `SDL2.dll` from
  [SDL 2.30.11](https://github.com/libsdl-org/SDL) (zlib licence, Sam Lantinga; its LICENSE.txt goes into the zip as
  LICENSE-SDL2.txt). `port/tools/launcher/tomba2_launcher.c` plays the role of Tombi-Decomp's launcher (MIT);
  `tools/port_launcher.py` and parts of `tools/launcher_look.py` are adapted from its `tools/port_launcher.py` (MIT, same author).
  The Windows launcher executable bundles Python (PSF licence) and Qt / PySide6 (LGPL v3).
- RetroArch shader presets are not part of this repository or the releases: the launchers download libretro's
  [GLSL shaders](https://github.com/libretro/glsl-shaders) and [Hari's 1080p pack](https://github.com/Hari-82/Hari-1080p-Shaders-Pack) when the
  player asks for them (each under its own licence). `tools/shader_presets.py`, `tools/launcher_shaders.py` and the app's `Shaders`, `ShaderActivity` are
  adapted from Tombi-Decomp (MIT, same author).
- Library C (files under `src/*/psyq/`) is adapted from these MIT-licensed decompilations of Sony's Psy-Q libraries;
  each file says where it came from (`// Source: ...`):
  [psx_tomba](https://github.com/hansbonini/psx_tomba) (MIT per its README; its base headers are fetched into
  `include/pt/` at set-up time), [psyz](https://github.com/Xeeynamo/psyz) (MIT) and
  [psy-q-decomp](https://github.com/sozud/psy-q-decomp) (MIT, "the psy-q-decomp contributors").
