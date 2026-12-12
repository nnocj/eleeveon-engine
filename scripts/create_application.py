#!/usr/bin/env python3
"""Create a standalone application project for the installed Eleeveon Engine SDK."""
import argparse
import json
from pathlib import Path
import shutil
import sys
if __package__:
    from .package_app import ID, require, application_metadata
else:
    from package_app import ID, require, application_metadata

TEMPLATE = Path(__file__).resolve().parents[1] / 'sdk/templates/application'


def create(destination, app_id, name, version='0.1.0', metadata=None, template=TEMPLATE):
    require(isinstance(app_id, str) and ID.fullmatch(app_id) and not app_id.endswith('.previous'), 'Invalid application ID')
    for value in (name, version):
        require(isinstance(value, str) and bool(value.strip()), 'Application name/version required')
    metadata = application_metadata(metadata if metadata is not None else {})
    # Only the validated, code-safe ID is substituted into C++.
    cmake = (template / 'CMakeLists.txt').read_text(encoding='utf-8')
    cpp = (template / 'main.cpp').read_text(encoding='utf-8')
    require('@APPLICATION_ID@' in cpp, 'Invalid application template')
    destination = Path(destination)
    destination.mkdir(parents=False, exist_ok=False)
    try:
        (destination / 'CMakeLists.txt').write_text(cmake, encoding='utf-8')
        (destination / 'main.cpp').write_text(cpp.replace('@APPLICATION_ID@', app_id), encoding='utf-8')
        descriptor = dict(schemaVersion=1, id=app_id, name=name, version=version, metadata=metadata)
        (destination / 'eleeveon-application.json').write_text(json.dumps(descriptor, indent=2)+'\n', encoding='utf-8')
    except BaseException:
        shutil.rmtree(destination)
        raise
    return destination


def main(argv=None):
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('destination', type=Path); p.add_argument('--id', required=True); p.add_argument('--name', required=True)
    p.add_argument('--version', default='0.1.0'); p.add_argument('--category'); p.add_argument('--description'); p.add_argument('--tag', action='append')
    a = p.parse_args(argv)
    try:
        metadata = {k:v for k,v in [('category',a.category),('description',a.description),('tags',a.tag)] if v is not None}
        print(create(a.destination, a.id, a.name, a.version, metadata))
    except (ValueError, OSError) as exc:
        print('Application project:', exc, file=sys.stderr); return 1
    return 0

if __name__ == '__main__': sys.exit(main())
