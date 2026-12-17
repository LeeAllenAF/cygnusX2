# The engine: plays a project. Plain C++20 like the core, so it can be tested without an audio device; the devices are in
# src/io.
add_library(cygnus_engine STATIC Engine.cpp Grid.cpp Instruments.cpp Render.cpp Transport.cpp)
target_link_libraries(cygnus_engine PUBLIC cygnus_core)
cygnus_strict(cygnus_engine)
