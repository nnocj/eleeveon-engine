@echo off
setlocal
cd /d "%~dp0"
choice /M "Remove Hub only (retain applications and data)"
if errorlevel 2 exit /b 0
"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -ExecutionPolicy Bypass -File "%~dp0scripts\windows_desktop.ps1" uninstall-hub
if errorlevel 1 exit /b 1
pause
