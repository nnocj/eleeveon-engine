import importlib.util
import json
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

spec=importlib.util.spec_from_file_location('package_app',Path(__file__).resolve().parents[1]/'scripts/package_app.py')
p=importlib.util.module_from_spec(spec);spec.loader.exec_module(p)

class PackageTest(unittest.TestCase):
    def setUp(self):
        self.tmp=tempfile.TemporaryDirectory();self.addCleanup(self.tmp.cleanup)
        self.base=Path(self.tmp.name); self.root=self.base/'installed'
    def package(self, label='a', app='eleeveon.worlds', version='1', body='original', division='applications'):
        stage=self.base/label;stage.mkdir();(stage/'run').write_text(body);(stage/'run').chmod(0o755)
        (stage/'assets').mkdir();(stage/'assets'/'map.txt').write_text(version)
        (stage/'labadi-player.cfg').write_text('must not distribute')
        p.seal(stage,app,'Example',version,division,'run',*p.host());return stage
    def test_install_update_and_isolation(self):
        a=self.package(); dest=p.install(a,self.root)
        (dest/'labadi-player.cfg').write_text('my progress'); (dest/'assets/audio/custom').mkdir(parents=True); (dest/'assets/audio/custom/song.ogg').write_text('music')
        b=self.package('b','eleeveon.studio',division='studio'); other=p.install(b,self.root)
        c=self.package('c',version='2',body='new');p.install(c,self.root)
        self.assertEqual((dest/'run').read_text(),'new');self.assertEqual((dest/'labadi-player.cfg').read_text(),'my progress');self.assertEqual((dest/'assets/audio/custom/song.ogg').read_text(),'music');self.assertEqual(len(p.installed(self.root)),2)
        p.uninstall(self.root,'eleeveon.worlds');self.assertFalse((dest/'run').exists());self.assertTrue((dest/'labadi-player.cfg').exists());self.assertTrue((other/'run').exists())
    def test_service_data_preserved(self):
        a=self.package(); service=a/'user-data/eleeveon.worlds';service.mkdir(parents=True);(service/'settings.v1').write_text('do not distribute')
        p.seal(a,'eleeveon.worlds','Example','1','applications','run',*p.host())
        self.assertNotIn('user-data/eleeveon.worlds/settings.v1',p.read(a)['files'])
        d=p.install(a,self.root);data=d/'user-data/eleeveon.worlds';self.assertFalse(data.exists());data.mkdir(parents=True);(data/'settings.v1').write_text('my settings')
        p.install(self.package('b',version='2'),self.root);self.assertEqual((data/'settings.v1').read_text(),'my settings')
        p.uninstall(self.root,'eleeveon.worlds');self.assertEqual((data/'settings.v1').read_text(),'my settings')
    def test_tamper(self):
        a=self.package();(a/'run').write_text('modified');self.assertRaises(ValueError,p.install,a,self.root);self.assertFalse(self.root.exists())
    def test_wrong_platform(self):
        a=self.package();m=p.read(a);m['platform']='windows' if p.host()[0]!='windows' else 'linux';p.write(a,m);self.assertRaises(ValueError,p.install,a,self.root)
    def test_path_validation(self):
        a=self.package();m=p.read(a)
        for bad in ['../outside','/absolute','a\\b','C:bad','a/../b','aux.txt','name.','a//b','RUN']:
            with self.subTest(path=bad):
                invalid={**m,'files':{**m['files'],bad:'0'*64}};self.assertRaises(ValueError,p.validate,invalid)
    def test_untracked_collision(self):
        a=self.package();d=p.install(a,self.root);(d/'run').write_text('user changed');b=self.package('b',version='2',body='new');self.assertRaises(ValueError,p.install,b,self.root);self.assertEqual((d/'run').read_text(),'user changed');p.uninstall(self.root,'eleeveon.worlds');self.assertTrue((d/'run').exists())
    def test_rollback(self):
        a=self.package();d=p.install(a,self.root);b=self.package('b',version='2',body='new');original=Path.rename
        def rename(path,target):
            if path.name.startswith('.stage-'): raise OSError('promotion failure')
            return original(path,target)
        with patch.object(Path,'rename',rename):self.assertRaises(OSError,p.install,b,self.root)
        self.assertEqual((d/'run').read_text(),'original');self.assertEqual(p.read(d,True)['version'],'1')
    def test_launch_arguments_and_cwd(self):
        d=p.install(self.package(),self.root)
        with patch.object(p.subprocess,'call',return_value=7) as call:
            self.assertEqual(p.launch(self.root,'eleeveon.worlds',['--test']),7);call.assert_called_once_with([str((d/'run').resolve()),'--test'],cwd=d)
    def test_symlink(self):
        a=self.package()
        try: (a/'link').symlink_to(a/'run')
        except OSError: self.skipTest('Host does not permit symlink creation')
        self.assertRaises(ValueError,p.seal,a,'eleeveon.worlds','Example','1','applications','run',*p.host())
    def test_obsolete_managed_files_removed(self):
        a=self.package();d=p.install(a,self.root);b=self.package('b',version='2');(b/'assets/map.txt').unlink();p.seal(b,'eleeveon.worlds','Example','2','applications','run',*p.host());p.install(b,self.root);self.assertFalse((d/'assets/map.txt').exists())
    def test_reserved_ids_and_paths(self):
        m=p.read(self.package()); self.assertRaises(ValueError,p.validate,{**m,'id':'eleeveon.worlds.previous'}); self.assertRaises(ValueError,p.validate,{**m,'files':{**m['files'],'saves/player.save':'0'*64}})

if __name__=='__main__':unittest.main()
