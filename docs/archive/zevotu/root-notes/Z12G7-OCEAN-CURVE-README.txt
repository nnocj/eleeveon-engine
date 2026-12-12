Stage 12G.7 — Curved ocean splashdown visuals

Files included
- src/rendering/Scene3D.cpp
- src/rendering/PlanetaryHorizon.inl

What changed
- Ocean-return capsule recovery now uses a local curved-ocean mesh centred on the capsule.
- The nearby water remains usable and readable, but the distant sea now falls away with planetary curvature.
- Standard map-centred ocean rendering remains unchanged for normal ground, road, and non-ocean scenes.

Apply
- Extract into the current Zevotu project root and overwrite the files.
