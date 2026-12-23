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
##  @file socket.hpp

File Description:
##  Unix socket of a compositor: one request, one answer
\**************************************************************/

#ifndef X_DESKTOP_SOCKET_H
    #define X_DESKTOP_SOCKET_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include <string_view>      // std::string_view
    #include <optional>         // std::optional
    #include <cstddef>          // std::size_t
    #include <string>           // std::string

namespace x::desktop { // namespace start

//----------------------------------------------------------------//
/* CLASS */

// A connection that gives up after a few seconds of silence
class UnixStream {
    private:
        int _fd = -1; // -1 = not connected

    public:
        // ---------- Pre-Function -------- //
        _nodiscard bool send(std::string_view data);
        _nodiscard std::optional<std::string> read(const std::size_t size); // exactly size bytes
        _nodiscard std::optional<std::string> readAll(void); // until the other side closes

        // ------------ Function ---------- //
        _nodiscard inline bool isConnected(void) const {return this->_fd >= 0;};

        // ------------ Operator ---------- //
        UnixStream& operator=(const UnixStream&) = delete;

        // ---------- Constructor --------- //
        explicit UnixStream(const std::string& path);
        UnixStream(const UnixStream&) = delete;

        // ----------- Destructor --------- //
        ~UnixStream() noexcept;
};

} // namespace end

#endif /* X_DESKTOP_SOCKET_H */
