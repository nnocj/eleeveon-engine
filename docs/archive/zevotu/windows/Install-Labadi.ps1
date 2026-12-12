param([switch]$NoLaunch)
$ErrorActionPreference = 'Stop'
$source = Split-Path -Parent $MyInvocation.MyCommand.Path
$target = Join-Path $env:LOCALAPPDATA 'Programs\Labadi'
$exe = Join-Path $source 'Labadi.exe'
if (-not (Test-Path $exe)) { throw "Labadi.exe is missing. Run 'bash make-windows-release.sh' in MSYS2 UCRT64 first." }
if (-not (Test-Path (Join-Path $source 'assets\ui\cover.jpg'))) { throw 'Game assets missing. Extract the full portable package before installing.' }
if (-not (Test-Path $target)) { New-Item -ItemType Directory -Path $target -Force | Out-Null }
Copy-Item -LiteralPath $exe -Destination (Join-Path $target 'Labadi.exe') -Force
Copy-Item -LiteralPath (Join-Path $source 'assets') -Destination $target -Recurse -Force
Get-ChildItem -LiteralPath $source -Filter '*.dll' -File | ForEach-Object { Copy-Item -LiteralPath $_.FullName -Destination $target -Force }
$icon = Join-Path $target 'assets\branding\Labadi.ico'
$ws = New-Object -ComObject WScript.Shell
function Make-Link([string]$path) {
 $shortcut = $ws.CreateShortcut($path)
 $shortcut.TargetPath = Join-Path $target 'Labadi.exe'
 $shortcut.WorkingDirectory = $target
 $shortcut.Description = 'Play Labadi'
 if (Test-Path $icon) { $shortcut.IconLocation = $icon }
 $shortcut.Save()
}
Make-Link (Join-Path ([Environment]::GetFolderPath('Desktop')) 'Labadi.lnk')
$startMenu = Join-Path $env:APPDATA 'Microsoft\Windows\Start Menu\Programs\Labadi'
New-Item -ItemType Directory -Force -Path $startMenu | Out-Null
Make-Link (Join-Path $startMenu 'Labadi.lnk')
@'
$folder = Join-Path $env:LOCALAPPDATA 'Programs\Labadi'
Remove-Item -LiteralPath (Join-Path ([Environment]::GetFolderPath('Desktop')) 'Labadi.lnk') -Force -ErrorAction SilentlyContinue
Remove-Item -LiteralPath (Join-Path $env:APPDATA 'Microsoft\Windows\Start Menu\Programs\Labadi') -Recurse -Force -ErrorAction SilentlyContinue
Remove-Item -LiteralPath $folder -Recurse -Force -ErrorAction SilentlyContinue
Write-Host 'Labadi uninstalled.'
'@ | Set-Content -LiteralPath (Join-Path $target 'Uninstall-Labadi.ps1') -Encoding UTF8
Write-Host "Labadi installed to $target" -ForegroundColor Green
if (-not $NoLaunch) { Start-Process -FilePath (Join-Path $target 'Labadi.exe') -WorkingDirectory $target }
