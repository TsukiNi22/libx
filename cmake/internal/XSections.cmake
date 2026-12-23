include_guard(GLOBAL)
include(XBuildTypes)

set(X_SECTIONS "" CACHE INTERNAL "Sections of libx")

# Static library x::<section>: lib x-<section> (.a, _debug.a, _asan.a), headers of include/x/<section>/
function(x_section SECTION)
    cmake_parse_arguments(ARG "" "" "SOURCES;DEPENDS;PRIVATE_INCLUDES" ${ARGN})
    set(target x_${SECTION})

    add_library(${target} STATIC ${ARG_SOURCES})
    add_library(x::${SECTION} ALIAS ${target})
    target_include_directories(${target}
        PUBLIC $<BUILD_INTERFACE:${CMAKE_SOURCE_DIR}/include> $<BUILD_INTERFACE:${CMAKE_BINARY_DIR}/include>
        PRIVATE ${ARG_PRIVATE_INCLUDES}
    )
    target_link_libraries(${target} PUBLIC ${ARG_DEPENDS})
    set_target_properties(${target} PROPERTIES OUTPUT_NAME "x-${SECTION}$<$<CONFIG:Debug>:_debug>$<$<CONFIG:Asan>:_asan>")
    x_build_types(${target})

    set(X_SECTIONS ${X_SECTIONS} ${SECTION} CACHE INTERNAL "Sections of libx")
endfunction()

if(WIN32)
    set(X_PLATFORM windows)
else()
    set(X_PLATFORM linux)
endif()

configure_file(${CMAKE_SOURCE_DIR}/include/x/version.hpp.in ${CMAKE_BINARY_DIR}/include/x/version.hpp @ONLY)

x_section(app
    SOURCES
        ## paths
        src/x/app/paths/Paths.cpp
        src/x/app/paths/files.cpp

        ## settings
        src/x/app/settings/Document.cpp
        src/x/app/settings/toml.cpp
        src/x/app/settings/edit.cpp

        ## log
        src/x/app/log/AuditLog.cpp
        src/x/app/log/TextLog.cpp

        ## cli
        src/x/app/cli/common.cpp
        src/x/app/cli/completion.cpp

        ## service
        src/x/app/service/InstanceLock.cpp
        src/x/app/service/text.cpp

        ## doctor
        src/x/app/doctor/Doctor.cpp

        ## platform
        src/x/app/platform/${X_PLATFORM}/system.cpp
        src/x/app/platform/${X_PLATFORM}/Service.cpp
        src/x/app/platform/${X_PLATFORM}/Autostart.cpp
    DEPENDS utils::utils x_json $<$<PLATFORM_ID:Windows>:advapi32>
    PRIVATE_INCLUDES ${X_TOML_INCLUDE} ${CMAKE_SOURCE_DIR}/src
)

# toml++ 3.4 reaches its own TOML_UNREACHABLE on non ASCII text outside of strings (no effect once compiled)
if(X_SANITIZE AND NOT WIN32)
    set_source_files_properties(src/x/app/settings/toml.cpp src/x/app/settings/edit.cpp
        PROPERTIES COMPILE_OPTIONS -fno-sanitize=unreachable
    )
endif()

x_section(testkit
    SOURCES
        src/x/testkit/Sandbox.cpp
        src/x/testkit/fuzz.cpp
    DEPENDS x::app
    PRIVATE_INCLUDES ${CMAKE_SOURCE_DIR}/src
)
