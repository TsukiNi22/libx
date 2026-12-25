/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 25/12/2026 by @author Tsukini

File Name:
##  @file Rights.hpp

File Description:
##  Rights the applications of a computer name, for the accept window
\**************************************************************/

#ifndef X_XID_RIGHTS_H
    #define X_XID_RIGHTS_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>                  // _nodiscard
    #include <string_view>                      // std::string_view
    #include <filesystem>                       // std::filesystem::path
    #include <utility>                          // std::move
    #include <string>                           // std::string
    #include <vector>                           // std::vector

namespace x::xid { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct Right {
    std::string scope; // "<app>:<right>"
    std::string label; // what the user reads, or a key the accept window translates; printable, X_XID_NAME_MAX bytes
};

//----------------------------------------------------------------//
/* CLASS */

/*
 * <home>/rights.json: what each application of this computer can give. An application declares its rights at each
 * start; the accept window lists them before any device asks, so they can all be ticked. It gives nothing by itself.
 * Thread safe, safe between processes
*/
class Rights {
    private:
        std::filesystem::path _home;

    public:
        // ---------- Pre-Function -------- //
        // The whole list of the application, X_XID_SCOPES_MAX at most, scopes "<app>:..." only, none of "xid".
        // Empty: the application is forgotten. throws InvalidArgument, Write
        void declare(std::string_view app, const std::vector<x::xid::Right>& rights);
        _nodiscard std::vector<x::xid::Right> list(void) const; // of every application, by scope

        // ---------- Constructor --------- //
        explicit Rights(std::filesystem::path home): _home{std::move(home)} { /* Nothing */ };
};

} // namespace end

#endif /* X_XID_RIGHTS_H */
