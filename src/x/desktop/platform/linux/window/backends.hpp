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
##  @file backends.hpp

File Description:
##  The window backends of Linux
\**************************************************************/

#ifndef X_DESKTOP_WINDOW_BACKENDS_H
    #define X_DESKTOP_WINDOW_BACKENDS_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>               // _cold, _nodiscard
    #include "x/desktop/window/IWindows.hpp" // x::desktop::IWindows, x::desktop::ShellExtension
    #include <memory>                        // std::unique_ptr
    #include <string>                        // std::string

namespace x::desktop { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */
// Each gives nullptr and its reason when the desktop does not answer
_cold _nodiscard std::unique_ptr<x::desktop::IWindows> create_sway_windows(const std::string& socket, std::string& error);
_cold _nodiscard std::unique_ptr<x::desktop::IWindows> create_hyprland_windows(const std::string& socket, std::string& error);
_cold _nodiscard std::unique_ptr<x::desktop::IWindows> create_kwin_windows(std::string& error);
_cold _nodiscard std::unique_ptr<x::desktop::IWindows> create_shell_windows(const x::desktop::ShellExtension& shell, std::string& error);
_cold _nodiscard std::unique_ptr<x::desktop::IWindows> create_x11_windows(std::string& error);

} // namespace end

#endif /* X_DESKTOP_WINDOW_BACKENDS_H */
