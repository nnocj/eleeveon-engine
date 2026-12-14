"""Native caption styling, preserving OS resize, snap, accessibility and controls."""
import sys
from . import theme, branding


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
    native_icon(root, icon, mode())
    last=[None]
    def refresh():
        actual=theme.resolve(mode())
        if actual!=last[0]:
            last[0]=actual; caption(root,actual.title())
            native_icon(root, icon, actual)
            if changed: changed(actual)
        root._eleeveon_caption_job=root.after(1000,refresh)
    def stop(e):
        if e.widget is root:
            try: root.after_cancel(root._eleeveon_caption_job)
            except (AttributeError,tk.TclError): pass
    root.bind('<Destroy>',stop,add='+'); root.after_idle(refresh)


def set_identity(product):
    """Set the process AppUserModelID before creating the first native window."""
    if sys.platform != 'win32': return
    import ctypes
    from ctypes import wintypes
    fn = ctypes.windll.shell32.SetCurrentProcessExplicitAppUserModelID
    fn.argtypes = [wintypes.LPCWSTR]
    fn.restype = ctypes.c_long
    result = fn('Eleeveon.' + product.capitalize())
    if result != 0:
        raise OSError('Could not set Eleeveon application identity.')


def native_icon(root, icon, mode):
    """Set the current window's icon, not only Tk's default for future windows."""
    branding.set_window_icon(root, icon, mode)
    if sys.platform != 'win32': return
    product = branding.product_from_icon(icon)
    path = (theme.ASSETS / ('brand-' + product + '-' + branding.actual_mode(mode) + '.ico')) if product else theme.ASSETS / icon.replace('.png','.ico')
    if not path.is_file(): return
    root.iconbitmap(default=str(path))
    root.iconbitmap(str(path))
    root._eleeveon_native_path = str(path)
    root._eleeveon_native_mode = mode
    # Tk creates the native wrapper when the window is mapped. Apply after mapping.
    if not getattr(root, '_eleeveon_icon_map_bound', False):
        def on_map(event):
            if event.widget is root:
                root.after_idle(lambda: _apply_mapped_icon(root))
        root.bind('<Map>', on_map, add='+')
        root._eleeveon_icon_map_bound = True
    root.after_idle(lambda: _apply_mapped_icon(root))


def _apply_mapped_icon(root):
    if sys.platform != 'win32' or not root.winfo_exists() or not root.winfo_ismapped(): return
    import ctypes as c
    from ctypes import wintypes as w
    user = c.WinDLL('user32', use_last_error=True)
    user.GetAncestor.argtypes = [w.HWND, w.UINT]
    user.GetAncestor.restype = w.HWND
    hwnd = user.GetAncestor(root.winfo_id(), 2) or root.winfo_id()
    path = root._eleeveon_native_path
    # Use the actual HWND with explicit large and small icons. Handles are retained
    # while the window uses them and previous owned handles are released on change.
    user.LoadImageW.argtypes = [w.HINSTANCE, w.LPCWSTR, w.UINT, c.c_int, c.c_int, w.UINT]
    user.LoadImageW.restype = w.HANDLE
    user.SendMessageW.argtypes = [w.HWND, w.UINT, w.WPARAM, w.LPARAM]
    user.SendMessageW.restype = c.c_ssize_t
    user.GetSystemMetrics.argtypes = [c.c_int]
    user.GetSystemMetrics.restype = c.c_int
    user.DestroyIcon.argtypes = [w.HANDLE]
    user.DestroyIcon.restype = w.BOOL
    old = getattr(root, '_eleeveon_owned_icons', ())
    handles = []
    for kind, sx, sy in ((0,49,50),(1,11,12)):
        handle = user.LoadImageW(None, path, 1, user.GetSystemMetrics(sx), user.GetSystemMetrics(sy), 0x10)
        if not handle:
            for loaded in handles: user.DestroyIcon(loaded)
            return  # Tk's current-window icon remains in place.
        handles.append(handle)
    for kind, handle in enumerate(handles):
        user.SendMessageW(hwnd, 0x0080, kind, handle)
    root._eleeveon_owned_icons = tuple(handles)
    for handle in old: user.DestroyIcon(handle)
    caption(root, root._eleeveon_native_mode)

