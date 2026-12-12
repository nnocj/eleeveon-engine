#!/usr/bin/env python3
"""Install the Hub Python desktop application on Windows; no administrator needed."""
import argparse
from pathlib import Path
import shutil
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
from scripts import package_app as packages
from hub import shortcuts
from hub.core import Hub

APP = 'eleeveon.hub'
PAYLOAD = ('hub/__init__.py','hub/__main__.py','hub/core.py','hub/gui.py','hub/preferences.py','hub/shortcuts.py','hub/presentation.py','hub/distribution.py','hub/update.py','hub/update_trust.json','hub/accounts.py','hub/licences.py','eleeveon_ui/assets/licence-config.json','eleeveon_ui/assets/accounts-config.json',
           'eleeveon_ui/__init__.py','eleeveon_ui/theme.py','eleeveon_ui/window.py','eleeveon_ui/assets/parent-logo.ico','eleeveon_ui/assets/worlds-icon.ico','eleeveon_ui/assets/parent-logo.png','eleeveon_ui/assets/schools-icon.png','eleeveon_ui/assets/worlds-icon.png','eleeveon_ui/assets/discover-worlds.jpg',
           'hub/README.md','scripts/package_app.py','scripts/dev_tools.py','scripts/windows_desktop.ps1','open-eleeveon-hub.cmd')


def stage(source, dest):
    for name in PAYLOAD:
        rel = packages.safe_path(name)
        src = packages.no_links(source, rel)
        target = dest / name; target.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(src, target)
    return packages.seal(dest, APP, 'Eleeveon Hub', '0.1.2', 'hub', 'open-eleeveon-hub.cmd', *packages.host())


def install(source, tools_root, pythonw):
    packages.require(Path(pythonw).is_file(), 'Python GUI executable is missing')
    with tempfile.TemporaryDirectory(prefix='eleeveon-hub-') as tmp:
        path=Path(tmp); stage(source,path)
        target=packages.install(path,tools_root)
    shortcuts.change(APP,'create',Path(pythonw).resolve(),target.resolve(),'Eleeveon Hub','-B -m hub',icon=target/'eleeveon_ui/assets/parent-logo.ico')
    return target


def main(argv=None):
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('action',choices=['install','uninstall']); p.add_argument('--yes',action='store_true')
    p.add_argument('--catalog',type=Path,help='Optional trusted local catalog to remember after install')
    args=p.parse_args(argv)
    try:
        if not shortcuts.supported(): raise ValueError('This installer is Windows-only; run python3 -m hub on Linux/macOS')
        root=packages.default_root().parent/'Tools'
        if args.action=='install':
            import tkinter
            dest=install(ROOT,root,Path(sys.executable).with_name('pythonw.exe'))
            if args.catalog: Hub().add_catalog(args.catalog)
            print('Hub installed:',dest)
            print('Open Eleeveon > eleeveon.hub in the Start menu or Desktop folder.')
        else:
            if not args.yes: raise ValueError('Close Hub and pass --yes to confirm removal')
            target=packages.app_dir(root,APP)
            if (target/packages.MANIFEST).exists(): packages.uninstall(root,APP)
            shortcuts.change(APP,'remove')
            print('Hub removed; managed applications and catalog settings retained.')
    except (ValueError,OSError,ImportError,KeyError,TypeError) as exc:
        print('Hub installer:',exc,file=sys.stderr); return 1
    return 0

if __name__=='__main__': sys.exit(main())
