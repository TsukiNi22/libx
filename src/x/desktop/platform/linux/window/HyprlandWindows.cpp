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
##  @file HyprlandWindows.cpp

File Description:
##  Windows of Hyprland, through its request socket
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/desktop/platform/linux/window/backends.hpp"
#include "x/desktop/platform/linux/window/json.hpp"
#include "x/desktop/platform/linux/socket.hpp"
#include <nlohmann/json.hpp>
#include <algorithm>
#include <optional>
#include <cstdlib>
#include <format>

//----------------------------------------------------------------//
/* CLASS */

class HyprlandWindows final: public x::desktop::IWindows {
    private:
        std::string _socket;

        // ---------- Pre-Function -------- //
        _nodiscard std::optional<std::string> send_(const std::string& request) const;

        // ------------ Function ---------- //
        _nodiscard bool dispatch_(const std::string& arguments) const {return this->send_("dispatch " + arguments) == std::optional<std::string>("ok");};

    public:
        // ---------- Pre-Function -------- //
        _nodiscard std::vector<x::desktop::WindowInfo> list(void) override;
        bool place(const std::uint64_t id, const x::desktop::Rect& frame) override;
        bool moveToWorkspace(const std::uint64_t id, const int workspace) override {return workspace > 0 && this->dispatch_(std::format("movetoworkspacesilent {},address:0x{:x}", workspace, id));};
        _nodiscard std::optional<std::uint64_t> focused(void) override;

        // ------------ Function ---------- //
        _nodiscard std::string name(void) const override {return "hyprland";};
        bool activate(const std::uint64_t id) override   {return this->dispatch_(std::format("focuswindow address:0x{:x}", id));};
        bool close(const std::uint64_t id) override      {return this->dispatch_(std::format("closewindow address:0x{:x}", id));};

        // ---------- Constructor --------- //
        explicit HyprlandWindows(const std::string& socket): _socket{socket} { /* Nothing */ };
};

//----------------------------------------------------------------//
/* TOOLS */

// "at": [x, y] and "size": [width, height]
_cold static int pair_of(const x::app::Value& client, const char* key, const std::size_t index)
{
    auto it = client.find(key);

    if (it == client.end() || !it->is_array() || it->size() != 2 || !(*it)[index].is_number()) return 0;
    return (*it)[index].get<int>();
}

// "workspace": {"id": n, "name": ...}, negative for the special ones
_cold static int workspace_of(const x::app::Value& client)
{
    auto it = client.find("workspace");

    if (it == client.end() || !it->is_object()) return 0;
    return static_cast<int>(std::max(x::desktop::number_of(*it, "id"), 0LL));
}

//----------------------------------------------------------------//
/* FUNCTION */

std::optional<std::string> HyprlandWindows::send_(const std::string& request) const
{
    x::desktop::UnixStream stream(this->_socket);

    if (!stream.isConnected() || !stream.send(request)) return std::nullopt;
    return stream.readAll();
}

std::vector<x::desktop::WindowInfo> HyprlandWindows::list(void)
{
    const std::optional<std::string> answer = this->send_("j/clients");
    std::vector<x::desktop::WindowInfo> windows;

    if (!answer) return windows;

    const x::app::Value clients = x::app::Value::parse(*answer, nullptr, false);
    if (!clients.is_array()) return windows;
    for (const x::app::Value& client: clients) {
        if (!client.is_object() || client.value("mapped", true) == false || client.value("hidden", false) == true) continue;
        x::desktop::WindowInfo window;
        window.id = std::strtoull(x::desktop::text_of(client, "address").c_str(), nullptr, 16);
        window.title = x::desktop::text_of(client, "title");
        window.app = x::desktop::text_of(client, "class");
        window.pid = x::desktop::number_of(client, "pid");
        window.frame = {pair_of(client, "at", 0), pair_of(client, "at", 1), pair_of(client, "size", 0), pair_of(client, "size", 1)};
        window.workspace = workspace_of(client);
        if (window.id != 0) windows.push_back(std::move(window));
    }
    return windows;
}

bool HyprlandWindows::place(const std::uint64_t id, const x::desktop::Rect& frame)
{
    // A tiled window cannot be given a place: it floats first (no effect when it already does)
    if (!this->dispatch_(std::format("setfloating address:0x{:x}", id))) return false;
    if (!this->dispatch_(std::format("resizewindowpixel exact {} {},address:0x{:x}", frame.width, frame.height, id))) return false;
    return this->dispatch_(std::format("movewindowpixel exact {} {},address:0x{:x}", frame.x, frame.y, id));
}

std::optional<std::uint64_t> HyprlandWindows::focused(void)
{
    const std::optional<std::string> answer = this->send_("j/activewindow");

    if (!answer) return std::nullopt;

    const x::app::Value window = x::app::Value::parse(*answer, nullptr, false);
    if (!window.is_object()) return std::nullopt;

    const std::uint64_t id = std::strtoull(x::desktop::text_of(window, "address").c_str(), nullptr, 16); // {} when none
    if (id == 0) return std::nullopt;
    return id;
}

std::unique_ptr<x::desktop::IWindows> x::desktop::create_hyprland_windows(const std::string& socket, std::string& error)
{
    if (!x::desktop::UnixStream(socket).isConnected()) {
        error = "Hyprland does not answer on its socket";
        return nullptr;
    }
    return std::make_unique<HyprlandWindows>(socket);
}
