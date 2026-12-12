"""Bounded CPU scene preview. Not the Raylib runtime or a PBR renderer."""
import io,math

def decode_texture(payload, extension):
    try:
        from PIL import Image
    except ImportError as e: raise ValueError('Image decoder unavailable; run Eleeveon desktop setup to install Pillow') from e
    try:
        with Image.open(io.BytesIO(payload)) as im:
            if im.format != ('PNG' if extension=='.png' else 'JPEG') or not 0<im.width<=4096 or not 0<im.height<=4096 or im.width*im.height>8_388_608: raise ValueError('Unsupported image format or dimensions')
            im.load(); image=im.convert('RGB'); image.thumbnail((256,256)); return image
    except (OSError,Image.DecompressionBombError) as e: raise ValueError('Invalid or oversized image') from e

def obj_faces(payload):
    """Read polygon corners and texture coordinates. Convex polygon fan triangulation."""
    positions=0; uv=[]; faces=[]
    for raw in payload.decode('utf-8-sig').splitlines():
        a=raw.split('#',1)[0].split()
        if not a: continue
        if a[0]=='v': positions+=1
        elif a[0]=='vt':
            if len(a)<3 or len(uv)>=16384: raise ValueError('Invalid or oversized OBJ UV data')
            t=tuple(float(v) for v in a[1:3]);
            if not all(math.isfinite(v) and abs(v)<=100000 for v in t): raise ValueError('Invalid UV')
            uv.append(t)
        elif a[0]=='f':
            corners=[]
            for token in a[1:]:
                p=token.split('/'); v=int(p[0]); v=v-1 if v>0 else positions+v; t=None
                if len(p)>1 and p[1] and uv:
                    i=int(p[1]); i=i-1 if i>0 else len(uv)+i
                    if not 0<=i<len(uv): raise ValueError('UV index out of range')
                    t=uv[i]
                corners.append((v,t))
            for i in range(1,len(corners)-1):
                faces.append((corners[0],corners[i],corners[i+1]))
                if len(faces)>8192: raise ValueError('Face budget exceeded')
    return faces

def primitive_faces(kind):
    quads={'Plane':[(0,1,2,3)],'Box':[(0,1,2,3),(4,7,6,5),(0,4,5,1),(1,5,6,2),(2,6,7,3),(3,7,4,0)],'Pyramid':[(0,1,2,3),(0,4,1),(1,4,2),(2,4,3),(3,4,0)]}[kind]
    result=[]
    for face in quads:
        coords=[(0,0),(1,0),(1,1),(0,1)] if len(face)==4 else [(0,0),(.5,1),(1,0)]
        a=list(zip(face,coords)); result.extend((a[0],a[i],a[i+1]) for i in range(1,len(a)-1))
    return result

def shade(vs,material):
    a,b,c=vs; u=[b[i]-a[i] for i in range(3)]; v=[c[i]-a[i] for i in range(3)]; n=(u[1]*v[2]-u[2]*v[1],u[2]*v[0]-u[0]*v[2],u[0]*v[1]-u[1]*v[0]); length=math.hypot(*n)
    diffuse=abs(sum(x*y for x,y in zip(n,(.4,.8,.447)))/length) if length>1e-10 else 0
    rough=material['roughness']; metal=material['metallic']; return .23+.64*diffuse+.26*(1-rough)*diffuse**(2+14*rough)*(1+metal)

def render(width,height,triangles):
    """Orthographic z-buffer, nearest-neighbour UVs and approximate material lighting.
    Triangles: (screen xyz triples, UVs, material, PIL image or None)."""
    from PIL import Image
    if not 1<=width<=400 or not 1<=height<=300: raise ValueError('Preview resolution exceeds budget')
    out=Image.new('RGB',(width,height),'#101b28'); pix=out.load(); depth=[float('-inf')]*(width*height); budget=2_000_000; skipped=0
    for points,uv,mat,texture in triangles:
        a,b,c=points; den=(b[1]-c[1])*(a[0]-c[0])+(c[0]-b[0])*(a[1]-c[1])
        if abs(den)<1e-9: continue
        lo=max(0,math.floor(min(p[0] for p in points))); hi=min(width-1,math.ceil(max(p[0] for p in points))); top=max(0,math.floor(min(p[1] for p in points))); bottom=min(height-1,math.ceil(max(p[1] for p in points)))
        cost=max(0,hi-lo+1)*max(0,bottom-top+1)
        if cost>budget: skipped+=1; continue
        budget-=cost; factor=shade(points,mat); color=tuple(int(mat['color'][i:i+2],16) for i in (1,3,5)); tp=texture.load() if texture is not None and all(t is not None for t in uv) else None
        for y in range(top,bottom+1):
            for x in range(lo,hi+1):
                p=((b[1]-c[1])*(x+.5-c[0])+(c[0]-b[0])*(y+.5-c[1]))/den; q=((c[1]-a[1])*(x+.5-c[0])+(a[0]-c[0])*(y+.5-c[1]))/den; r=1-p-q
                if min(p,q,r)<-1e-7: continue
                z=p*a[2]+q*b[2]+r*c[2]; index=y*width+x
                if z<=depth[index]: continue
                depth[index]=z; base=color
                if tp is not None:
                    u=p*uv[0][0]+q*uv[1][0]+r*uv[2][0]; v=p*uv[0][1]+q*uv[1][1]+r*uv[2][1]; t=tp[min(texture.width-1,int((u%1)*texture.width)),min(texture.height-1,int(((1-v)%1)*texture.height))]; base=tuple(a*b/255 for a,b in zip(color,t))
                pix[x,y]=tuple(max(0,min(255,round(v*factor))) for v in base)
    return out,skipped
