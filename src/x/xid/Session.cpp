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
##  @file Session.cpp

File Description:
##  Authenticated connections of one application, on both sides
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "x/net/socket/TlsStream.hpp"
#include "x/xid/Session.hpp"
#include "common.hpp"
#include <algorithm>
#include <utility>
#include <thread>
#include <list>

//----------------------------------------------------------------//
/* DEFINE */
#define X_XID_GREETING_TIME std::chrono::seconds{5} // left to a client which came, handshake and lists
#define X_XID_GREETING_LIMIT 65536                  // bytes of the first message of a client
#define X_XID_WAITING_MAX 16                        // clients greeting at once, the oldest is dropped
#define X_XID_BATCH_MAX 250000                      // bytes of lists in one message
#define X_XID_BATCH_COUNT 64                        // messages of lists
#define X_XID_ISSUERS_MAX 256
#define X_XID_ANSWER_TIME std::chrono::seconds{10}

// A client which is not in yet
struct Greeting {
    x::net::TlsStream stream;
    std::chrono::steady_clock::time_point end;
    std::string buffer{};
    std::string device{}; // "": TLS not done
    x::xid::Versions theirs{};
};

struct x::xid::Server::Waiting {
    std::list<Greeting> clients;
};

//----------------------------------------------------------------//
/* both sides */

// A right of this application, or a linked computer bringing its news
_nodiscard static bool concerns(const x::xid::Store& store, const std::string& device, const std::string& app)
{
    const std::optional<x::xid::Device> found = store.device(device);

    if (!found) return false;

    const std::string prefix = app + ':';

    return std::ranges::any_of(found->scopes, [&prefix](const std::string& scope) {
        return scope == X_XID_SCOPE_TRUST || scope.starts_with(prefix);
    });
}

_nodiscard static x::app::Value versions_value(const x::xid::Versions& versions)
{
    x::app::Value value = x::app::Value::object();

    for (const auto& [issuer, version]: versions) value[issuer] = version;
    return {{"versions", std::move(value)}};
}

_nodiscard static std::optional<x::xid::Versions> versions_from(const x::app::Value& message)
{
    const x::app::Value::const_iterator found = message.find("versions");

    if (found == message.end() || !found->is_object() || found->size() > X_XID_ISSUERS_MAX) return std::nullopt;

    x::xid::Versions versions;

    for (const auto& [issuer, version]: found->items()) {
        if (!version.is_number_unsigned()) return std::nullopt;
        versions.emplace(issuer, version.get<std::uint64_t>());
    }
    return versions;
}

// As many messages as needed, "more" on all but the last
_nodiscard static bool send_lists(x::net::TlsStream& stream, const std::vector<x::xid::SignedList>& documents,
    const std::chrono::milliseconds timeout)
{
    x::app::Value batch = x::app::Value::array();
    std::size_t size = 0;

    for (const x::xid::SignedList& document: documents) {
        x::app::Value value = x::xid::list_value(document);
        const std::size_t added = value.dump().size() + 1;

        if (!batch.empty() && size + added > X_XID_BATCH_MAX) {
            if (!x::xid::detail::send_frame(stream, {{"lists", std::move(batch)}, {"more", true}}, timeout)) return false;
            batch = x::app::Value::array();
            size = 0;
        }
        batch.push_back(std::move(value));
        size += added;
    }
    return x::xid::detail::send_frame(stream, {{"lists", std::move(batch)}}, timeout);
}

// false: not what was expected. Each list is checked by the store, the ones it does not believe are left
_nodiscard static bool take_lists(x::net::TlsStream& stream, std::string& buffer, x::xid::Store& store,
    const std::chrono::steady_clock::time_point deadline)
{
    for (int count = 0; count < X_XID_BATCH_COUNT; ++count) {
        const std::optional<x::app::Value> message = x::xid::detail::receive_frame(stream, buffer, deadline, X_XID_FRAME_MAX);

        if (!message) return false;

        const x::app::Value::const_iterator lists = message->find("lists");

        if (lists == message->end() || !lists->is_array()) return false;
        for (const x::app::Value& value: *lists) {
            const std::optional<x::xid::SignedList> document = x::xid::list_from(value);

            if (document) (void)store.accept(*document);
        }
        if (!message->contains("more")) return true;
    }
    return false;
}

//----------------------------------------------------------------//
/* Connection */

x::xid::Connection::Connection(x::xid::Store& store, x::net::TlsStream stream, std::string app, std::string device,
    std::string buffered)
: _store{store}, _stream{std::move(stream)}, _app{std::move(app)}, _device{std::move(device)}, _buffer{std::move(buffered)}
{ /* Nothing */ }

_nodiscard std::string x::xid::Connection::take_buffered(void)
{
    return std::exchange(this->_buffer, {});
}

_nodiscard bool x::xid::Connection::allows(std::string_view right) const
{
    const std::string scope = x::xid::scope_of(this->_app, right);

    return x::xid::valid_scope(scope) && this->_store.allows(this->_device, scope);
}

_nodiscard x::xid::Scopes x::xid::Connection::rights(void) const
{
    const std::optional<x::xid::Device> found = this->_store.device(this->_device);
    const std::string prefix = this->_app + ':';
    x::xid::Scopes scopes;

    if (!found) return scopes;
    for (const std::string& scope: found->scopes) {
        if (scope.starts_with(prefix)) scopes.insert(scope);
    }
    return scopes;
}

_nodiscard std::string x::xid::Connection::name(void) const
{
    const std::optional<x::xid::Device> found = this->_store.device(this->_device);

    return found ? found->name : std::string();
}

_nodiscard bool x::xid::Connection::send(const x::app::Value& message, const std::chrono::milliseconds timeout)
{
    if (this->_closed) return false;
    if (x::xid::detail::send_frame(this->_stream, message, timeout)) return true;
    this->close();
    return false;
}

_nodiscard bool x::xid::Connection::queue(const x::app::Value& message, const std::size_t limit)
{
    if (this->_closed) return false;

    const std::optional<std::string> frame = x::xid::detail::frame_of(message);

    return frame && this->_stream.queue(*frame, limit);
}

_nodiscard x::net::Io x::xid::Connection::pump(void)
{
    if (this->_closed) return x::net::Io::Gone;

    const x::net::Io result = this->_stream.pump();

    if (result == x::net::Io::Gone) this->close();
    return result;
}

_nodiscard std::optional<x::app::Value> x::xid::Connection::receive(const std::chrono::milliseconds timeout)
{
    if (this->_closed) return std::nullopt;

    bool broken = false;

    // Without time to wait, what has already arrived is still read
    if (timeout.count() <= 0) broken = !this->_stream.receive(this->_buffer, std::chrono::milliseconds{0});

    std::optional<x::app::Value> message = x::xid::detail::receive_frame(this->_stream, this->_buffer,
        std::chrono::steady_clock::now() + timeout, X_XID_FRAME_MAX, {}, &broken);

    if (!message && broken) this->close();
    return message;
}

_nodiscard bool x::xid::Connection::ask(std::string_view right, const std::chrono::milliseconds timeout)
{
    if (!this->send({{"right", right}}, timeout)) return false;

    const std::optional<x::app::Value> answer = this->receive(timeout);

    // No answer in time: a later one would be taken for the answer of the next request
    if (!answer || answer->contains("error")) {
        this->close();
        return false;
    }
    return answer->contains("done");
}

_nodiscard bool x::xid::Connection::serve(const std::function<void(std::string_view right)>& handle, const std::chrono::milliseconds timeout)
{
    const std::optional<x::app::Value> request = this->receive(timeout);

    if (!request) return !this->_closed;

    const x::app::Value::const_iterator found = request->find("right");

    if (found == request->end() || !found->is_string()) {
        this->close();
        return false;
    }

    const std::string right = found->get<std::string>();

    if (!concerns(this->_store, this->_device, this->_app)) {
        (void)this->send({{"error", "device revoked"}}, X_XID_ANSWER_TIME);
        this->close();
        return false;
    }
    if (!this->allows(right)) return this->send({{"refused", x::xid::scope_of(this->_app, right)}}, X_XID_ANSWER_TIME);
    (void)handle(right);
    return this->send({{"done", true}}, X_XID_ANSWER_TIME);
}

void x::xid::Connection::close(void)
{
    if (this->_closed) return;
    this->_closed = true;
    this->_stream.close();
}

//----------------------------------------------------------------//
/* Server */

enum class Step {
    Wait,
    Drop,
    Ready, // its versions are read
};

static void refuse(x::net::TlsStream& stream, std::string_view why)
{
    (void)x::xid::detail::send_frame(stream, {{"error", why}}, std::chrono::seconds{1});
}

// One move of a client which is not in yet, never waiting for it
_nodiscard static Step advance(Greeting& client, const x::xid::Store& store, const std::string& app)
{
    constexpr std::chrono::milliseconds none{0};

    if (std::chrono::steady_clock::now() >= client.end) return Step::Drop;
    if (client.device.empty()) {
        const x::net::Io result = client.stream.handshake(none);

        if (result == x::net::Io::Later) return Step::Wait;
        if (result == x::net::Io::Gone) return Step::Drop;

        const std::optional<std::string> device = x::xid::app_device(client.stream.peerChain(), app);

        if (!device || !concerns(store, *device, app)) {
            refuse(client.stream, "not accepted");
            return Step::Drop;
        }
        client.device = *device;
    }

    bool broken = !client.stream.receive(client.buffer, none);
    const std::optional<x::app::Value> message = x::xid::detail::receive_frame(client.stream, client.buffer,
        std::chrono::steady_clock::now(), X_XID_GREETING_LIMIT, {}, &broken);

    if (!message) return broken ? Step::Drop : Step::Wait;

    std::optional<x::xid::Versions> theirs = versions_from(*message);

    if (!theirs) return Step::Drop;
    client.theirs = std::move(*theirs);
    return Step::Ready;
}

// The news of the client first, it may carry a revocation, even its own: only then are those of this side sent
_nodiscard static bool welcome(Greeting& client, x::xid::Store& store, const std::string& app)
{
    store.renew();
    if (!x::xid::detail::send_frame(client.stream, versions_value(store.versions()), X_XID_GREETING_TIME)) return false;
    if (!take_lists(client.stream, client.buffer, store, std::chrono::steady_clock::now() + X_XID_GREETING_TIME)) return false;
    if (!concerns(store, client.device, app)) {
        refuse(client.stream, "device revoked");
        return false;
    }
    return send_lists(client.stream, store.newer(client.theirs), X_XID_GREETING_TIME);
}

x::xid::Server::Server(x::xid::Store& store, std::string app, const std::string& address, const std::uint16_t port)
: _store{store}, _app{std::move(app)}, _listener{address, port, store.identity().app(_app)}
{
    this->_certificate = store.identity().app(this->_app).certificate;
    this->_waiting = std::make_shared<Waiting>();
}

_nodiscard std::optional<x::xid::Connection> x::xid::Server::accept(const std::chrono::milliseconds timeout)
{
    const std::chrono::steady_clock::time_point until = std::chrono::steady_clock::now() + timeout;
    std::list<Greeting>& clients = this->_waiting->clients;
    const x::security::Identity mine = this->_store.identity().app(this->_app); // renewed when its end is near
    bool first = true;

    if (mine.certificate != this->_certificate) {
        this->_listener.renew(mine);
        this->_certificate = mine.certificate;
    }
    while (true) {
        const std::chrono::milliseconds left = std::chrono::duration_cast<std::chrono::milliseconds>(until - std::chrono::steady_clock::now());

        if (first || left.count() > 0) {
            const std::chrono::milliseconds wait = std::clamp(left, std::chrono::milliseconds{0}, std::chrono::milliseconds{clients.empty() ? 100 : 10});
            std::optional<x::net::TlsStream> stream = this->_listener.take(wait);

            if (stream) clients.push_back({std::move(*stream), std::chrono::steady_clock::now() + X_XID_GREETING_TIME});
            if (clients.size() > X_XID_WAITING_MAX) clients.pop_front();
        } else {
            std::this_thread::sleep_for(std::chrono::milliseconds{10});
        }
        first = false;
        for (std::list<Greeting>::iterator client = clients.begin(); client != clients.end();) {
            const Step step = advance(*client, this->_store, this->_app);

            if (step == Step::Wait) {
                ++client;
                continue;
            }
            if (step == Step::Ready && welcome(*client, this->_store, this->_app)) {
                x::xid::Connection connection(this->_store, std::move(client->stream), this->_app, client->device, std::move(client->buffer));

                clients.erase(client);
                return connection;
            }
            client = clients.erase(client);
        }
        if (clients.empty() && std::chrono::steady_clock::now() >= until) return std::nullopt;
    }
}

//----------------------------------------------------------------//
/* device side */

_nodiscard static std::nullopt_t failed(x::xid::LinkError& error, const x::xid::LinkError why)
{
    error = why;
    return std::nullopt;
}

_nodiscard std::optional<x::xid::Connection> x::xid::connect(x::xid::Store& store, std::string_view app, std::string_view computer,
    const std::string& host, const std::uint16_t port, const std::chrono::milliseconds timeout, x::xid::LinkError& error)
{
    const std::chrono::steady_clock::time_point deadline = std::chrono::steady_clock::now() + timeout;
    const std::string name(app);
    const std::string id(computer);
    error = x::xid::LinkError::None;
    if (store.state() == x::xid::StoreState::Rollback) return failed(error, x::xid::LinkError::Rollback);

    const std::optional<x::xid::Device> paired = store.device(id);

    if (!paired || !paired->scopes.contains(X_XID_SCOPE_HOST)) return failed(error, x::xid::LinkError::NotPaired);

    std::string reason;
    std::optional<x::net::TlsStream> stream = x::net::connect_tls_unpinned(host, port, store.identity().app(app), timeout, reason);

    if (!stream) return failed(error, x::xid::LinkError::Unreachable);

    // Its certificate is signed by the key this id is the hash of
    const std::vector<std::string> chain = stream->peerChain();

    if (chain.size() != 2 || x::xid::app_device(chain, app) != id) return failed(error, x::xid::LinkError::Other);

    std::string buffer;

    store.renew();
    if (!x::xid::detail::send_frame(*stream, versions_value(store.versions()), timeout)) return failed(error, x::xid::LinkError::Refused);

    const std::optional<x::app::Value> answer = x::xid::detail::receive_frame(*stream, buffer, deadline, X_XID_FRAME_MAX);

    if (!answer || answer->contains("error")) return failed(error, x::xid::LinkError::Refused);

    const std::optional<x::xid::Versions> theirs = versions_from(*answer);

    if (!theirs) return failed(error, x::xid::LinkError::Protocol);
    if (!send_lists(*stream, store.newer(*theirs), timeout)) return failed(error, x::xid::LinkError::Refused);
    // The computer answers with its lists, or with why not
    if (!take_lists(*stream, buffer, store, deadline)) return failed(error, x::xid::LinkError::Refused);
    if (!store.device(id)) return failed(error, x::xid::LinkError::NotPaired); // its news took it out
    return x::xid::Connection(store, std::move(*stream), name, id, std::move(buffer));
}

_nodiscard std::string_view x::xid::link_error_text(const x::xid::LinkError error)
{
    switch (error) {
        case x::xid::LinkError::None: return "Connected";
        case x::xid::LinkError::Unreachable: return "The computer could not be reached";
        case x::xid::LinkError::NotPaired: return "This computer is not paired";
        case x::xid::LinkError::Refused: return "Refused by the computer";
        case x::xid::LinkError::Other: return "Another computer or application answers there";
        case x::xid::LinkError::Rollback: return "The lists of this device went back: pair it again";
        case x::xid::LinkError::Protocol: break;
    }
    return "The computer does not speak this version of xid";
}
