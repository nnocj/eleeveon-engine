"""Audit exact authored road-node connectivity (not runtime junction routing)."""
import csv, json, math
from pathlib import Path
root=Path(__file__).resolve().parents[1]/'applications/worlds/universes/zevotu/assets/world/atlas'
roads=list(csv.DictReader((root/'roads.csv').open()))
parent={}
def find(p):
    parent.setdefault(p,p)
    while parent[p]!=p:
        parent[p]=parent[parent[p]]; p=parent[p]
    return p
def union(a,b): parent[find(a)]=find(b)
parsed={}
for r in roads:
    if r['kind']=='rail_tunnel': continue
    pts=[tuple(map(float,p.split(':'))) for p in r['points'].split('|')]
    parsed[r['id']]=pts
    for a,b in zip(pts,pts[1:]): union(a,b)
groups={}
for name,pts in parsed.items(): groups.setdefault(find(pts[0]),[]).append(name)
components=sorted(groups.values(),key=lambda g:(-len(g),g))
print(json.dumps({'road_records_excluding_rail':len(parsed),'exact_node_components':components,'component_count':len(components),'note':'Exact shared coordinates only; crossings, grade separation and runtime routing require separate validation.'},indent=2))
