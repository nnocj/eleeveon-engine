"""Local unit tests; no live deployment or binary execution."""
import hashlib
import json
import sys
import tempfile
import unittest
import zipfile
from pathlib import Path
from unittest.mock import patch
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"scripts"))
import phase_g_package as g

class PackageTests(unittest.TestCase):
    def setUp(self):
        self.temp=tempfile.TemporaryDirectory()
        self.root=Path(self.temp.name)
        self.stage=self.root/"stage"
        self.stage.mkdir()
        self.out=self.root/"out"
        (self.stage/"Worlds.exe").write_bytes(b"fixture")
        self.m=dict(schemaVersion=1,id="eleeveon.worlds",name="Eleeveon Worlds",
                    division="applications",version="0.1.0",platform="windows",
                    architecture="x86_64",entrypoint="Worlds.exe",
                    files={"Worlds.exe":hashlib.sha256(b"fixture").hexdigest()})
        self.save()
    def tearDown(self):
        self.temp.cleanup()
    def save(self):
        (self.stage/"eleeveon-package.json").write_text(json.dumps(self.m))
    def package(self):
        return g.package_desktop(self.stage,self.out,"eleeveon.worlds")
    def test_flat_zip_and_hash(self):
        r=self.package()
        zpath=self.out/r["filename"]
        self.assertEqual(r["sha256"],g.sha(zpath))
        with zipfile.ZipFile(zpath) as z:
            self.assertEqual(set(z.namelist()),{"Worlds.exe","eleeveon-package.json"})
        self.assertFalse(r["publisherSigned"])
        self.assertEqual(r["publicationStatus"],"local-candidate-not-published")
    def test_untracked_private_excluded(self):
        (self.stage/".env").write_text("secret fixture")
        (self.stage/"saves").mkdir()
        (self.stage/"saves"/"user.json").write_text("private")
        r=self.package()
        with zipfile.ZipFile(self.out/r["filename"]) as z:
            self.assertNotIn(".env",z.namelist())
            self.assertNotIn("saves/user.json",z.namelist())
    def test_tampered_file_rejected(self):
        (self.stage/"Worlds.exe").write_bytes(b"tampered")
        with self.assertRaisesRegex(ValueError,"SHA-256"): self.package()
        self.assertFalse(self.out.exists())
    def test_wrong_product(self):
        with self.assertRaisesRegex(ValueError,"Unexpected staged product"):
            g.package_desktop(self.stage,self.out,"eleeveon.studio")
    def test_wrong_platform(self):
        self.m["platform"]="linux";self.save()
        with self.assertRaisesRegex(ValueError,"Expected Windows"): self.package()
    def test_case_collision(self):
        self.m["files"]["worlds.exe"]=self.m["files"]["Worlds.exe"];self.save()
        with self.assertRaisesRegex(ValueError,"Case collision"): self.package()
    def test_traversal_and_devices(self):
        for name in ("../x","a/../x","C:/x","/x","a\\x","NUL.txt","a/x.","a//x"):
            with self.subTest(name=name),self.assertRaises(ValueError):g.clean_path(name)
    def test_secret_in_manifest(self):
        (self.stage/".env").write_text("secret")
        self.m["files"][".env"]=g.sha(self.stage/".env");self.save()
        with self.assertRaisesRegex(ValueError,"Private or mutable"): self.package()
    def test_no_overwrite(self):
        r=self.package()
        with self.assertRaisesRegex(ValueError,"Refusing to overwrite"):self.package()
        self.assertEqual(g.sha(self.out/r["filename"]),r["sha256"])
    def test_duplicate_json_key(self):
        (self.stage/"eleeveon-package.json").write_text('{"schemaVersion":1,"schemaVersion":1}')
        with self.assertRaisesRegex(ValueError,"Duplicate JSON key"):self.package()
    def test_linked_file(self):
        (self.stage/"Worlds.exe").unlink()
        target=self.root/"fixture";target.write_bytes(b"fixture")
        try: (self.stage/"Worlds.exe").symlink_to(target)
        except OSError: self.skipTest("symlink unavailable")
        with self.assertRaisesRegex(ValueError,"Linked"):self.package()
    def test_apk_policy(self):
        apk=self.root/"fixture.apk";apk.write_bytes(b"not an actual apk")
        cert="a"*64
        badging=("package: name='com.eleeveon.worlds.zevotu' versionCode='1' versionName='0.1.0'\n"
                 "sdkVersion:'26'\nnative-code: 'arm64-v8a'\n")
        from types import SimpleNamespace
        def result(s):return SimpleNamespace(stdout=s)
        with patch.object(g,"run",side_effect=[result("Signer #1 certificate SHA-256 digest: "+cert),
                                             result(badging+"application-debuggable\n")]):
            with self.assertRaisesRegex(ValueError,"Debug APK"):g.package_apk(apk,self.out,"sign","aapt",cert)
        with patch.object(g,"run",return_value=result("Signer #1 certificate SHA-256 digest: "+"b"*64)):
            with self.assertRaisesRegex(ValueError,"certificate mismatch"):g.package_apk(apk,self.out,"sign","aapt",cert)
        with patch.object(g,"run",side_effect=[result("Signer #1 certificate SHA-256 digest: "+cert),result(badging)]):
            r=g.package_apk(apk,self.out,"sign","aapt",cert)
        self.assertEqual(r["packageName"],"com.eleeveon.worlds.zevotu")
        self.assertEqual(r["architecture"],"arm64")

if __name__=="__main__":
    unittest.main(verbosity=2)
