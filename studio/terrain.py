"""Bounded, project-local terrain editing data (metres, Y-up)."""
import copy
import json
import math
import os
import tempfile
from scripts import package_app as p

FILE = 'terrain.eleeveon.json'
RESOLUTIONS = (17, 33, 65)
BIOMES = ('Grassland', 'Desert', 'Forest', 'Snow')
MODES = ('Raise', 'Lower', 'Flatten', 'Smooth')
MAX_BYTES = 512 * 1024
MAX_HEIGHT = 10000


def number(value, lo, hi):
    if type(value) not in (int, float) or not lo <= value <= hi or not math.isfinite(value):
        raise ValueError(f'Expected a finite number between {lo} and {hi}')
    return value


def flat(resolution=33, size=64):
    if type(resolution) is not int or resolution not in RESOLUTIONS:
        raise ValueError('Unsupported terrain resolution')
    number(size, 4, 10000)
    return {'schema': 1, 'resolution': resolution, 'size': size,
            'heights': [0.0] * (resolution**2), 'biome': 'Grassland',
            'water_enabled': False, 'water_level': -1, 'time_of_day': 12}


def validate(data):
    if not isinstance(data, dict) or type(data.get('schema')) is not int or data['schema'] != 1:
        raise ValueError('Invalid terrain schema')
    n = data.get('resolution')
    if type(n) is not int or n not in RESOLUTIONS:
        raise ValueError('Unsupported terrain resolution')
    number(data.get('size'), 4, 10000)
    h = data.get('heights')
    if not isinstance(h, list) or len(h) != n*n:
        raise ValueError('Invalid height grid')
    for v in h:
        number(v, -MAX_HEIGHT, MAX_HEIGHT)
    if data.get('biome') not in BIOMES or type(data.get('water_enabled')) is not bool:
        raise ValueError('Invalid environment settings')
    number(data.get('water_level'), -MAX_HEIGHT, MAX_HEIGHT)
    number(data.get('time_of_day'), 0, 24)
    return data


class Terrain:
    def __init__(self, project):
        self.root = project.root
        self.path = p.no_links(self.root, p.safe_path(FILE))
        self.original = self.read()
        self.data = validate(json.loads(self.original)) if self.original is not None else None
        self.history = []

    def read(self):
        p.no_links(self.root, p.safe_path(FILE))
        if not self.path.exists():
            return None
        with self.path.open('rb') as f:
            payload = f.read(MAX_BYTES + 1)
        if len(payload) > MAX_BYTES:
            raise ValueError('Terrain file exceeds size limit')
        return payload

    def commit(self, data, remember=True):
        validate(data)
        if self.read() != self.original:
            raise ValueError('Terrain changed externally; reopen project before editing')
        payload = (json.dumps(data, indent=2, allow_nan=False)+'\n').encode()
        if len(payload) > MAX_BYTES:
            raise ValueError('Terrain file exceeds size limit')
        tmp = None
        try:
            with tempfile.NamedTemporaryFile(dir=self.root, prefix='.terrain-', delete=False) as f:
                tmp = f.name
                f.write(payload); f.flush(); os.fsync(f.fileno())
            if self.read() != self.original:
                raise ValueError('Terrain changed externally; reopen project before editing')
            os.replace(tmp, self.path)
        finally:
            if tmp and os.path.exists(tmp): os.unlink(tmp)
        if remember and self.data is not None:
            self.history = (self.history + [self.data])[-16:]
        self.data = copy.deepcopy(data); self.original = payload

    def create(self, resolution=33, size=64):
        self.commit(flat(resolution, size))

    def undo(self):
        if not self.history: return False
        self.commit(self.history[-1], remember=False)
        self.history.pop()
        return True

    def environment(self, biome, water_enabled, water_level, time_of_day):
        if self.data is None: raise ValueError('Create a terrain first')
        data = copy.deepcopy(self.data)
        data.update(biome=biome, water_enabled=water_enabled, water_level=water_level, time_of_day=time_of_day)
        self.commit(data)

    def brush(self, x, z, radius, amount, mode, target=0):
        if self.data is None: raise ValueError('Create a terrain first')
        d = copy.deepcopy(self.data); n = d['resolution']; size = d['size']; step = size/(n-1)
        number(x, -size/2, size/2); number(z, -size/2, size/2)
        number(radius, step/2, size*2); number(amount, 0, MAX_HEIGHT)
        number(target, -MAX_HEIGHT, MAX_HEIGHT)
        if mode not in MODES: raise ValueError('Invalid brush mode')
        old = self.data['heights']; h = d['heights']
        for j in range(n):
            for i in range(n):
                dist = math.hypot(i*step-size/2-x, j*step-size/2-z)
                if dist >= radius: continue
                w = (1-dist/radius)**2; k = j*n+i; v = old[k]
                if mode == 'Raise': v += amount*w
                elif mode == 'Lower': v -= amount*w
                elif mode == 'Flatten': v += (target-v)*min(1, amount*w)
                else:
                    neighbors = [old[b*n+a] for b in range(max(0,j-1), min(n,j+2)) for a in range(max(0,i-1),min(n,i+2))]
                    v += (sum(neighbors)/len(neighbors)-v)*min(1,amount*w)
                h[k] = round(max(-MAX_HEIGHT, min(MAX_HEIGHT, v)), 6)
        if h != old: self.commit(d); return True
        return False


def vertices(data, max_resolution=33):
    """Preview grid only; decimate 65x65 for a bounded Tk canvas."""
    n=data['resolution']; size=data['size']; step=size/(n-1)
    stride=max(1, math.ceil((n-1)/(max_resolution-1)))
    indices=list(range(0,n-1,stride))+[n-1]
    return [[(i*step-size/2, data['heights'][j*n+i], j*step-size/2) for i in indices] for j in indices]
