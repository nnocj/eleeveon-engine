"""Local asset browser; models can be placed repeatedly without copying geometry."""
from tkinter import ttk, filedialog, messagebox
from .assets import TYPES

class AssetPanel(ttk.Frame):
    def __init__(self,parent,scene_panel):
        super().__init__(parent); self.library=None; self.scene_panel=scene_panel
        toolbar=ttk.Frame(self); toolbar.pack(fill='x')
        for label,fn in [('Import asset',self.import_dialog),('Place model',self.place),('Assign texture',self.assign),('Clear texture',self.clear)]:
            ttk.Button(toolbar,text=label,command=fn).pack(side='left')
        self.tree=ttk.Treeview(self,columns=('kind','size'),show='tree headings',selectmode='browse')
        self.tree.heading('#0',text='Asset'); self.tree.heading('kind',text='Type'); self.tree.heading('size',text='KiB')
        self.tree.column('#0',width=190); self.tree.column('kind',width=75); self.tree.column('size',width=60)
        self.tree.pack(fill='both',expand=True)
        self.status=ttk.Label(self,text='OBJ, glTF/GLB, Blender models and PNG/JPEG textures. Select a scene object before assigning a texture.',wraplength=420); self.status.pack(fill='x',pady=5)
    def load(self,library): self.library=library; self.refresh()
    def refresh(self):
        self.tree.delete(*self.tree.get_children())
        if self.library:
            for key,row in self.library.records.items(): self.tree.insert('','end',iid=key,text=row['name'],values=(row['kind'],f"{row['size']/1024:.1f}"))
    def attempt(self,action):
        try:
            if self.library is None: raise ValueError('Open a project first')
            action()
        except (OSError,ValueError) as exc: messagebox.showerror('Asset library',str(exc),parent=self)
    def import_dialog(self):
        if self.library is None: return
        source=filedialog.askopenfilename(parent=self,title='Import asset',filetypes=[('Supported assets','*.obj *.gltf *.glb *.blend *.png *.jpg *.jpeg'),('All files','*')])
        if source:
            if source.lower().endswith('.blend') and not messagebox.askyesno('Blender conversion','Convert this trusted local .blend using installed Blender? Embedded script auto-execution is disabled. Conversion may temporarily use substantial memory.',parent=self): return
            self.import_file(source)
    def import_file(self,source):
        def action():
            key=self.library.import_file(source); self.refresh(); self.tree.selection_set(key); self.status.configure(text='Asset imported or existing identical asset reused.')
        self.attempt(action)
    def selected(self,kind):
        ids=self.tree.selection(); row=self.library.records.get(ids[0]) if ids else None
        if not row or row['kind']!=kind: raise ValueError('Select a '+kind.lower()+' asset')
        return row
    def place(self):
        def action():
            row=self.selected('Model'); self.library.model(row['id']); panel=self.scene_panel
            panel.selected=panel.scene.add('Model',asset=row['id'],name=row['name'][:80]); panel.refresh(); panel.master.select(panel)
        self.attempt(action)
    def assign(self):
        def action():
            row=self.selected('Texture'); self.library.read(row); panel=self.scene_panel
            if not panel.selected: raise ValueError('Select an object in the Scene tab first')
            panel.scene.assign_texture(panel.selected,row['id']); panel.refresh(); panel.master.select(panel)
        self.attempt(action)
    def clear(self):
        def action():
            panel=self.scene_panel
            if not panel.selected: raise ValueError('Select an object in the Scene tab first')
            panel.scene.assign_texture(panel.selected,None); panel.refresh(); panel.master.select(panel)
        self.attempt(action)
