import sys,unittest
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
from hub.accounts import display_profile,Session
from PIL import Image
ROOT=Path(__file__).resolve().parents[1]
class Tests(unittest.TestCase):
 def test_profile_whitelist(self):
  self.assertEqual(display_profile(dict(name="Test User",email="x@example.test",emailVerified=True,token="secret",picture="https://outside.test")),dict(name="Test User",email="x@example.test",emailVerified=True))
 def test_invalid_profile(self):
  self.assertEqual(display_profile(dict(name="x"*121,email="bad\nemail")), {})
 def test_unverified(self):
  self.assertFalse(display_profile(dict(email="x@example.test",emailVerified="true"))["emailVerified"])
 def test_token_repr(self):
  self.assertNotIn("secret",repr(Session("a","secret",0,{"name":"private"})))
 def test_icons(self):
  for key in ("hub","worlds","schools","studio","engine","learn","rewire","zevotu","earth"):
   p=ROOT/"eleeveon_ui/assets"
   with Image.open(p/(key+"-product.png")) as im:self.assertEqual(im.size,(256,256))
   with Image.open(p/(key+"-product.ico")) as im:self.assertTrue({(16,16),(32,32),(48,48),(256,256)}<=im.ico.sizes())
if __name__=="__main__":unittest.main()
