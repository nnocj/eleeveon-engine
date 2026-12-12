# 15P.16 — Desktop application packaging foundation

Eleeveon Hub manages applications; Eleeveon Applications is the catalog (Worlds is one app), Eleeveon Studio is the creation environment and Eleeveon Engine is the reusable SDK/runtime. Each desktop application can ship a self-contained staged directory with `eleeveon-package.json`. Package IDs are independent of universe IDs. `eleeveon.worlds` owns its universe selection; `eleeveon.studio` is a separate future application, not a Worlds dependency. No Hub UI or Studio binary is claimed in this phase.

## Windows (existing MSYS2 UCRT64 workflow)

`bash make-windows-release.sh` continues to build Raylib Worlds and run its regression suite. Python 3.8+ is additionally required for sealing the staged package. Existing release directory, batch launcher, and legacy Windows installer are retained. The package is sealed before previous release player files are copied forward. The generic manager copies only files listed in the manifest.

From PowerShell in the repository, the optional new local manager is:

```powershell
py -3 scripts/package_app.py verify release/EleeveonWorlds
py -3 scripts/package_app.py install release/EleeveonWorlds
py -3 scripts/package_app.py list
py -3 scripts/package_app.py launch eleeveon.worlds
# Close the game before any update or uninstall.
py -3 scripts/package_app.py uninstall eleeveon.worlds
```

This installs to `%LOCALAPPDATA%/Eleeveon/Applications/eleeveon.worlds`, separate from the older `%LOCALAPPDATA%/Programs/EleeveonWorlds` installation. Existing legacy saves are not automatically migrated by the generic manager. Keep the legacy installation; copy known save/config files and custom music manually with the game closed if desired. Do not mix both installers in the same directory. Generic manager does not yet create shortcuts or Windows uninstall registry entries. The legacy installer continues to provide desktop shortcuts.

## Linux

With CMake, Ninja, C++17 compiler, Python 3.8+ and a suitable Raylib installation, run `bash scripts/make-linux-release.sh`, then `python3 scripts/package_app.py install release/linux/EleeveonWorlds`. The script stages the executable and actual assets, reports dynamic dependencies and rejects missing dependencies. It does not bundle system libraries or promise compatibility across distributions; the target machine needs compatible libraries. `launch eleeveon.worlds` uses the installed app's directory. Move an existing release stage before rebuilding. Default install location is `$XDG_DATA_HOME/eleeveon/applications` (or `~/.local/share/eleeveon/applications`). macOS is supported by the manager's platform/path schema, not by a tested Worlds build or signed application bundle. Android continues using `scripts/android.py` and APKs; do not install Android APKs using this desktop manager.

## Package contract

Schema v1 fields: `schemaVersion`, stable dotted `id`, display `name`, `version`, `division` (`hub`, `applications`, `studio`, `engine`), `platform` (`windows`, `linux`, `macos`), `architecture` (`x86_64`, `arm64`), relative executable `entrypoint`, `files` mapping safe relative paths to SHA-256. `seal` creates this manifest from an already staged directory. `verify` checks each listed file. `install` checks the host, copies the prior installation into a temporary directory, updates only managed payloads, validates the staged result and promotes it with rollback on failed promotion. It rejects untracked or modified file collisions, unsafe paths, links, and case-colliding names. `uninstall` removes matching managed files only; untracked and modified files remain. Legacy Worlds saves/settings and custom music are excluded from payloads. Other applications must place writable data outside managed payload paths, preferably in `user-data/`.

Use only local trusted builds: SHA-256 detects accidental corruption, not publisher authenticity. No signature, remote catalog, dependency resolution, automatic upgrades, licensing or sandboxing is provided. Close applications before management commands; concurrent install/launch/update is not supported. Updates temporarily require space for both installed and staged copies. No shared binary dependencies between independent application installs are assumed; engine code reuse is at source/build level in this increment. Registry, shortcuts, richer lifecycle, app data migration, signed distribution and SDK exports are subsequent work.

## Verification

Host Python tests cover local install, update, uninstall, isolation, save/custom music preservation, wrong platform, tamper detection, unsafe paths, links, collision rejection, rollback, command arguments and obsolete managed files. Existing Android deployment fixture tests also run. The actual staged Zevotu asset tree can be validated using a fixture entrypoint; this is not a graphical build or launch test. No Raylib/Windows/Android/macOS compilation or physical device acceptance in this phase.
