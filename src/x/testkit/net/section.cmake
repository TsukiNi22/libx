# x::testkit_net: fake network of a test
x_section(testkit_net
    SOURCES
        fake.cpp

        ## platform
        platform/${X_PLATFORM}/program.cpp

    DEPENDS
        x::testkit
        x::net
        x::app
        utils::utils
    PLATFORMS
        linux
        windows
)
