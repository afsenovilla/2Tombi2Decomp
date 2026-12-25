"""The saved-game editor of the PC launcher (docs/PORT.md 0.2.5): a window over one memory card of tomba2_save.py."""
from PySide6.QtCore import Qt
from PySide6.QtGui import QIntValidator
from PySide6.QtWidgets import QButtonGroup, QComboBox, QDialog, QFrame, QGridLayout, QHBoxLayout, QLabel, QLineEdit, QPushButton, \
    QScrollArea, QStackedWidget, QVBoxLayout, QWidget

import launcher_look as L
from launcher_look import hbox, wrap_label
import tomba2_save as S

STATE_COLORS = ("#8d8778", "#ffd52e", "#7fe34b")           # not started, started, done


class Stepper(QWidget):
    """[-] n [+], held to go on; change(n) is called with the new number."""

    def __init__(self, value, low, high, change):
        super().__init__()
        self.low, self.high, self.change = low, high, change
        self.number = QLabel()
        self.number.setAlignment(Qt.AlignCenter)
        self.number.setFixedWidth(34)
        self.buttons = []
        for text, d in (("−", -1), ("+", 1)):
            b = QPushButton(text)
            b.setObjectName("keycap")
            b.setFixedWidth(34)
            b.setStyleSheet("padding: 2px 0px;")
            b.setAutoRepeat(True)
            b.setAutoRepeatInterval(60)
            b.clicked.connect(lambda _=False, d=d: self.step(d))
            self.buttons.append(b)
        lay = QHBoxLayout(self)
        lay.setContentsMargins(0, 0, 0, 0)
        lay.setSpacing(4)
        for w in (self.buttons[0], self.number, self.buttons[1]):
            lay.addWidget(w)
        self.show_value(value)

    def show_value(self, v):
        self.value = v
        self.number.setText(str(v))
        self.number.setStyleSheet("" if v else "color: %s;" % STATE_COLORS[0])
        self.buttons[0].setEnabled(v > self.low)
        self.buttons[1].setEnabled(v < self.high)

    def step(self, d):
        v = max(self.low, min(self.high, self.value + d))
        self.show_value(v)
        self.change(v)


class SaveEditor(QDialog):
    """Edits a copy of the card (bytes); after exec() returned Accepted, result_card is the new one."""

    def __init__(self, parent, tr, card, names):
        super().__init__(parent)
        self.t, self.names, self.card = tr, names, bytearray(card)
        self.saves = S.saves(self.card)
        self.changed = set()
        self.setWindowTitle(tr("e.title"))
        self.setStyleSheet("QDialog { background: %s; }" % L.THEME["card"])
        self.resize(640, 620)
        v = QVBoxLayout(self)
        v.setSpacing(10)
        v.addWidget(wrap_label(tr("e.hint"), "muted"))
        self.pick = QComboBox()
        for s in self.saves:
            m = s.seconds // 60
            self.pick.addItem(tr("e.save", s.block, "%d:%02d:%02d" % (m // 60, m % 60, s.seconds % 60), s.ap))
        self.pick.activated.connect(self.show_save)
        v.addWidget(self.pick)
        self.stack, group = QStackedWidget(), QButtonGroup(self)
        w, lay = hbox(spacing=0)
        self.tabs = []
        for i, k in enumerate(("e.tomba", "e.items", "e.events")):
            b = QPushButton(tr(k))
            b.setCheckable(True)
            b.setObjectName(("segL", "seg", "segR")[i])
            b.clicked.connect(lambda _=False, i=i: self.show_tab(i))
            group.addButton(b)
            lay.addWidget(b)
            self.tabs.append(b)
        self.search = QLineEdit()
        self.search.setPlaceholderText(tr("e.search"))
        self.search.textChanged.connect(self.filter)
        lay.addSpacing(12)
        lay.addWidget(self.search, 1)
        v.addWidget(w)
        v.addWidget(self.stack, 1)
        ok, no = QPushButton(tr("e.write")), QPushButton(tr("b.cancel"))
        ok.clicked.connect(self.write)
        no.clicked.connect(self.reject)
        ok.setAutoDefault(False)
        no.setAutoDefault(False)
        v.addWidget(hbox(None, no, ok)[0])
        self.show_save(0)
        self.show_tab(0)

    def show_tab(self, i):
        self.tabs[i].setChecked(True)
        self.stack.setCurrentIndex(i)
        self.search.setEnabled(i > 0)

    def page(self, rows):
        """A scrolled table of (name, widget)."""
        area, body, g = QScrollArea(), QWidget(), QGridLayout()
        area.setWidgetResizable(True)
        area.setFrameShape(QFrame.NoFrame)
        body.setObjectName("scrollBody")
        g.setColumnStretch(0, 1)
        g.setVerticalSpacing(5)
        out = []
        for i, (name, w) in enumerate(rows):
            lb = QLabel(name)
            g.addWidget(lb, i, 0)
            g.addWidget(w, i, 1)
            out.append((name.lower(), lb, w))
        g.setRowStretch(len(out), 1)
        body.setLayout(g)
        area.setWidget(body)
        self.stack.addWidget(area)
        return out

    def show_save(self, i):
        s, tab = self.saves[i], max(0, self.stack.currentIndex())
        while self.stack.count():
            w = self.stack.widget(0)
            self.stack.removeWidget(w)
            w.deleteLater()

        def attr(k):
            return lambda v: (setattr(s, k, v), self.changed.add(s))
        ap = QLineEdit(str(s.ap))
        ap.setValidator(QIntValidator(0, S.MAX_AP, ap))
        ap.setFixedWidth(120)
        ap.textEdited.connect(lambda x: attr("ap")(int(x or 0)))
        self.page([(self.t("e.ap"), ap), (self.t("e.vitality"), Stepper(s.vitality, 1, S.MAX_VITALITY, attr("vitality")))])
        n = self.names

        def item(k):
            return lambda v: (s.set_item(k, v, n.kinds), self.changed.add(s))
        # a weapon or clothes: one is enough; what the save has more of may stay
        self.rows = [None, self.page([(name, Stepper(s.item(k), 0, max(s.item(k), 99 if n.kinds[k] else 1), item(k)))
                                      for k, name in n.items.items()])]
        self.rows.append(self.page([(name, self.event_button(s, k)) for k, name in n.events.items()]))
        self.filter(self.search.text())
        self.show_tab(tab)

    def event_button(self, s, k):
        b = QPushButton()
        b.setObjectName("keycap")
        b.setFixedWidth(150)
        b.setAutoDefault(False)

        def show():
            b.setText(self.t("e.state%d" % s.event(k)))
            b.setStyleSheet("color: %s;" % STATE_COLORS[s.event(k)])

        def click():
            s.set_event(k, (s.event(k) + 1) % 3)
            self.changed.add(s)
            show()
        b.clicked.connect(lambda _=False: click())
        show()
        return b

    def filter(self, text):
        for rows in self.rows[1:]:
            for name, a, b in rows:
                on = text.lower().strip() in name
                a.setVisible(on)
                b.setVisible(on)

    def write(self):
        for s in self.changed:
            s.finish()
        self.result_card = bytes(self.card) if self.changed else None
        self.accept()
