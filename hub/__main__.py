"""Eleeveon Hub local desktop command-line application."""
import argparse
import json
from pathlib import Path
import sys
from .core import Hub
from . import distribution, sdk_install, licences, account_cli


def main(argv=None):
    p = argparse.ArgumentParser(prog='Eleeveon Hub', description=__doc__)
    p.add_argument('--root', type=Path, help='Managed application directory')
    p.add_argument('--catalog', type=Path, action='append', default=[], help='Local sealed package or directory of packages (repeatable)')
    sub = p.add_subparsers(dest='command')
    sub.add_parser('gui', help='Open the graphical desktop Hub (default)')
    status = sub.add_parser('status', help='Discover installed and available applications')
    status.add_argument('--json', action='store_true')
    sub.add_parser('install', help='Install or replace with an explicitly selected trusted package').add_argument('package', type=Path)
    sub.add_parser('verify', help='Check installed payload checksums').add_argument('id')
    launch = sub.add_parser('launch', help='Verify and launch installed application')
    launch.add_argument('id'); launch.add_argument('args', nargs=argparse.REMAINDER)
    remove = sub.add_parser('uninstall', help='Remove managed files; keep user data')
    remove.add_argument('id'); remove.add_argument('--yes', action='store_true', required=True)
    catalog = sub.add_parser('catalog', help='Manage saved local catalogs')
    catalog.add_argument('action', choices=['list','add','remove'])
    catalog.add_argument('path', type=Path, nargs='?')
    links = sub.add_parser('shortcuts', help='Manage Windows shortcuts')
    links.add_argument('action', choices=['create','remove']); links.add_argument('id')
    sub.add_parser('sync-official', help='Fetch and verify the pinned publisher catalog')
    sdk=sub.add_parser('sdk', help='List or verify independent installed SDKs')
    sdk.add_argument('action',choices=['list','verify']); sdk.add_argument('version',nargs='?')
    acct=sub.add_parser('account',help='Manage central account preview licences and devices')
    ac=acct.add_subparsers(dest='action',required=True)
    ac.add_parser('list',help='Sign in and list registered devices')
    ac.add_parser('activate',help='Acquire or renew an eligible preview licence').add_argument('product')
    rev=ac.add_parser('revoke',help='Revoke a registered installation'); rev.add_argument('installation'); rev.add_argument('--yes',action='store_true',required=True)
    ac.add_parser('sign-out',help='Clear local offline licence state').add_argument('--yes',action='store_true',required=True)
    a = p.parse_args(argv)
    try:
        catalogs = a.catalog
        if a.command in (None, 'gui') and not catalogs:
            release = Path(__file__).resolve().parents[1] / 'release'
            if release.is_dir(): catalogs = [release]
        hub = Hub(a.root, catalogs)
        if a.command in (None, 'gui'):
            try:
                from .gui import run
                import tkinter
            except ImportError:
                print('Hub GUI requires Python Tkinter; use status for the CLI.', file=sys.stderr); return 1
            try: return run(hub)
            except tkinter.TclError as exc:
                print('Unable to open Hub window:', exc, file=sys.stderr); return 1
        elif a.command == 'status':
            view = hub.snapshot()
            if a.json: print(json.dumps(view, indent=2))
            else:
                print('ELEEVEON HUB — local developer preview')
                print('Managed location:', view['root'])
                for division in view['divisions']:
                    print('\n'+division['name'])
                    entries = [r for r in view['installed'] if r['division']==division['id']]
                    candidates = [r for r in view['available'] if r['division']==division['id']]
                    for r in entries: print(f"  Installed: {r['name']} {r['version']} ({r['id']})" + ('' if r['compatible'] else ' [incompatible]'))
                    for r in candidates: print(f"  {r['status']}: {r['name']} {r['version']} — {r['path']}")
                    if not entries and not candidates: print('  No local packages')
                for e in view['errors']: print(f"Catalog warning: {e['path']}: {e['error']}", file=sys.stderr)
        elif a.command == 'account':
            account_cli.run(hub.root,a.action,getattr(a,'product',getattr(a,'installation',None)),getattr(a,'yes',False))
        elif a.command == 'sync-official':
            print('Verified releases:',distribution.sync(hub.root))
        elif a.command == 'sdk':
            if a.action=='list': print(json.dumps(sdk_install.installed(hub.root),indent=2))
            elif a.version: print(json.dumps(sdk_install.verify_version(hub.root,a.version),indent=2))
            else: raise ValueError('SDK version is required')
        elif a.command == 'catalog':
            if a.action != 'list' and a.path is None: raise ValueError('Catalog path is required')
            if a.action == 'add': hub.add_catalog(a.path)
            elif a.action == 'remove': hub.remove_catalog(a.path)
            elif hub.preference_error: raise ValueError(hub.preference_error)
            print(json.dumps(list(map(str, hub.saved_catalogs)), indent=2))
        elif a.command == 'shortcuts':
            (hub.create_shortcuts if a.action == 'create' else hub.remove_shortcuts)(a.id)
            print('Shortcuts '+('created' if a.action == 'create' else 'removed'))
        elif a.command == 'install': print('Installed:', hub.install(a.package))
        elif a.command == 'verify': print(json.dumps(hub.verify(a.id), indent=2))
        elif a.command == 'launch': return hub.launch(a.id, a.args)
        elif a.command == 'uninstall': print('Managed files removed; user data retained:', hub.uninstall(a.id))
    except (ValueError, OSError, KeyError, TypeError) as exc:
        print('Hub error:', exc, file=sys.stderr); return 1
    return 0

if __name__ == '__main__': sys.exit(main())
