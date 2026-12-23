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
##  @file Paths.hpp

File Description:
##  Folders of an application
\**************************************************************/

#ifndef X_APP_PATHS_H
    #define X_APP_PATHS_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include <string_view>      // std::string_view
    #include <filesystem>       // std::filesystem::path
    #include <string>           // std::string

namespace x::app { // namespace start

//----------------------------------------------------------------//
/* CLASS */

/*
 * Folders of an application, first found:
 *   <APP>_CONFIG_DIR / <APP>_DATA_DIR ...   one folder
 *   <APP>_HOME/config, <APP>_HOME/data ...  every folder under one root
 *   the folders of the system (XDG on Linux, %LOCALAPPDATA% on Windows)
 * Nothing is created: x::app::make_private_folder before writing
*/
class Paths {
    private:
        std::string _app;
        std::string _prefix; // of the environment variables, ex: "XMOUSE"

    public:
        // ---------- Pre-Function -------- //
        /* getter */
        _nodiscard std::filesystem::path config(void) const;
        _nodiscard std::filesystem::path data(void) const;
        _nodiscard std::filesystem::path state(void) const;
        _nodiscard std::filesystem::path cache(void) const;
        _nodiscard std::filesystem::path runtime(void) const; // sockets, pipes, locks of the session

        // ------------ Function ---------- //
        /* getter */
        _nodiscard inline std::filesystem::path logs(void) const {return this->data() / "logs";};
        _nodiscard inline const std::string& app(void) const     {return this->_app;};

        // ---------- Constructor --------- //
        explicit Paths(std::string app); // folder name of the application, ex: "xmouse"
};

//----------------------------------------------------------------//
/* PROTOTYPE */
_nodiscard std::filesystem::path home_folder(void);
_nodiscard std::filesystem::path executable_path(void); // of the running program, links followed
_nodiscard std::filesystem::path expand_home(std::string_view path); // "~" and "~/x" -> the home folder

} // namespace end

#endif /* X_APP_PATHS_H */
