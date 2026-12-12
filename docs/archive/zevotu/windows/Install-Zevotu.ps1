param([switch]$NoLaunch)
$ErrorActionPreference = 'Stop'
$source = Split-Path -Parent $MyInvocation.MyCommand.Path
$target = Join-Path $env:LOCALAPPDATA 'Programs\Zevotu'
$exe = Join-Path $source 'zevotu.exe'
if (-not (Test-Path $exe)) { throw "zevotu.exe is missing. Run 'bash make-windows-release.sh' in MSYS2 UCRT64 first." }
if (-not (Test-Path (Join-Path $source 'assets\ui\cover.jpg'))) { throw 'Game assets missing. Extract the full portable package before installing.' }
if (-not (Test-Path $target)) { New-Item -ItemType Directory -Path $target -Force | Out-Null }
$legacy = Join-Path $env:LOCALAPPDATA 'Programs\Labadi'
foreach ($name in @('labadi-audio.cfg','labadi-player.cfg','labadi-cruise-v11.position','labadi-population-v1.save','labadi-v03.save')) {
 $old = Join-Path $legacy $name
 $new = Join-Path $target $name
 if ((Test-Path -LiteralPath $old) -and -not (Test-Path -LiteralPath $new)) { Copy-Item -LiteralPath $old -Destination $new }
}
Copy-Item -LiteralPath $exe -Destination (Join-Path $target 'zevotu.exe') -Force
Copy-Item -LiteralPath (Join-Path $source 'assets') -Destination $target -Recurse -Force
Get-ChildItem -LiteralPath $source -Filter '*.dll' -File | ForEach-Object { Copy-Item -LiteralPath $_.FullName -Destination $target -Force }
$icon = Join-Path $target 'assets\branding\Zevotu.ico'
$ws = New-Object -ComObject WScript.Shell
function Make-Link([string]$path) {
 $shortcut = $ws.CreateShortcut($path)
 $shortcut.TargetPath = Join-Path $target 'zevotu.exe'
 $shortcut.WorkingDirectory = $target
 $shortcut.Description = 'Play Zevotu'
 if (Test-Path $icon) { $shortcut.IconLocation = $icon }
 $shortcut.Save()
}
Make-Link (Join-Path ([Environment]::GetFolderPath('Desktop')) 'Eleeveon Worlds - Zevotu.lnk')
$startMenu = Join-Path $env:APPDATA 'Microsoft\Windows\Start Menu\Programs\Zevotu'
New-Item -ItemType Directory -Force -Path $startMenu | Out-Null
Make-Link (Join-Path $startMenu 'Eleeveon Worlds - Zevotu.lnk')
@'
$folder = Join-Path $env:LOCALAPPDATA 'Programs\Zevotu'
Remove-Item -LiteralPath (Join-Path ([Environment]::GetFolderPath('Desktop')) 'Eleeveon Worlds - Zevotu.lnk') -Force -ErrorAction SilentlyContinue
Remove-Item -LiteralPath (Join-Path $env:APPDATA 'Microsoft\Windows\Start Menu\Programs\Zevotu') -Recurse -Force -ErrorAction SilentlyContinue
Remove-Item -LiteralPath $folder -Recurse -Force -ErrorAction SilentlyContinue
Write-Host 'Zevotu uninstalled.'
'@ | Set-Content -LiteralPath (Join-Path $target 'Uninstall-Zevotu.ps1') -Encoding UTF8
Write-Host "Zevotu installed to $target" -ForegroundColor Green
if (-not $NoLaunch) { Start-Process -FilePath (Join-Path $target 'zevotu.exe') -WorkingDirectory $target }
