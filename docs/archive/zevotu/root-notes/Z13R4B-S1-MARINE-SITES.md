# Stage 13R.4b / 13S.1 — Marine sites and harbour foundation

Apply the cumulative Stage 13 ZIP over the latest Stage 12 baseline. All earlier Stage 13 file paths are retained. No new external assets or libraries.

## Explore
In Cruise, Ctrl+Shift+G, 0 opens the marine survey. 5 selects the deep submarine, 6 the cascade approach, 7 the island research ferry. W/S thrust, A/D steering; Q/E target depth in submarines, H sonar, L lighting, B emergency ballast, T time scale. Tab opens the existing shared GPS map; F searches by name or category, Enter sets the waypoint, Tab or Esc resumes the survey. Underwater GPS reception is disabled; the map uses the known simulated vehicle position rather than claiming a satellite fix. The waypoint is persisted by the existing shared GPS system.

Search terms include `waterfall`, `harbour`, `ferry berth`, `rock arch`, `underwater discovery`, `wreck`, `hydrothermal`, `island`, `lake`, `river`. Three individual offshore islands, five existing discoveries, rock arch, harbour and berth and cascade have exact catalogue coordinates. Discovery waypoints retain elevation. Markers appear at relevant zoom scales.

The cascade foam sheet and spray follow the sampled 18 m river grade. This is a bounded visual approximation, not a fluid solver. The deep rock arch has a traversable opening with three conservative solid boxes and a roof, not an extensive excavated cave. The harbour pier extends from the island shore, with five solid supports and deck. The 17 m electric ferry profile has 900 kWh capacity, nominal terminal speed 9 m/s, a conservative 10 m obstacle envelope and 3 m seabed clearance. These are fictional prototype specifications. This remains an independent survey, not a scheduled transport service or a connected port with walkable interiors.

## Verification
CMake configured/generated 208 tests. The following 11 targeted headless tests passed: z12_marine_recovery, z13_global_geography, z13_terrain_stream, z13_terrain_lod, z13_global_navigation, z13_departure_preview, z13_marine_environment, z13_airport_expansion, z13_marine_dynamics, z13_deep_freshwater, z13_marine_sites. New test checks 63 cascade samples, 61 clear arch positions, five pier supports, 2000 ferry movement steps, blocked pier approach and a simulated submarine transit initialized at arch depth. No graphical build, frame-rate test or full suite run was performed. Remaining: actual cave systems, better water optics, dynamic maritime traffic, docking, passengers, walking port connections, cargo ships and economy.
