# 15P.8G.2 – Native environmental presentation and streaming audio

## Delivered
- The native journey uses the existing regional weather field and sky palette, tints depth-tested world geometry for daylight/cloud/haze, and inserts bounded screen-space rain/snow particles before the HUD. GPS and menu colors are unchanged.
- Ground time advances at 60 simulation seconds per real second of ground simulation. Flight uses its actual simulated clock; boarding, disembarking and aircraft recovery preserve that epoch. Time-of-day selection in MENU cycles Auto, Day and Night (lighting override only; physical weather continues normally).
- The native audio worker loads the existing shared ambient, wind, rain and engine WAV files and mixes continuous loops and UI cues with bounded, smoothed voice gains. SOUND mutes the mix; opening a menu fades environmental voices. Device initialization failure leaves the simulation usable. Linux ALSA and Windows waveOut persistent stream adapters are provided, the latter double-buffered.

## Verification
Linux build: native graphics and native audio enabled, Worlds legacy build disabled. `MESA_GL_VERSION_OVERRIDE=3.3 xvfb-run -a ctest --test-dir /tmp/e15p-core --output-on-failure -j4`: 33/33 passed. Includes actual framebuffer tests, six-airport arrival transitions, day/night and precipitation/HUD isolation, loop gain updates, time continuity on boarding/exit, and a ten-block ALSA null-device test. Windows compilation, physical GPU/speakers and Android unverified.

## Boundaries
Native preview only; original Raylib executable source unchanged. Rain/snow are screen effects; haze is uniform rather than depth-based fog. No dynamic cloud meshes, shadows, wet road physics, actual flight wind forces, airport announcements or dedicated rocket audio. The clock is not serialized in ground checkpoint v3 and is not synchronized to aerospace mission time. Day/night override is session-local. Audio uses `shared/assets` relative to repository root. Full native visual and gameplay parity remains pending.
