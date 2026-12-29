# x::term: the process behind a terminal (PTY), the screen it draws (VT) and the widgets of a terminal interface
include_guard(GLOBAL)

# forkpty: in libutil before glibc 2.34
set(x_term_system Threads::Threads)
if(X_PLATFORM STREQUAL "linux")
    list(APPEND x_term_system util)
endif()

x_section(term
    SOURCES
        ## Console
        console.cpp

        ## Completion of the common commands
        complete/Table.cpp
        complete/suggest.cpp
        complete/values.cpp

        ## Screen
        grid/Color.cpp
        grid/Grid.cpp
        grid/render.cpp
        text/unicode.cpp
        text/layout.cpp

        ## Terminal emulation
        vt/Vt.cpp
        vt/parser.cpp
        vt/sgr.cpp
        vt/replay.cpp
        vt/encode.cpp

        ## Process behind a terminal
        pty/Session.cpp
        pty/options.cpp
        platform/${X_PLATFORM}/Pty.cpp

        ## Terminal interface
        tui/input/Key.cpp
        tui/input/KeyParser.cpp
        tui/terminal/capabilities.cpp
        tui/terminal/sequences.cpp
        tui/theme/Theme.cpp
        tui/Renderer.cpp
        tui/Loop.cpp
        tui/widget/Hits.cpp
        tui/widget/frame.cpp
        tui/widget/List.cpp
        tui/widget/TextField.cpp
        tui/widget/Dialog.cpp
        platform/${X_PLATFORM}/Terminal.cpp
        platform/${X_PLATFORM}/Console.cpp

        ## Doctor
        doctor.cpp
    DEPENDS x::app x::design utils::utils
    PRIVATE_DEPENDS ${x_term_system}
    FIND "Threads"
    PLATFORMS linux windows
)

# the tables of complete/tables/ are part of the library
if(TARGET x_term)
    include(${CMAKE_CURRENT_LIST_DIR}/complete/XCompletionTables.cmake)
    x_completion_tables(${CMAKE_BINARY_DIR}/term/completion_tables.cpp)
    target_sources(x_term PRIVATE ${CMAKE_BINARY_DIR}/term/completion_tables.cpp)
endif()
