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
##  @file process.hpp

File Description:
##  The Firefox of a test: its profile and its processes, gone with them
\**************************************************************/

#ifndef X_TESTKIT_PROCESS_H
    #define X_TESTKIT_PROCESS_H

    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>           // _nodiscard
    #include "x/testkit/web/Browser.hpp" // x::testkit::BrowserOptions, BrowserProcess
    #include <filesystem>                // std::filesystem::path
    #include <cstdint>                   // std::intptr_t, std::uint16_t
    #include <string>                    // std::string
    #include <vector>                    // std::vector

namespace x::testkit { // namespace start

//----------------------------------------------------------------//
/* CLASS */

// An empty profile of Firefox with the preferences of the tests, removed with the object
class Profile {
    private:
        std::filesystem::path _folder;

    public:
        // ---------- Pre-Function -------- //
        _nodiscard std::uint16_t port(void) const; // Marionette listens on, 0: not yet

        // ------------ Function ---------- //
        /* getter */
        _nodiscard inline const std::filesystem::path& folder(void) const {return this->_folder;};

        // ------------ Operator ---------- //
        Profile& operator=(const Profile& other) = delete;
        Profile& operator=(Profile&& other) = delete;

        // ---------- Constructor --------- //
        explicit Profile(const x::testkit::BrowserOptions& options); // throws Write
        Profile(const Profile& other) = delete;
        Profile(Profile&& other) = delete;

        // ----------- Destructor --------- //
        ~Profile();
};

// A program and its children, ended with the object. Its output is dropped (platform/<os>/)
class ChildProcess {
    private:
        std::intptr_t _handle = 0; // process group (Unix), job (Windows)
        std::intptr_t _program = 0; // pid (Unix), process (Windows)

    public:
        // ---------- Pre-Function -------- //
        _nodiscard bool running(void);

        // ------------ Operator ---------- //
        ChildProcess& operator=(const ChildProcess& other) = delete;
        ChildProcess& operator=(ChildProcess&& other) = delete;

        // ---------- Constructor --------- //
        ChildProcess(const std::filesystem::path& program, const std::vector<std::string>& arguments); // throws Process
        ChildProcess(const ChildProcess& other) = delete;
        ChildProcess(ChildProcess&& other) = delete;

        // ----------- Destructor --------- //
        ~ChildProcess();
};

//----------------------------------------------------------------//
/* STRUCT */
struct BrowserProcess {
    x::testkit::Profile profile; // first: removed once the process is gone
    x::testkit::ChildProcess process;

    // ---------- Constructor --------- //
    BrowserProcess(const x::testkit::BrowserOptions& options, const std::filesystem::path& program); // Firefox on a new profile
};

} // namespace end

#endif /* X_TESTKIT_PROCESS_H */
