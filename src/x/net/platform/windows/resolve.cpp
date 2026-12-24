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
##  @file resolve.cpp

File Description:
##  Name looked up by getaddrinfo on a thread
\**************************************************************/

#define WIN32_LEAN_AND_MEAN // xstyle: ignore CPP-INCLUDE-ORDER (before winsock)
#define _Attribute
#define _Platform
#include <utils/utils.hpp>
#include "x/net/platform/resolve.hpp"
#include "x/net/platform/system.hpp"
#include "x/net/socket/IpAddress.hpp"
#include <system_error>
#include <chrono>
#include <thread>
#include <mutex>

//----------------------------------------------------------------//
/* DEFINE */
#define X_PROBE_TIMEOUT std::chrono::seconds(8)

// Shared with the thread: it may outlive the probe, getaddrinfo() cannot be stopped
struct Answer {
    std::mutex lock;
    std::optional<std::vector<std::string>> addresses;
};

struct x::net::platform::NameProbe::Impl {
    std::shared_ptr<Answer> answer;
    std::chrono::steady_clock::time_point deadline;
};

_nodiscard static std::vector<std::string> addresses_of(const std::string& name)
{
    std::vector<std::string> addresses;
    addrinfo hints{};
    addrinfo* list = nullptr;

    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    if (utils::platform::getaddrinfo(name.c_str(), nullptr, &hints, &list) != 0) return addresses;
    for (const addrinfo* entry = list; entry != nullptr; entry = entry->ai_next) {
        const sockaddr_in* native = reinterpret_cast<const sockaddr_in*>(entry->ai_addr); // xstyle: ignore LU-SOCKET (libx is the socket layer)

        addresses.push_back(x::net::IpAddress::fromBytes(reinterpret_cast<const std::uint8_t*>(&native->sin_addr), true).text());
    }
    utils::platform::freeaddrinfo(list);
    return addresses;
}

bool x::net::platform::NameProbe::start(const std::string& name)
{
    if (this->_impl->answer) return false;

    const std::shared_ptr<Answer> answer = std::make_shared<Answer>();

    try {
        std::thread([answer, name] {
            std::vector<std::string> found = addresses_of(name);
            const std::lock_guard guard(answer->lock);

            answer->addresses = std::move(found);
        }).detach();
    } catch (const std::system_error&) {
        return false;
    }
    this->_impl->answer = answer;
    this->_impl->deadline = std::chrono::steady_clock::now() + X_PROBE_TIMEOUT;
    return true;
}

_nodiscard std::optional<std::vector<std::string>> x::net::platform::NameProbe::poll(void)
{
    if (!this->_impl->answer) return std::nullopt;

    std::optional<std::vector<std::string>> found;

    {
        const std::lock_guard guard(this->_impl->answer->lock);

        found = this->_impl->answer->addresses;
    }
    if (!found && std::chrono::steady_clock::now() < this->_impl->deadline) return std::nullopt;
    this->_impl->answer.reset();
    return found.value_or(std::vector<std::string>{});
}

void x::net::platform::NameProbe::stop(void) // xstyle: ignore CPP-SINGLE-STATEMENT (impl is private to this file)
{
    this->_impl->answer.reset(); // the thread ends on its own
}

x::net::platform::NameProbe::NameProbe(void)
: _impl{std::make_unique<Impl>()}
{
    /* Nothing */
}

x::net::platform::NameProbe::~NameProbe() = default;
