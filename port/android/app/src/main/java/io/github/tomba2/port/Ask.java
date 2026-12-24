package io.github.tomba2.port;

import android.app.Activity;
import android.app.Dialog;
import android.graphics.Canvas;
import android.graphics.RectF;
import android.graphics.drawable.ColorDrawable;
import android.view.Gravity;
import android.view.View;
import android.view.Window;
import android.widget.LinearLayout;
import android.widget.TextView;

/** A question (or a message) on the menu's parchment, over the launcher or the game. */
final class Ask {
    private Ask() { }

    static Dialog show(Activity a, String title, String more, String yes, final Runnable onYes, String no, final Runnable closed) {
        final Dialog dlg = new Dialog(a, android.R.style.Theme_Translucent_NoTitleBar);
        Window w = dlg.getWindow();
        LinearLayout l = new LinearLayout(a) {
            @Override protected void onDraw(Canvas c) {
                float d = Look.dp(getContext(), 1);
                Look.sheet(c, new RectF(3 * d, 3 * d, getWidth() - 3 * d, getHeight() - 3 * d), 11, Look.PARCHMENT, Look.WOOD, "lrtb", 5, d);
            }
        };
        l.setWillNotDraw(false);
        l.setOrientation(LinearLayout.VERTICAL);
        l.setGravity(Gravity.CENTER);
        int m = Look.px(a, 28);
        l.setPadding(m, m * 3 / 4, m, m * 3 / 4);
        TextView t = Look.text(a, title, 22, Look.EDGE);
        t.setTypeface(Look.TITLE);
        t.setGravity(Gravity.CENTER);
        l.addView(t);
        if (more != null) { TextView s = Look.text(a, more, 15, Look.EDGE); s.setGravity(Gravity.CENTER); l.addView(s); }
        Look.Btn b1 = new Look.Btn(a, yes, Look.Btn.NORMAL, new View.OnClickListener() { @Override public void onClick(View v) { dlg.dismiss(); if (onYes != null) onYes.run(); } });
        Look.Btn b2 = no == null ? null : new Look.Btn(a, no, Look.Btn.NORMAL, new View.OnClickListener() { @Override public void onClick(View v) { dlg.cancel(); } });
        b1.setMinWidth(Look.px(a, 110));
        LinearLayout r = b2 == null ? Look.row(a, 0, b1) : Look.row(a, 18, b1, b2);
        if (b2 != null) b2.setMinWidth(Look.px(a, 110));
        r.setPadding(0, Look.px(a, 14), 0, 0);
        l.addView(r, new LinearLayout.LayoutParams(-2, -2));
        LinearLayout out = new LinearLayout(a);
        out.setGravity(Gravity.CENTER);
        out.addView(l, new LinearLayout.LayoutParams(Look.px(a, 400), -2));
        dlg.setContentView(out);
        if (w != null) {
            w.setBackgroundDrawable(new ColorDrawable(0x99000000));
            w.setLayout(-1, -1);
            Immersive.hideBars(w);
        }
        dlg.setOnDismissListener(new android.content.DialogInterface.OnDismissListener() { @Override public void onDismiss(android.content.DialogInterface d) { if (closed != null) closed.run(); } });
        dlg.show();
        (b2 != null ? b2 : b1).requestFocus();          // a stray press never says yes
        return dlg;
    }
}
