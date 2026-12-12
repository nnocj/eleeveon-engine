# 15P.8D — Native aerospace migration slice

The native journey now exposes the existing `space::Flight`, `TransferExecution`, recovery planner, planetary data and recovery terrain through a portable SpaceSession, without Raylib. The original Worlds game loop and interface remain unchanged. All nine vehicle profiles use the existing launch coordinates; vehicle 7 uses the existing aerospace runway departure. Surface views, airframe, effects and the orbital view are simplified native renderings; visual scales are illustrative, not physical.

## Windows/MSYS2

```bash
cmake -S . -B build-native -G Ninja -DELEEVEON_BUILD_WORLDS=OFF -DELEEVEON_BUILD_NATIVE_GRAPHICS=ON
cmake --build build-native --parallel 1 --target eleeveon-native-journey eleeveon-native-space
./build-native/eleeveon-native-journey.exe
```

At Labadi, Q then 7 opens explicit quick travel to the aerospace centre; E boards from within 15 metres of the launch pad while walking. E or EXIT returns to the ground only before launch or at a safe landed land position. Failed missions require explicit R reset. Ocean recovery remains aboard the spacecraft; the legacy marine retrieval service has not been ported. Quick travel is disabled when aboard. Selecting a new vehicle or resetting the mission is explicit, not a physical servicing operation. The parked spacecraft, facilities and aerospace transitions are not yet visually equivalent to the original application.

Standalone preview: `./build-native/eleeveon-native-space.exe --vehicle 0` (0–8). E closes only when stopped, landed or failed; Esc closes the standalone window. The unified application's Esc opens its pause menu.

Controls: V vehicle selection, L automatic launch, Space manual launch, W/S throttle, Left/Right pitch, A/D yaw (manual only), G separate if reserve reached, T cycle 1/5/20 pacing (actual rate is guarded; automatic ascent above 1 km capped at 5x), K create orbital station, J rendezvous/dock or undock, P deploy satellite, N select destination, M request transfer, B request return, Tab Hunu system chart, R explicitly reset mission, E exit. Touch-compatible buttons are supplied; actual Android input adapter is not implemented.

Fuel is never replenished on transfer. Outbound affordability, round-trip warning, departure and capture burn accounting and return reserve come from legacy TransferExecution. Transfer presentation uses the existing paced analytic approximation. A lunar outbound mission can be affordable while return is not; the new interface cannot refuel at depots yet. R explicitly resets the mission; it is not in-world recovery. No claim of full interplanetary gameplay parity: surface descent/ascent, exploration, service vehicles, persistent saves, complex airframe visuals, original HUD and audio remain pending. The map displays moving planets on schematic logarithmic orbital radii, with Lumera named separately. The transfer cinematic is schematic; its underlying trajectory and fuel computations are unchanged.

## Acceptance

See ../verification/FOUNDATION-15P8D.md. Continue 15P.8E–G (unification and remaining features, original interface/visual and gameplay parity), 15P.9 performance, 15P.10 optional Raylib and 15P.11–15 Android. The eventual native desktop release must preserve the established original interface, not use these simplified test views as the final design.
