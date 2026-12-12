"""Project workspace shared by Studio's desktop UI and command line."""
from pathlib import Path
from scripts import create_application, package_app as packages

DESCRIPTOR = 'eleeveon-application.json'
EXCLUDED = {'build', 'out', 'release', 'user-data', 'cache', 'saves', '__pycache__'}
MAX_FILES = 2000
MAX_PREVIEW = 128 * 1024

class Project:
    def __init__(self, root):
        self.root = Path(root).expanduser().absolute()
        packages.require(self.root.is_dir() and not packages.linked(self.root), 'Invalid project directory')
        self.descriptor = packages.read_application_descriptor(packages.no_links(self.root, packages.safe_path(DESCRIPTOR)))
        for name in ('CMakeLists.txt', 'main.cpp'):
            packages.require(packages.no_links(self.root, packages.safe_path(name)).is_file(), 'Missing project file: '+name)

    @classmethod
    def create(cls, destination, app_id, name, category='General'):
        create_application.create(Path(destination), app_id, name, metadata={'category': category})
        return cls(destination)

    def files(self):
        # Bound the scan and never follow symlinks/junctions or generated build trees.
        result, stack, visited = [], [self.root], 0
        while stack and visited < MAX_FILES:
            folder = stack.pop()
            for entry in sorted(folder.iterdir(), key=lambda p: p.name.casefold()):
                visited += 1
                if visited > MAX_FILES: break
                if entry.name.startswith('.') or packages.linked(entry): continue
                if entry.is_dir():
                    if entry.name not in EXCLUDED and not entry.name.startswith('build-'): stack.append(entry)
                elif entry.is_file(): result.append(entry.relative_to(self.root).as_posix())
        return sorted(result), bool(stack or visited >= MAX_FILES)

    def preview(self, relative):
        path = packages.no_links(self.root, packages.safe_path(relative))
        packages.require(path.is_file(), 'Not a project file')
        with path.open('rb') as stream: data = stream.read(MAX_PREVIEW+1)
        packages.require(b'\0' not in data, 'Binary file; preview unavailable')
        try: text = data[:MAX_PREVIEW].decode('utf-8')
        except UnicodeDecodeError as exc: raise ValueError('Not a UTF-8 text file') from exc
        return text + ('\n\n[Preview truncated]' if len(data)>MAX_PREVIEW else '')
