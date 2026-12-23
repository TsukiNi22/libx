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
##  @file dbus.hpp

File Description:
##  Session bus through libdbus-1, loaded when needed
\**************************************************************/

#ifndef X_DESKTOP_DBUS_H
    #define X_DESKTOP_DBUS_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _cold, _nodiscard
    #include <optional>         // std::optional
    #include <cstdint>          // std::int32_t, std::uint64_t
    #include <variant>          // std::variant
    #include <memory>           // std::unique_ptr
    #include <string>           // std::string
    #include <vector>           // std::vector
    #include <chrono>           // std::chrono::milliseconds

namespace x::desktop { // namespace start

//----------------------------------------------------------------//
/* TYPEDEF */
using BusArgument = std::variant<std::string, std::int32_t, std::uint64_t>;

//----------------------------------------------------------------//
/* STRUCT */
// A value read from a message: a text, a number or the items of a container
struct BusValue {
    std::string text;
    long long number = 0;
    std::vector<x::desktop::BusValue> items;
};

struct BusMethod {
    std::string destination;
    std::string path;
    std::string interface;
    std::string member;
};

//----------------------------------------------------------------//
/* CLASS */

// One private connection to the session bus
class SessionBus {
    private:
        void* _connection = nullptr; // DBusConnection*

    public:
        // ---------- Pre-Function -------- //
        // nullopt: not delivered or refused (error says why)
        _cold _nodiscard std::optional<std::vector<x::desktop::BusValue>> call(const x::desktop::BusMethod& method, const std::vector<x::desktop::BusArgument>& arguments, std::string& error);
        // Arguments of the next call of this method made to us, answered empty; nullopt: none in time
        _cold _nodiscard std::optional<std::vector<x::desktop::BusValue>> serve(const std::string& interface, const std::string& member, const std::chrono::milliseconds timeout);
        _cold _nodiscard std::string uniqueName(void) const; // ":1.42"

        // ------------ Operator ---------- //
        SessionBus& operator=(const SessionBus&) = delete;

        // ---------- Constructor --------- //
        explicit SessionBus(void* connection): _connection{connection} { /* Nothing */ };
        SessionBus(const SessionBus&) = delete;

        // ----------- Destructor --------- //
        ~SessionBus() noexcept;
};

//----------------------------------------------------------------//
/* PROTOTYPE */
_cold _nodiscard std::unique_ptr<x::desktop::SessionBus> connect_session_bus(std::string& error); // nullptr: no library or no bus

} // namespace end

#endif /* X_DESKTOP_DBUS_H */
