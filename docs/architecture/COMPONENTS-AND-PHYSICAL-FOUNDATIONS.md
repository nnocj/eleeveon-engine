# Components and physical foundations (15E–15F)

The independent C++17 engine provides native double-precision math, SI quantities, Cartesian reference frames, component assemblies and deterministic scheduling. All are usable without Raylib, Worlds, or a planetary model. No new third-party dependency is required. Existing Worlds systems continue through the legacy compatibility boundary; none of its physics or rendering has been replaced by this package.

## Native mathematics and reference frames

- `eleeveon/math/Math.hpp`: `Vec3`, `Quaternion`, `Transform`, `Mat4` (rigid affine matrix). Right-handed Cartesian convention; angles in radians; active quaternion rotation; column-major matrix storage. `parent * child` composes a child's local-to-parent transform with its parent's transform. Points translate; directions do not.
- `eleeveon/math/Frames.hpp`: named static frame trees, with optional independent roots. `between(from,to)` transforms coordinates from `from` to `to`. Parents must exist before children; duplicate IDs, missing parents, disconnected roots and invalid rotations fail. SI metre positions are the engine convention, not inferred from the frame. This is not yet geodetic conversion, a floating-origin renderer, or a dynamic rotating-frame dynamics solver.
- Math headers contain no platform or graphics API types. Native graphics backends can later adapt these values to their API. Legacy Raylib math must be migrated separately with regression checks.

## Physical quantities

`eleeveon/physics/Units.hpp` converts registered units to SI. Each quantity carries a dimension; incompatible units fail. Includes length, mass, time, angle, speed, acceleration, force, pressure, energy, power, voltage, current, resistance, absolute temperature and ratio. Absolute Celsius/Fahrenheit conversion uses offsets; temperatures below absolute zero fail. Temperature differences and dimensional algebra are not yet supported. This is a small validated unit registry, not a general symbolic unit parser. In new core code use SI for computation; convert at configuration and display boundaries.

## Entity and component composition

`eleeveon/components/Assembly.hpp` provides a registry of types, named entities, components and directed typed connections. Entities may be independent roots or children. Component identity is separate from type and owning entity. Each declared property has a dimension and SI range; values are required and validated. Ports are input or output and dimension-checked; one source per input, fan-out allowed. Assemblies reject duplicate IDs, dangling references, invalid ranges and incompatible connections. Type definitions are currently registered in C++, not dynamically loaded as code. The graph does not automatically solve physical conservation laws, bidirectional networks, algebraic loops or electrical circuits. Domain solvers must explicitly interpret connections.

Assembly v1 uses the existing strict `.cfg` loader, with explicit inheritance and whole-list replacement. All files are in one trusted local directory for this version:

```ini
# demo.cfg
schema_version=1
entities=bench,cart
components=motor,body
connections=drive
```

Entity file `bench.cfg` can be empty (root); `cart.cfg` has `parent=bench`. Entity parents appear first in the list. Component descriptor:

```ini
# body.cfg
entity=cart
type=point-mass
values=body-values
```

The property document has a real and a unit string for every declared property:

```ini
mass=2000
mass-unit=g
position=0
position-unit=m
velocity=0
velocity-unit=m/s
```

A connection file contains `source`, `output`, `target`, `input`, referencing component IDs and declared port names. Assembly identifiers are unique within their respective registries, not global across all domains. Entity containment does not imply configuration inheritance, frame attachment or a physical constraint. The graph is currently append-only, with no runtime deletion, serialization or automatic transform synchronization.

## Time and scheduling

`eleeveon/simulation/Scheduler.hpp` schedules single-threaded tasks at integer multiples of a base frequency (1–1000 Hz). Registration order is execution order at a shared tick. A task with period 6 at 60 Hz executes every 0.1 simulated seconds and receives `dt=0.1`. Registration ends when stepping starts. A callback failure faults the scheduler; partially executed updates are not rolled back. Time is based on integer ticks, independent of wall time and rendering. This standalone scheduler coexists with the older Session clock; migrating Session and Worlds scheduling is later work. No general pause/replay, adaptive integrator, or real-time acceleration policy yet.

## Standalone mechanical proof

`simulations/mechanical/constant-force` contains two experiments: `demo` (2 kg, specified as 2000 g), `heavy-demo` (4 kg via inheritance). Both connect a 10 N constant-force source to a point mass initially at rest. `eleeveon-components` validates the assembly and schedules the one-dimensional point-mass model. With 120 steps at 60 Hz, expected results are 10 m and 10 m/s for the first; 5 m and 5 m/s for the second. The solver integrates constant acceleration exactly per step; it excludes drag, contact, friction and constraints. It demonstrates configuration, components, units and scheduling, not a validated industrial vehicle solver.

```bash
cmake -S . -B build-engine -G Ninja -DELEEVEON_BUILD_WORLDS=OFF
cmake --build build-engine --parallel 1
ctest --test-dir build-engine --output-on-failure
./build-engine/eleeveon-components simulations/mechanical/constant-force demo 60 120
./build-engine/eleeveon-components simulations/mechanical/constant-force heavy-demo 60 120
```

Use `.exe` on Windows. No window is expected. The existing Worlds executable and release location remain unchanged.
