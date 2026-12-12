# Lesson 02 — Terrain and engine boundaries

A height field maps horizontal coordinates (x,z) to elevation y. Labadi atlas coordinates are scaled by 0.1 into scene coordinates. The new sampler uses distance to the coast and smoothstep t²(3−2t) to fade land height to zero at the shore. Gaussian hills use h exp(−2[(x−cx)²+(z−cz)²]/r²). Bruku's illustrative peak is near atlas (8480,2100). These are authored prototype parameters, not surveyed geography.

A triangle mesh approximates the continuous height field. Each triangle is recursively divided into four smaller triangles; vertices are sampled from the height field. The fixed atlas mesh is cached on first use. The renderer draws the triangles and samples elevation for roads, building centers and player/camera. Sampling the analytic field is not exactly the same as interpolating the rendered mesh; future physics should share the actual collision surface.

The terrain sampler is standard C++ and has no raylib dependency. This is the first small step toward an engine boundary. The current hill parameters still belong to Labadi and will later become data. Raylib remains responsible for drawing.

Exercises: change hill height and radius; observe the effect of smoothstep; compare camera views; run the terrain tests; inspect the difference between analytic height and mesh interpolation.

Limitations: Cruise atlas only; story-local areas remain flat. No gravity, jump, slope constraints, bridge decks, tunnels, terrain collision or mesh streaming yet. Roads and buildings are approximations. The fixed fan topology assumes the existing near-convex coast outlines. The cached mesh must be invalidated if coast data becomes editable. Windows rendering and performance need verification.
