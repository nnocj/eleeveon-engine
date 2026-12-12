Z19GH: conservative broad-phase rejection for repeated ground and dry-bore queries. Existing road bounds and generous padding are reused; road heights, collision rules and map size are unchanged. Full Windows build and FPS comparison required.
From PowerShell:
& "D:\msys64\msys2_shell.cmd" -ucrt64
Inside UCRT64:
cd /d/eleeveon-worlds-zevotu
ZEVOTU_OPT=-O1 bash make-windows-release.sh
After successful build, in PowerShell:
cd "D:\eleeveon-worlds-zevotu\release\Zevotu"
.\zevotu.exe
Use Ctrl+F6 for performance overlay and Ctrl+F10 for smaller window.
