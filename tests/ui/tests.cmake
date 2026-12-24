if(TARGET x_testkit_ui AND TARGET x_testkit_term)
    x_tests(ui
        SOURCES
            theme/Theme.cpp
            widgets/controls.cpp
            widgets/keyboard.cpp
            widgets/SettingsForm.cpp
            widgets/PairingView.cpp
            overlay/Overlay.cpp
            terminal/TerminalWidget.cpp
            tray/Tray.cpp
            lsan.cpp
        LIBRARIES x::testkit_ui x::testkit_term Qt6::Test # QTest::keyClick...
    )
endif()
