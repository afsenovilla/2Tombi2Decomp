#!/usr/bin/env python3
"""Launcher of the native port (tomba2-launcher.exe, docs/PORT.md "The launcher"): a window to pick the player's own
disc image, set the picture, the keyboard, the memory cards and the debug menu, and play.  Qt (PySide6), the design of
Tombi-Decomp's tools/port_launcher.py (MIT, same author).  No game data is bundled: tomba2 reads the disc image
itself; the launcher only checks it (the serial in SYSTEM.CNF and the SHA-1 of MAIN.EXE) and builds the command line.

  python3 tools/port_launcher.py                    # from a checkout: runs build/port/tomba2 (Windows: build/port-win/tomba2.exe)
  python3 tools/port_launcher.py --write-ico F.ico  # the icon, for PyInstaller (.github/workflows/launcher-exe.yml)

Settings: tomba2-launcher.json next to the exe (%APPDATA%\\Tomba2-port when that folder is not writable, ~/.config/
tomba2-port from a checkout); the .ini of the first, plain Win32 launcher is read once, so its disc is kept."""
import hashlib, json, os, re, shlex, shutil, struct, subprocess, sys, threading, time

try:
    from PySide6.QtCore import Qt, QEvent, QSize, QTimer, QUrl
    from PySide6.QtGui import QDesktopServices, QFont, QFontDatabase, QFontMetricsF, QGuiApplication
    from PySide6.QtWidgets import QApplication, QButtonGroup, QCheckBox, QComboBox, QFileDialog, QFrame, QGridLayout, \
        QLabel, QLineEdit, QMainWindow, QMessageBox, QPlainTextEdit, QProgressBar, QPushButton, QScrollArea, \
        QSizePolicy, QStackedWidget, QStyleFactory, QVBoxLayout, QWidget
except ImportError as _e:
    sys.exit("tomba2 launcher: PySide6 is needed (pip install PySide6-Essentials): %s" % _e)

import launcher_look as L
from launcher_look import hbox, wrap_label

MAIN_SHA1 = "f41c4065788e8c838cbd8b22f0fff6d4bc7de49a"     # MAIN.EXE of SCUS-94454 (config/main.yaml, port/runtime/main_port.c)
SERIALS = {"SCUS-94454": "USA"}                            # what the port runs
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
FROZEN = bool(getattr(sys, "frozen", False))
CARD_SIZE = 128 * 1024
CARDS = ("tomba2_mc0.mcd", "tomba2_mc1.mcd")               # port/shims/card.c
LANGS = {"en": "English", "es": "Español"}
RENDERERS = ["", "direct3d11", "direct3d12", "direct3d", "opengl", "software"] if os.name == "nt" else ["", "opengl", "software"]
BUTTONS = ["up", "down", "left", "right", "cross", "circle", "square", "triangle",
           "l1", "r1", "l2", "r2", "start", "select"]
DEFAULT_KEYS = {"up": "Up", "down": "Down", "left": "Left", "right": "Right", "cross": "X", "circle": "D", "square": "Z",
                "triangle": "S", "l1": "Q", "r1": "W", "l2": "A", "r2": "E", "start": "Return", "select": "Backspace"}
DEFAULTS = {"language": "en", "disc": "", "save_dir": "", "scale": 3, "fullscreen": False, "renderer": "",
            "linear": False, "debug_menu": False, "noclip": False, "options": "", "keys": DEFAULT_KEYS}
PAGES = [("play", "▶"), ("gfx", "▣"), ("controls", "✛"), ("debug", "✦"), ("log", "☰")]

TEXT = {
    "en": {
        "title": "Tomba! 2 (PC port)", "nav.play": "Play", "nav.gfx": "Graphics", "nav.controls": "Controls",
        "nav.debug": "Debug menu", "nav.log": "Log", "uilang": "Launcher language",
        "c.disc": "Your game", "l.disc": "Your own disc image of Tomba! 2 USA (SCUS-94454): .cue, .bin, .img or .iso. "
        "You can also drop the file on this window. A .bin / .cue is best: an .iso has no music or voices.",
        "b.browse": "Browse…", "b.play": "Play", "b.stop": "Close the game", "b.copylog": "Copy log",
        "s.nodisc": "Pick your disc image.", "s.checking": "Checking the disc…",
        "s.ok": "Tomba! 2 USA (SCUS-94454), verified.",
        "s.iso": "Tomba! 2 USA (SCUS-94454), verified. This image has no music or voices (2048-byte sectors): use a .bin / .cue to hear them.",
        "s.missing": "The disc image is not there any more: {0}", "s.notdisc": "Not a PlayStation disc image: {0}",
        "s.other": "This disc is {0}. The port only runs Tomba! 2 USA (SCUS-94454).",
        "s.modified": "SCUS-94454, but its MAIN.EXE is not the original one (a patched or damaged image): the port cannot run it.",
        "s.running": "Playing… (closing the game window ends it)", "s.ended": "The game was closed.",
        "s.stopped": "The game stopped with an error (code {0}): {1}", "s.nolog": "no message in the log",
        "s.nobin": "The game program is missing: {0}\n\nUnzip the whole archive into one folder.",
        "s.cantrun": "The game could not be started: {0}", "s.copied": "Log copied ({0} lines).",
        "s.badopts": "The additional options have an unclosed quote.",
        "l.starting": "Starting the game…",
        "c.cards": "Memory cards", "l.cards": "The game saves on two PlayStation memory cards (128 KB files, the format of the usual emulators). "
        "Folder:", "l.card": "Card {0}", "card.none": "empty: the game creates it", "card.has": "last saved {0}",
        "b.import": "Import…", "b.export": "Export…", "b.open": "Open folder",
        "q.replace": "Replace memory card {0}? The current one is kept as {1}.",
        "s.badcard": "Not a memory card file (.mcd, .mcr, .mc, .srm or .gme of one 128 KB card).",
        "s.imported": "Memory card {0} imported.", "s.exported": "Memory card {0} exported.", "s.carderr": "The file could not be copied: {0}",
        "s.cardbusy": "Close the game first: it is using the memory cards.",
        "c.window": "Window", "l.scale": "Window size", "l.fullscreen": "Fullscreen (F11 in the game)",
        "c.picture": "Picture", "l.renderer": "Renderer", "r.auto": "Automatic", "r.software": "Software (slower)",
        "l.renderhint": "Change it only if the picture looks wrong or the game window does not open.",
        "l.filter": "Pixels", "f.sharp": "Sharp", "f.smooth": "Smooth",
        "c.keyboard": "Keyboard", "l.keys": "Click a key, then press the new one. Esc cancels.",
        "press": "Press a key…", "b.restore": "Restore defaults", "clash": "{0} is used by: {1}",
        "c.fixed": "Keys in the game window", "l.fixed": "F: window size · F11: fullscreen · F12: screenshot · F1: debug menu (if it is on) · Esc: quit",
        "fixedkey": "{0} already has a use in the game window: choose another key.",
        "c.pad": "Controller", "l.pad": "Xbox and most other controllers work without setting anything up: d-pad or left stick, "
        "A = Cross, B = Circle, X = Square, Y = Triangle, LB / RB = L1 / R1, LT / RT = L2 / R2, Start, Back = Select.",
        "c.debug": "Debug menu", "l.debug": "Enable the debug menu",
        "l.debughint": "In the game, Select + L1 + R1 or F1 opens it: walk through walls, fly, infinite vitality, maximum AP, "
        "warp to any area, position overlay and game speed. A warp skips the story, so an area may not behave as in a real playthrough: "
        "do not save over a good game.",
        "l.noclip": "Start with noclip on (walk through walls)",
        "c.adv": "Additional options", "l.adv": "Options of the game program added to the command line, for tests.",
        "c.cmd": "Command", "c.log": "Last lines of the log", "c.logfile": "Log file: {0}",
        "sum.window": "{0}x window", "sum.full": "fullscreen", "sum.debug": "debug menu", "f.images": "PlayStation disc images", "f.cards": "Memory cards", "f.all": "All files",
        "btn.up": "Up", "btn.down": "Down", "btn.left": "Left", "btn.right": "Right", "btn.cross": "Cross ✕", "btn.circle": "Circle ○",
        "btn.square": "Square □", "btn.triangle": "Triangle △", "btn.start": "Start", "btn.select": "Select",
    },
    "es": {
        "title": "Tombi! 2 (port para PC)", "nav.play": "Jugar", "nav.gfx": "Gráficos", "nav.controls": "Controles",
        "nav.debug": "Menú de depuración", "nav.log": "Registro", "uilang": "Idioma del launcher",
        "c.disc": "Tu juego", "l.disc": "La imagen de tu propio disco de Tomba! 2 USA (SCUS-94454): .cue, .bin, .img o .iso. "
        "También puedes soltar el archivo en esta ventana. Mejor .bin / .cue: un .iso no tiene música ni voces.",
        "b.browse": "Elegir…", "b.play": "Jugar", "b.stop": "Cerrar el juego", "b.copylog": "Copiar registro",
        "s.nodisc": "Elige la imagen de tu disco.", "s.checking": "Comprobando el disco…",
        "s.ok": "Tomba! 2 USA (SCUS-94454), verificado.",
        "s.iso": "Tomba! 2 USA (SCUS-94454), verificado. Esta imagen no tiene música ni voces (sectores de 2048 bytes): usa un .bin / .cue para oírlas.",
        "s.missing": "La imagen del disco ya no está: {0}", "s.notdisc": "No es una imagen de disco de PlayStation: {0}",
        "s.other": "Este disco es {0}. El port solo funciona con Tomba! 2 USA (SCUS-94454).",
        "s.modified": "Es SCUS-94454, pero su MAIN.EXE no es el original (imagen parcheada o dañada): el port no puede usarla.",
        "s.running": "Jugando… (cerrar la ventana del juego lo termina)", "s.ended": "El juego se ha cerrado.",
        "s.stopped": "El juego se paró con un error (código {0}): {1}", "s.nolog": "sin mensaje en el registro",
        "s.nobin": "Falta el programa del juego: {0}\n\nDescomprime el archivo entero en una carpeta.",
        "s.cantrun": "No se pudo arrancar el juego: {0}", "s.copied": "Registro copiado ({0} líneas).",
        "s.badopts": "Las opciones adicionales tienen unas comillas sin cerrar.",
        "l.starting": "Arrancando el juego…",
        "c.cards": "Tarjetas de memoria", "l.cards": "El juego guarda en dos tarjetas de memoria de PlayStation (archivos de 128 KB, el formato de los emuladores habituales). "
        "Carpeta:", "l.card": "Tarjeta {0}", "card.none": "vacía: la crea el juego", "card.has": "guardada el {0}",
        "b.import": "Importar…", "b.export": "Exportar…", "b.open": "Abrir carpeta",
        "q.replace": "¿Sustituir la tarjeta de memoria {0}? La actual se guarda como {1}.",
        "s.badcard": "No es un archivo de tarjeta de memoria (.mcd, .mcr, .mc, .srm o .gme de una tarjeta de 128 KB).",
        "s.imported": "Tarjeta de memoria {0} importada.", "s.exported": "Tarjeta de memoria {0} exportada.", "s.carderr": "No se pudo copiar el archivo: {0}",
        "s.cardbusy": "Cierra antes el juego: está usando las tarjetas de memoria.",
        "c.window": "Ventana", "l.scale": "Tamaño de la ventana", "l.fullscreen": "Pantalla completa (F11 en el juego)",
        "c.picture": "Imagen", "l.renderer": "Dibujado", "r.auto": "Automático", "r.software": "Software (más lento)",
        "l.renderhint": "Cámbialo solo si la imagen se ve mal o no se abre la ventana del juego.",
        "l.filter": "Píxeles", "f.sharp": "Nítidos", "f.smooth": "Suavizados",
        "c.keyboard": "Teclado", "l.keys": "Pulsa una tecla de la lista y luego la nueva. Esc cancela.",
        "press": "Pulsa una tecla…", "b.restore": "Valores por defecto", "clash": "{0} se usa en: {1}",
        "c.fixed": "Teclas de la ventana del juego", "l.fixed": "F: tamaño de la ventana · F11: pantalla completa · F12: captura · F1: menú de depuración (si está activado) · Esc: salir",
        "fixedkey": "{0} ya tiene un uso en la ventana del juego: elige otra tecla.",
        "c.pad": "Mando", "l.pad": "Los mandos de Xbox y casi todos los demás funcionan sin configurar nada: cruceta o stick izquierdo, "
        "A = Cruz, B = Círculo, X = Cuadrado, Y = Triángulo, LB / RB = L1 / R1, LT / RT = L2 / R2, Start, Back = Select.",
        "c.debug": "Menú de depuración", "l.debug": "Activar el menú de depuración",
        "l.debughint": "En el juego se abre con Select + L1 + R1 o F1: atravesar paredes, volar, vitalidad infinita, AP al máximo, "
        "ir a cualquier zona, posición en pantalla y velocidad del juego. Ir a una zona se salta la historia, así que puede no comportarse como en una partida real: "
        "no guardes encima de una partida buena.",
        "l.noclip": "Empezar con noclip activado (atravesar paredes)",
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
        for k, d in DEFAULTS.items():          # a value of the wrong type (a hand-edited file) keeps the default
            if type(found.get(k)) is type(d):
                s[k] = found[k]
    s["keys"] = {b: k if isinstance(k := s["keys"].get(b), str) and k else DEFAULT_KEYS[b] for b in BUTTONS}
    if s["language"] not in LANGS:
        s["language"] = "en"
    if s["renderer"] not in RENDERERS:
        s["renderer"] = ""
    s["scale"] = min(6, max(1, s["scale"]))
    return s


def save_settings(base, s):
    p = os.path.join(base, "tomba2-launcher.json")
    try:
        with open(p + ".tmp", "w", encoding="utf-8") as f:
            json.dump(s, f, indent=1, ensure_ascii=False)
        os.replace(p + ".tmp", p)
    except OSError:
        pass


# ---------------------------------------------------------------------------------------------- disc and cards
def bin_of_cue(path):
    """The first FILE of a .cue (next to it); any other path as is."""
    if not path.lower().endswith(".cue"):
        return path
    with open(path, encoding="utf-8", errors="replace") as f:
        m = re.search(r'^\s*FILE\s+(?:"([^"]+)"|(\S+))', f.read(1 << 16), re.M | re.I)
    if not m:
        raise ValueError("no FILE line in the .cue")
    return os.path.join(os.path.dirname(path), m.group(1) or m.group(2))


def read_disc(path):
    """(state, detail) of a disc image.  States: ok, iso (ok, but without XA audio), other (detail: its serial),
    modified, notdisc (detail: why)."""
    try:
        with open(bin_of_cue(path), "rb") as f:
            for ss, uo in ((2352, 24), (2352, 16), (2048, 0)):
                f.seek(16 * ss + uo)
                pvd = f.read(2048)
                if pvd[1:6] == b"CD001":
                    break
            else:
                return "notdisc", "no ISO9660 file system"

            def data(lba, size):
                out = b""
                for i in range((size + 2047) // 2048):
                    f.seek((lba + i) * ss + uo)
                    out += f.read(2048)
                return out[:size]
            lba, size = struct.unpack("<I", pvd[158:162])[0], struct.unpack("<I", pvd[166:170])[0]
            d, i, files = data(lba, min(size, 1 << 18)), 0, {}
            while i < len(d):
                n = d[i]
                if n == 0:
                    i = (i // 2048 + 1) * 2048
                    continue
                name = d[i + 33:i + 33 + d[i + 32]].decode("ascii", "replace").split(";")[0].upper()
                files[name] = struct.unpack("<I", d[i + 2:i + 6])[0], struct.unpack("<I", d[i + 10:i + 14])[0]
                i += n
            if "SYSTEM.CNF" not in files:
                return "notdisc", "no SYSTEM.CNF"
            cnf = data(files["SYSTEM.CNF"][0], min(files["SYSTEM.CNF"][1], 4096)).decode("ascii", "replace")
            m = re.search(r"([A-Z]{4})[_-](\d{3})\.?(\d{2})", cnf.upper())
            serial = "%s-%s%s" % m.groups() if m else "?"
            if serial not in SERIALS:
                return "other", serial
            if "MAIN.EXE" not in files or files["MAIN.EXE"][1] > 8 << 20 or \
                    hashlib.sha1(data(*files["MAIN.EXE"])).hexdigest() != MAIN_SHA1:
                return "modified", serial
            return ("ok" if ss == 2352 else "iso"), serial
    except (OSError, ValueError, struct.error, IndexError) as e:
        return "notdisc", str(e)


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


def build_command(s, saves):
    cmd = [game_binary(), "--disc", s["disc"], "--window", "--save-dir", saves]
    if s["fullscreen"]:
        cmd.append("--fullscreen")
    if s["renderer"]:
        cmd += ["--renderer", s["renderer"]]
    if s["linear"]:
        cmd.append("--linear")
    cmd += ["--viewer-arg", "--scale", "--viewer-arg", str(s["scale"])]
    keys = ",".join("%s=%s" % (b, s["keys"][b]) for b in BUTTONS if s["keys"][b] != DEFAULT_KEYS[b])
    if keys:
        cmd += ["--viewer-arg", "--keys", "--viewer-arg", keys]
    if s["debug_menu"]:
        cmd.append("--debug-menu")
        if s["noclip"]:
            cmd.append("--noclip")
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


class App(QMainWindow):
    def __init__(self):
        super().__init__()
        self.base = base_dir()
        self.s = load_settings(self.base)
        self.log_path = os.path.join(self.base, "tomba2.log")
        self.page, self.proc, self.starting = "play", None, False
        self.disc_state, self.check_id = None, 0
        self.status = ("", "info")
        self.bridge = L.Bridge()
        self.wheel_guard = L.WheelGuard(self)
        QApplication.instance().installEventFilter(self.wheel_guard)
        self.timer = QTimer(self)
        self.timer.timeout.connect(self.poll)
        self.setWindowIcon(L.window_icon())
        self.setAcceptDrops(True)
        w, h = 1010, 720
        if QGuiApplication.primaryScreen():
            r = QGuiApplication.primaryScreen().availableGeometry()
            w, h = min(w, r.width()), min(h, r.height() - 40)
        self.resize(w, h)
        self.setMinimumSize(min(w, 860), min(h, 560))
        self.apply_theme()
        QGuiApplication.styleHints().colorSchemeChanged.connect(lambda *_: (self.apply_theme(), self.build()))
        self.build()
        self.check_disc()

    def tr_(self, key, *args):
        t = TEXT[self.s["language"]].get(key) or TEXT["en"].get(key) or key
        return t.format(*args) if args else t

    def apply_theme(self):
        name = L.theme_name()
        self.setPalette(L.launcher_palette(L.THEMES[name]))
        self.setStyleSheet(L.launcher_qss(L.THEMES[name], name))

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
        fr.setObjectName("card")
        v = QVBoxLayout(fr)
        v.setContentsMargins(20, 16, 20, 18)
        v.setSpacing(8)
        t = QLabel(title)
        t.setObjectName("cardTitle")
        v.addWidget(t)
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
        lay.setContentsMargins(28, 22, 28, 22)
        lay.setSpacing(14)
        t = QLabel(self.tr_("nav." + name))
        t.setObjectName("pageTitle")
        lay.addWidget(t)
        area.setWidget(body)
        self.stack.addWidget(area)
        self.pages[name] = area
        return lay

    def show_page(self, name):
        self.page = name
        self.stack.setCurrentWidget(self.pages[name])
        for n, b in self.nav.items():
            b.setChecked(n == name)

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

    def button(self, text, fn):
        b = QPushButton(text)
        b.clicked.connect(lambda _=False: fn())
        return b

    # ---- the window (built again when the language or the theme changes)
    def build(self):
        old = self.centralWidget()
        self.setWindowTitle(self.tr_("title"))
        root = QWidget()
        root.setObjectName("root")
        grid = QGridLayout(root)
        grid.setContentsMargins(0, 0, 0, 0)
        grid.setSpacing(0)
        side = QFrame()
        side.setObjectName("sidebar")
        side.setFixedWidth(236)
        sl = QVBoxLayout(side)
        sl.setContentsMargins(12, 18, 12, 14)
        sl.setSpacing(2)
        logo = QLabel()
        logo.setPixmap(L.window_icon().pixmap(QSize(36, 36)))
        name = QLabel("Tombi! 2" if self.s["language"] == "es" else "Tomba! 2")
        name.setObjectName("appName")
        sl.addWidget(hbox(logo, name, None, spacing=10, margins=(6, 0, 0, 0))[0])
        sl.addSpacing(16)
        self.nav, self.pages = {}, {}
        for n, glyph in PAGES:
            b = QPushButton("%s   %s" % (glyph, self.tr_("nav." + n)))
            b.setObjectName("nav")
            b.setCheckable(True)
            b.setCursor(Qt.PointingHandCursor)
            b.setFocusPolicy(Qt.NoFocus)
            b.clicked.connect(lambda _=False, n=n: self.show_page(n))
            sl.addWidget(b)
            self.nav[n] = b
        sl.addStretch(1)
        cap = QLabel(self.tr_("uilang"))
        cap.setObjectName("sideCaption")
        sl.addWidget(cap)
        cb = QComboBox()
        cb.addItems(list(LANGS.values()))
        cb.setCurrentIndex(list(LANGS).index(self.s["language"]))
        cb.activated.connect(lambda i: QTimer.singleShot(0, lambda: self.set_language(list(LANGS)[i])))
        sl.addWidget(cb)
        grid.addWidget(side, 0, 0, 2, 1)
        self.stack = QStackedWidget()
        grid.addWidget(self.stack, 0, 1)
        grid.setColumnStretch(1, 1)
        grid.setRowStretch(0, 1)
        self.build_play(self.add_page("play"))
        self.build_gfx(self.add_page("gfx"))
        self.build_controls(self.add_page("controls"))
        self.build_debug(self.add_page("debug"))
        self.build_log(self.add_page("log"))
        grid.addWidget(self.build_bar(), 1, 1)
        self.setCentralWidget(root)
        if old is not None:
            old.deleteLater()
        self.show_page(self.page)
        self.say(*self.status)
        self.refresh()
        self.play_btn.setFocus()

    def set_language(self, code):
        if code != self.s["language"]:
            self.setv("language", code)
            self.build()
            if self.running():
                self.say(self.tr_("s.running"), "ok")
            else:
                self.check_disc()

    def build_play(self, f):
        c = self.card(f, self.tr_("c.disc"))
        c.addWidget(wrap_label(self.tr_("l.disc"), "muted"))
        self.disc_edit = QLineEdit(self.s["disc"])
        self.disc_edit.setReadOnly(True)
        w, lay = hbox(self.disc_edit, self.button(self.tr_("b.browse"), self.pick_disc))
        lay.setStretch(0, 1)
        c.addWidget(w)
        self.dot = QLabel()
        self.dot.setFixedSize(10, 10)
        self.status_lbl = wrap_label("", sel=True)
        w, lay = hbox(self.dot, self.status_lbl, spacing=10, margins=(0, 6, 0, 0))
        lay.setStretch(1, 1)
        c.addWidget(w)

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
            c.addWidget(hbox(t, info, None, self.button(self.tr_("b.import"), lambda n=n: self.import_card(n)), exp)[0])
            self.card_ui.append((info, exp))
        self.refresh_cards()
        f.addStretch(1)

    def build_gfx(self, f):
        c = self.card(f, self.tr_("c.window"))
        c.addWidget(QLabel(self.tr_("l.scale")))
        c.addWidget(self.segmented("scale", [("%dx" % n, n) for n in range(1, 7)]))
        c.addWidget(self.check("fullscreen", self.tr_("l.fullscreen")))
        c = self.card(f, self.tr_("c.picture"))
        c.addWidget(QLabel(self.tr_("l.filter")))
        c.addWidget(self.segmented("linear", [(self.tr_("f.sharp"), False), (self.tr_("f.smooth"), True)]))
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
        f.addStretch(1)

    def build_controls(self, f):
        c = self.card(f, self.tr_("c.keyboard"))
        c.addWidget(wrap_label(self.tr_("l.keys"), "muted"))
        g = QGridLayout()
        g.setHorizontalSpacing(10)
        g.setVerticalSpacing(6)
        g.setColumnStretch(1, 1)
        g.setColumnStretch(4, 1)
        g.setColumnMinimumWidth(2, 24)
        self.key_btns = {}
        for i, b in enumerate(BUTTONS):
            t = "btn." + b
            g.addWidget(QLabel(self.tr_(t) if t in TEXT["en"] else b.upper()), i % 7, i // 7 * 3)
            kb = self.key_btns[b] = KeyButton(self, b)
            kb.set_capture(False)
            g.addWidget(kb, i % 7, i // 7 * 3 + 1)
        c.addLayout(g)
        self.key_warn = wrap_label("", "warn")
        c.addWidget(self.key_warn)
        c.addWidget(hbox(None, self.button(self.tr_("b.restore"), self.restore_keys))[0])
        self.key_note = ""
        self.refresh_keys()
        c = self.card(f, self.tr_("c.fixed"))
        c.addWidget(wrap_label(self.tr_("l.fixed"), "muted"))
        c = self.card(f, self.tr_("c.pad"))
        c.addWidget(wrap_label(self.tr_("l.pad"), "muted"))
        f.addStretch(1)

    def build_debug(self, f):
        c = self.card(f, self.tr_("c.debug"))
        c.addWidget(self.check("debug_menu", self.tr_("l.debug")))
        c.addWidget(wrap_label(self.tr_("l.debughint"), "muted"))
        self.noclip_cb = self.check("noclip", self.tr_("l.noclip"))
        c.addWidget(self.noclip_cb)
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
        f.setStretch(f.count() - 1, 1)
        self.show_log()

    def build_bar(self):
        bar = QFrame()
        bar.setObjectName("bar")
        v = QVBoxLayout(bar)
        v.setContentsMargins(28, 12, 28, 14)
        v.setSpacing(10)
        lb = QLabel(self.tr_("l.starting"))
        lb.setObjectName("accentText")
        pb = QProgressBar()
        pb.setTextVisible(False)
        pb.setFixedWidth(240)
        pb.setRange(0, 0)
        self.start_box = hbox(lb, pb, None, spacing=10)[0]
        v.addWidget(self.start_box)
        self.summary = QLabel()
        self.summary.setObjectName("summary")
        self.summary.setSizePolicy(QSizePolicy.Ignored, QSizePolicy.Preferred)
        self.stop_btn = self.button(self.tr_("b.stop"), self.stop)
        self.play_btn = self.button(self.tr_("b.play"), self.play)
        self.play_btn.setObjectName("primary")
        self.play_btn.setMinimumWidth(150)
        w, lay = hbox(self.summary, self.button(self.tr_("b.copylog"), self.copy_log), self.stop_btn, self.play_btn)
        lay.setStretch(0, 1)
        v.addWidget(w)
        return bar

    # ---- state shown
    def say(self, text, level="info"):
        self.status = (text, level)
        self.status_lbl.setText(text)
        self.dot.setStyleSheet("background: %s; border-radius: 5px;" % L.DOT[level])

    def refresh(self):
        s, run = self.s, self.running()
        parts = [self.tr_("sum.full") if s["fullscreen"] else self.tr_("sum.window", s["scale"])]
        if s["renderer"]:
            parts.append({"opengl": "OpenGL", "software": "Software"}.get(s["renderer"], "Direct3D"))
        if s["debug_menu"]:
            parts.append(self.tr_("sum.debug"))
        self.summary.setText("  ·  ".join(parts))
        self.noclip_cb.setEnabled(s["debug_menu"])
        self.play_btn.setEnabled(not run and self.disc_state in ("ok", "iso"))
        self.stop_btn.setVisible(run)
        self.start_box.setVisible(run and self.starting)
        try:
            self.cmd_text.setPlainText(subprocess.list2cmdline(build_command(s, self.saves_dir())))
        except ValueError:
            self.cmd_text.setPlainText(self.tr_("s.badopts"))

    def refresh_cards(self):
        for (info, exp), name in zip(self.card_ui, CARDS):
            try:
                t = time.strftime("%Y-%m-%d %H:%M", time.localtime(os.path.getmtime(os.path.join(self.saves_dir(), name))))
                info.setText(self.tr_("card.has", t))
                exp.setEnabled(True)
            except OSError:
                info.setText(self.tr_("card.none"))
                exp.setEnabled(False)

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

    # ---- disc
    def dragEnterEvent(self, e):
        if any(u.isLocalFile() for u in e.mimeData().urls()) and not self.running():
            e.acceptProposedAction()

    def dropEvent(self, e):
        self.set_disc(next(u.toLocalFile() for u in e.mimeData().urls() if u.isLocalFile()))

    def pick_disc(self):
        p, _ = QFileDialog.getOpenFileName(self, self.tr_("c.disc"), os.path.dirname(self.s["disc"]),
                                           "%s (*.cue *.bin *.img *.iso);;%s (*)" % (self.tr_("f.images"), self.tr_("f.all")))
        if p:
            self.set_disc(p)

    def set_disc(self, p):
        p = os.path.normpath(p)
        self.disc_edit.setText(p)
        self.setv("disc", p)
        self.show_page("play")
        self.check_disc()

    def check_disc(self):
        """Reads the image in a thread; only the answer to the last question counts."""
        self.check_id += 1
        me, p = self.check_id, self.s["disc"]
        self.disc_state = None
        if not p or not os.path.isfile(p):
            self.say(self.tr_("s.missing", p) if p else self.tr_("s.nodisc"), "bad" if p else "info")
            self.refresh()
            return
        self.say(self.tr_("s.checking"), "busy")
        self.refresh()

        def done(state, detail):
            if me != self.check_id:
                return
            self.disc_state = state
            if not self.running():
                self.say(self.tr_("s." + state, detail), "ok" if state in ("ok", "iso") else "bad")
            self.refresh()

        def work():
            r = read_disc(p)
            try:
                self.bridge.call.emit(lambda: done(*r))
            except RuntimeError:               # the window closed meanwhile
                pass
        threading.Thread(target=work, daemon=True).start()

    # ---- memory cards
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

    def install_card(self, n, p):
        """p becomes card n; the card it replaces is kept beside it, never overwritten."""
        dst = os.path.join(self.saves_dir(), CARDS[n])
        try:
            data = read_card(p)
            os.makedirs(self.saves_dir(), exist_ok=True)
            if os.path.exists(dst):
                k = 1
                while os.path.exists("%s.bak%d" % (dst, k)):
                    k += 1
                bak = "%s.bak%d" % (dst, k)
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
        if self.running() or self.disc_state not in ("ok", "iso"):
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
                log.write("[launcher] %s\n" % subprocess.list2cmdline(cmd))
                log.flush()
                # the working directory: F12's screenshots land there
                self.proc = subprocess.Popen(cmd, cwd=self.base, stdin=subprocess.DEVNULL, stdout=log, stderr=subprocess.STDOUT,
                                             creationflags=subprocess.CREATE_NO_WINDOW if os.name == "nt" else 0)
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
        save_settings(self.base, self.s)
        e.accept()


def make_app():
    QApplication.setHighDpiScaleFactorRoundingPolicy(Qt.HighDpiScaleFactorRoundingPolicy.PassThrough)
    app = QApplication.instance() or QApplication(sys.argv[:1])
    app.setStyle(QStyleFactory.create("Fusion"))
    f = QFont(app.font())
    if os.name == "nt":
        fams = set(QFontDatabase.families())
        f.setFamily(next((x for x in ("Segoe UI Variable Text", "Segoe UI") if x in fams), f.family()))
    f.setPointSizeF(10)
    app.setFont(f)
    app.setApplicationName("Tomba! 2 launcher")
    return app


def main():
    app = make_app()
    if sys.argv[1:2] == ["--write-ico"]:
        L.write_ico(sys.argv[2])
        return 0
    w = App()
    w.show()
    return app.exec()


if __name__ == "__main__":
    sys.exit(main())
