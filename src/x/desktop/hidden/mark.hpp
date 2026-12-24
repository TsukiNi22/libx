/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 24/12/2026 by @author Tsukini

File Name:
##  @file mark.hpp

File Description:
##  How the session of a hidden desktop is told from the real one
\**************************************************************/

#ifndef X_DESKTOP_HIDDEN_MARK_H
    #define X_DESKTOP_HIDDEN_MARK_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>       // _nodiscard
    #include "x/desktop/session.hpp" // x::desktop::Session
    #include <string>                // std::string
    //----------------------------------------------------------------//
    /* DEFINE */
    #define HIDDEN_MARK "x-hidden-" // in Session::socket: the folder (Windows: the desktop) of a hidden desktop

namespace x::desktop { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */

/*
 * The system wide ways (uinput, SendInput, the pictures of the screen) would reach the real desktop: their
 * factories refuse such a session, HiddenDesktop gives its own
*/
_nodiscard inline bool is_hidden_session(const x::desktop::Session& session)
{
    return session.socket.find(HIDDEN_MARK) != std::string::npos;
}

} // namespace end

#endif /* X_DESKTOP_HIDDEN_MARK_H */
