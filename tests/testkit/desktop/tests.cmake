set(x_testkit_desktop_tests_platform "")
if(X_PLATFORM STREQUAL "linux")
    set(x_testkit_desktop_tests_platform FakeCompositor.cpp)
endif()

x_tests(testkit_desktop
    SOURCES
        FakeWindows.cpp
        FakeInjector.cpp
        FakeClipboard.cpp
        ${x_testkit_desktop_tests_platform}
)
