#!/usr/bin/env python3
"""Stage an independent, non-playable Earth foundation content package."""
import argparse
from pathlib import Path
import shutil
import sys
import tempfile
ROOT=Path(__file__).resolve().parents[1]; sys.path.insert(0,str(ROOT))
from applications.worlds.selector import content,core
from scripts import package_app as p

def stage(runtime,output,version='0.1.0'):
    runtime,output=Path(runtime).resolve(),Path(output).absolute()
    m=core.verify_managed(runtime)
    p.require(content.split_layout(runtime),'Earth content requires a split Worlds runtime')
    p.require(not output.exists() and not p.linked(output),'Output already exists')
    p.require(runtime not in output.resolve().parents,'Output cannot be inside runtime')
    source=ROOT/'applications/worlds/universes/earth'
    output.parent.mkdir(parents=True,exist_ok=True)
    temp=Path(tempfile.mkdtemp(prefix='.earth-content-',dir=output.parent))
    try:
        dest=temp/'universes/earth'; (dest/'configuration').mkdir(parents=True)
        catalog=p.no_links(source,p.safe_path('configuration/catalog.cfg'))
        p.require(catalog.is_file(),'Missing Earth catalog')
        # The authored catalog is the source of the payload list, not a recursive copy.
        lines=[x.split('=',1)[1].strip() for x in catalog.read_text().splitlines() if x.startswith('nodes =')]
        p.require(len(lines)==1,'Invalid Earth catalog node list')
        ids=[content.ident(x.strip()) for x in lines[0].split(',')]
        p.require(len(ids)==len(set(ids)) and 'earth' in ids and 'sun' in ids,'Invalid Earth catalog IDs')
        for name in ['universe.json','configuration/catalog.cfg']+[f'configuration/{id}.cfg' for id in ids]:
            rel=p.safe_path(name); shutil.copy2(p.no_links(source,rel),dest/rel)
        content.seal(temp,'earth',version,m['version']); temp.rename(output)
    finally:
        if temp.exists(): shutil.rmtree(temp)
    return output

def main():
    a=argparse.ArgumentParser(description=__doc__); a.add_argument('runtime',type=Path); a.add_argument('output',type=Path); a.add_argument('--version',default='0.1.0'); args=a.parse_args()
    try: print(stage(args.runtime,args.output,args.version)); return 0
    except (OSError,ValueError,TypeError,KeyError) as exc: print('Earth staging failed: '+str(exc),file=sys.stderr); return 1
if __name__=='__main__': sys.exit(main())
