"""Lightweight orthographic 3D wireframe editor with persistent transforms."""
import math
import tkinter as tk
from tkinter import ttk, messagebox
from .scene import Scene, KINDS, geometry
from .terrain import vertices
from .assets import default_material
from .preview import render, primitive_faces
import io,base64

class ScenePanel(ttk.Frame):
    def __init__(self,parent):
        super().__init__(parent); self.scene=None; self.terrain=None; self.assets=None; self.selected=None; self.yaw=.65; self.pitch=.55; self.zoom=40; self.drag=None; self.shaded=tk.BooleanVar(value=False); self.preview_image=None
        tools=ttk.Frame(self); tools.pack(fill='x')
        for kind in KINDS: ttk.Button(tools,text='+ '+kind,command=lambda k=kind:self.add(k)).pack(side='left')
        ttk.Button(tools,text='Duplicate',command=self.duplicate).pack(side='left')
        ttk.Button(tools,text='Delete',command=self.remove).pack(side='left')
        ttk.Button(tools,text='Reset view',command=self.reset).pack(side='left')
        ttk.Checkbutton(tools,text='Shaded',variable=self.shaded,command=self.draw).pack(side='left')
        body=ttk.Panedwindow(self,orient='horizontal'); body.pack(fill='both',expand=True)
        self.tree=ttk.Treeview(body,show='tree',selectmode='browse',height=6); body.add(self.tree,weight=1)
        self.canvas=tk.Canvas(body,background='#101b28',highlightthickness=0,width=320,height=240); body.add(self.canvas,weight=4)
        self.tree.bind('<<TreeviewSelect>>',self.select); self.canvas.bind('<Configure>',lambda e:self.draw())
        self.canvas.bind('<Button-1>',self.pick); self.canvas.bind('<ButtonPress-3>',self.start_drag); self.canvas.bind('<B3-Motion>',self.orbit)
        self.canvas.bind('<MouseWheel>',lambda e:self.change_zoom(1.15 if e.delta>0 else 1/1.15)); self.canvas.bind('<Button-4>',lambda e:self.change_zoom(1.15)); self.canvas.bind('<Button-5>',lambda e:self.change_zoom(1/1.15))
        inspector=ttk.Frame(self); inspector.pack(fill='x',pady=4); self.fields={}
        for row,(name,n) in enumerate((('name',1),('position',3),('rotation',3),('scale',3),('color',1),('roughness',1),('metallic',1))):
            ttk.Label(inspector,text=name.title()).grid(row=row,column=0,sticky='w')
            self.fields[name]=[ttk.Entry(inspector,width=12) for _ in range(n)]
            for col,entry in enumerate(self.fields[name],1): entry.grid(row=row,column=col,sticky='ew',padx=2)
        ttk.Button(inspector,text='Apply & save',command=self.apply).grid(row=0,column=4,rowspan=2,padx=4)
        self.texture_label=ttk.Label(inspector,text='Texture: none',wraplength=220); self.texture_label.grid(row=2,column=4,rowspan=3,sticky='w')
        self.status=ttk.Label(self,text='Open a project. Right-drag to orbit; wheel to zoom.'); self.status.pack(anchor='w')
    def load(self,scene,terrain=None,assets=None): self.scene=scene; self.terrain=terrain; self.assets=assets; self.selected=None; self.refresh()
    def attempt(self,fn):
        try:
            if not self.scene: raise ValueError('Open a project first')
            fn(); self.status.configure(text='Scene saved. Right-drag to orbit; wheel to zoom.')
        except (OSError,ValueError) as exc: messagebox.showerror('Scene editor',str(exc),parent=self)
    def add(self,kind):
        def action(): self.selected=self.scene.add(kind); self.refresh()
        self.attempt(action)
    def duplicate(self):
        if not self.selected: return
        def action(): self.selected=self.scene.duplicate(self.selected); self.refresh()
        self.attempt(action)
    def remove(self):
        if not self.selected or not messagebox.askyesno('Delete object','Remove selected object from scene?',parent=self): return
        def action(): self.scene.remove(self.selected); self.selected=None; self.refresh()
        self.attempt(action)
    def apply(self):
        if not self.selected: return
        def action():
            obj=next(o for o in self.scene.objects if o['id']==self.selected)
            mat=dict(obj.get('material',default_material())); mat.update(color=self.fields['color'][0].get(),roughness=float(self.fields['roughness'][0].get()),metallic=float(self.fields['metallic'][0].get()))
            self.scene.update(self.selected,self.fields['name'][0].get(),*[ [float(e.get()) for e in self.fields[k]] for k in ('position','rotation','scale')],appearance=mat); self.refresh()
        self.attempt(action)
    def refresh(self):
        self.tree.delete(*self.tree.get_children())
        for o in self.scene.objects if self.scene else []: self.tree.insert('','end',iid=o['id'],text=o['name']+' · '+o['kind'])
        if self.selected: self.tree.selection_set(self.selected)
        self.populate(); self.draw()
    def populate(self):
        obj=next((o for o in self.scene.objects if o['id']==self.selected),None) if self.scene else None
        for name,entries in self.fields.items():
            vals=([obj[name]] if name=='name' else obj[name] if name in ('position','rotation','scale') else [obj.get('material',default_material())[name]]) if obj else ['']*len(entries)
            for e,v in zip(entries,vals): e.delete(0,'end'); e.insert(0,str(v))
        texture=obj.get('material',default_material())['texture'] if obj else None
        row=self.assets.records.get(texture) if self.assets and texture else None
        self.texture_label.configure(text='Texture: '+(row['name'] if row else 'missing' if texture else 'none'))
    def select(self,event=None):
        sel=self.tree.selection(); self.selected=sel[0] if sel else None; self.populate(); self.draw()
    def pick(self,event):
        for item in reversed(self.canvas.find_overlapping(event.x-5,event.y-5,event.x+5,event.y+5)):
            for tag in self.canvas.gettags(item):
                if tag.startswith('obj:'): self.tree.selection_set(tag[4:]); self.select(); return
    def start_drag(self,e): self.drag=(e.x,e.y)
    def orbit(self,e):
        if self.drag: self.yaw+=(e.x-self.drag[0])*.01; self.pitch=max(-1.45,min(1.45,self.pitch+(e.y-self.drag[1])*.01)); self.drag=(e.x,e.y); self.draw()
    def change_zoom(self,factor): self.zoom=max(.01,min(250,self.zoom*factor)); self.draw()
    def reset(self):
        self.yaw=.65; self.pitch=.55; self.zoom=40
        if self.terrain and self.terrain.data:
            d=self.terrain.data; extent=max(d['size'],2*max(abs(h) for h in d['heights']),1)
            self.zoom=max(.01,min(250,min(max(200,self.canvas.winfo_width()),max(150,self.canvas.winfo_height()))/(extent*1.8)))
        self.draw()
    def project(self,v):
        x,y,z=v; u=x*math.cos(self.yaw)-z*math.sin(self.yaw); d=x*math.sin(self.yaw)+z*math.cos(self.yaw)
        return (self.canvas.winfo_width()/2+u*self.zoom,self.canvas.winfo_height()/2-(y*math.cos(self.pitch)-d*math.sin(self.pitch))*self.zoom)
    def draw(self):
        c=self.canvas; c.delete('all')
        if self.shaded.get():
            try: self.draw_shaded(); return
            except (OSError,ValueError,ImportError) as exc:
                self.shaded.set(False); self.status.configure(text='Shaded preview unavailable: '+str(exc))
        for i in range(-10,11) if not (self.terrain and self.terrain.data) else []:
            c.create_line(*self.project((i,0,-10)),*self.project((i,0,10)),fill='#314254'); c.create_line(*self.project((-10,0,i)),*self.project((10,0,i)),fill='#314254')
        if self.terrain and self.terrain.data:
            d=self.terrain.data; rows=vertices(d); color={'Grassland':'#77996a','Desert':'#c0a46c','Forest':'#508964','Snow':'#c4d4e2'}[d['biome']]
            for row in rows:
                c.create_line(*(p for v in row for p in self.project(v)),fill=color,tags=('terrain',))
            for col in zip(*rows):
                c.create_line(*(p for v in col for p in self.project(v)),fill=color,tags=('terrain',))
            if d['water_enabled']:
                r=d['size']/2; y=d['water_level']; points=[(-r,y,-r),(r,y,-r),(r,y,r),(-r,y,r),(-r,y,-r)]
                c.create_line(*(p for v in points for p in self.project(v)),fill='#65b8ee',dash=(4,3),width=2,tags=('water',))
        for v,color in [((2,0,0),'#f07878'),((0,2,0),'#7fda91'),((0,0,2),'#70a6ef')]: c.create_line(*self.project((0,0,0)),*self.project(v),fill=color,width=2)
        budget=30000; skipped=0
        for obj in self.scene.objects if self.scene else []:
            try:
                model=self.assets.model(obj['asset']) if obj['kind']=='Model' and self.assets else None
                verts,edges=geometry(obj,model)
            except (OSError,ValueError): skipped+=1; continue
            if len(edges)>budget: skipped+=1; continue
            budget-=len(edges); points=[self.project(v) for v in verts]; color=obj.get('material',default_material())['color']
            for a,b in edges: c.create_line(*points[a],*points[b],fill=color,width=3 if obj['id']==self.selected else 1,tags=('obj:'+obj['id'],))
        if skipped: c.create_text(8,25,anchor='nw',fill='#ffc86b',text=f'{skipped} objects not drawn (missing geometry or preview budget)')
        c.create_text(8,8,anchor='nw',fill='#dce8f2',text='3D wireframe • metres / degrees')

    def draw_shaded(self):
        c=self.canvas; cw=max(1,c.winfo_width()); ch=max(1,c.winfo_height()); scale=min(1,400/cw,300/ch); w=max(1,int(cw*scale)); h=max(1,int(ch*scale)); triangles=[]; skipped=0
        def projected(v):
            x,y,z=v; sx,sy=self.project(v); d=x*math.sin(self.yaw)+z*math.cos(self.yaw)
            return sx*scale,sy*scale,(y*math.sin(self.pitch)+d*math.cos(self.pitch))*self.zoom*scale
        for obj in self.scene.objects if self.scene else []:
            try:
                model=self.assets.model(obj['asset']) if obj['kind']=='Model' else None
                verts,_=geometry(obj,model); faces=self.assets.faces(obj['asset']) if model is not None else primitive_faces(obj['kind']); mat=obj.get('material',default_material()); tex=self.assets.texture(mat['texture']) if mat['texture'] else None
                pts=[projected(v) for v in verts]
                if len(triangles)+len(faces)>8192: skipped+=1; continue
                for face in faces: triangles.append(([pts[i] for i,_ in face],[uv for _,uv in face],mat,tex))
            except (ValueError,OSError,KeyError): skipped+=1
        if self.terrain and self.terrain.data:
            rows=vertices(self.terrain.data,max_resolution=17); mat=default_material(); mat['color']={'Grassland':'#77996a','Desert':'#c0a46c','Forest':'#508964','Snow':'#c4d4e2'}[self.terrain.data['biome']]
            for i in range(len(rows)-1):
                for j in range(len(rows[i])-1):
                    for vs in ((rows[i][j],rows[i+1][j],rows[i][j+1]),(rows[i+1][j],rows[i+1][j+1],rows[i][j+1])): triangles.append(([projected(v) for v in vs],[None]*3,mat,None))
        image,n=render(w,h,triangles); buf=io.BytesIO(); image.save(buf,format='PNG'); self.preview_image=tk.PhotoImage(data=base64.b64encode(buf.getvalue()).decode(),format='png'); c.create_image(cw/2,ch/2,image=self.preview_image,tags=('shaded',))
        c.create_text(8,8,anchor='nw',fill='#dce8f2',text='Shaded CPU preview • select objects in hierarchy')
        if skipped or n: c.create_text(8,25,anchor='nw',fill='#ffc86b',text=f'Preview omitted {skipped} objects / {n} triangles')
