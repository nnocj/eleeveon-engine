package com.eleeveon.hub;

import org.json.*;
import java.io.*;
import java.net.*;
import java.nio.charset.StandardCharsets;
import java.util.*;
import javax.net.ssl.HttpsURLConnection;

final class MobileCatalog {
    static final class Release {
        final String version, architecture, url, sha256;
        final long bytes; final int minApi;
        Release(JSONObject j) throws JSONException {
            if(j.length()!=11 || !MobilePolicy.WORLDS_ID.equals(j.getString("id")) || !"applications".equals(j.getString("division")) || !MobilePolicy.ZEVOTU_PACKAGE.equals(j.getString("packageName"))) throw new JSONException("Invalid Android product");
            if(j.getString("name").trim().isEmpty() || j.getString("name").length()>120) throw new JSONException("Invalid product name");
            version=j.getString("version"); architecture=j.getString("architecture"); url=j.getString("url"); sha256=j.getString("sha256");
            Object size=j.get("bytes"), api=j.get("minApi");
            if(!(size instanceof Integer || size instanceof Long) || !(api instanceof Integer || api instanceof Long)) throw new JSONException("Invalid numeric metadata");
            bytes=j.getLong("bytes"); long apiValue=j.getLong("minApi"); minApi=(int)apiValue;
            MobilePolicy.https(url);
            if(version.trim().isEmpty() || version.length()>120 || version.matches("(?s).*[\\x00-\\x1f].*") || !Arrays.asList("arm64","armv7","x86_64").contains(architecture) || !sha256.matches("[0-9a-f]{64}") || bytes<=0 || bytes>MobilePolicy.MAX_APK || apiValue<26 || apiValue>1000) throw new JSONException("Invalid release metadata");
        }
    }
    static List<Release> parse(String data) throws JSONException {
        JSONObject j=new JSONObject(data); if(j.getInt("schemaVersion")!=1) throw new JSONException("Unsupported catalog");
        JSONArray a=j.getJSONArray("releases"); if(a.length()>500) throw new JSONException("Too many releases");
        List<Release> releases=new ArrayList<>(); Set<String> keys=new HashSet<>();
        for(int i=0;i<a.length();i++) {
            JSONObject r=a.getJSONObject(i); if(!"android".equals(r.getString("platform"))) continue;
            Release x=new Release(r); if(!keys.add(x.version+"/"+x.architecture)) throw new JSONException("Duplicate release"); releases.add(x);
        }
        return releases;
    }
    static HttpsURLConnection connect(String url) throws Exception {
        HttpsURLConnection c=(HttpsURLConnection)MobilePolicy.https(url).toURL().openConnection();
        c.setInstanceFollowRedirects(false); c.setConnectTimeout(20000); c.setReadTimeout(30000); c.setRequestProperty("User-Agent","EleeveonHub-Android-Preview/0.1");
        try { if(c.getResponseCode()!=200) throw new IOException("Publisher returned HTTP "+c.getResponseCode()+" (use final HTTPS URL)"); return c; }
        catch(Exception e){c.disconnect();throw e;}
    }
    static String fetch(String url) throws Exception {
        HttpsURLConnection c=connect(url);
        try(InputStream in=c.getInputStream(); ByteArrayOutputStream out=new ByteArrayOutputStream()){
            byte[] b=new byte[8192]; int n; while((n=in.read(b))!=-1){if(out.size()+n>MobilePolicy.MAX_CATALOG)throw new IOException("Catalog too large");out.write(b,0,n);}
            String text=new String(out.toByteArray(),StandardCharsets.UTF_8); parse(text); return text;
        }finally{c.disconnect();}
    }
}
