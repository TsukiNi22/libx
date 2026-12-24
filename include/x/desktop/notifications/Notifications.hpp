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
##  @file Notifications.hpp

File Description:
##  Notifications of the desktop, read as they come
\**************************************************************/

#ifndef X_DESKTOP_NOTIFICATIONS_H
    #define X_DESKTOP_NOTIFICATIONS_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include <functional>       // std::function
    #include <cstddef>          // std::size_t
    #include <chrono>           // std::chrono::system_clock
    #include <memory>           // std::unique_ptr
    #include <string>           // std::string
    #include <vector>           // std::vector

namespace x::desktop { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct Notice {
    std::string app;
    std::string title;
    std::string body; // may hold codes and messages (never logged!)
    std::chrono::system_clock::time_point at;
};

//----------------------------------------------------------------//
/* CLASS */

// Those shown since the object lives, the system keeps no older one (Linux: D-Bus, Windows: its listener)
class Notifications {
    private:
        struct Impl;
        std::unique_ptr<Impl> _impl;

    public:
        // ---------- Pre-Function -------- //
        _nodiscard std::vector<x::desktop::Notice> recent(void) const; // oldest first
        _nodiscard std::string error(void) const; // "" = listening

        // ---------- Constructor --------- //
        explicit Notifications(std::function<void(const x::desktop::Notice&)> listener = {}, const std::size_t kept = 50);

        // ----------- Destructor --------- //
        ~Notifications();
};

} // namespace end

#endif /* X_DESKTOP_NOTIFICATIONS_H */
