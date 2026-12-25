"""RetroArch shader presets for the PC launcher (docs/PORT.md 0.2.7); adapted from Tombi-Decomp's tools/shader_presets.py
(MIT, same author).

The game's window draws through libretro's presets (tomba2-view --shader PRESET --shader-params "NAME=VALUE;...").  They
come from libretro's own pack, which the player downloads from the launcher (it is GPL: the port never ships it), unpacked
into <launcher's folder>/shaders/glsl.  This module: the downloads (also Hari's 1080p presets, slang presets over guest.r's
CRT shaders, put inside the same folder: hari/, and the few files of libretro's slang shaders they use in shaders_slang/),
the list of presets, the picks, a preset's parameters (#pragma parameter) and the previews' command lines.
"""
import concurrent.futures, hashlib, io, os, re, shutil, ssl, tempfile, threading, urllib.request, zipfile

PACK_URL = "https://buildbot.libretro.com/assets/frontend/shaders_glsl.zip"

# the curated picks: id, the presets joined in order (relative to the pack), their parameter values, how heavy
# (1 light .. 3 heavy). Names and descriptions: the launchers' texts ("sh.<id>", "shd.<id>"); port/android's Shaders.java
# holds the same list.
CURATED = [
    {"id": "pixel_aa", "preset": "pixel-art-scaling/pixel_aa_fast.glslp", "heavy": 1},
    {"id": "bandlimit", "preset": "interpolation/bandlimit-pixel.glslp", "heavy": 1},
    {"id": "crt_1tap", "preset": "crt/crt-1tap.glslp", "heavy": 1},
    {"id": "zfast", "preset": "crt/zfast_crt_geo_svideo.glslp", "heavy": 1},
    {"id": "blurpi", "preset": "crt/crt-blurPi.glslp", "heavy": 1},
    {"id": "consumer", "preset": "crt/crt-consumer.glslp", "heavy": 2},
    {"id": "royale", "preset": "crt/crt-royale.glslp", "heavy": 3},
    {"id": "royale_pal", "preset": "crt/crt-royale-pal-r57shell.glslp", "heavy": 3},
]
# Hari's 1080p shader pack (GPL, downloaded by the player like libretro's): its presets without a
# bezel (the bezel ones need two more packs of pictures and up to 100 passes) and what they use of libretro's slang
# shaders, one file at a time from a fixed commit (440 KB instead of the 54 MB pack)
HARI_URL = "https://github.com/Hari-82/Hari-1080p-Shaders-Pack/releases/download/v2.14/hari-1080p-v2.14.zip"
HARI_KEEP = ("hari/01 - Standard/", "hari/02 - NTSC/", "hari/03 - Edge Smoothing/", "hari/05 - Upscaled Internal Resolution/",
             "hari/07 - Glass/", "hari/base/1-standard/", "hari/base/2-ntsc/", "hari/base/3-edge-smoothing/",
             "hari/base/5-upscaled-internal/", "hari/base/shaders/")
SLANG_URL = "https://raw.githubusercontent.com/libretro/slang-shaders/3f4b8a3570d77de3f954effe053f62e855350885/"
SLANG_FILES = [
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
]
HARI_CHECK = "hari/01 - Standard/Aperture Grill/010 - Preset - A - Aperture Grill.slangp"   # (there: installed)
CURATED += [
    {"id": "hari_ag", "preset": HARI_CHECK, "heavy": 3},
    {"id": "hari_slot", "preset": "hari/01 - Standard/Slot Mask/010 - Preset - A - Slot Mask.slangp", "heavy": 3},
    {"id": "hari_ntsc", "preset": "hari/02 - NTSC/Aperture Grill/011 - Preset - A - NTSC - Aperture Grille - Composite.slangp",
     "heavy": 3},
    {"id": "hari_4x", "preset": "hari/05 - Upscaled Internal Resolution/"
                                  "Playstation - 1080p - Slot Mask - No Scanlines - A.slangp", "heavy": 3},
]
CURATED_IDS = [c["id"] for c in CURATED]


def open_url(url, headers=None, timeout=60):
    """urllib's urlopen with the system's certificates found where a frozen Python on Linux does not look."""
    ctx = ssl.create_default_context()
    if not ctx.cert_store_stats()["x509_ca"]:
        for f in ("/etc/ssl/certs/ca-certificates.crt", "/etc/pki/tls/certs/ca-bundle.crt", "/etc/ssl/ca-bundle.pem", "/etc/ssl/cert.pem"):
            if os.path.exists(f):
                ctx.load_verify_locations(f)
                break
    req = urllib.request.Request(url, headers=dict({"User-Agent": "tomba2-port-launcher"}, **(headers or {})))
    return urllib.request.urlopen(req, timeout=timeout, context=ctx)


def pack_dir(app):
    return os.path.join(app, "shaders", "glsl")


def pack_ready(app):
    return os.path.isfile(os.path.join(pack_dir(app), "crt", "crt-1tap.glslp"))


def download_pack(app, progress=None, url=PACK_URL):
    """Download libretro's GLSL pack and unpack it into pack_dir(app) (replacing an older one).  progress(done,
    total) is called while it downloads (total 0 = unknown).  Raises OSError / zipfile.BadZipFile."""
    dest = pack_dir(app)
    os.makedirs(os.path.dirname(dest), exist_ok=True)
    fd, tmp = tempfile.mkstemp(suffix=".zip", dir=os.path.dirname(dest))
    os.close(fd)
    try:
        with open_url(url) as r, open(tmp, "wb") as f:
            total = int(r.headers.get("Content-Length") or 0)
            done = 0
            while True:
                b = r.read(1 << 16)
                if not b:
                    break
                f.write(b)
                done += len(b)
                if progress:
                    progress(done, total)
        new = dest + ".new"
        shutil.rmtree(new, ignore_errors=True)
        with zipfile.ZipFile(tmp) as z:
            for m in z.infolist():                    # (no absolute paths or .. in a member: stays inside new/)
                name = m.filename.replace("\\", "/")
                if name.startswith("/") or ".." in name.split("/"):
                    continue
                z.extract(m, new)
        if not os.path.isfile(os.path.join(new, "crt", "crt-1tap.glslp")):
            raise OSError("the downloaded pack has no crt/crt-1tap.glslp")
        for d in ("shaders_slang", "hari"):           # (Hari's presets, downloaded apart, stay)
            if os.path.isdir(os.path.join(dest, d)) and not os.path.exists(os.path.join(new, d)):
                os.replace(os.path.join(dest, d), os.path.join(new, d))
        shutil.rmtree(dest, ignore_errors=True)
        os.replace(new, dest)
    finally:
        try:
            os.remove(tmp)
        except OSError:
            pass


def hari_ready(app):
    return os.path.isfile(os.path.join(pack_dir(app), HARI_CHECK))


def _get(url):
    with open_url(url) as r:
        return r.read()


def _missing_files(path, depth=0):
    """a preset names a file that is not there (four presets of Hari's v2.14 #reference a missing .params)"""
    base = os.path.dirname(path)
    try:
        with open(path, encoding="utf-8", errors="replace") as fh:
            refs = re.findall(r'^\s*#reference\s+"([^"]+)"', fh.read(), re.M)
    except OSError:
        return True
    return depth > 8 or any(_missing_files(os.path.normpath(os.path.join(base, r)), depth + 1) for r in refs)


def download_hari(app, progress=None, hari_url=HARI_URL, slang_url=SLANG_URL):
    """Hari's 1080p presets into pack_dir(app)/hari and their shaders into pack_dir(app)/shaders_slang (replacing older
    ones).  progress(done, total) counts files.  Raises OSError / zipfile.BadZipFile; nothing changes then."""
    root = pack_dir(app)
    new = root + ".hari.new"
    total = len(SLANG_FILES) + 1
    shutil.rmtree(new, ignore_errors=True)
    os.makedirs(new)
    try:
        with zipfile.ZipFile(io.BytesIO(_get(hari_url))) as z:
            for m in z.infolist():
                name = m.filename.replace("\\", "/")
                if name.startswith(HARI_KEEP) and ".." not in name.split("/"):
                    z.extract(m, new)
        if progress:
            progress(1, total)
        done = [1]
        lock = threading.Lock()

        def fetch(f):
            out = os.path.join(new, "shaders_slang", f)
            data = _get(slang_url + f)
            with lock:
                os.makedirs(os.path.dirname(out), exist_ok=True)
                done[0] += 1
                if progress:
                    progress(done[0], total)
            with open(out, "wb") as fh:
                fh.write(data)
        with concurrent.futures.ThreadPoolExecutor(6) as ex:
            list(ex.map(fetch, SLANG_FILES))
        for d, _dirs, files in os.walk(os.path.join(new, "hari")):
            for f in files:
                if f.endswith(".slangp") and _missing_files(os.path.join(d, f)):
                    os.remove(os.path.join(d, f))
        if not os.path.isfile(os.path.join(new, HARI_CHECK)):
            raise OSError("the downloaded pack has not the expected presets")
        for d in ("shaders_slang", "hari"):
            shutil.rmtree(os.path.join(root, d), ignore_errors=True)
            os.replace(os.path.join(new, d), os.path.join(root, d))
    finally:
        shutil.rmtree(new, ignore_errors=True)


def preset_name(p):
    """a preset's path or file name without its extension"""
    return os.path.splitext(p)[0] if p.endswith((".glslp", ".slangp")) else p


def list_presets(app):
    """Every .glslp / .slangp of the pack, relative paths with /, sorted (folder, then name)."""
    root = pack_dir(app)
    out = []
    for d, _dirs, files in os.walk(root):
        for f in files:
            if f.endswith((".glslp", ".slangp")):
                p = os.path.relpath(os.path.join(d, f), root).replace(os.sep, "/")
                if not p.startswith("hari/base/"):       # (the parts its presets are made of)
                    out.append(p)
    return sorted(out, key=lambda p: (p.count("/") == 0, p.lower()))


def _read_preset(path, depth=0):
    """key -> value of a .glslp (with its #reference files first); shaderN joined to full paths."""
    kv, own = {}, set()
    base = os.path.dirname(path)
    try:
        with open(path, encoding="utf-8", errors="replace") as fh:
            lines = fh.read().splitlines()
    except OSError:
        return kv
    for line in lines:
        s = line.strip()
        if s.startswith("#reference") and depth < 8:
            m = re.search(r'"([^"]+)"', s)
            if m:
                kv.update(_read_preset(os.path.normpath(os.path.join(base, m.group(1))), depth + 1))
            continue
        if not s or s.startswith("#") or "=" not in s:
            continue
        k, v = s.split("=", 1)
        k, v = k.strip(), v.strip()
        if k in own:                 # (twice in one file: the first one counts, as in RetroArch)
            continue
        own.add(k)
        if v.startswith('"'):
            v = v[1:].split('"', 1)[0]
        else:
            v = v.split("#", 1)[0].strip()
        if re.fullmatch(r"shader\d+", k):
            v = os.path.normpath(os.path.join(base, v))
        kv[k] = v
    # the LUT files: relative to this file
    for t in (kv.get("textures") or "").split(";"):
        if t and t in kv and not os.path.isabs(kv[t]) and depth == 0:
            kv[t] = os.path.normpath(os.path.join(base, kv[t]))
    return kv


def _read_shader(path, depth=0):
    """a shader's text, a slang one with its #include files in place ("" when it cannot be read)"""
    try:
        with open(path, encoding="utf-8", errors="replace") as fh:
            src = fh.read()
    except (OSError, TypeError):
        return ""
    if depth > 8 or not path.endswith((".slang", ".h", ".inc")):
        return src
    return re.sub(r'^[ \t]*#include[ \t]+"([^"]+)".*$',
                  lambda m: _read_shader(os.path.normpath(os.path.join(os.path.dirname(path), m.group(1))), depth + 1),
                  src, flags=re.M)


def parameters(preset):
    """The parameters of a preset: [(name, label, default, min, max, step)], the first definition of a name wins (as in
    RetroArch), defaults overridden by the preset's own values."""
    out, seen, values = [], set(), _read_preset(preset)
    for i in range(int(values.get("shaders") or 0)):
        f = values.get("shader%d" % i)
        src = _read_shader(f)
        for m in re.finditer(r'^\s*#pragma\s+parameter\s+(\S+)\s+"([^"]*)"\s+([-\d.eE+]+)\s+([-\d.eE+]+)\s+'
                             r'([-\d.eE+]+)(?:\s+([-\d.eE+]+))?', src, re.M):
            name = m.group(1)
            if name in seen:
                continue
            seen.add(name)
            dflt, lo, hi = float(m.group(3)), float(m.group(4)), float(m.group(5))
            step = float(m.group(6)) if m.group(6) else (hi - lo) / 100 or 1
            if name.startswith("bogus"):         # (guest.r's headings: "[ BRIGHTNESS SETTINGS ]:" 0.0 0.0 1.0 1.0)
                hi = lo
            out.append([name, m.group(2).strip(), dflt, lo, hi, step])
    for e in out:
        try:
            e[2] = float(values[e[0]])
        except (KeyError, ValueError):
            pass
    return [tuple(e) for e in out]


def preset_path(app, choice):
    """The file of a choice: "cur:<id>" or a path relative to the pack; None when it is off or not there."""
    if choice.startswith("cur:"):
        choice = next((c["preset"] for c in CURATED if c["id"] == choice[4:]), "")
    p = os.path.normpath(os.path.join(pack_dir(app), choice))       # (one kind of separator on Windows)
    return p if choice not in ("", "off") and os.path.isfile(p) else None


def view_args(app, choice, params):
    """tomba2-view's options for a choice, [] when it is off or its file is not there; params: name -> value"""
    p = preset_path(app, choice)
    if not p:
        return []
    values = ";".join("%s=%g" % (k, v) for k, v in sorted((params or {}).items()))
    return ["--shader", p] + (["--shader-params", values] if values else [])


def previews_dir(app):
    return os.path.join(app, "shaders", "previews")


def preview_file(app, choice, params):
    h = hashlib.sha1(repr((choice, sorted((params or {}).items()))).encode()).hexdigest()[:12]
    return os.path.join(previews_dir(app), re.sub(r"[^A-Za-z0-9]+", "_", choice)[-40:] + "_" + h + ".bmp")


# the still the previews are made from: the player's own game, Tomba jumping in the attract demo of the first area
STILL_FRAME = 2250


def still_cmd(exe, disc, saves, out_dir):
    return [exe, "--headless", "--disc", disc, "--save-dir", saves, "--frames", str(STILL_FRAME), "--internal-res", "2",
            "--dump-frames", out_dir, "--dump-every", str(STILL_FRAME)]


def still_file(app):
    return os.path.join(previews_dir(app), "hd_%06d.png" % STILL_FRAME)


def preview_cmd(viewer, app, choice, params, out, size):
    return [viewer] + view_args(app, choice, params) + ["--shader-preview", still_file(app), out, "%dx%d" % size]
