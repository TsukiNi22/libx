# x::eyes: what an agent sees and does (a browser driven by BiDi or CDP, the guards of payments and private things,
# the replay, the routines, text read from pictures). The browsers and tesseract are found at run time
include_guard(GLOBAL)

x_section(eyes
    SOURCES
        ## browser
        browser/Browser.cpp
        browser/actions.cpp
        browser/launch.cpp
        browser/Channel.cpp
        browser/Bidi.cpp
        browser/Cdp.cpp
        browser/keys.cpp
        browser/page.cpp

        ## guard
        guard/payment.cpp
        guard/masks.cpp

        ## replay and routines
        replay/Replay.cpp
        routine/Routine.cpp

        ## text of a picture
        ocr.cpp

    DEPENDS
        x::desktop
        x::app
        utils::utils
    PRIVATE_DEPENDS
        x::net
        x::security
        Threads::Threads
    FIND
        "Threads"
    PLATFORMS
        linux
        windows
)
