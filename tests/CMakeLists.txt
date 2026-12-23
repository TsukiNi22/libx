# One binary unit_tests_<section> per section, listed by tests/<section>/tests.cmake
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
include(GoogleTest)

# x_tests(<section> SOURCES <files of the folder>... [LIBRARIES <targets>...]): nothing when the section is off
function(x_tests SECTION)
    cmake_parse_arguments(ARG "" "" "SOURCES;LIBRARIES" ${ARGN})
    if(NOT SECTION IN_LIST X_SECTIONS)
        return()
    endif()

    set(target unit_tests_${SECTION})
    list(TRANSFORM ARG_SOURCES PREPEND "${CMAKE_CURRENT_LIST_DIR}/")
    add_executable(${target} ${ARG_SOURCES})
    target_include_directories(${target} PRIVATE ${CMAKE_SOURCE_DIR}/src) # internal headers of the sections
    target_link_libraries(${target} PRIVATE x::${SECTION} x::testkit ${ARG_LIBRARIES} GTest::gtest GTest::gtest_main)
    target_compile_options(${target} PRIVATE -g -ggdb3)
    get_property(heavy GLOBAL PROPERTY X_HEAVY_SECTIONS)
    if(WIN32 AND NOT SECTION IN_LIST heavy) # Qt is only shared: its DLLs are found through the emulator
        target_link_options(${target} PRIVATE -static)
    endif()
    gtest_discover_tests(${target} DISCOVERY_MODE PRE_TEST DISCOVERY_TIMEOUT 120 PROPERTIES TIMEOUT 120)
endfunction()

foreach(section ${X_SECTION_ORDER})
    include(${CMAKE_CURRENT_SOURCE_DIR}/${section}/tests.cmake OPTIONAL)
endforeach()
include(${CMAKE_CURRENT_SOURCE_DIR}/ci/tests.cmake)
file(GLOB x_testkit_tests ${CMAKE_CURRENT_SOURCE_DIR}/testkit/*/tests.cmake)
list(SORT x_testkit_tests)
foreach(part ${x_testkit_tests})
    include(${part})
endforeach()
