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
##  @file WlrootsCamera.cpp

File Description:
##  Pictures of a wlroots compositor: grim, the monitors of its IPC
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/desktop/platform/linux/screen/backends.hpp"
#include "x/desktop/platform/linux/window/json.hpp"
#include "x/desktop/platform/linux/socket.hpp"
#include "x/app/process/Command.hpp"
#include <nlohmann/json.hpp>
#include <cstring>
#include <format>
#include <cmath>

//----------------------------------------------------------------//
/* DEFINE */

/* i3 IPC */
#define IPC_MAGIC "i3-ipc"
#define IPC_HEADER 14 // magic, length, type
#define IPC_GET_OUTPUTS 3

#define PPM_HEADER 64 // bytes before the pixels, at most
#define FULL_LIMIT (static_cast<std::size_t>(256) * 1024 * 1024) // of a picture of every output

//----------------------------------------------------------------//
/* CLASS */

class WlrootsCamera final: public x::desktop::ICamera {
    private:
        x::desktop::Session _session;
        std::map<std::string, std::string> _environment;
        x::desktop::WindowFrames _frames;

        // ---------- Pre-Function -------- //
        _nodiscard std::optional<x::desktop::Image> grim_(const std::vector<std::string>& area, const std::size_t limit, std::string& error) const;

    public:
        // ---------- Pre-Function -------- //
        _nodiscard std::vector<x::desktop::Monitor> monitors(void) override;
        _nodiscard std::optional<x::desktop::Image> capture(const x::desktop::Rect& area, std::string& error) override;

        // ------------ Function ---------- //
        _nodiscard std::optional<x::desktop::Rect> frameOf(const std::uint64_t id, std::string& error) override {return this->_frames.of(id, error);};
        _nodiscard std::string name(void) const override                                                        {return "wlroots";};

        // ---------- Constructor --------- //
        WlrootsCamera(const x::desktop::ScreenOptions& options, const std::map<std::string, std::string>& environment):
            _session{options.session}, _environment{environment}, _frames{{options.session, options.shell}} { /* Nothing */ };
};

//----------------------------------------------------------------//
/* TOOLS */

_cold static std::optional<std::string> sway_outputs(const std::string& socket)
{
    x::desktop::UnixStream stream(socket);
    const std::uint32_t none = 0;
    const std::uint32_t type = IPC_GET_OUTPUTS;
    std::uint32_t length = 0;
    std::string request = IPC_MAGIC;

    if (!stream.isConnected()) return std::nullopt;
    request.append(reinterpret_cast<const char*>(&none), sizeof(none));
    request.append(reinterpret_cast<const char*>(&type), sizeof(type));
    if (!stream.send(request)) return std::nullopt;

    const std::optional<std::string> header = stream.read(IPC_HEADER);
    if (!header || !header->starts_with(IPC_MAGIC)) return std::nullopt;
    std::memcpy(&length, header->data() + std::strlen(IPC_MAGIC), sizeof(length));
    return stream.read(length);
}

_nodiscard static double scale_of(const x::app::Value& object)
{
    auto it = object.find("scale");

    return it != object.end() && it->is_number() && it->get<double>() > 0 ? it->get<double>() : 1.0;
}

//----------------------------------------------------------------//
/* FUNCTION */

std::vector<x::desktop::Monitor> x::desktop::sway_monitors(std::string_view json)
{
    const x::app::Value outputs = x::app::Value::parse(json, nullptr, false);
    std::vector<x::desktop::Monitor> monitors;

    if (!outputs.is_array()) return monitors;
    for (const x::app::Value& output: outputs) {
        if (!output.is_object() || !output.contains("rect") || !output["rect"].is_object()) continue;
        if (output.contains("active") && output["active"] == false) continue;
        const x::app::Value& rect = output["rect"];
        const x::desktop::Rect frame = {static_cast<int>(x::desktop::number_of(rect, "x")), static_cast<int>(x::desktop::number_of(rect, "y")),
            static_cast<int>(x::desktop::number_of(rect, "width")), static_cast<int>(x::desktop::number_of(rect, "height"))};
        monitors.push_back({x::desktop::text_of(output, "name"), frame, scale_of(output), output.contains("primary") && output["primary"] == true});
    }
    return monitors;
}

std::vector<x::desktop::Monitor> x::desktop::hyprland_monitors(std::string_view json)
{
    const x::app::Value outputs = x::app::Value::parse(json, nullptr, false);
    std::vector<x::desktop::Monitor> monitors;

    if (!outputs.is_array()) return monitors;
    for (const x::app::Value& output: outputs) {
        if (!output.is_object() || (output.contains("disabled") && output["disabled"] == true)) continue;
        // width and height are those of the panel: before the scale and the rotation
        const double scale = scale_of(output);
        int width = static_cast<int>(std::lround(static_cast<double>(x::desktop::number_of(output, "width")) / scale));
        int height = static_cast<int>(std::lround(static_cast<double>(x::desktop::number_of(output, "height")) / scale));
        if (x::desktop::number_of(output, "transform") % 2 != 0) std::swap(width, height);
        monitors.push_back({x::desktop::text_of(output, "name"),
            {static_cast<int>(x::desktop::number_of(output, "x")), static_cast<int>(x::desktop::number_of(output, "y")), width, height},
            scale, output.contains("focused") && output["focused"] == true});
    }
    return monitors;
}

std::optional<x::desktop::Image> WlrootsCamera::grim_(const std::vector<std::string>& area, const std::size_t limit, std::string& error) const
{
    // -s 1: one pixel of the picture is one of the desktop, whatever the scale of the output
    std::vector<std::string> args = {"-s", "1", "-t", "ppm"};
    x::app::CommandOptions options;

    args.insert(args.end(), area.begin(), area.end());
    args.emplace_back("-");
    options.limit = limit;
    options.errors = x::app::ErrorOutput::Dropped;
    options.environment = this->_environment;

    const x::app::CommandResult result = x::app::run_command("grim", args, options);
    if (result.code != 0 || result.truncated) {
        error = result.code == -1 ? "grim is not installed or did not answer" : "grim took no picture";
        return std::nullopt;
    }

    std::optional<x::desktop::Image> image = x::desktop::read_ppm(result.output);
    if (!image) error = "grim gave no picture";
    return image;
}

std::vector<x::desktop::Monitor> WlrootsCamera::monitors(void)
{
    std::vector<x::desktop::Monitor> monitors;

    if (this->_session.compositor == x::desktop::Compositor::Sway) {
        if (const std::optional<std::string> answer = sway_outputs(this->_session.socket)) monitors = x::desktop::sway_monitors(*answer);
    } else if (this->_session.compositor == x::desktop::Compositor::Hyprland) {
        x::desktop::UnixStream stream(this->_session.socket);
        if (stream.isConnected() && stream.send("j/monitors"))
            if (const std::optional<std::string> answer = stream.readAll()) monitors = x::desktop::hyprland_monitors(*answer);
    }
    if (!monitors.empty()) return monitors;

    // A compositor without IPC: one picture of everything gives the size
    std::string error;
    if (const std::optional<x::desktop::Image> full = this->grim_({}, FULL_LIMIT, error))
        monitors.push_back({"screen", {0, 0, full->width, full->height}, 1.0, true});
    return monitors;
}

std::optional<x::desktop::Image> WlrootsCamera::capture(const x::desktop::Rect& area, std::string& error)
{
    const std::size_t limit = static_cast<std::size_t>(area.width) * area.height * 3 + PPM_HEADER;

    return this->grim_({"-g", std::format("{},{} {}x{}", area.x, area.y, area.width, area.height)}, limit, error);
}

std::unique_ptr<x::desktop::ICamera> x::desktop::create_wlroots_camera(const x::desktop::ScreenOptions& options,
    const std::map<std::string, std::string>& environment, std::string& error)
{
    (void)error; // grim is looked for at each picture
    return std::make_unique<WlrootsCamera>(options, environment);
}
