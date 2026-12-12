# Zevotu Stage 13R.3b–R.4a — Deep survey and freshwater foundation

Apply this cumulative archive over the existing project. Previous Stage 13 files are retained. No change to installed version number.

## Marine survey
Cruise mode → Ctrl+Shift+G → 0. Choose 5 for the 1,200 m rated deep survey submarine, or 6 for the approach to Averon's river cascade. Existing choices 1–4 remain. W/S propulsion, A/D steering, Q/E target depth, B emergency ballast, H sonar, L simplified survey lighting, T time pacing (1/5/20x using the same ≤0.05 s physics substeps), Esc exit. Emergency ballast disables acceleration. Use sonar, and approach the named wrecks slowly. Maximum operating depth is a fictional design rating, not a real diving safety recommendation. The deep survey starts in approximately 785 m of water; the test descends from its initial state to 700 m, then ascends by emergency ballast.

Five fixed objects (two wrecks, two boulders, one vent chimney) share sampled bed elevation, rendering, conservative sphere collision envelopes and forward sonar detection. Deep fish placement follows local depth. Geometry and lighting are simplified; no explorable wreck/cave interiors, volumetric lights, live hydrothermal chemistry or hull damage simulation yet.

## Freshwater
The analytic continental drainage model now has two joined tributaries per eligible continent, a graded main channel, a level lake basin, approximate downhill currents and a steep 18 m cascade. Water at the steep cascade is blocked for the survey vessel. The original authored archipelago is unchanged. This is not a full watershed or mass-conserving fluid solver, nor a vertical waterfall mesh; dynamic waterfall spray, erosion, wider ecosystem variety and main-world travel integration remain pending. Search the GPS for Averon Deep Ocean Survey or Averon River Cascade.

## Verification
New headless test: 700.044 m descent, emergency ascent, 24,359 steps; five valid obstacle envelopes; actual wreck collision prevention and sonar detection; 924 main river samples, 299 tributary samples, 49 lake level checks; 18.0532 m upstream/downstream cascade difference. Existing targeted regressions run separately. Windows graphical build and gameplay not verified; full CTest suite not run.
