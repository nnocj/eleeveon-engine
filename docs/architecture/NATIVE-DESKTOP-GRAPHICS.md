# Native desktop graphics (15P.1–15P.3)

The independent `eleeveon_engine` target contains a portable drawing command list and camera/projection calculations. It still builds without a display, GL, X11 or Raylib. Opt in to `eleeveon_native_graphics` with `ELEEVEON_BUILD_NATIVE_GRAPHICS=ON`. This target owns a small GL 3.3 core shader renderer, vertex buffer and vertex array, depth test and alpha blending. It dynamically resolves GL functions from the active OS context. The Win32/WGL and Linux X11/GLX adapters use native system APIs. This is not a new GPU driver.

## Build

```bash
cmake -S . -B build-native -G Ninja -DELEEVEON_BUILD_WORLDS=OFF -DELEEVEON_BUILD_NATIVE_GRAPHICS=ON
cmake --build build-native --parallel 1 --target eleeveon-native-demo
./build-native/eleeveon-native-demo
```

Windows: use MSYS2 UCRT64 and append `.exe`. Linux: X11 development headers/library and an OpenGL runtime with a GLX 3.3 core context are needed (e.g. libx11-dev and Mesa/driver packages). XWayland may work but is untested. No Raylib is needed for this demo. Graphics target defaults OFF to keep normal game builds unchanged.

Demo: three colored 3D boxes, grid, orbit camera and 2D overlay. Left/Right or A/D orbit; Up/Down zoom; Escape or window close exits. The camera slowly orbits without input. Resizing recomputes projection; focus loss clears input. This uses the shared portable input actions. Single window and context, same owning thread, destroy renderer before window. Keyboard events are a small subset; touch/controller/mouse OS adapters remain pending.

Run actual pixel test with `./build-native/eleeveon-native-demo --smoke` (append `.exe` on Windows); requires a working display. Configure with `-DELEEVEON_TEST_NATIVE_GRAPHICS=ON` to register it in CTest. It checks clear color, a 2D overlay, perspective and depth occlusion with framebuffer reads. It is not a GPU benchmark.

## Boundaries

The original primitive path implements vertex colors and fixed face shading. 15P.4–5 adds native textured meshes, directional lighting and procedural heightfields; see [native surfaces](NATIVE-SURFACES.md). It does not yet implement `ModelBackend`, load GLB files, draw text, or replace the legacy Worlds renderer. Draw order matters for transparent surfaces. There is no general transparent-object sorting, scene graph, editor, or audio implementation. GL matrix conventions are column-major right-handed view with OpenGL clip space. Public draw types do not reference GL or platform types. Shader and OS context code are isolated in `backends/`.

The native backend is a desktop foundation, not Android support. Future ES/Vulkan/Metal backends should implement the drawing interface and preserve platform-independent simulation logic. Windows code has not been compiled or run in the Linux validation environment. Existing game build and runtime are unchanged; native demo is an additional target. Raylib remains required by the existing graphical Worlds application.
