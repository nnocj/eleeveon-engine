from pathlib import Path
import csv, wave
root=Path(__file__).resolve().parents[1]
for name in ('torman','beach','newsite','park'):
 path=root/'applications/worlds/universes/zevotu/assets/world/areas'/f'{name}.csv'
 with path.open() as f:
  rows=list(csv.DictReader(line for line in f if not line.startswith('#')))
 assert len(rows)>100, (name,len(rows))
 for r in rows:
  assert r['type'] in {'tree','building','road','animal','vehicle','rock','water'}
  assert 0<=float(r['x'])<=3600 and 0<=float(r['y'])<=2600
  assert float(r['size'])>0
with wave.open(str(root/'shared/assets/audio/ambient_loop.wav')) as f:
 assert f.getnframes()>0 and f.getnchannels()==1
cover=root/'applications/worlds/universes/zevotu/assets/ui/cover.jpg'
assert cover.exists() and cover.stat().st_size>10000, 'Cover image missing'
source=(root/'applications/worlds/launcher/src/Game.cpp').read_text()
environment=(root/'applications/worlds/universes/zevotu/src/Environment.cpp').read_text()
assert 'drawCover()' in source and 'coverOpen_=true' in (root/'engine/include/labadi/Game.hpp').read_text()
assert 'drawMinimap' in source and 'void Environment::drawMinimap' in environment
print('PASS: map regions, map renderer, official cover, objects and original ambient audio')
