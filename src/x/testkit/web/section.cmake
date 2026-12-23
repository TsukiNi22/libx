include_guard(GLOBAL)

# x::testkit_web: a web application in a headless Firefox, over its Marionette protocol
x_section(testkit_web
    SOURCES
        FakeChannel.cpp
        TcpChannel.cpp
        Marionette.cpp
        frames.cpp
        profile.cpp
        Browser.cpp
        page.cpp
        keys.cpp
        platform/${X_PLATFORM}/process.cpp
    DEPENDS x::testkit x::app utils::utils
    PRIVATE_DEPENDS x::net OpenSSL::Crypto     # base64 of libutils
    FIND "OpenSSL 3.0"
    PLATFORMS linux windows
    REQUIRES_RPM openssl-devel
    REQUIRES_DEB libssl-dev
    REQUIRES_ARCH openssl
)
