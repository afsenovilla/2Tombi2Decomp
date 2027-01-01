#!/usr/bin/env python3
"""Launcher of the native port (tomba2-launcher.exe, docs/PORT.md "The launcher"): a window to pick the player's own
disc image (also in a .zip, .7z or .chd), set the picture, the keyboard, the controller, the memory cards and the debug menu, and play.  Qt (PySide6), after
Tombi-Decomp's tools/port_launcher.py (MIT, same author), with the look of Tomba! 2's own pause menu (launcher_look.py).  No game data is bundled: tomba2 reads the disc image
itself; the launcher only checks it (the serial in SYSTEM.CNF and the SHA-1 of MAIN.EXE) and builds the command line.

  python3 tools/port_launcher.py                    # from a checkout: runs build/port/tomba2 (Windows: build/port-win/tomba2.exe)
  python3 tools/port_launcher.py --write-ico F.ico  # the icon, for PyInstaller (.github/workflows/launcher-exe.yml)
  python3 tools/port_launcher.py --set-exe-icon EXE DISC   # the exe's icon from the disc (tools/port_win_package.sh)

Settings: tomba2-launcher.json next to the exe (%APPDATA%\\Tomba2-port when that folder is not writable, ~/.config/
tomba2-port from a checkout); the .ini of the first, plain Win32 launcher is read once, so its disc is kept."""
import hashlib, json, os, re, shlex, shutil, struct, subprocess, sys, threading, time, zipfile

try:
    from PySide6.QtCore import Qt, QEvent, QTimer, QUrl
    from PySide6.QtGui import QDesktopServices, QFont, QFontDatabase, QFontMetricsF, QGuiApplication
    from PySide6.QtWidgets import QApplication, QButtonGroup, QCheckBox, QComboBox, QFileDialog, QFrame, QGridLayout, \
        QHBoxLayout, QLabel, QLineEdit, QMainWindow, QMessageBox, QPlainTextEdit, QProgressBar, QPushButton, QScrollArea, \
        QStackedWidget, QStyleFactory, QVBoxLayout, QWidget
except ImportError as _e:
    sys.exit("tomba2 launcher: PySide6 is needed (pip install PySide6-Essentials): %s" % _e)

import launcher_art as A
import launcher_look as L
import launcher_saves
import launcher_shaders
import shader_presets
import tomba2_save
from launcher_look import hbox, wrap_label

MAIN_SHA1 = "f41c4065788e8c838cbd8b22f0fff6d4bc7de49a"     # MAIN.EXE of SCUS-94454 (config/main.yaml, port/runtime/main_port.c)
MAIN_SHA1_ES = "410bd51f07893370bcf4aa7fdc2412afa38ca96a"  # MAIN.EXE of SCES-02687 (port/runtime/version.c)
MAIN_SHA1_DEMO = "3bf5521e1aaaee93811ba19a7ccfeed1d7b04e6d"   # MAIN.EXE of the Japanese demo, whose SYSTEM.CNF names no serial
DEMO = "PAPX-90096"
SERIALS = {"SCUS-94454": "Tomba! 2 USA", "SCES-02687": "Tombi! 2 España", DEMO: "Tomba! The Wild Adventures, demo"}     # what the port runs
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
FROZEN = bool(getattr(sys, "frozen", False))
if FROZEN and sys.platform.startswith("linux"):         # what the launcher starts must not load the exe's own libraries
    _old = os.environ.pop("LD_LIBRARY_PATH_ORIG", None)
    os.environ.pop("LD_LIBRARY_PATH", None)
    if _old:
        os.environ["LD_LIBRARY_PATH"] = _old
with open(os.path.join(getattr(sys, "_MEIPASS", None) or ROOT, "VERSION")) as _f:
    VERSION = _f.read().strip()
CARD_SIZE = 128 * 1024
CARDS = ("tomba2_mc0.mcd", "tomba2_mc1.mcd")               # port/shims/card.c
LANGS = {"en": "English", "es": "Español"}
RENDERERS = ["", "direct3d11", "direct3d12", "direct3d", "opengl", "software"] if os.name == "nt" else ["", "opengl", "software"]
BUTTONS = ["up", "down", "left", "right", "cross", "circle", "square", "triangle",
           "l1", "r1", "l2", "r2", "start", "select", "turbo", "rewind"]
DEFAULT_KEYS = {"up": "Up", "down": "Down", "left": "Left", "right": "Right", "cross": "X", "circle": "D", "square": "Z",
                "triangle": "S", "l1": "Q", "r1": "W", "l2": "A", "r2": "E", "start": "Return", "select": "Backspace", "turbo": "Tab", "rewind": "C"}
# the controller, in SDL's names (port/tools/view/tomba2_view.c default_pad); ";" between several, "" = none
DEFAULT_PAD = {"up": "dpup;lefty-", "down": "dpdown;lefty+", "left": "dpleft;leftx-", "right": "dpright;leftx+", "cross": "a",
               "circle": "b", "square": "x", "triangle": "y", "l1": "leftshoulder", "r1": "rightshoulder", "l2": "lefttrigger+",
               "r2": "righttrigger+", "start": "start", "select": "back", "turbo": "rightstick", "rewind": "leftstick"}
PAD_NAMES = {"leftshoulder": "LB", "rightshoulder": "RB", "lefttrigger+": "LT", "righttrigger+": "RT", "leftstick": "L3",
             "rightstick": "R3", "start": "Start", "back": "Back", "guide": "Guide"}
DEFAULTS = {"language": "en", "disc": "", "save_dir": "", "scale": 3, "fullscreen": False, "shape": "auto", "renderer": "",
            "res": 1, "filter": "sharp", "fps60": False, "rewind": False, "cheat_hp": False, "cheat_ap": False, "cheat_robe": False,
            "cheat_jump": False, "debug_menu": False, "noclip": False, "options": "", "keys": DEFAULT_KEYS, "pad": DEFAULT_PAD,
            "shader": "off", "shader_params": {}, "shader_favs": [], "textures": False, "texture_dir": "", "dump_textures": False}
CHEATS = {"cheat_hp": "hp", "cheat_ap": "ap", "cheat_robe": "robe", "cheat_jump": "jump", "noclip": "noclip"}   # tomba2 --cheats
FILTERS = ["sharp", "smooth", "scanlines", "aperture", "tv"]        # tomba2_view.c --filter
SHAPES = ["auto", "4:3", "16:9", "16:10", "21:9"]
RELEASES = "https://api.github.com/repos/afsenovilla/2Tombi2Decomp/releases?per_page=20"
MIN_IMAGE = 64 << 20                                       # smaller files of an archive are not the disc
PAGES = ["play", "gfx", "controls", "debug", "log"]

TEXT = {
    "en": {
        "title": "Tomba! 2 (PC port)", "nav.play": "Play", "nav.gfx": "Graphics", "nav.controls": "Controls",
        "nav.debug": "Extras", "nav.log": "Log", "uilang": "Launcher language",
        "help.play": "Pick your disc and press Play.",
        "l.shape": "Shape", "shape.auto": "My screen's",
        "l.shapehint": "A wider picture shows more of the scene on both sides; nothing is stretched. The menus and the videos stay 4:3.",
        "help.gfx": "How big the game window is and how the picture looks.",
        "help.controls": "Choose the keys and the buttons of your controller.",
        "help.debug": "Cheats, your saved games, the debug menu and options for tests.",
        "help.log": "What the game said the last time. Copy it if something goes wrong.",
        "c.disc": "Your game", "l.disc": "Your own disc image of Tomba! 2, USA (SCUS-94454) or Spanish (SCES-02687), or of its Japanese demo (PAPX-90096): .cue, .bin, .img, .iso or .chd, or a .zip or .7z with it. "
        "You can also drop the file on this window. An .iso has no music or voices. A compressed one is unpacked once (about 400 MB).",
        "b.cancel": "Cancel", "s.unpacking": "Unpacking the disc… {0} %", "s.cancelled": "Cancelled.", "s.unpackerr": "The disc could not be unpacked: {0}",
        "s.nozip": "There is no disc image (.bin, .img, .iso or .chd) in that file.",
        "s.packed": "The launcher cannot open this kind of archive: unpack it first, or use .zip, .7z or .chd.",
        "s.space": "Not enough room to unpack the disc: {0} MB more are needed.",
        "l.version": "You have version {0}.", "s.newver": "Version {0} is out",
        "b.browse": "Browse…", "b.play": "Play", "b.stop": "Close the game", "b.copylog": "Copy log",
        "s.nodisc": "Pick your disc image.", "s.checking": "Checking the disc…",
        "s.ok": "{1} ({0}), verified.",
        "s.iso": "{1} ({0}), verified. This image has no music or voices (2048-byte sectors): use a .bin / .cue to hear them.",
        "s.missing": "The disc image is not there any more: {0}", "s.notdisc": "Not a PlayStation disc image: {0}",
        "s.other": "This disc is {0}. The port runs Tomba! 2 USA (SCUS-94454), the Spanish Tombi! 2 (SCES-02687) and the Japanese demo (PAPX-90096).",
        "s.patched": "Tomba! 2 USA (SCUS-94454), edited: the changes made to the disc are used.",
        "s.modified": "{0}, but its MAIN.EXE is damaged or from another game: the port cannot run it.",
        "s.running": "Playing… (closing the game window ends it)", "s.ended": "The game was closed.",
        "s.stopped": "The game stopped with an error (code {0}): {1}", "s.nolog": "no message in the log",
        "s.nobin": "The game program is missing: {0}\n\nUnzip the whole archive into one folder.",
        "s.cantrun": "The game could not be started: {0}", "s.copied": "Log copied ({0} lines).",
        "s.badopts": "The additional options have an unclosed quote.",
        "l.starting": "Starting the game…",
        "c.cards": "Saved games", "l.cards": "To save, just save inside the game: there is nothing to set up. This is only for bringing saves in, taking a copy out or changing them "
        "(two memory cards, 128 KB files as the usual emulators use). Folder:", "l.card": "Card {0}", "card.none": "no saved games yet", "card.has": "last saved {0}",
        "b.import": "Import…", "b.export": "Export…", "b.open": "Open folder",
        "q.replace": "Replace memory card {0}? The current one is kept as {1}.",
        "s.badcard": "Not a memory card file (.mcd, .mcr, .mc, .srm or .gme of one 128 KB card).",
        "s.imported": "Memory card {0} imported.", "s.exported": "Memory card {0} exported.", "s.carderr": "The file could not be copied: {0}",
        "s.cardbusy": "Close the game first: it is using the memory cards.",
        "c.window": "Window", "l.scale": "Window size", "l.fullscreen": "Fullscreen (F11 in the game)",
        "c.picture": "Picture", "l.renderer": "Renderer", "r.auto": "Automatic", "r.software": "Software (slower)",
        "l.renderhint": "Change it only if the picture looks wrong or the game window does not open.",
        "l.filter": "Filter", "f.sharp": "Sharp", "f.smooth": "Smooth", "f.scanlines": "Scan lines", "f.aperture": "Colour grille", "f.tv": "Old TV",
        "l.res": "Resolution", "l.reshint": "The 3D is drawn in more detail: 4x is 960 lines. It needs a faster computer: if yours cannot keep up, the game lowers it by itself.",
        "l.fps60": "60 pictures a second (experimental)",
        "l.fps60hint": "The game draws 30; the port works out one more between every two, so everything moves smoothly. The game's speed does not change. "
        "Now and then something may flicker, and it needs a faster computer; if yours cannot keep up, it goes off by itself.",
        "b.edit": "Edit…", "e.title": "Edit saved games", "e.hint": "Change your AP, vitality, items and events. The card as it was is kept beside the new one. "
        "Giving yourself items or events of the story may leave it stuck: be careful with those.",
        "e.save": "Save {0:02d} · {1} played · {2} AP", "e.tomba": "Tomba", "e.items": "Items", "e.events": "Events", "e.search": "Search…",
        "e.write": "Save changes", "e.ap": "AP", "e.vitality": "Maximum vitality", "e.state0": "Not started", "e.state1": "Started", "e.state2": "Done",
        "s.nosaves": "There are no saved games of Tomba! 2 on this card.", "s.edited": "Memory card {0} changed. The one before is {1}.",
        "s.editdemo": "The Japanese demo saves no games. To edit a saved game, pick the disc of the whole game first.",
        "s.editdisc": "Pick your disc first: the names of the items and events are read from it.",
        "c.rewind": "Rewind", "l.rewind": "Go back in time while I hold a button",
        "l.rewindhint": "About a minute at most. What you have saved on the memory card stays saved. Choose the key and the button below.",
        "c.keyboard": "Keyboard", "l.keys": "Click a key, then press the new one. Esc cancels.",
        "press": "Press a key…", "b.restore": "Restore defaults", "clash": "{0} is used by: {1}",
        "c.fixed": "Other keys in the game window", "l.fixed": "F: window size · F11: fullscreen · F12: screenshot · F1: debug menu (if it is on) · Esc: quit",
        "fixedkey": "{0} already has a use in the game window: choose another key.",
        "c.pad": "Controller", "l.pad": "Xbox, PlayStation and most other controllers work. The letters are those of an Xbox one. "
        "To change a button, click it here and press the new one on the controller. Esc cancels.",
        "presspad": "Press a button…", "nopad": "No controller found: connect it and try again.", "nopadprog": "This needs the game's window program, which is missing: {0}",
        "unbound": "(none)", "pad.dpad": "D-pad {0}", "pad.left": "Stick {0}", "pad.right": "Right stick {0}", "btn.turbo": "Fast forward (hold)", "btn.rewind": "Rewind (hold)",
        "c.debug": "Debug menu", "l.debug": "Enable the debug menu",
        "l.debughint": "In the game, Select + L1 + R1 or F1 opens it: walk through walls, fly, infinite vitality, maximum AP, "
        "warp to any area, position overlay and game speed. A warp skips the story, so an area may not behave as in a real playthrough: "
        "do not save over a good game.",
        "c.cheats": "Cheats", "l.cheat_hp": "Vitality never goes down", "l.cheat_ap": "Maximum AP (9,999,999)", "l.cheat_robe": "Endless power for the Evil Pig Robes",
        "l.cheat_jump": "Jump again in the air", "l.noclip": "Walk through walls",
        "l.cheathint": "They work from the moment you play. What they change goes into your save if you save the game.",
        "c.shaders": "RetroArch shaders", "l.shaders": "Looks for the whole picture, from a clean smoothing to a complete TV tube. With one on, the filter above is not used.",
        "b.shpick": "Choose…", "b.shoff": "Turn off", "b.shuse": "Use this one", "b.shdl": "Download the shaders (26 MB)", "b.shredl": "Download again",
        "l.shhint": "They are the free ones of libretro and RetroArch; they are not part of this port, so they are downloaded once.",
        "b.hari": "Add Hari's for 1080p", "l.hari": "83 CRT presets by Hari over guest.r's shaders, made for 1080p screens (about 1 MB). They need a good graphics card.",
        "s.shdl": "Downloading the shaders… {0}", "s.shok": "{0} shaders ready.", "s.shfail": "They could not be downloaded: {0}",
        "l.shfav": "Favourite", "l.shfavs": "Favourites", "l.shcur": "Recommended", "l.shall": "All", "l.shnoparams": "This shader has no settings.",
        "l.shbusy": "Making the preview from your game…", "l.shnoprev": "Pick your disc on the Play page to see previews here.", "l.shprevfail": "This shader does not work here.",
        "sh.off": "None", "shd.off": "The picture without a shader.", "shd.any": "From libretro's collection.",
        "shd.pixel_aa": "Sharp pixels without jagged edges.", "shd.bandlimit": "Smoothed pixels that do not shimmer in motion.",
        "shd.crt_1tap": "Light CRT: simple scan lines.", "shd.zfast": "Light CRT with a curved screen, as through S-Video.",
        "shd.blurpi": "Soft CRT, made for modest computers.", "shd.consumer": "Home TV, with mask and curved screen. Heavy.",
        "shd.royale": "The most complete CRT. Very heavy: good graphics cards only.", "shd.royale_pal": "crt-royale fed a PAL TV signal, with its colour bleed. Very heavy.",
        "shd.hari_ag": "Colour stripes and fine scan lines, as on a Trinitron. For 1080p screens. Heavy.",
        "shd.hari_slot": "Slot mask of a home TV, with scan lines. For 1080p screens. Heavy.",
        "shd.hari_ntsc": "The softness and colour bleed of a composite video cable. For 1080p screens. Heavy.",
        "shd.hari_4x": "For a resolution of 4x: it keeps the sharper 3D and adds only the mask, no scan lines. Heavy.",
        "c.textures": "HD textures", "l.textures": "A folder of pictures, made by somebody, that take the place of the game's. The port brings none.",
        "l.texuse": "Use a texture pack", "l.texdir": "The pack's folder (unzipped)", "l.texdump": "Save the game's textures while I play",
        "l.texdumphint": "To make a pack: each one goes to a folder as a PNG when it appears in the game. Repaint them at 2x, 4x or 8x with the same names.",
        "c.adv": "Additional options", "l.adv": "Options of the game program added to the command line, for tests.",
        "c.cmd": "Command", "c.log": "Last lines of the log", "c.logfile": "Log file: {0}",
        "sum.window": "{0}x window", "sum.full": "fullscreen", "sum.debug": "debug menu", "f.images": "PlayStation disc images", "f.cards": "Memory cards", "f.all": "All files",
        "btn.up": "Up", "btn.down": "Down", "btn.left": "Left", "btn.right": "Right", "btn.cross": "Cross ✕", "btn.circle": "Circle ○",
        "btn.square": "Square □", "btn.triangle": "Triangle △", "btn.start": "Start", "btn.select": "Select",
    },
    "es": {
        "title": "Tombi! 2 (port para PC)", "nav.play": "Jugar", "nav.gfx": "Gráficos", "nav.controls": "Controles",
        "nav.debug": "Extras", "nav.log": "Registro", "uilang": "Idioma del launcher",
        "help.play": "Elige tu disco y pulsa Jugar.",
        "l.shape": "Forma", "shape.auto": "La de mi pantalla",
        "l.shapehint": "Con una imagen más ancha se ve más escenario por los lados, sin estirar nada. Los menús y los vídeos siguen en 4:3.",
        "help.gfx": "El tamaño de la ventana del juego y cómo se ve la imagen.",
        "help.controls": "Elige las teclas y los botones de tu mando.",
        "help.debug": "Trucos, tus partidas guardadas, el menú de depuración y opciones para pruebas.",
        "help.log": "Lo que dijo el juego la última vez. Cópialo si algo falla.",
        "c.disc": "Tu juego", "l.disc": "La imagen de tu propio disco de Tombi! 2, español (SCES-02687) o USA (SCUS-94454), o de su demo japonesa (PAPX-90096): .cue, .bin, .img, .iso o .chd, o un .zip o .7z que la tenga. "
        "También puedes soltar el archivo en esta ventana. Un .iso no tiene música ni voces. Si está comprimida, se descomprime una vez (unos 400 MB).",
        "b.cancel": "Cancelar", "s.unpacking": "Descomprimiendo el disco… {0} %", "s.cancelled": "Cancelado.", "s.unpackerr": "No se pudo descomprimir el disco: {0}",
        "s.nozip": "En ese archivo no hay ninguna imagen de disco (.bin, .img, .iso o .chd).",
        "s.packed": "El launcher no abre este tipo de archivo comprimido: descomprímelo antes, o usa .zip, .7z o .chd.",
        "s.space": "No hay sitio para descomprimir el disco: faltan {0} MB.",
        "l.version": "Tienes la versión {0}.", "s.newver": "Ha salido la versión {0}",
        "b.browse": "Elegir…", "b.play": "Jugar", "b.stop": "Cerrar el juego", "b.copylog": "Copiar registro",
        "s.nodisc": "Elige la imagen de tu disco.", "s.checking": "Comprobando el disco…",
        "s.ok": "{1} ({0}), verificado.",
        "s.iso": "{1} ({0}), verificado. Esta imagen no tiene música ni voces (sectores de 2048 bytes): usa un .bin / .cue para oírlas.",
        "s.missing": "La imagen del disco ya no está: {0}", "s.notdisc": "No es una imagen de disco de PlayStation: {0}",
        "s.other": "Este disco es {0}. El port funciona con el Tombi! 2 español (SCES-02687), con Tomba! 2 USA (SCUS-94454) y con la demo japonesa (PAPX-90096).",
        "s.patched": "Tomba! 2 USA (SCUS-94454), modificado: se usan los cambios hechos en el disco.",
        "s.modified": "Es {0}, pero su MAIN.EXE está dañado o es de otro juego: el port no puede usarlo.",
        "s.running": "Jugando… (cerrar la ventana del juego lo termina)", "s.ended": "El juego se ha cerrado.",
        "s.stopped": "El juego se paró con un error (código {0}): {1}", "s.nolog": "sin mensaje en el registro",
        "s.nobin": "Falta el programa del juego: {0}\n\nDescomprime el archivo entero en una carpeta.",
        "s.cantrun": "No se pudo arrancar el juego: {0}", "s.copied": "Registro copiado ({0} líneas).",
        "s.badopts": "Las opciones adicionales tienen unas comillas sin cerrar.",
        "l.starting": "Arrancando el juego…",
        "c.cards": "Partidas guardadas", "l.cards": "Para guardar, guarda dentro del juego y ya está: no hay que preparar nada. Esto es solo para traer partidas, sacar una copia o cambiarlas "
        "(dos tarjetas de memoria, archivos de 128 KB como los de los emuladores habituales). Carpeta:", "l.card": "Tarjeta {0}", "card.none": "aún sin partidas", "card.has": "guardada el {0}",
        "b.import": "Importar…", "b.export": "Exportar…", "b.open": "Abrir carpeta",
        "q.replace": "¿Sustituir la tarjeta de memoria {0}? La actual se guarda como {1}.",
        "s.badcard": "No es un archivo de tarjeta de memoria (.mcd, .mcr, .mc, .srm o .gme de una tarjeta de 128 KB).",
        "s.imported": "Tarjeta de memoria {0} importada.", "s.exported": "Tarjeta de memoria {0} exportada.", "s.carderr": "No se pudo copiar el archivo: {0}",
        "s.cardbusy": "Cierra antes el juego: está usando las tarjetas de memoria.",
        "c.window": "Ventana", "l.scale": "Tamaño de la ventana", "l.fullscreen": "Pantalla completa (F11 en el juego)",
        "c.picture": "Imagen", "l.renderer": "Dibujado", "r.auto": "Automático", "r.software": "Software (más lento)",
        "l.renderhint": "Cámbialo solo si la imagen se ve mal o no se abre la ventana del juego.",
        "l.filter": "Filtro", "f.sharp": "Nítido", "f.smooth": "Suave", "f.scanlines": "Líneas de tele", "f.aperture": "Rejilla de color", "f.tv": "Tele antigua",
        "l.res": "Resolución", "l.reshint": "El 3D se dibuja con más detalle: 4x son 960 líneas. Necesita un ordenador más rápido: si el tuyo no llega, el juego la baja solo.",
        "l.fps60": "60 imágenes por segundo (experimental)",
        "l.fps60hint": "El juego dibuja 30; el port calcula una más entre cada dos, y todo se mueve más suave. La velocidad del juego no cambia. "
        "De vez en cuando algo puede parpadear, y necesita un ordenador más rápido; si el tuyo no llega, se quita solo.",
        "b.edit": "Editar…", "e.title": "Editar partidas", "e.hint": "Cambia tus AP, la vitalidad, los objetos y los eventos. La tarjeta anterior se guarda al lado de la nueva. "
        "Si te das objetos o eventos de la historia, la partida puede quedarse atascada: cuidado con esos.",
        "e.save": "Partida {0:02d} · {1} jugadas · {2} AP", "e.tomba": "Tomba", "e.items": "Objetos", "e.events": "Eventos", "e.search": "Buscar…",
        "e.write": "Guardar cambios", "e.ap": "AP", "e.vitality": "Vitalidad máxima", "e.state0": "Sin empezar", "e.state1": "Empezado", "e.state2": "Completado",
        "s.nosaves": "No hay partidas de Tomba! 2 en esta tarjeta.", "s.edited": "Tarjeta de memoria {0} cambiada. La anterior es {1}.",
        "s.editdemo": "La demo japonesa no guarda partidas. Para editar una partida guardada, elige antes el disco del juego completo.",
        "s.editdisc": "Elige antes tu disco: los nombres de los objetos y los eventos se leen de él.",
        "c.rewind": "Rebobinar", "l.rewind": "Volver atrás en el tiempo mientras mantengo un botón",
        "l.rewindhint": "Un minuto como mucho. Lo que hayas guardado en la tarjeta de memoria sigue guardado. Elige la tecla y el botón aquí debajo.",
        "c.keyboard": "Teclado", "l.keys": "Pulsa una tecla de la lista y luego la nueva. Esc cancela.",
        "press": "Pulsa una tecla…", "b.restore": "Valores por defecto", "clash": "{0} se usa en: {1}",
        "c.fixed": "Otras teclas de la ventana del juego", "l.fixed": "F: tamaño de la ventana · F11: pantalla completa · F12: captura · F1: menú de depuración (si está activado) · Esc: salir",
        "fixedkey": "{0} ya tiene un uso en la ventana del juego: elige otra tecla.",
        "c.pad": "Mando", "l.pad": "Funcionan los mandos de Xbox, de PlayStation y casi todos los demás. Las letras son las de uno de Xbox. "
        "Para cambiar un botón, púlsalo aquí y luego pulsa el nuevo en el mando. Esc cancela.",
        "presspad": "Pulsa un botón…", "nopad": "No encuentro ningún mando: conéctalo y prueba otra vez.", "nopadprog": "Hace falta el programa de la ventana del juego, y no está: {0}",
        "unbound": "(ninguno)", "pad.dpad": "Cruceta {0}", "pad.left": "Stick {0}", "pad.right": "Stick der. {0}", "btn.turbo": "Avance rápido (mantener)", "btn.rewind": "Rebobinar (mantener)",
        "c.debug": "Menú de depuración", "l.debug": "Activar el menú de depuración",
        "l.debughint": "En el juego se abre con Select + L1 + R1 o F1: atravesar paredes, volar, vitalidad infinita, AP al máximo, "
        "ir a cualquier zona, posición en pantalla y velocidad del juego. Ir a una zona se salta la historia, así que puede no comportarse como en una partida real: "
        "no guardes encima de una partida buena.",
        "c.cheats": "Trucos", "l.cheat_hp": "La vitalidad nunca baja", "l.cheat_ap": "AP al máximo (9.999.999)", "l.cheat_robe": "Poder sin fin para los trajes de los cerdos malvados",
        "l.cheat_jump": "Volver a saltar en el aire", "l.noclip": "Atravesar paredes",
        "l.cheathint": "Funcionan desde que empiezas a jugar. Lo que cambian se queda en tu partida si la guardas.",
        "c.shaders": "Shaders de RetroArch", "l.shaders": "Cambian el aspecto de toda la imagen, desde un suavizado limpio hasta un tubo de tele completo. Con uno puesto no se usa el filtro de arriba.",
        "b.shpick": "Elegir…", "b.shoff": "Quitar", "b.shuse": "Usar este", "b.shdl": "Descargar los shaders (26 MB)", "b.shredl": "Volver a descargar",
        "l.shhint": "Son los libres de libretro y RetroArch; no forman parte de este port, así que se descargan una vez.",
        "b.hari": "Añadir los de Hari para 1080p", "l.hari": "83 ajustes CRT de Hari sobre los shaders de guest.r, pensados para pantallas 1080p (1 MB, más o menos). Necesitan una buena tarjeta gráfica.",
        "s.shdl": "Descargando los shaders… {0}", "s.shok": "{0} shaders listos.", "s.shfail": "No se han podido descargar: {0}",
        "l.shfav": "Favorito", "l.shfavs": "Favoritos", "l.shcur": "Recomendados", "l.shall": "Todos", "l.shnoparams": "Este shader no tiene ajustes.",
        "l.shbusy": "Haciendo la vista previa con tu juego…", "l.shnoprev": "Elige tu disco en la página Jugar para ver aquí la vista previa.", "l.shprevfail": "Este shader no funciona aquí.",
        "sh.off": "Ninguno", "shd.off": "La imagen sin shader.", "shd.any": "De la colección de libretro.",
        "shd.pixel_aa": "Píxeles nítidos sin dientes de sierra.", "shd.bandlimit": "Píxeles suavizados, sin parpadeo al moverse.",
        "shd.crt_1tap": "CRT ligero: líneas de barrido simples.", "shd.zfast": "CRT ligero con la pantalla curva, como por S-Video.",
        "shd.blurpi": "CRT suave, pensado para equipos modestos.", "shd.consumer": "Tele de casa, con máscara y pantalla curva. Pesado.",
        "shd.royale": "El CRT más completo. Muy pesado: solo para buenas tarjetas gráficas.", "shd.royale_pal": "crt-royale con la señal de una tele PAL y su sangrado de color. Muy pesado.",
        "shd.hari_ag": "Bandas de color y líneas de barrido finas, como en un Trinitron. Para pantallas 1080p. Pesado.",
        "shd.hari_slot": "Máscara de ranuras de una tele de casa, con líneas de barrido. Para pantallas 1080p. Pesado.",
        "shd.hari_ntsc": "La suavidad y el sangrado de color de un cable de vídeo compuesto. Para pantallas 1080p. Pesado.",
        "shd.hari_4x": "Para una resolución de 4x: conserva la nitidez del 3D y solo añade la máscara, sin líneas de barrido. Pesado.",
        "c.textures": "Texturas HD", "l.textures": "Una carpeta de imágenes, hechas por alguien, que sustituyen a las del juego. El port no trae ninguna.",
        "l.texuse": "Usar un pack de texturas", "l.texdir": "La carpeta del pack (descomprimida)", "l.texdump": "Guardar las texturas del juego mientras juego",
        "l.texdumphint": "Para hacer un pack: cada una va a una carpeta como PNG cuando sale en el juego. Repíntalas a 2x, 4x u 8x con los mismos nombres.",
        "c.adv": "Opciones adicionales", "l.adv": "Opciones del programa del juego que se añaden a la línea de comandos, para pruebas.",
        "c.cmd": "Comando", "c.log": "Últimas líneas del registro", "c.logfile": "Archivo del registro: {0}",
        "sum.window": "ventana {0}x", "sum.full": "pantalla completa", "sum.debug": "menú de depuración", "f.images": "Imágenes de disco de PlayStation", "f.cards": "Tarjetas de memoria", "f.all": "Todos los archivos",
        "btn.up": "Arriba", "btn.down": "Abajo", "btn.left": "Izquierda", "btn.right": "Derecha", "btn.cross": "Cruz ✕", "btn.circle": "Círculo ○",
        "btn.square": "Cuadrado □", "btn.triangle": "Triángulo △", "btn.start": "Start", "btn.select": "Select",
    },
}
WINDOW_KEYS = {"F", "F1", "F11", "F12"}     # port/tools/view/tomba2_view.c (Escape never reaches the table)


# ---------------------------------------------------------------------------------------------- files
def writable(d):
    t = os.path.join(d, "tomba2-write-test.tmp")
    try:
        with open(t, "w"):
            pass
        os.remove(t)
        return True
    except OSError:
        return False


def base_dir():
    """Where the settings, the log and the saves\\ folder live (the same places as the first launcher's)."""
    forced = os.environ.get("TOMBA2_LAUNCHER_DIR")
    if forced:
        d = forced
    elif FROZEN and writable(os.path.dirname(sys.executable)):
        return os.path.dirname(sys.executable)
    elif os.name == "nt":
        d = os.path.join(os.environ.get("APPDATA") or os.path.expanduser("~"), "Tomba2-port")
    else:
        d = os.path.join(os.environ.get("XDG_CONFIG_HOME") or os.path.expanduser("~/.config"), "tomba2-port")
    os.makedirs(d, exist_ok=True)
    return d


def game_binary():
    exe = "tomba2.exe" if os.name == "nt" else "tomba2"
    if FROZEN:
        return os.path.join(os.path.dirname(sys.executable), exe)
    return os.path.join(ROOT, "build", "port-win" if os.name == "nt" else "port", exe)


def helper(name):
    """A program that comes with the game's: tomba2-view, tomba2-unpack."""
    return os.path.join(os.path.dirname(game_binary()), name + (".exe" if os.name == "nt" else ""))


NO_CONSOLE = subprocess.CREATE_NO_WINDOW if os.name == "nt" else 0


def load_settings(base):
    s = dict(DEFAULTS)
    found = {}
    try:
        with open(os.path.join(base, "tomba2-launcher.json"), encoding="utf-8") as f:
            found = json.load(f)
    except (OSError, ValueError):
        try:                                   # the Win32 launcher's settings (port/tools/launcher/tomba2_launcher.c)
            with open(os.path.join(base, "tomba2-launcher.ini"), encoding="mbcs" if os.name == "nt" else "utf-8",
                      errors="replace") as f:
                ini = dict(l.rstrip("\r\n").split("=", 1) for l in f if "=" in l and not l.startswith(";"))
            found = {"disc": ini.get("disc", ""), "options": ini.get("options", ""),
                     "debug_menu": ini.get("debug_menu") == "1"}
        except OSError:
            pass
    if isinstance(found, dict):
        if found.get("linear") is True and "filter" not in found:      # until 0.1.0
            found["filter"] = "smooth"
        for k, d in DEFAULTS.items():          # a value of the wrong type (a hand-edited file) keeps the default
            if type(found.get(k)) is type(d):
                s[k] = found[k]
    s["keys"] = {b: k if isinstance(k := s["keys"].get(b), str) and k else DEFAULT_KEYS[b] for b in BUTTONS}
    s["pad"] = {b: k if isinstance(k := s["pad"].get(b), str) and re.fullmatch(r"[a-z0-9+;-]*", k) else DEFAULT_PAD[b] for b in BUTTONS}
    if s["language"] not in LANGS:
        s["language"] = "en"
    if s["renderer"] not in RENDERERS:
        s["renderer"] = ""
    if s["shape"] not in SHAPES:
        s["shape"] = "auto"
    s["shader_params"] = {c: {n: float(x) for n, x in v.items() if type(x) in (int, float)}
                          for c, v in s["shader_params"].items() if isinstance(v, dict)}
    s["shader_favs"] = [c for c in s["shader_favs"] if isinstance(c, str)]
    if s["filter"] not in FILTERS:
        s["filter"] = "sharp"
    s["scale"] = min(6, max(1, s["scale"]))
    s["res"] = min(4, max(1, s["res"]))
    return s


def save_settings(base, s):
    p = os.path.join(base, "tomba2-launcher.json")
    try:
        with open(p + ".tmp", "w", encoding="utf-8") as f:
            json.dump(s, f, indent=1, ensure_ascii=False)
        os.replace(p + ".tmp", p)
    except OSError:
        pass


# ---------------------------------------------------------------------------------------------- new versions
def version_key(v):
    """0.1.0-beta < 0.1.0 < 0.1.1-beta; None for anything else"""
    m = re.fullmatch(r"v?(\d+)\.(\d+)\.(\d+)(?:-([\w.-]+))?", v.strip())
    return tuple(map(int, m.groups()[:3])) + (m.group(4) is None, m.group(4) or "") if m else None


def newer_release(url=RELEASES):
    """(version, page) of the newest published release when it is newer than this one, else None; also when the question
    fails (offline...): it is only a notice.  Nothing about the player goes with it."""
    try:
        with shader_presets.open_url(url, {"Accept": "application/vnd.github+json"}, 8) as f:
            found = [(version_key(j["tag_name"]), j["tag_name"].lstrip("v"), j["html_url"]) for j in json.load(f)
                     if not j["draft"] and version_key(j["tag_name"])]
        key, name, page = max(found)
        return (name, page) if key > version_key(VERSION) and page.startswith("https://github.com/") else None
    except Exception:
        return None


# ---------------------------------------------------------------------------------------------- compressed discs
class Unpacker:
    """The image inside a .zip or .7z, or a .chd, written to `out` as a plain one.  .zip here; the others with tomba2-unpack
    (port/tools/unpack/unpack.c).  run() -> "" or the TEXT key of the reason and its details."""

    def __init__(self, src, out, percent):
        self.src, self.out, self.percent = src, out, percent
        self.cancelled, self.proc = False, None

    @staticmethod
    def kind(path):
        """zip, 7z, chd, packed (an archive that cannot be read) or None (a plain file)"""
        try:
            with open(path, "rb") as f:
                b = f.read(8)
        except OSError:
            return None
        return next((k for m, k in ((b"PK\3\4", "zip"), (b"7z\xBC\xAF\x27\x1C", "7z"), (b"MComprHD", "chd"), (b"Rar!", "packed"),
                                    (b"\x1F\x8B", "packed"), (b"\xFD7zXZ", "packed")) if b.startswith(m)), None)

    def cancel(self):
        self.cancelled = True
        if self.proc:
            self.proc.kill()

    def run(self):
        inner = self.out + ".chd"
        try:
            os.makedirs(os.path.dirname(self.out), exist_ok=True)
            k = self.kind(self.src)
            r = self.unzip(inner) if k == "zip" else self.other(self.src) if k in ("7z", "chd") else ("s.packed",)
            if not r and k == "7z" and self.kind(self.out) == "chd":
                os.replace(self.out, inner)
                r = self.other(inner)
        except Exception as e:                           # the disk, a damaged archive, one with a password...
            r = ("s.unpackerr", e)
        self.remove(inner)
        return ("s.cancelled",) if self.cancelled else r

    @staticmethod
    def remove(path):
        try:
            os.remove(path)
        except OSError:
            pass

    def unzip(self, inner):
        with zipfile.ZipFile(self.src) as z:
            found = [i for i in z.infolist() if i.filename.lower().endswith((".bin", ".img", ".iso", ".chd")) and i.file_size >= MIN_IMAGE]
            if not found:
                return ("s.nozip",)
            i = max(found, key=lambda i: i.file_size)   # the data track
            chd = i.filename.lower().endswith(".chd")
            short = i.file_size + (32 << 20) - shutil.disk_usage(os.path.dirname(self.out)).free
            if short > 0:
                return ("s.space", (short >> 20) + 1)
            done = 0
            with z.open(i) as f, open(inner if chd else self.out, "wb") as o:
                while b := f.read(1 << 20):              # the CRC is checked at the end
                    if self.cancelled:
                        return ("s.cancelled",)
                    o.write(b)
                    done += len(b)
                    self.percent(done * 100 // i.file_size)
        return self.other(inner) if chd else ""

    def other(self, src):
        p = self.proc = subprocess.Popen([helper("tomba2-unpack"), src, self.out], stdin=subprocess.DEVNULL, stdout=subprocess.PIPE,
                                         creationflags=NO_CONSOLE)
        if self.cancelled:
            p.kill()
        last = ""
        for line in p.stdout:
            last = line.decode("utf-8", "replace").strip()
            if last.startswith("percent "):
                self.percent(int(last[8:]))
        p.wait()
        if last == "done" and p.returncode == 0:
            return ""
        why = last[6:] if last.startswith("error ") else "code %s" % p.returncode
        if why.startswith("space "):
            return ("s.space", why[6:])
        return {"none": ("s.nozip",), "method": ("s.packed",)}.get(why, ("s.unpackerr", why))


# ---------------------------------------------------------------------------------------------- disc and cards
PLAYABLE = ("ok", "iso", "patched")


def edited_exe(exe):
    """Whether this may be the USA MAIN.EXE edited with a tool such as Tomba2Edit (same size, entry point and load
    address); the port itself then compares it routine by routine (port/runtime/modcheck.c)."""
    return len(exe) == 716800 and exe[:8] == b"PS-X EXE" and exe[0x18:0x20] == struct.pack("<II", 0x80010000, 716800 - 0x800)


def read_disc(path):
    """(state, detail, sprites) of a disc image.  States: ok, iso (ok, but without XA audio), patched (an edited
    disc the port can play), other (detail: its serial),
    modified, notdisc (detail: why).  sprites: what the window shows from the disc (launcher_look.SPRITES), or {}."""
    try:
        with A.Disc(path) as d:
            if "SYSTEM.CNF" not in d.root:
                return "notdisc", "no SYSTEM.CNF", {}
            m = re.search(r"([A-Z]{4})[_-](\d{3})\.?(\d{2})", d.file("SYSTEM.CNF", 4096).decode("ascii", "replace").upper())
            serial = "%s-%s%s" % m.groups() if m else "?"
            exe = d.file("MAIN.EXE", 8 << 20) if "MAIN.EXE" in d.root else b""
            sha1 = hashlib.sha1(exe).hexdigest()
            if sha1 == MAIN_SHA1_DEMO:
                serial = DEMO
            if serial not in SERIALS:
                return "other", serial, {}
            edited = sha1 != {"SCES-02687": MAIN_SHA1_ES, DEMO: MAIN_SHA1_DEMO}.get(serial, MAIN_SHA1)
            if edited and (serial != "SCUS-94454" or not edited_exe(exe)):
                return "modified", serial, {}
            try:
                art = A.MenuArt(d, exe)
                sprites = {n: art.sprite(i, quad) for n, (i, quad) in L.SPRITES.items()}
            except (ValueError, KeyError, IndexError, struct.error):
                sprites = {}             # only decoration
            return ("patched" if edited else "ok" if d.ss == 2352 else "iso"), serial, sprites
    except (OSError, ValueError, KeyError, struct.error, IndexError) as e:
        return "notdisc", str(e), {}


def read_card(path):
    """The 128 KB of a memory card file (raw, or a DexDrive .gme with its 0xF40-byte header); ValueError otherwise."""
    with open(path, "rb") as f:
        b = f.read(CARD_SIZE + 0xF40 + 1)
    if len(b) == CARD_SIZE + 0xF40 and b[:12] == b"123-456-STD\0":
        b = b[0xF40:]
    if len(b) != CARD_SIZE or b[:2] != b"MC":
        raise ValueError("not a memory card")
    return b


def split_options(text):
    """Words of the additional options: quotes group, a backslash is a plain character (Windows paths)."""
    lx = shlex.shlex(text, posix=True, punctuation_chars=False)
    lx.whitespace_split, lx.commenters, lx.escape = True, "", ""
    return list(lx)


def dump_dir():
    return os.path.join(base_dir(), "textures-original")


def picture_shape(shape):
    """The W:H for the game's --widescreen, "auto" being the shape of the player's screen; "" for 4:3 or narrower."""
    if shape == "auto":
        screen = QGuiApplication.primaryScreen() if QGuiApplication.instance() else None
        shape = "%d:%d" % (screen.size().width(), screen.size().height()) if screen else "4:3"
    w, h = map(int, shape.split(":"))
    return shape if h and w * 3 > h * 4 else ""


def build_command(s, saves):
    cmd = [game_binary(), "--disc", s["disc"], "--window", "--save-dir", saves]
    if picture_shape(s["shape"]):
        cmd += ["--widescreen", picture_shape(s["shape"])]
    if s["fullscreen"]:
        cmd.append("--fullscreen")
    if s["renderer"]:
        cmd += ["--renderer", s["renderer"]]
    shader = shader_presets.view_args(base_dir(), s["shader"], s["shader_params"].get(s["shader"]))
    if shader:
        cmd += shader
    elif s["filter"] != "sharp":
        cmd += ["--filter", s["filter"]]
    if s["textures"] and s["texture_dir"]:
        cmd += ["--texture-pack", s["texture_dir"]]
    if s["dump_textures"]:
        cmd += ["--dump-textures", dump_dir()]
    if s["res"] > 1:
        cmd += ["--internal-res", str(s["res"])]
    if s["fps60"]:
        cmd.append("--fps60")
    if s["rewind"]:
        cmd += ["--rewind-mb", "64"]
    cmd += ["--viewer-arg", "--scale", "--viewer-arg", str(s["scale"])]
    keys = ",".join("%s=%s" % (b, s["keys"][b]) for b in BUTTONS if s["keys"][b] != DEFAULT_KEYS[b])
    if keys:
        cmd += ["--viewer-arg", "--keys", "--viewer-arg", keys]
    pad = ",".join("%s=%s" % (b, s["pad"][b]) for b in BUTTONS if s["pad"][b] != DEFAULT_PAD[b])
    if pad:
        cmd += ["--viewer-arg", "--pad-map", "--viewer-arg", pad]
    if s["debug_menu"]:
        cmd.append("--debug-menu")
    cheats = ",".join(c for k, c in CHEATS.items() if s[k])
    if cheats:
        cmd += ["--cheats", cheats]
    return cmd + split_options(s["options"])


# ---------------------------------------------------------------------------------------------- window
class KeyButton(QPushButton):
    """A key of the keyboard table: click, then the next key pressed is the new one (Esc or losing the focus cancels)."""

    def __init__(self, app, b):
        super().__init__()
        self.app, self.b, self.capture = app, b, False
        self.setObjectName("keycap")
        self.setCheckable(True)
        self.setMinimumWidth(150)
        self.clicked.connect(lambda: self.set_capture(True))

    def set_capture(self, on):
        self.capture = on
        self.setChecked(on)
        self.setText(self.app.tr_("press") if on else self.app.s["keys"][self.b])

    def event(self, e):
        if self.capture and e.type() == QEvent.ShortcutOverride:
            e.accept()
            return True
        if self.capture and e.type() == QEvent.KeyPress:
            if e.key() == Qt.Key_Escape:
                self.set_capture(False)
                return True
            name = L.sdl_key_from_qt(e)
            if name:
                self.capture = False
                self.app.set_key(self.b, name)
            return True
        return super().event(e)

    def focusOutEvent(self, e):
        super().focusOutEvent(e)
        if self.capture:
            self.set_capture(False)


class PadButton(QPushButton):
    """A button of the controller table: click, then the next thing pressed on a controller is the new one."""

    def __init__(self, app, b):
        super().__init__()
        self.app, self.b, self.capture = app, b, False
        self.setObjectName("keycap")
        self.setCheckable(True)
        self.setMinimumWidth(150)
        self.clicked.connect(lambda: app.ask_pad(None if self.capture else self))

    def set_capture(self, on):
        self.capture = on
        self.setChecked(on)
        self.setText(self.app.tr_("presspad") if on else self.app.pad_text(self.b))

    def keyPressEvent(self, e):
        if self.capture and e.key() == Qt.Key_Escape:
            self.app.ask_pad(None)
        else:
            super().keyPressEvent(e)

    def focusOutEvent(self, e):
        super().focusOutEvent(e)
        if self.capture:
            self.app.ask_pad(None)


class App(QMainWindow):
    NO_CONSOLE = NO_CONSOLE

    def __init__(self):
        super().__init__()
        self.base = base_dir()
        self.s = load_settings(self.base)
        self.log_path = os.path.join(self.base, "tomba2.log")
        self.page, self.proc, self.starting = "play", None, False
        self.disc_state, self.check_id = None, 0
        self.unpacker = self.pad_proc = self.update = None
        self.shader_loading = False
        self.status = ("", "info")
        self.bridge = L.Bridge()
        self.wheel_guard = L.WheelGuard(self)
        QApplication.instance().installEventFilter(self.wheel_guard)
        self.timer = QTimer(self)
        self.timer.timeout.connect(self.poll)
        self.setAcceptDrops(True)
        w, h = 1010, 720
        if QGuiApplication.primaryScreen():
            r = QGuiApplication.primaryScreen().availableGeometry()
            w, h = min(w, r.width()), min(h, r.height() - 40)
        self.resize(w, h)
        self.setMinimumSize(min(w, 860), min(h, 560))
        self.setPalette(L.launcher_palette())
        self.setStyleSheet(L.launcher_qss())
        self.build()
        self.check_disc()
        self.look_for_update()

    def tr_(self, key, *args):
        t = TEXT[self.s["language"]].get(key) or TEXT["en"].get(key) or key
        return t.format(*args) if args else t

    def saves_dir(self):
        return self.s["save_dir"] or os.path.join(self.base, "saves")

    def setv(self, key, val):
        self.s[key] = val
        save_settings(self.base, self.s)
        self.refresh()

    def running(self):
        return self.proc is not None and self.proc.poll() is None

    # ---- building blocks
    def card(self, lay, title):
        fr = QFrame()
        v = QVBoxLayout(fr)
        v.setContentsMargins(0, 0, 0, 0)
        v.setSpacing(8)
        t = QLabel(title)
        t.setObjectName("cardTitle")
        t.setStyleSheet("color: %s;" % self.tab_color)
        v.addWidget(t)
        line = QFrame()
        line.setFixedHeight(2)
        line.setStyleSheet("background: %s;" % self.tab_color)
        v.addWidget(line)
        lay.addWidget(fr)
        return v

    def add_page(self, name):
        area = QScrollArea()
        area.setWidgetResizable(True)
        area.setFrameShape(QFrame.NoFrame)
        area.setHorizontalScrollBarPolicy(Qt.ScrollBarAlwaysOff)
        body = QWidget()
        body.setObjectName("scrollBody")
        lay = QVBoxLayout(body)
        lay.setContentsMargins(20, 14, 20, 14)
        lay.setSpacing(22)
        area.setWidget(body)
        self.tab_color = L.TABS[name]
        self.stack.addWidget(area)
        self.pages[name] = area
        return lay

    def show_page(self, name):
        self.page = name
        self.stack.setCurrentWidget(self.pages[name])
        for n, b in self.nav.items():
            b.setChecked(n == name)
        self.shell.color = L.TABS[name]
        self.shell.update()
        self.help.setText(self.tr_("help." + name))

    def check(self, key, text):
        cb = QCheckBox(text)
        cb.setChecked(self.s[key])
        cb.toggled.connect(lambda on: self.setv(key, on))
        return cb

    def segmented(self, key, items):
        w, lay = hbox(spacing=0)
        grp = QButtonGroup(w)
        for i, (text, val) in enumerate(items):
            b = QPushButton(text)
            b.setCheckable(True)
            b.setObjectName("segL" if i == 0 else "segR" if i == len(items) - 1 else "seg")
            b.setChecked(self.s[key] == val)
            b.clicked.connect(lambda _=False, val=val: self.setv(key, val))
            grp.addButton(b)
            lay.addWidget(b)
        lay.addStretch(1)
        return w

    @staticmethod
    def pad_picture(b):
        lb = QLabel()
        lb.setPixmap(L.pixel_scaled(L.ART[b], 24))
        return lb

    def button(self, text, fn):
        b = QPushButton(text)
        b.clicked.connect(lambda _=False: fn())
        return b

    # ---- the window (built again when the language changes)
    def build(self):
        old = self.centralWidget()
        self.setWindowIcon(L.window_icon())
        self.setWindowTitle(self.tr_("title"))
        root = self.shell = L.Shell()
        v = QVBoxLayout(root)
        v.setContentsMargins(30, 0, 30, 12)
        v.setSpacing(0)
        tabs, tl = hbox(spacing=0, margins=(0, 0, 0, 0))
        self.nav, self.pages = {}, {}
        for n in PAGES:
            b = L.Tab(n, self.tr_("nav." + n))
            b.clicked.connect(lambda _=False, n=n: self.show_page(n))
            tl.addWidget(b)
            self.nav[n] = b
        v.addWidget(tabs)
        self.summary = QLabel()
        self.summary.setObjectName("strip")
        cb = QComboBox()
        cb.setObjectName("lang")
        cb.setToolTip(self.tr_("uilang"))
        cb.addItems(list(LANGS.values()))
        cb.setCurrentIndex(list(LANGS).index(self.s["language"]))
        cb.activated.connect(lambda i: QTimer.singleShot(0, lambda: self.set_language(list(LANGS)[i])))
        self.update_lbl = QLabel()
        self.update_lbl.setObjectName("strip")
        self.update_lbl.setOpenExternalLinks(True)
        v.addWidget(hbox(self.summary, None, self.update_lbl, cb, spacing=14, margins=(4, 8, 0, 9))[0])
        self.stack = QStackedWidget()
        self.stack.setContentsMargins(5, 5, 5, 5)
        v.addWidget(self.stack, 1)
        v.addSpacing(14)
        root.panel = self.stack
        self.build_play(self.add_page("play"))
        self.build_gfx(self.add_page("gfx"))
        self.build_controls(self.add_page("controls"))
        self.build_debug(self.add_page("debug"))
        self.build_log(self.add_page("log"))
        root.box = self.build_bar()
        v.addWidget(root.box)
        self.setCentralWidget(root)
        if old is not None:
            old.deleteLater()
        self.show_page(self.page)
        self.say(*self.status)
        self.refresh()
        self.play_btn.setFocus()

    def look_for_update(self):
        def done(found):
            self.update = found
            self.refresh()

        def work():
            r = newer_release()
            self.from_thread(lambda: done(r))
        threading.Thread(target=work, daemon=True).start()

    def set_language(self, code):
        if code != self.s["language"]:
            self.ask_pad(None)
            self.setv("language", code)
            self.build()
            if self.running():
                self.say(self.tr_("s.running"), "ok")
            elif not self.unpacker:
                self.check_disc()

    def build_play(self, f):
        c = self.card(f, self.tr_("c.disc"))
        c.addWidget(wrap_label(self.tr_("l.disc"), "muted"))
        self.disc_edit = QLineEdit(self.s["disc"])
        self.disc_edit.setReadOnly(True)
        self.disc_btn = self.button(self.tr_("b.browse"), lambda: self.unpacker.cancel() if self.unpacker else self.pick_disc())
        w, lay = hbox(self.disc_edit, self.disc_btn)
        lay.setStretch(0, 1)
        c.addWidget(w)
        self.dot = QLabel()
        self.dot.setFixedSize(10, 10)
        self.status_lbl = wrap_label("", sel=True)
        w, lay = hbox(self.dot, self.status_lbl, spacing=10, margins=(0, 6, 0, 0))
        lay.setStretch(1, 1)
        c.addWidget(w)
        f.addStretch(1)

    def build_gfx(self, f):
        c = self.card(f, self.tr_("c.window"))
        c.addWidget(QLabel(self.tr_("l.scale")))
        c.addWidget(self.segmented("scale", [("%dx" % n, n) for n in range(1, 7)]))
        c.addWidget(self.check("fullscreen", self.tr_("l.fullscreen")))
        c = self.card(f, self.tr_("c.picture"))
        c.addWidget(QLabel(self.tr_("l.shape")))
        c.addWidget(self.segmented("shape", [(self.tr_("shape.auto") if n == "auto" else n, n) for n in SHAPES]))
        c.addWidget(wrap_label(self.tr_("l.shapehint"), "muted"))
        c.addWidget(QLabel(self.tr_("l.res")))
        c.addWidget(self.segmented("res", [("%dx" % n, n) for n in range(1, 5)]))
        c.addWidget(wrap_label(self.tr_("l.reshint"), "muted"))
        c.addWidget(self.check("fps60", self.tr_("l.fps60")))
        c.addWidget(wrap_label(self.tr_("l.fps60hint"), "muted"))
        c.addWidget(QLabel(self.tr_("l.filter")))
        self.filters = self.segmented("filter", [(self.tr_("f." + n), n) for n in FILTERS])
        c.addWidget(self.filters)
        c.addWidget(QLabel(self.tr_("l.renderer")))
        cb = QComboBox()
        names = {"": self.tr_("r.auto"), "software": self.tr_("r.software"), "opengl": "OpenGL", "direct3d": "Direct3D 9",
                 "direct3d11": "Direct3D 11", "direct3d12": "Direct3D 12"}
        cb.addItems([names[r] for r in RENDERERS])
        cb.setCurrentIndex(RENDERERS.index(self.s["renderer"]))
        cb.activated.connect(lambda i: self.setv("renderer", RENDERERS[i]))
        cb.setMinimumWidth(220)
        c.addWidget(hbox(cb, None)[0])
        c.addWidget(wrap_label(self.tr_("l.renderhint"), "muted"))
        c = self.card(f, self.tr_("c.shaders"))
        c.addWidget(wrap_label(self.tr_("l.shaders"), "muted"))
        self.shader_lbl = QLabel()
        self.shader_lbl.setObjectName("cellTitle")
        self.shader_off = self.button(self.tr_("b.shoff"), lambda: self.setv("shader", "off"))
        w, lay = hbox(self.shader_lbl, self.shader_off, self.button(self.tr_("b.shpick"), self.pick_shader))
        lay.setStretch(0, 1)
        c.addWidget(w)
        c = self.card(f, self.tr_("c.textures"))
        c.addWidget(wrap_label(self.tr_("l.textures"), "muted"))
        self.tex_check = self.check("textures", self.tr_("l.texuse"))
        c.addWidget(self.tex_check)
        self.tex_edit = QLineEdit(self.s["texture_dir"])
        self.tex_edit.setReadOnly(True)
        self.tex_edit.setPlaceholderText(self.tr_("l.texdir"))
        w, lay = hbox(self.tex_edit, self.button(self.tr_("b.browse"), self.pick_textures))
        lay.setStretch(0, 1)
        c.addWidget(w)
        c.addWidget(self.check("dump_textures", self.tr_("l.texdump")))
        c.addWidget(wrap_label(self.tr_("l.texdumphint"), "muted"))
        c.addWidget(hbox(self.button(self.tr_("b.open"), self.open_dump), None)[0])
        f.addStretch(1)

    def build_controls(self, f):
        c = self.card(f, self.tr_("c.rewind"))
        c.addWidget(self.check("rewind", self.tr_("l.rewind")))
        c.addWidget(wrap_label(self.tr_("l.rewindhint"), "muted"))
        c = self.card(f, self.tr_("c.keyboard"))
        c.addWidget(wrap_label(self.tr_("l.keys"), "muted"))
        self.key_btns = self.button_table(c, KeyButton)
        self.key_warn = wrap_label("", "warn")
        c.addWidget(self.key_warn)
        c.addWidget(hbox(None, self.button(self.tr_("b.restore"), self.restore_keys))[0])
        self.key_note = ""
        self.refresh_keys()
        c = self.card(f, self.tr_("c.fixed"))
        c.addWidget(wrap_label(self.tr_("l.fixed"), "muted"))
        c = self.card(f, self.tr_("c.pad"))
        c.addWidget(wrap_label(self.tr_("l.pad"), "muted"))
        self.pad_btns = self.button_table(c, PadButton)
        self.pad_warn = wrap_label("", "warn")
        self.pad_warn.hide()
        c.addWidget(self.pad_warn)
        c.addWidget(hbox(None, self.button(self.tr_("b.restore"), self.restore_pad))[0])
        f.addStretch(1)

    def button_table(self, card, kind):
        """The PS1 pad's buttons in two columns, each with its KeyButton or PadButton."""
        g = QGridLayout()
        g.setHorizontalSpacing(10)
        g.setVerticalSpacing(6)
        g.setColumnStretch(1, 1)
        g.setColumnStretch(4, 1)
        g.setColumnMinimumWidth(2, 24)
        out, rows = {}, (len(BUTTONS) + 1) // 2
        for i, b in enumerate(BUTTONS):
            t = "btn." + b
            lb = QLabel(self.tr_(t) if t in TEXT["en"] else b.upper())
            if b in L.ART:
                lb = hbox(self.pad_picture(b), lb, None)[0]
            g.addWidget(lb, i % rows, i // rows * 3)
            out[b] = kind(self, b)
            out[b].set_capture(False)
            g.addWidget(out[b], i % rows, i // rows * 3 + 1)
        card.addLayout(g)
        return out

    def build_debug(self, f):
        c = self.card(f, self.tr_("c.cheats"))
        for k in CHEATS:
            c.addWidget(self.check(k, self.tr_("l." + k)))
        c.addWidget(wrap_label(self.tr_("l.cheathint"), "muted"))
        c = self.card(f, self.tr_("c.cards"))
        c.addWidget(wrap_label(self.tr_("l.cards"), "muted"))
        self.saves_edit = QLineEdit(self.saves_dir())
        self.saves_edit.setReadOnly(True)
        w, lay = hbox(self.saves_edit, self.button(self.tr_("b.browse"), self.pick_saves),
                      self.button(self.tr_("b.open"), self.open_saves))
        lay.setStretch(0, 1)
        c.addWidget(w)
        self.card_ui = []
        for n in range(2):
            t = QLabel(self.tr_("l.card", n + 1))
            t.setObjectName("cellTitle")
            info = QLabel()
            info.setObjectName("muted")
            exp = self.button(self.tr_("b.export"), lambda n=n: self.export_card(n))
            edit = self.button(self.tr_("b.edit"), lambda n=n: self.edit_card(n))
            c.addWidget(hbox(t, info, None, self.button(self.tr_("b.import"), lambda n=n: self.import_card(n)), exp, edit)[0])
            self.card_ui.append((info, exp, edit))
        self.refresh_cards()
        c = self.card(f, self.tr_("c.debug"))
        c.addWidget(self.check("debug_menu", self.tr_("l.debug")))
        c.addWidget(wrap_label(self.tr_("l.debughint"), "muted"))
        c = self.card(f, self.tr_("c.adv"))
        c.addWidget(wrap_label(self.tr_("l.adv"), "muted"))
        e = QLineEdit(self.s["options"])
        e.setPlaceholderText("--trace-cd")
        e.textChanged.connect(lambda t: self.setv("options", t))
        c.addWidget(e)
        f.addStretch(1)

    def build_log(self, f):
        mono = QFontDatabase.systemFont(QFontDatabase.FixedFont)
        mono.setPointSizeF(9.5)

        def code(lines):
            t = QPlainTextEdit()
            t.setObjectName("code")
            t.setFont(mono)
            t.setReadOnly(True)
            t.setMinimumHeight(int(QFontMetricsF(mono).lineSpacing() * lines + 22))
            return t
        c = self.card(f, self.tr_("c.cmd"))
        self.cmd_text = code(3)
        self.cmd_text.setFixedHeight(self.cmd_text.minimumHeight())
        c.addWidget(self.cmd_text)
        c = self.card(f, self.tr_("c.log"))
        self.log_text = code(14)
        self.log_text.setLineWrapMode(QPlainTextEdit.NoWrap)
        c.addWidget(self.log_text, 1)
        c.addWidget(wrap_label(self.tr_("c.logfile", self.log_path), "muted", sel=True))
        c.addWidget(wrap_label(self.tr_("l.version", VERSION), "muted"))
        f.setStretch(f.count() - 1, 1)
        self.show_log()

    def build_bar(self):
        bar = QWidget()
        h = QHBoxLayout(bar)
        h.setContentsMargins(18, 10, 18, 12)
        h.setSpacing(14)
        if "portrait" in L.ART:
            pic = QLabel()
            pm = L.ART["portrait"]
            pic.setPixmap(pm.scaled(pm.width() * 2, pm.height() * 2))
            h.addWidget(pic)
        self.help = wrap_label("", "help")
        pb = QProgressBar()
        pb.setTextVisible(False)
        pb.setFixedWidth(200)
        pb.setRange(0, 0)
        lb = QLabel(self.tr_("l.starting"))
        lb.setObjectName("helpSmall")
        self.start_box = hbox(lb, pb, None, spacing=10)[0]
        left = QVBoxLayout()
        left.addStretch(1)
        left.addWidget(self.help)
        left.addWidget(self.start_box)
        left.addStretch(1)
        h.addLayout(left, 1)
        self.stop_btn = self.button(self.tr_("b.stop"), self.stop)
        self.play_btn = L.PlayButton(self.tr_("b.play"))
        self.play_btn.setFixedSize(170, 58)
        self.play_btn.setCursor(Qt.PointingHandCursor)
        self.play_btn.clicked.connect(lambda _=False: self.play())
        h.addWidget(self.button(self.tr_("b.copylog"), self.copy_log))
        h.addWidget(self.stop_btn)
        h.addWidget(self.play_btn)
        bar.setMinimumHeight(104)
        return bar

    # ---- state shown
    def say(self, text, level="info"):
        self.status = (text, level)
        self.status_lbl.setText(text)
        self.dot.setStyleSheet("background: %s; border-radius: 5px;" % L.DOT[level])

    def refresh(self):
        s, run = self.s, self.running()
        parts = [self.tr_("sum.full") if s["fullscreen"] else self.tr_("sum.window", s["scale"])]
        parts.append(self.tr_("shape.auto") if s["shape"] == "auto" else s["shape"])
        if s["renderer"]:
            parts.append({"opengl": "OpenGL", "software": "Software"}.get(s["renderer"], "Direct3D"))
        if s["debug_menu"]:
            parts.append(self.tr_("sum.debug"))
        self.summary.setText("  ·  ".join(parts + ["v" + VERSION]))
        self.update_lbl.setText('<a href="%s" style="color: #a3281c">%s</a>' % (self.update[1], self.tr_("s.newver", self.update[0]))
                                if self.update else "")
        on = shader_presets.preset_path(self.base, s["shader"]) is not None
        self.shader_lbl.setText(launcher_shaders.shader_name(s["shader"]) if on else self.tr_("sh.off"))
        self.shader_off.setVisible(on)
        self.filters.setEnabled(not on)
        self.disc_btn.setText(self.tr_("b.cancel" if self.unpacker else "b.browse"))
        self.disc_btn.setEnabled(not run)
        self.play_btn.setEnabled(not run and not self.unpacker and self.disc_state in PLAYABLE)
        self.stop_btn.setVisible(run)
        self.start_box.setVisible(run and self.starting)
        try:
            self.cmd_text.setPlainText(subprocess.list2cmdline(build_command(s, self.saves_dir())))
        except ValueError:
            self.cmd_text.setPlainText(self.tr_("s.badopts"))

    def refresh_cards(self):
        for (info, exp, edit), name in zip(self.card_ui, CARDS):
            try:
                t = time.strftime("%Y-%m-%d %H:%M", time.localtime(os.path.getmtime(os.path.join(self.saves_dir(), name))))
                info.setText(self.tr_("card.has", t))
                exp.setEnabled(True)
                edit.setEnabled(True)
            except OSError:
                info.setText(self.tr_("card.none"))
                exp.setEnabled(False)
                edit.setEnabled(False)

    def refresh_keys(self):
        used = {}
        for b, kb in self.key_btns.items():
            kb.set_capture(False)
            used.setdefault(self.s["keys"][b], []).append(b)
        msg = [self.tr_("clash", k, ", ".join(self.tr_("btn." + b) if "btn." + b in TEXT["en"] else b.upper() for b in bs))
               for k, bs in used.items() if len(bs) > 1]
        self.key_warn.setText("\n".join(([self.key_note] if self.key_note else []) + msg))
        self.key_warn.setVisible(bool(self.key_warn.text()))

    def set_key(self, b, name):
        self.key_note = self.tr_("fixedkey", name) if name in WINDOW_KEYS else ""
        if not self.key_note:
            self.setv("keys", dict(self.s["keys"], **{b: name}))
        self.refresh_keys()

    def restore_keys(self):
        self.key_note = ""
        self.setv("keys", dict(DEFAULT_KEYS))
        self.refresh_keys()

    # ---- controller
    def pad_text(self, b):
        def name(src):
            m = re.fullmatch(r"(dp|left|right)(up|down|left|right|[xy][+-])", src)
            if not m:
                return PAD_NAMES.get(src, src.upper())
            arrow = {"up": "↑", "down": "↓", "left": "←", "right": "→", "x-": "←", "x+": "→", "y-": "↑", "y+": "↓"}[m.group(2)]
            return self.tr_({"dp": "pad.dpad", "left": "pad.left", "right": "pad.right"}[m.group(1)], arrow)
        return " / ".join(name(x) for x in self.s["pad"][b].split(";") if x) or self.tr_("unbound")

    def ask_pad(self, kb):
        """Waits for a press on a controller for kb's button (None: stops waiting).  The game's window program reads the
        controller, so a button has here the name it has in the game."""
        if self.pad_proc:
            self.pad_proc.kill()
            self.pad_proc = None
        for x in self.pad_btns.values():
            x.set_capture(x is kb)
        self.pad_note("")
        if not kb:
            return
        try:
            p = self.pad_proc = subprocess.Popen([helper("tomba2-view"), "--pad-events"], stdin=subprocess.DEVNULL, stdout=subprocess.PIPE,
                                                 stderr=subprocess.DEVNULL, creationflags=NO_CONSOLE)
        except OSError:
            self.ask_pad(None)
            return self.pad_note(self.tr_("nopadprog", helper("tomba2-view")))
        seen = []

        def got(line):
            if p is not self.pad_proc:
                return                          # an answer to an older question
            word, _, rest = line.partition(" ")
            if word == "controller":
                seen.append(rest)
                self.pad_note("")
            elif word == "source":
                self.set_pad(kb.b, rest)
            elif word == "end":                 # nobody pressed anything
                self.ask_pad(None)

        def none():
            if p is self.pad_proc and not seen:
                self.pad_note(self.tr_("nopad"))

        def work():
            for line in p.stdout:
                self.from_thread(lambda line=line.decode("utf-8", "replace").strip(): got(line))
            p.wait()
            self.from_thread(lambda: got("end"))
        threading.Thread(target=work, daemon=True).start()
        QTimer.singleShot(3000, none)

    def from_thread(self, fn):
        try:
            self.bridge.call.emit(fn)
        except RuntimeError:                    # the window closed meanwhile
            pass

    def pad_note(self, text):
        self.pad_warn.setText(text)
        self.pad_warn.setVisible(bool(text))

    def set_pad(self, b, src):
        pad = {n: ";".join(x for x in v.split(";") if x != src) for n, v in self.s["pad"].items()}    # it works one thing only
        pad[b] = src
        self.setv("pad", pad)
        self.ask_pad(None)

    def restore_pad(self):
        self.setv("pad", dict(DEFAULT_PAD))
        self.ask_pad(None)

    # ---- disc
    def dragEnterEvent(self, e):
        if any(u.isLocalFile() for u in e.mimeData().urls()) and not self.running() and not self.unpacker:
            e.acceptProposedAction()

    def dropEvent(self, e):
        self.set_disc(next(u.toLocalFile() for u in e.mimeData().urls() if u.isLocalFile()))

    def pick_disc(self):
        p, _ = QFileDialog.getOpenFileName(self, self.tr_("c.disc"), os.path.dirname(self.s["disc"]),
                                           "%s (*.cue *.bin *.img *.iso *.car *.chd *.zip *.7z);;%s (*)" % (self.tr_("f.images"), self.tr_("f.all")))
        if p:
            self.set_disc(p)

    def set_disc(self, p):
        p = os.path.normpath(p)
        if Unpacker.kind(p):
            return self.unpack_disc(p)
        self.disc_edit.setText(p)
        self.setv("disc", p)
        self.show_page("play")
        self.check_disc()

    def unpack_disc(self, p):
        """A compressed image: unpacked once to disc/tomba2.img beside the saves, checked, and used from there.  The disc that
        was chosen stays when it does not work."""
        if self.running() or self.unpacker:
            return
        self.show_page("play")
        self.check_id += 1                       # an answer about the other disc would hide the progress
        final = os.path.join(self.base, "disc", "tomba2.img")
        tmp = final + ".part"

        def percent(n):
            if n != u.shown:
                u.shown = n
                self.from_thread(lambda: self.unpacker is u and self.say(self.tr_("s.unpacking", n), "busy"))

        def done(r):
            self.unpacker = None
            if not r:
                try:
                    os.replace(tmp, final)
                    return self.set_disc(final)
                except OSError as e:
                    r = ("s.unpackerr", e)
            Unpacker.remove(tmp)
            self.disc_state = state
            self.say(self.tr_(*r), "info" if r[0] == "s.cancelled" else "bad")
            if state is None:                    # it was still being checked
                self.check_disc(quiet=True)
            self.refresh()

        def work():
            r = u.run()
            if not r:
                st, detail, _ = read_disc(tmp)
                if st not in PLAYABLE:
                    r = ("s." + st, detail)
            self.from_thread(lambda: done(r))
        state = self.disc_state
        u = self.unpacker = Unpacker(p, tmp, percent)
        u.shown = None
        self.say(self.tr_("s.unpacking", 0), "busy")
        self.refresh()
        self.unpack_thread = threading.Thread(target=work, daemon=True)
        self.unpack_thread.start()

    def check_disc(self, quiet=False):
        """Reads the image in a thread; only the answer to the last question counts.  quiet: the message shown stays."""
        self.check_id += 1
        me, p = self.check_id, self.s["disc"]
        self.disc_state = None
        if not p or not os.path.isfile(p):
            if not quiet:
                self.say(self.tr_("s.missing", p) if p else self.tr_("s.nodisc"), "bad" if p else "info")
            self.refresh()
            return
        if not quiet:
            self.say(self.tr_("s.checking"), "busy")
        self.refresh()

        def done(state, detail, sprites):
            if me != self.check_id:
                return
            self.disc_state = state
            if sprites and not L.ART:            # the first good disc: the window again, with the game's sprites
                L.set_art(sprites)
                self.build()
            if not self.running() and not quiet:
                self.say(self.tr_("s." + state, detail, SERIALS.get(detail, "")), "ok" if state in PLAYABLE else "bad")
            self.refresh()

        def work():
            r = read_disc(p)
            self.from_thread(lambda: done(*r))
        threading.Thread(target=work, daemon=True).start()

    # ---- memory cards
    def viewer(self):
        return helper("tomba2-view")

    def pick_shader(self):
        if self.shader_loading:                 # its window was closed while the shaders were coming
            return self.box(self.tr_("s.shdl", ""))
        disc, saves = self.s["disc"], os.path.join(self.base, "shaders", "previews")
        still = (lambda out: shader_presets.still_cmd(game_binary(), disc, saves, out)) if self.disc_state in PLAYABLE else None
        d = launcher_shaders.ShaderPicker(self, self.s["shader"], self.s["shader_params"], self.s["shader_favs"], still)
        if d.exec():
            self.s["shader_params"] = d.params
            self.setv("shader", d.choice)
        self.setv("shader_favs", d.favourites)

    def pick_textures(self):
        p = QFileDialog.getExistingDirectory(self, self.tr_("c.textures"), self.s["texture_dir"] or self.base)
        if p:
            self.s["texture_dir"] = os.path.normpath(p)
            self.tex_edit.setText(self.s["texture_dir"])
            self.setv("textures", True)
            self.tex_check.setChecked(True)

    def open_dump(self):
        os.makedirs(dump_dir(), exist_ok=True)
        QDesktopServices.openUrl(QUrl.fromLocalFile(dump_dir()))

    def pick_saves(self):
        if self.running():
            return self.box(self.tr_("s.cardbusy"))
        d = QFileDialog.getExistingDirectory(self, self.tr_("c.cards"), self.saves_dir())
        if d:
            self.setv("save_dir", os.path.normpath(d))
            self.saves_edit.setText(self.saves_dir())
            self.refresh_cards()

    def open_saves(self):
        os.makedirs(self.saves_dir(), exist_ok=True)
        QDesktopServices.openUrl(QUrl.fromLocalFile(self.saves_dir()))

    def import_card(self, n):
        if self.running():
            return self.box(self.tr_("s.cardbusy"))
        p, _ = QFileDialog.getOpenFileName(self, self.tr_("b.import"), "", "%s (*.mcd *.mcr *.mc *.srm *.gme);;%s (*)"
                                           % (self.tr_("f.cards"), self.tr_("f.all")))
        if p:
            self.install_card(n, p)

    @staticmethod
    def free_backup(dst):
        k = 1
        while os.path.exists("%s.bak%d" % (dst, k)):
            k += 1
        return "%s.bak%d" % (dst, k)

    def edit_card(self, n):
        if self.running():
            return self.box(self.tr_("s.cardbusy"))
        try:
            with A.Disc(self.s["disc"]) as d:
                exe = d.file("MAIN.EXE")
            if hashlib.sha1(exe).hexdigest() == MAIN_SHA1_DEMO:
                return self.box(self.tr_("s.editdemo"))
            names = tomba2_save.Names(exe)
        except (OSError, ValueError, KeyError, struct.error):
            return self.box(self.tr_("s.editdisc"))
        dst = os.path.join(self.saves_dir(), CARDS[n])
        try:
            with open(dst, "rb") as f:
                card = f.read()
            if not tomba2_save.saves(bytearray(card)):
                return self.box(self.tr_("s.nosaves"))
            e = launcher_saves.SaveEditor(self, self.tr_, card, names)
            if not e.exec() or not e.result_card:
                return
            if self.running():
                return self.box(self.tr_("s.cardbusy"))
            bak = self.free_backup(dst)
            shutil.copy2(dst, bak)
            with open(dst + ".tmp", "wb") as f:
                f.write(e.result_card)
            os.replace(dst + ".tmp", dst)
        except OSError as e:
            return self.box(self.tr_("s.carderr", e))
        self.refresh_cards()
        self.say(self.tr_("s.edited", n + 1, os.path.basename(bak)), "ok")

    def install_card(self, n, p):
        """p becomes card n; the card it replaces is kept beside it, never overwritten."""
        dst = os.path.join(self.saves_dir(), CARDS[n])
        try:
            data = read_card(p)
            os.makedirs(self.saves_dir(), exist_ok=True)
            if os.path.exists(dst):
                bak = self.free_backup(dst)
                if QMessageBox.question(self, self.tr_("title"), self.tr_("q.replace", n + 1, os.path.basename(bak))) \
                        != QMessageBox.Yes:
                    return
                shutil.copy2(dst, bak)
            with open(dst + ".tmp", "wb") as f:
                f.write(data)
            os.replace(dst + ".tmp", dst)
        except ValueError:
            return self.box(self.tr_("s.badcard"))
        except OSError as e:
            return self.box(self.tr_("s.carderr", e))
        self.refresh_cards()
        self.say(self.tr_("s.imported", n + 1), "ok")

    def export_card(self, n):
        p, _ = QFileDialog.getSaveFileName(self, self.tr_("b.export"), CARDS[n], "%s (*.mcd *.mcr)" % self.tr_("f.cards"))
        if p:
            try:
                shutil.copyfile(os.path.join(self.saves_dir(), CARDS[n]), p)
                self.say(self.tr_("s.exported", n + 1), "ok")
            except OSError as e:
                self.box(self.tr_("s.carderr", e))

    # ---- running the game
    def box(self, text):
        QMessageBox.warning(self, self.tr_("title"), text)

    def play(self):
        if self.running() or self.disc_state not in PLAYABLE:
            return
        try:
            cmd = build_command(self.s, self.saves_dir())
        except ValueError:
            return self.box(self.tr_("s.badopts"))
        if not os.path.isfile(cmd[0]):
            return self.box(self.tr_("s.nobin", cmd[0]))
        try:
            os.makedirs(self.saves_dir(), exist_ok=True)
            with open(self.log_path, "w", encoding="utf-8", errors="replace") as log:
                log.write("[launcher] version %s\n[launcher] %s\n" % (VERSION, subprocess.list2cmdline(cmd)))
                log.flush()
                # the working directory: F12's screenshots land there
                self.proc = subprocess.Popen(cmd, cwd=self.base, stdin=subprocess.DEVNULL, stdout=log, stderr=subprocess.STDOUT,
                                             creationflags=NO_CONSOLE)
        except OSError as e:
            return self.box(self.tr_("s.cantrun", e))
        self.starting, self.stopping = True, False
        self.say(self.tr_("s.running"), "ok")
        self.refresh()
        self.timer.start(300)

    def log_lines(self):
        try:
            with open(self.log_path, encoding="utf-8", errors="replace") as f:
                return f.read().splitlines()
        except OSError:
            return []

    def show_log(self):
        lines = self.log_lines()
        tail = lines[-40:]
        fatal = [l for l in lines[:-40] if "FATAL" in l][:4]
        text = "\n".join(fatal + (["…"] if fatal else []) + tail)
        if text != self.log_text.toPlainText():
            self.log_text.setPlainText(text)
            self.log_text.verticalScrollBar().setValue(self.log_text.verticalScrollBar().maximum())
        return lines

    def poll(self):
        if self.proc is None:
            return self.timer.stop()
        code = self.proc.poll()
        lines = self.show_log()
        if self.starting and any(l.startswith("tomba2-view: SDL ") for l in lines):    # the viewer's first line: the window is open
            self.starting = False
            self.timer.setInterval(1000)
            self.refresh()
        if code is None:
            return
        self.timer.stop()
        self.proc, self.starting = None, False
        if code == 0 or self.stopping:
            self.say(self.tr_("s.ended"), "info")
        else:
            last = next((l for l in reversed(lines) if "FATAL" in l), lines[-1] if len(lines) > 1 else self.tr_("s.nolog"))
            self.say(self.tr_("s.stopped", code, last), "bad")
            self.show_page("play")
        self.refresh()
        self.refresh_cards()
        self.raise_()
        self.activateWindow()

    def stop(self):
        if self.running():
            self.stopping = True
            self.proc.terminate()

    def copy_log(self):
        lines = self.log_lines()
        QApplication.clipboard().setText("\n".join(lines))
        self.say(self.tr_("s.copied", len(lines)), "info")

    def closeEvent(self, e):
        self.stop()
        self.ask_pad(None)
        if self.unpacker:
            self.unpacker.cancel()
            self.unpack_thread.join(5)
            Unpacker.remove(self.unpacker.out)
        save_settings(self.base, self.s)
        e.accept()


def make_app():
    QApplication.setHighDpiScaleFactorRoundingPolicy(Qt.HighDpiScaleFactorRoundingPolicy.PassThrough)
    app = QApplication.instance() or QApplication(sys.argv[:1])
    app.setStyle(QStyleFactory.create("Fusion"))
    L.load_fonts()
    f = QFont("Grandstander")
    f.setHintingPreference(QFont.PreferNoHinting)       # Windows bends the small letters otherwise
    f.setPointSizeF(10)
    app.setFont(f)
    app.setApplicationName("Tomba! 2 launcher")
    return app


def main():
    app = make_app()
    if sys.argv[1:2] == ["--write-ico"]:
        L.write_ico(sys.argv[2])
        return 0
    if sys.argv[1:2] == ["--write-android-icon"]:       # the painted 2, for a published APK
        for n, px in (("mdpi", 48), ("hdpi", 72), ("xhdpi", 96), ("xxhdpi", 144), ("xxxhdpi", 192)):
            d = os.path.join(sys.argv[2], "mipmap-" + n)
            os.makedirs(d, exist_ok=True)
            L.icon_pixmap(px).save(os.path.join(d, "ic_launcher.png"))
        return 0
    if sys.argv[1:2] == ["--set-exe-icon"]:
        state, detail, sprites = read_disc(sys.argv[3])
        if "icon" not in sprites:
            return "no icon from %s (%s, %s)" % (sys.argv[3], state, detail)
        L.set_art(sprites)
        L.set_exe_icon(sys.argv[2])
        return 0
    w = App()
    w.show()
    return app.exec()


if __name__ == "__main__":
    sys.exit(main())
