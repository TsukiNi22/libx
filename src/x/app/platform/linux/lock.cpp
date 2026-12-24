/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 24/12/2026 by @author Tsukini

File Name:
##  @file lock.cpp

File Description:
##  Locked screen and sleep, told by logind and the screen saver
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "x/app/watch/LockWatch.hpp"
#include "x/app/process/Command.hpp"
#include "x/app/platform/system.hpp"
#include <algorithm>
#include <unistd.h>
#include <cctype>
#include <cstdio>
#include <thread>
#include <atomic>
#include <mutex>
#include <array>

static constexpr std::chrono::milliseconds LISTEN(100); // on each monitor in turn

//----------------------------------------------------------------//
/* STRUCT */

// A "gdbus monitor" and what it has said of an unfinished line
struct Monitor {
    x::app::Command program;
    std::string said;
};

struct x::app::LockWatch::Impl {
    std::function<void(bool)> changed;
    std::vector<Monitor> monitors;
    std::string session; // object of logind of this session, "": not known
    bool hinted = false; // logind: the screen of this session is locked
    bool saving = false; // the screen saver is active
    bool sleeping = false;
    bool told = false; // some source tells
    bool last = false; // value given to `changed`
    mutable std::mutex lock;
    std::atomic<bool> stopping = false;
    std::thread thread;

    void monitor(const std::string& bus, const std::string& name);
    void heard(const std::string_view line);
    void run(void);
};

//----------------------------------------------------------------//
/* FUNCTION */

// What loginctl says of a property, "": nothing
static std::string login_value(const std::string& command, const std::string& id, const std::string& property)
{
    x::app::CommandOptions options;

    options.timeout = std::chrono::seconds(2);
    options.errors = x::app::ErrorOutput::Dropped;

    const x::app::CommandResult result = x::app::run_command("loginctl", {command, id, "--property=" + property, "--value"}, options);
    if (result.code != 0) return "";
    return result.output.substr(0, result.output.find('\n'));
}

// The id of a session in the name of an object: "2" is "_32"
static std::string escaped(const std::string_view id)
{
    std::string label;

    for (std::size_t i = 0; i < id.size(); ++i) {
        const unsigned char c = static_cast<unsigned char>(id[i]);
        std::array<char, 4> code = {};
        if (std::isalpha(c) || (i > 0 && std::isdigit(c))) {
            label += id[i];
        } else {
            (void)std::snprintf(code.data(), code.size(), "_%02x", c);
            label += code.data();
        }
    }
    return label;
}

void x::app::LockWatch::Impl::monitor(const std::string& bus, const std::string& name)
{
    x::app::CommandOptions options;

    options.errors = x::app::ErrorOutput::Dropped;
    try {
        this->monitors.push_back({.program = x::app::Command("gdbus", {"monitor", bus, "--dest", name}, options), .said = ""});
    } catch (const utils::exception::IException&) {} // no gdbus: this source doesn't tell
}

// "/object: interface.Signal (values)"
void x::app::LockWatch::Impl::heard(const std::string_view line)
{
    const std::size_t colon = line.find(": ");
    const std::string_view object = line.substr(0, colon == std::string_view::npos ? 0 : colon);
    const std::string_view signal = colon == std::string_view::npos ? line : line.substr(colon + 2);
    const bool yes = signal.find("(true,)") != std::string_view::npos;
    const bool mine = !this->session.empty() && object == this->session;

    if (line.starts_with("The name ") && line.find(" is owned by ") != std::string_view::npos) {
        // logind without a session of ours only tells of the sleep
        this->told = this->told || !this->session.empty() || line.find("ScreenSaver") != std::string_view::npos;
    } else if (signal.starts_with("org.freedesktop.login1.Manager.PrepareForSleep ")) {
        this->sleeping = yes;
    } else if (signal.ends_with("ScreenSaver.ActiveChanged (true,)") || signal.ends_with("ScreenSaver.ActiveChanged (false,)")) {
        this->saving = yes;
    } else if (mine && signal.starts_with("org.freedesktop.login1.Session.Lock ")) {
        this->hinted = true;
    } else if (mine && signal.starts_with("org.freedesktop.login1.Session.Unlock ")) {
        this->hinted = false;
    } else if (mine && signal.find("'LockedHint': <") != std::string_view::npos) {
        this->hinted = signal.find("'LockedHint': <true>") != std::string_view::npos;
    }
}

void x::app::LockWatch::Impl::run(void)
{
    while (!this->stopping && !this->monitors.empty()) {
        for (std::size_t i = 0; i < this->monitors.size() && !this->stopping; ++i) {
            Monitor& monitor = this->monitors[i];
            const bool open = monitor.program.read(monitor.said, LISTEN);
            bool changedNow = false;
            bool value = false;
            {
                const std::lock_guard<std::mutex> held(this->lock);
                for (std::size_t end = monitor.said.find('\n'); end != std::string::npos; end = monitor.said.find('\n')) {
                    this->heard(std::string_view(monitor.said).substr(0, end));
                    monitor.said.erase(0, end + 1);
                }
                value = this->hinted || this->saving || this->sleeping;
                changedNow = value != this->last;
                this->last = value;
            }
            if (changedNow && this->changed) {
                try {this->changed(value);} catch (...) {} // the watch goes on
            }
            if (!open) this->monitors.erase(this->monitors.begin() + static_cast<std::ptrdiff_t>(i--));
        }
    }
}

std::optional<bool> x::app::LockWatch::locked(void) const
{
    const std::lock_guard<std::mutex> held(this->_impl->lock);

    if (!this->_impl->told) return std::nullopt;
    return this->_impl->last;
}

x::app::LockWatch::LockWatch(std::function<void(bool)> changed)
: _impl{std::make_unique<Impl>()}
{
    try {
        const std::optional<std::filesystem::path> variable = x::app::platform::environment_path("XDG_SESSION_ID");
        // A service of the user has no session of its own: the one of the display
        const std::string id = variable ? variable->string() : login_value("show-user", std::to_string(::getuid()), "Display");

        this->_impl->changed = std::move(changed);
        if (!id.empty()) {
            const std::string hint = login_value("show-session", id, "LockedHint");
            this->_impl->session = "/org/freedesktop/login1/session/" + escaped(id);
            this->_impl->told = hint == "yes" || hint == "no";
            this->_impl->hinted = hint == "yes";
            this->_impl->last = this->_impl->hinted;
        }
        this->_impl->monitor("--system", "org.freedesktop.login1");
        this->_impl->monitor("--session", "org.freedesktop.ScreenSaver");
        this->_impl->monitor("--session", "org.gnome.ScreenSaver");
        this->_impl->thread = std::thread(&Impl::run, this->_impl.get());
    } catch (...) {} // what could not be set up doesn't tell
}

x::app::LockWatch::~LockWatch()
{
    this->_impl->stopping = true;
    if (this->_impl->thread.joinable()) this->_impl->thread.join();
}
