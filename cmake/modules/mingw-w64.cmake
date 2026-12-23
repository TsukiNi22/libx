#**************************************************************#
#Edition:
#**  07/10/2026 by Tsukini
#
#File Name:
#**  mingw-w64.cmake
#
#File Description:
#**  Toolchain used to cross compile the x projects for Windows
#**  cmake -S . -B build-win -DCMAKE_TOOLCHAIN_FILE=cmake/modules/mingw-w64.cmake
#**************************************************************#

set(CMAKE_SYSTEM_NAME Windows)
set(CMAKE_SYSTEM_PROCESSOR x86_64)

# Toolchain prefix (override with -DMINGW_PREFIX=<triplet>)
if(NOT DEFINED MINGW_PREFIX)
    set(MINGW_PREFIX x86_64-w64-mingw32)
endif()

# Full paths: a bare name set again on a second configure is refused by the projects fetched
find_program(MINGW_C_COMPILER ${MINGW_PREFIX}-gcc REQUIRED)
find_program(MINGW_CXX_COMPILER ${MINGW_PREFIX}-g++ REQUIRED)
find_program(MINGW_RC_COMPILER ${MINGW_PREFIX}-windres REQUIRED)
set(CMAKE_C_COMPILER ${MINGW_C_COMPILER})
set(CMAKE_CXX_COMPILER ${MINGW_CXX_COMPILER})
set(CMAKE_RC_COMPILER ${MINGW_RC_COMPILER})

# find_package(Qt6) loads the toolchain Qt was built with, which leaves bare compiler names behind: a second
# configure then fails in the projects fetched (googletest). Qt is told to load this one instead
set(QT_CHAINLOAD_TOOLCHAIN_FILE ${CMAKE_CURRENT_LIST_FILE})

# Sysroot of the target (Fedora: mingw64-*, Debian/Ubuntu: mingw-w64)
foreach(root /usr/${MINGW_PREFIX}/sys-root/mingw /usr/${MINGW_PREFIX})
    if(EXISTS ${root})
        list(APPEND CMAKE_FIND_ROOT_PATH ${root})
    endif()
endforeach()
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)  # Host programs (python3, ccache)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)   # Target libraries (OpenSSL)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)

# Run the tests with wine when available (dll of the sysroot found through WINEPATH)
find_program(WINE_PROGRAM NAMES wine64 wine)
if(WINE_PROGRAM)
    list(GET CMAKE_FIND_ROOT_PATH 0 MINGW_SYSROOT)
    set(CMAKE_CROSSCOMPILING_EMULATOR
        ${CMAKE_COMMAND} -E env WINEPATH=${MINGW_SYSROOT}/bin WINEDEBUG=-all
        ${WINE_PROGRAM}
    )
endif()
