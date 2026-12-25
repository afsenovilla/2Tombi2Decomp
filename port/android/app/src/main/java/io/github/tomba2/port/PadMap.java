package io.github.tomba2.port;

import android.view.InputDevice;
import android.view.KeyEvent;
import android.view.MotionEvent;

import java.util.ArrayList;
import java.util.List;

/**
 * The controller mapping (launcher: Controls; GameActivity applies it; from Tombi-Decomp's port2/android, MIT, same
 * author): each PS1 button has a list of sources, an Android key code ("k103") or an axis past half way ("a18+",
 * "a16-").  The saved string ("r1=k103;a18+,l2=k104") holds only the buttons the player changed.  GameActivity reads the
 * controller with it and hands the PS1 buttons to the game (nativePadState).
 */
final class PadMap {
    static final String[] NAMES = {"select", "start", "up", "right", "down", "left", "l2", "r2", "l1", "r1",
            "triangle", "circle", "cross", "square", "turbo", "rewind"};       // turbo: fast forward while held; rewind: back in time (port/shims/pad.c)
    static final int[] BITS = {0x1, 0x8, 0x10, 0x20, 0x40, 0x80, 0x100, 0x200, 0x400, 0x800, 0x1000, 0x2000, 0x4000, 0x8000, 0x2, 0x4};

    static String[] defaults(int t) {
        switch (NAMES[t]) {
            case "select": return new String[]{"k" + KeyEvent.KEYCODE_BUTTON_SELECT, "k" + KeyEvent.KEYCODE_BACK};
            case "start": return new String[]{"k" + KeyEvent.KEYCODE_BUTTON_START, "k" + KeyEvent.KEYCODE_MENU};
            case "up": return new String[]{"k" + KeyEvent.KEYCODE_DPAD_UP, "a" + MotionEvent.AXIS_HAT_Y + "-", "a" + MotionEvent.AXIS_Y + "-"};
            case "down": return new String[]{"k" + KeyEvent.KEYCODE_DPAD_DOWN, "a" + MotionEvent.AXIS_HAT_Y + "+", "a" + MotionEvent.AXIS_Y + "+"};
            case "left": return new String[]{"k" + KeyEvent.KEYCODE_DPAD_LEFT, "a" + MotionEvent.AXIS_HAT_X + "-", "a" + MotionEvent.AXIS_X + "-"};
            case "right": return new String[]{"k" + KeyEvent.KEYCODE_DPAD_RIGHT, "a" + MotionEvent.AXIS_HAT_X + "+", "a" + MotionEvent.AXIS_X + "+"};
            case "l2": return new String[]{"k" + KeyEvent.KEYCODE_BUTTON_L2, "a" + MotionEvent.AXIS_LTRIGGER + "+", "a" + MotionEvent.AXIS_BRAKE + "+"};
            case "r2": return new String[]{"k" + KeyEvent.KEYCODE_BUTTON_R2, "a" + MotionEvent.AXIS_RTRIGGER + "+", "a" + MotionEvent.AXIS_GAS + "+"};
            case "l1": return new String[]{"k" + KeyEvent.KEYCODE_BUTTON_L1};
            case "r1": return new String[]{"k" + KeyEvent.KEYCODE_BUTTON_R1};
            case "triangle": return new String[]{"k" + KeyEvent.KEYCODE_BUTTON_Y};
            case "circle": return new String[]{"k" + KeyEvent.KEYCODE_BUTTON_B};
            case "cross": return new String[]{"k" + KeyEvent.KEYCODE_BUTTON_A, "k" + KeyEvent.KEYCODE_DPAD_CENTER};
            case "square": return new String[]{"k" + KeyEvent.KEYCODE_BUTTON_X};
            case "turbo": return new String[]{"k" + KeyEvent.KEYCODE_BUTTON_THUMBR};
            case "rewind": return new String[]{"k" + KeyEvent.KEYCODE_BUTTON_THUMBL};
            default: return new String[0];
        }
    }

    final String[][] src = new String[NAMES.length][];

    PadMap(String saved) {
        for (int t = 0; t < NAMES.length; t++) src[t] = defaults(t);
        if (saved == null) return;
        for (String e : saved.split(",")) {
            int eq = e.indexOf('=');
            if (eq <= 0) continue;
            int t = index(e.substring(0, eq));
            if (t < 0) continue;
            String v = e.substring(eq + 1).trim();
            src[t] = v.isEmpty() ? new String[0] : v.split(";");
        }
    }

    static int index(String name) { for (int t = 0; t < NAMES.length; t++) if (NAMES[t].equals(name)) return t; return -1; }

    /** the saved form: only the targets that differ from their defaults */
    String save() {
        StringBuilder b = new StringBuilder();
        for (int t = 0; t < NAMES.length; t++) {
            if (java.util.Arrays.equals(src[t], defaults(t))) continue;
            if (b.length() > 0) b.append(',');
            b.append(NAMES[t]).append('=').append(join(src[t]));
        }
        return b.toString();
    }
    static String join(String[] a) { StringBuilder b = new StringBuilder(); for (String s : a) { if (b.length() > 0) b.append(';'); b.append(s); } return b.toString(); }

    /** a controller's event (the launcher's capture and GameActivity both test this) */
    static boolean fromController(InputDevice d, int source) {
        int pad = InputDevice.SOURCE_GAMEPAD | InputDevice.SOURCE_JOYSTICK;
        return (source & pad) == pad || (source & InputDevice.SOURCE_GAMEPAD) == InputDevice.SOURCE_GAMEPAD
                || (source & InputDevice.SOURCE_JOYSTICK) == InputDevice.SOURCE_JOYSTICK
                || (d != null && (d.getSources() & pad) != 0 && !d.isVirtual());
    }
    /** keys that stay the system's (volume, power, home) */
    static boolean systemKey(int code) {
        return code == KeyEvent.KEYCODE_VOLUME_UP || code == KeyEvent.KEYCODE_VOLUME_DOWN || code == KeyEvent.KEYCODE_VOLUME_MUTE
                || code == KeyEvent.KEYCODE_POWER || code == KeyEvent.KEYCODE_HOME || code == KeyEvent.KEYCODE_APP_SWITCH;
    }

    // ---- the live state (GameActivity) ----
    private final boolean[] keyDown = new boolean[512];
    private final float[] axis = new float[64];

    boolean key(int code, boolean down) {
        if (code < 0 || code >= keyDown.length) return false;
        keyDown[code] = down;
        return true;
    }
    void motion(MotionEvent e) {
        for (int a = 0; a < axis.length; a++) axis[a] = e.getAxisValue(a);
    }
    private boolean held(String s) {
        try {
            if (s.startsWith("k")) { int c = Integer.parseInt(s.substring(1)); return c >= 0 && c < keyDown.length && keyDown[c]; }
            if (s.startsWith("a")) {
                boolean neg = s.endsWith("-");
                int a = Integer.parseInt(s.substring(1, s.length() - (s.endsWith("+") || neg ? 1 : 0)));
                return a >= 0 && a < axis.length && (neg ? axis[a] < -0.5f : axis[a] > 0.5f);
            }
        } catch (NumberFormatException ignored) { }
        return false;
    }
    /** bit t set: target t held now */
    int targets() {
        int m = 0;
        for (int t = 0; t < NAMES.length; t++) for (String s : src[t]) if (held(s)) { m |= 1 << t; break; }
        return m;
    }
    /** the bits to the game (nativePadState) */
    static int bits(int targets) {
        int b = 0;
        for (int t = 0; t < BITS.length; t++) if ((targets >> t & 1) != 0) b |= BITS[t];
        return b;
    }

    // ---- names for the launcher ----
    /** the translatable words of the source names: {d-pad prefix, axis prefix, unbound} (launcher: string resources) */
    static final String[] WORDS_EN = {"DPAD ", "Axis ", "(none)"}, WORDS_ES = {"CRUCETA ", "Eje ", "(sin asignar)"};
    static String srcName(String s, boolean es) { return srcName(s, es ? WORDS_ES : WORDS_EN); }
    static String srcName(String s, String[] w) {
        try {
            if (s.startsWith("k")) {
                String n = KeyEvent.keyCodeToString(Integer.parseInt(s.substring(1)));
                n = n.replace("KEYCODE_", "").replace("BUTTON_", "").replace("DPAD_", w[0]).replace('_', ' ');
                return n;
            }
            if (s.startsWith("a")) {
                boolean neg = s.endsWith("-");
                int a = Integer.parseInt(s.substring(1, s.length() - (s.endsWith("+") || neg ? 1 : 0)));
                return w[1] + MotionEvent.axisToString(a).replace("AXIS_", "") + (neg ? " -" : " +");
            }
        } catch (Exception ignored) { }
        return s;
    }
    String describe(int t, String[] w) {
        if (src[t].length == 0) return w[2];
        List<String> out = new ArrayList<>();
        for (String s : src[t]) { String n = srcName(s, w); if (!out.contains(n)) out.add(n); }
        StringBuilder b = new StringBuilder();
        for (int i = 0; i < out.size() && i < 2; i++) { if (i > 0) b.append(" / "); b.append(out.get(i)); }
        if (out.size() > 2) b.append(" …");
        return b.toString();
    }
}
