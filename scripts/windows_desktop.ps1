# Shared desktop dependency bootstrap. No administrator, PATH or file association changes.
param([string]$Mode)
$ErrorActionPreference = 'Stop'
$env:Path = "$env:SystemRoot\System32\WindowsPowerShell\v1.0;$env:SystemRoot\System32;$env:SystemRoot;$env:Path"
$forward = @($args)
$root = Split-Path -Parent $PSScriptRoot
Set-Location -LiteralPath $root
$version = '3.14.10'
$hash = '92480239264744fe0386a1bd8275786fefa126e3129e56a68e22b52c73329965'
$filename = "python-$version-amd64.exe"
$installDir = Join-Path $env:LOCALAPPDATA 'Eleeveon\Runtime\Python314'
$probe = 'import sys, tkinter; assert sys.version_info >= (3, 9); t=tkinter.Tk(); t.withdraw(); t.update(); t.destroy(); print(sys.executable)'
function Test-Runtime([string]$exe) {
    if (!(Test-Path -LiteralPath $exe -PathType Leaf)) { return $null }
    if (!(Test-Path -LiteralPath (Join-Path (Split-Path -Parent $exe) 'pythonw.exe') -PathType Leaf)) { return $null }
    try {
        $result = & $exe -I -c $probe 2>$null
        if ($LASTEXITCODE -eq 0 -and $result) { return [string]($result | Select-Object -Last 1) }
    } catch { return $null }
    return $null
}
$needsImages = $Mode -in @('hub','studio','install-hub','install-studio')
function Test-Images([string]$exe) {
    # Single quotes within the Python expression survive Windows PowerShell 5.1 native argument parsing.
    try { & $exe -I -c "from PIL import Image; Image.new('RGB', (1,1)).load()" 2>$null | Out-Null; return ($LASTEXITCODE -eq 0) } catch { return $false }
}
function Ensure-Images([string]$exe) {
    if (!$needsImages -or (Test-Images $exe)) { return }
    # Install only into the private Eleeveon CPython; never modify a registered user interpreter.
    if ($exe -ne (Join-Path $installDir 'python.exe')) { throw 'Image runtime requires Eleeveon private Python.' }
    & $exe -I -m pip --version 2>$null | Out-Null
    if ($LASTEXITCODE -ne 0) { & $exe -I -m ensurepip; if ($LASTEXITCODE -ne 0) { throw 'Could not initialize private pip.' } }
    $req = Join-Path ([IO.Path]::GetTempPath()) ('eleeveon-images-'+[guid]::NewGuid().ToString('N')+'.txt')
    try {
        Set-Content -LiteralPath $req -Encoding ASCII -Value 'Pillow==12.3.0 --hash=sha256:fdafc9cce40277e0f7a0feabce0ee50dd2fa1800f3b38015e51296b5e814048d'
        $local = Join-Path $root 'packaging\windows\runtime'
        $wheel = Join-Path $local 'pillow-12.3.0-cp314-cp314-win_amd64.whl'
        $origin = @('--index-url','https://pypi.org/simple')
        if (Test-Path -LiteralPath $wheel -PathType Leaf) { $origin = @('--no-index','--find-links',$local) }
        Write-Host 'Installing the shared Studio image decoder (one-time setup)...'
        & $exe -I -m pip --isolated install --disable-pip-version-check --no-deps --only-binary=:all: --require-hashes @origin -r $req
        $pipExit = $LASTEXITCODE
        if ($pipExit -ne 0) { throw "Studio image decoder installation failed (pip exit $pipExit)." }
        if (!(Test-Images $exe)) {
            Write-Host 'Pillow installation completed, but the import check failed. Diagnostic output:'
            & $exe -I -c "from PIL import Image; Image.new('RGB', (1,1)).load(); print(Image.__version__)" | Out-Host
            throw 'Studio image decoder verification failed.'
        }
    } finally { Remove-Item -LiteralPath $req -Force -ErrorAction SilentlyContinue }
}
function Get-Runtime {
    $privateExe = Join-Path $installDir 'python.exe'
    $usable = Test-Runtime $privateExe
    if ($usable) { Ensure-Images $usable | Out-Host; return $usable }
    # Reuse a working registered CPython installation without invoking Windows Store aliases.
    foreach ($base in @('HKCU:\Software\Python\PythonCore','HKLM:\Software\Python\PythonCore')) {
        if (!(Test-Path $base)) { continue }
        foreach ($key in @(Get-ChildItem $base | Sort-Object PSChildName -Descending)) {
            $sub = Join-Path $key.PSPath 'InstallPath'
            if (!(Test-Path $sub)) { continue }
            $dir = (Get-Item $sub).GetValue('')
            if ($dir) { $usable = Test-Runtime (Join-Path $dir 'python.exe'); if ($usable -and (!$needsImages -or (Test-Images $usable))) { return $usable } }
        }
    }
    if ($Mode -eq 'uninstall-hub') { throw 'No usable Python/Tk runtime found. Reinstall Hub before removing it.' }
    if ($env:PROCESSOR_ARCHITECTURE -ne 'AMD64' -and $env:PROCESSOR_ARCHITEW6432 -ne 'AMD64') { throw 'Automatic runtime installation currently supports Windows x64 only.' }
    $offline = Join-Path $root "packaging\windows\runtime\$filename"
    $temp = Join-Path ([IO.Path]::GetTempPath()) ('eleeveon-runtime-' + [guid]::NewGuid().ToString('N'))
    New-Item -ItemType Directory -Path $temp | Out-Null
    try {
        $installer = Join-Path $temp $filename
        if (Test-Path -LiteralPath $offline -PathType Leaf) { Copy-Item -LiteralPath $offline -Destination $installer }
        else {
            Write-Host 'Downloading the shared Python/Tk runtime (one-time setup)...'
            [Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12
            Invoke-WebRequest -UseBasicParsing -Uri "https://www.python.org/ftp/python/$version/$filename" -OutFile $installer
        }
        if ((Get-FileHash -Algorithm SHA256 -LiteralPath $installer).Hash -ne $hash) { throw 'Runtime checksum mismatch; installer not executed.' }
        if ((Get-AuthenticodeSignature -FilePath $installer).Status -ne 'Valid') { throw 'Runtime signature could not be verified; installer not executed.' }
        Write-Host 'Installing Python and Tcl/Tk for the current user...'
        $options = @('/quiet','InstallAllUsers=0',('TargetDir="'+$installDir+'"'),'Include_tcltk=1','Include_launcher=0','Include_test=0','Include_pip=1','Include_doc=0','Include_dev=0','PrependPath=0','AssociateFiles=0','Shortcuts=0')
        $process = Start-Process -FilePath $installer -ArgumentList $options -Wait -PassThru
        if ($process.ExitCode -notin @(0,3010)) { throw "Runtime installer failed: $($process.ExitCode)" }
        $usable = Test-Runtime $privateExe
        if (!$usable) { throw 'Python/Tk installation could not be verified; check Windows installer logs.' }
        Ensure-Images $usable | Out-Host
        return $usable
    } finally { Remove-Item -LiteralPath $temp -Recurse -Force -ErrorAction SilentlyContinue }
}
try {
    if ($Mode -notin @('hub','worlds','studio','install-hub','uninstall-hub','install-studio')) { throw 'Unknown desktop command' }
    $python = Get-Runtime
    switch ($Mode) {
        'hub' { & $python -B -m hub @forward gui }
        'worlds' { & $python -B -m applications.worlds.selector @forward }
        'studio' { & $python -B -m studio @forward }
        'install-hub' { & $python -B scripts/install_hub.py install @forward }
        'uninstall-hub' { & $python -B scripts/install_hub.py uninstall --yes }
        'install-studio' { & $python -B scripts/install_studio.py @forward }
    }
    exit $LASTEXITCODE
} catch { Write-Host "Eleeveon setup: $_" -ForegroundColor Red; exit 1 }
