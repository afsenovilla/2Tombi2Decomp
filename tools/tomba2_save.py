"""Saved games of Tomba! 2 USA on a memory card image, for the launcher's editor (docs/PORT.md 0.2.5).

  python3 -I tools/tomba2_save.py CARD.mcd                                   # what each save holds
  python3 -I tools/tomba2_save.py CARD.mcd BLOCK ap=1000 vitality=8 item.88=5 event.4=2 -o OUT.mcd

A save is one 8 KB block: the title and icon frames, then at +0x380 the first 0x5F4 bytes of the game state (0x800BF870,
include/game.h), 3 at +0x5FE and the xor of the 0x5FF bytes before at +0x5FF (BIN/CRD.BIN: f_StartSaveFileWrite, f_WriteSaveFile,
f_FinishSaveFileLoad).  An item or an event changes here exactly what the game's own functions change (f_AddInventoryQuantity,
f_CompactInventoryAfterRemoval, f_StartEvent, f_UpdateEvent), except the AP an event gives.  The Android app has the same
in Java (SaveGame.java).  The names are read from MAIN.EXE of the player's disc; none is in the repo."""
import struct, sys

CARD, BLOCK, STATE, SIZE = 0x20000, 0x2000, 0x380, 0x600
AP, FRAMES, VITALITY, POWER, POWER_MAX = 0x04, 0x08, 0x0D, 0x0E, 0x0F
OTHERS, WORN, STARTED, DONE = 0x31, 0x32, 0x38, 0x3A       # how many items of each list, how many events
EVENTS, COUNTS, ORDER = 0x44, 0x244, 0x344
N_EVENTS, N_ITEMS = 0x8B, 0xA8
MAX_AP, MAX_VITALITY = 9999999, 16
ITEM_TABLE, EVENT_TABLE = 0x800A2BE8, 0x800A33C8           # USA; 12 bytes each: kind .. name at +4 (event names at +4 too)
ITEM_TABLE_ES, EVENT_TABLE_ES = 0x800A3700, 0x800A3EE0     # the Spanish disc's (tools/port_vermap.py es --data)
REF_TABLE = 0x800153C8                                     # starts {0, 0}, {-1, 0} in the USA program only
BAGS = range(0x17, 0x1D)                                   # the pig bags are also in a list of their own: not edited


class Names:
    """Item and event names and the items' kinds (0 worn or carried as a weapon, 1 used, 2 kept, 3 taken at once)."""

    def __init__(self, exe):
        base = struct.unpack_from("<I", exe, 0x18)[0] - 0x800

        def text(p):
            o = p - base
            return exe[o:exe.index(b"\0", o)].decode("latin-1").replace("\n", " ").strip() if 0x800 <= o < len(exe) else ""

        def entry(table, i):
            o = table + 12 * i - base
            return exe[o], text(struct.unpack_from("<I", exe, o + 4)[0])
        spanish = exe[REF_TABLE - base:][:16] != struct.pack("<4i", 0, 0, -1, 0)
        item_table, event_table = (ITEM_TABLE_ES, EVENT_TABLE_ES) if spanish else (ITEM_TABLE, EVENT_TABLE)
        items = [entry(item_table, i) for i in range(N_ITEMS)]
        self.kinds = [k for k, _ in items]
        self.items = {i: n for i, (k, n) in enumerate(items) if n and n[0] != "(" and k < 3 and i not in BAGS}
        self.events = {i: n for i, (_, n) in ((i, entry(event_table, i)) for i in range(1, N_EVENTS)) if n}


def check(state):
    x = 0
    for b in state[:SIZE - 1]:
        x ^= b
    return x


class Save:
    """The save in one block of a card; it edits the card's bytes in place (call finish() at the end)."""

    def __init__(self, card, block):
        self.card, self.block, self.at = card, block, block * BLOCK + STATE

    def u8(self, o):
        return self.card[self.at + o]

    def put(self, o, fmt, v):
        struct.pack_into(fmt, self.card, self.at + o, v)

    def get(self, o, fmt):
        return struct.unpack_from(fmt, self.card, self.at + o)[0]

    ap = property(lambda s: s.get(AP, "<i"), lambda s, v: s.put(AP, "<i", max(0, min(MAX_AP, v))))
    vitality = property(lambda s: s.u8(VITALITY), lambda s, v: s.put(VITALITY, "B", max(1, min(MAX_VITALITY, v))))
    power = property(lambda s: s.u8(POWER), lambda s, v: s.put(POWER, "B", max(0, min(s.u8(POWER_MAX), v))))

    @property
    def area(self):
        return self.u8(0)

    @property
    def seconds(self):
        return self.get(FRAMES, "<I") // 30

    def item(self, i):
        return self.u8(COUNTS + i)

    def set_item(self, i, n, kinds):
        old, n = self.item(i), max(0, min(99, n))
        if n == old:
            return
        worn = kinds[i] == 0
        same = [j for j in range(N_ITEMS) if j != i and (kinds[j] == 0) == worn and self.item(j)]
        count = WORN if worn else OTHERS
        if not old:                                        # a new item is the first of its list
            for j in same:
                self.put(ORDER + j, "B", self.u8(ORDER + j) + 1)
            self.put(ORDER + i, "B", 0)
            self.put(count, "B", self.u8(count) + 1)
        elif not n:
            place = self.u8(ORDER + i)
            for j in same:
                if self.u8(ORDER + j) > place:
                    self.put(ORDER + j, "B", self.u8(ORDER + j) - 1)
            self.put(ORDER + i, "B", 0)
            self.put(count, "B", self.u8(count) - 1)
        self.put(COUNTS + i, "B", n)

    def event(self, i):
        """0 not started, 1 started (some events count steps: 1..254), 2 done."""
        v = self.u8(EVENTS + i)
        return 2 if v == 0xFF else 1 if v else 0

    def set_event(self, i, state):
        old = self.event(i)
        if state == old:
            return
        self.put(EVENTS + i, "B", (0, 1, 0xFF)[state])
        self.put(STARTED, "<H", max(0, self.get(STARTED, "<H") + (state > 0) - (old > 0)))
        self.put(DONE, "<H", max(0, self.get(DONE, "<H") + (state == 2) - (old == 2)))

    def finish(self):
        """The events in the title the console shows, and the check byte."""
        t = self.block * BLOCK
        for o, v in ((0x30, self.get(DONE, "<H")), (0x38, self.get(STARTED, "<H"))):
            for k, c in enumerate("%03d" % min(v, 999)):
                self.card[t + o + 2 * k:t + o + 2 * k + 2] = bytes((0x82, 0x4F + int(c)))
        self.put(SIZE - 1, "B", check(self.card[self.at:self.at + SIZE]))


def saves(card):
    """The good saves of Tomba! 2 (USA, Spain) on a card (a bytearray of 128 KB)."""
    out = []
    if len(card) == CARD:
        for b in range(1, 16):
            s = card[b * BLOCK + STATE:][:SIZE]
            if card[0x80 * b] == 0x51 and card[0x80 * b + 10:][:14] in (b"BASCUSP94454T2", b"BESCES-02687T2") and s[SIZE - 2] == 3 and s[SIZE - 1] == check(s):
                out.append(Save(card, b))
    return out


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    with open(sys.argv[1], "rb") as f:
        card = bytearray(f.read())
    if len(sys.argv) == 2:
        for s in saves(card):
            print("block %d: area %02x, %d s, AP %d, vitality %d, items %s, events %s" % (
                s.block, s.area, s.seconds, s.ap, s.vitality, {i: s.item(i) for i in range(N_ITEMS) if s.item(i)},
                {i: s.event(i) for i in range(1, N_EVENTS) if s.event(i)}))
        return
    from pathlib import Path
    sys.path.insert(0, str(Path(__file__).parent))
    out = sys.argv.pop() if sys.argv[-2] == "-o" else sys.exit("-o OUT.mcd is missing")
    s = next(x for x in saves(card) if x.block == int(sys.argv[2]))
    kinds = None
    for a in sys.argv[3:-1]:
        k, v = a.split("=")
        if k.startswith("item."):
            if kinds is None:
                kinds = Names((Path(__file__).parent.parent / "game/usa/MAIN.EXE").read_bytes()).kinds
            s.set_item(int(k[5:]), int(v), kinds)
        elif k.startswith("event."):
            s.set_event(int(k[6:]), int(v))
        elif k in ("ap", "vitality", "power"):
            setattr(s, k, int(v))
        else:
            sys.exit("unknown value " + k)
    s.finish()
    with open(out, "wb") as f:
        f.write(card)


if __name__ == "__main__":
    main()
