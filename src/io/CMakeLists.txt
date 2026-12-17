# The audio interface and MIDI inputs, through JUCE, for the engine; and the clock that stands in for them in a copy with no
# devices.
add_library(cygnus_io STATIC AudioHost.cpp SilentClock.cpp)
target_link_libraries(cygnus_io PUBLIC cygnus_engine cygnus_juce)
cygnus_strict(cygnus_io)
