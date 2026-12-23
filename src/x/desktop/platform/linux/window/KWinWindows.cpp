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
##  @file KWinWindows.cpp

File Description:
##  Windows of KDE: a KWin script that answers on D-Bus
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/desktop/platform/linux/window/backends.hpp"
#include "x/desktop/platform/linux/window/json.hpp"
#include "x/desktop/platform/linux/dbus.hpp"
#include <nlohmann/json.hpp>
#include <unordered_map>
#include <unistd.h>
#include <cstdlib>
#include <format>
#include <mutex>

//----------------------------------------------------------------//
/* DEFINE */

#define KWIN "org.kde.KWin"
#define REPLY_INTERFACE "io.x.desktop.Reply" // the script answers on our connection
#define REPLY_TIMEOUT std::chrono::milliseconds(2000)

//----------------------------------------------------------------//
/* TABLE */

/* Plasma 6 names first, then the ones of Plasma 5 */
static constexpr std::string_view LIST_SCRIPT = R"JS(
var all = workspace.windowList ? workspace.windowList() : workspace.clientList();
var found = [];
// Plasma 6 gives a list of desktops (empty: all), Plasma 5 a number (-1: all)
function numberOf(w) {
    if (w.desktops === undefined) return w.desktop > 0 ? w.desktop : 0;
    if (w.desktops.length !== 1) return 0;
    for (var j = 0; j < workspace.desktops.length; ++j)
        if (workspace.desktops[j].id === w.desktops[0].id) return j + 1;
    return 0;
}
for (var i = 0; i < all.length; ++i) {
    var w = all[i];
    if (!w.normalWindow && !w.dialog) continue;
    var g = w.frameGeometry;
    found.push({uuid: String(w.internalId), title: String(w.caption), app: String(w.resourceClass), pid: w.pid,
        x: Math.round(g.x), y: Math.round(g.y), width: Math.round(g.width), height: Math.round(g.height), workspace: numberOf(w)});
}
var answer = found;
)JS";

static constexpr std::string_view FOCUSED_SCRIPT = R"JS(
var w = workspace.activeWindow !== undefined ? workspace.activeWindow : workspace.activeClient;
var answer = w && (w.normalWindow || w.dialog) ? String(w.internalId) : "";
)JS";

/* {} = the window, then what to do with it */
static constexpr std::string_view ACTION_SCRIPT = R"JS(
var all = workspace.windowList ? workspace.windowList() : workspace.clientList();
var answer = false;
for (var i = 0; i < all.length; ++i) {{
    var w = all[i];
    if (String(w.internalId) !== {}) continue;
    {}
    answer = true;
}}
)JS";

static constexpr std::string_view ACTIVATE = "w.minimized = false; if (workspace.activeWindow !== undefined) workspace.activeWindow = w; else workspace.activeClient = w;";
static constexpr std::string_view PLACE = "if (w.setMaximize) w.setMaximize(false, false); w.frameGeometry = {{x: {}, y: {}, width: {}, height: {}}};";
static constexpr std::string_view CLOSE = "w.closeWindow();";
// {0} = the workspace, 1 based; "continue" leaves the answer false
static constexpr std::string_view MOVE = "if (w.desktops !== undefined) {{ if ({0} > workspace.desktops.length) continue; w.desktops = [workspace.desktops[{0} - 1]]; }} "
    "else {{ if ({0} > workspace.desktops) continue; w.desktop = {0}; }}";

//----------------------------------------------------------------//
/* CLASS */

class KWinWindows final: public x::desktop::IWindows {
    private:
        std::mutex _lock; // one connection, one script at a time
        std::unique_ptr<x::desktop::SessionBus> _bus;
        std::unordered_map<std::uint64_t, std::string> _uuids; // <id, uuid> of the last list
        std::size_t _scripts = 0;

        // ---------- Pre-Function -------- //
        _nodiscard std::optional<std::string> run_(const std::string_view body); // JSON of "answer" in the script
        _nodiscard std::vector<x::desktop::WindowInfo> list_(void);
        _nodiscard bool act_(const std::uint64_t id, std::string_view action);

    public:
        // ---------- Pre-Function -------- //
        _nodiscard std::vector<x::desktop::WindowInfo> list(void) override;
        _nodiscard std::optional<std::uint64_t> focused(void) override;

        // ------------ Function ---------- //
        _nodiscard std::string name(void) const override {return "kwin";};
        bool activate(const std::uint64_t id) override   {return this->act_(id, ACTIVATE);};
        bool place(const std::uint64_t id, const x::desktop::Rect& frame) override {return this->act_(id, std::format(PLACE, frame.x, frame.y, frame.width, frame.height));};
        bool close(const std::uint64_t id) override      {return this->act_(id, CLOSE);};
        bool moveToWorkspace(const std::uint64_t id, const int workspace) override {return workspace > 0 && this->act_(id, std::format(MOVE, workspace));};

        // ---------- Constructor --------- //
        explicit KWinWindows(std::unique_ptr<x::desktop::SessionBus> bus): _bus{std::move(bus)} { /* Nothing */ };
};

//----------------------------------------------------------------//
/* TOOLS */

// KWin names its windows with a UUID: its FNV-1a is the number of libx
_hot static std::uint64_t id_of(std::string_view uuid)
{
    std::uint64_t hash = 0xcbf29ce484222325ULL;

    for (const char c: uuid)
        hash = (hash ^ static_cast<unsigned char>(c)) * 0x100000001b3ULL;
    return hash;
}

// A file of this user only, removed once KWin has read it
_cold static std::string write_script(std::string_view content)
{
    const char* runtime = std::getenv("XDG_RUNTIME_DIR");
    std::string path = std::string(runtime != nullptr ? runtime : "/tmp") + "/x-desktop-XXXXXX.js";
    const int fd = ::mkstemps(path.data(), 3);

    if (fd < 0) return "";
    const bool written = ::write(fd, content.data(), content.size()) == static_cast<ssize_t>(content.size());
    (void)::close(fd);
    if (written) return path;
    (void)::unlink(path.c_str());
    return "";
}

//----------------------------------------------------------------//
/* FUNCTION */

std::optional<std::string> KWinWindows::run_(const std::string_view body)
{
    const std::string script = std::string(body) + std::format("callDBus(\"{}\", \"/\", \"{}\", \"reply\", JSON.stringify(answer));\n", this->_bus->uniqueName(), REPLY_INTERFACE);
    const std::string path = write_script(script);
    const std::string plugin = std::format("x-desktop-{}-{}", ::getpid(), ++this->_scripts);
    std::optional<std::string> answer;
    std::string error;

    if (path.empty()) return std::nullopt;

    const std::optional<std::vector<x::desktop::BusValue>> loaded = this->_bus->call({KWIN, "/Scripting", "org.kde.kwin.Scripting", "loadScript"}, {path, plugin}, error);
    if (loaded && !loaded->empty() && loaded->front().number >= 0) {
        const long long id = loaded->front().number;
        bool started = this->_bus->call({KWIN, std::format("/Scripting/Script{}", id), "org.kde.kwin.Script", "run"}, {}, error).has_value();
        if (!started) started = this->_bus->call({KWIN, std::format("/{}", id), "org.kde.kwin.Script", "run"}, {}, error).has_value(); // Plasma 5
        if (started) {
            const std::optional<std::vector<x::desktop::BusValue>> reply = this->_bus->serve(REPLY_INTERFACE, "reply", REPLY_TIMEOUT);
            if (reply && !reply->empty()) answer = reply->front().text;
        }
        (void)this->_bus->call({KWIN, "/Scripting", "org.kde.kwin.Scripting", "unloadScript"}, {plugin}, error);
    }
    (void)::unlink(path.c_str());
    return answer;
}

std::vector<x::desktop::WindowInfo> KWinWindows::list_(void)
{
    const std::optional<std::string> answer = this->run_(LIST_SCRIPT);
    std::vector<x::desktop::WindowInfo> windows;

    if (!answer) return windows;

    const x::app::Value found = x::app::Value::parse(*answer, nullptr, false);
    if (!found.is_array()) return windows;
    this->_uuids.clear();
    for (const x::app::Value& entry: found) {
        if (!entry.is_object()) continue;
        const std::string uuid = x::desktop::text_of(entry, "uuid");
        x::desktop::WindowInfo window;
        window.id = id_of(uuid);
        window.title = x::desktop::text_of(entry, "title");
        window.app = x::desktop::text_of(entry, "app");
        window.pid = x::desktop::number_of(entry, "pid");
        window.frame = {static_cast<int>(x::desktop::number_of(entry, "x")), static_cast<int>(x::desktop::number_of(entry, "y")),
            static_cast<int>(x::desktop::number_of(entry, "width")), static_cast<int>(x::desktop::number_of(entry, "height"))};
        window.workspace = static_cast<int>(x::desktop::number_of(entry, "workspace"));
        this->_uuids[window.id] = uuid;
        windows.push_back(std::move(window));
    }
    return windows;
}

bool KWinWindows::act_(const std::uint64_t id, std::string_view action)
{
    std::lock_guard<std::mutex> lock(this->_lock);

    if (!this->_uuids.contains(id)) (void)this->list_();
    auto it = this->_uuids.find(id);
    if (it == this->_uuids.end()) return false;

    const std::string uuid = x::app::Value(it->second).dump(); // a quoted string of the script
    return this->run_(std::vformat(ACTION_SCRIPT, std::make_format_args(uuid, action))) == std::optional<std::string>("true");
}

std::vector<x::desktop::WindowInfo> KWinWindows::list(void)
{
    std::lock_guard<std::mutex> lock(this->_lock);

    return this->list_();
}

std::optional<std::uint64_t> KWinWindows::focused(void)
{
    std::lock_guard<std::mutex> lock(this->_lock);
    const std::optional<std::string> answer = this->run_(FOCUSED_SCRIPT);

    if (!answer) return std::nullopt;

    const x::app::Value uuid = x::app::Value::parse(*answer, nullptr, false);
    if (!uuid.is_string() || uuid.get<std::string>().empty()) return std::nullopt;

    const std::uint64_t id = id_of(uuid.get<std::string>());
    this->_uuids[id] = uuid.get<std::string>();
    return id;
}

std::unique_ptr<x::desktop::IWindows> x::desktop::create_kwin_windows(std::string& error)
{
    std::unique_ptr<x::desktop::SessionBus> bus = x::desktop::connect_session_bus(error);

    if (!bus) return nullptr;

    const std::optional<std::vector<x::desktop::BusValue>> owned = bus->call({"org.freedesktop.DBus", "/org/freedesktop/DBus", "org.freedesktop.DBus", "NameHasOwner"}, {std::string(KWIN)}, error);
    if (!owned || owned->empty() || owned->front().number == 0) {
        error = "KWin is not on the session bus";
        return nullptr;
    }
    return std::make_unique<KWinWindows>(std::move(bus));
}
