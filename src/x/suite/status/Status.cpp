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
##  @file Status.cpp

File Description:
##  Status of the applications: version, running, service
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/suite/status/version.hpp"
#include "x/suite/platform/probe.hpp"
#include "x/app/process/Command.hpp"
#include "x/suite/status/Status.hpp"
#include "x/app/doctor/Doctor.hpp"
#include <algorithm>
#include <format>

static constexpr std::size_t OUTPUT_LIMIT = 64 * 1024;

// The line naming the program first: a warning printed before it may carry another version
static std::optional<std::string> version_of(const std::string& program, const std::string& output)
{
    const std::size_t line = output.starts_with(program + " ") ? 0 : output.find("\n" + program + " ");

    if (line != std::string::npos) {
        const std::optional<std::string> version = x::suite::find_version(std::string_view(output).substr(line));
        if (version.has_value()) return version;
    }
    return x::suite::find_version(output);
}

static std::string_view name_of(const x::suite::ServiceState state)
{
    switch (state) {
        case x::suite::ServiceState::Active:  return "active";
        case x::suite::ServiceState::Stopped: return "stopped";
        case x::suite::ServiceState::Failed:  return "failed";
        default:                              return "none";
    }
}

x::suite::Status x::suite::read_status(const x::suite::Manifest& manifest, const x::suite::StatusOptions& options)
{
    x::suite::Status status{manifest.name, std::nullopt, false, x::suite::ServiceState::None};

    if (!manifest.process.empty()) status.running = x::suite::platform::process_running(manifest.process);
    if (!manifest.service.empty()) status.service = x::suite::platform::service_state(manifest.service, options.systemctl);
    if (manifest.program.empty()) return status;

    const std::optional<std::filesystem::path> program = x::app::find_program(manifest.program);
    if (!program.has_value()) return status;

    const x::app::CommandResult answer = x::app::run_command(program->string(), {"--version"}, {.timeout = options.timeout, .limit = OUTPUT_LIMIT});
    if (answer.code == 0) status.version = version_of(manifest.program, answer.output);
    return status;
}

std::string x::suite::status_text(const std::vector<x::suite::Status>& statuses)
{
    std::string text;
    std::size_t names = 0;
    std::size_t versions = 1; // "-"

    for (const x::suite::Status& s: statuses) {
        names = std::max(names, s.name.size());
        if (s.version.has_value()) versions = std::max(versions, s.version->size());
    }
    for (const x::suite::Status& s: statuses) {
        text += std::format("{:<{}}  {:<{}}  {:<11}", s.name, names, s.version.value_or("-"), versions, s.running ? "running" : "not running");
        if (s.service != x::suite::ServiceState::None) text += std::format("  service {}", name_of(s.service));
        text += '\n';
    }
    return text;
}

x::app::Value x::suite::status_json(const std::vector<x::suite::Status>& statuses)
{
    x::app::Value apps = x::app::Value::array();

    for (const x::suite::Status& s: statuses) {
        x::app::Value app = {{"name", s.name}, {"version", nullptr}, {"running", s.running}, {"service", name_of(s.service)}};
        if (s.version.has_value()) app["version"] = *s.version;
        apps.push_back(std::move(app));
    }
    return {{"apps", apps}};
}
