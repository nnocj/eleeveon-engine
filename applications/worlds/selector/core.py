"""Read universe metadata separately from Hub's application catalog.

Only the existing Zevotu executable has a launch adapter in this phase.
Manifest metadata never supplies executable paths or commands.
"""
from dataclasses import dataclass
import json
from pathlib import Path
import re
import subprocess
import sys

@dataclass(frozen=True)
class Universe:
    id: str
    name: str
    system: str
    planets: int
    entry: str
    status: str


def discover(directory):
    directory = Path(directory)
    entries, warnings = [], []
    if not directory.is_dir():
        return entries, [f'Universe directory not found: {directory}']
    for folder in sorted(directory.iterdir()):
        manifest = folder / 'universe.json'
        if not manifest.is_file():
            continue
        try:
            if folder.is_symlink() or manifest.is_symlink():
                raise ValueError('Linked manifests are not supported')
            if manifest.stat().st_size > 65536:
                raise ValueError('Manifest exceeds 64 KiB')
            data = json.loads(manifest.read_text(encoding='utf-8-sig'))
            if not isinstance(data, dict) or type(data.get('schemaVersion')) is not int or data['schemaVersion'] != 1:
                raise ValueError('Unsupported manifest schema')
            ident = data.get('id')
            if not isinstance(ident, str) or not re.fullmatch(r'[a-z][a-z0-9-]{0,63}', ident) or ident != folder.name:
                raise ValueError('Universe ID must match its directory')
            for key in ('name', 'systemName', 'entryPlanet', 'status'):
                if not isinstance(data.get(key), str) or not data[key].strip() or len(data[key]) > 120 or any(ord(c) < 32 for c in data[key]):
                    raise ValueError(f'Invalid {key}')
            count = data.get('planetCount')
            if type(count) is not int or not 1 <= count <= 1000000:
                raise ValueError('Invalid planet count')
            entries.append(Universe(ident, data['name'], data['systemName'], count, data['entryPlanet'], data['status']))
        except (OSError, ValueError, UnicodeError) as exc:
            warnings.append(f'{folder.name}: {exc}')
    return sorted(entries, key=lambda u: (u.id != 'zevotu', u.name.casefold(), u.id)), warnings


def executable(runtime):
    return Path(runtime).resolve() / ('eleeveon-worlds.exe' if sys.platform == 'win32' else 'eleeveon-worlds')


def readiness(universe, runtime):
    if universe.status == 'planned-not-playable':
        return 'Planned', 'This universe is not playable yet.'
    if universe.id != 'zevotu' or universe.status != 'legacy-playable':
        return 'Not supported yet', 'No compatible launch adapter is registered.'
    exe = executable(runtime)
    if not exe.is_file():
        return 'Build required', 'Build Zevotu first or select its existing runtime folder.'
    from . import content
    work = exe.parent
    try:
        if content.split_layout(runtime):
            work = content.location(runtime, universe.id)
            if not (work / content.MANIFEST).is_file():
                return 'Content not installed', 'Install a trusted local Zevotu content package.'
            from scripts import package_app as packages
            m=content.read(work)
            if m['id'] != universe.id: raise ValueError('Content ID mismatch')
            if m['runtimeVersion'] != packages.read(Path(runtime))['version']:
                return 'Incompatible content', 'Install content matching this Worlds runtime version.'
    except (ValueError, OSError, TypeError, KeyError) as exc:
        return 'Invalid content', str(exc)
    for file in ('assets/ui/cover.jpg', 'configurations/profiles/zevotu.cfg', 'configurations/profiles/base.cfg', 'universes/zevotu/configuration/catalog.cfg'):
        if not (work / file).is_file():
            return 'Incomplete runtime', f'Missing runtime file: {file}'
    return 'Ready to play', 'Launch the existing Raylib game. Saved progress stays in its runtime folder.'


def launch(universe, runtime):
    status, reason = readiness(universe, runtime)
    if status != 'Ready to play':
        raise ValueError(reason)
    exe = executable(runtime)
    from . import content
    work=exe.parent
    if content.split_layout(runtime):
        work=content.location(runtime, universe.id)
        m=content.read(work,True)
        if m['id'] != universe.id: raise ValueError('Content ID mismatch')
        if m['runtimeVersion'] != verify_managed(runtime)['version']: raise ValueError('Content requires a different Worlds runtime version')
    return subprocess.Popen([str(exe)], cwd=str(work.resolve()), shell=False)


def verify_managed(runtime):
    """Validate the installed application before launching its bundled game."""
    from scripts import package_app as packages
    runtime = Path(runtime)
    m = packages.read(runtime, verify=True)
    packages.require(m['id'] == 'eleeveon.worlds' and (m['platform'], m['architecture']) == packages.host(), 'Incompatible Worlds package')
    packages.require(m.get('runtime') == 'python' and m['entrypoint'] == 'applications/worlds/selector_entry.py', 'Not a managed Worlds selector package')
    required = (executable(runtime).name, 'universes/zevotu/universe.json', 'assets/ui/cover.jpg', 'configurations/profiles/zevotu.cfg', 'configurations/profiles/base.cfg', 'universes/zevotu/configuration/catalog.cfg')
    from . import content
    if content.split_layout(runtime):
        required=(executable(runtime).name, 'universes/zevotu/universe.json', content.SPLIT)
    packages.require(all(name in m['files'] for name in required), 'Worlds package is missing managed game files')
    return m
