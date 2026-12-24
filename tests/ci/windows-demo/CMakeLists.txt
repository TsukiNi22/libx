#**************************************************************#
#Edition:
#**  24/12/2026 by Tsukini
#
#File Name:
#**  CMakeLists.txt
#
#File Description:
#**  Program of the CI for the Windows installer and XWindows.cmake: cross built by .github/workflows/ci.yml,
#**  no part of the build of libx
#**  cmake -S tests/ci/windows-demo -B <build> -DCMAKE_TOOLCHAIN_FILE=<mingw-w64.cmake> -DX_DEMO_ICON=<file.ico>
#**************************************************************#

cmake_minimum_required(VERSION 3.20)
project(x-demo VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(${CMAKE_CURRENT_SOURCE_DIR}/../../../cmake/modules/XWindows.cmake)

add_executable(x-demo main.cpp)
x_windows_resources(x-demo ICON "${X_DEMO_ICON}" DESCRIPTION "Demo of the Windows installer of libx")
