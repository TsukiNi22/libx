x_tests(web
    SOURCES
        assets/Assets.cpp
        assets/serve.cpp
)

# The table of types is written twice (x::net::content_type and embed.py): both are compared
if(TARGET unit_tests_web)
    target_compile_definitions(unit_tests_web PRIVATE TESTS_WEB_EMBED="${CMAKE_SOURCE_DIR}/web/pack/embed.py")
endif()
