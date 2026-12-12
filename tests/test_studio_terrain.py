import sys,tempfile,unittest,json
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]; sys.path.insert(0,str(ROOT))
from studio.core import Project
from studio.terrain import Terrain, flat, validate, vertices, MAX_HEIGHT
from scripts import stage_studio, package_app as p

class TerrainTests(unittest.TestCase):
    def setUp(self):
        tmp=tempfile.TemporaryDirectory(); self.addCleanup(tmp.cleanup); self.root=Path(tmp.name)
        self.project=Project.create(self.root/'project','example.terrain','Terrain'); self.t=Terrain(self.project)
    def test_create_and_reload(self):
        self.assertIsNone(self.t.data); self.assertFalse(self.t.path.exists()); self.t.create(33,64)
        self.assertEqual(Terrain(self.project).data,flat()); self.assertEqual(len(self.t.data['heights']),1089)
    def test_brushes_and_undo(self):
        self.t.create(17,32); k=8*17+8
        self.assertTrue(self.t.brush(0,0,6,8,'Raise')); h=self.t.data['heights']; self.assertEqual(h[k],8); self.assertEqual(h[0],0); self.assertLess(h[k+1],8)
        self.t.brush(0,0,6,2,'Lower'); self.assertEqual(self.t.data['heights'][k],6)
        self.t.brush(0,0,6,1,'Smooth'); self.assertLess(self.t.data['heights'][k],6)
        self.t.brush(0,0,6,1,'Flatten',3); self.assertEqual(self.t.data['heights'][k],3)
        self.assertTrue(self.t.undo()); self.assertLess(self.t.data['heights'][k],6); self.assertEqual(Terrain(self.project).data,self.t.data)
    def test_environment_and_isolation(self):
        self.t.create(); self.t.environment('Desert',True,2,18)
        d=Terrain(self.project).data; self.assertEqual((d['biome'],d['water_enabled'],d['water_level'],d['time_of_day']),('Desert',True,2,18))
        other=Project.create(self.root/'other','example.other','Other'); self.assertIsNone(Terrain(other).data)
    def test_invalid_and_external_edits(self):
        self.t.create(); before=self.t.path.read_bytes()
        for f in (lambda:self.t.create(34,64),lambda:self.t.brush(0,0,0,1,'Raise'),lambda:self.t.brush(0,0,4,float('nan'),'Raise'),lambda:self.t.environment('Grassland',True,0,25)):
            with self.assertRaises(ValueError): f()
            self.assertEqual(before,self.t.path.read_bytes())
        self.t.path.write_text(json.dumps(flat(17,32))); before=self.t.path.read_bytes()
        with self.assertRaises(ValueError): self.t.brush(0,0,8,1,'Raise')
        self.assertEqual(before,self.t.path.read_bytes())
    def test_resolution_and_vertices(self):
        self.t.create(65,128); self.t.brush(0,0,12,4,'Raise'); rows=vertices(self.t.data)
        self.assertEqual((len(rows),len(rows[0])),(33,33)); self.assertEqual(rows[0][0],(-64,0,-64)); self.assertEqual(rows[-1][-1],(64,0,64)); self.assertEqual(rows[16][16],(0,4,0))
    def test_bounds_and_history(self):
        self.t.create(17,16); self.t.brush(0,0,4,MAX_HEIGHT,'Raise'); self.t.brush(0,0,4,MAX_HEIGHT,'Raise'); self.assertLessEqual(max(self.t.data['heights']),MAX_HEIGHT)
        for i in range(18): self.t.environment('Forest',False,0,i)
        self.assertEqual(len(self.t.history),16)
    def test_link_rejected(self):
        outside=self.root/'outside'; outside.write_text('keep')
        try: self.t.path.symlink_to(outside)
        except OSError: self.skipTest('Symlinks unavailable')
        with self.assertRaises(ValueError): self.t.create()
        self.assertEqual(outside.read_text(),'keep')
    def test_package_contains_tools(self):
        stage=self.root/'stage'; stage_studio.stage(stage); self.assertTrue(p.read(stage,verify=True)); self.assertTrue((stage/'studio/terrain_gui.py').is_file()); self.assertTrue((stage/'studio/terrain.py').is_file())
if __name__=='__main__': unittest.main()
