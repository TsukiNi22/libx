# x::testkit_security: security checks of a test
x_section(testkit_security
    SOURCES
        checks.cpp

        ## platform
        platform/${X_PLATFORM}/files.cpp

    DEPENDS
        x::testkit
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
)
