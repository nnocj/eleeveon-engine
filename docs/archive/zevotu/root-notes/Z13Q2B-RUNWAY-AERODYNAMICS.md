# 13Q.2b — Runway aerodynamics and guided flare

Apply this cumulative package over the existing Stage 12 baseline (or earlier Stage 13 cumulative updates). All paths from 13Q.2a are retained.

- Four aircraft profiles now calculate flap-dependent stall and rotation speeds using actual mass, altitude, density and Zevotu gravity. Runway acceleration uses thrust, aerodynamic drag, rolling resistance and wheel load; rotation requires lift sufficient to support the aircraft.
- Guided final approach uses longitudinal force balance, scheduled flaps, lift-limit rejection and a 280 m Hermite flare with continuous height/slope and nonzero touchdown sink. Landing speed includes a mass-dependent stall margin.
- Rollout uses spoiler lift reduction, wheel-loading-dependent braking and drag. Approach preflight estimates stopping distance with the same braking model. Runway contact is checked against the runway itself, not generic airport pavement.
- Exterior flap animation reflects the departure/final/rollout phase.

Verification: seven Linux headless targeted test executables passed; 12 passenger/cargo apron-to-apron scenarios passed, 4 force profile checks and 281 flare samples. CMake registers 197 tests. Existing assertions unchanged.

Limitations: climb and glide path geometry remain guided/kinematic, repositioning is still simplified; fuel rates for these phases remain provisional, not integrated engine fuel flow. Dry runway, no wind, no direct manual rotation or flare, no emergency diversion or go-around controller. Rejected approach is a stopped preview, not an airborne safety maneuver. No Windows graphical compile, FPS or complete regression suite verification. Ordinary main-world airport travel and scheduled traffic still pending. Continue with 13Q.2c direct control surfaces/emergency dynamics, 13Q.3 main-world integration and 13Q.4 operational scheduling.
