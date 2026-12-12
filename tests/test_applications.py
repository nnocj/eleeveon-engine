"""Application creation, catalog compatibility, and independent package integration."""
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
from scripts import create_application as creator, package_app as p
from hub.core import Hub, visible_rows

class ApplicationTests(unittest.TestCase):
    def setUp(self):
        t = tempfile.TemporaryDirectory(); self.addCleanup(t.cleanup)
        self.base = Path(t.name); self.catalog = self.base/'catalog'; self.catalog.mkdir()
        self.hub = Hub(self.base/'installed', [self.catalog])
    def stage(self, name, app_id, metadata=None):
        path = self.catalog/name; path.mkdir(); (path/'app').write_text('payload')
        p.seal(path, app_id, name, '1', 'applications', 'app', *p.host(), metadata)
        return path
    def test_scaffold(self):
        path = creator.create(self.base/'source', 'example.robotics', 'Robotics "Lab"', metadata={'category':'Engineering','tags':['robotics']})
        d = p.read_application_descriptor(path/'eleeveon-application.json')
        self.assertEqual(d['name'], 'Robotics "Lab"'); self.assertEqual(d['metadata']['category'], 'Engineering')
        self.assertIn('"example.robotics"', (path/'main.cpp').read_text()); self.assertNotIn('@APPLICATION_ID@', (path/'main.cpp').read_text())
        self.assertNotIn('worlds', (path/'CMakeLists.txt').read_text().lower())
    def test_reject_existing_project_and_invalid_id(self):
        path = self.base/'source'; path.mkdir(); (path/'existing').write_text('keep')
        self.assertRaises(FileExistsError, creator.create, path, 'example.valid', 'App')
        self.assertRaises(ValueError, creator.create, self.base/'other', '../bad', 'App')
        self.assertEqual((path/'existing').read_text(), 'keep'); self.assertFalse((self.base/'other').exists())
    def test_metadata_validation(self):
        for bad in [{'tags':'robotics'}, {'category':[]}, {'description':'x'*1001}, {'tags':['bad\n']}, {'command':'run'}]:
            with self.subTest(bad=bad): self.assertRaises(ValueError, p.application_metadata, bad)
    def test_descriptor_seal_cli(self):
        source = creator.create(self.base/'src', 'example.science', 'Science Lab', metadata={'category':'Science'})
        stage = self.catalog/'science'; stage.mkdir(); (stage/'app').write_text('fixture')
        subprocess.run([sys.executable, str(ROOT/'scripts/package_app.py'), 'seal-application', str(stage), str(source/'eleeveon-application.json'), '--entrypoint','app'], check=True, capture_output=True)
        m = p.read(stage, True); self.assertEqual(m['id'], 'example.science'); self.assertEqual(m['division'], 'applications'); self.assertEqual(m['metadata']['category'], 'Science')
    def test_old_and_new_catalog_and_search(self):
        self.stage('Worlds','eleeveon.worlds'); a = self.stage('Robot','example.robot',{'category':'Engineering','tags':['automation']}); self.hub.install(a)
        v = self.hub.snapshot(); self.assertEqual(len(v['available']),2); self.assertEqual(v['installed'][0]['metadata']['category'],'Engineering')
        self.assertEqual({r['id'] for r in visible_rows(v,'applications','automation')},{'example.robot'})
        self.assertEqual({r['id'] for r in visible_rows(v,'applications','worlds')},{'eleeveon.worlds'})
        self.assertEqual(visible_rows(v,'studio','automation'),[])
    def test_independent_install_and_remove(self):
        a = self.stage('Robot','example.robot',{'category':'Engineering'}); b = self.stage('Lab','example.lab',{'category':'Science'})
        da = self.hub.install(a); db = self.hub.install(b)
        (da/'user-data').mkdir(); (da/'user-data/save').write_text('keep')
        self.hub.uninstall('example.robot'); self.assertEqual((da/'user-data/save').read_text(),'keep'); self.assertTrue((db/'app').exists())
    def test_invalid_descriptor_cannot_override_division(self):
        f = self.base/'descriptor.json'; f.write_text(json.dumps(dict(schemaVersion=1,id='example.app',name='App',version='1',division='engine')))
        self.assertRaises(ValueError,p.read_application_descriptor,f)

if __name__=='__main__': unittest.main()
