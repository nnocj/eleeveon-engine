#!/usr/bin/env python3
"""Run production platform checks; never install, launch, or delete a user's application."""
import argparse
import datetime
import json
from pathlib import Path
import platform
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
OFF = ['-DELEEVEON_BUILD_WORLDS=ON', '-DELEEVEON_SDK_ONLY=OFF',
       '-DELEEVEON_BUILD_NATIVE_GRAPHICS=OFF', '-DELEEVEON_BUILD_NATIVE_AUDIO=OFF',
       '-DELEEVEON_TEST_NATIVE_GRAPHICS=OFF', '-DELEEVEON_TEST_NATIVE_AUDIO=OFF',
       '-DELEEVEON_TEST_NATIVE_REGIONAL=OFF']

class Checks:
    def __init__(self, log_dir):
        self.log_dir = log_dir
        log_dir.mkdir(parents=True, exist_ok=True)
        self.results = []

    def skip(self, name, reason):
        self.results.append({'name': name, 'status': 'not_run', 'reason': reason})
        print(f'NOT RUN {name}: {reason}', flush=True)

    def run(self, name, command):
        command = list(map(str, command))
        log = self.log_dir / (name + '.log')
        print(f'RUN {name}: {command}', flush=True)
        with log.open('w', encoding='utf-8') as f:
            try:
                result = subprocess.run(command, cwd=ROOT, stdout=f, stderr=subprocess.STDOUT)
                code = result.returncode
            except OSError as exc:
                f.write(f'{exc}\n')
                code = 127
        status = 'passed' if code == 0 else 'failed'
        self.results.append({'name': name, 'status': status, 'exit_code': code,
                             'log': log.name, 'command': command})
        print(f'{status.upper()} {name} ({log})', flush=True)
        if code:
            print('\n'.join(log.read_text(encoding='utf-8', errors='replace').splitlines()[-18:]), flush=True)
        return code == 0

    def report(self):
        report = {'schema': 1, 'host': platform.system(), 'architecture': platform.machine(),
                  'results': self.results, 'physical_device_acceptance': 'not_run',
                  'desktop_gameplay_acceptance': 'not_run'}
        path = self.log_dir / 'report.json'
        path.write_text(json.dumps(report, indent=2) + '\n', encoding='utf-8')
        print(f'Report: {path}', flush=True)
        return int(any(r['status'] == 'failed' for r in self.results))


def main(argv=None):
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--jobs', type=int, default=1)
    p.add_argument('--test-timeout', type=int, default=600, help='Maximum seconds per CTest case')
    p.add_argument('--build-dir', type=Path, default=ROOT/'build-platform-check')
    p.add_argument('--log-dir', type=Path)
    p.add_argument('--cxx-flags', default=None, help='Optional compiler flags for desktop/headless CMake builds')
    p.add_argument('--hub-gui', action='store_true', help='Run graphical Hub, Worlds and Studio tests (requires Tkinter and a display)')
    p.add_argument('--desktop', action='store_true', help='Also compile the actual Raylib game; no launch')
    p.add_argument('--android', action='store_true', help='Also build and validate the Android APK; no install')
    p.add_argument('--sdk-path', help='Android SDK path (optional)')
    p.add_argument('--gradle', help='Gradle executable (optional)')
    p.add_argument('--raylib-source', help='Local Android Raylib source (optional)')
    args = p.parse_args(argv)
    if args.jobs < 1 or args.test_timeout < 1:
        p.error('--jobs and --test-timeout must be positive')
    logs = args.log_dir or ROOT/'out'/'platform-checks'/datetime.datetime.now().strftime('%Y%m%d-%H%M%S-%f')
    checks = Checks(logs.resolve())
    # Explicitly select production-only configurations, even in a reused CMake cache.
    build = args.build_dir.resolve()
    flags = [f'-DCMAKE_CXX_FLAGS={args.cxx_flags}'] if args.cxx_flags is not None else []
    config = ['cmake', '-S', ROOT, '-B', build, '-G', 'Ninja',
              '-DCMAKE_BUILD_TYPE=', *OFF, '-DELEEVEON_HEADLESS=ON', '-DELEEVEON_RAYLIB=OFF', *flags]
    if checks.run('headless_configure', config):
        if checks.run('headless_compile', ['cmake', '--build', build, '--parallel', args.jobs]):
            checks.run('headless_ctest', ['ctest', '--test-dir', build, '--output-on-failure', '--no-tests=error', '--timeout', args.test_timeout, '-j', args.jobs])
        else:
            checks.skip('headless_ctest', 'Compilation failed')
    else:
        checks.skip('headless_compile', 'Configuration failed')
        checks.skip('headless_ctest', 'Configuration failed')
    for name in ('platform_check', 'package_app', 'android_deploy', 'engine_sdk', 'hub', 'hub_management', 'applications', 'worlds_selector', 'worlds_management', 'universe_content', 'earth_content', 'studio', 'studio_scene', 'studio_terrain', 'studio_assets', 'studio_preview', 'studio_build', 'studio_publish', 'atlas_data'):
        checks.run(name, [sys.executable, ROOT/'tests'/f'test_{name}.py'])
    if args.hub_gui:
        checks.run('hub_gui', [sys.executable, ROOT/'tests'/'test_hub_gui.py'])
        checks.run('worlds_selector_gui', [sys.executable, ROOT/'tests'/'test_worlds_selector_gui.py'])
        checks.run('studio_gui', [sys.executable, ROOT/'tests'/'test_studio_gui.py'])
    else:
        checks.skip('hub_gui', 'Use --hub-gui with Tkinter and a display')
        checks.skip('worlds_selector_gui', 'Use --hub-gui with Tkinter and a display')
        checks.skip('studio_gui', 'Use --hub-gui with Tkinter and a display')
    if args.desktop:
        desktop = build.with_name(build.name+'-desktop')
        if checks.run('desktop_configure', ['cmake', '-S', ROOT, '-B', desktop, '-G', 'Ninja',
                '-DCMAKE_BUILD_TYPE=', *OFF, '-DELEEVEON_HEADLESS=OFF', '-DELEEVEON_RAYLIB=ON', *flags]):
            checks.run('desktop_compile', ['cmake', '--build', desktop, '--target', 'zevotu', '--parallel', args.jobs])
        else:
            checks.skip('desktop_compile', 'Configuration failed')
    else:
        checks.skip('desktop_configure', 'Use --desktop with Raylib installed')
        checks.skip('desktop_compile', 'Use --desktop with Raylib installed')
    if args.android:
        cmd = [sys.executable, ROOT/'scripts/android.py']
        options = []
        for flag, value in (('--sdk', args.sdk_path), ('--gradle', args.gradle), ('--raylib-source', args.raylib_source)):
            if value:
                options.extend([flag, value])
        if checks.run('android_tools', [*cmd, 'check', *options]):
            checks.run('android_apk_build', [*cmd, 'build', *options])
        else:
            checks.skip('android_apk_build', 'Android tool validation failed')
    else:
        checks.skip('android_tools', 'Use --android to validate toolchain')
        checks.skip('android_apk_build', 'Use --android to build APK')
    checks.skip('windows_gameplay', 'Requires manual Windows gameplay acceptance')
    checks.skip('phone_gameplay', 'Requires USB installation and manual phone acceptance')
    return checks.report()

if __name__ == '__main__':
    sys.exit(main())
