import io,json,sys,tempfile,unittest,zipfile,hashlib
from pathlib import Path
from unittest.mock import patch
sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
from hub import distribution as d
from hub.core import Hub
from hub.presentation import product_rows
from scripts import package_app as p

class DistributionTests(unittest.TestCase):
    def setUp(self):
        t=tempfile.TemporaryDirectory();self.addCleanup(t.cleanup); self.root=Path(t.name)/'library'; self.stage=Path(t.name)/'package';self.stage.mkdir()
        (self.stage/'run').write_text('fixture');p.seal(self.stage,'example.app','Example','1','applications','run',*p.host())
        stream=io.BytesIO()
        with zipfile.ZipFile(stream,'w') as z:
            for f in self.stage.iterdir():z.write(f,f.name)
        self.data=stream.getvalue();self.release=dict(id='example.app',name='Example',division='applications',version='1',platform=p.host()[0],architecture=p.host()[1],url='https://publisher.example/app.zip',sha256=hashlib.sha256(self.data).hexdigest(),bytes=len(self.data))
    def sync(self,release=None):
        with patch.object(d,'fetch',return_value=io.BytesIO(json.dumps({'schemaVersion':1,'releases':[release or self.release]}).encode())):d.sync(self.root,'https://publisher.example/catalog.json')
    def test_remote_roundtrip(self):
        self.sync();rows=product_rows(Hub(self.root).snapshot(),'applications');r=next(x for x in rows if x['id']=='example.app');self.assertEqual(r['label'],'Available to download');self.assertEqual(r['candidates'][0]['remote'],self.release)
        with patch.object(d,'fetch',return_value=io.BytesIO(self.data)):path=d.install_release(self.root,self.release)
        self.assertEqual(p.read(path,verify=True)['id'],'example.app');r=next(x for x in product_rows(Hub(self.root).snapshot(),'library') if x['id']=='example.app');self.assertEqual(r['label'],'Installed')
        d.clear(self.root);self.assertEqual(d.load(self.root)['releases'],[]);self.assertTrue(path.exists())
    def test_web_bookmark_not_installed(self):
        rows=product_rows(Hub(self.root).snapshot(),'applications');r=next(x for x in rows if x['id']=='eleeveon.schools');self.assertEqual(r['kind'],'pwa');self.assertEqual(r['label'],'Web app / PWA');self.assertFalse(product_rows(Hub(self.root).snapshot(),'library'))
        d.save_web(self.root,'eleeveon.schools',True);self.assertEqual(product_rows(Hub(self.root).snapshot(),'library')[0]['label'],'Saved web app');self.assertFalse(Hub(self.root).snapshot()['installed']);d.save_web(self.root,'eleeveon.schools',False);self.assertFalse(product_rows(Hub(self.root).snapshot(),'library'))
    def test_bad_catalog_preserves_previous(self):
        self.sync()
        with patch.object(d,'fetch',return_value=io.BytesIO(b'{')):self.assertRaises(ValueError,d.sync,self.root,'https://publisher.example/catalog.json')
        self.assertEqual(d.load(self.root)['releases'],[self.release])
    def test_invalid_urls_and_duplicate(self):
        for url in ['http://example.com/a','https://u:p@example.com/a','https://example.com:123/a','https://example.com/a#foo','https://example.com/a b']:
            with self.subTest(url=url):self.assertRaises(ValueError,d.https_url,url)
        self.assertRaises(ValueError,d.validate_catalog,{'schemaVersion':1,'releases':[self.release,self.release]})
        self.assertRaises(ValueError,d.validate_catalog,{'schemaVersion':1,'releases':[dict(self.release,id='eleeveon.schools')]})
    def test_hash_and_identity_mismatch(self):
        self.sync()
        with patch.object(d,'fetch',return_value=io.BytesIO(b'x'*len(self.data))):self.assertRaises(ValueError,d.install_release,self.root,self.release)
        wrong=dict(self.release,version='2');self.sync(wrong)
        with patch.object(d,'fetch',return_value=io.BytesIO(self.data)):self.assertRaises(ValueError,d.install_release,self.root,wrong)
        self.assertFalse((self.root/'example.app').exists())
    def test_untrusted_and_incompatible(self):
        self.assertRaises(ValueError,d.install_release,self.root,self.release)
        foreign=dict(self.release,platform='linux' if p.host()[0]!='linux' else 'windows');self.sync(foreign)
        self.assertRaises(ValueError,d.install_release,self.root,foreign)
        r=next(x for x in product_rows(Hub(self.root).snapshot(),'applications') if x['id']=='example.app');self.assertEqual(r['label'],'Unsupported device')
    def test_archive_traversal_and_case_collision(self):
        for names in [['../bad'],['folder/a','Folder/b'],['foo','foo']]:
            stream=io.BytesIO()
            with zipfile.ZipFile(stream,'w') as z:
                for name in names:z.writestr(name,'bad')
            with tempfile.TemporaryDirectory() as tmp:
                self.assertRaises(ValueError,d.unpack,io.BytesIO(stream.getvalue()),Path(tmp))
    def test_link_rejected(self):
        stream=io.BytesIO();entry=zipfile.ZipInfo('link');entry.create_system=3;entry.external_attr=0o120777<<16
        with zipfile.ZipFile(stream,'w') as z:z.writestr(entry,'target')
        with tempfile.TemporaryDirectory() as tmp:self.assertRaises(ValueError,d.unpack,io.BytesIO(stream.getvalue()),Path(tmp))
if __name__=='__main__':unittest.main()
