import json, subprocess, sys, tempfile, time, unittest, uuid
from pathlib import Path
from unittest.mock import patch
ROOT=Path(__file__).resolve().parents[1];sys.path.insert(0,str(ROOT))
from hub import licences as l,accounts
from hub.core import Hub
from scripts import package_app as p,install_hub

class LicenceTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.tmp=tempfile.TemporaryDirectory();cls.dir=Path(cls.tmp.name);cls.private=cls.dir/'key.pem'
        cls.config=json.loads(subprocess.check_output(['node',str(ROOT/'services/lib/licence-key.cjs'),'generate',str(cls.private)]));cls.k=cls.config['key']
    @classmethod
    def tearDownClass(cls):cls.tmp.cleanup()
    def setUp(self):
        self.temp=tempfile.TemporaryDirectory();self.addCleanup(self.temp.cleanup);self.store=l.Store(Path(self.temp.name));self.a=str(uuid.uuid4());self.store.select_account(self.a);self.i=self.store.read()['installationId'];self.product='eleeveon.worlds';self.now=int(time.time())
    def issue(self,a=None,i=None,product=None,platform=None,now=None):
        script="const l=require('./services/lib/licences.cjs'),fs=require('fs'),c=require('crypto');const [file,account,installationId,productId,platform,now]=process.argv.slice(1);console.log(JSON.stringify(l.issue(c.createPrivateKey(fs.readFileSync(file)),account,{installationId,productId,platform},Number(now))));"
        return json.loads(subprocess.check_output(['node','-e',script,str(self.private),a or self.a,i or self.i,product or self.product,platform or p.host()[0],str(self.now if now is None else now)],cwd=ROOT))
    def check(self,t,**kw):return l.verify(json.dumps(t).encode(),self.k,self.a,self.i,self.product,p.host()[0],**kw)
    def test_node_to_python_signature_and_expiry(self):
        t=self.issue();self.assertEqual(self.check(t,now=self.now)['expiresAt'],self.now+604800)
        self.assertEqual(self.check(t,now=self.now+604799)['accountId'],self.a)
        for n in [self.now-1,self.now+604800]:
            with self.assertRaises(ValueError):self.check(t,now=n)
    def test_wrong_identity_and_product(self):
        for args in [dict(a=str(uuid.uuid4())),dict(i=str(uuid.uuid4())),dict(product='eleeveon.studio'),dict(platform='android')]:
            with self.assertRaises(ValueError):self.check(self.issue(**args))
    def test_tampering(self):
        t=self.issue();t['signature']='AA=='
        with self.assertRaises(ValueError):self.check(t)
    def test_account_switch_signout_and_offline(self):
        d=self.store.read();d['tickets'][self.product]=self.issue();self.store.write(d)
        self.assertEqual(self.store.current(self.product,self.k)['installationId'],self.i)
        self.store.select_account(str(uuid.uuid4()));self.assertEqual(self.store.read()['tickets'],{});self.assertEqual(self.store.read()['installationId'],self.i)
        self.store.sign_out();self.assertIsNone(self.store.read()['accountId'])
    def test_activation_does_not_persist_token(self):
        session=accounts.Session(self.a,'secret-bearer-token',time.monotonic()+90)
        def post(url,data,headers):
            self.assertTrue(url.endswith('/v1/licences/activate'));self.assertEqual(headers['Authorization'],'Bearer secret-bearer-token');self.assertEqual(json.loads(data)['installationId'],self.i);return self.issue()
        with patch.object(accounts,'config',return_value=accounts.Config('https://accounts.example','https://api.example')),patch.object(accounts,'request_json',side_effect=post):self.store.activate(self.product,self.k,session)
        self.assertNotIn('secret-bearer-token',self.store.path.read_text());self.assertEqual(self.store.current(self.product,self.k)['accountId'],self.a)
    def test_install_requires_session_and_offline_launch_works(self):
        with patch.object(l,'key',return_value=self.k):
            with self.assertRaises(ValueError):self.store.require(self.product,online=True)
            with self.assertRaises(ValueError):self.store.require(self.product)
            d=self.store.read();d['tickets'][self.product]=self.issue();self.store.write(d);self.assertIsNotNone(self.store.require(self.product))
            with self.assertRaises(ValueError):self.store.require(self.product,online=True)
            self.assertIsNone(self.store.require('example.local'))
    def test_disabled_config_and_staging(self):
        self.assertIsNone(l.key());self.assertIsNone(self.store.require(self.product,online=True))
        with tempfile.TemporaryDirectory() as d:
            root=Path(d);install_hub.stage(ROOT,root);self.assertTrue((root/'hub/licences.py').exists());self.assertIsNone(l.key(root/'eleeveon_ui/assets/licence-config.json'))
    def test_hub_core_enforces_offline_ticket(self):
        hub=Hub(self.store.path.parent)
        with patch.object(l,'key',return_value=self.k),patch.object(p,'launch',return_value=0) as launch:
            with self.assertRaises(ValueError):hub.launch(self.product)
            launch.assert_not_called()
            d=self.store.read();d['tickets'][self.product]=self.issue();self.store.write(d)
            self.assertEqual(hub.launch(self.product),0);launch.assert_called_once()
    def test_revoking_local_device_clears_tickets(self):
        d=self.store.read();d['tickets'][self.product]=self.issue();self.store.write(d)
        with patch.object(self.store,'_post',return_value={'schemaVersion':1}):self.store.revoke(self.i,None)
        self.assertEqual(self.store.read()['tickets'],{});self.assertIsNone(self.store.read()['accountId'])

if __name__=='__main__':unittest.main()
