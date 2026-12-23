#!/usr/bin/env python3
"""Tests of tools/port_launcher.py without the game: made-up disc images and cards, the command line, the window built
offscreen in both languages, and a run with a stand-in game program.  QT_QPA_PLATFORM=offscreen python3 tools/test_port_launcher.py"""
import os, struct, sys, tempfile, time

os.environ.setdefault("QT_QPA_PLATFORM", "offscreen")
TMP = tempfile.mkdtemp(prefix="t2launcher-")
os.environ["TOMBA2_LAUNCHER_DIR"] = TMP
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import hashlib
import port_launcher as P


def image(path, serial, exe, raw=True):
    """A small ISO9660 image: root directory at 20, SYSTEM.CNF at 21, MAIN.EXE at 22."""
    cnf = b"BOOT = cdrom:\\%s;1\r\n" % serial

    def rec(name, lba, size):
        r = bytearray(33 + len(name) + (len(name) + 1) % 2)
        r[0] = len(r)
        r[2:6], r[10:14], r[32], r[33:33 + len(name)] = struct.pack("<I", lba), struct.pack("<I", size), len(name), name
        return bytes(r)
    pvd = bytearray(2048)
    pvd[:6], pvd[156:190] = b"\1CD001", rec(b"\0", 20, 2048)
    secs = {16: bytes(pvd), 20: rec(b"\0", 20, 2048) + rec(b"SYSTEM.CNF;1", 21, len(cnf)) + rec(b"MAIN.EXE;1", 22, len(exe)),
            21: cnf, 22: exe[:2048], 23: exe[2048:]}
    with open(path, "wb") as f:
        for n in range(24):
            d = secs.get(n, b"").ljust(2048, b"\0")
            f.write(b"\0" * 24 + d + b"\0" * 280 if raw else d)
    return path


def wait(app, cond, t=15):
    end = time.time() + t
    while not cond():
        assert time.time() < end, "timed out"
        app.processEvents()
        time.sleep(0.01)


def main():
    j = lambda n: os.path.join(TMP, n)
    exe = b"PS-X EXE" + b"x" * 3000
    P.MAIN_SHA1 = hashlib.sha1(exe).hexdigest()
    good = image(j("a b.bin"), b"SCUS_944.54", exe)
    assert P.read_disc(good) == ("ok", "SCUS-94454", {})
    with open(j("a.cue"), "w") as f:
        f.write('FILE "a b.bin" BINARY\n  TRACK 01 MODE2/2352\n')
    assert P.read_disc(j("a.cue"))[0] == "ok"
    assert P.read_disc(image(j("a.iso"), b"SCUS_944.54", exe, raw=False))[0] == "iso"
    assert P.read_disc(image(j("eu.bin"), b"SCES_021.47", exe)) == ("other", "SCES-02147", {})
    assert P.read_disc(image(j("mod.bin"), b"SCUS_944.54", exe + b"y"))[0] == "modified"
    for name, data in (("junk.bin", b"junk" * 9999), ("empty.bin", b""), ("bad.cue", b"nothing")):
        with open(j(name), "wb") as f:
            f.write(data)
        assert P.read_disc(j(name))[0] == "notdisc", name

    card = b"MC" + b"\0" * (P.CARD_SIZE - 2)
    with open(j("c.mcr"), "wb") as f:
        f.write(card)
    with open(j("c.gme"), "wb") as f:
        f.write(b"123-456-STD\0".ljust(0xF40, b"\0") + card)
    assert P.read_card(j("c.mcr")) == P.read_card(j("c.gme")) == card
    try:
        P.read_card(good)
        assert False, "a disc image taken as a card"
    except ValueError:
        pass
    assert P.split_options('--exe "C:\\a b\\x" -v') == ["--exe", "C:\\a b\\x", "-v"]

    # the first launcher's .ini is taken over; the .json wins once it exists
    with open(j("tomba2-launcher.ini"), "w") as f:
        f.write("; note = x\ndisc=%s\noptions=-v\ndebug_menu=1\n" % good)
    s = P.load_settings(TMP)
    assert (s["disc"], s["options"], s["debug_menu"], s["scale"]) == (good, "-v", True, 3)
    assert s["shape"] == "auto" and P.picture_shape("4:3") == ""
    cmd = P.build_command(dict(s, shape="16:9", fullscreen=True, linear=True, renderer="software", noclip=True,
                               keys=dict(P.DEFAULT_KEYS, cross="Space")), "S")
    assert cmd[1:] == ["--disc", good, "--window", "--save-dir", "S", "--widescreen", "16:9", "--fullscreen", "--renderer", "software", "--linear",
                       "--viewer-arg", "--scale", "--viewer-arg", "3", "--viewer-arg", "--keys", "--viewer-arg", "cross=Space",
                       "--debug-menu", "--noclip", "-v"]
    assert set(P.TEXT["en"]) == set(P.TEXT["es"])

    app = P.make_app()
    w = P.App()
    w.show()
    wait(app, lambda: w.disc_state == "ok")
    assert w.play_btn.isEnabled()
    for lang in P.LANGS:
        w.set_language(lang)
        for page in P.PAGES:
            w.show_page(page)
            app.processEvents()
    wait(app, lambda: w.disc_state == "ok")
    w.set_language("en")
    w.set_key("cross", "Space")
    w.set_key("circle", "Space")
    assert w.key_warn.text() and w.s["keys"]["circle"] == "Space"
    w.set_key("square", "F11")
    assert w.s["keys"]["square"] == "Z"
    w.restore_keys()
    assert not w.key_warn.text()
    w.set_disc(j("eu.bin"))
    wait(app, lambda: w.disc_state == "other")
    assert not w.play_btn.isEnabled()
    w.set_disc(good)
    wait(app, lambda: w.disc_state == "ok")
    w.install_card(0, j("c.gme"))
    dst = os.path.join(w.saves_dir(), P.CARDS[0])
    with open(dst, "rb") as f:
        assert f.read() == card
    P.QMessageBox.question = lambda *a: P.QMessageBox.Yes
    w.install_card(0, j("c.mcr"))
    assert os.path.exists(dst + ".bak1")

    # a stand-in for tomba2: prints the viewer's line, then fails / waits to be closed
    P.build_command = lambda s, saves: [sys.executable, "-c", "print('tomba2-view: SDL 2', flush=True)\nprint('[port] FATAL: boom')\nraise SystemExit(3)"]
    w.play()
    assert not w.play_btn.isEnabled()
    wait(app, lambda: w.proc is None)
    assert "boom" in w.status[0] and w.status[1] == "bad" and w.play_btn.isEnabled()
    P.build_command = lambda s, saves: [sys.executable, "-c", "import time\nprint('tomba2-view: SDL 2', flush=True)\ntime.sleep(60)"]
    w.play()
    wait(app, lambda: not w.starting)
    w.stop()
    wait(app, lambda: w.proc is None)
    assert w.status == (w.tr_("s.ended"), "info")
    w.close()
    P.L.write_ico(j("i.ico"))
    assert os.path.getsize(j("i.ico")) > 1000
    print("port_launcher: OK")


if __name__ == "__main__":
    import shutil
    try:
        main()
    finally:
        shutil.rmtree(TMP, ignore_errors=True)
