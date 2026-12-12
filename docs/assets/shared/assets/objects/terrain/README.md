# Labadi - Terrain & Environment, Asset Pack 003

This pack contains **33 seamless top-down 256x256 terrain texture tiles** and **8 transparent environmental overlays**, each in a separate PNG.

## Installation
Unzip at the root of your Labadi repository. The folder to merge is `assets/objects/terrain/`. It is safe to retain your existing other asset folders.

## Use in raylib
Load an asset using `LoadTexture()` and draw with `DrawTexturePro()` using the desired destination rectangle. For seamless terrain, repeat tiles on a 256-pixel grid or configure `TEXTURE_WRAP_REPEAT` and UV coordinates. Draw overlays after terrain.

**Important:** This is an art asset pack, not yet wired into the v0.5 procedural terrain renderer. Installation alone will not alter gameplay visuals. The terrain palette is stylized illustrative 2D, not high-resolution photorealistic ground textures.

`terrain.catalog.json` lists tile identifiers, category, path, size and draw order. The contact sheet is a preview of the actual PNG files.
