"""Shared Windows x64 development setup. No tool downloads for player launches.
Install only after explicit approval; Android SDK Manager handles its own licences.
"""
import argparse
from contextlib import contextmanager
import hashlib
import json
import os
from pathlib import Path, PurePosixPath
import platform
import re
import shutil
import subprocess
import sys
import tempfile
import urllib.request
import zipfile

ROOT = Path(__file__).resolve().parents[1]
PROFILES = ('git', 'windows', 'android')
SDK_PACKAGES = ('platform-tools', 'platforms;android-35', 'build-tools;35.0.0',
                'ndk;27.2.12479018', 'cmake;3.22.1')
SDK_FILES = ('platform-tools/adb.exe', 'platforms/android-35/android.jar',
             'build-tools/35.0.0/aapt.exe', 'build-tools/35.0.0/apksigner.bat',
             'ndk/27.2.12479018/source.properties', 'cmake/3.22.1/bin/cmake.exe',
             'cmake/3.22.1/bin/ninja.exe')
GRADLE = ('https://services.gradle.org/distributions/gradle-8.9-bin.zip',
          'd725d707bfabd4dfdc958c624003b3c80accc03f7037b5122c4b1d0ef15cecab')
ANDROID = ('https://dl.google.com/android/repository/commandlinetools-win-15859902_latest.zip',
           '90ae805d20434428bffcb699c290860f19bb5f66a67e6b330067e3de801fb04a')
MSYS_URL = 'https://github.com/msys2/msys2-installer/releases/download/2026-11-20/msys2-x86_64-20261120.exe'
NATIVE_FILES = ('gcc.exe', 'g++.exe', 'cmake.exe', 'ninja.exe', 'objdump.exe')


def state_dir():
    return Path(os.environ.get('LOCALAPPDATA', Path.home()/'.local/share'))/'Eleeveon'


def managed_root():
    override = os.environ.get('ELEEVEON_DEV_TOOLS')
    if override: return Path(override).expanduser().resolve()
    path = state_dir()/'development-tools.json'
    if path.exists():
        data = json.loads(path.read_text(encoding='utf-8'))
        root = Path(data['root'])
        if not root.is_absolute(): raise ValueError('Invalid development tools location')
        return root
    return state_dir()/'DevelopmentTools'


def configure(root):
    root = Path(root).expanduser().resolve()
    root.mkdir(parents=True, exist_ok=True)
    state_dir().mkdir(parents=True, exist_ok=True)
    with tempfile.NamedTemporaryFile(dir=state_dir(), mode='w', encoding='utf-8', delete=False) as f:
        temp = Path(f.name); json.dump({'root': str(root)}, f)
    try: os.replace(temp, state_dir()/'development-tools.json')
    finally: temp.unlink(missing_ok=True)
    return root


def _dirs(path):
    try: return sorted((p for p in Path(path).iterdir() if p.is_dir()), reverse=True)
    except OSError: return []


def _first(candidates, files):
    for p in candidates:
        if p and all((Path(p)/f).is_file() for f in files): return Path(p).resolve()
    return None


def _jdk(candidates):
    for p in candidates:
        if not p: continue
        p = Path(p)
        try:
            if ((p/'bin/javac.exe').is_file() and (p/'bin/java.exe').is_file()
                    and re.search(r'^JAVA_VERSION="17(?:[.\"]|$)', (p/'release').read_text(encoding='utf-8'), re.M)):
                return p.resolve()
        except OSError: pass
    return None


def detect(root=None, env=None):
    root = Path(root or managed_root()); env = os.environ if env is None else env
    native = _first([env.get('ELEEVEON_UCRT64_BIN'), root/'msys64/ucrt64/bin',
                     r'D:\msys64\ucrt64\bin', r'C:\msys64\ucrt64\bin'], NATIVE_FILES)
    git = _first([root/'git/cmd', Path(env.get('ProgramFiles', r'C:\Program Files'))/'Git/cmd',
                  Path(env.get('LOCALAPPDATA', state_dir().parent))/'Programs/Git/cmd',
                  native.parents[1]/'usr/bin' if native else None,
                  r'D:\msys64\usr\bin', r'C:\msys64\usr\bin'], ['git.exe'])
    if not git:
        found = shutil.which('git.exe', path=env.get('PATH',''))
        if found: git = Path(found).resolve().parent
    java = _jdk([env.get('JAVA_HOME'), *_dirs(root/'java'), *_dirs(Path(r'D:\Android\Java')),
                 *_dirs(Path(env.get('ProgramFiles', r'C:\Program Files'))/'Eclipse Adoptium')])
    gradle = _first([root/'gradle/gradle-8.9/bin', Path(r'D:\Android\Gradle\gradle-8.9\bin'),
                     Path(env['GRADLE_HOME'])/'bin' if env.get('GRADLE_HOME') else None], ['gradle.bat'])
    sdk = _first([env.get('ANDROID_HOME'), env.get('ANDROID_SDK_ROOT'), root/'android-sdk',
                  Path(r'D:\Android\Sdk'), Path(env.get('LOCALAPPDATA', state_dir().parent))/'Android/Sdk'], SDK_FILES)
    return {'git':git,'native':native,'java':java,'gradle':gradle,'sdk':sdk}


def missing(profile, tools):
    required = {'git':('git',), 'windows':('native','git'), 'android':('git','java','gradle','sdk')}[profile]
    return [name for name in required if not tools[name]]


def environment(profile, root=None, base=None):
    root = Path(root or managed_root()); env = dict(os.environ if base is None else base)
    t = detect(root, env); absent = missing(profile,t)
    if absent: raise ValueError('Missing development tools: '+', '.join(absent)+'. Open Hub > Development tools.')
    paths = []
    if profile == 'windows':
        paths += [t['native'], t['native'].parents[1]/'usr/bin']
        env.update(CC=str(t['native']/'gcc.exe'), CXX=str(t['native']/'g++.exe'))
    if profile == 'android':
        paths += [t['java']/'bin', t['gradle'], t['sdk']/'platform-tools']
        env.update(JAVA_HOME=str(t['java']), ANDROID_HOME=str(t['sdk']), ANDROID_SDK_ROOT=str(t['sdk']))
        env.setdefault('GRADLE_USER_HOME', str(t['sdk'].parent/'gradle-cache' if (t['sdk'].parent/'gradle-cache').is_dir() else root/'gradle-cache'))
        env.setdefault('ANDROID_USER_HOME', str(t['sdk'].parent/'user' if (t['sdk'].parent/'user').is_dir() else root/'android-user'))
    paths.append(t['git'])
    env['PATH'] = os.pathsep.join([*(str(p) for p in paths),env.get('PATH','')])
    return env


def _open(url):
    if not url.startswith('https://'): raise ValueError('Only HTTPS vendor downloads are supported')
    response = urllib.request.urlopen(urllib.request.Request(url,headers={'User-Agent':'Eleeveon-DevelopmentTools/0.1'}),timeout=90)
    if not response.geturl().startswith('https://'):
        response.close(); raise ValueError('Insecure download redirect')
    return response


def metadata(url):
    with _open(url) as response: return json.loads(response.read(4*1024*1024))


def download(url, digest, dest, log=print):
    if not re.fullmatch(r'[0-9a-fA-F]{64}', digest): raise ValueError('Missing vendor SHA-256')
    dest = Path(dest); h=hashlib.sha256(); total=0; tick=0
    log('Downloading '+dest.name+' (verified before use)')
    with _open(url) as response, dest.open('wb') as out:
        size=int(response.headers.get('Content-Length') or 0)
        while True:
            block=response.read(1024*1024)
            if not block: break
            out.write(block); h.update(block); total+=len(block)
            if total-tick>=8*1024*1024:
                log(f'{total//1048576} MiB' + (f' / {size//1048576} MiB' if size else '')); tick=total
    if h.hexdigest().lower()!=digest.lower():
        dest.unlink(missing_ok=True); raise ValueError('Download checksum mismatch: '+dest.name)
    return dest


def extract_zip(archive, target):
    """Reject traversal, alternate streams, symlinks and Windows aliases before extraction."""
    with zipfile.ZipFile(archive) as z:
        seen=set()
        for item in z.infolist():
            raw=item.filename; rel=PurePosixPath(raw)
            if ('\\' in raw or rel.is_absolute() or not rel.parts or
                any(p in ('.','..') or ':' in p or p.rstrip(' .')!=p or re.match(r'^(CON|PRN|AUX|NUL|COM[1-9]|LPT[1-9])(?:\.|$)',p,re.I) for p in rel.parts)
                or (item.external_attr>>16)&0o170000==0o120000):
                raise ValueError('Unsafe archive entry: '+raw)
            key=str(rel).casefold()
            if key in seen: raise ValueError('Duplicate archive entry: '+raw)
            seen.add(key)
        z.extractall(target)


def run(args, env=None):
    print('Running '+str(args[0]),flush=True)
    subprocess.run([str(v) for v in args], env=env, check=True)


def _install_zip(root, dest, url, digest, expected, subdir=None):
    if dest.exists(): raise ValueError(f'Incomplete managed tool at {dest}. Move it aside before retrying; existing files were not removed.')
    dest.parent.mkdir(parents=True,exist_ok=True)
    with tempfile.TemporaryDirectory(dir=root) as tmp:
        tmp=Path(tmp); archive=download(url,digest,tmp/'package.zip'); stage=tmp/'stage'; stage.mkdir()
        extract_zip(archive,stage)
        source=stage/subdir if subdir else stage
        if not all((source/p).is_file() for p in expected): raise ValueError('Downloaded archive does not contain the expected tool')
        os.replace(source,dest)


def install_git(root):
    release=metadata('https://api.github.com/repos/git-for-windows/git/releases/latest')
    asset=next((a for a in release['assets'] if re.fullmatch(r'PortableGit-[\d.]+-64-bit\.7z\.exe',a['name'])),None)
    if not asset or not str(asset.get('digest','')).startswith('sha256:'): raise ValueError('Git release has no verifiable portable Windows x64 asset')
    url=asset['browser_download_url']
    if not url.startswith('https://github.com/git-for-windows/git/releases/download/'): raise ValueError('Unexpected Git download location')
    dest=root/'git'
    if dest.exists(): raise ValueError('Incomplete managed Git folder; move it aside before retrying')
    with tempfile.TemporaryDirectory(dir=root) as temp:
        temp=Path(temp); exe=download(url,asset['digest'][7:],temp/'git.exe'); stage=temp/'git'
        run([exe,'-y','-gm2','-InstallPath='+str(stage).replace('\\','\\\\')])
        if not (stage/'cmd/git.exe').is_file(): raise ValueError('Portable Git installation failed verification')
        run([stage/'cmd/git.exe','--version']); os.replace(stage,dest)


def install_native(root):
    dest=root/'msys64'; bash=dest/'usr/bin/bash.exe'
    if ' ' in str(dest): raise ValueError('MSYS2 requires a path without spaces. Choose a different development tools location.')
    if not bash.is_file():
        if dest.exists(): raise ValueError('Incomplete MSYS2 installation; move it aside before retrying')
        with _open(MSYS_URL+'.sha256') as response: digest=response.read(4096).decode('ascii').split()[0]
        with tempfile.TemporaryDirectory(dir=root) as temp:
            exe=download(MSYS_URL,digest,Path(temp)/'msys2.exe')
            run([exe,'in','--confirm-command','--accept-messages','--root',dest.as_posix()])
    env=os.environ.copy(); env.update(MSYSTEM='UCRT64', CHERE_INVOKING='1', MSYS2_PATH_TYPE='strict')
    # MSYS2 core upgrades can close the running shell. A retry is intentional.
    for attempt in range(3):
        try: run([bash,'-lc','pacman -Syu --noconfirm'],env); break
        except subprocess.CalledProcessError:
            if attempt==2: raise
    run([bash,'-lc','pacman -Syu --noconfirm'],env)
    run([bash,'-lc','pacman -S --needed --noconfirm mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja mingw-w64-ucrt-x86_64-raylib git'],env)


def install_java(root):
    rows=metadata('https://api.adoptium.net/v3/assets/latest/17/hotspot?architecture=x64&image_type=jdk&os=windows&vendor=eclipse')
    package=next((r['binary']['package'] for r in rows if r['binary']['package']['name'].endswith('.zip')),None)
    if not package or not package['link'].startswith('https://github.com/adoptium/temurin17-binaries/releases/download/'): raise ValueError('No verified Temurin 17 archive found')
    folder=root/'java'; folder.mkdir(exist_ok=True)
    dest=folder/'temurin-17'
    if dest.exists(): raise ValueError('Incomplete managed Java folder; move it aside before retrying')
    with tempfile.TemporaryDirectory(dir=root) as tmp:
        tmp=Path(tmp); z=download(package['link'],package['checksum'],tmp/'jdk.zip'); stage=tmp/'stage'; stage.mkdir(); extract_zip(z,stage)
        jdk=_jdk(_dirs(stage))
        if not jdk: raise ValueError('JDK 17 verification failed')
        run([jdk/'bin/java.exe','-version']); os.replace(jdk,dest)


def install_android(root):
    sdk=root/'android-sdk'; manager=sdk/'cmdline-tools/latest/bin/sdkmanager.bat'
    print('Android SDK terms: https://developer.android.com/studio#terms-and-conditions',flush=True)
    if input('Review the Android SDK terms. Proceed with the SDK download/setup? [y/N] ').strip().lower()!='y': raise ValueError('Android SDK setup declined')
    sdk.mkdir(exist_ok=True)
    if not manager.is_file(): _install_zip(root,sdk/'cmdline-tools/latest',*ANDROID,['bin/sdkmanager.bat'],'cmdline-tools')
    t=detect(root); env=os.environ.copy(); env.update(JAVA_HOME=str(t['java']),ANDROID_HOME=str(sdk),ANDROID_SDK_ROOT=str(sdk),ANDROID_USER_HOME=str(root/'android-user'))
    env['PATH']=str(t['java']/'bin')+os.pathsep+env.get('PATH','')
    # No auto-accept: the official manager presents only requested package licences.
    run([manager,'--sdk_root='+str(sdk),*SDK_PACKAGES],env)


@contextmanager
def install_lock(root):
    import msvcrt
    with (root/'.setup.lock').open('a+b') as f:
        if f.tell()==0: f.write(b'0'); f.flush()
        f.seek(0)
        try: msvcrt.locking(f.fileno(),msvcrt.LK_NBLCK,1)
        except OSError as e: raise ValueError('Another Eleeveon development setup is running') from e
        try: yield
        finally: f.seek(0); msvcrt.locking(f.fileno(),msvcrt.LK_UNLCK,1)


def install(profile, root):
    if os.name!='nt' or platform.machine().lower() not in ('amd64','x86_64'): raise ValueError('Automatic development tool installation currently supports Windows x64 only')
    root=Path(root); root.mkdir(parents=True,exist_ok=True)
    with install_lock(root):
        if not missing(profile,detect(root)): return environment(profile,root)
        minimum={'git':1,'windows':8,'android':15}[profile]*1024**3
        if shutil.disk_usage(root).free<minimum: raise ValueError('Not enough free storage for setup. Choose a larger development tools location in Hub.')
        if profile=='windows' and not detect(root)['native']: install_native(root)
        if not detect(root)['git']: install_git(root)
        if profile=='android':
            if not detect(root)['java']: install_java(root)
            if not detect(root)['gradle']: _install_zip(root,root/'gradle/gradle-8.9',*GRADLE,['bin/gradle.bat'],'gradle-8.9')
            if not detect(root)['sdk']: install_android(root)
        env=environment(profile,root)
        t=detect(root); run([t['git']/'git.exe','--version'],env)
        if profile=='windows':
            for exe in ('g++.exe','cmake.exe','ninja.exe'): run([t['native']/exe,'--version'],env)
        if profile=='android':
            run([t['java']/'bin/java.exe','-version'],env); run([t['gradle']/'gradle.bat','--version'],env); run([t['sdk']/'platform-tools/adb.exe','version'],env)
        return env


def find_sdk(preferred=None):
    candidates=[preferred,os.environ.get('ELEEVEON_ENGINE_SDK'),ROOT/'out/engine-sdk',
                state_dir()/'Applications/eleeveon.engine',managed_root()/'engine-sdk']
    # The current SDK exports a CMake package. Do not treat any arbitrary folder as an SDK.
    for p in candidates:
        if p and any((Path(p)/d/'cmake/EleeveonEngine/EleeveonEngineConfig.cmake').is_file() for d in ('lib','lib64')): return Path(p).resolve()
    return None


def setup_console(profile):
    """Called only from a GUI after user confirmation. Child owns interactive prompts."""
    exe=Path(sys.executable)
    if exe.name.lower()=='pythonw.exe': exe=exe.with_name('python.exe')
    return subprocess.call([str(exe),'-B',str(Path(__file__).resolve()),'install',profile,'--pause'],creationflags=getattr(subprocess,'CREATE_NEW_CONSOLE',0))


def main(argv=None):
    parser=argparse.ArgumentParser(description=__doc__); parser.add_argument('--root',type=Path)
    sub=parser.add_subparsers(dest='action',required=True)
    sub.add_parser('status'); sub.add_parser('configure').add_argument('directory',type=Path)
    p=sub.add_parser('install'); p.add_argument('profile',choices=PROFILES); p.add_argument('--pause',action='store_true')
    p=sub.add_parser('run'); p.add_argument('profile',choices=PROFILES); p.add_argument('command',nargs=argparse.REMAINDER)
    args=parser.parse_args(argv); result=0
    try:
        root=args.root or managed_root()
        if args.action=='configure': print('Development tools location:',configure(args.directory))
        elif args.action=='status':
            print('Managed location:',root)
            for k,v in detect(root).items(): print(f'{k}: {v or "not found"}')
        elif args.action=='install':
            print(f'Profile: {args.profile}\nManaged location: {root}\nVendor downloads may be several GB. Third-party terms apply. Existing usable installations are reused.')
            if input('Install missing development tools? [y/N] ').strip().lower()!='y': raise ValueError('Setup cancelled')
            install(args.profile,root); print('Development tools ready.')
        else:
            command=args.command
            if command and command[0]=='--': command=command[1:]
            if not command: raise ValueError('Specify a command after the profile')
            result=subprocess.call(command,env=environment(args.profile,root))
    except (OSError,ValueError,KeyError,subprocess.CalledProcessError,zipfile.BadZipFile) as exc:
        print('Development setup:',exc,file=sys.stderr); result=1
    except (KeyboardInterrupt, EOFError): result=130
    if getattr(args,'pause',False):
        try: input('Press Enter to close setup...')
        except (EOFError,KeyboardInterrupt): pass
    return result

if __name__=='__main__': sys.exit(main())
