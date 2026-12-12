# Eleeveon Engine foundation roadmap

| Phase | Scope | Status |
|---|---|---|
| 15A | Repository cleanup and initial Worlds restructure | Delivered; user confirmed Windows build |
| 15B | Parent platform migration; Worlds application separation | Delivered, Windows verification pending |
| 15C | General typed configuration, inheritance and validation | Foundation delivered |
| 15D | Profiles, module dependencies and simulation lifecycle | Foundation delivered; legacy Worlds adapter, independent clock |
| 15E | Entity and component composition, typed references | Foundation delivered: typed assembly and standalone mechanical proof |
| 15F | Native math, units, Cartesian reference frames, time and scheduling | Foundation delivered; dynamic/geodetic frames and legacy migration pending |
| 15G | Astronomical configuration | Foundation delivered: typed catalogs and native test-particle orbits |
| 15H | Planetary and continental configuration | Foundation delivered: spherical frames, approximate footprints; detailed terrain migration pending |
| 15I | Regional and location configuration, standalone environments | Foundation delivered: local placement and inherited conditions; full runtime migration pending |
| 15J | Reusable asset and material management | Portable asset resolver and model backend/cache delivered; native mesh/material loaders pending |
| 15K | Migrate existing Zevotu runtime properties into providers | First runtime bridge delivered: atmosphere and orbital phases; full geography and physics migration pending |
| 15L | Reusable transportation systems | Initial native road, aircraft force, marine drag, rocket and energy models delivered; legacy controller migration pending |
| 15M | Mechanical, electrical, thermal, fluid, structural and robotics module interfaces | Elementary standalone models and inspectable catalog delivered; coupled solvers and validation pending |
| 15N | Independent simulations without a universe | Standalone mechanical session with pause/resume/stop delivered; broader solver lifecycle pending |
| 15O | Persistence, checkpoints, recording and playback | Point-mass checkpoint/replay and portable storage, input and device profile foundations delivered; Worlds integration pending |
| 15P | Native rendering/platform/audio/input/UI and optional Raylib backend | 15P.1–7 initial desktop implementation and 15P.8A–D native regional, authored Averon surface, civil flight, unified journey and aerospace preview slices delivered; 15P.8E–F.1 GPS/minimap, ground checkpoints, familiar HUD and short audio cues delivered (basic materials, OBJ, terrain, UI and audio); complete Worlds migration, shadow maps, GLB and realtime audio pending; Linux virtual-display/null-audio verified, Windows pending |
| 15Q | Application and content package management | Planned |
| 15R | Eleeveon Worlds launcher and library | Planned |
| 15S | Earth and Solar System, Greenland starting region | Planned |
| 15T | Eleeveon Studio visual development environment | Planned; schema-driven model metadata foundation delivered; see Studio roadmap |
| 15U | Purchasing, licensing, device activation and offline policy | Planned |
| 15V | Integration, optimization and release testing | Planned |

Preserve all existing Zevotu behaviour while extracting actual reusable systems. Existing aviation, space exploration, regional ground gameplay, civilization and navigation work remains on the roadmap. Do not equate config metadata with implemented physical simulation. Engineering applications need validated solvers, not merely graphical realism.

Native technology independence is a long-term research direction, not a production release prerequisite. See [native backend roadmap](architecture/NATIVE-BACKENDS.md). 15P.8F.2 delivers named-place search, v3 ground checkpoints, more cameras, shared landing guidance and regional airport presentation. 15P.8G.1 restores all five civil-flight pace selections, terrain-aware accelerated cruise, fast descent and weather-aware cruise limits; next: further 15P.8G parity (continuous audio, full weather, terrain and mission persistence); outstanding advanced rendering features remain on the roadmap. See [portable assets and runtime](architecture/PORTABLE-ASSETS-AND-RUNTIME.md) for active migration boundaries and cross-platform requirements.

See [transport and engineering models](architecture/TRANSPORT-AND-ENGINEERING.md) and [Eleeveon Studio roadmap](architecture/STUDIO-ROADMAP.md).

See [sessions and portable platform](architecture/SESSIONS-AND-PORTABLE-PLATFORM.md).

See [native UI and audio](architecture/NATIVE-UI-AUDIO.md).

See [native regional migration and playable Android acceptance](architecture/NATIVE-WORLDS-REGIONAL.md).

See [native Averon migration](architecture/NATIVE-WORLDS-AVERON.md).

See [15P.8D native aerospace](architecture/NATIVE-WORLDS-SPACE.md).

See [15P.8E–F.1 navigation and persistence](architecture/NATIVE-JOURNEY-NAVIGATION.md).

See [15P.8F.2 native interface verification](verification/FOUNDATION-15P8F2.md).

15P.8G.2: native journey day/night and precipitation presentation, shared environmental sound loops, persistent native audio output and ground/flight time continuity. See [verification](verification/FOUNDATION-15P8G2.md). Next: remaining terrain, infrastructure, interiors and original gameplay parity (15P.8G.3).

15P.8G.3A: authored underwater road and graded portals, native tunnel traversal, elevated-road barrier checks, nearby original building archetypes, deterministic cached vegetation and terrain colour variation. Both walking and driving traversals pass in both directions. See [verification](verification/FOUNDATION-15P8G3A.md). Next: remaining ground detail, interiors, traffic and infrastructure parity (15P.8G.3B), then planetary exploration and mission persistence (15P.8G.4).

15P.8G.3B (school slice): Old City School, continuous doorway traversal, two classrooms, reusable window/door/furniture parts and seated camera/stand interaction. See [verification](verification/FOUNDATION-15P8G3B-SCHOOL.md). Remaining ground parity and other interiors are pending.

15P.8G.4A: native Lumera powered descent, bounded local surface EVA, orbital tender and surface depot, suit resources, powered ascent and return transfer. See [verification](verification/FOUNDATION-15P8G4A.md). Active mission checkpoints and other planetary surfaces remain pending.

15P.8G.4B.1: native planetary landing, EVA and ascent expanded to six additional worlds. See [verification and boundaries](verification/FOUNDATION-15P8G4B-PLANETS.md). Active aerospace mission persistence, specialized dense-atmosphere vehicles, Nivarek departure capability and giant-atmosphere exploration remain outstanding.

15P.8G.4B.2A (user-prioritized terrestrial tours): thirteen geographically anchored native tour starts across six continents, including Averon rainforest, desert, highlands, lake and riverbank; GPS search, streamed walking/driving, scenic geometry and ground checkpoint restoration. See [verification](verification/FOUNDATION-15P8G4B2-TOURS.md). Next: active aerospace mission persistence, specialized planetary vehicles and remaining gameplay parity. Fast travel is explicit; overland/marine links from the authored archipelago are still pending.

15P.8G.4B.2B (mission persistence slice): versioned native aerospace checkpoint through the unified journey pause menu and `--load`, preserving the ground anchor, parked aircraft, mission physics, transfer/service/industry state and EVA resources. See [verification](verification/FOUNDATION-15P8G4B2B-MISSION-CHECKPOINTS.md). Specialized spacecraft for Kasoa/Nivarek and giant atmosphere exploration remain pending, followed by native optimization and Android integration.

15P.8G.4B.2C (uncrewed atmospheric survey slice): native deployable probe for Kasoa and six giants, body-specific approximate pressure/drag dynamics, terminal telemetry, camera toggle, versioned mission persistence. See [verification and limitations](verification/FOUNDATION-15P8G4B2C-ATMOSPHERIC-PROBES.md). Crewed Kasoa and Nivarek exploration, specialized atmospheric flight and remaining original visual parity are still outstanding. Begin 15P.9 performance work without declaring these features complete.

15P.9A: [native performance and diagnostics](verification/FOUNDATION-15P9A-NATIVE-PERFORMANCE.md) delivered. Render terrain sample reuse, regional vertex reuse, exact minimap cache, bounded draw-list allocation recycling, 30/60 FPS caps and CPU frame timing. Continue 15P.9 with target-device profiling and graphics submission optimization; do not treat CPU-only benchmarks as game FPS or full parity.

15P.9B: native GPU upload grouping and bounded texture cache, plus reference-renderer lighting optimization and campus/map corrections delivered in the cumulative drop-in. Actual Windows GPU performance is unverified.

15P.10: [optional Raylib build selection](architecture/OPTIONAL-RAYLIB.md), independent native launch and backend-neutral atlas placement/collision regression delivered. Full graphical and gameplay parity and reference Windows compilation still require verification; do not remove the reference executable. 15P.10A is the optional-backend foundation. 15P.10B begins native scenery parity: shared terrain palette, stitched exterior terrain ring, wider building visibility, foundations and native vegetation geometry. Native parity phases 15P.10C–H and in-game backend switching are paused. Continue with 15P.11 Android integration using Raylib, followed by OpenGL ES compatibility, mobile controls, mobile optimization and the playable APK. 15P.10B is a scenery increment, not a claim of full asset or regional parity.

15P.11 Android platform foundation: same Raylib Worlds game source, Android NativeActivity shared-library target, Gradle project, arm64 API 26+ baseline, app-private asset staging and host regression tests. See [Android platform setup and limits](../packaging/android/README.md). Native research remains paused. Android SDK/NDK compilation, device lifecycle testing and real APK are not yet verified. 15P.12 adds shared GLSL ES 100 shader variants, with conservative mobile budgets and fallbacks.

15P.12 mobile graphics increment: shared desktop/ES2 shader bodies for water, material lighting and shadow maps; ES2-safe vegetation fallback and adaptive Medium initial profile. Four programs compiled and linked under Mesa in each API context; five selected host regressions passed. Full Raylib compilation, device rendering, asset/geometry compatibility and performance remain unverified. Next: 15P.13 mobile controls and responsive UI, then 15P.14 device resource optimization and 15P.15 actual APK acceptance.

15P.13 mobile touch-control foundation: shared simulation and contextual Android input adapter, map gestures, basic virtual keyboard, host tests. Actual phone input and responsive layout require device acceptance.

15P.14 mobile resource policy: Android-only frame caps, thermal and low-memory budgets, lifecycle-aware audio and touch handling. Seven selected host tests passed; full Android and Windows compilation and actual performance remain unverified. Next 15P.15 APK/USB deployment. Keep Raylib production-only; independent backend research paused. Ecosystem divisions: Eleeveon Hub, Eleeveon Applications, Eleeveon Studio, Eleeveon Engine. Worlds is one application, not the engine's scope.

15P.15 deployment increment: checked Gradle build, APK asset/signature validation, USB selection and device compatibility checks, data-preserving ADB install and launch, log collection. Real Android APK and device acceptance still outstanding (SDK/NDK/Gradle/ADB unavailable on host). Continue 15P.16–19 platform/SDK organization and testing, 15Q Eleeveon Hub, 15R Eleeveon Applications including Worlds, 15S Earth package foundation, 15T Eleeveon Studio. Maintain one Raylib production application and general-purpose Eleeveon Engine; preserve native research without requiring it for production. All packages cumulative until Studio; never mark physical-device acceptance complete without evidence.

15P.16 desktop packaging foundation: generic local application manifest, checksum validation, independent install/list/launch/uninstall, staged update and rollback, Windows release sealing, Linux staging script. See [application packaging](architecture/APPLICATION-PACKAGING.md). Windows and Linux real builds and signed distribution remain outstanding; macOS is schema-only and Android remains APK-based. Next: 15P.17 shared application services (paths, settings, logs, lifecycle and integration), 15P.18 engine SDK organization, 15P.19 platform acceptance. Keep Eleeveon Hub, Eleeveon Applications, Eleeveon Studio, Eleeveon Engine distinct and extensible beyond Worlds.

15P.17–18: shared application services and independently installable portable core SDK delivered. 15P.19: consolidated platform check runner, production-first CI and global map regression correction; Linux headless initial suite 247/248, corrected chart retest passed. Actual Windows Raylib compilation, Android APK and physical-device acceptance remain outstanding. See [platform acceptance](verification/PLATFORM-ACCEPTANCE.md). Next: 15Q Eleeveon Hub, then 15R Eleeveon Applications/Worlds library, 15S Earth content package, 15T Eleeveon Studio. Preserve Raylib production and inactive native research.

15Q.1: independent Python Hub CLI and shared catalog/actions foundation, using the existing package manager. Four official divisions in order; manifest-driven discovery of arbitrary applications; local install, verify, launch and explicit removal. Eight Hub tests and eleven packaging tests passed on Linux. No graphical Hub or production installer yet. Next 15Q.2 graphical Hub interface, then 15Q.3 management/distribution integration. See [Hub developer preview](../hub/README.md).

15Q.2: lightweight graphical Eleeveon Hub using Tkinter and the existing CLI service/package manager. Four official navigation sections, searchable local library, catalog directory picker, compatible package installation/replacement, payload verification, launch and confirmed data-preserving removal. Worker thread keeps UI responsive and serializes actions within one Hub. Five real-Tk integration tests, eight CLI tests, eleven package-manager tests and two platform-runner tests passed under Linux. Windows GUI, production installer, catalog persistence and signed/online distribution remain outstanding. Next: 15Q.3 management and distribution integration.

15Q.3: persistent per-library local catalog settings, GUI/CLI catalog management, script-based per-user Windows Hub installation separate from managed apps, and verified application shortcut creation/removal for the default Windows library. Linux management fixtures 9/9, existing Hub 8/8, package manager 11/11, real Tk 5/5, platform runner 2/2. Windows COM calls mocked; actual Windows install/shortcuts and gameplay and phone acceptance remain outstanding. Next 15R Eleeveon Applications and Worlds universe selection, then 15S Earth universe/content packaging and 15T Studio. Raylib remains sole production game backend.

15S.2: Earth independent environment catalog with Sun, eight planets, Moon, coarse continental regions and six city anchors, existing engine orbital/geographic queries, separate local content staging, and non-playable launch guard. C++ Earth catalog test and 90 discovered Python tests passed on Linux. Earth is not a graphical game; no real-world terrain or ephemeris. See [Earth foundation](universes/earth/OVERVIEW.md). Next: 15T.1 Eleeveon Studio application foundation. Preserve all cumulative updates, Raylib production, and the four official ecosystem divisions.
