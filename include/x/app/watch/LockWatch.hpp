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
##  @file LockWatch.hpp

File Description:
##  Is the session locked or the computer going to sleep
\**************************************************************/

#ifndef X_APP_LOCKWATCH_H
    #define X_APP_LOCKWATCH_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include <functional>       // std::function
    #include <optional>         // std::optional
    #include <memory>           // std::unique_ptr

namespace x::app { // namespace start

//----------------------------------------------------------------//
/* CLASS */

// Locked screen (logind, the screen saver of the desktop, Windows session) and sleep count as locked
class LockWatch {
    private:
        struct Impl;
        std::unique_ptr<Impl> _impl;

    public:

        // ---------- Pre-Function -------- //
        _nodiscard std::optional<bool> locked(void) const; // nullopt: this system does not tell

        // ---------- Constructor --------- //
        explicit LockWatch(std::function<void(bool)> changed = {}); // on a thread of the watch, never throws

        // ----------- Destructor --------- //
        ~LockWatch();
};

} // namespace end

#endif /* X_APP_LOCKWATCH_H */
