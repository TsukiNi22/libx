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

        ## eyes and hands
        platform/linux/portal.cpp
        platform/linux/screen/factory.cpp
        platform/linux/screen/X11Camera.cpp
        platform/linux/screen/WlrootsCamera.cpp
        platform/linux/screen/PortalCamera.cpp
        platform/linux/screen/pipewire.cpp
        platform/linux/accessibility.cpp
        platform/linux/hotkey.cpp
        platform/linux/wayland.cpp
        platform/linux/hidden.cpp
        platform/linux/notifications.cpp
        platform/linux/audio.cpp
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
    list(APPEND x_desktop_platform
        platform/windows/screen.cpp
        platform/windows/accessibility.cpp
        platform/windows/worker.cpp
        platform/windows/hotkey.cpp
        platform/windows/hidden.cpp
        platform/windows/notifications.cpp
        platform/windows/audio.cpp
    )
elseif(X_PLATFORM STREQUAL "macos")
    list(APPEND x_desktop_platform platform/macos/unavailable.cpp)
endif()

if(X_PLATFORM STREQUAL "windows")
    list(APPEND x_desktop_system user32 shell32 gdi32 ole32 oleaut32 windowscodecs uuid)
elseif(X_PLATFORM STREQUAL "macos")
    list(APPEND x_desktop_system "-framework ApplicationServices" "-framework Carbon")
endif()

# Screen pictures: PNG always, JPEG by libturbojpeg (the same ABI in every distribution, libjpeg has several), else by
# libjpeg (Windows: Fedora has no MinGW libturbojpeg)
list(APPEND x_desktop_find "PNG")
list(APPEND x_desktop_system PNG::PNG)
if(X_PLATFORM STREQUAL "linux")
    find_library(X_TURBOJPEG_LIBRARY NAMES turbojpeg)
    find_path(X_TURBOJPEG_INCLUDE_DIR turbojpeg.h)
endif()
if(X_TURBOJPEG_LIBRARY AND X_TURBOJPEG_INCLUDE_DIR)
    list(APPEND x_desktop_system turbojpeg) # by name: the exported targets hold no path of the build machine
else()
    find_package(JPEG QUIET)
    if(JPEG_FOUND)
        list(APPEND x_desktop_find "JPEG")
        list(APPEND x_desktop_system JPEG::JPEG)
    endif()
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

        ## eyes and hands
        screen/Image.cpp
        screen/compose.cpp
        accessibility/filter.cpp
        input/hotkey.cpp
        hidden/wayland.cpp
        audio/VoiceDetector.cpp

        ## platform
        ${x_desktop_platform}
    DEPENDS x::app utils::utils
    PRIVATE_DEPENDS ${x_desktop_system}
    FIND ${x_desktop_find}
    REQUIRES_RPM libX11-devel libXfixes-devel libpng-devel turbojpeg-devel
    REQUIRES_DEB libx11-dev libxfixes-dev libpng-dev libturbojpeg0-dev
    REQUIRES_ARCH libx11 libxfixes libpng libjpeg-turbo
)

if(TARGET x_desktop AND X_TURBOJPEG_LIBRARY AND X_TURBOJPEG_INCLUDE_DIR)
    target_compile_definitions(x_desktop PRIVATE X_DESKTOP_HAS_TURBOJPEG)
    target_include_directories(x_desktop SYSTEM PRIVATE ${X_TURBOJPEG_INCLUDE_DIR})
elseif(TARGET x_desktop AND JPEG_FOUND)
    target_compile_definitions(x_desktop PRIVATE X_DESKTOP_HAS_JPEG)
endif()

# PipeWire (screen pictures of GNOME): its headers only, the library is loaded when needed
if(TARGET x_desktop AND X_PLATFORM STREQUAL "linux")
    find_package(PkgConfig QUIET)
    if(PkgConfig_FOUND)
        pkg_check_modules(X_PIPEWIRE QUIET libpipewire-0.3)
    endif()
    if(X_PIPEWIRE_FOUND)
        target_compile_definitions(x_desktop PRIVATE X_DESKTOP_PIPEWIRE)
        target_include_directories(x_desktop SYSTEM PRIVATE ${X_PIPEWIRE_INCLUDE_DIRS})
    endif()
endif()

# The Android application the programs of the desktop build for their phone interface (share/libx/android)
if(TARGET x_desktop AND NOT WIN32)
    x_data(desktop android/shell android/shell)
    x_data(desktop android/xid android/xid) # XID=1 of the shell, also taken alone
    # its native part is built for the phone from the PAKE of x::security: the same sources, installed beside it
    if(NOT LIBX_PACKAGE)
        include(GNUInstallDirs)
        set(x_pairing ${CMAKE_SOURCE_DIR}/src/x/security/pairing)
        install(FILES ${x_pairing}/Pake.cpp
            DESTINATION ${CMAKE_INSTALL_DATADIR}/libx/android/xid/native/pairing COMPONENT headers
        )
        install(FILES ${x_pairing}/botan/botan_all.h ${x_pairing}/botan/botan_all_linux.cpp ${x_pairing}/botan/license.txt
            DESTINATION ${CMAKE_INSTALL_DATADIR}/libx/android/xid/native/pairing/botan COMPONENT headers
        )
    endif()
endif()
