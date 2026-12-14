"""Lightweight desktop project workspace; no game or graphics backend dependency."""
import tkinter as tk
import queue, threading, os
from scripts import dev_tools, package_app
from eleeveon_ui import theme, window
from .build import build
from .publish import publish
from tkinter import ttk, filedialog, messagebox, simpledialog
from pathlib import Path
from .core import Project
from .scene import Scene
from .scene_gui import ScenePanel
from .terrain import Terrain
from .terrain_gui import TerrainPanel
from .assets import Assets
from .assets_gui import AssetPanel

class StudioWindow:
    def __init__(self, root, project=None):
        self.root, self.project = root, None
        self.build_busy=False; self.build_events=queue.Queue(); self.sdk_path=None
        root.title('Eleeveon Studio | Developer Preview'); root.geometry('1100x680'); root.minsize(780,480)
        style=ttk.Style(root); style.theme_use('clam')
        style.configure('.', background='#172331', foreground='#e6edf5', font=('Segoe UI',10))
        style.configure('TButton', background='#294459', foreground='#e6edf5', padding=7)
        style.map('TButton', background=[('active','#385976')])
        style.configure('Treeview', background='#101b28', fieldbackground='#101b28', foreground='#e6edf5', rowheight=27)
        style.configure('Heading.TLabel',font=('Segoe UI',16,'bold'))
        shell=ttk.Frame(root,padding=14); shell.pack(fill='both',expand=True)
        top=ttk.Frame(shell); top.pack(fill='x',pady=(0,12))
        ttk.Label(top,text='ELEEVEON STUDIO',style='Heading.TLabel').pack(side='left',padx=(0,20))
        for name,fn in [('New project',self.new),('Open project',self.open),('Refresh',self.refresh),('Build & run',lambda:self.start_build(False)),('Raylib preview',lambda:self.start_build(True)),('Publish',self.start_publish)]: ttk.Button(top,text=name,command=fn).pack(side='left',padx=3)
        self.heading=ttk.Label(shell,text='Create or open an independent Eleeveon application'); self.heading.pack(anchor='w',pady=(0,8))
        pane=ttk.Panedwindow(shell,orient='horizontal'); pane.pack(fill='both',expand=True)
        left=ttk.Frame(pane,padding=5); center=ttk.Frame(pane,padding=5); right=ttk.Frame(pane,padding=5)
        pane.add(left,weight=1); pane.add(center,weight=4); pane.add(right,weight=1)
        ttk.Label(left,text='PROJECT FILES').pack(anchor='w',pady=5)
        self.tree=ttk.Treeview(left,show='tree',selectmode='browse'); self.tree.pack(fill='both',expand=True); self.tree.bind('<<TreeviewSelect>>',self.select)
        tabs=ttk.Notebook(center); tabs.pack(fill='both',expand=True)
        preview=ttk.Frame(tabs); tabs.add(preview,text='Files'); self.scene_panel=ScenePanel(tabs); tabs.add(self.scene_panel,text='Scene'); self.terrain_panel=TerrainPanel(tabs,self.scene_panel.draw); tabs.add(self.terrain_panel,text='Terrain'); self.asset_panel=AssetPanel(tabs,self.scene_panel); tabs.add(self.asset_panel,text='Assets'); center=preview
        console=ttk.Frame(tabs); tabs.add(console,text='Build log'); self.build_tabs=tabs; self.console_tab=console
        self.console=tk.Text(console,bg='#101b28',fg='#dce8f2',state='disabled',height=12); self.console.pack(fill='both',expand=True)
        self.file_label=ttk.Label(center,text='FILE PREVIEW (read-only)'); self.file_label.pack(anchor='w',pady=5)
        self.text=tk.Text(center,wrap='none',bg='#101b28',fg='#dce8f2',insertbackground='white',font=('Consolas',10),state='disabled',width=45)
        sy=ttk.Scrollbar(center,orient='vertical',command=self.text.yview); sx=ttk.Scrollbar(center,orient='horizontal',command=self.text.xview)
        self.text.configure(yscrollcommand=sy.set,xscrollcommand=sx.set); sx.pack(side='bottom',fill='x'); sy.pack(side='right',fill='y'); self.text.pack(fill='both',expand=True)
        ttk.Label(right,text='PROJECT DETAILS').pack(anchor='w',pady=5)
        self.details=ttk.Label(right,text='No project open',wraplength=200,justify='left'); self.details.pack(anchor='w',fill='x')
        ttk.Label(right,text='Engine SDK 0.1.0\nScene editor: wireframe / shaded\nBuild & preview: developer tools',wraplength=200,justify='left').pack(anchor='w',pady=20)
        self.status=ttk.Label(shell,text='Ready'); self.status.pack(anchor='w',pady=(8,0))
        menu=tk.Menu(root); file=tk.Menu(menu,tearoff=False)
        for label,fn in [('New project',self.new),('Open project',self.open),('Refresh',self.refresh),('Exit',self.close)]: file.add_command(label=label,command=fn)
        menu.add_cascade(label='File',menu=file); root.config(menu=menu); root.protocol('WM_DELETE_WINDOW',self.close)
        appearance=tk.StringVar(value=theme.load(package_app.default_root()))
        def set_theme(actual):
            palette=theme.apply(root,style,actual.title())
            for widget in (self.console,self.text): widget.configure(bg=palette['field'],fg=palette['fg'],insertbackground=palette['fg'])
        def switch(mode):
            appearance.set(mode); theme.save(package_app.default_root(),mode); set_theme(theme.resolve(mode)); window.caption(root,mode)
        appearance_menu=tk.Menu(menu,tearoff=False)
        for mode in theme.MODES: appearance_menu.add_radiobutton(label=mode,variable=appearance,value=mode,command=lambda m=mode:switch(m))
        menu.add_cascade(label='Appearance',menu=appearance_menu)
        window.bind(root,'studio-product.png',appearance.get,set_theme)
        if project: self.load(project)

    def close(self):
        if self.build_busy:
            messagebox.showinfo('Eleeveon Studio','Close the running preview/application or wait for the current build to finish before exiting Studio.',parent=self.root); return
        self.root.destroy()
    def start_publish(self):
        if self.build_busy or not self.project: return
        choice=messagebox.askyesnocancel('Publish application','Publish the saved scene as a standalone Raylib viewer?\nYes: graphical scene. No: compiled C++ application. Cancel: return.',parent=self.root)
        if choice is None: return
        catalog=filedialog.askdirectory(title='Choose an existing local Hub catalog directory',parent=self.root)
        if catalog: self.start_build(choice,catalog)

    def start_build(self, preview, catalog=None):
        if self.build_busy or not self.project: return
        if not messagebox.askyesno('Run development tools','Build and execute this local project? Only build projects you trust. Missing Raylib may be downloaded from its official repository.',parent=self.root): return
        setup=False
        if os.name=='nt':
            try: absent=dev_tools.missing('windows',dev_tools.detect())
            except (OSError,ValueError,KeyError) as exc:
                messagebox.showerror('Development tools',str(exc),parent=self.root); return
            if absent:
                setup=messagebox.askyesno('Prepare development tools','Missing: '+', '.join(absent)+'. Install automatically from official sources? Downloads may be several GB.',parent=self.root)
                if not setup: return
        sdk=dev_tools.find_sdk(self.sdk_path)
        if not sdk:
            sdk=filedialog.askdirectory(title='Choose installed Eleeveon Engine SDK',initialdir=self.sdk_path,parent=self.root)
            if not sdk: return
        self.sdk_path=sdk; project=self.project; self.build_busy=True; self.build_tabs.select(self.console_tab)
        self.status.configure(text='Build running (single job)'); self.console.configure(state='normal'); self.console.delete('1.0','end'); self.console.configure(state='disabled')
        def worker():
            try:
                logger=lambda line:self.build_events.put(('log',line))
                if setup:
                    logger("Preparing missing Windows development tools...")
                    if dev_tools.setup_console("windows"): raise ValueError("Development tool setup did not complete")
                if catalog: publish(project,sdk,catalog,preview,logger)
                else: build(project,sdk,preview,logger)
            except Exception as exc: self.build_events.put(('error',str(exc)))
            finally: self.build_events.put(('done',None))
        threading.Thread(target=worker,daemon=True).start(); self.root.after(100,self.poll_build)
    def poll_build(self):
        for _ in range(100):
            try: kind,value=self.build_events.get_nowait()
            except queue.Empty: break
            if kind=='done': self.build_busy=False; continue
            self.console.configure(state='normal'); self.console.insert('end',str(value)+'\n');
            if int(self.console.index('end-1c').split('.')[0])>3000: self.console.delete('1.0','501.0')
            self.console.see('end'); self.console.configure(state='disabled')
            if kind=='error': self.status.configure(text='Build failed; see log')
        if self.build_busy or not self.build_events.empty(): self.root.after(100,self.poll_build)
        elif self.status.cget('text')!='Build failed; see log': self.status.configure(text='Build/run finished')
    def show_text(self, text):
        self.text.configure(state='normal'); self.text.delete('1.0','end'); self.text.insert('1.0',text); self.text.configure(state='disabled')

    def load(self, path):
        project=Project(path); scene=Scene(project); terrain=Terrain(project); assets=Assets(project); files,truncated=project.files()
        self.project=project; self.scene_panel.load(scene,terrain,assets); self.terrain_panel.load(terrain); self.asset_panel.load(assets); self.tree.delete(*self.tree.get_children()); self.paths={}
        for name in files:
            parent=''; parts=name.split('/')
            for i,part in enumerate(parts):
                iid='/'.join(parts[:i+1]); is_file=i==len(parts)-1
                if not self.tree.exists(iid): self.tree.insert(parent,'end',iid=iid,text=part,open=True)
                if is_file: self.paths[iid]=name
                parent=iid
        d=project.descriptor; self.heading.configure(text=d['name']); self.details.configure(text=f"Name: {d['name']}\n\nID: {d['id']}\n\nVersion: {d['version']}\n\nCategory: {d.get('metadata',{}).get('category','General')}\n\n{project.root}")
        self.file_label.configure(text='FILE PREVIEW (read-only)'); self.show_text('Select a project file to inspect it.'); self.status.configure(text=f'{len(files)} files' + (' (scan limit reached)' if truncated else ''))

    def attempt(self, fn):
        try: fn()
        except (OSError,ValueError) as exc: messagebox.showerror('Eleeveon Studio',str(exc),parent=self.root)

    def new(self):
        name=simpledialog.askstring('New application','Application name',parent=self.root)
        if not name: return
        app_id=simpledialog.askstring('New application','Unique ID (example: example.simulator)',parent=self.root)
        if not app_id: return
        category=simpledialog.askstring('New application','Category',initialvalue='General',parent=self.root)
        if not category: return
        parent=filedialog.askdirectory(title='Choose parent project directory',parent=self.root)
        if not parent: return
        # ID validated before it is used as a path component.
        from scripts.package_app import ID
        if not ID.fullmatch(app_id): messagebox.showerror('Eleeveon Studio','Invalid application ID',parent=self.root); return
        destination=Path(parent)/app_id
        def create(): Project.create(destination,app_id,name,category); self.load(destination)
        self.attempt(create)

    def open(self):
        path=filedialog.askdirectory(title='Open application project',parent=self.root)
        if path: self.attempt(lambda:self.load(path))

    def refresh(self):
        if self.project: self.attempt(lambda:self.load(self.project.root))

    def select(self,event=None):
        selected=self.tree.selection()
        if not selected or selected[0] not in self.paths: return
        relative=self.paths[selected[0]]
        self.file_label.configure(text=relative+' (read-only)')
        try: self.show_text(self.project.preview(relative))
        except (OSError,ValueError) as exc: self.show_text(str(exc))
