"""Windows shortcuts. Fixed IDs, dedicated Start menu/Desktop folders, no shell interpolation."""
import os
from pathlib import Path
import subprocess
import sys
from scripts import package_app as packages

PS = r'''
$ErrorActionPreference = 'Stop'
$w = New-Object -ComObject WScript.Shell
foreach ($place in @('Programs','Desktop')) {
  $folder = Join-Path ($w.SpecialFolders.Item($place)) 'Eleeveon'
  $link = Join-Path $folder ($env:ELEEVEON_LINK_ID + '.lnk')
  if ($env:ELEEVEON_LINK_ACTION -eq 'remove') {
    if (Test-Path -LiteralPath $link) { Remove-Item -LiteralPath $link -Force }
  } else {
    [void](New-Item -ItemType Directory -Path $folder -Force)
    $s = $w.CreateShortcut($link)
    $s.TargetPath = $env:ELEEVEON_LINK_TARGET
    $s.Arguments = $env:ELEEVEON_LINK_ARGS
    $s.WorkingDirectory = $env:ELEEVEON_LINK_CWD
    $s.Description = $env:ELEEVEON_LINK_NAME
    if ($env:ELEEVEON_LINK_ICON) { $s.IconLocation = $env:ELEEVEON_LINK_ICON }
    $s.Save()
  }
}
'''


def supported(): return sys.platform == 'win32'


def change(app_id, action, target=None, cwd=None, name='', args='', icon=None):
    if not supported(): raise ValueError('Windows shortcuts are supported only on Windows')
    packages.require(isinstance(app_id,str) and packages.ID.fullmatch(app_id) and not app_id.endswith('.previous'), 'Invalid shortcut ID')
    packages.require(action in ('create','remove'), 'Invalid shortcut action')
    if action == 'create':
        packages.require(target is not None and Path(target).is_file() and cwd is not None and Path(cwd).is_dir(), 'Missing shortcut target or directory')
    env = dict(os.environ, ELEEVEON_LINK_ID=app_id, ELEEVEON_LINK_ACTION=action,
               ELEEVEON_LINK_TARGET=str(target or ''), ELEEVEON_LINK_CWD=str(cwd or ''), ELEEVEON_LINK_NAME=name, ELEEVEON_LINK_ARGS=args, ELEEVEON_LINK_ICON=str(icon or ''))
    proc = subprocess.run(['powershell.exe','-NoProfile','-NonInteractive','-Command',PS], env=env, capture_output=True, text=True)
    if proc.returncode: raise OSError('Shortcut operation failed: '+(proc.stderr or proc.stdout).strip())


def product_icon(target, app_id):
    # Never substitute the Python executable or parent brand for a known product.
    products = {'eleeveon.hub':'hub','eleeveon.studio':'studio','eleeveon.worlds':'worlds',
                'eleeveon.engine':'engine','eleeveon.schools':'schools','eleeveon.learn':'learn',
                'eleeveon.zevotu':'zevotu','eleeveon.earth':'earth','eleeveon.rewire':'rewire'}
    product = products.get(app_id)
    if not product: return None
    for base in (target/'eleeveon_ui/assets', Path(__file__).resolve().parents[1]/'eleeveon_ui/assets'):
        icon=base/(product+'-product.ico')
        if icon.is_file(): return icon
    return None


def application(root, app_id):
    target = packages.app_dir(root, app_id)
    m = packages.read(target, verify=True)
    packages.require(m['id']==app_id and (m['platform'],m['architecture'])==packages.host(), 'Incompatible installed application')
    exe = packages.no_links(target, packages.safe_path(m['entrypoint']))
    if m.get('runtime') == 'python':
        pythonw = Path(sys.executable).with_name('pythonw.exe')
        packages.require(pythonw.is_file(), 'Python GUI executable is missing')
        icon=product_icon(target, app_id)
        change(app_id,'create',pythonw.resolve(),target.resolve(),m['name'],subprocess.list2cmdline(['-B',str(exe.resolve())]),icon=icon)
    else:
        packages.require(exe.suffix.lower()=='.exe', 'Windows shortcut requires an executable (.exe) entrypoint')
        change(app_id,'create',exe.resolve(),target.resolve(),m['name'],icon=product_icon(target,app_id))
