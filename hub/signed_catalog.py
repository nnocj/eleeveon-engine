"""Phase H public-catalog wire contract, with a pinned key and local rollback ledger."""
import base64
import hashlib
import json
import re
import sqlite3
import time
from pathlib import Path
from urllib.parse import urlsplit

LIMIT=1024*1024
MAX_AGE=7*86400
MAX_BYTES=8*1024**3
PRODUCTS={
    'eleeveon.hub':('Eleeveon Hub','hub'),
    'eleeveon.worlds':('Eleeveon Worlds','applications'),
    'eleeveon.studio':('Eleeveon Studio','studio'),
    'eleeveon.engine':('Eleeveon Engine SDK','engine'),
}
VERSION=re.compile(r'(0|[1-9][0-9]{0,8})\.(0|[1-9][0-9]{0,8})\.(0|[1-9][0-9]{0,8})(?:-[0-9A-Za-z]+(?:[.-][0-9A-Za-z]+)*)?')
TRUST=Path(__file__).with_name('release_trust.json')

def require(ok,message):
    if not ok: raise ValueError(message)

def pairs(items):
    obj={}
    for k,v in items:
        require(k not in obj,'Duplicate JSON key')
        obj[k]=v
    return obj

def parse(raw):
    return json.loads(raw.decode('utf-8') if isinstance(raw,bytes) else raw,object_pairs_hook=pairs,
                      parse_constant=lambda x: (_ for _ in ()).throw(ValueError('Invalid JSON constant')))

def fields(obj,expected):
    require(isinstance(obj,dict) and set(obj)==set(expected.split()),'Invalid catalog fields')

def b64(s,limit):
    require(isinstance(s,str) and len(s)<=((limit+2)//3)*4,'Invalid base64 size')
    try: b=base64.b64decode(s,validate=True)
    except (ValueError,TypeError) as exc: raise ValueError('Invalid base64') from exc
    require(len(b)<=limit and base64.b64encode(b).decode()==s,'Invalid base64 encoding')
    return b

def origin(s):
    require(isinstance(s,str) and len(s)<=2048 and not any(ord(c)<=32 or c=='\\' for c in s),'Invalid origin')
    u=urlsplit(s)
    require(u.scheme=='https' and u.hostname and u.netloc==u.hostname and u.path in ('','/') and not u.query and not u.fragment and re.fullmatch(r'[a-z0-9.-]+',u.hostname),'Dedicated HTTPS origin required')
    return 'https://'+u.hostname

def trust():
    cfg=parse(TRUST.read_bytes())
    fields(cfg,'schemaVersion enabled origin publicKeySpki')
    require(type(cfg['schemaVersion']) is int and cfg['schemaVersion']==1 and cfg['enabled'] is True,'Official signed downloads are not configured')
    base=origin(cfg['origin'])
    b64(cfg['publicKeySpki'],128)
    return base,cfg['publicKeySpki']

def release(r,base):
    fields(r,'id name division version platform architecture format filename bytes sha256')
    require(isinstance(r['id'],str) and r['id'] in PRODUCTS and (r['name'],r['division'])==PRODUCTS[r['id']],'Unknown or mismatched product')
    v=r['version']; require(isinstance(v,str) and len(v)<=64 and VERSION.fullmatch(v),'Invalid version')
    product=r['id']; prefix=f'{product}-{v}'
    if (r['platform'],r['architecture'])==('windows','x86_64'):
        fmt='independent-sdk-zip' if product=='eleeveon.engine' else 'sealed-flat-zip'
        filename=prefix+'-windows-x86_64'+('-ucrt64' if product=='eleeveon.engine' else '')+'.zip'
    elif product=='eleeveon.worlds' and (r['platform'],r['architecture'])==('android','arm64'):
        fmt='apk'; filename=prefix+'-android-arm64.apk'
    else: raise ValueError('Unsupported target')
    require(r['format']==fmt and r['filename']==filename,'Unexpected release format or filename')
    require(type(r['bytes']) is int and 0<r['bytes']<=(2*1024**3 if fmt=='apk' else MAX_BYTES),'Invalid artifact size')
    require(isinstance(r['sha256'],str) and re.fullmatch('[a-f0-9]{64}',r['sha256']),'Invalid artifact hash')
    return dict(r,url=f'{base}/releases/{product}/{v}/{filename}')

def verify(raw,key,base,now=None):
    require(isinstance(raw,bytes) and len(raw)<=LIMIT,'Catalog too large')
    base=origin(base)
    envelope=parse(raw); fields(envelope,'algorithm payload signature')
    require(envelope['algorithm']=='Ed25519','Unsupported signature algorithm')
    payload=b64(envelope['payload'],LIMIT); sig=b64(envelope['signature'],64)
    require(len(sig)==64,'Invalid signature length')
    # Lazy import: local-only Hub operation continues if dependency not installed.
    try:
        from cryptography.hazmat.primitives.serialization import load_der_public_key
        from cryptography.hazmat.primitives.asymmetric.ed25519 import Ed25519PublicKey
        from cryptography.exceptions import InvalidSignature
    except ImportError as exc: raise ValueError('Install the Hub cryptography dependency before online distribution') from exc
    pub=load_der_public_key(b64(key,128))
    require(isinstance(pub,Ed25519PublicKey),'Expected Ed25519 public key')
    try: pub.verify(sig,payload)
    except InvalidSignature as exc: raise ValueError('Publisher signature invalid') from exc
    data=parse(payload); fields(data,'schemaVersion purpose origin issuedAt expiresAt releases')
    require(type(data['schemaVersion']) is int and data['schemaVersion']==1 and data['purpose']=='eleeveon-public-downloads-v1' and data['origin']==base,'Catalog purpose or origin mismatch')
    now=int(time.time()) if now is None else now
    a,b=data['issuedAt'],data['expiresAt']
    require(type(a) is int and type(b) is int and a<=now+60 and a<b and now<b and b-a<=MAX_AGE,'Catalog expired or invalid validity')
    require(isinstance(data['releases'],list) and len(data['releases'])<=200,'Invalid release count')
    seen=set(); result=[]
    for item in data['releases']:
        r=release(item,base)
        k=tuple(r[x] for x in ('id','version','platform','architecture'))
        require(k not in seen,'Duplicate release'); seen.add(k); result.append(r)
    return a,hashlib.sha256(payload).hexdigest(),result

def stable_version(v):
    require(isinstance(v,str) and VERSION.fullmatch(v) and '-' not in v,'Only stable release installation is supported')
    return tuple(map(int,v.split('.')))

def ledger(root):
    # Same local library as existing Hub preferences. No credential storage.
    from scripts import package_app as p
    root=Path(root)
    require(not p.linked(root),'Linked library root')
    root.mkdir(parents=True,exist_ok=True)
    path=p.no_links(root,p.safe_path('.hub-signed-catalog.sqlite3'))
    db=sqlite3.connect(str(path),timeout=10)
    try:
        db.execute('CREATE TABLE IF NOT EXISTS state (id INTEGER PRIMARY KEY CHECK(id=1), pin TEXT NOT NULL, issued INTEGER NOT NULL, digest TEXT NOT NULL, raw BLOB)')
        db.execute('CREATE TABLE IF NOT EXISTS artifacts (identity TEXT PRIMARY KEY, digest TEXT NOT NULL, bytes INTEGER NOT NULL)')
        db.commit()
        return db
    except BaseException:
        db.close(); raise

def pin(base,key):
    return hashlib.sha256((base+'\n'+key).encode()).hexdigest()

def remember(root,raw,base,key,now=None):
    issued,digest,releases=verify(raw,key,base,now)
    db=ledger(root)
    try:
        with db:
            db.execute('BEGIN IMMEDIATE')
            old=db.execute('SELECT pin,issued,digest FROM state WHERE id=1').fetchone()
            if old:
                require(old[0]==pin(base,key),'Publisher pin changed; supervised trust migration required')
                require(issued>old[1] or (issued==old[1] and digest==old[2]),'Catalog rollback or conflicting same-time publication')
            for r in releases:
                identity='|'.join(r[x] for x in ('id','version','platform','architecture'))
                previous=db.execute('SELECT digest,bytes FROM artifacts WHERE identity=?',(identity,)).fetchone()
                require(previous is None or previous==(r['sha256'],r['bytes']),'Published artifact identity changed; bump version')
                db.execute('INSERT OR IGNORE INTO artifacts VALUES (?,?,?)',(identity,r['sha256'],r['bytes']))
            db.execute('INSERT OR REPLACE INTO state VALUES(1,?,?,?,?)',(pin(base,key),issued,digest,raw))
        return releases
    finally: db.close()

def cached(root,base,key,now=None):
    db=ledger(root)
    try: row=db.execute('SELECT pin,issued,digest,raw FROM state WHERE id=1').fetchone()
    finally: db.close()
    if not row or row[3] is None: return []
    require(row[0]==pin(base,key),'Publisher pin changed; supervised trust migration required')
    issued,digest,releases=verify(row[3],key,base,now)
    require((issued,digest)==row[1:3],'Cached catalog differs from rollback ledger')
    return releases

def clear(root):
    db=ledger(root)
    try:
        with db: db.execute('UPDATE state SET raw=NULL WHERE id=1')
    finally: db.close()
