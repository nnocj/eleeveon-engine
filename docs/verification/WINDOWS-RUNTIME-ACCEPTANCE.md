# Self-contained Windows application runtime

The Windows loader exit `0xC0000135` (3221225781) means a DLL could not be found. If a game starts under MSYS2 but not under Worlds, the development runtime may lack its app-local DLLs. Do not change the customer's global PATH or install MSYS2 on a player's computer.

## Repair an existing development build (no recompilation)

Close the game and selector. From PowerShell in the project root (adjust the paths for a different installation):

```powershell
$python = "$env:LOCALAPPDATA\Eleeveon\Runtime\Python314\python.exe"
& $python .\scripts\windows_runtime.py .\build-worlds\runtime\eleeveon-worlds.exe .\build-worlds\runtime --objdump 'D:\msys64\ucrt64\bin\objdump.exe' --system "$env:SystemRoot\System32" --search 'D:\msys64\ucrt64\bin'
```

After success, open Worlds from a **new** PowerShell window without adding UCRT64 to PATH. Select Zevotu and Play universe. Existing saves are not changed by the collector. Alternatively, in MSYS2 UCRT64 use `bash scripts/bundle-windows-runtime.sh build-worlds/runtime/eleeveon-worlds.exe build-worlds/runtime`.

## Customer release

Run `ELEEVEON_OPT=-O1 ELEEVEON_JOBS=1 bash scripts/make-windows-release.sh` in MSYS2 UCRT64 on the developer PC. This stages the executable and assets, resolves the recursive x64 PE DLL import graph, copies non-system DLLs alongside the executable and verifies the package manifest. It fails on unresolved DLLs before sealing. `build-and-play.sh` also stages local dependencies on Windows. Both build scripts require Python 3 for dependency collection; they prefer the shared private Eleeveon interpreter when available. Studio uses the same collector for published native applications.

In Hub, add the release directory to the local catalog, install/replace Eleeveon Worlds and launch it. Hub-managed saves are separate from the development runtime. Test the managed package on a Windows account or machine without MSYS2 or Raylib. The graphical selector needs the shared Python/Tk runtime provisioned by the Hub installer; the game executable does not need Python. Compilers and objdump are developer-only requirements. Retain the third-party license notices required by the distributed DLLs.

The collector covers normal PE imports visible to GNU objdump, not arbitrary runtime-loaded plugins, operating-system graphics drivers, or full platform compatibility. Real Windows launch acceptance remains required. Do not distribute the source drop-in as the customer installer.
