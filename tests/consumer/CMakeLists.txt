# A project outside libx, built against the installed package: the smoke test of the packages
cmake_minimum_required(VERSION 3.20)
project(libx_consumer LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(sections
    app design security term desktop net xid web suite mcp
    testkit testkit_desktop testkit_net testkit_security testkit_suite testkit_term testkit_web
)
find_package(libx 0.9 CONFIG REQUIRED COMPONENTS ${sections} OPTIONAL_COMPONENTS ui testkit_ui) # Qt

add_executable(consumer main.cpp)
list(TRANSFORM sections PREPEND "x::")
target_link_libraries(consumer PRIVATE ${sections})
x_web_pack(consumer FOLDER web NAME assets)
if(TARGET x::testkit_ui AND NOT WIN32)
    target_link_libraries(consumer PRIVATE x::ui x::testkit_ui)
    target_compile_definitions(consumer PRIVATE CONSUMER_UI)
endif()
if(WIN32)
    target_link_options(consumer PRIVATE -static)
endif()
