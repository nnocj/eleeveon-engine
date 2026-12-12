import importlib.util
import json
from pathlib import Path
import sys
import tempfile
import unittest

path = Path(__file__).resolve().parents[1]/'scripts/check_platform.py'
spec = importlib.util.spec_from_file_location('check_platform', path)
mod = importlib.util.module_from_spec(spec)
spec.loader.exec_module(mod)

class CheckTests(unittest.TestCase):
    def test_failure_and_skips_reported(self):
        with tempfile.TemporaryDirectory() as tmp:
            c = mod.Checks(Path(tmp))
            self.assertTrue(c.run('success', [sys.executable, '-c', 'print("ok")']))
            self.assertFalse(c.run('failure', [sys.executable, '-c', 'raise SystemExit(7)']))
            self.assertFalse(c.run('missing', [str(Path(tmp)/'absent-executable')]))
            c.skip('phone', 'not connected')
            self.assertEqual(c.report(), 1)
            r = json.loads((Path(tmp)/'report.json').read_text())
            self.assertEqual([x['status'] for x in r['results']], ['passed', 'failed', 'failed', 'not_run'])
            self.assertEqual(r['results'][1]['exit_code'], 7)
            self.assertEqual(r['physical_device_acceptance'], 'not_run')
    def test_skips_do_not_claim_pass(self):
        with tempfile.TemporaryDirectory() as tmp:
            c = mod.Checks(Path(tmp))
            c.skip('desktop', 'not requested')
            self.assertEqual(c.report(), 0)
            self.assertEqual(c.results[0]['status'], 'not_run')

if __name__ == '__main__':
    unittest.main()
