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
##  @file FakeCompositor.hpp

File Description:
##  IPC socket of Sway or Hyprland answered by a test (Linux only)
\**************************************************************/

#ifndef X_TESTKIT_FAKECOMPOSITOR_H
    #define X_TESTKIT_FAKECOMPOSITOR_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>        // _nodiscard
    #include "x/desktop/session.hpp"  // x::desktop::Session, Compositor
    #include <filesystem>             // std::filesystem::path
    #include <functional>             // std::function
    #include <cstdint>                // std::uint32_t
    #include <string>                 // std::string
    #include <thread>                 // std::jthread
    #include <vector>                 // std::vector
    #include <mutex>                  // std::mutex

namespace x::testkit { // namespace start

//----------------------------------------------------------------//
/* CLASS */

// One request per connection. type: the i3-ipc message type of Sway, 0 for Hyprland
class FakeCompositor {
    public: // xstyle: ignore CPP-ACCESS-ORDER (public types the private members name)
        using Reply = std::function<std::string(const std::uint32_t type, const std::string& request)>;

    private:
        x::desktop::Compositor _compositor;
        std::filesystem::path _socket;
        Reply _reply;
        mutable std::mutex _lock;
        std::vector<std::string> _requests;
        int _fd = -1; // listening socket
        std::jthread _thread;

        // ---------- Pre-Function -------- //
        void serve_(const int client);

    public:
        // ---------- Pre-Function -------- //
        _nodiscard x::desktop::Session session(void) const; // the one reaching this socket
        _nodiscard std::vector<std::string> requests(void) const; // in the order received

        // ------------ Operator ---------- //
        FakeCompositor& operator=(const FakeCompositor&) = delete;

        // ---------- Constructor --------- //
        FakeCompositor(const x::desktop::Compositor compositor, std::filesystem::path socket, Reply reply); // Sway or Hyprland
        FakeCompositor(const FakeCompositor&) = delete;

        // ----------- Destructor --------- //
        ~FakeCompositor();
};

} // namespace end

#endif /* X_TESTKIT_FAKECOMPOSITOR_H */
