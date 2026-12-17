# The agent port: one interface for agents to the workstation, as MCP and plain HTTP on 127.0.0.1. It uses the core, the
# engine and projects on disk, never the window or the app (see .claude/rules/agent-port.md).
add_library(cygnus_agent STATIC
    Dispatch.cpp
    Events.cpp
    Http.cpp
    Json.cpp
    Listen.cpp
    Mcp.cpp
    Port.cpp
    Schema.cpp
    Server.cpp
    Service.cpp)
target_link_libraries(cygnus_agent PUBLIC cygnus_engine cygnus_files cygnus_juce)
cygnus_strict(cygnus_agent)
