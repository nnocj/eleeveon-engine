"""Versioned, independent SDK installations. No executable launch or user-data reset."""
import hashlib
import json
import os
from pathlib import Path
import shutil
import tempfile
from . import signed_catalog as sc
from scripts import package_app as p

MANIFEST='eleeveon-sdk.json'

def sdk_root(root):
    root=Path(root)
    sc.require(not p.linked(root),'Linked library root')
    root.mkdir(parents=True,exist_ok=True)
    path=p.no_links(root,p.safe_path('.engine-sdks'))
    path.mkdir(exist_ok=True)
    sc.require(not p.linked(path),'Linked SDK root')
    return path

def verify(path,release=None):
    path=Path(path)
    sc.require(not p.linked(path) and path.is_dir(),'Invalid SDK directory')
    manifest=p.no_links(path,p.safe_path(MANIFEST))
    sc.require(manifest.is_file() and manifest.stat().st_size<=32*1024**2,'Missing or oversized SDK manifest')
    m=sc.parse(manifest.read_bytes())
    sc.fields(m,'schemaVersion id name version division platform architecture toolchain compilerVersion configuration files consumerSmokeTest')
    sc.require(type(m['schemaVersion']) is int and m['schemaVersion']==1 and m['id']=='eleeveon.engine' and m['division']=='engine' and m['name']=='Eleeveon Engine SDK' and (m['platform'],m['architecture'])==('windows','x86_64') and m['toolchain']=='MSYS2 UCRT64 GCC' and m['configuration']=='Release' and m['consumerSmokeTest']=='passed','Unexpected SDK identity')
    sc.stable_version(m['version'])
    if release:
        sc.require(all(m[k]==release[k] for k in ('id','name','version','division','platform','architecture')),'SDK identity differs from catalog')
    mapping=m['files']; sc.require(isinstance(mapping,dict) and 0<len(mapping)<=100000,'Invalid SDK file map')
    actual=set()
    for current,dirs,files in os.walk(path,followlinks=False):
        for d in dirs:
            sc.require(not p.linked(Path(current)/d),'Linked SDK directory')
        for f in files:
            item=Path(current)/f
            rel=item.relative_to(path).as_posix()
            sc.require(not p.linked(item) and item.is_file(),'Nonregular SDK file')
            actual.add(rel)
    sc.require(actual==set(mapping)|{MANIFEST} and MANIFEST not in mapping,'SDK file list mismatch')
    for name,digest in mapping.items():
        rel=p.safe_path(name)
        sc.require(str(rel).replace('\\','/')==name and isinstance(digest,str) and len(digest)==64,'Invalid SDK file record')
        item=p.no_links(path,rel)
        sc.require(item.is_file() and p.digest(item)==digest,'SDK payload hash mismatch: '+name)
    for name in ('lib/libeleeveon_engine.a','lib/cmake/EleeveonEngine/EleeveonEngineConfig.cmake','lib/cmake/EleeveonEngine/EleeveonEngineConfigVersion.cmake'):
        sc.require(name in mapping,'Missing SDK component: '+name)
    sc.require(any(k.startswith('include/eleeveon/') for k in mapping),'Missing SDK headers')
    return m

def install(root,release,archive,unpack):
    base=sdk_root(root)
    sc.stable_version(release['version'])
    target=p.no_links(base,p.safe_path(release['version']))
    sc.require(not target.exists(),'SDK version already installed; verify existing version instead')
    with tempfile.TemporaryDirectory(prefix='.sdk-stage-',dir=base) as t:
        dest=Path(t)/'payload'; dest.mkdir()
        unpack(archive,dest); verify(dest,release)
        # Windows rename refuses an existing destination. Never overwrite a version.
        sc.require(os.name=='nt','This SDK install target requires Windows')
        dest.rename(target)
    return target

def installed(root):
    base=sdk_root(root); rows=[]
    for path in base.iterdir():
        if path.name.startswith('.') or p.linked(path) or not path.is_dir(): continue
        try:
            sc.stable_version(path.name)
            mf=p.no_links(path,p.safe_path(MANIFEST))
            sc.require(mf.is_file() and mf.stat().st_size<=32*1024**2,'Invalid SDK manifest')
            m=sc.parse(mf.read_bytes())
            sc.require(m['id']=='eleeveon.engine' and m['version']==path.name and m['division']=='engine','SDK version mismatch')
            rows.append(dict(id='eleeveon.engine',name='Eleeveon Engine SDK',division='engine',version=path.name,platform='windows',architecture='x86_64',path=str(path),compatible=p.host()==('windows','x86_64'),metadata={'description':'Independent SDK — use this directory as CMAKE_PREFIX_PATH'},sdk=True))
        except (ValueError,KeyError,TypeError,OSError): continue
    return sorted(rows,key=lambda r:sc.stable_version(r['version']),reverse=True)

def verify_version(root,v):
    sc.stable_version(v)
    return verify(p.no_links(sdk_root(root),p.safe_path(v)))
