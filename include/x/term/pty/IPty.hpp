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
##  @file IPty.hpp

File Description:
##  Interface of a process behind a terminal
\**************************************************************/

#ifndef X_TERM_IPTY_H
    #define X_TERM_IPTY_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>      // _nodiscard
    #include "../grid/Cell.hpp"     // x::term::Size
    #include <string_view>          // std::string_view
    #include <filesystem>           // std::filesystem::path
    #include <optional>             // std::optional
    #include <cstddef>              // std::size_t
    #include <chrono>               // std::chrono::milliseconds
    #include <string>               // std::string
    #include <vector>               // std::vector
    #include <span>                 // std::span
    #include <map>                  // std::map

namespace x::term { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct PtyOptions {
    std::string program; // path or name of the PATH, empty: the shell of the user
    std::vector<std::string> arguments;
    std::filesystem::path folder; // working folder, empty: the current one
    std::map<std::string, std::optional<std::string>> environment; // on top of the one of this process, nullopt: removed
    x::term::Size size;
    bool login = false; // argv[0] "-name": a login shell (Unix)
};

// How the program reads its terminal. No echo of a whole line: a password is asked
struct LineMode {
    bool echo = true; // what is typed is shown
    bool canonical = true; // read line by line
};

// A terminal without its owner: what the process started by exec in the place of this one takes it back from
struct PtyHandover {
    int master = -1; // descriptor of the terminal, open across the exec
    long long pid = -1; // the program, still a child after the exec
    std::string pending; // input the terminal has not taken yet
    std::size_t line = 0; // bytes of the line it holds, in canonical mode
};

//----------------------------------------------------------------//
/* CLASS */

// A process behind a terminal. Every method may be called while another thread is in read()
class IPty {
    public:
        static constexpr std::size_t CLOSED = static_cast<std::size_t>(-1); // read: the terminal is closed, everything was read

        // ---------- Pre-Function -------- //
        virtual void start(const x::term::PtyOptions& options) = 0; // once; throws Process, InvalidAction when already started
        _nodiscard virtual std::size_t read(std::span<char> out, const std::chrono::milliseconds timeout) = 0; // bytes read, 0: nothing yet, CLOSED
        virtual void write(std::string_view bytes) = 0; // queued: sent as the process reads, never blocks
        virtual void resize(const x::term::Size size) = 0;
        virtual void terminate(void) = 0; // asks the process and its children to end, kills them after a grace delay
        _nodiscard virtual std::optional<int> exitCode(void) = 0; // nullopt: running; 128 + n: ended by the signal n
        _nodiscard virtual long long pid(void) const = 0; // -1: not started

        // ------------ Function ---------- //
        /*
         * Handed over: release() gives the terminal away with nothing closed nor ended (nullopt: it can not be, it
         * stays as it was) and this object is as never started; adopt() takes it, in the place of start() (false:
         * it can not). Neither while another thread is in read()
        */
        _nodiscard virtual std::optional<x::term::PtyHandover> release(void) {return std::nullopt;};
        _nodiscard virtual bool adopt(const x::term::PtyHandover&)           {return false;};

        /* getter */
        _nodiscard virtual std::optional<x::term::LineMode> lineMode(void) const {return std::nullopt;}; // nullopt: not known

        // ------------ Operator ---------- //
        IPty& operator=(const IPty& other) = delete;
        IPty& operator=(IPty&& other) = delete;

        // ---------- Constructor --------- //
        IPty() = default;
        IPty(const IPty& other) = delete;
        IPty(IPty&& other) = delete;

        // ----------- Destructor --------- //
        virtual ~IPty() = default;
};

} // namespace end

#endif /* X_TERM_IPTY_H */
