# Native lunar exploration and fuel service

The native SpaceSession reuses the original DestinationDescent, DestinationAscent, LunarMissionService, SurfaceExploration and OrbitalFuelTender models. No original Raylib application files are changed. The native journey and standalone native space application share this implementation.

## Controls
- Launch the default capsule using L; T cycles simulation pace (1, 5, 20). N cycles destination (initially Lumera), M requests transfer from stable orbit.
- Y requests orbital tender or surface depot service; Y again cancels an active tender. H initiates predicted-safe powered lunar landing from captured lunar orbit.
- C exits the landed spacecraft or boards again within three metres while grounded. W/S walk, A/D turn, Space jumps. F selects a suit while boarded. Oxygen and battery are finite.
- U begins predicted-safe powered lunar ascent while boarded. Y requests orbital fuel after ascent; B initiates return transfer when affordable, and B again from Zevotu orbit requests atmospheric recovery. R explicitly resets the mission.
- Equivalent on-screen controls are available. Tab toggles the system map.

## Verification
Linux native OpenGL 3.3 via Mesa/Xvfb: 34 registered tests, all passed. The native space test covers nine launch vehicles, docking and recovery, rejected underfunded return, lunar tender with stock decrement, powered landing, EVA movement and oxygen use, rejected boarding outside range, boarding, surface depot stock limits, ascent, orbital resupply and return capture at Zevotu. The framebuffer smoke test renders launch, orbit, system map, lunar descent and EVA. Existing ground, school, aviation and navigation regression tests remain enabled.

## Boundaries
EVA is a bounded local equatorial survey approximation (120 m in each horizontal direction from the spacecraft), not a continuous planetary terrain system; the 3D geometry is procedural, and the orbital tender is a relative-motion service model rather than a separately piloted craft. Robotic industry advances with simulation time via the existing inventory model, not visible mining machinery. The surface depot respects the original ascent-fuel target; the tested fully refuelled capsule required no additional surface fuel. Suit exhaustion prevents locomotion. Mission state, stock and EVA are not saved to disk; other planetary landing/ascent, full original UI and graphical parity, and Windows/Android physical-device verification remain pending.
