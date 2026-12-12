package com.eleeveon.hub;

import android.app.*;
import android.content.*;
import android.content.pm.*;
import android.content.res.Configuration;
import android.graphics.Color;
import android.graphics.Typeface;
import android.graphics.drawable.GradientDrawable;
import android.graphics.drawable.Drawable;
import android.net.Uri;
import android.os.*;
import android.provider.Settings;
import android.view.*;
import android.widget.*;
import java.io.*;
import java.util.*;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;
import javax.net.ssl.HttpsURLConnection;

public final class HubActivity extends Activity {
    private static final String SCHOOLS="https://schools.eleeveon.com/";
    private final ExecutorService worker=Executors.newSingleThreadExecutor();
    private android.content.SharedPreferences prefs;
    private LinearLayout root, content;
    private String section="Discover", notice="";
    private boolean busy=false, dark;
    private MobileAccounts.Pending accountPending;
    private MobileAccounts.Session accountSession;
    private int downloadPercent=-1; private ProgressBar activeProgress; private TextView progressText;
    private int bg,panel,fg,sub,accent;
    private List<MobileCatalog.Release> releases=new ArrayList<>();
    private int dp(float n){return Math.round(n*getResources().getDisplayMetrics().density);}
    @Override public void onCreate(Bundle state){super.onCreate(state);prefs=getSharedPreferences("hub",MODE_PRIVATE);if(state!=null)section=state.getString("section","Discover");loadCached();render();accountCallback(getIntent());}
    @Override protected void onNewIntent(Intent intent){super.onNewIntent(intent);accountCallback(intent);}
    @Override protected void onSaveInstanceState(Bundle state){super.onSaveInstanceState(state);state.putString("section",section);}
    @Override protected void onResume(){super.onResume();if(prefs!=null && !busy)render();}
    @Override public void onConfigurationChanged(Configuration config){super.onConfigurationChanged(config);render();}
    @Override protected void onDestroy(){worker.shutdownNow();super.onDestroy();}
    private void loadCached(){try{releases=MobileCatalog.parse(prefs.getString("catalog","{\"schemaVersion\":1,\"releases\":[]}"));}catch(Exception e){releases=new ArrayList<>();notice="Cached catalog invalid; reconnect in Settings.";}}
    private void palette(){String mode=prefs.getString("theme","System");dark="Dark".equals(mode)||("System".equals(mode)&&(getResources().getConfiguration().uiMode&Configuration.UI_MODE_NIGHT_MASK)==Configuration.UI_MODE_NIGHT_YES);bg=Color.parseColor(dark?"#101722":"#F2F5F8");panel=Color.parseColor(dark?"#1B2937":"#FFFFFF");fg=Color.parseColor(dark?"#EFF5FC":"#152535");sub=Color.parseColor(dark?"#A9BED0":"#455C71");accent=Color.parseColor(dark?"#38D4C8":"#006C65");}
    private GradientDrawable rounded(int color){GradientDrawable d=new GradientDrawable();d.setColor(color);d.setCornerRadius(dp(14));return d;}
    private LinearLayout col(){LinearLayout l=new LinearLayout(this);l.setOrientation(LinearLayout.VERTICAL);return l;}
    private LinearLayout row(){LinearLayout l=new LinearLayout(this);l.setOrientation(LinearLayout.HORIZONTAL);l.setGravity(Gravity.CENTER_VERTICAL);return l;}
    private TextView text(String s,int size,int color,boolean bold){TextView t=new TextView(this);t.setText(s);t.setTextSize(size);t.setTextColor(color);if(bold)t.setTypeface(Typeface.DEFAULT,Typeface.BOLD);t.setPadding(0,dp(3),0,dp(3));return t;}
    private void addText(LinearLayout l,String s,int size,int color,boolean bold){l.addView(text(s,size,color,bold));}
    private void gap(LinearLayout l,int size){View v=new View(this);l.addView(v,new LinearLayout.LayoutParams(1,dp(size)));}
    private Button button(String title,Runnable action){Button b=new Button(this);b.setText(title);b.setAllCaps(false);b.setTextColor(fg);b.setTextSize(14);b.setMinHeight(dp(48));b.setBackground(rounded(panel));b.setOnClickListener(v->action.run());return b;}
    private void action(LinearLayout l,String title,Runnable fn){Button b=button(title,fn);b.setEnabled(!busy);LinearLayout.LayoutParams p=new LinearLayout.LayoutParams(-1,-2);p.topMargin=dp(6);l.addView(b,p);}
    private ImageView image(String asset){ImageView v=new ImageView(this);try(InputStream in=getAssets().open(asset)){v.setImageDrawable(Drawable.createFromStream(in,null));}catch(IOException ignored){}v.setScaleType(ImageView.ScaleType.FIT_CENTER);return v;}
    private void render(){
        if(isFinishing()||isDestroyed())return;palette();root=col();root.setBackgroundColor(bg);
        getWindow().setStatusBarColor(bg);getWindow().setNavigationBarColor(bg);
        getWindow().getDecorView().setSystemUiVisibility(dark?0:View.SYSTEM_UI_FLAG_LIGHT_STATUS_BAR|View.SYSTEM_UI_FLAG_LIGHT_NAVIGATION_BAR);
        root.setOnApplyWindowInsetsListener((v,in)->{if(Build.VERSION.SDK_INT>=30){android.graphics.Insets safe=in.getInsets(WindowInsets.Type.systemBars()|WindowInsets.Type.displayCutout());v.setPadding(safe.left,safe.top,safe.right,safe.bottom);return WindowInsets.CONSUMED;}v.setPadding(in.getSystemWindowInsetLeft(),in.getSystemWindowInsetTop(),in.getSystemWindowInsetRight(),in.getSystemWindowInsetBottom());return in.consumeSystemWindowInsets();});
        getWindow().getDecorView().setSystemUiVisibility((dark?0:View.SYSTEM_UI_FLAG_LIGHT_STATUS_BAR|View.SYSTEM_UI_FLAG_LIGHT_NAVIGATION_BAR)|View.SYSTEM_UI_FLAG_LAYOUT_STABLE|View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN|View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION);
        LinearLayout header=row();header.setPadding(dp(16),dp(8),dp(16),dp(8));header.addView(image("parent-logo.png"),new LinearLayout.LayoutParams(dp(34),dp(34)));TextView title=text("  Eleeveon Hub",20,fg,true);header.addView(title,new LinearLayout.LayoutParams(0,-2,1));header.addView(button("Settings",()->go("Settings")));root.addView(header);
        ScrollView scroll=new ScrollView(this);scroll.setFillViewport(true);content=col();content.setPadding(dp(16),dp(12),dp(16),dp(18));scroll.addView(content);root.addView(scroll,new LinearLayout.LayoutParams(-1,0,1));
        if(!notice.isEmpty())addText(content,notice,14,accent,false);activeProgress=null;progressText=null;if(busy){if(downloadPercent>=0){activeProgress=new ProgressBar(this,null,android.R.attr.progressBarStyleHorizontal);activeProgress.setMax(100);activeProgress.setProgress(downloadPercent);content.addView(activeProgress,new LinearLayout.LayoutParams(-1,dp(16)));progressText=text(downloadPercent+"% downloaded",14,sub,false);content.addView(progressText);}else{ProgressBar progress=new ProgressBar(this);content.addView(progress,new LinearLayout.LayoutParams(dp(32),dp(32)));}}
        switch(section){case "Applications":apps(false);break;case "Library":apps(true);break;case "Downloads":downloads();break;case "Settings":settings();break;default:discover();}
        LinearLayout nav=row();nav.setPadding(dp(5),dp(5),dp(5),dp(5));nav.setBackgroundColor(panel);for(String tab:new String[]{"Discover","Applications","Library","Downloads"}){Button b=button(tab.equals("Applications")?"Apps":tab,()->go(tab));b.setTextColor(section.equals(tab)?accent:fg);b.setTextSize(12);b.setPadding(0,0,0,0);nav.addView(b,new LinearLayout.LayoutParams(0,dp(50),1));}root.addView(nav);
        setContentView(root);root.requestApplyInsets();
    }
    private void go(String next){section=next;render();}
    private LinearLayout card(String title,String description,String asset){LinearLayout c=col();c.setPadding(dp(14),dp(14),dp(14),dp(14));c.setBackground(rounded(panel));LinearLayout head=row();if(asset!=null)head.addView(image(asset),new LinearLayout.LayoutParams(dp(44),dp(44)));TextView t=text((asset==null?"":"  ")+title,19,fg,true);head.addView(t,new LinearLayout.LayoutParams(0,-2,1));c.addView(head);addText(c,description,14,sub,false);LinearLayout.LayoutParams p=new LinearLayout.LayoutParams(-1,-2);p.bottomMargin=dp(12);content.addView(c,p);return c;}
    private void discover(){addText(content,"DISCOVER",13,accent,true);ImageView hero=image("discover-worlds.jpg");hero.setScaleType(ImageView.ScaleType.CENTER_CROP);content.addView(hero,new LinearLayout.LayoutParams(-1,dp(getResources().getConfiguration().orientation==Configuration.ORIENTATION_LANDSCAPE?180:220)));addText(content,"Zevotu",32,fg,true);addText(content,"A world of possibilities. Explore Eleeveon Worlds in Developer Preview.",16,sub,false);addText(content,"Concept artwork · Developer Preview",12,sub,false);action(content,"Explore Worlds",()->go("Applications"));gap(content,18);LinearLayout c=card("Connected systems","For work, learning and life. Discover Schools, Worlds and the Eleeveon development ecosystem.","parent-logo.png");action(c,"Browse applications",()->go("Applications"));}
    private PackageInfo installed(){try{return getPackageManager().getPackageInfo(MobilePolicy.ZEVOTU_PACKAGE,0);}catch(PackageManager.NameNotFoundException e){return null;}}
    private List<MobileCatalog.Release> compatible(){List<MobileCatalog.Release> list=new ArrayList<>();for(MobileCatalog.Release r:releases)if(MobilePolicy.compatible(r.architecture,r.minApi,Build.VERSION.SDK_INT,Build.SUPPORTED_ABIS))list.add(r);return list;}
    private void apps(boolean library){addText(content,library?"Your library":"Applications",27,fg,true);addText(content,library?"Installed native apps and saved web apps":"Available for your device",15,sub,false);gap(content,10);
        PackageInfo installed=installed();List<MobileCatalog.Release> valid=compatible();
        if(!library||installed!=null){String status=installed!=null?"Installed · "+installed.versionName:!valid.isEmpty()?"Compatible release available":!releases.isEmpty()?"No compatible release for this device":"No published Android package configured";LinearLayout c=card("Eleeveon Worlds",status+"\nZevotu · Native Android application","worlds-icon.png");if(installed!=null)action(c,"Launch Zevotu",()->launchWorlds());if(!valid.isEmpty())action(c,installed==null?"Choose release to install":"Choose release to update",()->choose(valid));if(installed!=null)action(c,"Manage installed app",()->startActivity(new Intent(Settings.ACTION_APPLICATION_DETAILS_SETTINGS,Uri.parse("package:"+MobilePolicy.ZEVOTU_PACKAGE))));}
        boolean saved=prefs.getBoolean("schoolsSaved",false);if(!library||saved){LinearLayout c=card("Eleeveon Schools",saved?"Saved web app · Browser manages installation":"Web app / PWA · Open in your browser","schools-icon.png");action(c,"Open Schools",()->browse(SCHOOLS));action(c,"How to install Schools",()->new AlertDialog.Builder(this,dark?android.R.style.Theme_Material_Dialog_Alert:android.R.style.Theme_Material_Light_Dialog_Alert).setTitle("Install Schools").setMessage("Open Schools in a supported browser. Use its Install app or Add to Home screen command if offered. Hub cannot verify the browser's installed PWA state.").setPositiveButton("Open Schools",(d,w)->browse(SCHOOLS)).setNegativeButton("Cancel",null).show());action(c,saved?"Remove saved link":"Save to Library",()->{prefs.edit().putBoolean("schoolsSaved",!saved).apply();render();});}
        if(library&&installed==null&&!saved)addText(content,"Nothing here yet. Browse Applications to get started.",16,sub,false);
        if(!library){card("Eleeveon Studio","Desktop development application · Not available on Android","parent-logo.png");card("Eleeveon Engine","Desktop SDK · Not available on Android","parent-logo.png");card("Eleeveon Learn","Coming soon","parent-logo.png");}}
    private void downloads(){addText(content,"Downloads",27,fg,true);addText(content,busy?"An operation is running. The app uses a background worker.":"No active download. Choose an Android release from Applications.",16,sub,false);}
    private void settings(){addText(content,"Settings",27,fg,true);accountCard();licenceCard();LinearLayout device=card("This device","Android API "+Build.VERSION.SDK_INT+"\nArchitectures: "+String.join(", ",Build.SUPPORTED_ABIS)+"\nDeveloper Preview · 0.1.1",null);LinearLayout theme=card("Appearance",prefs.getString("theme","System"),null);for(String mode:new String[]{"System","Light","Dark"})action(theme,mode,()->{prefs.edit().putString("theme",mode).apply();render();});LinearLayout publisher=card("Publisher catalog",prefs.getString("source","No official endpoint configured")+"\nDeveloper Preview: manually trusted HTTPS catalogs are not digitally signed. Only enter a publisher you trust.",null);action(publisher,"Set catalog URL",()->catalogPrompt());if(prefs.contains("source"))action(publisher,"Refresh catalog",()->sync(prefs.getString("source","")));action(publisher,"Remove catalog",()->{prefs.edit().remove("source").remove("catalog").apply();loadCached();notice="Catalog removed; installed apps retained.";render();});}
    private void accountCard(){
        if(accountSession!=null&&!accountSession.active())accountSession=null;
        if(accountPending!=null&&SystemClock.elapsedRealtime()>=accountPending.deadline)accountPending=null;
        LinearLayout c=card("Eleeveon Account",accountSession!=null?"Signed in on this device · Session only":accountPending!=null?"Continue sign-in in your browser":"Sign in with your Eleeveon Account",null);
        if(accountSession!=null)action(c,"Sign out of Hub",()->{try{MobileLicences.clear(this);accountSession=null;message("Signed out locally. Offline licences cleared; installed apps retained.");}catch(Exception e){message("Could not clear local licences.");}});
        else if(accountPending!=null)action(c,"Cancel sign-in",()->{accountPending=null;message("Sign-in cancelled.");});
        else action(c,"Sign in",()->beginAccount());
    }
    private void licenceCard(){
        try{if(MobileLicences.key(this)==null){card("Product licences","Publisher licensing not configured. Local developer mode.",null);return;}
            LinearLayout c=card("Worlds · Free Developer Preview licence",MobileLicences.valid(this)?"Offline licence valid · 7-day validity from issuance":"Activation or renewal required",null);
            action(c,"Acquire / renew licence",()->activateWorlds());
            action(c,"Clear offline licence and sign out",()->{try{MobileLicences.clear(this);accountSession=null;message("Local offline licence cleared.");}catch(Exception e){message("Could not clear local licence.");}});
        }catch(Exception e){card("Product licences","Invalid publisher licence configuration",null);}
    }
    private void activateWorlds(){if(busy)return;if(accountSession==null||!accountSession.active()){message("Sign in under Settings to acquire your free licence.");return;}busy=true;notice="Activating Worlds licence…";render();MobileAccounts.Session s=accountSession;worker.execute(()->{try{MobileLicences.activate(this,s);finishOperation("Free Worlds licence activated.");}catch(Exception e){finishOperation("Activation failed. Check account, publisher configuration and connection.");}});}
    private void launchWorlds(){if(busy)return;try{if(!MobileLicences.valid(this)){section="Settings";message("Acquire or renew the Worlds licence before launching.");return;}Intent i=getPackageManager().getLaunchIntentForPackage(MobilePolicy.ZEVOTU_PACKAGE);if(i!=null)startActivity(i);else message("No launchable activity found.");}catch(Exception e){message("Licence verification failed. Check publisher configuration.");}}
    private void beginAccount(){if(busy)return;try{MobileAccounts.Config cfg=MobileAccounts.load(this);if(cfg==null){message("Account services are not configured yet. Local apps remain available.");return;}accountPending=new MobileAccounts.Pending(cfg);Intent i=new Intent(Intent.ACTION_VIEW,accountPending.authorization());startActivity(i);render();}catch(Exception e){accountPending=null;message("Unable to open account sign-in. Check browser and publisher configuration.");}}
    private void accountCallback(Intent intent){
        if(intent==null||!Intent.ACTION_VIEW.equals(intent.getAction())||intent.getData()==null)return;
        if(accountPending==null||busy){if(accountPending==null)message("No active sign-in request. Start sign-in again in Settings.");return;}
        MobileAccounts.Pending p=accountPending;String code;
        try{code=p.code(intent.getData());}catch(Exception e){accountPending=null;message("Sign-in cancelled.");return;}
        if(code==null)return;accountPending=null;busy=true;section="Settings";notice="Verifying account…";render();
        worker.execute(()->{try{MobileAccounts.Session session=MobileAccounts.exchange(p,code);runOnUiThread(()->{if(isDestroyed())return;try{if(MobileLicences.key(this)!=null)MobileLicences.select(this,session.accountId);accountSession=session;busy=false;message("Signed in to Eleeveon Account.");}catch(Exception e){busy=false;message("Could not save local licence state.");}});}catch(Exception e){finishOperation("Sign-in failed. Check provider configuration and connection.");}});
    }
    private void browse(String url){try{startActivity(new Intent(Intent.ACTION_VIEW,Uri.parse(url)));}catch(ActivityNotFoundException e){message("No compatible browser found.");}}
    private void message(String s){notice=s;render();}
    private void catalogPrompt(){EditText input=new EditText(this);input.setSingleLine(true);input.setInputType(android.text.InputType.TYPE_CLASS_TEXT|android.text.InputType.TYPE_TEXT_VARIATION_URI);input.setText(prefs.getString("source",""));new AlertDialog.Builder(this,dark?android.R.style.Theme_Material_Dialog_Alert:android.R.style.Theme_Material_Light_Dialog_Alert).setTitle("Trusted publisher catalog").setMessage("Use the final HTTPS URL of a catalog you trust. The catalog is not digitally signed yet.").setView(input).setPositiveButton("Trust and refresh",(d,w)->sync(input.getText().toString().trim())).setNegativeButton("Cancel",null).show();}
    private void finishOperation(String s){runOnUiThread(()->{if(isDestroyed())return;busy=false;downloadPercent=-1;loadCached();message(s);});}
    private void sync(String url){if(busy)return;try{MobilePolicy.https(url);}catch(Exception e){message("Enter a valid HTTPS catalog URL.");return;}busy=true;notice="Refreshing catalog…";render();worker.execute(()->{try{String data=MobileCatalog.fetch(url);if(!prefs.edit().putString("source",url).putString("catalog",data).commit())throw new IOException("Could not save catalog");finishOperation("Catalog refreshed.");}catch(Exception e){finishOperation("Refresh failed: "+e.getMessage());}});}
    private void choose(List<MobileCatalog.Release> list){String[] labels=new String[list.size()];for(int i=0;i<labels.length;i++){MobileCatalog.Release r=list.get(i);labels[i]=r.version+" · "+r.architecture+" · "+(r.bytes/(1024*1024))+" MiB";}new AlertDialog.Builder(this,dark?android.R.style.Theme_Material_Dialog_Alert:android.R.style.Theme_Material_Light_Dialog_Alert).setTitle("Choose Zevotu release").setItems(labels,(d,i)->confirm(list.get(i))).setNegativeButton("Cancel",null).show();}
    private void confirm(MobileCatalog.Release r){new AlertDialog.Builder(this,dark?android.R.style.Theme_Material_Dialog_Alert:android.R.style.Theme_Material_Light_Dialog_Alert).setTitle("Install Zevotu?").setMessage("Download "+r.version+" from your manually trusted catalog. Android will ask you to confirm installation. Only proceed if you trust the publisher.").setPositiveButton("Continue",(d,w)->download(r)).setNegativeButton("Cancel",null).show();}
    private void download(MobileCatalog.Release r){if(busy)return;if(!getPackageManager().canRequestPackageInstalls()){new AlertDialog.Builder(this,dark?android.R.style.Theme_Material_Dialog_Alert:android.R.style.Theme_Material_Light_Dialog_Alert).setTitle("Android installation permission").setMessage("Allow installation from Eleeveon Hub in system settings, then return and choose the release again. You can revoke this permission at any time.").setPositiveButton("Open settings",(d,w)->{try{startActivity(new Intent(Settings.ACTION_MANAGE_UNKNOWN_APP_SOURCES,Uri.parse("package:"+getPackageName())));}catch(ActivityNotFoundException e){message("Installation permission settings unavailable.");}}).setNegativeButton("Cancel",null).show();return;}
        busy=true;downloadPercent=0;section="Downloads";notice="Downloading and verifying Zevotu…";render();worker.execute(()->{File temporary=null;try{
            MobileLicences.activate(this,accountSession);
            if(getCacheDir().getUsableSpace()<r.bytes+32L*1024*1024)throw new IOException("Insufficient free storage");temporary=File.createTempFile("download-",".apk",getCacheDir());HttpsURLConnection c=MobileCatalog.connect(r.url);String hash;try(InputStream in=c.getInputStream();FileOutputStream out=new FileOutputStream(temporary)){hash=MobilePolicy.digestCopy(in,out,r.bytes,percent->runOnUiThread(()->{if(isDestroyed())return;downloadPercent=percent;if(activeProgress!=null)activeProgress.setProgress(percent);if(progressText!=null)progressText.setText(percent+"% downloaded");}));out.getFD().sync();}finally{c.disconnect();}
            if(!hash.equals(r.sha256))throw new IOException("SHA-256 mismatch");if(!MobilePolicy.containsAbi(temporary,r.architecture))throw new IOException("APK lacks declared native ABI");PackageInfo archive=getPackageManager().getPackageArchiveInfo(temporary.getAbsolutePath(),0);if(archive==null||!MobilePolicy.ZEVOTU_PACKAGE.equals(archive.packageName)||!r.version.equals(archive.versionName)||archive.applicationInfo.minSdkVersion!=r.minApi)throw new IOException("APK identity or API differs from catalog");
            PackageInfo old=installed();if(old!=null&&archive.versionCode<old.versionCode)throw new IOException("Version downgrade rejected");
            File verified=new File(getCacheDir(),"verified.apk");revokeUriPermission(ApkProvider.URI,Intent.FLAG_GRANT_READ_URI_PERMISSION);if(!temporary.renameTo(verified))throw new IOException("Could not stage APK");
            runOnUiThread(()->{if(isDestroyed())return;busy=false;downloadPercent=-1;message("Verified package. Confirm installation in Android.");Intent i=new Intent(Intent.ACTION_VIEW);i.setDataAndType(ApkProvider.URI,"application/vnd.android.package-archive");i.addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION);i.setClipData(ClipData.newRawUri("Zevotu APK",ApkProvider.URI));try{startActivity(i);}catch(ActivityNotFoundException e){message("Android package installer unavailable.");}});
        }catch(Exception e){finishOperation("Download failed: "+e.getMessage());}finally{if(temporary!=null)temporary.delete();}});
    }
}
