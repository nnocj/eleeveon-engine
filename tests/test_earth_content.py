from pathlib import Path
import tempfile
import sys
import unittest
ROOT=Path(__file__).resolve().parents[1]; sys.path.insert(0,str(ROOT))
from applications.worlds.selector import core,content
from scripts import package_app as p,stage_worlds_selector,split_worlds_package,stage_earth_content
from hub.core import Hub
from test_worlds_selector import create_runtime
class EarthContent(unittest.TestCase):
    def setUp(self):
        t=tempfile.TemporaryDirectory(); self.addCleanup(t.cleanup); self.base=Path(t.name)
        self.bundle=self.base/'bundle'; self.bundle.mkdir(); create_runtime(self.bundle)
        stage_worlds_selector.stage(ROOT,self.bundle)
        p.seal(self.bundle,'eleeveon.worlds','Worlds','1','applications','applications/worlds/selector_entry.py',*p.host(),runtime='python')
        self.split=split_worlds_package.split(self.bundle,self.base/'split'); self.shell=self.split/'EleeveonWorlds'
        self.runtime=Hub(self.base/'installed').install(self.shell)
    def test_real_earth_package(self):
        path=stage_earth_content.stage(self.shell,self.base/'EarthContent'); m=content.read(path,True)
        self.assertEqual(m['id'],'earth'); self.assertEqual(m['runtimeVersion'],'1'); self.assertEqual(len(m['files']),27)
        self.assertFalse(any('zevotu' in f or f.endswith('.exe') for f in m['files']))
        self.assertFalse((self.shell/'universes/earth/configuration').exists())
    def test_isolation_and_nonplayable(self):
        path=stage_earth_content.stage(self.shell,self.base/'EarthContent'); earth=content.install(path,self.runtime,'earth')
        z=content.install(self.split/'ZevotuContent',self.runtime,'zevotu'); save=earth/'earth-player.save'; save.write_text('saved')
        zevotu,universe=core.discover(self.runtime/'universes')[0]
        self.assertEqual(core.readiness(universe,self.runtime)[0],'Planned')
        with self.assertRaises(ValueError): core.launch(universe,self.runtime)
        content.uninstall(self.runtime,'earth'); self.assertEqual(save.read_text(),'saved'); content.read(z,True)
        self.assertEqual(core.readiness(zevotu,self.runtime)[0],'Ready to play')
    def test_refuse_non_split_or_existing_output(self):
        with self.assertRaises(ValueError): stage_earth_content.stage(self.bundle,self.base/'EarthContent')
        target=self.base/'existing'; target.mkdir(); (target/'keep').write_text('data')
        with self.assertRaises(ValueError): stage_earth_content.stage(self.shell,target)
        self.assertEqual((target/'keep').read_text(),'data')
    def test_tampered_catalog_rejected(self):
        path=stage_earth_content.stage(self.shell,self.base/'EarthContent'); (path/'universes/earth/configuration/earth.cfg').write_text('bad')
        with self.assertRaises(ValueError): content.install(path,self.runtime)
if __name__=='__main__': unittest.main()
