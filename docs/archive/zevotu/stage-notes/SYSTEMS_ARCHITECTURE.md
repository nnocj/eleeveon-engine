# Systems architecture — implemented and target

Current code: `WorldState` owns the canonical state. `World` performs operations and generates journal entries. `Game` owns raylib UI only. `Persistence` serializes the C++ world. This layer split avoids tying core gameplay rules to raylib.

**Current entities**: Character (id, role, home, simple schedule, familiarity, trust, knowledge, memories); Player (position, money, story, content, learning, personality); Evidence; Appointment; Entry; Place; StoryProgress.

**Target modules as features grow** (not yet separately implemented): SimulationClock, CalendarService, NotebookService, PersonalitySystem, MemoryService, RelationshipGraph, EconomyService, AssetRegistry, EmploymentService, DialogueEngine, EvidenceGraph, MissionGraph, NavigationSystem, CrimeAndLawSystem, LearningModule, SaveMigrator, WorldEventBus.

**Rules:**
- Identity is stable; different missions refer to the same NPC ID.
- An NPC's private beliefs and actual truths are not sent to the investigation UI.
- Player trust/suspect labels reflect player decisions, not omniscient truth.
- Story data should eventually be loaded from versioned files; no separate NPC implementations per story.
- Simulating an NPC from a distance should be inexpensive but consistent with time and important events.
- All game-changing actions pass through shared rules and trigger journal/calendar/save updates.
- Keep rendering, input, story content and simulation separate for eventual Unreal adapter.
- Use tests for time rollover, appointments, economy, evidence, save integrity and story state.

**Known shortcomings of v0.3:** world setup and story triggers still live in C++ World.cpp; current simulated routines are short walking paths; no scenes/interiors/vehicles; simple SaveGame-like text format; no schema migration; placeholder 2D shapes; learning examples only; selected content profile doesn't filter violence.

## v0.4 environment pipeline
`Environment` owns objects read from each regional CSV. Game handles raylib inputs/rendering and World handles gameplay state. Camera follows state.position. Rendering is world-space; UI is screen-space.

Map is an overview of the current region; it is not yet a stitched two-country cartographic atlas.

Future modules should split building/vehicle/animal/road rendering, collision, pathfinding and biome transitions into separate services as they become complex.


## Vertical building types (future 3D compatibility)

The atlas defines `AtlasBuilding` IDs, 2D footprints, floor counts and estimated height in metres.
Old Site CBD and New Site City now support high-rise towers (16–64 floors), while
Labadi Beach has occasional high-rise apartment blocks. The existing office-tower
and apartment sprites remain the 2D illustrations. Exported Blender meshes can later
use these stable identifiers and dimensions; no 3D art is required now.

The pedestrian has circle-vs-building collision with axis sliding. Road clearance
is checked when buildings are generated. Traffic intersection controls and multi-level
3D bridge physics remain future work; no claim of completed driving AI is made.
