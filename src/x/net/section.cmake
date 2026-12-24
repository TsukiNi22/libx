# x::net: sockets, HTTP and websocket server, LAN discovery and exposure
set(x_net_libraries Threads::Threads)
if(WIN32)
    list(APPEND x_net_libraries ws2_32 iphlpapi)
endif()

x_section(net
    SOURCES
        ## socket
        socket/IpAddress.cpp
        socket/Socket.cpp
        socket/Local.cpp
        socket/TlsStream.cpp
        socket/interfaces.cpp

        ## loop
        loop/Loop.cpp
        loop/Stream.cpp

        ## http
        http/frame.cpp
        http/Access.cpp
        http/Server.cpp
        http/Request.cpp
        http/Response.cpp
        http/connect.cpp
        http/serve.cpp
        http/WebSocket.cpp
        http/chunked.cpp
        http/client.cpp
        http/EventStream.cpp

        ## discovery
        discovery/Beacon.cpp

        ## exposure
        exposure/tools.cpp
        exposure/Endpoint.cpp
        exposure/Exposure.cpp
        exposure/tailscale.cpp

        ## doctor
        doctor.cpp

        ## platform
        platform/${X_PLATFORM}/system.cpp
        platform/${X_PLATFORM}/resolve.cpp

    DEPENDS
        x::security
        x::app
        utils::utils
    PRIVATE_DEPENDS
        ${x_net_libraries}
    FIND
        "Threads"
    PLATFORMS
        linux
        windows
)
