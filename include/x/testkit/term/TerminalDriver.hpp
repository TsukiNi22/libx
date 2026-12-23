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
##  @file TerminalDriver.hpp

File Description:
##  Driver of a running terminal application
\**************************************************************/

#ifndef X_TESTKIT_TERMINALDRIVER_H
    #define X_TESTKIT_TERMINALDRIVER_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>          // _nodiscard
    #include <x/term/pty/IPty.hpp>      // x::term::IPty, PtyOptions, Size
    #include <x/term/vt/Vt.hpp>         // x::term::Vt
    #include <string_view>              // std::string_view
    #include <functional>               // std::function
    #include <optional>                 // std::optional
    #include <chrono>                   // std::chrono::milliseconds
    #include <memory>                   // std::unique_ptr
    #include <string>                   // std::string

namespace x::testkit { // namespace start

//----------------------------------------------------------------//
/* CLASS */

/*
 * Drives a running terminal application as a user: keys in, screen read. The application runs in a real pseudo
 * terminal (or the one given), and is killed with the driver
*/
class TerminalDriver {
    private:
        std::unique_ptr<x::term::IPty> _pty;
        x::term::Vt _screen;
        std::string _output; // every byte received
        bool _closed = false;

        // ---------- Pre-Function -------- //
        bool wait_(const std::function<bool(void)>& done, const std::chrono::milliseconds timeout);

    public:
        static constexpr std::chrono::milliseconds TIMEOUT{10000}; // of a wait, by default

        // ---------- Pre-Function -------- //
        void start(const x::term::PtyOptions& options);
        void press(std::string_view key); // a key name: "enter", "ctrl+c", "down"... throws InvalidArgument on an unknown one
        void click(const int x, const int y); // left button, when the application asked for the mouse
        void resize(const x::term::Size size);
        _nodiscard bool waitText(std::string_view text, const std::chrono::milliseconds timeout = TIMEOUT); // on the screen
        _nodiscard std::optional<int> waitExit(const std::chrono::milliseconds timeout = TIMEOUT); // exit code, nullopt: still running
        void pump(const std::chrono::milliseconds duration); // reads what comes during this time

        // ------------ Function ---------- //
        /* getter */
        _nodiscard inline const x::term::Vt& screen(void) const {return this->_screen;};
        _nodiscard inline std::string text(void) const          {return this->_screen.text();};
        _nodiscard inline const std::string& output(void) const {return this->_output;};
        void type(std::string_view text)                        {this->_pty->write(text);}; // as typed

        // ---------- Constructor --------- //
        TerminalDriver(); // a pseudo terminal of the system
        explicit TerminalDriver(std::unique_ptr<x::term::IPty> pty);
};

} // namespace end

#endif /* X_TESTKIT_TERMINALDRIVER_H */
