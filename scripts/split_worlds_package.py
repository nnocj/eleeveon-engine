#!/usr/bin/env python3
"""Split a verified bundled Worlds release into a desktop shell and Zevotu data.

The original release is read-only. Output is a new local catalog, not an installer.
"""
import argparse
import json
from pathlib import Path
import shutil
import sys
import tempfile
ROOT=Path(__file__).resolve().parents[1]; sys.path.insert(0,str(ROOT))
from scripts import package_app as p
from applications.worlds.selector import content, core


def split(source, output):
    source,output=Path(source).resolve(),Path(output).absolute()
    p.require(not output.exists() and not p.linked(output), 'Output already exists')
    p.require(source not in output.resolve().parents, 'Output cannot be inside source package')
    m=core.verify_managed(source)
    p.require(not content.split_layout(source),'Source must be a bundled Worlds release')
    output.parent.mkdir(parents=True,exist_ok=True)
    temp=Path(tempfile.mkdtemp(prefix='.worlds-split-',dir=output.parent))
    try:
        shell=temp/'EleeveonWorlds'; data=temp/'ZevotuContent'; shell.mkdir(); data.mkdir()
        for name in m['files']:
            rel=p.safe_path(name); origin=p.no_links(source,rel)
            is_data=content.allowed(rel,'zevotu')
            is_catalog=name=='universes/zevotu/universe.json'
            # The legacy direct-launch installer and whole-bundle checksum list are not valid for the split layout.
            if name in ('SHA256SUMS.txt','Install-EleeveonWorlds.ps1','Install-EleeveonWorlds.bat','Play-EleeveonWorlds.bat','Uninstall-EleeveonWorlds.ps1','Uninstall-EleeveonWorlds.bat'): continue
            for target in ([data,shell] if is_catalog else [data] if is_data else [shell]):
                out=target/rel; out.parent.mkdir(parents=True,exist_ok=True); shutil.copy2(origin,out)
        (shell/content.SPLIT).write_text(json.dumps({'schemaVersion':1,'layout':'independent-content'})+'\n',encoding='utf-8')
        p.seal(shell,m['id'],m['name'],m['version'],m['division'],m['entrypoint'],m['platform'],m['architecture'],m.get('metadata'),m['runtime'])
        core.verify_managed(shell); content.seal(data,'zevotu',m['version'])
        temp.rename(output)
    finally:
        if temp.exists(): shutil.rmtree(temp)
    return output


def main():
    a=argparse.ArgumentParser(description=__doc__); a.add_argument('source',type=Path); a.add_argument('output',type=Path); args=a.parse_args()
    try: print(split(args.source,args.output)); return 0
    except (ValueError,OSError,KeyError,TypeError) as exc: print('Split failed: '+str(exc),file=sys.stderr); return 1

if __name__=='__main__': sys.exit(main())
