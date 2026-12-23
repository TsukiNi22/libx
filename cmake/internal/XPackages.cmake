include_guard(GLOBAL)
include(XPackaging)

# libx-dev (headers, CMake), libx-db / -as / -op (libraries), libx (-dev + -op); mingw64-* without Asan
# libutils: the stable or the -pre packages (Arch: no alternative in pacman, the stable one)
macro(x_libutils_requires OUT_RPM OUT_DEB OUT_ARCH PART)
    set(x_base "${X_PKG_PREFIX}libutils${PART}")
    set(${OUT_RPM} "(${x_base} >= ${LIBX_UTILS_VERSION} or ${x_base}-pre >= ${LIBX_UTILS_VERSION})")
    set(${OUT_DEB} "${x_base} (>= ${LIBX_UTILS_VERSION}) | ${x_base}-pre (>= ${LIBX_UTILS_VERSION})")
    set(${OUT_ARCH} "${x_base}>=${LIBX_UTILS_VERSION}")
endmacro()

x_packaging_begin(
    FILE libx
    URL https://github.com/TsukiNi22/libx
    STABLE ${LIBX_STABLE_RELEASE}
    RELEASE "${PACKAGE_RELEASE}"
)

if(LIBX_PACKAGE)
    x_package(NAME libx SUMMARY "libx (headers & optimized libraries)" ARCH_ANY SAME libx-dev libx-op)
elseif(LIBX_DEV_PACKAGE)
    x_libutils_requires(x_utils_rpm x_utils_deb x_utils_arch "-dev")
    set(x_json_rpm "json-devel")
    set(x_json_deb "nlohmann-json3-dev")
    set(x_json_arch "nlohmann-json")
    if(WIN32) # the headers come with libx
        set(x_json_rpm "")
        set(x_json_deb "")
        set(x_json_arch "")
    endif()
    x_package(NAME libx-dev SUMMARY "libx (headers/cmake)" COMPONENT headers ARCH_ANY
        RPM "${x_utils_rpm}" ${x_json_rpm}
        DEB "${x_utils_deb}" ${x_json_deb}
        ARCH "${x_utils_arch}" ${x_json_arch}
    )
else()
    if(CMAKE_BUILD_TYPE STREQUAL "Debug")
        set(x_variant db)
    elseif(CMAKE_BUILD_TYPE STREQUAL "Asan")
        set(x_variant as)
    else()
        set(x_variant op)
    endif()
    set(CPACK_PACKAGE_NAME "libx-${x_variant}")
    x_libutils_requires(x_utils_rpm x_utils_deb x_utils_arch "-${x_variant}")
    x_package(NAME libx-${x_variant} SUMMARY "libx (${CMAKE_BUILD_TYPE} libraries)" COMPONENT lib SAME libx-dev
        RPM "${x_utils_rpm}"
        DEB "${x_utils_deb}"
        ARCH "${x_utils_arch}"
    )
endif()

x_packaging_end()
