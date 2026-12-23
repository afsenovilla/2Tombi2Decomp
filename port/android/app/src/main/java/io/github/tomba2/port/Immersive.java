package io.github.tomba2.port;

import android.view.View;
import android.view.WindowManager;

/** Android's status and navigation bars hidden (a swipe from the edge shows them for a moment); from Tombi-Decomp's
 *  port2/android (MIT, same author). */
final class Immersive {
    private Immersive() { }

    static void hideBars(android.view.Window w) {
        if (w == null) return;
        try {
            w.addFlags(WindowManager.LayoutParams.FLAG_FULLSCREEN);
            w.clearFlags(WindowManager.LayoutParams.FLAG_FORCE_NOT_FULLSCREEN);
            if (android.os.Build.VERSION.SDK_INT >= 28) {   // a notch / punch hole: draw under it too, no black band
                WindowManager.LayoutParams lp = w.getAttributes();
                if (lp.layoutInDisplayCutoutMode != WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_SHORT_EDGES) {
                    lp.layoutInDisplayCutoutMode = WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_SHORT_EDGES;
                    w.setAttributes(lp);
                }
            }
            View d = w.getDecorView();
            d.setSystemUiVisibility(View.SYSTEM_UI_FLAG_FULLSCREEN | View.SYSTEM_UI_FLAG_HIDE_NAVIGATION
                    | View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY | View.SYSTEM_UI_FLAG_LAYOUT_STABLE
                    | View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION | View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN);
            if (android.os.Build.VERSION.SDK_INT >= 30) {   // Android 11+: the same through the insets controller
                w.setDecorFitsSystemWindows(false);
                android.view.WindowInsetsController c = d.getWindowInsetsController();
                if (c != null) {
                    c.setSystemBarsBehavior(android.view.WindowInsetsController.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE);
                    c.hide(android.view.WindowInsets.Type.systemBars());
                }
            }
        } catch (Throwable ignored) { }
    }
}
