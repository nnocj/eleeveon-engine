"""Theme tokens, persistent Hub appearance and reusable Tk styles."""
import json
import os
from pathlib import Path
import tempfile
import sys

BRAND = {'gold':'#FFB600', 'blue':'#096BC0', 'green':'#63BD45', 'teal':'#05B2A7'}
PALETTES = {
    'dark': dict(bg='#101722', panel='#172330', field='#111C29', fg='#EAF1F7', muted='#A8BACB', button='#26394B', hover='#34566A', selected='#234F65', border='#304557', accent='#58D7C9', disabled='#8798AB'),
    'light': dict(bg='#F2F5F8', panel='#FFFFFF', field='#FFFFFF', fg='#182C3D', muted='#526477', button='#E2EBF2', hover='#CDDEE8', selected='#D3EBED', border='#CEDAE4', accent='#076E68', disabled='#667788'),
}
MODES = ('System', 'Dark', 'Light')
ASSETS = Path(__file__).resolve().parent / 'assets'

def system_mode():
    if sys.platform == 'win32':
        try:
            import winreg
            with winreg.OpenKey(winreg.HKEY_CURRENT_USER, r'Software\Microsoft\Windows\CurrentVersion\Themes\Personalize') as key:
                return 'light' if winreg.QueryValueEx(key,'AppsUseLightTheme')[0] else 'dark'
        except (OSError, ImportError): pass
    return 'dark'

def resolve(mode):
    return system_mode() if mode == 'System' else mode.lower() if mode in MODES else 'dark'

def load(root):
    try:
        file = Path(root)/'.hub-appearance.json'
        if file.is_symlink(): return 'System'
        value = json.loads(file.read_text(encoding='utf-8')).get('theme')
        return value if value in MODES else 'System'
    except (OSError, ValueError, AttributeError): return 'System'

def save(root, mode):
    if mode not in MODES: raise ValueError('Invalid theme')
    root=Path(root); root.mkdir(parents=True, exist_ok=True)
    file=root/'.hub-appearance.json'
    if root.is_symlink() or file.is_symlink(): raise ValueError('Linked appearance settings')
    fd, temp=tempfile.mkstemp(prefix='.appearance-',dir=root)
    try:
        with os.fdopen(fd,'w',encoding='utf-8') as out:
            json.dump({'theme':mode},out); out.flush(); os.fsync(out.fileno())
        os.replace(temp,file)
    finally:
        if os.path.exists(temp): os.unlink(temp)

def apply(root, style, mode):
    p=PALETTES[resolve(mode)]
    root.configure(bg=p['bg']); style.theme_use('clam')
    style.configure('.',font=('Segoe UI',10),background=p['panel'],foreground=p['fg'])
    style.configure('TFrame',background=p['panel']); style.configure('Shell.TFrame',background=p['bg'])
    style.configure('TLabel',background=p['panel'],foreground=p['fg'])
    style.configure('Muted.TLabel',foreground=p['muted']); style.configure('Accent.TLabel',foreground=p['accent'],font=('Segoe UI',10,'bold'))
    style.configure('Title.TLabel',font=('Segoe UI',24,'bold')); style.configure('Heading.TLabel',font=('Segoe UI',13,'bold'))
    style.configure('TButton',padding=(10,7),background=p['button'],foreground=p['fg'],borderwidth=0)
    style.map('TButton',background=[('active',p['hover']),('disabled',p['panel'])],foreground=[('disabled',p['disabled'])])
    style.configure('Nav.TButton',anchor='w',padding=(13,10)); style.configure('Selected.Nav.TButton',background=p['selected'])
    style.configure('Treeview',background=p['field'],fieldbackground=p['field'],foreground=p['fg'],rowheight=38,borderwidth=1,bordercolor=p['border'],lightcolor=p['border'],darkcolor=p['border'])
    style.configure('Treeview.Heading',background=p['button'],foreground=p['fg'],font=('Segoe UI',10,'bold'),borderwidth=0)
    style.map('Treeview',background=[('selected',p['selected'])],foreground=[('selected',p['fg'])])
    style.configure('TEntry',fieldbackground=p['field'],foreground=p['fg'],insertcolor=p['fg'],bordercolor=p['border'])
    style.configure('TCombobox',fieldbackground=p['field'],foreground=p['fg'],arrowcolor=p['fg'])
    style.map('TCombobox',fieldbackground=[('readonly',p['field'])],foreground=[('readonly',p['fg'])])
    root.option_add('*TCombobox*Listbox.background',p['field']); root.option_add('*TCombobox*Listbox.foreground',p['fg'])
    root.option_add('*TCombobox*Listbox.selectBackground',p['selected'])
    style.configure('Vertical.TScrollbar',background=p['button'],troughcolor=p['field'],arrowcolor=p['fg'],bordercolor=p['border'],lightcolor=p['button'],darkcolor=p['button'])
    return p
