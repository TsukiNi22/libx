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
##  @file json.hpp

File Description:
##  Keys of the answers of a compositor, whatever their type
\**************************************************************/

#ifndef X_DESKTOP_WINDOW_JSON_H
    #define X_DESKTOP_WINDOW_JSON_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>             // _nodiscard
    #include "x/app/settings/access.hpp"   // x::app::Value
    #include <string>                      // std::string

namespace x::desktop { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */

/* "" and 0 for a missing key or another type: a compositor gives null for what a window has not */
_nodiscard inline std::string text_of(const x::app::Value& object, const char* key)
{
    auto it = object.find(key);

    return it != object.end() && it->is_string() ? it->get<std::string>() : std::string();
}

_nodiscard inline long long number_of(const x::app::Value& object, const char* key)
{
    auto it = object.find(key);

    return it != object.end() && it->is_number() ? it->get<long long>() : 0;
}

} // namespace end

#endif /* X_DESKTOP_WINDOW_JSON_H */
