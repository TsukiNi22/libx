# x_web_pack(<target> FOLDER <folder> NAME <function> [NAMESPACE <namespace>])
# The files of <folder> are embedded in <target>: `x::web::Pack <namespace>::<function>(void)`, declared by the
# generated header <web_pack/<function>.hpp>. Built again when a file changes
include_guard(GLOBAL)
set(X_WEB_EMBED "${CMAKE_CURRENT_LIST_DIR}/embed.py")

function(x_web_pack TARGET)
    cmake_parse_arguments(ARG "" "FOLDER;NAME;NAMESPACE" "" ${ARGN})
    if(NOT ARG_FOLDER OR NOT ARG_NAME)
        message(FATAL_ERROR "x_web_pack: FOLDER and NAME are needed")
    endif()
    if(NOT ARG_NAMESPACE)
        set(ARG_NAMESPACE x::web::app)
    endif()
    find_program(X_PYTHON NAMES python3 python REQUIRED)
    get_filename_component(folder "${ARG_FOLDER}" ABSOLUTE)

    set(output "${CMAKE_CURRENT_BINARY_DIR}/web_pack_${TARGET}")
    set(source "${output}/${ARG_NAME}.cpp")
    set(header "${output}/web_pack/${ARG_NAME}.hpp")
    file(GLOB_RECURSE files CONFIGURE_DEPENDS "${folder}/*")

    add_custom_command(
        OUTPUT "${source}" "${header}"
        COMMAND ${X_PYTHON} -I "${X_WEB_EMBED}"
            --folder "${folder}" --cpp "${source}" --header "${header}"
            --namespace "${ARG_NAMESPACE}" --name "${ARG_NAME}"
        DEPENDS ${files} "${X_WEB_EMBED}"
        COMMENT "Pack the web files of ${folder}"
        VERBATIM
    )
    target_sources(${TARGET} PRIVATE "${source}")
    target_include_directories(${TARGET} PRIVATE "${output}")
    target_link_libraries(${TARGET} PRIVATE x::web)
endfunction()
