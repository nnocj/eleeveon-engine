"""Installed Worlds entrypoint. The runtime is the sealed application root."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT))
from applications.worlds.selector.__main__ import main

if __name__ == '__main__':
    # No external runtime override in managed packages.
    main(['--catalog', str(ROOT/'universes'), '--runtime', str(ROOT)], managed=True)
