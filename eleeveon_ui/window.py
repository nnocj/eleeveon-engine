"""Native caption styling, preserving OS resize, snap, accessibility and controls."""
import sys
from . import theme


def colorref(value):
    r,g,b=(int(value[i:i+2],16) for i in (1,3,5))
    return r | (g<<8) | (b<<16)


def caption(root, mode):
    if sys.platform != 'win32': return
    try:
        import ctypes as c
        from ctypes import wintypes as w
        user=c.windll.user32; dwm=c.windll.dwmapi
        user.GetAncestor.argtypes=[w.HWND,w.UINT]; user.GetAncestor.restype=w.HWND
        fn=dwm.DwmSetWindowAttribute
        fn.argtypes=[w.HWND,w.DWORD,c.c_void_p,w.DWORD]; fn.restype=c.c_long
        hwnd=user.GetAncestor(root.winfo_id(),2) or root.winfo_id()
        dark=theme.resolve(mode)=='dark'; p=theme.PALETTES['dark' if dark else 'light']
        def set_attr(attr,value):
            v=w.DWORD(value); return fn(hwnd,attr,c.byref(v),c.sizeof(v))
        if set_attr(20,int(dark)) != 0: set_attr(19,int(dark))
        # Windows 11 supports explicit native titlebar colours; older systems ignore them.
        set_attr(35,colorref(p['panel'])); set_attr(36,colorref(p['fg'])); set_attr(34,colorref(p['border']))
    except (OSError,AttributeError,ValueError): pass


def bind(root, icon, mode=lambda:'System', changed=None):
    import tkinter as tk
    root._eleeveon_icon=tk.PhotoImage(file=str(theme.ASSETS/icon))
    root.iconphoto(True,root._eleeveon_icon)
    if sys.platform=='win32':
        try: root.iconbitmap(default=str(theme.ASSETS/icon.replace('.png','.ico')))
        except tk.TclError: pass
    last=[None]
    def refresh():
        actual=theme.resolve(mode())
        if actual!=last[0]:
            last[0]=actual; caption(root,actual.title())
            if changed: changed(actual)
        root._eleeveon_caption_job=root.after(1000,refresh)
    def stop(e):
        if e.widget is root:
            try: root.after_cancel(root._eleeveon_caption_job)
            except (AttributeError,tk.TclError): pass
    root.bind('<Destroy>',stop,add='+'); root.after_idle(refresh)
