"""Check the actual staged Hub package contains the Phase I runtime and trust pins."""
import argparse
from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
from scripts import phase_g_package as g
from hub import signed_catalog as sc

REQUIRED=('hub/distribution.py','hub/gui.py','hub/core.py','hub/__main__.py',
          'hub/signed_catalog.py','hub/sdk_install.py','hub/release_trust.json',
          'hub/update.py','hub/update_trust.json','scripts/package_app.py','hub/accounts.py',
          *('eleeveon_ui/assets/'+key+'-product.'+ext for key in ('hub','worlds','schools','studio','engine','learn') for ext in ('png','ico')))

def check(stage,source,official=False):
    stage=g.check_root(stage)
    m,files,_=g.stage_manifest(stage)
    g.require(m['id']=='eleeveon.hub','Expected Hub stage')
    mapping=m['files']
    for name in REQUIRED:
        g.require(name in mapping,'Missing from staged manifest: '+name)
        g.require(g.sha(source/name)==mapping[name],'Staged file differs from current Hub source: '+name)
    if official:
        from urllib.parse import urlsplit
        from cryptography.hazmat.primitives.serialization import load_der_public_key
        from cryptography.hazmat.primitives.asymmetric.ed25519 import Ed25519PublicKey
        cfg=sc.parse((stage/'hub/release_trust.json').read_bytes())
        sc.fields(cfg,'schemaVersion enabled origin publicKeySpki')
        sc.require(cfg['schemaVersion']==1 and cfg['enabled'] is True,'Release trust disabled')
        base=sc.origin(cfg['origin'])
        sc.require(isinstance(load_der_public_key(sc.b64(cfg['publicKeySpki'],128)),Ed25519PublicKey),'Invalid release public key')
        update=sc.parse((stage/'hub/update_trust.json').read_bytes())
        sc.require(update['schemaVersion']==1 and update['url']==base+'/updates/hub/v1/windows-x86_64.json','Unexpected Hub update channel')
        n=int(update['key']['modulus'],16)
        sc.require(2048<=n.bit_length()<=4096 and n%2==1 and update['key']['exponent']==65537,'Invalid RSA update public key')
    return m['version']

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('stage',type=Path)
    p.add_argument('--official',action='store_true')
    a=p.parse_args()
    print('Hub staged runtime verified:',check(a.stage,Path(__file__).resolve().parents[1],a.official))
if __name__=='__main__': main()
