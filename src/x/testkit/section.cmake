# x::testkit: what every test uses; the parts of the sections are in src/x/testkit/<section>/
x_section(testkit
    SOURCES
        Sandbox.cpp
        fuzz.cpp
        JobProbe.cpp
        FakeElevation.cpp
    DEPENDS x::app
)
