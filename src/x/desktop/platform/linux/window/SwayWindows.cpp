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
##  @file SwayWindows.cpp

File Description:
##  Windows of Sway, through its i3 IPC socket
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/desktop/platform/linux/window/backends.hpp"
#include "x/desktop/platform/linux/window/json.hpp"
#include "x/desktop/platform/linux/socket.hpp"
#include <nlohmann/json.hpp>
#include <algorithm>
#include <optional>
#include <cstring>
#include <format>

//----------------------------------------------------------------//
/* DEFINE */

/* i3 IPC */
#define IPC_MAGIC "i3-ipc"
#define IPC_HEADER 14 // magic, length, type
#define IPC_RUN_COMMAND 0
#define IPC_GET_TREE 4

//----------------------------------------------------------------//
/* CLASS */

class SwayWindows final: public x::desktop::IWindows {
    private:
        std::string _socket;

        // ---------- Pre-Function -------- //
        _nodiscard std::optional<std::string> send_(const std::uint32_t type, const std::string& payload) const;
        _nodiscard bool run_(const std::string& command) const;

    public:
        // ---------- Pre-Function -------- //
        _nodiscard std::vector<x::desktop::WindowInfo> list(void) override;
        bool place(const std::uint64_t id, const x::desktop::Rect& frame) override;
        bool moveToWorkspace(const std::uint64_t id, const int workspace) override {return workspace > 0 && this->run_(std::format("[con_id={}] move container to workspace number {}", id, workspace));};
        _nodiscard std::optional<std::uint64_t> focused(void) override;

        // ------------ Function ---------- //
        _nodiscard std::string name(void) const override {return "sway";};
        bool activate(const std::uint64_t id) override   {return this->run_(std::format("[con_id={}] focus", id));};
        bool close(const std::uint64_t id) override      {return this->run_(std::format("[con_id={}] kill", id));};

        // ---------- Constructor --------- //
        explicit SwayWindows(const std::string& socket): _socket{socket} { /* Nothing */ };
};

//----------------------------------------------------------------//
/* TOOLS */

// The views are the nodes with a process, under outputs, workspaces and containers
_hot static void collect(const x::app::Value& node, int workspace, std::vector<x::desktop::WindowInfo>& windows, std::optional<std::uint64_t>& focused)
{
    if (x::desktop::text_of(node, "name") == "__i3") return; // the scratchpad is not shown
    // A workspace without number has -1
    if (x::desktop::text_of(node, "type") == "workspace") workspace = static_cast<int>(std::max(x::desktop::number_of(node, "num"), 0LL));

    if (node.contains("pid")) {
        x::desktop::WindowInfo window;
        window.id = static_cast<std::uint64_t>(x::desktop::number_of(node, "id"));
        window.title = x::desktop::text_of(node, "name");
        window.app = x::desktop::text_of(node, "app_id");
        window.pid = x::desktop::number_of(node, "pid");
        if (window.app.empty() && node.contains("window_properties")) window.app = x::desktop::text_of(node["window_properties"], "class"); // Xwayland
        if (node.contains("rect")) {
            const x::app::Value& rect = node["rect"];
            window.frame = {static_cast<int>(x::desktop::number_of(rect, "x")), static_cast<int>(x::desktop::number_of(rect, "y")),
                static_cast<int>(x::desktop::number_of(rect, "width")), static_cast<int>(x::desktop::number_of(rect, "height"))};
        }
        window.workspace = workspace;
        if (node.contains("focused") && node["focused"] == true) focused = window.id;
        windows.push_back(std::move(window));
    }
    for (const char* children: {"nodes", "floating_nodes"}) {
        if (!node.contains(children)) continue;
        for (const x::app::Value& child: node[children])
            collect(child, workspace, windows, focused);
    }
}

//----------------------------------------------------------------//
/* FUNCTION */

std::optional<std::string> SwayWindows::send_(const std::uint32_t type, const std::string& payload) const
{
    x::desktop::UnixStream stream(this->_socket);
    const std::uint32_t length = static_cast<std::uint32_t>(payload.size());
    std::string request = IPC_MAGIC;
    std::uint32_t answered = 0;

    if (!stream.isConnected()) return std::nullopt;
    request.append(reinterpret_cast<const char*>(&length), sizeof(length));
    request.append(reinterpret_cast<const char*>(&type), sizeof(type));
    request += payload;
    if (!stream.send(request)) return std::nullopt;

    const std::optional<std::string> header = stream.read(IPC_HEADER);
    if (!header || !header->starts_with(IPC_MAGIC)) return std::nullopt;
    std::memcpy(&answered, header->data() + std::strlen(IPC_MAGIC), sizeof(answered));
    return stream.read(answered);
}

bool SwayWindows::run_(const std::string& command) const
{
    const std::optional<std::string> answer = this->send_(IPC_RUN_COMMAND, command);

    if (!answer) return false;

    const x::app::Value results = x::app::Value::parse(*answer, nullptr, false);
    if (!results.is_array() || results.empty()) return false;
    for (const x::app::Value& result: results)
        if (!result.is_object() || result.value("success", false) != true) return false;
    return true;
}

std::vector<x::desktop::WindowInfo> SwayWindows::list(void)
{
    const std::optional<std::string> answer = this->send_(IPC_GET_TREE, "");
    std::vector<x::desktop::WindowInfo> windows;
    std::optional<std::uint64_t> focused;

    if (!answer) return windows;

    const x::app::Value tree = x::app::Value::parse(*answer, nullptr, false);
    if (tree.is_object()) collect(tree, 0, windows, focused);
    return windows;
}

std::optional<std::uint64_t> SwayWindows::focused(void)
{
    const std::optional<std::string> answer = this->send_(IPC_GET_TREE, "");
    std::vector<x::desktop::WindowInfo> windows;
    std::optional<std::uint64_t> focused;

    if (!answer) return std::nullopt;

    const x::app::Value tree = x::app::Value::parse(*answer, nullptr, false);
    if (tree.is_object()) collect(tree, 0, windows, focused);
    return focused;
}

bool SwayWindows::place(const std::uint64_t id, const x::desktop::Rect& frame)
{
    return this->run_(std::format("[con_id={}] floating enable, resize set {} px {} px, move absolute position {} px {} px",
        id, frame.width, frame.height, frame.x, frame.y));
}

std::unique_ptr<x::desktop::IWindows> x::desktop::create_sway_windows(const std::string& socket, std::string& error)
{
    if (!x::desktop::UnixStream(socket).isConnected()) {
        error = "Sway does not answer on its socket (SWAYSOCK)";
        return nullptr;
    }
    return std::make_unique<SwayWindows>(socket);
}
