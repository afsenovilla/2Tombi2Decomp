package io.github.tomba2.port;

import android.content.ContentProvider;
import android.content.ContentValues;
import android.content.Context;
import android.content.Intent;
import android.database.Cursor;
import android.database.MatrixCursor;
import android.net.Uri;
import android.os.ParcelFileDescriptor;
import android.provider.OpenableColumns;

import java.io.File;
import java.io.FileNotFoundException;

/** The log as a file for other apps ("Share": Discord and others cut or refuse a long text, but take a .txt).  Only this
 *  one file, read only, and only for the app the player picked (the permission goes with the Intent). */
public final class LogProvider extends ContentProvider {
    static final String NAME = "tomba2-log.txt";
    private static File file(Context c) { return new File(c.getCacheDir(), NAME); }

    /** the log as it is now, ready to be sent */
    static Intent share(Context c, String log) {
        Logs.write(file(c), log, false);
        Uri u = Uri.parse("content://" + c.getPackageName() + ".log/" + NAME);
        Intent i = new Intent(Intent.ACTION_SEND).setType("text/plain").putExtra(Intent.EXTRA_STREAM, u).putExtra(Intent.EXTRA_SUBJECT, NAME)
                .addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION);
        i.setClipData(android.content.ClipData.newRawUri(NAME, u));      // the chooser passes the permission on with it
        return i;
    }

    @Override public boolean onCreate() { return true; }
    @Override public String getType(Uri u) { return "text/plain"; }
    @Override public ParcelFileDescriptor openFile(Uri u, String mode) throws FileNotFoundException {
        if (!NAME.equals(u.getLastPathSegment()) || !"r".equals(mode)) throw new FileNotFoundException(String.valueOf(u));
        return ParcelFileDescriptor.open(file(getContext()), ParcelFileDescriptor.MODE_READ_ONLY);
    }
    @Override public Cursor query(Uri u, String[] want, String sel, String[] args, String order) {
        if (want == null) want = new String[]{OpenableColumns.DISPLAY_NAME, OpenableColumns.SIZE};
        MatrixCursor c = new MatrixCursor(want, 1);
        Object[] row = new Object[want.length];
        for (int i = 0; i < want.length; i++) row[i] = OpenableColumns.DISPLAY_NAME.equals(want[i]) ? NAME : OpenableColumns.SIZE.equals(want[i]) ? (Object) file(getContext()).length() : null;
        c.addRow(row);
        return c;
    }
    @Override public Uri insert(Uri u, ContentValues v) { throw new UnsupportedOperationException(); }
    @Override public int delete(Uri u, String s, String[] a) { throw new UnsupportedOperationException(); }
    @Override public int update(Uri u, ContentValues v, String s, String[] a) { throw new UnsupportedOperationException(); }
}
