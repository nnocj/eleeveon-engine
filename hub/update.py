"""Signed Hub-only releases. No trust-on-first-use or unsigned update fallback."""
import base64, binascii, datetime as dt, hashlib, hmac, json, os, re, shutil, subprocess, sys, tempfile
from pathlib import Path
from scripts import package_app as p
from . import distribution as d

APP='eleeveon.hub'
TRUST=Path(__file__).with_name('update_trust.json')
MAX=128*1024
PREFIX=bytes.fromhex('3031300d060960864801650304020105000420')

def version(v):
    p.require(isinstance(v,str) and re.fullmatch(r'(0|[1-9][0-9]{0,8})\.(0|[1-9][0-9]{0,8})\.(0|[1-9][0-9]{0,8})',v), 'Invalid release version')
    return tuple(map(int,v.split('.')))

def trust():
    cfg=json.loads(TRUST.read_text(encoding='utf-8'))
    p.require(cfg.get('schemaVersion')==1 and cfg.get('url') and cfg.get('key'),'Official signed updates are not configured in this preview')
    d.https_url(cfg['url']); return cfg

def signed_payload(raw,key):
    # Strict RSASSA-PKCS1-v1_5 SHA-256 verification, with pinned RSA public key.
    p.require(len(raw)<=MAX,'Update envelope too large')
    envelope=json.loads(raw); p.require(isinstance(envelope,dict) and set(envelope)=={'payload','signature'},'Invalid signed envelope')
    payload=base64.b64decode(envelope['payload'],validate=True); signature=base64.b64decode(envelope['signature'],validate=True)
    n=int(key['modulus'],16); e=key['exponent']; k=(n.bit_length()+7)//8
    p.require(2048<=n.bit_length()<=4096 and n%2==1 and e==65537,'Unsupported publisher public key')
    p.require(len(signature)==k and int.from_bytes(signature,'big')<n,'Invalid signature length/value')
    digest=PREFIX+hashlib.sha256(payload).digest()
    expected=b'\x00\x01'+b'\xff'*(k-len(digest)-3)+b'\x00'+digest
    actual=pow(int.from_bytes(signature,'big'),e,n).to_bytes(k,'big')
    p.require(hmac.compare_digest(actual,expected),'Publisher signature verification failed')
    return json.loads(payload)

def validate(raw,key,installed,now=None):
    r=signed_payload(raw,key)
    p.require(isinstance(r,dict) and set(r)=={'schemaVersion','id','version','platform','architecture','url','sha256','bytes','expires'},'Invalid update fields')
    p.require(r['schemaVersion']==1 and r['id']==APP and (r['platform'],r['architecture'])==p.host(),'Update is not for this Hub/device')
    p.require(version(r['version'])>version(installed),'No newer signed release')
    expiry=dt.datetime.fromisoformat(r['expires'].replace('Z','+00:00'))
    instant=now or dt.datetime.now(dt.timezone.utc)
    p.require(expiry.tzinfo is not None and instant<expiry<=instant+dt.timedelta(days=7,minutes=1),'Signed update expired or validity exceeds limit')
    d.https_url(r['url']); p.require(isinstance(r['sha256'],str) and p.HEX.fullmatch(r['sha256']),'Invalid update hash')
    p.require(type(r['bytes']) is int and 0<r['bytes']<=128*1024**2,'Invalid update size')
    return r

def validate_channel(raw,cfg,installed):
    r=validate(raw,cfg['key'],installed)
    from urllib.parse import urlsplit
    channel=urlsplit(cfg['url'])
    expected=f"https://{channel.hostname}/releases/{APP}/{r['version']}/{APP}-{r['version']}-windows-x86_64.zip"
    p.require(channel.path=='/updates/hub/v1/windows-x86_64.json' and channel.netloc==channel.hostname and not channel.query and r['url']==expected,'Unexpected Hub update origin or path')
    return r

def current(target):
    m=p.read(target,verify=True); p.require(m['id']==APP and m['division']=='hub','Not an installed Hub'); return m['version']

def check(target):
    cfg=trust()
    with d.official_fetch(cfg['url']) as response: raw=response.read(MAX+1)
    return validate_channel(raw,cfg,current(target)),raw

def download(r,archive):
    count=0
    with d.official_fetch(r['url']) as response,Path(archive).open('xb') as out:
        while chunk:=response.read(1024*1024):
            count+=len(chunk); p.require(count<=r['bytes'],'Update exceeds declared size'); out.write(chunk)
    verify_archive(r,archive)

def verify_archive(r,archive):
    p.require(Path(archive).stat().st_size==r['bytes'] and p.digest(Path(archive))==r['sha256'],'Update hash or size mismatch')

def install(target,archive,raw,key):
    target=Path(target); p.require(target.name==APP,'Invalid Hub directory')
    cfg=trust(); p.require(cfg['key']==key,'Publisher trust changed'); r=validate_channel(raw,cfg,current(target)); verify_archive(r,archive)
    with tempfile.TemporaryDirectory(prefix='.hub-unpack-',dir=target.parent) as tmp:
        dest=Path(tmp); d.unpack(archive,dest); m=p.read(dest,verify=True)
        p.require(all(m[k]==r[k] for k in ('id','version','platform','architecture')) and m['division']=='hub' and m['entrypoint']=='open-eleeveon-hub.cmd','Update identity mismatch')
        return p.install(dest,target.parent,retain_previous=True)

def prepare(target,raw):
    cfg=trust(); r=validate_channel(raw,cfg,current(target))
    p.require(not (target.parent/(APP+'.previous')).exists(),'Previous Hub backup exists. Close Hub and archive the backup before the next update.')
    tmp=Path(tempfile.mkdtemp(prefix='eleeveon-update-'))
    try:
        download(r,tmp/'release.zip'); (tmp/'envelope.json').write_bytes(raw)
        # Run only the existing trusted updater outside the directory it replaces.
        for name in ('hub/__init__.py','hub/update.py','hub/update_trust.json','hub/distribution.py','hub/signed_catalog.py','hub/sdk_install.py','scripts/package_app.py'):
            dest=tmp/name; dest.parent.mkdir(exist_ok=True); shutil.copy2(Path(__file__).resolve().parents[1]/name,dest)
        return tmp
    except BaseException:
        shutil.rmtree(tmp); raise

def launch_helper(target,tmp):
    p.require(sys.platform=='win32','Restarting updater currently supports Windows only')
    subprocess.Popen([sys.executable,'-E','-s','-B','-m','hub.update',str(target),str(os.getpid())],cwd=tmp,creationflags=getattr(subprocess,'CREATE_NO_WINDOW',0))

def wait_windows(pid):
    import ctypes as c
    from ctypes import wintypes as w
    k=c.WinDLL('kernel32',use_last_error=True)
    k.OpenProcess.argtypes=[w.DWORD,w.BOOL,w.DWORD]; k.OpenProcess.restype=w.HANDLE
    k.WaitForSingleObject.argtypes=[w.HANDLE,w.DWORD]; k.WaitForSingleObject.restype=w.DWORD
    k.CloseHandle.argtypes=[w.HANDLE]
    handle=k.OpenProcess(0x100000,False,pid)
    if not handle:
        p.require(c.get_last_error()==87,'Could not wait for running Hub'); return
    try: p.require(k.WaitForSingleObject(handle,120000)==0,'Hub did not exit; update canceled')
    finally: k.CloseHandle(handle)

def main():
    target=Path(sys.argv[1]); temp=Path(__file__).resolve().parents[1]
    p.require(temp.parent==Path(tempfile.gettempdir()).resolve() and temp.name.startswith('eleeveon-update-') and (temp/'envelope.json').is_file(), 'Updater must run from prepared temporary directory')
    p.require(target.resolve()==(p.default_root().parent/'Tools'/APP).resolve(), 'Unexpected installed Hub location')
    try:
        wait_windows(int(sys.argv[2])); install(target,temp/'release.zip',(temp/'envelope.json').read_bytes(),trust()['key'])
    except Exception as exc:
        import tkinter as tk
        from tkinter import messagebox
        root=tk.Tk(); root.withdraw(); messagebox.showerror('Eleeveon Hub update',str(exc),parent=root); root.destroy()
        return 1
    finally:
        os.chdir(temp.parent); shutil.rmtree(temp,ignore_errors=True)
    subprocess.Popen([sys.executable,'-B','-m','hub','gui'],cwd=target)
    return 0

if __name__=='__main__': sys.exit(main())
