"""Measure authored atlas geometry; no runtime or performance claims."""
import csv, re, math, json
from pathlib import Path
root=Path(__file__).resolve().parents[1]
def rows(name):
    with (root/'applications/worlds/universes/zevotu/assets/world/atlas'/f'{name}.csv').open() as f:return list(csv.DictReader(f))
scale=float(re.search(r'scale\s*=\s*([.\d]+)f', (root/'engine/include/eleeveon/engine/Terrain.hpp').read_text())[1])
w,h=map(float,re.search(r'Width=([\d.]+)f,Height=([\d.]+)f',(root/'engine/include/labadi/Atlas.hpp').read_text()).groups())
polys=re.search(r'islands_=\{(.*?)\n \};',(root/'applications/worlds/universes/zevotu/src/Atlas.cpp').read_text(),re.S)[1]
areas=[]
for line in polys.strip().splitlines():
    pts=[tuple(map(float,p)) for p in re.findall(r'\{([\d.]+),([\d.]+)\}',line)]
    if pts:areas.append(abs(sum(a[0]*b[1]-b[0]*a[1] for a,b in zip(pts,pts[1:]+pts[:1])))*scale**2/2/1e6)
lengths={}
for r in rows('roads'):
    pts=[tuple(map(float,p.split(':'))) for p in r['points'].split('|')]; k=r['kind']; lengths[k]=lengths.get(k,0)+sum(math.dist(a,b) for a,b in zip(pts,pts[1:]))*scale/1000
area=w*h*scale**2/1e6
print(json.dumps(dict(width_m=w*scale,height_m=h*scale,total_km2=area,island_km2=areas,land_km2=sum(areas),water_km2=area-sum(areas),water_percent=100*(area-sum(areas))/area,road_km_by_kind=lengths,road_records=len(rows('roads')),authored_building_records=len(rows('buildings')),place_records=len(rows('places'))),indent=2))
