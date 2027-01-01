#!/usr/bin/env python3
"""Tests of tools/port_launcher.py without the game: made-up disc images and cards, the command line, the window built
offscreen in both languages, and a run with a stand-in game program.  QT_QPA_PLATFORM=offscreen python3 tools/test_port_launcher.py"""
import http.server, json, os, struct, sys, tempfile, threading, time, zipfile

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
            21: cnf, **{22 + k: exe[2048 * k:2048 * k + 2048] for k in range(len(exe) // 2048 + 1)}}
    with open(path, "wb") as f:
        for n in range(23 + len(exe) // 2048 + 1):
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
    P.MAIN_SHA1_ES = hashlib.sha1(exe + b"es").hexdigest()
    assert P.read_disc(image(j("es.bin"), b"SCES_026.87", exe + b"es")) == ("ok", "SCES-02687", {})
    assert P.read_disc(image(j("es2.bin"), b"SCES_026.87", exe))[0] == "modified"
    P.MAIN_SHA1_DEMO = hashlib.sha1(exe + b"demo").hexdigest()          # the Japanese demo: SYSTEM.CNF boots LOGO.EXE
    assert P.read_disc(image(j("demo.bin"), b"LOGO.EXE", exe + b"demo")) == ("ok", "PAPX-90096", {})
    assert P.read_disc(image(j("demo2.bin"), b"LOGO.EXE", exe)) == ("other", "?", {})
    with open(j("a.cue"), "w") as f:
        f.write('FILE "a b.bin" BINARY\n  TRACK 01 MODE2/2352\n')
    assert P.read_disc(j("a.cue"))[0] == "ok"
    assert P.read_disc(image(j("a.iso"), b"SCUS_944.54", exe, raw=False))[0] == "iso"
    assert P.read_disc(image(j("eu.bin"), b"SCES_021.47", exe)) == ("other", "SCES-02147", {})
    assert P.read_disc(image(j("mod.bin"), b"SCUS_944.54", exe + b"y"))[0] == "modified"
    whole = b"PS-X EXE" + b"\0" * 16 + struct.pack("<II", 0x80010000, 714752) + b"z" * (716800 - 32)      # Tomba2Edit
    assert P.read_disc(image(j("edit.bin"), b"SCUS_944.54", whole))[0] == "patched"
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
    cmd = P.build_command(dict(s, shape="16:9", fullscreen=True, filter="tv", res=3, rewind=True, renderer="software", fps60=True, cheat_hp=True, noclip=True,
                               keys=dict(P.DEFAULT_KEYS, cross="Space"), pad=dict(P.DEFAULT_PAD, cross="b;y", circle="")), "S")
    assert cmd[1:] == ["--disc", good, "--window", "--save-dir", "S", "--widescreen", "16:9", "--fullscreen", "--renderer", "software", "--filter", "tv",
                       "--internal-res", "3", "--fps60", "--rewind-mb", "64",
                       "--viewer-arg", "--scale", "--viewer-arg", "3", "--viewer-arg", "--keys", "--viewer-arg", "cross=Space",
                       "--viewer-arg", "--pad-map", "--viewer-arg", "cross=b;y,circle=",
                       "--debug-menu", "--cheats", "hp,noclip", "-v"]
    # a pack of textures, and the original ones into a folder
    cmd = P.build_command(dict(s, textures=True, texture_dir="T", dump_textures=True), "S")
    assert cmd[6:10] == ["--texture-pack", "T", "--dump-textures", P.dump_dir()]
    # a shader that is on disk takes the filter's place; one that is not (yet) leaves the filter
    assert "--shader" not in P.build_command(dict(s, shader="crt/none.glslp"), "S")
    assert set(P.TEXT["en"]) == set(P.TEXT["es"])

    # the settings of 0.1.0: "linear" was the only filter; a value from elsewhere keeps the default
    os.makedirs(j("old"))
    for old, new in (({"linear": True}, ("smooth", 1)), ({"linear": True, "filter": "tv", "res": 9}, ("tv", 4)), ({"filter": "x"}, ("sharp", 1))):
        with open(j("old/tomba2-launcher.json"), "w") as f:
            json.dump(old, f)
        s2 = P.load_settings(j("old"))
        assert (s2["filter"], s2["res"]) == new

    # compressed discs: a .zip here (.7z and .chd are tomba2-unpack's); damaged, without an image, of another kind
    P.MIN_IMAGE = 1000
    with zipfile.ZipFile(j("a.zip"), "w", zipfile.ZIP_DEFLATED) as z:
        z.writestr("readme.txt", "x" * 90000)
        z.write(good, "game/disc.BIN")
        z.write(j("a.cue"), "game/disc.cue")
    assert [P.Unpacker.kind(p) for p in (j("a.zip"), good, j("no"))] == ["zip", None, None]
    assert P.Unpacker(j("a.zip"), j("un/x.img"), lambda n: None).run() == ""
    with open(good, "rb") as a, open(j("un/x.img"), "rb") as b:
        assert a.read() == b.read()
    with zipfile.ZipFile(j("none.zip"), "w") as z:
        z.writestr("readme.txt", "x" * 90000)
    assert P.Unpacker(j("none.zip"), j("un/x.img"), lambda n: None).run() == ("s.nozip",)
    with open(j("cut.zip"), "wb") as f, open(j("a.zip"), "rb") as a:
        f.write(a.read()[:500])
    with open(j("a.rar"), "wb") as f:
        f.write(b"Rar!\x1a\x07\0")
    assert P.Unpacker(j("a.rar"), j("un/x.img"), lambda n: None).run() == ("s.packed",)

    # new versions
    keys = [P.version_key(v) for v in ("0.1.0-beta", "v0.1.0", "0.1.1-beta", "0.10.0")]
    assert keys == sorted(keys) and P.version_key("nightly") is None

    class Releases(http.server.BaseHTTPRequestHandler):
        def do_GET(self):
            self.send_response(200)
            self.end_headers()
            self.wfile.write(json.dumps([{"tag_name": t, "html_url": "https://github.com/x/" + t, "draft": d} for t, d in
                                         (("v0.1.0-beta", False), ("v9.0.0", True), ("v8.0.0-beta", False), ("test", False))]).encode())

        def log_message(self, *a):
            pass
    srv = http.server.HTTPServer(("127.0.0.1", 0), Releases)
    threading.Thread(target=srv.serve_forever, daemon=True).start()
    url = "http://127.0.0.1:%d/" % srv.server_port
    os.environ["no_proxy"] = "127.0.0.1"
    assert P.newer_release(url) == ("8.0.0-beta", "https://github.com/x/v8.0.0-beta")
    srv.shutdown()
    srv.server_close()
    assert P.newer_release(url) is None
    P.newer_release = lambda: ("8.0.0-beta", "https://github.com/x/v8.0.0-beta")

    app = P.make_app()
    w = P.App()
    w.show()
    wait(app, lambda: w.disc_state == "ok")
    assert w.play_btn.isEnabled()
    wait(app, lambda: "8.0.0" in w.update_lbl.text())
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
    w.set_pad("cross", "b")                      # Circle had it: one button works one thing
    assert (w.s["pad"]["cross"], w.s["pad"]["circle"], w.pad_btns["cross"].text()) == ("b", "", "B")
    assert w.pad_text("circle") == w.tr_("unbound") and "↑" in w.pad_text("up")
    w.pad_btns["l1"].click()                     # no tomba2-view here, or one without a controller
    w.ask_pad(None)
    w.restore_pad()
    assert w.s["pad"] == P.DEFAULT_PAD
    w.set_disc(j("cut.zip"))
    wait(app, lambda: not w.unpacker and w.disc_state)
    assert (w.status[1], w.s["disc"], w.play_btn.isEnabled()) == ("bad", good, True), (w.status, w.s["disc"], w.disc_state)
    w.set_disc(j("a.zip"))
    assert not w.play_btn.isEnabled()
    wait(app, lambda: not w.unpacker and w.disc_state == "ok")
    assert w.s["disc"] == j(os.path.join("disc", "tomba2.img")) and os.listdir(j("disc")) == ["tomba2.img"]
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

    # the saved-game editor: a made-up save and a made-up MAIN.EXE with four items and two events
    V, base = P.tomba2_save, 0x80010000 - 0x800
    for items, events in ((V.ITEM_TABLE_ES, V.EVENT_TABLE_ES), (V.ITEM_TABLE, V.EVENT_TABLE)):     # the Spanish disc's addresses, then the USA's
        game = bytearray(0xA5000)
        struct.pack_into("<I", game, 0x18, 0x80010000)
        if items == V.ITEM_TABLE:
            struct.pack_into("<4i", game, V.REF_TABLE - base, 0, 0, -1, 0)
        for table, i, kind, name in ((items, 0, 0, b"Ball"), (items, 1, 0, b"Hook"), (items, 88, 1, b"Powder"), (items, 0x17, 2, b"Bag"),
                                     (events, 1, 0, b"Find\nit!"), (events, 2, 0, b"Run!")):
            o, t = table + 12 * i - base, 0x1000 + 32 * i + (table == events) * 0x8000
            game[o] = kind
            struct.pack_into("<I", game, o + 4, base + t)
            game[t:t + len(name)] = name
        names = V.Names(bytes(game))
        assert (names.items, names.events) == ({0: "Ball", 1: "Hook", 88: "Powder"}, {1: "Find it!", 2: "Run!"})
    mc = bytearray(P.CARD_SIZE)
    mc[0x80], mc[0x8A:0x98], mc[V.BLOCK + V.STATE + V.SIZE - 2] = 0x51, b"BASCUSP94454T2", 3
    one = V.Save(mc, 1)
    one.finish()
    assert len(V.saves(mc)) == 1
    before = bytes(mc)
    for i, k in ((0, 1), (88, 5), (1, 1)):
        one.set_item(i, k, names.kinds)
    one.set_event(1, 2)
    assert V.saves(mc) == [] and (one.u8(V.WORN), one.u8(V.OTHERS), one.u8(V.ORDER), one.u8(V.ORDER + 1)) == (2, 1, 1, 0)
    assert (one.get(V.STARTED, "<H"), one.get(V.DONE, "<H")) == (1, 1)
    for i in (0, 1, 88):
        one.set_item(i, 0, names.kinds)
    one.set_event(1, 0)
    one.finish()
    assert bytes(mc) == before
    ed = P.launcher_saves.SaveEditor(w, w.tr_, before, names)
    ed.show()
    ed.write()
    assert ed.result_card is None
    ed.rows[1][2][2].step(3)
    ed.rows[2][1][2].click()
    ed.filter("pow")
    assert [r[1].isHidden() for r in ed.rows[1]] == [True, True, False]
    ed.write()
    new = V.saves(bytearray(ed.result_card))[0]
    assert (new.item(88), new.event(2), new.event(1)) == (3, 1, 0)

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
