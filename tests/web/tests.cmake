x_tests(web
    SOURCES
        assets/Assets.cpp
        assets/serve.cpp
)

# The table of types is written twice (x::net::content_type and embed.py): both are compared
if(TARGET unit_tests_web)
    target_compile_definitions(unit_tests_web PRIVATE TESTS_WEB_EMBED="${CMAKE_SOURCE_DIR}/web/pack/embed.py")
endif()

# The web components which have logic run on node, without a browser
find_program(X_NODE NAMES node nodejs)
if(X_NODE)
    add_test(NAME web_delivery
        COMMAND ${X_NODE} ${CMAKE_CURRENT_LIST_DIR}/delivery.test.js ${CMAKE_SOURCE_DIR}/web/components/delivery.js)
    add_test(NAME web_overlay
        COMMAND ${X_NODE} ${CMAKE_CURRENT_LIST_DIR}/overlay.test.js ${CMAKE_SOURCE_DIR}/web/components/overlay.js)
endif()
