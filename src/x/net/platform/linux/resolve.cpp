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
##  Name looked up by getent
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "x/net/platform/resolve.hpp"
#include "x/app/process/Command.hpp"
#include <chrono>

//----------------------------------------------------------------//
/* DEFINE */
#define X_PROBE_TIMEOUT std::chrono::seconds(8)

// A program rather than getaddrinfo(): it can be killed when the resolver hangs
struct x::net::platform::NameProbe::Impl {
    std::optional<x::app::Command> command;
    std::string output;
    std::chrono::steady_clock::time_point deadline;
};

bool x::net::platform::NameProbe::start(const std::string& name)
{
    if (this->_impl->command) return false;
    this->_impl->output.clear();
    try {
        this->_impl->command.emplace("getent", std::vector<std::string>{"ahostsv4", name});
    } catch (const utils::exception::IException&) {
        return false;
    }
    this->_impl->deadline = std::chrono::steady_clock::now() + X_PROBE_TIMEOUT;
    return true;
}

_nodiscard std::optional<std::vector<std::string>> x::net::platform::NameProbe::poll(void)
{
    if (!this->_impl->command) return std::nullopt;

    const bool open = this->_impl->command->read(this->_impl->output);

    if (open && std::chrono::steady_clock::now() < this->_impl->deadline) return std::nullopt;
    if (open) this->_impl->command->kill();

    const int code = open ? -1 : this->_impl->command->wait();
    const std::string& output = this->_impl->output;
    std::vector<std::string> addresses;
    std::size_t start = 0;

    this->_impl->command.reset();
    // "<address> STREAM <name>", one line by address and socket type
    while (code == 0 && start < output.size()) {
        const std::size_t end = output.find('\n', start);
        const std::string line = output.substr(start, end == std::string::npos ? std::string::npos : end - start);

        addresses.push_back(line.substr(0, line.find_first_of(" \t")));
        if (end == std::string::npos) break;
        start = end + 1;
    }
    return addresses;
}

void x::net::platform::NameProbe::stop(void) // xstyle: ignore CPP-SINGLE-STATEMENT (impl is private to this file)
{
    this->_impl->command.reset(); // killed when alive
}

x::net::platform::NameProbe::NameProbe(void)
: _impl{std::make_unique<Impl>()}
{
    /* Nothing */
}

x::net::platform::NameProbe::~NameProbe() = default;
