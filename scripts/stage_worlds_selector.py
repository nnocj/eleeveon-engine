#!/usr/bin/env python3
"""Stage the desktop selector and metadata, never copy inactive universe assets."""
import argparse
from pathlib import Path
import shutil
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
from applications.worlds.selector import core
from scripts import package_app as packages

PAYLOAD = tuple('applications/worlds/selector/' + name for name in ('__init__.py','__main__.py','core.py','content.py','gui.py','README.md')) + ('scripts/package_app.py', 'applications/worlds/selector_entry.py')
PAYLOAD += ('eleeveon_ui/__init__.py','eleeveon_ui/theme.py','eleeveon_ui/window.py','eleeveon_ui/assets/worlds-icon.png','eleeveon_ui/assets/worlds-icon.ico')


# Approved application identity payload
PAYLOAD = tuple(dict.fromkeys((*PAYLOAD, *('eleeveon_ui/branding.py', 'eleeveon_ui/assets/brand-parent-light.svg', 'eleeveon_ui/assets/brand-parent-light.ico', 'eleeveon_ui/assets/brand-parent-light-32.png', 'eleeveon_ui/assets/brand-parent-light-52.png', 'eleeveon_ui/assets/brand-parent-light-256.png', 'eleeveon_ui/assets/brand-parent-dark.svg', 'eleeveon_ui/assets/brand-parent-dark.ico', 'eleeveon_ui/assets/brand-parent-dark-32.png', 'eleeveon_ui/assets/brand-parent-dark-52.png', 'eleeveon_ui/assets/brand-parent-dark-256.png', 'eleeveon_ui/assets/worlds-product.ico', 'eleeveon_ui/assets/worlds-product.png', 'eleeveon_ui/assets/brand-worlds-light.svg', 'eleeveon_ui/assets/brand-worlds-light.ico', 'eleeveon_ui/assets/brand-worlds-light-32.png', 'eleeveon_ui/assets/brand-worlds-light-52.png', 'eleeveon_ui/assets/brand-worlds-light-256.png', 'eleeveon_ui/assets/brand-worlds-dark.svg', 'eleeveon_ui/assets/brand-worlds-dark.ico', 'eleeveon_ui/assets/brand-worlds-dark-32.png', 'eleeveon_ui/assets/brand-worlds-dark-52.png', 'eleeveon_ui/assets/brand-worlds-dark-256.png'))))

def stage(source, dest):
    packages.require(dest.is_dir() and not packages.linked(dest), 'Missing or linked release stage')
    catalog = source/'applications/worlds/universes'
    entries, warnings = core.discover(catalog)
    packages.require(not warnings and any(u.id == 'zevotu' for u in entries), 'Invalid universe catalog: '+ '; '.join(warnings))
    for name in (*PAYLOAD, *('applications/worlds/universes/'+u.id+'/universe.json' for u in entries)):
        rel = packages.safe_path(name)
        origin = packages.no_links(source, rel)
        # Keep the runtime catalog at the same location as existing Zevotu data.
        target_name = name.removeprefix('applications/worlds/') if '/universes/' in name else name
        target = packages.no_links(dest, packages.safe_path(target_name))
        target.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(origin, target)
    return entries


def main():
    p = argparse.ArgumentParser(description=__doc__); p.add_argument('stage',type=Path)
    a=p.parse_args()
    try:
        entries=stage(ROOT,a.stage)
        print(f'Staged desktop selector and {len(entries)} universe manifests')
    except (ValueError,OSError) as exc:
        print(f'Worlds staging failed: {exc}',file=sys.stderr); return 1
    return 0

if __name__=='__main__': sys.exit(main())
