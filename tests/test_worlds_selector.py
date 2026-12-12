"""Universe catalog and launch-adapter tests, no GUI or game build required."""
import json
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import patch
ROOT=Path(__file__).resolve().parents[1]; sys.path.insert(0,str(ROOT))
from applications.worlds.selector import core


def create_manifest(root, ident, **overrides):
    folder=root/ident; folder.mkdir(parents=True,exist_ok=True)
    data=dict(schemaVersion=1,id=ident,name=ident.title(),systemName='Test system',planetCount=3,entryPlanet=ident,status='planned-not-playable')
    data.update(overrides); (folder/'universe.json').write_text(json.dumps(data),encoding='utf-8')
    return folder


def create_runtime(runtime):
    for name in ('assets/ui/cover.jpg','configurations/profiles/zevotu.cfg','configurations/profiles/base.cfg','universes/zevotu/configuration/catalog.cfg'):
        path=runtime/name; path.parent.mkdir(parents=True,exist_ok=True); path.write_text('fixture')
    exe=core.executable(runtime)
    exe.write_text('#!/bin/sh\nprintf "played" > played.txt\n',encoding='utf-8'); exe.chmod(0o755)
    return exe


class SelectorTests(unittest.TestCase):
    def setUp(self):
        tmp=tempfile.TemporaryDirectory(); self.addCleanup(tmp.cleanup)
        self.base=Path(tmp.name); self.catalog=self.base/'universes'; self.catalog.mkdir(); self.runtime=self.base/'runtime'
        create_manifest(self.catalog,'zevotu',status='legacy-playable'); create_manifest(self.catalog,'earth')

    def test_real_catalog(self):
        entries,warnings=core.discover(ROOT/'applications/worlds/universes')
        self.assertEqual(warnings,[]); by_id={u.id:u for u in entries}
        self.assertEqual((by_id['zevotu'].system,by_id['zevotu'].planets),('Hunu',15))
        self.assertEqual((by_id['earth'].system,by_id['earth'].planets,by_id['earth'].status),('Solar System',8,'planned-not-playable'))

    def test_dynamic_catalog(self):
        create_manifest(self.catalog,'new-world',name='New World')
        entries,warnings=core.discover(self.catalog)
        self.assertFalse(warnings); self.assertEqual([u.id for u in entries],['zevotu','earth','new-world'])

    def test_invalid_manifests_isolated(self):
        create_manifest(self.catalog,'wrong',id='zevotu'); create_manifest(self.catalog,'bad',planetCount=True)
        create_manifest(self.catalog,'invalid'); (self.catalog/'invalid/universe.json').write_text('{')
        create_manifest(self.catalog,'schema',schemaVersion=2)
        entries,warnings=core.discover(self.catalog); self.assertEqual(len(entries),2); self.assertEqual(len(warnings),4)

    def test_missing_directory(self):
        entries,warnings=core.discover(self.base/'missing'); self.assertEqual(entries,[]); self.assertTrue(warnings)

    def test_runtime_readiness(self):
        z,e=core.discover(self.catalog)[0]
        self.assertEqual(core.readiness(z,self.runtime)[0],'Build required'); self.assertEqual(core.readiness(e,self.runtime)[0],'Planned')
        self.runtime.mkdir(); exe=core.executable(self.runtime); exe.touch()
        self.assertEqual(core.readiness(z,self.runtime)[0],'Incomplete runtime')
        create_runtime(self.runtime); self.assertEqual(core.readiness(z,self.runtime)[0],'Ready to play')

    def test_no_unregistered_launch(self):
        create_manifest(self.catalog,'other',status='legacy-playable',executable='evil')
        create_runtime(self.runtime)
        by_id={u.id:u for u in core.discover(self.catalog)[0]}
        with patch.object(core.subprocess,'Popen') as popen:
            for key in ('other','earth'):
                with self.assertRaises(ValueError): core.launch(by_id[key],self.runtime)
            popen.assert_not_called()

    def test_launch_uses_existing_runtime(self):
        z=core.discover(self.catalog)[0][0]; exe=create_runtime(self.runtime)
        save=self.runtime/'labadi-v03.save'; save.write_text('preserved')
        if sys.platform=='win32':
            with patch.object(core.subprocess,'Popen') as popen:
                core.launch(z,self.runtime); popen.assert_called_once_with([str(exe)],cwd=str(exe.parent),shell=False)
        else:
            child=core.launch(z,self.runtime); self.assertEqual(child.wait(timeout=5),0)
            self.assertEqual((self.runtime/'played.txt').read_text(),'played')
        self.assertEqual(save.read_text(),'preserved')

if __name__=='__main__': unittest.main()
