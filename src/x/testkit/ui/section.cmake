include_guard(GLOBAL)

# x::testkit_ui: the user of a Qt window, in the process of the test
x_section(testkit_ui
    HEAVY
    SOURCES
        application.cpp
        UiDriver.cpp
        actions.cpp
        reading.cpp
        probe.cpp
    DEPENDS x::testkit x::ui x::app utils::utils Qt6::Widgets
    PRIVATE_DEPENDS Qt6::Test
    FIND "Qt6 6.5 COMPONENTS Widgets Test"
    REQUIRES_RPM qt6-qtbase-devel
    REQUIRES_DEB qt6-base-dev
    REQUIRES_ARCH qt6-base
)
