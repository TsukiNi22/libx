x_tests(xid
    SOURCES
        identity.cpp
        store.cpp
        pairing.cpp
        session.cpp
        upgrade.cpp
    LIBRARIES
        x::security x::net x::app
)
