import sys, unittest
from pathlib import Path
from types import SimpleNamespace
from unittest.mock import Mock
sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
from hub import account_cli
class Tests(unittest.TestCase):
    def setUp(self):
        self.store=Mock()
        self.auth=Mock()
        self.auth.sign_in.return_value=object()
        self.lic=SimpleNamespace(Store=Mock(return_value=self.store),PRODUCTS=('eleeveon.worlds',),key=Mock(return_value={'key':'test'}),canonical_uuid=Mock(side_effect=lambda x:x if x=='device' else (_ for _ in ()).throw(ValueError('invalid'))))
        self.output=[]
    def run_action(self,action,value=None,confirmed=False):
        return account_cli.run('.',action,value,confirmed,auth=self.auth,licensing=self.lic,emit=self.output.append)
    def test_list_whitelists(self):
        self.store.list_online.return_value={'token':'secret','devices':[{'installationId':'device','platform':'windows','revokedAt':None,'token':'secret'}]}
        self.run_action('list')
        self.assertIn('device',self.output[0]);self.assertNotIn('secret',self.output[0])
    def test_activate(self):
        self.store.activate.return_value={'expiresAt':123,'signature':'secret'}
        self.run_action('activate','eleeveon.worlds');self.store.activate.assert_called_once();self.assertNotIn('secret',self.output[0])
    def test_unknown_product(self):
        with self.assertRaises(ValueError):self.run_action('activate','other')
        self.auth.sign_in.assert_not_called()
    def test_revoke_requires_confirmation(self):
        with self.assertRaises(ValueError):self.run_action('revoke','device')
        self.auth.sign_in.assert_not_called()
    def test_revoke(self):
        self.run_action('revoke','device',True);self.store.revoke.assert_called_once()
    def test_invalid_device(self):
        with self.assertRaises(ValueError):self.run_action('revoke','bad',True)
        self.auth.sign_in.assert_not_called()
    def test_signout(self):
        self.run_action('sign-out',confirmed=True);self.store.sign_out.assert_called_once();self.auth.sign_in.assert_not_called()
    def test_disabled(self):
        self.lic.key.return_value=None
        with self.assertRaises(ValueError):self.run_action('list')
        self.auth.sign_in.assert_not_called()
if __name__=='__main__': unittest.main()
