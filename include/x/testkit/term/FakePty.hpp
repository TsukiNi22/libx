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
##  @file FakePty.hpp

File Description:
##  Scripted process behind a terminal
\**************************************************************/

#ifndef X_TESTKIT_FAKEPTY_H
    #define X_TESTKIT_FAKEPTY_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>          // _nodiscard
    #include <x/term/pty/IPty.hpp>      // x::term::IPty, PtyOptions, Size
    #include <condition_variable>       // std::condition_variable
    #include <optional>                 // std::optional
    #include <string>                   // std::string
    #include <vector>                   // std::vector
    #include <mutex>                    // std::mutex

namespace x::testkit { // namespace start

//----------------------------------------------------------------//
/* CLASS */

// A pseudo terminal without process: the test plays it (emit, finish) and reads what was asked of it. Thread safe
class FakePty final: public x::term::IPty {
    private:
        std::string _output; // to be read
        std::string _written;
        std::optional<x::term::PtyOptions> _options;
        std::vector<x::term::Size> _sizes; // asked by resize()
        std::optional<int> _code;
        bool _terminated = false;
        mutable std::mutex _mutex;
        std::condition_variable _changed;

    public:
        // ---------- Pre-Function -------- //
        void start(const x::term::PtyOptions& options) override;
        _nodiscard std::size_t read(std::span<char> out, const std::chrono::milliseconds timeout) override;
        void write(std::string_view bytes) override;
        void resize(const x::term::Size size) override;
        void terminate(void) override; // finish(143)
        _nodiscard std::optional<int> exitCode(void) override;
        _nodiscard long long pid(void) const override;

        /* test side */
        void produce(std::string_view bytes); // as written by the process
        void finish(const int code); // the process ends
        _nodiscard std::string written(void) const;
        _nodiscard std::optional<x::term::PtyOptions> options(void) const;
        _nodiscard std::vector<x::term::Size> sizes(void) const;
        _nodiscard bool terminated(void) const;
};

} // namespace end

#endif /* X_TESTKIT_FAKEPTY_H */
