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
##  @file hidden.cpp

File Description:
##  A headless Wayland compositor of its own, ending with its owner
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "x/desktop/platform/linux/screen/backends.hpp"
#include "x/desktop/platform/linux/wayland.hpp"
#include "x/desktop/hidden/HiddenDesktop.hpp"
#include "x/desktop/screen/camera.hpp"
#include "x/desktop/hidden/mark.hpp"
#include "x/app/process/Command.hpp"
#include "x/app/doctor/Doctor.hpp"
#include "x/app/process/list.hpp"
#include <filesystem>
#include <sys/stat.h>
#include <unistd.h>
#include <cstdlib>
#include <fstream>
#include <fcntl.h>
#include <format>
#include <thread>
#include <mutex>

//----------------------------------------------------------------//
/* DEFINE */

// The program dies with its owner: the writer of the fifo "$0" gone, the whole group is killed
#define GUARD "\"$@\" &\nprogram=$!\n( read gone < \"$0\"; kill -KILL 0 ) &\nwait \"$program\"\n"
#define START_WAIT std::chrono::seconds(10) // for the display of the compositor
#define START_STEP std::chrono::milliseconds(50)
#define FALLBACK_WIDTH 1280 // of a headless output nobody resized
#define FALLBACK_HEIGHT 720

//----------------------------------------------------------------//
/* STRUCT */

struct x::desktop::HiddenDesktop::Impl {
    std::filesystem::path folder; // private, of this desktop only
    std::filesystem::path display; // socket of the compositor
    std::vector<x::app::Command> programs; // each one in its guard, the compositor first
    std::map<std::string, std::string> environment;
    std::function<std::vector<x::desktop::Rect>(void)> masks;
    x::desktop::Session session;
    x::desktop::Size size;
    mutable std::mutex lock;
    int lifeline = -1; // held open: what the guards read

    ~Impl();
};

//----------------------------------------------------------------//
/* TOOLS */

// The program in its guard, in a group of its own
_cold static x::app::Command tied_command(const std::filesystem::path& fifo, const std::vector<std::string>& words,
    const std::map<std::string, std::string>& environment)
{
    x::app::CommandOptions options;
    std::vector<std::string> args = {"-c", GUARD, fifo.string()};

    args.insert(args.end(), words.begin(), words.end());
    options.environment = environment;
    options.errors = x::app::ErrorOutput::Dropped;
    options.capture = false;
    options.tree = true;
    return x::app::Command("/bin/sh", args, options);
}

// The first of them that is installed, "": none
_cold static std::string find_compositor(const std::string& wanted)
{
    const std::vector<std::string> names = wanted.empty() ? std::vector<std::string>{"cage", "sway", "labwc"} : std::vector<std::string>{wanted};

    for (const std::string& name: names) {
        if (name.find('/') != std::string::npos) {
            if (::access(name.c_str(), X_OK) == 0) return name;
        } else if (const std::optional<std::filesystem::path> found = x::app::find_program(name)) {
            return found->string();
        }
    }
    return "";
}

// A folder only this user reads, its name the mark of a hidden desktop
_cold static std::filesystem::path private_folder(std::string& error)
{
    const char* runtime = std::getenv("XDG_RUNTIME_DIR");
    std::string path = (runtime != nullptr && runtime[0] == '/' ? std::string(runtime) : std::string("/tmp")) + "/" HIDDEN_MARK "XXXXXX";

    if (::mkdtemp(path.data()) == nullptr) {
        error = "no temporary folder for the hidden desktop";
        return {};
    }
    return path;
}

// The socket the compositor opens in its folder, empty: it ended or did not in time
_cold static std::filesystem::path wait_display(const std::filesystem::path& folder, x::app::Command& compositor)
{
    const std::chrono::steady_clock::time_point deadline = std::chrono::steady_clock::now() + START_WAIT;

    while (std::chrono::steady_clock::now() < deadline && compositor.running()) {
        std::error_code failed;
        for (const std::filesystem::directory_entry& entry: std::filesystem::directory_iterator(folder, failed)) {
            const std::string name = entry.path().filename().string();
            if (name.starts_with("wayland-") && !name.ends_with(".lock") && entry.is_socket(failed)) return entry.path();
        }
        std::this_thread::sleep_for(START_STEP);
    }
    return {};
}

_cold static bool wait_socket(const std::filesystem::path& socket, x::app::Command& program)
{
    const std::chrono::steady_clock::time_point deadline = std::chrono::steady_clock::now() + START_WAIT;
    std::error_code failed;

    while (std::chrono::steady_clock::now() < deadline && program.running()) {
        if (std::filesystem::is_socket(socket, failed)) return true;
        std::this_thread::sleep_for(START_STEP);
    }
    return false;
}

/*
 * A session bus of its own: a program already open on the real desktop does not take the request of the one
 * started here (single instance applications). Without dbus-daemon, no bus at all
*/
_cold static std::string private_bus(x::desktop::HiddenDesktop::Impl& desktop, const std::filesystem::path& fifo)
{
    const std::optional<std::filesystem::path> daemon = x::app::find_program("dbus-daemon");
    const std::filesystem::path socket = desktop.folder / "bus";
    const std::string address = "unix:path=" + socket.string();

    if (!daemon) return "disabled:";
    desktop.programs.push_back(tied_command(fifo, {daemon->string(), "--session", "--nofork", "--nopidfile", "--address=" + address}, {}));
    return wait_socket(socket, desktop.programs.back()) ? address : "disabled:";
}

// The compositor and what it needs to open without screen nor keyboard
_cold static bool open_compositor(x::desktop::HiddenDesktop::Impl& desktop, const std::string& compositor, const std::string& bus,
    const std::filesystem::path& fifo, std::string& error)
{
    const std::string kind = std::filesystem::path(compositor).filename().string();
    const std::filesystem::path ipc = desktop.folder / "sway.sock";
    std::vector<std::string> words = {compositor};
    const std::map<std::string, std::string> environment = {
        {"XDG_RUNTIME_DIR", desktop.folder.string()},
        {"WLR_BACKENDS", "headless"},
        {"WLR_LIBINPUT_NO_DEVICES", "1"},
        {"WLR_RENDERER", "pixman"},
        {"WAYLAND_DISPLAY", ""}, // never a window of the real desktop
        {"DISPLAY", ""},
        {"SWAYSOCK", ipc.string()},
        {"HYPRLAND_INSTANCE_SIGNATURE", ""},
        {"DBUS_SESSION_BUS_ADDRESS", bus},
    };

    if (kind == "sway") {
        const std::filesystem::path config = desktop.folder / "config";
        std::ofstream file(config);
        file << std::format("output * resolution {}x{} position 0 0\nxwayland disable\ndefault_border none\n", desktop.size.width, desktop.size.height);
        file.close();
        words.insert(words.end(), {"-c", config.string()});
    } else if (kind == "cage") {
        words.insert(words.end(), {"--", "sleep", "infinity"}); // it lives as long as this one
    } else if (kind == "labwc") {
        const std::filesystem::path config = desktop.folder / "labwc"; // empty: not the one of the user
        std::error_code failed;
        (void)std::filesystem::create_directory(config, failed);
        words.insert(words.end(), {"-C", config.string()});
    } else {
        error = "unknown compositor: " + kind + " (cage, sway or labwc)";
        return false;
    }

    desktop.programs.push_back(tied_command(fifo, words, environment));
    desktop.display = wait_display(desktop.folder, desktop.programs.back());
    if (desktop.display.empty()) {
        error = kind + " opened no display";
        return false;
    }

    desktop.session = {x::desktop::DisplayServer::Wayland, x::desktop::Compositor::Unknown, false, desktop.display.string()};
    if (kind == "sway") {
        desktop.session.compositor = x::desktop::Compositor::Sway;
        desktop.session.socket = ipc.string();
        return true;
    }

    // cage and labwc take no size: asked to the output, else it keeps the usual one
    x::app::CommandOptions options;
    options.environment = {{"WAYLAND_DISPLAY", desktop.display.string()}};
    const x::app::CommandResult resized = x::app::run_command("wlr-randr",
        {"--output", "HEADLESS-1", "--custom-mode", std::format("{}x{}", desktop.size.width, desktop.size.height)}, options);
    if (resized.code != 0) desktop.size = {FALLBACK_WIDTH, FALLBACK_HEIGHT};
    return true;
}

//----------------------------------------------------------------//
/* FUNCTION */

x::desktop::HiddenDesktop::Impl::~Impl()
{
    std::error_code failed;

    if (this->lifeline >= 0) (void)::close(this->lifeline);
    // The last started first, the compositor and the bus after their programs
    while (!this->programs.empty()) {
        this->programs.back().killTree();
        this->programs.pop_back();
    }
    if (!this->folder.empty()) (void)std::filesystem::remove_all(this->folder, failed);
}

x::desktop::HiddenDesktop::HiddenDesktop(std::unique_ptr<Impl> impl): _impl{std::move(impl)}
{
    /* Nothing */
}

x::desktop::HiddenDesktop::~HiddenDesktop() = default;

std::unique_ptr<x::desktop::HiddenDesktop> x::desktop::HiddenDesktop::create(const x::desktop::HiddenOptions& options, std::string& error)
{
    error.clear();
    if (options.size.width <= 0 || options.size.height <= 0 || options.size.width > 16384 || options.size.height > 16384) {
        error = "the size of a hidden desktop is between 1 and 16384";
        return nullptr;
    }

    const std::string compositor = find_compositor(options.compositor);
    if (compositor.empty()) {
        error = options.compositor.empty() ? "no compositor for a hidden desktop: install cage, sway or labwc" : "not installed: " + options.compositor;
        return nullptr;
    }

    std::unique_ptr<Impl> desktop = std::make_unique<Impl>();
    desktop->masks = options.masks;
    desktop->size = options.size;
    desktop->folder = private_folder(error);
    if (desktop->folder.empty()) return nullptr;

    // Read and write: a writer is there from the start, and only this process holds it
    const std::filesystem::path fifo = desktop->folder / "owner";
    if (::mkfifo(fifo.c_str(), 0600) == 0) desktop->lifeline = ::open(fifo.c_str(), O_RDWR | O_CLOEXEC);
    if (desktop->lifeline < 0) {
        error = "the hidden desktop cannot be tied to its owner";
        return nullptr;
    }

    try {
        const std::string bus = private_bus(*desktop, fifo);
        if (!open_compositor(*desktop, compositor, bus, fifo, error)) return nullptr;
        desktop->environment = {
            {"WAYLAND_DISPLAY", desktop->display.string()},
            {"DISPLAY", ""},
            {"SWAYSOCK", (desktop->folder / "sway.sock").string()},
            {"HYPRLAND_INSTANCE_SIGNATURE", ""},
            {"DBUS_SESSION_BUS_ADDRESS", bus},
            {"GDK_BACKEND", "wayland"},
            {"QT_QPA_PLATFORM", "wayland"},
            {"MOZ_ENABLE_WAYLAND", "1"},
        };
    } catch (const utils::exception::IException& e) {
        error = "the hidden desktop cannot be started";
        return nullptr;
    }
    return std::make_unique<x::desktop::HiddenDesktop>(std::move(desktop));
}

// xstyle: ignore-next 2 CPP-SINGLE-STATEMENT (Impl is only known in this file)
x::desktop::Session x::desktop::HiddenDesktop::session(void) const
{
    return this->_impl->session;
}

// xstyle: ignore-next 2 CPP-SINGLE-STATEMENT (Impl is only known in this file)
std::map<std::string, std::string> x::desktop::HiddenDesktop::environment(void) const
{
    return this->_impl->environment;
}

bool x::desktop::HiddenDesktop::start(const std::string& program, const std::vector<std::string>& args, std::string& error)
{
    const std::scoped_lock guard(this->_impl->lock);
    std::vector<std::string> words = {program};

    error.clear();
    // Said here: the guard starts whatever it is given
    if (program.find('/') == std::string::npos) {
        const std::optional<std::filesystem::path> found = x::app::find_program(program);
        words[0] = found ? found->string() : "";
    } else if (::access(program.c_str(), X_OK) != 0) {
        words[0].clear();
    }
    if (words[0].empty()) {
        error = "program not found: " + program;
        return false;
    }
    words.insert(words.end(), args.begin(), args.end());
    try {
        this->_impl->programs.push_back(tied_command(this->_impl->folder / "owner", words, this->_impl->environment));
    } catch (const utils::exception::IException& e) {
        error = "cannot start " + program;
        return false;
    }
    return true;
}

std::unique_ptr<x::desktop::IScreen> x::desktop::HiddenDesktop::screen(void)
{
    x::desktop::ScreenOptions options;
    std::string error;

    if (!x::app::find_program("grim")) return nullptr;
    options.session = this->_impl->session;
    options.masks = this->_impl->masks;

    std::unique_ptr<x::desktop::ICamera> camera = x::desktop::create_wlroots_camera(options,
        {{"WAYLAND_DISPLAY", this->_impl->display.string()}}, error);
    if (!camera) return nullptr;
    return x::desktop::create_masked_screen(std::move(camera), options.masks);
}

std::unique_ptr<x::desktop::IInjector> x::desktop::HiddenDesktop::injector(void)
{
    std::string error;

    return x::desktop::create_wayland_injector(this->_impl->display.string(), this->_impl->size, error);
}

std::unique_ptr<x::desktop::IWindows> x::desktop::HiddenDesktop::windows(void)
{
    std::string error;

    // cage and labwc tell their windows to no one this library speaks to
    if (this->_impl->session.compositor != x::desktop::Compositor::Sway) return nullptr;
    return x::desktop::create_windows(x::desktop::WindowsOptions{this->_impl->session, {}}, error);
}

std::size_t x::desktop::HiddenDesktop::memory(void) const
{
    const std::scoped_lock guard(this->_impl->lock);
    std::size_t total = 0;

    for (const x::app::Command& program: this->_impl->programs)
        for (const x::app::ProcessInfo& process: x::app::process_tree(program.pid()))
            total += static_cast<std::size_t>(process.memory);
    return total;
}
