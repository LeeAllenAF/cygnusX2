# The core: plain C++20, with no JUCE, so the code that makes sound can be tested and reused on its own. It does not
# link cygnus_juce, so a JUCE header included here does not compile.
add_library(cygnus_core STATIC
    Catalog.cpp
    Clips.cpp
    History.cpp
    Id.cpp
    Log.cpp
    Operation.cpp
    Project.cpp
    Time.cpp
    Version.cpp)
target_include_directories(cygnus_core PUBLIC "${PROJECT_SOURCE_DIR}/src")
cygnus_strict(cygnus_core)

# The version and the commit, written at every build (see cmake/BuildInfo.cmake).
find_package(Git QUIET)
set(build_info_dir "${CMAKE_CURRENT_BINARY_DIR}/generated")
add_custom_target(cygnus_build_info
    COMMAND "${CMAKE_COMMAND}"
        "-DOUT=${build_info_dir}/BuildInfo.h"
        "-DSOURCE_DIR=${PROJECT_SOURCE_DIR}"
        "-DGIT=${GIT_EXECUTABLE}"
        "-DNUMBER=${PROJECT_VERSION}"
        "-DLABEL=${CYGNUS_VERSION_LABEL}"
        -P "${PROJECT_SOURCE_DIR}/cmake/BuildInfo.cmake"
    BYPRODUCTS "${build_info_dir}/BuildInfo.h"
    VERBATIM)
add_dependencies(cygnus_core cygnus_build_info)
target_include_directories(cygnus_core PRIVATE "${build_info_dir}")
