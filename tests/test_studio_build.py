import tempfile, unittest, subprocess, sys, shutil, os
from pathlib import Path
from unittest.mock import patch
ROOT=Path(__file__).resolve().parents[1]; sys.path.insert(0,str(ROOT))
from studio.core import Project
from studio.scene import Scene
from studio.terrain import Terrain
from studio.assets import Assets
from studio.build import export_scene, build
from scripts import stage_studio

class BuildTests(unittest.TestCase):
    def setUp(self):
        tmp=tempfile.TemporaryDirectory(); self.addCleanup(tmp.cleanup); self.base=Path(tmp.name)
        self.project=Project.create(self.base/'project','example.builder','Builder')
    def test_export_transforms_terrain_and_texture(self):
        from PIL import Image
        scene=Scene(self.project); key=scene.add('Box'); scene.update(key,'Box',[10,0,0],[0,0,0],[2,2,2]); img=self.base/'red.png'; Image.new('RGB',(4,4),'red').save(img); tex=Assets(self.project).import_file(img); scene.assign_texture(key,tex)
        terrain=Terrain(self.project); terrain.create(17,32); terrain.environment('Forest',True,0,12)
        path=export_scene(self.project,self.base/'snapshot'); lines=path.read_text().splitlines(); self.assertEqual(lines[0],'ELEEVSCENE1 526 1'); self.assertEqual(lines[1],'texture-0.png'); self.assertTrue((path.parent/'texture-0.png').is_file()); self.assertGreater(float(lines[2].split()[4]),8)
        self.assertFalse((self.project.root/'scene.txt').exists())
    def test_missing_asset_fails(self):
        Scene(self.project).add('Model','a'*64)
        with self.assertRaises(ValueError): export_scene(self.project,self.base/'snapshot')
    def test_build_failure_never_runs_old_executable(self):
        sdk=self.base/'sdk'; sdk.mkdir()
        with patch('studio.build.tool_env',return_value={'PATH':os.environ['PATH']}),patch('studio.build.run',side_effect=ValueError('failed')) as run:
            with self.assertRaisesRegex(ValueError,'failed'): build(self.project,sdk)
            self.assertEqual(run.call_count,1)
        self.assertFalse(list((self.project.root/'build-studio-app').glob('stage-*')))
    def test_package_includes_runtime(self):
        dest=self.base/'studio'; stage_studio.stage(dest); self.assertTrue((dest/'studio/runtime/main.cpp').is_file()); self.assertTrue((dest/'cmake/DesktopRaylib.cmake').is_file())
    @unittest.skipUnless(shutil.which('cmake'),'CMake unavailable')
    def test_raylib_offline_fixture_resolution(self):
        src=self.base/'src'; src.mkdir(); fake=self.base/'raylib'; fake.mkdir()
        (fake/'CMakeLists.txt').write_text('cmake_minimum_required(VERSION 3.16)\nproject(fake NONE)\nadd_library(raylib INTERFACE)\n')
        (src/'CMakeLists.txt').write_text('cmake_minimum_required(VERSION 3.16)\nproject(test NONE)\ninclude("'+(ROOT/'cmake/DesktopRaylib.cmake').as_posix()+'")\nif(NOT TARGET raylib OR NOT raylib_FOUND)\nmessage(FATAL_ERROR "missing target")\nendif()\n')
        result=subprocess.run(['cmake','-S',str(src),'-B',str(self.base/'cmake-build'),'-DFETCHCONTENT_SOURCE_DIR_RAYLIB='+str(fake),'-DCMAKE_DISABLE_FIND_PACKAGE_raylib=ON'],capture_output=True,text=True); self.assertEqual(result.returncode,0,result.stdout+result.stderr)
        result=subprocess.run(['cmake','-S',str(src),'-B',str(self.base/'disabled'),'-DELEEVEON_FETCH_RAYLIB=OFF','-DCMAKE_DISABLE_FIND_PACKAGE_raylib=ON'],capture_output=True,text=True); self.assertNotEqual(result.returncode,0); self.assertIn('Raylib >=5.5 is required',result.stderr)
if __name__=='__main__': unittest.main()
