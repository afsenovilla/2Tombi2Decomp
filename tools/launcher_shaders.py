"""The shader picker of the PC launcher (docs/PORT.md 0.2.7): a window over the presets of shader_presets.py, with a preview
made from the player's own game and the preset's settings."""
import os, shutil, subprocess, threading

from PySide6.QtCore import Qt, QTimer
from PySide6.QtGui import QColor, QPixmap
from PySide6.QtWidgets import QAbstractItemView, QCheckBox, QDialog, QFrame, QGridLayout, QLabel, QLineEdit, QListWidget, \
    QListWidgetItem, QPushButton, QScrollArea, QSlider, QVBoxLayout, QWidget

import launcher_look as L
from launcher_look import hbox, wrap_label
import shader_presets as P

PREVIEW = (640, 480)
NAMES = {"pixel_aa": "pixel_aa_fast", "bandlimit": "bandlimit-pixel", "crt_1tap": "crt-1tap", "zfast": "zfast-crt", "blurpi": "crt-blurPi",
         "consumer": "crt-consumer", "royale": "crt-royale", "royale_pal": "crt-royale PAL", "hari_ag": "Hari: Aperture Grille",
         "hari_slot": "Hari: Slot Mask", "hari_ntsc": "Hari: NTSC", "hari_4x": "Hari: 4x"}


def shader_name(choice):
    return NAMES.get(choice[4:], choice) if choice.startswith("cur:") else P.preset_name(choice)


class ShaderPicker(QDialog):
    """After exec() returned Accepted: choice, params (choice -> {name: value}) and favourites are the new ones."""

    def __init__(self, app, choice, params, favourites, still):
        """still: the command that draws the still of the previews, or None while there is no verified disc"""
        super().__init__(app)
        self.app, self.t, self.base = app, app.tr_, app.base
        self.choice, self.params, self.favourites, self.still = choice, {k: dict(v) for k, v in params.items()}, list(favourites), still
        self.loading = self.closed = False
        self.wanted = self.making = None
        self.setWindowTitle(self.t("c.shaders"))
        self.setStyleSheet("QDialog { background: %s; }" % L.THEME["card"])
        self.resize(1060, 720)
        v = QVBoxLayout(self)
        v.setSpacing(10)
        v.addWidget(wrap_label(self.t("l.shhint"), "muted"))
        self.get = QPushButton()
        self.get.clicked.connect(lambda: self.download(P.download_pack))
        self.get_hari = QPushButton(self.t("b.hari"))
        self.get_hari.setToolTip(self.t("l.hari"))
        self.get_hari.clicked.connect(lambda: self.download(P.download_hari))
        self.note = wrap_label("", "muted")
        w, lay = hbox(self.get, self.get_hari, self.note)
        lay.setStretch(2, 1)
        v.addWidget(w)

        left = QWidget()
        lv = QVBoxLayout(left)
        lv.setContentsMargins(0, 0, 0, 0)
        self.search = QLineEdit()
        self.search.setPlaceholderText(self.t("e.search"))
        self.search.textChanged.connect(self.fill)
        self.list = QListWidget()
        self.list.setVerticalScrollMode(QAbstractItemView.ScrollPerPixel)
        self.list.setHorizontalScrollBarPolicy(Qt.ScrollBarAlwaysOff)
        self.list.setStyleSheet("QListWidget { background: %s; border: 1px solid %s; } QListWidget::item { padding: 3px 6px; }"
                                "QListWidget::item:selected { background: %s; color: #1b1a18; }" % (L.THEME["bg"], L.THEME["line"], L.TABS["gfx"]))
        self.setStyleSheet(self.styleSheet() + "QSlider::groove:horizontal { height: 4px; background: %s; border-radius: 2px; }"
                           "QSlider::sub-page:horizontal { background: %s; border-radius: 2px; } QSlider::handle:horizontal "
                           "{ width: 14px; margin: -5px 0; background: %s; border-radius: 7px; }" % (L.THEME["line"], L.TABS["gfx"], L.THEME["text"]))
        self.list.currentItemChanged.connect(self.picked)
        lv.addWidget(self.search)
        lv.addWidget(self.list, 1)
        left.setFixedWidth(360)
        right = QWidget()
        rv = QVBoxLayout(right)
        rv.setContentsMargins(0, 0, 0, 0)
        self.picture = QLabel()
        self.picture.setAlignment(Qt.AlignCenter)
        self.picture.setWordWrap(True)
        self.picture.setFixedHeight(330)
        self.picture.setStyleSheet("background: #000; color: %s;" % L.THEME["muted"])
        rv.addWidget(self.picture)
        self.name = QLabel()
        self.name.setObjectName("cellTitle")
        self.fav = QCheckBox(self.t("l.shfav"))
        self.fav.toggled.connect(self.set_favourite)
        rv.addWidget(hbox(self.name, None, self.fav)[0])
        self.about = wrap_label("", "muted")
        rv.addWidget(self.about)
        self.area = QScrollArea()
        self.area.setWidgetResizable(True)
        self.area.setFrameShape(QFrame.NoFrame)
        rv.addWidget(self.area, 1)
        self.reset = QPushButton(self.t("b.restore"))
        self.reset.clicked.connect(self.defaults)
        rv.addWidget(hbox(None, self.reset)[0])
        w, lay = hbox(left, right, spacing=16)
        lay.setStretch(1, 1)
        v.addWidget(w, 1)
        ok = QPushButton(self.t("b.shuse"))
        ok.setDefault(True)
        ok.clicked.connect(self.accept)
        no = QPushButton(self.t("b.cancel"))
        no.setAutoDefault(False)
        no.clicked.connect(self.reject)
        for b in (self.get, self.get_hari, self.reset):
            b.setAutoDefault(False)
        v.addWidget(hbox(None, no, ok)[0])
        self.timer = QTimer(self)
        self.timer.setSingleShot(True)
        self.timer.timeout.connect(self.preview)
        self.finished.connect(self.gone)
        self.list_pack()

    def gone(self):
        self.closed = True

    # ---- the pack
    def list_pack(self):
        self.ready = P.pack_ready(self.base)
        self.all = P.list_presets(self.base) if self.ready else []
        self.get.setText(self.t("b.shredl" if self.ready else "b.shdl"))
        self.get_hari.setVisible(self.ready)
        self.fill()

    def download(self, how):
        self.loading = True
        self.get.setEnabled(False)
        self.get_hari.setEnabled(False)
        self.note.setText(self.t("s.shdl", ""))
        base, last = self.base, [-1]

        def tell(text):
            self.app.from_thread(lambda: None if self.closed else self.note.setText(text))

        def progress(done, total):
            n = done * 100 // total if total else 0
            if n != last[0]:
                last[0] = n
                tell(self.t("s.shdl", "%d %%" % n))

        def done(error):
            self.app.shader_loading = False
            if self.closed:
                return self.app.refresh()
            self.loading = False
            self.get.setEnabled(True)
            self.get_hari.setEnabled(True)
            self.list_pack()
            self.note.setText(self.t("s.shfail", error) if error else self.t("s.shok", len(self.all)))

        def work():
            error = None
            try:
                how(base, progress)
            except Exception as e:                       # offline, a changed address, no room...
                error = str(e) or type(e).__name__
            self.app.from_thread(lambda: done(error))
        self.app.shader_loading = True
        threading.Thread(target=work, daemon=True).start()

    # ---- the list
    def fill(self, *_):
        words = self.search.text().lower().split()
        self.list.blockSignals(True)
        self.list.clear()

        def head(text):
            it = QListWidgetItem(text)
            it.setFlags(Qt.NoItemFlags)
            it.setForeground(QColor(L.TABS["gfx"]))
            self.list.addItem(it)

        def add(choice):
            text = self.t("sh.off") if choice == "off" else shader_name(choice)
            if not all(w in (text + choice).lower() for w in words):
                return
            it = QListWidgetItem(text)
            it.setData(Qt.UserRole, choice)
            it.setToolTip(text)
            self.list.addItem(it)
            if choice == self.choice and self.list.currentItem() is None:
                self.list.setCurrentItem(it)
        add("off")
        here = [c for c in self.favourites if P.preset_path(self.base, c)]
        if here:
            head(self.t("l.shfavs"))
            for c in here:
                add(c)
        cur = ["cur:" + c["id"] for c in P.CURATED]
        cur = [c for c in cur if P.preset_path(self.base, c)]
        if cur:
            head(self.t("l.shcur"))
            for c in cur:
                add(c)
        if self.all:
            head(self.t("l.shall"))
            for c in self.all:
                add(c)
        self.list.blockSignals(False)
        if self.list.currentItem() is None and not words:
            self.choice = "off"
            self.list.setCurrentRow(0)
        else:
            self.show_choice()

    def picked(self, it, _old=None):
        if it is not None and it.data(Qt.UserRole):
            self.choice = it.data(Qt.UserRole)
            self.show_choice()

    def set_favourite(self, on):
        if self.choice != "off" and on != (self.choice in self.favourites):
            if on:
                self.favourites.append(self.choice)
            else:
                self.favourites.remove(self.choice)
            self.fill()

    # ---- the choice: text, settings, preview
    def show_choice(self):
        c = self.choice
        self.name.setText(self.t("sh.off") if c == "off" else shader_name(c))
        self.about.setText(self.t("shd." + c[4:]) if c.startswith("cur:") else self.t("shd.off") if c == "off" else self.t("shd.any"))
        self.fav.setVisible(c != "off")
        self.fav.blockSignals(True)
        self.fav.setChecked(c in self.favourites)
        self.fav.blockSignals(False)
        body = QWidget()
        g = QGridLayout(body)
        g.setContentsMargins(0, 0, 10, 0)
        g.setHorizontalSpacing(12)
        g.setColumnStretch(1, 1)
        path = P.preset_path(self.base, c)
        row = 0
        for name, label, value, lo, hi, step in P.parameters(path) if path else []:
            lb = QLabel(label)
            lb.setMinimumWidth(1)
            lb.setToolTip("%s (%s)" % (label, name))
            if hi <= lo:                                 # a heading between the settings
                lb.setObjectName("muted")
                g.addWidget(lb, row, 0, 1, 3)
                row += 1
                continue
            step = step or (hi - lo) / 100
            now = self.params.get(c, {}).get(name, value)
            sl = QSlider(Qt.Horizontal)
            sl.setRange(0, max(1, round((hi - lo) / step)))
            sl.setValue(round((now - lo) / step))
            num = QLabel("%g" % now)
            num.setFixedWidth(56)
            sl.valueChanged.connect(lambda n, a=(name, value, lo, hi, step, num): self.set_param(n, *a))
            g.addWidget(lb, row, 0)
            g.addWidget(sl, row, 1)
            g.addWidget(num, row, 2)
            row += 1
        if not row:
            g.addWidget(wrap_label("" if c == "off" else self.t("l.shnoparams"), "muted"), 0, 0)
        g.setRowStretch(row + 1, 1)
        g.setColumnMinimumWidth(0, 230)
        body.setObjectName("scrollBody")
        self.area.setWidget(body)
        self.reset.setVisible(bool(path) and row > 0)
        self.timer.start(150)

    def set_param(self, n, name, default, lo, hi, step, num):
        v = float("%.6g" % min(hi, lo + n * step))
        num.setText("%g" % v)
        own = self.params.setdefault(self.choice, {})
        if abs(v - default) < step / 4:
            own.pop(name, None)
        else:
            own[name] = v
        if not own:
            del self.params[self.choice]
        self.timer.start(300)

    def defaults(self):
        self.params.pop(self.choice, None)
        self.show_choice()

    def preview(self):
        """One picture at a time, the newest wish next."""
        if self.closed:
            return
        if not self.still and not os.path.isfile(P.still_file(self.base)):
            return self.picture.setText(self.t("l.shnoprev"))
        params = dict(self.params.get(self.choice, {}))
        out = P.preview_file(self.base, self.choice, params)
        if os.path.isfile(out):
            return self.show_picture(out)
        self.wanted = (self.choice, params, out)
        if self.picture.pixmap().isNull():
            self.picture.setText(self.t("l.shbusy"))
        if not self.making:
            self.make()

    def make(self):
        self.making, self.wanted = self.wanted, None
        choice, params, out = self.making
        base, still = self.base, self.still
        viewer = self.app.viewer()
        kw = dict(stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, creationflags=self.app.NO_CONSOLE)

        def done(ok):
            self.making = None
            if self.closed:
                return
            if self.wanted:
                return self.make()
            if (self.choice, self.params.get(self.choice, {})) == (choice, params):
                self.show_picture(out if ok else None)

        def work():
            ok = False
            d = P.previews_dir(base)
            try:
                if not os.path.isfile(P.still_file(base)):
                    tmp = os.path.join(d, "still.tmp")
                    os.makedirs(tmp, exist_ok=True)
                    subprocess.run(still(tmp), timeout=240, **kw)
                    os.replace(os.path.join(tmp, os.path.basename(P.still_file(base))), P.still_file(base))
                    shutil.rmtree(tmp, ignore_errors=True)
                r = subprocess.run(P.preview_cmd(viewer, base, choice, params, out + ".tmp", PREVIEW), timeout=90, **kw)
                if r.returncode == 0:
                    os.replace(out + ".tmp", out)
                    ok = True
                elif os.path.exists(out + ".tmp"):
                    os.remove(out + ".tmp")
            except (OSError, subprocess.SubprocessError):
                pass
            self.app.from_thread(lambda: done(ok))
        threading.Thread(target=work, daemon=True).start()

    def show_picture(self, path):
        pm = QPixmap(path) if path else QPixmap()
        if pm.isNull():
            self.picture.setText(self.t("l.shprevfail"))
        else:
            r = self.devicePixelRatioF()
            pm = pm.scaled(round(self.picture.width() * r), round(self.picture.height() * r), Qt.KeepAspectRatio, Qt.SmoothTransformation)
            pm.setDevicePixelRatio(r)
            self.picture.setPixmap(pm)

    def accept(self):
        if not self.loading:
            super().accept()
