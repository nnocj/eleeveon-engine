# 15L–15M verification

Linux native C++17, Release build, Ninja. Fresh independent build with ELEEVEON_BUILD_WORLDS=OFF: all 13 registered tests passed, including model profiles, analytic and conservation checks, invalid inputs, road and circuit CLI demos. Separate Worlds headless build: five targeted tests passed (vehicle_physics_tests, watercraft_physics_tests, aircraft_physics_tests, space_vehicle_tests, z13_civil_flight_world). Not a full Worlds regression run. No graphical Windows build or actual hardware gameplay was tested.

Default demo outputs: road distance 187.897544578 m, speed 36.6665796962 m/s after 10 s; circuit current 2 A, voltage drops 4 V and 8 V, power 24 W; rocket uses 100 kg, leaves 0 kg, ideal delta-v 2079.44154168 m/s. Model tests also cover all 10 supplied profiles and elementary analytic results. The two legacy equation call-site changes use equivalent expressions. See architecture documentation for model limitations.
