"""Lightweight desktop Hub; the CLI and GUI share the same Hub service."""
import queue
import threading
import time
from pathlib import Path
import os
import tkinter as tk
from tkinter import ttk, filedialog, messagebox, simpledialog, font as tkfont
from PIL import Image, ImageTk, ImageOps

from .core import DIVISIONS, Hub
from .presentation import NAVIGATION, product_rows
from eleeveon_ui import theme, window, branding
from . import shortcuts, distribution, update, accounts, licences, sdk_install, persistent
from scripts import dev_tools
from . import central_library



class HubWindow:
    def __init__(self, root, hub):
        self.root, self.hub = root, hub
        self.division = 'discover'
        self.snapshot = {'installed': [], 'available': [], 'errors': [], 'products':list(distribution.BUILTIN), 'publisher':{}, 'root': str(hub.root)}
        self.rows = {}
        self.busy = False
        self.account_session = None
        self._session_retry = 0
        self._session_due = 0
        self._session_store = None
        self._session_store_error = 'Secure session storage unavailable.'
        try: self._session_store = persistent.Store(hub.root)
        except OSError as exc: self._session_store_error = str(exc)
        self.licence_store = licences.Store(hub.root)
        self.results = queue.Queue()
        root.title('Eleeveon Hub | Developer Preview')
        root.geometry('1120x720'); root.minsize(800, 560)
        root.protocol('WM_DELETE_WINDOW', self.close)
        self.style = ttk.Style(root)
        self.appearance = tk.StringVar(value=theme.load(hub.root))
        self.palette = theme.apply(root,self.style,self.appearance.get())
        self.effective_theme = theme.resolve(self.appearance.get())
        self.logo = branding.photo(self.root, 'hub', size=256)
        self.small_logo = branding.photo(self.root, 'hub', size=52)
        self.product_icons = branding.hub_icons(self.root)
        self.next_theme_check = 0
        window.bind(root,'hub-product.png',lambda:self.appearance.get())
        self.build()
        self.apply_theme()  # Apply persisted appearance to branding on initial launch.
        self.update_profile_button()
        self.refresh()
        root.after(1200,self.startup_online)
        self.poll_id = root.after(60, self.poll)
        root.bind('<Destroy>', self.on_destroy, add='+')

    def build(self):
        shell = ttk.Frame(self.root, padding=12, style='Shell.TFrame'); shell.pack(fill='both', expand=True)
        shell.columnconfigure(1, weight=1); shell.rowconfigure(0, weight=1)
        nav = ttk.Frame(shell, padding=14); nav.grid(row=0, column=0, sticky='ns', padx=(0,12))
        brand = ttk.Frame(nav); brand.pack(anchor='w', pady=(0,12))
        ttk.Label(brand,image=self.small_logo).pack(side='left',padx=(0,8))
        words=ttk.Frame(brand); words.pack(side='left')
        ttk.Label(words,text='ELEEVEON',style='Heading.TLabel').pack(anchor='w')
        ttk.Label(words,text='HUB',style='Accent.TLabel').pack(anchor='w')
        self.nav = {}
        for key,name in NAVIGATION:
            button=ttk.Button(nav,text=name,style='Nav.TButton',command=lambda k=key:self.navigate(k))
            button.pack(fill='x',pady=2); self.nav[key]=button
        ttk.Separator(nav).pack(fill='x',pady=8)
        self.dev_btn=ttk.Button(nav,text='Development tools',command=self.development_tools); self.dev_btn.pack(fill='x')
        ttk.Label(nav,text='Appearance',style='Muted.TLabel').pack(anchor='w',pady=(8,4))
        appearance=ttk.Combobox(nav,textvariable=self.appearance,values=theme.MODES,state='readonly',width=12)
        appearance.pack(fill='x'); appearance.bind('<<ComboboxSelected>>',self.change_theme)
        self.counts=ttk.Label(nav,text='',style='Muted.TLabel',justify='left'); self.counts.pack(anchor='w',pady=(6,0))
        ttk.Label(nav,text='Developer Preview',style='Muted.TLabel').pack(side='bottom',anchor='w')
        self.account_btn=ttk.Button(nav,text='Sign in to Eleeveon',command=self.account_action); self.account_btn.pack(fill='x',pady=(6,0))
        self.licence_btn=ttk.Button(nav,text='Product licences',command=self.licence_action); self.licence_btn.pack(fill='x',pady=(4,0))
        self.update_btn=ttk.Button(nav,text='Check Hub updates',command=self.check_updates); self.update_btn.pack(fill='x',pady=(6,0))
        main=ttk.Frame(shell,padding=16); main.grid(row=0,column=1,sticky='nsew')
        main.columnconfigure(0,weight=1); main.rowconfigure(4,weight=1)
        self.main=main
        self.heading=ttk.Label(main,style='Title.TLabel'); self.heading.grid(row=0,column=0,sticky='w')
        self.subtitle=ttk.Label(main,style='Muted.TLabel',wraplength=590); self.subtitle.grid(row=1,column=0,sticky='w',pady=(3,9))
        # Discover is a distinct editorial view, never a second catalog table.
        self.discover=ttk.Frame(main); self.discover.grid(row=2,column=0,rowspan=5,sticky='nsew')
        self.discover.columnconfigure(0,weight=1); self.discover.rowconfigure(0,weight=1)
        self.hero=tk.Canvas(self.discover,height=230,highlightthickness=0,borderwidth=0,bg='#0D2033')
        self.hero.grid(row=0,column=0,sticky='nsew',pady=(0,10)); self.hero.bind('<Configure>',self.draw_hero)
        self.hero_source=Image.open(theme.ASSETS/'discover-worlds.jpg').convert('RGB')
        self.hero_photo=None; self.hero_size=None
        feature=ttk.Frame(self.discover); feature.grid(row=1,column=0,sticky='ew',pady=(0,10)); feature.columnconfigure(0,weight=1)
        self.feature_note=ttk.Label(feature,text='FEATURED  /  DEVELOPER PREVIEW',style='Accent.TLabel'); self.feature_note.grid(row=0,column=0,sticky='w')
        ttk.Button(feature,text='Explore Worlds',command=lambda:self.open_product('applications','eleeveon.worlds')).grid(row=0,column=1,rowspan=2,sticky='e',padx=(5,0))
        ttk.Label(feature,text='Explore Zevotu, the first universe in Eleeveon Worlds.',style='Muted.TLabel',wraplength=400).grid(row=1,column=0,sticky='w',pady=(3,0))
        ttk.Separator(self.discover).grid(row=2,column=0,sticky='ew',pady=(0,10))
        editorial=ttk.Frame(self.discover); editorial.grid(row=3,column=0,sticky='ew'); editorial.columnconfigure((0,1),weight=1,uniform='editorial')
        for col,title,body,section,app in [(0,'Connected education','Manage school assessment and reporting with Schools.','applications','eleeveon.schools'),(1,'Build your own experiences','Explore Studio and the Eleeveon development tools.','studio','eleeveon.studio')]:
            card=ttk.Frame(editorial,padding=(0,0,12,0)); card.grid(row=0,column=col,sticky='nsew')
            ttk.Label(card,text=title,style='Heading.TLabel').pack(anchor='w')
            ttk.Label(card,text=body,style='Muted.TLabel',wraplength=245).pack(anchor='w',pady=5)
            ttk.Button(card,text='Explore',command=lambda sec=section,aid=app:self.open_product(sec,aid)).pack(anchor='w')
        self.publisher_btn=ttk.Button(nav,text='Publisher catalog',command=self.publisher_catalog); self.publisher_btn.pack(fill='x',pady=(4,0))
        tools=ttk.Frame(main); tools.grid(row=3,column=0,sticky='ew',pady=(0,8)); tools.columnconfigure(0,weight=1)
        self.search=tk.StringVar(); self.search.trace_add('write',lambda *_:self.render())
        ttk.Label(tools,text='Search products',style='Muted.TLabel').grid(row=0,column=0,sticky='w')
        ttk.Entry(tools,textvariable=self.search).grid(row=1,column=0,sticky='ew',padx=(0,8))
        self.catalog_btn=ttk.Button(tools,text='Add catalog',command=self.choose_catalog); self.catalog_btn.grid(row=1,column=1,padx=(0,5))
        self.manage_btn=ttk.Button(tools,text='Catalogs',command=self.manage_catalogs); self.manage_btn.grid(row=1,column=3,padx=(5,0))
        self.refresh_btn=ttk.Button(tools,text='Refresh',command=self.refresh); self.refresh_btn.grid(row=1,column=2)
        self.central_library_btn=ttk.Button(tools,text='My account library',command=self.central_library_action); self.central_library_btn.grid(row=0,column=1,columnspan=3,sticky='e',pady=(0,4))
        self.central_library_btn.grid_remove()
        table=ttk.Frame(main); table.grid(row=4,column=0,sticky='nsew'); table.columnconfigure(0,weight=1); table.rowconfigure(0,weight=1)
        cols=('version','status','platform')
        self.tree=ttk.Treeview(table,columns=cols,show=('tree','headings'),selectmode='browse',height=4)
        self.tree.heading('#0',text='Product',anchor='w'); self.tree.column('#0',width=215,minwidth=135,stretch=True)
        for col,title,width,minwidth in zip(cols,('Version','Availability','Device'),(75,145,115),(55,105,80)):
            self.tree.heading(col,text=title); self.tree.column(col,width=width,minwidth=minwidth,stretch=col=='status')
        self.tree.grid(row=0,column=0,sticky='nsew')
        y=ttk.Scrollbar(table,orient='vertical',command=self.tree.yview); y.grid(row=0,column=1,sticky='ns'); self.tree.configure(yscrollcommand=y.set)
        self.tree.bind('<<TreeviewSelect>>',lambda _:self.selection_changed())
        self.detail=ttk.Label(main,text='',wraplength=560,justify='left'); self.detail.grid(row=5,column=0,sticky='ew',pady=(9,5))
        actions=ttk.Frame(main); actions.grid(row=6,column=0,sticky='ew'); self.actions={}
        for name,label in [('launch','Open'),('install','Install / replace'),('verify','Verify'),('uninstall','Uninstall')]:
            b=ttk.Button(actions,text=label,command=lambda n=name:self.act(n)); b.pack(side='left',padx=(0,5)); self.actions[name]=b
        if shortcuts.supported() and self.hub.root==shortcuts.packages.default_root().absolute():
            b=ttk.Button(actions,text='Shortcuts',command=lambda:self.act('shortcuts')); b.pack(side='left',padx=(0,5)); self.actions['shortcuts']=b
        foot=ttk.Frame(main); foot.grid(row=7,column=0,sticky='ew',pady=(8,0)); foot.columnconfigure(0,weight=1)
        self.status=ttk.Label(foot,text='Ready',style='Muted.TLabel',wraplength=460); self.status.grid(row=0,column=0,sticky='w')
        self.warning=ttk.Button(foot,text='Warnings',command=self.show_warnings); self.warning.grid(row=0,column=1,sticky='e')
        self.catalog_widgets=(tools,table,self.detail,actions)
        self.web_actions={}
        for key,label in (('browser','Open website'),('pwa','Install in browser'),('save','Save to Library')):
            btn=ttk.Button(actions,text=label,command=lambda k=key:self.web_action(k)); self.web_actions[key]=btn
        self.root.bind('<Configure>',self.layout_changed,add='+')

    def layout_changed(self,event):
        if event.widget!=self.root: return
        self.subtitle.configure(wraplength=max(300,self.main.winfo_width()-32))

    def draw_hero(self,event=None):
        c=self.hero; w,h=c.winfo_width(),c.winfo_height()
        if w<10 or h<10 or (w,h)==self.hero_size: return
        self.hero_size=(w,h)
        self.hero_photo=ImageTk.PhotoImage(ImageOps.fit(self.hero_source,(w,h),Image.Resampling.LANCZOS),master=self.root)
        c.delete('all'); c.create_image(0,0,image=self.hero_photo,anchor='nw')
        x=max(18,int(w*.055)); y=max(8,int(h*.15))
        title_font=tkfont.Font(root=self.root,family='Segoe UI',size=max(16,min(42,w//19,h//6)),weight='bold')
        c.create_text(x,y,text='ELEEVEON WORLDS',anchor='nw',fill='#8BE0D3',font=('Segoe UI',10,'bold'))
        title=c.create_text(x,y+23,text='ZEVOTU',anchor='nw',fill='white',font=title_font)
        # Canvas font objects must survive after the redraw.
        self.hero_title_font=title_font
        bottom=c.bbox(title)[3]
        if bottom+22<h-9: c.create_text(x,bottom+4,text='One world. Infinite possibilities.',anchor='nw',fill='#E0EAF4',font=('Segoe UI',11))
        if h>140: c.create_text(x,h-12,text='Concept artwork',anchor='sw',fill='#BACDDC',font=('Segoe UI',9))

    def open_product(self,section,app_id):
        self.search.set(''); self.navigate(section)
        match=next((k for k,v in self.rows.items() if v['id']==app_id),None)
        if match is not None: self.tree.selection_set(match); self.tree.see(match); self.selection_changed()

    def startup_online(self):
        if self.busy:
            self.root.after(1000,self.startup_online); return
        def work():
            warning=None
            try:
                distribution.sc.trust()
            except (ValueError,OSError,TypeError,KeyError):
                pass
            else:
                try: distribution.sync(self.hub.root)
                except Exception as exc: warning=str(exc)
            return self.hub.snapshot(),warning
        def ready(result):
            snapshot,warning=result
            if warning: snapshot['errors'].append({'path':'official catalog refresh','error':warning})
            self.accept_snapshot(snapshot)
            self.root.after(500,lambda:self.check_updates(automatic=True))
        self.start('Checking official catalog',work,ready)

    def publisher_catalog(self):
        if self.busy: return
        try: base,_=distribution.sc.trust()
        except (ValueError,OSError,TypeError,KeyError) as exc:
            messagebox.showinfo('Official publisher catalog',str(exc),parent=self.root); return
        choice=messagebox.askyesnocancel('Official publisher catalog',
            'Refresh the signed official catalog?\nYes: refresh. No: clear cached listings. Cancel: keep current listings.\n\n'+base,
            parent=self.root)
        if choice is None: return
        if choice: self.start('Verifying publisher catalog',lambda:distribution.sync(self.hub.root),lambda _:self.refresh())
        else: self.start('Clearing cached catalog',lambda:distribution.clear(self.hub.root),lambda _:self.refresh())

    def web_action(self,action):
        item=self.selected()
        if self.busy or not item or item['kind']!='pwa': return
        app_id=item['id']
        if action=='save':
            self.start('Updating web library',lambda:distribution.save_web(self.hub.root,app_id,not item['saved']),lambda _:self.refresh()); return
        if action=='pwa':
            messagebox.showinfo('Install in your browser','Open the official site in a PWA-capable browser. Use its Install app or Add to home screen option if offered. Hub cannot verify the browser installation or uninstall it for you.',parent=self.root)
        self.start('Opening official site',lambda:distribution.open_web(app_id),lambda _:self.status.configure(text='Website opened in browser.'))

    def check_updates(self,automatic=False):
        if self.busy:
            if automatic: self.root.after(1000,lambda:self.check_updates(automatic=True))
            return
        target=Path(__file__).resolve().parents[1]
        try:
            update.trust(); update.current(target)
            if target.name!=update.APP: raise ValueError('Install Hub before using self-updates.')
        except Exception as exc:
            if not automatic: messagebox.showinfo('Hub updates',str(exc),parent=self.root)
            return
        def found(result):
            if result is None:
                self.status.configure(text='No verified Hub update available.'); return
            release,raw=result
            if not messagebox.askyesno('Signed Hub update',f"Install verified Hub {release['version']}? Hub will close and restart. Previous version will be retained for recovery.",parent=self.root): return
            def ready(tmp):
                try: update.launch_helper(target,tmp)
                except Exception as exc:
                    import shutil
                    shutil.rmtree(tmp,ignore_errors=True); messagebox.showerror('Hub updates',str(exc),parent=self.root); return
                self.root.destroy()
            self.start('Downloading signed Hub update',lambda:update.prepare(target,raw),ready)
        def probe():
            if not automatic: return update.check(target)
            try: return update.check(target)
            except Exception: return None
        self.start('Checking official signed updates',probe,found)

    def change_theme(self,event=None):
        try: theme.save(self.hub.root,self.appearance.get())
        except (OSError,ValueError) as exc: self.status.configure(text='Appearance could not be saved: '+str(exc))
        self.apply_theme()

    def apply_theme(self):
        branding.refresh_hub(self)
        self.palette=theme.apply(self.root,self.style,self.appearance.get())
        self.effective_theme=theme.resolve(self.appearance.get())
        window.caption(self.root,self.appearance.get())

    def navigate(self, division):
        self.division = division; self.render()

    def refresh(self):
        if self.busy: return
        self.start('Reading local catalog', self.hub.snapshot, self.accept_snapshot)

    def accept_snapshot(self, snapshot):
        self.snapshot = snapshot; self.render()
        self.status.configure(text=f"Managed library: {snapshot['root']}  |  {len(snapshot['errors'])} catalog warning(s)")

    def render(self):
        descriptions={'discover':'Connected systems for work, learning and life.', 'applications':'Software for work, learning and exploration.', 'library':'Local installations and saved shortcuts. Open My account library for central entitlements.', 'studio':'Creation environments and project tools.', 'engine':'SDKs, libraries and development technology.'}
        self.heading.configure(text=dict(NAVIGATION)[self.division]); self.subtitle.configure(text=descriptions[self.division])
        if self.division=='discover':
            for widget in self.catalog_widgets: widget.grid_remove()
            self.discover.grid()
        else:
            self.discover.grid_remove()
            for widget in self.catalog_widgets: widget.grid()
        if self.division=='library': self.central_library_btn.grid()
        else: self.central_library_btn.grid_remove()
        for key,button in self.nav.items(): button.configure(style='Selected.Nav.TButton' if key==self.division else 'Nav.TButton')
        self.counts.configure(text=f"{len(self.snapshot['installed'])} installed\n{len({r['id'] for r in self.snapshot['available']} | {r['id'] for r in self.snapshot.get('publisher',{}).get('releases',[])})} catalog products")
        selected=self.selected(); selected_key=selected['id'] if selected else None
        self.tree.delete(*self.tree.get_children()); self.rows.clear(); restore=None
        for i,item in enumerate([] if self.division=='discover' else product_rows(self.snapshot,self.division,self.search.get())):
            iid=str(i); self.rows[iid]=item
            icon_key={'eleeveon.worlds':'worlds','eleeveon.schools':'schools','eleeveon.studio':'studio','eleeveon.engine':'engine','eleeveon.learn':'learn'}.get(item['id'])
            self.tree.insert('','end',iid=iid,text=item['name'],image=self.product_icons[icon_key] if icon_key else '',values=(item['version'],item['label'],item['platform']+(' / '+item['architecture'] if item['architecture'] else '')))
            if item['id']==selected_key: restore=iid
        if restore is not None: self.tree.selection_set(restore)
        self.warning.configure(state='normal' if self.snapshot['errors'] else 'disabled')
        self.selection_changed()

    def selected(self):
        ids = self.tree.selection()
        return self.rows.get(ids[0]) if ids else None

    def selection_changed(self):
        item = self.selected()
        text = 'Select an installed application or add a local sealed package directory.'
        if item:
            metadata = item.get('metadata', {})
            category = metadata.get('category', '')
            text = f"{item['id']}  •  {dict(DIVISIONS)[item['division']]}" + (f'  •  {category}' if category else '')
            if metadata.get('description'): text += '\n' + metadata['description'][:240]
            if item['path']: text += '\n' + item['path']
        self.detail.configure(text=text)
        is_web=bool(item and item['kind']=='pwa')
        for name, button in self.actions.items():
            if is_web: button.pack_forget()
            elif not button.winfo_manager(): button.pack(side='left',padx=(0,5))
            allowed = bool(item and not self.busy and ((name == 'install' and bool(item['candidates'])) or (item['kind'] == 'installed' and (name in ('verify','uninstall','shortcuts') or (name == 'launch' and item['compatible'])))))
            if item and item.get('sdk') and item.get('kind')=='installed':
                if name in ('uninstall','shortcuts'): allowed=False
                if name=='launch': allowed=not self.busy and os.name=='nt'
            if name=='launch': button.configure(text='Open SDK folder' if item and item.get('sdk') else 'Launch')
            button.configure(state='normal' if allowed else 'disabled')
        for name,button in self.web_actions.items():
            if is_web:
                if not button.winfo_manager(): button.pack(side='left',padx=(0,5))
                button.configure(state='disabled' if self.busy else 'normal')
                if name=='save': button.configure(text='Remove from Library' if item['saved'] else 'Save to Library')
            else: button.pack_forget()
        for button in (self.catalog_btn, self.refresh_btn, self.manage_btn, self.dev_btn,self.publisher_btn,self.account_btn,self.licence_btn,self.update_btn): button.configure(state='disabled' if self.busy else 'normal')

    def account_config(self):
        try:
            cfg = accounts.config()
            if not cfg:
                raise ValueError('Account services are not configured.')
            return cfg
        except (OSError, ValueError):
            messagebox.showinfo('Eleeveon Account','Account services are not configured or invalid. Local installations remain available.',parent=self.root)
            return None

    def account_action(self):
        if self.busy: return
        if self.account_session and self.account_session.active():
            self.show_account_profile()
        elif self._session_store and self._session_store.exists():
            self.show_account_profile()
        else:
            self.begin_account_signin()

    def begin_account_signin(self):
        if self.busy: return
        cfg = self.account_config()
        if not cfg: return
        if self._session_store is None and os.name == 'nt':
            messagebox.showinfo('Eleeveon Account',self._session_store_error,parent=self.root)
            return
        def accepted(result):
            session, saved = result
            try:
                if licences.key(): self.licence_store.select_account(session.account_id)
            except (OSError,ValueError,KeyError):
                if self._session_store: self._session_store.clear()
                messagebox.showerror('Eleeveon Account','Could not select local licence state.',parent=self.root); return
            self.account_session = session
            self._session_retry = 0
            self._session_due = time.monotonic()+max(5,(session.expires-time.monotonic())*0.75)
            self.update_profile_button()
            self.status.configure(text='Signed in to Eleeveon Account.' if saved else 'Signed in for this run only; secure session storage unavailable.')
        def work():
            session = accounts.sign_in(cfg)
            try:
                if self._session_store:
                    self._session_store.remember(cfg, session)
                    saved = True
                else: saved = False
            except (OSError,ValueError):
                saved = False
            return session, saved
        self.start('Continue sign-in in your browser',work,accepted)

    def update_profile_button(self):
        session = self.account_session
        if session and session.active():
            label = session.profile.get('name') or session.profile.get('email') or 'Eleeveon Account'
            initials = ''.join(x[0] for x in label.split()[:2]).upper()
            text = initials+' · '+label[:24]
        elif self._session_store and self._session_store.exists():
            text = 'Account · reconnect'
        else:
            text = 'Sign in to Eleeveon'
        self.account_btn.configure(text=text)

    def renew_account(self):
        if self.busy or not self._session_store or not self._session_store.exists(): return
        if time.monotonic() < self._session_retry: return
        try: cfg = accounts.config()
        except (OSError,ValueError):
            self._session_retry = time.monotonic()+120
            return
        if not cfg:
            self._session_retry = time.monotonic()+120
            return
        def work():
            try:
                return ('ok',self._session_store.renew(cfg))
            except persistent.InvalidSession:
                self._session_store.clear()
                return ('expired',None)
            except (persistent.Unavailable,OSError,ValueError):
                return ('offline',None)
        def accepted(result):
            state, session = result
            if state == 'ok' and session:
                try:
                    if licences.key(): self.licence_store.select_account(session.account_id)
                except (OSError,ValueError,KeyError):
                    self.account_session=None
                    self._session_retry=time.monotonic()+120
                    self.update_profile_button()
                    self.status.configure(text='Could not select local licence state.')
                    return
                self.account_session=session
                self._session_retry=0
                self._session_due=time.monotonic()+max(5,(session.expires-time.monotonic())*0.75)
                self.status.configure(text='Eleeveon account session restored.')
            elif state == 'expired':
                self.account_session=None
                self.status.configure(text='Account session expired. Sign in again.')
            else:
                self._session_retry=time.monotonic()+60
                self.status.configure(text='Account offline. Saved sign-in retained; will retry.')
            self.update_profile_button()
        self.start('Restoring Eleeveon account',work,accepted)

    def end_account_session(self, *, switch=False):
        if self.busy: return
        session=self.account_session
        try: cfg=accounts.config()
        except (OSError,ValueError): cfg=None
        def work():
            self.licence_store.sign_out()
            if self._session_store:
                return self._session_store.logout(cfg,session)
            return False
        def accepted(central):
            self.account_session=None
            self._session_retry=0
            self.update_profile_button()
            self.status.configure(text='Signed out centrally and locally.' if central else
                'Signed out locally. Central logout not confirmed.')
            if switch:
                self.root.after(100,self.begin_account_signin)
        self.start('Signing out of Eleeveon',work,accepted)

    def show_account_profile(self):
        import webbrowser
        session=self.account_session
        active=bool(session and session.active())
        if not active and not (self._session_store and self._session_store.exists()): return
        profile=session.profile if active else {}
        panel=tk.Toplevel(self.root); panel.title('Eleeveon Account'); panel.transient(self.root)
        frame=ttk.Frame(panel,padding=20); frame.pack(fill='both',expand=True)
        ttk.Label(frame,text=profile.get('name') or 'Eleeveon Account',style='Heading.TLabel',wraplength=360).pack(anchor='w')
        if profile.get('email'):
            ttk.Label(frame,text=profile['email']+(' · Verified' if profile.get('emailVerified') else ' · Not verified'),wraplength=360).pack(anchor='w',pady=5)
        ttk.Label(frame,text='Signed in on this device' if active else 'Saved sign-in · reconnect to verify',style='Muted.TLabel').pack(anchor='w')
        ttk.Button(frame,text='Manage account on website',command=lambda:webbrowser.open('https://eleeveon.com/account')).pack(fill='x',pady=(12,4))
        if active:
            ttk.Button(frame,text='My central product library',command=lambda:(panel.destroy(),self.central_library_action())).pack(fill='x',pady=4)
            ttk.Button(frame,text='Product licences and devices',command=lambda:(panel.destroy(),self.licence_action())).pack(fill='x',pady=4)
        else:
            def retry():
                panel.destroy()
                self._session_retry=0
                self.renew_account()
            ttk.Button(frame,text='Reconnect now',command=retry).pack(fill='x',pady=4)
        def leave(switch=False):
            if self.busy: return
            label='Switch accounts' if switch else 'Sign out'
            if not messagebox.askyesno(label,'Clear the saved Hub session and local offline licences? Installed applications and saved data remain.',parent=panel): return
            panel.destroy()
            self.end_account_session(switch=switch)
        ttk.Button(frame,text='Switch account',command=lambda:leave(True)).pack(fill='x',pady=4)
        ttk.Button(frame,text='Sign out',command=leave).pack(fill='x',pady=4)
        ttk.Button(frame,text='Close',command=panel.destroy).pack(fill='x',pady=4)
        def expiry():
            if panel.winfo_exists():
                if (self.account_session is not session or bool(session and session.active()) != active):
                    panel.destroy()
                else: panel.after(1000,expiry)
        panel.after(1000,expiry)

    def central_library_action(self):
        if self.busy: return
        session = self.account_session
        if not session or not session.active():
            messagebox.showinfo('Central product library','Sign in or reconnect to view your central account library. Local applications remain available.',parent=self.root)
            return
        cfg = self.account_config()
        if not cfg: return
        existing = getattr(self,'_central_library_panel',None)
        if existing is not None and existing.winfo_exists():
            existing.destroy()
        def work():
            try: return ('ok',central_library.fetch(cfg,session))
            except persistent.InvalidSession: return ('expired',None)
            except (OSError,ValueError): return ('unavailable',None)
        def ready(result):
            current = self.account_session
            if not current or not current.active() or current.account_id != session.account_id: return
            state, snapshot = result
            if state == 'expired':
                self._session_retry=0
                self._session_due=0
                self.account_session=None
                self.update_profile_button()
                self.status.configure(text='Account needs reconnection. No library information displayed.')
                return
            panel = tk.Toplevel(self.root); panel.title('My central product library'); panel.transient(self.root)
            self._central_library_panel=panel
            frame=ttk.Frame(panel,padding=20); frame.pack(fill='both',expand=True)
            ttk.Label(frame,text='My central product library',style='Heading.TLabel').pack(anchor='w')
            ttk.Label(frame,text=current.profile.get('name') or current.profile.get('email') or 'Eleeveon Account',style='Muted.TLabel',wraplength=420).pack(anchor='w',pady=(4,12))
            if state=='ok':
                for item in snapshot['products']:
                    product=item['productId']
                    row=ttk.Frame(frame); row.pack(fill='x',pady=6)
                    ttk.Label(row,image=self.product_icons[central_library.ICONS[product]]).pack(side='left',padx=(0,8))
                    words=ttk.Frame(row); words.pack(side='left',fill='x',expand=True)
                    ttk.Label(words,text=central_library.NAMES[product]).pack(anchor='w')
                    ttk.Label(words,text=central_library.LABELS[item['status']],style='Muted.TLabel').pack(anchor='w')
                ttk.Separator(frame).pack(fill='x',pady=10)
                ttk.Label(frame,text=f"Active installations: {snapshot['activeDevices']}  ·  Revoked: {snapshot['revokedDevices']}").pack(anchor='w')
                ttk.Label(frame,text='Verified account snapshot. A recorded entitlement is not a device activation or proof of a paid purchase.',style='Muted.TLabel',wraplength=420).pack(anchor='w',pady=8)
                self.status.configure(text='Central product library refreshed.')
            else:
                ttk.Label(frame,text='The central library is currently unavailable. No ownership status has been inferred. Try Refresh after reconnecting.',wraplength=420).pack(anchor='w',pady=8)
                self.status.configure(text='Central product library unavailable.')
            ttk.Label(frame,text='Local installations and saved web shortcuts are managed separately. Paid purchases are not enabled.',style='Muted.TLabel',wraplength=420).pack(anchor='w',pady=8)
            def refresh_library():
                if self.busy: return
                panel.destroy(); self.central_library_action()
            ttk.Button(frame,text='Refresh from Eleeveon',command=refresh_library).pack(fill='x',pady=4)
            ttk.Button(frame,text='Open local library',command=lambda:(panel.destroy(),self.navigate('library'))).pack(fill='x',pady=4)
            ttk.Button(frame,text='Close',command=panel.destroy).pack(fill='x',pady=4)
            def verify_account():
                if panel.winfo_exists():
                    current=self.account_session
                    if not current or not current.active() or current.account_id != session.account_id: panel.destroy()
                    else: panel.after(500,verify_account)
            panel.after(500,verify_account)
        self.start('Loading central product library',work,ready)

    def licence_action(self):
        if self.busy: return
        try: k=licences.key()
        except (OSError,ValueError):
            messagebox.showerror('Licences','Invalid publisher licence configuration',parent=self.root); return
        if not k:
            messagebox.showinfo('Licences','Publisher licensing is not configured. Local developer workflow remains available.',parent=self.root); return
        dialog=tk.Toplevel(self.root); dialog.title('Free Developer Preview licences'); dialog.transient(self.root); dialog.grab_set()
        frame=ttk.Frame(dialog,padding=16); frame.pack(fill='both',expand=True)
        ttk.Label(frame,text='Account licences · 7-day offline validity',style='Heading.TLabel').pack(anchor='w')
        def activate(product):
            dialog.destroy(); self.start('Acquiring free licence',lambda:self.licence_store.activate(product,k,self.account_session),lambda _:self.status.configure(text='Free licence activated.'))
        for product in licences.PRODUCTS:
            try: self.licence_store.current(product,k); status='Offline licence valid'
            except (OSError,ValueError,TypeError,KeyError): status='Activation or renewal required'
            ttk.Label(frame,text=product+' — '+status).pack(anchor='w',pady=(8,0))
            ttk.Button(frame,text='Acquire / renew',command=lambda p=product:activate(p)).pack(anchor='w')
        def devices():
            dialog.destroy()
            def show(data):
                rows=data.get('devices',[])
                panel=tk.Toplevel(self.root); panel.title('Registered installations'); panel.transient(self.root); panel.grab_set()
                items=tk.Listbox(panel,width=78,height=8); items.pack(fill='both',expand=True,padx=10,pady=10)
                for row in rows: items.insert('end',row['platform']+' · '+row['installationId']+(' · Revoked' if row['revokedAt'] else ''))
                def revoke():
                    indexes=items.curselection()
                    if not indexes:return
                    identifier=rows[indexes[0]]['installationId']
                    if messagebox.askyesno('Revoke installation','Stop future renewals on this installation? Existing offline tickets may remain valid until expiry.',parent=panel):
                        panel.destroy(); self.start('Revoking installation',lambda:self.licence_store.revoke(identifier,self.account_session),lambda _:self.status.configure(text='Installation revoked.'))
                ttk.Button(panel,text='Revoke selected installation',command=revoke).pack(pady=6)
            self.start('Loading registered installations',lambda:self.licence_store.list_online(self.account_session),show)
        ttk.Button(frame,text='Manage registered installations',command=devices).pack(fill='x',pady=(14,4))
        def clear():
            if not messagebox.askyesno('Sign out','Clear saved account session and offline licences?',parent=dialog): return
            dialog.destroy()
            self.end_account_session()
        ttk.Button(frame,text='Clear offline licences and sign out',command=clear).pack(fill='x',pady=4)
        ttk.Button(frame,text='Close',command=dialog.destroy).pack(fill='x')

    def development_tools(self):
        if self.busy: return
        if not shortcuts.supported():
            messagebox.showinfo('Development tools', 'Automatic installation is currently available on Windows x64.', parent=self.root); return
        dialog = tk.Toplevel(self.root); dialog.title('Eleeveon development tools'); dialog.transient(self.root); dialog.grab_set()
        frame = ttk.Frame(dialog, padding=16); frame.pack(fill='both', expand=True)
        ttk.Label(frame, text='Install only what you need', style='Heading.TLabel').pack(anchor='w')
        report = ttk.Label(frame, justify='left', wraplength=620); report.pack(anchor='w', pady=10)
        def update():
            try:
                root = dev_tools.managed_root(); found = dev_tools.detect(root)
                report.configure(text='Managed location: '+str(root)+'\n\n'+'\n'.join(k+': '+str(v or 'Not installed') for k,v in found.items()))
            except (OSError, ValueError, KeyError) as exc: report.configure(text=str(exc))
        def location():
            path = filedialog.askdirectory(title='Choose development tools location', parent=dialog)
            if path:
                try: dev_tools.configure(path); update()
                except (OSError,ValueError) as exc: messagebox.showerror('Development tools',str(exc),parent=dialog)
        def setup(profile):
            if not messagebox.askyesno('Install missing tools', 'Download and install missing '+profile+' development tools from their official providers? Downloads may be several GB. Review the provider terms in the setup console.', parent=dialog): return
            dialog.destroy()
            def work():
                if dev_tools.setup_console(profile): raise ValueError('Setup did not finish. See the setup console for details.')
                return dev_tools.environment(profile)
            self.start('Preparing '+profile+' development tools',work,lambda _: self.status.configure(text=profile+' development tools ready.'))
        ttk.Button(frame,text='Change storage location',command=location).pack(fill='x',pady=3)
        for profile,label in [('git','Git version control'),('windows','Windows C++ development'),('android','Android development')]:
            ttk.Button(frame,text='Prepare '+label,command=lambda p=profile:setup(p)).pack(fill='x',pady=3)
        ttk.Button(frame,text='Close',command=dialog.destroy).pack(fill='x',pady=(12,0)); update()

    def choose_catalog(self):
        if self.busy: return
        path = filedialog.askdirectory(parent=self.root, title='Select a trusted sealed package or catalog folder')
        if not path: return
        candidate = Path(path).expanduser().absolute()
        if self.hub.preference_error and not messagebox.askyesno('Repair catalog settings', 'Saved catalog settings are invalid. Replace them?', parent=self.root): return
        self.start('Saving catalog', lambda: self.hub.add_catalog(candidate), lambda _: self.refresh())

    def manage_catalogs(self):
        if self.busy: return
        dialog = tk.Toplevel(self.root); dialog.title('Local catalogs'); dialog.geometry('620x310'); dialog.transient(self.root)
        ttk.Label(dialog, text='Saved and session catalog folders').pack(anchor='w', padx=12, pady=10)
        box = tk.Listbox(dialog, selectmode='single',bg=self.palette['field'],fg=self.palette['fg'],selectbackground=self.palette['selected'],selectforeground=self.palette['fg']); box.pack(fill='both', expand=True, padx=12)
        paths = list(self.hub.catalogs)
        for path in paths: box.insert('end', str(path))
        def remove():
            selection = box.curselection()
            if not selection: return
            path = paths[selection[0]]
            if self.hub.preference_error and not messagebox.askyesno('Repair catalog settings', 'Replace invalid saved settings?', parent=dialog): return
            dialog.destroy()
            self.start('Removing catalog', lambda: self.hub.remove_catalog(path), lambda _: self.refresh())
        ttk.Button(dialog, text='Remove selected catalog', command=remove).pack(pady=8)
        dialog.grab_set()

    def show_warnings(self):
        messagebox.showwarning('Catalog warnings', '\n\n'.join(f"{e['path']}: {e['error']}" for e in self.snapshot['errors']), parent=self.root)

    def start(self, label, fn, on_success):
        if self.busy: return
        self.busy = True; self.status.configure(text=label+'…'); self.selection_changed()
        def work():
            try: self.results.put((True, fn(), on_success))
            except Exception as exc: self.results.put((False, str(exc), on_success))
        threading.Thread(target=work, daemon=True).start()

    def poll(self):
        try: ok, value, callback = self.results.get_nowait()
        except queue.Empty: pass
        else:
            self.busy = False; self.selection_changed()
            if ok: callback(value)
            else:
                self.status.configure(text='Operation failed. No success has been recorded.')
                messagebox.showerror('Eleeveon Hub', value, parent=self.root)
        if time.monotonic() >= self.next_theme_check:
            self.next_theme_check = time.monotonic()+1
            if self.account_session and not self.account_session.active():
                self.account_session=None; self.update_profile_button()
            if (self._session_store and self._session_store.exists() and not self.busy
                and (not self.account_session or time.monotonic() >= self._session_due)):
                self.renew_account()
            if theme.resolve(self.appearance.get()) != self.effective_theme: self.apply_theme()
        self.poll_id = self.root.after(60, self.poll)

    def act(self, name):
        item = self.selected()
        if not item or self.busy or str(self.actions[name]['state']) == 'disabled': return
        app_id = item['id']; label = item['name']
        if item.get('sdk') and item.get('kind')=='installed':
            if name=='verify':
                self.start('Verifying SDK',lambda:sdk_install.verify_version(self.hub.root,item['version']),lambda _:self.status.configure(text='SDK payload verified.')); return
            if name=='launch':
                self.start('Verifying and opening SDK directory',lambda:sdk_install.verify_version(self.hub.root,item['version']),lambda _:os.startfile(item['path'])); return
            if name in ('uninstall','shortcuts'): return
        if name == 'install':
            candidates=item['candidates']
            if len(candidates)==1: self.confirm_install(candidates[0])
            else: self.choose_package(candidates)
        elif name == 'uninstall':
            if not messagebox.askyesno('Uninstall application', f'Remove managed files for {label}? User data is retained. Close any running copy first. Remove shortcuts separately if created.', parent=self.root): return
            self.start('Uninstalling '+label, lambda: self.hub.uninstall(app_id), lambda _: self.refresh())
        elif name == 'shortcuts':
            choice = messagebox.askyesnocancel('Windows shortcuts', 'Create or refresh Desktop and Start menu shortcuts? Choose No to remove them.', parent=self.root)
            if choice is not None:
                fn = self.hub.create_shortcuts if choice else self.hub.remove_shortcuts
                self.start('Managing shortcuts', lambda: fn(app_id), lambda _: self.status.configure(text='Shortcut operation completed.'))
        elif name == 'verify':
            self.start('Verifying '+label, lambda: self.hub.verify(app_id), lambda _: self.status.configure(text=label+' — payload verified.'))
        elif name == 'launch':
            self.start('Launching '+label+' (management paused until exit)', lambda: (self.licence_store.require(app_id,self.account_session),self.hub.launch(app_id))[1], lambda code: self.status.configure(text=f'{label} exited with code {code}.'))

    def confirm_install(self,item):
        if self.busy: return
        label=item['name']
        if item.get('remote'):
            if not messagebox.askyesno('Download package',f"Download and install {label} {item['version']} ({item['remote']['bytes']/1024**2:.1f} MiB)?\nOfficial publisher signature and package hash will be checked. Close any running copy.\n\n{item['path']}",parent=self.root): return
            self.start('Downloading and verifying '+label,lambda:(self.licence_store.require(item['id'],self.account_session,online=True),distribution.install_release(self.hub.root,item['remote']))[1],lambda _:self.refresh()); return
        if not messagebox.askyesno('Install local package',f"Install or replace {label} {item['version']}?\nOnly install packages from a trusted source. Close any running copy first.\n\n{item['path']}",parent=self.root): return
        self.start('Installing '+label,lambda:(self.licence_store.require(item['id'],self.account_session,online=True),self.hub.install(item['path']))[1],lambda _:self.refresh())

    def choose_package(self,candidates):
        dialog=tk.Toplevel(self.root); dialog.title('Choose a package'); dialog.transient(self.root); dialog.grab_set(); dialog.geometry('660x300')
        frame=ttk.Frame(dialog,padding=12); frame.pack(fill='both',expand=True)
        ttk.Label(frame,text='Select the exact version and source to install.').pack(anchor='w',pady=(0,8))
        box=tk.Listbox(frame,bg=self.palette['field'],fg=self.palette['fg'],selectbackground=self.palette['selected'],selectforeground=self.palette['fg']); box.pack(fill='both',expand=True)
        for r in candidates: box.insert('end',r['version']+'   |   '+r['path'])
        def choose():
            indexes=box.curselection()
            if indexes: dialog.destroy(); self.confirm_install(candidates[indexes[0]])
        ttk.Button(frame,text='Continue',command=choose).pack(pady=8)

    def on_destroy(self, event):
        if event.widget == self.root:
            self.root.after_cancel(self.poll_id)

    def close(self):
        if self.busy:
            messagebox.showinfo('Eleeveon Hub', 'An operation or launched application is active. Finish it before closing Hub.', parent=self.root); return
        if self._session_store: self._session_store.close()
        self.root.destroy()


def run(hub):
    from eleeveon_ui import window as app_window
    app_window.set_identity('hub')
    root = tk.Tk()
    HubWindow(root, hub)
    root.mainloop()
    return 0
