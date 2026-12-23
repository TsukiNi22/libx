# x::desktop: the windows of the session, keyboard and mouse injection, the clipboard. Every optional library of
# Linux (libXtst, libxkbcommon, libdbus...) is loaded when it is needed, its absence is told by the doctor
include_guard(GLOBAL)

set(x_desktop_find "Threads")
set(x_desktop_system Threads::Threads ${CMAKE_DL_LIBS})
set(x_desktop_platform
    platform/${X_PLATFORM}/session.cpp
)

if(X_PLATFORM STREQUAL "linux")
    list(APPEND x_desktop_find "X11")
    list(APPEND x_desktop_platform
        platform/linux/socket.cpp
        platform/linux/dbus.cpp
        platform/linux/x11.cpp
        platform/linux/window/factory.cpp
        platform/linux/window/SwayWindows.cpp
        platform/linux/window/HyprlandWindows.cpp
        platform/linux/window/KWinWindows.cpp
        platform/linux/window/ShellWindows.cpp
        platform/linux/window/X11Windows.cpp
        platform/linux/input/factory.cpp
        platform/linux/input/leds.cpp
        platform/linux/input/xkb.cpp
        platform/linux/input/UInputInjector.cpp
        platform/linux/input/XTestInjector.cpp
        platform/linux/input/capture.cpp
        platform/linux/clipboard/factory.cpp
        platform/linux/clipboard/X11Clipboard.cpp
        platform/linux/clipboard/X11Request.cpp
        platform/linux/clipboard/WlClipboard.cpp
    )
else()
    list(APPEND x_desktop_platform
        platform/${X_PLATFORM}/windows.cpp
        platform/${X_PLATFORM}/injector.cpp
        platform/${X_PLATFORM}/capture.cpp
        platform/${X_PLATFORM}/clipboard.cpp
    )
endif()

if(X_PLATFORM STREQUAL "windows")
    list(APPEND x_desktop_system user32 shell32)
elseif(X_PLATFORM STREQUAL "macos")
    list(APPEND x_desktop_system "-framework ApplicationServices" "-framework Carbon")
endif()

x_section(desktop
    SOURCES
        ## session
        session.cpp
        doctor.cpp

        ## window
        window/IWindows.cpp

        ## input
        input/keymap.cpp
        input/Layout.cpp
        input/plan.cpp

        ## clipboard
        clipboard/content.cpp
        clipboard/TextWatch.cpp

        ## platform
        ${x_desktop_platform}
    DEPENDS x::app utils::utils
    PRIVATE_DEPENDS ${x_desktop_system}
    FIND ${x_desktop_find}
    REQUIRES_RPM libX11-devel libXfixes-devel
    REQUIRES_DEB libx11-dev libxfixes-dev
    REQUIRES_ARCH libx11 libxfixes
)

# The Android application the programs of the desktop build for their phone interface (share/libx/android)
if(TARGET x_desktop AND NOT WIN32)
    x_data(desktop android/shell android/shell)
endif()
