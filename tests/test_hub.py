import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
from hub.core import Hub, DIVISIONS
from scripts import package_app as p

class HubTests(unittest.TestCase):
    def setUp(self):
        tmp=tempfile.TemporaryDirectory(); self.addCleanup(tmp.cleanup)
        self.base=Path(tmp.name); self.root=self.base/'installed'; self.cat=self.base/'catalog'; self.cat.mkdir()
        self.hub=Hub(self.root,[self.cat])
    def stage(self, name, app, division='applications', version='1'):
        s=self.cat/name; s.mkdir(); (s/'run').write_text(version); (s/'run').chmod(0o755)
        p.seal(s, app, name, version, division, 'run', *p.host()); return s
    def test_empty_and_order(self):
        v=self.hub.snapshot(); self.assertEqual(v['divisions'],[{'id':k,'name':n} for k,n in DIVISIONS]); self.assertEqual(v['installed'],[]); self.assertFalse(self.root.exists())
    def test_discovery_general_purpose(self):
        a=self.stage('Robotics','example.robotics'); self.stage('Studio','eleeveon.studio','studio'); self.stage('Engine','eleeveon.engine','engine')
        self.hub.install(a); v=self.hub.snapshot(); self.assertEqual(len(v['available']),3); self.assertEqual(v['installed'][0]['id'],'example.robotics'); self.assertEqual(next(r for r in v['available'] if r['id']=='example.robotics')['status'],'installed_version')
    def test_bad_manifest_does_not_hide_healthy_apps(self):
        self.hub.install(self.stage('good','example.good')); b=self.root/'example.bad'; b.mkdir(); (b/p.MANIFEST).write_text('{')
        v=self.hub.snapshot(); self.assertEqual(len(v['installed']),1); self.assertEqual(len(v['errors']),1)
    def test_versions_and_incompatible(self):
        self.hub.install(self.stage('one','example.app')); self.stage('two','example.app',version='2'); a=self.stage('foreign','example.foreign'); m=p.read(a); m['platform']='linux' if p.host()[0]!='linux' else 'windows'; p.write(a,m)
        statuses={r['name']:r['status'] for r in self.hub.snapshot()['available']}; self.assertEqual(statuses,{'one':'installed_version','two':'different_version','foreign':'incompatible'})
    def test_update_and_save_retention(self):
        d=self.hub.install(self.stage('a','example.app')); (d/'saves').mkdir(); (d/'saves/player').write_text('progress'); self.hub.install(self.stage('b','example.app',version='2')); self.assertEqual(self.hub.verify('example.app')['version'],'2'); self.hub.uninstall('example.app'); self.assertEqual((d/'saves/player').read_text(),'progress')
    def test_launch_verified_and_args(self):
        d=self.hub.install(self.stage('a','example.app'))
        with patch.object(p.subprocess,'call',return_value=7) as call:
            self.assertEqual(self.hub.launch('example.app',['--test']),7); call.assert_called_once_with([str((d/'run').resolve()),'--test'],cwd=d)
            (d/'run').write_text('tampered'); self.assertRaises(ValueError,self.hub.launch,'example.app'); self.assertEqual(call.call_count,1)
    def test_cli_and_explicit_removal(self):
        self.hub.install(self.stage('a','example.app'))
        cmd=[sys.executable,'-m','hub','--root',str(self.root),'--catalog',str(self.cat)]
        result=subprocess.run(cmd+['status','--json'],cwd=ROOT,capture_output=True,text=True,check=True); self.assertEqual(json.loads(result.stdout)['installed'][0]['id'],'example.app')
        result=subprocess.run(cmd+['uninstall','example.app'],cwd=ROOT,capture_output=True); self.assertNotEqual(result.returncode,0); self.assertTrue((self.root/'example.app'/p.MANIFEST).exists())
    def test_single_package_and_repeated_catalog(self):
        a=self.stage('a','example.app'); v=Hub(self.root,[a,a]).snapshot(); self.assertEqual(len(v['available']),1)
if __name__=='__main__': unittest.main()
