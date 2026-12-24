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
##  @file pipewire.hpp

File Description:
##  The streams of a ScreenCast session, their last picture
\**************************************************************/

#ifndef X_DESKTOP_PIPEWIRE_H
    #define X_DESKTOP_PIPEWIRE_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>            // _nodiscard
    #include "x/desktop/screen/Image.hpp" // x::desktop::Image
    #include <optional>                   // std::optional
    #include <cstdint>                    // std::uint32_t
    #include <cstddef>                    // std::size_t
    #include <memory>                     // std::unique_ptr
    #include <string>                     // std::string
    #include <vector>                     // std::vector

namespace x::desktop { // namespace start

//----------------------------------------------------------------//
/* CLASS */

// One PipeWire stream per node, libpipewire loaded at run time. Built with X_DESKTOP_PIPEWIRE only
class CastStreams {
    private:
        struct Impl;
        std::unique_ptr<Impl> _impl;

    public:
        // ---------- Pre-Function -------- //
        // The last picture of a stream, waited for a moment when none came since the last call
        _nodiscard std::optional<x::desktop::Image> frame(const std::size_t index, std::string& error);
        _nodiscard bool isOpen(void) const;
        _nodiscard bool failed(void) const; // a stream is gone: the sharing was stopped

        // ------------ Operator ---------- //
        CastStreams& operator=(const CastStreams&) = delete;

        // ---------- Constructor --------- //
        // fd: the PipeWire remote of the session, taken. error: why it is not open
        CastStreams(const int fd, const std::vector<std::uint32_t>& nodes, std::string& error);
        CastStreams(const CastStreams&) = delete;

        // ----------- Destructor --------- //
        ~CastStreams();
};

} // namespace end

#endif /* X_DESKTOP_PIPEWIRE_H */
