package io.github.tomba2.port;

import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.util.ArrayList;
import java.util.Collections;
import java.util.HashMap;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Locale;
import java.util.Map;
import java.util.regex.Matcher;
import java.util.regex.Pattern;

/** RetroArch's shader presets for the launcher: the Java copy of tools/shader_presets.py (docs/PORT.md 0.2.7), adapted from
 *  Tombi-Decomp's (MIT, same author).  The packs are libretro's and Hari's (GPL): the player downloads them from the launcher
 *  into filesDir/shaders/glsl, and the game gets --shader PRESET --shader-params "NAME=VALUE;...".
 *  A choice is "" (none), "cur:<id>" (a pick) or a path inside the pack. */
final class Shaders {
    static final String PACK_URL = "https://buildbot.libretro.com/assets/frontend/shaders_glsl.zip";

    /** Hari's pack and what it uses of libretro's slang shaders (the same lists as tools/shader_presets.py) */
    static final String HARI_URL = "https://github.com/Hari-82/Hari-1080p-Shaders-Pack/releases/download/v2.14/hari-1080p-v2.14.zip";
    static final String[] HARI_KEEP = {"hari/01 - Standard/", "hari/02 - NTSC/", "hari/03 - Edge Smoothing/",
        "hari/05 - Upscaled Internal Resolution/", "hari/07 - Glass/", "hari/base/1-standard/", "hari/base/2-ntsc/",
        "hari/base/3-edge-smoothing/", "hari/base/5-upscaled-internal/", "hari/base/shaders/"};
    static final String SLANG_URL = "https://raw.githubusercontent.com/libretro/slang-shaders/3f4b8a3570d77de3f954effe053f62e855350885/";
    static final String[] SLANG_FILES = {
        "anti-aliasing/shaders/smaa/AreaTex.png",
        "anti-aliasing/shaders/smaa/SMAA.hlsl",
        "anti-aliasing/shaders/smaa/SearchTex.png",
        "anti-aliasing/shaders/smaa/smaa-pass0.slang",
        "anti-aliasing/shaders/smaa/smaa-pass1.slang",
        "anti-aliasing/shaders/smaa/smaa-pass2.slang",
        "crt/shaders/guest/advanced/afterglow0.slang",
        "crt/shaders/guest/advanced/avg-lum-ntsc.slang",
        "crt/shaders/guest/advanced/avg-lum.slang",
        "crt/shaders/guest/advanced/bloom_horizontal.slang",
        "crt/shaders/guest/advanced/bloom_vertical.slang",
        "crt/shaders/guest/advanced/crt-guest-advanced-ntsc-pass1.slang",
        "crt/shaders/guest/advanced/crt-guest-advanced-ntsc-pass2.slang",
        "crt/shaders/guest/advanced/crt-guest-advanced.slang",
        "crt/shaders/guest/advanced/custom-fast-sharpen.slang",
        "crt/shaders/guest/advanced/deconvergence-ntsc.slang",
        "crt/shaders/guest/advanced/deconvergence.slang",
        "crt/shaders/guest/advanced/gaussian_horizontal.slang",
        "crt/shaders/guest/advanced/gaussian_vertical.slang",
        "crt/shaders/guest/advanced/linearize-ntsc.slang",
        "crt/shaders/guest/advanced/linearize.slang",
        "crt/shaders/guest/advanced/lut/nec-lut.png",
        "crt/shaders/guest/advanced/lut/ntsc-lut.png",
        "crt/shaders/guest/advanced/ntsc/ntsc-pass1.slang",
        "crt/shaders/guest/advanced/ntsc/ntsc-pass2.slang",
        "crt/shaders/guest/advanced/ntsc/ntsc-pass3.slang",
        "crt/shaders/guest/advanced/pre-shaders-afterglow.slang",
        "crt/shaders/guest/advanced/stock.slang",
        "crt/shaders/guest/hd/bloom_horizontal.slang",
        "crt/shaders/guest/hd/gaussian_horizontal.slang",
        "edge-smoothing/scalefx/shaders/scalefx-pass0.slang",
        "edge-smoothing/scalefx/shaders/scalefx-pass1.slang",
        "edge-smoothing/scalefx/shaders/scalefx-pass2.slang",
        "edge-smoothing/scalefx/shaders/scalefx-pass3.slang",
        "edge-smoothing/scalefx/shaders/scalefx-pass4.slang",
        "edge-smoothing/xbr/shaders/support/b-spline-x.slang",
        "edge-smoothing/xbr/shaders/support/b-spline-y.slang",
        "edge-smoothing/xbr/shaders/support/delinearize.slang",
        "edge-smoothing/xbr/shaders/support/linearize.slang",
        "edge-smoothing/xbr/shaders/xbr-lv2-multipass/xbr-lv2-pass0.slang",
        "edge-smoothing/xbr/shaders/xbr-lv2-multipass/xbr-lv2-pass1.slang",
        "include/colorspace-tools.h",
        "include/img/col_tools.h",
        "include/img/helper_macros.h",
        "include/img/param_floats.h",
        "include/img/white_point.h",
        "misc/shaders/glass.slang",
        "misc/shaders/grade.slang",
        "reshade/shaders/LUT/32.png",
        "reshade/shaders/LUT/64.png",
        "stock.slang",
    };
    static final String HARI_CHECK = "hari/01 - Standard/Aperture Grill/010 - Preset - A - Aperture Grill.slangp";   // (there: installed)

    /** the same list as tools/shader_presets.py CURATED; the texts are Text's shd.<id> */
    static final class Pick {
        final String id, name, preset;
        Pick(String id, String name, String preset) { this.id = id; this.name = name; this.preset = preset; }
    }
    static final Pick[] CURATED = {
        new Pick("pixel_aa", "pixel_aa_fast", "pixel-art-scaling/pixel_aa_fast.glslp"),
        new Pick("bandlimit", "bandlimit-pixel", "interpolation/bandlimit-pixel.glslp"),
        new Pick("crt_1tap", "crt-1tap", "crt/crt-1tap.glslp"),
        new Pick("zfast", "zfast-crt", "crt/zfast_crt_geo_svideo.glslp"),
        new Pick("blurpi", "crt-blurPi", "crt/crt-blurPi.glslp"),
        new Pick("consumer", "crt-consumer", "crt/crt-consumer.glslp"),
        new Pick("royale", "crt-royale", "crt/crt-royale.glslp"),
        new Pick("royale_pal", "crt-royale PAL", "crt/crt-royale-pal-r57shell.glslp"),
        new Pick("hari_ag", "Hari: Aperture Grille", HARI_CHECK),
        new Pick("hari_slot", "Hari: Slot Mask", "hari/01 - Standard/Slot Mask/010 - Preset - A - Slot Mask.slangp"),
        new Pick("hari_ntsc", "Hari: NTSC", "hari/02 - NTSC/Aperture Grill/011 - Preset - A - NTSC - Aperture Grille - Composite.slangp"),
        new Pick("hari_4x", "Hari: 4x", "hari/05 - Upscaled Internal Resolution/Playstation - 1080p - Slot Mask - No Scanlines - A.slangp"),
    };
    static Pick pick(String choice) {
        if (choice == null || !choice.startsWith("cur:")) return null;
        for (Pick c : CURATED) if (c.id.equals(choice.substring(4))) return c;
        return null;
    }

    final File app;
    Shaders(File filesDir) { app = filesDir; }
    File packDir() { return new File(new File(app, "shaders"), "glsl"); }
    boolean ready() { return new File(packDir(), "crt/crt-1tap.glslp").isFile(); }


    interface Progress { void at(long done, long total, boolean unpacking); }

    /** Download the pack and unpack it into packDir() (replacing an older one).  Blocking: call it on a thread. */
    void download(Progress pr) throws IOException {
        File base = new File(app, "shaders"), zip = new File(base, "pack.zip.tmp"), nw = new File(base, "glsl.new");
        base.mkdirs();
        java.net.HttpURLConnection h = (java.net.HttpURLConnection) new java.net.URL(PACK_URL).openConnection();
        h.setConnectTimeout(15000); h.setReadTimeout(60000);
        h.setRequestProperty("User-Agent", "tomba2-port-launcher");
        try {
            if (h.getResponseCode() != 200) throw new IOException("HTTP " + h.getResponseCode());
            long total = h.getContentLength(), got = 0;
            InputStream in = h.getInputStream();
            OutputStream out = new FileOutputStream(zip);
            try {
                byte[] buf = new byte[65536]; int n;
                while ((n = in.read(buf)) > 0) { out.write(buf, 0, n); got += n; if (pr != null) pr.at(got, total, false); }
            } finally { out.close(); in.close(); }
            if (total > 0 && got != total) throw new IOException("short download: " + got + " / " + total);
        } finally { h.disconnect(); }
        try {
            deleteTree(nw);
            if (pr != null) pr.at(0, 0, true);
            java.util.zip.ZipInputStream z = new java.util.zip.ZipInputStream(new java.io.BufferedInputStream(new FileInputStream(zip)));
            try {
                java.util.zip.ZipEntry e;
                byte[] buf = new byte[65536];
                String root = nw.getCanonicalPath() + File.separator;
                while ((e = z.getNextEntry()) != null) {
                    String name = e.getName().replace('\\', '/');
                    if (name.startsWith("/") || ("/" + name + "/").contains("/../")) continue;   // (stays inside nw/)
                    File f = new File(nw, name);
                    if (!f.getCanonicalPath().startsWith(root)) continue;
                    if (e.isDirectory()) { f.mkdirs(); continue; }
                    f.getParentFile().mkdirs();
                    OutputStream out = new FileOutputStream(f);
                    try { int n; while ((n = z.read(buf)) > 0) out.write(buf, 0, n); } finally { out.close(); }
                }
            } finally { z.close(); }
            if (!new File(nw, "crt/crt-1tap.glslp").isFile()) throw new IOException("the pack has no crt/crt-1tap.glslp");
            for (String d : new String[]{"shaders_slang", "hari"}) {   // (Hari's presets, downloaded apart, stay)
                File have = new File(packDir(), d), to = new File(nw, d);
                if (have.isDirectory() && !to.exists() && !have.renameTo(to)) throw new IOException("cannot move " + have);
            }
            deleteTree(packDir());
            if (!nw.renameTo(packDir())) throw new IOException("cannot move " + nw);
        } finally { zip.delete(); deleteTree(nw); }
    }
    static byte[] get(String url) throws IOException {
        java.net.HttpURLConnection h = (java.net.HttpURLConnection) new java.net.URL(url).openConnection();
        h.setConnectTimeout(15000); h.setReadTimeout(60000);
        h.setRequestProperty("User-Agent", "tomba2-port-launcher");
        try {
            if (h.getResponseCode() != 200) throw new IOException("HTTP " + h.getResponseCode() + ": " + url);
            long total = h.getContentLength();
            java.io.ByteArrayOutputStream bo = new java.io.ByteArrayOutputStream();
            InputStream in = h.getInputStream();
            try { byte[] buf = new byte[65536]; int n; while ((n = in.read(buf)) > 0) bo.write(buf, 0, n); } finally { in.close(); }
            if (total > 0 && bo.size() != total) throw new IOException("short download: " + bo.size() + " / " + total);
            return bo.toByteArray();
        } finally { h.disconnect(); }
    }
    static void write(File f, byte[] data) throws IOException {
        f.getParentFile().mkdirs();
        OutputStream out = new FileOutputStream(f);
        try { out.write(data); } finally { out.close(); }
    }
    /** a preset names a file that is not there (four presets of Hari's v2.14 #reference a missing .params) */
    static boolean missingFiles(File path, int depth) {
        String txt;
        try { txt = read(path); } catch (IOException e) { return true; }
        if (depth > 8) return true;
        for (String line : txt.split("\r?\n")) {
            Matcher m = REF.matcher(line.trim());
            if (m.find() && missingFiles(norm(new File(path.getParentFile(), m.group(1))), depth + 1)) return true;
        }
        return false;
    }
    static void dropBroken(File d) {
        File[] l = d.listFiles();
        if (l != null) for (File f : l) {
            if (f.isDirectory()) dropBroken(f);
            else if (f.getName().endsWith(".slangp") && missingFiles(f, 0)) f.delete();
        }
    }
    /** Hari's 1080p presets into packDir()/hari and their shaders into packDir()/shaders_slang (replacing older ones;
     *  nothing changes when it fails).  The progress counts files.  Blocking: call it on a thread. */
    void downloadHari(final Progress pr) throws IOException {
        final File nw = new File(new File(app, "shaders"), "hari.new");
        final int total = SLANG_FILES.length + 1;
        deleteTree(nw);
        nw.mkdirs();
        try {
            java.util.zip.ZipInputStream z = new java.util.zip.ZipInputStream(new java.io.ByteArrayInputStream(get(HARI_URL)));
            try {
                java.util.zip.ZipEntry e;
                byte[] buf = new byte[65536];
                while ((e = z.getNextEntry()) != null) {
                    String name = e.getName().replace('\\', '/');
                    boolean keep = false;
                    for (String k : HARI_KEEP) if (name.startsWith(k)) keep = true;
                    if (!keep || e.isDirectory() || ("/" + name + "/").contains("/../")) continue;   // (stays inside nw/)
                    java.io.ByteArrayOutputStream bo = new java.io.ByteArrayOutputStream();
                    int n; while ((n = z.read(buf)) > 0) bo.write(buf, 0, n);
                    write(new File(nw, name), bo.toByteArray());
                }
            } finally { z.close(); }
            if (pr != null) pr.at(1, total, false);
            final java.util.concurrent.atomic.AtomicInteger done = new java.util.concurrent.atomic.AtomicInteger(1);
            java.util.concurrent.ExecutorService ex = java.util.concurrent.Executors.newFixedThreadPool(6);
            try {
                List<java.util.concurrent.Future<Void>> l = new ArrayList<>();
                for (final String f : SLANG_FILES) l.add(ex.submit(new java.util.concurrent.Callable<Void>() { public Void call() throws IOException {
                    write(new File(new File(nw, "shaders_slang"), f), get(SLANG_URL + f));
                    int n = done.incrementAndGet();
                    if (pr != null) pr.at(n, total, false);
                    return null;
                } }));
                for (java.util.concurrent.Future<Void> f : l) f.get();
            } catch (java.util.concurrent.ExecutionException e) { throw new IOException(String.valueOf(e.getCause()));
            } catch (InterruptedException e) { throw new IOException("interrupted");
            } finally {
                ex.shutdownNow();
                try { ex.awaitTermination(90, java.util.concurrent.TimeUnit.SECONDS); } catch (InterruptedException ignored) { }
            }
            dropBroken(new File(nw, "hari"));
            if (!new File(nw, HARI_CHECK).isFile()) throw new IOException("the pack has not the expected presets");
            for (String d : new String[]{"shaders_slang", "hari"}) {
                File to = new File(packDir(), d);
                deleteTree(to);
                if (!new File(nw, d).renameTo(to)) throw new IOException("cannot move " + d);
            }
        } finally { deleteTree(nw); }
    }
    static void deleteTree(File f) {
        File[] l = f.listFiles();
        if (l != null) for (File c : l) deleteTree(c);
        f.delete();
    }

    static boolean isPreset(String n) { return n.endsWith(".glslp") || n.endsWith(".slangp"); }
    /** (the parts Hari's presets are made of, not presets to choose) */
    static boolean isParts(File d) { return d.getName().equals("base") && d.getParentFile().getName().equals("hari"); }

    /** every preset, relative to the pack (with /), sorted */
    List<String> all() {
        List<String> out = new ArrayList<>();
        walk(packDir(), "", out);
        Collections.sort(out, String.CASE_INSENSITIVE_ORDER);
        return out;
    }
    static void walk(File d, String rel, List<String> out) {
        File[] l = d.listFiles();
        if (l == null) return;
        for (File f : l) {
            if (f.isDirectory()) { if (!isParts(f)) walk(f, rel + f.getName() + "/", out); }
            else if (isPreset(f.getName())) out.add(rel + f.getName());
        }
    }

    /** the preset of a choice, null: none, or not there */
    File file(String choice) {
        if (choice == null || choice.isEmpty()) return null;
        Pick c = pick(choice);
        if (c == null && choice.startsWith("cur:")) return null;
        File f = new File(packDir(), c != null ? c.preset : choice);
        return f.isFile() ? f : null;
    }
    static String name(String choice) {
        Pick c = pick(choice);
        return c != null ? c.name : isPreset(choice) ? choice.substring(0, choice.lastIndexOf('.')) : choice;
    }

    // ---- the preset files (.glslp / .slangp): key = value, #reference first ----
    static final Pattern REF = Pattern.compile("^#reference\\s+\"([^\"]+)\"");
    static final Pattern SHADER_N = Pattern.compile("shader\\d+");
    static Map<String, String> readPreset(File path, int depth) {
        Map<String, String> kv = new LinkedHashMap<>();
        java.util.Set<String> own = new java.util.HashSet<>();   // (twice in one file: the first one counts, as in RetroArch)
        String txt;
        try { txt = read(path); } catch (IOException e) { return kv; }
        File base = path.getParentFile();
        for (String line : txt.split("\r?\n")) {
            String s = line.trim();
            Matcher m = REF.matcher(s);
            if (m.find()) { if (depth < 8) kv.putAll(readPreset(norm(new File(base, m.group(1))), depth + 1)); continue; }
            if (s.isEmpty() || s.startsWith("#") || s.indexOf('=') < 0) continue;
            String k = s.substring(0, s.indexOf('=')).trim(), v = s.substring(s.indexOf('=') + 1).trim();
            if (!own.add(k)) continue;
            if (v.startsWith("\"")) { v = v.substring(1); int q = v.indexOf('"'); if (q >= 0) v = v.substring(0, q); }
            else { int h = v.indexOf('#'); if (h >= 0) v = v.substring(0, h).trim(); }
            if (SHADER_N.matcher(k).matches()) v = norm(new File(base, v)).getPath();
            kv.put(k, v);
        }
        if (depth == 0) {   // the LUT files: relative to this file
            String tx = kv.get("textures");
            if (tx != null) for (String t : tx.split(";"))
                if (!t.isEmpty() && kv.containsKey(t) && !new File(kv.get(t)).isAbsolute()) kv.put(t, norm(new File(base, kv.get(t))).getPath());
        }
        return kv;
    }
    static File norm(File f) {
        try { return f.getCanonicalFile(); } catch (IOException e) { return f.getAbsoluteFile(); }
    }
    static String read(File f) throws IOException {
        InputStream in = new FileInputStream(f);
        try {
            java.io.ByteArrayOutputStream bo = new java.io.ByteArrayOutputStream();
            byte[] buf = new byte[16384]; int n;
            while ((n = in.read(buf)) > 0) bo.write(buf, 0, n);
            return bo.toString("UTF-8");
        } finally { in.close(); }
    }
    static final Pattern INCLUDE = Pattern.compile("^[ \\t]*#include[ \\t]+\"([^\"]+)\".*$", Pattern.MULTILINE);
    /** a shader's text, a slang one with its #include files in place ("" when it cannot be read) */
    static String readShader(File f, int depth) {
        String src;
        try { src = read(f); } catch (IOException e) { return ""; }
        String n = f.getName();
        if (depth > 8 || !(n.endsWith(".slang") || n.endsWith(".h") || n.endsWith(".inc"))) return src;
        Matcher m = INCLUDE.matcher(src);
        StringBuilder b = new StringBuilder();
        int at = 0;
        while (m.find()) {
            b.append(src, at, m.start()).append(readShader(norm(new File(f.getParentFile(), m.group(1))), depth + 1));
            at = m.end();
        }
        return b.append(src, at, src.length()).toString();
    }
    static int count(Map<String, String> kv) {
        try { return Integer.parseInt(kv.containsKey("shaders") ? kv.get("shaders").trim() : "0"); } catch (NumberFormatException e) { return 0; }
    }

    /** a parameter: #pragma parameter NAME "LABEL" DEFAULT MIN MAX [STEP] */
    static final class Param {
        final String name, label; final double dflt, min, max, step;
        Param(String n, String l, double d, double lo, double hi, double s) { name = n; label = l; dflt = d; min = lo; max = hi; step = s; }
    }
    static final Pattern PRAGMA = Pattern.compile("^\\s*#pragma\\s+parameter\\s+(\\S+)\\s+\"([^\"]*)\"\\s+([-\\d.eE+]+)\\s+([-\\d.eE+]+)\\s+([-\\d.eE+]+)(?:[ \\t]+([-\\d.eE+]+))?", Pattern.MULTILINE);
    final Map<String, List<Param>> paramCache = new HashMap<>();

    /** the parameters of a choice (the first definition of a name wins; the defaults are the preset's own values) */
    List<Param> params(String choice) {
        List<Param> cached = paramCache.get(choice);
        if (cached != null) return cached;
        List<Param> out = new ArrayList<>();
        File p = file(choice);
        Map<String, String> kv = p == null ? new HashMap<String, String>() : readPreset(p, 0);
        java.util.Set<String> seen = new java.util.HashSet<>();
        for (int i = 0, n = count(kv); i < n; i++) {
            if (kv.get("shader" + i) == null) continue;
            Matcher m = PRAGMA.matcher(readShader(new File(kv.get("shader" + i)), 0));
            while (m.find()) {
                if (!seen.add(m.group(1))) continue;
                try {
                    double d = Double.parseDouble(m.group(3)), lo = Double.parseDouble(m.group(4)), hi = Double.parseDouble(m.group(5));
                    double st = m.group(6) != null ? Double.parseDouble(m.group(6)) : (hi - lo) / 100;
                    if (st <= 0) st = 1;
                    if (m.group(1).startsWith("bogus")) hi = lo;            // guest.r's headings
                    try { if (kv.containsKey(m.group(1))) d = Double.parseDouble(kv.get(m.group(1))); } catch (NumberFormatException ignored) { }
                    out.add(new Param(m.group(1), m.group(2).trim(), d, lo, hi, st));
                } catch (NumberFormatException ignored) { }
            }
        }
        paramCache.put(choice, out);
        return out;
    }

    /** the player's own values of a choice: "NAME=VALUE;..." */
    static Map<String, Double> parseUser(String s) {
        Map<String, Double> m = new LinkedHashMap<>();
        if (s == null) return m;
        for (String kv : s.split(";")) {
            int e = kv.indexOf('=');
            if (e <= 0) continue;
            try { m.put(kv.substring(0, e), Double.parseDouble(kv.substring(e + 1))); } catch (NumberFormatException ignored) { }
        }
        return m;
    }
    static String formatUser(Map<String, Double> m) {
        StringBuilder sb = new StringBuilder();
        for (Map.Entry<String, Double> e : m.entrySet()) { if (sb.length() > 0) sb.append(';'); sb.append(e.getKey()).append('=').append(num(e.getValue())); }
        return sb.toString();
    }
    /** a number as %g would write it (no trailing zeros) */
    static String num(double v) {
        if (Math.abs(v) < 1e-9) return "0";
        String s = String.format(Locale.ROOT, "%.4f", v);
        s = s.replaceAll("0+$", "");
        return s.endsWith(".") ? s.substring(0, s.length() - 1) : s;
    }

    /** the game's arguments for a choice: nothing when it is none or its file is not there */
    void args(String choice, String user, List<String> a) {
        File p = file(choice);
        if (p == null) return;
        a.add("--shader"); a.add(p.getAbsolutePath());
        if (user != null && !user.isEmpty()) { a.add("--shader-params"); a.add(user); }
    }
}
