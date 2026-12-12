"""Stage a portable Hub setup ZIP and a sealed Hub update ZIP.
Run on the intended desktop target; no signing key is embedded.
"""
import argparse, shutil, sys, tempfile, zipfile
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]; sys.path.insert(0,str(ROOT))
from scripts import install_hub, package_app as p


def zip_directory(root,dest):
    with zipfile.ZipFile(dest,'x',compression=zipfile.ZIP_DEFLATED) as z:
        for file in sorted(root.rglob('*')):
            if file.is_file(): z.write(file,file.relative_to(root).as_posix())


def build(output,source=ROOT):
    output=Path(output); output.mkdir(parents=True,exist_ok=True)
    setup=output/'EleeveonHub-setup.zip'; update=output/'EleeveonHub-update.zip'
    p.require(not setup.exists() and not update.exists(),'Release output already exists; use a new directory')
    with tempfile.TemporaryDirectory(prefix='hub-release-') as tmp:
        payload=Path(tmp)/'payload'; payload.mkdir(); install_hub.stage(source,payload)
        zip_directory(payload,update)
        (payload/p.MANIFEST).unlink()
        for name in ('Install-EleeveonHub.cmd','Uninstall-EleeveonHub.cmd','scripts/install_hub.py'):
            target=payload/name; target.parent.mkdir(exist_ok=True); shutil.copy2(source/name,target)
        # Bootstrap can download the existing checksum-pinned runtime on a clean Windows PC.
        zip_directory(payload,setup)
    return setup,update

if __name__=='__main__':
    ap=argparse.ArgumentParser(description=__doc__); ap.add_argument('output',type=Path); a=ap.parse_args()
    try:
        if sys.platform!='win32': raise ValueError('Build Windows distribution on Windows; host identity is sealed into the package')
        for f in build(a.output): print(f)
    except (OSError,ValueError) as exc: print(exc,file=sys.stderr); sys.exit(1)
