# Package 01B4
Cumulative over 01AB3. Extract into project root, overwrite files; no deletions.
J toggles experimental heading/altitude/airspeed assistance while airborne, engine on, above 30 m AGL and at least 28 m/s. Manual flight inputs, throttle keys, engine shutdown, low altitude, stall or damage disengage it. Notebook shortcut remains available outside aircraft. Controller uses existing physics, not position teleportation.
14 standalone C++17 tests compiled and passed: flight_assist, aircraft_physics, airport_operations, airport_passengers, airport_audio, airport_bilingual, aviation_lighting, flight_presentation, road_surface, road_barriers, road_clearance, road_junction_solver, vehicle_physics, vehicle_controller.
No full graphical build or Windows flight verification. Flight assist closed-loop tuning is unverified. Dynamic runway coordination, holding/go-around and ATC audio remain outstanding; road tests are isolated, not gameplay verification. Map unchanged.
