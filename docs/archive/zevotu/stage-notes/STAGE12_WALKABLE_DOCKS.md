Stage 12 walkable dock increment

Shared pier footprint and deck elevation used by renderer and player ground support. Boarding requires proximity to pier end; disembark returns to pier end. Road vehicles excluded. Ocean swimming and drift excluded on pier footprint. Standalone maritime test compiled with g++ -std=c++17 -Iinclude and passed. Graphical compilation, full regression and actual traversal not tested. Transfers remain instantaneous; no gangway or railing collision.

Changed files:
include/eleeveon/engine/MaritimeTransit.hpp
src/rendering/SceneSimulation.cpp
src/rendering/MaritimeRenderer.inl
src/rendering/Scene3D.cpp
src/Game.cpp
tests/test_maritime_transit.cpp