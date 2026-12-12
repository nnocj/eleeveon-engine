"""Publisher-side signing with OpenSSL. Keep the private key offline and outside source control."""
import argparse, base64, datetime as dt, json, subprocess, sys, tempfile
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]; sys.path.insert(0,str(ROOT))
from hub import distribution as d, update
from scripts import package_app as p


def sign(archive,key,url,expires,output):
    archive,key,output=map(Path,(archive,key,output)); d.https_url(url)
    p.require(not output.exists(),'Output already exists')
    with tempfile.TemporaryDirectory(prefix='hub-sign-') as tmp:
        dest=Path(tmp); d.unpack(archive,dest); m=p.read(dest,verify=True)
    p.require(m['id']==update.APP and m['division']=='hub' and m['entrypoint']=='open-eleeveon-hub.cmd','Not a Hub update archive')
    update.version(m['version'])
    payload=dict(schemaVersion=1,id=m['id'],version=m['version'],platform=m['platform'],architecture=m['architecture'],url=url,sha256=p.digest(archive),bytes=archive.stat().st_size,expires=expires)
    raw=json.dumps(payload,separators=(',',':')).encode('utf-8')
    sig=subprocess.check_output(['openssl','dgst','-sha256','-sign',str(key)],input=raw)
    mod=subprocess.check_output(['openssl','rsa','-in',str(key),'-noout','-modulus']).decode().strip().split('=',1)[1]
    public={'modulus':mod,'exponent':65537}
    envelope=json.dumps(dict(payload=base64.b64encode(raw).decode(),signature=base64.b64encode(sig).decode())).encode()
    p.require(update.signed_payload(envelope,public)==payload,'Signing key not supported')
    with output.open('xb') as f: f.write(envelope)
    return public

if __name__=='__main__':
    ap=argparse.ArgumentParser(description=__doc__); ap.add_argument('archive'); ap.add_argument('--key',required=True); ap.add_argument('--url',required=True); ap.add_argument('--output',required=True); ap.add_argument('--days',type=int,default=30); a=ap.parse_args()
    try:
        p.require(1<=a.days<=90,'Use an expiry between 1 and 90 days')
        expiry=(dt.datetime.now(dt.timezone.utc)+dt.timedelta(days=a.days)).isoformat()
        print(json.dumps(sign(a.archive,a.key,a.url,expiry,a.output),indent=2))
    except (ValueError,OSError,subprocess.CalledProcessError) as exc: print(exc,file=sys.stderr); sys.exit(1)
