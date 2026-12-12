#!/usr/bin/env python3
"""Build and deploy the independent Java Android Hub. No native compilation or uninstall."""
import argparse
import os
from pathlib import Path
import re
import shutil
import sys
import tempfile
import json
from android import sdk_path, tool, run, Failure, sha256

ROOT=Path(__file__).resolve().parents[1]
PROJECT=ROOT/'packaging/hub-android'
OUTPUT=ROOT/'release/Android/EleeveonHub-debug.apk'
PACKAGE='com.eleeveon.hub'

def verify(sdk, apk, package=PACKAGE):
    if not apk.is_file(): raise Failure(f'APK missing: {apk}')
    run([tool(sdk,'build-tools/35.0.0/apksigner'),'verify',str(apk)])
    badging=run([tool(sdk,'build-tools/35.0.0/aapt'),'dump','badging',str(apk)])
    match=re.search(r"^package: name='([^']+)' versionCode='(\d+)' versionName='([^']+)'",badging,re.M)
    api=re.search(r"^sdkVersion:'(\d+)'",badging,re.M)
    if not match or match[1]!=package or not api or int(api[1])<26: raise Failure('Unexpected APK identity or minimum Android API')
    return match[3], int(api[1]), badging

def build(sdk, gradle=None):
    for path in ('platforms/android-35/android.jar','build-tools/35.0.0'):
        if not (sdk/path).exists(): raise Failure('Missing SDK component '+path)
    java=Path(os.environ['JAVA_HOME'])/'bin'/('java.exe' if os.name=='nt' else 'java') if os.environ.get('JAVA_HOME') else shutil.which('java')
    if not java or not re.search(r'version "17(?:[.\"]|$)',run([java,'-version'])): raise Failure('Select JDK 17.')
    gradle=gradle or shutil.which('gradle') or shutil.which('gradle.bat')
    if not gradle: raise Failure('Gradle 8.9 required.')
    env=dict(os.environ,ANDROID_HOME=str(sdk),ANDROID_SDK_ROOT=str(sdk))
    if not re.search(r'^Gradle 8\.9\s*$',run([gradle,'--version'],env=env,cwd=PROJECT),re.M): raise Failure('Gradle 8.9 required.')
    props=PROJECT/'local.properties'
    if props.exists():
        for line in props.read_text(encoding='utf-8').splitlines():
            if line.lstrip().startswith('sdk.dir=') and Path(line.split('=',1)[1].replace('\\:',':').replace('\\\\','\\').replace('\\ ',' ')).resolve()!=sdk: raise Failure('local.properties points to another SDK.')
    run([gradle,'--no-daemon','--max-workers=1',':app:assembleDebug'],env=env,cwd=PROJECT,capture=False)
    built=PROJECT/'app/build/outputs/apk/debug/app-debug.apk';verify(sdk,built)
    OUTPUT.parent.mkdir(parents=True,exist_ok=True)
    with tempfile.NamedTemporaryFile(dir=OUTPUT.parent,delete=False) as f: temporary=Path(f.name)
    try: shutil.copyfile(built,temporary);os.replace(temporary,OUTPUT)
    finally: temporary.unlink(missing_ok=True)
    OUTPUT.with_suffix('.apk.sha256').write_text(f'{sha256(OUTPUT)}  {OUTPUT.name}\n',encoding='ascii')
    print('Built:',OUTPUT);return OUTPUT

def device(adb,serial):
    prefix=[adb,'-s',serial] if serial else [adb,'-d']
    selected=run(prefix+['get-serialno']);prefix=[adb,'-s',selected]
    if run(prefix+['get-state'])!='device':raise Failure('Device not ready')
    api=run(prefix+['shell','getprop','ro.build.version.sdk'])
    if not api.isdigit() or int(api)<26:raise Failure('Android 8.0 or newer required')
    return prefix

def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('action',choices=['build','install','launch','deploy','devices','catalog-entry']);p.add_argument('--sdk');p.add_argument('--gradle');p.add_argument('--serial');p.add_argument('--apk',type=Path);p.add_argument('--url');a=p.parse_args()
    try:
        sdk=sdk_path(a.sdk)
        if a.action=='catalog-entry':
            if not a.apk or not a.url:raise Failure('Provide --apk PATH --url FINAL_HTTPS_URL for the signed Zevotu APK')
            version,api,badging=verify(sdk,a.apk,'com.eleeveon.worlds.zevotu')
            if "'arm64-v8a'" not in next((x for x in badging.splitlines() if x.startswith('native-code:')),''):raise Failure('Current Zevotu release must support arm64-v8a')
            sys.path.insert(0,str(ROOT));from hub.distribution import validate_catalog
            entry=dict(id='eleeveon.worlds',name='Eleeveon Worlds',division='applications',version=version,platform='android',architecture='arm64',packageName='com.eleeveon.worlds.zevotu',minApi=api,url=a.url,sha256=sha256(a.apk),bytes=a.apk.stat().st_size)
            validate_catalog(dict(schemaVersion=1,releases=[entry]));print(json.dumps(entry,indent=2));return 0
        if a.action=='build':build(sdk,a.gradle);return 0
        adb=tool(sdk,'platform-tools/adb')
        if a.action=='devices':print(run([adb,'devices','-l']));return 0
        prefix=device(adb,a.serial)
        if a.action in ('install','deploy'):
            apk=build(sdk,a.gradle) if a.action=='deploy' else (a.apk or OUTPUT);verify(sdk,apk)
            result=run(prefix+['install','-r',str(apk)]);print(result)
            if not re.search(r'^Success\s*$',result,re.M):raise Failure('Installation not confirmed')
        if a.action in ('launch','deploy'):
            result=run(prefix+['shell','am','start','-W','-n',PACKAGE+'/.HubActivity']);print(result)
            if not re.search(r'^Status:\s*ok\s*$',result,re.M|re.I):raise Failure('Launch not confirmed')
        return 0
    except (Failure,OSError,ValueError) as e:print('ERROR:',e,file=sys.stderr);return 1
if __name__=='__main__':sys.exit(main())
