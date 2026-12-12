# 13Z.2 — Robotic fuel industry foundation

Install on top of the 13Z.1e relaunch package (and the previously applied regional-weather API fix). Only new and modified files are included. No mission or celestial IDs are changed.

## Gameplay
- F10 in the aerospace view toggles the industrial telemetry panel. It follows the selected destination in the destination picker, the current transfer destination during travel, or Zevotu in home orbit. Ctrl+F10 remains reserved for existing window behavior.
- Autonomous mining fleets extract finite local feedstock, refine it into a generic usable propellant mixture, store it in tanks and launch autonomous cargo batches to replenish orbital depots. Gas-giant service regions are supplied by modeled satellite mining, not a mine on the gas giant itself.
- Each simulation day runs delivery, refinery-to-cargo transfer, refining and extraction in that order. Freshly extracted material cannot arrive in orbit on the same day. A full depot blocks cargo arrivals; bounded upstream storage eventually stops mining. Lumera's surface depot shares the site's refined output.
- Y retains existing orbital tender and Lumera surface-depot controls and safety checks. No propellant is added in transit. The initial orbital stock (500,000 kg per region) and Lumera surface stock (200,000 kg) are commissioned reserves, preserved for compatibility. After consumption, new deliveries replenish them from finite deposits, not a reset.
- The existing surface exploration view renders a representative drill, refinery, storage tanks and two robotic haulers near the landing zone; visuals use local terrain height and distance culling. These are representative animated objects, not independently simulated agents or collision obstacles.

## Scope and limits
Production advances with the existing aerospace mission clock, including accelerated transfers. It does not advance during ground play, paused UI, or across application restarts. Inventory survives mission resets and recovered-stack relaunch within the same running session; no disk persistence yet. The simulated cargo stage uses a one-day minimum dispatch-to-arrival interval and bounded storage, not actual launch/landing trajectories or cargo vehicles orbiting independently. Material composition, refinery energy, hauling routes, detailed industrial buildings/collision and satellite-specific mine locations remain future physical-world work. Surface exploration remains limited by the existing landing/survey system; this package does not implement new planetary landings.

## Verification
Native C++17 tests passed: z13_robot_fuel_industry, z12_orbital_fuel, z12_lunar_landing and z13_relaunch. The new test exercises material conservation, finite extraction, blocked/full storage, delivery delays, surface restocking, long time jumps, and actual tender transfer. Windows/raylib graphical compilation, FPS, full test suite and in-game facility interaction have not been verified.
