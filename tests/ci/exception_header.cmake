#**************************************************************#
#Edition:
#**  24/12/2026 by Tsukini
#
#File Name:
#**  exception_header.cmake
#
#File Description:
#**  Test of the generator of the exception headers: cmake -DWORK=<folder> -P exception_header.cmake
#**************************************************************#

if(NOT WORK)
    message(FATAL_ERROR "WORK is needed")
endif()
find_program(PYTHON NAMES python3 python REQUIRED)
set(GENERATOR "${CMAKE_CURRENT_LIST_DIR}/../../cmake/modules/exception/generate_exception_header.py")
set(HEADER "${WORK}/include/some_codes.hpp")

# Runs the generator on the codes of WORK/config, its status in `status`
function(generate)
    execute_process(
        COMMAND "${PYTHON}" -I "${GENERATOR}" --config "${WORK}/config" --output "${HEADER}"
        WORKING_DIRECTORY "${WORK}"
        RESULT_VARIABLE result
        ERROR_QUIET
    )
    set(status ${result} PARENT_SCOPE)
endfunction()

function(expect text)
    file(READ "${HEADER}" content)
    string(FIND "${content}" "${text}" at)
    if(at EQUAL -1)
        message(FATAL_ERROR "Missing in the header: ${text}")
    endif()
endfunction()

file(REMOVE_RECURSE "${WORK}")
file(WRITE "${WORK}/config/global.json" [=[
{"errors": [
    {"code": "Config", "message": "A \"bad\" file", "info": "Check it", "restrictions": ["Warning", "Error"]},
    {"code": "Other", "message": "Else"}
]}
]=])
generate()
if(NOT status EQUAL 0)
    message(FATAL_ERROR "The generator failed: ${status}")
endif()
expect("#ifndef SOME_CODES_H")
expect("enum class ExternalCode: std::size_t {")
expect("{utils::exception::ExternalCode::Config, \"A \\\"bad\\\" file\"},")
expect("{utils::exception::ExternalCode::Config, \"Check it\"},")
expect("{utils::exception::ExternalCode::Other, nullptr},")
expect("{utils::exception::ExternalCode::Config, 0b1100}, // allow: Warning, Error")
expect("{utils::exception::ExternalCode::Other, 0b0000}, // allow: All")
expect("Generated from the files in 'config/'")

# A code twice, a reserved one and a broken file are refused
foreach(wrong
    [=[{"errors": [{"code": "Config", "message": "Again"}]}]=]
    [=[{"errors": [{"code": "Undefined", "message": "Reserved"}]}]=]
    "{"
)
    file(WRITE "${WORK}/config/more.json" "${wrong}")
    generate()
    if(status EQUAL 0)
        message(FATAL_ERROR "Not refused: ${wrong}")
    endif()
endforeach()
file(REMOVE_RECURSE "${WORK}")
