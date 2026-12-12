@echo off
setlocal
cd /d "%~dp0"
"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -ExecutionPolicy Bypass -File "%~dp0scripts\windows_desktop.ps1" install-studio %*
if errorlevel 1 (
    echo Eleeveon operation failed. See the message above.
    pause
    exit /b 1
)
pause
