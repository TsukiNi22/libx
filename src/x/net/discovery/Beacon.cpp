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
##  @file Beacon.cpp

File Description:
##  LAN discovery: UDP broadcast announces and their scan
\**************************************************************/

#define _Exception
#define _Attribute
#define _Platform
#include <utils/utils.hpp>
#include "x/net/discovery/Beacon.hpp"
#include "x/net/platform/system.hpp"
#include <functional>
#include <algorithm>

//----------------------------------------------------------------//
/* DEFINE */
#define X_DATAGRAM_LIMIT 2048 // bytes of an announce
#define X_NAME_LIMIT 64
#define X_SCAN_LIMIT 256 // hosts kept by a scan

_nodiscard std::string x::net::announcement(const x::net::Announce& announce)
{
    x::app::Value datagram = announce.extra.is_object() ? announce.extra : x::app::Value::object();

    datagram[announce.app] = announce.version;
    datagram["name"] = announce.name.substr(0, X_NAME_LIMIT);
    datagram["port"] = announce.port;
    datagram["fp"] = announce.fingerprint;
    return datagram.dump(-1, ' ', false, x::app::Value::error_handler_t::replace);
}

_nodiscard std::optional<x::net::Discovered> x::net::parse_announcement(std::string_view app, const int version, std::string_view data, std::string_view from)
{
    if (data.empty() || data.size() > X_DATAGRAM_LIMIT) return std::nullopt;

    x::app::Value datagram = x::app::Value::parse(data, nullptr, false);

    if (!datagram.is_object()) return std::nullopt;

    const auto protocol = datagram.find(std::string(app));
    const auto name = datagram.find("name");
    const auto port = datagram.find("port");
    const auto fingerprint = datagram.find("fp");

    if (protocol == datagram.end() || !protocol->is_number_integer() || protocol->get<std::int64_t>() != version) return std::nullopt;
    if (port == datagram.end() || !port->is_number_integer()) return std::nullopt;

    const std::int64_t number = port->get<std::int64_t>();

    if (number <= 0 || number > 65535) return std::nullopt;

    x::net::Discovered found;

    found.host = from;
    found.port = static_cast<std::uint16_t>(number);
    if (name != datagram.end() && name->is_string()) found.name = name->get<std::string>().substr(0, X_NAME_LIMIT);
    std::erase_if(found.name, [](const char c) {return static_cast<unsigned char>(c) < 0x20 || c == 0x7f;}); // anyone on the network sends it, a terminal shows it
    if (fingerprint != datagram.end() && fingerprint->is_string()) found.fingerprint = fingerprint->get<std::string>().substr(0, 256);
    for (const std::string& key: {std::string(app), std::string("name"), std::string("port"), std::string("fp")}) (void)datagram.erase(key);
    found.extra = std::move(datagram);
    return found;
}

void x::net::Beacon::start(const x::net::Announce& announce, const std::uint16_t udpPort, const std::chrono::milliseconds period, const std::string& target)
{
    this->stop();

    const std::optional<x::net::IpAddress> address = x::net::IpAddress::parse(target);

    if (!address) throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "Not an address: " + target);

    x::net::Socket socket = x::net::Socket::udp(address->isV4() ? "0.0.0.0" : "::", 0);
    this->_loop.invoke([&] {
        const std::string datagram = x::net::announcement(announce);
        const x::net::IpAddress to = *address;
        const std::function<void(void)> send = [this, datagram, to, udpPort] {(void)this->_socket.sendTo(to, udpPort, datagram);};

        this->_socket = std::move(socket);
        this->_running = true;
        send();
        this->_timer = this->_loop.every(period, send);
    });
}

void x::net::Beacon::stop(void)
{
    this->_loop.invoke([this] {
        if (!this->_running) return;
        this->_loop.cancel(this->_timer);
        this->_socket.close();
        this->_running = false;
    });
}

x::net::Beacon::~Beacon()
{
    try {this->stop();} catch (...) {}
}

_cold _nodiscard std::vector<x::net::Discovered> x::net::scan(std::string_view app, const int version, const std::uint16_t udpPort, const std::chrono::milliseconds duration)
{
    x::net::Socket socket = x::net::Socket::udp("0.0.0.0", udpPort, true);
    const std::chrono::steady_clock::time_point deadline = std::chrono::steady_clock::now() + duration;
    std::vector<x::net::Discovered> found;
    std::string data;
    x::net::Peer from;

    while (found.size() < X_SCAN_LIMIT) {
        const long long left = std::chrono::duration_cast<std::chrono::milliseconds>(deadline - std::chrono::steady_clock::now()).count();
        pollfd ready{};

        if (left <= 0) break;
        ready.fd = socket.fd();
        ready.events = POLLIN;
        if (utils::platform::poll(&ready, 1, static_cast<int>(std::min<long long>(left, 200))) <= 0) continue;
        if (socket.receiveFrom(data, from, X_DATAGRAM_LIMIT + 1) != x::net::Io::Done) continue;

        std::optional<x::net::Discovered> host = x::net::parse_announcement(app, version, data, from.address.text());

        if (!host) continue;

        const bool known = std::any_of(found.begin(), found.end(), [&](const x::net::Discovered& entry) {return entry.host == host->host && entry.port == host->port;});

        if (!known) found.push_back(std::move(*host));
    }
    return found;
}
