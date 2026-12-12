# Stage 13Q.2a — force-based intercontinental cruise

Apply the cumulative archive over the Stage 12G.7 baseline or any earlier Stage 13 cumulative release. No separate dependencies or save-data changes. This is still the isolated intercontinental preview (Ctrl+Shift+G, 9), not main-world airline operations.

## Changes
- Four provisional aircraft force profiles: loaded mass (empty/operating mass plus remaining fuel), wing area, parasitic and induced drag, maximum lift coefficient, engine thrust or propeller power.
- Uses Zevotu's existing pressure, temperature and altitude-dependent gravitational model. Lift and gravity determine flight-path changes; thrust, drag and gravity determine acceleration; bank generates coordinated turn rate. Aircraft mass decreases with fuel consumption.
- Auto mode uses course, altitude and speed feedback, with bank limits, low-speed recovery assistance and thrust reduction on overspeed. Assisted manual: left/right command bank, up/down command climb/descent, W/S change the throttle setting (release to hold throttle). Private propeller climb command is limited to 4.5 m/s to reflect its weaker engine. T time acceleration remains auto-only in cruise. A switches auto/manual; F7 selects chase/cockpit/cabin/GPS view.
- Cockpit adds throttle, load factor, estimated angle of attack, bank-adjusted stall speed and warnings. Aircraft visual attitude follows the model in cruise.
- Fuel is consumed according to thrust relative to a calibrated full-load cruise reference; existing nominal planning burn is unchanged. Fuel exhaustion ends the preview at the computed fractional step. Existing terrain-clearance stop and arrival boundary remain in place.

## Verification
New headless test covers four full-load equilibrium trims, eight left/right turns, four induced stalls and four automatic recoveries (within 360 simulated seconds), bank and mass effects on stall speed, altitude-dependent density and gravity, throttle, overspeed, mode continuity and fuel exhaustion. Four existing intercontinental/arrival/departure/presentation regression executables also passed without changing their assertions. Existing twelve passenger/cargo gate-to-apron cases remain successful.

## Limits / next steps
This is a provisional coordinated-turn point-mass model, not six-degree-of-freedom aircraft dynamics. Manual flight is assisted, not direct elevator/aileron/rudder actuation. Stall is approximated using requested lift versus maximum clean-wing lift; no detailed airfoil post-stall data. No wind, Mach effects, flaps/gear aerodynamic model, runway ground physics or realistic engine-out glide. Departure and arrival still use the previously tested kinematic controllers. Fuel exhaustion stops the preview rather than simulating a forced landing. The planning fuel envelope is unchanged and not a guarantee under arbitrary manual manoeuvres. Full main-world integration and schedules still pending. Raylib graphical/Windows build and full suite were not run here. Continue 13Q with aerodynamic takeoff, approach/flare and rollout, actual airport handoff, and operational air traffic.
