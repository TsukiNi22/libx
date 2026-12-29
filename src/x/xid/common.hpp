/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 25/12/2026 by @author Tsukini

File Name:
##  @file common.hpp

File Description:
##  What the sources of x::xid share
\**************************************************************/

#ifndef X_XID_COMMON_H
    #define X_XID_COMMON_H
    //----------------------------------------------------------------//
    /* DEFINE */
    #define X_XID_LIST_MAX (160 * 1024) // of the payload of a list: it travels in one frame
    #define X_XID_ENTRY_SCOPES_MAX 256

    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>                      // _nodiscard
    #include <x/app/service/InstanceLock.hpp>       // x::app::InstanceLock
    #include <x/net/socket/TlsStream.hpp>           // x::net::TlsStream
    #include <x/app/settings/access.hpp>            // x::app::Value
    #include <string_view>                          // std::string_view
    #include <functional>                           // std::function
    #include <filesystem>                           // std::filesystem::path
    #include <optional>                             // std::optional
    #include <cstddef>                              // std::size_t
    #include <string>                               // std::string
    #include <chrono>                               // std::chrono::steady_clock

namespace x::xid::detail { // namespace start

//----------------------------------------------------------------//
/* CLASS */

// The folder of an identity, held by one process and one thread at a time. Never taken twice by the same caller
class FolderLock {
    private:
        x::app::InstanceLock _lock;

    public:
        // ---------- Constructor --------- //
        explicit FolderLock(const std::filesystem::path& home); // waits for the others, throws Write
};

//----------------------------------------------------------------//
/* PROTOTYPE */
// Name of an entry of the secret store: the keyring is shared by every folder, the default one keeps the short name
_nodiscard std::string secret_name(const std::filesystem::path& home, std::string_view name);

// nullopt: not a JSON object, longer than `limit` or nested too deep
_nodiscard std::optional<x::app::Value> parse_object(std::string_view text, const std::size_t limit);

// What both sides sign: keys sorted, ", " and ": ", ASCII only, as the prototype writes it
_nodiscard std::string canonical_text(const x::app::Value& value);

/* messages of a session: 4 bytes of length, big endian, then a JSON object */
// false: longer than X_XID_FRAME_MAX, or the other side did not take it in time
_nodiscard std::optional<std::string> frame_of(const x::app::Value& value); // nullopt: over X_XID_FRAME_MAX
_nodiscard bool send_frame(x::net::TlsStream& stream, const x::app::Value& value, const std::chrono::milliseconds timeout);
// nullopt: closed, not a JSON object, longer than `limit`, not in time, or `stop` said so. `buffer` keeps what follows
_nodiscard std::optional<x::app::Value> receive_frame(x::net::TlsStream& stream, std::string& buffer,
    const std::chrono::steady_clock::time_point deadline, const std::size_t limit, const std::function<bool(void)>& stop = {},
    bool* broken = nullptr); // set when nothing more can be read

} // namespace end

#endif /* X_XID_COMMON_H */
