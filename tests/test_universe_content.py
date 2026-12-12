import json
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import patch
ROOT=Path(__file__).resolve().parents[1]; sys.path.insert(0,str(ROOT))
from applications.worlds.selector import core,content
from scripts import package_app as p,stage_worlds_selector,split_worlds_package
from test_worlds_selector import create_runtime,create_manifest
from hub.core import Hub

class ContentTests(unittest.TestCase):
    def setUp(self):
        t=tempfile.TemporaryDirectory(); self.addCleanup(t.cleanup); self.base=Path(t.name)
        self.bundle=self.base/'bundle'; self.bundle.mkdir(); create_runtime(self.bundle)
        stage_worlds_selector.stage(ROOT,self.bundle)
        p.seal(self.bundle,'eleeveon.worlds','Worlds','1','applications','applications/worlds/selector_entry.py',*p.host(),runtime='python')
        self.out=split_worlds_package.split(self.bundle,self.base/'split'); self.data=self.out/'ZevotuContent'; self.shell=self.out/'EleeveonWorlds'
        self.hub=Hub(self.base/'installed'); self.runtime=self.hub.install(self.shell)
        self.z,self.e=core.discover(self.runtime/'universes')[0]
    def test_split_no_executable_duplication(self):
        self.assertTrue(core.executable(self.shell).exists()); self.assertFalse(core.executable(self.data).exists())
        self.assertFalse((self.shell/'assets/ui/cover.jpg').exists()); self.assertTrue((self.bundle/'assets/ui/cover.jpg').exists())
        self.assertEqual(core.readiness(self.z,self.runtime)[0],'Content not installed'); self.assertEqual(core.readiness(self.e,self.runtime)[0],'Planned')
        core.verify_managed(self.runtime)
    def test_install_and_launch_shared_runtime(self):
        dest=content.install(self.data,self.runtime,'zevotu'); self.assertEqual(core.readiness(self.z,self.runtime)[0],'Ready to play')
        if sys.platform!='win32':
            self.assertEqual(core.launch(self.z,self.runtime).wait(timeout=5),0); self.assertTrue((dest/'played.txt').exists())
        else:
            with patch.object(core.subprocess,'Popen') as popen:
                core.launch(self.z,self.runtime); popen.assert_called_once_with([str(core.executable(self.runtime))],cwd=str(dest.resolve()),shell=False)
    def test_update_uninstall_reinstall_and_hub_update_preserve_save(self):
        dest=content.install(self.data,self.runtime); save=dest/'zevotu-player.save'; save.write_text('progress')
        self.hub.install(self.shell); self.assertEqual(save.read_text(),'progress'); content.read(dest,True)
        (self.data/'assets/ui/cover.jpg').write_text('new'); content.seal(self.data,'zevotu','2','1'); content.install(self.data,self.runtime)
        self.assertEqual(save.read_text(),'progress'); self.assertEqual(content.read(dest,True)['version'],'2')
        content.uninstall(self.runtime,'zevotu'); self.assertEqual(save.read_text(),'progress'); self.assertEqual(core.readiness(self.z,self.runtime)[0],'Content not installed')
        content.install(self.data,self.runtime); self.assertEqual(save.read_text(),'progress'); self.hub.uninstall('eleeveon.worlds'); self.assertEqual(save.read_text(),'progress')
    def test_tamper_blocks_launch(self):
        dest=content.install(self.data,self.runtime); (dest/'assets/ui/cover.jpg').write_text('bad')
        with self.assertRaisesRegex(ValueError,'modified'): core.launch(self.z,self.runtime)
    def test_wrong_id_and_corrupt_update(self):
        dest=content.install(self.data,self.runtime)
        with self.assertRaisesRegex(ValueError,'match'): content.install(self.data,self.runtime,'earth')
        (self.data/'assets/ui/cover.jpg').write_text('bad')
        with self.assertRaises(ValueError): content.install(self.data,self.runtime)
        content.read(dest,True)
    def test_runtime_version_rejection(self):
        content.seal(self.data,'zevotu','2','2')
        with self.assertRaisesRegex(ValueError,'runtime version'): content.install(self.data,self.runtime)
    def test_reject_traversal_and_foreign_payload(self):
        m=content.read(self.data)
        for name in ('../bad','saves/progress','universes/earth/universe.json','eleeveon-worlds.exe','assets/audio/custom/song.mp3'):
            with self.assertRaises(ValueError): content.validate({**m,'files':{**m['files'],name:'0'*64}})
    def test_future_data_is_independent_not_playable(self):
        earth=self.base/'earthdata'; create_manifest(earth/'universes','earth'); content.seal(earth,'earth','1')
        dest=content.install(earth,self.runtime); z=content.install(self.data,self.runtime); self.assertNotEqual(dest,z)
        self.assertEqual(core.readiness(self.e,self.runtime)[0],'Planned'); content.uninstall(self.runtime,'earth'); content.read(z,True)
    def test_unmanaged_collision_rejected(self):
        dest=content.location(self.runtime,'zevotu'); target=dest/'assets/ui/cover.jpg'; target.parent.mkdir(parents=True); target.write_text('user')
        with self.assertRaisesRegex(ValueError,'collision'): content.install(self.data,self.runtime)
        self.assertEqual(target.read_text(),'user')
    def test_failed_promotion_rolls_back(self):
        dest=content.install(self.data,self.runtime); old=Path.rename
        def fail(path,target):
            if path.name.startswith('.content-stage-'): raise OSError('simulated promotion failure')
            return old(path,target)
        with patch.object(Path,'rename',fail):
            with self.assertRaises(OSError): content.install(self.data,self.runtime)
        content.read(dest,True)

if __name__=='__main__': unittest.main()
