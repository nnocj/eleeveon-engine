# 13T.1 — Hunu and regional weather foundation

Cumulative over 13S.3. The star is renamed Hunu, including the universal map and relevant Stage 13 documentation. No stellar, planetary or spacecraft constants changed.

RegionalWeather.hpp samples a continuous analytic weather field from latitude, longitude, altitude and simulated epoch. It uses Zevotu's existing orbital year, 24-hour rotation, axial tilt, elevation and moisture. Temperature, seasonal solar elevation, daylight, clouds, precipitation, winds, visibility and biome labels are available. Permanent ice and existing terrain are unchanged. Weather is illustrative and not meteorologically validated.

Continental survey: dynamic sky colour, daylight shading, visibility haze, rain/snow overlay, climate/biome HUD. Marine survey: weather sky and surface precipitation, wind/condition readout; underwater precipitation is not drawn. Aircraft preview: weather sky/haze and chase precipitation, cockpit visibility/wind readout. Survey weather uses the world calendar epoch; marine and flight previews add their own elapsed time. Clocks are not yet unified. Up to 100 simple precipitation particles per frame; no new assets or dependencies. Weather does not yet modify aircraft or vessel forces, runway friction or ecology; these are intentionally untouched. Existing ordinary gameplay climate remains unchanged.

Verification: Debug headless build, 22,620 regional samples plus antimeridian, polar season, solar time and altitude checks; targeted existing planetary climate, marine dynamics, maritime operations and departure tests passed. No full graphical build or FPS verification, no full suite run. CMake registers 210 tests.

Install over existing Stage 12 and/or Stage 13 tree using the cumulative ZIP. Preserve saves. Build via ZEVOTU_OPT=-O1 bash make-windows-release.sh.
