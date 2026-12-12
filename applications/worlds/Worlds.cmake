# Legacy include spellings retained during the migration.
include_directories("${CMAKE_CURRENT_SOURCE_DIR}/engine/include"
 "${CMAKE_CURRENT_SOURCE_DIR}/applications/worlds/universes/zevotu/include"
 "${CMAKE_CURRENT_SOURCE_DIR}/applications/worlds/include"
 "${CMAKE_CURRENT_SOURCE_DIR}/engine/include/eleeveon/engine"
 "${CMAKE_CURRENT_SOURCE_DIR}/applications/worlds/universes/zevotu/include/eleeveon/engine")
include(cmake/UniverseAssets.cmake)
add_library(zevotu_core applications/worlds/universes/zevotu/src/World.cpp engine/src/Persistence.cpp
 engine/src/core/GameplaySystems.cpp engine/src/physics/Physics.cpp engine/src/world/RoadNetwork.cpp
 engine/src/movement/WorldSystems.cpp engine/src/ai/WorldSystems.cpp
 engine/src/interactions/WorldSystems.cpp engine/src/economy/WorldSystems.cpp
 engine/src/environment/WorldSystems.cpp engine/src/missions/WorldSystems.cpp
 engine/src/social/WorldSystems.cpp engine/src/core/WorldSystems.cpp)

add_executable(zevotu_tests tests/test_world.cpp)
add_executable(zevotu_system_tests tests/test_systems.cpp)
target_link_libraries(zevotu_system_tests PRIVATE zevotu_core)
add_test(NAME systems_tests COMMAND zevotu_system_tests)
target_link_libraries(zevotu_tests PRIVATE zevotu_core)
add_test(NAME world_tests COMMAND zevotu_tests)
# Atlas validation remains available on machines without Raylib.
add_executable(campus_atlas_tests tests/test_campus_atlas.cpp applications/worlds/universes/zevotu/src/AtlasData.cpp)
target_link_libraries(campus_atlas_tests PRIVATE eleeveon_engine zevotu_core)
add_test(NAME campus_atlas_tests COMMAND campus_atlas_tests "${CMAKE_CURRENT_SOURCE_DIR}/applications/worlds/universes/zevotu/assets/world/atlas")
if(ELEEVEON_REFERENCE_ENABLED)
 set(ZEVOTU_GAME_SOURCES applications/worlds/launcher/src/main.cpp applications/worlds/launcher/src/Game.cpp engine/src/rendering/Scene3D.cpp
  engine/src/rendering/TerrainRenderer.cpp engine/src/rendering/RoadRenderer.cpp engine/src/rendering/BuildingRenderer.cpp engine/src/rendering/ActorRenderer.cpp engine/src/rendering/EnvironmentRenderer.cpp engine/src/rendering/SceneSimulation.cpp engine/src/rendering/WeatherRenderer.cpp engine/src/rendering/LightingRenderer.cpp engine/src/rendering/GraphicsRenderer.cpp applications/worlds/universes/zevotu/src/Environment.cpp applications/worlds/universes/zevotu/src/Atlas.cpp
  engine/src/SpriteLibrary.cpp)
 if(ANDROID)
  add_library(zevotu SHARED ${ZEVOTU_GAME_SOURCES} backends/platform/android/AndroidRuntime.cpp)
  target_include_directories(zevotu PRIVATE "${ANDROID_NDK}/sources/android/native_app_glue" "${CMAKE_CURRENT_SOURCE_DIR}/backends/platform/android")
  target_compile_options(zevotu PRIVATE "$<$<COMPILE_LANGUAGE:CXX>:-include>" "$<$<COMPILE_LANGUAGE:CXX>:${CMAKE_CURRENT_SOURCE_DIR}/backends/graphics/raylib/MobileInput.hpp>")
  target_link_options(zevotu PRIVATE "-Wl,-u,ANativeActivity_onCreate" "-Wl,--no-undefined")
  target_link_libraries(zevotu PRIVATE android log EGL GLESv2 OpenSLES atomic dl)
 else()
  add_executable(zevotu ${ZEVOTU_GAME_SOURCES})
 endif()
 target_include_directories(zevotu PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/backends/graphics/raylib")
 find_package(Threads REQUIRED)
 target_link_libraries(zevotu PRIVATE eleeveon_engine zevotu_core raylib Threads::Threads)
 set_target_properties(zevotu PROPERTIES OUTPUT_NAME "eleeveon-worlds" RUNTIME_OUTPUT_DIRECTORY "${ELEEVEON_RUNTIME_DIR}")
 if(NOT ANDROID)
  add_dependencies(zevotu stage_universe_assets)
 endif()
 if(WIN32)
  enable_language(RC)
  configure_file(packaging/windows/eleeveon-worlds.rc.in ${CMAKE_CURRENT_BINARY_DIR}/zevotu.rc @ONLY)
  target_sources(zevotu PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/zevotu.rc backends/platform/windows/BrandedCaption.cpp)
  target_link_libraries(zevotu PRIVATE advapi32)
 endif()
endif()
include(cmake/Tests.cmake)

add_executable(worlds_profile_tests tests/test_worlds_profile.cpp)
target_link_libraries(worlds_profile_tests PRIVATE eleeveon_engine)
add_test(NAME worlds_profile_tests COMMAND worlds_profile_tests "${CMAKE_CURRENT_SOURCE_DIR}/configurations/profiles")

if(NOT ANDROID)
 add_executable(android_asset_stage_tests "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_android_asset_stage.cpp")
 target_include_directories(android_asset_stage_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/backends/platform/android")
 add_test(NAME android_asset_stage_tests COMMAND android_asset_stage_tests "${CMAKE_CURRENT_BINARY_DIR}/android-asset-stage-test")
endif()

if(NOT ANDROID)
 add_executable(world_shader_source_tests tests/test_world_shaders.cpp)
 target_link_libraries(world_shader_source_tests PRIVATE eleeveon_engine)
 add_test(NAME world_shader_source_tests COMMAND world_shader_source_tests)
endif()

if(NOT ANDROID)
 add_executable(zevotu_touch_router_tests tests/test_touch_router.cpp)
 target_include_directories(zevotu_touch_router_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/engine/include")
 add_test(NAME zevotu_touch_router_tests COMMAND zevotu_touch_router_tests)
 add_executable(zevotu_tilt_steering_tests tests/test_tilt_steering.cpp)
 target_include_directories(zevotu_tilt_steering_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/engine/include")
 add_test(NAME zevotu_tilt_steering_tests COMMAND zevotu_tilt_steering_tests)
endif()

if(NOT ANDROID)
 add_executable(road_topology_index_tests tests/test_road_topology_index.cpp)
 target_include_directories(road_topology_index_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/engine/include")
 add_test(NAME road_topology_index_tests COMMAND road_topology_index_tests)
 add_executable(mobile_vehicle_glazing_tests tests/test_mobile_vehicle_glazing.cpp)
 target_include_directories(mobile_vehicle_glazing_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/engine/include")
 add_test(NAME mobile_vehicle_glazing_tests COMMAND mobile_vehicle_glazing_tests)
 add_executable(mobile_world_loading_tests tests/test_mobile_world_loading.cpp)
 target_include_directories(mobile_world_loading_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/engine/include")
 add_test(NAME mobile_world_loading_tests COMMAND mobile_world_loading_tests)
 add_executable(mobile_performance_tests tests/test_mobile_performance.cpp)
 target_include_directories(mobile_performance_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/engine/include")
 add_test(NAME mobile_performance_tests COMMAND mobile_performance_tests)
endif()

if(NOT ANDROID)
 foreach(mode desktop touch)
  add_executable(${mode}_compact_presentation_tests tests/test_desktop_compact_presentation.cpp)
  target_include_directories(${mode}_compact_presentation_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/engine/include")
  if(mode STREQUAL "touch")
   target_compile_definitions(${mode}_compact_presentation_tests PRIVATE ELEEVEON_TOUCH_TEST)
  endif()
  add_test(NAME ${mode}_compact_presentation_tests COMMAND ${mode}_compact_presentation_tests)
 endforeach()
endif()
