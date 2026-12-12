param([switch]$NoLaunch)
$ErrorActionPreference = 'Stop'
$source = $PSScriptRoot
$target = Join-Path $env:LOCALAPPDATA 'Programs\EleeveonWorlds'
$exe = 'eleeveon-worlds.exe'
if (!(Test-Path (Join-Path $source $exe)) -or !(Test-Path (Join-Path $source 'assets\ui\cover.jpg')) -or !(Test-Path (Join-Path $source 'configurations\profiles\zevotu.cfg')) -or !(Test-Path (Join-Path $source 'configurations\profiles\base.cfg')) -or !(Test-Path (Join-Path $source 'universes\zevotu\configuration\catalog.cfg'))) { throw 'Incomplete release package.' }
New-Item -ItemType Directory -Force -Path $target | Out-Null
# Copy only known player files, only when the new installation does not have them.
foreach ($legacy in @('Zevotu','Labadi')) {
 $dir = Join-Path $env:LOCALAPPDATA "Programs\$legacy"
 foreach ($name in @('labadi-audio.cfg','labadi-player.cfg','labadi-cruise-v11.position','labadi-population-v1.save','labadi-v03.save','zevotu-gps-v1.cfg','zevotu-speedometer.cfg')) {
  $old = Join-Path $dir $name; $new = Join-Path $target $name
  if ((Test-Path -LiteralPath $old) -and !(Test-Path -LiteralPath $new)) { Copy-Item -LiteralPath $old -Destination $new }
 }
}
Copy-Item -LiteralPath (Join-Path $source $exe) -Destination $target -Force
foreach ($folder in @('assets','universes','configurations')) { Copy-Item -LiteralPath (Join-Path $source $folder) -Destination $target -Recurse -Force }
Get-ChildItem -LiteralPath $source -Filter '*.dll' -File | ForEach-Object { Copy-Item -LiteralPath $_.FullName -Destination $target -Force }
Copy-Item -LiteralPath (Join-Path $source 'Uninstall-EleeveonWorlds.ps1') -Destination $target -Force
$ws = New-Object -ComObject WScript.Shell
$menu = Join-Path $env:APPDATA 'Microsoft\Windows\Start Menu\Programs\Eleeveon Worlds'
New-Item -ItemType Directory -Force -Path $menu | Out-Null
foreach ($link in @((Join-Path ([Environment]::GetFolderPath('Desktop')) 'Eleeveon Worlds.lnk'), (Join-Path $menu 'Eleeveon Worlds.lnk'))) {
 $shortcut = $ws.CreateShortcut($link)
 $shortcut.TargetPath = Join-Path $target $exe; $shortcut.WorkingDirectory = $target
 $shortcut.IconLocation = Join-Path $target 'assets\branding\Zevotu.ico'; $shortcut.Save()
}
Write-Host "Eleeveon Worlds installed to $target"
if (!$NoLaunch) { Start-Process -FilePath (Join-Path $target $exe) -WorkingDirectory $target }
