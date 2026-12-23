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
##  @file ShellWindows.cpp

File Description:
##  Windows of GNOME, through the Shell extension of the application
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/desktop/platform/linux/window/backends.hpp"
#include "x/desktop/platform/linux/dbus.hpp"
#include <unordered_map>
#include <algorithm>
#include <mutex>

//----------------------------------------------------------------//
/* DEFINE */

#define WINDOW_FIELDS 8 // a(tssuiiii): id, title, class, pid, x, y, width, height

//----------------------------------------------------------------//
/* CLASS */

class ShellWindows final: public x::desktop::IWindows {
    private:
        std::mutex _lock; // one connection
        x::desktop::ShellExtension _shell;
        std::unique_ptr<x::desktop::SessionBus> _bus;

        // ---------- Pre-Function -------- //
        _nodiscard bool call_(const std::string& member, const std::vector<x::desktop::BusArgument>& arguments);

    public:
        // ---------- Pre-Function -------- //
        _nodiscard std::optional<std::vector<x::desktop::WindowInfo>> query(std::string& error);
        _nodiscard std::vector<x::desktop::WindowInfo> list(void) override;
        bool activate(const std::uint64_t id) override;
        bool place(const std::uint64_t id, const x::desktop::Rect& frame) override;
        bool close(const std::uint64_t id) override;
        bool moveToWorkspace(const std::uint64_t id, const int workspace) override;
        _nodiscard std::optional<std::uint64_t> focused(void) override;

        // ------------ Function ---------- //
        _nodiscard std::string name(void) const override {return "gnome-shell";};

        // ---------- Constructor --------- //
        ShellWindows(const x::desktop::ShellExtension& shell, std::unique_ptr<x::desktop::SessionBus> bus): _shell{shell}, _bus{std::move(bus)} { /* Nothing */ };
};

//----------------------------------------------------------------//
/* FUNCTION */

bool ShellWindows::call_(const std::string& member, const std::vector<x::desktop::BusArgument>& arguments)
{
    std::lock_guard<std::mutex> lock(this->_lock);
    std::string error;
    const std::optional<std::vector<x::desktop::BusValue>> answer = this->_bus->call({this->_shell.destination, this->_shell.path, this->_shell.interface, member}, arguments, error);

    // Refused by the extension: it answers false
    return answer && (answer->empty() || answer->front().number != 0);
}

std::optional<std::vector<x::desktop::WindowInfo>> ShellWindows::query(std::string& error)
{
    std::lock_guard<std::mutex> lock(this->_lock);
    const std::optional<std::vector<x::desktop::BusValue>> answer = this->_bus->call({this->_shell.destination, this->_shell.path, this->_shell.interface, "ListWindows"}, {}, error);
    std::vector<x::desktop::WindowInfo> windows;

    if (!answer) return std::nullopt;
    if (answer->empty()) return windows;

    // a(ti): id, workspace; an extension without the method leaves them unknown
    std::string ignored;
    const std::optional<std::vector<x::desktop::BusValue>> placed = this->_bus->call({this->_shell.destination, this->_shell.path, this->_shell.interface, "GetWorkspaces"}, {}, ignored);
    std::unordered_map<std::uint64_t, int> workspaces;
    if (placed && !placed->empty())
        for (const x::desktop::BusValue& entry: placed->front().items)
            if (entry.items.size() >= 2) workspaces[static_cast<std::uint64_t>(entry.items[0].number)] = static_cast<int>(entry.items[1].number);
    for (const x::desktop::BusValue& entry: answer->front().items) {
        if (entry.items.size() < WINDOW_FIELDS) continue;
        x::desktop::WindowInfo window;
        window.id = static_cast<std::uint64_t>(entry.items[0].number);
        window.title = entry.items[1].text;
        window.app = entry.items[2].text;
        window.pid = entry.items[3].number;
        window.frame = {static_cast<int>(entry.items[4].number), static_cast<int>(entry.items[5].number),
            static_cast<int>(entry.items[6].number), static_cast<int>(entry.items[7].number)};
        if (const auto found = workspaces.find(window.id); found != workspaces.end()) window.workspace = found->second;
        windows.push_back(std::move(window));
    }
    return windows;
}

std::vector<x::desktop::WindowInfo> ShellWindows::list(void)
{
    std::string error;

    return this->query(error).value_or(std::vector<x::desktop::WindowInfo>{});
}

bool ShellWindows::activate(const std::uint64_t id)
{
    return this->call_("ActivateWindow", {id});
}

bool ShellWindows::place(const std::uint64_t id, const x::desktop::Rect& frame)
{
    return this->call_("MoveResizeWindow", {id, static_cast<std::int32_t>(frame.x), static_cast<std::int32_t>(frame.y),
        static_cast<std::int32_t>(frame.width), static_cast<std::int32_t>(frame.height)});
}

bool ShellWindows::close(const std::uint64_t id)
{
    return this->call_("CloseWindow", {id});
}

bool ShellWindows::moveToWorkspace(const std::uint64_t id, const int workspace)
{
    return workspace > 0 && this->call_("MoveToWorkspace", {id, static_cast<std::int32_t>(workspace)});
}

std::optional<std::uint64_t> ShellWindows::focused(void)
{
    std::lock_guard<std::mutex> lock(this->_lock);
    std::string error;
    const std::optional<std::vector<x::desktop::BusValue>> answer = this->_bus->call({this->_shell.destination, this->_shell.path, this->_shell.interface, "GetFocusedWindow"}, {}, error);

    if (!answer || answer->empty() || answer->front().number == 0) return std::nullopt;
    return static_cast<std::uint64_t>(answer->front().number);
}

std::unique_ptr<x::desktop::IWindows> x::desktop::create_shell_windows(const x::desktop::ShellExtension& shell, std::string& error)
{
    if (shell.path.empty() || shell.interface.empty()) {
        error = "GNOME Wayland gives the window list only to a Shell extension: none configured";
        return nullptr;
    }

    std::unique_ptr<x::desktop::SessionBus> bus = x::desktop::connect_session_bus(error);
    if (!bus) return nullptr;

    std::unique_ptr<ShellWindows> windows = std::make_unique<ShellWindows>(shell, std::move(bus));
    if (!windows->query(error)) {
        error = "the GNOME Shell extension does not answer (" + error + ")";
        return nullptr;
    }
    return windows;
}
