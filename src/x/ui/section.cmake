# x::ui: theme, widgets, tray and terminal view of the Qt interfaces (no moc: callbacks, not signals)
x_section(ui
    HEAVY
    SOURCES
        ## theme
        theme/Theme.cpp
        theme/style.cpp
        theme/icons.cpp
        theme/glyphs.cpp
        theme/sheets/base.cpp
        theme/sheets/inputs.cpp
        theme/sheets/views.cpp

        ## widgets
        widgets/basics.cpp
        widgets/controls.cpp
        widgets/toast.cpp
        widgets/confirm.cpp
        widgets/keyboard.cpp
        widgets/tooltip.cpp
        widgets/shortcuts.cpp
        widgets/SettingsForm.cpp
        widgets/PairingView.cpp

        ## overlay
        overlay/layout.cpp
        overlay/Overlay.cpp
        platform/${X_PLATFORM}/capture.cpp

        ## tray
        tray/Tray.cpp
        doctor.cpp

        ## terminal
        terminal/TerminalWidget.cpp
        terminal/paint.cpp
        terminal/input.cpp
        terminal/keys.cpp
    DEPENDS x::app x::design x::term utils::utils Qt6::Widgets
    FIND "Qt6 6.5 COMPONENTS Widgets"
    REQUIRES_RPM qt6-qtbase-devel
    REQUIRES_DEB qt6-base-dev
    REQUIRES_ARCH qt6-base
)
