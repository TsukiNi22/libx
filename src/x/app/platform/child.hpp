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
##  @file child.hpp

File Description:
##  Programs started and ordered, one version per platform
\**************************************************************/

#ifndef X_APP_PLATFORM_CHILD_H
    #define X_APP_PLATFORM_CHILD_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #define _Encapsulation
    #include <utils/utils.hpp>           // _nodiscard, utils::encapsulation::Pipe, utils::encapsulation::Status
    #include "x/app/process/Command.hpp" // x::app::CommandOptions
    #include <string_view>               // std::string_view
    #include <cstdint>                   // std::intptr_t, std::uint64_t
    #include <string>                    // std::string
    #include <vector>                    // std::vector
    #include <array>                     // std::array

// Internal: what libutils::Process lacks (folder, environment, group, job object)
namespace x::app::platform { // namespace start

//----------------------------------------------------------------//
/* ENUM */
enum class Order {
    Ask, // to end
    Kill,
    Pause,
    Resume,
};

//----------------------------------------------------------------//
/* STRUCT */
struct Child {
    long long pid = -1;
    std::intptr_t process = 0; // Windows: its handle
    std::intptr_t job = 0; // Windows: the job object of a tree
    bool tree = false; // a group of its own
};

//----------------------------------------------------------------//
/* PROTOTYPE */
/* programs */
// The streams are the descriptors given as 0, 1 and 2 (-1: the one of the caller). Throws Process
_nodiscard x::app::platform::Child start_child(const std::string& path, const std::vector<std::string>& args, const std::array<int, 3>& streams, const x::app::CommandOptions& options);
_nodiscard utils::encapsulation::Status wait_child(x::app::platform::Child& child); // its end, reaped
void kill_child(x::app::platform::Child& child); // the program only, reaped
void release_child(x::app::platform::Child& child); // what outlives the program (Windows: the job)

/* orders */
bool order_group(const x::app::platform::Child& child, const x::app::platform::Order order); // every process of a tree, false: no tree
bool order_process(const long long pid, const x::app::platform::Order order); // one process

/* descriptors */
_nodiscard utils::encapsulation::Pipe new_pipe(void); // not given to the programs started
/* names */
_nodiscard bool cmd_script(std::string_view program); // .bat or .cmd: run by cmd.exe on Windows

/* POSIX only */
void lower_priority(void); // of the forked child (async signal safe): processor and disk
_nodiscard std::vector<std::string> limit_words(const std::uint64_t memoryMax, const unsigned cpuShare); // run before the program, empty: no limit

} // namespace end

#endif /* X_APP_PLATFORM_CHILD_H */
