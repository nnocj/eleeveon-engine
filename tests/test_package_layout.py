"""Check the transitional source package contract, without claiming runtime universe loading."""
import json
from pathlib import Path
root = Path(__file__).resolve().parents[1]
zevotu = root / 'applications/worlds/universes/zevotu'
earth = root / 'applications/worlds/universes/earth'
for folder in (zevotu, earth):
    manifest = json.loads((folder / 'universe.json').read_text(encoding='utf-8'))
    assert manifest['schemaVersion'] == 1 and manifest['id'] == folder.name
assert json.loads((zevotu / 'universe.json').read_text())['planetCount'] == 15
assert json.loads((earth / 'universe.json').read_text())['status'] == 'planned-not-playable'
shared = root / 'shared/assets'
local = zevotu / 'assets'
paths = lambda folder: {p.relative_to(folder).as_posix() for p in folder.rglob('*') if p.is_file()}
assert not paths(shared) & paths(local), 'Conflicting shared and universe assets'
assert (local / 'world/atlas/roads.csv').is_file()
assert (shared / 'audio/ambient_loop.wav').is_file()
assert not (root / 'assets').exists(), 'Generated compatibility assets belong in build or release'
print('PASS: manifests, independent source asset paths and zero asset collisions')
