"""Versioned, bounded editor scene data; independent of the rendering backend."""
import json, math, os, tempfile, uuid, copy
from scripts import package_app as p
from .assets import asset_id, material, default_material

KINDS = ('Box', 'Plane', 'Pyramid')
FILE = 'scene.eleeveon.json'
MAX_OBJECTS = 512

def vector(value, scale=False):
    if not isinstance(value, (list,tuple)) or len(value)!=3 or any(type(x) not in (int,float) or abs(x)>100000 or not math.isfinite(x) for x in value):
        raise ValueError('Expected three finite numbers within +/-100000')
    if scale and any(x<0.001 for x in value): raise ValueError('Scale must be at least 0.001')
    return list(value)

def validate(data):
    if not isinstance(data,dict) or data.get('schema')!=1 or not isinstance(data.get('objects'),list) or len(data['objects'])>MAX_OBJECTS: raise ValueError('Invalid scene or object limit exceeded')
    ids=set()
    for obj in data['objects']:
        if not isinstance(obj,dict) or not isinstance(obj.get('id'),str) or len(obj['id'])!=32 or any(c not in '0123456789abcdef' for c in obj['id']) or obj['id'] in ids: raise ValueError('Invalid or duplicate object ID')
        ids.add(obj['id'])
        if obj.get('kind') not in (*KINDS,'Model') or not isinstance(obj.get('name'),str) or not 1<=len(obj['name'].strip())<=80: raise ValueError('Invalid object type or name')
        for field in ('position','rotation','scale'): vector(obj.get(field),field=='scale')
        if obj['kind']=='Model': asset_id(obj.get('asset'))
        elif 'asset' in obj: raise ValueError('Only model objects can reference a model asset')
        if 'material' in obj: material(obj['material'])
    return data

class Scene:
    def __init__(self, project):
        self.path=p.no_links(project.root,p.safe_path(FILE))
        self.original=None
        if self.path.exists():
            if self.path.stat().st_size>1024*1024: raise ValueError('Scene exceeds 1 MiB')
            self.original=self.path.read_bytes()
            self.data=validate(json.loads(self.original))
        else: self.data={'schema':1,'objects':[]}
    @property
    def objects(self): return self.data['objects']
    def commit(self,data):
        validate(data)
        p.require(not p.linked(self.path),'Linked scene file rejected')
        current=self.path.read_bytes() if self.path.exists() else None
        if current!=self.original: raise ValueError('Scene changed externally; reopen project before editing')
        payload=(json.dumps(data,indent=2,allow_nan=False)+'\n').encode()
        with tempfile.NamedTemporaryFile(dir=self.path.parent,prefix='.scene-',delete=False) as f:
            tmp=f.name
            try: f.write(payload); f.flush(); os.fsync(f.fileno())
            except BaseException: f.close(); os.unlink(tmp); raise
        try: os.replace(tmp,self.path)
        finally:
            if os.path.exists(tmp): os.unlink(tmp)
        self.data=data; self.original=payload
    def add(self,kind,asset=None,name=None):
        obj={'id':uuid.uuid4().hex,'name':kind,'kind':kind,'position':[0,0,0],'rotation':[0,0,0],'scale':[1,1,1]}
        if asset is not None: obj['asset']=asset
        if name is not None: obj['name']=name
        data=copy.deepcopy(self.data); data['objects'].append(obj); self.commit(data); return obj['id']
    def update(self,object_id,name,position,rotation,scale,appearance=None):
        data=copy.deepcopy(self.data)
        for obj in data['objects']:
            if obj['id']==object_id:
                obj.update(name=name,position=vector(position),rotation=vector(rotation),scale=vector(scale,True))
                if appearance is not None: obj['material']=material(copy.deepcopy(appearance))
                self.commit(data); return
        raise ValueError('Object no longer exists')
    def duplicate(self,object_id):
        data=copy.deepcopy(self.data)
        for obj in data['objects']:
            if obj['id']==object_id:
                other=copy.deepcopy(obj); other['id']=uuid.uuid4().hex; other['name']=obj['name'][:73]+' (copy)'; data['objects'].append(other); self.commit(data); return other['id']
        raise ValueError('Object no longer exists')
    def assign_texture(self,object_id,texture):
        data=copy.deepcopy(self.data)
        for obj in data['objects']:
            if obj['id']==object_id:
                obj.setdefault('material',default_material())['texture']=texture; self.commit(data); return
        raise ValueError('Object no longer exists')
    def remove(self,object_id):
        data=copy.deepcopy(self.data); data['objects']=[o for o in data['objects'] if o['id']!=object_id]; self.commit(data)

def geometry(obj,model=None):
    kind=obj['kind']; verts=[(-.5,0,-.5),(.5,0,-.5),(.5,0,.5),(-.5,0,.5)]; edges=[(0,1),(1,2),(2,3),(3,0)]
    if kind=='Box':
        verts += [(x,1,z) for x,y,z in verts]; edges += [(a+4,b+4) for a,b in edges]+[(i,i+4) for i in range(4)]
    elif kind=='Pyramid': verts.append((0,1,0)); edges += [(i,4) for i in range(4)]
    elif kind=='Model':
        if model is None: raise ValueError('Model geometry unavailable')
        verts,edges=model
    ax,ay,az=map(math.radians,obj['rotation']); result=[]
    for v in verts:
        x,y,z=(v[i]*obj['scale'][i] for i in range(3))
        y,z=y*math.cos(ax)-z*math.sin(ax),y*math.sin(ax)+z*math.cos(ax)
        x,z=x*math.cos(ay)+z*math.sin(ay),-x*math.sin(ay)+z*math.cos(ay)
        x,y=x*math.cos(az)-y*math.sin(az),x*math.sin(az)+y*math.cos(az)
        result.append(tuple(a+b for a,b in zip((x,y,z),obj['position'])))
    return result,edges
