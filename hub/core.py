"""Local Hub catalog and actions, shared by CLI and future graphical views."""
from pathlib import Path

# Reuse the existing package manager; no duplicate installer or Worlds dependency.
from scripts import package_app as packages
from . import preferences, shortcuts, distribution, licences, sdk_install

DIVISIONS = (
    ('hub', 'Eleeveon Hub'),
    ('applications', 'Eleeveon Applications'),
    ('studio', 'Eleeveon Studio'),
    ('engine', 'Eleeveon Engine'),
)

STATUS = {'available': 'Available', 'installed_version': 'Installed version',
          'different_version': 'Different version', 'incompatible': 'Incompatible'}


def visible_rows(snapshot, division, search):
    rows = []
    term = search.strip().casefold()
    for kind in ('installed', 'available'):
        for item in snapshot[kind]:
            if division != 'hub' and item['division'] != division:
                continue
            metadata = item.get('metadata', {})
            searchable = ' '.join([*(str(item[k]) for k in ('name', 'id', 'version', 'platform', 'architecture')), metadata.get('category', ''), metadata.get('description', ''), *metadata.get('tags', [])])
            if term and term not in searchable.casefold():
                continue
            label = ('Installed' if item['compatible'] else 'Installed / incompatible') if kind == 'installed' else STATUS[item['status']]
            rows.append(dict(item, kind=kind, label=label))
    return rows


class Hub:
    def __init__(self, root=None, catalogs=()):
        self.root = Path(root or packages.default_root()).expanduser().absolute()
        self.preference_error = None
        try: self.saved_catalogs = preferences.load(self.root)
        except (ValueError, OSError) as exc:
            self.saved_catalogs = (); self.preference_error = str(exc)
        self.session_catalogs = preferences.normalize(catalogs)
        self.catalogs = preferences.normalize((*self.saved_catalogs, *self.session_catalogs))

    def set_catalogs(self, paths):
        self.saved_catalogs = preferences.save(self.root, paths)
        self.preference_error = None
        self.catalogs = preferences.normalize((*self.saved_catalogs, *self.session_catalogs))
        return self.saved_catalogs

    def add_catalog(self, path):
        return self.set_catalogs((*self.saved_catalogs, path))

    def remove_catalog(self, path):
        remove = preferences.normalize([path])[0]
        result = self.set_catalogs(p for p in self.saved_catalogs if p != remove)
        self.session_catalogs = tuple(p for p in self.session_catalogs if p != remove)
        self.catalogs = preferences.normalize((*result, *self.session_catalogs))
        return result

    def create_shortcuts(self, app_id):
        packages.require(self.root == packages.default_root().absolute(), "Shortcuts are available for the default managed library only")
        return shortcuts.application(self.root, app_id)

    def remove_shortcuts(self, app_id):
        packages.require(self.root == packages.default_root().absolute(), "Shortcuts are available for the default managed library only")
        return shortcuts.change(app_id, 'remove')

    @staticmethod
    def _summary(m):
        result = {k: m[k] for k in ('id', 'name', 'version', 'division', 'platform', 'architecture')}
        if 'metadata' in m: result['metadata'] = m['metadata']
        return result

    def snapshot(self):
        """Read metadata only; verify payloads before explicit installation/launch."""
        installed, available, errors = [], [], []
        if self.preference_error: errors.append({'path': str(preferences.location(self.root)), 'error': self.preference_error})
        def scan(directory, is_installed):
            if packages.linked(directory):
                errors.append({'path': str(directory), 'error': 'Linked catalog root'}); return
            if not directory.exists():
                if not is_installed:
                    errors.append({'path': str(directory), 'error': 'Catalog does not exist'})
                return
            try:
                # A catalog can be a sealed package itself, or a directory of packages.
                candidates = [directory] if not is_installed and (directory/packages.MANIFEST).is_file() else sorted(directory.iterdir())
            except OSError as exc:
                errors.append({'path': str(directory), 'error': str(exc)}); return
            for p in candidates:
                if p.name.startswith('.') or p.name.endswith('.previous') or packages.linked(p) or not p.is_dir():
                    continue
                if not (p/packages.MANIFEST).is_file(): continue
                try:
                    m = packages.read(p)
                    if is_installed and p.name != m['id']:
                        raise ValueError('Installed manifest ID mismatch')
                    row = self._summary(m)
                    row.update(path=str(p), compatible=(m['platform'],m['architecture']) == packages.host())
                    (installed if is_installed else available).append(row)
                except (ValueError, OSError, KeyError, TypeError) as exc:
                    errors.append({'path': str(p), 'error': str(exc)})
        scan(self.root, True)
        try:
            # Expose latest independent SDK in the GUI; all versions remain available via SDK CLI.
            sdks=sdk_install.installed(self.root)
            if sdks:
                installed=[r for r in installed if r['id']!='eleeveon.engine']
                installed.append(sdks[0])
        except (ValueError,OSError,TypeError,KeyError) as exc:
            errors.append({'path':'.engine-sdks','error':str(exc)})
        for c in self.catalogs: scan(c, False)
        by_id = {m['id']: m for m in installed}
        seen = set(); unique = []
        for m in available:
            key = (m['id'], m['version'], m['path'])
            if key in seen: continue
            seen.add(key)
            old = by_id.get(m['id'])
            # Versions are opaque; do not claim a different version is newer.
            m['status'] = 'incompatible' if not m['compatible'] else ('available' if not old else 'installed_version' if old['version'] == m['version'] else 'different_version')
            unique.append(m)
        try: web = distribution.load(self.root)
        except (ValueError, OSError, TypeError) as exc:
            errors.append({'path': '.hub-distribution.json', 'error': str(exc)}); web = {'source':None,'releases':[],'saved':[]}
        if web.get('warning'): errors.append({'path':'official signed catalog','error':web['warning']})
        return {'products':list(distribution.BUILTIN), 'publisher':web, 'schema': 1, 'root': str(self.root), 'divisions': [{'id': k, 'name': n} for k,n in DIVISIONS], 'installed': installed, 'available': unique, 'errors': errors}

    def install(self, source):
        source = Path(source).expanduser().absolute()
        if licences.key():
            licences.Store(self.root).require(packages.read(source)["id"])
        return packages.install(source, self.root)

    def verify(self, app_id):
        target = packages.app_dir(self.root, app_id)
        m = packages.read(target, verify=True)
        packages.require(m['id'] == app_id, 'Installed manifest ID mismatch')
        return self._summary(m)

    def launch(self, app_id, args=()):
        licences.Store(self.root).require(app_id)
        return packages.launch(self.root, app_id, list(args))

    def uninstall(self, app_id):
        return packages.uninstall(self.root, app_id)
