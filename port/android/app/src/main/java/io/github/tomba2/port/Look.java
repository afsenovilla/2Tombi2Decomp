package io.github.tomba2.port;

import android.content.Context;
import android.graphics.Bitmap;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.LinearGradient;
import android.graphics.Paint;
import android.graphics.Path;
import android.graphics.Rect;
import android.graphics.RectF;
import android.graphics.Shader;
import android.graphics.Typeface;
import android.view.Gravity;
import android.view.View;
import android.view.ViewGroup;
import android.widget.LinearLayout;
import android.widget.TextView;

import java.util.HashMap;
import java.util.Map;
import java.util.Random;

/** The look of the launcher, that of the PC one (tools/launcher_look.py): Tomba! 2's pause menu (parchment, lettered tabs,
 *  the dark panel, the wooden help box) painted in code.  No picture of the game is here: the few sprites shown are read
 *  from the player's disc (MenuArt). */
final class Look {
    static final int PARCHMENT = 0xfff6e3a0, PARCHMENT_DARK = 0xffd8b968, WOOD = 0xffa98544, WOOD_DARK = 0xff7a5a28, EDGE = 0xff3f2c10,
            BG = 0xff1b1a18, CARD = 0xff2a2721, LINE = 0xff4a4234, TEXT = 0xfff3ead2, MUTED = 0xffb8ac8c, FAINT = 0xff7d745f,
            ACCENT = 0xffd9a441, INPUT = 0xff100f0d, INPUT_LINE = 0xff6a5c40, CURSOR = 0xffff3fb0, WARN = 0xffff8a7a;
    static final int[] TABS = {0xffffd52e, 0xff7fe34b, 0xff55c8ff, 0xffff6fb5, 0xffff9a3c};
    static final int DOT_OK = 0xff5fd23c, DOT_BAD = 0xffff5a4a, DOT_BUSY = 0xffffb02e, DOT_INFO = 0xffa89c7c;
    /** port/fonts, in the app's assets: Chewy for titles, Grandstander for the rest */
    static Typeface TITLE, BOLD, PLAIN;
    static void fonts(Context c) {
        if (TITLE != null) return;
        PLAIN = Typeface.createFromAsset(c.getAssets(), "Grandstander-Regular.ttf");
        BOLD = Typeface.createFromAsset(c.getAssets(), "Grandstander-Bold.ttf");
        TITLE = Typeface.createFromAsset(c.getAssets(), "Chewy-Regular.ttf");
    }

    /** the sprites of the player's disc by name (MenuArt.SPRITES), empty until it is read */
    static final Map<String, Bitmap> ART = new HashMap<>();

    private Look() { }

    static float dp(Context c, float v) { return v * c.getResources().getDisplayMetrics().density; }
    static int px(Context c, float v) { return Math.round(dp(c, v)); }

    private static int scale(int color, float k) {       // k < 1 darker, k > 1 lighter
        float[] h = new float[3];
        Color.colorToHSV(color, h);
        h[2] *= k;
        if (h[2] > 1) { h[1] = Math.max(0, h[1] - (h[2] - 1)); h[2] = 1; }
        return Color.HSVToColor(h);
    }

    /** text as the game's menu letters: fat, light at the top, with a dark outline; shrunk to the width of r */
    static void lettering(Canvas c, RectF r, String text, int color, float size) {
        Paint p = new Paint(Paint.ANTI_ALIAS_FLAG);
        size *= 1.12f;                                       // a narrow face with small letters
        p.setTypeface(TITLE);
        p.setTextSize(size);
        float w = p.measureText(text), room = r.width() - size * 0.5f;
        if (w > room) { size *= room / w; p.setTextSize(size); w = p.measureText(text); }
        Paint.FontMetrics m = p.getFontMetrics();
        float x = r.centerX() - w / 2, y = r.centerY() - (m.ascent + m.descent) / 2;
        Path path = new Path();
        p.getTextPath(text, 0, text.length(), x, y, path);
        Paint q = new Paint(Paint.ANTI_ALIAS_FLAG);
        q.setStyle(Paint.Style.STROKE);
        q.setStrokeJoin(Paint.Join.ROUND);
        q.setStrokeWidth(size / 4.2f);
        q.setColor(scale(color, 0.24f));
        c.save();
        c.translate(0, size * 0.06f);
        c.drawPath(path, q);
        c.restore();
        RectF b = new RectF();
        path.computeBounds(b, true);
        q.setStyle(Paint.Style.FILL);
        q.setShader(new LinearGradient(0, b.top, 0, b.bottom, new int[]{scale(color, 1.65f), color, scale(color, 0.74f)}, null, Shader.TileMode.CLAMP));
        c.drawPath(path, q);
    }

    /** the outline of a sheet with small tears on the given sides (always the same for a size and a seed) */
    private static Path torn(RectF r, int seed, float depth, float step, String sides, float dp) {
        Random rnd = new Random(seed);
        Path path = new Path();
        path.moveTo(r.left, r.top);
        side(path, rnd, r.left, r.top, r.right, r.top, 0, 1, sides.indexOf('t') >= 0, depth, step, dp);
        side(path, rnd, r.right, r.top, r.right, r.bottom, -1, 0, sides.indexOf('r') >= 0, depth, step, dp);
        side(path, rnd, r.right, r.bottom, r.left, r.bottom, 0, -1, sides.indexOf('b') >= 0, depth, step, dp);
        side(path, rnd, r.left, r.bottom, r.left, r.top, 1, 0, sides.indexOf('l') >= 0, depth, step, dp);
        path.close();
        return path;
    }
    private static void side(Path p, Random rnd, float x0, float y0, float x1, float y1, int nx, int ny, boolean on, float depth, float step, float dp) {
        float len = Math.abs(x1 - x0) + Math.abs(y1 - y0);
        int n = on ? Math.max(1, (int) (len / step)) : 1;
        for (int i = 1; i < n; i++) {
            float t = (i + rnd.nextFloat() * 0.6f - 0.3f) / n, x = x0 + (x1 - x0) * t, y = y0 + (y1 - y0) * t, d = rnd.nextFloat() * depth * 0.4f;
            p.lineTo(x + nx * d, y + ny * d);
            if (rnd.nextFloat() < 0.3f) {                // a notch
                float k = 4 * dp / Math.max(1, len);
                p.lineTo(x + (x1 - x0) * k + nx * depth, y + (y1 - y0) * k + ny * depth);
                p.lineTo(x + (x1 - x0) * 2 * k + nx * d, y + (y1 - y0) * 2 * k + ny * d);
            }
        }
        p.lineTo(x1, y1);
    }

    /** a torn sheet: light in the middle, burnt towards the edge */
    static void sheet(Canvas c, RectF r, int seed, int light, int dark, String sides, float depth, float dp) {
        Path path = torn(r, seed, depth * dp, 26 * dp, sides, dp);
        Paint p = new Paint(Paint.ANTI_ALIAS_FLAG);
        p.setColor(light);
        c.drawPath(path, p);
        c.save();
        c.clipPath(path);
        p.setStyle(Paint.Style.STROKE);
        int[] w = {44, 30, 18, 9}, a = {40, 55, 80, 120};
        for (int i = 0; i < 4; i++) {
            p.setColor((dark & 0xffffff) | a[i] << 24);
            p.setStrokeWidth(w[i] * dp);
            c.drawPath(path, p);
        }
        c.restore();
        p.setColor(EDGE);
        p.setStrokeWidth(2.2f * dp);
        c.drawPath(path, p);
    }

    /** the pink corners of the game's cursor */
    static void cursor(Canvas c, RectF b, float n, float dp, int color, boolean four) {
        Paint p = new Paint(Paint.ANTI_ALIAS_FLAG);
        p.setStyle(Paint.Style.STROKE);
        p.setStrokeWidth(3.5f * dp);
        p.setColor(color);
        for (int i = 0; i < (four ? 4 : 2); i++) {
            float x = i % 2 == 0 ? b.left : b.right, y = i < 2 ? b.top : b.bottom, dx = i % 2 == 0 ? n : -n, dy = i < 2 ? n : -n;
            Path q = new Path();
            q.moveTo(x, y + dy); q.lineTo(x, y); q.lineTo(x + dx, y);
            c.drawPath(q, p);
        }
    }

    /** a sprite in whole pixels, centred in r */
    static void sprite(Canvas c, Bitmap b, RectF r) {
        float k = Math.min(r.width() / b.getWidth(), r.height() / b.getHeight());
        if (k >= 1) k = (float) Math.floor(k);
        Paint p = new Paint();
        p.setFilterBitmap(k < 1);
        float w = b.getWidth() * k, h = b.getHeight() * k, x = r.centerX() - w / 2, y = r.centerY() - h / 2;
        c.drawBitmap(b, new Rect(0, 0, b.getWidth(), b.getHeight()), new RectF(x, y, x + w, y + h), p);
    }

    // ---- views
    static TextView text(Context c, String s, float size, int color) {
        TextView t = new TextView(c);
        fonts(c);
        t.setTypeface(PLAIN);
        t.setText(s);
        t.setTextSize(size);
        t.setTextColor(color);
        t.setLineSpacing(0, 1.08f);
        return t;
    }
    static Row row(Context c, float gap, View... vs) {
        Row r = new Row(c, gap);
        for (View v : vs) r.addView(v);
        return r;
    }
    /** takes the room left in a row */
    static final class Space extends View { Space(Context c) { super(c); } }
    /** children one after another, each as wide as it wants, in as many lines as they need: never squeezed on a narrow screen */
    static final class Row extends ViewGroup {
        private final int gap, lines;
        Row(Context c, float gap) { super(c); this.gap = px(c, gap); lines = px(c, 5); }
        /** the children in w; returns the height, and the widest line in `widest` */
        private int widest;
        private int place(int w, boolean lay) {
            int y = 0, n = getChildCount();
            widest = 0;
            for (int i = 0, j; i < n; i = j) {
                int x = 0, h = 0, spaces = 0;
                for (j = i; j < n; j++) {
                    View v = getChildAt(j);
                    int add = (j > i ? gap : 0) + v.getMeasuredWidth();
                    if (j > i && x + add > w) break;
                    x += add;
                    h = Math.max(h, v.getMeasuredHeight());
                    if (v instanceof Space) spaces++;
                }
                widest = Math.max(widest, x);
                if (lay) {
                    int left = Math.max(0, w - x), at = getPaddingLeft();
                    for (int k = i; k < j; k++) {
                        View v = getChildAt(k);
                        int vw = v.getMeasuredWidth(), vh = v.getMeasuredHeight(), top = getPaddingTop() + y + (h - vh) / 2;
                        v.layout(at, top, at + vw, top + vh);
                        at += vw + gap + (v instanceof Space ? left / spaces : 0);
                    }
                }
                y += h + (j < n ? lines : 0);
            }
            return y;
        }
        @Override protected void onMeasure(int ws, int hs) {
            int px = getPaddingLeft() + getPaddingRight(), mode = MeasureSpec.getMode(ws);
            int w = mode == MeasureSpec.UNSPECIFIED ? Integer.MAX_VALUE / 2 : Math.max(0, MeasureSpec.getSize(ws) - px);
            for (int i = 0; i < getChildCount(); i++) {
                View v = getChildAt(i);
                if (v instanceof Space) v.measure(MeasureSpec.makeMeasureSpec(0, MeasureSpec.EXACTLY), MeasureSpec.makeMeasureSpec(0, MeasureSpec.EXACTLY));
                else v.measure(MeasureSpec.makeMeasureSpec(w, mode == MeasureSpec.UNSPECIFIED ? mode : MeasureSpec.AT_MOST), MeasureSpec.makeMeasureSpec(0, MeasureSpec.UNSPECIFIED));
            }
            int h = place(w, false) + getPaddingTop() + getPaddingBottom();
            setMeasuredDimension(mode == MeasureSpec.EXACTLY ? MeasureSpec.getSize(ws) : widest + px, h);
        }
        @Override protected void onLayout(boolean ch, int l, int t, int r, int b) { place(r - l - getPaddingLeft() - getPaddingRight(), true); }
    }

    /** a button: parchment, one of a row of choices (dark, parchment when chosen), a dark key, or the big lettered one */
    static class Btn extends TextView {
        static final int NORMAL = 0, SEG = 1, KEY = 2, PLAY = 3;
        final int kind;
        boolean chosen;
        private final float d;
        private final RectF r = new RectF();
        private final Paint p = new Paint(Paint.ANTI_ALIAS_FLAG);

        Btn(Context c, String s, int kind, OnClickListener l) {
            super(c);
            this.kind = kind;
            d = dp(c, 1);
            setText(s);
            fonts(c);
            setTextSize(14);
            setTypeface(BOLD);
            setGravity(Gravity.CENTER);
            setPadding(px(c, 14), px(c, 7), px(c, 14), px(c, 7));
            setMinHeight(px(c, 40));
            setFocusable(true);
            setClickable(true);
            setOnClickListener(l);
            if (android.os.Build.VERSION.SDK_INT >= 26) setDefaultFocusHighlightEnabled(false);
            colors();
        }
        void choose(boolean on) { chosen = on; colors(); invalidate(); }
        private void colors() { setTextColor(!isEnabled() ? FAINT : kind == NORMAL || chosen ? EDGE : TEXT); }
        @Override public void setEnabled(boolean on) { super.setEnabled(on); colors(); }
        @Override protected void drawableStateChanged() { super.drawableStateChanged(); invalidate(); }
        @Override protected void onDraw(Canvas c) {
            r.set(2 * d, 2 * d, getWidth() - 2 * d, getHeight() - 2 * d);
            if (kind == PLAY) {
                boolean on = isEnabled();
                if (isPressed()) r.top += 2 * d;
                sheet(c, r, 7, on && isPressed() ? PARCHMENT : on ? PARCHMENT_DARK : WOOD, on ? WOOD : WOOD_DARK, "lrtb", 3, d);
                lettering(c, r, getText().toString(), on ? 0xffff5a2e : 0xff8d7a55, getHeight() * 0.46f);
            } else {
                boolean light = isEnabled() && (kind == NORMAL || chosen);
                p.setStyle(Paint.Style.FILL);
                p.setShader(light && !isPressed() ? new LinearGradient(0, r.top, 0, r.bottom, PARCHMENT, PARCHMENT_DARK, Shader.TileMode.CLAMP) : null);
                p.setColor(!isEnabled() ? CARD : light ? PARCHMENT_DARK : isPressed() ? 0xff35301f : INPUT);
                c.drawRoundRect(r, 6 * d, 6 * d, p);
                p.setShader(null);
                p.setStyle(Paint.Style.STROKE);
                p.setStrokeWidth(2 * d);
                p.setColor(!isEnabled() ? LINE : light ? WOOD_DARK : INPUT_LINE);
                c.drawRoundRect(r, 6 * d, 6 * d, p);
                super.onDraw(c);
            }
            if (isFocused()) cursor(c, r, 9 * d, d, CURSOR, true);
        }
    }

    /** a check mark and its text */
    static class Check extends TextView {
        boolean on;
        private final float d;
        Check(Context c, String s, boolean on) {
            super(c);
            this.on = on;
            d = dp(c, 1);
            setText(s);
            fonts(c);
            setTypeface(PLAIN);
            setTextSize(15);
            setTextColor(TEXT);
            setGravity(Gravity.CENTER_VERTICAL);
            setPadding(px(c, 40), px(c, 6), px(c, 8), px(c, 6));
            setMinHeight(px(c, 42));
            setFocusable(true);
            setClickable(true);
            if (android.os.Build.VERSION.SDK_INT >= 26) setDefaultFocusHighlightEnabled(false);
        }
        @Override public void setEnabled(boolean e) { super.setEnabled(e); setTextColor(e ? TEXT : FAINT); }
        @Override protected void drawableStateChanged() { super.drawableStateChanged(); invalidate(); }
        @Override protected void onDraw(Canvas c) {
            super.onDraw(c);
            Paint p = new Paint(Paint.ANTI_ALIAS_FLAG);
            float y = getHeight() / 2f, s = 11 * d;
            RectF r = new RectF(6 * d, y - s, 6 * d + 2 * s, y + s);
            p.setColor(on ? isEnabled() ? ACCENT : CARD : INPUT);
            c.drawRoundRect(r, 4 * d, 4 * d, p);
            p.setStyle(Paint.Style.STROKE);
            p.setStrokeWidth(2 * d);
            p.setColor(on && isEnabled() ? ACCENT : INPUT_LINE);
            c.drawRoundRect(r, 4 * d, 4 * d, p);
            if (on) {
                p.setStrokeWidth(3 * d);
                p.setStrokeCap(Paint.Cap.ROUND);
                p.setColor(isEnabled() ? BG : FAINT);
                c.drawLine(r.left + 5.5f * d, y + 0.5f * d, r.left + 9.5f * d, y + 4.5f * d, p);
                c.drawLine(r.left + 9.5f * d, y + 4.5f * d, r.left + 16.5f * d, y - 4 * d, p);
            }
            if (isFocused()) cursor(c, new RectF(2 * d, 2 * d, getWidth() - 2 * d, getHeight() - 2 * d), 9 * d, d, CURSOR, true);
        }
    }

    /** a tab of the menu; the chosen one stands higher, with the cursor's corners */
    static final class Tab extends View {
        final int index;
        private final String text;
        private final float d;
        boolean chosen;
        Tab(Context c, int index, String text) {
            super(c);
            this.index = index;
            this.text = text;
            d = dp(c, 1);
            setContentDescription(text);
            setFocusable(true);
            setClickable(true);
            if (android.os.Build.VERSION.SDK_INT >= 26) setDefaultFocusHighlightEnabled(false);
        }
        @Override protected void drawableStateChanged() { super.drawableStateChanged(); invalidate(); }
        @Override protected void onDraw(Canvas c) {
            RectF r = new RectF(4 * d, chosen ? 5 * d : 13 * d, getWidth() - 4 * d, getHeight() + 12 * d);
            c.save();
            c.clipRect(0, 0, getWidth(), getHeight());
            sheet(c, r, 31 + index, chosen ? PARCHMENT_DARK : isPressed() ? WOOD : WOOD_DARK, chosen ? WOOD_DARK : EDGE, "lrtb", 4, d);
            c.restore();
            lettering(c, new RectF(r.left, r.top, r.right, getHeight()), text, chosen ? TABS[index] : scale(TABS[index], 0.8f), (chosen ? 22 : 19) * d);
            if (chosen || isFocused()) cursor(c, new RectF(r.left - d, r.top - 2 * d, r.right + d, r.bottom), 12 * d, d, isFocused() ? CURSOR : chosen ? 0xffff9ad6 : 0xffffffff, false);
        }
    }

    /** the painted menu behind the tabs: the parchment around `panel` (dark, its edge in the tab's colour) and the wooden `box` */
    static final class Shell extends LinearLayout {
        View panel, box, tabs;
        int color = TABS[0];
        Shell(Context c) { super(c); setOrientation(VERTICAL); setWillNotDraw(false); }
        @Override protected void onDraw(Canvas c) {
            float d = dp(getContext(), 1);
            Paint p = new Paint(Paint.ANTI_ALIAS_FLAG);
            p.setShader(new LinearGradient(0, 0, 0, getHeight(), 0xff0d2233, 0xff0a1a0c, Shader.TileMode.CLAMP));
            c.drawRect(0, 0, getWidth(), getHeight(), p);
            p.setShader(null);
            if (panel == null || box == null) return;
            RectF a = new RectF(panel.getLeft(), panel.getTop(), panel.getRight(), panel.getBottom());
            RectF b = new RectF(box.getLeft(), box.getTop(), box.getRight(), box.getBottom());
            sheet(c, new RectF(a.left - 12 * d, tabs.getBottom(), a.right + 12 * d, b.top + 20 * d), 3, PARCHMENT, WOOD, "lr", 6, d);
            p.setColor(BG);
            c.drawRoundRect(a, 7 * d, 7 * d, p);
            p.setStyle(Paint.Style.STROKE);
            p.setColor(EDGE); p.setStrokeWidth(7 * d);
            c.drawRoundRect(a, 7 * d, 7 * d, p);
            p.setColor(color); p.setStrokeWidth(3 * d);
            c.drawRoundRect(a, 7 * d, 7 * d, p);
            sheet(c, b, 5, WOOD, WOOD_DARK, "lrtb", 6, d);
        }
    }

    /** one sprite, in whole pixels */
    static final class Pic extends View {
        private final String name;
        Pic(Context c, String name) { super(c); this.name = name; }
        @Override protected void onDraw(Canvas c) {
            Bitmap b = ART.get(name);
            if (b != null) sprite(c, b, new RectF(0, 0, getWidth(), getHeight()));
        }
    }
}
