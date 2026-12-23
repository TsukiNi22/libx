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
##  @file Autostart.hpp

File Description:
##  Start of a program at the opening of the session
\**************************************************************/

#ifndef X_APP_AUTOSTART_H
    #define X_APP_AUTOSTART_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include <string>           // std::string
    #include <vector>           // std::vector

namespace x::app { // namespace start

//----------------------------------------------------------------//
/* CLASS */

/*
 * Start of an application with the session of the user
 * Linux: ~/.config/autostart/<name>.desktop. macOS: ~/Library/LaunchAgents/<name>.plist. Windows: the Run key
 * of the user (a shortcut of the Startup folder, made by an older install script, counts too and is removed
 * by disable)
*/
class Autostart {
    private:
        std::string _name;

    public:
        // ---------- Pre-Function -------- //
        _nodiscard bool enabled(void) const;
        void enable(const std::vector<std::string>& command, const std::string& description) const;
        void disable(void) const;

        // ---------- Constructor --------- //
        explicit Autostart(std::string name);
};

} // namespace end

#endif /* X_APP_AUTOSTART_H */
