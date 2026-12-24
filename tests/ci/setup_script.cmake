#**************************************************************#
#Edition:
#**  24/12/2026 by Tsukini
#
#File Name:
#**  setup_script.cmake
#
#File Description:
#**  Test of x_setup_script, the script is read and never set up anything:
#**  cmake -DWORK=<folder> -P setup_script.cmake
#**************************************************************#

include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/modules/XSetup.cmake")

# The sub-process of the refused values
if(DEFINED WRONG_URL)
    x_setup_script(NAME xfoo URL "${WRONG_URL}" OUTPUT "${WORK}/wrong.sh")
    return()
endif()

if(NOT WORK)
    message(FATAL_ERROR "WORK is needed")
endif()
file(REMOVE_RECURSE "${WORK}")
x_setup_script(NAME xfoo URL https://example.org/xfoo/ OUTPUT "${WORK}/setup.sh" PACKAGE libxfoo)

file(READ "${WORK}/setup.sh" content)
foreach(text [=[REPO="xfoo"]=] [=[BASE_URL="https://example.org/xfoo"]=] [=[PACKAGE="libxfoo"]=] "RPM-GPG-KEY-tsukini")
    string(FIND "${content}" "${text}" at)
    if(at EQUAL -1)
        message(FATAL_ERROR "Missing in the script: ${text}")
    endif()
endforeach()
if(content MATCHES "@X_SETUP")
    message(FATAL_ERROR "A value was not written")
endif()

foreach(url http://example.org "https://example.org/\$(id)" "https://example.org/a\"b")
    execute_process(
        COMMAND "${CMAKE_COMMAND}" "-DWORK=${WORK}" "-DWRONG_URL=${url}" -P "${CMAKE_CURRENT_LIST_FILE}"
        RESULT_VARIABLE status
        ERROR_QUIET
    )
    if(status EQUAL 0)
        message(FATAL_ERROR "Not refused: ${url}")
    endif()
endforeach()

# Syntax and arguments, both end before anything is done
find_program(BASH bash)
if(BASH)
    execute_process(COMMAND "${BASH}" -n "${WORK}/setup.sh" RESULT_VARIABLE status)
    if(NOT status EQUAL 0)
        message(FATAL_ERROR "bash refuses the script")
    endif()
    execute_process(COMMAND "${BASH}" "${WORK}/setup.sh" --help RESULT_VARIABLE status OUTPUT_VARIABLE usage)
    if(NOT status EQUAL 1 OR NOT usage MATCHES "libxfoo-pre")
        message(FATAL_ERROR "Unexpected usage (${status}): ${usage}")
    endif()
endif()
file(REMOVE_RECURSE "${WORK}")
