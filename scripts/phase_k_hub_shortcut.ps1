[CmdletBinding()]
param([string]$InstallDir = (Join-Path $env:LOCALAPPDATA 'Eleeveon\Tools\eleeveon.hub'))
$ErrorActionPreference = 'Stop'
$InstallDir = (Resolve-Path -LiteralPath $InstallDir).Path
$launch = Join-Path $InstallDir 'open-eleeveon-hub.cmd'
$icon = Join-Path $InstallDir 'eleeveon_ui\assets\hub-product.ico'
if (!(Test-Path -LiteralPath $launch -PathType Leaf)) { throw "Hub launcher not found: $launch" }
if (!(Test-Path -LiteralPath $icon -PathType Leaf)) { throw "Hub icon missing; install the new branded Hub build first." }
$w = New-Object -ComObject WScript.Shell
foreach ($place in @('Desktop','Programs')) {
    $dir = $w.SpecialFolders.Item($place)
    if (!$dir) { throw "Windows could not locate $place" }
    $path = Join-Path $dir 'Eleeveon Hub.lnk'
    $s = $w.CreateShortcut($path)
    if ((Test-Path -LiteralPath $path) -and $s.TargetPath -ne $launch) {
        throw "Existing shortcut has another target; review it before replacing: $path"
    }
    $s.TargetPath = $launch
    $s.WorkingDirectory = $InstallDir
    $s.IconLocation = "$icon,0"
    $s.Description = 'Eleeveon Hub — manage your applications and development tools'
    $s.Save()
    Write-Host "Branded shortcut: $path"
}
Write-Host 'Existing desktop folders, applications and data were not removed.'
