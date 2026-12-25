package io.github.tomba2.port;

import android.app.Dialog;
import android.content.Context;
import android.content.pm.ActivityInfo;
import android.hardware.input.InputManager;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.view.InputDevice;
import android.view.KeyEvent;
import android.view.MotionEvent;
import android.view.View;
import android.view.ViewGroup;

import org.libsdl.app.SDLActivity;

/** The game: SDL2's activity in a process of its own (":game"), with the launcher's arguments for SDL_main
 *  (port/android/app_main.c).  The controller is read here with the launcher's mapping (PadMap), the touch controls are
 *  drawn over the picture (TouchPad), and both go to the game as the PS1 pad's bits.  Back asks before leaving. */
public class GameActivity extends SDLActivity {
    static final String ARGS = "args", PADMAP = "padmap", TOUCH = "touch", STYLE = "touch_style", ALPHA = "touch_alpha", SIZE = "touch_size",
            LAYOUT = "touch_layout", LANG = "lang", REWIND = "rewind";

    static native void nativePadState(int bits);
    static native void nativeWait(boolean on);

    private PadMap pad;
    private TouchPad touch;
    private boolean touchAuto;
    private int touchBits, sent;
    private Dialog quit;
    private final Handler ui = new Handler(Looper.getMainLooper());

    @Override protected String[] getArguments() {
        String[] a = getIntent().getStringArrayExtra(ARGS);
        return a == null ? new String[0] : a;
    }

    @Override protected void onCreate(Bundle b) {
        try {
            android.system.Os.setenv("TOMBA2_LOG", Logs.log(this).getAbsolutePath(), true);
            android.system.Os.setenv("TOMBA2_DIR", getFilesDir().getAbsolutePath(), true);
            java.io.File still = new java.io.File(getFilesDir(), ShaderActivity.STILL);
            still.getParentFile().mkdirs();
            android.system.Os.setenv("TOMBA2_STILL", still.getAbsolutePath(), true);
        } catch (Exception e) { Logs.write(Logs.log(this), "[app] " + e + "\n", true); }
        pad = new PadMap(getIntent().getStringExtra(PADMAP));
        final Thread.UncaughtExceptionHandler prev = Thread.getDefaultUncaughtExceptionHandler();
        Thread.setDefaultUncaughtExceptionHandler(new Thread.UncaughtExceptionHandler() {
            @Override public void uncaughtException(Thread t, Throwable e) {
                Logs.write(Logs.log(GameActivity.this), "[app] FATAL: " + android.util.Log.getStackTraceString(e), true);
                if (prev != null) prev.uncaughtException(t, e);
            }
        });
        super.onCreate(b);
        Immersive.hideBars(getWindow());
        String mode = getIntent().getStringExtra(TOUCH);
        if (mode != null && !mode.equals("off")) {
            touch = new TouchPad(this);
            touch.setStyle(getIntent().getIntExtra(STYLE, 0));
            touch.setOpacity(getIntent().getIntExtra(ALPHA, 60) / 100f);
            touch.setSize(getIntent().getIntExtra(SIZE, 100));
            touch.setRewind(getIntent().getBooleanExtra(REWIND, false));
            touch.setLayout(getIntent().getStringExtra(LAYOUT));
            touch.setListener(new TouchPad.Listener() { @Override public void changed(int bits) { touchBits = bits; send(); } });
            touchAuto = mode.equals("auto");
            touch.setVisibility(touchAuto && controller() ? View.GONE : View.VISIBLE);
            addContentView(touch, new ViewGroup.LayoutParams(-1, -1));
            InputManager im = (InputManager) getSystemService(Context.INPUT_SERVICE);
            if (im != null) im.registerInputDeviceListener(devices, ui);
        }
    }
    @Override protected void onDestroy() {
        InputManager im = (InputManager) getSystemService(Context.INPUT_SERVICE);
        if (im != null) im.unregisterInputDeviceListener(devices);
        super.onDestroy();
    }

    // ---- the controls
    private final InputManager.InputDeviceListener devices = new InputManager.InputDeviceListener() {
        @Override public void onInputDeviceAdded(int id) { }
        @Override public void onInputDeviceChanged(int id) { }
        @Override public void onInputDeviceRemoved(int id) {
            pad = new PadMap(getIntent().getStringExtra(PADMAP));       // nothing of it stays held
            send();
            if (touch != null && touchAuto && !controller()) touch.setVisibility(View.VISIBLE);
        }
    };
    static boolean controller() {
        for (int id : InputDevice.getDeviceIds()) {
            InputDevice d = InputDevice.getDevice(id);
            if (d != null && !d.isVirtual() && (d.getSources() & InputDevice.SOURCE_GAMEPAD) == InputDevice.SOURCE_GAMEPAD
                    && d.hasKeys(KeyEvent.KEYCODE_BUTTON_A)[0]) return true;
        }
        return false;
    }
    private void send() {
        int b = PadMap.bits(pad.targets()) | touchBits;
        if (b == sent) return;
        try { nativePadState(b); sent = b; } catch (UnsatisfiedLinkError ignored) { }      // the library is not there yet
    }
    private InputDevice used;            // the controller in the player's hands, null after a touch
    /** the PS1 pad's motors, 0..255 each (app_main.c): the controller vibrates, or the phone when it is played by touch or the
     *  controller has no motor; Android has one strength, so the stronger motor counts */
    void rumble(int small, int big) {
        final int amp = Math.min(255, Math.max(big, small * 5 / 8));       // the small motor is the weaker one
        ui.post(new Runnable() { @Override public void run() { vibrate(amp); } });
    }
    private android.os.Vibrator vibrating;
    private String motor = "";
    @SuppressWarnings("deprecation")
    private void vibrate(int amp) {
        try {
            if (vibrating != null) { vibrating.cancel(); vibrating = null; }
            if (amp <= 0 || quit != null || !hasWindowFocus()) return;
            android.os.Vibrator v = used != null ? used.getVibrator() : null;
            boolean own = v != null && v.hasVibrator();
            if (!own) v = (android.os.Vibrator) getSystemService(Context.VIBRATOR_SERVICE);
            if (v == null) return;
            String who = "[app] vibration: " + (own ? used.getName() : v.hasVibrator() ? "the phone" : "this device has no motor") + "\n";
            if (!who.equals(motor)) Logs.write(Logs.log(this), motor = who, true);
            if (android.os.Build.VERSION.SDK_INT >= 26) v.vibrate(android.os.VibrationEffect.createOneShot(2000, amp));
            else v.vibrate(2000);
            vibrating = v;
        } catch (RuntimeException e) { vibrating = null; }                 // a controller that went away
    }
    private void padUsed(InputDevice d) {
        used = d;
        if (touch != null && touchAuto && touch.getVisibility() == View.VISIBLE) { touch.releaseAll(); touch.setVisibility(View.GONE); }
    }
    @Override public boolean dispatchKeyEvent(KeyEvent e) {
        int code = e.getKeyCode();
        boolean down = e.getAction() == KeyEvent.ACTION_DOWN;
        if (!PadMap.systemKey(code) && PadMap.fromController(e.getDevice(), e.getSource())) {
            if (down) padUsed(e.getDevice());
            pad.key(code, down);
            send();
            return true;
        }
        if (code == KeyEvent.KEYCODE_BACK) {
            if (!down && !e.isCanceled()) askQuit();
            return true;
        }
        return super.dispatchKeyEvent(e);       // a keyboard: SDL gives it to the viewer, with the PC's keys
    }
    @Override public boolean dispatchGenericMotionEvent(MotionEvent e) {
        if ((e.getSource() & InputDevice.SOURCE_JOYSTICK) == InputDevice.SOURCE_JOYSTICK && e.getActionMasked() == MotionEvent.ACTION_MOVE) {
            pad.motion(e);
            if (pad.targets() != 0) padUsed(e.getDevice());
            send();
            return true;
        }
        return super.dispatchGenericMotionEvent(e);
    }
    @Override public boolean dispatchTouchEvent(MotionEvent e) {
        if (e.getActionMasked() == MotionEvent.ACTION_DOWN) used = null;
        if (touch != null && e.getActionMasked() == MotionEvent.ACTION_DOWN && touch.getVisibility() != View.VISIBLE && !controller()) touch.setVisibility(View.VISIBLE);
        return super.dispatchTouchEvent(e);
    }
    @Override protected void onPause() {
        vibrate(0);
        if (touch != null) touch.releaseAll();
        pad = new PadMap(getIntent().getStringExtra(PADMAP));
        send();
        super.onPause();
    }

    // ---- the window
    @Override public void setOrientationBis(int w, int h, boolean resizable, String hint) { setRequestedOrientation(ActivityInfo.SCREEN_ORIENTATION_SENSOR_LANDSCAPE); }
    @Override public void onWindowFocusChanged(boolean f) {
        super.onWindowFocusChanged(f);
        if (f) Immersive.hideBars(getWindow());
    }

    // ---- leaving
    @Override public void onBackPressed() { askQuit(); }
    private void askQuit() {
        if (isFinishing() || quit != null) return;
        int lang = getIntent().getIntExtra(LANG, 0);
        hold(true);
        vibrate(0);
        quit = Ask.show(this, Text.get(lang, "q.quit"), Text.get(lang, "q.quit2"), Text.get(lang, "yes"),
                new Runnable() { @Override public void run() { gameEnded(0); } }, Text.get(lang, "no"),
                new Runnable() { @Override public void run() { quit = null; hold(false); } });
    }
    private void hold(boolean on) { try { nativeWait(on); } catch (UnsatisfiedLinkError ignored) { } }
    /** the game ended (app_main.c, on a thread of its own) or the player leaves it */
    void gameEnded(final int code) {
        ui.post(new Runnable() { @Override public void run() {
            Logs.write(Logs.ended(GameActivity.this), "" + code, false);
            finish();
            ui.postDelayed(new Runnable() { @Override public void run() { android.os.Process.killProcess(android.os.Process.myPid()); } }, 400);
        } });
    }
}
