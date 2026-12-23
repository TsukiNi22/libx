include_guard(GLOBAL)

# release, install_release, package_release: one build per type (no Asan with MinGW)
# Parallelism: CMAKE_BUILD_PARALLEL_LEVEL (never forced here)
set(X_TYPES Debug Asan Optimized)
if(WIN32)
    set(X_TYPES Debug Optimized)
endif()

set(X_CONFIGURE ${CMAKE_COMMAND} -S ${CMAKE_SOURCE_DIR} -B ${CMAKE_BINARY_DIR})
set(X_BUILD ${CMAKE_COMMAND} --build ${CMAKE_BINARY_DIR})

set(X_RELEASE_COMMANDS "")
set(X_INSTALL_COMMANDS "")
set(X_PACKAGE_COMMANDS "")
foreach(type ${X_TYPES})
    set(configure COMMAND ${X_CONFIGURE} -DCMAKE_BUILD_TYPE=${type} -DLIBX_DEV_PACKAGE=OFF -DLIBX_PACKAGE=OFF)
    list(APPEND X_RELEASE_COMMANDS ${configure} COMMAND ${X_BUILD})
    list(APPEND X_INSTALL_COMMANDS ${configure} COMMAND ${X_BUILD} --target install)
    list(APPEND X_PACKAGE_COMMANDS ${configure} COMMAND ${X_BUILD} --target package)
endforeach()

add_custom_target(release
    ${X_RELEASE_COMMANDS}
    COMMENT "Building every type of the sections"
    VERBATIM
)
add_custom_target(install_release
    ${X_INSTALL_COMMANDS}
    COMMENT "Installing every type of the sections"
    VERBATIM
)
add_custom_target(package_release
    ${X_PACKAGE_COMMANDS}
    COMMAND ${X_CONFIGURE} -DCMAKE_BUILD_TYPE=Optimized -DLIBX_DEV_PACKAGE=ON -DLIBX_PACKAGE=OFF
    COMMAND ${X_BUILD} --target package
    COMMAND ${X_CONFIGURE} -DCMAKE_BUILD_TYPE=Optimized -DLIBX_DEV_PACKAGE=OFF -DLIBX_PACKAGE=ON
    COMMAND ${X_BUILD} --target package
    COMMENT "Building the packages: -db, -as, -op, -dev and the global one"
    VERBATIM
)
