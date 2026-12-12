"""Validate authored atlas bounds and identities; not a collision or routing test."""
import csv, math, json
from pathlib import Path
root=Path(__file__).resolve().parents[1]/'applications/worlds/universes/zevotu/assets/world/atlas'
def rows(n):
    with (root/(n+'.csv')).open() as f: return list(csv.DictReader(f))
def point(x,y):
    assert all(math.isfinite(v) and 0<=v<=40000 for v in (float(x),float(y))), (x,y)
for name,key,count in [('places','name',55),('buildings','id',268),('roads','id',65)]:
    data=rows(name); assert len(data)==count and len({r[key] for r in data})==count, name
    for r in data:
        if name=='roads':
            pts=[p.split(':') for p in r['points'].split('|')]; assert len(pts)>=2
            for p in pts: point(*p)
            assert all(a!=b for a,b in zip(pts,pts[1:])),r['id']
            assert int(r['forward'])>=0 and int(r['backward'])>=0
        else:
            point(r['x'],r['y'])
            if name=='buildings': assert float(r['width'])>0 and float(r['depth'])>0 and int(r['floors'])>0
    print(name,count,'validated')
