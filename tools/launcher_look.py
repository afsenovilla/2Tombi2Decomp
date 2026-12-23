"""Look and small widgets of the PC launcher (tools/port_launcher.py): light / dark palettes, the style sheet and its
drawn check marks, the Qt key -> SDL key name table and layout helpers.  Taken from Tombi-Decomp's
tools/port_launcher.py (MIT, same author), so both launchers look alike; the icon is drawn in code (no image files)."""
import os

from PySide6.QtCore import Qt, QObject, QEvent, QRectF, QPointF, Signal
from PySide6.QtGui import QColor, QGuiApplication, QIcon, QImage, QPainter, QPainterPath, QPalette, QPen, QPixmap, QFont
from PySide6.QtWidgets import QAbstractSpinBox, QApplication, QComboBox, QHBoxLayout, QLabel, QScrollArea, QWidget


# Qt key -> SDL key name (what --keys takes).  Caps Lock is no game key (the
# user, 2026-12-13: it toggles): left out, so it cannot be bound.  The keypad keys come with
# Qt.KeypadModifier; left / right modifiers are told apart by the native key code (X11 keysym, Windows scan code).
def _qk(name):
    return Qt.Key[name].value


QT_TO_SDL = {_qk(k): v for k, v in (
    ("Key_Return", "Return"), ("Key_Enter", "Keypad Enter"), ("Key_Backspace", "Backspace"), ("Key_Space", "Space"),
    ("Key_Tab", "Tab"), ("Key_Up", "Up"), ("Key_Down", "Down"), ("Key_Left", "Left"), ("Key_Right", "Right"),
    ("Key_PageUp", "PageUp"), ("Key_PageDown", "PageDown"), ("Key_Home", "Home"), ("Key_End", "End"),
    ("Key_Insert", "Insert"), ("Key_Delete", "Delete"), ("Key_Minus", "-"),
    ("Key_Equal", "="), ("Key_BracketLeft", "["), ("Key_BracketRight", "]"), ("Key_Backslash", "\\"),
    ("Key_Semicolon", ";"), ("Key_Apostrophe", "'"), ("Key_QuoteLeft", "`"), ("Key_Period", "."), ("Key_Slash", "/"))}
QT_KEYPAD = {_qk(k): v for k, v in (
    ("Key_Enter", "Keypad Enter"), ("Key_Return", "Keypad Enter"), ("Key_Plus", "Keypad +"), ("Key_Minus", "Keypad -"),
    ("Key_Asterisk", "Keypad *"), ("Key_Slash", "Keypad /"), ("Key_Period", "Keypad ."), ("Key_Comma", "Keypad ."),
    ("Key_Delete", "Keypad ."), ("Key_Insert", "Keypad 0"), ("Key_End", "Keypad 1"), ("Key_Down", "Keypad 2"),
    ("Key_PageDown", "Keypad 3"), ("Key_Left", "Keypad 4"), ("Key_Clear", "Keypad 5"), ("Key_Right", "Keypad 6"),
    ("Key_Home", "Keypad 7"), ("Key_Up", "Keypad 8"), ("Key_PageUp", "Keypad 9"))}
QT_KEYPAD.update({_qk("Key_%d" % n): "Keypad %d" % n for n in range(10)})
QT_MODS = {_qk("Key_Shift"): "%s Shift", _qk("Key_Control"): "%s Ctrl", _qk("Key_Alt"): "%s Alt", _qk("Key_AltGr"): "%s Alt",
           _qk("Key_Meta"): "%s GUI", _qk("Key_Super_L"): "Left GUI", _qk("Key_Super_R"): "Right GUI"}
RIGHT_NATIVE = {0xffe2, 0xffe4, 0xffea, 0xffec, 0xffe8, 0xfe03,       # X11 keysyms Shift_R, Control_R, Alt_R, Super_R, Meta_R, AltGr
                0xA1, 0xA3, 0xA5, 0x5C}                                # Windows VK_RSHIFT, VK_RCONTROL, VK_RMENU, VK_RWIN
RIGHT_SCAN = {0x36, 0x11D, 0x138, 0x15C}                               # Windows scan codes (extended bit 0x100)


def sdl_key_from_qt(e):
    """The SDL name of a QKeyEvent's key, or None for one --keys cannot name ("," separates the --keys entries)."""
    k = e.key()
    if e.modifiers() & Qt.KeyboardModifier.KeypadModifier and k in QT_KEYPAD:
        return QT_KEYPAD[k]
    if k in QT_MODS:
        fmt = QT_MODS[k]
        if "%s" not in fmt:
            return fmt
        right = e.nativeVirtualKey() in RIGHT_NATIVE or (os.name == "nt" and e.nativeScanCode() in RIGHT_SCAN) \
            or k == _qk("Key_AltGr")
        return fmt % ("Right" if right else "Left")
    if k in QT_TO_SDL:
        return QT_TO_SDL[k]
    if _qk("Key_A") <= k <= _qk("Key_Z") or _qk("Key_0") <= k <= _qk("Key_9"):
        return chr(k)
    if _qk("Key_F1") <= k <= _qk("Key_F24"):
        return "F%d" % (k - _qk("Key_F1") + 1)
    return None


# One light and one dark palette (the system's colour scheme picks; TOMBA2_THEME=light|dark forces one), drawn with
# the Fusion style and a style sheet on the launcher window only (the save editor keeps its own).
THEMES = {
    "light": dict(bg="#f3f4f7", side="#e9ebf0", card="#ffffff", line="#e1e4ea", text="#1b1d22", muted="#5d6470",
                  faint="#a0a6b0", accent="#2160c4", accent_hi="#2b6fd6", accent_press="#1a4fa3",
                  accent_soft="#e7effb", accent_t="#ffffff", input="#ffffff", input_line="#cbd0d9", hover="#f1f3f6",
                  press="#e3e6ec", warn="#b3261e", code="#f6f7f9", nav_hover="#dee1e7", track="#e3e6ec",
                  pad_line="#6c717a", chip="#ffffff", chip_line="#c9ccd3"),
    "dark": dict(bg="#15171b", side="#1c1f24", card="#22252b", line="#30343c", text="#e6e8ec", muted="#9ca3ae",
                 faint="#646a74", accent="#4a8cff", accent_hi="#629bff", accent_press="#3a74d6", accent_soft="#223553",
                 accent_t="#ffffff", input="#1a1c21", input_line="#3b4049", hover="#2a2e35", press="#343841",
                 warn="#ff8a80", code="#1a1c21", nav_hover="#272a31", track="#343841", pad_line="#a3a9b3",
                 chip="#2a2e35", chip_line="#4a505a"),
}
DOT = {"ok": "#1e9e4a", "bad": "#d13438", "busy": "#e08a00", "info": "#8a8f98"}


def theme_name():
    forced = os.environ.get("TOMBA2_THEME", "").lower()
    if forced in THEMES:
        return forced
    try:
        return "dark" if QGuiApplication.styleHints().colorScheme() == Qt.ColorScheme.Dark else "light"
    except AttributeError:          # Qt < 6.5
        return "light"


_ART_DIR = None


def art_dir(t, name):
    """Check marks, radio dots and the combobox arrow as PNGs (drawn 3x: sharp at any DPI) in a temporary folder
    for the style sheet; one set per theme."""
    global _ART_DIR
    if _ART_DIR is None:
        import tempfile, atexit, shutil
        _ART_DIR = tempfile.mkdtemp(prefix="tomba2-launcher-")
        atexit.register(shutil.rmtree, _ART_DIR, True)
    d = os.path.join(_ART_DIR, name)
    if os.path.isdir(d):
        return d.replace("\\", "/")
    os.makedirs(d)
    S = 54

    def img(fn, draw):
        im = QImage(S, S, QImage.Format_ARGB32_Premultiplied)
        im.fill(Qt.transparent)
        p = QPainter(im)
        p.setRenderHint(QPainter.Antialiasing)
        draw(p)
        p.end()
        im.save(os.path.join(d, fn))

    def box(fill, edge, tick):
        def draw(p):
            p.setPen(QPen(QColor(edge), 3.2))
            p.setBrush(QColor(fill))
            p.drawRoundedRect(QRectF(2.5, 2.5, S - 5, S - 5), 10, 10)
            if tick:
                pen = QPen(QColor(tick), 6.5)
                pen.setCapStyle(Qt.RoundCap)
                pen.setJoinStyle(Qt.RoundJoin)
                p.setPen(pen)
                path = QPainterPath(QPointF(14, 28))
                path.lineTo(23, 37)
                path.lineTo(40, 18)
                p.setBrush(Qt.NoBrush)
                p.drawPath(path)
        return draw

    def radio(fill, edge, dot):
        def draw(p):
            p.setPen(QPen(QColor(edge), 3.2))
            p.setBrush(QColor(fill))
            p.drawEllipse(QRectF(2.5, 2.5, S - 5, S - 5))
            if dot:
                p.setPen(Qt.NoPen)
                p.setBrush(QColor(dot))
                p.drawEllipse(QRectF(16, 16, S - 32, S - 32))
        return draw

    def arrow(col):
        def draw(p):
            pen = QPen(QColor(col), 5)
            pen.setCapStyle(Qt.RoundCap)
            pen.setJoinStyle(Qt.RoundJoin)
            p.setPen(pen)
            path = QPainterPath(QPointF(15, 21))
            path.lineTo(27, 33)
            path.lineTo(39, 21)
            p.drawPath(path)
        return draw
    img("check_off.png", box(t["input"], t["input_line"], None))
    img("check_off_hover.png", box(t["input"], t["accent"], None))
    img("check_on.png", box(t["accent"], t["accent"], "#ffffff"))
    img("check_off_dis.png", box(t["side"], t["line"], None))
    img("check_on_dis.png", box(t["track"], t["track"], t["faint"]))
    img("radio_off.png", radio(t["input"], t["input_line"], None))
    img("radio_off_hover.png", radio(t["input"], t["accent"], None))
    img("radio_on.png", radio(t["input"], t["accent"], t["accent"]))
    img("radio_off_dis.png", radio(t["side"], t["line"], None))
    img("radio_on_dis.png", radio(t["side"], t["line"], t["faint"]))
    img("arrow.png", arrow(t["muted"]))
    img("arrow_up.png", lambda p: (p.translate(0, S), p.scale(1, -1), arrow(t["muted"])(p)))
    img("arrow_dis.png", arrow(t["faint"]))
    return d.replace("\\", "/")


def launcher_qss(t, name):
    a = art_dir(t, name)
    v = dict(t, art=a, dot_busy=DOT["busy"])
    return """
#root, #page, QScrollArea, #scrollBody { background: %(bg)s; }
QWidget { color: %(text)s; }
QToolTip { background: %(card)s; color: %(text)s; border: 1px solid %(line)s; padding: 4px 8px; }
#sidebar { background: %(side)s; border-right: 1px solid %(line)s; }
#appName { font-size: 16pt; font-weight: 700; color: %(text)s; }
#appSub { color: %(muted)s; font-size: 9pt; }
#sideCaption { color: %(muted)s; font-size: 9pt; }
#build { color: %(faint)s; font-size: 8.5pt; }
QPushButton#nav { text-align: left; padding: 8px 12px; border: 1px solid transparent; border-radius: 8px;
    background: transparent; font-size: 10.5pt; }
QPushButton#nav:hover { background: %(nav_hover)s; }
QPushButton#nav:checked { background: %(card)s; border-color: %(line)s; color: %(accent)s; font-weight: 600; }
#pageTitle { font-size: 19pt; font-weight: 700; }
QScrollArea { border: none; }
QFrame#card { background: %(card)s; border: 1px solid %(line)s; border-radius: 12px; }
QFrame#card QLabel, QFrame#card QCheckBox, QFrame#card QRadioButton { background: transparent; }
#cardTitle { font-size: 11pt; font-weight: 600; }
#cellTitle { font-weight: 600; }
#muted { color: %(muted)s; }
#warn { color: %(warn)s; }
#okText { color: #1e9e4a; }
#badText { color: #d13438; }
#busyText { color: %(dot_busy)s; }
#accentText { color: %(accent)s; }
#nameSel { color: %(accent)s; font-weight: 600; }
#nameWarn { color: %(warn)s; }
QFrame#sep { background: %(line)s; border: none; min-height: 1px; max-height: 1px; }
#bar { background: %(bg)s; border-top: 1px solid %(line)s; }
#summary { color: %(muted)s; }
QPushButton { background: %(input)s; border: 1px solid %(input_line)s; border-radius: 7px; padding: 6px 14px; min-height: 18px; }
QPushButton:hover { background: %(hover)s; }
QPushButton:pressed { background: %(press)s; }
QPushButton:disabled { color: %(faint)s; background: %(side)s; border-color: %(line)s; }
QPushButton:focus { border-color: %(accent)s; }
QPushButton#primary { background: %(accent)s; color: %(accent_t)s; border: 1px solid %(accent)s; font-size: 11pt;
    font-weight: 600; padding: 9px 34px; border-radius: 8px; }
QPushButton#primary:hover { background: %(accent_hi)s; border-color: %(accent_hi)s; }
QPushButton#primary:pressed { background: %(accent_press)s; }
QPushButton#primary:disabled { background: %(accent_soft)s; border-color: %(accent_soft)s; color: %(faint)s; }
QPushButton#seg { border-radius: 0px; margin-left: -1px; padding: 6px 14px; }
QPushButton#segL { border-top-right-radius: 0px; border-bottom-right-radius: 0px; padding: 6px 14px; }
QPushButton#segR { border-top-left-radius: 0px; border-bottom-left-radius: 0px; margin-left: -1px; padding: 6px 14px; }
QPushButton#seg:checked, QPushButton#segL:checked, QPushButton#segR:checked {
    background: %(accent)s; border-color: %(accent)s; color: %(accent_t)s; font-weight: 600; }
QPushButton#keycap { font-weight: 600; text-align: center; }
QPushButton#keycap:checked { background: %(accent)s; border-color: %(accent)s; color: %(accent_t)s; }
QLineEdit, QComboBox, QSpinBox { background: %(input)s; border: 1px solid %(input_line)s; border-radius: 7px;
    padding: 5px 8px; min-height: 18px; selection-background-color: %(accent)s; selection-color: #ffffff; }
QLineEdit:focus, QComboBox:focus, QSpinBox:focus { border-color: %(accent)s; }
QComboBox:hover, QLineEdit:hover, QSpinBox:hover { border-color: %(faint)s; }
QComboBox:disabled, QLineEdit:disabled { color: %(faint)s; background: %(side)s; }
QComboBox::drop-down { border: none; width: 26px; subcontrol-origin: padding; subcontrol-position: center right; }
QComboBox::down-arrow { image: url(%(art)s/arrow.png); width: 14px; height: 14px; }
QComboBox::down-arrow:disabled { image: url(%(art)s/arrow_dis.png); }
QComboBox QAbstractItemView { background: %(card)s; border: 1px solid %(line)s; border-radius: 6px; padding: 4px;
    outline: none; selection-background-color: %(accent_soft)s; selection-color: %(text)s; }
QSpinBox::up-button, QSpinBox::down-button { width: 18px; border: none; background: transparent; }
QSpinBox::up-arrow { image: url(%(art)s/arrow_up.png); width: 10px; height: 10px; }
QSpinBox::down-arrow { image: url(%(art)s/arrow.png); width: 10px; height: 10px; }
QCheckBox, QRadioButton { spacing: 9px; padding: 2px 0px; }
QCheckBox::indicator, QRadioButton::indicator { width: 18px; height: 18px; }
QCheckBox::indicator:unchecked { image: url(%(art)s/check_off.png); }
QCheckBox::indicator:unchecked:hover { image: url(%(art)s/check_off_hover.png); }
QCheckBox::indicator:checked { image: url(%(art)s/check_on.png); }
QCheckBox::indicator:unchecked:disabled { image: url(%(art)s/check_off_dis.png); }
QCheckBox::indicator:checked:disabled { image: url(%(art)s/check_on_dis.png); }
QRadioButton::indicator:unchecked { image: url(%(art)s/radio_off.png); }
QRadioButton::indicator:unchecked:hover { image: url(%(art)s/radio_off_hover.png); }
QRadioButton::indicator:checked { image: url(%(art)s/radio_on.png); }
QRadioButton::indicator:unchecked:disabled { image: url(%(art)s/radio_off_dis.png); }
QRadioButton::indicator:checked:disabled { image: url(%(art)s/radio_on_dis.png); }
QCheckBox:disabled, QRadioButton:disabled { color: %(faint)s; }
QProgressBar { background: %(track)s; border: none; border-radius: 3px; min-height: 6px; max-height: 6px; }
QProgressBar::chunk { background: %(accent)s; border-radius: 3px; }
QPlainTextEdit#code { background: %(code)s; border: 1px solid %(line)s; border-radius: 8px; padding: 4px;
    selection-background-color: %(accent)s; selection-color: #ffffff; }
QScrollBar:vertical { background: transparent; width: 12px; margin: 2px; }
QScrollBar::handle:vertical { background: %(input_line)s; border-radius: 4px; min-height: 32px; }
QScrollBar::handle:vertical:hover { background: %(faint)s; }
QScrollBar:horizontal { background: transparent; height: 12px; margin: 2px; }
QScrollBar::handle:horizontal { background: %(input_line)s; border-radius: 4px; min-width: 32px; }
QScrollBar::add-line, QScrollBar::sub-line { width: 0px; height: 0px; }
QScrollBar::add-page, QScrollBar::sub-page { background: none; }
QDialog, QMessageBox { background: %(bg)s; }
""" % v


def launcher_palette(t):
    p = QPalette()
    for role, key in ((QPalette.Window, "bg"), (QPalette.WindowText, "text"), (QPalette.Base, "input"),
                      (QPalette.AlternateBase, "card"), (QPalette.Text, "text"), (QPalette.Button, "input"),
                      (QPalette.ButtonText, "text"), (QPalette.Highlight, "accent"), (QPalette.ToolTipBase, "card"),
                      (QPalette.ToolTipText, "text"), (QPalette.PlaceholderText, "faint"), (QPalette.Mid, "line"),
                      (QPalette.Link, "accent")):
        p.setColor(role, QColor(t[key]))
    p.setColor(QPalette.HighlightedText, QColor("#ffffff"))
    for role, key in ((QPalette.Text, "faint"), (QPalette.WindowText, "faint"), (QPalette.ButtonText, "faint")):
        p.setColor(QPalette.Disabled, role, QColor(t[key]))
    return p


class Bridge(QObject):
    """Runs callables on the GUI thread (the disc check / extraction / texture dump / town generation threads)."""
    call = Signal(object)

    def __init__(self):
        super().__init__()
        self.call.connect(lambda fn: fn())


class WheelGuard(QObject):
    """Comboboxes and spin boxes inside the scrolled pages change only when focused: a wheel over them scrolls the page."""

    def eventFilter(self, obj, e):
        if e.type() == QEvent.Wheel and isinstance(obj, (QComboBox, QAbstractSpinBox)) and not obj.hasFocus() \
                and obj.window() is self.parent():         # (the save editor's widgets keep their own behaviour)
            w = obj.parentWidget()
            while w is not None and not isinstance(w, QScrollArea):
                w = w.parentWidget()
            if w is not None:
                QApplication.sendEvent(w.verticalScrollBar(), e)
            return True
        return False


def wrap_label(text, name=None, sel=False):
    lb = QLabel(text)
    lb.setWordWrap(True)
    if name:
        lb.setObjectName(name)
    if sel:
        lb.setTextInteractionFlags(Qt.TextSelectableByMouse)
    return lb


def hbox(*widgets, spacing=8, margins=(0, 0, 0, 0), stretch_last=False):
    w = QWidget()
    lay = QHBoxLayout(w)
    lay.setContentsMargins(*margins)
    lay.setSpacing(spacing)
    for x in widgets:
        if x is None:
            lay.addStretch(1)
        elif isinstance(x, int):
            lay.addSpacing(x)
        else:
            lay.addWidget(x)
    return w, lay


def icon_pixmap(size):
    """The launcher's icon: a pig's head with a "2" badge, drawn here (no picture of the game)."""
    pm = QPixmap(size, size)
    pm.fill(Qt.transparent)
    p = QPainter(pm)
    p.setRenderHint(QPainter.Antialiasing)
    p.scale(size / 64.0, size / 64.0)
    edge = QPen(QColor("#4a2030"), 2.6)
    edge.setJoinStyle(Qt.RoundJoin)
    p.setPen(edge)
    for s in (1, -1):                                   # ears
        ear = QPainterPath(QPointF(32 - s * 8, 18))
        ear.lineTo(32 - s * 27, 7)
        ear.lineTo(32 - s * 24, 29)
        ear.closeSubpath()
        p.fillPath(ear, QColor("#e98aa0"))
        p.drawPath(ear)
    p.setBrush(QColor("#f7b3c2"))
    p.drawEllipse(QRectF(7, 12, 50, 45))
    p.setBrush(QColor("#e98aa0"))
    p.drawEllipse(QRectF(19, 33, 26, 18))
    p.setPen(Qt.NoPen)
    p.setBrush(QColor("#4a2030"))
    for x in (26, 38):
        p.drawEllipse(QRectF(x - 2.4, 38, 4.8, 8))      # nostrils
    for x in (21, 43):
        p.drawEllipse(QRectF(x - 2.8, 23, 5.6, 7))      # eyes
    p.setPen(QPen(QColor("#ffffff"), 2))
    p.setBrush(QColor("#2160c4"))
    p.drawEllipse(QRectF(38, 38, 24, 24))
    f = QFont(QGuiApplication.font())
    f.setPixelSize(18)
    f.setWeight(QFont.Black)
    p.setFont(f)
    p.drawText(QRectF(38, 38, 24, 24), Qt.AlignCenter, "2")
    p.end()
    return pm


def window_icon():
    ic = QIcon()
    for n in (16, 24, 32, 48, 64, 128, 256):
        ic.addPixmap(icon_pixmap(n))
    return ic


def write_ico(path):
    """The icon as a Windows .ico (PNG entries), for PyInstaller's --icon."""
    import struct
    from PySide6.QtCore import QBuffer, QIODevice
    blobs = []
    for n in (16, 24, 32, 48, 64, 128, 256):
        buf = QBuffer()
        buf.open(QIODevice.WriteOnly)
        icon_pixmap(n).save(buf, "PNG")
        blobs.append((n, bytes(buf.data())))
    off = 6 + 16 * len(blobs)
    head = struct.pack("<HHH", 0, 1, len(blobs))
    for n, b in blobs:
        head += struct.pack("<BBBBHHII", n % 256, n % 256, 0, 0, 1, 32, len(b), off)
        off += len(b)
    with open(path, "wb") as f:
        f.write(head + b"".join(b for _, b in blobs))
