x_tests(suite
    SOURCES
        manifest/Manifest.cpp
        status/version.cpp
        status/Status.cpp
        update/feed.cpp
        update/fetch.cpp
        update/update.cpp
        doctor.cpp
        installed.cpp
        text.cpp
    LIBRARIES x::testkit_suite
)

# The key is written twice (ci/ and key.hpp): both are compared
if(TARGET unit_tests_suite)
    target_compile_definitions(unit_tests_suite PRIVATE TESTS_SUITE_KEY="${CMAKE_SOURCE_DIR}/ci/update-ed25519.pub.pem")
endif()
