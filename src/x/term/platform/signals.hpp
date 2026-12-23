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
##  @file signals.hpp

File Description:
##  Signals that end a program, held while the terminal is taken
\**************************************************************/

#ifndef X_TERM_PLATFORM_SIGNALS_H
    #define X_TERM_PLATFORM_SIGNALS_H

    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard

// Internal: what differs between the systems (platform/linux, platform/windows)
namespace x::term::platform { // namespace start

//----------------------------------------------------------------//
/* CLASS */

/*
 * SIGINT, SIGTERM and SIGHUP are only noted while this object lives, one ignored stays ignored. A second one
 * ends the program at once: a stuck interface can still be stopped
*/
class SignalCatch {
    private:
        bool _active;

    public:
        // ---------- Pre-Function -------- //
        _nodiscard int caught(void) const; // 0: none

        // ---------- Constructor --------- //
        explicit SignalCatch(const bool active);
        SignalCatch(const SignalCatch& other) = delete;
        SignalCatch& operator=(const SignalCatch& other) = delete;

        // ----------- Destructor --------- //
        ~SignalCatch(); // the former handlers come back
};

} // namespace end

#endif /* X_TERM_PLATFORM_SIGNALS_H */
