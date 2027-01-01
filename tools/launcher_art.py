"""The player's disc as the PC launcher reads it: the ISO9660 files of an image, and the sprites of Tomba! 2's pause menu
(portraits, item icons, pad buttons), decoded in memory from CD/TOMBA2.IMG and CD/TOMBA2.DAT.  Nothing of the game is in
the repo or written to disk; this file only knows where things are.  No Qt, no other module.

  python3 -I tools/launcher_art.py IMAGE OUT.ppm        # a sheet of every sprite, 22 a row, in index order

Where the sprites are (docs/PORT.md "The launcher"): sprite i = the frame number at *(0x80017334 + 4 * i) in MAIN.EXE
(D_80017334); frame k of the bank at the start of TOMBA2.DAT = {s16 parts, s16 offset} at 4 * k, 16-byte parts {u, v, clut,
.., tpage, .., w, h, .., dx, dy} (f_DrawPackedUiSpriteFrame); the pixels are the image archives at 0 and 0x6000 of
TOMBA2.IMG (f_UploadAreaImageArchiveToVram, f_DecompressPackedAreaImage)."""
import os, re, struct, sys

SPRITES = 0x80017334
SPRITES_ES, REF_TABLE_ES = 0x800177E4, 0x8001587C       # the same two in the Spanish disc's (tools/port_vermap.py)
REF_TABLE = 0x800153C8          # D_800153C8: the back references of the packing, {base, rows}
ARCHIVES_ES = (0, 0x6800)
SPRITES_DEMO, REF_TABLE_DEMO = 0x80016564, 0x8009DFA8   # the Japanese demo's (docs/DEMO_JP.md); the archives as in the USA one
ARCHIVES = (0, 0x6000)


def bin_of_cue(path):
    """The first FILE of a .cue (next to it); any other path as is."""
    if not path.lower().endswith(".cue"):
        return path
    with open(path, encoding="utf-8", errors="replace") as f:
        m = re.search(r'^\s*FILE\s+(?:"([^"]+)"|(\S+))', f.read(1 << 16), re.M | re.I)
    if not m:
        raise ValueError("no FILE line in the .cue")
    return os.path.join(os.path.dirname(path), m.group(1) or m.group(2))


class Disc:
    """The files of a disc image (raw 2352-byte or 2048-byte sectors); ValueError when it has no file system."""

    def __init__(self, path):
        self.f = open(bin_of_cue(path), "rb")
        for self.ss, self.uo in ((2352, 24), (2352, 16), (2048, 0)):
            pvd = self.read(16, 2048)
            if pvd[1:6] == b"CD001":
                break
        else:
            self.f.close()
            raise ValueError("no ISO9660 file system")
        self.root = self._dir(*struct.unpack("<I4xI", pvd[158:170]))

    def __enter__(self):
        return self

    def __exit__(self, *_):
        self.f.close()

    def read(self, lba, size, off=0):
        """size bytes from byte off of the file that starts at lba."""
        out, first = b"", off // 2048
        for i in range(first, (off + size + 2047) // 2048):
            self.f.seek((lba + i) * self.ss + self.uo)
            out += self.f.read(2048)
        return out[off - first * 2048:][:size]

    def _dir(self, lba, size):
        d, i, files = self.read(lba, min(size, 1 << 18)), 0, {}
        while i < len(d):
            n = d[i]
            if n == 0:
                i = (i // 2048 + 1) * 2048
                continue
            name = d[i + 33:i + 33 + d[i + 32]].decode("ascii", "replace").split(";")[0].upper()
            files[name] = struct.unpack("<I4xI", d[i + 2:i + 14])
            i += n
        return files

    def file(self, path, size=None, off=0):
        """Bytes of a file ("CD/TOMBA2.IMG"); KeyError when the disc does not have it."""
        files = self.root
        *dirs, name = path.split("/")
        for d in dirs:
            files = self._dir(*files[d])
        lba, full = files[name]
        return self.read(lba, full - off if size is None else max(0, min(size, full - off)), off)


class MenuArt:
    """The pause menu's sprites: sprite(i) = (width, height, RGBA bytes)."""

    def __init__(self, disc, exe):
        self.exe = exe
        self.sprites, ref_table, archives = SPRITES, REF_TABLE, ARCHIVES
        refs0 = struct.pack("<4i", 0, 0, -1, 0)
        if self._exe(REF_TABLE_DEMO, 16) == refs0:
            self.sprites, ref_table = SPRITES_DEMO, REF_TABLE_DEMO
        elif self._exe(REF_TABLE, 16) != refs0:
            self.sprites, ref_table, archives = SPRITES_ES, REF_TABLE_ES, ARCHIVES_ES
        self.bank = disc.file("CD/TOMBA2.DAT", 0x10000)
        self.vram = bytearray(1024 * 512 * 2)
        refs = [struct.unpack("<ii", self._exe(ref_table + 8 * i, 8)) for i in range(8)]
        img = disc.file("CD/TOMBA2.IMG", 0x40000)
        for a in archives:
            pos = a + 0x800
            for i in range(struct.unpack_from("<I", img, a)[0]):
                x, y, w, h, n = struct.unpack_from("<4hI", img, a + 4 + 12 * i)
                if pos + n > len(img):
                    break
                px = self._unpack(img[pos:pos + n], [b + r * w * 2 for b, r in refs])
                pos += n
                for r in range(h):
                    self.vram[((y + r) * 1024 + x) * 2:((y + r) * 1024 + x + w) * 2] = px[r * w * 2:(r + 1) * w * 2]
        if len(self.vram) != 1024 * 512 * 2:
            raise ValueError("unexpected image archive")

    def _exe(self, addr, n):
        off = addr - struct.unpack_from("<I", self.exe, 0x18)[0] + 0x800
        return self.exe[off:off + n]

    @staticmethod
    def _unpack(src, offs):
        out, i = bytearray(), 0
        while i < len(src):
            n, k = src[i] >> 3, src[i] & 7
            i += 1
            if k:
                p = len(out) + offs[k]
                for _ in range(n):
                    out.append(out[p])
                    p += 1
            elif n:
                out += src[i:i + n]
                i += n
            else:
                break
        return out

    def sprite(self, idx, quad=False):
        """quad: the sprite is drawn by f_DrawPackedUiQuadFrame (parts with four corner UVs, mirrored ones too)."""
        ptr = struct.unpack("<I", self._exe(self.sprites + 4 * idx, 4))[0]
        frame = struct.unpack("<h", self._exe(ptr, 2))[0]
        n, off = struct.unpack_from("<hh", self.bank, frame * 4)
        if not 0 < n < 64 or frame < 0 or off < 0:
            raise ValueError("no sprite %d" % idx)
        parts = [struct.unpack_from("<BBHHHHBBxxbb", self.bank, off + 16 * i) for i in range(n)]
        if quad:
            parts = [(p[0], p[1], p[2], (p[3] & 255) - p[0], struct.unpack_from("<H", self.bank, off + 16 * i + 6)[0],
                      (p[5] >> 8) - p[1]) + p[6:] for i, p in enumerate(parts)]
        x0, y0 = min(p[8] for p in parts), min(p[9] for p in parts)
        w, h = max(p[8] + p[6] for p in parts) - x0, max(p[9] + p[7] for p in parts) - y0
        out = bytearray(w * h * 4)
        word = lambda x, y: struct.unpack_from("<H", self.vram, (y * 1024 + x) * 2)[0]
        for u, v, clut, du, tpage, dv, pw, ph, dx, dy in reversed(parts):       # the first part is drawn on top
            px, py, four = (tpage & 15) * 64, (tpage >> 4 & 1) * 256, not tpage >> 7 & 3
            cx, cy = (clut & 63) * 16, clut >> 6 & 511
            for y in range(ph):
                for x in range(pw):
                    tu, tv = (u + (du * x // pw if quad else x)) & 255, py + ((v + (dv * y // ph if quad else y)) & 255)
                    i = word(px + tu // 4, tv) >> tu % 4 * 4 & 15 if four else word(px + tu // 2, tv) >> tu % 2 * 8 & 255
                    c = word(cx + i, cy)
                    if c:
                        o = ((y + dy - y0) * w + x + dx - x0) * 4
                        out[o:o + 4] = bytes(((c >> s & 31) * 255 // 31 for s in (0, 5, 10))) + b"\xff"
        return w, h, bytes(out)


def main():
    with Disc(sys.argv[1]) as d:
        art = MenuArt(d, d.file("MAIN.EXE"))
    W, C = 22, 72
    rows = 16
    sheet = bytearray(b"\x3c\x3c\x46" * (W * C * rows * C))
    for i in range(W * rows):
        try:
            w, h, px = art.sprite(i)
        except (ValueError, struct.error, IndexError):
            continue
        for y in range(min(h, C)):
            for x in range(min(w, C)):
                if px[(y * w + x) * 4 + 3]:
                    o = ((i // W * C + y) * W * C + i % W * C + x) * 3
                    sheet[o:o + 3] = px[(y * w + x) * 4:(y * w + x) * 4 + 3]
    with open(sys.argv[2], "wb") as f:
        f.write(b"P6 %d %d 255\n" % (W * C, rows * C) + sheet)


if __name__ == "__main__":
    main()
