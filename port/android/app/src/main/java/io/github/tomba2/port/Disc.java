package io.github.tomba2.port;

import android.graphics.Bitmap;

import java.io.IOException;
import java.nio.ByteBuffer;
import java.nio.ByteOrder;
import java.nio.channels.FileChannel;
import java.nio.charset.StandardCharsets;
import java.security.MessageDigest;
import java.util.Arrays;
import java.util.HashMap;
import java.util.Locale;
import java.util.Map;
import java.util.regex.Matcher;
import java.util.regex.Pattern;

/** The player's disc image as the launcher reads it (tools/launcher_art.py in Java): its ISO9660 files, whether it is the
 *  game the port runs, and the sprites of Tomba! 2's pause menu, decoded in memory. */
final class Disc {
    static final String MAIN_SHA1 = "f41c4065788e8c838cbd8b22f0fff6d4bc7de49a";    // MAIN.EXE of SCUS-94454
    static final String MAIN_SHA1_ES = "410bd51f07893370bcf4aa7fdc2412afa38ca96a"; // MAIN.EXE of SCES-02687
    static final String MAIN_SHA1_DEMO = "3bf5521e1aaaee93811ba19a7ccfeed1d7b04e6d"; // MAIN.EXE of the Japanese demo, whose SYSTEM.CNF names no serial
    static final String USA = "SCUS-94454", ES = "SCES-02687", DEMO = "PAPX-90096"; // what the port runs
    /** the game of a serial, for the messages */
    static String name(String serial) { return serial.equals(ES) ? "Tombi! 2 España" : serial.equals(DEMO) ? "Tomba! The Wild Adventures, demo" : serial.equals(USA) ? "Tomba! 2 USA" : ""; }
    static final int OK = 0, ISO = 1, OTHER = 2, MODIFIED = 3, NOT_DISC = 4, PATCHED = 5;

    static final class Info {
        int state = NOT_DISC;
        String detail = "";
        final Map<String, Bitmap> art = new HashMap<>();
        boolean good() { return state == OK || state == ISO || state == PATCHED; }
    }

    // ---- compressed images (port/tools/unpack/unpack.c)
    static native String nativeUnpack(int fd, String to, boolean chd);
    static native void nativeCancel(boolean on);
    static native int nativePercent();
    private static boolean loaded;
    /** the image inside a .7z, or a .chd, written to `to` as a plain one; "" or the reason (unpack.c) */
    static String unpack(int fd, String to, boolean chd) {
        if (!loaded) { System.loadLibrary("disc"); loaded = true; }
        nativeCancel(false);
        return nativeUnpack(fd, to, chd);
    }
    static void cancelUnpack() { if (loaded) nativeCancel(true); }

    private final FileChannel f;
    private int ss, uo;
    private final Map<String, int[]> root;

    private Disc(FileChannel f) throws IOException {
        this.f = f;
        int[][] kinds = {{2352, 24}, {2352, 16}, {2048, 0}};
        byte[] pvd = null;
        for (int[] k : kinds) {
            ss = k[0]; uo = k[1];
            pvd = read(16, 0, 2048);
            if (pvd.length == 2048 && new String(pvd, 1, 5, StandardCharsets.US_ASCII).equals("CD001")) break;
            pvd = null;
        }
        if (pvd == null) throw new IOException("no ISO9660 file system");
        root = dir(i32(pvd, 158), i32(pvd, 166));
    }

    static int i32(byte[] b, int o) { return b[o] & 255 | (b[o + 1] & 255) << 8 | (b[o + 2] & 255) << 16 | b[o + 3] << 24; }
    static int u16(byte[] b, int o) { return b[o] & 255 | (b[o + 1] & 255) << 8; }

    private byte[] read(int lba, int off, int size) throws IOException {
        byte[] out = new byte[size];
        int done = 0;
        while (done < size) {
            int s = (off + done) / 2048, in = (off + done) % 2048, n = Math.min(2048 - in, size - done);
            ByteBuffer b = ByteBuffer.wrap(out, done, n);
            long at = (long) (lba + s) * ss + uo + in;
            while (b.hasRemaining()) {
                int k = f.read(b, at + b.position() - done);
                if (k <= 0) return Arrays.copyOf(out, b.position());
            }
            done += n;
        }
        return out;
    }

    private Map<String, int[]> dir(int lba, int size) throws IOException {
        byte[] d = read(lba, 0, Math.min(size, 1 << 18));
        Map<String, int[]> m = new HashMap<>();
        for (int i = 0; i + 33 < d.length; ) {
            int n = d[i] & 255;
            if (n == 0) { i = (i / 2048 + 1) * 2048; continue; }
            if (i + n > d.length) break;
            String nm = new String(d, i + 33, d[i + 32] & 255, StandardCharsets.US_ASCII);
            m.put(nm.split(";", 2)[0].toUpperCase(Locale.ROOT), new int[]{i32(d, i + 2), i32(d, i + 10)});
            i += n;
        }
        return m;
    }

    private byte[] file(String path, int max) throws IOException {
        Map<String, int[]> files = root;
        String[] p = path.split("/");
        for (int i = 0; i < p.length; i++) {
            int[] e = files.get(p[i]);
            if (e == null) throw new IOException("no " + path);
            if (i == p.length - 1) return read(e[0], 0, Math.min(e[1], max));
            files = dir(e[0], e[1]);
        }
        throw new IOException(path);
    }

    private static final int REF_TABLE = 0x800153C8, REF_TABLE_DEMO = 0x8009DFA8;
    private static boolean refs(byte[] exe, int addr) {
        int o = addr - i32(exe, 0x18) + 0x800;
        return i32(exe, o) == 0 && i32(exe, o + 4) == 0 && i32(exe, o + 8) == -1 && i32(exe, o + 12) == 0;
    }
    /** whether this MAIN.EXE is the Japanese demo's (the same table, elsewhere) */
    static boolean demo(byte[] exe) { return refs(exe, REF_TABLE_DEMO); }
    /** whether this MAIN.EXE is the Spanish one: the packing's table of back references {0, 0}, {-1, 0} is elsewhere in it */
    static boolean spanish(byte[] exe) { return !demo(exe) && !refs(exe, REF_TABLE); }
    static byte[] mainExe(FileChannel ch) throws IOException { return new Disc(ch).file("MAIN.EXE", 8 << 20); }

    /** what the image is; the sprites only when it is the port's game */
    static Info identify(FileChannel ch) {
        Info r = new Info();
        try {
            Disc d = new Disc(ch);
            if (!d.root.containsKey("SYSTEM.CNF")) { r.detail = "no SYSTEM.CNF"; return r; }
            Matcher m = Pattern.compile("([A-Z]{4})[_-](\\d{3})\\.?(\\d{2})").matcher(new String(d.file("SYSTEM.CNF", 4096), StandardCharsets.US_ASCII).toUpperCase(Locale.ROOT));
            r.detail = m.find() ? m.group(1) + "-" + m.group(2) + m.group(3) : "?";
            byte[] exe = d.root.containsKey("MAIN.EXE") ? d.file("MAIN.EXE", 8 << 20) : new byte[0];
            StringBuilder h = new StringBuilder();
            for (byte b : MessageDigest.getInstance("SHA-1").digest(exe)) h.append(String.format(Locale.ROOT, "%02x", b & 255));
            if (h.toString().equals(MAIN_SHA1_DEMO)) r.detail = DEMO;
            boolean es = r.detail.equals(ES), demo = r.detail.equals(DEMO);
            if (!es && !demo && !r.detail.equals(USA)) { r.state = OTHER; return r; }
            boolean edited = !h.toString().equals(demo ? MAIN_SHA1_DEMO : es ? MAIN_SHA1_ES : MAIN_SHA1);
            // edited with a tool such as Tomba2Edit: same size and load address; the port compares it routine by routine
            if (edited && (es || demo || !(exe.length == 716800 && i32(exe, 0x18) == 0x80010000 && i32(exe, 0x1C) == 716800 - 0x800))) { r.state = MODIFIED; return r; }
            r.state = edited ? PATCHED : d.ss == 2352 ? OK : ISO;
            try { new Art(d, exe).all(r.art); } catch (Exception e) { r.art.clear(); }    // only decoration
        } catch (Exception e) {
            r.detail = String.valueOf(e.getMessage());
        }
        return r;
    }

    /** the pause menu's sprites; where they are: tools/launcher_art.py */
    private static final class Art {
        private final byte[] exe, bank;
        private final byte[] vram = new byte[1024 * 512 * 2];
        private final int base, sprites;

        Art(Disc d, byte[] exe) throws IOException {
            this.exe = exe;
            base = i32(exe, 0x18) - 0x800;
            boolean es = spanish(exe), demo = demo(exe);
            int refs = (demo ? REF_TABLE_DEMO : es ? 0x8001587C : REF_TABLE) - base;
            sprites = demo ? 0x80016564 : es ? 0x800177E4 : 0x80017334;
            bank = d.file("CD/TOMBA2.DAT", 0x10000);
            int[] back = new int[8], rows = new int[8];
            for (int i = 0; i < 8; i++) { back[i] = i32(exe, refs + 8 * i); rows[i] = i32(exe, refs + 8 * i + 4); }
            byte[] img = d.file("CD/TOMBA2.IMG", 0x40000);
            for (int a : new int[]{0, es ? 0x6800 : 0x6000}) {
                int pos = a + 0x800, n = i32(img, a);
                for (int i = 0; i < n; i++) {
                    int e = a + 4 + 12 * i, x = u16(img, e), y = u16(img, e + 2), w = u16(img, e + 4), h = u16(img, e + 6), len = i32(img, e + 8);
                    if (pos + len > img.length) break;
                    byte[] px = unpack(img, pos, len, back, rows, w * 2, w * h * 2);
                    pos += len;
                    for (int r = 0; r < h; r++) System.arraycopy(px, r * w * 2, vram, ((y + r) * 1024 + x) * 2, w * 2);
                }
            }
        }

        private static byte[] unpack(byte[] s, int i, int len, int[] back, int[] rows, int stride, int size) {
            byte[] out = new byte[size + 64];
            int o = 0, end = i + len;
            while (i < end) {
                int n = (s[i] & 255) >> 3, k = s[i] & 7;
                i++;
                if (k != 0) { int p = o + back[k] + rows[k] * stride; while (n-- > 0) out[o++] = out[p++]; }
                else if (n != 0) { System.arraycopy(s, i, out, o, n); o += n; i += n; }
                else break;
            }
            return out;
        }

        void all(Map<String, Bitmap> m) {
            m.put("portrait", sprite(0x4D, true));
            m.put("icon", sprite(0x139, false));
            m.put("circle", sprite(0x74, false));
            m.put("cross", sprite(0x75, false));
            m.put("triangle", sprite(0x76, false));
            m.put("square", sprite(0x77, false));
        }

        private int word(int x, int y) { return u16(vram, (y * 1024 + x) * 2); }

        private Bitmap sprite(int idx, boolean quad) {
            int frame = u16(exe, i32(exe, sprites - base + 4 * idx) - base), n = u16(bank, frame * 4), off = u16(bank, frame * 4 + 2);
            int x0 = 999, y0 = 999, x1 = -999, y1 = -999;
            for (int i = 0; i < n; i++) {
                int q = off + 16 * i, dx = bank[q + 14], dy = bank[q + 15];
                x0 = Math.min(x0, dx); y0 = Math.min(y0, dy);
                x1 = Math.max(x1, dx + (bank[q + 10] & 255)); y1 = Math.max(y1, dy + (bank[q + 11] & 255));
            }
            Bitmap out = Bitmap.createBitmap(x1 - x0, y1 - y0, Bitmap.Config.ARGB_8888);
            for (int i = n - 1; i >= 0; i--) {                       // the first part is drawn on top
                int q = off + 16 * i, u = bank[q] & 255, v = bank[q + 1] & 255, clut = u16(bank, q + 2), tpage = u16(bank, q + 6);
                int du = quad ? (bank[q + 4] & 255) - u : 0, dv = quad ? (bank[q + 9] & 255) - v : 0;
                int pw = bank[q + 10] & 255, ph = bank[q + 11] & 255, dx = bank[q + 14] - x0, dy = bank[q + 15] - y0;
                int px = (tpage & 15) * 64, py = (tpage >> 4 & 1) * 256, cx = (clut & 63) * 16, cy = clut >> 6 & 511;
                boolean four = (tpage >> 7 & 3) == 0;
                for (int y = 0; y < ph; y++) for (int x = 0; x < pw; x++) {
                    int tu = u + (quad ? (int) Math.floor((double) (du * x) / pw) : x) & 255, tv = py + (v + (quad ? Math.floorDiv(dv * y, ph) : y) & 255);
                    int k = four ? word(px + tu / 4, tv) >> tu % 4 * 4 & 15 : word(px + tu / 2, tv) >> tu % 2 * 8 & 255, c = word(cx + k, cy);
                    if (c != 0) out.setPixel(x + dx, y + dy, 0xff000000 | (c & 31) * 255 / 31 << 16 | (c >> 5 & 31) * 255 / 31 << 8 | (c >> 10 & 31) * 255 / 31);
                }
            }
            return out;
        }
    }
}
