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
##  @file open.hpp

File Description:
##  What the desktop of the user does: open a web page, show a notification
\**************************************************************/

#ifndef X_APP_OPEN_H
    #define X_APP_OPEN_H

    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include <string>           // std::string

namespace x::app { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */

/*
 * In the browser of the user. Only http and https: a file or a program is never opened this way. Throws
 * InvalidArgument on another address, false: no way to open one here
*/
bool open_url(const std::string& url);
// A notification of the desktop (notify-send, osascript, the notification area). false: not shown
bool notify(const std::string& title, const std::string& text, const std::string& application = "");

} // namespace end

#endif /* X_APP_OPEN_H */
