x_tests(net
    SOURCES
        ## socket
        socket/IpAddress.cpp
        socket/Local.cpp
        socket/Socket.cpp
        socket/interfaces.cpp
        socket/TlsStream.cpp
        socket/peer.cpp

        ## loop
        loop/Loop.cpp
        loop/Stream.cpp

        ## http
        http/frame.cpp
        http/Access.cpp
        http/Server.cpp
        http/serve.cpp
        http/Request.cpp
        http/Response.cpp
        http/connect.cpp
        http/WebSocket.cpp
        http/client.cpp
        http/upload.cpp
        http/EventStream.cpp

        ## discovery
        discovery/Beacon.cpp

        ## exposure
        exposure/Endpoint.cpp
        exposure/tools.cpp
        exposure/tailscale.cpp
        exposure/Exposure.cpp

        ## doctor
        doctor.cpp
    LIBRARIES
        x::testkit_net
        x::testkit_security
)
