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
#include "x/app/process/Command.hpp"
#include "x/net/exposure/tools.hpp"
#include "x/app/paths/files.hpp"
#include "x/app/system.hpp"
#include <algorithm>
#include <mutex>

//----------------------------------------------------------------//
/* DEFINE */
#define X_EXPOSURE_POLL std::chrono::milliseconds(200) // output of the programs running
#define X_EXPOSURE_PROBE std::chrono::seconds(30) // interfaces and tailnet
#define X_CERTIFICATE_RENEW std::chrono::hours(12)
#define X_CERTIFICATE_RETRY std::chrono::minutes(5)
#define X_OUTPUT_LIMIT (64 * 1024) // of a program, the oldest lines dropped

using Steady = std::chrono::steady_clock;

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

    x::net::Loop& loop;
    x::net::ExposureOptions options;
    Job tool;
    Job probe; // tailscale status
    Job cert; // tailscale cert
    Job mdns; // getent
    std::size_t pollTimer = 0;
    std::size_t probeTimer = 0;
    Steady::time_point certificateDue;
    std::string certificateError;
    bool running = false;

    // Read by the getters from other threads
    mutable std::mutex lock;
    x::net::Reachability state;
    std::string status;
    std::optional<x::net::TailnetCertificate> certificate;
    std::vector<x::net::Endpoint> list;
    std::function<void(void)> changed;
    std::function<void(void)> certified;

    explicit Impl(x::net::Loop& owner): loop{owner} { /* Nothing */ };

    void publish(std::string text)
    {
        std::function<void(void)> callback;

        {
            const std::lock_guard guard(this->lock);

            this->state.certificateName = this->certificate ? this->certificate->name : "";
            this->list = x::net::endpoints(this->state);
            this->status = std::move(text);
            callback = this->changed;
        }
        if (callback) callback();
    };

    _nodiscard std::string current(void) const
    {
        const std::lock_guard guard(this->lock);

        return this->status;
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
        this->publish(x::net::tailnet_status(this->state.tailnet, this->certificate ? this->certificate->name : "", this->certificateError));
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
        this->publish(x::net::tailnet_status(tailnet, this->certificate ? this->certificate->name : "", this->certificateError));
    };

    void probe_tailnet(void)
    {
        if (this->probe.command) return;
        if (!this->probe.start("tailscale", {"status", "--json"})) {
            this->publish("tailscale is not installed (see the README: Exposure)");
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
        if (!name.empty() && !this->mdns.command && this->mdns.start("getent", {"ahostsv4", name + ".local"})) {
            this->mdns.deadline = Steady::now() + std::chrono::seconds(8);
            const std::lock_guard guard(this->lock);

            this->state.mdnsName = name + ".local";
        }
        if (this->options.mode == x::net::Exposing::Tailscale) this->probe_tailnet();
        this->publish(this->current());
    };

    void mdns_done(const int code, const std::string& output)
    {
        std::vector<std::string> addresses;
        std::size_t start = 0;

        while (code == 0 && start < output.size()) {
            const std::size_t end = output.find('\n', start);
            const std::string line = output.substr(start, end == std::string::npos ? std::string::npos : end - start);

            addresses.push_back(line.substr(0, line.find_first_of(" \t")));
            if (end == std::string::npos) break;
            start = end + 1;
        }
        {
            const std::lock_guard guard(this->lock);

            this->state.mdnsAddresses = std::move(addresses);
        }
        this->publish(this->current());
    };

    _nodiscard std::string tool_name(void) const
    {
        const std::optional<x::net::ToolLine> line = x::net::tool_line(this->options.mode, this->options.port, this->options.app);

        return line ? line->program : "";
    };

    void read_tool(void)
    {
        if (!this->tool.command) return;

        int code = 0;
        const bool ended = this->tool.poll(code);

        if (!this->state.relay) {
            std::optional<x::net::Endpoint> found = x::net::tool_endpoint(this->options.mode, this->tool.output, this->options.port);

            if (found) {
                {
                    const std::lock_guard guard(this->lock);

                    this->state.relay = std::move(found);
                }
                this->publish(x::net::tool_status(this->options.mode, this->options.port));
            }
        }
        if (!ended) return;

        // upnpc ends once the port is opened, the tunnels live as long as they serve
        if (this->options.mode == x::net::Exposing::Upnp) {
            const bool failed = !this->state.relay || this->tool.output.find("failed") != std::string::npos || this->tool.output.find("No IGD") != std::string::npos;
            const std::string tail = this->tool.output.substr(this->tool.output.size() - std::min<std::size_t>(this->tool.output.size(), 160));

            if (!failed) return;
            {
                const std::lock_guard guard(this->lock);

                this->state.relay.reset();
            }
            this->publish("UPnP failed: " + tail);
            return;
        }
        {
            const std::lock_guard guard(this->lock);

            this->state.relay.reset();
        }
        this->publish(this->tool_name() + " stopped (code " + std::to_string(code) + ")");
    };

    void tick(void)
    {
        int code = 0;

        this->read_tool();
        if (this->probe.poll(code)) this->tailnet_done(code == 0 ? this->probe.output : "");
        if (this->cert.poll(code)) this->certificate_done(code, this->cert.output);
        if (this->mdns.poll(code)) this->mdns_done(code, this->mdns.output);
    };

    void stop(void)
    {
        if (!this->running) return;
        this->running = false;
        this->loop.cancel(this->pollTimer);
        this->loop.cancel(this->probeTimer);
        this->tool.stop();
        this->probe.stop();
        this->cert.stop();
        this->mdns.stop();

        // The mapping stays on the router otherwise
        if (this->options.mode == x::net::Exposing::Upnp && this->state.relay) {
            const std::string port = std::to_string(this->options.port);

            for (const char* protocol: {"TCP", "UDP"}) (void)x::app::run_command("upnpc", {"-d", port, protocol}, {.timeout = std::chrono::seconds(5)});
        }
        this->set_certificate(std::nullopt);
        {
            const std::lock_guard guard(this->lock);

            this->state = {};
            this->list.clear();
            this->status.clear();
        }
    };

    void start(const x::net::ExposureOptions& wanted)
    {
        const std::weak_ptr<Impl> weak = this->weak_from_this();

        this->stop();
        this->options = wanted;
        this->running = true;
        this->certificateDue = Steady::now();
        this->certificateError.clear();
        {
            const std::lock_guard guard(this->lock);

            this->state.mode = wanted.mode;
            this->state.port = wanted.port;
            this->state.publicHost = wanted.publicHost;
        }
        this->pollTimer = this->loop.every(X_EXPOSURE_POLL, [weak] {
            if (const std::shared_ptr<Impl> self = weak.lock()) self->tick();
        });
        this->probeTimer = this->loop.every(X_EXPOSURE_PROBE, [weak] {
            if (const std::shared_ptr<Impl> self = weak.lock()) self->look_around();
        });

        std::string text = "LAN only: devices on the same network can connect";

        if (wanted.mode == x::net::Exposing::Manual) {
            text = wanted.publicHost.empty() ? "Manual: set the public address in the settings (LAN works meanwhile)"
                : "Manual: reachable on " + wanted.publicHost + " if port " + std::to_string(wanted.port) + " is forwarded to this PC";
        } else if (wanted.mode == x::net::Exposing::Tailscale) {
            text = "Tailscale: asking tailscale...";
        } else if (const std::optional<x::net::ToolLine> line = x::net::tool_line(wanted.mode, wanted.port, wanted.app)) {
            const bool started = this->tool.start(line->program, line->args);

            text = started ? "Starting " + line->program + "..." : line->program + " is not installed (see the README: Exposure)";
        }
        {
            const std::lock_guard guard(this->lock);

            this->status = std::move(text);
        }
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

_nodiscard std::string x::net::Exposure::status(void) const // xstyle: ignore CPP-SINGLE-STATEMENT (impl is private to this file)
{
    return this->_impl->current();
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

    return x::net::refusal(this->_impl->state.mode, peer);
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
