"""Lightweight desktop universe selection, with a nonblocking child process."""
from pathlib import Path
import tkinter as tk
from tkinter import ttk, filedialog, messagebox
from .core import discover, readiness, launch, verify_managed
from . import content
from eleeveon_ui import theme, window
from scripts import package_app


class WorldsWindow:
    def __init__(self, root, catalog, runtime, managed=False):
        self.root, self.catalog, self.runtime = root, Path(catalog), Path(runtime)
        self.entries, self.warnings, self.child = [], [], None
        self.managed = managed
        self.split = managed and content.split_layout(self.runtime)
        root.protocol("WM_DELETE_WINDOW", self.close)
        self.selected_id = None
        root.title('Eleeveon Worlds | Universe Library')
        root.geometry('940x570'); root.minsize(690, 440)
        style = ttk.Style(root); style.theme_use('clam')
        style.configure('.', background='#142230', foreground='#e4edf5', font=('Segoe UI', 10))
        style.configure('TFrame', background='#142230')
        style.configure('TLabel', background='#142230', foreground='#e4edf5')
        style.configure('Title.TLabel', font=('Segoe UI', 24, 'bold'))
        style.configure('Planet.TLabel', font=('Segoe UI', 19, 'bold'))
        style.configure('Muted.TLabel', foreground='#a6bdcf')
        style.configure('TButton', background='#28465d', foreground='#ffffff', padding=(10, 7))
        style.map('TButton', background=[('active','#38617d'), ('disabled','#263442')], foreground=[('disabled','#a0aab5')])
        style.configure('TEntry', fieldbackground='#0c1926', foreground='#ffffff', insertcolor='#ffffff')
        shell = ttk.Frame(root, padding=18); shell.pack(fill='both', expand=True)
        shell.columnconfigure(1, weight=1); shell.rowconfigure(2, weight=1)
        ttk.Label(shell, text='ELEEVEON WORLDS', style='Title.TLabel').grid(row=0, column=0, columnspan=2, sticky='w')
        ttk.Label(shell, text='Universe library  /  Developer preview', style='Muted.TLabel').grid(row=1, column=0, columnspan=2, sticky='w', pady=(0,15))
        left = ttk.Frame(shell, padding=(0,0,14,0)); left.grid(row=2,column=0,sticky='nsew')
        left.columnconfigure(0,weight=1); left.rowconfigure(2,weight=1)
        ttk.Label(left,text='UNIVERSES',style='Muted.TLabel').grid(row=0,column=0,sticky='w')
        self.search = tk.StringVar(); self.search.trace_add('write',lambda *_: self.render_list())
        ttk.Entry(left,textvariable=self.search,width=25).grid(row=1,column=0,sticky='ew',pady=6)
        self.listbox=tk.Listbox(left, bg='#0c1926',fg='#e4edf5',selectbackground='#315976',selectforeground='white',highlightthickness=0,borderwidth=0,exportselection=False,font=('Segoe UI',12),width=25)
        self.listbox.grid(row=2,column=0,sticky='nsew'); self.listbox.bind('<<ListboxSelect>>', self.select)
        scroll=ttk.Scrollbar(left, orient='vertical',command=self.listbox.yview); scroll.grid(row=2,column=1,sticky='ns'); self.listbox.configure(yscrollcommand=scroll.set)
        ttk.Button(left,text='Refresh library',command=self.refresh).grid(row=3,column=0,sticky='ew',pady=(8,0))
        self.warning_btn=ttk.Button(left,text='Catalog warnings',command=self.show_warnings); self.warning_btn.grid(row=4,column=0,sticky='ew',pady=(5,0))
        detail=ttk.Frame(shell); detail.grid(row=2,column=1,sticky='nsew'); detail.columnconfigure(0,weight=1); detail.rowconfigure(0,weight=1)
        self.art=tk.Canvas(detail,bg='#091522',highlightthickness=0,height=160); self.art.grid(row=0,column=0,columnspan=2,sticky='nsew'); self.art.bind('<Configure>',lambda _: self.draw())
        self.name=ttk.Label(detail,style='Planet.TLabel'); self.name.grid(row=1,column=0,columnspan=2,sticky='w',pady=(10,0))
        self.info=ttk.Label(detail,style='Muted.TLabel'); self.info.grid(row=2,column=0,columnspan=2,sticky='w')
        self.state=ttk.Label(detail); self.state.grid(row=3,column=0,columnspan=2,sticky='w',pady=(8,0))
        self.reason=ttk.Label(detail,wraplength=440,justify='left'); self.reason.grid(row=4,column=0,columnspan=2,sticky='w',pady=(0,8))
        self.play=ttk.Button(detail,text='Play universe',command=self.play_selected); self.play.grid(row=5,column=0,sticky='ew',padx=(0,8))
        self.choose=ttk.Button(detail,text='Verify installed files' if managed else 'Choose game runtime',command=self.verify_installation if managed else self.choose_runtime); self.choose.grid(row=5,column=1,sticky='ew')
        if self.split:
            self.install_btn=ttk.Button(detail,text='Install / update content',command=self.install_content); self.install_btn.grid(row=6,column=0,sticky='ew',padx=(0,8),pady=(8,0))
            self.remove_btn=ttk.Button(detail,text='Remove content',command=self.remove_content); self.remove_btn.grid(row=6,column=1,sticky='ew',pady=(8,0))
        self.status=ttk.Label(shell,text='',style='Muted.TLabel',wraplength=650); self.status.grid(row=3,column=0,columnspan=2,sticky='w',pady=(12,0))
        def set_theme(actual):
            palette=theme.apply(root,style,actual.title())
            self.listbox.configure(bg=palette['field'],fg=palette['fg'],selectbackground=palette['selected'],selectforeground=palette['fg'])
            style.configure('Planet.TLabel',font=('Segoe UI',19,'bold'))
        window.bind(root,'worlds-icon.png',lambda:theme.load(package_app.default_root()),set_theme)
        self.refresh()

    def refresh(self):
        self.entries,self.warnings=discover(self.catalog); self.render_list()
        self.warning_btn.configure(state='normal' if self.warnings else 'disabled')
        self.status.configure(text=f'{len(self.entries)} universe(s)  •  {len(self.warnings)} catalog warning(s)')

    def render_list(self):
        q=self.search.get().casefold().strip()
        self.visible=[u for u in self.entries if q in f'{u.name} {u.id} {u.system}'.casefold()]
        self.listbox.delete(0,'end')
        for u in self.visible: self.listbox.insert('end',u.name)
        if self.visible:
            index=next((i for i,u in enumerate(self.visible) if u.id==self.selected_id),0)
            self.listbox.selection_set(index); self.selected_id=self.visible[index].id
        else: self.selected_id=None
        self.render_detail()

    def select(self, event=None):
        sel=self.listbox.curselection()
        if sel: self.selected_id=self.visible[sel[0]].id; self.render_detail()

    def selected(self):
        return next((u for u in self.entries if u.id==self.selected_id),None)

    def render_detail(self):
        u=self.selected()
        self.name.configure(text=u.name if u else 'No matching universe')
        self.info.configure(text=f'{u.system}  •  {u.planets} planets  •  Entry: {u.entry}' if u else '')
        state,reason=readiness(u,self.runtime) if u else ('','Search or refresh the universe library.')
        self.state.configure(text=state); self.reason.configure(text=reason)
        self.play.configure(state='normal' if state=='Ready to play' and self.child is None else 'disabled')
        self.choose.configure(state='normal' if self.child is None else 'disabled')
        if self.split:
            installed=bool(u and (content.location(self.runtime,u.id)/content.MANIFEST).is_file())
            self.install_btn.configure(state='normal' if u and self.child is None else 'disabled')
            self.remove_btn.configure(state='normal' if installed and self.child is None else 'disabled')
            if installed and state!='Ready to play': self.reason.configure(text=reason+' Content installed; runtime support may still be pending.')
        self.draw()

    def install_content(self):
        u=self.selected()
        if not self.split or not u or self.child is not None: return
        folder=filedialog.askdirectory(parent=self.root,title='Select trusted local universe content package')
        if not folder: return
        try:
            verify_managed(self.runtime)
            content.install(folder,self.runtime,u.id)
            self.refresh(); self.status.configure(text=f'{u.name} content installed. Existing saves retained.')
        except (ValueError,OSError,TypeError,KeyError) as exc:
            messagebox.showerror('Content installation failed',str(exc),parent=self.root)

    def remove_content(self):
        u=self.selected()
        if not self.split or not u or self.child is not None: return
        if not messagebox.askyesno('Remove content',f'Remove {u.name} content? Saved progress will remain.',parent=self.root): return
        try:
            verify_managed(self.runtime); content.uninstall(self.runtime,u.id)
            self.refresh(); self.status.configure(text=f'{u.name} content removed. Saved progress retained.')
        except (ValueError,OSError,TypeError,KeyError) as exc:
            messagebox.showerror('Content removal failed',str(exc),parent=self.root)

    def draw(self):
        c=self.art; c.delete('all'); w,h=max(c.winfo_width(),1),max(c.winfo_height(),1)
        for i in range(75):
            x=(i*97+23)%w; y=(i*53+19)%h; r=1 if i%4 else 2
            c.create_oval(x,y,x+r,y+r,fill='#a5c6dd',outline='')
        u=self.selected()
        if not u: return
        r=min(w,h)*.33; x=w*.52; y=h*.48
        c.create_oval(x-r-5,y-r-5,x+r+5,y+r+5,fill='#193d58',outline='')
        c.create_oval(x-r,y-r,x+r,y+r,fill='#276790' if u.id=='earth' else '#247b83',outline='#77b4c9')
        if u.id in ('zevotu','earth'):
            color='#779760' if u.id=='earth' else '#83a38b'
            c.create_polygon(x-r*.7,y-r*.35,x-r*.28,y-r*.78,x+r*.12,y-r*.55,x+r*.26,y-r*.13,x-r*.1,y+r*.18,x-r*.44,y+r*.08,fill=color,outline='')
            c.create_polygon(x+r*.4,y+r*.2,x+r*.66,y+r*.32,x+r*.48,y+r*.69,x+r*.1,y+r*.78,x-r*.02,y+r*.5,fill=color,outline='')
        c.create_text(12,h-12,text='Illustrative universe artwork',fill='#a6bdcf',anchor='sw',font=('Segoe UI',9))

    def show_warnings(self):
        messagebox.showwarning('Universe catalog','\n'.join(self.warnings),parent=self.root)

    def close(self):
        if self.child is not None:
            messagebox.showinfo('Worlds is running','Exit the game before closing this library.',parent=self.root)
            return
        self.root.destroy()

    def verify_installation(self):
        try:
            verify_managed(self.runtime)
            self.status.configure(text='Installed Worlds package verified.')
        except (ValueError,OSError,TypeError,KeyError) as exc:
            messagebox.showerror('Verification failed',str(exc),parent=self.root)

    def choose_runtime(self):
        if self.managed: return
        folder=filedialog.askdirectory(parent=self.root,title='Choose a trusted Zevotu runtime folder',initialdir=str(self.runtime if self.runtime.is_dir() else Path.home()))
        if folder:
            self.runtime=Path(folder); self.render_detail(); self.status.configure(text=f'Runtime: {folder}')

    def play_selected(self):
        if self.child is not None or self.selected() is None: return
        try:
            if self.managed: verify_managed(self.runtime)
            self.child=launch(self.selected(),self.runtime)
        except (ValueError,OSError,TypeError,KeyError) as exc:
            messagebox.showerror('Unable to launch',str(exc),parent=self.root); self.render_detail(); return
        self.status.configure(text='Zevotu is running. Return here after exiting the game.')
        self.render_detail(); self.root.after(250,self.poll)

    def poll(self):
        if self.child is None: return
        code=self.child.poll()
        if code is None: self.root.after(250,self.poll); return
        self.child=None; self.render_detail()
        if code & 0xffffffff == 0xc0000135:
            self.status.configure(text='Missing Windows runtime DLL (0xC0000135). Repair the development runtime or reinstall a complete Worlds package.')
        else:
            self.status.configure(text=f'Zevotu exited with code {code}.' + (' Check game logs if it failed.' if code else ''))
