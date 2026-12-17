# JUCE, compiled once. Its modules are source code that every program linking them would compile again; here they are
# one library, cygnus_juce_modules, and cygnus_juce hands on what it takes to include their headers. Our code links
# cygnus_juce. JUCE's headers count as system headers, so its warnings do not stop our build.
#
# Only the modules the app uses are here: the window, audio devices and MIDI, and the settings page for them.
add_library(cygnus_juce_modules STATIC EXCLUDE_FROM_ALL)
target_link_libraries(cygnus_juce_modules PRIVATE juce::juce_gui_basics juce::juce_audio_utils)
target_compile_definitions(cygnus_juce_modules PUBLIC
    JUCE_STANDALONE_APPLICATION=1
    # ASIO, for the lowest latency on Windows. JUCE carries Steinberg's SDK, used under its GPLv3 option.
    $<$<PLATFORM_ID:Windows>:JUCE_ASIO=1>
    # Nothing here browses the web or fetches anything; leaving these out keeps WebView2 and curl out of the build.
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0)

add_library(cygnus_juce INTERFACE)
target_link_libraries(cygnus_juce INTERFACE cygnus_juce_modules)
target_compile_definitions(cygnus_juce INTERFACE $<TARGET_PROPERTY:cygnus_juce_modules,COMPILE_DEFINITIONS>)
target_include_directories(cygnus_juce SYSTEM INTERFACE $<TARGET_PROPERTY:cygnus_juce_modules,INCLUDE_DIRECTORIES>)
