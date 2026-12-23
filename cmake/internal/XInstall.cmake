include_guard(GLOBAL)
include(CMakePackageConfigHelpers)
include(GNUInstallDirs)

set(X_CONFIG_DIR ${CMAKE_INSTALL_DATADIR}/cmake/libx) # found on every distribution, lib64 or not
set(LIBX_UTILS_VERSION 5.0.0)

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

# The global package holds nothing: it only requires the other ones
if(LIBX_PACKAGE)
    return()
endif()

foreach(section ${X_SECTIONS})
    install(TARGETS x_${section}
        ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR} COMPONENT lib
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
install(FILES ${CMAKE_SOURCE_DIR}/LICENSE
    DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/libx
    COMPONENT headers
)

# Windows: no MinGW package of nlohmann_json, its headers come with libx (MIT)
if(WIN32)
    install(DIRECTORY ${X_THIRDPARTY}/json/nlohmann
        DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/x/thirdparty/json
        COMPONENT headers
    )
    install(FILES ${CMAKE_SOURCE_DIR}/THIRD_PARTY_NOTICES.md
        DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/libx
        COMPONENT headers
    )
endif()
