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
##  @file keys.hpp

File Description:
##  "Ctrl+K" as the key actions of WebDriver
\**************************************************************/

#ifndef X_TESTKIT_KEYS_H
    #define X_TESTKIT_KEYS_H

    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>           // _nodiscard
    #include <x/app/settings/access.hpp> // x::app::Value
    #include <string_view>               // std::string_view

namespace x::testkit::keys { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */
// Parameters of WebDriver:PerformActions: every key down in order, then up in reverse. Throws InvalidArgument
_nodiscard x::app::Value actions(std::string_view keys);

} // namespace end

#endif /* X_TESTKIT_KEYS_H */
