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
##  @file Sandbox.hpp

File Description:
##  Temporary home and folders of a test
\**************************************************************/

#ifndef X_TESTKIT_SANDBOX_H
    #define X_TESTKIT_SANDBOX_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include <filesystem>       // std::filesystem::path
    #include <optional>         // std::optional
    #include <utility>          // std::pair
    #include <string>           // std::string
    #include <vector>           // std::vector

namespace x::testkit { // namespace start

//----------------------------------------------------------------//
/* CLASS */

/*
 * A temporary home for a test: HOME, the XDG folders, USERPROFILE and LOCALAPPDATA point into it, so
 * nothing of the user is read or written. Everything is restored and removed at the end.
 * The environment belongs to the process: one Sandbox at a time, no other thread reading it
*/
class Sandbox {
    private:
        std::filesystem::path _root;
        std::vector<std::pair<std::string, std::optional<std::string>>> _saved; // <name, value before>

        // ---------- Pre-Function -------- //
        void remember_(const std::string& name);

    public:
        // ---------- Pre-Function -------- //
        /* environment: restored at the end */
        void set(const std::string& name, const std::string& value);
        void unset(const std::string& name);

        // ------------ Function ---------- //
        /* getter */
        _nodiscard inline const std::filesystem::path& path(void) const                 {return this->_root;};
        _nodiscard inline std::filesystem::path path(const std::string& relative) const {return this->_root / relative;};

        // ---------- Constructor --------- //
        Sandbox(void);
        Sandbox(const x::testkit::Sandbox&) = delete;
        x::testkit::Sandbox& operator=(const x::testkit::Sandbox&) = delete;

        // ----------- Destructor --------- //
        ~Sandbox();
};

} // namespace end

#endif /* X_TESTKIT_SANDBOX_H */
