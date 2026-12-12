"""Host-only deployment tests: ZIP fixtures and mocked SDK/ADB processes."""
import hashlib
import importlib.util
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch
from types import SimpleNamespace
import zipfile

spec = importlib.util.spec_from_file_location('android_deploy', Path(__file__).resolve().parents[1] / 'scripts/android.py')
a = importlib.util.module_from_spec(spec)
spec.loader.exec_module(a)

class DeploymentTests(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.root = Path(self.tmp.name)
        self.apk = self.root / 'fixture.apk'

    def fixture(self, data=b'world', recorded=b'world', library=True, path='assets/world.txt', newline='\n'):
        with zipfile.ZipFile(self.apk, 'w') as z:
            z.writestr('AndroidManifest.xml', 'fixture, not a binary manifest')
            if library:
                z.writestr('lib/arm64-v8a/libeleeveon-worlds.so', 'fixture, not ELF')
            z.writestr('assets/eleeveon-assets.manifest', ('ELEEVEON-ASSETS-1\n' + hashlib.sha256(recorded).hexdigest() + f'\t{len(recorded)}\t{path}\n').replace('\n', newline))
            z.writestr('assets/' + path, data)

    def test_archive(self):
        self.fixture()
        self.assertEqual(a.verify_archive(self.apk), 1)

    def test_noncanonical_manifest(self):
        self.fixture(newline='\r\n')
        with self.assertRaisesRegex(a.Failure, 'canonical LF'):
            a.verify_archive(self.apk)

    def test_missing_library(self):
        self.fixture(library=False)
        with self.assertRaisesRegex(a.Failure, 'missing required entries'):
            a.verify_archive(self.apk)

    def test_asset_integrity(self):
        self.fixture(data=b'wrong')
        with self.assertRaisesRegex(a.Failure, 'hash mismatch'):
            a.verify_archive(self.apk)

    def test_asset_path(self):
        self.fixture(path='../unsafe')
        with self.assertRaisesRegex(a.Failure, 'Invalid or missing'):
            a.verify_archive(self.apk)

    def device_run(self, api='34', abis='arm64-v8a,armeabi-v7a', state='device'):
        def fake(args, **kw):
            tail = args[1:]
            if tail == ['devices', '-l']: return 'List of devices attached\nPHONE1 device usb:1 model:Test'
            if tail == ['-d', 'get-serialno']: return 'PHONE1'
            if tail == ['-s', 'PHONE1', 'get-state']: return state
            if tail[-1] == 'ro.build.version.sdk': return api
            if tail[-1] == 'ro.product.cpu.abilist': return abis
            raise AssertionError(args)
        return fake

    def test_usb_selection(self):
        with patch.object(a, 'run', side_effect=self.device_run()) as run:
            self.assertEqual(a.usb_device('adb'), ['adb','-s','PHONE1'])
            self.assertIn(['adb','-d','get-serialno'], [x.args[0] for x in run.call_args_list])
            self.assertEqual(a.usb_device('adb','PHONE1'), ['adb','-s','PHONE1'])

    def test_device_api_abi_state(self):
        for params, message in [({'api':'25'}, 'API 26'), ({'abis':'armeabi-v7a'}, 'arm64-v8a'), ({'state':'offline'}, 'not ready')]:
            with self.subTest(params=params), patch.object(a, 'run', side_effect=self.device_run(**params)):
                with self.assertRaisesRegex(a.Failure, message): a.usb_device('adb')

    def test_usb_unauthorized(self):
        with patch.object(a, 'run', side_effect=['List of devices attached\nPHONE1 unauthorized', a.Failure('no device')]):
            with self.assertRaisesRegex(a.Failure, 'authorize USB debugging'): a.usb_device('adb')
        with patch.object(a, 'run', return_value='List of devices attached\nPHONE1 unauthorized'):
            with self.assertRaisesRegex(a.Failure, 'not authorized'): a.usb_device('adb','PHONE1')

    def test_install_and_launch(self):
        prefix=['adb','-s','PHONE1']
        with patch.object(a, 'run', side_effect=['Performing Streamed Install\nSuccess','Status: ok\nTotalTime: 30']) as run:
            a.install(prefix,self.apk); a.launch(prefix)
            self.assertEqual(run.call_args_list[0].args[0],prefix+['install','-r',str(self.apk)])
            self.assertEqual(run.call_args_list[1].args[0],prefix+['shell','am','start','-W','-n',a.ACTIVITY])
        for fn, msg in [(lambda:a.install(prefix,self.apk),'did not confirm'),(lambda:a.launch(prefix),'not confirmed')]:
            with patch.object(a,'run',return_value='Error: rejected'):
                with self.assertRaisesRegex(a.Failure,msg): fn()

    def test_build_publish_only_after_validation(self):
        self.fixture()
        dest=self.root/'release'/'Zevotu-debug.apk'
        args=SimpleNamespace(gradle=None,raylib_source=None)
        with patch.object(a,'BUILT',self.apk),patch.object(a,'OUTPUT',dest),patch.object(a,'check_build_tools',return_value=('gradle',{})),patch.object(a,'run') as run,patch.object(a,'verify_apk',side_effect=a.Failure('bad signature')):
            with self.assertRaisesRegex(a.Failure,'bad signature'): a.build(self.root,args)
            self.assertFalse(dest.exists())
            self.assertIn('--max-workers=1',run.call_args.args[0])
        with patch.object(a,'BUILT',self.apk),patch.object(a,'OUTPUT',dest),patch.object(a,'check_build_tools',return_value=('gradle',{})),patch.object(a,'run'),patch.object(a,'verify_apk'):
            self.assertEqual(a.build(self.root,args),dest)
            self.assertEqual(dest.read_bytes(),self.apk.read_bytes())
            self.assertTrue(dest.with_suffix('.apk.sha256').read_text().startswith(a.sha256(dest)))

    def test_verify_metadata_signature(self):
        self.fixture()
        valid=f"package: name='{a.PACKAGE}'\nsdkVersion:'26'\nnative-code: 'arm64-v8a'"
        with patch.object(a,'tool',side_effect=lambda sdk, rel:rel),patch.object(a,'run',side_effect=[valid,'Verified']) as run:
            a.verify_apk(self.root,self.apk)
            self.assertIn('verify',run.call_args.args[0])
        with patch.object(a,'tool',return_value='aapt'),patch.object(a,'run',return_value='wrong package'):
            with self.assertRaisesRegex(a.Failure,'does not match'): a.verify_apk(self.root,self.apk)

    def test_missing_sdk(self):
        with self.assertRaisesRegex(a.Failure,'Android SDK not found'):
            a.sdk_path(str(self.root/'missing'))

if __name__=='__main__': unittest.main()
