# cmake -DROOT=<root> -P: list the .cpp of src/ that no section builds
file(GLOB_RECURSE sources RELATIVE "${ROOT}" "${ROOT}/src/*.cpp")
file(READ "${ROOT}/cmake/internal/XSections.cmake" sections)

foreach(source ${sources})
    string(REGEX REPLACE "platform/(linux|windows)/" "platform/\${X_PLATFORM}/" listed "${source}")
    string(FIND "${sections}" "${listed}" found)
    if(found EQUAL -1)
        message("not built: ${source}")
    endif()
endforeach()
