package io.github.tomba2.port;

import android.app.Activity;
import android.content.SharedPreferences;
import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.RectF;
import android.os.Bundle;
import android.view.Gravity;
import android.view.MotionEvent;
import android.view.View;
import android.widget.FrameLayout;
import android.widget.LinearLayout;

/** Moving the touch controls (launcher: Controls > "Move them"): a finger drags a group; Done or Back keeps the places. */
public class TouchEditActivity extends Activity {
    private SharedPreferences prefs;
    private TouchPad pad;

    @Override protected void onCreate(Bundle b) {
        super.onCreate(b);
        prefs = getSharedPreferences("launcher", MODE_PRIVATE);
        final int lang = Text.lang(prefs);
        pad = new TouchPad(this);
        LauncherActivity.touchSettings(prefs, pad);
        pad.setEditMode(true);
        FrameLayout f = new FrameLayout(this) {
            @Override protected void dispatchDraw(Canvas c) {
                c.drawColor(0xff0d2233);
                float w = Math.min(getWidth(), getHeight() * 4f / 3);
                Paint p = new Paint();
                p.setColor(Look.BG);
                c.drawRect(new RectF((getWidth() - w) / 2, 0, (getWidth() + w) / 2, getHeight()), p);
                super.dispatchDraw(c);
            }
        };
        f.addView(pad, new FrameLayout.LayoutParams(-1, -1));
        LinearLayout l = new LinearLayout(this);
        l.setOrientation(LinearLayout.VERTICAL);
        l.setGravity(Gravity.CENTER);
        l.addView(Look.text(this, Text.get(lang, "edit.hint"), 16, Look.TEXT));
        LinearLayout r = Look.row(this, 12,
                new Look.Btn(this, Text.get(lang, "edit.reset"), Look.Btn.NORMAL, new View.OnClickListener() { @Override public void onClick(View v) { pad.setLayout(""); } }),
                new Look.Btn(this, Text.get(lang, "edit.done"), Look.Btn.NORMAL, new View.OnClickListener() { @Override public void onClick(View v) { finish(); } }));
        r.setPadding(0, Look.px(this, 10), 0, 0);
        l.addView(r, new LinearLayout.LayoutParams(-2, -2));
        FrameLayout.LayoutParams p = new FrameLayout.LayoutParams(-2, -2, Gravity.CENTER_HORIZONTAL | Gravity.TOP);
        p.topMargin = getResources().getDisplayMetrics().heightPixels * 30 / 100;
        f.addView(l, p);
        setContentView(f);
    }
    @Override public void onWindowFocusChanged(boolean f) { super.onWindowFocusChanged(f); if (f) Immersive.hideBars(getWindow()); }
    @Override protected void onPause() {
        prefs.edit().putString("touch_layout", pad.isDefaultLayout() ? "" : pad.layoutString()).apply();
        super.onPause();
    }
}
