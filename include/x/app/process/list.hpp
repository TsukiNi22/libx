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
##  @file list.hpp

File Description:
##  The processes of the machine and their links
\**************************************************************/

#ifndef X_APP_PROCESS_LIST_H
    #define X_APP_PROCESS_LIST_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include <cstdint>          // std::uint64_t
    #include <chrono>           // std::chrono::system_clock, milliseconds
    #include <string>           // std::string
    #include <vector>           // std::vector

namespace x::app { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
// What the system does not tell (a process of another account) is left empty or 0
struct ProcessInfo {
    long long pid = 0;
    long long parent = 0;
    std::string name;
    std::string command; // words separated by spaces, may hold secrets given as arguments (never logged!)
    std::chrono::system_clock::time_point started;
    std::chrono::milliseconds cpu{0}; // processor time used since it started
    std::uint64_t memory = 0; // bytes resident
};

//----------------------------------------------------------------//
/* PROTOTYPE */
_nodiscard std::vector<x::app::ProcessInfo> processes(void); // the running ones: ended and not yet collected, not listed
_nodiscard std::vector<x::app::ProcessInfo> process_tree(const long long pid); // it first, then every descendant; empty: no such process
_nodiscard std::vector<x::app::ProcessInfo> ancestors(const long long pid); // its parent first
// The process and every descendant: ended (asked, or killed), frozen and freed. false: one could not be
bool stop_tree(const long long pid, const bool force = false);
bool pause_tree(const long long pid);
bool resume_tree(const long long pid);

} // namespace end

#endif /* X_APP_PROCESS_LIST_H */
