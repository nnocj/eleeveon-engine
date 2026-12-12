"""Install Studio into the managed application library with desktop shortcuts."""
import sys, tempfile
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]; sys.path.insert(0,str(ROOT))
from scripts import stage_studio, package_app as p
from hub import shortcuts

def install(root=None, source=ROOT, create_shortcuts=True):
    root=root or p.default_root()
    with tempfile.TemporaryDirectory(prefix='eleeveon-studio-') as tmp:
        stage=Path(tmp)/'studio'; stage_studio.stage(stage,source); target=p.install(stage,root)
    if create_shortcuts: shortcuts.application(root,'eleeveon.studio')
    return target

def main():
    try:
        if not shortcuts.supported(): raise ValueError('Windows installer only; use Hub on other systems')
        import tkinter
        print('Studio installed:',install()); return 0
    except (OSError,ValueError,ImportError) as exc: print('Studio setup:',exc,file=sys.stderr); return 1
if __name__=='__main__': sys.exit(main())
