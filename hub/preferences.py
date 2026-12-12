"""Local catalog preferences, isolated by managed library."""
import json
import os
from pathlib import Path
import tempfile
from scripts import package_app as packages


def location(root):
    return Path(root) / '.hub-catalogs.json'


def normalize(paths):
    result = []
    seen = set()
    for p in paths:
        path = Path(p).expanduser().absolute()
        key = os.path.normcase(os.path.normpath(str(path)))
        if key not in seen:
            seen.add(key); result.append(path)
    return tuple(result)


def load(root):
    p = location(root)
    if packages.linked(root) or packages.linked(p):
        raise ValueError('Linked Hub preferences path')
    if not p.exists(): return ()
    data = json.loads(p.read_text(encoding='utf-8'))
    if not isinstance(data, dict) or data.get('schema') != 1 or not isinstance(data.get('catalogs'), list) or not all(isinstance(x, str) and x and Path(x).is_absolute() for x in data['catalogs']):
        raise ValueError('Invalid Hub catalog preferences: '+str(p))
    return normalize(data['catalogs'])


def save(root, paths):
    root = Path(root); p = location(root)
    if packages.linked(root) or packages.linked(p): raise ValueError('Linked Hub preferences path')
    paths = normalize(paths)
    root.mkdir(parents=True, exist_ok=True)
    fd, temp = tempfile.mkstemp(prefix='.hub-catalogs-', dir=root)
    try:
        with os.fdopen(fd, 'w', encoding='utf-8') as stream:
            json.dump({'schema':1, 'catalogs':list(map(str, paths))}, stream, indent=2)
            stream.write('\n'); stream.flush(); os.fsync(stream.fileno())
        os.replace(temp, p)
    finally:
        if os.path.exists(temp): os.unlink(temp)
    return paths
