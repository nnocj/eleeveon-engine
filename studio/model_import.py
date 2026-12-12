"""Bounded static glTF/GLB geometry import; canonical OBJ output, no network reads."""
import base64,json,math,struct
from pathlib import Path
from urllib.parse import unquote
LIMIT=8*1024*1024
VERTICES=4096

def convert(source):
    source=Path(source)
    with source.open('rb') as f: raw=f.read(LIMIT+1)
    if len(raw)>LIMIT: raise ValueError('Model exceeds 8 MiB')
    try: return _convert(source,raw)
    except (KeyError,IndexError,TypeError,OverflowError,struct.error,RecursionError) as e: raise ValueError('Malformed glTF model') from e

def _convert(source,raw):
    binary=None
    if source.suffix.lower()=='.glb':
        magic,version,length=struct.unpack_from('<4sII',raw)
        if magic!=b'glTF' or version!=2 or length!=len(raw): raise ValueError('Invalid GLB header')
        pos=12; chunks={}
        while pos<len(raw):
            size,kind=struct.unpack_from('<II',raw,pos); pos+=8
            if size%4 or pos+size>len(raw) or kind in chunks: raise ValueError('Invalid GLB chunk')
            chunks[kind]=raw[pos:pos+size]; pos+=size
        doc=json.loads(chunks[0x4e4f534a]); binary=chunks.get(0x004e4942)
    else: doc=json.loads(raw)
    if doc['asset']['version']!='2.0' or doc.get('extensionsRequired'): raise ValueError('Only glTF 2.0 without required extensions is supported')
    buffers=[]; total=0
    for i,b in enumerate(doc['buffers']):
        n=b['byteLength']; uri=b.get('uri')
        if type(n)!=int or not 0<=n<=LIMIT or total+n>LIMIT: raise ValueError('glTF buffer budget exceeded')
        if uri is None and i==0 and binary is not None: data=binary
        elif isinstance(uri,str) and uri.startswith(('data:application/octet-stream;base64,','data:application/gltf-buffer;base64,')): data=base64.b64decode(uri.split(',',1)[1],validate=True)
        elif isinstance(uri,str):
            name=unquote(uri)
            if not name or any(c in name for c in '/\\:?#\x00') or name in ('.','..'): raise ValueError('Only sibling local glTF buffers are allowed')
            path=source.parent/name
            if path.is_symlink() or not path.is_file(): raise ValueError('Missing or linked glTF buffer')
            with path.open('rb') as f: data=f.read(n+1)
        else: raise ValueError('Missing glTF buffer')
        if len(data)<n or len(data)>n+(3 if uri is None else 0): raise ValueError('glTF buffer length mismatch')
        buffers.append(data[:n]); total+=n
    def item(seq,i):
        if type(i)!=int or not 0<=i<len(seq): raise ValueError('Invalid glTF index')
        return seq[i]
    def access(i,kind):
        a=item(doc['accessors'],i); v=item(doc['bufferViews'],a['bufferView']); count=a['count']; typ=a['componentType']
        if a.get('sparse') or a.get('normalized') or a['type']!=kind or type(count)!=int or not 0<count<=24576: raise ValueError('Unsupported glTF accessor')
        fmt={'VEC3':{5126:'fff'},'VEC2':{5126:'ff'},'SCALAR':{5121:'B',5123:'H',5125:'I'}}[kind].get(typ)
        if not fmt: raise ValueError('Unsupported glTF component type')
        size=struct.calcsize('<'+fmt); stride=v.get('byteStride',size); off=a.get('byteOffset',0); start=v.get('byteOffset',0); length=v['byteLength']; data=item(buffers,v['buffer'])
        if any(type(x)!=int or x<0 for x in (off,start,length,stride)) or stride<size or start+length>len(data) or off+(count-1)*stride+size>length: raise ValueError('glTF accessor out of range')
        return [struct.unpack_from('<'+fmt,data,start+off+j*stride) for j in range(count)]
    identity=(1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1)
    def mul(a,b): return tuple(sum(a[k*4+r]*b[c*4+k] for k in range(4)) for c in range(4) for r in range(4))
    def matrix(node):
        if 'matrix' in node:
            m=tuple(node['matrix'])
            if len(m)!=16 or tuple(m[i] for i in (3,7,11,15))!=(0,0,0,1): raise ValueError('Invalid affine matrix')
            return m
        x,y,z,w=node.get('rotation',[0,0,0,1]); sx,sy,sz=node.get('scale',[1,1,1]); tx,ty,tz=node.get('translation',[0,0,0]); norm=math.sqrt(x*x+y*y+z*z+w*w)
        if not .99<=norm<=1.01: raise ValueError('Invalid rotation quaternion')
        x,y,z,w=(v/norm for v in (x,y,z,w))
        return ((1-2*y*y-2*z*z)*sx,(2*x*y+2*w*z)*sx,(2*x*z-2*w*y)*sx,0,(2*x*y-2*w*z)*sy,(1-2*x*x-2*z*z)*sy,(2*y*z+2*w*x)*sy,0,(2*x*z+2*w*y)*sz,(2*y*z-2*w*x)*sz,(1-2*x*x-2*y*y)*sz,0,tx,ty,tz,1)
    verts=[]; uv=[]; faces=[]; nodes=doc.get('nodes',[]); visited=set()
    def walk(i,parent,depth=0):
        if depth>64 or i in visited or len(visited)>=1024: raise ValueError('Invalid or oversized glTF node tree')
        node=item(nodes,i); visited.add(i); m=mul(parent,matrix(node))
        if 'skin' in node: raise ValueError('Skinned meshes require a static export')
        if 'mesh' in node:
            for prim in item(doc['meshes'],node['mesh'])['primitives']:
                if prim.get('mode',4)!=4 or prim.get('targets') or prim.get('extensions'): raise ValueError('Only static triangle meshes supported')
                pos=access(prim['attributes']['POSITION'],'VEC3'); tex=access(prim['attributes']['TEXCOORD_0'],'VEC2') if 'TEXCOORD_0' in prim['attributes'] else None
                if len(verts)+len(pos)>VERTICES or tex is not None and len(tex)!=len(pos): raise ValueError('glTF vertex budget or UV mismatch')
                idx=[v[0] for v in access(prim['indices'],'SCALAR')] if 'indices' in prim else list(range(len(pos)))
                if len(idx)%3 or any(not 0<=j<len(pos) for j in idx) or len(faces)+len(idx)//3>8192: raise ValueError('Invalid glTF indices or face budget')
                start=len(verts); tstart=len(uv)
                for x,y,z in pos:
                    v=tuple(m[r]*x+m[4+r]*y+m[8+r]*z+m[12+r] for r in range(3))
                    if not all(math.isfinite(c) and abs(c)<=100000 for c in v): raise ValueError('Invalid transformed position')
                    verts.append(v)
                if tex is not None:
                    if not all(math.isfinite(v) and abs(v)<=100000 for t in tex for v in t): raise ValueError('Invalid UV')
                    uv.extend((u,1-v) for u,v in tex)
                for j in range(0,len(idx),3): faces.append('f '+' '.join(str(start+k+1)+('/'+str(tstart+k+1) if tex is not None else '') for k in idx[j:j+3]))
        for child in node.get('children',[]): walk(child,m,depth+1)
    scenes=doc.get('scenes',[])
    roots=item(scenes,doc.get('scene',0)).get('nodes',[]) if scenes else [i for i in range(len(nodes)) if not any(i in n.get('children',[]) for n in nodes)]
    for i in roots: walk(i,identity)
    if not faces: raise ValueError('No static triangles in selected glTF scene')
    return ('\n'.join(['v '+' '.join(map(str,v)) for v in verts]+['vt '+' '.join(map(str,t)) for t in uv]+faces)+'\n').encode()

def convert_blend(source):
    """Use a locally installed trusted Blender as a conversion tool, never save the input file."""
    import os,shutil,subprocess,tempfile
    source=Path(source).resolve(); exe=os.environ.get('ELEEVEON_BLENDER') or shutil.which('blender')
    if not exe and os.name=='nt':
        root=Path(os.environ.get('ProgramFiles','C:/Program Files'))/'Blender Foundation'
        options=sorted(root.glob('Blender */blender.exe'),reverse=True)
        if options: exe=str(options[0])
    if not exe or not Path(exe).is_file(): raise ValueError('Blender is needed for .blend conversion. Install Blender or set ELEEVEON_BLENDER to its executable, or export GLB/OBJ.')
    if source.stat().st_size>64*1024*1024: raise ValueError('Blend file exceeds 64 MiB conversion budget')
    with tempfile.TemporaryDirectory(prefix='eleeveon-blender-') as tmp:
        output=Path(tmp)/'converted.glb'
        # Only export static geometry; embedded scripts disabled before loading the file.
        script='import bpy,sys; p=sys.argv[-1]; result=bpy.ops.export_scene.gltf(filepath=p,export_format="GLB",export_animations=False,export_skins=False,export_morph=False,export_materials="NONE"); assert "FINISHED" in result'
        try:
            result=subprocess.run([str(exe),'--background','--factory-startup','--disable-autoexec',str(source),'--python-exit-code','7','--python-expr',script,'--',str(output)],cwd=tmp,stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL,timeout=120)
        except subprocess.TimeoutExpired as e: raise ValueError('Blender conversion timed out; export a smaller mesh') from e
        if result.returncode or not output.is_file(): raise ValueError('Blender conversion failed; try exporting a static GLB or OBJ')
        return convert(output)
