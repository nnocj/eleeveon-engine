"""Project-local immutable assets, bounded OBJ wireframes, no external references."""
import hashlib
import json
import math
import os
import re
import tempfile
from pathlib import Path
from scripts import package_app as p
from .preview import decode_texture, obj_faces
from .model_import import convert, convert_blend

INDEX = 'assets.eleeveon.json'
MAX_FILE = 8 * 1024 * 1024
MAX_TOTAL = 128 * 1024 * 1024
MAX_ASSETS = 128
MAX_VERTICES = 4096
MAX_EDGES = 8192
TYPES = {'.obj':'Model', '.png':'Texture', '.jpg':'Texture', '.jpeg':'Texture'}
ID = re.compile(r'[0-9a-f]{64}')
COLOR = re.compile(r'#[0-9a-fA-F]{6}')

def asset_id(value):
    if not isinstance(value,str) or not ID.fullmatch(value): raise ValueError('Invalid asset ID')
    return value

def material(value):
    if not isinstance(value,dict) or set(value)!={'color','roughness','metallic','texture'}: raise ValueError('Invalid material')
    if not isinstance(value['color'],str) or not COLOR.fullmatch(value['color']): raise ValueError('Colour must be #RRGGBB')
    for field in ('roughness','metallic'):
        v=value[field]
        if type(v) not in (float,int) or not 0<=v<=1: raise ValueError(field+' must be between 0 and 1')
    if value['texture'] is not None: asset_id(value['texture'])
    return value

def default_material(): return {'color':'#a6c8dd','roughness':0.5,'metallic':0.0,'texture':None}

def parse_obj(payload):
    """Read positions and polygon/line edges only. Ignore MTL, UVs, normals and external paths."""
    verts=[]; edges=set()
    for raw in payload.decode('utf-8-sig').splitlines():
        line=raw.split('#',1)[0].split()
        if not line: continue
        if line[0]=='v':
            if len(line)<4 or len(verts)>=MAX_VERTICES: raise ValueError('OBJ vertex limit or invalid vertex')
            v=tuple(float(x) for x in line[1:4])
            if not all(math.isfinite(x) and abs(x)<=100000 for x in v): raise ValueError('Invalid OBJ position')
            verts.append(v)
        elif line[0] in ('f','l'):
            face=line[0]=='f'
            if len(line)<(4 if face else 3) or len(line)>MAX_VERTICES+1: raise ValueError('Invalid OBJ polygon or line')
            indices=[]
            for token in line[1:]:
                i=int(token.split('/')[0]); idx=i-1 if i>0 else len(verts)+i
                if i==0 or not 0<=idx<len(verts): raise ValueError('OBJ index outside available vertices')
                indices.append(idx)
            for a,b in zip(indices,indices[1:]+(indices[:1] if face else [])):
                if a!=b: edges.add(tuple(sorted((a,b))))
            if len(edges)>MAX_EDGES: raise ValueError('OBJ edge limit exceeded')
    if not verts or not edges: raise ValueError('OBJ must contain vertices and faces or lines')
    return verts,sorted(edges)

def validate_payload(ext,payload):
    if ext=='.obj':
        obj_faces(payload); return parse_obj(payload)
    if ext=='.png' and not payload.startswith(b'\x89PNG\r\n\x1a\n'): raise ValueError('Invalid PNG signature')
    if ext in ('.jpg','.jpeg') and not (payload.startswith(b'\xff\xd8\xff') and payload.endswith(b'\xff\xd9')): raise ValueError('Invalid JPEG signature')
    decode_texture(payload,ext)
    return None

def atomic(path,payload):
    with tempfile.NamedTemporaryFile(dir=path.parent,prefix='.asset-',delete=False) as f:
        tmp=f.name
        try: f.write(payload); f.flush(); os.fsync(f.fileno())
        except BaseException: f.close(); os.unlink(tmp); raise
    try: os.replace(tmp,path)
    finally:
        if os.path.exists(tmp): os.unlink(tmp)

class Assets:
    def __init__(self,project):
        self.root=project.root; self.path=p.no_links(self.root,p.safe_path(INDEX)); self.original=None; self.cache={}; self.texture_cache={}; self.face_cache={}; self.records={}
        if self.path.exists():
            if self.path.stat().st_size>128*1024: raise ValueError('Asset index too large')
            self.original=self.path.read_bytes(); data=json.loads(self.original)
            if not isinstance(data,dict) or data.get('schema')!=1 or not isinstance(data.get('assets'),list) or len(data['assets'])>MAX_ASSETS: raise ValueError('Invalid asset index')
            for row in data['assets']:
                if not isinstance(row,dict) or set(row)!={'id','name','extension','kind','size'}: raise ValueError('Invalid asset record')
                key=asset_id(row['id']); ext=row['extension']; name=row['name']; size=row['size']
                if key in self.records or not isinstance(ext,str) or ext not in TYPES or row['kind']!=TYPES[ext] or not isinstance(name,str) or not 1<=len(name)<=120 or any(ord(c)<32 for c in name) or type(size)!=int or not 0<size<=MAX_FILE: raise ValueError('Invalid asset record')
                self.records[key]=row
            if sum(r['size'] for r in self.records.values())>MAX_TOTAL: raise ValueError('Asset storage budget exceeded')
    def location(self,row): return p.no_links(self.root,p.safe_path('studio-assets/'+asset_id(row['id'])+row['extension']))
    def read(self,row):
        path=self.location(row)
        with path.open('rb') as f: payload=f.read(MAX_FILE+1)
        if len(payload)!=row['size'] or hashlib.sha256(payload).hexdigest()!=row['id']: raise ValueError('Asset integrity check failed: '+row['name'])
        return payload
    def model(self,key):
        row=self.records.get(key)
        if not row or row['kind']!='Model': raise ValueError('Model missing from library')
        if key not in self.cache:
            if len(self.cache)>=8: self.cache.pop(next(iter(self.cache)))
            self.cache[key]=parse_obj(self.read(row))
        return self.cache[key]
    def texture(self,key):
        row=self.records.get(key)
        if not row or row['kind']!='Texture': raise ValueError('Texture missing from library')
        if key not in self.texture_cache:
            if len(self.texture_cache)>=8: self.texture_cache.pop(next(iter(self.texture_cache)))
            self.texture_cache[key]=decode_texture(self.read(row),row['extension'])
        return self.texture_cache[key]
    def faces(self,key):
        if key not in self.face_cache:
            if len(self.face_cache)>=8: self.face_cache.pop(next(iter(self.face_cache)))
            self.face_cache[key]=obj_faces(self.read(self.records[key]))
        return self.face_cache[key]
    def import_file(self,source):
        source=Path(source); ext=source.suffix.lower()
        if ext not in (*TYPES,'.gltf','.glb','.blend') or not source.is_file() or p.linked(source): raise ValueError('Choose a regular OBJ, glTF, GLB, BLEND, PNG or JPEG file')
        if ext in ('.gltf','.glb','.blend'):
            payload=convert_blend(source) if ext=='.blend' else convert(source); ext='.obj'
        else:
            with source.open('rb') as f: payload=f.read(MAX_FILE+1)
        if not 0<len(payload)<=MAX_FILE: raise ValueError('Asset exceeds 8 MiB or is empty')
        model=validate_payload(ext,payload); key=hashlib.sha256(payload).hexdigest()
        if key in self.records:
            self.read(self.records[key]); return key
        if len(self.records)>=MAX_ASSETS or sum(r['size'] for r in self.records.values())+len(payload)>MAX_TOTAL: raise ValueError('Asset library budget exceeded')
        p.require(not p.linked(self.path),'Linked asset index rejected')
        current=self.path.read_bytes() if self.path.exists() else None
        if current!=self.original: raise ValueError('Asset index changed externally; reopen project')
        name=source.name[:120]
        if any(ord(c)<32 for c in name): raise ValueError('Invalid asset filename')
        row={'id':key,'name':name,'extension':ext,'kind':TYPES[ext],'size':len(payload)}
        target=self.location(row); target.parent.mkdir(exist_ok=True)
        # Identical orphan files from interrupted imports may be reused, never overwrite a different file.
        if target.exists(): self.read(row)
        else: atomic(target,payload)
        data={'schema':1,'assets':[*self.records.values(),row]}; encoded=(json.dumps(data,indent=2)+'\n').encode()
        atomic(self.path,encoded); self.original=encoded; self.records[key]=row
        if model is not None:
            if len(self.cache)>=8: self.cache.pop(next(iter(self.cache)))
            self.cache[key]=model
        return key
