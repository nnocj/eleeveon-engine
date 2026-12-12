# Zevotu — Windows game installation

**This download contains Zevotu v0.6.1 source and assets, NOT a precompiled Windows executable.**

## One-time build on your computer

1. Back up any `.save` files or existing customized code in `D:\eleeveon-worlds-zevotu`.
2. Extract the contents of the `labadi-project` folder from the ZIP to `D:\eleeveon-worlds-zevotu`, replacing matching source files.
3. Open **MSYS2 UCRT64** and run:

```bash
cd /d/eleeveon-worlds-zevotu
bash make-windows-release.sh
```

## Launch and install without MSYS2

- Portable: double-click `D:\eleeveon-worlds-zevotu\release\Zevotu\Play-Zevotu.bat`.
- Install: double-click `D:\eleeveon-worlds-zevotu\release\Zevotu\Install-Zevotu.bat`.
- The installer copies the game into `%LOCALAPPDATA%\Programs\Zevotu`, creates Desktop and Start Menu shortcuts, and launches Zevotu. The install folder must retain the `assets` directory.
- To uninstall, run `Uninstall-Zevotu.bat` from the portable distribution, or `%LOCALAPPDATA%\Programs\Zevotu\Uninstall-Zevotu.ps1` from PowerShell.
- To share the playable game with someone, ZIP the entire `release\Zevotu` directory **after building**.

## Branding

The existing approved illustration remains `assets/ui/cover.jpg` (game opening screen). New standalone logo and taskbar/desktop icon are in `assets/branding`. The native `.exe` icon is embedded during Windows compilation.

## Troubleshooting

- Run `bash build-and-play.sh` first if the release build fails; copy compiler errors for diagnosis.
- If double-clicking `Zevotu.exe` displays missing DLL errors, check the `ldd build/Zevotu.exe` output in UCRT64 and copy only necessary UCRT64 DLLs into `release/Zevotu` (or send the output).
- If the cover or sprites don't show, launch from the `release/Zevotu` folder and keep `assets` adjacent to the executable.
- False positive SmartScreen warnings can occur for unsigned indie games; do not suggest disabling security. Commercial distribution will need code signing and installer review.
- Local `.save` files currently follow the executable's working directory. Back up saves before reinstalling. Future versions should move them to `%LOCALAPPDATA%\Zevotu\Saves`.

**Validation note:** Source project/package verified in container; Windows executable and installer have not been executed on Windows here.
