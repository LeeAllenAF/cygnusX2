# Tests of the core, the engine, projects on disk and the agent port. They open no audio device, MIDI port or window, and
# write only to temporary folders (see CONTRIBUTING.md). One test of the port listens on 127.0.0.1 at a port the system picks.
add_executable(cygnus_tests
    test_agent_port.cpp
    test_agent_schema.cpp
    test_agent_server.cpp
    test_catalog.cpp
    test_clips.cpp
    test_engine.cpp
    test_grid.cpp
    test_grid_operations.cpp
    test_history.cpp
    test_listen.cpp
    test_log.cpp
    test_operations.cpp
    test_project_files.cpp
    test_regions.cpp
    test_time.cpp
    test_version.cpp)
target_link_libraries(cygnus_tests PRIVATE cygnus_core cygnus_engine cygnus_files cygnus_agent Catch2::Catch2WithMain)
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
