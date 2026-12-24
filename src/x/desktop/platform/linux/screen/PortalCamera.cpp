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
##  @file PortalCamera.cpp

File Description:
##  Pictures through xdg-desktop-portal: ScreenCast and PipeWire, or Screenshot
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/desktop/platform/linux/screen/backends.hpp"
#include "x/desktop/platform/linux/portal.hpp"
#ifdef X_DESKTOP_PIPEWIRE
    #include "x/desktop/platform/linux/screen/pipewire.hpp"
#endif
#include <filesystem>
#include <algorithm>
#include <charconv>
#include <unistd.h>
#include <fstream>
#include <cmath>

//----------------------------------------------------------------//
/* DEFINE */
#define SCREENCAST "org.freedesktop.portal.ScreenCast"
#define SCREENSHOT "org.freedesktop.portal.Screenshot"
#define USER_WAIT std::chrono::seconds(120) // to answer the "share your screen" dialog
#define PORTAL_WAIT std::chrono::seconds(10)
#define SOURCE_MONITOR 1
#define CURSOR_HIDDEN 1
#define PERSIST_UNTIL_REVOKED 2
#define SHOT_LIMIT (static_cast<std::uintmax_t>(512) * 1024 * 1024) // bytes of a screenshot file

//----------------------------------------------------------------//
/* STRUCT */

struct CastSource {
    std::uint32_t node = 0;
    x::desktop::Rect frame; // desktop pixels, width 0: not told
};

//----------------------------------------------------------------//
/* CLASS */

class PortalCamera final: public x::desktop::ICamera {
    private:
        std::unique_ptr<x::desktop::SessionBus> _bus;
        std::string _token;
        std::function<void(std::string_view)> _keepToken;
        x::desktop::Compositor _compositor;
        x::desktop::WindowFrames _frames;
        std::vector<CastSource> _sources;
        std::string _session; // object path of the ScreenCast session, "": none
        bool _refused = false; // by the user: not asked again
        #ifdef X_DESKTOP_PIPEWIRE
            std::unique_ptr<x::desktop::CastStreams> _streams;
        #endif

        // ---------- Pre-Function -------- //
        _nodiscard std::optional<bool> cast_(std::string& error); // nullopt: no ScreenCast here, false: error says why
        _nodiscard std::optional<x::desktop::Image> fromStreams_(const x::desktop::Rect& area, std::string& error);
        _nodiscard std::optional<x::desktop::Image> shot_(std::string& error); // every monitor, one picture
        void close_(void);

    public:
        // ---------- Pre-Function -------- //
        _nodiscard std::vector<x::desktop::Monitor> monitors(void) override;
        _nodiscard std::optional<x::desktop::Image> capture(const x::desktop::Rect& area, std::string& error) override;

        // ------------ Function ---------- //
        _nodiscard std::optional<x::desktop::Rect> frameOf(const std::uint64_t id, std::string& error) override {return this->_frames.of(id, error);};
        _nodiscard std::string name(void) const override                                                        {return "portal";};

        // ---------- Constructor --------- //
        PortalCamera(std::unique_ptr<x::desktop::SessionBus> bus, const x::desktop::ScreenOptions& options):
            _bus{std::move(bus)}, _token{options.token}, _keepToken{options.keepToken}, _compositor{options.session.compositor},
            _frames{{options.session, options.shell}} { /* Nothing */ };

        // ----------- Destructor --------- //
        ~PortalCamera() override {this->close_();};
};

//----------------------------------------------------------------//
/* TOOLS */

// The path of a file:// URI, percent-decoded
_cold static std::string path_of_uri(const std::string& uri)
{
    std::string path;

    if (!uri.starts_with("file://")) return path;
    for (std::size_t i = 7; i < uri.size(); i++) {
        unsigned int byte = 0;
        if (uri[i] == '%' && i + 2 < uri.size() && std::from_chars(uri.data() + i + 1, uri.data() + i + 3, byte, 16).ptr == uri.data() + i + 3) {
            path.push_back(static_cast<char>(byte));
            i += 2;
        } else path.push_back(uri[i]);
    }
    return path;
}

// "position" and "size" of a stream: two integers
_nodiscard static std::pair<int, int> pair_of(const x::desktop::BusValue& properties, const std::string& key)
{
    const x::desktop::BusValue* value = x::desktop::bus_option(properties, key);

    if (value == nullptr || value->items.size() != 2) return {0, 0};
    return {static_cast<int>(value->items[0].number), static_cast<int>(value->items[1].number)};
}

//----------------------------------------------------------------//
/* FUNCTION */

// GetCurrentState: serial, monitors ((connector, vendor, product, serial), modes, properties), logical monitors
// (x, y, scale, transform, primary, monitors, properties), properties
std::vector<x::desktop::Monitor> x::desktop::mutter_monitors(const std::vector<x::desktop::BusValue>& state)
{
    std::vector<x::desktop::Monitor> monitors;

    if (state.size() < 4) return monitors;

    // 1: logical pixels, the monitors are divided by their scale
    bool logical = true;
    for (const x::desktop::BusValue& entry: state[3].items)
        if (entry.items.size() == 2 && entry.items[0].text == "layout-mode" && !entry.items[1].items.empty())
            logical = entry.items[1].items.front().number != 2;

    for (const x::desktop::BusValue& placed: state[2].items) {
        if (placed.items.size() < 6 || placed.items[5].items.empty() || placed.items[5].items[0].items.empty()) continue;

        const std::string& connector = placed.items[5].items[0].items[0].text;
        const double scale = placed.items[2].real > 0 ? placed.items[2].real : 1.0;
        int width = 0;
        int height = 0;
        for (const x::desktop::BusValue& monitor: state[1].items) {
            if (monitor.items.size() < 2 || monitor.items[0].items.empty() || monitor.items[0].items[0].text != connector) continue;
            // (id, width, height, refresh, preferred scale, scales, properties)
            for (const x::desktop::BusValue& mode: monitor.items[1].items) {
                if (mode.items.size() < 7) continue;
                const x::desktop::BusValue* current = x::desktop::bus_option(mode.items[6], "is-current");
                if (current == nullptr || current->number == 0) continue;
                width = static_cast<int>(mode.items[1].number);
                height = static_cast<int>(mode.items[2].number);
            }
        }
        if (width <= 0 || height <= 0) continue;
        if (placed.items[3].number % 2 != 0) std::swap(width, height); // turned a quarter
        if (logical) {
            width = static_cast<int>(std::lround(width / scale));
            height = static_cast<int>(std::lround(height / scale));
        }
        monitors.push_back({connector, {static_cast<int>(placed.items[0].number), static_cast<int>(placed.items[1].number), width, height},
            scale, placed.items[4].number != 0});
    }
    return monitors;
}

void PortalCamera::close_(void)
{
    std::string error;

    #ifdef X_DESKTOP_PIPEWIRE
        this->_streams.reset();
    #endif
    this->_sources.clear();
    if (this->_session.empty()) return;
    (void)this->_bus->call({PORTAL_SERVICE, this->_session, "org.freedesktop.portal.Session", "Close"}, {}, error);
    this->_session.clear();
}

std::optional<bool> PortalCamera::cast_(std::string& error)
{
    #ifdef X_DESKTOP_PIPEWIRE
        if (this->_streams && !this->_streams->failed()) return true;
        this->close_();
        if (this->_refused) {
            error = "the screen sharing was refused by the user";
            return false;
        }

        const std::uint32_t version = x::desktop::portal_version(*this->_bus, SCREENCAST);
        if (version == 0) return std::nullopt;

        const std::optional<x::desktop::BusValue> created = x::desktop::portal_request(*this->_bus, SCREENCAST, "CreateSession", {},
            {{"session_handle_token", x::desktop::portal_token()}}, PORTAL_WAIT, error);
        if (!created) return false;

        const x::desktop::BusValue* handle = x::desktop::bus_option(*created, "session_handle");
        if (handle == nullptr || handle->text.empty()) {
            error = "the portal gave no ScreenCast session";
            return false;
        }
        this->_session = handle->text;

        x::desktop::BusOptions sources = {{"types", std::uint32_t{SOURCE_MONITOR}}, {"multiple", true}, {"cursor_mode", std::uint32_t{CURSOR_HIDDEN}}};
        if (version >= 4) {
            sources.emplace_back("persist_mode", std::uint32_t{PERSIST_UNTIL_REVOKED});
            if (!this->_token.empty()) sources.emplace_back("restore_token", this->_token);
        }
        if (!x::desktop::portal_request(*this->_bus, SCREENCAST, "SelectSources", {x::desktop::BusPath{this->_session}}, sources, PORTAL_WAIT, error)) return false;

        const std::optional<x::desktop::BusValue> started = x::desktop::portal_request(*this->_bus, SCREENCAST, "Start",
            {x::desktop::BusPath{this->_session}, std::string()}, {}, USER_WAIT, error);
        if (!started) {
            this->_refused = error.find("cancelled") != std::string::npos;
            this->close_();
            return false;
        }

        if (const x::desktop::BusValue* token = x::desktop::bus_option(*started, "restore_token"); token != nullptr && !token->text.empty()) {
            this->_token = token->text;
            if (this->_keepToken) this->_keepToken(this->_token);
        }

        std::vector<std::uint32_t> nodes;
        if (const x::desktop::BusValue* streams = x::desktop::bus_option(*started, "streams")) {
            for (const x::desktop::BusValue& stream: streams->items) {
                if (stream.items.size() < 2) continue;
                const std::pair<int, int> position = pair_of(stream.items[1], "position");
                const std::pair<int, int> size = pair_of(stream.items[1], "size");
                this->_sources.push_back({static_cast<std::uint32_t>(stream.items[0].number), {position.first, position.second, size.first, size.second}});
                nodes.push_back(this->_sources.back().node);
            }
        }

        const std::optional<std::vector<x::desktop::BusValue>> remote = this->_bus->call({PORTAL_SERVICE, PORTAL_PATH, SCREENCAST, "OpenPipeWireRemote"},
            {x::desktop::BusPath{this->_session}, x::desktop::BusOptions{}}, error);
        if (!remote || remote->empty()) {
            this->close_();
            return false;
        }

        std::unique_ptr<x::desktop::CastStreams> streams = std::make_unique<x::desktop::CastStreams>(static_cast<int>(remote->front().number), nodes, error);
        if (!streams->isOpen()) {
            this->close_();
            return false;
        }
        this->_streams = std::move(streams);
        return true;
    #else
        (void)error;
        return std::nullopt;
    #endif
}

std::optional<x::desktop::Image> PortalCamera::fromStreams_(const x::desktop::Rect& area, std::string& error)
{
    x::desktop::Image canvas = x::desktop::black_image(area.width, area.height);
    bool seen = false;

    #ifdef X_DESKTOP_PIPEWIRE
        for (std::size_t i = 0; i < this->_sources.size(); i++) {
            x::desktop::Rect frame = this->_sources[i].frame;
            // A monitor outside of the area is not waited for
            if (frame.width > 0 && x::desktop::intersection(frame, area).width <= 0) continue;

            const std::optional<x::desktop::Image> picture = this->_streams->frame(i, error);
            if (!picture) return std::nullopt;
            if (frame.width <= 0) frame = {frame.x, frame.y, picture->width, picture->height};
            if (x::desktop::intersection(frame, area).width <= 0) continue;
            x::desktop::paste_image(canvas, *picture, {frame.x - area.x, frame.y - area.y, frame.width, frame.height});
            seen = true;
        }
    #endif
    if (!seen) {
        error = "the area is on no shared monitor";
        return std::nullopt;
    }
    return canvas;
}

std::optional<x::desktop::Image> PortalCamera::shot_(std::string& error)
{
    const std::optional<x::desktop::BusValue> results = x::desktop::portal_request(*this->_bus, SCREENSHOT, "Screenshot", {std::string()},
        {{"interactive", false}}, PORTAL_WAIT, error);

    if (!results) return std::nullopt;

    const x::desktop::BusValue* uri = x::desktop::bus_option(*results, "uri");
    const std::string path = uri != nullptr ? path_of_uri(uri->text) : "";
    if (path.empty()) {
        error = "the portal gave no screenshot";
        return std::nullopt;
    }

    std::error_code failure;
    std::optional<x::desktop::Image> image;
    if (std::filesystem::file_size(path, failure) <= SHOT_LIMIT && !failure) {
        std::ifstream file(path, std::ios::binary);
        const std::string bytes((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
        image = x::desktop::read_png(bytes);
    }
    // It holds the whole screen, without the masks: not left behind
    (void)std::filesystem::remove(path, failure);
    if (!image) error = "the screenshot of the portal cannot be read";
    return image;
}

std::vector<x::desktop::Monitor> PortalCamera::monitors(void)
{
    std::vector<x::desktop::Monitor> monitors;
    std::string error;

    if (this->_compositor == x::desktop::Compositor::Gnome) {
        const std::optional<std::vector<x::desktop::BusValue>> state = this->_bus->call(
            {"org.gnome.Mutter.DisplayConfig", "/org/gnome/Mutter/DisplayConfig", "org.gnome.Mutter.DisplayConfig", "GetCurrentState"}, {}, error);
        if (state) monitors = x::desktop::mutter_monitors(*state);
        if (!monitors.empty()) return monitors;
    }

    const std::optional<bool> cast = this->cast_(error);
    if (cast == std::optional<bool>(true)) {
        for (const CastSource& source: this->_sources)
            if (source.frame.width > 0)
                monitors.push_back({std::to_string(source.node), source.frame, 1.0, monitors.empty()});
    } else if (!cast) {
        if (const std::optional<x::desktop::Image> image = this->shot_(error))
            monitors.push_back({"screen", {0, 0, image->width, image->height}, 1.0, true});
    }
    return monitors;
}

std::optional<x::desktop::Image> PortalCamera::capture(const x::desktop::Rect& area, std::string& error)
{
    const std::optional<bool> cast = this->cast_(error);

    if (cast) return *cast ? this->fromStreams_(area, error) : std::nullopt;

    // One picture of every monitor, in the pixels of the panels: put back on the desktop ones
    x::desktop::Rect desktop;
    if (this->_compositor == x::desktop::Compositor::Gnome) desktop = x::desktop::bounds(this->monitors());

    const std::optional<x::desktop::Image> image = this->shot_(error);
    if (!image) return std::nullopt;
    if (desktop.width <= 0) desktop = {0, 0, image->width, image->height};

    x::desktop::Image canvas = x::desktop::black_image(area.width, area.height);
    x::desktop::paste_image(canvas, *image, {desktop.x - area.x, desktop.y - area.y, desktop.width, desktop.height});
    return canvas;
}

std::unique_ptr<x::desktop::ICamera> x::desktop::create_portal_camera(const x::desktop::ScreenOptions& options, std::string& error)
{
    std::unique_ptr<x::desktop::SessionBus> bus = x::desktop::connect_session_bus(error);

    if (!bus) return nullptr;

    const std::uint32_t screenshot = x::desktop::portal_version(*bus, SCREENSHOT);
    #ifdef X_DESKTOP_PIPEWIRE
        const std::uint32_t cast = x::desktop::portal_version(*bus, SCREENCAST);
    #else
        const std::uint32_t cast = 0;
    #endif
    if (screenshot == 0 && cast == 0) {
        error = "no screen portal (xdg-desktop-portal)";
        return nullptr;
    }
    return std::make_unique<PortalCamera>(std::move(bus), options);
}
