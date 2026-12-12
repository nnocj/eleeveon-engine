$ErrorActionPreference = 'Stop'
$target = Join-Path $env:LOCALAPPDATA 'Programs\EleeveonWorlds'
# Deliberately retain saves, preferences and assets; do not erase user data.
foreach ($binary in @('eleeveon-launcher.exe','eleeveon-worlds.exe','eleeveon-native-journey.exe')) {
 $exe = Join-Path $target $binary
 if (Test-Path -LiteralPath $exe) { Remove-Item -LiteralPath $exe -Force }
}
if (Test-Path -LiteralPath $target) { Get-ChildItem -LiteralPath $target -Filter '*.dll' -File | Remove-Item -Force }
Remove-Item -LiteralPath (Join-Path ([Environment]::GetFolderPath('Desktop')) 'Eleeveon Worlds.lnk') -Force -ErrorAction SilentlyContinue
Remove-Item -LiteralPath (Join-Path $env:APPDATA 'Microsoft\Windows\Start Menu\Programs\Eleeveon Worlds\Eleeveon Worlds.lnk') -Force -ErrorAction SilentlyContinue
Write-Host "Application removed; player data retained in $target."
