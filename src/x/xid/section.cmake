x_section(xid
    SOURCES
        common.cpp
        Identity.cpp
        lists.cpp
        Store.cpp

    DEPENDS
        x::net
        x::security
        x::app
        utils::utils
    PRIVATE_DEPENDS
        OpenSSL::SSL
        OpenSSL::Crypto
    FIND
        "OpenSSL 3.0"
    PLATFORMS
        linux
        windows
    REQUIRES_RPM
        openssl-devel
    REQUIRES_DEB
        libssl-dev
    REQUIRES_ARCH
        openssl
)
