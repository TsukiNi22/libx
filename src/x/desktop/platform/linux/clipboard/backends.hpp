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
##  @file backends.hpp

File Description:
##  The clipboard backends of Linux
\**************************************************************/

#ifndef X_DESKTOP_CLIPBOARD_BACKENDS_H
    #define X_DESKTOP_CLIPBOARD_BACKENDS_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>                    // _cold, _nodiscard
    #include "x/desktop/clipboard/IClipboard.hpp" // x::desktop::IClipboard, x::desktop::ClipboardOptions, x::desktop::Clip
    #include <string_view>                        // std::string_view
    #include <cstddef>                            // std::size_t
    #include <memory>                             // std::unique_ptr
    #include <string>                             // std::string
    #include <vector>                             // std::vector

namespace x::desktop { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */

/* backends: nullptr and its reason when it cannot start */
_cold _nodiscard std::unique_ptr<x::desktop::IClipboard> create_x11_clipboard(const x::desktop::ClipboardOptions& options, std::string& error);
_cold _nodiscard std::unique_ptr<x::desktop::IClipboard> create_wl_clipboard(const x::desktop::ClipboardOptions& options, std::string& error);

/* requests to the owner of the X11 clipboard, each on its own connection */
_cold _nodiscard std::vector<std::string> x11_targets(void);
_cold _nodiscard x::desktop::Clip x11_request(std::string_view type, const std::size_t limit);

} // namespace end

#endif /* X_DESKTOP_CLIPBOARD_BACKENDS_H */
