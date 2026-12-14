"""Theme-aware desktop artwork rendered from the approved SVG originals."""
import tkinter as tk
from pathlib import Path
from . import theme

PRODUCTS = ('parent', 'hub', 'schools', 'studio', 'engine', 'worlds',
            'zevotu', 'earth', 'learn', 'rewire')
HUB_ICONS = ('worlds', 'schools', 'studio', 'engine', 'hub', 'learn',
             'zevotu', 'earth', 'rewire')
ALIASES = {'simulationlab': 'studio', 'simulation-lab': 'studio',
           'eleeveon.simulationlab': 'studio'}

def actual_mode(mode):
    value = str(mode).lower()
    return value if value in ('light', 'dark') else theme.resolve('System')

def asset(product, mode, size=32):
    product = ALIASES.get(product, product)
    if product not in PRODUCTS:
        raise ValueError('Unknown branding product: ' + str(product))
    return theme.ASSETS / f'brand-{product}-{actual_mode(mode)}-{size}.png'

def photo(root, product, mode='System', size=32):
    return tk.PhotoImage(master=root, file=str(asset(product, mode, size)))

def replace_photo(image, product, mode, size=32):
    path = asset(product, mode, size)
    # Keep the Tcl image identifier so existing Treeview rows and labels update.
    if str(image.cget('file')) != str(path):
        image.blank()
        image.configure(file=str(path))

def hub_icons(root, mode='System'):
    result = {key: photo(root, key, mode) for key in HUB_ICONS}
    for alias, product in ALIASES.items():
        result[alias] = result[product]
    return result

def product_from_icon(icon):
    name = Path(icon).stem.lower()
    for suffix in ('-product', '-logo', '-icon'):
        if name.endswith(suffix):
            name = name[:-len(suffix)]
            break
    if name.startswith('eleeveon-'):
        name = name[len('eleeveon-'):]
    name = ALIASES.get(name, name)
    return name if name in PRODUCTS else None

def set_window_icon(root, icon, mode='System'):
    product = product_from_icon(icon)
    if product:
        path = asset(product, mode, 256)
        if path.is_file():
            root._eleeveon_icon = tk.PhotoImage(master=root, file=str(path))
            root.iconphoto(True, root._eleeveon_icon)
            return
    # Preserve unknown or legacy application icons.
    path = theme.ASSETS / icon
    root._eleeveon_icon = tk.PhotoImage(master=root, file=str(path))
    root.iconphoto(True, root._eleeveon_icon)

def refresh_hub(hub):
    if not hasattr(hub, 'small_logo') or not hasattr(hub, 'product_icons'):
        return
    mode = actual_mode(hub.appearance.get() if hasattr(hub, 'appearance') else 'System')
    if getattr(hub, '_brand_mode', None) == mode:
        return
    replace_photo(hub.logo, 'hub', mode, 256)
    replace_photo(hub.small_logo, 'hub', mode, 52)
    for key in HUB_ICONS:
        replace_photo(hub.product_icons[key], key, mode, 32)
    from . import window
    window.native_icon(hub.root, 'hub-product.png', mode)
    hub._brand_mode = mode
