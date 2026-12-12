import tempfile, unittest, sys
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]; sys.path.insert(0,str(ROOT))
from studio.core import Project
from studio.assets import Assets, parse_obj, default_material
from studio.scene import Scene,geometry
from scripts import stage_studio, package_app as p
OBJ=b'mtllib ../../ignored.mtl\nv 0 0 0\nv 1 0 0\nv 0 1 0\nf 1/1/1 2/2/2 3/3/3\n'
class AssetTests(unittest.TestCase):
    def setUp(self):
        t=tempfile.TemporaryDirectory(); self.addCleanup(t.cleanup); self.base=Path(t.name); self.project=Project.create(self.base/'project','test.assets','Assets'); self.assets=Assets(self.project); self.source=self.base/'triangle.obj'; self.source.write_bytes(OBJ)
    def test_model_import_and_dedup(self):
        key=self.assets.import_file(self.source); self.source.rename(self.base/'renamed.obj'); self.assertEqual(key,self.assets.import_file(self.base/'renamed.obj')); self.assertEqual(len(self.assets.records),1); self.assertEqual(len(Assets(self.project).model(key)[1]),3)
    def test_reuse_transform_and_material(self):
        key=self.assets.import_file(self.source); scene=Scene(self.project); oid=scene.add('Model',key,'Triangle'); mat=default_material(); mat['color']='#ff0000'; scene.update(oid,'Triangle',[2,0,0],[0,0,0],[2,2,2],mat); new=scene.duplicate(oid); loaded=Scene(self.project); self.assertNotEqual(oid,new); self.assertEqual(loaded.objects[1]['asset'],key); self.assertEqual(loaded.objects[1]['material'],mat); self.assertEqual(geometry(loaded.objects[0],self.assets.model(key))[0][1],(4,0,0))
    def test_texture_assignment(self):
        # Real image fixture, decoded at import.
        tex=self.base/'texture.png'; __import__('PIL.Image',fromlist=['Image']).new('RGB',(2,2),'white').save(tex); key=self.assets.import_file(tex); scene=Scene(self.project); oid=scene.add('Box'); scene.assign_texture(oid,key); self.assertEqual(Scene(self.project).objects[0]['material']['texture'],key); scene.assign_texture(oid,None); self.assertIsNone(Scene(self.project).objects[0]['material']['texture'])
    def test_invalid_model_and_material(self):
        for payload in (b'v nan 0 0\nf 1 1 1',b'v 0 0 0\nf 1 2 3', b'v 0 0 0\n'*4097):
            self.source.write_bytes(payload)
            with self.assertRaises(ValueError): self.assets.import_file(self.source)
        self.assertFalse(self.assets.path.exists()); s=Scene(self.project); oid=s.add('Box'); mat=default_material(); mat['roughness']=2; old=s.path.read_bytes()
        with self.assertRaises(ValueError): s.update(oid,'Box',[0]*3,[0]*3,[1]*3,mat)
        self.assertEqual(old,s.path.read_bytes())
    def test_negative_indices(self): self.assertEqual(len(parse_obj(b'v 0 0 0\nv 1 0 0\nv 0 1 0\nf -3 -2 -1')[1]),3)
    def test_tamper_and_external_edit(self):
        key=self.assets.import_file(self.source); row=self.assets.records[key]; self.assets.location(row).write_bytes(b'bad'); fresh=Assets(self.project)
        with self.assertRaises(ValueError): fresh.model(key)
        other=self.base/'other.obj'; other.write_bytes(OBJ+b'#other'); self.assets.path.write_text('{"schema":1,"assets":[]}')
        with self.assertRaises(ValueError): self.assets.import_file(other)
    def test_isolated_project_and_package(self):
        key=self.assets.import_file(self.source); other=Project.create(self.base/'other','test.other','Other'); self.assertFalse(Assets(other).records); dest=self.base/'pkg'; stage_studio.stage(dest); self.assertTrue((dest/'studio/assets_gui.py').is_file()); self.assertTrue(p.read(dest,verify=True))
if __name__=='__main__': unittest.main()
