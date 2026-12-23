# x::testkit_term: a fake pseudo terminal, a fake terminal and the driver of a terminal application
include_guard(GLOBAL)

x_section(testkit_term
    SOURCES
        FakePty.cpp
        FakeTerminal.cpp
        TerminalDriver.cpp
    DEPENDS x::testkit x::term x::app utils::utils
    PLATFORMS linux windows
)
