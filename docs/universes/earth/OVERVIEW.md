# Earth — 15S.2 catalog foundation

Earth is an independent non-playable universe within Eleeveon Worlds. This increment replaces the metadata-only foundation with a 25-node environment catalog: universe, system, Sun, eight planets, Moon, seven coarse continental regions and six example city anchors. The existing portable Eleeveon Engine catalog evaluates gravitational conditions, approximate orbits and spherical geographic frames; no independent rendering backend is introduced.

## Data and accuracy

Rounded physical parameters are based on the NASA planetary fact sheets (https://nssdc.gsfc.nasa.gov/planetary/factsheet/), NASA Moon fact sheet (https://nssdc.gsfc.nasa.gov/planetary/factsheet/moonfact.html), and JPL physical parameters (https://ssd.jpl.nasa.gov/planets/phys_par.html). Mean radii, mass, semimajor axes, approximate eccentricities, inclination and rotation-period magnitudes use SI units. Initial phases are deliberately illustrative, not current planetary positions or an ephemeris. The existing engine uses independent Keplerian test-particle orbits with a fixed Sun, not an N-body solution; it does not yet model ascending nodes, periapsis orientations, axial tilt in its rotation transform, or retrograde spin. Venus and Uranus rotation periods are stored as positive magnitudes with tilt metadata because the existing catalog rejects negative periods. Earth conditions are representative sea-level values, not real weather. Moon pressure is approximated as zero. Giant planets have no solid landing surface. Other moons, dwarf planets and minor bodies are outside this increment.

Continent ellipses are schematic coverage anchors and not actual coastlines or borders. Six cities are approximate geographic points, not built settlements. Antarctica is marked as not permanently inhabited in the coarse catalog, not as having no research stations. No geographical asset dataset or terrain mesh is included. Do not use the catalog for precision navigation or engineering decisions.

## Inspect using the existing engine

With a configured CMake build, build `eleeveon-environment` and `earth_environment_tests`. For example in MSYS2:

```bash
cmake --build build-worlds --parallel 1 --target eleeveon-environment earth_environment_tests
./build-worlds/eleeveon-environment.exe applications/worlds/universes/earth/configuration earth 86400
./build-worlds/eleeveon-environment.exe applications/worlds/universes/earth/configuration accra
ctest --test-dir build-worlds -R '^earth_environment_tests$' --output-on-failure
```

Executable suffix may be absent on Linux. The first command requires an already configured build directory. The CLI accepts any catalog node and optional elapsed seconds for orbiting bodies.

## Package separately (optional desktop format)

After creating the normal sealed release and splitting it as described in `ZEVOTU-15S1-UNIVERSE-CONTENT.txt`, stage the Earth foundation using the matching split shell's manifest version:

```powershell
py -3 scripts/stage_earth_content.py release/WorldsSplit/EleeveonWorlds release/WorldsSplit/EarthContent
```

In the split Worlds installation, select Earth and install/update content using the EarthContent directory. Existing content checks, update rollback and save isolation apply. Earth remains Planned and its Play button is disabled; no launch adapter exists and launching Earth will never silently start Zevotu instead. The normal bundled desktop release still contains only Earth metadata, not Earth catalog data. No Android changes in this phase.

## Acceptance

Linux: compiled the new C++ Earth test directly with the existing engine configuration/environment sources; passed. Existing environment CLI queried the Earth orbit and Accra anchor successfully. All 90 discovered Python tests passed under Xvfb, including four new tests of the real Earth catalog's package, checksum rejection, isolation and non-playable launch guard. Full C++ suite and Windows/Android builds not rerun. The CMake target is registered for the next integrated build.
