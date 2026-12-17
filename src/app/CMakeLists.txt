# The app. These names are permanent once the first release is out: Windows, macOS and DAWs find the app and its saved
# work by them.
juce_add_gui_app(CygnusX2
    PRODUCT_NAME    "CygnusX2"
    COMPANY_NAME    "AlienFish"
    COMPANY_WEBSITE "https://alienfish.tech"
    BUNDLE_ID       "tech.alienfish.cygnusx2"
    VERSION         "${PROJECT_VERSION}")
target_sources(CygnusX2 PRIVATE Main.cpp MainWindow.cpp Studio.cpp)
target_compile_definitions(CygnusX2 PRIVATE
    JUCE_APPLICATION_NAME_STRING="$<TARGET_PROPERTY:CygnusX2,JUCE_PRODUCT_NAME>")
target_link_libraries(CygnusX2 PRIVATE cygnus_agent cygnus_io cygnus_files cygnus_juce)
cygnus_strict(CygnusX2)

if(CYGNUS_TESTS)
    # Proves the app starts and opens its window. It opens no audio device or MIDI port, so it may run beside a copy that
    # is already open (see Main.cpp).
    add_test(NAME app_starts COMMAND CygnusX2 --smoke-test)
    set_tests_properties(app_starts PROPERTIES LABELS app TIMEOUT 60)
endif()
