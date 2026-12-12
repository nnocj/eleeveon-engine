# 15N–15O: standalone sessions and portable platform foundations

The engine owns its C++17 session, input and platform-facing types. No Raylib calls are required by these additions. The initial persisted solver is the existing 1D constant-force point mass, not a full generic world-state serializer.

## Session lifecycle

`MechanicalSession` advances a fixed number of ticks at 1–1000 Hz. It accepts a finite force for each tick, supports pause/resume and terminal stop, and makes a step transactional with respect to its own state. Time is derived from tick count, never the wall clock. A checkpoint includes tick rate, tick count, mass, position and velocity in SI units. Restoring begins an active session; lifecycle flags and in-progress recordings are not part of the snapshot. The caller provides subsequent forces. Recording captures an initial snapshot and an ordered force per tick (up to 100,000 ticks); playback recomputes motion. Versioned text formats use classic locale and round-trip double precision, with bounded parsing and rejection of invalid data. Same-build exact replay is tested; cross-compiler bitwise reproducibility is not promised.

## Portable storage

`platform::Storage` takes an explicit user-writable directory, supplied by the host. Names are validated IDs and file sizes are bounded to 8 MiB. Save slots are immutable, using a temporary sibling file and rename, refusing existing slots. Use a new ID for every checkpoint. This avoids platform differences in replacing files, but is not a multiwriter database, cryptographically authenticated store or power-loss durability guarantee. Use only a trusted local directory. Production Android/iOS adapters must supply their sandbox user-data path. Existing Worlds saves are untouched.

## Input and device profiles

`input::Actions` maps logical device/control identifiers to action IDs, with signed scale in [-1,1]. A host supplies normalized events, and calls `sample()` once per input frame. Simultaneous inputs sum and clamp; pressed/released indicate threshold crossings at absolute value >0.1. Clear the corresponding device on disconnect, clear all on focus loss/suspension, then sample. Configuration lives in `configurations/controls/`; bindings use `device:control:action:scale`. Keyboard, mouse, touch and controller examples are provided. Actual OS event collection and touch UI are not implemented; Worlds still uses legacy controls.

`platform::HostLifecycle` models active, suspended and stopped states. `monotonicSeconds` uses the standard steady clock. `chooseProfile` reads low/medium/high presets under `configurations/devices/`, from caller-supplied RAM, logical CPU count and touch capability. Unknown capabilities choose low; >=4096 MiB and >=4 CPUs selects medium, >=8192 MiB and >=6 CPUs without touch selects high. These are conservative example heuristics, not GPU benchmarks or automatic OS detection. Profiles are not yet applied to Worlds rendering. Native window/context, platform event ingestion, audio output and cross-platform packaging follow in 15P.

## CLI proof

Build with `-DELEEVEON_BUILD_WORLDS=OFF`. Use a new save directory or new slot names for repeat runs:

```bash
./build-engine/eleeveon-session start user-data/session-demo simulations/mechanical/session demo 60 half run
./build-engine/eleeveon-session resume user-data/session-demo half 60 10 full
./build-engine/eleeveon-session replay user-data/session-demo run
```

On Windows append `.exe`. Expected ticks/position/velocity: 60/2.5/5, 120/10/10, 60/2.5/5. Replay plays the recorded first 60 ticks, not the later resumed run. Studio can eventually call these session APIs to implement pause, checkpoint and replay controls.
