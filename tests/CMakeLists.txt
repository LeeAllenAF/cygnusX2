# Tests of the core. They open no audio device, MIDI port or window (see CONTRIBUTING.md).
add_executable(cygnus_tests test_version.cpp)
target_link_libraries(cygnus_tests PRIVATE cygnus_core Catch2::Catch2WithMain)
target_compile_definitions(cygnus_tests PRIVATE CYGNUS_EXPECTED_VERSION="${PROJECT_VERSION}")
cygnus_strict(cygnus_tests)

include(Catch)
catch_discover_tests(cygnus_tests)

# The documents for agents are part of every change, so every test run checks them (.claude/rules/agent-docs.md).
find_package(Python3 COMPONENTS Interpreter)
if(Python3_FOUND)
    add_test(NAME agent_docs COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/scripts/check_docs.py")
    set_tests_properties(agent_docs PROPERTIES LABELS docs)
endif()
