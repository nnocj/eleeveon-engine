import unittest
from copy import deepcopy
from types import SimpleNamespace
from unittest.mock import patch
from hub import central_library as lib

def snapshot():
    return {'schemaVersion':1,'products':[{'productId':p,'status':'not-granted'} for p in lib.PRODUCTS], 'activeDevices':0,'revokedDevices':0,'commerce':'unavailable'}

class LibraryTests(unittest.TestCase):
    def setUp(self):
        self.cfg=SimpleNamespace(api='https://api.example')
        self.session=SimpleNamespace(account_id='account-a',access_token='fake-token',active=lambda:True)
    def test_empty_is_not_ownership(self):
        self.assertEqual(lib.validate(snapshot())['products'][0]['status'],'not-granted')
    def test_granted_revoked(self):
        s=snapshot(); s['products'][0]['status']='granted'; s['products'][1]['status']='revoked'
        self.assertEqual(lib.validate(s),s)
    def test_unavailable_not_empty(self):
        with self.assertRaises(ValueError): lib.validate(None)
    def test_wrong_product_and_duplicate(self):
        s=snapshot(); s['products'][1]=s['products'][0]
        with self.assertRaises(ValueError): lib.validate(s)
    def test_invalid_status_and_counts(self):
        for field,value in [('activeDevices',True),('revokedDevices',-1),('schemaVersion',True)]:
            s=snapshot(); s[field]=value
            with self.assertRaises(ValueError): lib.validate(s)
        s=snapshot(); s['products'][0]['status']='purchased'
        with self.assertRaises(ValueError): lib.validate(s)
    def test_fetch_same_account(self):
        with patch.object(lib.persistent,'post',return_value={'schemaVersion':1,'accountId':'account-a','library':snapshot()}) as req:
            self.assertEqual(lib.fetch(self.cfg,self.session),snapshot())
            req.assert_called_once_with('https://api.example/v1/account/session',{},bearer='fake-token')
    def test_wrong_account_refused(self):
        with patch.object(lib.persistent,'post',return_value={'schemaVersion':1,'accountId':'account-b','library':snapshot()}):
            with self.assertRaises(ValueError): lib.fetch(self.cfg,self.session)
    def test_expired_session_never_requests(self):
        self.session.active=lambda:False
        with patch.object(lib.persistent,'post') as req:
            with self.assertRaises(ValueError): lib.fetch(self.cfg,self.session)
            req.assert_not_called()
    def test_expired_during_request(self):
        states=iter([True,False]); self.session.active=lambda:next(states)
        with patch.object(lib.persistent,'post',return_value={'schemaVersion':1,'accountId':'account-a','library':snapshot()}):
            with self.assertRaises(ValueError): lib.fetch(self.cfg,self.session)

if __name__=='__main__': unittest.main()
