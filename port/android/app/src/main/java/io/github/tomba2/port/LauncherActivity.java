package io.github.tomba2.port;

import android.app.Activity;
import android.content.ClipData;
import android.content.ClipboardManager;
import android.content.Intent;
import android.content.SharedPreferences;
import android.database.Cursor;
import android.graphics.Point;
import android.graphics.Typeface;
import android.net.Uri;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.os.ParcelFileDescriptor;
import android.provider.OpenableColumns;
import android.text.Editable;
import android.text.InputType;
import android.text.TextWatcher;
import android.view.Gravity;
import android.view.InputDevice;
import android.view.KeyEvent;
import android.view.MotionEvent;
import android.view.View;
import android.view.ViewGroup;
import android.widget.EditText;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.TextView;

import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.text.DateFormat;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.Date;
import java.util.List;
import java.util.Locale;
import java.util.regex.Matcher;
import java.util.regex.Pattern;
import java.util.zip.ZipEntry;
import java.util.zip.ZipInputStream;

/** The launcher: the PC one (tools/port_launcher.py) for a touch screen or a controller.  The player's disc image is
 *  copied into the app's own folder, checked (Disc) and handed to the game (GameActivity) with the options chosen here.
 *  L1 / R1 change the page. */
public class LauncherActivity extends Activity {
    private static final String[] PAGES = {"play", "gfx", "controls", "debug", "log"}, SHAPES = {"auto", "4:3", "16:9", "16:10", "21:9"}, TOUCH = {"auto", "on", "off"},
            FILTERS = {"sharp", "smooth", "scanlines", "aperture", "tv"};         // tomba2_view.c --filter
    private static final String[] SHOWN = {"up", "down", "left", "right", "cross", "circle", "square", "triangle", "l1", "r1", "l2", "r2", "start", "select", "turbo", "rewind"};
    static final String[] CARDS = {"tomba2_mc0.mcd", "tomba2_mc1.mcd"};
    private static final int CARD_SIZE = 128 * 1024, PICK_DISC = 1, PICK_TEXTURES = 2, SAVE_TEXTURES = 3, SAVE_LOG = 4, IMPORT = 10, EXPORT = 20;

    /** what goes on in this process, kept when the screen is built again */
    private static Disc.Info info;
    private static volatile boolean copying, cancel;
    private static LauncherActivity shown;

    private SharedPreferences prefs;
    private final Handler ui = new Handler(Looper.getMainLooper());
    private int lang, page;
    private String status = "";
    private int statusDot = Look.DOT_INFO;
    private TextView statusView, logView;
    private View dotView;
    private Look.Btn playBtn, capture;
    private String captureName;
    private PadMap pads;

    private String t(String k, Object... a) { return Text.get(lang, k, a); }

    @Override protected void onCreate(Bundle b) {
        super.onCreate(b);
        Look.fonts(this);
        prefs = getSharedPreferences("launcher", MODE_PRIVATE);
        if (b != null) page = b.getInt("page");
        lang = Text.lang(prefs);
        build();
        lookForUpdate();
    }
    @Override protected void onSaveInstanceState(Bundle b) { super.onSaveInstanceState(b); b.putInt("page", page); }
    @Override public void onWindowFocusChanged(boolean f) { super.onWindowFocusChanged(f); if (f) Immersive.hideBars(getWindow()); }

    @Override protected void onResume() {
        super.onResume();
        shown = this;
        boolean told = Logs.running(this).exists();
        if (told) {
            String code = Logs.ended(this).exists() ? Logs.read(Logs.ended(this)).trim() : gameAlive() ? null : "?";
            if (code != null) {
                Logs.running(this).delete();
                // "?": no exit code; without an error in the log Android or the player ended it
                if (code.equals("0") || (code.equals("?") && lastError() == null)) say(t("s.ended"), Look.DOT_INFO);
                else say(t("s.stopped", lastError() == null ? t("s.nolog") : lastError()), Look.DOT_BAD);
            } else say(t("s.running"), Look.DOT_OK);
        }
        if (info == null && !copying) checkDisc(told);       // also after a game: Android may have ended the launcher meanwhile
        build();
    }
    @Override protected void onPause() { if (shown == this) shown = null; super.onPause(); }

    private boolean gameAlive() {
        android.app.ActivityManager am = (android.app.ActivityManager) getSystemService(ACTIVITY_SERVICE);
        List<android.app.ActivityManager.RunningAppProcessInfo> ps = am == null ? null : am.getRunningAppProcesses();
        if (ps != null) for (android.app.ActivityManager.RunningAppProcessInfo p : ps) if (p.processName.endsWith(":game")) return true;
        return false;
    }
    private String lastError() {
        String last = null;
        for (String l : Logs.read(Logs.log(this)).split("\n")) if (l.contains("FATAL")) last = l;
        return last;
    }

    // ---------------------------------------------------------------------------------------- the window
    private void build() {
        capture = null;
        pads = new PadMap(prefs.getString("padmap", ""));
        final Look.Shell root = new Look.Shell(this);
        int d = Look.px(this, 1), side = 22 * d;
        root.setPadding(side, 0, side, 8 * d);
        LinearLayout tabs = new LinearLayout(this);
        for (int i = 0; i < PAGES.length; i++) {
            final int n = i;
            Look.Tab tab = new Look.Tab(this, i, t("nav." + PAGES[i]));
            tab.chosen = i == page;
            tab.setOnClickListener(new View.OnClickListener() { @Override public void onClick(View v) { show(n); } });
            tabs.addView(tab, new LinearLayout.LayoutParams(0, 46 * d, 1));
        }
        Look.Btn lb = new Look.Btn(this, lang == 0 ? "ES" : "EN", Look.Btn.NORMAL, new View.OnClickListener() { @Override public void onClick(View v) {
            lang = 1 - lang;
            prefs.edit().putString("language", Text.LANGS[lang]).apply();
            if (info != null) sayDisc(); else say("", Look.DOT_INFO);
            if (info == null && !copying) checkDisc();
            build();
        } });
        lb.setContentDescription(Text.LANG_NAMES[1 - lang]);
        lb.setPadding(10 * d, 0, 10 * d, 0);
        lb.setMinHeight(34 * d); lb.setMinimumHeight(34 * d);
        LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(-2, 36 * d);
        lp.leftMargin = 6 * d; lp.gravity = Gravity.CENTER_VERTICAL;
        tabs.addView(lb, lp);
        root.addView(tabs);
        root.tabs = tabs;

        ScrollView sc = new ScrollView(this);
        sc.setFillViewport(true);
        sc.setFocusable(false);
        int in = 9 * d;
        sc.setPadding(in, in, in, in);
        LinearLayout.LayoutParams pp = new LinearLayout.LayoutParams(-1, 0, 1);
        pp.topMargin = 10 * d; pp.bottomMargin = 10 * d;
        root.addView(sc, pp);
        root.panel = sc;
        root.color = Look.TABS[page];
        LinearLayout cols = new LinearLayout(this);
        boolean wide = getResources().getConfiguration().screenWidthDp >= 600 && page != 4;
        cols.setOrientation(wide ? LinearLayout.HORIZONTAL : LinearLayout.VERTICAL);
        LinearLayout left = column(cols, wide, false), right = page == 4 ? left : column(cols, wide, true);
        sc.addView(cols);
        statusView = logView = null;
        switch (page) {
            case 0: buildPlay(left, right); break;
            case 1: buildGfx(left, right); break;
            case 2: buildControls(left, right); break;
            case 3: buildDebug(left, right); break;
            default: buildLog(left); break;
        }

        LinearLayout box = new LinearLayout(this);
        box.setGravity(Gravity.CENTER_VERTICAL);
        box.setPadding(14 * d, 7 * d, 14 * d, 8 * d);
        if (Look.ART.containsKey("portrait")) {
            android.graphics.Bitmap b = Look.ART.get("portrait");
            int h = 52 * d;
            box.addView(new Look.Pic(this, "portrait"), new LinearLayout.LayoutParams(h * b.getWidth() / b.getHeight(), h));
        }
        TextView help = Look.text(this, t("help." + PAGES[page]), 15, 0xfffff6dc);
        LinearLayout.LayoutParams hp = new LinearLayout.LayoutParams(0, -2, 1);
        hp.leftMargin = hp.rightMargin = 12 * d;
        box.addView(help, hp);
        playBtn = new Look.Btn(this, t("b.play"), Look.Btn.PLAY, new View.OnClickListener() { @Override public void onClick(View v) { play(); } });
        box.addView(playBtn, new LinearLayout.LayoutParams(150 * d, 52 * d));
        root.addView(box, new LinearLayout.LayoutParams(-1, -2));
        root.box = box;
        setContentView(root);
        showStatus();
        if (playBtn.isEnabled()) playBtn.requestFocus(); else tabs.getChildAt(page).requestFocus();
    }
    private LinearLayout column(LinearLayout cols, boolean wide, boolean second) {
        LinearLayout l = new LinearLayout(this);
        l.setOrientation(LinearLayout.VERTICAL);
        LinearLayout.LayoutParams p = wide ? new LinearLayout.LayoutParams(0, -2, 1) : new LinearLayout.LayoutParams(-1, -2);
        if (second && wide) p.leftMargin = Look.px(this, 10);
        cols.addView(l, p);
        return l;
    }
    private void show(int n) {
        page = (n + PAGES.length) % PAGES.length;
        build();
    }

    private LinearLayout card(LinearLayout col, String title) {
        LinearLayout l = new LinearLayout(this);
        l.setOrientation(LinearLayout.VERTICAL);
        int d = Look.px(this, 1);
        l.setPadding(14 * d, 10 * d, 14 * d, 12 * d);
        android.graphics.drawable.GradientDrawable g = new android.graphics.drawable.GradientDrawable();
        g.setColor(Look.CARD); g.setStroke(d, Look.LINE); g.setCornerRadius(8 * d);
        l.setBackground(g);
        LinearLayout.LayoutParams p = new LinearLayout.LayoutParams(-1, -2);
        p.bottomMargin = 10 * d;
        col.addView(l, p);
        if (title != null) {
            TextView v = Look.text(this, title, 21, Look.TABS[page]);
            v.setTypeface(Look.TITLE);
            l.addView(v);
        }
        return l;
    }
    private void add(LinearLayout card, View v, float top) {
        LinearLayout.LayoutParams p = new LinearLayout.LayoutParams(-1, -2);
        p.topMargin = Look.px(this, top);
        card.addView(v, p);
    }
    private TextView muted(LinearLayout card, String s) {
        TextView v = Look.text(this, s, 13.5f, Look.MUTED);
        add(card, v, 3);
        return v;
    }
    private interface Pick { void run(int i); }
    /** a row of choices, the chosen one on parchment; it wraps when it does not fit */
    private void choices(LinearLayout card, String label, String[] names, int chosen, final Pick pick) {
        if (label != null) add(card, Look.text(this, label, 15, Look.TEXT), 8);
        final Flow f = new Flow(this);
        for (int i = 0; i < names.length; i++) {
            final int n = i;
            Look.Btn b = new Look.Btn(this, names[i], Look.Btn.SEG, new View.OnClickListener() { @Override public void onClick(View v) {
                for (int k = 0; k < f.getChildCount(); k++) ((Look.Btn) f.getChildAt(k)).choose(k == n);
                pick.run(n);
            } });
            b.choose(i == chosen);
            f.addView(b);
        }
        add(card, f, 6);
    }
    /** children one after another, in as many lines as they need */
    private static final class Flow extends ViewGroup {
        private final int gap;
        Flow(android.content.Context c) { super(c); gap = Look.px(c, 5); }
        private int place(int w, boolean lay) {
            int x = 0, y = 0, h = 0;
            for (int i = 0; i < getChildCount(); i++) {
                View v = getChildAt(i);
                if (x > 0 && x + v.getMeasuredWidth() > w) { x = 0; y += h + gap; h = 0; }
                if (lay) v.layout(x, y, x + v.getMeasuredWidth(), y + v.getMeasuredHeight());
                x += v.getMeasuredWidth() + gap;
                h = Math.max(h, v.getMeasuredHeight());
            }
            return y + h;
        }
        @Override protected void onMeasure(int ws, int hs) {
            int w = MeasureSpec.getSize(ws);
            for (int i = 0; i < getChildCount(); i++) getChildAt(i).measure(MeasureSpec.makeMeasureSpec(w, MeasureSpec.AT_MOST), MeasureSpec.makeMeasureSpec(0, MeasureSpec.UNSPECIFIED));
            setMeasuredDimension(w, place(w, false));
        }
        @Override protected void onLayout(boolean ch, int l, int t, int r, int b) { place(r - l, true); }
    }
    private Look.Check check(final String key, String text) {
        final Look.Check c = new Look.Check(this, text, prefs.getBoolean(key, false));
        c.setOnClickListener(new View.OnClickListener() { @Override public void onClick(View v) {
            c.on = !c.on;
            c.invalidate();
            prefs.edit().putBoolean(key, c.on).apply();
        } });
        return c;
    }

    // ---- the pages
    private void buildPlay(LinearLayout left, LinearLayout right) {
        if (newVersion != null && prefs.getBoolean("updates", true)) add(card(left, null), Look.row(this, 0, new Look.Btn(this, t("s.newver", newVersion), Look.Btn.NORMAL, new View.OnClickListener() { @Override public void onClick(View v) {
            go(new Intent(Intent.ACTION_VIEW, Uri.parse(newPage)), 0);
        } })), 0);
        LinearLayout c = card(left, t("c.disc"));
        dotView = new View(this) {
            @Override protected void onDraw(android.graphics.Canvas k) {
                android.graphics.Paint p = new android.graphics.Paint(android.graphics.Paint.ANTI_ALIAS_FLAG);
                p.setColor(statusDot);
                k.drawCircle(getWidth() / 2f, getHeight() / 2f, getWidth() / 2f, p);
            }
        };
        statusView = Look.text(this, "", 15, Look.TEXT);
        LinearLayout r = new LinearLayout(this);
        r.setGravity(Gravity.CENTER_VERTICAL);
        r.addView(dotView, new LinearLayout.LayoutParams(Look.px(this, 11), Look.px(this, 11)));
        LinearLayout.LayoutParams p = new LinearLayout.LayoutParams(0, -2, 1);
        p.leftMargin = Look.px(this, 10);
        r.addView(statusView, p);
        add(c, r, 6);
        Look.Btn b = new Look.Btn(this, t(copying ? "b.cancel" : disc().exists() ? "b.disc2" : "b.disc"), Look.Btn.NORMAL, new View.OnClickListener() { @Override public void onClick(View v) {
            if (copying) cancel = true;
            else pick(PICK_DISC);
        } });
        add(c, Look.row(this, 0, b), 10);
        if (!disc().exists() || copying) muted(c, t("l.disc"));

        c = card(left, t("c.version"));
        muted(c, t("l.version", version()));
        final Look.Check up = new Look.Check(this, t("l.updates"), prefs.getBoolean("updates", true));
        up.setOnClickListener(new View.OnClickListener() { @Override public void onClick(View v) {
            prefs.edit().putBoolean("updates", !up.on).apply();
            lookForUpdate();
            build();
        } });
        add(c, up, 4);

        c = card(right, t("c.cards"));
        muted(c, t("l.cards"));
        for (int i = 0; i < 2; i++) {
            final int n = i;
            File f = new File(saves(), CARDS[i]);
            TextView name = Look.text(this, t("l.card", i + 1), 15, Look.TEXT);
            name.setTypeface(Look.BOLD);
            TextView when = Look.text(this, f.exists() ? t("card.has", DateFormat.getDateTimeInstance(DateFormat.SHORT, DateFormat.SHORT, new Locale(Text.LANGS[lang])).format(new Date(f.lastModified()))) : t("card.none"), 13.5f, Look.MUTED);
            add(c, Look.row(this, 10, name, when), 10);
            Look.Btn im = new Look.Btn(this, t("b.import"), Look.Btn.NORMAL, new View.OnClickListener() { @Override public void onClick(View v) { pick(IMPORT + n); } });
            Look.Btn ex = new Look.Btn(this, t("b.export"), Look.Btn.NORMAL, new View.OnClickListener() { @Override public void onClick(View v) {
                go(new Intent(Intent.ACTION_CREATE_DOCUMENT).addCategory(Intent.CATEGORY_OPENABLE).setType("application/octet-stream").putExtra(Intent.EXTRA_TITLE, CARDS[n]), EXPORT + n);
            } });
            ex.setEnabled(f.exists());
            Look.Btn ed = new Look.Btn(this, t("b.edit"), Look.Btn.NORMAL, new View.OnClickListener() { @Override public void onClick(View v) {
                startActivity(new Intent(LauncherActivity.this, SaveEditActivity.class).putExtra(SaveEditActivity.CARD, new File(saves(), CARDS[n]).getPath()).putExtra(SaveEditActivity.DISC, disc().getPath()));
            } });
            ed.setEnabled(f.exists() && info != null && info.good() && !copying);
            add(c, Look.row(this, 8, im, ex, ed), 5);
        }
    }

    // ---- the notice of a new version
    private static String newVersion, newPage;                       // null: none known
    private static boolean asked;
    private String version() {
        try { return getPackageManager().getPackageInfo(getPackageName(), 0).versionName; } catch (android.content.pm.PackageManager.NameNotFoundException e) { return ""; }
    }
    private static final Pattern VERSION = Pattern.compile("v?(\\d+)\\.(\\d+)\\.(\\d+)(?:-([\\w.-]+))?");
    /** 0.1.0-beta < 0.1.0 < 0.1.1-beta */
    static boolean newer(String a, String b) {
        Matcher x = VERSION.matcher(a), y = VERSION.matcher(b);
        if (!x.matches() || !y.matches()) return false;
        for (int i = 1; i <= 3; i++) { int d = Integer.parseInt(x.group(i)) - Integer.parseInt(y.group(i)); if (d != 0) return d > 0; }
        String p = x.group(4), q = y.group(4);
        return q != null && (p == null || p.compareTo(q) > 0);
    }
    /** asks GitHub once per start which versions are out; nothing about the player goes with it, and no answer is no notice */
    private void lookForUpdate() {
        if (asked || !prefs.getBoolean("updates", true)) return;
        asked = true;
        final String mine = version();
        new Thread() { @Override public void run() {
            try {
                java.net.HttpURLConnection h = (java.net.HttpURLConnection) new java.net.URL("https://api.github.com/repos/afsenovilla/2Tombi2Decomp/releases?per_page=20").openConnection();
                h.setConnectTimeout(8000); h.setReadTimeout(8000);
                h.setRequestProperty("Accept", "application/vnd.github+json");
                h.setRequestProperty("User-Agent", "tomba2-port-launcher");
                java.io.ByteArrayOutputStream o = new java.io.ByteArrayOutputStream();
                try (InputStream in = h.getInputStream()) { byte[] b = new byte[8192]; for (int n; (n = in.read(b)) > 0; ) o.write(b, 0, n); }
                org.json.JSONArray all = new org.json.JSONArray(o.toString("UTF-8"));
                String best = mine, page = null;
                for (int i = 0; i < all.length(); i++) {
                    org.json.JSONObject r = all.getJSONObject(i);
                    String v = r.getString("tag_name"), u = r.getString("html_url");
                    if (!r.getBoolean("draft") && u.startsWith("https://github.com/") && newer(v, best)) { best = v; page = u; }
                }
                if (page == null) return;
                newVersion = best.startsWith("v") ? best.substring(1) : best;
                newPage = page;
                later(new Then() { @Override public void run(LauncherActivity a) { if (a.page == 0 && a.capture == null) a.build(); } });
            } catch (Exception ignored) { asked = false; }           // offline: again the next time
        } }.start();
    }

    private void buildGfx(LinearLayout left, LinearLayout right) {
        LinearLayout c = card(left, t("c.shape"));
        String[] names = SHAPES.clone();
        names[0] = t("shape.auto");
        choices(c, null, names, Math.max(0, Arrays.asList(SHAPES).indexOf(prefs.getString("shape", "auto"))), new Pick() { @Override public void run(int i) { prefs.edit().putString("shape", SHAPES[i]).apply(); } });
        muted(c, t("l.shapehint"));
        c = card(right, t("c.res"));
        choices(c, null, new String[]{"1x", "2x", "3x", "4x"}, prefs.getInt("res", 1) - 1, new Pick() { @Override public void run(int i) { prefs.edit().putInt("res", i + 1).apply(); } });
        muted(c, t("l.reshint"));
        c = card(left, t("c.fps60"));
        choices(c, null, new String[]{t("off"), t("on")}, prefs.getBoolean("fps60", false) ? 1 : 0, new Pick() { @Override public void run(int i) { prefs.edit().putBoolean("fps60", i == 1).apply(); } });
        muted(c, t("l.fps60hint"));
        c = card(right, t("c.filter"));
        String[] f = new String[FILTERS.length];
        for (int i = 0; i < f.length; i++) f[i] = t("f." + FILTERS[i]);
        choices(c, null, f, Math.max(0, Arrays.asList(FILTERS).indexOf(filter())), new Pick() { @Override public void run(int i) { prefs.edit().putString("filter", FILTERS[i]).apply(); } });
        c = card(left, t("c.shaders"));
        muted(c, t("l.shaders"));
        String sh = prefs.getString("shader", "");
        TextView on = Look.text(this, new Shaders(getFilesDir()).file(sh) == null ? t("sh.off") : Shaders.name(sh), 15, Look.TEXT);
        on.setTypeface(Look.BOLD);
        add(c, Look.row(this, 10, new Look.Btn(this, t("b.shpick"), Look.Btn.NORMAL, new View.OnClickListener() { @Override public void onClick(View v) {
            startActivity(new Intent(LauncherActivity.this, ShaderActivity.class));
        } }), on), 6);
        c = card(right, t("c.textures"));
        muted(c, t("l.textures"));
        if (textures().isDirectory()) add(c, check("textures", t("l.texuse")), 0);
        texturesBtn = new Look.Btn(this, texturing != null ? texturing : t(textures().isDirectory() ? "b.tex2" : "b.tex"), Look.Btn.NORMAL, new View.OnClickListener() { @Override public void onClick(View v) { pick(PICK_TEXTURES); } });
        texturesBtn.setEnabled(texturing == null);
        add(c, Look.row(this, 0, texturesBtn), 6);
        add(c, check("dump_textures", t("l.texdump")), 8);
        muted(c, t("l.texdumphint"));
        Look.Btn out = new Look.Btn(this, t("b.texsave"), Look.Btn.NORMAL, new View.OnClickListener() { @Override public void onClick(View v) {
            go(new Intent(Intent.ACTION_CREATE_DOCUMENT).addCategory(Intent.CATEGORY_OPENABLE).setType("application/zip").putExtra(Intent.EXTRA_TITLE, "tomba2-textures.zip"), SAVE_TEXTURES);
        } });
        out.setEnabled(dumped().isDirectory() && texturing == null);
        add(c, Look.row(this, 0, out), 6);
    }

    // ---- texture packs: a .zip with the pictures goes into the app's folder, the game's own textures come out as one
    private static volatile String texturing;                        // what the button says meanwhile, null: nothing goes on
    private Look.Btn texturesBtn;
    private File textures() { return new File(home(), "textures"); }
    private File dumped() { return new File(home(), "textures-original"); }
    private void texturesTold(final int n) { later(new Then() { @Override public void run(LauncherActivity a) {
        if (texturing == null) return;
        texturing = a.t("s.tex", n);
        if (a.texturesBtn != null) a.texturesBtn.setText(texturing);
    } }); }
    private void texturesOver(final String text, final Object arg) { later(new Then() { @Override public void run(LauncherActivity a) {
        texturing = null;
        a.build();
        Ask.show(a, a.t(text, arg), null, a.t("ok"), null, null, null);
    } }); }
    private void importTextures(final Uri u) {
        if (texturing != null) return;
        texturing = t("s.tex", 0);
        build();
        new Thread() { @Override public void run() {
            File fresh = new File(home(), "textures.new");
            Shaders.deleteTree(fresh);
            int n = 0;
            String error = null;
            try (ZipInputStream z = new ZipInputStream(new java.io.BufferedInputStream(open(u)))) {
                String root = fresh.getCanonicalPath() + File.separator;
                byte[] b = new byte[1 << 16];
                for (ZipEntry e; (e = z.getNextEntry()) != null; ) {
                    if (e.isDirectory() || !e.getName().toLowerCase(Locale.ROOT).endsWith(".png")) continue;
                    File f = new File(fresh, e.getName().replace('\\', '/'));
                    if (!f.getCanonicalPath().startsWith(root)) continue;
                    f.getParentFile().mkdirs();
                    try (OutputStream o = new FileOutputStream(f)) { for (int k; (k = z.read(b)) > 0; ) o.write(b, 0, k); }
                    if (++n % 50 == 0) texturesTold(n);
                }
                if (n > 0) {
                    Shaders.deleteTree(textures());
                    if (!fresh.renameTo(textures())) throw new IOException("rename");
                    prefs.edit().putBoolean("textures", true).apply();
                }
            } catch (IOException | RuntimeException e) { error = "" + e.getMessage(); }
            Shaders.deleteTree(fresh);
            if (error != null) texturesOver("s.copyerr", error); else if (n == 0) texturesOver("s.texnone", 0); else texturesOver("s.texok", n);
        } }.start();
    }
    private void exportTextures(final Uri u) {
        if (texturing != null) return;
        texturing = t("s.tex", 0);
        build();
        new Thread() { @Override public void run() {
            int n = 0;
            String error = null;
            try (java.util.zip.ZipOutputStream z = new java.util.zip.ZipOutputStream(new java.io.BufferedOutputStream(getContentResolver().openOutputStream(u)))) {
                z.setLevel(1);                                       // PNGs are compressed already
                byte[] b = new byte[1 << 16];
                File[] areas = dumped().listFiles();
                if (areas != null) for (File a : areas) {
                    File[] fs = a.listFiles();
                    if (fs != null) for (File f : fs) {
                        z.putNextEntry(new ZipEntry(a.getName() + "/" + f.getName()));
                        try (InputStream in = new FileInputStream(f)) { for (int k; (k = in.read(b)) > 0; ) z.write(b, 0, k); }
                        z.closeEntry();
                        if (++n % 50 == 0) texturesTold(n);
                    }
                }
            } catch (IOException | RuntimeException e) { error = "" + e.getMessage(); }
            if (error != null) texturesOver("s.copyerr", error); else texturesOver("s.texsaved", n);
        } }.start();
    }

    private String filter() { return prefs.getString("filter", prefs.getBoolean("linear", false) ? "smooth" : "sharp"); }     // linear: until 0.1.0

    private static final int[] ALPHAS = {25, 40, 60, 80, 100}, SIZES = {80, 100, 120, 140}, RUMBLE = {0, 50, 100, 150};
    static void touchSettings(SharedPreferences p, TouchPad t) {
        t.setStyle(p.getInt("touch_style", 0));
        t.setOpacity(p.getInt("touch_alpha", 60) / 100f);
        t.setSize(p.getInt("touch_size", 100));
        t.setRewind(p.getBoolean("rewind", false));
        t.setLayout(p.getString("touch_layout", ""));
    }
    private void percents(LinearLayout c, String label, final int[] v, final String key, int def) {
        String[] n = new String[v.length];
        int at = 0, now = prefs.getInt(key, def);
        for (int i = 0; i < v.length; i++) { n[i] = v[i] == 0 ? t("off") : v[i] + " %"; if (v[i] == now) at = i; }
        choices(c, label, n, at, new Pick() { @Override public void run(int i) { prefs.edit().putInt(key, v[i]).apply(); } });
    }
    private void buildControls(LinearLayout left, LinearLayout right) {
        LinearLayout c = card(left, t("c.touch"));
        choices(c, null, new String[]{t("touch.auto"), t("touch.on"), t("touch.off")}, Math.max(0, Arrays.asList(TOUCH).indexOf(prefs.getString("touch", "auto"))),
                new Pick() { @Override public void run(int i) { prefs.edit().putString("touch", TOUCH[i]).apply(); } });
        choices(c, t("l.style"), new String[]{t("style.0"), t("style.1"), t("style.2"), t("style.3")}, prefs.getInt("touch_style", 0),
                new Pick() { @Override public void run(int i) { prefs.edit().putInt("touch_style", i).apply(); } });
        percents(c, t("l.alpha"), ALPHAS, "touch_alpha", 60);
        percents(c, t("l.size"), SIZES, "touch_size", 100);
        add(c, Look.row(this, 0, new Look.Btn(this, t("b.move"), Look.Btn.NORMAL, new View.OnClickListener() { @Override public void onClick(View v) {
            startActivity(new Intent(LauncherActivity.this, TouchEditActivity.class));
        } })), 12);
        c = card(left, t("c.rumble"));
        percents(c, null, RUMBLE, "rumble", 100);
        muted(c, t("l.rumble"));
        c = card(left, t("c.rewind"));
        choices(c, null, new String[]{t("off"), t("on")}, prefs.getBoolean("rewind", false) ? 1 : 0, new Pick() { @Override public void run(int i) { prefs.edit().putBoolean("rewind", i == 1).apply(); } });
        muted(c, t("l.rewindhint"));

        c = card(right, t("c.pad"));
        muted(c, t("l.pad"));
        for (final String b : SHOWN) {
            LinearLayout r = new LinearLayout(this);
            r.setGravity(Gravity.CENTER_VERTICAL);
            int d = Look.px(this, 1);
            if (Look.ART.containsKey(b)) {
                LinearLayout.LayoutParams p = new LinearLayout.LayoutParams(26 * d, 26 * d);
                p.rightMargin = 8 * d;
                r.addView(new Look.Pic(this, b), p);
            }
            r.addView(Look.text(this, t("btn." + b), 15, Look.TEXT), new LinearLayout.LayoutParams(0, -2, 1));
            final Look.Btn k = new Look.Btn(this, source(b), Look.Btn.KEY, null);
            k.setMaxLines(1);              // not setSingleLine: its scrolled text takes the drawn frame along
            k.setEllipsize(android.text.TextUtils.TruncateAt.END);
            k.setOnClickListener(new View.OnClickListener() { @Override public void onClick(View v) {
                stopCapture();
                capture = k; captureName = b;
                k.choose(true);
                k.setText(t("press"));
                ui.postDelayed(giveUp, 6000);
            } });
            r.addView(k, new LinearLayout.LayoutParams(150 * d, -2));
            add(c, r, 6);
        }
        add(c, Look.row(this, 0, new Look.Space(this), new Look.Btn(this, t("b.restore"), Look.Btn.NORMAL, new View.OnClickListener() { @Override public void onClick(View v) {
            prefs.edit().remove("padmap").apply();
            build();
        } })), 10);
    }
    private String source(String b) { return pads.describe(PadMap.index(b), lang == 1 ? PadMap.WORDS_ES : PadMap.WORDS_EN); }
    private final Runnable giveUp = new Runnable() { @Override public void run() { stopCapture(); } };
    private void stopCapture() {
        ui.removeCallbacks(giveUp);
        if (capture == null) return;
        capture.choose(false);
        capture.setText(source(captureName));
        capture = null;
    }
    private void captured(String src) {
        int me = PadMap.index(captureName);
        for (int i = 0; i < pads.src.length; i++) {              // the button works one thing only
            List<String> keep = new ArrayList<>();
            for (String s : pads.src[i]) if (!s.equals(src)) keep.add(s);
            pads.src[i] = keep.toArray(new String[0]);
        }
        pads.src[me] = new String[]{src};
        prefs.edit().putString("padmap", pads.save()).apply();
        ui.removeCallbacks(giveUp);
        capture = null;
        final int y = ((ScrollView) ((Look.Shell) ((ViewGroup) findViewById(android.R.id.content)).getChildAt(0)).panel).getScrollY();
        build();
        final ScrollView s = (ScrollView) ((Look.Shell) ((ViewGroup) findViewById(android.R.id.content)).getChildAt(0)).panel;
        s.post(new Runnable() { @Override public void run() { s.scrollTo(0, y); } });
    }

    private static final String[][] CHEATS = {{"cheat_hp", "hp"}, {"cheat_ap", "ap"}, {"cheat_robe", "robe"}, {"cheat_jump", "jump"}, {"noclip", "noclip"}};     // tomba2 --cheats
    private void buildDebug(LinearLayout left, LinearLayout right) {
        LinearLayout c = card(left, t("c.cheats"));
        for (String[] k : CHEATS) add(c, check(k[0], t("l." + k[0])), 0);
        muted(c, t("l.cheathint"));
        c = card(right, t("c.debug"));
        final Look.Check on = check("debug_menu", t("l.debug"));
        on.setOnClickListener(new View.OnClickListener() { @Override public void onClick(View v) {
            on.on = !on.on;
            on.invalidate();
            prefs.edit().putBoolean("debug_menu", on.on).apply();
        } });
        add(c, on, 4);
        muted(c, t("l.debughint"));
        c = card(right, t("c.adv"));
        muted(c, t("l.adv"));
        EditText e = new EditText(this);
        e.setSingleLine(true);
        e.setInputType(InputType.TYPE_CLASS_TEXT | InputType.TYPE_TEXT_FLAG_NO_SUGGESTIONS);
        e.setImeOptions(android.view.inputmethod.EditorInfo.IME_FLAG_NO_EXTRACT_UI);
        e.setTypeface(Typeface.MONOSPACE);
        e.setTextSize(14);
        e.setTextColor(Look.TEXT);
        e.setHintTextColor(Look.FAINT);
        android.graphics.drawable.GradientDrawable field = new android.graphics.drawable.GradientDrawable();
        field.setColor(0xff14110d);
        field.setCornerRadius(Look.dp(this, 5));
        field.setStroke(Look.px(this, 1.5f), 0xff6b5a35);
        e.setBackground(field);
        e.setPadding(Look.px(this, 10), Look.px(this, 8), Look.px(this, 10), Look.px(this, 8));
        e.setHint("--trace-cd");
        e.setText(prefs.getString("options", ""));
        e.addTextChangedListener(new TextWatcher() {
            @Override public void beforeTextChanged(CharSequence s, int a, int b, int k) { }
            @Override public void onTextChanged(CharSequence s, int a, int b, int k) { }
            @Override public void afterTextChanged(Editable s) { prefs.edit().putString("options", s.toString()).apply(); }
        });
        add(c, e, 4);
    }

    private void buildLog(LinearLayout col) {
        LinearLayout c = card(col, t("c.log"));
        final String all = Logs.read(Logs.log(this));
        String[] l = all.split("\n");
        StringBuilder b = new StringBuilder();
        for (int i = 0; i < l.length; i++) if (i >= l.length - 40 || l[i].contains("FATAL")) b.append(l[i]).append('\n');
        add(c, Look.row(this, 8, new Look.Btn(this, t("b.copylog"), Look.Btn.NORMAL, new View.OnClickListener() { @Override public void onClick(View v) {
            ClipboardManager m = (ClipboardManager) getSystemService(CLIPBOARD_SERVICE);
            if (m != null) m.setPrimaryClip(ClipData.newPlainText("tomba2.log", Logs.summary(all)));
            android.widget.Toast.makeText(LauncherActivity.this, t("s.copied"), android.widget.Toast.LENGTH_SHORT).show();
        } }), new Look.Btn(this, t("b.savelog"), Look.Btn.NORMAL, new View.OnClickListener() { @Override public void onClick(View v) {
            go(new Intent(Intent.ACTION_CREATE_DOCUMENT).addCategory(Intent.CATEGORY_OPENABLE).setType("text/plain").putExtra(Intent.EXTRA_TITLE, LogProvider.NAME), SAVE_LOG);
        } }), new Look.Btn(this, t("b.share"), Look.Btn.NORMAL, new View.OnClickListener() { @Override public void onClick(View v) {
            go(Intent.createChooser(LogProvider.share(LauncherActivity.this, all), null).addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION), 0);
        } })), 6);
        muted(c, t("l.loghint"));
        logView = Look.text(this, b.toString(), 11, Look.TEXT);
        logView.setTypeface(Typeface.MONOSPACE);
        add(c, logView, 8);
    }
    private void saveLog(Uri u) {
        try (OutputStream o = getContentResolver().openOutputStream(u)) {
            o.write(Logs.read(Logs.log(this)).getBytes(java.nio.charset.StandardCharsets.UTF_8));
            Ask.show(this, t("s.logsaved"), null, t("ok"), null, null, null);
        } catch (IOException | RuntimeException e) { Ask.show(this, t("s.copyerr", e.getMessage()), null, t("ok"), null, null, null); }
    }

    private void say(String s, int dot) {
        status = s;
        statusDot = dot;
        showStatus();
    }
    private void showStatus() {
        if (statusView != null) { statusView.setText(status); dotView.invalidate(); }
        if (playBtn != null) playBtn.setEnabled(info != null && info.good() && !copying);
    }

    // ---------------------------------------------------------------------------------------- controller
    @Override public boolean dispatchKeyEvent(KeyEvent e) {
        int k = e.getKeyCode();
        boolean down = e.getAction() == KeyEvent.ACTION_DOWN && e.getRepeatCount() == 0;
        if (capture != null && !PadMap.systemKey(k) && PadMap.fromController(e.getDevice(), e.getSource())) {
            if (down) captured("k" + k);
            return true;
        }
        if (capture != null && k == KeyEvent.KEYCODE_BACK) { if (down) stopCapture(); return true; }
        if (k == KeyEvent.KEYCODE_BUTTON_L1 || k == KeyEvent.KEYCODE_BUTTON_R1) {
            if (down) show(page + (k == KeyEvent.KEYCODE_BUTTON_L1 ? -1 : 1));
            return true;
        }
        if (k == KeyEvent.KEYCODE_BUTTON_START) { if (down) play(); return true; }
        return super.dispatchKeyEvent(e);
    }
    @Override public boolean dispatchGenericMotionEvent(MotionEvent e) {
        if (capture != null && (e.getSource() & InputDevice.SOURCE_JOYSTICK) == InputDevice.SOURCE_JOYSTICK) {
            for (int a : new int[]{MotionEvent.AXIS_LTRIGGER, MotionEvent.AXIS_RTRIGGER, MotionEvent.AXIS_BRAKE, MotionEvent.AXIS_GAS, MotionEvent.AXIS_HAT_X,
                    MotionEvent.AXIS_HAT_Y, MotionEvent.AXIS_X, MotionEvent.AXIS_Y, MotionEvent.AXIS_Z, MotionEvent.AXIS_RZ}) {
                float v = e.getAxisValue(a);
                if (Math.abs(v) > 0.6f) { captured("a" + a + (v > 0 ? "+" : "-")); break; }
            }
            return true;
        }
        return super.dispatchGenericMotionEvent(e);
    }

    // ---------------------------------------------------------------------------------------- files
    private File home() { File f = getExternalFilesDir(null); return f != null ? f : getFilesDir(); }
    private File disc() { return new File(home(), "disc/tomba2.img"); }
    private File saves() { return new File(home(), "saves"); }

    private void go(Intent i, int code) {
        try { startActivityForResult(i, code); } catch (android.content.ActivityNotFoundException e) { Ask.show(this, String.valueOf(e.getMessage()), null, t("ok"), null, null, null); }
    }
    private void pick(int code) { go(new Intent(Intent.ACTION_OPEN_DOCUMENT).addCategory(Intent.CATEGORY_OPENABLE).setType("*/*"), code); }

    @Override protected void onActivityResult(int code, int result, Intent data) {
        if (result != RESULT_OK || data == null || data.getData() == null) return;
        Uri u = data.getData();
        if (code == PICK_DISC) importDisc(u);
        else if (code == PICK_TEXTURES) importTextures(u);
        else if (code == SAVE_TEXTURES) exportTextures(u);
        else if (code == SAVE_LOG) saveLog(u);
        else if (code >= EXPORT) exportCard(code - EXPORT, u);
        else if (code >= IMPORT) importCard(code - IMPORT, u);
    }

    private static void onUi(final LauncherActivity a, final Runnable r) { a.ui.post(r); }
    /** r on whichever launcher window is open (the screen can be built again while a file is copied) */
    private interface Then { void run(LauncherActivity a); }
    private void later(final Then r) { onUi(this, new Runnable() { @Override public void run() { LauncherActivity a = shown != null ? shown : LauncherActivity.this; if (!a.isDestroyed()) r.run(a); } }); }

    private void sayDisc() { say(t("s." + info.state, info.detail), info.good() ? Look.DOT_OK : Look.DOT_BAD); }
    private void checkDisc() { checkDisc(false); }
    /** quiet: the message about the last game stays */
    private void checkDisc(final boolean quiet) {
        final File f = disc();
        if (!f.exists()) { if (!quiet) say(t("s.nodisc"), Look.DOT_INFO); return; }
        if (!quiet) say(t("s.checking"), Look.DOT_BUSY);
        new Thread() { @Override public void run() {
            Disc.Info i = new Disc.Info();
            try (FileInputStream in = new FileInputStream(f)) { i = Disc.identify(in.getChannel()); } catch (IOException e) { i.detail = String.valueOf(e.getMessage()); }
            final Disc.Info r = i;
            later(new Then() { @Override public void run(LauncherActivity a) { a.found(r, quiet && r.good()); } });
        } }.start();
    }
    private void found(Disc.Info i, boolean quiet) {
        info = i;
        Look.ART.clear();
        Look.ART.putAll(i.art);
        if (!quiet) sayDisc();
        build();
    }

    private static final class Told extends IOException { final Object[] args; Told(String key, Object... a) { super(key); args = a; } }

    private void importDisc(final Uri u) {
        if (copying) return;
        copying = true; cancel = false;
        say(t("s.checking"), Look.DOT_BUSY);
        build();
        new Thread() { @Override public void run() {
            final File dst = disc(), part = new File(dst.getPath() + ".part");
            Told err = null;
            Disc.Info i = null;
            try {
                dst.getParentFile().mkdirs();
                i = copyDisc(u, part);
                if (i.good()) { if (!part.renameTo(dst)) throw new IOException("rename"); }
            } catch (Told e) { err = e;
            } catch (Exception e) { err = new Told("s.copyerr", e.getMessage() == null ? e.toString() : e.getMessage()); }
            part.delete();
            copying = false;
            final Told x = err;
            final Disc.Info r = i;
            later(new Then() { @Override public void run(LauncherActivity a) {
                if (x == null && r.good()) { a.found(r, false); return; }
                String s = x != null ? a.t(x.getMessage(), x.args) : a.t("s." + r.state, r.detail);
                if (a.disc().exists() && info == null) a.checkDisc();
                a.say(s, x != null && x.getMessage().equals("s.cancelled") ? Look.DOT_INFO : Look.DOT_BAD);
                a.build();
            } });
        } }.start();
    }
    /** the picked file, or the image inside a compressed one, into `to`; a wrong disc is told before it is copied when it can be read in place */
    private Disc.Info copyDisc(Uri u, File to) throws Exception {
        String name = "";
        long size = -1;
        try (Cursor c = getContentResolver().query(u, null, null, null, null)) {
            if (c != null && c.moveToFirst()) {
                int a = c.getColumnIndex(OpenableColumns.DISPLAY_NAME), b = c.getColumnIndex(OpenableColumns.SIZE);
                if (a >= 0 && !c.isNull(a)) name = c.getString(a).toLowerCase(Locale.ROOT);
                if (b >= 0 && !c.isNull(b)) size = c.getLong(b);
            }
        } catch (RuntimeException ignored) { }
        int kind;
        try (InputStream in = open(u)) { kind = packed(in); }
        if (name.endsWith(".cue")) throw new Told("s.cue");
        if (kind == RAR) throw new Told("s.packed");
        if (kind == SEVEN || kind == CHD) {
            File whole = new File(to.getPath() + "1");
            try {
                String r = "noseek";
                try (ParcelFileDescriptor p = getContentResolver().openFileDescriptor(u, "r")) { if (p != null) r = unpack(p.getFd(), to, kind); } catch (IOException | RuntimeException ignored) { }
                if (r.equals("noseek")) {                            // a provider that only streams: copied first
                    try (InputStream in = open(u)) { copy(in, whole, size); }
                    r = unpack(whole, to, kind);
                }
                return unpacked(r, to);
            } finally { whole.delete(); }
        }
        if (kind == ZIP) {
            try (ZipInputStream z = new ZipInputStream(open(u))) {
                ZipEntry e;
                while ((e = z.getNextEntry()) != null) {
                    String n = e.getName().toLowerCase(Locale.ROOT);
                    if (e.isDirectory() || !(n.endsWith(".bin") || n.endsWith(".img") || n.endsWith(".iso") || n.endsWith(".chd") || n.endsWith(".7z")) || e.getSize() >= 0 && e.getSize() < 64 << 20) continue;
                    copy(z, to, e.getSize());
                    if (to.length() < 64 << 20) continue;           // an audio track
                    return unpacked("", to);
                }
            }
            throw new Told("s.nozip");
        }
        try (ParcelFileDescriptor p = getContentResolver().openFileDescriptor(u, "r")) {
            if (p != null) try (FileInputStream in = new FileInputStream(p.getFileDescriptor())) {
                if (in.getChannel().size() > 64 << 20) { Disc.Info i = Disc.identify(in.getChannel()); if (!i.good()) return i; }
            }
        } catch (IOException | RuntimeException ignored) { }        // a provider without random access: checked after the copy
        try (InputStream in = open(u)) { copy(in, to, size); }
        return checked(to);
    }
    private static final int PLAIN = 0, ZIP = 1, SEVEN = 2, CHD = 3, RAR = 4;
    private static int packed(InputStream in) throws IOException {
        byte[] b = new byte[8];
        int n = 0, k;
        while (n < 8 && (k = in.read(b, n, 8 - n)) > 0) n += k;
        String s = new String(b, "ISO-8859-1");
        return s.startsWith("PK\u0003") ? ZIP : s.startsWith("7z\u00bc\u00af") ? SEVEN : s.equals("MComprHD") ? CHD : s.startsWith("Rar!") ? RAR : PLAIN;
    }
    /** `to` was written with the result r (unpack.c); when it is a compressed image itself (a .chd in a .7z) that one is unpacked too */
    private Disc.Info unpacked(String r, File to) throws IOException {
        for (int depth = 0; ; depth++) {
            if (r.startsWith("space ")) throw new Told("s.space", r.substring(6));
            if (r.equals("cancelled")) throw new Told("s.cancelled");
            if (r.equals("none")) throw new Told("s.nozip");
            if (r.equals("method")) throw new Told("s.packed");
            if (!r.isEmpty()) throw new Told("s.unpackerr", r);
            int kind;
            try (FileInputStream in = new FileInputStream(to)) { kind = packed(in); }
            if (kind != SEVEN && kind != CHD || depth == 2) return checked(to);
            File from = new File(to.getPath() + "2");
            from.delete();
            if (!to.renameTo(from)) throw new IOException("rename");
            try { r = unpack(from, to, kind); } finally { from.delete(); }
        }
    }
    private String unpack(File from, File to, int kind) throws IOException {
        try (ParcelFileDescriptor p = ParcelFileDescriptor.open(from, ParcelFileDescriptor.MODE_READ_ONLY)) { return unpack(p.getFd(), to, kind); }
    }
    private String unpack(int fd, File to, int kind) {
        if (cancel) return "cancelled";
        final boolean[] over = {false};
        Runnable tell = new Runnable() { @Override public void run() {
            if (over[0]) return;
            if (cancel) Disc.cancelUnpack();
            LauncherActivity a = shown != null ? shown : LauncherActivity.this;
            if (!a.isDestroyed()) a.say(a.t("s.unpacking", Disc.nativePercent()), Look.DOT_BUSY);
            ui.postDelayed(this, 250);
        } };
        ui.postDelayed(tell, 250);
        try { return Disc.unpack(fd, to.getPath(), kind == CHD); } finally { over[0] = true; ui.removeCallbacks(tell); }
    }
    private InputStream open(Uri u) throws IOException {
        InputStream in = getContentResolver().openInputStream(u);
        if (in == null) throw new IOException("" + u);
        return in;
    }
    private static Disc.Info checked(File f) throws IOException { try (FileInputStream in = new FileInputStream(f)) { return Disc.identify(in.getChannel()); } }
    private void copy(InputStream in, File to, final long size) throws IOException {
        long free = to.getParentFile().getUsableSpace(), room = (size > 0 ? size : 0) + (32L << 20), done = 0;
        if (free < room) throw new Told("s.space", ((room - free) >> 20) + 1);
        byte[] b = new byte[1 << 18];
        long told = 0;
        try (FileOutputStream o = new FileOutputStream(to)) {
            int n;
            while ((n = in.read(b)) > 0) {
                if (cancel) throw new Told("s.cancelled");
                o.write(b, 0, n);
                done += n;
                if (System.currentTimeMillis() - told > 250) {
                    told = System.currentTimeMillis();
                    final long d = done;
                    later(new Then() { @Override public void run(LauncherActivity a) { if (copying) a.say(size > 0 ? a.t("s.copying", d * 100 / size) : a.t("s.copyingmb", d >> 20), Look.DOT_BUSY); } });
                }
            }
            o.getFD().sync();
        }
    }

    private void importCard(final int n, Uri u) {
        try {
            byte[] b = new byte[CARD_SIZE + 0xF40 + 1];
            int len = 0, k;
            try (InputStream in = open(u)) { while (len < b.length && (k = in.read(b, len, b.length - len)) > 0) len += k; }
            int off = len == CARD_SIZE + 0xF40 && new String(b, 0, 11, "ISO-8859-1").equals("123-456-STD") ? 0xF40 : 0;      // DexDrive
            if (len - off != CARD_SIZE || b[off] != 'M' || b[off + 1] != 'C') { Ask.show(this, t("s.badcard"), null, t("ok"), null, null, null); return; }
            final byte[] card = Arrays.copyOfRange(b, off, off + CARD_SIZE);
            final File f = new File(saves(), CARDS[n]);
            Runnable put = new Runnable() { @Override public void run() {
                try {
                    saves().mkdirs();
                    int i = 1;
                    while (new File(f.getPath() + ".bak" + i).exists()) i++;
                    if (f.exists() && !f.renameTo(new File(f.getPath() + ".bak" + i))) throw new IOException(f.getName());
                    try (OutputStream o = new FileOutputStream(f)) { o.write(card); }
                    build();
                    Ask.show(LauncherActivity.this, t("s.imported", n + 1), null, t("ok"), null, null, null);
                } catch (IOException e) { Ask.show(LauncherActivity.this, t("s.copyerr", e.getMessage()), null, t("ok"), null, null, null); }
            } };
            if (f.exists()) Ask.show(this, t("q.replace", n + 1), null, t("yes"), put, t("no"), null); else put.run();
        } catch (IOException | RuntimeException e) { Ask.show(this, t("s.copyerr", e.getMessage()), null, t("ok"), null, null, null); }
    }
    private void exportCard(int n, Uri u) {
        try (InputStream in = new FileInputStream(new File(saves(), CARDS[n])); OutputStream o = getContentResolver().openOutputStream(u)) {
            byte[] b = new byte[1 << 16];
            int k;
            while ((k = in.read(b)) > 0) o.write(b, 0, k);
            Ask.show(this, t("s.exported", n + 1), null, t("ok"), null, null, null);
        } catch (IOException | RuntimeException e) { Ask.show(this, t("s.copyerr", e.getMessage()), null, t("ok"), null, null, null); }
    }

    // ---------------------------------------------------------------------------------------- the game
    private void play() {
        if (info == null || !info.good() || copying) return;
        saves().mkdirs();
        List<String> a = new ArrayList<>(Arrays.asList("--disc", disc().getPath(), "--save-dir", saves().getPath()));
        String shape = prefs.getString("shape", "auto");
        if (shape.equals("auto")) {
            Point p = new Point();
            getWindowManager().getDefaultDisplay().getRealSize(p);
            shape = Math.max(p.x, p.y) + ":" + Math.min(p.x, p.y);
        }
        String[] wh = shape.split(":");
        if (Integer.parseInt(wh[0]) * 3 > Integer.parseInt(wh[1]) * 4) { a.add("--widescreen"); a.add(shape); }
        int plain = a.size();
        String shader = prefs.getString("shader", "");
        new Shaders(getFilesDir()).args(shader, prefs.getString("shp:" + shader, ""), a);
        if (a.size() == plain && !filter().equals("sharp")) { a.add("--filter"); a.add(filter()); }
        if (prefs.getInt("res", 1) > 1) { a.add("--internal-res"); a.add("" + prefs.getInt("res", 1)); }
        if (prefs.getBoolean("fps60", false)) a.add("--fps60");
        if (prefs.getBoolean("rewind", false)) { a.add("--rewind-mb"); a.add("64"); }
        if (prefs.getBoolean("textures", false) && textures().isDirectory()) { a.add("--texture-pack"); a.add(textures().getPath()); }
        if (prefs.getBoolean("dump_textures", false)) { a.add("--dump-textures"); a.add(dumped().getPath()); }
        a.add("--rumble"); a.add("" + prefs.getInt("rumble", 100));
        if (prefs.getBoolean("debug_menu", false)) a.add("--debug-menu");
        StringBuilder cheats = new StringBuilder();
        for (String[] k : CHEATS) if (prefs.getBoolean(k[0], false)) cheats.append(cheats.length() > 0 ? "," : "").append(k[1]);
        if (cheats.length() > 0) { a.add("--cheats"); a.add(cheats.toString()); }
        for (String o : prefs.getString("options", "").trim().split("\\s+")) if (!o.isEmpty()) a.add(o);
        Logs.ended(this).delete();
        Logs.write(Logs.running(this), "1", false);
        Logs.write(Logs.log(this), Logs.device(this) + "[app] " + android.text.TextUtils.join(" ", a) + "\n", false);
        startActivity(new Intent(this, GameActivity.class).putExtra(GameActivity.ARGS, a.toArray(new String[0])).putExtra(GameActivity.PADMAP, prefs.getString("padmap", ""))
                .putExtra(GameActivity.TOUCH, prefs.getString("touch", "auto")).putExtra(GameActivity.STYLE, prefs.getInt("touch_style", 0))
                .putExtra(GameActivity.ALPHA, prefs.getInt("touch_alpha", 60)).putExtra(GameActivity.SIZE, prefs.getInt("touch_size", 100))
                .putExtra(GameActivity.LAYOUT, prefs.getString("touch_layout", "")).putExtra(GameActivity.LANG, lang).putExtra(GameActivity.REWIND, prefs.getBoolean("rewind", false)));
    }
}
