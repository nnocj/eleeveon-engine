# Stage 09C increment 1
Adds grade-separated centerline crossing clearance enforcement to the shared road profiles, with a default 5.5 m free height and 0.5 m deck thickness. The upper profile is raised across a conservative crossing footprint and grade-limited. Shared endpoints are excluded. The first and last guardrail segments are omitted to open road mouths. All previous source and assets retained.

Tests: network profiles and road engineering standalone C++17 executables passed. Windows rendering and full regression not tested. Crossing detection is centerline-based; junction continuity after raising, terrain and pier clearance, guardrail junction gaps, and actual vehicle traversal need further work. Defaults are engine parameters, not external runtime settings yet.
