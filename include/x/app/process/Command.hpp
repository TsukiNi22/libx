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
    #include <filesystem>       // std::filesystem::path
    #include <cstddef>          // std::size_t
    #include <memory>           // std::unique_ptr
    #include <chrono>           // std::chrono::milliseconds
    #include <string>           // std::string
    #include <vector>           // std::vector
    #include <map>              // std::map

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

// Of a program left running on its own
struct DetachedOptions {
    std::filesystem::path folder; // where it starts, empty: the one of the caller
    std::map<std::string, std::string> environment; // variables set over those of the caller
    bool console = true; // Windows: a console program gets a window of its own, false: it has none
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

/*
 * Left running on its own: not a child of the caller, it outlives it, in its own session, its standard streams
 * closed. Returns its process id. Throws Process when it cannot be started
*/
long long start_detached(const std::string& program, const std::vector<std::string>& args, const x::app::DetachedOptions& options = {});
/*
 * On the terminal of the caller (its standard streams, no time limit), its end waited for: an editor, a program
 * started from a menu. Ctrl+C is for the program meanwhile. Returns its exit code, 128 + the signal that
 * killed it. Throws Process when it cannot be started
*/
_nodiscard int run_attached(const std::string& program, const std::vector<std::string>& args);

} // namespace end

#endif /* X_APP_COMMAND_H */
