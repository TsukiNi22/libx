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
##  @file Command.hpp

File Description:
##  Program run without a shell, its output read, bounded in time and size
\**************************************************************/

#ifndef X_APP_COMMAND_H
    #define X_APP_COMMAND_H

    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include <string_view>      // std::string_view
    #include <cstddef>          // std::size_t
    #include <memory>           // std::unique_ptr
    #include <chrono>           // std::chrono::milliseconds
    #include <string>           // std::string
    #include <vector>           // std::vector

namespace x::app { // namespace start

//----------------------------------------------------------------//
/* ENUM */

// Where the standard error of the program goes
enum class ErrorOutput {
    Merged, // in the output
    Inherited, // the one of the caller
    Dropped,
};

//----------------------------------------------------------------//
/* STRUCT */
struct CommandOptions {
    std::string_view input = ""; // written on its standard input, <= 4096 bytes out of Linux
    std::chrono::milliseconds timeout = std::chrono::seconds(10); // of run_command
    std::size_t limit = 1024 * 1024; // bytes of output kept by run_command
    x::app::ErrorOutput errors = x::app::ErrorOutput::Merged;
    bool capture = true; // false: output dropped, for a program that leaves one behind (wl-copy)
};

struct CommandResult {
    int code = -1; // exit code, -1: not started, killed or timed out
    std::string output;
    bool timedOut = false;
    bool truncated = false; // more than the limit was written
};

//----------------------------------------------------------------//
/* CLASS */

// A running program. Killed by the destructor when still alive
class Command {
    private:
        struct Impl;
        std::unique_ptr<Impl> _impl;

    public:
        // ---------- Pre-Function -------- //
        bool read(std::string& into, const std::chrono::milliseconds wait = std::chrono::milliseconds(0)); // false: the output is closed
        _nodiscard bool running(void); // false: it ended, wait() will not block
        int wait(void); // exit code, -1: killed
        void kill(void);

        // ------------ Operator ---------- //
        Command& operator=(Command&& other) noexcept;

        // ---------- Constructor --------- //
        // Throws Process when the program is not found. The timeout and the limit are the business of the caller
        Command(const std::string& program, const std::vector<std::string>& args, const x::app::CommandOptions& options = {});
        Command(Command&& other) noexcept;

        // ----------- Destructor --------- //
        ~Command();
};

//----------------------------------------------------------------//
/* PROTOTYPE */

// Never throws an error of libutils: a missing program gives the code -1
_nodiscard x::app::CommandResult run_command(const std::string& program, const std::vector<std::string>& args, const x::app::CommandOptions& options = {});

} // namespace end

#endif /* X_APP_COMMAND_H */
