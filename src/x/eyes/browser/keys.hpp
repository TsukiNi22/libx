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
##  @file keys.hpp

File Description:
##  A chord of keys named by KeyboardEvent.code, for both protocols
\**************************************************************/

#ifndef X_EYES_KEYS_H
    #define X_EYES_KEYS_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include <string_view>      // std::string_view
    #include <optional>         // std::optional
    #include <string>           // std::string
    #include <vector>           // std::vector

namespace x::eyes { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct Key {
    std::string code; // KeyboardEvent.code
    std::string key; // KeyboardEvent.key
    std::string webdriver; // the character of WebDriver for it
    std::string text; // written by it, "": nothing
    int virtualKey = 0; // of CDP
};

struct KeyChord {
    std::vector<x::eyes::Key> modifiers; // held, in the order given
    x::eyes::Key key;
    int mask = 0; // of CDP: Alt 1, Control 2, Meta 4, Shift 8
};

//----------------------------------------------------------------//
/* PROTOTYPE */
_nodiscard std::optional<x::eyes::KeyChord> parse_chord(std::string_view chord); // "Control+KeyA", nullopt: unknown

} // namespace end

#endif /* X_EYES_KEYS_H */
