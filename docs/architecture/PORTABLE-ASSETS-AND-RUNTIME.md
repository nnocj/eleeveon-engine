# 15J–K: portable assets and first Zevotu runtime provider

## Asset and graphics boundary

`eleeveon::assets::Resolver` resolves slash-separated logical IDs from ordered filesystem roots (active package first, shared root second). Missing files return no path, bounded binary reads are supported, and path traversal / symlink escapes are rejected for stable trusted local files. It does not yet provide an Android APK asset reader, ZIP reader, signed packages or a hostile concurrent-filesystem security guarantee. Use a platform-provided extracted content directory until a platform stream provider is implemented. The current Windows staging step still merges shared and active-universe assets to preserve legacy callers.

`eleeveon::graphics::ModelBackend` exposes load, bounds, draw and RAII resource lifetime without Raylib types. `ModelCache` retains native height normalization, yaw, placement, missing-model fallback, and frame-based eviction. `backends/graphics/raylib/RaylibModels.hpp` adapts the existing renderer. The existing vegetation model path now uses this interface via the legacy `AssetManager` facade. Resource release must occur before device destruction; existing Game shutdown explicitly clears this cache. Missing vegetation models still fall back to procedural geometry. No new models, textures or materials are shipped. A native mesh/material decoder, general graphics command API, native OpenGL/OpenGL ES backends and the rest of Worlds rendering remain outstanding.

## Runtime configuration

Worlds starts by loading `universes/zevotu/configuration/catalog.cfg` from the staged runtime folder. The startup adapter installs reference atmospheric pressure (50–150 kPa), reference temperature (260–320 K), and the initial orbital phases for all 16 orbiting bodies into the existing simulation. These feed `Planet` defaults, atmospheric density, sky calculations, orbital longitude and transfer planning. Original values are unchanged in the shipped catalog. Edits must be made in the source universe configuration then restaged; alternatively edit the runtime copy for a local experiment. Restart the application after a change. This is startup-only, not live reconfiguration or switching worlds.

The adapter checks fixed body IDs, count, parentage, radii, masses, solid flags, circular coplanar orbital sizes, Hunu parameters, home rotation/tilt and surface gravity; incompatible changes fail startup rather than corrupting legacy physics. Geography/airport/settlement metadata are still descriptive for the playable legacy world; editing them does not yet move terrain or runways. Other fields are not runtime controls. Do not interpret the independent catalog as a complete replacement for existing physics. The new atmosphere parameters can change flight behavior; only the default legacy flight configuration was tested in the regression suite.

## Cross-platform requirements

- Keep C++ simulation, units, entities and asset identifiers platform neutral; no Windows paths or Raylib types in new public core interfaces.
- Prefer native desktop OpenGL 3.3 first, with an independent graphics backend contract. Android uses OpenGL ES initially; Vulkan, Metal, Direct3D, WebGL/WebGPU and optional Raylib adapters are separate implementations as justified.
- Use platform-provided content, user data and cache paths; package manifests must not embed machine-specific paths. A mobile storage/stream provider is still needed.
- Add action-based input, touch controls, safe-area-aware UI, lifecycle pause/resume, suspend, device/context loss and resource restoration before mobile shipping.
- Support device capability profiles and budgets for memory, draw distance, LOD, texture size, frame pacing, battery and thermals. Avoid duplicating simulation logic between platforms.
- Windows and Android first; Linux next; macOS/iOS and web subsequently. Console SDKs, approval and certification are separate prerequisites. Android NDK/Gradle APK and AAB packaging, Apple signing and browser sandbox support remain future work.
- Validate independently on real devices. Existing Windows builds continue to use Raylib; no mobile build is claimed by 15J–K.
