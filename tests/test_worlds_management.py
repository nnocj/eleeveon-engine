"""Managed Worlds packaging and launch integration, using a fixture game executable."""
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch
ROOT=Path(__file__).resolve().parents[1]; sys.path.insert(0,str(ROOT))
from scripts import package_app as packages, stage_worlds_selector
from hub.core import Hub
from hub import shortcuts
from applications.worlds.selector import core
from test_worlds_selector import create_runtime

ENTRY='applications/worlds/selector_entry.py'

class WorldsManagement(unittest.TestCase):
    def setUp(self):
        t=tempfile.TemporaryDirectory(); self.addCleanup(t.cleanup)
        self.base=Path(t.name); self.library=self.base/'installed'; self.hub=Hub(self.library)
    def package(self,label='stage',version='1'):
        stage=self.base/label; stage.mkdir(); create_runtime(stage)
        stage_worlds_selector.stage(ROOT,stage)
        packages.seal(stage,'eleeveon.worlds','Eleeveon Worlds',version,'applications',ENTRY,*packages.host(),runtime='python')
        return stage
    def test_stage_catalog_metadata_only(self):
        stage=self.package(); entries,warnings=core.discover(stage/'universes')
        self.assertFalse(warnings); self.assertEqual([u.id for u in entries],['zevotu','earth'])
        self.assertEqual(entries[1].status,'planned-not-playable')
        self.assertEqual(list((stage/'universes/earth').iterdir()),[stage/'universes/earth/universe.json'])
        self.assertEqual(packages.read(stage,True)['entrypoint'],ENTRY)
    def test_hub_discovery_and_launch(self):
        stage=self.package(); h=Hub(self.library,[stage]); self.assertEqual(h.snapshot()['available'][0]['id'],'eleeveon.worlds')
        dest=h.install(stage); core.verify_managed(dest)
        with patch.object(packages.subprocess,'call',return_value=0) as launch:
            self.assertEqual(h.launch('eleeveon.worlds'),0)
            launch.assert_called_once_with([sys.executable,'-B',str(dest/ENTRY)],cwd=dest)
    def test_managed_runtime_and_save_preservation(self):
        dest=self.hub.install(self.package()); save=dest/'zevotu-player.save'; save.write_text('progress')
        z,e=core.discover(dest/'universes')[0]; core.verify_managed(dest)
        self.assertEqual(core.readiness(e,dest)[0],'Planned')
        if sys.platform!='win32': self.assertEqual(core.launch(z,dest).wait(timeout=5),0)
        self.hub.install(self.package('next','2')); self.assertEqual(save.read_text(),'progress')
        core.verify_managed(dest); self.hub.uninstall('eleeveon.worlds'); self.assertEqual(save.read_text(),'progress'); self.assertFalse((dest/ENTRY).exists())
    def test_tampered_game_blocked(self):
        dest=self.hub.install(self.package()); core.executable(dest).write_text('tampered')
        with self.assertRaisesRegex(ValueError,'modified'): core.verify_managed(dest)
        with self.assertRaises(ValueError): self.hub.launch('eleeveon.worlds')
    def test_missing_managed_payload_blocked(self):
        stage=self.package(); m=packages.read(stage); del m['files']['assets/ui/cover.jpg']; packages.write(stage,m)
        with self.assertRaisesRegex(ValueError,'missing managed game files'): core.verify_managed(stage)
    def test_runtime_validation(self):
        m=packages.read(self.package())
        for runtime in ('shell',[],None):
            with self.assertRaises(ValueError): packages.validate({**m,'runtime':runtime})
        with self.assertRaises(ValueError): packages.validate({**m,'entrypoint':'assets/ui/cover.jpg'})
    def test_python_shortcut(self):
        dest=self.hub.install(self.package()); fake=self.base/'Python'; fake.mkdir(); (fake/'pythonw.exe').touch()
        with patch.object(shortcuts.sys,'executable',str(fake/'python.exe')), patch.object(shortcuts,'change') as change:
            shortcuts.application(self.library,'eleeveon.worlds')
            change.assert_called_once_with('eleeveon.worlds','create',fake/'pythonw.exe',dest,'Eleeveon Worlds',subprocess.list2cmdline(['-B',str(dest/ENTRY)]),icon=dest/'eleeveon_ui/assets/worlds-icon.ico')
    def test_installed_entry_imports_from_independent_directory(self):
        dest=self.hub.install(self.package()); code='import runpy; runpy.run_path("applications/worlds/selector_entry.py",run_name="check")'
        subprocess.run([sys.executable,'-B','-c',code],cwd=dest,check=True,capture_output=True)

if __name__=='__main__': unittest.main()
