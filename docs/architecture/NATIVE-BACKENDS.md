# Native technology and optional backends

Decision: Eleeveon Engine owns its public interfaces and gradually develops native implementations. Raylib is retained as a compatibility backend; it is not to be a mandatory dependency of the final engine. Current graphical Worlds still requires it. We will use operating system and GPU APIs rather than reimplementing drivers, and may retain optional third-party libraries where useful. New core code must be headless-testable and use native engine types.

| Phase | Deliverable |
|---|---|
| 15E–F | Native math, units, Cartesian frames, components, scheduling (this package) |
| 15G–I | Astronomical, geographic and environmental models independent of graphical types; geodetic/planetary frame providers |
| 15J–K | Asset interfaces and renderer-facing native types; isolate Raylib behind compatibility adapters while migrating Zevotu data |
| 15L–M | Transportation and domain simulation APIs with native math and context providers |
| 15N–O | Portable lifecycle, storage, clock, input and device profile foundation delivered; native window/event and audio device adapters pending in 15P |
| 15P.1 | Native Windows/WGL and Linux/X11/GLX window/context adapters and OpenGL 3.3 backend delivered; Linux virtual display tested, Windows pending |
| 15P.2 | Initial native 2D colored triangles, lines and rectangles delivered |
| 15P.3 | Initial native 3D colored primitives, perspective camera and depth testing delivered |
| 15P.4 | Basic configured materials, PPM textures and directional lighting delivered; shadow mapping pending |
| 15P.5 | Static OBJ meshes and local heightfields delivered; GLB, large-world streaming and optimization pending |
| 15P.6 | Initial native panels, bitmap labels, buttons, checkbox, sliders and desktop pointer/keyboard events delivered; full UI/editor pending |
| 15P.7 | Initial PCM16 WAV mixer, stereo positioning and native ALSA/waveOut adapters delivered; realtime audio and physical-device verification pending |
| 15P.8 | Initial native regional, authored Averon ground and civil flight previews delivered; full ground/flight parity, spaceflight, audio and full UI migration pending |
| 15P.9 | Compare backend correctness, visual output, performance and memory on target hardware |
| 15P.10 | Make Raylib optional for the full Worlds application; retain explicit compatibility selection |

Each replacement must work before its corresponding legacy dependency is removed. Do not claim a backend is supported until it is executable and tested. Vulkan, Direct3D and additional platforms can be added later if justified. Aim for independently linkable libraries as interfaces stabilize; do not create empty modules merely to anticipate future names. Maintain an inventory of direct third-party calls and licences during extraction. Scientific engineering accuracy requires independent numerical verification and is separate from game realism.

## Cross-platform extension

| Phase | Additional deliverable |
|---|---|
| 15J–K | Portable logical asset IDs, graphics model adapter, package staging |
| 15L–M | Platform-independent transportation and domain modules |
| 15N–O | Input actions, touch, device capability/storage/lifecycle contracts |
| 15P.11 | Android native platform integration |
| 15P.12 | OpenGL ES backend |
| 15P.13 | Touch controls and responsive mobile UI |
| 15P.14 | Memory, battery and thermal budgets |
| 15P.15 | Android APK/AAB packaging; initial playable Zevotu regional preview on real phones, expand toward desktop parity |
| 15P.16 | Linux platform and packaging |
| 15P.17 | macOS/iOS integration (Metal and Apple toolchain) |
| 15P.18 | WebAssembly and browser backend |
| 15P.19 | Real-device cross-platform regression tests |

Console integration follows with approved SDK access and certification. See [portable assets and runtime](PORTABLE-ASSETS-AND-RUNTIME.md). No new operating system support is claimed until tested.

See [native desktop graphics](NATIVE-DESKTOP-GRAPHICS.md) for current build instructions and boundaries.

See [native surfaces](NATIVE-SURFACES.md) for the 15P.4–5 implementation.

See [native UI and audio](NATIVE-UI-AUDIO.md) for 15P.6–7.

See [native regional gameplay and Android acceptance](NATIVE-WORLDS-REGIONAL.md) for 15P.8A.

See [15P.8B authored Averon surface preview](NATIVE-WORLDS-AVERON.md).

See [15P.8C native civil aviation preview](NATIVE-WORLDS-FLIGHT.md).

See [native aerospace and interface parity requirements](NATIVE-WORLDS-SPACE.md) for 15P.8D.

15P.8E–F.1: [native GPS, ground checkpoints and desktop HUD](NATIVE-JOURNEY-NAVIGATION.md) delivered as a partial migration. Complete original interface and gameplay parity remain required before Raylib becomes optional for the full game.
