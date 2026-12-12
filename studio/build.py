"""Trusted local CMake builds and bounded Raylib scene snapshot export."""
import math, os, shutil, subprocess, tempfile
from contextlib import contextmanager
from pathlib import Path
from .scene import Scene, geometry
from .terrain import Terrain, vertices
from .assets import Assets, default_material
from .preview import primitive_faces, shade
from scripts import package_app as p
ROOT=Path(__file__).resolve().parents[1]
MAX_TRIANGLES=100000

def export_scene(project, directory):
    directory=Path(directory); directory.mkdir(exist_ok=False)
    scene,terrain,assets=Scene(project),Terrain(project),Assets(project)
    rows=[]; textures={}
    def emit(verts,faces,mat):
        texture=mat['texture']; idx=-1
        if texture and all(uv is not None for face in faces for _,uv in face):
            if texture not in textures:
                idx=len(textures); assets.texture(texture).save(directory/f'texture-{idx}.png'); textures[texture]=idx
            idx=textures[texture]
        for face in faces:
            if len(rows)>=MAX_TRIANGLES: raise ValueError('Scene exceeds runtime preview triangle budget')
            points=[verts[i] for i,_ in face]; factor=shade(points,mat)
            rgb=[max(0,min(255,round(int(mat['color'][i:i+2],16)*factor))) for i in (1,3,5)]
            values=[idx,*rgb]
            for point,(_,uv) in zip(points,face):
                if not all(math.isfinite(v) and abs(v)<=1e8 for v in point): raise ValueError('Transformed scene exceeds preview bounds')
                values.extend((*point,*(uv or (0,0))))
            rows.append(' '.join(str(v) for v in values))
    for obj in scene.objects:
        model=assets.model(obj['asset']) if obj['kind']=='Model' else None
        verts,_=geometry(obj,model); faces=assets.faces(obj['asset']) if model is not None else primitive_faces(obj['kind']); emit(verts,faces,obj.get('material',default_material()))
    if terrain.data:
        d=terrain.data; grid=vertices(d,65); mat=default_material(); mat['color']={'Grassland':'#77996a','Forest':'#508964','Desert':'#c0a46c','Snow':'#c4d4e2'}[d['biome']]
        for r in range(len(grid)-1):
            for c in range(len(grid[r])-1): emit([grid[r][c],grid[r][c+1],grid[r+1][c+1],grid[r+1][c]],primitive_faces('Plane'),mat)
        if d['water_enabled']:
            h=d['water_level']; s=d['size']/2; mat['color']='#377da7'; emit([(-s,h,-s),(s,h,-s),(s,h,s),(-s,h,s)],primitive_faces('Plane'),mat)
    out=directory/'scene.txt'; out.write_text(f'ELEEVSCENE1 {len(rows)} {len(textures)}\n'+''.join(f'texture-{i}.png\n' for i in range(len(textures)))+'\n'.join(rows)+'\n',encoding='ascii'); return out

def tool_env():
    env=os.environ.copy()
    if os.name=='nt':
        from scripts import dev_tools
        return dev_tools.environment('windows')
    if not shutil.which('cmake',path=env.get('PATH')) or not shutil.which('ninja',path=env.get('PATH')): raise ValueError('CMake and Ninja are required for development builds. Install the MSYS2 UCRT64 development tools or configure PATH.')
    return env

def run(args,cwd,env,log):
    with subprocess.Popen([str(a) for a in args],cwd=cwd,env=env,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True,encoding='utf-8',errors='replace') as proc:
        for line in proc.stdout: log(line.rstrip())
        if proc.wait(): raise ValueError('Command failed: '+str(args[0])+' (see build log)')

@contextmanager
def staged_build(project,sdk,preview=False,log=print):
    sdk=Path(sdk).resolve(strict=True)
    if not sdk.is_dir(): raise ValueError('Select the installed Engine SDK directory')
    env=tool_env(); cmake=shutil.which('cmake',path=env['PATH']); build_dir=p.no_links(project.root,p.safe_path('build-studio-preview' if preview else 'build-studio-app'))
    source=ROOT/'studio/runtime' if preview else project.root
    # Fresh install staging avoids launching stale executables after failed builds.
    build_dir.mkdir(exist_ok=True); stage=Path(tempfile.mkdtemp(prefix='stage-',dir=build_dir))
    try:
        run([cmake,'-S',source,'-B',build_dir,'-G','Ninja','-DCMAKE_BUILD_TYPE=Release','-DCMAKE_CXX_FLAGS_RELEASE=-O1 -DNDEBUG','-DCMAKE_PREFIX_PATH='+str(sdk)],project.root,env,log)
        run([cmake,'--build',build_dir,'--parallel','1'],project.root,env,log)
        run([cmake,'--install',build_dir,'--prefix',stage],project.root,env,log)
        exe=stage/(('scene-preview' if preview else 'application')+('.exe' if os.name=='nt' else ''))
        if not exe.is_file(): raise ValueError('Expected installed executable missing; project must provide application target')
        if preview: export_scene(project,stage/'scene')
        yield stage,exe,env
    finally: shutil.rmtree(stage)


def build(project,sdk,preview=False,log=print):
    with staged_build(project,sdk,preview,log) as (stage,exe,env):
        return run([exe],stage if preview else project.root,env,log)
