set(TARGET unit_tests)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})

find_package(GTest QUIET)
if(NOT GTest_FOUND) # cross compiled: no GTest in the sysroot
    include(FetchContent)
    FetchContent_Declare(googletest
        URL https://github.com/google/googletest/archive/refs/tags/v1.17.0.tar.gz
    )
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)
endif()

set(SRC
    # app
    app/paths/Paths.cpp
    app/paths/files.cpp
    app/settings/Document.cpp
    app/settings/Schema.cpp
    app/log/AuditLog.cpp
    app/log/TextLog.cpp
    app/cli/common.cpp
    app/cli/completion.cpp
    app/service/InstanceLock.cpp
    app/service/Service.cpp
    app/doctor/Doctor.cpp

    # testkit
    testkit/testkit.cpp
)

add_executable(${TARGET} ${SRC})
target_include_directories(${TARGET} PRIVATE ${CMAKE_SOURCE_DIR}/src) # platform layer of x::app
target_link_libraries(${TARGET} PRIVATE x::testkit x::app GTest::gtest GTest::gtest_main)
target_compile_options(${TARGET} PRIVATE -g -ggdb3)
if(WIN32)
    target_link_options(${TARGET} PRIVATE -static)
endif()

# Qt applications: the header only QString adapter, tested when Qt is there
find_package(Qt6 QUIET COMPONENTS Core)
if(Qt6Core_FOUND)
    target_sources(${TARGET} PRIVATE app/settings/Qt.cpp)
    target_link_libraries(${TARGET} PRIVATE Qt6::Core)
endif()

include(GoogleTest)
gtest_discover_tests(${TARGET} DISCOVERY_MODE PRE_TEST DISCOVERY_TIMEOUT 120 PROPERTIES TIMEOUT 120)
