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
##  @file frames.hpp

File Description:
##  Messages of Marionette on a byte stream: "<length>:<JSON>"
\**************************************************************/

#ifndef X_TESTKIT_FRAMES_H
    #define X_TESTKIT_FRAMES_H

    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>           // _nodiscard
    #include <x/app/settings/access.hpp> // x::app::Value
    #include <optional>                  // std::optional
    #include <cstddef>                   // std::size_t
    #include <string>                    // std::string

namespace x::testkit::frames { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */
_nodiscard std::string frame(const x::app::Value& message);
// Takes the first whole message of `buffer`, nullopt: not all there. Throws Parser on a wrong or too long one
_nodiscard std::optional<x::app::Value> take(std::string& buffer, const std::size_t limit);

} // namespace end

#endif /* X_TESTKIT_FRAMES_H */
