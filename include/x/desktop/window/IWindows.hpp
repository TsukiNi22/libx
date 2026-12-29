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
##  @file IWindows.hpp

File Description:
##  Windows of the desktop: list, focus, place, close (Sway, Hyprland, KDE, GNOME, X11, Windows, macOS)
\**************************************************************/

#ifndef X_DESKTOP_IWINDOWS_H
    #define X_DESKTOP_IWINDOWS_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include "../geometry.hpp"  // x::desktop::Rect
    #include "../session.hpp"   // x::desktop::Session
    #include <optional>         // std::optional
    #include <cstdint>          // std::uint64_t
    #include <memory>           // std::unique_ptr
    #include <string>           // std::string
    #include <vector>           // std::vector

namespace x::desktop { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct WindowInfo {
    std::uint64_t id = 0; // native: X11 window, HWND, con_id (Sway), address (Hyprland), Mutter id, CGWindowID
    std::string title = ""; // UTF-8
    std::string app = ""; // application id, window class or program name
    long long pid = 0; // 0 = unknown
    x::desktop::Rect frame; // desktop pixels
    int workspace = 0; // 1 based, 0 = unknown or on every workspace
};

// GNOME gives its windows only to a Shell extension: the D-Bus object of the one of the application
struct ShellExtension {
    std::string destination = "org.gnome.Shell";
    std::string path = ""; // ex: "/io/github/tsukini22/xmouse", empty = no extension
    std::string interface = ""; // ex: "io.github.tsukini22.xmouse.Shell1"
};

struct WindowsOptions {
    x::desktop::Session session = x::desktop::current_session();
    x::desktop::ShellExtension shell;
};

//----------------------------------------------------------------//
/* CLASS */

/*
 * The normal windows (no panel, no dock), of every workspace; X11 and KDE list the minimized ones too, Windows does not
 * activate(), place(), close() and moveToWorkspace() return false when the window is gone or the desktop refuses
 * Workspaces are given by Sway, Hyprland, KDE, X11 and a GNOME extension that knows them, not by Windows and macOS
*/
class IWindows {
    public:
        // ---------- Pre-Function -------- //
        _nodiscard virtual std::vector<x::desktop::WindowInfo> list(void) = 0;
        _nodiscard virtual std::optional<x::desktop::WindowInfo> info(const std::uint64_t id); // nullopt: closed
        virtual bool activate(const std::uint64_t id) = 0; // raised and focused
        virtual bool place(const std::uint64_t id, const x::desktop::Rect& frame) = 0; // moved and resized
        virtual bool close(const std::uint64_t id) = 0; // asks, the application may keep it
        _nodiscard virtual std::string name(void) const = 0; // "sway", "hyprland", "kwin", "gnome-shell", "x11", "win32", "quartz"

        // ------------ Function ---------- //
        /* tools, what a desktop may not give */
        inline virtual bool moveToWorkspace(const std::uint64_t, const int)  {return false;}; // id, workspace (1 based); false too when unsupported
        _nodiscard inline virtual std::optional<std::uint64_t> focused(void) {return std::nullopt;}; // the window with the keyboard, nullopt: none or unknown

        // ----------- Destructor --------- //
        virtual ~IWindows() = default;
};

//----------------------------------------------------------------//
/* PROTOTYPE */

// nullptr: the windows of this desktop cannot be reached (error says why)
_nodiscard std::unique_ptr<x::desktop::IWindows> create_windows(const x::desktop::WindowsOptions& options, std::string& error);

} // namespace end

#endif /* X_DESKTOP_IWINDOWS_H */
