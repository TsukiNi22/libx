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
    #include <utility>          // std::pair
    #include <cstdint>          // std::int32_t, std::uint64_t
    #include <variant>          // std::variant
    #include <memory>           // std::unique_ptr
    #include <string>           // std::string
    #include <vector>           // std::vector
    #include <chrono>           // std::chrono::milliseconds

namespace x::desktop { // namespace start

//----------------------------------------------------------------//
/* TYPEDEF */
struct BusPath {
    std::string path; // an object path, not a text
};

using BusOption = std::pair<std::string, std::variant<std::string, std::uint32_t, bool>>; // an entry of a{sv}
using BusOptions = std::vector<x::desktop::BusOption>;

struct BusShortcut { // an item of a(sa{sv})
    std::string id;
    x::desktop::BusOptions options;
};

struct BusVariant {
    std::variant<std::string, double> value; // for Properties.Set
};

using BusArgument = std::variant<std::string, std::int32_t, std::uint64_t, std::uint32_t, bool, double,
    x::desktop::BusPath, std::vector<std::string>, x::desktop::BusOptions, std::vector<x::desktop::BusShortcut>, x::desktop::BusVariant>;

//----------------------------------------------------------------//
/* STRUCT */
// A value read from a message: a text, a number or the items of a container
struct BusValue {
    std::string text;
    long long number = 0; // also a file descriptor: to close by who reads it
    std::vector<x::desktop::BusValue> items;
    double real = 0;
};

// A message received: a signal, or a call seen by a monitor
struct BusMessage {
    std::string path;
    std::string interface;
    std::string member;
    std::vector<x::desktop::BusValue> values;
};

struct BusMethod {
    std::string destination;
    std::string path;
    std::string interface;
    std::string member;
};

//----------------------------------------------------------------//
/* CLASS */

// One private connection to a bus, used by one thread at a time
class SessionBus {
    private:
        void* _connection = nullptr; // DBusConnection*

    public:
        // ---------- Pre-Function -------- //
        // nullopt: not delivered or refused (error says why)
        _cold _nodiscard std::optional<std::vector<x::desktop::BusValue>> call(const x::desktop::BusMethod& method, const std::vector<x::desktop::BusArgument>& arguments,
            std::string& error, const std::chrono::milliseconds timeout = std::chrono::milliseconds(3000));
        // The next message received (signals need an AddMatch first); nullopt: none in time
        _cold _nodiscard std::optional<x::desktop::BusMessage> next(const std::chrono::milliseconds timeout);
        _cold _nodiscard bool isConnected(void) const;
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
_cold _nodiscard std::unique_ptr<x::desktop::SessionBus> connect_bus(const std::string& address, std::string& error); // another bus (AT-SPI)
// What a key of an a{sv} holds, nullptr when it is not there
_nodiscard const x::desktop::BusValue* bus_option(const x::desktop::BusValue& dictionary, const std::string& key);

} // namespace end

#endif /* X_DESKTOP_DBUS_H */
