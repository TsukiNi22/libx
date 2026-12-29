set(x_desktop_tests_platform "")
set(x_desktop_tests_libraries x::testkit_desktop)
# the sockets, the commands and the compositors are of Linux
if(X_PLATFORM STREQUAL "linux")
    set(x_desktop_tests_platform
        platform/linux/socket.cpp
        platform/linux/window/factory.cpp
        platform/linux/window/SwayWindows.cpp
        platform/linux/window/HyprlandWindows.cpp
        platform/linux/screen/monitors.cpp
    )
    # against a real X server (Xvfb): the test is its client, the only one linked to libX11
    find_library(X_TESTS_LIBX11 NAMES X11)
    if(X_TESTS_LIBX11)
        list(APPEND x_desktop_tests_platform platform/linux/server.cpp)
        list(APPEND x_desktop_tests_libraries ${X_TESTS_LIBX11})
    endif()
endif()

x_tests(desktop
    SOURCES
        session.cpp
        doctor.cpp
        window/IWindows.cpp
        input/ICapture.cpp
        input/IInjector.cpp
        input/keymap.cpp
        input/Layout.cpp
        input/plan.cpp
        clipboard/IClipboard.cpp
        clipboard/content.cpp
        clipboard/TextWatch.cpp
        screen/Image.cpp
        screen/compose.cpp
        accessibility/filter.cpp
        audio/VoiceDetector.cpp
        hidden/wayland.cpp
        input/freeze.cpp
        input/hotkey.cpp
        factories.cpp
        ${x_desktop_tests_platform}
    LIBRARIES ${x_desktop_tests_libraries}
)

# The plain Java of the Android shell (links, versions), checked when a JDK is here
find_program(X_JAVAC NAMES javac)
if(X_JAVAC AND NOT WIN32 AND TARGET x_desktop)
    add_test(NAME android_shell COMMAND bash ${CMAKE_SOURCE_DIR}/android/shell/check.sh)
endif()
