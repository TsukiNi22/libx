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
        void resize(const x::term::Size size) override;
        void terminate(void) override;
        _nodiscard std::optional<int> exitCode(void) override;
        _nodiscard long long pid(void) const override;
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
