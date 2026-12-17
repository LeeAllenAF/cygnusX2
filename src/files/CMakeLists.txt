# Projects on disk: the project as JSON, its folder, and the journal of changes since it was saved. JSON is read and
# written with JUCE, so the core keeps to plain C++.
add_library(cygnus_files STATIC AudioFiles.cpp ProjectFolder.cpp ProjectJson.cpp)
target_link_libraries(cygnus_files PUBLIC cygnus_core cygnus_juce)
cygnus_strict(cygnus_files)
