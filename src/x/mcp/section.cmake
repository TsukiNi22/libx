# x::mcp: JSON-RPC server, tool registry and permission levels
x_section(mcp
    SOURCES
        schema.cpp
        Registry.cpp
        Server.cpp
        http.cpp
        AppCommands.cpp
        local.cpp

    DEPENDS
        x::net
        x::security
        x::app
        utils::utils
    PRIVATE_DEPENDS
        Threads::Threads
    FIND
        "Threads"
    PLATFORMS
        linux
        windows
)
