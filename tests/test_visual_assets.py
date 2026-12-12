from pathlib import Path
import re
import struct
root=Path(__file__).resolve().parents[1]
sprites=(root/'engine/src/SpriteLibrary.cpp').read_text()
entries=re.findall(r'\{"([a-z0-9_]+)", "(assets/objects/[^\"]+\.png)"\}',sprites)
assert len(entries)>=60, f'Expected 60+ selected sprites, got {len(entries)}'
assert len({name for name,_ in entries})==len(entries),'duplicate sprite IDs'
for key,path in entries:
    full=root/'shared'/path
    assert full.is_file(),f'{key}: missing {path}'
    with full.open('rb') as stream:
        hdr=stream.read(24)
        assert hdr[:8]==b'\x89PNG\r\n\x1a\n',f'invalid PNG: {path}'
        w,h=struct.unpack('>II',hdr[16:24]);assert w and h, f'bad size {path}'
for f in ['applications/worlds/universes/zevotu/assets/ui/cover.jpg','shared/assets/audio/ambient_loop.wav','applications/worlds/universes/zevotu/assets/world/atlas/roads.csv','applications/worlds/universes/zevotu/assets/world/atlas/places.csv']:
    assert (root/f).is_file(),f
for cat in ['roads','buildings','terrain','nature','vehicles','people','animals','sky']:
    assert list((root/'shared/assets/objects'/cat).rglob('*.png')),cat
src=(root/'applications/worlds/universes/zevotu/src/Atlas.cpp').read_text()
for method in ['sprites_->center','sprites_->rect','sprites_->character','sprites_->animal']:
    assert method in src, f'Renderer does not use {method}'
assert 'drawSkyCycle(' in (root/'applications/worlds/launcher/src/Game.cpp').read_text()
print(f'PASS: {len(entries)} renderable sprites, all eight asset categories, cover, audio, climate and atlas paths')
