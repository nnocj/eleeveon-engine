# Package 01B (partial), cumulative with 01A
Extract over the project root, replacing matching files. No deletions. Reconfigure CMake and rebuild using the existing UCRT64 toolchain.
Adds a live two-flight airport information overlay, timed text announcements, and player flight instruments (heading, indicated airspeed, altitude, vertical speed, pitch and bank). Retains 01A lighting. The airport board uses the existing deterministic schedule, not a new dispatch system. No map changes.
Standalone Linux g++ tests passed: flight_presentation, airport_operations, airport_passengers, aviation_lighting, aircraft_physics. Full graphical build and Windows gameplay not verified.
Outstanding: audible announcements and spatial audio, dynamic runway conflict management with player aircraft, go-around guidance, autopilot, graphical artificial horizon, road/vehicle gameplay regression verification and remaining Stage 13 integration. This is not completion of all Package 01 requirements.
