include_guard(GLOBAL)
include(XBuildTypes)

# One static library x::<section> per section: src/x/<section>/section.cmake declares it (x_section), tests/<section>/
# holds its tests (x_tests). The order below is the order of the dependencies (docs/dev/ARCHITECTURE.md)
set(X_SECTION_ORDER app design security term desktop net xid eyes web ui suite mcp testkit)
file(GLOB x_testkit_parts RELATIVE ${CMAKE_SOURCE_DIR}/src/x/testkit ${CMAKE_SOURCE_DIR}/src/x/testkit/*/section.cmake)
list(SORT x_testkit_parts)

set(X_SECTIONS "" CACHE INTERNAL "Sections of libx that are built")

# A skipped section is a warning while developing, an error when a package or a check needs all of them
option(X_STRICT "Every section must be built" OFF)
if(PACKAGE_RELEASE)
    set(X_STRICT ON)
endif()

if(WIN32)
    set(X_PLATFORM windows)
elseif(APPLE)
    set(X_PLATFORM macos)
else()
    set(X_PLATFORM linux)
endif()

function(x_section_missing SECTION REASON)
    if(X_STRICT)
        message(FATAL_ERROR "libx: section ${SECTION} needs ${REASON}")
    endif()
    message(WARNING "libx: section ${SECTION} not built, it needs ${REASON}")
endfunction()

# The arguments are described in docs/dev/SECTIONS.md
function(x_section SECTION)
    cmake_parse_arguments(ARG "HEAVY" ""
        "SOURCES;DEPENDS;PRIVATE_DEPENDS;PRIVATE_INCLUDES;FIND;PKG_CONFIG;PLATFORMS;REQUIRES_RPM;REQUIRES_DEB;REQUIRES_ARCH" ${ARGN})
    set(target x_${SECTION})
    string(TOUPPER "${SECTION}" upper)

    option(X_WITH_${upper} "Build the section ${SECTION}" ON)
    if(NOT X_WITH_${upper} OR (ARG_PLATFORMS AND NOT X_PLATFORM IN_LIST ARG_PLATFORMS))
        return()
    endif()

    # its dependencies: the sections before it, then the external ones
    foreach(depend ${ARG_DEPENDS} ${ARG_PRIVATE_DEPENDS})
        if(depend MATCHES "^x::(.+)$" AND NOT CMAKE_MATCH_1 IN_LIST X_SECTIONS)
            x_section_missing(${SECTION} "the section ${CMAKE_MATCH_1}")
            return()
        endif()
    endforeach()
    foreach(entry ${ARG_FIND})
        separate_arguments(arguments UNIX_COMMAND "${entry}")
        list(GET arguments 0 package)
        find_package(${arguments} QUIET)
        if(NOT ${package}_FOUND)
            x_section_missing(${SECTION} "${entry}")
            return()
        endif()
    endforeach()
    set(modules "")
    foreach(module ${ARG_PKG_CONFIG})
        find_package(PkgConfig QUIET)
        if(PkgConfig_FOUND)
            string(MAKE_C_IDENTIFIER "X_${module}" prefix)
            pkg_check_modules(${prefix} QUIET IMPORTED_TARGET GLOBAL ${module})
        endif()
        if(NOT PkgConfig_FOUND OR NOT ${prefix}_FOUND)
            x_section_missing(${SECTION} "the pkg-config module ${module}")
            return()
        endif()
        list(APPEND modules PkgConfig::${prefix})
    endforeach()

    if(ARG_SOURCES)
        list(TRANSFORM ARG_SOURCES PREPEND "${CMAKE_CURRENT_LIST_DIR}/")
        add_library(${target} STATIC ${ARG_SOURCES})
        target_include_directories(${target}
            PUBLIC $<BUILD_INTERFACE:${CMAKE_SOURCE_DIR}/include> $<BUILD_INTERFACE:${CMAKE_BINARY_DIR}/include>
            PRIVATE ${CMAKE_SOURCE_DIR}/src ${ARG_PRIVATE_INCLUDES}
        )
        target_link_libraries(${target} PUBLIC ${ARG_DEPENDS} PRIVATE ${ARG_PRIVATE_DEPENDS} ${modules})
        set_target_properties(${target} PROPERTIES OUTPUT_NAME "x-${SECTION}$<$<CONFIG:Debug>:_debug>$<$<CONFIG:Asan>:_asan>")
        x_build_types(${target})
    else() # header only
        add_library(${target} INTERFACE)
        target_include_directories(${target}
            INTERFACE $<BUILD_INTERFACE:${CMAKE_SOURCE_DIR}/include> $<BUILD_INTERFACE:${CMAKE_BINARY_DIR}/include>
        )
        target_link_libraries(${target} INTERFACE ${ARG_DEPENDS} ${ARG_PRIVATE_DEPENDS} ${modules})
    endif()
    add_library(x::${SECTION} ALIAS ${target})

    # what the installed package needs to know (XInstall, XPackages); x_json is only of the build
    set(link ${ARG_DEPENDS} ${ARG_PRIVATE_DEPENDS})
    list(FILTER link EXCLUDE REGEX "^x_json$")
    set_property(GLOBAL PROPERTY X_LINK_${SECTION} "${link};${modules}")
    set_property(GLOBAL PROPERTY X_FIND_${SECTION} "${ARG_FIND}")
    set_property(GLOBAL PROPERTY X_PKG_CONFIG_${SECTION} "${ARG_PKG_CONFIG}")
    if(NOT ARG_SOURCES)
        set_property(GLOBAL PROPERTY X_HEADER_ONLY_${SECTION} TRUE)
    endif()
    foreach(family RPM DEB ARCH)
        set_property(GLOBAL PROPERTY X_REQUIRES_${family}_${SECTION} "${ARG_REQUIRES_${family}}")
    endforeach()
    if(ARG_HEAVY)
        set_property(GLOBAL APPEND PROPERTY X_HEAVY_SECTIONS ${SECTION})
    endif()
    set(X_SECTIONS ${X_SECTIONS} ${SECTION} CACHE INTERNAL "Sections of libx that are built")
endfunction()

# x_data(<section> <folder of the repository> <folder of share/libx>): files installed with the headers
function(x_data SECTION SOURCE DESTINATION)
    set_property(GLOBAL APPEND PROPERTY X_DATA "${SECTION}|${SOURCE}|${DESTINATION}")
endfunction()

configure_file(${CMAKE_SOURCE_DIR}/include/x/version.hpp.in ${CMAKE_BINARY_DIR}/include/x/version.hpp @ONLY)

# Qt for MinGW guards an imported target by a variable (include_guard): first found in the scope of this folder,
# else x_section, a function, loses it and the next section adds the target twice
if(MINGW)
    find_package(Qt6 6.5 QUIET COMPONENTS Widgets)
endif()

foreach(section ${X_SECTION_ORDER})
    include(${CMAKE_SOURCE_DIR}/src/x/${section}/section.cmake OPTIONAL)
endforeach()
foreach(part ${x_testkit_parts})
    include(${CMAKE_SOURCE_DIR}/src/x/testkit/${part})
endforeach()
