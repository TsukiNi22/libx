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
##  @file environment.hpp

File Description:
##  Variables of the environment, replaced in a test
\**************************************************************/

#ifndef X_APP_ENVIRONMENT_H
    #define X_APP_ENVIRONMENT_H

    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include <string_view>      // std::string_view
    #include <functional>       // std::function
    #include <optional>         // std::optional
    #include <cstdlib>          // std::getenv
    #include <string>           // std::string

namespace x::app { // namespace start

//----------------------------------------------------------------//
/* TYPEDEF */
using Environment = std::function<std::optional<std::string>(std::string_view)>; // value of a variable, nullopt: not set or empty

//----------------------------------------------------------------//
/* PROTOTYPE */

// A window can be shown: DISPLAY or WAYLAND_DISPLAY on Linux, always on Windows
_nodiscard bool has_display(const x::app::Environment& environment);
_nodiscard bool has_display(void); // of the process

// The one of the process
_nodiscard inline x::app::Environment process_environment(void)
{
    return [](std::string_view name) -> std::optional<std::string> {
        const char* value = std::getenv(std::string(name).c_str());

        if (value == nullptr || *value == '\0') return std::nullopt;
        return std::string(value);
    };
}

} // namespace end

#endif /* X_APP_ENVIRONMENT_H */
