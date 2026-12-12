# Eleeveon Studio

Studio is the planned visual development application on Eleeveon Engine, separate from Worlds. Developers should be able to create and configure simulations from single components to full universes, inspect/edit properties, compose assets and run previews without editing code for routine operations. Use the same schemas/validators as the runtime. Do not allow invalid configurations to silently overwrite working projects. Keep stable IDs, serialization, transactional edits, undo/redo, headless tests and platform-neutral paths in mind during all engine work. Blender remains the external detailed model authoring tool.

15L–M delivers the first native transport/engineering model catalog with inspectable labels, units, defaults and ranges. CLI `eleeveon-model describe MODEL` demonstrates the inspector data. The future GUI must consume the same metadata; do not duplicate validation rules. This is not yet a scene editor, visual scripting system or GUI.

| Phase | Deliverable |
|---|---|
| 15T.1 | Studio application shell |
| 15T.2 | Projects and templates |
| 15T.3 | Scene hierarchy and schema-driven inspector |
| 15T.4 | Interactive 2D/3D viewport |
| 15T.5 | Transform and placement tools |
| 15T.6 | Asset library and Blender workflow |
| 15T.7 | Universe and planetary editors |
| 15T.8 | Terrain, roads and settlement tools |
| 15T.9 | Building and vehicle editors |
| 15T.10 | Component graph and visual node editor |
| 15T.11 | UI and action-based controls editor |
| 15T.12 | Story, event and behaviour editor |
| 15T.13 | Simulation preview and debugging |
| 15T.14 | CPU/GPU/memory profiling |
| 15T.15 | Cross-platform build manager |
| 15T.16 | Undo, redo, autosave and recovery |
| 15T.17 | Extensions and developer SDK |

Phase ordering may be adjusted to deliver small useful editor tools before the full Studio shell. Use native renderer and platform interfaces; Raylib remains optional in the target architecture. Windows and Android are initial priorities for application deployment, while Studio initially targets desktop development.
