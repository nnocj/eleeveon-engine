package com.eleeveon.hub;

import android.content.ContentProvider;
import android.content.ContentValues;
import android.database.Cursor;
import android.database.MatrixCursor;
import android.net.Uri;
import android.os.ParcelFileDescriptor;
import android.provider.OpenableColumns;
import java.io.File;
import java.io.FileNotFoundException;

/** Grant read access to exactly one verified APK, never the rest of the cache. */
public final class ApkProvider extends ContentProvider {
    public static final Uri URI = Uri.parse("content://com.eleeveon.hub.apk/verified.apk");
    @Override public boolean onCreate(){ return true; }
    private File file(Uri uri) { if (!URI.equals(uri)) throw new IllegalArgumentException("Unknown URI"); return new File(getContext().getCacheDir(),"verified.apk"); }
    @Override public String getType(Uri uri){ file(uri); return "application/vnd.android.package-archive"; }
    @Override public ParcelFileDescriptor openFile(Uri uri,String mode) throws FileNotFoundException {
        if (!"r".equals(mode)) throw new FileNotFoundException("Read only");
        return ParcelFileDescriptor.open(file(uri),ParcelFileDescriptor.MODE_READ_ONLY);
    }
    @Override public Cursor query(Uri uri,String[] projection,String selection,String[] selectionArgs,String sortOrder){
        File f=file(uri); String[] columns=projection==null?new String[]{OpenableColumns.DISPLAY_NAME,OpenableColumns.SIZE}:projection;
        MatrixCursor c=new MatrixCursor(columns); Object[] values=new Object[columns.length];
        for(int i=0;i<columns.length;i++) values[i]=OpenableColumns.DISPLAY_NAME.equals(columns[i])?"Zevotu.apk":OpenableColumns.SIZE.equals(columns[i])?f.length():null;
        c.addRow(values); return c;
    }
    @Override public Uri insert(Uri u,ContentValues v){throw new UnsupportedOperationException();}
    @Override public int delete(Uri u,String s,String[] a){throw new UnsupportedOperationException();}
    @Override public int update(Uri u,ContentValues v,String s,String[] a){throw new UnsupportedOperationException();}
}
