# Zevotu v0.6.1 — Visual World Integration (Cruise)

This is a **complete project** built from Zevotu v0.5 + the original asset packs 001–008. The installed game title remains **Zevotu**.

## Install on Windows / MSYS2 UCRT64

1. Close the game. **Back up your current project and save files** first (`labadi-v03.save`, `labadi-cruise-v05.position`, and any other files you made).
2. Open the ZIP, enter `labadi-v06/`, then copy **everything inside** to `C:\Users\AGNES\github\eleeveon-worlds-zevotu`. Replace source files when prompted, but keep your saved games.
3. In **MSYS2 UCRT64** (not the ordinary MSYS terminal):

```bash
cd /c/Users/AGNES/github/eleeveon-worlds-zevotu
bash build-and-play.sh
```

The script changes to the project root before launching; asset loading therefore finds `assets/objects/...`. An archive mistakenly extracted as `eleeveon-worlds-zevotu/labadi-v06/assets` will cause missing assets.

## What's visibly different

- Terrain sprite tiles for grasslands, woodlands, drier savannah, mountains and sand. The same two-island coastlines, five smaller islands, bridge, rail tunnel and map boundaries from v0.5 remain unchanged.
- Individual building sprites now replace many rectangle footprints around the atlas locations.
- Vegetation sprites (palm, shea, neem, acacia, rainforest trees, etc.) replace procedural circles.
- People have animated directional sprites; the **player** also has a directional walking sprite.
- Traffic sprites move **visually** along existing road segments. This is a traffic *visual demo*, not yet lane-aware driving AI or playable cars.
- Animated animals appear in geographic areas; coastal boats appear offshore as decorative animated objects. They are not yet full autonomous agents.
- The **sky and climate code** retains dawn/morning/afternoon/evening/dusk/night colour overlays, haze/rain/storm changes, and a simplified tropical wet/dry calendar. In the top-down 2D view sky panoramas are assets for later camera scenes, not visible overhead.
- Cover, local minimap, expanded world map, fullscreen, ambient sound, notebooks and story selection remain.

## Asset architecture

- `assets/objects/{roads,buildings,terrain,nature,vehicles,people,animals,sky}` contains **the real PNG source assets from Packs 001–008**, contact sheets and catalogues.
- `include/labadi/SpriteLibrary.hpp` + `src/SpriteLibrary.cpp` load **67 curated textures once per game launch** and free them on shutdown. The other PNGs remain available to use later, rather than loading hundreds into RAM unnecessarily.
- `src/Atlas.cpp` contains the existing physical atlas, with visual sprite integration. The fixed `13,000 × 9,000` coordinate boundary and island shapes have not changed.
- `src/Game.cpp` manages input, sprites for the player, atmosphere, menu, camera, minimap and cover.
- Unknown or missing asset paths print `LABADI ASSET MISSING:` warnings, while procedural fallback remains for many objects.

## Controls

`WASD` / arrows move · hold `Shift` to run · `F11` fullscreen · `Tab` full map · bottom-left local minimap · `M` stories · `O` cover · `E` interact · `J` notebook · `C` calendar · `N` mute/unmute · `-`/`=` adjust audio · `F5` save · `F9` load.

## Verification

```bash
python tests/test_visual_assets.py
python tests/test_atlas_data.py
python tests/test_assets.py
g++ -std=c++17 -O0 -Iinclude tests/test_world.cpp src/World.cpp src/Persistence.cpp -o build/world-tests.exe
./build/world-tests.exe
```

**Current limitations**: sprite proportions and procedural placement will still need artistic adjustment; buildings lack collision/enterable interiors; animals and traffic are simple visually animated proxies; no working ferry/train transit; story scenes still use separate local maps. Rendering performance on Intel HD 4000 must be measured on the actual Windows laptop. This ZIP contains sources and art, **not a precompiled Windows executable**.


## Windows desktop build / installation

See `INSTALL-WINDOWS.md`. Run `bash make-windows-release.sh` from MSYS2 UCRT64 to build a Windows `.exe` with custom icon and portable `release/Zevotu` installer folder.
