"""Trusted local, independently installed universe data for the Worlds runtime.

No manifest can provide an executable or command. Runtime adapters remain in core.
"""
import json
from pathlib import Path, PurePosixPath
import re
import shutil
import tempfile
from scripts import package_app as p

MANIFEST = 'universe-content.json'
SPLIT = 'worlds-content-layout.json'
ID = re.compile(r'[a-z][a-z0-9-]{0,63}')


def ident(value):
    p.require(isinstance(value, str) and ID.fullmatch(value), 'Invalid universe ID')
    return value


def allowed(path, uid):
    return (not p.mutable(path) and (str(path).startswith('assets/') or
            str(path) in ('configurations/profiles/base.cfg', f'configurations/profiles/{uid}.cfg', f'universes/{uid}/universe.json') or
            str(path).startswith(f'universes/{uid}/configuration/')))


def validate(m):
    p.require(isinstance(m, dict) and type(m.get('schemaVersion')) is int and m['schemaVersion']==1 and m.get('kind')=='worlds-universe-content', 'Unsupported content schema')
    uid=ident(m.get('id'))
    for key in ('version','runtimeVersion'):
        value=m.get(key)
        p.require(isinstance(value,str) and 0<len(value)<=80 and value.strip() and not any(ord(c)<32 for c in value), 'Invalid '+key)
    files=m.get('files'); p.require(isinstance(files, dict) and files, 'Missing content payload')
    seen=set()
    for name, sha in files.items():
        rel=p.safe_path(name)
        p.require(allowed(rel, uid) and name.casefold() not in seen, 'Invalid or colliding content path: '+name)
        p.require(isinstance(sha,str) and p.HEX.fullmatch(sha), 'Invalid content checksum: '+name)
        seen.add(name.casefold())
    for name in files:
        p.require(not any(str(parent).casefold() in seen for parent in PurePosixPath(name).parents), 'Content file/directory collision')
    p.require(f'universes/{uid}/universe.json' in files, 'Missing universe metadata')
    return m


def read(root, verify=False):
    root=Path(root)
    m=validate(json.loads(p.no_links(root,PurePosixPath(MANIFEST)).read_text(encoding='utf-8')))
    if verify:
        for name,sha in m['files'].items():
            file=p.no_links(root,p.safe_path(name))
            p.require(file.is_file() and p.digest(file)==sha, 'Missing or modified content: '+name)
        from .core import discover
        entries,warnings=discover(root/'universes')
        p.require(not warnings and len(entries)==1 and entries[0].id==m['id'], 'Invalid universe metadata')
        if m['id']=='zevotu':
            p.require(all(name in m['files'] for name in ('assets/ui/cover.jpg','configurations/profiles/base.cfg','configurations/profiles/zevotu.cfg','universes/zevotu/configuration/catalog.cfg')), 'Incomplete Zevotu content')
    return m


def write(root,m):
    p.no_links(root,PurePosixPath(MANIFEST)).write_text(json.dumps(m,indent=2,sort_keys=True)+'\n',encoding='utf-8')


def seal(root, uid, version, runtime_version=None):
    root=Path(root); ident(uid)
    p.require(root.is_dir() and not p.linked(root), 'Missing content stage')
    files={}
    for file in sorted(root.rglob('*')):
        rel=p.safe_path(file.relative_to(root).as_posix()); p.no_links(root,rel)
        if file.is_file() and str(rel)!=MANIFEST:
            p.require(allowed(rel,uid), 'Unexpected content file: '+str(rel))
            files[str(rel)]=p.digest(file)
    m=validate(dict(schemaVersion=1,kind='worlds-universe-content',id=uid,version=version,runtimeVersion=version if runtime_version is None else runtime_version,files=files))
    write(root,m); return read(root,True)


def library(runtime):
    return p.no_links(Path(runtime), PurePosixPath('user-data/universe-content'))


def location(runtime, uid):
    return p.no_links(library(runtime),PurePosixPath(ident(uid)))


def split_layout(runtime):
    marker=p.no_links(Path(runtime),PurePosixPath(SPLIT))
    if not marker.exists(): return False
    p.require(json.loads(marker.read_text(encoding='utf-8'))=={'schemaVersion':1,'layout':'independent-content'}, 'Invalid Worlds content layout')
    return True


def install(source,runtime,expected_id=None):
    source=Path(source); m=read(source,True); uid=m['id']
    p.require(expected_id is None or uid==expected_id, 'Package does not match selected universe')
    p.require(split_layout(runtime),'Independent content requires a split Worlds runtime')
    from .core import verify_managed
    p.require(m['runtimeVersion']==verify_managed(runtime)['version'], 'Content requires a different Worlds runtime version')
    root=library(runtime); root.mkdir(parents=True,exist_ok=True); dest=location(runtime,uid)
    backup=p.no_links(root,PurePosixPath('.'+uid+'.previous'))
    p.require(not backup.exists(), 'Previous update backup exists; recover manually: '+str(backup))
    p.require(not dest.exists() or dest.is_dir(), 'Invalid content directory')
    old=read(dest) if (dest/MANIFEST).exists() else None
    p.require(old is None or old['id']==uid,'Installed content ID mismatch')
    oldfiles=old['files'] if old else {}
    oldcase={name.casefold():name for name in oldfiles}
    p.require(all(name.casefold() not in oldcase or oldcase[name.casefold()]==name for name in m['files']), 'Case-only content rename is unsupported')
    for name,sha in m['files'].items():
        target=p.no_links(dest,p.safe_path(name))
        if target.exists():
            p.require(target.is_file() and p.digest(target) in (sha,oldfiles.get(name)), 'Unmanaged or modified content collision: '+name)
    stage=Path(tempfile.mkdtemp(prefix='.content-stage-',dir=root))
    try:
        if dest.exists():
            for file in dest.rglob('*'): p.no_links(dest,p.safe_path(file.relative_to(dest).as_posix()))
            shutil.copytree(dest,stage,dirs_exist_ok=True)
        for name,sha in oldfiles.items():
            file=p.no_links(stage,p.safe_path(name))
            if name not in m['files'] and file.is_file() and p.digest(file)==sha: file.unlink()
        for name in m['files']:
            rel=p.safe_path(name); target=p.no_links(stage,rel); target.parent.mkdir(parents=True,exist_ok=True)
            shutil.copy2(p.no_links(source,rel),target)
        write(stage,m); read(stage,True)
        if dest.exists(): dest.rename(backup)
        try: stage.rename(dest)
        except OSError:
            if backup.exists(): backup.rename(dest)
            raise
        if backup.exists(): shutil.rmtree(backup)
    finally:
        if stage.exists(): shutil.rmtree(stage)
    return dest


def uninstall(runtime, uid):
    dest=location(runtime,uid); m=read(dest); p.require(m['id']==uid,'Installed content ID mismatch')
    for name in m['files']: p.no_links(dest,p.safe_path(name))
    for name,sha in m['files'].items():
        file=p.no_links(dest,p.safe_path(name))
        if file.is_file() and p.digest(file)==sha: file.unlink()
    (dest/MANIFEST).unlink()
    return dest
