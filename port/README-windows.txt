Tomba! 2: The Evil Swine Return - PC port, Windows build (experimental)
======================================================================

This is a fan-made native port built from the 2tombi2decomp decompilation project. It contains NO game data:
it runs YOUR OWN copy of the game, read straight from a disc image you made of your own disc.

What you need
-------------
- Windows 10 or 11, 64-bit (the game is a 32-bit program that needs the 4 GB address space a 64-bit Windows
  gives it; a 32-bit Windows cannot map the PlayStation memory where the game expects it).
- A disc image of Tomba! 2: The Evil Swine Return, USA version (SCUS-94454), or of the Spanish
  Tombi! 2: Contra los cerdiablos (SCES-02687), or of the Japanese demo,
  Tomba! The Wild Adventures (PAPX-90096):
  a raw .bin (with or without its .cue), an .img, or an .iso. A raw .bin/.cue is best: an .iso has no
  music or voices (the XA audio is not in a 2048-byte image). The other European "Tombi! 2" discs are
  not supported yet: the port says so if you pick one.
- A .chd, or a .zip or .7z with the image inside, works too: the launcher unpacks it once (about 400 MB, in its
  "disc" folder; the file you picked is not needed after that). Unpack other archives (.rar...) first.

Starting the game
-----------------
1. Unzip this whole folder anywhere you can write to (Desktop, Documents, a games folder).
2. Double-click tomba2-launcher.exe.
3. The first time, press Browse and pick your disc image (.cue, .bin, .img, .iso, .chd, .zip or .7z), or drop the file on the
   window. The launcher checks it and remembers it.
4. Press Play. The other pages have the window size, the shape of the picture (widescreen), the renderer, the keyboard, the controller, the debug menu and the log;
   the launcher is in English and Spanish (top right).

The game window opens; closing it (or Escape) quits. Your memory cards are saved in the "saves" folder next
to the launcher (tomba2_mc0.mcd, tomba2_mc1.mcd: the usual 128 KB card format of PlayStation emulators).
You can import and export cards on the Extras page.
The launcher's settings are in tomba2-launcher.json and the game's log in tomba2.log, in the same folder
(or in %APPDATA%\Tomba2-port if the folder is not writable). If something goes wrong, the launcher shows
the error and tomba2.log has the details.

Windows SmartScreen may warn about an unknown program the first time ("More info" -> "Run anyway"): the
executables are not signed.

Controls
--------
Keyboard              PlayStation
  Arrow keys          D-pad
  X                   Cross
  Z                   Square
  S                   Triangle
  D                   Circle
  Q / W               L1 / R1
  A / E               L2 / R2
  Return              Start
  Backspace           Select
  Tab (held)          fast forward (up to 3x)
  C (held)            rewind, if it is on (launcher: Controls)
  F1                  debug menu (only if it is enabled, below)
  F                   window size (2x / 3x)
  F11                 fullscreen on / off
  F12                 screenshot (tomba2_shot_000.bmp, ... next to the launcher)
  Escape              quit

A game controller (Xbox / XInput and most others) works too: d-pad or left stick, A = Cross, B = Circle,
X = Square, Y = Triangle, LB / RB = L1 / R1, LT / RT = L2 / R2, Start, Back = Select,
right stick pressed (R3) and held = fast forward. Left stick pressed (L3) = rewind, if it is on. The keys and the buttons can be changed on the launcher's Controls page.

The launcher also has cheats (Extras), an editor of saved games (Play > Edit, it keeps the card as it was as .bak1, .bak2...) and
60 pictures a second (Graphics, experimental).

Shaders, HD textures and edited discs
-------------------------------------
Graphics > Shaders has RetroArch's shaders, from a clean smoothing to a whole CRT, with a preview made from your game. They are
not part of the port: the launcher downloads them (26 MB) when you press the button.
Graphics > HD textures takes a folder of images made to replace the game's; none comes with the port. To make a pack, switch on
"save the game's textures", play, and redraw the PNG files at 2x, 4x or 8x under the same names.
Discs edited with Tomba2Edit (USA version) work: pick the edited .bin / .cue. The changes to the code run a little slower.

New versions
------------
When it opens, the launcher asks GitHub whether there is a newer version and shows a link at the top. It sends nothing
about you or the game, and downloads nothing by itself. The Play page has a box to turn it off.

Options (advanced)
------------------
The picture and control options are on the launcher's Graphics and Controls pages; "Additional options"
(Debug menu page) adds any other tomba2.exe option. tomba2.exe can also be run from a command prompt: tomba2.exe --disc "D:\Games\Tomba2.cue"
--window (tomba2.exe --help lists the options).

Debug menu (testing)
--------------------
Enable it on the launcher's Debug page (or run tomba2.exe with --debug-menu). In the game, Select+L1+R1
(Backspace+Q+W) or F1 opens it: Up / Down pick a line, Left / Right change a value (L2 held: by 10), Cross
applies, Triangle or Start closes. Lines: noclip (terrain walls), fly (d-pad moves Tomba, L1 / R1 up and down,
Cross held = fast), infinite vitality, max AP, warp to any area (A00-A0L) and arrival point, an info overlay
(frame, vblanks per second, area, Tomba's position), speed normal / slow / fast. A warp skips the story: the
area's events may not be set up as in a real playthrough.

Widescreen
----------
The game fills the shape of your screen (16:9, 16:10, 21:9...): it shows more of the scene at the sides, nothing is
stretched. The title, the menus and the pictures between scenes stay 4:3. At the end of some levels you may see
where the scenery stops. For the original picture choose 4:3 on the launcher's Graphics page.

What works, what does not (yet)
-------------------------------
Works: the title screen, the attract demos, New Game into the first area (A00) and free play there, music,
voices and sound effects, saving and loading on the memory cards. Most of the game's code is native, the
rest runs in a built-in interpreter of the original code. The logo, intro and ending movies play (Start skips them). Later areas are not tested much
yet, and nobody has played it from start to end: if the game stops, the launcher shows the error; please report it with tomba2.log.

Report a problem
----------------
Please send:
- tomba2.log (next to the launcher, or in %APPDATA%\Tomba2-port): it names your Windows graphics driver
  (the "tomba2-view:" lines), the disc image and where the game was; if the sound stutters, its
  "audio underrun" / "XA queue ran dry" lines say when and why;
- screenshots of what looks wrong: F12 in the game window (tomba2_shot_NNN.bmp next to the launcher),
  or Print Screen / Win+Shift+S;
- what you did just before (area, menu, how long you played), and your saves folder if it is about saving.

Credits and licences
--------------------
The port's code comes from the 2tombi2decomp project and its sister project for the first game
(Tombi-Decomp), MIT licence. SDL2 (SDL2.dll, the window, sound and controllers) is (c) Sam Lantinga,
zlib licence (see LICENSE-SDL2.txt). The launcher is made with Python
and Qt (PySide6, LGPL v3, https://www.qt.io). Tomba! 2 is (c) Whoopee Camp / Sony Computer Entertainment; this port
contains none of its data. tomba2-unpack uses the LZMA SDK (public domain) and libchdr (LICENSE-libchdr.txt).
