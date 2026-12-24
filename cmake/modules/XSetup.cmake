#**************************************************************#
#Edition:
#**  24/12/2026 by Tsukini
#
#File Name:
#**  XSetup.cmake
#
#File Description:
#**  x_setup_script(NAME <name> URL <https url> OUTPUT <file> [PACKAGE <package>] [KEY <key file>])
#**  The setup.sh of a project, from the template of libx: it registers the signed package mirror published at
#**  <url> (RPM, DEB, Arch) and installs <package> with --install. NAME: the repository (<name>.repo), PACKAGE:
#**  NAME by default, KEY: the public key at <url>. Written at configure time, executable
#**************************************************************#

include_guard(GLOBAL)

function(x_setup_script)
    cmake_parse_arguments(PARSE_ARGV 0 ARG "" "NAME;URL;OUTPUT;PACKAGE;KEY" "")
    if(DEFINED ARG_UNPARSED_ARGUMENTS)
        message(FATAL_ERROR "x_setup_script: unknown arguments: ${ARG_UNPARSED_ARGUMENTS}")
    endif()
    foreach(option NAME URL OUTPUT)
        if(NOT DEFINED ARG_${option})
            message(FATAL_ERROR "x_setup_script: ${option} is required")
        endif()
    endforeach()
    if(NOT DEFINED ARG_PACKAGE)
        set(ARG_PACKAGE "${ARG_NAME}")
    endif()
    if(NOT DEFINED ARG_KEY)
        set(ARG_KEY "RPM-GPG-KEY-tsukini")
    endif()

    # The values are written in a script run as root: nothing a shell could read as code
    foreach(option NAME PACKAGE KEY)
        if(NOT ARG_${option} MATCHES "^[A-Za-z0-9][A-Za-z0-9._+-]*$")
            message(FATAL_ERROR "x_setup_script: invalid ${option}: ${ARG_${option}}")
        endif()
    endforeach()
    string(REGEX REPLACE "/+$" "" url "${ARG_URL}")
    if(NOT url MATCHES "^https://[A-Za-z0-9._~/:%+-]+$")
        message(FATAL_ERROR "x_setup_script: not an https URL: ${ARG_URL}")
    endif()

    set(X_SETUP_NAME "${ARG_NAME}")
    set(X_SETUP_URL "${url}")
    set(X_SETUP_KEY "${ARG_KEY}")
    set(X_SETUP_PACKAGE "${ARG_PACKAGE}")
    get_filename_component(output "${ARG_OUTPUT}" ABSOLUTE BASE_DIR "${CMAKE_CURRENT_SOURCE_DIR}")
    configure_file("${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../templates/setup.sh.in" "${output}" @ONLY NEWLINE_STYLE UNIX)
    file(CHMOD "${output}" PERMISSIONS
        OWNER_READ OWNER_WRITE OWNER_EXECUTE
        GROUP_READ GROUP_EXECUTE
        WORLD_READ WORLD_EXECUTE
    )
endfunction()
