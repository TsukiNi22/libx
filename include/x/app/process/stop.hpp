/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 23/12/2026 by @author Tsukini

File Name:
##  @file stop.hpp

File Description:
##  Asked to stop: SIGINT, SIGTERM, SIGHUP, Ctrl+C, closing of the console
\**************************************************************/

#ifndef X_APP_STOP_H
    #define X_APP_STOP_H

    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include <chrono>           // std::chrono::milliseconds

namespace x::app { // namespace start

//----------------------------------------------------------------//
/* ENUM */
// A second request to stop while the first one is being served
enum class Repeat {
    Kills, // the program ends at once
    Ignored, // for a program that must finish (secrets to wipe, a file to close)
};

//----------------------------------------------------------------//
/* PROTOTYPE */

/*
 * The request to stop no longer ends the program: wait_stop() tells it, the program ends cleanly. A second
 * request ends it at once, unless `second` is Ignored. An earlier request is forgotten. SIGINT, SIGTERM and SIGHUP (the terminal closed),
 * on Windows Ctrl+C, Ctrl+Break and the closing of the console or of the session
 * SIGHUP ignored (nohup, a daemon) stays ignored, and a second one does not end the program: a closed
 * terminal can send it twice
*/
void catch_stop(const x::app::Repeat second = x::app::Repeat::Kills);
void request_stop(void); // the program asks itself (a "quit" command), from any thread
// As a Ctrl+C typed, for a program which reads the key itself (raw console): caught by catch_stop(), else the end
void interrupt(void);
// Waits at most `timeout`, forever by default. true: asked to stop, and it stays true until catch_stop()
_nodiscard bool wait_stop(const std::chrono::milliseconds timeout = std::chrono::milliseconds::max());

} // namespace end

#endif /* X_APP_STOP_H */
