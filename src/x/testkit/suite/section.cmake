# x::testkit_suite: signed release feed made for a test
include_guard(GLOBAL)

x_section(testkit_suite
    SOURCES
        FakeFeed.cpp
    DEPENDS x::testkit x::suite x::app
    PRIVATE_DEPENDS OpenSSL::Crypto
    FIND "OpenSSL 3.0"
    REQUIRES_RPM openssl-devel
    REQUIRES_DEB libssl-dev
    REQUIRES_ARCH openssl
)
