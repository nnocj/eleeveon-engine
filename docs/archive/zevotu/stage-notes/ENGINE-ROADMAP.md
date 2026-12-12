# Eleeveon Worlds — engine development roadmap

Purpose: deliver Labadi while building technical depth in Ghana and Africa through practical graphics, mathematics, simulation and systems engineering. Labadi is the first customer of the reusable engine; avoid delaying gameplay for speculative infrastructure.

## Architecture and boundaries
- `include/eleeveon/engine/`: reusable, renderer-independent data and algorithms. The first terrain sampler uses standard C++ only. Its current hill coordinates are Labadi-specific and must move into configurable game data before reuse in other games.
- `src/rendering/`: raylib adapter; progressively isolate raylib types, input, audio and graphics resources here or in platform adapters.
- Labadi-specific stories, world atlas, NPC rules and economy remain in game modules. Keep existing asset IDs and folders; prefer portable glTF assets and versioned metadata.
- Define generic mesh/material/camera commands rather than game-specific renderer calls. Use engine-owned types and resource handles; test a headless implementation.

## Milestones
1. Terrain and camera foundation: deterministic height sampling, mesh generation, then authoritative elevation, collision, gravity and bridges. Current patch is visual elevation only.
2. Migrate sky, roads, buildings, nature, people, vehicles and animals one category at a time. Preserve the 2D fallback until 3D parity is verified.
3. Extract reusable math, scene, asset, input, physics and rendering interfaces. Add tests and a second small demo to validate reuse.
4. Own graphics pipeline incrementally: mesh buffers, shaders, materials, lighting, culling, LOD, streaming and profiling. Continue using raylib where useful.
5. Prototype independent OpenGL backend; retain raylib backend and compare output/performance. Consider Vulkan only when justified. Replacing raylib requires platform, resource and shader integration work, not just changing draw calls.
6. Eleeveon Worlds Studio: optional visual editor for world placement, terrain, assets and missions, using the same engine runtime.

## Acceptance discipline
Every stage: compile, run core tests, verify Windows graphics and gameplay, measure performance, document limitations and record a learning lesson. Do not claim a stage complete solely because it builds. Maintain license notices for dependencies and assets.
