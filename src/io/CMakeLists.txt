# The audio interface and MIDI inputs, through JUCE, for the engine.
add_library(cygnus_io STATIC AudioHost.cpp)
target_link_libraries(cygnus_io PUBLIC cygnus_engine cygnus_juce)
cygnus_strict(cygnus_io)
