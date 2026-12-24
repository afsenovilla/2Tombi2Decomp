"""Look and widgets of the PC launcher (tools/port_launcher.py): Tomba! 2's pause menu (parchment, lettered tabs, the dark
panel, the wooden help box) painted in code, the style sheet, the icon and the Qt key -> SDL key name table.  The drawn
check marks, the key table and the layout helpers come from Tombi-Decomp's tools/port_launcher.py (MIT, same author).
No picture of the game is here: the few sprites shown are read from the player's disc (launcher_art.py)."""
import os, random, struct, sys

from PySide6.QtCore import Qt, QObject, QEvent, QFileInfo, QRectF, QPointF, Signal
from PySide6.QtGui import QColor, QFont, QFontDatabase, QFontMetricsF, QGuiApplication, QIcon, QImage, QLinearGradient, \
    QPainter, QPainterPath, QPalette, QPen, QPixmap, QPolygonF
from PySide6.QtWidgets import QAbstractButton, QAbstractSpinBox, QApplication, QComboBox, QFileIconProvider, QHBoxLayout, \
    QLabel, QPushButton, QScrollArea, QSizePolicy, QWidget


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


# One look only, Tomba! 2's pause menu: torn parchment, a dark panel with a coloured edge, lettered tabs.
THEME = dict(bg="#1b1a18", side="#24221e", card="#2a2721", line="#4a4234", text="#f3ead2", muted="#b8ac8c",
             faint="#7d745f", accent="#d9a441", accent_soft="#4a3b1e", input="#100f0d", input_line="#6a5c40",
             hover="#35301f", press="#14120e", code="#100f0d")
TABS = {"play": "#ffd52e", "gfx": "#7fe34b", "controls": "#55c8ff", "debug": "#ff6fb5", "log": "#ff9a3c"}
DOT = {"ok": "#5fd23c", "bad": "#ff5a4a", "busy": "#ffb02e", "info": "#a89c7c"}
PARCHMENT, PARCHMENT_DARK, WOOD, WOOD_DARK, EDGE = "#f6e3a0", "#d8b968", "#a98544", "#7a5a28", "#3f2c10"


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
    img("check_on.png", box(t["accent"], t["accent"], "#1b1a18"))
    img("check_off_dis.png", box(t["side"], t["line"], None))
    img("check_on_dis.png", box(t["card"], t["line"], t["faint"]))
    img("arrow.png", arrow(t["muted"]))
    return d.replace("\\", "/")


def launcher_qss():
    t = THEME
    v = dict(t, art=art_dir(t, "menu"), p=PARCHMENT, pd=PARCHMENT_DARK, w=WOOD, wd=WOOD_DARK, e=EDGE)
    return """
QWidget { color: %(text)s; }
QScrollArea, #scrollBody { background: transparent; border: none; }
QToolTip { background: %(p)s; color: %(e)s; border: 1px solid %(e)s; padding: 4px 8px; }
#cardTitle { font-family: "Chewy"; font-size: 15pt; }
#cellTitle { font-weight: 600; }
#muted { color: %(muted)s; }
#warn { color: #ff8a7a; }
#strip { color: %(e)s; font-weight: 600; }
#help { color: #fff6dc; font-size: 10.5pt; }
#helpSmall { color: #2c1d08; font-weight: 600; }
QPushButton { background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 %(p)s, stop:1 %(pd)s); color: %(e)s;
    border: 2px solid %(wd)s; border-radius: 6px; padding: 5px 14px; min-height: 18px; font-weight: 600; }
QPushButton:hover { background: #fff3c4; }
QPushButton:pressed { background: %(pd)s; }
QPushButton:focus { border-color: %(e)s; }
QPushButton:disabled { background: %(card)s; color: %(faint)s; border-color: %(line)s; }
QPushButton#seg, QPushButton#segL, QPushButton#segR { background: %(input)s; color: %(text)s; border-color: %(input_line)s; }
QPushButton#seg:hover, QPushButton#segL:hover, QPushButton#segR:hover { background: %(hover)s; }
QPushButton#seg { border-radius: 0px; margin-left: -2px; }
QPushButton#segL { border-top-right-radius: 0px; border-bottom-right-radius: 0px; }
QPushButton#segR { border-top-left-radius: 0px; border-bottom-left-radius: 0px; margin-left: -2px; }
QPushButton#seg:checked, QPushButton#segL:checked, QPushButton#segR:checked {
    background: %(pd)s; color: %(e)s; border-color: %(wd)s; }
QPushButton#keycap { background: %(input)s; color: %(text)s; border: 2px solid %(input_line)s; }
QPushButton#keycap:hover { background: %(hover)s; }
QPushButton#keycap:checked { background: %(p)s; color: %(e)s; border-color: #ff3fb0; }
QLineEdit, QComboBox { background: %(input)s; border: 2px solid %(input_line)s; border-radius: 6px;
    padding: 4px 8px; min-height: 18px; selection-background-color: %(accent)s; selection-color: #1b1a18; }
QLineEdit:focus, QComboBox:focus { border-color: %(accent)s; }
QComboBox::drop-down { border: none; width: 26px; subcontrol-origin: padding; subcontrol-position: center right; }
QComboBox::down-arrow { image: url(%(art)s/arrow.png); width: 14px; height: 14px; }
QComboBox QAbstractItemView { background: %(card)s; border: 2px solid %(input_line)s; padding: 4px; outline: none;
    selection-background-color: %(accent_soft)s; selection-color: %(text)s; }
QComboBox#lang { background: %(p)s; color: %(e)s; border-color: %(wd)s; font-weight: 600; padding: 1px 8px; }
QCheckBox { spacing: 9px; padding: 2px 0px; }
QCheckBox::indicator { width: 18px; height: 18px; }
QCheckBox::indicator:unchecked { image: url(%(art)s/check_off.png); }
QCheckBox::indicator:unchecked:hover { image: url(%(art)s/check_off_hover.png); }
QCheckBox::indicator:checked { image: url(%(art)s/check_on.png); }
QCheckBox::indicator:unchecked:disabled { image: url(%(art)s/check_off_dis.png); }
QCheckBox::indicator:checked:disabled { image: url(%(art)s/check_on_dis.png); }
QCheckBox:disabled { color: %(faint)s; }
QProgressBar { background: %(wd)s; border: 1px solid %(e)s; border-radius: 4px; min-height: 8px; max-height: 8px; }
QProgressBar::chunk { background: #7fe34b; border-radius: 3px; }
QPlainTextEdit#code { background: %(code)s; border: 2px solid %(input_line)s; border-radius: 6px; padding: 4px;
    selection-background-color: %(accent)s; selection-color: #1b1a18; }
QScrollBar:vertical { background: transparent; width: 12px; margin: 2px; }
QScrollBar::handle:vertical { background: %(w)s; border-radius: 4px; min-height: 32px; }
QScrollBar:horizontal { background: transparent; height: 12px; margin: 2px; }
QScrollBar::handle:horizontal { background: %(w)s; border-radius: 4px; min-width: 32px; }
QScrollBar::add-line, QScrollBar::sub-line { width: 0px; height: 0px; }
QScrollBar::add-page, QScrollBar::sub-page { background: none; }
QMessageBox { background: %(card)s; }
""" % v


def launcher_palette():
    t = THEME
    p = QPalette()
    for role, key in ((QPalette.Window, "bg"), (QPalette.WindowText, "text"), (QPalette.Base, "input"),
                      (QPalette.AlternateBase, "card"), (QPalette.Text, "text"), (QPalette.Button, "input"),
                      (QPalette.ButtonText, "text"), (QPalette.Highlight, "accent"), (QPalette.ToolTipBase, "card"),
                      (QPalette.ToolTipText, "text"), (QPalette.PlaceholderText, "faint"), (QPalette.Mid, "line"),
                      (QPalette.Link, "accent")):
        p.setColor(role, QColor(t[key]))
    p.setColor(QPalette.HighlightedText, QColor("#1b1a18"))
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


def load_fonts():
    """The launcher's letters (port/fonts, in the exe beside its modules): Chewy for titles, Grandstander for the rest."""
    here = getattr(sys, "_MEIPASS", None)
    d = os.path.join(here, "fonts") if here else os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "port", "fonts")
    for n in ("Chewy-Regular", "Grandstander-Regular", "Grandstander-Bold"):
        if QFontDatabase.addApplicationFont(os.path.join(d, n + ".ttf")) < 0:
            print("no font " + n, file=sys.stderr)


def lettering(p, r, text, color, px, align=Qt.AlignCenter):
    """Text as the game's menu letters: fat, light at the top, with a dark outline; shrunk to the width of r."""
    f = QFont(QGuiApplication.font())
    f.setFamily("Chewy")
    px = round(px * 1.12)                               # a narrow face with small letters
    f.setPixelSize(px)
    while px > 9 and QFontMetricsF(f).horizontalAdvance(text) > r.width() - 8:
        px -= 1
        f.setPixelSize(px)
    m = QFontMetricsF(f)
    x = r.x() + 4 if align & Qt.AlignLeft else r.center().x() - m.horizontalAdvance(text) / 2
    path = QPainterPath()
    path.setFillRule(Qt.WindingFill)
    path.addText(QPointF(x, r.center().y() + (m.ascent() - m.descent()) / 2), f, text)
    c = QColor(color)
    pen = QPen(c.darker(420), max(3.0, px / 4.5))
    pen.setJoinStyle(Qt.RoundJoin)
    p.setPen(pen)
    p.setBrush(Qt.NoBrush)
    p.drawPath(path.translated(0, 1.5))
    b = path.boundingRect()
    g = QLinearGradient(0, b.top(), 0, b.bottom())
    g.setColorAt(0, c.lighter(165))
    g.setColorAt(0.5, c)
    g.setColorAt(1, c.darker(135))
    p.fillPath(path, g)


def torn(r, seed, depth=4.0, step=26, sides="lrtb"):
    """The outline of a sheet with small tears on the given sides (the same for the same size and seed)."""
    rnd = random.Random(seed)
    pts = []

    def side(x0, y0, x1, y1, nx, ny, on):
        n = max(1, int((abs(x1 - x0) + abs(y1 - y0)) / step))
        pts.append(QPointF(x0, y0))
        for i in range(1, n if on else 0):
            t = (i + rnd.uniform(-0.3, 0.3)) / n
            x, y = x0 + (x1 - x0) * t, y0 + (y1 - y0) * t
            d = rnd.uniform(0, depth * 0.4)
            pts.append(QPointF(x + nx * d, y + ny * d))
            if rnd.random() < 0.3:                      # a notch
                k = 4.0 / max(1.0, abs(x1 - x0) + abs(y1 - y0))
                pts.append(QPointF(x + (x1 - x0) * k + nx * depth, y + (y1 - y0) * k + ny * depth))
                pts.append(QPointF(x + (x1 - x0) * 2 * k + nx * d, y + (y1 - y0) * 2 * k + ny * d))
    side(r.left(), r.top(), r.right(), r.top(), 0, 1, "t" in sides)
    side(r.right(), r.top(), r.right(), r.bottom(), -1, 0, "r" in sides)
    side(r.right(), r.bottom(), r.left(), r.bottom(), 0, -1, "b" in sides)
    side(r.left(), r.bottom(), r.left(), r.top(), 1, 0, "l" in sides)
    path = QPainterPath()
    path.addPolygon(QPolygonF(pts))
    path.closeSubpath()
    return path


def sheet(p, r, seed, light, dark, sides="lrtb", depth=4.0):
    """A torn sheet: light in the middle, burnt towards the edge."""
    path = torn(r, seed, depth, sides=sides)
    p.fillPath(path, QColor(light))
    p.save()
    p.setClipPath(path)
    p.setBrush(Qt.NoBrush)
    c = QColor(dark)
    for w, a in ((44, 40), (30, 55), (18, 80), (9, 120)):
        c.setAlpha(a)
        p.setPen(QPen(c, w))
        p.drawPath(path)
    p.restore()
    p.setBrush(Qt.NoBrush)
    p.setPen(QPen(QColor(EDGE), 2.2))
    p.drawPath(path)


class Tab(QAbstractButton):
    """A tab of the menu; the chosen one stands higher, with the pink corners of the game's cursor."""

    def __init__(self, name, text):
        super().__init__()
        self.name = name
        self.setText(text)
        self.setCheckable(True)
        self.setCursor(Qt.PointingHandCursor)
        self.setAttribute(Qt.WA_Hover)
        self.setMinimumWidth(90)
        self.setFixedHeight(62)
        self.setSizePolicy(QSizePolicy.Expanding, QSizePolicy.Fixed)

    def paintEvent(self, _e):
        p = QPainter(self)
        p.setRenderHint(QPainter.Antialiasing)
        on = self.isChecked()
        r = QRectF(self.rect()).adjusted(5, 7 if on else 19, -5, 12)
        sheet(p, r, self.name, PARCHMENT_DARK if on else WOOD_DARK if not self.underMouse() else WOOD, WOOD_DARK if on else EDGE)
        tr = QRectF(r.x(), r.y(), r.width(), self.height() - r.y())
        c = QColor(TABS[self.name])
        lettering(p, tr, self.text(), c if on or self.underMouse() else c.darker(125), 25 if on else 21)
        if on or self.hasFocus():
            p.setPen(QPen(QColor("#ff3fb0" if on else "#ffffff"), 4, Qt.SolidLine, Qt.FlatCap, Qt.MiterJoin))
            b, n = r.adjusted(-1, -2, 1, 0), 13
            for x, d in ((b.left(), 1), (b.right(), -1)):
                p.drawPolyline([QPointF(x, b.top() + n), QPointF(x, b.top()), QPointF(x + d * n, b.top())])
        p.end()


class PlayButton(QPushButton):
    """The big lettered button."""

    def paintEvent(self, _e):
        p = QPainter(self)
        p.setRenderHint(QPainter.Antialiasing)
        on, down = self.isEnabled(), self.isDown()
        r = QRectF(self.rect()).adjusted(2, 2 + 2 * down, -2, -2)
        sheet(p, r, "play", PARCHMENT if on and self.underMouse() else PARCHMENT_DARK if on else WOOD, WOOD if on else WOOD_DARK, depth=3)
        lettering(p, r, self.text(), "#ff5a2e" if on else "#8d7a55", 26)
        if self.hasFocus() and on:
            p.setPen(QPen(QColor(EDGE), 1, Qt.DotLine))
            p.drawRect(r.adjusted(6, 6, -6, -6))
        p.end()


class Shell(QWidget):
    """The painted menu: the parchment behind `panel` (dark, its edge in the tab's colour) and the wooden box `box`."""

    def __init__(self):
        super().__init__()
        self.panel = self.box = None
        self.color = TABS["play"]

    def paintEvent(self, _e):
        p = QPainter(self)
        p.setRenderHint(QPainter.Antialiasing)
        g = QLinearGradient(0, 0, 0, self.height())
        g.setColorAt(0, QColor("#0d2233"))
        g.setColorAt(1, QColor("#0a1a0c"))
        p.fillRect(self.rect(), g)
        if self.panel is None or self.box is None:
            return
        a, b = QRectF(self.panel.geometry()), QRectF(self.box.geometry())
        sheet(p, QRectF(a.x() - 16, 62, a.width() + 32, b.top() - 62 + 24), "page", PARCHMENT, WOOD, sides="lr", depth=6)
        p.setPen(QPen(QColor(EDGE), 7))
        p.setBrush(QColor("#1b1a18"))
        p.drawRoundedRect(a, 7, 7)
        p.setPen(QPen(QColor(self.color), 3))
        p.drawRoundedRect(a, 7, 7)
        sheet(p, b, "box", WOOD, WOOD_DARK, depth=6)
        p.end()


ART = {}                        # name -> QPixmap, from the player's disc once it is read (App.show_art)
SPRITES = {"icon": (0x139, False), "portrait": (0x4D, True), "circle": (0x74, False), "cross": (0x75, False),
           "triangle": (0x76, False), "square": (0x77, False)}
# the icon is the Crying Fruit, of the event "The Crying Door!"; the portrait is the one of the pause menu's help box


def set_art(sprites):
    """{name: (w, h, RGBA)} (launcher_art.MenuArt) -> ART."""
    for name, (w, h, px) in sprites.items():
        ART[name] = QPixmap.fromImage(QImage(px, w, h, w * 4, QImage.Format_RGBA8888).copy())


def pixel_scaled(pm, size):
    """A sprite in a size x size square: whole pixels as far as they go, then smooth."""
    k = max(1, -(-size // max(pm.width(), pm.height())))
    big = pm.scaled(pm.width() * k, pm.height() * k)
    if max(big.width(), big.height()) > size:
        big = big.scaled(size, size, Qt.KeepAspectRatio, Qt.SmoothTransformation)
    out = QPixmap(size, size)
    out.fill(Qt.transparent)
    p = QPainter(out)
    p.drawPixmap((size - big.width()) // 2, (size - big.height()) // 2, big)
    p.end()
    return out


def icon_pixmap(size):
    """The launcher's icon: the game's sprite once there is one, else a lettered 2 on parchment (drawn here)."""
    if "icon" in ART:
        return pixel_scaled(ART["icon"], size)
    pm = QPixmap(size, size)
    pm.fill(Qt.transparent)
    p = QPainter(pm)
    p.setRenderHint(QPainter.Antialiasing)
    p.scale(size / 64.0, size / 64.0)
    sheet(p, QRectF(3, 3, 58, 58), "icon", PARCHMENT, WOOD, depth=3)
    lettering(p, QRectF(0, 0, 64, 64), "2", TABS["debug"], 50)
    p.end()
    return pm


ICO_SIZES = (16, 24, 32, 48, 64, 128, 256)


def window_icon():
    if "icon" not in ART and os.name == "nt" and getattr(sys, "frozen", False):
        ic = QFileIconProvider().icon(QFileInfo(sys.executable))      # the exe's own (tools/port_win_package.sh)
        if not ic.isNull():
            return ic
    ic = QIcon()
    for n in ICO_SIZES:
        ic.addPixmap(icon_pixmap(n))
    return ic


def ico_images():
    """{size: a Windows icon image} as uncompressed bitmaps: always the same length for a size, so the icon of a
    built exe can be replaced in place (set_exe_icon)."""
    out = {}
    for n in ICO_SIZES:
        im = icon_pixmap(n).toImage().convertToFormat(QImage.Format_ARGB32)
        rows = [bytes(im.constScanLine(y))[:n * 4] for y in reversed(range(n))]
        mask = b"".join(bytes(sum((row[(x + b) * 4 + 3] < 128) << (7 - b) for b in range(8)) for x in range(0, n, 8)).ljust((n + 31) // 32 * 4, b"\0")
                        for row in rows)
        out[n] = struct.pack("<IiiHHIIiiII", 40, n, n * 2, 1, 32, 0, len(mask) + n * n * 4, 0, 0, 0, 0) + b"".join(rows) + mask
    return out


def write_ico(path):
    """The icon as a Windows .ico, for PyInstaller's --icon."""
    images = ico_images()
    off = 6 + 16 * len(images)
    head = struct.pack("<HHH", 0, 1, len(images))
    for n, b in images.items():
        head += struct.pack("<BBBBHHII", n % 256, n % 256, 0, 0, 1, 32, len(b), off)
        off += len(b)
    with open(path, "wb") as f:
        f.write(head + b"".join(images.values()))


def set_exe_icon(path):
    """Replaces the icon images inside a Windows exe built with write_ico's icon; ValueError if they are not there."""
    with open(path, "rb") as f:
        d = bytearray(f.read())
    pe = struct.unpack_from("<I", d, 0x3C)[0]
    n, opt = struct.unpack_from("<H", d, pe + 6)[0], struct.unpack_from("<H", d, pe + 20)[0]
    secs = [struct.unpack_from("<8sIIII", d, pe + 24 + opt + 40 * i) for i in range(n)]
    rsrc = next((s for s in secs if s[0].rstrip(b"\0") == b".rsrc"), None)
    if rsrc is None:
        raise ValueError("no resources in the exe")
    base, images, done = rsrc[4], {len(b): b for b in ico_images().values()}, set()

    def walk(off, level):
        named, ids = struct.unpack_from("<HH", d, base + off + 12)
        for i in range(named + ids):
            name, to = struct.unpack_from("<II", d, base + off + 16 + 8 * i)
            if level == 0 and name != 3:                # RT_ICON
                continue
            if to >> 31:
                walk(to & 0x7FFFFFFF, level + 1)
            else:
                rva, size = struct.unpack_from("<II", d, base + to)
                if size in images:
                    at = rva - rsrc[2] + base
                    d[at:at + size] = images[size]
                    done.add(size)
    walk(0, 0)
    if done != set(images):
        raise ValueError("the exe does not have the launcher's icon")
    with open(path, "wb") as f:
        f.write(d)
