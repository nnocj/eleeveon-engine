#!/usr/bin/env python3
"""Zevotu debug build and USB deployment. No uninstall, data clear or emulator."""
import argparse
import hashlib
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile
import zipfile

ROOT = Path(__file__).resolve().parents[1]
PROJECT = ROOT / 'packaging/android'
OUTPUT = ROOT / 'release/Android/Zevotu-debug.apk'
BUILT = PROJECT / 'app/build/outputs/apk/debug/app-debug.apk'
PACKAGE = 'com.eleeveon.worlds.zevotu'
ACTIVITY = PACKAGE + '/.ZevotuActivity'
ABI = 'arm64-v8a'
MIN_API = 26

class Failure(Exception):
    pass


def sdk_path(explicit=None):
    candidates = [explicit, os.environ.get('ANDROID_HOME'), os.environ.get('ANDROID_SDK_ROOT')]
    if os.environ.get('LOCALAPPDATA'):
        candidates.append(str(Path(os.environ['LOCALAPPDATA']) / 'Android/Sdk'))
    candidates += [str(Path.home() / 'Android/Sdk'), str(Path.home() / 'Library/Android/sdk')]
    configured = next((v for v in candidates[:3] if v), None)
    value = configured or next((v for v in candidates[3:] if Path(v).expanduser().is_dir()), None)
    if not value or not Path(value).expanduser().is_dir():
        raise Failure('Android SDK not found. Set ANDROID_HOME or pass --sdk PATH. See packaging/android/README.md.')
    return Path(value).expanduser().resolve()


def tool(sdk, relative):
    path = sdk / (relative + ('.bat' if relative.endswith('apksigner') else '.exe') if os.name == 'nt' else relative)
    if not path.is_file():
        raise Failure(f'Missing SDK tool: {path}')
    return str(path)


def run(args, *, capture=True, env=None, cwd=None):
    args = [str(a) for a in args]
    p = subprocess.run(args, cwd=cwd, env=env, text=True, errors='replace',
                       stdout=subprocess.PIPE if capture else None,
                       stderr=subprocess.STDOUT if capture else None, check=False)
    output = p.stdout or ''
    if p.returncode:
        raise Failure(f'Command failed ({p.returncode}): {args[0]} {" ".join(args[1:])}\n{output.strip()}')
    return output.strip()


def check_build_tools(sdk, gradle_override=None):
    required = ['platforms/android-35/android.jar', 'ndk/27.2.12479018/source.properties',
                'cmake/3.22.1/bin', 'build-tools/35.0.0']
    missing = [p for p in required if not (sdk / p).exists()]
    if missing:
        raise Failure('Missing SDK components: ' + ', '.join(missing) + '\nInstall them using SDK Manager; see README.')
    tool(sdk, 'cmake/3.22.1/bin/cmake')
    tool(sdk, 'cmake/3.22.1/bin/ninja')
    tool(sdk, 'build-tools/35.0.0/aapt')
    tool(sdk, 'build-tools/35.0.0/apksigner')
    java_home = os.environ.get('JAVA_HOME')
    java = (str(Path(java_home) / 'bin' / ('java.exe' if os.name == 'nt' else 'java'))
            if java_home else shutil.which('java'))
    if not java or not re.search(r'version "17(?:[.\"]|$)', run([java, '-version'])):
        raise Failure('JDK 17 is required by this pinned build. Set JAVA_HOME to JDK 17.')
    if not shutil.which('git'):
        raise Failure('Git is required for the first Raylib fetch.')
    gradle = gradle_override or shutil.which('gradle') or shutil.which('gradle.bat')
    wrapper = PROJECT / ('gradlew.bat' if os.name == 'nt' else 'gradlew')
    if not gradle_override and wrapper.is_file():
        gradle = str(wrapper)
    if not gradle:
        raise Failure('Gradle 8.9 not found. Install it or pass --gradle PATH.')
    env = os.environ.copy()
    env.update(ANDROID_HOME=str(sdk), ANDROID_SDK_ROOT=str(sdk))
    # local.properties can override ANDROID_HOME. Do not silently rewrite it.
    props = PROJECT / 'local.properties'
    if props.exists():
        for line in props.read_text(encoding='utf-8').splitlines():
            if line.lstrip().startswith('sdk.dir='):
                value = line.split('=', 1)[1].replace('\\:', ':').replace('\\\\', '\\').replace('\\ ', ' ')
                if Path(value).resolve() != sdk:
                    raise Failure(f'{props} points at another SDK. Correct sdk.dir or use that SDK.')
    version = run([gradle, '--version'], env=env, cwd=PROJECT)
    if not re.search(r'^Gradle 8\.9\s*$', version, re.M):
        raise Failure('Expected Gradle 8.9. Select the pinned version with --gradle.')
    return gradle, env


def verify_archive(apk):
    if not apk.is_file():
        raise Failure(f'APK missing: {apk}')
    with zipfile.ZipFile(apk) as z:
        names = set(z.namelist())
        needed = {'AndroidManifest.xml', f'lib/{ABI}/libeleeveon-worlds.so', 'assets/eleeveon-assets.manifest'}
        if needed - names:
            raise Failure('APK missing required entries: ' + ', '.join(sorted(needed - names)))
        if z.testzip() is not None:
            raise Failure('APK ZIP CRC verification failed')
        raw = z.read('assets/eleeveon-assets.manifest')
        if b'\r' in raw or not raw.endswith(b'\n'):
            raise Failure('APK asset inventory must use canonical LF line endings; rebuild staged assets.')
        try:
            lines = raw.decode('utf-8').split('\n')[:-1]
        except UnicodeDecodeError as e:
            raise Failure('APK asset inventory is not valid UTF-8') from e
        if not lines or lines[0] != 'ELEEVEON-ASSETS-1' or len(lines) < 2:
            raise Failure('APK asset inventory is missing or invalid')
        seen = set()
        for line in lines[1:]:
            fields = line.split('\t')
            if len(fields) != 3:
                raise Failure('Malformed asset inventory entry')
            digest, size, path = fields
            member = 'assets/' + path
            if (not re.fullmatch(r'[0-9a-fA-F]{64}', digest) or not size.isdecimal() or member not in names
                    or member in seen or path.startswith('/') or '\\' in path or '..' in path.split('/')):
                raise Failure(f'Invalid or missing asset: {path}')
            if z.getinfo(member).file_size != int(size):
                raise Failure(f'Asset size mismatch: {path}')
            h = hashlib.sha256()
            with z.open(member) as stream:
                for block in iter(lambda: stream.read(1024 * 1024), b''):
                    h.update(block)
            if h.hexdigest() != digest.lower():
                raise Failure(f'Asset hash mismatch: {path}')
            seen.add(member)
        return len(seen)


def verify_apk(sdk, apk):
    count = verify_archive(apk)
    badging = run([tool(sdk, 'build-tools/35.0.0/aapt'), 'dump', 'badging', apk])
    if f"package: name='{PACKAGE}'" not in badging or f"sdkVersion:'{MIN_API}'" not in badging or f"'{ABI}'" not in badging:
        raise Failure('APK package ID, minimum SDK or ABI does not match the Zevotu preview.')
    run([tool(sdk, 'build-tools/35.0.0/apksigner'), 'verify', '--verbose', apk])
    print(f'APK structure, {count} asset hashes, package metadata and signature verified.')


def sha256(path):
    h = hashlib.sha256()
    with path.open('rb') as f:
        for block in iter(lambda: f.read(1024 * 1024), b''):
            h.update(block)
    return h.hexdigest()


def build(sdk, args):
    gradle, env = check_build_tools(sdk, args.gradle)
    command = [gradle, ':app:assembleDebug', '--no-daemon', '--max-workers=1', '--console=plain']
    if args.raylib_source:
        source = Path(args.raylib_source).resolve()
        if not (source / 'CMakeLists.txt').is_file():
            raise Failure('Invalid local Raylib source path.')
        command.append('-PraylibSource=' + str(source))
    run(command, cwd=PROJECT, env=env, capture=False)
    verify_apk(sdk, BUILT)
    OUTPUT.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.NamedTemporaryFile(dir=OUTPUT.parent, delete=False) as f:
        tmp = Path(f.name)
    try:
        shutil.copyfile(BUILT, tmp)
        os.replace(tmp, OUTPUT)
    finally:
        if tmp.exists():
            tmp.unlink()
    digest = sha256(OUTPUT)
    OUTPUT.with_suffix('.apk.sha256').write_text(f'{digest}  {OUTPUT.name}\n', encoding='ascii')
    print(f'Built: {OUTPUT}\nSHA-256: {digest}')
    return OUTPUT


def usb_device(adb, serial=None):
    listing = run([adb, 'devices', '-l'])
    # -d selects one USB hardware device, not an emulator or Wi-Fi connection.
    # Pin the selected serial for all subsequent operations.
    if serial:
        if not re.fullmatch(r'[A-Za-z0-9_.:-]+', serial):
            raise Failure('Invalid device serial.')
        selected = serial
        row = next((l.split() for l in listing.splitlines() if l.split() and l.split()[0] == serial), [])
        if not row or len(row) < 2 or row[1] != 'device':
            raise Failure('Selected device is not authorized/online.\n' + listing)
    else:
        try:
            selected = run([adb, '-d', 'get-serialno'])
        except Failure as e:
            raise Failure('Connect one USB phone, unlock it and authorize USB debugging. Use --serial for an explicit device.\n' + listing) from e
        if not selected or selected == 'unknown':
            raise Failure('No USB phone selected.\n' + listing)
    prefix = [adb, '-s', selected]
    if run(prefix + ['get-state']) != 'device':
        raise Failure('Phone is not ready.\n' + listing)
    api = run(prefix + ['shell', 'getprop', 'ro.build.version.sdk'])
    abis = run(prefix + ['shell', 'getprop', 'ro.product.cpu.abilist']).split(',')
    if not api.isdecimal() or int(api) < MIN_API:
        raise Failure(f'Android API {MIN_API} or newer required; reported {api!r}.')
    if ABI not in abis:
        raise Failure(f'Phone must support {ABI}; reported {abis}.')
    print(f'Device {selected}: Android API {api}, ABI {ABI} supported.')
    return prefix


def install(prefix, apk):
    output = run(prefix + ['install', '-r', str(apk)])
    if not re.search(r'^Success\s*$', output, re.M):
        raise Failure('ADB did not confirm installation:\n' + output)
    print('Installed (existing app data retained by update).')


def launch(prefix):
    output = run(prefix + ['shell', 'am', 'start', '-W', '-n', ACTIVITY])
    if not re.search(r'^Status:\s*ok\s*$', output, re.M | re.I) or re.search(r'^Error', output, re.M | re.I):
        raise Failure('Activity launch not confirmed:\n' + output)
    print(output + '\nActivity start confirmed; gameplay and stability still require device testing.')


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('action', choices=['check', 'build', 'devices', 'install', 'launch', 'deploy', 'logs'])
    parser.add_argument('--sdk')
    parser.add_argument('--gradle')
    parser.add_argument('--raylib-source')
    parser.add_argument('--serial', help='Explicit ADB device serial; default selects one USB device')
    parser.add_argument('--apk', type=Path, help='APK to install; default is release/Android/Zevotu-debug.apk')
    args = parser.parse_args(argv)
    try:
        sdk = sdk_path(args.sdk)
        if args.action == 'check':
            check_build_tools(sdk, args.gradle)
            tool(sdk, 'platform-tools/adb')
            print('Pinned build tools and ADB found. No APK build performed.')
            return 0
        if args.action == 'build':
            build(sdk, args)
            return 0
        adb = tool(sdk, 'platform-tools/adb')
        if args.action == 'devices':
            print(run([adb, 'devices', '-l']))
            return 0
        prefix = usb_device(adb, args.serial)
        if args.action == 'deploy':
            apk = build(sdk, args)
            install(prefix, apk)
            launch(prefix)
        elif args.action == 'install':
            apk = (args.apk or OUTPUT).resolve()
            verify_apk(sdk, apk)
            install(prefix, apk)
        elif args.action == 'launch':
            launch(prefix)
        elif args.action == 'logs':
            run(prefix + ['logcat', '-v', 'threadtime', 'EleeveonWorlds:V', 'raylib:V', 'AndroidRuntime:E', 'DEBUG:E', 'libc:E', '*:S'], capture=False)
        return 0
    except (Failure, OSError, ValueError, zipfile.BadZipFile) as e:
        print(f'ERROR: {e}', file=sys.stderr)
        return 1
    except KeyboardInterrupt:
        return 130

if __name__ == '__main__':
    sys.exit(main())
