# 13Q.2c — emergency cruise and direct pitch (partial)

Apply this cumulative Stage 13 archive over the prior Stage 13 baseline. No new asset dependencies. Existing launch and landing controllers are unchanged.

In Cruise mode, Ctrl+Shift+G, 9 opens the intercontinental preview. During airborne cruise:
- A switches automatic/assisted manual; P selects or deselects direct pitch and enters manual mode.
- Arrow keys command bank and climb (assisted) or pitch (direct); W/S adjust throttle.
- J/K retract/extend flaps in 25% increments. Extension is blocked above 80% of the profile's nominal cruise speed (provisional game envelope, not real aircraft Vfe).
- X shuts down or restarts engines. Restart needs fuel. Engine-off flight runs at normal time rate and uses lift, drag and gravity; automatic mode targets a controlled descent. Fuel exhaustion is recorded without freezing aircraft motion. Terrain clearance violations stop the preview; there is no emergency touchdown or survival simulation yet.
- The display shows engine status, flap position and an idealized local best-glide range (still air, current terrain elevation; not a safe route calculation).
- F7 cycles existing views.

Verification: rebuilt seven headless targets and ran CTest for z13_intercontinental, z13_arrival_preview, z13_departure_preview, z13_flight_presentation, z13_cruise_aerodynamics, z13_runway_aerodynamics, z13_emergency_flight. All seven passed. New tests cover four aircraft profiles, engine-off glides, restart, direct pitch, flap limits, and post-exhaustion motion. 198 registered tests; full suite and graphical Windows build not run.

Outstanding: automatic go-around, emergency landing site selection and contact, full manual takeoff/landing, crosswinds, individual engines, full rotational dynamics, main-world airport integration and operational scheduled flights. The intercontinental system remains an independent preview.
