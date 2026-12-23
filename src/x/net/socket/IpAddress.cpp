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
##  @file IpAddress.cpp

File Description:
##  IP address: parsing and the ranges the exposure relies on
\**************************************************************/

#define _Attribute
#define _Platform
#include <utils/utils.hpp>
#include "x/net/socket/IpAddress.hpp"
#include "x/net/platform/system.hpp"
#include <algorithm>
#include <cstring>

_nodiscard x::net::IpAddress x::net::IpAddress::fromBytes(const std::uint8_t* bytes, const bool v4)
{
    x::net::IpAddress address;

    address._v4 = v4;
    std::memcpy(address._bytes.data(), bytes, v4 ? 4 : 16);

    // IPv4 mapped in IPv6 (dual stack sockets)
    const bool mapped = !v4 && std::all_of(address._bytes.begin(), address._bytes.begin() + 10, [](const std::uint8_t byte) {return byte == 0;})
        && address._bytes[10] == 0xFF && address._bytes[11] == 0xFF;

    if (mapped) return x::net::IpAddress::fromBytes(bytes + 12, true);
    return address;
}

_nodiscard std::optional<x::net::IpAddress> x::net::IpAddress::parse(std::string_view text)
{
    const std::string address(text.substr(0, text.find('%')));
    std::array<std::uint8_t, 16> bytes{};

    if (address.find('\0') != std::string::npos) return std::nullopt;
    if (::inet_pton(AF_INET, address.c_str(), bytes.data()) == 1) return x::net::IpAddress::fromBytes(bytes.data(), true);
    if (::inet_pton(AF_INET6, address.c_str(), bytes.data()) == 1) return x::net::IpAddress::fromBytes(bytes.data(), false);
    return std::nullopt;
}

_nodiscard std::string x::net::IpAddress::text(void) const
{
    char buffer[INET6_ADDRSTRLEN] = {};

    if (!::inet_ntop(this->_v4 ? AF_INET : AF_INET6, this->_bytes.data(), buffer, sizeof(buffer))) return "";
    return buffer;
}

_nodiscard bool x::net::IpAddress::isAny(void) const
{
    return std::all_of(this->_bytes.begin(), this->_bytes.end(), [](const std::uint8_t byte) {return byte == 0;});
}

_nodiscard bool x::net::IpAddress::isLoopback(void) const
{
    if (this->_v4) return this->_bytes[0] == 127;
    return this->_bytes[15] == 1 && std::all_of(this->_bytes.begin(), this->_bytes.begin() + 15, [](const std::uint8_t byte) {return byte == 0;});
}

_nodiscard bool x::net::IpAddress::isLocal(void) const
{
    const std::uint8_t first = this->_bytes[0];
    const std::uint8_t second = this->_bytes[1];

    if (this->_v4) return first == 10 || (first == 172 && (second & 0xF0) == 16) || (first == 192 && second == 168) || (first == 169 && second == 254);
    return (first == 0xFE && (second & 0xC0) == 0x80) || (first & 0xFE) == 0xFC;
}

_nodiscard bool x::net::IpAddress::isTailnet(void) const
{
    constexpr std::array<std::uint8_t, 6> prefix = {0xFD, 0x7A, 0x11, 0x5C, 0xA1, 0xE0};

    if (this->_v4) return this->_bytes[0] == 100 && (this->_bytes[1] & 0xC0) == 64;
    return std::equal(prefix.begin(), prefix.end(), this->_bytes.begin());
}
