"""Local release gate: no deployment, key generation or publication."""
from pathlib import Path
import subprocess,sys
ROOT=Path(__file__).resolve().parents[1]
def run(args,cwd=ROOT):
    print("Running:", " ".join(args),flush=True)
    subprocess.run(args,cwd=cwd,check=True)
def main():
    for test in ("test_phase_g_package.py","test_phase_i_distribution.py","test_phase_j_account_cli.py","test_phase_k_profile.py","test_phase_k_installer.py"):
        run([sys.executable,str(ROOT/"tests"/test)])
    run(["node","--test","tests/phase_h_catalog.test.cjs"])
    run(["node","--test","test/web-accounts.test.cjs","test/phase-j-library.test.cjs","test/phase-k-profile.test.cjs"],ROOT/"services")
    print("Local checks passed; production acceptance remains separate.")
if __name__=="__main__":main()
