# x::testkit_desktop: the windows, the injector and the clipboard in memory, a compositor on a socket
include_guard(GLOBAL)

# the compositors reached by a socket are of Linux
set(x_testkit_desktop_platform "")
if(X_PLATFORM STREQUAL "linux")
    set(x_testkit_desktop_platform FakeCompositor.cpp)
endif()

x_section(testkit_desktop
    SOURCES
        FakeWindows.cpp
        FakeInjector.cpp
        FakeClipboard.cpp
        ${x_testkit_desktop_platform}
    DEPENDS x::testkit x::desktop utils::utils
)
