# Migration and GitHub

## Install beside the old project

Keep the original ZIP and working directory. Extract the complete new ZIP to `D:/eleeveon-engine`. Do not merge with the old directory: Phase 15A paths `launcher/` and `universes/` moved under `applications/worlds/`. The new engine library and profiles are at the root-level `engine/` and `configurations/` respectively. Old patch ZIPs target the previous layout; adapt their paths before applying. Start with a new CMake cache; do not copy `build-zevotu`.

```bash
cd /d/eleeveon-engine
ELEEVEON_OPT=-O1 bash make-windows-release.sh
cd release/EleeveonWorlds
./eleeveon-worlds.exe
```

The new installer is `release/EleeveonWorlds/Install-EleeveonWorlds.bat`. It uses `%LOCALAPPDATA%/Programs/EleeveonWorlds`, leaves old installations alone, and copies recognized player files from installed Zevotu or Labadi only if the target lacks them. It keeps the old save names. Uninstall removes the executable, DLLs and shortcuts, but leaves assets/player files. Windows scripts have not been executed in the Linux test environment. Test the portable release first.

## Existing saves

For your most recent Phase 15A portable build, first back up `D:/eleeveon-worlds/release/EleeveonWorlds/` and copy only the desired player files into the new release after building. Do not copy the entire old release or CMake cache. The separately supplied Legacy User Data ZIP contains uploaded root-level player data, screenshots and performance log (no additional matching player snapshots were present in the build/release directories). Never commit it. Choose the most recent known-good snapshot directory, do not combine unrelated saves blindly, and copy the needed `labadi-*.save`, `labadi-*.position`, `labadi-*.cfg`, `zevotu-*.cfg` files into the new executable's working directory (portable release or installed application). Keep backups. The old source and installed saves are not modified by this migration. For development runs, copy to `build-worlds/runtime` instead. Saves are not yet isolated per universe.

## GitHub (after local gameplay smoke test)

Create a new **private**, empty repository `eleeveon-engine` in your GitHub account; don't initialize it with README or licence. In UCRT64:

```bash
cd /d/eleeveon-engine
git init -b main
git add .
git status --short
git diff --cached --stat
git commit -m "Establish Eleeveon Engine foundation and preserve Zevotu"
git remote add origin https://github.com/YOUR_USERNAME/eleeveon-engine.git
git push -u origin main
git switch -c develop
git push -u origin develop
```

Replace `YOUR_USERNAME`. Review the staged files first. Use Git Credential Manager or a normal GitHub authentication flow; never commit tokens. No repository was created or pushed remotely during this migration. The original archive did not include Git history; if an existing repository has valuable history, import these changes there using a separate branch rather than overwriting it. The archive's historic logs and documentation are retained for reference, so review those too before making the repository public. No third-party asset ownership audit was completed.

## Windows smoke checklist

Launch, verify the cover/audio, enter Averon, drive, open GPS, take off and land, recover with R, disembark at a remote airport and drive, then check aerospace launch/return and persistence. Use the same low-memory settings as the previous build. Compare with the preserved old project if behaviour differs.
