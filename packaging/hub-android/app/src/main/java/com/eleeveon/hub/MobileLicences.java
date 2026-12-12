package com.eleeveon.hub;

import android.content.Context;
import android.content.SharedPreferences;
import android.util.Base64;
import org.json.JSONObject;
import java.io.*;
import java.math.BigInteger;
import java.nio.charset.StandardCharsets;
import java.security.KeyFactory;
import java.security.PublicKey;
import java.security.Signature;
import java.security.spec.RSAPublicKeySpec;
import java.util.UUID;

/** Offline signed tickets for Hub; no access tokens persisted. */
final class MobileLicences {
    static final String PRODUCT="eleeveon.worlds", PURPOSE="eleeveon-developer-preview-licence";
    static final long TTL=7*86400L;
    static PublicKey key(Context c)throws Exception {
        JSONObject d;
        try(InputStream in=c.getAssets().open("licence-config.json")){d=new JSONObject(MobileAccounts.read(in));}
        if(d.getInt("schemaVersion")!=1||!(d.get("enabled") instanceof Boolean))throw new IOException("Invalid licence configuration");
        if(!d.getBoolean("enabled"))return null;
        JSONObject k=d.getJSONObject("key");String hex=k.getString("modulus");
        if(!hex.matches("[0-9a-f]{512,1024}")||k.getInt("exponent")!=65537)throw new IOException("Invalid licence key");
        BigInteger n=new BigInteger(hex,16);if(n.bitLength()<2048||n.bitLength()>4096||!n.testBit(0))throw new IOException("Invalid licence key");
        return KeyFactory.getInstance("RSA").generatePublic(new RSAPublicKeySpec(n,BigInteger.valueOf(65537)));
    }
    static String id(String s)throws IOException {try{if(!UUID.fromString(s).toString().equals(s))throw new IllegalArgumentException();return s;}catch(Exception e){throw new IOException("Invalid installation identity");}}
    static JSONObject verify(JSONObject envelope,PublicKey key,String account,String installation,long now)throws Exception {
        if(envelope.length()!=2)throw new IOException("Invalid licence envelope");
        String p=envelope.getString("payload"),s=envelope.getString("signature");if(p.length()>16000||s.length()>1024)throw new IOException("Oversize licence");
        byte[] bytes=Base64.decode(p,Base64.DEFAULT),sig=Base64.decode(s,Base64.DEFAULT);
        Signature verifier=Signature.getInstance("SHA256withRSA");verifier.initVerify(key);verifier.update(bytes);
        if(!verifier.verify(sig))throw new IOException("Invalid licence signature");
        JSONObject r=new JSONObject(new String(bytes,StandardCharsets.UTF_8));
        if(r.length()!=8||r.getInt("schemaVersion")!=1||!PURPOSE.equals(r.getString("purpose"))||!id(account).equals(r.getString("accountId"))||!id(installation).equals(r.getString("installationId"))||!PRODUCT.equals(r.getString("productId"))||!"android".equals(r.getString("platform")))throw new IOException("Licence identity mismatch");
        Object i=r.get("issuedAt"),e=r.get("expiresAt");if(!(i instanceof Long||i instanceof Integer)||!(e instanceof Long||e instanceof Integer))throw new IOException("Invalid licence time");
        long issued=((Number)i).longValue(),expires=((Number)e).longValue();if(issued<0||issued>now||expires<=now||expires-issued!=TTL)throw new IOException("Licence expired or system time invalid");return r;
    }
    static SharedPreferences prefs(Context c){return c.getSharedPreferences("licences",Context.MODE_PRIVATE);}
    static synchronized String installation(Context c)throws IOException {SharedPreferences p=prefs(c);String id=p.getString("installationId",null);if(id==null){id=UUID.randomUUID().toString();if(!p.edit().putString("installationId",id).commit())throw new IOException("Unable to save installation ID");}return id(id);}
    static synchronized void select(Context c,String account)throws IOException {id(account);SharedPreferences p=prefs(c);if(!account.equals(p.getString("accountId",null))&&!p.edit().remove("ticket").putString("accountId",account).commit())throw new IOException("Unable to save licence account");}
    static synchronized void clear(Context c)throws IOException {if(!prefs(c).edit().remove("ticket").remove("accountId").commit())throw new IOException("Unable to clear local licences");}
    static boolean valid(Context c)throws Exception {PublicKey k=key(c);if(k==null)return true;SharedPreferences p=prefs(c);String a=p.getString("accountId",null),t=p.getString("ticket",null);if(a==null||t==null)return false;try{verify(new JSONObject(t),k,a,installation(c),System.currentTimeMillis()/1000);return true;}catch(Exception e){return false;}}
    static void activate(Context c,MobileAccounts.Session session)throws Exception {PublicKey k=key(c);if(k==null)return;if(session==null||!session.active())throw new IOException("Sign in to acquire or renew your free licence");MobileAccounts.Config cfg=MobileAccounts.load(c);if(cfg==null)throw new IOException("Accounts not configured");select(c,session.accountId);String installation=installation(c);
        JSONObject body=new JSONObject().put("installationId",installation).put("productId",PRODUCT).put("platform","android");
        JSONObject ticket=MobileAccounts.post(cfg.api+"/v1/licences/activate","application/json",body.toString(),session.token);
        verify(ticket,k,session.accountId,installation,System.currentTimeMillis()/1000);
        if(!session.accountId.equals(prefs(c).getString("accountId",null))||!prefs(c).edit().putString("ticket",ticket.toString()).commit())throw new IOException("Unable to save licence");
    }
}
