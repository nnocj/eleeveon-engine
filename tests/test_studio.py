"""Studio workspace and independent installation tests."""
import sys
import tempfile
import unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]; sys.path.insert(0,str(ROOT))
from studio.core import Project, MAX_PREVIEW
from scripts import stage_studio, package_app as p
from hub.core import Hub

class StudioTests(unittest.TestCase):
    def setUp(self):
        tmp=tempfile.TemporaryDirectory(); self.addCleanup(tmp.cleanup); self.base=Path(tmp.name)
        self.path=self.base/'project'; self.project=Project.create(self.path,'example.lab','Lab','Engineering')
    def test_creation_and_reopen(self):
        self.assertEqual(Project(self.path).descriptor['metadata']['category'],'Engineering')
        self.assertEqual(self.project.files(),(['CMakeLists.txt','eleeveon-application.json','main.cpp'],False))
        self.assertIn('example.lab',self.project.preview('main.cpp'))
    def test_no_overwrite(self):
        before=(self.path/'main.cpp').read_bytes()
        with self.assertRaises(FileExistsError): Project.create(self.path,'example.other','Other')
        self.assertEqual((self.path/'main.cpp').read_bytes(),before)
    def test_invalid_id_and_missing_project(self):
        with self.assertRaises(ValueError): Project.create(self.base/'bad','../bad','Bad')
        self.assertFalse((self.base/'bad').exists())
        with self.assertRaises(ValueError): Project(self.base/'missing')
    def test_read_bounds(self):
        (self.path/'binary').write_bytes(b'\x00'); (self.path/'large').write_text('x'*(MAX_PREVIEW+1))
        self.assertIn('[Preview truncated]',self.project.preview('large'))
        for path in ['../secret','binary','/etc/passwd']:
            with self.assertRaises(ValueError): self.project.preview(path)
    def test_generated_and_nested_files(self):
        for folder in ['build-test','user-data','src']:
            (self.path/folder).mkdir(); (self.path/folder/'a.txt').write_text('sample')
        files,_=self.project.files(); self.assertIn('src/a.txt',files); self.assertNotIn('build-test/a.txt',files); self.assertNotIn('user-data/a.txt',files)
    def test_link_rejection(self):
        try: (self.path/'link').symlink_to(self.path/'main.cpp')
        except OSError: self.skipTest('Symbolic links unavailable')
        self.assertNotIn('link',self.project.files()[0]);
        with self.assertRaises(ValueError): self.project.preview('link')
    def test_staged_studio_independent_launch_and_creation(self):
        catalog=self.base/'catalog'; catalog.mkdir(); stage=catalog/'studio'; stage_studio.stage(stage)
        hub=Hub(self.base/'library',[catalog]); self.assertEqual(hub.snapshot()['available'][0]['id'],'eleeveon.studio')
        hub.install(stage); target=hub.root/'eleeveon.studio'; self.assertEqual(p.read(target,verify=True)['division'],'studio')
        self.assertFalse((target/'applications').exists()); self.assertFalse((target/'engine').exists())
        created=self.base/'from-installed'; self.assertEqual(p.launch(hub.root,'eleeveon.studio',['--create',str(created),'--id','example.installed','--name','Installed']),0)
        self.assertEqual(Project(created).descriptor['id'],'example.installed')
        self.assertEqual(p.launch(hub.root,'eleeveon.studio',['--project',str(created),'--inspect']),0)
        p.uninstall(hub.root,'eleeveon.studio'); self.assertTrue((created/'main.cpp').exists())
if __name__=='__main__': unittest.main()
