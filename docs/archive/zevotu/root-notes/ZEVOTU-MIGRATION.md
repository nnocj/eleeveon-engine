# Eleeveon Worlds: Zevotu — branding and startup update

This is a drop-in for the uploaded Package 02ABCD source. Close the game and back up your existing project and installed saves. Rename D:\eleeveon-worlds-labadi to D:\eleeveon-worlds-zevotu (do not merge with an unrelated existing folder). Extract the contents of this ZIP into the renamed folder, replacing matching files. In UCRT64 run:

    cd /d/eleeveon-worlds-zevotu
    bash make-windows-release.sh

Then run release/Zevotu/Install-Zevotu.bat. The installer copies known legacy saves from the old installed folder if no destination save exists. Verify the new installation before uninstalling the old one. Do not delete the old installation until saves are verified. Old source build directories and labadi.exe can be removed after backup; the new scripts use build-zevotu. Old branding files and old Windows scripts are obsolete and can be removed; do not delete include/labadi or labadi-*.cfg/save/position files. Internal namespaces and save-format identifiers intentionally remain unchanged for compatibility. Labadi Beach and other existing place names are preserved.

The new 5.5-second procedural re-entry cinematic runs after the window opens and before world assets load; Enter, Escape, Space or click skips it. It is a stylized visual sequence, not a physical re-entry simulation. New cover and icon are included. No dependency added. The original planetary geometry is unchanged; spherical playable terrain remains future work. The fictional system is outside Earth's Solar System; names for other celestial bodies are not yet finalized.

Validation: Linux CMake headless build and 95 tests passed. raylib is unavailable in this environment; graphical compilation, cinematic appearance in-game, Windows resource compilation and installer execution are unverified.
