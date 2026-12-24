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
##  @file IClipboard.hpp

File Description:
##  Clipboard of the session (X11 / Xwayland, wl-clipboard, Windows, macOS)
\**************************************************************/

#ifndef X_DESKTOP_ICLIPBOARD_H
    #define X_DESKTOP_ICLIPBOARD_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _hot, _cold, _nodiscard
    #include "../session.hpp"   // x::desktop::Session
    #include <string_view>      // std::string_view
    #include <functional>       // std::function
    #include <cstddef>          // std::size_t
    #include <memory>           // std::unique_ptr
    #include <string>           // std::string
    #include <vector>           // std::vector

    //----------------------------------------------------------------//
    /* DEFINE */
    #define X_CLIPBOARD_TEXT "text/plain" // the type of a text, whatever the system calls it

namespace x::desktop { // namespace start

//----------------------------------------------------------------//
/* ENUM */
enum class ClipStatus {
    Ok,
    Missing, // the clipboard does not hold this type
    TooBig,
    Failed,
};

//----------------------------------------------------------------//
/* STRUCT */
struct Clip {
    x::desktop::ClipStatus status = x::desktop::ClipStatus::Missing;
    std::string data; // bytes, only when Ok
};

struct ClipboardOptions {
    std::size_t limit = 1024 * 1024; // bytes of a text given to write() or told to watch()
    x::desktop::Session session = x::desktop::current_session();
};

//----------------------------------------------------------------//
/* CLASS */
class IClipboard {
    public:
        // ---------- Pre-Function -------- //
        _cold _nodiscard virtual std::vector<std::string> types(void) = 0; // MIME types held, empty = nothing
        _cold _nodiscard virtual x::desktop::Clip read(std::string_view type, const std::size_t limit) = 0;
        _cold virtual bool write(std::string_view text) = 0; // false: empty, over the limit or refused

        // Told each new text, on a thread of the backend, never for one given to write(). Empty function: stop
        _cold virtual void watch(std::function<void(const std::string&)> changed) = 0;
        _cold _nodiscard virtual std::string name(void) const = 0; // "x11", "wl-clipboard", "win32", "pasteboard"

        // ------------ Function ---------- //
        _cold _nodiscard inline std::string text(const std::size_t limit = 1024 * 1024) {return this->read(X_CLIPBOARD_TEXT, limit).data;}; // "" = none
        // A picture as the bytes of its file, `type` "image/png"... false: not possible with this backend
        _cold virtual inline bool writePicture(std::string_view bytes, std::string_view type) {(void)bytes; (void)type; return false;};

        // ----------- Destructor --------- //
        virtual ~IClipboard() = default;
};

//----------------------------------------------------------------//
/* PROTOTYPE */

// nullptr: no clipboard can be reached (error says why)
_cold _nodiscard std::unique_ptr<x::desktop::IClipboard> create_clipboard(const x::desktop::ClipboardOptions& options, std::string& error);

} // namespace end

#endif /* X_DESKTOP_ICLIPBOARD_H */
