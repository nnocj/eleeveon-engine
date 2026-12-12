"""Collect Windows PE import dependencies for trusted locally built applications.

Only explicitly provided toolchain folders and the binary/staging directories are
searched. Windows system DLLs and API-set contracts remain OS-owned. Inspect the
entire import graph before copying anything; do not rely on a developer PATH at
application launch. Does not discover arbitrary dynamically loaded plugins.
"""
import argparse
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile

IMPORT = re.compile(r'^\s*DLL Name:\s*(\S+)\s*$', re.I | re.M)
DLL = re.compile(r'[A-Za-z0-9_+.-]+\.dll', re.I)


def collect(exe, stage, objdump, search, system, env=None, log=print):
    exe, stage, system = (Path(x).resolve(strict=True) for x in (exe, stage, system))
    if not exe.is_file() or not stage.is_dir() or not system.is_dir():
        raise ValueError('Invalid executable, staging or Windows system directory')
    roots = list(dict.fromkeys(Path(x).resolve() for x in (*search, exe.parent, stage)))
    def locate(folder, name):
        direct = folder / name
        if direct.is_file(): return direct
        if folder.is_dir():
            return next((x for x in folder.iterdir() if x.name.casefold() == name.casefold() and x.is_file()), None)
        return None
    seen, found, todo = set(), {}, [exe]
    while todo:
        binary = todo.pop()
        report = subprocess.check_output([str(objdump), '-p', str(binary)], env=env, text=True, errors='replace')
        if not re.search(r'file format\s+pei-x86-64\b', report, re.I):
            raise ValueError(f'Expected Windows x64 PE binary: {binary}')
        for dll in IMPORT.findall(report):
            if not DLL.fullmatch(dll): raise ValueError('Invalid DLL import: '+dll)
            key = dll.casefold()
            if key in seen: continue
            seen.add(key)
            if key.startswith(('api-ms-win-', 'ext-ms-win-')) or locate(system, dll): continue
            source = next((p for folder in roots if (p := locate(folder, dll)) is not None), None)
            if source is None: raise ValueError(f'Missing Windows runtime DLL: {dll} (imported by {binary.name})')
            found[key] = (dll, source)
            todo.append(source)
    # Resolve first, then copy. Atomic replacement avoids partially written DLLs.
    for key, (dll, source) in sorted(found.items()):
        target = locate(stage, dll) or stage/dll
        if source.resolve() != target.resolve():
            fd, name = tempfile.mkstemp(prefix='.runtime-', dir=stage)
            os.close(fd)
            try:
                shutil.copy2(source, name)
                os.replace(name, target)
            finally:
                Path(name).unlink(missing_ok=True)
        log(f'Runtime DLL: {target.name}')
    log(f'Verified {len(found)} non-system DLL import(s).')
    return found


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('exe', type=Path); parser.add_argument('stage', type=Path)
    parser.add_argument('--objdump', required=True); parser.add_argument('--system', required=True, type=Path)
    parser.add_argument('--search', action='append', type=Path, default=[])
    a = parser.parse_args()
    try: collect(a.exe, a.stage, a.objdump, a.search, a.system)
    except (ValueError, OSError, subprocess.CalledProcessError) as exc:
        print('Windows runtime packaging failed: '+str(exc), file=sys.stderr); return 1
    return 0

if __name__ == '__main__': sys.exit(main())
