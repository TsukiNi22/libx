# The scripts of ci/, run by bash: on the host of the sections only
if(NOT WIN32)
    add_test(NAME Ci.Scripts COMMAND bash ${CMAKE_CURRENT_LIST_DIR}/scripts.sh ${CMAKE_SOURCE_DIR}/ci/scripts)
    set_tests_properties(Ci.Scripts PROPERTIES TIMEOUT 120)

    # install.ps1, where PowerShell is installed; the CI also runs it on Windows
    find_program(X_PWSH_EXECUTABLE pwsh)
    if(X_PWSH_EXECUTABLE)
        add_test(NAME Ci.InstallScript COMMAND ${X_PWSH_EXECUTABLE} -NoProfile -File ${CMAKE_CURRENT_LIST_DIR}/install_script.ps1)
        set_tests_properties(Ci.InstallScript PROPERTIES TIMEOUT 120)
    endif()
endif()

add_test(NAME Ci.ExceptionHeader
    COMMAND ${CMAKE_COMMAND} -DWORK=${CMAKE_CURRENT_BINARY_DIR}/exception_header -P ${CMAKE_CURRENT_LIST_DIR}/exception_header.cmake
)
set_tests_properties(Ci.ExceptionHeader PROPERTIES TIMEOUT 120)

add_test(NAME Ci.SetupScript
    COMMAND ${CMAKE_COMMAND} -DWORK=${CMAKE_CURRENT_BINARY_DIR}/setup_script -P ${CMAKE_CURRENT_LIST_DIR}/setup_script.cmake
)
set_tests_properties(Ci.SetupScript PROPERTIES TIMEOUT 120)
