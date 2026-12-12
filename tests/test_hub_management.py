import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT))
from hub.core import Hub
from hub import preferences, shortcuts
from scripts import install_hub, package_app as p

class ManagementTests(unittest.TestCase):
    def setUp(self):
        t=tempfile.TemporaryDirectory(); self.addCleanup(t.cleanup)
        self.base=Path(t.name); self.root=self.base/'apps'; self.cat=self.base/'packages'; self.cat.mkdir()
    def test_persistence_and_removal(self):
        h=Hub(self.root); h.add_catalog(self.cat); h.add_catalog(self.cat)
        self.assertEqual(Hub(self.root).catalogs,(self.cat,))
        self.assertEqual(Hub(self.base/'other').catalogs,())
        h.remove_catalog(self.cat); self.assertEqual(Hub(self.root).catalogs,())
        self.assertTrue(self.cat.is_dir())
    def test_session_catalog_not_saved(self):
        h=Hub(self.root,[self.cat]); other=self.base/'second'; h.add_catalog(other)
        self.assertEqual(Hub(self.root).catalogs,(other,)); self.assertIn(self.cat,h.catalogs)
    def test_corruption_is_reported(self):
        self.root.mkdir(); preferences.location(self.root).write_text('{')
        h=Hub(self.root); self.assertTrue(h.snapshot()['errors']); h.add_catalog(self.cat)
        self.assertFalse(Hub(self.root).snapshot()['errors'])
    def test_failed_write_keeps_previous(self):
        h=Hub(self.root); h.add_catalog(self.cat)
        with patch.object(preferences.os,'replace',side_effect=OSError('failed')):
            with self.assertRaises(OSError): h.add_catalog(self.base/'other')
        self.assertEqual(Hub(self.root).catalogs,(self.cat,))
        self.assertEqual(list(self.root.glob('.hub-catalogs-*')),[])
    def test_cli_catalog(self):
        cmd=[sys.executable,'-m','hub','--root',str(self.root),'catalog']
        subprocess.run(cmd+['add',str(self.cat)],cwd=ROOT,check=True,capture_output=True)
        r=subprocess.run(cmd+['list'],cwd=ROOT,check=True,capture_output=True,text=True)
        self.assertEqual(json.loads(r.stdout),[str(self.cat)])
    def test_shortcut_arguments_and_rejection(self):
        target=self.base/'with spaces.exe'; target.touch()
        with patch.object(shortcuts,'supported',return_value=True), patch.object(shortcuts.subprocess,'run',return_value=subprocess.CompletedProcess([],0,'','')) as run:
            shortcuts.change('example.app','create',target,self.base,'Example')
            env=run.call_args.kwargs['env']; self.assertEqual(env['ELEEVEON_LINK_TARGET'],str(target)); self.assertEqual(env['ELEEVEON_LINK_CWD'],str(self.base))
            self.assertRaises(ValueError,shortcuts.change,'../bad','remove')
            shortcuts.change('example.app','remove'); self.assertEqual(run.call_args.kwargs['env']['ELEEVEON_LINK_ACTION'],'remove')
    def test_shortcut_requires_verified_payload(self):
        (self.cat/'app.exe').write_text('fixture'); p.seal(self.cat,'example.app','Example','1','applications','app.exe',*p.host()); h=Hub(self.root); d=h.install(self.cat)
        with patch.object(p,'default_root',return_value=self.root),patch.object(shortcuts,'change') as create:
            h.create_shortcuts('example.app'); create.assert_called_once()
            (d/'app.exe').write_text('changed'); self.assertRaises(ValueError,h.create_shortcuts,'example.app'); self.assertEqual(create.call_count,1)
    def test_install_hub_separate_and_runnable(self):
        tools=self.base/'tools'; pythonw=self.base/'pythonw.exe'; pythonw.touch()
        with patch.object(shortcuts,'change') as link:
            dest=install_hub.install(ROOT,tools,pythonw); link.assert_called_once()
        p.read(dest,verify=True)
        result=subprocess.run([sys.executable,'-m','hub','--root',str(self.root),'status','--json'],cwd=dest,capture_output=True,text=True,check=True)
        self.assertEqual(json.loads(result.stdout)['installed'],[])
        h=Hub(self.root); h.add_catalog(self.cat)
        p.uninstall(tools,install_hub.APP)
        self.assertEqual(Hub(self.root).catalogs,(self.cat,))
        self.assertFalse((dest/p.MANIFEST).exists())
    def test_shortcut_error_not_success(self):
        with patch.object(shortcuts,'supported',return_value=True),patch.object(shortcuts.subprocess,'run',return_value=subprocess.CompletedProcess([],1,'','COM unavailable')):
            with self.assertRaisesRegex(OSError,'COM unavailable'): shortcuts.change('example.app','remove')

if __name__=='__main__': unittest.main()
