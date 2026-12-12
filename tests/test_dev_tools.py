import os, tempfile, unittest, zipfile, hashlib, io
from pathlib import Path
from unittest.mock import patch
import sys
sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
from scripts import dev_tools as d, stage_studio, install_hub

class ToolsTests(unittest.TestCase):
    def setUp(self):
        t=tempfile.TemporaryDirectory(); self.addCleanup(t.cleanup); self.root=Path(t.name)
    def files(self, folder, files):
        for name in files:
            p=folder/name; p.parent.mkdir(parents=True,exist_ok=True); p.touch()
    def test_profiles(self):
        blank=dict.fromkeys(('git','native','java','gradle','sdk'))
        self.assertEqual(d.missing('windows',blank),['native','git'])
        self.assertEqual(d.missing('android',blank),['git','java','gradle','sdk'])
        self.assertEqual(d.missing('git',blank),['git'])
    def test_existing_tools(self):
        self.files(self.root/'msys64/ucrt64/bin',d.NATIVE_FILES)
        self.files(self.root/'msys64/usr/bin',['git.exe'])
        self.files(self.root/'java/jdk17',['bin/java.exe','bin/javac.exe','release'])
        (self.root/'java/jdk17/release').write_text('JAVA_VERSION="17.0.19"\n')
        self.files(self.root/'gradle/gradle-8.9/bin',['gradle.bat'])
        self.files(self.root/'android-sdk',d.SDK_FILES)
        env={'PATH':'sentinel'}
        self.assertFalse(d.missing('windows',d.detect(self.root,env)))
        self.assertFalse(d.missing('android',d.detect(self.root,env)))
        result=d.environment('android',self.root,env)
        self.assertEqual(result['JAVA_HOME'],str(self.root/'java/jdk17'))
        self.assertEqual(result['ANDROID_HOME'],str(self.root/'android-sdk'))
        self.assertEqual(env,{'PATH':'sentinel'})
        self.assertEqual(d.environment('windows',self.root,env)['CXX'],str(self.root/'msys64/ucrt64/bin/g++.exe'))
    def test_java_version(self):
        self.files(self.root/'jdk',['bin/java.exe','bin/javac.exe','release'])
        (self.root/'jdk/release').write_text('JAVA_VERSION="21.0.1"')
        self.assertIsNone(d._jdk([self.root/'jdk']))
    def test_config(self):
        with patch.object(d,'state_dir',return_value=self.root/'state'),patch.dict(os.environ,{'ELEEVEON_DEV_TOOLS':''}):
            d.configure(self.root/'tools'); self.assertEqual(d.managed_root(),self.root/'tools')
    def test_zip_rejects_unsafe(self):
        for name in ('../escape','a:stream','CON.txt','a\\b','file.','/absolute'):
            with zipfile.ZipFile(self.root/'test.zip','w') as z: z.writestr(name,'bad')
            with self.assertRaises(ValueError): d.extract_zip(self.root/'test.zip',self.root/'out')
    def test_zip_case_collision(self):
        with zipfile.ZipFile(self.root/'test.zip','w') as z:
            z.writestr('Bin/a','a'); z.writestr('bin/A','b')
        with self.assertRaises(ValueError): d.extract_zip(self.root/'test.zip',self.root/'out')
    def test_download_hash(self):
        class Response(io.BytesIO):
            headers={'Content-Length':'3'}
        with patch.object(d,'_open',return_value=Response(b'abc')):
            d.download('https://example.invalid/file',hashlib.sha256(b'abc').hexdigest(),self.root/'good',lambda _:None)
        with patch.object(d,'_open',return_value=Response(b'abc')):
            with self.assertRaises(ValueError): d.download('https://example.invalid/file','0'*64,self.root/'bad',lambda _:None)
        self.assertFalse((self.root/'bad').exists())
    def test_sdk_discovery(self):
        self.files(self.root/'sdk',['lib/cmake/EleeveonEngine/EleeveonEngineConfig.cmake'])
        self.assertEqual(d.find_sdk(self.root/'sdk'),self.root/'sdk')
    def test_stage_studio_and_hub(self):
        stage_studio.stage(self.root/'studio'); self.assertTrue((self.root/'studio/scripts/dev_tools.py').is_file())
        (self.root/'hub').mkdir(); install_hub.stage(d.ROOT,self.root/'hub'); self.assertTrue((self.root/'hub/scripts/dev_tools.py').is_file())
    def test_decline_setup(self):
        with patch('builtins.input',return_value='n'),patch.object(d,'install') as installer:
            self.assertEqual(d.main(['--root',str(self.root),'install','git']),1); installer.assert_not_called()
if __name__=='__main__': unittest.main()
