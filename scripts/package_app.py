#!/usr/bin/env python3
"""Local, trusted desktop application packages; Android remains an APK workflow."""
import argparse
import hashlib
import json
import os
from pathlib import Path, PurePosixPath
import platform
import re
import shutil
import stat
import subprocess
import sys
import tempfile

MANIFEST = 'eleeveon-package.json'
ID = re.compile(r'[a-z][a-z0-9-]*(?:\.[a-z][a-z0-9-]*)+')
HEX = re.compile(r'[0-9a-f]{64}')


def require(ok, message):
    if not ok:
        raise ValueError(message)


def host():
    system = {'win32': 'windows', 'linux': 'linux', 'darwin': 'macos'}.get(sys.platform)
    arch = {'amd64': 'x86_64', 'x86_64': 'x86_64', 'aarch64': 'arm64', 'arm64': 'arm64'}.get(platform.machine().lower())
    require(system and arch, 'Unsupported desktop host')
    return system, arch


def safe_path(value):
    require(isinstance(value, str) and value and '\\' not in value and ':' not in value, 'Invalid package path')
    parts = value.split('/')
    require(all(p not in ('', '.', '..') and not p.endswith(('.', ' ')) and not any(ord(c)<32 or c in '<>"|?*' for c in p) and not re.fullmatch(r'(?i:con|prn|aux|nul|com[1-9]|lpt[1-9])', p.split('.')[0]) for p in parts), 'Unsafe package path: '+value)
    return PurePosixPath(value)


def mutable(path):
    # Legacy Worlds stores saves and custom music relative to its working directory.
    name = path.name.lower()
    return (str(path).lower().startswith(('assets/audio/custom/', 'saves/', 'user-data/', 'cache/')) or
            len(path.parts)==1 and (name.startswith(('labadi-', 'zevotu-')) and ('.save' in name or name.endswith(('.cfg','.position'))) or name.startswith('screenshot') or name=='performance-test.log'))


def digest(path):
    h = hashlib.sha256()
    with path.open('rb') as stream:
        for chunk in iter(lambda: stream.read(1024*1024), b''):
            h.update(chunk)
    return h.hexdigest()


def linked(p):
    if p.is_symlink(): return True
    try: return bool(getattr(p.lstat(), "st_file_attributes", 0) & stat.FILE_ATTRIBUTE_REPARSE_POINT)
    except FileNotFoundError: return False


def no_links(root, rel):
    p = root
    require(not linked(p), 'Linked package root')
    for part in rel.parts:
        p = p / part
        require(not linked(p), 'Linked path: '+str(p))
    return p


def application_metadata(value):
    """Optional descriptive metadata; never interpreted as executable configuration."""
    require(isinstance(value, dict) and set(value) <= {'category', 'description', 'tags'}, 'Invalid application metadata')
    for field, limit in [('category', 80), ('description', 1000)]:
        if field in value:
            text = value[field]
            require(isinstance(text, str) and 0 < len(text.strip()) <= limit and len(text) <= limit and not any(ord(c) < 32 for c in text), 'Invalid application '+field)
    if 'tags' in value:
        tags = value['tags']
        require(isinstance(tags, list) and len(tags) <= 16 and all(isinstance(t, str) and 0 < len(t.strip()) <= 48 and len(t) <= 48 and not any(ord(c) < 32 for c in t) for t in tags), 'Invalid application tags')
    return value


def read_application_descriptor(path):
    d = json.loads(path.read_text(encoding='utf-8'))
    require(isinstance(d, dict) and d.get('schemaVersion') == 1 and set(d) <= {'schemaVersion','id','name','version','metadata'}, 'Invalid application descriptor')
    require(isinstance(d.get('id'), str) and ID.fullmatch(d['id']) and not d['id'].endswith('.previous'), 'Invalid application ID')
    for field in ('name', 'version'):
        require(isinstance(d.get(field), str) and bool(d[field].strip()), 'Missing '+field)
    application_metadata(d.get('metadata', {}))
    return d


def validate(m):
    require(isinstance(m, dict) and m.get('schemaVersion') == 1, 'Unsupported package schema')
    require(isinstance(m.get('id'), str) and ID.fullmatch(m['id']) and not m['id'].endswith('.previous'), 'Invalid application ID')
    for field in ('name','version'):
        require(isinstance(m.get(field),str) and bool(m[field].strip()), 'Missing '+field)
    require(m.get('platform') in ('windows','linux','macos') and m.get('architecture') in ('x86_64','arm64'), 'Invalid platform/architecture')
    require(m.get('division') in ('applications','studio','engine','hub'), 'Invalid ecosystem division')
    if 'metadata' in m: application_metadata(m['metadata'])
    files = m.get('files'); require(isinstance(files, dict) and files, 'Missing payload')
    seen = set()
    for path, sha in files.items():
        rel = safe_path(path)
        require(path.casefold() != MANIFEST.casefold() and not mutable(rel), 'Reserved user data path: '+path)
        require(path.casefold() not in seen, 'Case-colliding file: '+path)
        seen.add(path.casefold())
        require(isinstance(sha,str) and HEX.fullmatch(sha), 'Invalid checksum: '+path)
    for path in files:
        require(not any(str(p).casefold() in seen for p in PurePosixPath(path).parents if str(p)!='.'), 'File/directory collision')
    require(m.get('entrypoint') in files, 'Entrypoint not in payload')
    require(m.get('runtime', 'native') in ('native', 'python'), 'Unsupported application runtime')
    if m.get('runtime') == 'python':
        require(m['entrypoint'].endswith('.py'), 'Python entrypoint must be a .py file')
    return m


def read(root, verify=False):
    m = validate(json.loads(no_links(root, PurePosixPath(MANIFEST)).read_text(encoding='utf-8')))
    if verify:
        for path, sha in m['files'].items():
            p = no_links(root, safe_path(path))
            require(p.is_file() and digest(p)==sha, 'Missing or modified payload: '+path)
    return m


def write(root, m):
    p = root / MANIFEST
    require(not p.is_symlink(), 'Linked manifest')
    p.write_text(json.dumps(m, indent=2, sort_keys=True)+'\n', encoding='utf-8')


def seal(root, app_id, name, version, division, entrypoint, system, arch, metadata=None, runtime=None):
    require(root.is_dir() and not linked(root), 'Missing stage directory')
    files = {}
    for p in sorted(root.rglob('*')):
        rel = safe_path(p.relative_to(root).as_posix())
        no_links(root, rel)
        if p.is_file() and str(rel)!=MANIFEST and not mutable(rel):
            files[str(rel)] = digest(p)
    m = validate(dict(schemaVersion=1,id=app_id,name=name,version=version,division=division,entrypoint=entrypoint,platform=system,architecture=arch,files=files))
    if metadata is not None:
        m['metadata'] = application_metadata(metadata)
    if runtime is not None:
        m['runtime'] = runtime
    validate(m)
    write(root,m)
    return m


def default_root():
    if sys.platform=='win32':
        return Path(os.environ['LOCALAPPDATA'])/'Eleeveon'/'Applications'
    if sys.platform=='darwin':
        return Path.home()/'Library'/'Application Support'/'Eleeveon'/'Applications'
    return Path(os.environ.get('XDG_DATA_HOME',Path.home()/'.local/share'))/'eleeveon'/'applications'


def app_dir(root, app_id):
    require(ID.fullmatch(app_id) and not app_id.endswith('.previous'), 'Invalid application ID')
    return no_links(root,PurePosixPath(app_id))


def install(source, root, *, retain_previous=False):
    m=read(source,verify=True)
    require((m['platform'],m['architecture'])==host(), 'Package is for another platform/architecture')
    root.mkdir(parents=True,exist_ok=True)
    target=app_dir(root,m['id'])
    backup=no_links(root,PurePosixPath(m['id']+'.previous'))
    require(not backup.exists(), 'Previous update backup exists; recover manually: '+str(backup))
    require(not target.exists() or target.is_dir(), 'Invalid installed application directory')
    old=None
    if target.exists() and (target/MANIFEST).exists():
        old=read(target); require(old['id']==m['id'], 'Installed manifest ID mismatch')
    oldfiles=old['files'] if old else {}
    oldcase={path.casefold(): path for path in oldfiles}
    require(all(path.casefold() not in oldcase or oldcase[path.casefold()]==path for path in m['files']), 'Case-only payload rename is unsupported')
    # Only replace known managed files; reject an unknown or user-modified collision.
    for path, sha in m['files'].items():
        dest=no_links(target,safe_path(path))
        if dest.exists():
            require(dest.is_file() and (digest(dest)==sha or (path in oldfiles and digest(dest)==oldfiles[path])), 'Unmanaged or modified file collision: '+path)
    # Copy the existing directory to preserve untracked saves and user additions.
    stage=Path(tempfile.mkdtemp(prefix='.stage-',dir=root))
    try:
        if target.exists():
            for p in target.rglob('*'):
                no_links(target,safe_path(p.relative_to(target).as_posix()))
            shutil.copytree(target,stage,dirs_exist_ok=True)
        for path,sha in oldfiles.items():
            dest=no_links(stage,safe_path(path))
            if path not in m['files'] and dest.is_file() and digest(dest)==sha:
                dest.unlink()
        for path in m['files']:
            dest=no_links(stage,safe_path(path)); dest.parent.mkdir(parents=True,exist_ok=True)
            shutil.copy2(no_links(source,safe_path(path)),dest)
        write(stage,m); read(stage,verify=True)
        if target.exists(): target.rename(backup)
        try: stage.rename(target)
        except OSError:
            if backup.exists(): backup.rename(target)
            raise
        if backup.exists() and not retain_previous: shutil.rmtree(backup)
    finally:
        if stage.exists(): shutil.rmtree(stage)
    return target


def uninstall(root, app_id):
    target=app_dir(root,app_id); m=read(target)
    require(m['id']==app_id, 'Installed manifest ID mismatch')
    for path in m['files']: no_links(target,safe_path(path))
    for path,sha in m['files'].items():
        p=no_links(target,safe_path(path))
        if p.is_file() and digest(p)==sha: p.unlink()
    (target/MANIFEST).unlink()
    # Do not delete saves, modified files, custom content or other applications.
    return target


def installed(root):
    if not root.is_dir(): return []
    result=[]
    for p in sorted(root.iterdir()):
        if not linked(p) and p.is_dir() and (p/MANIFEST).is_file() and not p.name.endswith('.previous') and not p.name.startswith('.'):
            m=read(p); require(p.name==m['id'], 'Installed manifest ID mismatch')
            result.append({k:m[k] for k in ('id','name','version','division','platform','architecture')})
    return result


def launch(root, app_id, args):
    target=app_dir(root,app_id); m=read(target,verify=True)
    require(m['id']==app_id and (m['platform'],m['architecture'])==host(),'Incompatible installed application')
    entry = no_links(target,safe_path(m['entrypoint'])).resolve()
    command = [sys.executable, '-B', str(entry)] if m.get('runtime') == 'python' else [str(entry)]
    return subprocess.call([*command,*args],cwd=target)


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--root',type=Path,default=default_root())
    sub=parser.add_subparsers(dest='command',required=True)
    s=sub.add_parser('seal'); s.add_argument('stage',type=Path)
    for name in ('id','name','version','division','entrypoint'): s.add_argument('--'+name,required=True)
    s.add_argument('--platform',choices=['windows','linux','macos']); s.add_argument('--arch',choices=['x86_64','arm64'])
    s.add_argument('--runtime', choices=['native','python']); s.add_argument('--category'); s.add_argument('--description'); s.add_argument('--tag', action='append')
    d=sub.add_parser('seal-application', help='Seal an independent application using its project descriptor')
    d.add_argument('stage',type=Path); d.add_argument('descriptor',type=Path); d.add_argument('--entrypoint',required=True)
    d.add_argument('--platform',choices=['windows','linux','macos']); d.add_argument('--arch',choices=['x86_64','arm64'])
    for cmd in ('verify','install'): sub.add_parser(cmd).add_argument('stage',type=Path)
    sub.add_parser('list'); sub.add_parser('uninstall').add_argument('id')
    l=sub.add_parser('launch'); l.add_argument('id'); l.add_argument('args',nargs=argparse.REMAINDER)
    a=parser.parse_args()
    try:
        if a.command=='seal':
            metadata={k:v for k,v in [('category',a.category),('description',a.description),('tags',a.tag)] if v is not None}
            seal(a.stage,a.id,a.name,a.version,a.division,a.entrypoint,a.platform or host()[0],a.arch or host()[1],metadata or None,a.runtime); print(a.stage/MANIFEST)
        elif a.command=='seal-application':
            d=read_application_descriptor(a.descriptor)
            seal(a.stage,d['id'],d['name'],d['version'],'applications',a.entrypoint,a.platform or host()[0],a.arch or host()[1],d.get('metadata')); print(a.stage/MANIFEST)
        elif a.command=='verify': print(read(a.stage,True)['id']+' verified')
        elif a.command=='install': print(install(a.stage,a.root))
        elif a.command=='list': print(json.dumps(installed(a.root),indent=2))
        elif a.command=='uninstall': print('Managed files removed; user data retained at '+str(uninstall(a.root,a.id)))
        elif a.command=='launch': return launch(a.root,a.id,a.args)
    except (ValueError,OSError,KeyError,TypeError) as e:
        print('Package error: '+str(e),file=sys.stderr); return 1
    return 0


if __name__=='__main__': sys.exit(main())
