package io.github.tomba2.port;

import android.app.Activity;
import android.content.SharedPreferences;
import android.graphics.drawable.ColorDrawable;
import android.os.Bundle;
import android.text.Editable;
import android.text.InputFilter;
import android.text.InputType;
import android.text.TextWatcher;
import android.view.Gravity;
import android.view.View;
import android.view.ViewGroup;
import android.widget.BaseAdapter;
import android.widget.EditText;
import android.widget.FrameLayout;
import android.widget.LinearLayout;
import android.widget.ListView;
import android.widget.TextView;

import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.IOException;
import java.util.ArrayList;
import java.util.List;
import java.util.Locale;

/** The saved-game editor (launcher: Play > "Edit"), the PC launcher's tools/launcher_saves.py. */
public class SaveEditActivity extends Activity {
    static final String CARD = "card", DISC = "disc";
    private static final int[] STATES = {Look.MUTED, Look.ACCENT, 0xff7fe34b};
    private int lang, at, tab;
    private File file;
    private byte[] card;
    private SaveGame.Names names;
    private List<SaveGame> saves = new ArrayList<>();
    private FrameLayout body;
    private Look.Btn which;
    private final Look.Btn[] tabs = new Look.Btn[3];

    private String t(String k, Object... a) { return Text.get(lang, k, a); }

    @Override protected void onCreate(Bundle b) {
        super.onCreate(b);
        SharedPreferences prefs = getSharedPreferences("launcher", MODE_PRIVATE);
        lang = Text.lang(prefs);
        file = new File(String.valueOf(getIntent().getStringExtra(CARD)));
        String problem = null;
        try (FileInputStream in = new FileInputStream(String.valueOf(getIntent().getStringExtra(DISC)))) {
            byte[] exe = Disc.mainExe(in.getChannel());
            if (Disc.demo(exe)) problem = t("s.editdemo"); else names = new SaveGame.Names(exe);
            card = new byte[SaveGame.CARD];
            int n = 0, k;
            try (FileInputStream c = new FileInputStream(file)) { while (n < card.length && (k = c.read(card, n, card.length - n)) > 0) n += k; }
            saves = SaveGame.of(card);
            if (problem == null && saves.isEmpty()) problem = t("s.nosaves");
        } catch (IOException | RuntimeException e) { problem = t("s.copyerr", e.getMessage()); }
        LinearLayout l = new LinearLayout(this);
        l.setOrientation(LinearLayout.VERTICAL);
        l.setBackgroundColor(Look.BG);
        int d = Look.px(this, 1);
        l.setPadding(16 * d, 10 * d, 16 * d, 10 * d);
        setContentView(l);
        Immersive.hideBars(getWindow());
        if (problem != null) {
            Ask.show(this, problem, null, t("ok"), null, null, new Runnable() { @Override public void run() { finish(); } });
            return;
        }
        which = new Look.Btn(this, "", Look.Btn.KEY, new View.OnClickListener() { @Override public void onClick(View v) { at = (at + 1) % saves.size(); show(); } });
        l.addView(Look.row(this, 8, which, new Look.Space(this), new Look.Btn(this, t("b.cancel"), Look.Btn.NORMAL, new View.OnClickListener() { @Override public void onClick(View v) { onBackPressed(); } }),
                new Look.Btn(this, t("e.write"), Look.Btn.NORMAL, new View.OnClickListener() { @Override public void onClick(View v) { write(); } })), new LinearLayout.LayoutParams(-1, -2));
        TextView hint = Look.text(this, t("e.hint"), 12.5f, Look.MUTED);
        l.addView(hint);
        LinearLayout r = new LinearLayout(this);
        for (int i = 0; i < 3; i++) {
            final int n = i;
            tabs[i] = new Look.Btn(this, t(new String[]{"e.tomba", "e.items", "e.events"}[i]), Look.Btn.SEG, new View.OnClickListener() { @Override public void onClick(View v) { tab = n; show(); } });
            LinearLayout.LayoutParams p = new LinearLayout.LayoutParams(-2, -2);
            p.rightMargin = 5 * d;
            r.addView(tabs[i], p);
        }
        r.setPadding(0, 6 * d, 0, 6 * d);
        l.addView(r);
        body = new FrameLayout(this);
        l.addView(body, new LinearLayout.LayoutParams(-1, 0, 1));
        show();
    }
    @Override public void onWindowFocusChanged(boolean on) { super.onWindowFocusChanged(on); if (on) Immersive.hideBars(getWindow()); }

    private boolean changed() { for (SaveGame s : saves) if (s.changed) return true; return false; }
    @Override public void onBackPressed() {
        if (!changed()) { finish(); return; }
        Ask.show(this, t("e.leave"), null, t("yes"), new Runnable() { @Override public void run() { finish(); } }, t("no"), null);
    }

    private void show() {
        SaveGame s = saves.get(at);
        int m = s.seconds();
        which.setText(t("e.save", String.format(Locale.ROOT, "%02d", s.block), String.format(Locale.ROOT, "%d:%02d:%02d", m / 3600, m / 60 % 60, m % 60), s.ap()) + (saves.size() > 1 ? "  ▸" : ""));
        for (int i = 0; i < 3; i++) tabs[i].choose(i == tab);
        body.removeAllViews();
        if (tab == 0) { body.addView(tomba(s)); return; }
        final List<Integer> ids = new ArrayList<>();
        String[] all = tab == 1 ? names.items : names.events;
        for (int i = 0; i < all.length; i++) if (all[i] != null) ids.add(i);
        ListView v = new ListView(this);
        v.setDivider(new ColorDrawable(Look.LINE));
        v.setDividerHeight(1);
        v.setItemsCanFocus(true);
        v.setAdapter(new BaseAdapter() {
            @Override public int getCount() { return ids.size(); }
            @Override public Object getItem(int i) { return ids.get(i); }
            @Override public long getItemId(int i) { return ids.get(i); }
            @Override public View getView(int i, View old, ViewGroup g) { return tab == 1 ? item(ids.get(i)) : event(ids.get(i)); }
        });
        body.addView(v, new FrameLayout.LayoutParams(-1, -1));
    }

    private View line(String name, View... right) {
        LinearLayout r = new LinearLayout(this);
        r.setGravity(Gravity.CENTER_VERTICAL);
        r.setPadding(0, Look.px(this, 2), Look.px(this, 6), Look.px(this, 2));
        r.addView(Look.text(this, name, 15, Look.TEXT), new LinearLayout.LayoutParams(0, -2, 1));
        for (View v : right) r.addView(v);
        return r;
    }
    private interface Number { int get(); void set(int v); }
    /** [-] n [+]; a long press goes ten at a time */
    private View stepper(String name, final int low, final int high, final Number n) {
        final TextView v = Look.text(this, "", 15, Look.TEXT);
        v.setGravity(Gravity.CENTER);
        v.setMinWidth(Look.px(this, 44));
        final Look.Btn[] b = new Look.Btn[2];
        final Runnable show = new Runnable() { @Override public void run() {
            v.setText(String.valueOf(n.get()));
            v.setTextColor(n.get() > 0 ? Look.TEXT : Look.FAINT);
            b[0].setEnabled(n.get() > low);
            b[1].setEnabled(n.get() < high);
        } };
        for (int i = 0; i < 2; i++) {
            final int d = i == 0 ? -1 : 1;
            b[i] = new Look.Btn(this, i == 0 ? "−" : "+", Look.Btn.KEY, new View.OnClickListener() { @Override public void onClick(View w) { n.set(Math.max(low, Math.min(high, n.get() + d))); show.run(); } });
            b[i].setMinWidth(Look.px(this, 48));
            b[i].setOnLongClickListener(new View.OnLongClickListener() { @Override public boolean onLongClick(View w) { n.set(Math.max(low, Math.min(high, n.get() + 10 * d))); show.run(); return true; } });
        }
        show.run();
        return line(name, b[0], v, b[1]);
    }
    private View item(final int i) {
        final SaveGame s = saves.get(at);
        // a weapon or clothes: one is enough
        return stepper(names.items[i], 0, Math.max(s.item(i), names.kinds[i] == 0 ? 1 : 99), new Number() {
            @Override public int get() { return s.item(i); }
            @Override public void set(int v) { s.item(i, v, names.kinds); }
        });
    }
    private View event(final int i) {
        final SaveGame s = saves.get(at);
        final Look.Btn b = new Look.Btn(this, t("e.state" + s.event(i)), Look.Btn.KEY, null);
        b.setTextColor(STATES[s.event(i)]);
        b.setMinWidth(Look.px(this, 140));
        b.setOnClickListener(new View.OnClickListener() { @Override public void onClick(View v) {
            s.event(i, (s.event(i) + 1) % 3);
            b.setText(t("e.state" + s.event(i)));
            b.setTextColor(STATES[s.event(i)]);
        } });
        return line(names.events[i], b);
    }
    private View tomba(final SaveGame s) {
        LinearLayout l = new LinearLayout(this);
        l.setOrientation(LinearLayout.VERTICAL);
        EditText e = new EditText(this);
        e.setInputType(InputType.TYPE_CLASS_NUMBER);
        e.setImeOptions(android.view.inputmethod.EditorInfo.IME_FLAG_NO_EXTRACT_UI);
        e.setFilters(new InputFilter[]{new InputFilter.LengthFilter(7)});
        e.setText(String.valueOf(s.ap()));
        e.setTextColor(Look.TEXT);
        e.setTextSize(15);
        e.setGravity(Gravity.END);
        e.setMinWidth(Look.px(this, 140));
        android.graphics.drawable.GradientDrawable field = new android.graphics.drawable.GradientDrawable();
        field.setColor(0xff14110d);
        field.setCornerRadius(Look.dp(this, 5));
        field.setStroke(Look.px(this, 1.5f), 0xff6b5a35);
        e.setBackground(field);
        e.setPadding(Look.px(this, 10), Look.px(this, 6), Look.px(this, 10), Look.px(this, 6));
        e.addTextChangedListener(new TextWatcher() {
            @Override public void beforeTextChanged(CharSequence c, int a, int b, int k) { }
            @Override public void onTextChanged(CharSequence c, int a, int b, int k) { }
            @Override public void afterTextChanged(Editable c) { s.ap(c.length() == 0 ? 0 : Integer.parseInt(c.toString())); }
        });
        l.addView(line(t("e.ap"), e));
        l.addView(stepper(t("e.vitality"), 1, SaveGame.MAX_VITALITY, new Number() {
            @Override public int get() { return s.vitality(); }
            @Override public void set(int v) { s.vitality(v); }
        }));
        return l;
    }

    private void write() {
        if (!changed()) { finish(); return; }
        for (SaveGame s : saves) if (s.changed) s.finish();
        try {
            int i = 1;
            while (new File(file.getPath() + ".bak" + i).exists()) i++;
            File fresh = new File(file.getPath() + ".tmp");
            try (FileOutputStream o = new FileOutputStream(fresh)) { o.write(card); o.getFD().sync(); }
            if (!file.renameTo(new File(file.getPath() + ".bak" + i)) || !fresh.renameTo(file)) throw new IOException(file.getName());
            finish();
        } catch (IOException e) { Ask.show(this, t("s.copyerr", e.getMessage()), null, t("ok"), null, null, null); }
    }
}
