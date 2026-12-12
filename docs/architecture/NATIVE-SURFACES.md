# Native surfaces and terrain — 15P.4–5 foundation

`Surface.hpp` contains platform-neutral RGBA images, UVs, meshes, materials and a directional light. `Surface.cpp` decodes bounded P6 PPM textures, builds checkerboard images, imports static Wavefront OBJ geometry (positions, UVs, normals, positive and negative indices; convex polygon fan triangulation), and generates Cartesian heightfields with smooth finite-difference normals. `loadMaterial` loads typed config with inherited values using the existing config system and resolves an optional texture through the portable asset resolver. The sample `brick.cfg` is editable without recompilation. A mesh is positioned using the engine's own rigid transform and positive uniform scale. Geometry is in metres by convention, OBJ uses bottom-left UV origin; image bytes are top-first.

The native OpenGL shader now interpolates normals and samples texture colors, with ambient + Lambert directional illumination. Unlit geometry and 2D overlays still use the original behavior. Texture objects and buffers are released before the window context. This backend uses a single reusable GPU texture slot and immutable shared image handles; changing textures requires upload, and geometry is expanded and streamed each draw. This is deliberately an initial implementation, not a high-performance renderer. Indexed GPU buffers, batching/instancing, persistent texture caches, mipmaps, advanced materials, PNG/JPEG/glTF/GLB, animation, shadow maps, large-world terrain streaming, collision integration and full Worlds migration remain outstanding. OBJ MTL, concave faces and skinning are not supported. Alpha sorting is still caller responsibility. Shader lighting is basic RGB diffuse, not physically based or color-managed. The current desktop renderer does not support Android yet.

## Run

```bash
cmake -S . -B build-native -G Ninja -DELEEVEON_BUILD_WORLDS=OFF -DELEEVEON_BUILD_NATIVE_GRAPHICS=ON
cmake --build build-native --parallel 1 --target eleeveon-native-surface
./build-native/eleeveon-native-surface simulations/graphics/native-surface
```

On Windows use MSYS2 UCRT64 and append `.exe`. The demo uses a static imported hangar, a procedural terrain grid, a textured material and a lit box. Left/Right orbit, Up/Down zoom, Escape exits. Append `--smoke` to verify actual pixels (requires display). For Blender interoperability export triangulated OBJ with normals and UVs; prepare P6 PPM textures separately and configure them with a material file. Native demo remains separate from the existing graphical Worlds application.
