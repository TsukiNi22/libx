#**************************************************************#
#Edition:
#**  23/12/2026 by Tsukini
#
#File Name:
#**  XPackaging.cmake
#
#File Description:
#**  Packages of the x projects: RPM, DEB and Arch, mingw64-*
#**  with the MinGW toolchain, stable and -pre channels
#**************************************************************#
include_guard(GLOBAL)

set(X_PACKAGING_DIR "${CMAKE_CURRENT_LIST_DIR}")

# x_packaging_begin(FILE <file base> URL <url> STABLE <bool> [RELEASE <run number>])
# A stable package has the release 1, a pre-release the number of the CI run (PACKAGE_RELEASE), else 0
macro(x_packaging_begin)
    cmake_parse_arguments(X_PKG "" "FILE;URL;STABLE;RELEASE" "" ${ARGN})

    set(CPACK_PACKAGE_NAME "${X_PKG_FILE}")
    set(CPACK_PACKAGE_VENDOR "TsukiNi22")
    set(CPACK_PACKAGE_CONTACT "xartania.contact@gmail.com")
    set(CPACK_PACKAGE_VERSION ${PROJECT_VERSION})
    set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_SOURCE_DIR}/LICENSE")
    set(CPACK_PROJECT_CONFIG_FILE "${X_PACKAGING_DIR}/CPackProjectConfig.cmake")
    set(CPACK_COMPONENTS_ALL "")

    # The shared libraries of a package are those of the system that builds it: the CI builds each format in its own
    # distribution, with X_PACKAGE_FORMATS set to this format
    set(X_PACKAGE_FORMATS "" CACHE STRING "Formats of the packages: RPM, DEB, ARCH (empty: all of them)")
    set(x_formats ${X_PACKAGE_FORMATS})
    find_program(BSDTAR_PROGRAM bsdtar)
    if(NOT x_formats)
        set(x_formats RPM DEB)
        if(NOT WIN32 AND BSDTAR_PROGRAM)
            list(APPEND x_formats ARCH)
        elseif(NOT WIN32)
            message(STATUS "Arch packages skipped: bsdtar (libarchive) not found")
        endif()
    elseif("ARCH" IN_LIST x_formats AND (WIN32 OR NOT BSDTAR_PROGRAM))
        message(FATAL_ERROR "Arch packages need bsdtar (libarchive) and a Linux build")
    endif()
    set(CPACK_GENERATOR ${x_formats})
    if("ARCH" IN_LIST x_formats)
        list(TRANSFORM CPACK_GENERATOR REPLACE "^ARCH$" "External")
        set(CPACK_EXTERNAL_ENABLE_STAGING ON)
        set(CPACK_EXTERNAL_PACKAGE_SCRIPT "${X_PACKAGING_DIR}/CPackArch.cmake")
    endif()

    if(WIN32)
        set(X_PKG_PREFIX "mingw64-")
        set(CPACK_X_RPM_PREFIX "/usr/x86_64-w64-mingw32/sys-root/mingw") # Fedora (mingw64-filesystem)
        set(CPACK_X_DEB_PREFIX "/usr/x86_64-w64-mingw32") # Debian / Ubuntu (mingw-w64)
        set(CPACK_RPM_PACKAGE_ARCHITECTURE "noarch")
        set(CPACK_DEBIAN_PACKAGE_ARCHITECTURE "all")
        set(CPACK_RPM_PACKAGE_AUTOREQPROV OFF)
        set(CPACK_RPM_SPEC_MORE_DEFINE "%define __os_install_post %{nil}\n%define debug_package %{nil}")
        set(CPACK_RPM_EXCLUDE_FROM_AUTO_FILELIST_ADDITION
            /usr/x86_64-w64-mingw32
            /usr/x86_64-w64-mingw32/sys-root
            /usr/x86_64-w64-mingw32/sys-root/mingw
            /usr/x86_64-w64-mingw32/sys-root/mingw/bin
            /usr/x86_64-w64-mingw32/sys-root/mingw/include
            /usr/x86_64-w64-mingw32/sys-root/mingw/lib
            /usr/x86_64-w64-mingw32/sys-root/mingw/share
            /usr/x86_64-w64-mingw32/sys-root/mingw/share/cmake
            /usr/x86_64-w64-mingw32/sys-root/mingw/share/licenses
        )
    else()
        set(X_PKG_PREFIX "")
        # A package built where dpkg is missing has no architecture, and apt ignores it
        set(CPACK_DEBIAN_PACKAGE_ARCHITECTURE "amd64")
        # On Debian, the dependencies of the programs are read from their shared libraries
        find_program(X_SHLIBDEPS_PROGRAM dpkg-shlibdeps)
        if(X_SHLIBDEPS_PROGRAM)
            set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)
        endif()
    endif()

    set(X_PKG_NUMBER 0) # 0 is impossible for a CI run number
    if(X_PKG_STABLE)
        set(X_PKG_CHANNEL "")
        set(X_PKG_MIRROR "-pre")
        set(X_PKG_NUMBER 1)
    else()
        set(X_PKG_CHANNEL "-pre")
        set(X_PKG_MIRROR "")
        if(X_PKG_RELEASE)
            set(X_PKG_NUMBER "${X_PKG_RELEASE}")
        endif()
    endif()
    set(CPACK_RPM_PACKAGE_RELEASE "${X_PKG_NUMBER}")
    set(CPACK_DEBIAN_PACKAGE_RELEASE "${X_PKG_NUMBER}")
    set(CPACK_ARCH_PACKAGE_RELEASE "${X_PKG_NUMBER}")

    set(CPACK_ARCH_PACKAGE_URL "${X_PKG_URL}")
    set(CPACK_ARCH_PACKAGE_PACKAGER "${CPACK_PACKAGE_VENDOR} <${CPACK_PACKAGE_CONTACT}>")
    set(CPACK_ARCH_PACKAGE_LICENSE "MIT")
    set(CPACK_ARCH_PACKAGE_ARCHITECTURE "${CMAKE_SYSTEM_PROCESSOR}")
    set(CPACK_RPM_PACKAGE_LICENSE "MIT")
    set(CPACK_DEBIAN_PACKAGE_MAINTAINER "TsukiNi22")
    set(CPACK_DEBIAN_PACKAGE_HOMEPAGE "${X_PKG_URL}")
    # xz: the repository is a git branch, it takes no file over 100 MB
    set(CPACK_DEBIAN_COMPRESSION_TYPE "xz")
endmacro()

# x_package(NAME <base> SUMMARY <text> [COMPONENT <install component>] [ARCH_ANY] [META] [SAME <base>...]
#           [RPM <requires>...] [DEB <depends>...] [ARCH <depends>...])
# SAME: packages of the same project (same version and channel). RPM / DEB / ARCH: written as they are
# META: the package only requires other ones, all it installs is a note (dpkg drops a package with no file at all as soon
#       as it unpacks another one; an empty Arch package is an error)
macro(x_package)
    cmake_parse_arguments(X_ONE "ARCH_ANY;META" "NAME;SUMMARY;COMPONENT" "SAME;RPM;DEB;ARCH" ${ARGN})

    set(x_name "${X_PKG_PREFIX}${X_ONE_NAME}")
    set(x_rpm ${X_ONE_RPM})
    set(x_deb ${X_ONE_DEB})
    set(x_arch ${X_ONE_ARCH})
    foreach(x_same ${X_ONE_SAME})
        set(x_other "${X_PKG_PREFIX}${x_same}${X_PKG_CHANNEL}")
        if(X_PKG_STABLE)
            list(APPEND x_rpm "${x_other} >= ${PROJECT_VERSION}")
            list(APPEND x_deb "${x_other} (>= ${PROJECT_VERSION})")
            list(APPEND x_arch "${x_other}>=${PROJECT_VERSION}")
        else()
            list(APPEND x_rpm "${x_other} = ${PROJECT_VERSION}-${X_PKG_NUMBER}")
            list(APPEND x_deb "${x_other} (= ${PROJECT_VERSION}-${X_PKG_NUMBER})")
            list(APPEND x_arch "${x_other}=${PROJECT_VERSION}-${X_PKG_NUMBER}")
        endif()
    endforeach()
    list(JOIN x_rpm ", " x_rpm)
    list(JOIN x_deb ", " x_deb)

    set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "${X_ONE_SUMMARY}")
    set(CPACK_ARCH_PACKAGE_DESCRIPTION "${X_ONE_SUMMARY}")
    if(X_ONE_COMPONENT)
        string(TOUPPER "${X_ONE_COMPONENT}" x_upper)
        set(x_rpm_key "CPACK_RPM_${x_upper}_PACKAGE")
        set(x_deb_key "CPACK_DEBIAN_${x_upper}_PACKAGE")
        set(x_arch_key "CPACK_ARCH_${x_upper}_PACKAGE")
        set(CPACK_RPM_COMPONENT_INSTALL ON)
        set(CPACK_DEB_COMPONENT_INSTALL ON)
        list(APPEND CPACK_COMPONENTS_ALL "${X_ONE_COMPONENT}")
    else()
        set(x_rpm_key "CPACK_RPM_PACKAGE")
        set(x_deb_key "CPACK_DEBIAN_PACKAGE")
        set(x_arch_key "CPACK_ARCH_PACKAGE")
    endif()

    set(${x_rpm_key}_NAME "${x_name}${X_PKG_CHANNEL}")
    set(${x_deb_key}_NAME "${x_name}${X_PKG_CHANNEL}")
    set(${x_arch_key}_NAME "${x_name}${X_PKG_CHANNEL}")
    set(${x_rpm_key}_REQUIRES "${x_rpm}")
    set(${x_deb_key}_DEPENDS "${x_deb}")
    set(${x_arch_key}_DEPENDS "${x_arch}")
    if(X_ONE_ARCH_ANY)
        set(${x_arch_key}_ARCHITECTURE "any")
    endif()
    set(${x_arch_key}_META ${X_ONE_META})
    if(X_ONE_META)
        set(x_component "")
        if(X_ONE_COMPONENT)
            set(x_component COMPONENT "${X_ONE_COMPONENT}")
        endif()
        set(x_note "${CMAKE_BINARY_DIR}/x-meta/${x_name}${X_PKG_CHANNEL}/README")
        file(WRITE "${x_note}" "A meta package: it only requires other packages.\n${X_PKG_URL}\n")
        install(FILES "${x_note}" DESTINATION "share/doc/${x_name}${X_PKG_CHANNEL}" ${x_component})
    endif()

    # One channel at a time; a stable package replaces an older pre-release
    if(X_PKG_STABLE)
        set(${x_rpm_key}_OBSOLETES "${x_name}${X_PKG_MIRROR} <= ${PROJECT_VERSION}")
        set(${x_deb_key}_REPLACES "${x_name}${X_PKG_MIRROR} (<= ${PROJECT_VERSION})")
        set(${x_arch_key}_REPLACES "${x_name}${X_PKG_MIRROR}<=${PROJECT_VERSION}")
    endif()
    set(${x_rpm_key}_CONFLICTS "${x_name}${X_PKG_MIRROR}")
    set(${x_deb_key}_CONFLICTS "${x_name}${X_PKG_MIRROR}")
    set(${x_deb_key}_BREAKS "${x_name}${X_PKG_MIRROR}")
    set(${x_arch_key}_CONFLICTS "${x_name}${X_PKG_MIRROR}")
endmacro()

# Last call: CPack reads the variables set above
macro(x_packaging_end)
    include(CPack)
endmacro()
