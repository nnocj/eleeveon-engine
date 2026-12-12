# Android uses the same Worlds sources as desktop, with Raylib's Android platform.
# Pin a known source release; FetchContent's source override supports offline builds.
include(FetchContent)
set(PLATFORM Android CACHE STRING "Raylib platform" FORCE)
set(OPENGL_VERSION "ES 2.0" CACHE STRING "Android graphics API (GLSL ES 100 compatibility)" FORCE)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "Link Raylib statically into the activity" FORCE)
set(BUILD_EXAMPLES OFF CACHE BOOL "Disable Raylib examples" FORCE)
set(BUILD_GAMES OFF CACHE BOOL "Disable Raylib games" FORCE)
set(WITH_PIC ON CACHE BOOL "Position independent Raylib" FORCE)
FetchContent_Declare(raylib GIT_REPOSITORY https://github.com/raysan5/raylib.git GIT_TAG 5.5 GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(raylib)
if(NOT TARGET raylib)
 message(FATAL_ERROR "Android requires the Raylib source target")
endif()
