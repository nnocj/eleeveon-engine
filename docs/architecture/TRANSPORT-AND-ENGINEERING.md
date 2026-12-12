# 15L–15M: reusable transport and domain models

Native C++17, no Raylib or universe dependency. `eleeveon/transport/Transport.hpp` provides SI motion, environmental gravity/flow/density, a straight-road integrator, prescribed aircraft and marine forces, ideal rocket burn and an energy store. `eleeveon/engineering/Engineering.hpp` provides elementary DC series, lumped thermal, steady orifice, axial bar and ideal rotary joint models. They are independent functions; this is not a coupled multiphysics solver. The existing assembly registry is unchanged.

The legacy aircraft dynamic-pressure and spacecraft propellant equations now delegate to `physics/ForceLaws.hpp`, with identical expressions. Existing full driving, flight, watercraft, orbit and landing controllers remain legacy; native examples do not replace them. No gameplay assets were changed.

## Model registry and configuration

`engineering/ModelCatalog.hpp` exposes model IDs, labels, domains, limitations and parameter IDs, labels, SI units, initial values and bounds. The same metadata generates the typed config schema and validates edits before evaluation. Cross-field constraints are checked by the individual solver. This is a small editor-facing catalog, not a visual editor or generic component graph. All fields are required (inheritance works through existing `extends`); defaults describe supplied examples, not implicit overrides. Units are fixed SI labels for this catalog, not arbitrary unit parsing. Returned outputs are named SI values. The CLI lists, describes and runs the models.

```sh
cmake -S . -B build-engine -G Ninja -DELEEVEON_BUILD_WORLDS=OFF
cmake --build build-engine --parallel 1
ctest --test-dir build-engine --output-on-failure
./build-engine/eleeveon-model.exe list
./build-engine/eleeveon-model.exe describe road
./build-engine/eleeveon-model.exe run road simulations/transport/profiles road
./build-engine/eleeveon-model.exe run circuit simulations/engineering/profiles circuit
./build-engine/eleeveon-model.exe run rocket simulations/transport/profiles rocket
```

Linux executable names omit `.exe`. All supplied profiles are under `simulations/transport/profiles` or `simulations/engineering/profiles`.

## Accuracy and constraints

Road uses fixed 100 Hz explicit speed integration on a prescribed slope and trapezoidal distance, with rolling and braking resistance. Extreme parameter combinations need additional stability checks; no steering, wheel contact, suspension or collisions. Aircraft is an instantaneous prescribed-attitude force calculation, not full aircraft dynamics. Marine is a drag/thrust calculation, not hydrodynamics. Rocket uses an ideal finite mass burn (no gravity or atmospheric loss). Energy is an ideal energy budget with constant efficiency. Series circuit is DC and ideal; zero total resistance rejected. Thermal is a single uniform body with constant coefficients. Orifice is steady incompressible flow. Bar is linear elastic, no failure/buckling. Joint is kinematic, no torque. These models are teaching and prototyping foundations, not certified engineering tools. General circuits, constraints, rigid-body mechanics, coupled domains, numerical convergence and experimental validation remain future work.
