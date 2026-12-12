"""Publish a trusted, locally built application to a Hub-readable catalog."""
import os
from pathlib import Path
import shutil
import tempfile
from scripts import package_app as p
from .build import staged_build


def windows_dependencies(stage, exe, env):
    """Reuse the Windows runtime collector for all Studio publications."""
    if os.name != 'nt':
        return
    from scripts.windows_runtime import collect
    objdump = shutil.which('objdump', path=env['PATH'])
    p.require(objdump, 'objdump is required to verify Windows application dependencies')
    system = Path(os.environ['SystemRoot']) / 'System32'
    # Use the selected compiler's bin directory, not arbitrary ambient PATH folders.
    compiler = env.get('CXX') or shutil.which('g++', path=env['PATH'])
    paths = [stage, Path(compiler).parent if compiler else Path(objdump).parent]
    collect(exe, stage, objdump, paths, system, env=env)


def publish(project, sdk, catalog, scene=False, log=print):
    """Publish a native console application or a static graphical scene application.

    A scene package uses the existing Raylib viewer, not the project's main.cpp.
    Build output is verified before promotion; existing packages are never replaced.
    """
    catalog = Path(catalog).expanduser().resolve(strict=True)
    p.require(catalog.is_dir(), 'Choose an existing catalog directory')
    d = project.descriptor
    # Version strings are display metadata, not filesystem paths.
    name = d['id'] + ('-scene' if scene else '')
    destination = catalog/name
    p.require(not destination.exists() and not p.linked(destination), 'Package already exists; choose another catalog or move the previous package')
    temp = Path(tempfile.mkdtemp(prefix='.publish-', dir=catalog))
    try:
        with staged_build(project, sdk, scene, log) as (stage, exe, env):
            windows_dependencies(stage, exe, env)
            for path in stage.rglob('*'):
                p.no_links(stage, p.safe_path(path.relative_to(stage).as_posix()))
            shutil.copytree(stage, temp, dirs_exist_ok=True)
            app_id = d['id'] + '.scene' if scene else d['id']
            p.seal(temp, app_id, d['name'] + (' — Scene' if scene else ''), d['version'], 'applications', exe.relative_to(stage).as_posix(), *p.host(), metadata=d.get('metadata', {}))
            p.read(temp, verify=True)
            p.require(not destination.exists() and not p.linked(destination), 'Package destination appeared during build')
            temp.rename(destination)
        log('Published verified package: '+str(destination))
        return destination
    finally:
        if temp.exists(): shutil.rmtree(temp)
