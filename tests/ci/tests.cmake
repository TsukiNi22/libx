# The scripts of ci/, run by bash: on the host of the sections only
if(NOT WIN32)
    add_test(NAME Ci.Scripts COMMAND bash ${CMAKE_CURRENT_LIST_DIR}/scripts.sh ${CMAKE_SOURCE_DIR}/ci/scripts)
    set_tests_properties(Ci.Scripts PROPERTIES TIMEOUT 120)
endif()
