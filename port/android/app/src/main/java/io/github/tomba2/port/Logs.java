package io.github.tomba2.port;

import android.content.Context;
import android.os.Build;

import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.nio.charset.StandardCharsets;

/** The game's log and how its last run ended, shared by the launcher and the ":game" process: tomba2.log (the game's
 *  messages), "running" (written before each start) and "ended" (its exit status, GameActivity.gameEnded). */
final class Logs {
    private Logs() { }
    static File log(Context c) { return new File(c.getFilesDir(), "tomba2.log"); }
    static File running(Context c) { return new File(c.getFilesDir(), "running"); }
    static File ended(Context c) { return new File(c.getFilesDir(), "ended"); }

    static void write(File f, String s, boolean append) {
        try (FileOutputStream o = new FileOutputStream(f, append)) { o.write(s.getBytes(StandardCharsets.UTF_8)); } catch (IOException ignored) { }
    }
    static String read(File f) {
        try (InputStream i = new FileInputStream(f)) {
            byte[] b = new byte[(int) Math.min(f.length(), 1 << 20)];
            int n = 0, k;
            while (n < b.length && (k = i.read(b, n, b.length - n)) > 0) n += k;
            return new String(b, 0, n, StandardCharsets.UTF_8);
        } catch (IOException e) { return ""; }
    }
    static String device(Context c) {
        String v = "?";
        try { v = c.getPackageManager().getPackageInfo(c.getPackageName(), 0).versionName; } catch (Exception ignored) { }
        android.util.DisplayMetrics m = c.getResources().getDisplayMetrics();
        return "[app] version " + v + ", " + Build.MANUFACTURER + " " + Build.MODEL + ", Android " + Build.VERSION.RELEASE + ", " + java.util.Arrays.toString(Build.SUPPORTED_ABIS)
                + ", screen " + m.widthPixels + "x" + m.heightPixels + "\n";
    }
}
