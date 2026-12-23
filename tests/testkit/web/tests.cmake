x_tests(testkit_web
    SOURCES
        Marionette.cpp
        Browser.cpp
        Firefox.cpp
)

# The real browser test opens the components of libx: skipped without the web section or without Firefox
if(TARGET unit_tests_testkit_web AND TARGET x_web)
    add_dependencies(unit_tests_testkit_web x_web) # x.css and x.js are written by its pack step
    target_compile_definitions(unit_tests_testkit_web PRIVATE TESTS_WEB_EXPORT="${CMAKE_BINARY_DIR}/web/x")
endif()
