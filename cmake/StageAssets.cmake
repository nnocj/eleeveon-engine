# Stage Zevotu only; never merge inactive universe packages.
if(NOT IS_DIRECTORY "${SOURCE_ROOT}/shared/assets" OR NOT IS_DIRECTORY "${SOURCE_ROOT}/applications/worlds/universes/zevotu/assets")
 message(FATAL_ERROR "Missing shared or Zevotu assets")
endif()
file(MAKE_DIRECTORY "${RUNTIME_ROOT}/assets")
file(MAKE_DIRECTORY "${RUNTIME_ROOT}/assets/audio/custom")
file(COPY "${SOURCE_ROOT}/shared/assets/" DESTINATION "${RUNTIME_ROOT}/assets")
file(COPY "${SOURCE_ROOT}/applications/worlds/universes/zevotu/assets/" DESTINATION "${RUNTIME_ROOT}/assets")

# The installed application reads the same profiles as the source tree.
file(MAKE_DIRECTORY "${RUNTIME_ROOT}/configurations/profiles")
file(COPY "${SOURCE_ROOT}/configurations/profiles/base.cfg" "${SOURCE_ROOT}/configurations/profiles/zevotu.cfg" DESTINATION "${RUNTIME_ROOT}/configurations/profiles")

file(MAKE_DIRECTORY "${RUNTIME_ROOT}/universes/zevotu")
file(COPY "${SOURCE_ROOT}/applications/worlds/universes/zevotu/universe.json" DESTINATION "${RUNTIME_ROOT}/universes/zevotu")

# Runtime catalog is required by Worlds startup.
file(COPY "${SOURCE_ROOT}/applications/worlds/universes/zevotu/configuration" DESTINATION "${RUNTIME_ROOT}/universes/zevotu")
