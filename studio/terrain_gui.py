"""Top-down height editing with bounded previews and saved environment settings."""
import tkinter as tk
from tkinter import ttk, messagebox
from .terrain import BIOMES, MODES, RESOLUTIONS

PALETTES = {'Grassland': (74,125,72), 'Desert': (183,145,86), 'Forest': (44,96,66), 'Snow': (180,198,209)}

class TerrainPanel(ttk.Frame):
    def __init__(self,parent,on_change):
        super().__init__(parent); self.terrain=None; self.on_change=on_change; self.bounds=None
        top=ttk.Frame(self); top.pack(fill='x')
        self.resolution=tk.StringVar(value='33'); self.size=tk.StringVar(value='64')
        ttk.Label(top,text='Grid').pack(side='left'); ttk.Combobox(top,textvariable=self.resolution,values=RESOLUTIONS,state='readonly',width=4).pack(side='left')
        ttk.Label(top,text='Size (m)').pack(side='left',padx=3); ttk.Entry(top,textvariable=self.size,width=7).pack(side='left')
        ttk.Button(top,text='Create / reset',command=self.create).pack(side='left',padx=3)
        ttk.Button(top,text='Undo',command=self.undo).pack(side='left')
        brushes=ttk.Frame(self); brushes.pack(fill='x',pady=4)
        self.mode=tk.StringVar(value='Raise'); self.radius=tk.StringVar(value='8'); self.amount=tk.StringVar(value='2'); self.target=tk.StringVar(value='0')
        ttk.Combobox(brushes,textvariable=self.mode,values=MODES,state='readonly',width=8).pack(side='left')
        ttk.Label(brushes,text='Radius (m)').pack(side='left',padx=2); ttk.Entry(brushes,textvariable=self.radius,width=6).pack(side='left')
        values=ttk.Frame(self); values.pack(fill='x')
        for label,var in [('Strength',self.amount),('Target (m)',self.target)]:
            ttk.Label(values,text=label).pack(side='left',padx=2); ttk.Entry(values,textvariable=var,width=6).pack(side='left')
        self.canvas=tk.Canvas(self,background='#101b28',highlightthickness=0,width=320,height=240); self.canvas.pack(fill='both',expand=True)
        self.canvas.bind('<Configure>',lambda e:self.draw()); self.canvas.bind('<Button-1>',self.paint)
        env=ttk.Frame(self); env.pack(fill='x',pady=4)
        self.biome=tk.StringVar(value='Grassland'); self.water=tk.BooleanVar(); self.level=tk.StringVar(value='-1'); self.time=tk.StringVar(value='12')
        ttk.Label(env,text='Biome').grid(row=0,column=0,sticky='w'); ttk.Combobox(env,textvariable=self.biome,values=BIOMES,state='readonly',width=10).grid(row=0,column=1)
        ttk.Checkbutton(env,text='Water',variable=self.water).grid(row=0,column=2); ttk.Entry(env,textvariable=self.level,width=7).grid(row=0,column=3)
        ttk.Label(env,text='Time (0–24 h)').grid(row=1,column=0,sticky='w'); ttk.Entry(env,textvariable=self.time,width=7).grid(row=1,column=1,sticky='w')
        ttk.Button(env,text='Save environment',command=self.environment).grid(row=1,column=2,columnspan=2,sticky='ew')
        self.status=ttk.Label(self,text='Open a project and create terrain. Click the map to sculpt.'); self.status.pack(anchor='w')
    def load(self,terrain):
        self.terrain=terrain; self.sync(); self.draw()
    def sync(self):
        d=self.terrain.data if self.terrain else None
        if d:
            for var,key in [(self.resolution,'resolution'),(self.size,'size'),(self.biome,'biome'),(self.water,'water_enabled'),(self.level,'water_level'),(self.time,'time_of_day')]: var.set(d[key])
        else:
            for var,value in [(self.resolution,'33'),(self.size,'64'),(self.biome,'Grassland'),(self.water,False),(self.level,'-1'),(self.time,'12')]: var.set(value)
    def attempt(self,fn,sync=False):
        try:
            if not self.terrain: raise ValueError('Open a project first')
            fn()
            if sync: self.sync()
            self.draw(); self.on_change(); self.status.configure(text='Terrain saved. Click map to sculpt; Scene tab shows relief.')
        except (OSError,ValueError) as exc: messagebox.showerror('Terrain editor',str(exc),parent=self)
    def create(self):
        if self.terrain and self.terrain.data is not None and not messagebox.askyesno('Reset terrain','Replace existing terrain? You can undo during this session.',parent=self): return
        def action():
            self.terrain.create(int(self.resolution.get()),float(self.size.get()))
            self.radius.set(str(round(self.terrain.data['size']/(self.terrain.data['resolution']-1)*4,3)))
        self.attempt(action,True)
    def undo(self): self.attempt(lambda:self.terrain.undo(),True)
    def environment(self): self.attempt(lambda:self.terrain.environment(self.biome.get(),self.water.get(),float(self.level.get()),float(self.time.get())))
    def paint(self,e):
        if not self.bounds or not self.terrain or self.terrain.data is None: return
        x,y,w=self.bounds
        if not (x<=e.x<=x+w and y<=e.y<=y+w): return
        size=self.terrain.data['size']; world_x=((e.x-x)/w-.5)*size; world_z=((e.y-y)/w-.5)*size
        self.attempt(lambda:self.terrain.brush(world_x,world_z,float(self.radius.get()),float(self.amount.get()),self.mode.get(),float(self.target.get())))
    def draw(self):
        c=self.canvas; c.delete('all'); self.bounds=None
        d=self.terrain.data if self.terrain else None
        if d is None:
            c.create_text(12,12,anchor='nw',fill='#dce8f2',text='No terrain yet. Create a grid to begin.'); return
        n=d['resolution']; h=d['heights']; side=min(c.winfo_width()-16,c.winfo_height()-38)
        if side<20: return
        x=(c.winfo_width()-side)/2; y=8; self.bounds=(x,y,side); step=side/(n-1)
        lo,hi=min(h),max(h); spread=max(1,hi-lo); base=PALETTES[d['biome']]
        light=.6+.4*max(0,1-abs(d['time_of_day']-12)/12)
        for j in range(n-1):
            for i in range(n-1):
                k=j*n+i; v=(h[k]+h[k+1]+h[k+n]+h[k+n+1])/4
                rgb=(41,105,153) if d['water_enabled'] and v<d['water_level'] else tuple(min(255,int((b*.75+70*(v-lo)/spread)*light)) for b in base)
                color='#%02x%02x%02x'%rgb
                c.create_rectangle(x+i*step,y+j*step,x+(i+1)*step+.4,y+(j+1)*step+.4,fill=color,outline='',tags=('terrain-cell',))
        c.create_rectangle(x,y,x+side,y+side,outline='#a6c8dd')
        c.create_text(8,y+side+5,anchor='nw',fill='#dce8f2',text=f'{n}×{n} • {d["size"]:g} m • elevation {lo:.1f} to {hi:.1f} m')
