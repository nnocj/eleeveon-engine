import os, sys, tempfile, unittest, shutil
from pathlib import Path
from contextlib import contextmanager
from unittest.mock import patch
ROOT=Path(__file__).resolve().parents[1]; sys.path.insert(0,str(ROOT))
from studio.core import Project
from studio.scene import Scene
from studio.build import export_scene
from studio.publish import publish
from scripts import package_app as p, stage_studio
from hub.core import Hub

class PublishTests(unittest.TestCase):
    def setUp(self):
        tmp=tempfile.TemporaryDirectory(); self.addCleanup(tmp.cleanup); self.base=Path(tmp.name)
        self.project=Project.create(self.base/'project','example.publish','Publish demo')
        self.catalog=self.base/'catalog'; self.catalog.mkdir()
        self.stage=self.base/'stage'; self.stage.mkdir()
        self.exe=self.stage/'application'; self.exe.write_text('#!/bin/sh\nmkdir -p user-data\nprintf ok > user-data/test\n'); self.exe.chmod(0o755)
    @contextmanager
    def fixture(self,project,sdk,scene,log):
        if scene:
            Scene(project).add('Box'); export_scene(project,self.stage/'scene')
        yield self.stage,self.exe,{'PATH':os.environ['PATH']}
    def test_discovery_install_verify_launch_preserve(self):
        with patch('studio.publish.staged_build',self.fixture),patch('studio.publish.windows_dependencies'):
            dest=publish(self.project,self.base,self.catalog,log=lambda _:None)
        h=Hub(self.base/'installed',[self.catalog]); self.assertEqual(h.snapshot()['available'][0]['id'],'example.publish')
        target=h.install(dest); h.verify('example.publish')
        if os.name!='nt':
            self.assertEqual(h.launch('example.publish'),0); self.assertEqual((target/'user-data/test').read_text(),'ok')
            h.uninstall('example.publish'); self.assertTrue((target/'user-data/test').exists())
    def test_scene_package_separate_identity(self):
        with patch('studio.publish.staged_build',self.fixture),patch('studio.publish.windows_dependencies'):
            dest=publish(self.project,self.base,self.catalog,True,lambda _:None)
        self.assertEqual(p.read(dest,True)['id'],'example.publish.scene'); self.assertEqual((dest/'scene/scene.txt').read_text().splitlines()[0],'ELEEVSCENE1 12 0')
    def test_no_replace(self):
        dest=self.catalog/'example.publish'; dest.mkdir(); (dest/'keep').write_text('keep')
        with self.assertRaisesRegex(ValueError,'already exists'): publish(self.project,self.base,self.catalog)
        self.assertEqual((dest/'keep').read_text(),'keep')
    def test_failure_cleanup(self):
        with patch('studio.publish.staged_build',side_effect=ValueError('build failure')):
            with self.assertRaisesRegex(ValueError,'build failure'): publish(self.project,self.base,self.catalog)
        self.assertEqual(list(self.catalog.iterdir()),[])
    def test_installed_studio_has_publisher(self):
        target=self.base/'studio'; stage_studio.stage(target); self.assertTrue((target/'studio/publish.py').is_file())
if __name__=='__main__': unittest.main()
