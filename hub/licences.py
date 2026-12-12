"""Account-bound developer-preview licences. Offline tickets are not bearer tokens.
Local Hub enforcement only; an installation UUID is not hardware attestation.
"""
import json, os, re, tempfile, time, uuid
from pathlib import Path
from . import accounts, update
from scripts import package_app as p

CONFIG=accounts.CONFIG.with_name('licence-config.json')
PRODUCTS=('eleeveon.worlds','eleeveon.studio','eleeveon.engine')
PURPOSE='eleeveon-developer-preview-licence'
TTL=7*86400

def key(path=CONFIG):
    d=json.loads(path.read_text(encoding='utf-8'))
    if d.get('schemaVersion')!=1 or type(d.get('enabled')) is not bool: raise ValueError('Invalid publisher licence configuration')
    if not d['enabled']: return None
    k=d.get('key')
    if not isinstance(k,dict) or set(k)!={'modulus','exponent'} or k['exponent']!=65537 or not isinstance(k['modulus'],str) or not re.fullmatch(r'[0-9a-f]{512,1024}',k['modulus']) or not 2048<=int(k['modulus'],16).bit_length()<=4096 or int(k['modulus'],16)%2!=1: raise ValueError('Invalid licence verification key')
    return k

def canonical_uuid(s):
    if not isinstance(s,str) or str(uuid.UUID(s))!=s: raise ValueError('Invalid installation/account identity')
    return s

def verify(envelope,k,account_id,installation_id,product_id,platform,now=None):
    r=update.signed_payload(envelope,k)
    now=int(time.time()) if now is None else now
    if not isinstance(r,dict) or set(r)!={'schemaVersion','purpose','accountId','installationId','productId','platform','issuedAt','expiresAt'}: raise ValueError('Invalid licence fields')
    if r['schemaVersion']!=1 or r['purpose']!=PURPOSE or r['accountId']!=canonical_uuid(account_id) or r['installationId']!=canonical_uuid(installation_id) or r['productId']!=product_id or product_id not in PRODUCTS or r['platform']!=platform: raise ValueError('Licence belongs to another account, installation or product')
    if type(r['issuedAt']) is not int or type(r['expiresAt']) is not int or not 0<=r['issuedAt']<=now<r['expiresAt'] or r['expiresAt']-r['issuedAt']!=TTL: raise ValueError('Licence expired or system time invalid; reconnect to renew')
    return r

class Store:
    def __init__(self,root): self.path=Path(root)/'.eleeveon-licences.json'
    def read(self):
        if not self.path.exists(): return {'installationId':str(uuid.uuid4()),'accountId':None,'tickets':{}}
        with self.path.open('rb') as f: raw=f.read(128*1024+1)
        if len(raw)>128*1024: raise ValueError('Invalid licence store')
        d=json.loads(raw); canonical_uuid(d['installationId'])
        if d['accountId'] is not None: canonical_uuid(d['accountId'])
        if not isinstance(d['tickets'],dict): raise ValueError('Invalid licence store')
        return d
    def write(self,d):
        self.path.parent.mkdir(parents=True,exist_ok=True)
        fd,name=tempfile.mkstemp(prefix='.licences-',dir=self.path.parent)
        try:
            with os.fdopen(fd,'w',encoding='utf-8') as f: json.dump(d,f); f.flush(); os.fsync(f.fileno())
            os.replace(name,self.path)
        finally:
            if os.path.exists(name): os.unlink(name)
    def select_account(self,account_id):
        d=self.read(); canonical_uuid(account_id)
        if d['accountId']!=account_id: d['tickets']={}
        d['accountId']=account_id; self.write(d)
    def sign_out(self):
        if not self.path.exists(): return
        d=self.read(); d['accountId']=None; d['tickets']={}; self.write(d)
    def current(self,product,k):
        d=self.read(); ticket=d['tickets'].get(product)
        if not d['accountId'] or not ticket: raise ValueError('Sign in and activate this product first')
        return verify(json.dumps(ticket).encode(),k,d['accountId'],d['installationId'],product,p.host()[0])
    def activate(self,product,k,session):
        if not session or not session.active(): raise ValueError('Sign in to Eleeveon to acquire or renew your free licence')
        cfg=accounts.config()
        if not cfg: raise ValueError('Account service not configured')
        self.select_account(session.account_id); d=self.read()
        payload={'productId':product,'installationId':d['installationId'],'platform':p.host()[0]}
        envelope=accounts.request_json(cfg.api+'/v1/licences/activate',json.dumps(payload).encode(),{'Content-Type':'application/json','Authorization':'Bearer '+session.access_token})
        result=verify(json.dumps(envelope).encode(),k,session.account_id,d['installationId'],product,p.host()[0]); d['tickets'][product]=envelope; self.write(d); return result
    def require(self,product,session=None,online=False):
        k=key()
        if k is None or product not in PRODUCTS: return None
        if online: return self.activate(product,k,session)
        try: return self.current(product,k)
        except (ValueError,KeyError,TypeError,OSError): return self.activate(product,k,session)
    def list_online(self,session):
        return self._post('list',{},session)
    def revoke(self,installation_id,session):
        d=self.read(); result=self._post('revoke-device',{'installationId':canonical_uuid(installation_id)},session)
        if d['installationId']==installation_id: self.sign_out()
        return result
    def _post(self,action,payload,session):
        if not key() or not session or not session.active(): raise ValueError('Sign in to manage licences')
        cfg=accounts.config()
        if not cfg: raise ValueError('Accounts not configured')
        return accounts.request_json(cfg.api+'/v1/licences/'+action,json.dumps(payload).encode(),{'Content-Type':'application/json','Authorization':'Bearer '+session.access_token})
