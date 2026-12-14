"""Create a local, independently installable Studio package for Eleeveon Hub."""
import argparse
from pathlib import Path
import shutil
import sys
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT))
from scripts import package_app as p
PAYLOAD=tuple('studio/'+name for name in ('__init__.py','__main__.py','core.py','gui.py','entry.py','scene.py','scene_gui.py','terrain.py','terrain_gui.py','assets.py','assets_gui.py','model_import.py','preview.py','build.py','publish.py','runtime/CMakeLists.txt','runtime/main.cpp','README.md'))+('cmake/DesktopRaylib.cmake','scripts/package_app.py','scripts/dev_tools.py','scripts/windows_runtime.py','scripts/create_application.py','sdk/templates/application/CMakeLists.txt','sdk/templates/application/main.cpp')
PAYLOAD += ('eleeveon_ui/__init__.py','eleeveon_ui/theme.py','eleeveon_ui/window.py','eleeveon_ui/assets/parent-logo.png','eleeveon_ui/assets/parent-logo.ico')

# Approved application identity payload
PAYLOAD = tuple(dict.fromkeys((*PAYLOAD, *('eleeveon_ui/branding.py', 'eleeveon_ui/assets/brand-parent-light.svg', 'eleeveon_ui/assets/brand-parent-light.ico', 'eleeveon_ui/assets/brand-parent-light-32.png', 'eleeveon_ui/assets/brand-parent-light-52.png', 'eleeveon_ui/assets/brand-parent-light-256.png', 'eleeveon_ui/assets/brand-parent-dark.svg', 'eleeveon_ui/assets/brand-parent-dark.ico', 'eleeveon_ui/assets/brand-parent-dark-32.png', 'eleeveon_ui/assets/brand-parent-dark-52.png', 'eleeveon_ui/assets/brand-parent-dark-256.png', 'eleeveon_ui/assets/studio-product.ico', 'eleeveon_ui/assets/studio-product.png', 'eleeveon_ui/assets/brand-studio-light.svg', 'eleeveon_ui/assets/brand-studio-light.ico', 'eleeveon_ui/assets/brand-studio-light-32.png', 'eleeveon_ui/assets/brand-studio-light-52.png', 'eleeveon_ui/assets/brand-studio-light-256.png', 'eleeveon_ui/assets/brand-studio-dark.svg', 'eleeveon_ui/assets/brand-studio-dark.ico', 'eleeveon_ui/assets/brand-studio-dark-32.png', 'eleeveon_ui/assets/brand-studio-dark-52.png', 'eleeveon_ui/assets/brand-studio-dark-256.png'))))

def stage(dest,source=ROOT):
    dest=Path(dest); dest.mkdir(parents=False,exist_ok=False)
    try:
        for name in PAYLOAD:
            rel=p.safe_path(name); origin=p.no_links(source,rel); target=dest/rel
            target.parent.mkdir(parents=True,exist_ok=True); shutil.copy2(origin,target)
        return p.seal(dest,'eleeveon.studio','Eleeveon Studio','0.1.0','studio','studio/entry.py',*p.host(),metadata={'category':'Development','description':'Independent application project workspace','tags':['sdk','creation']},runtime='python')
    except BaseException:
        shutil.rmtree(dest); raise

def main():
    parser=argparse.ArgumentParser(description=__doc__); parser.add_argument('destination',type=Path); a=parser.parse_args()
    try: stage(a.destination); print(a.destination); return 0
    except (OSError,ValueError) as exc: print('Studio packaging:',exc,file=sys.stderr); return 1
if __name__=='__main__': sys.exit(main())
