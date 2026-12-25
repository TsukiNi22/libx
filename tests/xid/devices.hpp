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
##  @file devices.hpp

File Description:
##  Devices and applications of the tests of xid
\**************************************************************/

#ifndef X_TESTS_XID_DEVICES_H
    #define X_TESTS_XID_DEVICES_H

    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>                 // _nodiscard
    #include "x/testkit/Sandbox.hpp"           // x::testkit::Sandbox
    #include "x/xid/Identity.hpp"              // x::xid::Identity
    #include "x/xid/Session.hpp"               // x::xid::Server, Connection, connect
    #include "x/xid/Window.hpp"                // x::xid::Window, pair
    #include "x/xid/Store.hpp"                 // x::xid::Store
    #include <gtest/gtest.h>                   // ASSERT_TRUE
    #include <thread>                          // std::jthread
    #include <list>                            // std::list

namespace test { // namespace start

using namespace std::chrono_literals;

//----------------------------------------------------------------//
/* CLASS */

// One device of the tests: its folder, its key, its lists. The key stays in a file: never the keyring of the user
struct Device {
    x::xid::Identity identity;
    x::xid::Store store;

    explicit Device(const std::filesystem::path& home, const std::chrono::seconds lease = std::chrono::days{X_XID_LEASE_DAYS})
    : identity{home, false}, store{identity, lease} { /* Nothing */ };
};

// One application of a computer, serving on its own Store (as its own process would) until destroyed
class App {
    private:
        x::xid::Store _store;
        x::xid::Server _server;
        std::string _name;
        std::list<std::jthread> _clients;
        std::jthread _loop;

    public:
        _nodiscard inline std::uint16_t port(void) const      {return this->_server.port();};
        _nodiscard inline const std::string& name(void) const {return this->_name;};

        App(Device& device, const std::string& name)
        : _store{device.identity}, _server{this->_store, name, "127.0.0.1", 0}, _name{name}
        {
            this->_loop = std::jthread([this](const std::stop_token& stop) {
                while (!stop.stop_requested()) {
                    std::optional<x::xid::Connection> accepted = this->_server.accept(50ms);

                    if (!accepted) continue;
                    this->_clients.emplace_back([connection = std::move(*accepted)](const std::stop_token& end) mutable {
                        while (!end.stop_requested() && connection.serve([](std::string_view) {}, 50ms)) {}
                    });
                }
            });
        };
};

//----------------------------------------------------------------//
/* PROTOTYPE */

_nodiscard inline x::xid::WindowOptions window_options(void)
{
    x::xid::WindowOptions options;

    options.name = "desk";
    options.address = "127.0.0.1";
    return options;
}

// The user of the computer, who gives these rights
_nodiscard inline x::xid::Approve giving(const x::xid::Scopes& scopes)
{
    return [scopes](const x::xid::PairRequest&) -> std::optional<x::xid::Scopes> {return scopes;};
}

_nodiscard inline x::xid::PairResult attempt(Device& device, const x::xid::Window& window, const std::string& code,
    const std::string& computer = "", const bool trust = true)
{
    x::xid::PairOptions options;

    options.name = "phone";
    options.trust = trust;
    options.timeout = 20s;
    return x::xid::pair(device.store, {"127.0.0.1", window.port(), code, computer}, options);
}

// Pairs a device with a computer by its digits, with these rights
inline void join(Device& device, Device& computer, const x::xid::Scopes& scopes)
{
    const x::xid::Window window(computer.store, test::window_options(), test::giving(scopes));
    const x::xid::PairResult result = test::attempt(device, window, window.code());

    ASSERT_TRUE(result) << result.message;
}

_nodiscard inline std::optional<x::xid::Connection> link(Device& device, const Device& computer, const App& app)
{
    x::xid::LinkError error = x::xid::LinkError::None;

    return x::xid::connect(device.store, app.name(), computer.identity.id(), "127.0.0.1", app.port(), 5s, error);
}

// Whether a right works for real, through the application
_nodiscard inline bool can(Device& device, const Device& computer, const App& app, std::string_view right)
{
    std::optional<x::xid::Connection> connection = test::link(device, computer, app);

    return connection && connection->ask(right, 5s);
}

} // namespace end

#endif /* X_TESTS_XID_DEVICES_H */
