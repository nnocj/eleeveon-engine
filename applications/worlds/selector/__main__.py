import argparse
from pathlib import Path


def main(argv=None, managed=False):
    worlds=Path(__file__).resolve().parents[1]
    root=worlds.parents[1]
    p=argparse.ArgumentParser(description='Open Eleeveon Worlds desktop universe selector')
    p.add_argument('--catalog',type=Path,default=worlds/'universes')
    p.add_argument('--runtime',type=Path,default=root/'build-worlds'/'runtime')
    args=p.parse_args(argv)
    import tkinter as tk
    from .gui import WorldsWindow
    from eleeveon_ui import window as app_window
    app_window.set_identity('worlds')
    window=tk.Tk(); WorldsWindow(window,args.catalog,args.runtime,managed=managed); window.mainloop()

if __name__=='__main__': main()
