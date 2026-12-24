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
##  @file Exposure.cpp

File Description:
##  Reachability of a host while it shares: LAN, Tailscale, UPnP, relays
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "x/net/exposure/Exposure.hpp"
#include "x/net/platform/resolve.hpp"
#include "x/app/process/Command.hpp"
#include "x/net/exposure/tools.hpp"
#include "x/app/paths/files.hpp"
#include "x/app/system.hpp"
#include <algorithm>
#include <charconv>
#include <mutex>

//----------------------------------------------------------------//
/* DEFINE */
#define X_EXPOSURE_POLL std::chrono::milliseconds(200) // output of the programs running
#define X_EXPOSURE_PROBE std::chrono::seconds(30) // interfaces and tailnet
#define X_CERTIFICATE_RENEW std::chrono::hours(12)
#define X_CERTIFICATE_RETRY std::chrono::minutes(5)
#define X_OUTPUT_LIMIT (64 * 1024) // of a program, the oldest lines dropped

using Steady = std::chrono::steady_clock;

// The modes asked, each one once, in the order they are tried
_nodiscard static std::vector<x::net::Exposing> asked_modes(const x::net::ExposureOptions& wanted)
{
    std::vector<x::net::Exposing> list;

    if (wanted.modes.empty()) return {wanted.mode};
    for (const x::net::Exposing mode: wanted.modes)
        if (std::find(list.begin(), list.end(), mode) == list.end()) list.push_back(mode);
    return list;
}

// The command of the ssh tunnel, nullopt: the host is missing or would be read as an option
_nodiscard static std::optional<x::net::ToolLine> ssh_line(const std::string& host, const std::uint16_t remote, const std::uint16_t port)
{
    if (host.empty() || host.front() == '-' || std::any_of(host.begin(), host.end(), [](const char c) {return static_cast<unsigned char>(c) <= ' ';})) return std::nullopt;
    return x::net::ToolLine{"ssh", {
        "-v", "-N", "-T", // -v: tells when the port is opened, and the name of the host
        "-o", "BatchMode=yes",
        "-o", "ExitOnForwardFailure=yes",
        "-o", "ControlPath=none",
        "-o", "ServerAliveInterval=30",
        "-o", "ServerAliveCountMax=3",
        "-R", "*:" + std::to_string(remote) + ":127.0.0.1:" + std::to_string(port),
        "--", host,
    }};
}

// "host:port" or "[v6]:port" given by the user
_nodiscard static std::optional<x::net::Endpoint> relay_endpoint(const std::string& address)
{
    const std::size_t colon = address.rfind(':');
    std::uint16_t port = 0;

    if (colon == std::string::npos || colon == 0) return std::nullopt;

    const char* last = address.data() + address.size();
    const auto [end, error] = std::from_chars(address.data() + colon + 1, last, port);
    std::string host = address.substr(0, colon);
    const bool bracket = host.size() > 2 && host.front() == '[' && host.back() == ']';

    if (error != std::errc() || end != last || port == 0) return std::nullopt;
    if (bracket) host = host.substr(1, host.size() - 2);
    else if (host.find(':') != std::string::npos) return std::nullopt; // IPv6 without brackets: which port?
    if (host.find_first_of(" \t\r\n/[]@") != std::string::npos) return std::nullopt;

    const std::string url = "https://" + (bracket ? "[" + host + "]" : host) + ":" + std::to_string(port);

    return x::net::Endpoint{"Relay", "Anyone who reaches your relay (it may read the traffic)", url, host, "", port, false};
}

struct x::net::Exposure::Impl: std::enable_shared_from_this<x::net::Exposure::Impl> {
    // A program read without blocking the loop
    struct Job {
        std::optional<x::app::Command> command;
        std::string output;
        Steady::time_point deadline = Steady::time_point::max();

        bool start(const std::string& program, const std::vector<std::string>& args)
        {
            this->stop();
            try {
                this->command.emplace(program, args);
            } catch (const utils::exception::IException&) {
                return false;
            }
            return true;
        };

        // true: just ended, code set
        bool poll(int& code)
        {
            if (!this->command) return false;

            const bool open = this->command->read(this->output);

            if (this->output.size() > X_OUTPUT_LIMIT) this->output.erase(0, this->output.size() - X_OUTPUT_LIMIT);
            if (open && Steady::now() < this->deadline) return false;
            if (open) this->command->kill();
            code = open ? -1 : this->command->wait();
            this->command.reset();
            return true;
        };

        void stop(void)
        {
            this->command.reset(); // killed when alive
            this->output.clear();
            this->deadline = Steady::time_point::max();
        };
    };

    // One of the modes asked, on the thread of the loop
    struct Way {
        x::net::Exposing mode = x::net::Exposing::Lan;
        std::string program; // the one run for it, empty: none
        Job tool;
        std::optional<x::net::Endpoint> relay;
        std::string status;
    };

    x::net::Loop& loop;
    x::net::ExposureOptions options;
    std::vector<std::shared_ptr<Way>> ways; // shared: a callback may restart while one is read
    Job probe; // tailscale status
    Job cert; // tailscale cert
    x::net::platform::NameProbe mdns;
    std::size_t pollTimer = 0;
    std::size_t probeTimer = 0;
    Steady::time_point certificateDue;
    std::string certificateError;
    bool running = false;

    // Read by the getters from other threads
    mutable std::mutex lock;
    x::net::Reachability state; // mode and relay unused: they are in the ways
    std::vector<x::net::ModeState> modes;
    std::string status;
    std::optional<x::net::TailnetCertificate> certificate;
    std::vector<x::net::Endpoint> list;
    std::function<void(void)> changed;
    std::function<void(void)> certified;

    explicit Impl(x::net::Loop& owner): loop{owner} { /* Nothing */ };

    // The public endpoints of a way (those of the network for Lan). Under the lock
    _nodiscard std::vector<x::net::Endpoint> endpoints_of(const Way& way) const
    {
        x::net::Reachability alone = this->state;

        alone.mode = way.mode;
        alone.relay = way.relay;
        if (way.mode != x::net::Exposing::Lan) alone.lan.clear();

        std::vector<x::net::Endpoint> found = x::net::endpoints(alone);

        found.pop_back(); // "This PC"
        return found;
    };

    // What the getters give, rebuilt from the ways
    void publish(void)
    {
        std::function<void(void)> callback;

        {
            const std::lock_guard guard(this->lock);

            this->state.certificateName = this->certificate ? this->certificate->name : "";
            this->modes.clear();
            this->list.clear();
            this->status.clear();
            for (const std::shared_ptr<Way>& way: this->ways) {
                std::vector<x::net::Endpoint> found = this->endpoints_of(*way);
                const bool active = way->mode == x::net::Exposing::Lan || !found.empty();

                if (way->mode != x::net::Exposing::Lan) this->list.insert(this->list.end(), found.begin(), found.end());
                if (!this->status.empty()) this->status += "; ";
                this->status += way->status;
                this->modes.push_back({way->mode, active, way->status, std::move(found)});
            }

            // The network and this computer come after every public address
            x::net::Reachability local = this->state;

            local.mode = x::net::Exposing::Lan;
            for (x::net::Endpoint& entry: x::net::endpoints(local)) this->list.push_back(std::move(entry));
            callback = this->changed;
        }
        if (callback) callback();
    };

    _nodiscard std::shared_ptr<Way> way_of(const x::net::Exposing mode) const
    {
        for (const std::shared_ptr<Way>& way: this->ways)
            if (way->mode == mode) return way;
        return nullptr;
    };

    void say(const x::net::Exposing mode, std::string text)
    {
        if (const std::shared_ptr<Way> way = this->way_of(mode)) way->status = std::move(text);
        this->publish();
    };

    void set_certificate(std::optional<x::net::TailnetCertificate> loaded)
    {
        std::function<void(void)> callback;

        {
            const std::lock_guard guard(this->lock);
            const bool same = loaded.has_value() == this->certificate.has_value()
                && (!loaded || (loaded->name == this->certificate->name && loaded->identity.certificate == this->certificate->identity.certificate));

            if (same) return;
            this->certificate = std::move(loaded);
            callback = this->certified;
        }
        if (callback) callback();
    };

    _nodiscard std::filesystem::path certificate_file(const std::string& name, const char* suffix) const {return this->options.data / "tailscale" / (name + suffix);};

    // The files of `tailscale cert`, when they serve this name for a day at least
    _nodiscard std::optional<x::net::TailnetCertificate> read_certificate(const std::string& name) const
    {
        x::security::Identity identity;

        try {
            identity.certificate = x::app::read_file(this->certificate_file(name, ".crt"), 1024 * 1024).value_or("");
            identity.key = x::app::read_file(this->certificate_file(name, ".key"), 1024 * 1024).value_or("");
        } catch (const utils::exception::IException&) {
            return std::nullopt;
        }
        if (identity.key.empty() || !x::security::certificate_valid_for(identity.certificate, std::chrono::days(1))) return std::nullopt;
        if (!x::security::certificate_covers(identity.certificate, name)) return std::nullopt;
        return x::net::TailnetCertificate{name, std::move(identity)};
    };

    // The name comes from tailscale and becomes a file name
    _nodiscard static bool safe_name(const std::string& name)
    {
        return !name.empty() && name.size() <= 253 && name.front() != '.' && name.front() != '-'
            && std::all_of(name.begin(), name.end(), [](const char c) {return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '.' || c == '-';});
    };

    void fetch_certificate(const std::string& name)
    {
        if (this->cert.command || !safe_name(name) || this->options.data.empty()) return;
        if (Steady::now() < this->certificateDue) return;
        try {
            x::app::make_private_folder(this->options.data / "tailscale");
        } catch (const utils::exception::IException&) {
            return;
        }
        if (!this->cert.start("tailscale", {"cert", "--cert-file", this->certificate_file(name, ".crt").string(), "--key-file", this->certificate_file(name, ".key").string(), name})) return;
        this->cert.deadline = Steady::now() + std::chrono::minutes(2);
    };

    void certificate_done(const int code, const std::string& output)
    {
        const std::string name = this->state.tailnet.dns;
        std::error_code ignored;

        std::filesystem::permissions(this->certificate_file(name, ".key"), std::filesystem::perms::owner_read | std::filesystem::perms::owner_write, ignored);

        std::optional<x::net::TailnetCertificate> loaded = this->read_certificate(name);

        this->certificateError = code == 0 ? "" : x::net::certificate_error(output);
        this->certificateDue = Steady::now() + (code == 0 && loaded ? std::chrono::duration_cast<Steady::duration>(X_CERTIFICATE_RENEW) : std::chrono::duration_cast<Steady::duration>(X_CERTIFICATE_RETRY));
        this->set_certificate(std::move(loaded));
        this->say(x::net::Exposing::Tailscale, x::net::tailnet_status(this->state.tailnet, this->certificate ? this->certificate->name : "", this->certificateError));
    };

    void tailnet_done(const std::string& output)
    {
        x::net::Tailnet tailnet = x::net::parse_tailnet(output);

        // The command gave nothing: the address of the interface still tells the tailnet is there
        if (!tailnet.up) {
            if (const std::optional<x::net::IpAddress> address = x::net::tailscale_address(x::net::interfaces())) {
                tailnet.up = true;
                tailnet.ip = address->text();
            }
        }
        {
            const std::lock_guard guard(this->lock);

            this->state.tailnet = tailnet;
        }
        if (tailnet.up && tailnet.https) {
            if (!this->certificate || this->certificate->name != tailnet.dns) {
                this->set_certificate(this->read_certificate(tailnet.dns));
                if (!this->certificate) this->certificateDue = std::min(this->certificateDue, Steady::now());
            }
            this->fetch_certificate(tailnet.dns);
        } else {
            this->set_certificate(std::nullopt);
        }
        this->say(x::net::Exposing::Tailscale, x::net::tailnet_status(tailnet, this->certificate ? this->certificate->name : "", this->certificateError));
    };

    void probe_tailnet(void)
    {
        if (this->probe.command) return;
        if (!this->probe.start("tailscale", {"status", "--json"})) {
            this->say(x::net::Exposing::Tailscale, "tailscale is not installed (see the README: Exposure)");
            return;
        }
        this->probe.deadline = Steady::now() + std::chrono::seconds(10);
    };

    void look_around(void)
    {
        const std::vector<x::net::Interface> lan = x::net::lan_interfaces(x::net::interfaces());
        std::string name = x::app::host_name();

        name = name.substr(0, name.find('.'));
        {
            const std::lock_guard guard(this->lock);

            this->state.lan = lan;
        }

        // Does <host>.local answer? Asked beside the loop: the resolver may take seconds
        if (!name.empty() && this->mdns.start(name + ".local")) {
            const std::lock_guard guard(this->lock);

            this->state.mdnsName = name + ".local";
        }
        if (this->way_of(x::net::Exposing::Tailscale)) this->probe_tailnet();
        this->publish();
    };

    void read_tool(Way& way)
    {
        if (!way.tool.command) return;

        int code = 0;
        const bool ended = way.tool.poll(code);

        if (!way.relay) {
            const std::uint16_t opened = way.mode == x::net::Exposing::Ssh && this->options.sshPort != 0 ? this->options.sshPort : this->options.port;
            std::optional<x::net::Endpoint> found = x::net::tool_endpoint(way.mode, way.tool.output, opened);

            if (found) {
                way.relay = std::move(found);
                way.status = x::net::tool_status(way.mode, this->options.port);
                this->publish();
            }
        }
        if (!ended) return;

        // upnpc ends once the port is opened, the tunnels live as long as they serve
        if (way.mode == x::net::Exposing::Upnp) {
            const bool failed = !way.relay || way.tool.output.find("failed") != std::string::npos || way.tool.output.find("No IGD") != std::string::npos;
            const std::string tail = way.tool.output.substr(way.tool.output.size() - std::min<std::size_t>(way.tool.output.size(), 160));

            if (!failed) return;
            way.relay.reset();
            way.status = "UPnP failed: " + tail;
            this->publish();
            return;
        }
        way.relay.reset();
        way.status = way.program + " stopped (code " + std::to_string(code) + ")";
        this->publish();
    };

    void tick(void)
    {
        const std::vector<std::shared_ptr<Way>> read = this->ways;
        int code = 0;

        for (const std::shared_ptr<Way>& way: read) this->read_tool(*way);
        if (this->probe.poll(code)) this->tailnet_done(code == 0 ? this->probe.output : "");
        if (this->cert.poll(code)) this->certificate_done(code, this->cert.output);
        if (std::optional<std::vector<std::string>> addresses = this->mdns.poll()) {
            {
                const std::lock_guard guard(this->lock);

                this->state.mdnsAddresses = std::move(*addresses);
            }
            this->publish();
        }
    };

    void stop(void)
    {
        if (!this->running) return;
        this->running = false;
        this->loop.cancel(this->pollTimer);
        this->loop.cancel(this->probeTimer);
        for (const std::shared_ptr<Way>& way: this->ways) way->tool.stop();
        this->probe.stop();
        this->cert.stop();
        this->mdns.stop();

        // The mapping stays on the router otherwise
        if (const std::shared_ptr<Way> upnp = this->way_of(x::net::Exposing::Upnp); upnp && upnp->relay) {
            const std::string port = std::to_string(this->options.port);

            for (const char* protocol: {"TCP", "UDP"}) (void)x::app::run_command("upnpc", {"-d", port, protocol}, {.timeout = std::chrono::seconds(5)});
        }
        this->ways.clear();
        this->set_certificate(std::nullopt);
        {
            const std::lock_guard guard(this->lock);

            this->state = {};
            this->modes.clear();
            this->list.clear();
            this->status.clear();
        }
    };

    // The status of a mode as it starts, its program run when it needs one
    void open(Way& way)
    {
        const std::string number = std::to_string(this->options.port);
        std::optional<x::net::ToolLine> line;

        switch (way.mode) {
            case x::net::Exposing::Lan:
                way.status = std::string(this->ways.size() == 1 ? "LAN only" : "LAN") + ": devices on the same network can connect";
                return;
            case x::net::Exposing::Manual:
                way.status = this->options.publicHost.empty() ? "Manual: set the public address in the settings (LAN works meanwhile)"
                    : "Manual: reachable on " + this->options.publicHost + " if port " + number + " is forwarded to this PC";
                return;
            case x::net::Exposing::Tailscale:
                way.status = "Tailscale: asking tailscale...";
                return;
            case x::net::Exposing::Relay:
                way.relay = relay_endpoint(this->options.relay);
                way.status = way.relay ? "Relay: reachable on " + this->options.relay + " if the relay leads to port " + number + " of this PC"
                    : "Relay: set its address (host:port) in the settings";
                return;
            case x::net::Exposing::Ssh:
                line = ssh_line(this->options.sshHost, this->options.sshPort != 0 ? this->options.sshPort : this->options.port, this->options.port);
                if (!line) way.status = "SSH: set the host of the tunnel (user@host) in the settings";
                break;
            default:
                line = x::net::tool_line(way.mode, this->options.port, this->options.app);
                break;
        }
        if (!line) return;
        way.program = line->program;
        way.status = way.tool.start(line->program, line->args) ? "Starting " + line->program + "..." : line->program + " is not installed (see the README: Exposure)";
    };

    void start(const x::net::ExposureOptions& wanted)
    {
        const std::weak_ptr<Impl> weak = this->weak_from_this();

        this->stop();
        this->options = wanted;
        this->running = true;
        this->certificateDue = Steady::now();
        this->certificateError.clear();
        for (const x::net::Exposing mode: asked_modes(wanted)) {
            this->ways.push_back(std::make_shared<Way>());
            this->ways.back()->mode = mode;
        }
        {
            const std::lock_guard guard(this->lock);

            this->state.port = wanted.port;
            this->state.publicHost = wanted.publicHost;
            for (const std::shared_ptr<Way>& way: this->ways) this->modes.push_back({way->mode, false, "", {}}); // refusalOf() before the first publish
        }
        this->pollTimer = this->loop.every(X_EXPOSURE_POLL, [weak] {
            if (const std::shared_ptr<Impl> self = weak.lock()) self->tick();
        });
        this->probeTimer = this->loop.every(X_EXPOSURE_PROBE, [weak] {
            if (const std::shared_ptr<Impl> self = weak.lock()) self->look_around();
        });
        for (const std::shared_ptr<Way>& way: this->ways) this->open(*way);
        this->look_around();
    };
};

void x::net::Exposure::start(const x::net::ExposureOptions& options)
{
    this->_impl->loop.invoke([&] {this->_impl->start(options);});
}

void x::net::Exposure::stop(void)
{
    this->_impl->loop.invoke([this] {this->_impl->stop();});
}

_nodiscard std::vector<x::net::Endpoint> x::net::Exposure::endpoints(void) const
{
    const std::lock_guard guard(this->_impl->lock);

    return this->_impl->list;
}

_nodiscard std::string x::net::Exposure::status(void) const
{
    const std::lock_guard guard(this->_impl->lock);

    return this->_impl->status;
}

_nodiscard std::vector<x::net::ModeState> x::net::Exposure::states(void) const
{
    const std::lock_guard guard(this->_impl->lock);

    return this->_impl->modes;
}

_nodiscard x::net::Tailnet x::net::Exposure::tailnet(void) const
{
    const std::lock_guard guard(this->_impl->lock);

    return this->_impl->state.tailnet;
}

_nodiscard std::optional<x::net::TailnetCertificate> x::net::Exposure::certificate(void) const
{
    const std::lock_guard guard(this->_impl->lock);

    return this->_impl->certificate;
}

_nodiscard std::string x::net::Exposure::refusalOf(const x::net::IpAddress& peer) const
{
    const std::lock_guard guard(this->_impl->lock);

    std::string refused;

    // Allowed as soon as one of the asked modes takes it, else the reason of the first one
    for (const x::net::ModeState& way: this->_impl->modes) {
        std::string reason = x::net::refusal(way.mode, peer);

        if (reason.empty()) return "";
        if (refused.empty()) refused = std::move(reason);
    }
    return this->_impl->modes.empty() ? x::net::refusal(x::net::Exposing::Lan, peer) : refused;
}

void x::net::Exposure::onChanged(std::function<void(void)> callback)
{
    const std::lock_guard guard(this->_impl->lock);

    this->_impl->changed = std::move(callback);
}

void x::net::Exposure::onCertificate(std::function<void(void)> callback)
{
    const std::lock_guard guard(this->_impl->lock);

    this->_impl->certified = std::move(callback);
}

x::net::Exposure::Exposure(x::net::Loop& loop)
: _impl{std::make_shared<Impl>(loop)}
{
    /* Nothing */
}

x::net::Exposure::~Exposure()
{
    try {
        this->onChanged(nullptr);
        this->onCertificate(nullptr);
        this->stop();
    } catch (...) {}
}
