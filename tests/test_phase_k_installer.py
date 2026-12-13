import json,sys,tempfile,unittest
from pathlib import Path
from unittest.mock import patch
ROOT=Path(__file__).resolve().parents[1];sys.path.insert(0,str(ROOT))
from scripts import phase_k_build_installer as b, phase_g_package as g
class Tests(unittest.TestCase):
 def setUp(self):
  self.temp=tempfile.TemporaryDirectory();self.root=Path(self.temp.name)
  self.stage=self.root/"stage";self.stage.mkdir()
  self.out=self.root/"output"
  for n in ("open-eleeveon-hub.cmd","eleeveon_ui/assets/hub-product.ico"):
   f=self.stage/n;f.parent.mkdir(parents=True,exist_ok=True);f.write_bytes(b"fixture")
  self.manifest=dict(schemaVersion=1,id="eleeveon.hub",name="Eleeveon Hub",division="hub",version="0.1.3",platform="windows",architecture="x86_64",entrypoint="open-eleeveon-hub.cmd",files={n:g.sha(self.stage/n) for n in ("open-eleeveon-hub.cmd","eleeveon_ui/assets/hub-product.ico")})
  (self.stage/"eleeveon-package.json").write_text(json.dumps(self.manifest))
 def tearDown(self):self.temp.cleanup()
 def build(self):
  def compiler(*a,**kw): (self.out/"EleeveonHub-Setup-0.1.3.exe").write_bytes(b"fixture, not exe")
  with patch.object(b.sys,"platform","win32"),patch.object(b.stage_check,"check"),patch.object(b.subprocess,"run",side_effect=compiler):
   return b.build(self.stage,self.out,self.root/"ISCC.exe",ROOT)
 def test_setup_recipe(self):
  (self.stage/".env").write_text("do not include")
  self.assertTrue(self.build().is_file())
  r=(self.out/"EleeveonHub.iss").read_text(encoding="utf-8-sig")
  self.assertIn("{userdesktop}\\Eleeveon Hub",r)
  self.assertIn("IconFilename:",r);self.assertIn("InitializeSetup",r)
  self.assertNotIn(".env",r)
  self.assertEqual(r.count("Source: "),3)
 def test_tamper(self):
  (self.stage/"open-eleeveon-hub.cmd").write_bytes(b"tampered")
  with self.assertRaises(ValueError):self.build()
 def test_existing_output(self):
  self.out.mkdir()
  with self.assertRaises(ValueError):self.build()
if __name__=="__main__":unittest.main()
