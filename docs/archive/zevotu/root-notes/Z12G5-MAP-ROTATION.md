# 12G.5 — Surface atlas rotation

Baseline: installed 12G.4. This is a new-only drop-in. No flight, recovery or navigation trajectory physics changed.

## Controls

- Left drag: pan when Rotate is off.
- Right drag horizontally: rotate at any time.
- Rotate button: toggle left-drag and wheel/two-finger-scroll rotation.
- Angle slider: select 0–359 degrees; [ and ] refine by one degree.
- North: reset orientation only. R resets the view (zoom, centre, orientation).
- Wheel: zoom when Rotate is off. Shift+wheel: rotate. +/- zoom independently of the Rotate mode.
- Two-finger twist: supported when the platform supplies two distinct raw touch points. Windows precision touchpads may only expose scrolling to Raylib; use Rotate mode plus two-finger scrolling or Shift+scroll on those devices.
- Middle-click route pin and Home recenter remain available where previously supported.

Full-screen surface and underground maps share the same rotation. The spacecraft surface map shares that view. The independent minimap and universal map retain their existing behaviour. Place names remain upright; rotation-aware culling includes all four viewport corners.

Testing: map viewport (including rotation, inverse transforms, pin positions, culling and touch angle continuity), map cartography, navigation map and controls compiled and passed with assertions enabled; map UI interaction tested with mocked Raylib calls. Windows graphics and actual touchpad events have not been tested in this environment.
