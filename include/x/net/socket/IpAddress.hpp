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
##  @file IpAddress.hpp

File Description:
##  IP address: parsing and the ranges the exposure relies on
\**************************************************************/

#ifndef X_NET_IPADDRESS_H
    #define X_NET_IPADDRESS_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include <string_view>      // std::string_view
    #include <optional>         // std::optional
    #include <cstdint>          // std::uint8_t
    #include <string>           // std::string
    #include <array>            // std::array

namespace x::net { // namespace start

//----------------------------------------------------------------//
/* CLASS */

class IpAddress {
    private:
        std::array<std::uint8_t, 16> _bytes{}; // network order, the first 4 for IPv4
        bool _v4 = true;

    public:
        // ---------- Pre-Function -------- //
        _nodiscard static std::optional<x::net::IpAddress> parse(std::string_view text); // zone ignored, "::ffff:a.b.c.d" -> IPv4
        _nodiscard static x::net::IpAddress fromBytes(const std::uint8_t* bytes, const bool v4);
        _nodiscard std::string text(void) const;
        _nodiscard bool isAny(void) const; // 0.0.0.0 or ::
        _nodiscard bool isLoopback(void) const;
        _nodiscard bool isLocal(void) const; // private and link local ranges (RFC 1918, 3927, 4193, 4291)
        _nodiscard bool isTailnet(void) const; // 100.64.0.0/10, fd7a:115c:a1e0::/48

        // ------------ Function ---------- //
        /* getter */
        _nodiscard inline bool isV4(void) const                                 {return this->_v4;};
        _nodiscard inline const std::array<std::uint8_t, 16>& bytes(void) const {return this->_bytes;};

        // ------------ Operator ---------- //
        bool operator==(const x::net::IpAddress& other) const = default;
};

} // namespace end

#endif /* X_NET_IPADDRESS_H */
