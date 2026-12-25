include_guard(GLOBAL)
include(CMakePackageConfigHelpers)
include(GNUInstallDirs)

set(X_CONFIG_DIR ${CMAKE_INSTALL_DATADIR}/cmake/libx) # found on every distribution, lib64 or not
# 5.3.0: the first libutils with the observer mode symbol the libraries of libx link against
set(LIBX_UTILS_VERSION 5.3.0)

# the sections for the config of the installed package
set(X_CONFIG_SECTIONS "")
foreach(section ${X_SECTIONS})
    foreach(property LINK FIND PKG_CONFIG HEADER_ONLY)
        get_property(value GLOBAL PROPERTY X_${property}_${section})
        string(TOLOWER ${property} name)
        string(APPEND X_CONFIG_SECTIONS "set(_libx_${name}_${section} \"${value}\")\n")
    endforeach()
endforeach()

configure_package_config_file(
    ${CMAKE_SOURCE_DIR}/cmake/config/libxConfig.cmake.in
    ${CMAKE_BINARY_DIR}/libxConfig.cmake
    INSTALL_DESTINATION ${X_CONFIG_DIR}
)
write_basic_package_version_file(
    ${CMAKE_BINARY_DIR}/libxConfigVersion.cmake
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion
    ARCH_INDEPENDENT
)

# The global packages only require other ones (XPackaging gives them their note)
if(LIBX_PACKAGE OR LIBX_SECTION_PACKAGE)
    return()
endif()

foreach(section ${X_SECTIONS})
    get_property(header_only GLOBAL PROPERTY X_HEADER_ONLY_${section})
    if(NOT header_only)
        install(TARGETS x_${section}
            ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR} COMPONENT lib
        )
    endif()
endforeach()

# x_data: the files a section ships beside its headers
get_property(x_data_list GLOBAL PROPERTY X_DATA)
foreach(entry ${x_data_list})
    string(REPLACE "|" ";" entry "${entry}")
    list(GET entry 1 source)
    list(GET entry 2 destination)
    install(DIRECTORY ${CMAKE_SOURCE_DIR}/${source}/
        DESTINATION ${CMAKE_INSTALL_DATADIR}/libx/${destination}
        COMPONENT headers
        USE_SOURCE_PERMISSIONS # the scripts stay executable
    )
endforeach()

install(DIRECTORY ${CMAKE_SOURCE_DIR}/include/x
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
    COMPONENT headers
    PATTERN "*.in" EXCLUDE
)
install(FILES ${CMAKE_BINARY_DIR}/include/x/version.hpp
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/x
    COMPONENT headers
)
install(FILES ${CMAKE_BINARY_DIR}/libxConfig.cmake ${CMAKE_BINARY_DIR}/libxConfigVersion.cmake
    DESTINATION ${X_CONFIG_DIR}
    COMPONENT headers
)
install(DIRECTORY ${CMAKE_SOURCE_DIR}/cmake/modules/
    DESTINATION ${X_CONFIG_DIR}/modules
    COMPONENT headers
)
install(DIRECTORY ${CMAKE_SOURCE_DIR}/cmake/templates/
    DESTINATION ${X_CONFIG_DIR}/templates
    COMPONENT headers
)
install(FILES ${CMAKE_SOURCE_DIR}/LICENSE ${CMAKE_SOURCE_DIR}/THIRD_PARTY_NOTICES.md
    DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/libx
    COMPONENT headers
)

# Windows: no MinGW package of nlohmann_json, its headers come with libx (MIT)
if(WIN32)
    install(DIRECTORY ${X_THIRDPARTY}/json/nlohmann
        DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/x/thirdparty/json
        COMPONENT headers
    )
endif()
