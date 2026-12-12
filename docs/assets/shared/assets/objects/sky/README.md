# Labadi — Pack 008: Sky & Climate

## Included
- 11 hand-produced atmospheric sky panoramic images (1024x384), 3 transparent cloud/haze overlay sprites.
- Sky assets catalogue and contact sheet.
- `include/labadi/Climate.hpp`: deterministic, testable clock/season/weather logic (no raylib dependency).
- `include/labadi/SkyCycle.hpp`: lightweight screen tint and rain rendering for the current top-down view.
- `src/Game.cpp`: Labadi v0.5 source updated to call the atmospheric effect after the world and before the HUD.

## Install
Back up your existing `src/Game.cpp` first. Extract **contents** into your existing project root. Do not overwrite newer changes to Game.cpp without merging them. On MSYS2 UCRT64 use your existing `bash build-and-play.sh` command. No build script changes needed; both new classes are header-only.

## Scope and realism
The current camera looks straight down; panoramas will not be seen directly. At present dawn, morning, afternoon, evening, dusk, night, and deterministic rain/clouds/haze are conveyed by scene-wide lighting and weather effects. The game clock is existing world time, not your computer clock.

A fictional 120-day year is used for prototype dry/long rains/short dry/short rains. Real coastal, highland and savannah climates differ; this should be calibrated by biome/region before a production release. Current region value is a placeholder (Bruku uses upland weather bias). Weather is deterministic by day so loading a saved day yields the same conditions, but cloud/rain animation itself is not saved.

Next work: expose weather to NPC schedules and vehicle traction, sun shadows, skyboxes on horizon scenes, seasonal vegetation changes, and proper persistent weather transitions.
