cmake_minimum_required(VERSION 3.16)
project(EleeveonApplication LANGUAGES CXX)
find_package(EleeveonEngine 0.1.0 EXACT CONFIG REQUIRED)
add_executable(application main.cpp)
target_compile_features(application PRIVATE cxx_std_17)
target_link_libraries(application PRIVATE Eleeveon::Engine)
install(TARGETS application RUNTIME DESTINATION .)
# Deploy toolchain runtime libraries separately when needed (especially Windows).
