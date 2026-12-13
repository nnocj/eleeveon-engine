"""Phase I contract tests. Crypto/SQLite/ZIP are real; package manager and network are mocked."""
import base64
import datetime as dt
import hashlib
import io
import json
import os
from pathlib import Path, PurePosixPath
import re
import subprocess
import sys
import tempfile
import time
import types
import unittest
from unittest.mock import patch
import zipfile

ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT))
# Explicit test double because the original package manager is not in the overlay.
scripts=types.ModuleType('scripts'); scripts.__path__=[str(ROOT/'scripts')]
p=types.ModuleType('scripts.package_app')
def require(ok,msg):
    if not ok: raise ValueError(msg)
def safe_path(name):
    q=PurePosixPath(name)
    require(not q.is_absolute() and all(x not in ('..','.') for x in q.parts) and '\\' not in name and ':' not in name,'unsafe path')
    return q
def no_links(root,rel):
    path=Path(root)
    for x in rel.parts:
        path=path/x; require(not path.is_symlink(),'link')
    return path
p.require=require; p.safe_path=safe_path; p.no_links=no_links
p.linked=lambda path: Path(path).is_symlink()
p.digest=lambda path:hashlib.sha256(Path(path).read_bytes()).hexdigest()
p.host=lambda:('windows','x86_64')
p.app_dir=lambda root,id:Path(root)/id
p.HEX=re.compile('[a-f0-9]{64}'); p.ID=re.compile('[a-z0-9.]+')
p.read=lambda path,verify=False:json.loads((Path(path)/'eleeveon-package.json').read_text())
p.install=lambda source,root,**kw: (str(source),str(root),kw)
scripts.package_app=p
sys.modules['scripts']=scripts; sys.modules['scripts.package_app']=p

from hub import signed_catalog as sc,distribution as d,sdk_install as sdk,update
from cryptography.hazmat.primitives import hashes,serialization
from cryptography.hazmat.primitives.asymmetric import ed25519,rsa,padding
from scripts import phase_i_sign_update as signer

BASE='https://downloads.eleeveon.com'
def b64(b): return base64.b64encode(b).decode()
def record(id='eleeveon.worlds',version='0.1.0',content=b'package'):
    name,division=sc.PRODUCTS[id]
    suffix='-windows-x86_64'+('-ucrt64' if id=='eleeveon.engine' else '')+'.zip'
    return dict(id=id,name=name,division=division,version=version,platform='windows',architecture='x86_64',format='independent-sdk-zip' if id=='eleeveon.engine' else 'sealed-flat-zip',filename=id+'-'+version+suffix,bytes=len(content),sha256=hashlib.sha256(content).hexdigest())

class Tests(unittest.TestCase):
    def setUp(self):
        self.key=ed25519.Ed25519PrivateKey.generate()
        self.pub=b64(self.key.public_key().public_bytes(serialization.Encoding.DER,serialization.PublicFormat.SubjectPublicKeyInfo))
        self.now=int(time.time())
        self.temp=tempfile.TemporaryDirectory()
        self.root=Path(self.temp.name)
    def tearDown(self): self.temp.cleanup()
    def catalog(self,records=None,issued=None,expires=None,**kwargs):
        issued=self.now if issued is None else issued
        data=dict(schemaVersion=1,purpose='eleeveon-public-downloads-v1',origin=BASE,issuedAt=issued,expiresAt=issued+3600 if expires is None else expires,releases=[record()] if records is None else records)
        data.update(kwargs)
        payload=json.dumps(data,separators=(',',':')).encode()
        return json.dumps(dict(algorithm='Ed25519',payload=b64(payload),signature=b64(self.key.sign(payload)))).encode()
    def test_valid(self):
        a,_,rows=sc.verify(self.catalog(),self.pub,BASE,self.now)
        self.assertEqual(a,self.now)
        self.assertEqual(rows[0]['url'],BASE+'/releases/eleeveon.worlds/0.1.0/eleeveon.worlds-0.1.0-windows-x86_64.zip')
    def test_tamper(self):
        obj=json.loads(self.catalog()); obj['signature']=b64(bytes(64))
        with self.assertRaises(ValueError): sc.verify(json.dumps(obj).encode(),self.pub,BASE,self.now)
    def test_wrong_key(self):
        wrong=ed25519.Ed25519PrivateKey.generate().public_key()
        key=b64(wrong.public_bytes(serialization.Encoding.DER,serialization.PublicFormat.SubjectPublicKeyInfo))
        with self.assertRaises(ValueError): sc.verify(self.catalog(),key,BASE,self.now)
    def test_expiry(self):
        with self.assertRaises(ValueError): sc.verify(self.catalog(issued=self.now-100,expires=self.now),self.pub,BASE,self.now)
    def test_future(self):
        with self.assertRaises(ValueError): sc.verify(self.catalog(issued=self.now+61),self.pub,BASE,self.now)
    def test_wrong_origin(self):
        with self.assertRaises(ValueError): sc.verify(self.catalog(origin='https://other.example'),self.pub,BASE,self.now)
    def test_duplicate(self):
        with self.assertRaises(ValueError): sc.verify(self.catalog([record(),record()]),self.pub,BASE,self.now)
    def test_filename_traversal(self):
        r=record(); r['filename']='../../payload.zip'
        with self.assertRaises(ValueError): sc.verify(self.catalog([r]),self.pub,BASE,self.now)
    def test_unknown_release_field(self):
        r=record(); r['url']='https://other.example/a.zip'
        with self.assertRaises(ValueError): sc.verify(self.catalog([r]),self.pub,BASE,self.now)
    def test_ledger_and_clear(self):
        raw=self.catalog()
        sc.remember(self.root,raw,BASE,self.pub,self.now)
        self.assertEqual(len(sc.cached(self.root,BASE,self.pub,self.now)),1)
        sc.clear(self.root); self.assertEqual(sc.cached(self.root,BASE,self.pub,self.now),[])
        with self.assertRaises(ValueError): sc.remember(self.root,self.catalog(issued=self.now-1),BASE,self.pub,self.now)
        sc.remember(self.root,raw,BASE,self.pub,self.now)
    def test_same_time_conflict(self):
        sc.remember(self.root,self.catalog(),BASE,self.pub,self.now)
        with self.assertRaises(ValueError): sc.remember(self.root,self.catalog([]),BASE,self.pub,self.now)
    def test_immutable_version(self):
        sc.remember(self.root,self.catalog(),BASE,self.pub,self.now)
        with self.assertRaises(ValueError): sc.remember(self.root,self.catalog([record(content=b'changed')],issued=self.now+1),BASE,self.pub,self.now)
    def test_expired_cache(self):
        sc.remember(self.root,self.catalog(),BASE,self.pub,self.now)
        with self.assertRaises(ValueError): sc.cached(self.root,BASE,self.pub,self.now+3600)
    def test_unsigned_legacy_ignored(self):
        (self.root/'.hub-distribution.json').write_text(json.dumps({'source':BASE,'releases':[record()],'saved':['eleeveon.schools']}))
        with patch.object(sc,'trust',side_effect=ValueError('disabled')):
            result=d.load(self.root)
        self.assertEqual(result['saved'],['eleeveon.schools']); self.assertEqual(result['releases'],[])
    def test_wrong_catalog_url(self):
        with patch.object(sc,'trust',return_value=(BASE,self.pub)),patch.object(d,'official_fetch') as fetch:
            with self.assertRaises(ValueError): d.sync(self.root,'https://wrong.example')
            fetch.assert_not_called()
    def test_download_hash_mismatch(self):
        r=record(content=b'abcd')
        sc.remember(self.root,self.catalog([r]),BASE,self.pub,self.now)
        with patch.object(sc,'trust',return_value=(BASE,self.pub)),patch.object(d,'official_fetch',return_value=io.BytesIO(b'wxyz')):
            release=d.load(self.root)['releases'][0]
            with self.assertRaisesRegex(ValueError,'SHA-256'): d.install_release(self.root,release)
    def test_desktop_downgrade(self):
        r=record(); sc.remember(self.root,self.catalog([r]),BASE,self.pub,self.now)
        old=self.root/r['id']; old.mkdir()
        (old/'eleeveon-package.json').write_text(json.dumps(dict(r,version='0.2.0')))
        with patch.object(sc,'trust',return_value=(BASE,self.pub)),patch.object(d,'official_fetch') as fetch:
            with self.assertRaisesRegex(ValueError,'newer'): d.install_release(self.root,d.load(self.root)['releases'][0])
            fetch.assert_not_called()
    def test_zip_path_traversal(self):
        archive=self.root/'bad.zip'; out=self.root/'out'; out.mkdir()
        with zipfile.ZipFile(archive,'w') as f: f.writestr('../bad','x')
        with self.assertRaises(ValueError): d.unpack(archive,out)
    def test_sdk_manifest_and_tamper(self):
        root=self.root/'sdk'; root.mkdir()
        m=dict(schemaVersion=1,id='eleeveon.engine',name='Eleeveon Engine SDK',division='engine',version='0.1.0',platform='windows',architecture='x86_64',toolchain='MSYS2 UCRT64 GCC',compilerVersion='15',configuration='Release',consumerSmokeTest='passed',files={})
        for name in ('lib/libeleeveon_engine.a','lib/cmake/EleeveonEngine/EleeveonEngineConfig.cmake','lib/cmake/EleeveonEngine/EleeveonEngineConfigVersion.cmake','include/eleeveon/a.h'):
            f=root/name; f.parent.mkdir(parents=True,exist_ok=True); f.write_bytes(b'sdk'); m['files'][name]=p.digest(f)
        (root/sdk.MANIFEST).write_text(json.dumps(m))
        self.assertEqual(sdk.verify(root)['version'],'0.1.0')
        (root/'include/eleeveon/a.h').write_bytes(b'tampered')
        with self.assertRaisesRegex(ValueError,'hash mismatch'): sdk.verify(root)
    def test_hub_update_sign_and_verify(self):
        stage=self.root/'stage'; (stage/'catalog/v1').mkdir(parents=True)
        content=b'approved hub'
        r=record('eleeveon.hub','0.2.0',content)
        (stage/'catalog/v1/public.json').write_bytes(self.catalog([r]))
        artifact=stage/'releases'/r['id']/r['version']/r['filename']; artifact.parent.mkdir(parents=True); artifact.write_bytes(content)
        key=rsa.generate_private_key(public_exponent=65537,key_size=2048)
        pem=self.root/'key.pem'; pem.write_bytes(key.private_bytes(serialization.Encoding.PEM,serialization.PrivateFormat.PKCS8,serialization.NoEncryption()))
        out=self.root/'publish'; path=signer.prepare(stage,BASE,self.pub,'0.2.0',pem,out)
        cfg=json.loads((out/'update_trust.public.json').read_text())
        result=update.validate_channel(path.read_bytes(),cfg,'0.1.0')
        self.assertEqual(result['version'],'0.2.0')
        with self.assertRaises(ValueError): update.validate_channel(path.read_bytes(),cfg,'0.2.0')
        artifact.write_bytes(b'changed')
        with self.assertRaises(ValueError): signer.prepare(stage,BASE,self.pub,'0.2.0',pem,self.root/'bad')
    def test_node_interoperability(self):
        # Verify a catalog signed by the actual Phase H Node.js publisher.
        script="""const c=require(process.argv[1]); const crypto=require('node:crypto');const kp=crypto.generateKeyPairSync('ed25519');const payload=JSON.parse(process.argv[2]);console.log(JSON.stringify({key:kp.publicKey.export({type:'spki',format:'der'}).toString('base64'),raw:c.signCatalog(payload,kp.privateKey,payload.origin)}));"""
        payload=json.loads(base64.b64decode(json.loads(self.catalog())['payload']))
        data=json.loads(subprocess.check_output(['node','-e',script,str(ROOT/'scripts/phase_h_catalog.cjs'),json.dumps(payload)],text=True))
        self.assertEqual(sc.verify(data['raw'].encode(),data['key'],BASE,self.now)[2][0]['id'],'eleeveon.worlds')

if __name__=='__main__': unittest.main(verbosity=2)
