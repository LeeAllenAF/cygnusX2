# Writes BuildInfo.h: the version, and the commit the build was made from. src/core/CMakeLists.txt runs this at every
# build, not only when CMake configures, so the commit the app shows is never an old one. The file is written only when
# it changes, so a build with nothing new compiles nothing.
#
# Given with -D: OUT, the file to write; SOURCE_DIR; GIT, git's path or empty; NUMBER and LABEL, the version.

set(commit "")
set(changed false)
if(GIT)
    execute_process(COMMAND "${GIT}" rev-parse --short=7 HEAD
        WORKING_DIRECTORY "${SOURCE_DIR}" OUTPUT_VARIABLE commit RESULT_VARIABLE failed
        OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
    if(failed)
        set(commit "") # not a git checkout, such as a source archive
    else()
        execute_process(COMMAND "${GIT}" status --porcelain
            WORKING_DIRECTORY "${SOURCE_DIR}" OUTPUT_VARIABLE status ERROR_QUIET)
        if(status)
            set(changed true)
        endif()
    endif()
endif()

set(content "// Written by cmake/BuildInfo.cmake at every build. Do not edit.
#pragma once

namespace cygnus::buildinfo {
inline constexpr const char* number = \"${NUMBER}\";
inline constexpr const char* label = \"${LABEL}\";
inline constexpr const char* commit = \"${commit}\";
inline constexpr bool changed = ${changed};
}
")

set(old "")
if(EXISTS "${OUT}")
    file(READ "${OUT}" old)
endif()
if(NOT old STREQUAL content)
    file(WRITE "${OUT}" "${content}")
endif()
