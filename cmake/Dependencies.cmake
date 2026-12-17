# JUCE and Catch2, each at an exact release tag.
#
# Each is fetched once into build/deps and read from there by every build folder: JUCE is large, and a copy for each
# preset would only cost time and disk. scripts/build.py points a git worktree at the main checkout's build/deps.
# To build with a JUCE of your own, configure with -DFETCHCONTENT_SOURCE_DIR_JUCE=<its folder>.
include(FetchContent)

set(CYGNUS_DEPS_DIR "${PROJECT_SOURCE_DIR}/build/deps" CACHE PATH "Where JUCE and Catch2 are kept, for every build folder")

# A macro rather than a function: FetchContent leaves variables such as catch2_SOURCE_DIR (lower case) for the caller.
macro(cygnus_dependency name version repository tag)
    string(TOUPPER "${name}" _upper)
    set(_source "${CYGNUS_DEPS_DIR}/${name}-${version}")
    # Already fetched for another build folder: read it as it is, rather than fetch it again under that folder's feet.
    if(NOT FETCHCONTENT_SOURCE_DIR_${_upper} AND EXISTS "${_source}/CMakeLists.txt")
        set(FETCHCONTENT_SOURCE_DIR_${_upper} "${_source}")
    endif()
    FetchContent_Declare(${name}
        GIT_REPOSITORY "${repository}"
        GIT_TAG        "${tag}"
        GIT_SHALLOW    TRUE
        GIT_PROGRESS   TRUE
        SOURCE_DIR     "${_source}"
        SYSTEM)
    FetchContent_MakeAvailable(${name})
endmacro()

# The commit behind each tag is written beside it, for whoever updates it to check.
cygnus_dependency(JUCE 9.0.7 https://github.com/juce-framework/JUCE.git 9.0.7) # ae9ad0d7bc5f

if(CYGNUS_TESTS)
    cygnus_dependency(Catch2 3.16.1 https://github.com/catchorg/Catch2.git v3.16.1) # 08092139210881
    list(APPEND CMAKE_MODULE_PATH "${catch2_SOURCE_DIR}/extras")
endif()
