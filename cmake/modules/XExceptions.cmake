#**************************************************************#
#Edition:
#**  24/12/2026 by Tsukini
#
#File Name:
#**  XExceptions.cmake
#
#File Description:
#**  x_exception_header(<target> CONFIG <folder> OUTPUT <header.hpp>)
#**  The exception codes of a project: the JSON files of <folder> into the header of
#**  utils::exception::ExternalCode, written again when one of them changes, before <target> is built. Relative
#**  paths start at the current source folder. Several targets may ask the same header
#**************************************************************#

include_guard(GLOBAL)

function(x_exception_header target)
    cmake_parse_arguments(PARSE_ARGV 1 ARG "" "CONFIG;OUTPUT" "")
    if(DEFINED ARG_UNPARSED_ARGUMENTS)
        message(FATAL_ERROR "x_exception_header: unknown arguments: ${ARG_UNPARSED_ARGUMENTS}")
    endif()
    foreach(option CONFIG OUTPUT)
        if(NOT DEFINED ARG_${option})
            message(FATAL_ERROR "x_exception_header: ${option} is required")
        endif()
    endforeach()
    get_filename_component(config "${ARG_CONFIG}" ABSOLUTE BASE_DIR "${CMAKE_CURRENT_SOURCE_DIR}")
    get_filename_component(output "${ARG_OUTPUT}" ABSOLUTE BASE_DIR "${CMAKE_CURRENT_SOURCE_DIR}")
    if(NOT IS_DIRECTORY "${config}")
        message(FATAL_ERROR "x_exception_header: no such folder: ${config}")
    endif()

    # One rule per header
    string(MD5 key "${output}")
    get_property(rule GLOBAL PROPERTY _X_EXCEPTION_HEADER_${key})
    if(NOT rule)
        find_package(Python3 REQUIRED COMPONENTS Interpreter)
        set(generator "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/exception/generate_exception_header.py")
        file(GLOB_RECURSE configs CONFIGURE_DEPENDS "${config}/*.json")
        add_custom_command(
            OUTPUT "${output}"
            COMMAND "${Python3_EXECUTABLE}" -I "${generator}" --config "${config}" --output "${output}"
            WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
            DEPENDS ${configs} "${generator}"
            COMMENT "Generating the exception header of ${target}"
            VERBATIM
        )
        set(rule ${target}_exception_header)
        add_custom_target(${rule} ALL DEPENDS "${output}") # ALL: also for a header-only project
        set_property(GLOBAL PROPERTY _X_EXCEPTION_HEADER_${key} ${rule})
    endif()
    add_dependencies(${target} ${rule})
endfunction()
