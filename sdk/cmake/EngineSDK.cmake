# Publish only the audited portable core; Worlds and experimental backend APIs stay private.
include(CMakePackageConfigHelpers)
add_library(Eleeveon::Engine ALIAS eleeveon_engine)
set_target_properties(eleeveon_engine PROPERTIES EXPORT_NAME Engine)
if(ANDROID)
  return() # APK build does not install an SDK.
endif()
set(_sdk_headers
  application/Services.hpp assets/Assets.hpp audio/Audio.hpp
  components/Assembly.hpp config/Configuration.hpp
  engineering/Engineering.hpp engineering/ModelCatalog.hpp
  environment/Environment.hpp graphics/Draw.hpp graphics/Models.hpp graphics/Surface.hpp
  input/Actions.hpp input/TouchRouter.hpp math/Frames.hpp math/Math.hpp
  physics/ForceLaws.hpp physics/PointMass.hpp physics/Units.hpp
  platform/Platform.hpp platform/Window.hpp simulation/MechanicalSession.hpp
  simulation/Scheduler.hpp simulation/Simulation.hpp transport/Transport.hpp ui/UI.hpp
  engine/ResourceLifecycle.hpp)
foreach(_header IN LISTS _sdk_headers)
  get_filename_component(_dir "${_header}" DIRECTORY)
  install(FILES "${PROJECT_SOURCE_DIR}/engine/include/eleeveon/${_header}"
    DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}/eleeveon/${_dir}" COMPONENT EngineSDK)
endforeach()
set(_sdk_config_dir "${CMAKE_INSTALL_LIBDIR}/cmake/EleeveonEngine")
install(TARGETS eleeveon_engine EXPORT EleeveonEngineTargets
  ARCHIVE DESTINATION "${CMAKE_INSTALL_LIBDIR}" COMPONENT EngineSDK)
install(EXPORT EleeveonEngineTargets NAMESPACE Eleeveon::
  DESTINATION "${_sdk_config_dir}" COMPONENT EngineSDK)
configure_package_config_file("${PROJECT_SOURCE_DIR}/sdk/cmake/EleeveonEngineConfig.cmake.in"
  "${PROJECT_BINARY_DIR}/EleeveonEngineConfig.cmake"
  INSTALL_DESTINATION "${_sdk_config_dir}")
# Pre-1.0 API/ABI is not guaranteed across releases; consumers request the exact SDK version.
write_basic_package_version_file("${PROJECT_BINARY_DIR}/EleeveonEngineConfigVersion.cmake"
  VERSION "${PROJECT_VERSION}" COMPATIBILITY ExactVersion)
install(FILES "${PROJECT_BINARY_DIR}/EleeveonEngineConfig.cmake"
  "${PROJECT_BINARY_DIR}/EleeveonEngineConfigVersion.cmake"
  DESTINATION "${_sdk_config_dir}" COMPONENT EngineSDK)
install(DIRECTORY "${PROJECT_SOURCE_DIR}/sdk/templates/"
  DESTINATION "${CMAKE_INSTALL_DATADIR}/eleeveon/sdk/templates" COMPONENT EngineSDK)
install(FILES "${PROJECT_SOURCE_DIR}/sdk/README.md"
  DESTINATION "${CMAKE_INSTALL_DATADIR}/eleeveon/sdk" COMPONENT EngineSDK)
