package com.eleeveon.hub;

import android.content.Context;
import android.net.Uri;
import android.os.SystemClock;
import android.util.Base64;
import org.json.JSONObject;
import java.io.*;
import java.net.URL;
import java.net.URLEncoder;
import java.nio.charset.StandardCharsets;
import java.security.MessageDigest;
import java.security.SecureRandom;
import java.util.UUID;
import javax.net.ssl.HttpsURLConnection;

/** Native OAuth public client. No secrets, password forms or persistent tokens. */
final class MobileAccounts {
    static final String CLIENT="eleeveon-hub-android", REDIRECT="com.eleeveon.hub://oauth/callback";
    static final SecureRandom RANDOM=new SecureRandom();
    static final class Config {final String issuer,api;Config(String i,String a){issuer=i;api=a;}}
    static final class Pending {
        final Config config;final String verifier=random(48), state=random(32);final long deadline=SystemClock.elapsedRealtime()+180000;
        Pending(Config c){config=c;}
        Uri authorization() throws Exception {
            String challenge=Base64.encodeToString(MessageDigest.getInstance("SHA-256").digest(verifier.getBytes(StandardCharsets.US_ASCII)),Base64.URL_SAFE|Base64.NO_PADDING|Base64.NO_WRAP);
            return Uri.parse(config.issuer+"/protocol/openid-connect/auth").buildUpon().appendQueryParameter("client_id",CLIENT).appendQueryParameter("response_type","code").appendQueryParameter("scope","openid").appendQueryParameter("redirect_uri",REDIRECT).appendQueryParameter("state",state).appendQueryParameter("code_challenge",challenge).appendQueryParameter("code_challenge_method","S256").appendQueryParameter("prompt","login").build();
        }
        String code(Uri uri) throws Exception {
            if(SystemClock.elapsedRealtime()>=deadline||uri==null||!REDIRECT.equals(uri.buildUpon().clearQuery().fragment(null).build().toString())||uri.getFragment()!=null||uri.getQueryParameters("state").size()!=1||!MessageDigest.isEqual(state.getBytes(StandardCharsets.UTF_8),uri.getQueryParameter("state").getBytes(StandardCharsets.UTF_8)))return null;
            if(uri.getQueryParameterNames().contains("iss")&&(uri.getQueryParameters("iss").size()!=1||!config.issuer.equals(uri.getQueryParameter("iss"))))return null;
            if(uri.getQueryParameterNames().contains("error"))throw new IOException("Sign-in declined");
            if(uri.getQueryParameters("code").size()!=1)return null;String code=uri.getQueryParameter("code");return code!=null&&!code.isEmpty()&&code.length()<=4096?code:null;
        }
    }
    static final class Session {final String accountId,token;final long expiry;Session(String id,String t,long e){accountId=id;token=t;expiry=e;}boolean active(){return SystemClock.elapsedRealtime()<expiry;}}
    private static String random(int n){byte[] b=new byte[n];RANDOM.nextBytes(b);return Base64.encodeToString(b,Base64.URL_SAFE|Base64.NO_PADDING|Base64.NO_WRAP);}
    static String httpsBase(String s) throws Exception {
        if(s==null||s.length()>512||!s.startsWith("https://")||s.endsWith("/")||s.contains("?")||s.contains("#")||s.contains("\\"))throw new IOException("Invalid account URL");
        for(int i=0;i<s.length();i++)if(s.charAt(i)<=32||s.charAt(i)==127)throw new IOException("Invalid account URL");
        URL u=new URL(s);if(u.getHost().isEmpty()||u.getUserInfo()!=null)throw new IOException("Invalid account URL");return s;
    }
    static Config load(Context c) throws Exception {
        JSONObject d;try(InputStream in=c.getAssets().open("accounts-config.json")){d=new JSONObject(read(in));}
        if(d.optInt("schemaVersion")!=1)throw new IOException("Invalid account configuration");
        String issuer=d.getString("issuer"),api=d.getString("apiBase");if(issuer.isEmpty()&&api.isEmpty())return null;
        return new Config(httpsBase(issuer),httpsBase(api));
    }
    static String read(InputStream in)throws IOException{ByteArrayOutputStream out=new ByteArrayOutputStream();byte[] b=new byte[4096];int n;while((n=in.read(b))!=-1){if(out.size()+n>65536)throw new IOException("Oversize response");out.write(b,0,n);}return new String(out.toByteArray(),StandardCharsets.UTF_8);}
    private static String enc(String s)throws Exception{return URLEncoder.encode(s,"UTF-8");}
    static JSONObject post(String url,String type,String body,String token)throws Exception{
        HttpsURLConnection c=(HttpsURLConnection)new URL(url).openConnection();try{c.setInstanceFollowRedirects(false);c.setConnectTimeout(15000);c.setReadTimeout(15000);c.setRequestMethod("POST");c.setDoOutput(true);c.setRequestProperty("Accept","application/json");c.setRequestProperty("Content-Type",type);if(token!=null)c.setRequestProperty("Authorization","Bearer "+token);byte[] bytes=body.getBytes(StandardCharsets.UTF_8);c.setFixedLengthStreamingMode(bytes.length);try(OutputStream o=c.getOutputStream()){o.write(bytes);}if(c.getResponseCode()!=200&&c.getResponseCode()!=201)throw new IOException("Account request rejected");try(InputStream in=c.getInputStream()){return new JSONObject(read(in));}}finally{c.disconnect();}
    }
    static Session exchange(Pending p,String code)throws Exception{
        JSONObject t=post(p.config.issuer+"/protocol/openid-connect/token","application/x-www-form-urlencoded","grant_type=authorization_code&client_id="+enc(CLIENT)+"&code="+enc(code)+"&redirect_uri="+enc(REDIRECT)+"&code_verifier="+enc(p.verifier),null);
        String token=t.getString("access_token");Object exp=t.get("expires_in");if(!"bearer".equalsIgnoreCase(t.getString("token_type"))||!token.matches("[A-Za-z0-9._~+/=-]{1,16000}")||!(exp instanceof Integer||exp instanceof Long))throw new IOException("Invalid token response");long seconds=((Number)exp).longValue();if(seconds<1||seconds>86400)throw new IOException("Invalid expiry");long expiry=SystemClock.elapsedRealtime()+seconds*1000;
        JSONObject a=post(p.config.api+"/v1/account/session","application/json","{}",token);if(a.getInt("schemaVersion")!=1)throw new IOException("Invalid account response");String id=UUID.fromString(a.getString("accountId")).toString();if(SystemClock.elapsedRealtime()>=expiry)throw new IOException("Session expired");return new Session(id,token,expiry);
    }
}
