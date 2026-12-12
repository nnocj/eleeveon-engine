# 15P.8E–F.1 — Native navigation, ground checkpoints and familiar HUD

This is an incremental native migration, not full visual or gameplay parity. The existing Raylib Worlds entry point remains unchanged. Continue the native journey executable from the repository root; the application uses the existing atlas, world geometry and aircraft simulation.

## Build

```sh
cmake -S . -B build-native -G Ninja \
  -DELEEVEON_BUILD_WORLDS=OFF \
  -DELEEVEON_BUILD_NATIVE_GRAPHICS=ON \
  -DELEEVEON_BUILD_NATIVE_AUDIO=ON
cmake --build build-native --parallel 1 --target eleeveon-native-journey
./build-native/eleeveon-native-journey.exe
```

Use the executable without `.exe` on Linux. Native audio is optional. Windows uses waveOut; Linux uses the ALSA runtime. Cues are short generated tones dispatched on a single bounded-in-flight asynchronous task; additional cues may be skipped while one plays. SOUND toggles future cues (does not immediately cancel an already-playing tone). This does not implement continuous ambient/engine audio or airport announcements.

## UI and navigation

On the desktop at widths >=720, QUICK/MAP/MENU/FULL/SOUND reproduce the original button grouping in ground and aviation modes. FULL requests a borderless monitor-sized window on Windows and EWMH fullscreen on Linux (window-manager support required). In aerospace, the existing native spacecraft HUD and its own Hunu map remain unchanged. Esc opens the pause menu. M opens it on ground/flight; Tab opens the planetary GPS on ground/flight. Select an airport marker or number 1–6 to set a destination without teleporting. In flight this changes the real runway guidance target and cancels the previous automatic approach. Ground QUICK retains explicit fast travel; in flight QUICK selects a destination. Q in flight still cycles destinations.

The global GPS raster is sampled from existing Zevotu geography and cached. Gold line is an approximate great-circle direct route, not road routing or a full flight plan; it splits at the antimeridian. The local minimap appears in windows >=640x420, supports mouse drag, +/- zoom and heading-up/north-up toggle. It uses the authored surface road network in Averon and regional pavement data elsewhere. The aviation arrow points toward the next runway guidance waypoint when available. Minimap is an initial desktop implementation, with simpler rendering than the original; no named-place search or road-network route planning yet.

## Checkpoints

Open MENU, stop driving or park, and choose SAVE GROUND CHECKPOINT; use LOAD CHECKPOINT to restore. By default each save uses an immutable timestamped slot and load selects the newest automatic slot. CLI `--slot NAME` selects an explicit immutable slot. `--load` loads the selected/latest slot during startup. `--save-dir PATH` overrides the per-user default (Windows `%LOCALAPPDATA%/EleeveonWorlds/native-checkpoints`; Linux XDG data dir or `$HOME/.local/share/eleeveon-worlds/native-checkpoints`). The format is separate from legacy saves.

Ground format version 2 stores active region, geographic player position, heading, selected vehicle type, stopped/seated or parked vehicle position, heading, parked aircraft location and destination. Terrain and vehicle footprints are revalidated before restore. Active aircraft/space missions and moving vehicles cannot be saved. Restoring a stationary vehicle zeroes its motion; transient animation, other regions' inactive entities, missions, economy, weather, UI preferences and spacecraft state are not serialized. Loading explicitly replaces the active ground session, never an active flight. Invalid checkpoints are refused before committing the active ground location. Do not delete legacy saves.

## Remaining acceptance

Full original HUD, named-place search, road routing, continuous weather and audio, remaining visual detail and complete world/flight/orbital persistence are still outstanding. Native preview remains distinct from the complete legacy application. Android requires additional lifecycle, graphics and touch work; no APK yet. Do not remove the legacy backend until functional and visual parity is demonstrated.

Update 15P.8G.2: the native journey now uses a persistent stream and existing ambient, wind, rain and engine WAV loops; SOUND mutes the mix, and menus fade ambient voices. MENU offers Auto/Day/Night lighting. See `docs/verification/FOUNDATION-15P8G2.md` for limitations. The earlier short-cue-only implementation description above is historical.
