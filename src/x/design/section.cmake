# x::design: colors, sizes, shortcuts and texts of design/*.json, shared by ui, web, term and the docs
include_guard(GLOBAL)

# The tables of design/*.json are generated at configure time, again when one of them changes
find_program(X_PYTHON NAMES python3 python)
set(X_DESIGN_HEADER "${CMAKE_BINARY_DIR}/include/x/design/tables.hpp")
set(X_DESIGN_CSS "${CMAKE_BINARY_DIR}/design/tokens.css")
set(X_DESIGN_JS "${CMAKE_BINARY_DIR}/design/design.js")

if(NOT X_PYTHON)
    x_section_missing(design "python3")
    return()
endif()

file(GLOB x_design_sources CONFIGURE_DEPENDS
    ${CMAKE_SOURCE_DIR}/design/*.json ${CMAKE_SOURCE_DIR}/design/texts/*.json
)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${x_design_sources} ${CMAKE_SOURCE_DIR}/design/generate.py)
execute_process(
    COMMAND ${X_PYTHON} -I ${CMAKE_SOURCE_DIR}/design/generate.py
        --header ${X_DESIGN_HEADER} --css ${X_DESIGN_CSS} --js ${X_DESIGN_JS}
    RESULT_VARIABLE x_design_result
)
if(NOT x_design_result EQUAL 0)
    message(FATAL_ERROR "libx: design/generate.py failed")
endif()

x_section(design
    SOURCES
        colors.cpp
        shortcuts.cpp
        Texts.cpp
    DEPENDS x::app utils::utils
)

# Installed beside the headers (generated) and in share/libx/design (docs, other builds)
if(TARGET x_design AND NOT LIBX_PACKAGE)
    include(GNUInstallDirs)
    install(FILES ${X_DESIGN_HEADER} DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/x/design COMPONENT headers)
    install(FILES ${X_DESIGN_CSS} ${X_DESIGN_JS} DESTINATION ${CMAKE_INSTALL_DATADIR}/libx/design COMPONENT headers)
endif()
