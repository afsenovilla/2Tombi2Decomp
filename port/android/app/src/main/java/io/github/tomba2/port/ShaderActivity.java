package io.github.tomba2.port;

import android.app.Activity;
import android.content.SharedPreferences;
import android.graphics.Bitmap;
import android.graphics.drawable.ColorDrawable;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.text.Editable;
import android.text.InputType;
import android.text.TextWatcher;
import android.view.Gravity;
import android.view.View;
import android.view.ViewGroup;
import android.widget.BaseAdapter;
import android.widget.EditText;
import android.widget.ImageView;
import android.widget.LinearLayout;
import android.widget.ListView;
import android.widget.ScrollView;
import android.widget.SeekBar;
import android.widget.TextView;

import java.io.DataInputStream;
import java.io.File;
import java.io.FileInputStream;
import java.io.IOException;
import java.util.ArrayList;
import java.util.List;
import java.util.Locale;
import java.util.Map;

/** The shader picker (launcher: Graphics > Shaders), the PC launcher's tools/launcher_shaders.py.  The previews are made from
 *  the last picture of the game that was played (tomba2_view.c keeps it in STILL). */
public class ShaderActivity extends Activity {
    static native int render(String preset, String params, int[] in, int w, int h, int[] out, int W, int H);
    static final String STILL = "shaders/still.raw";

    private static volatile String loading;                 // the download's progress, null: none runs
    private static ShaderActivity shown;
    private int lang;
    private SharedPreferences prefs;
    private Shaders shaders;
    private String choice;
    private List<String> all = new ArrayList<>();
    private final List<String> rows = new ArrayList<>();        // a choice, or "#" and a heading
    private String words = "";
    private ListView list;
    private ImageView picture;
    private TextView note, title, about, hint;
    private LinearLayout params;
    private Look.Btn get, hari, star;
    private final Handler ui = new Handler(Looper.getMainLooper());
    private int[] still;
    private int stillW, stillH;

    private String t(String k, Object... a) { return Text.get(lang, k, a); }

    @Override protected void onCreate(Bundle b) {
        super.onCreate(b);
        prefs = getSharedPreferences("launcher", MODE_PRIVATE);
        lang = Text.lang(prefs);
        shaders = new Shaders(getFilesDir());
        choice = prefs.getString("shader", "");
        loadStill();
        int d = Look.px(this, 1);
        LinearLayout l = new LinearLayout(this);
        l.setOrientation(LinearLayout.VERTICAL);
        l.setBackgroundColor(Look.BG);
        l.setPadding(16 * d, 10 * d, 16 * d, 10 * d);
        get = new Look.Btn(this, "", Look.Btn.NORMAL, new View.OnClickListener() { @Override public void onClick(View v) { download(false); } });
        hari = new Look.Btn(this, t("b.hari"), Look.Btn.NORMAL, new View.OnClickListener() { @Override public void onClick(View v) { download(true); } });
        l.addView(Look.row(this, 8, get, hari, new Look.Space(this), new Look.Btn(this, t("edit.done"), Look.Btn.NORMAL, new View.OnClickListener() { @Override public void onClick(View v) { finish(); } })));
        note = Look.text(this, t("l.shhint"), 12.5f, Look.MUTED);
        l.addView(note);

        LinearLayout cols = new LinearLayout(this);
        LinearLayout left = new LinearLayout(this);
        left.setOrientation(LinearLayout.VERTICAL);
        EditText e = new EditText(this);
        e.setSingleLine(true);
        e.setInputType(InputType.TYPE_CLASS_TEXT | InputType.TYPE_TEXT_FLAG_NO_SUGGESTIONS);
        e.setImeOptions(android.view.inputmethod.EditorInfo.IME_FLAG_NO_EXTRACT_UI);
        e.setTextSize(14);
        e.setTextColor(Look.TEXT);
        e.setHintTextColor(Look.FAINT);
        e.setHint(t("e.search"));
        android.graphics.drawable.GradientDrawable field = new android.graphics.drawable.GradientDrawable();
        field.setColor(0xff14110d);
        field.setCornerRadius(Look.dp(this, 5));
        field.setStroke(Look.px(this, 1.5f), 0xff6b5a35);
        e.setBackground(field);
        e.setPadding(10 * d, 6 * d, 10 * d, 6 * d);
        e.addTextChangedListener(new TextWatcher() {
            @Override public void beforeTextChanged(CharSequence s, int a, int c, int k) { }
            @Override public void onTextChanged(CharSequence s, int a, int c, int k) { }
            @Override public void afterTextChanged(Editable s) { words = s.toString().toLowerCase(Locale.ROOT).trim(); fill(false); }
        });
        left.addView(e, new LinearLayout.LayoutParams(-1, -2));
        list = new ListView(this);
        list.setDivider(new ColorDrawable(Look.LINE));
        list.setDividerHeight(1);
        list.setFastScrollEnabled(true);
        list.setItemsCanFocus(true);
        list.setAdapter(adapter);
        left.addView(list, new LinearLayout.LayoutParams(-1, 0, 1));
        cols.addView(left, new LinearLayout.LayoutParams(0, -1, 2));

        ScrollView sc = new ScrollView(this);
        LinearLayout right = new LinearLayout(this);
        right.setOrientation(LinearLayout.VERTICAL);
        picture = new ImageView(this);
        picture.setAdjustViewBounds(true);
        picture.setScaleType(ImageView.ScaleType.FIT_CENTER);
        picture.setBackgroundColor(0xff000000);
        right.addView(picture, new LinearLayout.LayoutParams(-1, -2));
        hint = Look.text(this, "", 13.5f, Look.MUTED);
        right.addView(hint);
        title = Look.text(this, "", 16, Look.TEXT);
        title.setTypeface(Look.BOLD);
        star = new Look.Btn(this, "", Look.Btn.KEY, new View.OnClickListener() { @Override public void onClick(View v) {
            List<String> f = favourites();
            if (!f.remove(choice)) f.add(choice);
            prefs.edit().putString("shader_favs", android.text.TextUtils.join("\n", f)).apply();
            fill(false);
            showChoice(false);
        } });
        right.addView(Look.row(this, 8, title, new Look.Space(this), star));
        about = Look.text(this, "", 13.5f, Look.MUTED);
        right.addView(about);
        params = new LinearLayout(this);
        params.setOrientation(LinearLayout.VERTICAL);
        right.addView(params);
        sc.addView(right);
        LinearLayout.LayoutParams rp = new LinearLayout.LayoutParams(0, -1, 3);
        rp.leftMargin = 14 * d;
        cols.addView(sc, rp);
        LinearLayout.LayoutParams cp = new LinearLayout.LayoutParams(-1, 0, 1);
        cp.topMargin = 6 * d;
        l.addView(cols, cp);
        setContentView(l);
        Immersive.hideBars(getWindow());
        readPack();
    }
    @Override public void onWindowFocusChanged(boolean on) { super.onWindowFocusChanged(on); if (on) Immersive.hideBars(getWindow()); }
    @Override protected void onResume() { super.onResume(); shown = this; }
    @Override protected void onDestroy() { if (shown == this) shown = null; super.onDestroy(); }

    // ---- the pack
    private void readPack() {
        get.setText(t(shaders.ready() ? "b.shredl" : "b.shdl"));
        get.setEnabled(loading == null);
        hari.setEnabled(loading == null);
        hari.setVisibility(shaders.ready() ? View.VISIBLE : View.GONE);
        if (loading != null) note.setText(t("s.shdl", loading));
        fill(true);
        showChoice(true);
        new Thread() { @Override public void run() {                 // some 1500 folders and files
            final List<String> l = shaders.ready() ? shaders.all() : new ArrayList<String>();
            ui.post(new Runnable() { @Override public void run() { all = l; fill(true); } });
        } }.start();
    }
    private void download(final boolean extra) {
        if (loading != null) return;
        loading = "";
        readPack();
        final Shaders s = shaders;
        new Thread() { @Override public void run() {
            String error = null;
            Shaders.Progress p = new Shaders.Progress() {
                private long last = -1;
                @Override public synchronized void at(long done, long total, boolean unpacking) {
                    long n = total > 0 ? done * 100 / total : 100;
                    if (n == last) return;
                    last = n;
                    loading = n + " %";
                    later(false, null);
                }
            };
            try { if (extra) s.downloadHari(p); else s.download(p); } catch (Exception e) { error = e.getMessage() == null ? e.toString() : e.getMessage(); }
            loading = null;
            later(true, error);
        } }.start();
    }
    private void later(final boolean over, final String error) {
        ui.post(new Runnable() { @Override public void run() {
            ShaderActivity a = shown;
            if (a == null || a.isDestroyed()) return;
            if (!over) { if (loading != null) a.note.setText(a.t("s.shdl", loading)); return; }
            a.shaders.paramCache.clear();
            a.readPack();
            a.note.setText(error != null ? a.t("s.shfail", error) : a.t("s.shok"));
        } });
    }

    // ---- the list
    private List<String> favourites() {
        List<String> f = new ArrayList<>();
        for (String s : prefs.getString("shader_favs", "").split("\n")) if (!s.isEmpty()) f.add(s);
        return f;
    }
    private void add(String heading, List<String> cs) {
        List<String> found = new ArrayList<>();
        for (String c : cs) {
            String n = (Shaders.name(c) + " " + c).toLowerCase(Locale.ROOT);
            boolean fits = shaders.file(c) != null;
            for (String w : words.split("\\s+")) fits &= n.contains(w);
            if (fits) found.add(c);
        }
        if (!found.isEmpty()) { rows.add("#" + heading); rows.addAll(found); }
    }
    private void fill(boolean scroll) {
        rows.clear();
        rows.add("");
        add(t("l.shfavs"), favourites());
        List<String> picks = new ArrayList<>();
        for (Shaders.Pick p : Shaders.CURATED) picks.add("cur:" + p.id);
        add(t("l.shcur"), picks);
        add(t("l.shall"), all);
        adapter.notifyDataSetChanged();
        int at = rows.indexOf(choice);
        if (scroll && at > 3) list.setSelection(at - 2);
    }
    private final BaseAdapter adapter = new BaseAdapter() {
        @Override public int getCount() { return rows.size(); }
        @Override public Object getItem(int i) { return rows.get(i); }
        @Override public long getItemId(int i) { return i; }
        @Override public int getViewTypeCount() { return 1; }
        @Override public boolean areAllItemsEnabled() { return false; }
        @Override public boolean isEnabled(int i) { return false; }          // the rows are buttons themselves
        @Override public View getView(int i, View old, ViewGroup g) {
            final String c = rows.get(i);
            boolean head = c.startsWith("#");
            TextView v = Look.text(ShaderActivity.this, head ? c.substring(1) : c.isEmpty() ? t("sh.off") : Shaders.name(c), head ? 16 : 14.5f,
                    head ? Look.TABS[1] : c.equals(choice) ? 0xff1b1a18 : Look.TEXT);
            int d = Look.px(ShaderActivity.this, 1);
            v.setPadding(8 * d, (head ? 8 : 11) * d, 8 * d, (head ? 4 : 11) * d);
            if (head) { v.setTypeface(Look.TITLE); return v; }
            android.graphics.drawable.StateListDrawable s = new android.graphics.drawable.StateListDrawable();
            s.addState(new int[]{android.R.attr.state_focused}, new ColorDrawable(c.equals(choice) ? 0xffb9ff8a : 0xff4a4234));
            s.addState(new int[]{}, new ColorDrawable(c.equals(choice) ? Look.TABS[1] : 0));
            v.setBackground(s);
            v.setFocusable(true);
            v.setOnClickListener(new View.OnClickListener() { @Override public void onClick(View w) {
                choice = c;
                prefs.edit().putString("shader", c).apply();
                adapter.notifyDataSetChanged();
                showChoice(true);
            } });
            return v;
        }
    };

    // ---- the choice
    private String key() { return "shp:" + choice; }
    private void showChoice(boolean all) {
        boolean off = choice.isEmpty() || shaders.file(choice) == null;
        title.setText(off ? t("sh.off") : Shaders.name(choice));
        about.setText(t(off ? "shd.off" : choice.startsWith("cur:") ? "shd." + choice.substring(4) : "shd.any"));
        star.setVisibility(off ? View.GONE : View.VISIBLE);
        star.setText(t(favourites().contains(choice) ? "l.shunfav" : "l.shfav"));
        if (!all) return;
        params.removeAllViews();
        final Map<String, Double> own = Shaders.parseUser(prefs.getString(key(), ""));
        List<Shaders.Param> ps = off ? new ArrayList<Shaders.Param>() : shaders.params(choice);
        if (!off && ps.isEmpty()) params.addView(Look.text(this, t("l.shnoparams"), 13.5f, Look.MUTED));
        for (final Shaders.Param p : ps) {
            if (p.max <= p.min) { params.addView(Look.text(this, p.label, 13.5f, Look.TABS[1])); continue; }
            double now = own.containsKey(p.name) ? own.get(p.name) : p.dflt;
            final TextView v = Look.text(this, p.label + ":  " + Shaders.num(now), 14, Look.TEXT);
            params.addView(v);
            SeekBar s = new SeekBar(this);
            s.setMax((int) Math.max(1, Math.round((p.max - p.min) / p.step)));
            s.setProgress((int) Math.round((now - p.min) / p.step));
            s.setOnSeekBarChangeListener(new SeekBar.OnSeekBarChangeListener() {
                @Override public void onProgressChanged(SeekBar b, int n, boolean user) {
                    if (!user) return;
                    double x = Math.min(p.max, p.min + n * p.step);
                    v.setText(p.label + ":  " + Shaders.num(x));
                    if (Math.abs(x - p.dflt) < p.step / 4) own.remove(p.name); else own.put(p.name, x);
                    if (own.isEmpty()) prefs.edit().remove(key()).apply(); else prefs.edit().putString(key(), Shaders.formatUser(own)).apply();
                    want();
                }
                @Override public void onStartTrackingTouch(SeekBar b) { }
                @Override public void onStopTrackingTouch(SeekBar b) { }
            });
            params.addView(s, new LinearLayout.LayoutParams(-1, -2));
        }
        if (!ps.isEmpty()) params.addView(Look.row(this, 0, new Look.Space(this), new Look.Btn(this, t("b.restore"), Look.Btn.NORMAL, new View.OnClickListener() { @Override public void onClick(View w) {
            prefs.edit().remove(key()).apply();
            showChoice(true);
        } })));
        want();
    }

    // ---- the preview: one at a time, the newest wish next
    private void loadStill() {
        try (DataInputStream in = new DataInputStream(new java.io.BufferedInputStream(new FileInputStream(new File(getFilesDir(), STILL)), 1 << 16))) {
            int w = Integer.reverseBytes(in.readInt()), h = Integer.reverseBytes(in.readInt());
            if (w < 1 || h < 1 || w > 4096 || h > 4096) return;
            byte[] b = new byte[w * h * 3];
            in.readFully(b);
            int[] p = new int[w * h];
            for (int i = 0; i < p.length; i++) p[i] = 0xff000000 | (b[i * 3] & 255) << 16 | (b[i * 3 + 1] & 255) << 8 | b[i * 3 + 2] & 255;
            still = p; stillW = w; stillH = h;
        } catch (IOException ignored) { }
    }
    private boolean making, again;
    private void want() {
        if (still == null) { hint.setText(t("l.shnostill")); picture.setVisibility(View.GONE); return; }
        if (making) { again = true; return; }
        making = true;
        if (picture.getDrawable() == null) hint.setText(t("l.shbusy"));
        final File f = shaders.file(choice);
        final String own = prefs.getString(key(), "");
        final int H = 480, W = 640;
        new Thread() { @Override public void run() {
            final int[] out = new int[W * H];
            int r;
            try { System.loadLibrary("shader"); r = render(f == null ? "" : f.getPath(), own, still, stillW, stillH, out, W, H); } catch (UnsatisfiedLinkError e) { r = -1; }
            final int rc = r;
            ui.post(new Runnable() { @Override public void run() {
                making = false;
                if (isDestroyed()) return;
                if (again) { again = false; want(); return; }
                hint.setText(rc == 0 ? "" : t("l.shprevfail"));
                if (rc >= 0) picture.setImageBitmap(Bitmap.createBitmap(out, W, H, Bitmap.Config.ARGB_8888));
            } });
        } }.start();
    }
}
