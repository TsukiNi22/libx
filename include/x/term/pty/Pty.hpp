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
##  @file Pty.hpp

File Description:
##  Process behind a pseudo terminal of the system
\**************************************************************/

#ifndef X_TERM_PTY_H
    #define X_TERM_PTY_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include "IPty.hpp"         // x::term::IPty, PtyOptions
    #include <cstdint>          // std::intptr_t
    #include <memory>           // std::unique_ptr
    #include <string>           // std::string

namespace x::term { // namespace start

//----------------------------------------------------------------//
/* CLASS */

// The pseudo terminal of the system: forkpty on Linux, ConPTY on Windows (10 1809 and later)
// A program which reads by line (canonical mode) is given a line longer than 4095 bytes in several reads: the kernel
// would drop what passes it
class Pty final: public x::term::IPty {
    public: // xstyle: ignore CPP-ACCESS-ORDER (public types the private members name)
        struct State; // of the platform, defined by its .cpp

    private:
        std::unique_ptr<State> _state;

    public:
        // ---------- Pre-Function -------- //
        _nodiscard static bool available(void); // this system has pseudo terminals
        void start(const x::term::PtyOptions& options) override;
        _nodiscard std::size_t read(std::span<char> out, const std::chrono::milliseconds timeout) override;
        void write(std::string_view bytes) override;
        // true: every byte given to write() was taken by the terminal. false: some still waits after `timeout`, or
        // was lost (the terminal or its process is gone): what was sent is not to be shown as received
        _nodiscard bool drain(const std::chrono::milliseconds timeout);
        _nodiscard std::size_t queued(void) const; // bytes given to write() the terminal has not taken yet
        void resize(const x::term::Size size) override;
        void terminate(void) override;
        _nodiscard std::optional<int> exitCode(void) override;
        _nodiscard long long pid(void) const override;
        _nodiscard std::optional<x::term::LineMode> lineMode(void) const override; // Linux only
        _nodiscard std::optional<x::term::PtyHandover> release(void) override; // Linux only, call it just before the exec
        _nodiscard bool adopt(const x::term::PtyHandover& handover) override; // Linux only, a child of this process
        _nodiscard std::intptr_t handle(void) const; // output for an event loop: fd (Linux), HANDLE (Windows), -1: closed

        // ---------- Constructor --------- //
        Pty();

        // ----------- Destructor --------- //
        ~Pty() override; // kills what still runs
};

//----------------------------------------------------------------//
/* PROTOTYPE */
_nodiscard std::string default_shell(void); // $SHELL or /bin/sh; %COMSPEC% or cmd.exe

} // namespace end

#endif /* X_TERM_PTY_H */
