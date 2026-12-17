# Our own code is held to the highest warning level, and a warning stops the build: strict rules are easiest to keep from
# the first line. JUCE and Catch2 are not ours to fix, so they are compiled without these, and their headers count as
# system headers (see Dependencies.cmake and Juce.cmake).
function(cygnus_strict target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /utf-8 /Zc:__cplusplus)
        if(CYGNUS_WARNINGS_AS_ERRORS)
            target_compile_options(${target} PRIVATE /WX)
        endif()
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
        if(CYGNUS_WARNINGS_AS_ERRORS)
            target_compile_options(${target} PRIVATE -Werror)
        endif()
    endif()
endfunction()
