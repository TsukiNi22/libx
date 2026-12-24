# The scripts of ci/, run by bash: on the host of the sections only
if(NOT WIN32)
    add_test(NAME Ci.Scripts COMMAND bash ${CMAKE_CURRENT_LIST_DIR}/scripts.sh ${CMAKE_SOURCE_DIR}/ci/scripts)
    set_tests_properties(Ci.Scripts PROPERTIES TIMEOUT 120)
endif()

add_test(NAME Ci.ExceptionHeader
    COMMAND ${CMAKE_COMMAND} -DWORK=${CMAKE_CURRENT_BINARY_DIR}/exception_header -P ${CMAKE_CURRENT_LIST_DIR}/exception_header.cmake
)
set_tests_properties(Ci.ExceptionHeader PROPERTIES TIMEOUT 120)

add_test(NAME Ci.SetupScript
    COMMAND ${CMAKE_COMMAND} -DWORK=${CMAKE_CURRENT_BINARY_DIR}/setup_script -P ${CMAKE_CURRENT_LIST_DIR}/setup_script.cmake
)
set_tests_properties(Ci.SetupScript PROPERTIES TIMEOUT 120)
