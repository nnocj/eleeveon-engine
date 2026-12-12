# Stage 13Z.1d — Recovered Starship mechanical assembly

Apply over the existing project. Cumulative Stage 13 archive retains all previous files, including Hunu, Kasoa, Niiman, Veyra and the language/lore documentation.

## Operation
1. Complete the Starship tower recovery and disembark. Complete both upper-stage and booster servicing independently. Use the existing Booster Service Access and upper-stage service controls.
2. Lower the upper stage onto its carrier and dispatch the local transfer and onward transfer to Starship Launch-side Assembly Bay.
3. Search GPS for Starship Assembly Observation Point (3140,1575 m). From there use Shift+E and Enter to request assembly. Both stages must be fully serviced, the booster grounded at its recovery/launch pad, and the upper stage received at the launch-side bay.
4. Observe the overhead gantry. The upper-stage anchor rises at 0.4 m/s to 50 m absolute altitude, crosses approximately 60 m at 0.6 m/s above the existing recovery tower, then lowers at 0.25 m/s to 25.86 m. The existing carrier remains at the bay. Coordinates follow the actual booster contact position. No fuel is consumed or created by assembly.
5. The resulting state is mechanically seated, not cleared for flight. The safety interlock pauses motion when the player, traffic or pedestrians obstruct the operation; stage inconsistency interrupts the assembly.

## Tests
CMake Debug headless: z13_stack_assembly, z13_upper_handling, z13_booster_service newly built; five existing regression executables (z12_terminal_service, z12_terminal_tow, z12_inland_transport, z12_starship_capture, z13_booster_world) also passed. 8/8 selected tests, 219 registered tests. New test uses an actual Starship mission, landing burn, recovery, service, transfer, 2,941 assembly steps, fuel conservation, safety holds, failure interlock, and GPS observation point. No Windows/raylib graphics build or full-suite verification in this environment.

## Boundaries / next
Gantry is simplified game-scale infrastructure, not a real engineering design. Assembly uses a prescribed swept path and live actor clearance, not a full structural/cable dynamics or collision solver. The gantry and stage coupling are visual primitives; no permanent collision geometry or physical latching mechanics. Assembly state is session-local. Flight state remains landed, returning and separated, preventing automatic relaunch. Stage 13Z.1e must add safe crew access, ascent/launch handover retaining actual serviced propellant, physical launch stack visual consistency, and repeated-mission tests. Do not mark relaunch complete yet.
