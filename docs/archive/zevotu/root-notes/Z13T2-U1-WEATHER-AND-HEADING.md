# Stage 13T.2–U.1 — Regional weather physics and GPS heading

Apply this cumulative Stage 13 drop-in over the latest Stage 12 baseline. Hunu remains the official stellar name. All previous Stage 13 paths are preserved.

## Implemented
- Player-controlled intercontinental flights sample the regional wind field at the actual aircraft coordinates and the flight's start epoch plus simulated elapsed time. Automatic cruise compensates for crosswind; manual cruise does not cancel drift. Air-relative aerodynamic speed and ground speed remain distinct. Existing arrival and departure controllers remain unchanged.
- Marine surveys use their start epoch plus simulated elapsed time for tide and weather, with bounded wind-related wave amplitude and surface drift. Submerged wind drift decays with depth. Coastal autopilot compensates for the same modeled current and drift as the vessel. Water clearance includes the modified wave envelope. The water renderer uses the local vessel wave scale for its bounded mesh.
- Walking in continental surveys is slowed modestly in wet and snowy conditions. No snow accumulation or road-vehicle friction changes yet.
- Global GPS player arrows use the projected local true-heading vector, including rotated and panned charts. Integrated for main-world surface GPS, continental walking, marine surveys and the intercontinental flight map. Underground GPS still falls back to a point. This is not yet a full heading-up navigation mode or all-map redesign.
- Existing calm-weather headless simulation remains supported; interactive flight and marine previews explicitly enable regional weather. The autonomous airline operations simulator still uses its separate calm-weather clock.

## Verification
Compiled and executed 12 Linux C++17 test executables with assertions enabled: weather_physics, regional_weather, departure_preview, cruise_aerodynamics, emergency_flight, flight_safety, marine_dynamics, deep_freshwater, maritime_operations, marine_sites, global_chart, global_navigation. All passed. New test: 180 heading projections, 12 apron-to-apron journeys with wind-enabled cruise (existing guided takeoff/landing), and 5,051 coastal movement steps. CMake configuration/generation succeeded; 211 registered tests. The graphical Windows executable and the full test suite were not run here.

## Outstanding
Wind effects on actual takeoff and landing, weather-dependent braking, road/rail traction, snow accumulation, storm hazards, global time synchronization, visual weather validation, and benchmarking. The current weather forcing is approximate, not computational fluid dynamics. Existing isolated surveys and incomplete cross-continent terrain integration remain limitations.

## Stage 14 accepted direction
Build an intelligent multimodal route planner on the persistent geographical waypoint system. Search by named site or category (gorge, dam, estuary, volcano, river, airport, harbour, etc.). Consider real infrastructure connections, available owned/rented/public vehicles, fuel/range, cost, schedules, weather and access constraints. Offer fastest, economical and scenic routes. Combine walk, road, railway, sea, air and space legs; route via actual airports and launch centres when appropriate. No invented routes or teleporting in ordinary gameplay. Display completed and remaining route geometry, distance, ETA, current leg, transfer point and orientation. Allow deviations, rerouting, pausing and cancellation. Distinguish heading, ground track and camera facing; support optional heading-up maps. Add educational field-trip itinerary mode with explicitly separate acceleration. All significant new locations should be in the searchable GPS catalogue.
