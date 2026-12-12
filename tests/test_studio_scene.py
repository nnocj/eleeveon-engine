import sys,tempfile,unittest,math,json
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]; sys.path.insert(0,str(ROOT))
from studio.core import Project
from studio.scene import Scene,geometry,FILE
from scripts import install_studio,package_app as p
class SceneTests(unittest.TestCase):
    def setUp(self):
        t=tempfile.TemporaryDirectory(); self.addCleanup(t.cleanup); self.root=Path(t.name); self.project=Project.create(self.root/'project','test.scene','Scene'); self.scene=Scene(self.project)
    def test_edit_and_reload(self):
        i=self.scene.add('Box'); self.scene.update(i,'Building',[2,3,4],[0,90,0],[2,3,4]); saved=Scene(self.project); self.assertEqual(saved.objects[0]['name'],'Building'); self.assertEqual(saved.objects[0]['position'],[2,3,4]); saved.remove(i); self.assertEqual(Scene(self.project).objects,[])
    def test_geometry(self):
        i=self.scene.add('Box'); self.scene.update(i,'Box',[1,0,0],[0,90,0],[2,1,2]); v,e=geometry(self.scene.objects[0]); self.assertEqual(len(e),12); self.assertAlmostEqual(v[0][0],0); self.assertAlmostEqual(v[0][2],1)
    def test_bad_values_preserve_file(self):
        i=self.scene.add('Plane'); old=self.scene.path.read_bytes()
        for scale in [[0,1,1],[float('nan'),1,1]]:
            with self.assertRaises(ValueError): self.scene.update(i,'Plane',[0,0,0],[0,0,0],scale)
        self.assertEqual(self.scene.path.read_bytes(),old)
    def test_external_edit_rejected(self):
        self.scene.add('Box'); self.scene.path.write_text('{"schema":1,"objects":[]}'); old=self.scene.path.read_bytes()
        with self.assertRaises(ValueError): self.scene.add('Pyramid')
        self.assertEqual(self.scene.path.read_bytes(),old)
    def test_bad_scene(self):
        self.scene.path.write_text('{"schema":5,"objects":[]}')
        with self.assertRaises(ValueError): Scene(self.project)
    def test_studio_installer(self):
        target=install_studio.install(self.root/'apps',create_shortcuts=False); self.assertTrue((target/'studio/scene_gui.py').is_file()); self.assertTrue(p.read(target,verify=True))
if __name__=='__main__': unittest.main()
