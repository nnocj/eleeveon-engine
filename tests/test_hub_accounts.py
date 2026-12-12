import unittest,sys,tempfile,json,time,threading
from pathlib import Path
from unittest.mock import patch
from urllib.parse import urlsplit,parse_qs,urlencode
from urllib.request import urlopen
sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
from hub import accounts as a
from scripts import install_hub

class AccountsTests(unittest.TestCase):
    def setUp(self): self.cfg=a.Config('https://accounts.example/realms/eleeveon','https://api.example')
    def test_pkce_rfc_vector(self):
        self.assertEqual(a.challenge('dBjftJeZ4CVP-mB92K27uhbUJU1p1r_wW1gFWFOEjXk'),'E9Melhoa2OwvFrEMTJguCHaoeK1t8URWbuGJSstw-cM')
    def test_state_issuer_and_path(self):
        self.assertEqual(a.callback_code('/oauth/callback?state=abc&code=xyz','abc',self.cfg.issuer),'xyz')
        for p in ['/other?state=abc&code=x','/oauth/callback?state=bad&code=x','/oauth/callback?state=abc&state=abc&code=x','/oauth/callback?state=abc&code=x&code=y','/oauth/callback?state=abc&code=x&iss=https://bad.example','https://bad.example/oauth/callback?state=abc&code=x']:
            self.assertIsNone(a.callback_code(p,'abc',self.cfg.issuer))
        with self.assertRaises(ValueError):a.callback_code('/oauth/callback?state=abc&error=access_denied','abc',self.cfg.issuer)
    def test_endpoints(self):
        for url in ['http://example.org','https://user@host','https://host?x','https://host/','https://host#x','https://host\\evil']:
            with self.assertRaises(ValueError):a.https_base(url)
        self.assertEqual(a.https_base(self.cfg.issuer),self.cfg.issuer)
    def test_disabled(self):
        self.assertIsNone(a.config());self.assertRaises(ValueError,a.sign_in,None)
    def test_actual_loopback_mock_provider(self):
        # Real ephemeral localhost receiver; token and service requests mocked.
        seen={}; errors=[]; threads=[]
        def browser(url):
            q=parse_qs(urlsplit(url).query);seen.update({k:v[0] for k,v in q.items()});self.assertEqual(seen['code_challenge_method'],'S256');self.assertEqual(seen['response_type'],'code');self.assertNotIn('client_secret',seen)
            def redirect():
                try:
                    with urlopen(seen['redirect_uri']+'?'+urlencode({'state':seen['state'],'code':'test-code','iss':self.cfg.issuer}),timeout=5) as r:self.assertEqual(r.status,200)
                except Exception as e:errors.append(e)
            th=threading.Thread(target=redirect);threads.append(th);th.start();return True
        def post(url,data,headers):
            if url.endswith('/token'):
                q=parse_qs(data.decode());self.assertEqual(q['code'],['test-code']);self.assertEqual(a.challenge(q['code_verifier'][0]),seen['code_challenge']);self.assertEqual(q['redirect_uri'],[seen['redirect_uri']]);return {'access_token':'opaque-token','token_type':'Bearer','expires_in':60}
            self.assertEqual(url,self.cfg.api+'/v1/account/session');self.assertEqual(headers['Authorization'],'Bearer opaque-token');return {'schemaVersion':1,'accountId':'38400000-8cf0-11bd-b23e-10b96e4ef00d'}
        with patch.object(a,'request_json',side_effect=post):s=a.sign_in(self.cfg,browser)
        for t in threads:t.join(5)
        self.assertFalse(errors);self.assertTrue(s.active());self.assertNotIn('opaque-token',repr(s));self.assertEqual(s.account_id,'38400000-8cf0-11bd-b23e-10b96e4ef00d')
    def test_installer_stages_account_config(self):
        with tempfile.TemporaryDirectory() as d:
            p=Path(d);install_hub.stage(Path(__file__).resolve().parents[1],p);self.assertTrue((p/'hub/accounts.py').is_file());self.assertTrue((p/'eleeveon_ui/assets/accounts-config.json').is_file());self.assertIsNone(a.config(p/'eleeveon_ui/assets/accounts-config.json'))

if __name__=='__main__':unittest.main()
