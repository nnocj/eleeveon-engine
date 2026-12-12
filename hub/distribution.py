"""Publisher catalog and browser-mediated web applications (developer preview).

Remote catalogs are explicitly trusted by the user, HTTPS-only, and not signed yet.
They never trigger automatic installation or execution.
"""
import json
import os
from pathlib import Path
import shutil
import stat
import tempfile
from urllib.parse import urlsplit
from urllib.request import build_opener, HTTPRedirectHandler, Request
import webbrowser
import zipfile
from scripts import package_app as p

CATALOG_LIMIT = 1024 * 1024
ARCHIVE_LIMIT = 8 * 1024**3
UNPACK_LIMIT = 16 * 1024**3

BUILTIN = (
    dict(id='eleeveon.worlds', name='Eleeveon Worlds', division='applications', kind='native', description='Explore Zevotu and future universes.'),
    dict(id='eleeveon.schools', name='Eleeveon Schools', division='applications', kind='pwa', description='School assessment and administration. Install through a supported browser.', url='https://schools.eleeveon.com/'),
    dict(id='eleeveon.studio', name='Eleeveon Studio', division='studio', kind='native', description='Create and publish applications.'),
    dict(id='eleeveon.engine', name='Eleeveon Engine', division='engine', kind='native', description='Independent development SDK.'),
    dict(id='eleeveon.learn', name='Eleeveon Learn', division='applications', kind='planned', description='Learning platform — not yet released.'),
)

def https_url(value):
    p.require(isinstance(value,str) and len(value)<=2048 and not any(ord(c)<=32 or c=='\\' for c in value), 'Invalid HTTPS URL')
    u=urlsplit(value)
    p.require(u.scheme=='https' and u.hostname and not u.username and not u.password and not u.fragment and u.port in (None,443), 'HTTPS URL required (no credentials or custom port)')
    return value

class Redirect(HTTPRedirectHandler):
    def redirect_request(self, req, fp, code, msg, headers, newurl):
        https_url(newurl)
        p.require(urlsplit(req.full_url).hostname == urlsplit(newurl).hostname, 'Cross-host redirect blocked; use the final HTTPS URL')
        return super().redirect_request(req,fp,code,msg,headers,newurl)

def fetch(url):
    return build_opener(Redirect()).open(Request(https_url(url),headers={'User-Agent':'EleeveonHub-DeveloperPreview/0.1'}),timeout=30)

def validate_catalog(data):
    p.require(isinstance(data,dict) and data.get('schemaVersion')==1 and isinstance(data.get('releases'),list) and len(data['releases'])<=500, 'Invalid publisher catalog')
    result=[]; keys=set(); products={r['id']:r for r in BUILTIN}
    for r in data['releases']:
        p.require(isinstance(r,dict), 'Invalid release fields')
        fields={'id','name','division','version','platform','architecture','url','sha256','bytes'}
        android=r.get('platform')=='android'
        p.require(set(r)==(fields|{'packageName','minApi'} if android else fields), 'Invalid release fields')
        p.require(isinstance(r['id'],str) and p.ID.fullmatch(r['id']) and not r['id'].endswith('.previous') and r['id']!='eleeveon.hub', 'Invalid release ID')
        for k in ('name','version'):
            p.require(isinstance(r[k],str) and 0<len(r[k].strip())<=120 and not any(ord(c)<32 for c in r[k]), 'Invalid '+k)
        p.require(r['division'] in ('applications','studio','engine') and r['platform'] in ('windows','linux','macos','android') and r['architecture'] in (('x86_64','arm64','armv7') if android else ('x86_64','arm64')), 'Invalid release target')
        if android:
            p.require(r['id']=='eleeveon.worlds' and r['division']=='applications' and r['packageName']=='com.eleeveon.worlds.zevotu' and type(r['minApi']) is int and 26<=r['minApi']<=1000, 'Invalid Android release identity or API')
        if r['id'] in products:
            b=products[r['id']]; p.require(b['kind']=='native' and r['division']==b['division'], 'Release conflicts with built-in product')
        https_url(r['url']); p.require(isinstance(r['sha256'],str) and p.HEX.fullmatch(r['sha256']), 'Invalid archive checksum')
        p.require(type(r['bytes']) is int and 0<r['bytes']<=(2*1024**3 if android else ARCHIVE_LIMIT), 'Invalid archive size')
        key=tuple(r[k] for k in ('id','version','platform','architecture')); p.require(key not in keys,'Duplicate release target'); keys.add(key)
        result.append(dict(r))
    return result

def state_path(root):
    return p.no_links(Path(root),p.safe_path('.hub-distribution.json'))

def load(root):
    path=state_path(root)
    if not path.exists(): return {'source':None,'releases':[],'saved':[]}
    p.require(path.stat().st_size<=2*CATALOG_LIMIT, 'Oversized distribution preferences')
    d=json.loads(path.read_text(encoding='utf-8'))
    p.require(isinstance(d,dict) and set(d)=={'source','releases','saved'}, 'Invalid distribution preferences')
    if d['source'] is not None: https_url(d['source'])
    d['releases']=validate_catalog({'schemaVersion':1,'releases':d['releases']})
    p.require(isinstance(d['saved'],list) and all(x=='eleeveon.schools' for x in d['saved']), 'Invalid saved web apps')
    return d

def save(root,d):
    path=state_path(root); path.parent.mkdir(parents=True,exist_ok=True)
    fd,tmp=tempfile.mkstemp(prefix='.hub-distribution-',dir=path.parent)
    try:
        with os.fdopen(fd,'w',encoding='utf-8') as f:
            json.dump(d,f,indent=2); f.flush(); os.fsync(f.fileno())
        os.replace(tmp,path)
    finally:
        if os.path.exists(tmp): os.unlink(tmp)

def sync(root,url):
    https_url(url)
    with fetch(url) as response:
        raw=response.read(CATALOG_LIMIT+1)
    p.require(len(raw)<=CATALOG_LIMIT,'Publisher catalog too large')
    releases=validate_catalog(json.loads(raw))
    d=load(root); d.update(source=url,releases=releases); save(root,d); return len(releases)

def clear(root):
    d=load(root); d.update(source=None,releases=[]); save(root,d)

def save_web(root, app_id, enabled):
    p.require(app_id=='eleeveon.schools','Unknown web application')
    d=load(root); d['saved']=[app_id] if enabled else []; save(root,d)

def open_web(app_id):
    app=next((r for r in BUILTIN if r['id']==app_id and r['kind']=='pwa'),None)
    p.require(app is not None,'Unknown web application')
    p.require(webbrowser.open(https_url(app['url']),new=2),'Could not open browser')


def unpack(archive, destination):
    # Only regular files, flat package root, bounded expansion, no path traversal,
    # no links, no duplicates/case collisions, no overwrite of extracted files.
    with zipfile.ZipFile(archive) as z:
        infos=z.infolist(); p.require(len(infos)<=100000,'Too many archive entries')
        p.require(sum(i.file_size for i in infos)<=UNPACK_LIMIT,'Expanded package too large')
        p.require(shutil.disk_usage(destination).free>=sum(i.file_size for i in infos),'Insufficient disk space')
        seen=set(); spelling={}
        for i in infos:
            path=p.safe_path(i.filename.rstrip('/') if i.is_dir() else i.filename)
            mode=stat.S_IFMT(i.external_attr>>16)
            p.require(mode in (0,stat.S_IFREG,stat.S_IFDIR) and (mode!=stat.S_IFDIR or i.is_dir()),'Unsupported archive entry')
            key=str(path).casefold(); p.require(key not in seen,'Duplicate archive entry'); seen.add(key)
            for prefix in (path,*path.parents):
                k=str(prefix).casefold(); p.require(k not in spelling or spelling[k]==str(prefix),'Case-colliding archive path'); spelling[k]=str(prefix)
            target=destination.joinpath(*path.parts)
            if i.is_dir(): target.mkdir(parents=True,exist_ok=True); continue
            target.parent.mkdir(parents=True,exist_ok=True)
            with z.open(i) as src,target.open('xb') as dst: shutil.copyfileobj(src,dst,1024*1024)
            if os.name!='nt': target.chmod(0o755 if i.external_attr>>16 & 0o111 else 0o644)

def install_release(root, release):
    r=validate_catalog({'schemaVersion':1,'releases':[release]})[0]
    p.require(r in load(root)['releases'],'Release not in saved trusted catalog')
    p.require((r['platform'],r['architecture'])==p.host(),'Unsupported device')
    root=Path(root); p.require(not p.linked(root),'Linked library root'); root.mkdir(parents=True,exist_ok=True)
    p.require(shutil.disk_usage(root).free>=r['bytes'],'Insufficient download space')
    with tempfile.TemporaryDirectory(prefix='.hub-download-',dir=root) as tmp:
        tmp=Path(tmp); archive=tmp/'package.zip'; count=0
        with fetch(r['url']) as response,archive.open('xb') as out:
            while chunk:=response.read(1024*1024):
                count+=len(chunk); p.require(count<=r['bytes'],'Download exceeds declared size'); out.write(chunk)
        p.require(count==r['bytes'] and p.digest(archive)==r['sha256'],'Archive size or SHA-256 mismatch')
        dest=tmp/'package'; dest.mkdir(); unpack(archive,dest)
        m=p.read(dest,verify=True)
        p.require(all(m[k]==r[k] for k in ('id','version','division','platform','architecture')), 'Package identity differs from catalog')
        return p.install(dest,root)
