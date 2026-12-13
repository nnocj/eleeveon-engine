@echo off
setlocal
cd /d "%~dp0"
call "%~dp0Install-EleeveonHub.cmd" %*
if errorlevel 1 exit /b 1
"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -File "%~dp0scripts\phase_k_hub_shortcut.ps1"
exit /b %errorlevel%
