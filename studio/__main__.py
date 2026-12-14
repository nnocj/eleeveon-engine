"""Launch Studio or create/inspect a project without a graphical display."""
import argparse
import json
import sys
from .core import Project

def main(argv=None):
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--project',help='Open this application directory')
    p.add_argument('--inspect',action='store_true',help='Print project descriptor and exit (requires --project)')
    p.add_argument('--create',help='Create a new project at this path and exit')
    p.add_argument('--id'); p.add_argument('--name'); p.add_argument('--category',default='General')
    a=p.parse_args(argv)
    try:
        if a.create:
            if not a.id or not a.name: p.error('--create requires --id and --name')
            print(Project.create(a.create,a.id,a.name,a.category).root); return 0
        if a.inspect:
            if not a.project: p.error('--inspect requires --project')
            print(json.dumps(Project(a.project).descriptor,indent=2)); return 0
        import tkinter as tk
        from .gui import StudioWindow
        from eleeveon_ui import window as app_window
        app_window.set_identity('studio')
        root=tk.Tk(); StudioWindow(root,a.project); root.mainloop(); return 0
    except (OSError,ValueError,ImportError) as exc:
        print('Studio:',exc,file=sys.stderr); return 1

if __name__=='__main__': sys.exit(main())
