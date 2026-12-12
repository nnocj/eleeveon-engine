# Eleeveon Hub — 15Q.3 developer preview

Independent local desktop management application, implemented in Python 3.8+ with the standard library. No Worlds, graphical engine or Raylib dependency. Run from the repository root. On Windows use `py -3` instead of `python3` if needed.

```sh
python3 -m hub status
python3 -m hub --catalog release/EleeveonWorlds status
python3 -m hub --catalog release/EleeveonWorlds status --json
python3 -m hub install release/EleeveonWorlds
python3 -m hub verify eleeveon.worlds
python3 -m hub launch eleeveon.worlds
python3 -m hub uninstall eleeveon.worlds --yes
```

The package must exist and have been sealed using the existing release tooling before install. The CLI does not build or download packages. `--catalog` is repeatable, and accepts one sealed directory or a directory containing sealed packages. `--root PATH` overrides the managed installation directory for testing; otherwise the established platform-specific package directory is used. Catalog folders are read-only; saved catalog paths persist per managed library. Explicit `--catalog` paths are session-only. The CLI launch waits for the child process and returns its exit code.

The four official divisions are presented in this order: Eleeveon Hub, Eleeveon Applications, Eleeveon Studio, Eleeveon Engine. There are no hard-coded product IDs in the discovery model. Worlds manages its own universe packages, separately from the Hub application catalog. A new application can appear using the existing generic package schema with `division: applications` and a unique dotted ID.

## Safety and scope

- Catalog discovery reads manifest metadata only and isolates malformed manifests. A discovery result is not a verified payload. Install, verify and launch perform checksum checks using `scripts/package_app.py`.
- `different_version` does not imply a newer release. Version ordering and update feeds are not implemented. Users explicitly select a trusted local package directory. Checksums detect modification, not publisher authenticity.
- The same package manager preserves existing managed user data and does not import legacy standalone saves. Do not update or uninstall running applications; concurrent management processes are not supported. Uninstall requires explicit `--yes` and leaves saved data and modified files in place.
- Hub has a runnable Tkinter desktop GUI and independent CLI, and a per-user Windows source installer; Python/Tkinter must already be installed. No bundled Python executable is included. No network marketplace, automatic updates, signed distribution or Android Hub is included. Engine SDK package registration and Studio distribution are later integration work.
- The existing Raylib build and Android deployment commands are unchanged. Native research remains inactive.

## Verification

Run `python3 tests/test_hub.py` and `python3 tests/test_package_app.py`. Hub tests are now included in `scripts/check_platform.py`. The tests use temporary directories, local fixture packages and a mocked application launch; the command-line interface itself runs in a real Python process. Full Windows and physical Android acceptance are outstanding.

Next: 15R Eleeveon Applications and Worlds universe selection.

## Graphical desktop Hub (15Q.2)

Run `python3 -m hub` or `python3 -m hub gui` from the repository root. On Windows, double-click `open-eleeveon-hub.cmd` or use `py -3 -m hub`. Python 3 with Tkinter is required (Linux distributions may package it separately). A display is required. Existing CLI subcommands are unchanged.

The four official navigation sections show the local library, independent applications, Studio and Engine. If present, the repository `release/` directory is scanned for local sealed packages on GUI startup; explicit `--catalog` overrides that default. Use Add local catalog to select a sealed package or folder containing sealed packages. Search by name, ID, version or platform. Select a compatible available row to install/replace; select an installed row to verify, launch or remove. Install/remove require confirmation. Operations run in a worker thread and Tk stays responsive; management and closing the Hub are disabled until the active operation or launched child finishes. No interprocess lock is implemented: close copies launched outside Hub before changing packages. Catalog additions through the GUI persist across restarts; the Catalogs button removes saved paths without deleting packages.

The graphical window uses the same Hub and package manager as the CLI. It does not automatically download packages or generate installers. A separate Hub installation script is available. Studio and Engine sections will show actual packages when available; no fake installed entries are displayed.

Run `python3 tests/test_hub_gui.py` with a display or `xvfb-run -a python3 tests/test_hub_gui.py` on Linux. The five real-Tk tests exercise navigation, search, local discovery, install, verify, launch, uninstall, warnings and integrity rejection; confirmation dialogs are mocked. The Linux test launches an actual small shell fixture, not Zevotu. `scripts/check_platform.py --hub-gui` enables the optional graphical checks. Windows GUI acceptance remains outstanding.

## 15Q.3 persistent catalogs and Windows installation

From a fully overlaid repository on Windows, close any running Hub and double-click `Install-EleeveonHub.cmd`, or run:

```powershell
py -3 scripts/install_hub.py install --catalog release
```

Python 3 with Tkinter and `pythonw.exe` is required. The optional `--catalog release` remembers the absolute location of that folder; it must contain sealed release packages for them to appear. Hub installs per user to `%LOCALAPPDATA%\Eleeveon\Tools\eleeveon.hub` using the existing validated package manager. Shortcuts are placed in the Eleeveon folder in the Start menu and on the Desktop (`eleeveon.hub.lnk`). No administrator permissions, Worlds build or Raylib are needed for Hub itself. Do not run the installer while Hub is open. If shortcut creation fails after package installation, rerun the installer after correcting the error; the installed files may already exist.

Use the same repository's `Uninstall-EleeveonHub.cmd`, or `py -3 scripts/install_hub.py uninstall --yes`, to remove managed Hub files and its shortcuts, leaving managed applications and saved catalogs untouched. This is a script-based installation, not a bundled standalone executable or signed MSI. The source scripts must remain available to reinstall/uninstall.

In the GUI use **Add local catalog**, then **Catalogs** to remove an entry. Saved paths are kept in `.hub-catalogs.json` inside the selected managed application root, replaced atomically. Invalid preferences are reported; explicitly saving a new catalog repairs them. Removing a catalog never removes its contents or installed applications. The repository `release/` directory is still a session default for source GUI startup when it exists and no explicit `--catalog` is passed. Session defaults may reappear on restart.

CLI equivalents (use `py -3` on Windows):

```sh
python3 -m hub catalog add release
python3 -m hub catalog list
python3 -m hub catalog remove release
python3 -m hub status
```

In the default Windows managed library, select an installed executable application and use **Shortcuts** to create or remove its Desktop/Start menu shortcuts (named by stable application ID). Creation verifies the payload, and sets the working directory to the managed application. Subsequent direct shortcut launches do not repeat the checksum check; use Hub Launch for that. Remove links before uninstalling, or run the explicit remove command after uninstall:

```powershell
py -3 -m hub shortcuts create eleeveon.worlds
py -3 -m hub shortcuts remove eleeveon.worlds
```

The existing Worlds Windows release script seals a local package; build it first to populate the application catalog. Existing standalone releases and saved games are not automatically imported. The Hub's own installation is separate from the managed application library. The existing one-operation-at-a-time management model remains; close applications launched outside Hub before updating or removing their packages. Do not run multiple package managers or Hub instances concurrently. Local manifests/checksums are not publisher signatures.

Verification: 9 management tests (including actual independent installed CLI execution), 8 Hub tests, 11 packaging tests, 5 real Tk GUI tests including persistent catalog add/remove, and 2 platform runner tests passed under Linux. Windows COM shortcut calls were mocked; actual Windows installation, shortcuts, game launch and phone acceptance still require target-device testing. The full C++ regression suite was not rerun for this Python-only increment.

### Independent applications (15R.1)

The Applications section accepts any compatible package with division `applications`, including non-game products. Optional manifest metadata (`category`, `description`, `tags`) is searchable and shown in the selected application's details (category and a bounded description). Existing packages need no migration. See `applications/README.md` for the source-tree project generator and package workflow. No second application registry is required.

### 15T.9C — Discover and distribution preview

Discover is a dedicated editorial landing page with bundled concept art. Manage products from Applications, Library, Studio and Engine. Schools can be opened in a browser, saved to Library and installed using the browser's own PWA flow when supported. A saved link is not proof of PWA installation. Publisher catalog accepts an explicitly trusted HTTPS catalog, caches release metadata and offers manual, checksum-verified native ZIP installation. Catalog signatures and production hosting are not implemented yet. See `ELEEVEON-15T9C-DISTRIBUTION.txt` in the source checkout for the release schema and limits.

### 15T.9D — Hub branding and self-update foundation

The signed Hub update channel is separate from manually trusted application
catalogs. `Check Hub updates` fails closed until the publisher pins a public
key and official HTTPS manifest URL in the initial installer. See
`ELEEVEON-15T9D-WINDOWS-UPDATES.txt` in the source tree for setup staging,
signing, backup and recovery. Native caption styling preserves OS controls.

### 15T.9E — Android Hub

The separate `packaging/hub-android` app shares Hub's artwork and publisher
catalog schema. `scripts/hub_android.py` builds/deploys it with existing Android
tools. Android release records carry packageName/minApi and are never installed
by desktop Hub. See `ELEEVEON-15T9E-MOBILE-HUB.txt` for setup and the manually
trusted developer-preview sideload limitations.
