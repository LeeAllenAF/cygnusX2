cmake_minimum_required(VERSION 3.25)

# The version players see. The beta is 1.0.0 with the label "beta"; a release has no label.
project(CygnusX2 VERSION 0.1.0 LANGUAGES C CXX)
set(CYGNUS_VERSION_LABEL "")

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# The Visual C++ runtime goes inside the program, so it starts on any Windows PC without an installer.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

get_property(multi_config GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
if(NOT multi_config AND NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "Debug or Release" FORCE)
endif()

option(CYGNUS_TESTS "Build the tests" ON)
option(CYGNUS_WARNINGS_AS_ERRORS "Stop the build at a warning in our own code" ON)

if(CYGNUS_TESTS)
    enable_testing()
endif()

include(cmake/Flags.cmake)
include(cmake/Dependencies.cmake)
include(cmake/Juce.cmake)

add_subdirectory(src/core)
add_subdirectory(src/files)
add_subdirectory(src/engine)
add_subdirectory(src/io)
add_subdirectory(src/agent)
add_subdirectory(src/app)
if(CYGNUS_TESTS)
    add_subdirectory(tests)
endif()
