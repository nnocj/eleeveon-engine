from pathlib import Path
import csv
import re
import math
root=Path(__file__).resolve().parents[1]
folder=root/'applications/worlds/universes/zevotu/assets/world/atlas'
with (folder/'roads.csv').open() as f: roads=list(csv.DictReader(f))
with (folder/'places.csv').open() as f: places=list(csv.DictReader(f))
assert len(roads)>=25
assert len(places)>=62
assert len({p['name'] for p in places})==len(places)
assert {'Labadi National University','Labadi Teaching Hospital','Zevotu Space Centre','East Metropolitan Development','North Secondary Development','East Coastal Development','North West Residential Development'} <= {p['name'] for p in places}
# Expanded atlas: preserve the legacy sites and the new eastern/northern regions.
plan=(root/'engine/include/eleeveon/engine/RegionalPlan.hpp').read_text()
scale=float(re.search(r'metresPerAtlasUnit=([.0-9]+)',plan).group(1))
area=float(re.search(r'targetAreaM2=([.0-9]+)',plan).group(1))
ATLAS_LIMIT=math.sqrt(area)/scale
assert all(0<=float(p['x'])<=ATLAS_LIMIT and 0<=float(p['y'])<=ATLAS_LIMIT for p in places)
kinds={r['kind'] for r in roads}
assert {'residential','arterial','dual','motorway','gravel','bridge','rail_tunnel'}<=kinds
for row in roads:
    assert int(row['level']) in (-1,0,1,2)
    path=[]
    for coord in row['points'].split('|'):
        x,y=map(float,coord.split(':'));assert 0<=x<=ATLAS_LIMIT and 0<=y<=ATLAS_LIMIT
        path.append((x,y))
    assert len(path)>=2
    if row['kind']=='bridge':assert row['level']=='2'
    if row['kind']=='rail_tunnel':assert row['level']=='-1'
assert sum(1 for row in roads if row['kind']=='bridge')>=1
assert not any(row['level']=='1' for row in roads)
assert all(int(row['forward'])>=2 and int(row['backward'])>=2 for row in roads if row['kind'] in ('arterial','dual','motorway','bridge'))
assert sum(1 for row in places if 'Island' in row['name'] or row['name']=='Nature Reserve')>=4
assert (root/'applications/worlds/universes/zevotu/assets/ui/cover.jpg').stat().st_size>10000
assert (root/'shared/assets/audio/ambient_loop.wav').exists()
for file in ('applications/worlds/universes/zevotu/src/Atlas.cpp','engine/include/labadi/Atlas.hpp','applications/worlds/launcher/src/Game.cpp'):
 assert (root/file).exists()
print('PASS: Labadi atlas roads, bridge, undersea rail, surface junctions, islands, cover and audio')
