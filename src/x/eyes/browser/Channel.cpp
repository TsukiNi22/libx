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
##  @file Channel.cpp

File Description:
##  JSON messages with ids, over a websocket of the loopback or the channel of a process
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>

#include "x/security/crypto/bytes.hpp"
#include "x/eyes/browser/Channel.hpp"
#include "x/security/tls/Context.hpp"
#include "x/net/http/WebSocket.hpp"
#include "x/net/loop/Loop.hpp"
#include <condition_variable>
#include <atomic>
#include <thread>
#include <mutex>
#include <map>
#include <set>

//----------------------------------------------------------------//
/* DEFINE */
#define X_EYES_LOOPBACK "127.0.0.1"
#define X_EYES_MESSAGE_LIMIT (64U * 1024U * 1024U) // a picture of a large page comes as one text message
#define X_EYES_WAIT std::chrono::milliseconds(100) // of the reader, between two looks at close()

//----------------------------------------------------------------//
/* STRUCT */
struct x::eyes::Channel::Impl {
    std::mutex mutex;
    std::condition_variable answered;
    std::shared_ptr<x::net::WebSocket> socket;
    std::shared_ptr<x::app::Command> process; // one of the two
    std::mutex writing; // one message at a time on its channel
    std::thread reader; // of its channel
    std::atomic<bool> leaving = false;
    std::map<std::int64_t, x::eyes::Answer> answers; // <id, arrived>
    std::set<std::int64_t> waited;
    x::eyes::Channel::Listener listener;
    std::function<void(void)> closed;
    std::int64_t next = 1;
    bool ended = false;
    bool closing = false; // by close(): not an event
    std::string failure; // of the connection
    x::net::Loop loop;

    _nodiscard bool connected(void) const {return this->socket || this->process;}; // mutex held
    void write(std::string_view text);
    void listen(void);
    void receive(std::string_view text);
    void end(const std::string& reason);
};

// A message of the browser, never trusted: anything else than the expected form is dropped
_hot void x::eyes::Channel::Impl::receive(std::string_view text)
{
    const x::app::Value message = x::app::Value::parse(text, nullptr, false);

    if (!message.is_object()) return;

    const auto id = message.find("id");

    if (id != message.end() && id->is_number_integer()) {
        x::eyes::Answer answer;
        const auto error = message.find("error");

        if (error == message.end()) {
            const auto result = message.find("result");

            answer.done = true;
            if (result != message.end()) answer.result = *result;
        } else if (error->is_string()) { // BiDi
            const auto detail = message.find("message");

            answer.error = error->get<std::string>();
            if (detail != message.end() && detail->is_string()) answer.error += ": " + detail->get<std::string>();
        } else if (error->is_object() && error->contains("message") && (*error)["message"].is_string()) { // CDP
            answer.error = (*error)["message"].get<std::string>();
        } else {
            answer.error = "Refused by the browser";
        }

        const std::lock_guard<std::mutex> lock{this->mutex};
        const std::int64_t number = id->get<std::int64_t>();

        if (this->waited.contains(number)) this->answers[number] = std::move(answer);
        this->answered.notify_all();
        return;
    }

    const auto method = message.find("method");
    const auto params = message.find("params");
    const auto session = message.find("sessionId");

    if (method == message.end() || !method->is_string() || !this->listener) return;
    this->listener(method->get<std::string>(), params == message.end() ? x::app::Value::object() : *params,
        session != message.end() && session->is_string() ? session->get<std::string>() : std::string{});
}

// Never changed once set: read without the mutex
void x::eyes::Channel::Impl::write(std::string_view text)
{
    if (this->socket) {
        this->socket->sendText(text);
        return;
    }

    const std::lock_guard<std::mutex> lock{this->writing};

    // A browser gone is told by the reader
    if (this->process->send(text)) static_cast<void>(this->process->send(std::string_view{"\0", 1}));
}

// The messages of the channel, each ended by a zero byte
void x::eyes::Channel::Impl::listen(void)
{
    std::string received;

    while (!this->leaving) {
        std::size_t end = received.size(); // none before it
        std::size_t start = 0;
        const bool open = this->process->receive(received, X_EYES_WAIT);

        for (end = received.find('\0', end); end != std::string::npos; end = received.find('\0', start)) {
            try {
                this->receive(std::string_view{received}.substr(start, end - start));
            } catch (...) {
                // of one message: the next ones are still read
            }
            start = end + 1;
        }
        received.erase(0, start);
        if (!open) return this->end("The browser closed the connection");
        if (received.size() > X_EYES_MESSAGE_LIMIT) return this->end("A message of the browser is too large");
    }
}

void x::eyes::Channel::Impl::end(const std::string& reason)
{
    std::function<void(void)> callback;

    {
        const std::lock_guard<std::mutex> lock{this->mutex};

        if (this->ended) return;
        this->ended = true;
        this->failure = reason;
        if (!this->closing) callback = this->closed;
        this->answered.notify_all();
    }
    if (callback) callback();
}

_nodiscard static std::string envelope(const std::int64_t id, const std::string& method, x::app::Value& params, const std::string& session)
{
    x::app::Value message = {{"id", id}, {"method", method}};

    message["params"].swap(params);
    if (!session.empty()) message["sessionId"] = session;

    std::string text = message.dump(-1, ' ', false, x::app::Value::error_handler_t::replace);

    // Typed text may be a secret: its copy in the message is erased
    if (message["params"].is_object() && message["params"].contains("text") && message["params"]["text"].is_string()) {
        x::security::wipe(message["params"]["text"].get_ref<std::string&>());
    }
    return text;
}

bool x::eyes::Channel::connect(const std::uint16_t port, const std::string& path, const std::chrono::milliseconds timeout, std::string& error)
{
    const std::shared_ptr<Impl> impl = this->_impl;
    const std::weak_ptr<Impl> weak = impl;
    x::net::ConnectOptions options;

    options.host = X_EYES_LOOPBACK;
    options.port = port;
    options.path = path;
    options.plain = true;
    options.timeout = timeout;
    options.limits.message = X_EYES_MESSAGE_LIMIT;
    options.limits.text = X_EYES_MESSAGE_LIMIT;
    impl->loop.start();
    x::net::connect_websocket(impl->loop, options, x::security::Context::client(),
        [weak](std::shared_ptr<x::net::WebSocket> socket) {
            const std::shared_ptr<Impl> alive = weak.lock();

            if (!alive) return;
            socket->onText([weak](std::string_view text) {
                if (const std::shared_ptr<Impl> still = weak.lock()) still->receive(text);
            });
            socket->onClose([weak] {
                if (const std::shared_ptr<Impl> still = weak.lock()) still->end("The browser closed the connection");
            });

            const std::lock_guard<std::mutex> lock{alive->mutex};

            alive->socket = std::move(socket);
            alive->answered.notify_all();
        },
        [weak](const std::string& reason) {
            if (const std::shared_ptr<Impl> alive = weak.lock()) alive->end(reason);
        }
    );

    std::unique_lock<std::mutex> lock{impl->mutex};

    impl->answered.wait_for(lock, timeout + std::chrono::seconds(1), [&impl] {return impl->socket || impl->ended;});
    if (impl->socket && !impl->ended) return true;
    error = impl->failure.empty() ? "The browser did not answer in time" : impl->failure;
    return false;
}

void x::eyes::Channel::attach(std::shared_ptr<x::app::Command> process)
{
    Impl* impl = this->_impl.get(); // joined by close()

    {
        const std::lock_guard<std::mutex> lock{impl->mutex};

        impl->process = std::move(process);
    }
    impl->reader = std::thread([impl] {impl->listen();});
}

x::eyes::Answer x::eyes::Channel::call(const std::string& method, x::app::Value params, const std::chrono::milliseconds timeout, const std::string& session)
{
    Impl& impl = *this->_impl;
    std::int64_t id = 0;

    if (impl.loop.inside() || impl.reader.get_id() == std::this_thread::get_id()) return {false, nullptr, "A call cannot wait on the thread of the connection"};
    {
        const std::lock_guard<std::mutex> lock{impl.mutex};

        if (!impl.connected() || impl.ended) return {false, nullptr, "No connection to the browser"};
        id = impl.next++;
        impl.waited.insert(id);
    }

    std::string text = envelope(id, method, params, session);

    impl.write(text);
    x::security::wipe(text);

    std::unique_lock<std::mutex> lock{impl.mutex};
    const bool arrived = impl.answered.wait_for(lock, timeout, [&impl, id] {return impl.answers.contains(id) || impl.ended;});
    x::eyes::Answer answer{false, nullptr, arrived ? "The connection to the browser is lost" : method + ": no answer in time"};
    const auto found = impl.answers.find(id);

    if (found != impl.answers.end()) {
        answer = std::move(found->second);
        impl.answers.erase(found);
    }
    impl.waited.erase(id);
    return answer;
}

void x::eyes::Channel::post(const std::string& method, x::app::Value params, const std::string& session)
{
    Impl& impl = *this->_impl;
    std::int64_t id = 0;

    {
        const std::lock_guard<std::mutex> lock{impl.mutex};

        if (!impl.connected() || impl.ended) return;
        id = impl.next++;
    }
    impl.write(envelope(id, method, params, session));
}

void x::eyes::Channel::onEvent(x::eyes::Channel::Listener listener) // xstyle: ignore CPP-SINGLE-STATEMENT (impl is private to this file)
{
    this->_impl->listener = std::move(listener);
}

void x::eyes::Channel::onClosed(std::function<void(void)> callback) // xstyle: ignore CPP-SINGLE-STATEMENT (impl is private to this file)
{
    this->_impl->closed = std::move(callback);
}

bool x::eyes::Channel::isOpen(void) const
{
    const std::lock_guard<std::mutex> lock{this->_impl->mutex};

    return this->_impl->connected() && !this->_impl->ended;
}

void x::eyes::Channel::close(void)
{
    std::shared_ptr<x::net::WebSocket> socket;

    {
        const std::lock_guard<std::mutex> lock{this->_impl->mutex};

        this->_impl->closing = true;
        socket = this->_impl->socket;
    }
    if (socket) socket->close();
    this->_impl->leaving = true;
    this->_impl->end("Closed");
    if (this->_impl->reader.joinable() && this->_impl->reader.get_id() != std::this_thread::get_id()) this->_impl->reader.join();
}

x::eyes::Channel::Channel(void): _impl{std::make_shared<Impl>()}
{
    /* Nothing */
}

x::eyes::Channel::~Channel()
{
    this->close();
    this->_impl->loop.stop();

    // The socket holds the loop: freed first
    const std::lock_guard<std::mutex> lock{this->_impl->mutex};

    this->_impl->socket.reset();
}
