include_guard(GLOBAL)
include(XPackaging)

# libx-dev (headers, CMake), libx-db / -as / -op (libraries), libx (-dev + -op); mingw64-* without Asan
# libutils: the stable or the -pre packages (Arch: no alternative in pacman, -pre while no stable one has the version)
macro(x_libutils_requires OUT_RPM OUT_DEB OUT_ARCH PART)
    set(x_base "${X_PKG_PREFIX}libutils${PART}")
    set(${OUT_RPM} "(${x_base} >= ${LIBX_UTILS_VERSION} or ${x_base}-pre >= ${LIBX_UTILS_VERSION})")
    set(${OUT_DEB} "${x_base} (>= ${LIBX_UTILS_VERSION}) | ${x_base}-pre (>= ${LIBX_UTILS_VERSION})")
    set(${OUT_ARCH} "${x_base}-pre>=${LIBX_UTILS_VERSION}")
endmacro()

x_packaging_begin(
    FILE libx
    URL https://github.com/TsukiNi22/libx
    STABLE ${LIBX_STABLE_RELEASE}
    RELEASE "${PACKAGE_RELEASE}"
)

# what a consumer needs to build against the sections; a heavy one (Qt) asks for it in its own libx-<section>-dev
get_property(x_heavy GLOBAL PROPERTY X_HEAVY_SECTIONS)
foreach(family RPM DEB ARCH)
    set(x_requires_${family} "")
    foreach(section ${X_SECTIONS})
        if(NOT WIN32 AND NOT section IN_LIST x_heavy)
            get_property(value GLOBAL PROPERTY X_REQUIRES_${family}_${section})
            list(APPEND x_requires_${family} ${value})
        endif()
    endforeach()
    list(REMOVE_DUPLICATES x_requires_${family})
endforeach()

if(LIBX_SECTION_PACKAGE)
    foreach(family RPM DEB ARCH)
        get_property(x_own_${family} GLOBAL PROPERTY X_REQUIRES_${family}_${LIBX_SECTION_PACKAGE})
    endforeach()
    string(REPLACE "_" "-" x_section_name "${LIBX_SECTION_PACKAGE}") # no _ in a Debian name
    set(CPACK_PACKAGE_NAME "libx-${x_section_name}-dev") # its own file name
    x_package(NAME libx-${x_section_name}-dev SUMMARY "libx (dependencies of the section ${LIBX_SECTION_PACKAGE})"
        ARCH_ANY META SAME libx-dev
        RPM ${x_own_RPM}
        DEB ${x_own_DEB}
        ARCH ${x_own_ARCH}
    )
elseif(LIBX_PACKAGE)
    x_package(NAME libx SUMMARY "libx (headers & optimized libraries)" ARCH_ANY META SAME libx-dev libx-op)
elseif(LIBX_DEV_PACKAGE)
    x_libutils_requires(x_utils_rpm x_utils_deb x_utils_arch "-dev")
    set(x_json_rpm "json-devel")
    set(x_json_deb "nlohmann-json3-dev")
    set(x_json_arch "nlohmann-json")
    if(WIN32) # the headers come with libx
        set(x_requires_RPM mingw64-openssl mingw64-libpng mingw64-libjpeg-turbo) # Debian and Arch have no MinGW package of OpenSSL
        set(x_json_rpm "")
        set(x_json_deb "")
        set(x_json_arch "")
    endif()
    x_package(NAME libx-dev SUMMARY "libx (headers/cmake)" COMPONENT headers ARCH_ANY
        RPM "${x_utils_rpm}" ${x_json_rpm} ${x_requires_RPM}
        DEB "${x_utils_deb}" ${x_json_deb} ${x_requires_DEB}
        ARCH "${x_utils_arch}" ${x_json_arch} ${x_requires_ARCH}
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
