import base64, datetime as dt, io, json, shutil, subprocess, tempfile, unittest
from pathlib import Path
from unittest.mock import patch
from hub import update
from scripts import package_app as p, build_hub_release
from eleeveon_ui import window

@unittest.skipUnless(shutil.which('openssl'),'OpenSSL needed only for test signing')
class SignedUpdate(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.temp=tempfile.TemporaryDirectory(); cls.keyfile=Path(cls.temp.name)/'test.pem'
        subprocess.run(['openssl','genpkey','-algorithm','RSA','-pkeyopt','rsa_keygen_bits:2048','-out',str(cls.keyfile)],check=True,capture_output=True)
        mod=subprocess.check_output(['openssl','rsa','-in',str(cls.keyfile),'-noout','-modulus'],stderr=subprocess.DEVNULL).decode().strip().split('=',1)[1]
        cls.key={'modulus':mod,'exponent':65537}
    @classmethod
    def tearDownClass(cls): cls.temp.cleanup()
    def setUp(self):
        self.tmp=tempfile.TemporaryDirectory(); self.addCleanup(self.tmp.cleanup); self.root=Path(self.tmp.name)
        self.old=self.root/'eleeveon.hub'; self.old.mkdir(); self.package(self.old,'0.1.1','old')
        self.new=self.root/'new'; self.new.mkdir(); self.package(self.new,'0.1.2','new')
        self.archive=self.root/'release.zip'; build_hub_release.zip_directory(self.new,self.archive)
        self.release=dict(schemaVersion=1,id='eleeveon.hub',version='0.1.2',platform=p.host()[0],architecture=p.host()[1],url='https://example.com/hub.zip',sha256=p.digest(self.archive),bytes=self.archive.stat().st_size,expires=(dt.datetime.now(dt.timezone.utc)+dt.timedelta(days=1)).isoformat())
    def package(self,dest,version,content):
        (dest/'open-eleeveon-hub.cmd').write_text(content); p.seal(dest,update.APP,'Eleeveon Hub',version,'hub','open-eleeveon-hub.cmd',*p.host())
    def envelope(self,**changes):
        payload=json.dumps(dict(self.release,**changes)).encode(); sig=subprocess.check_output(['openssl','dgst','-sha256','-sign',str(self.keyfile)],input=payload)
        return json.dumps(dict(payload=base64.b64encode(payload).decode(),signature=base64.b64encode(sig).decode())).encode()
    def test_valid(self): self.assertEqual(update.validate(self.envelope(),self.key,'0.1.1'),self.release)
    def test_tampered(self):
        envelope=json.loads(self.envelope()); envelope['payload']=base64.b64encode(b'{}').decode()
        with self.assertRaisesRegex(ValueError,'signature'): update.validate(json.dumps(envelope).encode(),self.key,'0.1.1')
    def test_downgrade(self):
        with self.assertRaisesRegex(ValueError,'No newer'): update.validate(self.envelope(version='0.1.0'),self.key,'0.1.1')
    def test_expired(self):
        with self.assertRaisesRegex(ValueError,'expired'): update.validate(self.envelope(expires='2000-01-01T00:00:00Z'),self.key,'0.1.1')
    def test_wrong_target(self):
        with self.assertRaisesRegex(ValueError,'device'): update.validate(self.envelope(id='eleeveon.worlds'),self.key,'0.1.1')
    def test_download(self):
        dest=self.root/'copy.zip'
        with patch.object(update.d,'fetch',return_value=io.BytesIO(self.archive.read_bytes())): update.download(self.release,dest)
        self.assertEqual(dest.read_bytes(),self.archive.read_bytes())
        with patch.object(update.d,'fetch',return_value=io.BytesIO(b'x'*self.release['bytes'])):
            with self.assertRaisesRegex(ValueError,'hash'): update.download(self.release,self.root/'bad.zip')
    def test_install(self):
        (self.old/'user-data').mkdir(); (self.old/'user-data'/'settings').write_text('keep')
        update.install(self.old,self.archive,self.envelope(),self.key)
        self.assertEqual(update.current(self.old),'0.1.2'); self.assertEqual((self.old/'user-data'/'settings').read_text(),'keep'); self.assertEqual(update.current(self.root/'eleeveon.hub.previous'),'0.1.1')
    def test_wrong_package(self):
        with self.assertRaisesRegex(ValueError,'identity'): update.install(self.old,self.archive,self.envelope(version='0.1.3'),self.key)
        self.assertEqual(update.current(self.old),'0.1.1')
    def test_corrupt_archive(self):
        self.archive.write_bytes(b'corrupt')
        with self.assertRaisesRegex(ValueError,'hash or size'): update.install(self.old,self.archive,self.envelope(),self.key)
        self.assertEqual(update.current(self.old),'0.1.1')
    def test_no_key(self):
        trust=self.root/'trust.json'; trust.write_text('{"schemaVersion":1,"url":null,"key":null}')
        with patch.object(update,'TRUST',trust):
            with self.assertRaisesRegex(ValueError,'not configured'): update.trust()

class Staging(unittest.TestCase):
    def test_setup_and_update(self):
        import zipfile
        with tempfile.TemporaryDirectory() as tmp:
            setup,archive=build_hub_release.build(Path(tmp))
            with zipfile.ZipFile(setup) as z:
                self.assertIn('Install-EleeveonHub.cmd',z.namelist()); self.assertIn('scripts/install_hub.py',z.namelist()); self.assertIn('eleeveon_ui/assets/parent-logo.ico',z.namelist()); self.assertNotIn(p.MANIFEST,z.namelist()); self.assertIsNone(z.testzip())
            with zipfile.ZipFile(archive) as z:
                self.assertIn(p.MANIFEST,z.namelist()); self.assertIn('hub/update_trust.json',z.namelist()); self.assertIsNone(z.testzip())
    def test_color(self): self.assertEqual(window.colorref('#123456'),0x563412)
