# 15P.8G.4B.2C — Native atmospheric survey slice

An uncrewed 120 kg survey payload can be deployed from a captured destination orbit using X / PROBE. One probe per mission. X switches the camera between the carrier and probe, and T selects time pace. The carrier remains in its existing idealized circular parking orbit. Deployment requires an eligible destination and a vehicle with sufficient rated payload capacity. The probe uses a dedicated idealized one-shot deorbit motor (up to 500 m/s); carrier mass is conservatively unchanged and carrier propellant is not consumed. The probe is expendable, not recoverable, and not a crewed lander.

The reusable `AtmosphericProbe` model integrates the body-relative position and velocity with central gravity and semi-implicit atmospheric drag. Its fictional isothermal profiles reference the authored Kasoa pressure/temperature and a 1-bar reference radius for each gas/ice giant. A parachute deploys at the configured speed/pressure thresholds. A simple dynamic-pressure limit and elapsed-time limit end telemetry on failure. Giant surveys end at 200 kPa, not a surface. Kasoa contact is accepted below 20 m/s, with no crew EVA. The terminal probe view uses native geometry and telemetry; the local cloud/ground background is schematic, not a resolved atmospheric terrain model. No heat-transfer/ablation, wind, rotation, parachute structural simulation, detailed atmospheric chemistry or full carrier atmospheric drag. Existing 200 km destination parking orbits are idealized, including at giant planets. No real aerospace validation is implied.

Space checkpoint v2 appends probe state and view, retaining v1 load compatibility. The unified journey envelope remains unchanged. Active surveys block conflicting landing, fuel-service and transfer actions. Terminal probe results persist. Reset explicitly starts a new mission.

## Tests (Linux, native OpenGL 3.3 under Xvfb/Mesa)

- `native_probe_tests`: Kasoa ground contact (9.2 MPa, ~5.2 m/s); Kavoran, Seravon, Velthar, Otheryn, Asteron, Eryndor reach the 200 kPa limit. All seven use explicitly labelled practice orbit scenarios, not full outbound transfers. Tests cover rejected crewed landings, single deployment/view toggling, carrier fuel and orbital energy invariants, active/completed checkpoint roundtrip, deterministic continuation and v1 migration.
- `native_kasoa_probe_framebuffer` and `native_kavoran_probe_framebuffer`: orbit, probe deployment and terminal native framebuffer checks.
- Full configured native test run: 41/41 passed. Existing legacy source is unchanged; no new legacy regression run or physical Windows/Android test.

Training: `eleeveon-native-space --practice-body 1` (Kasoa), `--practice-body 4` (Kavoran); press X then T twice for 20x. In normal gameplay, first capture the eligible destination orbit using existing fuel-budget-limited transfer system. Normal transit to all seven destinations is not verified here.

Remaining: crewed dense-atmosphere vehicle, Kasoa EVA-capable equipment, Nivarek ascent/fuel capability, high-altitude giant orbit modeling, deployable balloon/aircraft survey systems, fully rendered atmospheric environments and original gameplay parity. Next: native performance profiling and optimization may proceed in parallel with these outstanding features.
