"""Public native OAuth client. No embedded client secret; access tokens remain in memory."""
import base64
import hashlib
import hmac
import json
import secrets
import time
import uuid
import webbrowser
from dataclasses import dataclass, field
from http.server import HTTPServer, BaseHTTPRequestHandler
from urllib.parse import urlsplit, parse_qs, urlencode
from urllib.request import Request, build_opener, HTTPRedirectHandler
from pathlib import Path

CLIENT = 'eleeveon-hub-desktop'
CONFIG = Path(__file__).resolve().parents[1]/'eleeveon_ui/assets/accounts-config.json'

class NoRedirect(HTTPRedirectHandler):
    def redirect_request(self,*args,**kwargs): return None

@dataclass(frozen=True)
class Config:
    issuer: str
    api: str

@dataclass(frozen=True)
class Session:
    account_id: str
    access_token: str = field(repr=False)
    expires: float = 0
    profile: dict = field(default_factory=dict, repr=False, compare=False)
    refresh_token: str = field(default='', repr=False, compare=False)
    def active(self): return time.monotonic() < self.expires

def https_base(value):
    if not isinstance(value,str) or len(value)>512 or not value.startswith('https://') or value.endswith('/') or any(ord(c)<=32 or ord(c)==127 or c=='\\' for c in value): raise ValueError('Invalid HTTPS account endpoint')
    u=urlsplit(value)
    if not u.hostname or u.username or u.password or u.query or u.fragment or '?' in value or '#' in value: raise ValueError('Invalid HTTPS account endpoint')
    return value

def config(path=CONFIG):
    d=json.loads(path.read_text(encoding='utf-8'))
    if d.get('schemaVersion')!=1: raise ValueError('Invalid account configuration')
    if not d.get('issuer') and not d.get('apiBase'): return None
    return Config(https_base(d.get('issuer')),https_base(d.get('apiBase')))

def challenge(verifier): return base64.urlsafe_b64encode(hashlib.sha256(verifier.encode('ascii')).digest()).decode('ascii').rstrip('=')

def callback_code(path,state,issuer):
    u=urlsplit(path)
    if u.path!='/oauth/callback' or u.scheme or u.netloc or u.fragment: return None
    try: p=parse_qs(u.query,keep_blank_values=True,max_num_fields=12)
    except ValueError: return None
    if len(p.get('state',[]))!=1 or not hmac.compare_digest(p['state'][0].encode(),state.encode()): return None
    if 'iss' in p and p['iss']!=[issuer]: return None
    if 'error' in p: raise ValueError('Sign-in was declined or cancelled')
    if len(p.get('code',[]))!=1 or not 1<=len(p['code'][0])<=4096: return None
    return p['code'][0]

def request_json(url,data,headers=None):
    req=Request(url,data=data,headers={'Accept':'application/json',**(headers or {})},method='POST')
    try:
        with build_opener(NoRedirect()).open(req,timeout=15) as r:
            b=r.read(65537)
        if len(b)>65536: raise ValueError('Oversize account response')
        result=json.loads(b)
        if not isinstance(result,dict): raise ValueError('Invalid account response')
        return result
    except (OSError,ValueError): raise ValueError('Account service request failed. Check connectivity and provider configuration.') from None

def sign_in(cfg, browser=webbrowser.open):
    if cfg is None: raise ValueError('Eleeveon Accounts has not been configured by the publisher.')
    verifier=secrets.token_urlsafe(48); state=secrets.token_urlsafe(32); result={}
    class Callback(BaseHTTPRequestHandler):
        def setup(self):
            self.request.settimeout(3); super().setup()
        def log_message(self,*args): pass
        def do_GET(self):
            try:
                code=callback_code(self.path,state,cfg.issuer) if self.headers.get('Host')==f'127.0.0.1:{self.server.server_port}' else None
                if code: result['code']=code
            except ValueError: result['error']=True; code=None
            message=b'You may return to Eleeveon Hub.' if code or result.get('error') else b'Invalid callback.'
            self.send_response(200 if code else 400);self.send_header('Content-Type','text/plain; charset=utf-8');self.send_header('Cache-Control','no-store');self.send_header('Referrer-Policy','no-referrer');self.send_header('Content-Length',str(len(message)));self.end_headers();self.wfile.write(message)
    with HTTPServer(('127.0.0.1',0),Callback) as server:
        server.timeout=.5
        redirect=f'http://127.0.0.1:{server.server_port}/oauth/callback'
        params=dict(client_id=CLIENT,response_type='code',scope='openid profile email',redirect_uri=redirect,state=state,code_challenge=challenge(verifier),code_challenge_method='S256',prompt='login')
        if not browser(cfg.issuer+'/protocol/openid-connect/auth?'+urlencode(params)): raise ValueError('Could not open your browser')
        deadline=time.monotonic()+900
        while not result and time.monotonic()<deadline: server.handle_request()
    if 'code' not in result: raise ValueError('Sign-in cancelled or timed out')
    t=request_json(cfg.issuer+'/protocol/openid-connect/token',urlencode(dict(grant_type='authorization_code',client_id=CLIENT,code=result['code'],redirect_uri=redirect,code_verifier=verifier)).encode(),{'Content-Type':'application/x-www-form-urlencoded'})
    token=t.get('access_token'); expiry=t.get('expires_in')
    if str(t.get('token_type','')).lower()!='bearer' or not isinstance(token,str) or not token or len(token)>16000 or any(ord(c)<=32 or ord(c)>126 for c in token) or type(expiry)!=int or not 1<=expiry<=86400: raise ValueError('Invalid token response')
    expires=time.monotonic()+expiry
    a=request_json(cfg.api+'/v1/account/session',b'{}',{'Content-Type':'application/json','Authorization':'Bearer '+token})
    try:
        if a.get('schemaVersion')!=1: raise ValueError()
        account=str(uuid.UUID(a['accountId']))
    except (ValueError,KeyError,TypeError): raise ValueError('Invalid account response') from None
    if time.monotonic()>=expires: raise ValueError('Session expired during sign-in')
    return Session(account,token,expires,display_profile(a.get("profile")),t.get('refresh_token') if isinstance(t.get('refresh_token'),str) else '')

def display_profile(value):
    if not isinstance(value,dict): return {}
    def safe(v,n):
        return isinstance(v,str) and bool(v.strip()) and len(v.encode('utf-8'))<=n and not any(
            ord(c)<32 or ord(c)==127 or 0x202a<=ord(c)<=0x202e or 0x2066<=ord(c)<=0x2069 for c in v)
    out={}
    if safe(value.get('name'),120): out['name']=value['name'].strip()
    if safe(value.get('email'),254):
        out['email']=value['email'].strip()
        out['emailVerified']=value.get('emailVerified') is True
    return out

