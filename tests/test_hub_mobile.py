import sys,tempfile,unittest,subprocess,shutil
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1];sys.path.insert(0,str(ROOT))
from hub import distribution as d
from hub.presentation import product_rows
from hub.core import Hub
from scripts import package_app as p

RELEASE=dict(id='eleeveon.worlds',name='Eleeveon Worlds',division='applications',version='0.1.0-platform-preview',platform='android',architecture='arm64',url='https://publisher.example/Zevotu.apk',sha256='a'*64,bytes=100,packageName='com.eleeveon.worlds.zevotu',minApi=26)
class MobileTests(unittest.TestCase):
    def test_android_catalog(self):
        self.assertEqual(d.validate_catalog(dict(schemaVersion=1,releases=[RELEASE])),[RELEASE])
    def test_invalid_metadata(self):
        for change in [dict(id='example.app'),dict(packageName='other.app'),dict(minApi=25),dict(minApi=True),dict(architecture='unknown'),dict(bytes=3*1024**3),dict(division='engine')]:
            with self.subTest(change=change),self.assertRaises(ValueError):d.validate_catalog(dict(schemaVersion=1,releases=[dict(RELEASE,**change)]))
    def test_mixed_catalog(self):
        desktop={k:v for k,v in RELEASE.items() if k not in ('packageName','minApi')};desktop.update(platform='windows',architecture='x86_64',url='https://publisher.example/Worlds.zip')
        self.assertEqual(len(d.validate_catalog(dict(schemaVersion=1,releases=[desktop,RELEASE]))),2)
    def test_android_not_desktop_installable(self):
        with tempfile.TemporaryDirectory() as tmp:
            d.save(tmp,dict(source='https://publisher.example/catalog.json',releases=[RELEASE],saved=[]));r=next(r for r in product_rows(Hub(tmp).snapshot(),'applications') if r['id']==RELEASE['id'])
            self.assertEqual(r['label'],'Unsupported device');self.assertFalse(r['candidates'])
            with self.assertRaises(ValueError):d.install_release(tmp,RELEASE)
    @unittest.skipUnless(shutil.which('javac') and shutil.which('java'),'JDK unavailable')
    def test_java_policy(self):
        with tempfile.TemporaryDirectory() as tmp:
            source=ROOT/'packaging/hub-android/app/src/main/java/com/eleeveon/hub/MobilePolicy.java'
            subprocess.run(['javac','-d',tmp,str(source),str(ROOT/'tests/MobilePolicyTest.java')],check=True)
            subprocess.run(['java','-cp',tmp,'MobilePolicyTest'],check=True)
if __name__=='__main__':unittest.main()
