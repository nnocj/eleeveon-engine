"""Prepare a separate, RSA-signed Hub update from an approved Phase H artifact."""
import argparse
import base64
import datetime as dt
import hashlib
import json
from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
from hub import signed_catalog as sc
from cryptography.hazmat.primitives import hashes,serialization
from cryptography.hazmat.primitives.asymmetric import rsa,padding

def digest(path):
    h=hashlib.sha256()
    with path.open('rb') as f:
        for chunk in iter(lambda:f.read(1024*1024),b''): h.update(chunk)
    return h.hexdigest()

def prepare(stage,base,catalog_key,version,rsa_key,out):
    stage=Path(stage); out=Path(out)
    base=sc.origin(base); sc.stable_version(version)
    raw=(stage/'catalog/v1/public.json').read_bytes()
    _,_,releases=sc.verify(raw,catalog_key,base)
    r=next((r for r in releases if r['id']=='eleeveon.hub' and r['version']==version and r['platform']=='windows' and r['architecture']=='x86_64'),None)
    sc.require(r is not None and r['bytes']<=128*1024**2,'No approved compatible Hub artifact or exceeds updater size limit')
    path=stage/'releases'/r['id']/version/r['filename']
    sc.require(path.is_file() and path.stat().st_size==r['bytes'] and digest(path)==r['sha256'],'Staged Hub artifact differs from signed catalog')
    key=serialization.load_pem_private_key(Path(rsa_key).read_bytes(),password=None)
    sc.require(isinstance(key,rsa.RSAPrivateKey) and 2048<=key.key_size<=4096 and key.public_key().public_numbers().e==65537,'Expected RSA 2048–4096-bit publisher key with exponent 65537')
    catalog_payload=sc.parse(base64.b64decode(sc.parse(raw)['payload'],validate=True))
    expires=min(dt.datetime.fromtimestamp(catalog_payload['expiresAt'],dt.timezone.utc),dt.datetime.now(dt.timezone.utc)+dt.timedelta(days=7))
    payload=dict(schemaVersion=1,id=r['id'],version=version,platform=r['platform'],architecture=r['architecture'],url=r['url'],sha256=r['sha256'],bytes=r['bytes'],expires=expires.isoformat().replace('+00:00','Z'))
    data=json.dumps(payload,separators=(',',':')).encode()
    envelope=dict(payload=base64.b64encode(data).decode(),signature=base64.b64encode(key.sign(data,padding.PKCS1v15(),hashes.SHA256())).decode())
    nums=key.public_key().public_numbers()
    trust=dict(schemaVersion=1,url=base+'/updates/hub/v1/windows-x86_64.json',key=dict(modulus=format(nums.n,'x'),exponent=nums.e))
    out.mkdir(parents=True,exist_ok=False)
    target=out/'updates/hub/v1/windows-x86_64.json'; target.parent.mkdir(parents=True)
    target.write_text(json.dumps(envelope)+'\n',encoding='utf-8')
    (out/'update_trust.public.json').write_text(json.dumps(trust,indent=2)+'\n',encoding='utf-8')
    return target

def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('stage',type=Path); ap.add_argument('origin'); ap.add_argument('catalog_public_key')
    ap.add_argument('version'); ap.add_argument('rsa_private_key',type=Path); ap.add_argument('out',type=Path)
    ap.add_argument('--approve-tested-hub',action='store_true',required=True)
    a=ap.parse_args()
    print(prepare(a.stage,a.origin,a.catalog_public_key,a.version,a.rsa_private_key,a.out))
if __name__=='__main__': main()
