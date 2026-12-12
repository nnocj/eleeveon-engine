package com.eleeveon.hub;

import java.net.URI;
import java.io.*;
import java.security.MessageDigest;
import java.util.Arrays;

/** Pure policy, shared with host-side tests. No Android or network dependencies. */
public final class MobilePolicy {
    public static final String WORLDS_ID = "eleeveon.worlds";
    public static final String ZEVOTU_PACKAGE = "com.eleeveon.worlds.zevotu";
    public static final long MAX_APK = 2L * 1024 * 1024 * 1024;
    public static final int MAX_CATALOG = 1024 * 1024;
    public static URI https(String text) {
        if (text == null || text.length() > 2048 || text.matches("(?s).*[\\s\\\\].*")) throw new IllegalArgumentException("Invalid HTTPS URL");
        URI u = URI.create(text);
        if (!"https".equals(u.getScheme()) || u.getHost() == null || u.getUserInfo()!=null || u.getFragment()!=null || (u.getPort()!=-1 && u.getPort()!=443)) throw new IllegalArgumentException("HTTPS URL required");
        return u;
    }
    public static boolean compatible(String architecture, int minApi, int api, String[] abis) {
        String abi = abiName(architecture);
        return abi != null && minApi >= 26 && minApi <= api && Arrays.asList(abis).contains(abi);
    }
    public static String abiName(String architecture) {
        return "arm64".equals(architecture) ? "arm64-v8a" : "armv7".equals(architecture) ? "armeabi-v7a" : "x86_64".equals(architecture) ? "x86_64" : null;
    }
    public static boolean containsAbi(File apk, String architecture) throws IOException {
        String abi=abiName(architecture); if(abi==null)return false;
        try(java.util.zip.ZipFile z=new java.util.zip.ZipFile(apk)){
            java.util.Enumeration<? extends java.util.zip.ZipEntry> es=z.entries();
            while(es.hasMoreElements()){String n=es.nextElement().getName(); if(n.startsWith("lib/"+abi+"/")&&n.endsWith(".so"))return true;}
            return false;
        }
    }
    public static String digestCopy(InputStream in, OutputStream out, long expected) throws Exception { return digestCopy(in,out,expected,null); }
    public static String digestCopy(InputStream in, OutputStream out, long expected, java.util.function.IntConsumer progress) throws Exception {
        if (expected <= 0 || expected > MAX_APK) throw new IOException("Invalid package size");
        MessageDigest md = MessageDigest.getInstance("SHA-256");
        byte[] b = new byte[65536]; long total = 0; int n, last=-1;
        while ((n = in.read(b)) != -1) {
            total += n; if (total > expected) throw new IOException("Package exceeds declared size");
            md.update(b,0,n); out.write(b,0,n);
            if(progress!=null){int percent=(int)(total*100/expected);if(percent!=last){last=percent;progress.accept(percent);}}
            if(Thread.currentThread().isInterrupted())throw new InterruptedIOException("Download interrupted");
        }
        if (total != expected) throw new IOException("Incomplete package");
        StringBuilder hex = new StringBuilder(); for (byte x: md.digest()) hex.append(String.format(java.util.Locale.ROOT,"%02x",x & 255));
        return hex.toString();
    }
}
