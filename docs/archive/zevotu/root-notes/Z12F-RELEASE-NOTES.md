# Zevotu Z12F cumulative source release candidate
Apply over the Z04I baseline, preserving relative paths. Back up the project and installed saves first.
Run from MSYS2 UCRT64: `bash make-windows-release.sh`.
Only after success, run `release/Zevotu/Install-Zevotu.bat` from Windows. The prior portable release is retained as release/Zevotu.previous. The installer is not included as a compiled binary in this source patch.
The build requires the graphical target, runs CTest, stages assets and runtime DLLs, and verifies a SHA256 manifest before publishing. F1 opens contextual help; F4 audio; F10 graphics; Ctrl+F6 diagnostics.
Known limitations: surface exploration is a sandbox rather than continuous landing; stellar background is not a navigable galaxy; actual Windows build, graphics, FPS, RAM and installer execution require local validation. Do not treat this as a production-certified release.
