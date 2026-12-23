# A project outside libx, built against the installed package: the smoke test of the packages
cmake_minimum_required(VERSION 3.20)
project(libx_consumer LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(libx 0.1 CONFIG REQUIRED COMPONENTS app testkit)

add_executable(consumer main.cpp)
target_link_libraries(consumer PRIVATE x::app x::testkit)
if(WIN32)
    target_link_options(consumer PRIVATE -static)
endif()
