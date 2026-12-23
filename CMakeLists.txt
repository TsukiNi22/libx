cmake_minimum_required(VERSION 3.20)
set(TARGET libx)
set(CMAKE_CXX_COMPILER clang++)
project(${TARGET} VERSION 0.7.0 LANGUAGES CXX)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_SOURCE_DIR}/cmake/modules" "${CMAKE_SOURCE_DIR}/cmake/internal")

# =========================
# Options
# =========================
option(LIBX_STABLE_RELEASE "Channel as stable release" OFF)
option(LIBX_PACKAGE "Build the global package (metapackage)" OFF)
option(LIBX_DEV_PACKAGE "Build the headers / CMake package" OFF)
set(LIBX_SECTION_PACKAGE "" CACHE STRING "Build the libx-<section>-dev of this heavy section")
if(LIBX_SECTION_PACKAGE) # empty as the global package: it installs nothing
    set(LIBX_PACKAGE ON)
endif()
option(BUILD_TESTS "Build unit tests" OFF)

# =========================
# Compilateur & Standard
# =========================
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# =========================
# Requirement
# =========================
find_package(utils 5.0.0 CONFIG REQUIRED) # exceptions, arguments, attributes
include(XThirdParty) # nlohmann_json (public headers) & toml++ (private)

find_program(CCACHE_PROGRAM ccache)
if (CCACHE_PROGRAM)
    set(CMAKE_CXX_COMPILER_LAUNCHER "${CCACHE_PROGRAM}")
endif()

# =========================
# Warnings
# =========================
add_compile_options(
    -W
    -Wall
    -Wextra
    -Wpedantic
    -Wunused-parameter
    -Wshadow
    -Wuninitialized
)
# windows.h lean: its winioctl.h has a field named _unused, an attribute of libutils
if(WIN32)
    add_compile_definitions(WIN32_LEAN_AND_MEAN=) # as defined by the sources: no redefinition
endif()

# =========================
# Sources
# =========================
include(XSections) # one static library x::<section> per section, declared by src/x/<section>/section.cmake

# =========================
# Special Targets
# =========================
if(BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

# =========================
# Release (build Debug, Asan & Optimized)
# =========================
include(XRelease)

# =========================
# Installation
# =========================
include(XInstall)

# =========================
# Utils
# =========================
add_custom_target(get_unregistered_files
    COMMAND ${CMAKE_COMMAND} -DROOT=${CMAKE_SOURCE_DIR} -P ${CMAKE_SOURCE_DIR}/cmake/internal/XUnregistered.cmake
    COMMENT "Sources of src/ and tests/ missing from their section.cmake / tests.cmake"
    VERBATIM
)

# =========================
# Package Building
# =========================
include(XPackages)
